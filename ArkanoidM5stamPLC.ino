/*
  Project Name: Arkanoid M5StamPLC
  Author: Orazio88 [RoBoRa25 -- https://github.com/RoBoRa25 ]
  Date: [31.01.2026]

  Description:
  This program was created by Orazio88 and handles [brief description of functions].

  MIT License
  Copyright (c) 2025 Orazio Franco <robora2025@gmail.com>

  Permission is hereby granted, free of charge, to any person obtaining a copy
  of this software and associated documentation files (the "Software"), to deal
  in the Software without restriction, including without limitation the rights
  to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
  copies of the Software, and to permit persons to whom the Software is
  furnished to do so, subject to the following conditions:

  The above copyright notice and this permission notice shall be included in all
  copies or substantial portions of the Software.

  THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
  IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
  FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
  AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
  LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
  OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
  SOFTWARE.

*/

#include <Arduino.h>
#include <M5StamPLC.h>
#include <M5GFX.h>

// =================== Display / Grid ===================
// Display orientation selector:
//  - DISPLAY_LANDSCAPE 0: portrait 135x240 (default)
//  - DISPLAY_LANDSCAPE 1: landscape 240x135

#define DISPLAY_LANDSCAPE 1

#if DISPLAY_LANDSCAPE
#define TFT_ROTATION 1  // prova anche 3 se lo vuoi capovolto
#define ScreenW 240
#define ScreenH 135
#else
#define TFT_ROTATION 0
#define ScreenW 135
#define ScreenH 240
#endif

#define UI_H 16
#if DISPLAY_LANDSCAPE
#define TOP_MARGIN 0
#else
#define TOP_MARGIN 10
#endif
#define PLAY_Y0 TOP_MARGIN
#define PLAY_Y1 (ScreenH - UI_H - 1)

// ================= Colors (RGB565) =================
#define C_BLACK 0x0000
#define C_WHITE 0xFFFF
#define C_GRAY 0x7BEF
#define C_DGRAY 0x39E7
#define C_RED 0xF800
#define C_GREEN 0x07E0
#define C_BLUE 0x001F
#define C_YELLOW 0xFFE0
#define C_CYAN 0x07FF
#define C_MAG 0xF81F
#define C_ORANGE 0xFD20

// ================= Game tuning =================
#define FPS_STEP_MS 16  // ~60 fps
#define LIVES_START 3

// Paddle
#define PADDLE_W_BASE 36
#define PADDLE_W_WIDE 54
#define PADDLE_H 6
#define PADDLE_Y (PLAY_Y1 - 10)
#define PADDLE_SPEED 3
#define PADDLE_SPEED_TURBO 5
#define WIDE_DURATION_MS 12000

// Ball
#define BALL_R 3
#define BALL_VY0 -2  //-3
#define BALL_VX0 1   //2

#define BALL_V_MAX 4  //6

// Bricks grid
#define BRICK_COLS 9
#define BRICK_ROWS 8

#if DISPLAY_LANDSCAPE
#define BRICK_W 18
#define BRICK_H 8
#else
#define BRICK_W (ScreenW / BRICK_COLS)  // 15
#define BRICK_H 10
#endif

#define BRICK_FIELD_W (BRICK_W * BRICK_COLS)
#define BRICK_X0 ((ScreenW - BRICK_FIELD_W) / 2)
#define BRICK_Y0 (PLAY_Y0)


// Powerups
#define MAX_BALLS 3
#define MAX_DROPS 4
#define DROP_SPEED 2
#define DROP_CHANCE_PERCENT 30  // % when you destroy a brick

enum PowerType : uint8_t {
  PWR_WIDE = 0,
  PWR_SPEED = 1,
  PWR_MULTI = 2
};

// ================= State =================
enum GameState {
  ST_READY,
  ST_PLAY,
  ST_PAUSE,
  ST_GAMEOVER,
  ST_LEVELCLEAR
};
static GameState state = ST_READY;

static int level = 1;
static long score = 0;
static int lives = LIVES_START;

// Paddle pos/size
static int paddleX = (ScreenW - PADDLE_W_BASE) / 2;
static int paddleW = PADDLE_W_BASE;
static uint32_t wideUntil = 0;

// Ball(s)
struct Ball {
  int x, y, vx, vy;
  bool active;
};
static Ball balls[MAX_BALLS];

