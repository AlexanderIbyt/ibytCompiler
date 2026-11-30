# GpuI915 – Intel-Grafik (i915) über den Kernel

Stand 2026-11-01. **`Open` bis `Store`, der Baukasten und der Blitter laufen auf Hardware (i5-4210M, HD 4600). `Compute` (Stufe 6, Ausführungseinheiten) läuft ebenfalls auf Hardware: die GPU hat die Ergebnisse von 65536 Gruppen richtig berechnet.** Nur Linux (`needs not ibyt_bare`), nur Intel mit dem Treiber `i915` (entworfen für Haswell, Gen 7.5). Kein C, keine libc, kein Mesa: die Bibliothek spricht die ioctl-Schnittstelle des Kernels (`/dev/dri/renderD128`) über `Sys`. Plan und Hintergründe: `ibyt-62-Gpu.md`.

Konvention wie `Sys`: carry = 1 Erfolg, `$counter` = Ergebnis; carry = 0 Fehler, `$counter` = errno. Alle Methoden haben die volle Registerliste `(_, base, temp, work, index, counter, slot, value, unit)`.

| Methode | Eingabe | Ergebnis |
|---|---|---|
| `Open` | – | `$counter` = fd. Versucht `renderD128`, `renderD129`, `card0` |
| `Close` | – | – |
| `Param` | `$base` = Nummer (`PARAM_CHIPSET_ID` 4, `PARAM_CMD_PARSER` 28, `PARAM_REVISION` 32) | `$counter` = Wert |
| `Alloc` | `$base` = Bytes | `$counter` = handle (Speicher auf der Karte, auf 4096 aufgerundet) |
| `Free` | `$base` = handle | – |
| `Write` | `$base` = handle, `$temp` = Zeiger, `$work` = Bytes, `$index` = Offset im Objekt | – |
| `Read` | wie `Write`, `$temp` = Zielpuffer | – |
| `Wait` | `$base` = handle | wartet höchstens 2 s; `$counter` = 62 (ETIME) bei Zeitablauf |
| `Store` | `$base` = handle des Ziels, `$work` = 32-Bit-Zahl, `$index` = Byte-Offset (durch 4 teilbar) | die **GPU** schreibt die Zahl ins Objekt |

`Store` baut einen Befehlsstapel aus `MI_STORE_DATA_IMM` (`0x10000002`, 4 Wörter) und `MI_BATCH_BUFFER_END` (`0x05000000`), legt ihn als Objekt an, schickt ihn mit `GEM_EXECBUFFER2` auf den Render-Ring und wartet. Die Zieladresse trägt der Kernel über eine Relocation ein (Stapel Byte 8).

Typische Fehler: `1` (EPERM) oder `13` (EACCES) = keine Rechte auf den Render-Knoten (Gruppe `render` oder `video`); `22` (EINVAL) beim Absenden = der Befehlsprüfer des Kernels hat den Stapel abgelehnt oder ein Feld stimmt nicht; `2` (ENOENT) = keine Karte.

Beispiel: `apps/gpuhello/Main.ibyt`.

## Befehlsstapel-Baukasten und Blitter (Stufe 4)

Der **Blitter** ist die Kopiereinheit der Karte (eigener Befehlsstrom, Ring 3 = `RING_BLITTER`). Er füllt Rechtecke aus 32-Bit-Punkten, kopiert sie und verknüpft Quelle und Ziel bitweise (Raster-Operation, ROP). Damit rechnet die GPU auf ganzen Puffern, ohne dass ein Programm auf den Ausführungseinheiten läuft.

| Methode | Eingabe | Wirkung |
|---|---|---|
| `Begin` | – | fängt einen eigenen Stapel an |
| `Emit` | `$base` = Wort | hängt ein 32-Bit-Wort an (höchstens 60). carry = 0, `$counter` = 7, wenn voll |
| `Reloc` | `$base` = handle, `$temp` = Byte-Offset im Objekt, `$work` = 1 wenn die GPU schreibt | hängt ein Wort an, das der Kernel mit der Kartenadresse überschreibt (höchstens 8 je Stapel) |
| `Submit` | `$base` = Ring (`RING_RENDER` 1, `RING_BLITTER` 3) | schließt den Stapel ab (Ende + Auffüllen), schickt ihn ab und wartet; die Ziele erkennt die Bibliothek aus den Relocations |
| `Fill` | `$base` = Ziel, `$work` = Breite in Punkten, `$index` = Höhe, `$slot` = Zeilenlänge in Byte, `$value` = Farbe | `XY_COLOR_BLT` |
| `Blit` | `$base` = Quelle, `$temp` = Ziel, `$work` = Breite, `$index` = Höhe, `$slot` = Zeilenlänge, `$value` = ROP | `XY_SRC_COPY_BLT` |

