# String

**Functions for 0-terminated byte strings (ASCII).**

## Include

```
import <String.ibyt>
```

Call: `call String.Method(...)` (register lists and effects are given at the methods below).

## Overview

```text
Conventions (as in the compiler):
  - No variables, everything goes through registers.
  - $base = first string or target, $temp = second string or source.
  - Extra values (character, maximum count) come through prepare into rcx.
  - Result: $counter. Hit/success additionally as carry (call: ... goto_flag carry target).
  - Scratch: rcx, rdx, rsi, rdi, r11 and xmm0/xmm1. All other registers stay untouched.
  - Reading happens only inside the string or in aligned 16-byte blocks that touch it:
    never beyond a page boundary. Writing happens only to the target.
  - Methods that write need writable memory (no "text" literal).
  - Every method is self-contained (no jump into other methods), so that it is compiled on its own.
Overview:  StrLen · StrCopy · StrCopyN · StrCat · StrCompare · StrEqual · StrStarts · StrCompareX · StrEqualX · StrStartsX
            StrFindChar · StrFindCharLast · StrFind · StrCount · StrUpper · StrLower · StrReverse
            StrSkipSpace · StrTrimEnd · CharUpper · CharLower · IsDigit · IsAlpha · IsAlnum
            IsUpper · IsLower · IsSpace · IsHex
```

## Example

Length of a text (tested, result 10):

```
import <Basic.ibyt>
import <String.ibyt>

Start{
    $pBase: "Hello Iron"
    prepare $base@Text
    call String.StrLen(keep base, focus counter, admin)
    $base@Number: $counter@Length
    prepare $base@Number
    call Basic.PrintInt(keep base, item, admin)
}
```

All methods work with 0-terminated texts. `$base` is the first text or the target, `$temp` the second text or the source.

## Methods

### `String.StrLen(keep base, focus counter, admin)`

*asm method*

```text
StrLen: length of a 0-terminated string without the 0.
$pBase = pointer to the string, return _ = length. base is kept.
Reads 16 bytes per step at aligned addresses (no access beyond a page boundary).
Changes xmm0/xmm1 (library working registers), rcx/rdi are scratch.
Example:  prepare $pBase: "Hello" call String.StrLen(keep base, focus counter, admin)
```

### `String.StrCopy(keep base, keep temp, focus counter, item, admin)`

*asm method*

```text
StrCopy: copies the string $temp (source) including the 0 to $base (target).
Return $counter = length without the 0. Source and target must not overlap,
the target must hold length + 1 bytes (with a limited target: StrCopyN).
Length via SSE2, copying in 16-byte blocks (short strings with 8/4/2/1 bytes, without a loop).
Example:  prepare $pBase: target, $pTemp: "Hello" call String.StrCopy(keep base, keep temp, focus counter, item, admin)   // counter = 5
```

### `String.StrCopyN(keep base, keep temp, focus counter, item, admin)`

*asm method*  ·  Preparation: `prepare rcx`

```text
StrCopyN: like StrCopy, but the target holds at most rcx bytes (including the 0).
prepare rcx = size of the target buffer. At most rcx - 1 characters are copied, then always a 0
(with rcx = 0 nothing is written). $counter = number of characters copied without the 0.
carry = 1: the whole string fitted, carry = 0: truncated (or rcx = 0).
The source may be longer than the buffer (and may even end without a 0, as long as at least rcx bytes are readable):
reading goes only to the end of the aligned 16-byte block that contains byte rcx - 1. No overlap.
Example:  $pBase: target  $pTemp: "Hello World"  prepare 6  call String.StrCopyN(keep base, keep temp, focus counter, item, admin)
           // target = "Hello", counter = 5, carry = 0
```

### `String.StrCat(keep base, keep temp, focus counter, item, admin)`

*asm method*

```text
StrCat: appends the string $temp to the end of $base (including the 0).
Return $counter = new total length of $base. The target must be big enough, no overlap.
Example:  prepare $pBase: buffer ("Hello"), $pTemp: " World" call String.StrCat(keep base, keep temp, focus counter, item, admin)   // counter = 11
```

