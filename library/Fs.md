# Fs

**Check, delete and rename files and directories (Linux only, builds on Sys).**

## Include

```
import <Fs.ibyt>
```

Call: `call Fs.Method(...)` (register lists and effects are given at the methods below).

## Overview

```text
Conventions like Sys: $base = path (0-terminated), with two paths $temp is the second one.
Result: carry = 1 yes or ok. carry = 0 no or error, $counter = error number (2 = does not exist, 13 = no permission).
The paths stay unchanged ($base and $temp are keep).
```

## Dependency

Fs builds on **Sys**. Sys must be imported before Fs, otherwise the compiler reports "The module you tried to import could not be found" at the first place that calls `Sys.`.

## Example

Does a path exist? (tested, output `yes`):

```
import <Basic.ibyt>
import <Sys.ibyt>
import <Fs.ibyt>

Start{
    $pBase@Path: "/tmp"
    prepare $base@Path
    call Fs.Exists(_, keep base, focus counter)
    goto_flag carry Da

    $pBase@Text: "no\n"
    prepare $base@Text
    call Basic.Print(keep base, item, admin)
    exit

    ->Da->
        $pBase@Text: "ja\n"
        prepare $base@Text
        call Basic.Print(keep base, item, admin)
}
```

## Methods

### `Fs.Exists(_, keep base, focus counter)`

*method*

```text
Exists: does the path exist (file or directory)? carry = 1: yes
```

### `Fs.Size(_, keep base, temp, focus counter)`

*method*

```text
Size: size of the file in bytes. Result: $counter. For directories the size of the entry (usually 4096).
```

### `Fs.IsDir(_, keep base, temp, work, focus counter)`

*method*

```text
IsDir: is the path a directory? carry = 1: yes.
carry = 0 and $counter = 0: the path exists, but is not a directory. carry = 0 and $counter > 0: error number.
```

### `Fs.IsFile(_, keep base, temp, work, focus counter)`

*method*

```text
IsFile: is the path an ordinary file? carry = 1: yes. Otherwise like IsDir.
```

### `Fs.Delete(_, keep base, focus counter)`

*method*

```text
Delete: deletes a file (not a directory).
```

### `Fs.MakeDir(_, keep base, focus counter)`

*method*

```text
MakeDir: creates a directory (permissions 0755). If it exists already: carry = 0, $counter = 17.
```

### `Fs.RemoveDir(_, keep base, focus counter)`

*method*

```text
RemoveDir: deletes an empty directory.
```

### `Fs.Rename(_, keep base, keep temp, focus counter)`

*method*

```text
Rename: renames $base to $temp (or moves within the same file system). An existing file $temp is replaced.
```

