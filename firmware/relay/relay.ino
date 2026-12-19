/*
 * Guardian Key - Relay node (store-and-forward)
 * Board : ESP32 Dev module + RA-01, same wiring as the receiver.
 *
 * The report describes a relay that re-transmits every packet unchanged after a
 * small random delay. On its own that makes packets bounce between relays
 * forever, so this version adds two cheap safeguards:
 *   1. duplicate suppression (a short cache of recently seen packets)
 *   2. a TTL (hop limit) carried in the packet, decremented at every relay
 * Packets without a TTL field are still forwarded once, guarded by the cache.
 *
 * Libraries: "LoRa" by Sandeep Mistry
 */
#include <SPI.h>
#include <LoRa.h>

#define LORA_FREQ       433E6
#define LORA_SF         7
#define LORA_BW         125E3
#define LORA_CR_DENOM   5
#define RELAY_MIN_DELAY 200        // ms, random back-off to avoid collisions
#define RELAY_MAX_DELAY 800
#define DEDUPE_MS       20000UL
#define CACHE_SIZE      16

#define LORA_SCK   18
#define LORA_MISO  19
#define LORA_MOSI  23
#define LORA_CS     5
#define LORA_RST    4
#define LORA_DIO0  -1

struct Seen { uint32_t hash; uint32_t t; };
Seen cache[CACHE_SIZE];
uint8_t cacheHead = 0;

uint32_t djb2(const String &s) {
  uint32_t h = 5381;
  for (size_t i = 0; i < s.length(); i++) h = ((h << 5) + h) + (uint8_t)s[i];
  return h;
}

bool seenRecently(uint32_t h) {
  for (int i = 0; i < CACHE_SIZE; i++)
    if (cache[i].hash == h && cache[i].t && millis() - cache[i].t < DEDUPE_MS) return true;
  return false;
}

void remember(uint32_t h) {
  cache[cacheHead] = { h, (uint32_t)(millis() | 1) };   // |1 keeps t non-zero
  cacheHead = (cacheHead + 1) % CACHE_SIZE;
}

void setup() {
  Serial.begin(115200);
  randomSeed(micros());
  SPI.begin(LORA_SCK, LORA_MISO, LORA_MOSI, LORA_CS);
  LoRa.setPins(LORA_CS, LORA_RST, LORA_DIO0);
  if (!LoRa.begin(LORA_FREQ)) {
    Serial.println("LoRa init failed - check wiring");
    while (true) delay(1000);
  }
  LoRa.setSpreadingFactor(LORA_SF);
  LoRa.setSignalBandwidth(LORA_BW);
  LoRa.setCodingRate4(LORA_CR_DENOM);
  LoRa.enableCrc();
  LoRa.receive();
  Serial.println("Guardian Key relay ready");
}

void loop() {
  int n = LoRa.parsePacket();
  if (n <= 0) return;

  String msg;
  while (LoRa.available()) msg += (char)LoRa.read();

  // key = payload without the TTL field, so the same packet seen at a different TTL still matches
  String key = msg;
  int t = key.indexOf(";TTL:");
  if (t >= 0) key = key.substring(0, t);
  uint32_t h = djb2(key);
  if (seenRecently(h)) return;
  remember(h);

  if (t >= 0) {
    int ttl = msg.substring(t + 5).toInt();
    if (ttl <= 0) return;                                // hop limit reached
    msg = key + ";TTL:" + String(ttl - 1);
  }

  delay(random(RELAY_MIN_DELAY, RELAY_MAX_DELAY));
  LoRa.beginPacket();
  LoRa.print(msg);
  LoRa.endPacket();
  LoRa.receive();
  Serial.println("Relayed: " + msg);
}
