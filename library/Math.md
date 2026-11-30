# Math

**Ganzzahl-, Bit- und Float-Mathematik**

## Einbinden

```
import <Math.ibyt>
```

Aufruf: `call Math.Methode(...)` (Registerlisten und Wirkung stehen bei den Methoden unten).

## Überblick

```text
Übergabe (Register-Vertrag):
  Ganzzahl : Eingabe $work (rbx), $value (r8), $unit (r9)   Ergebnis _ (rax)
  Float64  : Eingabe xmm0, xmm1 (bei Clamp/Lerp auch xmm2)  Ergebnis xmm0
  Alle Methoden verändern nur ihre Ergebnis- und Hilfsregister (rcx, rdx, rsi, rdi, r11, xmm0, xmm1).
  $work, $value, $unit, $base, $temp, $counter, $index, $slot bleiben erhalten.
  Ganzzahlen sind vorzeichenbehaftet (int64), außer wo "unsigned" steht.
Namen:
  Ganzzahl: Abs Min Max Clamp Sign Pow Gcd SqrtInt Log2Int BitCount HighBit LowBit ShiftL ShiftR ShiftSar RotL RotR
  Konstanten: Pi Tau Euler (Ergebnis xmm0)
  Float64 : Sqrt Floor Ceil Trunc Round RoundEven AbsFl MinFl MaxFl ClampFl SignFl Lerp ToInt ToFloat
            Sin Cos Tan Atan Atan2 Exp Exp2 Log Log2 Log10 PowFl
  Float32 folgt später (Endung 32)
```

## Beispiel

Betrag und Maximum (getestet, Ergebnis 7 und 30):

```
import <Basic.ibyt>
import <Math.ibyt>

Start{
    $work@Value: -7
    prepare $work@Value
    call Math.Abs(_, work)
    $base@Number: _
    prepare $base@Number
    call Basic.PrintInt(keep base, item, admin)          // 7

    $work@A: 12
    $value@B: 30
    prepare $work@A, $value@B
    call Math.Max(_, work, value)
    $base@Number: _
    prepare $base@Number
    call Basic.PrintInt(keep base, item, admin)          // 30
}
```

Ganzzahl-Methoden bekommen ihre Werte in `$work`, `$value`, `$unit` und liefern das Ergebnis in `_`. Float64-Methoden nutzen `xmm0`, `xmm1` (bei `Clamp`/`Lerp` auch `xmm2`) und liefern das Ergebnis in `xmm0`.

## Methoden

### `Math.Pi(_)`

*asm-Methode*

```text
Konstanten als Methoden, Ergebnis in xmm0 (eine Zuweisung Float-Variable: Float-Variable gibt es noch nicht)
```

### `Math.Tau(_)`

*asm-Methode*

```text
Tau: 2 * Pi als Float64 in xmm0.
```

### `Math.Euler(_)`

*asm-Methode*

```text
Euler: die Eulersche Zahl e als Float64 in xmm0.
```

### `Math.Abs(_, work)`

*asm-Methode*

```text
Abs: |work|
```

### `Math.Min(_, work, value)`

*asm-Methode*

```text
Min: kleinerer von work und value (signed)
```

### `Math.Max(_, work, value)`

*asm-Methode*

```text
Max: größerer von work und value (signed)
```

### `Math.Clamp(_, work, value, unit)`

*asm-Methode*

```text
Clamp: work begrenzt auf value (Minimum) bis unit (Maximum), signed
```

### `Math.Sign(_, work)`

*asm-Methode*

```text
Sign: -1, 0 oder 1
```

### `Math.Pow(_, work, value)`

*asm-Methode*

```text
Pow: work hoch value (value >= 0), Quadrieren und Multiplizieren
```

### `Math.Gcd(_, work, value)`

*asm-Methode*

```text
Gcd: größter gemeinsamer Teiler von work und value (unsigned)
```

### `Math.SqrtInt(_, work, item)`

*asm-Methode*

```text
SqrtInt: abgerundete Quadratwurzel von work (unsigned)
```

### `Math.Log2Int(_, work)`

*asm-Methode*

```text
Log2Int: abgerundeter Zweierlogarithmus von work (unsigned), 0 bei work = 0
```

### `Math.BitCount(_, work)`

*asm-Methode*

```text
BitCount: Anzahl gesetzter Bits von work
```

### `Math.HighBit(_, work)`

*asm-Methode*

```text
HighBit: Nummer des höchsten gesetzten Bits (0..63), 64 wenn work = 0
```

### `Math.LowBit(_, work)`

*asm-Methode*

```text
LowBit: Nummer des niedrigsten gesetzten Bits (0..63), 64 wenn work = 0
```

### `Math.ShiftL(_, work, value)`

