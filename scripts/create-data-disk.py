#!/usr/bin/env python3
import sys
if len(sys.argv) != 2:
    raise SystemExit('Usage: create-data-disk.py NEW_IMAGE')
with open(sys.argv[1], 'xb') as disk:
    disk.truncate(4096 * 512)
    disk.write(b'FCHICKEN-RAMFS-DISK-v1')
