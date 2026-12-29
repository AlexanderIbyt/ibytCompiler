# Ntfs

**Read files from NTFS drives (Windows format; with ibyt_bare and ibyt_app).**

## Include

```
import <Ntfs.ibyt>
```

Call: `call Ntfs.Method(...)` (register lists and effects are given at the methods below).

## Overview

```text
Purpose:    reads directories and files from hard disks, SSDs and USB sticks formatted with NTFS (the Windows disk).
            Read only, nothing is written. The calls are the same as for Fat (Mount, DirOpen, DirNext, Name, Open, Read ...).
Structure:  Disk reads sectors (512 bytes). Ntfs attaches a partition (Mount: drive and start sector, which Fat.Part returns),
            reads the Master File Table (MFT) with its run list, finds directories through the index ($I30: root in the MFT record,
            the rest in index blocks) and reads files through their runs. Small files live in the MFT record itself (resident).
Usage:      import <Disk.ibyt> and import <Ntfs.ibyt> (libraries do not import each other). The partitions and their type
            (4 = NTFS) are found by Fat.Scan / Fat.Part, so Fat has to be imported as well.
            prepare $base: 0x81, $work: start sector call Ntfs.Mount(keep base, keep work, keep temp, focus counter)  → Carry = 1: ok. Carry = 0: $counter = error
            call Ntfs.Info(focus value, focus unit, focus counter)  → $counter = bytes per cluster, $value = bytes per MFT record, $unit = number of clusters
            call Ntfs.Label(focus base)                             → $pBase = name of the drive (0-terminated, may be empty)
            prepare $pBase: "/Users" call Ntfs.DirOpen(keep base, keep work, keep temp, focus counter)  → open a directory for iteration ("/" or "" = root)
            call Ntfs.DirNext(keep base, keep work, keep temp, focus value, focus unit, focus counter)
                   → Carry = 1: $counter = size, $value = MFT number, $unit = attributes (bit 4 = directory, bit 0 = read-only, 1 = hidden, 2 = system)
                     Carry = 0: end ($counter = 0) or error ($counter = number, see below)
            call Ntfs.Name(focus base)                              → $pBase = name of the last entry (0-terminated)
            call Ntfs.Stamp(focus counter)                          → $counter = time of the last change of the last entry (FILETIME: 100 ns since 1 Jan 1601)
            prepare $pBase: "/Windows/win.ini" call Ntfs.Open(keep base, keep work, keep temp, focus counter)  → Carry = 1: $counter = size in bytes
            prepare $pTemp: buffer, $work: count call Ntfs.Read(keep base, keep work, keep temp, focus counter)  → reads from the current position
                   $counter = bytes read (0 at the end of the file, fewer than asked only at the end)
            prepare $base: position call Ntfs.Seek(keep base, focus counter)  → $counter = new position (at most the size)
            call Ntfs.Size(focus counter)  /  call Ntfs.Pos(focus counter)  → size / current position of the open file
            call Ntfs.Unmount(_)  /  call Ntfs.BiosError(focus counter)
Errors:     1 read error (Ntfs.BiosError gives the code), 2 not NTFS, 3 layout not supported (sector not 512 bytes, unusual
            cluster size or record size), 4 MFT damaged, 5 not supported (attribute list for very fragmented files,
            compressed or encrypted, more than 128 runs), 6 not found (path), 7 wrong type (file instead of directory or
            the other way round), 8 nothing mounted or nothing open, 9 record or index damaged.
Paths:      separator / or \, upper and lower case do not matter (ASCII). Names are Unicode: characters above 255 become ?, the German
            umlauts and the ß are given in the PC character set CP437 (as in Fat). "." in the path means here, ".." is not understood.
            Exactly one partition is always mounted, with one file and one directory open.
```

## Example

Mount an NTFS drive, list the root and read a file (tested in QEMU with NTFS images, cluster 512 bytes to 64 KiB, with and without a partition table; not yet on real hardware):

```
ibyt_bare
import <BasicBare.ibyt>
import <Disk.ibyt>
import <Ntfs.ibyt>

byte Buf[4096]

Start{
    prepare $base: 0x81, $work: 0          // second drive, partition starts at sector 0
    call Ntfs.Mount(keep base, keep work, keep temp, focus counter)
    goto_flag not_carry Failed

    prepare $pBase: "/"
    call Ntfs.DirOpen(keep base, keep work, keep temp, focus counter)
    goto_flag not_carry Failed
    ->Next->
        call Ntfs.DirNext(keep base, keep work, keep temp, focus value, focus unit, focus counter)
        goto_flag not_carry Listed
        call Ntfs.Name(focus base)
        prepare $base
        call BasicBare.Print(keep base, item)
        prepare $pBase: "\n"
        call BasicBare.Print(keep base, item)
        goto Next↑

    ->Listed
        prepare $pBase: "/docs/readme.txt"
        call Ntfs.Open(keep base, keep work, keep temp, focus counter)
        goto_flag not_carry Failed
        prepare $pTemp: Buf, $work: 4000
        call Ntfs.Read(keep base, keep work, keep temp, focus counter)   // $counter bytes are in Buf
        exit

    ->Failed
        prepare $pBase: "Error\n"
        call BasicBare.Print(keep base, item)
        exit
}
```

