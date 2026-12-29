# Game

**Building blocks for BareMetal games: frame clock, keys, tile sheet and sprites, tile map, collision (graphics only; ibyt_bare and ibyt_app).**

## Include

```
import <BasicBare.ibyt>
import <Keyboard.ibyt>
import <Bios.ibyt>
import <Paging.ibyt>
import <Vbe.ibyt>
import <Gfx.ibyt>
import <Clock.ibyt>
import <Game.ibyt>
```

Call: `call Game.Method(...)` (register lists and effects are given at the methods below). Text mode stays with ConsoleGfx. For keys that are independent of the frame rate add `Input.ibyt` (see Input).

## Overview

```text
Purpose:    Takes the always-the-same work off a game like Tetris, Snake or a small jump-and-run: switch on the back buffer,
            draw with a fixed frame rate, poll keys as a bit mask, draw tiles from a picture sheet, check rectangles for collision.
Flow:       Gfx.OpenBest (graphics mode) -> Game.Init (back buffer, clock, keyboard) -> loop: Poll, compute, draw, Frame.
Data:       Key bits GK_LEFT 1, GK_RIGHT 2, GK_UP 4, GK_DOWN 8, GK_FIRE 16, GK_ESC 32, GK_ENTER 64, GK_PAUSE 128, GK_BOMB 256 (public defines).
Notes:      Random numbers and sound come from Clock (Clock.Rand, Clock.Tone, Clock.Pump; call Pump every round).
            Demos: apps/gamedemo/Main.ibyt (map, sprite, collision, points, sound), apps/cave/Main.ibyt (complete cave game).
```

## Methods

### `Game.Init(keep base)`

*asm method*  ·  prepare `$base@Buffer`

```text
Init: $base = back buffer (Gfx.BackSize bytes in mapped memory, free). Starts keyboard and clock; from now on all drawing goes into the buffer.
Carry = 1: ready. Carry = 0: no graphics mode open. Changes: rax, rcx, rdx, rsi, rdi, r11.
```

### `Game.Frame(keep base)`

*asm method*  ·  prepare `$base@Fps`

```text
Frame: $base = frames per second (1..1000). Shows the back buffer (Gfx.Present) and waits for the next tick.
If the game is more than one frame behind, the timing starts anew. Changes: rax, rcx, rdx, rsi, rdi, r11.
```

### `Game.Tick(keep base)`

*asm method*  ·  prepare `$base@Fps`

```text
Tick: like Frame, but only shows the image (Present); the program does the waiting itself, see Due. Changes: rax, rcx, rdx, rsi, rdi, r11.
```

### `Game.Due(focus counter)`

*asm method*

```text
Due: $counter = 1 if the next frame is due (the timing then goes on), otherwise 0. Use it in a waiting loop together with Poll or Input.Sample,
so that no key press is lost between two frames.
```

### `Game.Poll(focus base, focus counter)`

*asm method*

```text
Poll: fetches all waiting keys. $base = bit mask of the keys since the last Poll, $counter = last key as a character or KB_ code (0 = none).
Bits: GK_LEFT 1, GK_RIGHT 2, GK_UP 4, GK_DOWN 8, GK_FIRE 16 (space bar), GK_ESC 32, GK_ENTER 64, GK_PAUSE 128 (P), GK_BOMB 256 (B or 0).
The keyboard repeat counts as new key strokes. Changes: rax, rcx, rdx, rsi, rdi, r11.
```

### `Game.Held(focus base)`

*asm method*

```text
Held: $base = bit mask of the keys that are pressed right now (same GK_ bits as Poll). Call Poll first, it keeps the state up to date. Changes: rax, rcx.
```

### `Game.Sheet(keep base, keep work, keep temp, keep value)`

*asm method*  ·  prepare `$base@Image, $work@SheetWidth, $temp@TileWidth, $value@TileHeight`

```text
Sheet: $base = picture with all tiles (0x00RRGGBB per pixel, row by row), $work = width of the picture in pixels,
$temp = width of a tile, $value = height of a tile. All tiles have the same size and lie in a grid. Remembers the sheet for Tile and DrawMap. Changes: nothing.
```

### `Game.Tile(keep base, keep work, keep temp)`

*asm method*  ·  prepare `$base@X, $work@Y, $temp@Index`

```text
Tile: draws tile number $temp (0 = the first) at x = $base, y = $work as a sprite (Gfx.Key counts as the transparent color).
Changes: rax, rcx, rdx, rsi, rdi, r11.
```

### `Game.Map(keep base, keep work, keep temp)`

