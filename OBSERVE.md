# Observation sheet — S5PV210 smoke test

Fill in during the test. Report back after the phone's behavior is observed.

## Test setup

- Tester: ____________________
- Date: ____________________
- Phone build (Settings > About phone): ____________________
- Image flashed: smoke_a / smoke_b / smoke_c
- Image SHA-256 (verify before flashing): ____________________
- Heimdall command used: ____________________

## Observations

| Field | Value |
|-------|-------|
| Image name | |
| Stopwatch: first Samsung logo → next reset (seconds) | |
| Number of reboot cycles seen | |
| On-screen text (if anything unexpected appears) | |
| Upload mode / error screens / other | |
| Phone responds to heimdall detect after flash? | |
| Phone boots to stock after recovery flash? | |

## Outcome interpretation — what each result tells us

| Outcome | What it tells us | What it does NOT tell us | Next cheap test |
|---------|-----------------|--------------------------|-----------------|
| Phone reboots after delay matching smoke_a (~short) | Code executes at KERNEL load address; WDT reset works | Nothing about DRAM, framebuffer, or iOS boot | Flash smoke_b; if ~4x delay, WDT is ours |
| Phone reboots after delay matching smoke_b (~4x smoke_a) | WDT reset is from our code, not leftover bootloader watchdog | Nothing about DRAM or iOS boot | Try smoke_c if SBL rejected bare images |
| Phone reboots after ~same delay for both a and b | Reboot is from leftover bootloader watchdog, not our WDT | Our WDT writes may not be taking effect | Check WDT clock gating; try smoke_c |
| Phone stays at Samsung logo, no reboot | SBL may not be executing our code (header rejection, wrong load address, MMU on) | Nothing specific | Try smoke_c (zImage header); verify heimdall detect works |
| Phone shows upload mode / error screen | SBL recognized image but rejected it | Nothing about our code | Note exact error text; try smoke_c |
| Phone black screen, no reboot, no logo | Code may be executing but no video output; or SBL not running our code | Nothing specific | Try smoke_c; check if backlight toggles |
| smoke_g: standard reboot loop | Write to INFORM7 (0xE010F01C) didn't hang; WDT reset works | Nothing about whether breadcrumb survived | Flash smoke_g_reader next |
| smoke_g_reader: slower reboot loop | Reader did NOT read back 0xDEADBEEF → INFORM7 doesn't survive WDT reset, SBL reinitializes PMU, or address is wrong | Nothing specific | Try different INFORM register (INFORM0-6), or different breadcrumb value |

## After observation

Report: image used, time to first reboot, number of cycles, any on-screen text, and which outcome row matches.
Then we decide: smoke_b cross-check, smoke_c fallback, or recovery flash.

No conclusions are drawn until you report.