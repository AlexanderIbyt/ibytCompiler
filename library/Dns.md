# Dns

**Namen auflösen: "example.org" -> IP-Adresse (nur Linux, ohne libc, über Net).**

## Einbinden

```
import <Sys.ibyt>
import <Net.ibyt>
import <Dns.ibyt>
```
(Die Reihenfolge ist wichtig: Dns ruft Sys und Net auf, deren Module zuerst eingebunden sein müssen.)

Aufruf: `call Dns.Methode(...)` (Registerlisten und Wirkung stehen bei den Methoden unten).

## Überblick

```text
Dns.Resolve(_, keep base, keep temp, keep work, focus counter, item, admin)
  $base = Name (0-terminiert), $temp = Addr-Puffer (32 Byte, siehe Net), $work = gewünschte Familie: 0 = egal, 4 = nur IPv4, 6 = nur IPv6.
  carry = 1: Adresse im Addr-Puffer (Port 0), $counter = Familie (2 oder 10).
  carry = 0: $counter = 1 nicht gefunden, 2 kein Namensserver hat geantwortet (Zeit abgelaufen / nicht erreichbar),
                       3 ungültiger Name, 4 Fehler des Namensservers (SERVFAIL, REFUSED ...).
Reihenfolge: eine IP-Adresse als Text wird nur umgewandelt (kein Netz); dann /etc/hosts; dann die Namensserver aus /etc/resolv.conf
(bis zu 3, ohne Eintrag 127.0.0.1) per UDP, bei abgeschnittener Antwort (TC) per TCP. "localhost" geht auch ohne hosts-Datei.
Bei Familie 0 wird zuerst IPv4 (A) gesucht, dann IPv6 (AAAA), damit ein Rechner ohne IPv6-Anbindung nicht an einer IPv6-Adresse hängen bleibt.
Antworten werden geprüft: Nummer der Anfrage, Frage, und nur Einträge, die zum Namen oder zur CNAME-Kette gehören, zählen.
Namen mit nur einem Teil ("rechner") werden nicht um Suchdomains ergänzt. Hinter dem Namen darf ein Punkt stehen.
Dns.SetFiles(_, keep base, keep temp, item, admin): andere Dateien statt /etc/resolv.conf ($base) und /etc/hosts ($temp), zum Beispiel für Tests (Pfade bis 127 Zeichen).
Dns.SetServer(_, keep base): feste Adresse des Namensservers (Addr-Puffer mit Port, meist 53) statt resolv.conf; $base = 0 hebt das wieder auf.
Dns.dnsPub64.Timeout (ms, Vorgabe 2000) und Dns.dnsPub64.Attempts (Versuche je Server, Vorgabe 2) steuern das Warten.
```

## Methoden

### `Dns.SetFiles(_, keep base, keep temp, item, admin)`

*asm-Methode*

```text
SetFiles: andere Dateien für Namensserver und hosts.
```

### `Dns.SetServer(_, keep base)`

*asm-Methode*

```text
SetServer: fester Namensserver. $base = Addr-Puffer (Familie und Port gesetzt) oder 0.
```

### `Dns.Resolve(_, keep base, keep temp, keep work, focus counter, item, admin)`

*asm-Methode*

```text
Resolve: siehe oben.
```

## Beispiel

```
import <Basic.ibyt>
import <Sys.ibyt>
import <Net.ibyt>
import <Dns.ibyt>

byte Addr[32]
byte Text[48]

Start{
    // "localhost" auflösen (geht auch ohne Netz)
    $pBase@Name: "localhost"
    $pTemp@Address: Addr
    $work@Family: 4                    // nur IPv4
    prepare $base@Name, $temp@Address, $work@Family
    call Dns.Resolve(_, keep base, keep temp, keep work, focus counter, item, admin)
    goto_flag not_carry Fehler

    // Adresse als Text ausgeben
    $pBase@Address: Addr
    $pTemp@Text: Text
    prepare $base@Address, $temp@Text
    call Net.FormatIP(_, keep base, keep temp, focus counter, item, admin)
    $pBase@Text: Text
    prepare $base@Text
    call Basic.Print(keep base, item, admin)           // 127.0.0.1
    exit

    ->Fehler->
        $pBase@Text: "nicht gefunden\n"
        prepare $base@Text
        call Basic.Print(keep base, item, admin)
}
```
