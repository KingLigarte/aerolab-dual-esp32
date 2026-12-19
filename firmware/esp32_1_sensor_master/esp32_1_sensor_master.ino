/*
 * ============================================================================
 *  AEROLAB // DUAL-ESP32 ENVIRONMENTAL & LABORATORY MONITORING SYSTEM
 *  NODE #1 FIRMWARE: SENSOR ACQUISITION, SD ARCHIVAL & SERIAL MASTER
 * ============================================================================
 *  Target MCU : 38-Pin ESP32-WROOM-32 Type-C (Mounted on Expansion Baseboard)
 *  Core Compat: Arduino-ESP32 v2.0.x AND v3.x
 *
 *  Verified Hardware Pinout (Matches Schematic & Working Diagnostic):
 *    - MQ-135 Analog (10k/10k divider) : GPIO 34 [5L]  (ADC1_CH6, <= 2.50 V)
 *    - Manual Alert Button (Lab C)     : GPIO 33 [8L]  (INPUT_PULLUP, FALLING ISR)
 *    - DHT22 Temp & Humidity (Lab A)   : GPIO 4  [12R] (3.3 V)
 *    - DS3231 I2C RTC (0x68)           : SDA=21 [6R], SCL=22 [3R] (3.3 V)
 *    - 6-Pin microSD (Dedicated VSPI)  : SCK=18 [8R], MISO=19 [7R], MOSI=23 [2R], CS=5 [9R] (5 V)
 *    - Inter-MCU UART2 (115200 8N1)    : TX2=17 [10R] -> #2 RX2(16), RX2=16 [11R] <- #2 TX2(17)
 *    - Inter-MCU SPI Master (HSPI 1MHz): SCK=14 [12L], MOSI=13 [15L], MISO=27 [11L], CS=32 [7L]
 *    - Onboard Status / Alert LED      : GPIO 2  [14R]
 *
 *  Lab 2 Interrupt Architecture Implemented:
 *    - Part A : 1.0 s Hardware Timer ISR triggers checksummed $AQ UART2 frames;
 *               UART2 RX ISR callback buffers reverse $CMD frames from Node #2.
 *    - Part B : Every 60 s (or 5 s in Demo Mode), Timer ISR triggers a 32-byte
 *               packed binary SPI summary frame protected by CRC-16-CCITT.
 *    - Part C : GPIO 33 Falling-Edge External ISR wakes a high-priority FreeRTOS
 *               task that preempts loop/SD work to transmit $ALERT immediately.
 * ============================================================================
 */

#include <Arduino.h>
#include <Wire.h>
#include <SPI.h>
#include <SD.h>
#include <DHT.h>
#include <RTClib.h>
#include <Preferences.h>

// ---------------- Pin Definitions ----------------
static const int PIN_MQ135     = 34;
static const int PIN_BTN_ALERT = 33;
static const int PIN_DHT       = 4;
static const int PIN_I2C_SDA   = 21;
static const int PIN_I2C_SCL   = 22;

static const int PIN_SD_SCK    = 18;
static const int PIN_SD_MISO   = 19;
static const int PIN_SD_MOSI   = 23;
static const int PIN_SD_CS     = 5;

static const int PIN_UART_RX   = 16;
static const int PIN_UART_TX   = 17;

static const int PIN_HSPI_SCK  = 14;
static const int PIN_HSPI_MOSI = 13;
static const int PIN_HSPI_MISO = 27;
static const int PIN_HSPI_CS   = 32;

static const int PIN_LED_STAT  = 2;

// ---------------- 8-Bit Hardware Status Bitmask ----------------
static const uint8_t FLAG_WARMUP_ACTIVE   = (1 << 0); // 0x01
static const uint8_t FLAG_MQ135_FAULT     = (1 << 1); // 0x02
static const uint8_t FLAG_MICROSD_FAULT   = (1 << 2); // 0x04
static const uint8_t FLAG_DS3231_FAULT    = (1 << 3); // 0x08
static const uint8_t FLAG_DHT22_FAULT     = (1 << 4); // 0x10
static const uint8_t FLAG_R0_CALIBRATED   = (1 << 5); // 0x20
static const uint8_t FLAG_TEMP_OVER_LIMIT = (1 << 6); // 0x40
static const uint8_t FLAG_SD_HW_MISSING   = (1 << 7); // 0x80

