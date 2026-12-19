#!/usr/bin/env python3
"""LoRa time-on-air calculator (Semtech AN1200.13 formula).

Defaults match Guardian Key: SF7, 125 kHz, CR 4/5, 8-symbol preamble,
explicit header, CRC on.

    python tools/lora_airtime.py                 # the three Guardian Key packets
    python tools/lora_airtime.py --bytes 54      # custom payload size
    python tools/lora_airtime.py --sf 9 --bytes 54
"""
import argparse
import math


def time_on_air_ms(payload_bytes, sf=7, bw_hz=125_000, cr=1, preamble=8,
                   explicit_header=True, crc=True, low_dr_opt=None):
    """cr: 1..4 meaning coding rate 4/5 .. 4/8."""
    if low_dr_opt is None:  # mandated when symbol time > 16 ms
        low_dr_opt = (2 ** sf) / bw_hz > 0.016
    t_sym = (2 ** sf) / bw_hz
    h = 0 if explicit_header else 1
    de = 1 if low_dr_opt else 0
    num = 8 * payload_bytes - 4 * sf + 28 + 16 * (1 if crc else 0) - 20 * h
    n_payload = 8 + max(math.ceil(num / (4 * (sf - 2 * de))) * (cr + 4), 0)
    return (preamble + 4.25 + n_payload) * t_sym * 1000


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--bytes", type=int, help="payload size in bytes")
    ap.add_argument("--sf", type=int, default=7)
    ap.add_argument("--bw", type=float, default=125_000, help="bandwidth in Hz")
    ap.add_argument("--cr", type=int, default=1, choices=[1, 2, 3, 4])
    a = ap.parse_args()

    samples = [("SOS (report format)", "ID:GK01;LAT:9.541572;LON:78.595024;SOS:1"),
               ("SOS + SEQ/TTL extension", "ID:GK01;LAT:9.541572;LON:78.595024;SOS:1;SEQ:123;TTL:3"),
               ("ACK", "ACK:GK01")]
    if a.bytes:
        samples = [(f"{a.bytes}-byte payload", "x" * a.bytes)]
    print(f"SF{a.sf}  BW {a.bw/1000:.0f} kHz  CR 4/{a.cr+4}")
    for name, s in samples:
        n = len(s)
        t = time_on_air_ms(n, a.sf, a.bw, a.cr)
        print(f"{name:28s} {n:3d} B  ->  {t:7.1f} ms on air")
    print("\nA 1 % duty-cycle limit would allow one 54-byte packet roughly every "
          f"{time_on_air_ms(54, a.sf, a.bw, a.cr)/0.01/1000:.1f} s (illustrative; check your local rules).")


if __name__ == "__main__":
    main()
