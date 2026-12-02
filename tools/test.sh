#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
: "${MPC_SDK:?Set MPC_SDK to the SDK checkout}"
build=$(mktemp -d)
trap 'rm -rf "$build"' EXIT
compiler=${CXX:-g++}
flags=(-std=c++17 -Wall -Wextra -Werror -g)
if [[ ${SANITIZE:-1} == 1 ]]; then
  flags+=(-fsanitize=address,undefined -fno-omit-frame-pointer)
fi
"$compiler" "${flags[@]}" -no-pie -Iplugin/src tests/scheduler.cpp -o "$build/scheduler"
"$build/scheduler"
echo 'Scheduler PASS'
"$compiler" "${flags[@]}" -no-pie -Iplugin/src tests/pattern_scheduler.cpp -o "$build/patterns"
"$build/patterns"
echo 'Pattern scheduler PASS'
"$compiler" "${flags[@]}" -no-pie -Iplugin/src tests/song_engine.cpp -o "$build/song"
"$build/song"
echo 'Song model and playback PASS'
"$compiler" "${flags[@]}" -no-pie -Iplugin/src tests/midi_queue.cpp -o "$build/queue" -pthread
"$build/queue"
echo 'SPSC queue PASS (overflow and 500,000 concurrent messages)'
mkdir "$build/alsa"
"$compiler" "${flags[@]}" -shared -fPIC tests/fake_alsa.cpp -o "$build/alsa/libasound.so.2"
"$compiler" "${flags[@]}" -shared -fPIC -isystem "$MPC_SDK/framework" plugin/src/plugin.cpp -o "$build/plugin.so" -ldl -pthread
"$compiler" "${flags[@]}" -no-pie -isystem "$MPC_SDK/framework" tests/vst_integration.cpp -o "$build/integration" -ldl -pthread
LD_LIBRARY_PATH="$build/alsa${LD_LIBRARY_PATH:+:$LD_LIBRARY_PATH}" "$build/integration" "$build/plugin.so"
echo 'VST2 / worker / simulated ALSA PASS (16 channels, 2 ports, repeated lifecycles, saved patterns and custom-route panic)'
"${NODE:-node}" tests/project.test.mjs
"${NODE:-node}" --check editor/app.mjs
