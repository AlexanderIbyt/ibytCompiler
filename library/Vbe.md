# Vbe

**Set the graphics mode of the graphics card (VESA BIOS Extensions; only with ibyt_bare and ibyt_app).**

## Include

```
import <Vbe.ibyt>
```

Call: `call Vbe.Method(...)` (register lists and effects are given at the methods below).

## Overview

```text
Purpose:    List modes, find and switch on a mode with a linear frame buffer (framebuffer), go back to
            text mode. Afterwards drawing is done with the library Gfx (or yourself: pixel = address Frame + y * Pitch + x * 4).
Method:     The BIOS of the graphics card knows the modes, but only in 16-bit mode. Vbe calls it through Bios (INT 10h, AX=4F00h to 4F02h).
            The frame buffer is usually above 1 GiB (for example 0xFD000000); to make it reachable,
            Paging.MapAll must have been called (Gfx.Open does that itself).
Usage:      call Vbe.Detect(keep work, focus counter, item, admin)                      → Carry = 1: VBE there, $counter = version (0x0200 = 2.0, 0x0300 = 3.0)
            prepare $base: no. call Vbe.ListMode(keep base, focus counter)          → Carry = 1: $counter = mode number no. (0-based). Carry = 0: list at its end
            prepare $base: mode call Vbe.ModeInfo(keep base, keep work, focus value, focus unit, focus counter, admin)       → Carry = 1: graphics mode with linear frame buffer; $counter = width,
                                                     $value = height, $unit = bits per pixel. Carry = 0: no such mode
            prepare $base: width, $work: height, $temp: bits call Vbe.FindMode(keep base, keep work, keep temp, keep value, keep unit, focus counter)
                                                   → Carry = 1: $counter = mode number; 0: there is no such mode
            prepare $base: mode call Vbe.SetMode(keep base, keep work, admin)        → Carry = 1: mode is on. Afterwards Frame, Pitch, Width, Height, Bpp, Shifts return the values
            call Vbe.Frame(focus counter)                       → $counter = address of the frame buffer
            call Vbe.Pitch(focus counter)  /  Width()  /  Height()  /  Bpp()      → $counter
            call Vbe.Shifts(focus value, focus unit, focus counter)                      → $counter = bit position red, $value = green, $unit = blue
            call Vbe.Font(keep work, focus counter, admin)                        → $counter = address of the BIOS 8x16 font (256 * 16 bytes), 0 = none
            call Vbe.TextMode(keep work, admin)                    → back to text mode 80x25 (clears the screen)
            prepare $base@Block call Vbe.Adopt(keep base, keep work, admin)   → takes over a screen that the loader switched on (UEFI)
Notes:      A program must call Vbe.TextMode before it ends, otherwise the screen stays in graphics mode and the
            final message cannot be seen. Modern computers with UEFI without BIOS compatibility (CSM) have no VBE:
            there Efi.Gop switches the screen on and Vbe.Adopt takes the values over.
            Vbe uses the first 1024 bytes of the exchange buffer of Bios (0x70000): answer block 0x70000, mode info
            0x70200, copy of the mode list 0x70400. A mode counts as usable only with bit 0 (supported), bit 4 (graphics), bit 7 (linear
            frame buffer) and, with more than 8 bits per pixel, with the memory model "direct color".
```

## Methods

### `Vbe.Detect(keep work, focus counter, item, admin)`

*asm method*

```text
Detect: asks the graphics card for VBE → Carry = 1: there, $counter (r12) = version. Copies the mode list to 0x70400.
```

### `Vbe.ListMode(keep base, focus counter)`

*asm method*  ·  prepare `$base@Number`

```text
ListMode: $base = no. (0-based) → Carry = 1: $counter (r12) = mode number. Carry = 0: list at its end (or Detect missing).
Changes: rax, r12.
```

### `Vbe.ModeInfo(keep base, keep work, focus value, focus unit, focus counter, admin)`

