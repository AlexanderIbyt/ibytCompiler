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
Benutzen:  import <BasicBare.ibyt>   und   call BasicBare.Print(keep base, item)
```

## Methoden

### `BasicBare.PutChar(keep base, item, admin)`

*asm-Methode*

```text
r14 = Zeichen (unterstes Byte). Schreibt auf Bildschirm und COM1. r14 bleibt erhalten,
verändert: rax, rcx, rdx, rsi, rdi, r11. Steuerzeichen: 10 (Zeilenumbruch), 13, 9 (Tab), 8 (Rückschritt: Cursor ein Feld zurück und Zeichen löschen), 7 und 27 werden nicht gezeigt.
```

### `BasicBare.WriteBuf(keep base, keep item)`

*asm-Methode*

```text
rsi = Zeiger, rdx = Laenge: gibt die Bytes aus (ersetzt write(1, rsi, rdx)). r14 bleibt erhalten.
```

### `BasicBare.SetColor(keep work)`

*asm-Methode*

```text
$work (rbx) = Attribut: Vordergrund im unteren, Hintergrund im oberen Halbbyte (z. B. 0x1F = weiss auf blau)
```

Farbnamen: `BasicBare.Vga` (Black, Blue, Green, Cyan, Red, Magenta, Brown, LightGray, DarkGray, LightBlue, LightGreen, LightCyan,
LightRed, LightMagenta, Yellow, White = 0..15, Reihenfolge der VGA-Palette, nicht die der ANSI-Konsole `Console.Color`).

```
$work: BasicBare.Vga.Yellow                 // gelb auf schwarz
call BasicBare.SetColor(keep work)
```

### `BasicBare.Clear(_, admin)`

*asm-Methode*

```text
Bildschirm loeschen, Schreibposition oben links
```

### `BasicBare.ShowCursor(_)`

*asm-Methode*

```text
Setzt den blinkenden Hardware-Cursor des Bildschirms an die Schreibposition. PutChar ruft das nicht selbst auf
(4 Portzugriffe pro Zeichen waeren Verschwendung): vor dem Warten auf eine Eingabe aufrufen.
Verändert: rax, rcx, rdx.
```

### `BasicBare.Out(_, item)`

*asm-Methode*  ·  Vorbereitung: `prepare r11`

```text
r11 = Zeiger auf den 0-terminierten String, ohne Steuerzeichen-Uebersetzung (dafuer gibt es Print)
```

### `BasicBare.OutLine(keep base, item)`

*asm-Methode*  ·  Vorbereitung: `prepare r11`

```text
r11 = Zeiger auf den 0-terminierten String (wie Out), danach wird ein Zeilenumbruch ausgegeben
Keine Steuerzeichen-Übersetzung (dafür gibt es Print)
```

### `BasicBare.Print(keep base, item)`

*asm-Methode*

```text
$pBase muss auf einen 0-terminierten String zeigen
Escapes (\n \t \r \e \a \\ \xHH) wandelt der Compiler beim Übersetzen des Strings um; Print gibt die Bytes unverändert aus.
```

### `BasicBare.PrintChar(_)`

*asm-Methode*

```text
$base (r14) = Zeichen (unterstes Byte). r14 bleibt erhalten, verändert: rax, rcx, rdx, rsi, rdi, r11
```

### `BasicBare.PrintInt(keep base, item)`

*asm-Methode*

```text
PrintInt: schreibt $base als Dezimalzahl mit Vorzeichen auf die Standardausgabe, ohne Zeilenumbruch. $base bleibt erhalten.
Beispiel:  $base@Number: -45  prepare $base@Number  call BasicBare.PrintInt(keep base, item)
```

### `BasicBare.PrintHex(keep base, item)`

*asm-Methode*

```text
PrintHex: schreibt $base als Hexzahl mit Vorsatz 0x, Großbuchstaben, ohne führende Nullen (0 ergibt 0x0).
Beispiel:  prepare $base: 31500 call BasicBare.PrintHex(keep base, item)   ergibt   0x7B0C
```

### `BasicBare.PrintHexFix(keep base, keep work, item)`

*asm-Methode*

```text
PrintHexFix: wie PrintHex, aber mit fester Stellenzahl $work (1 bis 16), vorn mit Nullen aufgefüllt.
Zu große Werte werden vorn abgeschnitten. Beispiel:  prepare $base: 31500, $work: 8 call BasicBare.PrintHexFix(keep base, keep work, item)   ergibt   0x00007B0C
```

### `BasicBare.PrintFl(_, base, item, admin)`

*asm-Methode*  ·  Vorbereitung: `prepare r11`

```text
PrintFl: gibt eine Festkommazahl aus. $base = Wert (ohne Vorzeichen gelesen), r11 = Nachkommastellen (0..60): der Wert wird durch 10^r11 geteilt.
Carry = 1: r11 war größer als 60, nichts wurde ausgegeben. Verändert: rax, rcx, rdx, rsi, rdi, r11.
```

### `BasicBare.PrintFlSigned(_, base, item)`

*asm-Methode*  ·  Vorbereitung: `prepare r11`

```text
PrintFlSigned: wie PrintFl, aber $base wird als Zahl mit Vorzeichen gelesen (bei negativen Werten steht ein '-' davor).
```

### `BasicBare.CopyByteMini(keep base, keep temp, keep work, item, admin)`

*asm-Methode*

```text
r14 = Ziel (destination), r15 = Quelle (source), rbx = Länge
```

### `BasicBare.GetByteRegion(_, keep base, keep temp, focus work, focus counter, item, admin)`

*asm-Methode*  ·  Vorbereitung: `prepare r11 // Maximal Lesezeichen`

