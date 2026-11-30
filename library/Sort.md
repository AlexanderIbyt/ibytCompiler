# Sort

**Sortieren und Suchen (Heapsort: immer O(n log n), braucht keinen Zusatzspeicher).**

## Einbinden

```
import <Sort.ibyt>
```

Aufruf: `call Sort.Methode(...)` (Registerlisten und Wirkung stehen bei den Methoden unten).

## Überblick

```text
Zahlen:   int64-Felder, vorzeichenbehaftet, aufsteigend.      $base = Feld, $work = Anzahl
Texte:    Felder fester Satzlänge, jeder Satz ein 0-terminierter String (zum Beispiel 32 Byte pro Name).
          $base = Feld, $work = Anzahl, $value = Satzlänge in Byte. Sortiert nach Bytewerten (wie String.StrCompare).
Suchen:   nur in schon sortierten Feldern (binäre Suche). carry = 1: gefunden, $counter = Index.
          carry = 0: nicht gefunden, $counter = Stelle, an der der Wert einzusortieren wäre.
Alle Methoden lassen die Registerwerte außer den gelisteten (und den Scratch-Registern) unverändert.
```

## Beispiel

Fünf Zahlen sortieren (getestet, Ausgabe `-3 0 17 40 99`):

```
import <Basic.ibyt>
import <Sort.ibyt>

public int64 Zahlen[5]: {40, -3, 17, 99, 0}

Start{
    $pBase@Numbers: Zahlen
    $work@Count: 5
    prepare $base@Numbers, $work@Count
    call Sort.Sort64(keep base, keep work, focus _, item, admin)     // Zahlen = -3, 0, 17, 40, 99
}
```

Heapsort ist nicht stabil: gleiche Texte können ihre Reihenfolge tauschen. `Search64` und `SearchRecords` suchen binär nur in schon sortierten Feldern.

## Methoden

### `Sort.Sort64(keep base, keep work, focus _, item, admin)`

*asm-Methode*

```text
Sort64: sortiert $work Zahlen ab $base aufsteigend (vorzeichenbehaftet).
Beispiel:  prepare $pBase: Zahlen, $work: 100 call Sort.Sort64(keep base, keep work, focus _, item, admin)
```

### `Sort.Reverse64(keep base, keep work, focus _, item)`

*asm-Methode*

```text
Reverse64: dreht die Reihenfolge von $work Zahlen ab $base um (zusammen mit Sort64 ergibt das absteigend).
```

### `Sort.Search64(keep base, keep work, keep value, focus counter, focus _, item)`

*asm-Methode*

```text
Search64: binäre Suche nach der Zahl $value in $work sortierten Zahlen ab $base.
carry = 1: gefunden, $counter = Index. carry = 0: nicht da, $counter = Index, an dem sie einzusortieren wäre (0 bis $work).
```

### `Sort.SortRecords(keep base, keep work, keep value, focus _, item, keep admin)`

*asm-Methode*

```text
SortRecords: sortiert $work Sätze zu je $value Byte ab $base nach dem Text am Satzanfang (0-terminiert, nach Bytewerten).
Der Satz darf hinter dem Text beliebige Daten tragen; sie wandern mit. Der Text muss in die Satzlänge passen (samt 0-Byte).
Beispiel:  prepare $pBase: Namen, $work: 12, $value: 32 call Sort.SortRecords(keep base, keep work, keep value, focus _, item, keep admin)
```

### `Sort.SearchRecords(keep base, keep temp, keep work, keep value, focus counter, focus _, admin)`

*asm-Methode*

```text
SearchRecords: binäre Suche nach dem Text $temp in $work nach SortRecords sortierten Sätzen zu je $value Byte ab $base.
carry = 1: gefunden, $counter = Index des Satzes. carry = 0: nicht da, $counter = Stelle zum Einsortieren.
```