// Drops
struct Drop {
  int x, y;
  PowerType t;
  bool active;
};
static Drop drops[MAX_DROPS];

// Bricks: 0=empty, 1=1-hit, 2=2-hit
static uint8_t bricks[BRICK_ROWS][BRICK_COLS];

// Timing
static uint32_t lastStep = 0;
static uint32_t now;

static M5Canvas canvas(&M5StamPLC.Lcd);
static M5Canvas hud(&M5StamPLC.Lcd);

/** MASK HARDWARE  ------------------------------------------------------**/
#define PUSHIMAGE(i) M5StamPLC.Lcd.pushImage(FIELD_X0, FIELD_Y0, FieldW, FieldH, i)
#define LDCFILLRECT(x, y, w, h, color) M5StamPLC.Lcd.fillRect(x, y, w, h, color)
#define LDCSETTEXTCOLOR(color, backgroundcolor) M5StamPLC.Lcd.setTextColor(color, backgroundcolor);
#define LDCSETCURSOR(x, y) M5StamPLC.Lcd.setCursor(x, y)
#define LCDPRINT(...) M5StamPLC.Lcd.printf(__VA_ARGS__)
#define SETTONE(f, t) M5StamPLC.tone(f, t)
#define BTN_LEFT (M5StamPLC.BtnA.wasPressed() || M5StamPLC.BtnA.isPressed())
#define BTN_RIGHT (M5StamPLC.BtnB.wasPressed() || M5StamPLC.BtnB.isPressed())
#define BTN_C_CLICK (M5StamPLC.BtnC.wasReleased())
#define BTN_C_HOLD (M5StamPLC.BtnC.wasHold())


/** BASE LINE  ---------------------------------------------------------**/
void InitGame(void);
void UpdateGame(void);
void ResetGame(void);
/** DISPLAY RENDER  ----------------------------------------------------**/
void drawPlayfield(void);
void drawHUD(void);
/** SOUND  -------------------------------------------------------------**/
void jingleStart(void);
void jingleLoseLife(void);
void jingleGameOver(void);
void jingleLevelClear(void);
/** ENGINE  ------------------------------------------------------------**/
uint16_t brickColorForRow(int r);
uint16_t brickColorWithHP(uint16_t base, uint8_t hp);
void clearDrops(void);
void clearBalls(void);
int countActiveBalls(void);
void spawnBall(int x, int y, int vx, int vy);
void resetBallOnPaddle(void);
void initBricks(void);
int bricksRemaining(void);
void resetPowerStates(void);
void resetLevel(bool newGame);
/*Powerups*/
void spawnDrop(int x, int y);
void applyPower(PowerType t);
/*Collision helpers*/
bool collideBricks(int x, int y, int &hitRow, int &hitCol);
/*Drops update*/
void updateDrops(void);
/*Game step*/
void hitBrick(int r, int c, int hitX, int hitY);
void stepBalls(void);
void updateWideTimer(void);
/** KEY  ---------------------------------------------------------------**/
void handleInput(void);

//========================================================================
void setup() {
  M5StamPLC.begin();
  M5StamPLC.Lcd.setRotation(TFT_ROTATION);
  M5StamPLC.Lcd.fillScreen(C_BLACK);
  randomSeed((uint32_t)esp_random());
  InitGame();
}

//========================================================================
void loop() {
  M5StamPLC.update();
  UpdateGame();
}

/** BASE LINE  ---------------------------------------------------------**/
void InitGame(void) {
  canvas.setColorDepth(16);
  canvas.createSprite(ScreenW, ScreenH - UI_H);
  canvas.fillScreen(C_BLACK);

  hud.setColorDepth(16);
  hud.createSprite(ScreenW, UI_H);
  hud.fillScreen(C_BLACK);

  resetLevel(true);
  drawPlayfield();
}

void UpdateGame(void) {
  handleInput();

  now = millis();
  if (now - lastStep >= FPS_STEP_MS) {
    lastStep = now;
    updateWideTimer();
    updateDrops();
    stepBalls();
    drawPlayfield();
  }

  delay(2);
}

void ResetGame(void) {
}
/**---------------------------------------------------------------------**/

