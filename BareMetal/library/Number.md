# Number

**Small number operations for element chains: Add, Sub, Mul, Min, Max (Number.ele).**

## Include

```
import <Number.ele>
```

For direct calls: `import <Number.ibyt>`. Call: `call Number.Method(...)` (register lists and effects are given at the methods below). `Number.ele` brings `Number.ibyt` along (`needs <Number.ibyt>`); do not import the module a second time next to the `.ele` file ("importing the same module twice").

## Overview

```text
Purpose:    The calculation links of an element chain: the flowing number is the first operand, the argument behind the element name is the second.
            `element 7 | Number.Add 5 | Number.Mul 3 | Console.PrintInt` prints 36.
Convention: First number in $base, second in $temp, result in $counter, the inputs stay. In a chain the compiler places the registers itself
            (the element number lives in $counter, so do not keep a value there across an element line).
Elements:   Add, Sub, Mul, Min, Max   (kind: number, number > number)
Limits:     Plain 64-bit register arithmetic; no division, no overflow check.
Notes:      Two Number links in one chain inside a method with a register list can give a false warning "register read before the methode sets it"
            (compiler 1.40, open point); the program is correct. Use one Number link per line if you want to avoid the warning.
```

## Methods

### `Number.Add(_, keep base, keep temp, focus counter)`

*method*  ·  prepare `$base@A, $temp@B`

```text
Add: $counter = $base + $temp. $base and $temp stay unchanged.
```

### `Number.Sub(_, keep base, keep temp, focus counter)`

*method*  ·  prepare `$base@A, $temp@B`

```text
Sub: $counter = $base - $temp. $base and $temp stay unchanged.
```

### `Number.Mul(_, keep base, keep temp, focus counter)`

*method*  ·  prepare `$base@A, $temp@B`

```text
Mul: $counter = $base * $temp. $base and $temp stay unchanged.
```

### `Number.Min(_, keep base, keep temp, focus counter)`

*method*  ·  prepare `$base@A, $temp@B`

```text
Min: $counter = the smaller of $base and $temp. $base and $temp stay unchanged.
```

### `Number.Max(_, keep base, keep temp, focus counter)`

*method*  ·  prepare `$base@A, $temp@B`

```text
Max: $counter = the larger of $base and $temp. $base and $temp stay unchanged.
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

Output: `12`, `21`, `4`, `9`, `40` (the last line uses `Array.Set` and `Array.Get`, see Array).

## Use in a program (calculate along a chain, or call directly)

An element line replaces the register work for a small calculation: the number flows from link to link, and each link takes the result of the one before.
For a calculation in the middle of a bigger method the direct call is just as short, and the registers are explicit:

```
import <Basic.ibyt>
import <Number.ibyt>

// The methods work without elements, too: the first number in $base, the second in $temp, the result in $counter.
Start{
    prepare $base@A: 7, $temp@B: 5
    call Number.Add(_, keep base, keep temp, focus counter)
    prepare $base@Number: $counter
    call Basic.PrintInt(keep base, item, admin)         // 12
    prepare $base@Char: 10
    call Basic.PrintChar(keep base, item, admin)

    prepare $base@A: 9, $temp@B: 4
    call Number.Max(_, keep base, keep temp, focus counter)
    prepare $base@Number: $counter
    call Basic.PrintInt(keep base, item, admin)         // 9
    prepare $base@Char: 10
    call Basic.PrintChar(keep base, item, admin)
}
```

Output: `12`, `9`.

## Pitfall

The element number lives in `$counter`: a value you keep there is overwritten by the next element line. Direct calls need `keep base` and `keep temp` in the list if you want the inputs
afterwards (the methods leave them unchanged, but the compiler only knows that from your list). `Number` has no division; write `$counter /: $temp` yourself.
