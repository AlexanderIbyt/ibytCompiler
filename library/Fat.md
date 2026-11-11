# Fat

**Dateien von FAT-Laufwerken lesen (FAT12, FAT16, FAT32; mit ibyt_bare und ibyt_app).**

## Einbinden

```
import <Fat.ibyt>
```

Aufruf: `call Fat.Methode(...)` (Registerlisten und Wirkung stehen bei den Methoden unten).

## Überblick

```text
Aufgabe:    liest Verzeichnisse und Dateien von Festplatten, SSDs und USB-Sticks, die mit FAT formatiert sind (so sind fast alle
            Sticks und die EFI-Systempartition aller PCs formatiert). Nur lesen, nichts wird geschrieben.
Aufbau:     Disk liest Sektoren (LBA, 512 Byte). Fat sucht zuerst die Partitionen (Sektor 0 als Bootsektor ohne Partitionstabelle
            "Superfloppy", MBR mit vier Einträgen, GPT hinter dem Schutz-MBR), erkennt FAT12/16/32, NTFS und exFAT am Bootsektor und
            bindet eine FAT-Partition ein (Mount). Danach lassen sich Verzeichnisse durchlaufen und Dateien nacheinander lesen.
Benutzen:   import <Disk.ibyt> und import <Fat.ibyt> (Bibliotheken binden sich nicht gegenseitig ein).
            prepare $base: 0x81 call Fat.Scan()               → Carry = 1: $counter = Zahl der Partitionen (0: keine gefunden)
            prepare $base: Nr call Fat.Part()                → Nr ab 1: $counter = Startsektor, $value = Größe in Sektoren,
                                                          $unit = Art (1 FAT12, 2 FAT16, 3 FAT32, 4 NTFS, 5 exFAT, 6 anderes)
            prepare $base: 0x81, $work: 0 call Fat.Mount()    → Partition einbinden; $work = 0: die erste FAT-Partition, sonst Nummer (ab 1).
                                                          Carry = 1: ok. Carry = 0: $counter = Fehler (siehe unten)
            call Fat.Info()                             → $counter = 12, 16 oder 32, $value = Bytes je Cluster, $unit = Zahl der Cluster
            call Fat.Label()                            → $pBase = Name des Laufwerks (0-terminiert, kann leer sein)
            call Fat.Free()                             → $counter = freie Cluster (liest die ganze FAT, bei großen Sticks einige Sekunden)
            prepare $pBase: "/apps" call Fat.DirOpen()         → Verzeichnis zum Durchlaufen öffnen ("/" oder "" = Wurzel)
            call Fat.DirNext()                          → Carry = 1: $counter = Größe, $value = erster Cluster, $unit = Attribute
                                                          (Bit 4 = Verzeichnis, Bit 0 = schreibgeschützt, 1 = versteckt, 2 = System)
                                                          Carry = 0: Ende ($counter = 0) oder Lesefehler ($counter = 1)
            call Fat.Name()                             → $pBase = Name des letzten Eintrags (0-terminiert)
            call Fat.Stamp()                            → $counter = FAT-Datum, $value = FAT-Uhrzeit des letzten Eintrags
            prepare $pBase: "/apps/diskcheck.app" call Fat.Open()  → Carry = 1: $counter = Größe in Byte. Carry = 0: $counter = Fehler
            prepare $pTemp: Puffer, $work: Anzahl call Fat.Read()  → liest ab der aktuellen Stelle, Carry = 1: $counter = gelesene Byte
                                                          (0 am Dateiende, weniger als verlangt nur am Ende)
            prepare $base: Stelle call Fat.Seek()              → $counter = neue Stelle (höchstens die Größe)
            call Fat.Size()  /  call Fat.Pos()          → $counter = Größe / aktuelle Stelle der geöffneten Datei
            call Fat.Unmount()                          → vergisst die eingebundene Partition
            call Fat.BiosError()                        → $counter = BIOS-Fehlercode des letzten fehlgeschlagenen Lesens
Fehler:     1 Lesefehler (Fat.BiosError nennt den Code), 2 nicht gefunden (Pfad) oder keine FAT-Partition, 3 falsche Art (Datei statt
            Verzeichnis oder umgekehrt), 4 diese Partitionsnummer gibt es nicht, 5 diese Partition ist nicht FAT, 6 NTFS (nicht
            unterstützt), 7 exFAT (nicht unterstützt), 8 nichts eingebunden oder keine Datei geöffnet, 9 Clusterkette beschädigt.
Pfade:      Trenner / oder \, Groß- und Kleinschreibung egal, lange Dateinamen (Unicode wird auf ASCII und die deutschen Umlaute des
            PC-Zeichensatzes CP437 abgebildet, sonst ?). "." und ".." im Verzeichnis werden von DirNext übersprungen und in Pfaden
            nicht verstanden. Es gilt immer genau eine eingebundene Partition und eine geöffnete Datei / ein geöffnetes Verzeichnis.
Hinweise:   Sektoren mit 512 Byte (andere Größen meldet Mount als nicht FAT). Erweiterte Partitionen (logische Laufwerke im MBR) werden
            nicht durchsucht. Puffer müssen unter 1 GiB liegen. Fat ruft Disk.SetDrive selbst auf (das Laufwerk von Mount/Scan).
            Die Methoden verändern nur ihre Ausgaberegister und rax, rcx, rdx, rsi, rdi, r11.
```

