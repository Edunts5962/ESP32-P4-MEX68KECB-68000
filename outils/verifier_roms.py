#!/usr/bin/env python3
"""Read-only qualification of the two historical ROMs on a local SD copy.
No format, write, ROM export or download. No claim of execution qualification.
"""
import argparse
import hashlib
import json
from pathlib import Path
import sys
from rom_historique142 import SPECS, verify

FILES = {'tutor': 'MEX68K/rom/tutor13.bin', 'basic': 'MEX68K/basic/tbi12.bin'}


def inspect(root):
    report = {'release': '0.1.0-beta.1', 'execution_tested': False, 'roms': {}}
    for kind, relative in FILES.items():
        size, digest, _, _ = SPECS[kind]
        row = {'file': relative, 'expected_bytes': size, 'expected_sha256': digest}
        try:
            with (root / relative).open('rb') as f:
                data = f.read(size + 1)
            row['observed_bytes_at_most'] = len(data)
            if len(data) != size:
                row['status'] = 'SIZE_MISMATCH'
            else:
                row['observed_sha256'] = hashlib.sha256(data).hexdigest()
                verify(kind, data)
                row['status'] = 'HASH_OK'
        except FileNotFoundError:
            row['status'] = 'MISSING'
        except ValueError:
            row['status'] = 'IDENTITY_MISMATCH'
        except OSError:
            row['status'] = 'READ_ERROR'
        report['roms'][kind] = row
    report['ready_for_authentic_test'] = all(r['status'] == 'HASH_OK' for r in report['roms'].values())
    return report


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('sd_root', type=Path, help='Root of SD or its local backup, containing MEX68K')
    ns = p.parse_args()
    if not ns.sd_root.is_dir():
        p.error('SD root not found')
    report = inspect(ns.sd_root)
    print(json.dumps(report, indent=2))
    return 0 if report['ready_for_authentic_test'] else 1


if __name__ == '__main__':
    sys.exit(main())
