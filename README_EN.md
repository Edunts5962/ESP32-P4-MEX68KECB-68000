# ESP32-P4-MEX68KECB-68000

> **⚠ PUBLIC BETA — WORK IN PROGRESS**
>
> This first public beta is an invitation to explore, experiment and contribute, not a finished product. Bugs may remain in both the device and the Web interface. Your Constructive feedback, usability suggestions and reproducible bug reports are especially valuable in helping this project evolve. Please share your observations through [Issues](../../issues).

[Documentation française](README.md) • [Installation](docs/INSTALLATION_EN.md) • [User guide](docs/UTILISATION_EN.md)

A retro-computing development studio for the **Motorola MEX68KECB (MC68000 Educational Computer Board, introduced in 1981; July 1982 reference manual)** on ESP32-P4. It combines MC68000 emulation, the authentic TUTOR 1.3 monitor and Tiny BASIC 1.2 (both supplied separately by the user), native assembler, debugger, memory explorer, source editor and Motorola S-record support. It also features 74 Academy exercises, an instruction atlas, virtual cassettes, microSD file management, TFT JPEG screenshots and gallery, and French/English user interfaces.

The local-network Web interface provides remote control of the main development workflows (editing, assembly, execution, debugging, memory, files and more). **The Web interface is also beta**; some device settings require touch-screen interaction and synchronization bugs may remain.

## Target hardware

Developed for **GUITION JC4880P443C_I_W**, ESP32-P4 dual core up to 400 MHz (revision 3.00+), 32 MiB PSRAM, 16 MiB flash, 800 × 480 ST7701 MIPI-DSI LCD, GT911 capacitive touch, ES8311 audio, ESP32-C6/ESP-Hosted SDIO Wi-Fi and microSD. Operation on any other board is not guaranteed. Users must adapt the board support, display, touch, pins, partitions and peripherals.

## Download and setup

1. Click **Code → Download ZIP** or download the published beta source archive in Releases. Extract all files.
2. Read [installation](docs/INSTALLATION_EN.md).
3. Obtain the historical ROMs lawfully. They are **not included**; use the [ROM installation guide](docs/ROMS_EN.md) and double-click `INSTALLER_ROMS.bat` on Windows for verified local preparation of the SD card and examples. The assistant checks split-ROM CRC32 and final SHA-256.
4. Optionally configure [Wi-Fi](docs/WIFI_EN.md) locally before compilation. Wi-Fi is off by default.
5. Open `MEX68KECB_P4/MEX68KECB_P4.ino` in Arduino IDE 2.x. Use the specified Espressif 3.3.10 core, 16 MiB flash, PSRAM and Custom partitions.

This is a source release, with no precompiled firmware, private ROM images or network credentials. All project sources and assembler corresponding sources are included.

## Documentation and feedback

[User guide](docs/UTILISATION_EN.md) • [ROM installation](docs/ROMS_EN.md) • [Wi-Fi](docs/WIFI_EN.md) • [Academy](docs/ACADEMY_EN.html) • [Instruction atlas](docs/ATLAS_MC68000_RC44_EN.html) • [TUTOR reference](docs/TUTOR_REFERENCE_EN.html).

Use Issues to report problems; include the hardware model, Arduino core, application version, reproduction steps and expected result, but never passwords, ROMs or personal data.

Separately reusable original code: [MIT](LICENSE-MIT). Combined firmware including ClownAssembler: [AGPL-3.0-or-later](LICENSE). Third-party licenses and corresponding sources: [notices](NOTICE_TIERS.md). Independent project; no affiliation with the manufacturers named.

**Public version: 0.1.0-beta.1 — December 20, 2026.**
