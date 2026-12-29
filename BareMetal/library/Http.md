# Http

**HTTP/1.1 client and small server (Linux only, without libc, through Net and Dns).**

## Include

```
import <Http.ibyt>
```

Call: `call Http.Method(...)` (register lists and effects are given at the methods below).

## Overview

```text
Include: import <Basic.ibyt>, <Sys.ibyt>, <Net.ibyt>, <Dns.ibyt>, <Http.ibyt> (in this order).
===== Client =====
Http.Get(_, keep base, keep temp, keep work, focus counter)
Http.Post(_, keep base, keep temp, keep work, focus counter)
  $base = URL (0-terminated), e.g. "http://example.org:8080/path?x=1". Without "http://", http is assumed.
  $temp = buffer for the response, $work = its size. The whole response (headers and body) must fit in (otherwise error 1005).
  carry = 1: $counter = status code (200, 404 ...). The buffer holds the response; chunked bodies are already reassembled.
    Http.httpPub64.HeadPtr/HeadLen: headers (first line = status line), Http.httpPub64.BodyPtr/BodyLen: the body, Http.httpPub64.Status: the status code.
    A 0 follows the body if there is still room in the buffer (handy for text).
  carry = 0: $counter = error number: system error (for example 111 refused, 11 timeout, 104 connection reset) or
    1001 invalid URL, 1002 "https" not supported yet, 1003 name not found (Http.httpPub64.DnsError = error of Dns.Resolve),
    1004 invalid response / connection closed too early, 1005 buffer too small, 1006 too many redirects, 1007 no client there (server).
Redirects (301, 302, 303, 307, 308 with Location) are followed: Http.httpPub64.Follow (1 = yes, default) and Http.httpPub64.MaxRedirects (default 5).
  For 301/302/303 a POST becomes a GET without body, for 307/308 it stays a POST. Http.httpPub64.Redirects counts the ones followed.
Http.SetBody(_, keep base, keep value, focus counter): body for Post ($base = pointer, $value = length; 0/0 = none).
Http.SetContentType(_, keep base, focus counter, item, admin): Content-Type for Post and for Respond (0 = default: form-urlencoded / text/plain).
Http.AddHeader(_, keep base, focus counter, item, admin): appends a header line ("Name: value", without line end), goes into every request and every response.
Http.ClearHeaders(_): deletes all header lines from AddHeader.
Http.GetHeader(_, keep base, focus counter, item, admin): looks up a header line of the last response/request (case does not matter, without colon).
  carry = 1: $counter = pointer to the value, Http.httpPub64.HeaderLen = length (the value is NOT 0-terminated). carry = 0: not there.
Http.ParseUrl(_, keep base, focus counter, item, admin): splits a URL into Http.UrlHost, Http.httpPub64.UrlPort, Http.UrlPath, Http.httpPub64.UrlTls (carry = 0: 1001).
The time limit applies per connect/send/receive: Net.netPub64.Timeout (default 10 s).
===== Server (one client after the other) =====
Net.TcpListen creates the server socket. Then, for each client:
Http.Accept(_, keep base, keep temp, keep work, focus counter, item, admin)
  $base = server socket, $temp = buffer for the request, $work = size. Waits for a client and reads the whole request (including the body).
  carry = 1: $counter = method (Http.httpPub64.ReqMethod: 1 GET, 2 POST, 3 HEAD, 4 PUT, 5 DELETE, 6 OPTIONS, 7 PATCH, 0 other).
    Http.httpPub64.PathPtr / PathLen: path with query (0-terminated), Http.httpPub64.BodyPtr / BodyLen: body, GetHeader reads the header lines,
    Http.Peer: address of the client (Addr buffer, Net.FormatIP).
  carry = 0: $counter = error (11 timeout, 1004 invalid, 1005 request larger than the buffer). The client is already closed then.
Http.Respond(_, keep base, keep value, keep work, focus counter, item, admin)
  answers with status $work, body $base (pointer) of length $value, Content-Type from SetContentType and the lines from AddHeader;
  then closes the client ("Connection: close"). For HEAD the body is not sent.
Http.DropClient(keep base, keep counter): closes the client without a response.
```

