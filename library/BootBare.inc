; ══════════════════════════════════════════════════════════════════════════
; BootBare.inc — Start ohne Betriebssystem (ibyt_bare)
; Wird vom Compiler am Anfang von .text eingebunden (%include "library/BootBare.inc").
;
; Stufe 0   Bootsektor (512 Byte) bei 0x7C00, 16 Bit: laedt den Rest des Images (INT 13h, LBA)
; Stufe 1   ab 0x7E00, 16 -> 32 -> 64 Bit: A20, GDT, Paging (Identity-Mapping der ersten 1 GiB
;           mit 2-MiB-Seiten), Long Mode, SSE einschalten, .bss loeschen
; Stufe 2   Sprung nach _start (ibyt: Start{})
;
; Speicher:  0x1000-0x3FFF Seitentabellen,  0x4000-0x4C0F Speicherkarte des BIOS (E820, siehe Stufe 1),
;            0x4C10 Bootlaufwerk (1 Byte, fuer ibyt_app mit Disk), 0x4C11 Tastaturlayout (0 US, 1 DE),
;            0x4C18 Obergrenze des abgebildeten Speichers (8 Byte, Standard 1 GiB; Paging und Acpi benutzen sie),
;            0x4C40 Treiber-Zeiger fuer Laufwerke ab Nr. 0xE0 (USB, siehe Usb.Mount): +0 Lesen, +8 Schreiben, +16 Info (je 8 Byte),
;            0x4C58 USB-Tastatur: Kopf und Ende des Scancode-Rings (je 4 Byte), 0x4C60 Ring (64 Byte), 0x4CA0 Zeiger auf die USB-Abfrage (8 Byte),
;            0x4CA8 Umleitung BIOS-Laufwerk -> USB-Laufwerk (16 Byte),
;            Stack waechst ab 0x7C00 nach unten (bis 0x4CC0 bleiben rund 12 KB Platz dafuer),
;            Image ab 0x7C00 (kein Platz fuer mehr als 0x9FC00 - 0x7C00 = rund 608 KB)
; Aufruf-Konvention beim Eintritt in _start: rsp = 0x7C00, Interrupts aus, Richtungsflag geloescht.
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
    mov [_bare_drive], dl           ; BIOS uebergibt das Bootlaufwerk in dl
    mov ax, 0x0003                  ; Textmodus 80x25, Bildschirm loeschen
    int 0x10

    ; ── restliche Sektoren (1 .. _BARE_SECTORS-1) nach 0x7E00 laden, je einen Sektor ──
    mov ebx, _bare_image_end        ; Ende des Images (Sektorgrenze, steht am Ende von .pad)
    sub ebx, 0x7C00
    shr ebx, 9                      ; Anzahl Sektoren des ganzen Images
    dec bx                          ; Sektor 0 ist schon da: noch zu lesen
    mov word [_bare_dap_seg], 0
    mov word [_bare_dap_off], 0x7E00
    mov dword [_bare_dap_lba], 1
.next:
    test bx, bx
    jz .loaded
    mov dl, [_bare_drive]
    mov si, _bare_dap
    mov ah, 0x42                    ; erweitertes Lesen (LBA)
    int 0x13
    jc .fail
    add word [_bare_dap_off], 512   ; Zieladresse + 512 (Offset wandert, Segment bleibt)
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
_bare_dap:                          ; Disk Address Packet fuer INT 13h AH=42h
    db 0x10, 0
    dw 1                            ; Anzahl Sektoren
_bare_dap_off: dw 0
_bare_dap_seg: dw 0
_bare_dap_lba: dq 0

; Partitionstabelle (Byte 446..509): ein aktiver Eintrag ab Sektor 1.
; Viele BIOS-Versionen (z.B. Lenovo/Insyde) starten einen USB-Stick nur, wenn die Tabelle einen
; gueltigen, aktiven Eintrag hat. Das Image selbst ignoriert die Tabelle. Typ 0xDA = Daten ohne Dateisystem.
times 446 - ($ - $$) db 0
    db 0x80                         ; aktiv (bootfaehig)
    db 0x00, 0x02, 0x00             ; CHS-Anfang (Sektor 1 -> Zylinder 0, Kopf 0, Sektor 2)
    db 0xDA                         ; Typ
    db 0xFE, 0xFF, 0xFF             ; CHS-Ende: "ausserhalb der CHS-Grenze", es zaehlt LBA
    dd 1                            ; LBA-Anfang
    dd 1                            ; Anzahl Sektoren (nur Platzhalter, der Bootcode kennt die Imagelaenge selbst;
                                    ; ein Sektor passt auf jeden Stick)
times 510 - ($ - $$) db 0
dw 0xAA55

