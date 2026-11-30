# Fs

**Dateien und Verzeichnisse prüfen, löschen, umbenennen (nur Linux, baut auf Sys auf).**

## Einbinden

```
import <Fs.ibyt>
```

Aufruf: `call Fs.Methode(...)` (Registerlisten und Wirkung stehen bei den Methoden unten).

## Überblick

```text
Konventionen wie Sys: $base = Pfad (0-terminiert), bei zwei Pfaden ist $temp der zweite.
Ergebnis: carry = 1 ja bzw. ok. carry = 0 nein bzw. Fehler, $counter = Fehlernummer (2 = gibt es nicht, 13 = keine Rechte).
Die Pfade bleiben unverändert ($base und $temp sind keep).
```

## Abhängigkeit

Fs baut auf **Sys** auf. Sys muss vor Fs importiert werden, sonst meldet der Compiler "The module you tried to import could not be found" an der ersten Stelle, die `Sys.` aufruft.

## Beispiel

Gibt es einen Pfad? (getestet, Ausgabe `ja`):

```
import <Basic.ibyt>
import <Sys.ibyt>
import <Fs.ibyt>

Start{
    $pBase@Path: "/tmp"
    prepare $base@Path
    call Fs.Exists(_, keep base, focus counter)
    goto_flag carry Da

    $pBase@Text: "nein\n"
    prepare $base@Text
    call Basic.Print(keep base, item, admin)
    exit

    ->Da->
        $pBase@Text: "ja\n"
        prepare $base@Text
        call Basic.Print(keep base, item, admin)
}
```

## Methoden

### `Fs.Exists(_, keep base, focus counter)`

*Methode*

```text
Exists: gibt es den Pfad (Datei oder Verzeichnis)? carry = 1: ja
```

### `Fs.Size(_, keep base, temp, focus counter)`

*Methode*

```text
Size: Größe der Datei in Byte. Ergebnis: $counter. Bei Verzeichnissen die Größe des Eintrags (meist 4096).
```

### `Fs.IsDir(_, keep base, temp, work, focus counter)`

*Methode*

```text
IsDir: ist der Pfad ein Verzeichnis? carry = 1: ja.
carry = 0 und $counter = 0: es gibt den Pfad, aber es ist kein Verzeichnis. carry = 0 und $counter > 0: Fehlernummer.
```

### `Fs.IsFile(_, keep base, temp, work, focus counter)`

*Methode*

```text
IsFile: ist der Pfad eine gewöhnliche Datei? carry = 1: ja. Sonst wie bei IsDir.
```

### `Fs.Delete(_, keep base, focus counter)`

*Methode*

```text
Delete: löscht eine Datei (kein Verzeichnis).
```

### `Fs.MakeDir(_, keep base, focus counter)`

*Methode*

```text
MakeDir: legt ein Verzeichnis an (Rechte 0755). Gibt es es schon: carry = 0, $counter = 17.
```

### `Fs.RemoveDir(_, keep base, focus counter)`

*Methode*

```text
RemoveDir: löscht ein leeres Verzeichnis.
```

### `Fs.Rename(_, keep base, keep temp, focus counter)`

*Methode*

```text
Rename: benennt $base in $temp um (oder verschiebt im selben Dateisystem). Eine vorhandene Datei $temp wird ersetzt.
```