/** DISPLAY RENDER  ----------------------------------------------------**/
void drawHUD(void) {
  // Draw the HUD in the buffer and then push "atomic" (zero flicker)
  hud.fillScreen(C_BLACK);
  hud.setTextColor(C_WHITE, C_BLACK);
  hud.setCursor(2, 3);
  if (state == ST_GAMEOVER) hud.printf("GAME OVER  Sc:%ld", score);
  else if (state == ST_PAUSE) hud.printf("PAUSE  Lv:%d Sc:%ld", level, score);
  else if (state == ST_READY) hud.printf("C=START  Lv:%d Sc:%ld", level, score);
  else if (state == ST_LEVELCLEAR) hud.printf("CLEAR!  C=NEXT  Sc:%ld", score);
  else hud.printf("Lv:%d Sc:%ld V:%d B:%d", level, score, lives, countActiveBalls());
  hud.pushSprite(0, ScreenH - UI_H);
}

void drawPlayfield(void) {
  //I draw everything in the RAM buffer (canvas), then push in one go.
  canvas.fillScreen(C_BLACK);
  canvas.drawFastHLine(0, PLAY_Y0 - 2, ScreenW, C_DGRAY);

  // bricks
  for (int r = 0; r < BRICK_ROWS; r++) {
    int y = BRICK_Y0 + r * BRICK_H;
    uint16_t base = brickColorForRow(r);
    for (int c = 0; c < BRICK_COLS; c++) {
      uint8_t hp = bricks[r][c];
      if (!hp) continue;
      int x = BRICK_X0 + c * BRICK_W;
      uint16_t fill = brickColorWithHP(base, hp);
      canvas.fillRect(x + 1, y + 1, BRICK_W - 2, BRICK_H - 2, fill);
      canvas.drawRect(x, y, BRICK_W, BRICK_H, (hp >= 2) ? C_WHITE : C_DGRAY);
      if (hp >= 2) canvas.drawFastHLine(x + 3, y + 3, BRICK_W - 6, C_WHITE);
    }
  }

  // drops
  for (int i = 0; i < MAX_DROPS; i++) {
    if (!drops[i].active) continue;
    uint16_t col = (drops[i].t == PWR_WIDE) ? C_GREEN : (drops[i].t == PWR_SPEED) ? C_YELLOW
                                                                                  : C_CYAN;

    canvas.fillRect(drops[i].x - 3, drops[i].y - 3, 7, 7, col);
    canvas.drawRect(drops[i].x - 3, drops[i].y - 3, 7, 7, C_DGRAY);
  }

  // paddle
  canvas.fillRect(paddleX, PADDLE_Y, paddleW, PADDLE_H, C_WHITE);
  canvas.drawRect(paddleX, PADDLE_Y, paddleW, PADDLE_H, C_DGRAY);

  // balls
  for (int i = 0; i < MAX_BALLS; i++) {
    if (!balls[i].active) continue;
    canvas.fillCircle(balls[i].x, balls[i].y, BALL_R, C_WHITE);
  }

  // "Atomic" push of the play area: no flicker
  canvas.pushSprite(0, 0);

  //  HUD
  drawHUD();
}
/**---------------------------------------------------------------------**/

/** SOUND  -------------------------------------------------------------**/
void jingleStart(void) {
  const int n[] = { 988, 0, 1319, 0, 1568, 0, 1319, 988 };
  const int d[] = { 80, 30, 90, 30, 110, 30, 90, 180 };
  for (int i = 0; i < 8; i++) {
    if (n[i]) SETTONE(n[i], d[i]);
    delay(d[i]);
  }
  delay(60);
}

void jingleLoseLife(void) {
  const int n[] = { 784, 659, 523 };
  const int d[] = { 120, 120, 200 };
  for (int i = 0; i < 3; i++) {
    SETTONE(n[i], d[i]);
    delay(d[i] + 20);
  }
}

void jingleGameOver(void) {
  const int n[] = { 988, 784, 659, 523, 392 };
  const int d[] = { 110, 110, 130, 150, 250 };
  for (int i = 0; i < 5; i++) {
    SETTONE(n[i], d[i]);
    delay(d[i] + 25);
  }
}

void jingleLevelClear(void) {
  const int n[] = { 659, 784, 988, 1319, 1568 };
  const int d[] = { 80, 80, 90, 100, 180 };
  for (int i = 0; i < 5; i++) {
    SETTONE(n[i], d[i]);
    delay(d[i] + 15);
  }
  delay(60);
}
/**---------------------------------------------------------------------**/

