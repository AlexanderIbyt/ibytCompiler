# World

**A large tile map for BareMetal games: the camera follows a point, only the visible section is drawn, obstacles can be queried (graphics only; ibyt_bare and ibyt_app).**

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
import <World.ibyt>
```

Call: `call World.Method(...)` (register lists and `prepare` are given at the methods below). `Game.Sheet` must be the tile sheet of the map.

## Overview

```text
Purpose:    A level that is larger than the screen: a labyrinth, a village, a dungeon. World keeps the map, moves a camera over it and draws only what is on the screen.
Map:        1 byte per field. 0 = free, n = obstacle with tile n-1 of the tile sheet (Game.Sheet). 255 is what Value returns outside of the map.
            The map is a byte array of the program: Map[row * columns + column].
Coordinates: World coordinates are pixels (0/0 = top left corner of the map). A field is TileSize x TileSize pixels (Setup does not change it).
Camera:     Camera takes a world point that should lie in the middle of the screen. At the edge of the map the camera stops, so that nothing outside the map shows.
            A map that is smaller than the screen lies in the middle (GetX and GetY are negative then).
Drawing:    Draw fills the screen with the ground color, puts the ground decoration (Decor) on about every (mask+1)-th free field, then draws the obstacles of the visible section
            from the tile sheet into the frame buffer. The screen is not shown until Game.Frame (or Game.Tick).
Queries:    Value, Solid, Free and Visible work with world pixels, so a sprite can ask "may I step here?" without calculating fields.
Tested:     QEMU (BIOS, VESA 1024 x 768): a map of 100 x 60 fields (1600 x 960 pixels) scrolls with the arrow keys; the player stops in front of an obstacle. Not yet on real hardware.
```

## Methods

### `World.Setup(_, base, temp, work, index, counter, slot, value, unit)`

*asm method*  ·  prepare `$base@Map, $work@Cols, $temp@Rows`

```text
Setup: $base = map, $work = columns, $temp = rows.
```

### `World.TileSize(_, base, temp, work, index, counter, slot, value, unit)`

*method*  ·  prepare `$base@Pixels`

```text
TileSize: $base = edge length of a field in pixels.
```

### `World.Ground(_, base, temp, work, index, counter, slot, value, unit)`

*method*  ·  prepare `$base@Rgb`

```text
Ground: $base = ground color 0xRRGGBB.
```

### `World.Decor(_, base, temp, work, index, counter, slot, value, unit)`

*method*  ·  prepare `$base@Tile, $work@Mask`

```text
Decor: $base = tile for ground decoration (-1 = none), $work = mask (1, 3, 7, 15 ...): the smaller, the more decoration.
```

### `World.Camera(_, base, temp, work, index, counter, slot, value, unit)`

*method*  ·  prepare `$base@X, $work@Y`

```text
Camera: $base = x, $work = y (world point that should lie in the middle of the screen). At the edge of the map the camera stops.
```

### `World.GetX(_, base, temp, work, index, focus counter, slot, value, unit)`

*method*

```text
GetX / GetY: → $counter = top left corner of the screen in world pixels (negative if the map is smaller than the screen).
```

### `World.GetY(_, base, temp, work, index, focus counter, slot, value, unit)`

*method*

```text
GetY: → $counter = top of the screen in world pixels (like GetX; negative if the map is smaller than the screen).
```

### `World.Value(_, base, temp, work, index, focus counter, slot, value, unit)`

*method*  ·  prepare `$base@X, $work@Y`

```text
Value: $base = x, $work = y (world pixels) → $counter = map value, 255 outside the map.
```

### `World.Solid(_, base, temp, work, index, focus counter, slot, value, unit)`

*method*  ·  prepare `$base@X, $work@Y`

```text
Solid: $base = x, $work = y (world pixels) → $counter = 1 if something is there (or outside the map).
```

### `World.Free(_, base, temp, work, index, focus counter, slot, value, unit)`

*method*  ·  prepare `$base@X, $work@Y, $temp@Half`

```text
Free: $base = x, $work = y (middle), $temp = half edge length → $counter = 1 if all four corners of the square are free.
```

### `World.Visible(_, base, temp, work, index, counter, slot, value, unit)`

*method*  ·  prepare `$base@X, $work@Y, $temp@Margin`

```text
Visible: $base = x, $work = y (world pixels), $temp = margin in pixels → $counter = 1 if the point (extended by the margin) is on the screen.
```

### `World.Draw(base, temp, work, index, counter, slot, value, unit, item, admin)`

*method*

```text
Draw: draws ground, ground decoration and obstacles of the visible section. Game.Sheet must be the tile sheet.
```

## Example

A map of 100 x 60 fields with a wall at the edge and a pillar in every tenth field; the arrow keys move the point that the camera follows, Esc ends. Compiled and run in QEMU: grey pillars every 160 pixels on a green ground move with the arrow keys.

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
import <World.ibyt>

define COLS: 100
define ROWS: 60

int32 Pic[256]                                     // tile sheet 16 x 16: one tile (wall)
byte Map[6000]                                     // map 100 x 60, 0 = free, 1 = wall

Start{
    $temp@Space: 0x800000
    prepare $temp@Space
    call Gfx.OpenBest(base, temp, work, counter, value, unit, item, admin)
    goto_flag not_carry NoMode
    $base@Buffer: 0x2000000
    prepare $base@Buffer
    call Game.Init(keep base)

    // tile 0 = grey
    $index: 0
    ->FillPic
        $value: 0x707070
        Pic[$index]: $value
        $index++
        compare ($index < 256) goto_true FillPic↑

    // map: wall at the edge and a pillar in every tenth field
    $index: 0
    ->FillMap
        $base: $index
        $base /: COLS                                // row
        $work: $index
        $temp: $base
        $temp *: COLS
        $work -: $temp                               // column
        $value: 0
        compare ($base = 0) goto_true Wall
        compare ($base = 59) goto_true Wall
        compare ($work = 0) goto_true Wall
        compare ($work = 99) goto_true Wall
        $base %: 10
        $work %: 10
        compare ($base != 5) goto_true Set
        compare ($work != 5) goto_true Set
        ->Wall
        $value: 1
        ->Set
        Map[$index]: $value
        $index++
        compare ($index < 6000) goto_true FillMap↑

    $pBase@Image: Pic                                // report the tile sheet (16 x 16) ...
    $work@SheetWidth: 16
    $temp@TileWidth: 16
    $value@TileHeight: 16
    prepare $base@Image, $work@SheetWidth, $temp@TileWidth, $value@TileHeight
    call Game.Sheet(keep base, keep work, keep temp, keep value)

    $pBase@Map: Map                                  // ... and the world
    $work@Cols: COLS
    $temp@Rows: ROWS
    prepare $base@Map, $work@Cols, $temp@Rows
    call World.Setup(=)
    $base@Pixels: 16
    prepare $base@Pixels
    call World.TileSize(=)
    $base@Rgb: 0x204020                              // ground, dark green
    prepare $base@Rgb
    call World.Ground(=)

    $base: 800                                       // the point the camera follows (middle of the map)
    $xmm2: $base
    $base: 480
    $xmm3: $base

    ->Loop
        call Game.Poll(focus base, focus counter)
        $index: $base                                // the keys
        $base &: GK_ESC
        compare ($base != 0) goto_true End

        $work: $xmm2                                 // arrows move the point
        $temp: $xmm3
        $base: $index
        $base &: GK_LEFT
        compare ($base = 0) goto_true NotLeft
        $work -: 8
        ->NotLeft
        $base: $index
        $base &: GK_RIGHT
        compare ($base = 0) goto_true NotRight
        $work +: 8
        ->NotRight
        $base: $index
        $base &: GK_UP
        compare ($base = 0) goto_true NotUp
        $temp -: 8
        ->NotUp
        $base: $index
        $base &: GK_DOWN
        compare ($base = 0) goto_true NotDown
        $temp +: 8
        ->NotDown
        $xmm2: $work
        $xmm3: $temp

        $base@X: $work                               // camera follows, then draw the world
        $work@Y: $temp
        prepare $base@X, $work@Y
        call World.Camera(=)
        call World.Draw(=)

        $base@Fps: 60
        prepare $base@Fps
        call Game.Frame(keep base)
        goto Loop↑

    ->End
        call Gfx.Close(_)
        exit

    ->NoMode
        $pBase@Text: "no graphics mode\n"
        prepare $base@Text
        call BasicBare.Print(keep base, item)
}
```

