# Auth

**users, passwords and sessions for small web servers (Linux).**

## Include

```
import <Sys.ibyt>
import <Sha256.ibyt>
import <Auth.ibyt>
```

Call: `call Auth.Method(...)`. Auth needs `Sha256` and `Sys` (import them yourself, modules do not import each other).

## Overview

```text
Purpose:    Keeps up to 1000 users (e-mail, name, password) and the visitors that are logged in.
            Passwords are never stored: only a salted PBKDF2-HMAC-SHA256 key (Sha256.Pbkdf2, 120000 repetitions) is kept.
File:       users.dat in the working folder, one record of 160 bytes per user, new users are appended (permissions 0600).
            Record: e-mail (64, lower case, 0 terminated), name (32), salt (16), key (32), registered (8, seconds since 1970), spare (8).
            The record of user N is at Auth.Users + N * 160 (e-mail at 0, name at 64, registered at 144).
Flow:       Load at the start. Register for a new user, Login for a known one. After a good Login: NewSession and send
            "sid=<Auth.Token>" to the browser as a cookie. At every request: Check with the text of the Cookie line.
Data:       authPub64.Count    number of users
            authPub64.User     number of the user (after a good Register, Login or Check)
            authPub64.Result   reason after carry = 0 (see the methods)
            Token[40]          cookie text of the newest session (32 characters + 0)
Limits:     Sessions live 24 hours and are forgotten when the program stops (everybody has to log in again).
            Up to 1024 visitors are logged in at the same time (the oldest session is replaced).
            20 wrong logins per minute for the whole server, then Login answers Result 6.
Notes:      Login always computes the key, also for an unknown e-mail, so the time does not tell whether the address exists.
            The e-mail is compared in lower case. Check and Logout read only "sid=" + 32 characters, other cookies do not matter.
```

## Methods

### `Auth.Load(_, item, admin)`

*asm method*

```text
Load: reads users.dat once at the start. A missing file is fine (no users yet). Carry = 1 always.
```

### `Auth.Register(_, keep base, keep temp, keep work, item, admin)`

*asm method*  ·  prepare `$base@Email, $temp@Name, $work@Password`

```text
Register: makes a new user and appends it to users.dat (with fsync).
Carry = 1: the user exists now, authPub64.User = its number.
Carry = 0: authPub64.Result tells why:  1 e-mail not usable (5..63 characters, exactly one @, a dot behind it, no < > " ' & \ and no blanks),
           2 password not 8..100 characters,  3 e-mail already registered,  4 user list full (1000),  5 file could not be written.
```

### `Auth.Login(_, keep base, keep work, item, admin)`

*asm method*  ·  prepare `$base@Email, $work@Password`

```text
Login: checks e-mail and password. Carry = 1: right, authPub64.User = the user number.
Carry = 0: authPub64.Result = 1 wrong (or e-mail not usable), 6 too many wrong attempts lately (20 per minute for the whole server).
```

### `Auth.NewSession(_, keep base, item, admin)`

*asm method*  ·  prepare `$base@User`

```text
NewSession: starts a session for the user number in $base. The text for the cookie (32 hex characters + 0) stands in Auth.Token.
The oldest session is replaced when 1024 are in use. Carry = 1 always.
```

### `Auth.Check(_, keep base, keep temp, item, admin)`

*asm method*  ·  prepare `$base@Cookie, $temp@Length`

```text
Check: $base = the value of the Cookie line, $temp = its length. Carry = 1 when it holds "sid=<token>" of a logged in visitor
(authPub64.User = the user number). Carry = 0: no valid session (also when the session is older than 24 hours).
```

### `Auth.Logout(_, keep base, keep temp, item, admin)`

*asm method*  ·  prepare `$base@Cookie, $temp@Length`

```text
Logout: ends the session named in the Cookie text (same input as Check). Carry = 1: it existed. Carry = 0: nothing to end.
```

### Private working parts

`Rand`, `NowSec`, `Norm`, `Find`, `TextLen`, `CookieSid` and `SessFind` are `private`: only the methods above use them (random bytes from the system, seconds of a clock that never jumps back, e-mail check and lower-casing, search of a user, length of a text, finding "sid=" in a cookie, session lookup). A program calls only `Load`, `Register`, `Login`, `NewSession`, `Check` and `Logout`.

## Example

```
ibyt_regcheck
import <Basic.ibyt>
import <String.ibyt>
import <Sys.ibyt>
import <Sha256.ibyt>
import <Auth.ibyt>

byte Cookie[64]

prepare $pBase@Text
private methode Say(_, base, item, admin){
    prepare $base
    call Basic.Print(keep base, item, admin)
    prepare $base: 10
    call Basic.PrintChar(keep base, item, admin)
}

Start{
    call Auth.Load(_, item, admin)                      // at the start: reads users.dat (a missing file is fine)

    prepare $pBase: "Anna@Example.org", $pTemp: "Anna", $pWork: "geheim-1234"
    call Auth.Register(_, keep base, keep temp, keep work, item, admin)
    goto_flag not_carry Failed
    prepare $pBase: "registered"
    call Say(_, base, item, admin)

    prepare $pBase: "anna@example.org", $pWork: "geheim-1234"      // the e-mail is compared in lower case
    call Auth.Login(_, keep base, keep work, item, admin)
    goto_flag not_carry Failed
    prepare $pBase: "login ok"
    call Say(_, base, item, admin)

    $base: Auth.authPub64.User                          // number of the user that has just logged in
    prepare $base
    call Auth.NewSession(_, keep base, item, admin)     // the token stands in Auth.Token (32 characters)

    // the browser sends "sid=<token>" back in its Cookie line: build that text and ask Check
    prepare $pBase: Cookie, $pTemp: "sid="
    call String.StrCopy(keep base, keep temp, focus counter, item, admin)
    prepare $pBase: Cookie, $pTemp: Auth.Token
    call String.StrCat(keep base, keep temp, focus counter, item, admin)
    prepare $pBase: Cookie, $temp: 36                   // the text and its length
    call Auth.Check(_, keep base, keep temp, item, admin)
    goto_flag not_carry Failed
    prepare $pBase: "session ok"
    call Say(_, base, item, admin)

    prepare $pBase: Cookie, $temp: 36
    call Auth.Logout(_, keep base, keep temp, item, admin)
    prepare $pBase: Cookie, $temp: 36
    call Auth.Check(_, keep base, keep temp, item, admin)
    goto_flag carry Failed                              // after Logout the session is gone
    prepare $pBase: "logged out"
    call Say(_, base, item, admin)
    exit

    ->Failed
    prepare $pBase: "failed"
    call Say(_, base, item, admin)
}
```

Output: `registered`, `login ok`, `session ok`, `logged out` (the example creates `users.dat` in the current folder).

## Pitfall

The session table lives in memory only. After a restart every cookie is invalid, but the users stay (they are in `users.dat`). Do not keep the cookie text in a register across other calls; copy `Auth.Token` into your answer right after `NewSession`.
