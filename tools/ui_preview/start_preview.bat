@echo off
title JAVIT ESP32-S31 Local Preview Server (Port 8080)
cd /d "%~dp0..\.."
echo ============================================================
echo   JAVIT ESP32-S31 UI & 3D Studio Server
echo   - Stark HUD 1024x600 : http://localhost:8080/tools/ui_preview/index.html
echo   - 3D Iron Man Studio : http://localhost:8080/tools/ui_preview/studio3d.html
echo ============================================================
start "" "http://localhost:8080/tools/ui_preview/index.html"
"C:\Users\BELL_BKT\.platformio\penv\Scripts\python.exe" -m http.server 8080
pause
