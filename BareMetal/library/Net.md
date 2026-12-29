# Net

**Networking: TCP and UDP, client and server, IPv4 and IPv6 (Linux only, through the system calls, without libc).**

## Include

```
import <Sys.ibyt>
import <Net.ibyt>
```
(The order is important: Net calls Sys, whose modules must be imported first.)

Call: `call Net.Method(...)` (register lists and effects are given at the methods below).

## Overview

```text
Addresses: a buffer "Addr" of 32 bytes (sockaddr). It is filled by ParseIP and can go straight into the calls.
    IPv4: bytes 0-1 = 2, bytes 2-3 = port (network order), bytes 4-7 = address.
    IPv6: bytes 0-1 = 10, bytes 2-3 = port, bytes 8-23 = address.
  The length the kernel needs is returned by AddrLen (16 or 28).
Names like "example.org" are resolved by the module Dns (Dns.Resolve fills the same Addr buffer).
Result: carry = 1 success, carry = 0: $counter = error number (errno, see Sys: 111 refused, 110 timed out, 11 timed out while reading, 98 port in use, 97 family not supported).
Time limit: Timeout (milliseconds, default 10000, 0 = unlimited) applies to new connections, send, receive and connect.
All registers except the listed ones (and rax, rcx, rdx, rsi, rdi, r11) are preserved.
```

## Methods

### `Net.ParseIP(_, keep base, keep temp, focus counter, item, admin)`

*asm method*

```text
ParseIP: reads an IP address from the text $base ("192.168.0.1", "::1", "2001:db8::ff00:42:8329", "::ffff:1.2.3.4")
and fills the Addr buffer $temp (32 bytes, cleared first). The port is 0.
Result: carry = 1: $counter = 2 (IPv4) or 10 (IPv6). carry = 0: not a valid text (for example a host name), $counter = 0.
```

### `Net.FormatIP(_, keep base, keep temp, focus counter, item, admin)`

*asm method*

```text
FormatIP: writes the address in the Addr buffer $base as text to $temp (at least 46 bytes, 0-terminated).
IPv6 is shortened according to RFC 5952 (shortest notation: the longest run of zero groups becomes "::").
Result: carry = 1: $counter = length of the text. carry = 0: unknown family.
```

### `Net.SetPort(_, keep base, keep value)`

*asm method*

```text
SetPort: writes the port $value (0..65535) into the Addr buffer $base.
```

### `Net.GetPort(_, keep base, focus counter)`

*asm method*

```text
GetPort: reads the port from the Addr buffer $base. Result: $counter.
```

### `Net.AddrLen(_, keep base, focus counter)`

*asm method*

```text
AddrLen: length of the address in the buffer $base, as the kernel needs it. Result: $counter = 16 (IPv4) or 28 (IPv6).
carry = 0: unknown family, $counter = 0.
```

### `Net.SetTimeout(_, keep base, keep value, focus counter, item)`

*asm method*

```text
SetTimeout: sets the time limit of the socket $base (fd) to $value milliseconds (0 = unlimited).
```

### `Net.TcpConnect(_, keep base, focus counter, item, admin)`

*asm method*

```text
TcpConnect: connects to the address in the Addr buffer $base (port set, IPv4 or IPv6). Result: $counter = fd.
```

### `Net.TcpListen(_, keep base, focus counter, item, admin)`

*asm method*

```text
TcpListen: creates a server socket: address in the Addr buffer $base (port set; "0.0.0.0" or "::" = all network cards).
The port may be reused immediately (SO_REUSEADDR). With IPv6 the socket also accepts IPv4 (V6ONLY off).
Result: $counter = fd.
```

### `Net.Accept(_, keep base, keep temp, focus counter)`

*asm method*

```text
Accept: waits for a connection at the server socket $base. Result: $counter = fd of the new connection (with time limit and NODELAY).
$temp = Addr buffer (at least 28 bytes) for the address of the peer, or 0.
```

### `Net.Send(_, keep base, keep temp, keep work, focus counter)`

*asm method*

```text
Send: sends exactly $work bytes from $temp over $base (fd), repeats on partial sends.
Result: $counter = $work. Errors: for example 32 EPIPE (peer has closed), 11 timed out.
```

### `Net.Recv(_, keep base, keep temp, keep work, focus counter)`

*asm method*

```text
Recv: receives at most $work bytes from $base (fd) to $temp. Result: $counter = bytes received (0 = peer has closed).
On timeout: carry = 0, $counter = 11.
```

### `Net.RecvFull(_, keep base, keep temp, keep work, focus counter)`

*asm method*

