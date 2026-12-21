#include "stark_hud.h"

#include <math.h>
#include <string.h>

namespace javit::ui {

namespace {
inline void putPx(uint16_t* fb, int x, int y, uint16_t col) {
    if (x >= 0 && x < kScreenW && y >= 0 && y < kScreenH) {
        fb[y * kScreenW + x] = col;
    }
}
}  // namespace

void StarkHudDraw::fillRect(uint16_t* fb, int x, int y, int w, int h, uint16_t col) {
    if (!fb || w <= 0 || h <= 0) return;
    int x0 = x < 0 ? 0 : x;
    int y0 = y < 0 ? 0 : y;
    int x1 = (x + w > kScreenW) ? kScreenW : (x + w);
    int y1 = (y + h > kScreenH) ? kScreenH : (y + h);
    for (int py = y0; py < y1; ++py) {
        uint16_t* row = fb + py * kScreenW + x0;
        for (int px = x0; px < x1; ++px) *row++ = col;
    }
}

void StarkHudDraw::drawHLine(uint16_t* fb, int x, int y, int w, uint16_t col) {
    fillRect(fb, x, y, w, 1, col);
}

void StarkHudDraw::drawVLine(uint16_t* fb, int x, int y, int h, uint16_t col) {
    fillRect(fb, x, y, 1, h, col);
}

void StarkHudDraw::clearGrid(uint16_t* fb, uint16_t bgCol, uint16_t gridCol) {
    fillRect(fb, 0, 0, kScreenW, kScreenH, bgCol);
    // ตารางเรดาร์ Stark HUD ระยะ 32x32 พิกเซล
    for (int y = kTopBarH; y < kScreenH; y += 32) drawHLine(fb, 0, y, kScreenW, gridCol);
    for (int x = 0; x < kScreenW; x += 32) drawVLine(fb, x, kTopBarH, kScreenH - kTopBarH, gridCol);
}

void StarkHudDraw::drawHudCard(uint16_t* fb, int x, int y, int w, int h, uint16_t borderCol) {
    fillRect(fb, x, y, w, h, kColPanel);
    drawHLine(fb, x, y, w, borderCol);
    drawHLine(fb, x, y + h - 1, w, borderCol);
    drawVLine(fb, x, y, h, borderCol);
    drawVLine(fb, x + w - 1, y, h, borderCol);

    // มุมตัดเรืองแสงสไตล์ Iron Man HUD (มุมบนซ้าย + มุมล่างขวา)
    constexpr int c = 14;
    fillRect(fb, x, y, c, 2, borderCol);
    fillRect(fb, x, y, 2, c, borderCol);
    fillRect(fb, x + w - c, y + h - 2, c, 2, borderCol);
    fillRect(fb, x + w - 2, y + h - c, 2, c, borderCol);
}

void StarkHudDraw::drawArcRings(uint16_t* fb, int cx, int cy, int radius, float angleRad, uint16_t accentCol) {
    // วงแหวนเรดาร์ชั้นนอก (เส้นประหมุนตามเวลา) และชั้นในสีทองอำพัน
    for (int deg = 0; deg < 360; deg += 2) {
        const float rad = (deg * 3.14159265f / 180.0f) + angleRad;
        if ((deg % 36) < 22) {
            const int px = cx + static_cast<int>(cosf(rad) * radius);
            const int py = cy + static_cast<int>(sinf(rad) * radius);
            putPx(fb, px, py, accentCol);
            putPx(fb, px + 1, py, accentCol);
        }
        if ((deg % 60) < 18) {
            const float radIn = -(deg * 3.14159265f / 180.0f) - angleRad * 1.4f;
            const int rIn = radius - 14;
            const int px = cx + static_cast<int>(cosf(radIn) * rIn);
            const int py = cy + static_cast<int>(sinf(radIn) * rIn);
            putPx(fb, px, py, kColGold);
        }
    }
}

void StarkHudDraw::drawEq15Bars(uint16_t* fb, int x, int y, int w, int h, const float gainsDb[15]) {
    drawHudCard(fb, x, y, w, h, kColCyan);
    const int pad = 14;
    const int innerW = w - pad * 2;
    const int innerH = h - pad * 2;
    const int colW = innerW / 15;

    for (int i = 0; i < 15; ++i) {
        const float norm = (gainsDb[i] + 12.0f) / 24.0f;  // 0..1
        const int barH = static_cast<int>(norm * (innerH - 8));
        const int bx = x + pad + i * colW + 8;
        const int bw = colW - 16;
        // รางสไลเดอร์
        fillRect(fb, bx + bw / 2 - 2, y + pad, 4, innerH, kColPanelHi);
        // แท่งค่า EQ
        const uint16_t col = gainsDb[i] >= 0 ? kColCyan : kColGold;
        fillRect(fb, bx, y + pad + (innerH - barH), bw, barH > 4 ? barH : 4, col);
    }
}

}  // namespace javit::ui
