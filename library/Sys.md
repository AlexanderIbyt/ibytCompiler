# Sys

**thin layer over the Linux system calls (Linux only, not for ibyt_bare).**

## Include

```
import <Sys.ibyt>
```

Call: `call Sys.Method(...)` (register lists and effects are given at the methods below).

## Overview

```text
Conventions:
  - The values for the system call come through prepare, in the order of the line before the method:
    fd or path into rdi, buffer into rsi, count into rdx. Example: prepare $work, $base, $temp  call Sys.Read(_, focus counter)
    (Open is the exception: the path is in $base, prepare gives flags and permissions.)
  - Result in $counter. carry = 1: success, $counter = result (fd, byte count, position).
                          carry = 0: error,  $counter = error number (errno, positive, e.g. 2 = ENOENT, 13 = EACCES).
  - rax is changed by the system call and therefore appears as `_` in the list.
    Scratch: rcx, rdx, rsi, rdi, r11. All other registers stay untouched (Linux preserves them across a system call).
```

## Methods

### `Sys.Open(_, focus counter)`

*asm method*  ·  Preparation: `prepare rsi, rdx, rdi`

```text
Open: opens a file or a directory.
rdi = path (0-terminated), prepare rsi = flags (O_*), rdx = access permissions (only with O_CREAT, e.g. 420 = 0644)
Result: $counter = fd
```

### `Sys.Close(_, focus counter)`

*asm method*  ·  Preparation: `prepare rdi`

```text
Close: closes the file rdi (fd). Result: carry.
```

### `Sys.Umount(_, focus counter)`

*asm method*  ·  Preparation: `prepare rsi, rdi`

```text
Umount: unmounts the file system at the path rdi (umount2). prepare rsi = flags (0 = normal).
Result: carry = 1 ok, carry = 0: $counter = error number (16 = EBUSY: still in use, 22 = not mounted).
```

### `Sys.Read(_, focus counter)`

*asm method*  ·  Preparation: `prepare rdx, rdi, rsi`

```text
Read: reads at most rdx bytes from the file rdi (fd) into the buffer rsi
prepare rdx = count. Result: $counter = bytes read (0 = end of file).
```

### `Sys.Read_Inline(_, focus counter)`

*asm-Codeblock*  ·  Preparation: `prepare rdx, rdi, rsi`

```text
See above
```

### `Sys.Write(_, focus counter)`

*asm method*  ·  Preparation: `prepare rdx, rdi, rsi`

```text
Write: writes rdx bytes from the buffer rsi to the file rdi (fd).
prepare rdx = count. Result: $counter = bytes written (can be smaller than rdx).
```

### `Sys.Seek(_, focus counter)`

*asm method*  ·  Preparation: `prepare rsi, rdx, rdi`

```text
Seek: sets the position of the file rdi (fd). prepare rsi = offset, rdx = SEEK_SET/SEEK_CUR/SEEK_END.
Result: $counter = new position (with SEEK_END and offset 0: the file size).
```

### `Sys.Ioctl(_, focus counter)`

*asm method*  ·  Preparation: `prepare rsi, rdi, rdx`

```text
Ioctl: prepare rsi = request, rdx = pointer to the argument. $base = fd.
```

### `Sys.Fsync(_, focus counter)`

*asm method*  ·  Preparation: `prepare rdi`

```text
Fsync: forces the file rdi (fd) to be written to the storage device.
```

### `Sys.GetEuid(_, focus counter)`

*asm method*

```text
GetEuid: effective user number of the program. 0 = root. Result: $counter.
```

### `Sys.Access(_, focus counter)`

*asm method*  ·  Preparation: `prepare rsi, rdi`

```text
Access: checks whether the path rdi is reachable. prepare rsi = mode (0 = exists, 4 = readable, 2 = writable, 1 = executable).
Result: carry = 1 yes, carry = 0: $counter = error number (2 = ENOENT: does not exist, 13 = EACCES).
```

### `Sys.Stat(_, focus counter)`

*asm method*  ·  Preparation: `prepare rdi, rsi`

```text
Stat: reads the properties of the file rdi into the buffer rsi (at least 144 bytes, struct stat).
st_mode is at byte 24 (4 bytes, type = bits 12 to 15: 4 = directory, 8 = file), st_size at byte 48 (8 bytes). Result: carry.
```

