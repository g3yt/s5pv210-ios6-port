# Recovery Procedure for GT-I9000 (S5PV210)

## Stock Firmware for Kernel Backup & Recovery

**File**: `GT-I9000XXJVP_GT-I9000XXJVP_XSE.tar.md5` (or similar GT-I9000_XWJVP variant)
**Source**: samfw.com → Samsung Galaxy S GT-I9000 → Firmware archive
**Download**: https://samfw.com/archives/Samsung/Galaxy-S/GT-I9000

**⚠️ Download and verify this firmware BEFORE the first flash.** You need the stock `zImage` from the BOOT partition to restore the KERNEL partition if our custom zImage fails to boot.

### Firmware Contents (4-file Odin package)

| Component | Flash Filename | Partition (PIT Entry) | Source |
|-----------|----------------|----------------------|--------|
| **BOOT** | `zImage` | KERNEL (Entry #6) | Stock Linux kernel zImage |
| **RECOVERY** | `zImage` | RECOVERY (Entry #7) | Stock Linux recovery zImage |
| **SYSTEM** | `factoryfs.rfs` | FACTORYFS (Entry #8) | Root filesystem |
| **MODEM** | `modem.bin` | MODEM (Entry #11) | Baseband firmware |
| **EFS** | `efs.rfs` | EFS (Entry #2) | Calibration data — NEVER FLASH |
| **PARAM** | `param.lfs` | PARAM (Entry #5) | Boot params — NEVER FLASH |
| **SBL1** | `sbl.bin` | SBL (Entry #3) | Secondary bootloader — NEVER FLASH |
| **SBL2** | `sbl.bin` | SBL2 (Entry #4) | Secondary bootloader — NEVER FLASH |
| **PIT** | (embedded) | PIT (Entry #1) | Partition table — NEVER FLASH |

**Kernel backup** = the `zImage` from the BOOT partition (extracted from `.tar.md5`).

**Note**: The exact filename and version vary by region (XWJVP, XXJVP, etc.). Any GT-I9000 stock firmware with a BOOT partition zImage will work for KERNEL partition restore.

---

## Verification Steps (Do BEFORE First Flash)

### 1. Download Firmware

```bash
# Download from samfw.com
# File: GT-I9000_XXJVP_GT-I9000XXJVP_XSE.tar.md5 (or similar)
# Verify the .md5 checksum matches what samfw.com reports
```

**Checksum verification**: The `.tar.md5` file's name contains an MD5 hash. Verify it matches:
```bash
md5sum GT-I9000_*.tar.md5
# Compare with the hash on samfw.com download page
```

### 2. Extract Stock Kernel zImage

```bash
mkdir -p firmware_stock
tar -xf GT-I9000_*.tar.md5 -C firmware_stock

# List contents - should contain zImage (BOOT), zImage (RECOVERY),
# factoryfs.rfs, modem.bin, efs.rfs, param.lfs, sbl.bin
ls -la firmware_stock/

# The BOOT partition zImage is our kernel backup
cp firmware_stock/zImage backup/zImage_stock_boot
sha256sum backup/zImage_stock_boot
# Record SHA256: ________________________________________

# Verify it's a valid ARM zImage
file backup/zImage_stock_boot
# Expected: "Linux kernel ARM boot executable zImage (little-endian)"
```

### 3. Backup Critical Partitions (BEFORE FIRST CUSTOM FLASH)

```bash
# Put device in Download Mode: Vol Down + Home + Power (hold until blue screen)

# Save PIT
heimdall download-pit --output backup/i9000.pit

# Backup critical partitions (cannot be recovered from stock firmware alone)
# NOTE: Heimdall cannot dump partitions on this device. The stock firmware
# .tar.md5 IS the backup source for BOOT/RECOVERY/SYSTEM/MODEM.
# EFS, PARAM, SBL1, SBL2, PIT cannot be backed up with Heimdall dump.
```

**Heimdall limitation**: `heimdall dump` does not work on GT-I9000 (confirmed during testing). The only backup source for partitions is the stock firmware `.tar.md5` file.

---

## Recovery Flash Procedure

### If Bad Boot (device won't boot, stuck at logo, etc.)

1. **Enter Download Mode**: Vol Down + Home + Power (hold until blue screen)

2. **Flash Stock KERNEL Only** (restores stock Linux kernel):
   ```bash
   # Heimdall (Linux/macOS)
   heimdall flash --KERNEL backup/zImage_stock_boot

   # Odin (Windows)
   # AP/PDA = backup/zImage_stock_boot (or firmware_stock/zImage)
   # Check: "Auto Reboot", "F. Reset Time"
   # Click Start
   ```

3. **If KERNEL flash fails or device still broken**, flash full 4-file stock firmware:
   ```bash
   # Odin:
   #   BOOT = firmware_stock/zImage
   #   RECOVERY = firmware_stock/zImage (RECOVERY partition)
   #   SYSTEM = firmware_stock/factoryfs.rfs
   #   MODEM = firmware_stock/modem.bin
   #   (Leave EFS, PARAM, SBL1, SBL2, PIT unchecked)
   
   # Heimdall:
   heimdall flash \
     --KERNEL firmware_stock/zImage \
     --RECOVERY firmware_stock/zImage \
     --SYSTEM firmware_stock/factoryfs.rfs \
     --MODEM firmware_stock/modem.bin
   ```

---

## What We Flash vs. What Stays Stock

| Partition | Our Custom Flash | Stock Recovery |
|-----------|------------------|----------------|
| **KERNEL** | Our zImage (shim + XNU FIT) | Stock Linux zImage |
| **RECOVERY** | **NEVER FLASH** — stays stock | Stock Linux recovery zImage |
| SYSTEM | Later (rootfs) | factoryfs.rfs |
| MODEM | Never | modem.bin |
| EFS | **NEVER** | efs.rfs (backup critical!) |
| PARAM | **NEVER** | param.lfs (backup critical!) |
| SBL1/SBL2 | **NEVER** | sbl.bin (backup critical!) |
| PIT | **NEVER** | (backup critical!) |

**No MISC partition exists** — no BCB mechanism. Recovery mode selected via hardware keys (Vol Up + Home + Power) or PMU INFORM cookies.

---

## Emergency Contacts

- **Download Mode**: Always works (Vol Down + Home + Power)
- **Recovery Mode**: Vol Up + Home + Power (stock recovery)
- **Stock firmware source**: samfw.com (free, no login)
- **XDA thread**: "GT-I9000 Original Firmware" for alternatives