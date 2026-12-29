# Input

**Key state for BareMetal games, independent of the frame rate (only ibyt_bare; needs Keyboard and Clock).**

## Include

```
import <BasicBare.ibyt>
import <Keyboard.ibyt>
import <Bios.ibyt>
import <Paging.ibyt>
import <Vbe.ibyt>
import <Gfx.ibyt>
import <Clock.ibyt>
import <Game.ibyt>
import <Input.ibyt>
```

Call: `call Input.Method(...)` (register lists and effects are given at the methods below). Input works together with Game (`Game.Tick`, `Game.Due`).

## Overview

```text
Purpose:    Games that poll the keys only once per frame react sluggishly or keep running old key sequences after the release.
            Input remembers for each game key the real state (pressed / released) and the time of the last change (Clock.Ms).
            The repeat characters of the keyboard do not count. A release takes effect at once. A short tap between two polls is not
            lost: it gives exactly one step.
Bits:       1 left, 2 right, 4 up, 8 down, 16 space bar, 32 Esc, 64 Enter, 128 P, 256 B or 0 (the same as Game.GK_).
Notes:      The PS/2 controller delivers each byte only about 1 ms after the previous one. While a key is held the keyboard sends about
            60 bytes per second (E0 4B per repeat), so a backlog builds up that runs on long after the release. Sample therefore waits up to about
            1.5 ms for the next byte after every byte; without keyboard traffic this costs nothing. Measured on a notebook (33 ms per frame):
            without this waiting time a paddle kept running for seconds after a long hold, with it it stops at once.
            Safeguard against a lost release: if the keyboard has demonstrably repeated and no character arrives for a held key for 150 ms
            (before the first repeat 1.1 s), the key counts as released (Stat number 6 counts how often that was necessary).
Limits:     The state comes from Keyboard.Down. Sample reads the raw byte ring (Keyboard.keyboardPri8+7) and therefore needs the current Keyboard.ibyt.
            Real interrupts (IRQ1 / USB-MSI) are not implemented yet; Sample polls.
Tested:     Brix in QEMU (hold, release, direction change, 3 taps = 3 steps) and on a notebook with a PS/2 keyboard (long hold, fast direction change).
```

## Methods

### `Input.Sample(base, item, admin)`

*asm method*

```text
Sample: empties the keyboard and updates the state and the time of the five game keys (left, right, up, down, space bar). Call it as often as possible,
also while waiting for the next frame. After every received byte it waits up to about 1.5 ms for the next one (see the notes). Changes: base and the scratch registers.
```

### `Input.Dir(focus base)`

*asm method*

```text
Dir: $base = -1 (left), 0 or +1 (right). Held or tapped; if both keys are down the newer one wins. Consumes the press memory of left/right.
```

### `Input.Take(focus base, focus counter)`

*asm method*

```text
Take: $base = events since the last Take (bits like Game.Poll: 4 up, 8 down, 16 space bar, 32 Esc, 64 Enter, 128 P, 256 B/0),
$counter = last character (0 = none). Left and right belong to Dir, they are not in Take.
```

### `Input.Held(focus base)`

*asm method*

```text
Held: $base = keys held right now (1 left, 2 right, 4 up, 8 down, 16 space bar).
```

### `Input.Clear(_)`

*asm method*

```text
Clear: forgets everything (for example after a menu).
```

### `Input.Stat(focus base)`

*asm method*  ·  prepare `$base@Number`

```text
Stat: measured values for a display. $base = number, the result comes back in $base:
0 characters, 1 presses, 2 releases, 3 largest batch per Sample, 4 current batch, 5 keyboard repeated, 6 safeguards (lost release replaced).
```

## Example

```
ibyt_bare
import <BasicBare.ibyt>
import <Keyboard.ibyt>
import <Bios.ibyt>
import <Paging.ibyt>
import <Vbe.ibyt>
import <Gfx.ibyt>
import <Clock.ibyt>
import <Game.ibyt>
import <Input.ibyt>

Start{
    $temp@Space: 0x800000
    prepare $temp@Space
    call Gfx.OpenBest(base, temp, work, counter, value, unit, item, admin)
    goto_flag not_carry NoMode

    $base@Buffer: 0x2000000
    prepare $base@Buffer
    call Game.Init(keep base)

    $base: 100                                       // the square (x in xmm2)
    $xmm2: $base

    ->Loop->
        call Input.Sample(_, base, item, admin)      // read the keyboard
        call Input.Take(_, focus base, focus counter)
        $base &: Game.GK_ESC                         // Esc ends the program
        compare ($base != 0) goto_true End

        call Input.Dir(_, focus base)                // -1, 0 or +1
        $base *: 8
        $temp: $xmm2
        $temp +: $base
        $xmm2: $temp

        $base@Rgb: 0x203060                          // background
        prepare $base@Rgb
        call Gfx.Color(keep counter)
        call Gfx.Clear(keep base, keep work, keep temp, keep value)

        $base@Rgb: 0xFFD000                          // square 32 x 32
        prepare $base@Rgb
        call Gfx.Color(keep counter)
        $base@X: $xmm2
        $work@Y: 100
        $temp@Width: 32
        $value@Height: 32
        prepare $base@X, $work@Y, $temp@Width, $value@Height
        call Gfx.Fill(keep base, keep work, keep temp, keep value, keep unit, keep counter, item, admin)

        $base@Fps: 60                                // show the image, do the waiting ourselves
        prepare $base@Fps
        call Game.Tick(keep base)
        ->Wait->
            call Input.Sample(_, base, item, admin)  // keep reading while we wait: no key is lost
            call Clock.Pump(keep base)
            call Game.Due(focus counter)
            compare ($counter = 0) goto_true Wait↑
        goto Loop↑

    ->End->
        call Gfx.Close(_)
        exit

    ->NoMode->
        $pBase@Text: "no graphics mode\n"
        prepare $base@Text
        call BasicBare.Print(keep base, item)
}
```

## Use in a program (steering without delay)

`Input` is for steering: `Dir` gives -1, 0 or +1 at once, a release stops the movement in the same frame, and a short tap is exactly one step. Use `Game.Poll` only for menu keys. The complete program with a wall and collision is in the section "Use in a program" of Game; the important lines are:

```text
call Input.Sample(_, base, item, admin)          // at the start of every frame ...
call Input.Dir(_, focus base)                    // ... -1 / 0 / +1
...
call Game.Tick(keep base)                        // show the frame, then wait in a loop:
->Wait   call Input.Sample(...)   call Clock.Pump(keep base)   call Game.Due(focus counter)   compare ($counter = 0) goto_true Wait↑
```

## Pitfall

Do not call `Input.Sample` only once per frame: the keyboard delivers its bytes over the whole frame time, so call it again and again while you wait for the next frame (see the example). Use `Input` for steering (`Dir`, `Held`) and `Game.Poll` only for menus.
