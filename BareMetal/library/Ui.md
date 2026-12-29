# Ui

**Layers, rows, buttons, a bottom panel and question boxes with mouse for BareMetal (ibyt_bare, ibyt_app, ibyt_efi; graphics mode, 32 bits per pixel).**

## Include

```
import <Ui.ibyt>
```

Call: `call Ui.Method(...)` (register lists and effects are given at the methods below). Needs `Gfx`, `Keyboard` and `Mouse`.

## Overview

```text
Purpose:    A program places text and buttons on the screen and asks "was it clicked?". No tables, no callbacks, no objects: every round the
            program draws everything again ("immediate mode"), and every Ui.Button call draws one button and reports the click.
            Like an HTML button, but the program decides what happens: a click is a Carry = 1 in the program.
            On top of that: layers (each fills the whole screen, up to 8, number 0 is the main layer), a panel at the bottom edge with
            one button per open layer (and a Quit button), a title bar with a close button X on every layer except 0, and small
            question boxes (Message, Ask, Ask3). Content is placed by rows (TextRow, ButtonRow, NumberRow) or by pixel (Label, Button, ButtonBox).
Method:     Ui.Begin reads the mouse once per round, clears the screen and draws the title bar. The program asks Ui.Layer which layer is
            shown and draws the content of that layer. Ui.End draws the panel, the question box and the mouse arrow into the back buffer and
            shows only the rows of the picture that changed (the screen memory is slow). A click counts when the left button is released
            over the button and was also pressed over it (like in a web page). A click on the X closes the layer, a click on a panel
            button shows that layer, a click on Quit is reported by Ui.Quit; the program itself is never closed by Ui.
            While a question box is open, nothing else reacts to the mouse.
Usage:      import <Gfx.ibyt>  import <Keyboard.ibyt>  import <Mouse.ibyt>  import <Ui.ibyt>   (the same in ibyt_app, ibyt_img and ibyt_efi)
            1. Open the graphics mode as always (Gfx.OpenBest, Gfx.Open, Gfx.Init, or after Efi.Boot Gfx.Init).
            2. prepare $base: buffer call Ui.Init(base, work, counter, item, admin)
               buffer = free, mapped memory with twice Gfx.BackSize bytes (2 * width * height * 4): the picture and a copy of the screen.
               → Carry = 1: ready.  Carry = 0: $counter = 1 no back buffer (graphics mode not open), 2 no PS/2 mouse.
            3. Optional: prepare $base: 0, $pTemp: "Main window" call Ui.Open(keep base, keep temp)   names the main layer (default "Main").
            4. In the program loop:
               prepare $base: 0x203040 call Ui.Begin(base, work, temp, value, unit, counter, index, item, admin)    mouse read, screen cleared to the color
               call Ui.Layer(focus counter)                                                                         → $counter = layer to draw (0 to 7)
               prepare $base: 0, $pTemp: "Hello" call Ui.TextRow(keep base, keep work, keep temp, value, unit, item, admin)
               prepare $base: 1, $pTemp: "Start" call Ui.ButtonRow(keep base, keep work, keep temp, value, unit, focus counter, item, admin)
                  → Carry = 1: this button was clicked in this round.  $counter = 0 rest, 1 mouse over it, 2 held down, 3 clicked.
               call Ui.Quit(_)                       → Carry = 1 once after the Quit button in the panel was clicked
               call Ui.Answer(focus counter)         → answer of a question box (0 none yet, 1 first button, 2 second, 3 third)
               call Ui.End(base, work, temp, value, unit, counter, index, item, admin)                               panel, box and arrow drawn, picture shown
            Layers: Ui.Open(number, title) opens and shows a layer, Ui.Close, Ui.IsOpen, Ui.Show. Questions: Ui.Message, Ui.Ask, Ui.Ask3.
            Pixel placement: Ui.Label, Ui.Button, Ui.ButtonBox (own size) with $base = x, $work = y. The size of a button follows the
            text size (Gfx.TextScale): width = text + 24, height = row + 16. A row is 16 * text scale + 24 pixels high.
Errors:     Ui.Init: see above. Ui.Open: Carry = 0 for a number above 7.
Notes:      Ui changes the drawing color of Gfx. Keys: the program reads them with Keyboard.TryKey as always (that call also passes mouse
            bytes on to Mouse). Only the left button counts for Ui. Texts given to Open, Message, Ask and Ask3 must stay in memory.
            Tested in QEMU and (mouse, buttons, layers, panel) on one real computer by the author.
```

## Methods

### `Ui.Init(base, work, counter, item, admin)`

*asm method*  ·  prepare `$base@Buffer`

```text
Init: $base = back buffer. See above.
```

### `Ui.Begin(base, work, temp, value, unit, counter, index, item, admin)`

*asm method*  ·  prepare `$base@Color`

```text
Begin: $base = background color (0xRRGGBB). Reads the mouse, clears the screen (the back buffer).
```

