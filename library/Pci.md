# Pci

**PCI-Geräte finden und ihre Konfiguration lesen und schreiben (nur mit ibyt_bare und ibyt_app).**

## Einbinden

```
import <Pci.ibyt>
```

Aufruf: `call Pci.Methode(...)` (Registerlisten und Wirkung stehen bei den Methoden unten).

## Überblick

```text
Aufgabe:    Fast alle Geräte eines PCs (USB-Controller, Netzwerk, Grafik, SATA) melden sich über den PCI-Konfigurationsraum.
            Pci liest und schreibt ihn und sucht Geräte nach ihrer Klasse. Damit finden Treiber ihre Hardware.
Verfahren:  Zugriffsmechanismus 1: Adresse nach Port 0xCF8, Daten über Port 0xCFC. Eine Geräteadresse ist eine Zahl
            (Bus << 16) | (Gerät << 11) | (Funktion << 8) | Register; das Register ist ein Vielfaches von 4 (ein dword).
            Find geht die Busse 0 bis 255, Geräte 0 bis 31, Funktionen 0 bis 7 durch.
Benutzen:   prepare $base: Adresse call Pci.Read()            → $counter = dword aus dem Konfigurationsraum
            prepare $base: Adresse, $work: Wert call Pci.Write()
            prepare $base: Klasse, $work: Nummer call Pci.Find()   → Carry = 1: $counter = Adresse (Register 0) des Geräts
                                                         Carry = 0: es gibt kein Gerät mit dieser Nummer
            Klasse: (Klassencode << 16) | (Unterklasse << 8) | Programmierschnittstelle, zum Beispiel 0x0C0330 für xHCI
            (USB 3). Nummer 0 ist das erste Gerät, 1 das zweite usw.
Hinweise:   Nur Konfigurationsraum, keine Interrupts. Auf echter Hardware noch nicht getestet.
```

## Methoden

### `Pci.Read`

*asm-Methode*

```text
Read: $base = Adresse → $counter (r12) = dword. $base bleibt erhalten. Verändert: rax, rdx, r12.
```

### `Pci.Write`

*asm-Methode*

```text
Write: $base = Adresse, $work = Wert (dword). Verändert: rax, rdx.
```

### `Pci.Find`

*asm-Methode*

```text
Find: $base = Klasse, $work = Nummer → Carry = 1: $counter (r12) = Adresse des Geräts. Carry = 0: keines.
$base und $work bleiben erhalten. Verändert: rax, rcx, rdx, rsi, rdi, r11, r12.
```

