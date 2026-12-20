# Full setup — ESP32-P4-MEX68KECB-68000 (beta)

[Français](INSTALLATION_FR.md) · [Home](../README_EN.md)

## Requirements

GUITION JC4880P443C_I_W, USB data cable, backed-up FAT-compatible microSD card and reader, Arduino IDE 2.x, Python 3 (standard installation with Tkinter for the ROM assistant). The project targets this exact board; other boards require hardware adaptation. Historical TUTOR 1.3 and Tiny BASIC 1.2 images must be lawfully obtained separately.

## Download and SD preparation

Choose Code → Download ZIP. Extract the whole repository, not just the sketch. Keep the `MEX68KECB_P4` directory name unchanged. Back up your microSD. Double-click `INSTALLER_ROMS.bat` on Windows and follow [ROM setup](ROMS_EN.md). It verifies both ROMs, sets up the expected directories and copies supplied examples without overwriting different files. Safely eject and insert the microSD while the device is powered off. No formatting is performed.

## Arduino IDE 2.x

Add the following board manager URL in Preferences:
`https://espressif.github.io/arduino-esp32/package_esp32_index.json`

Install **esp32 by Espressif Systems 3.3.10** from Boards Manager. The supplied profile does not qualify 3.3.12. Standard hardware-specific source code is included; no extra Arduino library is required for the standard profile. Open `MEX68KECB_P4/MEX68KECB_P4.ino`.

| Tools option | Setting |
|---|---|
| Board | ESP32P4 Dev Module |
| Chip Variant | v3.00 or newer (400 MHz) |
| Flash Size | 16MB (128Mb) |
| Flash Frequency | 80MHz |
| Flash Mode | QIO |
| PSRAM | Enabled (32 MiB physical) |
| Partition Scheme | Custom (supplied partitions.csv) |
| USB CDC On Boot | Enabled |
| USB Mode | Hardware CDC and JTAG |
| USB DFU On Boot | Disabled |
| USB Firmware MSC On Boot | Disabled |
| JTAG Adapter | Disabled |
| Upload Mode | UART0 / Hardware CDC |
| Upload Speed | 921600 |
| Core Debug Level | None |
| Erase All Flash Before Sketch Upload | Disabled |
| Port | actual detected device port |
| Serial monitor | 115200 baud |

Custom partition file: 8 MiB app, 0x7E0000-byte FFat, NVS, OTA data and coredump. Do not alter the partition layout or use an ESP32-S3 profile. The supplied `sketch.yaml` defines the Arduino CLI profile. Manually check Arduino IDE menus.

```sh
arduino-cli compile --profile GUITION_P4 MEX68KECB_P4
```

## Wi-Fi (optional)

Standalone use does not require network credentials. For remote browser operation, copy `WifiPrivate.example.h` to `WifiPrivate.h` in the sketch directory; enter your local SSID and password there. See [Wi-Fi setup](WIFI_EN.md) before compiling.

## Compile, upload and start

Select Verify, then Upload. If uploading fails, check cable/port, close serial monitor, retry with a lower baud rate (e.g. 115200). Never erase all flash or format SD. The public package has not been compiled on the target ESP32 toolchain in the delivery environment: verify before use.

Serial monitor should display the beta version. Check LCD, touch and SD status in Settings/Diagnostics. Toggle the virtual power switch. The correct ROMs provide the authentic TUTOR and BASIC workflows. If either is missing or invalid, stop and run `python outils/verifier_roms.py E:/` (replace E: with the actual drive). Matching hashes do not prove execution on hardware.

For future updates, back up SD/user sources and retain local Wi-Fi configuration privately. Extract new releases in a separate folder, verify settings, and recompile. Never overwrite ROMs or personal files without checking.
