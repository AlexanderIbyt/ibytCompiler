# Play

**Spielverwaltung für Kachelspiele auf BareMetal: Tastenlenkung, Spieltakt, weiche Bewegung und Karte zeichnen (nur Änderungen).**

## Einbinden

```
import <Game.ibyt>
import <Play.ibyt>
```

Aufruf: `call Play.Methode(_, base, temp, work, index, counter, slot, value, unit)` (alle Methoden haben diese Registerliste; belegt werden nur die genannten Register).

## Ablauf

```text
Einmal:    prepare $pBase: Karte, $work: Spalten, $temp: Zeilen call Play.Setup(_, base, temp, work, index, counter, slot, value, unit, admin)    Karte = ein Byte je Feld, 0 = leer, n = Kachel n-1
           prepare $base: x, $work: y, $temp: Kachelgroesse call Play.Origin(_, base, temp, work, index, counter, slot, value, unit)     linke obere Ecke der Karte
Je Bild:   call Game.Poll / Game.Held  → prepare $base: Tasten, $work: gehalten call Play.Begin(_, base, temp, work, index, counter, slot, value, unit)
           prepare $base: 130 call Play.TickDue(_, base, temp, work, index, focus counter, slot, value, unit)    → $counter = 1: ein neuer Spieltakt beginnt
Ein Takt:  call Play.MoveEnd(_, base, temp, work, index, counter, slot, value, unit)                        Bewegungen des letzten Taktes abschliessen
           call Play.Dir(_, focus base, temp, work, index, counter, slot, value, unit)                            → $base = Richtung (GK_LEFT..GK_DOWN, nur eine) + GK_FIRE
           Spielregeln; jede Bewegung melden:  prepare $base: von, $work: nach, $temp: Kachel call Play.MoveAdd(_, base, temp, work, index, counter, slot, value, unit)
           call Play.MoveMark(_, base, temp, work, index, counter, slot, value, unit)
Zeichnen:  call Play.Draw(base, temp, work, index, counter, slot, value, unit, item, admin)        geaenderte Felder (nach Anzeige/Panels, vor Game.Frame)
           call Play.MoveDraw(base, temp, work, index, counter, slot, value, unit, item, admin)    bewegte Figuren weich (jedes Bild)
Weitere:   Play.Skin (Wert → andere Kachel), Play.Dirty / Play.DirtyAll (neu zeichnen), Play.MoveClear (Levelwechsel), Play.Now (ms)
```

## Sprites aus Text

Kacheln werden als Pixelbild in Buchstaben beschrieben und auf die Kachelgröße gebracht (Pixel wiederholt, bis 32 x 32). So braucht ein Spiel keinen Assembler zum Zeichnen der Bilder.

```text
prepare $pBase: Blatt, $work: Kachelgroesse, $temp: Anzahl call Play.SheetBegin(_, base, temp, work, index, counter, slot, value, unit, admin)   Blatt loeschen (int32 je Pixel, Kacheln nebeneinander)
prepare $base: Zeichen, $work: 0xRRGGBB call Play.Pal(_, base, temp, work, index, counter, slot, value, unit)                            Farbe eines Buchstabens (ASCII); ohne Farbe = durchsichtig
call Play.SpriteBegin(_, base, temp, work, index, counter, slot, value, unit)
prepare $pTemp: "..aab.." call Play.SpriteRow(_, base, temp, work, index, counter, slot, value, unit, admin)                                      je Zeile; so viele Zeilen wie Spalten
prepare $base: Kachel call Play.SpriteEnd(_, base, temp, work, index, counter, slot, value, unit)
prepare $base: von, $work: nach call Play.SpriteCopy(_, base, temp, work, index, counter, slot, value, unit)  /  Play.SpriteFlip(_, base, temp, work, index, counter, slot, value, unit)      kopieren / links-rechts spiegeln
```

Danach `Game.Sheet` mit dem Blatt (Breite = Anzahl * Kachelgröße). Beispiel: `apps/cave/Main.ibyt`, Methode `Sprites`.

## Tafeln und Text

```text
prepare $base: y, $work: Hoehe call Play.Panel(keep base, temp, work, index, counter, slot, value, unit, item, admin)                                         dunkle Tafel mit Rahmen, mittig (max. 600 Pixel breit)
prepare $base: y, $work: Groesse, $pTemp: "Text", $value: 0xRRGGBB call Play.TextCenter(_, base, temp, work, index, counter, slot, value, unit)  Text mittig
```

## Verhalten der Tasten

- Ein Antippen bewegt genau ein Feld; gehaltene Tasten laufen nach 3 Takten los.
- Bei mehreren Richtungen gilt die zuletzt gedrückte.
- Eine gehaltene Taste zählt nur, solange die Tastatur sie noch wiederholt (160 ms nach dem letzten Signal, direkt nach dem ersten Druck 600 ms Toleranz). Hängende Tasten (verlorenes Loslassen) verlieren so ihre Wirkung.

## Grenzen

Höchstens 64 x 32 Felder, 256 Bewegungen je Takt. Felder werden als Zeile * Spalten + Spalte angegeben. Ändert das Spiel ein Feld ohne MoveAdd, erkennt Draw das beim Vergleich mit dem Zuletztgezeichneten.

