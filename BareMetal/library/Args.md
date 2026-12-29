# Args

**Read the command line.**

## Include

```
import <Args.ibyt>
```

Call: `call Args.Method(...)` (register lists and effects are given at the methods below).

## Overview

```text
Usage:   call Args.Load(_, base, temp, work, index, counter, slot)  goto_flag not_carry Error
             Args.argsPub64.Count = count (argument 0 is the program name), at most 128; further arguments are ignored
             prepare $base: 1 call Args.Get(_, focus base)     // $base = pointer to argument 1 (0 = not present)
```

## Methods

### `Args.Load(_, base, temp, work, index, counter, slot)`

*method*

```text
Load: reads the command line and splits it. carry = 1: ok.
```

### `Args.Get(_, focus base)`

*method*

```text
Get: $base = index → $base = pointer to the argument (0 if there is no such argument).
```

## Example

```
import <Basic.ibyt>
import <Args.ibyt>

Start{
    call Args.Load(_, base, temp, work, index, counter, slot)
    goto_flag not_carry Failed

    // print argument 1 (argument 0 is the program name)
    $base@Index: 1
    prepare $base@Index
    call Args.Get(_, focus base)
    compare ($base@Argument = 0) goto_true None
    prepare $base@Argument
    call Basic.Print(keep base, item, admin)
    exit

    ->None->
        $pBase@Text: "no argument\n"
        prepare $base@Text
        call Basic.Print(keep base, item, admin)
        exit

    ->Failed->
}
```
