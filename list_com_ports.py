#!/usr/bin/env python3

import serial.tools.list_ports

def main():
    print("Available serial ports:")
    ports = list(serial.tools.list_ports.comports())
    if not ports:
        print("No serial ports found!")
        return

    for port in ports:
        print(f"  {port.device}: {port.description}")

    # Try to find Arduino
    arduino_ports = [p for p in ports if 'Arduino' in p.description or 'Mega' in p.description or 'COM4' in p.device]
    if arduino_ports:
        print(f"\nFound Arduino on: {arduino_ports[0].device}")
    else:
        print("\nNo Arduino found in available ports")

if __name__ == "__main__":
    main()