*asm method*  ·  prepare `$base@Mode`

```text
ModeInfo: $base = mode → Carry = 1: usable graphics mode; $counter (r12) = width, $value (r8) = height, $unit (r9) = bits
per pixel. Carry = 0: not usable. Afterwards the mode info is at 0x70200. Changes: rax, rcx, rdx, rsi, rdi, r11, r8, r9, r12.
```

### `Vbe.FindMode(keep base, keep work, keep temp, keep value, keep unit, focus counter)`

*asm method*  ·  prepare `$base@Width, $work@Height, $temp@Bits`

```text
FindMode: $base = width, $work = height, $temp = bits per pixel → Carry = 1: $counter (r12) = mode number.
Carry = 0: no mode with exactly these values (after Detect). Changes: rax, rcx, rdx, rsi, rdi, r11, r8, r9, r12.
```

### `Vbe.SetMode(keep base, keep work, admin)`

*asm method*  ·  prepare `$base@Mode`

```text
SetMode: $base = mode → switches on the mode with a linear frame buffer. Carry = 1: on, the values are ready (Frame, Pitch,
Width, Height, Bpp, Shifts). Carry = 0: not usable or rejected by the card; the screen stays in the old mode.
Changes: rax, rcx, rdx, rsi, rdi, r11, r8, r9, r12.
```

### `Vbe.TextMode(keep work, admin)`

*asm method*

```text
TextMode: back to text mode 80x25 (BIOS mode 3). The screen is cleared. Changes: rax, rcx, rdx, rsi, rdi, r11.
```

### `Vbe.Font(keep work, focus counter, admin)`

*asm method*

```text
Font: asks the BIOS for the built-in 8x16 font → $counter (r12) = address of the 256 characters of 16 bytes each (one byte per
row, bit 7 = left pixel), 0 if the BIOS does not deliver it. The table is in ROM below 1 MiB. Changes: rax, rcx, rdx, rsi, rdi, r11, r12.
```

### `Vbe.Adopt(keep base, keep work, admin)`

*asm method*  ·  prepare `$base@Block`

```text
Adopt: for a loader that has already switched the screen on (UEFI: Efi.Gop). $base = address of 8 int64 numbers: frame buffer, bytes per row,
width, height, bits per pixel, bit position red, green, blue (the same order as the values of Frame, Pitch, Width, Height, Bpp, Shifts).
The numbers are taken over; Gfx then works as after SetMode, without BIOS and without Paging.MapAll (the firmware has mapped the frame buffer).
The BIOS font is not there under UEFI: Efi.Gop therefore stores the address of its own font (256 * 16 bytes) after the call; Vbe.Font returns it, and 0 means "ask the BIOS".
You normally do not call Adopt yourself, Efi.Gop does it.
Changes: rax, rcx, rsi, rdi.
```

### `Vbe.Frame(focus counter)`

*asm method*

```text
Frame: → $counter (r12) = address of the frame buffer (0: no graphics mode). Changes: r12 only.
```

### `Vbe.Pitch(focus counter)`

*asm method*

```text
Pitch: → $counter (r12) = bytes per screen row. Changes: r12 only.
```

### `Vbe.Width(focus counter)`

*asm method*

```text
Width: → $counter (r12) = width in pixels. Changes: r12 only.
```

### `Vbe.Height(focus counter)`

*asm method*

```text
Height: → $counter (r12) = height in pixels. Changes: r12 only.
```

### `Vbe.Bpp(focus counter)`

*asm method*

```text
Bpp: → $counter (r12) = bits per pixel. Changes: r12 only.
```

### `Vbe.Shifts(focus value, focus unit, focus counter)`

*asm method*

```text
Shifts: → $counter (r12) = bit position of red, $value (r8) = green, $unit (r9) = blue in the pixel. Changes: r8, r9, r12.
```

## Example

