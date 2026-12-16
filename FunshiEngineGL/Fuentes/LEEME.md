# Fuentes del editor (terceros)

**Español** · [English](LEEME.en.md) · [Português](LEEME.pt.md) · [Русский](LEEME.ru.md) · [Deutsch](LEEME.de.md) · [日本語](LEEME.ja.md)

El editor dibuja toda la interfaz con Noto Sans; los glifos japoneses salen de
Noto Sans JP, que se fusiona sobre la misma fuente. ImGui rasteriza los glifos a
demanda, asi que la fuente japonesa no infla el atlas hasta que se usan.

| Archivo | Cubre | Origen | Licencia |
|---------|-------|--------|----------|
| `NotoSans-Regular.ttf` | latin (es, en, pt, de) y cirilico (ru) | github.com/notofonts/notofonts.github.io (`fonts/NotoSans/hinted/ttf/`) | SIL OFL 1.1 (`OFL-NotoSans.txt`) |
| `NotoSans-Bold.ttf` | la misma cobertura que la Regular, en negrita (títulos de las cajas del Inspector) | github.com/notofonts/notofonts.github.io (`fonts/NotoSans/hinted/ttf/`) | SIL OFL 1.1 (`OFL-NotoSans.txt`) |
| `NotoSansMono-Regular.ttf` | fuente monoespaciada (latín, cirílico, símbolos y cajas) para la terminal integrada | github.com/notofonts/notofonts.github.io (`fonts/NotoSansMono/hinted/ttf/`) | SIL OFL 1.1 (`OFL-NotoSans.txt`) |
| `NotoSansJP-Regular.otf` | japones (kana y kanji) | github.com/notofonts/noto-cjk (`Sans/SubsetOTF/JP/`) | SIL OFL 1.1 (`OFL-NotoSansCJK.txt`) |

Se buscan junto al ejecutable como `Imagenes/` (ver `GUI/Tema/FuentesEditor`).
Si no se encuentran, el editor usa la fuente por defecto de ImGui (solo latin).
