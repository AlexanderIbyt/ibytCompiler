# Basic

**kleine Hilfsmethoden.**

## Einbinden

```
import <Basic.ibyt>
```

Aufruf: `call Basic.Methode(...)` (Registerlisten und Wirkung stehen bei den Methoden unten).

## Überblick

```text
Ausgabe:      Print, PrintChar, PrintInt, PrintFl, PrintFlSigned, PrintHex, PrintHexFix, Out, OutLine, Put
Text/Bytes:   CopyByteMini, CompareByteMini, GetByteRegion*, CopyByteRegionCount, FillByte
Zahlen/Text:  AtoI (Text zu Zahl), ItoA (Zahl zu Text), IsDigit
Sonstiges:    Random, RandomFast, HashString*, HashStringHW, GetCoreID; Inline-Varianten als asm codeblock (Name_Inline)
Konvention:   Carry = Erfolg bzw. gleich bzw. gefunden. Zu jeder Methode siehe Basic.md.
```

## Beispiel

Zahl in Text umwandeln und ausgeben (getestet):

```
import <Basic.ibyt>

public byte Num[24]

Start{
    $pBase@Buffer: Num
    $value@Number: -45
    prepare $base@Buffer, $value@Number
    call Basic.ItoA(_, keep base, keep value, item, admin)    // Num = "-45", _ = 3

    $pBase@Text: Num
    prepare $base@Text
    call Basic.Print(keep base, item, admin)

    $base@Char: 10                                             // Zeilenumbruch
    prepare $base@Char
    call Basic.PrintChar(keep base, item, admin)
}
```

Basic hat keine Variablen: alle Werte laufen über Register. `Carry` bedeutet fast überall Erfolg bzw. gleich bzw. gefunden.

## Methoden

### `Basic.Out(_, item, admin)`

*asm-Methode*  ·  Vorbereitung: `prepare r11`

```text
r11 = Zeiger auf den 0-terminierten String, ohne Steuerzeichen-Uebersetzung (dafuer gibt es Print)
```

### `Basic.Put(_, item, admin)`

*asm-Methode*  ·  Vorbereitung: `prepare r11, rcx`

```text
r11 = Zeiger auf den Text, rcx = Laenge in Byte. Schreibt genau so viele Byte nach stdout (16 Byte Code, kein Suchen nach der 0).
Aufruf mit Text direkt:   prepare "Hello, World!\n", 14   call Basic.Put(_, item, admin)
```

### `Basic.OutLine(_, item, admin)`

*asm-Methode*  ·  Vorbereitung: `prepare r11`

```text
r11 = Zeiger auf den 0-terminierten String (wie Out), danach wird ein Zeilenumbruch ausgegeben
Keine Steuerzeichen-Übersetzung (dafür gibt es Print)
```

### `Basic.Print(keep base, item, admin)`

*asm-Methode*

```text
$pBase muss auf einen 0-terminierten String zeigen
Escapes (\n \t \r \e \a \\ \xHH) wandelt der Compiler beim Übersetzen des Strings um; Print gibt die Bytes unverändert aus.
```

### `Basic.PrintChar(keep base, item, admin)`

*asm-Methode*

```text
$base (r14) = Zeichen (unterstes Byte). r14 bleibt erhalten, verändert: rax, rcx, rdx, rsi, rdi, r11
```

### `Basic.PrintInt(keep base, item, admin)`

*asm-Methode*

```text
PrintInt: schreibt $base als Dezimalzahl mit Vorzeichen auf die Standardausgabe, ohne Zeilenumbruch. $base bleibt erhalten.
Beispiel:  $base@Number: -45  prepare $base@Number  call Basic.PrintInt(keep base, item, admin)
```

### `Basic.PrintHex(keep base, item, admin)`

*asm-Methode*

```text
PrintHex: schreibt $base als Hexzahl mit Vorsatz 0x, Großbuchstaben, ohne führende Nullen (0 ergibt 0x0).
Beispiel:  prepare $base: 31500 call Basic.PrintHex(keep base, item, admin)   ergibt   0x7B0C
```

### `Basic.PrintHexFix(keep base, keep work, item, admin)`

*asm-Methode*

