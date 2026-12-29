# FatWrite

**Save files to FAT drives: Save, Mkdir, Delete (FAT12, FAT16, FAT32; with ibyt_bare and ibyt_app).**

## Include

```
import <BasicBare.ibyt>
import <Bios.ibyt>
import <Disk.ibyt>
import <Fat.ibyt>
import <FatWrite.ibyt>
```

Call: `call FatWrite.Method(...)` (register lists and effects are given at the methods below). Mount the partition with `Fat.Mount` first, exactly as for reading.

## Overview

```text
Purpose:    Writes a file to the partition mounted with Fat: an existing file is replaced, a new one is created (short name 8.3, or a long name
            with a short-name alias, as Windows and Linux do it). ASCII names only. Also Mkdir (create a folder) and Delete (delete a file or an empty folder).
            The time stamps come from the clock of the computer (CMOS).
Flow:       For an existing file new clusters are allocated and written first, then the entry is switched over, and at the end the old
            clusters are freed. With an error before that the old file stays untouched.
Errors:     In $counter when Carry = 0:  1 read error, 2 path (folder) not found, 3 target is a directory or a part before it is not one,
            8 nothing mounted, 10 disk full, 11 write error, 12 directory full, 13 name not allowed (Delete: root or no name),
            14 file is write-protected, 15 short name already taken (too many similar names).
            Delete in addition: 17 folder is not empty.  Mkdir in addition: 16 exists already.
Notes:      Buffers below 1 GiB. All FAT copies are written. FSInfo (FAT32) is set to "unknown". The methods change only rax, rcx, rdx, rsi, rdi, r11
            and $counter. After the call no file and no directory is open any more (Fat is reset).
Tested:     In QEMU on a FAT16 drive (second drive, BIOS drive 0x81): folder and file created, file replaced, file deleted; fsck.fat reports no error.
            Not yet tested on real hardware.
```

## Methods

### `FatWrite.Save(keep base, keep work, keep temp, keep value, keep unit, focus counter, item, admin)`

*asm method*  ·  prepare `$base@Path, $temp@Data, $work@Count`

```text
Save: $pBase = path, $pTemp = data, $work = number of bytes → saves the file (replaces a file of the same name).
Carry = 1: done. Carry = 0: $counter = error (see Errors).
```

### `FatWrite.Delete(keep base, keep work, keep temp, keep value, keep unit, focus counter, item)`

*asm method*  ·  prepare `$base@Path`

```text
Delete: $pBase = path of a file or an empty folder → deletes it. Carry = 1: done. Carry = 0: $counter = error (like Save; in addition 17 = folder is not empty).
```

### `FatWrite.Mkdir(keep base, keep work, keep temp, keep value, keep unit, focus counter, item, admin)`

*asm method*  ·  prepare `$base@Path`

```text
Mkdir: $pBase = path of the new folder (the folder before it must exist) → creates it (with . and ..). Carry = 1: done.
Carry = 0: $counter = error (like Save; in addition 16 = exists already).
```

## Example

```
ibyt_bare
import <BasicBare.ibyt>
import <Bios.ibyt>
import <Disk.ibyt>
import <Fat.ibyt>
import <FatWrite.ibyt>

// Writes a folder and a text file to the second drive (BIOS drive 0x81, for example a USB stick), then deletes nothing.
Start{
    prepare $base@Drive: 0x81, $work@Partition: 0
    call Fat.Mount(keep base, keep work, keep temp, focus value, focus counter)
    goto_flag not_carry Failed

    prepare $pBase@Path: "/docs"
    call FatWrite.Mkdir(keep base, keep work, keep temp, keep value, keep unit, focus counter, item, admin)
    goto_flag not_carry Failed

    prepare $pBase@Path: "/docs/note.txt", $pTemp@Data: "Hello from ibyt\n", $work@Count: 16
    call FatWrite.Save(keep base, keep work, keep temp, keep value, keep unit, focus counter, item, admin)
    goto_flag not_carry Failed

    prepare $pBase@Text: "saved\n"
    call BasicBare.Print(keep base, item)
    exit

    ->Failed
    prepare $base@Code: $counter                         // the error code of Mount or of FatWrite stands in $counter
    call BasicBare.PrintInt(keep base, item)
    prepare $pBase@Text: " = error\n"
    call BasicBare.Print(keep base, item)
}
```

Output `saved`. Tested with a second QEMU drive (`-drive format=raw,file=fat.img,if=ide,index=1`, made with `mkfs.vfat -C -F 16 fat.img 20480`):
`/docs/note.txt` is there with the text `Hello from ibyt`.

## Use in a program (replace a file, delete another, keep going when a folder exists)

A program that saves its data on every run calls `Mkdir` for its folder (error 16 means it is there already and is fine), then `Save` for each file:
a file of the same name is replaced safely, and when something goes wrong before the switch-over the old file stays as it was.

```
ibyt_bare
import <BasicBare.ibyt>
import <Bios.ibyt>
import <Disk.ibyt>
import <Fat.ibyt>
import <FatWrite.ibyt>

// Replace a file and delete another one. A folder that exists already (error 16) is fine.
Start{
    prepare $base@Drive: 0x81, $work@Partition: 0
    call Fat.Mount(keep base, keep work, keep temp, focus value, focus counter)
    goto_flag not_carry Failed

    prepare $pBase@Path: "/docs"
    call FatWrite.Mkdir(keep base, keep work, keep temp, keep value, keep unit, focus counter, item, admin)
    goto_flag carry Made
    compare ($counter != 16) goto_true Failed            // 16 = the folder is there already, anything else is a real error
    ->Made

    prepare $pBase@Path: "/docs/note.txt", $pTemp@Data: "Second version, now a bit longer\n", $work@Count: 33
    call FatWrite.Save(keep base, keep work, keep temp, keep value, keep unit, focus counter, item, admin)   // replaces the old file
    goto_flag not_carry Failed

    prepare $pBase@Path: "/docs/old.txt"
    call FatWrite.Delete(keep base, keep work, keep temp, keep value, keep unit, focus counter, item)
    goto_flag not_carry Failed

    prepare $pBase@Text: "done\n"
    call BasicBare.Print(keep base, item)
    exit

    ->Failed
    prepare $base@Code: $counter
    call BasicBare.PrintInt(keep base, item)
    prepare $pBase@Text: " = error\n"
    call BasicBare.Print(keep base, item)
}
```

Output `done`. After the run `/docs/note.txt` holds the second text (33 bytes) and `/docs/old.txt` is gone.

## Pitfall

`Save` and `Delete` end every time with Fat reset: open files and directory walks of `Fat` are closed afterwards, so mount or open again if you want to read on.
Check the carry and keep the error code from `$counter` before the next call changes it. Only ASCII names; a name that is not allowed is refused (error 13).
