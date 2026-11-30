# String

**Funktionen für 0-terminierte Byte-Strings (ASCII).**

## Einbinden

```
import <String.ibyt>
```

Aufruf: `call String.Methode(...)` (Registerlisten und Wirkung stehen bei den Methoden unten).

## Überblick

```text
Konventionen (wie im Compiler):
  - Keine Variablen, alles läuft über Register.
  - $base = erster String bzw. Ziel, $temp = zweiter String bzw. Quelle.
  - Zusatzwerte (Zeichen, Höchstanzahl) kommen über prepare nach rcx.
  - Ergebnis: $counter. Treffer/Erfolg zusätzlich als carry (Aufruf: ... goto_flag carry Ziel).
  - Scratch: rcx, rdx, rsi, rdi, r11 und xmm0/xmm1. Alle anderen Register bleiben unberührt.
  - Gelesen wird nur innerhalb des Strings oder an ausgerichteten 16-Byte-Blöcken, die ihn berühren:
    nie über eine Seitengrenze hinaus. Geschrieben wird nur ins Ziel.
  - Methoden, die schreiben, brauchen einen beschreibbaren Speicher (kein "Text"-Literal).
  - Jede Methode ist in sich geschlossen (kein Sprung in andere Methoden), damit sie einzeln übersetzt wird.
Übersicht:  StrLen · StrCopy · StrCopyN · StrCat · StrCompare · StrEqual · StrStarts · StrCompareX · StrEqualX · StrStartsX
            StrFindChar · StrFindCharLast · StrFind · StrCount · StrUpper · StrLower · StrReverse
            StrSkipSpace · StrTrimEnd · CharUpper · CharLower · IsDigit · IsAlpha · IsAlnum
            IsUpper · IsLower · IsSpace · IsHex
```

## Beispiel

Länge eines Textes (getestet, Ergebnis 10):

```
import <Basic.ibyt>
import <String.ibyt>

Start{
    $pBase: "Hallo Welt"
    prepare $base@Text
    call String.StrLen(keep base, focus counter, admin)
    $base@Number: $counter@Length
    prepare $base@Number
    call Basic.PrintInt(keep base, item, admin)
}
```

Alle Methoden arbeiten mit 0-terminierten Texten. `$base` ist der erste Text bzw. das Ziel, `$temp` der zweite Text bzw. die Quelle.

## Methoden

### `String.StrLen(keep base, focus counter, admin)`

*asm-Methode*

```text
StrLen: Länge eines 0-terminierten Strings ohne die 0.
$pBase = Zeiger auf den String, Rückgabe _ = Länge. base bleibt erhalten.
Liest 16 Byte pro Schritt an ausgerichteten Adressen (kein Zugriff über eine Seitengrenze hinaus).
Verändert xmm0/xmm1 (Library-Arbeitsregister), rcx/rdi sind Scratch.
Beispiel:  prepare $pBase: "Hallo" call String.StrLen(keep base, focus counter, admin)
```

### `String.StrCopy(keep base, keep temp, focus counter, item, admin)`

*asm-Methode*

```text
StrCopy: kopiert den String $temp (Quelle) samt 0 nach $base (Ziel).
Rückgabe $counter = Länge ohne die 0. Quelle und Ziel dürfen sich nicht überlappen,
das Ziel muss Länge + 1 Byte fassen (mit begrenztem Ziel: StrCopyN).
Länge per SSE2, kopiert wird in 16-Byte-Blöcken (kurze Strings mit 8/4/2/1 Byte, ohne Schleife).
Beispiel:  prepare $pBase: Ziel, $pTemp: "Hallo" call String.StrCopy(keep base, keep temp, focus counter, item, admin)   // counter = 5
```

### `String.StrCopyN(keep base, keep temp, focus counter, item, admin)`

*asm-Methode*  ·  Vorbereitung: `prepare rcx`

```text
StrCopyN: wie StrCopy, aber das Ziel fasst höchstens rcx Byte (inklusive 0).
prepare rcx = Größe des Zielpuffers. Es werden höchstens rcx - 1 Zeichen kopiert, danach immer eine 0
(bei rcx = 0 wird nichts geschrieben). $counter = Anzahl kopierter Zeichen ohne 0.
carry = 1: der ganze String hat gepasst, carry = 0: abgeschnitten (oder rcx = 0).
Die Quelle darf länger sein als der Puffer (und sogar ohne 0 enden, solange mindestens rcx Byte lesbar sind):
gelesen wird nur bis zum Ende des ausgerichteten 16-Byte-Blocks, der das Byte rcx - 1 enthält. Kein Überlappen.
Beispiel:  $pBase: Ziel  $pTemp: "Hallo Welt"  prepare 6  call String.StrCopyN(keep base, keep temp, focus counter, item, admin)
           // Ziel = "Hallo", counter = 5, carry = 0
```

### `String.StrCat(keep base, keep temp, focus counter, item, admin)`

*asm-Methode*

