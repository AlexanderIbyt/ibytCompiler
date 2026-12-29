# Usb

**Find and start USB 3 controllers (xHCI), detect devices, use USB storage as drives and a USB keyboard (only with ibyt_bare and ibyt_app).**

## Include

```
import <Usb.ibyt>
```

Call: `call Usb.Method(...)` (register lists and effects are given at the methods below).

## Overview

```text
Purpose:    USB driver for ibytBMS. Stage 1: finds the xHCI controller on the PCI bus, takes it over from the BIOS, resets it,
            switches the ports on and returns data of the controller and the state of each port.
            Stage 2: starts the controller (command and event ring), resets the ports that have devices, assigns
            addresses and reads the descriptions (descriptors) of the devices: vendor, product, class, endpoints.
            Following stages: USB storage (mass storage), USB keyboard (HID).
Method:     The controller is operated through its register block in memory (MMIO, base address = PCI BAR0). Init
            switches on memory access and bus master in the PCI command register, reads the capability registers (version,
            number of slots and ports), takes the controller over from the BIOS (USB legacy support: BIOS semaphore gone, SMI off),
            halts it, resets it (HCRST) and switches on the power of the ports. No interrupt, everything is polling.
            Waiting is done with counting loops over register reads and with the TSC (about 20 ms to 80 ms for powering on).
Usage:      import <Pci.ibyt>  import <Paging.ibyt>  import <Usb.ibyt>      (libraries do not import each other)
            prepare $base: room call Paging.MapAll(keep base, focus counter, item, admin)                  once before: the register block is in the upper address space
            call Usb.Init(keep base, keep work, keep value, keep unit, focus counter, item, admin)                                    → Carry = 1: $counter = number of ports
                                                                 Carry = 0: $counter = error code (see below)
            prepare $base: number call Usb.Info(keep base, focus counter)                      → Carry = 1: $counter = value (numbers see below)
            prepare $base: port call Usb.PortStatus(keep base, focus counter)             → Carry = 1: $counter = PORTSC (port 1 to number of ports)
            call Usb.Need(focus counter)                                    → $counter = bytes that the work area must have for Start
            prepare $base: room call Usb.Start(keep base, keep work, keep temp, keep value, keep unit, focus counter, item, admin)                      → Carry = 1: controller runs; Carry = 0: $counter = error code
            call Usb.Scan(keep work, keep temp, keep value, keep unit, focus counter, admin)                                    → Carry = 1: $counter = number of devices detected (at most 8)
            prepare $base: device, $work: field call Usb.DevInfo(keep base, keep work, focus counter)        → Carry = 1: $counter = value (fields see below)
            Room: 4096-aligned address below 4 GiB in mapped memory, Need() bytes free and reserved for the
            reserved for the driver (example: 0x1000000, if Paging.MapAll is at 0x800000).
Error codes: 1 no xHCI controller found
            2 register block not mapped (call Paging.MapAll first)
            3 controller cannot be halted (timeout)
            4 controller reset hangs (timeout)
            5 BAR0 unusable (I/O BAR, 0 or controller does not answer)
            6 Start: Init did not run or room wrong (not 4096-aligned or above 4 GiB)
            7 Start: page size of the controller not 4 KiB or too many scratchpad buffers
            8 Start: controller does not start
            9 Start: the first command (no-op) is not answered
Info:       0 HCIVERSION (BCD, 0x0100 = 1.0)       4 base address of the register block
            1 slots (highest number of devices)          5 size of a context (32 or 64 bytes)
            2 ports                            6 PCI address of the controller (bus<<16 | device<<11 | function<<8)
            3 PCI vendor | device << 16          7 64-bit addressing (0 or 1)
            8 number of devices detected (after Scan)
DevInfo:    0 port (1..)   1 speed (as PORTSC)   2 vendor ID   3 product ID   6 slot number
            4 device: class | subclass << 8 | protocol << 16 (class 0 = given in the interface, 9 = hub)
            5 interface: class | subclass << 8 | protocol << 16 (08 06 50 = storage, 03 01 01 = keyboard)
            7 endpoint addresses: bulk-in | bulk-out << 8 | interrupt-in << 16 (0 = none)
            8 packet sizes bulk: In | Out << 16   9 interrupt: packet size | interval << 16
            10 Schnittstellennummer | Konfigurationsnummer << 8
PORTSC:     bit 0 device connected (CCS), bit 1 port enabled (PED), bit 4 in reset, bits 5 to 8 state (PLS),
            bit 9 power on (PP), bits 10 to 13 speed (1 full 12 Mbit/s, 2 low 1.5 Mbit/s, 3 high 480 Mbit/s,
            4 super 5 Gbit/s, 5 super+ 10 Gbit/s), bit 17 port change (CSC)
Notes:      After Init the controller is halted (R/S = 0) and reset; Start starts it. A hub is detected (class 9),
            but not served: devices behind a hub do not appear. At most 8 devices on the main ports.
            The controller must be in a mapped area, otherwise error 2. Not yet tested on real hardware.
```

