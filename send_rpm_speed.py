import time
try:
	import serial
except ImportError:
	serial = None
	print("Missing dependency: pyserial. The script will run in dry-run mode unless you install pyserial.")
	print("Install it with: python -m pip install pyserial")

# Ρύθμισε το COM port και το baud rate ανάλογα με το Arduino σου
# Για να βρεις το σωστό port: Στο Device Manager (Windows) κοιτάξε Ports > Arduino ή USB Serial
SERIAL_PORT = 'COM4'  # άλλαξε αν χρειάζεται, π.χ. 'COM3'
BAUD_RATE = 115200

# Δημιουργία σύνδεσης
DRY_RUN = False
if serial is None:
	DRY_RUN = True

if not DRY_RUN:
	try:
		ser = serial.Serial(SERIAL_PORT, BAUD_RATE, timeout=1)
		time.sleep(2)  # Περιμένουμε να ανοίξει η σύνδεση
		print(f"Connected to {SERIAL_PORT} at {BAUD_RATE} baud")
	except Exception as e:
		print(f"Could not open serial port {SERIAL_PORT}: {e}")
		print("Falling back to dry-run mode.")
		DRY_RUN = True

# Στέλνουμε συνεχώς τιμές RPM και Speed (αφήνουμε τη σύνδεση ανοιχτή ώστε να μην κάνει reset το Arduino)
try:
	while True:
		# Ramp up speed and rpm
		for speed in range(0, 161, 10):
			rpm = int(speed * 30)  # rough RPM ~ speed*30 (adjust for your sim)
			msg = f"{rpm},{speed}\n"
			if DRY_RUN:
				print(f"[DRY] Would send: {msg.strip()}")
			else:
				ser.write(msg.encode())
				print(f"Sent: {msg.strip()}")
			time.sleep(3)
		# Ramp down
		for speed in range(160, -1, -10):
			rpm = int(speed * 30)
			msg = f"{rpm},{speed}\n"
			if DRY_RUN:
				print(f"[DRY] Would send: {msg.strip()}")
			else:
				ser.write(msg.encode())
				print(f"Sent: {msg.strip()}")
			time.sleep(3)
except KeyboardInterrupt:
	print("Stopped by user")
finally:
	if not DRY_RUN and 'ser' in globals():
		ser.close()
