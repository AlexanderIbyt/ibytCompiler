# Vulkan

**GPU computing through the system library `libvulkan.so.1` (Linux; every card with a Vulkan driver, also software such as `llvmpipe`).**

## Include

```
import <Basic.ibyt>
import <Vulkan.ibyt>
```

`extern "libvulkan.so.1"` is already in the library; the program does not have to write anything else. The program is linked dynamically and needs `libvulkan1` and the driver of the card on the computer (Ubuntu: `sudo apt install libvulkan1 mesa-vulkan-drivers`).

## Overview

```text
Purpose:    Let the graphics card (or a software renderer) calculate many numbers at once. In contrast to GpuI915 (kernel directly, Intel Haswell only), Vulkan talks to the loader,
            so every card with a Vulkan driver can be reached (Intel, AMD, NVIDIA, llvmpipe).
Flow:       Init (load Vulkan, count the devices) -> DeviceInfo (name and type of a device) -> Select (choose a device) -> Alloc (buffers) -> Pointer (address for the CPU)
            -> fill the input -> Mix (the GPU calculates, waits for the end) -> Pointer of the result buffer -> read -> Close.
Task:       Mix is the only task today: for each number x, per round: x = x + 0x9E3779B9; x ^= x << 13; x ^= x >> 17; x ^= x << 5 (32 bit). The same as GpuI915.Mix.
            Numbers: 1 to 4 194 240 (at most 65535 groups of 64), rounds 1 to 16.
Buffers:    visible to CPU and GPU and coherent: the CPU reads and writes through the address of Pointer, without a copy. At most 8 buffers.
Errors:     Carry = 0, $counter = error number: 1 to 255 is the Vulkan result without sign (9 = VK_ERROR_INCOMPATIBLE_DRIVER, 3 = out of memory, ...);
            1000 no Vulkan device, 1001 invalid device number, 1002 no compute queue, 1003 no visible memory, 1004 too many buffers (at most 8), 1005 wrong handles or values.
Type:       DeviceInfo gives $counter: 1 integrated GPU, 2 discrete GPU, 3 virtual GPU, 4 CPU/software.
Tested:     Linux (Ubuntu 24.04) with the software driver lavapipe (llvmpipe, Mesa 25.2): 1 device, 1024 numbers, 1 round: all 1024 results equal the calculation on the CPU.
            Earlier: Intel HD 4600 (Haswell, driver hasvk), 2026-11-01, correct result, 1 round 1838 us, 16 rounds 7207 us (see ibyt-67).
```

## Methods

### `Vulkan.Init(_, base, temp, work, index, focus counter, slot, value, unit, item, admin, keep peta)`

*method*

```text
Init: loads Vulkan, creates an instance and counts the devices. Result: $counter = number (1 to 8).
```

### `Vulkan.DeviceInfo(_, base, focus temp, focus work, index, focus counter, slot, item, admin, keep peta)`

*method*  ·  prepare `$base@Number`

```text
DeviceInfo: $base = device number (0 to number-1). Result: $counter = type (1 integrated, 2 discrete, 3 virtual, 4 CPU),
$work = vendor ID, $temp = pointer to the name (null-terminated, valid until the next DeviceInfo).
```

### `Vulkan.Select(_, base, temp, work, index, counter, slot, value, unit, item, admin, keep peta)`

*method*  ·  prepare `$base@Number`

```text
Select: chooses the device $base, creates device, queue, shader, pipeline and command buffer.
```

### `Vulkan.Alloc(_, base, temp, work, index, focus counter, slot, value, unit, item, admin, keep peta)`

*method*  ·  prepare `$base@Bytes`

```text
Alloc: creates a buffer with $base bytes, visible for CPU and GPU (and mapped in by the CPU). Result: $counter = handle (1 to 8).
```

### `Vulkan.Pointer(_, base, temp, work, index, focus counter, slot, value, unit)`

*method*  ·  prepare `$base@Handle`

```text
Pointer: $base = handle. Result: $counter = address of the buffer in the memory of the CPU.
```

### `Vulkan.Mix(_, base, temp, work, index, counter, slot, value, unit, item, admin, keep peta)`

*method*  ·  prepare `$base@Input, $temp@Output, $work@Count, $index@Rounds`

```text
Mix: mixes $work numbers from buffer $base into buffer $temp, $index rounds (1 to 16). Waits for the end.
Numbers: 1 to 4194240 (upper limit 65535 groups of 64). The buffers need at least 4 bytes per number (not checked).
```

### `Vulkan.Close(_, base, item, admin, keep peta)`

*method*

```text
Close: releases the Vulkan instance (the objects below it are cleaned up by the operating system at exit).
```

