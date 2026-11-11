# ibyt – Reference Manual for AI

Status: 10 November 2026, compiler 0.70 (stage p116, ibytBMS 0.33; bug fixes of 10 November 2026 are included). Language: ibyt (formerly Iron), file extension `.ibyt`.

**Purpose:** Whoever has read this manual can write working ibyt programs without guessing. Every complete example (a block containing `Start{`) was compiled and run with the compiler. Blocks marked `ibyt-frag` are fragments that belong inside a method or program and cannot be compiled on their own.

**Precedence:** This manual overrides older documents. `Iron-*.md`, `Iron-Referenz-KI.md` and many test programs still show `call X()` with an empty list, `already`, `func`, `.iron` extensions and `iron_` directives – all of that is invalid today (now: `.ibyt`, `ibyt_` directives, register list mandatory).

**Rules for the AI:**
1. Do not invent anything. What is not written here or in `library/*.md` is unknown – ask, or pick the simplest known form.
2. Always start from a complete example in this manual and modify it.
3. Always compile the result. The compiler is strict and says exactly what is wrong. It reports errors (no program is produced) and warnings (`Debug/Warnings.txt`); the goal is 0 warnings.
4. Call library methods only with their declared register list and declared `prepare` (section 6 and `library/Name.md`).

Markers in the text: **Warning (Achtung)** = leads to a wrong result or crash without any compiler message. **Caution (Vorsicht)** = the compiler reports it, but the message is easy to misread. **Tip** = saves code or time.

---

## 1. The language in one minute

ibyt sits between assembler and C. There are no function arguments in the C sense and no stack for variables: computation happens in **named registers** (`$base`, `$work`, …), which the programmer uses like global variables. The compiler translates every statement 1:1 into a few x86-64 instructions (no optimizer that rearranges anything). In addition there are: variables in the data section, arrays, bit fields, flags, heap, SIMD lanes and multicore.

Basic statement pattern: `Target: Value` (the colon is the assignment), `Target +: Value` (compute on the target), `Target++`.

```ibyt
import <Basic.ibyt>

Start{
    $work: 40
    $work +: 2
    prepare $base: $work call Basic.PrintInt(solid base)
    prepare $base: 10 call Basic.PrintChar(solid base)
}
```
Output: `42`. `Start{ … }` is the entry point. The program ends cleanly at the end of `Start`.

- **Comments:** `//` to end of line and `/* … */`. A block `/#methode Name{ … }#/` mutes **one whole method** (or a codeblock); `/# #/` in the middle of a body is an error.
- **Indentation** is free. Several statements per line are allowed (`$base: 10 call Basic.PrintChar(solid base)`).
- **Names** have at most 31 characters; duplicate names (variable, method, define, import) are errors.
- **Numbers:** `255`, `3_000_000`, `0xDEAD_BEEF`, `0b0101`, character `'A'`, negative `-5`.
- **Strings** are 0-terminated byte arrays. The compiler converts the escapes `\n \t \r \e \a \\ \0 \xHH` at compile time; a `"` inside text is written `\x22`.

## 2. Program structure and directives

Order within a file: **directives → `import` → defines/enums/constants/variables → methods → `Start{}`** (only in `Main.ibyt`). Variables, defines and enums come *before* the first method.

```ibyt-frag
ibyt_regcheck                  // directives stand at the very top of Main.ibyt
ibyt_labelcheck

import <Basic.ibyt>            // library (lives in the folder library)
import <String.ibyt>
import "Disk.ibyt"             // own module in the project folder (only Main may import)
```

| Directive | Effect |
|---|---|
| `ibyt_debug` | writes intermediate state to `Debug/` and enables `§` (debug output of a register) |
| `ibyt_bare` | program without an operating system, output `MyProgram.img` (boot image) |
| `ibyt_app` | program for ibytBMS, output `MyProgram.app` |
| `ibyt_print [Module[.Method]]` | writes the generated assembler of a module/method to `Debug/` |
| `ibyt_asm_only` | only `MyProgram.asm`, no call to nasm/ld |
| `ibyt_multicore` | enables `core` methods and power functions |
| `ibyt_deadcode` | keeps all methods (does not remove unused ones) |
| `ibyt_regcheck` | checks that the methods' register lists are correct (recommended, always switch it on) |
| `ibyt_labelcheck` | checks the register-label rule (section 6.4) |
| `ibyt_trap` | `ibyt_bare` only: on a CPU exception (page fault, divide by 0, …) shows name, RIP and registers (section 16) |
| `ibyt_reglist_free` | makes register lists optional (legacy code only) |
| `ibyt_library "Path"` | different library folder |
| `needs ibyt_bare` / `needs not ibyt_bare` | module runs only in this mode (appears in library modules) |
| `extern "lib.so"` | link a dynamic C library (section 14) |

**Compiling:** The project folder contains `Main.ibyt` and the folder `library` (or a link to it). Run `ibytc` without arguments. Result: Linux ELF `MyProgram`; with `ibyt_app` the file `MyProgram.app`; with `ibyt_bare` the image `MyProgram.img`. The compiler's messages are in English and name module, line and region.

**Warning:** Warnings are written only to `Debug/Warnings.txt`, not to the screen (the screen shows only the count). With 0 warnings the file is not rewritten – an old file can therefore be stale. Unused variables are listed in `Debug/Unused.txt`.

## 3. Registers

| Name | Register | Role (convention) |
|---|---|---|
| `_` | rax | result, accumulator; `syscall` and divisions destroy it |
| `$base` = `$pBase` | r14 | main parameter / pointer |
| `$temp` = `$pTemp` | r15 | second parameter / pointer |
| `$work` | rbx | working register |
| `$index` | r13 | index |
| `$counter` | r12 | counter, result of searches and random |
| `$slot` = `$pSlot` | r10 | helper register |
| `$value` = `$pValue` | r8 | |
| `$unit` = `$pUnit` | r9 | |
| `$xmm2` … `$xmm15` | xmm2..xmm15 | for temporary storage, for lanes/SIMD (section 11) |

**Hidden registers** (never in register lists, never in `prepare` as `$name`): `rcx`, `r11`, `rdx`, `rsi`, `rdi`. The compiler uses them itself as helper registers (`r11`, for example, for `int32 $pBase[2]: Variable`). In `asm methode` you may use them freely.

**Pointer registers:** Every named register has a pointer form with the prefix `p` (`$pBase`, `$pTemp`, `$pWork`, …). It is the **same register**; the `p` only tells the compiler "address, contents through `[ ]`".

