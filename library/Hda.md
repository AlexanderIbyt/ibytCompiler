# Hda

**Intel HD Audio sound card: tones and sound data through the analog output (only with ibyt_bare and ibyt_app).**

## Include

```
import <Pci.ibyt>
import <Paging.ibyt>
import <Hda.ibyt>
import <Keyboard.ibyt>     (only for Hda.Update)
```

Call: `call Hda.Method(...)` (register lists and effects are given at the methods below). Pci and Paging must be imported as well (libraries do not import each other).

## Overview

```text

Purpose:    Sound driver for ibytBMS. Stage 2: mixer with 5 voices and volume (default 50). Finds an HD Audio controller with an analog output (speaker, headphones,
            line out), resets it, looks in the codec for the path from the output pin to the converter (DAC), switches everything on
            and plays tones (square wave) and ready-made sound data (16 bit, stereo, 48000 Hz), up to 5 at the same time.
Method:     The controller is operated through its register block in memory (MMIO, PCI BAR0). Commands to the codec go through
            the command ring CORB, the answers come in the response ring RIRB. The codec is a tree of building blocks (nodes):
            converters (DAC), mixers, selectors and connectors (pins). Init goes through all pins that are a speaker,
            headphones or line out and can be connected, looks for the path to a converter (at most 5 levels),
            switches on every block on this path (power, volume 0 dB, selection, output enabled) and lets all converters
            play data stream 1. The sound data runs through a ring buffer (64 KiB, two parts) that the controller itself
            reads (DMA). The program refills the ring while the controller reads (polling, no interrupt).
            If there are several controllers (for example mainboard and HDMI of the graphics card), Init takes the first one that has an
            analog output.
Usage:      import <Pci.ibyt>  import <Paging.ibyt>  import <Hda.ibyt>      (libraries do not import each other)
            prepare $base: room call Paging.MapAll(keep base, focus counter, item, admin)           once before: the register block is in the upper address space
            call Hda.Need(focus counter)                                      → $counter = bytes that the work area must have
            prepare $base: room call Hda.Init(keep base, keep work, keep temp, keep index, keep slot, keep value, keep unit, focus counter, item, admin)
                                                                              → Carry = 1: ready; Carry = 0: $counter = error code (see below)
            prepare $base: Hz, $temp: ms call Hda.Tone(_, keep base, keep temp, item, admin)     → square-wave tone, returns when it has been played (Hz = 0: pause)
            prepare $base: pointer, $work: bytes call Hda.Play(_, keep base, keep work, item, admin)   → plays sound data, returns when it has been played
            For games (nothing blocks): tones and sound data start as voices, one call per frame keeps everything running:
          prepare $base: Hz, $temp: ms call Hda.Beep(_, keep base, keep temp, focus counter, item, admin)   → tone as a voice, $counter = number 0 to 4
          prepare $base: pointer, $work: bytes call Hda.Sample(_, keep base, keep work, focus counter, item, admin)  → effect as a voice (the data must stay in place)
          prepare $base: pointer, $work: bytes call Hda.Music(_, keep base, keep work, focus counter, item, admin)   → like Sample, starts again from the beginning at the end
          prepare $base: number call Hda.StopVoice(keep base)                → ends a voice (255 = all)
          prepare $base: number, $work: 0 to 100 call Hda.VoiceVolume(keep base, keep work)   → volume of a voice (100 = default)
          prepare $base: 0 to 100 call Hda.Volume(keep base)                → total volume; Init sets 50 (gain grows with the square)
          call Hda.Update(_, keep base, keep temp, keep work, keep index, keep slot, keep value, keep unit, item, admin)
              → once per frame in the game loop: refills the sound and evaluates the + and - keys on the number pad (5 points per press,
                every 0.1 s while held). Needs import <Keyboard.ibyt> and Keyboard.TryKey in the same loop. Without keys: Hda.Pump.
          Five voices: for example music and four effects. If all are taken, a new one replaces the one with the shortest remaining time.
          All voices run at 48000 ticks per second; Hda.Tone and Hda.Play (blocking) use the same voices.
          prepare $base: number call Hda.Info(keep base, focus counter)                      → $counter = value (numbers see below)
            prepare $base: Node, $work: command call Hda.Verb(keep base, keep work, focus counter, item, admin)  → Carry = 1: $counter = answer of the codec (command 20 bits, for example 0xF0009 = capabilities)
            Room: 4096-aligned address below 4 GiB in mapped memory, Need() bytes free and reserved for the driver afterwards.
            Sound data: 16 bit signed, left, right, left, right ... (one tick = 4 bytes), 48000 ticks per second.
            The number of bytes is a multiple of 4 (otherwise it is rounded down).
Error codes: 1 no HD Audio controller found
            2 register block not mapped (call Paging.MapAll first)
            3 controller reset hangs (timeout)
            4 no codec reports in after the reset
            5 BAR0 unusable (I/O BAR, 0 or controller does not answer)
            6 room not 4096-aligned or above 4 GiB
            7 controller has no output stream
            8 command ring and response ring do not run (timeout)
            9 codec does not answer or has no audio function
            10 codec has no analog output (speaker, headphones, line out) with a path to a converter
Info:       0 vendor and device of the codec (vendor id << 16 | device id)   1 codec address at the controller (0 to 14)
            2 number of enabled output pins                      3 number of enabled converters
            4 PCI address of the controller (bus<<16 | device<<11 | function<<8) 5 base address of the register block
            6 node number of the audio function of the codec                         7 current total volume 0 to 100
            8 bytes played in total  9 bytes mixed in total  10 LPIB  11 stream control (byte 0) and state (byte 3)
            12 number of dropouts (ring ran empty)  13 largest gap between two Pump calls in ms  14 set counters 12 and 13 to zero
Notes:      The amplifiers in the codec are set to 0 dB; the volume is controlled by the mixer in software (total volume 0 to 100). On notebooks with
            special wiring (GPIO for the speaker amplifier) silence can result; a special case is missing there.
            Runs on real hardware (Lenovo ideapad 110) and in QEMU. No interrupt, everything is polling.
```

