# Table

**Kleine Schlüssel-Wert-Tabelle im Speicher: aufbauen, sortieren, suchen (Heapsort + binäre Suche).**

## Einbinden

```
import <Table.ibyt>
```

Aufruf: `call Table.Methode(...)`. Kein Heap und kein Betriebssystem nötig, das Modul läuft auch auf BareMetal.

## Überblick

```text
Zeile:    16 Byte = Schlüssel (int64, vorzeichenbehaftet) + Wert (int64: eine Zahl oder ein Zeiger auf einen Text).
Speicher: gehört dem Programmierer, ein int64-Feld mit  6 + 2 * Zeilen + Text / 8  Einträgen (100 Zeilen, 800 Byte Text: public int64 Namen[306]).
          Die ersten 6 Einträge (48 Byte) sind der Kopf (Anzahl, Reserve, Sortiert-Flag, Text belegt, Text Reserve), dann die Zeilen, dann der Textblock.
Suchen:   binär, wenn die Tabelle sortiert ist, sonst linear. Add in aufsteigender Schlüsselfolge hält sie sortiert,
          sonst holt Sort es nach. Doppelte Schlüssel sind erlaubt, Find liefert dann irgendeinen davon.
Carry:    1 = Erfolg / gefunden, 0 = voll / nicht da.
Alle Methoden lassen die Registerwerte außer den gelisteten (und den Scratch-Registern) unverändert.
```

## Beispiel

PCI-Hersteller nachschlagen (getestet):

```
import <Basic.ibyt>
import <Table.ibyt>

public int64 Namen[30]          // 6 + 2 * 8 Zeilen + 64 / 8 Text

Start{
    $pBase: Namen
    $work: 8
    $value: 64
    prepare $base, $work, $value
    call Table.Init(keep base, keep work, keep value)

    $pTemp: "8086 Intel\n10DE NVIDIA\n1002 AMD/ATI\n"
    prepare $base, $temp
    call Table.LoadText(keep base, keep temp, focus _, item, admin)

    prepare $base
    call Table.Sort(keep base, focus _, item, admin)

    $temp: 0x10DE
    prepare $base, $temp
    call Table.Lookup(keep base, keep temp, focus counter, focus value, focus _, item)
    // carry = 1: $value zeigt auf "NVIDIA"
}
```

## Methoden

### `Table.Init(keep base, keep work, keep value)`
*asm-Methode.* Macht aus dem Feld ab `$base` eine leere Tabelle mit Platz für `$work` Zeilen und `$value` Byte Text (für `LoadText`, sonst 0).

### `Table.Clear(keep base)`
*asm-Methode.* Leert die Tabelle, die Reserve bleibt.

### `Table.Count(keep base, focus counter)`
*asm-Methode.* `$counter` = Anzahl der Zeilen.

### `Table.Add(keep base, keep temp, keep value, focus _, item)`
*asm-Methode.* Hängt die Zeile an (`$temp` = Schlüssel, `$value` = Wert). carry = 1: ok. carry = 0: die Tabelle ist voll.
Kommt der Schlüssel nicht größer als der letzte, ist die Tabelle danach unsortiert.

### `Table.LoadText(keep base, keep temp, focus _, item, admin)`
*asm-Methode.* Liest Zeilen der Form `8086 Intel` aus dem 0-terminierten Text `$temp` und hängt sie an.
Schlüssel = Hexzahl (ohne `0x`, ohne Vorzeichen), ein Leerzeichen, dann der Name bis zum Zeilenende (`\n`) oder zum Textende.
Die Namen werden in den Textblock der Tabelle kopiert, der Wert der Zeile zeigt dorthin. Leere Zeilen sind erlaubt.
carry = 1: alles gelesen. carry = 0: eine Zeile ist ungültig oder Zeilen oder Textblock sind voll (die Zeilen davor bleiben).
Mehrere Aufrufe nacheinander sind möglich, denn ein Text in ibyt hat höchstens 253 Zeichen. Eine Zeile darf nicht über zwei Texte gehen.
So wird eine lange feste Liste (PCI-Hersteller, Gerätenamen) als Daten statt als Code abgelegt.

### `Table.Sort(keep base, focus _, item, admin)`
*asm-Methode.* Sortiert nach dem Schlüssel aufsteigend (Heapsort, ohne Zusatzspeicher, nicht stabil). Bei schon sortierter Tabelle geschieht nichts.

### `Table.Find(keep base, keep temp, focus counter, focus _, item)`
*asm-Methode.* Sucht den Schlüssel `$temp`. carry = 1: gefunden, `$counter` = Zeilennummer (ab 0).
carry = 0: nicht da, `$counter` = Stelle zum Einsortieren (sortiert) oder die Anzahl der Zeilen (unsortiert).

### `Table.At(keep base, keep counter, focus temp, focus value, focus _)`
*asm-Methode.* Liest Zeile Nr. `$counter`. carry = 1: `$temp` = Schlüssel, `$value` = Wert. carry = 0: die Zeile gibt es nicht.

### `Table.Lookup(keep base, keep temp, focus counter, focus value, focus _, item)`
*asm-Methode.* Find und gleich den Wert holen. carry = 1: `$value` = Wert, `$counter` = Zeilennummer. carry = 0: nicht da.
