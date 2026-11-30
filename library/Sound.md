# Sound

**einfache Töne und Melodien (Linux, über den Player aplay)**

## Einbinden

```
import <Sound.ibyt>
```

Aufruf: `call Sound.Methode(...)` (Registerlisten und Wirkung stehen bei den Methoden unten).

## Überblick

```text
Aufgabe:    Rechteckton und Melodien auf der Soundkarte, 8000 Hz, 8 Bit, mono. Der Ton geht über eine Pipe an den
            Player-Prozess aplay, den die Methode Start startet.
Benutzung:  call Sound.Start(_, item, admin)   ...   call Sound.Beep(_, keep base, keep temp, item, admin) oder call Sound.Play(keep base, keep _, item, admin)   ...   call Sound.Stop(_, item, admin)
            Play spielt Paare (Ton, Länge) ab, Tempo steht in Sound.soundPub32.Tempo. Näheres bei den Methoden unten.
Hinweise:   Ob aplay vorhanden ist, merkt man erst beim Hören (Start meldet nur, ob der Prozess lief).
```

## Methoden

### `Sound.Start(_, item, admin)`

*asm-Methode*

```text
Startet den Player. Carry = Prozess gestartet (ob aplay existiert, merkt man erst beim Hoeren).
```

### `Sound.Beep(_, keep base, keep temp, item, admin)`

*asm-Methode*

```text
Rechteckton. in: $base = Frequenz in Hz (0 = Pause), $temp = Dauer in ms (max. 1000).
Kehrt sofort zurueck, der Ton laeuft im Player weiter.
```

### `Sound.Stop(_, item, admin)`

*asm-Methode*

```text
Beendet den Player und wartet, bis alles gespielt ist.
```

### `Sound.Play(keep base, keep _, item, admin)`

*asm-Methode*

```text
Spielt eine Melodie. in: $pBase = Zeiger auf Paare (Tone, Length), je 1 Byte.
Die Melodie endet bei Length.End (0); Length.Repeat (1) springt an den Anfang zurueck.
Tempo steht in Sound.soundPub32.Tempo (Viertelnoten pro Minute). Sound.Halt ungleich 0 beendet Play nach der laufenden Note.
Jede Note klingt zu 15/16, das letzte 1/16 ist Stille, damit gleiche Toene hintereinander getrennt klingen.
Play kehrt erst zurueck, wenn alles in die Pipe geschrieben ist (die Pipe fasst etwa 8 Sekunden). Fuer Hintergrundmusik
in einem eigenen Thread als core-Methode aufrufen. Alle Register bleiben erhalten.
```

## Beispiel

```
import <Sys.ibyt>
import <Time.ibyt>
import <Sound.ibyt>

Start{
    call Sound.Start(_, item, admin)
    goto_flag not_carry Fertig

    // 440 Hz für 500 ms (kehrt sofort zurück, der Ton läuft im Player weiter)
    $base@Hz: 440
    $temp@Ms: 500
    prepare $base@Hz, $temp@Ms
    call Sound.Beep(_, keep base, keep temp, item, admin)

    $value@Milliseconds: 600
    prepare $value@Milliseconds
    call Time.SleepMs(_, keep value, item, admin)
    call Sound.Stop(_, item, admin)

    ->Fertig->
}
```
