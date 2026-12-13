# Fontes do editor (terceiros)

[Español](LEEME.md) · [English](LEEME.en.md) · **Português** · [Русский](LEEME.ru.md) · [Deutsch](LEEME.de.md) · [日本語](LEEME.ja.md)

O editor desenha toda a interface com Noto Sans; os glifos japoneses vêm da
Noto Sans JP, que é mesclada na mesma fonte. O ImGui rasteriza os glifos sob
demanda, então a fonte japonesa não aumenta o atlas até ser usada.

| Arquivo | Cobre | Origem | Licença |
|---------|-------|--------|---------|
| `NotoSans-Regular.ttf` | latim (es, en, pt, de) e cirílico (ru) | github.com/notofonts/notofonts.github.io (`fonts/NotoSans/hinted/ttf/`) | SIL OFL 1.1 (`OFL-NotoSans.txt`) |
| `NotoSans-Bold.ttf` | a mesma cobertura da Regular, em negrito (títulos das caixas do Inspector) | github.com/notofonts/notofonts.github.io (`fonts/NotoSans/hinted/ttf/`) | SIL OFL 1.1 (`OFL-NotoSans.txt`) |
| `NotoSansJP-Regular.otf` | japonês (kana e kanji) | github.com/notofonts/noto-cjk (`Sans/SubsetOTF/JP/`) | SIL OFL 1.1 (`OFL-NotoSansCJK.txt`) |

Elas são procuradas junto ao executável, como `Imagenes/` (veja `GUI/Tema/FuentesEditor`).
Se não forem encontradas, o editor usa a fonte padrão do ImGui (somente latim).
