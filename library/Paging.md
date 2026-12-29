# Paging

**make all of main memory and the registers of PCI devices reachable (ibyt_bare, ibyt_app, and ibyt_efi after Efi.Boot).**

## Include

```
import <Paging.ibyt>
```

Call: `call Paging.Method(...)`; `MapPci` also needs `import <Pci.ibyt>` (register lists and effects are given at the methods below).

## Overview

```text
Purpose:    ibytBMS and ibyt_bare map only the first GiB at startup (identity mapping). Everything above is in RAM,
            but not reachable for the CPU. Paging builds new page tables from the memory map (Memmap) and switches
            over. Afterwards all addresses up to at least 4 GiB (or up to the topmost usable RAM, at most 64 GiB)
            can be read and written, every address stays the same (identity: virtual = physical).
Method:     2 MiB pages. A 2 MiB page is entered as normal memory (write-back, with cache) if it contains
            usable RAM (type 1) or ACPI tables (type 3). Everything else (devices, APIC, graphics memory, the
            hole below 4 GiB, reserved areas) is entered without cache, so that the CPU does not read stale device values.
            The first page (0 to 2 MiB: BIOS areas, VGA, stack, program) always stays normal.
            Each GiB needs one table page (4096 bytes). The upper levels (PML4, PDPT) are already at 0x1000 and
            0x2000; MapAll reads them through CR3 and enters only the new tables in the PDPT.
Beyond:     Devices (NVMe, AHCI, USB controllers, sound) have their registers in PCI areas (BARs) that often lie above the mapped memory, up to 64 bit addresses.
            Pool gives MapMmio and MapPci memory for more page tables; MapPci then maps all memory BARs of the PCI devices in one call.
Usage:      call Paging.Need(focus counter, item)                        → $counter = bytes that the room for the tables must have
            prepare $base: room call Paging.MapAll(keep base, focus counter, item, admin)         → Carry = 1: done, $counter = topmost mapped address (exclusive)
                                                        Carry = 0: nothing changed (room not 4096-aligned or
                                                        no memory map)
            Room: a 4096-aligned address in the first GiB (so already reachable), with Need() bytes free that neither
            the program nor stack nor data occupy. Example: 0x800000 (8 MiB) if the program is smaller.
Notes:      Call once at the start of the program. The room then belongs to the page tables and must not be
            written any more. A program is only safe if it uses only addresses that the memory map reports as
            usable (Memmap.RegionEnd). MapAll after Efi.Boot works on a UEFI notebook (Ibyt-195/196).
```

## Methods

### `Paging.Need(focus counter, item)`

*asm method*

```text
Need: how much room MapAll needs → $counter (r12) = bytes (4096 per GiB). Changes: rax, rcx, rdx, rsi.
```

### `Paging.MapAll(keep base, focus counter, item, admin)`

*asm method*  ·  prepare `$base@Space`

```text
MapAll: $base = room (4096-aligned, Need() bytes) → new page tables, switch over.
Carry = 1: ok, $counter (r12) = topmost mapped address (exclusive). Carry = 0: nothing changed.
Changes: rax, rcx, rdx, rsi, rdi, r11, CR3.
```

### `Paging.Pool(keep base, keep work)`

*asm method*  ·  prepare `$base@Room, $work@Bytes`

```text
Pool: $base = room (4096-aligned), $work = bytes (a multiple of 4096) → the page tables of MapMmio and MapPci are taken from there
(4096 bytes for each new table: one PDPT for each 512 GiB and one page directory for each GiB that is used; 64 KiB are plenty).
Changes: nothing.
```

### `Paging.MapMmio(keep base, keep work, item, admin)`

*asm method*  ·  prepare `$base@Address, $work@Bytes`

```text
MapMmio: $base = address, $work = length in bytes → the area is entered as 2 MiB pages without cache (identity). Areas that are mapped already stay as
they are. Carry = 1: done. Carry = 0: no pool (Pool) or it is used up, address beyond 2^48, or length 0. Changes: rax, rcx, rdx, rsi, rdi, r11, CR3 (reloaded).
```