## Beispiel

Das zweite Laufwerk (zum Beispiel ein USB-Stick) einbinden, `/apps` auflisten und eine Datei in Stücken lesen (getestet in QEMU mit FAT12, FAT16 und FAT32, MBR und GPT; auf echter Hardware noch nicht):

```
ibyt_bare
import <BasicBare.ibyt>
import <Disk.ibyt>
import <Fat.ibyt>

byte Buf[4096]

Start{
    $base: 0x81                      // zweites Laufwerk (siehe Disk.Info)
    $work: 0                         // 0 = die erste FAT-Partition
    call Fat.Mount()
    goto_flag not_carry Fehler

    $pBase: "/apps"
    call Fat.DirOpen()
    goto_flag not_carry Fehler
    ->Weiter
        call Fat.DirNext()
        goto_flag not_carry Ende
        call Fat.Name()               // $pBase = Name
        call BasicBare.Print()
        $base: 10
        call BasicBare.PutChar()
        goto Weiter↑

    ->Ende
        $pBase: "/apps/diskcheck.app"
        call Fat.Open()
        goto_flag not_carry Fehler
        ->Lesen
            $pTemp: Buf
            $work: 4096
            call Fat.Read()
            goto_flag not_carry Fehler
            compare ($counter = 0) goto_true Fertig
            // ... $counter Byte stehen in Buf ...
            goto Lesen↑

    ->Fertig
        exit

    ->Fehler
        $pBase: "Fehler\n"
        call BasicBare.Print()
        exit
}
```

## Hinweise

- **Nur lesen.** Fat schreibt nichts auf das Laufwerk.
- **Eine Partition, eine Datei.** Es ist immer genau eine Partition eingebunden und eine Datei oder ein Verzeichnis offen. Wer mehrere Dateien gleichzeitig braucht, liest sie nacheinander.
- **Partitionen.** `Scan` erkennt Laufwerke ohne Partitionstabelle (ein Bootsektor in Sektor 0, zum Beispiel Disketten und manche Sticks), MBR (vier Einträge) und GPT (die ersten 64 Einträge, höchstens 16 werden gemerkt). Erweiterte Partitionen mit logischen Laufwerken im MBR werden nicht durchsucht. Die Art einer Partition kommt aus dem Bootsektor, nicht aus dem Typ-Byte der Tabelle.
- **FAT12/16/32.** FAT32 erkennt Fat an den Feldern des Bootsektors (wie Linux), FAT12 und FAT16 an der Zahl der Cluster. NTFS und exFAT werden erkannt und mit den Fehlern 6 und 7 abgelehnt, damit ein Programm sagen kann „das ist NTFS“ statt „leer“.
- **Namen.** Lange Namen (VFAT) werden gelesen; Zeichen über 255 werden zu `?`, die deutschen Umlaute und das ß als PC-Zeichensatz CP437 (so zeigt sie auch BasicBare). Namen in Pfaden werden ohne Beachtung von Groß/Klein verglichen. Der kurze Name (`PROGRA~1`) ist bei vorhandenem langen Namen nicht auffindbar. Die Einträge `.` und `..` zeigt `DirNext` nicht, in Pfaden bedeutet `.` „hier“, `..` wird nicht verstanden.
- **Geschwindigkeit.** Jeder Zugriff geht über das BIOS (zwei Moduswechsel je Aufruf). Fat liest zusammenhängende Sektoren eines Clusters in einem Aufruf; Dateien mit großen Clustern (`$work` groß) sind dadurch deutlich schneller als viele kleine Lesevorgänge. `Free` liest die ganze FAT.
- **Sektorgröße.** Nur Laufwerke mit 512 Byte je Sektor (wie Disk).

## Methoden

### `Fat.Scan`

*asm-Methode*

```text
Scan: $base = BIOS-Laufwerk → sucht die Partitionen. Carry = 1: $counter (r12) = Zahl der Partitionen (0 = keine, auch kein einzelner
Bootsektor). Carry = 0: Sektor 0 nicht lesbar, $counter = BIOS-Fehlercode. Hängt eine eingebundene Partition aus.
```

### `Fat.Part`

*asm-Methode*

