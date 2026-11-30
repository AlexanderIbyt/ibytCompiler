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
Benutzung:  IO.ioPub64.FilePathAdr: Zeiger auf den Pfad   IO.ioPub32.Flag / IO.ioPub32.Mode setzen   call IO.Open(_, item, admin)
            IO.Source = eingelesener Inhalt (0-terminiert, höchstens MAX_BYTES). Open, Read: Carry = 1 bedeutet Fehler.
Hinweise:   MAX_BYTES ist die größte Datei, die der Compiler als Quelltext einliest.
            Die Methoden sind asm-Methoden: sie ändern nur ihre dokumentierten Register.
```

## Methoden

### `IO.Open(_, item, admin)`

*asm-Methode*

```text
Open: öffnet die Datei, deren Pfad in IO.ioPub64.FilePathAdr steht, mit den Flags IO.ioPub32.Flag und den Rechten IO.ioPub32.Mode (Rechte nur mit O_CREAT).
Flags: 0 = lesen, 577 = schreiben + anlegen + leeren. Rechte: 420 = 0644. Carry = 1: Fehler. Sonst steht der fd in IO.ioPub32.FileDescriptor.
```

### `IO.Open2(keep base, item, admin)`

*asm-Methode*

```text
Open2: wie Open, aber der Pfad (0-terminiert) kommt in $base statt aus FilePathAdr.
```

### `IO.Close(_, admin)`

*asm-Methode*

```text
Close: schließt die mit Open geöffnete Datei.
```

### `IO.Read(_, item, admin)`

*asm-Methode*

```text
Read: liest die geöffnete Datei (höchstens MAX_BYTES) nach IO.Source und hängt eine 0 an. IO.ioPub32.I32r = Zahl der gelesenen Bytes. Carry = 1: Fehler.
```

### `IO.MakeDir(_, item, admin)`

*asm-Methode*

```text
Voraussetzung: IO.þFilePath zeigt auf den Verzeichnisnamen
IO.þFilePath: "Debug"
   call IO.MakeDir(_, item, admin)          // Verzeichnis anlegen (falls nicht vorhanden)
```

### `IO.GetLength(_)`

*asm-Methode*

```text
GetLength: zählt die Zeichen des Pfads in IO.ioPub64.FilePathAdr bis zur 0 und legt das Ergebnis in IO.ioPub8.FilePathLength ab.
```

### `IO.CheckEndsWith(_, keep base, unit)`

*asm-Methode*

```text
CarryFlag wenn gefunden: .ibyt, .mp3, .jpg
Endungen Interface: $þBase
Vorher muss Datei eingelesen werden
Oder þFilePath vorher definieren
```

### `IO.GetFileName(_, slot, value, unit)`

*asm-Methode*

```text
GetFileName: zerlegt den Pfad in IO.ioPub64.FilePathAdr: der Dateiname kommt nach IO.FileName (Länge in IO.ioPub8.FileNameLength), der Ordnerteil nach IO.CleanPath.
```

### `IO.FPrint(keep base, item, admin)`

*asm-Methode*

```text
r14 = Pointer auf Text (nullterminiert)
```

### `IO.FPrintInt(keep base, focus value, focus unit, item, admin)`

*asm-Methode*

```text
r14 = Zahl (int64, ohne Vorzeichen), wird als Dezimalzahl geschrieben
```

### `IO.FPrintChar(keep base, item, admin)`

*asm-Methode*

```text
r14b = Zeichen
```

### `IO.AddBuf(keep base, item, admin)`

*asm-Methode*

```text
r14 = Pointer auf Text (nullterminiert)
Kopiert nach FileBuffer+Position, bis 0-Byte.
Schutz: sind weniger als 1024 Byte frei, wird der Puffer vorher geschrieben (SetBuf).
Dadurch läuft der Puffer nie über; ein SetBuf am Schluss vor Close bleibt Pflicht.
```

### `IO.AddBufInt(keep base, focus unit, admin)`

*asm-Methode*

```text
r14 = Zahl (int64), wird als Dezimalstring in FileBuffer geschrieben
```

### `IO.AddBufChar(keep base, item, admin)`

*asm-Methode*

```text
AddBufChar: hängt das Zeichen $base (unterstes Byte) an den Dateipuffer. Ist er voll, wird er mit SetBuf geschrieben. $base bleibt erhalten.
```

### `IO.SetBuf(_, item, admin)`

*asm-Methode*

```text
SetBuf: schreibt den gesammelten Text des Puffers in die geöffnete Datei und leert den Puffer. Ohne Inhalt passiert nichts.
```

## Weitere Methoden

### `IO.CmpToTest(item, admin)`

*asm-Methode*

```text
CmpToTest: macht aus der zuletzt geschriebenen Zeile "cmp REG, 0" ein "test REG, REG" (gleiche Flags, kuerzer).
Nur wenn die Zeile komplett im Puffer steht und genug Platz ist; sonst bleibt alles wie es ist.
```

## Beispiel

Eine Datei schreiben und wieder lesen (getestet):

```
import <Basic.ibyt>
import <IO.ibyt>

Start{
    // Datei schreiben: Flags 577 = O_WRONLY + O_CREAT + O_TRUNC, Rechte 420 = 0644
    $pBase@Path: "/tmp/ibyt_demo.txt"
    IO.ioPub64.FilePathAdr: $base@Path
    IO.ioPub32.Flag: 577
    IO.ioPub32.Mode: 420
    call IO.Open(_, item, admin)
    goto_flag carry Fehler

    $pBase@Text: "Hallo Datei\n"
    prepare $base@Text
    call IO.FPrint(keep base, item, admin)
    call IO.Close(_, admin)

    // Datei lesen: Flag 0 = nur lesen. Der Inhalt liegt danach 0-terminiert in IO.Source.
    $pBase@Path: "/tmp/ibyt_demo.txt"
    IO.ioPub64.FilePathAdr: $base@Path
    IO.ioPub32.Flag: 0
    IO.ioPub32.Mode: 0
    call IO.Open(_, item, admin)
    goto_flag carry Fehler
    call IO.Read(_, item, admin)
    goto_flag carry Fehler
    call IO.Close(_, admin)

    $pBase@Text: IO.Source
    prepare $base@Text
    call Basic.Print(keep base, item, admin)           // Hallo Datei
    exit

    ->Fehler->
        $pBase@Text: "Dateifehler\n"
        prepare $base@Text
        call Basic.Print(keep base, item, admin)
}
```
