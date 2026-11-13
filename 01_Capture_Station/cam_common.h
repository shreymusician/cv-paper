// =====================================================
// cam_common.h  -  shared code for the CAM RESEARCH sketches
//
// AI-Thinker ESP32-CAM (OV2640).  Written for the Arduino-ESP32 core 3.x
// (the same core used for the rover firmware) and esp_http_server.
//
// What is in here
//   * pin map and camera start-up (with the 20 MHz -> 10 MHz XCLK fallback)
//   * Wi-Fi: join the phone hotspot, fall back to the board's own network
//   * two small web servers:  port 80 = page, /capture, /control, /status
//                             port 81 = /stream  (MJPEG, one viewer)
//
// Each sketch includes this file, supplies its own web page through
// g_pageHtml, and may add extra URLs through the callback given to
// startServers().
//
// DO NOT EDIT THE COPIES INSIDE THE SKETCH FOLDERS. Edit the one in _shared
// and run sync_shared.bat.
// =====================================================
#pragma once

#include "esp_camera.h"
#include "esp_http_server.h"
#include "esp_timer.h"
#include <WiFi.h>
#include <ESPmDNS.h>
#include "wifi_config.h"

// ---------------------------------------------------------------
// AI-THINKER ESP32-CAM pin map
// ---------------------------------------------------------------
#define PWDN_GPIO_NUM     32
#define RESET_GPIO_NUM    -1
#define XCLK_GPIO_NUM      0
#define SIOD_GPIO_NUM     26
#define SIOC_GPIO_NUM     27
#define Y9_GPIO_NUM       35
#define Y8_GPIO_NUM       34
#define Y7_GPIO_NUM       39
#define Y6_GPIO_NUM       36
#define Y5_GPIO_NUM       21
#define Y4_GPIO_NUM       19
#define Y3_GPIO_NUM       18
#define Y2_GPIO_NUM        5
#define VSYNC_GPIO_NUM    25
#define HREF_GPIO_NUM     23
#define PCLK_GPIO_NUM     22

#define FLASH_LED_PIN      4     // the bright white LED on the board

// The rover firmware uses 640x480, JPEG quality 12 and vflip=1. These are the
// defaults here too, so pictures look like the rover's pictures.
#define DEFAULT_QUALITY    12
#define DEFAULT_VFLIP      1

// ---------------------------------------------------------------
// state shared by the handlers
// ---------------------------------------------------------------
static httpd_handle_t g_httpMain   = NULL;
static httpd_handle_t g_httpStream = NULL;
static const char*    g_pageHtml   = "<html><body>no page set</body></html>";
static const char*    g_fwName     = "cam-research";

static bool     g_flashOn        = false;
static bool     g_apMode         = false;
static uint32_t g_xclkHz         = 0;
static int      g_quality        = DEFAULT_QUALITY;
static const char* g_frameName   = "VGA";

// Wi-Fi drop / reconnect bookkeeping (reported by /status)
static volatile bool     g_everConnected  = false;
static volatile uint32_t g_dropAtMs       = 0;
static volatile uint32_t g_reconnects     = 0;
static volatile uint32_t g_lastReconnMs   = 0;   // how long the last outage lasted

// ---------------------------------------------------------------
// frame sizes that can be chosen from the web page
// ---------------------------------------------------------------
struct FrameOpt { const char* name; framesize_t fs; int w; int h; };
static const FrameOpt FRAME_OPTS[] = {
    { "QVGA", FRAMESIZE_QVGA, 320, 240 },
    { "CIF",  FRAMESIZE_CIF,  400, 296 },
    { "VGA",  FRAMESIZE_VGA,  640, 480 },
    { "SVGA", FRAMESIZE_SVGA, 800, 600 },
    { "XGA",  FRAMESIZE_XGA, 1024, 768 },
    { "HD",   FRAMESIZE_HD,  1280, 720 },
    { "SXGA", FRAMESIZE_SXGA, 1280, 1024 },
    { "UXGA", FRAMESIZE_UXGA, 1600, 1200 },
};
static const int FRAME_OPT_COUNT = sizeof(FRAME_OPTS) / sizeof(FRAME_OPTS[0]);

