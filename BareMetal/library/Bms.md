# Bms — files and information from ibytBMS (ibyt_app only)

An app runs under ibytBMS. ibytBMS already knows the drive, the partition and the file system the app was started from. `Bms` hands that on: the app reads and writes files **without** bringing `Disk`, `Fat`, `ExFat`, `Ntfs`, `FatWrite` or `Usb` along. Nothing here is a must: an app may still use the hardware itself.

Needs `ibyt_app` and ibytBMS 0.41 or later. Design: Ibyt-187.

## How it works

ibytBMS writes a table of entry points at 0x4D00 before it starts the app: the marker `IBMS`, the version of the interface, the number of entries, then 8 bytes per entry. Every method of `Bms` reads its entry and jumps to it. The numbers of the entries never change, new ones are only added at the end. An app built today therefore runs under later ibytBMS versions.

Without ibytBMS (no table) or with an entry that does not exist, a method ends with Carry = 0 and error 99.

## Information

```
call Bms.Present(_)                  → Carry = 1: ibytBMS is there and has the table
call Bms.Version(focus counter)      → $counter = version of the interface (1)
call Bms.RamMax(focus counter)       → $counter = bytes of RAM this app can take at most
```

`RamMax` is about what `Ram.All` hands to the heap: all usable RAM from the start of the free memory (behind the program) to the end of every area of the memory map.

## Files

One partition is mounted: the one the app was started from (`run 1.1:/t.app` → drive 1, partition 1). One file and one folder can be open at a time.

```
prepare $pBase: "/data/note.txt" call Bms.Open(keep base, keep work, keep temp, focus counter, item)
        → Carry = 1: $counter = size. Carry = 0: $counter = error
prepare $pTemp: buffer, $work: count call Bms.Read(keep base, keep work, keep temp, focus value, focus unit, focus counter, item, admin)
        → Carry = 1: $counter = bytes read (0 at the end)
prepare $base: position call Bms.Seek(keep base, focus counter)     → $counter = new position
call Bms.Size(focus counter)                                         → $counter = size of the open file

prepare $pBase: "/data" call Bms.DirOpen(keep base, keep work, keep temp, focus counter, item)
call Bms.DirNext(keep base, keep work, keep temp, focus value, focus unit, focus counter)
        → Carry = 1: $counter = size, $value = first cluster, $unit = attributes (bit 4 folder, bit 0 read only)
call Bms.Name(focus base)            → $pBase = name of the last entry (0-terminated)
call Bms.Label(focus base)           → $pBase = name of the drive

prepare $pBase: path, $pTemp: data, $work: bytes call Bms.Save(keep base, keep work, keep temp, keep value, keep unit, focus counter, item, admin)
prepare $pBase: path call Bms.Delete(keep base, keep work, keep temp, keep value, keep unit, focus counter, item)
prepare $pBase: path call Bms.Mkdir(keep base, keep work, keep temp, keep value, keep unit, focus counter, item, admin)
```

`Open`, `Read`, `Seek`, `Size`, `DirOpen`, `DirNext`, `Name` and `Label` work on FAT, exFAT and NTFS. `Save`, `Delete` and `Mkdir` work only on FAT; on exFAT and NTFS they end with Carry = 0 and error 16. After `Save`, `Delete` and `Mkdir` no file and no folder is open any more.

## Errors

Like `Fat` and `FatWrite`: 1 read error, 2 not found, 3 wrong kind (file instead of folder or the other way round), 8 nothing mounted or no file open, 9 cluster chain damaged, 10 disk full, 11 write error, 12 folder full, 13 name not allowed, 14 write-protected, 15 short name taken, 30 exFAT or NTFS could not be mounted.

New: **16** this drive is read only (exFAT, NTFS), **99** no ibytBMS or no such entry.

## Notes

- Paths with `/` or `\`, upper and lower case do not matter. Buffers must be below 1 GiB.
- The methods change only their output registers and rax, rcx, rdx, rsi, rdi, r11.
- An app started from a program directory of ibytBMS (not from a FAT path) has nothing mounted; `Bms.Open` then gives an error.
- **Use `Bms` or `Disk`, not both.** An app that imports `Disk` (also through `Fat`, `FatWrite`, `ExFat` or `Ntfs`) copies its own BIOS call to 0x8000 and overwrites a part of ibytBMS. The `Bms` entries stop working then.
- Not yet tested on real hardware.

## Test

`bmstest` (FAT): writes `/BMSTEST.TXT`, opens, reads, seeks, makes a folder, lists the root, opens a missing file (error 2), deletes both, and checks that the file is gone. `bmsro` (exFAT and NTFS): reads `/small.txt`, lists the root, and checks that Save, Delete and Mkdir are refused with error 16. All checks pass in QEMU (512 MiB); `fsck.fat` finds no error afterwards.