### `Ui.Button(keep base, keep work, keep temp, value, unit, focus counter, item, admin)`

*asm method*  ·  prepare `$base@X, $work@Y, $temp@Text`

```text
Button: $base = x, $work = y, $pTemp = text → draws a button of the size of the text. Carry = 1: clicked. $counter = 0 rest, 1 over, 2 held, 3 clicked.
```

### `Ui.ButtonBox(keep base, keep work, keep temp, keep value, keep unit, focus counter, item, admin)`

*asm method*  ·  prepare `$base@X, $work@Y, $temp@Text, $value@Width, $unit@Height`

```text
ButtonBox: $base = x, $work = y, $pTemp = text, $value = width, $unit = height. Otherwise like Button.
```

### `Ui.Label(keep base, keep work, keep temp, value, unit, item, admin)`

*asm method*  ·  prepare `$base@X, $work@Y, $temp@Text`

```text
Label: $base = x, $work = y, $pTemp = text → text in white.
```

### `Ui.TextRow(keep base, keep work, keep temp, value, unit, item, admin)`

*asm method*  ·  prepare `$base@Row, $temp@Text`

```text
TextRow: $base = row (0 = first row below the title bar), $pTemp = text → white text at the left of the row.
```

### `Ui.NumberRow(keep base, keep work, keep value, unit, item, admin)`

*asm method*  ·  prepare `$base@Row, $work@X, $value@Number`

```text
NumberRow: $base = row, $work = x in pixels, $value = number → the number in white (decimal) in that row. Like TextRow, so both can share a row.
```

### `Ui.ButtonRow(keep base, keep work, keep temp, value, unit, focus counter, item, admin)`

*asm method*  ·  prepare `$base@Row, $temp@Text`

```text
ButtonRow: $base = row, $pTemp = text → button at the left of the row. Carry = 1: clicked. $counter = 0 rest, 1 over, 2 held, 3 clicked.
```

### `Ui.Rows(focus counter)`

*asm method*

```text
Rows: → $counter = number of rows that fit between the title bar and the panel.
```

### `Ui.Layer(focus counter)`

*asm method*

```text
Layer: → $counter = number of the layer that is shown now (0 to 7). The program draws the content of this layer.
```

### `Ui.Open(keep base, keep temp)`

*asm method*  ·  prepare `$base@Number, $temp@Title`

```text
Open: $base = layer number 1 to 7 (0 = rename the main layer), $pTemp = title (must stay in memory) → the layer opens and is shown on top.
Carry = 0: number out of range.
```

### `Ui.Close(keep base)`

*asm method*  ·  prepare `$base@Number`

```text
Close: $base = layer number 1 to 7 → the layer is closed (layer 0 stays). The main layer is shown if the closed one was active.
```

### `Ui.IsOpen(keep base)`

*asm method*  ·  prepare `$base@Number`

```text
IsOpen: $base = layer number → Carry = 1: the layer is open.
```

### `Ui.Show(keep base)`

*asm method*  ·  prepare `$base@Number`

```text
Show: $base = layer number → an open layer is shown (like a click on its panel button).
```

### `Ui.Message(keep temp)`

*asm method*  ·  prepare `$temp@Text`

```text
Message: $pTemp = text (must stay in memory until answered) → a small box in the middle with an OK button. The rest of the screen does not react until OK.
Read the end with Ui.Answer (1 = OK).
```

### `Ui.Ask(keep base, keep work, keep temp)`

*asm method*  ·  prepare `$base@First, $work@Second, $temp@Question`

```text
Ask: $pTemp = question, $pBase = text of the first button, $pWork = text of the second button (0 = "Yes" and "No") → small box in the middle.
The rest of the screen does not react until a button is clicked. Read the answer with Ui.Answer.
```

### `Ui.Ask3(keep base, keep work, keep index, keep temp)`

*asm method*  ·  prepare `$base@First, $work@Second, $index@Third, $temp@Question`

```text
Ask3: $pTemp = question, $pBase = text of the first button, $pWork = text of the second button, $pIndex = text of the third button
→ small box in the middle with three buttons. All three texts are needed (there is no default). The rest of the screen does not react
until a button is clicked. Read the answer with Ui.Answer (1, 2 or 3).
```

### `Ui.Answer(focus counter)`

*asm method*

```text
Answer: → $counter = 0 nothing answered yet, 1 first button (Yes / OK), 2 second button (No), 3 third button (only after Ui.Ask3).
An answer is given once, then it is 0 again.
```

### `Ui.Quit(_)`

*asm method*

```text
Quit: → Carry = 1 once after the Quit button in the panel was clicked. The program decides what happens (end at once, or ask first with Ui.Ask).
```

### `Ui.End(base, work, temp, value, unit, counter, index, item, admin)`

*asm method*

```text
End: draws the mouse cursor (arrow) into the back buffer and shows the picture.
```

## Example

