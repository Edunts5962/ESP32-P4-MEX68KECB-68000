#!/usr/bin/env python3
"""Read-only inspection of private ROMs/S-records; optional exclusive local header creation.
No network, no automatic SD access, no output outside the local sketch.
"""
import argparse
import hashlib
from pathlib import Path
import re

ROOT = Path(__file__).resolve().parents[1]
SPECS = {
    'tutor': (16384, 'f9e64c892ee6b704d06678b96f7af7d68561d6fb097905aa7726c8f166c93c6b', 'LocalTutorRom.h', 'localTutorRom'),
    'basic': (2966, '22793f7912b7903628fecfbafa8993c1b29559eb9e7feed8bb4ccbb6c881d50f', 'LocalBasicRom.h', 'localBasicRom'),
}


def decode_srecord(text):
    """Strict offline decoding: preserve sparse addresses and trailer; never execute."""
    widths = {'0': 2, '1': 2, '2': 3, '3': 4, '5': 2, '6': 3, '7': 4, '8': 3, '9': 2}
    image = {}
    count = 0
    header = counted = False
    entry = None
    for number, line in enumerate(text.splitlines(), 1):
        line = line.strip()
        if not line:
            continue
        if entry is not None or not re.fullmatch(r'S[012356789][0-9A-Fa-f]+', line) or len(line) % 2 or len(line) > 514:
            raise ValueError(f'line {number}: syntax or data after trailer')
        kind = line[1]
        raw = bytes.fromhex(line[2:])
        width = widths[kind]
        if len(raw) < width + 2 or raw[0] != len(raw) - 1 or sum(raw) & 255 != 255:
            raise ValueError(f'line {number}: count/checksum')
        addr = int.from_bytes(raw[1:1+width], 'big')
        data = raw[1+width:-1]
        if kind == '0':
            if header or count or counted or addr:
                raise ValueError(f'line {number}: unexpected header')
            header = True
        elif kind in '123':
            if counted or not data or addr + len(data) > 0x1000000:
                raise ValueError(f'line {number}: invalid data range/order')
            for i, byte in enumerate(data):
                if addr+i in image:
                    raise ValueError(f'line {number}: overlap')
                image[addr+i] = byte
            count += 1
        elif kind in '56':
            if counted or data or addr != count:
                raise ValueError(f'line {number}: invalid record count')
            counted = True
        else:
            if data:
                raise ValueError(f'line {number}: invalid trailer')
            entry = addr
    if not image or entry is None:
        raise ValueError('missing data or termination record')
    return image, entry, count


def verify(kind, data):
    size, digest, _, _ = SPECS[kind]
    if len(data) != size or hashlib.sha256(data).hexdigest() != digest:
        raise ValueError(f'{kind}: size or SHA-256 mismatch; no output')
    if kind == 'tutor' and data[:8] != bytes.fromhex('0000044400008146'):
        raise ValueError('TUTOR reset vectors mismatch')
    return data


def read_image(kind, path, srecord=False):
    with path.open('rb') as f:
        raw = f.read(1024*1024+1)
    if len(raw) > 1024*1024:
        raise ValueError('input too large')
    if srecord:
        if kind != 'basic':
            raise ValueError('S-record conversion reserved for original Tiny BASIC')
        image, entry, _ = decode_srecord(raw.decode('ascii'))
        size = SPECS['basic'][0]
        if entry not in (0, 0x900) or len(image) != size or min(image) != 0x900 or max(image) != 0x900+size-1:
            raise ValueError('Tiny BASIC: expected contiguous $0900 image, trailer $0000 or $0900')
        raw = bytes(image[i] for i in range(0x900, 0x900+size))
    return verify(kind, raw)


def create_header(kind, data):
    verify(kind, data)
    _, _, filename, symbol = SPECS[kind]
    # Header target is fixed and local. Reject symlinks and never replace a file.
    sketch = ROOT / 'MEX68KECB_P4'
    if sketch.is_symlink() or sketch.resolve().parent != ROOT:
        raise ValueError('invalid local sketch directory')
    target = sketch / filename
    rows = ['    '+', '.join(f'0x{x:02x}' for x in data[i:i+16])+',' for i in range(0, len(data), 16)]
    with target.open('x', encoding='ascii') as f:
        f.write('#pragma once\n#include <stdint.h>\n// Private ROM: do not redistribute.\n')
        f.write(f'static const uint8_t {symbol}[{len(data)}] = {{\n'+'\n'.join(rows)+'\n};\n')
    return target


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('kind', choices=['tutor', 'basic', 'srecord'])
    p.add_argument('source', type=Path)
    p.add_argument('--srecord', action='store_true', help='decode original Tiny BASIC S-record before hash check')
    p.add_argument('--header', action='store_true', help='explicitly create a new private header in the local sketch; never overwrite')
    args = p.parse_args()
    try:
        if args.kind == 'srecord':
            if args.header or args.srecord:
                raise ValueError('inspection only; no output file')
            with args.source.open('rb') as f:
                raw = f.read(24577)
            if len(raw) > 24576:
                raise ValueError('S-record > 24 KiB')
            data, entry, count = decode_srecord(raw.decode('ascii'))
            safe = min(data) >= 0x900 and max(data) < 0x8000
            executable = safe and entry % 2 == 0 and entry in data and entry+1 in data
            print(f'S-record OK: {count} records, {len(data)} bytes, ${min(data):06X}-${max(data):06X}, trailer ${entry:08X}')
            print(f'MEX user RAM: {safe}; usable entry: {executable} (no execution)')
        else:
            data = read_image(args.kind, args.source, args.srecord)
            print(f'{args.kind}: {len(data)} bytes, SHA-256 OK; execution not tested')
            if args.header:
                print(f'Created private header: {create_header(args.kind, data).name}; recompile locally; do not redistribute')
    except (OSError, ValueError) as e:
        p.exit(1, f'ERROR: {e}\n')


if __name__ == '__main__':
    main()