static const FrameOpt* findFrameOpt(const char* name) {
    for (int i = 0; i < FRAME_OPT_COUNT; i++)
        if (strcasecmp(name, FRAME_OPTS[i].name) == 0) return &FRAME_OPTS[i];
    return NULL;
}

// ---------------------------------------------------------------
// flash LED
// ---------------------------------------------------------------
static void setFlash(bool on) {
    g_flashOn = on;
    pinMode(FLASH_LED_PIN, OUTPUT);
    digitalWrite(FLASH_LED_PIN, on ? HIGH : LOW);
}

// ---------------------------------------------------------------
// camera
// ---------------------------------------------------------------
static void fillCameraConfig(camera_config_t& c, uint32_t xclk) {
    memset(&c, 0, sizeof(c));
    c.ledc_channel = LEDC_CHANNEL_0;
    c.ledc_timer   = LEDC_TIMER_0;
    c.pin_d0 = Y2_GPIO_NUM;  c.pin_d1 = Y3_GPIO_NUM;
    c.pin_d2 = Y4_GPIO_NUM;  c.pin_d3 = Y5_GPIO_NUM;
    c.pin_d4 = Y6_GPIO_NUM;  c.pin_d5 = Y7_GPIO_NUM;
    c.pin_d6 = Y8_GPIO_NUM;  c.pin_d7 = Y9_GPIO_NUM;
    c.pin_xclk = XCLK_GPIO_NUM;
    c.pin_pclk = PCLK_GPIO_NUM;
    c.pin_vsync = VSYNC_GPIO_NUM;
    c.pin_href = HREF_GPIO_NUM;
    c.pin_sccb_sda = SIOD_GPIO_NUM;
    c.pin_sccb_scl = SIOC_GPIO_NUM;
    c.pin_pwdn = PWDN_GPIO_NUM;
    c.pin_reset = RESET_GPIO_NUM;
    c.xclk_freq_hz = xclk;
    c.pixel_format = PIXFORMAT_JPEG;
    if (psramFound()) {
        // Buffers are sized for the START size, so start at the largest size.
        // Smaller sizes can then be chosen at run time from the web page.
        c.frame_size   = FRAMESIZE_UXGA;
        c.jpeg_quality = DEFAULT_QUALITY;
        c.fb_count     = 2;
        c.fb_location  = CAMERA_FB_IN_PSRAM;
        c.grab_mode    = CAMERA_GRAB_LATEST;
    } else {
        c.frame_size   = FRAMESIZE_SVGA;
        c.jpeg_quality = 15;
        c.fb_count     = 1;
        c.fb_location  = CAMERA_FB_IN_DRAM;
        c.grab_mode    = CAMERA_GRAB_WHEN_EMPTY;
    }
}

static bool proveCapture() {
    for (int i = 0; i < 3; i++) {
        camera_fb_t* fb = esp_camera_fb_get();
        if (!fb) return false;
        size_t len = fb->len;
        esp_camera_fb_return(fb);
        if (len == 0) return false;
    }
    return true;
}

// Apply a frame size by name ("VGA" ...). Returns false if the name is unknown.
static bool applyFrameSize(const char* name) {
    const FrameOpt* o = findFrameOpt(name);
    sensor_t* s = esp_camera_sensor_get();
    if (!o || !s) return false;
    if (!psramFound() && o->fs > FRAMESIZE_SVGA) return false;   // no room without PSRAM
    s->set_framesize(s, o->fs);
    g_frameName = o->name;
    delay(120);
    for (int i = 0; i < 2; i++) {            // throw away frames from the old size
        camera_fb_t* fb = esp_camera_fb_get();
        if (fb) esp_camera_fb_return(fb);
    }
    return true;
}

static bool applyQuality(int q) {
    sensor_t* s = esp_camera_sensor_get();
    if (!s || q < 4 || q > 63) return false;   // 4 = best picture, 63 = smallest file
    s->set_quality(s, q);
    g_quality = q;
    return true;
}

