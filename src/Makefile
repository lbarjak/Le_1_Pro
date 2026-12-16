# Reproducible build for the TASK-003 native probe.
#
# Toolchain: the only ARM cross-compiler present on the reference host (t590),
# `arm-linux-gnueabi-gcc`. No NDK, no AArch64 toolchain, no package installs.
# Result: a 32-bit ARM EABI static ELF (arm64-v8a is the primary ABI on the
# Le 1 Pro, but armeabi-v7a is among the measured secondary ABIs).
#
#   make -C src            # builds src/build/native_probe
#   make -C src clean

CC      ?= arm-linux-gnueabi-gcc
# make's built-in default CC=cc counts as "defined", so ?= does not win against it.
# Take the ARM compiler whenever CC was not set explicitly on the command line or
# in the environment (filtering on origin=default is the canonical guard).
ifeq ($(origin CC),default)
CC := arm-linux-gnueabi-gcc
endif
CFLAGS  ?= -O2 -Wall -Wextra -Werror -std=c11
LDFLAGS ?= -static -s
BUILDDIR := build
TARGET   := $(BUILDDIR)/native_probe

.PHONY: all clean verify
all: $(TARGET)

$(TARGET): native_probe.c
	mkdir -p $(BUILDDIR)
	$(CC) $(CFLAGS) $(LDFLAGS) -o $@ $<
	@echo "--- ELF verification"
	@file $@
	@readelf -h $@ | grep -E "Class|Machine|Type"
	@if readelf -l $@ | grep -q INTERP; then echo "ERROR: PT_INTERP present (not static)"; exit 1; else echo "PT_INTERP: none (static)"; fi
	@readelf -d $@ 2>/dev/null | grep -q NEEDED && { echo "ERROR: dynamic NEEDED entries"; exit 1; } || echo "DT_NEEDED: none"

verify: $(TARGET)
	@file $(TARGET)
	@readelf -h $(TARGET) | grep -E "Class|Data|Machine|Type|Entry"
	@readelf -l $(TARGET) | grep -E "INTERP|LOAD" | head -5

clean:
	rm -rf $(BUILDDIR)