The partition is found by `Fat.Scan` / `Fat.Part` (type 4 = NTFS, start sector in `$counter`). A whole drive without a partition table starts at sector 0.

## Notes

- The size in DirNext comes from the index of the directory and can be out of date for files that are currently open; Open and Size give the real size.
- Sparse files are read (holes are zeros).
- Not read are compressed and encrypted files (error 5), files whose runs are in an attribute list, and directories with index blocks in an attribute list.
- Sectors of 512 bytes only, MFT records of 1024 to 4096 bytes, index blocks up to 8192 bytes.
- An entry with a short DOS name (PROGRA~1) is not shown twice: DirNext returns only the long name.
- Buffers must be below 1 GiB.
- Ntfs calls Disk.SetDrive itself.
- The methods leave base, work and temp unchanged (except what the list names with focus); all other registers may change.

## Methods

### `Ntfs.Mount(keep base, keep work, keep temp, focus counter)`

*asm method*

```text
Mount: $base = BIOS drive, $work = start sector of the partition (Fat.Part) → attaches the NTFS drive.
Carry = 1: ok. Carry = 0: $counter (r12) = error (1 read error, 2 not NTFS, 3 layout not supported, 4 MFT damaged, 5 not supported).
```

### `Ntfs.Unmount(_)`

*asm method*

```text
Unmount: forgets the mounted partition, the open file and the open directory.
```

### `Ntfs.BiosError(focus counter)`

*asm method*

```text
BiosError: → $counter (r12) = BIOS error code of the last failed read.
```

### `Ntfs.Info(focus value, focus unit, focus counter)`

*asm method*

```text
Info: → Carry = 1: $counter = bytes per cluster, $value = bytes per MFT record, $unit = number of clusters. Carry = 0: nothing mounted.
```

### `Ntfs.Label(focus base)`

*asm method*

```text
Label: → $pBase (r14) = name of the drive (0-terminated, may be empty). Changes: only r14.
```

### `Ntfs.DirOpen(keep base, keep work, keep temp, focus counter)`

*asm method*

```text
DirOpen: $pBase = path (0-terminated) → opens the directory for walking through it ("/" or "" = root). Carry = 1: ok. Carry = 0: $counter (r12) = error.
```

### `Ntfs.DirNext(keep base, keep work, keep temp, focus value, focus unit, focus counter)`

*asm method*

```text
DirNext: → Carry = 1: next entry: $counter (r12) = size in bytes, $value (r8) = number of the MFT record, $unit (r9) = attributes
(bit 4 = directory, bit 0 = read-only, 1 = hidden, 2 = system); the name is then at Ntfs.Name.
Carry = 0: end ($counter = 0) or error ($counter = number) or nothing open (8).
```

### `Ntfs.Name(focus base)`

*asm method*

```text
Name: → $pBase (r14) = name of the last entry from DirNext (0-terminated). Changes: only r14.
```

### `Ntfs.Stamp(focus counter)`

*asm method*

```text
Stamp: → $counter (r12) = time of the last change of the last entry (FILETIME: 100 ns steps since 1 Jan 1601). Changes: r12 only.
```

### `Ntfs.Open(keep base, keep work, keep temp, focus counter)`

*asm method*

```text
Open: $pBase = path (0-terminated) → opens the file for reading (position 0). Carry = 1: $counter (r12) = size in bytes.
Carry = 0: $counter = error (6 not found, 7 is a directory, 5 not supported, 8 nothing mounted).
```

### `Ntfs.Read(keep base, keep work, keep temp, focus counter)`

*asm method*

```text
Read: $pTemp = target (below 1 GiB), $work = number of bytes → reads from the current position of the open file. Carry = 1: $counter (r12) = bytes
read (smaller than asked only at the end of the file, 0 = end). Carry = 0: $counter = error (1 read error, 8 no file open, 9 damaged).
$pTemp and $work stay unchanged.
```

### `Ntfs.Seek(keep base, focus counter)`

*asm method*

```text
Seek: $base = new position in the open file → $counter (r12) = the position (at most the size). Without an open file: 0.
```

### `Ntfs.Size(focus counter)`

*asm method*

```text
Size: → $counter (r12) = size of the open file (0 without an open file).
```

### `Ntfs.Pos(focus counter)`

*asm method*

```text
Pos: → $counter (r12) = current position in the open file (0 without an open file).
```