static bool initCamera(const char* startFrame) {
    const uint32_t clocks[] = { 20000000, 10000000 };   // 20 MHz, then 10 MHz
    for (size_t i = 0; i < 2; i++) {
        camera_config_t cfg;
        fillCameraConfig(cfg, clocks[i]);
        Serial.printf("[cam] init at %u MHz ...\n", (unsigned)(clocks[i] / 1000000));
        esp_err_t err = esp_camera_init(&cfg);
        if (err != ESP_OK) {
            Serial.printf("[cam] init failed: 0x%x (%s)\n", err, esp_err_to_name(err));
            esp_camera_deinit();
            continue;
        }
        sensor_t* s = esp_camera_sensor_get();
        if (s) {
            s->set_vflip(s, DEFAULT_VFLIP);
            s->set_hmirror(s, 0);
        }
        applyFrameSize(startFrame);
        applyQuality(DEFAULT_QUALITY);
        delay(400);
        if (proveCapture()) {
            g_xclkHz = clocks[i];
            Serial.printf("[cam] ready: %s, quality %d, PSRAM %s, XCLK %u MHz\n",
                          g_frameName, g_quality, psramFound() ? "yes" : "NO",
                          (unsigned)(clocks[i] / 1000000));
            return true;
        }
        Serial.println("[cam] no frames delivered, trying a slower clock");
        esp_camera_deinit();
    }
    return false;
}

// ---------------------------------------------------------------
// Wi-Fi
// ---------------------------------------------------------------
static void onWifiEvent(arduino_event_id_t event, arduino_event_info_t info) {
    (void)info;
    if (event == ARDUINO_EVENT_WIFI_STA_DISCONNECTED) {
        if (g_everConnected && g_dropAtMs == 0) g_dropAtMs = millis() ? millis() : 1;
    } else if (event == ARDUINO_EVENT_WIFI_STA_GOT_IP) {
        if (!g_everConnected) {
            g_everConnected = true;
        } else if (g_dropAtMs != 0) {
            g_lastReconnMs = millis() - g_dropAtMs;
            g_reconnects++;
            g_dropAtMs = 0;
        }
    }
}

static IPAddress currentIp() { return g_apMode ? WiFi.softAPIP() : WiFi.localIP(); }

static void startWifi() {
    WiFi.onEvent(onWifiEvent);
    WiFi.mode(WIFI_STA);
    WiFi.setSleep(false);                 // power-save adds delay; switch it off
    WiFi.setAutoReconnect(true);
    WiFi.setHostname(CAM_HOSTNAME);
    WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
    Serial.printf("[wifi] joining hotspot \"%s\" ", WIFI_SSID);
    uint32_t t0 = millis();
    while (WiFi.status() != WL_CONNECTED && millis() - t0 < WIFI_CONNECT_TIMEOUT_MS) {
        delay(400);
        Serial.print(".");
    }
    Serial.println();
    if (WiFi.status() == WL_CONNECTED) {
        g_apMode = false;
        Serial.printf("[wifi] connected. IP address: %s   signal: %d dBm\n",
                      WiFi.localIP().toString().c_str(), WiFi.RSSI());
    } else if (FALLBACK_AP_ENABLED) {
        Serial.println("[wifi] could not join the hotspot. Starting the board's own network.");
        WiFi.disconnect(true);
        WiFi.mode(WIFI_AP);
        WiFi.softAP(FALLBACK_AP_SSID, FALLBACK_AP_PASSWORD);
        g_apMode = true;
        Serial.printf("[wifi] join network \"%s\" (password %s) then open http://%s\n",
                      FALLBACK_AP_SSID, FALLBACK_AP_PASSWORD, WiFi.softAPIP().toString().c_str());
    } else {
        Serial.println("[wifi] could not join the hotspot. Check name, password and 2.4 GHz.");
    }
    if (MDNS.begin(CAM_HOSTNAME)) {
        MDNS.addService("http", "tcp", 80);
        Serial.printf("[wifi] name on network: http://%s.local\n", CAM_HOSTNAME);
    }
}