```ibyt
import <Basic.ibyt>

byte Feld[8]

Start{
    $pBase: Feld            // address of Feld into r14 (an array name is already the address)
    $pBase[0]: 65           // Feld[0] = 'A'  (mov byte [r14+0], 65)
    $pBase[1]: 66
    $index: 1
    $work: $pBase[$index]   // read: rbx = byte at address r14+r13
    prepare $base: $work call Basic.PrintChar(solid base)
    prepare $base: 10 call Basic.PrintChar(solid base)
}
```
Output: `B`.

**Warning:** `$pBase` and `$base` are r14. Writing `$base: …` overwrites the pointer. The target of a read statement must therefore never be the pointer register itself: the compiler rejects `$base: $pBase[0]`; use another register (`$work: $pBase[0]`).

**Warning:** Pointer access is **byte-wise** by default. Reading an `int32` array through `$pTemp` yields single bytes. Force the width: section 4.4.

**Tip:** Register values do not survive a `call` unless the method's register list says so (section 6). Save important values in a variable or an xmm register before the call (`$xmm2: $base`, later `$base: $xmm2`).

## 4. Variables, arrays, pointers

### 4.1 Declaration
Module level, before the methods. Without an initial value = 0.

```ibyt-frag
byte    Flagge: 1                    // 8 bits, initial value 1
int16   Kurz                         // 16 bits, 0
int32   Zaehler: -1                  // 32 bits, negative initial value allowed
int64   Gross: 123456789012          // 64 bits
float32 F32: 1                       // floating point (section 12.3)
float64 F64
byte    Puffer[8192]                 // array without initial value (all 0)
int32   Tab[]: {5, 6, 7}             // array with initial values, size taken from the list
byte    Gruss[]: "Hallo"             // string = byte array with 0 at the end
const byte Titel[]: "Text"           // constant (read only), do not forget "[]"
private int64 Nur: 0                 // visible only in its own module ("public" is the default in practice: write it out)
```
- One-dimensional arrays; there are no multi-dimensional arrays.
- **Warning (reading with sign):** An `int32` variable or `int32` array element is **zero-extended** when loaded (32 bits, upper half 0). A stored -90 comes back as `4294967206`, without a message. The same holds for `int16` and `byte`. Load sign-correct: variable with `$work: 0 + signed Var` (section 5); array element or `int32 $pTemp[i]` first into a register, then extend: `$work <<: 32` and `signed $work >>: 32` (checked: -90 stays -90). Alternative: bias the tables (0/1/2 instead of -1/0/1).
- **Warning (index errors):** An array index is **not checked**. A negative or too large index (often an unset variable that shows up as 0xFFFFFFxx) silently reads and writes foreign memory. In bare-metal programs this ends as a page fault (visible with `ibyt_trap`, section 16). Limit an index yourself before the access.
- Variables are **global to the module** (data section). There are no stack variables and no variables inside a method – the message for that is "Variables cannot be declared inside a methode".
- Access from other modules: `Module.Variable`, `Module.Array[i]`.

### 4.2 Assignment and arithmetic
```ibyt
import <Basic.ibyt>

int64 Summe: 0
int32 Tab[]: {5, 6, 7}

Start{
    Summe: 10                   // variable = number
    $work: Summe                // register = variable
    $work +: 5                  // += ; also: -:  *:  /:  %:
    Summe: $work                // variable = register
    Summe++                     // ++ and -- on variables
    $work: Summe * 2            // expression with ONE operator (variable/register/number)
    $work +: 1
    $index: 2
    _: Tab[$index]              // read an array element into a register
    $work +: _
    prepare $base: $work call Basic.PrintInt(solid base)
    prepare $base: 10 call Basic.PrintChar(solid base)
}
```
Output: `40` (Summe 16 → 16*2+1 = 33, plus Tab[2]=7).

Rules:
- An expression to the right of `:` has **one** operator (`$work: Summe * 2`, `$base: RowX + OffX`); do longer calculations in steps with `+:` `*:` …
- **Fixed on 10 November 2026 (BUG-003, BUG-004):** If the target register stands to the right of a minus or a multiplication (`$work: 0 - $work`, `$base: 3 * $base`), the compiler now computes correctly (`neg` + `add`, right value saved in rcx beforehand; also with pointer spelling `$pWork: 100 - $work`). Older compiler builds computed with the overwritten target and gave 0 or a wrong value **without a message**; there, use `$work *: -1` or another target register.
- **Fixed on 10 November 2026 (BUG-001 and follow-ups):** Numbers above 0x7FFFFFFF (also as a `define`) in `compare`, `+:`, `-:`, `*:`, `$reg: a + number`, `$reg: a - number` and `Variable: number` (int64) are loaded by the compiler via r11/rcx. Still not covered: pointer/index with `+:`/`-:` and such a number (`int32 $pTemp[1] +: 0x80000000`): use a register there.
- Operators: `:` `+:` `-:` `*:` `/:` `%:` `++` `--`.
- **Bit operators and shifts as operators (`&: |: ^: ~~ <<: >>:`) work only on registers**, not on variables/arrays. For a variable: load, compute, write back.
- **Arrays must not appear directly in arithmetic or conditions**: load into a register first (`_: Tab[$index]`). `Arr[i]++` also does not exist on ordinary arrays (exception: access through a pointer with a width word, 4.4).
- The index of an array may be a number, a `define`, an enum field (`Type.Field`), a register, `_` or a module variable.
- Writing into an array: the value is a number, define, enum or register – **not a variable** for bitpack arrays; load `_: Variable` first, then `Arr[i]: _`.
- **Warning:** If an initial value does not fit the type (`byte W: 300`), the compiler reports an error. At **run time** the value is truncated without a message: `$work: 300`, `W: $work` stores 44 in a byte.

### 4.3 Bit fields: `bit1`, `bit2`, `bit4`, `bit12`, `bit24`
Arrays only. Several elements share one byte (`bit1` 8 per byte, `bit4` 2 per byte); `bit12` and `bit24` have odd widths. No initial values, unsigned only. For 8/16/32 bits use `byte`/`int16`/`int32`.

```ibyt
import <Basic.ibyt>

bit1 Sieb[1000]                 // 125 bytes
bit4 Nib[10]                    // 5 bytes
bit24 Farbe[64]                 // RGB24, 192 bytes
enum Fl{ Core, Mmu, Fpu }       // enum as index: readable bit names
bit1 Cpu[16]

Start{
    Sieb[7]: 1
    Nib[3]: 9
    Farbe[2]: 0xFF8000
    Cpu[Fl.Mmu]: 1
    $index: 3
    $work: Nib[$index]
    prepare $base: $work call Basic.PrintInt(solid base)
    prepare $base: 10 call Basic.PrintChar(solid base)
    $index: 2
    $work: Farbe[$index]
    prepare $base: $work call Basic.PrintHex(solid base)
    prepare $base: 10 call Basic.PrintChar(solid base)
    if (Cpu[Fl.Mmu]){ prepare $base: 77 call Basic.PrintChar(solid base) }     // bit1 may stand directly in the condition
    if (Cpu[Fl.Fpu]){ prepare $base: 70 call Basic.PrintChar(solid base) }
    prepare $base: 10 call Basic.PrintChar(solid base)
}
```
Output: `9`, `0xFF8000`, `M`.