## Methods

### `Usb.Init(keep base, keep work, keep value, keep unit, focus counter, item, admin)`

*asm method*

```text
Init: finds the first xHCI controller, takes it over, resets it and switches the ports on.
Carry = 1: $counter (r12) = number of ports. Carry = 0: $counter = error code. Changes: rax, rcx, rdx, rsi, rdi, r11, r12.
```

### `Usb.Info(keep base, focus counter)`

*asm method*

```text
Info: $base = number (0 to 7, see above) → Carry = 1: $counter (r12) = value. Carry = 0: no controller (Init did not run)
or wrong number. Changes: rax, r12.
```

### `Usb.PortStatus(keep base, focus counter)`

*asm method*

```text
PortStatus: $base = port (1 to number of ports) → Carry = 1: $counter (r12) = PORTSC. Carry = 0: wrong number
or Init did not run. Changes: rax, rcx, r12.
```

### `Usb.Need(focus counter)`

*asm method*

```text
Need: size of the work area for Start → Carry = 1: $counter (r12) = bytes. Carry = 0: Init did not run.
Changes: rax, rcx, r12.
```

### `Usb.Start(keep base, keep work, keep temp, keep value, keep unit, focus counter, item, admin)`

*asm method*

```text
Start: $base = room (see above) → Carry = 1: controller runs. Carry = 0: $counter (r12) = error code (2, 6, 7, 8, 9).
Changes: rax, rcx, rdx, rsi, rdi, r11, r12.
```

### `Usb.Scan(keep work, keep temp, keep value, keep unit, focus counter, admin)`

*asm method*

```text
Scan: goes through all ports that have a device and detects the devices. Carry = 1: $counter (r12) = number of devices (0 to 8).
Carry = 0: $counter = 6 (Start did not run). If Scan is called again, it begins from the start (slots are assigned anew).
Changes: rax, rcx, rdx, rsi, rdi, r11, r12.
```

### `Usb.DevInfo(keep base, keep work, focus counter)`

*asm method*

```text
DevInfo: $base = device (0 to number-1), $work = field (0 to 10, see above) → Carry = 1: $counter (r12) = value.
Carry = 0: wrong device or field. Changes: rax, rcx, r12.
```

### `Usb.Mount(keep work, keep temp, keep value, keep unit, focus counter)`

*asm method*

```text
Mount: sets up all detected USB storage devices (interface 08 06 50, sector size 512) as drives: 0xE0, 0xE1, ...
Carry = 1: $counter (r12) = number of drives (0 to 4). Carry = 0: $counter = 6 (Scan did not run).
After that Disk.SetDrive(keep base), Disk.Read, Disk.Write and Disk.Info work on the stick (import the Disk library).
Changes: rax, rcx, rdx, rsi, rdi, r11, r12.
```

### `Usb.Read(_)`, `Usb.Write`

*asm methods*

```text
Read/Write: $index = drive (0 = first), $base = sector, $pTemp = buffer, $work = number of sectors.
Carry = 1: done, $counter = 0. Carry = 0: $counter = 0xAA (no such drive), 0x04 (beyond the end)
or 0x100 + status or completion code of the USB transfer. Write overwrites without asking.
```

### `Usb.DiskSize(_)`

*asm method*

```text
DiskSize: $index = drive → Carry = 1: $counter (r12) = number of sectors, $value (r8) = 512. Carry = 0: no such drive.
```

### `Usb.KeyStart(keep work, keep value, keep unit, focus counter)`

*asm method*

```text
KeyStart: sets up the first USB keyboard (interface 03 01 01, boot protocol). After that Keyboard.TryKey/GetKey also return its keys
(import library Keyboard; layout, Shift and AltGr as with PS/2). Call after Scan.
Carry = 1: $counter (r12) = number of the device. Carry = 0: $counter = 6 (Scan did not run), 10 (no keyboard), 11 (setup failed).
There is no key repeat, and a second keyboard is not served. Changes: rax, rcx, rdx, rsi, rdi, r11, r12.
```

