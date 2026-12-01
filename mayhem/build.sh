#!/usr/bin/env bash
#
# mayhem/build.sh — build Tilengine's fuzz harnesses and the known-answer selftest.
#
# Upstream builds a shared lib with src/Makefile (gcc, links SDL2). The fuzz build compiles the
# same src/*.c directly, minus the SDL2 window/CRT code (Window.c, crt.c — display output, no
# input parsing) and the Test.c demo main. Deps: system libpng + zlib (apt); cJSON, simplexml,
# base64, aes, md5, crc32 are bundled in src/.
#
# Outputs (in /mayhem):
#   fuzz_<t> / fuzz_<t>-standalone   for t in tilemap tileset bitmap spriteset objectlist
#                                    sequencepack respack
#   mayhem/out/tln_selftest          normal-flags oracle run by mayhem/test.sh
# Build dirs: mayhem/out/ (gitignored by mayhem/.gitignore). Re-runnable and offline.
set -euo pipefail
[ -n "${SOURCE_DATE_EPOCH:-}" ] || unset SOURCE_DATE_EPOCH

: "${SANITIZER_FLAGS=-fsanitize=address,undefined -fno-sanitize-recover=all -fno-omit-frame-pointer}"
: "${DEBUG_FLAGS:=-g -gdwarf-3}"
: "${CC:=clang}" ; : "${CXX:=clang++}" ; : "${LIB_FUZZING_ENGINE:=-fsanitize=fuzzer}"
: "${MAYHEM_JOBS:=$(nproc)}"
: "${COVERAGE_FLAGS=}"
: "${STANDALONE_FUZZ_MAIN:=/opt/mayhem/StandaloneFuzzTargetMain.c}"
export SANITIZER_FLAGS DEBUG_FLAGS CC CXX LIB_FUZZING_ENGINE MAYHEM_JOBS COVERAGE_FLAGS

cd "$SRC"
OUT="$SRC/mayhem/out"
HARNESSES="tilemap tileset bitmap spriteset objectlist sequencepack respack palette"
LIBS="-lpng -lz -lm"
# UBSan relaxed for ONE check in ONE file: TLN_CreateImageTileset (src/Tileset.c) does
# memcpy(dst, NULL, 0) for every tileset with no tile images, i.e. on any TSX/TMX that fails to
# declare tiles; nonnull-attribute would halt on that benign call before any real parsing.
# ASan and every other UBSan check stay on and halting.
export TLN_TILESET_FLAGS="-fno-sanitize=nonnull-attribute"
SRCS=$(ls src/*.c | grep -v -e '/Test\.c$' -e '/Window\.c$' -e '/crt\.c$')

# compile_lib <dir> <flags...>: every library source to <dir>/*.o, then <dir>/libtilengine.a
compile_lib() {
  local dir="$1"; shift
  rm -rf "$dir"; mkdir -p "$dir"
  TLN_DIR="$dir" TLN_CFLAGS="-std=gnu99 -DLIB_EXPORTS -Iinclude -Isrc $*" \
    xargs -P "$MAYHEM_JOBS" -I{} sh -c \
      'x=; [ "$1" = src/Tileset.c ] && x="$TLN_TILESET_FLAGS"
       exec $CC $TLN_CFLAGS $x -c "$1" -o "$TLN_DIR/$(basename "$1" .c).o"' _ {} <<<"$SRCS"
  ar rcs "$dir/libtilengine.a" "$dir"/*.o
}

# 1) the project, sanitized + DWARF 3: with SanCov for the fuzzers, without for the
#    standalone reproducers (so an empty SANITIZER_FLAGS still links them).
# shellcheck disable=SC2086
compile_lib "$OUT/fuzz" -O1 $SANITIZER_FLAGS $DEBUG_FLAGS -fsanitize=fuzzer-no-link
# shellcheck disable=SC2086
compile_lib "$OUT/standalone" -O1 $SANITIZER_FLAGS $DEBUG_FLAGS

# LeakSanitizer off at build time: Tilengine leaks by design on several paths
# (TLN_DeleteTileset is a no-op upstream), and leaks are not the bug class fuzzed here.
# shellcheck disable=SC2086
$CC $SANITIZER_FLAGS $DEBUG_FLAGS -x c -c mayhem/lsan_off.cc -o "$OUT/lsan_off.o"
# shellcheck disable=SC2086
$CC $SANITIZER_FLAGS $DEBUG_FLAGS -c "$STANDALONE_FUZZ_MAIN" -o "$OUT/standalone_main.o"

# 2) each harness twice: libFuzzer binary + standalone reproducer
for h in $HARNESSES; do
  # shellcheck disable=SC2086
  $CC -O1 $SANITIZER_FLAGS $DEBUG_FLAGS $LIB_FUZZING_ENGINE -Iinclude -Imayhem/harnesses \
    "mayhem/harnesses/fuzz_$h.c" "$OUT/lsan_off.o" "$OUT/fuzz/libtilengine.a" $LIBS -o "$SRC/fuzz_$h"
  # shellcheck disable=SC2086
  $CC -O1 $SANITIZER_FLAGS $DEBUG_FLAGS -Iinclude -Imayhem/harnesses \
    "mayhem/harnesses/fuzz_$h.c" "$OUT/standalone_main.o" "$OUT/lsan_off.o" \
    "$OUT/standalone/libtilengine.a" $LIBS -o "$SRC/fuzz_$h-standalone"
done

# 3) the oracle: Tilengine with its normal flags (src/Makefile uses -O2), no sanitizers
# shellcheck disable=SC2086
compile_lib "$OUT/normal" -O2 $COVERAGE_FLAGS
# shellcheck disable=SC2086
$CC -O2 $COVERAGE_FLAGS -Iinclude mayhem/selftest.c "$OUT/normal/libtilengine.a" $LIBS \
  -o "$OUT/tln_selftest"
echo "build.sh: done"
