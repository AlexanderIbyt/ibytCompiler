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

### `IOBare.FPrint`

*asm-Methode*

```text
r14 = Pointer auf Text (nullterminiert)
```

### `IOBare.FPrintInt`

*asm-Methode*

```text
r14 = Zahl (int64, ohne Vorzeichen), wird als Dezimalzahl geschrieben
```

### `IOBare.FPrintChar`

*asm-Methode*

```text
r14b = Zeichen
```

### `IOBare.AddBuf`

*asm-Methode*

```text
r14 = Pointer auf Text (nullterminiert)
Kopiert nach FileBuffer+Position, bis 0-Byte.
Schutz: sind weniger als 1024 Byte frei, wird der Puffer vorher geschrieben (SetBuf).
Dadurch läuft der Puffer nie über; ein SetBuf am Schluss vor Close bleibt Pflicht.
```

### `IOBare.AddBufInt`

*asm-Methode*

```text
r14 = Zahl (int64), wird als Dezimalstring in FileBuffer geschrieben
```

### `IOBare.AddBufChar`

*asm-Methode*

*(kein Kommentar im Quelltext)*

### `IOBare.SetBuf`

*asm-Methode*

*(kein Kommentar im Quelltext)*

