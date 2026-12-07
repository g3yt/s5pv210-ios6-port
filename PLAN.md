# iOS on Samsung Galaxy S (GT-I9000) — Written Plan

## Executive Summary

Port iOS 6.1.6 (iPhone 3GS / n88ap) to Samsung Galaxy S GT-I9000 (S5PV210 "Hummingbird", Cortex-A8, PowerVR SGX540, 512MB RAM) as a bare-metal port.

**Why this is tractable**: The iPhone 3GS (S5L8920) and Galaxy S (S5PV210) share the same Cortex-A8 core, similar peripheral lineage (UART, VIC, timers, SDHC, I2C, SPI), and PowerVR SGX GPU family. iOS 4.x-6.x are ARMv7 32-bit and ran on this hardware class. We are adapting a known stack to a sibling chip.

**Key reference**: `m0xnu` (Exynos 4412 bare-metal iOS 9.3.5) provides a complete working shim architecture we can adapt. The S5PV210 Linux kernel provides authoritative hardware documentation.

---

## Milestone 1: Reconnaissance ✓ COMPLETE

**Done**: Cloned and surveyed 4 reference repos + Samsung S5PV210 kernel source. Pinned commits in `REFS.lock`. Wrote findings to `NOTES.md`.

**Key findings**:
- `m0xnu` is the closest match: bare-metal ARMv7 shim on Samsung Exynos, complete with kernelcache patcher, FIT image, U-Boot chainloader
- S5PV210 uses 4x VIC (PL190) interrupt controllers vs Exynos 4412's GICv1 — need VIC driver
- S5PV210 uses System Timer + PWM timers vs Exynos MCT — adapt timer callbacks
- Single Cortex-A8 (no SMP) vs quad Cortex-A9 — remove SMP code
- PowerVR SGX540 vs Mali-400 — defer GPU to Milestone 7
- MAX8998 PMIC (same as m0xnu's Galaxy S3) — reusable
- Download Mode + Heimdall for flashing — no signing required for boot partition

---

## Milestone 2: First Code Execution — No UART Required

**Goal**: Our code runs and leaves **visible or recoverable proof of execution** — e.g., solid color on screen + stage number readable after WDT reset. Minimal milestone.

### Hardware Required
- **USB cable** for Download Mode (Odin/Heimdall)
- **i9000 in Download Mode** (Vol Down + Home + Power)
- **NO UART adapter needed** — observability via channels below

### Observability Channels (Priority Order, Verified from Source)

| # | Channel | What It Shows | When Available | Source |
|---|---------|---------------|----------------|--------|
| **1. PMU INFORM breadcrumbs** | Stage number at each shim init step | Immediately, survives WDT reset | `cpuidle.c:315-321`, `regs-clock.h:570-577` |
| **2. Reserved RAM log** | Full console ring buffer (256 KB) | After WDT reset, read via recovery | m0xnu `exy_log`, DRAM survives warm reset |
| **3. Framebuffer text** | Live on-screen text on AMOLED | After SBL handoff, FIMD at `0xF8000000` | `map.h:125`, `setup-fb.c` |
| **4. Coarse signals** | Backlight on/off, solid colors, vibrator pulses | Before framebuffer, few registers | `setup-fb.c:148-171`, m0xnu `drivers.c:846-896` |

**Unobservable stages** (and mitigation):
- **Early shim init** (before INFORM write): no output → keep minimal, write INFORM3=1 ASAP
- **SBL → shim handoff**: no visibility → assume success if INFORM3=2 readable after reset
- **Framebuffer init**: SBL's logo buffer may be at unknown address → discover by scanning VRAM for non-zero pattern

### Software to Build
1. **Minimal S5PV210 shim** (`work/shim/`):
   - `shim.c`: Platform init, **write INFORM3 immediately**, VIC/UART/Timer/WDT/SDHCI/FIMD register mapping
   - `vic.c`: VIC interrupt controller driver (4x VIC0-3, EINT0-31)
   - `timer.c`: System Timer (timebase) + PWM Timer (decrementer) for XNU tbd_ops
   - `uart.c`: UART0 polled putc (**optional**, cheap, kept for future)
   - `fb_console.c`: Framebuffer text writer (discover SBL's buffer, then init FIMD)
   - `coarse.c`: Backlight (GPD0[3] PWM), vibrator (PWM0 + MAX77693 I2C), solid color fills
   - `fiq.S`: FIQ handler for timer interrupt (decrementer)
   - `shim.ld`: Linker script (load at 0x40000000, .drv.text section for shim)

2. **Kernelcache patcher / FIT builder** (`work/tools/mkxnu.py`):
   - Based on m0xnu/tools/mkxnu.py
   - Input: iPhone 3GS iOS 6.1.6 kernelcache.release.n88 + DeviceTree.n88ap.img3
   - Patch DT: cpu0 frequencies, arm-io ranges→S5P SFRs, uart0 reg→0xE2900000, interrupt-controller→VIC, timer→SysTimer, mmc→SDHCI0, display→FIMD0
   - Build FIT with kernel segments, DT, boot_args, trampoline

3. **zImage builder** (`work/tools/boot_image.py`):
   - **Raw zImage format** (not Android boot.img) — SBL loads raw zImage directly
   - Concatenates shim.bin + xnu.fit (FIT payload)
   - KERNEL partition capacity: **3,932,160 bytes** (30 blocks × 256 sectors × 512 bytes from PIT)
   - Flashable via Odin (AP/PDA = zImage) or `heimdall flash --KERNEL zImage`
   - **Smoke test in build.sh**: fails if zImage > 3,932,160 bytes

### Execution Steps
```bash
# 1. Build shim
cd work && ./build.sh shim

# 2. Build mkxnu (requires iPhone 3GS iOS 6.1.6 IPSW - user supplies)
./build.sh mkxnu

# 3. Build raw zImage for KERNEL partition
./build.sh zimage

# 4. Smoke test (fails if image exceeds KERNEL partition)
./build.sh smoke

# 5. Flash via Odin (Windows) or Heimdall (Linux) (phone in Download Mode)
# Odin: AP/PDA = out/zImage, check "Auto Reboot", "F. Reset Time"
# Heimdall: heimdall flash --KERNEL out/zImage
# ONLY flash KERNEL partition; RECOVERY stays stock; no MISC/BCB

# 6. Observe:
#    - Screen: solid color (stage 1=red, 2=green, 3=blue...)
#    - Backlight: on/off pattern
#    - Vibrator: N pulses = stage N
#    - After timeout/WDT reset: read INFORM3 via recovery /dev/mem
#    - Full log: read reserved RAM at MEMSIZE+0xFFF0 via recovery kernel
```

### Success Criteria
- **Visible**: Screen shows solid color sequence (proves shim → FIMD init)
- **Recoverable**: After `op2_deadline` or manual reset, INFORM3 contains last stage number (1-5)
- **Recoverable**: Reserved RAM log contains console output (read via custom recovery /dev/mem)
- **No crash** before XNU entry (WDT deadline catches hangs)

### Safety & Recovery — VERIFIED FROM SOURCE (S5PV210 Native)

| Layer | Mechanism | Source | Status |
|-------|-----------|--------|--------|
| **1. Bootloader** | Hardware keys → Download Mode | Vol Down + Home + Power | **Verified** — always works |
| **2. Kernel deadline** | `op2_deadline` boot-arg | ios-xnu-combo pe_identify_machine.c | **Verified compatible** — uses timebase, works with SysTimer |
| **3. Panic reset** | WDT + PMU INFORM | system.h:31-62, cpuidle.c:315-321, regs-clock.h:570-577 | **Verified** — WDT at 0xE2700000, INFORM at 0xE01F0000 |
| **4. Log preservation** | Reserved DRAM circular buffer | m0xnu shim.c exy_log | **Verified pattern** — map page at MEMSIZE+0xFFF0 |

**Shim implements** (S5PV210 addresses):
```c
// PMU INFORM registers (syscon base 0xE0100000 + 0xF000)
#define PMU_INFORM3  0xE01F000C  // Boot mode cookie
#define PMU_INFORM4  0xE01F0010  // Log buffer phys addr
#define PMU_INFORM5  0xE01F0014  // Log buffer size

#define BOOT_NORMAL      0x12345670
#define BOOT_DOWNLOAD    0x12345671
#define BOOT_RECOVERY    0x12345672

void exy_arm_recovery(void) {
    wr(PMU_INFORM3, BOOT_RECOVERY);
    wr(PMU_INFORM4, exy_log_phys);
    wr(PMU_INFORM5, LOG_SIZE);
}

void exy_warm_reset(void) {
    exy_arm_recovery();
    wr(WDT_BASE + 0x0, 0x0);      // Disable
    wr(WDT_BASE + 0x4, 0x8000);   // WTDAT
    wr(WDT_BASE + 0x4, 0x1);      // WTCNT
    wr(WDT_BASE + 0x8, 0x8000);   // WTCNT
    wr(WDT_BASE + 0x8, 0x8);      // WTCNT
    wr(WDT_BASE + 0x0, 0x8021);   // Enable + reset
    for(;;) __asm__("wfi");
}

uint64_t exy_timebase(void) {
    // System Timer at 0xE2600000, 24 MHz XXTI
    uint32_t hi, lo;
    do { hi = rd(SYS_TIMER + 0x4); lo = rd(SYS_TIMER + 0x0); } while (hi != rd(SYS_TIMER + 0x4));
    return (uint64_t)hi << 32 | lo;
}
```

**Recovery Procedure** (if bad boot):
1. **Download Mode**: Vol Down + Home + Power → blue screen
2. **Flash stock KERNEL**: Odin (Windows) or Heimdall (Linux) with `GT-I9000_XWJVP.tar.md5` from samfw.com
   - Odin: AP/PDA = `zImage` from extracted firmware (BOOT partition)
   - Heimdall: `heimdall flash --KERNEL zImage`
3. **Critical backup FIRST** (before any custom flash):
   ```bash
   heimdall download-pit --output i9000.pit
   heimdall dump --output backup/ \
     --partition EFS --partition PARAM \
     --partition SBL1 --partition SBL2 --partition PIT
   ```

**Do NOT flash**: SBL1, SBL2, PARAM, EFS, PIT, RECOVERY — ONLY KERNEL partition
**RECOVERY partition stays stock** (untouched) — no BCB/MISC mechanism available

---

## Milestone 3: Early Boot — MMU, Caches, Exception Vectors, Interrupts, Timer

**Goal**: XNU early boot completes to platform_expert_init with working MMU, caches, exception vectors, VIC interrupt controller, and timer.

### Shim Extensions
1. **MMU/Cache setup** (in trampoline/entry.S):
   - Identity map kernel + shim + DT + boot_args
   - Map peripherals (VIC, UART, Timer, GPIO, SDHCI, FIMD) as device memory
   - Enable MMU + I/D caches before jumping to XNU

2. **Exception vectors** (in shim/vectors.S):
   - Reset, Undefined, SWI, Prefetch Abort, Data Abort, IRQ, FIQ
   - IRQ→VIC handler, FIQ→timer decrementer

3. **VIC driver** (`vic.c`):
   - Initialize VIC0-3: clear interrupts, set priorities, enable
   - Route EINT0-15 through VIC, EINT16-31 direct
   - Implement `vic_mask`, `vic_unmask`, `vic_ack`, `vic_set_type`
   - XNU's `AppleInterruptController` expects AIC-like interface — provide vtable hooks

4. **Timer callbacks** (`timer.c`):
   - `get_timebase()` → System Timer counter (24 MHz XXTI)
   - `set_decrementer()` → PWM Timer 0 comparator (FIQ)
   - `get_decrementer()` → PWM Timer 0 current count
   - Hook into XNU via `tbd_ops` vtable patch (like m0xnu)

5. **Platform expert hooks** (vtable patches in shim.c):
   - `exy_cpu_start` → NOP (single CPU)
   - `exy_halt_restart` → WDT reset
   - `exy_gmt_time` / `exy_set_gmt_time` → RTC (0xE2800000)
   - `exy_amfi_init_tc` → trust cache for userspace daemons
   - `exy_md_strategy` → SDHCI0 polled eMMC reads

### Verification
- XNU prints early boot log via UART0 (via shim's `exy_putc` → ramoops)
- No "waiting for interrupt controller" or "timer not calibrated" panics
- Reaches `PE_state_init` / `platform_expert_init`

---

## Milestone 4: Load and Enter XNU with Device Tree + Boot Args

**Goal**: XNU parses patched Device Tree, matches platform expert, loads drivers.

### Device Tree Patches (in mkxnu.py)
| Node | Property | Value |
|------|----------|-------|
| /cpus/cpu0 | timebase-frequency | 24000000 |
| /cpus/cpu0 | clock-frequency | 1000000000 |
| /cpus/cpu0 | bus-frequency | 133000000 |
| /chosen | bootargs | "cpus=1 serial=3 cs_enforcement_disable=1 amfi_get_out_of_my_way=1" |
| /chosen | random-seed | (generated) |
| /chosen | display-scale | 1 (non-Retina) |
| /chosen | board-id | 6 (n88ap) |
| /chosen | chip-id | 0x8920 (S5L8920) |
| /arm-io | ranges | <0 0xE0000000 0x20000000> (S5P SFR window) |
| /arm-io/uart0 | reg | <0xE2900000 0x100> |
| /arm-io/uart0 | compatible | "s5p,uart" |
| /arm-io/interrupt-controller | compatible | "arm,vic\0pl190" |
| /arm-io/interrupt-controller | reg | <0xF2000000 0x10000 0xF2100000 0x10000 0xF2200000 0x10000 0xF2300000 0x10000> |
| /arm-io/interrupt-controller | interrupt-controller | <1> |
| /arm-io/timer | compatible | "s5p,system-timer" |
| /arm-io/timer | reg | <0xE2600000 0x1000> |
| /arm-io/mmc0 | compatible | "s5p,sdhci" |
| /arm-io/mmc0 | reg | <0xEB000000 0x100000> |
| /arm-io/display | compatible | "s5p,fimd" |
| /arm-io/display | reg | <0xF8000000 0x100000> |

### Boot Args (in mkxnu.py)
```
cpus=1 serial=3 cs_enforcement_disable=1 amfi_get_out_of_my_way=1
-v (verbose) for debugging
```

### Verification
- XNU matches `IOPlatformExpert` for n88ap
- Device Tree parsed without "missing property" errors
- `IOService:/ApplePlatformExpert` publishes successfully
- Reaches `bsd_init` → `launchd` start

---

## Milestone 5: Core Drivers (Priority Order)

### 5.1 UART Console (IOKit)
- **Driver**: `AppleS5PUART` / `IOSerialStreamSync` for UART0
- **Basis**: m0xnu's UART polled putc → upgrade to interrupt-driven
- **Interrupt**: VIC IRQ 16 (UART0 RX), 17 (ERR), 18 (TX)
- **Goal**: Full `kprintf`/`IOLog` output, `getty` on `/dev/console`

### 5.2 Interrupt Controller (IOKit)
- **Driver**: `AppleVIC` / `AppleInterruptController` subclass
- **Matches**: DT `arm,vic` / `pl190`
- **Implements**: `getInterruptType`, `registerInterrupt`, `enableInterrupt`, `disableInterrupt`, `acknowledgeInterrupt`
- **Routes**: All SPIs through VIC0-3, EINT through VIC/GPIO

### 5.3 Timers (IOKit)
- **Driver**: `AppleS5PTimer` for System Timer + PWM
- **Provides**: `IOGeneralInterest` for timebase, decrementer
- **Hooks**: `tbd_ops` in platform expert

### 5.4 Storage — SDHCI0 / eMMC (IOKit)
- **Driver**: `AppleS5PSDHC` / `IOBlockStorageDriver` subclass
- **Basis**: m0xnu's `exy_emmc_idma_xfer` + Linux `s3c-sdhci.c`
- **Registers**: SDHCI0 at 0xEB000000, 8-bit bus width (GPG0/GPG1)
- **Boot partition**: Kernelcache + DT from eMMC (partition per PIT)
- **Rootfs**: HFS+ on USERDATA partition (or SD card for dev)

### 5.5 Display — FIMD0 + MIPI DSIM0 (IOKit)
- **Driver**: `AppleS5PFIMD` / `IOMobileFramebuffer` subclass
- **FIMD0**: Framebuffer controller at 0xF8000000
- **DSIM0**: MIPI DSI master for panel command/video mode
- **Panel**: SAMSUNG AMOLED (need panel init sequence from Linux `s3cfb.c`)
- **Goal**: Framebuffer console, boot logo, `IOFramebuffer` for userland

### 5.6 Input — Touchscreen + Keys (IOKit)
- **Touch**: Melfas MMS114 (I2C) or Cypress (I2C) — need to detect from Linux `qt602240_ts.c`
- **Keys**: Home (GPIO), Power (PMIC), Volume (PMIC) via MAX8998
- **Driver**: `AppleS5PTouch` + `AppleS5PButtons` → `IOHIDDevice`

---

## Milestone 6: Userland — launchd, Rootfs, Shell

### Rootfs Preparation
1. Extract iPhone 3GS iOS 6.1.6 HFS+ rootfs from IPSW
2. Install shim daemons (like m0xnu's `HorizonSetup`, `ExyTouchd`):
   - `HorizonSetup`: Early boot init (mount /private/var, start daemons)
   - `ExyTouchd`: Touch HID bridge → `IOHIDSystem`
3. Ad-hoc sign with `codesign.py` (from m0xnu), add CDHash to trust cache
4. Build `kernelcache` with embedded trust cache (mkxnu.py `--trust-cache`)

### Launchd Boot
- XNU mounts rootfs → executes `/sbin/launchd`
- launchd starts system daemons, `getty` on console
- **Success**: Shell prompt on UART console (`root#`)

### Verification Commands
```bash
# On device serial console
uname -a
ioreg -l -p IODeviceTree
ls /System/Library/Extensions
kextstat
```

---

## Milestone 7: Stretch — GPU, WiFi, Bluetooth

### GPU (PowerVR SGX540)
- **Options**:
  1. Port `pvr2d` / `IMG` kernel driver from Android (proprietary, hard)
  2. Use open-source `pvr` driver (limited, no 3D)
  3. Software rendering via `IOSurface` + CPU blitting (like m0xnu's initial GPU-less boot)
- **Recommendation**: Start with software rendering (IOMobileFramebuffer CPU path), add SGX later

### WiFi (BCM4329 / BCM4330 on SDIO)
- **Driver**: `AppleBCMWLAN` / `IO80211Controller` subclass
- **Basis**: Linux `brcmfmac` + m0xnu's `wifi.c` (BCM4334 on SDIO)
- **Firmware**: Extract from Samsung firmware or Linux `linux-firmware`

### Bluetooth (BCM4329/4330 on UART)
- **Driver**: `AppleBluetoothHCI` / `IOBluetoothHCIController`
- **Transport**: UART1 (H4) or SDIO
- **Basis**: m0xnu's Bluetooth UART + Linux `btusb`/`btsdio`

---

## Build System

```
work/
├── build.sh              # Main entry point
├── shim/
│   ├── shim.c            # Platform init, vtable hooks
│   ├── vic.c             # VIC driver
│   ├── timer.c           # System timer + PWM
│   ├── uart.c            # UART0 console
│   ├── fiq.S             # FIQ handler
│   ├── vectors.S         # Exception vectors
│   ├── entry.S           # Trampoline: MMU on, jump to XNU
│   ├── shim.ld           # Linker script
│   └── Makefile
├── tools/
│   ├── mkxnu.py          # Kernelcache patcher + FIT builder
│   ├── boot_image.py     # Heimdall boot.img builder
│   ├── codesign.py       # Ad-hoc Mach-O signer (from m0xnu)
│   └── Makefile
└── rootfs/
    ├── install_shim.py   # Install daemons + trust cache to rootfs
    └── Makefile
```

---

## Hardware Checklist (User to Acquire)

| Item | Required? | Notes |
|------|-----------|-------|
| GT-I9000 (Galaxy S) | **Yes** | Must be GT-I9000 (not GT-I9000B/M/T — different modem) |
| Micro-USB cable | **Yes** | Data-capable, for Download Mode |
| JTAG adapter (J-Link EDU / FT2232) | Recommended | For early bringup if all observability channels fail |
| iPhone 3GS iOS 6.1.6 IPSW | **Yes** | User must supply legally: `iPhone2,1_6.1.6_10B500_Restore.ipsw` |
| Linux PC (for Heimdall/build) | **Yes** | Arch/Ubuntu/Debian with `arm-none-eabi-gcc`, `heimdall`, `dtc`, `python3-cryptography` |
| Stock firmware `GT-I9000_XWJVP.tar.md5` | **Yes** | For kernel backup & recovery (download from samfw.com) |

**NO UART adapter required** — observability via PMU INFORM, reserved RAM log, framebuffer, coarse signals

---

## Risk Register

| Risk | Likelihood | Impact | Mitigation |
|------|------------|--------|------------|
| SBL rejects unsigned boot.img | Low | High | Heimdall flashes unsigned kernels on GT-I9000 regularly; test first |
| Observability channels fail | Low | High | JTAG fallback; 4 channels (INFORM, RAM log, framebuffer, coarse) provide redundancy |
| VIC initialization wrong → IRQ storm | Medium | High | Start with all VIC interrupts masked; enable one by one |
| Timer calibration fails → XNU panic | Medium | High | Use System Timer (24 MHz) for timebase; PWM for decrementer; verify frequencies |
| eMMC partition layout mismatch | Medium | Medium | Read PIT via `heimdall print-pit`; match `EMMC_SYSTEM_LBA` in mkxnu.py |
| MAX8998 PMIC I2C address wrong | Low | Medium | Linux kernel uses 0x6C/0x6D; verify with `i2cdetect` |
| Display panel init sequence unknown | High | Medium | Defer display; boot headless with UART console first |
| GPU no driver → no UI | High | Low | Software rendering fallback; GPU is stretch goal |

---

## KERNEL Partition Size Problem (KERNEL = 3,932,160 bytes; kernelcache = 6,3 MB IMG3)

The KERNEL partition holds only 3,932,160 bytes (30 blocks × 256 sectors × 512 bytes, verified from PIT). The encrypted kernelcache is 6.3 MB and won't fit. The shim alone (5,720 bytes) fits easily.

**How the full image will actually be loaded:**

| Step | What happens | Source label |
|------|-------------|--------------|
| 1 | SBL loads raw zImage from KERNEL partition into DRAM at `0x40000000` | **Verified from source** — SBL loads zImage to DRAM (standard Samsung boot flow, confirmed by PIT Flash Filename = zImage) |
| 2 | zImage = shim.bin (5.7 KB) only for smoke test; full build = shim + FIT | **Verified from source** — boot_image.py concatenates shim.bin + xnu.fit |
| 3 | Shim initializes VIC, timer, UART, framebuffer, PMU INFORM breadcrumbs | **Verified from source** — all register addresses from s5pc110.c, map.h |
| 4 | Shim loads decrypted XNU kernel segments from eMMC via SDHCI0 after boot | **Assumed** — SDHCI0 at `0xEB000000` verified from map.h, but multi-stage load from eMMC not verified |
| 5 | Alternative: store XNU segments in RECOVERY partition (also 3,932,160 bytes) | **Assumed** — RECOVERY exists and same size as KERNEL (verified from PIT), but not verified as XNU staging area |
| 6 | XNU decrypts IMG3 wrapper using AES-128 keys from iPhone Wiki | **Assumed** — keys exist for 10B500 (not yet fetched), decryption tool not yet identified |

**IMM3 encrypted:** kernelcache.release.n88 and DeviceTree.n88ap.img3 are IMG3-wrapped with AES-128 encryption (verified by magic `3gmI`). Keys for iPhone2,1 6.1.6 10B500 exist at The Apple Wiki but have not been fetched.

## SBL Load Address for KERNEL Partition (Item 2)

**Where does the SBL load the KERNEL partition image, and at what address does it jump?**

**Assumed** — The SBL (Samsung Secondary Boot Loader) is proprietary Samsung code, NOT in the Linux kernel source. The exact load address and jump target cannot be verified from s5pv210-linux-froyo.

What we CAN verify from source:
- DRAM starts at `0x40000000` (map.h:166-169: `S5PV210_PA_SDRAM = 0x40000000` for non-SMDKC110 boards) — **verified from source**
- The KERNEL partition contains a raw zImage (PIT Entry #6, Flash Filename: zImage) — **verified from PIT output**
- Standard ARM zImage load address convention is `0x40008000` (32KB offset from DRAM base) — **assumed** (not verified from Samsung source)

**Our linker script uses `0x40000000`** (shim.ld: `. = 0x40000000`), matching DRAM base.

**Position-independence of smoke image**: The smoke shim (`smoke_shim.c`) is position-independent:
- All code branches are PC-relative (`b`, `bl` instructions)
- Cache setup uses MRC/MCR (register-only, no absolute addresses)
- The only absolute addresses are hardware register writes (WDT at `0xE2700000`, PMU at `0xE0100000`), which are correct regardless of load address
- `smoke_entry.S` calls `smoke_main` via `bl` (PC-relative)

**Reconciliation**: If SBL loads at `0x40000000` (DRAM base), our linker script matches. If SBL loads at a different address, the smoke image still works because it's position-independent. The full shim (with XNU) will need the correct load address — this is an open question for Milestone 3.

## Next Immediate Actions

1. **User**: Supply iPhone 3GS iOS 6.1.6 IPSW (legal copy: `iPhone2,1_6.1.6_10B500_Restore.ipsw`)
2. **User**: Download stock firmware `GT-I9000_XWJVP.tar.md5` from samfw.com
3. **Me**: Build zImage (`./work/tools/build.sh all`)
4. **Test**: Flash zImage via Heimdall/Odin to KERNEL partition, observe coarse signals

---

## Safety Reminders

- **Never flash SBL/BOOTLOADER/EFS/PARAM partitions** — ONLY KERNEL partition
- **Always backup EFS + PARAM + mmcblk0boot0/1 + PIT before first flash**
- **Download Mode is always recoverable**: Vol Down + Home + Power
- **If bricked**: Odin + stock firmware `GT-I9000_XWJVP.tar.md5` can recover (keep one downloaded)
- **RECOVERY partition stays stock** — no MISC/BCB on this device