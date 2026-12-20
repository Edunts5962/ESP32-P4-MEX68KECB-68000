"""Read-only verification. Never creates, renames, deletes or writes a file on the SD."""
import argparse
import hashlib
from pathlib import Path

ROMS = (
    ('rom/tutor13.bin', 16384, 'f9e64c892ee6b704d06678b96f7af7d68561d6fb097905aa7726c8f166c93c6b'),
    ('basic/tbi12.bin', 2966, '22793f7912b7903628fecfbafa8993c1b29559eb9e7feed8bb4ccbb6c881d50f'),
)

def check(root):
    folder = Path(root) / 'MEX68K'
    print('LECTURE SEULE / READ ONLY:', folder)
    results = []
    for name, size, digest in ROMS:
        path = folder / name
        try:
            with path.open('rb') as f:
                data = f.read(size + 1)
            ok = len(data) == size and hashlib.sha256(data).hexdigest() == digest
            print(f'{name}: {"OK SHA-256" if ok else "TAILLE OU SHA-256 INCORRECT"}')
        except OSError as err:
            ok = False
            print(f'{name}: {err}')
        results.append(ok)
    for name in ('asm','s19','basic','tapes'):
        path = folder / name
        try:
            n = sum(p.is_file() for p in path.iterdir())
            print(f'{name}: {n} fichiers / files')
        except OSError:
            print(f'{name}: dossier inaccessible / folder unavailable')
    print('Aucune écriture demandée / No write requested.')
    return all(results)

if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('root', nargs='?', default='G:/')
    args = parser.parse_args()
    raise SystemExit(0 if check(args.root) else 1)
