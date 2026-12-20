/**
 * @file LineArtFace.cpp
 */

#include "LineArtFace.h"

#if defined(LCD_PORTRAIT_PANEL)

#include <Arduino.h>
#include <sys/stat.h>

#include "../system/Storage.h"

namespace {
constexpr uint32_t kRetryMs = 3000;      // the card may not be mounted yet at boot
constexpr uint32_t kBlinkMs = 180;       // lids down and up
float clamp01(float v) { return v < 0 ? 0 : (v > 1 ? 1 : v); }
}  // namespace

void LineArtFace::load(uint32_t now) {
    _retryAt = now + kRetryMs;
    const char* path = "/sdcard/javit/lineart.565";
    Storage::SdGuard guard;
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

void LineArtFace::release() {
    if (_base) {
        free(_base);
        _base = nullptr;
    }
    _retryAt = 0;
}

void LineArtFace::update(AvatarState state, float micLevel, float speechLevel, uint32_t now) {
    if (!_base) {
        if ((int32_t)(now - _retryAt) >= 0) load(now);
        if (!_base) return;
    }
    const float t = now / 1000.0f;
    _state = state;
    _mic = micLevel;
    _speech = speechLevel;
    _t = now;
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

void LineArtFace::drawHud(LGFX_Sprite& c, const lgfx::IFont* font) const {
    constexpr int kCx = 44, kCy = 240, kR = 30;  // radar: y 210..270, between the picture and the buttons (y 276+)
    const uint16_t cyan = c.color565(0, 200, 255), dim = c.color565(0, 70, 100), red = c.color565(255, 60, 40);
    const float t = _t / 1000.0f;
    const bool asleep = _state == AVATAR_SLEEP;
    const bool busy = _state == AVATAR_THINKING || _state == AVATAR_CONNECTING;
    const uint16_t col = asleep ? dim : cyan;

    for (int r = kR; r > 0; r -= 10) c.drawCircle(kCx, kCy, r, r == kR ? col : dim);
    c.drawFastHLine(kCx - kR, kCy, 2 * kR + 1, dim);
    c.drawFastVLine(kCx, kCy - kR, 2 * kR + 1, dim);
    if (!asleep) {  // the sweep: a bright line with two dimmer ones behind it; faster while thinking
        const float a0 = t * (busy ? 6.0f : 1.6f);
        for (int k = 0; k < 3; k++) {
            const float a = a0 - k * 0.22f;
            const uint16_t lc = k == 0 ? cyan : (k == 1 ? c.color565(0, 130, 175) : dim);
            c.drawLine(kCx, kCy, kCx + (int)(kR * cosf(a)), kCy + (int)(kR * sinf(a)), lc);
        }
        // one blip that fades as the sweep passes it
        c.fillCircle(kCx + 14, kCy - 12, 2, busy ? red : col);
    }

    // text: title + state
    const char* st = asleep ? "STANDBY" : busy ? "PROCESSING" : _state == AVATAR_LISTENING ? "LISTENING"
                                         : _state == AVATAR_SPEAKING ? "SPEAKING" : _state == AVATAR_ERROR ? "ERROR" : "READY";
    // (drawFitted keeps each line inside the 146 px between the radar and the screen edge)
    gUi.drawFitted(c, "JAVIT SYSTEM ONLINE", 86, 219, 146, font, col, textdatum_t::middle_left);
    gUi.drawFitted(c, st, 86, 241, 146, font, _state == AVATAR_ERROR ? red : cyan, textdatum_t::middle_left);

    // level wave under the text: 12 bars, driven by the mic (listening) or the voice (speaking), a small ripple otherwise
    const float lv = _state == AVATAR_LISTENING ? clamp01(_mic * 8.0f) : _state == AVATAR_SPEAKING ? clamp01(_speech * 3.0f) : 0.0f;
    for (int i = 0; i < 12; i++) {
        const float ripple = 0.5f + 0.5f * sinf(t * (busy ? 6.0f : 2.0f) + i * 0.7f);
        const int h = 2 + (int)((asleep ? 0.0f : (0.12f + 0.88f * lv)) * ripple * 14.0f);
        c.fillRect(88 + i * 12, 270 - h, 8, h, h > 6 ? cyan : dim);
    }
}

#endif  // LCD_PORTRAIT_PANEL
