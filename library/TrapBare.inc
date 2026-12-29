; ══════════════════════════════════════════════════════════════════════════
; TrapBare.inc — report of processor exceptions (ibyt_trap, only with ibyt_img / ibyt_bare)
; Included by BootBare.inc when Main.ibyt has the directive ibyt_trap (the compiler then writes %define IBYT_TRAP).
; Without the directive nothing of this is in the image.
;
; At the start _trap_install builds an IDT with the vectors 0 to 31. Every exception ends in _trap_common, which
;   - writes vector, name, error code, RIP, CS, RFLAGS, RSP, CR2 and all registers to the serial port COM1 (115200 8N1),
;   - then switches to text mode through the BIOS (INT 10h, mode 3 without clearing) and writes the same text at the
;     top of the screen (white on red, so it is visible from graphics mode too),
;   - then halts (cli, hlt).
; Limits: with a broken stack (overflow) the processor cannot even deliver the exception (double fault, then reset).
;         A second exception inside the handler halts at once. The handler has a stack of its own.
; ══════════════════════════════════════════════════════════════════════════

bits 64

; One entry per vector 0..31, written out so that the assembler of the BareMetal compiler understands it too.
; The vectors 8, 10, 11, 12, 13, 14, 17, 21, 29, 30 push an error code; the others push 0, so the frame always looks the same.
_trap_stub_0:
    push qword 0
    push qword 0
    jmp _trap_common
_trap_stub_1:
    push qword 0
    push qword 1
    jmp _trap_common
_trap_stub_2:
    push qword 0
    push qword 2
    jmp _trap_common
_trap_stub_3:
    push qword 0
    push qword 3
    jmp _trap_common
_trap_stub_4:
    push qword 0
    push qword 4
    jmp _trap_common
_trap_stub_5:
    push qword 0
    push qword 5
    jmp _trap_common
_trap_stub_6:
    push qword 0
    push qword 6
    jmp _trap_common
_trap_stub_7:
    push qword 0
    push qword 7
    jmp _trap_common
_trap_stub_8:
    push qword 8
    jmp _trap_common
_trap_stub_9:
    push qword 0
    push qword 9
    jmp _trap_common
_trap_stub_10:
    push qword 10
    jmp _trap_common
_trap_stub_11:
    push qword 11
    jmp _trap_common
_trap_stub_12:
    push qword 12
    jmp _trap_common
_trap_stub_13:
    push qword 13
    jmp _trap_common
_trap_stub_14:
    push qword 14
    jmp _trap_common
_trap_stub_15:
    push qword 0
    push qword 15
    jmp _trap_common
_trap_stub_16:
    push qword 0
    push qword 16
    jmp _trap_common
_trap_stub_17:
    push qword 17
    jmp _trap_common
_trap_stub_18:
    push qword 0
    push qword 18
    jmp _trap_common
_trap_stub_19:
    push qword 0
    push qword 19
    jmp _trap_common
_trap_stub_20:
    push qword 0
    push qword 20
    jmp _trap_common
_trap_stub_21:
    push qword 21
    jmp _trap_common
_trap_stub_22:
    push qword 0
    push qword 22
    jmp _trap_common
_trap_stub_23:
    push qword 0
    push qword 23
    jmp _trap_common
_trap_stub_24:
    push qword 0
    push qword 24
    jmp _trap_common
_trap_stub_25:
    push qword 0
    push qword 25
    jmp _trap_common
_trap_stub_26:
    push qword 0
    push qword 26
    jmp _trap_common
_trap_stub_27:
    push qword 0
    push qword 27
    jmp _trap_common
_trap_stub_28:
    push qword 0
    push qword 28
    jmp _trap_common
_trap_stub_29:
    push qword 29
    jmp _trap_common
_trap_stub_30:
    push qword 30
    jmp _trap_common
_trap_stub_31:
    push qword 0
    push qword 31
    jmp _trap_common

