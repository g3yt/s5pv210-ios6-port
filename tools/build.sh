#!/bin/bash
# build.sh - Master build script for S5PV210 iOS 6.1.6 port
# Usage: ./build.sh [smoke-a|smoke-b|smoke-c|all]
# PIT: KERNEL partition = 30 blocks × 256 sectors × 512 bytes = 3,932,160 bytes
# Only KERNEL partition is flashed; RECOVERY stays stock; no MISC/BCB

set -e

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
WORK_DIR="$(cd "$(dirname "$SCRIPT_DIR")" && pwd)"
OUT_DIR="$WORK_DIR/out"
SHIM_DIR="$WORK_DIR/shim"
TOOLS_DIR="$WORK_DIR/tools"

IPSW_PATH="${IPSW:-$WORK_DIR/iPhone2,1_6.1.6_10B500_Restore.ipsw}"

# KERNEL partition capacity from PIT (verified from device)
KERNEL_PARTITION_MAX_SIZE=3932160  # 30 * 256 * 512

mkdir -p "$OUT_DIR"

print_usage() {
    echo "Usage: $0 [smoke-a|smoke-b|smoke-c|all]"
    echo ""
    echo "Environment variables:"
    echo "  IPSW=path/to/iPhone2,1_6.1.6_10B500_Restore.ipsw"
    echo ""
    echo "Targets:"
    echo "  smoke-a   - Build minimal smoke zImage, COUNT=0x04000000 (~short delay)"
    echo "  smoke-b   - Build minimal smoke zImage, COUNT=0x10000000 (~4x delay)"
    echo "  smoke-c   - Build zImage-style header fallback (COUNT=0x04000000, padded to 512)"
    echo "  all       - Build all three smoke images"
}

smoke_test() {
    local image="$1"
    echo "=== Smoke test: KERNEL partition capacity ==="
    if [ ! -f "$OUT_DIR/$image" ]; then
        echo "ERROR: $image not found."
        exit 1
    fi

    local size=$(stat -c%s "$OUT_DIR/$image" 2>/dev/null || stat -f%z "$OUT_DIR/$image")
    echo "$image size: $size bytes"
    echo "KERNEL partition limit: $KERNEL_PARTITION_MAX_SIZE bytes"

    if [ "$size" -gt "$KERNEL_PARTITION_MAX_SIZE" ]; then
        echo "FAIL: $image ($size bytes) exceeds KERNEL partition ($KERNEL_PARTITION_MAX_SIZE bytes)"
        exit 1
    fi

    local pct=$((size * 100 / KERNEL_PARTITION_MAX_SIZE))
    echo "PASS: $image fits ($pct% used)"
}

# Main
case "${1:-all}" in
    smoke-a)
        echo "=== Building S5PV210 Smoke-A (COUNT=0x04000000) ==="
        cd "$SHIM_DIR"
        make clean
        make smoke_a.bin
        make install
        echo "Smoke-A built: $OUT_DIR/smoke_a.bin"
        smoke_test smoke_a.bin
        ;;
    smoke-b)
        echo "=== Building S5PV210 Smoke-B (COUNT=0x10000000) ==="
        cd "$SHIM_DIR"
        make clean
        make smoke_b.bin
        make install
        echo "Smoke-B built: $OUT_DIR/smoke_b.bin"
        smoke_test smoke_b.bin
        ;;
    smoke-c)
        echo "=== Building S5PV210 Smoke-C (zImage-style header, COUNT=0x04000000) ==="
        cd "$SHIM_DIR"
        make clean
        make smoke_c.bin
        make install
        echo "Smoke-C built: $OUT_DIR/smoke_c.bin"
        smoke_test smoke_c.bin
        ;;
    all)
        echo "=== Building all S5PV210 smoke images ==="
        cd "$SHIM_DIR"
        make clean
        make smoke_a.bin smoke_b.bin smoke_c.bin
        make install
        echo "Smoke-A built: $OUT_DIR/smoke_a.bin"
        echo "Smoke-B built: $OUT_DIR/smoke_b.bin"
        echo "Smoke-C built: $OUT_DIR/smoke_c.bin"
        smoke_test smoke_a.bin
        smoke_test smoke_b.bin
        smoke_test smoke_c.bin
        ;;
    *)
        print_usage
        exit 1
        ;;
esac