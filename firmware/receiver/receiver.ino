/*
 * Guardian Key - Receiver (monitoring station)
 * Board : ESP32 Dev module (see docs/hardware.md note about the XIAO ESP32-C3 screenshot)
 * Radio : RA-01 (SX1278) LoRa, 433 MHz, SPI (standard VSPI pins)
 * Output: USB serial @ 115200 baud
 *
 * Listens for SOS packets, prints the location and a Google Maps link, and
 * answers with an ACK so the keychain LED can confirm delivery.
 *
 * Libraries: "LoRa" by Sandeep Mistry
 */
#include <SPI.h>
#include <LoRa.h>

#define LORA_FREQ       433E6
#define LORA_SF         7
#define LORA_BW         125E3
#define LORA_CR_DENOM   5
#define ACK_TTL         3
#define DUPLICATE_MS    5000        // ignore the same SOS arriving via several paths

// pin map (report section 6.2)
#define LORA_SCK   18
#define LORA_MISO  19
#define LORA_MOSI  23
#define LORA_CS     5
#define LORA_RST    4
#define LORA_DIO0  -1

String lastKey = "";
uint32_t lastKeyTime = 0;

String field(const String &s, const char *key) {
  String k = String(key) + ":";
  int i = s.indexOf(k);
  if (i < 0) return "";
  i += k.length();
  int j = s.indexOf(';', i);
  return (j < 0) ? s.substring(i) : s.substring(i, j);
}

void sendAck(const String &id, const String &seq) {
  String ack = "ACK:" + id;
  if (seq.length()) ack += ";SEQ:" + seq + ";TTL:" + String(ACK_TTL);
  delay(60);                       // let the sender switch to receive mode
  LoRa.beginPacket();
  LoRa.print(ack);
  LoRa.endPacket();
  LoRa.receive();
  Serial.println("ACK sent: " + ack);
}

void setup() {
  Serial.begin(115200);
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
  Serial.println("Guardian Key receiver listening on 433 MHz...");
}

void loop() {
  int n = LoRa.parsePacket();
  if (n <= 0) return;

  String msg;
  while (LoRa.available()) msg += (char)LoRa.read();
  if (msg.startsWith("ACK:")) return;                 // heard a relayed ACK, not for us

  String id  = field(msg, "ID");
  String lat = field(msg, "LAT");
  String lon = field(msg, "LON");
  String sos = field(msg, "SOS");
  String seq = field(msg, "SEQ");
  if (!id.length() || !lat.length() || !lon.length() || sos != "1") {
    Serial.println("Ignored malformed packet: " + msg);
    return;
  }

  String key = id + "#" + seq;
  bool duplicate = (key == lastKey) && (millis() - lastKeyTime < DUPLICATE_MS);
  lastKey = key; lastKeyTime = millis();
  if (duplicate) return;

  Serial.println("Device: " + id + "  RSSI: " + String(LoRa.packetRssi()) + " dBm  SNR: " + String(LoRa.packetSnr()) + " dB");
  Serial.println("Received GPS: " + lat + "," + lon);
  Serial.println("Google Maps: https://www.google.com/maps?q=" + lat + "," + lon);
  Serial.println("----------------------");
  sendAck(id, seq);
}