How it fits together: `KeyStart` registers a polling routine at 0x4CA0. `Keyboard.TryKey` calls it when no scancode is ready; it reads finished key reports, converts the changes into scancodes (set 1) and puts them into a ring at 0x4C60, from which `TryKey` reads them like PS/2 bytes. If a program runs under ibytBMS, which has already started USB, the USB keyboard therefore works there too without any Usb code of its own.

## Example

Start the controller, detect devices and print them (the finished program is available as `apps/usbinfo`; tested in QEMU with `-device qemu-xhci -device usb-kbd -device usb-storage`, not yet on real hardware):

```
ibyt_bare
import <BasicBare.ibyt>
import <Paging.ibyt>
import <Pci.ibyt>
import <Usb.ibyt>

Start{
    $base@Space: 0x800000
    prepare $base@Space
    call Paging.MapAll(keep base, focus counter, item, admin)    // the register block of the controller lies above 1 GiB
    call Usb.Init(keep base, keep work, keep value, keep unit, focus counter, item, admin)
    goto_flag not_carry Failed
    call Usb.Need(focus counter)
    $base@Space: 0x1000000                                       // work area: rings, contexts, buffers
    prepare $base@Space
    call Usb.Start(keep base, keep work, keep temp, keep value, keep unit, focus counter, item, admin)
    goto_flag not_carry Failed
    call Usb.Scan(keep work, keep temp, keep value, keep unit, focus counter, admin)
    goto_flag not_carry Failed
    $base@Number: $counter@Devices
    prepare $base@Number
    call BasicBare.PrintInt(keep base, item)                     // number of devices
    exit

    ->Failed->
        $pBase@Text: "no USB\n"
        prepare $base@Text
        call BasicBare.Print(keep base, item)
        exit
}
```

## Notes

- Stage 4 (keyboard): The finished example is available as `apps/usbkey`. Tested in QEMU (`-machine pc,i8042=off -device qemu-xhci -device usb-kbd`). Without a PS/2 controller, port 0x64 constantly reads 0xFF; Keyboard now detects that. Not yet tested on real hardware; some keyboards only report correctly in boot protocol (SET_PROTOCOL is sent).
- After Init the controller belongs to the driver: the BIOS can no longer read USB sticks (INT 13h). If the system runs from a USB stick, note the starts of the BIOS drives beforehand and redirect to the USB drives afterwards with Disk.Redirect (ibytBMS does this at startup).

- Stage 3 (storage): The finished example is available as `apps/usbdisk` (mount, size, read a sector, write a test sector and compare; **writes to the drive**, only with a test stick). Sector size 512 and 32-bit LBA only; a stick that does not answer is not reset again (no stall/reset recovery). Tested in QEMU with `-device qemu-xhci -device usb-storage`, not yet on real hardware.

- Only controllers with an xHCI interface (class 0C0330), the first one found. Computers with only EHCI/UHCI (before about 2012) are left out.
- On computers with EHCI **and** xHCI (like many laptops around 2013) some ports are initially attached to the EHCI controller and are switched over to the xHCI only by the BIOS or the driver. Init then shows ports without a device. On Intel controllers `Init` now switches over by itself (like Linux: PCI register USB3PRM 0xDC → USB3_PSSEN 0xD8 and XUSB2PRM 0xD4 → XUSB2PR 0xD0, followed by a wait of about 100 ms). Not yet tested on real hardware; without the Intel registers you read 0 and nothing changes. Computers with only EHCI (no xHCI) are still left out.
- The waiting times are counting loops over register accesses or TSC ticks, not fixed milliseconds. Commands and transfers wait 1 to 2.5 seconds for an answer.
- The register block of the controller is read with dword accesses only (QEMU returns nonsense for byte and word accesses to capability and port registers). Exception: setting the operating system semaphore during the BIOS handoff writes a single byte, as Linux does.
- Scratchpad buffers (many real controllers require them, QEMU none) are built in, but not yet checked on real hardware.
- All devices must be attached directly to the controller; a hub is detected (class 9), but its ports are not served.
- QEMU with `-machine q35` does not start an ibyt_bare image so far (not even Hello World); testing was done with the default machine `pc`.
