# ConsoleGfx

**Konsolen-Spiele: Punktgrafik (ein Punkt = 2 Zeichen breit), Sprites mit Bildfolgen, Zeichenwerkzeuge, Kollision, Tastatur ohne Warten.**

## Einbinden

```
import <ConsoleGfx.ibyt>
```

Aufruf: `call ConsoleGfx.Methode(...)`. Die Registerlisten stehen bei den Methoden unten; `prepare`-Zeilen mit Namen stehen im Quelltext vor jeder Methode.

## Überblick

```text
Gedacht für Spiele und Animationen im Terminal. Der Alltag (Text, Zeilen einlesen, Farben) steht in Console.
Was in beiden Modulen steht (Clear, SetCursor, CursorOn/Off, RawOn/RawOff, GetKey, UpdateSize, Sleep, Color, KEY_*),
ist hier eine Kopie, damit ein Spiel nur ConsoleGfx braucht. Die Kopien haben je eigenen Zustand:
RawOn und RawOff immer aus demselben Modul aufrufen. UpdateSize misst hier in Punkten (Width = Spalten / 2, Height = Zeilen - 1).
Punkt-Koordinaten sind 0-basiert. Ein Punkt ist eine Zelle mit 2 Leerzeichen in der Hintergrundfarbe.
```

Das Modul braucht ein Terminal (`needs not ibyt_bare`).

## Typischer Ablauf

```text
call ConsoleGfx.RawOn(=)             Terminal auf "sofort, ohne Echo"
call ConsoleGfx.CursorOff(=)
call ConsoleGfx.Fit(_, keep base, keep temp, keep work, keep value)             Größe messen
... zeichnen (SetPoint, DrawSprite, Line, ...), Tasten mit GetKey, Pausen mit Sleep ...
call ConsoleGfx.CursorOn(=)
call ConsoleGfx.RawOff(=)            IMMER am Ende
```

Für ruhige Bilder: `BufferOn`, dann zeichnen, dann `Present` (siehe Bildpuffer). Für Spiele mit vielen Änderungen: `ShadowOn` (siehe Schattenpuffer).

## Daten und Defines

**`consoleGfxPub64`** (öffentlich lesbar): `Width` (Breite in Punkten, Standard 40), `Height` (Höhe in Zeilen, Standard 20), `Contact` (Ergebnis des Colliders, Bits), `HitSprite` (getroffenes Sprite, -1 = keins). `UpdateSize` und `Fit` setzen Width und Height.

**Tasten** (`GetKey`): `KEY_UP` 128, `KEY_DOWN` 129, `KEY_RIGHT` 130, `KEY_LEFT` 131; sonst der ASCII-Wert.

**Anker** (für `DrawAdjust`, `PlaceSprite`): waagerecht `LEFT` 0, `HCENTER` 1, `RIGHT` 2; senkrecht `TOP` 0, `VMIDDLE` 4, `BOTTOM` 8. Fertig: `TOP_LEFT` 0, `TOP_CENTER` 1, `TOP_RIGHT` 2, `MIDDLE_LEFT` 4, `CENTER` 5, `MIDDLE_RIGHT` 6, `BOTTOM_LEFT` 8, `BOTTOM_CENTER` 9, `BOTTOM_RIGHT` 10.

**Farben** (`enum Color`, 0 bis 15): Black, Red, Green, Yellow, Blue, Magenta, Cyan, White, Gray, BrightRed, BrightGreen, BrightYellow, BrightBlue, BrightMagenta, BrightCyan, BrightWhite.

**Sprites:** `SPRITE_MAX` = 32 (Nummer 0 bis 31), jedes Sprite hat `SPRITE_FRAMES` = 5 Bilder (0 bis 4), jedes Bild bis 10 Zeilen x 30 Spalten. `SPRITE_IMAGES` = `SPRITE_MAX * SPRITE_FRAMES` (160), `SPRITE_BYTES` = `SPRITE_IMAGES * 300`. Nummern ab `SPRITE_MAX` lehnen `BuildSprite`, `BuildFrame`, `DrawSprite`, `ClearSprite`, `MoveSprite`, `PlaceSprite`, `SetFrame`, `SetCycle`, `NextFrame` und `MoveAnim` mit Carry = 0 ab.

**Treffer-Bits** (`Contact`): `HIT_LEFT` 1, `HIT_RIGHT` 2, `HIT_TOP` 4, `HIT_BOTTOM` 8.

