# ibyt – Bibliothek

Jedes Modul hat hier eine eigene Beschreibung (`Name.md`) mit allen öffentlichen Methoden, Registerlisten und Hinweisen. Einbinden mit `import <Name.ibyt>`.

| Modul | Zweck | öffentliche Methoden |
|---|---|---|
| [Acpi](Acpi.md) | ACPI-Tabellen des BIOS finden und lesen: Zahl der Prozessorkerne (nur mit ibyt_bare und ibyt_app). | 3 |
| [Args](Args.md) | Kommandozeile lesen. | 2 |
| [Ascii](Ascii.md) | Standard-ASCII-Zeichen (0–127) als Defines | 0 |
| [Basic](Basic.md) | kleine Hilfsmethoden. | 26 |
| [BasicBare](BasicBare.md) | wie Basic, aber fuer ibyt_bare (kein Betriebssystem, keine Syscalls). | 30 |
| [Bios](Bios.md) | beliebige BIOS-Aufrufe (INT n) aus dem 64-Bit-Modus (nur mit ibyt_bare und ibyt_app). | 5 |
| [Build](Build.md) | startet nasm und ld automatisch | 2 |
| [Console](Console.md) | das Standardmodul für Text im Terminal (Linux): Bildschirm löschen, Cursor setzen, Farben, Zeilen einlesen, einzelne Tasten ohne Warten. | 14 |
| [ConsoleGfx](ConsoleGfx.md) | Konsolen-Spiele: Punktgrafik (ein Punkt = 2 Zeichen breit), Sprites, Tastatur ohne Warten. | 20 |
| [Disk](Disk.md) | Sektoren lesen und schreiben, Laufwerke finden (mit ibyt_bare und ibyt_app). | 7 |
| [Dns](Dns.md) | Namen auflösen: "example.org" -> IP-Adresse (nur Linux, ohne libc, über Net). | 3 |
| [Fat](Fat.md) | Dateien von FAT-Laufwerken lesen (FAT12, FAT16, FAT32; mit ibyt_bare und ibyt_app). | 17 |
| [Float](Float.md) | Gleitkommazahlen: Text prüfen und normalisieren | 1 |
| [Fs](Fs.md) | Dateien und Verzeichnisse prüfen, löschen, umbenennen (nur Linux, baut auf Sys auf). | 8 |
| [Gfx](Gfx.md) | Zeichnen im Grafikmodus: Pixel, Rechtecke, Linien, Text (nur mit ibyt_bare und ibyt_app; 32 Bit je Pixel). | 12 |
| [Heap](Heap.md) | Speicher zur Laufzeit (Linux, mmap/munmap, ohne libc) | 4 |
| [Http](Http.md) | HTTP/1.1 Client und kleiner Server (nur Linux, ohne libc, über Net und Dns). | 11 |
| [IO](IO.md) | Dateien lesen und schreiben, Text in Puffer sammeln (Linux, Systemaufrufe) | 15 |
| [IOBare](IOBare.md) | Ausgabe für ibyt_bare (ohne Betriebssystem) | 7 |
| [Keyboard](Keyboard.md) | PS/2- und USB-Tastatur ohne Betriebssystem (nur mit ibyt_bare, zusammen mit BasicBare benutzen). | 5 |
| [Math](Math.md) | Ganzzahl-, Bit- und Float-Mathematik | 45 |
| [Mem](Mem.md) | Speicherblöcke (Binärdaten, 0-Bytes gehören dazu; für Strings gibt es String). | 1 |
| [Memmap](Memmap.md) | die Speicherkarte des BIOS lesen (nur mit ibyt_bare und ibyt_app). | 7 |
| [Net](Net.md) | Netzwerk: TCP und UDP, Client und Server, IPv4 und IPv6 (nur Linux, über die Systemaufrufe, ohne libc). | 20 |
| [Paging](Paging.md) | den ganzen Arbeitsspeicher erreichbar machen (nur mit ibyt_bare und ibyt_app). | 2 |
| [Pci](Pci.md) | PCI-Geräte finden und ihre Konfiguration lesen und schreiben (nur mit ibyt_bare und ibyt_app). | 3 |
| [Sort](Sort.md) | Sortieren und Suchen (Heapsort: immer O(n log n), braucht keinen Zusatzspeicher). | 5 |
| [Sound](Sound.md) | einfache Töne und Melodien (Linux, über den Player aplay) | 4 |
| [String](String.md) | Funktionen für 0-terminierte Byte-Strings (ASCII). | 25 |
| [Sys](Sys.md) | dünne Schicht über den Linux-Systemaufrufen (nur Linux, nicht für ibyt_bare). | 33 |
| [Table](Table.md) | Kleine Schlüssel-Wert-Tabelle im Speicher: aufbauen, sortieren, suchen (Heapsort + binäre Suche). | 8 |
| [Time](Time.md) | Unix-Zeit, Datum, Uhrzeit, Wochentag und Formatierung. | 14 |
| [Timer](Timer.md) | Zeitmessung: CPU-Ticks und Nanosekunden | 3 |
| [Usb](Usb.md) | USB-3-Controller (xHCI) finden, starten, Geräte erkennen, USB-Speicher als Laufwerke und USB-Tastatur benutzen (nur mit ibyt_bare und ibyt_app). | 11 |
| [Vbe](Vbe.md) | Grafikmodus der Grafikkarte einstellen (VESA BIOS Extensions; nur mit ibyt_bare und ibyt_app). | 13 |