/** ENGINE  ------------------------------------------------------------**/
uint16_t brickColorForRow(int r) {
  switch (r % 6) {
    case 0: return C_RED;
    case 1: return C_ORANGE;
    case 2: return C_YELLOW;
    case 3: return C_GREEN;
    case 4: return C_CYAN;
    default: return C_MAG;
  }
}

uint16_t brickColorWithHP(uint16_t base, uint8_t hp) {
  if (hp >= 2) return (base >> 1) & 0x7BEF;  // (approximation)
  return base;
}

void clearDrops() {
  for (int i = 0; i < MAX_DROPS; i++) drops[i].active = false;
}

void clearBalls() {
  for (int i = 0; i < MAX_BALLS; i++) balls[i].active = false;
}

int countActiveBalls() {
  int n = 0;
  for (int i = 0; i < MAX_BALLS; i++)
    if (balls[i].active) n++;
  return n;
}

void spawnBall(int x, int y, int vx, int vy) {
  for (int i = 0; i < MAX_BALLS; i++) {
    if (!balls[i].active) {
      balls[i] = { x, y, vx, vy, true };
      return;
    }
  }
}

void resetBallOnPaddle() {
  clearBalls();
  int bx = paddleX + paddleW / 2;
  int by = PADDLE_Y - BALL_R - 1;
  int dir = (random(0, 2) == 0) ? -1 : 1;
  spawnBall(bx, by, dir * BALL_VX0, BALL_VY0);
}

void initBricks() {
  for (int r = 0; r < BRICK_ROWS; r++) {
    for (int c = 0; c < BRICK_COLS; c++) {
#if DISPLAY_LANDSCAPE
      bricks[r][c] = (r < 2) ? 2 : 1;  // landscape: 2 righe 2-hit
#else
      bricks[r][c] = (r < 3) ? 2 : 1;  // portrait: 3 righe 2-hit 
#endif 
    }
  }
}

int bricksRemaining() {
  int n = 0;
  for (int r = 0; r < BRICK_ROWS; r++)
    for (int c = 0; c < BRICK_COLS; c++)
      if (bricks[r][c]) n++;
  return n;
}

void resetPowerStates() {
  paddleW = PADDLE_W_BASE;
  wideUntil = 0;
  clearDrops();
}

void resetLevel(bool newGame) {
  initBricks();
  paddleW = PADDLE_W_BASE;
  paddleX = (ScreenW - paddleW) / 2;

  resetPowerStates();
  resetBallOnPaddle();

  if (newGame) {
    level = 1;
    score = 0;
    lives = LIVES_START;
    state = ST_READY;
  } else {
    state = ST_READY;
  }
}

/*Powerups*/
void spawnDrop(int x, int y) {
  int slot = -1;
  for (int i = 0; i < MAX_DROPS; i++)
    if (!drops[i].active) {
      slot = i;
      break;
    }
  if (slot < 0) return;
  int r = random(0, 100);
  PowerType t = PWR_WIDE;
  if (r < 34) t = PWR_WIDE;
  else if (r < 67) t = PWR_SPEED;
  else t = PWR_MULTI;
  drops[slot] = { x, y, t, true };
}

void applyPower(PowerType t) {
  if (t == PWR_WIDE) {
    paddleW = PADDLE_W_WIDE;
    wideUntil = millis() + WIDE_DURATION_MS;
    if (paddleX > ScreenW - paddleW) paddleX = ScreenW - paddleW;
    SETTONE(1047, 80);
    delay(90);
  } else if (t == PWR_SPEED) {// Increases the speed of all active balls (with clamp)
    
    for (int i = 0; i < MAX_BALLS; i++) {
      if (!balls[i].active) continue;

      int vx = balls[i].vx;
      int vy = balls[i].vy;

      // push the speed a little while maintaining the sign
      if (vx > 0) vx++;
      else if (vx < 0) vx--;
      if (vy > 0) vy++;
      else if (vy < 0) vy--;

      if (vx > BALL_V_MAX) vx = BALL_V_MAX;
      if (vx < -BALL_V_MAX) vx = -BALL_V_MAX;
      if (vy > BALL_V_MAX) vy = BALL_V_MAX;
      if (vy < -BALL_V_MAX) vy = -BALL_V_MAX;

      // avoid vx=0
      if (vx == 0) vx = (random(0, 2) ? 1 : -1);

      balls[i].vx = vx;
      balls[i].vy = vy;
    }
    SETTONE(1568, 70);
    delay(80);
  } else if (t == PWR_MULTI) {// Duplicate the first active ball (up to MAX_BALLS)
    int src = -1;
    for (int i = 0; i < MAX_BALLS; i++)
      if (balls[i].active) {
        src = i;
        break;
      }
    if (src >= 0) {
      Ball b = balls[src];
      // crea 1 o 2 palle extra
      if (countActiveBalls() < MAX_BALLS) spawnBall(b.x, b.y, -b.vx, b.vy);
      if (countActiveBalls() < MAX_BALLS) spawnBall(b.x, b.y, b.vx, -b.vy);
    }
    SETTONE(1319, 90);
    delay(100);
  }
}