- **Caution:** A number that does not fit the field width (`bit12` element `4096`) is a compiler error. If the value comes from a register it is silently truncated to the field width.
- **Warning:** Writing is read-modify-write and **not atomic**. Protect it yourself on several cores. Exception: `bit24` writes a whole element.
- Only `bit1` may stand alone in a condition (result in the carry); `compare (F[1] = 1)` is an error.

### 4.4 Pointers and width
A pointer register reads and writes **bytes** unless told otherwise. If an element should be wider, a **width word** (`int16`, `int32`, `int64`) stands directly in front of the pointer register – and applies to that one statement only.

```ibyt
import <Basic.ibyt>

int32 Tab[8]

Start{
    $pTemp: Tab
    int32 $pTemp[2]: 70000          // writes 4 bytes at element 2 (address + 2*4)
    $counter: 5
    int32 $pTemp[3]: $counter
    $work: int32 $pTemp[2]          // read: the width word stands on the value side
    prepare $base: $work call Basic.PrintInt(solid base)
    prepare $base: 10 call Basic.PrintChar(solid base)
    int32 $pTemp++                  // pointer one element (4 bytes) further
    int32 $pTemp +: 1               // one more
    $work: int32 $pTemp[1]          // = Tab[3]
    prepare $base: $work call Basic.PrintInt(solid base)
    prepare $base: 10 call Basic.PrintChar(solid base)
    int32 $pTemp[0]++               // arithmetic in memory (inc dword)
    int32 $pTemp[0] +: 7
}
```
Output: `70000`, `5`.

- Pointer steps `++ -- +: -:` advance in elements (`int32 $pTemp +: 3` = +12 bytes).
- A **pointer variable** stores an address: `pointer byte pB`, `pointer int16 pW`, `pointer int32 pD`, `pointer int64 pQ`. With it the width and the notation `pD[2]: 100000` apply without a register: `pD: Tab` sets the address.
- **Caution:** A width word in a statement where it has no effect (`int32 $pBase: Feld`) is an error. `int32 $counter: 5` reports "Variables cannot be declared inside a methode" – this word applies only in front of pointer registers and in front of lanes (section 11).

## 5. Signedness (`signed`)

Signedness is an **interpretation**, not a type. Registers hold two's complement. The default is unsigned.

| Wish | Notation |
|---|---|
| negative number | `$work: -45`, `Var +: -3` |
| narrow variable, sign-correct in a calculation | `$work: 0 + signed Kurz` (movsx), `$work +: signed Var16` |
| sign-correct comparison | `compare(signed $work < 0) goto_true Neg` |
| sign-correct division / remainder | `signed $work /: 7` (idiv) |
| right shift with sign | `$work: signed $work >> 2`, `signed $work >>: 1` (sar) |

- `signed` stands **in front of the operand**, never in front of a number (`signed 5` is a lexer error; write `-5`).
- A negative literal on the right or left automatically makes the calculation signed.
- **Warning:** A plain `$work: signed Kurz` (loading only, no calculation) does **not** extend the sign – the register then holds the unsigned value (65531 instead of -5; checked with compiler 0.70). Write `$work: 0 + signed Kurz`. If your program needs negative values from narrow variables: test it!
- **Warning:** `compare`, `if` and `loop` are **unsigned** (`jb`/`ja`). `compare($work < 0)` is never true. With `signed` in front of the register or a negative literal on the right, the comparison is sign-correct.
- `Basic.PrintInt` prints the register as a **signed 64-bit number** (-15 in the register becomes `-15`). A number from a narrow variable is only negative if it was sign-extended to 64 bits beforehand (`0 + signed Var16`); otherwise it prints e.g. 65531.

```ibyt
import <Basic.ibyt>

int16 Neg: -5

Start{
    $work: 0 + signed Neg          // -5, sign-correct
    $work *: 3                     // -15
    compare(signed $work < 0) goto_true Minus
    prepare $base: 80 call Basic.PrintChar(solid base)      // 'P' (positive) - not reached here
    goto Ende
    ->Minus
    prepare $base: 45 call Basic.PrintChar(solid base)      // '-'
    $work *: -1                                             // absolute value (negate: not $work: 0 - $work, see 4.2)
    prepare $base: $work call Basic.PrintInt(solid base)
    ->Ende
    prepare $base: 10 call Basic.PrintChar(solid base)
}
```
Output: `-15`.

## 6. Methods, register lists and `prepare`

### 6.1 Structure
```ibyt
import <Basic.ibyt>

// Add: $base + $temp -> $base. Carry = result fits in 32 bits.
prepare $base@A, $temp@B
private methode Add(_, base, solid temp){
    $base +: $temp
    _: $base
    compare(_ > 0xFFFFFFFF) goto_true Zugross
    set_carry
    return
    ->Zugross
    unset_carry
}

Start{
    prepare $base: 30, $temp: 12
    call Add(_, base, solid temp)
    goto_flag not_carry Fehler
    prepare $base call Basic.PrintInt(solid base)
    ->Fehler
    prepare $base: 10 call Basic.PrintChar(solid base)
}
```
Output: `42`.

- `public methode Name(list){ … }` / `private methode …`. `Start{}` has no list.
- A method with **no** registers has `(_)`; an empty `()` is invalid (only for library asm methods that have no list at all, nothing follows the name at the call, see `library/*.md`).
- `return` leaves the method; so does the end of the body. `set_carry` / `unset_carry` set the success flag (**carry = success / true / found**, everywhere in the library).
- Methods in the own module are called without a prefix, others with `Module.Method`.
- A method must not import itself; library modules import no other modules, the main program imports everything needed.

### 6.2 The register list
The list in the declaration says **what the method does with which register**. Names only, without `$` (`base temp work index counter slot value unit xmm2 … _`); never `rcx r11 rdx rsi rdi`.

| Entry | Meaning |
|---|---|
| `base` | register is **modified** (or used as input and undefined afterwards) |
| `solid base` | register has **the same value** on exit as on entry |
| `focus counter` | register is the method's **output** |
| `base@Text` | label: what the register holds on entry (hint only, removed before the lexer) |
| not mentioned | register is not touched – changing it anyway produces a message (`ibyt_regcheck`) |

- The list is **mandatory** and the number of entries at the `call` must match the declaration ("the declaration is the boss"). Order does not matter; the registers are compared.
- If a method calls another one it **inherits** its registers: whatever `SetPoint` modifies must also appear in the calling method's list.
- `call X(=)` is the silent form: the declaration applies without repeating the list.
- A list containing only `_` counts as one entry; the call then also writes `(_)`.
- **Tip:** Write the list by feel first, compile with `ibyt_regcheck` and let the compiler name the missing/superfluous registers (finding A: used but not listed; B: `solid` but modified; C: listed but never written; D: never used).

