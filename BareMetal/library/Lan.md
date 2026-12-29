# LanBare

**two computers talk to each other over one network cable, without an operating system and without IP, only with ibyt_bare and ibyt_app.**

## Include

```
import <Pci.ibyt>
import <Rtl.ibyt>
import <E1000.ibyt>
import <Virtio.ibyt>
import <Rtl8139.ibyt>
import <Nic.ibyt>
import <Sha256.ibyt>
import <LanBare.ibyt>
```

Call: `call LanBare.Method(...)`.

## Overview

```text
Purpose:    The first step of the BareMetal network: find the other computer on the cable and exchange small blocks of data with it.
            No router, no IP address. Both computers can run the same program and need the same key.
Method:     Raw Ethernet frames, EtherType 0x88B5 (reserved for local experiments):
            destination MAC (6), source MAC (6), 88 B5, "IBL2", kind (1), confirm (1), length (2), number (8), data (0 to 1468), tag (16).
Key:        SetKey turns the typed text into a 32 byte key (PBKDF2-HMAC-SHA256, 100000 rounds).
Tag:        The first 16 bytes of HMAC-SHA256 over the whole frame. A wrong tag means: the frame is thrown away.
Partner:    Each computer makes a new random value at every start. The partner is the one that returns our own value with a
            correct tag, so a recording from an earlier start does not work.
Numbers:    Data frames are tagged with a key made from both random values, and their numbers must rise: a repeated frame is dropped.
Confirmed:  SendSure sends a block again until the partner confirms it (one block on the way at a time).
            Blocks to be confirmed have their own numbers; a repeated one is confirmed again but delivered only once.
Floods:     A frame whose number cannot be right is dropped before the tag is calculated. Searches of other computers are
            dropped without calculation once connected; searches are answered at most 4 times per time window.
Limits:     No encryption: everybody on the cable can read the data. A block sent with Send is not sent again. Somebody who
            reads along can forge frames with fitting numbers, which costs time to reject: use SendSure for data that must
            arrive. A flood that fills the cable can stop everything. Somebody who records the frames can try to guess the key
            offline: use a long one. To connect again after a restart of one computer, start both programs again.
```

## Supported cards

| Card (through Nic) | Status of LanBare with key (IBL2) |
|---|---|
| Intel `8086:100E` (e1000) | tested in QEMU |
| virtio-net `1AF4:1000` | tested in QEMU |
| Realtek RTL8139 | tested in QEMU (search with different keys) |
| Realtek RTL810x `10EC:8136` | not yet tested on real hardware (the version without key worked) |
| Realtek RTL8111/8168 `10EC:8168` | not yet tested on real hardware (the version without key worked) |

Tested in QEMU with a program between the two computers: forged, changed, repeated and reflected frames and frames of an earlier
connection were not accepted. Every tag was also checked with an independent HMAC-SHA256 (Python).

## Methods

```text
prepare $base: password, $work: length call LanBare.SetKey(keep base, keep work, keep temp, item, admin)
    Call it once before Start, on both computers with the same text. It takes a moment on purpose.

prepare $base: room call LanBare.Start(base, work, temp, value, unit, index, focus counter, item, admin)
    Starts the card. room as for Nic.Init (4096-aligned, memory mapped, Nic.Need bytes).
    Carry = 1: running. Carry = 0: $counter = error code of Nic.Init, or 90 when SetKey was not called.

call LanBare.Hello(base, work, temp, value, focus counter, item, admin)
    Asks "is somebody there?". Call it again (about twice a second) until Found gives 1.

call LanBare.Found(focus counter)
    $counter = 1 when the partner is known, else 0.

prepare $base: data, $work: length, $temp: kind call LanBare.Send(keep base, keep work, keep temp, value, focus counter, item, admin)
    Sends 0 to 1468 bytes to the partner. kind = 1 to 200, its meaning is up to the program.
    Carry = 1: sent. Carry = 0: no partner, wrong length or kind, or the card did not send.

prepare $base: data, $work: length, $temp: kind call LanBare.SendSure(keep base, keep work, keep temp, value, focus counter, item, admin)
    Like Send, but the block is sent again until the partner confirms it. The data is copied, the buffer is free at once.
    Carry = 1: on its way. Carry = 0: no partner, wrong length or kind, or the block before is still waiting.
    The repeating happens inside Recv, so keep calling Recv. Both computers need this version of LanBare.

call LanBare.Waiting(focus counter)
    $counter = 0 confirmed (or nothing sent), 1 still waiting, 2 given up after 100 attempts (several seconds).

prepare $base: buffer, $work: size call LanBare.Recv(keep base, keep work, focus temp, value, focus counter, item, admin)
    Call it often: it also answers the partner's search.
    Carry = 1: $counter = length, $temp = kind. Carry = 0: nothing for the program.
    A block that is longer than size is dropped (and not confirmed).

prepare $base: buffer call LanBare.Peer(keep base)
    The 6 bytes of the partner's MAC address.

call LanBare.Dropped(focus counter)
    $counter = number of frames with our type that were thrown away.

call LanBare.BadKey(focus counter)
    $counter = number of those with a wrong tag: another key on the other computer, or a forged or changed frame.
```

