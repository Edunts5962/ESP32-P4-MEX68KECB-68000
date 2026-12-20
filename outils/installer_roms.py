#!/usr/bin/env python3
"""Local ROM preparation, with strict identity checks and no overwriting."""
import argparse
import hashlib
from pathlib import Path
import shutil
import sys
import zlib

from rom_historique142 import read_image, verify

# Published split-ROM CRC32 identifiers. The combined image must also match SHA-256.
SPLIT = {"upper": 0x7D11A0E9, "lower": 0x2BB3A4E2}
ROOT = Path(__file__).resolve().parents[1]


def split_tutor(upper, lower):
    parts = []
    for kind, path in (("upper", upper), ("lower", lower)):
        with path.open("rb") as file:
            data = file.read(8193)
        if len(data) != 8192 or zlib.crc32(data) != SPLIT[kind]:
            raise ValueError(f"TUTOR {kind}: incorrect size / CRC32 (expected {SPLIT[kind]:08X})")
        parts.append(data)
    image = bytearray(16384)
    image[0::2], image[1::2] = parts
    return verify("tutor", bytes(image))


def prepare(root, tutor, upper, lower, basic):
    if not root.is_dir():
        raise ValueError("Select an existing microSD root directory")
    folder = root / "MEX68K"
    if folder.is_symlink() or root.is_symlink():
        raise ValueError("Symbolic link refused")
    if tutor:
        tutor_data = read_image("tutor", tutor)
    elif upper and lower:
        tutor_data = split_tutor(upper, lower)
    else:
        raise ValueError("TUTOR: one 16 KiB image or both 8 KiB ROMs required")
    basic_data = read_image("basic", basic, basic.suffix.lower() in (".s19", ".srec", ".s28", ".s37", ".mot"))
    files = {folder / "rom/tutor13.bin": tutor_data, folder / "basic/tbi12.bin": basic_data}
    source = ROOT / "sd-card/MEX68K"
    if source.is_dir():
        for p in source.rglob("*"):
            if p.is_file():
                files[folder / p.relative_to(source)] = p.read_bytes()
    # Full dry-run before writing; existing identical files are retained.
    for p, data in files.items():
        if p.is_symlink() or any(parent.is_symlink() for parent in p.parents):
            raise ValueError("Symbolic link refused")
        if p.exists() and (not p.is_file() or p.read_bytes() != data):
            raise ValueError(f"Existing different file; no overwrite: {p.relative_to(root)}")
    return files


def install(files, root):
    created = []
    try:
        # Create standard directories, even if initially empty.
        for rel in ("rom", "basic", "asm", "s19", "tapes", "examples/asm", "examples/basic", "examples/atlas44"):
            dest = root / "MEX68K" / rel
            if any(parent.is_symlink() for parent in (dest, *dest.parents)):
                raise ValueError("Symbolic link refused")
            dest.mkdir(parents=True, exist_ok=True)
        for p, data in files.items():
            if p.exists():
                if p.read_bytes() != data:
                    raise ValueError(f"Existing different file: {p.name}")
                continue
            p.parent.mkdir(parents=True, exist_ok=True)
            with p.open("xb") as file:
                created.append(p)
                file.write(data)
            if p.read_bytes() != data:
                raise IOError(f"Readback verification failed: {p.name}")
    except Exception:
        for p in reversed(created):
            try:
                p.unlink()
            except OSError:
                pass
        raise


def report(files, root):
    lines = []
    for p, data in files.items():
        if p.name in ("tutor13.bin", "tbi12.bin"):
            lines.append(f"{p.relative_to(root)}: {len(data)} B | CRC32 {zlib.crc32(data):08X} | SHA-256 {hashlib.sha256(data).hexdigest()} — OK")
    lines.append(f"{len(files)} files verified for installation; no existing different file overwritten.")
    return "\n".join(lines)


def gui():
    import tkinter as tk
    from tkinter import filedialog, messagebox
    wind = tk.Tk()
    wind.withdraw()
    messagebox.showinfo("MEX68KECB — ROM setup", "FR: sélectionnez vos ROM obtenues légalement et la racine de la microSD.\nEN: select your lawfully obtained ROMs and the microSD root.\nNo formatting / Aucun formatage.")
    def ask(title):
        result = filedialog.askopenfilename(title=title)
        if not result:
            raise ValueError("Annulé / Cancelled")
        return Path(result)
    try:
        full = messagebox.askyesnocancel("TUTOR 1.3", "FR: possédez-vous le fichier unique de 16 Ko ?\nEN: do you have the single 16 KiB image?\nNon/No = two separate 8 KiB ROM files.")
        if full is None:
            return
        tutor = ask("TUTOR 1.3 — tutor13.bin (16 KiB)") if full else None
        upper = None if full else ask("TUTOR 1.3 — tutor13u.bin (upper/even)")
        lower = None if full else ask("TUTOR 1.3 — tutor13l.bin (lower/odd)")
        basic = ask("Tiny BASIC 1.2 — binary or Motorola S-record")
        selection = filedialog.askdirectory(title="Racine microSD / microSD root")
        if not selection:
            return
        root = Path(selection)
        files = prepare(root, tutor, upper, lower, basic)
        if messagebox.askyesno("Vérification / Verification", report(files, root) + "\n\nInstaller sur / Install to:\n" + str(root)):
            install(files, root)
            messagebox.showinfo("Installation", "Installation vérifiée / Verified installation.\nÉjecter la microSD / Safely eject microSD.")
    except (ValueError, OSError) as exc:
        messagebox.showerror("Erreur / Error", str(exc))
    finally:
        wind.destroy()


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--gui", action="store_true")
    parser.add_argument("--sd", type=Path)
    parser.add_argument("--tutor", type=Path)
    parser.add_argument("--upper", type=Path)
    parser.add_argument("--lower", type=Path)
    parser.add_argument("--basic", type=Path)
    parser.add_argument("--install", action="store_true", help="Write after verifying both ROMs; default is dry run")
    args = parser.parse_args()
    if args.gui:
        gui()
        return
    if not args.sd or not args.basic or not (args.tutor or (args.upper and args.lower)):
        parser.error("--sd, --basic and --tutor OR --upper plus --lower required")
    files = prepare(args.sd, args.tutor, args.upper, args.lower, args.basic)
    print(report(files, args.sd))
    if args.install:
        install(files, args.sd)
        print("Installation verified.")
    else:
        print("Dry run: no files written. Add --install to confirm.")


if __name__ == "__main__":
    try:
        main()
    except (OSError, ValueError) as exc:
        sys.exit(f"ERROR: {exc}")
