# Firmware

Source: [`firmware/`](../firmware). Flowcharts:

![Firmware flowcharts](../diagrams/06-firmware-flowcharts.svg)

## Transmitter algorithm (report §6.4)

1. **Initialise** UART (9600) for the GPS, SPI and LoRa at 433 MHz, LED output low.
2. **GPS lock phase**: parse NMEA continuously. A fix is accepted when HDOP < 2.0 and satellites ≥ 4.
   Otherwise keep monitoring.
3. **Packet formation**: read latitude/longitude, validate, build `ID:…;LAT:…;LON:…;SOS:1`.
4. **LoRa transmission**: send the packet.
5. **ACK reception**: listen for 3 s. Valid ACK → LED on. No ACK → retry.
6. **Reset** to monitoring, ready for the next cycle.

## Modules

| Module | Responsibility |
|---|---|
| GPS acquisition | TinyGPS++ over UART @ 9600; exposes fix validity and coordinates |
| LoRa communication | Arduino LoRa library; 433 MHz, SF7, BW 125 kHz; separate send and receive paths |
| SOS packet formation | Builds the ASCII payload from the latest valid fix |
| ACK + LED feedback | Receive window after each send; LED on valid ACK |
| Receiver processing | Parse fields, print lat/lon and Maps link, build and send ACK |
| Relay | Re-transmit after random back-off; duplicate cache and TTL in this repo's version |

## Choices in this repo that go beyond the report

| Addition | Reason |
|---|---|
| `SEQ` and `TTL` fields (switchable with `USE_SEQ_TTL`) | Without them, two relays that hear each other would pass one packet back and forth indefinitely |
| Duplicate cache in the relay | Stops loops and suppresses the same packet arriving over several paths |
| Duplicate filter in the receiver | One ACK per delivery instead of an ACK storm |
| Periodic re-send (`RESEND_INTERVAL_MS`) | Responders see updated coordinates if the user is moving |
| New `SEQ` on every retry | A retry is not mistaken for a duplicate by relays |

## Tuning for multi-hop links

The report's 3 s ACK window works for direct links. With relays the round trip is much longer: one relay
adds about 5–6 s each way in the report's latency model, so the ACK can arrive after about 12–15 s.

```
ACK_WINDOW_MS  ≈  2 × (2–3 s + 5–6 s × relays) + margin
```

If the window is too short the transmitter retries, and each retry floods the mesh with another packet.
For a mesh deployment, raise `ACK_WINDOW_MS` and reduce `MAX_RETRIES`.

## Build and flash

See [`firmware/README.md`](../firmware/README.md). Remember to set a unique `DEVICE_ID` per keychain and to
use identical radio parameters (frequency, SF, bandwidth, coding rate, sync word) on every node.

## Testing checklist

- [ ] Receiver prints `Guardian Key receiver listening…`
- [ ] Transmitter prints `GPS lock acquired` outdoors within about 15 s (warm start) or about 30 s (cold start)
- [ ] Receiver shows `Received GPS:` and a Maps link that opens at the right spot
- [ ] Transmitter prints `ACK received` and the LED lights
- [ ] Power off the receiver, confirm the transmitter retries and does not light the LED
- [ ] Add a relay between two boards that cannot hear each other, confirm delivery
