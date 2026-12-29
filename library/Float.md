# Float

**Floating-point numbers: check text, normalize and convert from/to float32**

## Include

```
import <Float.ibyt>
```

Call: `call Float.Method(...)` (register lists and effects are given at the methods below).

## Overview

```text
Purpose:    Normalize checks a number text and appends ".0" if there is no dot.
            FromText reads a number text as float32, ToText writes a float32 with a fixed number of decimal places.
```

## Methods

### `Float.Normalize(keep base, item, admin)`

*asm method*

```text
Float.Normalize: checks a number text and appends ".0" if there is no point. $base = 0-terminated text (after the 0, 2 bytes must be free).
Carry = 1: valid. Carry = 0: invalid, text unchanged. $base is preserved.
```

### `Float.FromText(_, keep base, focus counter, item, admin)`

*asm method* · Preparation: `prepare $base@Text`

```text
$base = 0-terminated text: optional "-", digits, one "." or ",", digits. No exponent, no blanks.
At most 18 digits are used (further decimal places are ignored).
Carry = 1: $counter = the float32 bits (lower 32 bits). Carry = 0: not a number or too large.
```

### `Float.ToText(_, keep base, keep temp, keep work, focus counter, item, admin)`

*asm method* · Preparation: `prepare $base@Bits, $temp@Dest, $work@Decimals`

```text
Writes a float32 with a fixed number of decimal places (rounded, with a point) to $temp (at least 32 bytes). $base = float32 bits,
$work = decimal places 0..9. Carry = 1: $counter = length. Carry = 0: NaN, infinite, too large or more than 9 places.
Largest value: about 9e18 divided by 10 to the power of the number of places.
```

A float32 has only about seven valid digits: 16777217 becomes 16777216, and 4.85 is printed with one place as 4.8,
because 4.85 in binary is slightly below. For money and counters an integer field with fixed decimal places is better.

## Example

```
import <Basic.ibyt>
import <Float.ibyt>

byte Number[16]: "42"

Start{
    // "42" becomes "42.0" (after the 0, 2 bytes must be free)
    $pBase@Value: Number
    prepare $base@Value
    call Float.Normalize(keep base, item, admin)
    goto_flag not_carry Failed
    prepare $base@Value
    call Basic.Print(keep base, item, admin)           // 42.0
    exit

    ->Failed->
        $pBase@Text: "not a number\n"
        prepare $base@Text
        call Basic.Print(keep base, item, admin)
}
```
