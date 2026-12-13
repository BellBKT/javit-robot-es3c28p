#pragma once
#include "display/lcd_display.h"
#include <string>

// Landscape 320x240 layout: robot character on the left, spoken text on the right,
// mic / volume buttons at the bottom right. Built on top of SpiLcdDisplay.
class RobotDisplay : public SpiLcdDisplay {
public:
    RobotDisplay(esp_lcd_panel_io_handle_t panel_io, esp_lcd_panel_handle_t panel,
                 int width, int height, int offset_x, int offset_y,
                 bool mirror_x, bool mirror_y, bool swap_xy);

    void SetupUI() override;
    bool SetEmotion(const char* emotion) override;
    void SetChatMessage(const char* role, const char* content) override;
    void ClearChatMessages() override;

    // Called by the board's touch task with SCREEN coordinates (0..319, 0..239).
    // Returns true when the tap hit one of our controls.
    bool HandleTap(int x, int y);

private:
    static constexpr int kCharW = 160;
    static constexpr int kCharH = 232;

    lv_obj_t* text_panel_ = nullptr;
    lv_obj_t* text_label_ = nullptr;
    lv_obj_t* mic_btn_ = nullptr;
    lv_obj_t* mic_glyph_ = nullptr;   // container for the mic drawing
    lv_obj_t* stop_glyph_ = nullptr;  // square shown while the robot is speaking
    lv_obj_t* vol_minus_ = nullptr;
    lv_obj_t* vol_plus_ = nullptr;
    lv_timer_t* ui_timer_ = nullptr;
    lv_obj_t* touch_dot_ = nullptr;   // calibration dot (TOUCH_DEBUG)
    void ShowTouchDot(int x, int y);

    std::string last_emotion_ = "neutral";
    int last_state_ = -1;

    static void UiTimerCb(lv_timer_t* timer);
    void UpdateStateUi();
    std::string ResolveEmotion(const char* emotion) const;
    static bool InObj(lv_obj_t* obj, int x, int y, int pad);
    lv_obj_t* MakeRoundButton(int x, int y, int size, uint32_t color);
};
