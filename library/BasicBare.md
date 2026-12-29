# BasicBare

**like Basic, but for ibyt_bare (no operating system, no syscalls).**

## Include

```
import <BasicBare.ibyt>
```

Call: `call BasicBare.Method(...)` (register lists and effects are given at the methods below).

## Overview

```text
All output goes to the screen (VGA text 80x25 at 0xB8000) and to the serial
port COM1 (port 0x3F8, 115200 8N1). Same method names as Basic:
Out, OutLine, Print, PrintChar, PrintInt, PrintFl, PrintFlSigned. New: PutChar, WriteBuf, SetColor, Clear.
The rest (CopyByteMini, CompareByteMini, AtoI, ItoA, ...) is taken over unchanged.
Usage:  import <BasicBare.ibyt>   and   call BasicBare.Print(keep base, item)
```

## Methods

### `BasicBare.PutChar(keep base, item, admin)`

*asm method*

```text
r14 = character (lowest byte). Writes to the screen and COM1. r14 is kept,
changes: rax, rcx, rdx, rsi, rdi, r11. Control characters: 10 (line break), 13, 9 (tab), 8 (backspace: cursor one cell back and delete the character), 7 and 27 are not shown.
```

### `BasicBare.WriteBuf(keep base, keep item)`

*asm method*

```text
rsi = pointer, rdx = length: writes the bytes (replaces write(1, rsi, rdx)). r14 is kept.
```

### `BasicBare.SetColor(keep work)`

*asm method*

```text
$work (rbx) = attribute: foreground in the lower, background in the upper nibble (e.g. 0x1F = white on blue)
```

Farbnamen: `BasicBare.Vga` (Black, Blue, Green, Cyan, Red, Magenta, Brown, LightGray, DarkGray, LightBlue, LightGreen, LightCyan,
LightRed, LightMagenta, Yellow, White = 0..15, order of the VGA palette, not that of the ANSI console `Console.Color`).

```
$work: BasicBare.Vga.Yellow                 // yellow on black
call BasicBare.SetColor(keep work)
```

### `BasicBare.Clear(_, admin)`

*asm method*

```text
clear the screen, write position top left
```

### `BasicBare.ShowCursor(_)`

*asm method*

```text
Moves the blinking hardware cursor of the screen to the write position. PutChar does not call this itself
(4 port accesses per character would be a waste): call it before waiting for input.
Changes: rax, rcx, rdx.
```

### `BasicBare.Out(_, item)`

*asm method*  ·  Preparation: `prepare r11`

```text
r11 = pointer to the 0-terminated string, without control-character translation (Print does that)
```

### `BasicBare.OutLine(keep base, item)`

*asm method*  ·  Preparation: `prepare r11`

```text
r11 = pointer to the 0-terminated string (like Out), then a line break is written
No control-character translation (Print does that)
```

### `BasicBare.Print(keep base, item)`

*asm method*

```text
$pBase must point to a 0-terminated string
Escapes (\n \t \r \e \a \\ \xHH) are converted by the compiler when it translates the string; Print writes the bytes unchanged.
```

### `BasicBare.PrintChar(_)`

*asm method*

```text
$base (r14) = character (lowest byte). r14 is kept, changes: rax, rcx, rdx, rsi, rdi, r11
```

### `BasicBare.PrintInt(keep base, item)`

*asm method*

```text
PrintInt: writes $base as a signed decimal number to standard output, without line break. $base is kept.
Example:  $base@Number: -45  prepare $base@Number  call BasicBare.PrintInt(keep base, item)
```

### `BasicBare.PrintHex(keep base, item)`

*asm method*

```text
PrintHex: writes $base as a hex number with prefix 0x, capital letters, without leading zeros (0 gives 0x0).
Example:  prepare $base: 31500 call BasicBare.PrintHex(keep base, item)   gives   0x7B0C
```

### `BasicBare.PrintHexFix(keep base, keep work, item)`

*asm method*

```text
PrintHexFix: like PrintHex, but with a fixed number of digits $work (1 to 16), padded with zeros at the front.
Values that are too large are cut off at the front. Example:  prepare $base: 31500, $work: 8 call BasicBare.PrintHexFix(keep base, keep work, item)   gives   0x00007B0C
```

### `BasicBare.PrintFl(_, base, item, admin)`

*asm method*  ·  Preparation: `prepare r11`

```text
PrintFl: writes a fixed-point number. $base = value (read as unsigned), r11 = decimal places (0..60): the value is divided by 10^r11.
Carry = 1: r11 was greater than 60, nothing was written. Changes: rax, rcx, rdx, rsi, rdi, r11.
```

### `BasicBare.PrintFlSigned(_, base, item)`

*asm method*  ·  Preparation: `prepare r11`

```text
PrintFlSigned: like PrintFl, but $base is read as a signed number (negative values get a '-' in front).
```

### `BasicBare.CopyByteMini(keep base, keep temp, keep work, item, admin)`

*asm method*

```text
r14 = destination, r15 = source, rbx = length
```

### `BasicBare.GetByteRegion(_, keep base, keep temp, focus work, focus counter, item, admin)`

*asm method*  ·  Preparation: `prepare r11 // Maximal Lesezeichen`

```text
Base target, Temp source, Counter counts, work = character
```

### `BasicBare.GetByteRegionMulti(_, keep base, keep temp, keep work, keep value, focus counter, item)`

