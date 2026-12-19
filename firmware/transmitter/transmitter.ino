/*
 * Guardian Key - Transmitter (keychain unit)
 * Board : ESP32-C3 Super Mini
 * Radio : RA-01 (SX1278) LoRa, 433 MHz, SPI
 * GPS   : u-blox NEO-6M, UART 9600 baud
 *
 * Behaviour (from the project report, chapter 5/6):
 *   power on -> wait for a valid GPS fix -> send SOS packet over LoRa
 *   -> listen for an ACK (3 s window) -> LED on when the ACK arrives.
 *
 * NOTE: this sketch is a clean reference implementation written from the
 * report's description. Replace/compare it with the original lab code if you
 * have it, and verify the pin map against your physical wiring.
 *
 * Libraries: "LoRa" by Sandeep Mistry, "TinyGPSPlus" by Mikal Hart
 */
#include <SPI.h>
#include <LoRa.h>
#include <TinyGPS++.h>
#include <HardwareSerial.h>

// ---------------- configuration ----------------
#define DEVICE_ID            "GK01"      // unique per keychain
#define USE_SEQ_TTL          1           // 1 = add SEQ/TTL fields (needed for loop-safe relays)
#define TTL_START            3           // max relay hops
#define LORA_FREQ            433E6
#define LORA_SF              7
#define LORA_BW              125E3
#define LORA_CR_DENOM        5           // coding rate 4/5
#define ACK_WINDOW_MS        3000        // report: 3 s. For relayed (multi-hop) links raise this, see docs/firmware.md
#define MAX_RETRIES          5
#define RESEND_INTERVAL_MS   30000UL     // keep responders updated while powered
#define LED_ON_MS            3000
#define MIN_SATS             4           // report: sats >= 4
#define MAX_HDOP             2.0         // report: HDOP < 2.0

// ---------------- pin map (report section 6.2) ----------------
#define GPS_RX_PIN   20   // NEO-6M TX  -> GPIO20
#define GPS_TX_PIN   21   // NEO-6M RX  <- GPIO21
#define LORA_SCK      6
#define LORA_MISO     2
#define LORA_MOSI     7
#define LORA_CS      10
#define LORA_RST      3
#define LORA_DIO0    -1   // not wired; we poll with parsePacket()
#define LED_PIN       4   // anode via 220 ohm

HardwareSerial gpsSerial(1);
TinyGPSPlus gps;
uint16_t seqNo = 0;
bool fixAnnounced = false;
bool sentOnce = false;
uint32_t lastSend = 0;
uint32_t lastStatus = 0;

void feedGps(uint32_t ms) {
  uint32_t start = millis();
  do {
    while (gpsSerial.available()) gps.encode(gpsSerial.read());
  } while (millis() - start < ms);
}

bool hasGoodFix() {
  return gps.location.isValid() && gps.location.age() < 2000 &&
         gps.satellites.isValid() && gps.satellites.value() >= MIN_SATS &&
         gps.hdop.isValid() && gps.hdop.hdop() < MAX_HDOP;
}

String buildPacket() {
  char buf[112];
#if USE_SEQ_TTL
  snprintf(buf, sizeof(buf), "ID:%s;LAT:%.6f;LON:%.6f;SOS:1;SEQ:%u;TTL:%d",
           DEVICE_ID, gps.location.lat(), gps.location.lng(), (unsigned)seqNo, TTL_START);
#else
  snprintf(buf, sizeof(buf), "ID:%s;LAT:%.6f;LON:%.6f;SOS:1",
           DEVICE_ID, gps.location.lat(), gps.location.lng());
#endif
  return String(buf);
}

bool waitForAck() {
  String expect = String("ACK:") + DEVICE_ID;
  uint32_t t0 = millis();
  LoRa.receive();
  while (millis() - t0 < ACK_WINDOW_MS) {
    int n = LoRa.parsePacket();
    if (n > 0) {
      String msg;
      while (LoRa.available()) msg += (char)LoRa.read();
      if (msg.startsWith(expect)) return true;   // ignore relayed copies of our own SOS
    }
    while (gpsSerial.available()) gps.encode(gpsSerial.read());
  }
  return false;
}

bool sendSos() {
  for (int attempt = 1; attempt <= MAX_RETRIES; attempt++) {
    seqNo++;
    String pkt = buildPacket();
    LoRa.beginPacket();
    LoRa.print(pkt);
    LoRa.endPacket();                    // blocking until TX done
    Serial.print("TX #"); Serial.print(attempt); Serial.print(": "); Serial.println(pkt);
    if (waitForAck()) {
      Serial.println("ACK received");
      return true;
    }
    Serial.println("no ACK, retrying");
  }
  return false;
}

void ledConfirm() {
  for (int i = 0; i < 3; i++) { digitalWrite(LED_PIN, HIGH); delay(120); digitalWrite(LED_PIN, LOW); delay(120); }
  digitalWrite(LED_PIN, HIGH);
  delay(LED_ON_MS);
  digitalWrite(LED_PIN, LOW);
}

void setup() {
  Serial.begin(115200);
  pinMode(LED_PIN, OUTPUT);
  digitalWrite(LED_PIN, LOW);

  gpsSerial.begin(9600, SERIAL_8N1, GPS_RX_PIN, GPS_TX_PIN);

  SPI.begin(LORA_SCK, LORA_MISO, LORA_MOSI, LORA_CS);
  LoRa.setPins(LORA_CS, LORA_RST, LORA_DIO0);
  if (!LoRa.begin(LORA_FREQ)) {
    Serial.println("LoRa init failed - check wiring");
    while (true) { digitalWrite(LED_PIN, !digitalRead(LED_PIN)); delay(150); }
  }
  LoRa.setSpreadingFactor(LORA_SF);
  LoRa.setSignalBandwidth(LORA_BW);
  LoRa.setCodingRate4(LORA_CR_DENOM);
  LoRa.enableCrc();
  Serial.println("Guardian Key transmitter ready, waiting for GPS fix...");
}

void loop() {
  feedGps(100);

  if (!hasGoodFix()) {
    fixAnnounced = false;
    if (millis() - lastStatus > 2000) {
      lastStatus = millis();
      Serial.print("Searching... sats="); Serial.println(gps.satellites.isValid() ? gps.satellites.value() : 0);
    }
    return;
  }
  if (!fixAnnounced) { Serial.println("GPS lock acquired"); fixAnnounced = true; }

  if (!sentOnce || millis() - lastSend >= RESEND_INTERVAL_MS) {
    bool ok = sendSos();
    sentOnce = true;
    lastSend = millis();
    if (ok) ledConfirm();
  }
}
