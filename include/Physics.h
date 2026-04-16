#pragma once
#include <Arduino.h>
#include "GameDefs.h"
#include "Terrain.h"

// ─────────────────────────────────────────────────────────────────────────────
// Projectile physics (novel feature #1)
//
// Uses real kinematic equations:
//   x(t) = x0 + vx*t
//   y(t) = y0 - vy*t + 0.5*g*t²     (screen coords: +y = down)
//
// Power maps linearly to initial speed (px/s).
// ─────────────────────────────────────────────────────────────────────────────

#define MAX_SPEED_PPS  500.0f   // px/s at 100% power

struct Projectile {
    float   x, y;          // current position
    float   vx, vy;        // velocity (px/s)
    bool    active;
    float   time;          // elapsed seconds since launch

    // For trajectory preview arc
    static const int ARC_STEPS = 30;
    float arcX[ARC_STEPS];
    float arcY[ARC_STEPS];
    bool  arcReady;
};

void launchProjectile(Projectile& proj,
                      float startX, float startY,
                      int angleDeg, int power,
                      int direction)
{
    // Convert angle: 0°=horizontal toward enemy, 90°=straight up
    float rad = angleDeg * DEG_TO_RAD;
    float speed = (power / 100.0f) * MAX_SPEED_PPS;

    proj.x  = startX;
    proj.y  = startY;
    proj.vx = direction * speed * cos(rad);   // direction: +1 or -1
    proj.vy = -speed * sin(rad);              // negative = upward in screen coords
    proj.active = true;
    proj.time   = 0.0f;
    proj.arcReady = false;
}

// Step projectile by dt seconds; returns true if still in flight
bool stepProjectile(Projectile& proj, float dt) {
    if (!proj.active) return false;
    proj.time += dt;
    proj.x += proj.vx * dt;
    proj.y += proj.vy * dt + 0.5f * GRAVITY * dt * dt;
    proj.vy += GRAVITY * dt;

    // Out of screen bounds
    if (proj.x < 0 || proj.x >= SCREEN_W || proj.y >= SCREEN_H) {
        proj.active = false;
        return false;
    }
    // Hit terrain
    int ix = (int)proj.x;
    if (proj.y >= getTerrainY(ix)) {
        proj.y = getTerrainY(ix);
        proj.active = false;
        return false;
    }
    return true;
}

// Pre-compute arc preview dots for HUD display
void computeArc(Projectile& proj,
                float startX, float startY,
                int angleDeg, int power,
                int direction)
{
    float rad   = angleDeg * DEG_TO_RAD;
    float speed = (power / 100.0f) * MAX_SPEED_PPS;
    float vx    = direction * speed * cos(rad);
    float vy    = -speed * sin(rad);

    float dt = 0.05f;  // simulate 0.05 s per step (1.5 s total)
    float px = startX, py = startY, pvy = vy;

    for (int i = 0; i < Projectile::ARC_STEPS; i++) {
        px  += vx * dt;
        py  += pvy * dt + 0.5f * GRAVITY * dt * dt;
        pvy += GRAVITY * dt;
        proj.arcX[i] = px;
        proj.arcY[i] = py;
        // Stop arc if it hits terrain or goes off screen
        if (px < 0 || px >= SCREEN_W || py >= SCREEN_H) {
            // Fill rest with last valid
            for (int j = i + 1; j < Projectile::ARC_STEPS; j++) {
                proj.arcX[j] = proj.arcX[i];
                proj.arcY[j] = proj.arcY[i];
            }
            break;
        }
        int ix = (int)px;
        if (py >= getTerrainY(ix)) break;
    }
    proj.arcReady = true;
}

// Check if projectile hit a tank (bounding box collision)
bool checkTankHit(const Projectile& proj, float tankX, float tankY, int& dmg) {
    float dx = abs(proj.x - tankX);
    float dy = abs(proj.y - tankY);
    if (dx < TANK_W && dy < TANK_H + 4) {
        dmg = random(20, 40);  // random damage 20-40
        return true;
    }
    // Splash damage (close but not direct hit)
    float dist = sqrt(dx*dx + dy*dy);
    if (dist < TANK_W * 2) {
        dmg = random(5, 15);
        return true;
    }
    return false;
}