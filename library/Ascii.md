# Ascii

**Standard-ASCII-Zeichen (0–127) als Defines**

## Einbinden

```
import <Ascii.ibyt>
```

Aufruf: `call Ascii.Methode(...)` (Registerlisten und Wirkung stehen bei den Methoden unten).

## Überblick

```text
Zweck: Statt dass jeder Programmierer sich seine eigenen Defines
für Zeichencodes baut, importiert er einfach dieses Modul und
greift auf einheitliche, geprüfte Konstanten zu.
Beispiel:
  import <Ascii.ibyt>
  prepare $base: NEWLINE call IO.AddBufChar(keep base, item, admin)
Bewusst als DEFINE, nicht enum8 — ASCII-Codes sind feste,
historisch vorgegebene Zahlen ohne fortlaufende Zähl-Semantik,
jeder Wert steht unabhängig für sich.
Bereich: nur 0–127 (klassisches 7-Bit-ASCII). Umlaute/Erweiterungen
bewusst nicht enthalten — dafür wäre ein eigenes Modul sinnvoll.
```

## Beispiel

```
import <Basic.ibyt>
import <Ascii.ibyt>

Start{
    // Statt Zahlen im Code stehen die Namen der Zeichen: 72 = 'H', NEWLINE = 10
    $base@Char: 72
    prepare $base@Char
    call Basic.PrintChar(keep base, item, admin)
    $base@Char: NEWLINE
    prepare $base@Char
    call Basic.PrintChar(keep base, item, admin)
}
```
