#!/usr/bin/env bash
set -euo pipefail
root=$(cd "$(dirname "$0")/.." && pwd)
app="$root/MEX68KECB_P4"; src="$app/src"; t="$root/tests"; build=$(mktemp -d)
trap 'rm -rf "$build"' EXIT
cd "$build"
gcc -O0 -I"$src" -I"$src/musashi" -c "$src/Machine.c" "$src/musashi/m68kcpu.c" "$src/musashi/m68kops.c" "$src/musashi/m68kdasm.c" "$src/musashi/softfloat/softfloat.c"
gcc -O0 -c "$src/NativeAsm.c" "$src"/nativeasm/*.c
g++ -std=c++17 -O0 -I"$src" -c "$src/Programs.cpp" "$src/SRecord.cpp"
g++ -std=c++17 -O0 -DMEX_CAPTURE_TEST59 -I"$t/capture59_stubs" -I"$t/stubs" -I"$app" "$t/test_studio_rc3.cpp" "$app/gfx.cpp" "$app/polices.cpp" *.o -lcrypto -lm -o studio
./studio --rc59
./studio --rc60
if [[ -n "${MEX_TEST_HOST_BINARY:-}" ]]; then cp studio "$MEX_TEST_HOST_BINARY"; fi
for ver in 58 57 56 55 54 53 52 51 50 48 47 46 45 44 43 42 41 40 38 37; do ./studio "--rc$ver"; done
g++ -std=c++17 -I"$t/stubs" -I"$app" "$t/test_sd_readonly.cpp" "$app/P4_ReadOnlySD.cpp" -o sd; ./sd; ./sd --rename-fault | grep "PASS RC59 R4 interrupted publication"; ./sd --mkdir-fault | grep "PASS RC59 R4 failed physical mkdir"; ./sd --remount-fault | grep "PASS RC59 R4 failed read-only remount"
g++ -std=c++17 -fsyntax-only -I"$t/stubs" -I"$app" "$app/P4_App.cpp" "$app/P4_Touch.cpp" "$app/P4_ReadOnlySD.cpp" "$app/gfx.cpp" "$app/polices.cpp"
echo 'PASS host syntax checks (not ESP32 compilation)'
