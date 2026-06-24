import time
try:
    import serial
except ImportError:
    serial = None
    print("Missing dependency: pyserial. Install it with: python -m pip install pyserial")

# Ρύθμισε το COM port και το baud rate ανάλογα με το Arduino σου
# Για να βρεις το σωστό port: Στο Device Manager (Windows) κοιτάξε Ports > Arduino ή USB Serial
PORT = 'COM4'  # Άλλαξε σε COM3, COM5 κλπ. αν χρειάζεται
BAUDRATE = 115200

def send_rpm_calibration():
    if serial is None:
        print("Cannot run without pyserial. Install it first.")
        return

    try:
        ser = serial.Serial(PORT, BAUDRATE, timeout=1)
        ser.setDTR(False)  # Prevent Arduino reset
        ser.setRTS(False)  # Also prevent RTS reset
        print(f"Connected to {PORT} at {BAUDRATE} baud.")
        time.sleep(2)  # Wait for Arduino to reset

        # RPM values for calibration: 0, 1000, 2000, ..., 7000πυτηον 
        rpm_values = [0, 1000, 2000]

        for rpm in rpm_values:
            # Send RPM, speed 0 (only RPM changes)
            message = f"{rpm},0\n"
            ser.write(message.encode())
            print(f"Sent: {message.strip()} - Check tachometer at {rpm} RPM")
            time.sleep(3)  # Wait 3 seconds to observe

        # Back to 0
        ser.write(b"0,0\n")
        print("Sent: 0,0 - Back to zero")

        ser.close()
        print("Calibration complete. Note the tachometer readings for each RPM value.")

    except serial.SerialException as e:
        print(f"Serial error: {e}")
        print("Make sure the Arduino is connected and the port is correct.")

if __name__ == "__main__":
    send_rpm_calibration()