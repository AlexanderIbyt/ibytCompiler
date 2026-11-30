# Float

**Gleitkommazahlen: Text prüfen, normalisieren und von/nach float32 wandeln**

## Einbinden

```
import <Float.ibyt>
```

Aufruf: `call Float.Methode(...)` (Registerlisten und Wirkung stehen bei den Methoden unten).

## Überblick

```text
Aufgabe:    Normalize prüft einen Zahlentext und hängt ".0" an, wenn kein Punkt dabei ist.
            FromText liest einen Zahlentext als float32, ToText schreibt einen float32 mit fester Stellenzahl.
```

## Methoden

### `Float.Normalize(keep base, item, admin)`

*asm-Methode*

```text
Float.Normalize: prüft einen Zahlentext und hängt ".0" an, wenn kein Punkt dabei ist. $base = 0-terminierter Text (nach der 0 müssen 2 Bytes frei sein).
Carry = 1: gültig. Carry = 0: ungültig, Text unverändert. $base bleibt erhalten.
```

### `Float.FromText(_, keep base, focus counter, item, admin)`

*asm-Methode* · Vorbereitung: `prepare $base@Text`

```text
$base = 0-terminierter Text: optional "-", Ziffern, ein "." oder ",", Ziffern. Kein Exponent, keine Leerzeichen.
Höchstens 18 Ziffern werden benutzt (weitere Nachkommastellen werden ignoriert).
Carry = 1: $counter = die float32-Bits (untere 32 Bit). Carry = 0: keine Zahl oder zu groß.
```

### `Float.ToText(_, keep base, keep temp, keep work, focus counter, item, admin)`

*asm-Methode* · Vorbereitung: `prepare $base@Bits, $temp@Dest, $work@Decimals`

```text
Schreibt einen float32 mit fester Stellenzahl (gerundet, mit Punkt) nach $temp (mindestens 32 Byte). $base = float32-Bits,
$work = Nachkommastellen 0..9. Carry = 1: $counter = Länge. Carry = 0: NaN, unendlich, zu groß oder mehr als 9 Stellen.
Größter Wert: etwa 9e18 geteilt durch 10 hoch Stellenzahl.
```

Ein float32 hat nur etwa sieben gültige Ziffern: 16777217 wird zu 16777216, und 4.85 wird mit einer Stelle als 4.8 ausgegeben,
weil 4.85 binär etwas darunter liegt. Für Geld und Zähler ist ein Ganzzahlfeld mit festen Nachkommastellen besser.

## Beispiel

```
import <Basic.ibyt>
import <Float.ibyt>

byte Zahl[16]: "42"

Start{
    // "42" wird zu "42.0" (nach der 0 müssen 2 Byte frei sein)
    $pBase@Value: Zahl
    prepare $base@Value
    call Float.Normalize(keep base, item, admin)
    goto_flag not_carry Fehler
    prepare $base@Value
    call Basic.Print(keep base, item, admin)           // 42.0
    exit

    ->Fehler->
        $pBase@Text: "keine Zahl\n"
        prepare $base@Text
        call Basic.Print(keep base, item, admin)
}
```
