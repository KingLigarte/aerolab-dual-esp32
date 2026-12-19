# Inter-Board Communication Protocol

AeroLab uses two complementary serial links between **ESP32 #1 (Master)** and **ESP32 #2 (Slave)**:

1. **Asynchronous UART2 (`115200 8N1`)** for human-readable `1 Hz` live readings, sub-3 ms manual alerts, benchmark reports, and reverse web commands.
2. **Synchronous SPI Mode 0 (`1.0 MHz` + DMA)** for fixed 32-byte binary summary records synced into ESP32 #2's `LittleFS` mirror.

---

## 1. Asynchronous UART2 Framing (`115200 8N1`)

All UART2 messages share a single ASCII line format:

```text
$<PAYLOAD>*<HH>\n
```

- `$` — Start-of-frame delimiter
- `<PAYLOAD>` — Comma-separated ASCII fields (everything between `$` and `*`)
- `*<HH>` — Two-character uppercase hexadecimal **XOR-8 checksum** over `<PAYLOAD>`
- `\n` — Line terminator

### Checksum Algorithm (`XOR-8`)
Implemented identically in `computeXorChecksum()` (ESP32 #1) and `computeXor()` (ESP32 #2):

```c
uint8_t cs = 0;
for (size_t i = 0; payload[i] != '\0'; i++) {
  cs ^= (uint8_t)payload[i];
}
```

Frames failing the checksum check are discarded and increment `uartXorErrors`. If no valid frame arrives for **`> 3000 ms`**, ESP32 #2 triggers `UART2 LINK LOST`.

### `$AQ` — Live 1 Hz Telemetry Frame (`ESP32 #1 -> ESP32 #2`)

```text
$AQ,<ts>,<aqi>,<mq_mv>,<adc_mv>,<r0_mv>,<temp_c>,<rh_pct>,<level>,<sd_state>,<flags_hex>,<interval_sec>*<HH>\n
```

| Field | Type / Format | Description |
| :--- | :--- | :--- |
| `<ts>` | `uint32_t` | Timestamp from `DS3231` (or fallback counter if RTC absent) |
| `<aqi>` | `int` (`0..500`) | Relative air-quality index derived from `MQ-135` voltage ratio vs. `R0` |
| `<mq_mv>` | `int` (`mV`) | Reconstructed `MQ-135` analog output voltage (`2 * adc_mv`) |
| `<adc_mv>` | `int` (`mV`) | 16x oversampled divided voltage measured at `GPIO 34` |
| `<r0_mv>` | `int` (`mV`) | Saved clean-air baseline `R0` (`mV`) |
| `<temp_c>` | `float` (`%.1f`) | `DHT22` temperature in `°C` (`-99.9` on read fault) |
| `<rh_pct>` | `float` (`%.1f`) | `DHT22` relative humidity in `%` (`-99.9` on read fault) |
| `<level>` | `uint8_t` (`0..3`) | `0=GOOD`, `1=ELEVATED`, `2=POOR`, `3=CRITICAL` |
| `<sd_state>` | `int` (`0..2`) | `2=Mounted`, `1=No Card (Module OK)`, `0=Module Missing` |
| `<flags_hex>` | `uint8_t` (`%02X`) | 8-bit hardware status bitmask (see Section 3) |
| `<interval_sec>` | `uint32_t` (`s`) | Active SPI summary & logging interval (`2..604800`) |

### `$ALERT` — Preemptive Manual Emergency Frame (`ESP32 #1 -> ESP32 #2`)

Triggered immediately by `BTN1` (`GPIO 33` falling-edge ISR -> Priority-5 `AlertTask`):

```text
$ALERT,MANUAL,<ts>,<manual_count>*<HH>\n
```

### `$BENCH` — Throughput Benchmark Result (`ESP32 #1 -> ESP32 #2`)

Sent after completing a `1000 x 32-byte` UART2 vs. SPI speed test:

```text
$BENCH,<uart_kbps>,<spi_kbps>,<packet_count>*<HH>\n
```

*(During the benchmark burst itself, ESP32 #1 transmits raw `$BM,...` test lines which ESP32 #2 ignores in normal frame parsing.)*

### `$CMD` — Reverse Web Control Frames (`ESP32 #2 -> ESP32 #1`)

Sent by ESP32 #2's `/api/cmd` HTTP endpoint and buffered by ESP32 #1's `Serial2.onReceive()` callback:

| Frame Payload (inside `$...*HH\n`) | Action on ESP32 #1 |
| :--- | :--- |
| `CMD,CAL` | Samples `20x` clean air, updates `r0BaselineMv` in NVS, resets alarm streak, sends `$AQ` immediately. |
| `CMD,DEMO,<0\|1>` | Sets SPI summary cadence to `5 s` (`1`) or `60 s` (`0`) and persists to NVS. |
| `CMD,INT,<sec>` | Sets custom 32-bit SPI/log interval (`2..604800` s), persists to NVS, and sends `$AQ`. |
| `CMD,SYNC` | Immediately sets `isrSpiSummary = true` to log and transfer a summary packet now. |
| `CMD,SDCHK` | Re-runs `probeMicroSD()` (`GPIO 19` MISO check + mount) and sends updated `$AQ`. |
| `CMD,BENCH` | Executes the `1000 x 32-byte` UART2 vs. 1.0 MHz SPI throughput benchmark. |
| `CMD,TIME,<epoch>` | Updates `DS3231` (`rtc.adjust(DateTime(ep))`) and `currentTs` if `epoch > 1700000000`. |
| `CMD,CFG,<wu>,<el>,<po>,<cr>,<hy>,<tl>` | Updates `warmup_s`, `elev_x100`, `poor_x100`, `crit_x100`, `hyst_pct`, `temp_x10` in NVS. |

---

## 2. Synchronous SPI Mode 0 + DMA (`1.0 MHz`, 32-Byte Binary Struct)

ESP32 #1 (`HSPI` Master, `SPI_MODE0`, `MSBFIRST`, `1,000,000 Hz`) clocks a packed 32-byte little-endian struct (`static_assert(sizeof(SpiSummaryPacket) == 32)`) into ESP32 #2's pre-queued `VSPI` (`SPI3_HOST`) DMA receive buffer (`WORD_ALIGNED_ATTR`).

| Offset | Size | Field | Type | Description |
| :---: | :---: | :--- | :--- | :--- |
| `0x00` | 1 B | `magic` | `uint8_t` | `0xA5` for summary log packet (`0xB6` for throughput benchmark packet) |
| `0x01` | 1 B | `version` | `uint8_t` | Protocol version (`0x02`) |
| `0x02` | 2 B | `seq` | `uint16_t` | Incrementing summary packet sequence number |
| `0x04` | 4 B | `unix_ts` | `uint32_t` | Timestamp from `DS3231` |
| `0x08` | 2 B | `sample_cnt` | `uint16_t` | Number of `1 s` samples accumulated in the logging window |
| `0x0A` | 2 B | `avg_aqi` | `uint16_t` | Window mean relative AQI (`0..500`) |
| `0x0C` | 2 B | `peak_aqi` | `uint16_t` | Window peak relative AQI (`0..500`) |
| `0x0E` | 2 B | `avg_mq_mv` | `uint16_t` | Window mean reconstructed `MQ-135` voltage (`mV`) |
| `0x10` | 2 B | `base_r0_mv` | `uint16_t` | Active clean-air baseline `R0` (`mV`) |
| `0x12` | 2 B | `avg_temp_x10` | `int16_t` | Window mean temperature scaled by 10 (`267` = `26.7 °C`) |
| `0x14` | 2 B | `avg_rh_x10` | `uint16_t` | Window mean relative humidity scaled by 10 (`578` = `57.8%`) |
| `0x16` | 1 B | `status_flags` | `uint8_t` | 8-bit hardware health bitmask |
| `0x17` | 1 B | `alert_level` | `uint8_t` | `0=GOOD`, `1=ELEVATED`, `2=POOR`, `3=CRITICAL` |
| `0x18` | 2 B | `uart_frames` | `uint16_t` | Wrapping 16-bit counter of UART2 frames sent by ESP32 #1 |
| `0x1A` | 2 B | `ext_alerts` | `uint16_t` | Total `GPIO 33` manual panic alerts triggered on ESP32 #1 |
| `0x1C` | 2 B | `reserved` | `uint16_t` | Reserved (`0x0000`) |
| `0x1E` | 2 B | `crc16` | `uint16_t` | `CRC-16-CCITT` over bytes `0x00..0x1D` (30 bytes) |

### Checksum Algorithm (`CRC-16-CCITT`)
Parameters: polynomial `0x1021`, initial value `0xFFFF`, no input/output reflection, final XOR `0x0000`, computed over the first 30 bytes:

```c
uint16_t computeCrc16(const uint8_t* data, size_t len) {
  uint16_t crc = 0xFFFF;
  for (size_t i = 0; i < len; i++) {
    crc ^= ((uint16_t)data[i] << 8);
    for (uint8_t b = 0; b < 8; b++) {
      if (crc & 0x8000) crc = (crc << 1) ^ 0x1021;
      else              crc <<= 1;
    }
  }
  return crc;
}
```

Packets with `magic == 0xA5` and a matching `crc16` are mirrored to ESP32 #2 `LittleFS` (`/logs.csv`); non-zero malformed packets increment `spiCrcErrors`.

---

## 3. 8-Bit Hardware Status Bitmask (`status_flags`)

| Bit | Mask | Constant (ESP32 #1) | Meaning |
| :---: | :---: | :--- | :--- |
| `0` | `0x01` | `FLAG_WARMUP_ACTIVE` | `30 s` cold-boot heater lockout is active (alarms suppressed) |
| `1` | `0x02` | `FLAG_MQ135_FAULT` | `MQ-135` voltage outside `120–4700 mV` valid range |
| `2` | `0x04` | `FLAG_MICROSD_FAULT` | microSD card not mounted (`sdState != 2`) |
| `3` | `0x08` | `FLAG_DS3231_FAULT` | `DS3231` RTC not responding on I2C (`0x68`) |
| `4` | `0x10` | `FLAG_DHT22_FAULT` | `DHT22` returned invalid/NaN temperature or humidity |
| `5` | `0x20` | `FLAG_R0_CALIBRATED` | Clean-air `R0` baseline is locked in NVS |
| `6` | `0x40` | `FLAG_TEMP_OVER_LIMIT` | Temperature exceeded `cfgTempLimit` (`32.0 °C` default) |
| `7` | `0x80` | `FLAG_SD_HW_MISSING` / *Link Lost* | Set by ESP32 #1 when `sdState == 0`; overridden locally on ESP32 #2 when UART2 times out (`> 3 s`) |