Sending a block that must arrive (inside a program that is connected):

```
    prepare $base, $work, $temp call LanBare.SendSure(keep base, keep work, keep temp, value, focus counter, item, admin)
    ->Wait
    call Look(base, work, temp, value, focus counter, item, admin)     // calls LanBare.Recv
    call LanBare.Waiting(focus counter)
    if ($counter = 1){ goto Wait }
    if ($counter = 2){ goto Lost }
```

The own MAC address comes from `Nic.Mac`, the link state from `Nic.Link`.

## Example

Start it on both computers. Each one shows the greeting of the other.

```
// LanBare example: start it on both computers. Each one greets the other and shows the greeting it received.
ibyt_img
import <BasicBare.ibyt>
import <Keyboard.ibyt>
import <Clock.ibyt>
import <Memmap.ibyt>
import <Pci.ibyt>
import <Paging.ibyt>
import <Rtl.ibyt>
import <E1000.ibyt>
import <Virtio.ibyt>
import <Rtl8139.ibyt>
import <Nic.ibyt>
import <Sha256.ibyt>
import <LanBare.ibyt>

private int64 ex{ Room: 0, Since: 0, Got: 0 }
private byte Key[]: "change this key"     // the same on both computers; a real program asks for it
private byte Rx[1600]
private byte Hi[]: "Hello from the other computer!"

prepare $pBase@Text
private methode Line(base, item){
    prepare $pBase call BasicBare.OutLine(keep base, item)
}

// reads one block; a greeting is printed
private methode Look(base, work, temp, value, focus counter, item, admin){
    $pBase: Rx
    prepare $base, $work: 1599 call LanBare.Recv(keep base, keep work, focus temp, value, focus counter, item, admin)
    goto_flag not_carry Nothing
    Rx[$counter]: 0
    $temp: ex.Got
    if ($temp = 1){ goto Nothing }
    ex.Got: 1
    $pBase: Rx
    prepare $pBase call BasicBare.OutLine(keep base, item)
    ->Nothing
}

Start{
    call Keyboard.Init(_, admin)
    call Clock.Init(_)
    call Memmap.Claim(focus base, focus counter)
    goto_flag carry HaveRoom
    exit
    ->HaveRoom
    $temp: $base
    $temp +: 4095
    $temp &: -4096
    ex.Room: $temp
    prepare $base: $temp
    call Paging.MapAll(keep base, focus counter, item, admin)
    $base: ex.Room
    $base +: 0x120000
    $pBase: Key
    prepare $base, $work: 15 call LanBare.SetKey(keep base, keep work, keep temp, item, admin)
    $base: ex.Room
    $base +: 0x120000
    prepare $base call LanBare.Start(base, work, temp, value, unit, index, focus counter, item, admin)
    goto_flag carry CardOk
    prepare $pBase: "no usable network card" call Line(base, item)
    goto End
    ->CardOk
    prepare $pBase: "searching the other computer ..." call Line(base, item)

    // ask twice a second until the partner is known
    ->Search
    call LanBare.Hello(base, work, temp, value, focus counter, item, admin)
    call Clock.Ms(_)
    ex.Since: _
    ->Wait
    call Look(base, work, temp, value, focus counter, item, admin)
    call LanBare.Found(focus counter)
    if ($counter = 1){ goto Greet }
    call Clock.Ms(_)
    $counter: _
    $counter -: ex.Since
    if ($counter < 500){ goto Wait }
    goto Search

    // send the greeting every second until we have heard theirs, then once more
    ->Greet
    $pBase: Hi
    $temp: 1
    prepare $base, $work: 30, $temp call LanBare.Send(keep base, keep work, keep temp, value, focus counter, item, admin)
    call Clock.Ms(_)
    ex.Since: _
    ->Listen
    call Look(base, work, temp, value, focus counter, item, admin)
    call Clock.Ms(_)
    $counter: _
    $counter -: ex.Since
    if ($counter < 1000){ goto Listen }
    $temp: ex.Got
    if ($temp = 0){ goto Greet }
    $pBase: Hi
    $temp: 1
    prepare $base, $work: 30, $temp call LanBare.Send(keep base, keep work, keep temp, value, focus counter, item, admin)
    ->End
    prepare $pBase: "Done. Press a key." call Line(base, item)
    call Keyboard.GetKey(_, focus base)
    exit
}
```