```text
PrintHexFix: wie PrintHex, aber mit fester Stellenzahl $work (1 bis 16), vorn mit Nullen aufgefüllt.
Zu große Werte werden vorn abgeschnitten. Beispiel:  prepare $base: 31500, $work: 8 call Basic.PrintHexFix(keep base, keep work, item, admin)   ergibt   0x00007B0C
```

### `Basic.PrintFl(_, base, item, admin)`

*asm-Methode*  ·  Vorbereitung: `prepare r11`

```text
PrintFl: gibt eine Festkommazahl aus. $base = Wert (ohne Vorzeichen gelesen), r11 = Nachkommastellen (0..60): der Wert wird durch 10^r11 geteilt.
Carry = 1: r11 war größer als 60, nichts wurde ausgegeben. Verändert: rax, rcx, rdx, rsi, rdi, r11.
```

### `Basic.PrintFlSigned(_, base, item, admin)`

*asm-Methode*  ·  Vorbereitung: `prepare r11`

```text
PrintFlSigned: wie PrintFl, aber $base wird als Zahl mit Vorzeichen gelesen (bei negativen Werten steht ein '-' davor).
```

### `Basic.CopyByteMini(keep base, keep temp, keep work, item, admin)`

*asm-Methode*

```text
r14 = Ziel (destination), r15 = Quelle (source), rbx = Länge
```

### `Basic.GetByteRegion(_, keep base, keep temp, focus work, focus counter, item, admin)`

*asm-Methode*  ·  Vorbereitung: `prepare r11 // Maximal Lesezeichen`

```text
Base Target, Temp Quelle, Counter Counts, work = Zeichen
```

### `Basic.GetByteRegionMulti(_, keep base, keep temp, keep work, keep value, focus counter, item)`

*asm-Methode*  ·  Vorbereitung: `prepare rcx`

```text
GetByteRegionMulti: kopiert Bytes von $temp (Quelle) nach $base (Ziel), bis eines der Zeichen in $value (Stoppzeichen, 0-terminierter Text) vorkommt, die Quelle endet (0) oder $work Bytes kopiert sind.
Ergebnis: $counter = Zahl der kopierten Bytes.
```

### `Basic.HashStringMini(keep base, focus work, focus value)`

*asm-Methode*

```text
r14 - $þBase , out $result
```

### `Basic.HashString(keep base, focus value)`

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

### `Basic.HashString_Inline`

*asm-Codeblock*

```text
Inline-Variante von HashString:  inline Basic.HashString_Inline()
```

### `Basic.HashStringMini_Inline`

*asm-Codeblock*

```text
Inline-Variante von HashStringMini (ohne call/ret):  inline Basic.HashStringMini_Inline()
r14 = Pointer auf den Namen (0-terminiert), Ergebnis in rbx. Veraendert: rax, rbx, r8, r11
```

### `Basic.HashStringHW(keep base, keep work)`

*asm-Methode*

```text
══════════════════════════════════════════════════════
$HashStringHW — Hardware-beschleunigter Hash via CRC32
$base (r14) = Pointer auf String, $work (rbx) = Länge
Ergebnis: rax
══════════════════════════════════════════════════════
```

### `Basic.IsDigit(keep base)`

*asm-Methode*

```text
r14, $þBase
```

### `Basic.AtoI(_, keep base, focus work)`

*asm-Methode*

```text
Text -> Zahl ohne Vorzeichen. Formate: 123, 3_000_000, 0xDEAD_BEEF, 0b1010_0101
Der Unterstrich ist ein Trenner und wird überlesen. Stoppt beim ersten ungültigen Zeichen.
$þBase = Text, Ergebnis in $work
```

### `Basic.CompareByteMini(keep base, keep temp, keep work, admin)`

*asm-Methode*

```text
$þBase 1 keep, $þTemp 2 keep, rbx = Anzahl Vergleich Zeichen keep
```

### `Basic.CopyByteRegionCount(keep base, keep temp, keep value, keep work, focus counter, focus _)`

*asm-Methode*

```text
Kopiert einen byte Block in ein anderes, bis Stopzeichen. Zählt dabei darin vorkommenden Zeichen
base = Target, Temp = Source, value = Zeichen, welches gezählt werden soll, work = GesamtLänge Max
Counter = Gesamt geschriebene bytes, _ = Anzahl gefundener Zeichen
```

### `Basic.Random(keep base, keep temp, focus counter)`

*asm-Methode*

