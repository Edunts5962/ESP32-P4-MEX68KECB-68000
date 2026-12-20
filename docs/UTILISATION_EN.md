# MC68000 studio user guide

[Français](UTILISATION_FR.md) · [Home](../README_EN.md)

This beta offers an autonomous touch screen and a remote Web interface. Prepare the historical ROMs and SD first. The main development workflows are available from the browser, but some hardware-specific or protected actions remain local.

## 1. Start and navigate

Toggle virtual power. Select French or English in Settings → Interface. Use the general menu for workshops and contextual menu for actions. RESET resets the emulated CPU; ABORT invokes the monitor interruption. Neither should be confused with rebooting the ESP32. Use the authentic TUTOR command prompt and [TUTOR reference](TUTOR_REFERENCE_EN.html) (HE help, memory, registers, monitor line-by-line assembly, S-record).

## 2. Assembly workflow

Create/open source or select an example. The native ClownAssembler supports compatible MC68000 source. TUTOR is a separate historical line-by-line workflow; a further historical resident assembler is not guaranteed or distributed. Assembly does not itself write emulated RAM.

```asm
    ORG $2400
    MOVEQ #3,D0
LOOP:
    ADDQ.L #1,D0
    BRA.S LOOP
```
Assemble; expected six bytes, entry $2400. Stop CPU if necessary, Load RAM, open Debugger. STEP sets D0 to 3 then 4. RUN executes, STOP suspends. Debug prepares through the protected workflow; View debugger preserves current PC; Return to entry changes PC; Replay restores the entry CPU/RAM snapshot if available and accepted. Source draft and loaded image are distinct. Fix build errors without replacing working RAM, rebuild and reload explicitly. Web shortcuts Ctrl+Enter Run, Ctrl+Shift+Enter Debug.

## 3. Debugger and memory

Inspect D0–D7, A0–A7, PC, SR/CCR, disassembly and machine state. RUN/STOP/STEP/STEP OVER according to context. Use breakpoints and supported conditional expressions; edit registers or memory only with CPU stopped and verify changes. RAM $000000–$007FFF, TUTOR ROM $008000–$00BFFF; I/O emulation follows the current profile. Protected or invalid memory operations may be refused. Validate S-record integrity, region and entry.

## 4. Tiny BASIC

Open BASIC and wait for the real interpreter prompt. Enter a numbered program or choose an example. Check lines structurally, load/transfer, wait for RX to finish, LIST to check, RUN. WHAT indicates a rejected input; inspect syntax and line. No claim is made for a BASIC source-level single-step debugger. Save BASIC before returning to TUTOR; snapshot import is protected while BASIC is active.

```basic
10 FOR I=1 TO 5
20 PRINT I*I
30 NEXT I
```
Expected mathematical result: 1, 4, 9, 16, 25. Verify with authentic interpreter.

## 5. Files and virtual tape

Use microSD browser to open, edit and explicitly save files. Respect unsaved-draft warnings and protected operations. Virtual tape has catalogue, side A/B, REC, REW, FF, STOP, pause, PLAY and volume. Select appropriate program/file type. Logical tape storage is distinct from historical analogue encoding; older WAV and archives are separate. No SD formatting. If writing fails, preserve draft and use diagnostics rather than repeated retries.

## 6. Academy and Atlas

Select an exercise, read objective and expected result, open/assemble/load/debug and compare registers/memory. 74 integrated examples/exercises. [Academy](ACADEMY_EN.html), [guided path](ACADEMY_GUIDED_RC136_EN.html), [instruction atlas](ATLAS_MC68000_RC44_EN.html), [ROM/S-record reference](HISTORIQUE_ROM_SREC_EN.html). Emulated peripheral checks are not physical measurements.

## 7. JPEG screenshots

Settings → Interface → Screenshots → Grouped session or Single capture mode. Tap camera icon in desired screens and finish session. Native TFT 800×480 JPEG files under `/MEX68K/CAPTURES/` in session subfolders. In a connected browser open `http://DEVICE_IP/captures` to retrieve images/export selection. On SD failure a pending RAM JPEG may remain; download before reboot if available. Browser screenshots are not physical TFT captures. Review images for private information before sharing.

## 8. Settings and diagnostics

Language, touch, Wi-Fi, storage, emulation, resource/memory status. Use the manufacturer's hardware requirements; stop on abnormal behavior. Do not change pins or partitions without adaptation. Disable Wi-Fi to isolate networking/SD problems. Serial monitor 115200 baud; share sanitized logs and precise reproduction steps, never passwords or ROMs.

## 9. Beta limitations

MC68000/peripheral compatibility is not exhaustive, Web synchronization and storage require further hardware qualification, authentic ROMs must be provided separately. Not intended for critical use. Feedback is welcome.

An optional local Chrome/Edge extension is included for browser-viewport capture; see [setup](../outils/capture-web/README.md). These are separate from physical TFT JPEGs.
