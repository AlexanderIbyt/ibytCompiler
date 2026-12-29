# Trap

**Watchpoint: halts the computer the moment the program writes (or reads) a chosen variable (only with ibyt_bare and the directive `ibyt_trap`).**

## Include

```
ibyt_bare
ibyt_trap
import <BasicBare.ibyt>
import <Trap.ibyt>
```

Call: `call Trap.Method(...)` (register lists and effects are given at the methods below). The directive `ibyt_trap` gives the program an exception handler (`TrapBare.inc`); `Trap` adds the watchpoints on top of it.

## Overview

```text
Purpose:    Finds in one step who destroys a variable. The processor has four debug registers (DR0 to DR3). Each can watch one address
            and halt as soon as the program writes there (or reads). This costs no run time.
Method:     The halt comes as exception 1. The handler (ibyt_trap) shows RIP (the instruction AFTER the access), DR6 (bit 0 to 3 = which
            watchpoint), the watched address and all registers, first on COM1, then on the screen. Then the computer stands still and the
            watchpoints are off. Look up RIP in MyProgram.asm: the line before it is the culprit.
Limits:     Four watchpoints at the same time. Size 1, 2, 4 or 8 bytes, the address must be divisible by the size.
            A broken stack gives a double fault, which is not caught (it would need a TSS with IST).
            Only ibyt_bare. Without ibyt_trap nothing happens: Watch returns Carry = 0 and the program runs on.
Status:     With compiler 1.45 the directive `ibyt_trap` is rejected (the message wrongly says "missing Start block", open point N-035).
            Everything below was tested without the directive: the program compiles and runs, Watch reports Carry = 0.
```

## Methods

### `Trap.Watch(keep base, keep work, keep temp, item)`

*asm method*  ·  prepare `$base@Address, $work@Size, $temp@Mode`

```text
Watch: $base = address of the variable, $work = size (1, 2, 4 or 8 bytes), $temp = mode: 1 = halt on write, 3 = halt on write or read.
Carry = 1: watchpoint set. Carry = 0: wrong input, all four taken, or compiled without ibyt_trap.
Changes: rax, rcx, rdx, rsi, r11, DR0 to DR3, DR6, DR7.
```

### `Trap.Clear(_)`

*asm method*

```text
Clear: all watchpoints off. Changes: rax.
```

## Example

```
ibyt_bare
import <BasicBare.ibyt>
import <Trap.ibyt>

int64 Score{ Points: 0 }                                 // somebody destroys this value, but who?

// Bug - a method that writes into Score.Points although it should not
private methode Bug(_, base){
    $base: 999
    Score.Points: $base
}

Start{
    prepare $pBase@Variable: Score.Points, $work@Size: 8, $temp@Mode: 1    // Mode 1 = halt on write, 3 = halt on write or read
    call Trap.Watch(keep base, keep work, keep temp, item)
    goto_flag not_carry NoWatch

    call Bug(_, base)                                    // the computer stops here and shows RIP, DR6 and the registers
    call Trap.Clear(_)
    exit

    ->NoWatch
    $pBase@Text: "no watchpoint\n"
    prepare $base@Text
    call BasicBare.Print(keep base, item)
}
```

Output without `ibyt_trap`: `no watchpoint` (tested in QEMU). With `ibyt_trap` the computer stops inside `Bug` and shows the report with RIP and DR6.

## Use in a program (who destroys my variable?)

A value changes and nobody knows why. Put a watchpoint on it at the start: `Trap.Watch` with the address, size 8 and mode 1. The program runs at full speed until some instruction writes the variable; then the report shows RIP. Search this address in `MyProgram.asm`: the instruction before it is the writer. Mode 3 also halts on reading, to find who looks at a value that should be private. When the culprit is found, remove the watchpoint (`Trap.Clear`) or the whole call.

## Pitfall

`Trap.Watch` needs the address as a pointer: `prepare $pBase: Variable`, not `$base: Variable` (that would watch the address that the variable's value points to). Size and address must fit: an 8 byte watch on an address that is not divisible by 8 returns Carry = 0. Check the carry, otherwise you wait in vain for a halt.
