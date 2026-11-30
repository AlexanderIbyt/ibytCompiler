# Disk

**Sektoren lesen und schreiben, Laufwerke finden (mit ibyt_bare und ibyt_app).**

## Einbinden

```
import <Disk.ibyt>
```

Aufruf: `call Disk.Methode(...)` (Registerlisten und Wirkung stehen bei den Methoden unten).

## Überblick

```text
Aufgabe:    liest und schreibt Sektoren (LBA) auf Laufwerken, die das BIOS kennt: Festplatten, SSDs, USB-Sticks. Standard ist das
            Laufwerk, von dem das System gestartet wurde; SetDrive wählt ein anderes. Info fragt Größe und Sektorgröße ab.
Verfahren:  Das BIOS kann das schon, aber nur im 16-Bit-Modus. Read springt dafür kurz zurück in den Real Mode,
            ruft INT 13h (erweitertes Lesen) auf und kehrt in den 64-Bit-Modus zurück (_bare_bios_call in BootBare.inc).
            Das ist langsam (jeder Aufruf schaltet die CPU zweimal um), aber es läuft mit jedem Laufwerk, das das BIOS kennt.
            In einer ibyt_app bringt das Programm den Umschaltcode selbst mit (library/AppBios.inc, Compiler bindet ihn ein).
Benutzen:   $base: 0   $work: 1   $pTemp: Puffer   call Disk.Read(_, keep base, keep temp, keep work, focus counter, item, admin)
            goto_flag not_carry Fehler        (Write genauso; prepare $base: 0x80 call Disk.SetDrive(keep base); $base: 0x80 call Disk.Info(keep base, focus value, focus counter, admin))
            prepare $base: 0x81 call Disk.Boot(keep base, focus counter, item, admin)        (startet von einem anderen Laufwerk; kehrt bei Erfolg nicht zurueck)
Hinweise:   Sektor 0 ist der Bootsektor. ACHTUNG: Write überschreibt Daten ohne Rückfrage; Sicherheitsabfragen sind Sache des Programms. Während des Aufrufs sind Interrupts aus (außer
            kurz im BIOS); die Tastatur wird dabei gesperrt, ein gedrückter Tastenanschlag bleibt im Controller liegen.
```

## Beispiel

Den Bootsektor lesen und prüfen, ob er mit `55 AA` endet (getestet in QEMU als Platte und als USB-Stick; auf echter Hardware noch nicht):

```
ibyt_bare
import <BasicBare.ibyt>
import <Disk.ibyt>

byte Buf[512]

Start{
    $base@Sector: 0                // Sektor 0
    $work@Count: 1                 // ein Sektor
    $pTemp@Target: Buf             // Ziel
    prepare $base@Sector, $temp@Target, $work@Count
    call Disk.Read(_, keep base, keep temp, keep work, focus counter, item, admin)
    goto_flag not_carry Fehler

    _: Buf[511]
    $base@Number: _
    prepare $base@Number
    call BasicBare.PrintInt(keep base, item)      // 170 (= 0xAA)
    exit

    ->Fehler->
        $pBase@Text: "Lesefehler\n"
        prepare $base@Text
        call BasicBare.Print(keep base, item)
        exit
}
```

## Hinweise

- Jeder Aufruf schaltet die CPU für das BIOS zurück in den 16-Bit-Modus und wieder hinauf. Lieber wenige große Lesevorgänge als viele kleine (`$work` bis beliebig viele Sektoren; intern in Stücken zu 64).
- Der BIOS-Aufruf selbst liegt in `BootBare.inc` und ist damit in **jedem** `ibyt_bare`-Image enthalten (ein Hello World wuchs dadurch von 2048 auf 2560 Byte).
- Kein Schreiben. Kein Zugriff auf andere Laufwerke als das Bootlaufwerk.

## Methoden

### `Disk.Read(_, keep base, keep temp, keep work, focus counter, item, admin)`

*asm-Methode*

```text
Read: liest $work Sektoren ab Sektornummer $base (LBA) nach $pTemp. Ziel muss unter 1 GiB liegen (Identity-Mapping).
Carry = 1: gelesen, $counter = 0.  Carry = 0: Fehler, $counter = Fehlercode des BIOS (zum Beispiel 0x01 ungültiger Aufruf,
0x04 Sektor nicht gefunden, 0xAA Laufwerk nicht bereit).
Intern wird in Stücken zu 64 Sektoren über einen Puffer bei 0x70000 gelesen. Verändert: rax, rcx, rdx, rsi, rdi, r11.
```

### `Disk.SetDrive(keep base)`

*asm-Methode*

```text
SetDrive: $base = BIOS-Laufwerksnummer (0x00 Diskette, 0x80 erste Platte, 0x81 zweite ...). Read und Write benutzen danach dieses
Laufwerk. Verändert: nichts.
```

### `Disk.Redirect(keep base, keep work)`

*asm-Methode*

```text
Redirect: $base = BIOS-Laufwerk (0x80..0x8F), $work = USB-Laufwerk (0xE0..0xE3) oder 0: Read, Write und Info benutzen für dieses BIOS-
Laufwerk dann das USB-Laufwerk. Nötig, wenn das System von einem USB-Stick läuft: nach Usb.Init gehört der Controller dem
Treiber, und das BIOS kann den Stick nicht mehr lesen. 0 hebt die Umleitung auf. Verändert: rax.
```

### `Disk.BootDrive(focus counter)`

*asm-Methode*

```text
BootDrive: → $counter (r12) = Nummer des Laufwerks, von dem ibytBMS gestartet wurde (steht bei 0x4C10). Verändert: nur r12.
```

### `Disk.Info(keep base, focus value, focus counter, admin)`

*asm-Methode*

```text
Info: $base = Laufwerksnummer → Carry = 1: $counter (r12) = Zahl der Sektoren, $value (r8) = Bytes je Sektor.
Carry = 0: das BIOS kennt dieses Laufwerk nicht. Fragt das BIOS (INT 13h, AH=48h). Verändert: rax, rcx, rdx, rsi, rdi, r11, r8, r12.
```

### `Disk.Write(_, keep base, keep temp, keep work, focus counter, item, admin)`

*asm-Methode*

```text
Write: schreibt $work Sektoren ab Sektornummer $base (LBA) aus $pTemp auf das Laufwerk (SetDrive). Sonst wie Read.
ACHTUNG: überschreibt Daten. Carry = 1: geschrieben, $counter = 0. Carry = 0: Fehler, $counter = Fehlercode des BIOS
(0x03 schreibgeschützt, 0x04 Sektor nicht gefunden, 0xAA Laufwerk nicht bereit).
```

### `Disk.Boot(keep base, focus counter, item, admin)`

*asm-Methode*

```text
Boot: $base = BIOS-Laufwerksnummer → startet den Bootsektor dieses Laufwerks (wie ein Bootmanager: Sektor 0 nach 0x7C00, dl = Laufwerk,
Sprung im Real Mode). Bei Erfolg kehrt die Methode NICHT zurueck: der Rechner startet von diesem Laufwerk (zum Beispiel ein
installiertes ibytBMS, Linux, Windows). Carry = 0: nichts gestartet, $counter = Fehlercode des BIOS oder 0x100 = Sektor 0 hat
keine Kennung 0x55AA (kein Bootsektor, zum Beispiel eine leere oder reine Datenplatte). Verändert: alle Register.
```