### `Paging.MapPci(base, work, temp, value, unit, counter, item, admin)`

*asm method*

```text
MapPci: goes through all PCI devices and maps the first 4 MiB of every memory BAR that lies above the memory mapped so far (cell 0x4C18),
with MapMmio. Needs the library Pci (import <Pci.ibyt>) and a pool (Pool). Call it once after MapAll, before Usb.Init, Hda.Init, Nvme.Init, Ahci.Init and so on.
Carry = 1: done. Carry = 0: the pool was used up (what could be mapped is mapped). Changes: all registers except r10.
```

### `Paging.Wc(keep base, keep work, item, admin)`

*asm method*  ·  prepare `$base@Address, $work@Bytes`

```text
Wc: writing to graphics memory becomes much faster if the CPU collects writes (write-combining) instead of sending each one
separately. Wc switches the 2 MiB pages from address to address + length to it (PAT entry 4 = write-combining).
Call after Paging.MapAll or Gfx.Open, for the frame buffer: prepare $base: frame, $work: pitch * height call Paging.Wc(keep base, keep work, item, admin)
Carry = 1: switched. Carry = 0: the CPU has no PAT, nothing changed. Changes: rax, rcx, rdx, rsi, rdi, r11, CR3, MSR 0x277.
On real hardware use only with care: changes to the memory type take effect at once for the whole area.
Not run: Wc was not part of the tests for this document.
```

## Example

Make memory reachable, give MMIO a pool, map one address at 32 GiB and all PCI registers. Compiled and run in QEMU (`-m 1024`, BIOS): the screen shows `memory up to 0x100000000` (4 GiB; the hole below 4 GiB and RAM are mapped) and `MMIO and PCI mapped`.

```
ibyt_bare
import <BasicBare.ibyt>
import <Pci.ibyt>
import <Paging.ibyt>

Start{
    call Paging.Need(focus counter, item)                    // $counter = bytes of the room
    prepare $base: 0x800000                                  // room for the page tables
    call Paging.MapAll(keep base, focus counter, item, admin)
    goto_flag not_carry Failed↓
    prepare $pBase: "memory up to "
    call BasicBare.Print(keep base, item)
    $base: $counter
    prepare $base
    call BasicBare.PrintHex(keep base, item)

    prepare $base: 0x900000, $work: 0x10000                  // pool for MMIO tables: 64 KiB
    call Paging.Pool(keep base, keep work)
    prepare $base: 0x800000000, $work: 0x1000                // an address at 32 GiB
    call Paging.MapMmio(keep base, keep work, item, admin)
    goto_flag not_carry Failed↓
    call Paging.MapPci(base, work, temp, value, unit, counter, item, admin)
    goto_flag not_carry Failed↓
    prepare $pBase: "\nMMIO and PCI mapped\n"
    call BasicBare.Print(keep base, item)
    goto Stop↓
    ->Failed
    prepare $pBase: "\nError\n"
    call BasicBare.Print(keep base, item)
    ->Stop
    goto Stop↑
}
```

## Use in a program (reach the registers of a drive controller)

Whoever uses a driver for NVMe, SATA, USB or sound runs this block first: `Paging.MapAll`, `Paging.Pool` (64 KiB is enough), `Paging.MapPci`. Then `Usb.Init`, `Nvme.Init`, `Ahci.Init`, `Storage.Init` or `Hda.Init` find their registers mapped.
Under UEFI the same block follows `Efi.Boot` and `Memmap.Claim`; the complete order with the room taken from `Memmap.Claim` is shown in the Efi and Storage documents (tested in QEMU with OVMF).

## Pitfall

The room for `MapAll` and the pool must be 4096-aligned, in the first GiB and not used by anything else; they belong to the page tables afterwards and must never be written. A driver that returns "registers not mapped" (Nvme and Ahci error 2) is almost always missing `Pool` and `MapPci`.
`MapPci` maps only the first 4 MiB of each BAR: a device with a larger area needs `MapMmio` with its length. `Wc` changes the memory type of the whole area at once; try it on a computer where a mistake costs nothing first.
