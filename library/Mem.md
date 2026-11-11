# Mem

**Speicherblöcke (Binärdaten, 0-Bytes gehören dazu; für Strings gibt es String).**

## Einbinden

```
import <Mem.ibyt>
```

Aufruf: `call Mem.Methode(...)` (Registerlisten und Wirkung stehen bei den Methoden unten).

## Methoden

### `Mem.Compare(solid base, solid temp, solid work, focus counter)`

*asm-Methode*

```text
Compare: vergleicht $work Byte ab $base mit $work Byte ab $temp. SSE2, 16 Byte pro Schritt.
carry = 1: gleich, $counter = $work.  carry = 0: ungleich, $counter = Index des ersten abweichenden Bytes.
Beispiel:  prepare $pBase: A, $pTemp: B, $work: 4096 call Mem.Compare(solid base, solid temp, solid work, focus counter) goto_flag not_carry Anders
```