### 6.3 `prepare`: passing parameters
A method can specify **before** its declaration into which registers its parameters must go (up to **6** entries, possibly spread over several lines):

```ibyt
import <Basic.ibyt>

prepare $base@Number, $temp@Factor
private methode Mul(_, base, solid temp){
    $base *: $temp
}

prepare r11, $temp@Number          // r11 = hidden register (useful for asm only)
private asm methode Add3(base, temp, work){
    mov r14, r11
    add r14, r15
    add r14, rbx
    ret
}

Start{
    prepare $base: 6, $temp: 7              // assignment + hand-over in one
    call Mul(_, base, solid temp)
    prepare $base call Basic.PrintInt(solid base)     // same register: no code, the line must still be there
    prepare $base: 10 call Basic.PrintChar(solid base)

    prepare $work: 5, $temp: 7                // r11 = rbx (declaration order: r11, temp)
    call Add3(base, temp, work)
    prepare $base call Basic.PrintInt(solid base)
    prepare $base: 10 call Basic.PrintChar(solid base)

    prepare "Hallo\n", 6                       // text + number straight into the target registers
    call Basic.Put(_)
}
```
Output: `42`, `17`, `Hallo`.

Call forms (directly before `call` or `inline`):

| Call | Meaning |
|---|---|
| `prepare $base` | contents of `$base` into the declared register (same register: no code) |
| `prepare 10`, `"Text"`, `Variable`, `define`, `Enum.Field` | load a value |
| `prepare $base: 10` | first `$base: 10`, then hand over (anything a normal assignment can do, also `$base: $a + 1`) |
| `prepare $work: 5, $temp: 7` | several values; order = order of the declaration |

- **Warning:** If the method has a `prepare` declaration, a `prepare` **must** stand before the call. If it is missing, the compiler stops ("declares a prepare list, but no prepare stands in front of the call"). The same applies to too many/too few values, or a `prepare` before a method without a list.
- **Warning (order):** Arguments run one after another. A later one must not use a register that an earlier one has already filled: `prepare $base: 1, $temp: 2` with declaration `$temp, $base` is an error. Correct: `prepare $temp: 1, $base: 2`. A swap (`prepare $base, $temp` with declaration `$temp, $base`) is also an error.
- `already` no longer exists (error). Old `already $work: 5` → `$work: 5`.
- **Tip:** `prepare $base: 10 call Basic.PrintChar(solid base)` on one line is the normal case.
- **Tip:** Text with length → `Basic.Put` (16 bytes of code, no search for the 0); 0-terminated text → `prepare $pBase: "…" call Basic.Print(solid base)`.

### 6.4 Register labels (`name@Label`)
Labels are **notes** on the register: `$base@Pos: Cur`, `base@Text` in lists. The compiler removes them before the lexer (the assembler is identical with and without labels). With `ibyt_labelcheck` it reports warnings when a block is not readable:
- After `->Label` all knowledge is gone: the first use of each register after it carries a label.
- Method start: knowledge comes from the list. `if`/`else`: knowledge stays in the branch, a register set there is unknown after it. `loop`: at the start only what the loop does not change holds.
- Loading from a variable sets the label automatically to the variable name; numbers and expressions get the name the programmer writes: `$counter@Op: 34`.
- BUG-002 (false label warning at a `prepare` line after an earlier label) was fixed on 10 November 2026. If `ibyt_labelcheck` reports "carries a different label than the one it was given earlier", check the label first, not the logic.

### 6.5 `asm methode`
Body in assembler (nasm syntax). The method's label is `Module_Name`, module variables are `[rel Module_Name]`, local labels start with a dot.

```ibyt
import <Basic.ibyt>

int64 Zaehler: 0

// Times3: $base * 3 -> $base (asm only)
public asm methode Times3(base){
    lea r14, [r14+r14*2]
    ret
}

// Bump: increments the module variable Zaehler
asm methode Bump(_){
    inc qword [rel Main_Zaehler]
    ret
}

Start{
    $base: 14
    call Times3(base)
    call Bump(_)
    call Bump(_)
    prepare $base call Basic.PrintInt(solid base)
    prepare $base: 10 call Basic.PrintChar(solid base)
    $base: Zaehler
    prepare $base call Basic.PrintInt(solid base)
    prepare $base: 10 call Basic.PrintChar(solid base)
}
```
Output: `42`, `2`.

- The body must end with `ret` (except `noreturn asm methode`, which never returns, e.g. exit routines).
- **Warning:** The register list of an asm method is **not** checked against the body – it must be correct, otherwise the caller computes with wrong assumptions. Write `solid` only if the body really preserves the register (`push`/`pop`).
- **Warning:** Dead-code removal sees only `call Name` and `jmp Module_Name` in asm bodies; variables or methods used only in asm can be removed as "unused" (workaround: a reference in ibyt code, or `ibyt_deadcode`).
- Body at most 20000 characters.
- `syscall` destroys `rax`, `rcx`, `r11`.
- **Warning:** `cmp r64, imm` with constants from 0x80000000 to 0xFFFFFFFF written in asm is **your** assembler, not ibyt's: nasm sign-extends imm32. In ibyt code, `compare($base = 0xFFFFFFFF)` was BUG-001 (fixed on 10 November 2026, compiler list Ibyt-120c); in older builds load the value into a register first and compare registers.

### 6.6 `inline` and `codeblock`
A `codeblock Name{ … end }` is inserted at the call site with `inline Name()` (no `call`, no return). `end` jumps to the end of the block, `return` leaves the host method. Useful for tiny routines in hot loops (library: `Basic.HashString_Inline`).

```ibyt
import <Basic.ibyt>

codeblock Dbl{
    $work *: 2
    end
}

Start{
    $work: 21
    inline Dbl()
    prepare $base: $work call Basic.PrintInt(solid base)
    prepare $base: 10 call Basic.PrintChar(solid base)
}
```
Output: `42`.

## 7. Control flow

```ibyt
import <Basic.ibyt>

Start{
    $counter: 0
    loop ($counter < 5){                      // while loop
        $counter++
        if ($counter = 3){ goto Weiter }      // "continue"
        prepare $base: $counter call Basic.PrintInt(solid base)
        ->Weiter
    }
    prepare $base: 10 call Basic.PrintChar(solid base)

    $work: 7
    compare($work > 5) goto_true Gross        // compare and jump
    prepare $base: 75 call Basic.PrintChar(solid base)   // 'K'
    goto Ende
    ->Gross
    prepare $base: 71 call Basic.PrintChar(solid base)   // 'G'
    ->Ende
    if ($work = 7){ prepare $base: 49 call Basic.PrintChar(solid base) } else { prepare $base: 48 call Basic.PrintChar(solid base) }
    prepare $base: 10 call Basic.PrintChar(solid base)
}
```
Output: `1245`, `G1`.

