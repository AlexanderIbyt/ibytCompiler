# Sys

**dünne Schicht über den Linux-Systemaufrufen (nur Linux, nicht für ibyt_bare).**

## Einbinden

```
import <Sys.ibyt>
```

Aufruf: `call Sys.Methode(...)` (Registerlisten und Wirkung stehen bei den Methoden unten).

## Überblick

```text
Konventionen:
  - Die Werte für den Systemaufruf kommen über prepare, in der Reihenfolge der Zeile vor der Methode:
    fd bzw. Pfad nach rdi, Puffer nach rsi, Anzahl nach rdx. Beispiel: prepare $work, $base, $temp  call Sys.Read(_, focus counter)
    (Open ist die Ausnahme: der Pfad steht in $base, prepare gibt Flags und Rechte.)
  - Ergebnis in $counter. carry = 1: Erfolg, $counter = Ergebnis (fd, Byteanzahl, Position).
                          carry = 0: Fehler,  $counter = Fehlernummer (errno, positiv, z. B. 2 = ENOENT, 13 = EACCES).
  - rax wird durch den Systemaufruf verändert und steht deshalb als `_` in der Liste.
    Scratch: rcx, rdx, rsi, rdi, r11. Alle anderen Register bleiben unberührt (Linux erhält sie bei einem Systemaufruf).
```

## Methoden

### `Sys.Open(_, focus counter)`

*asm-Methode*  ·  Vorbereitung: `prepare rsi, rdx, rdi`

```text
Open: öffnet eine Datei oder ein Verzeichnis.
rdi = Pfad (0-terminiert), prepare rsi = Flags (O_*), rdx = Zugriffsrechte (nur mit O_CREAT, z. B. 420 = 0644)
Ergebnis: $counter = fd
```

### `Sys.Close(_, focus counter)`

*asm-Methode*  ·  Vorbereitung: `prepare rdi`

```text
Close: schließt die Datei rdi (fd). Ergebnis: carry.
```

### `Sys.Umount(_, focus counter)`

*asm-Methode*  ·  Vorbereitung: `prepare rsi, rdi`

```text
Umount: hängt das Dateisystem am Pfad rdi aus (umount2). prepare rsi = Flags (0 = normal).
Ergebnis: carry = 1 ok, carry = 0: $counter = Fehlernummer (16 = EBUSY: wird noch benutzt, 22 = nicht eingehängt).
```

### `Sys.Read(_, focus counter)`

*asm-Methode*  ·  Vorbereitung: `prepare rdx, rdi, rsi`

```text
Read: liest höchstens rdx Byte aus der Datei rdi (fd) in den Puffer rsi
prepare rdx = Anzahl. Ergebnis: $counter = gelesene Bytes (0 = Dateiende).
```

### `Sys.Read_Inline(_, focus counter)`

*asm-Codeblock*  ·  Vorbereitung: `prepare rdx, rdi, rsi`

```text
Siehe oben
```

### `Sys.Write(_, focus counter)`

*asm-Methode*  ·  Vorbereitung: `prepare rdx, rdi, rsi`

```text
Write: schreibt rdx Byte aus dem Puffer rsi in die Datei rdi (fd).
prepare rdx = Anzahl. Ergebnis: $counter = geschriebene Bytes (kann kleiner sein als rdx).
```

### `Sys.Seek(_, focus counter)`

*asm-Methode*  ·  Vorbereitung: `prepare rsi, rdx, rdi`

```text
Seek: setzt die Position der Datei rdi (fd). prepare rsi = Offset, rdx = SEEK_SET/SEEK_CUR/SEEK_END.
Ergebnis: $counter = neue Position (bei SEEK_END mit Offset 0: die Dateigröße).
```

### `Sys.Ioctl(_, focus counter)`

*asm-Methode*  ·  Vorbereitung: `prepare rsi, rdi, rdx`

```text
Ioctl: prepare rsi = Anforderung, rdx = Zeiger auf das Argument. $base = fd.
```

### `Sys.Fsync(_, focus counter)`

*asm-Methode*  ·  Vorbereitung: `prepare rdi`

```text
Fsync: erzwingt das Schreiben der Datei rdi (fd) auf den Datenträger.
```

### `Sys.GetEuid(_, focus counter)`

*asm-Methode*

```text
GetEuid: wirksame Benutzernummer des Programms. 0 = root. Ergebnis: $counter.
```

### `Sys.Access(_, focus counter)`

*asm-Methode*  ·  Vorbereitung: `prepare rsi, rdi`

```text
Access: prüft, ob der Pfad rdi erreichbar ist. prepare rsi = Modus (0 = existiert, 4 = lesbar, 2 = schreibbar, 1 = ausführbar).
Ergebnis: carry = 1 ja, carry = 0: $counter = Fehlernummer (2 = ENOENT: gibt es nicht, 13 = EACCES).
```

### `Sys.Stat(_, focus counter)`

