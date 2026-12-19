/*
 * ============================================================================
 *  AEROLAB // DUAL-ESP32 ENVIRONMENTAL & LABORATORY MONITORING SYSTEM
 *  NODE #2 FIRMWARE: HMI DISPLAY, ALARM ENGINE, SPI SLAVE & WIFI AP SERVER
 * ============================================================================
 *  Target MCU : 38-Pin ESP32-WROOM-32 Type-C (Straddling 2 Breadboards)
 *  Core Compat: Arduino-ESP32 v2.0.x AND v3.x (Zero ADC2 pins used -> Wi-Fi safe)
 *
 *  Verified Hardware Pinout (Matches Schematic & Working Diagnostic):
 *    - Inter-MCU UART2 (115200 8N1)   : RX2=16 [11R] <- #1 TX2(17), TX2=17 [10R] -> #1 RX2(16)
 *    - Inter-MCU SPI Slave (VSPI DMA) : MOSI=23 [2R], MISO=19 [7R], SCK=18 [8R], CS=5 [9R]
 *    - SSD1306 0.96" OLED (I2C 0x3C)  : SDA=21 [6R], SCL=22 [3R] (3.3 V)
 *    - Green / Yellow / Red LEDs      : GPIO 25 [9L], GPIO 26 [10L], GPIO 27 [11L] (220 ohm)
 *    - 2-Pin Active Buzzer + 2N2222   : GPIO 32 [7L] -> 1k ohm -> 2N2222 Base
 *    - Page / Mute Push Button        : GPIO 33 [8L] (INPUT_PULLUP, FALLING ISR)
 *    - High-Temp LED (> 32.0 C Lab A) : GPIO 2  [14R] (Onboard LED)
 *
 *  Wi-Fi Access Point:
 *    - SSID     : AeroLab-Monitor
 *    - Password : aerolab123
 *    - URL      : http://192.168.4.1
 * ============================================================================
 */

#include <Arduino.h>
#include <Wire.h>
#include <WiFi.h>
#include <WebServer.h>
#include <LittleFS.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <driver/spi_slave.h>
#include "web_ui.h"

#ifndef SPI3_HOST
  #define SPI3_HOST VSPI_HOST
#endif

// ---------------- Wi-Fi SoftAP Credentials ----------------
static const char* AP_SSID = "AeroLab-Monitor";
static const char* AP_PASS = "aerolab123";

// ---------------- Pin Definitions ----------------
static const int PIN_UART_RX   = 16;
static const int PIN_UART_TX   = 17;

static const int PIN_VSPI_MOSI = 23;
static const int PIN_VSPI_MISO = 19;
static const int PIN_VSPI_SCK  = 18;
static const int PIN_VSPI_CS   = 5;

static const int PIN_OLED_SDA  = 21;
static const int PIN_OLED_SCL  = 22;

static const int PIN_LED_G     = 25;
static const int PIN_LED_Y     = 26;
static const int PIN_LED_R     = 27;
static const int PIN_LED_TEMP  = 2;
static const int PIN_BUZZER    = 32;
static const int PIN_BTN_PAGE  = 33;

// ---------------- 32-Byte Binary SPI Summary Struct (Lab Part B) ----------------
struct __attribute__((packed)) SpiSummaryPacket {
  uint8_t  magic;
  uint8_t  version;
  uint16_t seq;
  uint32_t unix_ts;
  uint16_t sample_cnt;
  uint16_t avg_aqi;
  uint16_t peak_aqi;
  uint16_t avg_mq_mv;
  uint16_t base_r0_mv;
  int16_t  avg_temp_x10;
  uint16_t avg_rh_x10;
  uint8_t  status_flags;
  uint8_t  alert_level;
  uint16_t uart_frames;
  uint16_t ext_alerts;
  uint16_t reserved;
  uint16_t crc16;
};
static_assert(sizeof(SpiSummaryPacket) == 32, "SpiSummaryPacket must be 32 bytes");

// Word-aligned DMA buffers required by ESP-IDF spi_slave driver
WORD_ALIGNED_ATTR uint8_t spiDmaRxBuf[32];
WORD_ALIGNED_ATTR uint8_t spiDmaTxBuf[32];

