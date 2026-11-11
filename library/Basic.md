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
Sonstiges:    Random, HashString*, HashStringHW, GetCoreID; Inline-Varianten als asm codeblock (Name_Inline)
Konvention:   Carry = Erfolg bzw. gleich bzw. gefunden. Zu jeder Methode siehe Basic.md.
```

## Beispiel

Zahl in Text umwandeln und ausgeben (getestet):

```
import <Basic.ibyt>

public byte Num[24]

Start{
    $pBase: Num
    $value: -45
    call Basic.ItoA(_, solid base, solid value)    // Num = "-45", _ = 3
    prepare $pBase: Num call Basic.Print()
    prepare $base: 10 call Basic.PrintChar()               // Zeilenumbruch
}
```

Basic hat keine Variablen: alle Werte laufen über Register. `Carry` bedeutet fast überall Erfolg bzw. gleich bzw. gefunden.

## Methoden

### `Basic.Out`

*asm-Methode*  ·  Vorbereitung: `prepare r11`

```text
r11 = Zeiger auf den 0-terminierten String, ohne Steuerzeichen-Uebersetzung (dafuer gibt es Print)
```

### `Basic.Put`

*asm-Methode*  ·  Vorbereitung: `prepare r11, rcx`

```text
r11 = Zeiger auf den Text, rcx = Laenge in Byte. Schreibt genau so viele Byte nach stdout (16 Byte Code, kein Suchen nach der 0).
Aufruf mit Text direkt:   prepare "Hello, World!\n", 14   call Basic.Put()
```

### `Basic.OutLine`

*asm-Methode*  ·  Vorbereitung: `prepare r11`

```text
r11 = Zeiger auf den 0-terminierten String (wie Out), danach wird ein Zeilenumbruch ausgegeben
Keine Steuerzeichen-Übersetzung (dafür gibt es Print)
```

### `Basic.Print`

*asm-Methode*

```text
$pBase muss auf einen 0-terminierten String zeigen
Escapes (\n \t \r \e \a \\ \xHH) wandelt der Compiler beim Übersetzen des Strings um; Print gibt die Bytes unverändert aus.
```

### `Basic.PrintChar`

*asm-Methode*

```text
$base (r14) = Zeichen (unterstes Byte). r14 bleibt erhalten, verändert: rax, rcx, rdx, rsi, rdi, r11
```

### `Basic.PrintInt`

*asm-Methode*

*(kein Kommentar im Quelltext)*

### `Basic.PrintHex`

*asm-Methode*

```text
PrintHex: schreibt $base als Hexzahl mit Vorsatz 0x, Großbuchstaben, ohne führende Nullen (0 ergibt 0x0).
Beispiel:  prepare $base: 31500 call Basic.PrintHex()   ergibt   0x7B0C
```

### `Basic.PrintHexFix`

*asm-Methode*

```text
PrintHexFix: wie PrintHex, aber mit fester Stellenzahl $work (1 bis 16), vorn mit Nullen aufgefüllt.
Zu große Werte werden vorn abgeschnitten. Beispiel:  prepare $base: 31500, $work: 8 call Basic.PrintHexFix()   ergibt   0x00007B0C
```

### `Basic.PrintFl(_, base)`

*asm-Methode*  ·  Vorbereitung: `prepare r11`

*(kein Kommentar im Quelltext)*

### `Basic.PrintFlSigned(_, base)`

*asm-Methode*  ·  Vorbereitung: `prepare r11`

*(kein Kommentar im Quelltext)*

### `Basic.CopyByteMini(base, solid temp, solid work)`

*asm-Methode*

```text
r14 = Ziel (destination), r15 = Quelle (source), rbx = Länge
```

### `Basic.GetByteRegion(_, base, solid temp, focus work, focus counter)`

*asm-Methode*  ·  Vorbereitung: `prepare r11 // Maximal Lesezeichen`

```text
Base Target, Temp Quelle, Counter Counts, work = Zeichen
```

