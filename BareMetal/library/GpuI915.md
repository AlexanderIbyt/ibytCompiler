# GpuI915

**Intel graphics (i915) through the kernel: memory on the card, the blitter and compute programs on the execution units (Linux only, Intel only).**

## Include

```
import <Basic.ibyt>
import <Sys.ibyt>
import <GpuI915.ibyt>
```

Call: `call GpuI915.Method(_, base, temp, work, index, focus counter, slot, value, unit)` with a `prepare` line in front (the lists and `prepare` lines are given at the methods below). The program needs the right to open `/dev/dri/renderD128` (group `render` or `video`).

## Overview

```text
Purpose:    Use the graphics chip of the computer for calculation and copying, without C, libc and Mesa: the library speaks the ioctl interface of the kernel through Sys.
Stages:     1 to 3: open, memory objects (Alloc, Free, Write, Read, Wait), GPU writes one number (Store).
            4: command batch building kit (Begin, Emit, Reloc, Submit) and the blitter (Fill, Blit).
            6: Compute on the execution units. 7: Mix (vector computing with reading and writing).
Convention: like Sys: Carry = 1 success, $counter = result. Carry = 0: $counter = errno (1 or 13 no rights, 2 no card, 22 the command checker of the kernel rejected the batch or a field is wrong, 62 timeout).
Limits:     Designed for Haswell (Gen 7.5, for example HD Graphics 4600); other generations need other commands. Linux only (not for ibyt_bare). Plan and background: ibyt-62-Gpu.md.
Tested:     Hardware: Open to Store, the building kit, the blitter, Compute and Mix run on an i5-4210M (HD 4600), 2026-11-01. The examples in this document were compiled here;
            there is no Intel GPU in this environment: `Open` fails with "no Intel graphics" (that path ran), the GPU path was not run for this document.
```

## Memory objects and the first command (stages 1 to 3)


Status 2026-11-01. **`Open` to `Store`, the building kit and the blitter run on hardware (i5-4210M, HD 4600). `Compute` (stage 6, execution units) also runs on hardware: the GPU computed the results of 65536 groups correctly.** Linux only (`needs not ibyt_bare`), Intel only, with the driver `i915` (designed for Haswell, gen 7.5). No C, no libc, no Mesa: the library speaks the ioctl interface of the kernel (`/dev/dri/renderD128`) through `Sys`. Plan and background: `ibyt-62-Gpu.md`.

Convention like `Sys`: carry = 1 success, `$counter` = result; carry = 0 error, `$counter` = errno. All methods have the full register list `(_, base, temp, work, index, counter, slot, value, unit)`.

| Method | Input | Result |
|---|---|---|
| `Open` | – | `$counter` = fd. Tries `renderD128`, `renderD129`, `card0` |
| `Close` | – | – |
| `Param` | `$base` = number (`PARAM_CHIPSET_ID` 4, `PARAM_CMD_PARSER` 28, `PARAM_REVISION` 32) | `$counter` = value |
| `Alloc` | `$base` = bytes | `$counter` = handle (memory on the card, rounded up to 4096) |
| `Free` | `$base` = handle | – |
| `Write` | `$base` = handle, `$temp` = pointer, `$work` = bytes, `$index` = offset in the object | – |
| `Read` | like `Write`, `$temp` = target buffer | – |
| `Wait` | `$base` = handle | waits at most 2 s; `$counter` = 62 (ETIME) on timeout |
| `Store` | `$base` = handle of the target, `$work` = 32-bit number, `$index` = byte offset (divisible by 4) | the **GPU** writes the number into the object |

`Store` builds a command batch from `MI_STORE_DATA_IMM` (`0x10000002`, 4 words) and `MI_BATCH_BUFFER_END` (`0x05000000`), creates it as an object, sends it with `GEM_EXECBUFFER2` to the render ring and waits. The kernel enters the target address through a relocation (batch byte 8).

Typical errors: `1` (EPERM) or `13` (EACCES) = no rights on the render node (group `render` or `video`); `22` (EINVAL) when submitting = the command checker of the kernel rejected the batch or a field is wrong; `2` (ENOENT) = no card.

Example: `apps/gpuhello/Main.ibyt`.

## Command batch building kit and blitter (stage 4)

