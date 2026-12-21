#include "wifi_webconfig.h"

#include <stdio.h>
#include <string.h>

#include "esp_event.h"
#include "esp_http_server.h"
#include "esp_log.h"
#include "esp_netif.h"
#include "esp_wifi.h"
#include "nvs.h"

namespace javit {

namespace {
constexpr const char* kTag = "WifiWebCfg";
constexpr const char* kNs  = "javit_net";

WifiWebConfig* sInst = nullptr;

std::string nvsGetStr(nvs_handle_t h, const char* key) {
    size_t len = 0;
    if (nvs_get_str(h, key, nullptr, &len) != ESP_OK || len <= 1) return "";
    std::string out(len - 1, '\0');
    if (nvs_get_str(h, key, out.data(), &len) != ESP_OK) return "";
    return out;
}

std::string urlDecode(const std::string& in) {
    std::string out;
    out.reserve(in.size());
    for (size_t i = 0; i < in.size(); ++i) {
        if (in[i] == '+') {
            out.push_back(' ');
        } else if (in[i] == '%' && i + 2 < in.size()) {
            char hex[3] = {in[i + 1], in[i + 2], 0};
            out.push_back(static_cast<char>(strtol(hex, nullptr, 16)));
            i += 2;
        } else {
            out.push_back(in[i]);
        }
    }
    return out;
}

std::string getFormField(const std::string& body, const std::string& key) {
    const std::string pat = key + "=";
    size_t pos = body.find(pat);
    if (pos == std::string::npos) return "";
    pos += pat.size();
    size_t end = body.find('&', pos);
    return urlDecode(body.substr(pos, end == std::string::npos ? std::string::npos : end - pos));
}

esp_err_t handleRootGet(httpd_req_t* req) {
    const NetConfig& c = sInst ? sInst->config() : NetConfig{};
    std::string html =
        "<!DOCTYPE html><html lang='th'><head><meta charset='utf-8'>"
        "<meta name='viewport' content='width=device-width,initial-scale=1'>"
        "<title>JAVIT S31 ตั้งค่าเครื่อง</title>"
        "<style>body{background:#02060e;color:#e6fbff;font-family:sans-serif;max-width:520px;margin:20px auto;padding:16px}"
        "h2{color:#00e5ff}label{display:block;margin-top:12px;color:#79a7be;font-size:13px}"
        "input{width:100%;padding:10px;margin-top:4px;background:#081c32;color:#fff;border:1px solid #00e5ff;border-radius:6px;box-sizing:border-box}"
        "button{margin-top:18px;width:100%;padding:12px;background:#00e5ff;color:#02101a;font-weight:bold;border:0;border-radius:8px;font-size:16px}</style>"
        "</head><body><h2>JAVIT MARK-S31 // ตั้งค่าเครื่อง</h2>"
        "<form method='POST' action='/save'>"
        "<label>Wi-Fi SSID</label><input name='ssid' value='" + c.wifiSsid + "'>"
        "<label>Wi-Fi Password</label><input name='pass' type='password' placeholder='เว้นว่างหากไม่เปลี่ยน'>"
        "<label>Gemini API Key</label><input name='gemini' type='password' placeholder='AIza...'>"
        "<label>Tuya Access ID (ถ้ามี)</label><input name='tuya_id' value='" + c.tuyaAccessId + "'>"
        "<label>Tuya Access Secret (ถ้ามี)</label><input name='tuya_sec' type='password' placeholder='เว้นว่างหากไม่เปลี่ยน'>"
        "<label>ลิงก์ภาพกล้อง CCTV JPEG (เช่น HiLook)</label><input name='cam' value='" + c.cameraUrl + "'>"
        "<button type='submit'>บันทึกค่าลงเครื่อง (NVS)</button></form></body></html>";
    httpd_resp_set_type(req, "text/html; charset=utf-8");
    return httpd_resp_send(req, html.c_str(), html.size());
}

esp_err_t handleSavePost(httpd_req_t* req) {
    if (!sInst) return ESP_FAIL;
    std::string body(req->content_len, '\0');
    int received = 0;
    while (received < req->content_len) {
        int r = httpd_req_recv(req, body.data() + received, req->content_len - received);
        if (r <= 0) return ESP_FAIL;
        received += r;
    }

    NetConfig updated = sInst->config();
    const std::string ssid = getFormField(body, "ssid");
    const std::string pass = getFormField(body, "pass");
    const std::string gem  = getFormField(body, "gemini");
    const std::string tid  = getFormField(body, "tuya_id");
    const std::string tsec = getFormField(body, "tuya_sec");
    const std::string cam  = getFormField(body, "cam");

    if (!ssid.empty()) updated.wifiSsid = ssid;
    if (!pass.empty()) updated.wifiPass = pass;
    if (!gem.empty())  updated.geminiKey = gem;
    if (!tid.empty())  updated.tuyaAccessId = tid;
    if (!tsec.empty()) updated.tuyaAccessSecret = tsec;
    if (!cam.empty())  updated.cameraUrl = cam;

    sInst->saveConfig(updated);
    const char* resp =
        "<!DOCTYPE html><html lang='th'><meta charset='utf-8'><body style='background:#02060e;color:#00ffa3;font-family:sans-serif;text-align:center;padding:40px'>"
        "<h2>บันทึกค่าลง NVS เรียบร้อยแล้ว!</h2><p>รีสตาร์ทบอร์ดเพื่อเชื่อมต่อ Wi-Fi ใหม่</p></body></html>";
    httpd_resp_set_type(req, "text/html; charset=utf-8");
    return httpd_resp_send(req, resp, HTTPD_RESP_USE_STRLEN);
}

}  // namespace

bool WifiWebConfig::loadConfig(NetConfig& out) {
    nvs_handle_t h = 0;
    if (nvs_open(kNs, NVS_READONLY, &h) != ESP_OK) return false;
    out.wifiSsid         = nvsGetStr(h, "ssid");
    out.wifiPass         = nvsGetStr(h, "pass");
    out.geminiKey        = nvsGetStr(h, "gemini");
    out.tuyaAccessId     = nvsGetStr(h, "tuya_id");
    out.tuyaAccessSecret = nvsGetStr(h, "tuya_sec");
    out.cameraUrl        = nvsGetStr(h, "cam_url");
    nvs_close(h);
    return true;
}

bool WifiWebConfig::saveConfig(const NetConfig& in) {
    _cfg = in;
    nvs_handle_t h = 0;
    if (nvs_open(kNs, NVS_READWRITE, &h) != ESP_OK) return false;
    nvs_set_str(h, "ssid", in.wifiSsid.c_str());
    nvs_set_str(h, "pass", in.wifiPass.c_str());
    nvs_set_str(h, "gemini", in.geminiKey.c_str());
    nvs_set_str(h, "tuya_id", in.tuyaAccessId.c_str());
    nvs_set_str(h, "tuya_sec", in.tuyaAccessSecret.c_str());
    nvs_set_str(h, "cam_url", in.cameraUrl.c_str());
    const esp_err_t err = nvs_commit(h);
    nvs_close(h);
    return err == ESP_OK;
}

bool WifiWebConfig::initAndStart() {
    sInst = this;
    loadConfig(_cfg);

    ESP_ERROR_CHECK(esp_netif_init());
    esp_err_t evErr = esp_event_loop_create_default();
    if (evErr != ESP_OK && evErr != ESP_ERR_INVALID_STATE) {
        ESP_LOGE(kTag, "Event loop error: %d", (int)evErr);
        return false;
    }

    esp_netif_create_default_wifi_ap();
    esp_netif_create_default_wifi_sta();

    wifi_init_config_t wcfg = WIFI_INIT_CONFIG_DEFAULT();
    ESP_ERROR_CHECK(esp_wifi_init(&wcfg));

    // เปิดโหมด AP+STA เพื่อเชื่อมต่อ Wi-Fi บ้าน (ถ้ามี) และเปิดหน้าเว็บตั้งค่าได้ตลอด
    ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_APSTA));

    wifi_config_t apCfg = {};
    snprintf(reinterpret_cast<char*>(apCfg.ap.ssid), sizeof(apCfg.ap.ssid), "JAVIT-S31-Setup");
    apCfg.ap.ssid_len = strlen("JAVIT-S31-Setup");
    apCfg.ap.max_connection = 4;
    apCfg.ap.authmode = WIFI_AUTH_OPEN;
    ESP_ERROR_CHECK(esp_wifi_set_config(WIFI_IF_AP, &apCfg));
    _apMode = true;

    if (!_cfg.wifiSsid.empty()) {
        wifi_config_t staCfg = {};
        snprintf(reinterpret_cast<char*>(staCfg.sta.ssid), sizeof(staCfg.sta.ssid), "%s", _cfg.wifiSsid.c_str());
        snprintf(reinterpret_cast<char*>(staCfg.sta.password), sizeof(staCfg.sta.password), "%s", _cfg.wifiPass.c_str());
        ESP_ERROR_CHECK(esp_wifi_set_config(WIFI_IF_STA, &staCfg));
        ESP_LOGI(kTag, "Connecting Wi-Fi STA to '%s'...", _cfg.wifiSsid.c_str());
    }

    ESP_ERROR_CHECK(esp_wifi_start());
    if (!_cfg.wifiSsid.empty()) {
        esp_wifi_connect();
    }

    startHttpServer();
    ESP_LOGI(kTag, "Web Config ready at http://192.168.4.1 (SSID: JAVIT-S31-Setup)");
    return true;
}

bool WifiWebConfig::startHttpServer() {
    httpd_config_t cfg = HTTPD_DEFAULT_CONFIG();
    cfg.stack_size = 6144;
    httpd_handle_t srv = nullptr;
    if (httpd_start(&srv, &cfg) != ESP_OK) return false;

    httpd_uri_t rootUri = {};
    rootUri.uri = "/";
    rootUri.method = HTTP_GET;
    rootUri.handler = handleRootGet;
    httpd_register_uri_handler(srv, &rootUri);

    httpd_uri_t saveUri = {};
    saveUri.uri = "/save";
    saveUri.method = HTTP_POST;
    saveUri.handler = handleSavePost;
    httpd_register_uri_handler(srv, &saveUri);

    _server = srv;
    return true;
}

}  // namespace javit
