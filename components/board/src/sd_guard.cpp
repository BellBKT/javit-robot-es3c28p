#include "sd_guard.h"

#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"

namespace javit {

namespace {
SemaphoreHandle_t sSdMutex = nullptr;
}  // namespace

void SdLock::init() {
    if (!sSdMutex) {
        sSdMutex = xSemaphoreCreateRecursiveMutex();
    }
}

bool SdLock::lock(uint32_t timeoutMs) {
    if (!sSdMutex) init();
    if (!sSdMutex) return false;
    return xSemaphoreTakeRecursive(sSdMutex, pdMS_TO_TICKS(timeoutMs)) == pdTRUE;
}

void SdLock::unlock() {
    if (sSdMutex) {
        xSemaphoreGiveRecursive(sSdMutex);
    }
}

}  // namespace javit
