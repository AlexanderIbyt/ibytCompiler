# Http

**HTTP/1.1 Client und kleiner Server (nur Linux, ohne libc, über Net und Dns).**

## Einbinden

```
import <Http.ibyt>
```

Aufruf: `call Http.Methode(...)` (Registerlisten und Wirkung stehen bei den Methoden unten).

## Überblick

```text
Einbinden: import <Basic.ibyt>, <Sys.ibyt>, <Net.ibyt>, <Dns.ibyt>, <Http.ibyt> (in dieser Reihenfolge).
===== Client =====
Http.Get(_, keep base, keep temp, keep work, focus counter)
Http.Post(_, keep base, keep temp, keep work, focus counter)
  $base = URL (0-terminiert), z. B. "http://example.org:8080/pfad?x=1". Ohne "http://" wird http angenommen.
  $temp = Puffer für die Antwort, $work = seine Größe. Die ganze Antwort (Kopfzeilen und Inhalt) muss hineinpassen (sonst Fehler 1005).
  carry = 1: $counter = Statuscode (200, 404 ...). Der Puffer enthält die Antwort; chunked-Inhalt ist schon zusammengesetzt.
    Http.httpPub64.HeadPtr/HeadLen: Kopfzeilen (erste Zeile = Statuszeile), Http.httpPub64.BodyPtr/BodyLen: der Inhalt, Http.httpPub64.Status: der Statuscode.
    Hinter dem Inhalt steht eine 0, wenn noch Platz im Puffer ist (praktisch für Text).
  carry = 0: $counter = Fehlernummer: Systemfehler (zum Beispiel 111 abgelehnt, 11 Zeit abgelaufen, 104 Verbindung zurückgesetzt) oder
    1001 ungültige URL, 1002 "https" noch nicht unterstützt, 1003 Name nicht gefunden (Http.httpPub64.DnsError = Fehler von Dns.Resolve),
    1004 ungültige Antwort / Verbindung zu früh geschlossen, 1005 Puffer zu klein, 1006 zu viele Weiterleitungen, 1007 kein Kunde da (Server).
Weiterleitungen (301, 302, 303, 307, 308 mit Location) werden verfolgt: Http.httpPub64.Follow (1 = ja, Vorgabe) und Http.httpPub64.MaxRedirects (Vorgabe 5).
  Bei 301/302/303 wird aus einem POST ein GET ohne Inhalt, bei 307/308 bleibt es ein POST. Http.httpPub64.Redirects zählt die gefolgten.
Http.SetBody(_, keep base, keep value, focus counter): Inhalt für Post ($base = Zeiger, $value = Länge; 0/0 = keiner).
Http.SetContentType(_, keep base, focus counter, item, admin): Content-Type für Post und für Respond (0 = Vorgabe: form-urlencoded / text/plain).
Http.AddHeader(_, keep base, focus counter, item, admin): hängt eine Kopfzeile an ("Name: Wert", ohne Zeilenende), geht in jede Anfrage und jede Antwort.
Http.ClearHeaders(_): löscht alle Kopfzeilen von AddHeader.
Http.GetHeader(_, keep base, focus counter, item, admin): sucht eine Kopfzeile der letzten Antwort/Anfrage (Groß/Klein egal, ohne Doppelpunkt).
  carry = 1: $counter = Zeiger auf den Wert, Http.httpPub64.HeaderLen = Länge (der Wert ist NICHT 0-terminiert). carry = 0: nicht da.
Http.ParseUrl(_, keep base, focus counter, item, admin): zerlegt eine URL in Http.UrlHost, Http.httpPub64.UrlPort, Http.UrlPath, Http.httpPub64.UrlTls (carry = 0: 1001).
Die Zeitgrenze gilt je Verbinden/Senden/Empfangen: Net.netPub64.Timeout (Vorgabe 10 s).
===== Server (ein Kunde nach dem anderen) =====
Net.TcpListen legt den Server-Socket an. Dann je Kunde:
Http.Accept(_, keep base, keep temp, keep work, focus counter, item, admin)
  $base = Server-Socket, $temp = Puffer für die Anfrage, $work = Größe. Wartet auf einen Kunden und liest die ganze Anfrage (auch mit Inhalt).
  carry = 1: $counter = Methode (Http.httpPub64.ReqMethod: 1 GET, 2 POST, 3 HEAD, 4 PUT, 5 DELETE, 6 OPTIONS, 7 PATCH, 0 andere).
    Http.httpPub64.PathPtr / PathLen: Pfad mit Abfrage (0-terminiert), Http.httpPub64.BodyPtr / BodyLen: Inhalt, GetHeader liest die Kopfzeilen,
    Http.Peer: Adresse des Kunden (Addr-Puffer, Net.FormatIP).
  carry = 0: $counter = Fehler (11 Zeit abgelaufen, 1004 ungültig, 1005 Anfrage größer als der Puffer). Der Kunde ist dann schon geschlossen.
Http.Respond(_, keep base, keep value, keep work, focus counter, item, admin)
  antwortet mit Status $work, Inhalt $base (Zeiger) der Länge $value, Content-Type aus SetContentType und den Zeilen aus AddHeader;
  schließt danach den Kunden ("Connection: close"). Bei HEAD wird der Inhalt nicht gesendet.
Http.DropClient(keep base, keep counter): schließt den Kunden ohne Antwort.
```

