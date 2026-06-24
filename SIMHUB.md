SimHub Custom Serial Device setup for VW_Up_Cluster

This guide explains how to configure SimHub to send RPM and Speed to the Arduino running the VW_Up_Cluster sketch.

1. Arduino/Sketch configuration
- Baud: 115200
- The sketch supports two input formats over serial:
  * Command syntax: `r=<rpm>;v=<speed>;` (e.g. `r=4000;v=100;`)  (SimHub: use two computed settings or a single expression that concatenates both in a single line with semicolons)
  * CSV syntax: `<rpm>,<speed>\n` (e.g. `4000,100\n`) (SimHub: single computed setting output string with newline)
- The sketch also sends `BL1`, `BL2`, `BL3` CAN packets to keep backlight alive when SimHub sends data.

2. SimHub configuration (Custom Serial Device)
- Add a new Custom Serial Device in SimHub.
- Choose the correct COM port (e.g. COM4) and Baud: 115200.
- In the `Computed Settings` section add one setting of type `String` with an expression like:

  round([RPM],0) + "," + round([Speed],0) + "\n"

- Or, if you want to use the `r=...;v=...;` command style, use one expression per variable and concatenate, for example:

  "r=" + round([RPM],0) + ";v=" + round([Speed],0) + ";\n"

- Make sure you enable `Auto send` (or set the send interval) so the value is sent periodically.
- Optionally: Enable `Append New Line` inside SimHub's computed setting or add `"\n"` to your expression.

3. Testing
- Close any Serial Monitor / PlatformIO Monitor so SimHub has exclusive access to the COM port.
- Start the Custom Serial Device in SimHub and ensure SimHub reports it's connected (green dot).
- Monitor the Arduino CAN output via the debug log (PlatformIO Monitor is not possible while SimHub is connected). To test locally, use the `send_rpm_speed.py` script in this project which sends RPM/Speed CSV strings over serial.
  - The `send_rpm_speed.py` script requires Python and the `pyserial` package. Install it with:
    ```powershell
    python -m pip install pyserial
    ```
  - After installing, run the script with:
    ```powershell
    python .\send_rpm_speed.py
    ```

4. Notes / Troubleshooting
- The Arduino Mega auto-resets on serial connect; this causes the sketch `setup()` to run again on connect. To avoid the boot sweep on a new serial connection, the sketch stores a byte in EEPROM to run the sweep only once on first power-up.
- If you still experience flicker or no speed movement:
  - Ensure SimHub is sending values.
  - Use larger values (e.g. `160` km/h) to ensure calibration factor is set correctly.
  - Verify that `setSpeed()` uses the VW spec calibration factor: 148. The sketch also updates the distance counter which must be incremented to show the speed needle moving correctly.

5. Example expressions
- CSV style (recommended):
  round([RPM],0) + "," + round([Speed],0) + "\n"
- Command style:
  "r=" + round([RPM],0) + ";v=" + round([Speed],0) + ";\n"

If you need a different format, or the cluster requires a different encoding, we can adapt the Arduino sketch's `getCommands()` parser accordingly.

6. Advanced: SH; (multi-field) protocol (example from e87-cluster-simhub)
- If you want to stream multiple telemetry fields in a single serial line, you can use a formatted `SH;` protocol where values are semicolon separated and the message ends with a newline.
- Example JavaScript expression (SimHub custom JS plugin) for Assetto Corsa / ETS2 like the `e87-cluster-simhub` project:
```
`SH;${ignition};${engine_running};${lights_side};${lights_dip};${lights_main};${lights_front_fog};${lights_rear_fog};${lights_indicators};${rpm};${speed};${fuel};${engine_temperature};${handbrake};${abs};${airbag};${seatbelt};${hour};${minute};${second};${day};${month};${year};\n`;
```
- The Arduino sketch can parse SH lines and map fields (RPM & Speed at minimum) to the cluster. The advantage is a single computed setting in SimHub sends all data at once.

7. Admin serial commands
- `SWEEP=1;` -> Re-run the boot needle sweep (good for testing)
- `CLR=1;` -> Clear the sweep flag in EEPROM so the next powercycle will run sweep