### `Sys.Unlink(_, focus counter)`

*asm method*  ·  Preparation: `prepare rdi`

```text
Unlink: deletes the file rdi (no directories). Result: carry, on error $counter = error number (2 = does not exist, 21 = is a directory).
```

### `Sys.Rmdir(_, focus counter)`

*asm method*  ·  Preparation: `prepare rdi`

```text
Rmdir: deletes the empty directory rdi. Result: carry, on error $counter = error number (39 = not empty, 20 = not a directory).
```

### `Sys.Mkdir(_, focus counter)`

*asm method*  ·  Preparation: `prepare rsi, rdi`

```text
Mkdir: creates the directory rdi. prepare rsi = access permissions (493 = 0755). Result: carry, on error $counter = error number (17 = already exists).
```

### `Sys.Rename(_, focus counter)`

*asm method*  ·  Preparation: `prepare rdi, rsi`

```text
Rename: renames rdi to $temp (or moves, within the same file system). If rsi already exists as a file, it is replaced.
Result: carry, on error $counter = error number (18 = other file system).
```

### `Sys.GetDents(_, focus counter)`

*asm method*  ·  Preparation: `prepare rdx, rdi, rsi`

```text
GetDents: reads directory entries (linux_dirent64) of the file rdi (fd) into the buffer rsi.
prepare rdx = buffer size. Result: $counter = bytes in the buffer (0 = no more entries).
Entry: d_ino 8 bytes, d_off 8 bytes, d_reclen 2 bytes (from offset 16), d_type 1 byte, then the name (0-terminated, from offset 19).
```

### `Sys.Socket(_, focus counter)`

*asm method*  ·  Preparation: `prepare rdi, rsi, rdx`

```text
Socket: creates a socket. prepare rdi = family (2 = IPv4, 10 = IPv6), rsi = type (1 = TCP, 2 = UDP), rdx = protocol (0).
Result: $counter = fd
```

### `Sys.Connect(_, focus counter)`

*asm method*  ·  Preparation: `prepare rdx, rdi, rsi`

```text
Connect: connects the socket rdi to the address rsi (sockaddr). prepare rdx = length of the address (16 or 28).
```

### `Sys.Bind(_, focus counter)`

*asm method*  ·  Preparation: `prepare rdx, rdi, rsi`

```text
Bind: binds the socket rdi to the address rsi. prepare rdx = length of the address.
```

### `Sys.Listen(_, focus counter)`

*asm method*  ·  Preparation: `prepare rsi, rdi`

```text
Listen: the socket rdi accepts connections. prepare rsi = queue (for example 128).
```

### `Sys.Accept(_, focus counter, item)`

*asm method*  ·  Preparation: `prepare rdi, rsi`

```text
Accept: waits for a connection at the listen socket rdi. Result: $counter = new fd.
rsi = buffer (at least 28 bytes) for the address of the peer, or 0. The connection is created with SOCK_CLOEXEC.
```

### `Sys.Send(_, focus counter)`

*asm method*  ·  Preparation: `prepare rdx, rdi, rsi`

```text
Send: sends rdx bytes from the buffer rsi over the socket rdi (no SIGPIPE: if the peer has closed, EPIPE comes).
prepare rdx = count. Result: $counter = bytes sent (can be smaller).
```

### `Sys.Recv(_, focus counter)`

*asm method*  ·  Preparation: `prepare rdx, rdi, rsi`

```text
Recv: receives at most rdx bytes from the socket rdi into the buffer rsi.
prepare rdx = count. Result: $counter = bytes received (0 = peer has closed).
```

### `Sys.SendTo(_, keep value, focus counter)`

*asm method*  ·  Preparation: `prepare rdx, rdi, rsi`

```text
SendTo: sends rdx bytes from rsi over the (UDP) socket rdi to the address that $value points to.
prepare rdx = count. The length of the address follows from the family (2 = 16 bytes, 10 = 28 bytes).
```

### `Sys.RecvFrom(_, keep value, focus counter)`

*asm method*  ·  Preparation: `prepare rdx, rdi, rsi`

