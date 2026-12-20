# Guided historical ROM and microSD installation

[Français](ROMS_FR.md) · [Home](../README_EN.md)

**Required before authentic emulation.** The TUTOR and Tiny BASIC historical programs are not distributed with this project: TUTOR redistribution permission has not been established, and the original Tiny BASIC 1.2 notice restricts distribution to personal use. Obtain authorized copies privately.

## Identify the files

- Motorola TUTOR 1.3: [July 1982 MEX68KECB/D2 manual](https://www.bitsavers.org/components/motorola/68000/MEX68KECB/MEX68KECB_D2_EduCompBd_Jul82.pdf), [board documentation](https://forgottencomputer.com/retro/MEX68KECB/index.html), [historical source reference](https://github.com/jefftranter/68000/blob/master/tutor/tutor13.s). Use the single 16,384-byte image or both 8,192-byte ROM images. Other computer-specific variants are not accepted.
- Gordon Brandly Tiny BASIC 1.2, April 9, 1985: [historical disk reference tbi68k12](https://github.com/douggilliland/Retro-Computers/tree/39f0de2bdf5cb93888f7bc90ad69e3cfeeba5adf/68000/ReferenceDesigns/MECB/tbi68k12). Use a 2,966-byte binary or the original contiguous Motorola S-record at $0900. Rename a local S-record copy to .s19 if it uses an unusual extension.

These references identify the versions; they do not grant redistribution rights. External download availability is not guaranteed. The assistant does not download any ROM automatically.

| Split TUTOR ROM | Bytes | Expected CRC-32 |
|---|---:|---|
| tutor13u.bin (even bytes) | 8192 | 7D11A0E9 |
| tutor13l.bin (odd bytes) | 8192 | 2BB3A4E2 |

[Public split-ROM CRC catalog](https://www.planetemu.net/en/rom/mame-roms-merged/mex68kecb) (identification only). The assistant interleaves them and checks final SHA-256 and reset vectors.

| Final image | Bytes | Expected SHA-256 |
|---|---:|---|
| tutor13.bin | 16384 | `f9e64c892ee6b704d06678b96f7af7d68561d6fb097905aa7726c8f166c93c6b` |
| tbi12.bin | 2966 | `22793f7912b7903628fecfbafa8993c1b29559eb9e7feed8bb4ccbb6c881d50f` |

The assistant verifies S-record checksums, address range and continuity. Both final SHA-256 identities must match. It also reports computed CRC32 for each accepted final binary. Combined-image CRC values were not precomputed because original ROM bytes were unavailable in the delivery environment.

## Install

1. Install Python 3 (including Tkinter). Back up your FAT-compatible microSD and insert it into a PC reader.
2. Double-click `INSTALLER_ROMS.bat` in Windows. Choose a full or split TUTOR image, then BASIC binary or S-record.
3. Choose the root of your microSD (e.g. E:\), **not** its MEX68K subdirectory. Review identity checks and confirm.
4. Verified files and examples are copied to the microSD; identical existing files are retained, different existing files cause refusal. No formatting or overwrite. Safely eject, insert while ESP32 is off, then boot.

```
MEX68K/
  rom/tutor13.bin
  basic/tbi12.bin
  asm/
  s19/
  tapes/
  examples/asm/
  examples/basic/
  examples/atlas44/
```

CLI (Windows):
```powershell
py -3 outils/installer_roms.py --sd E:/ --tutor C:/ROM/tutor13.bin --basic C:/ROM/TBI68K.S19
py -3 outils/installer_roms.py --sd E:/ --tutor C:/ROM/tutor13.bin --basic C:/ROM/TBI68K.S19 --install
py -3 outils/verifier_roms.py E:/
```
First command is a dry run. Replace paths and drive. For split files, use `--upper path/tutor13u.bin --lower path/tutor13l.bin` instead of `--tutor`. Linux/macOS: use python3 and the actual mount path.

## Optional local embedding

For private use only, create a local header with `python outils/rom_historique142.py tutor path/tutor13.bin --header` or the equivalent BASIC command, and recompile. These generated local headers are ignored by Git. Never redistribute binaries embedding ROMs without authorization. The recommended SD method needs no recompile after ROM installation.

If validation fails, do not bypass it. Check exact version, ROM order, file size, SD root and existing files. Hash validation does not establish hardware execution compatibility.
