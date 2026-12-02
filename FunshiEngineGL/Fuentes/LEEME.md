# Fuentes del editor (terceros)

El editor dibuja toda la interfaz con Noto Sans; los glifos japoneses salen de
Noto Sans JP, que se fusiona sobre la misma fuente. ImGui rasteriza los glifos a
demanda, asi que la fuente japonesa no infla el atlas hasta que se usan.

| Archivo | Cubre | Origen | Licencia |
|---------|-------|--------|----------|
| `NotoSans-Regular.ttf` | latin (es, en, pt, de) y cirilico (ru) | github.com/notofonts/notofonts.github.io (`fonts/NotoSans/hinted/ttf/`) | SIL OFL 1.1 (`OFL-NotoSans.txt`) |
| `NotoSansJP-Regular.otf` | japones (kana y kanji) | github.com/notofonts/noto-cjk (`Sans/SubsetOTF/JP/`) | SIL OFL 1.1 (`OFL-NotoSansCJK.txt`) |

Se buscan junto al ejecutable como `Imagenes/` (ver `GUI/Tema/FuentesEditor`).
Si no se encuentran, el editor usa la fuente por defecto de ImGui (solo latin).
