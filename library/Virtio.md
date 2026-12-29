# Virtio

**network card "virtio-net" of virtual machines without an operating system (only with ibyt_bare and ibyt_app).**

## Include

```
import <Pci.ibyt>
import <Virtio.ibyt>
```

Call: `call Virtio.Method(...)` (register lists and effects are given at the methods below).

## Overview

```text
Purpose:    The virtual network card of QEMU, KVM and other hosts (PCI 1AF4:1000, the "legacy" or "transitional" interface). Sends and receives raw Ethernet
            frames. IP, DHCP, TCP and the rest are other modules (Dhcp). A card that offers only the modern interface (1AF4:1041) is NOT handled: error 2.
Method:     Registers through the I/O port of BAR0, polling, no interrupts. Two queues (0 = receive, 1 = send) in the room, with the layout of the legacy
            virtqueue: descriptors, available ring, used ring on the next 4096 boundary. No offloads: every frame is preceded by a header of 10 zero bytes.
            Receive: 16 buffers of 2048 bytes. Send: one buffer, one frame at a time.
Room:       4096-aligned, below 4 GiB, Virtio.Need bytes (0xF000). Memmap.Claim gives such an area.
Usage:      call Virtio.Need(focus counter)                                          → $counter = bytes the room must have
            prepare $base: room call Virtio.Init(base, work, temp, value, unit, index, focus counter, item, admin)
                                                                                      → Carry = 1: running, $counter = PCI device number. Carry = 0: $counter = error code
            prepare $base: buffer call Virtio.Mac(keep base)                          → the 6 bytes of the own MAC address
            call Virtio.Link(focus counter)                                           → $counter = 0x13 when the link is up (bit 1 link, bit 0 full duplex, bit 4 "1000"), 0 when down
            prepare $base: frame, $work: length call Virtio.Send(keep base, keep work, focus counter, item, admin)
            prepare $base: buffer, $work: size call Virtio.Recv(keep base, keep work, focus counter, item, admin)
Errors:     1 no virtio network card   2 virtio card of another type (Ids shows it)   3 BAR0 is not an I/O port   4 reset hangs
            5 room not 4096-aligned or not below 4 GiB   6 queue size not supported (power of two from 16 to 256 needed)
Notes:      Only the first card is used. The speed shown by Link is not a real speed. Only the features MAC and STATUS are used.
```

## Supported cards and test status

| PCI id | Card | Status |
|---|---|---|
| `1AF4:1000` | virtio-net, transitional (legacy I/O interface) | tested in QEMU (`-netdev user,id=n0 -device virtio-net-pci-transitional,netdev=n0`, also `-nic user,model=virtio-net-pci`): link, send, receive, DHCP (10.0.2.15), ARP reply. Not tested on another host |
| `1AF4:1041` | virtio-net, modern only | not supported, error 2 (QEMU `virtio-net-pci-non-transitional` gives this) |

## Methods

### `Virtio.Need(focus counter)`

*asm method*

```text
Need: $counter (r12) = bytes of the room (0xF000). Changes: r12.
```

### `Virtio.Init(base, work, temp, value, unit, index, focus counter, item, admin)`

*asm method*

```text
Init: $base = room. Finds the card by its PCI class, switches on I/O space and bus master, resets the card, negotiates the features MAC and STATUS,
sets up both queues, reads the MAC and starts the card.
Result: Carry = 1: $counter = PCI device number. Carry = 0: $counter = error code 1 to 6. Changes all registers of the list.
```

### `Virtio.Mac(keep base)`

*asm method*

```text
Mac: $base = buffer (6 bytes or more) → the own MAC address. $base is preserved.
```

### `Virtio.Link(focus counter)`

*asm method*

```text
Link: $counter (r12) = 0x13 link up, 0 link down (without the STATUS feature always 0x13).
```

### `Virtio.Send(keep base, keep work, focus counter, item, admin)`

*asm method*

```text
Send: $base = frame (from the destination MAC on), $work = length (14 to 1514). Shorter than 60 bytes is filled with zeros.
Result: Carry = 1: sent. Carry = 0: $counter = 1 length wrong, 2 the card did not send in time. $base and $work are preserved.
```

### `Virtio.Recv(keep base, keep work, focus counter, item, admin)`

*asm method*

```text
Recv: $base = buffer, $work = its size. Carry = 1: a frame was copied (cut at the size of the buffer), $counter = its length.
Carry = 0: no frame waiting (call again). Call it often (16 places). $base and $work are preserved.
```

### `Virtio.Ids(focus counter)` and `Virtio.Chip(focus counter)`

*asm method*

```text
Ids: $counter = PCI vendor (low 16 bits) and device (high 16 bits) of the last virtio card seen by Init. Chip: $counter = the PCI device number found by Init.
```

## Example

The test program works like `dhcptest` with `Virtio.` instead of `Rtl.` (see `Dhcp.md`).
