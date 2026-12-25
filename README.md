# Arduino and Embedded Systems Projects

A collection of embedded-systems and IoT experiments built around Arduino-compatible boards and ESP32. The repository contains separate projects covering password-based access control, motor protection monitoring, and vibration-based appliance anomaly detection.

Each folder is an independent project with its own firmware and, where applicable, a Python dashboard or backend.

## Projects

### 1. IoT Smart Door Lock — `IOT_Project_2_Final/`

**Main file:** `IOT_Project_2_Final.ino`

A keypad-based electronic lock prototype with LCD feedback, Bluetooth commands, EEPROM password storage, and basic access-event logging.

Implemented features:
- 4×4 keypad password entry.
- 16×2 LCD status messages.
- Password stored in EEPROM and loaded at startup.
- Bluetooth serial commands to update the password (`SET:<password>`) and request a one-time password (`OTP`).
- Green LED for accepted access; red LED and buzzer for rejected access.
- Temporary lockout after three failed attempts.
- Basic access success/failure records stored in EEPROM.

**Libraries:** LiquidCrystal, Keypad, SoftwareSerial, and EEPROM (typically included with the Arduino core).

**Hardware indicated by the sketch:** Arduino board with sufficient I/O, 4×4 keypad, 16×2 parallel LCD, Bluetooth serial module, buzzer, LEDs, and resistors.

> Security note: this is an educational prototype, not a production access-control system. The default password is visible in the sketch, the OTP generation is not cryptographically secure, and Bluetooth password changes are not authenticated. Change the default password and do not use this design to protect real property without substantial security improvements.

### 2. IoT Motor Protection System — `MC_Project/`

**Main file:** `MC_Project.ino`

An ESP32-based motor monitoring prototype that accepts current, temperature, and voltage values through the serial monitor, checks them against configurable limits, and reports status through Blynk.

Implemented features:
- Serial input in the format `current temperature voltage`.
- Configurable overcurrent, overtemperature, overvoltage, and undervoltage thresholds.
- Relay output used to enable/disable the monitored motor circuit.
- LED and buzzer fault indication.
- Blynk virtual-pin updates for measurements, fault status, reason, and affected component.
- NTP-based timestamping and a Blynk event notification when a fault state is first detected.

**Libraries/platform:** ESP32 Arduino core, Blynk library, and the ESP32 time support.

**Hardware indicated by the sketch:** ESP32, relay module, LED, buzzer, and a suitable sensing/input interface. In the current code, measurements are entered over Serial rather than acquired from physical current, voltage, and temperature sensors.

### 3. Vibration-Based Appliance Monitoring — `ML_Project/`

This project combines an ESP32 vibration-sensor reading sketch with a Python anomaly-detection backend and Streamlit dashboard.

| File | Purpose |
|---|---|
| `ML_Project.ino` | Reads an analogue vibration sensor on ESP32 GPIO 34 and prints the value over Serial. |
| `server.py` | Flask API that receives sound/vibration readings, scales the feature vector, evaluates a saved Isolation Forest model, and returns a normal/fault result. |
| `dashboard.py` | Streamlit dashboard for manual test inputs, live status, anomaly score, fault label, appliance category, and score trend. |
| `iso.pkl` | Saved Isolation Forest model. |
| `scaler.pkl` | Saved feature scaler expected by the model pipeline. |

The backend uses sound and vibration values to form a feature vector, applies the saved scaler and Isolation Forest model, and combines the model score with configured threshold rules to produce a fault status. The dashboard polls the Flask API and visualises the latest result.

**Python dependencies:** Flask, NumPy, joblib, Streamlit, requests, pandas, and (on Windows, optionally) winsound from the standard library.

## Running the Projects

### Arduino sketches

1. Install the Arduino IDE and the relevant board package.
2. Open the relevant `.ino` file.
3. Install any external libraries listed for that project.
4. Check the pin definitions and wiring against your actual board.
5. Select the correct board and serial port, then upload.

### Appliance monitoring backend and dashboard

Open a terminal in `ML_Project/` and install the Python dependencies:

```bash
python -m pip install flask numpy joblib streamlit requests pandas
```

Start the Flask API:

```bash
python server.py
```

In a second terminal, start the dashboard:

```bash
streamlit run dashboard.py
```

The dashboard expects the Flask service at `http://localhost:5000`. The API provides:
- `POST /data` — submit JSON containing `sound` and `vibration` values.
- `GET /get_result` — retrieve the latest analysis result.

For a quick API test, send a JSON body such as:

```json
{"sound": 120, "vibration": 180}
```

The saved `iso.pkl` and `scaler.pkl` files must remain in the same working directory as `server.py`, unless the file paths in the code are changed.

## Configuration and Safety

- **Credentials:** The repository's firmware and backend have contained Wi-Fi, Blynk, and email credentials. Treat any credentials committed to a public repository as compromised: revoke/rotate them, remove them from source control, and load replacements from a local, untracked configuration file or environment variables. Do not copy credentials into this README.
- The motor protection sketch currently receives measurements from Serial. It does not itself demonstrate calibrated physical sensor acquisition.
- Relay polarity and the connected load's electrical ratings must be verified before testing. Use appropriate isolation and protection; do not connect mains voltage directly to a development board.
- The appliance model's feature shape and scaler must match the saved training pipeline. The current backend pads two incoming measurements to the model's expected feature length; this should be documented and validated against the original training code.
- The appliance labels and threshold rules are heuristic prototype logic, not a validated diagnosis of a specific appliance failure.

## Repository Structure

```text
Arduino_Projects/
├── IOT_Project_2_Final/
│   └── IOT_Project_2_Final.ino
├── MC_Project/
│   └── MC_Project.ino
└── ML_Project/
    ├── ML_Project.ino
    ├── dashboard.py
    ├── server.py
    ├── iso.pkl
    └── scaler.pkl
```

## License

No license is currently specified.
