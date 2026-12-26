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
"$compiler" "${flags[@]}" -no-pie -Iplugin/src tests/mpc_export.cpp -o "$build/mpc_export" -ldl
"$build/mpc_export"
echo "MPC export and non-overwriting file writes PASS"
"$compiler" "${flags[@]}" -no-pie -Iplugin/src tests/rack.cpp -o "$build/rack" -ldl
"$build/rack"
echo "Rack state, 16 tracks, 32 steps, swing, mute, solo, chance and export PASS"
"$compiler" "${flags[@]}" -no-pie -Iplugin/src tests/studio.cpp -o "$build/studio" -ldl
"$build/studio"
echo "Studio model, 32 steps, piano polyphony, clips, state and export PASS"
"$compiler" "${flags[@]}" -no-pie -Iplugin/src tests/audio_studio.cpp -o "$build/audio_studio"
"$build/audio_studio"
echo "WAV decode, audio render, polymeter and extended Song clock PASS"
"$compiler" "${flags[@]}" -no-pie -Iplugin/src tests/song010.cpp -o "$build/song010"
"$compiler" "${flags[@]}" -no-pie -Iplugin/src tests/arranger011.cpp -o "$build/arranger011"
"$compiler" "${flags[@]}" -no-pie -Iplugin/src tests/record012.cpp -o "$build/record012"
"$build/record012"
"$build/arranger011"
"$build/song010"
"$compiler" "${flags[@]}" -no-pie -Iplugin/src tests/song_engine.cpp -o "$build/song"
"$build/song"
echo 'Song model and playback PASS'
"$compiler" "${flags[@]}" -no-pie -Iplugin/src tests/midi_queue.cpp -o "$build/queue" -pthread
"$build/queue"
echo 'SPSC queue PASS (overflow and 500,000 concurrent messages)'
mkdir "$build/alsa"
"$compiler" "${flags[@]}" -shared -fPIC tests/fake_alsa.cpp -o "$build/alsa/libasound.so.2"
mkdir -p "$build/VST2 Plugins/Jerzy Test/VST"
plugin="$build/VST2 Plugins/Jerzy Test/VST/plugin.so"
"$compiler" "${flags[@]}" -shared -fPIC -isystem "$MPC_SDK/framework" plugin/src/plugin.cpp -o "$plugin" -ldl -pthread
"$compiler" "${flags[@]}" -no-pie -isystem "$MPC_SDK/framework" tests/studio_vst.cpp -Iplugin/src -o "$build/integration" -ldl -pthread
LD_LIBRARY_PATH="$build/alsa${LD_LIBRARY_PATH:+:$LD_LIBRARY_PATH}" "$build/integration" "$plugin"
"$compiler" "${flags[@]}" -no-pie -isystem "$MPC_SDK/framework" tests/wavbrowser010.cpp -Iplugin/src -o "$build/wavbrowser" -ldl -pthread
LD_LIBRARY_PATH="$build/alsa${LD_LIBRARY_PATH:+:$LD_LIBRARY_PATH}" "$build/wavbrowser" "$plugin"
 "$compiler" "${flags[@]}" -no-pie -isystem "$MPC_SDK/framework" tests/record_vst012.cpp -Iplugin/src -o "$build/recordvst" -ldl -pthread
LD_LIBRARY_PATH="$build/alsa${LD_LIBRARY_PATH:+:$LD_LIBRARY_PATH}" "$build/recordvst" "$plugin"
echo 'Studio VST2, state, shared pattern playback and export PASS'
"${NODE:-node}" tests/project.test.mjs
"${NODE:-node}" --check editor/app.mjs
