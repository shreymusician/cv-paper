// =====================================================
// 00  CAMERA CHECK   (flash this FIRST)
//
// Purpose: prove that the ESP32-CAM board, its camera ribbon cable, the PSRAM
// and the power supply all work, BEFORE any Wi-Fi tests. No Wi-Fi is used.
//
// What it does
//   1. prints the chip, flash size and PSRAM size
//   2. starts the camera
//   3. takes 20 pictures at each of 3 sizes and prints, per size:
//        - average and worst time to get one picture
//        - average, smallest and largest picture size in bytes
//   4. blinks the white flash LED once
//   5. prints   RESULT: PASS   or   RESULT: FAIL  with the reason
//
// How to use it
//   - Board: "AI Thinker ESP32-CAM", PSRAM: Enabled
//   - Open Serial Monitor at 115200 baud, press the small RST button
//   - Copy everything the Serial Monitor printed into a text file and keep it
//     (the manual says where). The numbers are useful for the paper.
// =====================================================

#include "cam_common.h"

static const char* SIZES[] = { "QVGA", "VGA", "SVGA" };

static void runSize(const char* name) {
    if (!applyFrameSize(name)) { Serial.printf("  %s: could not select this size\n", name); return; }
    const int N = 20;
    uint32_t sumUs = 0, maxUs = 0;
    size_t   sumB = 0, minB = (size_t)-1, maxB = 0;
    int okCount = 0;
    for (int i = 0; i < N; i++) {
        int64_t t0 = esp_timer_get_time();
        camera_fb_t* fb = esp_camera_fb_get();
        uint32_t us = (uint32_t)(esp_timer_get_time() - t0);
        if (!fb) continue;
        size_t len = fb->len;
        esp_camera_fb_return(fb);
        okCount++;
        sumUs += us;  if (us > maxUs) maxUs = us;
        sumB += len;  if (len < minB) minB = len;  if (len > maxB) maxB = len;
    }
    if (okCount == 0) { Serial.printf("  %s: NO FRAMES\n", name); return; }
    Serial.printf("  %-5s frames ok %2d/%d | grab time avg %.1f ms, worst %.1f ms | JPEG bytes avg %u, min %u, max %u\n",
                  name, okCount, N, sumUs / 1000.0 / okCount, maxUs / 1000.0,
                  (unsigned)(sumB / okCount), (unsigned)minB, (unsigned)maxB);
}

void setup() {
    Serial.begin(115200);
    delay(1500);
    Serial.println();
    Serial.println("=========== 00 CAMERA CHECK ===========");
    Serial.printf("Chip: %s, revision %d, %d core(s), %u MHz\n",
                  ESP.getChipModel(), (int)ESP.getChipRevision(), (int)ESP.getChipCores(),
                  (unsigned)ESP.getCpuFreqMHz());
    Serial.printf("Flash: %u KB\n", (unsigned)(ESP.getFlashChipSize() / 1024));
    Serial.printf("PSRAM: %s, total %u KB, free %u KB\n",
                  psramFound() ? "found" : "NOT FOUND",
                  (unsigned)(ESP.getPsramSize() / 1024), (unsigned)(ESP.getFreePsram() / 1024));
    Serial.printf("Free heap: %u KB\n", (unsigned)(ESP.getFreeHeap() / 1024));

    bool ok = initCamera("VGA");
    if (!ok) {
        Serial.println();
        Serial.println("RESULT: FAIL - the camera did not deliver pictures.");
        Serial.println("  Check, in this order:");
        Serial.println("  1. Power: use a good 5V supply (USB 2A / the MB programmer). Weak power is the #1 cause.");
        Serial.println("  2. The camera ribbon cable: lift the black latch, push the cable in fully, close the latch.");
        Serial.println("  3. Board setting: AI Thinker ESP32-CAM and PSRAM enabled.");
        Serial.println("  4. Wiring: GPIO0 must NOT be connected to GND when running (that is only for flashing).");
        return;
    }

    sensor_t* s = esp_camera_sensor_get();
    if (s) Serial.printf("Camera sensor id: 0x%02X (0x26 = OV2640)\n", s->id.PID);

    Serial.println("Speed test (20 pictures per size, nothing else running):");
    for (size_t i = 0; i < sizeof(SIZES) / sizeof(SIZES[0]); i++) runSize(SIZES[i]);
    applyFrameSize("VGA");

    setFlash(true);  delay(300);  setFlash(false);
    Serial.println("Flash LED blinked once.");

    bool good = psramFound();
    Serial.println();
    if (good) Serial.println("RESULT: PASS - board, camera and PSRAM work.");
    else      Serial.println("RESULT: FAIL - PSRAM not found. Choose PSRAM: Enabled in the Tools menu.");
}

void loop() { delay(1000); }
