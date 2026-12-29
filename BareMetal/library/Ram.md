# Ram

**Use all the RAM with `heap` (ibyt_bare and ibyt_app).**

## Include

```
import <Memmap.ibyt>
import <Paging.ibyt>
import <Ram.ibyt>
```

Call: `call Ram.All(focus counter, item, admin)`. Memmap and Paging come before Ram in the imports (libraries do not import each other).

## Overview

```text
Purpose:    An ibyt_bare image owns the whole computer, and so does an ibyt_app program once ibytBMS has started it. heap and free start with the memory behind the image,
            up to the end of its BIOS area and the first GiB (the only part that is mapped at start). Ram.All gives the heap all the rest.
Method:     Ram.All makes the memory above the first GiB reachable (Paging.MapAll; the room for the page tables, 4096 bytes per GiB, comes from the heap and is never given back)
            and puts every usable area of the memory map behind the old end of the heap into the free list.
Rules:      Call it once at the start. The program needs at least one heap statement (the heap runtime is only written then).
            A block lies in one piece of RAM: the largest block is the largest area of the memory map. A hole that the hardware reserves (for example 2 MiB at 0x20000000
            on some laptops) cannot be crossed.
            Use heap and free, or Memmap.Claim with your own partitioning, not both. At most 64 free pieces in the heap; that is enough for a normal memory map.
Image/app:  The same program text runs as ibyt_bare image and as ibyt_app program under ibytBMS; only the directive changes. The app gets all RAM behind its own end
            (ibytBMS gives the start in the cell 0x4C20). What lies below the load address (BIOS and the areas of ibytBMS, 8 MiB at the moment) stays outside.
Tested:     QEMU: 512 MiB (510 MiB taken), 4 GiB (4094), 5 GiB (5118), and with a faked 2 MiB hole at 0x20000000 (4092 MiB, no block touches the hole);
            as app under ibytBMS 0.40: 511 MiB usable, 503 taken; 128 MiB: 119; 5 GiB: 5111 of 5119 MiB. No block overlaps another. Not yet on real hardware.
```

## Methods

### `Ram.All(focus counter, item, admin)`

*asm method*

```text
All: makes all usable RAM available to heap and free.
Carry = 1: $counter (r12) = bytes free in the heap now. Carry = 0: no memory map or no heap, nothing changed.
```

To find out the RAM before: `call Memmap.UsableBytes(focus counter)` gives the bytes that the BIOS reports as usable.

## Example

Show the RAM, take it all and use a block of 1.5 GB (more than the first GiB). Compiled and run in QEMU with `-m 2048`: `2047 MiB usable`, `2046 MiB in the heap`, `big block works`.

```
ibyt_bare
import <BasicBare.ibyt>
import <Memmap.ibyt>
import <Paging.ibyt>
import <Ram.ibyt>

Start{
    call Memmap.UsableBytes(focus counter)           // what the BIOS reports as usable
    $base: $counter
    $base >>: 20                                     // in MiB
    prepare $base
    call BasicBare.PrintInt(keep base, item)
    prepare $pBase: " MiB usable\n"
    call BasicBare.Print(keep base, item)

    call Ram.All(focus counter, item, admin)         // the heap gets all the rest
    goto_flag not_carry Failed↓
    $base: $counter
    $base >>: 20
    prepare $base
    call BasicBare.PrintInt(keep base, item)
    prepare $pBase: " MiB in the heap\n"
    call BasicBare.Print(keep base, item)

    heap byte Table[1500000000]                      // 1.5 GB: more than the first GiB
    $pBase: Table
    $base: 7
    $pBase[0]: $base
    $pBase: Table
    $base: 1400000000
    $temp: 9
    $pBase[$base]: $temp
    prepare $pBase: "big block works\n"
    call BasicBare.Print(keep base, item)
    goto Stop↓
    ->Failed
    prepare $pBase: "Error\n"
    call BasicBare.Print(keep base, item)
    ->Stop
    goto Stop↑
}
```

## Use in a program (a big table or a picture buffer)

A program that works with large data (a picture, a database in memory, a recorded sound) declares it as `heap byte Name[size]` after `Ram.All`; it does not need to know where the memory is. The example above does that with a block of 1.5 GB and writes into its first byte and into a byte far behind the first GiB.

## Pitfall

Without a `heap` statement the heap runtime is not written and `Ram.All` fails. Do not mix `heap` with `Memmap.Claim`: both would hand out the same memory. A block can never be larger than the largest area of the memory map, so a computer with 4 GiB of RAM does not give 4 GiB in one block.
