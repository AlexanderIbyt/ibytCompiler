# Bios

**arbitrary BIOS calls (INT n) from 64-bit mode (only with ibyt_bare and ibyt_app).**

## Include

```
import <Bios.ibyt>
```

Call: `call Bios.Method(...)` (register lists and effects are given at the methods below).

## Overview

```text
Purpose:    The BIOS offers many services (graphics card INT 10h, disks INT 13h, clock INT 1Ah, ...), but only in 16-bit mode.
            Bios switches back to real mode for a moment, calls the interrupt and returns to 64-bit mode.
            Vbe uses it for the graphics mode, Disk for the disks.
Method:     The switching code is in library/BiosThunk.inc (ibyt_bare: in the start stage, ibyt_app: the compiler adds it
            to the program). The registers are in a block that you set with Put and read with Get. Every call
            switches the CPU twice: it is slow (milliseconds), but that does not matter for settings like the graphics mode.
Registers:  number 0 eax, 1 ebx, 2 ecx, 3 edx, 4 esi, 5 edi, 6 ebp (32 bits each), 7 es, 8 ds (16 bits each, segments).
Usage:      call Bios.Clear(_, admin)                          all registers to 0 (call first)
            prepare $base: number, $work: value call Bios.Put(keep base, keep work)
            prepare $base: number call Bios.Get(keep base, focus counter)            → $counter = value
            prepare $base: 0x10 call Bios.Int(keep base)              → Carry = carry flag of the BIOS after the call
            call Bios.Buffer(focus counter)                         → $counter = 0x70000 (64 KiB exchange buffer below 1 MiB)
            Example (set text mode 80x25):  call Bios.Clear(_, admin)  prepare $base: 0, $work: 3 call Bios.Put(keep base, keep work)  $base: 0x10  call Bios.Int(keep base)
Notes:      Pointers that the BIOS receives or returns are real-mode addresses segment:offset below 1 MiB. The buffer at
            0x70000 has segment 0x7000, offset 0..65535; a program puts data for the BIOS there (es = 0x7000, edi = 0) and
            reads answers from there. Disk and Vbe use the same buffer. During the call interrupts are off (except
            briefly in the BIOS), the keyboard is blocked, a key press stays in the controller. Changes the
            Register rax, rcx, rdx, rsi, rdi, r11 (Bios.Int).
```

## Methods

### `Bios.Clear(_, admin)`

*asm method*

```text
Clear: all registers of the block to 0. Changes: rax, rcx, rdi.
```

### `Bios.Put(keep base, keep work)`

*asm method*

```text
Put: $base = register number (0..8), $work = value. Numbers outside of 0..8 are ignored. Changes: nothing.
```

### `Bios.Get(keep base, focus counter)`

*asm method*

```text
Get: $base = register number (0..8) → $counter (r12) = value (number outside: 0). Changes: only r12.
```

### `Bios.Int(keep base)`

*asm method*

```text
Int: $base = interrupt number (for example 0x10) → calls the BIOS with the registers of the block, writes the answers
back. Carry = 1: the BIOS has set the carry flag (an error for most services). Changes: rax, rcx, rdx, rsi, rdi, r11.
```

### `Bios.Buffer(focus counter)`

*asm method*

```text
Buffer: → $counter (r12) = 0x70000, start of the 64 KiB exchange buffer below 1 MiB (segment 0x7000). Changes: only r12.
```

## Example

```
ibyt_bare
import <BasicBare.ibyt>
import <Bios.ibyt>

Start{
    // set text mode 80x25: INT 10h, AH = 0, AL = 3
    call Bios.Clear(_, admin)                         // all register values to 0
    $base@Register: 0                                 // number 0 = eax
    $work@Value: 3
    prepare $base@Register, $work@Value
    call Bios.Put(keep base, keep work)
    $base@Interrupt: 0x10
    prepare $base@Interrupt
    call Bios.Int(keep base)

    $pBase@Text: "text mode set\n"
    prepare $base@Text
    call BasicBare.Print(keep base, item)
}
```
