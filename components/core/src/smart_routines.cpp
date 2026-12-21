#include "smart_routines.h"

#include "esp_log.h"

namespace javit {

namespace {
constexpr const char* kTag = "SmartRoutines";
}  // namespace

SmartRoutines::SmartRoutines(TuyaSwitchController& switches, AudioEq15Band& eq)
    : _switches(switches), _eq(eq) {}

bool SmartRoutines::runRoutine(RoutineId id) {
    switch (id) {
        case RoutineId::WakeUp:
            ESP_LOGI(kTag, "Routine: WakeUp (lights on + Vocal EQ)");
            _switches.setByVoiceName("ห้องนอน", true);
            _eq.applyPreset(EqPreset::Vocal);
            return true;
        case RoutineId::Bedtime:
            ESP_LOGI(kTag, "Routine: Bedtime (all lights off + LoFi EQ + 30m sleep timer)");
            _switches.setAll(false);
            _eq.applyPreset(EqPreset::LoFi);
            startTimer("ปิดเพลงอัตโนมัติ", 30 * 60);
            return true;
        case RoutineId::MovieNight:
            ESP_LOGI(kTag, "Routine: MovieNight (ambient light + BassBoost EQ)");
            _switches.setAll(false);
            _switches.setByVoiceName("หลืบ", true);
            _eq.applyPreset(EqPreset::BassBoost);
            return true;
        case RoutineId::FocusWork:
            ESP_LOGI(kTag, "Routine: FocusWork (desk light + 25m Pomodoro)");
            _switches.setByVoiceName("ห้องทำงาน", true);
            _eq.applyPreset(EqPreset::Jazz);
            startTimer("Pomodoro โฟกัสงาน", 25 * 60);
            return true;
    }
    return false;
}

void SmartRoutines::saveSpeakerEq(const std::string& speakerKey) {
    SpeakerEqProfile p;
    p.preset = _eq.preset();
    for (int i = 0; i < kEqBands; ++i) p.gains[i] = _eq.bandGain(i);
    _eqProfiles[speakerKey] = p;
}

bool SmartRoutines::loadSpeakerEq(const std::string& speakerKey) {
    auto it = _eqProfiles.find(speakerKey);
    if (it == _eqProfiles.end()) return false;
    for (int i = 0; i < kEqBands; ++i) _eq.setBandGain(i, it->second.gains[i]);
    return true;
}

void SmartRoutines::startTimer(const std::string& label, uint32_t seconds) {
    _timer.label = label;
    _timer.remainSec = seconds;
    _timer.running = seconds > 0;
}

void SmartRoutines::cancelTimer() {
    _timer.running = false;
    _timer.remainSec = 0;
}

void SmartRoutines::tickSecond() {
    if (_timer.running && _timer.remainSec > 0) {
        --_timer.remainSec;
        if (_timer.remainSec == 0) {
            _timer.running = false;
            ESP_LOGI(kTag, "Timer finished: %s", _timer.label.c_str());
        }
    }
}

}  // namespace javit
