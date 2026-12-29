# Perf

**Full CPU clock for BareMetal programs (`ibyt_img`, `ibyt_app`, `ibyt_efi`).**

## Import

```
import <Perf.ibyt>
```

## Overview

```text
Linux raises the CPU clock when there is work. Without an operating system nobody does it, and the firmware usually leaves the CPU at its
normal (base) clock. A program that wants speed (benchmarks, games, compilers) imports Perf. The compiler then calls Perf.FullSpeed at the
start of Main, and on the second core too when the program uses `core` (see Smp). The program does not have to call it by hand.

Measured (11 December 2026, one notebook, program corespeed, 600 million multiplications on one core):
  BIOS image without Perf  938 ms        BIOS image with Perf  763 ms        Linux  about 785 ms
```

## Methods

### `Perf.FullSpeed(_)`

*asm method*

```text
FullSpeed: asks the CPU for its highest clock. Keeps all registers and flags. Returns nothing.
  Intel with HWP (Skylake and newer):    HWP on (MSR 0x770), minimum = maximum = highest performance, energy bias 0 (MSR 0x774).
  Intel with turbo (Nehalem and newer):  requested ratio = highest turbo ratio (MSR 0x199 from 0x1AD, else 0xCE).
  AMD with hardware P-states:            P-state 0 (MSR 0xC0010062).
Every MSR is only used after its CPUID bit says it exists (there is no interrupt table: a missing MSR would stop the machine).
```

## Notes

- The clock is a request. The CPU can still lower it (heat, power limits, firmware settings that lock the clock).
- The setting is per logical core. The compiler calls FullSpeed for the second core as well (entry `WorkerBoot`).
- In a virtual machine (no HWP, no EIST in CPUID) nothing happens.
- Needs `ibyt_bare`, `ibyt_img`, `ibyt_app` or `ibyt_efi`. Not for Linux programs.
- Without `import <Perf.ibyt>` the clock stays as the firmware left it.
- Tested on one real notebook (BIOS image): 20 % faster than without. efi and app not yet reported.

## Example

```
ibyt_img
import <BasicBare.ibyt>
import <Perf.ibyt>

Start{
    // Main runs at the full clock from here on
}
```
