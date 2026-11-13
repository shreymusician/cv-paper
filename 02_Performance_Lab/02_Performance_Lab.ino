// =====================================================
// 02  PERFORMANCE LAB   (speed, delivery, stream rate, stability, range)
//
// The ESP32-CAM joins the phone hotspot and serves a web page with four tests:
//   1. Camera speed       - measured INSIDE the board (this file, /bench)
//   2. Picture delivery   - time for one picture to reach the browser
//   3. Live stream rate   - frames per second of the video stream
//   4. Stability / range  - signal strength, reply time, reconnects over time
// Every finished test adds a row to a results table that can be downloaded
// as CSV. Raw per-picture / per-second logs can be downloaded too.
//
// How to use it: see MANUAL_FOR_NIVEA.txt (parts 5 and 6).
//
// Board: "AI Thinker ESP32-CAM", PSRAM: Enabled, Serial Monitor 115200.
// =====================================================

#include <algorithm>
#include "page.h"        // the web page (PAGE_HTML)
#include "cam_common.h"

// ---------------------------------------------------------------
// /bench?fs=VGA&q=12&n=100
// Takes n pictures back to back and times each one. The Wi-Fi is not used for
// the pictures, so this is the speed of the camera + JPEG hardware alone.
// ---------------------------------------------------------------
static uint32_t g_us[300];
static uint32_t g_bytes[300];

static esp_err_t benchHandler(httpd_req_t* req) {
    char query[96], fsn[16] = "VGA", qs[8] = "12", ns[8] = "100";
    if (httpd_req_get_url_query_str(req, query, sizeof(query)) == ESP_OK) {
        httpd_query_key_value(query, "fs", fsn, sizeof(fsn));
        httpd_query_key_value(query, "q",  qs,  sizeof(qs));
        httpd_query_key_value(query, "n",  ns,  sizeof(ns));
    }
    int q = atoi(qs);
    int n = constrain(atoi(ns), 10, 300);
    if (!applyFrameSize(fsn) || !applyQuality(q)) {
        httpd_resp_send_err(req, HTTPD_400_BAD_REQUEST, "size or quality not available");
        return ESP_FAIL;
    }

    for (int i = 0; i < 5; i++) {                      // warm-up, not counted
        camera_fb_t* w = esp_camera_fb_get();
        if (w) esp_camera_fb_return(w);
    }

    int ok = 0;
    unsigned w = 0, h = 0;
    int64_t tStart = esp_timer_get_time();
    for (int i = 0; i < n; i++) {
        int64_t t0 = esp_timer_get_time();
        camera_fb_t* fb = esp_camera_fb_get();
        int64_t t1 = esp_timer_get_time();
        if (!fb) continue;
        g_us[ok]    = (uint32_t)(t1 - t0);
        g_bytes[ok] = (uint32_t)fb->len;
        w = fb->width;  h = fb->height;
        esp_camera_fb_return(fb);
        ok++;
    }
    double totalS = (esp_timer_get_time() - tStart) / 1e6;
    if (ok == 0) {
        httpd_resp_send_err(req, HTTPD_500_INTERNAL_SERVER_ERROR, "no frames");
        return ESP_FAIL;
    }

    double sumUs = 0, sumB = 0;
    uint32_t minB = 0xFFFFFFFF, maxB = 0;
    for (int i = 0; i < ok; i++) {
        sumUs += g_us[i];
        sumB  += g_bytes[i];
        if (g_bytes[i] < minB) minB = g_bytes[i];
        if (g_bytes[i] > maxB) maxB = g_bytes[i];
    }
    std::sort(g_us, g_us + ok);
    double p50 = g_us[(int)(0.50 * (ok - 1))] / 1000.0;
    double p95 = g_us[(int)(0.95 * (ok - 1))] / 1000.0;
    double mx  = g_us[ok - 1] / 1000.0;

    static char out[420];
    snprintf(out, sizeof(out),
        "{\"frame\":\"%s\",\"quality\":%d,\"w\":%u,\"h\":%u,\"n\":%d,\"ok\":%d,\"total_s\":%.2f,"
        "\"fps\":%.2f,\"grab_mean_ms\":%.2f,\"grab_p50_ms\":%.2f,\"grab_p95_ms\":%.2f,\"grab_max_ms\":%.2f,"
        "\"bytes_mean\":%.0f,\"bytes_min\":%u,\"bytes_max\":%u,\"heap\":%u}",
        g_frameName, g_quality, w, h, n, ok, totalS,
        ok / totalS, sumUs / ok / 1000.0, p50, p95, mx,
        sumB / ok, (unsigned)minB, (unsigned)maxB, (unsigned)ESP.getFreeHeap());
    sendJsonHeaders(req);
    return httpd_resp_send(req, out, HTTPD_RESP_USE_STRLEN);
}

static void addExtraRoutes(httpd_handle_t h) {
    addUri(h, "/bench", benchHandler);
}

void setup() {
    Serial.begin(115200);
    delay(1500);
    Serial.println();
    Serial.println("=========== 02 PERFORMANCE LAB ===========");
    setFlash(false);
    g_fwName = "02-performance-lab";
    g_pageHtml = PAGE_HTML;

    if (!initCamera("VGA")) {
        Serial.println("Camera failed. Flash 00_Camera_Check and read its advice.");
        return;
    }
    startWifi();
    startServers(addExtraRoutes);
    printWhereToBrowse();
}

void loop() {
    // Serial copy of the log: one line every 5 s (useful if the browser is closed).
    static uint32_t last = 0;
    if (millis() - last > 5000) {
        last = millis();
        if (!g_apMode) {
            Serial.printf("[t=%lus] rssi %d dBm, heap %u KB, psram %u KB, reconnects %lu, last outage %lu ms\n",
                          (unsigned long)(millis() / 1000), WiFi.RSSI(),
                          (unsigned)(ESP.getFreeHeap() / 1024), (unsigned)(ESP.getFreePsram() / 1024),
                          (unsigned long)g_reconnects, (unsigned long)g_lastReconnMs);
        }
    }
    delay(50);
}
