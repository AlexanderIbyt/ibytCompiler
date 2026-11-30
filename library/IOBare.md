# IOBare

**Ausgabe für ibyt_bare (ohne Betriebssystem)**

## Einbinden

```
import <IOBare.ibyt>
```

Aufruf: `call IOBare.Methode(...)` (Registerlisten und Wirkung stehen bei den Methoden unten).

## Überblick

```text
Wie IO, aber ohne Dateien und Syscalls. Es bleibt die Ausgabe: FPrint, FPrintInt, FPrintChar
schreiben direkt auf den Bildschirm (und COM1), AddBuf / AddBufInt / AddBufChar sammeln Text
in einem Puffer, SetBuf gibt den Puffer aus. Die Ausgabe selbst macht BasicBare.WriteBuf,
also zusammen benutzen:   import <BasicBare.ibyt>   import <IOBare.ibyt>
Nicht dabei (brauchen ein Betriebssystem): Open, Close, Read, MakeDir, GetLength, GetFileName, Source.
```

## Methoden

### `IOBare.FPrint(keep base, item)`

*asm-Methode*

```text
r14 = Pointer auf Text (nullterminiert)
```

### `IOBare.FPrintInt(keep base, focus value, focus unit, item)`

*asm-Methode*

```text
r14 = Zahl (int64, ohne Vorzeichen), wird als Dezimalzahl geschrieben
```

### `IOBare.FPrintChar(_)`

*asm-Methode*

```text
r14b = Zeichen
```

### `IOBare.AddBuf(keep base, item, admin)`

*asm-Methode*

```text
r14 = Pointer auf Text (nullterminiert)
Kopiert nach FileBuffer+Position, bis 0-Byte.
Schutz: sind weniger als 1024 Byte frei, wird der Puffer vorher geschrieben (SetBuf).
Dadurch läuft der Puffer nie über; ein SetBuf am Schluss vor Close bleibt Pflicht.
```

### `IOBare.AddBufInt(keep base, focus unit, admin)`

*asm-Methode*

```text
r14 = Zahl (int64), wird als Dezimalstring in FileBuffer geschrieben
```

### `IOBare.AddBufChar(keep base, item, admin)`

*asm-Methode*

```text
AddBufChar: hängt das Zeichen $base (unterstes Byte) an den Ausgabepuffer. $base bleibt erhalten.
```

### `IOBare.SetBuf(_, item)`

*asm-Methode*

```text
SetBuf: schreibt den gesammelten Text des Puffers aus und leert ihn. Ohne Inhalt passiert nichts.
```

## Beispiel

```
ibyt_bare
import <BasicBare.ibyt>
import <IOBare.ibyt>

Start{
    // Text und Zahl in den Puffer sammeln, am Ende mit einem Aufruf ausgeben
    $pBase@Text: "Wert: "
    prepare $base@Text
    call IOBare.AddBuf(keep base, item, admin)
    $base@Number: 1234
    prepare $base@Number
    call IOBare.AddBufInt(keep base, focus unit, admin)
    $base@Char: 10
    prepare $base@Char
    call IOBare.AddBufChar(keep base, item, admin)
    call IOBare.SetBuf(_, item)
}
```