**Puffer:** `OUT_MAX` = 32768 Bytes (Bildpuffer). Schattenpuffer: `FRAME_COLS` = 512 Spalten, `FRAME_ROWS` = 128 Zeilen, `FRAME_BYTES` = `FRAME_COLS * 256`, `FRAME_QWORDS` = `FRAME_COLS * 32`.

## Terminal und Tastatur

### `ConsoleGfx.RawOn(_, item, admin)`

*asm-Methode*

```text
Terminal auf "sofort, ohne Echo, ohne Warten" stellen.
out: Carry = 1 ok, Carry = 0 (stdin ist kein Terminal)
verändert: rax, rcx, rdx, rsi, rdi, r11
```

### `ConsoleGfx.RawOff(_, item, admin)`

*asm-Methode*

```text
Terminal wiederherstellen. IMMER am Programmende aufrufen!
Schreibt einen vollen Bildpuffer vorher aus.
verändert: rax, rcx, rdx, rsi, rdi, r11
```

### `ConsoleGfx.GetKey(focus base, item, admin)`

*asm-Methode*

```text
Eine Taste holen, wartet nicht.
out: Carry = 1 -> Taste in r14 ($base), Carry = 0 -> keine Taste
     Zeichen = ASCII-Wert, Pfeile: 128 hoch, 129 runter, 130 rechts, 131 links
verändert: rax, rcx, rdx, rsi, rdi, r11, r14
```

### `ConsoleGfx.Sleep(keep base, item, admin)`

*asm-Methode*

```text
Pause. prepare $base@Milliseconds
in: r14 = Millisekunden
Ein voller Bildpuffer wird vorher geschrieben.
```

### `ConsoleGfx.UpdateSize(_, item, keep admin)`

*asm-Methode*

```text
Misst das Terminal und setzt consoleGfxPub64.Width (Spalten / 2) und Height (Zeilen - 1).
```

### `ConsoleGfx.Fit(_, keep base, keep temp, keep work, keep value)`

*asm-Methode*

```text
Misst das Terminal (UpdateSize), prüft die Mindestgröße und beschneidet auf die Höchstgröße.
prepare $base@MinWidth, $temp@MinHeight, $work@MaxWidth, $value@MaxHeight
in:  $base = min. Breite, $temp = min. Höhe, $work = max. Breite, $value = max. Höhe (in Punkten; 0 = unbegrenzt)
out: Carry = Terminal gemessen und groß genug; Width / Height sind dann gesetzt
```

### `ConsoleGfx.CursorOff(_, item, admin)` / `ConsoleGfx.CursorOn(_, item, admin)`

*asm-Methoden*

```text
Cursor verstecken / wieder zeigen. Im Bildpuffer wird die Ausgabe gesammelt.
```

## Bildschirm, Punkte, Farbe

### `ConsoleGfx.Clear(base, item, admin)`

*Methode*

```text
Löscht den gesamten Bildschirm und setzt den Cursor oben links.
```

### `ConsoleGfx.SetCursor(base, keep temp, work, index, slot, item, admin)`

*Methode*

```text
Setzt den Textcursor. prepare $base@Column, $temp@Row
```

### `ConsoleGfx.SetPointColor(keep base)`

*Methode*

```text
Merkt die Farbe für die folgenden Punkte (nichts wird gezeichnet). prepare $base@Color
```

### `ConsoleGfx.SetPoint(base, keep temp, index, counter, slot, item, admin)`

*Methode*

```text
Setzt einen Punkt in der aktuellen Punktfarbe.
prepare $base@X, $temp@Y
in: $base = x, $temp = y  (Punkt-Koordinaten, 0-basiert)
Zerstört $index, $counter und $slot (Plot schont sie).
```

### `ConsoleGfx.MovePoint(focus base, keep temp, focus value, focus unit, focus counter, item, admin)`

*asm-Methode*

```text
Bewegt den aktuellen Punkt (löscht den alten, zeichnet den neuen).
prepare $base@Dx, $temp@Dy
in:  r14 = dx, r15 = dy (-1 / 0 / +1)
out: Carry = 1 bewegt, Carry = 0 blockiert (Rand)
```

### `ConsoleGfx.ClearPoint(focus base, focus counter, item, admin)`

*asm-Methode*

```text
Löscht den aktuellen Punkt.
```

### `ConsoleGfx.DrawRow(_, base, temp, index, counter, slot, item, admin, xmm2)`

*Methode*

```text
Zeichnet eine Zeile aus Text: '#' = Punkt.
prepare $base@Row, $temp@Y
in: $pBase = Zeile (23 Zeichen, '#' = Punkt), $temp = y-Position relativ zu OffY
```

### `ConsoleGfx.DrawAdjust(_, keep base, keep temp, keep work)`

