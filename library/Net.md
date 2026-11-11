# Net

**Netzwerk: TCP und UDP, Client und Server, IPv4 und IPv6 (nur Linux, über die Systemaufrufe, ohne libc).**

## Einbinden

```
import <Net.ibyt>
```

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

### `Net.ParseIP(_, solid base, solid temp, focus counter)`

*asm-Methode*

```text
ParseIP: liest eine IP-Adresse aus dem Text $base ("192.168.0.1", "::1", "2001:db8::ff00:42:8329", "::ffff:1.2.3.4")
und füllt den Addr-Puffer $temp (32 Byte, wird erst gelöscht). Der Port ist 0.
Ergebnis: carry = 1: $counter = 2 (IPv4) oder 10 (IPv6). carry = 0: kein gültiger Text (zum Beispiel ein Hostname), $counter = 0.
```

### `Net.FormatIP(_, solid base, solid temp, focus counter)`

*asm-Methode*

```text
FormatIP: schreibt die Adresse im Addr-Puffer $base als Text nach $temp (mindestens 46 Byte, 0-terminiert).
IPv6 wird nach RFC 5952 gekürzt (kleinste Schreibweise: die längste Folge von Nullgruppen wird zu "::").
Ergebnis: carry = 1: $counter = Länge des Textes. carry = 0: unbekannte Familie.
```

### `Net.SetPort(_, solid base, solid value)`

*asm-Methode*

```text
SetPort: schreibt den Port $value (0..65535) in den Addr-Puffer $base.
```

### `Net.GetPort(_, solid base, focus counter)`

*asm-Methode*

```text
GetPort: liest den Port aus dem Addr-Puffer $base. Ergebnis: $counter.
```

### `Net.AddrLen(_, solid base, focus counter)`

*asm-Methode*

```text
AddrLen: Länge der Adresse im Puffer $base, wie der Kernel sie braucht. Ergebnis: $counter = 16 (IPv4) oder 28 (IPv6).
carry = 0: unbekannte Familie, $counter = 0.
```

### `Net.SetTimeout(_, solid base, solid value, focus counter)`

*asm-Methode*

```text
SetTimeout: stellt die Zeitgrenze des Sockets $base (fd) auf $value Millisekunden (0 = unbegrenzt).
```

### `Net.TcpConnect(_, solid base, focus counter)`

*asm-Methode*

```text
TcpConnect: verbindet sich mit der Adresse im Addr-Puffer $base (Port gesetzt, IPv4 oder IPv6). Ergebnis: $counter = fd.
```

### `Net.TcpListen(_, solid base, focus counter)`

*asm-Methode*

```text
TcpListen: legt einen Server-Socket an: Adresse im Addr-Puffer $base (Port gesetzt; "0.0.0.0" oder "::" = alle Netzkarten).
Der Port darf sofort wieder benutzt werden (SO_REUSEADDR). Bei IPv6 nimmt der Socket auch IPv4 an (V6ONLY aus).
Ergebnis: $counter = fd.
```

### `Net.Accept(_, solid base, solid temp, focus counter)`

*asm-Methode*

```text
Accept: wartet auf eine Verbindung am Server-Socket $base. Ergebnis: $counter = fd der neuen Verbindung (mit Zeitgrenze und NODELAY).
$temp = Addr-Puffer (mindestens 28 Byte) für die Adresse des Gegenübers, oder 0.
```

### `Net.Send(_, solid base, solid temp, solid work, focus counter)`

*asm-Methode*

```text
Send: sendet genau $work Byte aus $temp über $base (fd), wiederholt bei Teilsendungen.
Ergebnis: $counter = $work. Fehler: zum Beispiel 32 EPIPE (Gegenüber hat geschlossen), 11 Zeit abgelaufen.
```

### `Net.Recv(_, solid base, solid temp, solid work, focus counter)`

*asm-Methode*

```text
Recv: empfängt höchstens $work Byte von $base (fd) nach $temp. Ergebnis: $counter = empfangene Bytes (0 = Gegenüber hat geschlossen).
Bei Zeitüberschreitung: carry = 0, $counter = 11.
```

### `Net.RecvFull(_, solid base, solid temp, solid work, focus counter)`

*asm-Methode*

```text
RecvFull: empfängt genau $work Byte (wartet auf den Rest), bricht ab, wenn das Gegenüber vorher schließt.
Ergebnis: carry = 1: $counter = $work. carry = 0: $counter = Fehlernummer, oder 0, wenn das Gegenüber zu früh geschlossen hat (die bis dahin empfangenen Daten liegen im Puffer, wie viele, weiß der Aufrufer nicht: dafür Recv benutzen).
```

### `Net.Close(_, solid base, focus counter)`

*asm-Methode*

```text
Close: schließt den Socket $base (fd).
```

### `Net.Shutdown(_, solid base, solid value, focus counter)`

*asm-Methode*

```text
Shutdown: beendet das Senden ($value = 1) oder Empfangen (0) oder beides (2) auf dem Socket $base; das Gegenüber sieht "Ende der Daten".
```

### `Net.UdpSocket(_, solid base, focus counter)`

*asm-Methode*

```text
UdpSocket: legt einen UDP-Socket an. $base = Familie (2 = IPv4, 10 = IPv6). Ergebnis: $counter = fd (mit Zeitgrenze).
```

### `Net.Bind(_, solid base, solid temp, focus counter)`

*asm-Methode*

```text
Bind: bindet den Socket $base (UDP oder TCP) an die Adresse im Addr-Puffer $temp (Port gesetzt).
```

### `Net.Connect(_, solid base, solid temp, focus counter)`

*asm-Methode*

```text
Connect: verbindet den Socket $base mit der Adresse $temp. Bei UDP legt das nur den Standard-Empfänger fest (danach reichen Send und Recv).
```

### `Net.SendTo(_, solid base, solid temp, solid work, solid value, focus counter)`

*asm-Methode*

```text
SendTo: sendet $work Byte aus $temp über den UDP-Socket $base an die Adresse im Addr-Puffer $value. Ergebnis: $counter = gesendete Bytes.
```

### `Net.RecvFrom(_, solid base, solid temp, solid work, solid value, focus counter)`

*asm-Methode*

```text
RecvFrom: empfängt höchstens $work Byte vom UDP-Socket $base nach $temp; die Adresse des Absenders kommt in den Addr-Puffer $value (mindestens 28 Byte, oder 0).
Ergebnis: $counter = empfangene Bytes.
```

### `Net.Wait(_, solid base, solid value, focus counter)`

*asm-Methode*

```text
Wait: wartet bis zu $value Millisekunden, ob am Socket $base etwas zu lesen da ist (neue Verbindung, Daten oder Ende).
carry = 1: ja. carry = 0: nein ($counter = 0: Zeit abgelaufen).
```

