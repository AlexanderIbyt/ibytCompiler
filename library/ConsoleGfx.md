# ConsoleGfx

**Console games: dot graphics (one dot = 2 characters wide), sprites with frame sequences, drawing tools, collision, keyboard without waiting.**

## Include

```
import <ConsoleGfx.ibyt>
```

Call: `call ConsoleGfx.Method(...)`. The register lists are given at the methods below; `prepare` lines with names are in the source text before each method.

## Overview

```text
Meant for games and animations in the terminal. Everyday things (text, reading lines, colors) are in Console.
What is in both modules (Clear, SetCursor, CursorOn/Off, RawOn/RawOff, GetKey, UpdateSize, Sleep, Color, KEY_*)
is a copy here, so that a game only needs ConsoleGfx. The copies each have their own state:
always call RawOn and RawOff from the same module. UpdateSize measures in dots here (Width = columns / 2, Height = rows - 1).
Dot coordinates are 0-based. A dot is a cell with 2 spaces in the background color.
```

The module needs a terminal (`needs not ibyt_bare`).

## Typical flow

```text
call ConsoleGfx.RawOn(=)             terminal to "immediate, without echo"
call ConsoleGfx.CursorOff(=)
call ConsoleGfx.Fit(_, keep base, keep temp, keep work, keep value)             measure the size
... draw (SetPoint, DrawSprite, Line, ...), keys with GetKey, pauses with Sleep ...
call ConsoleGfx.CursorOn(=)
call ConsoleGfx.RawOff(=)            ALWAYS at the end
```

For calm pictures: `BufferOn`, then draw, then `Present` (see frame buffer). For games with many changes: `ShadowOn` (see shadow buffer).

## Data and defines

**`consoleGfxPub64`** (publicly readable): `Width` (width in dots, default 40), `Height` (height in rows, default 20), `Contact` (result of the collider, bits), `HitSprite` (sprite that was hit, -1 = none). `UpdateSize` and `Fit` set Width and Height.

**Keys** (`GetKey`): `KEY_UP` 128, `KEY_DOWN` 129, `KEY_RIGHT` 130, `KEY_LEFT` 131; otherwise the ASCII value.

**Anchors** (for `DrawAdjust`, `PlaceSprite`): horizontal `LEFT` 0, `HCENTER` 1, `RIGHT` 2; vertical `TOP` 0, `VMIDDLE` 4, `BOTTOM` 8. Ready-made: `TOP_LEFT` 0, `TOP_CENTER` 1, `TOP_RIGHT` 2, `MIDDLE_LEFT` 4, `CENTER` 5, `MIDDLE_RIGHT` 6, `BOTTOM_LEFT` 8, `BOTTOM_CENTER` 9, `BOTTOM_RIGHT` 10.

**Colors** (`enum Color`, 0 to 15): Black, Red, Green, Yellow, Blue, Magenta, Cyan, White, Gray, BrightRed, BrightGreen, BrightYellow, BrightBlue, BrightMagenta, BrightCyan, BrightWhite.

**Sprites:** `SPRITE_MAX` = 32 (number 0 to 31), every sprite has `SPRITE_FRAMES` = 5 frames (0 to 4), every frame up to 10 rows x 30 columns. `SPRITE_IMAGES` = `SPRITE_MAX * SPRITE_FRAMES` (160), `SPRITE_BYTES` = `SPRITE_IMAGES * 300`. Numbers from `SPRITE_MAX` up are rejected by `BuildSprite`, `BuildFrame`, `DrawSprite`, `ClearSprite`, `MoveSprite`, `PlaceSprite`, `SetFrame`, `SetCycle`, `NextFrame` and `MoveAnim` with Carry = 0.

**Hit bits** (`Contact`): `HIT_LEFT` 1, `HIT_RIGHT` 2, `HIT_TOP` 4, `HIT_BOTTOM` 8.

**Buffers:** `OUT_MAX` = 32768 bytes (frame buffer). Shadow buffer: `FRAME_COLS` = 512 columns, `FRAME_ROWS` = 128 rows, `FRAME_BYTES` = `FRAME_COLS * 256`, `FRAME_QWORDS` = `FRAME_COLS * 32`.

## Terminal and keyboard

### `ConsoleGfx.RawOn(_, item, admin)`

*asm method*

```text
Set the terminal to "immediate, no echo, no waiting".
out: Carry = 1 ok, Carry = 0 (stdin is not a terminal)
changes: rax, rcx, rdx, rsi, rdi, r11
```

### `ConsoleGfx.RawOff(_, item, admin)`

*asm method*

```text
Restore the terminal. ALWAYS call at the end of the program!
Writes out a full frame buffer beforehand.
changes: rax, rcx, rdx, rsi, rdi, r11
```

### `ConsoleGfx.GetKey(focus base, item, admin)`

