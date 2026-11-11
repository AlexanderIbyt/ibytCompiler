; ══════════════════════════════════════════════════════════════════════════
; TrapBare.inc — Fehleranzeige bei Prozessor-Ausnahmen (ibyt_trap, nur mit ibyt_bare)
; Wird von BootBare.inc eingebunden, wenn Main.ibyt die Direktive ibyt_trap enthaelt (der Compiler setzt dann %define IBYT_TRAP).
; Ohne die Direktive steht nichts davon im Image.
;
; Beim Start baut _trap_install eine IDT mit den Vektoren 0 bis 31 auf. Jede Ausnahme landet in _trap_common, das
;   - Vektor, Name, Fehlercode, RIP, CS, RFLAGS, RSP, CR2 und alle Register in die serielle Schnittstelle COM1 (115200 8N1) schreibt,
;   - danach per BIOS (INT 10h, Modus 3 ohne Loeschen) auf Textmodus umschaltet und denselben Text oben auf den Bildschirm schreibt
;     (rote Schrift auf weiss: so ist die Anzeige auch aus dem Grafikmodus heraus sichtbar),
;   - dann anhaelt (cli, hlt).
; Grenzen: Ist der Stack kaputt (Stack-Ueberlauf), kann der Prozessor die Ausnahme nicht einmal anliefern (Doppelfehler, dann Reset).
;          Eine zweite Ausnahme im Handler haelt sofort an.
; Der Handler hat einen eigenen Stack. Aufruf-Konvention von aussen: keine.
; ══════════════════════════════════════════════════════════════════════════

bits 64

; Vektoren mit Fehlercode: 8, 10, 11, 12, 13, 14, 17, 21, 29, 30
%macro TRAPSTUB 1
_trap_stub_%1:
%if (%1 != 8) && (%1 != 10) && (%1 != 11) && (%1 != 12) && (%1 != 13) && (%1 != 14) && (%1 != 17) && (%1 != 21) && (%1 != 29) && (%1 != 30)
    push qword 0                    ; kein Fehlercode: Platzhalter, damit der Rahmen immer gleich aussieht
%endif
    push qword %1
    jmp _trap_common
%endmacro

%assign _ti 0
%rep 32
    TRAPSTUB _ti
%assign _ti _ti + 1
%endrep

align 4
_trap_stubtab:
%assign _ti 0
%rep 32
    dd _trap_stub_ %+ _ti
%assign _ti _ti + 1
%endrep

align 16
_trap_idt:      times 32 * 16 db 0
_trap_idtr:     dw 32 * 16 - 1
                dq _trap_idt
_trap_busy:     db 0
_trap_pos:      dd 0                ; Zeichenposition im Textbildschirm (0 .. 80*25-1)
align 8
_trap_f:        times 8 dq 0        ; Vektor, Fehlercode, RIP, CS, RFLAGS, RSP, CR2, DR6
_trap_wadr:     times 4 dq 0        ; Adressen der vier Watchpoints (von Trap.Watch gesetzt)
_trap_r:        times 16 dq 0       ; rax rcx rdx rbx rsp rbp rsi rdi r8 .. r15
                times 256 db 0
_trap_stack:                        ; Stack waechst nach unten

_trap_install:
    mov  edi, _trap_idt
    mov  esi, _trap_stubtab
    xor  ecx, ecx
