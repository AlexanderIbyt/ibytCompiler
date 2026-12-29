# Web

**A tiny web server: listen on a port, wait for a visitor, answer with a page (only Linux, no libc, builds on Sys).**

## Include

```
import <Basic.ibyt>
import <Sys.ibyt>
import <String.ibyt>
import <Web.ibyt>
```

Call: `call Web.Method(...)` (register lists and effects are given at the methods below). Web needs `Sys`, `String` and `Basic` (import them yourself, modules do not import each other).

## Overview

```text
Purpose:    Makes a computer an HTTP server in a few lines: Listen, Accept, Reply.
Flow:       Listen opens the port on all network cards. Accept waits until one visitor has sent his whole request (method, path, header and the
            body of a POST). Reply sends the answer (status, type, page) and closes the connection ("Connection: close").
Visitors:   Up to 1023 visitors can be connected at the same time (poll): a slow or silent one does not hold up the others.
            A visitor that stays silent is dropped after 3 seconds. The answers are sent one after the other.
Data:       webPub64.Method     1 GET, 2 POST, 3 HEAD, 0 other
            webPub64.PathPtr    the path of the request, e.g. "/" (0 terminated)
            webPub64.TypePtr    content type for the next Reply (0 = text/html; charset=utf-8); is reset after every Reply
            webPub64.ExtraPtr   extra header lines for the next Reply (each line ends with CR LF, 0 = none; Set-Cookie, Location ...); is reset after every Reply
            webPub64.BodyPtr, BodyLen   the content of a POST (0 terminated)
            webPub64.FieldLen   length of the last FormGet result;  Web.Field[640] = the value found by FormGet
            webPub64.ReqPtr, ReqLen     the header of the request;  ValuePtr, ValueLen = the result of HeaderGet
            webPub64.BindLocal  set to 1 before Listen: only this computer (127.0.0.1) can reach the server, for example behind a TLS proxy (https)
Limits:     Only HTTP (no HTTPS), only IPv4. The whole request has to fit into 8 KB; a POST body of more than about 4 KB is refused (the visitor is dropped).
            Ports below 1024 need root rights (80 is the usual port, 8080 works for everybody).
Safety:     Reply sets "X-Content-Type-Options: nosniff". The program decides what it hands out: check paths (for example refuse ".."
            and "\\") before it opens a file for a visitor.
Status:     200, 303, 400, 401, 404, 405 and 429 get their text, any other number is sent as 500.
```

## Methods

### `Web.Listen(base, work, index, counter, slot, value, item)`

*method*  ·  prepare `$value@Port`

```text
Listen: opens the port in $value for visitors. Carry = 1: ok. Carry = 0: the port could not be opened (taken, or no right for a port below 1024).
Set webPub64.BindLocal: 1 before the call to listen only on 127.0.0.1.
```

### `Web.Accept(base, temp, work, index, counter, slot, value, unit, item, admin)`

*method*

```text
Accept: waits up to one second for visitors and collects what they send. Carry = 1: one visitor has sent his whole request,
webPub64.Method, PathPtr (and for a POST BodyPtr, BodyLen) are set; answer him with Reply before the next Accept.
Carry = 0: nothing usable came yet, simply call Accept again. Silent visitors are dropped in the meantime.
```

### `Web.Reply(base, temp, work, counter, slot, value, unit, item, admin)`

*method*  ·  prepare `$base@Page, $value@Length, $work@Status`

```text
Reply: answers the visitor of the last Accept and closes the connection. $base = pointer to the page, $value = its length in bytes,
$work = status (200, 404, 405 ...). For HEAD only the header is sent. TypePtr and ExtraPtr are cleared afterwards.
```

### `Web.FormGet(_, keep base, focus counter, item, admin)`

*asm method*  ·  prepare `$base@Name`