*asm method*

```text
Get one key, does not wait.
out: Carry = 1 -> key in r14 ($base), Carry = 0 -> no key
     character = ASCII value, arrows: 128 up, 129 down, 130 right, 131 left
changes: rax, rcx, rdx, rsi, rdi, r11, r14
```

### `ConsoleGfx.Sleep(keep base, item, admin)`

*asm method*

```text
Pause. prepare $base@Milliseconds
in: r14 = milliseconds
A full frame buffer is written beforehand.
```

### `ConsoleGfx.UpdateSize(_, item, keep admin)`

*asm method*

```text
Measures the terminal and sets consoleGfxPub64.Width (columns / 2) and Height (rows - 1).
```

### `ConsoleGfx.Fit(_, keep base, keep temp, keep work, keep value)`

*asm method*

```text
Measures the terminal (UpdateSize), checks the minimum size and cuts to the maximum size.
prepare $base@MinWidth, $temp@MinHeight, $work@MaxWidth, $value@MaxHeight
in:  $base = min. width, $temp = min. height, $work = max. width, $value = max. height (in dots; 0 = unlimited)
out: Carry = terminal measured and large enough; Width / Height are then set
```

### `ConsoleGfx.CursorOff(_, item, admin)` / `ConsoleGfx.CursorOn(_, item, admin)`

*asm methods*

```text
Hide / show the cursor again. In the frame buffer the output is collected.
```

## Screen, dots, color

### `ConsoleGfx.Clear(base, item, admin)`

*method*

```text
Clears the whole screen and puts the cursor at the top left.
```

### `ConsoleGfx.SetCursor(base, keep temp, work, index, slot, item, admin)`

*method*

```text
Sets the text cursor. prepare $base@Column, $temp@Row
```

### `ConsoleGfx.SetPointColor(keep base)`

*method*

```text
Remembers the color for the following dots (nothing is drawn). prepare $base@Color
```

### `ConsoleGfx.SetPoint(base, keep temp, index, counter, slot, item, admin)`

*method*

```text
Sets a dot in the current dot color.
prepare $base@X, $temp@Y
in: $base = x, $temp = y  (point coordinates, 0-based)
Destroys $index, $counter and $slot (Plot spares them).
```

### `ConsoleGfx.MovePoint(focus base, keep temp, focus value, focus unit, focus counter, item, admin)`

*asm method*

```text
Moves the current dot (erases the old one, draws the new one).
prepare $base@Dx, $temp@Dy
in:  r14 = dx, r15 = dy (-1 / 0 / +1)
out: Carry = 1 moved, Carry = 0 blocked (edge)
```

### `ConsoleGfx.ClearPoint(focus base, focus counter, item, admin)`

*asm method*

```text
Erases the current dot.
```

### `ConsoleGfx.DrawRow(_, base, temp, index, counter, slot, item, admin, xmm2)`

*method*

```text
Draws a row from text: '#' = dot.
prepare $base@Row, $temp@Y
in: $pBase = row (23 characters, '#' = dot), $temp = y position relative to OffY
```

### `ConsoleGfx.DrawAdjust(_, keep base, keep temp, keep work)`

*asm method*

```text
Sets OffX/OffY so that an object of size $temp x $work lies at the position $base.
prepare $base@Anchor, $temp@Width, $work@Height
in:  $base = position (TOP_LEFT ... BOTTOM_RIGHT, see anchors), $temp = width in dots, $work = height in rows
out: OffX, OffY (top left); needs UpdateSize (Width, Height)
```

### `ConsoleGfx.Plot(_, keep base, keep temp, keep work)`

*asm method*

```text
Sets a dot in color $work. The color then stays the current dot color (like SetPointColor).
Does not destroy $index, $counter and $slot, unlike SetPoint.
prepare $base@X, $temp@Y, $work@Color
in: $base = x, $temp = y, $work = color   out: Carry = in the field
```

### `ConsoleGfx.Erase(_, keep base, keep temp)`

*asm method*

```text
Erases a dot (empty field, terminal background). Spares $index, $counter and $slot.
prepare $base@X, $temp@Y
in: $base = x, $temp = y   out: Carry = in the field
```

### `ConsoleGfx.GetPoint(_, keep base, keep temp)`

*asm method*

```text
Color of the dot (x, y). Needs TrackOn or ShadowOn.
prepare $base@X, $temp@Y
in: $base = x, $temp = y   out: _ = color, Carry = dot set (no Carry: empty / outside)
```

## Lines and areas

All three draw in the color of `SetPointColor` and clip at the edge.

### `ConsoleGfx.Line(_, keep base, keep temp, keep work, keep value, keep peta)`

*asm method*

```text
Line.  prepare $base@X0, $temp@Y0, $work@X1, $value@Y1
in: $base = x0, $temp = y0, $work = x1, $value = y1
```