// ---------------- Peripheral Objects ----------------
Adafruit_SSD1306 oled(128, 64, &Wire, -1);
WebServer        server(80);
hw_timer_t*      uiTimer100ms = nullptr;

// ---------------- Shared Telemetry & Diagnostics State ----------------
bool     oledReady         = false;
bool     lfsReady          = false;

uint32_t liveTs            = 1797138900UL;
int      liveAqi           = 0;
int      liveMqMv          = 0;
int      liveAdcMv         = 0;
int      liveR0Mv          = 740;
float    liveTempC         = 26.5f;
float    liveRhPct         = 58.0f;
uint8_t  liveLevel         = 0;     // 0=GOOD, 1=ELEVATED, 2=POOR, 3=CRITICAL
int      liveSdState       = 2;
uint8_t  liveFlags         = 0x01;
bool     demoFastMode      = false;
uint32_t liveIntervalSec   = 60UL;

bool     buzzerMuted       = false;
bool     manualAlertLatched= false;
uint8_t  oledPage          = 0;     // 0=Live, 1=1-Min SPI Summary, 2=Wi-Fi AP & Bus

uint32_t uartFramesOk      = 0;
uint32_t uartXorErrors     = 0;
uint32_t lastValidUartMs   = 0;
uint32_t manualTripCount   = 0;

float    benchUartKbps     = 11.24f;
float    benchSpiKbps      = 118.60f;

// Latest verified SPI summary packet & raw 32-byte copy
SpiSummaryPacket lastSpiPkt = {};
uint8_t          lastSpiRaw[32] = {0};
uint32_t         spiValidCount  = 0;
uint32_t         spiCrcErrors   = 0;
uint32_t         spiBenchPkts   = 0;

// ---------------- Interrupt Flags & UART Ring Buffer ----------------
volatile bool     isrUiTick100ms = false;
volatile bool     isrBtn2Pressed = false;
volatile uint64_t lastBtn2IsrUs  = 0;
volatile uint32_t spiIsrCallbacks= 0;

SemaphoreHandle_t spiLogMutex    = nullptr;

static const size_t UART_RING_SZ = 1024;
volatile char   uartRing[UART_RING_SZ];
volatile size_t uartHead = 0;
volatile size_t uartTail = 0;

// ---------------- Checksums ----------------
uint8_t computeXor(const char* s) {
  uint8_t cs = 0;
  for (size_t i = 0; s[i] != '\0'; i++) cs ^= (uint8_t)s[i];
  return cs;
}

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

void sendReverseCmd(const char* cmdPayload) {
  uint8_t cs = computeXor(cmdPayload);
  char frame[128];
  snprintf(frame, sizeof(frame), "$%s*%02X\n", cmdPayload, cs);
  Serial2.print(frame);
}

// ============================================================================
//  INTERRUPT SERVICE ROUTINES & CALLBACKS (IRAM_ATTR)
// ============================================================================

// 1. UART2 RX Interrupt Callback (Lab Part A)
void onUart2RxISR() {
  while (Serial2.available()) {
    char c = (char)Serial2.read();
    size_t next = (uartHead + 1) % UART_RING_SZ;
    if (next != uartTail) {
      uartRing[uartHead] = c;
      uartHead = next;
    }
  }
}

// 2. SPI Slave DMA Transfer-Complete Hardware Callback (Lab Part B)
void IRAM_ATTR onSpiSlavePostTransISR(spi_slave_transaction_t* trans) {
  spiIsrCallbacks++;
}

// 3. Page / Mute Button Falling-Edge External ISR on GPIO 33
void IRAM_ATTR onBtn2ISR() {
  uint64_t nowUs = esp_timer_get_time();
  if (nowUs - lastBtn2IsrUs >= 50000ULL) {
    lastBtn2IsrUs  = nowUs;
    isrBtn2Pressed = true;
  }
}

// 4. 100 ms Hardware Timer ISR (Watchdog, Buzzer Cadence & OLED Redraw)
void IRAM_ATTR onUiTimer100msISR() {
  isrUiTick100ms = true;
}