The **blitter** is the copy unit of the card (own command stream, ring 3 = `RING_BLITTER`). It fills rectangles of 32-bit dots, copies them and combines source and target bitwise (raster operation, ROP). So the GPU works on whole buffers without a program running on the execution units.

| Method | Input | Effect |
|---|---|---|
| `Begin` | – | starts a batch of your own |
| `Emit` | `$base` = word | appends a 32-bit word (at most 60). carry = 0, `$counter` = 7 when full |
| `Reloc` | `$base` = handle, `$temp` = byte offset in the object, `$work` = 1 if the GPU writes | appends a word that the kernel overwrites with the card address (at most 8 per batch) |
| `Submit` | `$base` = ring (`RING_RENDER` 1, `RING_BLITTER` 3) | closes the batch (end + padding), submits it and waits; the library recognizes the targets from the relocations |
| `Fill` | `$base` = target, `$work` = width in dots, `$index` = height, `$slot` = row length in bytes, `$value` = color | `XY_COLOR_BLT` |
| `Blit` | `$base` = source, `$temp` = target, `$work` = width, `$index` = height, `$slot` = row length, `$value` = ROP | `XY_SRC_COPY_BLT` |

ROP: `ROP_COPY` (target = source), `ROP_XOR` (target = target xor source), `ROP_AND`, `ROP_OR`. Width and height 1 to 32767, row length at least width times 4 and below 32768, otherwise carry = 0 and `$counter` = 22. The rectangle starts at the beginning of the objects; they must be at least height times row length bytes in size.

Commands: `XY_COLOR_BLT` = `0x54300004` (6 words: command, `0x03F00000 | row length`, top left, bottom right (height << 16 | width), target address, color). `XY_SRC_COPY_BLT` = `0x54F00006` (8 words: command, `0x03000000 | ROP << 16 | row length`, target top left, target bottom right, target address, source top left, source row length, source address). The encoding comes from memory (Intel manual and Mesa), not from a source that could be retrieved here.

Example: `apps/gpubench/Main.ibyt` (fill, copy, XOR with time and MB/s, GPU against CPU, with a comparison of the results).

## Computing on the execution units (stage 6)

`Compute` starts a ready-encoded compute program (kernel) on the execution units (EU) of the card, not on the blitter.

| Method | Input | Effect |
|---|---|---|
| `Compute` | `$base` = handle of the output buffer, `$temp` = its size in bytes (multiple of 32), `$work` = number of groups, `$index` = level (0 = full kernel, 1 = only build the pipeline without walker, 2 = walker with a kernel that only ends the thread) | every group is one EU thread (SIMD8) and writes 32 bytes: eight times (group number + 1000); waits for the end |

The output buffer needs at least 32 times the group count in bytes. Errors as for `Submit`: `22` = the command checker rejected one of the compute commands, `62` = the card hangs or the kernel does not run (the kernel resets it after a few seconds).

**Layout of the batch object (4096 bytes):** bytes 0 to 183 the commands; from byte 512 the state data: kernel (512), interface descriptor (768), binding table (832), surface state (896, buffer type RAW). `STATE_BASE_ADDRESS` points surface, dynamic and instruction base at the batch object itself (relocation with handle 0 = the batch, delta 1 = modify bit). The base address of the output buffer is in the surface state at byte 900 (own relocation).

**Command sequence:** `PIPE_CONTROL` (flush, stall), `PIPELINE_SELECT` (GPGPU), `STATE_BASE_ADDRESS`, `MEDIA_VFE_STATE`, `MEDIA_INTERFACE_DESCRIPTOR_LOAD`, `GPGPU_WALKER`, `PIPE_CONTROL` (flush data cache), end. Encoding of the commands from `gen75.xml` (Mesa genxml Haswell) and the flow in Mesa's `gen7_cs_state.c`.

**The kernel** (six EU instructions, 16 bytes each): `mov(8) r112 <- r0` (message header), `shl(1) r112.2 <- r0.1 << 1` (offset in oword = group number times 2; `r0.1` is the group number X), `add(8) r113 <- r0.1 + 1000`, `send(8)` to SFID 10 (data cache) with `OWORD_BLOCK_WRITE` (type 8, control 2 oword), message length 2, without EOT; then `mov(8) r120 <- r0` and `send(8)` to SFID 7 (thread spawner) with EOT, descriptor `0x82000010`. The bit positions were checked against `brw_structs.h` from Mesa.

