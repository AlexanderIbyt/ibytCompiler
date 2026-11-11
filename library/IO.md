# IO

**Dateien lesen und schreiben, Text in Puffer sammeln (Linux, Systemaufrufe)**

## Einbinden

```
import <IO.ibyt>
```

Aufruf: `call IO.Methode(...)` (Registerlisten und Wirkung stehen bei den Methoden unten).

## Überblick

```text
Aufgabe:    Öffnen, Lesen und Schließen einer Datei, Ordner anlegen, Pfad und Dateiname untersuchen.
            Dazu die Ausgabe in eine Datei: FPrint* schreiben direkt, AddBuf* sammeln Text in einem Puffer,
            SetBuf schreibt den Puffer in die geöffnete Datei.
Benutzung:  IO.pFilePath: "./datei.txt"   call IO.GetLength()   IO.Flag / IO.Mode setzen   call IO.Open()
            IO.Source = eingelesener Inhalt (0-terminiert, höchstens MAX_BYTES). Open, Read: Carry = Fehler.
Hinweise:   MAX_BYTES ist die größte Datei, die der Compiler als Quelltext einliest.
            Die Methoden sind asm-Methoden: sie ändern nur ihre dokumentierten Register.
```

## Methoden

### `IO.Open`

*asm-Methode*

*(kein Kommentar im Quelltext)*

### `IO.Open2(solid base)`

*asm-Methode*

*(kein Kommentar im Quelltext)*

### `IO.Close`

*asm-Methode*

*(kein Kommentar im Quelltext)*

### `IO.Read`

*asm-Methode*

*(kein Kommentar im Quelltext)*

### `IO.MakeDir`

*asm-Methode*

```text
Voraussetzung: IO.þFilePath zeigt auf den Verzeichnisnamen
IO.þFilePath: "Debug"
   call IO.MakeDir()          // Verzeichnis anlegen (falls nicht vorhanden)
```

### `IO.GetLength`

*asm-Methode*

*(kein Kommentar im Quelltext)*

### `IO.CheckEndsWith(_, solid base, unit)`

*asm-Methode*

```text
CarryFlag wenn gefunden: .ibyt, .mp3, .jpg
Endungen Interface: $þBase
Vorher muss Datei eingelesen werden
Oder þFilePath vorher definieren
```

### `IO.GetFileName(_, slot, value, unit)`

*asm-Methode*

*(kein Kommentar im Quelltext)*

### `IO.FPrint`

*asm-Methode*

```text
r14 = Pointer auf Text (nullterminiert)
```

### `IO.FPrintInt`

*asm-Methode*

```text
r14 = Zahl (int64, ohne Vorzeichen), wird als Dezimalzahl geschrieben
```

### `IO.FPrintChar`

*asm-Methode*

```text
r14b = Zeichen
```

### `IO.AddBuf`

*asm-Methode*

```text
r14 = Pointer auf Text (nullterminiert)
Kopiert nach FileBuffer+Position, bis 0-Byte.
Schutz: sind weniger als 1024 Byte frei, wird der Puffer vorher geschrieben (SetBuf).
Dadurch läuft der Puffer nie über; ein SetBuf am Schluss vor Close bleibt Pflicht.
```

### `IO.AddBufInt`

*asm-Methode*

```text
r14 = Zahl (int64), wird als Dezimalstring in FileBuffer geschrieben
```

### `IO.AddBufChar`

*asm-Methode*

*(kein Kommentar im Quelltext)*

### `IO.SetBuf`

*asm-Methode*

*(kein Kommentar im Quelltext)*

