# Heap

**Speicher zur Laufzeit (Linux, mmap/munmap, ohne libc)**

## Einbinden

```
import <Heap.ibyt>
```

Aufruf: `call Heap.Methode(...)` (Registerlisten und Wirkung stehen bei den Methoden unten).

## Überblick

```text
Stand 2026-10-24: Entwurf, mit NASM getestet (siehe Testprogramm), noch nicht durch den ibyt-Compiler gelaufen.
Alle Blöcke sind seitenweise (4096 Byte aufgerundet) und vom Kernel genullt.
Carry = Erfolg. Die Größe beim Freigeben gibt der Programmierer an (kein Header im Block).
r8, r9, r10 ($value, $unit, $slot) bleiben in Alloc erhalten.
```

## Methoden

### `Heap.Alloc(_, base)`

*asm-Methode*

```text
in: $base = Bytes   out: $base = Zeiger (0 bei Fehler), Carry = Erfolg
```

### `Heap.Free(_, base, solid temp)`

*asm-Methode*

```text
in: $base = Zeiger, $temp = Bytes   out: Carry = Erfolg, $base = 0 bei Erfolg
```

### `Heap.AllocRsi`

*asm-Methode*

```text
Kern für vom Compiler erzeugte Anweisungen "heap Typ Name[n]"
in: rsi = Bytes   out: rax = Zeiger (0 bei Fehler), Carry = Erfolg
verändert nur rax, rcx, rdx, rsi, rdi, r11 (ibyt-intern)
```

### `Heap.FreeRdi`

*asm-Methode*

```text
Kern für "free Name[n]"
in: rdi = Zeiger, rsi = Bytes   out: Carry = Erfolg
```

