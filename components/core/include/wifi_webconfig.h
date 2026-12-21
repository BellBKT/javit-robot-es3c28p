/**
 * @file wifi_webconfig.h
 * @brief ระบบ Wi-Fi 6 (STA + SoftAP "JAVIT-S31-Setup") และหน้าเว็บตั้งค่าผ่านมือถือ
 *        เก็บค่า Wi-Fi / Gemini API Key / Tuya / กล้อง ลง NVS โดยไม่ต้องแกะการ์ด SD
 */

#pragma once

#include <string>

namespace javit {

struct NetConfig {
    std::string wifiSsid;
    std::string wifiPass;
    std::string geminiKey;
    std::string tuyaAccessId;
    std::string tuyaAccessSecret;
    std::string cameraUrl;
};

class WifiWebConfig {
public:
    bool initAndStart();
    bool loadConfig(NetConfig& out);
    bool saveConfig(const NetConfig& in);

    bool isStaConnected() const { return _staConnected; }
    bool isApMode() const { return _apMode; }
    std::string ipAddress() const { return _ip; }
    const NetConfig& config() const { return _cfg; }

private:
    bool startHttpServer();

    NetConfig _cfg{};
    bool _staConnected = false;
    bool _apMode = false;
    std::string _ip = "192.168.4.1";
    void* _server = nullptr;
};

}  // namespace javit
