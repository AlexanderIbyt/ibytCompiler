# Acpi

**ACPI-Tabellen des BIOS finden und lesen: Zahl der Prozessorkerne (nur mit ibyt_bare und ibyt_app).**

## Einbinden

```
import <Acpi.ibyt>
```

Aufruf: `call Acpi.Methode(...)` (Registerlisten und Wirkung stehen bei den Methoden unten).

## Überblick

```text
Aufgabe:    Das BIOS legt Beschreibungstabellen im Speicher ab (ACPI). Die MADT ("APIC") zaehlt alle Prozessorkerne auf.
            CPUID kennt nur den Kern, auf dem es gerade laeuft; die MADT kennt alle.
Verfahren:  Find sucht den Wurzelzeiger (RSDP, Text "RSD PTR ") im BIOS-Datenbereich (EBDA) und in 0xE0000-0xFFFFF.
            Table geht durch XSDT (ab ACPI 2.0) oder RSDT und gibt die Tabelle mit der gesuchten Kennung zurueck.
            CpuCount liest die MADT und zaehlt die eingeschalteten Kerne (Local APIC und x2APIC).
            Die Tabellen liegen oft im oberen RAM, zum Beispiel bei 3,9 GiB. ibytBMS bildet nur das erste GiB ab, deshalb
            vorher Paging.MapAll aufrufen. Acpi prueft jeden Zeiger gegen die Obergrenze bei 0x4C18 (Standard 1 GiB,
            Paging.MapAll setzt sie hoeher) und liest nichts, was nicht abgebildet ist. Dann kommt 0 zurueck.
Benutzen:   call Acpi.CpuCount(keep base, focus counter, item, admin)                      → $counter = Zahl der Kerne (0: nicht gefunden oder nicht erreichbar)
            call Acpi.Find(focus counter, item)                          → $counter = Adresse des RSDP (0: nicht gefunden)
            prepare $base: Kennung   call Acpi.Table(keep base, keep value, keep unit, focus counter, item, admin)
                                              → $counter = Adresse der Tabelle (0: nicht da); Kennung als Zahl,
                                                        zum Beispiel 0x43495041 fuer "APIC" (MADT)
Hinweise:   Nur lesen. Es wird nur geprueft, dass die Tabelle im abgebildeten Speicher liegt und ihre Summe 0 ergibt (bei der
            MADT). Auf echter Hardware noch nicht getestet.
```

## Methoden

### `Acpi.Find(focus counter, item)`

*asm-Methode*

```text
Find: sucht den RSDP → $counter (r12) = Adresse, 0 wenn keiner gefunden. Verändert: rax, rcx, rdx, rsi, r11, r12.
```

### `Acpi.Table(keep base, keep value, keep unit, focus counter, item, admin)`

*asm-Methode*

```text
Table: $base = Kennung (4 Zeichen als Zahl) → $counter (r12) = Adresse der Tabelle, 0 wenn es sie nicht gibt oder sie nicht
abgebildet ist. $base bleibt erhalten. Verändert: rax, rcx, rdx, rsi, rdi, r11, r12.
```

### `Acpi.CpuCount(keep base, focus counter, item, admin)`

*asm-Methode*

```text
CpuCount: Zahl der eingeschalteten Prozessorkerne laut MADT → $counter (r12). 0, wenn keine MADT da ist, sie nicht erreichbar
ist oder ihre Summe nicht stimmt. Verändert: rax, rcx, rdx, rsi, rdi, r11, r12.
```

## Beispiel

```
ibyt_bare
import <BasicBare.ibyt>
import <Paging.ibyt>
import <Acpi.ibyt>

Start{
    // Die ACPI-Tabellen liegen oft über 1 GiB: erst den ganzen Speicher abbilden
    $base@Space: 0x800000
    prepare $base@Space
    call Paging.MapAll(keep base, focus counter, item, admin)

    call Acpi.CpuCount(keep base, focus counter, item, admin)
    $base@Number: $counter@Cores
    prepare $base@Number
    call BasicBare.PrintInt(keep base, item)          // Zahl der Prozessorkerne (0 = nicht gefunden)
}
```
