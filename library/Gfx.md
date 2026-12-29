# Gfx

**Drawing in graphics mode: pixels, rectangles, lines, text (only with ibyt_bare and ibyt_app; 32 bits per pixel).**

## Include

```
import <Gfx.ibyt>
```

Call: `call Gfx.Method(...)` (register lists and effects are given at the methods below).

## Overview

```text
Purpose:    A program switches to graphics mode itself and draws on the screen. ibytBMS stays in text mode; Gfx
            is for programs that want graphics (games, diagrams, a desktop). A pixel is a 32-bit value in the frame buffer.
Method:     Open uses Vbe to look for a mode (width x height x 32), switches it on and makes sure with Paging.MapAll that the
            frame buffer (usually above 1 GiB) is reachable. Drawing goes directly into the frame buffer. The 8x16 character
            set comes from the BIOS (Vbe.Font). Everything is fitted to the screen edge (clipping): coordinates outside
            do no harm. Coordinates are signed (top left = 0, 0).
Usage:      prepare $base: 1024, $work: 768, $temp: 0x800000 call Gfx.Open(base, temp, keep work, counter, keep value, keep unit, item, admin)      → Carry = 1: graphics mode on.
                                 Carry = 0: the mode does not exist (program stays in text mode; try another size).
                                 $temp = room for page tables (4096-aligned, 4096 bytes free per GiB), see Paging.MapAll.
                                 If the program has already called Paging.MapAll, the room is not needed.
            prepare $base: 0xRRGGBB call Gfx.Color(keep counter)                  current drawing color (red, green, blue 0..255 each)
            prepare $base: x, $work: y call Gfx.Pixel(keep base, keep work, admin)            one pixel
            prepare $base: x, $work: y, $temp: width, $value: height call Gfx.Fill(keep base, keep work, keep temp, keep value, keep unit, keep counter, item, admin)      filled rectangle
            prepare $base: x0, $work: y0, $temp: x1, $value: y1 call Gfx.Line(keep base, keep work, keep temp, keep value, keep unit, keep counter, item, admin)      line from (x0,y0) to (x1,y1)
            prepare $base: x, $work: y, $value: character call Gfx.Char(keep base, keep work, keep value, keep unit, item, admin)   one character (8x16)
            prepare $base: x, $work: y, $pTemp: text call Gfx.Text(keep base, keep work, keep temp, keep value, keep unit)    text, 0-terminated; line break at character 10
            call Gfx.Clear(keep base, keep work, keep temp, keep value)                                  fill the whole screen with the color
            prepare $base: 0xRRGGBB call Gfx.Rgb(keep base, focus counter)                    → $counter = pixel value (without setting the color)
            prepare $base: pixel value call Gfx.ColorRaw(keep base)              set the color as a ready pixel value
            call Gfx.Close(_)                                  back to text mode (call before the end of the program!)
Notes:      Width, height, frame, pitch are asked from Vbe. The frame buffer is mapped uncached: filling large areas
            takes a few milliseconds on real hardware. Character set: text is on a transparent background (only
            the letter pixels are set); if you want a background, fill first with Fill. Modes with 8 or 16 bits per pixel
            are not supported (Open looks for 32 bits). The methods other than Open, Close and Clear change only rax, rcx, rdx, rsi,
            rdi, r11 (all other registers are kept).
```

## Methods

### `Gfx.Init(keep base, keep counter)`

*asm method*  ·  prepare `$base@Space`

```text
Init: takes over the mode switched on with Vbe (32 bits per pixel). $base = room for page tables as in Open. Carry = 1: ready.
Carry = 0: no 32-bit graphics mode switched on or the frame buffer is not reachable. Changes: rax, rcx, rdx, rsi, rdi, r11, r12.
```

### `Gfx.Open(base, temp, keep work, counter, keep value, keep unit, item, admin)`

*method*  ·  prepare `$base@Width, $work@Height, $temp@Space`

