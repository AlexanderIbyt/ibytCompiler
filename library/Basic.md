# Basic

**small helper methods.**

## Include

```
import <Basic.ibyt>
```

Call: `call Basic.Method(...)` (register lists and effects are given at the methods below).

## Overview

```text
Output:       Print, PrintChar, PrintInt, PrintFl, PrintFlSigned, PrintHex, PrintHexFix, Out, OutLine, Put
Text/bytes:   CopyByteMini, CompareByteMini, GetByteRegion*, CopyByteRegionCount, FillByte
Numbers/text: AtoI (text to number), ItoA (number to text), IsDigit
Other:        Random, RandomFast, HashString*, HashStringHW, GetCoreID; inline variants as asm codeblock (Name_Inline)
Convention:   Carry = success, or equal, or found. For every method see Basic.md.
```

## Example

Convert a number to text and print it (tested):

```
import <Basic.ibyt>

public byte Num[24]

Start{
    $pBase@Buffer: Num
    $value@Number: -45
    prepare $base@Buffer, $value@Number
    call Basic.ItoA(_, keep base, keep value, item, admin)    // Num = "-45", _ = 3

    $pBase@Text: Num
    prepare $base@Text
    call Basic.Print(keep base, item, admin)

    $base@Char: 10                                             // line break
    prepare $base@Char
    call Basic.PrintChar(keep base, item, admin)
}
```

Basic has no variables: all values go through registers. `Carry` almost everywhere means success, equal or found.

## Methods

### `Basic.Out(_, item, admin)`

*asm method*  ·  Preparation: `prepare r11`

```text
r11 = pointer to the 0-terminated string, without control-character translation (Print does that)
```

### `Basic.Put(_, item, admin)`

*asm method*  ·  Preparation: `prepare r11, rcx`

```text
r11 = pointer to the text, rcx = length in bytes. Writes exactly that many bytes to stdout (16 bytes of code, no search for the 0).
Call with text directly:   prepare "Hello, World!\n", 14   call Basic.Put(_, item, admin)
```

### `Basic.OutLine(_, item, admin)`

*asm method*  ·  Preparation: `prepare r11`

```text
r11 = pointer to the 0-terminated string (like Out), then a line break is written
No control-character translation (Print does that)
```

### `Basic.Print(keep base, item, admin)`

*asm method*

```text
$pBase must point to a 0-terminated string
Escapes (\n \t \r \e \a \\ \xHH) are converted by the compiler when it translates the string; Print writes the bytes unchanged.
```

### `Basic.PrintChar(keep base, item, admin)`

*asm method*

```text
$base (r14) = character (lowest byte). r14 is kept, changes: rax, rcx, rdx, rsi, rdi, r11
```

### `Basic.PrintInt(keep base, item, admin)`

*asm method*

```text
PrintInt: writes $base as a signed decimal number to standard output, without line break. $base is kept.
Example:  $base@Number: -45  prepare $base@Number  call Basic.PrintInt(keep base, item, admin)
```

### `Basic.PrintHex(keep base, item, admin)`

*asm method*

```text
PrintHex: writes $base as a hex number with prefix 0x, capital letters, without leading zeros (0 gives 0x0).
Example:  prepare $base: 31500 call Basic.PrintHex(keep base, item, admin)   gives   0x7B0C
```

### `Basic.PrintHexFix(keep base, keep work, item, admin)`

*asm method*

```text
PrintHexFix: like PrintHex, but with a fixed number of digits $work (1 to 16), padded with zeros at the front.
Values that are too large are cut off at the front. Example:  prepare $base: 31500, $work: 8 call Basic.PrintHexFix(keep base, keep work, item, admin)   gives   0x00007B0C
```

### `Basic.PrintFl(_, base, item, admin)`

*asm method*  ·  Preparation: `prepare r11`

```text
PrintFl: writes a fixed-point number. $base = value (read as unsigned), r11 = decimal places (0..60): the value is divided by 10^r11.
Carry = 1: r11 was greater than 60, nothing was written. Changes: rax, rcx, rdx, rsi, rdi, r11.
```

### `Basic.PrintFlSigned(_, base, item, admin)`

*asm method*  ·  Preparation: `prepare r11`

```text
PrintFlSigned: like PrintFl, but $base is read as a signed number (negative values get a '-' in front).
```

### `Basic.CopyByteMini(keep base, keep temp, keep work, item, admin)`

*asm method*

```text
r14 = destination, r15 = source, rbx = length
```

### `Basic.GetByteRegion(_, keep base, keep temp, focus work, focus counter, item, admin)`

*asm method*  ·  Preparation: `prepare r11 // Maximal Lesezeichen`

```text
Base target, Temp source, Counter counts, work = character
```

### `Basic.GetByteRegionMulti(_, keep base, keep temp, keep work, keep value, focus counter, item)`

*asm method*  ·  Preparation: `prepare rcx`

```text
GetByteRegionMulti: copies bytes from $temp (source) to $base (target) until one of the characters in $value (stop characters, 0-terminated text) occurs, the source ends (0) or $work bytes are copied.
Result: $counter = number of copied bytes.
```

### `Basic.HashStringMini(keep base, focus work, focus value)`

*asm method*

