# Console

**the standard module for text in the terminal (Linux): clear the screen, set the cursor, colors, read lines, single keys without waiting.**

## Include

```
import <Console.ibyt>
```

Call: `call Console.Method(...)` (register lists and effects are given at the methods below).

## Overview

```text
For games with dot graphics and sprites there is ConsoleGfx. What both need is in both (copies with their own state):
always call RawOn and RawOff from the same module.
```

## Methods

### `Console.Clear(base, item, admin)`

*method*

```text
Clears the whole screen and puts the cursor at the top left.
```

### `Console.SetCursor(base, keep temp, work, index, slot, item, admin)`

*method*

```text
SetCursor: puts the cursor at column $base and row $temp (the top left corner is 0, 0).
```

### `Console.Sleep(keep base, item, admin)`

*asm method*

```text
in: r14 = milliseconds
```

### `Console.RawOn(_, item, admin)`

*asm method*

```text
Set the terminal to "immediate, no echo, no waiting".
out: Carry = 1 ok, Carry = 0 (stdin is not a terminal)
changes: rax, rcx, rdx, rsi, rdi, r11
```

### `Console.RawOff(_, item, admin)`

*asm method*

```text
Restore the terminal. ALWAYS call at the end of the program!
changes: rax, rcx, rdx, rsi, rdi, r11
```

### `Console.GetKey(focus base, item, admin)`

*asm method*

```text
Get one key, does not wait.
out: Carry = 1 -> key in r14 ($base), Carry = 0 -> no key
     character = ASCII value, arrows: 128 up, 129 down, 130 right, 131 left
changes: rax, rcx, rdx, rsi, rdi, r11, r14
```

### `Console.ReadLine(focus base, focus counter, item, admin)`

*asm method*

```text
Reads exactly ONE line from standard input (keyboard or pipe). What was already read behind it
stays in the buffer for the next call (so two lines in a row also work from a pipe).
out: $pBase = text (null-terminated, without Enter and without CR), $counter = length
Carry = line read; no carry = end of input (Ctrl+D) or error
A line without a line end at the end of the file counts as a line. Longer than 255 characters: it is split into pieces of 255.
```

### `Console.CursorOff(_, item, admin)`

*asm method*

```text
CursorOff: hides the cursor.
```

### `Console.CursorOn(_, item, admin)`

*asm method*

```text
CursorOn: shows the cursor again.
```

### `Console.UpdateSize(_, item, admin)`

*asm method*

```text
UpdateSize: reads the size of the terminal into Columns and Rows.
out: carry = 1 ok, carry = 0 (no terminal): the values stay at 80 x 24
```

### `Console.NumberToCharMini(base, counter, admin)`

*asm method*  ·  Preparation: `prepare rax`

```text
rax = number/input, $counter = length
Turns the number 100 into a string 1 0 0, that is 3 characters
$þBase pointer to the string
```

### `Console.SetForeground(keep base, admin)`

*asm method*

```text
SetForeground: sets the text color. $base = color 0..255 (for example Color.Red)
```

### `Console.SetBackground(keep base, admin)`

*asm method*

```text
SetBackground: sets the background color. $base = color 0..255
```

### `Console.ResetColor(_, item, admin)`

*asm method*

```text
ResetColor: restore the default colors of the terminal
```

### `Console.AddBuf(keep base, item)`

*asm method*

```text
Buffered output: collects text in the buffer (8192 bytes) instead of writing at once (like IO.AddBuf).
in: r14 ($pBase) = pointer to text (null-terminated). r14 is preserved.
changes: rax, rcx, rdx, rsi, rdi, r11
If the buffer is full, it is written by itself; texts over 8192 bytes work too.
```

### `Console.AddBufInt(keep base, focus unit, item)`

*asm method*

```text
Appends a number (int64, signed) as a decimal number to the buffer.
in: r14 ($base) = number. r14 is preserved.
changes: rax, rcx, rdx, rsi, rdi, r9, r11
```

### `Console.AddBufChar(keep base, item)`

*asm method*

```text
Appends a character to the buffer.
in: r14b ($base) = character. r14 is preserved.
changes: rax, rcx, rdx, rsi, rdi, r11
```

### `Console.SetBuf(_, item, admin)`

*asm method*

```text
Writes the collected text to the screen (stdout) with one syscall and empties the buffer. Without content nothing happens.
changes: rax, rcx, rdx, rsi, rdi, r11
```

#### Rules for buffered output

```text
- All other outputs of Console (Clear, SetCursor, CursorOn/Off, colors) and Sleep, GetKey, ReadLine empty the buffer beforehand
  by themselves: the order is right, and a prompt is visible before ReadLine waits.
- Basic.Print, Basic.PrintInt and so on, by contrast, write at once and appear BEFORE buffer content that has not been flushed yet.
  With mixed use call Console.SetBuf beforehand.
- Always call Console.SetBuf at the end of the program, otherwise the rest in the buffer is lost.
- Example (output of a picture with many small parts, one syscall instead of hundreds):
      prepare $pBase: "Value: " call Console.AddBuf(keep base, item)
      prepare $base: $index call Console.AddBufInt(keep base, focus unit, item)
      prepare $base: 10 call Console.AddBufChar(keep base, item)
      call Console.SetBuf(_, item, admin)
- ConsoleGfx has its own state and does not (yet) have these methods.
```

## Example

```
import <Basic.ibyt>
import <Console.ibyt>

Start{
    call Console.Clear(base, item, admin)

    // cursor to column 5, row 3
    $base@Column: 5
    $temp@Row: 3
    prepare $base@Column, $temp@Row
    call Console.SetCursor(base, keep temp, work, index, slot, item, admin)

    // green text, then restore the standard colors
    $base@Color: Console.Color.Green
    prepare $base@Color
    call Console.SetForeground(keep base, admin)

    $pBase@Text: "Hello terminal"
    prepare $base@Text
    call Console.AddBuf(keep base, item)
    call Console.SetBuf(_, item, admin)

    call Console.ResetColor(_, item, admin)
}
```
