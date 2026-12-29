# Sound

**simple tones and melodies (Linux, through the player aplay)**

## Include

```
import <Sound.ibyt>
```

Call: `call Sound.Method(...)` (register lists and effects are given at the methods below).

## Overview

```text
Purpose:    Square-wave tone and melodies on the sound card, 8000 Hz, 8 bit, mono. The sound goes through a pipe to the
            player process aplay, which the method Start starts.
Usage:      call Sound.Start(_, item, admin)   ...   call Sound.Beep(_, keep base, keep temp, item, admin) or call Sound.Play(keep base, keep _, item, admin)   ...   call Sound.Stop(_, item, admin)
            Play plays pairs (tone, length), the tempo is in Sound.soundPub32.Tempo. More at the methods below.
Notes:      Whether aplay exists you only notice when listening (Start only reports whether the process ran).
```

## Methods

### `Sound.Start(_, item, admin)`

*asm method*

```text
Starts the player. Carry = process started (whether aplay exists you only notice when listening).
```

### `Sound.Beep(_, keep base, keep temp, item, admin)`

*asm method*

```text
Square-wave tone. in: $base = frequency in Hz (0 = rest), $temp = duration in ms (max. 1000).
Returns at once, the sound keeps running in the player.
```

### `Sound.Stop(_, item, admin)`

*asm method*

```text
Ends the player and waits until everything has been played.
```

### `Sound.Play(keep base, keep _, item, admin)`

*asm method*

```text
Plays a melody. in: $pBase = pointer to pairs (Tone, Length), 1 byte each.
The melody ends at Length.End (0); Length.Repeat (1) jumps back to the start.
The tempo is in Sound.soundPub32.Tempo (quarter notes per minute). Sound.Halt not equal to 0 ends Play after the current note.
Each note sounds for 15/16, the last 1/16 is silence, so that equal tones one after the other sound separate.
Play returns only when everything has been written into the pipe (the pipe holds about 8 seconds). For background music
call it as a core method in a thread of its own. All registers are preserved.
```

## Example

```
import <Sys.ibyt>
import <Time.ibyt>
import <Sound.ibyt>

Start{
    call Sound.Start(_, item, admin)
    goto_flag not_carry Done

    // 440 Hz for 500 ms (returns at once, the tone keeps playing in the player)
    $base@Hz: 440
    $temp@Ms: 500
    prepare $base@Hz, $temp@Ms
    call Sound.Beep(_, keep base, keep temp, item, admin)

    $value@Milliseconds: 600
    prepare $value@Milliseconds
    call Time.SleepMs(_, keep value, item, admin)
    call Sound.Stop(_, item, admin)

    ->Done->
}
```
