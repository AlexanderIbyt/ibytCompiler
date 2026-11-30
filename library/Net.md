# Net

**Netzwerk: TCP und UDP, Client und Server, IPv4 und IPv6 (nur Linux, über die Systemaufrufe, ohne libc).**

## Einbinden

```
import <Sys.ibyt>
import <Net.ibyt>
```
(Die Reihenfolge ist wichtig: Net ruft Sys auf, deren Module zuerst eingebunden sein müssen.)

Aufruf: `call Net.Methode(...)` (Registerlisten und Wirkung stehen bei den Methoden unten).

## Überblick

```text
Adressen: ein Puffer "Addr" von 32 Byte (sockaddr). Er wird von ParseIP gefüllt und kann direkt in die Aufrufe.
    IPv4: Byte 0-1 = 2, Byte 2-3 = Port (Netzwerk-Reihenfolge), Byte 4-7 = Adresse.
    IPv6: Byte 0-1 = 10, Byte 2-3 = Port, Byte 8-23 = Adresse.
  Die Länge, die der Kernel braucht, liefert AddrLen (16 oder 28).
Namen wie "example.org" löst das Modul Dns auf (Dns.Resolve füllt denselben Addr-Puffer).
Ergebnis: carry = 1 Erfolg, carry = 0: $counter = Fehlernummer (errno, siehe Sys: 111 abgelehnt, 110 Zeit abgelaufen, 11 Zeit beim Lesen abgelaufen, 98 Port belegt, 97 Familie nicht unterstützt).
Zeitgrenze: Timeout (Millisekunden, Vorgabe 10000, 0 = unbegrenzt) gilt für neue Verbindungen, Senden, Empfangen und Verbinden.
Alle Register außer den gelisteten (und rax, rcx, rdx, rsi, rdi, r11) bleiben erhalten.
```

## Methoden

### `Net.ParseIP(_, keep base, keep temp, focus counter, item, admin)`

*asm-Methode*

```text
ParseIP: liest eine IP-Adresse aus dem Text $base ("192.168.0.1", "::1", "2001:db8::ff00:42:8329", "::ffff:1.2.3.4")
und füllt den Addr-Puffer $temp (32 Byte, wird erst gelöscht). Der Port ist 0.
Ergebnis: carry = 1: $counter = 2 (IPv4) oder 10 (IPv6). carry = 0: kein gültiger Text (zum Beispiel ein Hostname), $counter = 0.
```

### `Net.FormatIP(_, keep base, keep temp, focus counter, item, admin)`

*asm-Methode*

```text
FormatIP: schreibt die Adresse im Addr-Puffer $base als Text nach $temp (mindestens 46 Byte, 0-terminiert).
IPv6 wird nach RFC 5952 gekürzt (kleinste Schreibweise: die längste Folge von Nullgruppen wird zu "::").
Ergebnis: carry = 1: $counter = Länge des Textes. carry = 0: unbekannte Familie.
```

### `Net.SetPort(_, keep base, keep value)`

*asm-Methode*

```text
SetPort: schreibt den Port $value (0..65535) in den Addr-Puffer $base.
```

### `Net.GetPort(_, keep base, focus counter)`

*asm-Methode*

```text
GetPort: liest den Port aus dem Addr-Puffer $base. Ergebnis: $counter.
```

### `Net.AddrLen(_, keep base, focus counter)`

*asm-Methode*

```text
AddrLen: Länge der Adresse im Puffer $base, wie der Kernel sie braucht. Ergebnis: $counter = 16 (IPv4) oder 28 (IPv6).
carry = 0: unbekannte Familie, $counter = 0.
```

### `Net.SetTimeout(_, keep base, keep value, focus counter, item)`

*asm-Methode*

```text
SetTimeout: stellt die Zeitgrenze des Sockets $base (fd) auf $value Millisekunden (0 = unbegrenzt).
```

### `Net.TcpConnect(_, keep base, focus counter, item, admin)`

*asm-Methode*

```text
TcpConnect: verbindet sich mit der Adresse im Addr-Puffer $base (Port gesetzt, IPv4 oder IPv6). Ergebnis: $counter = fd.
```

### `Net.TcpListen(_, keep base, focus counter, item, admin)`

*asm-Methode*

```text
TcpListen: legt einen Server-Socket an: Adresse im Addr-Puffer $base (Port gesetzt; "0.0.0.0" oder "::" = alle Netzkarten).
Der Port darf sofort wieder benutzt werden (SO_REUSEADDR). Bei IPv6 nimmt der Socket auch IPv4 an (V6ONLY aus).
Ergebnis: $counter = fd.
```

### `Net.Accept(_, keep base, keep temp, focus counter)`

*asm-Methode*

```text
Accept: wartet auf eine Verbindung am Server-Socket $base. Ergebnis: $counter = fd der neuen Verbindung (mit Zeitgrenze und NODELAY).
$temp = Addr-Puffer (mindestens 28 Byte) für die Adresse des Gegenübers, oder 0.
```

### `Net.Send(_, keep base, keep temp, keep work, focus counter)`

*asm-Methode*

```text
Send: sendet genau $work Byte aus $temp über $base (fd), wiederholt bei Teilsendungen.
Ergebnis: $counter = $work. Fehler: zum Beispiel 32 EPIPE (Gegenüber hat geschlossen), 11 Zeit abgelaufen.
```

### `Net.Recv(_, keep base, keep temp, keep work, focus counter)`

*asm-Methode*

```text
Recv: empfängt höchstens $work Byte von $base (fd) nach $temp. Ergebnis: $counter = empfangene Bytes (0 = Gegenüber hat geschlossen).
Bei Zeitüberschreitung: carry = 0, $counter = 11.
```

