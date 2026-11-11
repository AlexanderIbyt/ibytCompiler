# Keyboard

**PS/2- und USB-Tastatur ohne Betriebssystem (nur mit ibyt_bare, zusammen mit BasicBare benutzen).**

## Einbinden

```
import <Keyboard.ibyt>
```

Aufruf: `call Keyboard.Methode(...)` (Registerlisten und Wirkung stehen bei den Methoden unten).

## Überblick

```text
Liest den Tastaturcontroller direkt (Ports 0x60 Daten, 0x64 Status), ohne Interrupts (Polling).
Wandelt Scancodes (Set 1, so liefern es BIOS und QEMU) in Zeichen um: Shift, Caps Lock, AltGr, Ziffernblock.
Layouts: 0 = US (Standard), 1 = Deutsch. Zeichensatz wie der VGA-Textmodus (CP437): ä ö ü ß stehen auf 0x84, 0x94, 0x81, 0xE1.
Zeichen sind 1..255. Sondertasten (Pfeile, Pos1, Ende, Entf, Bild) liefern Codes ab 256, damit kein druckbares Zeichen
verloren geht (zum Beispiel § auf Code 21). Enter, Rückschritt, Tab und Esc sind die normalen Steuerzeichen 10, 8, 9, 27.
Benutzen:  import <BasicBare.ibyt>  import <Keyboard.ibyt>   call Keyboard.Init()   call Keyboard.GetKey()
```

## USB-Tastatur

Nach `Usb.KeyStart` (Bibliothek Usb) liefern `TryKey` und `GetKey` auch die Tasten einer USB-Tastatur: Der USB-Treiber legt Scancodes in einen Ring bei 0x4C60, `TryKey` liest ihn vor dem PS/2-Port. Layout, Shift, AltGr und Sondertasten gelten gleich. Ohne PS/2-Controller (Port 0x64 liest 0xFF) bleibt nur USB.

## Tastencodes

| Taste | Code | Define |
|---|---|---|
| Rückschritt, Tab, Enter, Esc | 8, 9, 10, 27 | `KB_BACKSPACE`, `KB_TAB`, `KB_ENTER`, `KB_ESC` |
| Pfeil hoch, runter, links, rechts | 256, 257, 258, 259 | `KB_UP`, `KB_DOWN`, `KB_LEFT`, `KB_RIGHT` |
| Pos1, Ende, Bild hoch, Bild runter, Entf | 260, 261, 262, 263, 264 | `KB_HOME`, `KB_END`, `KB_PGUP`, `KB_PGDOWN`, `KB_DELETE` |
| alles andere | 1..255 | Zeichen im PC-Zeichensatz (CP437), zum Beispiel ä = 132, ö = 148, ü = 129, ß = 225 |

Umschalter (Shift, Strg, Alt, Caps Lock) liefern selbst keinen Code. Caps Lock wirkt nur auf a..z.

## Beispiel

Eine Taste holen und anzeigen (getestet in QEMU; auf echter Hardware noch nicht):

```
ibyt_bare
import <BasicBare.ibyt>
import <Keyboard.ibyt>

Start{
    call Keyboard.Init()

    ->Again
        call Keyboard.GetKey(_, focus base)
        compare($base > 255) goto_true Again↑      // Pfeile und Co. überspringen
        call BasicBare.PutChar()
        goto Again↑
}
```

`TryKey` wartet nicht: Carry = 1 heißt „Taste da“, Carry = 0 „nichts gedrückt“ (für Schleifen, die nebenbei etwas anderes tun).

## Grenzen

- Nur PS/2 (Ports 0x60 und 0x64). Auf Rechnern mit reiner USB-Tastatur funktioniert das, wenn das BIOS „USB Legacy Support“ anbietet (es spiegelt die USB-Tastatur dann als PS/2 vor); ein eigener USB-Treiber fehlt noch.
- Keine Interrupts, kein Tastaturpuffer: wer zu selten abfragt, verliert Tasten.
- Die Tabellen liegen im Quelltext (`db`-Zeilen am Ende von `TryKey`) und werden mit `tools/gen_keytab.py` erzeugt. Weitere Layouts: Skript erweitern, Tabellen neu einfügen, `imul eax, eax, 384` bleibt (3 × 128 Byte je Layout).

## Methoden

### `Keyboard.Init`

*asm-Methode*

```text
Leert den Tastaturpuffer, schaltet die Tastatur ein und uebernimmt das Layout, das ibytBMS (layout us|de) bei 0x4C11 hinterlassen
hat (Standard US). Einmal am Programmanfang aufrufen.
```

### `Keyboard.SetLayout`

*asm-Methode*

```text
$base = 0 (US) oder 1 (Deutsch): stellt das Tastaturlayout um. Andere Werte werden ignoriert.
```

### `Keyboard.Reboot`

*asm-Methode*

```text
Neustart des Rechners. Kehrt nicht zurueck. Es werden nacheinander drei Wege versucht, weil nicht jeder Rechner auf alle hoert:
1. Reset-Leitung ueber den Tastaturcontroller (Port 0x64, Befehl 0xFE; vorher warten, bis der Controller bereit ist),
2. Reset-Register des Chipsatzes (Port 0xCF9: 0x02, dann 0x06; moderne Notebooks und Mainboards),
3. Dreifachfehler der CPU (leere IDT laden und einen Interrupt ausloesen): das erzwingt einen Reset.
```

### `Keyboard.TryKey(_, focus base)`

*asm-Methode*

```text
Holt eine Taste, ohne zu warten.
Carry = 1: $base = Zeichen (1..255, CP437) oder Sondertaste (ab 256, KB_...). Carry = 0: nichts gedrueckt.
Loslassen, Shift, Strg, Alt und unbekannte Tasten liefern kein Zeichen (die Methode liest dann weiter).
Verändert: rax, rcx, rdx, rsi, rdi, r11.
```

### `Keyboard.GetKey(_, focus base)`

*asm-Methode*

```text
Wartet auf eine Taste. $base = Zeichen (1..255) oder Sondertaste (ab 256, KB_...), Carry immer 1.
Verändert: rax, rcx, rdx, rsi, rdi, r11.
```

