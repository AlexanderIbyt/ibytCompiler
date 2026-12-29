# Nic

**one interface for the network card drivers (Rtl = Realtek, E1000 = Intel, Virtio = virtual machines, Rtl8139 = old Realtek PCI), only with ibyt_bare and ibyt_app.**

## Include

```
import <Pci.ibyt>
import <Rtl.ibyt>
import <E1000.ibyt>
import <Virtio.ibyt>
import <Rtl8139.ibyt>
import <Nic.ibyt>
```

Call: `call Nic.Method(...)`. The methods have the same register lists as in the drivers (see `Rtl.md`, `E1000.md`).

## Overview

```text
Purpose:    A program that only wants "the network card" calls Nic and does not care which card is built in.
Method:     Nic.Init tries Rtl, then E1000, then Virtio, then Rtl8139 (the next one only when the one before found no card or a card of another type). The first driver that starts is used
            for all later calls (Mac, Link, Send, Recv, Ids).
Usage:      call Nic.Need(focus counter)                                  → $counter = bytes of the room (the largest of all drivers, 0xF000)
            prepare $base: room call Nic.Init(base, work, temp, value, unit, index, focus counter, item, admin)
                                                                           → Carry = 1: running, $counter = chip number of the driver. Carry = 0: $counter = error code
            call Nic.Which(focus counter)                                 → $counter = 0 no card, 1 Realtek, 2 Intel, 3 virtio-net, 4 RTL8139
            prepare $base: buffer call Nic.Mac(keep base)
            call Nic.Link(focus counter)
            prepare $base: frame, $work: length call Nic.Send(keep base, keep work, focus counter, item, admin)
            prepare $base: buffer, $work: size call Nic.Recv(keep base, keep work, focus counter, item, admin)
            call Nic.Ids(focus counter)                                   → PCI vendor (low 16 bits) and device (high 16 bits) of the card seen last
Errors:     1 no supported card, 2 card of a known maker but another type (Ids shows its number); otherwise the code of the driver that found the card.
Notes:      Memory mapping before Init as in E1000.md (Memmap.Claim, Paging.MapAll). Only one card is used.
            Nic.Send before a successful Init returns Carry = 0 with $counter = 2, Nic.Recv returns Carry = 0.
```

## Test status

| Path | Status |
|---|---|
| Nic with Intel card (`8086:100E`) | tested in QEMU: DHCP, ARP |
| Nic with virtio-net (`1AF4:1000`) | tested in QEMU: DHCP, ARP |
| Nic with Realtek card | not tested through Nic (QEMU has no 8168/8136). The same calls are forwarded unchanged to Rtl, which was tested directly on one RTL8136 |
| Nic with RTL8139 (QEMU `-nic user,model=rtl8139`) | tested in QEMU: DHCP, ARP |
| Nic with a card no driver knows (QEMU `ne2k_pci`) | Init gives error 2, ids `0x802910EC` |

The test program is `dhcptest` with `Nic.` instead of `Rtl.` / `E1000.` (see `nictest-Main.ibyt`).
