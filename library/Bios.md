# Bios

**beliebige BIOS-Aufrufe (INT n) aus dem 64-Bit-Modus (nur mit ibyt_bare und ibyt_app).**

## Einbinden

```
import <Bios.ibyt>
```

Aufruf: `call Bios.Methode(...)` (Registerlisten und Wirkung stehen bei den Methoden unten).

## Überblick

```text
Aufgabe:    Das BIOS bietet viele Dienste (Grafikkarte INT 10h, Platten INT 13h, Uhr INT 1Ah, ...), aber nur im 16-Bit-Modus.
            Bios schaltet dafuer kurz zurueck in den Real Mode, ruft den Interrupt auf und kehrt in den 64-Bit-Modus zurueck.
            Vbe benutzt es fuer den Grafikmodus, Disk fuer die Platten.
Verfahren:  Der Umschaltcode steht in library/BiosThunk.inc (ibyt_bare: in der Startstufe, ibyt_app: der Compiler bindet ihn
            in das Programm ein). Die Register stehen in einem Block, den man mit Put setzt und mit Get liest. Jeder Aufruf
            schaltet die CPU zweimal um: er ist langsam (Millisekunden), aber fuer Einstellungen wie den Grafikmodus egal.
Register:   Nummer 0 eax, 1 ebx, 2 ecx, 3 edx, 4 esi, 5 edi, 6 ebp (je 32 Bit), 7 es, 8 ds (je 16 Bit, Segmente).
Benutzen:   call Bios.Clear(_, admin)                          alle Register auf 0 (zuerst aufrufen)
            prepare $base: Nummer, $work: Wert call Bios.Put(keep base, keep work)
            prepare $base: Nummer call Bios.Get(keep base, focus counter)            → $counter = Wert
            prepare $base: 0x10 call Bios.Int(keep base)              → Carry = Carry-Flag des BIOS nach dem Aufruf
            call Bios.Buffer(focus counter)                         → $counter = 0x70000 (64 KiB Austauschpuffer unter 1 MiB)
            Beispiel (Textmodus 80x25 einstellen):  call Bios.Clear(_, admin)  prepare $base: 0, $work: 3 call Bios.Put(keep base, keep work)  $base: 0x10  call Bios.Int(keep base)
Hinweise:   Zeiger, die das BIOS bekommt oder zurueckgibt, sind Real-Mode-Adressen Segment:Offset unter 1 MiB. Der Puffer bei
            0x70000 hat Segment 0x7000, Offset 0..65535; ein Programm legt Daten fuer das BIOS dorthin (es = 0x7000, edi = 0) und
            liest Antworten von dort. Disk und Vbe benutzen denselben Puffer. Waehrend des Aufrufs sind Interrupts aus (ausser
            kurz im BIOS), die Tastatur ist gesperrt, ein gedrueckter Anschlag bleibt im Controller liegen. Verändert die
            Register rax, rcx, rdx, rsi, rdi, r11 (Bios.Int).
```

## Methoden

### `Bios.Clear(_, admin)`

*asm-Methode*

```text
Clear: alle Register des Blocks auf 0. Verändert: rax, rcx, rdi.
```

### `Bios.Put(keep base, keep work)`

*asm-Methode*

```text
Put: $base = Registernummer (0..8), $work = Wert. Nummern ausserhalb von 0..8 werden ignoriert. Verändert: nichts.
```

### `Bios.Get(keep base, focus counter)`

*asm-Methode*

```text
Get: $base = Registernummer (0..8) → $counter (r12) = Wert (Nummer ausserhalb: 0). Verändert: nur r12.
```

### `Bios.Int(keep base)`

*asm-Methode*

```text
Int: $base = Interruptnummer (zum Beispiel 0x10) → ruft das BIOS mit den Registern des Blocks auf, schreibt die Antworten
zurueck. Carry = 1: das BIOS hat das Carry-Flag gesetzt (bei den meisten Diensten ein Fehler). Verändert: rax, rcx, rdx, rsi, rdi, r11.
```

### `Bios.Buffer(focus counter)`

*asm-Methode*

```text
Buffer: → $counter (r12) = 0x70000, Anfang des 64-KiB-Austauschpuffers unter 1 MiB (Segment 0x7000). Verändert: nur r12.
```

## Beispiel

```
ibyt_bare
import <BasicBare.ibyt>
import <Bios.ibyt>

Start{
    // Textmodus 80x25 einstellen: INT 10h, AH = 0, AL = 3
    call Bios.Clear(_, admin)                         // alle Registerwerte auf 0
    $base@Register: 0                                 // Nummer 0 = eax
    $work@Value: 3
    prepare $base@Register, $work@Value
    call Bios.Put(keep base, keep work)
    $base@Interrupt: 0x10
    prepare $base@Interrupt
    call Bios.Int(keep base)

    $pBase@Text: "Textmodus gesetzt\n"
    prepare $base@Text
    call BasicBare.Print(keep base, item)
}
```
