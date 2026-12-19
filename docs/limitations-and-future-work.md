# Limitations & Future Work

## Current Limitations

1. **MQ-135 Output Is a Relative Index, Not Calibrated `ppm`:**
   - The `0–500` AQI score computed in `esp32_1_sensor_master.ino` (`computeMappedAqi()`) is a **relative air-quality index** derived from the ratio of live MQ-135 voltage to the locally saved clean-air baseline `R0`.
   - It is **not** factory-calibrated gas concentration in parts per million (`ppm`) and should not be used as a certified life-safety instrument.
   - Because tin-dioxide (`SnO2`) sensors respond broadly to multiple reducing gases and VOCs (alcohol vapor, smoke, ammonia, benzene, carbon monoxide), the MQ-135 cannot distinguish which specific gas caused a spike.
2. **No Temperature/Humidity Cross-Sensitivity Compensation:**
   - `SnO2` gas sensor conductivity drifts slightly with ambient temperature and relative humidity. While the DHT22 measures both parameters, the firmware does not yet apply a compensation curve to the MQ-135 `R0` ratio.
3. **Short Startup Lockout vs. Full `SnO2` Burn-In:**
   - Firmware applies a `30 s` cold-boot alarm lockout for practical lab operation; new MQ-135 elements typically experience baseline settling over longer continuous preheat periods (`TODO: record actual preheat/burn-in time used before your tests if applicable`).
4. **Monitoring & Alerting Only (No Active Mitigation):**
   - The prototype raises local visual/audible alerts and logs data, but does not yet control an exhaust fan or relay to actively clear contaminated air.
5. **Local Offline Access Only:**
   - ESP32 #2 operates exclusively as a standalone Wi-Fi SoftAP (`192.168.4.1`). Remote monitoring outside Wi-Fi range or multi-room aggregation is not currently implemented.
6. **Local-Shifted RTC Epoch Convention:**
   - Clicking **`[SYNC DATE & TIME NOW]`** shifts the browser timestamp by the client's local timezone offset so the `DS3231`, OLED, `/logs.csv`, web UI, and `.xlsx` export display local clock time directly without firmware timezone tables. As a result, stored `unix_ts` values represent local-shifted epoch seconds rather than strict UTC.

---

## Future Work

- **Automatic Exhaust Fan Relay:** Add a `5 V` relay module on ESP32 #2 to energize a ventilation fan automatically whenever gas status reaches `CRITICAL` (`>= 2.00x R0`) or temperature exceeds `32.0 °C`.
- **Humidity Compensation & Selective Sensors:** Use co-located DHT22 temperature and humidity data to compensate MQ-135 baseline drift, and pair the MQ-135 with a dedicated `CO2` (e.g., NDIR) or `PM2.5` particulate sensor on ESP32 #1's spare pins.
- **Multi-Room Wireless Forwarding:** Keep the zero-internet `192.168.4.1` SoftAP for local access while adding optional `ESP-NOW` or `MQTT` forwarding to monitor multiple rooms from a central screen.