align 4
_trap_stubtab:
    dd _trap_stub_0, _trap_stub_1, _trap_stub_2, _trap_stub_3
    dd _trap_stub_4, _trap_stub_5, _trap_stub_6, _trap_stub_7
    dd _trap_stub_8, _trap_stub_9, _trap_stub_10, _trap_stub_11
    dd _trap_stub_12, _trap_stub_13, _trap_stub_14, _trap_stub_15
    dd _trap_stub_16, _trap_stub_17, _trap_stub_18, _trap_stub_19
    dd _trap_stub_20, _trap_stub_21, _trap_stub_22, _trap_stub_23
    dd _trap_stub_24, _trap_stub_25, _trap_stub_26, _trap_stub_27
    dd _trap_stub_28, _trap_stub_29, _trap_stub_30, _trap_stub_31

align 16
_trap_idt:      times 32 * 16 db 0
_trap_idtr:     dw 32 * 16 - 1
                dq _trap_idt
_trap_busy:     db 0
_trap_pos:      dd 0                ; character position on the text screen (0 .. 80*25-1)
align 8
_trap_f:        times 8 dq 0        ; vector, error code, RIP, CS, RFLAGS, RSP, CR2, DR6
_trap_wadr:     times 4 dq 0        ; addresses of the four watchpoints (set by Trap.Watch)
_trap_r:        times 16 dq 0       ; rax rcx rdx rbx rsp rbp rsi rdi r8 .. r15
                times 256 db 0
_trap_stack:                        ; the stack grows downwards

_trap_install:
    mov  edi, _trap_idt
    mov  esi, _trap_stubtab
    xor  ecx, ecx
.entry:
    mov  eax, [rsi + rcx * 4]
    mov  [rdi], ax                  ; address bits 0..15
    mov  word [rdi + 2], 0x18       ; code segment (64 bit)
    mov  word [rdi + 4], 0x8E00     ; present, ring 0, interrupt gate (clears IF)
    shr  eax, 16
    mov  [rdi + 6], ax              ; address bits 16..31
    mov  dword [rdi + 8], 0
    mov  dword [rdi + 12], 0
    add  edi, 16
    inc  ecx
    cmp  ecx, 32
    jb   .entry
    ; COM1: 115200 baud, 8N1, FIFO on
    mov  dx, 0x3F9
    xor  al, al
    out  dx, al
    mov  dl, 0xFB
    mov  al, 0x80
    out  dx, al
    mov  dl, 0xF8
    mov  al, 1
    out  dx, al
    mov  dl, 0xF9
    xor  al, al
    out  dx, al
    mov  dl, 0xFB
    mov  al, 3
    out  dx, al
    mov  dl, 0xFA
    mov  al, 0xC7
    out  dx, al
    lidt [_trap_idtr]
    ret

_trap_common:
    mov  [_trap_r], rax
    mov  [_trap_r + 8], rcx
    mov  [_trap_r + 16], rdx
    mov  [_trap_r + 24], rbx
    mov  [_trap_r + 40], rbp
    mov  [_trap_r + 48], rsi
    mov  [_trap_r + 56], rdi
    mov  [_trap_r + 64], r8
    mov  [_trap_r + 72], r9
    mov  [_trap_r + 80], r10
    mov  [_trap_r + 88], r11
    mov  [_trap_r + 96], r12
    mov  [_trap_r + 104], r13
    mov  [_trap_r + 112], r14
    mov  [_trap_r + 120], r15
    mov  rax, [rsp]
    mov  [_trap_f], rax             ; vector
    mov  rax, [rsp + 8]
    mov  [_trap_f + 8], rax         ; error code
    mov  rax, [rsp + 16]
    mov  [_trap_f + 16], rax        ; RIP
    mov  rax, [rsp + 24]
    mov  [_trap_f + 24], rax        ; CS
    mov  rax, [rsp + 32]
    mov  [_trap_f + 32], rax        ; RFLAGS
    mov  rax, [rsp + 40]
    mov  [_trap_f + 40], rax        ; RSP
    mov  [_trap_r + 32], rax
    mov  rax, cr2
    mov  [_trap_f + 48], rax
    db   0x0F, 0x21, 0xF0           ; mov rax, dr6  (as bytes: the assembler of the BareMetal compiler has no names for dr0..dr7)
    mov  [_trap_f + 56], rax        ; DR6 (watchpoint status)
    xor  eax, eax
    db   0x0F, 0x23, 0xF8          ; all watchpoints off
    db   0x0F, 0x23, 0xF0           ; mov dr6, rax
    mov  esp, _trap_stack
    cmp  byte [_trap_busy], 0
    jne  _trap_halt
    mov  byte [_trap_busy], 1
    cld
    ; 1. serial port
    mov  byte [_trap_vga], 0
    call _trap_report
    ; 2. text screen
    mov  dword [_bare_regs], 0x83   ; INT 10h AH=0 AL=83h: text mode 3, keep the screen content
    mov  dword [_bare_regs + 4], 0
    mov  dword [_bare_regs + 8], 0
    mov  dword [_bare_regs + 12], 0
    mov  dword [_bare_regs + 16], 0
    mov  dword [_bare_regs + 20], 0
    mov  dword [_bare_regs + 24], 0
    mov  dword [_bare_regs + 28], 0
    mov  byte [_bare_regs + 36], 0x10
    call _bare_bios_int
    mov  byte [_trap_vga], 1
    mov  dword [_trap_pos], 0
    call _trap_report