## Methods

### `Hda.Need(focus counter)`

*asm method*

```text
Need: size of the work area → $counter (r12) = bytes (rings and list 4 KiB, sound ring 64 KiB).
```

### `Hda.Init(keep base, keep work, keep temp, keep index, keep slot, keep value, keep unit, focus counter, item, admin)`

*asm method*

```text
Init: finds an HD Audio controller with an analog output, resets it and switches on the path to the output.
$base = room (4096-aligned, below 4 GiB). Carry = 1: ready. Carry = 0: $counter = error code.
Changes: rax, rcx, rdx, rsi, rdi, r11, r12.
```

### `Hda.Info(keep base, focus counter)`

*asm method*

```text
Info: $base = number → $counter (r12) = value (see header). Carry = 0: number unknown or Init did not run.
```

### `Hda.Beep(_, keep base, keep temp, focus counter, item, admin)`

*asm method*

```text
Beep: start a square-wave tone as a voice, returns at once. $base = Hz, $temp = duration in ms.
Carry = 1: $counter = number of the voice (0 to 4). Carry = 0: Init did not run or frequency 0.
If all five voices are taken, the one with the shortest remaining time is replaced.
```

### `Hda.Sample(_, keep base, keep work, focus counter, item, admin)`

*asm method*

```text
Sample: start sound data as a voice, returns at once. $base = pointer (16 bit, stereo, 48000 Hz), $work = bytes (multiple of 4).
Carry = 1: $counter = number of the voice. The data must stay in place until the end.
```

### `Hda.Music(_, keep base, keep work, focus counter, item, admin)`

*asm method*

```text
Music: like Sample, but the voice starts again from the beginning at the end (background music), until StopVoice ends it.
```

### `Hda.StopVoice(keep base)`

*asm method*

```text
StopVoice: ends a voice. $base = number 0 to 4; larger numbers (for example 255) end all.
```

### `Hda.VoiceVolume(keep base, keep work)`

