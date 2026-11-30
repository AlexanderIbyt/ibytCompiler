# Usb

**USB-3-Controller (xHCI) finden, starten, Geräte erkennen, USB-Speicher als Laufwerke und USB-Tastatur benutzen (nur mit ibyt_bare und ibyt_app).**

## Einbinden

```
import <Usb.ibyt>
```

Aufruf: `call Usb.Methode(...)` (Registerlisten und Wirkung stehen bei den Methoden unten).

## Überblick

```text
Aufgabe:    USB-Treiber für ibytBMS. Stufe 1: findet den xHCI-Controller am PCI-Bus, holt ihn vom BIOS, setzt ihn zurück,
            schaltet die Anschlüsse (Ports) ein und liefert Daten des Controllers und den Zustand jedes Anschlusses.
            Stufe 2: startet den Controller (Befehls- und Ereignisring), setzt die Anschlüsse mit Geräten zurück, vergibt
            Adressen und liest die Beschreibungen (Deskriptoren) der Geräte: Hersteller, Produkt, Klasse, Endpunkte.
            Folgende Stufen: USB-Speicher (Mass Storage), USB-Tastatur (HID).
Verfahren:  Der Controller wird über seinen Registerblock im Speicher (MMIO, Basisadresse = PCI-BAR0) bedient. Init
            schaltet im PCI-Befehlsregister Speicherzugriff und Bus-Master ein, liest die Fähigkeitsregister (Version,
            Zahl der Slots und Ports), übernimmt den Controller vom BIOS (USB Legacy Support: BIOS-Semaphore weg, SMI aus),
            hält ihn an, setzt ihn zurück (HCRST) und schaltet die Spannung der Anschlüsse ein. Kein Interrupt, alles Polling.
            Warten geschieht mit Zählschleifen über Registerlesen und mit der TSC (rund 20 ms bis 80 ms für das Einschalten).
Benutzen:   import <Pci.ibyt>  import <Paging.ibyt>  import <Usb.ibyt>      (Bibliotheken binden sich nicht gegenseitig ein)
            prepare $base: Platz call Paging.MapAll(keep base, focus counter, item, admin)                  vorher einmal: der Registerblock liegt im oberen Adressraum
            call Usb.Init(keep base, keep work, keep value, keep unit, focus counter, item, admin)                                    → Carry = 1: $counter = Zahl der Anschlüsse
                                                                 Carry = 0: $counter = Fehlercode (siehe unten)
            prepare $base: Nummer call Usb.Info(keep base, focus counter)                      → Carry = 1: $counter = Wert (Nummern siehe unten)
            prepare $base: Anschluss call Usb.PortStatus(keep base, focus counter)             → Carry = 1: $counter = PORTSC (Anschluss 1 bis Zahl der Ports)
            call Usb.Need(focus counter)                                    → $counter = Bytes, die der Arbeitsbereich für Start haben muss
            prepare $base: Platz call Usb.Start(keep base, keep work, keep temp, keep value, keep unit, focus counter, item, admin)                      → Carry = 1: Controller läuft; Carry = 0: $counter = Fehlercode
            call Usb.Scan(keep work, keep temp, keep value, keep unit, focus counter, admin)                                    → Carry = 1: $counter = Zahl der erkannten Geräte (höchstens 4)
            prepare $base: Gerät, $work: Feld call Usb.DevInfo(keep base, keep work, focus counter)        → Carry = 1: $counter = Wert (Felder siehe unten)
            Platz: 4096-ausgerichtete Adresse unter 4 GiB in abgebildetem Speicher, Need() Bytes frei und danach dem
            Treiber vorbehalten (Beispiel: 0x1000000, wenn Paging.MapAll bei 0x800000 liegt).
Fehlercodes: 1 kein xHCI-Controller gefunden
            2 Registerblock nicht abgebildet (vorher Paging.MapAll aufrufen)
            3 Controller lässt sich nicht anhalten (Zeitüberschreitung)
            4 Controller-Reset hängt (Zeitüberschreitung)
            5 BAR0 unbrauchbar (Ein-/Ausgabe-BAR, 0 oder Controller antwortet nicht)
            6 Start: Init lief nicht oder Platz falsch (nicht 4096-ausgerichtet oder über 4 GiB)
            7 Start: Seitengröße des Controllers nicht 4 KiB oder zu viele Scratchpad-Puffer
            8 Start: Controller läuft nicht an
            9 Start: der erste Befehl (No-Op) wird nicht beantwortet
Info:       0 HCIVERSION (BCD, 0x0100 = 1.0)       4 Basisadresse des Registerblocks
            1 Slots (höchste Geräteanzahl)          5 Größe eines Kontexts (32 oder 64 Byte)
            2 Anschlüsse                            6 PCI-Adresse des Controllers (Bus<<16 | Gerät<<11 | Funktion<<8)
            3 PCI Hersteller | Gerät << 16          7 64-Bit-Adressierung (0 oder 1)
            8 Zahl der erkannten Geräte (nach Scan)
DevInfo:    0 Anschluss (1..)   1 Geschwindigkeit (wie PORTSC)   2 Vendor-ID   3 Produkt-ID   6 Slot-Nummer
            4 Gerät: Klasse | Unterklasse << 8 | Protokoll << 16 (Klasse 0 = steht in der Schnittstelle, 9 = Hub)
            5 Schnittstelle: Klasse | Unterklasse << 8 | Protokoll << 16 (08 06 50 = Speicher, 03 01 01 = Tastatur)
            7 Endpunktadressen: Bulk-In | Bulk-Out << 8 | Interrupt-In << 16 (0 = keiner)
            8 Paketgrößen Bulk: In | Out << 16   9 Interrupt: Paketgröße | Intervall << 16
            10 Schnittstellennummer | Konfigurationsnummer << 8
PORTSC:     Bit 0 Gerät angeschlossen (CCS), Bit 1 Anschluss aktiv (PED), Bit 4 im Reset, Bits 5 bis 8 Zustand (PLS),
            Bit 9 Spannung an (PP), Bits 10 bis 13 Geschwindigkeit (1 Full 12 MBit/s, 2 Low 1,5 MBit/s, 3 High 480 MBit/s,
            4 Super 5 GBit/s, 5 Super+ 10 GBit/s), Bit 17 Anschlussänderung (CSC)
Hinweise:   Nach Init ist der Controller angehalten (R/S = 0) und zurückgesetzt; Start startet ihn. Ein Hub wird erkannt (Klasse 9),
            aber nicht bedient: Geräte hinter einem Hub erscheinen nicht. Höchstens 4 Geräte an den Hauptanschlüssen.
            Der Controller muss in einem abgebildeten Bereich liegen, sonst Fehler 2. Auf echter Hardware noch nicht getestet.
```

