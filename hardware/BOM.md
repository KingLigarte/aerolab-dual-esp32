# Bill of Materials (BOM)

Every component listed below matches the assembled AeroLab dual-ESP32 prototype and final hardware schematic.

| Part | Qty | Key Specifications | Role in AeroLab |
| :--- | :---: | :--- | :--- |
| ESP32-WROOM-32 Dev Board (38-Pin, USB-C) | 2 | 3.3 V logic, Wi-Fi, UART2, HSPI/VSPI | ESP32 #1: sensors, RTC, microSD. ESP32 #2: OLED, LEDs, buzzer, LittleFS, Wi-Fi AP. |
| 12 V (3S) Li-Ion BMS Battery + Inline Switch (`SW1`) | 1 set | 9.0–12.6 V DC, inline SPST switch | Portable off-board battery supply with master power cutoff. |
| Mini 560 DC-DC Buck Converter | 1 | Fixed 5.0 V output, 3–5 A | Regulates 12 V battery down to a steady `+5.0 V` rail. |
| Electrolytic Capacitors (`C1`, `C2`) | 2 | `470 uF`, `16 V` | Smooths `+5.0 V` rail ripple and absorbs ESP32 #2 Wi-Fi TX current bursts. |
| Schottky Diodes (`D1`, `D2`) | 2 | `1N5819` (`40 V`, `1 A`) | Prevents external `+5.0 V` rail from back-feeding USB-C ports during flashing. |
| MQ-135 Gas Sensor + Voltage Divider (`R1`, `R2`) | 1 set | 5 V heater (`~0.85 W`), `0–5 V` AO halved via `2x 10 kOhm` to `<= 2.5 V` | Detects reducing gases/VOCs (alcohol vapor, smoke, NH3, CO) via `ADC1` (`GPIO 34`). |
| DHT22 (AM2302) Temp & Humidity Sensor | 1 | 3.3 V, 1-wire digital (onboard pull-up PCB) | Samples ambient temperature and `%RH`; triggers `> 32.0 °C` High-Temp LED. |
| DS3231 RTC Module + CR2032 Coin Cell | 1 | 3.3 V, I2C (`0x68`), coin-cell backup | Maintains offline timestamps across power cuts without internet NTP. |
| 6-Pin microSD Card Module + FAT32 Card | 1 | 5 V VCC (onboard 3.3 V LDO), SPI, onboard `10 kOhm` MISO pull-up | Stores permanent `/logs.csv` records on ESP32 #1 dedicated VSPI bus. |
| SSD1306 0.96" I2C OLED Display | 1 | `128 x 64` monochrome, 3.3 V, I2C (`0x3C`) | Displays live readings, latest SPI summary, and Wi-Fi AP/bus status (3 pages). |
| Status LEDs (Green, Yellow, Red) + Resistors | 3 + 3 | 5 mm LEDs + `220 Ohm` current-limiting resistors | Local air-status and fault indicators on ESP32 #2 (`GPIO 25/26/27`). |
| 5 V Active Buzzer + Low-Side Driver (`Q1`, `R6`, `D3`) | 1 set | 2-pin 5 V buzzer (`~30–35 mA`), `2N2222` NPN, `1 kOhm` resistor, `1N4148` flyback diode | Produces audible alerts safely switched by 3.3 V `GPIO 32`. |
| Tactile Push Buttons (`BTN1`, `BTN2`) | 2 | 4-pin momentary NO switches (`INPUT_PULLUP` to GND) | `BTN1` (#1 `GPIO 33`): emergency panic alert. `BTN2` (#2 `GPIO 33`): mute / OLED page. |
| 7-Wire Ribbon Cable, Breadboards & Jumpers | 1 set | `<= 15 cm` 7-conductor ribbon, 38-pin expansion baseboard, breadboards | Carries UART2, 1.0 MHz SPI, and common ground between ESP32 #1 and ESP32 #2. |
| Prototype Enclosure & Thermal Baffle | 1 | Vented model-house enclosure with `>= 8 cm` internal baffle wall | Houses prototype while venting MQ-135 heat upward away from the lower DHT22 intake. |

<!-- TODO: Add unit costs, vendor/supplier links, microSD card capacity, and exact outer enclosure dimensions (L x W x H) if needed -->
- `TODO: add unit prices, supplier links, microSD capacity (GB), and exact enclosure dimensions (L x W x H) if you want a costed BOM.`
