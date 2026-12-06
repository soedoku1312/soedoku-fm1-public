#!/bin/sh
set -eu
cd "$(dirname "$0")/../.."
sh host/build_host.sh
mkdir -p build/soedoku-tests
out=build/soedoku-tests
rm -f "$out/flash.bin"
build/host/tribe_host tests/soedoku/all_presets.tribe "$out"
echo 'PASS: legacy families, all parameters and forward wrap'
TRIBE_FLASH="$out/flash.bin" build/host/tribe_host tests/soedoku/soedoku_presets.tribe "$out"
echo 'PASS: steps, engine ID, unsupported engine, reverse browsing and save'
TRIBE_FLASH="$out/flash.bin" build/host/tribe_host tests/soedoku/soedoku_reload.tribe "$out"
echo 'PASS: preset parameters and steps persisted after simulated restart'
for test in basic common knobs acid lead fm4; do
    build/host/tribe_host "tests/scenarios/$test.tribe" "$out"
    echo "PASS: upstream $test"
done
${CC:-cc} -O2 -DX0X_HOST -ffp-contract=off -Wall -Wextra tests/soedoku/swarm_test.c -lm -o build/host/swarm_test
build/host/swarm_test
rm -f "$out/swarm-flash.bin"
TRIBE_FLASH="$out/swarm-flash.bin" build/host/tribe_host tests/soedoku/swarm.tribe "$out"
echo 'PASS: SWARM UI, twelve presets, render and save'
TRIBE_FLASH="$out/swarm-flash.bin" build/host/tribe_host tests/soedoku/swarm_reload.tribe "$out"
echo 'PASS: SWARM engine ID and pots persisted after simulated restart'
