// =====================================================
// WIFI SETTINGS  -  EDIT THIS FILE ONCE, THEN RUN sync_shared.bat
// =====================================================
//
// The ESP32-CAM joins YOUR PHONE'S MOBILE HOTSPOT. Then you open the web page
// from a phone or laptop that is connected to the SAME hotspot.
//
// IMPORTANT (this is the reason for most "it does not connect" problems):
//   * The ESP32 only understands 2.4 GHz Wi-Fi. Set the hotspot to 2.4 GHz.
//       Android : Hotspot settings -> AP band -> 2.4 GHz
//       iPhone  : Personal Hotspot -> turn ON "Maximise Compatibility"
//   * Keep the hotspot screen open / hotspot switched on while connecting.
//   * No special characters if you can avoid them in the name and password.
//
// Do not share this file after you type your real password into it.

#define WIFI_SSID        "PUT_HOTSPOT_NAME_HERE"
#define WIFI_PASSWORD    "PUT_HOTSPOT_PASSWORD_HERE"

// Name used on the network. Some phones can open  http://camresearch.local
// but the IP address printed in the Serial Monitor always works.
#define CAM_HOSTNAME     "camresearch"

// How long to wait for the hotspot before giving up (milliseconds).
#define WIFI_CONNECT_TIMEOUT_MS  20000

// If the hotspot cannot be joined, the board makes its OWN Wi-Fi network so
// the page still works. Join it from the phone, then open http://192.168.4.1
// (password must be at least 8 characters).
#define FALLBACK_AP_ENABLED   1
#define FALLBACK_AP_SSID      "CAM-RESEARCH"
#define FALLBACK_AP_PASSWORD  "camresearch1"
