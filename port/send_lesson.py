#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Send a validated lesson pack to an FM-1 already running TATER for CoralFlower 8.0.1."""
import argparse
from pathlib import Path
import time
from pack_lesson import IDENT, validate

PREFIX = [0x7d, 0x46, 0x4c, 90]

def number(n):
    return [(n >> (7 * i)) & 127 for i in range(5)]

def pack7(data):
    out = []
    for at in range(0, len(data), 7):
        part = data[at:at + 7]
        out.append(sum((b >> 7) << i for i, b in enumerate(part)))
        out.extend(b & 127 for b in part)
    return out

def install(blob, exchange):
    validate(blob)
    def request(op, data=()):
        reply = exchange(PREFIX + list(b'TCF1') + [op] + list(data))
        if reply[:4] != PREFIX or reply[4] != op or len(reply) != 27:
            raise RuntimeError('unexpected lesson reply')
        if bytes(reply[6:19]) != IDENT + b'\0':
            raise RuntimeError('wrong firmware fit; no further writes sent')
        if reply[5]:
            raise RuntimeError(f'FM-1 refused operation {op}: status {reply[5]} (1 invalid, 2 busy, 3 flash, 4 validation)')
        return sum(reply[19 + i] << (7 * i) for i in range(5))
    request(0)  # Discover exact fit before BEGIN can erase any lesson bytes.
    try:
        if request(1, pack7(blob[:64])) != 64: raise RuntimeError('bad initial transfer position')
        for at in range(64, len(blob), 256):
            chunk = blob[at:at + 256]
            if request(2, number(at) + pack7(chunk)) != at + len(chunk):
                raise RuntimeError('transfer position mismatch')
        request(3)
    except Exception:
        try: request(4)
        except Exception: pass
        raise

def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('pack', type=Path, nargs='?')
    p.add_argument('--port', help='exact MIDI port name; use --list first')
    p.add_argument('--list', action='store_true', help='list ports without sending anything')
    a = p.parse_args()
    blob = validate(a.pack.read_bytes()) if a.pack else None
    if not a.list and (blob is None or not a.port): p.error('provide a pack and --port, or --list')
    import mido
    if a.list:
        print('Inputs:', *mido.get_input_names(), sep='\n  ')
        print('Outputs:', *mido.get_output_names(), sep='\n  ')
        return
    with mido.open_input(a.port) as incoming, mido.open_output(a.port) as outgoing:
        def exchange(data):
            for _ in incoming.iter_pending(): pass
            outgoing.send(mido.Message('sysex', data=data))
            end = time.monotonic() + 12
            while time.monotonic() < end:
                for msg in incoming.iter_pending():
                    if msg.type == 'sysex' and list(msg.data[:4]) == PREFIX: return list(msg.data)
                time.sleep(.005)
            raise TimeoutError('No lesson reply; check the firmware and USB connection. Re-send the whole pack.')
        install(blob, exchange)
    print('Lessons loaded and verified. No firmware was flashed. Use OCT+ on the FM-1 to start.')

if __name__ == '__main__': main()
