# Plan — iOS 6.1.6 (n88ap / iPhone2,1 / 10B500) port to GT-I9000 (S5PV210)

## Target device

- Samsung Galaxy S GT-I9000
- SoC: Samsung S5PV210 (Hummingbird), ARM Cortex-A8
- DRAM: bank[0] at 0x30000000 (80 MB), bank[1] at 0x40000000 (256 MB)
- PHYS_OFFSET = 0x30000000
- PIT Entry #6: KERNEL partition = 30 blocks × 256 sectors × 512 bytes = 3,932,160 bytes
- Only KERNEL partition is flashed; RECOVERY stays stock; no MISC/BCB partition

## GitHub repo

- https://github.com/g3yt/s5pv210-ios6-port (remote: origin, branch: main)

## Source

- IPSW: `iPhone2,1_6.1.6_10B500_Restore.ipsw` (iPhone 3GS, iOS 6.1.6)
- Kernel: `kernelcache.release.n88` (IMG3-wrapped, AES-128 encrypted, ~6.3 MB)
- DeviceTree: `DeviceTree.n88app.img3` (IMG3-wrapped, ~58.9 KB)
- Neither fits in the 3.9 MB KERNEL partition → multi-stage load assumed

## 7 milestones

| Milestone | Goal | Status |
|-----------|------|--------|
| 1 | Toolchain + build system (arm-none-eabi, Makefile, boot_image.py) | Done |
| 2 | First code execution via smoke test (delay → WDT reset), KERNEL partition only | In progress |
| 3 | Framebuffer console output via FIMD0 | Pending |
| 4 | DRAM init + serial/UART debugging (or alternative observability) | Pending |
| 5 | Multi-stage kernel loader (decompress + jump to XNU) | Pending |
| 6 | Boot iOS kernelcache on S5PV210 | Pending |
| 7 | Full iOS 6.1.6 userspace | Pending |

## Current focus — Milestone 2

### Smoke path (verified)

- `work/shim/smoke.S` — pure assembly, 80 bytes: register countdown (1000×1000) → WDT warm reset → halt
- `work/shim/smoke_long.S` — same, 8000×8000 loops (~8 s) for reboot-interval variability test
- `work/shim/Makefile` — builds shim.bin, smoke.bin, smoke_long.bin; install path fixed to `../out`
- `work/tools/build.sh` — targets: shim, mkxnu, zimage, smoke, smoke-long, all
- `work/tools/boot_image.py` — raw zImage concatenation; accepts /dev/null for smoke (no FIT)
- `work/out/zImage_smoke` — 80 bytes, 0% of KERNEL partition ✓
- `work/out/zImage_smoke_long` — 80 bytes ✓

### objdump verification

`zImage_smoke` disassembly:
- Offset 0: `mov r0, #0` — entry code starts at offset 0
- All branches PC-relative (`bne`, `b`); no absolute branches or link-time addresses
- Literal-pool load for WDT base 0xE2700000 at offset 0x4c
- WDT reset sequence: WTCON=0, WTDAT=0x8000, WTCNT=0x8000, WTCON=0x8021
- Offset 0x48: `b .` — infinite halt
- Position-independent: safe to load at any KERNEL partition address

### Pending deliverables (this session)

- [x] Heimdall flash command (KERNEL only, no --repartition) → RECOVERY.md
- [x] Expected phone behavior per image → RECOVERY.md
- [x] Recovery steps → RECOVERY.md
- [ ] Decrypt kernelcache.release.n88 + DeviceTree.n88app.img3 (AES-128, IMG3) — keys from The Apple Wiki (not yet fetched)
- [ ] Build full zImage with decrypted kernelcache FIT — blocked by 6.3 MB > 3.9 MB KERNEL limit

### Old files removed

- `work/shim/smoke_entry.S` — replaced by pure-assembly smoke.S
- `work/shim/smoke_shim.c`, `work/shim/smoke_shim.bin` — not present in this workspace

## Register addresses (verified from s5pv210-linux-froyo commit 5478c69)

- WDT base: 0xE2700000; WTCON=0x00, WTDAT=0x04, WTCNT=0x08
- WDT reset sequence verified from cpuidle.c:315-321
- PMU INFORM at SYSCON+0xF000 = 0xE01F0000-0xE01F001C; INFORM7 used for breadcrumbs (Samsung uses INFORM0-2; INFORM6 used by kernel_sec_debug.c; INFORM7 unused by Samsung)
- FIMD0 base: 0xF8000000
- SYSCON base: 0xE0100000

## Observability (no UART adapter available)

5 non-UART channels:
1. PMU INFORM breadcrumbs (INFORM7)
2. Reserved RAM log
3. Framebuffer text (FIMD0)
4. Backlight on/off
5. Vibrator (coarse signal)

## Constraints

- No shims, no fakes — real hardware behavior only
- Safety first: never flash to partitions other than KERNEL; never use --repartition
- RECOVERY.md must exist before any flash command is issued (it does)
- Stock firmware .md5 must be verified before first flash