## Methoden

### `Usb.Init(keep base, keep work, keep value, keep unit, focus counter, item, admin)`

*asm-Methode*

```text
Init: findet den ersten xHCI-Controller, übernimmt, resettet ihn und schaltet die Anschlüsse ein.
Carry = 1: $counter (r12) = Zahl der Anschlüsse. Carry = 0: $counter = Fehlercode. Verändert: rax, rcx, rdx, rsi, rdi, r11, r12.
```

### `Usb.Info(keep base, focus counter)`

*asm-Methode*

```text
Info: $base = Nummer (0 bis 7, siehe oben) → Carry = 1: $counter (r12) = Wert. Carry = 0: kein Controller (Init lief nicht)
oder falsche Nummer. Verändert: rax, r12.
```

### `Usb.PortStatus(keep base, focus counter)`

*asm-Methode*

```text
PortStatus: $base = Anschluss (1 bis Zahl der Ports) → Carry = 1: $counter (r12) = PORTSC. Carry = 0: falsche Nummer
oder Init lief nicht. Verändert: rax, rcx, r12.
```

### `Usb.Need(focus counter)`

*asm-Methode*

```text
Need: Größe des Arbeitsbereichs für Start → Carry = 1: $counter (r12) = Bytes. Carry = 0: Init lief nicht.
Verändert: rax, rcx, r12.
```

### `Usb.Start(keep base, keep work, keep temp, keep value, keep unit, focus counter, item, admin)`

*asm-Methode*

```text
Start: $base = Platz (siehe oben) → Carry = 1: Controller läuft. Carry = 0: $counter (r12) = Fehlercode (2, 6, 7, 8, 9).
Verändert: rax, rcx, rdx, rsi, rdi, r11, r12.
```

