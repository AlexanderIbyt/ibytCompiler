# Pci

**find PCI devices and read and write their configuration (only with ibyt_bare and ibyt_app).**

## Include

```
import <Pci.ibyt>
```

Call: `call Pci.Method(...)` (register lists and effects are given at the methods below).

## Overview

```text
Purpose:    Almost all devices of a PC (USB controller, network, graphics, SATA) report through the PCI configuration space.
            Pci reads and writes it and searches for devices by their class. This is how drivers find their hardware.
Method:     Access mechanism 1: address to port 0xCF8, data through port 0xCFC. A device address is a number
            (bus << 16) | (device << 11) | (function << 8) | register; the register is a multiple of 4 (one dword).
            Find goes through buses 0 to 255, devices 0 to 31, functions 0 to 7.
Usage:      prepare $base: address call Pci.Read(keep base, focus counter)            → $counter = dword from the configuration space
            prepare $base: address, $work: value call Pci.Write(keep base, keep work)
            prepare $base: class, $work: number call Pci.Find(keep base, keep work, keep value, keep unit, focus counter, item, admin)   → Carry = 1: $counter = address (register 0) of the device
                                                         Carry = 0: there is no device with this number
            Class: (class code << 16) | (subclass << 8) | programming interface, for example 0x0C0330 for xHCI
            (USB 3). Number 0 is the first device, 1 the second and so on.
Notes:      Configuration space only, no interrupts. Not yet tested on real hardware.
```

## Methods

### `Pci.Read(keep base, focus counter)`

*asm method*

```text
Read: $base = address → $counter (r12) = dword. $base is preserved. Changes: rax, rdx, r12.
```

### `Pci.Write(keep base, keep work)`

*asm method*

```text
Write: $base = address, $work = value (dword). Changes: rax, rdx.
```

### `Pci.Find(keep base, keep work, keep value, keep unit, focus counter, item, admin)`

*asm method*

```text
Find: $base = class, $work = number → Carry = 1: $counter (r12) = address of the device. Carry = 0: none.
$base and $work are preserved. Changes: rax, rcx, rdx, rsi, rdi, r11, r12.
```

## Example

```
ibyt_bare
import <BasicBare.ibyt>
import <Pci.ibyt>

Start{
    // look for the first USB 3 device (xHCI, class 0x0C0330) and print its address
    $base@Class: 0x0C0330
    $work@Number: 0                    // 0 = the first device
    prepare $base@Class, $work@Number
    call Pci.Find(keep base, keep work, keep value, keep unit, focus counter, item, admin)
    goto_flag not_carry None

    $base@Number: $counter@Address
    $work@Digits: 8
    prepare $base@Number, $work@Digits
    call BasicBare.PrintHexFix(keep base, keep work, item)
    exit

    ->None->
        $pBase@Text: "no xHCI\n"
        prepare $base@Text
        call BasicBare.Print(keep base, item)
}
```
