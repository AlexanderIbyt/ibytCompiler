# Keyboard

**PS/2 and USB keyboard without an operating system (ibyt_bare; also after Efi.Boot under ibyt_efi; use together with BasicBare).**

## Include

```
import <Keyboard.ibyt>
```

Call: `call Keyboard.Method(...)` (register lists and effects are given at the methods below).

## Overview

```text
Reads the keyboard controller directly (ports 0x60 data, 0x64 status), without interrupts (polling).
Converts scancodes (set 1, as BIOS and QEMU deliver them) to characters: Shift, Caps Lock, AltGr, number pad.
Layouts: 0 = US (default), 1 = German. Character set like the VGA text mode (CP437): ä ö ü ß are at 0x84, 0x94, 0x81, 0xE1.
Characters are 1..255. Special keys (arrows, Home, End, Del, Page) return codes from 256, so that no printable character
is lost (for example § on code 21). Enter, backspace, Tab and Esc are the normal control characters 10, 8, 9, 27.
Usage:  import <BasicBare.ibyt>  import <Keyboard.ibyt>   call Keyboard.Init()   call Keyboard.GetKey()
```

## USB keyboard

After `Usb.KeyStart` (library Usb) `TryKey` and `GetKey` also return the keys of a USB keyboard: the USB driver puts scancodes into a ring at 0x4C60, `TryKey` reads it before the PS/2 port. Layout, Shift, AltGr and special keys apply the same way. Without a PS/2 controller (port 0x64 reads 0xFF) only USB remains.

## Key codes

| Key | Code | Define |
|---|---|---|
| Backspace, Tab, Enter, Esc | 8, 9, 10, 27 | `KB_BACKSPACE`, `KB_TAB`, `KB_ENTER`, `KB_ESC` |
| Arrow up, down, left, right | 256, 257, 258, 259 | `KB_UP`, `KB_DOWN`, `KB_LEFT`, `KB_RIGHT` |
| Home, End, Page up, Page down, Del | 260, 261, 262, 263, 264 | `KB_HOME`, `KB_END`, `KB_PGUP`, `KB_PGDOWN`, `KB_DELETE` |
| everything else | 1..255 | character in the PC character set (CP437), for example ä = 132, ö = 148, ü = 129, ß = 225 |

Modifier keys (Shift, Ctrl, Alt, Caps Lock) return no code themselves. Caps Lock affects a..z only.

## Example

Read a line (Enter ends it, Backspace deletes). Compiled and run in QEMU (BIOS): after `Al`, `ex`, two Backspaces and `xander` the screen shows `Your name: Alxander` and `Hello, Alxander!`.
Not yet run on real hardware with this exact program; the PS/2 keyboard itself works on a notebook (see Findings).

```
ibyt_bare
import <BasicBare.ibyt>
import <Keyboard.ibyt>

byte Name[32]                                      // the typed line, ends with a zero byte

// ReadLine - reads a line into Name: Enter ends it, Backspace deletes the last character, Esc empties the line
// $counter = number of characters
private methode ReadLine(_, focus counter, base, temp, index, item, admin, work, value, unit){
    $counter: 0
    ->Next
        call Keyboard.GetKey(_, focus base)
        compare($base > 255) goto_true Next↑           // arrows and so on: ignore
        compare($base = 10) goto_true Done↓
        compare($base = 8) goto_true Back↓
        compare($base < 32) goto_true Next↑            // other control characters
        compare($counter >= 31) goto_true Next↑        // line is full
        $pTemp: Name
        $pTemp[$counter]: $base
        $counter++
        prepare $base
        call BasicBare.PutChar(keep base, item, admin)
        goto Next↑
    ->Back
        compare($counter = 0) goto_true Next↑
        $counter--
        $base: 8
        prepare $base
        call BasicBare.PutChar(keep base, item, admin)
        goto Next↑
    ->Done
        $pTemp: Name
        $pTemp[$counter]: 0
}

Start{
    call Keyboard.Init(_, admin)
    prepare $pBase: "Your name: "
    call BasicBare.Print(keep base, item)
    call ReadLine(_, focus counter, base, temp, index, item, admin, work, value, unit)
    prepare $pBase: "\nHello, "
    call BasicBare.Print(keep base, item)
    prepare $pBase: Name
    call BasicBare.Print(keep base, item)
    prepare $pBase: "!\n"
    call BasicBare.Print(keep base, item)
    ->Stop
    goto Stop↑
}
```

`TryKey` does not wait: Carry = 1 means "key there", Carry = 0 "nothing pressed" (for loops that do something else on the side).

## Use in a program (a game loop that reads the keyboard)

A game does not wait for a key. Every frame it calls `TryKey` (which also keeps the state for `IsDown`), then asks the keys it needs with `IsDown`: arrow keys move, Space shoots, Esc ends. Menus and text input use `GetKey` as in the example above.

Compiled and run in QEMU: while the left arrow is held (`sendkey left 600`) the screen fills with `L`, after Esc `bye` appears. (The loop is very fast: add a delay or a frame timer in a real game.)