*asm-Methode*

```text
Setzt OffX/OffY so, dass ein Objekt der Größe $temp x $work an der Position $base liegt.
prepare $base@Anchor, $temp@Width, $work@Height
in:  $base = Position (TOP_LEFT ... BOTTOM_RIGHT, siehe Anker), $temp = Breite in Punkten, $work = Höhe in Zeilen
out: OffX, OffY (links oben); braucht UpdateSize (Width, Height)
```

### `ConsoleGfx.Plot(_, keep base, keep temp, keep work)`

*asm-Methode*

```text
Setzt einen Punkt in Farbe $work. Die Farbe bleibt danach die aktuelle Punktfarbe (wie SetPointColor).
Zerstört $index, $counter und $slot nicht, im Gegensatz zu SetPoint.
prepare $base@X, $temp@Y, $work@Color
in: $base = x, $temp = y, $work = Farbe   out: Carry = im Feld
```

### `ConsoleGfx.Erase(_, keep base, keep temp)`

*asm-Methode*

```text
Löscht einen Punkt (leeres Feld, Terminal-Hintergrund). Schont $index, $counter und $slot.
prepare $base@X, $temp@Y
in: $base = x, $temp = y   out: Carry = im Feld
```

### `ConsoleGfx.GetPoint(_, keep base, keep temp)`

*asm-Methode*

```text
Farbe des Punktes (x, y). Braucht TrackOn oder ShadowOn.
prepare $base@X, $temp@Y
in: $base = x, $temp = y   out: _ = Farbe, Carry = Punkt gesetzt (kein Carry: leer / außerhalb)
```

## Linien und Flächen

Alle drei zeichnen in der Farbe von `SetPointColor` und schneiden am Rand ab.

### `ConsoleGfx.Line(_, keep base, keep temp, keep work, keep value, keep peta)`

*asm-Methode*

```text
Linie.  prepare $base@X0, $temp@Y0, $work@X1, $value@Y1
in: $base = x0, $temp = y0, $work = x1, $value = y1
```

### `ConsoleGfx.Rect(_, keep base, keep temp, keep work, keep value)`

*asm-Methode*

```text
Rechteck, nur der Rand.  prepare $base@X, $temp@Y, $work@Width, $value@Height
in: $base = x, $temp = y, $work = Breite, $value = Höhe
```

### `ConsoleGfx.FillRect(_, keep base, keep temp, keep work, keep value, keep peta)`

*asm-Methode*

```text
Gefülltes Rechteck.  prepare $base@X, $temp@Y, $work@Width, $value@Height
in: $base = x, $temp = y, $work = Breite, $value = Höhe
```

## Sprites

Ein Sprite wird Zeile für Zeile aus Text gebaut: `.` = durchsichtig, `#` = Punktfarbe, `1`-`9` und `a`-`f` = Farben 1 bis 15. Es hat bis zu 5 Bilder; gezeichnet, bewegt und beim Collider verwendet wird immer das **aktuelle** Bild (zuerst Bild 0). Die Bilder dürfen verschieden groß sein.

### `ConsoleGfx.BuildSprite(_, keep base, keep temp, keep work)`

*asm-Methode*

```text
Baut eine Zeile von Bild 0. prepare $base@Row, $temp@Line, $work@Sprite
in:  $base = Zeile als Text, $temp = Zeilennummer 0..9, $work = Sprite-Nummer 0 .. SPRITE_MAX - 1 (32)
out: Carry = gültig; SpriteW/SpriteH wachsen mit; Zeile 0 beginnt ein neues Sprite
```

### `ConsoleGfx.BuildFrame(_, keep base, keep temp, keep work, keep value, item, keep admin)`

*asm-Methode*

```text
Wie BuildSprite, aber für Bild $value (0 .. 4) des Sprites $work. Zeile 0 beginnt ein neues Bild.
prepare $base@Row, $temp@Line, $work@Sprite, $value@Frame
in:  $base = Zeile als Text, $temp = Zeilennummer 0..9, $work = Sprite-Nummer, $value = Bild 0..4
Das erste gebaute Bild ist sofort das aktuelle; DrawSprite zeigt immer das aktuelle Bild.
```

### `ConsoleGfx.DrawSprite(_, keep base, keep temp, keep work, admin, keep peta)`

*asm-Methode*

```text
Zeichnet ein Sprite (ohne altes zu löschen). Teile außerhalb des Feldes werden abgeschnitten.
prepare $base@Sprite, $temp@X, $work@Y
in: $base = Nummer, $temp = x, $work = y (auch negativ)   out: Carry = gültige Nummer
```

