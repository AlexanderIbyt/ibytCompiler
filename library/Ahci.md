# Ahci

**SATA hard disks and SSDs through the AHCI controller, without firmware or operating system: drives 0xD8 to 0xDF in Disk (ibyt_bare, ibyt_app and ibyt_efi, also after Efi.Boot).**

## Include

```
import <Pci.ibyt>
import <Paging.ibyt>
import <Disk.ibyt>
import <Ahci.ibyt>
import <Fat.ibyt>
```

Call: `call Ahci.Method(...)`. `Paging.MapAll` comes first, and for registers above the mapped memory `Paging.Pool` and `Paging.MapPci`.

## Overview

```text
Purpose:    Many computers have their internal drive on SATA. Ahci finds the AHCI controller on the PCI bus, takes it over from the firmware, finds the drives at its ports
            and puts them into Disk as drives 0xD8 to 0xDF. Then Disk, Fat, FatWrite, ExFat and Ntfs work with them as with every other drive.
Method:     Registers of the controller (PCI BAR5, memory mapped). Per port one command list, one answer area and one command table, commands one at a time (slot 0)
            with polling (no interrupt). Data goes through a bounce buffer of 64 KiB (up to 128 sectors per command) with READ DMA EXT and WRITE DMA EXT (48-bit sector numbers).
Room:       A 4096-aligned address in mapped memory with Need() bytes free (0x18000); reserved for the driver afterwards. If the controller cannot do 64-bit addresses (rare),
            the room must lie below 4 GiB.
Errors:     1 no AHCI controller   2 registers not mapped (Paging.MapPci)   3 a port does not stop   5 BAR5 unusable
            6 room not 4096-aligned (or above 4 GiB and the controller cannot reach it)   9 no SATA disk found (48-bit LBA, 512-byte sectors).
            Read and Write errors: Carry = 0, $counter = 0x04 (behind the end of the drive) or 0xAA (the drive does not answer).
Limits:     Only the first working controller, at most 8 disks. CD/DVD drives (ATAPI) are skipped. Computers whose BIOS is set to RAID mode (Intel RST) hide the disks
            from AHCI: set "SATA mode" to AHCI there.
Tested:     QEMU (-device ahci with ide-hd): FAT partition read, sector written, 130 sectors written and read back without difference. Not yet on real hardware.
WARNING:    Write overwrites data without asking.
```

## Methods

### `Ahci.Need(focus counter)`

*asm method*

```text
Need: $counter (r12) = bytes of the room. 8 ports of 4 KiB (command list, answer area, command table), bounce buffer 64 KiB.
```

### `Ahci.Init(base, work, temp, value, unit, index, focus counter, item, admin)`

*asm method*  ·  prepare `$base@Room`

```text
Init: finds the controller, takes it over from the firmware (BIOS handoff), starts the ports with a disk and enters the disks into Disk (0xD8 ...). $base = the room.
Carry = 1: $counter = number of disks (the first is 0xD8). Carry = 0: $counter = error code (see Errors).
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
import <Ahci.ibyt>
import <Keyboard.ibyt>
import <Bios.ibyt>

// UEFI program with its own SATA driver: leaves the firmware, starts Ahci and reads /HELLO.TXT from the first SATA disk (0xD8).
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
    $base +: 0x120000                                    // room for the drivers (Ahci.Need bytes, 4096-aligned)
    prepare $base
    call Ahci.Init(base, work, temp, value, unit, index, focus counter, item, admin)   // Carry = 1: $counter = number of disks, the first is 0xD8
    goto_flag not_carry NoDrive

    prepare $base: 0xD8, $work: 0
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
    prepare $pTemp: "no SATA disk or no HELLO.TXT", $work: 40
    call Show(base, keep counter, temp, keep unit, keep value, work)

    ->Halt
    exit
}
```

Tested in QEMU with OVMF and `-device ahci` with an `ide-hd`: the text `Hello from the second drive` appears from `/HELLO.TXT` on the SATA disk.

## Use in a program (read your own files from the SATA disk)

The same order as for Nvme: `Memmap.Claim`, `Paging.MapAll`, `Paging.Pool`, `Paging.MapPci`, then `Ahci.Init` with the room and `Fat.Mount 0xD8`. A program that should work on every computer uses `Storage.Init`, which starts Nvme and Ahci together.

## Pitfall

On many Intel computers the SATA mode in the BIOS is "RAID (RST)": then Ahci finds no controller (error 1) although a disk is built in; set the mode to AHCI. The room must be 4096-aligned, otherwise error 6.
`Disk.Write` on 0xD8 overwrites the real disk: test with an image in QEMU first.
