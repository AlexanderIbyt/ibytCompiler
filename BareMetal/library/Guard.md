# Guard

Memory protection for BareMetal: code cannot be changed, everything else cannot be run.

## Include

```
import <BasicBare.ibyt>
import <Guard.ibyt>
```

## Overview

```
Purpose:    A second wall behind the length checks: foreign data in memory cannot be executed, code cannot be overwritten.
ibyt_img:   The program calls Guard.On.
ibyt_app:   Nothing to do. ibytBMS protects the programs it starts while "App protect" is ON (default). Programs that use
            a network card are protected even when it is OFF. Programs without the information in the .app header
            (older compiler) run without protection.
Stop:       An access against the protection halts the computer with a message.
Stack:      A switched-off page lies below every stack, so endless recursion or a loop that only keeps stops with
            "stack full" instead of overwriting other memory. ibyt_img: page 0x5000 (about 7 KB of stack).
            Apps started by ibytBMS: page 0x80000 (60 KB of stack), also while "App protect" is OFF.
Limits:     BIOS start only (not UEFI). Programs run with full rights and can switch the protection off again: this stops
            foreign data from being run, not a hostile program. A second processor core is not write-protected.
            An ibyt_img program that reads the disk through the BIOS also needs Guard.OpenBios after Guard.On
            (not tested in an ibyt_img program). The stack of a second processor core has no such page.
```

## Methods

| Method | Registers | Task |
|---|---|---|
| `On` | `(base, work, temp, value, focus counter, item, admin)` | Switch on; inside ibytBMS: report. Carry = 1: active. |
| `Active` | `()` | Carry = 1: `On` was successful in this program. |
| `OpenBios` | `()` | Keep the page at 0x8000 (BIOS call) writable and executable. |
| `App` | `(keep base)` | For a system: protect the program at 0x800000, `$base` = number of code bytes. |
| `Free` | `()` | For a system: run a program without protection; the system itself stays protected. |

`$counter` after Carry = 0: 1 no "no execute" bit, 2 no page boundary between code and data,
3 not an image below 2 MiB, 4 inside a system that did not protect the program.

## Example

A test program: key `d` tries to run data, key `w` tries to write into the code. Both must be stopped.

```
ibyt_img
import <BasicBare.ibyt>
import <Keyboard.ibyt>
import <Guard.ibyt>

private byte Buf[16]

prepare $pBase@Text
private methode Line(base, item){
    prepare $pBase call BasicBare.OutLine(keep base, item)
}

// puts a "ret" into data and calls it
private asm methode RunData(_){
    mov  byte [Main_Buf], 0xC3
    call Main_Buf
    ret
}

private asm methode WriteCode(_){
    mov  byte [Main_Line], 0x90
    ret
}

Start{
    call Keyboard.Init(_, admin)
    call RunData(_)
    prepare $pBase: "without guard: data was run" call Line(base, item)
    call Guard.On(base, work, temp, value, focus counter, item, admin)
    goto_flag carry Active
    prepare $pBase: "guard not active" call Line(base, item)
    goto End
    ->Active
    prepare $pBase: "guard active, press d (run data) or w (write code)" call Line(base, item)
    call Keyboard.GetKey(_, focus base)
    if ($base = 119){ goto Wr }
    call RunData(_)
    prepare $pBase: "NOT BLOCKED: data was run" call Line(base, item)
    goto End
    ->Wr
    call WriteCode(_)
    prepare $pBase: "NOT BLOCKED: code was written" call Line(base, item)
    ->End
    call Keyboard.GetKey(_, focus base)
    exit
}
```