*asm method*  ·  prepare `$base@Cells, $work@Columns, $temp@Rows`

```text
Map: $base = map (one byte per cell, row by row, 0 = empty, n = tile n-1), $work = columns, $temp = rows. Changes: nothing.
```

### `Game.DrawMap(keep base, keep work)`

*asm method*  ·  prepare `$base@X, $work@Y`

```text
DrawMap: draws all cells of the map with the top left corner at x = $base, y = $work. Changes: rax, rcx, rdx, rsi, rdi, r11.
```

### `Game.Cell(keep base, keep work, focus counter)`

*asm method*  ·  prepare `$base@Column, $work@Row`

```text
Cell: $counter = value of the cell (255 outside the map). Changes: rax.
```

### `Game.CellSet(keep base, keep work, keep value)`

*asm method*  ·  prepare `$base@Column, $work@Row, $value@Cell`

```text
CellSet: sets the cell to $value; outside the map nothing happens. Changes: rax.
```

### `Game.Hit(keep base, keep temp)`

*asm method*  ·  prepare `$base@RectA, $temp@RectB`

```text
Hit: $base = pointer to rectangle A, $temp = pointer to rectangle B (four int32 each: x, y, width, height).
Carry = 1: the rectangles overlap. Changes: rax, rcx.
```

## Use in a program (a room with a wall)

The player moves with `Input.Dir`. Before a step is taken the new box is tested against every wall cell with `Game.Hit`; the step is made only when nothing is in the way, so the player stops at the wall. The loop reads the keys again and again while it waits for the next frame (`Game.Tick` and `Game.Due`).

```
ibyt_bare
import <BasicBare.ibyt>
import <Keyboard.ibyt>
import <Bios.ibyt>
import <Paging.ibyt>
import <Vbe.ibyt>
import <Gfx.ibyt>
import <Clock.ibyt>
import <Game.ibyt>
import <Input.ibyt>

define COLS: 8
define CELLS: 48                                        // 8 columns x 6 rows
define TILE: 32

byte Level[CELLS]                                  // 0 = free, 1 = wall (filled in Start)
int32 Box{ X: 0, Y: 0, W: 24, H: 24 }                    // the player
int32 Wall{ X: 0, Y: 0, W: 32, H: 32 }               // one wall cell, moved over the map for the test

// Blocked - the player box at x = $base, y = $work; $counter = 1 when it touches a wall cell, otherwise 0
prepare $base@X, $work@Y
private methode Blocked(_, base, focus counter, index, temp, value, keep work){
    Box.X: $base
    Box.Y: $work
    $counter: 0
    $index: 0
    loop ($index < CELLS){
        $pTemp: Level
        $value: $pTemp[$index]
        compare ($value = 0) goto_true Free
        Wall.X: $index                                   // column = index % COLS, row = index / COLS
        Wall.X %: COLS
        Wall.X *: TILE
        Wall.Y: $index
        Wall.Y /: COLS
        Wall.Y *: TILE
        prepare $pBase: Box, $pTemp: Wall
        call Game.Hit(keep base, keep temp)
        goto_flag not_carry Free
        $counter: 1
        return
        ->Free
        $index++
    }
}

Start{
    $temp@Space: 0x800000
    prepare $temp@Space
    call Gfx.OpenBest(base, temp, work, counter, value, unit, item, admin)
    goto_flag not_carry NoMode
    $base@Buffer: 0x2000000
    prepare $base@Buffer
    call Game.Init(keep base)

    $base: 40                                        // the player (x in xmm2, y in xmm3)
    $xmm2: $base
    $base: 56
    $xmm3: $base

    $pTemp: Level                                         // a wall in the middle of the room
    $pTemp[20]: 1
    $pTemp[21]: 1

    ->Loop->
        call Input.Sample(_, base, item, admin)
        call Input.Take(_, focus base, focus counter)
        $base &: Game.GK_ESC
        compare ($base != 0) goto_true End

        call Input.Dir(_, focus base)                    // -1, 0, +1
        $base *: 4
        $temp: $xmm2
        $base +: $temp                                   // try the step first ...
        $slot: $base                                     // (slot is not in the list of Blocked: it stays)
        $work@Y: $xmm3
        prepare $base@X, $work@Y
        call Blocked(_, base, focus counter, index, temp, value, keep work)
        compare ($counter != 0) goto_true Stay
        $base: $slot                                     // ... and take it only when nothing is in the way
        $xmm2: $base
        ->Stay

        $base@Rgb: 0x203060
        prepare $base@Rgb
        call Gfx.Color(keep counter)
        call Gfx.Clear(keep base, keep work, keep temp, keep value)
        $base@Rgb: 0x808890                              // the wall: cells 20 and 21 (row 2, columns 4 and 5)
        prepare $base@Rgb
        call Gfx.Color(keep counter)
        $base@X: 128
        $work@Y: 64
        $temp@Width: 64
        $value@Height: 32
        prepare $base@X, $work@Y, $temp@Width, $value@Height
        call Gfx.Fill(keep base, keep work, keep temp, keep value, keep unit, keep counter, item, admin)
        $base@Rgb: 0xFFD000
        prepare $base@Rgb
        call Gfx.Color(keep counter)
        $base@X: $xmm2
        $work@Y: $xmm3
        $temp@Width: 24
        $value@Height: 24
        prepare $base@X, $work@Y, $temp@Width, $value@Height
        call Gfx.Fill(keep base, keep work, keep temp, keep value, keep unit, keep counter, item, admin)

        $base@Fps: 60
        prepare $base@Fps
        call Game.Tick(keep base)
        ->Wait->
            call Input.Sample(_, base, item, admin)
            call Clock.Pump(keep base)
            call Game.Due(focus counter)
            compare ($counter = 0) goto_true Wait↑
        goto Loop↑

    ->End->
        call Gfx.Close(_)
        exit

    ->NoMode->
        $pBase@Text: "no graphics mode\n"
        prepare $base@Text
        call BasicBare.Print(keep base, item)
}
```

