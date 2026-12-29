# Dns

**Resolve names: "example.org" -> IP address (Linux only, without libc, through Net).**

## Include

```
import <Sys.ibyt>
import <Net.ibyt>
import <Dns.ibyt>
```
(The order is important: Dns calls Sys and Net, whose modules must be imported first.)

Call: `call Dns.Method(...)` (register lists and effects are given at the methods below).

## Overview

```text
Dns.Resolve(_, keep base, keep temp, keep work, focus counter, item, admin)
  $base = name (0-terminated), $temp = Addr buffer (32 bytes, see Net), $work = wanted family: 0 = any, 4 = IPv4 only, 6 = IPv6 only.
  carry = 1: address in the Addr buffer (port 0), $counter = family (2 or 10).
  carry = 0: $counter = 1 not found, 2 no name server answered (timeout / not reachable),
                       3 invalid name, 4 error of the name server (SERVFAIL, REFUSED ...).
Order: an IP address as text is only converted (no network); then /etc/hosts; then the name servers from /etc/resolv.conf
(up to 3, 127.0.0.1 if there is no entry) via UDP, with a truncated answer (TC) via TCP. "localhost" also works without a hosts file.
With family 0 IPv4 (A) is searched first, then IPv6 (AAAA), so that a computer without IPv6 connection does not get stuck on an IPv6 address.
Answers are checked: number of the request, question, and only entries that belong to the name or to the CNAME chain count.
Names with only one part ("computer") are not extended by search domains. A dot may follow the name.
Dns.SetFiles(_, keep base, keep temp, item, admin): other files instead of /etc/resolv.conf ($base) and /etc/hosts ($temp), for example for tests (paths up to 127 characters).
Dns.SetServer(_, keep base): fixed address of the name server (Addr buffer with port, usually 53) instead of resolv.conf; $base = 0 removes it again.
Dns.dnsPub64.Timeout (ms, default 2000) and Dns.dnsPub64.Attempts (attempts per server, default 2) control the waiting.
```

## Methods

### `Dns.SetFiles(_, keep base, keep temp, item, admin)`

*asm method*

```text
SetFiles: other files for name servers and hosts.
```

### `Dns.SetServer(_, keep base)`

*asm method*

```text
SetServer: fixed name server. $base = Addr buffer (family and port set) or 0.
```

### `Dns.Resolve(_, keep base, keep temp, keep work, focus counter, item, admin)`

*asm method*

```text
Resolve: see above.
```

## Example

```
import <Basic.ibyt>
import <Sys.ibyt>
import <Net.ibyt>
import <Dns.ibyt>

byte Addr[32]
byte Text[48]

Start{
    // resolve "localhost" (works without a network too)
    $pBase@Name: "localhost"
    $pTemp@Address: Addr
    $work@Family: 4                    // IPv4 only
    prepare $base@Name, $temp@Address, $work@Family
    call Dns.Resolve(_, keep base, keep temp, keep work, focus counter, item, admin)
    goto_flag not_carry Failed

    // print the address as text
    $pBase@Address: Addr
    $pTemp@Text: Text
    prepare $base@Address, $temp@Text
    call Net.FormatIP(_, keep base, keep temp, focus counter, item, admin)
    $pBase@Text: Text
    prepare $base@Text
    call Basic.Print(keep base, item, admin)           // 127.0.0.1
    exit

    ->Failed->
        $pBase@Text: "not found\n"
        prepare $base@Text
        call Basic.Print(keep base, item, admin)
}
```
