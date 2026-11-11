# BasicBare

**wie Basic, aber fuer ibyt_bare (kein Betriebssystem, keine Syscalls).**

## Einbinden

```
import <BasicBare.ibyt>
```

Aufruf: `call BasicBare.Methode(...)` (Registerlisten und Wirkung stehen bei den Methoden unten).

## Überblick

```text
Alle Ausgaben gehen auf den Bildschirm (VGA-Text 80x25 bei 0xB8000) und auf die serielle
Schnittstelle COM1 (Port 0x3F8, 115200 8N1). Gleiche Methodennamen wie Basic:
Out, OutLine, Print, PrintChar, PrintInt, PrintFl, PrintFlSigned. Neu: PutChar, WriteBuf, SetColor, Clear.
Der Rest (CopyByteMini, CompareByteMini, AtoI, ItoA, ...) ist unveraendert uebernommen.
Benutzen:  import <BasicBare.ibyt>   und   call BasicBare.Print()
```

## Methoden

### `BasicBare.PutChar`

*asm-Methode*

```text
r14 = Zeichen (unterstes Byte). Schreibt auf Bildschirm und COM1. r14 bleibt erhalten,
verändert: rax, rcx, rdx, rsi, rdi, r11. Steuerzeichen: 10 (Zeilenumbruch), 13, 9 (Tab), 8 (Rückschritt: Cursor ein Feld zurück und Zeichen löschen), 7 und 27 werden nicht gezeigt.
```

### `BasicBare.WriteBuf`

*asm-Methode*

```text
rsi = Zeiger, rdx = Laenge: gibt die Bytes aus (ersetzt write(1, rsi, rdx)). r14 bleibt erhalten.
```

### `BasicBare.SetColor`

*asm-Methode*

```text
$work (rbx) = Attribut: Vordergrund im unteren, Hintergrund im oberen Halbbyte (z. B. 0x1F = weiss auf blau)
```

Farbnamen: `BasicBare.Vga` (Black, Blue, Green, Cyan, Red, Magenta, Brown, LightGray, DarkGray, LightBlue, LightGreen, LightCyan,
LightRed, LightMagenta, Yellow, White = 0..15, Reihenfolge der VGA-Palette, nicht die der ANSI-Konsole `Console.Color`).

```
$work: BasicBare.Vga.Yellow                 // gelb auf schwarz
call BasicBare.SetColor(solid work)
```

### `BasicBare.Clear`

*asm-Methode*

```text
Bildschirm loeschen, Schreibposition oben links
```

### `BasicBare.ShowCursor`

*asm-Methode*

```text
Setzt den blinkenden Hardware-Cursor des Bildschirms an die Schreibposition. PutChar ruft das nicht selbst auf
(4 Portzugriffe pro Zeichen waeren Verschwendung): vor dem Warten auf eine Eingabe aufrufen.
Verändert: rax, rcx, rdx.
```

### `BasicBare.Out`

*asm-Methode*  ·  Vorbereitung: `prepare r11`

```text
r11 = Zeiger auf den 0-terminierten String, ohne Steuerzeichen-Uebersetzung (dafuer gibt es Print)
```

### `BasicBare.OutLine`

*asm-Methode*  ·  Vorbereitung: `prepare r11`

```text
r11 = Zeiger auf den 0-terminierten String (wie Out), danach wird ein Zeilenumbruch ausgegeben
Keine Steuerzeichen-Übersetzung (dafür gibt es Print)
```

### `BasicBare.Print`

*asm-Methode*

```text
$pBase muss auf einen 0-terminierten String zeigen
Escapes (\n \t \r \e \a \\ \xHH) wandelt der Compiler beim Übersetzen des Strings um; Print gibt die Bytes unverändert aus.
```

### `BasicBare.PrintChar`

*asm-Methode*

```text
$base (r14) = Zeichen (unterstes Byte). r14 bleibt erhalten, verändert: rax, rcx, rdx, rsi, rdi, r11
```

### `BasicBare.PrintInt`

*asm-Methode*

*(kein Kommentar im Quelltext)*

### `BasicBare.PrintHex`

*asm-Methode*

```text
PrintHex: schreibt $base als Hexzahl mit Vorsatz 0x, Großbuchstaben, ohne führende Nullen (0 ergibt 0x0).
Beispiel:  prepare $base: 31500 call BasicBare.PrintHex()   ergibt   0x7B0C
```

### `BasicBare.PrintHexFix`

*asm-Methode*

```text
PrintHexFix: wie PrintHex, aber mit fester Stellenzahl $work (1 bis 16), vorn mit Nullen aufgefüllt.
Zu große Werte werden vorn abgeschnitten. Beispiel:  prepare $base: 31500, $work: 8 call BasicBare.PrintHexFix()   ergibt   0x00007B0C
```

### `BasicBare.PrintFl(_, base)`

*asm-Methode*  ·  Vorbereitung: `prepare r11`

*(kein Kommentar im Quelltext)*

