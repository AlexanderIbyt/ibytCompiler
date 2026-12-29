# Acpi

**Find and read the ACPI tables of the BIOS: number of processor cores (only with ibyt_bare and ibyt_app).**

## Include

```
import <Acpi.ibyt>
```

Call: `call Acpi.Method(...)` (register lists and effects are given at the methods below).

## Overview

```text
Purpose:    The BIOS puts description tables into memory (ACPI). The MADT ("APIC") lists all processor cores.
            CPUID only knows the core it is running on; the MADT knows all of them.
Method:     Find looks for the root pointer (RSDP, text "RSD PTR ") in the BIOS data area (EBDA) and in 0xE0000-0xFFFFF.
            Table walks through the XSDT (from ACPI 2.0) or the RSDT and returns the table with the wanted signature.
            CpuCount reads the MADT and counts the enabled cores (Local APIC and x2APIC).
            The tables are often in the upper RAM, for example at 3.9 GiB. ibytBMS maps only the first GiB, so call
            Paging.MapAll first. Acpi checks every pointer against the upper limit at 0x4C18 (default 1 GiB,
            Paging.MapAll raises it) and reads nothing that is not mapped. Then 0 is returned.
Usage:      call Acpi.CpuCount(keep base, focus counter, item, admin)                      → $counter = number of cores (0: not found or not reachable)
            call Acpi.Find(focus counter, item)                          → $counter = address of the RSDP (0: not found)
            prepare $base: signature   call Acpi.Table(keep base, keep value, keep unit, focus counter, item, admin)
                                              → $counter = address of the table (0: not there); signature as a number,
                                                        for example 0x43495041 for "APIC" (MADT)
Notes:      Read only. It only checks that the table lies in mapped memory and that its sum is 0 (for the
            MADT). Not tested on real hardware yet.
```

## Methods

### `Acpi.Find(focus counter, item)`

*asm method*

```text
Find: looks for the RSDP → $counter (r12) = address, 0 if none was found. Changes: rax, rcx, rdx, rsi, r11, r12.
```

### `Acpi.Table(keep base, keep value, keep unit, focus counter, item, admin)`

*asm method*

```text
Table: $base = signature (4 characters as a number) → $counter (r12) = address of the table, 0 if it does not exist or is not
mapped. $base is kept. Changes: rax, rcx, rdx, rsi, rdi, r11, r12.
```

### `Acpi.CpuCount(keep base, focus counter, item, admin)`

*asm method*

```text
CpuCount: number of enabled processor cores according to the MADT → $counter (r12). 0 if there is no MADT, it is not reachable
or its sum is wrong. Changes: rax, rcx, rdx, rsi, rdi, r11, r12.
```

## Example

```
ibyt_bare
import <BasicBare.ibyt>
import <Paging.ibyt>
import <Acpi.ibyt>

Start{
    // The ACPI tables are often above 1 GiB: map all memory first
    $base@Space: 0x800000
    prepare $base@Space
    call Paging.MapAll(keep base, focus counter, item, admin)

    call Acpi.CpuCount(keep base, focus counter, item, admin)
    $base@Number: $counter@Cores
    prepare $base@Number
    call BasicBare.PrintInt(keep base, item)          // number of processor cores (0 = not found)
}
```
