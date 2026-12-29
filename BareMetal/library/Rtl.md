# Rtl

**network cards Realtek RTL8111/8168 and RTL810x without an operating system (only with ibyt_bare and ibyt_app).**

## Include

```
import <Pci.ibyt>
import <Rtl.ibyt>
```

Call: `call Rtl.Method(...)` (register lists and effects are given at the methods below).

## Overview

```text
Purpose:    Finds a Realtek wired network card, starts it and sends and receives raw Ethernet frames. IP, DHCP, TCP and the rest are other modules
            (Dhcp is the first one).
Method:     The card registers are used through the I/O port of BAR0 (no memory mapping needed). Polling, no interrupts.
            Receive: a ring of 16 descriptors with 2048 bytes each. Send: a ring of 4 descriptors, one frame at a time (Send waits until the card has taken it).
            A frame is: destination MAC (6), source MAC (6), type (2), data. The card adds and removes the CRC itself.
            The receive filter takes frames to the own MAC, broadcast and all multicast.
Room:       The driver needs a memory area that is 4096-aligned and below 4 GiB (Rtl.Need gives the size, 0xB000 bytes). Memmap.Claim gives such an area.
Usage:      call Rtl.Need(focus counter)                                             → $counter = bytes the room must have
            prepare $base: room call Rtl.Init(base, work, temp, value, unit, index, focus counter, item, admin)
                                                                                      → Carry = 1: running, $counter = chip bits (see Chip). Carry = 0: $counter = error code
            prepare $base: buffer call Rtl.Mac(keep base)                             → the 6 bytes of the own MAC address
            call Rtl.Link(focus counter)                                              → $counter = PHY status (bit 1 link, bit 0 full duplex, bits 2 to 4: 10, 100, 1000 Mbit/s)
            prepare $base: frame, $work: length call Rtl.Send(keep base, keep work, focus counter, item, admin)
            prepare $base: buffer, $work: size call Rtl.Recv(keep base, keep work, focus counter, item, admin)
Errors:     1 no Realtek network card   2 Realtek card of another type (Ids shows its number)   3 BAR0 is not an I/O port
            4 reset hangs   5 room not 4096-aligned or not below 4 GiB
Notes:      Only the first Realtek card is used. No VLAN, no checksum offload, no interrupts, no other multicast filter than "all".
            After a cable is plugged in, the link needs a few seconds: wait for Link bit 1 before sending (the test programs wait up to 10 seconds).
```

## Supported cards and test status

| PCI id | Card | Status |
|---|---|---|
| `10EC:8168` | RTL8111/8168, Gigabit | not tested on real hardware (QEMU has no RTL8168) |
| `10EC:8161` | RTL8111 variant | not tested on real hardware, same start as 8168 |
| `10EC:8136` | RTL810x, Fast Ethernet | tested on one real card (Intel Celeron computer, chip bits `0x449`): link up, send, receive, DHCP at a FRITZ!Box |

Other Realtek cards (8139, 8169, 8125) give error 2; `Rtl.Ids` shows the number so that a report can say which card it was.

For every card that is not 8168/8161, Init sets bit 7 of the register `0x6F` (PHY power) after the reset. As far as known, the Linux driver does this
for newer Fast Ethernet chips; this was not checked against its source. The 8136 worked with it; without it was not tried.

A card that does not come up: the test programs `rtltest` and `dhcptest` show the error code, the PCI id (`Rtl.Ids`), the chip bits (`Rtl.Chip`) and
the PHY status. `Rtl.PhyRead` and `Rtl.Reg8` read PHY and card registers for such a search.

## Methods

### `Rtl.Need(focus counter)`

*asm method*

```text
Need: $counter (r12) = bytes of the room (0xB000). Changes: r12.
```

### `Rtl.Init(base, work, temp, value, unit, index, focus counter, item, admin)`

*asm method*

```text
Init: $base = room (4096-aligned, below 4 GiB, Need bytes). Finds the card by its PCI class, switches on I/O space and bus master, resets the card, reads the MAC,
sets up the rings, starts send and receive, starts auto negotiation.
Result: Carry = 1: $counter = chip bits (bits 20 to 31 of the send configuration, masked 0x7CF; for the test report). Carry = 0: $counter = error code 1 to 5.
Changes all registers of the list.
```

### `Rtl.Mac(keep base)`

*asm method*

```text
Mac: $base = buffer (6 bytes or more) → the own MAC address. $base is preserved. Changes: rax.
```

### `Rtl.Link(focus counter)`

*asm method*

```text
Link: $counter (r12) = PHY status (card register 0x6C): bit 1 = link up, bit 0 = full duplex, bit 2 = 10, bit 3 = 100, bit 4 = 1000 Mbit/s. Changes: rax, rdx, r12.
```

### `Rtl.Send(keep base, keep work, focus counter, item, admin)`

*asm method*

```text
Send: $base = frame (from the destination MAC on), $work = length (14 to 1514). Frames shorter than 60 bytes are filled with zeros.
Result: Carry = 1: the card has sent the frame. Carry = 0: $counter = 1 length wrong, 2 the card did not take or send it in time.
$base and $work are preserved. Changes: rax, rcx, rdx, rsi, rdi, r12.
```

### `Rtl.Recv(keep base, keep work, focus counter, item, admin)`

*asm method*

```text
Recv: $base = buffer, $work = its size. Carry = 1: a frame was copied (cut at the size of the buffer), $counter = its length without CRC.
Carry = 0: no frame is waiting (call again). Frames with errors are dropped. Call it often (the ring has 16 places).
$base and $work are preserved. Changes: rax, rcx, rdx, rsi, rdi, r12.
```

### `Rtl.Ids(focus counter)`

*asm method*

```text
Ids: $counter (r12) = PCI vendor (low 16 bits) and device (high 16 bits) of the last Realtek card seen by Init. Changes: r12.
```

### `Rtl.Chip(focus counter)`

*asm method*

```text
Chip: $counter (r12) = the chip bits found by Init (also the result of Init). Changes: r12.
```

### `Rtl.PhyRead(keep base, focus counter)`

*asm method*

```text
PhyRead: $base = PHY register (0 to 31) → $counter = its 16 bits, 0xFFFFFFFF if the PHY does not answer. For diagnosis. Changes: rax, rcx, rdx, r12.
```

### `Rtl.Reg8(keep base, focus counter)`

*asm method*

```text
Reg8: $base = offset of a card register → $counter = the byte. For diagnosis. Changes: rax, rdx, r12.
```

## Example

See the example in `Dhcp.md` (card start, send and receive together with DHCP).
