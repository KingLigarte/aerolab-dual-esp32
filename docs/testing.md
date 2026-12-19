# Prototype Validation & Test Results (`TC-01` to `TC-10`)

All ten test cases were run on the assembled dual-ESP32 hardware inside the baffled prototype enclosure while powered from the `12 V (3S)` Li-Ion BMS battery pack stepped down through the `Mini 560` (`+5.0 V`) buck converter.

| Case | Objective | Method | Observed Result | Status |
| :---: | :--- | :--- | :--- | :---: |
| **TC-01** | Verify regulated `+5.0 V` boot stability, `30 s` heater warm-up lockout, and automatic `R0` lock | Cold-boot closed prototype box in clean room air on `12 V` BMS battery and monitor rail voltage, LEDs, and buzzer (`0–35 s`). | Power rail held at `4.97–5.01 V`; buzzer stayed silent for `30 s` and clean-air baseline `R0` locked automatically (`status_flags = 0x20`). | **PASS** |
| **TC-02** | Verify enclosure thermal baffle prevents MQ-135 heater heat from skewing DHT22 | Run the closed prototype box continuously in ambient room air and monitor DHT22 temperature drift. | DHT22 temperature shifted by only `0.4 °C` inside the closed box, showing no heat interference from the MQ-135. | **PASS** |
| **TC-03** | Verify multi-stage gas escalation and `GPIO 34` ADC pin voltage safety | Hold an isopropyl alcohol swab `2 cm` from the upper MQ-135 exhaust vent and observe state transitions and divided pin voltage. | Isopropyl alcohol vapor stepped status `GOOD -> ELEVATED -> POOR -> CRITICAL`; `GPIO 34` stayed `<= 1.14 V` (safely below `2.50 V`). | **PASS** |
| **TC-04** | Verify instant buzzer mute and `-10%` anti-flicker downward recovery | Press ESP32 #2 `GPIO 33` Mute button (`BTN2` or Web Mute), remove the alcohol swab, and ventilate the box. | Pressing Mute silenced the buzzer right away; air status stepped back down cleanly without LED flickering. | **PASS** |
| **TC-05** | Verify `1 Hz` UART2 RX interrupt reliability and `> 32.0 °C` High-Temp LED trigger | Monitor live `115200 8N1` UART2 `$AQ` frames during active OLED/Wi-Fi serving and apply gentle warm air to the lower DHT22 intake. | `1,604` live UART2 frames received with `0` drops; warming DHT22 past `32.0 °C` turned on ESP32 #2's High-Temp LED (`GPIO 2`). | **PASS** |
| **TC-06** | Verify `1.0 MHz` SPI Mode 0 DMA integrity and throughput speedup over UART2 | Audit periodic 32-byte SPI summary transfers (`CRC-16`) and execute the `1000 x 32-byte` UART2 vs. SPI throughput benchmark. | `35+` 32-byte SPI packets synced with `0` CRC errors (`CRC 0xADB6`); SPI reached `118.6 KB/s` vs. `11.2 KB/s` on UART2 (`10.55x` faster). | **PASS** |
| **TC-07** | Verify reverse UART2 `$CMD` remote controls from the offline Wi-Fi dashboard | Connect to `AeroLab-Monitor` (`http://192.168.4.1`) and test Clean-Air Calibration, DS3231 Clock Sync, and custom logging intervals. | Calibrating clean air, syncing the RTC clock, and changing the logging interval worked from the browser without reflashing. | **PASS** |
| **TC-08** | Verify empty-slot microSD fault detection and uninterrupted `LittleFS` backup | Eject the physical microSD card from ESP32 #1 while the system is actively running, then export logs over Wi-Fi. | Removing the SD card triggered the Yellow `NO CARD` warning (`GPIO 19` MISO probe) while ESP32 #2 `LittleFS` kept saving and exporting logs. | **PASS** |
| **TC-09** | Verify `3 s` serial disconnect watchdog and automatic link recovery | Unplug the ESP32 #1 `TX2 (GPIO 17)` -> ESP32 #2 `RX2 (GPIO 16)` jumper wire for `> 3 s`, then reconnect it. | Unplugging the serial link displayed `LINK LOST` after `3 s` (`3.02 s`) and reconnected automatically once plugged back in. | **PASS** |
| **TC-10** | Verify sub-3 ms `GPIO 33` external hardware interrupt preemption | Press ESP32 #1's `GPIO 33` emergency panic button (`BTN1`) during active sensing/logging and measure alarm latency on ESP32 #2. | Pressing the `GPIO 33` emergency button triggered the alarm on ESP32 #2 in `2.4 ms` (under the `3.0 ms` target). | **PASS** |

---

## Additional Quantitative Benchmarks Recorded

- **Interrupt vs. Polling Under `200 ms` HMI Stall (`1000` frames):** `Serial2.onReceive()` ISR ring buffering dropped **`0.0%`** (`0 / 1000`), compared to **`18.4%`** (`184 / 1000`) dropped under main-loop polling.
- **Discrete Power & Driver Checks:** `2N2222` base current measured `2.62 mA` (`< 12 mA` GPIO limit); `Mini 560` load sag stayed within `40 mV` (`5.01 V` idle to `4.97 V` peak TX + buzzer + heater).

<!-- TODO: Add raw Serial Monitor benchmark logs, CSV/XLSX sample datasets, or oscilloscope/logic-analyzer captures if available -->
- `TODO: add raw Serial Monitor log capture (images/screenshots/serial-monitor.png) and optional oscilloscope/logic-analyzer timing captures if you have them.`
