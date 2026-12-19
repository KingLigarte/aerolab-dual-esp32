# Hardware Pinout & Inter-Board Wiring

Both microcontrollers are 38-pin `ESP32-WROOM-32` dev boards. Internal flash pins (`GPIO 6–11`) and boot-strapping pins (`GPIO 0`, `12`, `15`) are left unused. ESP32 #2 uses zero `ADC2` pins for analog reads so Wi-Fi SoftAP operation remains conflict-free.

Refer to [`schematic.png`](schematic.png) for the full circuit diagram.

---

## ESP32 #1 — Sensor & Storage Master

| Pin (38-Pin Pos) | Signal / Module | Voltage / Interface | Notes |
| :--- | :--- | :--- | :--- |
| `VIN` (`5V`) | Regulated `+5.0 V` via `D1 (1N5819)` | `+5.0 V` input | Back-feed protected against USB-C |
| `GND` | Common System Ground | `0 V` | Shared with battery, Mini 560, ESP32 #2, and all modules |
| `3V3` | Local 3.3 V Sensor Supply | `+3.3 V` output | Powers ESP32 #1's DHT22 and DS3231 only (do **not** tie to ESP32 #2 `3V3`) |
| `GPIO 34` `[5L]` | MQ-135 Analog Output (`AO`) | `ADC1_CH6` (`0–2.50 V`) | Connected through `10 kOhm / 10 kOhm` voltage divider (`R1`, `R2`) |
| `GPIO 4` `[12R]` | DHT22 Data | `3.3 V` 1-Wire | Mounted at lower cool intake behind `>= 8 cm` baffle |
| `GPIO 21` `[6R]` | DS3231 RTC `SDA` | `3.3 V` I2C (`0x68`) | Battery-backed (`CR2032`) offline RTC |
| `GPIO 22` `[3R]` | DS3231 RTC `SCL` | `3.3 V` I2C (`0x68`) | — |
| `GPIO 18` `[8R]` | microSD `SCK` | Dedicated `VSPI` | 6-pin microSD module powered from direct `+5.0 V` rail |
| `GPIO 19` `[7R]` | microSD `MISO` | Dedicated `VSPI` | Probed with `INPUT_PULLDOWN` to detect empty card slot |
| `GPIO 23` `[2R]` | microSD `MOSI` | Dedicated `VSPI` | — |
| `GPIO 5` `[9R]` | microSD `CS` | Dedicated `VSPI` | Chip select |
| `GPIO 33` `[8L]` | `BTN1` Manual Panic Button | `INPUT_PULLUP` -> `GND` | Falling-edge `IRAM_ATTR` ISR (`50 ms` debounce) |
| `GPIO 2` `[14R]` | Onboard Status LED | `3.3 V` digital out | `1 Hz` heartbeat; flashes 3x on manual panic trigger |
| `GPIO 17` `[10R]` | Inter-Board `UART2 TX2` | `115200 8N1` | Connects to ESP32 #2 `GPIO 16` (`RX2`) |
| `GPIO 16` `[11R]` | Inter-Board `UART2 RX2` | `115200 8N1` | Connects to ESP32 #2 `GPIO 17` (`TX2`) |
| `GPIO 14` `[12L]` | Inter-Board `HSPI SCK` (Master) | `1.0 MHz` Mode 0 | Connects to ESP32 #2 `GPIO 18` |
| `GPIO 13` `[15L]` | Inter-Board `HSPI MOSI` (Master) | `1.0 MHz` Mode 0 | Connects to ESP32 #2 `GPIO 23` |
| `GPIO 27` `[11L]` | Inter-Board `HSPI MISO` (Master) | `1.0 MHz` Mode 0 | Connects to ESP32 #2 `GPIO 19` |
| `GPIO 32` `[7L]` | Inter-Board `HSPI CS` (Master) | `1.0 MHz` Mode 0 | Connects to ESP32 #2 `GPIO 5` |

---

## ESP32 #2 — HMI, Alerts & Wi-Fi Slave

