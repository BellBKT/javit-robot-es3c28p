/**
 * @file FaceScreen.h
 * @brief Home screen: animated eyes, status icons, Thai subtitles, settings gear
 * @see wiki/06-Avatar-and-Thai-UI.md
 *
 *   ┌──────────────────────────────────────────┐
 *   │ (🎤) ▂▄▆        14:05          95% ▮  ⚙  │  mic button + status (22 px)
 *   │                                          │
 *   │        ████            ████              │  eyes (move up while a
 *   │        ████            ████              │  subtitle is shown)
 *   │                                          │
 *   │  ผมจำได้ว่าคุณชอบกาแฟดำไม่ใส่น้ำตาล          │  subtitle, 2 lines
 *   │                                 (💬) (♫) │  language modes + radio / MP3 (hidden under a subtitle)
 *   └──────────────────────────────────────────┘
 *
 * Touch: mic = mic on/off · gear = settings menu · ♫ (bottom right) = radio / MP3 player ·
 *        tap elsewhere = stop speaking / wake / poke / retry after a pause · long press = new session
 */

#pragma once

#include <functional>

#include "../util/Deadline.h"
#include "Emotion.h"
#include "Eyes.h"
#include "FactBox.h"
#include "UiManager.h"
#if defined(FACE_WATCH)
#include "WaveOrb.h"
#else
#include "LineArtFace.h"
#include "RobotFace.h"
#endif

class FaceScreen : public Screen {
public:
    void begin(std::function<void()> openMenu, std::function<void()> openRadio = nullptr);
    /** T141: the bell next to Wi-Fi (shown while reminders / timers / price alerts are set) opens this. */
    void setOpenAlerts(std::function<void()> open) { _openAlerts = open; }
    /** T230: the Wi-Fi corner (240x240 face) opens this. */
    void setOpenWifi(std::function<void()> open) { _openWifi = open; }
    /** T238: the language modes' button (bottom row, left of the player's; not on the 240x240 face). */
    void setOpenLanguage(std::function<void()> open) { _openLang = open; }

    // ---- Thread-safe (called from the agent task) ----
    void setState(AvatarState s);
    void setStatus(const UiStatus& s);
    void pushTranscript(char role, const char* fragment);  // 'u' user, 'a' assistant
    void setSystemText(const char* text, uint32_t holdMs = 8000);
    void setHint(const char* text, uint32_t durationMs);
    void setExpression(Emotion e, uint32_t holdMs);
    void setSpeechLevel(float level) { _speechLevel = level; }
    /** T230: the mic level - the sound-wave circle moves with it while listening (the eyes ignore it). */
    void setMicLevel(float level) { _micLevel = level; }
    void setEyeColor(uint16_t c) {
#if defined(LCD_SQUARE_PANEL)
        _eyeColor = c;  // the clock's "follow eye color"
#endif
        _eyes.setColor(c);
    }
    /** T236 (240x240 face): 0 the sound-wave circle, 1 the eyes (Settings::faceTheme).
     *  Portrait ES3C28P: 0 Classic (LineArtFace / lineart.565), 1 Robot (RobotFace / GIF stream). */
    void setFaceTheme(uint8_t t) {
#if defined(FACE_WATCH)
        _eyesFace = t == 1;
#elif defined(LCD_PORTRAIT_PANEL)
        _faceTheme = t == 1 ? 1 : 0;
#else
        (void)t;
#endif
    }
#if defined(FACE_WATCH)
    /** T230: the IMU's tilt (-1..1 each way, logical screen axes) shifts the circle a little. */
    void setTilt(float x, float y) { _orb.setTilt(x, y); }
#else
    void setTilt(float, float) {}
#endif
    void poke() {  // bouncy reaction to a tap (applied in tick)
        _pokePending = true;
        _lastActive = millis();
    }
    /** T230: nothing moves fast on the face (idle / asleep / error, no touch or poke for 3 s, the corners hidden): the
     *  UI task draws it at a lower frame rate - the slow idle waves look the same, the board runs cooler. */
    bool calm(uint32_t now) const {
#if defined(FACE_WATCH)
        if (_eyesFace && _state != AVATAR_SLEEP) return false;  // T236: a blink at 10 fps looks broken
#endif
#if defined(LCD_PORTRAIT_PANEL)
        if (_art.ready()) return !_powerSave;  // the line-art face only breathes: 10 fps in every state
#endif
        return (_state == AVATAR_IDLE || _state == AVATAR_SLEEP || _state == AVATAR_ERROR) && now - _lastActive > 3000 &&
               (int32_t)(_cornersUntil - now) <= 0 && !_powerSave;
    }
    /** Power save: a dim clock face instead of the eyes (the agent also lowers the backlight). */
    void setPowerSave(bool on) { _powerSave = on; }
    bool powerSave() const { return _powerSave; }
    /** Keep the corner status icons visible whenever AI is awake (for square boards without touch, e.g. sp154). */
    void setAlwaysShowStatus(bool on) { _alwaysShowStatus = on; }
    /** Lightweight hash of everything drawClock() displays — skips redundant SPI redraws in power save. */
    uint32_t clockSignature(uint32_t now) const;

