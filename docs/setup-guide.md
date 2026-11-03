# Setup and Build Guide

This document outlines the precise toolchain, environment prerequisites, and step-by-step build instructions required to compile and run this project on **QNX 8.0**.

## Prerequisites
* **Operating System:** Host system (Windows with WSL2, Linux, or macOS) configured for cross-compilation.
* **QNX SDK:** QNX Software Development Platform (SDP) version **8.0** installed.
* **Toolchain:** QNX GNU Compiler Collection (GCC) / LLVM toolchain configured via environment initialization.

## Environment Configuration
Before building, initialize your QNX environment variables by running your target environment script:
```bash
source /path/to/qnx80/qnxsdp-env.sh
