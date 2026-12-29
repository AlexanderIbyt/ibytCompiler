# ExFat

**Read files from exFAT drives (large USB sticks and SD cards; with ibyt_bare and ibyt_app).**

## Include

```
import <ExFat.ibyt>
```

Call: `call ExFat.Method(...)` (register lists and effects are given at the methods below).

## Overview

```text
Purpose:    reads directories and files from sticks, cards and disks formatted with exFAT (this is how sticks over 32 GB and
            SD cards from 64 GB are usually formatted). Read only, nothing is written. The calls are the same as in Ntfs and Fat.
Structure:  Disk reads sectors (512 bytes). ExFat mounts a partition (Mount: drive and start sector, which Fat.Part supplies),
            reads directories as a sequence of 32-byte entries (file, data stream, name pieces) and files through their cluster chain
            in the FAT or, if the entry says so, as a contiguous area without the FAT.
Usage:      import <Disk.ibyt> and import <ExFat.ibyt> (libraries do not import each other). The partitions and their type
            (5 = exFAT) are found by Fat.Scan / Fat.Part, so Fat must be imported too.
            prepare $base: 0x81, $work: start sector call ExFat.Mount(keep base, keep work, keep temp, focus counter)  → Carry = 1: ok. Carry = 0: $counter = error
            call ExFat.Info(focus value, focus counter)  → $counter = bytes per cluster, $value = number of clusters
            call ExFat.Label(focus base)                             → $pBase = name of the drive (0-terminated, may be empty)
            prepare $pBase: "/Photos" call ExFat.DirOpen(keep base, keep work, keep temp, focus counter)  → open a directory for walking through it ("/" or "" = root)
            call ExFat.DirNext(keep base, keep work, keep temp, focus value, focus unit, focus counter)
                   → Carry = 1: $counter = size, $value = first cluster, $unit = attributes (bit 4 = directory, bit 0 = read-only, 1 = hidden, 2 = system)
                     Carry = 0: end ($counter = 0) or error ($counter = number, see below)
            call ExFat.Name(focus base)                              → $pBase = name of the last entry (0-terminated)
            call ExFat.Stamp(focus counter)                          → $counter = time of the last change of the last entry (bits 0-4 seconds/2, 5-10 minute,
                                                                        11-15 hour, 16-20 day, 21-24 month, 25-31 year since 1980)
            prepare $pBase: "/Photos/a.jpg" call ExFat.Open(keep base, keep work, keep temp, focus counter)  → Carry = 1: $counter = size in bytes
            prepare $pTemp: buffer, $work: count call ExFat.Read(keep base, keep work, keep temp, focus counter)  → reads from the current position
                   $counter = bytes read (0 at the end of the file, fewer than asked only at the end)
            prepare $base: position call ExFat.Seek(keep base, focus counter)  → $counter = new position (at most the size)
            call ExFat.Size(focus counter)  /  call ExFat.Pos(focus counter)  → size / current position of the open file
            call ExFat.Unmount(_)  /  call ExFat.BiosError(focus counter)
Errors:     1 read error (ExFat.BiosError gives the code), 2 not exFAT, 3 layout not supported (sector not 512 bytes, cluster over
            32 MiB), 6 not found (path), 7 wrong kind (file instead of directory or the other way round), 8 nothing mounted or
            nothing open, 9 directory or cluster chain damaged.
Paths:      separator / or \, upper and lower case do not matter (ASCII). Names are Unicode: characters above 255 become ?, the German
            umlauts and the ß are given in the PC character set CP437 (as in Fat). "." in the path means here, ".." is not understood.
            Exactly one partition is always mounted, with one file and one directory open.
```

## Example

Mount an exFAT drive, show its name, list the root and read a file. Compiled and run in QEMU as the second drive (0x81) with a self-built image that `fsck.exfat` accepts as clean (label IBYT, `HELLO.TXT`, folder `Photos` with `a.txt`); the screen shows `IBYT`, `HELLO.TXT`, `Photos` and `file in a subfolder`. Earlier tests used images with cluster sizes from 512 bytes to 32 KiB; not yet on real hardware.

