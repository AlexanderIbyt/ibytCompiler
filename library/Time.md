# Time

**Unix time, date, time of day, weekday and formatting.**

## Include

```
import <Time.ibyt>
```

Call: `call Time.Method(...)` (register lists and effects are given at the methods below).

## Overview

```text
A date lives in an int16 array with 8 entries (e.g.  public int16 Date[8]):
  [0] year   [1] month 1..12   [2] day 1..31   [3] hour   [4] minute   [5] second
  [6] weekday 0 = Monday .. 6 = Sunday      [7] day of the year, 0 = 1 January
Valid for years 1 to 9999. Seconds before 1970 (negative values) are not intended.
```

## Methods

### `Time.Now(_, item, admin)`

*asm method*

```text
Now: seconds since 1970-01-01 UTC. out: _ = seconds.
```

### `Time.NowMs(_, item, admin)`

*asm method*

```text
NowMs: milliseconds since 1970-01-01 UTC. out: _ = ms.
```

### `Time.Monotonic(_, item, admin)`

*asm method*

```text
Monotonic: milliseconds of a clock that never jumps back (time measurement, frames). out: _ = ms since a fixed point.
```

### `Time.SleepMs(_, keep value, item, admin)`

*asm method*

```text
SleepMs: waits $value milliseconds.
```

### `Time.ToDate(_, keep base, keep value)`

*asm method*

```text
ToDate: splits Unix seconds. in: $value = seconds, $pBase = int16 array[8]. Fills all 8 entries.
```

### `Time.FromDate(_, keep base)`

*asm method*

```text
FromDate: counterpart to ToDate. in: $pBase = int16 array[8] (year, month, day, hour, minute, second). out: _ = Unix seconds.
```

### `Time.IsLeap(_, keep work)`

*asm method*

```text
IsLeap: Carry = $work (year) is a leap year.
```

### `Time.DaysInMonth(_, keep work, keep index)`

*asm method*

```text
DaysInMonth: in: $work = year, $index = month 1..12. out: _ = number of days (0 for an invalid month).
```

### `Time.DayName(_, keep work)`

*asm method*

```text
DayName: in: $work = weekday 0 (Monday) .. 6. out: _ = pointer to the name (0-terminated, "?" if invalid). The names are German (Montag, Dienstag, ...).
```

### `Time.DayNameShort(_, keep work)`

*asm method*

```text
DayNameShort: like DayName, two letters (German: Mo, Di, ...).
```

### `Time.MonthName(_, keep work)`

*asm method*

```text
MonthName: in: $work = month 1..12. out: _ = pointer to the name ("?" if invalid). The names are German (Januar, Februar, ...).
```

### `Time.MonthNameShort(_, keep work)`

*asm method*

```text
MonthNameShort: like MonthName, three letters (German: Jan, Feb, Mär, ...).
```

### `Time.Format(_, keep base, keep temp, keep work, admin)`

*asm method*

```text
Format: writes a date as text. in: $pBase = target buffer (at least 20 bytes), $pTemp = int16 array[8], $work = Time.Fmt.xxx.
out: _ = length without the terminating 0. With an invalid format: empty text.
```

### `Time.FormatDuration(_, keep base, keep value, item, admin)`

*asm method*

```text
FormatDuration: duration as H:MM:SS (hours without an upper limit). in: $pBase = target buffer (at least 28 bytes), $value = seconds.
out: _ = length without the terminating 0.
```

## Example

```
import <Basic.ibyt>
import <Time.ibyt>

public int16 Date[8]

Start{
    // 2000-03-01 00:00:00 UTC = 951868800 seconds
    $pBase@Fields: Date
    $value@Seconds: 951868800
    prepare $base@Fields, $value@Seconds
    call Time.ToDate(_, keep base, keep value)

    $base@Number: Date[0]              // year
    prepare $base@Number
    call Basic.PrintInt(keep base, item, admin)         // 2000

    $work@Year: 2000
    prepare $work@Year
    call Time.IsLeap(_, keep work)
    goto_flag not_carry KeinSchaltjahr
    $pBase@Text: " leap year\n"
    prepare $base@Text
    call Basic.Print(keep base, item, admin)

    ->KeinSchaltjahr->
}
```
