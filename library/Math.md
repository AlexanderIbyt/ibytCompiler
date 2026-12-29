# Math

**Integer, bit and float math**

## Include

```
import <Math.ibyt>
```

Call: `call Math.Method(...)` (register lists and effects are given at the methods below).

## Overview

```text
Passing (register contract):
  Integer  : input $work (rbx), $value (r8), $unit (r9)   result _ (rax)
  Float64  : input xmm0, xmm1 (also xmm2 for Clamp/Lerp)  result xmm0
  All methods change only their result and helper registers (rcx, rdx, rsi, rdi, r11, xmm0, xmm1).
  $work, $value, $unit, $base, $temp, $counter, $index, $slot are preserved.
  Integers are signed (int64), except where "unsigned" is written.
Namen:
  Integer: Abs Min Max Clamp Sign Pow Gcd SqrtInt Log2Int BitCount HighBit LowBit ShiftL ShiftR ShiftSar RotL RotR
  Constants: Pi Tau Euler (result xmm0)
  Float64 : Sqrt Floor Ceil Trunc Round RoundEven AbsFl MinFl MaxFl ClampFl SignFl Lerp ToInt ToFloat
            Sin Cos Tan Atan Atan2 Exp Exp2 Log Log2 Log10 PowFl
  Float32 follows later (suffix 32)
```

## Example

Absolute value and maximum (tested, result 7 and 30):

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

Integer methods get their values in `$work`, `$value`, `$unit` and return the result in `_`. Float64 methods use `xmm0`, `xmm1` (with `Clamp`/`Lerp` also `xmm2`) and return the result in `xmm0`.

## Methods

### `Math.Pi(_)`

*asm method*

```text
Constants as methods, result in xmm0 (assigning to a float variable: there are no float variables yet)
```

### `Math.Tau(_)`

*asm method*

```text
Tau: 2 * Pi as Float64 in xmm0.
```

### `Math.Euler(_)`

*asm method*

```text
Euler: Euler's number e as Float64 in xmm0.
```

### `Math.Abs(_, work)`

*asm method*

```text
Abs: |work|
```

### `Math.Min(_, work, value)`

*asm method*

```text
Min: the smaller of work and value (signed)
```

### `Math.Max(_, work, value)`

*asm method*

```text
Max: the larger of work and value (signed)
```

### `Math.Clamp(_, work, value, unit)`

*asm method*

```text
Clamp: work limited to value (minimum) up to unit (maximum), signed
```

### `Math.Sign(_, work)`

*asm method*

```text
Sign: -1, 0 or 1
```

### `Math.Pow(_, work, value)`

*asm method*

```text
Pow: work to the power of value (value >= 0), square and multiply
```

### `Math.Gcd(_, work, value)`

*asm method*

```text
Gcd: greatest common divisor of work and value (unsigned)
```

### `Math.SqrtInt(_, work, item)`

*asm method*

```text
SqrtInt: rounded-down square root of work (unsigned)
```

### `Math.Log2Int(_, work)`

*asm method*

```text
Log2Int: rounded-down base-2 logarithm of work (unsigned), 0 for work = 0
```

### `Math.BitCount(_, work)`

*asm method*

```text
BitCount: number of set bits of work
```

### `Math.HighBit(_, work)`

*asm method*

```text
HighBit: number of the highest set bit (0..63), 64 if work = 0
```

### `Math.LowBit(_, work)`

*asm method*

```text
LowBit: number of the lowest set bit (0..63), 64 if work = 0
```

### `Math.ShiftL(_, work, value)`

*asm method*

```text
Shifting and rotating by a variable amount (value); the language itself knows only fixed numbers
```

### `Math.ShiftR(_, work, value)`

*asm method*

```text
ShiftR: $work shifted logically right by $value bits (unsigned, zeros are filled in on the left). Result _.
```

### `Math.ShiftSar(_, work, value)`

*asm method*

```text
ShiftSar: arithmetically right (the sign stays)
```

### `Math.RotL(_, work, value)`

*asm method*

```text
RotL: $work rotated left by $value bits (bits shifted out come back in on the right). Result _.
```

### `Math.RotR(_, work, value)`

*asm method*

```text
RotR: $work rotated right by $value bits. Result _.
```

### `Math.Sqrt(_)`

*asm method*

```text
Sqrt: square root of xmm0 (Float64). Result xmm0.
```

### `Math.Floor(_)`

*asm method*

```text
Floor: round down (towards minus infinity)
```

### `Math.Ceil(_)`

*asm method*

```text
Ceil: aufrunden
```

### `Math.Trunc(_)`

*asm method*

```text
Trunc: cut off decimal places (towards 0)
```

### `Math.RoundEven(_)`

*asm method*

```text
RoundEven: to the nearest even number at .5 (IEEE standard)
```

### `Math.Round(_)`

*asm method*

```text
Round: commercial, .5 is rounded away from 0
```

### `Math.AbsFl(_)`

*asm method*

```text
AbsFl: absolute value of xmm0 (Float64). Result xmm0.
```

### `Math.MinFl(_)`

*asm method*

```text
MinFl: the smaller of xmm0 and xmm1 (Float64). Result xmm0.
```

### `Math.MaxFl(_)`

*asm method*

```text
MaxFl: the larger of xmm0 and xmm1 (Float64). Result xmm0.
```

### `Math.ClampFl(_)`

*asm method*

```text
ClampFl: xmm0 limited to xmm1 (minimum) up to xmm2 (maximum)
```

### `Math.SignFl(_)`

*asm method*

```text
SignFl: -1.0, 0.0 or 1.0
```

### `Math.Lerp(_)`

*asm method*

```text
Lerp: a + (b - a) * t   with a = xmm0, b = xmm1, t = xmm2   (xmm1 is changed)
```

### `Math.ToInt(_)`

*asm method*

```text
ToInt: xmm0 to _ (decimal places cut off)
```

### `Math.ToFloat(work)`

*asm method*

```text
ToFloat: work to xmm0
```

### `Math.Sin(_)`

*asm method*

```text
Sin: sine of xmm0 (radians, Float64, x87). Result xmm0.
```

### `Math.Cos(_)`

*asm method*

```text
Cos: cosine of xmm0 (radians, Float64, x87). Result xmm0.
```

### `Math.Tan(_)`

*asm method*

```text
Tan: tangent of xmm0 (radians, Float64, x87). Result xmm0.
```

### `Math.Atan(_)`

*asm method*

```text
Atan: arctangent of xmm0 (Float64, x87). Result xmm0 in radians.
```

### `Math.Atan2(_)`

*asm method*

```text
Atan2: angle of (x = xmm1, y = xmm0), result -PI .. PI
```

### `Math.Exp2(_)`

*asm method*

```text
Exp2: 2 to the power of xmm0
```

### `Math.Exp(_)`

*asm method*

```text
Exp: e to the power of xmm0
```

### `Math.Log(_)`

*asm method*

```text
Log: natural logarithm
```

### `Math.Log2(_)`

*asm method*

```text
Log2: base-2 logarithm of xmm0 (Float64, x87). Result xmm0.
```

### `Math.Log10(_)`

*asm method*

```text
Log10: base-10 logarithm of xmm0 (Float64, x87). Result xmm0.
```

### `Math.PowFl(_)`

*asm method*

```text
PowFl: xmm0 to the power of xmm1 (xmm0 must be > 0)
```