### `Usb.Scan(keep work, keep temp, keep value, keep unit, focus counter, admin)`

*asm-Methode*

```text
Scan: geht alle Anschlüsse mit Gerät durch und erkennt die Geräte. Carry = 1: $counter (r12) = Zahl der Geräte (0 bis 4).
Carry = 0: $counter = 6 (Start lief nicht). Ruft man Scan erneut auf, beginnt es von vorn (Slots werden neu vergeben).
Verändert: rax, rcx, rdx, rsi, rdi, r11, r12.
```

### `Usb.DevInfo(keep base, keep work, focus counter)`

*asm-Methode*

```text
DevInfo: $base = Gerät (0 bis Zahl-1), $work = Feld (0 bis 10, siehe oben) → Carry = 1: $counter (r12) = Wert.
Carry = 0: falsches Gerät oder Feld. Verändert: rax, rcx, r12.
```

### `Usb.Mount(keep work, keep temp, keep value, keep unit, focus counter)`

*asm-Methode*

```text
Mount: richtet alle erkannten USB-Speicher (Schnittstelle 08 06 50, Sektorgröße 512) als Laufwerke ein: 0xE0, 0xE1, ...
Carry = 1: $counter (r12) = Zahl der Laufwerke (0 bis 4). Carry = 0: $counter = 6 (Scan lief nicht).
Danach gehen Disk.SetDrive(keep base), Disk.Read, Disk.Write und Disk.Info auf den Stick (Bibliothek Disk importieren).
Verändert: rax, rcx, rdx, rsi, rdi, r11, r12.
```

### `Usb.Read(_)`, `Usb.Write`

*asm-Methoden*

```text
Read/Write: $index = Laufwerk (0 = erstes), $base = Sektor, $pTemp = Puffer, $work = Zahl der Sektoren.
Carry = 1: fertig, $counter = 0. Carry = 0: $counter = 0xAA (kein solches Laufwerk), 0x04 (hinter dem Ende)
oder 0x100 + Status beziehungsweise Completion Code des USB-Transfers. Write überschreibt ohne Rückfrage.
```

### `Usb.DiskSize(_)`

*asm-Methode*

```text
DiskSize: $index = Laufwerk → Carry = 1: $counter (r12) = Zahl der Sektoren, $value (r8) = 512. Carry = 0: kein solches Laufwerk.
```

### `Usb.KeyStart(keep work, keep value, keep unit, focus counter)`

*asm-Methode*

```text
KeyStart: richtet die erste USB-Tastatur (Schnittstelle 03 01 01, Boot-Protokoll) ein. Danach liefert Keyboard.TryKey/GetKey auch ihre Tasten
(Bibliothek Keyboard importieren; Layout, Shift und AltGr wie bei PS/2). Aufrufen nach Scan.
Carry = 1: $counter (r12) = Nummer des Geräts. Carry = 0: $counter = 6 (Scan lief nicht), 10 (keine Tastatur), 11 (Einrichten schlug fehl).
Es gibt keine Tastenwiederholung, und eine zweite Tastatur wird nicht bedient. Verändert: rax, rcx, rdx, rsi, rdi, r11, r12.
```

Wie es zusammenhängt: `KeyStart` trägt bei 0x4CA0 eine Abfrage-Routine ein. `Keyboard.TryKey` ruft sie auf, wenn kein Scancode bereitliegt; sie liest fertige Tastenberichte, wandelt die Änderungen in Scancodes (Satz 1) um und legt sie in einen Ring bei 0x4C60, aus dem `TryKey` sie wie PS/2-Bytes liest. Läuft ein Programm unter ibytBMS, das USB schon gestartet hat, funktioniert die USB-Tastatur deshalb auch dort ohne eigenen Usb-Code.

## Beispiel

Controller starten, Geräte erkennen und ausgeben (das fertige Programm liegt als `apps/usbinfo`; getestet in QEMU mit `-device qemu-xhci -device usb-kbd -device usb-storage`, auf echter Hardware noch nicht):