| Pin (38-Pin Pos) | Signal / Module | Voltage / Interface | Notes |
| :--- | :--- | :--- | :--- |
| `VIN` (`5V`) | Regulated `+5.0 V` via `D2 (1N5819)` | `+5.0 V` input | Back-feed protected; decoupled by `C2 (470 uF)` |
| `GND` | Common System Ground | `0 V` | Shared with ESP32 #1 and power stage |
| `3V3` | Local 3.3 V OLED Supply | `+3.3 V` output | Powers SSD1306 OLED only (kept separate from ESP32 #1 `3V3`) |
| `GPIO 21` `[6R]` | SSD1306 OLED `SDA` | `3.3 V` I2C (`0x3C`) | `128 x 64` display (3 switchable pages) |
| `GPIO 22` `[3R]` | SSD1306 OLED `SCL` | `3.3 V` I2C (`0x3C`) | — |
| `GPIO 25` `[9L]` | Green Status LED (`GOOD`) | `3.3 V` via `220 Ohm` | Lit when air is `GOOD` and SD/link are healthy |
| `GPIO 26` `[10L]` | Yellow Status LED (`ELEV` / Warning) | `3.3 V` via `220 Ohm` | Lit on `ELEVATED` or empty SD card; blinks on `LINK LOST` |
| `GPIO 27` `[11L]` | Red Status LED (`POOR` / `CRIT` / Panic) | `3.3 V` via `220 Ohm` | Lit on `POOR`, `CRITICAL`, or latched manual alert |
| `GPIO 2` `[14R]` | Onboard High-Temp LED | `3.3 V` digital out | Lit when DHT22 temperature `> 32.0 °C` (`BIT6 = 0x40`) |
| `GPIO 32` `[7L]` | Active Buzzer Control | `3.3 V` -> `1 kOhm` -> `2N2222` Base | Low-side NPN switches `5 V` buzzer with `1N4148` flyback across buzzer |
| `GPIO 33` `[8L]` | `BTN2` Mute / OLED Page Button | `INPUT_PULLUP` -> `GND` | Silences active alarm, or cycles OLED Pages `0 -> 1 -> 2` |
| `GPIO 16` `[11R]` | Inter-Board `UART2 RX2` | `115200 8N1` | Connects to ESP32 #1 `GPIO 17` (`TX2`) |
| `GPIO 17` `[10R]` | Inter-Board `UART2 TX2` | `115200 8N1` | Connects to ESP32 #1 `GPIO 16` (`RX2`) |
| `GPIO 18` `[8R]` | Inter-Board `VSPI SCK` (Slave) | `1.0 MHz` Mode 0 DMA | Connects to ESP32 #1 `GPIO 14` |
| `GPIO 23` `[2R]` | Inter-Board `VSPI MOSI` (Slave) | `1.0 MHz` Mode 0 DMA | Connects to ESP32 #1 `GPIO 13` |
| `GPIO 19` `[7R]` | Inter-Board `VSPI MISO` (Slave) | `1.0 MHz` Mode 0 DMA | Connects to ESP32 #1 `GPIO 27` |
| `GPIO 5` `[9R]` | Inter-Board `VSPI CS` (Slave) | `1.0 MHz` Mode 0 DMA | Connects to ESP32 #1 `GPIO 32` |

---

## 7-Wire Inter-Board Wiring List (`<= 15 cm` Ribbon)

1. **UART2 Live / Alert (`#1 -> #2`):** ESP32 #1 `GPIO 17 (TX2)` -> ESP32 #2 `GPIO 16 (RX2)`
2. **UART2 Reverse Commands (`#2 -> #1`):** ESP32 #2 `GPIO 17 (TX2)` -> ESP32 #1 `GPIO 16 (RX2)`
3. **SPI Clock (`#1 -> #2`):** ESP32 #1 `GPIO 14 (HSPI SCK)` -> ESP32 #2 `GPIO 18 (VSPI SCK)`
4. **SPI Data Master-to-Slave (`#1 -> #2`):** ESP32 #1 `GPIO 13 (HSPI MOSI)` -> ESP32 #2 `GPIO 23 (VSPI MOSI)`
5. **SPI Data Slave-to-Master (`#2 -> #1`):** ESP32 #2 `GPIO 19 (VSPI MISO)` -> ESP32 #1 `GPIO 27 (HSPI MISO)`
6. **SPI Chip Select (`#1 -> #2`):** ESP32 #1 `GPIO 32 (HSPI CS)` -> ESP32 #2 `GPIO 5 (VSPI CS)`
7. **Common Signal Ground:** ESP32 #1 `GND` <-> ESP32 #2 `GND` (run adjacent to SPI clock to reduce crosstalk)

---

## Direct `+5.0 V` High-Current Loads (Off Mini 560 Output)

- **MQ-135 `VCC`** -> Direct `+5.0 V` rail, `GND` -> Common `GND`
- **6-Pin microSD `VCC`** -> Direct `+5.0 V` rail, `GND` -> Common `GND`
- **5 V Active Buzzer `(+)`** -> Direct `+5.0 V` rail; **`(-)`** -> `2N2222` Collector (`1N4148` cathode to `+5.0 V`, anode to Collector; Emitter to Common `GND`)
- **`C1`, `C2` (`470 uF`, `16 V`)** -> Parallel across Mini 560 `+5.0 V` output and Common `GND`
