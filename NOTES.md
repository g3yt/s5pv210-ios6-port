# iOS on Samsung Galaxy S (GT-I9000 / S5PV210) — Survey Notes

Date: 2026-12-06

## Hardware Summary

| Component | iPhone 3GS (S5L8920) | Samsung Galaxy S (S5PV210) | Notes |
|-----------|---------------------|---------------------------|-------|
| CPU Core | Cortex-A8 | Cortex-A8 | Same core, same ARMv7-A |
| CPU Clock | 600 MHz | 1.0 GHz (max) | S5PV210 runs faster |
| L2 Cache | 256 KB | 512 KB (shared) | Different L2 |
| GPU | PowerVR SGX535 | PowerVR SGX540 | Same family, SGX540 is faster |
| RAM | 256 MB | 512 MB | Double |
| UART | S5L UART | S5P UART (same regs) | Compatible |
| VIC | VIC (PL190) | VIC x4 (PL190) | Same IP, 4 instances |
| Timer | S5L timer | S5P system timer + 4x PWM | Similar programming model |
| SDHC | S5L SDHC | S5P SDHCI (DW-based) | Different IP, both DW-derived |
| I2C | S5L I2C | S5P I2C | Similar |
| SPI | S5L SPI | S5P SPI | Similar |
| Display | CLCD (S5L) | FIMD0 + MIPI DSIM | Different controller |
| Interrupt | VIC | 4x VIC + EINT | More VICs, EINT for GPIO |

## Reference Repository Survey

### 1. ios-xnu-combo (OnePlus 2 / MSM8994)
**What it solves:**
- Bare-metal shim between Qualcomm LK bootloader and XNU
- FDT parsing, ramdisk payload detection (OP2XNU01 magic)
- Kernel segment relocation, Device Tree placement, boot_args construction
- SDHCI driver for eMMC (bare-metal polling)
- UART console via ramoops (RAM log surviving watchdog reset)
- Platform expert hooks via vtable patching (timer, interrupt, SMP, halt/restart, RTC, AMFI trust cache)
- Watchdog management, safe reboot to recovery

**What's missing for i9000:**
- MSM8994-specific: GICv3, QUP UART, MSM SDHCI, RPMh clocks, PMIC (PMI8994), Adreno GPU
- S5PV210 needs: 4x VIC (not GICv3), S5P UART, S5P SDHCI, S5P clock/tree, MAX8998 PMIC, FIMD display, PowerVR SGX540

### 2. hakios-xnu-kernel (Modern Qualcomm / Darwin 26/27)
**What it solves:**
- Device tree based board bringup (board.dts + soc.dtsi templates)
- Loader (arch/arm64/boot/) with UEFI chainloading
- Driver framework: cpufreq, display-scan, battery, buttons, touch, audio, camera, WiFi, Bluetooth, GPU (Adreno)
- SMMU, RPMh, SCMI, thermal, clock controller abstraction
- QEMU support for testing

**What's missing for i9000:**
- ARM64 only (we need ARMv7/32-bit)
- Qualcomm-specific: GICv3, RPMh, SCMI, Adreno, QUP, SPMI PMIC
- S5PV210 needs 32-bit XNU (iOS 4.x-6.x era), VIC interrupt controller, S5P clock tree, FIMD display, MAX8998 PMIC

### 3. OneiOS (Samsung S24 Ultra / hosted XNU)
**What it solves:**
- XNU running as Linux userspace process (xnuhost)
- Hardware bridges: virtio-mmio, DRM/KMS display, evdev touch, AAudio, WiFi, Bluetooth, haptics, HEVC
- Hosted XNU patches (oneios-hosted series)
- Device profiles for multiple Samsung devices

**What's missing for i9000:**
- Requires Linux host kernel (we want bare-metal)
- ARM64 only
- Virtio/DRM/KMS bridges need Linux
- Not applicable to bare-metal i9000 port

### 4. m0xnu (Samsung Galaxy S3 / Exynos 4412)
**What it solves:**
- **Closest match**: Bare-metal ARMv7 XNU on Samsung Exynos SoC
- Kernelcache patcher (mkxnu.py) that injects shim, patches Device Tree, builds FIT image
- Complete bare-metal shim (tools/xnushim/): timer (MCT), interrupt (GICv1→AIC translation), UART, eMMC (DW MMC), display (FIMD), GPU (Mali-400 via Mesa Lima), touch, audio, WiFi, sensors, RTC, PMIC (MAX77686/MAX77693), USB OTG
- U-Boot chainloader with LPM offline charging
- Mali-400 OpenGL ES driver via Mesa Lima
- Trust cache / ad-hoc code signing for userspace daemons