- **Label:** `->Name` (only inside the method; name unique per method). `goto Name` forward, `goto Name↑` backward (arrows are cosmetic and ignored).
- **Condition** `compare(L op R)`, `if (…)`, `loop (…)`:
  - Operators `=` `!=` `<` `<=` `>` `>=` (**`==` is deprecated**), unsigned; sign-correct with `signed`.
  - **Left** stands a register (`$base`, `_`), `$pReg[position]` or a flag/`bit1` element. A variable or an array on the left is an error.
  - Right: number, character, register, variable, `Module.Variable`, `Enum.Field`, `define`.
  - `and` / `or` with parentheses: `if ($work >= 2 and $work <= 4 and $work != 3)`; mixing only with parentheses (`(a or b) and c`).
- **Jumps after `compare`:** `goto_true Label`; `goto_flag carry|not_carry|zero|not_zero Label` (after methods with a carry result, directly behind the `call`: `call X(…) goto_flag not_carry Fehler`).
- `if_flag carry{ … } else{ … }` tests the carry directly.
- **There is no `goto_false`** – invert the condition. (The test directory `gotofalse` checks the error message.)
- **Caution:** `if (Name)` on a flag bit/`bit1` evaluates the **carry** (`bt`); do not insert an instruction in between that changes the carry.
- **Warning:** `loop` checks the condition **before** each pass; if the body does not change the compared register, the loop runs forever. There is no `break`: use `goto` to a label after the loop.
- **Warning:** Labels belong to the whole method, even if they stand inside a `loop`/`if` block. **Never** give the same name twice in one method – the compiler does not report a duplicate reliably, and the jump then goes to an unexpected target.

## 8. Constants, enums, flags

```ibyt
import <Basic.ibyt>

define BREITE: 80                      // number or string; the colon is mandatory
define HALB: BREITE / 2                // arithmetic in define: +, -, *, /, <<, >> with numbers and other defines
public enum Farbe{ Rot, Gruen, Blau: 7, Gelb }     // from 0, value settable with ":", then continues +1
flag Opt{ fast, safe, debug }          // up to 16 named bits in an int16
byte Karte[BREITE]

Start{
    $work: HALB
    prepare $base: $work call Basic.PrintInt(solid base)
    prepare $base: 10 call Basic.PrintChar(solid base)
    $work: Farbe.Gelb                  // 8
    prepare $base: $work call Basic.PrintInt(solid base)
    prepare $base: 10 call Basic.PrintChar(solid base)

    Opt.safe: true                     // set/clear a single bit: true/false or 1/0
    Opt.debug: 1
    if (Opt.safe){ prepare $base: 83 call Basic.PrintChar(solid base) }
    if (Opt.fast){ prepare $base: 70 call Basic.PrintChar(solid base) }
    Opt: false                         // clear the whole container
    compare (Opt.debug) goto_flag carry Gesetzt
    prepare $base: 45 call Basic.PrintChar(solid base)
    ->Gesetzt
    prepare $base: 10 call Basic.PrintChar(solid base)
}
```
Output: `40`, `8`, `S-`.

- `define` is pure text substitution at compile time (costs nothing). String defines are not allowed in calculations and cannot be assigned directly to a variable; as a `prepare` value or `$pBase: TEXT` they can. `public`/`private` possible.
- `enum` is a series of numbers; a field costs nothing at run time. Valid as an array index (`Cpu[Fl.Mmu]`) and as a `prepare`/comparison value. With module: `Module.Type.Field`. **Caution:** Duplicate field names in the same `enum` are reported by the compiler (tests `enumdup_e1/e2`); an enum value as array size (`bit1 A[Fl.Count]`) does not work.
- `flag Name{ a, b }`: container of up to 16 bits. `Name.a: true`, `Name: true` (all), `if (Name.a)`, `compare (Name.a) goto_flag carry L`. A flag container with only one bit is allowed.
- Useful standard values: `Ascii.ibyt` provides defines for all ASCII characters (`import <Ascii.ibyt>`).

## 9. Value form: `if` as an expression (cmov)

`Target: if (condition) A else B` selects without a jump (cmov). It stands to the right of `:` and also directly in `prepare`.

```ibyt
import <Basic.ibyt>

byte B8: 200
int32 Wert: 10

Start{
    $counter: 99
    $base: 5
    prepare $base: if ($base = 5) 50 else $counter call Basic.PrintInt(solid base)   // 50
    prepare $base: 10 call Basic.PrintChar(solid base)
    prepare $base: if ($counter = 0) B8 else Wert call Basic.PrintInt(solid base)    // 10 (variable, matching width)
    prepare $base: 10 call Basic.PrintChar(solid base)
    _: if ($counter > 50) 3 else 4                                                   // target may also be _
    prepare $base: _ call Basic.PrintInt(solid base)
    prepare $base: 10 call Basic.PrintChar(solid base)
    $work: 3
    prepare $pBase: if ($work = 3 or $work = 4) "ja\n" else "nein\n" call Basic.Print(solid base)   // pointer form
}
```
Output: `50`, `10`, `3`, `ja`.

- Value A/B: number, register, variable (any width, loaded correctly), `define`, enum, string (for a pointer target).
- The condition may contain `and`/`or` and flags (`if (F.a and F.b) 49 else 48`).
- **Advantage:** no branch prediction, short. **Disadvantage:** both values are loaded – do not use it when one value is a memory access that may be invalid.

## 10. Heap

Memory at run time straight from the kernel (`mmap`), without libc. Blocks are rounded up to 4096 bytes and filled with 0.

```ibyt
import <Basic.ibyt>

Start{
    heap byte Block[100]              // the pointer is stored in Block; carry = success
    goto_flag not_carry Fehler
    Block[0]: 50
    Block[1]: 7
    $work: Block[0]
    $work +: 1
    prepare $base: $work call Basic.PrintInt(solid base)
    prepare $base: 10 call Basic.PrintChar(solid base)
    $temp: Block                      // fetch the pointer: for heap use $temp (value of the pointer variable), NOT $pTemp
    $work: $pTemp[1]
    prepare $base: $work call Basic.PrintInt(solid base)
    prepare $base: 10 call Basic.PrintChar(solid base)
    free Block[100]                   // same size as in heap; afterwards Block = 0
    ->Fehler
}
```
Output: `51`, `7`.

