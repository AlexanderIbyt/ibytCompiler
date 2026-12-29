# Nvme

**NVMe SSDs without firmware or operating system: drives 0xD0 to 0xD7 in Disk (ibyt_bare, ibyt_app and ibyt_efi, also after Efi.Boot).**

## Include

```
import <Pci.ibyt>
import <Paging.ibyt>
import <Disk.ibyt>
import <Nvme.ibyt>
import <Fat.ibyt>
```

Call: `call Nvme.Method(...)`. `Paging.MapAll` comes first, and for registers above the mapped memory `Paging.Pool` and `Paging.MapPci`.

## Overview

```text
Purpose:    Most notebooks and new PCs have their internal drive as an NVMe SSD. Nvme finds the controller on the PCI bus, starts it, lists the namespaces (the drives)
            and puts them into Disk as drives 0xD0 to 0xD7. Then Disk, Fat, FatWrite, ExFat and Ntfs work with them as with every other drive.
Method:     Registers of the controller (PCI BAR0, memory mapped), one admin queue and one I/O queue with 64 entries each, commands one at a time with polling
            (no interrupt). Data goes through a bounce buffer of 64 KiB (up to 128 sectors per command).
Room:       A 4096-aligned address in mapped memory with Need() bytes free (0x16000); it is reserved for the driver afterwards.
Errors:     1 no NVMe controller   2 registers not mapped (Paging.MapPci)   3 reset hangs   4 start hangs   5 BAR0 unusable   6 room not 4096-aligned
            7 queues could not be created   8 controller wants pages bigger than 4 KiB   9 no namespace with 512 bytes per sector.
            Read and Write errors: Carry = 0, $counter = 0x04 (behind the end of the drive) or 0xAA (the drive does not answer).
Limits:     Only the first working controller, at most 8 namespaces with 512-byte sectors (4Kn formats are skipped). One command at a time (no queues in parallel).
Tested:     QEMU (-device nvme): 81920 sectors found, FAT partition read, a sector written (checked from outside), 130 sectors (more than one command) written and read back: no difference.
            On a UEFI-only notebook (AMD) with an NVMe SSD: found automatically, size and FAT partition right.
WARNING:    Write overwrites data without asking.
```

## Methods

### `Nvme.Need(focus counter)`

*asm method*

```text
Need: $counter (r12) = bytes of the room. Queues 4 pages, answer buffer 1 page, list of pages 1 page, bounce buffer 16 pages.
```

### `Nvme.Init(base, work, temp, value, unit, index, focus counter, item, admin)`

*asm method*  ·  prepare `$base@Room`

```text
Init: finds the controller, starts it and enters the namespaces into Disk (0xD0 ...). $base = the room.
Carry = 1: $counter = number of drives (the first is 0xD0). Carry = 0: $counter = error code (see Errors).
```

## Example

```
ibyt_efi
import <Efi.ibyt>
import <Paging.ibyt>
import <Gfx.ibyt>
import <Memmap.ibyt>
import <Pci.ibyt>
import <Disk.ibyt>
import <Fat.ibyt>
import <Nvme.ibyt>
import <Keyboard.ibyt>
import <Bios.ibyt>

// UEFI program with its own NVMe driver: leaves the firmware, starts Nvme and reads /HELLO.TXT from the first NVMe drive (0xD0).
byte Buf[64]

// Show - writes the text in $pTemp at the left edge of the screen in line $work
prepare $pTemp@Text, $work@Line
private methode Show(base, work, keep counter, temp, keep unit, keep value){
    prepare $base@Rgb: 0xFFFFFF
    call Gfx.Color(keep counter)
    prepare $base@X: 20, $work@Y, $pTemp@Text
    call Gfx.Text(keep base, keep work, keep temp, keep value, keep unit)
}

Start{
    call Efi.Init(keep base, item, admin)
    call Efi.Gop(base, item, admin)                      // take over the screen of the firmware BEFORE Boot
    goto_flag not_carry Halt
    call Efi.Boot(base, work, temp, value, unit, counter, item, admin)    // from here on the firmware is gone
    goto_flag not_carry Halt

    call Memmap.Claim(focus base, focus counter)         // free memory for the drivers
    $temp: $base
    $temp +: 4095
    $temp &: -4096
    $peta: $temp                                         // the room waits in peta (no driver here lists it)
    prepare $base: $temp
    call Paging.MapAll(keep base, focus counter, item, admin)
    $base: $peta
    $base +: 0x100000
    prepare $base, $work: 0x10000
    call Paging.Pool(keep base, keep work)               // room for page tables above 1 GiB
    call Paging.MapPci(base, work, temp, value, unit, counter, item, admin)
    prepare $base: 0
    call Gfx.Init(keep base, keep counter)
    goto_flag not_carry Halt

    $base: $peta
    $base +: 0x120000                                    // room for the drivers (Nvme.Need bytes, 4096-aligned)
    prepare $base
    call Nvme.Init(base, work, temp, value, unit, index, focus counter, item, admin)   // Carry = 1: $counter = number of drives, the first is 0xD0
    goto_flag not_carry NoDrive

    prepare $base: 0xD0, $work: 0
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
    prepare $pTemp: Buf, $work: 40
    call Show(base, keep counter, temp, keep unit, keep value, work)
    exit

    ->NoDrive
    prepare $pTemp: "no NVMe drive or no HELLO.TXT", $work: 40
    call Show(base, keep counter, temp, keep unit, keep value, work)

    ->Halt
    exit
}
```

Tested in QEMU with OVMF and `-device nvme`: the text `Hello from the second drive` appears from `/HELLO.TXT` on the NVMe drive.

## Use in a program (read your own files from the internal SSD)

After `Efi.Boot` (or in a BIOS program) the internal SSD is reached only with this driver. The order is always the same: free memory from `Memmap.Claim`, `Paging.MapAll`, room for page tables with `Paging.Pool`, `Paging.MapPci` (maps the registers of the controller), then `Nvme.Init` with the room, `Fat.Mount 0xD0`.
A program that does not care whether the computer has NVMe or SATA uses `Storage.Init`.

## Pitfall

The registers of the controller often lie above 4 GiB: without `Paging.Pool` and `Paging.MapPci` you get error 2. The room must be 4096-aligned (error 6). `Disk.Write` on 0xD0 overwrites the real SSD: test with an image in QEMU first.
