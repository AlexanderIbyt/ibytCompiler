# ConsoleGfx

**Konsolen-Spiele: Punktgrafik (ein Punkt = 2 Zeichen breit), Sprites, Tastatur ohne Warten.**

## Einbinden

```
import <ConsoleGfx.ibyt>
```

Aufruf: `call ConsoleGfx.Methode(...)` (Registerlisten und Wirkung stehen bei den Methoden unten).

## Überblick

```text
Gedacht für Spiele und Animationen im Terminal. Der Alltag (Text, Zeilen einlesen, Farben) steht in Console.
Was in beiden Modulen steht (Clear, SetCursor, CursorOn/Off, RawOn/RawOff, GetKey, UpdateSize, Sleep, Color, KEY_*),
ist hier eine Kopie, damit ein Spiel nur ConsoleGfx braucht. Die Kopien haben je eigenen Zustand:
RawOn und RawOff immer aus demselben Modul aufrufen. UpdateSize misst hier in Punkten (Width = Spalten / 2, Height = Zeilen - 1).
Punkt-Koordinaten sind 0-basiert. Ein Punkt ist eine Zelle mit 2 Leerzeichen in der Hintergrundfarbe.
```

**Sprites:** `SPRITE_MAX` = 32 (Nummer 0 bis 31), jedes bis 10 Zeilen x 30 Spalten (`SpriteData` = `SPRITE_MAX * 300` Byte, seit out170; vorher 8). Nummern ab `SPRITE_MAX` lehnen `BuildSprite`, `DrawSprite`, `ClearSprite`, `MoveSprite` und `PlaceSprite` mit Carry = 0 ab.

## Methoden

### `ConsoleGfx.Clear(base)`

*Methode*

```text
Löscht den gesamten Bildschirm und setzt den Cursor oben links.
```

### `ConsoleGfx.SetCursor(base, solid temp, work, index, slot)`

*Methode*

*(kein Kommentar im Quelltext)*

### `ConsoleGfx.SetPoint(base, solid temp, index, counter, slot)`

*Methode*

```text
in: $base = x, $temp = y  (Punkt-Koordinaten, 0-basiert)
```

### `ConsoleGfx.MovePoint`

*asm-Methode*

```text
in:  r14 = dx, r15 = dy (-1 / 0 / +1)
out: Carry = 1 bewegt, Carry = 0 blockiert (Rand)
```

### `ConsoleGfx.ClearPoint`

*asm-Methode*

*(kein Kommentar im Quelltext)*

### `ConsoleGfx.Sleep`

*asm-Methode*

```text
in: r14 = Millisekunden
```

### `ConsoleGfx.RawOn`

*asm-Methode*

```text
Terminal auf "sofort, ohne Echo, ohne Warten" stellen.
out: Carry = 1 ok, Carry = 0 (stdin ist kein Terminal)
verändert: rax, rcx, rdx, rsi, rdi, r11
```

### `ConsoleGfx.RawOff`

*asm-Methode*

```text
Terminal wiederherstellen. IMMER am Programmende aufrufen!
verändert: rax, rcx, rdx, rsi, rdi, r11
```

### `ConsoleGfx.GetKey`

*asm-Methode*

```text
Eine Taste holen, wartet nicht.
out: Carry = 1 -> Taste in r14 ($base), Carry = 0 -> keine Taste
     Zeichen = ASCII-Wert, Pfeile: 128 hoch, 129 runter, 130 rechts, 131 links
verändert: rax, rcx, rdx, rsi, rdi, r11, r14
```

### `ConsoleGfx.SetPointColor(solid base)`

*Methode*

*(kein Kommentar im Quelltext)*

### `ConsoleGfx.CursorOff`

*asm-Methode*

*(kein Kommentar im Quelltext)*

### `ConsoleGfx.CursorOn`

*asm-Methode*

*(kein Kommentar im Quelltext)*

### `ConsoleGfx.UpdateSize`

*asm-Methode*

*(kein Kommentar im Quelltext)*

### `ConsoleGfx.DrawRow(_, base, temp, index, counter, slot, xmm2)`

*Methode*

```text
in: $pBase = Zeile (23 Zeichen, '#' = Punkt), $temp = y-Position relativ zu OffY
```

### `ConsoleGfx.DrawAdjust(_, solid base, solid temp, solid work)`

*asm-Methode*

```text
Setzt OffX/OffY so, dass ein Objekt der Groesse $temp x $work an der Position $base liegt.
in:  $base = Position (TOP_LEFT ... BOTTOM_RIGHT, siehe define), $temp = Breite in Punkten, $work = Hoehe in Zeilen
out: OffX, OffY (links oben); braucht UpdateSize (Width, Height)
```

### `ConsoleGfx.BuildSprite(_, solid base, solid temp, solid work)`

*asm-Methode*

```text
in:  $base = Zeile als Text ('.' durchsichtig, '#' = PointColor, 1-9 / a-f = Farben 1-15),
     $temp = Zeilennummer 0..9, $work = Sprite-Nummer 0 .. SPRITE_MAX - 1 (32)
out: Carry = gueltig; SpriteW/SpriteH wachsen mit; Zeile 0 beginnt ein neues Sprite
(= BuildFrame mit Bild 0)
```