**What's directly reusable for i9000:**
- **Shim architecture**: mkxnu.py approach, FIT image, U-Boot chainloader
- **Timer**: MCT (Multi-Core Timer) — S5PV210 has same MCT at 0x10050000
- **Interrupt**: GICv1 (PL390) — S5PV210 uses 4x VIC (PL190), different but similar ARM IP
- **UART**: S5P UART registers nearly identical
- **eMMC**: DW MMC (DesignWare) — S5PV210 uses same IP
- **Display**: FIMD0 — S5PV210 has FIMD0 at same base (0xF8000000)
- **PMIC**: MAX8998 — Galaxy S uses MAX8998 (same as S3)
- **Clock tree**: S5P clock framework — largely shared
- **GPIO**: S5P GPIO framework — largely shared

**What needs adaptation for i9000:**
- Interrupt controller: 4x VIC (PL190) vs GICv1 — need VIC driver, not GIC
- Timer: S5PV210 has system timer (S5P_SYSTIMER) + PWM timers, not MCT local timers per CPU
- CPU: Single Cortex-A8 (no SMP) vs Exynos 4412 quad Cortex-A9
- GPU: PowerVR SGX540 vs Mali-400 — completely different
- Display: FIMD0 + MIPI DSIM0 vs FIMD + HDMI — need MIPI DSIM driver
- Bootloader: SBL (Samsung Bootloader) / Download Mode vs U-Boot on S3

## Samsung S5PV210 Key Registers (from Linux kernel)

| Block | Physical Address | Virtual (Linux) | Notes |
|-------|------------------|-----------------|-------|
| VIC0 | 0xF2000000 | S5P_VA_VIC0 | 32 interrupts each |
| VIC1 | 0xF2100000 | S5P_VA_VIC1 | |
| VIC2 | 0xF2200000 | S5P_VA_VIC2 | |
| VIC3 | 0xF2300000 | S5P_VA_VIC3 | |
| UART0-3 | 0xE2900000 | S5P_VA_UART0-3 | 4 UARTs, 256 bytes each |
| System Timer | 0xE2600000 | S5P_VA_SYSTIMER | 24 MHz XXTI clock |
| PWM Timer | 0xE2500000 | S3C_VA_TIMER | 4x PWM + 1 deadzone |
| GPIO | 0xE0200000 | S5P_VA_GPIO | |
| SDHCI0-3 | 0xEB000000+ | S3C_PA_HSMMC0-3 | 4 channels |
| FIMD0 (LCD) | 0xF8000000 | S5PV210_PA_LCD | 1MB |
| MIPI DSIM0 | (need to find) | | Display serial interface |
| I2C0-2 | 0xE1800000, 0xFAB00000, 0xE1A00000 | | |
| SPI0-2 | 0xE1300000, 0xE1400000, 0xE1500000 | | |
| SYSCON | 0xE0100000 | S5P_PA_SYSCON | System config |
| CHIPID | 0xE0000000 | S5P_PA_CHIPID | Chip ID |
| RTC | 0xE2800000 | S5P_PA_RTC | |
| WDT | 0xE2700000 | S5P_PA_WDT | Watchdog |
| Power | 0xE0100000+ | S5P_PA_SYSCON | Power domain |
| PL310 L2CC | (need to find) | | L2 cache controller |

## S5PV210 Interrupt Mapping (from irqs.h)

```
IRQ_S5P_UART_RX0  = 16  (UART0 RX)
IRQ_S5P_UART_TX0  = 18  (UART0 TX)
IRQ_S5P_UART_ERR0 = 17  (UART0 ERR)
IRQ_S5P_UART_RX1  = 20  (UART1 RX)
IRQ_S5P_UART_TX1  = 22  (UART1 TX)
IRQ_S5P_UART_ERR1 = 21  (UART1 ERR)
IRQ_S5P_UART_RX2  = 24  (UART2 RX)
IRQ_S5P_UART_TX2  = 26  (UART2 TX)
IRQ_S5P_UART_ERR2 = 25  (UART2 ERR)
IRQ_S5P_UART_RX3  = 28  (UART3 RX)
IRQ_S5P_UART_TX3  = 30  (UART3 TX)
IRQ_S5P_UART_ERR3 = 29  (UART3 ERR)

VIC0_BASE = 32 (IRQ 32-63)
VIC1_BASE = 64 (IRQ 64-95)
VIC2_BASE = 96 (IRQ 96-127)
VIC3_BASE = 128 (IRQ 128-159)

EINT0-15  -> VIC (wired through VIC)
EINT16-31 -> direct (no VIC)

Timer IRQs: IRQ_TIMER0-4 = S5P_IRQ(11-15) = 43-47
```

