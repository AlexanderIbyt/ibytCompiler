# ibyt Library Reference (Version 1)

**Status:** the library is frozen as it is for Version 1. Bugs found are noted in the bug list; extensions come after Version 1.
Every module has a source file `library/Name.ibyt`; this reference is the English counterpart of the German per-module pages `library/Name.md`.

## How to read this reference

- Import a module with `import <Name.ibyt>`, call a method with `call Name.Method(...)`.
- **Register map:** `_` = rax, `base`/`$pBase` = r14, `temp`/`$pTemp` = r15, `work` = rbx, `index` = r13, `counter` = r12, `slot` = r10, `value`/`$value` = r8, `unit` = r9. `rcx`, `r11`, `rdx`, `rsi`, `rdi` are hidden scratch registers that library methods may clobber.
- **Parameters:** `prepare $base: x, $work: y call Mod.Method(solid base, solid work)` loads registers before the call. `solid` = value is passed in and kept, `focus` = register carries the result back. A method that declares `prepare ...@Name` needs a `prepare` before every call; no calculations inside a `prepare`.
- **Carry convention:** Carry = success / equal / found for most methods. `goto_flag carry Label` and `goto_flag not_carry Label` test it.
- **Platforms:**
  - *Linux* (default): modules over system calls, no libc.
  - *ibyt_bare*: the program is the operating system (boot image, BIOS/VESA, no system calls). Modules for it say "only with ibyt_bare".
  - *ibyt_app*: an application under ibytBMS (the BareMetal shell). Modules marked "ibyt_bare and ibyt_app" work in both.
- Arrays are passed as pointers: `prepare $pBase: Array` (not `$base: Array`, which loads the content).
- Where a source comment is missing the entry says so; behaviour is then only defined by the source.

## Module overview

| Group | Modules |
|---|---|
| Basics | Basic, BasicBare, Ascii, Args, Mem, String, Math, Float, Sort, Time, Timer |
| Linux system | Sys, Fs, IO, Heap, Build, Sound |
| Network (Linux) | Net, Dns, Http |
| BareMetal hardware | Bios, Memmap, Paging, Acpi, Pci, Disk, Fat, Usb, Keyboard, IOBare, Trap |
| BareMetal graphics and games | Vbe, Gfx, GpuI915, Clock, Game, Play, World, Vulkan (Linux), Console, ConsoleGfx |

---

# Acpi

Find and read the ACPI tables of the BIOS: number of processor cores (only with ibyt_bare and ibyt_app).

```
import <Acpi.ibyt>
```

The BIOS leaves description tables in memory (ACPI). The MADT ("APIC") lists all processor cores; CPUID only knows the current one.
`Find` searches the root pointer (RSDP, text `RSD PTR `) in the BIOS data area (EBDA) and in 0xE0000–0xFFFFF. `Table` walks the XSDT (ACPI 2.0+) or RSDT. `CpuCount` reads the MADT and counts enabled cores (Local APIC and x2APIC).
Tables often sit in high RAM (e.g. 3.9 GiB). ibytBMS maps only the first GiB, so call `Paging.MapAll` first. Acpi checks every pointer against the limit at 0x4C18 and reads nothing that is not mapped (result 0). Read only. Not yet tested on real hardware.

| Method | Registers | Effect |
|---|---|---|
| `Acpi.Find(focus counter)` | → `$counter` | Address of the RSDP, 0 if none. Clobbers rax, rcx, rdx, rsi, r11, r12. |
| `Acpi.Table(solid base, solid value, solid unit, focus counter)` | `$base` = signature (4 chars as number, e.g. 0x43495041 for "APIC") → `$counter` | Address of the table, 0 if missing or not mapped. `$base` is kept. |
| `Acpi.CpuCount(solid base, focus counter)` | → `$counter` | Number of enabled cores per MADT; 0 if no MADT, unreachable or checksum wrong. |

---

# Args

Read the command line (Linux).

```
call Args.Load(_, base, temp, work, index, counter, slot)  goto_flag not_carry Error
prepare $base: 1 call Args.Get(_, base)       // $base = pointer to argument 1 (0 = missing)
```

| Method | Effect |
|---|---|
| `Args.Load(_, base, temp, work, index, counter, slot)` | Reads and splits the command line. Carry = 1: ok. `Args.Count` = number of arguments (argument 0 is the program name), at most 128; more are ignored. |
| `Args.Get(_, base)` | `$base` = index → `$base` = pointer to the argument (0 if there is none). |

---

# Ascii

Standard ASCII characters 0–127 as defines (no methods). Import it instead of building your own constants, e.g. `prepare $base: NEWLINE call IO.AddBufChar()`.
Deliberately `define`s, not an enum: ASCII codes are fixed historical numbers. Only 7-bit ASCII; no umlauts or extensions.

---

# Basic

Small helper methods (Linux). Basic has no variables; all values pass through registers. Carry = success / equal / found.

```
import <Basic.ibyt>
public byte Num[24]
Start{
    $pBase: Num
    $value: -45
    call Basic.ItoA(_, solid base, solid value)    // Num = "-45", _ = 3
    prepare $pBase: Num call Basic.Print()
    prepare $base: 10 call Basic.PrintChar()       // newline
}
```

**Output**

| Method | Effect |
|---|---|
| `Out` | `r11` = pointer to a 0-terminated string, written to stdout without control-character translation. |
| `Put` | `r11` = pointer, `rcx` = length. Writes exactly that many bytes (no search for 0). E.g. `prepare "Hello, World!\n", 14 call Basic.Put()`. |
| `OutLine` | Like `Out`, then a newline. |
| `Print` | `$pBase` = 0-terminated string. Escapes (`\n \t \r \e \a \\ \xHH`) are converted by the compiler when it translates the string; Print outputs the bytes unchanged. |
| `PrintChar` | `$base` = character (low byte). r14 is kept; clobbers rax, rcx, rdx, rsi, rdi, r11. |
| `PrintInt` | Prints `$base` as signed decimal (no source comment). |
| `PrintHex` | Prints `$base` as hex with prefix `0x`, upper case, no leading zeros (0 gives `0x0`). `prepare $base: 31500` → `0x7B0C`. |
| `PrintHexFix` | Like PrintHex with fixed digit count `$work` (1..16), zero padded, too-large values cut at the front. `$base: 31500, $work: 8` → `0x00007B0C`. |
| `PrintFl(_, base)`, `PrintFlSigned(_, base)` | Print a float; `r11` = pointer (no source comment). |

**Text and bytes**

| Method | Effect |
|---|---|
| `CopyByteMini(base, solid temp, solid work)` | Copy: `r14` = destination, `r15` = source, `rbx` = length. |
| `CompareByteMini(solid base, solid temp, solid work)` | Compare `$pBase` and `$pTemp` for `rbx` bytes. Carry = equal. |
| `GetByteRegion(_, base, solid temp, focus work, focus counter)` | Copy from `$pTemp` to `$pBase` until character `$work`, 0 or the maximum in `r11`; `$counter` = count. |
| `GetByteRegionMulti(_, base, solid temp, solid work, solid value, focus counter)` | Multi-character variant of GetByteRegion; `rcx` = maximum (no source comment). |
| `GetByteRegionX(focus _, solid base, solid temp, solid work, focus counter, value, solid unit, xmm10, xmm11, xmm12)` | Like GetByteRegion (`pBase` target, `pTemp` source, `work` character, `unit` limit, `counter` = count) but 16 bytes per step with xmm. May read up to 15 bytes beyond the source end, so size the source generously. |
| `CopyByteRegionCount(solid base, solid temp, solid value, solid work, focus counter, focus _)` | Copy a block until a stop character and count a given character on the way. `base` target, `temp` source, `value` character to count, `work` maximum total length. `counter` = bytes written, `_` = number of characters found. |
| `FillByte(solid base, solid work, solid value, solid _)` | Fill memory with a byte (`rep stosb`): `$pBase` target, `$work` count, `$value` fill (low byte). All registers are kept; direction flag forward. |

**Numbers and text**

| Method | Effect |
|---|---|
| `AtoI(_, solid base, focus work)` | Text → unsigned number. Formats `123`, `3_000_000`, `0xDEAD_BEEF`, `0b1010_0101`. Underscore is a separator; stops at the first invalid character. `$pBase` = text, result in `$work`. |
| `ItoA(_, solid base, solid value)` | Signed 64-bit number → decimal text with terminating 0. `$value` = number, `$pBase` = buffer (at least 21 bytes), `_` = length without 0. base and value are kept; -9223372036854775808 works. |
| `IsDigit(solid base)` | Is `$base` a digit? Carry = yes. |

**Misc**

| Method | Effect |
|---|---|
| `Random(solid base, solid temp, focus counter)` | Random number, `$base` = MIN, `$temp` = MAX → `$counter`. |
| `GetCoreID(focus base)` | Returns the CPU core the program runs on in `$base`. |
| `HashString` | Fast hash `h = h*31 + byte`. In: `$pBase` = 0-terminated text, `$value` = seed. Out: `$value` = hash (64 bit). Clobbers rax, r11, r8. |
| `HashString_Inline` | Inline variant: `inline Basic.HashString_Inline()`. |
| `HashStringMini` | Smaller hash: `$pBase` → result (r14 in). |
| `HashStringMini_Inline` | Inline variant; `r14` = name, result in `rbx`. Clobbers rax, rbx, r8, r11. |
| `HashStringHW` | Hardware CRC32 hash. `$base` = pointer, `$work` = length → rax. |

---

# BasicBare

Like Basic, but for ibyt_bare (no operating system, no syscalls). All output goes to the screen (VGA text 80x25 at 0xB8000) **and** to serial port COM1 (0x3F8, 115200 8N1).
Same method names as Basic: `Out, OutLine, Print, PrintChar, PrintInt, PrintHex, PrintHexFix, PrintFl, PrintFlSigned, CopyByteMini, GetByteRegion, GetByteRegionMulti, HashString*, IsDigit, AtoI, CompareByteMini, CopyByteRegionCount, Random, GetCoreID, FillByte, ItoA` behave as described under Basic. New:

| Method | Effect |
|---|---|
| `PutChar` | `r14` = character; writes to screen and COM1. r14 kept; clobbers rax, rcx, rdx, rsi, rdi, r11. Control codes: 10 newline, 13, 9 tab, 8 backspace (cursor back one cell and erase); 7 and 27 are not shown. |
| `WriteBuf` | `rsi` = pointer, `rdx` = length: outputs the bytes (replaces `write(1, rsi, rdx)`). r14 kept. |
| `SetColor` | `$work` = attribute: foreground in the low nibble, background in the high nibble (`0x1F` = white on blue). |
| `Clear` | Clears the screen, write position top left. |
| `ShowCursor` | Places the blinking hardware cursor at the write position. PutChar does not do this itself (4 port accesses per character would be wasteful): call it before waiting for input. Clobbers rax, rcx, rdx. |

Colour names: `BasicBare.Vga` (Black, Blue, Green, Cyan, Red, Magenta, Brown, LightGray, DarkGray, LightBlue, LightGreen, LightCyan, LightRed, LightMagenta, Yellow, White = 0..15, VGA palette order, not the ANSI order of `Console.Color`).

```
$work: BasicBare.Vga.Yellow        // yellow on black
call BasicBare.SetColor(solid work)
```

---

# Bios

Arbitrary BIOS calls (INT n) from 64-bit mode (only with ibyt_bare and ibyt_app).

The BIOS offers many services (video INT 10h, disks INT 13h, clock INT 1Ah, …) but only in 16-bit mode. Bios switches briefly back to real mode, calls the interrupt and returns. Vbe uses it for the video mode, Disk for disks. The switching code is in `library/BiosThunk.inc` (ibyt_bare: in the boot stage; ibyt_app: the compiler adds it). Registers live in a block you set with `Put` and read with `Get`. Each call switches the CPU twice: it is slow (milliseconds) but irrelevant for settings like the graphics mode.

Register numbers: 0 eax, 1 ebx, 2 ecx, 3 edx, 4 esi, 5 edi, 6 ebp (32 bit each), 7 es, 8 ds (16 bit segments).

```
call Bios.Clear()                              // all registers 0 (call first)
prepare $base: 0, $work: 3 call Bios.Put()     // eax = 3
$base: 0x10  call Bios.Int()                   // text mode 80x25
```

| Method | Effect |
|---|---|
| `Bios.Clear` | All block registers to 0. Clobbers rax, rcx, rdi. |
| `Bios.Put` | `$base` = register number (0..8), `$work` = value. Numbers outside 0..8 are ignored. Clobbers nothing. |
| `Bios.Get` | `$base` = register number → `$counter` = value (outside: 0). Clobbers only r12. |
| `Bios.Int` | `$base` = interrupt number. Calls the BIOS with the block registers and writes the answers back. Carry = 1: the BIOS set its carry flag (usually an error). Clobbers rax, rcx, rdx, rsi, rdi, r11. |
| `Bios.Buffer` | → `$counter` = 0x70000, start of the 64 KiB exchange buffer below 1 MiB (segment 0x7000). |

Pointers the BIOS gets or returns are real-mode addresses segment:offset below 1 MiB. Disk and Vbe use the same buffer. During a call interrupts are off (except briefly inside the BIOS) and the keyboard is blocked; a pressed key stays in the controller.

---

# Build

Starts nasm and ld automatically (used by the compiler; Linux, ibyt_bare, ibyt_app).

Call after the `.asm` file is completely written **and closed** (flush the buffer, close the file):

```
prepare $pBase: <pointer to "name.asm">     // 0-terminated
prepare $pTemp: <pointer to "name">         // 0-terminated program name
call Build.Run()
if_flag carry{ ... }       // program was created
if_flag not_carry{ ... }   // error, detailed message already on stderr
```
Process: read PATH (`/proc/self/environ`) → find nasm and ld → `nasm -f elf64 -o name.o name.asm` → `ld -n -s -o name name.o` → delete `name.o`. With `extern "…"` in the program: `ld -s -o name name.o -dynamic-linker … -L… -l:<library>` (without `-n`). If nasm or ld is missing the message says what is missing and how to install it. The `.asm` file is always kept. All ibyt registers are kept (clobbers rax, rcx, rdx, rsi, rdi, r11). `Build.pLibs` (pointers to the names, 0-terminated) and `Build.LibCount` are filled by the compiler from `extern` lines; count > 0 = link dynamically. Mode 1 = ibyt_bare: `nasm -f bin`, no ld, result `<name>.img`; mode 2 = ibyt_app: same, result `<name>.app`.

