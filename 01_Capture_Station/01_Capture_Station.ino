// =====================================================
// 01  CAPTURE STATION   (builds the picture data set)
//
// The ESP32-CAM joins the phone hotspot and serves a web page. On that page
// you point the camera at a plant, say "healthy" or "diseased", and press a
// button. The picture is saved by the browser with a clear file name, and a
// manifest.csv records, for every picture: label, crop, plant ID, distance,
// light, picture size, JPEG bytes, Wi-Fi signal, time, and more.
//
// These pictures are used to test the plant-health classifier on pictures
// that really come from the rover's camera.
//
// How to use it: see MANUAL_FOR_NIVEA.txt (part 4).
//
// Board: "AI Thinker ESP32-CAM", PSRAM: Enabled, Serial Monitor 115200.
// =====================================================

#include "page.h"        // the web page (PAGE_HTML)
#include "cam_common.h"

void setup() {
    Serial.begin(115200);
    delay(1500);
    Serial.println();
    Serial.println("=========== 01 CAPTURE STATION ===========");
    setFlash(false);
    g_fwName = "01-capture-station";
    g_pageHtml = PAGE_HTML;

    if (!initCamera("VGA")) {
        Serial.println("Camera failed. Flash 00_Camera_Check and read its advice.");
        return;
    }
    startWifi();
    startServers();
    printWhereToBrowse();
}

void loop() {
    // Print the signal strength every 10 s so the Serial Monitor is a second log.
    static uint32_t last = 0;
    if (millis() - last > 10000) {
        last = millis();
        if (!g_apMode) {
            Serial.printf("[t=%lus] signal %d dBm, free heap %u KB, reconnects %lu\n",
                          (unsigned long)(millis() / 1000), WiFi.RSSI(),
                          (unsigned)(ESP.getFreeHeap() / 1024), (unsigned long)g_reconnects);
        }
    }
    delay(50);
}
