; BiosThunk.inc — BIOS-Aufrufe (beliebiger Interrupt, zum Beispiel INT 13h Platte, INT 10h VBE) aus dem 64-Bit-Modus.
; Wird von BootBare.inc (ibyt_bare) und von AppBios.inc (ibyt_app, mit Disk oder Bios) eingebunden.
; Braucht: _bare_drive, _bare_dap, _bare_gdt, _bare_gdtr (siehe dort).
;
; _bare_bios_int: ruft den Interrupt auf, dessen Nummer in _bare_regs+36 steht. Die Register werden aus dem Block _bare_regs
;   geladen und nach dem Aufruf wieder dorthin geschrieben:
;     +0 eax  +4 ebx  +8 ecx  +12 edx  +16 esi  +20 edi  +24 ebp  +28 es (Word)  +30 ds (Word)  +32 flags (Dword, Bit 0 = Carry)
;     +36 Interruptnummer (Byte)
;   Zeiger auf Daten sind Real-Mode-Adressen Segment:Offset und muessen unter 1 MiB liegen (zum Beispiel Puffer bei 0x70000
;   = Segment 0x7000, Offset 0).
; _bare_bios_call / _bare_bios_write: lesen/schreiben mit dem Disk Address Packet _bare_dap (LBA, Anzahl, Ziel Segment:Offset)
;   auf dem Laufwerk _bare_drive (INT 13h, AH=42h / 43h). Ergebnis:
;   _bare_bios_cf = 0: ok, 1: Fehler;   _bare_bios_status = Fehlercode des BIOS (AH).
; _bare_boot_flag = 1 vor _bare_bios_int: statt des Interrupts springt der Real-Mode-Teil nach 0000:7C00 (dl aus _bare_regs). Kehrt nie zurueck.
; Aufruf mit  call ...  aus 64-Bit-Code, ohne Parameter. Alle Register ausser rax, rcx, rdx, rsi, rdi, r11 bleiben erhalten;
; Interrupts sind danach wieder aus.
; Ablauf: 64 Bit -> 32 Bit (compat) -> Paging und Long Mode aus -> 16 Bit geschuetzt -> Real Mode -> INT
;         -> wieder Protected Mode -> Paging und Long Mode an -> 64 Bit. Der Code liegt im unteren Speicher (Offset < 64 KB),
;         weil der 16-Bit-Teil nur 16-Bit-Adressen kann. Die Bildschirmtastatur (IRQ 1) ist waehrend des Aufrufs maskiert,
;         damit das BIOS dem Treiber keine Tasten wegliest.
_bare_bios_status: db 0
_bare_bios_cf:     db 0
_bare_save_rsp:    dq 0
_bare_save_pic:    db 0
_bare_boot_flag:   db 0                    ; 1: nicht INT aufrufen, sondern den Bootsektor bei 0x7C00 starten (Disk.Boot)
align 4
_bare_regs:        times 36 db 0
                   db 0x13
align 4
_bare_rm_idtr:     dw 0x03FF
                   dd 0

bits 64
_bare_bios_call:                    ; Sektoren lesen
    mov  eax, 0x4200
    jmp  _bare_bios_disk
_bare_bios_write:                   ; Sektoren schreiben (ohne Pruefung)
    mov  eax, 0x4300
_bare_bios_disk:
    mov  [_bare_regs], eax
    xor  eax, eax
    mov  [_bare_regs + 4], eax
    mov  [_bare_regs + 8], eax
    mov  [_bare_regs + 20], eax
    mov  [_bare_regs + 24], eax
    mov  [_bare_regs + 28], eax     ; es und ds = 0
    movzx eax, byte [_bare_drive]
    mov  [_bare_regs + 12], eax     ; dl = Laufwerk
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
    mov  [_bare_bios_op + 1], al    ; Interruptnummer in den Befehl eintragen
    mov  [_bare_save_rsp], rsp
    push qword 0x08
    mov  eax, .pm32
    push rax
    retfq                           ; in den 32-Bit-Kompatibilitaetsmodus

bits 32
.pm32:
    mov  ax, 0x10
    mov  ds, ax
    mov  es, ax
    mov  fs, ax
    mov  gs, ax
    mov  ss, ax
    mov  eax, cr0
    and  eax, 0x7FFFFFFF           ; Paging aus
    mov  cr0, eax
    mov  ecx, 0xC0000080
    rdmsr
    and  eax, 0xFFFFFEFF           ; Long Mode aus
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
    and  eax, 0xFFFFFFFE           ; Protected Mode aus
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
    lidt [_bare_rm_idtr]            ; Interruptvektoren des BIOS (Adresse 0)
    in   al, 0x21
    mov  [_bare_save_pic], al
    or   al, 0x02                   ; IRQ 1 (Tastatur) sperren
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
    mov  al, [_bare_save_pic]       ; Start eines anderen Bootsektors: PIC-Maske wie vorgefunden, dl = Laufwerk, ds = es = 0
    out  0x21, al
    mov  sp, 0x7C00
    jmp  0x0000:0x7C00
.notboot:
    push word [_bare_regs + 30]
    mov  eax, [_bare_regs]
    pop  ds
_bare_bios_op:
    db   0xCD, 0x13                 ; int N (die Nummer steht oben im Befehl)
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
%ifdef IBYT_TRAP
    lidt [_trap_idtr]               ; der BIOS-Aufruf hat die Real-Mode-IDT geladen: unsere wieder setzen
%endif
    pop  r15
    pop  r14
    pop  r13
    pop  r12
    pop  r10
    pop  r9
    pop  r8
    pop  rbp
    pop  rbx
    ret
bits 64
