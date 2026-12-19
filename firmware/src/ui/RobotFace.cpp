/**
 * @file RobotFace.cpp
 */

#include "RobotFace.h"

#if !defined(FACE_WATCH)

#include <AnimatedGIF.h>
#include <Arduino.h>

#include <new>

namespace {
constexpr uint16_t kGifBg = 0x0863;             // (10,14,26): the GIFs' own background
constexpr uint16_t kGifBgSwapped = 0x6308;      // the same, in the frame buffer's byte order
constexpr size_t kMaxFile = 1024 * 1024;
constexpr uint32_t kRetryMs = 10000, kWaveMs = 2000;

const char* gifFor(AvatarState state, Emotion expr, bool exprActive) {
    if (state == AVATAR_SLEEP) return "sleepy";
    if (state == AVATAR_ERROR) return "confused";
    if (exprActive) {
        switch (expr) {
            case Emotion::Happy: return "happy";
            case Emotion::Excited: return "laughing";
            case Emotion::Love:
            case Emotion::Shy: return "loving";
            case Emotion::Sad: return "sad";
            case Emotion::Worried:
            case Emotion::Confused: return "confused";
            case Emotion::Angry: return "angry";
            case Emotion::Surprised: return "surprised";
            case Emotion::Sleepy: return "sleepy";
            case Emotion::Thinking:
            case Emotion::Curious: return "thinking";
            case Emotion::Wink: return "blink";
            default: break;
        }
    }
    switch (state) {
        case AVATAR_LISTENING: return "listening";
        case AVATAR_SPEAKING: return "speaking";
        case AVATAR_THINKING:
        case AVATAR_CONNECTING: return "thinking";
        default: return "idle";
    }
}
}  // namespace

void RobotFace::update(AvatarState state, Emotion expr, bool exprActive, bool poke, uint32_t now) {
    if (poke && state != AVATAR_SLEEP) _waveUntil = now + kWaveMs;
    const char* want = (int32_t)(_waveUntil - now) > 0 ? "wave" : gifFor(state, expr, exprActive);
    if (strcmp(want, _name) != 0) {
        if ((int32_t)(now - _retryAt) < 0) return;  // no card: do not hit it on every frame
        if (!load(want, now)) return;
    }
    if (_ready && (int32_t)(now - _nextFrame) >= 0) nextFrame(now);
}

bool RobotFace::load(const char* name, uint32_t now) {
    char path[48];
    snprintf(path, sizeof(path), "/sdcard/javit/%s.gif", name);
    FILE* f = fopen(path, "rb");
    uint8_t* data = nullptr;
    long size = 0;
    if (f) {
        if (fseek(f, 0, SEEK_END) == 0) size = ftell(f);
        if (size > 0 && (size_t)size <= kMaxFile && fseek(f, 0, SEEK_SET) == 0) data = (uint8_t*)ps_malloc(size);
        if (data && fread(data, 1, size, f) != (size_t)size) {
            free(data);
            data = nullptr;
        }
        fclose(f);
    }
    if (!_frame) _frame = (uint16_t*)ps_malloc(kW * kH * sizeof(uint16_t));
    if (!_gif) {
        void* mem = ps_malloc(sizeof(AnimatedGIF));
        if (mem) _gif = new (mem) AnimatedGIF();
    }
    if (data && _frame && _gif) {
        if (_ready) _gif->close();
        _ready = false;
        free(_file);
        _file = data;
        _gif->begin(GIF_PALETTE_RGB565_BE);
        if (_gif->open(_file, (int)size, onLine)) {
            for (int i = 0; i < kW * kH; i++) _frame[i] = kGifBgSwapped;
            snprintf(_name, sizeof(_name), "%s", name);
            _ready = true;
            _nextFrame = now;
            Serial.printf("[Robot] %s\n", path);
            return true;
        }
    } else {
        free(data);
    }
    // keep what is playing (if anything) and try again later
    _retryAt = now + kRetryMs;
    Serial.printf("[Robot] cannot load %s\n", path);
    return false;
}

void RobotFace::nextFrame(uint32_t now) {
    int delayMs = 0;
    const int more = _gif->playFrame(false, &delayMs, this);
    if (more <= 0) _gif->reset();  // loop
    _nextFrame = now + (delayMs > 20 ? delayMs : 100);
}

void RobotFace::onLine(gif_draw_tag* d) {
    RobotFace* self = (RobotFace*)d->pUser;
    const int y = d->iY + d->y;
    if (y < 0 || y >= kH || d->iX < 0 || d->iX >= kW) return;
    const int w = d->iX + d->iWidth > kW ? kW - d->iX : d->iWidth;
    uint16_t* out = self->_frame + y * kW + d->iX;
    for (int x = 0; x < w; x++) {
        const uint8_t p = d->pPixels[x];
        if (d->ucHasTransparency && p == d->ucTransparent) {
            if (d->ucDisposalMethod == 2) out[x] = kGifBgSwapped;
            continue;
        }
        out[x] = d->pPalette[p];
    }
}

void RobotFace::draw(LGFX_Sprite& c, bool subtitle) const {
#if defined(LCD_PORTRAIT_PANEL)
    (void)subtitle;  // the subtitle sits in the free top of the picture: the robot never moves
    c.pushImage(0, 0, kW, kH, (const lgfx::swap565_t*)_frame);
#else
    c.fillScreen(kGifBg);
    // the subtitle band covers the bottom of the screen: lift the robot so that the face stays visible
    c.pushImage((ui::W - kW) / 2, subtitle ? -24 : 4, kW, kH, (const lgfx::swap565_t*)_frame);
#endif
}

#endif  // !FACE_WATCH
