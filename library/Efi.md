# Efi

**Text, keyboard, screen and the handover to the own drivers for programs that run as UEFI applications (ibyt_efi).**

## Include

```
ibyt_efi
import <Efi.ibyt>
```

Call: `call Efi.Method(...)` (register lists and effects are given at the methods below). The compiler writes `MyProgram.efi`; copy it to a FAT stick as `EFI/BOOT/BOOTX64.EFI` and boot the computer from the stick (ibytWriter makes such a stick).

## Overview

```text
Purpose:    A UEFI computer has no BIOS. The firmware starts the program, offers text output, keyboard, screen (GOP) and drives, and stays until the program
            hands the computer over with Boot. Efi is the thin layer to the firmware and the handover.
Phases:     A: the firmware is there: Init, Print, OutLine, Gop, Key, GetKey, EfiDisk.Init (files from the stick).
            B: after Boot the firmware is gone: only the own drivers work (Gfx, Paging, Memmap, Pci, Usb, Hda, Nvme, Ahci, Storage, Keyboard for PS/2).
Data:       Efi.EfiGop{Fb, Pitch, Width, Height, Bpp, Red, Green, Blue}   the screen that Gop found (Fb = frame buffer address, Red/Green/Blue = bit positions)
            The start stub leaves 0x1FFF000 = image handle and 0x1FFF008 = pointer to the system table; the program is loaded at 0x2000000.
Calls:      Firmware calls use the Microsoft x64 convention; every method here keeps the registers it does not list (it saves r8, r9, r10, rbx and aligns the stack).
Limits:     The screen mode is the one the firmware chose (no mode switching yet). The built-in font has the characters 32 to 126 only.
            After Gop do not print with Efi.Print any more (text and graphics share the screen).
            After Boot no firmware call may be used any more: Print, Key, GetKey, Gop, EfiDisk.
Tested:     QEMU with OVMF (graphics, keyboard, Boot, drives) and on a UEFI-only notebook (AMD): start from the stick, Boot, graphics, sound, keys, USB stick, NVMe.
```

## Methods

### `Efi.Init(keep base, item, admin)`

*asm method*

```text
Init: switches the firmware watchdog off (otherwise the PC restarts after 5 minutes). Call it once at the start.
```

### `Efi.Print(keep base, item, admin)`

*asm method*  ·  prepare `$base@Text`

```text
Print: $pBase = address of a text (ASCII, ends with a zero byte). Writes it to the screen via ConOut. A line break (10) becomes CR + LF. $base is kept.
```

### `Efi.OutLine(base, item, admin)`

*method*  ·  prepare `$base@Text`

```text
OutLine: like Print, then a line break.
```

### `Efi.FontTable(focus counter)`

*asm method*

```text
FontTable: $counter (r12) = address of the own 8x16 font (256 characters * 16 bytes, one byte per row, bit 7 = left pixel). UEFI has no BIOS font ROM.
```

### `Efi.Gop(base, item, admin)`

*asm method*

```text
Gop: takes over the screen mode of the firmware (frame buffer, pitch, width, height, pixel format RGB or BGR), stores it in Efi.EfiGop and hands it to Vbe.Adopt together with the own font.
Carry = 1: ready, go on with Gfx.Init (prepare $base: 0). Carry = 0: no 32 bit mode or no GOP. Call it BEFORE Boot.
```

### `Efi.Key(focus value, focus counter, item, admin)`

*asm method*

```text
Key: asks for a pressed key without waiting. Carry = 1: $counter (r12) = the character (Unicode, ASCII for the usual keys; 13 = Enter, 8 = Backspace),
$value (r8) = scan code (0 for normal keys; 1 up, 2 down, 3 right, 4 left, 0x17 = Esc ...). Carry = 0: no key.
```

### `Efi.GetKey(focus value, focus counter, item, admin)`

*asm method*

```text
GetKey: waits for a key. $counter (r12) = the character, $value (r8) = scan code (as Key).
```

### `Efi.Boot(base, work, temp, value, unit, counter, item, admin)`

*asm method*

```text
Boot: ends the boot services (ExitBootServices). The firmware is gone, the program owns the machine and the BareMetal drivers work as under BIOS. Boot prepares what they expect from BootBare.inc:
- the memory map of the firmware as an E820 table at 0x4000 (usable memory, ACPI, reserved; the program itself is reserved),
- own page tables (identity, first GiB; Paging.MapAll extends them) at 0x1000 to 0x3FFF, own GDT and own stack,
- the cells 0x4C10 to 0x4D40 cleared and 0x4C18 = 1 GiB (upper limit of the mapped memory),
- the ACPI root pointer from the configuration table of the firmware in the cell 0x4CB8 (Acpi.Find reads it first).
Carry = 1: done. Carry = 0: nothing changed (the firmware is still there): the memory map did not fit into 64 KiB, the firmware marks the low memory 0x1000 to 0x4FFF as used,
or ExitBootServices was refused three times. All registers are changed. Call Boot from Start (or from a methode of Start): only the first 128 bytes of the caller's stack are kept.
```

## Example

```
ibyt_efi
import <Efi.ibyt>
import <Paging.ibyt>
import <Gfx.ibyt>

// Take over the screen of the firmware, draw a square and the key that the user presses (before Efi.Boot, so the firmware keyboard works)
Start{
    call Efi.Init(keep base, item, admin)
    call Efi.Gop(base, item, admin)                      // Carry = 1: a 32 bit screen mode was taken over
    goto_flag not_carry Halt
    prepare $base: 0                                     // no page table room needed: the firmware has mapped the screen
    call Gfx.Init(keep base, keep counter)
    goto_flag not_carry Halt

    prepare $base: 0x2060A0
    call Gfx.Color(keep counter)
    prepare $base: 100, $work: 100, $temp: 200, $value: 120
    call Gfx.Fill(keep base, keep work, keep temp, keep value, keep unit, keep counter, item, admin)

    call Efi.GetKey(focus value, focus counter, item, admin)    // waits: $counter = the character, $value = scan code
    prepare $base: 0xFFFFFF
    call Gfx.Color(keep counter)
    prepare $base: 150, $work: 140, $value: $counter
    call Gfx.Char(keep base, keep work, keep value, keep unit, item, admin)

    ->Halt
    exit
}
```

Tested in QEMU with OVMF: a blue square; after a key press (monitor `sendkey k`) the character `k` appears in it.

## Use in a program (leave the firmware and use the own drivers)

The usual order: everything that needs the firmware first (Init, Gop, files from the stick through EfiDisk), then `Efi.Boot`, then `Memmap.Claim` for free memory, `Paging.MapAll`, `Paging.Pool`, `Paging.MapPci`,
then `Gfx.Init` and the drivers. The program below does that and reads a file from the first internal drive (see Storage for the drivers).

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

## Pitfall

`Efi.Boot` cannot be undone: after it `Print`, `Key`, `GetKey`, `Gop` and `EfiDisk.Init` are forbidden and the drives of the firmware answer with error 0xAA. Read what you need from the stick before `Boot`, and call `Gop` before it too.
Do not use `Efi.Print` after `Gfx.Init`. An `asm methode` gets no automatic `ret`: a method of this library that runs on into the next one is the classic cause of a restart loop.
