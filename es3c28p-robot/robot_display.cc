#include "robot_display.h"

#include <esp_log.h>
#include <cstring>

#include "application.h"
#include "board.h"
#include "device_state.h"
#include "display/lvgl_display/lvgl_theme.h"
#include "config.h"

#define TAG "RobotDisplay"

LV_FONT_DECLARE(font_thai_16);  // Sarabun (OFL) 16px, Thai + ASCII, generated with lv_font_conv

namespace {
constexpr uint32_t kColIdle = 0x334155;
constexpr uint32_t kColListening = 0x00B4D8;
constexpr uint32_t kColSpeaking = 0x22C55E;
constexpr uint32_t kColConnecting = 0xF59E0B;
constexpr uint32_t kColPanelBg = 0x0F172A;
constexpr uint32_t kColBorder = 0x00B4D8;

struct Alias { const char* from; const char* to; };
// Server emotion names we do not draw separately -> closest animation we do have.
const Alias kAliases[] = {
    {"funny", "laughing"}, {"silly", "laughing"}, {"shocked", "surprised"},
    {"embarrassed", "confused"}, {"winking", "blink"}, {"cool", "idle"},
    {"relaxed", "idle"}, {"delicious", "happy"}, {"kissy", "loving"},
    {"confident", "happy"},
};
}  // namespace

RobotDisplay::RobotDisplay(esp_lcd_panel_io_handle_t panel_io, esp_lcd_panel_handle_t panel,
                           int width, int height, int offset_x, int offset_y,
                           bool mirror_x, bool mirror_y, bool swap_xy)
    : SpiLcdDisplay(panel_io, panel, width, height, offset_x, offset_y,
                    mirror_x, mirror_y, swap_xy) {
    // The robot UI is designed for a dark screen; the stock default theme is "light".
    current_theme_ = LvglThemeManager::GetInstance().GetTheme("dark");
}

