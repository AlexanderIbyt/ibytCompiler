# Hda

**Soundkarte Intel HD Audio: Ton und Klangdaten über den Analogausgang (nur mit ibyt_bare und ibyt_app).**

## Einbinden

```
import <Pci.ibyt>
import <Paging.ibyt>
import <Hda.ibyt>
import <Keyboard.ibyt>     (nur für Hda.Update)
```

Aufruf: `call Hda.Methode(...)` (Registerlisten und Wirkung stehen bei den Methoden unten). Pci und Paging müssen mit eingebunden sein (Bibliotheken binden sich nicht gegenseitig ein).

## Überblick

```text

Aufgabe:    Sound-Treiber für ibytBMS. Stufe 2: Mischer mit 5 Stimmen und Lautstärke (Standard 50). Findet einen HD-Audio-Controller mit analogem Ausgang (Lautsprecher, Kopfhörer,
            Line-Out), setzt ihn zurück, sucht im Codec den Weg vom Ausgangsanschluss zum Wandler (DAC), schaltet alles ein
            und spielt Töne (Rechteck) und fertige Klangdaten (16 Bit, Stereo, 48000 Hz) ab, bis zu 5 gleichzeitig.
Verfahren:  Der Controller wird über seinen Registerblock im Speicher (MMIO, PCI-BAR0) bedient. Befehle an den Codec gehen über
            den Befehlsring CORB, die Antworten kommen im Antwortring RIRB. Der Codec ist ein Baum von Bausteinen (Nodes):
            Wandler (DAC), Mischer, Wähler und Anschlüsse (Pins). Init geht alle Anschlüsse durch, die ein Lautsprecher,
            Kopfhörer oder Line-Out sind und angeschlossen sein können, sucht den Weg zu einem Wandler (höchstens 5 Stufen),
            schaltet jeden Baustein auf diesem Weg ein (Strom, Lautstärke 0 dB, Auswahl, Ausgang frei) und lässt alle Wandler
            Datenstrom 1 spielen. Die Klangdaten laufen über einen Ringpuffer (64 KiB, zwei Teile), den der Controller selbst
            liest (DMA). Das Programm füllt den Ring nach, solange der Controller liest (Polling, kein Interrupt).
            Gibt es mehrere Controller (zum Beispiel Mainboard und HDMI der Grafikkarte), nimmt Init den ersten, der einen
            analogen Ausgang hat.
Benutzen:   import <Pci.ibyt>  import <Paging.ibyt>  import <Hda.ibyt>      (Bibliotheken binden sich nicht gegenseitig ein)
            prepare $base: Platz call Paging.MapAll(keep base, focus counter, item, admin)           vorher einmal: der Registerblock liegt im oberen Adressraum
            call Hda.Need(focus counter)                                      → $counter = Bytes, die der Arbeitsbereich haben muss
            prepare $base: Platz call Hda.Init(keep base, keep work, keep temp, keep index, keep slot, keep value, keep unit, focus counter, item, admin)
                                                                              → Carry = 1: bereit; Carry = 0: $counter = Fehlercode (siehe unten)
            prepare $base: Hz, $temp: ms call Hda.Tone(_, keep base, keep temp, item, admin)     → Rechteckton, kehrt zurück, wenn er gespielt ist (Hz = 0: Pause)
            prepare $base: Zeiger, $work: Bytes call Hda.Play(_, keep base, keep work, item, admin)   → spielt Klangdaten, kehrt zurück, wenn sie gespielt sind
            Für Spiele (nichts blockiert): Töne und Klangdaten starten als Stimmen, ein Aufruf je Bild hält alles am Laufen:
          prepare $base: Hz, $temp: ms call Hda.Beep(_, keep base, keep temp, focus counter, item, admin)   → Ton als Stimme, $counter = Nummer 0 bis 4
          prepare $base: Zeiger, $work: Bytes call Hda.Sample(_, keep base, keep work, focus counter, item, admin)  → Effekt als Stimme (Daten müssen stehen bleiben)
          prepare $base: Zeiger, $work: Bytes call Hda.Music(_, keep base, keep work, focus counter, item, admin)   → wie Sample, beginnt am Ende von vorn
          prepare $base: Nummer call Hda.StopVoice(keep base)                → beendet eine Stimme (255 = alle)
          prepare $base: Nummer, $work: 0 bis 100 call Hda.VoiceVolume(keep base, keep work)   → Lautstärke einer Stimme (100 = Standard)
          prepare $base: 0 bis 100 call Hda.Volume(keep base)                → Gesamtlautstärke; Init stellt 50 ein (Verstärkung wächst mit dem Quadrat)
          call Hda.Update(_, keep base, keep temp, keep work, keep index, keep slot, keep value, keep unit, item, admin)
              → einmal je Bild in die Spielschleife: füllt den Klang nach und wertet die Tasten + und - am Ziffernblock aus (je Druck 5 Punkte,
                beim Halten alle 0,1 s). Braucht import <Keyboard.ibyt> und Keyboard.TryKey in derselben Schleife. Ohne Tasten: Hda.Pump.
          Fünf Stimmen: zum Beispiel Musik und vier Effekte. Sind alle belegt, ersetzt eine neue die mit der kürzesten Restzeit.
          Alle Stimmen laufen mit 48000 Takten je Sekunde; Hda.Tone und Hda.Play (blockierend) benutzen dieselben Stimmen.
          prepare $base: Nummer call Hda.Info(keep base, focus counter)                      → $counter = Wert (Nummern siehe unten)
            prepare $base: Node, $work: Befehl call Hda.Verb(keep base, keep work, focus counter, item, admin)  → Carry = 1: $counter = Antwort des Codecs (Befehl 20 Bit, zum Beispiel 0xF0009 = Fähigkeiten)
            Platz: 4096-ausgerichtete Adresse unter 4 GiB in abgebildetem Speicher, Need() Bytes frei und danach dem Treiber vorbehalten.
            Klangdaten: 16 Bit mit Vorzeichen, links, rechts, links, rechts ... (ein Takt = 4 Byte), 48000 Takte je Sekunde.
            Die Zahl der Bytes ist ein Vielfaches von 4 (sonst wird abgerundet).
Fehlercodes: 1 kein HD-Audio-Controller gefunden
            2 Registerblock nicht abgebildet (vorher Paging.MapAll aufrufen)
            3 Controller-Reset hängt (Zeitüberschreitung)
            4 kein Codec meldet sich nach dem Reset
            5 BAR0 unbrauchbar (Ein-/Ausgabe-BAR, 0 oder Controller antwortet nicht)
            6 Platz nicht 4096-ausgerichtet oder über 4 GiB
            7 Controller hat keinen Ausgabestrom
            8 Befehlsring und Antwortring laufen nicht (Zeitüberschreitung)
            9 Codec antwortet nicht oder hat keine Audiofunktion
            10 Codec hat keinen analogen Ausgang (Lautsprecher, Kopfhörer, Line-Out) mit Weg zu einem Wandler
Info:       0 Hersteller und Gerät des Codecs (Vendor-ID << 16 | Device-ID)   1 Codec-Adresse am Controller (0 bis 14)
            2 Zahl der eingeschalteten Ausgangsanschlüsse                      3 Zahl der eingeschalteten Wandler
            4 PCI-Adresse des Controllers (Bus<<16 | Gerät<<11 | Funktion<<8) 5 Basisadresse des Registerblocks
            6 Node-Nummer der Audiofunktion des Codecs                         7 aktuelle Gesamtlautstärke 0 bis 100
            8 gespielte Bytes insgesamt  9 gemischte Bytes insgesamt  10 LPIB  11 Strom-Steuerung (Byte 0) und Zustand (Byte 3)
            12 Zahl der Aussetzer (Ring leer gelaufen)  13 größte Lücke zwischen zwei Pump-Aufrufen in ms  14 Zähler 12 und 13 auf Null
Hinweise:   Die Verstärker im Codec stehen auf 0 dB; die Lautstärke regelt der Mischer in Software (Gesamtlautstärke 0 bis 100). Bei Notebooks mit
            besonderer Verdrahtung (GPIO für den Lautsprecher-Verstärker) kann Stille herauskommen; dort fehlt ein Sonderfall.
            Läuft auf echter Hardware (Lenovo ideapad 110) und in QEMU. Kein Interrupt, alles Polling.
```

