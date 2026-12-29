# Array

**Array access as elements: Array.Get and Array.Set in an element chain (Array.ele, no module).**

## Include

```
import <Array.ele>
```

`Array.ele` has no library module behind it: its two elements are statements that the compiler writes on the same line (no call). The array is the first argument, written as in ibyt (`Name` or `Module.Name`).

## Overview

```text
Purpose:    Reads and writes one element of an array inside a chain, without prepare and without a register list:
            `element 42 | Array.Set Table 2` stores 42 in Table[2]; `element 2 | Array.Get Table | Console.PrintInt` prints Table[2].
Elements:   Get   number, name > number    the index flows in, the value of Array[index] flows out (in $counter)
            Set   number, name, number     the flowing number is stored: Array.Set Name Index
Notes:      An element whose body starts with = is a statement written on the same line, not a call. The tags {IN}, {OUT}, {1}, {2} mark the flowing number,
            the result and the arguments.
```

## Methods

### `Array.Get` (element)

*element*  ·  `element Index | Array.Get Name`

```text
Get: the flowing number is the index; the value of Name[index] flows on as a number.
```

### `Array.Set` (element)

*element*  ·  `element Value | Array.Set Name Index`

```text
Set: stores the flowing number in Name[Index]. Nothing flows on.
```

## Example

```
import <Console.ele>
import <Number.ele>
import <Array.ele>

int32 Table[4]                                           // an array for Array.Get and Array.Set

Start{
    element 7 | Number.Add 5 | Console.PrintInt          // 12
    element 10 | Console.PrintChar
    element 7 | Number.Mul 3 | Console.PrintInt          // 21
    element 10 | Console.PrintChar
    element 9 | Number.Min 4 | Console.PrintInt          // 4
    element 10 | Console.PrintChar
    element 9 | Number.Max 4 | Console.PrintInt          // 9
    element 10 | Console.PrintChar
    element 42 | Array.Set Table 2                       // Table[2] = 42
    element 2 | Array.Get Table | Number.Sub 2 | Console.PrintInt   // Table[2] - 2 = 40
    element 10 | Console.PrintChar
}
```

Output as in Number: the last output line is `40` (Table[2] = 42, minus 2).

## Use in a program (fill a table and read it back)

A look-up table that is filled once and read in many places: `Array.Set` fills it, `Array.Get` reads it, and the read value can go straight into the next element, here `Number.Sub 2` and `Console.PrintInt`.
The chain `element 2 | Array.Get Table | Number.Sub 2 | Console.PrintInt` in the example above is exactly that.

## Pitfall

Only the array named in the line is accessed. Keep the index inside the array yourself.
Write `Table`, not `$pTable`: the name of the array is the argument.