## Methoden

### `Http.ParseUrl(_, keep base, focus counter, item, admin)`

*asm-Methode*

```text
ParseUrl: zerlegt die URL $base in UrlTls, UrlPort, UrlHost (ohne []), UrlHostText (mit []), UrlPath (mit Abfrage, ohne #Teil).
```

### `Http.Get(_, keep base, keep temp, keep work, focus counter)`

*asm-Methode*

```text
Get: ruft die URL $base mit GET ab. $temp = Puffer für die Antwort, $work = seine Größe. Carry = 1: $counter = Statuscode. Carry = 0: $counter = Fehlernummer (siehe Überblick).
```

### `Http.Post(_, keep base, keep temp, keep work, focus counter)`

*asm-Methode*

```text
Post: wie Get, sendet aber den Inhalt aus SetBody mit POST.
```

### `Http.SetBody(_, keep base, keep value, focus counter)`

*asm-Methode*

```text
SetBody: Inhalt für Post. $base = Zeiger, $value = Länge (0/0 = kein Inhalt).
```

### `Http.SetContentType(_, keep base, focus counter, item, admin)`

*asm-Methode*

```text
SetContentType: Content-Type für Post und Respond. $base = 0-terminierter Text, 0 = Vorgabe (form-urlencoded bei Post, text/plain bei Respond).
```

### `Http.AddHeader(_, keep base, focus counter, item, admin)`

*asm-Methode*

```text
AddHeader: hängt die Kopfzeile $base ("Name: Wert", ohne Zeilenende) an. Sie geht in jede Anfrage und jede Antwort, bis ClearHeaders aufgerufen wird.
```

### `Http.ClearHeaders(_)`

*asm-Methode*

```text
ClearHeaders: löscht alle Kopfzeilen von AddHeader.
```

### `Http.GetHeader(_, keep base, focus counter, item, admin)`

*asm-Methode*

```text
GetHeader: sucht in der letzten Antwort/Anfrage die Kopfzeile $base (nur der Name, Groß/Klein egal, ohne Doppelpunkt).
Carry = 1: $counter = Zeiger auf den Wert, Http.httpPub64.HeaderLen = Länge (nicht 0-terminiert). Carry = 0: nicht da.
```

### `Http.DropClient(keep base, keep counter)`

*asm-Methode*

```text
DropClient: schließt den aktuellen Kunden ohne Antwort.
```

### `Http.Accept(_, keep base, keep temp, keep work, focus counter, item, admin)`

*asm-Methode*

```text
Accept: wartet auf einen Kunden am Server-Socket $base und liest die ganze Anfrage nach $temp ($work = Größe des Puffers).
Carry = 1: $counter = Methode (1 GET, 2 POST, 3 HEAD, 4 PUT, 5 DELETE, 6 OPTIONS, 7 PATCH, 0 andere); Pfad und Inhalt stehen in Http.httpPub64.PathPtr/PathLen und BodyPtr/BodyLen.
Carry = 0: $counter = Fehler (11, 1004, 1005); der Kunde ist dann schon geschlossen.
```

### `Http.Respond(_, keep base, keep value, keep work, focus counter, item, admin)`

*asm-Methode*

```text
Respond: antwortet mit Status $work und dem Inhalt ($base = Zeiger, $value = Länge), schließt danach den Kunden. Content-Type aus SetContentType, Kopfzeilen aus AddHeader.
```

## Beispiel

Eine Seite abrufen (getestet gegen einen lokalen Server):

```
import <Basic.ibyt>
import <Sys.ibyt>
import <Net.ibyt>
import <Dns.ibyt>
import <Http.ibyt>

byte Answer[8192]

Start{
    // Eine Seite abrufen; Statuscode in $counter, Inhalt in Http.BodyPtr
    $pBase@Url: "http://127.0.0.1:8080/hallo"
    $pTemp@Buffer: Answer
    $work@Size: 8192
    prepare $base@Url, $temp@Buffer, $work@Size
    call Http.Get(_, keep base, keep temp, keep work, focus counter)
    goto_flag not_carry Fehler

    $base@Text: Http.httpPub64.BodyPtr          // der Inhalt ist 0-terminiert, wenn im Puffer noch Platz war
    prepare $base@Text
    call Basic.Print(keep base, item, admin)
    exit

    ->Fehler->
        $pBase@Text: "Abruf fehlgeschlagen\n"
        prepare $base@Text
        call Basic.Print(keep base, item, admin)
}
```
