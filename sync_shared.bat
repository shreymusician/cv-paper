@echo off
rem ---------------------------------------------------------------
rem  Copies the shared files from _shared into the three sketch folders.
rem  Run this after you edit _shared\wifi_config.h (your hotspot name and
rem  password). Double-click it, or run it from a terminal.
rem ---------------------------------------------------------------
cd /d "%~dp0"
for %%D in (00_Camera_Check 01_Capture_Station 02_Performance_Lab) do (
  copy /Y "_shared\wifi_config.h" "%%D\wifi_config.h" >nul
  copy /Y "_shared\cam_common.h"  "%%D\cam_common.h"  >nul
  echo updated %%D
)
echo.
echo Done. Now open the sketch you want in Arduino IDE and upload it.
pause