ROP: `ROP_COPY` (Ziel = Quelle), `ROP_XOR` (Ziel = Ziel xor Quelle), `ROP_AND`, `ROP_OR`. Breite und Höhe 1 bis 32767, Zeilenlänge mindestens Breite mal 4 und unter 32768, sonst carry = 0 und `$counter` = 22. Das Rechteck beginnt am Anfang der Objekte; sie müssen mindestens Höhe mal Zeilenlänge Byte groß sein.

Befehle: `XY_COLOR_BLT` = `0x54300004` (6 Wörter: Befehl, `0x03F00000 | Zeilenlänge`, links oben, rechts unten (Höhe << 16 | Breite), Zieladresse, Farbe). `XY_SRC_COPY_BLT` = `0x54F00006` (8 Wörter: Befehl, `0x03000000 | ROP << 16 | Zeilenlänge`, Ziel links oben, Ziel rechts unten, Zieladresse, Quelle links oben, Quell-Zeilenlänge, Quelladresse). Die Kodierung stammt aus dem Gedächtnis (Intel-Handbuch und Mesa), nicht aus einer Quelle, die hier abrufbar war.

Beispiel: `apps/gpubench/Main.ibyt` (Füllen, Kopieren, XOR mit Zeit und MB/s, GPU gegen CPU, mit Vergleich der Ergebnisse).

## Rechnen auf den Ausführungseinheiten (Stufe 6)

`Compute` startet ein fertig kodiertes Rechenprogramm (Kernel) auf den Ausführungseinheiten (EU) der Karte, nicht auf dem Blitter.

| Methode | Eingabe | Wirkung |
|---|---|---|
| `Compute` | `$base` = handle des Ausgabepuffers, `$temp` = seine Größe in Byte (Vielfaches von 32), `$work` = Anzahl Gruppen | jede Gruppe ist ein EU-Thread (SIMD8) und schreibt 32 Byte: acht Mal (Gruppennummer + 1000); wartet auf das Ende |

Der Ausgabepuffer braucht mindestens 32 mal Gruppenzahl Byte. Fehler wie bei `Submit`: `22` = der Befehlsprüfer hat einen der Rechenbefehle abgelehnt, `62` = die Karte hängt oder der Kernel läuft nicht (der Kernel setzt sie nach einigen Sekunden zurück).

**Aufbau des Stapelobjekts (4096 Byte):** Byte 0 bis 183 die Befehle; ab Byte 512 die Zustandsdaten: Kernel (512), Interface Descriptor (768), Bindungstabelle (832), Oberflächenzustand (896, Puffer-Typ RAW). `STATE_BASE_ADDRESS` zeigt Oberflächen-, Dynamik- und Instruktionsbasis auf das Stapelobjekt selbst (Relocation mit handle 0 = der Stapel, Delta 1 = Änderungsbit). Die Basisadresse des Ausgabepuffers steht im Oberflächenzustand bei Byte 900 (eigene Relocation).

**Befehlsfolge:** `PIPE_CONTROL` (Leeren, Stall), `PIPELINE_SELECT` (GPGPU), `STATE_BASE_ADDRESS`, `MEDIA_VFE_STATE`, `MEDIA_INTERFACE_DESCRIPTOR_LOAD`, `GPGPU_WALKER`, `PIPE_CONTROL` (Daten-Cache leeren), Ende. Kodierung der Befehle aus `gen75.xml` (Mesa genxml Haswell) und dem Ablauf in Mesas `gen7_cs_state.c`.

**Der Kernel** (sechs EU-Befehle, je 16 Byte): `mov(8) r112 <- r0` (Kopf der Nachricht), `shl(1) r112.2 <- r0.1 << 1` (Versatz in Oword = Gruppennummer mal 2; `r0.1` ist die Gruppennummer X), `add(8) r113 <- r0.1 + 1000`, `send(8)` an SFID 10 (Daten-Cache) mit `OWORD_BLOCK_WRITE` (Typ 8, Steuerung 2 Oword), Nachrichtenlänge 2, ohne EOT; dann `mov(8) r120 <- r0` und `send(8)` an SFID 7 (Thread-Spawner) mit EOT, Beschreibung `0x82000010`. Die Bitpositionen sind gegen `brw_structs.h` aus Mesa geprüft.