; ══════════════════════ Stufe 1 (ab 0x7E00) ══════════════════════
_bare_stage1:
    mov  al, [_bare_drive]          ; Bootlaufwerk merken: 0x4C10 (ibyt_app-Programme mit Disk lesen es dort)
    mov  [0x4C10], al
    mov  byte [0x4C11], 0           ; Tastaturlayout 0 = US (Keyboard.SetLayout aendert es, Keyboard.Init liest es)
    mov  dword [0x4C18], 0x40000000 ; Obergrenze des abgebildeten Speichers (8 Byte): 1 GiB; Paging.MapAll setzt sie hoeher
    mov  dword [0x4C1C], 0
    mov  dword [0x4C40], 0          ; Zeiger auf die Treiber fuer Laufwerke ab Nr. 0xE0 (USB): Lesen, Schreiben, Info (je 8 Byte); 0 = keiner
    mov  dword [0x4C44], 0
    mov  dword [0x4C48], 0
    mov  dword [0x4C4C], 0
    mov  dword [0x4C50], 0
    mov  dword [0x4C54], 0
    mov  dword [0x4C58], 0          ; USB-Tastatur: Ring-Kopf, -Ende (0x4C58, 0x4C5C), Ring 64 Byte bei 0x4C60, Abfrage-Zeiger bei 0x4CA0
    mov  dword [0x4C5C], 0
    mov  dword [0x4CA0], 0
    mov  dword [0x4CA4], 0
    mov  dword [0x4CA8], 0          ; Umleitung BIOS-Laufwerk 0x80..0x8F -> USB-Laufwerk (16 Byte bei 0x4CA8, siehe Disk.Redirect)
    mov  dword [0x4CAC], 0
    mov  dword [0x4CB0], 0
    mov  dword [0x4CB4], 0
    ; ── Speicherkarte vom BIOS holen (INT 15h, EAX=E820h), solange wir noch im Real Mode sind ──
    ; Ablage bei 0x4000:  +0 "E820" (0x30323845), +4 Anzahl der Eintraege, +8 Eintragsgroesse (24), +12 Flags (Bit 0 = BIOS kann E820),
    ;                     ab +16 die Eintraege: Basis (8 Byte), Laenge (8), Art (4: 1 frei, 2 reserviert, 3 ACPI, 4 ACPI-NVS, 5 defekt),
    ;                     erweiterte Attribute (4). Bis zu 128 Eintraege (bis 0x4C10). Leere Eintraege werden uebersprungen.
    ; Die Bibliothek Memmap liest die Tabelle. Hat das BIOS kein E820, steht Anzahl 0 und Flag 0 da.
    mov dword [0x4000], 0x30323845
    mov dword [0x4004], 0
    mov dword [0x4008], 24
    mov dword [0x400C], 0
    mov di, 0x4010
    xor ebx, ebx
.e820_next:
    mov dword [es:di + 20], 1       ; erweiterte Attribute vorbelegen (Bit 0 = gueltig), falls das BIOS nur 20 Byte liefert
    mov eax, 0xE820
    mov edx, 0x534D4150             ; "SMAP"
    mov ecx, 24
    int 0x15
    jc .e820_end                    ; Carry: nicht unterstuetzt oder keine weiteren Eintraege
    cmp eax, 0x534D4150
    jne .e820_end
    test ecx, ecx
    jz .e820_skip
    mov eax, [es:di + 8]            ; Laenge 0: Eintrag weglassen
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
    in al, 0x92                     ; A20 (schnelle Methode)
    or al, 2
    and al, 0xFE                    ; Bit 0 = Reset, nie setzen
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

    ; Seitentabellen: PML4 0x1000, PDPT 0x2000, PD 0x3000 (512 x 2 MiB = 1 GiB, Identity)
    mov edi, 0x1000
    xor eax, eax
    mov ecx, 3 * 1024
    rep stosd
    mov dword [0x1000], 0x2000 | 3
    mov dword [0x2000], 0x3000 | 3
    mov edi, 0x3000
    mov eax, 0x83                   ; present, writable, 2-MiB-Seite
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
    or eax, 0x80000000              ; Paging an -> Long Mode aktiv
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

    mov rax, cr0                    ; SSE einschalten (ibyt nutzt xmm)
    and ax, 0xFFFB                  ; EM aus
    or ax, 0x2                      ; MP an
    mov cr0, rax
    mov rax, cr4
    or ax, 0x600                    ; OSFXSR + OSXMMEXCPT
    mov cr4, rax
    cld

    mov edi, section..bss.start      ; .bss loeschen
    mov ecx, _bare_bss_end
    sub ecx, edi
    xor eax, eax
    rep stosb

%ifdef IBYT_TRAP
    call _trap_install              ; ibyt_trap: IDT und Fehleranzeige (TrapBare.inc)
%endif
    jmp _start

; ── GDT: Null, 32-Bit-Code (0x08), Daten (0x10), 64-Bit-Code (0x18), 16-Bit-Code (0x20), 16-Bit-Daten (0x28) ──
align 8
_bare_gdt:
    dq 0
    dq 0x00CF9A000000FFFF
    dq 0x00CF92000000FFFF
    dq 0x00AF9A000000FFFF
    dq 0x00009A000000FFFF           ; 0x20: 16-Bit-Code (Basis 0, Grenze 64 KB) fuer den BIOS-Aufruf
    dq 0x000092000000FFFF           ; 0x28: 16-Bit-Daten
_bare_gdt_end:
_bare_gdtr:
    dw _bare_gdt_end - _bare_gdt - 1
    dd _bare_gdt

%ifndef IBYT_LIBDIR
%define IBYT_LIBDIR "library/"
%endif
%strcat _ibyt_thunk, IBYT_LIBDIR, "BiosThunk.inc"
%include _ibyt_thunk
%ifdef IBYT_TRAP
%strcat _ibyt_trapinc, IBYT_LIBDIR, "TrapBare.inc"
%include _ibyt_trapinc
%endif
