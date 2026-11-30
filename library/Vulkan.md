# Vulkan

**GPU-Rechnen über die Systembibliothek `libvulkan.so.1`** (ibyt-66, `extern`).

Im Gegensatz zu `GpuI915` (Kernel direkt, nur Intel Haswell) spricht diese Bibliothek den Vulkan-Lader an. Jede Karte, die einen Vulkan-Treiber hat (Intel, AMD, NVIDIA, auch Software wie `llvmpipe`), ist damit erreichbar. Das Programm wird dynamisch gebunden und braucht auf dem Rechner `libvulkan1` und den Treiber der Karte (Ubuntu: `sudo apt install libvulkan1 mesa-vulkan-drivers`).

## Einbinden

```
import <Basic.ibyt>
import <Vulkan.ibyt>
```

`extern "libvulkan.so.1"` steht schon in der Bibliothek; das Programm muss nichts weiter schreiben.

## Ablauf

| Methode | Eingabe | Wirkung / Ergebnis |
|---|---|---|
| `Init` | | lädt Vulkan, legt eine Instanz an. `$counter` = Anzahl der Geräte (1 bis 8) |
| `DeviceInfo` | `$base` = Gerätenummer | `$counter` = Typ (1 integrierte GPU, 2 diskrete GPU, 3 virtuell, 4 CPU/Software), `$work` = Hersteller-Kennung, `$temp` = Zeiger auf den Namen (nullterminiert, gültig bis zum nächsten `DeviceInfo`) |
| `Select` | `$base` = Gerätenummer | wählt das Gerät, sucht eine Warteschlange mit Rechenfähigkeit, legt Shader, Pipeline, Deskriptoren, Befehlspuffer an |
| `Alloc` | `$base` = Bytes | legt einen Puffer an, für CPU und GPU sichtbar und gleichgehalten; `$counter` = handle (1 bis 8) |
| `Pointer` | `$base` = handle | `$counter` = Adresse des Puffers im Speicher der CPU (die CPU liest und schreibt direkt, ohne Kopie) |
| `Mix` | `$base` = Eingabe-handle, `$temp` = Ausgabe-handle, `$work` = Zahlen, `$index` = Runden (1 bis 16) | die GPU liest die Zahlen, mischt jede in den Runden und schreibt das Ergebnis; wartet auf das Ende |
| `Close` | | gibt die Instanz frei |

Die Aufgabe von `Mix` ist dieselbe wie bei `GpuI915.Mix`: `x = x + 0x9E3779B9; x ^= x << 13; x ^= x >> 17; x ^= x << 5`, je Runde. Zahlen: 1 bis 4 194 240 (höchstens 65535 Gruppen zu 64).

Alle Methoden haben die volle Registerliste; **carry = 1** Erfolg, **carry = 0** Fehler mit `$counter` = Fehlernummer: 1 bis 255 ist das Vulkan-Ergebnis ohne Vorzeichen (9 = `VK_ERROR_INCOMPATIBLE_DRIVER`, 3 = kein Speicher, …); 1000 kein Vulkan-Gerät, 1001 Gerätenummer ungültig, 1002 keine Rechenwarteschlange, 1003 kein sichtbarer Speicher, 1004 zu viele Puffer (höchstens 8), 1005 falsche handles oder Werte.

## Wie es gebaut ist
- Die Funktionen holt `LoadFns` über `vkGetInstanceProcAddr` in eine Tabelle; `Cf` ruft sie mit den Argumenten aus dem Feld `Arg` (C-Aufrufkonvention, Stack ausgerichtet; sechs Argumente in Registern, zwei auf dem Stack). Nur ein `extern` ist im Quelltext nötig.
- Die Vulkan-Strukturen entstehen im Arbeitsfeld `Sc` mit `Poke32`/`Poke64`/`PokeP`; die Byte-Versätze stehen in den Kommentaren (Vulkan-Spezifikation 1.0, x86-64).
- Der Compute-Shader (SPIR-V, 511 Wörter) steht als Zuweisungen in `LoadShader`; Quelle `tools/vulkan/mix.comp`, erzeugt mit `glslangValidator`.
- Aufgeräumt wird nur die Instanz (`Close`); Puffer, Pipeline und Geräte gibt das Betriebssystem beim Beenden frei.

## Grenzen
- Höchstens 8 Geräte, 8 Puffer, eine Aufgabe (`Mix`). Eigene Shader sind noch nicht vorgesehen (das Feld `Spirv` ist fest).
- Keine Prüfung der Pufferlängen gegen die Zahlenmenge.
- Der Haswell-Treiber `hasvk` (Mesa) meldet „Haswell Vulkan support is incomplete“. Compute lief trotzdem: Hardwaretest auf Intel HD 4600 (2026-11-01) mit richtigem Ergebnis, 1 Runde 1838 µs, 16 Runden 7207 µs (siehe ibyt-67).
- Auf Systemen ohne Vulkan startet das Programm nicht (Lader: „cannot open shared object file“).

Beispiel: `apps/vkvec/Main.ibyt` (Geräteliste, dann 1 048 576 Zahlen mit 1 und 16 Runden: GPU gegen CPU skalar und SSE2, mit Zeit und Vergleich).

## Beispiel

```
import <Basic.ibyt>
import <Vulkan.ibyt>

Start{
    // Vulkan laden und die Geräte zählen
    call Vulkan.Init(=)
    goto_flag not_carry KeinVulkan
    $base@Number: $counter@Devices
    prepare $base@Number
    call Basic.PrintInt(keep base, item, admin)       // Zahl der Geräte (1 bis 8)

    call Vulkan.Close(=)
    exit

    ->KeinVulkan->
        $pBase@Text: "kein Vulkan\n"
        prepare $base@Text
        call Basic.Print(keep base, item, admin)
}
```
