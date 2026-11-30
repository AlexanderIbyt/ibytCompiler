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
             Args.argsPub64.Count = Anzahl (Argument 0 ist der Programmname), höchstens 128; weitere Argumente werden ignoriert
             prepare $base: 1 call Args.Get(_, focus base)     // $base = Zeiger auf Argument 1 (0 = nicht vorhanden)
```

## Methoden

### `Args.Load(_, base, temp, work, index, counter, slot)`

*Methode*

```text
Load: liest die Kommandozeile ein und zerlegt sie. carry = 1: ok.
```

### `Args.Get(_, focus base)`

*Methode*

```text
Get: $base = Index → $base = Zeiger auf das Argument (0, wenn es das Argument nicht gibt).
```

## Beispiel

```
import <Basic.ibyt>
import <Args.ibyt>

Start{
    call Args.Load(_, base, temp, work, index, counter, slot)
    goto_flag not_carry Fehler

    // Argument 1 ausgeben (Argument 0 ist der Programmname)
    $base@Index: 1
    prepare $base@Index
    call Args.Get(_, focus base)
    compare ($base@Argument = 0) goto_true Keins
    prepare $base@Argument
    call Basic.Print(keep base, item, admin)
    exit

    ->Keins->
        $pBase@Text: "kein Argument\n"
        prepare $base@Text
        call Basic.Print(keep base, item, admin)
        exit

    ->Fehler->
}
```
