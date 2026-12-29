# IOBare

**Output for ibyt_bare (without an operating system)**

## Include

```
import <IOBare.ibyt>
```

Call: `call IOBare.Method(...)` (register lists and effects are given at the methods below).

## Overview

```text
Like IO, but without files and syscalls. What remains is the output: FPrint, FPrintInt, FPrintChar
write directly to the screen (and COM1), AddBuf / AddBufInt / AddBufChar collect text
in a buffer, SetBuf outputs the buffer. The output itself is done by BasicBare.WriteBuf,
so use them together:   import <BasicBare.ibyt>   import <IOBare.ibyt>
Not included (they need an operating system): Open, Close, Read, MakeDir, GetLength, GetFileName, Source.
```

## Methods

### `IOBare.FPrint(keep base, item)`

*asm method*

```text
r14 = pointer to text (null-terminated)
```

### `IOBare.FPrintInt(keep base, focus value, focus unit, item)`

*asm method*

```text
r14 = number (int64, unsigned), is written as a decimal number
```

### `IOBare.FPrintChar(_)`

*asm method*

```text
r14b = character
```

### `IOBare.AddBuf(keep base, item, admin)`

*asm method*

```text
r14 = pointer to text (null-terminated)
Copies to FileBuffer+position, up to the 0 byte.
Protection: if fewer than 1024 bytes are free, the buffer is written first (SetBuf).
So the buffer never overflows; a SetBuf at the end before Close remains mandatory.
```

### `IOBare.AddBufInt(keep base, focus unit, admin)`

*asm method*

```text
r14 = number (int64), is written as a decimal string into FileBuffer
```

### `IOBare.AddBufChar(keep base, item, admin)`

*asm method*

```text
AddBufChar: appends the character $base (lowest byte) to the output buffer. $base is preserved.
```

### `IOBare.SetBuf(_, item)`

*asm method*

```text
SetBuf: outputs the collected text of the buffer and empties it. Without content nothing happens.
```

## Example

```
ibyt_bare
import <BasicBare.ibyt>
import <IOBare.ibyt>

Start{
    // collect text and number in the buffer, output them at the end with one call
    $pBase@Text: "Value: "
    prepare $base@Text
    call IOBare.AddBuf(keep base, item, admin)
    $base@Number: 1234
    prepare $base@Number
    call IOBare.AddBufInt(keep base, focus unit, admin)
    $base@Char: 10
    prepare $base@Char
    call IOBare.AddBufChar(keep base, item, admin)
    call IOBare.SetBuf(_, item)
}
```
