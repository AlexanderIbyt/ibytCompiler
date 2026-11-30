# Timer

**Zeitmessung: CPU-Ticks und Nanosekunden**

## Einbinden

```
import <Timer.ibyt>
```

Aufruf: `call Timer.Methode(...)` (Registerlisten und Wirkung stehen bei den Methoden unten).

## Überblick

```text
Aufgabe:    Ticks liefert den CPU-Takt-Zähler (kein Systemaufruf). Start und Stop messen die Zeit in CPU-Takt-Ticks (TSC, rdtsc; nicht in Nanosekunden - durch die Takt-Frequenz in GHz geteilt ergibt es Nanosekunden):
            Stop schreibt die Dauer seit Start nach Timer.Result.
Benutzung:  call Timer.Start(_)   ...   call Timer.Stop(_)   prepare $base: Timer.Result call Basic.PrintInt(keep base, item, admin)
```

## Methoden

### `Timer.Ticks(_, peta)`

*asm-Methode*

```text
============================================================
 Ticks — CPU-Takt-Zähler (kein Syscall, extrem schnell)
============================================================
```

### `Timer.Start(_)`

*asm-Methode*

```text
============================================================
 Start — Startzeitpunkt merken (Ticks)
============================================================
```

### `Timer.Stop(_)`

*asm-Methode*

```text
============================================================
 Stop — Differenz seit Start() ausgeben (Ticks)
============================================================
```


### `Timer.Nano(_, item, admin)`

*asm-Methode*

```text
Nano: Nanosekunden seit einem festen Zeitpunkt (CLOCK_MONOTONIC, ein Systemaufruf). Ergebnis: _ (rax).
Zeitmessung: zweimal aufrufen und die Differenz bilden. Beispiel:  call Timer.Nano(_, item, admin)  ...  call Timer.Nano(_, item, admin)
```

## Beispiel

```
import <Basic.ibyt>
import <Timer.ibyt>

int64 Zeit{ Start: 0 }

Start{
    // Zwei Zeitpunkte in Nanosekunden, die Differenz ist die Dauer dazwischen
    call Timer.Nano(_, item, admin)
    Zeit.Start: _

    call Timer.Nano(_, item, admin)
    _ -: Zeit.Start
    $base@Nanoseconds: _
    prepare $base@Nanoseconds
    call Basic.PrintInt(keep base, item, admin)
}
```
