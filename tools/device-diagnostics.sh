#!/bin/sh
# Read-only inventory for an existing shell on MPC.
uname -m
for entry in model compatible; do
  file="/sys/firmware/devicetree/base/$entry"
  if [ -r "$file" ]; then tr '\000' '\n' < "$file"; fi
done
getconf GNU_LIBC_VERSION 2>/dev/null || true
if command -v readelf >/dev/null 2>&1; then readelf -h /usr/bin/MPC; fi
if [ -e /dev/snd/seq ]; then
  ls -l /dev/snd/seq
else
  printf '%s\n' '/dev/snd/seq missing'
fi
if command -v aconnect >/dev/null 2>&1; then aconnect -l; fi