```
ibyt_bare
import <BasicBare.ibyt>
import <Disk.ibyt>
import <ExFat.ibyt>

byte Buf[64]                                       // zero bytes at the end terminate the text

Start{
    prepare $base: 0x81, $work: 0                  // second drive, the partition starts at sector 0
    call ExFat.Mount(keep base, keep work, keep temp, focus counter)
    goto_flag not_carry Failed↓

    call ExFat.Label(focus base)
    prepare $base
    call BasicBare.Print(keep base, item)          // drive name
    prepare $pBase: "\n"
    call BasicBare.Print(keep base, item)

    prepare $pBase: "/"
    call ExFat.DirOpen(keep base, keep work, keep temp, focus counter)
    goto_flag not_carry Failed↓
    ->Next
        call ExFat.DirNext(keep base, keep work, keep temp, focus value, focus unit, focus counter)
        goto_flag not_carry Listed↓
        call ExFat.Name(focus base)
        prepare $base
        call BasicBare.Print(keep base, item)
        prepare $pBase: "\n"
        call BasicBare.Print(keep base, item)
        goto Next↑

    ->Listed
        prepare $pBase: "/Photos/a.txt"
        call ExFat.Open(keep base, keep work, keep temp, focus counter)
        goto_flag not_carry Failed↓
        prepare $pTemp: Buf, $work: 40
        call ExFat.Read(keep base, keep work, keep temp, focus counter)   // $counter bytes are in Buf
        prepare $pBase: Buf
        call BasicBare.Print(keep base, item)
        goto Stop↓

    ->Failed
        prepare $pBase: "Error\n"
        call BasicBare.Print(keep base, item)
    ->Stop
    goto Stop↑
}
```

The partition is found by `Fat.Scan` / `Fat.Part` (type 5 = exFAT, start sector in `$counter`). A whole drive without a partition table starts at sector 0 (as in the example).

## Use in a program (a folder listing with sizes)

A file manager, a photo viewer or a loader shows what is on a stick before it opens anything: `DirOpen`, then `DirNext` until Carry = 0, `Name` for the name, `$counter` for the size and `$unit` for the attributes (bit 4 = folder). The size (`$counter`) and the attributes (`$unit`) stay in their registers while the name is printed. Compiled and run in QEMU with the same image: `HELLO.TXT  26 bytes` and `Photos  <folder>`.

```
ibyt_bare
import <BasicBare.ibyt>
import <Disk.ibyt>
import <ExFat.ibyt>

Start{
    prepare $base: 0x81, $work: 0
    call ExFat.Mount(keep base, keep work, keep temp, focus counter)
    goto_flag not_carry Failed↓
    prepare $pBase: "/"
    call ExFat.DirOpen(keep base, keep work, keep temp, focus counter)
    goto_flag not_carry Failed↓
    ->Next
        call ExFat.DirNext(keep base, keep work, keep temp, focus value, focus unit, focus counter)
        goto_flag not_carry Stop↓
        call ExFat.Name(focus base)
        prepare $base
        call BasicBare.Print(keep base, item)
        $value: $unit                              // $counter (size) and $unit (attributes) stay in their registers
        $value &: 16                               // bit 4 = directory
        compare ($value > 0) goto_true Folder↓
        prepare $pBase: "  "
        call BasicBare.Print(keep base, item)
        $base: $counter
        prepare $base
        call BasicBare.PrintInt(keep base, item)
        prepare $pBase: " bytes"
        call BasicBare.Print(keep base, item)
        goto Line↓
        ->Folder
        prepare $pBase: "  <folder>"
        call BasicBare.Print(keep base, item)
        ->Line
        prepare $pBase: "\n"
        call BasicBare.Print(keep base, item)
        goto Next↑
    ->Failed
    prepare $pBase: "Error\n"
    call BasicBare.Print(keep base, item)
    ->Stop
    goto Stop↑
}
```

## Pitfall

Only one partition, one open file and one open directory exist at a time: a second `Open` or `DirOpen` replaces the first. `DirNext` ends with Carry = 0 both at the end of the directory (`$counter` = 0) and on an error (`$counter` = number): test `$counter` before saying "done".
Names are Unicode but come out in CP437: characters above 255 become `?`. The buffer for `Read` must lie below 1 GiB. exFAT is read only here: `FatWrite` writes to FAT drives only.

