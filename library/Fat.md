# Fat

**Read files from FAT drives (FAT12, FAT16, FAT32; with ibyt_bare and ibyt_app).**

## Include

```
import <Fat.ibyt>
```

Call: `call Fat.Method(...)` (register lists and effects are given at the methods below).

## Overview

```text
Purpose:    reads directories and files from hard disks, SSDs and USB sticks formatted with FAT (almost all
            sticks and the EFI system partition of all PCs are formatted that way). Read only, nothing is written.
Structure:  Disk reads sectors (LBA, 512 bytes). Fat first looks for the partitions (sector 0 as a boot sector without a partition table
            "superfloppy", MBR with four entries, GPT behind the protective MBR), recognizes FAT12/16/32, NTFS and exFAT by the boot sector and
            mounts a FAT partition (Mount). After that directories can be walked through and files can be read one after the other.
Usage:      import <Disk.ibyt> and import <Fat.ibyt> (libraries do not import each other).
            prepare $base: 0x81 call Fat.Scan(keep base, keep work, keep temp, focus counter)               → Carry = 1: $counter = number of partitions (0: none found)
            prepare $base: No call Fat.Part(keep base, focus value, focus unit, focus counter)                → No from 1: $counter = start sector, $value = size in sectors,
                                                          $unit = type (1 FAT12, 2 FAT16, 3 FAT32, 4 NTFS, 5 exFAT, 6 other)
            prepare $base: 0x81, $work: 0 call Fat.Mount(keep base, keep work, keep temp, focus value, focus counter)    → mount a partition; $work = 0: the first FAT partition, otherwise the number (from 1).
                                                          Carry = 1: ok. Carry = 0: $counter = error (see below)
            call Fat.Info(focus value, focus unit, focus counter)                             → $counter = 12, 16 or 32, $value = bytes per cluster, $unit = number of clusters
            call Fat.Label(focus base)                            → $pBase = name of the drive (0-terminated, may be empty)
            call Fat.Free(keep base, keep work, keep temp, focus counter)                             → $counter = free clusters (reads the whole FAT, a few seconds on large sticks)
            prepare $pBase: "/apps" call Fat.DirOpen(keep base, keep work, keep temp, focus counter, item)         → open a directory for walking through it ("/" or "" = root)
            call Fat.DirNext(keep base, keep work, keep temp, focus value, focus unit, focus counter)                          → Carry = 1: $counter = size, $value = first cluster, $unit = attributes
                                                          (bit 4 = directory, bit 0 = read-only, 1 = hidden, 2 = system)
                                                          Carry = 0: end ($counter = 0) or read error ($counter = 1)
            call Fat.Name(focus base)                             → $pBase = name of the last entry (0-terminated)
            call Fat.Stamp(focus value, focus counter)                            → $counter = FAT date, $value = FAT time of the last entry
            prepare $pBase: "/apps/diskcheck.app" call Fat.Open(keep base, keep work, keep temp, focus counter, item)  → Carry = 1: $counter = size in bytes. Carry = 0: $counter = error
            prepare $pTemp: buffer, $work: count call Fat.Read(keep base, keep work, keep temp, keep value, keep unit, focus counter, item, admin)  → reads from the current position, Carry = 1: $counter = bytes read
                                                          (0 at the end of the file, fewer than asked only at the end)
            prepare $base: position call Fat.Seek(keep base, focus counter)              → $counter = new position (at most the size)
            call Fat.Size(focus counter)  /  call Fat.Pos(focus counter)          → $counter = size / current position of the open file
            call Fat.Unmount(_)                          → forgets the mounted partition
            call Fat.BiosError(focus counter)                        → $counter = BIOS error code of the last failed read
Errors:     1 read error (Fat.BiosError gives the code), 2 not found (path) or no FAT partition, 3 wrong kind (file instead of
            directory or the other way round), 4 this partition number does not exist, 5 this partition is not FAT, 6 NTFS (not
            supported), 7 exFAT (not supported), 8 nothing mounted or no file open, 9 cluster chain damaged.
Paths:      separator / or \, upper and lower case do not matter, long file names (Unicode is mapped to ASCII and the German umlauts of the
            PC character set CP437, otherwise ?). "." and ".." in a directory are skipped by DirNext and are not understood in paths.
            Exactly one partition is always mounted, with one file / one directory open.
Notes:      Sectors of 512 bytes (Mount reports other sizes as not FAT). Extended partitions (logical drives in the MBR) are
            not searched. Buffers must be below 1 GiB. Fat calls Disk.SetDrive itself (the drive of Mount/Scan).
            The methods change only their output registers and rax, rcx, rdx, rsi, rdi, r11.
```

