# Mem

**Speicherblöcke (Binärdaten, 0-Bytes gehören dazu; für Strings gibt es String).**

## Einbinden

```
import <Mem.ibyt>
```

Aufruf: `call Mem.Methode(...)` (Registerlisten und Wirkung stehen bei den Methoden unten).

## Methoden

### `Mem.Compare(keep base, keep temp, keep work, focus counter, item)`

*asm-Methode*

```text
Compare: vergleicht $work Byte ab $base mit $work Byte ab $temp. SSE2, 16 Byte pro Schritt.
carry = 1: gleich, $counter = $work.  carry = 0: ungleich, $counter = Index des ersten abweichenden Bytes.
Beispiel:  prepare $pBase: A, $pTemp: B, $work: 4096 call Mem.Compare(keep base, keep temp, keep work, focus counter, item) goto_flag not_carry Anders
```

## Beispiel

```
import <Basic.ibyt>
import <Mem.ibyt>

byte A[16]: "Hallo Welt"
byte B[16]: "Hallo Wald"

Start{
    // Vergleicht die ersten 5 Byte: gleich
    $pBase@First: A
    $pTemp@Second: B
    $work@Length: 5
    prepare $base@First, $temp@Second, $work@Length
    call Mem.Compare(keep base, keep temp, keep work, focus counter, item)
    goto_flag carry Gleich
    $pBase@Text: "verschieden\n"
    prepare $base@Text
    call Basic.Print(keep base, item, admin)
    exit

    ->Gleich->
        $pBase@Text: "gleich\n"
        prepare $base@Text
        call Basic.Print(keep base, item, admin)
}
```
