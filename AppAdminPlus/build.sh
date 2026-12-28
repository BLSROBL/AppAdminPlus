#!/bin/sh
# Requires clang, lld (ld64.lld) and dpkg-deb.
set -e
cd "$(dirname "$0")"
LD=${LD64:-$(command -v ld64.lld || command -v ld64.lld-18)}
OUT=build/root/Library/MobileSubstrate/DynamicLibraries
rm -rf build && mkdir -p "$OUT" build/root/DEBIAN
clang -target arm64-apple-ios9.0 -O1 -fno-builtin -Wall -c src/Addon.c -o build/Addon.o
"$LD" -arch arm64 -platform_version ios 9.0 12.0 -dylib -undefined dynamic_lookup \
  -install_name /Library/MobileSubstrate/DynamicLibraries/AppAdminPlusAddon.dylib \
  -adhoc_codesign build/Addon.o src/libSystem.tbd -o "$OUT/AppAdminPlusAddon.dylib"
cp AppAdminPlusAddon.plist "$OUT/"
cp layout/DEBIAN/control build/root/DEBIAN/
chmod 755 build/root/DEBIAN "$OUT/AppAdminPlusAddon.dylib"
dpkg-deb --root-owner-group -Zgzip -b build/root build/AppAdminPlusAddon.deb
