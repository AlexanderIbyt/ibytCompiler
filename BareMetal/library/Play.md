# Play

**Game management for tile games on BareMetal: key steering, game tick, smooth movement and drawing the map (changes only).**

## Include

```
import <Game.ibyt>
import <Play.ibyt>
```

Call: `call Play.Method(_, base, temp, work, index, counter, slot, value, unit)` (all methods have this register list; only the named registers are used).

## Flow

```text
Once:      prepare $pBase: map, $work: columns, $temp: rows call Play.Setup(_, base, temp, work, index, counter, slot, value, unit, admin)    map = one byte per field, 0 = empty, n = tile n-1
           prepare $base: x, $work: y, $temp: tile size call Play.Origin(_, base, temp, work, index, counter, slot, value, unit)     top left corner of the map
Per frame: call Game.Poll / Game.Held  → prepare $base: keys, $work: held call Play.Begin(_, base, temp, work, index, counter, slot, value, unit)
           prepare $base: 130 call Play.TickDue(_, base, temp, work, index, focus counter, slot, value, unit)    → $counter = 1: a new game tick begins
One tick:  call Play.MoveEnd(_, base, temp, work, index, counter, slot, value, unit)                        finish the movements of the last tick
           call Play.Dir(_, focus base, temp, work, index, counter, slot, value, unit)                            → $base = direction (GK_LEFT..GK_DOWN, only one) + GK_FIRE
           game rules; report each movement:  prepare $base: from, $work: to, $temp: tile call Play.MoveAdd(_, base, temp, work, index, counter, slot, value, unit)
           call Play.MoveMark(_, base, temp, work, index, counter, slot, value, unit)
Drawing:   call Play.Draw(base, temp, work, index, counter, slot, value, unit, item, admin)        changed fields (after display/panels, before Game.Frame)
           call Play.MoveDraw(base, temp, work, index, counter, slot, value, unit, item, admin)    draw moving figures smoothly (every frame)
More:      Play.Skin (value → other tile), Play.Dirty / Play.DirtyAll (redraw), Play.MoveClear (level change), Play.Now (ms)
```

## Sprites from text

Tiles are described as a pixel image in letters and brought to the tile size (pixels repeated, up to 32 x 32). So a game needs no assembler to draw its images.

```text
prepare $pBase: sheet, $work: tile size, $temp: count call Play.SheetBegin(_, base, temp, work, index, counter, slot, value, unit, admin)   clear the sheet (int32 per pixel, tiles side by side)
prepare $base: character, $work: 0xRRGGBB call Play.Pal(_, base, temp, work, index, counter, slot, value, unit)                            color of a letter (ASCII); without a color = transparent
call Play.SpriteBegin(_, base, temp, work, index, counter, slot, value, unit)
prepare $pTemp: "..aab.." call Play.SpriteRow(_, base, temp, work, index, counter, slot, value, unit, admin)                                      per row; as many rows as columns
prepare $base: tile call Play.SpriteEnd(_, base, temp, work, index, counter, slot, value, unit)
prepare $base: from, $work: to call Play.SpriteCopy(_, base, temp, work, index, counter, slot, value, unit)  /  Play.SpriteFlip(_, base, temp, work, index, counter, slot, value, unit)      copy / mirror left-right
```

Then `Game.Sheet` with the sheet (width = count * tile size). Example: `apps/cave/Main.ibyt`, method `Sprites`.

## Panels and text

```text
prepare $base: y, $work: height call Play.Panel(keep base, temp, work, index, counter, slot, value, unit, item, admin)                                         dark panel with frame, centered (at most 600 pixels wide)
prepare $base: y, $work: size, $pTemp: "text", $value: 0xRRGGBB call Play.TextCenter(_, base, temp, work, index, counter, slot, value, unit)  text centered
```

## Behavior of the keys

- A tap moves exactly one field; held keys start running after 3 ticks.
- With several directions the one pressed last applies.
- A held key counts only as long as the keyboard still repeats it (160 ms after the last signal, directly after the first press 600 ms tolerance). Stuck keys (lost release) thereby lose their effect.

## Grenzen

At most 64 x 32 fields, 256 movements per tick. Fields are given as row * columns + column. If the game changes a field without MoveAdd, Draw notices it by comparing with what was drawn last.

## More methods

### `Play.Keys(_, focus base, temp, work, index, counter, slot, value, unit)`

*method*

