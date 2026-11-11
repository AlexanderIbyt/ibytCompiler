# Gfx

**Zeichnen im Grafikmodus: Pixel, Rechtecke, Linien, Text (nur mit ibyt_bare und ibyt_app; 32 Bit je Pixel).**

## Einbinden

```
import <Gfx.ibyt>
```

Aufruf: `call Gfx.Methode(...)` (Registerlisten und Wirkung stehen bei den Methoden unten).

## Überblick

```text
Aufgabe:    Ein Programm schaltet selbst in den Grafikmodus und zeichnet auf den Bildschirm. ibytBMS bleibt im Textmodus; Gfx
            ist fuer Programme, die Grafik wollen (Spiele, Diagramme, ein Desktop). Ein Pixel ist ein 32-Bit-Wert im Bildspeicher.
Verfahren:  Open sucht mit Vbe einen Modus (Breite x Hoehe x 32), schaltet ihn ein und sorgt mit Paging.MapAll dafuer, dass der
            Bildspeicher (meist oberhalb von 1 GiB) erreichbar ist. Gezeichnet wird direkt in den Bildspeicher. Der Zeichensatz
            8x16 kommt aus dem BIOS (Vbe.Font). Alles wird an den Bildschirmrand angepasst (clipping): Koordinaten ausserhalb
            schaden nicht. Koordinaten sind vorzeichenbehaftet (links oben = 0, 0).
Benutzen:   prepare $base: 1024, $work: 768, $temp: 0x800000 call Gfx.Open()      → Carry = 1: Grafikmodus an.
                                 Carry = 0: es gibt den Modus nicht (Programm bleibt im Textmodus; andere Groesse probieren).
                                 $temp = Platz fuer Seitentabellen (4096-ausgerichtet, 4096 Byte je GiB frei), siehe Paging.MapAll.
                                 Hat das Programm schon Paging.MapAll aufgerufen, wird der Platz nicht gebraucht.
            prepare $base: 0xRRGGBB call Gfx.Color()                  aktuelle Zeichenfarbe (Rot, Gruen, Blau je 0..255)
            prepare $base: x, $work: y call Gfx.Pixel()            ein Pixel
            prepare $base: x, $work: y, $temp: Breite, $value: Hoehe call Gfx.Fill()      gefuelltes Rechteck
            prepare $base: x0, $work: y0, $temp: x1, $value: y1 call Gfx.Line()      Linie von (x0,y0) nach (x1,y1)
            prepare $base: x, $work: y, $value: Zeichen call Gfx.Char()   ein Zeichen (8x16)
            prepare $base: x, $work: y, $pTemp: Text call Gfx.Text()    Text, 0-terminiert; Zeilenumbruch bei Zeichen 10
            call Gfx.Clear()                                  ganzen Bildschirm mit der Farbe fuellen
            prepare $base: 0xRRGGBB call Gfx.Rgb()                    → $counter = Pixelwert (ohne Farbe zu setzen)
            prepare $base: Pixelwert call Gfx.ColorRaw()              Farbe als fertigen Pixelwert setzen
            call Gfx.Close()                                  zurueck in den Textmodus (vor dem Programmende aufrufen!)
Hinweise:   Breite, Hoehe, Frame, Pitch fragt man bei Vbe ab. Der Bildspeicher ist ungepuffert gemappt: grosse Flaechen
            zu fuellen dauert auf echter Hardware einige Millisekunden. Zeichensatz: Text steht auf transparentem Grund (nur
            die Buchstabenpixel werden gesetzt); wer einen Hintergrund will, fuellt vorher mit Fill. Modus 8 oder 16 Bit je Pixel
            wird nicht unterstuetzt (Open sucht 32 Bit). Die Methoden ausser Open, Close und Clear aendern nur rax, rcx, rdx, rsi,
            rdi, r11 (alle anderen Register bleiben erhalten).
```

## Methoden

### `Gfx.Init`

*asm-Methode*

```text
Init: uebernimmt den mit Vbe eingeschalteten Modus (32 Bit je Pixel). $base = Platz fuer Seitentabellen wie bei Open. Carry = 1: bereit.
Carry = 0: kein 32-Bit-Grafikmodus eingeschaltet oder der Bildspeicher ist nicht erreichbar. Verändert: rax, rcx, rdx, rsi, rdi, r11, r12.
```

### `Gfx.Open`

*Methode*

```text
Open: $base = Breite, $work = Hoehe, $temp = Platz fuer Seitentabellen → Grafikmodus an. Carry = 1: fertig (Farbe weiss).
Carry = 0: nichts geaendert oder zurueck im Textmodus. Verändert: rax, rcx, rdx, rsi, rdi, r11, r8, r9, r12.
```

### `Gfx.Close`

*asm-Methode*

```text
Close: zurueck in den Textmodus 80x25. Der Bildschirm wird geloescht. Verändert: rax, rcx, rdx, rsi, rdi, r11.
```

### `Gfx.Rgb`

*asm-Methode*

```text
Rgb: $base = 0xRRGGBB → $counter (r12) = Pixelwert fuer diesen Modus. Setzt die Farbe nicht. Verändert: rax, rcx, r12.
```

### `Gfx.Color`

*asm-Methode*

```text
Color: $base = 0xRRGGBB → aktuelle Zeichenfarbe. Verändert: rax, rcx, rdx, rsi, rdi, r11 (und r12 bleibt erhalten).
```

### `Gfx.ColorRaw`

*asm-Methode*

```text
ColorRaw: $base = fertiger Pixelwert → aktuelle Zeichenfarbe. Verändert: nichts.
```

### `Gfx.Pixel`

*asm-Methode*

```text
Pixel: $base = x, $work = y → ein Pixel in der aktuellen Farbe. Ausserhalb des Bildschirms: nichts. Verändert: rax, rdi.
```

### `Gfx.Fill`

*asm-Methode*

```text
Fill: $base = x, $work = y, $temp = Breite, $value = Hoehe → gefuelltes Rechteck in der aktuellen Farbe, am Rand abgeschnitten.
Verändert: rax, rcx, rdx, rsi, rdi, r11.
```

### `Gfx.Clear`

*asm-Methode*

```text
Clear: fuellt den ganzen Bildschirm mit der aktuellen Farbe. Verändert: rax, rcx, rdx, rsi, rdi, r11.
```

### `Gfx.Line`

*asm-Methode*

```text
Line: $base = x0, $work = y0, $temp = x1, $value = y1 → Linie (Bresenham) in der aktuellen Farbe, am Rand abgeschnitten.
Verändert: rax, rcx, rdx, rsi, rdi, r11.
```

### `Gfx.Char`

*asm-Methode*

```text
Char: $base = x, $work = y, $value = Zeichen (0..255) → ein Zeichen 8x16 in der aktuellen Farbe (nur die Buchstabenpixel).
Verändert: rax, rcx, rdx, rsi, rdi, r11.
```

### `Gfx.Text`

*asm-Methode*

```text
Text: $base = x, $work = y, $pTemp = Text (0-terminiert) → Text in der aktuellen Farbe, 8 Pixel je Zeichen, 16 Pixel je Zeile.
Zeichen 10 beginnt eine neue Zeile bei x. Verändert: rax, rcx, rdx, rsi, rdi, r11.
```