_trap_halt:
    cli
    hlt
    jmp  _trap_halt
_trap_vga:      db 0

; print the character in al (serial or VGA); 10 = new line
_trap_ch:
    cmp  byte [_trap_vga], 0
    jne  .vga
    push rax
    push rdx
    mov  ah, al
.wait:
    mov  dx, 0x3FD
    in   al, dx
    test al, 0x20
    jz   .wait
    mov  al, ah
    mov  dx, 0x3F8
    cmp  al, 10
    jne  .send
    mov  al, 13
    out  dx, al
    mov  al, 10
.send:
    out  dx, al
    pop  rdx
    pop  rax
    ret
.vga:
    push rax
    push rcx
    push rdx
    mov  ecx, [_trap_pos]
    cmp  al, 10
    jne  .put
    mov  eax, ecx                   ; to the start of the next line
    xor  edx, edx
    mov  ecx, 80
    div  ecx
    inc  eax
    imul eax, eax, 80
    mov  [_trap_pos], eax
    jmp  .done
.put:
    cmp  ecx, 80 * 25
    jae  .done
    mov  ah, 0x4F                   ; white on red
    mov  [0xB8000 + rcx * 2], ax
    inc  ecx
    mov  [_trap_pos], ecx
.done:
    pop  rdx
    pop  rcx
    pop  rax
    ret

; text at rsi (0-terminated)
_trap_str:
    push rax
.next:
    lodsb
    test al, al
    jz   .end
    call _trap_ch
    jmp  .next
.end:
    pop  rax
    ret

; rax as 16 hex digits
_trap_hex:
    push rax
    push rcx
    push rdx
    mov  rdx, rax
    mov  ecx, 16
.digit:
    rol  rdx, 4
    mov  al, dl
    and  al, 15
    add  al, '0'
    cmp  al, '9'
    jbe  .out
    add  al, 'A' - '0' - 10
.out:
    call _trap_ch
    dec  ecx
    jnz  .digit
    pop  rdx
    pop  rcx
    pop  rax
    ret

; name and value: rsi = text, rax = value
_trap_field:
    call _trap_str
    call _trap_hex
    ret