### `ConsoleGfx.DrawSprite(_, solid base, solid temp, solid work)`

*asm-Methode*

```text
Zeichnet ein Sprite (ohne altes zu loeschen). Teile ausserhalb des Feldes werden abgeschnitten.
in: $base = Nummer, $temp = x, $work = y (auch negativ)   out: Carry = gueltige Nummer
```

### `ConsoleGfx.ClearSprite(_, solid base)`

*asm-Methode*

```text
Loescht ein gezeichnetes Sprite. in: $base = Nummer   out: Carry = es war gezeichnet
```

### `ConsoleGfx.MoveSprite(_, solid base, solid temp, solid work)`

*asm-Methode*

```text
Bewegt ein gezeichnetes Sprite um ($temp, $work). Das ganze Sprite muss im Feld bleiben.
in: $base = Nummer, $temp = dx, $work = dy   out: Carry = bewegt, kein Carry = blockiert
```

### `ConsoleGfx.PlaceSprite(_, solid base, solid temp)`

*asm-Methode*

```text
Setzt ein Sprite an einen Anker (TOP_LEFT ... BOTTOM_RIGHT) und zeichnet es.
in: $base = Sprite-Nummer, $temp = Anker (z.B. 9 = BOTTOM_CENTER)   out: Carry = gezeichnet
```

## Sprites mit bis zu 5 Bildern (Sequenzen)

Jedes Sprite hat `SPRITE_FRAMES` = 5 Bilder (0 .. 4). `BuildSprite` baut Bild 0; mit `BuildFrame` entstehen die weiteren Bilder. Die Bilder duerfen verschieden gross sein. Gezeichnet, bewegt und beim Collider verwendet wird immer das **aktuelle** Bild (zuerst Bild 0).

### `ConsoleGfx.BuildFrame(_, solid base, solid temp, solid work, solid value)`

```text
wie BuildSprite, aber fuer Bild $value (0 .. 4) des Sprites $work. Zeile 0 beginnt ein neues Bild.
in: $base = Zeile als Text, $temp = Zeilennummer 0..9, $work = Sprite-Nummer, $value = Bild 0..4
out: Carry = gueltig
```

### `ConsoleGfx.SetFrame(_, solid base, solid temp)`

```text
Schaltet auf Bild $temp (nur gebaute Bilder). Ist das Sprite gezeichnet, wird das alte Bild geloescht und das neue
an derselben Stelle gezeichnet (ein write).
in: $base = Sprite-Nummer, $temp = Bild   out: Carry = gueltig
```

### `ConsoleGfx.NextFrame(_, solid base)`

```text
Naechstes Bild im Zyklus (am Ende wieder das erste). Zyklus = alle gebauten Bilder, solange SetCycle nichts anderes sagt.
in: $base = Sprite-Nummer   out: Carry = gueltig
```

### `ConsoleGfx.SetCycle(_, solid base, solid temp, solid work)`

```text
Legt den Zyklus fuer NextFrame fest: $temp = erstes Bild, $work = Anzahl (0 = alle gebauten Bilder).
Beispiel: Bild 0 = Stehen, Bilder 1..4 = Gehen -> SetCycle(id, 1, 4).
```

### `ConsoleGfx.MoveAnim(_, solid base, solid temp, solid work)`

```text
MoveSprite und bei gelungener Bewegung gleich NextFrame: ein Spielschritt = eine Figurphase.
in: $base = Nummer, $temp = dx, $work = dy   out: Carry = bewegt
```

## Spiele-Helfer

### `ConsoleGfx.Rand(_, solid base, solid temp)`

```text
Zufallszahl von $base bis $temp (beide eingeschlossen, rdrand); Ergebnis in _. Ist $temp < $base, kommt $base heraus.
```

### `ConsoleGfx.Plot(_, solid base, solid temp, solid work)` / `ConsoleGfx.Erase(_, solid base, solid temp)`

```text
Plot: Punkt (x = $base, y = $temp) in Farbe $work setzen; die Farbe bleibt die aktuelle Punktfarbe.
Erase: Punkt loeschen (Terminal-Hintergrund).
Anders als SetPoint bleiben $index, $counter und $slot erhalten. out: Carry = Punkt im Feld.
```

### Statuszeile: `StatusBegin`, `StatusText(_, solid base)`, `StatusInt(_, solid base)`

```text
Die Zeile unter dem Feld (Zeile Height + 1). StatusBegin leert sie; danach beliebig oft Text (mit 0 abgeschlossen)
und Zahlen (auch negativ) anhaengen. Geht auch im Schatten- und Pufferbetrieb und wird nicht in den Frame geschrieben.
```

### `ConsoleGfx.Banner(_, solid base)`

```text
Text weiss auf Rot, auf halber Hoehe waagerecht zentriert. Im Schattenbetrieb wird der Schatten ungueltig:
das naechste Present zeichnet das Bild wieder ueber die Leiste.
```

### `ConsoleGfx.Fit(_, solid base, solid temp, solid work, solid value)`

```text
UpdateSize + Mindestgroesse ($base x $temp Punkte) pruefen + auf Hoechstgroesse ($work x $value; 0 = unbegrenzt) beschneiden.
out: Carry = gemessen und gross genug.
```
