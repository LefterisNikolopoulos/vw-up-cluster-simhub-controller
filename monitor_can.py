#!/usr/bin/env python3
# -*- coding: utf-8 -*-

import serial
import time
import sys
from datetime import datetime

# Serial port settings for VW Cluster Controller
SERIAL_PORT = 'COM4'  # Change if different
BAUD_RATE = 115200
TIMEOUT = 1
LOG_FILE = 'can_log.txt'

def monitor_serial():
    """
    Monitor serial output from VW Cluster Controller
    """
    try:
        ser = serial.Serial(SERIAL_PORT, BAUD_RATE, timeout=TIMEOUT)
        print(f"Connected to {SERIAL_PORT} at {BAUD_RATE} baud")
        print(f"Logging to {LOG_FILE}")
        print("Monitoring CAN messages... Press Ctrl+C to stop")

        with open(LOG_FILE, 'a') as log:
            log.write(f"\n--- Session started at {datetime.now()} ---\n")

        while True:
            if ser.in_waiting > 0:
                line = ser.readline().decode('utf-8', errors='ignore').strip()
                if line:
                    timestamp = datetime.now().strftime('%H:%M:%S.%f')[:-3]
                    print(f"[{timestamp}] {line}")
                    with open(LOG_FILE, 'a') as log:
                        log.write(f"[{timestamp}] {line}\n")
            time.sleep(0.01)  # Small delay to prevent CPU hogging

    except serial.SerialException as e:
        print(f"Serial error: {e}")
        print("Make sure the VW controller is connected and COM4 is correct")
        print("You may need to install pyserial: pip install pyserial")
    except KeyboardInterrupt:
        print("\nStopping monitor...")
    finally:
        if 'ser' in locals():
            ser.close()

if __name__ == "__main__":
    monitor_serial()