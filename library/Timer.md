# Timer

**Time measurement: CPU ticks and nanoseconds**

## Include

```
import <Timer.ibyt>
```

Call: `call Timer.Method(...)` (register lists and effects are given at the methods below).

## Overview

```text
Purpose:    Ticks returns the CPU clock counter (no system call). Start and Stop measure time in CPU clock ticks (TSC, rdtsc; not in nanoseconds - divided by the clock frequency in GHz it gives nanoseconds):
            Stop writes the duration since Start to Timer.Result.
Usage:  call Timer.Start(_)   ...   call Timer.Stop(_)   prepare $base: Timer.Result call Basic.PrintInt(keep base, item, admin)
```

## Methods

### `Timer.Ticks(_, peta)`

*asm method*

```text
============================================================
 Ticks — CPU clock counter (no syscall, extremely fast)
============================================================
```

### `Timer.Start(_)`

*asm method*

```text
============================================================
 Start — remember the start time (ticks)
============================================================
```

### `Timer.Stop(_)`

*asm method*

```text
============================================================
 Stop — output the difference since Start() (ticks)
============================================================
```


### `Timer.Nano(_, item, admin)`

*asm method*

```text
Nano: nanoseconds since a fixed point in time (CLOCK_MONOTONIC, one system call). Result: _ (rax).
Time measurement: call twice and take the difference. Example:  call Timer.Nano(_, item, admin)  ...  call Timer.Nano(_, item, admin)
```

## Example

```
import <Basic.ibyt>
import <Timer.ibyt>

Start{
    // Two points in time in nanoseconds, the difference is the duration in between
    call Timer.Nano(_, item, admin)
    $slot: _                                         // the first point waits in slot

    call Timer.Nano(_, item, admin)
    _ -: $slot
    $base@Nanoseconds: _
    prepare $base@Nanoseconds
    call Basic.PrintInt(keep base, item, admin)
}
```
