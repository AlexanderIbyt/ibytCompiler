# Build

**starts nasm and ld automatically**

## Include

```
import <Build.ibyt>
```

Call: `call Build.Method(...)` (register lists and effects are given at the methods below).

## Overview

```text
Call after the .asm file is completely written and CLOSED
(flush the buffer, close the file — otherwise nasm sees half a file):
  prepare $pBase: <pointer to "name.asm">     // null-terminated
  prepare $pTemp: <pointer to "name">         // null-terminated, name of the program
  call Build.Run(keep base, keep work, keep temp, keep value, keep unit, keep counter, keep item, keep admin)
  if_flag carry{ ... }       // carry = program was created
  if_flag not_carry{ ... }   // error, the detailed message is already on stderr
Flow:     read PATH (/proc/self/environ) -> find nasm and ld ->
          nasm -f elf64 -o name.o name.asm -> ld -n -s -o name name.o -> delete name.o
          (with `extern "…"` in the program: ld -s -o name name.o -dynamic-linker … -L… -l:<library>, without -n)
If nasm or ld is missing, the message explains what is missing and how to install it.
The .asm file is always kept.
All ibyt registers are kept (only rax, rcx, rdx, rsi, rdi, r11 are changed).
Adapt the texts "asm_only" in the messages to the real name of the directive.
`Build.pLibs` (pointer to the names, each 0-terminated) and `Build.buildPub8.LibCount` (count) are filled by the compiler from the `extern` lines; count > 0 = link dynamically.
1 = ibyt_bare: nasm -f bin instead of elf64, no ld, result <name>.img;  2 = ibyt_app: like 1, result <name>.app
```

## Methods

### `Build.Fail(_, admin)`

*asm method*

```text
Build.Fail — ends the compiler at once with exit code 1 (call it when Build.Run reports an error)
```

### `Build.Run(keep base, keep work, keep temp, keep value, keep unit, keep counter, keep item, keep admin)`

*asm method*

```text
Build.Run: starts nasm and ld. $base = name of the .asm file (0-terminated), $temp = name of the program (0-terminated).
Carry = 1: program created. Carry = 0: error (the message is already on stderr). All ibyt registers are kept.
```

## Example

```
import <Basic.ibyt>
import <Build.ibyt>

Start{
    // hello.asm is completely written and closed in the current folder; this produces the program "hello"
    $pBase@AsmName: "hello.asm"
    $pTemp@Name: "hello"
    prepare $base@AsmName, $temp@Name
    call Build.Run(keep base, keep work, keep temp, keep value, keep unit, keep counter, keep item, keep admin)
    goto_flag not_carry Failed
    $pBase@Text: "hello is ready\n"
    prepare $base@Text
    call Basic.Print(keep base, item, admin)
    exit

    ->Failed->
        $pBase@Text: "Error: message is on stderr\n"
        prepare $base@Text
        call Basic.Print(keep base, item, admin)
}
```