### `ConsoleGfx.Rect(_, keep base, keep temp, keep work, keep value)`

*asm method*

```text
Rectangle, outline only.  prepare $base@X, $temp@Y, $work@Width, $value@Height
in: $base = x, $temp = y, $work = width, $value = height
```

### `ConsoleGfx.FillRect(_, keep base, keep temp, keep work, keep value, keep peta)`

*asm method*

```text
Filled rectangle.  prepare $base@X, $temp@Y, $work@Width, $value@Height
in: $base = x, $temp = y, $work = width, $value = height
```

## Sprites

A sprite is built row by row from text: `.` = transparent, `#` = dot color, `1`-`9` and `a`-`f` = colors 1 to 15. It has up to 5 frames; what is drawn, moved and used by the collider is always the **current** frame (frame 0 first). The frames may have different sizes.

### `ConsoleGfx.BuildSprite(_, keep base, keep temp, keep work)`

*asm method*

```text
Builds a row of frame 0. prepare $base@Row, $temp@Line, $work@Sprite
in:  $base = row as text, $temp = row number 0..9, $work = sprite number 0 .. SPRITE_MAX - 1 (32)
out: Carry = valid; SpriteW/SpriteH grow with it; row 0 begins a new sprite
```

### `ConsoleGfx.BuildFrame(_, keep base, keep temp, keep work, keep value, item, keep admin)`

*asm method*

```text
Like BuildSprite, but for frame $value (0 .. 4) of the sprite $work. Row 0 begins a new frame.
prepare $base@Row, $temp@Line, $work@Sprite, $value@Frame
in:  $base = row as text, $temp = row number 0..9, $work = sprite number, $value = image 0..4
The first image built is the current one at once; DrawSprite always shows the current image.
```

### `ConsoleGfx.DrawSprite(_, keep base, keep temp, keep work, admin, keep peta)`

*asm method*

```text
Draws a sprite (without erasing the old one). Parts outside the field are clipped.
prepare $base@Sprite, $temp@X, $work@Y
in: $base = number, $temp = x, $work = y (also negative)   out: Carry = valid number
```

### `ConsoleGfx.ClearSprite(_, keep base, admin, keep peta)`

*asm method*

```text
Erases a drawn sprite. prepare $base@Sprite
in: $base = number   out: Carry = it was drawn
```

### `ConsoleGfx.MoveSprite(_, keep base, keep temp, keep work, admin, keep peta)`

*asm method*

```text
Moves a drawn sprite by ($temp, $work). The whole sprite must stay in the field.
prepare $base@Sprite, $temp@Dx, $work@Dy
in: $base = number, $temp = dx, $work = dy   out: Carry = moved, no carry = blocked
```

### `ConsoleGfx.PlaceSprite(_, keep base, keep temp)`

*asm method*

```text
Puts a sprite at an anchor (TOP_LEFT ... BOTTOM_RIGHT) and draws it.
prepare $base@Sprite, $temp@Anchor
in: $base = sprite number, $temp = anchor (e.g. 9 = BOTTOM_CENTER)   out: Carry = drawn
```

### `ConsoleGfx.SetFrame(_, keep base, keep temp, admin, keep peta)`

*asm method*

```text
Switches to frame $temp (0 .. number of built frames - 1) of the sprite $base. If the sprite is drawn,
the old frame is erased and the new one is drawn at the same place (one write).
prepare $base@Sprite, $temp@Frame
in: $base = sprite number, $temp = frame   out: Carry = valid
```

### `ConsoleGfx.NextFrame(_, keep base, item)`

*asm method*

```text
Switches to the next frame in the cycle (at the end back to the first). Cycle = all built frames,
as long as SetCycle does not say otherwise.
prepare $base@Sprite
in: $base = sprite number   out: Carry = valid
```

### `ConsoleGfx.SetCycle(_, keep base, keep temp, keep work)`

*asm method*

```text
Sets the cycle for NextFrame: $temp = first frame, $work = count (0 = all built frames).
Example: frame 0 = standing, frames 1..4 = walking -> SetCycle(id, 1, 4).
prepare $base@Sprite, $temp@First, $work@Count
in: $base = sprite number   out: Carry = valid
```

### `ConsoleGfx.MoveAnim(_, keep base, keep temp, keep work)`

*asm method*

```text
MoveSprite and, if the move succeeded, the next frame at once: one step = one figure phase.
prepare $base@Sprite, $temp@Dx, $work@Dy
in: $base = number, $temp = dx, $work = dy   out: Carry = moved
```

## Collision

