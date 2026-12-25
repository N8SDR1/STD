#!/bin/sh
# Build std_rade.dll against freedv/rade_c v2.0.0, 9d7a950dd6139d3a054a57a98aa19fae52471f6c,
# and freedv/rnnoise (scripts/build_rnnoise.sh).
# Usage: build_rade_shim.sh <dest-dir> <std_rade_shim.c>
set -eu
export PATH="/mingw64/bin:/usr/bin:$PATH"
# gcc needs a temp folder it can write, whoever started this script.
export TMP=/tmp TEMP=/tmp
DEST="$(cygpath -u "$1")"
SHIM="$(cygpath -u "$2")"
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
CHECK="$(cygpath -u "$ROOT/scripts/rade_shim_check.c")"
RADE="/c/Users/N8SDR/src/rade_c-2.0.0"
PIN="9d7a950dd6139d3a054a57a98aa19fae52471f6c"
GIT="/c/Program Files/Git/cmd/git.exe"
if [ ! -x "$GIT" ]; then
  echo "Windows git is missing" >&2
  exit 1
fi
HEAD="$("$GIT" -C "$RADE" rev-parse HEAD)"
if [ "$HEAD" != "$PIN" ]; then
  echo "rade_c is $HEAD, want $PIN" >&2
  exit 1
fi
DLL="$RADE/build-mingw/src/librade.dll"
IMPLIB="$RADE/build-mingw/src/librade.dll.a"
OPUS="$RADE/build-mingw/build_opus-prefix/src/build_opus/.libs/libopus.a"
if [ ! -f "$DLL" ] || [ ! -f "$IMPLIB" ] || [ ! -f "$OPUS" ]; then
  echo "librade build products are missing under $RADE/build-mingw" >&2
  exit 1
fi
# RNNoise for the mic, pinned to the commit the FreeDV app uses.
RNLIB="$(sh "$ROOT/scripts/build_rnnoise.sh")"
RNINC="/c/Users/N8SDR/src/rnnoise/include"
OB="$RADE/build-mingw/build_opus-prefix/src/build_opus"
mkdir -p "$DEST"
# The callsign text for V2 is C++, so g++ links.
TEXT="$ROOT/src/rade/freedv/rade_text.cpp"
TEXTO="$DEST/rade_text.o"
g++ -std=c++17 -O2 -c -o "$TEXTO" "$TEXT"
SHIMO="$DEST/std_rade_shim.o"
gcc -O2 -c -fno-stack-protector -Wno-cpp -DHAVE_CONFIG_H \
  -I"$OB" -I"$OB/dnn" -I"$OB/include" -I"$OB/celt" -I"$OB/silk" -I"$OB/silk/float" \
  -I"$RNINC" -I"$ROOT/src/rade" \
  -o "$SHIMO" "$SHIM"
g++ -shared -static-libgcc -static-libstdc++ \
  -o "$DEST/std_rade.dll" "$SHIMO" "$TEXTO" "$IMPLIB" "$OPUS" "$RNLIB" -lm
rm -f "$SHIMO" "$TEXTO"
cp -f "$DLL" "$DEST/librade.dll"
for dep in libgcc_s_seh-1.dll libwinpthread-1.dll libstdc++-6.dll; do
  src="$(gcc -print-file-name="$dep")"
  if [ -f "$src" ]; then
    cp -f "$src" "$DEST/$dep"
  fi
done
gcc -O2 -o "$DEST/rade_shim_check.exe" "$CHECK" "$DEST/std_rade.dll"
(cd "$DEST" && ./rade_shim_check.exe)
rm -f "$DEST/rade_shim_check.exe"
echo "std_rade.dll ready in $DEST"