```
ibyt_bare
import <BasicBare.ibyt>
import <Paging.ibyt>
import <Pci.ibyt>
import <Usb.ibyt>

Start{
    $base@Space: 0x800000
    prepare $base@Space
    call Paging.MapAll(keep base, focus counter, item, admin)    // der Registerblock des Controllers liegt über 1 GiB
    call Usb.Init(keep base, keep work, keep value, keep unit, focus counter, item, admin)
    goto_flag not_carry Fehler
    call Usb.Need(focus counter)
    $base@Space: 0x1000000                                       // Arbeitsbereich: Ringe, Kontexte, Puffer
    prepare $base@Space
    call Usb.Start(keep base, keep work, keep temp, keep value, keep unit, focus counter, item, admin)
    goto_flag not_carry Fehler
    call Usb.Scan(keep work, keep temp, keep value, keep unit, focus counter, admin)
    goto_flag not_carry Fehler
    $base@Number: $counter@Devices
    prepare $base@Number
    call BasicBare.PrintInt(keep base, item)                     // Zahl der Geräte
    exit

    ->Fehler->
        $pBase@Text: "kein USB\n"
        prepare $base@Text
        call BasicBare.Print(keep base, item)
        exit
}
```

## Hinweise

- Stufe 4 (Tastatur): Das fertige Beispiel liegt als `apps/usbkey`. Getestet in QEMU (`-machine pc,i8042=off -device qemu-xhci -device usb-kbd`). Ohne PS/2-Controller liest man am Port 0x64 dauernd 0xFF; Keyboard erkennt das jetzt. Auf echter Hardware noch nicht getestet; manche Tastaturen melden sich nur im Boot-Protokoll richtig (SET_PROTOCOL wird gesendet).
- Nach Init gehört der Controller dem Treiber: das BIOS kann USB-Sticks nicht mehr lesen (INT 13h). Läuft das System von einem USB-Stick, vorher die Anfänge der BIOS-Laufwerke merken und danach mit Disk.Redirect auf die USB-Laufwerke umleiten (ibytBMS macht das beim Start).

- Stufe 3 (Speicher): Das fertige Beispiel liegt als `apps/usbdisk` (Mount, Größe, Sektor lesen, Testsektor schreiben und vergleichen; **schreibt auf das Laufwerk**, nur mit Teststick). Nur Sektorgröße 512 und 32-Bit-LBA; ein Stick, der nicht antwortet, wird nicht neu zurückgesetzt (kein Stall-/Reset-Recovery). Getestet in QEMU mit `-device qemu-xhci -device usb-storage`, auf echter Hardware noch nicht.

- Nur Controller mit xHCI-Schnittstelle (Klasse 0C0330), der erste gefundene. Rechner mit nur EHCI/UHCI (vor etwa 2012) bleiben außen vor.
- Auf Rechnern mit EHCI **und** xHCI (wie viele Laptops um 2013) hängen manche Buchsen zunächst am EHCI-Controller und werden erst vom BIOS oder Treiber an den xHCI umgeschaltet. Dann zeigt Init Anschlüsse ohne Gerät. Bei Intel-Controllern schaltet `Init` jetzt selbst um (wie Linux: PCI-Register USB3PRM 0xDC → USB3_PSSEN 0xD8 und XUSB2PRM 0xD4 → XUSB2PR 0xD0, danach rund 100 ms Wartezeit). Auf echter Hardware noch nicht getestet; ohne Intel-Register liest man 0 und nichts ändert sich. Rechner mit nur EHCI (kein xHCI) bleiben weiter außen vor.
- Die Wartezeiten sind Zählschleifen über Registerzugriffe beziehungsweise TSC-Takte, keine festen Millisekunden. Befehle und Übertragungen warten 1 bis 2,5 Sekunden auf eine Antwort.
- Der Registerblock des Controllers wird nur mit dword-Zugriffen gelesen (QEMU liefert bei Byte- und Wortzugriffen auf Fähigkeits- und Anschlussregister Unsinn). Ausnahme: das Setzen des Betriebssystem-Semaphors bei der BIOS-Übergabe schreibt ein einzelnes Byte, wie Linux es tut.
- Scratchpad-Puffer (viele echte Controller verlangen welche, QEMU keine) sind eingebaut, aber noch nicht an echter Hardware geprüft.
- Alle Geräte müssen direkt am Controller hängen; ein Hub wird erkannt (Klasse 9), seine Anschlüsse aber nicht bedient.
- QEMU mit `-machine q35` startet bisher kein ibyt_bare-Image (auch Hello World nicht); getestet wurde mit dem Standardrechner `pc`.
