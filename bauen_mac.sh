#!/bin/bash
# Baut Saitenwerk als VST3 (Apple Silicon + Intel), signiert lokal und installiert es für den aktuellen Benutzer.
set -e
cd "$(dirname "$0")"
if ! xcode-select -p >/dev/null 2>&1; then echo "Bitte zuerst die Command Line Tools installieren: xcode-select --install"; exit 1; fi
case "$PWD" in *" "*) echo "Der Ordnerpfad darf keine Leerzeichen enthalten: $PWD"; exit 1;; esac
ARCH="-arch arm64 -arch x86_64 -mmacosx-version-min=10.15"
rm -rf build dpf/build  # Reste anderer Zielsysteme entfernen
# CPU_I386_OR_X86_64=false: keine reinen Intel-Schalter, da zugleich für ARM gebaut wird
make -j"$(sysctl -n hw.ncpu)" vst3 CPU_I386_OR_X86_64=false CFLAGS="$ARCH" CXXFLAGS="$ARCH" LDFLAGS="$ARCH"
codesign --force --deep --sign - bin/Saitenwerk.vst3
if [ "$1" != "--nur-bauen" ]; then
  ZIEL="$HOME/Library/Audio/Plug-Ins/VST3"
  mkdir -p "$ZIEL"; rm -rf "$ZIEL/Saitenwerk.vst3"; cp -R bin/Saitenwerk.vst3 "$ZIEL/"
  echo "Installiert: $ZIEL/Saitenwerk.vst3"
fi
