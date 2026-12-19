# Future work

## From the report

- AES encryption of SOS packet contents
- Mesh trials across forests, hills and urban environments
- Mobile app for responders with map visualisation
- Vibration motor for tactile acknowledgement alongside the LED
- Integration with emergency-response management systems and law-enforcement databases

## Ideas that follow from this repo's analysis

| Area | Idea | Why |
|---|---|---|
| Trigger | Add a physical SOS button (or long-press) and keep the slide switch for power | Avoids accidental alerts and lets the user start an alert deliberately |
| Power | Deep sleep until the button is pressed, hot-start the GPS from the backup battery | Turns a few hours of runtime into days or weeks of standby |
| Battery telemetry | Add battery voltage to the packet (`BAT:`) | Responders know if a device is about to die |
| Security | AES-128 payload + signed ACKs + nonce | Stops eavesdropping, fake SOS and fake ACKs |
| Reliability | Listen-before-talk (channel activity detection) and slotted retries | Fewer collisions in dense meshes |
| Range | Better antenna (quarter-wave), SF9–SF10 for long links | Trade airtime for range when no relay is nearby |
| Network | Multiple gateways, MQTT/Wi-Fi bridge from receiver to a dashboard | Removes the single receiver as a point of failure |
| Visualisation | Web dashboard with live map, device list and history | Faster response than reading a serial monitor |
| Hardware | Custom PCB, enclosure, USB-C charging in a keychain form factor | Moves from prototype to product |
| Validation | Open-field range test, multi-hop trial, power profile | Turns design figures into measurements |
