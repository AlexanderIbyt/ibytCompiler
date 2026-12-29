# Dhcp

**get an IPv4 address from the router (DHCP client frames, only with ibyt_bare and ibyt_app).**

## Include

```
import <Dhcp.ibyt>
```

Call: `call Dhcp.Method(...)` (register lists and effects are given at the methods below).

## Overview

```text
Purpose:    A computer on a network has no address at first. It asks the router (the DHCP server) with a broadcast and the router answers with an
            address, the address of the router itself, the subnet mask, a DNS server and the time the address is lent for.
            Dhcp builds the question frames and reads the answers. It does not send or receive: the network card module (for example Rtl) does that.
Method:     Four steps, all with whole Ethernet frames (from the destination MAC on):
              Discover  (we to everybody)   "I need an address"
              Offer     (router to us)      "you can have this one"
              Request   (we to everybody)   "I take it" (names the address and the server)
              Ack       (router to us)      "it is yours" (Nak means: no)
            The frames are broadcast frames with the flag "answer to everybody", because we have no address yet. The transaction number (xid) ties
            an answer to our question: frames with another number are ignored.
Usage:      prepare $base: xid call Dhcp.Reset(keep base, item, admin)
            prepare $base: buffer, $temp: mac, $work: 1 call Dhcp.Build(keep base, keep temp, keep work, focus counter, item, admin)   → $counter = frame length
            ... send the frame (Rtl.Send), then for every frame that comes in (Rtl.Recv):
            prepare $base: frame, $work: length call Dhcp.Parse(keep base, keep work, focus counter, item, admin)   → $counter = 0, 2, 5 or 6
            ... after the Offer (2): Build with $work: 3, send it, wait for the Ack (5)
            prepare $base: number call Dhcp.Info(keep base, focus counter, item)   → $counter = the data of the last Offer or Ack
Info:       0 address   1 server   2 router   3 subnet mask   4 first DNS server   5 lease time in seconds (big endian, as sent)
            An address is 4 bytes in network order: the first number of "192.168.178.1" is the lowest byte of $counter.
Notes:      The buffer for Build must have 512 bytes. A frame in Parse is handled only with a 20-byte IP header (what DHCP servers send).
            Options longer than the frame end the reading; nothing is read beyond the frame. The module keeps its state inside (one lease at a time).
            Repeating Discover after a time-out is the job of the caller (the test program tries three times, 4 seconds each).
            Tested with the Realtek card (Rtl) at a FRITZ!Box: Discover, Offer, Request, Ack. Renewal of the lease and release are not built.
```

## Methods

### `Dhcp.Reset(keep base, item, admin)`

*asm method*

```text
Reset: $base = transaction number (xid, any number, best different at each start, for example the time). Forgets everything that was learned.
Changes: rax, rcx, rdi.
```

### `Dhcp.Build(keep base, keep temp, keep work, focus counter, item, admin)`

*asm method*

```text
Build: $base = buffer (512 bytes), $temp = own MAC (6 bytes), $work = 1 (Discover) or 3 (Request).
Result: $counter (r12) = length of the frame, Carry = 1. The frame is ready for Rtl.Send. Request uses address and server of the last Offer (Parse before).
$base, $temp and $work are preserved. Changes: rax, rcx, rdx, rsi, rdi, r12.
```

### `Dhcp.Parse(keep base, keep work, focus counter, item, admin)`

*asm method*

```text
Parse: $base = frame, $work = its length.
Result: $counter (r12) = 0: not an answer to our question (other frame, other number, too short); 2 = Offer; 5 = Ack; 6 = Nak (other numbers: another DHCP type).
After 2 or 5 the data can be read with Info; frames of other types leave the old data as they were.
$base and $work are preserved. Changes: rax, rcx, rdx, rsi, rdi, r12.
```

### `Dhcp.Info(keep base, focus counter, item)`

*asm method*

```text
Info: $base = 0 address, 1 server, 2 router, 3 subnet mask, 4 DNS server, 5 lease time → $counter (r12) = 4 bytes as they came. Numbers above 5 give 0.
$base is preserved. Changes: rax, rdx, r12.
```

## Example

```
// Get an address from the router: Discover, wait for the Offer, print the address.
ibyt_app
import <BasicBare.ibyt>
import <Clock.ibyt>
import <Memmap.ibyt>
import <Pci.ibyt>
import <Rtl.ibyt>
import <Dhcp.ibyt>

private byte Frame[512]
private byte Buf[2048]
private byte Mac[8]

Start{
    call Clock.Init(_)
    call Memmap.Claim(focus base, focus counter)
    $temp: $base
    prepare $base: $temp call Rtl.Init(base, work, temp, value, unit, index, focus counter, item, admin)
    goto_flag not_carry Fail
    $pBase: Mac
    call Rtl.Mac(keep base)
    $base: 0x1234
    prepare $base call Dhcp.Reset(keep base, item, admin)
    $pBase: Frame
    $pTemp: Mac
    prepare $base, $temp, $work: 1 call Dhcp.Build(keep base, keep temp, keep work, focus counter, item, admin)
    $work: $counter
    $pBase: Frame
    prepare $base, $work call Rtl.Send(keep base, keep work, focus counter, item, admin)
    ->Wait
    $pBase: Buf
    prepare $base, $work: 2048 call Rtl.Recv(keep base, keep work, focus counter, item, admin)
    goto_flag not_carry Wait
    $work: $counter
    $pBase: Buf
    prepare $base, $work call Dhcp.Parse(keep base, keep work, focus counter, item, admin)
    if ($counter != 2){ goto Wait }
    prepare $base: 0 call Dhcp.Info(keep base, focus counter, item)
    $base: $counter
    prepare $base call BasicBare.PrintHex(keep base, item)
    exit
    ->Fail
    $pBase: "no card\n"
    prepare $base call BasicBare.Print(keep base, item)
}
```