    // ---- Screen ----
    void onTouch(const TouchEvent& e) override;
    void tick(uint32_t now, float dt) override;
    void draw(LGFX_Sprite& c) override;

    Eyes& eyes() { return _eyes; }

private:
#if defined(LCD_SQUARE_PANEL)
    uint16_t _eyeColor = ui::ACCENT;
#endif
#if defined(FACE_WATCH)
    WaveOrb _orb;
    volatile bool _eyesFace = false;  // T236: the eyes instead of the sound-wave circle
#endif
    Eyes _eyes;
#if !defined(FACE_WATCH)
    RobotFace _robot;  // JAVIT: GIFs from the SD card, the eyes when there are none
#endif
#if defined(LCD_PORTRAIT_PANEL)
    LineArtFace _art;  // the line-art JAVIT (one picture + effects); the GIF robot only when its file is missing or selected
    volatile uint8_t _faceTheme = 0;  // 0 = Classic (LineArtFace), 1 = Robot (RobotFace GIF)
    bool artMode() const { return _art.ready(); }
#else
    static constexpr bool artMode() { return false; }
#endif
    // where the text goes: under the line-art picture (3 lines) or over the GIF robot's free top (2 lines)
    int subY() const;
    int subLines() const;
    int subLineH() const;
    int factsY() const;
    int radioLineY() const;
    std::function<void()> _openMenu, _openRadio, _openAlerts, _openWifi, _openLang;
    // T230 (240x240 face): the four corner icons show on a tap and hide again after kCornersMs
    // (on no-touch square boards like sp154, _alwaysShowStatus keeps them visible whenever AI is awake)
    uint32_t _cornersUntil = 0;
    volatile bool _alwaysShowStatus = false;
    volatile uint32_t _lastActive = 0;  // the last touch / poke (calm())
    bool cornersVisible() const {
        return (_alwaysShowStatus && _state != AVATAR_SLEEP) || (int32_t)(_cornersUntil - _now) > 0 ||
               _state == AVATAR_SETUP;  // setup: the gear must be findable
    }
    void drawCorners(LGFX_Sprite& c);
    volatile bool _bellShown = false;  // T141: the alerts bell drawn (top left, after Wi-Fi)
    SemaphoreHandle_t _lock = nullptr;

    volatile AvatarState _state = AVATAR_BOOT;
    volatile float _speechLevel = 0;
    volatile float _micLevel = 0;
    volatile bool _pokePending = false;
    volatile bool _powerSave = false;
    void drawClock(LGFX_Sprite& c);
#if defined(LCD_PORTRAIT_PANEL)
    void drawClockSq(LGFX_Sprite& c);  // the 240x240 watch clock, drawn into a square sprite and centred
#endif
    void drawRadioIcon(LGFX_Sprite& c, int cx, int cy, uint16_t color);
    void drawRadioButton(LGFX_Sprite& c, int cx, int cy, bool active);
    void drawLangButton(LGFX_Sprite& c, int cx, int cy);  // T238
    UiStatus _status;

    static constexpr size_t kTextCap = 512;
    char _text[kTextCap] = "";
    char _role = 's';
    deadline::Timer _textTimer;   // subtitle shown until it runs out ...
    bool _textForever = false;    // ... or for good (setSystemText with holdMs 0: errors, setup hints)
    bool _textDirty = false;
    FactBox _facts;               // T226: the numbers being said, floating under the eyes (UI task)
    bool _newTurn = false;        // T226: pushTranscript started the text afresh (tick resets _facts)
    char _hint[96] = "";
    deadline::Timer _hintTimer;
    Emotion _expr = Emotion::Neutral;
    deadline::Timer _exprTimer;
    uint32_t _now = 0;

    // Layout cache (UI task)
    char _render[kTextCap] = "";
    char _renderRole = 's';
    struct Line { uint16_t start, len; };
    Line _lines[3];  // T230: 3 smaller lines on the 240x240 panel, 2 elsewhere
    int _lineCount = 0;
    bool _subtitleVisible = false;
    volatile bool _radioShown = false;     // "now playing" line drawn (tap on it opens the radio player)
    volatile bool _langBtnShown = false;   // T238: the language modes' button drawn
    volatile bool _radioBtnShown = false;  // radio/MP3 shortcut button drawn (bottom right)
    volatile bool _micShown = false;       // mic button drawn (bottom left, hidden under subtitles)

    void layout();
    void tickEyes(uint32_t now, float dt, Emotion expr, bool exprActive, float centerY);
    void drawStatus(LGFX_Sprite& c, const UiStatus& s);
    void drawGear(LGFX_Sprite& c, int cx, int cy, uint16_t color);
    void drawMic(LGFX_Sprite& c, int cx, int cy, bool muted, bool hearing);
};

extern FaceScreen gFace;
