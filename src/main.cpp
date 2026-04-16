#include <M5Core2.h>
#include <Wire.h>

#include "GameDefs.h"
#include "Terrain.h"
#include "Gamepad.h"
#include "Physics.h"
#include "Drawing.h"

// ── Global terrain array (declared extern in Terrain.h) ───────────────────────
int16_t terrainY[SCREEN_W];

// ── Sprite for double-buffered rendering ─────────────────────────────────────
TFT_eSprite canvas = TFT_eSprite(&M5.Lcd);

// ── Game state ────────────────────────────────────────────────────────────────
GameState    state;
GameState    nextTurnAfterPass = STATE_PLAYER_A_TURN;
Player       playerA, playerB;
Projectile   bullet;
GamepadState gp;
bool         gamepadConnected = false;

// Explosion animation
int   explX, explY, explFrame;
float explTimer;

// Timing
unsigned long lastMs;

// Arc recompute flag
bool needArcUpdate;

// ─────────────────────────────────────────────────────────────────────────────
// Forward declarations
// ─────────────────────────────────────────────────────────────────────────────
void initPlayers();
void startTurn(GameState who);
void updateAimInput(Player& p, float dt);
void fireBullet(Player& shooter, Player& target);
void updateBulletAndCheckHit(float dt);
void drawGame();
void handleTouch();

// ─────────────────────────────────────────────────────────────────────────────
// Setup
// ─────────────────────────────────────────────────────────────────────────────
void setup() {
    M5.begin();
    Serial.begin(115200);

    M5.Lcd.setRotation(1);
    M5.Lcd.fillScreen(COL_BLACK);

    // Allocate sprite (full screen, 16-bit colour)
    canvas.setColorDepth(16);
    canvas.createSprite(SCREEN_W, SCREEN_H);

    // I2C Gamepad
    Wire.begin(32, 33);  // M5Core2 Grove port: SDA=32, SCL=33
    gamepadConnected = gamepadBegin();
    if (gamepadConnected) {
        Serial.println("Gamepad connected");
    } else {
        Serial.println("Gamepad NOT found — touch/M5 buttons only");
    }
    memset(&gp, 0, sizeof(gp));
    memset(&bullet, 0, sizeof(bullet));

    state = STATE_START;
    lastMs = millis();
}

// ─────────────────────────────────────────────────────────────────────────────
// Loop
// ─────────────────────────────────────────────────────────────────────────────
void loop() {
    M5.update();
    unsigned long now = millis();
    float dt = (now - lastMs) / 1000.0f;
    if (dt > 0.05f) dt = 0.05f;   // cap at 50ms to prevent big jumps
    lastMs = now;

    if (gamepadConnected) gamepadRead(gp);

    switch (state) {

        // ── Start screen ──────────────────────────────────────────────────────
        case STATE_START: {
            canvas.fillSprite(COL_SKY);
            drawStartScreen(canvas);
            canvas.pushSprite(0, 0);
            handleTouch();
            break;
        }

        // ── Player A turn ─────────────────────────────────────────────────────
        case STATE_PLAYER_A_TURN: {
            updateAimInput(playerA, dt);
            if (needArcUpdate) {
                float bx = playerA.x + playerA.dir * (TANK_W / 2 + 2);
                float by = playerA.y - TANK_H - 3;
                computeArc(bullet, bx, by, playerA.angle, playerA.power, playerA.dir);
                needArcUpdate = false;
            }
            // Fire: gamepad A button OR M5 hardware button A
            if ((gamepadConnected && btnPressed(gp, GP_BTN_A)) || M5.BtnA.wasPressed()) {
                fireBullet(playerA, playerB);  // nextTurnAfterPass → B set inside
            }
            // Skip / pass turn without firing: gamepad Start OR M5 button B
            if ((gamepadConnected && btnPressed(gp, GP_BTN_START)) || M5.BtnB.wasPressed()) {
                nextTurnAfterPass = STATE_PLAYER_B_TURN;
                state = STATE_PASS_DEVICE;
            }
            drawGame();
            break;
        }

        // ── Player B turn ─────────────────────────────────────────────────────
        case STATE_PLAYER_B_TURN: {
            updateAimInput(playerB, dt);
            if (needArcUpdate) {
                float bx = playerB.x + playerB.dir * (TANK_W / 2 + 2);
                float by = playerB.y - TANK_H - 3;
                computeArc(bullet, bx, by, playerB.angle, playerB.power, playerB.dir);
                needArcUpdate = false;
            }
            // Fire: gamepad A button OR M5 hardware button A
            if ((gamepadConnected && btnPressed(gp, GP_BTN_A)) || M5.BtnA.wasPressed()) {
                fireBullet(playerB, playerA);  // nextTurnAfterPass → A set inside
            }
            // Skip / pass turn without firing: gamepad Start OR M5 button B
            if ((gamepadConnected && btnPressed(gp, GP_BTN_START)) || M5.BtnB.wasPressed()) {
                nextTurnAfterPass = STATE_PLAYER_A_TURN;
                state = STATE_PASS_DEVICE;
            }
            drawGame();
            break;
        }

        // ── Bullet in flight ──────────────────────────────────────────────────
        case STATE_ANIMATING: {
            updateBulletAndCheckHit(dt);
            drawGame();
            break;
        }

        // ── Explosion ─────────────────────────────────────────────────────────
        case STATE_EXPLOSION: {
            explTimer -= dt;
            explFrame = (int)((1.0f - explTimer / 0.6f) * 10);
            if (explFrame > 9) explFrame = 9;
            if (explTimer <= 0) {
                if (playerA.hp <= 0 || playerB.hp <= 0) {
                    state = STATE_GAME_OVER;
                } else {
                    state = STATE_PASS_DEVICE;
                }
            }
            drawGame();
            break;
        }

        // ── Pass device ───────────────────────────────────────────────────────
        case STATE_PASS_DEVICE: {
            canvas.fillSprite(COL_BLACK);
            const Player& next = (nextTurnAfterPass == STATE_PLAYER_A_TURN) ? playerA : playerB;
            drawPassScreen(canvas, next.name, next.color);
            canvas.pushSprite(0, 0);
            handleTouch();
            break;
        }

        // ── Game over ─────────────────────────────────────────────────────────
        case STATE_GAME_OVER: {
            const char* winner = (playerB.hp <= 0) ? playerA.name : playerB.name;
            uint16_t wCol = (playerB.hp <= 0) ? playerA.color : playerB.color;
            canvas.fillSprite(COL_BLACK);
            drawGameOverScreen(canvas, winner, wCol);
            canvas.pushSprite(0, 0);
            handleTouch();
            break;
        }
    }

    delay(16); // ~60 fps target
}

