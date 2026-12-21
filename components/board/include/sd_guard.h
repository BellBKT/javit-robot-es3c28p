/**
 * @file sd_guard.h
 * @brief ระบบล็อกการใช้ SD Card แบบ Recursive Mutex ป้องกันการชนกันระหว่าง UI (GIF/MJPEG) กับ MemoryStore
 */

#pragma once

#include <stdint.h>

namespace javit {

class SdLock {
public:
    static void init();
    static bool lock(uint32_t timeoutMs = 2000);
    static void unlock();
};

class SdGuard {
public:
    explicit SdGuard(uint32_t timeoutMs = 2000) : _locked(SdLock::lock(timeoutMs)) {}
    ~SdGuard() {
        if (_locked) SdLock::unlock();
    }
    bool locked() const { return _locked; }

    SdGuard(const SdGuard&) = delete;
    SdGuard& operator=(const SdGuard&) = delete;

private:
    bool _locked = false;
};

}  // namespace javit