### `String.StrCompare(keep base, keep temp, focus counter, item)`

*asm method*

```text
StrCompare: compares $base with $temp byte by byte (unsigned, like strcmp).
$counter = 0 if equal, otherwise byte from $base minus byte from $temp at the first difference
(signed: negative = $base comes first). carry = 1 if equal.
Example:  call String.StrCompare(keep base, keep temp, focus counter, item) goto_flag carry Equal
```

### `String.StrEqual(keep base, keep temp, focus counter, item)`

*asm method*

```text
StrEqual: equality check. $counter = 1 if equal, otherwise 0. carry = 1 if equal.
Example:  call String.StrEqual(keep base, keep temp, focus counter, item) goto_flag carry Equal
```

### `String.StrStarts(keep base, keep temp, focus counter)`

*asm method*

```text
StrStarts: checks whether $base begins with the string $temp (prefix). An empty prefix always matches.
carry = 1 on a hit. $counter = number of matching characters (on a hit the length of the prefix).
Example:  prepare $pBase: "Hello World", $pTemp: "Hello" call String.StrStarts(keep base, keep temp, focus counter) goto_flag carry Yes
```

### `String.StrCompareX(keep base, keep temp, focus counter, item, admin)`

*asm method*

```text
StrCompareX: like StrCompare. $counter = 0 if equal, otherwise byte($base) - byte($temp) at the first difference. carry = 1 if equal.
Example:  call String.StrCompareX(keep base, keep temp, focus counter, item, admin) goto_flag carry Equal
```

### `String.StrEqualX(keep base, keep temp, focus counter, item, admin)`

*asm method*

```text
StrEqualX: like StrEqual. $counter = 1 if equal, otherwise 0. carry = 1 if equal.
Example:  call String.StrEqualX(keep base, keep temp, focus counter, item, admin) goto_flag carry Equal
```

### `String.StrStartsX(keep base, keep temp, focus counter, item, admin)`

*asm method*

```text
StrStartsX: like StrStarts. carry = 1 if $base begins with $temp; $counter = number of matching characters.
Example:  call String.StrStartsX(keep base, keep temp, focus counter, item, admin) goto_flag carry Yes
```

**SIMD variants (X):** The three X methods return the same as the methods without X, but compare 16 bytes per step (SSE2: `movdqu`, `pcmpeqb`, `pmovmskb`). They read only blocks that lie in the same 4 KiB page (otherwise byte by byte), so never across a page boundary. A block may reach past the end of the string within the same page. The register list additionally contains `admin` (rdi). Measured (20 million calls, same strings): length 4: 2 times faster, 12: 3 times, 32: 3 times, 64: 3.6 times, 200: 5.6 times. If the strings differ at the very first character, the X variant is about 1 ns per call slower.

### `String.StrFindChar(keep base, focus counter, item, admin)`

*asm method*  ·  Preparation: `prepare rcx`

```text
StrFindChar: looks for the first occurrence of a character in $base.
prepare rcx = character (lowest byte). $counter = index of the hit (0 = first character), carry = 1.
Without a hit: carry = 0 and $counter = length of the string. The character 0 finds the end of the string (carry = 1).
SSE2, 16 bytes per step at aligned addresses.
Example:  $pBase: "Hello"  prepare 'l'  call String.StrFindChar(keep base, focus counter, item, admin) goto_flag carry Found   // counter = 2
```

### `String.StrFindCharLast(keep base, focus counter, item)`

*asm method*  ·  Preparation: `prepare rcx`

```text
StrFindCharLast: looks for the last occurrence of a character in $base.
prepare rcx = character (lowest byte). $counter = index of the last hit, carry = 1.
Without a hit: carry = 0 and $counter = length of the string. The character 0 returns the end of the string (carry = 1).
Example:  $pBase: "a/b/c"  prepare '/'  call String.StrFindCharLast(keep base, focus counter, item)   // counter = 3
```

### `String.StrFind(keep base, keep temp, focus counter, item, admin)`

*asm method*