.entry:
    mov  eax, [rsi + rcx * 4]
    mov  [rdi], ax                  ; Adresse Bit 0..15
    mov  word [rdi + 2], 0x18       ; Code-Segment (64 Bit)
    mov  word [rdi + 4], 0x8E00     ; vorhanden, Ring 0, Interrupt-Gate (IF wird geloescht)
    shr  eax, 16
    mov  [rdi + 6], ax              ; Adresse Bit 16..31
    mov  dword [rdi + 8], 0
    mov  dword [rdi + 12], 0
    add  edi, 16
    inc  ecx
    cmp  ecx, 32
    jb   .entry
    ; COM1: 115200 Baud, 8N1, FIFO an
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
    mov  [_trap_f], rax             ; Vektor
    mov  rax, [rsp + 8]
    mov  [_trap_f + 8], rax         ; Fehlercode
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
    mov  rax, dr6
    mov  [_trap_f + 56], rax        ; DR6 (Watchpoint-Status)
    xor  eax, eax
    mov  dr7, rax                   ; alle Watchpoints aus
    mov  dr6, rax
    mov  esp, _trap_stack
    cmp  byte [_trap_busy], 0
    jne  _trap_halt
    mov  byte [_trap_busy], 1
    cld
    ; 1. serielle Schnittstelle
    mov  byte [_trap_vga], 0
    call _trap_report
    ; 2. Textbildschirm
    mov  dword [_bare_regs], 0x83   ; INT 10h AH=0 AL=83h: Textmodus 3, Bildschirminhalt nicht loeschen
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

; Zeichen in al ausgeben (seriell oder VGA); 10 = neue Zeile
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
    mov  eax, ecx                   ; zum Anfang der naechsten Zeile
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
    mov  ah, 0x4F                   ; weisse Schrift auf rotem Grund
    mov  [0xB8000 + rcx * 2], ax
    inc  ecx
    mov  [_trap_pos], ecx
.done:
    pop  rdx
    pop  rcx
    pop  rax
    ret

; Text ab rsi (0-terminiert)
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

; rax als 16 Hex-Ziffern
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

; Name, Wert: rsi = Text, rax = Wert, ausgeben als "Text0000000000000000"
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
    mov  esi, _trap_t_dr6           ; Watchpoint: welcher (DR6 Bit 0..3) und Adresse
    mov  rax, [_trap_f + 56]
    call _trap_field
    mov  eax, [_trap_f + 56]
    and  eax, 15
    bsf  ecx, eax
    jz   .noAdr                     ; kein Watchpoint-Bit (z.B. Einzelschritt)
    mov  esi, _trap_t_wadr
    mov  rax, [_trap_wadr + rcx * 8]
    call _trap_field
.noAdr:
    mov  al, 10
    call _trap_ch
.noWatch:
    ; Register, drei je Zeile
    xor  ebx, ebx
.reg:
    mov  eax, ebx                   ; je Registername 6 Byte in der Tabelle
    imul eax, eax, 6
    lea  rsi, [_trap_regnames + rax]
    mov  rax, [_trap_r + rbx * 8]
    call _trap_field
    inc  ebx
    mov  eax, ebx
    xor  edx, edx
    mov  ecx, 3                     ; drei Register je Zeile (passt in 80 Spalten)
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

%macro TNAME 1
%%s: db %1
    times 28 - ($ - %%s) db ' '
    db 0
%endmacro
_trap_names:
    TNAME 'divide error'
    TNAME 'debug / watchpoint'
    TNAME 'NMI'
    TNAME 'breakpoint'
    TNAME 'overflow'
    TNAME 'bound range'
    TNAME 'invalid opcode'
    TNAME 'device not available'
    TNAME 'double fault'
    TNAME 'coprocessor overrun'
    TNAME 'invalid TSS'
    TNAME 'segment not present'
    TNAME 'stack fault'
    TNAME 'general protection'
    TNAME 'page fault'
    TNAME 'reserved 15'
    TNAME 'x87 floating point'
    TNAME 'alignment check'
    TNAME 'machine check'
    TNAME 'SIMD floating point'
    TNAME 'virtualization'
    TNAME 'control protection'
    TNAME 'reserved 22'
    TNAME 'reserved 23'
    TNAME 'reserved 24'
    TNAME 'reserved 25'
    TNAME 'reserved 26'
    TNAME 'reserved 27'
    TNAME 'hypervisor injection'
    TNAME 'VMM communication'
    TNAME 'security exception'
    TNAME 'reserved 31'
