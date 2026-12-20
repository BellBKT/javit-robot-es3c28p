/**
 * @file LineArtFace.h
 * @brief The line-art JAVIT (portrait build): ONE picture from the SD card (/sdcard/javit/lineart.565, 194x172
 *        big-endian RGB565, 65 KB) with the eyes, the lower face plate and the arc reactor changed on top of it.
 *        No second frame buffer: LineArtFx draws straight into the canvas. Missing file: ready() stays false and
 *        the caller uses the GIF robot. UI task only.
 */

#pragma once

#include <LovyanGFX.hpp>

#include "UiManager.h"

#if defined(LCD_PORTRAIT_PANEL)

#include "LineArtFx.h"

class LineArtFace {
public:
    static constexpr int kX = (240 - lineart::kW) / 2, kY = 28;  // under the status row, centred
    static constexpr int kBottom = kY + lineart::kH;             // the text area starts under this line

    void update(AvatarState state, float micLevel, float speechLevel, uint32_t now);
    bool ready() const { return _base != nullptr; }
    void draw(LGFX_Sprite& c) const;

private:
    uint16_t* _base = nullptr;  // PSRAM, kW x kH, big-endian
    lineart::Params _p;
    uint32_t _retryAt = 0, _nextBlink = 0, _blinkStart = 0;

    void load(uint32_t now);
};

#endif  // LCD_PORTRAIT_PANEL