// ---------------- 32-Byte Binary SPI Summary Struct (Lab Part B) ----------------
struct __attribute__((packed)) SpiSummaryPacket {
  uint8_t  magic;        // [0]     0xA5
  uint8_t  version;      // [1]     0x02
  uint16_t seq;          // [2..3]  Packet sequence ID
  uint32_t unix_ts;      // [4..7]  Unix timestamp (DS3231)
  uint16_t sample_cnt;   // [8..9]  Samples accumulated
  uint16_t avg_aqi;      // [10..11] Mean relative AQI (0..500)
  uint16_t peak_aqi;     // [12..13] Peak relative AQI
  uint16_t avg_mq_mv;    // [14..15] Mean MQ-135 AO voltage (mV)
  uint16_t base_r0_mv;   // [16..17] Clean-air R0 baseline (mV)
  int16_t  avg_temp_x10; // [18..19] Mean Temperature * 10 (0.1 C)
  uint16_t avg_rh_x10;   // [20..21] Mean Humidity * 10 (0.1 %RH)
  uint8_t  status_flags; // [22]    Hardware status bitmask
  uint8_t  alert_level;  // [23]    0=GOOD, 1=ELEVATED, 2=POOR, 3=CRITICAL
  uint16_t uart_frames;  // [24..25] Total UART2 frames sent (wrapping 16-bit)
  uint16_t ext_alerts;   // [26..27] Total GPIO33 manual alerts
  uint16_t reserved;     // [28..29] 0x0000
  uint16_t crc16;        // [30..31] CRC-16-CCITT over bytes 0..29
};
static_assert(sizeof(SpiSummaryPacket) == 32, "SpiSummaryPacket must be exactly 32 bytes");

// ---------------- Peripheral Instances ----------------
DHT         dht(PIN_DHT, DHT22);
RTC_DS3231  rtc;
SPIClass    sdSPI(VSPI);
SPIClass    linkSPI(HSPI);
Preferences prefs;

hw_timer_t*       hwTimer1s    = nullptr;
SemaphoreHandle_t uartTxMutex  = nullptr;
TaskHandle_t      alertTaskHdl = nullptr;

// ---------------- Configurable Thresholds (Persisted in NVS) ----------------
uint16_t cfgWarmupSec = 30;
float    cfgElevRatio = 1.20f;
float    cfgPoorRatio = 1.50f;
float    cfgCritRatio = 2.00f;
float    cfgHystPct   = 10.0f;
float    cfgTempLimit = 32.0f;
bool     demoFastSpi  = false;  // false = 60 s SPI summary, true = 5 s Demo Mode

// ---------------- Runtime Telemetry & Accumulators ----------------
bool     rtcReady     = false;
bool     dhtValid     = false;
bool     mqValid      = false;
bool     r0Locked     = false;
int      sdState      = 0;      // 2=Mounted, 1=No Card (Module OK), 0=Module Missing

uint32_t bootMs       = 0;
uint32_t fallbackTs   = 1797136560UL;
uint32_t currentTs    = 1797136560UL;

int      currAdcMv    = 0;
int      currMqMv     = 0;
int      r0BaselineMv = 740;
float    currRsR0     = 1.00f;
int      currAqi      = 25;
float    currTempC    = 26.5f;
float    currRhPct    = 58.0f;
uint8_t  currLevel    = 0;      // 0=GOOD, 1=ELEV, 2=POOR, 3=CRIT
int      riseStreak   = 0;
uint8_t  pendingLevel = 0;
uint8_t  statusMask   = FLAG_WARMUP_ACTIVE;

uint16_t spiSeqNum    = 0;
uint32_t uartTxCount  = 0;
uint16_t manualAlerts = 0;

// Window accumulators for custom SPI summary interval (Seconds / Minutes / Hours)
uint64_t accAqiSum    = 0;
uint16_t accPeakAqi   = 0;
uint64_t accMqSum     = 0;
double   accTempSum   = 0.0;
double   accRhSum     = 0.0;
uint32_t accCount     = 0;

// ---------------- Interrupt Flags & Command Ring Buffer ----------------
volatile bool     isrTick1s      = false;
volatile bool     isrSpiSummary  = false;
volatile uint32_t isrSecCounter  = 0;
volatile uint32_t isrTargetSec   = 60;
volatile uint64_t lastBtnIsrUs   = 0;

static const size_t CMD_BUF_SZ = 256;
volatile char   cmdRing[CMD_BUF_SZ];
volatile size_t cmdHead = 0;
volatile size_t cmdTail = 0;

