# ログ

[Español](README.md) · [English](README.en.md) · [Português](README.pt.md) · [Русский](README.ru.md) · [Deutsch](README.de.md) · **日本語**

アプリは起動するたびに、ここへ `FunshiEngineGL_YYYYMMDD_HHMMSS.log` ファイルを書き出します
（起動ヘッダー + GPU 診断 + レンダラーの `[diag]` メッセージ + エラー）。
ファイル名には UTC のタイムスタンプが付きます。

- 実行時のログは **実行ファイルの隣** の `logs/` フォルダーに作られます
  （通常のビルドでは `build/logs/`）。
- リポジトリ内のこのフォルダーは参照用のプレースホルダーです。`.log` は
  実行時の生成物で、バージョン管理しません。
