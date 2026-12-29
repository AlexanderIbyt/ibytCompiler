# ibyt – compiler for Linux (x86-64), Version 1.46

ibyt is a small systems programming language between assembler and C. It is built for tight code in bits and bytes, for speed and for a simple syntax. The compiler is written in ibyt itself and rebuilds itself in under a second.

A Hello World program is **253 bytes**.

## Source and downloads

This repository holds the source of the compiler and the library. The ready-to-use compiler is in the releases and on https://ibyt.tech. How to build it: [README-Source.md](README-Source.md). The compiler that runs on the bare PC inside ibytBMS is in the folder [BareMetal](BareMetal/).

## What is in the release archive

| Path | What it is |
|---|---|
| `ibytCompiler` | The compiler. One static Linux x86-64 program |
| `start.sh` | Starts the compiler with a double-click (see Quick start). |
| `library/` | The standard library (modules `*.ibyt`, descriptions `*.md`, include files `*.inc`). Start with `library/README.md`. |
| `README.md`, `LICENSE` | This file and the MIT licence. |

## Requirements

- Linux on an x86-64 processor.
- Nothing else. The compiler has its own assembler and linker, so **nasm and ld are not needed**, neither for Linux programs nor for bare-metal images. (Tested with an empty PATH.)

## Quick start

1. Unpack the archive into an empty folder.
2. Create a file `Main.ibyt` next to `ibytCompiler` and `library/`:

```
import <Basic.ibyt>

Start{
    prepare "Hello World\n" call Basic.Print(=)
}
```

3. Compile. Choose one way:

   **With a double-click (no terminal knowledge needed):** double-click `start.sh` in the file manager. A dialog asks whether to run it in a terminal: answer **Run in Terminal** (or **Yes**). The compiler runs, shows its messages and waits for Enter before the window closes.
   If nothing happens or the file opens in a text editor, make it executable once: right-click `start.sh` → Properties → Permissions → "Allow executing file as program" (or run `chmod +x start.sh`), and in the file manager's settings set executable text files to "Ask what to do".

   **In a terminal:**

```
./ibytCompiler
```

4. Run your program: double-click `MyProgram` or type `./MyProgram` in a terminal.

The compiler needs no arguments. It reads `Main.ibyt` in the current folder and finds the library in the folder `library`.

## Programs in another folder

```
./ibytCompiler path/to/MyFolder/
```

The compiler stays where it is and translates the `Main.ibyt` of that folder. `MyProgram`, `MyProgram.asm` and `Debug/` are written into that folder. For `import <Name.ibyt>` it uses the `library/` next to the compiler; a `library/` inside the program folder is not used (`ibyt_library` in `Main.ibyt` still selects another one). The options follow the folder, for example `./ibytCompiler MyFolder --check`. Without a folder everything is as before.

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
- Compiler messages are in English and name the module, the line and the region of the mistake. They also carry a hint, often a ready line to copy ("Did you mean ...?", "Correct call: ...").
- Command line: `./ibytCompiler --check` translates and reports all errors and warnings without assembling or linking. `./ibytCompiler --help Module.Name` shows the register list, the prepare list, a call line to copy and the comment of a methode (`--help` alone lists the options). `./ibytCompiler --query callers Name`, `--query clobbers Name` and `--query refs Name` answer questions about the program in a fixed format, one line per fact with fields separated by `|` (who calls a methode, what a methode changes/keeps/returns, where a word stands). `./ibytCompiler --edit replace|insert|delete Module.Name N "text"` changes one line of a methode (N counts from its declaration line, 1 = the line with `methode`): the module is saved in `Debug/Backup/`, the whole program is checked afterwards (`--check --no-fix` in a new process) and the module is put back if the check fails. Library modules are never changed. The exit code is 0 for success and 1 for an error.
- Useful directives, one per line at the very top of `Main.ibyt`: `ibyt_regcheck` (checks register lists, always switch it on), `ibyt_debug` (the `§` probe), `ibyt_bounds` (before every array or `$pReg[$index]` access with a register index the program writes a record to `Debug/Bound.txt`: module, line, name, size, index; after a crash the newest record shows where), `ibyt_print` (compiler tables).
- Monitoring mode: write `ibyt_watch` at the top of `Main.ibyt` and start `./ibytCompiler`. It then stays running and watches the modules of your program (not the library). Whenever you save, it reports for every `call` in the lines you changed, in one line, the declared register list and the prepare names of the callee. A callee that does not exist is reported as `NOT FOUND` with the closest name. Below it the monitor shows the assembler that the compiler makes of the lines you changed: the source line, then its asm lines (the code generator runs once over the program into `Debug/Show.asm`; `MyProgram.asm` is not touched, nothing is assembled or linked). Below the asm of a line the monitor shows which registers hold a value and which are undefined after a call, and the compiler's warnings for the changed lines. Below the asm of a line the monitor shows its size in machine code (`= N bytes`, taken from the own assembler). A line that makes many instructions is marked (`^ this line makes N instructions`). After the asm view the monitor tries the whole program with the own assembler: if it cannot encode an instruction (nasm would take over silently), it names the instruction and its source line. Lines without code show no asm; the lines of an `asm methode` body are shown under their own source lines. Nothing is written into your sources (no register lists are completed). Half-written code does no harm: the compiler says it cannot check yet and waits for the next save. All reports are also in `Debug/Watch.log`. Stop with Ctrl+C, or switch it off by taking `ibyt_watch` out of `Main.ibyt` (the monitor then ends itself).

## Licence

MIT. See `LICENSE`.

## instruction (1.41)
`Instruction.ibyt` (Library oder Programmordner) definiert `instruction Name a, b{ asm "..." bytes "..." }`; im Code `set Name p1, p2`. Siehe Ibyt-155.
SIMD: alle xmm-Befehle SSE bis SSE4.2 stehen in library/Instruction.ibyt (272 Befehle, gegen nasm geprüft, Test i06).
