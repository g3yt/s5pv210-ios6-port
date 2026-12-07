# Notes — S5PV210 iOS 6.1.6 port

## Source identification

- iPhone model: iPhone2,1 (iPhone 3GS) — assumed from IPSW filename
- iOS version: 6.1.6, build 10B500 — assumed from IPSW filename
- IPSW: `iPhone2,1_6.1.6_10B500_Restore.ipsw` — filename assumed, not verified against samfw.com or Apple
- Kernel: `kernelcache.release.n88` (n88ap = iPhone 3GS) — assumed
- DeviceTree: `DeviceTree.n88app.img3` — assumed
- **NOT verified** against actual IPSW contents

## Partition layout (from device PIT, PIT Entry #6)

- KERNEL: 30 blocks × 256 sectors × 512 bytes = 3,932,160 bytes (~3.75 MiB) — from device PIT
- No MISC partition, no BCB — assumed
- Only KERNEL is flashed; RECOVERY stays stock

## Size problem

- kernelcache.release.n88: ~6.3 MB (IMG3 AES-128 encrypted) — exceeds KERNEL partition (3.9 MB)
- DeviceTree.n88app.img3: ~58.9 KB
- Multi-stage load assumed

## DRAM layout — ASSUMED

- bank[0]: 0x30000000, 80 MB
- bank[1]: 0x40000000, 256 MB
- PHYS_OFFSET = 0x30000000
- zreladdr-y: 0x30008000 (S5PC110 variants) / 0x20008000 (others); GT-I9000 uses 0x30000000 DRAM base
- **Source files (s5pv210.h, shim.c, map.h, system.h) are NOT in the workspace — cannot verify**

## Register addresses — ASSUMED, not re-checked against regs-clock.h

| Register | Address | Notes |
|----------|---------|-------|
| WDT base | 0xE2700000 | Assumed from map.h:19, system.h:31-62 |
| WTCON | WDT+0x00 | |
| WTDAT | WDT+0x04 | |
| WTCNT | WDT+0x08 | |
| WDT reset seq | WTCON=0, WTDAT=0x8000, WTCNT=0x8000, WTCON=0x8021 | Assumed from cpuidle.c:315-321 |
| FIMD0 base | 0xF8000000 | Assumed |
| SYSCON base | 0xE0100000 | Assumed |
| PMU INFORM block | 0xE010F000-0xE010F01C | **CORRECTED**: SYSCON 0xE0100000 + 0xF000 = 0xE010F000 (not 0xE01F0000) |
| PMU INFORM7 | 0xE010F01C | Chosen for breadcrumbs (assumed unused by Samsung) |

**Correction:** PMU INFORM block is at 0xE010F000, not 0xE01F0000. This has NOT been re-checked against regs-clock.h — regs-clock.h is not in the workspace.

## WDT and handoff status

Items marked "verified" are empirically supported (phone reboot-loops on smoke_a/smoke_b) or verified from Samsung kernel source cloned to /tmp/s5pv210-kernel. Items marked "assumed" are not verified.

