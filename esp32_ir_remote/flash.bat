@echo off
echo Flashing ESP32 IR Remote...
echo ===========================

REM Validate configuration
python -m esphome config esphome_ir_remote.yaml
if errorlevel 1 (
    echo Configuration validation failed!
    pause
    exit /b 1
)

echo Configuration is valid!

REM Flash the device
python -m esphome run esphome_ir_remote.yaml

echo.
echo If flashing was successful, your ESP32 should now be running the IR remote control firmware.
echo.
pause