**Gelernt auf der Karte (2026-11-01):** Ein Rechen-Thread endet nicht mit einem Schreibzugriff mit EOT, sondern mit einer Nachricht an den Thread-Spawner, und dort muss Bit 4 (Resource Select) gesetzt sein (`0x82000010`, nicht `0x82000000`); sonst wartet der Thread auf die Freigabe eines URB-Eintrags, den es nicht gibt, und die Karte hängt (Fehler 62; `/sys/class/drm/card0/error` zeigt `IPEHR` = letzter `PIPE_CONTROL`, `ACTHD` hinter dem Stapel). Die rechte Ausführungsmaske für SIMD8 ist `0xFF`. Die Werte RAW (`0x1FF`) für das Oberflächenformat und Typ 8 (OWORD Block Write) sind damit auf Haswell bestätigt. Die Diagnosestufen von `Compute` (`$index` = 0 voll, 1 ohne Walker, 2 Kernel nur Thread-Ende, Bit 4 = URB-Variante) bleiben für künftige Fehlersuche.

Beispiel: `apps/gpucompute/Main.ibyt` (vier Gruppen zum Nachsehen, dann 65536 Gruppen gegen die CPU mit Zeit und Vergleich).

## Vektor-Rechnen mit Lesen und Schreiben (Stufe 7)

`Mix` lässt die EU ein ganzes Feld aus 32-Bit-Zahlen lesen, jede Zahl in 1 bis 16 Runden mischen und das Ergebnis in einen zweiten Puffer schreiben.

| Methode | Eingabe | Wirkung |
|---|---|---|
| `Mix` | `$base` = handle Eingabepuffer, `$temp` = handle Ausgabepuffer, `$work` = Anzahl Zahlen (Vielfaches von 8, mindestens 8), `$index` = Runden (1 bis 16) | je Zahl und Runde: `x = x + 0x9E3779B9; x ^= x << 13; x ^= x >> 17; x ^= x << 5`; wartet auf das Ende |

Ungültige Werte: Übertrag 0, `$counter` = 22. Beide Puffer brauchen mindestens 4 mal Zahlenanzahl Byte. Fehler wie bei `Compute` (`22` Befehlsprüfer, `62` Karte hängt).

**Aufbau:** ein EU-Thread (SIMD8) bearbeitet acht Zahlen = 32 Byte. Gruppennummer × 2 ist der Oword-Versatz. Der Kernel liest einen `OWORD_BLOCK_READ` (Typ 0, Steuerung 2 Oword, Antwortlänge 1) aus Bindungstabellen-Eintrag 0, rechnet die Runden (je Runde 7 EU-Befehle, kopiert), schreibt mit `OWORD_BLOCK_WRITE` in Eintrag 1 und beendet sich mit der Nachricht an den Thread-Spawner (`0x82000010`). Die Zustandsdaten (4608 Byte) liegen ab Byte 512 des Stapelobjekts; Deskriptor bei 2560, Bindungstabelle 2624, Oberflächen 2688 und 2752, Basisadressen als Relocations (lesend / schreibend).

**Stand:** läuft auf Hardware (2026-11-01, i5-4210M): Ergebnis identisch mit der CPU. 1 Million Zahlen: 1 Runde GPU 2938 µs gegen CPU 2038 µs (skalar) und 1991 µs (SSE2); 16 Runden GPU 6824 µs gegen 27930 µs und 6899 µs. Siehe `claude/ibyt-65`.

Beispiel: `apps/gpuvec/Main.ibyt` (1 048 576 Zahlen, 1 und 16 Runden; GPU gegen CPU skalar und SSE2, Zeit und Vergleich).

## Beispiel

```
import <Basic.ibyt>
import <Sys.ibyt>
import <GpuI915.ibyt>

Start{
    // Intel-Grafik öffnen und die Chip-Kennung lesen
    call GpuI915.Open(=)
    goto_flag not_carry Fehler

    $base@Param: 4                                    // PARAM_CHIPSET_ID
    prepare $base@Param
    call GpuI915.Param(=)
    $base@Number: $counter@ChipId
    prepare $base@Number
    call Basic.PrintHex(keep base, item, admin)

    call GpuI915.Close(=)
    exit

    ->Fehler->
        // $counter = errno (1/13 = keine Rechte auf den Render-Knoten)
        $pBase@Text: "keine Intel-Grafik\n"
        prepare $base@Text
        call Basic.Print(keep base, item, admin)
}
```
