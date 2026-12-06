#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
set -e
cd "$(dirname "$0")/../.."
U="firmware/src/dsp/drum909.c firmware/src/dsp/drum808.c firmware/src/dsp/acid.c firmware/src/dsp/lead.c firmware/src/dsp/fm4.c firmware/src/dsp/noise.c firmware/src/dsp/tribe_syn.c firmware/src/dsp/cycle.c firmware/src/dsp/svf.c firmware/src/dsp/master.c firmware/src/tribe/mfx.c firmware/src/tribe/scatter.c firmware/src/tribe/engines.c firmware/src/dsp/kicks.c firmware/src/tribe/project.c firmware/src/tribe/store.c"
mkdir -p build/host
for t in "$@"; do
  extra=firmware/src/tribe/engine.c
  [ "$t" != dev23_bench ] && [ "$t" != dev16_fx_clock ] && [ "$t" != dev17_chord ] && [ "$t" != dev22_presets ] && [ "$t" != dev23_features ] || extra=""
  cc -O2 -ffp-contract=off -std=gnu99 -DX0X_HOST -Ifirmware/src -Ifirmware/src/dsp -Ibuild/gen -o build/host/$t tests/soedoku/$t.c $U $extra -lm
  build/host/$t
 done