// ---------------------------------------------------------------
// HTTP helpers and handlers
// ---------------------------------------------------------------
static void sendJsonHeaders(httpd_req_t* req) {
    httpd_resp_set_type(req, "application/json");
    httpd_resp_set_hdr(req, "Cache-Control", "no-store");
    httpd_resp_set_hdr(req, "Access-Control-Allow-Origin", "*");
}

// JSON status, shared by /status and /control
static int buildStatus(char* buf, size_t n) {
    return snprintf(buf, n,
        "{\"fw\":\"%s\",\"uptime_s\":%lu,\"mode\":\"%s\",\"ssid\":\"%s\",\"ip\":\"%s\","
        "\"rssi\":%d,\"heap\":%u,\"psram\":%u,\"reconnects\":%lu,\"last_outage_ms\":%lu,"
        "\"frame\":\"%s\",\"quality\":%d,\"flash\":%d,\"xclk_mhz\":%u}",
        g_fwName, (unsigned long)(millis() / 1000UL),
        g_apMode ? "ap" : "sta",
        g_apMode ? FALLBACK_AP_SSID : WiFi.SSID().c_str(),
        currentIp().toString().c_str(),
        g_apMode ? 0 : WiFi.RSSI(),
        (unsigned)ESP.getFreeHeap(), (unsigned)ESP.getFreePsram(),
        (unsigned long)g_reconnects, (unsigned long)g_lastReconnMs,
        g_frameName, g_quality, g_flashOn ? 1 : 0, (unsigned)(g_xclkHz / 1000000));
}

static esp_err_t pageHandler(httpd_req_t* req) {
    httpd_resp_set_type(req, "text/html");
    httpd_resp_set_hdr(req, "Cache-Control", "no-store");
    return httpd_resp_send(req, g_pageHtml, HTTPD_RESP_USE_STRLEN);
}

static esp_err_t statusHandler(httpd_req_t* req) {
    static char buf[400];
    buildStatus(buf, sizeof(buf));
    sendJsonHeaders(req);
    return httpd_resp_send(req, buf, HTTPD_RESP_USE_STRLEN);
}

// /control?var=NAME&val=VALUE
static esp_err_t controlHandler(httpd_req_t* req) {
    char query[96], var[24], val[24];
    if (httpd_req_get_url_query_str(req, query, sizeof(query)) != ESP_OK ||
        httpd_query_key_value(query, "var", var, sizeof(var)) != ESP_OK ||
        httpd_query_key_value(query, "val", val, sizeof(val)) != ESP_OK) {
        httpd_resp_send_err(req, HTTPD_400_BAD_REQUEST, "need var and val");
        return ESP_FAIL;
    }
    sensor_t* s = esp_camera_sensor_get();
    bool ok = (s != NULL);
    int v = atoi(val);
    if (ok) {
        if      (!strcmp(var, "frame"))      ok = applyFrameSize(val);
        else if (!strcmp(var, "quality"))    ok = applyQuality(v);
        else if (!strcmp(var, "brightness")) s->set_brightness(s, constrain(v, -2, 2));
        else if (!strcmp(var, "contrast"))   s->set_contrast(s, constrain(v, -2, 2));
        else if (!strcmp(var, "saturation")) s->set_saturation(s, constrain(v, -2, 2));
        else if (!strcmp(var, "awb"))        s->set_whitebal(s, v ? 1 : 0);
        else if (!strcmp(var, "aec"))        s->set_exposure_ctrl(s, v ? 1 : 0);
        else if (!strcmp(var, "agc"))        s->set_gain_ctrl(s, v ? 1 : 0);
        else if (!strcmp(var, "vflip"))      s->set_vflip(s, v ? 1 : 0);
        else if (!strcmp(var, "hmirror"))    s->set_hmirror(s, v ? 1 : 0);
        else if (!strcmp(var, "flash"))      setFlash(v != 0);
        else ok = false;
    }
    if (!ok) {
        httpd_resp_send_err(req, HTTPD_400_BAD_REQUEST, "bad setting");
        return ESP_FAIL;
    }
    return statusHandler(req);
}