*asm-Methode*  ·  Vorbereitung: `prepare rdi, rsi`

```text
Stat: liest die Eigenschaften der Datei rdi in den Puffer rsi (mindestens 144 Byte, struct stat).
st_mode steht bei Byte 24 (4 Byte, Typ = Bits 12 bis 15: 4 = Verzeichnis, 8 = Datei), st_size bei Byte 48 (8 Byte). Ergebnis: carry.
```

### `Sys.Unlink(_, focus counter)`

*asm-Methode*  ·  Vorbereitung: `prepare rdi`

```text
Unlink: löscht die Datei rdi (keine Verzeichnisse). Ergebnis: carry, bei Fehler $counter = Fehlernummer (2 = gibt es nicht, 21 = ist ein Verzeichnis).
```

### `Sys.Rmdir(_, focus counter)`

*asm-Methode*  ·  Vorbereitung: `prepare rdi`

```text
Rmdir: löscht das leere Verzeichnis rdi. Ergebnis: carry, bei Fehler $counter = Fehlernummer (39 = nicht leer, 20 = kein Verzeichnis).
```

### `Sys.Mkdir(_, focus counter)`

*asm-Methode*  ·  Vorbereitung: `prepare rsi, rdi`

```text
Mkdir: legt das Verzeichnis rdi an. prepare rsi = Zugriffsrechte (493 = 0755). Ergebnis: carry, bei Fehler $counter = Fehlernummer (17 = gibt es schon).
```

### `Sys.Rename(_, focus counter)`

*asm-Methode*  ·  Vorbereitung: `prepare rdi, rsi`

```text
Rename: benennt rdi in $temp um (oder verschiebt, im selben Dateisystem). Gibt es rsi schon als Datei, wird sie ersetzt.
Ergebnis: carry, bei Fehler $counter = Fehlernummer (18 = anderes Dateisystem).
```

### `Sys.GetDents(_, focus counter)`

*asm-Methode*  ·  Vorbereitung: `prepare rdx, rdi, rsi`

```text
GetDents: liest Verzeichniseinträge (linux_dirent64) der Datei rdi (fd) in den Puffer rsi.
prepare rdx = Puffergröße. Ergebnis: $counter = Bytes im Puffer (0 = keine weiteren Einträge).
Eintrag: d_ino 8 Byte, d_off 8 Byte, d_reclen 2 Byte (ab Offset 16), d_type 1 Byte, danach der Name (0-terminiert, ab Offset 19).
```

### `Sys.Socket(_, focus counter)`

*asm-Methode*  ·  Vorbereitung: `prepare rdi, rsi, rdx`

```text
Socket: legt einen Socket an. prepare rdi = Familie (2 = IPv4, 10 = IPv6), rsi = Art (1 = TCP, 2 = UDP), rdx = Protokoll (0).
Ergebnis: $counter = fd
```

### `Sys.Connect(_, focus counter)`

*asm-Methode*  ·  Vorbereitung: `prepare rdx, rdi, rsi`

```text
Connect: verbindet den Socket rdi mit der Adresse rsi (sockaddr). prepare rdx = Länge der Adresse (16 oder 28).
```

### `Sys.Bind(_, focus counter)`

*asm-Methode*  ·  Vorbereitung: `prepare rdx, rdi, rsi`

```text
Bind: bindet den Socket rdi an die Adresse rsi. prepare rdx = Länge der Adresse.
```

### `Sys.Listen(_, focus counter)`

*asm-Methode*  ·  Vorbereitung: `prepare rsi, rdi`

```text
Listen: der Socket rdi nimmt Verbindungen an. prepare rsi = Warteschlange (zum Beispiel 128).
```

### `Sys.Accept(_, focus counter, item)`

*asm-Methode*  ·  Vorbereitung: `prepare rdi, rsi`

```text
Accept: wartet auf eine Verbindung am Listen-Socket rdi. Ergebnis: $counter = neuer fd.
rsi = Puffer (mindestens 28 Byte) für die Adresse des Gegenübers, oder 0. Die Verbindung wird mit SOCK_CLOEXEC angelegt.
```

### `Sys.Send(_, focus counter)`

*asm-Methode*  ·  Vorbereitung: `prepare rdx, rdi, rsi`

```text
Send: sendet rdx Byte aus dem Puffer rsi über den Socket rdi (kein SIGPIPE: bei geschlossenem Gegenüber kommt EPIPE).
prepare rdx = Anzahl. Ergebnis: $counter = gesendete Bytes (kann kleiner sein).
```

### `Sys.Recv(_, focus counter)`

*asm-Methode*  ·  Vorbereitung: `prepare rdx, rdi, rsi`

```text
Recv: empfängt höchstens rdx Byte vom Socket rdi in den Puffer rsi.
prepare rdx = Anzahl. Ergebnis: $counter = empfangene Bytes (0 = Gegenüber hat geschlossen).
```

### `Sys.SendTo(_, keep value, focus counter)`