lv_obj_t* RobotDisplay::MakeRoundButton(int x, int y, int size, uint32_t color) {
    lv_obj_t* b = lv_obj_create(lv_screen_active());
    lv_obj_set_size(b, size, size);
    lv_obj_set_pos(b, x, y);
    lv_obj_set_style_radius(b, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_bg_color(b, lv_color_hex(color), 0);
    lv_obj_set_style_bg_opa(b, LV_OPA_COVER, 0);
    lv_obj_set_style_border_color(b, lv_color_hex(0x64748B), 0);
    lv_obj_set_style_border_width(b, 1, 0);
    lv_obj_set_style_pad_all(b, 0, 0);
    lv_obj_set_scrollbar_mode(b, LV_SCROLLBAR_MODE_OFF);
    lv_obj_remove_flag(b, LV_OBJ_FLAG_SCROLLABLE);
    return b;
}

void RobotDisplay::SetupUI() {
    if (setup_ui_called_) {
        ESP_LOGW(TAG, "SetupUI() called multiple times, skipping duplicate call");
        return;
    }
    SpiLcdDisplay::SetupUI();  // creates all stock LVGL objects first

    DisplayLockGuard lock(this);
    auto* theme = static_cast<LvglTheme*>(current_theme_);
    const lv_font_t* font = theme->text_font()->font();

    // Same colour as the GIF background so the character box has no visible edge.
    lv_obj_set_style_bg_color(lv_screen_active(), lv_color_hex(0x0A0E1A), 0);
    if (container_) lv_obj_set_style_bg_color(container_, lv_color_hex(0x0A0E1A), 0);

    // 1) Character area (left): fixed 160x232, GIF frames are exactly this size.
    lv_obj_set_size(emoji_box_, kCharW, kCharH);
    lv_obj_align(emoji_box_, LV_ALIGN_BOTTOM_LEFT, 0, 0);
    lv_obj_remove_flag(emoji_box_, LV_OBJ_FLAG_SCROLLABLE);

    // 2) Stock bottom bar (single line chat) is replaced by our right-hand panel.
    if (bottom_bar_) lv_obj_add_flag(bottom_bar_, LV_OBJ_FLAG_HIDDEN);

    // 3) Status / notification text: keep it in the right half so it does not cover the robot.
    if (status_label_) {
        lv_obj_set_width(status_label_, 150);
        lv_obj_align(status_label_, LV_ALIGN_CENTER, 80, 0);
    }
    if (notification_label_) {
        lv_obj_set_width(notification_label_, 150);
        lv_obj_align(notification_label_, LV_ALIGN_CENTER, 80, 0);
    }

    // 4) Text panel (right): spoken text, scrolls to the newest line.
    text_panel_ = lv_obj_create(lv_screen_active());
    lv_obj_set_size(text_panel_, 148, 122);
    lv_obj_set_pos(text_panel_, 168, 28);
    lv_obj_set_style_radius(text_panel_, 10, 0);
    lv_obj_set_style_bg_color(text_panel_, lv_color_hex(kColPanelBg), 0);
    lv_obj_set_style_bg_opa(text_panel_, LV_OPA_90, 0);
    lv_obj_set_style_border_color(text_panel_, lv_color_hex(kColBorder), 0);
    lv_obj_set_style_border_width(text_panel_, 1, 0);
    lv_obj_set_style_pad_all(text_panel_, 6, 0);
    lv_obj_set_scrollbar_mode(text_panel_, LV_SCROLLBAR_MODE_OFF);
    lv_obj_set_scroll_dir(text_panel_, LV_DIR_VER);
    lv_obj_add_flag(text_panel_, LV_OBJ_FLAG_HIDDEN);  // shown once there is text

    text_label_ = lv_label_create(text_panel_);
    lv_obj_set_width(text_label_, 134);
    lv_label_set_long_mode(text_label_, LV_LABEL_LONG_WRAP);
    lv_obj_set_style_text_font(text_label_, &font_thai_16, 0);  // spoken text: Thai-capable font
    lv_obj_set_style_text_color(text_label_, lv_color_white(), 0);
    lv_label_set_text(text_label_, "");

    // 5) Buttons: [-]  (MIC)  [+]
    vol_minus_ = MakeRoundButton(168, 182, 36, kColIdle);
    lv_obj_t* lm = lv_label_create(vol_minus_);
    lv_label_set_text(lm, "-");
    lv_obj_set_style_text_font(lm, font, 0);
    lv_obj_set_style_text_color(lm, lv_color_white(), 0);
    lv_obj_center(lm);

    vol_plus_ = MakeRoundButton(280, 182, 36, kColIdle);
    lv_obj_t* lp = lv_label_create(vol_plus_);
    lv_label_set_text(lp, "+");
    lv_obj_set_style_text_font(lp, font, 0);
    lv_obj_set_style_text_color(lp, lv_color_white(), 0);
    lv_obj_center(lp);

    mic_btn_ = MakeRoundButton(214, 172, 56, kColIdle);
    lv_obj_set_style_outline_color(mic_btn_, lv_color_hex(kColListening), 0);
    lv_obj_set_style_outline_width(mic_btn_, 0, 0);
    lv_obj_set_style_outline_pad(mic_btn_, 2, 0);

    // Mic drawing built from plain shapes (no icon font dependency).
    mic_glyph_ = lv_obj_create(mic_btn_);
    lv_obj_remove_style_all(mic_glyph_);
    lv_obj_set_size(mic_glyph_, 28, 34);
    lv_obj_center(mic_glyph_);
    auto add_rect = [&](lv_obj_t* parent, int w, int h, int x, int y, int radius) {
        lv_obj_t* r = lv_obj_create(parent);
        lv_obj_remove_style_all(r);
        lv_obj_set_size(r, w, h);
        lv_obj_set_pos(r, x, y);
        lv_obj_set_style_bg_color(r, lv_color_white(), 0);
        lv_obj_set_style_bg_opa(r, LV_OPA_COVER, 0);
        lv_obj_set_style_radius(r, radius, 0);
        return r;
    };
    add_rect(mic_glyph_, 12, 18, 8, 0, 6);    // capsule
    add_rect(mic_glyph_, 20, 3, 4, 22, 1);    // holder
    add_rect(mic_glyph_, 3, 6, 12, 25, 1);    // stem
    add_rect(mic_glyph_, 14, 3, 7, 31, 1);    // base

    stop_glyph_ = lv_obj_create(mic_btn_);
    lv_obj_remove_style_all(stop_glyph_);
    lv_obj_set_size(stop_glyph_, 18, 18);
    lv_obj_center(stop_glyph_);
    lv_obj_set_style_bg_color(stop_glyph_, lv_color_white(), 0);
    lv_obj_set_style_bg_opa(stop_glyph_, LV_OPA_COVER, 0);
    lv_obj_set_style_radius(stop_glyph_, 3, 0);
    lv_obj_add_flag(stop_glyph_, LV_OBJ_FLAG_HIDDEN);

    ui_timer_ = lv_timer_create(UiTimerCb, 150, this);
    SetEmotion("neutral");
}

bool RobotDisplay::InObj(lv_obj_t* obj, int x, int y, int pad) {
    if (obj == nullptr) return false;
    lv_area_t a;
    lv_obj_get_coords(obj, &a);
    return x >= a.x1 - pad && x <= a.x2 + pad && y >= a.y1 - pad && y <= a.y2 + pad;
}

std::string RobotDisplay::ResolveEmotion(const char* emotion) const {
    const DeviceState st = Application::GetInstance().GetDeviceState();
    if (st == kDeviceStateListening) return "listening";
    std::string e = emotion ? emotion : "neutral";
    if (e == "neutral" || e.empty()) return st == kDeviceStateSpeaking ? "speaking" : "idle";
    for (const auto& a : kAliases) {
        if (e == a.from) return a.to;
    }
    return e;
}

bool RobotDisplay::SetEmotion(const char* emotion) {
    last_emotion_ = emotion ? emotion : "neutral";
    std::string name = ResolveEmotion(emotion);
    if (LcdDisplay::SetEmotion(name.c_str())) return true;
    return LcdDisplay::SetEmotion("idle");  // unknown name: fall back to the neutral animation
}

void RobotDisplay::SetChatMessage(const char* role, const char* content) {
    if (role != nullptr && strcmp(role, "user") == 0) return;  // user text is intentionally not shown
    DisplayLockGuard lock(this);
    if (text_label_ == nullptr || text_panel_ == nullptr) return;
    const bool has_text = content != nullptr && content[0] != '\0';
    lv_label_set_text(text_label_, has_text ? content : "");
    if (has_text) {
        lv_obj_remove_flag(text_panel_, LV_OBJ_FLAG_HIDDEN);
        lv_obj_scroll_to_y(text_panel_, LV_COORD_MAX, LV_ANIM_ON);
    } else {
        lv_obj_add_flag(text_panel_, LV_OBJ_FLAG_HIDDEN);
    }
}

void RobotDisplay::ClearChatMessages() {
    DisplayLockGuard lock(this);
    if (text_label_) lv_label_set_text(text_label_, "");
    if (text_panel_) lv_obj_add_flag(text_panel_, LV_OBJ_FLAG_HIDDEN);
}

void RobotDisplay::UiTimerCb(lv_timer_t* timer) {
    static_cast<RobotDisplay*>(lv_timer_get_user_data(timer))->UpdateStateUi();
}

void RobotDisplay::UpdateStateUi() {
    auto& app = Application::GetInstance();
    const DeviceState st = app.GetDeviceState();
    if (mic_btn_ == nullptr) return;

    if (static_cast<int>(st) != last_state_) {
        last_state_ = static_cast<int>(st);
        uint32_t col = kColIdle;
        if (st == kDeviceStateListening) col = kColListening;
        else if (st == kDeviceStateSpeaking) col = kColSpeaking;
        else if (st == kDeviceStateConnecting) col = kColConnecting;
        lv_obj_set_style_bg_color(mic_btn_, lv_color_hex(col), 0);
        if (st == kDeviceStateSpeaking) {
            lv_obj_add_flag(mic_glyph_, LV_OBJ_FLAG_HIDDEN);
            lv_obj_remove_flag(stop_glyph_, LV_OBJ_FLAG_HIDDEN);
        } else {
            lv_obj_remove_flag(mic_glyph_, LV_OBJ_FLAG_HIDDEN);
            lv_obj_add_flag(stop_glyph_, LV_OBJ_FLAG_HIDDEN);
        }
        // State changed: re-pick the animation (listening/speaking/idle). Do it outside the
        // LVGL lock because SetEmotion() takes the display lock itself.
        app.Schedule([this]() { SetEmotion(last_emotion_.c_str()); });
    }
    // Voice-activity ring: lit while the device hears speech. (A boolean, not a level meter.)
    const bool voice = (st == kDeviceStateListening) && app.IsVoiceDetected();
    lv_obj_set_style_outline_width(mic_btn_, voice ? 4 : 0, 0);
}

void RobotDisplay::ShowTouchDot(int x, int y) {
    DisplayLockGuard lock(this);
    if (touch_dot_ == nullptr) {
        touch_dot_ = lv_obj_create(lv_screen_active());
        lv_obj_remove_style_all(touch_dot_);
        lv_obj_set_size(touch_dot_, 14, 14);
        lv_obj_set_style_radius(touch_dot_, LV_RADIUS_CIRCLE, 0);
        lv_obj_set_style_bg_color(touch_dot_, lv_color_hex(0xFF0000), 0);
        lv_obj_set_style_bg_opa(touch_dot_, LV_OPA_COVER, 0);
        lv_obj_remove_flag(touch_dot_, LV_OBJ_FLAG_CLICKABLE);
    }
    lv_obj_set_pos(touch_dot_, x - 7, y - 7);
    lv_obj_remove_flag(touch_dot_, LV_OBJ_FLAG_HIDDEN);
    lv_obj_move_foreground(touch_dot_);
    lv_timer_t* t = lv_timer_create([](lv_timer_t* tm) {
        lv_obj_add_flag(static_cast<lv_obj_t*>(lv_timer_get_user_data(tm)), LV_OBJ_FLAG_HIDDEN);
    }, 1500, touch_dot_);
    lv_timer_set_repeat_count(t, 1);
}

bool RobotDisplay::HandleTap(int x, int y) {
#if TOUCH_DEBUG
    ShowTouchDot(x, y);
#endif
    enum class Act { None, Mic, Char, VolDown, VolUp } act = Act::None;
    {
        DisplayLockGuard lock(this);
        if (InObj(mic_btn_, x, y, 8)) act = Act::Mic;
        else if (InObj(vol_minus_, x, y, 6)) act = Act::VolDown;
        else if (InObj(vol_plus_, x, y, 6)) act = Act::VolUp;
        else if (InObj(emoji_box_, x, y, 0)) act = Act::Char;
    }
    if (act == Act::None) return false;

    auto& app = Application::GetInstance();
    const bool speaking = app.GetDeviceState() == kDeviceStateSpeaking;
    switch (act) {
        case Act::Mic:
            if (speaking) app.Schedule([&app]() { app.AbortSpeaking(kAbortReasonNone); });
            else app.ToggleChatState();
            break;
        case Act::Char:
            if (speaking) app.Schedule([&app]() { app.AbortSpeaking(kAbortReasonNone); });
            break;
        case Act::VolDown:
        case Act::VolUp: {
            auto* codec = Board::GetInstance().GetAudioCodec();
            int v = codec->output_volume() + (act == Act::VolUp ? 10 : -10);
            v = v < 0 ? 0 : (v > 100 ? 100 : v);
            codec->SetOutputVolume(v);
            ShowNotification(std::string("Volume ") + std::to_string(v), 1200);
            break;
        }
        default: break;
    }
    return true;
}
