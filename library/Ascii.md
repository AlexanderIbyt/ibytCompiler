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
  prepare $base: NEWLINE call IO.AddBufChar()
Bewusst als DEFINE, nicht enum8 — ASCII-Codes sind feste,
historisch vorgegebene Zahlen ohne fortlaufende Zähl-Semantik,
jeder Wert steht unabhängig für sich.
Bereich: nur 0–127 (klassisches 7-Bit-ASCII). Umlaute/Erweiterungen
bewusst nicht enthalten — dafür wäre ein eigenes Modul sinnvoll.
```

