# Rtc

**Real time clock of the PC (CMOS) for BareMetal (only with ibyt_bare and ibyt_app).**

## Include

```
import <Rtc.ibyt>
```

Call: `call Rtc.Read(focus counter)` (register list and effects are given at the method below).

## Overview

```text
Purpose:    Read returns the date and time of the battery-backed clock of the PC, packed into one number.
Method:     CMOS registers through the ports 0x70 and 0x71. Read waits while the clock updates (so that seconds and minutes do not jump during reading)
            and handles binary and BCD values as the clock reports them.
Data:       $counter = minute + 256 * hour + 65536 * day + 2^24 * month + 2^32 * year
            minute = $counter & 255, hour = ($counter >> 8) & 255, day = ($counter >> 16) & 255, month = ($counter >> 24) & 255, year = $counter >> 32 (four digits).
Limits:     No seconds, no weekday. The clock is only as good as the battery and the BIOS setting: usually local time, in QEMU UTC. Under UEFI the clock is the same CMOS clock; this was not tested.
Tested:     QEMU (BIOS): the value matches the host clock (UTC). Not yet on real hardware.
```

## Methods

### `Rtc.Read(focus counter)`

*asm method*

```text
Read: reads the real time clock -> $counter (r12) = minute + 256 * hour + 65536 * day + 2^24 * month + 2^32 * year
Waits while the clock updates. Reads binary or BCD values as the clock reports them. Changes: rax, rcx, rdx, r11, r12.
```

## Example

Show date and time. Compiled and run in QEMU: `2026-12-8 21:29` (the host clock was 22:29 local time, QEMU shows UTC).

```
ibyt_bare
import <BasicBare.ibyt>
import <Rtc.ibyt>

// ShowNum - prints $base as a number, then the character $work
prepare $base@Number, $work@After
private methode ShowNum(base, keep work, item, admin){
    prepare $base
    call BasicBare.PrintInt(keep base, item)
    prepare $base: $work
    call BasicBare.PutChar(keep base, item, admin)
}

Start{
    call Rtc.Read(focus counter)
    $slot: $counter                                  // the packed number waits in a free register

    $base: $slot
    $base >>: 32                                    // year
    prepare $base, $work: 45
    call ShowNum(base, keep work, item, admin)

    $base: $slot
    $base >>: 24
    $base &: 255                                    // month
    prepare $base, $work: 45
    call ShowNum(base, keep work, item, admin)

    $base: $slot
    $base >>: 16
    $base &: 255                                    // day
    prepare $base, $work: 32
    call ShowNum(base, keep work, item, admin)

    $base: $slot
    $base >>: 8
    $base &: 255                                    // hour
    prepare $base, $work: 58
    call ShowNum(base, keep work, item, admin)

    $base: $slot
    $base &: 255                                    // minute
    prepare $base, $work: 10
    call ShowNum(base, keep work, item, admin)
    ->Stop
    goto Stop↑
}
```

## Use in a program (a log with time stamps)

A tool that runs unattended (a copy job, a test, a driver check) writes the time in front of every line so that you can see afterwards when something happened. Compiled and run in QEMU: `[21:29] program started` and `[21:29] drive found`.

```
ibyt_bare
import <BasicBare.ibyt>
import <Rtc.ibyt>

// Two - prints $base (0..99) with two digits
prepare $base@Number
private methode Two(base, work, item, admin){
    compare ($base >= 10) goto_true Print↓
    $work: $base
    prepare $base: 48
    call BasicBare.PutChar(keep base, item, admin)
    $base: $work
    ->Print
    prepare $base
    call BasicBare.PrintInt(keep base, item)
}

// Log - writes "[HH:MM] text" ($pBase = the text, 0-terminated)
prepare $pBase@Text
private methode Log(base, temp, work, counter, slot, item, admin){
    $temp: $base
    call Rtc.Read(focus counter)
    $slot: $counter                                  // the packed number waits in a free register
    prepare $base: 91
    call BasicBare.PutChar(keep base, item, admin)
    $base: $slot
    $base >>: 8
    $base &: 255
    prepare $base
    call Two(base, work, item, admin)
    prepare $base: 58
    call BasicBare.PutChar(keep base, item, admin)
    $base: $slot
    $base &: 255
    prepare $base
    call Two(base, work, item, admin)
    prepare $pBase: "] "
    call BasicBare.Print(keep base, item)
    prepare $pBase: $pTemp
    call BasicBare.Print(keep base, item)
    prepare $base: 10
    call BasicBare.PutChar(keep base, item, admin)
}

Start{
    prepare $pBase: "program started"
    call Log(base, temp, work, counter, slot, item, admin)
    prepare $pBase: "drive found"
    call Log(base, temp, work, counter, slot, item, admin)
    ->Stop
    goto Stop↑
}
```

## Pitfall

The clock holds local time or UTC, depending on the BIOS setting: a program cannot know which. A computer without a battery shows a wrong date (often 2000 or 1980): check the year before you trust the value.
Read the clock once and take the parts from the saved number; two calls shortly one after the other can return different minutes.