```text
RecvFull: receives exactly $work bytes (waits for the rest), aborts if the peer closes before that.
Result: carry = 1: $counter = $work. carry = 0: $counter = error number, or 0 if the peer closed too early (the data received until then is in the buffer, the caller does not know how much: use Recv for that).
```

### `Net.Close(_, keep base, focus counter)`

*asm method*

```text
Close: closes the socket $base (fd).
```

### `Net.Shutdown(_, keep base, keep value, focus counter, item)`

*asm method*

```text
Shutdown: ends sending ($value = 1) or receiving (0) or both (2) on the socket $base; the peer sees "end of data".
```

### `Net.UdpSocket(_, keep base, focus counter, item, admin)`

*asm method*

```text
UdpSocket: creates a UDP socket. $base = family (2 = IPv4, 10 = IPv6). Result: $counter = fd (with time limit).
```

### `Net.Bind(_, keep base, keep temp, focus counter)`

*asm method*

```text
Bind: binds the socket $base (UDP or TCP) to the address in the Addr buffer $temp (port set).
```

### `Net.Connect(_, keep base, keep temp, focus counter)`

*asm method*

```text
Connect: connects the socket $base to the address $temp. With UDP this only sets the default receiver (afterwards Send and Recv are enough).
```

### `Net.SendTo(_, keep base, keep temp, keep work, keep value, focus counter)`

*asm method*

```text
SendTo: sends $work bytes from $temp over the UDP socket $base to the address in the Addr buffer $value. Result: $counter = bytes sent.
```

### `Net.RecvFrom(_, keep base, keep temp, keep work, keep value, focus counter)`

*asm method*

```text
RecvFrom: receives at most $work bytes from the UDP socket $base to $temp; the address of the sender goes into the Addr buffer $value (at least 28 bytes, or 0).
Result: $counter = bytes received.
```

### `Net.Wait(_, keep base, keep value, focus counter, item)`

*asm method*

```text
Wait: waits up to $value milliseconds to see whether there is something to read at the socket $base (new connection, data or end).
carry = 1: yes. carry = 0: no ($counter = 0: time expired).
```

## Example

```
import <Basic.ibyt>
import <Sys.ibyt>
import <Net.ibyt>

byte Addr[32]
byte Buf[64]

Start{
    // 127.0.0.1:5599 as the address
    $pBase@Text: "127.0.0.1"
    $pTemp@Address: Addr
    prepare $base@Text, $temp@Address
    call Net.ParseIP(_, keep base, keep temp, focus counter, item, admin)
    goto_flag not_carry Failed
    $pBase@Address: Addr
    $value@Port: 5599
    prepare $base@Address, $value@Port
    call Net.SetPort(_, keep base, keep value)

    // server: listens; client: connects (the kernel puts the connection in the queue)
    $pBase@Address: Addr
    prepare $base@Address
    call Net.TcpListen(_, keep base, focus counter, item, admin)
    goto_flag not_carry Failed
    $slot: $counter@Fd                               // server socket: slot, client: unit, accepted: peta (the Net methods do not list them)
    $pBase@Address: Addr
    prepare $base@Address
    call Net.TcpConnect(_, keep base, focus counter, item, admin)
    goto_flag not_carry Failed
    $unit: $counter@Fd

    $base@Server: $slot
    $temp@Address: 0
    prepare $base@Server, $temp@Address
    call Net.Accept(_, keep base, keep temp, focus counter)
    goto_flag not_carry Failed
    $peta: $counter@Fd

    // the client sends 5 bytes, the server receives them and prints them
    $base@Fd: $unit
    $pTemp@Data: "Hello"
    $work@Count: 5
    prepare $base@Fd, $temp@Data, $work@Count
    call Net.Send(_, keep base, keep temp, keep work, focus counter)
    goto_flag not_carry Failed

    $base@Fd: $peta
    $pTemp@Buffer: Buf
    $work@Count: 5
    prepare $base@Fd, $temp@Buffer, $work@Count
    call Net.RecvFull(_, keep base, keep temp, keep work, focus counter)
    goto_flag not_carry Failed

    $pBase@Text: Buf
    prepare $base@Text
    call Basic.Print(keep base, item, admin)         // Hello

    $base@Fd: $peta
    prepare $base@Fd
    call Net.Close(_, keep base, focus counter)
    $base@Fd: $unit
    prepare $base@Fd
    call Net.Close(_, keep base, focus counter)
    $base@Fd: $slot
    prepare $base@Fd
    call Net.Close(_, keep base, focus counter)
    goto Stop↓

    ->Failed
        $pBase@Text: "network error\n"
        prepare $base@Text
        call Basic.Print(keep base, item, admin)
    ->Stop
}
```
