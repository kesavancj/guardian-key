# Firmware

Three Arduino sketches, one per node type.

| Sketch | Board | Role |
|---|---|---|
| `transmitter/transmitter.ino` | ESP32-C3 Super Mini | Keychain: GPS fix → SOS packet → wait for ACK → LED |
| `receiver/receiver.ino` | ESP32 Dev module | Monitoring station: parse SOS, print location + Maps link, send ACK |
| `relay/relay.ino` | ESP32 Dev module | Store-and-forward relay with duplicate suppression and TTL |

> **Provenance:** these sketches are a clean reference implementation written from the behaviour
> described in the project report (chapters 5–6). They were syntax-checked against stub headers but
> **not run on hardware**. Compare with your original lab code and test on the real boards.

## Setup (Arduino IDE)

1. Install the **esp32** board package (Espressif) via Boards Manager.
2. Install libraries (Library Manager): **LoRa** (Sandeep Mistry) and **TinyGPSPlus** (Mikal Hart).
3. Transmitter: select *ESP32C3 Dev Module*, enable **USB CDC On Boot** so `Serial` works over USB-C.
4. Receiver/relay: select *ESP32 Dev Module*.
5. Set a unique `DEVICE_ID` in each transmitter before flashing.
6. Open the Serial Monitor at **115200 baud**.

## Radio settings (must match on every node)

| Parameter | Value |
|---|---|
| Frequency | 433 MHz |
| Spreading factor | 7 |
| Bandwidth | 125 kHz |
| Coding rate | 4/5 |
| CRC | enabled |
| Sync word | library default (0x12) |

Check your country's rules for the 433 MHz band (permitted power and duty cycle) before field deployment.

## Design notes

- **DIO0 is not wired** (the report's pin list has no DIO0), so all nodes poll with `LoRa.parsePacket()`.
- **Packet format** is the report's `ID:…;LAT:…;LON:…;SOS:1`, plus optional `SEQ` and `TTL` fields
  (`USE_SEQ_TTL`). See [`../docs/protocol.md`](../docs/protocol.md).
- The transmitter re-sends every `RESEND_INTERVAL_MS` (30 s) after the first delivery so responders
  see location updates; set it very large for a strict "send once" behaviour.
- GPS validity follows the report: HDOP < 2.0 and ≥ 4 satellites.
