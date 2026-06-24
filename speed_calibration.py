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

def send_speed_calibration():
    if serial is None:
        print("Cannot run without pyserial. Install it first.")
        return

    try:
        ser = serial.Serial(PORT, BAUDRATE, timeout=1)
        ser.setDTR(False)  # Prevent Arduino reset
        ser.setRTS(False)  # Also prevent RTS reset
        print(f"Connected to {PORT} at {BAUDRATE} baud.")
        time.sleep(2)  # Wait for Arduino to settle

        # Speed values for calibration: 0, 10, 50, 100, 160 (units: mph or km/h depending on your cluster)
        speed_values = [0, 10, 50, 100, 160]

        for spd in speed_values:
            # Send RPM 0, Speed spd (only speed changes)
            message = f"0,{spd}\n"
            ser.write(message.encode())
            print(f"Sent: {message.strip()} - Check speedometer at {spd}")
            time.sleep(3)  # Wait 3 seconds to observe

        # Back to 0
        ser.write(b"0,0\n")
        print("Sent: 0,0 - Back to zero")

        ser.close()
        print("Calibration complete. Note the speedometer readings for each speed value.")

    except serial.SerialException as e:
        print(f"Serial error: {e}")
        print("Make sure the Arduino is connected and the port is correct.")

if __name__ == "__main__":
    send_speed_calibration()