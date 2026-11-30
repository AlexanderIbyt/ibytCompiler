# Time

**Unix-Zeit, Datum, Uhrzeit, Wochentag und Formatierung.**

## Einbinden

```
import <Time.ibyt>
```

Aufruf: `call Time.Methode(...)` (Registerlisten und Wirkung stehen bei den Methoden unten).

## Überblick

```text
Ein Datum liegt in einem int16-Feld mit 8 Eintraegen (z. B.  public int16 Datum[8]):
  [0] Jahr   [1] Monat 1..12   [2] Tag 1..31   [3] Stunde   [4] Minute   [5] Sekunde
  [6] Wochentag 0 = Montag .. 6 = Sonntag      [7] Tag im Jahr, 0 = 1. Januar
Gueltig fuer Jahr 1 bis 9999. Sekunden vor 1970 (negative Werte) sind nicht vorgesehen.
```

## Methoden

### `Time.Now(_, item, admin)`

*asm-Methode*

```text
Now: Sekunden seit 1970-01-01 UTC. out: _ = Sekunden.
```

### `Time.NowMs(_, item, admin)`

*asm-Methode*

```text
NowMs: Millisekunden seit 1970-01-01 UTC. out: _ = ms.
```

### `Time.Monotonic(_, item, admin)`

*asm-Methode*

```text
Monotonic: Millisekunden einer Uhr, die nie zurueckspringt (Zeitmessung, Frames). out: _ = ms seit einem festen Punkt.
```

### `Time.SleepMs(_, keep value, item, admin)`

*asm-Methode*

```text
SleepMs: wartet $value Millisekunden.
```

### `Time.ToDate(_, keep base, keep value)`

*asm-Methode*

```text
ToDate: zerlegt Unix-Sekunden. in: $value = Sekunden, $pBase = int16-Feld[8]. Fuellt alle 8 Eintraege.
```

### `Time.FromDate(_, keep base)`

*asm-Methode*

```text
FromDate: Gegenstueck zu ToDate. in: $pBase = int16-Feld[8] (Jahr, Monat, Tag, Stunde, Minute, Sekunde). out: _ = Unix-Sekunden.
```

### `Time.IsLeap(_, keep work)`

*asm-Methode*

```text
IsLeap: Carry = $work (Jahr) ist ein Schaltjahr.
```

### `Time.DaysInMonth(_, keep work, keep index)`

*asm-Methode*

```text
DaysInMonth: in: $work = Jahr, $index = Monat 1..12. out: _ = Anzahl Tage (0 bei ungueltigem Monat).
```

### `Time.DayName(_, keep work)`

*asm-Methode*

```text
DayName: in: $work = Wochentag 0 (Montag) .. 6. out: _ = Zeiger auf den Namen (0-terminiert, "?" bei ungueltig).
```

### `Time.DayNameShort(_, keep work)`

*asm-Methode*

```text
DayNameShort: wie DayName, zweistellig (Mo, Di, ...).
```

### `Time.MonthName(_, keep work)`

*asm-Methode*

```text
MonthName: in: $work = Monat 1..12. out: _ = Zeiger auf den Namen ("?" bei ungueltig).
```

### `Time.MonthNameShort(_, keep work)`

*asm-Methode*

```text
MonthNameShort: wie MonthName, dreistellig (Jan, Feb, Mär, ...).
```

### `Time.Format(_, keep base, keep temp, keep work, admin)`

*asm-Methode*

```text
Format: schreibt ein Datum als Text. in: $pBase = Zielpuffer (mind. 20 Byte), $pTemp = int16-Feld[8], $work = Time.Fmt.xxx.
out: _ = Laenge ohne die abschliessende 0. Bei ungueltigem Format: leerer Text.
```

### `Time.FormatDuration(_, keep base, keep value, item, admin)`

*asm-Methode*

```text
FormatDuration: Dauer als H:MM:SS (Stunden ohne Obergrenze). in: $pBase = Zielpuffer (mind. 28 Byte), $value = Sekunden.
out: _ = Laenge ohne die abschliessende 0.
```

## Beispiel

```
import <Basic.ibyt>
import <Time.ibyt>

public int16 Date[8]

Start{
    // 2000-03-01 00:00:00 UTC = 951868800 Sekunden
    $pBase@Fields: Date
    $value@Seconds: 951868800
    prepare $base@Fields, $value@Seconds
    call Time.ToDate(_, keep base, keep value)

    $base@Number: Date[0]              // Jahr
    prepare $base@Number
    call Basic.PrintInt(keep base, item, admin)         // 2000

    $work@Year: 2000
    prepare $work@Year
    call Time.IsLeap(_, keep work)
    goto_flag not_carry KeinSchaltjahr
    $pBase@Text: " Schaltjahr\n"
    prepare $base@Text
    call Basic.Print(keep base, item, admin)

    ->KeinSchaltjahr->
}
```