```text
StrFind: looks for the string $temp (needle) in $base (haystack), first occurrence.
$counter = index of the hit, carry = 1. Without a hit: carry = 0 and $counter = length of $base.
An empty needle matches at index 0. The first character of the needle is searched with SSE2 (16 bytes per step),
the rest is compared byte by byte.
Example:  prepare $pBase: "Hello World", $pTemp: "World" call String.StrFind(keep base, keep temp, focus counter, item, admin)   // counter = 6
```

### `String.StrCount(keep base, focus counter, item, admin)`

*asm method*  ·  Preparation: `prepare rcx`

```text
StrCount: counts how often a character occurs in $base (the terminating 0 does not count).
prepare rcx = character (lowest byte). $counter = count.
Example:  $pBase: "Hello"  prepare 'l'  call String.StrCount(keep base, focus counter, item, admin)   // counter = 2
```

### `String.StrUpper(keep base, focus counter, item)`

*asm method*

```text
StrUpper: converts the ASCII letters a-z in $base to A-Z (in place, all other bytes stay).
$counter = length of the string. The memory must be writable; only changed bytes are written.
Example:  call String.StrUpper(keep base, focus counter, item)
```

### `String.StrLower(keep base, focus counter, item)`

*asm method*

```text
StrLower: converts the ASCII letters A-Z in $base to a-z (in place, all other bytes stay).
$counter = length of the string. The memory must be writable; only changed bytes are written.
Example:  call String.StrLower(keep base, focus counter, item)
```

### `String.StrReverse(keep base, focus counter, item, admin)`

*asm method*

```text
StrReverse: reverses $base in place (without the 0). $counter = length.
Example:  prepare $pBase: buffer ("abc") call String.StrReverse(keep base, focus counter, item, admin)   // buffer = "cba", counter = 3
```

### `String.StrSkipSpace(focus base, focus counter, item)`

*asm method*

```text
StrSkipSpace: sets $base to the first character that is not whitespace (space, tab, line break,
\v, \f, \r). $counter = number of characters skipped. The string itself is not changed.
Example:  prepare $pBase: "  Hello" call String.StrSkipSpace(focus base, focus counter, item)   // base points to "Hello", counter = 2
```

### `String.StrTrimEnd(keep base, focus counter, item, admin)`

*asm method*

```text
StrTrimEnd: cuts off the whitespace at the end of $base (writes the 0 in front of the whitespace).
$counter = new length. If nothing changes, nothing is written. The memory must be writable.
Together with StrSkipSpace this gives a complete trim.
Example:  prepare $pBase: buffer ("Hello  ") call String.StrTrimEnd(keep base, focus counter, item, admin)   // buffer = "Hello", counter = 5
```

### `String.CharUpper(keep base, focus counter)`

*asm method*

```text
CharUpper: $counter = the character in $base (lowest byte) as an uppercase letter (a-z -> A-Z), otherwise unchanged.
Example:  prepare $base: 'q' call String.CharUpper(keep base, focus counter)   // counter = 'Q'
```

### `String.CharLower(keep base, focus counter)`

*asm method*

```text
CharLower: $counter = the character in $base (lowest byte) as a lowercase letter (A-Z -> a-z), otherwise unchanged.
Example:  prepare $base: 'Q' call String.CharLower(keep base, focus counter)   // counter = 'q'
```

### `String.IsDigit(keep base)`

*asm method*

```text
IsDigit: '0'-'9'
```

### `String.IsAlpha(keep base)`

*asm method*

```text
IsAlpha: 'A'-'Z' and 'a'-'z'
```

### `String.IsAlnum(keep base)`

*asm method*

```text
IsAlnum: letter or digit
```

### `String.IsUpper(keep base)`

*asm method*

```text
IsUpper: 'A'-'Z'
```

### `String.IsLower(keep base)`

*asm method*

```text
IsLower: 'a'-'z'
```

### `String.IsSpace(keep base)`

*asm method*

```text
IsSpace: space, tab, line break, \v, \f, \r (9-13 and 32)
```

### `String.IsHex(keep base)`

*asm method*

```text
IsHex: '0'-'9', 'A'-'F', 'a'-'f'
```

