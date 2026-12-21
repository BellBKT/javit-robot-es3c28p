/**
 * @file memory_store.h
 * @brief ระบบความจำระยะยาวบน SD Card พร้อมไฟล์สำรอง (.bak), การกู้คืนอัตโนมัติ,
 *        ตรวจข้อมูลซ้ำ/ขัดแย้งก่อนทับ และล็อก SD Card ด้วย SdGuard
 */

#pragma once

#include <stdint.h>
#include <string>
#include <vector>

namespace javit {

struct MemoryItem {
    uint32_t id = 0;
    std::string category;
    std::string text;
    int64_t updatedAt = 0;
};

struct SaveResult {
    bool ok = false;
    bool needsConfirmation = false;
    uint32_t id = 0;
    std::string error;
    std::vector<MemoryItem> conflicts;
};

class MemoryStore {
public:
    bool open(const std::string& path = "/sdcard/agent/ltm.jsonl");
    bool hasStorage() const { return _storageOk; }

    SaveResult saveFact(const std::string& category, const std::string& text, bool confirmOverwrite = false);
    bool updateFact(uint32_t id, const std::string& newCategory, const std::string& newText);
    bool forgetFact(uint32_t id);
    std::vector<MemoryItem> recall(const std::string& query, const std::string& category = "") const;
    const std::vector<MemoryItem>& all() const { return _items; }

private:
    bool persistAtomic();
    bool loadFromFile(const std::string& filePath);

    std::string _path;
    bool _storageOk = false;
    uint32_t _nextId = 1;
    std::vector<MemoryItem> _items;
};

}  // namespace javit
