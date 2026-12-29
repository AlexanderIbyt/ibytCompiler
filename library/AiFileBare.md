# AiFileBare

**Save and load the brain of Ai.ibyt as a file on BareMetal (ibytBMS apps).**

## Include

```
import <Ai.ibyt>
import <Bms.ibyt>
import <AiFileBare.ibyt>
```

Call: `call AiFileBare.Method(...)`. Needs `ibyt_app` (ibytBMS 0.41 or later). No system calls: the file goes through `Bms`, so it is read from and written to the partition the app was started from. In the BMS compiler the same file is installed under the name `AiFile.ibyt` (module `AiFile`), so one source runs on Linux and on BMS with only the `import` of `Bms.ibyt` added.

## Methods

```text
Save:  prepare $pBase: Brain, $pTemp: "/ghost.ai" call AiFileBare.Save(keep base, keep temp, focus _, item, admin)     carry = 1: saved
Load:  prepare $pBase: Brain, $pTemp: "/ghost.ai" call AiFileBare.Load(keep base, keep temp, focus _, item, admin)     carry = 1: loaded
```

Same behaviour and the same file format as `AiFile` (Linux): (80 + states * actions) * 8 bytes. Load needs a brain prepared with `Ai.Init` for the same number of states and actions; otherwise carry = 0 and the brain stays as it was. Load keeps the settings of the program (learning on/off, skill, ...).

## Notes

- The path starts with a slash. Only FAT drives can be written (`Bms.Save`); exFAT and NTFS can only be read.
- On FAT the file name is stored in upper case (`/ghost.ai` -> `GHOST.AI`); lookup ignores case.
- Do not use it together with `Disk` (see `Bms.md`).
- Changes: rax, rcx, rdx, rsi, rdi, r11.
- Not tested on real hardware.

## Test

`apps/aifiletest`: trains a small brain, saves it, loads it into a second brain, loads a file with a different number of states (refused) and a missing file (refused). Tested in QEMU (ibytBMS 0.45): all four checks pass; the saved file has the header `IAI1`, 3 states, 8 actions, 832 bytes, and the Linux `AiFile.Load` reads it with the same Q-values.