## Weitere Methoden

### `Play.Keys(_, focus base, temp, work, index, counter, slot, value, unit)`

*Methode*

```text
Keys: → $base = alle Richtungen, die in diesem Takt gelten (mehrere gleichzeitig, Diagonalen), mit Schutz gegen haengende Tasten.
```

## Beispiel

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

int32 Blatt[2048]                     // Kachelblatt: 2 Kacheln zu 32 x 32 Pixel
byte Karte[96]                        // 12 x 8 Felder: 0 = leer, 1 = Mauer (Kachel 0), 2 = Figur (Kachel 1)
int64 Figur{ Feld: 13, Neu: 0 }      // Feld = Zeile * 12 + Spalte
int64 Tasten{ Pressed: 0, Held: 0 }

Start{
    $temp@Space: 0x800000
    prepare $temp@Space
    call Gfx.OpenBest(base, temp, work, counter, value, unit, item, admin)
    goto_flag not_carry KeinModus
    $base@Buffer: 0x2000000
    prepare $base@Buffer
    call Game.Init(keep base)

    // Zwei Kacheln aus Text: Buchstaben sind Farben, "." ist durchsichtig
    $pBase@Sheet: Blatt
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

    call Play.SpriteBegin(=)                          // Kachel 0: Mauer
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

    call Play.SpriteBegin(=)                          // Kachel 1: Figur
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

    $pBase@Image: Blatt
    $work@SheetWidth: 64
    $temp@TileWidth: 32
    $value@TileHeight: 32
    prepare $base@Image, $work@SheetWidth, $temp@TileWidth, $value@TileHeight
    call Game.Sheet(keep base, keep work, keep temp, keep value)

    // Karte: Mauer am Rand, Figur auf Feld 13
    $index@Feld: 0
    ->Karte_fuellen->
        $base@Zeile: $index@Feld
        $base /: 12
        $work@Spalte: $index@Feld
        $temp@Rest: $base
        $temp *: 12
        $work -: $temp
        $value@Wert: 0
        compare ($base = 0) goto_true Wand
        compare ($base = 7) goto_true Wand
        compare ($work = 0) goto_true Wand
        compare ($work = 11) goto_true Wand
        goto Setzen

        ->Wand->
            $value: 1

        ->Setzen->
        Karte[$index@Feld]: $value@Wert
        $index +: 1
        compare ($index < 96) goto_true Karte_fuellen↑
    Karte[13]: 2

    $pBase@Map: Karte
    $work@Cols: 12
    $temp@Rows: 8
    prepare $base@Map, $work@Cols, $temp@Rows
    call Play.Setup(=)
    $base@X: 100                                     // linke obere Ecke der Karte, Kachelgröße 32
    $work@Y: 100
    $temp@TileSize: 32
    prepare $base@X, $work@Y, $temp@TileSize
    call Play.Origin(=)

    call Play.DirtyAll(=)                            // beim ersten Bild alles zeichnen

    ->Schleife->
        call Game.Poll(focus base, focus counter)    // Tasten holen und an Play weitergeben
        Tasten.Pressed: $base@Keys
        call Game.Held(focus base)
        Tasten.Held: $base@Held
        $base@Pressed: Tasten.Pressed
        $work@Held: Tasten.Held
        prepare $base@Pressed, $work@Held
        call Play.Begin(=)

        $base@Ms: 130                                // alle 130 ms beginnt ein Spieltakt
        prepare $base@Ms
        call Play.TickDue(=)
        compare ($counter@Due = 0) goto_true Zeichnen

        call Play.MoveEnd(=)
        call Play.Dir(=)                             // $base = Richtung (GK_LEFT ... GK_DOWN)
        $work@Delta: 0
        compare ($base != GK_LEFT) goto_true NichtLinks
        $work: -1

        ->NichtLinks->
        compare ($base@Dir != GK_RIGHT) goto_true NichtRechts
        $work: 1

        ->NichtRechts->
        compare ($base@Dir != GK_UP) goto_true NichtHoch
        $work: -12

        ->NichtHoch->
        compare ($base@Dir != GK_DOWN) goto_true NichtRunter
        $work: 12

        ->NichtRunter->
        compare ($work@Delta = 0) goto_true Zeichnen
        $temp@Alt: Figur.Feld
        $work +: $temp
        $index@Neu: $work
        _: Karte[$index@Neu]
        compare (_ != 0) goto_true Zeichnen          // Mauer: stehen bleiben
        Karte[$temp]: 0
        Karte[$index]: 2
        Figur.Feld: $index
        $base@From: $temp
        $work@To: $index
        $temp@Tile: 1
        prepare $base@From, $work@To, $temp@Tile
        call Play.MoveAdd(=)
        call Play.MoveMark(=)

        ->Zeichnen->
        call Play.Draw(=)                            // geänderte Felder
        call Play.MoveDraw(=)                        // bewegte Figuren weich
        $base@Fps: 60
        prepare $base@Fps
        call Game.Frame(keep base)
        goto Schleife↑

    ->KeinModus->
        $pBase@Text: "kein Grafikmodus\n"
        prepare $base@Text
        call BasicBare.Print(keep base, item)
}
```