**Learned on the card (2026-11-01):** A compute thread does not end with a write with EOT, but with a message to the thread spawner, and bit 4 (resource select) must be set there (`0x82000010`, not `0x82000000`); otherwise the thread waits for the release of a URB entry that does not exist, and the card hangs (error 62; `/sys/class/drm/card0/error` shows `IPEHR` = last `PIPE_CONTROL`, `ACTHD` behind the batch). The right execution mask for SIMD8 is `0xFF`. The values RAW (`0x1FF`) for the surface format and type 8 (OWORD block write) are thereby confirmed on Haswell. The diagnostic stages of `Compute` (`$index` = 0 full, 1 without walker, 2 kernel with thread end only, bit 4 = URB variant) remain for future debugging.

Example: `apps/gpucompute/Main.ibyt` (four groups to look at, then 65536 groups against the CPU with time and comparison).

## Vector computing with reading and writing (stage 7)

`Mix` lets the EU read a whole array of 32-bit numbers, mix every number in 1 to 16 rounds and write the result into a second buffer.

| Method | Input | Effect |
|---|---|---|
| `Mix` | `$base` = handle of the input buffer, `$temp` = handle of the output buffer, `$work` = number of numbers (multiple of 8, at least 8), `$index` = rounds (1 to 16) | per number and round: `x = x + 0x9E3779B9; x ^= x << 13; x ^= x >> 17; x ^= x << 5`; waits for the end |

Invalid values: carry 0, `$counter` = 22. Both buffers need at least 4 times the number count in bytes. Errors as for `Compute` (`22` command checker, `62` card hangs).

**Layout:** one EU thread (SIMD8) processes eight numbers = 32 bytes. Group number × 2 is the oword offset. The kernel reads an `OWORD_BLOCK_READ` (type 0, control 2 oword, response length 1) from binding table entry 0, computes the rounds (7 EU instructions per round, copied), writes with `OWORD_BLOCK_WRITE` to entry 1 and ends with the message to the thread spawner (`0x82000010`). The state data (4608 bytes) is from byte 512 of the batch object; descriptor at 2560, binding table 2624, surfaces 2688 and 2752, base addresses as relocations (reading / writing).

**Status:** runs on hardware (2026-11-01, i5-4210M): result identical to the CPU. 1 million numbers: 1 round GPU 2938 µs against CPU 2038 µs (scalar) and 1991 µs (SSE2); 16 rounds GPU 6824 µs against 27930 µs and 6899 µs. See `claude/ibyt-65`.

Example: `apps/gpuvec/Main.ibyt` (1 048 576 numbers, 1 and 16 rounds; GPU against CPU scalar and SSE2, time and comparison).

## Methods

### `GpuI915.Open(_, base, temp, work, index, focus counter, slot, value, unit)`

*method*

```text
Open: opens the graphics card. Tries renderD128, renderD129 and card0.
```

### `GpuI915.Close(_, base, temp, work, index, focus counter, slot, value, unit)`

*method*

```text
Close: closes the card.
```

### `GpuI915.Param(_, base, temp, work, index, focus counter, slot, value, unit)`

*method*  ·  prepare `$base@Param`

```text
Param: asks the driver for a value. $base = number (PARAM_*). Result: $counter = value.
```

### `GpuI915.Alloc(_, base, temp, work, index, focus counter, slot, value, unit)`

*method*  ·  prepare `$base@Size`

```text
Alloc: creates an object. $base = size in bytes (rounded up to 4096). Result: $counter = handle.
```

### `GpuI915.Free(_, base, temp, work, index, focus counter, slot, value, unit)`

*method*  ·  prepare `$base@Handle`

```text
Free: frees an object. $base = handle.
```

### `GpuI915.Write(_, base, temp, work, index, focus counter, slot, value, unit)`

*method*  ·  prepare `$base@Handle, $temp@Data, $work@Bytes, $index@Offset`

```text
Write: copies bytes from the CPU into the object. $base = handle, $temp = pointer to the data, $work = bytes, $index = offset in the object.
```

### `GpuI915.Read(_, base, temp, work, index, focus counter, slot, value, unit)`

*method*  ·  prepare `$base@Handle, $temp@Target, $work@Bytes, $index@Offset`

```text
Read: copies bytes from the object to the CPU. $base = handle, $temp = pointer to the target buffer, $work = bytes, $index = offset in the object.
```

