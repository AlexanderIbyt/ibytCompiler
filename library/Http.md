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
Http.Get(_, solid base, solid temp, solid work, focus counter)
Http.Post(_, solid base, solid temp, solid work, focus counter)
  $base = URL (0-terminiert), z. B. "http://example.org:8080/pfad?x=1". Ohne "http://" wird http angenommen.
  $temp = Puffer für die Antwort, $work = seine Größe. Die ganze Antwort (Kopfzeilen und Inhalt) muss hineinpassen (sonst Fehler 1005).
  carry = 1: $counter = Statuscode (200, 404 ...). Der Puffer enthält die Antwort; chunked-Inhalt ist schon zusammengesetzt.
    Http.HeadPtr/HeadLen: Kopfzeilen (erste Zeile = Statuszeile), Http.BodyPtr/BodyLen: der Inhalt, Http.Status: der Statuscode.
    Hinter dem Inhalt steht eine 0, wenn noch Platz im Puffer ist (praktisch für Text).
  carry = 0: $counter = Fehlernummer: Systemfehler (zum Beispiel 111 abgelehnt, 11 Zeit abgelaufen, 104 Verbindung zurückgesetzt) oder
    1001 ungültige URL, 1002 "https" noch nicht unterstützt, 1003 Name nicht gefunden (Http.DnsError = Fehler von Dns.Resolve),
    1004 ungültige Antwort / Verbindung zu früh geschlossen, 1005 Puffer zu klein, 1006 zu viele Weiterleitungen, 1007 kein Kunde da (Server).
Weiterleitungen (301, 302, 303, 307, 308 mit Location) werden verfolgt: Http.Follow (1 = ja, Vorgabe) und Http.MaxRedirects (Vorgabe 5).
  Bei 301/302/303 wird aus einem POST ein GET ohne Inhalt, bei 307/308 bleibt es ein POST. Http.Redirects zählt die gefolgten.
Http.SetBody(_, solid base, solid value, focus counter): Inhalt für Post ($base = Zeiger, $value = Länge; 0/0 = keiner).
Http.SetContentType(_, solid base, focus counter): Content-Type für Post und für Respond (0 = Vorgabe: form-urlencoded / text/plain).
Http.AddHeader(_, solid base, focus counter): hängt eine Kopfzeile an ("Name: Wert", ohne Zeilenende), geht in jede Anfrage und jede Antwort.
Http.ClearHeaders(_): löscht alle Kopfzeilen von AddHeader.
Http.GetHeader(_, solid base, focus counter): sucht eine Kopfzeile der letzten Antwort/Anfrage (Groß/Klein egal, ohne Doppelpunkt).
  carry = 1: $counter = Zeiger auf den Wert, Http.HeaderLen = Länge (der Wert ist NICHT 0-terminiert). carry = 0: nicht da.
Http.ParseUrl(_, solid base, focus counter): zerlegt eine URL in Http.UrlHost, Http.UrlPort, Http.UrlPath, Http.UrlTls (carry = 0: 1001).
Die Zeitgrenze gilt je Verbinden/Senden/Empfangen: Net.Timeout (Vorgabe 10 s).
===== Server (ein Kunde nach dem anderen) =====
Net.TcpListen legt den Server-Socket an. Dann je Kunde:
Http.Accept(_, solid base, solid temp, solid work, focus counter)
  $base = Server-Socket, $temp = Puffer für die Anfrage, $work = Größe. Wartet auf einen Kunden und liest die ganze Anfrage (auch mit Inhalt).
  carry = 1: $counter = Methode (Http.ReqMethod: 1 GET, 2 POST, 3 HEAD, 4 PUT, 5 DELETE, 6 OPTIONS, 7 PATCH, 0 andere).
    Http.PathPtr / PathLen: Pfad mit Abfrage (0-terminiert), Http.BodyPtr / BodyLen: Inhalt, GetHeader liest die Kopfzeilen,
    Http.Peer: Adresse des Kunden (Addr-Puffer, Net.FormatIP).
  carry = 0: $counter = Fehler (11 Zeit abgelaufen, 1004 ungültig, 1005 Anfrage größer als der Puffer). Der Kunde ist dann schon geschlossen.
Http.Respond(_, solid base, solid value, solid work, focus counter)
  antwortet mit Status $work, Inhalt $base (Zeiger) der Länge $value, Content-Type aus SetContentType und den Zeilen aus AddHeader;
  schließt danach den Kunden ("Connection: close"). Bei HEAD wird der Inhalt nicht gesendet.
Http.DropClient(_): schließt den Kunden ohne Antwort.
```

## Methoden

### `Http.ParseUrl(_, solid base, focus counter)`

*asm-Methode*

```text
ParseUrl: zerlegt die URL $base in UrlTls, UrlPort, UrlHost (ohne []), UrlHostText (mit []), UrlPath (mit Abfrage, ohne #Teil).
```

### `Http.Get(_, solid base, solid temp, solid work, focus counter)`

*asm-Methode*

*(kein Kommentar im Quelltext)*

### `Http.Post(_, solid base, solid temp, solid work, focus counter)`

*asm-Methode*

*(kein Kommentar im Quelltext)*

### `Http.SetBody(_, solid base, solid value, focus counter)`

*asm-Methode*

*(kein Kommentar im Quelltext)*

### `Http.SetContentType(_, solid base, focus counter)`

*asm-Methode*

*(kein Kommentar im Quelltext)*

### `Http.AddHeader(_, solid base, focus counter)`

*asm-Methode*

*(kein Kommentar im Quelltext)*

### `Http.ClearHeaders`

*asm-Methode*

*(kein Kommentar im Quelltext)*

### `Http.GetHeader(_, solid base, focus counter)`

*asm-Methode*

*(kein Kommentar im Quelltext)*

### `Http.DropClient`

*asm-Methode*

*(kein Kommentar im Quelltext)*

### `Http.Accept(_, solid base, solid temp, solid work, focus counter)`

*asm-Methode*

*(kein Kommentar im Quelltext)*

### `Http.Respond(_, solid base, solid value, solid work, focus counter)`

*asm-Methode*

*(kein Kommentar im Quelltext)*