```text
StrCat: hängt den String $temp an das Ende von $base an (samt 0).
Rückgabe $counter = neue Gesamtlänge von $base. Das Ziel muss groß genug sein, kein Überlappen.
Beispiel:  prepare $pBase: Puffer ("Hallo"), $pTemp: " Welt" call String.StrCat(keep base, keep temp, focus counter, item, admin)   // counter = 10
```

### `String.StrCompare(keep base, keep temp, focus counter, item)`

*asm-Methode*

```text
StrCompare: vergleicht $base mit $temp Byte für Byte (unsigned, wie strcmp).
$counter = 0 bei Gleichheit, sonst Byte aus $base minus Byte aus $temp an der ersten Abweichung
(vorzeichenbehaftet: negativ = $base kommt vorher). carry = 1 bei Gleichheit.
Beispiel:  call String.StrCompare(keep base, keep temp, focus counter, item) goto_flag carry Gleich
```

### `String.StrEqual(keep base, keep temp, focus counter, item)`

*asm-Methode*

```text
StrEqual: Gleichheitsprüfung. $counter = 1 bei Gleichheit, sonst 0. carry = 1 bei Gleichheit.
Beispiel:  call String.StrEqual(keep base, keep temp, focus counter, item) goto_flag carry Gleich
```

### `String.StrStarts(keep base, keep temp, focus counter)`

*asm-Methode*

```text
StrStarts: prüft, ob $base mit dem String $temp beginnt (Präfix). Ein leerer Präfix passt immer.
carry = 1 bei Treffer. $counter = Anzahl übereinstimmender Zeichen (bei Treffer die Länge des Präfix).
Beispiel:  prepare $pBase: "Hallo Welt", $pTemp: "Hallo" call String.StrStarts(keep base, keep temp, focus counter) goto_flag carry Ja
```

### `String.StrCompareX(keep base, keep temp, focus counter, item, admin)`

*asm-Methode*

```text
StrCompareX: wie StrCompare. $counter = 0 bei Gleichheit, sonst Byte($base) - Byte($temp) an der ersten Abweichung. carry = 1 bei Gleichheit.
Beispiel:  call String.StrCompareX(keep base, keep temp, focus counter, item, admin) goto_flag carry Gleich
```

### `String.StrEqualX(keep base, keep temp, focus counter, item, admin)`

*asm-Methode*

```text
StrEqualX: wie StrEqual. $counter = 1 bei Gleichheit, sonst 0. carry = 1 bei Gleichheit.
Beispiel:  call String.StrEqualX(keep base, keep temp, focus counter, item, admin) goto_flag carry Gleich
```

### `String.StrStartsX(keep base, keep temp, focus counter, item, admin)`

*asm-Methode*

```text
StrStartsX: wie StrStarts. carry = 1, wenn $base mit $temp beginnt; $counter = Anzahl übereinstimmender Zeichen.
Beispiel:  call String.StrStartsX(keep base, keep temp, focus counter, item, admin) goto_flag carry Ja
```

**SIMD-Varianten (X):** Die drei X-Methoden liefern dasselbe wie die Methoden ohne X, vergleichen aber 16 Byte pro Schritt (SSE2: `movdqu`, `pcmpeqb`, `pmovmskb`). Sie lesen nur Blöcke, die in derselben 4-KiB-Seite liegen (sonst Byte für Byte), also nie über eine Seitengrenze. Ein Block darf hinter das Stringende in dieselbe Seite reichen. Die Registerliste enthält zusätzlich `admin` (rdi). Gemessen (20 Mio Aufrufe, gleiche Strings): Länge 4: 2-fach schneller, 12: 3-fach, 32: 3-fach, 64: 3,6-fach, 200: 5,6-fach. Bei Abweichung schon im ersten Zeichen ist die X-Variante etwa 1 ns je Aufruf langsamer.

### `String.StrFindChar(keep base, focus counter, item, admin)`

*asm-Methode*  ·  Vorbereitung: `prepare rcx`

```text
StrFindChar: sucht das erste Vorkommen eines Zeichens in $base.
prepare rcx = Zeichen (unterstes Byte). $counter = Index des Treffers (0 = erstes Zeichen), carry = 1.
Ohne Treffer: carry = 0 und $counter = Länge des Strings. Das Zeichen 0 findet das Stringende (carry = 1).
SSE2, 16 Byte pro Schritt an ausgerichteten Adressen.
Beispiel:  $pBase: "Hallo"  prepare 'l'  call String.StrFindChar(keep base, focus counter, item, admin) goto_flag carry Gefunden   // counter = 2
```

### `String.StrFindCharLast(keep base, focus counter, item)`

*asm-Methode*  ·  Vorbereitung: `prepare rcx`

```text
StrFindCharLast: sucht das letzte Vorkommen eines Zeichens in $base.
prepare rcx = Zeichen (unterstes Byte). $counter = Index des letzten Treffers, carry = 1.
Ohne Treffer: carry = 0 und $counter = Länge des Strings. Das Zeichen 0 liefert das Stringende (carry = 1).
Beispiel:  $pBase: "a/b/c"  prepare '/'  call String.StrFindCharLast(keep base, focus counter, item)   // counter = 3
```

### `String.StrFind(keep base, keep temp, focus counter, item, admin)`

