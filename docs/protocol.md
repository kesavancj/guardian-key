# Radio protocol

![Packet format](../diagrams/08-packet-format.svg)

## Radio parameters

| Parameter | Value | Source |
|---|---|---|
| Band | 433 MHz | report §5.3, §6.1 |
| Modulation | LoRa chirp spread spectrum | RA-01 / SX1278 |
| Spreading factor | 7 | report §6.1 |
| Bandwidth | 125 kHz | report §6.1 |
| Coding rate | 4/5 | library default, assumed |
| CRC | on | recommended; enabled in the firmware |
| Max output power | +20 dBm | RA-01 datasheet figure in the report |

## Messages

**SOS** (transmitter → network → receiver), ASCII, fields separated by `;`:

```
ID:GK01;LAT:9.541572;LON:78.595024;SOS:1
ID:GK01;LAT:9.541572;LON:78.595024;SOS:1;SEQ:123;TTL:3     (with relay-safe extension)
```

| Field | Meaning |
|---|---|
| `ID` | unique device ID per keychain |
| `LAT`, `LON` | decimal degrees from the GPS fix (6 decimals is about 0.1 m resolution) |
| `SOS` | emergency flag, `1` while active |
| `SEQ` | optional, increments on every transmission |
| `TTL` | optional hop limit, decremented by each relay, packet dropped at 0 |

**ACK** (receiver → network → transmitter):

```
ACK:GK01
ACK:GK01;SEQ:123;TTL:3
```

Note: the report's flow diagram sketches the packet as `"SOS | LAT | LON"`, while the module description
(§6.1) gives `ID:[id];LAT:[lat];LON:[lon];SOS:1`. This repo follows the module description because it
includes the device ID.

## Relay rules

1. Receive any packet.
2. Build a key from the payload without the `TTL` field. If seen within the last 20 s, drop it.
3. Remember the key.
4. If a `TTL` field exists: drop at 0, otherwise decrement.
5. Wait a random back-off (200–800 ms in this repo) to avoid colliding with other relays.
6. Re-transmit on the same channel.

The report describes a relay that re-transmits unchanged. Steps 2–4 are the additions that make a
flooding mesh safe against loops.

## Time on air

Computed with Semtech's LoRa formula for SF7, 125 kHz, CR 4/5, 8-symbol preamble, explicit header, CRC on:

| Packet | Size | Time on air |
|---|---|---|
| SOS (report format) | 40 B | about 82 ms |
| SOS + SEQ/TTL | 54 B | about 103 ms |
| ACK | 8 B | about 36 ms |

Reproduce with `python3 tools/lora_airtime.py`.

**What this means:** the radio itself is on air for about 0.1 s, but the report measures 2–3 s for direct
delivery and about 5–6 s per extra hop. The difference is firmware overhead: GPS read, receive windows,
delays and serial printing. That is good news for tuning, because the latency budget is mostly software
and can be tightened without changing the radio settings.

## Regulatory note

License-free use of 433 MHz depends on the country: permitted power, duty cycle and antenna rules differ.
Check the rules where you deploy (in India, also look at the allowed sub-GHz bands and power limits) before
putting relays in the field at +20 dBm.
