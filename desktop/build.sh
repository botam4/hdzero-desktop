#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-2.0-only
set -euo pipefail
cd "$(dirname "$0")/.."
root=$PWD
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
cd "$work"
git init -q
git fetch --depth 1 https://github.com/Auburn/fpvDROID.git 3912f31b2db9358e6c08ee8f266e5685d094f433
git checkout -q --detach FETCH_HEAD
git submodule update --init third_party/libusb third_party/wifi-sdr
git -C third_party/libusb fetch --depth 1 origin refs/tags/v1.0.30
git -C third_party/libusb checkout --detach FETCH_HEAD
git -C third_party/wifi-sdr submodule update --init external/devourer
cp -R "$root/native" "$root/desktop" .
sed -i "s/kWatchDepth40 = 768/kWatchDepth40 = 64/" native/radio/radio.cpp
bash desktop/windows-sources.sh
cp desktop/wifi-sdr-0001-playrx-stream.patch patches/wifi-sdr-0001-playrx-stream.patch
host=x86_64-w64-mingw32
export CC=$host-gcc-posix CXX=$host-g++-posix
export PKG_CONFIG_LIBDIR="$work/usb/lib/pkgconfig"
(
 cd third_party/libusb
 ./bootstrap.sh
 ./configure --host="$host" --prefix="$work/usb" --disable-static --enable-shared
 make -j4
 make install
)
# devourer uses both libusb.h and libusb-1.0/libusb.h with MinGW.
inc="$work/usb/include"
printf '#include <libusb.h>\n#include <libusb-1.0/libusb.h>\n' |
  "$CXX" -std=gnu++20 -I"$inc" -I"$inc/libusb-1.0" -x c++ -fsyntax-only -
echo "Windows kit v5: both libusb header paths passed"
cmake -G Ninja -S native -B out -DCMAKE_SYSTEM_NAME=Windows -DCMAKE_RC_COMPILER=$host-windres  -DCMAKE_BUILD_TYPE=Release -DCMAKE_CXX_FLAGS="-Wa,-mbig-obj -I$inc -I$inc/libusb-1.0" -DCMAKE_C_FLAGS="-I$inc -I$inc/libusb-1.0" -DFPVDROID_RADIO=ON
cmake --build out --target FpvDesktop -j4 -- -k 0
mkdir -p "$root/dist"
cp out/FpvDesktop.exe usb/bin/libusb-1.0.dll "$root/dist/"
for name in libwinpthread-1.dll libgcc_s_seh-1.dll libstdc++-6.dll libatomic-1.dll; do
 file=$($CXX -print-file-name="$name")
 if [[ -f "$file" ]]; then cp "$file" "$root/dist/"; fi
done
"$host-objdump" -p out/FpvDesktop.exe | grep 'DLL Name'
echo "Created dist/FpvDesktop.exe"