## Methods

### `Http.ParseUrl(_, keep base, focus counter, item, admin)`

*asm method*

```text
ParseUrl: splits the URL $base into UrlTls, UrlPort, UrlHost (without []), UrlHostText (with []), UrlPath (with query, without #part).
```

### `Http.Get(_, keep base, keep temp, keep work, focus counter)`

*asm method*

```text
Get: fetches the URL $base with GET. $temp = buffer for the response, $work = its size. Carry = 1: $counter = status code. Carry = 0: $counter = error number (see overview).
```

### `Http.Post(_, keep base, keep temp, keep work, focus counter)`

*asm method*

```text
Post: like Get, but sends the body from SetBody with POST.
```

### `Http.SetBody(_, keep base, keep value, focus counter)`

*asm method*

```text
SetBody: body for Post. $base = pointer, $value = length (0/0 = no body).
```

### `Http.SetContentType(_, keep base, focus counter, item, admin)`

*asm method*

```text
SetContentType: Content-Type for Post and Respond. $base = 0-terminated text, 0 = default (form-urlencoded for Post, text/plain for Respond).
```

### `Http.AddHeader(_, keep base, focus counter, item, admin)`

*asm method*

```text
AddHeader: appends the header line $base ("Name: value", without line end). It goes into every request and every response until ClearHeaders is called.
```

### `Http.ClearHeaders(_)`

*asm method*

```text
ClearHeaders: deletes all header lines from AddHeader.
```

### `Http.GetHeader(_, keep base, focus counter, item, admin)`

*asm method*

```text
GetHeader: looks up the header line $base (name only, case does not matter, without colon) in the last response/request.
Carry = 1: $counter = pointer to the value, Http.httpPub64.HeaderLen = length (not 0-terminated). Carry = 0: not there.
```

### `Http.DropClient(keep base, keep counter)`

*asm method*

```text
DropClient: closes the current client without a response.
```

### `Http.Accept(_, keep base, keep temp, keep work, focus counter, item, admin)`

*asm method*

```text
Accept: waits for a client at the server socket $base and reads the whole request into $temp ($work = size of the buffer).
Carry = 1: $counter = method (1 GET, 2 POST, 3 HEAD, 4 PUT, 5 DELETE, 6 OPTIONS, 7 PATCH, 0 other); path and body are in Http.httpPub64.PathPtr/PathLen and BodyPtr/BodyLen.
Carry = 0: $counter = error (11, 1004, 1005); the client is already closed then.
```

### `Http.Respond(_, keep base, keep value, keep work, focus counter, item, admin)`

*asm method*

```text
Respond: answers with status $work and the body ($base = pointer, $value = length), then closes the client. Content-Type from SetContentType, header lines from AddHeader.
```

## Example

Fetch a page (tested against a local server):

```
import <Basic.ibyt>
import <Sys.ibyt>
import <Net.ibyt>
import <Dns.ibyt>
import <Http.ibyt>

byte Answer[8192]

Start{
    // fetch a page; status code in $counter, body in Http.BodyPtr
    $pBase@Url: "http://127.0.0.1:8080/hello"
    $pTemp@Buffer: Answer
    $work@Size: 8192
    prepare $base@Url, $temp@Buffer, $work@Size
    call Http.Get(_, keep base, keep temp, keep work, focus counter)
    goto_flag not_carry Failed

    $base@Text: Http.httpPub64.BodyPtr          // the body is 0-terminated if there was still room in the buffer
    prepare $base@Text
    call Basic.Print(keep base, item, admin)
    exit

    ->Failed->
        $pBase@Text: "Abruf fehlgeschlagen\n"
        prepare $base@Text
        call Basic.Print(keep base, item, admin)
}
```
