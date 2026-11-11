; ══════════════════════════════════════════════════════════════════════════
; AppBios.inc — BIOS-Aufruf (INT 13h) fuer ibyt_app-Programme, die Disk benutzen
; Der Compiler bindet diese Datei am Ende der asm-Datei ein, wenn Disk.Read im Programm steht (%define DISK_NEEDS_THUNK).
; Jedes Programm bringt den Umschaltcode selbst mit (BMS-Grundsatz): er liegt hinter dem Programm in der Sektion .biosrm
; (Ladeadresse im Image, Laufadresse 0x8000). _appbios_init kopiert ihn beim Start nach 0x8000, denn der 16-Bit-Teil
; erreicht nur Adressen unter 64 KB. Dort liegen auch Disk Address Packet und GDT.
; Gelesen wird vom Bootlaufwerk; die Startstufe von ibytBMS hat die Nummer bei 0x4C10 hinterlassen.
; ══════════════════════════════════════════════════════════════════════════
section .text
bits 64
_appbios_init:                          ; vom Programmeinstieg aufgerufen; Register bleiben erhalten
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
    dq 0x00CF92000000FFFF           ; 0x10: Daten
    dq 0x00AF9A000000FFFF           ; 0x18: 64-Bit-Code
    dq 0x00009A000000FFFF           ; 0x20: 16-Bit-Code
    dq 0x000092000000FFFF           ; 0x28: 16-Bit-Daten
_bare_gdt_end:
_bare_gdtr:
    dw _bare_gdt_end - _bare_gdt - 1
    dd _bare_gdt
    dd 0                                ; lgdt liest im 64-Bit-Modus 10 Byte: die oberen 4 Byte der Basis muessen 0 sein

; _app_job: wird vom Programmende (_app_exit) aufgerufen. Liegt ein offener Auftrag im Auftragsblock (0x600, Ibyt-109), startet es
; ibytBMS vom Bootlaufwerk neu (wie Disk.Boot); die Shell fuehrt den Auftrag dann aus. Kehrt nur zurueck, wenn es keinen Auftrag gibt
; oder das Starten nicht klappt. Der Code liegt im BIOS-Teil (Laufadresse 0x8000), damit Tiny ihn vorübersetzt einbinden kann.
_app_job:
    cmp  dword [0x5E0], 0x54495845      ; "EXIT": ein Programm (Tiny-Editor) hat per Edit.Guard einen Ruecksprung gesetzt
    jne  .nohook
    mov  dword [0x5E0], 0
    mov  rsp, [0x5E8]
    mov  rax, [0x5F0]
    clc
    jmp  rax
.nohook:
    cmp  dword [0x600], 0x31424F4A      ; 'JOB1'
    jne  .no
    mov  al, [0x605]                    ; naechster Schritt
    cmp  al, [0x604]                    ; Anzahl Schritte
    jae  .no
    movzx r14d, byte [0x4C10]           ; Bootlaufwerk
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
    call _bare_bios_int                 ; kehrt nicht zurueck
.no:
    ret


%ifndef IBYT_LIBDIR
%define IBYT_LIBDIR "library/"
%endif
%strcat _ibyt_thunk, IBYT_LIBDIR, "BiosThunk.inc"
%include _ibyt_thunk
_appbios_end:
section .text
