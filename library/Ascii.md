# Ascii

**Standard ASCII characters (0–127) as defines**

## Include

```
import <Ascii.ibyt>
```

Call: `call Ascii.Method(...)` (register lists and effects are given at the methods below).

## Overview

```text
Purpose: instead of every programmer building their own defines
for character codes, they simply import this module
and use uniform, checked constants.
Example:
  import <Ascii.ibyt>
  prepare $base: NEWLINE call IO.AddBufChar(keep base, item, admin)
Deliberately DEFINE, not enum8 — ASCII codes are fixed numbers
given by history, without running-count semantics,
each value stands on its own.
Range: only 0–127 (classic 7-bit ASCII). Umlauts/extensions
are deliberately not included — a module of its own would make sense for that.
```

## Example

```
import <Basic.ibyt>
import <Ascii.ibyt>

Start{
    // Instead of numbers the code uses the names of the characters: 72 = 'H', NEWLINE = 10
    $base@Char: 72
    prepare $base@Char
    call Basic.PrintChar(keep base, item, admin)
    $base@Char: NEWLINE
    prepare $base@Char
    call Basic.PrintChar(keep base, item, admin)
}
```
