# ibyt compiler 1.46 – source

The compiler is written in ibyt and builds itself. This archive holds its source. The ready-to-use compiler and the language documentation are in the binary release (see `README.md`).

## Layout

| File | Task |
|---|---|
| `Main.ibyt` | Entry point. `Start{}` runs the whole pipeline. |
| `PreProcess.ibyt`, `File.ibyt`, `Pre.ibyt`, `Short.ibyt`, `Alias.ibyt` | Read the source files, short register names, register labels (`$reg@Name`), aliases. |
| `Lexer.ibyt`, `Token.ibyt`, `Data.ibyt` | Source text → tables and token stream; all tables and constants. |
| `RegCheck.ibyt`, `LabelCheck.ibyt`, `Warn.ibyt`, `Report.ibyt`, `Error.ibyt`, `Message.ibyt` | Register list check, label check, warnings, `ibyt_print` dumps, error messages. |
| `Folder.ibyt`, `Query.ibyt`, `Edit.ibyt`, `Watch.ibyt`, `Help.ibyt`, `Suggest.ibyt`, `Fix.ibyt` | Compiling another folder, queries, edits, monitoring mode, help texts, suggestions and fixes. |
| `Element.ibyt`, `Instr.ibyt`, `Ensure.ibyt`, `ErrCode.ibyt` | Element lines, instruction blocks, ensure checks, error codes (list in `ErrorCodes.md`). |
| `Rtl.ibyt`, `EfiPack.ibyt` | Network card driver and EFI packing. |
| `BareMetal/` | The compiler for ibytBMS, with its own library. |
| `Compiler.ibyt`, `ASM.ibyt`, `ChangeTo.ibyt` | Code generator: token stream → assembler text (`MyProgram.asm`). |
| `TinyLink.ibyt`, `Asm2.ibyt`, `Enc.ibyt`, `EncRows.ibyt`, `Elf.ibyt`, `Flat.ibyt`, `Dyn.ibyt` | Own assembler, x86-64 encoder, ELF writer, flat images, dynamic linking. No nasm and no ld. |
| `INI.ibyt` | Compiler settings (defines only). |
| `library/` | The standard library the compiler imports. |


`EncRows.ibyt` is generated. Do not edit it by hand.

## Build

You need a working `ibytCompiler` (from the binary release). Put it next to these files and the `library/` folder, then:

```
./ibytCompiler          # reads Main.ibyt, writes MyProgram (the new compiler)
cp MyProgram ibytCompiler
./ibytCompiler          # build again with the new compiler
```



## Conventions

- Register lists are checked by RegCheck and are mandatory: `keep` = preserved, bare name = may change, `focus` = result. A register that is not listed stays untouched.
- Hand-overs between caller and callee go through registers (`prepare`), not through RAM fields. RAM and arrays are for long-lived values.
- `->Name->` marks the target of a goto loop (a `goto` stands behind it), otherwise `->Name`.
- Comments are English. Compiler messages are in `Message.ibyt`.


## Licence

MIT. See `LICENSE`.
