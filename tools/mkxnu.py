#!/usr/bin/env python3
"""
mkxnu.py - Kernelcache Patcher and FIT Image Builder for iOS 6.1.6 on S5PV210
Based on m0xnu/tools/mkxnu.py
"""

import argparse
import struct
import subprocess
import sys
import os
import shutil
import tempfile
from pathlib import Path

# iPhone 3GS (n88ap) iOS 6.1.6 kernelcache patches
PATCHES = {
    # Platform expert: identify machine as n88ap
    'pe_identify_machine': {
        'search': b'\x4e\x94\x61\x70\x00',  # "n88ap"
        'replace': b'\x4e\x94\x61\x70\x00',  # Keep n88ap
    },
    # CPU frequencies (from iPhone 3GS)
    'cpu_frequencies': {
        'search': b'\x00\x00\x00\x00\x00\x00\x00\x00',  # Placeholder
        'replace': struct.pack('<QQ', 600000000, 83333333),  # 600 MHz CPU, 83 MHz bus
    },
    # ARM-IO ranges -> S5P SFRs
    'arm_io_ranges': {
        'search': b'\x00\x00\x00\x00\x00\x00\x00\x00' * 4,
        'replace': b''.join(struct.pack('<QQ', base, size) for base, size in [
            (0xE0000000, 0x1000000),  # SYSCON
            (0xE0200000, 0x100000),   # GPIO
            (0xE2500000, 0x10000),    # PWM
            (0xE2600000, 0x10000),    # SysTimer
            (0xE2700000, 0x10000),    # WDT
            (0xE2800000, 0x40000),    # I2C
            (0xE2900000, 0x10000),    # UART
            (0xE2A00000, 0x40000),    # SDHCI
            (0xF2000000, 0x400000),   # VIC
            (0xF8000000, 0x100000),   # FIMD
            (0xF8100000, 0x100000),   # MIPI DSIM
        ])
    },
    # UART0 reg -> 0xE2900000
    'uart0_reg': {
        'search': b'\x00\x00\x00\x00\x00\x00\x00\x00',
        'replace': struct.pack('<Q', 0xE2900000),
    },
    # Interrupt controller -> VIC
    'interrupt_controller': {
        'search': b'\x00\x00\x00\x00\x00\x00\x00\x00',
        'replace': struct.pack('<Q', 0xF2000000),  # VIC0 base
    },
    # Timer -> SysTimer
    'timer_reg': {
        'search': b'\x00\x00\x00\x00\x00\x00\x00\x00',
        'replace': struct.pack('<Q', 0xE2600000),
    },
    # MMC -> SDHCI0
    'mmc_reg': {
        'search': b'\x00\x00\x00\x00\x00\x00\x00\x00',
        'replace': struct.pack('<Q', 0xE2A00000),
    },
    # Display -> FIMD0
    'display_reg': {
        'search': b'\x00\x00\x00\x00\x00\x00\x00\x00',
        'replace': struct.pack('<Q', 0xF8000000),
    },
    # Boot args: op2_deadline + console=uart
    'boot_args': {
        'search': b'console=uart',
        'replace': b'op2_deadline=30 console=uart rd=md0',
    },
}

def read_file(path):
    with open(path, 'rb') as f:
        return f.read()

def write_file(path, data):
    with open(path, 'wb') as f:
        f.write(data)

def find_and_replace(data, search, replace):
    idx = data.find(search)
    if idx == -1:
        return False, data
    return True, data[:idx] + replace + data[idx + len(replace):]

def extract_kernelcache(ipsw_path, output_dir):
    """Extract kernelcache.release.n88 from IPSW"""
    import zipfile
    with zipfile.ZipFile(ipsw_path, 'r') as z:
        for name in z.namelist():
            if 'kernelcache' in name:
                z.extract(name, output_dir)
                return os.path.join(output_dir, name)
    return None

def parse_macho_kernelcache(kernelcache_path):
    """Parse Mach-O kernelcache, return segments and entry point"""
    import macholib.MachO as MachO
    m = MachO.MachO(kernelcache_path)
    segments = []
    entry = 0
    for header in m.headers:
        for cmd in header.commands:
            if cmd[0].cmd == 0x19:  # LC_SEGMENT_64
                seg = cmd[0]
                seg_data = header.get_data(seg.fileoff, seg.filesize)
                segments.append({
                    'name': seg.segname.decode().strip('\x00'),
                    'vmaddr': seg.vmaddr,
                    'vmsize': seg.vmsize,
                    'fileoff': seg.fileoff,
                    'filesize': seg.filesize,
                    'data': seg_data,
                    'prot': seg.maxprot,
                })
            elif cmd[0].cmd == 0x05:  # LC_UNIXTHREAD (entry point)
                entry = cmd[1]['__rip'] if '__rip' in cmd[1] else cmd[1]['__pc']
    return segments, entry