// One still picture. Headers tell the page how long the camera took.
static esp_err_t captureHandler(httpd_req_t* req) {
    static char hCap[16], hW[12], hH[12];
    int64_t t0 = esp_timer_get_time();
    camera_fb_t* fb = esp_camera_fb_get();
    if (!fb) {
        httpd_resp_send_err(req, HTTPD_500_INTERNAL_SERVER_ERROR, "capture failed");
        return ESP_FAIL;
    }
    snprintf(hCap, sizeof(hCap), "%.1f", (esp_timer_get_time() - t0) / 1000.0);
    snprintf(hW, sizeof(hW), "%u", (unsigned)fb->width);
    snprintf(hH, sizeof(hH), "%u", (unsigned)fb->height);
    httpd_resp_set_type(req, "image/jpeg");
    httpd_resp_set_hdr(req, "Cache-Control", "no-store");
    httpd_resp_set_hdr(req, "X-Capture-Ms", hCap);
    httpd_resp_set_hdr(req, "X-Frame-W", hW);
    httpd_resp_set_hdr(req, "X-Frame-H", hH);
    esp_err_t r = httpd_resp_send(req, (const char*)fb->buf, fb->len);
    esp_camera_fb_return(fb);
    return r;
}

// Live video (MJPEG). Runs on its own server so the page keeps working.
static esp_err_t streamHandler(httpd_req_t* req) {
    httpd_resp_set_type(req, "multipart/x-mixed-replace;boundary=camframe");
    httpd_resp_set_hdr(req, "Access-Control-Allow-Origin", "*");
    httpd_resp_set_hdr(req, "Cache-Control", "no-store");
    char part[96];
    esp_err_t res = ESP_OK;
    while (true) {
        camera_fb_t* fb = esp_camera_fb_get();
        if (!fb) { res = ESP_FAIL; break; }
        int hl = snprintf(part, sizeof(part),
                          "\r\n--camframe\r\nContent-Type: image/jpeg\r\nContent-Length: %u\r\n\r\n",
                          (unsigned)fb->len);
        res = httpd_resp_send_chunk(req, part, hl);
        if (res == ESP_OK) res = httpd_resp_send_chunk(req, (const char*)fb->buf, fb->len);
        esp_camera_fb_return(fb);
        if (res != ESP_OK) break;          // viewer closed the page
    }
    return res;
}

static void addUri(httpd_handle_t h, const char* uri, esp_err_t (*fn)(httpd_req_t*)) {
    httpd_uri_t u = {};
    u.uri = uri;
    u.method = HTTP_GET;
    u.handler = fn;
    u.user_ctx = NULL;
    httpd_register_uri_handler(h, &u);
}

// extraRoutes (optional) lets a sketch add its own URLs to the port-80 server.
static void startServers(void (*extraRoutes)(httpd_handle_t) = NULL) {
    httpd_config_t cfg = HTTPD_DEFAULT_CONFIG();
    cfg.server_port = 80;
    cfg.max_uri_handlers = 16;
    cfg.stack_size = 8192;
    if (httpd_start(&g_httpMain, &cfg) == ESP_OK) {
        addUri(g_httpMain, "/",        pageHandler);
        addUri(g_httpMain, "/status",  statusHandler);
        addUri(g_httpMain, "/control", controlHandler);
        addUri(g_httpMain, "/capture", captureHandler);
        if (extraRoutes) extraRoutes(g_httpMain);
        Serial.println("[http] page server on port 80");
    } else {
        Serial.println("[http] FAILED to start the page server");
    }

    httpd_config_t sc = HTTPD_DEFAULT_CONFIG();
    sc.server_port = 81;
    sc.ctrl_port   = 32769;               // must differ from the first server
    if (httpd_start(&g_httpStream, &sc) == ESP_OK) {
        addUri(g_httpStream, "/stream", streamHandler);
        Serial.println("[http] video server on port 81");
    } else {
        Serial.println("[http] FAILED to start the video server");
    }
}

static void printWhereToBrowse() {
    Serial.println();
    Serial.println("=====================================================");
    Serial.printf (" Open this in a browser on the SAME Wi-Fi:  http://%s\n", currentIp().toString().c_str());
    Serial.printf (" (or http://%s.local on phones that support it)\n", CAM_HOSTNAME);
    Serial.println("=====================================================");
}