// ─────────────────────────────────────────────────────────────────────────────
// Initialise both players on freshly generated terrain
// ─────────────────────────────────────────────────────────────────────────────
void initPlayers() {
    generateTerrain(millis());

    // Player A — left side
    playerA.x     = 45.0f;
    playerA.y     = (float)getTerrainY(45);
    playerA.angle = 45;
    playerA.power = 50;
    playerA.hp    = 100;
    playerA.color = COL_TANK_A;
    playerA.dir   = +1;       // shoots right
    playerA.name  = "BLUE";

    // Player B — right side
    playerB.x     = 275.0f;
    playerB.y     = (float)getTerrainY(275);
    playerB.angle = 45;
    playerB.power = 50;
    playerB.hp    = 100;
    playerB.color = COL_TANK_B;
    playerB.dir   = -1;       // shoots left
    playerB.name  = "RED";

    bullet.active   = false;
    bullet.arcReady = false;
    needArcUpdate   = true;
}

// ─────────────────────────────────────────────────────────────────────────────
// Start a player's turn
// ─────────────────────────────────────────────────────────────────────────────
void startTurn(GameState who) {
    state = who;
    needArcUpdate = true;
    bullet.active = false;
    bullet.arcReady = false;
}

// ─────────────────────────────────────────────────────────────────────────────
// Aim input: joystick Y → angle, joystick X → power
// Fallback: M5 hardware buttons C=angle up, A=angle down (when gamepad absent)
// ─────────────────────────────────────────────────────────────────────────────
void updateAimInput(Player& p, float dt) {
    bool changed = false;

    if (gamepadConnected) {
        // normY > 0 = joystick pushed up = increase barrel angle
        if (gp.normY != 0.0f) {
            float delta = gp.normY * 80.0f * dt;   // up to 80 deg/s
            p.angle = constrain((int)(p.angle + delta), 5, 85);
            changed = true;
        }
        // normX > 0 = joystick pushed right = increase power
        if (gp.normX != 0.0f) {
            float delta = gp.normX * 80.0f * dt;   // up to 80 %/s
            p.power = constrain((int)(p.power + delta), MIN_POWER, MAX_POWER);
            changed = true;
        }
    }
    // Touch-based fallback is handled in handleTouch()

    if (changed) needArcUpdate = true;
}

// ─────────────────────────────────────────────────────────────────────────────
// Launch projectile
// ─────────────────────────────────────────────────────────────────────────────
void fireBullet(Player& shooter, Player& target) {
    float bx = shooter.x + shooter.dir * (TANK_W / 2 + 2);
    float by = shooter.y - TANK_H - 3;
    launchProjectile(bullet, bx, by, shooter.angle, shooter.power, shooter.dir);
    bullet.arcReady = false;

    // Set whose turn it is AFTER this shot resolves
    if (&shooter == &playerA) {
        nextTurnAfterPass = STATE_PLAYER_B_TURN;
    } else {
        nextTurnAfterPass = STATE_PLAYER_A_TURN;
    }
    state = STATE_ANIMATING;
}