```text
r14 - $þBase , out $result
```

### `Basic.HashString(keep base, focus value)`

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

### `Basic.HashString_Inline`

*asm-Codeblock*

```text
Inline variant of HashString:  inline Basic.HashString_Inline()
```

### `Basic.HashStringMini_Inline`

*asm-Codeblock*

```text
Inline variant of HashStringMini (without call/ret):  inline Basic.HashStringMini_Inline()
r14 = pointer to the name (0-terminated), result in rbx. Changes: rax, rbx, r8, r11
```

### `Basic.HashStringHW(keep base, keep work)`

*asm method*

```text
══════════════════════════════════════════════════════
$HashStringHW — Hardware-beschleunigter Hash via CRC32
$base (r14) = pointer to the string, $work (rbx) = length
Result: rax
══════════════════════════════════════════════════════
```

### `Basic.IsDigit(keep base)`

*asm method*

```text
r14, $þBase
```

### `Basic.AtoI(_, keep base, focus work)`

*asm method*

```text
Text -> number without sign. Formats: 123, 3_000_000, 0xDEAD_BEEF, 0b1010_0101
The underscore is a separator and is skipped. Stops at the first invalid character.
$þBase = text, result in $work
```

### `Basic.CompareByteMini(keep base, keep temp, keep work, admin)`

*asm method*

```text
$þBase 1 keep, $þTemp 2 keep, rbx = number of characters to compare keep
```

### `Basic.CopyByteRegionCount(keep base, keep temp, keep value, keep work, focus counter, focus _)`

*asm method*

```text
Copies a byte block into another one until the stop character. Counts a given character that occurs in it
base = target, Temp = source, value = character to be counted, work = maximum total length
Counter = total bytes written, _ = number of characters found
```

### `Basic.Random(keep base, keep temp, focus counter)`

*asm method*

```text
Real hardware randomness (rdrand), not predictable: for keys, tokens, salt.
MIN = $base, MAX = $temp  ->  $counter = number from MIN to MAX (both included).
The range is formed with mul instead of div. The full 64-bit range (MIN = 0, MAX = 2^64-1) works too.
Changes: rax, rdx, r11.
```

### `Basic.RandomFast(keep base, keep temp, focus value, focus counter)`

*asm method* · Inline: `inline Basic.RandomFast_Inline()`

```text
Fast random numbers (xorshift64), about 5x faster than Random. NOT cryptographic.
MIN = $base, MAX = $temp  ->  $counter = number from MIN to MAX (both included).
$value (r8) = state, is preserved between the calls (do not overwrite).
  $value: 0   at the first call: start value from the time counter (rdtsc)
  $value: 42  fixed number: always the same sequence (for tests)
The state lives in the register of the caller, not in memory. Every thread and every power unit
therefore has its own, without a race.
Changes: rax, rdx, r11, $value.
```

```
$value: 0
loop ($work < N){
    prepare 0, 99
    call Basic.RandomFast(keep base, keep temp, focus value, focus counter)
    ...
}
```

### `Basic.RandomFast_Inline(_, keep base, keep temp, value, focus counter)`

*asm-Codeblock*

```text
Inline variant of RandomFast (without call/ret):  inline Basic.RandomFast_Inline(_, keep base, keep temp, value, focus counter)
Same effect as RandomFast. The register list at the call must be right: $value (state) and $counter (result) are also in the list of the calling method,
plus `_` (rax), because the block uses rax and rdx.
Example in a power block (needs `ibyt_power` in Main.ibyt; every register used in the block is in the power list): power: $slot ($base, $temp, $item, $index, $value, $counter){ ... inline Basic.RandomFast_Inline(_, keep base, keep temp, value, focus counter) ... }
```

### `Basic.GetCoreID(focus base)`

*asm method*

```text
Gives the CPU core the program is running on
Return $base
```

### `Basic.FillByte(keep base, keep work, keep value, keep _, admin)`

*asm method*

```text
FillByte: fills a memory area with one byte (rep stosb).
$pBase = target address, $work = number of bytes, $value = fill value (lowest byte)
All registers are kept (rax is saved via r11, rcx/rdi are scratch). Direction flag = forward.
Example:  prepare $pBase: buffer, $work: 256, $value: 0 call Basic.FillByte(keep base, keep work, keep value, keep _, admin)
```

### `Basic.ItoA(_, keep base, keep value, item, admin)`

*asm method*

```text
ItoA: writes a signed 64-bit number as decimal text with a terminating 0.
$value = number, $pBase = target buffer (at least 21 bytes: '-' + 19 digits + 0), return _ = length without the 0.
base and value are kept. The value -9223372036854775808 works.
Example:  prepare $pBase: buffer, $value: -45 call Basic.ItoA(_, keep base, keep value, item, admin)
```

### `Basic.GetByteRegionX(focus _, keep base, keep temp, keep work, focus counter, value, keep unit, xmm10, xmm11, xmm12)`

*method*

```text
GetByteRegionX: like GetByteRegion (copies from pTemp to pBase up to character $work, 0 or limit $unit),
but 16 bytes per step with xmm. in: pBase target, pTemp source, work character, unit limit. out: counter = count.
The source may be read up to 15 bytes past the end (Source is generously sized).
```

