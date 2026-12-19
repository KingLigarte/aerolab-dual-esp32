# Firmware Guide

AeroLab runs two separate Arduino sketches across two 38-pin `ESP32-WROOM-32` development boards:

- **ESP32 #1 (Sensor & Storage Master):** `esp32_1_sensor_master/esp32_1_sensor_master.ino`
- **ESP32 #2 (HMI, Alerts & Wi-Fi Slave):** `esp32_2_hmi_slave/esp32_2_hmi_slave.ino` (includes `esp32_2_hmi_slave/web_ui.h`)

---

## Board Package & Compatibility

| Requirement | Details |
| :--- | :--- |
| **Target Board** | 38-Pin `ESP32-WROOM-32` Type-C Dev Board (`ESP32 Dev Module` in Arduino IDE) |
| **Board Package** | `esp32` by Espressif Systems — firmware supports **both `v2.0.x` and `v3.x`** (`#if ESP_ARDUINO_VERSION_MAJOR >= 3` timer guard included). **Exact tested version:** `TODO: record the exact esp32 board package version installed in your Arduino IDE` |
| **Built-in Core Libraries** | `Arduino.h`, `Wire.h`, `SPI.h`, `SD.h`, `Preferences.h` (ESP32 #1); `WiFi.h`, `WebServer.h`, `LittleFS.h`, `driver/spi_slave.h` (ESP32 #2) |

---

## External Libraries

Install the following libraries via **Arduino IDE -> Library Manager**:

| Library | Used On | Tested Version |
| :--- | :--- | :--- |
| **DHT sensor library** (Adafruit) + *Adafruit Unified Sensor* | ESP32 #1 | `TODO: enter installed version from Library Manager` |
| **RTClib** (Adafruit) + *Adafruit BusIO* | ESP32 #1 | `TODO: enter installed version from Library Manager` |
| **Adafruit GFX Library** | ESP32 #2 | `TODO: enter installed version from Library Manager` |
| **Adafruit SSD1306** | ESP32 #2 | `TODO: enter installed version from Library Manager` |

---

## Configuration & Settings to Change

A template header is provided at [`config.example.h`](config.example.h).

> **Note:** In the current `.ino` files, Wi-Fi credentials and default thresholds are defined directly at the top of each sketch. To keep custom credentials out of Git, either edit those constants locally before flashing, or copy `config.example.h` to `config.h` (gitignored) and `#include "../config.h"` in both sketches.

### Key Configurable Settings

| File | Setting / Constant | Default Value | Description |
| :--- | :--- | :--- | :--- |
| `esp32_2_hmi_slave.ino` | `AP_SSID` / `AP_PASS` | `"AeroLab-Monitor"` / `"aerolab123"` | Offline Wi-Fi SoftAP SSID and password (`>= 8` characters). |
| `esp32_1_sensor_master.ino` | `cfgWarmupSec` | `30` s | Cold-boot MQ-135 heater lockout before alarms arm (persisted in NVS). |
| `esp32_1_sensor_master.ino` | `cfgElevRatio` / `cfgPoorRatio` / `cfgCritRatio` | `1.20f` / `1.50f` / `2.00f` | Relative MQ-135 voltage ratios vs. `R0` for `ELEVATED`, `POOR`, and `CRITICAL`. |
| `esp32_1_sensor_master.ino` | `cfgHystPct` | `10.0f` % | Downward anti-flicker hysteresis deadband (`-10%`). |
| `esp32_1_sensor_master.ino` | `cfgTempLimit` | `32.0f` °C | Threshold for ESP32 #2 High-Temp LED (`GPIO 2`). |
| `esp32_1_sensor_master.ino` | `isrTargetSec` | `60` s (`2–604800` s via Web UI) | Periodic 32-byte SPI summary & microSD log interval (persisted in NVS). |
| `esp32_1_sensor_master.ino` | `r0BaselineMv` | `740` mV | Initial fallback baseline before auto-lock or manual calibration in NVS. |

*(All `esp32_1_sensor_master.ino` thresholds and intervals can also be updated live from the browser dashboard on `[05 CONTROLS]` without reflashing.)*

---

## Flashing Steps

> **Safety Check:** Turn **OFF** the external `12 V` battery switch (`SW1`) before connecting USB-C to a laptop. (`1N5819` diodes `D1`/`D2` protect against back-feeding, but disconnecting battery power while flashing is good practice.)

### 1. Flash ESP32 #1 (Sensor & Storage Master)
1. Open `firmware/esp32_1_sensor_master/esp32_1_sensor_master.ino` in Arduino IDE.
2. Select **Tools -> Board -> ESP32 Dev Module** and choose ESP32 #1's COM port.
3. Click **Upload**.
4. Open Serial Monitor at **`115200` baud** and verify:
   - `[RTC] DS3231 Online`
   - `=== NODE #1 READY — 1s Timer ISR, HSPI Master & Ext INT Armed ===`

### 2. Flash ESP32 #2 (HMI, Alerts & Wi-Fi Slave)
1. Confirm `web_ui.h` is in the same folder as `firmware/esp32_2_hmi_slave/esp32_2_hmi_slave.ino`.
   - *(If you edit `web_dashboard/index.html`, regenerate `web_ui.h` so `INDEX_HTML[] PROGMEM` stays in sync.)*
2. Select **Tools -> Board -> ESP32 Dev Module** and choose ESP32 #2's COM port.
3. Ensure a partition scheme with flash filesystem space for `LittleFS` is selected (`TODO: confirm your exact Tools -> Partition Scheme and Upload Speed settings in Arduino IDE`).
4. Click **Upload**.
5. Open Serial Monitor at **`115200` baud** and verify the SoftAP starts (`SSID: AeroLab-Monitor`, IP `192.168.4.1`).

### 3. Power-Up & Initial Calibration
1. Disconnect USB cables, insert a `FAT32`-formatted microSD card into ESP32 #1, and verify the 7-wire UART2/SPI/GND interconnect.
2. Turn **ON** `SW1` (confirm `Mini 560` output is `4.90–5.10 V`).
3. Allow `30 s` in clean air for warm-up and automatic `R0` lock, then connect to `http://192.168.4.1` and click **`[SYNC DATE & TIME NOW]`** on `[05 CONTROLS]`.
