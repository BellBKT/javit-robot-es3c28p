/**
 * @file app_main.cpp
 * @brief จุดเริ่มต้นเฟิร์มแวร์ JAVIT MARK-S31 สำหรับ ESP32-S31-WROOM-1-N16R16V (1024x600 Stark HUD)
 */

#include "agent_tools.h"
#include "audio_eq.h"
#include "board_hal.h"
#include "bt_audio.h"
#include "cctv_viewer.h"
#include "gemini_live_client.h"
#include "memory_store.h"
#include "settings.h"
#include "smart_routines.h"
#include "tuya_switch.h"
#include "ui_manager.h"
#include "wifi_webconfig.h"

#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "nvs_flash.h"

namespace {
constexpr const char* kTag = "JAVIT_S31";

javit::BoardHal gHal;
javit::BtAudioManager gBtAudio;
javit::Settings gSettings;
javit::SettingsStore gSettingsStore;
javit::MemoryStore gMemory;
javit::AudioEq15Band gAudioEq(48000.0f);
javit::TuyaSwitchController gSwitches;
javit::CctvViewer gCctv;
javit::WifiWebConfig gWifiWeb;
javit::GeminiLiveClient gGemini;

javit::SmartRoutines* gRoutines = nullptr;
javit::AgentTools* gTools = nullptr;
javit::UiManager* gUi = nullptr;

void uiTask(void* arg) {
    (void)arg;
    bool wasPressed = false;
    while (true) {
        javit::TouchPoint tp{};
        if (gHal.pollTouch(tp)) {
            if (tp.pressed && (!wasPressed || (gUi && gUi->currentScreen() == javit::ui::ActiveScreen::MusicEq))) {
                if (gUi) gUi->handleTouch(tp.x, tp.y);
            }
            wasPressed = tp.pressed;
        }
        if (gUi) gUi->renderFrame();
        vTaskDelay(pdMS_TO_TICKS(33));  // ~30 FPS บน Core 1
    }
}

void systemTask(void* arg) {
    (void)arg;
    uint32_t secCount = 0;
    while (true) {
        if (gRoutines) gRoutines->tickSecond();
        if (++secCount % 30 == 0) {
            const javit::BoardStatus st = gHal.status();
            ESP_LOGI(kTag, "[Health] internal=%lu KB, psram=%lu KB, sd=%d, net=%d, eqPreset=%u",
                     (unsigned long)st.freeInternalKb, (unsigned long)st.freePsramKb,
                     st.sdReady ? 1 : 0, st.netReady ? 1 : 0, (unsigned)gAudioEq.preset());
        }
        vTaskDelay(pdMS_TO_TICKS(1000));
    }
}

}  // namespace

extern "C" void app_main(void) {
    esp_err_t ret = nvs_flash_init();
    if (ret == ESP_ERR_NVS_NO_FREE_PAGES || ret == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        ESP_ERROR_CHECK(nvs_flash_erase());
        ret = nvs_flash_init();
    }
    ESP_ERROR_CHECK(ret);

    ESP_LOGI(kTag, "Starting JAVIT MARK-S31 Firmware (1024x600 Stark HUD)");
    gHal.init();
    gWifiWeb.initAndStart();
    if (!gWifiWeb.config().geminiKey.empty()) {
        gGemini.connect(gWifiWeb.config().geminiKey);
    }
    gBtAudio.init();
    gSettingsStore.load(gSettings);

    if (gHal.status().sdReady) {
        gMemory.open("/sdcard/agent/ltm.jsonl");
        gSwitches.loadConfig("/sdcard/agent/tuya.json");
        gCctv.loadConfig("/sdcard/agent/cameras.json");
    } else {
        ESP_LOGW(kTag, "SD card not mounted yet — awaiting verified board pins");
    }

    gRoutines = new javit::SmartRoutines(gSwitches, gAudioEq);
    gTools = new javit::AgentTools(gSettings, gSettingsStore, gMemory);
    gUi = new javit::UiManager(gHal, gSettings, *gTools, gAudioEq, gSwitches, *gRoutines, gCctv);
    gUi->begin();

    // แยก Core 1 สำหรับ Stark HUD 1024x600 และ Core 0 สำหรับงานระบบ/Timer/เสียง/เครือข่าย
    xTaskCreatePinnedToCore(uiTask, "javit_hud", 8192, nullptr, 5, nullptr, 1);
    xTaskCreatePinnedToCore(systemTask, "javit_sys", 4096, nullptr, 2, nullptr, 0);
}
