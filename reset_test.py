#!/usr/bin/env python3

import serial
import time

def test_arduino():
    port = 'COM4'
    baud = 115200

    print("Testing Arduino communication...")

    try:
        # Open serial port
        ser = serial.Serial(port, baud, timeout=1)
        print("Port opened successfully")

        # Wait for Arduino to boot
        print("Waiting for Arduino to initialize...")
        time.sleep(3)

        # Send ID command
        print("Sending ID command...")
        ser.write(b"ID;\n")
        time.sleep(0.5)

        # Read response
        response = ser.read(ser.in_waiting)
        if response:
            print(f"Response received: {len(response)} bytes")
            # Print first part as text
            try:
                text_part = response[:100].decode('ascii', errors='ignore')
                print(f"Text: {text_part}")
            except:
                print("Could not decode as text")
        else:
            print("No response received")

        # Send turn signal command
        print("\nSending turn signal command...")
        ser.write(b"t=1;\n")
        time.sleep(0.5)

        response2 = ser.read(ser.in_waiting)
        if response2:
            print(f"Turn signal response: {len(response2)} bytes")
        else:
            print("No response to turn signal command")

        ser.close()
        print("Test completed")

    except Exception as e:
        print(f"Error: {e}")

if __name__ == "__main__":
    test_arduino()