- **Warning:** For a heap array, `Block` is a pointer variable. `$temp: Block` loads the pointer (correct). `$pTemp: Block` – the notation for fixed arrays – instead loads the address of the pointer variable and then reads garbage (checked: 192 instead of 7), **without a message**.
- Only `byte` heap (`int16/32/64` are rejected). For wider elements use `$pReg` with a width word (4.4).
- Size in `[ ]`: number, define, variable, register or `_`.
- A heap array belongs to its module like a module variable; the name must not be taken already.
- **Warning:** `free Name[n]` with a different size than in `heap` unmaps foreign mappings or leaves memory behind – the compiler does not check this. After `free` the pointer is 0; access then crashes.
- **Warning:** Do not use heap arrays directly in conditions (like all arrays): first `_: Block[0]`, then `compare(_ = 50)`.
- For programs without the keyword: `import <Heap.ibyt>` (`Heap.Alloc`, `Heap.Free`, carry = success).

## 11. Lanes

A declaration turns a register into a series of equally wide **lanes**. This is a small array inside the CPU, without memory access.

| Declaration | Register | Lanes |
|---|---|---|
| `byte $work` | rbx | 8 × 8 bits |
| `int16 $work` | rbx | 4 × 16 bits |
| `int32 $work` | rbx | 2 × 32 bits |
| `byte $xmm10` / `int16` / `int32` / `int64` | xmm10..xmm15 | 16 / 8 / 4 / 2 lanes |

The declaration is a statement, applies **from there on in the source text** until the next declaration or the end of the method, and **does not clear the register**.

```ibyt
import <Basic.ibyt>

Start{
    byte $work                      // 8 byte lanes in rbx
    $work: 0
    $work[0]: 1
    $work[3]: 200
    $work[7]: 255
    $work[3] +: 100                 // arithmetic in the lane: overflow stays in the lane (300 -> 44)
    $index: 3
    $base: $work[$index]            // read a lane (zero-extended); index: number, define, register, _
    prepare $base call Basic.PrintInt(solid base)
    prepare $base: 10 call Basic.PrintChar(solid base)
    prepare $base: $work call Basic.PrintHex(solid base)
    prepare $base: 10 call Basic.PrintChar(solid base)

    int32 $xmm10                    // 4 lanes of 32 bits
    int32 $xmm11
    $xmm10[0]: 5
    $xmm10[1]: 6
    $xmm11[0]: 10
    $xmm11[1]: 20
    $xmm10 +: $xmm11                // all lanes at once (paddd)
    $counter: $xmm10[1]
    prepare $base: $counter call Basic.PrintInt(solid base)
    prepare $base: 10 call Basic.PrintChar(solid base)
}
```
Output: `44`, `0xFF0000002C000001`, `26`.

- **Reading/writing a lane:** number, define, variable (unsigned), register as value. `$work[6]: $work[4]` (lane to lane) works.
- **Arithmetic on one lane** (`$work` only): `+: -: *: <<: >>: ++ --` with number/define/register as operand. **Not** possible: `/:`, `%:`, a variable as operand, a calculation as value (`$work[1]: $base + 3`). Way around: compute in a register, then assign to the lane.
- **Arithmetic on xmm lanes:** `$xmm10[1] +: 4` is **not** possible (message "This calculation is not possible on the lanes of an xmm register"). Allowed are loading/storing a lane, `++ --`, and **whole registers**: `+: -: &: |: ^: min: max: *: /: <<: >>:`, `sqrt:` (float), comparisons `==: !=: >: <: …` (not int64), `round`, `mask`, shuffling `[3 2 1 0]` – operand a number or an xmm register. The tests `xmmall`, `xmmminmax`, `xmmcmp`, `xmmshuf`, `xmmsqrt`, `xmmmask`, `xmmfloat`, `xmmconv` and Iron-69/70 show every form.
- **Warning:** A run-time index is taken **modulo the lane count** (`$work[9]` is lane 1 for byte lanes), without a message. A constant index out of range is an error.
- **Warning:** Values that are too wide are truncated (`$work[0]: 300` gives 44).
- **Warning:** Flags are undefined after a lane access; evaluate a carry beforehand. `r11` and `rcx` are the compiler's helper registers and are lost.
- A lane in a condition (`compare ($work[2] = 5)`) does not work – read it into a register first.
- `$xmm2`..`$xmm15` are not pointers. To park a 64-bit value: `$xmm2: $base`, later `$base: $xmm2`.

## 12. Floating point

### 12.1 Variables
`float32` and `float64` as variables and arrays; initial values as a decimal number with a point.

### 12.2 Arithmetic
Arithmetic runs in xmm registers: load, compute, write back.

```ibyt
import <Basic.ibyt>

float32 A: 2.5
float32 B: 4.0
float32 Out: 0

Start{
    float32 $xmm10
    float32 $xmm11
    $xmm10: A
    $xmm11: B
    $xmm10 *: $xmm11            // 10.0
    $xmm10 +: 1.25              // 11.25
    Out: $xmm10
    $base: Out                  // bit pattern of the float32
    prepare $base call Basic.PrintHex(solid base)
    prepare $base: 10 call Basic.PrintChar(solid base)
}
```
Output: `0x41340000` (11.25 as IEEE-754).

### 12.3 Notes
- **Warning:** A float in an ordinary register is just its **bit pattern**. `$base: Out` does not read a number but 32 bits. For float ↔ integer conversion there is conversion in lane notation (tests `xmmconv`, `f2i`); for printing use `Basic.PrintFl` (text → number: see `Float.ibyt`).
- Integer comparisons (`compare`) on floats are meaningless; float comparisons go through xmm instructions (test `xmmcmp`).
- `signed` is not intended for floats.

## 13. Multicore (`core`)

Only with `ibyt_multicore` at the top of `Main.ibyt`. A `core methode` runs on a second processor core and is started with `core call`. Registers are **not** passed; data travels through module variables, completion through a variable that the caller waits on in a `loop` (pattern from `tests_new/multicore_demo`, run on the test machine with 2 CPUs).

```ibyt-frag
ibyt_multicore
import <Basic.ibyt>
int64 Ready: 0
int64 Result: 0

core methode Auftrag(index, work, counter){
    // … compute …
    Result: $index
    Ready: 1                    // last: completion message
}

Start{
    Ready: 0
    core call Auftrag(index, work, counter)
    // … Main works in parallel …
    _: Ready
    loop (_ = 0){ _: Ready }    // wait
}
```
- **Warning:** Before waiting, really re-read the variable from memory (`_: Ready` inside the loop); otherwise the compiler sees no reason to load again – there is no optimization here, but the pattern remains mandatory.
- **Warning:** Writes to `bit1`/`bit2`/`bit4`/`bit12` are read-modify-write and not atomic. Never write to the same byte from two cores.
- Details, mask and power functions (`Power`): Iron-13, Iron-53, Iron-55 and Ibyt-80 in the project.

