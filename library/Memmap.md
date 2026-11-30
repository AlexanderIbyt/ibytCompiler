# Memmap

**die Speicherkarte des BIOS lesen (nur mit ibyt_bare und ibyt_app).**

## Einbinden

```
import <Memmap.ibyt>
```

Aufruf: `call Memmap.Methode(...)` (Registerlisten und Wirkung stehen bei den Methoden unten).

## Überblick

```text
Aufgabe:    sagt, welche Bereiche des Adressraums echter Arbeitsspeicher sind und welche das BIOS fuer sich oder fuer
            Geraete reserviert hat. Ohne diese Karte weiss ein Programm nicht, wie viel RAM der Rechner hat.
Verfahren:  Das BIOS kennt die Karte, aber nur im 16-Bit-Modus (INT 15h, E820h). Die Startstufe (BootBare.inc) holt sie
            einmal, noch im Real Mode, und legt sie bei 0x4000 ab. Memmap liest nur diese Tabelle, es ruft das BIOS nicht
            mehr auf. ibytBMS laesst die Tabelle stehen, deshalb sehen auch Programme (ibyt_app) sie.
Tabelle:    0x4000 "E820" (0x30323845), +4 Anzahl, +8 Eintragsgroesse (24), +12 Flags (Bit 0 = das BIOS kann E820),
            ab 0x4010 je Eintrag 24 Byte: Basis (8), Laenge (8), Art (4), erweiterte Attribute (4).
            Art: 1 nutzbar, 2 reserviert, 3 ACPI-Tabellen (nach dem Lesen frei), 4 ACPI-NVS, 5 defekt, 6 deaktiviert, 7 persistent.
            Bis zu 128 Eintraege, leere Eintraege fehlen.
Benutzen:   call Memmap.Count(focus counter)                       → $counter = Anzahl (0: keine Karte)
            prepare $base: Nummer call Memmap.Entry(focus base)        → $pBase zeigt auf den Eintrag, Carry = 0 wenn die Nummer zu gross ist
            prepare $base: Nummer call Memmap.Get(base, focus counter, focus value, focus unit)          → $counter = Basis, $value = Laenge, $unit = Art; Carry wie bei Entry
            call Memmap.UsableBytes(focus counter)                → $counter = Summe aller nutzbaren Bereiche in Byte
            call Memmap.Top(focus counter)                        → $counter = hoechste Adresse (exklusiv) eines nutzbaren Bereichs
            prepare $base: Adresse call Memmap.RegionEnd(keep base, focus counter)   → $counter = Ende (exklusiv) des nutzbaren Bereichs, der die Adresse
                                                       enthaelt, sonst 0
            prepare $base: Art call Memmap.TypeName(focus base)        → $pBase = Name der Art (0-terminiert)
Hinweise:   Die Eintraege sind nicht sortiert und koennen sich bei sehr alten BIOS-Versionen ueberlappen (Summen sind dann zu
            gross). Programme sehen zunächst nur das erste GiB (Identity-Mapping von ibytBMS); mit Paging.MapAll wird der Rest erreichbar. Speicher darueber ist gemeldet, aber
            nicht erreichbar.
```

## Beispiel

Alle Bereiche der Speicherkarte mit Anfang und Größe in KiB ausgeben (getestet in QEMU; auf echter Hardware noch nicht):

```
ibyt_bare
import <BasicBare.ibyt>
import <Memmap.ibyt>

int64 Pos{ Index: 0 }

Start{
    call Memmap.Count(focus counter)
    compare($counter@Count = 0) goto_true Keine

    ->Weiter->
        $base@Index: Pos.Index
        prepare $base@Index
        call Memmap.Get(base, focus counter, focus value, focus unit)
        goto_flag not_carry Ende
        $base@Number: $counter@Start
        $work@Digits: 12
        prepare $base@Number, $work@Digits
        call BasicBare.PrintHexFix(keep base, keep work, item)
        $base@Char: 10
        prepare $base@Char
        call BasicBare.PutChar(keep base, item, admin)
        Pos.Index++
        goto Weiter↑

    ->Keine->
        $pBase@Text: "keine Speicherkarte\n"
        prepare $base@Text
        call BasicBare.Print(keep base, item)

    ->Ende->
}
```

Hinweis: Die Tabelle legt die Startstufe von ibyt_bare bei 0x4000 ab (siehe Kopf der Bibliothek). Wer den Bereich 0x4000 bis 0x4C0F überschreibt, zerstört die Karte.

## Methoden

### `Memmap.Count(focus counter)`

*asm-Methode*

```text
Count: Anzahl der Eintraege → $counter (r12). 0, wenn das BIOS keine Karte geliefert hat. Verändert: nur r12.
```

### `Memmap.Entry(focus base)`

*asm-Methode*

```text
Entry: $base = Nummer (0-basiert) → $pBase = Zeiger auf den Eintrag (24 Byte). Carry = 1: ok, Carry = 0: keine Karte oder
Nummer zu gross ($base bleibt dann unveraendert). Verändert: rax.
```

### `Memmap.Get(base, focus counter, focus value, focus unit)`

*asm-Methode*

```text
Get: $base = Nummer (0-basiert) → $counter (r12) = Basisadresse, $value (r8) = Laenge in Byte, $unit (r9) = Art.
Carry = 1: ok, Carry = 0: keine Karte oder Nummer zu gross. Verändert: rax.
```

### `Memmap.UsableBytes(focus counter)`

*asm-Methode*

```text
UsableBytes: Summe der Laengen aller Eintraege der Art 1 → $counter (r12). Verändert: rax, rcx, rdx.
```

### `Memmap.Top(focus counter)`

*asm-Methode*

```text
Top: hoechste Endadresse (exklusiv) eines nutzbaren Eintrags → $counter (r12), 0 ohne Karte. Verändert: rax, rcx, rdx.
```

### `Memmap.RegionEnd(keep base, focus counter)`

*asm-Methode*

```text
RegionEnd: $base = Adresse → $counter (r12) = Ende (exklusiv) des nutzbaren Eintrags, der die Adresse enthaelt; 0, wenn
keiner sie enthaelt. Verändert: rax, rcx, rdx.
```

### `Memmap.TypeName(focus base)`

*asm-Methode*

```text
TypeName: $base = Art → $pBase = Zeiger auf den Namen (0-terminiert). Verändert: rax.
```