// ============================================================================
//  LITTLEFS MIRROR STORAGE & DEDICATED SPI SLAVE TASK (LAB PART B)
// ============================================================================
const char* levelStr(uint8_t lvl) {
  switch (lvl) {
    case 1:  return "ELEVATED";
    case 2:  return "POOR";
    case 3:  return "CRITICAL";
    default: return "GOOD";
  }
}

void formatUtc(uint32_t ts, char* buf, size_t len) {
  time_t raw = (time_t)ts;
  struct tm ti;
  gmtime_r(&raw, &ti);
  snprintf(buf, len, "%04d-%02d-%02d %02d:%02d:%02d",
           ti.tm_year + 1900, ti.tm_mon + 1, ti.tm_mday,
           ti.tm_hour, ti.tm_min, ti.tm_sec);
}

void ensureLittleFsHeader() {
  if (!lfsReady) return;
  if (!LittleFS.exists("/logs.csv")) {
    File f = LittleFS.open("/logs.csv", "w");
    if (f) {
      f.println("seq,unix_ts,datetime,avg_aqi,peak_aqi,mq_mv,r0_mv,temp_c,rh_pct,state,flags_hex");
      f.close();
    }
  }
}

void appendLittleFsMirror(const SpiSummaryPacket& p) {
  if (!lfsReady) return;
  if (xSemaphoreTake(spiLogMutex, pdMS_TO_TICKS(100)) == pdTRUE) {
    // Rotate mirror cleanly if approaching 900 KB so flash never fills up
    File chk = LittleFS.open("/logs.csv", "r");
    size_t fsz = chk ? chk.size() : 0;
    if (chk) chk.close();
    if (fsz > 900000) {
      LittleFS.remove("/logs.csv");
      ensureLittleFsHeader();
    }

    char dt[24];
    formatUtc(p.unix_ts, dt, sizeof(dt));
    File f = LittleFS.open("/logs.csv", "a");
    if (f) {
      f.printf("%u,%lu,%s,%u,%u,%u,%u,%.1f,%.1f,%s,0x%02X\n",
               p.seq, (unsigned long)p.unix_ts, dt,
               p.avg_aqi, p.peak_aqi, p.avg_mq_mv, p.base_r0_mv,
               p.avg_temp_x10 / 10.0f, p.avg_rh_x10 / 10.0f,
               levelStr(p.alert_level), p.status_flags);
      f.close();
    }
    xSemaphoreGive(spiLogMutex);
  }
}

// High-priority task keeping a DMA receive transaction queued BEFORE Master clocks!
void spiSlaveReceiverTask(void* pv) {
  for (;;) {
    memset(spiDmaRxBuf, 0, sizeof(spiDmaRxBuf));
    memset(spiDmaTxBuf, 0xA5, sizeof(spiDmaTxBuf));

    spi_slave_transaction_t t = {};
    t.length    = 32 * 8; // 256 bits = 32 bytes
    t.tx_buffer = spiDmaTxBuf;
    t.rx_buffer = spiDmaRxBuf;

    esp_err_t err = spi_slave_transmit(SPI3_HOST, &t, portMAX_DELAY);
    if (err == ESP_OK && t.trans_len >= 32 * 8) {
      SpiSummaryPacket rxPkt;
      memcpy(&rxPkt, spiDmaRxBuf, 32);
      uint16_t calcCrc = computeCrc16(spiDmaRxBuf, 30);

      if (rxPkt.magic == 0xA5 && calcCrc == rxPkt.crc16) {
        memcpy(&lastSpiPkt, &rxPkt, 32);
        memcpy(lastSpiRaw, spiDmaRxBuf, 32);
        spiValidCount++;
        appendLittleFsMirror(rxPkt);
      } else if (rxPkt.magic == 0xB6 && calcCrc == rxPkt.crc16) {
        // Throughput benchmark burst packet â€” counted without polluting CSV log
        spiBenchPkts++;
      } else if (rxPkt.magic != 0x00) {
        spiCrcErrors++;
      }
    }
  }
}

// ============================================================================
//  UART2 FRAME PARSER ($AQ, $ALERT, $BENCH)
// ============================================================================
String uartLine = "";

