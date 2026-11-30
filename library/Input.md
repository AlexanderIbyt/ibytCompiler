# Input – Tastenzustand unabhängig vom Bildtakt

**Datei:** `library/Input.ibyt` · nur BareMetal (`ibyt_bare`), braucht Keyboard und Clock.

## Wozu
Spiele, die die Taste nur einmal je Bild abfragen, reagieren träge oder führen alte Tastenfolgen nach dem Loslassen weiter aus.
`Input` merkt sich je Spieltaste (links, rechts, hoch, runter, Leertaste) den **echten Zustand** und die **Zeit** der letzten Änderung (`Clock.Ms`).
Die Wiederholzeichen der Tastatur zählen nicht. Loslassen wirkt sofort. Ein kurzes Antippen zwischen zwei Abfragen geht nicht verloren (genau ein Schritt).

## Methoden
| Methode | Ergebnis |
|---|---|
| `Input.Sample` | Tastatur leeren, Zustand und Zeit nachführen. So oft wie möglich aufrufen (auch im Warten aufs nächste Bild). |
| `Input.Take` | `$base` = Ereignisse seit dem letzten Take (Bits wie `Game.Poll`: 4 hoch, 8 runter, 16 Leertaste, 32 Esc, 64 Enter, 128 P, 256 B/0), `$counter` = letztes Zeichen. Links/rechts gehören `Dir`. |
| `Input.Dir` | `$base` = -1 links, 0, +1 rechts. Gehalten oder angetippt; bei beiden Tasten gewinnt die neuere. |
| `Input.Held` | `$base` = gerade gehaltene Tasten (1 links, 2 rechts, 4 hoch, 8 runter, 16 Leertaste). |
| `Input.Clear` | alles vergessen. |

## Spielschleife
```
->Loop
    call Input.Sample(=)
    call Input.Take(=)          // Ereignisse, $counter = letztes Zeichen
    ...
    call Input.Dir(=)           // $base = -1/0/+1
    ... Update, Draw ...
    prepare $base: 60 call Game.Tick(=)     // zeigt das Bild, statt Game.Frame
->Wait
    call Input.Sample(=)
    call Clock.Pump(=)
    call Game.Due(=)
    compare ( $counter = 0 ) goto_true Wait
    goto Loop↑
```

## Wichtig: Controller gründlich leeren
Der PS/2-Controller liefert jedes Byte erst etwa 1 ms nach dem vorherigen. Wer nur liest, solange gerade etwas bereitliegt, holt pro Bild nur ein bis zwei Bytes ab.
Beim Halten einer Taste erzeugt die Tastatur aber etwa 60 Bytes pro Sekunde (`E0 4B` je Wiederholung). Es entsteht ein Rückstau, der nach dem Loslassen noch lange nachläuft.
`Sample` wartet deshalb nach jedem empfangenen Byte bis zu etwa 1,5 ms auf das nächste. Ohne Tastaturverkehr kostet das nichts.
Gemessen auf einem Notebook (33 ms je Bild): ohne diese Wartezeit lief der Schläger nach langem Halten sekundenlang nach, mit ihr stoppt er sofort.

## Sicherung gegen verlorenes Loslassen
Hat die Tastatur nachweislich wiederholt und kommt für eine gehaltene Taste 150 ms lang kein Zeichen mehr (vor der ersten Wiederholung 1,1 s), gilt sie als losgelassen. `Stat` zeigt mit Nummer 6, wie oft das nötig war.

## Messwerte (`Input.Stat`)
0 Zeichen, 1 Drücke, 2 Loslassen, 3 größter Stapel je Sample, 5 Tastatur wiederholt, 6 Sicherungen. Brix zeigt sie mit der Taste K.

## Grenzen
- Der Zustand kommt aus `Keyboard.Down`. `Sample` liest den Stand des Rohbyte-Rings (`Keyboard.keyboardPri8+7`) und braucht deshalb die aktuelle `Keyboard.ibyt`.
- Echte Unterbrechungen (IRQ1 / USB-MSI) sind noch nicht umgesetzt; `Sample` fragt per Polling.
- Getestet: Brix in QEMU (Halten, Loslassen, Richtungswechsel, 3 Antipper = 3 Schritte) und auf einem Notebook mit PS/2-Tastatur (langes Halten, schneller Richtungswechsel).
