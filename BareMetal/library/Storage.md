# Storage

**The internal drives of the computer in one call: NVMe (0xD0 to 0xD7) and SATA (0xD8 to 0xDF), whatever the computer has.**

## Include

```
import <Pci.ibyt>
import <Paging.ibyt>
import <Disk.ibyt>
import <Nvme.ibyt>
import <Ahci.ibyt>
import <Storage.ibyt>
import <Fat.ibyt>
```

Call: `call Storage.Method(...)`. `Paging.MapAll` comes first, and for registers above the mapped memory `Paging.Pool` and `Paging.MapPci` (see Nvme, Ahci).

## Overview

```text
Purpose:    A program should not have to know whether the computer has an NVMe SSD or a SATA disk. Storage starts both drivers (Nvme and Ahci), enters every drive it finds
            into Disk and tells how many there are. Then Disk, Fat, FatWrite, ExFat and Ntfs work with them.
Room:       A 4096-aligned address in mapped memory with Need() bytes free (0x2E000: Nvme and Ahci one after the other); reserved for the drivers afterwards.
Notes:      The drivers work after Efi.Boot too. If one of the two finds nothing, the other one still works.
Limits:     Only 512-byte sectors, at most 8 NVMe namespaces and 8 SATA disks, one command at a time. Intel computers in RAID mode (RST) show no disks (set "SATA mode" to AHCI).
Tested:     QEMU: NVMe alone, AHCI alone, both together (2 drives, both read HELLO.TXT), without a drive (Carry = 0, code 1).
            On a UEFI-only notebook (AMD) with an NVMe SSD: found automatically, size and FAT partition right. SATA only in QEMU.
WARNING:    Write overwrites data without asking.
```

## Methods

### `Storage.Need(focus counter)`

*asm method*

```text
Need: $counter (r12) = bytes of the room: Nvme and Ahci one after the other.
```

### `Storage.Init(base, work, temp, value, unit, index, focus counter, item, admin)`

*asm method*  ·  prepare `$base@Room`

```text
Init: starts Nvme and Ahci with the room in $base and enters every drive into Disk.
Carry = 1: $counter = number of drives (NVMe and SATA together). Carry = 0: nothing found, $counter = the larger error code of the two drivers (see Nvme and Ahci).
```

### `Storage.First(focus counter)`

*asm method*

```text
First: $counter (r12) = number of the first drive: 0xD0 (NVMe), else 0xD8 (SATA), else 0.
```

### `Storage.Count(keep base, focus counter)`

*asm method*  ·  prepare `$base@Kind`

```text
Count: $base = 0: $counter = number of NVMe drives; $base = 1: number of SATA disks.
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
import <Ahci.ibyt>
import <Storage.ibyt>
import <Keyboard.ibyt>
import <Bios.ibyt>

// UEFI program with its own drivers for the internal drives: leaves the firmware, starts Storage and reads /HELLO.TXT from the first internal drive.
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
    $base +: 0x120000                                    // room for the drivers (Storage.Need bytes, 4096-aligned)
    prepare $base
    call Storage.Init(base, work, temp, value, unit, index, focus counter, item, admin)
    goto_flag not_carry NoDrive

    call Storage.First(focus counter)                    // 0xD0 = first NVMe drive, 0xD8 = first SATA disk
    prepare $base: $counter, $work: 0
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
    prepare $pTemp: "no internal drive or no HELLO.TXT", $work: 40
    call Show(base, keep counter, temp, keep unit, keep value, work)

    ->Halt
    exit
}
```

Tested in QEMU with OVMF and `-device nvme`, and with `-device ahci`: in both cases `Hello from the second drive` appears from `/HELLO.TXT` on the internal drive.

## Use in a program (one start for every computer)

An installer, a rescue tool or a game that saves on the internal disk calls `Storage.Init`, reads `Storage.First` for the first drive, and mounts it with `Fat.Mount`; `Storage.Count` tells how many NVMe and SATA drives there are, for a choice by the user.
The example above is the complete order: `Efi.Gop` and `Efi.Boot` (only for UEFI; a BIOS program starts at `Memmap.Claim`), `Paging`, `Gfx.Init`, `Storage.Init`, `Fat`.

## Pitfall

`Storage.Init` fails (Carry = 0) when neither driver finds a drive: the code is the larger of the two error codes, for example 2 when the registers are not mapped (forgot `Paging.MapPci`). Show the code, it tells the cause.
Never write to a drive that you did not choose yourself: `Disk.Write` overwrites without asking.