```text
Open: $base = width, $work = height, $temp = room for page tables → graphics mode on. Carry = 1: done (color white).
Carry = 0: nothing changed or back in text mode. Changes: rax, rcx, rdx, rsi, rdi, r11, r8, r9, r12.
```

### `Gfx.Close(_)`

*asm method*

```text
Close: back to 80x25 text mode. The screen is cleared. Changes: rax, rcx, rdx, rsi, rdi, r11.
```

### `Gfx.Rgb(keep base, focus counter)`

*asm method*  ·  prepare `$base@Rgb`

```text
Rgb: $base = 0xRRGGBB → $counter (r12) = pixel value for this mode. Does not set the color. Changes: rax, rcx, r12.
```

### `Gfx.Color(keep counter)`

*asm method*  ·  prepare `$base@Rgb`

```text
Color: $base = 0xRRGGBB → current drawing color. Changes: rax, rcx, rdx, rsi, rdi, r11 (and r12 is kept).
```

### `Gfx.ColorRaw(keep base)`

*asm method*  ·  prepare `$base@Pixel`

```text
ColorRaw: $base = ready pixel value → current drawing color. Changes: nothing.
```

### `Gfx.Pixel(keep base, keep work, admin)`

*asm method*  ·  prepare `$base@X, $work@Y`

```text
Pixel: $base = x, $work = y → one pixel in the current color. Outside of the screen: nothing. Changes: rax, rdi.
```

### `Gfx.Fill(keep base, keep work, keep temp, keep value, keep unit, keep counter, item, admin)`

*asm method*  ·  prepare `$base@X, $work@Y, $temp@Width, $value@Height`

```text
Fill: $base = x, $work = y, $temp = width, $value = height → filled rectangle in the current color, cut off at the edge.
Changes: rax, rcx, rdx, rsi, rdi, r11.
```

### `Gfx.Clear(keep base, keep work, keep temp, keep value)`

*asm method*

```text
Clear: fills the whole screen with the current color. Changes: rax, rcx, rdx, rsi, rdi, r11.
```

### `Gfx.Line(keep base, keep work, keep temp, keep value, keep unit, keep counter, item, admin)`

*asm method*  ·  prepare `$base@X0, $work@Y0, $temp@X1, $value@Y1`

```text
Line: $base = x0, $work = y0, $temp = x1, $value = y1 → line (Bresenham) in the current color, cut off at the edge.
Changes: rax, rcx, rdx, rsi, rdi, r11.
```

### `Gfx.Char(keep base, keep work, keep value, keep unit, item, admin)`

*asm method*  ·  prepare `$base@X, $work@Y, $value@Char`

```text
Char: $base = x, $work = y, $value = character (0..255) → one 8x16 character in the current color (only the letter pixels).
Changes: rax, rcx, rdx, rsi, rdi, r11.
```

### `Gfx.Text(keep base, keep work, keep temp, keep value, keep unit)`

*asm method*  ·  prepare `$base@X, $work@Y, $temp@Text`

```text
Text: $base = x, $work = y, $pTemp = text (0-terminated) → text in the current color, 8 pixels per character, 16 pixels per row.
Character 10 begins a new row at x. Changes: rax, rcx, rdx, rsi, rdi, r11.
```

## More methods

### `Gfx.TextScale(keep base)`

*asm method*  ·  prepare `$base@Scale`

```text
TextScale: $base = magnification 1..16 (Char and Text draw each pixel of the character set as a square). Changes: nothing.
```

### `Gfx.TextBack(keep counter)`

*asm method*  ·  prepare `$base@Rgb`

```text
TextBack: $base = 0xRRGGBB → background color of the characters (Char, Text, Number). With TextBackOff transparent again.
Changes: rax, rcx, rdx, rsi, rdi, r11 (and r12 is kept).
```

### `Gfx.TextBackOff(_)`

*asm method*

```text
TextBackOff: characters are on a transparent background again. Changes: nothing.
```

### `Gfx.Number(keep base, keep work, keep value, keep unit, keep admin)`

*asm method*  ·  prepare `$base@X, $work@Y, $value@Number`