```text
Base Target, Temp Quelle, Counter Counts, work = Zeichen
```

### `BasicBare.GetByteRegionMulti(_, keep base, keep temp, keep work, keep value, focus counter, item)`

*asm-Methode*  ·  Vorbereitung: `prepare rcx`

```text
GetByteRegionMulti: kopiert Bytes von $temp (Quelle) nach $base (Ziel), bis eines der Zeichen in $value (Stoppzeichen, 0-terminierter Text) vorkommt, die Quelle endet (0) oder $work Bytes kopiert sind.
Ergebnis: $counter = Zahl der kopierten Bytes.
```

### `BasicBare.HashStringMini(keep base, focus work, focus value)`

*asm-Methode*

```text
r14 - $þBase , out $result
```

### `BasicBare.HashString(keep base, focus value)`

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

### `BasicBare.HashStringHW(keep base, keep work)`

*asm-Methode*

```text
══════════════════════════════════════════════════════
$HashStringHW — Hardware-beschleunigter Hash via CRC32
$base (r14) = Pointer auf String, $work (rbx) = Länge
Ergebnis: rax
══════════════════════════════════════════════════════
```

### `BasicBare.IsDigit(keep base)`

*asm-Methode*

```text
r14, $þBase
```

### `BasicBare.AtoI(_, keep base, focus work)`

*asm-Methode*

```text
Text -> Zahl ohne Vorzeichen. Formate: 123, 3_000_000, 0xDEAD_BEEF, 0b1010_0101
Der Unterstrich ist ein Trenner und wird überlesen. Stoppt beim ersten ungültigen Zeichen.
$þBase = Text, Ergebnis in $work
```

### `BasicBare.CompareByteMini(keep base, keep temp, keep work, admin)`

*asm-Methode*

```text
$þBase 1 keep, $þTemp 2 keep, rbx = Anzahl Vergleich Zeichen keep
```

### `BasicBare.CopyByteRegionCount(keep base, keep temp, keep value, keep work, focus counter, focus _)`

*asm-Methode*

```text
Kopiert einen byte Block in ein anderes, bis Stopzeichen. Zählt dabei darin vorkommenden Zeichen
base = Target, Temp = Source, value = Zeichen, welches gezählt werden soll, work = GesamtLänge Max
Counter = Gesamt geschriebene bytes, _ = Anzahl gefundener Zeichen
```

### `BasicBare.Random(keep base, keep temp, focus counter)`

*asm-Methode*

```text
Echter Hardware-Zufall (rdrand), nicht vorhersagbar. Die CPU muss rdrand können.
MIN = $base, MAX = $temp  ->  $counter = Zahl von MIN bis MAX (beide eingeschlossen).
Der Bereich wird mit mul statt div gebildet. Der volle 64-Bit-Bereich (MIN = 0, MAX = 2^64-1) geht auch.
Verändert: rax, rdx, r11.
```

### `BasicBare.RandomFast(keep base, keep temp, focus value, focus counter)`

*asm-Methode* · Inline: `inline BasicBare.RandomFast_Inline(_, keep base, keep temp, value, focus counter)`

```text
Schneller Zufall (xorshift64), etwa 5x schneller als Random. NICHT kryptografisch.
MIN = $base, MAX = $temp  ->  $counter = Zahl von MIN bis MAX (beide eingeschlossen).
$value (r8) = Zustand, bleibt zwischen den Aufrufen erhalten (nicht überschreiben).
  $value: 0   beim ersten Aufruf: Startwert aus dem Zeitzähler (rdtsc)
  $value: 42  feste Zahl: immer dieselbe Folge (für Tests)
Verändert: rax, rdx, r11, $value.
```

### `BasicBare.RandomFast_Inline(_, keep base, keep temp, value, focus counter)`

*asm-Codeblock*

```text
Inline-Variante von RandomFast (ohne call/ret). Die Registerliste am Aufruf muss stimmen.
```

### `BasicBare.GetCoreID(focus base)`

*asm-Methode*

```text
Gibt den CPI-Core, wo das Program läuft
Rückgabe $base
```

### `BasicBare.FillByte(keep base, keep work, keep value, keep _, admin)`

*asm-Methode*

```text
FillByte: füllt einen Speicherbereich mit einem Byte (rep stosb).
$pBase = Zieladresse, $work = Anzahl Bytes, $value = Füllwert (unterstes Byte)
Alle Register bleiben erhalten (rax wird über r11 gesichert, rcx/rdi sind Scratch). Richtungsflag = vorwärts.
Beispiel:  prepare $pBase: Puffer, $work: 256, $value: 0 call Basic.FillByte(keep base, keep work, keep value, keep _, admin)
```

### `BasicBare.ItoA(_, keep base, keep value, item, admin)`

*asm-Methode*

```text
ItoA: schreibt eine vorzeichenbehaftete 64-Bit-Zahl als Dezimaltext mit abschließender 0.
$value = Zahl, $pBase = Zielpuffer (mindestens 21 Byte: '-' + 19 Ziffern + 0), Rückgabe _ = Länge ohne 0.
base und value bleiben erhalten. Wert -9223372036854775808 funktioniert.
Beispiel:  prepare $pBase: Puffer, $value: -45 call Basic.ItoA(_, keep base, keep value, item, admin)
```

## Beispiel

```
ibyt_bare
import <BasicBare.ibyt>

Start{
    $pBase@Text: "Hallo ibytBMS\n"
    prepare $base@Text
    call BasicBare.Print(keep base, item)

    $base@Number: 42
    prepare $base@Number
    call BasicBare.PrintInt(keep base, item)
}
```