## Methoden

### `Hda.Need(focus counter)`

*asm-Methode*

```text
Need: Größe des Arbeitsbereichs → $counter (r12) = Bytes (Ringe und Liste 4 KiB, Klangring 64 KiB).
```

### `Hda.Init(keep base, keep work, keep temp, keep index, keep slot, keep value, keep unit, focus counter, item, admin)`

*asm-Methode*

```text
Init: findet einen HD-Audio-Controller mit analogem Ausgang, setzt ihn zurück und schaltet den Weg zum Ausgang ein.
$base = Platz (4096-ausgerichtet, unter 4 GiB). Carry = 1: bereit. Carry = 0: $counter = Fehlercode.
Verändert: rax, rcx, rdx, rsi, rdi, r11, r12.
```

### `Hda.Info(keep base, focus counter)`

*asm-Methode*

```text
Info: $base = Nummer → $counter (r12) = Wert (siehe Kopf). Carry = 0: Nummer unbekannt oder Init nicht gelaufen.
```

### `Hda.Beep(_, keep base, keep temp, focus counter, item, admin)`

*asm-Methode*

```text
Beep: Rechteckton als Stimme starten, kehrt sofort zurück. $base = Hz, $temp = Dauer in ms.
Carry = 1: $counter = Nummer der Stimme (0 bis 4). Carry = 0: Init lief nicht oder Frequenz 0.
Sind alle fünf Stimmen belegt, wird die mit der kürzesten Restzeit ersetzt.
```

