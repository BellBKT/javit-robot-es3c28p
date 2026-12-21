/**
 * @file app_main.cpp
 * @brief จุดเริ่มต้นเฟิร์มแวร์ JAVIT MARK-S31 สำหรับ ESP32-S31-WROOM-3-N16R16V (1024x600 Thai Stark HUD)
 */

#include "agent_tools.h"
#include "audio_eq.h"
#include "board_hal.h"
#include "bt_audio.h"
#include "cctv_viewer.h"
#include "gemini_live_client.h"
#include "lvgl_hud.h"
#include "memory_store.h"
#include "music_player.h"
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
javit::MusicPlayer gMusic;
javit::WifiWebConfig gWifiWeb;
javit::GeminiLiveClient gGemini;

javit::SmartRoutines* gRoutines = nullptr;
javit::AgentTools* gTools = nullptr;
javit::UiManager* gUi = nullptr;
javit::ui::LvglStarkHud gLvglHud;

void uiTask(void* arg) {
    (void)arg;
    while (true) {
        if (gLvglHud.isReady()) {
            gLvglHud.tickAndRender(16);
        } else if (gUi) {
            gUi->renderFrame();
        }
        vTaskDelay(pdMS_TO_TICKS(16));  // ~60 FPS LVGL Thai Stark HUD บน Core 1
    }
}

void audioTask(void* arg) {
    (void)arg;
    int16_t pcmBuf[320];  // 10 ms @ 16kHz stereo
    while (true) {
        if (gMusic.isPlaying()) {
            gMusic.pumpAudio(gAudioEq, gHal.audio(), gBtAudio);
        } else if (gHal.audio().isReady()) {
            const size_t n = gHal.audio().readMic(pcmBuf, 320, 20);
            if (n > 0 && gGemini.isConnected()) {
                gGemini.sendPcmAudio(pcmBuf, n);
            }
        }
        vTaskDelay(pdMS_TO_TICKS(5));
    }
}

void systemTask(void* arg) {
    (void)arg;
    uint32_t secCount = 0;
    while (true) {
        if (gRoutines) gRoutines->tickSecond();
        if (++secCount % 30 == 0) {
            const javit::BoardStatus st = gHal.status();
            ESP_LOGI(kTag, "[Health] internal=%lu KB, psram=%lu KB, sd=%d, net=%d, eqPreset=%u, tracks=%u",
                     (unsigned long)st.freeInternalKb, (unsigned long)st.freePsramKb,
                     st.sdReady ? 1 : 0, st.netReady ? 1 : 0, (unsigned)gAudioEq.preset(),
                     (unsigned)gMusic.trackCount());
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

    ESP_LOGI(kTag, "Starting JAVIT MARK-S31 v1.4.0 (1024x600 Thai Stark HUD)");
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
        gMusic.scanDirectory("/sdcard/music");
    }
    if (!gWifiWeb.config().cameraUrl.empty()) {
        gCctv.setFallbackUrl(gWifiWeb.config().cameraUrl, "กล้องหลัก");
    }

    gRoutines = new javit::SmartRoutines(gSwitches, gAudioEq);
    gTools = new javit::AgentTools(gSettings, gSettingsStore, gMemory);
    gUi = new javit::UiManager(gHal, gSettings, *gTools, gAudioEq, gSwitches, *gRoutines, gCctv);
    gUi->begin();
    gLvglHud.init(gHal, gAudioEq, gSwitches, gCctv, gMusic, gBtAudio);

    // แยก Core 1 สำหรับ LVGL Thai Stark HUD 1024x600 และ Core 0 สำหรับเสียง ES8389 / เพลง EQ / Gemini / ระบบ
    xTaskCreatePinnedToCore(uiTask, "javit_hud", 14336, nullptr, 5, nullptr, 1);
    xTaskCreatePinnedToCore(audioTask, "javit_audio", 8192, nullptr, 6, nullptr, 0);
    xTaskCreatePinnedToCore(systemTask, "javit_sys", 4096, nullptr, 2, nullptr, 0);
}
