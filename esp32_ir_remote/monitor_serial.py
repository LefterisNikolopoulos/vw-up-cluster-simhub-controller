#!/usr/bin/env python3

import serial
import time

def monitor_serial(port='COM7', baudrate=115200):
    try:
        ser = serial.Serial(port, baudrate, timeout=1)
        print(f"Connected to {port} at {baudrate} baud")
        print("Press Ctrl+C to exit")
        print("-" * 50)

        while True:
            if ser.in_waiting > 0:
                data = ser.read(ser.in_waiting)
                try:
                    decoded = data.decode('utf-8', errors='replace')
                    print(decoded, end='')
                except UnicodeDecodeError:
                    print(f"Raw bytes: {data.hex()}")

            time.sleep(0.1)

    except serial.SerialException as e:
        print(f"Error opening serial port: {e}")
        print("Make sure the ESP32 is connected and the port is correct")
    except KeyboardInterrupt:
        print("\nExiting...")
    finally:
        if 'ser' in locals() and ser.is_open:
            ser.close()

if __name__ == "__main__":
    monitor_serial()
