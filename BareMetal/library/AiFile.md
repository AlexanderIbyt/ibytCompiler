# AiFile

**Save and load the brain of Ai.ibyt as a file (Linux).**

## Include

```
import <Ai.ibyt>
import <AiFile.ibyt>
```

Call: `call AiFile.Method(...)`. Linux only (system calls open, read, write, lseek, close). The brain itself (Ai.md) needs no file system and also runs on BareMetal.

## Overview

```text
Save:     writes the brain (the int64 array that Ai.Init prepared) as it is: learned values, reward table and settings.
Load:     puts a saved brain back. The brain must be prepared with Ai.Init for the same number of states and actions first.
          The file must have exactly the size of the brain and the same numbers in its header, otherwise carry = 0 and nothing changes.
          Load takes over the learned values and the reward table but keeps the settings that the program has made (learning on/off,
          skill, speed, ...): so the program decides after loading whether the brain learns on or is only used.
File:     a plain copy of the memory (little endian, 8 bytes per entry), (80 + states * actions) * 8 bytes. A BareMetal program with the same
          layout can read it from a stick or an image.
Carry:    1 = done, 0 = error (no such file, wrong size, different brain, write error).
```

## Example

Train, save, and use the brain later without learning (tested):

```
import <Basic.ibyt>
import <Ai.ibyt>
import <AiFile.ibyt>

int64 Brain[224]

Start{
    prepare $pBase: Brain, $work: 36, $value: 4 call Ai.Init(keep base, keep work, keep value, focus _, item, admin)
    // ... train: Choose, Event, End ...
    prepare $base, $pTemp: "maze.ai" call AiFile.Save(keep base, keep temp, focus _, item, admin)

    // later, in another program run:
    prepare $pBase: Brain, $work: 36, $value: 4 call Ai.Init(keep base, keep work, keep value, focus _, item, admin)
    prepare $base, $pTemp: "maze.ai" call AiFile.Load(keep base, keep temp, focus _, item, admin)
    prepare $base, $temp: AI_LEARN, $work: 0 call Ai.Set(keep base, keep temp, keep work, focus _, item)       // use it, do not learn any more
}
```

## Methods

### `AiFile.Save(keep base, keep temp, focus _, item, admin)`

*asm method*

```text
Save: writes the brain at $base to the file whose 0-terminated name is at $temp (created or overwritten). carry = 1: all bytes written.
```

### `AiFile.Load(keep base, keep temp, focus _, item, admin)`

*asm method*

```text
Load: reads the file whose 0-terminated name is at $temp into the brain at $base. The brain must have been prepared with Ai.Init for the same
states and actions. carry = 1: loaded (Q-values and reward table from the file, settings as they were). carry = 0: no such file,
wrong size or different numbers of states/actions: the brain is not changed. (A file that breaks off while reading leaves the brain half loaded: Init it again.)
```