## How it is built
- `LoadFns` fetches the functions through `vkGetInstanceProcAddr` into a table; `Cf` calls them with the arguments from the field `Arg` (C calling convention, stack aligned; six arguments in registers, two on the stack). Only one `extern` is needed in the source text.
- The Vulkan structures are built in the work field `Sc` with `Poke32`/`Poke64`/`PokeP`; the byte offsets are in the comments (Vulkan specification 1.0, x86-64).
- The compute shader (SPIR-V, 511 words) is in `LoadShader` as assignments; source `tools/vulkan/mix.comp`, generated with `glslangValidator`.
- Only the instance is cleaned up (`Close`); buffers, pipeline and devices are freed by the operating system on exit.

## Limits
- At most 8 devices, 8 buffers, one task (`Mix`). Custom shaders are not planned yet (the field `Spirv` is fixed).
- No check of the buffer lengths against the amount of numbers.
- The Haswell driver `hasvk` (Mesa) reports "Haswell Vulkan support is incomplete". Compute ran anyway: hardware test on Intel HD 4600 (2026-11-01) with the correct result, 1 round 1838 µs, 16 rounds 7207 µs (see ibyt-67).
- On systems without Vulkan the program does not start (loader: "cannot open shared object file").


## Example

A larger test with timing is `apps/vkvec/Main.ibyt` (device list, then 1 048 576 numbers with 1 and 16 rounds: GPU against CPU scalar and SSE2, with time and comparison; not run for this document).

Load Vulkan, show the devices, let the GPU mix 1024 numbers and show the result for the number 5. Compiled and run on Linux with lavapipe: `1 device(s): llvmpipe (LLVM 20.1.2, 256 bits)` and `0x5110A6FE`, the same value as the calculation on the CPU.

```
import <Basic.ibyt>
import <Vulkan.ibyt>

define N: 1024                                     // numbers for the GPU

Start{
    call Vulkan.Init(_, base, temp, work, index, focus counter, slot, value, unit, item, admin, keep peta)
    goto_flag not_carry NoVulkan↓
    $base: $counter
    prepare $base
    call Basic.PrintInt(keep base, item, admin)      // number of devices
    prepare $pBase: " device(s): "
    call Basic.Print(keep base, item, admin)

    prepare $base: 0                                 // device 0: show its name
    call Vulkan.DeviceInfo(_, base, focus temp, focus work, index, focus counter, slot, item, admin, keep peta)
    goto_flag not_carry NoVulkan↓
    $base: $temp                                     // the name of the device
    prepare $base
    call Basic.Print(keep base, item, admin)
    prepare $base: 10
    call Basic.PrintChar(keep base, item, admin)

    prepare $base: 0                                 // use device 0
    call Vulkan.Select(_, base, temp, work, index, counter, slot, value, unit, item, admin, keep peta)
    goto_flag not_carry Failed↓
    prepare $base: 4096                              // buffer for the input: 1024 numbers
    call Vulkan.Alloc(_, base, temp, work, index, focus counter, slot, value, unit, item, admin, keep peta)
    goto_flag not_carry Failed↓
    $peta: $counter                                  // input handle waits in peta (Vulkan calls keep it, the driver changes all others)
    prepare $base: 4096                              // buffer for the result
    call Vulkan.Alloc(_, base, temp, work, index, focus counter, slot, value, unit, item, admin, keep peta)
    goto_flag not_carry Failed↓
    $counter <<: 8                                   // output handle in the next byte of peta
    $peta |: $counter

    $base: $peta
    $base &: 255
    prepare $base
    call Vulkan.Pointer(_, base, focus counter, index, slot, temp, unit, value, work)
    $pBase: $counter
    $index: 0
    ->Fill
        int32 $pBase[$index]: $index
        $index++
        compare ($index < N) goto_true Fill↑

    $base: $peta
    $base &: 255
    $temp: $peta
    $temp >>: 8
    prepare $base, $temp, $work: N, $index: 1        // the GPU mixes every number in 1 round
    call Vulkan.Mix(_, base, temp, work, index, counter, slot, value, unit, item, admin, keep peta)
    goto_flag not_carry Failed↓

    $base: $peta
    $base >>: 8
    prepare $base
    call Vulkan.Pointer(_, base, focus counter, index, slot, temp, unit, value, work)
    $pBase: $counter
    $index: 5                                        // result for the number 5
    $counter: int32 $pBase[$index]
    $base: $counter
    prepare $base
    call Basic.PrintHex(keep base, item, admin)
    prepare $pBase: "\n"
    call Basic.Print(keep base, item, admin)

    call Vulkan.Close(_, base, item, admin, keep peta)
    goto Stop↓
    ->NoVulkan
    ->Failed
    prepare $pBase: "Error\n"
    call Basic.Print(keep base, item, admin)
    ->Stop
}
```