Tested in QEMU: the square runs to the right and stops in front of the wall at x = 104.

## Pitfall

- Pass arrays as pointers: `prepare $pBase: Pic` (not `$base: Pic`, which loads the **content**).
- `Poll` delivers key strokes (with the repeat of the keyboard), `Held` the continuous state. For walking and steering use `Held` or `Input`, for menu, pause and shooting `Poll`.
- The back buffer (`Gfx.BackSize` bytes, 1024x768 = 3 MB) must be in mapped memory and free (0x2000000 is usual).
- `Frame` calls `Clock.Ms` all the time; otherwise `Ms` must run at least every 50 ms.

## Example

```
ibyt_bare
import <BasicBare.ibyt>
import <Keyboard.ibyt>
import <Bios.ibyt>
import <Paging.ibyt>
import <Vbe.ibyt>
import <Gfx.ibyt>
import <Clock.ibyt>
import <Game.ibyt>

Start{
    $temp@Space: 0x800000
    prepare $temp@Space
    call Gfx.OpenBest(base, temp, work, counter, value, unit, item, admin)
    goto_flag not_carry NoMode

    $base@Buffer: 0x2000000                          // start back buffer, clock and keyboard
    prepare $base@Buffer
    call Game.Init(keep base)

    $base: 100                                       // the square: x waits in xmm2
    $xmm2: $base

    ->Loop->
        call Game.Poll(focus base, focus counter)    // $base = key bit mask
        $index: $base@Keys                           // the keys stay in index until the picture is drawn
        $base &: Game.GK_ESC
        compare ($base != 0) goto_true End

        $work: $xmm2                                 // arrow left / right moves the square
        $base: $index
        $base &: Game.GK_LEFT
        compare ($base = 0) goto_true NotLeft
        $work -: 8

        ->NotLeft->
        $base: $index
        $base &: Game.GK_RIGHT
        compare ($base = 0) goto_true NotRight
        $work +: 8

        ->NotRight->
        $xmm2: $work
        $base@Rgb: 0x203060                          // background
        prepare $base@Rgb
        call Gfx.Color(keep counter)
        $base@X: 0
        $work@Y: 0
        $temp@Width: 2000
        $value@Height: 2000
        prepare $base@X, $work@Y, $temp@Width, $value@Height
        call Gfx.Fill(keep base, keep work, keep temp, keep value, keep unit, keep counter, item, admin)

        $base@Rgb: 0xFFD000                          // square 32 x 32
        prepare $base@Rgb
        call Gfx.Color(keep counter)
        $base@X: $xmm2
        $work@Y: 100
        $temp@Width: 32
        $value@Height: 32
        prepare $base@X, $work@Y, $temp@Width, $value@Height
        call Gfx.Fill(keep base, keep work, keep temp, keep value, keep unit, keep counter, item, admin)

        $base@Fps: 60                                // show and wait for the next tick
        prepare $base@Fps
        call Game.Frame(keep base)
        goto Loop↑

    ->End->
        call Gfx.Close(_)
        exit

    ->NoMode->
        $pBase@Text: "no graphics mode\n"
        prepare $base@Text
        call BasicBare.Print(keep base, item)
}
```