### `Basic.GetByteRegionMulti(_, base, solid temp, solid work, solid value, focus counter)`

*asm-Methode*  ·  Vorbereitung: `prepare rcx`

*(kein Kommentar im Quelltext)*

### `Basic.HashStringMini`

*asm-Methode*

```text
r14 - $þBase , out $result
```

### `Basic.HashString`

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

### `Basic.HashStringHW`

*asm-Methode*

```text
══════════════════════════════════════════════════════
$HashStringHW — Hardware-beschleunigter Hash via CRC32
$base (r14) = Pointer auf String, $work (rbx) = Länge
Ergebnis: rax
══════════════════════════════════════════════════════
```

### `Basic.IsDigit(solid base)`

*asm-Methode*

```text
r14, $þBase
```

### `Basic.AtoI(_, solid base, focus work)`

*asm-Methode*

```text
Text -> Zahl ohne Vorzeichen. Formate: 123, 3_000_000, 0xDEAD_BEEF, 0b1010_0101
Der Unterstrich ist ein Trenner und wird überlesen. Stoppt beim ersten ungültigen Zeichen.
$þBase = Text, Ergebnis in $work
```

### `Basic.CompareByteMini(solid base, solid temp, solid work)`

*asm-Methode*

```text
$þBase 1 solid, $þTemp 2 solid, rbx = Anzahl Vergleich Zeichen solid
```

### `Basic.CopyByteRegionCount(solid base, solid temp, solid value, solid work, focus counter, focus _)`

*asm-Methode*

```text
Kopiert einen byte Block in ein anderes, bis Stopzeichen. Zählt dabei darin vorkommenden Zeichen
base = Target, Temp = Source, value = Zeichen, welches gezählt werden soll, work = GesamtLänge Max
Counter = Gesamt geschriebene bytes, _ = Anzahl gefundener Zeichen
```

### `Basic.Random(solid base, solid temp, focus counter)`

*asm-Methode*

```text
MIN= $base, MAX= $temp
```

### `Basic.GetCoreID(focus base)`

*asm-Methode*

```text
Gibt den CPI-Core, wo das Program läuft
Rückgabe $base
```

### `Basic.FillByte(solid base, solid work, solid value, solid _)`

*asm-Methode*

```text
FillByte: füllt einen Speicherbereich mit einem Byte (rep stosb).
$pBase = Zieladresse, $work = Anzahl Bytes, $value = Füllwert (unterstes Byte)
Alle Register bleiben erhalten (rax wird über r11 gesichert, rcx/rdi sind Scratch). Richtungsflag = vorwärts.
Beispiel:  prepare $pBase: Puffer, $work: 256, $value: 0 call Basic.FillByte(solid base, solid work, solid value, solid _)
```

### `Basic.ItoA(_, solid base, solid value)`

*asm-Methode*

```text
ItoA: schreibt eine vorzeichenbehaftete 64-Bit-Zahl als Dezimaltext mit abschließender 0.
$value = Zahl, $pBase = Zielpuffer (mindestens 21 Byte: '-' + 19 Ziffern + 0), Rückgabe _ = Länge ohne 0.
base und value bleiben erhalten. Wert -9223372036854775808 funktioniert.
Beispiel:  prepare $pBase: Puffer, $value: -45 call Basic.ItoA(_, solid base, solid value)
```

### `Basic.GetByteRegionX(focus _, solid base, solid temp, solid work, focus counter, value, solid unit, xmm10, xmm11, xmm12)`

*Methode*

```text
GetByteRegionX: wie GetByteRegion (kopiert von pTemp nach pBase bis Zeichen $work, 0 oder Grenze $unit),
aber 16 Byte pro Schritt mit xmm. in: pBase Ziel, pTemp Quelle, work Zeichen, unit Grenze. out: counter = Anzahl.
Die Quelle darf bis zu 15 Byte ueber das Ende gelesen werden (Source ist grosszuegig bemessen).
```

