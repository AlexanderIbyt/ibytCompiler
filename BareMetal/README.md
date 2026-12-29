# ibyt compiler for ibytBMS (BareMetal) – source

The ibyt compiler that runs on the bare PC inside ibytBMS. It needs no operating system, no nasm and no ld.

| Path | Content |
|---|---|
| `*.ibyt` | Source of the compiler. `Main.ibyt` is the entry point. |
| `library/` | The library of this compiler. All modules are for bare metal. |

## Build

Copy a Linux `ibytCompiler` (from the Linux release) into this folder and run `./ibytCompiler`. The result `MyProgram.app` is the compiler for ibytBMS (`ibyt.app`).

## Install

Copy `ibyt.app` into `/apps` and the files of `library/` into `/library` of an ibytBMS disk. Start it with `run ibyt`.

A ready-built `ibyt.app` is in the download area of https://ibyt.tech. Tested with ibytBMS in QEMU, not yet on real hardware.

Licence: MIT, see `../LICENSE`.
