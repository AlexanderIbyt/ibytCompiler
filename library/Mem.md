# Mem

**Memory blocks (binary data, 0 bytes belong to it; for strings there is String).**

## Include

```
import <Mem.ibyt>
```

Call: `call Mem.Method(...)` (register lists and effects are given at the methods below).

## Methods

### `Mem.Compare(keep base, keep temp, keep work, focus counter, item)`

*asm method*

```text
Compare: compares $work bytes from $base with $work bytes from $temp. SSE2, 16 bytes per step.
carry = 1: equal, $counter = $work.  carry = 0: different, $counter = index of the first differing byte.
Example:  prepare $pBase: A, $pTemp: B, $work: 4096 call Mem.Compare(keep base, keep temp, keep work, focus counter, item) goto_flag not_carry Different
```

## Example

```
import <Basic.ibyt>
import <Mem.ibyt>

byte A[16]: "Hello World"
byte B[16]: "Hello Wald"

Start{
    // compares the first 5 bytes: equal
    $pBase@First: A
    $pTemp@Second: B
    $work@Length: 5
    prepare $base@First, $temp@Second, $work@Length
    call Mem.Compare(keep base, keep temp, keep work, focus counter, item)
    goto_flag carry Equal
    $pBase@Text: "verschieden\n"
    prepare $base@Text
    call Basic.Print(keep base, item, admin)
    exit

    ->Equal->
        $pBase@Text: "equal\n"
        prepare $base@Text
        call Basic.Print(keep base, item, admin)
}
```
