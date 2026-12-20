# Tests sur ordinateur / Host tests

Install Bash, GCC, G++, OpenSSL development headers (Linux example: build-essential libssl-dev), then run from repository root:

```sh
bash tests/run_host_checks.sh
```

These tests compile the actual CPU/assembler and studio code with simulated device peripherals. They exercise selected development workflows, SD protection and JPEG capture paths; host syntax checks are not Arduino/ESP32-P4 compilation or physical tests. The public release must still be compiled and tested on the GUITION board, with privately supplied ROMs.

Ces tests ne remplacent pas la compilation Arduino ni la recette physique : tactile, écran, audio, Wi-Fi ESP-Hosted, microSD réelle, exécution des ROMs restent à vérifier.