_trap_report:
    mov  esi, _trap_t_head
    call _trap_str
    mov  rax, [_trap_f]
    imul eax, eax, 29
    lea  rsi, [_trap_names + rax]
    call _trap_str
    mov  al, 10
    call _trap_ch
    mov  esi, _trap_t_vec
    mov  rax, [_trap_f]
    call _trap_field
    mov  esi, _trap_t_err
    mov  rax, [_trap_f + 8]
    call _trap_field
    mov  esi, _trap_t_cr2
    mov  rax, [_trap_f + 48]
    call _trap_field
    mov  al, 10
    call _trap_ch
    mov  esi, _trap_t_rip
    mov  rax, [_trap_f + 16]
    call _trap_field
    mov  esi, _trap_t_rfl
    mov  rax, [_trap_f + 32]
    call _trap_field
    mov  al, 10
    call _trap_ch
    mov  esi, _trap_t_cs
    mov  rax, [_trap_f + 24]
    call _trap_field
    mov  al, 10
    call _trap_ch
    cmp  qword [_trap_f], 1
    jne  .noWatch
    mov  esi, _trap_t_dr6           ; watchpoint: which one (DR6 bits 0..3) and its address
    mov  rax, [_trap_f + 56]
    call _trap_field
    mov  eax, [_trap_f + 56]
    and  eax, 15
    bsf  ecx, eax
    jz   .noAdr                     ; no watchpoint bit (for example single step)
    mov  esi, _trap_t_wadr
    mov  rax, [_trap_wadr + rcx * 8]
    call _trap_field
.noAdr:
    mov  al, 10
    call _trap_ch
.noWatch:
    ; registers, three per line
    xor  ebx, ebx
.reg:
    mov  eax, ebx                   ; 6 bytes per register name in the table
    imul eax, eax, 6
    lea  rsi, [_trap_regnames + rax]
    mov  rax, [_trap_r + rbx * 8]
    call _trap_field
    inc  ebx
    mov  eax, ebx
    xor  edx, edx
    mov  ecx, 3                     ; three registers per line (fits in 80 columns)
    div  ecx
    test edx, edx
    jz   .newline
    cmp  ebx, 16
    je   .newline
    mov  al, ' '
    call _trap_ch
    jmp  .more
.newline:
    mov  al, 10
    call _trap_ch
.more:
    cmp  ebx, 16
    jb   .reg
    ret

_trap_t_head:   db 10, '*** ibyt: CPU exception ', 0
_trap_t_vec:    db 'VEC=', 0
_trap_t_err:    db ' ERR=', 0
_trap_t_cr2:    db ' CR2=', 0
_trap_t_rip:    db 'RIP=', 0
_trap_t_rfl:    db ' RFLAGS=', 0
_trap_t_cs:     db 'CS=', 0
_trap_t_dr6:    db 'DR6=', 0
_trap_t_wadr:   db ' WATCH=', 0
_trap_regnames:
    db 'RAX=', 0, 0, 'RCX=', 0, 0, 'RDX=', 0, 0, 'RBX=', 0, 0
    db 'RSP=', 0, 0, 'RBP=', 0, 0, 'RSI=', 0, 0, 'RDI=', 0, 0
    db 'R8 =', 0, 0, 'R9 =', 0, 0, 'R10=', 0, 0, 'R11=', 0, 0
    db 'R12=', 0, 0, 'R13=', 0, 0, 'R14=', 0, 0, 'R15=', 0, 0

; 32 names of 29 bytes each: 28 characters (padded with blanks) and a 0
_trap_names:
    db 'divide error                ', 0
    db 'debug / watchpoint          ', 0
    db 'NMI                         ', 0
    db 'breakpoint                  ', 0
    db 'overflow                    ', 0
    db 'bound range                 ', 0
    db 'invalid opcode              ', 0
    db 'device not available        ', 0
    db 'double fault                ', 0
    db 'coprocessor overrun         ', 0
    db 'invalid TSS                 ', 0
    db 'segment not present         ', 0
    db 'stack fault                 ', 0
    db 'general protection          ', 0
    db 'page fault                  ', 0
    db 'reserved 15                 ', 0
    db 'x87 floating point          ', 0
    db 'alignment check             ', 0
    db 'machine check               ', 0
    db 'SIMD floating point         ', 0
    db 'virtualization              ', 0
    db 'control protection          ', 0
    db 'reserved 22                 ', 0
    db 'reserved 23                 ', 0
    db 'reserved 24                 ', 0
    db 'reserved 25                 ', 0
    db 'reserved 26                 ', 0
    db 'reserved 27                 ', 0
    db 'hypervisor injection        ', 0
    db 'VMM communication           ', 0
    db 'security exception          ', 0
    db 'reserved 31                 ', 0
