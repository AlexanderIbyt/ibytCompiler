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
Benutzen:   call Acpi.CpuCount(solid base, focus counter)                      → $counter = Zahl der Kerne (0: nicht gefunden oder nicht erreichbar)
            call Acpi.Find(focus counter)                          → $counter = Adresse des RSDP (0: nicht gefunden)
            prepare $base: Kennung   call Acpi.Table(solid base, solid value, solid unit, focus counter)
                                              → $counter = Adresse der Tabelle (0: nicht da); Kennung als Zahl,
                                                        zum Beispiel 0x43495041 fuer "APIC" (MADT)
Hinweise:   Nur lesen. Es wird nur geprueft, dass die Tabelle im abgebildeten Speicher liegt und ihre Summe 0 ergibt (bei der
            MADT). Auf echter Hardware noch nicht getestet.
```

## Methoden

### `Acpi.Find`

*asm-Methode*

```text
Find: sucht den RSDP → $counter (r12) = Adresse, 0 wenn keiner gefunden. Verändert: rax, rcx, rdx, rsi, r11, r12.
```

### `Acpi.Table`

*asm-Methode*

```text
Table: $base = Kennung (4 Zeichen als Zahl) → $counter (r12) = Adresse der Tabelle, 0 wenn es sie nicht gibt oder sie nicht
abgebildet ist. $base bleibt erhalten. Verändert: rax, rcx, rdx, rsi, rdi, r11, r12.
```

### `Acpi.CpuCount`

*asm-Methode*

```text
CpuCount: Zahl der eingeschalteten Prozessorkerne laut MADT → $counter (r12). 0, wenn keine MADT da ist, sie nicht erreichbar
ist oder ihre Summe nicht stimmt. Verändert: rax, rcx, rdx, rsi, rdi, r11, r12.
```

