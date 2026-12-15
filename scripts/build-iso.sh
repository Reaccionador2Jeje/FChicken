#!/usr/bin/env bash
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
cd "$ROOT"

make prepare
make iso

if command -v qemu-system-x86_64 >/dev/null 2>&1; then
  echo "QEMU is available. Run: qemu-system-x86_64 -cdrom build/FChicken-0.1.0-x86_64.iso -m 256M -serial stdio"
fi
