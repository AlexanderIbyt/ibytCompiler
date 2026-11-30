# Heap

**Speicher zur Laufzeit (Linux, mmap/munmap, ohne libc)**

## Einbinden

```
import <Heap.ibyt>
```

Aufruf: `call Heap.Methode(...)` (Registerlisten und Wirkung stehen bei den Methoden unten).

## Überblick

```text
Getestet mit dem ibyt-Compiler (siehe Beispiel unten).
Alle Blöcke sind seitenweise (4096 Byte aufgerundet) und vom Kernel genullt.
Carry = Erfolg. Die Größe beim Freigeben gibt der Programmierer an (kein Header im Block).
r8, r9, r10 ($value, $unit, $slot) bleiben in Alloc erhalten.
```

## Methoden

### `Heap.Alloc(_, focus base, item)`

*asm-Methode*

```text
in: $base = Bytes   out: $base = Zeiger (0 bei Fehler), Carry = Erfolg
```

### `Heap.Free(_, focus base, keep temp, item, admin)`

*asm-Methode*

```text
in: $base = Zeiger, $temp = Bytes   out: Carry = Erfolg, $base = 0 bei Erfolg
```

### `Heap.AllocRsi(keep value, keep unit, item, admin)`

*asm-Methode*

```text
Kern für vom Compiler erzeugte Anweisungen "heap Typ Name[n]"
in: rsi = Bytes   out: rax = Zeiger (0 bei Fehler), Carry = Erfolg
verändert nur rax, rcx, rdx, rsi, rdi, r11 (ibyt-intern)
```

### `Heap.FreeRdi(_, item)`

*asm-Methode*

```text
Kern für "free Name[n]"
in: rdi = Zeiger, rsi = Bytes   out: Carry = Erfolg
```

## Beispiel

```
import <Basic.ibyt>
import <Heap.ibyt>

int64 Mem{ Block: 0 }

Start{
    // 100 Byte Speicher holen (wird auf 4096 aufgerundet, vom Kernel genullt)
    $base@Bytes: 100
    prepare $base@Bytes
    call Heap.Alloc(_, focus base, item)
    goto_flag not_carry Fehler
    Mem.Block: $base@Pointer

    $base@Block: Mem.Block
    _: 65
    $pBase[0]: _                       // "A" an den Anfang schreiben
    prepare $base@Block
    call Basic.Print(keep base, item, admin)           // A

    // Freigeben: Zeiger und Größe angeben
    $base@Pointer: Mem.Block
    $temp@Bytes: 100
    prepare $base@Pointer, $temp@Bytes
    call Heap.Free(_, focus base, keep temp, item, admin)
    exit

    ->Fehler->
        $pBase@Text: "kein Speicher\n"
        prepare $base@Text
        call Basic.Print(keep base, item, admin)
}
```
