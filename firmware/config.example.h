/*
 * AeroLab Configuration Template
 *
 * Copy this file to "config.h" (ignored by git) and customize your settings,
 * or update the corresponding constants directly in:
 *   - firmware/esp32_1_sensor_master/esp32_1_sensor_master.ino
 *   - firmware/esp32_2_hmi_slave/esp32_2_hmi_slave.ino
 */

#pragma once

// ---------------- Wi-Fi SoftAP Settings (ESP32 #2) ----------------
// Password must be at least 8 characters for WPA2 SoftAP.
#define AEROLAB_AP_SSID         "YOUR_WIFI_SSID"      // Firmware default: "AeroLab-Monitor"
#define AEROLAB_AP_PASS         "YOUR_WIFI_PASSWORD"  // Firmware default: "aerolab123"

// ---------------- Sensor & Alarm Defaults (ESP32 #1) --------------
#define AEROLAB_WARMUP_SEC      30      // Cold-boot MQ-135 alarm lockout (5..300 s)
#define AEROLAB_ELEV_RATIO      1.20f   // Yellow LED threshold (relative to R0)
#define AEROLAB_POOR_RATIO      1.50f   // Red LED + 5 s buzzer beep (relative to R0)
#define AEROLAB_CRIT_RATIO      2.00f   // Continuous buzzer + red banner (relative to R0)
#define AEROLAB_HYST_PCT        10.0f   // Downward anti-flicker hysteresis (%)
#define AEROLAB_TEMP_LIMIT_C    32.0f   // High-Temp LED trigger on ESP32 #2 GPIO 2 (C)
#define AEROLAB_DEFAULT_R0_MV   740     // Fallback clean-air baseline before calibration (mV)

// ---------------- Logging & Inter-Board Link ----------------------
#define AEROLAB_LOG_INT_SEC     60UL    // Default SPI summary & SD log interval (2..604800 s)
#define AEROLAB_UART_BAUD       115200  // Inter-board UART2 baud rate (8N1)
#define AEROLAB_SPI_HZ          1000000 // Inter-board SPI Mode 0 clock (1.0 MHz)
