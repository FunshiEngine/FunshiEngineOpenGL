# Schriftarten des Editors (Drittanbieter)

[Español](LEEME.md) · [English](LEEME.en.md) · [Português](LEEME.pt.md) · [Русский](LEEME.ru.md) · **Deutsch** · [日本語](LEEME.ja.md)

Der Editor zeichnet die gesamte Oberfläche mit Noto Sans; die japanischen
Glyphen stammen aus Noto Sans JP, die in dieselbe Schrift eingebunden wird.
ImGui rastert Glyphen bei Bedarf, daher vergrößert die japanische Schrift den
Atlas erst, wenn sie verwendet wird.

| Datei | Abdeckung | Herkunft | Lizenz |
|-------|-----------|----------|--------|
| `NotoSans-Regular.ttf` | Lateinisch (es, en, pt, de) und Kyrillisch (ru) | github.com/notofonts/notofonts.github.io (`fonts/NotoSans/hinted/ttf/`) | SIL OFL 1.1 (`OFL-NotoSans.txt`) |
| `NotoSans-Bold.ttf` | Gleiche Abdeckung wie Regular, fett (Titel der Inspector-Boxen) | github.com/notofonts/notofonts.github.io (`fonts/NotoSans/hinted/ttf/`) | SIL OFL 1.1 (`OFL-NotoSans.txt`) |
| `NotoSansJP-Regular.otf` | Japanisch (Kana und Kanji) | github.com/notofonts/noto-cjk (`Sans/SubsetOTF/JP/`) | SIL OFL 1.1 (`OFL-NotoSansCJK.txt`) |

Sie werden neben der ausführbaren Datei gesucht, wie `Imagenes/` (siehe `GUI/Tema/FuentesEditor`).
Werden sie nicht gefunden, verwendet der Editor die Standardschrift von ImGui (nur Lateinisch).
