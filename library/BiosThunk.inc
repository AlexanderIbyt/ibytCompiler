; BiosThunk.inc — BIOS calls (any interrupt, for example INT 13h disk, INT 10h VBE) from 64-bit mode.
; Included by BootBare.inc (ibyt_bare) and by AppBios.inc (ibyt_app, with Disk or Bios).
; Needs: _bare_drive, _bare_dap, _bare_gdt, _bare_gdtr (see there).
;
; _bare_bios_int: calls the interrupt whose number is in _bare_regs+36. The registers are loaded from the block _bare_regs
;   and written back there after the call:
;     +0 eax  +4 ebx  +8 ecx  +12 edx  +16 esi  +20 edi  +24 ebp  +28 es (Word)  +30 ds (Word)  +32 flags (Dword, Bit 0 = Carry)
;     +36 interrupt number (byte)
;   Pointers to data are real-mode addresses segment:offset and must be below 1 MiB (for example buffer at 0x70000
;   = Segment 0x7000, Offset 0).
; _bare_bios_call / _bare_bios_write: read/write with the Disk Address Packet _bare_dap (LBA, count, target segment:offset)
;   on the drive _bare_drive (INT 13h, AH=42h / 43h). Result:
;   _bare_bios_cf = 0: ok, 1: error;   _bare_bios_status = error code of the BIOS (AH).
; _bare_boot_flag = 1 before _bare_bios_int: instead of the interrupt the real-mode part jumps to 0000:7C00 (dl from _bare_regs). Never returns.
; Call with  call ...  from 64-bit code, without parameters. All registers except rax, rcx, rdx, rsi, rdi, r11 are kept;
; interrupts are off again afterwards.
; Flow: 64 bit -> 32 bit (compat) -> paging and long mode off -> 16 bit protected -> real mode -> INT
;         -> protected mode again -> paging and long mode on -> 64 bit. The code is in low memory (offset < 64 KB),
;         because the 16-bit part can only use 16-bit addresses. The screen keyboard (IRQ 1) is masked during the call,
;         so that the BIOS does not read keys away from the driver.
_bare_bios_status: db 0
_bare_bios_cf:     db 0
_bare_save_rsp:    dq 0
_bare_save_pic:    db 0
_bare_save_idt:    times 10 db 0        ; exception table of the program (Guard), the BIOS needs its own
_bare_boot_flag:   db 0                    ; 1: do not call INT, but start the boot sector at 0x7C00 (Disk.Boot)
align 4
_bare_regs:        times 36 db 0
                   db 0x13
align 4
_bare_rm_idtr:     dw 0x03FF
                   dd 0

bits 64
_bare_bios_call:                    ; read sectors
    mov  eax, 0x4200
    jmp  _bare_bios_disk
_bare_bios_write:                   ; write sectors (without check)
    mov  eax, 0x4300
_bare_bios_disk:
    mov  [_bare_regs], eax
    xor  eax, eax
    mov  [_bare_regs + 4], eax
    mov  [_bare_regs + 8], eax
    mov  [_bare_regs + 20], eax
    mov  [_bare_regs + 24], eax
    mov  [_bare_regs + 28], eax     ; es and ds = 0
    movzx eax, byte [_bare_drive]
    mov  [_bare_regs + 12], eax     ; dl = drive
    mov  dword [_bare_regs + 16], _bare_dap
    mov  byte [_bare_regs + 36], 0x13
    call _bare_bios_int
    mov  eax, [_bare_regs + 32]
    and  al, 1
    mov  [_bare_bios_cf], al
    mov  eax, [_bare_regs]
    shr  eax, 8
    mov  [_bare_bios_status], al
    ret

_bare_bios_int:
    push rbx
    push rbp
    push r8
    push r9
    push r10
    push r12
    push r13
    push r14
    push r15
    cli
    mov  al, [_bare_regs + 36]
    mov  [_bare_bios_op + 1], al    ; put the interrupt number into the instruction
    mov  [_bare_save_rsp], rsp
    mov  eax, _bare_save_idt
    db   0x0F, 0x01, 0x08           ; sidt [rax] (as bytes: the own assembler has no name for it)
    push qword 0x08
    mov  eax, .pm32
    push rax
    retfq                           ; into 32-bit compatibility mode

