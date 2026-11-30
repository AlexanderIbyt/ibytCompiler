# Bibliothek `World` (BareMetal, grosses Spielfeld)

Eine Kachelkarte, die viel groesser ist als der Bildschirm: Kamera folgt einem Punkt, gezeichnet wird nur der sichtbare Ausschnitt, Hindernisse werden abgefragt.
Importe: `BasicBare, Keyboard, Bios, Paging, Vbe, Gfx, Clock, Game, World`. `Game.Sheet` muss das Kachelblatt der Karte sein.
Weltkoordinaten sind Pixel (0/0 = linke obere Ecke der Karte). Karte: 1 Byte je Feld, 0 = frei, n = Hindernis mit Kachel n-1.

| Methode | Vorbereitung | Wirkung |
|---|---|---|
| `Setup` | `$pBase` Karte, `$work` Spalten, `$temp` Zeilen | Karte merken |
| `TileSize` | `$base` Kantenlaenge | Kachelgroesse in Pixeln |
| `Ground` | `$base` Farbe | Bodenfarbe |
| `Decor` | `$base` Kachel, `$work` Maske | Bodenschmuck auf etwa jedem (Maske+1)-ten freien Feld |
| `Camera` | `$base` x, `$work` y | Kamera auf Weltpunkt, am Kartenrand geklemmt |
| `Draw` | – | Boden, Schmuck, Hindernisse zeichnen |
| `GetX` / `GetY` | – | `$counter` = linke obere Bildschirmecke in Weltpixeln |
| `Value` | x, y | `$counter` = Kartenwert, 255 ausserhalb |
| `Solid` | x, y | `$counter` = 1 bei Hindernis oder ausserhalb |
| `Free` | x, y, `$temp` halbe Groesse | `$counter` = 1, wenn das Quadrat frei ist |
| `Visible` | x, y, `$temp` Rand | `$counter` = 1, wenn auf dem Bildschirm |

Aufruf: `call World.X(_, base, temp, work, index, counter, slot, value, unit)`, vorher `prepare ...`. Beispiel: `apps/horde/Main.ibyt`.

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
import <World.ibyt>

int32 Pic[256]                        // Kachelblatt 16 x 16: eine Kachel (Mauer)
byte Karte[600]                       // Karte 30 x 20, 0 = frei, 1 = Mauer
int64 Held{ X: 200, Y: 200, Keys: 0 }

Start{
    $temp@Space: 0x800000
    prepare $temp@Space
    call Gfx.OpenBest(base, temp, work, counter, value, unit, item, admin)
    goto_flag not_carry KeinModus
    $base@Buffer: 0x2000000
    prepare $base@Buffer
    call Game.Init(keep base)

    // Kachel 0 grau füllen
    $index@Pixel: 0
    ->Fuellen->
        $value@Grau: 0x707070
        Pic[$index@Pixel]: $value
        $index +: 1
        compare ($index < 256) goto_true Fuellen↑

    // Karte: Mauer am Rand (Zeile 0 und 19, Spalte 0 und 29)
    $index@Feld: 0
    ->Karte_fuellen->
        $base@Zeile: $index@Feld
        $base /: 30
        $work@Spalte: $index@Feld
        $temp@Rest: $base
        $temp *: 30
        $work -: $temp
        $value@Wand: 0
        compare ($base = 0) goto_true Wand
        compare ($base = 19) goto_true Wand
        compare ($work = 0) goto_true Wand
        compare ($work = 29) goto_true Wand
        goto Setzen

        ->Wand->
            $value: 1

        ->Setzen->
        Karte[$index@Feld]: $value@Wand
        $index +: 1
        compare ($index < 600) goto_true Karte_fuellen↑

    // Kachelblatt (16 x 16) und Welt melden
    $pBase@Image: Pic
    $work@SheetWidth: 16
    $temp@TileWidth: 16
    $value@TileHeight: 16
    prepare $base@Image, $work@SheetWidth, $temp@TileWidth, $value@TileHeight
    call Game.Sheet(keep base, keep work, keep temp, keep value)

    $pBase@Map: Karte
    $work@Cols: 30
    $temp@Rows: 20
    prepare $base@Map, $work@Cols, $temp@Rows
    call World.Setup(=)
    $base@Pixels: 16
    prepare $base@Pixels
    call World.TileSize(=)
    $base@Rgb: 0x204020                              // Boden dunkelgrün
    prepare $base@Rgb
    call World.Ground(=)

    ->Schleife->
        call Game.Poll(focus base, focus counter)
        Held.Keys: $base@Keys
        $base: Held.Keys
        $base &: GK_ESC
        compare ($base != 0) goto_true Ende

        $base: Held.Keys                             // Pfeile bewegen den Punkt
        $base &: GK_LEFT
        compare ($base = 0) goto_true NichtLinks
        Held.X -: 4

        ->NichtLinks->
        $base: Held.Keys
        $base &: GK_RIGHT
        compare ($base = 0) goto_true NichtRechts
        Held.X +: 4

        ->NichtRechts->
        $base@X: Held.X                              // Kamera folgt, dann die Welt zeichnen
        $work@Y: Held.Y
        prepare $base@X, $work@Y
        call World.Camera(=)
        call World.Draw(=)

        $base@Fps: 60
        prepare $base@Fps
        call Game.Frame(keep base)
        goto Schleife↑

    ->Ende->
        call Gfx.Close(_)
        exit

    ->KeinModus->
        $pBase@Text: "kein Grafikmodus\n"
        prepare $base@Text
        call BasicBare.Print(keep base, item)
}
```