void processUartFrame(String line) {
  line.trim();
  if (!line.startsWith("$")) return;
  if (line.startsWith("$BM,")) return; // Ignore raw throughput test lines

  int star = line.indexOf('*');
  if (star < 3 || star + 2 >= (int)line.length()) {
    uartXorErrors++;
    return;
  }
  String body = line.substring(1, star);
  uint8_t expectedCs = (uint8_t)strtoul(line.substring(star + 1, star + 3).c_str(), nullptr, 16);
  if (computeXor(body.c_str()) != expectedCs) {
    uartXorErrors++;
    return;
  }

  lastValidUartMs = millis();
  uartFramesOk++;

  if (body.startsWith("ALERT,MANUAL,")) {
    manualAlertLatched = true;
    buzzerMuted        = false;
    manualTripCount++;
    Serial.printf("[ALERT] Preemptive Manual Alert RX (#%lu)\n", (unsigned long)manualTripCount);
    return;
  }

  if (body.startsWith("BENCH,")) {
    float uK = 0, sK = 0; int pk = 0;
    if (sscanf(body.c_str(), "BENCH,%f,%f,%d", &uK, &sK, &pk) == 3) {
      benchUartKbps = uK;
      benchSpiKbps  = sK;
    }
    return;
  }

  if (body.startsWith("AQ,")) {
    unsigned long ts = 0, rxIntSec = 0;
    int aqi = 0, mq = 0, adc = 0, r0 = 740, sd = 2;
    unsigned int lvl = 0, flg = 0;
    float tc = 26.5f, rh = 58.0f;

    int n = sscanf(body.c_str(), "AQ,%lu,%d,%d,%d,%d,%f,%f,%u,%d,%x,%lu",
                   &ts, &aqi, &mq, &adc, &r0, &tc, &rh, &lvl, &sd, &flg, &rxIntSec);
    if (n >= 10) {
      if (n >= 11 && rxIntSec >= 2UL) {
        liveIntervalSec = (uint32_t)rxIntSec;
        demoFastMode    = (liveIntervalSec <= 10UL);
      }
      uint8_t prevLvl = liveLevel;
      liveTs      = (uint32_t)ts;
      liveAqi     = aqi;
      liveMqMv    = mq;
      liveAdcMv   = adc;
      liveR0Mv    = r0;
      if (tc > -40.0f) liveTempC = tc;
      if (rh >= 0.0f)  liveRhPct = rh;
      liveLevel   = (uint8_t)lvl;
      liveSdState = sd;
      liveFlags   = (uint8_t)flg;

      // Re-arm buzzer automatically whenever level escalates into a higher alarm tier
      if (liveLevel >= 2 && liveLevel > prevLvl) {
        buzzerMuted = false;
      }
      if (liveLevel < 2 && !manualAlertLatched) {
        buzzerMuted = false;
      }

      // Lab Part A: Hardware High-Temperature LED (> 32.0 C) on GPIO 2
      digitalWrite(PIN_LED_TEMP, (liveFlags & 0x40) ? HIGH : LOW);
    }
  }
}

void drainUartRing() {
  while (uartTail != uartHead) {
    char c = uartRing[uartTail];
    uartTail = (uartTail + 1) % UART_RING_SZ;
    if (c == '\n') {
      processUartFrame(uartLine);
      uartLine = "";
    } else if (c != '\r' && uartLine.length() < 200) {
      uartLine += c;
    }
  }
}

// ============================================================================
//  LOCAL HMI ENGINE: LEDs, 2N2222 BUZZER CADENCE & 3-PAGE SSD1306 OLED
// ============================================================================
uint16_t tick100Counter = 0;

