# Editor fonts (third party)

[Español](LEEME.md) · **English** · [Português](LEEME.pt.md) · [Русский](LEEME.ru.md) · [Deutsch](LEEME.de.md) · [日本語](LEEME.ja.md)

The editor draws the whole interface with Noto Sans; Japanese glyphs come from
Noto Sans JP, which is merged into the same font. ImGui rasterizes glyphs on
demand, so the Japanese font does not grow the atlas until it is used.

| File | Covers | Source | License |
|------|--------|--------|---------|
| `NotoSans-Regular.ttf` | Latin (es, en, pt, de) and Cyrillic (ru) | github.com/notofonts/notofonts.github.io (`fonts/NotoSans/hinted/ttf/`) | SIL OFL 1.1 (`OFL-NotoSans.txt`) |
| `NotoSans-Bold.ttf` | Same coverage as Regular, in bold (Inspector box titles) | github.com/notofonts/notofonts.github.io (`fonts/NotoSans/hinted/ttf/`) | SIL OFL 1.1 (`OFL-NotoSans.txt`) |
| `NotoSansJP-Regular.otf` | Japanese (kana and kanji) | github.com/notofonts/noto-cjk (`Sans/SubsetOTF/JP/`) | SIL OFL 1.1 (`OFL-NotoSansCJK.txt`) |

They are looked up next to the executable, like `Imagenes/` (see `GUI/Tema/FuentesEditor`).
If they are not found, the editor uses ImGui's default font (Latin only).
