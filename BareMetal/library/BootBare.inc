; ══════════════════════════════════════════════════════════════════════════
; BootBare.inc — start without an operating system (ibyt_bare)
; Added by the compiler at the start of .text (%include "library/BootBare.inc").
;
; Stage 0   boot sector (512 bytes) at 0x7C00, 16 bit: loads the rest of the image (INT 13h, LBA)
; Stage 1   from 0x7E00, 16 -> 32 -> 64 bit: A20, GDT, paging (identity mapping of the first 1 GiB
;           with 2 MiB pages), long mode, enable SSE, clear .bss
; Stage 2   jump to _start (ibyt: Start{})
;
; Memory:    0x1000-0x3FFF page tables,  0x4000-0x4C0F memory map of the BIOS (E820, see stage 1),
;            0x4C10 boot drive (1 byte, for ibyt_app with Disk), 0x4C11 keyboard layout (0 US, 1 DE),
;            0x4C18 upper limit of the mapped memory (8 bytes, default 1 GiB; Paging and Acpi use it),
;            0x4C20 free memory behind the program (2 x 8 bytes: start, end; ibytBMS 0.40 fills it before it starts an ibyt_app, the start code below fills it for an ibyt_bare image; Memmap.Claim reads it),
;            0x4C40 driver pointers for drives from no. 0xE0 (USB, see Usb.Mount): +0 read, +8 write, +16 info (8 bytes each),
;            0x4C58 USB keyboard: head and tail of the scancode ring (4 bytes each), 0x4C60 ring (64 bytes), 0x4CA0 pointer to the USB poll (8 bytes),
;            0x4CA8 redirect BIOS drive -> USB drive (16 bytes),
;            the stack grows down from 0x7C00 (about 12 KB of room remain up to 0x4CC0),
;            image from 0x7C00 (no room for more than 0x9FC00 - 0x7C00 = about 608 KB)
; Calling convention at entry to _start: rsp = 0x7C00, interrupts off, direction flag cleared.
; ══════════════════════════════════════════════════════════════════════════

bits 16
_bare_boot:
    cli
    xor ax, ax
    mov ds, ax
    mov es, ax
    mov ss, ax
    mov sp, 0x7C00
    sti
    mov [_bare_drive], dl           ; the BIOS passes the boot drive in dl
    mov ax, 0x0003                  ; text mode 80x25, clear the screen
    int 0x10

    ; ── load the remaining sectors (1 .. _BARE_SECTORS-1) to 0x7E00, one sector at a time ──
    mov ebx, _bare_image_end        ; end of the image (sector boundary, at the end of .pad)
    sub ebx, 0x7C00
    shr ebx, 9                      ; number of sectors of the whole image
    dec bx                          ; sector 0 is already there: still to read
    mov word [_bare_dap_seg], 0
    mov word [_bare_dap_off], 0x7E00
    mov dword [_bare_dap_lba], 1
.next:
    test bx, bx
    jz .loaded
    mov dl, [_bare_drive]
    mov si, _bare_dap
    mov ah, 0x42                    ; extended read (LBA)
    int 0x13
    jc .fail
    add word [_bare_dap_off], 512   ; target address + 512 (offset moves, segment stays)
    jnc .noseg
    add word [_bare_dap_seg], 0x1000
.noseg:
    add dword [_bare_dap_lba], 1
    dec bx
    jmp .next
.loaded:
    jmp _bare_stage1

.fail:
    mov si, _bare_msg_fail
.print:
    lodsb
    test al, al
    jz .halt
    mov ah, 0x0E
    xor bx, bx
    int 0x10
    jmp .print
.halt:
    cli
    hlt
    jmp .halt

_bare_msg_fail: db "ibyt: disk read error", 0
_bare_drive:    db 0

align 4
_bare_dap:                          ; Disk Address Packet for INT 13h AH=42h
    db 0x10, 0
    dw 1                            ; number of sectors
_bare_dap_off: dw 0
_bare_dap_seg: dw 0
_bare_dap_lba: dq 0

; Partition table (bytes 446..509): one active entry from sector 1.
; Many BIOS versions (e.g. Lenovo/Insyde) only start a USB stick if the table has a
; valid, active entry. The image itself ignores the table. Type 0xDA = data without a file system.
times 446 - ($ - $$) db 0
    db 0x80                         ; active (bootable)
    db 0x00, 0x02, 0x00             ; CHS start (sector 1 -> cylinder 0, head 0, sector 2)
    db 0xDA                         ; type
    db 0xFE, 0xFF, 0xFF             ; CHS end: "outside of the CHS limit", LBA counts
    dd 1                            ; start of the LBA
    dd 1                            ; number of sectors (only a placeholder, the boot code knows the image length itself;
                                    ; one sector fits on every stick)
