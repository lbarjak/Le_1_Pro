#!/bin/sh
# Reproducible, fail-closed build for the TASK-004 framebuffer probe.
#
# TASK-003's Makefile printed ELF facts without asserting them (and its DT_NEEDED
# check could mask a failure behind a trailing ||). This script treats every ELF
# property as a gate: any mismatch aborts the build *before* anything can be pushed
# to the device.
#
#   sh src/build_fb_probe.sh
#
# Toolchain: only the already-installed arm-linux-gnueabi-gcc. No packages, no NDK.

set -eu

CC=${CC:-arm-linux-gnueabi-gcc}
SRC=src/fb_probe.c
OUT=src/build/fb_probe

fail() {
    echo "GATE FAILED: $*" >&2
    exit 1
}

command -v "$CC" >/dev/null 2>&1 || fail "compiler $CC not found"

rm -rf src/build
mkdir -p src/build

echo "== compiler =="
"$CC" --version | head -1
"$CC" -dumpmachine

echo "== compile =="
# -static: no runtime dependencies on the device.
# -Werror: a warning would be a portability smell on a foreign libc/kernel.
"$CC" -O2 -Wall -Wextra -Werror -std=c11 -static -s -o "$OUT" "$SRC" \
    || fail "compilation failed"
[ -f "$OUT" ] || fail "no output binary produced"

echo "== gate 1: file(1) classification =="
FILE_OUT=$(file -b "$OUT")
echo "$FILE_OUT"
case "$FILE_OUT" in
    *"ELF 32-bit"*) : ;;
    *) fail "not ELF 32-bit" ;;
esac
case "$FILE_OUT" in
    *"ARM"*) : ;;
    *) fail "not an ARM object" ;;
esac
case "$FILE_OUT" in
    *"statically linked"*) : ;;
    *) fail "not statically linked" ;;
esac
case "$FILE_OUT" in
    *"executable"*) : ;;
    *) fail "not an executable" ;;
esac
case "$FILE_OUT" in
    *"x86-64"*) fail "x86-64 object - wrong compiler selected" ;;
    *) : ;;
esac

echo "== gate 2: ELF header =="
HEADER=$(readelf -h "$OUT")
echo "$HEADER" | grep -E "Class:|Machine:|Type:"
echo "$HEADER" | grep -q "Class:[[:space:]]*ELF32"     || fail "Class is not ELF32"
echo "$HEADER" | grep -q "Machine:[[:space:]]*ARM"     || fail "Machine is not ARM"
echo "$HEADER" | grep -q "Type:[[:space:]]*EXEC"       || fail "Type is not EXEC"
if echo "$HEADER" | grep -q "Machine:[[:space:]]*X86-64"; then
    fail "x86-64 machine type"
fi

echo "== gate 3: no interpreter (static) =="
if readelf -l "$OUT" | grep -q "INTERP"; then
    fail "PT_INTERP present - the binary needs a loader on the device"
fi
echo "PT_INTERP: none"

echo "== gate 4: no dynamic section / no dependencies =="
DYN=$(readelf -d "$OUT" 2>&1 || true)
echo "$DYN" | head -3
if echo "$DYN" | grep -q "NEEDED"; then
    fail "DT_NEEDED entries present"
fi
if echo "$DYN" | grep -q "Dynamic section"; then
    # A dynamic section without NEEDED would still imply a dynamic binary.
    fail "dynamic section present"
fi
echo "DT_NEEDED: none, no dynamic section"

echo "== artefact =="
ls -l "$OUT"
sha256sum "$OUT"
md5sum "$OUT"
echo "ALL GATES PASSED"
