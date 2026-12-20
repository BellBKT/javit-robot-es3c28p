/**
 * @file LineArtFace.cpp
 */

#include "LineArtFace.h"

#if defined(LCD_PORTRAIT_PANEL)

#include <Arduino.h>
#include <sys/stat.h>

namespace {
constexpr uint32_t kRetryMs = 3000;      // the card may not be mounted yet at boot
constexpr uint32_t kBlinkMs = 180;       // lids down and up
float clamp01(float v) { return v < 0 ? 0 : (v > 1 ? 1 : v); }
}  // namespace

void LineArtFace::load(uint32_t now) {
    _retryAt = now + kRetryMs;
    const char* path = "/sdcard/javit/lineart.565";
    struct stat st;
    if (stat(path, &st) != 0 || (size_t)st.st_size != lineart::kFileBytes) return;  // missing / not this picture
    uint16_t* buf = (uint16_t*)ps_malloc(lineart::kFileBytes);
    if (!buf) return;
    FILE* f = fopen(path, "rb");
    if (!f || fread(buf, 1, lineart::kFileBytes, f) != lineart::kFileBytes) {
        if (f) fclose(f);
        free(buf);
        return;
    }
    fclose(f);
    _base = buf;
    Serial.printf("[Art] %s loaded (%u KB)\n", path, (unsigned)(lineart::kFileBytes / 1024));
}

void LineArtFace::update(AvatarState state, float micLevel, float speechLevel, uint32_t now) {
    if (!_base) {
        if ((int32_t)(now - _retryAt) >= 0) load(now);
        if (!_base) return;
    }
    const float t = now / 1000.0f;
    lineart::Params p;
    switch (state) {
        case AVATAR_LISTENING:  // eyes bright, the reactor beats a little faster
            p.eyeGain = 430 + (int)(clamp01(micLevel * 8.0f) * 70.0f);
            p.reactGain = 200 + (int)(80.0f * sinf(t * 5.0f));
            break;
        case AVATAR_THINKING:
        case AVATAR_CONNECTING:  // eyes flicker, a highlight turns round the reactor
            p.eyeGain = 190 + (int)(90.0f * sinf(t * 7.0f));
            p.reactGain = 320;
            p.spin = true;
            p.spinPhase = t * 4.0f;
            break;
        case AVATAR_SPEAKING: {  // the lower plate follows the voice, the reactor beats with it
            const float lv = clamp01(speechLevel * 3.0f);
            p.eyeGain = 320;
            p.jaw = (int)(lv * 3.4f);
            p.reactGain = 120 + (int)(300.0f * lv);
            break;
        }
        case AVATAR_SLEEP:
            p.eyeGain = 70;
            p.reactGain = -120 + (int)(40.0f * sinf(t * 1.5f));
            break;
        case AVATAR_ERROR:
            p.eyeGain = 140 + (int)(100.0f * sinf(t * 14.0f));
            p.reactGain = -60;
            break;
        default:  // idle: slow breathing
            p.eyeGain = 256 + (int)(30.0f * sinf(t * 2.1f));
            p.reactGain = 90 + (int)(90.0f * sinf(t * 1.96f));
            break;
    }
    // a blink every 2.5-6 s (not while asleep)
    if (state != AVATAR_SLEEP) {
        if (_nextBlink == 0) _nextBlink = now + 2500;
        if (!_blinkStart && (int32_t)(now - _nextBlink) >= 0) _blinkStart = now ? now : 1;
        if (_blinkStart) {
            const uint32_t k = now - _blinkStart;
            if (k >= kBlinkMs) {
                _blinkStart = 0;
                _nextBlink = now + 2500 + esp_random() % 3500;
            } else {
                const float ph = (float)k / kBlinkMs;  // 0..1: closes, then opens
                p.blink = (int)(100.0f * (ph < 0.5f ? ph * 2.0f : (1.0f - ph) * 2.0f));
            }
        }
    } else {
        p.blink = 100;
    }
    _p = p;
}

void LineArtFace::draw(LGFX_Sprite& c) const {
    if (!_base) return;
    uint16_t* buf = (uint16_t*)c.getBuffer();
    if (!buf) return;
    lineart::compose(_base, buf + kY * ui::W + kX, ui::W, _p);
}

#endif  // LCD_PORTRAIT_PANEL
