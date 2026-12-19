# Literature review

Summary of the related work reviewed in the report (ch. 2) and the gap Guardian Key targets.

| # | Work | Approach | Limitation for remote areas |
|---|---|---|---|
| 1 | Shenoy et al., *A Holistic Framework for Crime Prevention, Response, and Analysis With Emphasis on Women Safety Using Technology and Societal Participation*, IEEE Access, 2021 | Mobile apps, GPS tracking and cloud alerts linked to law-enforcement data | Depends on cellular and cloud; fails with no coverage |
| 2 | Gupta et al., *Women's Safety Device Based on Internet of Things*, IEEE conf., 2021 | Wearable with GPS + GSM + cloud; SOS SMS on button press | Needs GSM and often a smartphone |
| 3 | Hyndavi et al., *Smart Wearable Device for Women Safety Using IoT*, IEEE conf., 2020 | Accelerometer gesture detection + GPS + GSM alert | Needs GSM; fails silently without network |
| 4 | Lavric and Popa, *Internet of Things and LoRa Low-Power Wide-Area Networks: A Survey*, 2020 | LoRa/LoRaWAN overview, ranges up to about 15 km rural | Star topology with gateways; mesh for emergency use not covered |
| 5 | Augustin et al., *A Study of LoRa: Long Range & Low Power Networks for the Internet of Things*, Sensors (MDPI), 2016 | Empirical LoRa study: modulation, link budget, range, energy | Point-to-point and star only; no mesh safety application |

## The gap

| Feature | Existing systems | Guardian Key |
|---|---|---|
| Network dependency | GSM / internet required | Fully offline |
| Range | Cellular coverage only | About 1–1.3 km per LoRa hop (design) |
| Mesh | Not implemented | Multi-hop LoRa relays |
| Standalone | Often needs a smartphone | Independent keychain |
| Remote use | Non-functional | Designed for it |
| Acknowledgement | Absent or app-based | LED on the device |
| Power | High (cellular modem) | Low-power LoRa + LiPo |

## Reference hygiene

Before citing the report's reference list in a paper or CV, double-check the years against the
volume/issue numbers. For example IEEE Communications Magazine vol. 55 is 2017 and IEEE Wireless
Communications vol. 23 is 2016, but the list gives 2020 for references [5] and [6]. The full list is
in the [report](Guardian-Key-Mini-Project-Report.pdf).
