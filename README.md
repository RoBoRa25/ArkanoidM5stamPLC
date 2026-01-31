# Arkanoid M5StamPLC 🧱🎮

*Homebrew* **Arkanoid/Breakout-style** game for **M5StamPLC** (M5Stack ecosystem), developed in Arduino/C++.

The game renders the playfield using an **off-screen RAM buffer** (`M5Canvas`) and then pushes it to the LCD each frame for **smooth, flicker-free** updates.
A separate HUD canvas is used for the status bar.

- **Landscape (default):** 240×135  
- **Portrait:** 135×240  
- HUD height: **16 px** (`UI_H`)

> Orientation is controlled at compile-time via `#define DISPLAY_LANDSCAPE 1`.

---

## ✨ How it works (quick architecture)

### Game loop (≈60 FPS)
- The main loop calls `M5StamPLC.update()` and then `UpdateGame()`.
- `UpdateGame()`:
  1. reads input (`handleInput()`)
  2. every `FPS_STEP_MS` (~16 ms) updates:
     - wide-paddle timer (`updateWideTimer()`)
     - falling powerups (`updateDrops()`)
     - balls physics + collisions (`stepBalls()`)
  3. redraws everything (`drawPlayfield()` → pushes canvas + HUD)

### State machine
The game is driven by `state`:
- `ST_READY` → ball sits on the paddle (follows it)
- `ST_PLAY` → gameplay running
- `ST_PAUSE` → paused
- `ST_LEVELCLEAR` → all bricks cleared (press C to go to next level)
- `ST_GAMEOVER` → no lives left (press C to restart)

### Bricks
- Grid is `BRICK_ROWS × BRICK_COLS` (8×9).
- Each brick has HP (`bricks[r][c]`):
  - `2` = two hits (top rows)
  - `1` = one hit
  - `0` = empty
- When a brick is hit:
  - score + `5 * level`
  - if destroyed (HP becomes 0): score + `10 * level`
  - chance to spawn a powerup drop (`DROP_CHANCE_PERCENT`)

### Ball physics & collisions
- Up to `MAX_BALLS` balls are simulated.
- Collision handling:
  - left/right/top walls reflect velocity
  - paddle bounce changes `vx` based on hit position (more edge hit → more horizontal speed)
  - bricks are detected by probing ahead; reflection flips `vx`, `vy`, or both depending on which axis hit

### Lives and loss
- When a ball falls below the playfield, it becomes inactive.
- If **all** balls are inactive:
  - lose a life
  - reset paddle + power states
  - if lives reach 0 → `ST_GAMEOVER`, otherwise back to `ST_READY` with a new ball on the paddle.

### Powerups (drops)
Drops fall from destroyed bricks and can be caught by the paddle:
- **WIDE** (`PWR_WIDE`) → wider paddle for `WIDE_DURATION_MS`
- **SPEED** (`PWR_SPEED`) → increases speed of all active balls (clamped by `BALL_V_MAX`)
- **MULTI** (`PWR_MULTI`) → duplicates the first active ball (up to `MAX_BALLS`)

---

## 🕹️ Controls

| Button   | Function |
|----------|----------|
| **BtnA** | Move paddle left *(press/hold)* |
| **BtnB** | Move paddle right *(press/hold)* |
| **BtnC** | Start (READY) · Pause/Resume (PLAY/PAUSE) · Next level (LEVEL CLEAR) · Restart (GAME OVER) |
| **Hold BtnC** | Turbo paddle speed |

---

## 🧱 Supported hardware

- **M5StamPLC**

---

## 🛠️ Build and upload

1. Install **Arduino IDE**
2. Install/enable the **M5Stack** board support and required libraries
3. Open `ArkanoidM5stamPLC.ino`
4. Select the correct board and serial port
5. Compile and upload

---

## ⚙️ Configuration (quick tweaks)

Inside the sketch you can tune:

### Display
- `DISPLAY_LANDSCAPE` (1 = landscape, 0 = portrait)
- `TFT_ROTATION`

### Gameplay
- FPS: `FPS_STEP_MS`
- Lives: `LIVES_START`

### Paddle
- Widths: `PADDLE_W_BASE`, `PADDLE_W_WIDE`
- Speed: `PADDLE_SPEED`, `PADDLE_SPEED_TURBO`
- Wide duration: `WIDE_DURATION_MS`

### Ball
- Radius: `BALL_R`
- Initial velocity: `BALL_VX0`, `BALL_VY0`
- Max speed clamp: `BALL_V_MAX`
- Multi-ball limit: `MAX_BALLS`

### Bricks & powerups
- Grid: `BRICK_COLS`, `BRICK_ROWS`, `BRICK_W`, `BRICK_H`
- Drops: `MAX_DROPS`, `DROP_SPEED`, `DROP_CHANCE_PERCENT`

---

## 📁 Project structure

- `ArkanoidM5stamPLC.ino` → main game logic (state machine, physics, collisions, drops/powerups, rendering, sound)

---

## 📸 Project photos in action

![Arkanoid on M5StamPLC - screenshot 1](images/arkanoid_m5stamplc_1.jpg)  
![Arkanoid on M5StamPLC - screenshot 2](images/arkanoid_m5stamplc_2.jpg)

---

## 🎥 Demo video

Watch the project in action here:

- 📸 Instagram: https://www.instagram.com/r0b0ra_2025

---

## 📜 Credits and license

📄 **License:** MIT (see the header in `ArkanoidM5stamPLC.ino` / `LICENSE` if provided)

---

## 👤 Author

- **Orazio88**  
  Adaptation and development for **M5StamPLC**, graphics, controls, and sound handling.
