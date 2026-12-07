# Recovery — Samsung Galaxy S GT-I9000 (S5PV210)

Purpose: return the phone to a known-good state after flashing test kernels to the KERNEL partition. RECOVERY partition is never touched; only KERNEL is flashed. No `--repartition` is ever used.

## Smoke image checksums (compute before flashing, compare after)

| Image | Size | SHA-256 | First 16 bytes |
|-------|------|---------|----------------|
| `smoke_a.bin` (COUNT=0x04000000) | 60 B | `8dc2f7a35b851492caa7b706acfb00c519b87dde1b6bf763879093140b4d0860` | `d3f0 21e3 0113 a0e3 0110 51e2 fdff ff1a` |
| `smoke_b.bin` (COUNT=0x10000000, 4x) | 60 B | `cfef2872ba4b4d4d69216b4753d0fe3d654387676636727927cffd75c7d0046d` | `d3f0 21e3 0112 a0e3 0110 51e2 fdff ff1a` |
| `smoke_c.bin` (zImage-style header, COUNT=0x04000000) | 516 B | `7bc561761773a7db7f4b81f2f4690f7863a29682363e43afcae1470cf34ecd05` | `0e00 00ea 0000 0000 0000 0000 0000 0000` |
| `smoke_d.bin` (direct DRAM write to 0x30100000) | 76 B | `b5a921255b1663ea9296efda330626d664c86155bfa263e41c98f56674d53e24` | `d3f0 21e3 3830 9fe5 ff58 a0e3 016b a0e3` |
| `smoke_e.bin` (FIMD0 config + framebuffer fill) | 104 B | `dc7971536adb1d71937273d50bced84a672dfbb4df005558a5c272a9c9352e5b` | `d3f0 21e3 5030 9fe5 5040 9fe5 0040 83e5` |
| `smoke_f.bin` (FIMD0 config + fill + long delay before WDT) | 116 B | `c03b8185ff981577b3a280c0f250514207dfcff240eec1259ada8a700999c5ab` | `d3f0 21e3 5c30 9fe5 5c40 9fe5 0040 83e5` |
| `smoke_g.bin` (PMU INFORM7 breadcrumb write, 0xDEADBEEF) | 68 B | `caeeeeb842b31fd15d5fa1e4125fd5c5c89dc9c59b512d94a8ac953939813fd1` | `d3f0 21e3 2c30 9fe5 2c40 9fe5 0040 83e5` |
| `smoke_g_reader.bin` (PMU INFORM7 breadcrumb reader) | 96 B | `88038cfaf143567bb8dab10f263638e54b415589b1903cfb31d07ae2ebc2b239` | `d3f0 21e3 4830 9fe5 0040 93e5 4450 9fe5` |

Verify with: `shasum -a 256 smoke_a.bin smoke_b.bin smoke_d.bin smoke_e.bin smoke_f.bin smoke_g.bin smoke_g_reader.bin`

## Stock firmware (backup source) — filename NOT verified by me

- I cannot verify a filename — I have not accessed samfw.com and no firmware file is in this workspace.
- **Your steps:**
  1. Find your phone's current build: Settings > About phone > Baseband version / Build number. Or read it from the Download Mode screen (yellow text at top).
  2. Search for that exact build on samfw.com (your choice of source — not verified by me).
  3. Download the `.tar.md5` for that build.
  4. Verify its MD5 checksum matches the published value on samfw.com.
  5. Extract `zImage` from the archive: `tar -xf firmware.tar.md5` → find `zImage` → copy to `firmware_stock/zImage`.
- Source is your choice, not verified by me.

## Download Mode (Odin/Heimdall) — assumed

Hold **Volume Down + Home + Power** while the phone is off until the yellow warning triangle appears, then press Volume Up to enter Download Mode. The phone shows a yellow "Downloading..." screen with a PC cable graphic.

## Heimdall commands

Flash a test kernel to KERNEL only (no repartition):

```bash
heimdall flash --KERNEL work/out/smoke_a.bin
```

Flash the longer-delay smoke kernel:

```bash
heimdall flash --KERNEL work/out/smoke_b.bin
```

Flash the zImage-header fallback:

```bash
heimdall flash --KERNEL work/out/smoke_c.bin
```