*asm-Methode*

```text
Schieben und Drehen um eine variable Anzahl (value), die Sprache selbst kennt nur feste Zahlen
```

### `Math.ShiftR(_, work, value)`

*asm-Methode*

```text
ShiftR: $work logisch nach rechts um $value Bit geschoben (ohne Vorzeichen, links werden Nullen eingefüllt). Ergebnis _.
```

### `Math.ShiftSar(_, work, value)`

*asm-Methode*

```text
ShiftSar: arithmetisch nach rechts (Vorzeichen bleibt)
```

### `Math.RotL(_, work, value)`

*asm-Methode*

```text
RotL: $work um $value Bit nach links rotiert (herausgeschobene Bits kommen rechts wieder hinein). Ergebnis _.
```

### `Math.RotR(_, work, value)`

*asm-Methode*

```text
RotR: $work um $value Bit nach rechts rotiert. Ergebnis _.
```

### `Math.Sqrt(_)`

*asm-Methode*

```text
Sqrt: Quadratwurzel von xmm0 (Float64). Ergebnis xmm0.
```

### `Math.Floor(_)`

*asm-Methode*

```text
Floor: abrunden (Richtung minus unendlich)
```

### `Math.Ceil(_)`

*asm-Methode*

```text
Ceil: aufrunden
```

### `Math.Trunc(_)`

*asm-Methode*

```text
Trunc: Nachkommastellen abschneiden (Richtung 0)
```

### `Math.RoundEven(_)`

*asm-Methode*

```text
RoundEven: zur nächsten geraden Zahl bei .5 (IEEE-Standard)
```

### `Math.Round(_)`

*asm-Methode*

```text
Round: kaufmännisch, .5 wird von 0 weg gerundet
```

### `Math.AbsFl(_)`

*asm-Methode*

```text
AbsFl: Betrag von xmm0 (Float64). Ergebnis xmm0.
```

### `Math.MinFl(_)`

*asm-Methode*

```text
MinFl: das kleinere von xmm0 und xmm1 (Float64). Ergebnis xmm0.
```

### `Math.MaxFl(_)`

*asm-Methode*

```text
MaxFl: das größere von xmm0 und xmm1 (Float64). Ergebnis xmm0.
```

### `Math.ClampFl(_)`

*asm-Methode*

```text
ClampFl: xmm0 begrenzt auf xmm1 (Minimum) bis xmm2 (Maximum)
```

### `Math.SignFl(_)`

*asm-Methode*

```text
SignFl: -1.0, 0.0 oder 1.0
```

### `Math.Lerp(_)`

*asm-Methode*

```text
Lerp: a + (b - a) * t   mit a = xmm0, b = xmm1, t = xmm2   (xmm1 wird verändert)
```

### `Math.ToInt(_)`

*asm-Methode*

```text
ToInt: xmm0 nach _ (Nachkommastellen abgeschnitten)
```

### `Math.ToFloat(work)`

*asm-Methode*

```text
ToFloat: work nach xmm0
```

### `Math.Sin(_)`

*asm-Methode*

```text
Sin: Sinus von xmm0 (Bogenmaß, Float64, x87). Ergebnis xmm0.
```

### `Math.Cos(_)`

*asm-Methode*

```text
Cos: Kosinus von xmm0 (Bogenmaß, Float64, x87). Ergebnis xmm0.
```

### `Math.Tan(_)`

*asm-Methode*

```text
Tan: Tangens von xmm0 (Bogenmaß, Float64, x87). Ergebnis xmm0.
```

### `Math.Atan(_)`

*asm-Methode*

```text
Atan: Arkustangens von xmm0 (Float64, x87). Ergebnis xmm0 im Bogenmaß.
```

### `Math.Atan2(_)`

*asm-Methode*

```text
Atan2: Winkel von (x = xmm1, y = xmm0), Ergebnis -PI .. PI
```

### `Math.Exp2(_)`

*asm-Methode*

```text
Exp2: 2 hoch xmm0
```

### `Math.Exp(_)`

*asm-Methode*

```text
Exp: e hoch xmm0
```

### `Math.Log(_)`

*asm-Methode*

```text
Log: natürlicher Logarithmus
```

### `Math.Log2(_)`

*asm-Methode*

```text
Log2: Logarithmus zur Basis 2 von xmm0 (Float64, x87). Ergebnis xmm0.
```

### `Math.Log10(_)`

*asm-Methode*

```text
Log10: Logarithmus zur Basis 10 von xmm0 (Float64, x87). Ergebnis xmm0.
```

### `Math.PowFl(_)`

*asm-Methode*

```text
PowFl: xmm0 hoch xmm1 (xmm0 muss > 0 sein)
```