## Notes

- Files with the flag "no FAT chain" (most of those that were written in one piece) are read by ExFat with a single access, even for large read requests.
- Bytes behind the valid length of a file (preallocated space) are read by ExFat as zeros.
- Deleted entries are skipped.
- Sectors of 512 bytes only.
- Buffers must be below 1 GiB.
- ExFat calls Disk.SetDrive itself.
- The methods leave base, work and temp unchanged (except what the list names with focus); all other registers may change.

## Methods

### `ExFat.Mount(keep base, keep work, keep temp, focus counter)`

*asm method*  ·  prepare `$base@Drive, $work@Start`

```text
Mount: $base = BIOS drive, $work = start sector of the partition (Fat.Part) → mounts the exFAT drive.
Carry = 1: ok. Carry = 0: $counter (r12) = error (1 read error, 2 not exFAT, 3 layout not supported).
```

### `ExFat.Unmount(_)`

*asm method*

```text
Unmount: forgets the mounted partition, the open file and the open directory.
```

### `ExFat.BiosError(focus counter)`

*asm method*

```text
BiosError: → $counter (r12) = BIOS error code of the last failed read.
```

### `ExFat.Info(focus value, focus counter)`

*asm method*

```text
Info: → Carry = 1: $counter = bytes per cluster, $value = number of clusters. Carry = 0: nothing mounted.
```

### `ExFat.Label(focus base)`

*asm method*

```text
Label: → $pBase (r14) = name of the drive (0-terminated, may be empty). Changes: only r14.
```

### `ExFat.DirOpen(keep base, keep work, keep temp, focus counter)`

*asm method*  ·  prepare `$base@Path`

```text
DirOpen: $pBase = path (0-terminated) → opens the directory for walking through it ("/" or "" = root). Carry = 1: ok. Carry = 0: $counter (r12) = error.
```

### `ExFat.DirNext(keep base, keep work, keep temp, focus value, focus unit, focus counter)`

*asm method*

```text
DirNext: → Carry = 1: next entry: $counter (r12) = size in bytes, $value (r8) = first cluster, $unit (r9) = attributes
(bit 4 = directory, bit 0 = read-only, 1 = hidden, 2 = system); the name is then at ExFat.Name.
Carry = 0: end ($counter = 0) or error ($counter = number) or nothing open (8).
```

### `ExFat.Name(focus base)`

*asm method*

```text
Name: → $pBase (r14) = name of the last entry from DirNext (0-terminated). Changes: only r14.
```

### `ExFat.Stamp(focus counter)`

*asm method*

```text
Stamp: → $counter (r12) = time of the last change of the last entry (date and time as in FAT: bits 0-4 seconds/2, 5-10 minute,
11-15 hour, 16-20 day, 21-24 month, 25-31 year since 1980). Changes: only r12.
```

### `ExFat.Open(keep base, keep work, keep temp, focus counter)`

*asm method*  ·  prepare `$base@Path`

```text
Open: $pBase = path (0-terminated) → opens the file for reading (position 0). Carry = 1: $counter (r12) = size in bytes.
Carry = 0: $counter = error (6 not found, 7 is a directory, 8 nothing mounted).
```

### `ExFat.Read(keep base, keep work, keep temp, focus counter)`

*asm method*  ·  prepare `$temp@Target, $work@Count`

```text
Read: $pTemp = target (below 1 GiB), $work = number of bytes → reads from the current position of the open file. Carry = 1: $counter (r12) = bytes
read (smaller than asked only at the end of the file, 0 = end). Carry = 0: $counter = error (1 read error, 8 no file open, 9 damaged).
$pTemp and $work stay unchanged.
```

### `ExFat.Seek(keep base, focus counter)`

*asm method*  ·  prepare `$base@Position`

```text
Seek: $base = new position in the open file → $counter (r12) = the position (at most the size). Without an open file: 0.
```

### `ExFat.Size(focus counter)`

*asm method*

```text
Size: → $counter (r12) = size of the open file (0 without an open file).
```

### `ExFat.Pos(focus counter)`

*asm method*

```text
Pos: → $counter (r12) = current position in the open file (0 without an open file).
```