```text
Keys: → $base = all directions that apply in this tick (several at once, diagonals), with protection against stuck keys.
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
import <Clock.ibyt>
import <Game.ibyt>
import <Play.ibyt>

int32 Sheet[2048]                     // tile sheet: 2 tiles of 32 x 32 pixels
byte Map[96]                          // 12 x 8 fields: 0 = empty, 1 = wall (tile 0), 2 = figure (tile 1)

Start{
    $temp@Space: 0x800000
    prepare $temp@Space
    call Gfx.OpenBest(base, temp, work, counter, value, unit, item, admin)
    goto_flag not_carry NoMode
    $base@Buffer: 0x2000000
    prepare $base@Buffer
    call Game.Init(keep base)

    // Two tiles from text: letters are colors, "." is transparent
    $pBase@Sheet: Sheet
    $work@TileSize: 32
    $temp@Tiles: 2
    prepare $base@Sheet, $work@TileSize, $temp@Tiles
    call Play.SheetBegin(=)
    $base@Char: 'a'
    $work@Rgb: 0x808080
    prepare $base@Char, $work@Rgb
    call Play.Pal(=)
    $base@Char: 'b'
    $work@Rgb: 0xFFD000
    prepare $base@Char, $work@Rgb
    call Play.Pal(=)

    call Play.SpriteBegin(=)                          // tile 0: wall
    $pTemp@Row: "aaaa"
    prepare $temp@Row
    call Play.SpriteRow(=)
    $pTemp@Row: "aaaa"
    prepare $temp@Row
    call Play.SpriteRow(=)
    $pTemp@Row: "aaaa"
    prepare $temp@Row
    call Play.SpriteRow(=)
    $pTemp@Row: "aaaa"
    prepare $temp@Row
    call Play.SpriteRow(=)
    $base@Tile: 0
    prepare $base@Tile
    call Play.SpriteEnd(=)

    call Play.SpriteBegin(=)                          // tile 1: figure
    $pTemp@Row: ".bb."
    prepare $temp@Row
    call Play.SpriteRow(=)
    $pTemp@Row: "bbbb"
    prepare $temp@Row
    call Play.SpriteRow(=)
    $pTemp@Row: "bbbb"
    prepare $temp@Row
    call Play.SpriteRow(=)
    $pTemp@Row: ".bb."
    prepare $temp@Row
    call Play.SpriteRow(=)
    $base@Tile: 1
    prepare $base@Tile
    call Play.SpriteEnd(=)

    $pBase@Image: Sheet
    $work@SheetWidth: 64
    $temp@TileWidth: 32
    $value@TileHeight: 32
    prepare $base@Image, $work@SheetWidth, $temp@TileWidth, $value@TileHeight
    call Game.Sheet(keep base, keep work, keep temp, keep value)

    $base: 13                                        // the figure stands on field 13 (row * 12 + column), it waits in xmm2
    $xmm2: $base

    // map: wall at the edge, figure on field 13
    $index@Field: 0
    ->FillMap->
        $base@Row: $index@Field
        $base /: 12
        $work@Column: $index@Field
        $temp@Rest: $base
        $temp *: 12
        $work -: $temp
        $value@Value: 0
        compare ($base = 0) goto_true Wall
        compare ($base = 7) goto_true Wall
        compare ($work = 0) goto_true Wall
        compare ($work = 11) goto_true Wall
        goto Set

        ->Wall->
            $value: 1

        ->Set->
        Map[$index@Field]: $value@Value
        $index +: 1
        compare ($index < 96) goto_true FillMap↑
    Map[13]: 2

    $pBase@Map: Map
    $work@Cols: 12
    $temp@Rows: 8
    prepare $base@Map, $work@Cols, $temp@Rows
    call Play.Setup(=)
    $base@X: 100                                     // top left corner of the map, tile size 32
    $work@Y: 100
    $temp@TileSize: 32
    prepare $base@X, $work@Y, $temp@TileSize
    call Play.Origin(=)

    call Play.DirtyAll(=)                            // draw everything in the first frame

    ->Loop->
        call Game.Poll(focus base, focus counter)    // fetch keys and pass them on to Play
        $slot: $base@Keys                            // the pressed keys wait in slot (Held does not list it)
        call Game.Held(focus base)
        $work@Held: $base
        $base@Pressed: $slot
        prepare $base@Pressed, $work@Held
        call Play.Begin(=)

        $base@Ms: 130                                // a game tick begins every 130 ms
        prepare $base@Ms
        call Play.TickDue(=)
        compare ($counter@Due = 0) goto_true Draw

        call Play.MoveEnd(=)
        call Play.Dir(=)                             // $base = direction (GK_LEFT ... GK_DOWN)
        $work@Delta: 0
        compare ($base != GK_LEFT) goto_true NotLeft
        $work: -1

        ->NotLeft->
        compare ($base@Dir != GK_RIGHT) goto_true NotRight
        $work: 1

        ->NotRight->
        compare ($base@Dir != GK_UP) goto_true NotUp
        $work: -12

        ->NotUp->
        compare ($base@Dir != GK_DOWN) goto_true NotDown
        $work: 12

        ->NotDown->
        compare ($work@Delta = 0) goto_true Draw
        $temp@Old: $xmm2
        $work +: $temp
        $index@New: $work
        _: Map[$index@New]
        compare (_ != 0) goto_true Draw          // wall: stay where you are
        Map[$temp]: 0
        Map[$index]: 2
        $xmm2: $index
        $base@From: $temp
        $work@To: $index
        $temp@Tile: 1
        prepare $base@From, $work@To, $temp@Tile
        call Play.MoveAdd(=)
        call Play.MoveMark(=)

        ->Draw->
        call Play.Draw(=)                            // changed fields
        call Play.MoveDraw(=)                        // moving figures, smoothly
        $base@Fps: 60
        prepare $base@Fps
        call Game.Frame(keep base)
        goto Loop↑

    ->NoMode->
        $pBase@Text: "no graphics mode\n"
        prepare $base@Text
        call BasicBare.Print(keep base, item)
}
```
