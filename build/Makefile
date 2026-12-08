# Makefile — qnx-realtime-monitor
#
# Cross-compiles monitor.c for QNX 8.0 targets.
# Requires QNX SDP 8.0 installed and qnxsdp-env.sh sourced.
#
# Usage:
#   source /path/to/qnx80/qnxsdp-env.sh
#   make TARGET=aarch64le   # ARM64 (e.g. Raspberry Pi, DragonBoard)
#   make TARGET=x86_64      # x86-64 (e.g. QEMU VM, NUC)
#   make clean

TARGET  ?= x86_64
SRCDIR  := ../src
OUTDIR  := ../bin/$(TARGET)
BIN     := $(OUTDIR)/qnx-monitor

# QNX cross-compiler prefix
ifeq ($(TARGET),aarch64le)
    CC := aarch64-unknown-nto-qnx8.0.0-gcc
else ifeq ($(TARGET),x86_64)
    CC := x86_64-pc-nto-qnx8.0.0-gcc
else
    $(error Unsupported TARGET=$(TARGET). Use aarch64le or x86_64)
endif

CFLAGS  := -Wall -Wextra -O2 -std=c11 \
           -D_QNX_SOURCE \
           -I$(QNX_TARGET)/usr/include

LDFLAGS := -lc

SRCS    := $(SRCDIR)/monitor.c
OBJS    := $(patsubst $(SRCDIR)/%.c,$(OUTDIR)/%.o,$(SRCS))

.PHONY: all clean

all: $(BIN)
	@echo "Built $(BIN) for $(TARGET)"

$(OUTDIR):
	mkdir -p $(OUTDIR)

$(OUTDIR)/%.o: $(SRCDIR)/%.c | $(OUTDIR)
	$(CC) $(CFLAGS) -c $< -o $@

$(BIN): $(OBJS)
	$(CC) $(OBJS) $(LDFLAGS) -o $@

clean:
	rm -rf ../bin
