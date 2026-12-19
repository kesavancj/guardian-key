# Hardware

## Bill of materials

| # | Part | Qty (TX / RX / relay) | Notes |
|---|---|---|---|
| 1 | ESP32-C3 Super Mini | 1 / 0 / 0 | Single-core RISC-V up to 160 MHz, 400 KB SRAM, 4 MB flash, 22 GPIO, USB-C, 22.52 × 18 mm |
| 2 | ESP32 Dev module | 0 / 1 / 1 each | Receiver and relay MCU |
| 3 | u-blox NEO-6M GPS module | 1 / 0 / 0 | 50 channels, UART 9600, NMEA 0183; cold start about 27 s typical, hot start about 1 s |
| 4 | AI-Thinker RA-01 (SX1278) | 1 / 1 / 1 each | 433 MHz, SF6–SF12, up to +20 dBm, SPI, 3.3 V |
| 5 | TP4056 charger module | 1 / 0 / 0 | CC/CV single-cell Li-ion/LiPo charger with protection |
| 6 | 3.7 V 300 mAh LiPo | 1 / 0 / 0 | Keychain power |
| 7 | Slide switch | 1 / 0 / 0 | Single-action power control |
| 8 | LED + 220 Ω resistor | 1 / 0 / 0 | ACK indicator on GPIO4 |
| 9 | Perfboard / housing | 1 / 1 / 1 | Prototype was built on perfboard (see photos) |

![ESP32-C3 Super Mini](../images/components/esp32-c3-super-mini.png)
![NEO-6M](../images/components/neo-6m-gps.png)
![RA-01](../images/components/ra-01-lora-sx1278.png)
![TP4056](../images/components/tp4056-charger.png)
![LiPo](../images/components/lipo-3v7-300mah.png)

## Pin maps (report §6.2)

**Transmitter (ESP32-C3 Super Mini)**

| Signal | Pin | Peripheral |
|---|---|---|
| GPS TX → | GPIO20 (RX) | NEO-6M |
| GPS RX ← | GPIO21 (TX) | NEO-6M |
| SCK | GPIO6 | RA-01 |
| MISO | GPIO2 | RA-01 |
| MOSI | GPIO7 | RA-01 |
| CS / NSS | GPIO10 | RA-01 |
| RST | GPIO3 | RA-01 |
| LED | GPIO4 (via 220 Ω) | Status LED |

**Receiver / relay (ESP32 Dev module)**

| Signal | Pin |
|---|---|
| SCK | GPIO18 |
| MISO | GPIO19 |
| MOSI | GPIO23 |
| CS / NSS | GPIO5 |
| RST | GPIO4 |

DIO0 is not in the report's pin list. The firmware therefore polls with `LoRa.parsePacket()`.
Wire DIO0 if you later switch to interrupt-driven receive.

![Transmitter wiring](../diagrams/04-transmitter-wiring.svg)
![Receiver wiring](../diagrams/05-receiver-wiring.svg)

## Power

![Power path](../diagrams/03-power-path.svg)

The report places the slide switch on the battery positive rail and runs all 3.3 V modules from the
ESP32-C3's regulated 3.3 V output. The exact entry pin (5V/VIN) is not stated; the diagram assumes it.

Rough runtime estimate, **not measured**: ESP32-C3 about 25 mA + NEO-6M about 45 mA + RA-01 idle about 2 mA
gives about 70 mA while waiting for a fix, so 300 mAh lasts about 3–4 hours of continuous operation. LoRa
bursts add roughly 100 mA for about 0.1 s each. Measure with a USB power meter or a current-sense
resistor before quoting battery life; an SOS device that sleeps until needed would last much longer.

## Assembly notes

- Keep the RA-01 antenna clear of the GPS patch antenna and the LiPo; metal and batteries detune the
  433 MHz spring antenna and reduce range.
- Give the GPS module sky view. An enclosure that blocks the patch antenna costs fix time and accuracy.
- GPIO2 is a boot-strapping pin on the ESP32-C3. The RA-01 MISO line is high-Z while CS is high, so boot is
  normally unaffected; if flashing is flaky, check this first.
- Put a decoupling capacitor (10–100 µF) near the RA-01 supply pins. LoRa transmit bursts pull
  about 100 mA and can brown out a weak 3.3 V rail.
- Target size from the report: under 50 g and no larger than 80 × 40 × 20 mm.

## Open item: receiver board

The report text says the receiver is an **ESP32 Dev module** with the VSPI pin map above, but the
serial-monitor screenshot (Fig 7.1) shows the Arduino IDE board profile **XIAO_ESP32C3**. If the receiver
was actually built on the XIAO board, update the receiver pin map and `firmware/receiver/receiver.ino`
before publishing, so the repo matches the hardware you really built.
