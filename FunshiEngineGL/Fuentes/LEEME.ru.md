# Шрифты редактора (сторонние)

[Español](LEEME.md) · [English](LEEME.en.md) · [Português](LEEME.pt.md) · **Русский** · [Deutsch](LEEME.de.md) · [日本語](LEEME.ja.md)

Редактор рисует весь интерфейс шрифтом Noto Sans; японские глифы берутся из
Noto Sans JP, который объединяется с тем же шрифтом. ImGui растеризует глифы
по мере необходимости, поэтому японский шрифт не увеличивает атлас, пока не
используется.

| Файл | Покрывает | Источник | Лицензия |
|------|-----------|----------|----------|
| `NotoSans-Regular.ttf` | латиница (es, en, pt, de) и кириллица (ru) | github.com/notofonts/notofonts.github.io (`fonts/NotoSans/hinted/ttf/`) | SIL OFL 1.1 (`OFL-NotoSans.txt`) |
| `NotoSans-Bold.ttf` | то же покрытие, что и Regular, полужирным (заголовки блоков инспектора) | github.com/notofonts/notofonts.github.io (`fonts/NotoSans/hinted/ttf/`) | SIL OFL 1.1 (`OFL-NotoSans.txt`) |
| `NotoSansJP-Regular.otf` | японский (кана и кандзи) | github.com/notofonts/noto-cjk (`Sans/SubsetOTF/JP/`) | SIL OFL 1.1 (`OFL-NotoSansCJK.txt`) |

Шрифты ищутся рядом с исполняемым файлом, как и `Imagenes/` (см. `GUI/Tema/FuentesEditor`).
Если их нет, редактор использует стандартный шрифт ImGui (только латиница).