```text
Number: $base = x, $work = y, $value = number (signed) → decimal number as text, like Text. Changes: rax, rcx, rdx, rsi, rdi, r11.
```

### `Gfx.BackSize(focus counter)`

*asm method*

```text
BackSize: $counter = bytes that a back buffer needs (width * height * 4). Changes: nothing else.
```

### `Gfx.BackOn(keep base)`

*asm method*  ·  prepare `$base@Buffer`

```text
BackOn: $base = address of a buffer with BackSize bytes (in mapped memory, free). From now on all methods draw there,
the screen changes only with Present. Carry = 1: ok, Carry = 0: no graphics mode open. Changes: rax.
```

### `Gfx.BackOff(_)`

*asm method*

```text
BackOff: draws directly on the screen again. Changes: rax.
```

### `Gfx.Present(_, item, admin)`

*asm method*

```text
Present: copies the back buffer to the screen (scaled and centered after Gfx.Virtual). Carry = 0 if no back buffer is on. Changes: rax, rcx, rdx, rsi, rdi, r11 (r8-r10 are restored).
```

### `Gfx.Virtual(keep base, keep work, keep temp, item, admin)`

*asm method*

```text
Virtual: $base x $work = size of a virtual screen. The program draws in that size, and Present scales the picture
to the real screen (nearest neighbour, centered, black bars where the shapes differ). So a program takes about the same
share of the screen on every computer. $temp = 0: any factor (for example 1.4), $temp = 1: whole factors only (1, 2, 3).
Call it after BackOn (Game.Init does that). The virtual size must not be larger than the real screen.
$base = 0 switches it off. Carry = 0: no back buffer, size 0 or larger than the screen (nothing changed).
After it Gfx.Width / Gfx.Height give the virtual size. Present is a little slower while it is on (one scaled row is built in RAM, then copied).
Changes: rax, rcx, rdx, rsi, rdi, r11.
```

### `Gfx.GetPixel(keep base, keep work, focus counter, admin)`

*asm method*  ·  prepare `$base@X, $work@Y`

```text
GetPixel: $base = x, $work = y → $counter = pixel value (0 outside). Changes: rax, rdi.
```

### `Gfx.Rect(keep base, keep work, keep temp, keep value, keep unit, keep counter)`

*asm method*  ·  prepare `$base@X, $work@Y, $temp@Width, $value@Height`

```text
Rect: $base = x, $work = y, $temp = width, $value = height → frame (1 pixel) in the current color. Changes: rax, rcx, rdx, rsi, rdi, r11.
```

### `Gfx.Circle(keep base, keep work, keep temp, keep value, keep unit, keep counter)`

*asm method*  ·  prepare `$base@X, $work@Y, $temp@Radius`

```text
Circle: $base = center x, $work = y, $temp = radius → circle line (midpoint method). Changes: rax, rcx, rdx, rsi, rdi, r11.
```

### `Gfx.Disc(keep base, keep work, keep temp, keep value, keep unit, keep counter)`

*asm method*  ·  prepare `$base@X, $work@Y, $temp@Radius`

```text
Disc: like Circle, but a filled circle. Changes: rax, rcx, rdx, rsi, rdi, r11.
```

### `Gfx.TriFill(keep base, keep work, keep temp, keep value, keep unit, keep counter, item, admin)`

*asm method*  ·  prepare `$base@X0, $work@Y0, $temp@X1, $value@Y1, $unit@X2, $counter@Y2`

```text
TriFill: $base = x0, $work = y0, $temp = x1, $value = y1, $unit = x2, $counter = y2 → filled triangle. Changes: rax, rcx, rdx, rsi, rdi, r11.
```

### `Gfx.Key(keep base)`

*asm method*  ·  prepare `$base@Rgb`

```text
Key: $base = 0xRRGGBB → transparent color for Blit (pixels of this color are not drawn). KeyOff: no transparency.
Changes: nothing.
```

### `Gfx.KeyOff(_)`

*asm method*

```text
KeyOff: no transparent color any more for Blit (cancels Key; pixels of every color are drawn again). Changes: nothing.
```

