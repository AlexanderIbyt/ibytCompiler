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
Benutzen:   prepare $base: 1024, $work: 768, $temp: 0x800000 call Gfx.Open(base, temp, keep work, counter, keep value, keep unit, item, admin)      → Carry = 1: Grafikmodus an.
                                 Carry = 0: es gibt den Modus nicht (Programm bleibt im Textmodus; andere Groesse probieren).
                                 $temp = Platz fuer Seitentabellen (4096-ausgerichtet, 4096 Byte je GiB frei), siehe Paging.MapAll.
                                 Hat das Programm schon Paging.MapAll aufgerufen, wird der Platz nicht gebraucht.
            prepare $base: 0xRRGGBB call Gfx.Color(keep counter)                  aktuelle Zeichenfarbe (Rot, Gruen, Blau je 0..255)
            prepare $base: x, $work: y call Gfx.Pixel(keep base, keep work, admin)            ein Pixel
            prepare $base: x, $work: y, $temp: Breite, $value: Hoehe call Gfx.Fill(keep base, keep work, keep temp, keep value, keep unit, keep counter, item, admin)      gefuelltes Rechteck
            prepare $base: x0, $work: y0, $temp: x1, $value: y1 call Gfx.Line(keep base, keep work, keep temp, keep value, keep unit, keep counter, item, admin)      Linie von (x0,y0) nach (x1,y1)
            prepare $base: x, $work: y, $value: Zeichen call Gfx.Char(keep base, keep work, keep value, keep unit, item, admin)   ein Zeichen (8x16)
            prepare $base: x, $work: y, $pTemp: Text call Gfx.Text(keep base, keep work, keep temp, keep value, keep unit)    Text, 0-terminiert; Zeilenumbruch bei Zeichen 10
            call Gfx.Clear(keep base, keep work, keep temp, keep value)                                  ganzen Bildschirm mit der Farbe fuellen
            prepare $base: 0xRRGGBB call Gfx.Rgb(keep base, focus counter)                    → $counter = Pixelwert (ohne Farbe zu setzen)
            prepare $base: Pixelwert call Gfx.ColorRaw(keep base)              Farbe als fertigen Pixelwert setzen
            call Gfx.Close(_)                                  zurueck in den Textmodus (vor dem Programmende aufrufen!)
Hinweise:   Breite, Hoehe, Frame, Pitch fragt man bei Vbe ab. Der Bildspeicher ist ungepuffert gemappt: grosse Flaechen
            zu fuellen dauert auf echter Hardware einige Millisekunden. Zeichensatz: Text steht auf transparentem Grund (nur
            die Buchstabenpixel werden gesetzt); wer einen Hintergrund will, fuellt vorher mit Fill. Modus 8 oder 16 Bit je Pixel
            wird nicht unterstuetzt (Open sucht 32 Bit). Die Methoden ausser Open, Close und Clear aendern nur rax, rcx, rdx, rsi,
            rdi, r11 (alle anderen Register bleiben erhalten).