times 510 - ($ - $$) db 0
dw 0xAA55

; ══════════════════════ Stage 1 (from 0x7E00) ══════════════════════
_bare_stage1:
    mov  al, [_bare_drive]          ; remember the boot drive: 0x4C10 (ibyt_app programs with Disk read it there)
    mov  [0x4C10], al
    mov  byte [0x4C11], 0           ; keyboard layout 0 = US (Keyboard.SetLayout changes it, Keyboard.Init reads it)
    mov  dword [0x4C18], 0x40000000 ; upper limit of the mapped memory (8 bytes): 1 GiB; Paging.MapAll raises it
    mov  dword [0x4C1C], 0
    mov  dword [0x4C20], 0          ; free memory behind a program (ibytBMS 0.40 fills it before the jump, Memmap.Claim reads it): start (8 bytes), end (8 bytes); 0 = not set
    mov  dword [0x4C24], 0
    mov  dword [0x4C28], 0
    mov  dword [0x4C2C], 0
    mov  dword [0x4D00], 0          ; table of the ibytBMS interface for apps (Ibyt-187): 0 = no ibytBMS; ibytBMS fills it before it starts an ibyt_app
    mov  dword [0x4C40], 0          ; pointers to the drivers for drives from no. 0xE0 (USB): read, write, info (8 bytes each); 0 = none
    mov  dword [0x4C44], 0
    mov  dword [0x4C48], 0
    mov  dword [0x4C4C], 0
    mov  dword [0x4C50], 0
    mov  dword [0x4C54], 0
    mov  dword [0x4C58], 0          ; USB keyboard: ring head, tail (0x4C58, 0x4C5C), ring 64 bytes at 0x4C60, poll pointer at 0x4CA0
    mov  dword [0x4C5C], 0
    mov  dword [0x4CA0], 0
    mov  dword [0x4CA4], 0
    mov  dword [0x4CA8], 0          ; redirect BIOS drive 0x80..0x8F -> USB drive (16 bytes at 0x4CA8, see Disk.Redirect)
    mov  dword [0x4CAC], 0
    mov  dword [0x4CB0], 0
    mov  dword [0x4CB4], 0
    ; ── get the memory map from the BIOS (INT 15h, EAX=E820h) while we are still in real mode ──
    ; Stored at 0x4000:  +0 "E820" (0x30323845), +4 number of entries, +8 entry size (24), +12 flags (bit 0 = BIOS supports E820),
    ;                     from +16 the entries: base (8 bytes), length (8), type (4: 1 free, 2 reserved, 3 ACPI, 4 ACPI NVS, 5 defective),
    ;                     extended attributes (4). Up to 128 entries (up to 0x4C10). Empty entries are skipped.
    ; The library Memmap reads the table. If the BIOS has no E820, count 0 and flag 0 are stored.
    mov dword [0x4000], 0x30323845
    mov dword [0x4004], 0
    mov dword [0x4008], 24
    mov dword [0x400C], 0
    mov di, 0x4010
    xor ebx, ebx
.e820_next:
    mov dword [es:di + 20], 1       ; preset the extended attributes (bit 0 = valid) in case the BIOS only returns 20 bytes
    mov eax, 0xE820
    mov edx, 0x534D4150             ; "SMAP"
    mov ecx, 24
    int 0x15
    jc .e820_end                    ; Carry: not supported or no more entries
    cmp eax, 0x534D4150
    jne .e820_end
    test ecx, ecx
    jz .e820_skip
    mov eax, [es:di + 8]            ; length 0: leave the entry out
    or eax, [es:di + 12]
    jz .e820_skip
    or dword [0x400C], 1
    inc dword [0x4004]
    add di, 24
    cmp dword [0x4004], 128
    jae .e820_end
.e820_skip:
    test ebx, ebx
    jnz .e820_next
.e820_end:

    cli
    in al, 0x92                     ; A20 (fast method)
    or al, 2
    and al, 0xFE                    ; bit 0 = reset, never set
    out 0x92, al

    lgdt [_bare_gdtr]
    mov eax, cr0
    or eax, 1                       ; Protected Mode
    mov cr0, eax
    jmp 0x08:_bare_pm32

bits 32
_bare_pm32:
    mov ax, 0x10
    mov ds, ax
    mov es, ax
    mov fs, ax
    mov gs, ax
    mov ss, ax
    mov esp, 0x7C00

    ; page tables: PML4 0x1000, PDPT 0x2000, PD 0x3000 (512 x 2 MiB = 1 GiB, identity)
    mov edi, 0x1000
    xor eax, eax
    mov ecx, 3 * 1024
    rep stosd
    mov dword [0x1000], 0x2000 | 3
    mov dword [0x2000], 0x3000 | 3
    mov edi, 0x3000
    mov eax, 0x83                   ; present, writable, 2 MiB page
    mov ecx, 512