*asm method*

```text
VoiceVolume: volume of a voice. $base = number 0 to 4, $work = 0 to 100 (100 = default). Acts in addition to the total volume.
```

### `Hda.Volume(keep base)`

*asm method*

```text
Volume: total volume. $base = 0 to 100 (Init sets 50). The gain grows with the square: 50 is medium, 25 quiet.
```

### `Hda.Update(_, keep base, keep temp, keep work, keep index, keep slot, keep value, keep unit, item, admin)`

*asm method*

```text
Update: once per frame in the game loop. Calls Pump and evaluates the + and - keys on the number pad
(5 points per press; when held after 0.4 s every 0.1 s). Needs import <Keyboard.ibyt> and Keyboard.TryKey in the loop.
Carry = 0: Init did not run. Changes: rax, rcx, rdx, rsi, rdi, r11.
```

### `Hda.Pump(_, keep base, keep temp, keep work, keep index, keep slot, keep value, keep unit, item, admin)`

*asm method*

```text
Pump: mixes the voices into the sound ring (85 ms ahead). Non-blocking; use instead of Update when there are no keys.
If the program stops pumping, the ring keeps running as silence. Changes: rax, rcx, rdx, rsi, rdi, r11.
```

### `Hda.Tone(_, keep base, keep temp, item, admin)`

*asm method*

```text
Tone (waits): square-wave tone. $base = frequency in Hz (0 = rest), $temp = duration in ms. Returns when the tone has been played.
Carry = 1: played, Carry = 0: Init did not run or the controller does not answer.
The sound stream keeps running as silence between the calls (no crackle, no cut-off).
```

### `Hda.Play(_, keep base, keep work, item, admin)`

*asm method*

```text
Play: play sound data. $base = pointer, $work = bytes (multiple of 4). Returns when everything has been played.
Format: 16 bit signed, left, right, left, right ..., 48000 ticks per second.
Carry = 1: played, Carry = 0: Init did not run or the controller does not answer.
```

### `Hda.Stop(_)`

*asm method*

```text
Stop: stops the sound stream (the next Tone or Play starts it again). Otherwise the stream keeps running as silence.
```

### `Hda.Verb(keep base, keep work, focus counter, item, admin)`

*asm method*

```text
Verb: sends any command to the codec (for investigation and special cases).
$base = node, $work = command (20 bits: command number and data, for example 0xF0009 reads the capabilities). Carry = 1: $counter = answer.
Carry = 0: Init did not run or the codec does not answer. Changes: rax, rcx, rdx, rsi, rdi, r11, r12.
```

## Example game loop

```
import <Keyboard.ibyt>
...
call Hda.Init(...)                     // volume 50
call Keyboard.Init(=)
$base@Data: Music  $work@Bytes: 96000
prepare $base@Data, $work@Bytes
call Hda.Music(_, keep base, keep work, focus counter, item, admin)
loop (...){
    call Keyboard.TryKey(=)
    call Hda.Update(_, keep base, keep temp, keep work, keep index, keep slot, keep value, keep unit, item, admin)
    ...                                // game; effect with Hda.Beep or Hda.Sample
}
```

## Example

```
ibyt_bare
import <BasicBare.ibyt>
import <Pci.ibyt>
import <Paging.ibyt>
import <Hda.ibyt>

Start{
    $base@Space: 0x800000
    prepare $base@Space
    call Paging.MapAll(keep base, focus counter, item, admin)

    $base@Space: 0x1400000                 // work area for the driver (Hda.Need() bytes)
    prepare $base@Space
    call Hda.Init(keep base, keep work, keep temp, keep index, keep slot, keep value, keep unit, focus counter, item, admin)
    goto_flag not_carry Failed

    $base@Hz: 440
    $temp@Ms: 500
    prepare $base@Hz, $temp@Ms
    call Hda.Tone(_, keep base, keep temp, item, admin)
    exit

    ->Failed
    prepare $pBase: "No sound card.\n" call BasicBare.Print(keep base, item)
    exit
}
```