```
ibyt_bare
import <BasicBare.ibyt>
import <Keyboard.ibyt>

Start{
    call Keyboard.Init(_, admin)
    prepare $pBase: "Hold the left arrow, Esc ends.\n"
    call BasicBare.Print(keep base, item)
    ->Frame
        call Keyboard.TryKey(_, focus base, item, admin)     // refreshes the key state
        prepare $base: 203                                   // arrow left (75 + 128)
        call Keyboard.IsDown(keep base)
        goto_flag carry GoLeft↓
        goto Esc↓
        ->GoLeft
            $base: 76                                        // letter L
            prepare $base
            call BasicBare.PutChar(keep base, item, admin)
        ->Esc
        prepare $base: 1                                     // Esc
        call Keyboard.IsDown(keep base)
        goto_flag not_carry Frame↑
    prepare $pBase: "\nbye\n"
    call BasicBare.Print(keep base, item)
    ->Stop
    goto Stop↑
}
```

For several keys at the same time or while a key is held, use `Input.Sample` (see Findings from real hardware).

## Pitfall

`TryKey` and `GetKey` and `RawNext` empty the same buffer: never mix `RawNext` with them. `IsDown` is only right if `TryKey` (or `GetKey`, or `Game.Poll`) runs every frame; a loop that calls it rarely sees old states.
Special keys return codes from 256: `PutChar` with such a code prints rubbish, so test `$base > 255` first as in the example. Without `Keyboard.Init` the layout is US and the buffer may hold old bytes.

## Limits

- PS/2 (ports 0x60 and 0x64) and, after `Usb.KeyStart`, USB keyboards (see above). A USB keyboard on a computer without a PS/2 controller works only with the USB driver started; on BIOS computers "USB Legacy Support" in the BIOS setup mirrors a USB keyboard as PS/2 too.
- No interrupts, no keyboard buffer: whoever polls too rarely loses keys.
- The tables are in the source text (`db` lines at the end of `TryKey`) and are generated with `tools/gen_keytab.py`. More layouts: extend the script, insert the tables again, `imul eax, eax, 384` stays (3 × 128 bytes per layout).

## Methods

### `Keyboard.Init(_, admin)`

*asm method*

```text
Empties the keyboard buffer, switches the keyboard on and takes over the layout that ibytBMS (layout us|de) left at 0x4C11
(default US). Call once at the start of the program.
```

### `Keyboard.SetLayout(keep base)`

*asm method*  ·  prepare `$base@Layout`

```text
$base = 0 (US) or 1 (German): switches the keyboard layout. Other values are ignored.
```

### `Keyboard.Reboot(_)`

*asm method*

```text
Restart of the computer. Does not return. Three ways are tried one after the other, because not every computer responds to all of them:
1. reset line through the keyboard controller (port 0x64, command 0xFE; wait beforehand until the controller is ready),
2. reset register of the chipset (port 0xCF9: 0x02, then 0x06; modern notebooks and mainboards),
3. triple fault of the CPU (load an empty IDT and trigger an interrupt): this forces a reset.
```

### `Keyboard.TryKey(_, focus base, item, admin)`

*asm method*

```text
Gets a key without waiting.
Carry = 1: $base = character (1..255, CP437) or special key (from 256, KB_...). Carry = 0: nothing pressed.
Release, Shift, Ctrl, Alt and unknown keys return no character (the method keeps reading then).
Changes: rax, rcx, rdx, rsi, rdi, r11.
```

### `Keyboard.GetKey(_, focus base)`

*asm method*

```text
Waits for a key. $base = character (1..255) or special key (from 256, KB_...), Carry always 1.
Changes: rax, rcx, rdx, rsi, rdi, r11.
```



### `Keyboard.IsDown(keep base)`

*asm method*  ·  prepare `$base@Scancode`

```text
IsDown: $base = scancode → Carry = 1: the key is pressed right now. Extended keys (arrows, Home, End, ...) have +128:
arrow left 203, right 205, up 200, down 208. Space bar 57, Esc 1, Enter 28, P 25.
The state is maintained by TryKey (also for USB keyboards): the game loop must call TryKey (or Game.Poll) every frame. Changes: rax.
```

### `Keyboard.RawNext(_, focus base, focus counter)`

*asm method*

```text
Debugging: gets the next raw byte of the keyboard without any processing (no Shift, no character, no prefix handling).
Source like TryKey: first the USB ring, then the PS/2 controller. Carry = 1: $base = byte, $counter = 1 if it came from the mouse channel (touchpad), otherwise 0.
Carry = 0: nothing there. Do not use together with TryKey (both empty the same buffer). Used by apps/keylog.
```

### `Keyboard.Raw(_, focus base)`

*asm method*  ·  prepare `$base@Back`

```text
Debugging: $base = 0..7 returns the n-th last raw byte that TryKey read (0 = newest); $base = 8 the number of discarded mouse bytes.
For this TryKey keeps a ring of eight bytes (field RawPos in keyboardPri8, offset 7). Input.Sample reads this state to see whether more bytes are still arriving.
```

## Findings from real hardware (notebook, PS/2)

- The release arrives as a byte of its own (left: `E0 4B` press and repeat, `E0 CB` release). It is lost only if the controller is not emptied thoroughly.
- The controller delivers about one byte per ms. A read step that stops only when nothing is ready fetches only one or two bytes per frame; while a key is held (about 60 bytes per second) a backlog builds up that keeps running after the release. Games should use `Input.Sample`, which waits briefly for the next byte after every byte.