### `GpuI915.Wait(_, base, temp, work, index, focus counter, slot, value, unit)`

*method*  ·  prepare `$base@Handle`

```text
Wait: waits until the GPU is done with the object (at most 2 seconds). $base = handle. carry = 0 and $counter = 62 (ETIME): time ran out.
```

### `GpuI915.Store(_, base, temp, work, index, focus counter, slot, value, unit)`

*method*  ·  prepare `$base@Handle, $work@Value, $index@Offset`

```text
Store: the GPU writes a 32-bit number into an object.
$base = handle of the target, $work = number, $index = byte offset in the target (divisible by 4).
Flow: build a command batch (MI_STORE_DATA_IMM, MI_BATCH_BUFFER_END), create it as a second object, submit it, wait.
The address in the batch is filled in by the kernel itself (relocation): we do not know where the target lies in the card.
```

### `GpuI915.Begin(_, base, temp, work, index, focus counter, slot, value, unit)`

*method*

```text
Begin: starts a new batch.
```

### `GpuI915.Emit(_, base, temp, work, index, focus counter, slot, value, unit)`

*method*  ·  prepare `$base@Word`

```text
Emit: appends a 32-bit word ($base) to the batch. carry = 0 and $counter = 7 (E2BIG) if the batch is full.
```

### `GpuI915.Reloc(_, base, temp, work, index, focus counter, slot, value, unit)`

*method*  ·  prepare `$base@Handle, $temp@Offset, $work@Write`

```text
Reloc: appends a word that the kernel overwrites with the card address of an object.
$base = handle, $temp = byte offset in the object, $work = 1 if the GPU writes into the object, otherwise 0.
```

### `GpuI915.Submit(_, base, temp, work, index, focus counter, slot, value, unit)`

*method*  ·  prepare `$base@Ring`

```text
Submit: closes the batch, sends it to the ring $base (RING_RENDER or RING_BLITTER) and waits for the end.
carry = 0: $counter = errno (22 = the kernel rejected the batch, 62 = time ran out).
```

### `GpuI915.Fill(_, base, temp, work, index, focus counter, slot, value, unit)`

*method*  ·  prepare `$base@Handle, $work@Width, $index@Height, $slot@Pitch, $value@Color`

```text
Fill: the GPU fills a rectangle of 32-bit dots with a color (blitter, XY_COLOR_BLT).
$base = handle of the target, $work = width in dots, $index = height, $slot = row length in bytes (at least width times 4, below 32768), $value = color.
The rectangle begins at the start of the object. The object must have at least height times row length bytes.
```

### `GpuI915.Blit(_, base, temp, work, index, focus counter, slot, value, unit)`

*method*  ·  prepare `$base@Source, $temp@Target, $work@Width, $index@Height, $slot@Pitch, $value@Rop`

```text
Blit: the GPU combines an area of the source object with the target (blitter, XY_SRC_COPY_BLT).
$base = handle of the source, $temp = handle of the target, $work = width in dots, $index = height, $slot = row length in bytes
(the same for both), $value = ROP_COPY, ROP_XOR, ROP_AND or ROP_OR. Source and target may be the same object, the areas should then not overlap.
```

### `GpuI915.Compute(_, base, temp, work, index, focus counter, slot, value, unit)`

*method*  ·  prepare `$base@Output, $temp@Size, $work@Groups, $index@Stage`

```text
══════════════════════════════════════════════════════════════════════════════════════════════
Stage 6: computing on the execution units (EU) of the card
══════════════════════════════════════════════════════════════════════════════════════════════
Compute: starts a compute program (kernel) on the execution units and waits for the end.
$base = handle of the output buffer, $temp = its size in bytes (multiple of 32), $work = number of groups,
$index = level: 0 full kernel, 1 only build the pipeline (no walker), 2 walker with a kernel that only ends the thread.
Every group is one thread (SIMD8) and writes 32 bytes: eight times the number (group number + 1000) at byte (32 times group number).
Output buffer: at least 32 times the number of groups in bytes. The kernel (six EU instructions) is ready-encoded in the batch object.
carry = 0: $counter = errno (22 = the kernel rejected the batch, 62 = time ran out, the card hangs or computes wrongly).
```

### `GpuI915.Mix(_, base, temp, work, index, focus counter, slot, value, unit)`