.pd:
    mov [edi], eax
    add edi, 8
    add eax, 0x200000
    loop .pd

    mov eax, cr4
    or eax, 0x20                    ; PAE
    mov cr4, eax
    mov eax, 0x1000
    mov cr3, eax
    mov ecx, 0xC0000080             ; EFER
    rdmsr
    or eax, 0x100                   ; LME
    wrmsr
    mov eax, cr0
    or eax, 0x80000000              ; paging on -> long mode active
    mov cr0, eax
    jmp 0x18:_bare_lm64

bits 64
_bare_lm64:
    xor eax, eax
    mov ds, ax
    mov es, ax
    mov fs, ax
    mov gs, ax
    mov ss, ax
    mov rsp, 0x7C00

    mov rax, cr0                    ; switch on SSE (ibyt uses xmm)
    and ax, 0xFFFB                  ; EM off
    or ax, 0x2                      ; MP an
    mov cr0, rax
    mov rax, cr4
    or ax, 0x600                    ; OSFXSR + OSXMMEXCPT
    mov cr4, rax
    cld

    mov edi, section..bss.start      ; clear .bss
    mov ecx, _bare_bss_end
    sub ecx, edi
    xor eax, eax
    rep stosb

    ; ── freier Speicher fuer das Programm (ohne ibytBMS gehoert ihm der ganze Rechner) ──
    ; Dieselben Zellen wie sie ibytBMS vor dem Sprung zu einer App fuellt (Memmap.Claim liest sie):
    ;   0x4C20 = Anfang: hinter dem Programm samt .bss, auf 4096 aufgerundet, mindestens 1 MiB
    ;   0x4C28 = Ende: Ende des nutzbaren Bereichs (E820), der den Anfang enthaelt, hoechstens die Obergrenze des abgebildeten Speichers (0x4C18)
    ; Fehlt die Speicherkarte des BIOS, bleiben die Zellen 0 (Memmap.Claim rechnet dann selbst, nur unter 640 KB).
    mov  eax, _bare_bss_end
    add  rax, 4095
    and  rax, -4096
    cmp  rax, 0x100000
    jae  .fm_start
    mov  eax, 0x100000
.fm_start:
    mov  rdx, [0x4C18]
    cmp  dword [0x4000], 0x30323845
    jne  .fm_done
    mov  ecx, [0x4004]
    mov  esi, 0x4010
.fm_loop:
    test ecx, ecx
    jz   .fm_done
    cmp  dword [rsi + 16], 1
    jne  .fm_next
    mov  rdi, [rsi]
    cmp  rax, rdi
    jb   .fm_next
    add  rdi, [rsi + 8]
    cmp  rax, rdi
    jae  .fm_next
    cmp  rdi, rdx
    jae  .fm_set
    mov  rdx, rdi
    jmp  .fm_set
.fm_next:
    add  esi, 24
    dec  ecx
    jmp  .fm_loop
.fm_set:
    cmp  rdx, rax
    jbe  .fm_done
    mov  [0x4C20], rax
    mov  [0x4C28], rdx
.fm_done:

%ifdef IBYT_TRAP
    call _trap_install              ; ibyt_trap: report processor exceptions (TrapBare.inc)
%endif
    jmp _start

; ── GDT: null, 32-bit code (0x08), data (0x10), 64-bit code (0x18), 16-bit code (0x20), 16-bit data (0x28) ──
align 8
_bare_gdt:
    dq 0
    dq 0x00CF9A000000FFFF
    dq 0x00CF92000000FFFF
    dq 0x00AF9A000000FFFF
    dq 0x00009A000000FFFF           ; 0x20: 16-bit code (base 0, limit 64 KB) for the BIOS call
    dq 0x000092000000FFFF           ; 0x28: 16-bit data
_bare_gdt_end:
_bare_gdtr:
    dw _bare_gdt_end - _bare_gdt - 1
    dd _bare_gdt

%ifndef IBYT_LIBDIR
%define IBYT_LIBDIR "library/"
%endif
%strcat _ibyt_thunk, IBYT_LIBDIR, "BiosThunk.inc"
%include _ibyt_thunk

; ibyt_trap: the exception handler (only with the directive, otherwise nothing of it is in the image)
%ifdef IBYT_TRAP
%strcat _ibyt_trapfile, IBYT_LIBDIR, "TrapBare.inc"
%include _ibyt_trapfile
%endif