### `Hda.Sample(_, keep base, keep work, focus counter, item, admin)`

*asm-Methode*

```text
Sample: Klangdaten als Stimme starten, kehrt sofort zurück. $base = Zeiger (16 Bit, Stereo, 48000 Hz), $work = Bytes (Vielfaches von 4).
Carry = 1: $counter = Nummer der Stimme. Die Daten müssen bis zum Ende stehen bleiben.
```

### `Hda.Music(_, keep base, keep work, focus counter, item, admin)`

*asm-Methode*

```text
Music: wie Sample, aber die Stimme beginnt am Ende von vorn (Hintergrundmusik), bis StopVoice sie beendet.
```

### `Hda.StopVoice(keep base)`

*asm-Methode*

```text
StopVoice: beendet eine Stimme. $base = Nummer 0 bis 4; größere Zahlen (zum Beispiel 255) beenden alle.
```

### `Hda.VoiceVolume(keep base, keep work)`

*asm-Methode*

```text
VoiceVolume: Lautstärke einer Stimme. $base = Nummer 0 bis 4, $work = 0 bis 100 (100 = Standard). Wirkt zusätzlich zur Gesamtlautstärke.
```

### `Hda.Volume(keep base)`

*asm-Methode*

```text
Volume: Gesamtlautstärke. $base = 0 bis 100 (Init stellt 50 ein). Die Verstärkung wächst mit dem Quadrat: 50 ist mittel, 25 leise.
```

### `Hda.Update(_, keep base, keep temp, keep work, keep index, keep slot, keep value, keep unit, item, admin)`

*asm-Methode*

```text
Update: einmal je Bild in die Spielschleife. Ruft Pump auf und wertet die Tasten + und - am Ziffernblock aus
(je Druck 5 Punkte; beim Halten nach 0,4 s alle 0,1 s). Braucht import <Keyboard.ibyt> und Keyboard.TryKey in der Schleife.
Carry = 0: Init lief nicht. Verändert: rax, rcx, rdx, rsi, rdi, r11.
```

