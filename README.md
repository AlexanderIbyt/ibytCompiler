# ibyt – compiler for Linux (x86-64), Version 1.37

ibyt is a small systems programming language between assembler and C. It is built for tight code in bits and bytes, for speed and for a simple syntax. The compiler is written in ibyt itself and rebuilds itself in under a second.

A Hello World program is **253 bytes**.

## What is in this archive

| Path | What it is |
|---|---|
| `ibytCompiler` | The compiler. One static Linux x86-64 program |
| `library/` | The standard library (modules `*.ibyt`, descriptions `*.md`, include files `*.inc`). Start with `library/README.md`. |
| `README.md`, `LICENSE` | This file and the MIT licence. |

## Requirements

- Linux on an x86-64 processor.
- Nothing else. The compiler has its own assembler and linker, so **nasm and ld are not needed**, neither for Linux programs nor for bare-metal images. (Tested with an empty PATH.)

## Quick start

1. Unpack the archive into an empty folder and change into it.
2. Create a file `Main.ibyt` next to `ibytCompiler` and `library/`:

```
import <Basic.ibyt>

Start{
    prepare $pBase: "Hello World\n" call Basic.Print(=)
}
```

3. Compile and run:

```
./ibytCompiler
./MyProgram
```

The compiler needs no arguments. It reads `Main.ibyt` in the current folder and finds the library in the folder `library`.

## What the compiler writes

| File | When |
|---|---|
| `MyProgram` | Always: the Linux program (ELF). |
| `MyProgram.asm` | Always: the generated assembler text, to read and learn from. |
| `MyProgram.img` | With `ibyt_bare` at the top of `Main.ibyt`: a boot image for a PC without an operating system. Try it with `qemu-system-x86_64 -drive format=raw,file=MyProgram.img -serial stdio`. |
| `MyProgram.app` | With `ibyt_app`: a program for the ibytBMS system. |
| `Debug/` | With `ibyt_print`: the compiler's inner tables (call tree, methods, stream and more). |

## Where to go next

- The language is described in the Quickstart and the Syntax Reference at https://www.ibyt.tech
- Every library module has its own description in `library/Name.md`.
- Compiler messages are in English and name the module, the line and the region of the mistake. They also carry a hint.
- Useful directives, one per line at the very top of `Main.ibyt`: `ibyt_regcheck` (checks register lists, always switch it on), `ibyt_debug` (the `§` probe), `ibyt_bounds` (before every array or `$pReg[$index]` access with a register index the program writes a record to `Debug/Bound.txt`: module, line, name, size, index; after a crash the newest record shows where), `ibyt_print` (compiler tables).

## Licence

MIT. See `LICENSE`.
