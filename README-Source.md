# ibyt compiler 1.37 – source

The compiler is written in ibyt and builds itself. This archive holds its source. The ready-to-use compiler and the language documentation are in the binary release (see `README.md`).

## Layout

| File | Task |
|---|---|
| `Main.ibyt` | Entry point. `Start{}` runs the whole pipeline. |
| `PreProcess.ibyt`, `File.ibyt`, `Pre.ibyt`, `Short.ibyt`, `Alias.ibyt` | Read the source files, short register names, register labels (`$reg@Name`), aliases. |
| `Lexer.ibyt`, `Token.ibyt`, `Data.ibyt` | Source text → tables and token stream; all tables and constants. |
| `RegCheck.ibyt`, `LabelCheck.ibyt`, `Warn.ibyt`, `Report.ibyt`, `Error.ibyt`, `Message.ibyt` | Register list check, label check, warnings, `ibyt_print` dumps, error messages. |
| `Compiler.ibyt`, `ASM.ibyt`, `ChangeTo.ibyt` | Code generator: token stream → assembler text (`MyProgram.asm`). |
| `TinyLink.ibyt`, `Asm2.ibyt`, `Enc.ibyt`, `EncRows.ibyt`, `Elf.ibyt`, `Flat.ibyt`, `Dyn.ibyt` | Own assembler, x86-64 encoder, ELF writer, flat images, dynamic linking. No nasm and no ld. |
| `INI.ibyt` | Compiler settings (defines only). |
| `library/` | The standard library the compiler imports. |
| `tests/` | Regression tests, run with `tests/run.sh`. |
| `tools/` | Helper scripts (Python 3), see below. |

`EncRows.ibyt` is generated. Do not edit it by hand.

## Build

You need a working `ibytCompiler` (from the binary release). Put it next to these files and the `library/` folder, then:

```
./ibytCompiler          # reads Main.ibyt, writes MyProgram (the new compiler)
cp MyProgram ibytCompiler
./ibytCompiler          # build again with the new compiler
```

A change is sound when the second and third build are **byte-identical** (self-build fixpoint, compare with `md5sum`). Then run the tests:

```
tests/run.sh ./MyProgram     # expect: 23 ok, 0 failed
```

## Conventions

- Register lists are checked by RegCheck and are mandatory: `keep` = preserved, bare name = may change, `focus` = result. A register that is not listed stays untouched.
- Hand-overs between caller and callee go through registers (`prepare`), not through RAM fields. RAM and arrays are for long-lived values.
- `->Name->` marks the target of a goto loop (a `goto` stands behind it), otherwise `->Name`.
- Comments are English. Compiler messages are in `Message.ibyt`.


## Licence

MIT. See `LICENSE`.
