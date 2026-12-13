# エディターのフォント（サードパーティ）

[Español](LEEME.md) · [English](LEEME.en.md) · [Português](LEEME.pt.md) · [Русский](LEEME.ru.md) · [Deutsch](LEEME.de.md) · **日本語**

エディターは UI 全体を Noto Sans で描画します。日本語のグリフは Noto Sans JP から
取り、同じフォントに統合します。ImGui はグリフを必要に応じてラスタライズするため、
日本語フォントは使われるまでアトラスを大きくしません。

| ファイル | 対象 | 入手元 | ライセンス |
|----------|------|--------|------------|
| `NotoSans-Regular.ttf` | ラテン文字（es、en、pt、de）とキリル文字（ru） | github.com/notofonts/notofonts.github.io (`fonts/NotoSans/hinted/ttf/`) | SIL OFL 1.1 (`OFL-NotoSans.txt`) |
| `NotoSans-Bold.ttf` | Regular と同じ範囲の太字（インスペクターのボックスの見出し） | github.com/notofonts/notofonts.github.io (`fonts/NotoSans/hinted/ttf/`) | SIL OFL 1.1 (`OFL-NotoSans.txt`) |
| `NotoSansJP-Regular.otf` | 日本語（かなと漢字） | github.com/notofonts/noto-cjk (`Sans/SubsetOTF/JP/`) | SIL OFL 1.1 (`OFL-NotoSansCJK.txt`) |

`Imagenes/` と同じく実行ファイルの隣から探します（`GUI/Tema/FuentesEditor` を参照）。
見つからない場合、エディターは ImGui の既定フォント（ラテン文字のみ）を使います。