*asm method*  ·  Preparation: `prepare rcx`

```text
GetByteRegionMulti: copies bytes from $temp (source) to $base (target) until one of the characters in $value (stop characters, 0-terminated text) occurs, the source ends (0) or $work bytes are copied.
Result: $counter = number of copied bytes.
```

### `BasicBare.HashStringMini(keep base, focus work, focus value)`

*asm method*

```text
r14 - $þBase , out $result
```

### `BasicBare.HashString(keep base, focus value)`

*asm method*

```text
══════════════════════════════════════════════════════
HashString — fast hash (h = h*31 + byte) for names, simple and without loading a constant
in:  r14 ($pBase) = pointer to the text (0-terminated), r8 ($value) = start value (seed)
out: r8 ($value)  = Hash (64 Bit)
changes: rax, r11, r8
There are two variants: HashString (call) and HashString_Inline (inline, without call/ret)
══════════════════════════════════════════════════════
```

### `BasicBare.HashString_Inline`

*asm-Codeblock*

```text
Inline variant of HashString:  inline Basic.HashString_Inline()
```

### `BasicBare.HashStringMini_Inline`

*asm-Codeblock*

```text
Inline variant of HashStringMini (without call/ret):  inline Basic.HashStringMini_Inline()
r14 = pointer to the name (0-terminated), result in rbx. Changes: rax, rbx, r8, r11
```

### `BasicBare.HashStringHW(keep base, keep work)`

*asm method*

```text
══════════════════════════════════════════════════════
$HashStringHW — Hardware-beschleunigter Hash via CRC32
$base (r14) = pointer to the string, $work (rbx) = length
Result: rax
══════════════════════════════════════════════════════
```

### `BasicBare.IsDigit(keep base)`

*asm method*

```text
r14, $þBase
```

### `BasicBare.AtoI(_, keep base, focus work)`

*asm method*

```text
Text -> number without sign. Formats: 123, 3_000_000, 0xDEAD_BEEF, 0b1010_0101
The underscore is a separator and is skipped. Stops at the first invalid character.
$þBase = text, result in $work
```

### `BasicBare.CompareByteMini(keep base, keep temp, keep work, admin)`

*asm method*

```text
$þBase 1 keep, $þTemp 2 keep, rbx = number of characters to compare keep
```

### `BasicBare.CopyByteRegionCount(keep base, keep temp, keep value, keep work, focus counter, focus _)`

*asm method*

```text
Copies a byte block into another one until the stop character. Counts a given character that occurs in it
base = target, Temp = source, value = character to be counted, work = maximum total length
Counter = total bytes written, _ = number of characters found
```

### `BasicBare.Random(keep base, keep temp, focus counter)`

*asm method*

```text
Real hardware randomness (rdrand), not predictable. The CPU must support rdrand.
MIN = $base, MAX = $temp  ->  $counter = number from MIN to MAX (both included).
The range is formed with mul instead of div. The full 64-bit range (MIN = 0, MAX = 2^64-1) works too.
Changes: rax, rdx, r11.
```

### `BasicBare.RandomFast(keep base, keep temp, focus value, focus counter)`

*asm method* · Inline: `inline BasicBare.RandomFast_Inline(_, keep base, keep temp, value, focus counter)`

```text
Fast random numbers (xorshift64), about 5x faster than Random. NOT cryptographic.
MIN = $base, MAX = $temp  ->  $counter = number from MIN to MAX (both included).
$value (r8) = state, is preserved between the calls (do not overwrite).
  $value: 0   at the first call: start value from the time counter (rdtsc)
  $value: 42  fixed number: always the same sequence (for tests)
Changes: rax, rdx, r11, $value.
```

### `BasicBare.RandomFast_Inline(_, keep base, keep temp, value, focus counter)`

*asm-Codeblock*

```text
Inline variant of RandomFast (without call/ret). The register list at the call must be right.
```

### `BasicBare.GetCoreID(focus base)`

*asm method*

```text
Gives the CPU core the program is running on
Return $base
```

### `BasicBare.FillByte(keep base, keep work, keep value, keep _, admin)`

*asm method*

```text
FillByte: fills a memory area with one byte (rep stosb).
$pBase = target address, $work = number of bytes, $value = fill value (lowest byte)
All registers are kept (rax is saved via r11, rcx/rdi are scratch). Direction flag = forward.
Example:  prepare $pBase: buffer, $work: 256, $value: 0 call Basic.FillByte(keep base, keep work, keep value, keep _, admin)
```

### `BasicBare.ItoA(_, keep base, keep value, item, admin)`

*asm method*

```text
ItoA: writes a signed 64-bit number as decimal text with a terminating 0.
$value = number, $pBase = target buffer (at least 21 bytes: '-' + 19 digits + 0), return _ = length without the 0.
base and value are kept. The value -9223372036854775808 works.
Example:  prepare $pBase: buffer, $value: -45 call Basic.ItoA(_, keep base, keep value, item, admin)
```

## Example

```
ibyt_bare
import <BasicBare.ibyt>

Start{
    $pBase@Text: "Hello ibytBMS\n"
    prepare $base@Text
    call BasicBare.Print(keep base, item)

    $base@Number: 42
    prepare $base@Number
    call BasicBare.PrintInt(keep base, item)
}
```
