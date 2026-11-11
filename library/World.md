# Bibliothek `World` (BareMetal, grosses Spielfeld)

Eine Kachelkarte, die viel groesser ist als der Bildschirm: Kamera folgt einem Punkt, gezeichnet wird nur der sichtbare Ausschnitt, Hindernisse werden abgefragt.
Importe: `BasicBare, Keyboard, Bios, Paging, Vbe, Gfx, Clock, Game, World`. `Game.Sheet` muss das Kachelblatt der Karte sein.
Weltkoordinaten sind Pixel (0/0 = linke obere Ecke der Karte). Karte: 1 Byte je Feld, 0 = frei, n = Hindernis mit Kachel n-1.

| Methode | Vorbereitung | Wirkung |
|---|---|---|
| `Setup` | `$pBase` Karte, `$work` Spalten, `$temp` Zeilen | Karte merken |
| `TileSize` | `$base` Kantenlaenge | Kachelgroesse in Pixeln |
| `Ground` | `$base` Farbe | Bodenfarbe |
| `Decor` | `$base` Kachel, `$work` Maske | Bodenschmuck auf etwa jedem (Maske+1)-ten freien Feld |
| `Camera` | `$base` x, `$work` y | Kamera auf Weltpunkt, am Kartenrand geklemmt |
| `Draw` | – | Boden, Schmuck, Hindernisse zeichnen |
| `GetX` / `GetY` | – | `$counter` = linke obere Bildschirmecke in Weltpixeln |
| `Value` | x, y | `$counter` = Kartenwert, 255 ausserhalb |
| `Solid` | x, y | `$counter` = 1 bei Hindernis oder ausserhalb |
| `Free` | x, y, `$temp` halbe Groesse | `$counter` = 1, wenn das Quadrat frei ist |
| `Visible` | x, y, `$temp` Rand | `$counter` = 1, wenn auf dem Bildschirm |

Aufruf: `call World.X(_, base, temp, work, index, counter, slot, value, unit)`, vorher `prepare ...`. Beispiel: `apps/horde/Main.ibyt`.
