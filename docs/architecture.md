# Architecture

Guardian Key is organised in four layers (report §3.3). The same layers apply to the transmitter,
relays and receiver, with different parts filling each one.

![Block diagram](../diagrams/02-block-diagram.svg)

| Layer | Transmitter | Receiver | Purpose |
|---|---|---|---|
| **Sensing** | NEO-6M GPS (UART, NMEA), slide switch | RA-01 receive path | Get location and the user's "on" action |
| **Processing** | ESP32-C3 Super Mini | ESP32 Dev module | Parse GPS, build packets, run ACK logic |
| **Communication** | RA-01 (SX1278), 433 MHz LoRa, CSS modulation | RA-01 | Long-range, low-power radio link and relay |
| **Interface** | Status LED (ACK) | USB-serial monitor: ID, lat, lon, Maps link | Feedback to user and to responders |

## Data flow

1. Slide switch closes, power reaches the ESP32-C3 and the 3.3 V modules.
2. The MCU initialises UART (GPS, 9600 baud), SPI + LoRa (433 MHz, SF7, 125 kHz) and the LED pin.
3. TinyGPS++ parses NMEA until HDOP < 2.0 and ≥ 4 satellites are reported.
4. The MCU formats `ID;LAT;LON;SOS` and transmits.
5. Zero or more relays receive and re-transmit (random back-off, duplicate suppression, TTL).
6. The receiver parses, prints and answers with `ACK:<id>`.
7. The ACK travels back; the transmitter lights the LED.

## Why these choices

- **LoRa (CSS modulation)** gives long range at low power and is robust against interference and multipath.
  The SF7 / 125 kHz setting favours speed and short airtime over maximum range.
- **433 MHz** antennas are simple (the RA-01 spring antenna), and sub-GHz penetrates obstacles better
  than 2.4 GHz. Verify the legal limits for your region.
- **ESP32-C3 Super Mini** is tiny (22.5 × 18 mm), has UART and SPI, and is cheap, which suits a keychain.
- **Mesh relays** extend coverage by adding nodes, with no change to transmitter or receiver firmware.
- **ACK + LED** closes the loop: the user knows the SOS was delivered, which removes the silent-failure
  problem of GSM devices.

## Mesh behaviour

![Mesh and latency](../diagrams/07-mesh-topology-latency.svg)

The report specifies about 1–1.3 km per hop and +5–6 s per hop. Those are design figures; only
point-to-point operation was measured (about 200 m, obstructed). See [results.md](results.md).

Radio is half-duplex: a node that is transmitting cannot hear. Random back-off in the relay and a
dedicated ACK window in the transmitter reduce collisions, but dense deployments would need a proper
channel-access scheme (see [future-work.md](future-work.md)).