```text
RecvFrom: receives at most rdx bytes from the (UDP) socket rdi into rsi; the sender address goes to $value (at least 28 bytes, or 0).
prepare rdx = count. Result: $counter = bytes received.
```

### `Sys.SetSockOpt(_, keep base, focus counter, item)`

*asm method*  ·  Preparation: `prepare rsi, rdx, rdi`

```text
SetSockOpt: sets an option on the socket rdi. base points to the value (4 bytes; for option 20/21 SO_RCVTIMEO/SO_SNDTIMEO a 16-byte timeval).
prepare rsi = Ebene (1 = SOL_SOCKET, 6 = TCP, 41 = IPv6), rdx = Option (2 SO_REUSEADDR, 20 SO_RCVTIMEO, 21 SO_SNDTIMEO, TCP 1 = TCP_NODELAY, IPv6 26 = V6ONLY).
```

### `Sys.GetSockName(_, focus counter)`

*asm method*  ·  Preparation: `prepare rdi, rsi`

```text
GetSockName: writes the own address of the socket rdi to rsi (at least 28 bytes). Result: $counter = length of the address.
```

### `Sys.Shutdown(_, focus counter)`

*asm method*  ·  Preparation: `prepare rsi, rdi`

```text
Shutdown: closes one direction of the socket rdi. prepare rsi = 0 read, 1 write, 2 both.
```

### `Sys.Poll(_, focus counter)`

*asm method*  ·  Preparation: `prepare rsi, rdx, rdi`

```text
Poll: waits for events. rdi points to an array of pollfd (8 bytes each: fd int32, events int16, revents int16).
prepare rsi = number of entries, rdx = waiting time in milliseconds (-1 = forever). Result: $counter = number of entries with an event (0 = time expired).
```

### `Sys.Exit(keep base, admin)`

*asm method*

```text
Exit: ends the program with the return value $base (0 = ok). The ibyt word `exit` always returns 0.
```

### `Sys.Chdir(_, focus counter)`

*asm method*  ·  Preparation: `prepare rdi`

```text
Chdir: changes into the directory rdi. Result: carry, on error $counter = error number.
```

### `Sys.ReadLink(_, focus counter)`

*asm method*  ·  Preparation: `prepare rdi, rsi, rdx`

```text
ReadLink: target of the symbolic link rdi into the buffer rsi (rdx = size; no 0 at the end).
Result: carry = 1: $counter = bytes written.  carry = 0: $counter = error number.
```

### `Sys.ReadFile(_, base, temp, work, focus counter)`

*method*

```text
ReadFile: reads a whole small file.
$base = path, $temp = buffer, $work = buffer size (at least 2; the end gets a 0, at most work - 1 bytes are read).
Result: carry = 1: $counter = bytes read, buffer 0-terminated.  carry = 0: $counter = errno.
```

### `Sys.ReadFull(_, base, temp, work, index, focus counter)`

*method*

```text
ReadFull: reads up to $work bytes from $base (fd) into the buffer $temp; repeats until everything is there or the file ends.
Result: carry = 1: $counter = bytes read (smaller than $work only at the end of the file).  carry = 0: $counter = errno.
```

### `Sys.ReadFull_Inline(_, base, temp, work, index, counter)`

*Codeblock*

```text
ReadFull_Inline: like ReadFull (reads exactly $work bytes from $base into $temp, repeats on partial reads), but as an inline block without call/ret.
Carry = 1: $counter = count. Carry = 0: error or end of file too early.
```

### `Sys.WriteFull(_, base, temp, work, index, counter)`

*method*

```text
WriteFull: writes exactly $work bytes from the buffer $temp to $base (fd).
Result: carry = 1: $counter = $work.  carry = 0: $counter = errno (5 = EIO, if the storage device accepts nothing more).
```

## Example

```
import <Sys.ibyt>

Start{
    // write 6 bytes to standard output (fd 1): rdx = count, rdi = fd, rsi = buffer
    $pBase@Text: "Hello\n"
    $work@Count: 6
    prepare $work@Count, 1, $pBase@Text
    call Sys.Write(_, focus counter)
    goto_flag not_carry Failed
    exit

    ->Failed->
        // $counter = error number (errno)
}
```