## Example

Mount the second drive (for example a USB stick), list `/apps` and read a file in pieces (tested in QEMU with FAT12, FAT16 and FAT32, MBR and GPT; not yet on real hardware):

```
ibyt_bare
import <BasicBare.ibyt>
import <Disk.ibyt>
import <Fat.ibyt>

byte Buf[4096]

Start{
    $base@Drive: 0x81                // second drive (see Disk.Info)
    $work@Partition: 0               // 0 = the first FAT partition
    prepare $base@Drive, $work@Partition
    call Fat.Mount(keep base, keep work, keep temp, focus value, focus counter)
    goto_flag not_carry Failed

    $pBase@Path: "/apps"
    prepare $base@Path
    call Fat.DirOpen(keep base, keep work, keep temp, focus counter, item)
    goto_flag not_carry Failed

    ->Next->
        call Fat.DirNext(keep base, keep work, keep temp, focus value, focus unit, focus counter)
        goto_flag not_carry End
        call Fat.Name(focus base)           // $pBase = Name
        prepare $base@Text
        call BasicBare.Print(keep base, item)
        $base@Char: 10
        prepare $base@Char
        call BasicBare.PutChar(keep base, item, admin)
        goto Next↑

    ->End->
        $pBase@Path: "/apps/diskcheck.app"
        prepare $base@Path
        call Fat.Open(keep base, keep work, keep temp, focus counter, item)
        goto_flag not_carry Failed

        ->Read->
            $pTemp@Target: Buf
            $work@Count: 4096
            prepare $temp@Target, $work@Count
            call Fat.Read(keep base, keep work, keep temp, keep value, keep unit, focus counter, item, admin)
            goto_flag not_carry Failed
            compare ($counter@Got = 0) goto_true Done
            // ... $counter bytes are in Buf ...
            goto Read↑

    ->Done->
        exit

    ->Failed->
        $pBase@Text: "Error\n"
        prepare $base@Text
        call BasicBare.Print(keep base, item)
        exit
}
```

## Notes

- **Read only.** Fat writes nothing to the drive.
- **One partition, one file.** Exactly one partition is always mounted and one file or directory is open. If you need several files at the same time, read them one after the other.
- **Partitions.** `Scan` recognizes drives without a partition table (a boot sector in sector 0, for example floppy disks and some sticks), MBR (four entries) and GPT (the first 64 entries, at most 16 are remembered). Extended partitions with logical drives in the MBR are not searched. The type of a partition comes from the boot sector, not from the type byte of the table.
- **FAT12/16/32.** Fat recognizes FAT32 by the fields of the boot sector (like Linux), FAT12 and FAT16 by the number of clusters. NTFS and exFAT are recognized and rejected with errors 6 and 7, so that a program can say "this is NTFS" instead of "empty".
- **Names.** Long names (VFAT) are read; characters above 255 become `?`, the German umlauts and the ß are given in the PC character set CP437 (as BasicBare shows them too). Names in paths are compared without regard to upper/lower case. The short name (`PROGRA~1`) cannot be found if a long name exists. `DirNext` does not show the entries `.` and `..`, in paths `.` means "here", `..` is not understood.
- **Speed.** Every access goes through the BIOS (two mode switches per call). Fat reads contiguous sectors of a cluster in one call; files with large clusters (`$work` large) are therefore much faster than many small reads. `Free` reads the whole FAT.
- **Sector size.** Only drives with 512 bytes per sector (like Disk).

## Methods

### `Fat.Scan(keep base, keep work, keep temp, focus counter)`

*asm method*

```text
Scan: $base = BIOS drive → looks for the partitions. Carry = 1: $counter (r12) = number of partitions (0 = none, not even a single
boot sector). Carry = 0: sector 0 not readable, $counter = BIOS error code. Unmounts a mounted partition.
```

### `Fat.Part(keep base, focus value, focus unit, focus counter)`

*asm method*