```
// UiTest2 - layers, rows, panel and question box on BareMetal (ibytBMS program).
// Start in ibytBMS with "run uitest2". Esc ends the program.
ibyt_app
import <BasicBare.ibyt>
import <Keyboard.ibyt>
import <Memmap.ibyt>
import <Paging.ibyt>
import <Vbe.ibyt>
import <Gfx.ibyt>
import <Mouse.ibyt>
import <Ui.ibyt>

private int64 tst{ Room: 0, Clicks: 0, Asking: 0 }

Start{
    call Keyboard.Init(_, admin)
    call Memmap.Claim(focus base, focus counter)
    goto_flag carry HaveRoom
    exit
    ->HaveRoom
    tst.Room: $base
    prepare $temp: $base call Gfx.OpenBest(base, temp, work, counter, value, unit, item, admin)
    goto_flag carry GfxOk
    prepare $pBase: "no graphics mode" call BasicBare.OutLine(keep base, item)
    exit
    ->GfxOk
    $base: tst.Room
    $base +: 0x10000
    prepare $base call Ui.Init(base, work, counter, item, admin)
    goto_flag carry UiOk
    call Gfx.Close(_)
    prepare $pBase: "Ui.Init failed (no mouse?)" call BasicBare.OutLine(keep base, item)
    exit
    ->UiOk
    prepare $base: 0, $pTemp: "Main window" call Ui.Open(keep base, keep temp)
    ->Loop
    prepare $base: 0x203040 call Ui.Begin(base, work, temp, value, unit, counter, index, item, admin)
    call Ui.Layer(focus counter)
    if ($counter = 1){ goto Settings }
    if ($counter = 2){ goto About }
    prepare $base: 0, $pTemp: "Hello from layer 0" call Ui.TextRow(keep base, keep work, keep temp, value, unit, item, admin)
    prepare $base: 1, $pTemp: "Settings" call Ui.ButtonRow(keep base, keep work, keep temp, value, unit, focus counter, item, admin)
    goto_flag not_carry NoSet
    prepare $base: 1, $pTemp: "Settings" call Ui.Open(keep base, keep temp)
    ->NoSet
    prepare $base: 2, $pTemp: "About" call Ui.ButtonRow(keep base, keep work, keep temp, value, unit, focus counter, item, admin)
    goto_flag not_carry NoAbout
    prepare $base: 2, $pTemp: "About" call Ui.Open(keep base, keep temp)
    ->NoAbout
    prepare $base: 3, $pTemp: "Count one" call Ui.ButtonRow(keep base, keep work, keep temp, value, unit, focus counter, item, admin)
    goto_flag not_carry NoCount
    tst.Clicks++
    ->NoCount
    prepare $base: 4, $pTemp: "Counted:" call Ui.TextRow(keep base, keep work, keep temp, value, unit, item, admin)
    $value: tst.Clicks
    prepare $base: 4, $work: 150, $value call Ui.NumberRow(keep base, keep work, keep value, unit, item, admin)
    goto Common
    ->Settings
    prepare $base: 0, $pTemp: "Settings go here" call Ui.TextRow(keep base, keep work, keep temp, value, unit, item, admin)
    prepare $base: 1, $pTemp: "Close this layer" call Ui.ButtonRow(keep base, keep work, keep temp, value, unit, focus counter, item, admin)
    goto_flag not_carry Common
    prepare $base: 1 call Ui.Close(keep base)
    goto Common
    ->About
    prepare $base: 0, $pTemp: "ibyt UI: layers, rows, panel." call Ui.TextRow(keep base, keep work, keep temp, value, unit, item, admin)
    prepare $base: 1, $pTemp: "A layer fills the screen." call Ui.TextRow(keep base, keep work, keep temp, value, unit, item, admin)
    ->Common
    call Ui.Quit(_)
    goto_flag not_carry NoQuit
    prepare $base: 0, $work: 0, $pTemp: "Do you want to quit?" call Ui.Ask(keep base, keep work, keep temp)
    ->NoQuit
    call Ui.Answer(focus counter)
    if ($counter = 1){ goto Quit }
    call Keyboard.TryKey(_, focus base, item, admin)
    goto_flag not_carry Draw
    if ($base = 27){ goto Quit }
    ->Draw
    call Ui.End(base, work, temp, value, unit, counter, index, item, admin)
    goto Loop
    ->Quit
    call Gfx.Close(_)
    exit
}
```

Tested in QEMU with a simulated mouse (1024 x 768): layers open and close, the panel switches, a question box blocks the rest, the arrow is complete.

## Pitfall

`Ui.Init` needs twice `Gfx.BackSize` bytes (picture and a copy of the screen). The program draws the content of the layer that `Ui.Layer` returns, nothing else: the X of a layer only closes the layer, the program ends when it decides to (`Ui.Quit` only reports the click on Quit). Texts given to `Ui.Open`, `Ui.Message`, `Ui.Ask` and `Ui.Ask3` must stay in memory (literals are fine). While a question box is open, other buttons do not react, but the program must still call `Ui.Answer` every round to see the answer.

