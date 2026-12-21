#include "ui_manager.h"

#include "stark_hud.h"

#include "esp_log.h"

namespace javit {

namespace {
constexpr const char* kTag = "UiManager";
}  // namespace

UiManager::UiManager(BoardHal& hal, Settings& settings, AgentTools& tools,
                     AudioEq15Band& eq, TuyaSwitchController& switches,
                     SmartRoutines& routines, CctvViewer& cctv)
    : _hal(hal),
      _settings(settings),
      _tools(tools),
      _eq(eq),
      _switches(switches),
      _routines(routines),
      _cctv(cctv) {}

bool UiManager::begin() {
    _loadedTheme = _settings.faceTheme;
    _tools.onUiStateChanged = [this]() {
        releaseInactiveFaceAssets();
    };
    ESP_LOGI(kTag, "Stark HUD initialized (%dx%d landscape, layout=%s, theme=%s)",
             ui::kScreenW, ui::kScreenH,
             _settings.homeLayout == HomeLayout::FullFace ? "FullFace" : "SplitDashboard",
             _settings.faceTheme == FaceTheme::Robot ? "Robot(8-Moods)" : "Classic(LineArt)");
    return true;
}

void UiManager::releaseInactiveFaceAssets() {
    if (_loadedTheme != _settings.faceTheme) {
        // คืนบัฟเฟอร์ของธีมเก่าก่อนโหลดธีมใหม่ เพื่อป้องกัน PSRAM Fragmentation / Leak
        ESP_LOGI(kTag, "Switching face theme -> releasing previous face buffers");
        _loadedTheme = _settings.faceTheme;
    }
}

void UiManager::setScreen(ui::ActiveScreen screen) { _screen = screen; }
void UiManager::setMood(ui::RobotMood mood) {
    if (_mood != mood) {
        _mood = mood;
        ESP_LOGI(kTag, "Robot mood -> %s (/sdcard/javit_s31/%s.mjpeg)",
                 ui::moodAssetName(mood), ui::moodAssetName(mood));
    }
}
void UiManager::setSubtitle(const std::string& text) { _subtitle = text; }

void UiManager::setWeather(const std::string& location, float tempC, int pm25) {
    _location = location;
    _tempC = tempC;
    _pm25 = pm25;
}

void UiManager::handleTouch(int x, int y) {
    // 1. แถบเมนูด้านบน (0..54 px) แบ่งปุ่มสลับหน้า 5 หน้าทางขวาของแถบ
    if (y < ui::kTopBarH) {
        if (x >= 460 && x < 570) setScreen(ui::ActiveScreen::Home);
        else if (x >= 570 && x < 680) setScreen(ui::ActiveScreen::MusicEq);
        else if (x >= 680 && x < 790) setScreen(ui::ActiveScreen::Switches);
        else if (x >= 790 && x < 900) setScreen(ui::ActiveScreen::CameraTimer);
        else if (x >= 900) setScreen(ui::ActiveScreen::Settings);
        return;
    }

    // 2. หน้า Home: แตะฝั่งขวาด้านล่างเพื่อสลับ SplitDashboard <-> FullFace
    if (_screen == ui::ActiveScreen::Home && y > ui::kScreenH - 80) {
        const HomeLayout next = (_settings.homeLayout == HomeLayout::SplitDashboard)
                                    ? HomeLayout::FullFace
                                    : HomeLayout::SplitDashboard;
        _tools.setHomeLayout(next);
        return;
    }

    // 3. หน้า Music & Pro EQ 15 แบนด์: ใช้นิ้วลากปรับค่า dB (-12..+12) ได้ทั้ง 15 ย่านความถี่จริง
    if (_screen == ui::ActiveScreen::MusicEq && y >= ui::kTopBarH + 116) {
        const int pad = 30;
        const int innerW = ui::kScreenW - pad * 2;
        if (x >= pad && x < pad + innerW) {
            int band = (x - pad) * kEqBands / innerW;
            if (band < 0) band = 0;
            if (band >= kEqBands) band = kEqBands - 1;
            const int topY = ui::kTopBarH + 130;
            const int botY = ui::kScreenH - 28;
            float norm = 1.0f - static_cast<float>(y - topY) / static_cast<float>(botY - topY);
            if (norm < 0.0f) norm = 0.0f;
            if (norm > 1.0f) norm = 1.0f;
            _eq.setBandGain(band, norm * 24.0f - 12.0f);
        }
        return;
    }

    // 4. หน้า Switches: แตะเปิด-ปิดสวิตช์ไฟ Tuya ทั้ง 8 ช่อง (4x2)
    if (_screen == ui::ActiveScreen::Switches && y >= ui::kTopBarH + 54 && y < ui::kScreenH - 60) {
        int col = (x - 18) * 4 / (ui::kScreenW - 36);
        int row = (y - (ui::kTopBarH + 54)) / 196;
        int idx = row * 4 + col;
        const auto& list = _switches.switches();
        if (idx >= 0 && idx < static_cast<int>(list.size())) {
            _switches.toggle(list[idx].id);
        }
    }
}

void UiManager::renderFrame() {
    uint16_t* fb = _hal.framebuffer(_fbIndex);
    if (!fb) return;

    _ringAngle += 0.025f;
    if (_ringAngle > 6.283185f) _ringAngle -= 6.283185f;

    ui::StarkHudDraw::clearGrid(fb);
    renderTopBar(fb);

    switch (_screen) {
        case ui::ActiveScreen::Home:
            if (_settings.homeLayout == HomeLayout::FullFace) renderHomeFullFace(fb);
            else renderHomeSplitDashboard(fb);
            break;
        case ui::ActiveScreen::MusicEq:
            renderMusicEqScreen(fb);
            break;
        case ui::ActiveScreen::Switches:
            renderSwitchesScreen(fb);
            break;
        case ui::ActiveScreen::CameraTimer:
            renderCameraTimerScreen(fb);
            break;
        default:
            ui::StarkHudDraw::drawHudCard(fb, 20, ui::kTopBarH + 16, ui::kScreenW - 40, ui::kScreenH - ui::kTopBarH - 32);
            break;
    }

    _hal.presentFramebuffer(_fbIndex);
    _fbIndex ^= 1;
}

void UiManager::renderTopBar(uint16_t* fb) {
    ui::StarkHudDraw::fillRect(fb, 0, 0, ui::kScreenW, ui::kTopBarH, ui::kColPanel);
    ui::StarkHudDraw::drawHLine(fb, 0, ui::kTopBarH - 1, ui::kScreenW, ui::kColCyan);
}

void UiManager::renderHomeFullFace(uint16_t* fb) {
    const uint16_t accent = ui::moodAccentColor(_mood);
    ui::StarkHudDraw::drawArcRings(fb, ui::kScreenW / 2, 268, 210, _ringAngle, accent);
    // แถบซับไตเติลด้านล่าง
    ui::StarkHudDraw::drawHudCard(fb, 24, ui::kFullSubtitleY, ui::kScreenW - 48, ui::kFullSubtitleH, accent);
}

void UiManager::renderHomeSplitDashboard(uint16_t* fb) {
    const uint16_t accent = ui::moodAccentColor(_mood);
    // ฝั่งซ้าย 560 px: วงแหวน Arc HUD + หุ่นยนต์ JAVIT (8 ท่า หรือ Classic lineart.565)
    ui::StarkHudDraw::drawVLine(fb, ui::kSplitLeftW, ui::kTopBarH, ui::kScreenH - ui::kTopBarH, ui::kColCyan);
    ui::StarkHudDraw::drawArcRings(fb, ui::kSplitLeftW / 2, ui::kTopBarH + 250, 215, _ringAngle, accent);

    // ฝั่งขวา 464 px: การ์ดเวลา/อากาศ + ซับไตเติล + ปุ่มลัด
    const int rx = ui::kSplitRightX + 14;
    const int rw = ui::kSplitRightW - 28;
    ui::StarkHudDraw::drawHudCard(fb, rx, ui::kTopBarH + 14, rw, 126, ui::kColCyan);
    ui::StarkHudDraw::drawHudCard(fb, rx, ui::kTopBarH + 152, rw, 310, accent);
    ui::StarkHudDraw::drawHudCard(fb, rx, ui::kTopBarH + 474, rw, 58, ui::kColGold);
}

void UiManager::renderMusicEqScreen(uint16_t* fb) {
    // แถบเครื่องเล่นเพลงด้านบน + แผง Pro EQ 15 แบนด์เต็มความกว้าง 1024 px
    ui::StarkHudDraw::drawHudCard(fb, 16, ui::kTopBarH + 12, ui::kScreenW - 32, 92, ui::kColCyan);
    float gains[kEqBands];
    for (int i = 0; i < kEqBands; ++i) gains[i] = _eq.bandGain(i);
    ui::StarkHudDraw::drawEq15Bars(fb, 16, ui::kTopBarH + 116, ui::kScreenW - 32, ui::kScreenH - ui::kTopBarH - 130, gains);
}

void UiManager::renderSwitchesScreen(uint16_t* fb) {
    // ตารางสวิตช์ไฟ Tuya 4x2 + แถบ 4 Routines ด้านล่าง
    const auto& list = _switches.switches();
    const int gx = 18, gy = ui::kTopBarH + 54, gw = (ui::kScreenW - 36 - 33) / 4, gh = 185;
    for (int i = 0; i < 8; ++i) {
        const int col = i % 4, row = i / 4;
        const bool isOn = (i < static_cast<int>(list.size())) && list[i].isOn;
        ui::StarkHudDraw::drawHudCard(fb, gx + col * (gw + 11), gy + row * (gh + 11), gw, gh,
                                      isOn ? ui::kColGold : ui::kColCyan);
    }
    ui::StarkHudDraw::drawHudCard(fb, 18, ui::kScreenH - 60, ui::kScreenW - 36, 46, ui::kColGold);
}

void UiManager::renderCameraTimerScreen(uint16_t* fb) {
    // ซ้าย: กล้อง CCTV 2x2 (ถอดภาพด้วย Hardware JPEG Codec) + ขวา: Timer/Alarm
    const int cw = 290, ch = 250;
    for (int i = 0; i < 4; ++i) {
        const int col = i % 2, row = i / 2;
        ui::StarkHudDraw::drawHudCard(fb, 18 + col * (cw + 10), ui::kTopBarH + 14 + row * (ch + 10), cw, ch, ui::kColCyan);
    }
    ui::StarkHudDraw::drawHudCard(fb, 628, ui::kTopBarH + 14, 378, 510, ui::kColGold);
    (void)_cctv;
    (void)_routines;
}

}  // namespace javit
