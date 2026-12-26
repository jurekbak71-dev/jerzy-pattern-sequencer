"""Create an SD-root ZIP from the SDK-validated plugin folder."""

import json
import os
from pathlib import Path
from zipfile import ZIP_DEFLATED, ZipFile, ZipInfo

plugin = Path("plugin/build/Jerzy - VST - Jerzy FLstoodio v0.12.0")
version = json.loads((plugin / "plugin.json").read_text())["version"]
output = Path("artifacts") / f"Jerzy-FLstoodio-{version}-SD.zip"
pending = output.with_suffix(".tmp")
with ZipFile(pending, "w", ZIP_DEFLATED) as archive:
    for source in sorted(plugin.rglob("*")):
        if source.is_file():
            name = Path("VST2 Plugins") / plugin.name / source.relative_to(plugin)
            info = ZipInfo(name.as_posix())
            info.external_attr = 0o100644 << 16
            archive.writestr(info, source.read_bytes(), compress_type=ZIP_DEFLATED)
    archive.writestr(ZipInfo("Jerzy Samples/"), b"")
    archive.writestr(ZipInfo("Jerzy Recordings/"), b"")
    for source in [Path("docs/installation.md"), Path("docs/SDK-LICENSE.txt")]:
        archive.writestr(ZipInfo(source.name), source.read_bytes(), compress_type=ZIP_DEFLATED)
os.replace(pending, output)
print(output)
