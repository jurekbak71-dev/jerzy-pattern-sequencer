#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
: "${MPC_SDK:?Set MPC_SDK to a checkout of the inMusic SDK 1.1}"
: "${ZIG:?Set ZIG to the Zig 0.15.2 binary}"
test "$(git -C "$MPC_SDK" rev-parse HEAD)" = c2a720c87dd68cec2d95fe0382099f9b279c3707
test "$("$ZIG" version)" = 0.15.2
mkdir -p artifacts
python3 "$MPC_SDK/tools/build.py" plugin --zig "$ZIG" --target all
python3 "$MPC_SDK/tools/validate.py" 'plugin/build/Jerzy - VST - Jerzy MIDI Live' --params plugin/build/params.json
python3 "$MPC_SDK/tools/package.py" plugin --out artifacts
python3 tools/package_sd.py