```

## Methoden

### `Gfx.Init(keep base, keep counter)`

*asm-Methode*

```text
Init: uebernimmt den mit Vbe eingeschalteten Modus (32 Bit je Pixel). $base = Platz fuer Seitentabellen wie bei Open. Carry = 1: bereit.
Carry = 0: kein 32-Bit-Grafikmodus eingeschaltet oder der Bildspeicher ist nicht erreichbar. Verändert: rax, rcx, rdx, rsi, rdi, r11, r12.
```

### `Gfx.Open(base, temp, keep work, counter, keep value, keep unit, item, admin)`

*Methode*

```text
Open: $base = Breite, $work = Hoehe, $temp = Platz fuer Seitentabellen → Grafikmodus an. Carry = 1: fertig (Farbe weiss).
Carry = 0: nichts geaendert oder zurueck im Textmodus. Verändert: rax, rcx, rdx, rsi, rdi, r11, r8, r9, r12.
```

### `Gfx.Close(_)`

*asm-Methode*

```text
Close: zurueck in den Textmodus 80x25. Der Bildschirm wird geloescht. Verändert: rax, rcx, rdx, rsi, rdi, r11.
```

### `Gfx.Rgb(keep base, focus counter)`

*asm-Methode*

```text
Rgb: $base = 0xRRGGBB → $counter (r12) = Pixelwert fuer diesen Modus. Setzt die Farbe nicht. Verändert: rax, rcx, r12.
```

### `Gfx.Color(keep counter)`

*asm-Methode*

```text
Color: $base = 0xRRGGBB → aktuelle Zeichenfarbe. Verändert: rax, rcx, rdx, rsi, rdi, r11 (und r12 bleibt erhalten).
```

### `Gfx.ColorRaw(keep base)`

*asm-Methode*

```text
ColorRaw: $base = fertiger Pixelwert → aktuelle Zeichenfarbe. Verändert: nichts.
```

### `Gfx.Pixel(keep base, keep work, admin)`

*asm-Methode*

```text
Pixel: $base = x, $work = y → ein Pixel in der aktuellen Farbe. Ausserhalb des Bildschirms: nichts. Verändert: rax, rdi.
```

### `Gfx.Fill(keep base, keep work, keep temp, keep value, keep unit, keep counter, item, admin)`

*asm-Methode*

```text
Fill: $base = x, $work = y, $temp = Breite, $value = Hoehe → gefuelltes Rechteck in der aktuellen Farbe, am Rand abgeschnitten.
Verändert: rax, rcx, rdx, rsi, rdi, r11.
```

### `Gfx.Clear(keep base, keep work, keep temp, keep value)`

*asm-Methode*

```text
Clear: fuellt den ganzen Bildschirm mit der aktuellen Farbe. Verändert: rax, rcx, rdx, rsi, rdi, r11.
```

### `Gfx.Line(keep base, keep work, keep temp, keep value, keep unit, keep counter, item, admin)`

*asm-Methode*

```text
Line: $base = x0, $work = y0, $temp = x1, $value = y1 → Linie (Bresenham) in der aktuellen Farbe, am Rand abgeschnitten.
Verändert: rax, rcx, rdx, rsi, rdi, r11.
```

### `Gfx.Char(keep base, keep work, keep value, keep unit, item, admin)`

*asm-Methode*

```text
Char: $base = x, $work = y, $value = Zeichen (0..255) → ein Zeichen 8x16 in der aktuellen Farbe (nur die Buchstabenpixel).
Verändert: rax, rcx, rdx, rsi, rdi, r11.
```

### `Gfx.Text(keep base, keep work, keep temp, keep value, keep unit)`

*asm-Methode*

```text
Text: $base = x, $work = y, $pTemp = Text (0-terminiert) → Text in der aktuellen Farbe, 8 Pixel je Zeichen, 16 Pixel je Zeile.
Zeichen 10 beginnt eine neue Zeile bei x. Verändert: rax, rcx, rdx, rsi, rdi, r11.
```

## Weitere Methoden

### `Gfx.TextScale(keep base)`

*asm-Methode*  ·  Vorbereitung: `prepare $base@Scale`

```text
TextScale: $base = Vergroesserung 1..16 (Char und Text zeichnen jedes Pixel des Zeichensatzes als Quadrat). Verändert: nichts.
```

### `Gfx.TextBack(keep counter)`

*asm-Methode*  ·  Vorbereitung: `prepare $base@Rgb`

```text
TextBack: $base = 0xRRGGBB → Hintergrundfarbe der Zeichen (Char, Text, Number). Mit TextBackOff wieder durchsichtig.
Verändert: rax, rcx, rdx, rsi, rdi, r11 (und r12 bleibt erhalten).
```

### `Gfx.TextBackOff(_)`

*asm-Methode*

```text
TextBackOff: Zeichen stehen wieder auf durchsichtigem Grund. Verändert: nichts.
```

### `Gfx.Number(keep base, keep work, keep value, keep unit, keep admin)`

*asm-Methode*  ·  Vorbereitung: `prepare $base@X, $work@Y, $value@Number`

```text
Number: $base = x, $work = y, $value = Zahl (vorzeichenbehaftet) → Dezimalzahl als Text, wie Text. Verändert: rax, rcx, rdx, rsi, rdi, r11.
```

### `Gfx.BackSize(focus counter)`

*asm-Methode*

```text
BackSize: $counter = Bytes, die ein Rueckpuffer braucht (Breite * Hoehe * 4). Verändert: nichts weiter.
```

### `Gfx.BackOn(keep base)`

*asm-Methode*  ·  Vorbereitung: `prepare $base@Buffer`

```text
BackOn: $base = Adresse eines Puffers mit BackSize Bytes (im abgebildeten Speicher, frei). Ab jetzt zeichnen alle Methoden dorthin,
der Bildschirm aendert sich erst mit Present. Carry = 1: ok, Carry = 0: kein Grafikmodus offen. Verändert: rax.
```

### `Gfx.BackOff(_)`

*asm-Methode*

```text
BackOff: zeichnet wieder direkt auf den Bildschirm. Verändert: rax.
```

### `Gfx.Present(_, item, admin)`

*asm-Methode*

```text
Present: kopiert den Rueckpuffer auf den Bildschirm. Carry = 0, wenn kein Rueckpuffer an ist. Verändert: rax, rcx, rdx, rsi, rdi, r11.
```

### `Gfx.GetPixel(keep base, keep work, focus counter, admin)`

*asm-Methode*  ·  Vorbereitung: `prepare $base@X, $work@Y`

```text
GetPixel: $base = x, $work = y → $counter = Pixelwert (0 ausserhalb). Verändert: rax, rdi.
```

### `Gfx.Rect(keep base, keep work, keep temp, keep value, keep unit, keep counter)`

*asm-Methode*  ·  Vorbereitung: `prepare $base@X, $work@Y, $temp@Width, $value@Height`

```text
Rect: $base = x, $work = y, $temp = Breite, $value = Hoehe → Rahmen (1 Pixel) in der aktuellen Farbe. Verändert: rax, rcx, rdx, rsi, rdi, r11.
```

### `Gfx.Circle(keep base, keep work, keep temp, keep value, keep unit, keep counter)`

*asm-Methode*  ·  Vorbereitung: `prepare $base@X, $work@Y, $temp@Radius`

```text
Circle: $base = Mittelpunkt x, $work = y, $temp = Radius → Kreislinie (Mittelpunkt-Verfahren). Verändert: rax, rcx, rdx, rsi, rdi, r11.
```

### `Gfx.Disc(keep base, keep work, keep temp, keep value, keep unit, keep counter)`

*asm-Methode*  ·  Vorbereitung: `prepare $base@X, $work@Y, $temp@Radius`

```text
Disc: wie Circle, aber gefuellter Kreis. Verändert: rax, rcx, rdx, rsi, rdi, r11.
```

### `Gfx.TriFill(keep base, keep work, keep temp, keep value, keep unit, keep counter, item, admin)`

*asm-Methode*  ·  Vorbereitung: `prepare $base@X0, $work@Y0, $temp@X1, $value@Y1, $unit@X2, $counter@Y2`

```text
TriFill: $base = x0, $work = y0, $temp = x1, $value = y1, $unit = x2, $counter = y2 → gefuelltes Dreieck. Verändert: rax, rcx, rdx, rsi, rdi, r11.
```

### `Gfx.Key(keep base)`

*asm-Methode*  ·  Vorbereitung: `prepare $base@Rgb`

```text
Key: $base = 0xRRGGBB → Transparenzfarbe fuer Blit (Pixel dieser Farbe werden nicht gezeichnet). KeyOff: keine Transparenz.
Verändert: nichts.
```

### `Gfx.KeyOff(_)`

*asm-Methode*

```text

