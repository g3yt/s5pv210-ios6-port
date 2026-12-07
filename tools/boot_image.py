#!/usr/bin/env python3
"""
boot_image.py - Build raw zImage for S5PV210 KERNEL partition
The SBL loads raw zImage directly (not Android boot.img)
PIT: KERNEL partition = 30 blocks × 256 (512-byte sectors) = 3,932,160 bytes
Verified from s5pc110.c: kernel partition = 5 MB, but PIT is authoritative
"""

import argparse
import struct
import os
import sys

# KERNEL partition capacity from PIT (Entry #6)
# Block Count: 30, Block Size/Offset: 256 (512-byte sectors)
KERNEL_PARTITION_BLOCKS = 30
KERNEL_PARTITION_BLOCK_SIZE_SECTORS = 256  # 512-byte sectors
SECTOR_SIZE = 512
KERNEL_PARTITION_MAX_SIZE = KERNEL_PARTITION_BLOCKS * KERNEL_PARTITION_BLOCK_SIZE_SECTORS * SECTOR_SIZE  # 3,932,160 bytes

# zImage load address (where SBL loads kernel in DRAM)
ZIMAGE_LOAD_ADDR = 0x40008000  # Standard ARM zImage load address (32KB offset from DRAM base)

def create_zimage(shim_bin, fit_image, output_path):
    """Create raw zImage: shim.bin + FIT payload concatenated"""
    # Read inputs
    with open(shim_bin, 'rb') as f:
        shim_data = f.read()

    # Handle smoke test (no FIT)
    if fit_image == '/dev/null' or fit_image == '':
        fit_data = b''
    else:
        with open(fit_image, 'rb') as f:
            fit_data = f.read()

    # Verify sizes
    total_size = len(shim_data) + len(fit_data)
    if total_size > KERNEL_PARTITION_MAX_SIZE:
        raise ValueError(f"Image too large: {total_size} bytes > {KERNEL_PARTITION_MAX_SIZE} bytes (KERNEL partition limit)")

    # Write raw zImage (shim + FIT)
    with open(output_path, 'wb') as f:
        f.write(shim_data)
        f.write(fit_data)

    print(f"zImage created: {output_path}")
    print(f"  shim: {len(shim_data)} bytes")
    print(f"  FIT:  {len(fit_data)} bytes")
    print(f"  Total: {total_size} bytes / {KERNEL_PARTITION_MAX_SIZE} bytes ({total_size * 100 // KERNEL_PARTITION_MAX_SIZE}% used)")
    return total_size

def main():
    parser = argparse.ArgumentParser(description='Build raw zImage for S5PV210 KERNEL partition')
    parser.add_argument('shim', help='Path to shim.bin')
    parser.add_argument('fit', help='Path to xnu.fit')
    parser.add_argument('-o', '--output', default='out/zImage', help='Output zImage')
    parser.add_argument('--max-size', type=int, default=KERNEL_PARTITION_MAX_SIZE, help='Max size (default from PIT)')
    args = parser.parse_args()

    os.makedirs(os.path.dirname(args.output), exist_ok=True)

    if not os.path.exists(args.shim):
        print(f"ERROR: shim not found: {args.shim}")
        return 1
    if not os.path.exists(args.fit):
        print(f"ERROR: FIT not found: {args.fit}")
        return 1

    try:
        create_zimage(args.shim, args.fit, args.output)
    except ValueError as e:
        print(f"ERROR: {e}")
        return 1
    return 0

if __name__ == '__main__':
    sys.exit(main())