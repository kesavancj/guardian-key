# Guardian Key

**An offline, LoRa-mesh SOS keychain that sends your GPS location when there is no mobile network and no internet.**

![Guardian Key system overview](diagrams/01-system-overview.svg)

Guardian Key is a pocket-sized emergency transmitter for women and children in rural and remote areas
where GSM-based safety devices and phone apps simply do not work. Slide the switch on, the device gets a
GPS fix, packs its coordinates into a small LoRa packet and sends it, directly or through relay nodes, to
a monitoring station. The station prints the location with a Google Maps link and sends an acknowledgement
back, so the LED on the keychain tells the user that the SOS was received.

> Mini-project, B.E. Electronics and Communication Engineering, K.L.N. College of Engineering (May 2025).
> Accepted for oral presentation at **INNOVATE 2026**, the International Conference on AI-Driven Intelligent
> Systems and Sustainable Engineering Technologies.

---

## Contents

- [Why it exists](#why-it-exists)
- [How it works](#how-it-works)
- [Hardware](#hardware)
- [Wiring](#wiring)
- [Firmware](#firmware)
- [Results and honest limits](#results-and-honest-limits)
- [Repository layout](#repository-layout)
- [Getting started](#getting-started)
- [Roadmap](#roadmap)
- [Team and credits](#team-and-credits)

## Why it exists

Most personal-safety products (SMS panic buttons, GSM wearables, smartphone apps) depend on a cell tower or
internet link. In forests, hills and villages with weak coverage they fail **silently**: the user presses
the button, believes help is coming, and nothing was sent. Guardian Key removes the dependency on
infrastructure altogether.

| | Typical GSM / app-based device | Guardian Key |
|---|---|---|
| Needs cellular or internet | Yes | **No** |
| Needs a smartphone | Often | **No** |
| Works in remote areas | No | **Yes (by design)** |
| Mesh relaying | No | **Yes (relay nodes)** |
| Delivery confirmation on the device | Rare / app-based | **LED on ACK** |
| Power | Cellular modem (high) | Low-power LoRa + LiPo |

## How it works

1. **Power on.** The slide switch connects the 3.7 V LiPo to the ESP32-C3 Super Mini.
2. **Get a fix.** The NEO-6M GPS streams NMEA sentences over UART. The firmware waits for a valid fix
   (HDOP < 2.0 and at least 4 satellites). In testing this took **10–15 s** under open sky.
3. **Build the packet.** `ID:GK01;LAT:9.541572;LON:78.595024;SOS:1`, plain ASCII, about 40 bytes.
4. **Transmit.** The RA-01 (SX1278) sends it on 433 MHz LoRa (SF7, 125 kHz). Direct delivery took **2–3 s**.
5. **Relay (optional).** Relay nodes (ESP32 + RA-01) re-transmit the packet after a random back-off;
   the design budget is about **+5–6 s per hop** and **1–1.3 km per hop**.
6. **Receive.** The monitoring station decodes the packet and prints the coordinates and a Maps link.
7. **Acknowledge.** The receiver sends `ACK:GK01`; when it reaches the keychain, the **LED lights up**.

![Block diagram](diagrams/02-block-diagram.svg)

Deeper dives: [architecture](docs/architecture.md) · [protocol](docs/protocol.md) · [firmware](docs/firmware.md).

## Hardware

| Part | Role | Interface |
|---|---|---|
| ESP32-C3 Super Mini | Transmitter MCU (22.5 × 18 mm, RISC-V 160 MHz) | UART + SPI |
| u-blox NEO-6M | GPS receiver, ±5 m typical, NMEA @ 9600 baud | UART |
| AI-Thinker RA-01 (SX1278) | 433 MHz LoRa transceiver, up to +20 dBm | SPI |
| TP4056 module | Li-ion/LiPo charger with protection | USB |
| 3.7 V 300 mAh LiPo | Portable power | — |
| Slide switch + LED + 220 Ω | Power control and ACK indicator | GPIO4 |
| ESP32 Dev module + RA-01 | Receiver and relay nodes | SPI + USB serial |

Full bill of materials, pin tables and assembly notes: [docs/hardware.md](docs/hardware.md).

| Transmitter prototype | Receiver prototype |
|:---:|:---:|
| <img src="images/photos/transmitter-prototype.png" width="320" alt="Transmitter prototype on perfboard"> | <img src="images/photos/receiver-prototype.png" width="320" alt="Receiver prototype on perfboard"> |

## Wiring

![Transmitter wiring](diagrams/04-transmitter-wiring.svg)

![Receiver wiring](diagrams/05-receiver-wiring.svg)

![Power path](diagrams/03-power-path.svg)

## Firmware

Arduino sketches in [`firmware/`](firmware): `transmitter`, `receiver`, and `relay`.
Libraries: **LoRa** (Sandeep Mistry) and **TinyGPSPlus** (Mikal Hart). See
[firmware/README.md](firmware/README.md) for setup and radio settings.

![Firmware flowcharts](diagrams/06-firmware-flowcharts.svg)

Receiver output while testing (serial monitor, 115200 baud):

![Receiver serial monitor](images/photos/receiver-serial-monitor-output.png)

## Results and honest limits

![Results](diagrams/09-results-infographic.svg)

What was **measured in the report**: GPS lock in 10–15 s, ±5 m accuracy, direct SOS delivery in 2–3 s,
ACK-to-LED in 1–2 s, no significant packet loss, and a point-to-point range of **about 200 m** in an
obstructed environment (buildings, partial blockage).

What is **design intent, not yet field-validated**: the 1–1.3 km per-hop range (open terrain), the
multi-hop latency (+5–6 s per hop), and battery life. Mesh behaviour is demonstrated by firmware design,
not by a measured multi-node trial. The [mesh and latency figure](diagrams/07-mesh-topology-latency.svg)
is an estimate built from the report's numbers.

Full discussion: [docs/results.md](docs/results.md).

## Repository layout

```
guardian-key/
├── README.md
├── LICENSE
├── diagrams/            SVG diagrams: overview, block, power, wiring, flowcharts, mesh, packet, results
├── images/
│   ├── photos/          real prototype photos and serial-monitor screenshot
│   └── components/      module photos (ESP32-C3, NEO-6M, RA-01, TP4056, LiPo)
├── firmware/
│   ├── transmitter/     keychain sketch
│   ├── receiver/        monitoring-station sketch
│   └── relay/           mesh relay sketch
├── docs/
│   ├── architecture.md  hardware / software layers and data flow
│   ├── hardware.md      BOM, pin maps, power, assembly notes
│   ├── firmware.md      state machine, algorithm, tuning
│   ├── protocol.md      packet format, ACK, relay rules, time-on-air
│   ├── results.md       measurements, interpretation, limits
│   ├── literature-review.md
│   ├── future-work.md
│   └── Guardian-Key-Mini-Project-Report.pdf
└── tools/
    └── lora_airtime.py  LoRa time-on-air calculator
```

## Getting started

```bash
git clone https://github.com/<your-username>/guardian-key.git
cd guardian-key
python3 tools/lora_airtime.py          # optional: see packet time-on-air
```

1. Build the transmitter and receiver following the [wiring diagrams](#wiring).
2. Install the ESP32 board package plus the **LoRa** and **TinyGPSPlus** libraries in the Arduino IDE.
3. Flash `firmware/receiver/receiver.ino` and open the serial monitor at 115200 baud.
4. Flash `firmware/transmitter/transmitter.ino`, take it outdoors, and switch it on.
5. After GPS lock you should see `Received GPS: …` and a Google Maps link on the receiver, and the
   keychain LED should light once the ACK arrives.

## Roadmap

Planned in the report: AES encryption of SOS packets, mesh trials across forests, hills and built-up
areas, a responder app with map view, a vibration motor for tactile feedback, and integration with
emergency-response systems. Extra ideas (physical SOS button, battery-level reporting, duplicate
suppression in the receiver, a custom PCB) are in [docs/future-work.md](docs/future-work.md).

## Team and credits

Project team: **Kesavan C J**, **Kaleeswaran R**, **Keerthivasan R**, Department of ECE,
K.L.N. College of Engineering, Pottapalayam (affiliated to Anna University, Chennai).
Supervisor: **Dr. V. Kejalakshmi**, Professor and Head of Department, ECE.

Sustainable Development Goals addressed: SDG 3, 5, 9, 10, 11, 17.

Released under the [MIT License](LICENSE). The full project report is in
[`docs/`](docs/Guardian-Key-Mini-Project-Report.pdf).