```
ibyt_bare
import <BasicBare.ibyt>
import <Bios.ibyt>
import <Vbe.ibyt>

Start{
    call Vbe.Detect(keep work, focus counter, item, admin)
    goto_flag not_carry NoVbe

    // Is there a mode 1024 x 768 with 32 bits per pixel? Output: its number
    $base@Width: 1024
    $work@Height: 768
    $temp@Bits: 32
    prepare $base@Width, $work@Height, $temp@Bits
    call Vbe.FindMode(keep base, keep work, keep temp, keep value, keep unit, focus counter)
    goto_flag not_carry NoMode

    $base@Number: $counter@Mode
    prepare $base@Number
    call BasicBare.PrintHex(keep base, item)
    exit

    ->NoMode->
        $pBase@Text: "no mode 1024x768\n"
        prepare $base@Text
        call BasicBare.Print(keep base, item)
        exit

    ->NoVbe->
        $pBase@Text: "no VBE\n"
        prepare $base@Text
        call BasicBare.Print(keep base, item)
}
```

## Use in a program (choose a mode with a fallback)

`FindMode` asks for exactly one size, so a program lists its wishes in order of preference and takes the first one that exists. `SetMode` switches it on, `Gfx.Init` takes it over, `Vbe.Width` and its friends tell the real size.

```
ibyt_bare
import <BasicBare.ibyt>
import <Keyboard.ibyt>
import <Bios.ibyt>
import <Paging.ibyt>
import <Vbe.ibyt>
import <Gfx.ibyt>

// Choose your own mode: try 1280 x 1024 first, then 1024 x 768 (both with 32 bits per pixel)
Start{
    call Vbe.Detect(keep work, focus counter, item, admin)
    goto_flag not_carry NoVbe

    prepare $base: 1280, $work: 1024, $temp: 32
    call Vbe.FindMode(keep base, keep work, keep temp, keep value, keep unit, focus counter)
    goto_flag carry Found
    prepare $base: 1024, $work: 768, $temp: 32
    call Vbe.FindMode(keep base, keep work, keep temp, keep value, keep unit, focus counter)
    goto_flag not_carry NoMode

    ->Found
    $base@Mode: $counter                                 // FindMode delivers the mode number in $counter
    prepare $base@Mode
    call Vbe.SetMode(keep base, keep work, admin)
    goto_flag not_carry NoMode

    prepare $base@Space: 0x800000                        // room for the page tables, as with Gfx.Open
    call Gfx.Init(keep base, keep counter)
    goto_flag not_carry Leave

    prepare $base@Rgb: 0x2060A0
    call Gfx.Color(keep counter)
    call Gfx.Clear(keep base, keep work, keep temp, keep value)
    prepare $base@Rgb: 0xFFFFFF
    call Gfx.Color(keep counter)
    call Vbe.Width(focus counter)                        // the real size of the screen
    $base@X: $counter
    $base /: 2                                           // a white square in the middle
    $work@Y: 300
    $temp@Width: 40
    $value@Height: 40
    prepare $base@X, $work@Y, $temp@Width, $value@Height
    call Gfx.Fill(keep base, keep work, keep temp, keep value, keep unit, keep counter, item, admin)

    call Keyboard.Init(_, admin)
    ->Wait->
        call Keyboard.GetKey(_, focus base)
        compare ($base@Key = 0) goto_true Wait↑

    ->Leave
    call Gfx.Close(_)                                    // always back to text mode before the end
    exit

    ->NoMode
    ->NoVbe
    $pBase@Text: "no suitable graphics mode\n"
    prepare $base@Text
    call BasicBare.Print(keep base, item)
}
```

Tested in QEMU (1280 x 1024).

## Pitfall

Without BIOS compatibility (all UEFI-only computers) `Vbe.Detect` finds nothing and the other methods have nothing to work on. Check the carry of `Detect` and call `Efi.Gop` there, it hands the screen to `Vbe.Adopt`. `Vbe.TextMode` belongs before every exit of the program.