```text
FormGet: finds a field of a submitted form (the content of a POST: name1=value1&name2=value2) and decodes it (+ = blank, %41 = A).
$base = pointer to the name of the field (0 terminated). Carry = 1: the value stands in Web.Field (0 terminated), webPub64.FieldLen = its length.
Control characters in the value become blanks, values longer than 600 bytes are cut. Carry = 0: no such field.
```

### `Web.HeaderGet(_, keep base, item, admin)`

*asm method*  ·  prepare `$base@Name`

```text
HeaderGet: finds a line of the request header, for example the cookie. $base = pointer to the name of the line in lower case with colon
("cookie:"), 0 terminated. Carry = 1: webPub64.ValuePtr = start of the text behind the name (blanks skipped), ValueLen = its length
(up to the end of the line). Carry = 0: the header has no such line. Use it with Auth.Check for the cookie.
```

## Example

```
ibyt_regcheck
import <Basic.ibyt>
import <Sys.ibyt>
import <String.ibyt>
import <Web.ibyt>

byte Page[400]                                           // the answer that is built for one visitor

Start{
    prepare $value@Port: 8080
    call Web.Listen(base, work, index, counter, slot, value, item)
    goto_flag not_carry Failed

    ->Next->
        call Web.Accept(base, temp, work, index, counter, slot, value, unit, item, admin)
        goto_flag not_carry Next↑                        // nobody (complete) yet: ask again

        $value@Method: Web.webPub64.Method
        compare ($value = 2) goto_true Posted            // 2 = POST

        prepare $pBase: Page, $pTemp: "<h1>Hello from ibyt</h1>"
        call String.StrCopy(keep base, keep temp, focus counter, item, admin)
        prepare $pBase: Page
        call String.StrLen(admin, keep base, focus counter)
        $value@Length: $counter
        prepare $pBase: Page, $value, $work@Status: 200
        call Web.Reply(base, temp, work, counter, slot, value, unit, item, admin)
        goto Next↑

        ->Posted->                                       // a form sent name=...: answer with the decoded value
        prepare $pBase: "name"
        call Web.FormGet(_, keep base, focus counter, item, admin)
        prepare $pBase: Page, $pTemp: Web.Field
        call String.StrCopy(keep base, keep temp, focus counter, item, admin)
        $value@Length: Web.webPub64.FieldLen
        prepare $pBase: Page, $value, $work@Status: 200
        call Web.Reply(base, temp, work, counter, slot, value, unit, item, admin)
        goto Next↑

    ->Failed
    prepare $pBase: "port could not be opened\n"
    call Basic.Print(keep base, item, admin)
}
```

Tested: `curl localhost:8080/` answers `<h1>Hello from ibyt</h1>`, `curl -d "name=Anna+M%C3%BCller" localhost:8080/form` answers `Anna Müller`.

## Use in a program (a small site with login)

A real site combines Web with Auth: the program loops over Accept, looks at `webPub64.PathPtr` and decides.

```text
Public page:    path "/"                  → Reply with the start page
Login:          POST "/login"             → FormGet "email" and "password" → Auth.Login → carry = 1: Auth.NewSession, Reply 303 with
                                            webPub64.ExtraPtr = "Location: /app\r\nSet-Cookie: sid=<Auth.Token>; HttpOnly\r\n"
Private pages:  path "/app..."            → HeaderGet "cookie:" → Auth.Check(ValuePtr, ValueLen): carry = 0 → Reply 401 or 303 to "/"
Files:          any other path            → refuse ".." and "\\", read the file, set webPub64.TypePtr by its ending, Reply
```

The complete program (with administration, search and files) is `drafts/ibytweb04/Main.ibyt`. For https put a TLS proxy in front and set `webPub64.BindLocal: 1`, so that only the proxy reaches the server.

## Pitfall

Answer every visitor that `Accept` delivered with `Reply` before you call `Accept` again: the socket belongs to `Reply`, and a forgotten answer leaves the visitor waiting until his own time-out. The page must stay valid until `Reply` has returned (build it in a buffer that is not reused in between). Do not put user input into `webPub64.ExtraPtr` without removing CR and LF, otherwise a visitor can add his own header lines.