*asm-Methode*

```text
StrFind: sucht den String $temp (Nadel) in $base (Heuhaufen), erstes Vorkommen.
$counter = Index des Treffers, carry = 1. Ohne Treffer: carry = 0 und $counter = Länge von $base.
Eine leere Nadel passt an Index 0. Das erste Zeichen der Nadel wird per SSE2 gesucht (16 Byte pro Schritt),
der Rest Byte für Byte verglichen.
Beispiel:  prepare $pBase: "Hallo Welt", $pTemp: "Welt" call String.StrFind(keep base, keep temp, focus counter, item, admin)   // counter = 6
```

### `String.StrCount(keep base, focus counter, item, admin)`

*asm-Methode*  ·  Vorbereitung: `prepare rcx`

```text
StrCount: zählt, wie oft ein Zeichen in $base vorkommt (die abschließende 0 zählt nicht).
prepare rcx = Zeichen (unterstes Byte). $counter = Anzahl.
Beispiel:  $pBase: "Hallo"  prepare 'l'  call String.StrCount(keep base, focus counter, item, admin)   // counter = 2
```

### `String.StrUpper(keep base, focus counter, item)`

*asm-Methode*

```text
StrUpper: wandelt in $base die ASCII-Buchstaben a-z in A-Z um (an Ort und Stelle, alle anderen Bytes bleiben).
$counter = Länge des Strings. Der Speicher muss beschreibbar sein; nur geänderte Bytes werden geschrieben.
Beispiel:  call String.StrUpper(keep base, focus counter, item)
```

### `String.StrLower(keep base, focus counter, item)`

*asm-Methode*

```text
StrLower: wandelt in $base die ASCII-Buchstaben A-Z in a-z um (an Ort und Stelle, alle anderen Bytes bleiben).
$counter = Länge des Strings. Der Speicher muss beschreibbar sein; nur geänderte Bytes werden geschrieben.
Beispiel:  call String.StrLower(keep base, focus counter, item)
```

### `String.StrReverse(keep base, focus counter, item, admin)`

*asm-Methode*

```text
StrReverse: kehrt $base an Ort und Stelle um (ohne die 0). $counter = Länge.
Beispiel:  prepare $pBase: Puffer ("abc") call String.StrReverse(keep base, focus counter, item, admin)   // Puffer = "cba", counter = 3
```

### `String.StrSkipSpace(focus base, focus counter, item)`

*asm-Methode*

```text
StrSkipSpace: setzt $base vor das erste Zeichen, das kein Leerraum ist (Leerzeichen, Tab, Zeilenumbruch,
\v, \f, \r). $counter = Anzahl übersprungener Zeichen. Der String selbst wird nicht verändert.
Beispiel:  prepare $pBase: "  Hallo" call String.StrSkipSpace(focus base, focus counter, item)   // base zeigt auf "Hallo", counter = 2
```

### `String.StrTrimEnd(keep base, focus counter, item, admin)`

*asm-Methode*

```text
StrTrimEnd: schneidet den Leerraum am Ende von $base ab (schreibt die 0 vor den Leerraum).
$counter = neue Länge. Ändert sich nichts, wird nichts geschrieben. Der Speicher muss beschreibbar sein.
Zusammen mit StrSkipSpace ergibt das ein vollständiges Trimmen.
Beispiel:  prepare $pBase: Puffer ("Hallo  ") call String.StrTrimEnd(keep base, focus counter, item, admin)   // Puffer = "Hallo", counter = 5
```

### `String.CharUpper(keep base, focus counter)`

*asm-Methode*

```text
CharUpper: $counter = das Zeichen in $base (unterstes Byte) als Großbuchstabe (a-z -> A-Z), sonst unverändert.
Beispiel:  prepare $base: 'q' call String.CharUpper(keep base, focus counter)   // counter = 'Q'
```

### `String.CharLower(keep base, focus counter)`

*asm-Methode*

```text
CharLower: $counter = das Zeichen in $base (unterstes Byte) als Kleinbuchstabe (A-Z -> a-z), sonst unverändert.
Beispiel:  prepare $base: 'Q' call String.CharLower(keep base, focus counter)   // counter = 'q'
```

### `String.IsDigit(keep base)`

*asm-Methode*

```text
IsDigit: '0'-'9'
```

### `String.IsAlpha(keep base)`

*asm-Methode*

```text
IsAlpha: 'A'-'Z' und 'a'-'z'
```

### `String.IsAlnum(keep base)`

*asm-Methode*

```text
IsAlnum: Buchstabe oder Ziffer
```

### `String.IsUpper(keep base)`

*asm-Methode*

```text
IsUpper: 'A'-'Z'
```

### `String.IsLower(keep base)`

*asm-Methode*

```text
IsLower: 'a'-'z'
```

### `String.IsSpace(keep base)`

*asm-Methode*

```text
IsSpace: Leerzeichen, Tab, Zeilenumbruch, \v, \f, \r (9-13 und 32)
```

### `String.IsHex(keep base)`

*asm-Methode*

```text
IsHex: '0'-'9', 'A'-'F', 'a'-'f'
```

