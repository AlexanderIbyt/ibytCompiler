# ibyt – Library

Each module has its own description here (`Name.md`) with all public methods, register lists and notes. Include with `import <Name.ibyt>`.

| Module | Purpose | public methods |
|---|---|---|
| [Acpi](Acpi.md) | find and read the ACPI tables of the BIOS: number of processor cores (only with ibyt_bare and ibyt_app). | 3 |
| [Ahci](Ahci.md) | SATA disks through AHCI as drives 0xD8–0xDF in Disk, also after Efi.Boot (ibyt_bare, ibyt_app, ibyt_efi). | 2 |
| [Ai](Ai.md) | small self-learning decision maker (tabular Q-learning) with reward table, skill throttling and learning on/off; also on BareMetal. | 10 |
| [AiFile](AiFile.md) | save and load the brain of Ai as a file (Linux). | 2 |
| [Args](Args.md) | read the command line. | 2 |
| [Array](Array.md) | array access as elements: Array.Get, Array.Set (Array.ele, no module behind it). | 2 |
| [Ascii](Ascii.md) | standard ASCII characters (0–127) as defines | 0 |
| [Auth](Auth.md) | users, passwords and sessions for small web servers (salted PBKDF2 keys, users.dat, cookie sessions). | 6 |
| [Ball](Ball.md) | three bouncing balls for the terminal demo (elements Ball.Init, Ball.Update). | 2 |
| [Basic](Basic.md) | small helper methods. | 26 |
| [BasicBare](BasicBare.md) | like Basic, but for ibyt_bare (no operating system, no syscalls). | 30 |
| [Bios](Bios.md) | arbitrary BIOS calls (INT n) from 64-bit mode (only with ibyt_bare and ibyt_app). | 5 |
| [Bms](Bms.md) | files and information from ibytBMS for apps: read and write files without bringing the drivers along (only with ibyt_app, ibytBMS 0.41). | 14 |
| [Build](Build.md) | starts nasm and ld automatically | 2 |
| [Clock](Clock.md) | Time, speaker and randomness for BareMetal games, plus the CPU time stamp counter (only with ibyt_bare and ibyt_app). | 8 |
| [Console](Console.md) | the standard module for text in the terminal (Linux): clear screen, set cursor, colors, read lines, single keys without waiting. | 14 |
| [ConsoleGfx](ConsoleGfx.md) | console games: dot graphics (one dot = 2 characters wide), sprites, keyboard without waiting. | 20 |
| [Db](Db.md) | small database with tables and typed columns (flag, int, time, float, text), journal file data.db, CSV export and import (Linux). | 28 |
| [Disk](Disk.md) | read and write sectors, find drives (with ibyt_bare and ibyt_app). | 7 |
| [Dns](Dns.md) | resolve names: "example.org" -> IP address (Linux only, without libc, through Net). | 3 |
| [Efi](Efi.md) | text, keyboard, screen (GOP) and handover to the own drivers (Boot) for UEFI programs (only with ibyt_efi). | 8 |
| [EfiDisk](EfiDisk.md) | drives of the UEFI firmware as drives 0xC0–0xCF in Disk, only before Efi.Boot (only with ibyt_efi). | 1 |
| [ExFat](ExFat.md) | read files from exFAT drives (large USB sticks and SD cards; with ibyt_bare and ibyt_app). | 14 |
| [Fat](Fat.md) | read files from FAT drives (FAT12, FAT16, FAT32; with ibyt_bare and ibyt_app). | 17 |
| [FatWrite](FatWrite.md) | save files and folders to FAT drives: Save, Mkdir, Delete (FAT12, FAT16, FAT32; with ibyt_bare and ibyt_app). | 3 |
| [Float](Float.md) | floating-point numbers: check and normalize text | 1 |
| [Fs](Fs.md) | check, delete and rename files and directories (Linux only, builds on Sys). | 8 |
| [Game](Game.md) | building blocks for BareMetal games: frame clock, keys, tile sheet and sprites, tile map, collision (graphics only; ibyt_bare and ibyt_app). | 13 |
| [Gfx](Gfx.md) | drawing in graphics mode: pixels, rectangles, lines, text (only with ibyt_bare and ibyt_app; 32 bits per pixel). | 12 |
| [GpuI915](GpuI915.md) | Intel graphics (i915) through the kernel: memory objects, blitter, compute and Mix on the execution units (Linux only, Intel Haswell). | 17 |
| [Hda](Hda.md) | Intel HD Audio sound card: tones and sound data through the analog output (only with ibyt_bare and ibyt_app). | 15 |
| [Heap](Heap.md) | memory at run time (Linux, mmap/munmap, without libc) | 4 |
| [Http](Http.md) | HTTP/1.1 client and small server (Linux only, without libc, through Net and Dns). | 11 |
| [Input](Input.md) | key state for BareMetal games, independent of the frame rate (only ibyt_bare; needs Keyboard and Clock). | 6 |
| [IO](IO.md) | read and write files, collect text in a buffer (Linux, system calls) | 15 |
| [IOBare](IOBare.md) | output for ibyt_bare (without an operating system) | 7 |
| [Keyboard](Keyboard.md) | PS/2 and USB keyboard without an operating system (only with ibyt_bare, use together with BasicBare). | 5 |
| [Math](Math.md) | integer, bit and float math | 45 |
| [Mem](Mem.md) | memory blocks (binary data, 0 bytes belong to it; for strings there is String). | 1 |
| [Memmap](Memmap.md) | read the memory map of the BIOS (only with ibyt_bare and ibyt_app). | 7 |
| [Net](Net.md) | networking: TCP and UDP, client and server, IPv4 and IPv6 (Linux only, through the system calls, without libc). | 20 |
| [Ntfs](Ntfs.md) | read files from NTFS drives (Windows format; with ibyt_bare and ibyt_app). | 14 |
| [Number](Number.md) | small number operations for element chains: Add, Sub, Mul, Min, Max (Number.ele). | 5 |
| [Nvme](Nvme.md) | NVMe SSDs as drives 0xD0–0xD7 in Disk, also after Efi.Boot (ibyt_bare, ibyt_app, ibyt_efi). | 2 |
| [Paging](Paging.md) | make all of main memory and PCI registers reachable: MapAll, Pool, MapMmio, MapPci, Wc (ibyt_bare, ibyt_app, ibyt_efi after Efi.Boot). | 5 |
| [Pci](Pci.md) | find PCI devices and read and write their configuration (only with ibyt_bare and ibyt_app). | 3 |
| [Play](Play.md) | game management for tile games on BareMetal: key steering, game tick, smooth movement and drawing the map (changes only). | 25 |
| [Ram](Ram.md) | use all the RAM with heap: Ram.All (ibyt_bare and ibyt_app). | 1 |
| [Rtc](Rtc.md) | real time clock of the PC (CMOS) for BareMetal (only with ibyt_bare and ibyt_app). | 1 |
| [Sha256](Sha256.md) | SHA-256 fingerprints and password keys (PBKDF2-HMAC-SHA256). | 2 |
| [Sort](Sort.md) | sorting and searching (heapsort: always O(n log n), needs no extra memory). | 5 |
| [Sound](Sound.md) | simple tones and melodies (Linux, through the player aplay) | 4 |
| [Storage](Storage.md) | internal drives in one call: starts Nvme and Ahci, first drive, count (ibyt_bare, ibyt_app, ibyt_efi). | 4 |
| [String](String.md) | functions for 0-terminated byte strings (ASCII). | 25 |
| [Sys](Sys.md) | thin layer over the Linux system calls (Linux only, not for ibyt_bare). | 33 |
| [Table](Table.md) | small key-value table in memory: build, sort, search (heapsort + binary search). | 8 |
| [Time](Time.md) | Unix time, date, time of day, weekday and formatting. | 14 |
| [Timer](Timer.md) | time measurement: CPU ticks and nanoseconds | 3 |
| [Trap](Trap.md) | watchpoint: halts the computer when the program writes or reads a chosen variable (only with ibyt_bare and ibyt_trap). | 2 |
| [Usb](Usb.md) | find and start USB 3 controllers (xHCI), detect devices, use USB storage as drives and a USB keyboard (only with ibyt_bare and ibyt_app). | 11 |
| [Vbe](Vbe.md) | set the graphics mode of the graphics card (VESA BIOS Extensions; only with ibyt_bare and ibyt_app). | 13 |
| [Vulkan](Vulkan.md) | GPU computing through the system library libvulkan.so.1: devices, buffers, the Mix task (Linux, any card with a Vulkan driver). | 7 |
| [Web](Web.md) | a tiny web server: listen, accept visitors, answer with pages, read form fields and header lines (Linux only, without libc). | 5 |
| [World](World.md) | large tile map for BareMetal games: camera follows a point, only the visible section is drawn, obstacles can be queried. | 12 |