// ---------------- Checksums (XOR-8 for UART, CRC-16-CCITT for SPI) ----------------
uint8_t computeXorChecksum(const char* payload) {
  uint8_t cs = 0;
  for (size_t i = 0; payload[i] != '\0'; i++) {
    cs ^= (uint8_t)payload[i];
  }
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

void sendUartChecksummed(const char* bodyWithoutDollarOrStar) {
  uint8_t cs = computeXorChecksum(bodyWithoutDollarOrStar);
  char line[196];
  snprintf(line, sizeof(line), "$%s*%02X\n", bodyWithoutDollarOrStar, cs);
  if (xSemaphoreTake(uartTxMutex, pdMS_TO_TICKS(50)) == pdTRUE) {
    Serial2.print(line);
    xSemaphoreGive(uartTxMutex);
  }
}

// ============================================================================
//  INTERRUPT SERVICE ROUTINES (SHORT, DETERMINISTIC, IRAM-RESIDENT)
// ============================================================================

// 1. Hardware 1.0 s Timer ISR (Lab Parts A & B)
void IRAM_ATTR onTimer1sISR() {
  isrTick1s = true;
  uint32_t nextCnt = isrSecCounter + 1UL;
  if (nextCnt >= isrTargetSec) {
    isrSecCounter = 0;
    isrSpiSummary = true;
  } else {
    isrSecCounter = nextCnt;
  }
}

// 2. External Falling-Edge Button ISR on GPIO 33 (Lab Part C)
void IRAM_ATTR onAlertButtonISR() {
  uint64_t nowUs = esp_timer_get_time();
  if (nowUs - lastBtnIsrUs >= 50000ULL) { // 50 ms hardware-timer debounce
    lastBtnIsrUs = nowUs;
    BaseType_t hpTaskWoken = pdFALSE;
    if (alertTaskHdl != nullptr) {
      vTaskNotifyGiveFromISR(alertTaskHdl, &hpTaskWoken);
    }
    if (hpTaskWoken == pdTRUE) {
      portYIELD_FROM_ISR();
    }
  }
}

// 3. UART2 RX Callback buffering reverse commands from Node #2
void onUart2RxCallback() {
  while (Serial2.available()) {
    char c = (char)Serial2.read();
    size_t nextHead = (cmdHead + 1) % CMD_BUF_SZ;
    if (nextHead != cmdTail) {
      cmdRing[cmdHead] = c;
      cmdHead = nextHead;
    }
  }
}

// ============================================================================
//  HIGH-PRIORITY PREEMPTIVE ALERT TASK (LAB PART C)
// ============================================================================
void preemptiveAlertTask(void* pv) {
  for (;;) {
    ulTaskNotifyTake(pdTRUE, portMAX_DELAY);
    manualAlerts++;
    char body[64];
    snprintf(body, sizeof(body), "ALERT,MANUAL,%lu,%u",
             (unsigned long)currentTs, (unsigned int)manualAlerts);
    sendUartChecksummed(body);

    // Visual confirmation flash on Node #1 onboard LED
    for (int i = 0; i < 3; i++) {
      digitalWrite(PIN_LED_STAT, HIGH);
      vTaskDelay(pdMS_TO_TICKS(45));
      digitalWrite(PIN_LED_STAT, LOW);
      vTaskDelay(pdMS_TO_TICKS(45));
    }
    Serial.printf("[EXT_INT] Preemptive $ALERT transmitted (#%u)\n", manualAlerts);
  }
}

// ============================================================================
//  HARDWARE SUBSYSTEM DRIVERS (MAIN TASK ONLY â€” NEVER CALLED FROM ISR)
// ============================================================================

void loadNvsConfig() {
  prefs.begin("aerolab", true);
  r0BaselineMv = prefs.getInt("r0_mv", 0);
  cfgWarmupSec = prefs.getUShort("warmup", 30);
  cfgElevRatio = prefs.getFloat("elev", 1.20f);
  cfgPoorRatio = prefs.getFloat("poor", 1.50f);
  cfgCritRatio = prefs.getFloat("crit", 2.00f);
  cfgHystPct   = prefs.getFloat("hyst", 10.0f);
  cfgTempLimit = prefs.getFloat("tlim", 32.0f);
  uint32_t savedInt = prefs.getULong("int_sec", 60UL);
  prefs.end();

  isrTargetSec = (savedInt >= 2UL && savedInt <= 604800UL) ? savedInt : 60UL;
  demoFastSpi  = (isrTargetSec <= 10UL);

  if (r0BaselineMv >= 150 && r0BaselineMv <= 4200) {
    r0Locked = true;
  } else {
    r0BaselineMv = 740;
    r0Locked     = false;
  }
}

void saveNvsConfig() {
  prefs.begin("aerolab", false);
  prefs.putInt("r0_mv", r0BaselineMv);
  prefs.putUShort("warmup", cfgWarmupSec);
  prefs.putFloat("elev", cfgElevRatio);
  prefs.putFloat("poor", cfgPoorRatio);
  prefs.putFloat("crit", cfgCritRatio);
  prefs.putFloat("hyst", cfgHystPct);
  prefs.putFloat("tlim", cfgTempLimit);
  prefs.putULong("int_sec", (uint32_t)isrTargetSec);
  prefs.end();
}

/*
 * 3-State Check for 6-Pin microSD Module (GND, VCC, MISO, MOSI, SCK, CS):
 *   2 = Mounted & Writable (Green)
 *   1 = Powered 6-pin module detected via MISO pull-up/buffer, NO card mounted (Yellow)
 *   0 = Module unwired or unpowered (Red)
 */
int probeMicroSD() {
  SD.end();
  sdSPI.end();
  delay(15);

  sdSPI.begin(PIN_SD_SCK, PIN_SD_MISO, PIN_SD_MOSI, PIN_SD_CS);
  if (SD.begin(PIN_SD_CS, sdSPI, 4000000)) {
    if (SD.cardType() != CARD_NONE) {
      if (!SD.exists("/logs.csv")) {
        File hdr = SD.open("/logs.csv", FILE_WRITE);
        if (hdr) {
          hdr.println("seq,unix_ts,datetime,avg_aqi,peak_aqi,mq_mv,r0_mv,temp_c,rh_pct,state,flags_hex");
          hdr.close();
        } else {
          return 1;
        }
      }
      return 2;
    }
  }

  SD.end();
  sdSPI.end();
  pinMode(PIN_SD_CS, OUTPUT);
  digitalWrite(PIN_SD_CS, HIGH);
  pinMode(PIN_SD_MISO, INPUT_PULLDOWN);
  delay(8);
  int misoHigh = digitalRead(PIN_SD_MISO);
  return (misoHigh == HIGH) ? 1 : 0;
}

void formatIsoTime(uint32_t ts, char* out, size_t outLen) {
  DateTime dt(ts);
  snprintf(out, outLen, "%04d-%02d-%02d %02d:%02d:%02d",
           dt.year(), dt.month(), dt.day(), dt.hour(), dt.minute(), dt.second());
}

const char* levelToName(uint8_t lvl) {
  switch (lvl) {
    case 1:  return "ELEVATED";
    case 2:  return "POOR";
    case 3:  return "CRITICAL";
    default: return "GOOD";
  }
}

void calibrateCleanAirR0() {
  uint32_t sum = 0;
  for (int i = 0; i < 20; i++) {
    sum += analogReadMilliVolts(PIN_MQ135);
    delay(4);
  }
  int adcAvg = (int)(sum / 20);
  int aoMv   = adcAvg * 2;
  if (aoMv >= 150 && aoMv <= 4500) {
    r0BaselineMv = aoMv;
    r0Locked     = true;
    currLevel    = 0;
    riseStreak   = 0;
    saveNvsConfig();
    Serial.printf("[CAL] Locked clean-air R0 baseline = %d mV\n", r0BaselineMv);
  }
}

uint8_t classifyTargetBand(float vRatio) {
  if (vRatio >= cfgCritRatio) return 3;
  if (vRatio >= cfgPoorRatio) return 2;
  if (vRatio >= cfgElevRatio) return 1;
  return 0;
}

float bandThresholdRatio(uint8_t lvl) {
  if (lvl == 3) return cfgCritRatio;
  if (lvl == 2) return cfgPoorRatio;
  if (lvl == 1) return cfgElevRatio;
  return 0.0f;
}

int computeMappedAqi(float vRatio) {
  if (vRatio <= 1.00f) {
    return constrain((int)(vRatio * 28.0f), 0, 28);
  }
  if (vRatio < cfgElevRatio) {
    float frac = (vRatio - 1.00f) / max(0.05f, (cfgElevRatio - 1.00f));
    return 28 + (int)(frac * 22.0f); // 28..50
  }
  if (vRatio < cfgPoorRatio) {
    float frac = (vRatio - cfgElevRatio) / max(0.05f, (cfgPoorRatio - cfgElevRatio));
    return 51 + (int)(frac * 49.0f); // 51..100
  }
  if (vRatio < cfgCritRatio) {
    float frac = (vRatio - cfgPoorRatio) / max(0.05f, (cfgCritRatio - cfgPoorRatio));
    return 101 + (int)(frac * 49.0f); // 101..150
  }
  float extra = (vRatio - cfgCritRatio) * 140.0f;
  return constrain(151 + (int)extra, 151, 500);
}

void acquireSensors1s() {
  // 1. Update RTC timestamp
  if (rtcReady) {
    DateTime now = rtc.now();
    if (now.year() >= 2023 && now.year() <= 2099) {
      currentTs = now.unixtime();
    } else {
      rtcReady = false;
      currentTs = fallbackTs++;
    }
  } else {
    currentTs = fallbackTs++;
  }

  // 2. Oversample MQ-135 on ADC1 (GPIO 34) across 10k/10k voltage divider
  uint32_t sumMv = 0;
  for (int i = 0; i < 16; i++) {
    sumMv += analogReadMilliVolts(PIN_MQ135);
  }
  currAdcMv = (int)(sumMv / 16);
  currMqMv  = currAdcMv * 2;
  mqValid   = (currMqMv >= 120 && currMqMv <= 4700);

  bool inWarmup = ((millis() - bootMs) < ((uint32_t)cfgWarmupSec * 1000UL));

  // Auto-lock R0 right when initial warm-up completes if not previously calibrated
  if (!inWarmup && !r0Locked && mqValid) {
    calibrateCleanAirR0();
  }

  // Compute Rs/R0 resistance ratio and relative AQI
  if (mqValid && r0BaselineMv > 100) {
    float vAo = constrain((float)currMqMv, 120.0f, 4850.0f);
    float vR0 = constrain((float)r0BaselineMv, 120.0f, 4850.0f);
    float rsRatio = (5000.0f - vAo) / vAo;
    float r0Ratio = (5000.0f - vR0) / vR0;
    currRsR0 = (r0Ratio > 0.01f) ? (rsRatio / r0Ratio) : 1.0f;

    float vRatio = vAo / vR0;
    currAqi = computeMappedAqi(vRatio);

    // Hysteresis & 5-sample (2-sample in fast demo) escalation state machine
    if (inWarmup) {
      currLevel  = 0;
      riseStreak = 0;
    } else {
      uint8_t rawBand = classifyTargetBand(vRatio);
      int reqSamples  = demoFastSpi ? 2 : 5;

      if (rawBand > currLevel) {
        if (pendingLevel == rawBand) {
          riseStreak++;
        } else {
          pendingLevel = rawBand;
          riseStreak   = 1;
        }
        if (riseStreak >= reqSamples) {
          currLevel  = rawBand;
          riseStreak = 0;
        }
      } else {
        riseStreak = 0;
        // Step down only once reading falls hystPct below current level threshold
        while (currLevel > 0) {
          float releaseLim = bandThresholdRatio(currLevel) * (1.0f - (cfgHystPct / 100.0f));
          if (vRatio < releaseLim) {
            currLevel--;
          } else {
            break;
          }
        }
      }
    }
  } else {
    currAqi = 0;
  }

  // 3. Assemble 8-bit hardware status bitmask
  uint8_t mask = 0;
  if (inWarmup)                        mask |= FLAG_WARMUP_ACTIVE;
  if (!mqValid)                        mask |= FLAG_MQ135_FAULT;
  if (sdState != 2)                    mask |= FLAG_MICROSD_FAULT;
  if (!rtcReady)                       mask |= FLAG_DS3231_FAULT;
  if (!dhtValid)                       mask |= FLAG_DHT22_FAULT;
  if (r0Locked)                        mask |= FLAG_R0_CALIBRATED;
  if (dhtValid && currTempC > cfgTempLimit) mask |= FLAG_TEMP_OVER_LIMIT;
  if (sdState == 0)                    mask |= FLAG_SD_HW_MISSING;
  statusMask = mask;

  // 4. Accumulate for next 32-byte SPI summary
  accAqiSum  += (uint64_t)currAqi;
  if ((uint16_t)currAqi > accPeakAqi) accPeakAqi = (uint16_t)currAqi;
  accMqSum   += (uint64_t)currMqMv;
  accTempSum += (double)currTempC;
  accRhSum   += (double)currRhPct;
  accCount++;
}

void pollDHT22Every2s() {
  float t = dht.readTemperature();
  float h = dht.readHumidity();
  if (!isnan(t) && !isnan(h) && t > -20.0f && t < 80.0f && h >= 0.0f && h <= 100.0f) {
    currTempC = t;
    currRhPct = h;
    dhtValid  = true;
  } else {
    dhtValid  = false;
  }
}

void sendLiveAqUartFrame() {
  uartTxCount++;
  char body[164];
  snprintf(body, sizeof(body), "AQ,%lu,%d,%d,%d,%d,%.1f,%.1f,%u,%d,%02X,%lu",
           (unsigned long)currentTs,
           currAqi,
           currMqMv,
           currAdcMv,
           r0BaselineMv,
           dhtValid ? currTempC : -99.9f,
           dhtValid ? currRhPct : -99.9f,
           (unsigned int)currLevel,
           sdState,
           (unsigned int)statusMask,
           (unsigned long)isrTargetSec);
  sendUartChecksummed(body);
}

void transmitSpiPacket(const SpiSummaryPacket& pkt) {
  uint8_t rxDummy[32];
  linkSPI.beginTransaction(SPISettings(1000000, MSBFIRST, SPI_MODE0));
  digitalWrite(PIN_HSPI_CS, LOW);
  delayMicroseconds(15); // Give ESP32 #2 SPI slave DMA clean CS setup margin
  linkSPI.transferBytes((const uint8_t*)&pkt, rxDummy, sizeof(SpiSummaryPacket));
  delayMicroseconds(10);
  digitalWrite(PIN_HSPI_CS, HIGH);
  linkSPI.endTransaction();
}

void sendSpiSummaryAndLogSD() {
  bool     hasAcc   = (accCount > 0);
  uint32_t cnt      = hasAcc ? accCount : 1UL;
  uint16_t meanAqi  = hasAcc ? (uint16_t)(accAqiSum / cnt) : (uint16_t)currAqi;
  uint16_t peakAqi  = hasAcc ? accPeakAqi : (uint16_t)currAqi;
  uint16_t meanMq   = hasAcc ? (uint16_t)(accMqSum / cnt) : (uint16_t)currMqMv;
  float    meanTemp = hasAcc ? (float)(accTempSum / (double)cnt) : currTempC;
  float    meanRh   = hasAcc ? (float)(accRhSum / (double)cnt) : currRhPct;

  // Reset window accumulators immediately
  accAqiSum  = 0;
  accPeakAqi = 0;
  accMqSum   = 0;
  accTempSum = 0.0;
  accRhSum   = 0.0;
  accCount   = 0;

  spiSeqNum++;

  SpiSummaryPacket pkt = {};
  pkt.magic        = 0xA5;
  pkt.version      = 0x02;
  pkt.seq          = spiSeqNum;
  pkt.unix_ts      = currentTs;
  pkt.sample_cnt   = (uint16_t)min((uint32_t)65535UL, cnt);
  pkt.avg_aqi      = meanAqi;
  pkt.peak_aqi     = peakAqi;
  pkt.avg_mq_mv    = meanMq;
  pkt.base_r0_mv   = (uint16_t)r0BaselineMv;
  pkt.avg_temp_x10 = (int16_t)roundf(meanTemp * 10.0f);
  pkt.avg_rh_x10   = (uint16_t)roundf(max(0.0f, meanRh) * 10.0f);
  pkt.status_flags = statusMask;
  pkt.alert_level  = currLevel;
  pkt.uart_frames  = (uint16_t)(uartTxCount & 0xFFFF);
  pkt.ext_alerts   = manualAlerts;
  pkt.reserved     = 0;
  pkt.crc16        = computeCrc16((const uint8_t*)&pkt, 30);

  // 1. Clock 32-byte summary across HSPI Master -> ESP32 #2 VSPI Slave (Lab Part B)
  transmitSpiPacket(pkt);

  // 2. Append CSV row to Node #1 physical microSD card (from main loop, NEVER in ISR!)
  char isoDt[24];
  formatIsoTime(pkt.unix_ts, isoDt, sizeof(isoDt));

  if (sdState == 2) {
    File f = SD.open("/logs.csv", FILE_APPEND);
    if (f) {
      f.printf("%u,%lu,%s,%u,%u,%u,%u,%.1f,%.1f,%s,0x%02X\n",
               pkt.seq, (unsigned long)pkt.unix_ts, isoDt,
               pkt.avg_aqi, pkt.peak_aqi, pkt.avg_mq_mv, pkt.base_r0_mv,
               meanTemp, meanRh, levelToName(pkt.alert_level), pkt.status_flags);
      f.close();
    } else {
      // Card was ejected live! Probe 3-state MISO pull-down immediately
      sdState = probeMicroSD();
    }
  } else {
    // Periodically check if user re-inserted the FAT32 microSD card
    sdState = probeMicroSD();
  }

  Serial.printf("[SPI+SD] Seq #%u | AvgAQI=%u Peak=%u MQ=%umV T=%.1fC RH=%.1f%% SD=%d CRC=0x%04X\n",
                pkt.seq, pkt.avg_aqi, pkt.peak_aqi, pkt.avg_mq_mv, meanTemp, meanRh, sdState, pkt.crc16);
}

// ============================================================================
//  LAB 2 THROUGHPUT BENCHMARK (UART2 @ 115200 vs SPI @ 1.0 MHz)
// ============================================================================
void runThroughputBenchmark() {
  const int PKTS = 200; // 200 x 32 bytes = 6,400 bytes per bus
  const char* sample32 = "$BM,000000000000000000000000*5A\n"; // 32 bytes

  // 1. Measure UART2 throughput
  uint64_t t0 = esp_timer_get_time();
  if (xSemaphoreTake(uartTxMutex, pdMS_TO_TICKS(500)) == pdTRUE) {
    for (int i = 0; i < PKTS; i++) {
      Serial2.write((const uint8_t*)sample32, 32);
    }
    Serial2.flush();
    xSemaphoreGive(uartTxMutex);
  }
  uint64_t uartUs = max((uint64_t)1, esp_timer_get_time() - t0);
  float uartKBps = ((float)(PKTS * 32) / 1024.0f) / ((float)uartUs / 1000000.0f);

  delay(40);

  // 2. Measure SPI Master throughput (Mode 0, 1.0 MHz, magic=0xB6 so Slave counts benchmark pkts)
  SpiSummaryPacket bmPkt = {};
  bmPkt.magic   = 0xB6; // Benchmark marker magic byte
  bmPkt.version = 0x02;
  bmPkt.crc16   = computeCrc16((const uint8_t*)&bmPkt, 30);

  uint64_t s0 = esp_timer_get_time();
  for (int i = 0; i < PKTS; i++) {
    transmitSpiPacket(bmPkt);
    delayMicroseconds(45); // Give Slave DMA turnaround
  }
  uint64_t spiUs = max((uint64_t)1, esp_timer_get_time() - s0);
  float spiKBps = ((float)(PKTS * 32) / 1024.0f) / ((float)spiUs / 1000000.0f);

  char body[80];
  snprintf(body, sizeof(body), "BENCH,%.2f,%.2f,%d", uartKBps, spiKBps, PKTS);
  sendUartChecksummed(body);
  Serial.printf("[BENCHMARK] UART2=%.2f KB/s | SPI(1MHz)=%.2f KB/s (%d x 32B)\n",
                uartKBps, spiKBps, PKTS);
}

// ============================================================================
//  REVERSE UART2 COMMAND PARSER ($CMD,...*HH FROM ESP32 #2 WEB UI)
// ============================================================================
String cmdLine = "";

void handleReverseCommand(String raw) {
  raw.trim();
  if (!raw.startsWith("$CMD,")) return;

  int starIdx = raw.indexOf('*');
  if (starIdx > 5 && starIdx + 2 < (int)raw.length()) {
    String payload = raw.substring(1, starIdx);
    uint8_t rxCs   = (uint8_t)strtoul(raw.substring(starIdx + 1, starIdx + 3).c_str(), nullptr, 16);
    if (computeXorChecksum(payload.c_str()) != rxCs) {
      Serial.println("[CMD] Dropped bad XOR checksum on reverse command");
      return;
    }
    raw = payload; // e.g. "CMD,CAL"
  } else {
    raw = raw.substring(1);
  }

  Serial.printf("[CMD RX] %s\n", raw.c_str());

  if (raw == "CMD,CAL") {
    calibrateCleanAirR0();
    sendLiveAqUartFrame();
  } else if (raw.startsWith("CMD,DEMO,")) {
    int en = raw.substring(9).toInt();
    demoFastSpi   = (en == 1);
    isrTargetSec  = demoFastSpi ? 5UL : 60UL;
    isrSecCounter = 0;
    saveNvsConfig();
  } else if (raw.startsWith("CMD,INT,")) {
    uint32_t customSec = (uint32_t)strtoul(raw.substring(8).c_str(), nullptr, 10);
    if (customSec >= 2UL && customSec <= 604800UL) {
      isrTargetSec  = customSec;
      isrSecCounter = 0;
      demoFastSpi   = (customSec <= 10UL);
      saveNvsConfig();
      sendLiveAqUartFrame();
      Serial.printf("[INT] Custom summary logging interval set to %lu seconds\n", (unsigned long)customSec);
    }
  } else if (raw == "CMD,SYNC") {
    isrSpiSummary = true;
  } else if (raw == "CMD,SDCHK") {
    sdState = probeMicroSD();
    sendLiveAqUartFrame();
  } else if (raw == "CMD,BENCH") {
    runThroughputBenchmark();
  } else if (raw.startsWith("CMD,TIME,")) {
    uint32_t ep = (uint32_t)strtoul(raw.substring(9).c_str(), nullptr, 10);
    if (ep > 1700000000UL) {
      currentTs  = ep;
      fallbackTs = ep;
      if (rtcReady) {
        rtc.adjust(DateTime(ep));
      }
      Serial.printf("[RTC] Synced to Unix epoch %lu\n", (unsigned long)ep);
    }
  } else if (raw.startsWith("CMD,CFG,")) {
    // Format: CMD,CFG,<warmup_s>,<elev_x100>,<poor_x100>,<crit_x100>,<hyst_pct>,<temp_x10>
    int wu = 30, el = 120, po = 150, cr = 200, hy = 10, tl = 320;
    if (sscanf(raw.c_str(), "CMD,CFG,%d,%d,%d,%d,%d,%d", &wu, &el, &po, &cr, &hy, &tl) == 6) {
      cfgWarmupSec = (uint16_t)constrain(wu, 5, 300);
      cfgElevRatio = constrain(el, 105, 400) / 100.0f;
      cfgPoorRatio = constrain(po, 115, 500) / 100.0f;
      cfgCritRatio = constrain(cr, 130, 600) / 100.0f;
      cfgHystPct   = (float)constrain(hy, 2, 30);
      cfgTempLimit = constrain(tl, 150, 600) / 10.0f;
      saveNvsConfig();
      Serial.println("[CFG] Updated & saved thresholds to NVS");
    }
  }
}

void drainCommandRing() {
  while (cmdTail != cmdHead) {
    char c = cmdRing[cmdTail];
    cmdTail = (cmdTail + 1) % CMD_BUF_SZ;
    if (c == '\n') {
      handleReverseCommand(cmdLine);
      cmdLine = "";
    } else if (c != '\r' && cmdLine.length() < 160) {
      cmdLine += c;
    }
  }
}

// ============================================================================
//  ARDUINO SETUP & MAIN LOOP
// ============================================================================
unsigned long lastDhtPollMs = 0;

void setup() {
  Serial.begin(115200);
  delay(250);
  Serial.println("\n=== AEROLAB NODE #1 (SENSOR & ARCHIVAL MASTER) BOOTING ===");

  bootMs      = millis();
  uartTxMutex = xSemaphoreCreateMutex();

  pinMode(PIN_LED_STAT, OUTPUT);
  digitalWrite(PIN_LED_STAT, LOW);

  // Load persisted R0 baseline & thresholds
  loadNvsConfig();

  // Configure ADC1 (GPIO 34) for MQ-135 10k/10k voltage divider
  analogReadResolution(12);
  analogSetPinAttenuation(PIN_MQ135, ADC_11db);

  // Initialize I2C & DS3231 RTC
  Wire.begin(PIN_I2C_SDA, PIN_I2C_SCL);
  if (rtc.begin()) {
    rtcReady = true;
    if (rtc.lostPower()) {
      rtc.adjust(DateTime(F(__DATE__), F(__TIME__)));
    }
    currentTs = rtc.now().unixtime();
    Serial.printf("[RTC] DS3231 Online â€” Unix=%lu\n", (unsigned long)currentTs);
  } else {
    rtcReady = false;
    Serial.println("[RTC] DS3231 NOT FOUND â€” using internal fallback counter");
  }

  // Initialize DHT22
  dht.begin();

  // Initialize 6-pin microSD on dedicated VSPI bus
  sdState = probeMicroSD();
  Serial.printf("[SD] 3-State Probe = %d (2=Mounted, 1=NoCard, 0=Missing)\n", sdState);

  // Initialize Inter-MCU HSPI Master link (Mode 0, 1.0 MHz)
  pinMode(PIN_HSPI_CS, OUTPUT);
  digitalWrite(PIN_HSPI_CS, HIGH);
  linkSPI.begin(PIN_HSPI_SCK, PIN_HSPI_MISO, PIN_HSPI_MOSI, PIN_HSPI_CS);

  // Initialize Inter-MCU UART2 link (115200 8N1) + RX Interrupt Callback
  Serial2.setRxBufferSize(512);
  Serial2.begin(115200, SERIAL_8N1, PIN_UART_RX, PIN_UART_TX);
  Serial2.onReceive(onUart2RxCallback);

  // Launch high-priority preemptive Alert Task + GPIO 33 Falling-Edge ISR (Lab Part C)
  xTaskCreatePinnedToCore(preemptiveAlertTask, "AlertTask", 3072, nullptr, 5, &alertTaskHdl, 1);
  pinMode(PIN_BTN_ALERT, INPUT_PULLUP);
  attachInterrupt(digitalPinToInterrupt(PIN_BTN_ALERT), onAlertButtonISR, FALLING);

  // Wait 2.1 s once at startup so first DHT22 reading is ready
  delay(2100);
  pollDHT22Every2s();
  acquireSensors1s();

  // Configure 1.0 s Hardware Timer ISR (compatible with Arduino-ESP32 v2.x & v3.x)
#if defined(ESP_ARDUINO_VERSION_MAJOR) && (ESP_ARDUINO_VERSION_MAJOR >= 3)
  hwTimer1s = timerBegin(1000000);
  timerAttachInterrupt(hwTimer1s, &onTimer1sISR);
  timerAlarm(hwTimer1s, 1000000, true, 0);
#else
  hwTimer1s = timerBegin(0, 80, true);
  timerAttachInterrupt(hwTimer1s, &onTimer1sISR, true);
  timerAlarmWrite(hwTimer1s, 1000000, true);
  timerAlarmEnable(hwTimer1s);
#endif

  Serial.println("=== NODE #1 READY â€” 1s Timer ISR, HSPI Master & Ext INT Armed ===");
}

void loop() {
  // 1. Process any reverse commands from ESP32 #2 Web UI
  drainCommandRing();

  // 2. Poll DHT22 at safe 2.0 s interval
  unsigned long nowMs = millis();
  if (nowMs - lastDhtPollMs >= 2000) {
    lastDhtPollMs = nowMs;
    pollDHT22Every2s();
  }

  // 3. Service 1.0 s Hardware Timer ISR flag (Lab Part A)
  if (isrTick1s) {
    isrTick1s = false;
    acquireSensors1s();
    sendLiveAqUartFrame();
    digitalWrite(PIN_LED_STAT, !digitalRead(PIN_LED_STAT)); // Subtle heartbeat
  }

  // 4. Service 60 s (or 5 s Demo) SPI Summary + microSD Write flag (Lab Part B)
  if (isrSpiSummary) {
    isrSpiSummary = false;
    sendSpiSummaryAndLogSD();
  }

  delay(2);
}
