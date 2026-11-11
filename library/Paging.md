# Paging

**den ganzen Arbeitsspeicher erreichbar machen (nur mit ibyt_bare und ibyt_app).**

## Einbinden

```
import <Paging.ibyt>
```

Aufruf: `call Paging.Methode(...)` (Registerlisten und Wirkung stehen bei den Methoden unten).

## Überblick

```text
Aufgabe:    ibytBMS und ibyt_bare bilden beim Start nur das erste GiB ab (Identity-Mapping). Alles darueber ist zwar im RAM,
            aber fuer die CPU nicht erreichbar. Paging baut aus der Speicherkarte (Memmap) neue Seitentabellen und schaltet
            um. Danach sind alle Adressen bis mindestens 4 GiB (oder bis zum obersten nutzbaren RAM, hoechstens 64 GiB)
            lesbar und beschreibbar, jede Adresse bleibt gleich (Identity: virtuell = physisch).
Verfahren:  2-MiB-Seiten. Eine 2-MiB-Seite wird als normaler Speicher (Write-Back, mit Cache) eingetragen, wenn sie
            nutzbares RAM (Art 1) oder ACPI-Tabellen (Art 3) enthaelt. Alles andere (Geraete, APIC, Grafikspeicher, das
            Loch unter 4 GiB, reservierte Bereiche) wird ohne Cache eingetragen, damit die CPU keine veralteten Geraetewerte
            liest. Die erste Seite (0 bis 2 MiB: BIOS-Bereiche, VGA, Stack, Programm) bleibt immer normal.
            Pro GiB braucht es eine Tabellenseite (4096 Byte). Die oberen Ebenen (PML4, PDPT) liegen schon bei 0x1000 und
            0x2000; MapAll liest sie ueber CR3 und traegt nur die neuen Tabellen im PDPT ein.
Benutzen:   call Paging.Need()                        → $counter = Bytes, die der Platz fuer die Tabellen haben muss
            prepare $base: Platz call Paging.MapAll()         → Carry = 1: fertig, $counter = oberste abgebildete Adresse (exklusiv)
                                                        Carry = 0: nichts geaendert (Platz nicht 4096-ausgerichtet oder
                                                        keine Speicherkarte)
            Platz: eine 4096-ausgerichtete Adresse im ersten GiB (also schon erreichbar), mit Need() Bytes frei, die weder
            das Programm noch Stack noch Daten belegen. Beispiel: 0x800000 (8 MiB), wenn das Programm kleiner ist.
Hinweise:   Aufruf einmal am Anfang des Programms. Der Platz gehoert danach den Seitentabellen und darf nicht mehr
            beschrieben werden. Ein Programm ist nur sicher, wenn es nur Adressen benutzt, die die Speicherkarte als
            nutzbar meldet (Memmap.RegionEnd). Auf echter Hardware noch nicht getestet.
```

## Methoden

### `Paging.Need`

*asm-Methode*

```text
Need: wie viel Platz MapAll braucht → $counter (r12) = Bytes (4096 je GiB). Verändert: rax, rcx, rdx, rsi.
```

### `Paging.MapAll`

*asm-Methode*

```text
MapAll: $base = Platz (4096-ausgerichtet, Need() Bytes) → neue Seitentabellen, umschalten.
Carry = 1: ok, $counter (r12) = oberste abgebildete Adresse (exklusiv). Carry = 0: nichts geaendert.
Verändert: rax, rcx, rdx, rsi, rdi, r11, CR3.
```