Checks whether sprites touch (frames of the sprites; adjacent edges and overlap count). Only drawn sprites (`DrawSprite`) are compared. The result is in `consoleGfxPub64.Contact` as bits `HIT_LEFT` 1, `HIT_RIGHT` 2, `HIT_TOP` 4, `HIT_BOTTOM` 8. With overlap the side with the smallest penetration depth counts; corners set two bits. `consoleGfxPub64.HitSprite` = number of the sprite that was hit (with `CollideAny` the first one, -1 = none).

### `ConsoleGfx.Collide(_, keep base, keep temp)`

*asm method*

```text
Two sprites.  prepare $base@SpriteA, $temp@SpriteB
in: $base = sprite A, $temp = sprite B   out: Carry = contact
```

### `ConsoleGfx.CollideAny(_, keep base)`

*asm method*

```text
One sprite against all others.  prepare $base@Sprite
in: $base = sprite A   out: Carry = contact
```

### `ConsoleGfx.CollideWall(_, keep base)`

*asm method*

```text
One sprite against the edge of the field.  prepare $base@Sprite
in: $base = sprite A   out: Carry = contact
```

## Frame buffer

With `BufferOn` all drawing calls (Clear, SetCursor, SetPoint, MovePoint, ClearPoint, sprites, CursorOn/Off) collect their output in a buffer of `OUT_MAX` bytes. `Present` writes everything with one call: no flicker, one syscall per frame instead of one per dot. Without `BufferOn` (default) it is written at once. `Sleep` and `RawOff` write a full buffer first. If the buffer is full, it is written before appending. At the end of the program do not forget `Present` or `BufferOff`.

### `ConsoleGfx.BufferOn(_)` / `ConsoleGfx.Present(_)` / `ConsoleGfx.BufferOff(_)`

*asm methods*

```text
BufferOn:  collect from now on.
Present:   writes what has been collected (in shadow mode the changes of the shadow buffer).
BufferOff: Present, then back to immediate writing.
changes: rax, rcx, rdx, rsi, rdi, r11
```

## Tracking and shadow buffer

`GetPoint` and `Collide` need a tracked picture (frame).

### `ConsoleGfx.TrackOn(_)` / `ConsoleGfx.TrackOff(_)`

*asm methods*

```text
Tracking on/off: the frame is tracked, the output continues as normal.
```

### `ConsoleGfx.ShadowOn(_, keep admin)`

*asm method*

```text
Shadow buffer on: from now on drawing happens only in the frame, Present outputs only the changes
(compares the wanted picture with what the terminal shows). Good for games with a lot of movement.
```

### `ConsoleGfx.ShadowOff(_)`

*asm method*

```text
Back to immediate writing (changes are output beforehand); Track stays on.
```

## Game helpers

### `ConsoleGfx.Rand(_, keep base, keep temp)`

*asm method*

```text
Random number from $base to $temp (both included, rdrand), result in _. If $temp < $base, $base comes out.
prepare $base@Min, $temp@Max
```

### Status line: `StatusBegin`, `StatusText`, `StatusInt`

*asm methods:* `StatusBegin(_, item, admin)`, `StatusText(_, keep base, item)`, `StatusInt(_, keep base, item, admin)`

```text
The row below the field (row Height + 1).
StatusBegin: cursor into the row, clear the row, standard colors.
StatusText:  appends a text (terminated with 0). in: $base = pointer to the text
StatusInt:   appends a number (also negative).         in: $base = number
Also works in shadow and buffer mode and is not written into the frame.
```

### `ConsoleGfx.Banner(_, keep base, item, admin)`

*asm method*

```text
A text in the middle of the field: bar (white, bold on red) at half height, centered horizontally.
prepare $base@Text   in: $base = pointer to the text (terminated with 0)
Is not written along; in shadow mode the shadow becomes invalid, so that the next Present restores the picture.
```

## Example

```
import <Basic.ibyt>
import <ConsoleGfx.ibyt>

Start{
    call ConsoleGfx.UpdateSize(=)           // Width/Height in dots (1 dot = 2 columns x 1 row)
    call ConsoleGfx.Clear(=)
    call ConsoleGfx.CursorOff(=)
    call ConsoleGfx.BufferOn(_)

    // rectangle 10 x 5 dots in red, at x = 3, y = 2
    $base@Color: ConsoleGfx.Color.Red
    prepare $base@Color
    call ConsoleGfx.SetPointColor(keep base)
    $base@X: 3
    $temp@Y: 2
    $work@Width: 10
    $value@Height: 5
    prepare $base@X, $temp@Y, $work@Width, $value@Height
    call ConsoleGfx.FillRect(_, keep base, keep temp, keep work, keep value, keep peta)

    call ConsoleGfx.Present(_)                           // output everything with one call
    $base@Milliseconds: 1000
    prepare $base@Milliseconds
    call ConsoleGfx.Sleep(=)

    call ConsoleGfx.CursorOn(=)
    call ConsoleGfx.Clear(=)
    call ConsoleGfx.BufferOff(_)
}
```