## Use in a program (a player in a maze)

A game moves its player only where the square of the player is free: `World.Free` asks the four corners at the place where the player wants to step. The camera follows the player, `GetX` and `GetY` give the top left corner of the screen, so the player is drawn at (position - corner). Compiled and run in QEMU: the yellow player stays in the middle of the screen while the pillars move past, and it stops in front of a pillar (14 presses of the right arrow).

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
import <World.ibyt>

define COLS: 100
define ROWS: 60

int32 Pic[256]                                     // tile sheet 16 x 16: one tile (wall)
byte Map[6000]                                     // map 100 x 60, 0 = free, 1 = wall

Start{
    $temp@Space: 0x800000
    prepare $temp@Space
    call Gfx.OpenBest(base, temp, work, counter, value, unit, item, admin)
    goto_flag not_carry NoMode
    $base@Buffer: 0x2000000
    prepare $base@Buffer
    call Game.Init(keep base)

    // tile 0 = grey
    $index: 0
    ->FillPic
        $value: 0x707070
        Pic[$index]: $value
        $index++
        compare ($index < 256) goto_true FillPic↑

    // map: wall at the edge and a pillar in every tenth field
    $index: 0
    ->FillMap
        $base: $index
        $base /: COLS                                // row
        $work: $index
        $temp: $base
        $temp *: COLS
        $work -: $temp                               // column
        $value: 0
        compare ($base = 0) goto_true Wall
        compare ($base = 59) goto_true Wall
        compare ($work = 0) goto_true Wall
        compare ($work = 99) goto_true Wall
        $base %: 10
        $work %: 10
        compare ($base != 5) goto_true Set
        compare ($work != 5) goto_true Set
        ->Wall
        $value: 1
        ->Set
        Map[$index]: $value
        $index++
        compare ($index < 6000) goto_true FillMap↑

    $pBase@Image: Pic                                // report the tile sheet (16 x 16) ...
    $work@SheetWidth: 16
    $temp@TileWidth: 16
    $value@TileHeight: 16
    prepare $base@Image, $work@SheetWidth, $temp@TileWidth, $value@TileHeight
    call Game.Sheet(keep base, keep work, keep temp, keep value)

    $pBase@Map: Map                                  // ... and the world
    $work@Cols: COLS
    $temp@Rows: ROWS
    prepare $base@Map, $work@Cols, $temp@Rows
    call World.Setup(=)
    $base@Pixels: 16
    prepare $base@Pixels
    call World.TileSize(=)
    $base@Rgb: 0x204020                              // ground, dark green
    prepare $base@Rgb
    call World.Ground(=)

    $base: 808                                       // the player (the camera follows it)
    $xmm2: $base
    $base: 568
    $xmm3: $base

    ->Loop
        call Game.Poll(focus base, focus counter)
        $index: $base                                // the keys: they stay here, World.Free keeps index
        $base &: GK_ESC
        compare ($base != 0) goto_true End

        // the player (xmm2, xmm3) steps only where the square of 12 x 12 pixels stays free
        $base: $index
        $base &: GK_LEFT
        compare ($base = 0) goto_true NotLeft
        $base@X: $xmm2
        $work@Y: $xmm3
        $base -: 8
        $temp@Half: 6
        prepare $base@X, $work@Y, $temp@Half
        call World.Free(=)
        compare ($counter = 0) goto_true NotLeft     // a wall: stay
        $base: $xmm2
        $base -: 8
        $xmm2: $base
        ->NotLeft
        $base: $index
        $base &: GK_RIGHT
        compare ($base = 0) goto_true NotRight
        $base@X: $xmm2
        $work@Y: $xmm3
        $base +: 8
        $temp@Half: 6
        prepare $base@X, $work@Y, $temp@Half
        call World.Free(=)
        compare ($counter = 0) goto_true NotRight     // a wall: stay
        $base: $xmm2
        $base +: 8
        $xmm2: $base
        ->NotRight
        $base: $index
        $base &: GK_UP
        compare ($base = 0) goto_true NotUp
        $base@X: $xmm2
        $work@Y: $xmm3
        $work -: 8
        $temp@Half: 6
        prepare $base@X, $work@Y, $temp@Half
        call World.Free(=)
        compare ($counter = 0) goto_true NotUp     // a wall: stay
        $work: $xmm3
        $work -: 8
        $xmm3: $work
        ->NotUp
        $base: $index
        $base &: GK_DOWN
        compare ($base = 0) goto_true NotDown
        $base@X: $xmm2
        $work@Y: $xmm3
        $work +: 8
        $temp@Half: 6
        prepare $base@X, $work@Y, $temp@Half
        call World.Free(=)
        compare ($counter = 0) goto_true NotDown     // a wall: stay
        $work: $xmm3
        $work +: 8
        $xmm3: $work
        ->NotDown

        $base@X: $xmm2                               // camera follows, then draw the world
        $work@Y: $xmm3
        prepare $base@X, $work@Y
        call World.Camera(=)
        call World.Draw(=)

        $base@Rgb: 0xFFD000
        prepare $base@Rgb
        call Gfx.Color(keep counter)
        call World.GetX(=)                           // top left corner of the screen in world pixels
        $base: $xmm2
        $base -: $counter
        $base -: 6
        $peta: $base                                 // player on the screen: x (no call below changes peta)
        call World.GetY(=)
        $unit: $xmm3
        $unit -: $counter
        $unit -: 6                                   // y
        $base@X: $peta
        $work@Y: $unit
        $temp@Width: 12
        $value@Height: 12
        prepare $base@X, $work@Y, $temp@Width, $value@Height
        call Gfx.Fill(keep base, keep work, keep temp, keep value, keep unit, keep counter, item, admin)

        $base@Fps: 60
        prepare $base@Fps
        call Game.Frame(keep base)
        goto Loop↑

    ->End
        call Gfx.Close(_)
        exit

    ->NoMode
        $pBase@Text: "no graphics mode\n"
        prepare $base@Text
        call BasicBare.Print(keep base, item)
}
```

## Pitfall

The map and the sheet are the program's own memory: they must not move or end while World draws. `Game.Sheet` must be called before the first `Draw`, otherwise nothing is drawn from the sheet. `TileSize` has to match the tiles of the sheet.
`Solid` and `Free` treat everything outside the map as an obstacle, so a level needs a border only for the picture, not for the collision. `Draw` and most other calls change nearly all registers: park values in `peta` (no call here changes it) or in xmm registers (`$xmm2: $base` and back, as the player position above), not in RAM.
`GetX`, `GetY`, `Free` and the other queries also change registers (see the lists): put the result into a field right after the call.
