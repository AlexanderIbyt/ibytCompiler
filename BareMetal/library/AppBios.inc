; ══════════════════════════════════════════════════════════════════════════
; AppBios.inc — BIOS call (INT 13h) for ibyt_app programs that use Disk
; The compiler adds this file at the end of the asm file when Disk.Read is in the program (%define DISK_NEEDS_THUNK).
; Every program brings the switching code with it (BMS principle): it sits behind the program in the section .biosrm
; (load address in the image, run address 0x8000). _appbios_init copies it to 0x8000 at start, because the 16-bit part
; only reaches addresses below 64 KB. The Disk Address Packet and the GDT are there too.
; Reading is done from the boot drive; the start stage of ibytBMS left the number at 0x4C10.
; ══════════════════════════════════════════════════════════════════════════
section .text
bits 64
_appbios_init:                          ; called from the program entry; registers are kept
    push rax
    push rcx
    push rsi
    push rdi
    mov  esi, section..biosrm.start
    mov  edi, section..biosrm.vstart
    mov  ecx, _appbios_end
    sub  ecx, edi
    cld
    rep  movsb
    mov  al, [0x4C10]
    mov  [_bare_drive], al
    lgdt [_bare_gdtr]
    pop  rdi
    pop  rsi
    pop  rcx
    pop  rax
    ret

section .biosrm
bits 64
_bare_drive:    db 0
align 4
_bare_dap:
    db 16, 0
    dw 1
_bare_dap_off: dw 0
_bare_dap_seg: dw 0
_bare_dap_lba: dq 0

align 8
_bare_gdt:
    dq 0
    dq 0x00CF9A000000FFFF           ; 0x08: 32-Bit-Code
    dq 0x00CF92000000FFFF           ; 0x10: data
    dq 0x00AF9A000000FFFF           ; 0x18: 64-Bit-Code
    dq 0x00009A000000FFFF           ; 0x20: 16-Bit-Code
    dq 0x000092000000FFFF           ; 0x28: 16-bit data
_bare_gdt_end:
_bare_gdtr:
    dw _bare_gdt_end - _bare_gdt - 1
    dd _bare_gdt
    dd 0                                ; in 64-bit mode lgdt reads 10 bytes: the upper 4 bytes of the base must be 0

; _app_job: called at the end of the program (_app_exit). If there is an open job in the job block (0x600, Ibyt-109), it restarts
; ibytBMS from the boot drive (like Disk.Boot); the shell then runs the job. Returns only if there is no job
; or starting fails. The code is in the BIOS part (run address 0x8000) so that Tiny can include it precompiled.
_app_job:
    cmp  dword [0x5E0], 0x54495845      ; "EXIT": a program (Tiny editor) has set a return jump with Edit.Guard
    jne  .nohook
    mov  dword [0x5E0], 0
    mov  rsp, [0x5E8]
    mov  rax, [0x5F0]
    clc
    jmp  rax
.nohook:
    cmp  dword [0x600], 0x31424F4A      ; 'JOB1'
    jne  .no
    mov  al, [0x605]                    ; next step
    cmp  al, [0x604]                    ; number of steps
    jae  .no
    movzx r14d, byte [0x4C10]           ; boot drive
    mov  [_bare_drive], r14b
    mov  word [_bare_dap + 2], 1
    mov  word [_bare_dap_off], 0
    mov  word [_bare_dap_seg], 0x7000
    mov  qword [_bare_dap_lba], 0
    call _bare_bios_call
    cmp  byte [_bare_bios_cf], 0
    jne  .no
    cmp  word [0x701FE], 0xAA55
    jne  .no
    mov  rsi, 0x70000
    mov  edi, 0x7C00
    mov  ecx, 64
    cld
    rep  movsq
    lea  rdi, [_bare_regs]
    xor  eax, eax
    mov  ecx, 9
    rep  stosd
    mov  [_bare_regs + 12], r14d
    mov  byte [_bare_boot_flag], 1
    call _bare_bios_int                 ; does not return
.no:
    ret


%ifndef IBYT_LIBDIR
%define IBYT_LIBDIR "library/"
%endif
%strcat _ibyt_thunk, IBYT_LIBDIR, "BiosThunk.inc"
%include _ibyt_thunk
_appbios_end:
section .text
