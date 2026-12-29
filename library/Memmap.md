# Memmap

**read the memory map of the BIOS (only with ibyt_bare and ibyt_app).**

## Include

```
import <Memmap.ibyt>
```

Call: `call Memmap.Method(...)` (register lists and effects are given at the methods below).

## Overview

```text
Purpose:    says which areas of the address space are real main memory and which the BIOS has reserved for itself or for
            devices. Without this map a program does not know how much RAM the computer has.
Method:     The BIOS knows the map, but only in 16-bit mode (INT 15h, E820h). The boot stage (BootBare.inc) fetches it
            once, still in real mode, and puts it at 0x4000. Memmap only reads this table, it does not call the BIOS
            any more. ibytBMS leaves the table in place, so programs (ibyt_app) see it too.
Table:      0x4000 "E820" (0x30323845), +4 count, +8 entry size (24), +12 flags (bit 0 = the BIOS can E820),
            from 0x4010 one entry of 24 bytes each: base (8), length (8), type (4), extended attributes (4).
            Type: 1 usable, 2 reserved, 3 ACPI tables (free after reading), 4 ACPI NVS, 5 defective, 6 disabled, 7 persistent.
            Up to 128 entries, empty entries are missing.
Usage:      call Memmap.Count(focus counter)                       → $counter = count (0: no map)
            prepare $base: number call Memmap.Entry(focus base)        → $pBase points to the entry, Carry = 0 if the number is too large
            prepare $base: number call Memmap.Get(base, focus counter, focus value, focus unit)          → $counter = base, $value = length, $unit = type; Carry as for Entry
            call Memmap.UsableBytes(focus counter)                → $counter = sum of all usable areas in bytes
            call Memmap.Top(focus counter)                        → $counter = highest address (exclusive) of a usable area
            prepare $base: address call Memmap.RegionEnd(keep base, focus counter)   → $counter = end (exclusive) of the usable area that contains the address
                                                       contains it, otherwise 0
            call Memmap.Claim(focus base, focus counter)          → $pBase = start, $counter = size of the free memory behind the program (Carry = 0: none)
            prepare $base: type call Memmap.TypeName(focus base)        → $pBase = name of the type (0-terminated)
Notes:      The entries are not sorted and can overlap with very old BIOS versions (sums are then too
            large). Programs at first see only the first GiB (identity mapping of ibytBMS); with Paging.MapAll the rest becomes reachable. Memory above that is reported but
            not reachable.
```

## Methods

### `Memmap.Count(focus counter)`

*asm method*

```text
Count: number of entries → $counter (r12). 0 if the BIOS delivered no map. Changes: r12 only.
```

### `Memmap.Entry(focus base)`

*asm method*  ·  prepare `$base@Index`

```text
Entry: $base = number (0-based) → $pBase = pointer to the entry (24 bytes). Carry = 1: ok, Carry = 0: no map or
number too large ($base stays unchanged then). Changes: rax.
```

### `Memmap.Get(base, focus counter, focus value, focus unit)`

*asm method*  ·  prepare `$base@Index`

```text
Get: $base = number (0-based) → $counter (r12) = base address, $value (r8) = length in bytes, $unit (r9) = type.
Carry = 1: ok, Carry = 0: no map or number too large. Changes: rax.
```

### `Memmap.UsableBytes(focus counter)`

*asm method*

```text
UsableBytes: sum of the lengths of all entries of type 1 → $counter (r12). Changes: rax, rcx, rdx.
```

### `Memmap.Top(focus counter)`

*asm method*

```text
Top: highest end address (exclusive) of a usable entry → $counter (r12), 0 without a map. Changes: rax, rcx, rdx.
```

### `Memmap.RegionEnd(keep base, focus counter)`

*asm method*  ·  prepare `$base@Address`

```text
RegionEnd: $base = address → $counter (r12) = end (exclusive) of the usable entry that contains the address; 0 if
none contains it. Changes: rax, rcx, rdx.
```

### `Memmap.Claim(focus base, focus counter)`

*asm method*

```text
Claim: the free memory behind the program, for the program alone. → $base = start (page aligned), $counter = size in
bytes. Carry = 1: set. Carry = 0: nothing free ($counter = 0). Changes: rax, rcx, rdx.
```

A program (`ibyt_app`) never picks a memory area itself: ibytBMS 0.40 and later put start and end into the cells 0x4C20
and 0x4C28 before the jump, `Claim` reads them. The area runs from the end of the program (including `.bss`, page
aligned) to the end of the usable region of the BIOS that holds the program, at most the end of the mapped memory
(0x4C18; `Paging.MapAll` raises it). The program divides the area itself (page tables for `Gfx.Open`, back buffer,
sound work area, heap) and owns all of it. An `ibyt_bare` image has no cells (they are 0): `Claim` then works the same
out from the end of the image, which gives the rest of the usable region that holds the image (below 640 KB).

```ibyt-frag
call Memmap.Claim(focus base, focus counter)
goto_flag not_carry NoMemory
// $pBase = start, $counter = size in bytes
```

### `Memmap.TypeName(focus base)`

*asm method*  ·  prepare `$base@Type`

```text
TypeName: $base = type → $pBase = pointer to the name (0-terminated). Changes: rax.
```

## Example

Print all areas of the memory map with start and size in KiB (tested in QEMU; not yet on real hardware):

```
ibyt_bare
import <BasicBare.ibyt>
import <Memmap.ibyt>

Start{
    call Memmap.Count(focus counter)
    compare($counter@Count = 0) goto_true NoMap

    $index: 0                                        // the number of the area (no call here lists index)
    ->Next->
        $base@Index: $index
        prepare $base@Index
        call Memmap.Get(base, focus counter, focus value, focus unit)
        goto_flag not_carry End
        $base@Number: $counter@Start
        $work@Digits: 12
        prepare $base@Number, $work@Digits
        call BasicBare.PrintHexFix(keep base, keep work, item)
        $base@Char: 10
        prepare $base@Char
        call BasicBare.PutChar(keep base, item, admin)
        $index++
        goto Next↑

    ->NoMap->
        $pBase@Text: "no memory map\n"
        prepare $base@Text
        call BasicBare.Print(keep base, item)

    ->End->
}
```

Note: the table is put at 0x4000 by the boot stage of ibyt_bare (see the header of the library). Anyone who overwrites the area 0x4000 to 0x4C0F destroys the map.

## Use in a program (how much memory do I own?)

A program never picks a memory area itself. `Claim` hands over the free memory behind the program; the program shares it out itself (page tables for `Gfx`, back buffer, heap).

```
ibyt_bare
import <BasicBare.ibyt>
import <Memmap.ibyt>

// How much free memory does the program own? Claim gives start and size (the program shares them out itself).
Start{
    call Memmap.Claim(focus base, focus counter)
    goto_flag not_carry NoMemory
    $base@Size: $counter
    $base /: 1024                                        // in KiB
    prepare $base@Kib
    call BasicBare.PrintInt(keep base, item)
    $pBase@Text: " KiB free\n"
    prepare $base@Text
    call BasicBare.Print(keep base, item)
    exit

    ->NoMemory
    $pBase@Text: "no free memory\n"
    prepare $base@Text
    call BasicBare.Print(keep base, item)
}
```

Tested in QEMU with 512 MB: `523136 KiB free`.