```text
Part: $base = Nummer (ab 1) einer Partition aus Scan (oder Mount) → Carry = 1: $counter = Startsektor, $value (r8) = Größe in Sektoren,
$unit (r9) = Art (1 FAT12, 2 FAT16, 3 FAT32, 4 NTFS, 5 exFAT, 6 anderes). Carry = 0: es gibt diese Nummer nicht.
```

### `Fat.Mount`

*asm-Methode*

```text
Mount: $base = BIOS-Laufwerk, $work = Partition (0 = die erste FAT-Partition, sonst die Nummer aus Scan ab 1) → bindet sie ein.
Carry = 1: ok. Carry = 0: $counter (r12) = Fehler (1 Lesefehler, 2 keine FAT-Partition, 4 Nummer gibt es nicht, 5 nicht FAT, 6 NTFS, 7 exFAT).
```

### `Fat.Unmount`

*asm-Methode*

```text
Unmount: vergisst die eingebundene Partition und die geöffnete Datei. Verändert: nichts.
```

### `Fat.BiosError`

*asm-Methode*

```text
BiosError: → $counter (r12) = BIOS-Fehlercode des letzten fehlgeschlagenen Lesens. Verändert: nur r12.
```

### `Fat.Info`

*asm-Methode*

```text
Info: → Carry = 1: $counter (r12) = 12, 16 oder 32, $value (r8) = Bytes je Cluster, $unit (r9) = Zahl der Cluster.
Carry = 0: nichts eingebunden.
```

### `Fat.Label`

*asm-Methode*

```text
Label: → $pBase (r14) = Name des Laufwerks aus dem Bootsektor (0-terminiert, höchstens 11 Zeichen, kann leer sein). Verändert: nur r14.
```

### `Fat.Free`

*asm-Methode*

```text
Free: → Carry = 1: $counter (r12) = freie Cluster. Liest die gesamte FAT (bei einem 32-GB-Stick rund 8000 Sektoren, einige Sekunden).
Carry = 0: nichts eingebunden (Fehler 8) oder Lesefehler (Fehler 1).
```

### `Fat.DirOpen`

*asm-Methode*

```text
DirOpen: $pBase = Pfad eines Verzeichnisses ("/" oder "" = Wurzel) → Carry = 1: bereit für DirNext. Carry = 0: $counter = Fehler (1, 2, 3, 8).
```

### `Fat.DirNext`

*asm-Methode*

```text
DirNext: → Carry = 1: nächster Eintrag: $counter (r12) = Größe in Byte, $value (r8) = erster Cluster, $unit (r9) = Attribute;
der Name steht dann bei Fat.Name. Carry = 0: Ende ($counter = 0) oder Lesefehler ($counter = 1) oder nichts geöffnet (8).
```

### `Fat.Name`

*asm-Methode*

```text
Name: → $pBase (r14) = Name des letzten Eintrags von DirNext (oder des Pfadendes von Open), 0-terminiert. Verändert: nur r14.
```

### `Fat.Stamp`

*asm-Methode*

```text
Stamp: → $counter (r12) = FAT-Datum (Bit 0-4 Tag, 5-8 Monat, 9-15 Jahr seit 1980), $value (r8) = FAT-Uhrzeit (Bit 0-4 Sekunden/2, 5-10 Minute,
11-15 Stunde) des letzten Eintrags von DirNext. Verändert: r12, r8.
```

### `Fat.Open`

*asm-Methode*

```text
Open: $pBase = Pfad einer Datei → Carry = 1: geöffnet, $counter (r12) = Größe in Byte, Lesestelle 0. Carry = 0: $counter = Fehler (1, 2, 3 = ist ein
Verzeichnis, 8 = nichts eingebunden). Es ist immer nur eine Datei offen.
```

### `Fat.Read`

*asm-Methode*

```text
Read: $pTemp = Ziel (unter 1 GiB), $work = Anzahl Byte → liest ab der aktuellen Stelle der geöffneten Datei. Carry = 1: $counter (r12) = gelesene
Byte (kleiner als verlangt nur am Dateiende, 0 = Ende). Carry = 0: $counter = Fehler (1 Lesefehler, 8 keine Datei offen, 9 Kette beschädigt);
was vorher gelesen wurde, steht im Puffer. $pTemp und $work bleiben unverändert.
```

### `Fat.Seek`

*asm-Methode*

```text
Seek: $base = neue Stelle in der geöffneten Datei (wird auf die Größe begrenzt) → $counter (r12) = neue Stelle. Carry = 0: keine Datei offen (8).
```

### `Fat.Size`

*asm-Methode*

```text
Size: → $counter (r12) = Größe der geöffneten Datei (0 ohne offene Datei). Verändert: nur r12.
```

### `Fat.Pos`

*asm-Methode*

```text
Pos: → $counter (r12) = aktuelle Lesestelle der geöffneten Datei (0 ohne offene Datei). Verändert: nur r12.
```