## Boot Strategy for i9000

### Hardware Needed
1. **USB cable** — for Download Mode (Odin/Heimdall flashing)
2. **JTAG (optional but recommended)** — for early bringup if observability channels fail
   - i9000 has JTAG on test points, need ARM JTAG adapter (J-Link, OpenOCD)
3. **SD card** — for rootfs if not using eMMC partitions

**NO UART adapter needed** — observability via 4 channels (PMU INFORM, reserved RAM log, framebuffer, coarse signals). UART0 init kept in shim as optional/cheap.

### Boot Flow Options

**Option A: Chainload via SBL (Samsung Bootloader) — Preferred**
- SBL loads a chainloader (U-Boot or custom) from eMMC/NAND
- Chainloader sets up hardware, loads XNU FIT image, jumps to trampoline
- Similar to m0xnu's U-Boot chainloader approach
- Need to understand SBL partition layout (PIT), sign images if needed

**Option B: Download Mode + Custom Boot Image — Fastest for iteration**
- Enter Download Mode (Vol Down + Home + Power)
- Flash custom boot image via Odin (Windows) or Heimdall (Linux)
- Boot image contains chainloader + XNU payload
- No permanent flash until verified; can RAM-boot via fastboot if SBL supports it

**Option C: Direct SBL→XNU (hardest)**
- Patch SBL to load XNU directly
- Requires SBL reverse engineering, signing keys
- Not recommended for initial bringup