void updateLedsAndBuzzer100ms() {
  tick100Counter++;
  bool linkLost = (lastValidUartMs == 0) || ((millis() - lastValidUartMs) > 3000UL);

  if (linkLost) {
    liveFlags |= 0x80;
    digitalWrite(PIN_LED_G, LOW);
    digitalWrite(PIN_LED_R, LOW);
    digitalWrite(PIN_LED_Y, (tick100Counter % 4 < 2) ? HIGH : LOW); // Blink Yellow on LINK LOST
    digitalWrite(PIN_BUZZER, LOW);
    return;
  } else {
    liveFlags &= ~0x80;
  }

  bool inWarmup = (liveFlags & 0x01) != 0;
  bool isCrit   = manualAlertLatched || (!inWarmup && liveLevel >= 3);
  bool isPoor   = !isCrit && (!inWarmup && liveLevel == 2);
  bool isElev   = !isCrit && !isPoor && ((!inWarmup && liveLevel == 1) || liveSdState == 1);

  digitalWrite(PIN_LED_R, (isCrit || isPoor) ? HIGH : LOW);
  digitalWrite(PIN_LED_Y, isElev ? HIGH : LOW);
  digitalWrite(PIN_LED_G, (!isCrit && !isPoor && !isElev) ? HIGH : LOW);

  // 2N2222 Active Buzzer Cadence (GPIO 32)
  if (buzzerMuted || inWarmup) {
    digitalWrite(PIN_BUZZER, LOW);
  } else if (isCrit) {
    // Continuous urgent pattern: 200 ms ON / 100 ms OFF
    digitalWrite(PIN_BUZZER, (tick100Counter % 3 != 2) ? HIGH : LOW);
  } else if (isPoor) {
    // Short pulse every 5.0 seconds (50 x 100 ms ticks)
    digitalWrite(PIN_BUZZER, (tick100Counter % 50 < 2) ? HIGH : LOW);
  } else {
    digitalWrite(PIN_BUZZER, LOW);
  }
}

void renderOled100ms() {
  if (!oledReady || (tick100Counter % 3 != 0)) return; // Redraw at ~3.3 Hz

  oled.clearDisplay();
  oled.setTextColor(SSD1306_WHITE);
  oled.setTextSize(1);

  bool linkLost = (lastValidUartMs == 0) || ((millis() - lastValidUartMs) > 3000UL);

  if (manualAlertLatched) {
    oled.drawRect(0, 0, 128, 64, SSD1306_WHITE);
    oled.setCursor(8, 8);
    oled.println("!! MANUAL ALERT !!");
    oled.setCursor(8, 24);
    oled.printf("AQI:%03d  MQ:%dmV", liveAqi, liveMqMv);
    oled.setCursor(8, 38);
    oled.println("GPIO33 EXT_INT RX");
    oled.setCursor(8, 51);
    oled.println("Press BTN2 to Mute");
    oled.display();
    return;
  }

  if (linkLost) {
    oled.drawRect(0, 0, 128, 64, SSD1306_WHITE);
    oled.setCursor(16, 12);
    oled.println("UART2 LINK LOST");
    oled.setCursor(8, 30);
    oled.println("Check TX17->RX16");
    oled.setCursor(8, 44);
    oled.println("AP: 192.168.4.1");
    oled.display();
    return;
  }

  if (oledPage == 0) {
    // Page 0: Live Telemetry
    oled.setCursor(0, 0);
    oled.printf("AQI:%03d [%s]", liveAqi,
                (liveFlags & 0x01) ? "WARM" : levelStr(liveLevel));
    oled.drawFastHLine(0, 10, 128, SSD1306_WHITE);
    oled.setCursor(0, 14);
    oled.printf("MQ:%4dmV R0:%4dmV", liveMqMv, liveR0Mv);
    oled.setCursor(0, 26);
    oled.printf("T :%.1fC  RH:%.1f%%", liveTempC, liveRhPct);
    oled.drawRect(0, 38, 128, 10, SSD1306_WHITE);
    int w = constrain(map(liveAqi, 0, 250, 0, 124), 0, 124);
    oled.fillRect(2, 40, w, 6, SSD1306_WHITE);
    oled.setCursor(0, 53);
    oled.printf("SD:%s SPI:#%u",
                liveSdState == 2 ? "OK" : (liveSdState == 1 ? "NC" : "ER"),
                lastSpiPkt.seq);
  } else if (oledPage == 1) {
    // Page 1: Lab Part B 1-Minute SPI Summary
    oled.setCursor(0, 0);
    oled.printf("SPI SUMMARY #%u", lastSpiPkt.seq);
    oled.drawFastHLine(0, 10, 128, SSD1306_WHITE);
    oled.setCursor(0, 15);
    oled.printf("Avg AQI : %u", lastSpiPkt.avg_aqi);
    oled.setCursor(0, 27);
    oled.printf("Peak AQI: %u", lastSpiPkt.peak_aqi);
    oled.setCursor(0, 39);
    oled.printf("Avg T/RH: %.1fC %.0f%%",
                lastSpiPkt.avg_temp_x10 / 10.0f, lastSpiPkt.avg_rh_x10 / 10.0f);
    oled.setCursor(0, 52);
    oled.printf("CRC16:0x%04X ERR:%lu", lastSpiPkt.crc16, (unsigned long)spiCrcErrors);
  } else {
    // Page 2: Wi-Fi SoftAP & Bus Diagnostics
    oled.setCursor(0, 0);
    oled.println("WIFI AP & BUS INFO");
    oled.drawFastHLine(0, 10, 128, SSD1306_WHITE);
    oled.setCursor(0, 15);
    oled.printf("SSID:%s", AP_SSID);
    oled.setCursor(0, 27);
    oled.printf("PASS:%s", AP_PASS);
    oled.setCursor(0, 39);
    oled.println("URL :192.168.4.1");
    oled.setCursor(0, 52);
    oled.printf("UART:%lu XOR:%lu", (unsigned long)uartFramesOk, (unsigned long)uartXorErrors);
  }
  oled.display();
}

