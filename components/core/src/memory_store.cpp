#include "memory_store.h"

#include "sd_guard.h"

#include <stdio.h>
#include <time.h>

#include "cJSON.h"
#include "esp_log.h"

namespace javit {

namespace {
constexpr const char* kTag = "MemoryStore";
}  // namespace

bool MemoryStore::open(const std::string& path) {
    _path = path;
    _items.clear();
    _nextId = 1;
    _storageOk = false;

    SdGuard guard;
    if (!guard.locked()) {
        ESP_LOGE(kTag, "Failed to acquire SD lock");
        return false;
    }

    const std::string tmpPath = _path + ".tmp";
    const std::string bakPath = _path + ".bak";

    // ลองโหลดจากไฟล์หลักก่อน หากเสียหายให้กู้คืนจาก .tmp หรือ .bak อัตโนมัติ
    if (loadFromFile(_path)) {
        _storageOk = true;
        return true;
    }
    if (loadFromFile(tmpPath)) {
        ESP_LOGW(kTag, "Recovered memory store from .tmp file");
        _storageOk = persistAtomic();
        return _storageOk;
    }
    if (loadFromFile(bakPath)) {
        ESP_LOGW(kTag, "Recovered memory store from .bak backup");
        _storageOk = persistAtomic();
        return _storageOk;
    }

    // ทดสอบสร้างไฟล์ว่างเพื่อตรวจว่า SD Card พร้อมเขียนจริง
    _storageOk = persistAtomic();
    return _storageOk;
}

bool MemoryStore::loadFromFile(const std::string& filePath) {
    FILE* f = fopen(filePath.c_str(), "r");
    if (!f) return false;

    char buf[1024];
    bool anyValid = false;
    bool anyLine = false;
    std::vector<MemoryItem> loaded;
    uint32_t maxId = 0;

    while (fgets(buf, sizeof(buf), f)) {
        anyLine = true;
        cJSON* root = cJSON_Parse(buf);
        if (!root) continue;
        cJSON* jId = cJSON_GetObjectItem(root, "id");
        cJSON* jCat = cJSON_GetObjectItem(root, "category");
        cJSON* jText = cJSON_GetObjectItem(root, "text");
        cJSON* jTs = cJSON_GetObjectItem(root, "ts");
        if (cJSON_IsNumber(jId) && cJSON_IsString(jCat) && cJSON_IsString(jText)) {
            MemoryItem item;
            item.id = static_cast<uint32_t>(jId->valuedouble);
            item.category = jCat->valuestring;
            item.text = jText->valuestring;
            item.updatedAt = cJSON_IsNumber(jTs) ? static_cast<int64_t>(jTs->valuedouble) : 0;
            if (item.id > maxId) maxId = item.id;
            loaded.push_back(std::move(item));
            anyValid = true;
        }
        cJSON_Delete(root);
    }
    fclose(f);

    if (anyLine && !anyValid) return false;  // ไฟล์เสียหายทั้งไฟล์
    _items = std::move(loaded);
    _nextId = maxId + 1;
    return true;
}

bool MemoryStore::persistAtomic() {
    SdGuard guard;
    if (!guard.locked()) return false;

    const std::string tmpPath = _path + ".tmp";
    const std::string bakPath = _path + ".bak";

    FILE* f = fopen(tmpPath.c_str(), "w");
    if (!f) {
        ESP_LOGE(kTag, "Cannot open temp file for writing: %s", tmpPath.c_str());
        return false;
    }

    for (const auto& it : _items) {
        cJSON* obj = cJSON_CreateObject();
        cJSON_AddNumberToObject(obj, "id", it.id);
        cJSON_AddStringToObject(obj, "category", it.category.c_str());
        cJSON_AddStringToObject(obj, "text", it.text.c_str());
        cJSON_AddNumberToObject(obj, "ts", static_cast<double>(it.updatedAt));
        char* line = cJSON_PrintUnformatted(obj);
        if (line) {
            fprintf(f, "%s\n", line);
            cJSON_free(line);
        }
        cJSON_Delete(obj);
    }
    fflush(f);
    fclose(f);

    // สำรองไฟล์เดิมเป็น .bak ก่อนเขียนทับแบบ Atomic
    remove(bakPath.c_str());
    rename(_path.c_str(), bakPath.c_str());
    if (rename(tmpPath.c_str(), _path.c_str()) != 0) {
        ESP_LOGE(kTag, "Atomic rename failed — restoring .bak");
        rename(bakPath.c_str(), _path.c_str());
        return false;
    }
    return true;
}

SaveResult MemoryStore::saveFact(const std::string& category, const std::string& text, bool confirmOverwrite) {
    SaveResult res;
    if (!_storageOk) {
        res.error = "SD card not ready — cannot save memory";
        return res;
    }

    // ตรวจข้อมูลซ้ำหรือขัดแย้งในหมวดเดียวกันก่อนบันทึกทับ
    if (!confirmOverwrite) {
        for (const auto& it : _items) {
            if (it.category == category) {
                res.conflicts.push_back(it);
            }
        }
        if (!res.conflicts.empty()) {
            res.needsConfirmation = true;
            return res;
        }
    }

    MemoryItem item;
    item.id = _nextId++;
    item.category = category;
    item.text = text;
    item.updatedAt = static_cast<int64_t>(time(nullptr));
    _items.push_back(item);

    if (!persistAtomic()) {
        _items.pop_back();
        res.error = "Failed to write memory file to SD card";
        return res;
    }

    res.ok = true;
    res.id = item.id;
    return res;
}

bool MemoryStore::updateFact(uint32_t id, const std::string& newCategory, const std::string& newText) {
    if (!_storageOk) return false;
    for (auto& it : _items) {
        if (it.id == id) {
            const MemoryItem backup = it;
            if (!newCategory.empty()) it.category = newCategory;
            if (!newText.empty()) it.text = newText;
            it.updatedAt = static_cast<int64_t>(time(nullptr));
            if (!persistAtomic()) {
                it = backup;
                return false;
            }
            return true;
        }
    }
    return false;
}

bool MemoryStore::forgetFact(uint32_t id) {
    if (!_storageOk) return false;
    for (size_t i = 0; i < _items.size(); ++i) {
        if (_items[i].id == id) {
            const MemoryItem backup = _items[i];
            _items.erase(_items.begin() + static_cast<ptrdiff_t>(i));
            if (!persistAtomic()) {
                _items.insert(_items.begin() + static_cast<ptrdiff_t>(i), backup);
                return false;
            }
            return true;
        }
    }
    return false;
}

std::vector<MemoryItem> MemoryStore::recall(const std::string& query, const std::string& category) const {
    std::vector<MemoryItem> out;
    for (const auto& it : _items) {
        if (!category.empty() && it.category != category) continue;
        if (query.empty() || it.text.find(query) != std::string::npos || it.category.find(query) != std::string::npos) {
            out.push_back(it);
        }
    }
    return out;
}

}  // namespace javit
