#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-2.0-only
# The pinned wifi-sdr disk recorder depends on Linux file APIs. The live
# viewer uses Receiver only. Leave fpvDROID's own radio/recording.cpp intact.
set -euo pipefail
file=third_party/wifi-sdr/CMakeLists.txt
grep -Fq 'src/usbmode.cpp src/recording.cpp' "$file" || {
  echo "Unexpected wifi-sdr source list. Check the pinned version." >&2
  exit 1
}
sed -i 's|src/usbmode.cpp src/recording.cpp|src/usbmode.cpp|' "$file"
if grep -Fq 'src/recording.cpp' "$file"; then
  echo "Could not exclude the Linux recorder" >&2
  exit 1
fi
grep -Fq 'src/receiver.cpp' "$file"
echo "Windows kit v5: live receiver enabled, wifi-sdr disk recorder excluded"