```

### `Gfx.SrcWidth(keep base)`

*asm-Methode*  ·  Vorbereitung: `prepare $base@Pixels`

```text
SrcWidth: $base = Pixel je Zeile der Bilddatei fuer Blit (0 = Breite des Ausschnitts). Fuer Ausschnitte aus einem Sprite-Blatt.
Verändert: nichts.
```

### `Gfx.Blit(keep base, keep work, keep temp, keep value, keep unit, keep item, keep admin)`

*asm-Methode*  ·  Vorbereitung: `prepare $base@X, $work@Y, $temp@Image, $value@Width, $unit@Height`

```text
Blit: $base = x, $work = y, $temp = Bild (32 Bit je Pixel als 0x00RRGGBB, Zeile fuer Zeile), $value = Breite, $unit = Hoehe
→ Bild an (x, y), am Rand abgeschnitten; Pixel in der Key-Farbe bleiben durchsichtig. Verändert: rax, rcx, rdx, rsi, rdi, r11.
```

### `Gfx.OpenBest(base, temp, work, counter, value, unit, item, admin)`

*Methode*  ·  Vorbereitung: `prepare $temp@Space`

```text
OpenBest: probiert 1024x768, dann 800x600, dann 640x480 (jeweils 32 Bit je Pixel). $temp = Platz fuer Seitentabellen wie bei Open.
Carry = 1: Grafikmodus an (Breite und Hoehe bei Vbe.Width / Vbe.Height). Carry = 0: kein Modus. Verändert wie Open.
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

Start{
    // Grafikmodus einschalten (1024x768, sonst 800x600, sonst 640x480), 0x800000 = Platz für Seitentabellen
    $temp@Space: 0x800000
    prepare $temp@Space
    call Gfx.OpenBest(base, temp, work, counter, value, unit, item, admin)
    goto_flag not_carry KeinModus

    $base@Rgb: 0x203060                              // dunkelblauer Hintergrund
    prepare $base@Rgb
    call Gfx.Color(keep counter)
    $base@X: 0
    $work@Y: 0
    $temp@Width: 2000
    $value@Height: 2000
    prepare $base@X, $work@Y, $temp@Width, $value@Height
    call Gfx.Fill(keep base, keep work, keep temp, keep value, keep unit, keep counter, item, admin)

    $base@Rgb: 0xFFD000                              // gelber Kreis
    prepare $base@Rgb
    call Gfx.Color(keep counter)
    $base@X: 200
    $work@Y: 150
    $temp@Radius: 60
    prepare $base@X, $work@Y, $temp@Radius
    call Gfx.Disc(keep base, keep work, keep temp, keep value, keep unit, keep counter)

    $base@Rgb: 0xFFFFFF                              // weißer Text
    prepare $base@Rgb
    call Gfx.Color(keep counter)
    $base@X: 40
    $work@Y: 40
    $pTemp@Text: "Hallo Grafik"
    prepare $base@X, $work@Y, $temp@Text
    call Gfx.Text(keep base, keep work, keep temp, keep value, keep unit)

    call Keyboard.Init(_, admin)                     // auf eine Taste warten
    ->Warten->
        call Keyboard.GetKey(_, focus base)
        compare ($base@Key = 0) goto_true Warten↑

    call Gfx.Close(_)
    exit

    ->KeinModus->
        $pBase@Text: "kein Grafikmodus\n"
        prepare $base@Text
        call BasicBare.Print(keep base, item)
}
```