```text
Part: $base = number (from 1) of a partition from Scan (or Mount) → Carry = 1: $counter = start sector, $value (r8) = size in sectors,
$unit (r9) = type (1 FAT12, 2 FAT16, 3 FAT32, 4 NTFS, 5 exFAT, 6 other). Carry = 0: there is no such number.
```

### `Fat.Mount(keep base, keep work, keep temp, focus value, focus counter)`

*asm method*

```text
Mount: $base = BIOS drive, $work = partition (0 = the first FAT partition, otherwise the number from Scan from 1) → mounts it.
Carry = 1: ok. Carry = 0: $counter (r12) = error (1 read error, 2 no FAT partition, 4 number does not exist, 5 not FAT, 6 NTFS, 7 exFAT).
```

### `Fat.Unmount(_)`

*asm method*

```text
Unmount: forgets the mounted partition and the open file. Changes: nothing.
```

### `Fat.BiosError(focus counter)`

*asm method*

```text
BiosError: → $counter (r12) = BIOS error code of the last failed read. Changes: only r12.
```

### `Fat.Info(focus value, focus unit, focus counter)`

*asm method*

```text
Info: → Carry = 1: $counter (r12) = 12, 16 or 32, $value (r8) = bytes per cluster, $unit (r9) = number of clusters.
Carry = 0: nothing mounted.
```

### `Fat.Label(focus base)`

*asm method*

```text
Label: → $pBase (r14) = name of the drive from the boot sector (0-terminated, at most 11 characters, may be empty). Changes: only r14.
```

### `Fat.Free(keep base, keep work, keep temp, focus counter)`

*asm method*

```text
Free: → Carry = 1: $counter (r12) = free clusters. Reads the whole FAT (about 8000 sectors on a 32 GB stick, a few seconds).
Carry = 0: nothing mounted (error 8) or read error (error 1).
```

### `Fat.DirOpen(keep base, keep work, keep temp, focus counter, item)`

*asm method*

```text
DirOpen: $pBase = path of a directory ("/" or "" = root) → Carry = 1: ready for DirNext. Carry = 0: $counter = error (1, 2, 3, 8).
```

### `Fat.DirNext(keep base, keep work, keep temp, focus value, focus unit, focus counter)`

*asm method*

```text
DirNext: → Carry = 1: next entry: $counter (r12) = size in bytes, $value (r8) = first cluster, $unit (r9) = attributes;
the name is then at Fat.Name. Carry = 0: end ($counter = 0) or read error ($counter = 1) or nothing open (8).
```

### `Fat.Name(focus base)`

*asm method*

```text
Name: → $pBase (r14) = name of the last entry of DirNext (or of the end of the path of Open), 0-terminated. Changes: only r14.
```

### `Fat.Stamp(focus value, focus counter)`

*asm method*

```text
Stamp: → $counter (r12) = FAT date (bits 0-4 day, 5-8 month, 9-15 year since 1980), $value (r8) = FAT time (bits 0-4 seconds/2, 5-10 minute,
11-15 hour) of the last entry of DirNext. Changes: r12, r8.
```

### `Fat.Open(keep base, keep work, keep temp, focus counter, item)`

*asm method*

```text
Open: $pBase = path of a file → Carry = 1: opened, $counter (r12) = size in bytes, read position 0. Carry = 0: $counter = error (1, 2, 3 = is a
directory, 8 = nothing mounted). Only one file is open at a time.
```

### `Fat.Read(keep base, keep work, keep temp, keep value, keep unit, focus counter, item, admin)`

*asm method*

```text
Read: $pTemp = target (below 1 GiB), $work = number of bytes → reads from the current position of the open file. Carry = 1: $counter (r12) = bytes
bytes (smaller than asked only at the end of the file, 0 = end). Carry = 0: $counter = error (1 read error, 8 no file open, 9 chain damaged);
what was read before is in the buffer. $pTemp and $work stay unchanged.
```

### `Fat.Seek(keep base, focus counter)`

*asm method*

```text
Seek: $base = new position in the open file (limited to the size) → $counter (r12) = new position. Carry = 0: no file open (8).
```

### `Fat.Size(focus counter)`

*asm method*

```text
Size: → $counter (r12) = size of the open file (0 without an open file). Changes: only r12.
```

### `Fat.Pos(focus counter)`

*asm method*

```text
Pos: → $counter (r12) = current read position of the open file (0 without an open file).
```