## 14. C libraries (`extern`)

`extern "libm.so.6"` at the start of `Main.ibyt` (after the `import`s) links the program dynamically. The function itself is called in an `asm methode` following the C calling convention (`rdi rsi rdx rcx r8 r9`, stack 16-byte aligned, result `rax`/`xmm0`, `call Name wrt ..plt`). Not with `ibyt_bare`/`ibyt_app`. When using libc output, end the program with the C `exit`, otherwise buffered text is lost. Example: `apps/clibhello`, document Iron-66.

## 15. Library – overview

Every module has `library/Name.md` with all public methods, register lists and `prepare` declarations. **Always look there before calling a library method** (or, in the file `Name.ibyt`, at the `methode …` line and the `prepare` above it).

| Module | Purpose |
|---|---|
| Basic | output (`Print`, `PrintChar`, `PrintInt`, `PrintHex`, `Put`), text/number (`AtoI`, `ItoA`), `Random`, `CopyByteMini`, `CompareByteMini`, `HashString` |
| String | 0-terminated strings (length, copy, compare, search, …) |
| Mem | copy/compare/fill memory blocks (also with 0 bytes) |
| Math | integer, bit and float functions |
| Console | terminal: clear, cursor, colours, read a line, key without waiting |
| ConsoleGfx | console games: points, sprites, frame buffer, collision |
| Sys | thin layer over Linux system calls (`Write`, `Exit`, `Open`, `Read`, …) |
| IO, Fs, Args | files, directories, command line |
| Heap, Sort, Time, Timer, Clock, Float | memory, sorting/searching, time, time measurement |
| Net, Dns, Http | networking (Linux only) |
| Sound | tones via `aplay` |
| BasicBare, IOBare, Keyboard, Bios, Disk, Fat, Gfx, Vbe, Memmap, Paging, Acpi, Pci, Usb | only for `ibyt_bare`/`ibyt_app` (section 16) |

Example with `String` (compare texts, copy, length):

```ibyt
import <Basic.ibyt>
import <String.ibyt>

byte Kopie[32]

Start{
    prepare $pBase: Kopie, $pTemp: "ibyt-Text"
    call String.StrCopy(solid base, solid temp, focus counter)     // $counter = length (9)
    prepare $base: $counter call Basic.PrintInt(solid base)
    prepare $base: 10 call Basic.PrintChar(solid base)

    prepare $pBase: Kopie, $pTemp: "ibyt-Text"
    call String.StrEqual(solid base, solid temp, focus counter) goto_flag carry Gleich
    prepare $pBase: "verschieden\n" call Basic.Print(solid base)
    goto Ende
    ->Gleich
    prepare $pBase: "gleich\n" call Basic.Print(solid base)
    ->Ende
}
```
Output: `9`, `gleich`.

**Tip:** The example line is almost always in a comment above the method in `Name.ibyt` and in the document `Name.md` – copy and adapt it.

## 16. Bare metal and ibytBMS apps

`ibyt_bare` produces a boot image `MyProgram.img` (BIOS, no operating system); `ibyt_app` produces a file `MyProgram.app` that ibytBMS starts from a drive. In both modes there are **no syscalls, no `Sys`, no `Basic`** – use `BasicBare` instead (output to VGA text 80×25 and serial port COM1) with the same method names, plus `IOBare`, `Keyboard`, `Disk`, `Fat`, `Gfx`, `Vbe` etc. Library modules protect themselves with `needs ibyt_bare` / `needs not ibyt_bare`; the compiler reports a wrong import.

```ibyt-frag
ibyt_bare                       // or: ibyt_app
import <BasicBare.ibyt>

Start{
    prepare $pBase: "Hello from bare metal\n" call BasicBare.Print(solid base)
    prepare $base: 42 call BasicBare.PrintInt(solid base)
    prepare $base: 10 call BasicBare.PutChar(solid base)
    exit                        // halts the CPU / returns to ibytBMS (app)
}
```
This program was compiled as an image and started in QEMU (`qemu-system-x86_64 -drive format=raw,file=MyProgram.img -display none -serial file:out.txt`); the file contains `Hello from bare metal` and `42`. It is marked `ibyt-frag` because the test run produces an image, not a Linux program.

- Colour: `BasicBare.SetColor` (colour byte in `bl`), in asm `[BasicBare_Color]`. Clear text: `BasicBare.Clear`.
- Packing apps: `ibytpack out.img ibytBMS.img program.app …`; the file name without `.app` is the program name in the ibytBMS shell.
- **Error display (`ibyt_trap`):** With the directive `ibyt_trap` (`ibyt_bare` only) a crash (page fault, divide by 0, invalid instruction, …) shows the exception name, error code, `CR2`, `RIP`, `RFLAGS` and all 16 registers, first on COM1, then on the screen (also from graphics mode); then the machine halts. Look up the `RIP` address in `MyProgram.asm`. Without the directive the image is byte-identical to before. Not with `ibyt_app`. Documentation: Ibyt-126 (German).
- **Watching memory (`Trap.Watch`):** With `ibyt_trap` and `import <Trap.ibyt>` a watchpoint (CPU debug register, costs no run time) halts the machine as soon as the program writes (mode 1) or reads (mode 3) an address; the report shows the guilty instruction (`RIP` is the instruction **after** the access). Four watchpoints at once, size 1/2/4/8 bytes, address divisible by the size:
  `prepare $pBase: Variable, $work: 8, $temp: 1 call Trap.Watch(solid base, solid work, solid temp)` → carry = 1: set. `call Trap.Clear(_)` switches all off.
- Writing an image to a stick: `ibytwriter` (safe, checks the drive and reads back); details in Iron-23, Ibyt-105 and Ibyt-106.
- **Warning:** In bare/app there is no heap `mmap`. Memory is either fixed (arrays in the data section) or managed yourself via paging/memmap.
- **Warning:** Keep programs for `ibyt_app` small; the image fits into a fixed area. The compiler reports overruns.
- QEMU test: `-display none -serial file:out.txt` and then read `out.txt`; for checking the screen use `-monitor` + `screendump`.

## 17. Understanding compiler messages

An error message has the form `Modul` (module), `Line`, `Region` (the source line), `Statement`, `Faulty` (what), `Hint` (remedy), `Where` (place in the compiler, useful for bug reports). **Always read `Faulty` and `Hint` first.** The compiler stops at the first error – after the fix the next one may appear.

