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
Einmal:    prepare $pBase: Karte, $work: Spalten, $temp: Zeilen call Play.Setup(...)    Karte = ein Byte je Feld, 0 = leer, n = Kachel n-1
           prepare $base: x, $work: y, $temp: Kachelgroesse call Play.Origin(...)     linke obere Ecke der Karte
Je Bild:   call Game.Poll / Game.Held  → prepare $base: Tasten, $work: gehalten call Play.Begin(...)
           prepare $base: 130 call Play.TickDue(...)    → $counter = 1: ein neuer Spieltakt beginnt
Ein Takt:  call Play.MoveEnd(...)                        Bewegungen des letzten Taktes abschliessen
           call Play.Dir(...)                            → $base = Richtung (GK_LEFT..GK_DOWN, nur eine) + GK_FIRE
           Spielregeln; jede Bewegung melden:  prepare $base: von, $work: nach, $temp: Kachel call Play.MoveAdd(...)
           call Play.MoveMark(...)
Zeichnen:  call Play.Draw(...)        geaenderte Felder (nach Anzeige/Panels, vor Game.Frame)
           call Play.MoveDraw(...)    bewegte Figuren weich (jedes Bild)
Weitere:   Play.Skin (Wert → andere Kachel), Play.Dirty / Play.DirtyAll (neu zeichnen), Play.MoveClear (Levelwechsel), Play.Now (ms)
```

## Sprites aus Text

Kacheln werden als Pixelbild in Buchstaben beschrieben und auf die Kachelgröße gebracht (Pixel wiederholt, bis 32 x 32). So braucht ein Spiel keinen Assembler zum Zeichnen der Bilder.

```text
prepare $pBase: Blatt, $work: Kachelgroesse, $temp: Anzahl call Play.SheetBegin(...)   Blatt loeschen (int32 je Pixel, Kacheln nebeneinander)
prepare $base: Zeichen, $work: 0xRRGGBB call Play.Pal(...)                            Farbe eines Buchstabens (ASCII); ohne Farbe = durchsichtig
call Play.SpriteBegin(...)
prepare $pTemp: "..aab.." call Play.SpriteRow(...)                                      je Zeile; so viele Zeilen wie Spalten
prepare $base: Kachel call Play.SpriteEnd(...)
prepare $base: von, $work: nach call Play.SpriteCopy(...)  /  Play.SpriteFlip(...)      kopieren / links-rechts spiegeln
```

Danach `Game.Sheet` mit dem Blatt (Breite = Anzahl * Kachelgröße). Beispiel: `apps/cave/Main.ibyt`, Methode `Sprites`.

## Tafeln und Text

```text
prepare $base: y, $work: Hoehe call Play.Panel(...)                                         dunkle Tafel mit Rahmen, mittig (max. 600 Pixel breit)
prepare $base: y, $work: Groesse, $pTemp: "Text", $value: 0xRRGGBB call Play.TextCenter(...)  Text mittig
```

## Verhalten der Tasten

- Ein Antippen bewegt genau ein Feld; gehaltene Tasten laufen nach 3 Takten los.
- Bei mehreren Richtungen gilt die zuletzt gedrückte.
- Eine gehaltene Taste zählt nur, solange die Tastatur sie noch wiederholt (160 ms nach dem letzten Signal, direkt nach dem ersten Druck 600 ms Toleranz). Hängende Tasten (verlorenes Loslassen) verlieren so ihre Wirkung.

## Grenzen

Höchstens 64 x 32 Felder, 256 Bewegungen je Takt. Felder werden als Zeile * Spalten + Spalte angegeben. Ändert das Spiel ein Feld ohne MoveAdd, erkennt Draw das beim Vergleich mit dem Zuletztgezeichneten.
