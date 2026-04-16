#pragma once
#include <Arduino.h>

// ── Screen dimensions ────────────────────────────────────────────────────────
#define SCREEN_W  320
#define SCREEN_H  240

// ── Terrain ──────────────────────────────────────────────────────────────────
#define TERRAIN_POINTS 32          // number of horizontal sample points
#define TERRAIN_MIN_Y  130         // highest terrain can go (px from top)
#define TERRAIN_MAX_Y  200         // lowest terrain can go (px from top)

// ── Tank dimensions ───────────────────────────────────────────────────────────
#define TANK_W   24
#define TANK_H   14
#define BARREL_LEN 18

// ── Physics ───────────────────────────────────────────────────────────────────
#define GRAVITY        200.0f      // px / s²  (screen-space, downward)
#define MIN_POWER      20          // %
#define MAX_POWER      100         // %
#define PIXELS_PER_METER 3.0f      // scale: 1 in-game metre = 3 px

// ── Gamepad I2C ───────────────────────────────────────────────────────────────
#define GAMEPAD_ADDR   0x5E        // JoyStick / Gamepad unit default address

// ── Colors ────────────────────────────────────────────────────────────────────
#define COL_SKY        0x0451      // dark blue-ish
#define COL_GROUND     0x2D05      // dark green
#define COL_TERRAIN    0x4C29      // olive green
#define COL_TANK_A     0x001F      // blue
#define COL_TANK_B     0xF800      // red
#define COL_BARREL     0xFFFF      // white
#define COL_BULLET     0xFFE0      // yellow
#define COL_EXPLOSION  0xFD20      // orange
#define COL_HUD        0xFFFF      // white
#define COL_BLACK      0x0000
#define COL_WHITE      0xFFFF
#define COL_POWER_BAR  0x07E0      // green
#define COL_POWER_BG   0x4208      // dark grey

// ── Game states ───────────────────────────────────────────────────────────────
enum GameState {
    STATE_START,
    STATE_PLAYER_A_TURN,
    STATE_PLAYER_B_TURN,
    STATE_ANIMATING,       // projectile in flight
    STATE_EXPLOSION,       // explosion animation
    STATE_PASS_DEVICE,     // "Hand to other player" screen
    STATE_GAME_OVER
};

// ── Gamepad button pin constants are defined in Gamepad.h ─────────────────────
// (GP_BTN_A, GP_BTN_B, GP_BTN_X, GP_BTN_Y, GP_BTN_START, GP_BTN_SELECT)

// ── Player struct ─────────────────────────────────────────────────────────────
struct Player {
    float   x, y;          // tank center (x), terrain surface (y)
    int     angle;         // barrel angle in degrees (0 = horizontal toward enemy)
    int     power;         // 0..100
    int     hp;            // hit points
    uint16_t color;
    int     dir;           // +1 = facing right, -1 = facing left
    const char* name;
};