// ─────────────────────────────────────────────────────────────────────────────
// Animate bullet & detect hit
// ─────────────────────────────────────────────────────────────────────────────
void updateBulletAndCheckHit(float dt) {
    bool still = stepProjectile(bullet, dt);

    int dmg = 0;
    // nextTurnAfterPass = B means A just fired, so target is B
    if (nextTurnAfterPass == STATE_PLAYER_B_TURN) {
        if (checkTankHit(bullet, playerB.x, playerB.y, dmg)) {
            playerB.hp = max(0, playerB.hp - dmg);
            still = false;
        }
    } else {
        if (checkTankHit(bullet, playerA.x, playerA.y, dmg)) {
            playerA.hp = max(0, playerA.hp - dmg);
            still = false;
        }
    }

    if (!still) {
        explX = (int)bullet.x;
        explY = (int)bullet.y;
        explFrame = 0;
        explTimer = 0.6f;
        makeCrater(explX, explY, 18);
        bullet.active = false;
        state = STATE_EXPLOSION;
        // Sink tanks to new terrain height after crater
        playerA.y = (float)getTerrainY((int)playerA.x);
        playerB.y = (float)getTerrainY((int)playerB.x);
    }
}

// ─────────────────────────────────────────────────────────────────────────────
// Composite draw
// ─────────────────────────────────────────────────────────────────────────────
void drawGame() {
    canvas.fillSprite(COL_SKY);

    // Stars background
    canvas.fillRect(0, 0, SCREEN_W, TERRAIN_MIN_Y - 20, COL_SKY);
    // A few static star dots (seeded positions)
    for (int i = 0; i < 30; i++) {
        int sx = (i * 97 + 13) % SCREEN_W;
        int sy = (i * 53 + 7) % (TERRAIN_MIN_Y - 20);
        canvas.drawPixel(sx, sy, 0xFFFF);
    }

    drawTerrain(canvas);
    drawHPBar(canvas, playerA);
    drawHPBar(canvas, playerB);
    drawPlayerLabel(canvas, playerA);
    drawPlayerLabel(canvas, playerB);
    drawTank(canvas, playerA);
    drawTank(canvas, playerB);

    // Arc preview during aiming
    if ((state == STATE_PLAYER_A_TURN || state == STATE_PLAYER_B_TURN) && bullet.arcReady) {
        drawArc(canvas, bullet);
    }

    if (bullet.active) drawBullet(canvas, bullet);

    if (state == STATE_EXPLOSION) {
        drawExplosion(canvas, explX, explY, explFrame);
    }

    // HUD
    const Player& cur = (state == STATE_PLAYER_B_TURN) ? playerB : playerA;
    if (state == STATE_PLAYER_A_TURN || state == STATE_PLAYER_B_TURN) {
        drawHUD(canvas, cur);
        // Whose turn label top-center
        canvas.setTextSize(1);
        canvas.setTextColor(cur.color, COL_SKY);
        canvas.setCursor(130, 4);
        canvas.printf("%s's TURN", cur.name);
    }

    canvas.pushSprite(0, 0);
}

// ─────────────────────────────────────────────────────────────────────────────
// Touch input handler
// ─────────────────────────────────────────────────────────────────────────────
void handleTouch() {
    TouchPoint tp = M5.Touch.getPressPoint();
    if (tp.x == -1) return;  // no touch

    switch (state) {
        case STATE_START:
            // Tap anywhere on "TAP START" button region
            if (tp.x >= 90 && tp.x <= 230 && tp.y >= 188 && tp.y <= 224) {
                initPlayers();
                nextTurnAfterPass = STATE_PLAYER_A_TURN;
                // Show pass screen so Player A picks up device knowingly
                state = STATE_PASS_DEVICE;
            }
            break;

        case STATE_PASS_DEVICE:
            // Tap READY button
            if (tp.x >= 90 && tp.x <= 230 && tp.y >= 188 && tp.y <= 224) {
                startTurn(nextTurnAfterPass);
            }
            break;

        case STATE_GAME_OVER:
            // Tap PLAY AGAIN
            if (tp.x >= 80 && tp.x <= 240 && tp.y >= 188 && tp.y <= 224) {
                state = STATE_START;
            }
            break;

        case STATE_PLAYER_A_TURN:
        case STATE_PLAYER_B_TURN: {
            // Touch HUD area as fallback aim controls (when no gamepad)
            // Upper half of touch = increase angle, lower half = decrease
            // Left portion = decrease power, right = increase power
            if (!gamepadConnected && tp.y < SCREEN_H - 36) {
                Player& p = (state == STATE_PLAYER_A_TURN) ? playerA : playerB;
                // Rough quadrant controls
                if (tp.y < SCREEN_H / 2) {
                    p.angle = min(p.angle + 2, 85);
                } else {
                    p.angle = max(p.angle - 2, 5);
                }
                if (tp.x > SCREEN_W / 2) {
                    p.power = min(p.power + 3, MAX_POWER);
                } else {
                    p.power = max(p.power - 3, MIN_POWER);
                }
                needArcUpdate = true;
            }
            break;
        }

        default: break;
    }
}