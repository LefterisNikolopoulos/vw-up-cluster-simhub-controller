@echo off
echo ESP32 IR Remote Setup Script
echo ============================

REM Check if ESPHome is installed
esphome --version >nul 2>&1
if errorlevel 1 (
    echo ESPHome not found. Installing...
    pip install esphome
) else (
    echo ESPHome is already installed.
)

REM Check if secrets.yaml exists
if not exist "secrets.yaml" (
    echo Error: secrets.yaml not found!
    pause
    exit /b 1
)

REM Check if WiFi credentials are configured
findstr /C:"YOUR_WIFI_SSID" secrets.yaml >nul
if not errorlevel 1 (
    echo Warning: Please edit secrets.yaml and set your WiFi credentials before continuing!
    echo Press any key to continue anyway, or Ctrl+C to abort...
    pause
)

echo.
echo Setup complete! Run the following command to flash your ESP32:
echo esphome run esphome_ir_remote.yaml
echo.
pause
