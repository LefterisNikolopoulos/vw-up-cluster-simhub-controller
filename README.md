# VW Up! Instrument Cluster CAN-Bus Controller (SimHub Integration)

An embedded electronics and software solution designed to interface a physical **Volkswagen Up! (2018 model, PQ platform) instrument cluster** with a PC for racing simulators. 

Using an **Arduino Mega 2560** (or Arduino Micro) and an **MCP2515 CAN bus controller**, the system translates live telemetry data from PC games (via **SimHub**) into raw CAN-bus packets. This drives the physical cluster dials (Speed, RPM, Fuel) and warning indicators (Brakes, Headlights, Seatbelts, Turn Signals, and Doors) in real-time.

## 🎬 Demonstration

https://github.com/user-attachments/assets/1cb636fa-9b45-4cf3-ab93-cc8faf5a7adb



*(You can see a video demo showing the cluster in action by playing the embedded video in the repository files or on the GitHub project page).*

---

## 🛠️ Technical Features & Implementation

*   **Real-time SimHub Telemetry Parsing**: Parses serial data stream over USB (115200 baud) sent by SimHub. Supports both CSV syntax (`RPM,Speed\n`) and parameterized command syntax (`r=RPM;v=Speed;`).
*   **Needle Sweep on Startup**: Performs a visual sweep of the gauges on first power-up. Incorporates EEPROM storage flags to prevent the needles from re-sweeping during game launches (since Arduino auto-resets on new serial connections).
*   **Odometer-Synced Speedometer Control**: Speeds are calculated and driven in sync with simulated odometer distance increments (PQ platform CAN specs) to ensure the speedometer needle moves smoothly without lag.
*   **Warning Indicators (Flash/Warning Lights)**:
    *   *Turn Signals*: Includes left, right, and hazard signals with custom auto-blinking logic.
    *   *System Alarms*: Handbrake, Seatbelt, Battery charging, TPMS (Tire Pressure), EPC, and DPF warning lights.
    *   *Headlights*: High beam and fog light status indicators.
*   **Interactive Door Status**: Supports detailed open/close states for Front Left, Front Right, Rear Left, Rear Right doors, Bonnet, and Trunk using custom CAN-bus bitmasks.
*   **Analog Fuel Gauge Emulator**: Controls the physical analog fuel gauge on the cluster using a digital resistor ladder connected to pins 3, 4, 5, 6, 7, 8, 10, 11, and 12.
*   **Auto-Keep-Alive Packets**: Automatically sends periodic heartbeat CAN packets (e.g. `0x470` etc.) to wake the dashboard cluster and keep the backlights active when telemetry data is streaming.

---

## 🔌 Hardware Pinout & Wiring

### Arduino Mega 2560 to MCP2515 CAN Module:
*   `CS` -> Pin 53 (SS)
*   `INT` -> Pin 2
*   `SCK` -> Pin 52 (SPI SCK)
*   `MOSI` -> Pin 51 (SPI MOSI)
*   `MISO` -> Pin 50 (SPI MISO)
*   `VCC` -> +5V
*   `GND` -> GND

### Fuel Gauge Resistor Ladder:
*   Pins: 3, 4, 5, 6, 7, 8, 10, 11, 12 (Digital output outputs to resistor network)
*   Switched power control output: Pin A5

---

## 🎮 SimHub Configuration

To stream telemetry from SimHub to the controller:

1.  Open **SimHub** -> **Custom Serial Devices** -> **Add New Device**.
2.  Select the correct **COM Port** of your Arduino and set Baud rate to `115200`.
3.  Under **Computed Settings**, add a new String computed setting with the following expression:
    ```javascript
    "r=" + round([RPM],0) + ";v=" + round([Speed],0) + ";\n"
    ```
4.  Ensure **Auto Send** is checked and the send interval is set to target 20-50ms for smooth updates.

---

## 🐍 Calibration & Testing Utilities (Python)

The repository includes several Python scripts to assist in calibration and offline testing (located in the root directory):
*   `telemetry_test_sender.py` - Simulates a running game by sending live RPM/Speed sweeps over the serial port.
*   `calibrate_speed.py` / `calibrate_rpm.py` - Custom scripts to calibrate the gauge needle step sizes against CAN-bus values.
*   `monitor_serial_can.py` - Listens to serial logs to debug CAN packet transmissions.

*Install dependencies with: `pip install -r requirements.txt` before running the utilities.*

---

## 📦 Compilation & Upload (PlatformIO)

This project is built using the **PlatformIO** ecosystem (VS Code extension).
1.  Open the project folder `VW_Up_Cluster` in VS Code with PlatformIO installed.
2.  PlatformIO will automatically download the necessary dependencies specified in `platformio.ini` (e.g. Seeed CAN Shield and Cory Fowler MCP CAN library).
3.  Click **Upload** or run `pio run -t upload` from the terminal.