/*Collision*/
bool collideBricks(int x, int y, int &hitRow, int &hitCol) {
  hitRow = -1;
  hitCol = -1;

  int bx0 = BRICK_X0;
  int by0 = BRICK_Y0;
  int bx1 = BRICK_X0 + BRICK_FIELD_W - 1;
  int by1 = BRICK_Y0 + BRICK_ROWS * BRICK_H - 1;

  if (x < bx0 || x > bx1 || y < by0 || y > by1) return false;

  int c = (x - BRICK_X0) / BRICK_W;
  int r = (y - BRICK_Y0) / BRICK_H;

  if (r < 0 || r >= BRICK_ROWS || c < 0 || c >= BRICK_COLS) return false;
  if (!bricks[r][c]) return false;

  hitRow = r;
  hitCol = c;
  return true;
}

/*Drops update*/
void updateDrops() {
  if (state != ST_PLAY) return;

  int px0 = paddleX;
  int px1 = paddleX + paddleW;
  int py0 = PADDLE_Y;
  int py1 = PADDLE_Y + PADDLE_H;

  for (int i = 0; i < MAX_DROPS; i++) {
    if (!drops[i].active) continue;
    drops[i].y += DROP_SPEED;

    // catch?
    if (drops[i].y >= py0 - 2 && drops[i].y <= py1 + 2 && drops[i].x >= px0 && drops[i].x <= px1) {
      PowerType t = drops[i].t;
      drops[i].active = false;
      applyPower(t);
      continue;
    }

    // missed
    if (drops[i].y > PLAY_Y1 + 10) drops[i].active = false;
  }
}

/*Game step*/
void hitBrick(int r, int c, int hitX, int hitY) {
  score += 5L * level;
  if (bricks[r][c] > 0) bricks[r][c]--;
  if (bricks[r][c] == 0) {
    score += 10L * level;
    // chance drop
    if (random(0, 100) < DROP_CHANCE_PERCENT) {
      int x = BRICK_X0 + c * BRICK_W + BRICK_W / 2;
      int y = BRICK_Y0 + r * BRICK_H + BRICK_H / 2;
      spawnDrop(x, y);
      SETTONE(2000, 8);
    }
  }
}

