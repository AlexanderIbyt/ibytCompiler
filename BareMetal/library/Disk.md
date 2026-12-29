# Disk

**Read and write sectors, find drives (with ibyt_bare and ibyt_app).**

## Include

```
import <Disk.ibyt>
```

Call: `call Disk.Method(...)` (register lists and effects are given at the methods below).

## Overview

```text
Purpose:    reads and writes sectors (LBA) on drives that the BIOS knows: hard disks, SSDs, USB sticks. The default is the
            drive the system was started from; SetDrive selects another one. Info asks for size and sector size.
Method:     The BIOS can do that already, but only in 16-bit mode. Read jumps back to real mode for a moment,
            calls INT 13h (extended read) and returns to 64-bit mode (_bare_bios_call in BootBare.inc).
            This is slow (every call switches the CPU twice), but it works with every drive the BIOS knows.
            In an ibyt_app the program brings the switching code itself (library/AppBios.inc, the compiler adds it).
Usage:      $base: 0   $work: 1   $pTemp: buffer   call Disk.Read(_, keep base, keep temp, keep work, focus counter, item, admin)
            goto_flag not_carry Error        (Write the same way; prepare $base: 0x80 call Disk.SetDrive(keep base); $base: 0x80 call Disk.Info(keep base, focus value, focus counter, admin))
            prepare $base: 0x81 call Disk.Boot(keep base, focus counter, item, admin)        (starts from another drive; does not return on success)
Notes:      Sector 0 is the boot sector. WARNING: Write overwrites data without asking; safety questions are up to the program. During the call interrupts are off (except
            briefly in the BIOS); the keyboard is blocked, a key press stays in the controller.
```

## Example

Read the boot sector and check whether it ends with `55 AA` (tested in QEMU as a disk and as a USB stick; not yet on real hardware):

```
ibyt_bare
import <BasicBare.ibyt>
import <Disk.ibyt>

byte Buf[512]

Start{
    $base@Sector: 0                // sector 0
    $work@Count: 1                 // one sector
    $pTemp@Target: Buf             // target
    prepare $base@Sector, $temp@Target, $work@Count
    call Disk.Read(_, keep base, keep temp, keep work, focus counter, item, admin)
    goto_flag not_carry Failed

    _: Buf[511]
    $base@Number: _
    prepare $base@Number
    call BasicBare.PrintInt(keep base, item)      // 170 (= 0xAA)
    exit

    ->Failed->
        $pBase@Text: "read error\n"
        prepare $base@Text
        call BasicBare.Print(keep base, item)
        exit
}
```

## Notes

- Every call switches the CPU back to 16-bit mode for the BIOS and up again. Better a few large reads than many small ones (`$work` up to any number of sectors; internally in pieces of 64).
- The BIOS call itself is in `BootBare.inc` and so is contained in **every** `ibyt_bare` image (a Hello World grew from 2048 to 2560 bytes because of it).
- No writing. No access to drives other than the boot drive.

## Methods

### `Disk.Read(_, keep base, keep temp, keep work, focus counter, item, admin)`

*asm method*

```text
Read: reads $work sectors from sector number $base (LBA) to $pTemp. The target must be below 1 GiB (identity mapping).
Carry = 1: read, $counter = 0.  Carry = 0: error, $counter = error code of the BIOS (for example 0x01 invalid call,
0x04 sector not found, 0xAA drive not ready).
Internally it reads in pieces of 64 sectors through a buffer at 0x70000. Changes: rax, rcx, rdx, rsi, rdi, r11.
```

### `Disk.SetDrive(keep base)`

*asm method*

```text
SetDrive: $base = BIOS drive number (0x00 floppy, 0x80 first disk, 0x81 second ...). Read and Write then use this
drive. Changes: nothing.
```

### `Disk.Redirect(keep base, keep work)`

*asm method*

```text
Redirect: $base = BIOS drive (0x80..0x8F), $work = USB drive (0xE0..0xE3) or 0: Read, Write and Info then use the USB drive for this BIOS
drive. Needed when the system runs from a USB stick: after Usb.Init the controller belongs to the
driver, and the BIOS can no longer read the stick. 0 removes the redirect. Changes: rax.
```

### `Disk.BootDrive(focus counter)`

*asm method*

```text
BootDrive: → $counter (r12) = number of the drive ibytBMS was started from (it is at 0x4C10). Changes: only r12.
```

### `Disk.Info(keep base, focus value, focus counter, admin)`

*asm method*

```text
Info: $base = drive number → Carry = 1: $counter (r12) = number of sectors, $value (r8) = bytes per sector.
Carry = 0: the BIOS does not know this drive. Asks the BIOS (INT 13h, AH=48h). Changes: rax, rcx, rdx, rsi, rdi, r11, r8, r12.
```

### `Disk.Write(_, keep base, keep temp, keep work, focus counter, item, admin)`

*asm method*

```text
Write: writes $work sectors from sector number $base (LBA) from $pTemp to the drive (SetDrive). Otherwise like Read.
WARNING: overwrites data. Carry = 1: written, $counter = 0. Carry = 0: error, $counter = error code of the BIOS
(0x03 write-protected, 0x04 sector not found, 0xAA drive not ready).
```

### `Disk.Boot(keep base, focus counter, item, admin)`

*asm method*

```text
Boot: $base = BIOS drive number → starts the boot sector of this drive (like a boot manager: sector 0 to 0x7C00, dl = drive,
jump in real mode). On success the method does NOT return: the computer starts from this drive (for example an
installed ibytBMS, Linux, Windows). Carry = 0: nothing started, $counter = error code of the BIOS or 0x100 = sector 0 has
no signature 0x55AA (no boot sector, for example an empty or pure data disk). Changes: all registers.
```