### `ConsoleGfx.ClearSprite(_, keep base, admin, keep peta)`

*asm-Methode*

```text
Löscht ein gezeichnetes Sprite. prepare $base@Sprite
in: $base = Nummer   out: Carry = es war gezeichnet
```

### `ConsoleGfx.MoveSprite(_, keep base, keep temp, keep work, admin, keep peta)`

*asm-Methode*

```text
Bewegt ein gezeichnetes Sprite um ($temp, $work). Das ganze Sprite muss im Feld bleiben.
prepare $base@Sprite, $temp@Dx, $work@Dy
in: $base = Nummer, $temp = dx, $work = dy   out: Carry = bewegt, kein Carry = blockiert
```

### `ConsoleGfx.PlaceSprite(_, keep base, keep temp)`

*asm-Methode*

```text
Setzt ein Sprite an einen Anker (TOP_LEFT ... BOTTOM_RIGHT) und zeichnet es.
prepare $base@Sprite, $temp@Anchor
in: $base = Sprite-Nummer, $temp = Anker (z.B. 9 = BOTTOM_CENTER)   out: Carry = gezeichnet
```

### `ConsoleGfx.SetFrame(_, keep base, keep temp, admin, keep peta)`

*asm-Methode*

```text
Schaltet auf Bild $temp (0 .. Anzahl gebauter Bilder - 1) des Sprites $base. Ist das Sprite gezeichnet,
wird das alte Bild gelöscht und das neue an derselben Stelle gezeichnet (ein write).
prepare $base@Sprite, $temp@Frame
in: $base = Sprite-Nummer, $temp = Bild   out: Carry = gültig
```

### `ConsoleGfx.NextFrame(_, keep base, item)`

*asm-Methode*

```text
Schaltet auf das nächste Bild im Zyklus (am Ende wieder das erste). Zyklus = alle gebauten Bilder,
solange SetCycle nichts anderes sagt.
prepare $base@Sprite
in: $base = Sprite-Nummer   out: Carry = gültig
```

### `ConsoleGfx.SetCycle(_, keep base, keep temp, keep work)`

*asm-Methode*

```text
Legt den Zyklus für NextFrame fest: $temp = erstes Bild, $work = Anzahl (0 = alle gebauten Bilder).
Beispiel: Bild 0 = Stehen, Bilder 1..4 = Gehen -> SetCycle(id, 1, 4).
prepare $base@Sprite, $temp@First, $work@Count
in: $base = Sprite-Nummer   out: Carry = gültig
```

### `ConsoleGfx.MoveAnim(_, keep base, keep temp, keep work)`

*asm-Methode*

```text
MoveSprite und bei gelungener Bewegung gleich das nächste Bild: ein Schritt = eine Figurphase.
prepare $base@Sprite, $temp@Dx, $work@Dy
in: $base = Nummer, $temp = dx, $work = dy   out: Carry = bewegt
```

## Kollision

Prüft, ob sich Sprites berühren (Rahmen der Sprites; aneinanderliegende Kanten und Überlappung zählen). Nur gezeichnete Sprites (`DrawSprite`) werden verglichen. Das Ergebnis steht in `consoleGfxPub64.Contact` als Bits `HIT_LEFT` 1, `HIT_RIGHT` 2, `HIT_TOP` 4, `HIT_BOTTOM` 8. Bei Überlappung zählt die Seite mit der geringsten Eindringtiefe; Ecken setzen zwei Bits. `consoleGfxPub64.HitSprite` = Nummer des getroffenen Sprites (bei `CollideAny` das erste, -1 = keins).

### `ConsoleGfx.Collide(_, keep base, keep temp)`

*asm-Methode*

```text
Zwei Sprites.  prepare $base@SpriteA, $temp@SpriteB
in: $base = Sprite A, $temp = Sprite B   out: Carry = Kontakt
```

### `ConsoleGfx.CollideAny(_, keep base)`

*asm-Methode*

```text
Ein Sprite gegen alle anderen.  prepare $base@Sprite
in: $base = Sprite A   out: Carry = Kontakt
```

### `ConsoleGfx.CollideWall(_, keep base)`

*asm-Methode*

```text
Ein Sprite gegen den Feldrand.  prepare $base@Sprite
in: $base = Sprite A   out: Carry = Kontakt
```

## Bildpuffer