| Method | Effect |
|---|---|
| `Build.Run` | Runs nasm/ld as above (no source comment). |
| `Build.Fail` | Ends the compiler immediately with exit code 1 (call when Build.Run reports an error). |

---

# Clock

Time, speaker and random numbers for BareMetal games (only with ibyt_bare and ibyt_app).

- **Time:** the PIT counter (channel 0, 1.193182 MHz) runs 65536 ticks per round. `Ms` reads it and sums the difference to the last read. **`Ms` must be called at least every 50 ms** (in every game loop).
- **Sound:** PC speaker (PIT channel 2, port 0x61). `Tone` queues a tone (15 slots), `Pump` plays the queue. Without a speaker (some laptops) it stays silent and the game keeps running.
- **Random:** xorshift, seed from the TSC.

| Method | Effect |
|---|---|
| `Clock.Init()` | Time to 0, mix the random seed, speaker off. Once at the start. |
| `Clock.Ms(_)` | `_` = milliseconds since Init. |
| `Clock.Rand(solid base, focus counter)` | `$base` = n → `$counter` = number 0 .. n-1 (n = 0 gives 0). Clobbers rax, rcx, rdx, r11. |
| `Clock.Tone(solid base, solid work)` | `$base` = frequency in Hz (0 = pause), `$work` = duration in ms. Queue full → tone is dropped. |
| `Clock.Pump()` | Call every round: ends finished tones, starts the next. |
| `Clock.Silence()` | Speaker off, clear the queue. Call before exit. |

Pitfall: a text pointer (`$pBase: "SCORE "`) is lost when code using `$base` runs in between (drawing methods overwrite registers). Set pointers immediately before the call that needs them.

---

# Console

The standard module for text in the terminal (Linux): clear the screen, set the cursor, colours, read lines, single keys without waiting.

```
import <Console.ibyt>
```
For games with dot graphics and sprites use ConsoleGfx. What both need exists in both (copies with their own state): always call `RawOn` and `RawOff` from the same module.

| Method | Effect |
|---|---|
| `Console.Clear(base)` | Clears the whole screen, cursor top left. |
| `Console.SetCursor(base, solid temp, work, index, slot)` | Sets the cursor (column/row in base/temp; no source comment). |
| `Console.Sleep` | `r14` = milliseconds. |
| `Console.RawOn` | Terminal to "immediate, no echo, no waiting". Carry = 1 ok, 0 (stdin is not a terminal). |
| `Console.RawOff` | Restores the terminal. **Always call at program end.** |
| `Console.GetKey` | Fetches one key, does not wait. Carry = 1 → key in `r14` (`$base`), Carry = 0 → no key. Characters are ASCII; arrows: 128 up, 129 down, 130 right, 131 left. |
| `Console.ReadLine(focus base, focus counter)` | Reads exactly ONE line from stdin (keyboard or pipe); surplus stays in the buffer for the next call. `$pBase` = text (0-terminated, without Enter/CR), `$counter` = length. Carry = line read; no carry = end of input (Ctrl+D) or error. A last line without line end counts. Longer than 255 characters: split in chunks of 255. |
| `Console.CursorOff`, `Console.CursorOn` | Hide/show the cursor. |
| `Console.UpdateSize` | Reads the terminal size into `Columns` and `Rows`. Carry = 0 (no terminal): values stay 80 x 24. |
| `Console.NumberToCharMini(base, counter)` | `rax` = number, `$counter` = length. Turns 100 into the string "100"; `$pBase` = pointer to the string. |
| `Console.SetForeground(solid base)` | Text colour `$base` = 0..255 (e.g. `Color.Red`). |
| `Console.SetBackground(solid base)` | Background colour 0..255. |
| `Console.ResetColor` | Restore the terminal's default colours. |

**Buffered output** (8192 bytes; one syscall instead of hundreds):

| Method | Effect |
|---|---|
| `Console.AddBuf` | `$pBase` = 0-terminated text; r14 kept. When the buffer is full it is written automatically; texts over 8192 bytes work too. |
| `Console.AddBufInt` | Appends `$base` (int64, signed) as decimal. |
| `Console.AddBufChar` | Appends the character in `r14b`. |
| `Console.SetBuf` | Writes the collected text to stdout with one syscall and empties the buffer. |

Rules: all other Console output (Clear, SetCursor, CursorOn/Off, colours) and Sleep, GetKey, ReadLine flush the buffer first, so order is correct and a prompt is visible before ReadLine waits. `Basic.Print`, `Basic.PrintInt` etc. write immediately and appear BEFORE unflushed buffer content: call `Console.SetBuf` first when mixing. Always call `Console.SetBuf` at program end or the remainder is lost. ConsoleGfx has its own state and does not have these methods (yet).

```
prepare $pBase: "Value: " call Console.AddBuf()
prepare $base: $index call Console.AddBufInt()
prepare $base: 10 call Console.AddBufChar()
call Console.SetBuf()
```

---

# ConsoleGfx

Console games: dot graphics (one dot = 2 characters wide), sprites, keyboard without waiting (Linux).

```
import <ConsoleGfx.ibyt>
```
Everyday text work is in Console. What both modules contain (Clear, SetCursor, CursorOn/Off, RawOn/RawOff, GetKey, UpdateSize, Sleep, Color, KEY_*) is a copy here so that a game only needs ConsoleGfx; the copies have separate state, so call `RawOn` and `RawOff` from the same module. `UpdateSize` measures in dots here (Width = columns / 2, Height = rows - 1). Dot coordinates are 0-based. A dot is a cell of 2 spaces in the background colour.

**Sprites:** `SPRITE_MAX` = 32 (numbers 0..31), each up to 10 rows x 30 columns. Numbers from `SPRITE_MAX` up are refused by `BuildSprite`, `DrawSprite`, `ClearSprite`, `MoveSprite`, `PlaceSprite` with Carry = 0.

| Method | Effect |
|---|---|
| `Clear(base)`, `SetCursor(...)`, `Sleep` (`r14` = ms), `RawOn`, `RawOff`, `GetKey`, `CursorOn`, `CursorOff`, `UpdateSize` | As in Console (GetKey: arrows 128 up, 129 down, 130 right, 131 left; RawOff always at the end). |
| `SetPoint(base, solid temp, index, counter, slot)` | `$base` = x, `$temp` = y (dot coordinates). |
| `MovePoint` | `r14` = dx, `r15` = dy (-1/0/+1). Carry = 1 moved, 0 blocked (edge). |
| `ClearPoint` | Clears the current dot. |
| `SetPointColor(solid base)` | Sets the dot colour. |
| `DrawRow(_, base, temp, index, counter, slot, xmm2)` | `$pBase` = row (23 characters, `#` = dot), `$temp` = y relative to OffY. |
| `DrawAdjust(_, solid base, solid temp, solid work)` | Sets OffX/OffY so an object of size `$temp` x `$work` sits at position `$base` (`TOP_LEFT` … `BOTTOM_RIGHT`). Needs UpdateSize. |
| `BuildSprite(_, solid base, solid temp, solid work)` | `$base` = row as text (`.` transparent, `#` = PointColor, `1`-`9`/`a`-`f` = colours 1-15), `$temp` = row number 0..9, `$work` = sprite 0..31. Carry = valid. Row 0 starts a new sprite (= BuildFrame with frame 0). |
| `DrawSprite(_, solid base, solid temp, solid work)` | Draws a sprite without erasing the old one; parts outside are clipped. `$base` = number, `$temp` = x, `$work` = y (may be negative). Carry = valid number. |
| `ClearSprite(_, solid base)` | Erases a drawn sprite. Carry = it was drawn. |
| `MoveSprite(_, solid base, solid temp, solid work)` | Moves a drawn sprite by (`$temp`, `$work`); the whole sprite must stay in the field. Carry = moved. |
| `PlaceSprite(_, solid base, solid temp)` | Puts a sprite at an anchor (`$temp`, e.g. 9 = BOTTOM_CENTER) and draws it. |

**Sprites with up to 5 frames** (`SPRITE_FRAMES` = 5, frames 0..4; frames may differ in size; the *current* frame is drawn, moved and used for collisions):

| Method | Effect |
|---|---|
| `BuildFrame(_, solid base, solid temp, solid work, solid value)` | Like BuildSprite for frame `$value` (0..4) of sprite `$work`. Row 0 starts a new frame. |
| `SetFrame(_, solid base, solid temp)` | Switch sprite `$base` to frame `$temp` (built frames only). A drawn sprite is erased and redrawn in place (one write). |
| `NextFrame(_, solid base)` | Next frame in the cycle (wraps). Cycle = all built frames unless SetCycle says otherwise. |
| `SetCycle(_, solid base, solid temp, solid work)` | Cycle for NextFrame: `$temp` = first frame, `$work` = count (0 = all built). E.g. frame 0 = standing, 1..4 = walking → `SetCycle(id, 1, 4)`. |
| `MoveAnim(_, solid base, solid temp, solid work)` | MoveSprite plus NextFrame on success: one game step = one animation phase. |

**Game helpers**

| Method | Effect |
|---|---|
| `Rand(_, solid base, solid temp)` | Random number from `$base` to `$temp` inclusive (rdrand) in `_`. If `$temp < $base` the result is `$base`. |
| `Plot(_, solid base, solid temp, solid work)` | Sets dot (x = `$base`, y = `$temp`) in colour `$work`; the colour stays the current dot colour. Unlike SetPoint it keeps `$index`, `$counter`, `$slot`. Carry = dot in field. |
| `Erase(_, solid base, solid temp)` | Erases a dot (terminal background). |
| `StatusBegin`, `StatusText(_, solid base)`, `StatusInt(_, solid base)` | The line under the field (row Height + 1). StatusBegin clears it; then append text (0-terminated) and numbers (also negative) as often as you like. Works in shadow and buffer mode and is not written into the frame. |
| `Banner(_, solid base)` | Text white on red, centred horizontally at half height. In shadow mode the shadow becomes invalid: the next Present redraws the picture over the bar. |
| `Fit(_, solid base, solid temp, solid work, solid value)` | UpdateSize + check minimum size (`$base` x `$temp` dots) + clip to maximum size (`$work` x `$value`; 0 = unlimited). Carry = measured and big enough. |

---

# Disk

Read and write sectors, find drives (with ibyt_bare and ibyt_app).

```
import <Disk.ibyt>
```
Reads and writes sectors (LBA) on drives the BIOS knows: hard disks, SSDs, USB sticks. The default is the drive the system booted from; `SetDrive` selects another. `Info` asks for size and sector size. The BIOS can do this only in 16-bit mode, so each call briefly returns to real mode, calls INT 13h and goes back (slow, but it works with any drive the BIOS knows). In an ibyt_app the program brings the switching code itself (`library/AppBios.inc`). Sector 0 is the boot sector. **Write overwrites data without asking; safety prompts are the program's job.** During a call interrupts are off (except briefly in the BIOS); the keyboard is blocked and a pressed key stays in the controller.

```
ibyt_bare
import <BasicBare.ibyt>
import <Disk.ibyt>
byte Buf[512]
Start{
    $base: 0                       // sector 0
    $work: 1                       // one sector
    $pTemp: Buf
    call Disk.Read(_, solid base, solid temp, solid work, focus counter)
    goto_flag not_carry Failed
    ...
}
```

| Method | Effect |
|---|---|
| `Disk.Read(_, solid base, solid temp, solid work, focus counter)` | Reads `$work` sectors from sector `$base` (LBA) to `$pTemp`; target must be below 1 GiB. Carry = 1: read, `$counter` = 0. Carry = 0: error, `$counter` = BIOS error code (0x01 invalid call, 0x04 sector not found, 0xAA drive not ready). Internally reads in chunks of 64 sectors through a buffer at 0x70000. Clobbers rax, rcx, rdx, rsi, rdi, r11. |
| `Disk.Write(...)` | Writes `$work` sectors from `$pTemp` starting at `$base` to the drive set with SetDrive. Otherwise like Read. Carry = 0: error (0x03 write-protected, 0x04 sector not found, 0xAA not ready). |
| `Disk.SetDrive` | `$base` = BIOS drive number (0x00 floppy, 0x80 first disk, 0x81 second …). Read/Write use it afterwards. |
| `Disk.Redirect` | `$base` = BIOS drive (0x80..0x8F), `$work` = USB drive (0xE0..0xE3) or 0: Read, Write and Info then use the USB drive for that BIOS drive. Needed when the system runs from a USB stick: after `Usb.Init` the driver owns the controller and the BIOS can no longer read the stick. 0 removes the redirect. |
| `Disk.BootDrive` | → `$counter` = number of the drive ibytBMS booted from (stored at 0x4C10). |
| `Disk.Info` | `$base` = drive number → Carry = 1: `$counter` = number of sectors, `$value` = bytes per sector. Carry = 0: the BIOS does not know this drive (INT 13h AH=48h). |
| `Disk.Boot` | `$base` = BIOS drive → starts that drive's boot sector like a boot manager (sector 0 to 0x7C00, `dl` = drive, jump in real mode). On success it does NOT return. Carry = 0: nothing started, `$counter` = BIOS error or 0x100 = sector 0 has no 0x55AA signature. Clobbers all registers. |

Tip: prefer a few large reads to many small ones (`$work` may be any number of sectors; chunks of 64 internally). The BIOS call lives in `BootBare.inc`, so it is part of every ibyt_bare image. *(The older German page `Disk.md` still says "no writing / only boot drive" in its notes; that is outdated, Write and SetDrive exist.)*

**Lines, rectangles, buffering, shadow, collisions** (present in the source, missing from the German page `ConsoleGfx.md`; summarised from the source comments):