bits 32
.pm32:
    mov  ax, 0x10
    mov  ds, ax
    mov  es, ax
    mov  fs, ax
    mov  gs, ax
    mov  ss, ax
    mov  eax, cr0
    and  eax, 0x7FFFFFFF           ; paging off
    mov  cr0, eax
    mov  ecx, 0xC0000080
    rdmsr
    and  eax, 0xFFFFFEFF           ; long mode off
    wrmsr
    jmp  0x20:.pm16

bits 16
.pm16:
    mov  ax, 0x28
    mov  ds, ax
    mov  es, ax
    mov  fs, ax
    mov  gs, ax
    mov  ss, ax
    mov  eax, cr0
    and  eax, 0xFFFFFFFE           ; protected mode off
    mov  cr0, eax
    jmp  0x0000:.real

.real:
    xor  ax, ax
    mov  ds, ax
    mov  es, ax
    mov  fs, ax
    mov  gs, ax
    mov  ss, ax
    mov  sp, 0x6000
    lidt [_bare_rm_idtr]            ; interrupt vectors of the BIOS (address 0)
    in   al, 0x21
    mov  [_bare_save_pic], al
    or   al, 0x02                   ; block IRQ 1 (keyboard)
    out  0x21, al
    sti
    mov  es, [_bare_regs + 28]
    mov  ebx, [_bare_regs + 4]
    mov  ecx, [_bare_regs + 8]
    mov  edx, [_bare_regs + 12]
    mov  esi, [_bare_regs + 16]
    mov  edi, [_bare_regs + 20]
    mov  ebp, [_bare_regs + 24]
    cmp  byte [_bare_boot_flag], 0
    je   .notboot
    mov  al, [_bare_save_pic]       ; start of another boot sector: PIC mask as found, dl = drive, ds = es = 0
    out  0x21, al
    mov  sp, 0x7C00
    jmp  0x0000:0x7C00
.notboot:
    push word [_bare_regs + 30]
    mov  eax, [_bare_regs]
    pop  ds
_bare_bios_op:
    db   0xCD, 0x13                 ; int N (the number is in the instruction above)
    pushfd
    push ds
    push eax
    xor  ax, ax
    mov  ds, ax
    pop  eax
    mov  [_bare_regs], eax
    mov  [_bare_regs + 4], ebx
    mov  [_bare_regs + 8], ecx
    mov  [_bare_regs + 12], edx
    mov  [_bare_regs + 16], esi
    mov  [_bare_regs + 20], edi
    mov  [_bare_regs + 24], ebp
    mov  [_bare_regs + 28], es
    pop  word [_bare_regs + 30]
    pop  dword [_bare_regs + 32]
    cli
    mov  al, [_bare_save_pic]
    out  0x21, al

    lgdt [_bare_gdtr]
    mov  eax, cr0
    or   eax, 1
    mov  cr0, eax
    jmp  0x08:.pm32b

bits 32
.pm32b:
    mov  ax, 0x10
    mov  ds, ax
    mov  es, ax
    mov  fs, ax
    mov  gs, ax
    mov  ss, ax
    mov  eax, cr4
    or   eax, 0x20                  ; PAE
    mov  cr4, eax
    mov  eax, 0x1000
    mov  cr3, eax
    mov  ecx, 0xC0000080
    rdmsr
    or   eax, 0x100                 ; Long Mode an
    wrmsr
    mov  eax, cr0
    or   eax, 0x80000000            ; Paging an
    mov  cr0, eax
    jmp  0x18:.lm64

bits 64
.lm64:
    xor  eax, eax
    mov  ds, ax
    mov  es, ax
    mov  fs, ax
    mov  gs, ax
    mov  ss, ax
    mov  rsp, [_bare_save_rsp]
    pop  r15
    pop  r14
    pop  r13
    pop  r12
    pop  r10
    pop  r9
    pop  r8
    pop  rbp
    pop  rbx
    push rax
    mov  eax, _bare_save_idt
    db   0x0F, 0x01, 0x18           ; lidt [rax]: the program's table again
    pop  rax
    ret
bits 64
