# Mouse

**PS/2 mouse (and notebook touchpad in PS/2 mode): position, buttons and clicks without an operating system (ibyt_bare, ibyt_app, ibyt_efi).**

## Include

```
import <Mouse.ibyt>
```

Call: `call Mouse.Method(...)` (register lists and effects are given at the methods below).

## Overview

```text
Purpose:    Position and buttons of the mouse for games and for the Ui module (buttons). Mouse has no picture of its own:
            the cursor is drawn by Ui.End.
Method:     The PS/2 controller (ports 0x60 and 0x64) is polled, no interrupt. A mouse packet has 3 bytes (buttons, dx, dy). Mouse and keyboard
            share the same output port of the controller, so a mouse byte can arrive while the keyboard is read. Mouse.Init therefore tells
            Keyboard.TryKey to hand every mouse byte over (Keyboard.SetMouseHook); Poll reads the rest. Call Poll (or Ui.Begin) every round.
Usage:      import <Keyboard.ibyt>  import <Mouse.ibyt>
            prepare $base: width, $work: height call Mouse.Limit(keep base, keep work)       the pointer stays inside the screen, starts in the middle
            call Mouse.Init(focus counter, item, admin)                                       → Carry = 1: mouse found and switched on
                                                                                                 Carry = 0: $counter = 1 no PS/2 controller, 2 no mouse answers
            prepare $base: 0 to 9 call Mouse.Speed(keep base)                                 pointer speed (default 3, 0 = no acceleration)
            call Mouse.Poll(_)                                                                reads all waiting mouse bytes and updates the state
            call Mouse.X(focus counter)   call Mouse.Y(focus counter)                         position in pixels (0, 0 = top left)
            call Mouse.Buttons(focus counter)                                                 buttons now: bit 0 left, bit 1 right, bit 2 middle
            call Mouse.Edges(focus counter)                                                   → bits 0 to 2 = buttons pressed since the last call,
                                                                                                 bits 8 to 10 = buttons released since the last call; clears them
            call Mouse.PressPos(focus base, focus work)                                       position where the left button was pressed the last time
Errors:     see Init. A USB mouse is not supported yet (only PS/2); many notebook touchpads work as PS/2 mouse.
Notes:      Tested in QEMU and on one real computer (PS/2 mouse) by the author. USB mice and I2C touchpads are not covered.
```

## Methods

### `Mouse.Limit(keep base, keep work)`

*asm method*  ·  prepare `$base@Width, $work@Height`

```text
Limit: $base = width, $work = height of the screen; the pointer goes to the middle. Changes: nothing else.
```

### `Mouse.Init(focus counter, item, admin)`

*asm method*

```text
Init: switches the mouse on. Carry = 1: ok. Carry = 0: $counter = 1 no PS/2 controller, 2 no mouse.
```

### `Mouse.Poll(_)`

*asm method*

```text
Poll: reads all mouse bytes that are waiting. A byte of the keyboard stays where it is (Keyboard.TryKey reads it). Changes: rax, rcx, rdx.
```

### `Mouse.Speed(keep base)`

*asm method*  ·  prepare `$base@Speed`

```text
Speed: $base = 0 to 9: how fast the pointer moves. 0 = exactly the counts of the mouse, 3 = default, 6 = fast. Changes: nothing.
```

### `Mouse.X(focus counter)`

*asm method*

```text
X: → $counter = x position of the pointer in pixels (0 = left edge).
```

### `Mouse.Y(focus counter)`

*asm method*

```text
Y: → $counter = y position of the pointer in pixels (0 = top edge).
```

### `Mouse.Buttons(focus counter)`

*asm method*

```text
Buttons: → $counter = buttons held now: bit 0 left, bit 1 right, bit 2 middle.
```

### `Mouse.Edges(focus counter)`

*asm method*

```text
Edges: bits 0 to 2 = pressed since the last call, bits 8 to 10 = released. Clears both.
```

### `Mouse.PressPos(focus base, focus work)`

*asm method*

```text
PressPos: → $base = x, $work = y where the left button was pressed the last time.
```

## Example

```
// MouseTest - prints the position when the left mouse button is pressed (ibytBMS program, text mode). Esc ends the program.
ibyt_app
import <BasicBare.ibyt>
import <Keyboard.ibyt>
import <Mouse.ibyt>

Start{
    call Keyboard.Init(_, admin)
    prepare $base: 640, $work: 480 call Mouse.Limit(keep base, keep work)
    call Mouse.Init(focus counter, item, admin)
    goto_flag carry Ready
    prepare $pBase: "no PS/2 mouse" call BasicBare.OutLine(keep base, item)
    exit
    ->Ready
    prepare $pBase: "move the mouse, press the left button, Esc ends" call BasicBare.OutLine(keep base, item)
    ->Loop
    call Mouse.Poll(_)
    call Mouse.Edges(focus counter)
    $base: $counter
    $base &: 1
    if ($base = 1){ goto Click }
    ->Key
    call Keyboard.TryKey(_, focus base, item, admin)
    goto_flag not_carry Loop
    if ($base = 27){ exit }
    goto Loop
    ->Click
    prepare $pBase: "pressed at x = " call BasicBare.Print(keep base, item)
    call Mouse.X(focus counter)
    $base: $counter
    prepare $base call BasicBare.PrintInt(keep base, item)
    prepare $pBase: ", y = " call BasicBare.Print(keep base, item)
    call Mouse.Y(focus counter)
    $base: $counter
    prepare $base call BasicBare.PrintInt(keep base, item)
    prepare $pBase: "" call BasicBare.OutLine(keep base, item)
    goto Key
}
```

Tested in QEMU (simulated mouse): the program prints for example `pressed at x = 434, y = 300`.

## Pitfall

Call `Mouse.Poll` (or `Ui.Begin`) every round, otherwise the pointer stands still. The keyboard and the mouse share one port: read keys with `Keyboard.TryKey` as usual, it hands mouse bytes over to `Mouse`. A mouse packet with an overflow is ignored. USB mice and I2C touchpads are not supported yet. `Mouse.Init` needs `Keyboard.Init` first.

