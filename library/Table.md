# Table

**Small key-value table in memory: build, sort, search (heapsort + binary search).**

## Include

```
import <Table.ibyt>
```

Call: `call Table.Method(...)`. Needs no heap and no operating system, the module also runs on BareMetal.

## Overview

```text
Row:      16 bytes = key (int64, signed) + value (int64: a number or a pointer to a text).
Memory:   belongs to the programmer, an int64 array with  6 + 2 * rows + text / 8  entries (100 rows, 800 bytes of text: public int64 Names[306]).
          The first 6 entries (48 bytes) are the head (count, reserve, sorted flag, text used, text reserve), then the rows, then the text block.
Search:   binary if the table is sorted, otherwise linear. Add in ascending key order keeps it sorted,
          otherwise Sort catches up. Duplicate keys are allowed, Find then returns any one of them.
Carry:    1 = success / found, 0 = full / not there.
All methods leave the register values unchanged except the listed ones (and the scratch registers).
```

## Example

Look up PCI vendors (tested):

```
import <Basic.ibyt>
import <Table.ibyt>

public int64 Names[30]          // 6 + 2 * 8 rows + 64 / 8 text

Start{
    $pBase: Namen
    $work: 8
    $value: 64
    prepare $base, $work, $value
    call Table.Init(keep base, keep work, keep value)

    $pTemp: "8086 Intel\n10DE NVIDIA\n1002 AMD/ATI\n"
    prepare $base, $temp
    call Table.LoadText(keep base, keep temp, focus _, item, admin)

    prepare $base
    call Table.Sort(keep base, focus _, item, admin)

    $temp: 0x10DE
    prepare $base, $temp
    call Table.Lookup(keep base, keep temp, focus counter, focus value, focus _, item)
    // carry = 1: $value points to "NVIDIA"
}
```

## Methods

### `Table.Init(keep base, keep work, keep value)`
*asm method.* Turns the array starting at `$base` into an empty table with room for `$work` rows and `$value` bytes of text (for `LoadText`, otherwise 0).

### `Table.Clear(keep base)`
*asm method.* Empties the table, the reserve stays.

### `Table.Count(keep base, focus counter)`
*asm method.* `$counter` = number of rows.

### `Table.Add(keep base, keep temp, keep value, focus _, item)`
*asm method.* Appends the row (`$temp` = key, `$value` = value). carry = 1: ok. carry = 0: the table is full.
If the key is not greater than the last one, the table is unsorted afterwards.

### `Table.LoadText(keep base, keep temp, focus _, item, admin)`
*asm method.* Reads rows of the form `8086 Intel` from the 0-terminated text `$temp` and appends them.
Key = hex number (without `0x`, without sign), a space, then the name up to the line end (`\n`) or the end of the text.
The names are copied into the text block of the table, the value of the row points there. Empty lines are allowed.
carry = 1: everything read. carry = 0: a line is invalid or the rows or the text block are full (the rows before it stay).
Several calls in a row are possible, because a text in ibyt has at most 253 characters. A line must not span two texts.
This way a long fixed list (PCI vendors, device names) is stored as data instead of code.

### `Table.Sort(keep base, focus _, item, admin)`
*asm method.* Sorts by key in ascending order (heapsort, without extra memory, not stable). Nothing happens if the table is already sorted.

### `Table.Find(keep base, keep temp, focus counter, focus _, item)`
*asm method.* Searches for the key `$temp`. carry = 1: found, `$counter` = row number (from 0).
carry = 0: not there, `$counter` = position to insert at (sorted) or the number of rows (unsorted).

### `Table.At(keep base, keep counter, focus temp, focus value, focus _)`
*asm method.* Reads row no. `$counter`. carry = 1: `$temp` = key, `$value` = value. carry = 0: the row does not exist.

### `Table.Lookup(keep base, keep temp, focus counter, focus value, focus _, item)`
*asm method.* Find and fetch the value right away. carry = 1: `$value` = value, `$counter` = row number. carry = 0: not there.
