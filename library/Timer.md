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
Benutzung:  call Timer.Start()   ...   call Timer.Stop()   prepare $base: Timer.Result call Basic.PrintInt()
```

## Methoden

### `Timer.Ticks`

*asm-Methode*

```text
============================================================
 Ticks — CPU-Takt-Zähler (kein Syscall, extrem schnell)
============================================================
```

### `Timer.Start`

*asm-Methode*

```text
============================================================
 Start — Startzeitpunkt merken (Ticks)
============================================================
```

### `Timer.Stop`

*asm-Methode*

```text
============================================================
 Stop — Differenz seit Start() ausgeben (Ticks)
============================================================
```


### `Timer.Nano(_)`

*asm-Methode*

```text
Nano: Nanosekunden seit einem festen Zeitpunkt (CLOCK_MONOTONIC, ein Systemaufruf). Ergebnis: _ (rax).
Zeitmessung: zweimal aufrufen und die Differenz bilden. Beispiel:  call Timer.Nano(_)  ...  call Timer.Nano(_)
```
