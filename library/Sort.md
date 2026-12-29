# Sort

**Sorting and searching (heapsort: always O(n log n), needs no extra memory).**

## Include

```
import <Sort.ibyt>
```

Call: `call Sort.Method(...)` (register lists and effects are given at the methods below).

## Overview

```text
Numbers:  int64 arrays, signed, ascending.      $base = array, $work = count
Texts:    arrays of fixed record length, each record a 0-terminated string (for example 32 bytes per name).
          $base = array, $work = count, $value = record length in bytes. Sorted by byte values (like String.StrCompare).
Search:   only in arrays that are already sorted (binary search). carry = 1: found, $counter = index.
          carry = 0: not found, $counter = position where the value would have to be inserted.
All methods leave the register values unchanged except the listed ones (and the scratch registers).
```

## Example

Sort five numbers (tested, output `-3 0 17 40 99`):

```
import <Basic.ibyt>
import <Sort.ibyt>

public int64 Numbers[5]: {40, -3, 17, 99, 0}

Start{
    $pBase@Numbers: Numbers
    $work@Count: 5
    prepare $base@Numbers, $work@Count
    call Sort.Sort64(keep base, keep work, focus _, item, admin)     // Numbers = -3, 0, 17, 40, 99
}
```

Heapsort is not stable: equal texts can swap their order. `Search64` and `SearchRecords` search binarily only in arrays that are already sorted.

## Methods

### `Sort.Sort64(keep base, keep work, focus _, item, admin)`

*asm method*

```text
Sort64: sorts $work numbers from $base in ascending order (signed).
Example:  prepare $pBase: Numbers, $work: 100 call Sort.Sort64(keep base, keep work, focus _, item, admin)
```

### `Sort.Reverse64(keep base, keep work, focus _, item)`

*asm method*

```text
Reverse64: reverses the order of $work numbers from $base (together with Sort64 this gives descending).
```

### `Sort.Search64(keep base, keep work, keep value, focus counter, focus _, item)`

*asm method*

```text
Search64: binary search for the number $value in $work sorted numbers from $base.
carry = 1: found, $counter = index. carry = 0: not there, $counter = index where it would have to be inserted (0 to $work).
```

### `Sort.SortRecords(keep base, keep work, keep value, focus _, item, keep admin)`

*asm method*

```text
SortRecords: sorts $work records of $value bytes each from $base by the text at the start of the record (0-terminated, by byte values).
The record may carry any data behind the text; it moves along. The text must fit in the record length (including the 0 byte).
Example:  prepare $pBase: Names, $work: 12, $value: 32 call Sort.SortRecords(keep base, keep work, keep value, focus _, item, keep admin)
```

### `Sort.SearchRecords(keep base, keep temp, keep work, keep value, focus counter, focus _, admin)`

*asm method*

```text
SearchRecords: binary search for the text $temp in $work records of $value bytes each from $base, sorted by SortRecords.
carry = 1: found, $counter = index of the record. carry = 0: not there, $counter = position for insertion.
```