*asm-Methode*  ·  Vorbereitung: `prepare rdx, rdi, rsi`

```text
SendTo: sendet rdx Byte aus rsi über den (UDP-)Socket rdi an die Adresse, auf die $value zeigt.
prepare rdx = Anzahl. Die Länge der Adresse folgt aus der Familie (2 = 16 Byte, 10 = 28 Byte).
```

### `Sys.RecvFrom(_, keep value, focus counter)`

*asm-Methode*  ·  Vorbereitung: `prepare rdx, rdi, rsi`

```text
RecvFrom: empfängt höchstens rdx Byte vom (UDP-)Socket rdi in rsi; die Absenderadresse kommt nach $value (mindestens 28 Byte, oder 0).
prepare rdx = Anzahl. Ergebnis: $counter = empfangene Bytes.
```

### `Sys.SetSockOpt(_, keep base, focus counter, item)`

*asm-Methode*  ·  Vorbereitung: `prepare rsi, rdx, rdi`

```text
SetSockOpt: setzt eine Option am Socket rdi. base zeigt auf den Wert (4 Byte; bei Option 20/21 SO_RCVTIMEO/SO_SNDTIMEO 16 Byte timeval).
prepare rsi = Ebene (1 = SOL_SOCKET, 6 = TCP, 41 = IPv6), rdx = Option (2 SO_REUSEADDR, 20 SO_RCVTIMEO, 21 SO_SNDTIMEO, TCP 1 = TCP_NODELAY, IPv6 26 = V6ONLY).
```

### `Sys.GetSockName(_, focus counter)`

*asm-Methode*  ·  Vorbereitung: `prepare rdi, rsi`

```text
GetSockName: schreibt die eigene Adresse des Sockets rdi nach rsi (mindestens 28 Byte). Ergebnis: $counter = Länge der Adresse.
```

### `Sys.Shutdown(_, focus counter)`

*asm-Methode*  ·  Vorbereitung: `prepare rsi, rdi`

```text
Shutdown: schließt eine Richtung des Sockets rdi. prepare rsi = 0 lesen, 1 schreiben, 2 beides.
```

### `Sys.Poll(_, focus counter)`

*asm-Methode*  ·  Vorbereitung: `prepare rsi, rdx, rdi`

```text
Poll: wartet auf Ereignisse. rdi zeigt auf ein Feld von pollfd (je 8 Byte: fd int32, events int16, revents int16).
prepare rsi = Anzahl der Einträge, rdx = Wartezeit in Millisekunden (-1 = ewig). Ergebnis: $counter = Anzahl der Einträge mit Ereignis (0 = Zeit abgelaufen).
```

### `Sys.Exit(keep base, admin)`

*asm-Methode*

```text
Exit: beendet das Programm mit dem Rückgabewert $base (0 = ok). Das ibyt-Wort `exit` liefert immer 0.
```

### `Sys.ReadFile(_, base, temp, work, focus counter)`

*Methode*

```text
ReadFile: liest eine ganze, kleine Datei.
$base = Pfad, $temp = Puffer, $work = Puffergröße (mindestens 2; das Ende bekommt eine 0, es werden höchstens work - 1 Byte gelesen).
Ergebnis: carry = 1: $counter = gelesene Bytes, Puffer 0-terminiert.  carry = 0: $counter = errno.
```

### `Sys.ReadFull(_, base, temp, work, index, focus counter)`

*Methode*

```text
ReadFull: liest bis zu $work Byte aus $base (fd) in den Puffer $temp; wiederholt, bis alles da ist oder die Datei endet.
Ergebnis: carry = 1: $counter = gelesene Bytes (kleiner als $work nur am Dateiende).  carry = 0: $counter = errno.
```

### `Sys.ReadFull_Inline(_, base, temp, work, index, counter)`

*Codeblock*

```text
ReadFull_Inline: wie ReadFull (liest genau $work Byte aus $base nach $temp, wiederholt bei Teillesungen), aber als Inline-Block ohne call/ret.
Carry = 1: $counter = Anzahl. Carry = 0: Fehler oder Ende der Datei zu früh.
```

### `Sys.WriteFull(_, base, temp, work, index, counter)`

*Methode*

```text
WriteFull: schreibt genau $work Byte aus dem Puffer $temp in $base (fd).
Ergebnis: carry = 1: $counter = $work.  carry = 0: $counter = errno (5 = EIO, wenn der Datenträger nichts mehr annimmt).
```

## Beispiel

```
import <Sys.ibyt>

Start{
    // 6 Byte auf die Standardausgabe (fd 1) schreiben: rdx = Anzahl, rdi = fd, rsi = Puffer
    $pBase@Text: "Hallo\n"
    $work@Count: 6
    prepare $work@Count, 1, $pBase@Text
    call Sys.Write(_, focus counter)
    goto_flag not_carry Fehler
    exit

    ->Fehler->
        // $counter = Fehlernummer (errno)
}
```