### `Gfx.SrcWidth(keep base)`

*asm method*  ·  prepare `$base@Pixels`

```text
SrcWidth: $base = pixels per row of the picture file for Blit (0 = width of the cut-out). For cut-outs from a sprite sheet.
Changes: nothing.
```

### `Gfx.Blit(keep base, keep work, keep temp, keep value, keep unit, keep item, keep admin)`

*asm method*  ·  prepare `$base@X, $work@Y, $temp@Image, $value@Width, $unit@Height`

```text
Blit: $base = x, $work = y, $temp = picture (32 bits per pixel as 0x00RRGGBB, row by row), $value = width, $unit = height
→ picture at (x, y), cut off at the edge; pixels in the key color stay transparent. Changes: rax, rcx, rdx, rsi, rdi, r11.
```

### `Gfx.OpenBest(base, temp, work, counter, value, unit, item, admin)`

*method*  ·  prepare `$temp@Space`

```text
OpenBest: tries 1024x768, then 800x600, then 640x480 (32 bits per pixel each). $temp = room for page tables as in Open.
Carry = 1: graphics mode on (width and height at Vbe.Width / Vbe.Height). Carry = 0: no mode. Changes as Open.
```

## Example

```
ibyt_bare
import <BasicBare.ibyt>
import <Keyboard.ibyt>
import <Bios.ibyt>
import <Paging.ibyt>
import <Vbe.ibyt>
import <Gfx.ibyt>

Start{
    // switch on graphics mode (1024x768, otherwise 800x600, otherwise 640x480), 0x800000 = room for page tables
    $temp@Space: 0x800000
    prepare $temp@Space
    call Gfx.OpenBest(base, temp, work, counter, value, unit, item, admin)
    goto_flag not_carry NoMode

    $base@Rgb: 0x203060                              // dark blue background
    prepare $base@Rgb
    call Gfx.Color(keep counter)
    $base@X: 0
    $work@Y: 0
    $temp@Width: 2000
    $value@Height: 2000
    prepare $base@X, $work@Y, $temp@Width, $value@Height
    call Gfx.Fill(keep base, keep work, keep temp, keep value, keep unit, keep counter, item, admin)

    $base@Rgb: 0xFFD000                              // yellow circle
    prepare $base@Rgb
    call Gfx.Color(keep counter)
    $base@X: 200
    $work@Y: 150
    $temp@Radius: 60
    prepare $base@X, $work@Y, $temp@Radius
    call Gfx.Disc(keep base, keep work, keep temp, keep value, keep unit, keep counter)

    $base@Rgb: 0xFFFFFF                              // white text
    prepare $base@Rgb
    call Gfx.Color(keep counter)
    $base@X: 40
    $work@Y: 40
    $pTemp@Text: "Hello graphics"
    prepare $base@X, $work@Y, $temp@Text
    call Gfx.Text(keep base, keep work, keep temp, keep value, keep unit)

    call Keyboard.Init(_, admin)                     // wait for a key
    ->Wait->
        call Keyboard.GetKey(_, focus base)
        compare ($base@Key = 0) goto_true Wait↑

    call Gfx.Close(_)
    exit

    ->NoMode->
        $pBase@Text: "no graphics mode\n"
        prepare $base@Text
        call BasicBare.Print(keep base, item)
}
```

## Use in a program (your own mode)

`Gfx.OpenBest` is the easy way (1024x768, then 800x600, then 640x480). A program that wants other sizes asks `Vbe` itself and lets `Gfx.Init` take over the mode: first choice 1280x1024, then 1024x768, and always `Gfx.Close` before the end.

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

Tested in QEMU (1280 x 1024): blue screen with a white square in the middle.

## Pitfall

Call `Gfx.Close` before every end of the program, otherwise the screen stays in graphics mode and the last message cannot be read. With the back buffer on (`BackOn`) nothing appears before `Gfx.Present`. Colors are `0xRRGGBB` for `Color`, but `ColorRaw` takes the finished pixel value of the mode (see `Rgb`).
