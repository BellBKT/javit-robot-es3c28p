/**
 * @file RobotFace.h
 * @brief JAVIT robot character played from GIF files on the SD card (/sdcard/javit/<name>.gif), drawn instead of the
 *        eyes on the 320x240 face. No card or no usable file: ready() stays false and the caller draws the eyes.
 *        UI task only.
 */

#pragma once

#include <LovyanGFX.hpp>

#include "Emotion.h"
#include "UiManager.h"

class AnimatedGIF;
struct gif_draw_tag;

class RobotFace {
public:
    void update(AvatarState state, Emotion expr, bool exprActive, bool poke, uint32_t now);
    bool ready() const { return _ready; }
    void draw(LGFX_Sprite& c, bool subtitle) const;

private:
#if defined(LCD_PORTRAIT_PANEL)
    static constexpr int kW = 240, kH = 320;  // the whole screen: the GIF carries its own background
#else
    static constexpr int kW = 160, kH = 232;
#endif

    AnimatedGIF* _gif = nullptr;
    uint8_t* _file = nullptr;    // the current GIF, whole file in PSRAM
    bool _fileOwned = true;      // false: _file is one of the resident _hot[] copies
    static constexpr int kHot = 4;  // idle, listening, speaking, thinking stay in PSRAM: switching must not wait for the card
    uint8_t* _hot[kHot] = {};
    size_t _hotSize[kHot] = {};
    uint32_t _nextPreload = 0;
    uint16_t* _frame = nullptr;  // kW x kH, big-endian RGB565 (the sprite's order)
    char _name[12] = "";
    bool _ready = false;
    uint32_t _nextFrame = 0, _retryAt = 0, _waveUntil = 0;

    bool load(const char* name, uint32_t now);
    void preloadOne(uint32_t now);
    void nextFrame(uint32_t now);
    static void onLine(gif_draw_tag* d);
};