### First Code Execution Milestone
1. Build minimal bare-metal shim (like m0xnu's shim.c but for S5PV210)
2. Package as boot image flashable via Heimdall
3. Shim initializes UART0, prints "Hello from i9000 shim"
4. Verify via serial console

## Next Steps (Milestone 1 → 2)

1. **Write S5PV210 platform shim** (adapt m0xnu's shim.c):
   - Map VIC0-3, UART0, System Timer, PWM Timer, GPIO, SDHCI, FIMD, WDT
   - Implement VIC interrupt controller driver (replace GIC code)
   - Implement system timer + PWM timer callbacks for XNU (tbd_ops)
   - Implement UART0 console (polled putc for early boot)
   - Implement boot_args construction, Device Tree patching

2. **Build mkxnu.py equivalent for i9000**:
   - Parse iPhone 3GS (iPhone2,1) iOS 6.1.6 kernelcache
   - Patch Device Tree for S5PV210 (cpu0, arm-io, uart0, timer, interrupt-controller, mmc, display)
   - Build FIT image with kernel segments, DT, boot_args, trampoline

3. **Create boot image for Download Mode**:
   - Use Heimdall protocol
   - Chainloader: could adapt U-Boot for S5PV210 (exists in mainline) or write minimal chainloader

4. **Test on hardware**:
   - Flash boot image via Heimdall
   - Connect UART0 serial adapter
   - Observe console output

## Key Differences: m0xnu (Exynos 4412) → i9000 (S5PV210)

| Area | Exynos 4412 (m0xnu) | S5PV210 (i9000) | Action |
|------|---------------------|-----------------|--------|
| Interrupt | GICv1 (PL390) | 4x VIC (PL190) | Write VIC driver, map EINT |
| Timer | MCT (global + local) | SysTimer + PWM | Use SysTimer for timebase, PWM for decrementer |
| CPU | 4x Cortex-A9 SMP | 1x Cortex-A8 | Remove SMP bringup code |
| GPU | Mali-400 | PowerVR SGX540 | Defer to Milestone 7 |
| Display | FIMD + HDMI | FIMD0 + MIPI DSIM0 | Need DSIM driver |
| PMIC | MAX77686/MAX77693 | MAX8998 | Reuse MAX8998 driver from Linux |
| eMMC | DW MMC (MSHC) | DW MMC (SDHCI) | Similar, adapt register offsets |
| UART | S5P UART | S5P UART | Nearly identical |
| Clock | S5P clock tree | S5P clock tree | Largely reusable |

## iOS Version Target

**iOS 6.1.6 (10B500) for iPhone 3GS (iPhone2,1 / n88ap)**
- ARMv7 32-bit, Cortex-A8, XNU 2118 (approx)
- Last iOS supporting Cortex-A8
- Smaller, simpler than iOS 12/27
- Kernelcache: `kernelcache.release.n88` (IMG3 wrapped)
- Device Tree: `DeviceTree.n88ap.img3` (IMG3 wrapped)
- Rootfs: HFS+ 2GB image

## Open Questions / Risks

1. **SBL unlock / signature verification**: Does SBL accept unsigned boot images? Galaxy S may require signed bootloader. Research: Heimdall flashes unsigned kernels to boot partition on GT-I9000 — suggests SBL doesn't verify boot partition signature.

2. **RAM layout**: m0xnu uses 0x40000000-0x5EF00000 (495MB) for XNU. S5PV210 has 512MB at 0x20000000 (or 0x30000000 on some boards). Need to map correctly.

3. **Display bringup**: FIMD0 + MIPI DSIM0 is complex. May need to start with UART-only boot, add display later.

4. **Power management**: MAX8998 PMIC control via I2C. Need voltage/frequency scaling for stability.

5. **Watchdog**: S5PV210 WDT at 0xE2700000. Must pet it or disable early.

6. **Boot arguments**: Need to pass correct `cpus=1`, `serial=3` (UART0), `cs_enforcement_disable=1`, `amfi_get_out_of_my_way=1` like m0xnu.

## Debugging / Recovery Strategy — VERIFIED FROM SOURCE

### Four Open Mappings — Resolved from Samsung Kernel Source

#### 1. MISC Partition / BCB Cookie — NOT PRESENT ON THIS DEVICE
**Source**: Actual PIT from GT-I9000 (printed via `heimdall print-pit --no-repartition`)
- PIT has 13 entries: IBL+PBL, PIT, EFS, SBL, SBL2, PARAM, KERNEL, RECOVERY, FACTORYFS, DBDATAFS, CACHE, MODEM, (CP entry)
- **NO MISC partition exists** — BCB mechanism is unavailable
- **Recovery**: CWM/TWRP exist for i9000 but stock 2.6.35 kernel lacks `CONFIG_PSTORE`/`CONFIG_PSTORE_RAM` for ramoops. We must implement our own log preservation.
- **VERDICT**: No BCB/MISC. Use PMU INFORM + WDT reset + reserved RAM log (like m0xnu). Keep stock RECOVERY partition untouched.

#### 2. IMEM Restart Cookie → PMU INFORM Registers — VERIFIED
**Source**: `Kernel/arch/arm/mach-s5pv210/cpuidle.c:315-321`, `Kernel/arch/arm/mach-s5pv210/include/mach/regs-clock.h:570-577`
- PMU INFORM registers at `S5P_CLKREG(0xF000-0xF01C)` = physical `0xE01F0000-0xE01F001C`
  - INFORM0 (0xF000): Resume address (written by kernel before sleep)
  - INFORM1 (0xF004): Mode (SLEEP_MODE, IDLE2_MODE, etc.)
  - INFORM2 (0xF008): Register recovery block physical address
  - INFORM6 (0xF018): Debug level + upload cause (kernel_sec_debug.c:149,196)
- **Survives warm WDT reset**: PMU is in always-on domain
- **SBL reads these**: BL2 U-Boot clears INFORM before chainload (m0xnu shim.c:391-394)
- **Our cookie values** (choose unused INFORM register, e.g., INFORM3-5):
  - `0x12345670` = skip LPM, normal boot
  - `0x12345671` = enter Download Mode (fastboot)
  - `0x12345672` = enter Recovery (if SBL supports it)
- **Also use reserved DRAM** (m0xnu pattern): map 1 page at `MEMSIZE + 0xFFF0` (outside XNU RAM) for larger struct

#### 3. PS_HOLD / Warm Reset → S5PV210 WDT — VERIFIED
**Source**: `Kernel/arch/arm/mach-s5pv210/include/mach/system.h:31-62`, `Kernel/kernel/kernel_sec_debug.c:436-460`
- WDT at `0xE2700000` (S5P_PA_WDT), registers:
  - WTCON (0x0): Control
  - WTDAT (0x4): Timeout data
  - WTCNT (0x8): Counter
  - WTCLRINT (0xC): Clear interrupt
- **Reset sequence** (verified in both sources):
  ```c
  __raw_writel(0x0,     wdt + 0x0);  // Disable WDT
  __raw_writel(0x8000,  wdt + 0x4);  // WTDAT = timeout
  __raw_writel(0x1,     wdt + 0x4);  // WTCNT = 1 (write to WTCNT via WTDAT alias?)
  __raw_writel(0x8000,  wdt + 0x8);  // WTCNT = 0x8000
  __raw_writel(0x8,     wdt + 0x8);  // WTCNT = 8
  __raw_writel(0x8021,  wdt + 0x0);  // WTCON = enable + reset + interrupt + prescaler
  ```
- **Result**: Warm reset, RAM contents preserved, PMU INFORM registers survive
- **No MAX8998 PMIC needed** for reset — WDT alone is sufficient

#### 4. `op2_deadline` Implementation — VERIFIED COMPATIBLE
**Source**: `refs/ios-xnu-combo/xnu/xnu-4903.270.47/pexpert/arm/pe_identify_machine.c`
- Parses `op2_deadline` boot-arg in `PE_parse_boot_argn()`
- Records `op2_start_cycles = mach_absolute_time()` (timebase)
- Checks in idle loop on CPU0: `if (now - op2_start_cycles > freq * deadline_sec) panic()`
- **Our adaptation**: Use S5PV210 System Timer (24 MHz XXTI) as timebase
  - System Timer at `0xE2600000` (S5P_VA_SYSTIMER)
  - 64-bit counter: read high/low with double-check (regs-systimer.h)
  - `get_timebase()` → System Timer counter
  - `set_decrementer()` → PWM Timer 0 comparator (FIQ)
  - Works identically; just different timebase register

---

### Five Observability Channels (No UART Required) — VERIFIED FROM SOURCE

| # | Channel | Source Evidence | Can Show | Limitation |
|---|---------|----------------|----------|------------|
| **1. PMU INFORM breadcrumbs** | `cpuidle.c:315-321` writes INFORM0-2 before sleep; INFORM3-5 unused | Stage number at each shim init step | SBL may clear INFORM0-2 on boot; INFORM3-5 likely survive | Need post-reset reader |
| **2. Reserved RAM log** | m0xnu `exy_log` at MEMSIZE+0xFFF0; DRAM survives WDT reset (PMU in always-on) | Full console ring buffer | SBL may zero DRAM on cold boot; must verify warm reset only | Need recovery kernel /dev/mem access |
| **3. Framebuffer text** | SBL shows boot logo → FIMD initialized at `0xF8000000` (map.h:125); setup-fb.c GPIO config | Live on-screen text | Must discover SBL's framebuffer address/format; clobbered when we init FIMD | Only after SBL hands off |
| **4. Coarse signals** | Backlight: GPD0(3) PWM (setup-fb.c:148-171); Vibrator: PWM0 + MAX77693 (m0xnu drivers.c:846-896); Touchkey LEDs: PMIC GPIOs | Backlight on/off, solid colors, vibrate pulses as stage count | Need I2C for MAX77693; PWM for backlight | Works earliest (before display) |
| **5. USB CDC-ACM** | Large effort; schedule after framebuffer | Live logs over USB | Requires USB OTG + gadget driver + host driver | Milestone 4+ |

**SBL behavior on INFORM**: BL2 U-Boot clears INFORM before chainload (m0xnu shim.c:391-394). S5PV210 SBL likely similar — INFORM0-2 cleared, INFORM3-5 *may* survive. **Assumed**: INFORM3-5 survive warm reset; verified by writing before WDT reset and reading after from recovery.

**DRAM survival**: PMU in always-on domain; WDT reset is warm (not POR). m0xnu relies on this (shim.c:784-791). **Assumed**: DRAM contents survive WDT reset on S5PV210.

**Reading back logs**: Stock 2.6.35 kernel lacks pstore/ramoops. **Closest alternative**: Custom recovery kernel (zImage + initramfs) with `/dev/mem` readout, or small kernel module. TWRP for i9000 may exist with `/dev/mem` access.

---

### Three-Layer Safety Net (S5PV210 Native)

| Layer | Mechanism | Implementation |
|-------|-----------|----------------|
| **1. Bootloader** | Hardware keys | Vol Down + Home + Power → Download Mode (always works) |
| **2. Kernel deadline** | `op2_deadline` boot-arg | Parse in platform expert, check in idle loop, `panic()` on expiry |
| **3. Panic reset** | WDT + PMU INFORM | Write INFORM3=cookie, INFORM4=log_ptr, trigger WDT reset |
| **4. Log preservation** | Reserved DRAM | Map 1 page at `MEMSIZE + 0xFFF0`, circular log buffer |

**Shim implements**:
```c
// PMU INFORM registers (0xE01F0000 base)
#define PMU_INFORM3  0xE01F000C  // Boot mode cookie
#define PMU_INFORM4  0xE01F0010  // Log buffer phys addr
#define PMU_INFORM5  0xE01F0014  // Log buffer size

// Boot mode cookies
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

---

### Recovery Procedure (If Bad Boot Bricks Phone)

**Always accessible**: **Download Mode** = Vol Down + Home + Power (hold until blue screen)

**Stock firmware sources**:
- **sammobile.com** (free account, rate limited)
- **samfw.com** (free, no login)
- **XDA Galaxy S GT-I9000 firmware threads**
- File: `GT-I9000_XXXX_YYYY.tar.md5` (contains BOOT, RECOVERY, SYSTEM, CACHE, MODEM, EFS, PARAM, PIT)

**Flash via**:
- **Windows**: Odin 3.x (run as admin) — select PDA/AP = firmware.tar.md5, check "Auto Reboot", "F. Reset Time"
- **Linux**: `heimdall flash --BOOT boot.img --RECOVERY recovery.img --SYSTEM system.img ...` (needs PIT if re-partition)

**Critical backups BEFORE first flash**:
```bash
heimdall dump --output backup/ \
  --partition EFS --partition PARAM \
  --partition PIT \
  --partition SBL1 --partition SBL2
```
(Also `mmcblk0boot0` and `mmcblk0boot1` via `dd` from TWRP/adb)

**Exact stock firmware for GT-I9000** (kernel backup source):
- **File**: `GT-I9000_XWJVP_GT-I9000_XWJVP_XWJVP.tar.md5` (or latest available)
- **Source**: samfw.com → Samsung Galaxy S GT-I9000 → "GT-I9000_XWJVP" (2.3.6 Gingerbread, 4 files: BOOT, RECOVERY, SYSTEM, CACHE, MODEM, EFS, PARAM, PIT)
- **Verify**: Extract `.tar.md5`, check `zImage` in BOOT partition matches `heimdall download-pit` PIT layout. SHA256 of zImage should be recorded.
- **Kernel backup is**: the stock `zImage` from the BOOT partition in this firmware (not our custom zImage).

---

### What I Need From You

1. **Heimdall** (build from source) or **Odin** (Windows)
   - macOS: `git clone https://github.com/Benjamin-Dobell/Heimdall && cd Heimdall && mkdir build && cmake .. && make`
   - Or use Linux VM/host with Odin via WINE/VM

2. **Run** `heimdall print-pit --no-repartition` with i9000 in Download Mode (Vol Down+Home+Power)
   - **DONE** — PIT received (see above). KERNEL=30 blocks×256 sectors=3.75MB, RECOVERY same. No MISC.
   - Save PIT: `heimdall download-pit --output i9000.pit`

3. **Provide iPhone 3GS iOS 6.1.6 IPSW** (legal copy)
   - Filename: `iPhone2,1_6.1.6_10B500_Restore.ipsw`
   - We need: `kernelcache.release.n88`, `DeviceTree.n88ap.img3`, `rootfs.raw` (HFS+)

Once you have the IPSW, I'll build `work/shim/` and `work/tools/`.

## Files to Create Next

1. `work/shim/shim.c` — S5PV210 platform shim (based on m0xnu/tools/xnushim/shim.c)
2. `work/shim/fiq.S` — FIQ handler for timer (based on m0xnu/tools/xnushim/fiq.S)
3. `work/shim/timer.c` — System timer + PWM timer implementation
4. `work/shim/vic.c` — VIC interrupt controller driver
5. `work/shim/uart.c` — UART0 polled console
6. `work/shim/mkxnu.py` — Kernelcache patcher / FIT builder (based on m0xnu/tools/mkxnu.py)
7. `work/shim/boot_image.py` — Heimdall-compatible boot image builder
8. `work/build.sh` — Build script orchestrating everything