void stepBalls() {
  if (state != ST_PLAY) return;

  for (int i = 0; i < MAX_BALLS; i++) {
    if (!balls[i].active) continue;

    Ball &b = balls[i];
    int nextX = b.x + b.vx;
    int nextY = b.y + b.vy;

    // walls L/R
    if (nextX - BALL_R < 0) {
      nextX = BALL_R;
      b.vx = -b.vx;
      SETTONE(1200, 8);
    } else if (nextX + BALL_R > ScreenW - 1) {
      nextX = ScreenW - 1 - BALL_R;
      b.vx = -b.vx;
      SETTONE(1200, 8);
    }

    // top
    if (nextY - BALL_R < PLAY_Y0) {
      nextY = PLAY_Y0 + BALL_R;
      b.vy = -b.vy;
      SETTONE(1400, 8);
    }

    // paddle
    if (b.vy > 0) {
      int px0 = paddleX;
      int px1 = paddleX + paddleW;
      int py0 = PADDLE_Y;
      int py1 = PADDLE_Y + PADDLE_H;

      if (nextY + BALL_R >= py0 && nextY - BALL_R <= py1 && nextX >= px0 && nextX <= px1) {

        nextY = py0 - BALL_R - 1;
        b.vy = -abs(b.vy);

        int hit = nextX - (paddleX + paddleW / 2);
        if (hit < -paddleW / 2) hit = -paddleW / 2;
        if (hit > paddleW / 2) hit = paddleW / 2;

        int newVX = (hit * 3) / (paddleW / 2);
        if (newVX == 0) newVX = (b.vx >= 0) ? 1 : -1;
        b.vx = newVX;

        SETTONE(900, 10);
      }
    }

    // bricks collision (probe front)
    int probeX = nextX + ((b.vx > 0) ? BALL_R : (b.vx < 0 ? -BALL_R : 0));
    int probeY = nextY + ((b.vy > 0) ? BALL_R : (b.vy < 0 ? -BALL_R : 0));

    int hr, hc;
    if (collideBricks(probeX, probeY, hr, hc)) {
      int tr, tc;
      bool hitX = collideBricks(b.x + b.vx + ((b.vx > 0) ? BALL_R : -BALL_R), b.y, tr, tc);
      bool hitY = collideBricks(b.x, b.y + b.vy + ((b.vy > 0) ? BALL_R : -BALL_R), tr, tc);

      hitBrick(hr, hc, probeX, probeY);

      if (hitX && !hitY) b.vx = -b.vx;
      else if (!hitX && hitY) b.vy = -b.vy;
      else {
        b.vx = -b.vx;
        b.vy = -b.vy;
      }

      SETTONE(1500, 10);

      if (bricksRemaining() == 0) {
        state = ST_LEVELCLEAR;
        jingleLevelClear();
        return;
      }
    }

    // bottom: ball lost
    if (nextY - BALL_R > PLAY_Y1) {
      b.active = false;
      SETTONE(400, 60);
      continue;
    }

    // commit
    b.x = nextX;
    b.y = nextY;
  }

  // se nessuna palla attiva -> perdi vita
  if (countActiveBalls() == 0) {
    lives--;
    jingleLoseLife();

    resetPowerStates();
    paddleW = PADDLE_W_BASE;
    paddleX = (ScreenW - paddleW) / 2;

    if (lives <= 0) {
      state = ST_GAMEOVER;
      jingleGameOver();
    } else {
      state = ST_READY;
      resetBallOnPaddle();
    }
  }
}

void updateWideTimer() {
  if (paddleW == PADDLE_W_WIDE && wideUntil != 0) {
    if ((int32_t)(millis() - wideUntil) >= 0) {
      paddleW = PADDLE_W_BASE;
      wideUntil = 0;
      if (paddleX > ScreenW - paddleW) paddleX = ScreenW - paddleW;
      SETTONE(740, 60);
      delay(70);
    }
  }
}
/**---------------------------------------------------------------------**/

/** KEY  ---------------------------------------------------------------**/
void handleInput(void) {
  if (BTN_C_CLICK) {
    if (state == ST_READY) {
      state = ST_PLAY;
      jingleStart();
    } else if (state == ST_PLAY) {
      state = ST_PAUSE;
      SETTONE(523, 60);
      delay(70);
    } else if (state == ST_PAUSE) {
      state = ST_PLAY;
      SETTONE(784, 60);
      delay(70);
    } else if (state == ST_GAMEOVER) {
      resetLevel(true);
      jingleStart();
    } else if (state == ST_LEVELCLEAR) {
      level++;
      score += 200L * level;
      resetLevel(false);
      jingleStart();
    }
  }

  if (state != ST_PLAY && state != ST_READY) return;

  int spd = BTN_C_HOLD ? PADDLE_SPEED_TURBO : PADDLE_SPEED;
  if (BTN_LEFT) paddleX -= spd;
  if (BTN_RIGHT) paddleX += spd;

  if (paddleX < 0) paddleX = 0;
  if (paddleX > ScreenW - paddleW) paddleX = ScreenW - paddleW;

  // on READY: ball follows paddle
  if (state == ST_READY) {
    for (int i = 0; i < MAX_BALLS; i++) {
      if (!balls[i].active) continue;
      balls[i].x = paddleX + paddleW / 2;
      balls[i].y = PADDLE_Y - BALL_R - 1;
    }
  }
}
/**---------------------------------------------------------------------**/
