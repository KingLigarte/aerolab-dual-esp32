# AeroLab

[![MCU](https://img.shields.io/badge/MCU-Dual%20ESP32--WROOM--32-00979D.svg)](firmware/README.md)
[![Framework](https://img.shields.io/badge/Framework-Arduino--ESP32%20v2.x%20%7C%20v3.x-00878F.svg)](firmware/README.md)
[![Buses](https://img.shields.io/badge/Inter--MCU-UART2%20%2B%201%20MHz%20SPI%20DMA-4F46E5.svg)](docs/communication-protocol.md)
[![Web%20HMI](https://img.shields.io/badge/Dashboard-Offline%20Wi--Fi%20SoftAP%20%2B%20.XLSX-059669.svg)](#screenshots)
[![License: MIT](https://img.shields.io/badge/License-MIT-blue.svg)](LICENSE)

**AeroLab** is a battery-powered, dual-ESP32 environmental monitoring and data-logging system designed for enclosed rooms and laboratories. It monitors relative air quality (`MQ-135`), temperature, and humidity (`DHT22`), drives local LED/OLED/buzzer alerts, logs timestamped records to both `microSD` and internal `LittleFS`, and serves an offline Wi-Fi web dashboard (`http://192.168.4.1`) with native multi-chart `.xlsx` export.

<p align="center">
  <img src="images/demo.gif" alt="AeroLab Hardware Prototype Demo" width="300" />
</p>

---

## Features

- **Fault-Isolated Dual-ESP32 Partitioning:** ESP32 #1 handles sensors, `DS3231` timekeeping, and `FAT32` microSD archival; ESP32 #2 handles the `SSD1306` OLED (3 switchable pages), status LEDs, active buzzer, `LittleFS` backup mirror, and Wi-Fi SoftAP web server (eliminating `ADC2`/Wi-Fi conflicts and rail-noise resets).
- **Interrupt-Driven Dual-Bus Serial Link:**
  - **UART2 (`115200 8N1`):** `1 s` timer-triggered XOR-8 checksummed `$AQ` live telemetry, reverse `$CMD` remote control, and interrupt-fed ring buffering (`Serial2.onReceive()`).
  - **SPI Mode 0 (`1.0 MHz` + DMA):** Word-aligned 32-byte binary summary packets protected by `0xA5` sync header and `CRC-16-CCITT`.
  - **External Interrupt (`GPIO 33`):** Falling-edge `IRAM_ATTR` ISR wakes Priority-5 `AlertTask` via `vTaskNotifyGiveFromISR()` to transmit `$ALERT,MANUAL` in `< 3 ms`.
- **Hardware Pin & Power Safety:** Off-board `12 V (3S)` Li-Ion BMS -> `Mini 560` (`+5.0 V`) buck converter with `2x 470 uF` decoupling capacitors, `1N5819` USB back-feed diodes, `10 kOhm / 10 kOhm` MQ-135 voltage divider (`<= 2.50 V` at `GPIO 34`), and a `2N2222` + `1 kOhm` + `1N4148` low-side buzzer driver.
- **Anti-Flicker Alarm State Machine:** `30 s` cold-boot heater lockout, NVS-saved clean-air baseline `R0`, 5-sample upward confirmation (`GOOD` -> `ELEVATED` -> `POOR` -> `CRITICAL`), and `-10%` downward hysteresis.
- **Hybrid Storage & Offline Web HMI:** Synchronized `/logs.csv` across microSD (`FAT32`) and ESP32 #2 `LittleFS`, MISO pull-down empty-slot SD detection, 5-tab browser UI (`192.168.4.1`) with custom Seconds/Minutes/Hours logging intervals, and client-side OpenXML `.xlsx` export with 3 native charts.

---

## System Architecture

```mermaid
flowchart LR
    BAT["12 V (3S) Li-Ion BMS + SW1"] --> BUCK["Mini 560 Buck (+5.0 V) + 2x 470 uF"]
    BUCK -->|"Direct +5.0 V"| PERIPH["MQ-135, microSD, 5V Buzzer"]
    BUCK -->|"D1, D2 (1N5819)"| ESP1["ESP32 #1 (Sensor & Storage Master)"]
    BUCK -->|"D1, D2 (1N5819)"| ESP2["ESP32 #2 (HMI, Alerts & Wi-Fi Slave)"]

    SENS["MQ-135 (10k/10k Divider), DHT22, DS3231 RTC, BTN1"] --> ESP1
    ESP1 <-->|"VSPI"| SD["6-Pin microSD (FAT32 /logs.csv)"]

    ESP1 -->|"UART2 115200: $AQ (1s) + $ALERT (<3 ms)"| ESP2
    ESP2 -->|"UART2 115200: $CMD (Cal, Clock, Interval)"| ESP1
    ESP1 -->|"SPI Mode 0 1.0 MHz DMA: 32B Summary + CRC-16"| ESP2

    ESP2 --> HMI["SSD1306 OLED, G/Y/R & Temp LEDs, 2N2222 Buzzer, BTN2"]
    ESP2 <--> LFS["Internal LittleFS Mirror"]
    ESP2 <-->|"Wi-Fi SoftAP (192.168.4.1)"| WEB["Browser Dashboard & .XLSX Export"]
```

---

## Quick Start

1. **Assemble hardware** following [`hardware/BOM.md`](hardware/BOM.md), [`hardware/pinout.md`](hardware/pinout.md), and the circuit schematic in [`hardware/schematic.png`](hardware/schematic.png). Verify `+5.0 V` (`4.90–5.10 V`) on the Mini 560 output with a multimeter before powering either ESP32.
2. **Configure & flash firmware** following [`firmware/README.md`](firmware/README.md) (see [`firmware/config.example.h`](firmware/config.example.h) for customizable defaults; upload `esp32_1_sensor_master.ino` to ESP32 #1 and `esp32_2_hmi_slave.ino` to ESP32 #2).
3. **Power on & wait 30 seconds** in clean air for MQ-135 heater warm-up and automatic `R0` baseline lock (Green LED turns ON).
4. **Connect to the offline dashboard:** Join Wi-Fi SSID **`AeroLab-Monitor`** (default local hotspot password: **`aerolab123`**) and open **`http://192.168.4.1`**.
5. **Sync clock & export logs:** Open **`[05 CONTROLS]`** -> click **`[SYNC DATE & TIME NOW]`** to set the `DS3231` RTC to your local time, and use **`[04 LOGS]`** to export `.xlsx` reports with embedded charts.

---

## Validation Results Summary

All 10 prototype enclosure test cases (`TC-01` to `TC-10`) passed under standalone `12 V (3S)` Li-Ion battery operation. Full test details are in [`docs/testing.md`](docs/testing.md).

| Metric / Verification | Target | Measured Result | Status |
| :--- | :--- | :--- | :---: |
| Regulated `+5.0 V` Rail (`Mini 560` + `2x 470 uF`) | `4.90–5.10 V` DC | `5.01 V` idle / `4.97 V` under load | **PASS** |
| Divided MQ-135 Input (`GPIO 34`) & Thermal Baffle | `<= 2.50 V`; `< 1.0 °C` drift | `<= 1.14 V` vapor peak; `0.4 °C` box drift | **PASS** |
| UART2 Live RX (`115200 8N1`, `Serial2.onReceive`) | `0%` drops; valid XOR-8 | `1,604 / 1,604` frames (`0` errors); `0.0%` vs `18.4%` poll loss | **PASS** |
| SPI Mode 0 DMA (`1.0 MHz`, 32-byte struct) | `> 10x` UART2; `0` CRC errors | `118.60 KB/s` vs `11.24 KB/s` (`10.55x`); `35+` syncs (`CRC 0xADB6`) | **PASS** |
| External Panic Preemption (`GPIO 33` `IRAM_ATTR`) | `< 3.0 ms` alarm latency | `2.4 ms` end-to-end alert on ESP32 #2 | **PASS** |
| Fault Tolerance (Live SD Eject & UART2 Unplug) | Graceful warning & recovery | Yellow `NO CARD` (LittleFS intact); `LINK LOST` @ `3.02 s` + auto-recovery | **PASS** |

---

## Hardware Build (`images/build/`)

| Completed Prototype Enclosure | Internal Dual-ESP32 Electronics Bench |
| :---: | :---: |
| ![Prototype Enclosure](images/build/enclosure-front.jpg) | ![Internal Wiring](images/build/bench-wiring.jpg) |
| Model-house prototype enclosure with flush-mounted G/Y/R status LEDs, live `0.96"` OLED display, and front-panel panic/mute buttons (`BTN1`, `BTN2`). | Full dual-ESP32 bench assembly showing `12 V (3S)` BMS battery, ESP32 #1 on expansion baseboard, ESP32 #2 on breadboard, microSD, `DS3231` RTC, `MQ-135`, and `DHT22`. |

---

## Screenshots (`images/screenshots/`)

| Preview | View & Caption |
| :--- | :--- |
| ![Live Readings](images/screenshots/01-live-readings.png) | **Live Readings (`[01 LIVE READINGS]`):** Real-time MQ-135 relative AQI gauge, DHT22 temperature/humidity, air status ladder, and Serial/SPI/SD health checks. |
| ![Graphs](images/screenshots/02-graphs.png) | **Graphs (`[02 GRAPHS]`):** 60-second rolling MQ-135 voltage trend (baseline, warning, and alarm thresholds), DHT22 climate curve, and latest saved SPI summary. |
| ![Alarms](images/screenshots/03-alarms.png) | **Alarms (`[03 ALARMS]`):** 8-point hardware self-check list, live breadboard LED/buzzer mirrors, and timestamped interrupt/alarm event log. |
| ![Logs](images/screenshots/04-logs.png) | **Logs (`[04 LOGS]`):** Time-compacted reading history with plain-English hover `[?]` tooltips, spot logging (`Record Reading Now`), and `.xlsx` export. |
| ![Controls](images/screenshots/05-controls.png) | **Controls (`[05 CONTROLS]`):** Remote UART2 `$CMD` controls for clean-air calibration, DS3231 clock sync, custom Sec/Min/Hr logging interval, and buzzer mute. |
| ![Excel Export](images/screenshots/xlsx-export.png) | **Exported `.XLSX` Report:** Offline-generated OpenXML workbook featuring color-coded KPI cards, `AVERAGE()` formulas, highlighted warnings, and 3 native Excel charts. |

---

## Documentation

- [`firmware/README.md`](firmware/README.md) — Board package, libraries, flashing instructions, and configurable parameters
- [`firmware/config.example.h`](firmware/config.example.h) — Template configuration header for Wi-Fi and threshold settings
- [`hardware/BOM.md`](hardware/BOM.md) — Complete Bill of Materials with quantities, specifications, and roles
- [`hardware/pinout.md`](hardware/pinout.md) — Per-board GPIO tables and 7-wire inter-board wiring list
- [`hardware/schematic.png`](hardware/schematic.png) — Black-and-white dual-ESP32 circuit schematic
- [`docs/communication-protocol.md`](docs/communication-protocol.md) — UART2 `$AQ`/`$ALERT`/`$CMD`/`$BENCH` formats, 32-byte SPI struct, and checksums
- [`docs/testing.md`](docs/testing.md) — Full `TC-01` to `TC-10` validation suite and measured outcomes
- [`docs/limitations-and-future-work.md`](docs/limitations-and-future-work.md) — Sensor limitations (relative AQI vs. calibrated ppm) and roadmap

---

## My Contributions

Developed as a team project (`CpE 428: Embedded Systems`, Section `CpE-4102`, Batangas State University).

- **My role:** I handled the complete electronics, dual-ESP32 firmware (`UART2` / `SPI DMA` interrupts and dual storage), offline web dashboard with native Excel export, and full system testing (`TC-01`–`TC-10`), while my teammates designed and built the physical enclosure.
- **AI tools:** AI assistants (Antigravity) were used for code review, debugging, and documentation drafting. All design decisions, hardware assembly, and testing were done by the team.

---

## License

This project is released under the [MIT License](LICENSE).