*method*  ·  prepare `$base@Input, $temp@Output, $work@Count, $index@Rounds`

```text
══════════════════════════════════════════════════════════════════════════════════════════════
Stage 7: vector computing on the EU (read, compute, write)
══════════════════════════════════════════════════════════════════════════════════════════════
Mix: the GPU reads $work 32-bit numbers from the input object, mixes every number in $index rounds and writes them into the output object.
$base = handle of the input, $temp = handle of the output, $work = numbers (multiple of 8, at least 8), $index = rounds (1 to 16).
One round: x = x + 0x9E3779B9; x = x xor (x shl 13); x = x xor (x shr 17); x = x xor (x shl 5)  (32 bits, unsigned).
Every group is one thread (SIMD8) and handles eight numbers. Reading and writing through the data port (OWORD block).
Both objects must have at least 4 times $work bytes. carry = 0: $counter = 22 for wrong values, otherwise errno as in Submit.
```

## Example

Open the graphics, read the chip ID. Compiled; run here only up to the error message `no Intel graphics` (no Intel GPU in this environment).

```
import <Basic.ibyt>
import <Sys.ibyt>
import <GpuI915.ibyt>

Start{
    // open the Intel graphics and read the chip ID
    call GpuI915.Open(=)
    goto_flag not_carry Failed

    $base@Param: 4                                    // PARAM_CHIPSET_ID
    prepare $base@Param
    call GpuI915.Param(=)
    $base@Number: $counter@ChipId
    prepare $base@Number
    call Basic.PrintHex(keep base, item, admin)

    call GpuI915.Close(=)
    exit

    ->Failed->
        // $counter = errno (1/13 = no rights on the render node)
        $pBase@Text: "no Intel graphics\n"
        prepare $base@Text
        call Basic.Print(keep base, item, admin)
}
```

## Use in a program (let the GPU write a number and read it back)

The smallest real job: an object on the card, the GPU writes 12345 into it with `Store`, the CPU reads it back with `Read`. Everything that follows (blitter, compute, Mix) uses the same pattern: allocate, hand over, wait, read. Compiled; the GPU path was not run for this document (hardware tests: see Overview). Without an Intel GPU it prints `no Intel graphics or error`.

```
import <Basic.ibyt>
import <Sys.ibyt>
import <GpuI915.ibyt>

byte Back[16]                                      // the number comes back here

Start{
    call GpuI915.Open(_, base, temp, work, index, focus counter, slot, value, unit)
    goto_flag not_carry Failed↓

    prepare $base: 4096                              // an object of 4096 bytes on the card
    call GpuI915.Alloc(_, base, temp, work, index, focus counter, slot, value, unit)
    goto_flag not_carry Failed↓
    $peta: $counter                                  // the handle waits in peta (the GpuI915 methods do not list it)

    $base: $peta                                // the GPU writes 12345 at byte 8
    prepare $base, $work: 12345, $index: 8
    call GpuI915.Store(_, base, temp, work, index, focus counter, slot, value, unit)
    goto_flag not_carry Failed↓

    $base: $peta                                // read the object back to the CPU
    prepare $base, $pTemp: Back, $work: 4, $index: 8
    call GpuI915.Read(_, base, temp, work, index, focus counter, slot, value, unit)
    goto_flag not_carry Failed↓
    $pTemp: Back
    $base: int32 $pTemp[0]
    prepare $base
    call Basic.PrintInt(keep base, item, admin)      // 12345: the GPU wrote it

    $base: $peta
    prepare $base
    call GpuI915.Free(_, base, temp, work, index, focus counter, slot, value, unit)
    call GpuI915.Close(_, base, temp, work, index, focus counter, slot, value, unit)
    goto Stop↓
    ->Failed
    prepare $pBase: "no Intel graphics or error\n"
    call Basic.Print(keep base, item, admin)
    ->Stop
}
```

## Pitfall

`Alloc` rounds up to 4096 bytes; an output buffer that is smaller than the job needs (32 bytes per group for `Compute`, 4 bytes per number for `Mix`) is written beyond its end: the sizes are not checked everywhere.
Error 62 means the card hangs or computes wrongly: the kernel resets it after a few seconds, so start the next job only after that. Error 22 on `Submit` is the command checker of the kernel: a wrong field in a batch of your own.
Programs that should run on every computer use `Vulkan` instead; GpuI915 only runs on Haswell.
