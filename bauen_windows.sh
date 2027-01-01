#!/bin/bash
# Baut die Windows-Version (64 Bit) unter Linux oder WSL. Benötigt: make, g++-mingw-w64-x86-64
set -e
cd "$(dirname "$0")"
rm -rf build dpf/build  # Reste anderer Zielsysteme entfernen
make -j"$(nproc)" vst3 CROSS_COMPILING=true CC=x86_64-w64-mingw32-gcc CXX=x86_64-w64-mingw32-g++-posix AR=x86_64-w64-mingw32-ar
