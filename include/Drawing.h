#pragma once
#include <M5Core2.h>
#include "GameDefs.h"
#include "Physics.h"

// ── Draw a tank body + barrel ─────────────────────────────────────────────────
void drawTank(TFT_eSprite& spr, const Player& p) {
    int tx = (int)p.x;
    int ty = (int)p.y;

    // Body (rounded rect)
    spr.fillRoundRect(tx - TANK_W/2, ty - TANK_H, TANK_W, TANK_H, 4, p.color);
    spr.drawRoundRect(tx - TANK_W/2, ty - TANK_H, TANK_W, TANK_H, 4, COL_WHITE);

    // Turret dome
    spr.fillCircle(tx, ty - TANK_H - 3, 7, p.color);
    spr.drawCircle(tx, ty - TANK_H - 3, 7, COL_WHITE);

    // Tracks
    spr.fillRect(tx - TANK_W/2 - 2, ty - 5, TANK_W + 4, 5, 0x4208);
    for (int i = -TANK_W/2; i < TANK_W/2; i += 5)
        spr.drawFastVLine(tx + i, ty - 5, 5, COL_BLACK);

    // Barrel
    float rad = p.angle * DEG_TO_RAD;
    int bx = tx + (int)(p.dir * BARREL_LEN * cos(rad));
    int by = (ty - TANK_H - 3) - (int)(BARREL_LEN * sin(rad));
    spr.drawLine(tx, ty - TANK_H - 3, bx, by, COL_BARREL);
    spr.drawLine(tx + p.dir, ty - TANK_H - 3, bx + p.dir, by, COL_BARREL); // thick
}

// ── HP bar above tank ─────────────────────────────────────────────────────────
void drawHPBar(TFT_eSprite& spr, const Player& p) {
    int tx = (int)p.x;
    int ty = (int)p.y - TANK_H - 18;
    int barW = 40;
    int fillW = (int)(barW * p.hp / 100.0f);
    uint16_t col = (p.hp > 50) ? 0x07E0 : (p.hp > 25) ? 0xFFE0 : 0xF800;
    spr.fillRect(tx - barW/2, ty, barW, 5, 0x4208);
    spr.fillRect(tx - barW/2, ty, fillW, 5, col);
    spr.drawRect(tx - barW/2, ty, barW, 5, COL_WHITE);
}

// ── Draw player name label ────────────────────────────────────────────────────
void drawPlayerLabel(TFT_eSprite& spr, const Player& p) {
    spr.setTextColor(p.color, COL_SKY);
    spr.setTextSize(1);
    spr.setCursor((int)p.x - 12, (int)p.y - TANK_H - 28);
    spr.print(p.name);
}

// ── Draw bottom HUD bar ────────────────────────────────────────────────────────
void drawHUD(TFT_eSprite& spr, const Player& current) {
    // Semi-transparent black band at bottom
    spr.fillRect(0, SCREEN_H - 36, SCREEN_W, 36, 0x1082);

    // Angle
    spr.setTextColor(COL_WHITE, 0x1082);
    spr.setTextSize(1);
    spr.setCursor(4, SCREEN_H - 32);
    spr.printf("Angle: %3d", current.angle);

    // Power bar
    spr.setCursor(4, SCREEN_H - 20);
    spr.print("Power:");
    int barX = 46, barY = SCREEN_H - 22, barW = 120, barH = 10;
    spr.fillRect(barX, barY, barW, barH, COL_POWER_BG);
    int fillW = (int)(barW * current.power / 100.0f);
    uint16_t pCol = (current.power < 40) ? 0x07E0 : (current.power < 70) ? 0xFFE0 : 0xF800;
    spr.fillRect(barX, barY, fillW, barH, pCol);
    spr.drawRect(barX, barY, barW, barH, COL_WHITE);
    spr.setCursor(barX + barW + 4, barY);
    spr.printf("%3d%%", current.power);

    // Controls hint
    spr.setCursor(4, SCREEN_H - 8);
    spr.setTextColor(0xAD75, 0x1082);
    spr.print("JoyY=Angle  JoyX=Power  A=Fire  Start=Pass");
}

// ── Draw trajectory arc preview ────────────────────────────────────────────────
void drawArc(TFT_eSprite& spr, const Projectile& proj) {
    if (!proj.arcReady) return;
    for (int i = 0; i < Projectile::ARC_STEPS; i++) {
        int px = (int)proj.arcX[i];
        int py = (int)proj.arcY[i];
        if (px < 0 || px >= SCREEN_W || py < 0 || py >= SCREEN_H) continue;
        // Fade from bright to dim
        uint16_t col = (i < 10) ? 0xFFFF : (i < 20) ? 0xC618 : 0x6318;
        spr.drawPixel(px, py, col);
        if (i % 3 == 0) spr.drawPixel(px+1, py, col); // slightly thicker
    }
}

// ── Draw projectile bullet ─────────────────────────────────────────────────────
void drawBullet(TFT_eSprite& spr, const Projectile& proj) {
    if (!proj.active) return;
    spr.fillCircle((int)proj.x, (int)proj.y, 3, COL_BULLET);
    spr.drawCircle((int)proj.x, (int)proj.y, 3, COL_WHITE);
}