Restore the stock kernel (recovery):

```bash
heimdall flash --KERNEL firmware_stock/zImage
```

Extract `zImage` from the stock `.tar.md5` with `tar -xf` before flashing.

**Do NOT use `--repartition`.** The PIT is preserved; only the KERNEL partition (PIT Entry #6, 30 blocks × 256 sectors × 512 bytes = 3,932,160 bytes) is overwritten.

## Heimdall limitations — assumed

- `heimdall download-pit` (dump PIT) does not work reliably on this device.
- `heimdall print-pit` may also fail.
- If Heimdall fails to detect the phone, try Odin (Windows) as an alternative flasher.

## Odin alternative — assumed

If Heimdall is unavailable, use Odin (Windows): place the `zImage` in the "AP"/"PDA" slot, ensure "Auto Reboot" and "F. Reset Time" are as desired, click Start. Only flash to KERNEL/AP — do not select other partitions.

## Expected phone behavior per image — assumed

| Image | Expected behavior |
|-------|-------------------|
| `smoke_a.bin` (60 B, COUNT=0x04000000) | Samsung logo → black screen → reboot after delay (WDT warm reset). Repeats in a boot loop. Confirms code executes at the KERNEL load address and WDT reset works. Delay not measured in seconds. |
| `smoke_b.bin` (60 B, COUNT=0x10000000, 4x iterations) | Same as smoke_a but with ~4x longer delay before WDT reset. If reboot interval matches ~4x, the reset is from our WDT sequence, not a leftover bootloader watchdog. |
| `smoke_c.bin` (516 B, zImage-style header, COUNT=0x04000000) | Same as smoke_a but with a zImage-style header (magic 0x016F2818 at offset 0x24, padded to ~512 bytes). Use if the SBL rejects bare smoke_a/smoke_b. Header format is assumed, not verified from any source. |
| `smoke_d.bin` (76 B, direct DRAM write to 0x30100000) | Samsung logo → black screen → reboot after delay (WDT warm reset). Confirms direct DRAM writes work at handoff. |
| `smoke_e.bin` (104 B, FIMD0 config + framebuffer fill) | Samsung logo → black screen → reboot after delay (WDT warm reset). Confirms FIMD0 register writes work at handoff. Red screen not reported — framebuffer visibility uncertain. |
| `smoke_f.bin` (116 B, FIMD0 config + fill + long delay before WDT) | Samsung logo → black screen → red screen (if framebuffer visible) → reboot after longer delay (WDT warm reset). The delay (COUNT=0x40000000, 16x smoke_a) gives time to observe red before reboot. Confirms FIMD0 config + framebuffer write + sustained display work at handoff. |
| `smoke_g.bin` (68 B, PMU INFORM7 breadcrumb write) | Samsung logo → standard reboot loop. Confirms write to 0xE010F01C doesn't hang. Breadcrumb write itself works. |
| `smoke_g_reader.bin` (96 B, PMU INFORM7 breadcrumb reader) | Samsung logo → slower reboot loop. Reader took long delay path — did NOT read back 0xDEADBEEF. Either INFORM7 doesn't survive WDT reset, SBL reinitializes PMU on boot, or address is wrong. |

## Recovery steps (if the phone won't boot) — assumed

1. Power off the phone.
2. Boot into Download Mode: Volume Down + Home + Power, then Volume Up.
3. Connect to PC via USB.
4. Verify detection: `heimdall detect` (or Odin shows a COM port).
5. Flash the stock kernel: `heimdall flash --KERNEL firmware_stock/zImage`.
6. The phone should reboot to the stock Samsung boot animation.

## Before the first flash

1. Find your phone's build number (Settings > About phone, or Download Mode screen).
2. Search for that exact build on samfw.com (your choice of source — not verified by me).
3. Download the `.tar.md5`, verify its MD5 checksum.
4. Extract `zImage` to `firmware_stock/zImage`.
5. Test `heimdall detect` with the phone in Download Mode.
6. Only then flash `smoke_a.bin` to KERNEL.

## Observation sheet

See `OBSERVE.md` — fill it in during the test and report back.

No flash command has been issued yet. This document must exist (it does) before any flashing occurs.