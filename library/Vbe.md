# Vbe

**Grafikmodus der Grafikkarte einstellen (VESA BIOS Extensions; nur mit ibyt_bare und ibyt_app).**

## Einbinden

```
import <Vbe.ibyt>
```

Aufruf: `call Vbe.Methode(...)` (Registerlisten und Wirkung stehen bei den Methoden unten).

## Überblick

```text
Aufgabe:    Modi auflisten, einen Modus mit linearem Bildspeicher (Framebuffer) suchen und einschalten, zurueck in den
            Textmodus. Gezeichnet wird danach mit der Bibliothek Gfx (oder selbst: Pixel = Adresse Frame + y * Pitch + x * 4).
Verfahren:  Das BIOS der Grafikkarte kennt die Modi, aber nur im 16-Bit-Modus. Vbe ruft es ueber Bios (INT 10h, AX=4F00h bis 4F02h)
            auf. Der Bildspeicher liegt meist oberhalb von 1 GiB (zum Beispiel 0xFD000000); damit er erreichbar ist, muss
            Paging.MapAll aufgerufen sein (Gfx.Open macht das selbst).
Benutzen:   call Vbe.Detect()                      → Carry = 1: VBE da, $counter = Version (0x0200 = 2.0, 0x0300 = 3.0)
            prepare $base: Nr call Vbe.ListMode()          → Carry = 1: $counter = Modusnummer Nr (0-basiert). Carry = 0: Liste zu Ende
            prepare $base: Modus call Vbe.ModeInfo()       → Carry = 1: Grafikmodus mit linearem Bildspeicher; $counter = Breite,
                                                     $value = Hoehe, $unit = Bits je Pixel. Carry = 0: kein solcher Modus
            prepare $base: Breite, $work: Hoehe, $temp: Bits call Vbe.FindMode()
                                                   → Carry = 1: $counter = Modusnummer; 0: es gibt keinen solchen Modus
            prepare $base: Modus call Vbe.SetMode()        → Carry = 1: Modus ist an. Danach liefern Frame, Pitch, Width, Height, Bpp, Shifts
            call Vbe.Frame()                       → $counter = Adresse des Bildspeichers
            call Vbe.Pitch()  /  Width()  /  Height()  /  Bpp()      → $counter
            call Vbe.Shifts()                      → $counter = Bitposition Rot, $value = Gruen, $unit = Blau
            call Vbe.Font()                        → $counter = Adresse des BIOS-Zeichensatzes 8x16 (256 * 16 Byte), 0 = keiner
            call Vbe.TextMode()                    → zurueck in den Textmodus 80x25 (loescht den Bildschirm)
Hinweise:   Ein Programm muss vor seinem Ende Vbe.TextMode aufrufen, sonst bleibt der Bildschirm im Grafikmodus und die
            Endemeldung ist nicht zu sehen. Moderne Rechner mit UEFI ohne BIOS-Kompatibilitaet (CSM) haben kein VBE.
            Vbe benutzt die ersten 1024 Byte des Austauschpuffers von Bios (0x70000): Antwortblock 0x70000, Modusinfo
            0x70200, Kopie der Modusliste 0x70400. Ein Modus gilt nur mit Bit 0 (unterstuetzt), Bit 4 (Grafik), Bit 7 (linearer
            Bildspeicher) und bei mehr als 8 Bit je Pixel mit dem Speichermodell "Direktfarbe" als brauchbar.
```

## Methoden

### `Vbe.Detect`

*asm-Methode*

```text
Detect: fragt die Grafikkarte nach VBE → Carry = 1: da, $counter (r12) = Version. Kopiert die Modusliste nach 0x70400.
```

### `Vbe.ListMode`

*asm-Methode*

```text
ListMode: $base = Nr (0-basiert) → Carry = 1: $counter (r12) = Modusnummer. Carry = 0: Liste zu Ende (oder Detect fehlt).
Verändert: rax, r12.
```

### `Vbe.ModeInfo`

*asm-Methode*

```text
ModeInfo: $base = Modus → Carry = 1: brauchbarer Grafikmodus; $counter (r12) = Breite, $value (r8) = Hoehe, $unit (r9) = Bits
je Pixel. Carry = 0: nicht brauchbar. Danach steht die Modusinfo bei 0x70200. Verändert: rax, rcx, rdx, rsi, rdi, r11, r8, r9, r12.
```

### `Vbe.FindMode`

*asm-Methode*

```text
FindMode: $base = Breite, $work = Hoehe, $temp = Bits je Pixel → Carry = 1: $counter (r12) = Modusnummer.
Carry = 0: kein Modus mit genau diesen Werten (nach Detect). Verändert: rax, rcx, rdx, rsi, rdi, r11, r8, r9, r12.
```

### `Vbe.SetMode`

*asm-Methode*

```text
SetMode: $base = Modus → schaltet den Modus mit linearem Bildspeicher ein. Carry = 1: an, die Angaben stehen bereit (Frame, Pitch,
Width, Height, Bpp, Shifts). Carry = 0: nicht brauchbar oder von der Karte abgelehnt; der Bildschirm bleibt im alten Modus.
Verändert: rax, rcx, rdx, rsi, rdi, r11, r8, r9, r12.
```

### `Vbe.TextMode`

*asm-Methode*

```text
TextMode: zurueck in den Textmodus 80x25 (BIOS-Modus 3). Der Bildschirm wird geloescht. Verändert: rax, rcx, rdx, rsi, rdi, r11.
```

### `Vbe.Font`

*asm-Methode*

```text
Font: fragt das BIOS nach dem eingebauten Zeichensatz 8x16 → $counter (r12) = Adresse der 256 Zeichen zu je 16 Byte (ein Byte je
Zeile, Bit 7 = linkes Pixel), 0 wenn das BIOS ihn nicht liefert. Die Tabelle liegt im ROM unter 1 MiB. Verändert: rax, rcx, rdx, rsi, rdi, r11, r12.
```

### `Vbe.Frame`

*asm-Methode*

```text
Frame: → $counter (r12) = Adresse des Bildspeichers (0: kein Grafikmodus). Verändert: nur r12.
```

### `Vbe.Pitch`

*asm-Methode*

```text
Pitch: → $counter (r12) = Bytes je Bildzeile. Verändert: nur r12.
```

### `Vbe.Width`

*asm-Methode*

```text
Width: → $counter (r12) = Breite in Pixel. Verändert: nur r12.
```

### `Vbe.Height`

*asm-Methode*

```text
Height: → $counter (r12) = Hoehe in Pixel. Verändert: nur r12.
```

### `Vbe.Bpp`

*asm-Methode*

```text
Bpp: → $counter (r12) = Bits je Pixel. Verändert: nur r12.
```

### `Vbe.Shifts`

*asm-Methode*

```text
Shifts: → $counter (r12) = Bitposition von Rot, $value (r8) = Gruen, $unit (r9) = Blau im Pixel. Verändert: r8, r9, r12.
```

