#pragma once
#include <Arduino.h>
#include <M5Core2.h>
#include "GameDefs.h"

// ── Terrain storage ───────────────────────────────────────────────────────────
// We store the Y pixel value of the terrain surface for each X column (0..SCREEN_W-1)
extern int16_t terrainY[SCREEN_W];

// ── Generate a random terrain using midpoint displacement ─────────────────────
void generateTerrain(uint32_t seed) {
    // Initialise endpoints
    int pts[TERRAIN_POINTS];
    int step = SCREEN_W / (TERRAIN_POINTS - 1);

    randomSeed(seed);

    pts[0]                  = random(TERRAIN_MIN_Y + 20, TERRAIN_MAX_Y);
    pts[TERRAIN_POINTS - 1] = random(TERRAIN_MIN_Y + 20, TERRAIN_MAX_Y);

    // Midpoint displacement
    int count = TERRAIN_POINTS - 1;
    int spread = 40;
    for (int len = count; len > 1; len /= 2) {
        for (int i = 0; i < count; i += len) {
            int mid = i + len / 2;
            if (mid >= TERRAIN_POINTS) continue;
            pts[mid] = (pts[i] + pts[i + (len < count ? len : count - i)]) / 2
                       + random(-spread, spread + 1);
            pts[mid] = constrain(pts[mid], TERRAIN_MIN_Y, TERRAIN_MAX_Y);
        }
        spread = max(spread / 2, 4);
    }

    // Make sure flat pads exist near each tank spawn (left and right 1/6 of screen)
    int padHalfW = 20;
    // Left pad around x=45
    for (int i = 1; i < TERRAIN_POINTS - 1; i++) {
        int px = i * step;
        if (px >= 25 && px <= 65) pts[i] = pts[1];
    }
    // Right pad around x=275
    for (int i = 1; i < TERRAIN_POINTS - 1; i++) {
        int px = i * step;
        if (px >= 255 && px <= 295) pts[i] = pts[TERRAIN_POINTS - 2];
    }

    // Interpolate into per-pixel array
    for (int seg = 0; seg < TERRAIN_POINTS - 1; seg++) {
        int x0 = seg * step;
        int x1 = (seg + 1) * step;
        if (x1 > SCREEN_W) x1 = SCREEN_W;
        float y0 = pts[seg], y1 = pts[seg + 1];
        for (int x = x0; x < x1; x++) {
            float t = (float)(x - x0) / (x1 - x0);
            terrainY[x] = (int16_t)(y0 + t * (y1 - y0) + 0.5f);
        }
    }
    // Fill remainder
    for (int x = (TERRAIN_POINTS - 1) * step; x < SCREEN_W; x++) {
        terrainY[x] = pts[TERRAIN_POINTS - 1];
    }
}

// ── Query terrain height at x ─────────────────────────────────────────────────
inline int16_t getTerrainY(int x) {
    if (x < 0) x = 0;
    if (x >= SCREEN_W) x = SCREEN_W - 1;
    return terrainY[x];
}

// ── Draw terrain to sprite/screen ─────────────────────────────────────────────
void drawTerrain(TFT_eSprite& spr) {
    // Sky background already filled; draw terrain as filled polygon
    for (int x = 0; x < SCREEN_W; x++) {
        spr.drawFastVLine(x, terrainY[x], SCREEN_H - terrainY[x], COL_TERRAIN);
    }
    // Darker top edge line
    for (int x = 0; x < SCREEN_W - 1; x++) {
        spr.drawLine(x, terrainY[x], x + 1, terrainY[x + 1], COL_GROUND);
    }
}

// ── Destroy terrain around an impact point (crater) ──────────────────────────
void makeCrater(int cx, int cy, int radius) {
    for (int x = cx - radius; x <= cx + radius; x++) {
        if (x < 0 || x >= SCREEN_W) continue;
        int halfH = (int)sqrt(max(0, radius * radius - (x - cx) * (x - cx)));
        int newY = cy + halfH;
        if (newY > terrainY[x]) {
            terrainY[x] = min((int16_t)newY, (int16_t)(SCREEN_H - 4));
        }
    }
}