## Use in a program (calculate on the GPU and check on the CPU)

A program that hands a big calculation to the GPU checks the first run against the same calculation on the CPU, as a test of the driver and the card. Compiled and run with lavapipe: `0 of 1024 results differ`. (The device name and number are the same as above.)

```
import <Basic.ibyt>
import <Vulkan.ibyt>

define N: 1024                                     // numbers for the GPU

Start{
    call Vulkan.Init(_, base, temp, work, index, focus counter, slot, value, unit, item, admin, keep peta)
    goto_flag not_carry NoVulkan↓
    $base: $counter
    prepare $base
    call Basic.PrintInt(keep base, item, admin)      // number of devices
    prepare $pBase: " device(s): "
    call Basic.Print(keep base, item, admin)

    prepare $base: 0                                 // device 0: show its name
    call Vulkan.DeviceInfo(_, base, focus temp, focus work, index, focus counter, slot, item, admin, keep peta)
    goto_flag not_carry NoVulkan↓
    $base: $temp                                     // the name of the device
    prepare $base
    call Basic.Print(keep base, item, admin)
    prepare $base: 10
    call Basic.PrintChar(keep base, item, admin)

    prepare $base: 0                                 // use device 0
    call Vulkan.Select(_, base, temp, work, index, counter, slot, value, unit, item, admin, keep peta)
    goto_flag not_carry Failed↓
    prepare $base: 4096                              // buffer for the input: 1024 numbers
    call Vulkan.Alloc(_, base, temp, work, index, focus counter, slot, value, unit, item, admin, keep peta)
    goto_flag not_carry Failed↓
    $peta: $counter                                  // input handle waits in peta (Vulkan calls keep it, the driver changes all others)
    prepare $base: 4096                              // buffer for the result
    call Vulkan.Alloc(_, base, temp, work, index, focus counter, slot, value, unit, item, admin, keep peta)
    goto_flag not_carry Failed↓
    $counter <<: 8                                   // output handle in the next byte of peta
    $peta |: $counter

    $base: $peta
    $base &: 255
    prepare $base
    call Vulkan.Pointer(_, base, focus counter, index, slot, temp, unit, value, work)
    $pBase: $counter
    $index: 0
    ->Fill
        int32 $pBase[$index]: $index
        $index++
        compare ($index < N) goto_true Fill↑

    $base: $peta
    $base &: 255
    $temp: $peta
    $temp >>: 8
    prepare $base, $temp, $work: N, $index: 1        // the GPU mixes every number in 1 round
    call Vulkan.Mix(_, base, temp, work, index, counter, slot, value, unit, item, admin, keep peta)
    goto_flag not_carry Failed↓

    $base: $peta
    $base >>: 8
    prepare $base
    call Vulkan.Pointer(_, base, focus counter, index, slot, temp, unit, value, work)
    $pTemp: $counter
    $index: 0
    $unit: 0                                         // number of wrong results
    ->Check
        $base: $index                                // x = number + 0x9E3779B9
        $base +: 0x9E3779B9
        $base &: 0xFFFFFFFF
        $work: $base                                 // x ^= x << 13
        $work <<: 13
        $work &: 0xFFFFFFFF
        $base ^: $work
        $work: $base                                 // x ^= x >> 17
        $work >>: 17
        $base ^: $work
        $work: $base                                 // x ^= x << 5
        $work <<: 5
        $work &: 0xFFFFFFFF
        $base ^: $work
        $value: int32 $pTemp[$index]                 // the result of the GPU
        compare ($value = $base) goto_true Same
        $unit++
        ->Same
        $index++
        compare ($index < N) goto_true Check↑
    $base: $unit
    prepare $base
    call Basic.PrintInt(keep base, item, admin)
    prepare $pBase: " of 1024 results differ\n"
    call Basic.Print(keep base, item, admin)

    call Vulkan.Close(_, base, item, admin, keep peta)
    goto Stop↓
    ->NoVulkan
    ->Failed
    prepare $pBase: "Error\n"
    call Basic.Print(keep base, item, admin)
    ->Stop
}
```

## Pitfall

On a computer without Vulkan the program does not start at all (the loader says "cannot open shared object file"); with the library but without a driver `Init` fails with 1000. The buffers must hold at least 4 bytes per number: this is not checked, a buffer that is too small is overwritten.
`Close` only frees the instance; call `Alloc` for all buffers before `Mix` and keep the handles packed in `peta` (the Vulkan calls keep it; every other register, xmm included, is changed by the driver). The name from `DeviceInfo` is valid only until the next `DeviceInfo`: print it at once.