| Method | Effect |
|---|---|
| `Line(_, solid base, solid temp, solid work, solid value)` | Line from (`$base`, `$temp`) to (`$work`, `$value`) in the colour of SetPointColor, clipped at the edge. |
| `Rect(...)`, `FillRect(_, solid base, solid temp, solid work, solid value)` | `$base` = x, `$temp` = y, `$work` = width, `$value` = height. Rect draws only the border, FillRect fills. |
| `BufferOn`, `Present`, `BufferOff` | With BufferOn all drawing calls (Clear, SetCursor, SetPoint, MovePoint, ClearPoint, sprites, CursorOn/Off) collect their output in `OutBuf` (`OUT_MAX` bytes); `Present` writes everything with one call: no flicker, one syscall per frame instead of one per dot. Without BufferOn (default) output is immediate. Sleep and RawOff write a full buffer first. Do not forget Present (or BufferOff) at program end. A full buffer is written before appending. |
| `TrackOn`, `TrackOff` | Keep a frame of the field (output continues normally); needed by `GetPoint`. |
| `ShadowOn`, `ShadowOff` | Shadow buffer: from now on drawing goes only into the frame, `Present` outputs only the changes. ShadowOff returns to immediate writing (changes are written first); tracking stays on. |
| `GetPoint(_, solid base, solid temp)` | Colour of dot (`$base` = x, `$temp` = y) in `_`. Carry = dot set (no carry: empty/outside). Needs TrackOn or ShadowOn. |
| `Collide(_, solid base, solid temp)` | Contact between sprite A (`$base`) and B (`$temp`). Carry = contact. On overlap the side with the smallest penetration counts; corners set two bits. `HitSprite` = number of the hit sprite (for CollideAny the first one, -1 = none). Only drawn sprites (DrawSprite) are compared. |
| `CollideAny(_, solid base)` | Sprite A against all others. Carry = contact. |
| `CollideWall(_, solid base)` | Sprite A against the field edge. Carry = contact. |

---

---

# Dns

Resolve names: "example.org" → IP address (Linux only, no libc, over Net).

```
Dns.Resolve(_, solid base, solid temp, solid work, focus counter)
```
`$base` = name (0-terminated), `$temp` = Addr buffer (32 bytes, see Net), `$work` = wanted family: 0 = any, 4 = IPv4 only, 6 = IPv6 only.
Carry = 1: address in the Addr buffer (port 0), `$counter` = family (2 or 10). Carry = 0: `$counter` = 1 not found, 2 no name server answered (timeout / unreachable), 3 invalid name, 4 name server error (SERVFAIL, REFUSED …).

Order: an IP address as text is only converted (no network); then `/etc/hosts`; then the name servers from `/etc/resolv.conf` (up to 3, without entry 127.0.0.1) by UDP, by TCP if the answer is truncated (TC). "localhost" works without a hosts file. With family 0 IPv4 (A) is tried first, then IPv6 (AAAA), so a machine without IPv6 does not hang on an IPv6 address. Answers are checked: request id, question, and only records that belong to the name or the CNAME chain count. Single-label names ("computer") are not extended by search domains. A trailing dot is allowed.

| Method | Effect |
|---|---|
| `Dns.Resolve` | As above. |
| `Dns.SetFiles(_, solid base, solid temp)` | Use other files instead of `/etc/resolv.conf` (`$base`) and `/etc/hosts` (`$temp`), e.g. for tests (paths up to 127 characters). |
| `Dns.SetServer(_, solid base)` | Fixed name server: `$base` = Addr buffer with family and port (usually 53) instead of resolv.conf; 0 removes it. |

`Dns.Timeout` (ms, default 2000) and `Dns.Attempts` (tries per server, default 2) control the waiting.

---

# Fat

Read files from FAT drives (FAT12, FAT16, FAT32; with ibyt_bare and ibyt_app). **Read only; nothing is written.**

```
import <Disk.ibyt>
import <Fat.ibyt>        // libraries do not import each other
```
Disk reads sectors (LBA, 512 bytes). Fat first finds partitions (sector 0 as boot sector without partition table = "superfloppy", MBR with four entries, GPT behind the protective MBR), recognises FAT12/16/32, NTFS and exFAT from the boot sector and mounts a FAT partition. Then directories can be walked and files read in sequence. Exactly one partition is mounted and one file or directory open at a time. `Fat` calls `Disk.SetDrive` itself.

| Method | Effect |
|---|---|
| `Fat.Scan` | `$base` = BIOS drive → finds partitions. Carry = 1: `$counter` = number of partitions (0 = none, also no single boot sector). Carry = 0: sector 0 unreadable, `$counter` = BIOS error. Unmounts a mounted partition. |
| `Fat.Part` | `$base` = number (from 1) → Carry = 1: `$counter` = start sector, `$value` = size in sectors, `$unit` = kind (1 FAT12, 2 FAT16, 3 FAT32, 4 NTFS, 5 exFAT, 6 other). Carry = 0: no such number. |
| `Fat.Mount` | `$base` = BIOS drive, `$work` = partition (0 = first FAT partition, else number from Scan from 1). Carry = 1 ok; Carry = 0: `$counter` = error. |
| `Fat.Unmount` | Forgets the mounted partition and the open file. |
| `Fat.BiosError` | → `$counter` = BIOS error code of the last failed read. |
| `Fat.Info` | → Carry = 1: `$counter` = 12, 16 or 32, `$value` = bytes per cluster, `$unit` = number of clusters. Carry = 0: nothing mounted. |
| `Fat.Label` | → `$pBase` = volume label from the boot sector (0-terminated, at most 11 characters, may be empty). |
| `Fat.Free` | → Carry = 1: `$counter` = free clusters. Reads the whole FAT (a 32 GB stick: about 8000 sectors, some seconds). Carry = 0: error 8 (nothing mounted) or 1. |
| `Fat.DirOpen` | `$pBase` = directory path ("/" or "" = root) → Carry = 1 ready for DirNext. Carry = 0: `$counter` = error (1, 2, 3, 8). |
| `Fat.DirNext` | → Carry = 1: next entry: `$counter` = size in bytes, `$value` = first cluster, `$unit` = attributes (bit 4 directory, bit 0 read-only, 1 hidden, 2 system); the name is at `Fat.Name`. Carry = 0: end (`$counter` = 0), read error (`$counter` = 1) or nothing open (8). `.` and `..` are skipped. |
| `Fat.Name` | → `$pBase` = name of the last DirNext entry (or end of the path of Open), 0-terminated. |
| `Fat.Stamp` | → `$counter` = FAT date (bits 0-4 day, 5-8 month, 9-15 year since 1980), `$value` = FAT time (bits 0-4 seconds/2, 5-10 minute, 11-15 hour) of the last DirNext entry. |
| `Fat.Open` | `$pBase` = file path → Carry = 1: open, `$counter` = size in bytes, read position 0. Carry = 0: error (1, 2, 3 = it is a directory, 8). |
| `Fat.Read` | `$pTemp` = target (below 1 GiB), `$work` = number of bytes → reads from the current position. Carry = 1: `$counter` = bytes read (fewer than asked only at end of file, 0 = end). Carry = 0: error (1 read error, 8 no file open, 9 chain damaged); what was read before is in the buffer. `$pTemp`, `$work` unchanged. |
| `Fat.Seek` | `$base` = new position (clamped to the size) → `$counter` = new position. Carry = 0: no file open (8). |
| `Fat.Size`, `Fat.Pos` | → `$counter` = size / current position of the open file (0 without open file). |

Errors: 1 read error, 2 not found (path) or no FAT partition, 3 wrong kind (file instead of directory or vice versa), 4 no such partition number, 5 this partition is not FAT, 6 NTFS (unsupported), 7 exFAT (unsupported), 8 nothing mounted / no file open, 9 cluster chain damaged.

Paths: separator `/` or `\`, case-insensitive, long file names (Unicode is mapped to ASCII and the German umlauts of code page CP437, otherwise `?`). `.` means "here" in paths; `..` is not understood. The short name (`PROGRA~1`) cannot be found when a long name exists. Only 512-byte sectors; extended partitions (logical drives in MBR) are not searched; buffers must be below 1 GiB. Each access goes through the BIOS (two mode switches); Fat reads the contiguous sectors of a cluster in one call, so large `$work` values are much faster. Tested in QEMU with FAT12/16/32, MBR and GPT; not yet on real hardware.

```
$base: 0x81  $work: 0  call Fat.Mount()   goto_flag not_carry Failed
$pBase: "/apps"  call Fat.DirOpen()
->Next
    call Fat.DirNext()  goto_flag not_carry Done
    call Fat.Name()  call BasicBare.Print()
    goto Next↑
```

---

# Float

Floating-point numbers: check and normalise text.

| Method | Effect |
|---|---|
| `Float.Normalize(solid base)` | Checks a number text and appends ".0" if there is no point. Carry = valid number. (No source comment beyond that.) |

---

# Fs

Check, delete, rename files and directories (Linux only; builds on Sys, which must be imported **before** Fs).

Conventions as in Sys: `$base` = path (0-terminated), for two paths `$temp` is the second. Result: Carry = 1 yes/ok. Carry = 0 no/error, `$counter` = error number (2 = does not exist, 13 = no permission). Paths stay unchanged (`$base`, `$temp` are solid).

| Method | Effect |
|---|---|
| `Fs.Exists(_, solid base, focus counter)` | Does the path (file or directory) exist? Carry = 1 yes. |
| `Fs.Size(_, solid base, temp, focus counter)` | Size of the file in bytes in `$counter` (for directories the entry size, usually 4096). |
| `Fs.IsDir(_, solid base, temp, work, focus counter)` | Carry = 1: directory. Carry = 0 and `$counter` = 0: exists but is not a directory; `$counter` > 0: error number. |
| `Fs.IsFile(_, solid base, temp, work, focus counter)` | Carry = 1: ordinary file. Otherwise like IsDir. |
| `Fs.Delete(_, solid base, focus counter)` | Deletes a file (not a directory). |
| `Fs.MakeDir(_, solid base, focus counter)` | Creates a directory (mode 0755). If it exists: Carry = 0, `$counter` = 17. |
| `Fs.RemoveDir(_, solid base, focus counter)` | Deletes an empty directory. |
| `Fs.Rename(_, solid base, solid temp, focus counter)` | Renames `$base` to `$temp` (or moves within the same file system). An existing `$temp` is replaced. |

---

# Gfx

Drawing in graphics mode: pixels, rectangles, lines, circles, text, sprites (only with ibyt_bare and ibyt_app; 32 bits per pixel).

```
import <Gfx.ibyt>
```
A program switches to graphics mode itself (ibytBMS stays in text mode). A pixel is a 32-bit value in video memory. `Open` finds a mode (width x height x 32) via Vbe, switches it on and uses `Paging.MapAll` so the frame buffer (usually above 1 GiB) is reachable. Drawing goes straight into the frame buffer, or into a back buffer (see below). The 8x16 font comes from the BIOS (`Vbe.Font`). Everything is clipped at the screen edge: coordinates outside do no harm. Coordinates are signed (top left = 0, 0). Text is drawn on a transparent background (only the letter pixels are set) unless `TextBack` is used. 8 or 16 bits per pixel are not supported. Width, height, frame and pitch come from Vbe. Methods other than Open, Close and Clear change only rax, rcx, rdx, rsi, rdi, r11.

```
prepare $base: 1024, $work: 768, $temp: 0x800000 call Gfx.Open()   // Carry = 1: graphics mode on
prepare $base: 0xFFD000 call Gfx.Color()
prepare $base: 10, $work: 10, $pTemp: "Hello" call Gfx.Text()
...
call Gfx.Close()                                                  // before program end!
```
`$temp` of Open/Init/OpenBest = space for page tables (4096-aligned, 4096 bytes free per GiB), see `Paging.MapAll`; not used if the program already called `Paging.MapAll`.

**Mode**

| Method | Effect |
|---|---|
| `Open` | `$base` = width, `$work` = height, `$temp` = page-table space → graphics mode on (colour white). Carry = 1 done; Carry = 0 nothing changed or back in text mode. |
| `OpenBest(base, temp, work, counter, value, unit)` | Tries 1024x768, then 800x600, then 640x480 (each 32 bit). `$temp` = page-table space. Carry = 1: mode on (size via `Vbe.Width`/`Vbe.Height`). Carry = 0: no mode. |
| `Init` | Takes over the mode already switched on with Vbe (32 bit). `$base` = page-table space. Carry = 1 ready; 0 no 32-bit mode on or frame buffer unreachable. |
| `Close` | Back to 80x25 text mode; screen is cleared. |

**Colour**

| Method | Effect |
|---|---|
| `Color` | `$base` = 0xRRGGBB → current drawing colour. |
| `Rgb` | `$base` = 0xRRGGBB → `$counter` = pixel value for this mode (does not set the colour). |
| `ColorRaw` | `$base` = finished pixel value → current colour. |
| `Key`, `KeyOff` | `Key`: `$base` = 0xRRGGBB transparency colour for Blit (pixels of this colour are not drawn). `KeyOff`: no transparency. |

**Shapes**

| Method | Effect |
|---|---|
| `Pixel` | `$base` = x, `$work` = y. |
| `GetPixel` | `$base` = x, `$work` = y → `$counter` = pixel value (0 outside). |
| `Fill` | `$base` = x, `$work` = y, `$temp` = width, `$value` = height → filled rectangle. |
| `Rect` | Same arguments → 1-pixel frame. |
| `Clear` | Fills the whole screen with the current colour. |
| `Line` | `$base` = x0, `$work` = y0, `$temp` = x1, `$value` = y1 (Bresenham). |
| `Circle` | `$base` = centre x, `$work` = y, `$temp` = radius → circle line (midpoint). |
| `Disc` | Like Circle, filled. |
| `TriFill` | `$base` = x0, `$work` = y0, `$temp` = x1, `$value` = y1, `$unit` = x2, `$counter` = y2 → filled triangle. |

**Text**

| Method | Effect |
|---|---|
| `Char` | `$base` = x, `$work` = y, `$value` = character (0..255) → one 8x16 character. |
| `Text` | `$base` = x, `$work` = y, `$pTemp` = 0-terminated text; 8 px per character, 16 px per line; character 10 starts a new line at x. |
| `Number` | `$base` = x, `$work` = y, `$value` = signed number → decimal text, like Text. |
| `TextScale` | `$base` = magnification 1..16 (Char, Text and Number draw each font pixel as a square). |
| `TextBack`, `TextBackOff` | `TextBack`: `$base` = 0xRRGGBB background colour of characters. `TextBackOff`: transparent again. |

**Images**

| Method | Effect |
|---|---|
| `Blit` | `$base` = x, `$work` = y, `$temp` = image (32 bit per pixel as 0x00RRGGBB, row by row), `$value` = width, `$unit` = height → image at (x, y), clipped; pixels of the Key colour stay transparent. |
| `SrcWidth` | `$base` = pixels per row of the image file for Blit (0 = width of the cut-out). For cut-outs from a sprite sheet. |

**Back buffer** (no flicker, no slow reads from video memory)

| Method | Effect |
|---|---|
| `BackSize` | → `$counter` = bytes a back buffer needs (width * height * 4). |
| `BackOn` | `$base` = address of a free buffer of BackSize bytes in mapped memory. From now on all methods draw there; the screen changes only with `Present`. Carry = 0: no graphics mode open. |
| `Present` | Copies the back buffer to the screen. Carry = 0 if no back buffer is on. |
| `BackOff` | Draw directly on the screen again. |

---

# GpuI915 — Intel graphics (i915) through the kernel

Linux only, Intel GPUs with the `i915` driver (designed for Haswell, Gen 7.5). No C, no libc, no Mesa: the library speaks the kernel's ioctl interface (`/dev/dri/renderD128`) through `Sys`. Status (source): `Open` … `Store`, the batch-building kit, the blitter and `Compute` run on hardware (i5-4210M, HD 4600).
Convention as Sys: Carry = 1 success, `$counter` = result; Carry = 0 error, `$counter` = errno. All methods have the full register list `(_, base, temp, work, index, counter, slot, value, unit)`. Typical errors: 1/13 no rights on the render node (group `render` or `video`); 22 at submit = the kernel's command parser refused the batch; 2 = no card; 62 = the GPU hangs / timeout.

| Method | Input | Result |
|---|---|---|
| `Open` | – | `$counter` = fd (tries renderD128, renderD129, card0) |
| `Close` | – | – |
| `Param` | `$base` = number (`PARAM_CHIPSET_ID` 4, `PARAM_CMD_PARSER` 28, `PARAM_REVISION` 32) | `$counter` = value |
| `Alloc` / `Free` | `$base` = bytes / handle | `$counter` = handle (card memory, rounded to 4096) |
| `Write` | `$base` = handle, `$temp` = pointer, `$work` = bytes, `$index` = offset | writes into the object |
| `Read` | like Write, `$temp` = target buffer | – |
| `Wait` | `$base` = handle | waits at most 2 s; `$counter` = 62 (ETIME) on timeout |
| `Store` | `$base` = handle, `$work` = 32-bit number, `$index` = byte offset (divisible by 4) | the **GPU** writes the number into the object |

**Batch kit and blitter.** The blitter is the card's copy unit (ring 3 = `RING_BLITTER`).

| Method | Input | Effect |
|---|---|---|
| `Begin` | – | starts a batch |
| `Emit` | `$base` = word | appends a 32-bit word (max 60). Carry = 0, `$counter` = 7 if full |
| `Reloc` | `$base` = handle, `$temp` = byte offset, `$work` = 1 if the GPU writes | appends a word the kernel overwrites with the card address (max 8 per batch) |
| `Submit` | `$base` = ring (`RING_RENDER` 1, `RING_BLITTER` 3) | closes the batch, submits and waits |
| `Fill` | `$base` = target, `$work` = width in dots, `$index` = height, `$slot` = row length in bytes, `$value` = colour | `XY_COLOR_BLT` |
| `Blit` | `$base` = source, `$temp` = target, `$work` = width, `$index` = height, `$slot` = row length, `$value` = ROP | `XY_SRC_COPY_BLT` |

ROP: `ROP_COPY`, `ROP_XOR`, `ROP_AND`, `ROP_OR`. Width and height 1..32767, row length at least width*4 and under 32768, else Carry = 0 and `$counter` = 22. Objects must be at least height * row length bytes. (The command encoding was written from memory of Intel manual and Mesa, not from a retrievable source.)

**Compute** (execution units): `$base` = handle of the output buffer, `$temp` = its size in bytes (multiple of 32), `$work` = number of groups; each group is one EU thread (SIMD8) and writes 32 bytes: eight times (group number + 1000). Waits for the end. Diagnostic stages via `$index`: 0 full, 1 without walker, 2 kernel only thread end, bit 4 = URB variant.
**Mix**: `$base` = handle input buffer, `$temp` = handle output buffer, `$work` = number of values (multiple of 8, at least 8), `$index` = rounds (1..16). Per value and round: `x = x + 0x9E3779B9; x ^= x << 13; x ^= x >> 17; x ^= x << 5`. Invalid values: Carry 0, `$counter` = 22. Both buffers need at least 4 * count bytes. Measured on the i5-4210M: 1 M numbers, 16 rounds GPU 6824 µs vs. CPU scalar 27930 µs and SSE2 6899 µs.
Examples: `apps/gpuhello`, `apps/gpubench`, `apps/gpucompute`, `apps/gpuvec`.

---

# Heap

Memory at run time (Linux, mmap/munmap, without libc). All blocks are whole pages (rounded up to 4096) and zeroed by the kernel. Carry = success. The size is given by the programmer when freeing (no header in the block). r8, r9, r10 are kept in Alloc. *(Source comment: "draft, tested with NASM"; the library is used by the compiler's `heap`/`free` statements.)*

| Method | Effect |
|---|---|
| `Heap.Alloc(_, base)` | `$base` = bytes → `$base` = pointer (0 on error), Carry = success. |
| `Heap.Free(_, base, solid temp)` | `$base` = pointer, `$temp` = bytes → Carry = success, `$base` = 0 on success. |
| `Heap.AllocRsi` | Core for the compiler-generated statement `heap Type Name[n]`: `rsi` = bytes → `rax` = pointer (0 on error), Carry = success. Clobbers only rax, rcx, rdx, rsi, rdi, r11. |
| `Heap.FreeRdi` | Core for `free Name[n]`: `rdi` = pointer, `rsi` = bytes → Carry = success. |

---

# Http

HTTP/1.1 client and small server (Linux only, no libc, over Net and Dns). Import order: `Basic, Sys, Net, Dns, Http`. Plain `http` only; `https` is not supported (error 1002).

## Client

`Http.Get(_, solid base, solid temp, solid work, focus counter)` and `Http.Post(...)`: `$base` = URL (0-terminated, e.g. `"http://example.org:8080/path?x=1"`; without `http://` http is assumed), `$temp` = buffer for the answer, `$work` = its size. The whole answer (headers and body) must fit (else error 1005).
- Carry = 1: `$counter` = status code (200, 404 …). The buffer holds the answer; chunked content is already assembled. `Http.HeadPtr`/`HeadLen`: header lines (first line = status line), `Http.BodyPtr`/`BodyLen`: the body, `Http.Status`: status code. A 0 follows the body if there is room.
- Carry = 0: `$counter` = error number: a system error (e.g. 111 refused, 11 timeout, 104 reset) or 1001 invalid URL, 1002 "https" not supported, 1003 name not found (`Http.DnsError` = error from Dns.Resolve), 1004 invalid answer / connection closed too early, 1005 buffer too small, 1006 too many redirects, 1007 no client there (server).
- Redirects (301, 302, 303, 307, 308 with Location) are followed: `Http.Follow` (1 = yes, default) and `Http.MaxRedirects` (default 5). 301/302/303 turn a POST into a GET without body; 307/308 stay POST. `Http.Redirects` counts the followed ones.
- The time limit applies per connect/send/receive: `Net.Timeout` (default 10 s).

