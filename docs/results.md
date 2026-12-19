# Results and discussion

![Results](../diagrams/09-results-infographic.svg)

## What the report measured

Tests were done outdoors in an open environment (report ch. 7).

| Metric | Result |
|---|---|
| GPS lock | 10–15 s under open sky |
| GPS accuracy | about ±5 m |
| Direct SOS delivery | 2–3 s, receiver showed ID, latitude and longitude without corruption |
| Point-to-point range | about 200 m (buildings, partial obstruction) |
| ACK → LED | 1–2 s after the receiver sent the ACK |
| Packet loss | none significant over repeated transmissions |

Receiver serial output from the test:

![Receiver serial monitor](../images/photos/receiver-serial-monitor-output.png)

The coordinates drift only in the last decimal places between lines, which is the expected GPS jitter of a
stationary receiver.

## Interpretation

- **The core loop works**: fix → packet → LoRa → decode → ACK → LED is demonstrated end to end.
- **200 m is an obstructed-environment result.** The 1–1.3 km per-hop figure is the radio's open-terrain
  design range and has not been measured by this project. Antenna quality (a small spring antenna),
  nearby metal, the LiPo and the enclosure all cost range. An open-field test with line of sight is the
  most valuable next experiment.
- **Multi-hop is designed, not yet measured.** The +5–6 s per hop figure and the mesh topology are design
  values. A trial with at least two relays would turn them into results.
- **Latency is mostly software.** Radio time on air is about 0.1 s (see [protocol.md](protocol.md)); the
  rest of the 2–3 s is firmware delay.
- **GPS timing caveat.** The appendix lists a typical NEO-6M cold start of about 27 s. A 10–15 s fix is
  consistent with a warm or hot start (the module has a backup battery). After long storage a cold start
  can take longer. Worth stating if the device is described as ready within 15 s.
- **Accuracy figures differ.** The report quotes ±5 m in results and ±2.5 m CEP from the module datasheet.
  Use "about ±5 m measured under open sky" in your own descriptions.

## Comparison with GSM-based devices

The report's comparison table (GSM-side values are from the report, not independent measurements):

| Metric | Guardian Key | GSM-based |
|---|---|---|
| Network dependency | None | Cellular required |
| Transmission time | 2–3 s direct | 3–10 s |
| GPS lock time | 10–15 s | 10–30 s |
| GPS accuracy | ±5 m | ±5–15 m |
| Range | 1–1.3 km per hop (design) | Tower coverage |
| Rural use | Full function by design | Non-functional without coverage |
| User confirmation | LED on ACK | App notification |

## Limitations

- Only point-to-point operation was validated; no multi-hop trial.
- No measured battery life or current profile.
- Packets are unencrypted ASCII, so location can be read by anyone with a 433 MHz LoRa receiver
  using the same settings (AES encryption is listed as future work).
- No authentication: anyone can send a fake SOS or ACK on the same settings.
- Half-duplex radio and simple random back-off will not scale to dense deployments without a better
  channel-access scheme.
- The trigger is "powered on and fixed". There is no separate SOS button, so accidental activation is
  possible and a user cannot stop an alert without switching off.
- A single fixed receiver is a single point of failure for the whole network.

## Suggested next experiments

1. Line-of-sight range test at 100 m steps, logging RSSI and SNR (the receiver already prints both).
2. Two-relay trial over several hundred metres to measure real per-hop latency and loss.
3. Current measurement in each state (searching, transmitting, idle) and a battery-life number.
4. Cold-start vs warm-start GPS timing.
5. Effect of enclosure and body proximity on range.
