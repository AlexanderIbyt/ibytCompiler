# Console

**das Standardmodul für Text im Terminal (Linux): Bildschirm löschen, Cursor setzen, Farben, Zeilen einlesen, einzelne Tasten ohne Warten.**

## Einbinden

```
import <Console.ibyt>
```

Aufruf: `call Console.Methode(...)` (Registerlisten und Wirkung stehen bei den Methoden unten).

## Überblick

```text
Für Spiele mit Punktgrafik und Sprites gibt es ConsoleGfx. Was beide brauchen, steht in beiden (Kopien mit eigenem Zustand):
RawOn und RawOff immer aus demselben Modul aufrufen.
```

## Methoden

### `Console.Clear(base)`

*Methode*

```text
Löscht den gesamten Bildschirm und setzt den Cursor oben links.
```

### `Console.SetCursor(base, solid temp, work, index, slot)`

*Methode*

*(kein Kommentar im Quelltext)*

### `Console.Sleep`

*asm-Methode*

```text
in: r14 = Millisekunden
```

### `Console.RawOn`

*asm-Methode*

```text
Terminal auf "sofort, ohne Echo, ohne Warten" stellen.
out: Carry = 1 ok, Carry = 0 (stdin ist kein Terminal)
verändert: rax, rcx, rdx, rsi, rdi, r11
```

### `Console.RawOff`

*asm-Methode*

```text
Terminal wiederherstellen. IMMER am Programmende aufrufen!
verändert: rax, rcx, rdx, rsi, rdi, r11
```

### `Console.GetKey`

*asm-Methode*

```text
Eine Taste holen, wartet nicht.
out: Carry = 1 -> Taste in r14 ($base), Carry = 0 -> keine Taste
     Zeichen = ASCII-Wert, Pfeile: 128 hoch, 129 runter, 130 rechts, 131 links
verändert: rax, rcx, rdx, rsi, rdi, r11, r14
```

### `Console.ReadLine(focus base, focus counter)`

*asm-Methode*

```text
Liest genau EINE Zeile von der Standardeingabe (Tastatur oder Pipe). Was dahinter schon gelesen wurde,
bleibt im Puffer fuer den naechsten Aufruf (so gehen auch zwei Zeilen hintereinander aus einer Pipe).
out: $pBase = Text (nullterminiert, ohne Enter und ohne CR), $counter = Laenge
Carry = Zeile gelesen; kein Carry = Ende der Eingabe (Strg+D) oder Fehler
Eine Zeile ohne Zeilenende am Dateiende zaehlt als Zeile. Laenger als 255 Zeichen: wird in 255er-Stuecke geteilt.
```

### `Console.CursorOff`

*asm-Methode*

*(kein Kommentar im Quelltext)*

### `Console.CursorOn`

*asm-Methode*

*(kein Kommentar im Quelltext)*

### `Console.UpdateSize`

*asm-Methode*

```text
UpdateSize: liest die Größe des Terminals nach Columns und Rows.
out: carry = 1 ok, carry = 0 (kein Terminal): die Werte bleiben auf 80 x 24
```

### `Console.NumberToCharMini(base, counter)`

*asm-Methode*  ·  Vorbereitung: `prepare rax`

```text
rax = Zahl/Input, $counter = Länge
Macht aus der Zahl 100 einen String 1 0 0 also 3 Zeichen
$þBase Pointer auf String
```

### `Console.SetForeground(solid base)`

*asm-Methode*

```text
SetForeground: stellt die Schriftfarbe ein. $base = Farbe 0..255 (zum Beispiel Color.Red)
```

### `Console.SetBackground(solid base)`

*asm-Methode*

```text
SetBackground: stellt die Hintergrundfarbe ein. $base = Farbe 0..255
```

### `Console.ResetColor`

*asm-Methode*

```text
ResetColor: Standardfarben des Terminals wieder herstellen
```

### `Console.AddBuf`

*asm-Methode*

```text
Gepufferte Ausgabe: sammelt Text im Puffer (8192 Byte), statt sofort zu schreiben (wie IO.AddBuf).
in: r14 ($pBase) = Zeiger auf Text (nullterminiert). r14 bleibt erhalten.
verändert: rax, rcx, rdx, rsi, rdi, r11
Ist der Puffer voll, wird er von selbst geschrieben; auch Texte über 8192 Byte gehen.
```

### `Console.AddBufInt`

*asm-Methode*

```text
Hängt eine Zahl (int64, mit Vorzeichen) als Dezimalzahl an den Puffer.
in: r14 ($base) = Zahl. r14 bleibt erhalten.
verändert: rax, rcx, rdx, rsi, rdi, r9, r11
```

### `Console.AddBufChar`

*asm-Methode*

```text
Hängt ein Zeichen an den Puffer.
in: r14b ($base) = Zeichen. r14 bleibt erhalten.
verändert: rax, rcx, rdx, rsi, rdi, r11
```

### `Console.SetBuf`

*asm-Methode*

```text
Schreibt den gesammelten Text auf den Bildschirm (stdout) mit einem Syscall und leert den Puffer. Ohne Inhalt passiert nichts.
verändert: rax, rcx, rdx, rsi, rdi, r11
```

#### Regeln für die gepufferte Ausgabe

```text
- Alle anderen Ausgaben von Console (Clear, SetCursor, CursorOn/Off, Farben) und Sleep, GetKey, ReadLine leeren den Puffer vorher
  selbst: die Reihenfolge stimmt, und ein Prompt ist sichtbar, bevor ReadLine wartet.
- Basic.Print, Basic.PrintInt usw. schreiben dagegen sofort und erscheinen VOR noch nicht geleertem Pufferinhalt.
  Bei gemischter Nutzung vorher Console.SetBuf aufrufen.
- Am Programmende immer Console.SetBuf aufrufen, sonst geht der Rest im Puffer verloren.
- Beispiel (Ausgabe eines Bildes mit vielen kleinen Teilen, ein Syscall statt hunderte):
      prepare $pBase: "Wert: " call Console.AddBuf()
      prepare $base: $index call Console.AddBufInt()
      prepare $base: 10 call Console.AddBufChar()
      call Console.SetBuf()
- ConsoleGfx hat seinen eigenen Zustand und diese Methoden (noch) nicht.
```
