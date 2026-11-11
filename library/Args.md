# Args

**Kommandozeile lesen.**

## Einbinden

```
import <Args.ibyt>
```

Aufruf: `call Args.Methode(...)` (Registerlisten und Wirkung stehen bei den Methoden unten).

## Überblick

```text
Benutzung:   call Args.Load(_, base, temp, work, index, counter, slot)  goto_flag not_carry Fehler
             Args.Count = Anzahl (Argument 0 ist der Programmname), höchstens 128; weitere Argumente werden ignoriert
             prepare $base: 1 call Args.Get(_, base)     // $base = Zeiger auf Argument 1 (0 = nicht vorhanden)
```

## Methoden

### `Args.Load(_, base, temp, work, index, counter, slot)`

*Methode*

```text
Load: liest die Kommandozeile ein und zerlegt sie. carry = 1: ok.
```

### `Args.Get(_, base)`

*Methode*

```text
Get: $base = Index → $base = Zeiger auf das Argument (0, wenn es das Argument nicht gibt).
```

