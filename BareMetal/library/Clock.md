# Clock

**Time, speaker and randomness for BareMetal games, plus the CPU time stamp counter (only with ibyt_bare and ibyt_app).**

## Import

```
import <Clock.ibyt>
```

## Overview

```text
Time:     The PIT counter (channel 0, 1.193182 MHz) runs 65536 ticks per cycle. Ms reads it and adds up the difference to the
          last read. Ms must be called at least every 50 ms (in every game loop).
Sound:    PC speaker (PIT channel 2, port 0x61). Tone puts a tone into a queue (15 places), Pump plays it.
          Without a speaker (some laptops) it stays silent, the game keeps running.
Random:   xorshift, start value from the TSC.
```

## Methods

```text
call Clock.Init(_)                         Time to 0, mix the random generator, speaker off. Once at the start.
call Clock.Ms(_)                          _ = milliseconds since Init.
call Clock.Rand(keep base, focus counter) $base = n  →  $counter = number 0 .. n-1 (n = 0 returns 0).
call Clock.Tone(keep base, keep work)   $base = frequency in Hz (0 = pause), $work = duration in ms. Full → the tone is discarded.
call Clock.Pump(keep base)                         Call every round: ends expired tones, starts the next one.
call Clock.Silence(_)                      Speaker off, empty the queue. Call before ending.
call Clock.Tsc(focus counter)             $counter = CPU time stamp counter (rdtsc).
call Clock.TscMhz(focus counter)          $counter = TSC ticks per microsecond, measured against the PIT (about 50 ms), 0 if not measurable. Needs no Init.
```

## Example

```
ibyt_bare
import <BasicBare.ibyt>
import <Clock.ibyt>

Start{
    call Clock.Init(_)

    ->Loop->
        call Clock.Pump(keep base)
        call Clock.Ms(_)
        // ... game ...
        $base@Limit: 7
        prepare $base@Limit
        call Clock.Rand(keep base, focus counter)   // $counter = 0..6
        goto Loop↑
}
```

Example in practice: `apps_bare/tetris`.

## Pitfall

A text pointer (`$pBase: "SCORE "`) was lost in Tetris as soon as code using `$base` ran in between (character methods overwrite registers).
So set a pointer only immediately before the call that needs it, and do not hold it across other calls.
