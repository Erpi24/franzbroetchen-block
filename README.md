# Franzbrötchen Block

Kleines **macOS-Hintergrundtool**: Sobald du nacheinander `f` `r` `a` `n` `z` `b` tippst (wie der Anfang von „Franzbrötchen“), sperrt es den Bildschirm — per simuliertem **⌃⌘Q** (Sperrbildschirm).

Praktisch, wenn du schnell weg musst, ohne zu denken, welche Tastenkombination es war. Oder einfach, weil Franzbrötchen verdient haben, eigene Sicherheitssoftware zu bekommen.

## Voraussetzungen

- macOS (getestet mit Apple Silicon / Intel)
- Xcode Command Line Tools (`clang`, `plutil`, `codesign`)
- Zwei Berechtigungen unter **Systemeinstellungen → Datenschutz & Sicherheit**:
  - **Eingabeüberwachung** (Input Monitoring)
  - **Bedienungshilfen** (Accessibility) — für das Auslösen der Sperrtaste

Beim ersten Start fragt das Tool per Systemdialog nach diesen Rechten. Danach erscheint in den Logs (Console.app, Filter `FB-Block`) einmal `FB-Block aktiv`.

## Installation

```bash
git clone https://github.com/Erpi24/franzbroetchen-block.git
cd franzbroetchen-block
./fb-block.sh install
```

Das Skript:

1. Kompiliert `fb-block.c` zu einer unsichtbaren App (`LSUIElement`) unter `~/Applications/FB-Block.app`
2. Legt einen **LaunchAgent** (`local.fb-block`) an und startet ihn
3. Der Dienst startet bei jeder Anmeldung neu (`KeepAlive`)

## Bedienung

| Befehl | Wirkung |
|--------|---------|
| `./fb-block.sh install` | Bauen, installieren, LaunchAgent starten (Standard) |
| `./fb-block.sh status` | `launchctl print` für den Dienst |
| `./fb-block.sh restart` | Dienst neu starten |
| `./fb-block.sh uninstall` | LaunchAgent und App entfernen |

## So funktioniert es

- Ein **Event Tap** lauscht nur auf Tastendrücke (kein Mitschreiben von Text).
- Es wird eine Kette `franzb` erkannt (Groß/Klein egal).
- Zwischen zwei Tasten dürfen höchstens ca. **4 Sekunden** liegen, sonst wird die Kette zurückgesetzt.
- Bei Modifiern (⌘, ⌃, …) oder Mausklicks wird die Kette verworfen.
- Bei Treffer: synthetisches **Control+Command+Q** → Sperrbildschirm.

Der Trigger ist in `fb-block.c` als `trigger[]` definiert — bei Bedarf anpassen und `./fb-block.sh install` erneut ausführen.

## Manuell bauen (ohne LaunchAgent)

```bash
clang -std=c17 -Os -Wall -Wextra -Werror fb-block.c \
  -framework ApplicationServices -o fb-block
./fb-block
```

Dann Berechtigungen setzen und im Vordergrund laufen lassen (für Tests).

## Lizenz

MIT — siehe [LICENSE](LICENSE).