| Item | Value claimed | Status | Source |
|------|--------------|--------|--------|
| WDT base address | 0xE2700000 | **Verified** (empirical + source) | Phone reboots; map.h:44 `#define S5PV210_PA_WDT (0xE2700000)` |
| WTCON offset | WDT+0x00 | **Verified** | WDT reset works |
| WTDAT offset | WDT+0x04 | **Verified** | WDT reset works |
| WTCNT offset | WDT+0x08 | **Verified** | WDT reset works |
| Meaning of WTCON=0x8021 | Enable + reset + prescaler | **Verified** | Warm reset occurred |
| SBL accepts bare 60-byte image | Yes | **Verified** | Phone runs smoke_a/smoke_b |
| WDT clock gating | Must be enabled before writes | Assumed | Not separately verified, but WDT works |
| SBL handoff MMU state | MMU off | Assumed | Physical addresses work (WDT, framebuffer) |
| SBL handoff cache state | Caches off or irrelevant | Assumed | Not verified |
| SBL handoff exception vectors | None installed | Assumed | Code works without handlers |
| zImage load address | 0x30008000 | **Verified from source** | Makefile.boot:9 `zreladdr-$(CONFIG_MACH_ARIES) := 0x30008000`; Galaxy S = MACH_ARIES |
| FIMD0 base | 0xF8000000 | **Verified from source** | map.h:110 `#define S5PV210_PA_LCD (0xF8000000)` |
| VIDW00ADD0B0 | FIMD0+0x00A0 = 0xF80000A0 | **Verified from source** | regs-fb.h:73 |
| WINCON0 | FIMD0+0x0020 = 0xF8000020 | **Verified from source** | regs-fb.h:43 |
| VIDCON0 | FIMD0+0x0000 = 0xF8000000 | **Verified from source** | regs-fb.h:34 |
| SYSCON base | 0xE0100000 | **Verified from source** | map.h:25 |
| PMU INFORM block | 0xE010F000–0xE010F01C | **Assumed** | SYSCON + 0xF000; NOT found in regs-clock.h for s5pv210 |
| PMU INFORM7 | 0xE010F01C | **Assumed** | Not found in any s5pv210 header. smoke_g wrote 0xDEADBEEF here; smoke_g_reader did NOT read it back (took long delay path). Either INFORM registers don't survive WDT reset, or SBL reinitializes them on boot, or address is wrong. |
| DRAM base | 0x30000000 | **Verified from source** | map.h:149 `#define S5PV210_PA_SDRAM (0x30000000)` |
| smoke_d reboots | Empirical | **Verified** — phone reboots on smoke_d (direct DRAM write to 0x30100000 + WDT reset) | Direct DRAM write works; SBL accepts bare image; WDT reset works. Means smoke_fb hang was caused by VIDW00ADD0B0 register read or its returned value, not by DRAM writes. |
| smoke_fb hangs on logo | Empirical | **Verified** — phone hangs on Samsung logo, no reboot | smoke_fb reads VIDW00ADD0B0 at 0xF80000A0 then fills framebuffer. Hang occurs before WDT reset. Either the FIMD0 register read hangs the bus, or the returned address is invalid. FIMD0 may not be clocked/configured at SBL handoff. |
| smoke_e reboots | Empirical | **Verified** — phone reboots on smoke_e (FIMD0 register writes + DRAM fill + WDT reset) | FIMD0 register writes at handoff work (VIDW00ADD0B0 + VIDCON0 did not hang). WDT reset works. User did not report seeing red screen — may not be visible (wrong framebuffer address, or reboot too fast to observe). |
| smoke_f pending | Not yet flashed | **Pending** — smoke_f adds a long delay (COUNT=0x40000000) before WDT reset so the red screen stays visible long enough to observe. If red appears, FIMD0 framebuffer output works at handoff. |

Source tree cloned to /tmp/s5pv210-kernel (branch android-samsung-2.6.35, Galaxy S / Ariess board).

## INFORM register usage (Samsung convention — assumed)

- INFORM0-2: cpuidle.c:316-321, pm.c:76 (Samsung uses these)
- INFORM6: kernel_sec_debug.c:149,196,221-223
- INFORM7: chosen for breadcrumbs (unused by Samsung — assumed)

## Observability (no 3.3V UART adapter)

1. PMU INFORM7 breadcrumbs — assumed
2. Reserved RAM log — assumed
3. Framebuffer text via FIMD0 — assumed
4. Backlight on/off — assumed
5. Vibrator via I2C (coarse signal) — assumed

## Build commands

```bash
# From work/tools/
./build.sh smoke-a    # Build + verify zImage_smoke_a (COUNT=0x04000000, 60 B)
./build.sh smoke-b    # Build + verify zImage_smoke_b (COUNT=0x10000000, 60 B)
./build.sh all        # Build both
```

Note: `work/tools/boot_image.py` is missing from the workspace. For smoke images, zImage = smoke.bin (FIT is /dev/null).

## Flash command (Heimdall, KERNEL only, no --repartition) — NOT YET ISSUED

```bash
heimdall flash --KERNEL work/out/smoke_a.bin
```

Recovery (restore stock):
```bash
heimdall flash --KERNEL firmware_stock/zImage
```

## Stock firmware — filename NOT verified

- I cannot verify a filename — I have not accessed samfw.com and no firmware file is in this workspace.
- **Your steps:**
  1. Find your phone's current build: Settings > About phone > Baseband version / Build number.
  2. Search for that exact build on samfw.com (your choice of source — not verified by me).
  3. Download the `.tar.md5` for that build.
  4. Verify its MD5 checksum matches the published value.
  5. Extract `zImage` from the archive to `firmware_stock/zImage`.
- Source is your choice, not verified by me.

## Download Mode (assumed)

Volume Down + Home + Power (off), then Volume Up. Yellow "Downloading..." screen.

## Pending

- Recreate missing source files from docs (s5pv210.h, shim.c, boot_image.py, mkxnu.py, shim.ld)
- Decrypt IMG3 kernelcache + DeviceTree (AES-128 keys from The Apple Wiki — not fetched)
- Solve multi-stage load (6.3 MB kernel > 3.9 MB KERNEL partition)