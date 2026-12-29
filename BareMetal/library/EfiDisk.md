# EfiDisk

**The drives of the UEFI firmware (hard disks, SSDs, USB sticks) as drives 0xC0 to 0xCF in Disk (only with ibyt_efi, only BEFORE Efi.Boot).**

## Include

```
ibyt_efi
import <Efi.ibyt>
import <Disk.ibyt>
import <EfiDisk.ibyt>
import <Fat.ibyt>
```

Call: `call EfiDisk.Init(...)`. Then work with `Disk`, `Fat`, `FatWrite`, `ExFat` and `Ntfs` as with BIOS drives.

## Overview

```text
Purpose:    Disk reads and writes sectors with the BIOS (INT 13h). A UEFI computer has no BIOS, but the firmware knows all its drives and offers them as "block I/O".
            EfiDisk lists them and puts them into Disk as drives 0xC0 to 0xCF.
Use:        prepare $base: 0xC0 call Disk.Info(keep base, focus value, focus counter, admin)    $counter = sectors
            prepare $base: 0xC0 call Disk.SetDrive(keep base)   then Disk.Read / Disk.Write as always
            prepare $base: 0xC0 call Fat.Scan(keep base, keep work, keep temp, focus counter)   and so on, as with any drive
Limits:     Only whole drives (no partitions, Fat finds those itself: superfloppy, MBR, GPT) with a medium in them and 512 bytes per sector.
            Only before Efi.Boot: afterwards the firmware is gone and the drives report error 0xAA. A program that wants files from the stick reads them before Boot;
            afterwards only the own drivers (Usb for sticks, Nvme, Ahci, Storage for the internal drives).
            The number of a drive depends on the order of the firmware. The stick the program was started from is the drive whose FAT partition holds EFI/BOOT/BOOTX64.EFI.
Tested:     QEMU with OVMF: drive 0xC0 (FAT superfloppy), 0xC1 (MBR, FAT32): list, read, and Disk.Write (checked from outside). Not yet tested with a GPT stick on real hardware, no 4Kn drives.
```

## Methods

### `EfiDisk.Init(base, work, temp, value, unit, counter, item, admin)`

*asm method*

```text
Init: lists the drives of the firmware and enters them into Disk (0xC0 ...). Carry = 1: $counter = number of drives (the first is 0xC0). Call it once, before Efi.Boot.
```

## Example

```
ibyt_efi
import <Efi.ibyt>
import <Disk.ibyt>
import <EfiDisk.ibyt>
import <Fat.ibyt>

// Starts as BOOTX64.EFI: greets through the firmware, lists the drives of the firmware and reads /HELLO.TXT from the second one (0xC1)
byte Buf[64]

Start{
    call Efi.Init(keep base, item, admin)                // switch the watchdog off, call it once at the start
    prepare $pBase: "ibyt on UEFI"
    call Efi.OutLine(base, item, admin)

    call EfiDisk.Init(base, work, temp, value, unit, counter, item, admin)
    goto_flag not_carry NoDrive                          // $counter = number of drives, the first is 0xC0
    prepare $pBase: "drives found"
    call Efi.OutLine(base, item, admin)

    prepare $base: 0xC1, $work: 0
    call Fat.Mount(keep base, keep work, keep temp, focus value, focus counter)
    goto_flag not_carry NoDrive
    prepare $pBase: "/HELLO.TXT"
    call Fat.Open(keep base, keep work, keep temp, focus counter, item)
    goto_flag not_carry NoDrive
    prepare $pTemp: Buf, $work: 40
    call Fat.Read(keep base, keep work, keep temp, keep value, keep unit, focus counter, item, admin)
    $index: $counter
    $pBase: Buf
    $value: 0
    $pBase[$index]: $value
    prepare $pBase: Buf
    call Efi.OutLine(base, item, admin)
    exit

    ->NoDrive
    prepare $pBase: "no drive or file"
    call Efi.OutLine(base, item, admin)
}
```

Output: `ibyt on UEFI`, `drives found`, `Hello from the second drive` (QEMU with two IDE disks: the boot stick and a data disk).

## Use in a program (files from the stick before the handover)

A program that needs data from its stick (settings, pictures, a level file) reads it between `Efi.Init` and `Efi.Boot`: `EfiDisk.Init`, `Fat.Mount` on the right drive, `Fat.Open` and `Fat.Read` into a buffer.
The buffer stays valid after `Boot`; the drives do not. To find the right drive, mount each one (0xC0, 0xC1, ...) and look for the file; the stick that was booted holds `EFI/BOOT/BOOTX64.EFI`.

## Pitfall

The order of the drives comes from the firmware: do not hard-code 0xC1 in a program for other people, search for the file. After `Efi.Boot` every call on 0xC0 to 0xCF fails with 0xAA.