| Method | Effect |
|---|---|
| `Http.SetBody(_, solid base, solid value, focus counter)` | Body for Post (`$base` = pointer, `$value` = length; 0/0 = none). |
| `Http.SetContentType(_, solid base, focus counter)` | Content-Type for Post and Respond (0 = default: form-urlencoded / text/plain). |
| `Http.AddHeader(_, solid base, focus counter)` | Appends a header line ("Name: Value", without line end); goes into every request and answer. |
| `Http.ClearHeaders` | Deletes all lines from AddHeader. |
| `Http.GetHeader(_, solid base, focus counter)` | Finds a header of the last answer/request (case-insensitive, without colon). Carry = 1: `$counter` = pointer to the value, `Http.HeaderLen` = length (value is NOT 0-terminated). Carry = 0: not there. |
| `Http.ParseUrl(_, solid base, focus counter)` | Splits a URL into `UrlTls`, `UrlPort`, `UrlHost` (without []), `UrlHostText` (with []), `UrlPath` (with query, without #part). Carry = 0: 1001. |

## Server (one client after another)

`Net.TcpListen` creates the server socket; then per client:

| Method | Effect |
|---|---|
| `Http.Accept(_, solid base, solid temp, solid work, focus counter)` | `$base` = server socket, `$temp` = buffer for the request, `$work` = size. Waits for a client and reads the whole request (also with body). Carry = 1: `$counter` = method (`Http.ReqMethod`: 1 GET, 2 POST, 3 HEAD, 4 PUT, 5 DELETE, 6 OPTIONS, 7 PATCH, 0 other). `Http.PathPtr`/`PathLen`: path with query (0-terminated), `Http.BodyPtr`/`BodyLen`: body, `GetHeader` reads headers, `Http.Peer`: client address (Addr buffer, `Net.FormatIP`). Carry = 0: `$counter` = error (11 timeout, 1004 invalid, 1005 request larger than the buffer); the client is then already closed. |
| `Http.Respond(_, solid base, solid value, solid work, focus counter)` | Answers with status `$work`, body `$base` (pointer) of length `$value`, Content-Type from SetContentType and the lines from AddHeader; then closes the client ("Connection: close"). For HEAD the body is not sent. |
| `Http.DropClient` | Closes the client without answering. |

---

# IO

Read and write files, collect text in a buffer (Linux, system calls). Open, Read: Carry = error. The methods are asm methods; they change only their documented registers.

```
IO.pFilePath: "./file.txt"   call IO.GetLength()   // set IO.Flag / IO.Mode   call IO.Open()
```
`IO.Source` = file content read in (0-terminated, at most `MAX_BYTES`, the largest file the compiler reads as source text). Output into a file: `FPrint*` write directly, `AddBuf*` collect text in a buffer, `SetBuf` writes the buffer into the open file.

| Method | Effect |
|---|---|
| `IO.Open`, `IO.Open2(solid base)`, `IO.Close`, `IO.Read` | Open, read, close a file (no source comments; use `IO.pFilePath`, `IO.Flag`, `IO.Mode`). |
| `IO.MakeDir` | `IO.pFilePath: "Debug"` then `call IO.MakeDir()` creates the directory (if missing). |
| `IO.GetLength` | Length of the file named in `IO.pFilePath`. |
| `IO.CheckEndsWith(_, solid base, unit)` | Carry if the path ends with `$pBase` (e.g. ".ibyt", ".mp3"). The file must have been read or `pFilePath` defined first. |
| `IO.GetFileName(_, slot, value, unit)` | File name part of the path. |
| `IO.FPrint` | `r14` = pointer to 0-terminated text, written directly to the file. |
| `IO.FPrintInt` | `r14` = number (int64, unsigned), written as decimal. |
| `IO.FPrintChar` | `r14b` = character. |
| `IO.AddBuf` | `r14` = pointer to text; copies to FileBuffer+position until 0. Safety: if less than 1024 bytes are free, the buffer is written first (SetBuf) so it never overflows; a final `SetBuf` before `Close` is still mandatory. |
| `IO.AddBufInt` | `r14` = number (int64) as decimal string into FileBuffer. |
| `IO.AddBufChar` | `r14b` = character. |
| `IO.SetBuf` | Writes the buffer into the open file. |

---

# IOBare

Output for ibyt_bare (no operating system). Like IO but without files and syscalls; what remains is output: `FPrint`, `FPrintInt`, `FPrintChar` write directly to the screen (and COM1); `AddBuf`, `AddBufInt`, `AddBufChar` collect text in a buffer; `SetBuf` outputs it. Output itself is done by `BasicBare.WriteBuf`, so import both: `import <BasicBare.ibyt>` `import <IOBare.ibyt>`. Not included (they need an OS): Open, Close, Read, MakeDir, GetLength, GetFileName, Source. Register conventions are the same as in IO (`r14` = pointer/number/character).

---

# Keyboard

PS/2 and USB keyboard without an operating system (only with ibyt_bare; use together with BasicBare).

Reads the keyboard controller directly (ports 0x60 data, 0x64 status), polling, no interrupts. Converts scan codes (set 1) into characters: Shift, Caps Lock, AltGr, numeric keypad. Layouts: 0 = US (default), 1 = German. Character set as VGA text mode (CP437): ä ö ü ß are 0x84, 0x94, 0x81, 0xE1. Characters are 1..255; special keys (arrows, Home, End, Delete, Page) return codes from 256 so that no printable character is lost. Enter, Backspace, Tab, Esc are the normal control characters 10, 8, 9, 27.
After `Usb.KeyStart` (library Usb) `TryKey` and `GetKey` also deliver the keys of a USB keyboard: the USB driver places scan codes in a ring at 0x4C60, which `TryKey` reads before the PS/2 port. Without a PS/2 controller (port 0x64 reads 0xFF) only USB remains. No interrupts, no key buffer: polling too rarely loses keys.

| Key | Code | Define |
|---|---|---|
| Backspace, Tab, Enter, Esc | 8, 9, 10, 27 | `KB_BACKSPACE`, `KB_TAB`, `KB_ENTER`, `KB_ESC` |
| Up, Down, Left, Right | 256, 257, 258, 259 | `KB_UP`, `KB_DOWN`, `KB_LEFT`, `KB_RIGHT` |
| Home, End, PgUp, PgDown, Delete | 260–264 | `KB_HOME`, `KB_END`, `KB_PGUP`, `KB_PGDOWN`, `KB_DELETE` |
| everything else | 1..255 | PC character set (CP437), e.g. ä = 132, ö = 148, ü = 129, ß = 225 |

Modifiers (Shift, Ctrl, Alt, Caps Lock) return no code. Caps Lock affects a..z only.

| Method | Effect |
|---|---|
| `Keyboard.Init` | Empties the keyboard buffer, enables the keyboard and takes over the layout ibytBMS (`layout us|de`) left at 0x4C11 (default US). Call once at program start. |
| `Keyboard.SetLayout` | `$base` = 0 (US) or 1 (German). Other values are ignored. |
| `Keyboard.TryKey(_, focus base)` | Gets a key without waiting. Carry = 1: `$base` = character or special key (≥256). Carry = 0: nothing pressed. Key release, Shift, Ctrl, Alt and unknown keys return nothing (the method reads on). Clobbers rax, rcx, rdx, rsi, rdi, r11. |
| `Keyboard.GetKey(_, focus base)` | Waits for a key; Carry always 1. |
| `Keyboard.IsDown` | `$base` = scan code → Carry = 1: the key is currently down. Extended keys have +128: left 203, right 205, up 200, down 208. Space 57, Esc 1, Enter 28, P 25. The state is tracked by TryKey (also for USB keyboards): the game loop must call TryKey (or `Game.Poll`) every frame. |
| `Keyboard.Reboot` | Restarts the computer; does not return. Three ways in turn: keyboard controller reset (port 0x64, 0xFE), chipset reset register (port 0xCF9: 0x02, then 0x06), CPU triple fault (empty IDT + interrupt). |

```
call Keyboard.Init()
->Again
    call Keyboard.GetKey(_, focus base)
    compare($base > 255) goto_true Again↑      // skip arrows etc.
    call BasicBare.PutChar()
    goto Again↑
```
Tables live in the source (`db` lines at the end of `TryKey`), generated by `tools/gen_keytab.py`. *(The German page still says a USB driver is missing in "Grenzen"; that is outdated, see Usb.)*

---

# Math

Integer, bit and float mathematics.

**Register contract:** Integer: input `$work` (rbx), `$value` (r8), `$unit` (r9), result `_` (rax). Float64: input `xmm0`, `xmm1` (Clamp/Lerp also `xmm2`), result `xmm0`. All methods change only their result and helper registers (rcx, rdx, rsi, rdi, r11, xmm0, xmm1); `$work, $value, $unit, $base, $temp, $counter, $index, $slot` are kept. Integers are signed (int64) unless "unsigned" is stated. Float32 will follow later (suffix 32). There are no float variables yet.

```
$work: -7
call Math.Abs(_, work)               // _ = 7
$work: 12  $value: 30
call Math.Max(_, work, value)        // _ = 30
```

**Integer**

| Method | Effect |
|---|---|
| `Abs(_, work)` | \|work\| |
| `Min(_, work, value)`, `Max(_, work, value)` | Smaller / larger (signed). |
| `Clamp(_, work, value, unit)` | work limited to `value` (minimum) … `unit` (maximum), signed. |
| `Sign(_, work)` | -1, 0 or 1. |
| `Pow(_, work, value)` | work to the power value (value ≥ 0), square-and-multiply. |
| `Gcd(_, work, value)` | Greatest common divisor (unsigned). |
| `SqrtInt(_, work)` | Floor of the square root (unsigned). |
| `Log2Int(_, work)` | Floor of log2 (unsigned), 0 for work = 0. |
| `BitCount(_, work)` | Number of set bits. |
| `HighBit(_, work)`, `LowBit(_, work)` | Number of the highest / lowest set bit (0..63), 64 if work = 0. |
| `ShiftL`, `ShiftR`, `ShiftSar`, `RotL`, `RotR` `(_, work, value)` | Shift/rotate by a variable count `value` (the language itself only knows constant counts). ShiftSar = arithmetic right shift (sign kept). |

**Constants** (result in xmm0): `Pi`, `Tau`, `Euler`.

**Float64**

| Method | Effect |
|---|---|
| `Sqrt`, `AbsFl`, `MinFl`, `MaxFl` | Square root, absolute value, min, max (xmm0, xmm1). |
| `Floor`, `Ceil`, `Trunc` | Round toward −∞, +∞, 0. |
| `Round` | Commercial: .5 rounds away from 0. `RoundEven`: .5 to the nearest even number (IEEE). |
| `ClampFl` | xmm0 limited to xmm1 (min) … xmm2 (max). |
| `SignFl` | -1.0, 0.0 or 1.0. |
| `Lerp` | a + (b − a) · t with a = xmm0, b = xmm1, t = xmm2 (xmm1 is changed). |
| `ToInt(_)` | xmm0 → `_`, fraction truncated. `ToFloat(work)`: work → xmm0. |
| `Sin`, `Cos`, `Tan`, `Atan` | Trigonometry. `Atan2`: angle of (x = xmm1, y = xmm0), result −π … π. |
| `Exp`, `Exp2`, `Log`, `Log2`, `Log10` | e^x, 2^x, natural log, log2, log10. |
| `PowFl` | xmm0 to the power xmm1 (xmm0 must be > 0). |

---

# Mem

Memory blocks (binary data; 0 bytes are part of it; for strings use String).

| Method | Effect |
|---|---|
| `Mem.Compare(solid base, solid temp, solid work, focus counter)` | Compares `$work` bytes from `$base` with `$work` bytes from `$temp` (SSE2, 16 bytes per step). Carry = 1: equal, `$counter` = `$work`. Carry = 0: different, `$counter` = index of the first differing byte. E.g. `prepare $pBase: A, $pTemp: B, $work: 4096 call Mem.Compare(solid base, solid temp, solid work, focus counter) goto_flag not_carry Different`. |

---

# Memmap

Read the BIOS memory map (only with ibyt_bare and ibyt_app).

Tells which address ranges are real RAM and which the BIOS reserved. The boot stage (`BootBare.inc`) fetches the map once (INT 15h, E820h) in real mode and stores it at 0x4000; Memmap only reads that table. ibytBMS leaves it in place, so programs (ibyt_app) see it too. **Overwriting 0x4000–0x4C0F destroys the map.**
Table: 0x4000 "E820" (0x30323845), +4 count, +8 entry size (24), +12 flags (bit 0 = BIOS supports E820), from 0x4010 24 bytes per entry: base (8), length (8), type (4), extended attributes (4). Types: 1 usable, 2 reserved, 3 ACPI tables (free after reading), 4 ACPI NVS, 5 defective, 6 disabled, 7 persistent. Up to 128 entries; empty entries are omitted. Entries are not sorted and may overlap on very old BIOSes (sums are then too large). Programs first see only the first GiB (identity map of ibytBMS); `Paging.MapAll` makes the rest reachable.

| Method | Effect |
|---|---|
| `Memmap.Count` | → `$counter` = number of entries (0: no map). |
| `Memmap.Entry` | `$base` = number (0-based) → `$pBase` = pointer to the 24-byte entry. Carry = 0 if no map or number too large (`$base` then unchanged). |
| `Memmap.Get` | `$base` = number → `$counter` = base address, `$value` = length in bytes, `$unit` = type. Carry as Entry. |
| `Memmap.UsableBytes` | → `$counter` = sum of all type-1 entries. |
| `Memmap.Top` | → `$counter` = highest end address (exclusive) of a usable entry, 0 without map. |
| `Memmap.RegionEnd` | `$base` = address → `$counter` = end (exclusive) of the usable entry containing it, else 0. |
| `Memmap.TypeName` | `$base` = type → `$pBase` = name (0-terminated). |

---

# Net

Networking: TCP and UDP, client and server, IPv4 and IPv6 (Linux only, over system calls, no libc).

**Addresses:** a 32-byte buffer "Addr" (sockaddr), filled by `ParseIP` and passed directly to the calls. IPv4: bytes 0-1 = 2, 2-3 = port (network order), 4-7 = address. IPv6: bytes 0-1 = 10, 2-3 = port, 8-23 = address. The length the kernel needs comes from `AddrLen` (16 or 28). Names like "example.org" are resolved by Dns (`Dns.Resolve` fills the same Addr buffer).
**Result:** Carry = 1 success; Carry = 0: `$counter` = errno (111 refused, 110 timeout, 11 read timeout, 98 port in use, 97 family not supported, 32 broken pipe). `Net.Timeout` (milliseconds, default 10000, 0 = unlimited) applies to new connections, send, receive and connect. All registers other than the listed ones (and rax, rcx, rdx, rsi, rdi, r11) are kept.

| Method | Effect |
|---|---|
| `ParseIP(_, solid base, solid temp, focus counter)` | Reads an IP address from text `$base` ("192.168.0.1", "::1", "2001:db8::ff00:42:8329", "::ffff:1.2.3.4") into the Addr buffer `$temp` (cleared first), port 0. Carry = 1: `$counter` = 2 (IPv4) or 10 (IPv6). Carry = 0: not valid (e.g. a host name), `$counter` = 0. |
| `FormatIP(_, solid base, solid temp, focus counter)` | Writes the address of Addr buffer `$base` as text to `$temp` (at least 46 bytes, 0-terminated); IPv6 shortened per RFC 5952. Carry = 1: `$counter` = length. Carry = 0: unknown family. |
| `SetPort(_, solid base, solid value)` / `GetPort(_, solid base, focus counter)` | Write / read the port (0..65535) in an Addr buffer. |
| `AddrLen(_, solid base, focus counter)` | `$counter` = 16 (IPv4) or 28 (IPv6); Carry = 0 unknown family. |
| `SetTimeout(_, solid base, solid value, focus counter)` | Time limit of socket `$base` (fd) to `$value` ms (0 = unlimited). |
| `TcpConnect(_, solid base, focus counter)` | Connects to the Addr buffer `$base` (port set) → `$counter` = fd. |
| `TcpListen(_, solid base, focus counter)` | Server socket on Addr buffer `$base` ("0.0.0.0" or "::" = all cards). Port reusable at once (SO_REUSEADDR). IPv6 sockets also accept IPv4 (V6ONLY off). → `$counter` = fd. |
| `Accept(_, solid base, solid temp, focus counter)` | Waits for a connection on server socket `$base` → `$counter` = fd of the new connection (with time limit and NODELAY). `$temp` = Addr buffer (at least 28 bytes) for the peer address, or 0. |
| `Send(_, solid base, solid temp, solid work, focus counter)` | Sends exactly `$work` bytes from `$temp` over `$base` (fd), repeats on partial sends. `$counter` = `$work`. Errors e.g. 32 EPIPE, 11 timeout. |
| `Recv(_, solid base, solid temp, solid work, focus counter)` | Receives at most `$work` bytes → `$counter` = bytes received (0 = peer closed). Timeout: Carry = 0, `$counter` = 11. |
| `RecvFull(_, solid base, solid temp, solid work, focus counter)` | Receives exactly `$work` bytes (waits for the rest); aborts if the peer closes early. Carry = 0: `$counter` = errno, or 0 if the peer closed too early (data so far is in the buffer; use Recv to learn how much). |
| `Close(_, solid base, focus counter)` | Closes socket `$base`. |
| `Shutdown(_, solid base, solid value, focus counter)` | Ends sending (`$value` = 1), receiving (0) or both (2); the peer sees "end of data". |
| `UdpSocket(_, solid base, focus counter)` | UDP socket; `$base` = family (2 = IPv4, 10 = IPv6) → `$counter` = fd. |
| `Bind(_, solid base, solid temp, focus counter)` | Binds socket `$base` (UDP or TCP) to Addr buffer `$temp` (port set). |
| `Connect(_, solid base, solid temp, focus counter)` | Connects socket `$base` to `$temp`. For UDP this only sets the default receiver (then Send and Recv suffice). |
| `SendTo(_, solid base, solid temp, solid work, solid value, focus counter)` | Sends `$work` bytes from `$temp` over UDP socket `$base` to the Addr buffer `$value`. `$counter` = bytes sent. |
| `RecvFrom(_, solid base, solid temp, solid work, solid value, focus counter)` | Receives at most `$work` bytes from UDP socket `$base` into `$temp`; sender address into Addr buffer `$value` (≥ 28 bytes, or 0). |
| `Wait(_, solid base, solid value, focus counter)` | Waits up to `$value` ms for something to read on socket `$base` (new connection, data or end). Carry = 1 yes; Carry = 0 no (`$counter` = 0: timeout). |

---

# Paging

Make all RAM reachable (only with ibyt_bare and ibyt_app).

ibytBMS and ibyt_bare map only the first GiB at start (identity mapping); everything above is in RAM but unreachable. Paging builds new page tables from the memory map (Memmap) and switches. Afterwards all addresses up to at least 4 GiB (or the highest usable RAM, at most 64 GiB) are readable and writable; every address stays the same (virtual = physical). Method: 2 MiB pages. A page is entered as normal memory (write-back, cached) when it contains usable RAM (type 1) or ACPI tables (type 3); everything else (devices, APIC, video memory, the hole below 4 GiB, reserved ranges) is entered uncached so the CPU never reads stale device values. The first page (0..2 MiB: BIOS areas, VGA, stack, program) always stays normal. One table page (4096 bytes) per GiB; the upper levels (PML4, PDPT) already sit at 0x1000/0x2000. Call once at program start. Not yet tested on real hardware (source note).

| Method | Effect |
|---|---|
| `Paging.Need` | → `$counter` = bytes the table space must have (4096 per GiB). |
| `Paging.MapAll` | `$base` = space (4096-aligned address in the first GiB with `Need()` bytes free, e.g. 0x800000) → new page tables, switch. Carry = 1: ok, `$counter` = highest mapped address (exclusive). Carry = 0: nothing changed (space not aligned, or no memory map). Clobbers rax, rcx, rdx, rsi, rdi, r11, CR3. The space then belongs to the page tables. |
| `Paging.Wc` | `$base` = address, `$work` = bytes → switches the 2 MiB pages of that range to write-combining (PAT entry 4): writes to video memory become much faster. Call after MapAll/Gfx.Open for the frame buffer: `prepare $base: Frame, $work: Pitch * Height`. Carry = 0: the CPU has no PAT, nothing changed. Use with care on real hardware: memory-type changes take effect immediately for the whole range. |

A program is only safe if it uses addresses the memory map reports as usable (`Memmap.RegionEnd`).

---

# Pci

Find PCI devices and read/write their configuration (only with ibyt_bare and ibyt_app).

Almost all PC devices (USB controllers, network, graphics, SATA) announce themselves through the PCI configuration space. Access mechanism 1: address to port 0xCF8, data via port 0xCFC. A device address is the number `(bus << 16) | (device << 11) | (function << 8) | register`; the register is a multiple of 4 (one dword). `Find` walks buses 0..255, devices 0..31, functions 0..7. Configuration space only, no interrupts. Not yet tested on real hardware.

| Method | Effect |
|---|---|
| `Pci.Read` | `$base` = address → `$counter` = dword. `$base` is kept. |
| `Pci.Write` | `$base` = address, `$work` = value (dword). |
| `Pci.Find` | `$base` = class, `$work` = number → Carry = 1: `$counter` = address (register 0) of the device; Carry = 0: none. `$base`, `$work` kept. Class = `(class code << 16) | (subclass << 8) | programming interface`, e.g. 0x0C0330 for xHCI (USB 3). Number 0 is the first device, 1 the second, … |

---

# Game

Building blocks for BareMetal games (Tetris, Snake, jump-and-run): frame clock, keys, tile sheet/sprites, tile map, collision. Builds on `Gfx` (back buffer, Blit) and `Clock` (time, random, sound). Graphics mode only; text-mode games use ConsoleGfx.
Imports: `BasicBare, Keyboard, Bios, Paging, Vbe, Gfx, Clock, Game` (in this order).

```
prepare $temp: 0x800000 call Gfx.OpenBest(base, temp, work, counter, value, unit)
prepare $base: 0x2000000 call Game.Init(solid base)       // back buffer, clock, keyboard
->Loop
    call Game.Poll(focus base, focus counter)             // $base = key bitmask
    ... game logic, drawing ...
    prepare $base: 60 call Game.Frame(solid base)         // Present + wait for the next tick
    goto Loop↑
```

| Method | Preparation | Effect |
|---|---|---|
| `Init` | `$base` back-buffer address | Back buffer on, starts Clock/Keyboard. Carry = 0: no graphics mode. |
| `Frame` | `$base` frames per second | `Gfx.Present`, then waits; if the game falls behind, the clock restarts. |
| `Tick` | `$base` frames per second | Only `Gfx.Present`; the program does the waiting itself. |
| `Due` | → `$counter` | 1 if the next frame is due (clock keeps running), else 0. Use in a wait loop with e.g. `Game.Poll` so no key press is lost between frames. |
| `Poll` | – | `$base` = bitmask since last Poll: `GK_LEFT 1, GK_RIGHT 2, GK_UP 4, GK_DOWN 8, GK_FIRE 16 (space), GK_ESC 32, GK_ENTER 64, GK_PAUSE 128 (P), GK_BOMB 256 (B or 0)`; `$counter` = last key (character/`KB_` code, 0 = none). |
| `Held` | – | `$base` = bitmask of keys **currently down** (same `GK_...`); call `Poll` first, which tracks the state. |
| `Sheet` | `$base` image, `$work` sheet width px, `$temp` tile width, `$value` tile height | Remembers the tile sheet (0x00RRGGBB per pixel). |
| `Tile` | `$base` x, `$work` y, `$temp` number (0 = first) | Draws a tile/sprite; `Gfx.Key` = transparent colour. |
| `Map` | `$base` cells, `$work` columns, `$temp` rows | Remembers the map (1 byte per cell, 0 = empty, n = tile n-1). |
| `DrawMap` | `$base` x, `$work` y | Draws the whole map. |
| `Cell` / `CellSet` | column, row (, value) | Reads (255 outside) / sets a cell. |
| `Hit` | `$pBase` rectangle A, `$pTemp` rectangle B (each 4 × int32: x, y, width, height) | Carry = 1: they overlap. |

Notes: pass arrays as pointers (`prepare $pBase: Pic`). `Poll` returns key presses (with keyboard repeat), `Held` the continuous state (via `Keyboard.IsDown`): use `Held` for walking/steering, `Poll` for menu, pause and fire. The back buffer (`Gfx.BackSize` bytes, 1024×768 = 3 MB) must lie in mapped, free memory (0x2000000 is usual). `Frame` calls `Clock.Ms` continuously; otherwise `Ms` must run at least every 50 ms. Demos: `apps/gamedemo`, `apps/cave`.

---

# Play

Game management for tile games on BareMetal: key steering, game tick, smooth movement and drawing the map (only changes).
Imports: `Game` then `Play`. All methods have the register list `(_, base, temp, work, index, counter, slot, value, unit)`; only the named registers are used.

```
Once:      prepare $pBase: Map, $work: Columns, $temp: Rows call Play.Setup(...)         // Map = one byte per cell, 0 = empty, n = tile n-1
           prepare $base: x, $work: y, $temp: tileSize call Play.Origin(...)             // top-left corner of the map
Per frame: call Game.Poll / Game.Held → prepare $base: keys, $work: held call Play.Begin(...)
           prepare $base: 130 call Play.TickDue(...)    → $counter = 1: a new game tick begins
One tick:  call Play.MoveEnd(...)                       finish the movements of the last tick
           call Play.Dir(...)                           → $base = direction (GK_LEFT..GK_DOWN, only one) + GK_FIRE
           game rules; report every move:  prepare $base: from, $work: to, $temp: tile call Play.MoveAdd(...)
           call Play.MoveMark(...)
Drawing:   call Play.Draw(...)        changed cells (after display/panels, before Game.Frame)
           call Play.MoveDraw(...)    moving figures smoothly (every frame)
```

| Method | Effect |
|---|---|
| `Setup` | `$pBase` map, `$work` columns, `$temp` rows. Everything counts as not yet drawn. |
| `Origin` | `$base` x, `$work` y of the map's top-left corner, `$temp` tile size in pixels. |
| `Skin` | `$base` = map value, `$work` = tile number drawn instead (default value − 1). Redraw affected cells with `Dirty` afterwards. |
| `Dirty` / `DirtyAll` | `$base` = cell index to redraw at the next Draw / redraw the whole map (after panels, level change). |
| `Draw` | Draws every cell changed since last time (moving cells are skipped). |
| `Begin` | First call each frame: `$base` = keys since last frame (Game.Poll), `$work` = keys currently held (Game.Held). |
| `TickDue` | `$base` = tick duration in ms → `$counter` = 1 when a new tick begins. |
| `Dir` | → `$base` = direction of this tick (one of GK_LEFT/RIGHT/UP/DOWN) plus GK_FIRE if fire was held or tapped. |
| `Keys` | → `$base` = all directions valid in this tick (several at once, diagonals), with protection against stuck keys. |
| `Now` | → `$base` = milliseconds since program start (as read at Play.Begin). |
| `MoveAdd` | `$base` = from cell, `$work` = to cell, `$temp` = tile drawn on the way. The game has already changed the map. |
| `MoveEnd` | At the start of a tick: cells of the last tick's moves are drawn solid again. |
| `MoveMark` | At the end of a tick: reported cells are no longer drawn solid; MoveDraw takes over. |
| `MoveDraw` | Every frame: draws moving figures between the from and to cell (by time since tick start). |
| `MoveClear` | Discards all reported moves (level change). |

**Sprites from text** (tiles described as letter pixel pictures, scaled to the tile size by repeating pixels, up to 32 x 32):

```
prepare $pBase: Sheet, $work: tileSize, $temp: count call Play.SheetBegin(...)   // clears the sheet (int32 per pixel, tiles side by side)
prepare $base: char, $work: 0xRRGGBB call Play.Pal(...)                          // colour of a letter (ASCII); no colour = transparent
call Play.SpriteBegin(...)
prepare $pTemp: "..aab.." call Play.SpriteRow(...)                               // one row; as many rows as columns, at most 32 x 32
prepare $base: tile call Play.SpriteEnd(...)
prepare $base: from, $work: to call Play.SpriteCopy(...) / Play.SpriteFlip(...)   // copy / mirror left-right
```
Then call `Game.Sheet` with the sheet (width = count * tile size). Example: `apps/cave/Main.ibyt`, method `Sprites`.

**Panels and text:** `prepare $base: y, $work: height call Play.Panel(...)` (dark panel with frame, centred, max 600 px wide); `prepare $base: y, $work: scale, $pTemp: "Text", $value: 0xRRGGBB call Play.TextCenter(...)` (centred text, scale 1..16).

**Key behaviour:** a tap moves exactly one cell; held keys start running after 3 ticks. With several directions the most recently pressed wins. A held key counts only as long as the keyboard still repeats it (160 ms after the last signal; 600 ms tolerance right after the first press), so stuck keys (lost key release) lose their effect.
**Limits:** at most 64 x 32 cells, 256 moves per tick. Cells are given as `row * columns + column`. If the game changes a cell without MoveAdd, Draw detects it by comparing with what was drawn last.

---

# World

A tile map much larger than the screen: the camera follows a point, only the visible part is drawn, obstacles can be queried.
Imports: `BasicBare, Keyboard, Bios, Paging, Vbe, Gfx, Clock, Game, World`. `Game.Sheet` must be the tile sheet of the map. World coordinates are pixels (0/0 = top-left corner of the map). Map: 1 byte per cell, 0 = free, n = obstacle with tile n-1. Call as `call World.X(_, base, temp, work, index, counter, slot, value, unit)` after the `prepare`.

| Method | Preparation | Effect |
|---|---|---|
| `Setup` | `$pBase` map, `$work` columns, `$temp` rows | Remembers the map. |
| `TileSize` | `$base` edge length | Tile size in pixels. |
| `Ground` | `$base` colour | Ground colour. |
| `Decor` | `$base` tile, `$work` mask | Ground decoration on about every (mask+1)-th free cell. |
| `Camera` | `$base` x, `$work` y | Camera on a world point, clamped at the map edge. |
| `Draw` | – | Draws ground, decoration, obstacles. |
| `GetX` / `GetY` | – | `$counter` = top-left screen corner in world pixels (signed). |
| `Value` | x, y | `$counter` = map value, 255 outside. |
| `Solid` | x, y | `$counter` = 1 for an obstacle or outside. |
| `Free` | x, y, `$temp` half size | `$counter` = 1 if the square is free. |
| `Visible` | x, y, `$temp` margin | `$counter` = 1 if on the screen. |

Example: `apps/horde/Main.ibyt` (and `apps/hordebench`).

---

# Sort

Sorting and searching (heapsort: always O(n log n), no extra memory). Not stable: equal texts may swap order. All methods keep register values other than the listed ones (and scratch registers).

- Numbers: int64 arrays, signed, ascending. `$base` = array, `$work` = count.
- Texts: arrays of fixed-length records, each record a 0-terminated string (e.g. 32 bytes per name). `$base` = array, `$work` = count, `$value` = record length in bytes. Sorted by byte values (like `String.StrCompare`).
- Searching works only in already sorted arrays (binary search). Carry = 1: found, `$counter` = index. Carry = 0: not found, `$counter` = position where it would be inserted.

| Method | Effect |
|---|---|
| `Sort.Sort64(solid base, solid work, focus _)` | Sorts `$work` numbers from `$base` ascending (signed). E.g. `prepare $pBase: Numbers, $work: 100 call Sort.Sort64(solid base, solid work, focus _)`. |
| `Sort.Reverse64(solid base, solid work, focus _)` | Reverses the order (with Sort64 this gives descending). |
| `Sort.Search64(solid base, solid work, solid value, focus counter, focus _)` | Binary search for `$value` in `$work` sorted numbers. Index range 0..`$work` when not found. |
| `Sort.SortRecords(solid base, solid work, solid value, focus _)` | Sorts `$work` records of `$value` bytes by the text at the start of each record (0-terminated, byte order). The record may carry arbitrary data behind the text (it moves along); the text including its 0 must fit in the record length. |
| `Sort.SearchRecords(solid base, solid temp, solid work, solid value, focus counter, focus _)` | Binary search for text `$temp` in `$work` records of `$value` bytes (sorted by SortRecords). |

---

# Sound

Simple tones and melodies (Linux, through the player `aplay`). Square wave on the sound card, 8000 Hz, 8 bit, mono. The sound goes through a pipe to an `aplay` process started by `Start`. Whether aplay exists is only noticed by listening (Start reports only whether the process ran).

```
call Sound.Start()   ...   call Sound.Beep(...)  or  call Sound.Play(...)   ...   call Sound.Stop()
```

| Method | Effect |
|---|---|
| `Sound.Start` | Starts the player. Carry = process started. |
| `Sound.Beep(_, solid base, solid temp)` | Square tone: `$base` = frequency in Hz (0 = pause), `$temp` = duration in ms (max 1000). Returns immediately; the tone continues in the player. |
| `Sound.Stop` | Ends the player and waits until everything has been played. |
| `Sound.Play(solid base, solid _)` | Plays a melody: `$pBase` = pointer to pairs (Tone, Length), 1 byte each. The melody ends at `Length.End` (0); `Length.Repeat` (1) jumps back to the start. Tempo in `Sound.Tempo` (quarter notes per minute, default 120). `Sound.Halt` ≠ 0 ends Play after the current note. Each note sounds for 15/16, the last 1/16 is silence so equal tones are separated. Play returns only when everything is written into the pipe (it holds about 8 s); for background music call it as a `core` method in its own thread. All registers are kept. |

`enum Tone`: `C, Cis, D, Dis, E, F, Fis, G, Gis, A, Ais, H` then the same names with suffix 1, 2, 3 for higher octaves, up to `C4`; `Pause` = 255.
`enum Length` (note value in 1/64 of a whole note): `End` 0, `Repeat` 1, `ThirtySecond` 2, `ThirtySecond_Dotted` 3, `Sixteenth` 4, `Sixteenth_Dotted` 6, `Eighth` 8, `Eighth_Dotted` 12, `Quarter` 16, `Quarter_Dotted` 24, `Half` 32, `Half_Dotted` 48, `Whole` 64, `Whole_Dotted` 96.

---

# String

Functions for 0-terminated byte strings (ASCII).

Conventions: no variables, everything through registers. `$base` = first string / target, `$temp` = second string / source. Extra values (character, maximum count) go through `prepare` into `rcx`. Result in `$counter`; hit/success additionally as Carry (`... goto_flag carry Label`). Scratch: rcx, rdx, rsi, rdi, r11 and xmm0/xmm1; all other registers untouched. Reads happen only inside the string or in aligned 16-byte blocks touching it, never across a page boundary; writes only into the target. Methods that write need writable memory (no `"text"` literal). Each method is self-contained.

```
$pBase: "Hello World"
call String.StrLen(solid base, focus _)        // _ = 11
```

| Method | Effect |
|---|---|
| `StrLen(solid base, focus _)` | Length without the 0 in `_` (16 bytes per step, aligned). base kept. |
| `StrCopy(solid base, solid temp, focus counter)` | Copies string `$temp` including 0 to `$base`; `$counter` = length without 0. No overlap; target needs length + 1 bytes (bounded: StrCopyN). |
| `StrCopyN(solid base, solid temp, focus counter)` | `prepare rcx` = size of the target buffer (including 0). Copies at most rcx − 1 characters, always followed by 0 (rcx = 0: nothing written). `$counter` = characters copied. Carry = 1 whole string fitted, Carry = 0 truncated. The source may be longer than the buffer. |
| `StrCat(solid base, solid temp, focus counter)` | Appends `$temp` to `$base`; `$counter` = new total length. Target must be large enough; no overlap. |
| `StrCompare(solid base, solid temp, focus counter)` | Byte by byte (unsigned, like strcmp). `$counter` = 0 if equal, else byte of `$base` minus byte of `$temp` at the first difference (negative: `$base` first). Carry = 1 if equal. |
| `StrEqual(solid base, solid temp, focus counter)` | `$counter` = 1 if equal else 0; Carry = 1 if equal. |
| `StrStarts(solid base, solid temp, focus counter)` | Does `$base` begin with `$temp`? (empty prefix always matches). Carry = 1 on match; `$counter` = number of matching characters. |
| `StrFindChar(solid base, focus counter)` | `prepare rcx` = character. `$counter` = index of the first hit, Carry = 1. No hit: Carry = 0 and `$counter` = string length. Character 0 finds the string end. |
| `StrFindCharLast(solid base, focus counter)` | Like StrFindChar for the last occurrence. |
| `StrFind(solid base, solid temp, focus counter)` | Finds needle `$temp` in haystack `$base`; `$counter` = index, Carry = 1. No hit: Carry = 0, `$counter` = length of `$base`. An empty needle matches at 0. |
| `StrCount(solid base, focus counter)` | `prepare rcx` = character → number of occurrences (the final 0 does not count). |
| `StrUpper`, `StrLower` `(solid base, focus counter)` | In place a-z → A-Z / A-Z → a-z; `$counter` = length. Memory must be writable; only changed bytes are written. |
| `StrReverse(solid base, focus counter)` | Reverses in place (without the 0); `$counter` = length. |
| `StrSkipSpace(focus base, focus counter)` | Moves `$base` before the first non-whitespace character (space, tab, newline, \v, \f, \r); `$counter` = characters skipped. String unchanged. |
| `StrTrimEnd(solid base, focus counter)` | Cuts trailing whitespace (writes the 0 before it); `$counter` = new length. With StrSkipSpace this is a full trim. |
| `CharUpper(solid base, focus counter)`, `CharLower(...)` | `$counter` = the character in `$base` (low byte) as upper / lower case, otherwise unchanged. |
| `IsDigit`, `IsAlpha`, `IsAlnum`, `IsUpper`, `IsLower`, `IsSpace`, `IsHex` `(solid base)` | Character class test on `$base`; Carry = yes. IsSpace: space, tab, newline, \v, \f, \r (9–13 and 32); IsHex: 0-9 A-F a-f. |

---

# Sys

Thin layer over the Linux system calls (Linux only, not for ibyt_bare).

Conventions: the values for the system call come through `prepare`, in the order of the line before the method: fd or path to `rdi`, buffer to `rsi`, count to `rdx`. Example: `prepare $work, $base, $temp call Sys.Read(_, focus counter)`. (`Open` is the exception: the path is in `$base`; `prepare` gives flags and rights.) Result in `$counter`. Carry = 1: success, `$counter` = result (fd, byte count, position). Carry = 0: error, `$counter` = error number (errno, positive, e.g. 2 = ENOENT, 13 = EACCES). rax is changed by the system call, hence `_` in the list. Scratch: rcx, rdx, rsi, rdi, r11; all other registers untouched.

| Method | Preparation | Effect |
|---|---|---|
| `Open(_, focus counter)` | `rdi` = path (0-terminated), `rsi` = flags (`O_*`), `rdx` = rights (only with O_CREAT, e.g. 420 = 0644) | Opens a file or directory → `$counter` = fd. |
| `Close` | `rdi` = fd | Closes. Result: Carry. |
| `Umount` | `rdi` = path, `rsi` = flags (0 = normal) | Unmounts (umount2). Carry = 0: 16 = EBUSY, 22 = not mounted. |
| `Read` / `Read_Inline` (code block) | `rdi` = fd, `rsi` = buffer, `rdx` = count | Reads at most rdx bytes → `$counter` = bytes read (0 = end of file). |
| `Write` | `rdi` = fd, `rsi` = buffer, `rdx` = count | `$counter` = bytes written (may be less than rdx). |
| `Seek` | `rdi` = fd, `rsi` = offset, `rdx` = SEEK_SET/CUR/END | `$counter` = new position (SEEK_END with offset 0: file size). |
| `Ioctl` | `rdi` = fd, `rsi` = request, `rdx` = pointer to argument | ioctl. |
| `Fsync` | `rdi` = fd | Forces writing to the medium. |
| `GetEuid` | – | `$counter` = effective user number (0 = root). |
| `Access` | `rdi` = path, `rsi` = mode (0 exists, 4 readable, 2 writable, 1 executable) | Carry = 1 yes; Carry = 0: 2 = ENOENT, 13 = EACCES. |
| `Stat` | `rdi` = path, `rsi` = buffer (≥ 144 bytes, struct stat) | `st_mode` at byte 24 (4 bytes, type = bits 12–15: 4 = directory, 8 = file), `st_size` at byte 48 (8 bytes). |
| `Unlink` | `rdi` = path | Deletes a file (no directories). Errors: 2, 21 = is a directory. |
| `Rmdir` | `rdi` = path | Deletes an empty directory. Errors: 39 = not empty, 20 = not a directory. |
| `Mkdir` | `rdi` = path, `rsi` = rights (493 = 0755) | Creates a directory (17 = exists). |
| `Rename` | `rdi` = old, `rsi` = new | Renames/moves within one file system; an existing file `rsi` is replaced. Error 18 = other file system. |
| `GetDents` | `rdi` = fd, `rsi` = buffer, `rdx` = size | Reads `linux_dirent64` entries → `$counter` = bytes in the buffer (0 = no more). Entry: d_ino 8 bytes, d_off 8, d_reclen 2 (at offset 16), d_type 1, then the name (0-terminated, from offset 19). |
| `Socket` | `rdi` = family (2 IPv4, 10 IPv6), `rsi` = type (1 TCP, 2 UDP), `rdx` = protocol (0) | → `$counter` = fd. |
| `Connect` / `Bind` | `rdi` = socket, `rsi` = sockaddr, `rdx` = address length (16 or 28) | Connect / bind. |
| `Listen` | `rdi` = socket, `rsi` = backlog (e.g. 128) | Accept connections. |
| `Accept` | `rdi` = listen socket, `rsi` = buffer (≥ 28 bytes) for the peer address, or 0 | → `$counter` = new fd (created with SOCK_CLOEXEC). |
| `Send` | `rdi` = socket, `rsi` = buffer, `rdx` = count | No SIGPIPE: EPIPE if the peer closed. `$counter` = bytes sent. |
| `Recv` | same | `$counter` = bytes received (0 = peer closed). |
| `SendTo(_, solid value, focus counter)` | as Send; `$value` points to the target address | UDP; address length follows from the family (2 = 16, 10 = 28 bytes). |
| `RecvFrom(_, solid value, focus counter)` | as Recv; sender address into `$value` (≥ 28 bytes, or 0) | UDP. |
| `SetSockOpt(_, solid base, focus counter)` | `rdi` = socket, `rsi` = level (1 SOL_SOCKET, 6 TCP, 41 IPv6), `rdx` = option (2 SO_REUSEADDR, 20 SO_RCVTIMEO, 21 SO_SNDTIMEO, TCP 1 = TCP_NODELAY, IPv6 26 = V6ONLY); `$base` points to the value (4 bytes; for 20/21 a 16-byte timeval) | Sets an option. |
| `GetSockName` | `rdi` = socket, `rsi` = buffer (≥ 28 bytes) | Own address → `$counter` = length. |
| `Shutdown` | `rdi` = socket, `rsi` = 0 read, 1 write, 2 both | Closes one direction. |
| `Poll` | `rdi` = pollfd array (each 8 bytes: fd int32, events int16, revents int16), `rsi` = entries, `rdx` = wait ms (-1 = forever) | `$counter` = entries with an event (0 = timeout). |
| `Exit(solid base)` | `$base` = return value (0 = ok) | Ends the program. The ibyt word `exit` always returns 0. |
| `ReadFile(_, base, temp, work, counter)` | `$base` = path, `$temp` = buffer, `$work` = buffer size (≥ 2; at most work − 1 bytes read, a 0 is appended) | Reads a whole small file. Carry = 1: `$counter` = bytes read. Carry = 0: errno. |
| `ReadFull(_, base, temp, work, index, counter)` / `ReadFull_Inline` | `$base` = fd, `$temp` = buffer, `$work` = count | Reads until everything is there or the file ends. Fewer than `$work` only at end of file. |
| `WriteFull(_, base, temp, work, index, counter)` | `$base` = fd, `$temp` = buffer, `$work` = count | Writes exactly `$work` bytes. Carry = 0: errno (5 = EIO when the medium accepts nothing more). |

---

# Time

Unix time, date, time of day, weekday and formatting.

A date lives in an `int16` array of 8 entries (e.g. `public int16 Date[8]`): `[0]` year, `[1]` month 1..12, `[2]` day 1..31, `[3]` hour, `[4]` minute, `[5]` second, `[6]` weekday 0 = Monday … 6 = Sunday, `[7]` day of year (0 = 1 January). Valid for years 1 to 9999. Seconds before 1970 (negative values) are not supported.

| Method | Effect |
|---|---|
| `Now(_)` | Seconds since 1970-01-01 UTC in `_`. |
| `NowMs(_)` | Milliseconds since 1970-01-01 UTC. |
| `Monotonic(_)` | Milliseconds of a clock that never jumps back (time measurement, frames). |
| `SleepMs(_, solid value)` | Waits `$value` ms. |
| `ToDate(_, solid base, solid value)` | Splits Unix seconds: `$value` = seconds, `$pBase` = int16 array[8]; fills all 8 entries. |
| `FromDate(_, solid base)` | Inverse: `$pBase` = array (year … second) → `_` = Unix seconds. |
| `IsLeap(_, solid work)` | Carry = `$work` (year) is a leap year. |
| `DaysInMonth(_, solid work, solid index)` | `$work` = year, `$index` = month 1..12 → `_` = days (0 for an invalid month). |
| `DayName(_, solid work)`, `DayNameShort(...)` | Weekday 0 (Monday)..6 → `_` = pointer to the name (0-terminated, `"?"` if invalid); short = two letters (Mo, Di, …). |
| `MonthName(_, solid work)`, `MonthNameShort(...)` | Month 1..12 → name pointer (`"?"` if invalid); short = three letters (Jan, Feb, Mär, …). Names are German. |
| `Format(_, solid base, solid temp, solid work)` | Writes a date as text: `$pBase` = target buffer (≥ 20 bytes), `$pTemp` = int16 array[8], `$work` = `Time.Fmt.xxx` → `_` = length without 0. Invalid format: empty text. |
| `FormatDuration(_, solid base, solid value)` | Duration as H:MM:SS (hours unbounded): `$pBase` = buffer (≥ 28 bytes), `$value` = seconds → `_` = length. |

`enum Fmt`: `Date` (2026-10-28), `DateDE` (28.10.2026), `Time` (14:05:09), `TimeShort` (14:05), `DateTime` (2026-10-28 14:05:09), `DateTimeDE` (28.10.2026 14:05:09).

---

# Timer

Time measurement: CPU ticks and nanoseconds (Linux only: the module is `needs not ibyt_bare`; in bare-metal programs read the TSC yourself with `rdtsc`, as `apps/hordebench` does).

Start/Stop measure the time in CPU clock ticks (TSC, `rdtsc`; not nanoseconds — divided by the clock frequency in GHz it gives nanoseconds). Stop writes the duration since Start to `Timer.Result`.

```
call Timer.Start()   ...   call Timer.Stop()   prepare $base: Timer.Result call Basic.PrintInt()
```

| Method | Effect |
|---|---|
| `Timer.Start(_)` | Remembers the start tick count. |
| `Timer.Stop(_)` | `Timer.Result` = ticks since Start. |
| `Timer.Nano(_)` | Nanoseconds since a fixed point (CLOCK_MONOTONIC, one system call) in `_`. Call twice and subtract. |

*(The German page lists `Timer.Ticks`, but in the source `Ticks`, `NanoSeconds`, `StartNano` and `StopNano` are commented out; they are not available.)*

---

# Usb

USB 3 controller (xHCI): find, start, detect devices, use USB storage as drives and a USB keyboard (only with ibyt_bare and ibyt_app).

```
import <Pci.ibyt>  import <Paging.ibyt>  import <Usb.ibyt>      // libraries do not import each other
prepare $base: Space call Paging.MapAll()   // once first: the register block lies in the upper address space
call Usb.Init()           // Carry = 1: $counter = number of ports; Carry = 0: $counter = error code
call Usb.Need()           // → $counter = bytes the work area for Start needs
prepare $base: Space call Usb.Start()
call Usb.Scan()           // Carry = 1: $counter = number of detected devices (max 4)
```
`Space` for Start: 4096-aligned address below 4 GiB in mapped memory, `Need()` bytes free and reserved for the driver afterwards (e.g. 0x1000000 when `Paging.MapAll` sits at 0x800000). No interrupts, everything polling. Waiting uses counting loops over register reads and the TSC (about 20–80 ms for power-up).

Stage 1: Init finds the xHCI controller on PCI, takes it over from the BIOS (USB legacy support: BIOS semaphore cleared, SMI off), stops and resets it (HCRST) and powers the ports. Stage 2: Start runs the controller (command and event ring), resets ports with devices, assigns addresses and reads the descriptors (vendor, product, class, endpoints). Stage 3: USB mass storage as drives. Stage 4: USB keyboard (HID).

| Method | Effect |
|---|---|
| `Usb.Init` | Finds the first xHCI controller, takes over, resets, powers the ports. Carry = 1: `$counter` = number of ports. Carry = 0: `$counter` = error code. After Init the controller is halted (R/S = 0) and reset. On Intel controllers Init also switches ports from EHCI to xHCI (PCI registers 0xDC→0xD8, 0xD4→0xD0, then about 100 ms wait). |
| `Usb.Info` | `$base` = number 0..8 → `$counter` = value: 0 HCIVERSION (BCD), 1 slots, 2 ports, 3 PCI vendor \| device << 16, 4 register block base address, 5 context size (32 or 64), 6 PCI address (bus<<16 \| device<<11 \| function<<8), 7 64-bit addressing, 8 number of detected devices (after Scan). Carry = 0: no controller or wrong number. |
| `Usb.PortStatus` | `$base` = port (1..number of ports) → `$counter` = PORTSC. Bit 0 device connected, 1 port enabled, 4 in reset, 5–8 link state, 9 power, 10–13 speed (1 Full 12 Mbit/s, 2 Low 1.5, 3 High 480, 4 Super 5 Gbit/s, 5 Super+ 10), 17 connect change. |
| `Usb.Need` | → `$counter` = work-area bytes for Start. Carry = 0: Init did not run. |
| `Usb.Start` | `$base` = space → Carry = 1: controller runs. Carry = 0: `$counter` = error (2, 6, 7, 8, 9). |
| `Usb.Scan` | Walks all ports with a device and detects the devices. Carry = 1: `$counter` = number of devices (0..4). Carry = 0: `$counter` = 6 (Start did not run). A second call starts over (slots are reassigned). |
| `Usb.DevInfo` | `$base` = device (0..count−1), `$work` = field 0..10 → `$counter`: 0 port (1..), 1 speed (as PORTSC), 2 vendor id, 3 product id, 4 device class \| subclass << 8 \| protocol << 16 (class 0 = in the interface, 9 = hub), 5 interface class\|sub<<8\|protocol<<16 (08 06 50 = storage, 03 01 01 = keyboard), 6 slot number, 7 endpoint addresses Bulk-In \| Bulk-Out << 8 \| Interrupt-In << 16, 8 bulk packet sizes In \| Out << 16, 9 interrupt packet size \| interval << 16, 10 interface number \| configuration number << 8. |
| `Usb.Mount` | Sets up all detected USB storage (interface 08 06 50, sector size 512) as drives 0xE0, 0xE1, … Carry = 1: `$counter` = number of drives (0..4). Carry = 0: 6 (Scan did not run). Afterwards `Disk.SetDrive(0xE0)`, `Disk.Read`, `Disk.Write`, `Disk.Info` work on the stick. |
| `Usb.Read`, `Usb.Write` | `$index` = drive (0 = first), `$base` = sector, `$pTemp` = buffer, `$work` = number of sectors. Carry = 1: done, `$counter` = 0. Carry = 0: `$counter` = 0xAA (no such drive), 0x04 (past the end) or 0x100 + status/completion code of the USB transfer. **Write overwrites without asking.** |
| `Usb.DiskSize` | `$index` = drive → Carry = 1: `$counter` = number of sectors, `$value` = 512. |
| `Usb.KeyStart` | Sets up the first USB keyboard (interface 03 01 01, boot protocol). Afterwards `Keyboard.TryKey`/`GetKey` also deliver its keys (layout, Shift, AltGr as with PS/2). Call after Scan. Carry = 1: `$counter` = device number. Carry = 0: 6 (Scan did not run), 10 (no keyboard), 11 (setup failed). No key repeat; a second keyboard is not served. |

Error codes (Init/Start): 1 no xHCI controller found, 2 register block not mapped (call `Paging.MapAll` first), 3 controller does not halt (timeout), 4 controller reset hangs, 5 BAR0 unusable (I/O BAR, 0, or controller does not answer), 6 Start: Init did not run or space wrong (not 4096-aligned or above 4 GiB), 7 Start: controller page size not 4 KiB or too many scratchpad buffers, 8 Start: controller does not start, 9 Start: the first command (No-Op) is not answered.

How the keyboard connects: `KeyStart` registers a polling routine at 0x4CA0. `Keyboard.TryKey` calls it when no scan code is ready; it converts key reports to scan codes (set 1) into a ring at 0x4C60, from which TryKey reads them like PS/2 bytes. A program under ibytBMS that already started USB therefore gets the USB keyboard without its own Usb code.

**Limits and notes (source):** only xHCI (class 0C0330), the first controller found; machines with only EHCI/UHCI (before about 2012) are not served. Devices must hang directly on the controller; a hub is detected (class 9) but its ports are not served. After Init the controller belongs to the driver: the BIOS can no longer read USB sticks (INT 13h); when the system runs from a USB stick, remember the BIOS drives beforehand and redirect with `Disk.Redirect` (ibytBMS does this at start). Storage: only 512-byte sectors and 32-bit LBA; no stall/reset recovery. Commands and transfers wait 1 to 2.5 s for an answer. The register block is read only with dword accesses. Scratchpad buffers are built in but not yet verified on real hardware. QEMU with `-machine q35` does not start an ibyt_bare image yet (use the default machine `pc`). Tested in QEMU (`qemu-xhci`, `usb-kbd`, `usb-storage`); **not yet on real hardware.** Examples: `apps/usbinfo`, `apps/usbkey`, `apps/usbdisk` (the last one **writes to the drive**).

---

# Vbe

Set the graphics mode of the video card (VESA BIOS Extensions; only with ibyt_bare and ibyt_app).

List modes, find and switch on a mode with a linear frame buffer, go back to text mode. Afterwards draw with Gfx (or yourself: pixel = address `Frame + y * Pitch + x * 4`). The video BIOS knows the modes but only in 16-bit mode; Vbe calls it through Bios (INT 10h, AX=4F00h..4F02h). The frame buffer usually lies above 1 GiB (e.g. 0xFD000000), so `Paging.MapAll` must have been called (`Gfx.Open` does it itself). **A program must call `Vbe.TextMode` before it ends**, otherwise the screen stays in graphics mode. Modern UEFI machines without BIOS compatibility (CSM) have no VBE. Vbe uses the first 1024 bytes of the Bios exchange buffer (0x70000): answer block 0x70000, mode info 0x70200, copy of the mode list 0x70400. A mode counts as usable only with bit 0 (supported), bit 4 (graphics), bit 7 (linear frame buffer) and, above 8 bits per pixel, memory model "direct colour".

| Method | Effect |
|---|---|
| `Vbe.Detect` | Asks the card for VBE → Carry = 1: `$counter` = version (0x0200 = 2.0, 0x0300 = 3.0). Copies the mode list to 0x70400. |
| `Vbe.ListMode` | `$base` = number (0-based) → Carry = 1: `$counter` = mode number. Carry = 0: end of list (or Detect missing). |
| `Vbe.ModeInfo` | `$base` = mode → Carry = 1: usable graphics mode; `$counter` = width, `$value` = height, `$unit` = bits per pixel. Mode info is then at 0x70200. |
| `Vbe.FindMode` | `$base` = width, `$work` = height, `$temp` = bits per pixel → Carry = 1: `$counter` = mode number. Carry = 0: no mode with exactly these values (after Detect). |
| `Vbe.SetMode` | `$base` = mode → switches on the mode with a linear frame buffer. Carry = 1: on, `Frame`, `Pitch`, `Width`, `Height`, `Bpp`, `Shifts` are ready. Carry = 0: unusable or refused; the screen stays in the old mode. |
| `Vbe.TextMode` | Back to text mode 80x25 (BIOS mode 3); clears the screen. |
| `Vbe.Font` | Asks the BIOS for the built-in 8x16 font → `$counter` = address of 256 characters of 16 bytes (one byte per row, bit 7 = left pixel), 0 if the BIOS does not provide it. The table lies in ROM below 1 MiB. |
| `Vbe.Frame` | → `$counter` = frame buffer address (0: no graphics mode). |
| `Vbe.Pitch`, `Vbe.Width`, `Vbe.Height`, `Vbe.Bpp` | → `$counter` = bytes per row / width / height / bits per pixel. |
| `Vbe.Shifts` | → `$counter` = bit position of red, `$value` = green, `$unit` = blue within the pixel. |

---

# Vulkan

GPU compute through the system library `libvulkan.so.1` (Linux, `extern`; ibyt-66). Unlike GpuI915 (kernel directly, Intel Haswell only), this library talks to the Vulkan loader, so any card with a Vulkan driver (Intel, AMD, NVIDIA, also software like `llvmpipe`) works. The program is linked dynamically and needs `libvulkan1` and the card's driver (Ubuntu: `sudo apt install libvulkan1 mesa-vulkan-drivers`). `extern "libvulkan.so.1"` is already in the library. Import: `Basic`, `Vulkan`.

| Method | Input | Effect / result |
|---|---|---|
| `Init` | | Loads Vulkan, creates an instance. `$counter` = number of devices (1..8). |
| `DeviceInfo` | `$base` = device number | `$counter` = type (1 integrated GPU, 2 discrete, 3 virtual, 4 CPU/software), `$work` = vendor id, `$temp` = pointer to the name (0-terminated, valid until the next DeviceInfo). |
| `Select` | `$base` = device number | Selects the device, finds a compute queue, creates shader, pipeline, descriptors, command buffer. |
| `Alloc` | `$base` = bytes | Creates a buffer visible and coherent for CPU and GPU; `$counter` = handle (1..8). |
| `Pointer` | `$base` = handle | `$counter` = address of the buffer in CPU memory (the CPU reads and writes directly). |
| `Mix` | `$base` = input handle, `$temp` = output handle, `$work` = count, `$index` = rounds (1..16) | The GPU reads the numbers, mixes each over the rounds, writes the result; waits for the end. Same function as `GpuI915.Mix`. Count 1..4 194 240 (at most 65535 groups of 64). |
| `Close` | | Releases the instance. |

All methods have the full register list; Carry = 1 success; Carry = 0: `$counter` = error: 1..255 is the Vulkan result without sign (9 = `VK_ERROR_INCOMPATIBLE_DRIVER`, 3 = out of memory, …); 1000 no Vulkan device, 1001 invalid device number, 1002 no compute queue, 1003 no visible memory, 1004 too many buffers (max 8), 1005 wrong handles or values.
Limits: at most 8 devices, 8 buffers, one task (`Mix`); no custom shaders yet (the `Spirv` field is fixed); buffer lengths are not checked against the count. The Haswell driver `hasvk` (Mesa) reports "Haswell Vulkan support is incomplete"; compute still worked on an Intel HD 4600 (2026-11-01): correct result, 1 round 1838 µs, 16 rounds 7207 µs. On systems without Vulkan the program does not start (loader: "cannot open shared object file"). Example: `apps/vkvec/Main.ibyt`.

---

# FatWrite

Save files to FAT drives (FAT12, FAT16, FAT32; with ibyt_bare and ibyt_app). *(In the library source and used by ibytBMS; the German module list does not have a page for it yet.)*

```
import <Disk.ibyt>  import <Fat.ibyt>  import <FatWrite.ibyt>     // Fat.Mount before, as for reading
prepare $pBase: "/text/note.txt", $pTemp: data, $work: bytes call FatWrite.Save(solid base, solid work, solid temp, solid value, solid unit, focus counter)
```
Writes a file to the partition mounted with Fat: an existing file is replaced, a new one is created (short 8.3 name or long name with short-name alias, as Windows/Linux do). ASCII names only. Time stamps come from the computer's clock (CMOS). When replacing, new clusters are allocated and written first, then the entry is switched, and finally the old clusters are freed; on an error before that the old file stays untouched. Buffers below 1 GiB. Affects all FAT copies. FSInfo (FAT32) is set to "unknown". Clobbers only rax, rcx, rdx, rsi, rdi, r11 and `$counter`. After saving no file or directory is open any more.

| Method | Effect |
|---|---|
| `FatWrite.Save` | `$pBase` = path, `$pTemp` = data, `$work` = byte count. Carry = 1: saved. Carry = 0: `$counter` = error. |
| `FatWrite.Delete` | `$pBase` = path of a file or empty folder → deletes it. Errors as Save plus 17 = folder not empty, 13 = root/no name, 14 = read-only. |
| `FatWrite.Mkdir` | `$pBase` = path of the new folder (the parent must exist) → creates it (with `.` and `..`). Errors as Save plus 16 = exists already. |

Save errors: 1 read error, 2 path (folder) not found, 3 target is a directory or a part before it is not, 8 nothing mounted, 10 disk full, 11 write error, 12 directory full, 13 name not allowed, 14 file is read-only, 15 short name already taken (too many similar names).

---

# Trap

Watchpoint: observe memory (only with ibyt_bare and the directive `ibyt_trap`). Source: `library/Trap.ibyt` with `library/TrapBare.inc`; full description in `claude/Ibyt-126-Trap.md`.

With `ibyt_trap` the program gets an exception handler (IDT vectors 0–31) that shows RIP, error code and all registers on screen and COM1 and halts. `Trap` adds the four x86 debug registers (DR0–DR3): each can watch an address and halt as soon as the program writes (or reads) there, at no run-time cost. The halt comes as exception 1; the handler shows RIP (the instruction **after** the access), DR6, the watched address and all registers. This finds in one step who destroys a variable.

| Method | Effect |
|---|---|
| `Trap.Watch(solid base, solid work, solid temp)` | `$pBase` = variable, `$work` = size 1, 2, 4 or 8 bytes (address must be divisible by the size), `$temp` = mode: 1 = halt on write, 3 = halt on write or read. Carry = 1: watchpoint set. Carry = 0: bad input, all four in use, or compiled without `ibyt_trap`. |
| `Trap.Clear(_)` | All watchpoints off. |

After the halt the machine stands (as with any exception); the watchpoints are then off. Clobbers rax, rcx, rdx, rsi, r11, DR0–DR3, DR6, DR7. Known limit: a double fault (e.g. a broken stack) is not caught yet (TSS/IST would be needed).

---

# Appendix A — Files in `library/` that are not modules

`BootBare.inc` (boot stage for ibyt_bare), `BiosThunk.inc` and `AppBios.inc` (real-mode switching for ibyt_bare and ibyt_app), `TrapBare.inc` (exception handler), `Build.ibyt` (used by the compiler), `Core.ibyt` (internal). `Main.ibyt` in the library folder is the ibytWriter tool (writes a boot image to a USB stick), not a library.

# Appendix B — Documentation differences noted while writing this reference (for the Version 1 bug list)

The English text follows the source files; where the German module pages disagree, the pages should be regenerated:

1. `Gfx.md` lists 12 methods; the source has 29 (missing: `BackOff, BackOn, BackSize, Blit, Circle, Disc, GetPixel, Key, KeyOff, Number, OpenBest, Present, Rect, SrcWidth, TextBack, TextBackOff, TextScale, TriFill`).
2. `ConsoleGfx.md` misses `BufferOn/BufferOff/Present`, `Collide/CollideAny/CollideWall`, `FillRect/Line/Rect`, `GetPoint`, `ShadowOn/ShadowOff`, `TrackOn/TrackOff`; the Status methods appear only in the prose.
3. `Paging.md` misses `Paging.Wc`; `Play.md` misses `Play.Keys`; `Timer.md` lists `Timer.Ticks`, which is commented out in the source (no `NanoSeconds`, `StartNano`, `StopNano` either).
4. `Disk.md` notes still say "no writing / only the boot drive"; `Keyboard.md` "Grenzen" still says a USB driver is missing. Both are outdated (Write, SetDrive, Redirect, Usb.KeyStart exist).
5. `FatWrite` has no `.md` page and is missing in `library/README.md`; `README.md` counts for Gfx (12) and some others are out of date.
6. `Heap.md` still says "draft, not yet run through the ibyt compiler" (source comment).
7. Several methods have no source comment (`Basic.PrintInt`, `Basic.PrintFl`, `Math.Sin/Cos/Tan/Atan/Log2/Log10/Sqrt`, most of `IO`, `Http.Get/Post/...`); their behaviour is given here from their names, signatures and neighbouring documentation.
8. `Trap.ibyt` and `TrapBare.inc` are in the project (`library/`), but the local working copy of `library/` used for this text did not contain them; check that the master folder has them.
