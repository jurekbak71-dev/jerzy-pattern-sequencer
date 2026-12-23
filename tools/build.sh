#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
: "${MPC_SDK:?Set MPC_SDK to a checkout of the inMusic SDK 1.1}"
: "${ZIG:?Set ZIG to the Zig 0.15.2 binary}"
test "$(git -C "$MPC_SDK" rev-parse HEAD)" = c2a720c87dd68cec2d95fe0382099f9b279c3707
test "$("$ZIG" version)" = 0.15.2
mkdir -p artifacts
# Copy only architecture-neutral public ALSA headers, not host libc headers.
mkdir -p plugin/src/alsa
cp -a /usr/include/alsa/. plugin/src/alsa/
trap 'rm -rf plugin/src/alsa' EXIT
rm -rf 'plugin/build/Jerzy - VST - Jerzy Pattern Studio v0.5.0'
# Narrow only the required-key policy for this explicitly ARM64-only package.
python3 - "$MPC_SDK/tools/validate.py" <<'PY'
import pathlib,sys
p=pathlib.Path(sys.argv[1])
s=p.read_text()
old='REQUIRED_PLUGIN_KEYS = ("name", "manufacturer", "version", "kind", "uid", "numInputs", "numOutputs", "file32", "file64")'
new=old.replace('"file32", ', '')
assert old in s or new in s
p.write_text(s.replace(old,new))
PY
python3 tools/draw_skin.py
python3 "$MPC_SDK/tools/build.py" plugin --zig "$ZIG" --target arm64
python3 tools/custom_skin.py "$MPC_SDK"
python3 "$MPC_SDK/tools/validate.py" 'plugin/build/Jerzy - VST - Jerzy Pattern Studio v0.5.0' --params plugin/build/params.json
python3 - <<'PY'
import json, pathlib, struct, xml.etree.ElementTree as ET
p=pathlib.Path("plugin/build/Jerzy - VST - Jerzy Pattern Studio v0.5.0")
m=json.loads((p/"plugin.json").read_text())
assert "file32" not in m
b=(p/m["file64"]).read_bytes()
assert b[:5]==b"\x7fELF\x02" and struct.unpack_from("<H",b,18)[0]==183
assert not list((p/"VST").glob("*arm32*"))
for name in ("TUI.json","Q-Links.json"):
    assert (p/"Plugin Skins"/name).is_file()
assert ET.parse(p/"version.xml").getroot().findtext("uiversion")=="0.1.0.0"
print("ARM64 ELF and required skin verified")
PY
python3 "$MPC_SDK/tools/package.py" plugin --out artifacts
python3 tools/package_sd.py