### `BasicBare.PrintFlSigned(_, base)`

*asm-Methode*  ·  Vorbereitung: `prepare r11`

*(kein Kommentar im Quelltext)*

### `BasicBare.CopyByteMini(base, solid temp, solid work)`

*asm-Methode*

```text
r14 = Ziel (destination), r15 = Quelle (source), rbx = Länge
```

### `BasicBare.GetByteRegion(_, base, solid temp, focus work, focus counter)`

*asm-Methode*  ·  Vorbereitung: `prepare r11 // Maximal Lesezeichen`

```text
Base Target, Temp Quelle, Counter Counts, work = Zeichen
```

### `BasicBare.GetByteRegionMulti(_, base, solid temp, solid work, solid value, focus counter)`

*asm-Methode*  ·  Vorbereitung: `prepare rcx`

*(kein Kommentar im Quelltext)*

### `BasicBare.HashStringMini`

*asm-Methode*

```text
r14 - $þBase , out $result
```

### `BasicBare.HashString`

*asm-Methode*

```text
══════════════════════════════════════════════════════
HashString — schneller Hash (h = h*31 + Byte) fuer Namen, einfach und ohne Konstantenladung
in:  r14 ($pBase) = Pointer auf den Text (0-terminiert), r8 ($value) = Startwert (Seed)
out: r8 ($value)  = Hash (64 Bit)
veraendert: rax, r11, r8
Es gibt zwei Varianten: HashString (call) und HashString_Inline (inline, ohne call/ret)
══════════════════════════════════════════════════════
```

### `BasicBare.HashString_Inline`

*asm-Codeblock*

```text
Inline-Variante von HashString:  inline Basic.HashString_Inline()
```

### `BasicBare.HashStringMini_Inline`

*asm-Codeblock*

```text
Inline-Variante von HashStringMini (ohne call/ret):  inline Basic.HashStringMini_Inline()
r14 = Pointer auf den Namen (0-terminiert), Ergebnis in rbx. Veraendert: rax, rbx, r8, r11
```

### `BasicBare.HashStringHW`

*asm-Methode*

```text
══════════════════════════════════════════════════════
$HashStringHW — Hardware-beschleunigter Hash via CRC32
$base (r14) = Pointer auf String, $work (rbx) = Länge
Ergebnis: rax
══════════════════════════════════════════════════════
```

### `BasicBare.IsDigit(solid base)`

*asm-Methode*

```text
r14, $þBase
```

### `BasicBare.AtoI(_, solid base, focus work)`

*asm-Methode*

```text
Text -> Zahl ohne Vorzeichen. Formate: 123, 3_000_000, 0xDEAD_BEEF, 0b1010_0101
Der Unterstrich ist ein Trenner und wird überlesen. Stoppt beim ersten ungültigen Zeichen.
$þBase = Text, Ergebnis in $work
```

### `BasicBare.CompareByteMini(solid base, solid temp, solid work)`

*asm-Methode*

```text
$þBase 1 solid, $þTemp 2 solid, rbx = Anzahl Vergleich Zeichen solid
```

### `BasicBare.CopyByteRegionCount(solid base, solid temp, solid value, solid work, focus counter, focus _)`

*asm-Methode*

```text
Kopiert einen byte Block in ein anderes, bis Stopzeichen. Zählt dabei darin vorkommenden Zeichen
base = Target, Temp = Source, value = Zeichen, welches gezählt werden soll, work = GesamtLänge Max
Counter = Gesamt geschriebene bytes, _ = Anzahl gefundener Zeichen
```

### `BasicBare.Random(solid base, solid temp, focus counter)`

*asm-Methode*

```text
MIN= $base, MAX= $temp
```

### `BasicBare.GetCoreID(focus base)`

*asm-Methode*

```text
Gibt den CPI-Core, wo das Program läuft
Rückgabe $base
```

### `BasicBare.FillByte(solid base, solid work, solid value, solid _)`

*asm-Methode*

```text
FillByte: füllt einen Speicherbereich mit einem Byte (rep stosb).
$pBase = Zieladresse, $work = Anzahl Bytes, $value = Füllwert (unterstes Byte)
Alle Register bleiben erhalten (rax wird über r11 gesichert, rcx/rdi sind Scratch). Richtungsflag = vorwärts.
Beispiel:  prepare $pBase: Puffer, $work: 256, $value: 0 call Basic.FillByte(solid base, solid work, solid value, solid _)
```

### `BasicBare.ItoA(_, solid base, solid value)`

*asm-Methode*

```text
ItoA: schreibt eine vorzeichenbehaftete 64-Bit-Zahl als Dezimaltext mit abschließender 0.
$value = Zahl, $pBase = Zielpuffer (mindestens 21 Byte: '-' + 19 Ziffern + 0), Rückgabe _ = Länge ohne 0.
base und value bleiben erhalten. Wert -9223372036854775808 funktioniert.
Beispiel:  prepare $pBase: Puffer, $value: -45 call Basic.ItoA(_, solid base, solid value)
```