// ============================================================================
//  EMBEDDED HTTP / JSON TELEMETRY & EXPORT SERVER (192.168.4.1)
// ============================================================================
void setupWebEndpoints() {
  server.on("/", HTTP_GET, []() {
    server.send_P(200, "text/html; charset=utf-8", INDEX_HTML);
  });

  server.on("/api/telemetry", HTTP_GET, []() {
    uint32_t age = (lastValidUartMs > 0) ? (millis() - lastValidUartMs) : 9999UL;
    String hexArr = "[";
    for (int i = 0; i < 32; i++) {
      hexArr += String(lastSpiRaw[i]);
      if (i < 31) hexArr += ",";
    }
    hexArr += "]";

    char json[680];
    snprintf(json, sizeof(json),
      "{\"ts\":%lu,\"aqi\":%d,\"mq_mv\":%d,\"adc_mv\":%d,\"r0_mv\":%d,"
      "\"temp_c\":%.1f,\"rh_pct\":%.1f,\"level\":%u,\"sd_state\":%d,\"flags\":%u,"
      "\"demo_fast\":%s,\"interval_sec\":%lu,\"muted\":%s,\"manual_alert\":%s,"
      "\"uart_frames\":%lu,\"xor_err\":%lu,\"rx_age_ms\":%lu,"
      "\"spi_seq\":%u,\"spi_crc\":%u,\"spi_crc_err\":%lu,\"ext_trips\":%lu,"
      "\"uart_kbps\":%.2f,\"spi_kbps\":%.2f,\"spi_hex\":%s}",
      (unsigned long)liveTs, liveAqi, liveMqMv, liveAdcMv, liveR0Mv,
      liveTempC, liveRhPct, (unsigned int)liveLevel, liveSdState, (unsigned int)liveFlags,
      demoFastMode ? "true" : "false",
      (unsigned long)liveIntervalSec,
      buzzerMuted ? "true" : "false",
      manualAlertLatched ? "true" : "false",
      (unsigned long)uartFramesOk, (unsigned long)uartXorErrors, (unsigned long)age,
      (unsigned int)lastSpiPkt.seq, (unsigned int)lastSpiPkt.crc16,
      (unsigned long)spiCrcErrors, (unsigned long)manualTripCount,
      benchUartKbps, benchSpiKbps, hexArr.c_str());

    server.sendHeader("Cache-Control", "no-store");
    server.send(200, "application/json", json);
  });

  server.on("/logs.csv", HTTP_GET, []() {
    if (!lfsReady || !LittleFS.exists("/logs.csv")) {
      server.send(200, "text/csv", "seq,unix_ts,datetime,avg_aqi,peak_aqi,mq_mv,r0_mv,temp_c,rh_pct,state,flags_hex\n");
      return;
    }
    if (xSemaphoreTake(spiLogMutex, pdMS_TO_TICKS(200)) == pdTRUE) {
      File f = LittleFS.open("/logs.csv", "r");
      server.sendHeader("Content-Disposition", "attachment; filename=\"aerolab_logs.csv\"");
      server.streamFile(f, "text/csv");
      f.close();
      xSemaphoreGive(spiLogMutex);
    } else {
      server.send(503, "text/plain", "Storage busy");
    }
  });

  server.on("/api/cmd", HTTP_POST, []() {
    String c = server.arg("c");
    String v = server.arg("v");
    c.trim(); v.trim();

    if (c == "MUTE") {
      buzzerMuted        = true;
      manualAlertLatched = false;
      digitalWrite(PIN_BUZZER, LOW);
    } else if (c == "CLRLOG") {
      if (lfsReady && xSemaphoreTake(spiLogMutex, pdMS_TO_TICKS(200)) == pdTRUE) {
        LittleFS.remove("/logs.csv");
        ensureLittleFsHeader();
        xSemaphoreGive(spiLogMutex);
      }
    } else if (c == "CAL") {
      sendReverseCmd("CMD,CAL");
    } else if (c == "DEMO") {
      demoFastMode    = (v == "1");
      liveIntervalSec = demoFastMode ? 5UL : 60UL;
      sendReverseCmd(demoFastMode ? "CMD,DEMO,1" : "CMD,DEMO,0");
    } else if (c == "INT") {
      uint32_t sec = (uint32_t)strtoul(v.c_str(), nullptr, 10);
      if (sec >= 2UL && sec <= 604800UL) {
        liveIntervalSec = sec;
        demoFastMode    = (sec <= 10UL);
        String cmd = "CMD,INT," + String((unsigned long)sec);
        sendReverseCmd(cmd.c_str());
      }
    } else if (c == "SYNC") {
      sendReverseCmd("CMD,SYNC");
    } else if (c == "SDCHK") {
      sendReverseCmd("CMD,SDCHK");
    } else if (c == "BENCH") {
      sendReverseCmd("CMD,BENCH");
    } else if (c == "TIME") {
      String cmd = "CMD,TIME," + v;
      sendReverseCmd(cmd.c_str());
    } else if (c == "CFG") {
      String cmd = "CMD,CFG," + v;
      sendReverseCmd(cmd.c_str());
    }
    server.send(200, "application/json", "{\"ok\":true}");
  });

  server.begin();
}