### `Net.RecvFull(_, keep base, keep temp, keep work, focus counter)`

*asm-Methode*

```text
RecvFull: empfängt genau $work Byte (wartet auf den Rest), bricht ab, wenn das Gegenüber vorher schließt.
Ergebnis: carry = 1: $counter = $work. carry = 0: $counter = Fehlernummer, oder 0, wenn das Gegenüber zu früh geschlossen hat (die bis dahin empfangenen Daten liegen im Puffer, wie viele, weiß der Aufrufer nicht: dafür Recv benutzen).
```

### `Net.Close(_, keep base, focus counter)`

*asm-Methode*

```text
Close: schließt den Socket $base (fd).
```

### `Net.Shutdown(_, keep base, keep value, focus counter, item)`

*asm-Methode*

```text
Shutdown: beendet das Senden ($value = 1) oder Empfangen (0) oder beides (2) auf dem Socket $base; das Gegenüber sieht "Ende der Daten".
```

### `Net.UdpSocket(_, keep base, focus counter, item, admin)`

*asm-Methode*

```text
UdpSocket: legt einen UDP-Socket an. $base = Familie (2 = IPv4, 10 = IPv6). Ergebnis: $counter = fd (mit Zeitgrenze).
```

### `Net.Bind(_, keep base, keep temp, focus counter)`

*asm-Methode*

```text
Bind: bindet den Socket $base (UDP oder TCP) an die Adresse im Addr-Puffer $temp (Port gesetzt).
```

### `Net.Connect(_, keep base, keep temp, focus counter)`

*asm-Methode*

```text
Connect: verbindet den Socket $base mit der Adresse $temp. Bei UDP legt das nur den Standard-Empfänger fest (danach reichen Send und Recv).
```

### `Net.SendTo(_, keep base, keep temp, keep work, keep value, focus counter)`

*asm-Methode*

```text
SendTo: sendet $work Byte aus $temp über den UDP-Socket $base an die Adresse im Addr-Puffer $value. Ergebnis: $counter = gesendete Bytes.
```

### `Net.RecvFrom(_, keep base, keep temp, keep work, keep value, focus counter)`

*asm-Methode*

```text
RecvFrom: empfängt höchstens $work Byte vom UDP-Socket $base nach $temp; die Adresse des Absenders kommt in den Addr-Puffer $value (mindestens 28 Byte, oder 0).
Ergebnis: $counter = empfangene Bytes.
```

### `Net.Wait(_, keep base, keep value, focus counter, item)`

*asm-Methode*

```text
Wait: wartet bis zu $value Millisekunden, ob am Socket $base etwas zu lesen da ist (neue Verbindung, Daten oder Ende).
carry = 1: ja. carry = 0: nein ($counter = 0: Zeit abgelaufen).
```

## Beispiel

```
import <Basic.ibyt>
import <Sys.ibyt>
import <Net.ibyt>

byte Addr[32]
byte Buf[64]
int64 Sock{ Server, Client, Peer }

Start{
    // 127.0.0.1:5599 als Adresse
    $pBase@Text: "127.0.0.1"
    $pTemp@Address: Addr
    prepare $base@Text, $temp@Address
    call Net.ParseIP(_, keep base, keep temp, focus counter, item, admin)
    goto_flag not_carry Fehler
    $pBase@Address: Addr
    $value@Port: 5599
    prepare $base@Address, $value@Port
    call Net.SetPort(_, keep base, keep value)

    // Server: horcht; Client: verbindet sich (der Kernel nimmt die Verbindung in die Warteschlange)
    $pBase@Address: Addr
    prepare $base@Address
    call Net.TcpListen(_, keep base, focus counter, item, admin)
    goto_flag not_carry Fehler
    Sock.Server: $counter@Fd
    $pBase@Address: Addr
    prepare $base@Address
    call Net.TcpConnect(_, keep base, focus counter, item, admin)
    goto_flag not_carry Fehler
    Sock.Client: $counter@Fd

    $base@Server: Sock.Server
    $temp@Address: 0
    prepare $base@Server, $temp@Address
    call Net.Accept(_, keep base, keep temp, focus counter)
    goto_flag not_carry Fehler
    Sock.Peer: $counter@Fd

    // Client sendet 5 Byte, Server empfängt und gibt sie aus
    $base@Fd: Sock.Client
    $pTemp@Data: "Hallo"
    $work@Count: 5
    prepare $base@Fd, $temp@Data, $work@Count
    call Net.Send(_, keep base, keep temp, keep work, focus counter)
    goto_flag not_carry Fehler

    $base@Fd: Sock.Peer
    $pTemp@Buffer: Buf
    $work@Count: 5
    prepare $base@Fd, $temp@Buffer, $work@Count
    call Net.RecvFull(_, keep base, keep temp, keep work, focus counter)
    goto_flag not_carry Fehler

    $pBase@Text: Buf
    prepare $base@Text
    call Basic.Print(keep base, item, admin)         // Hallo

    $base@Fd: Sock.Peer
    prepare $base@Fd
    call Net.Close(_, keep base, focus counter)
    $base@Fd: Sock.Client
    prepare $base@Fd
    call Net.Close(_, keep base, focus counter)
    $base@Fd: Sock.Server
    prepare $base@Fd
    call Net.Close(_, keep base, focus counter)
    exit

    ->Fehler->
        $pBase@Text: "Netzwerkfehler\n"
        prepare $base@Text
        call Basic.Print(keep base, item, admin)
}
```