// ── Draw explosion ─────────────────────────────────────────────────────────────
void drawExplosion(TFT_eSprite& spr, int cx, int cy, int frame) {
    // frame 0..9
    int r1 = frame * 4;
    int r2 = frame * 2;
    uint16_t c1 = (frame < 5) ? 0xFFE0 : 0xFD20;
    uint16_t c2 = 0xF800;
    spr.fillCircle(cx, cy, r1, c1);
    spr.fillCircle(cx, cy, r2, c2);
    spr.fillCircle(cx, cy, r2/2, 0xFFFF);
    // Sparks
    for (int i = 0; i < 8; i++) {
        float ang = (i / 8.0f) * TWO_PI + frame * 0.3f;
        int sx = cx + (int)((r1 + 4) * cos(ang));
        int sy = cy + (int)((r1 + 4) * sin(ang));
        spr.drawPixel(sx, sy, 0xFFFF);
    }
}

// ── Start screen ───────────────────────────────────────────────────────────────
void drawStartScreen(TFT_eSprite& spr) {
    spr.fillSprite(COL_SKY);

    // Title
    spr.setTextSize(3);
    spr.setTextColor(0xFFE0, COL_SKY);
    spr.setCursor(50, 30);
    spr.print("TANK WARS");

    // Decorative tanks
    spr.setTextSize(1);
    // Blue tank silhouette left
    spr.fillRect(30, 145, 50, 20, COL_TANK_A);
    spr.fillCircle(55, 140, 12, COL_TANK_A);
    spr.drawLine(55, 140, 80, 120, COL_WHITE);
    // Red tank silhouette right
    spr.fillRect(240, 145, 50, 20, COL_TANK_B);
    spr.fillCircle(265, 140, 12, COL_TANK_B);
    spr.drawLine(265, 140, 240, 120, COL_WHITE);
    // Ground
    spr.fillRect(0, 165, SCREEN_W, SCREEN_H - 165, COL_TERRAIN);
    spr.drawFastHLine(0, 165, SCREEN_W, COL_GROUND);

    // Explosion in middle
    spr.fillCircle(160, 140, 18, 0xFD20);
    spr.fillCircle(160, 140, 10, 0xFFE0);
    spr.fillCircle(160, 140, 5,  0xFFFF);

    // "Tap to Start" button
    spr.fillRoundRect(90, 188, 140, 36, 8, 0x07E0);
    spr.drawRoundRect(90, 188, 140, 36, 8, COL_WHITE);
    spr.setTextSize(2);
    spr.setTextColor(COL_BLACK, 0x07E0);
    spr.setCursor(102, 198);
    spr.print("TAP START");

    // Sub-title
    spr.setTextSize(1);
    spr.setTextColor(0xAD75, COL_SKY);
    spr.setCursor(55, 85);
    spr.print("Multiplayer Turn-Based Artillery");
    spr.setCursor(75, 100);
    spr.print("Aim  |  Fire  |  Destroy!");
}

// ── "Pass device" screen ──────────────────────────────────────────────────────
void drawPassScreen(TFT_eSprite& spr, const char* nextPlayer, uint16_t col) {
    spr.fillSprite(COL_BLACK);
    spr.setTextColor(col, COL_BLACK);
    spr.setTextSize(2);
    spr.setCursor(30, 60);
    spr.print("Hand device to:");
    spr.setTextSize(3);
    spr.setCursor(70, 100);
    spr.print(nextPlayer);
    spr.setTextSize(1);
    spr.setTextColor(COL_WHITE, COL_BLACK);
    spr.setCursor(40, 160);
    spr.print("(Cover screen while passing)");
    // Tap button
    spr.fillRoundRect(90, 188, 140, 36, 8, col);
    spr.drawRoundRect(90, 188, 140, 36, 8, COL_WHITE);
    spr.setTextSize(2);
    spr.setTextColor(COL_BLACK, col);
    spr.setCursor(110, 198);
    spr.print("READY");
}

// ── Game Over screen ──────────────────────────────────────────────────────────
void drawGameOverScreen(TFT_eSprite& spr, const char* winner, uint16_t winCol) {
    spr.fillSprite(COL_BLACK);
    // Flashing winner text
    spr.setTextColor(winCol, COL_BLACK);
    spr.setTextSize(3);
    spr.setCursor(50, 50);
    spr.print(winner);
    spr.setTextSize(2);
    spr.setCursor(60, 100);
    spr.print("WINS THE BATTLE!");
    spr.setTextSize(1);
    spr.setTextColor(0xAD75, COL_BLACK);
    spr.setCursor(60, 140);
    spr.print("Enemy tank destroyed!");

    // Play again button
    spr.fillRoundRect(80, 188, 160, 36, 8, 0x07E0);
    spr.drawRoundRect(80, 188, 160, 36, 8, COL_WHITE);
    spr.setTextSize(2);
    spr.setTextColor(COL_BLACK, 0x07E0);
    spr.setCursor(90, 198);
    spr.print("PLAY AGAIN");
}