| Message (excerpt) | Cause | Remedy |
|---|---|---|
| The register list has a different number of entries than the method declaration. | `call` has a different number of registers than the declaration | look at the declaration, use the same number; use `(=)` |
| … declares a prepare list, but no prepare stands in front of the call | `prepare` missing | `prepare …` directly before `call` |
| This number does not fit into the variable | initial value larger than the type | use a wider type |
| Variables cannot be declared inside a methode | `int32 X` inside a body | put the variable before the methods |
| The variable name seems to be missing | expression with more than one operator | calculate in steps |
| This calculation is not possible on the lanes of an xmm register | xmm lane with `+: number` | compute in a register (section 11) |
| The mute block '/#' needs a method … | `/# #/` in the middle of code | only in front of a whole method |
| … carries a different label than … | register-label contradiction (BUG-002 possible) | align/remove the label |
| … has no effect in this statement (width word) | `int32 $pBase: Feld` | drop the width word |
| The number of prepare values does not match … (Statement: `Name($base, $work, $temp) - 2 of 3 given`) | `prepare` does not name every register of the declaration | name every declared register; one without a load value only by name (`$temp`) |

**Warnings** (`Debug/Warnings.txt`, only with the directives `ibyt_regcheck` / `ibyt_labelcheck`, and for unused variables `Debug/Unused.txt`): goal 0. Typical findings: missing register label after `->Label`, register in the list without use (finding C/D), `solid` but modified (finding B), used but not listed (finding A).

## 18. Trap list (everything that goes wrong without a message)

| # | Trap | Correct |
|---|---|---|
| 1 | (fixed 10 Nov 2026) `$work: 0 - $work` and `$a - $work` (target on the right of a minus) gave a wrong result in older builds (BUG-003) | current compiler: correct; otherwise `$work *: -1` or another target register |
| 2 | `$work: signed Var16` does not extend the sign | `$work: 0 + signed Var16` |
| 3 | `compare($x < 0)` without `signed` is never true | `compare(signed $x < 0)` |
| 4 | `$pTemp: HeapArray` reads garbage | `$temp: HeapArray` |
| 5 | pointer access to an `int32` array reads bytes | width word `int32 $pTemp[i]` |
| 6 | `$base: $pBase[0]` overwrites the pointer (compiler rejects it) | another target register |
| 7 | register value gone after `call` | save in a variable/xmm, or check `solid` in the list |
| 8 | (fixed 10 Nov 2026) `cmp`/`compare` with 0x80000000..0xFFFFFFFF in ibyt code (BUG-001) | current compiler: correct; in older builds load into a register and compare registers |
| 9 | run-time lane index is taken modulo | limit the index yourself |
| 10 | storing 300 into a `byte` truncates to 44 | check beforehand |
| 11 | narrow variable (`int16`) negative printed as 65531 | first `0 + signed Var` into the 64-bit register |
| 12 | `free` with the wrong size | exactly the size of `heap` |
| 13 | duplicate label in a method | unique names |
| 14 | carry after `call` destroyed by an intervening statement | `goto_flag` directly behind `call` |
| 15 | asm method with a wrong register list | check the list, `solid` only with `push`/`pop` |
| 16 | `loop` condition does not change in the body | change the counter in the body |
| 17 | `already` (old) | `prepare $reg: value` |
| 18 | stale warnings file (not rewritten at 0 warnings) | delete the file before the run |
| 19 | `int32` variable or array element with a negative value is read as a large positive number (4294967206 instead of -90, N-008) | `0 + signed Var`; for arrays/pointers `$work <<: 32` and `signed $work >>: 32` |
| 20 | negative or too large array index reads/writes foreign memory (N-009) | limit the index; bare metal: `ibyt_trap` and `Trap.Watch` show the culprit |

## 19. Recipes

### 19.1 Convert a number to text and print it
```ibyt
import <Basic.ibyt>

byte Puffer[24]

Start{
    prepare $pBase: Puffer, $value: -45
    call Basic.ItoA(_, solid base, solid value)         // _ = length
    prepare $pBase: Puffer call Basic.Print(solid base)
    prepare $base: 10 call Basic.PrintChar(solid base)
}
```
Output: `-45`.

### 19.2 Convert text to a number
```ibyt
import <Basic.ibyt>

Start{
    prepare $pBase: "12_345"
    call Basic.AtoI(_, solid base, focus work)         // result in $work, the underscore is skipped
    prepare $base: $work call Basic.PrintInt(solid base)
    prepare $base: 10 call Basic.PrintChar(solid base)
}
```
Output: `12345`.

### 19.3 Sum an array
```ibyt
import <Basic.ibyt>

int32 Tab[]: {5, 6, 7, 8}
define N: 4

Start{
    $pTemp: Tab
    $counter: 0
    $work: 0
    loop ($counter < N){
        $index: int32 $pTemp[$counter]       // read an element (4 bytes)
        $work +: $index
        $counter++
    }
    prepare $base: $work call Basic.PrintInt(solid base)
    prepare $base: 10 call Basic.PrintChar(solid base)
}
```
Output: `26`.

### 19.4 Method with a success flag (carry) and an error exit
```ibyt
import <Basic.ibyt>
import <Sys.ibyt>

prepare $base@Number
private methode Pruefe(_, solid base){
    compare($base > 100) goto_true Zugross
    set_carry
    return
    ->Zugross
    unset_carry
}

Start{
    prepare $base: 42
    call Pruefe(_, solid base) goto_flag not_carry Fehler
    prepare $pBase: "ok\n" call Basic.Print(solid base)
    prepare $base: 0 call Sys.Exit(solid base)
    ->Fehler
    prepare $pBase: "zu gross\n" call Basic.Print(solid base)
    prepare $base: 1 call Sys.Exit(solid base)
}
```
Output: `ok`, exit code 0.

## 20. Working method for an AI (checklist)

1. Cut the task into small methods; give each method its `prepare` (inputs) and register list first.
2. Variables and defines at the top; texts as strings directly in `prepare`.
3. First print intermediate values with `Basic.PrintInt`/`PrintChar`, then simplify the result.
4. Switch on `ibyt_regcheck` and `ibyt_labelcheck`; read warnings, do not ignore them.
5. Compile and run after every step; on a message read `Faulty` + `Hint`.
6. Library method unknown? Read `library/Name.md`, do not guess.
7. Write compiler oddities (silent wrong results) into the bug list (`Ibyt-120c`) – with a minimal example.

## 21. Further documents in the project

`library/*.md` (all modules), `Ibyt-79`/`113` (register labels), `Ibyt-116`/`118`/`119` (`prepare`), `Ibyt-77` (pointer width), `Iron-08/09` (flags, bitpack), `Iron-11` (value form), `Iron-18/19/69/70` (lanes, SIMD), `Iron-27/29/30` (bit operators, signed), `Iron-13/53/55` (multicore), `Iron-66` (extern), `Ibyt-96` (warnings), `Ibyt-120`/`120b`/`120c` (compiler bugs and their fix status), `Ibyt-104`/`101` (bare-metal library), `Ibyt-126` (`ibyt_trap`, watchpoint).

Note: the documents named above are written in German.