### `Hda.Pump(_, keep base, keep temp, keep work, keep index, keep slot, keep value, keep unit, item, admin)`

*asm-Methode*

```text
Pump: mischt die Stimmen in den Klangring (85 ms im Voraus). Nicht blockierend; ohne Tasten statt Update benutzen.
Hört das Programm auf zu pumpen, läuft der Ring als Stille weiter. Verändert: rax, rcx, rdx, rsi, rdi, r11.
```

### `Hda.Tone(_, keep base, keep temp, item, admin)`

*asm-Methode*

```text
Tone (wartet): Rechteckton. $base = Frequenz in Hz (0 = Pause), $temp = Dauer in ms. Kehrt zurück, wenn der Ton gespielt ist.
Carry = 1: gespielt, Carry = 0: Init lief nicht oder der Controller antwortet nicht.
Der Klangstrom läuft zwischen den Aufrufen als Stille weiter (kein Knacken, kein Abschneiden).
```

### `Hda.Play(_, keep base, keep work, item, admin)`

*asm-Methode*

```text
Play: Klangdaten abspielen. $base = Zeiger, $work = Bytes (Vielfaches von 4). Kehrt zurück, wenn alles gespielt ist.
Format: 16 Bit mit Vorzeichen, links, rechts, links, rechts ..., 48000 Takte je Sekunde.
Carry = 1: gespielt, Carry = 0: Init lief nicht oder der Controller antwortet nicht.
```

### `Hda.Stop(_)`

*asm-Methode*

```text
Stop: hält den Klangstrom an (der nächste Tone oder Play startet ihn neu). Der Strom läuft sonst als Stille weiter.
```

### `Hda.Verb(keep base, keep work, focus counter, item, admin)`

*asm-Methode*

```text
Verb: schickt einen beliebigen Befehl an den Codec (zum Untersuchen und für Sonderfälle).
$base = Node, $work = Befehl (20 Bit: Befehlsnummer und Daten, zum Beispiel 0xF0009 liest die Fähigkeiten). Carry = 1: $counter = Antwort.
Carry = 0: Init lief nicht oder der Codec antwortet nicht. Verändert: rax, rcx, rdx, rsi, rdi, r11, r12.
```

## Beispiel Spielschleife

```
import <Keyboard.ibyt>
...
call Hda.Init(...)                     // Lautstärke 50
call Keyboard.Init(=)
$base@Data: Musik  $work@Bytes: 96000
prepare $base@Data, $work@Bytes
call Hda.Music(_, keep base, keep work, focus counter, item, admin)
loop (...){
    call Keyboard.TryKey(=)
    call Hda.Update(_, keep base, keep temp, keep work, keep index, keep slot, keep value, keep unit, item, admin)
    ...                                // Spiel; Effekt mit Hda.Beep oder Hda.Sample
}
```

## Beispiel

```
ibyt_bare
import <BasicBare.ibyt>
import <Pci.ibyt>
import <Paging.ibyt>
import <Hda.ibyt>

Start{
    $base@Space: 0x800000
    prepare $base@Space
    call Paging.MapAll(keep base, focus counter, item, admin)

    $base@Space: 0x1400000                 // Arbeitsbereich für den Treiber (Hda.Need() Bytes)
    prepare $base@Space
    call Hda.Init(keep base, keep work, keep temp, keep index, keep slot, keep value, keep unit, focus counter, item, admin)
    goto_flag not_carry Fehler

    $base@Hz: 440
    $temp@Ms: 500
    prepare $base@Hz, $temp@Ms
    call Hda.Tone(_, keep base, keep temp, item, admin)
    exit

    ->Fehler
    prepare $pBase: "No sound card.\n" call BasicBare.Print(keep base, item)
    exit
}
```
