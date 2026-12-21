/**
 * @file smart_routines.h
 * @brief ระบบกิจวัตรอัตโนมัติ (Routines), ตัวจับเวลา/นาฬิกาปลุก (Timer/Alarm)
 *        และโปรไฟล์ EQ 15 แบนด์แยกตามลำโพง (Per-Speaker EQ Profile)
 */

#pragma once

#include "audio_eq.h"
#include "tuya_switch.h"

#include <stdint.h>
#include <string>
#include <unordered_map>
#include <vector>

namespace javit {

enum class RoutineId : uint8_t {
    WakeUp = 0,
    Bedtime,
    MovieNight,
    FocusWork,
};

struct CountdownTimer {
    std::string label;
    uint32_t remainSec = 0;
    bool running = false;
};

struct SpeakerEqProfile {
    EqPreset preset = EqPreset::Flat;
    float gains[kEqBands] = {0};
};

class SmartRoutines {
public:
    SmartRoutines(TuyaSwitchController& switches, AudioEq15Band& eq);

    bool runRoutine(RoutineId id);
    void saveSpeakerEq(const std::string& speakerKey);
    bool loadSpeakerEq(const std::string& speakerKey);

    void startTimer(const std::string& label, uint32_t seconds);
    void cancelTimer();
    void tickSecond();
    const CountdownTimer& timer() const { return _timer; }

private:
    TuyaSwitchController& _switches;
    AudioEq15Band& _eq;
    CountdownTimer _timer{};
    std::unordered_map<std::string, SpeakerEqProfile> _eqProfiles;
};

}  // namespace javit