```text
Echter Hardware-Zufall (rdrand), nicht vorhersagbar: für Schlüssel, Tokens, Salz.
MIN = $base, MAX = $temp  ->  $counter = Zahl von MIN bis MAX (beide eingeschlossen).
Der Bereich wird mit mul statt div gebildet. Der volle 64-Bit-Bereich (MIN = 0, MAX = 2^64-1) geht auch.
Verändert: rax, rdx, r11.
```

### `Basic.RandomFast(keep base, keep temp, focus value, focus counter)`

*asm-Methode* · Inline: `inline Basic.RandomFast_Inline()`

```text
Schneller Zufall (xorshift64), etwa 5x schneller als Random. NICHT kryptografisch.
MIN = $base, MAX = $temp  ->  $counter = Zahl von MIN bis MAX (beide eingeschlossen).
$value (r8) = Zustand, bleibt zwischen den Aufrufen erhalten (nicht überschreiben).
  $value: 0   beim ersten Aufruf: Startwert aus dem Zeitzähler (rdtsc)
  $value: 42  feste Zahl: immer dieselbe Folge (für Tests)
Der Zustand liegt im Register des Aufrufers, nicht im Speicher. Jeder Thread und jede power-Einheit
hat dadurch seinen eigenen, ohne Wettlauf.
Verändert: rax, rdx, r11, $value.
```

```
$value: 0
loop ($work < N){
    prepare 0, 99
    call Basic.RandomFast(keep base, keep temp, focus value, focus counter)
    ...
}
```

### `Basic.RandomFast_Inline(_, keep base, keep temp, value, focus counter)`

*asm-Codeblock*

```text
Inline-Variante von RandomFast (ohne call/ret):  inline Basic.RandomFast_Inline(_, keep base, keep temp, value, focus counter)
Wirkung wie RandomFast. Die Registerliste am Aufruf muss stimmen: $value (Zustand) und $counter (Ergebnis) stehen auch in der Liste der aufrufenden Methode,
dazu `_` (rax), weil der Block rax und rdx benutzt.
Beispiel in einem power-Block (braucht `ibyt_power` in Main.ibyt; jedes im Block benutzte Register steht in der power-Liste): power: $slot ($base, $temp, $item, $index, $value, $counter){ ... inline Basic.RandomFast_Inline(_, keep base, keep temp, value, focus counter) ... }
```

### `Basic.GetCoreID(focus base)`

*asm-Methode*

```text
Gibt den CPI-Core, wo das Program läuft
Rückgabe $base
```

### `Basic.FillByte(keep base, keep work, keep value, keep _, admin)`

*asm-Methode*

```text
FillByte: füllt einen Speicherbereich mit einem Byte (rep stosb).
$pBase = Zieladresse, $work = Anzahl Bytes, $value = Füllwert (unterstes Byte)
Alle Register bleiben erhalten (rax wird über r11 gesichert, rcx/rdi sind Scratch). Richtungsflag = vorwärts.
Beispiel:  prepare $pBase: Puffer, $work: 256, $value: 0 call Basic.FillByte(keep base, keep work, keep value, keep _, admin)
```

### `Basic.ItoA(_, keep base, keep value, item, admin)`

*asm-Methode*

```text
ItoA: schreibt eine vorzeichenbehaftete 64-Bit-Zahl als Dezimaltext mit abschließender 0.
$value = Zahl, $pBase = Zielpuffer (mindestens 21 Byte: '-' + 19 Ziffern + 0), Rückgabe _ = Länge ohne 0.
base und value bleiben erhalten. Wert -9223372036854775808 funktioniert.
Beispiel:  prepare $pBase: Puffer, $value: -45 call Basic.ItoA(_, keep base, keep value, item, admin)
```

### `Basic.GetByteRegionX(focus _, keep base, keep temp, keep work, focus counter, value, keep unit, xmm10, xmm11, xmm12)`

*Methode*

```text
GetByteRegionX: wie GetByteRegion (kopiert von pTemp nach pBase bis Zeichen $work, 0 oder Grenze $unit),
aber 16 Byte pro Schritt mit xmm. in: pBase Ziel, pTemp Quelle, work Zeichen, unit Grenze. out: counter = Anzahl.
Die Quelle darf bis zu 15 Byte ueber das Ende gelesen werden (Source ist grosszuegig bemessen).
```