Mit `BufferOn` sammeln alle Zeichenaufrufe (Clear, SetCursor, SetPoint, MovePoint, ClearPoint, Sprites, CursorOn/Off) ihre Ausgabe in einem Puffer von `OUT_MAX` Bytes. `Present` schreibt alles mit einem Aufruf: kein Flackern, ein Syscall je Bild statt einer je Punkt. Ohne `BufferOn` (Standard) wird sofort geschrieben. `Sleep` und `RawOff` schreiben einen vollen Puffer zuerst. Ist der Puffer voll, wird er vor dem Anhängen geschrieben. Am Programmende `Present` oder `BufferOff` nicht vergessen.

### `ConsoleGfx.BufferOn(_)` / `ConsoleGfx.Present(_)` / `ConsoleGfx.BufferOff(_)`

*asm-Methoden*

```text
BufferOn:  ab jetzt sammeln.
Present:   schreibt das Gesammelte (im Schattenbetrieb die Änderungen des Schattenpuffers).
BufferOff: Present, danach wieder Sofort-Schreiben.
verändert: rax, rcx, rdx, rsi, rdi, r11
```

## Verfolgung und Schattenpuffer

`GetPoint` und `Collide` brauchen ein geführtes Bild (Frame).

### `ConsoleGfx.TrackOn(_)` / `ConsoleGfx.TrackOff(_)`

*asm-Methoden*

```text
Verfolgung ein/aus: der Frame wird geführt, die Ausgabe läuft normal weiter.
```

### `ConsoleGfx.ShadowOn(_, keep admin)`

*asm-Methode*

```text
Schattenpuffer ein: ab jetzt wird nur noch im Frame gezeichnet, Present gibt nur die Änderungen aus
(vergleicht das gewünschte Bild mit dem, was das Terminal zeigt). Gut für Spiele mit viel Bewegung.
```

### `ConsoleGfx.ShadowOff(_)`

*asm-Methode*

```text
Zurück zum Sofort-Schreiben (Änderungen werden vorher ausgegeben); Track bleibt an.
```

## Spiele-Helfer

### `ConsoleGfx.Rand(_, keep base, keep temp)`

*asm-Methode*

```text
Zufallszahl von $base bis $temp (beide eingeschlossen, rdrand), Ergebnis in _. Ist $temp < $base, kommt $base heraus.
prepare $base@Min, $temp@Max
```

### Statuszeile: `StatusBegin`, `StatusText`, `StatusInt`

*asm-Methoden:* `StatusBegin(_, item, admin)`, `StatusText(_, keep base, item)`, `StatusInt(_, keep base, item, admin)`

```text
Die Zeile unter dem Feld (Zeile Height + 1).
StatusBegin: Cursor in die Zeile, Zeile leeren, Standardfarben.
StatusText:  hängt einen Text (mit 0 abgeschlossen) an. in: $base = Zeiger auf den Text
StatusInt:   hängt eine Zahl (auch negativ) an.         in: $base = Zahl
Geht auch im Schatten- und Pufferbetrieb und wird nicht in den Frame geschrieben.
```

### `ConsoleGfx.Banner(_, keep base, item, admin)`

*asm-Methode*

```text
Ein Text in der Mitte des Feldes: Leiste (weiß, fett auf Rot) auf halber Höhe, waagerecht zentriert.
prepare $base@Text   in: $base = Zeiger auf den Text (mit 0 abgeschlossen)
Wird nicht mitgeschrieben; im Schattenbetrieb wird der Schatten ungültig, so dass das nächste Present das Bild wiederherstellt.
```

## Beispiel

```
import <Basic.ibyt>
import <ConsoleGfx.ibyt>

Start{
    call ConsoleGfx.UpdateSize(=)           // Width/Height in Punkten (1 Punkt = 2 Spalten x 1 Zeile)
    call ConsoleGfx.Clear(=)
    call ConsoleGfx.CursorOff(=)
    call ConsoleGfx.BufferOn(_)

    // Rechteck 10 x 5 Punkte in Rot, bei x = 3, y = 2
    $base@Color: ConsoleGfx.Color.Red
    prepare $base@Color
    call ConsoleGfx.SetPointColor(keep base)
    $base@X: 3
    $temp@Y: 2
    $work@Width: 10
    $value@Height: 5
    prepare $base@X, $temp@Y, $work@Width, $value@Height
    call ConsoleGfx.FillRect(_, keep base, keep temp, keep work, keep value, keep peta)

    call ConsoleGfx.Present(_)                           // alles mit einem Aufruf ausgeben
    $base@Milliseconds: 1000
    prepare $base@Milliseconds
    call ConsoleGfx.Sleep(=)

    call ConsoleGfx.CursorOn(=)
    call ConsoleGfx.Clear(=)
    call ConsoleGfx.BufferOff(_)
}
```
