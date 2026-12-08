# Setup and Build Guide

This document outlines the precise toolchain, environment prerequisites, and step-by-step build instructions required to compile and run this project on **QNX 8.0**.

---

## Prerequisites

* **Operating System:** Host system (Windows with WSL2, Linux, or macOS) configured for cross-compilation.
* **QNX SDK:** QNX Software Development Platform (SDP) version **8.0** installed. Free non-commercial license available at [qnx.com](https://www.qnx.com/products/sdp/).
* **Toolchain:** QNX GNU Compiler Collection (GCC) / LLVM toolchain configured via environment initialization.

---

## Step 1 — Install QNX SDP 8.0

1. Register or sign in at [qnx.com](https://www.qnx.com).
2. Request a free non-commercial license for QNX SDP 8.0.
3. Download and run the QNX Software Center installer.
4. Install QNX SDP 8.0 to a local path, e.g. `/opt/qnx80` (Linux/macOS) or `C:\QNX\qnx80` (Windows).

---

## Step 2 — Initialize the QNX Environment

Before building, source the QNX environment script to configure your cross-compiler paths:

**Linux / macOS:**
```bash
source /opt/qnx80/qnxsdp-env.sh
```

**Windows (WSL2):**
```bash
source /mnt/c/QNX/qnx80/qnxsdp-env.sh
```

Verify the toolchain is on your PATH:
```bash
which x86_64-pc-nto-qnx8.0.0-gcc    # x86-64 target
which aarch64-unknown-nto-qnx8.0.0-gcc  # ARM64 target
```

---

## Step 3 — Clone the Repository

```bash
git clone https://github.com/rcortez056-spec/qnx-realtime-monitor.git
cd qnx-realtime-monitor
```

---

## Step 4 — Build

```bash
cd build

# For x86-64 (QEMU or Intel/AMD hardware):
make TARGET=x86_64

# For ARM64 (Raspberry Pi, DragonBoard, etc.):
make TARGET=aarch64le
```

The compiled binary is output to `bin/<TARGET>/qnx-monitor`.

---

## Step 5 — Run on Target

### Option A: QEMU (x86-64)

Boot a QNX 8.0 QEMU image and transfer the binary via `scp` or a shared filesystem:

```bash
scp bin/x86_64/qnx-monitor root@<qemu-ip>:/tmp/
ssh root@<qemu-ip> "/tmp/qnx-monitor"
```

### Option B: Physical Hardware (aarch64le)

```bash
scp bin/aarch64le/qnx-monitor root@<board-ip>:/tmp/
ssh root@<board-ip> "/tmp/qnx-monitor"
```

### Option C: Custom poll interval

Pass the interval in seconds as the first argument (default: 1 second):

```bash
/tmp/qnx-monitor 2    # poll every 2 seconds
```

---

## Step 6 — Expected Output

The monitor renders a live terminal dashboard:

```
╔══════════════════════════════════════════════╗
║   QNX 8.0 Real-Time System Monitor           ║
║   2026-12-08 11:00:00                        ║
╚══════════════════════════════════════════════╝

CPU      [################--------------]  53.2%
MEM      [##########--------------------]  34.1%
         872320 KB used / 2097152 KB total

PID     NAME                       CPU-ns        VMEM
──────  ────────────────────────  ────────────  ──────────
     1  procnto-smp-instr                   0    4096 K
   100  qconn                       1234567    2048 K
   ...
```

---

## Troubleshooting

| Issue | Fix |
|---|---|
| `CC not found` | Re-run `source qnxsdp-env.sh` |
| `_QNX_SOURCE` errors | Ensure QNX SDP 8.0 headers are in `$QNX_TARGET/usr/include` |
| Binary won't run on target | Verify target architecture matches the `TARGET=` flag used |
| `/proc/vm/stats` missing | Some QNX images require the `proc` filesystem to be mounted |

---

## Clean Build

```bash
cd build && make clean
```
