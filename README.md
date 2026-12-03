# ESP32-CAM Test Sketches

Sketches for checking and measuring an AI-Thinker ESP32-CAM (OV2640), controlled from a web page.

| Folder | Purpose |
|---|---|
| `00_Camera_Check` | Confirm the camera works |
| `01_Capture_Station` | Collect pictures from a browser |
| `02_Performance_Lab` | Measure camera and streaming performance |
| `_shared` | Common camera and Wi-Fi settings |

Set your Wi-Fi details in `_shared/wifi_config.h`, run `sync_shared.bat`, then upload a sketch with the Arduino IDE. Never commit real Wi-Fi passwords.