// ============================================================================
//  ARDUINO SETUP & MAIN LOOP
// ============================================================================
void setup() {
  Serial.begin(115200);
  delay(250);
  Serial.println("\n=== AEROLAB NODE #2 (HMI, ALERTS & WIFI SLAVE) BOOTING ===");

  spiLogMutex = xSemaphoreCreateMutex();

  pinMode(PIN_LED_G, OUTPUT);
  pinMode(PIN_LED_Y, OUTPUT);
  pinMode(PIN_LED_R, OUTPUT);
  pinMode(PIN_LED_TEMP, OUTPUT);
  pinMode(PIN_BUZZER, OUTPUT);
  digitalWrite(PIN_BUZZER, LOW);

  // Initialize LittleFS internal flash mirror
  if (LittleFS.begin(true)) {
    lfsReady = true;
    ensureLittleFsHeader();
    Serial.println("[LittleFS] Mounted CSV mirror OK");
  }

  // Initialize I2C & SSD1306 OLED
  Wire.begin(PIN_OLED_SDA, PIN_OLED_SCL);
  if (oled.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {
    oledReady = true;
    oled.clearDisplay();
    oled.setTextColor(SSD1306_WHITE);
    oled.setTextSize(1);
    oled.setCursor(0, 8);
    oled.println("AEROLAB HMI NODE #2");
    oled.setCursor(0, 26);
    oled.println("AP : AeroLab-Monitor");
    oled.setCursor(0, 40);
    oled.println("URL: 192.168.4.1");
    oled.display();
  }

  // Initialize UART2 + RX Interrupt Callback (Lab Part A)
  Serial2.setRxBufferSize(1024);
  Serial2.begin(115200, SERIAL_8N1, PIN_UART_RX, PIN_UART_TX);
  Serial2.onReceive(onUart2RxISR);

  // Initialize ESP-IDF VSPI DMA Slave + Transfer-Complete Callback (Lab Part B)
  spi_bus_config_t buscfg = {};
  buscfg.mosi_io_num   = PIN_VSPI_MOSI;
  buscfg.miso_io_num   = PIN_VSPI_MISO;
  buscfg.sclk_io_num   = PIN_VSPI_SCK;
  buscfg.quadwp_io_num = -1;
  buscfg.quadhd_io_num = -1;
  buscfg.max_transfer_sz = 64;

  spi_slave_interface_config_t slvcfg = {};
  slvcfg.mode          = 0;
  slvcfg.spics_io_num  = PIN_VSPI_CS;
  slvcfg.queue_size    = 3;
  slvcfg.flags         = 0;
  slvcfg.post_setup_cb = nullptr;
  slvcfg.post_trans_cb = onSpiSlavePostTransISR;

  pinMode(PIN_VSPI_MOSI, INPUT_PULLUP);
  pinMode(PIN_VSPI_SCK,  INPUT_PULLUP);
  pinMode(PIN_VSPI_CS,   INPUT_PULLUP);

  if (spi_slave_initialize(SPI3_HOST, &buscfg, &slvcfg, SPI_DMA_CH_AUTO) == ESP_OK) {
    xTaskCreatePinnedToCore(spiSlaveReceiverTask, "SpiSlaveTask", 4096, nullptr, 4, nullptr, 1);
    Serial.println("[SPI SLAVE] Armed on SPI3_HOST (Mode 0, 32-Byte DMA)");
  }

  // Page / Mute Button Falling-Edge External ISR
  pinMode(PIN_BTN_PAGE, INPUT_PULLUP);
  attachInterrupt(digitalPinToInterrupt(PIN_BTN_PAGE), onBtn2ISR, FALLING);

  // Start Standalone Wi-Fi SoftAP + HTTP Server (192.168.4.1)
  WiFi.mode(WIFI_AP);
  WiFi.softAP(AP_SSID, AP_PASS);
  delay(100);
  Serial.print("[WIFI AP] Live at http://");
  Serial.println(WiFi.softAPIP());
  setupWebEndpoints();

  // Start 100 ms Hardware UI/Watchdog Timer ISR (v2.x & v3.x compatible)
#if defined(ESP_ARDUINO_VERSION_MAJOR) && (ESP_ARDUINO_VERSION_MAJOR >= 3)
  uiTimer100ms = timerBegin(1000000);
  timerAttachInterrupt(uiTimer100ms, &onUiTimer100msISR);
  timerAlarm(uiTimer100ms, 100000, true, 0);
#else
  uiTimer100ms = timerBegin(1, 80, true);
  timerAttachInterrupt(uiTimer100ms, &onUiTimer100msISR, true);
  timerAlarmWrite(uiTimer100ms, 100000, true);
  timerAlarmEnable(uiTimer100ms);
#endif
}

void loop() {
  // 1. Drain UART2 RX ring buffer
  drainUartRing();

  // 2. Handle Page / Mute button press
  if (isrBtn2Pressed) {
    isrBtn2Pressed = false;
    if (manualAlertLatched || (!buzzerMuted && liveLevel >= 2)) {
      buzzerMuted        = true;
      manualAlertLatched = false;
      digitalWrite(PIN_BUZZER, LOW);
    } else {
      oledPage = (oledPage + 1) % 3;
    }
  }

  // 3. Service 100 ms UI / Watchdog / Buzzer cadence tick
  if (isrUiTick100ms) {
    isrUiTick100ms = false;
    updateLedsAndBuzzer100ms();
    renderOled100ms();
  }

  // 4. Service Web HMI HTTP requests
  server.handleClient();
  delay(1);
}
