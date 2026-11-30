# Build

**startet nasm und ld automatisch**

## Einbinden

```
import <Build.ibyt>
```

Aufruf: `call Build.Methode(...)` (Registerlisten und Wirkung stehen bei den Methoden unten).

## Überblick

```text
Aufruf, nachdem die .asm-Datei fertig geschrieben und GESCHLOSSEN ist
(Puffer leeren, Datei schließen — sonst sieht nasm eine halbe Datei):
  prepare $pBase: <Zeiger auf "name.asm">     // nullterminiert
  prepare $pTemp: <Zeiger auf "name">         // nullterminiert, Name des Programms
  call Build.Run(keep base, keep work, keep temp, keep value, keep unit, keep counter, keep item, keep admin)
  if_flag carry{ ... }       // carry = Programm wurde erzeugt
  if_flag not_carry{ ... }   // Fehler, ausführliche Meldung steht schon auf stderr
Ablauf:   PATH lesen (/proc/self/environ) -> nasm und ld suchen ->
          nasm -f elf64 -o name.o name.asm -> ld -n -s -o name name.o -> name.o löschen
          (mit `extern "…"` im Programm: ld -s -o name name.o -dynamic-linker … -L… -l:<Bibliothek>, ohne -n)
Fehlt nasm oder ld, erklärt die Meldung, was fehlt und wie man es installiert.
Die .asm-Datei bleibt immer erhalten.
Alle ibyt-Register bleiben erhalten (verändert werden nur rax, rcx, rdx, rsi, rdi, r11).
Die Texte "asm_only" in den Meldungen an den echten Namen der Direktive anpassen.
`Build.pLibs` (Zeiger auf die Namen, je 0-terminiert) und `Build.buildPub8.LibCount` (Anzahl) füllt der Compiler aus den `extern`-Zeilen; Anzahl > 0 = dynamisch binden.
1 = ibyt_bare: nasm -f bin statt elf64, kein ld, Ergebnis <name>.img;  2 = ibyt_app: wie 1, Ergebnis <name>.app
```

## Methoden

### `Build.Fail(_, admin)`

*asm-Methode*

```text
Build.Fail — beendet den Compiler sofort mit Exit-Code 1 (Aufruf, wenn Build.Run einen Fehler meldet)
```

### `Build.Run(keep base, keep work, keep temp, keep value, keep unit, keep counter, keep item, keep admin)`

*asm-Methode*

```text
Build.Run: startet nasm und ld. $base = Name der .asm-Datei (0-terminiert), $temp = Name des Programms (0-terminiert).
Carry = 1: Programm erzeugt. Carry = 0: Fehler (die Meldung steht schon auf stderr). Alle ibyt-Register bleiben erhalten.
```

## Beispiel

```
import <Basic.ibyt>
import <Build.ibyt>

Start{
    // hello.asm liegt fertig geschrieben und geschlossen im aktuellen Ordner; daraus entsteht das Programm "hello"
    $pBase@AsmName: "hello.asm"
    $pTemp@Name: "hello"
    prepare $base@AsmName, $temp@Name
    call Build.Run(keep base, keep work, keep temp, keep value, keep unit, keep counter, keep item, keep admin)
    goto_flag not_carry Fehler
    $pBase@Text: "hello ist fertig\n"
    prepare $base@Text
    call Basic.Print(keep base, item, admin)
    exit

    ->Fehler->
        $pBase@Text: "Fehler: Meldung steht auf stderr\n"
        prepare $base@Text
        call Basic.Print(keep base, item, admin)
}
```
