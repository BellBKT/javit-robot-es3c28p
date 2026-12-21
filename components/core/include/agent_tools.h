/**
 * @file agent_tools.h
 * @brief ตัวจัดการคำสั่งเสียงกลาง (เชื่อมปุ่มบนหน้าจอและคำสั่งเสียงเข้าช่องทางเดียวกัน)
 */

#pragma once

#include "memory_store.h"
#include "settings.h"

#include <functional>
#include <string>

namespace javit {

class AgentTools {
public:
    AgentTools(Settings& settings, SettingsStore& store, MemoryStore& memory);

    // สลับโหมดหน้าจอ (เรียกใช้ได้ทั้งจากปุ่มบนหน้าจอและคำสั่งเสียง)
    bool setHomeLayout(HomeLayout layout);
    bool setFaceTheme(FaceTheme theme);

    // จัดการความจำระยะยาวด้วยเสียง
    SaveResult handleSaveMemory(const std::string& category, const std::string& text, bool confirmOverwrite);
    bool handleUpdateMemory(uint32_t id, const std::string& category, const std::string& text);
    bool handleForgetMemory(uint32_t id);

    std::function<void()> onUiStateChanged;

private:
    Settings& _settings;
    SettingsStore& _store;
    MemoryStore& _memory;
};

}  // namespace javit
