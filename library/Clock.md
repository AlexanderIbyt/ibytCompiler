# Clock

**Zeit, Lautsprecher und Zufall für BareMetal-Spiele (nur mit ibyt_bare und ibyt_app).**

## Einbinden

```
import <Clock.ibyt>
```

## Überblick

```text
Zeit:     Der PIT-Zaehler (Kanal 0, 1,193182 MHz) laeuft mit 65536 Takten je Umlauf. Ms liest ihn und summiert die Differenz zum
          letzten Lesen. Ms muss mindestens alle 50 ms aufgerufen werden (in jeder Spielschleife).
Ton:      PC-Lautsprecher (PIT-Kanal 2, Port 0x61). Tone legt einen Ton in eine Warteschlange (15 Plaetze), Pump spielt sie ab.
          Ohne Lautsprecher (manche Laptops) bleibt es still, das Spiel laeuft weiter.
Zufall:   xorshift, Startwert aus dem TSC.
```

## Methoden

```text
call Clock.Init(_)                         Zeit auf 0, Zufall mischen, Lautsprecher aus. Einmal am Anfang.
call Clock.Ms(_)                          _ = Millisekunden seit Init.
call Clock.Rand(keep base, focus counter) $base = n  →  $counter = Zahl 0 .. n-1 (n = 0 liefert 0).
call Clock.Tone(keep base, keep work)   $base = Frequenz in Hz (0 = Pause), $work = Dauer in ms. Voll → Ton wird verworfen.
call Clock.Pump(keep base)                         Jede Runde aufrufen: beendet abgelaufene Toene, startet den naechsten.
call Clock.Silence(_)                      Lautsprecher aus, Warteschlange leeren. Vor dem Beenden aufrufen.
```

## Beispiel

```
ibyt_bare
import <BasicBare.ibyt>
import <Clock.ibyt>

Start{
    call Clock.Init(_)

    ->Loop->
        call Clock.Pump(keep base)
        call Clock.Ms(_)
        // ... Spiel ...
        $base@Limit: 7
        prepare $base@Limit
        call Clock.Rand(keep base, focus counter)   // $counter = 0..6
        goto Loop↑
}
```

Beispiel in der Praxis: `apps_bare/tetris`.

## Stolperstein

Ein Textzeiger (`$pBase: "SCORE "`) ging im Tetris verloren, sobald dazwischen Code mit `$base` lief (Zeichenmethoden ueberschreiben Register).
Zeiger deshalb erst unmittelbar vor dem Aufruf setzen, der ihn braucht, und nicht ueber andere Aufrufe hinweg halten.