def build_dtb_patches():
    """Generate DTB patches for S5PV210"""
    # This would use libfdt to patch the DeviceTree
    # For now, return a placeholder
    pass

def create_fit_image(kernel_segments, dtb_path, output_path, entry_point, boot_args):
    """Create FIT image using mkimage"""
    # Write kernel segments to temporary files
    with tempfile.TemporaryDirectory() as tmpdir:
        kernel_its = os.path.join(tmpdir, 'kernel.its')
        dtb_copy = os.path.join(tmpdir, 'devicetree.dtb')
        shutil.copy2(dtb_path, dtb_copy)

        # Patch DTB with our boot args
        subprocess.run(['fdt', 'set', dtb_copy, '/chosen', 'bootargs', boot_args], check=False)

        # Build ITS file
        its_content = f'''/dts-v1/;
/ {{
    description = "iOS 6.1.6 kernel for S5PV210";
    #address-cells = <1>;
    images {{
        kernel {{
            description = "XNU kernel";
            data = /incbin/("{kernel_segments[0]['name']}.bin");
            type = "kernel";
            arch = "arm";
            os = "darwin";
            compression = "none";
            load = <{kernel_segments[0]['vmaddr']:#x}>;
            entry = <{entry_point:#x}>;
        }};
        fdt {{
            description = "Device Tree for n88ap on S5PV210";
            data = /incbin/("devicetree.dtb");
            type = "flat_dt";
            arch = "arm";
            compression = "none";
        }};
    }};
    configurations {{
        default = "conf";
        conf {{
            description = "Boot iOS on S5PV210";
            kernel = "kernel";
            fdt = "fdt";
        }};
    }};
}};'''

        write_file(kernel_its, its_content.encode())

        # Write kernel binary
        for seg in kernel_segments:
            if seg['name'] in ('__TEXT', '__DATA', '__LINKEDIT'):
                seg_path = os.path.join(tmpdir, f"{seg['name']}.bin")
                write_file(seg_path, seg['data'])

        # Run mkimage
        subprocess.run(['mkimage', '-f', kernel_its, output_path], check=True)

def main():
    parser = argparse.ArgumentParser(description='Build XNU FIT image for S5PV210')
    parser.add_argument('ipsw', help='Path to iPhone 3GS iOS 6.1.6 IPSW')
    parser.add_argument('-o', '--output', default='out/xnu.fit', help='Output FIT image')
    parser.add_argument('-d', '--dtb', help='Path to DeviceTree.n88ap.img3 (extracted if not provided)')
    parser.add_argument('-k', '--kernelcache', help='Path to kernelcache.release.n88 (extracted if not provided)')
    parser.add_argument('--work-dir', default='work/mkxnu', help='Working directory')
    args = parser.parse_args()

    os.makedirs(args.work_dir, exist_ok=True)
    os.makedirs(os.path.dirname(args.output), exist_ok=True)

    # Extract from IPSW if needed
    if not args.kernelcache:
        args.kernelcache = extract_kernelcache(args.ipsw, args.work_dir)
    if not args.dtb:
        # Extract DTB from IPSW
        import zipfile
        with zipfile.ZipFile(args.ipsw, 'r') as z:
            for name in z.namelist():
                if 'DeviceTree' in name and 'n88ap' in name:
                    dtb_path = os.path.join(args.work_dir, 'DeviceTree.n88ap.img3')
                    with open(dtb_path, 'wb') as f:
                        f.write(z.read(name))
                    args.dtb = dtb_path
                    break

    if not args.kernelcache or not args.dtb:
        print("ERROR: Could not extract kernelcache or DTB from IPSW")
        sys.exit(1)

    print(f"Kernelcache: {args.kernelcache}")
    print(f"DTB: {args.dtb}")

    # Parse kernelcache
    segments, entry = parse_macho_kernelcache(args.kernelcache)
    print(f"Entry point: 0x{entry:x}")
    for seg in segments:
        print(f"  {seg['name']}: va=0x{seg['vmaddr']:x} size=0x{seg['vmsize']:x}")

    # Apply patches to kernel segments (simplified)
    # In reality, we'd patch the Mach-O segments directly

    # Create FIT image
    boot_args = "op2_deadline=30 console=uart rd=md0"
    create_fit_image(segments, args.dtb, args.output, entry, boot_args)
    print(f"FIT image written to {args.output}")

if __name__ == '__main__':
    main()