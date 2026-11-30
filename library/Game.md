# Bibliothek `Game` (BareMetal, nur Grafik)

Bausteine für Spiele wie Tetris, Snake oder kleine Jump-and-Runs: Bildtakt, Tasten, Kachelblatt/Sprites, Kachelkarte, Kollision.
Baut auf `Gfx` (Rückpuffer, Blit) und `Clock` (Zeit, Zufall, Ton) auf. Der Textmodus bleibt bei ConsoleGfx.

Importe: `BasicBare, Keyboard, Bios, Paging, Vbe, Gfx, Clock, Game` (in dieser Reihenfolge).

## Ablauf eines Spiels

```ibyt
prepare $temp: 0x800000 call Gfx.OpenBest(base, temp, work, counter, value, unit, item, admin)   // Seitentabellen bei 0x800000
prepare $base: 0x2000000 call Game.Init(keep base)                                  // Rückpuffer, Uhr, Tastatur
->Loop
    call Game.Poll(focus base, focus counter)        // $base = Tasten-Bitmaske
    ... Spiel rechnen, zeichnen ...
    prepare $base: 60 call Game.Frame(keep base)    // Present + auf den nächsten Takt warten
    goto Loop↑
```

## Methoden

| Methode | Vorbereitung | Wirkung |
|---|---|---|
| `Init` | `$base` Rückpuffer-Adresse | Rückpuffer an, Clock/Keyboard starten. Carry = 0: kein Grafikmodus |
| `Frame` | `$base` Bilder je Sekunde | `Gfx.Present`, dann warten; fällt das Spiel zurück, beginnt der Takt neu |
| `Tick` | `$base` Bilder je Sekunde | nur `Gfx.Present`, das Warten macht das Programm selbst |
| `Due` | → `$counter` | 1, wenn das nächste Bild fällig ist (Takt läuft weiter), sonst 0; in einer Warteschleife mit z. B. `Game.Poll` benutzen, damit kein Tastendruck zwischen zwei Bildern verloren geht |
| `Poll` | – | `$base` = Bitmaske `GK_LEFT 1, GK_RIGHT 2, GK_UP 4, GK_DOWN 8, GK_FIRE 16 (Leertaste), GK_ESC 32, GK_ENTER 64, GK_PAUSE 128 (P), GK_BOMB 256 (B oder 0)`; `$counter` = letzte Taste (Zeichen/`KB_`-Code, 0 = keine) |
| `Held` | – | `$base` = Bitmaske der Tasten, die **gerade gedrückt** sind (gleiche `GK_...` wie Poll); vorher `Poll` aufrufen, das den Zustand nachführt |
| `Sheet` | `$base` Bild, `$work` Blattbreite px, `$temp` Kachelbreite, `$value` Kachelhöhe | Kachelblatt merken (0x00RRGGBB je Pixel) |
| `Tile` | `$base` x, `$work` y, `$temp` Nummer (0 = erste) | Kachel/Sprite zeichnen, `Gfx.Key` = durchsichtige Farbe |
| `Map` | `$base` Felder, `$work` Spalten, `$temp` Zeilen | Karte merken (1 Byte je Feld, 0 = leer, n = Kachel n-1) |
| `DrawMap` | `$base` x, `$work` y | ganze Karte zeichnen |
| `Cell` / `CellSet` | Spalte, Zeile (, Wert) | Feld lesen (255 außerhalb) / setzen |
| `Hit` | `$pBase` Rechteck A, `$pTemp` Rechteck B (je 4 × int32: x, y, Breite, Höhe) | Carry = 1: überlappen |

Zufall und Ton: `Clock.Rand`, `Clock.Tone`, `Clock.Pump` (jede Runde aufrufen).

## Achtung

- Arrays als Zeiger übergeben: `prepare $pBase: Pic` (nicht `$base: Pic`, das lädt den **Inhalt**).
- `Poll` liefert Anschläge (mit Wiederholung der Tastatur), `Held` den Dauerzustand (gedrückt/losgelassen über `Keyboard.IsDown`). Für Laufen und Steuern `Held`, für Menü, Pause und Schuss `Poll`.
- Der Rückpuffer (`Gfx.BackSize` Bytes, 1024×768 = 3 MB) muss im abgebildeten Speicher liegen und frei sein (0x2000000 ist üblich).
- `Frame` ruft `Clock.Ms` ständig auf; sonst muss `Ms` mindestens alle 50 ms laufen.

Demos: `apps/gamedemo/Main.ibyt` (Karte, Sprite, Kollision, Punkte, Ton), `apps/cave/Main.ibyt` (vollständiges Höhlenspiel).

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

int64 Spieler{ X: 100, Y: 100, Keys: 0 }

Start{
    $temp@Space: 0x800000
    prepare $temp@Space
    call Gfx.OpenBest(base, temp, work, counter, value, unit, item, admin)
    goto_flag not_carry KeinModus

    $base@Buffer: 0x2000000                          // Rückpuffer, Uhr und Tastatur starten
    prepare $base@Buffer
    call Game.Init(keep base)

    ->Schleife->
        call Game.Poll(focus base, focus counter)    // $base = Tasten-Bitmaske
        Spieler.Keys: $base@Keys
        $base: Spieler.Keys
        $base &: Game.GK_ESC
        compare ($base != 0) goto_true Ende

        $base: Spieler.Keys                          // Pfeil links / rechts bewegt das Quadrat
        $base &: Game.GK_LEFT
        compare ($base = 0) goto_true NichtLinks
        Spieler.X -: 8

        ->NichtLinks->
        $base: Spieler.Keys
        $base &: Game.GK_RIGHT
        compare ($base = 0) goto_true NichtRechts
        Spieler.X +: 8

        ->NichtRechts->
        $base@Rgb: 0x203060                          // Hintergrund
        prepare $base@Rgb
        call Gfx.Color(keep counter)
        $base@X: 0
        $work@Y: 0
        $temp@Width: 2000
        $value@Height: 2000
        prepare $base@X, $work@Y, $temp@Width, $value@Height
        call Gfx.Fill(keep base, keep work, keep temp, keep value, keep unit, keep counter, item, admin)

        $base@Rgb: 0xFFD000                          // Quadrat 32 x 32
        prepare $base@Rgb
        call Gfx.Color(keep counter)
        $base@X: Spieler.X
        $work@Y: Spieler.Y
        $temp@Width: 32
        $value@Height: 32
        prepare $base@X, $work@Y, $temp@Width, $value@Height
        call Gfx.Fill(keep base, keep work, keep temp, keep value, keep unit, keep counter, item, admin)

        $base@Fps: 60                                // zeigen und auf den nächsten Takt warten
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
