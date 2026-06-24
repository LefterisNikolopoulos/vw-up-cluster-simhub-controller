#!/bin/bash

echo "ESP32 IR Remote Setup Script"
echo "============================"

# Check if ESPHome is installed
if ! command -v esphome &> /dev/null; then
    echo "ESPHome not found. Installing..."
    pip install esphome
else
    echo "ESPHome is already installed."
fi

# Check if secrets.yaml exists and has been configured
if [ ! -f "secrets.yaml" ]; then
    echo "Error: secrets.yaml not found!"
    exit 1
fi

# Check if WiFi credentials are set
if grep -q "YOUR_WIFI_SSID" secrets.yaml; then
    echo "Warning: Please edit secrets.yaml and set your WiFi credentials before continuing!"
    echo "Press Enter to continue anyway, or Ctrl+C to abort..."
    read
fi

echo "Setup complete! Run the following command to flash your ESP32:"
echo "esphome run esphome_ir_remote.yaml"
