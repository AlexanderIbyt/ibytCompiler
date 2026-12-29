# IO

**Read and write files, collect text in a buffer (Linux, system calls)**

## Include

```
import <IO.ibyt>
```

Call: `call IO.Method(...)` (register lists and effects are given at the methods below).

## Overview

```text
Purpose:    Open, read and close a file, create folders, examine path and file name.
            Plus output to a file: FPrint* write directly, AddBuf* collect text in a buffer,
            SetBuf writes the buffer to the open file.
Usage:  IO.ioPub64.FilePathAdr: pointer to the path   set IO.ioPub32.Flag / IO.ioPub32.Mode   call IO.Open(_, item, admin)
            IO.Source = content that was read (0-terminated, at most MAX_BYTES). Open, Read: Carry = 1 means error.
Notes:      MAX_BYTES is the largest file the compiler reads in as source text.
            The methods are asm methods: they change only their documented registers.
```

## Methods

### `IO.Open(_, item, admin)`

*asm method*

```text
Open: opens the file whose path is in IO.ioPub64.FilePathAdr, with the flags IO.ioPub32.Flag and the permissions IO.ioPub32.Mode (permissions only with O_CREAT).
Flags: 0 = read, 577 = write + create + truncate. Permissions: 420 = 0644. Carry = 1: error. Otherwise the fd is in IO.ioPub32.FileDescriptor.
```

### `IO.Open2(keep base, item, admin)`

*asm method*

```text
Open2: like Open, but the path (0-terminated) comes in $base instead of from FilePathAdr.
```

### `IO.Close(_, admin)`

*asm method*

```text
Close: closes the file opened with Open.
```

### `IO.Read(_, item, admin)`

*asm method*

```text
Read: reads the open file (at most MAX_BYTES) to IO.Source and appends a 0. IO.ioPub32.I32r = number of bytes read. Carry = 1: error.
```

### `IO.MakeDir(_, item, admin)`

*asm method*

```text
Prerequisite: IO.þFilePath points to the directory name
IO.þFilePath: "Debug"
   call IO.MakeDir(_, item, admin)          // create directory (if it does not exist)
```

### `IO.GetLength(_)`

*asm method*

```text
GetLength: counts the characters of the path in IO.ioPub64.FilePathAdr up to the 0 and stores the result in IO.ioPub8.FilePathLength.
```

### `IO.CheckEndsWith(_, keep base, unit)`

*asm method*

```text
CarryFlag if found: .ibyt, .mp3, .jpg
Endungen Interface: $þBase
The file must be read in beforehand
Or define þFilePath beforehand
```

### `IO.GetFileName(_, slot, value, unit)`

*asm method*

```text
GetFileName: splits the path in IO.ioPub64.FilePathAdr: the file name goes to IO.FileName (length in IO.ioPub8.FileNameLength), the folder part to IO.CleanPath.
```

### `IO.FPrint(keep base, item, admin)`

*asm method*

```text
r14 = pointer to text (null-terminated)
```

### `IO.FPrintInt(keep base, focus value, focus unit, item, admin)`

*asm method*

```text
r14 = number (int64, unsigned), is written as a decimal number
```

### `IO.FPrintChar(keep base, item, admin)`

*asm method*

```text
r14b = character
```

### `IO.AddBuf(keep base, item, admin)`

*asm method*

```text
r14 = pointer to text (null-terminated)
Copies to FileBuffer+position, up to the 0 byte.
Protection: if fewer than 1024 bytes are free, the buffer is written first (SetBuf).
So the buffer never overflows; a SetBuf at the end before Close remains mandatory.
```

### `IO.AddBufInt(keep base, focus unit, admin)`

*asm method*

```text
r14 = number (int64), is written as a decimal string into FileBuffer
```

### `IO.AddBufChar(keep base, item, admin)`

*asm method*

```text
AddBufChar: appends the character $base (lowest byte) to the file buffer. If it is full, it is written with SetBuf. $base is preserved.
```

### `IO.SetBuf(_, item, admin)`

*asm method*

```text
SetBuf: writes the collected text of the buffer to the open file and empties the buffer. Without content nothing happens.
```

## More methods

### `IO.CmpToTest(item, admin)`

*asm method*

```text
CmpToTest: turns the last written line "cmp REG, 0" into "test REG, REG" (same flags, shorter).
Only if the line is completely in the buffer and there is enough room; otherwise everything stays as it is.
```

## Example

Write a file and read it again (tested):

```
import <Basic.ibyt>
import <IO.ibyt>

Start{
    // write a file: flags 577 = O_WRONLY + O_CREAT + O_TRUNC, permissions 420 = 0644
    $pBase@Path: "/tmp/ibyt_demo.txt"
    IO.ioPub64.FilePathAdr: $base@Path
    IO.ioPub32.Flag: 577
    IO.ioPub32.Mode: 420
    call IO.Open(_, item, admin)
    goto_flag carry Failed

    $pBase@Text: "Hello file\n"
    prepare $base@Text
    call IO.FPrint(keep base, item, admin)
    call IO.Close(_, admin)

    // read a file: flag 0 = read only. The content is then in IO.Source, 0-terminated.
    $pBase@Path: "/tmp/ibyt_demo.txt"
    IO.ioPub64.FilePathAdr: $base@Path
    IO.ioPub32.Flag: 0
    IO.ioPub32.Mode: 0
    call IO.Open(_, item, admin)
    goto_flag carry Failed
    call IO.Read(_, item, admin)
    goto_flag carry Failed
    call IO.Close(_, admin)

    $pBase@Text: IO.Source
    prepare $base@Text
    call Basic.Print(keep base, item, admin)           // Hello file
    exit

    ->Failed->
        $pBase@Text: "Dateifehler\n"
        prepare $base@Text
        call Basic.Print(keep base, item, admin)
}
```
