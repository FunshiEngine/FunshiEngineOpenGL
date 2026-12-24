# サードパーティーに関する通知（Third-Party Notices）

[Español](THIRD_PARTY_NOTICES.md) · [English](THIRD_PARTY_NOTICES.en.md) · [Português](THIRD_PARTY_NOTICES.pt.md) · [Русский](THIRD_PARTY_NOTICES.ru.md) · [Deutsch](THIRD_PARTY_NOTICES.de.md) · **日本語**

このリポジトリーにはサードパーティーのライブラリーが含まれています。**これらはプロジェクトの
Apache License 2.0 の対象ではありません**（`LICENSE` と `NOTICE` を参照）。元のライセンスを
保っており、以下にその場所とあわせて要約します。

| コンポーネント | 場所 | ライセンス | 権利者 |
|---|---|---|---|
| Dear ImGui v1.92.2 | `FunshiEngineGL/src/ImGui/` | MIT | Copyright (c) 2014-2025 Omar Cornut |
| ImGuizmo | `FunshiEngineGL/ImGuizmo/` | MIT（独自の `LICENSE` を同梱） | Copyright (c) 2016 Cedric Guillemet |
| nlohmann/json v3.11.3 | `FunshiEngineGL/External/nlohmann/` | MIT（`json.hpp` に SPDX） | Copyright (c) 2013-2023 Niels Lohmann |
| stb_image v2.16 | `FunshiEngineGL/src/Herramientas/IconosGUI/stb_image.h` | パブリックドメイン（MIT とのデュアル） | Sean Barrett |
| OpenGL Mathematics (GLM) | システムの依存ライブラリー。システムで見つかった場合の予備コピーあり | MIT / The Happy Bunny License | OpenGL Mathematics |
| miniaudio | `FunshiEngineGL/src/Audio/miniaudio.h` | パブリックドメイン（MIT-0 / MIT / CC0 から選択） | David Reid |
| Chromium Embedded Framework (CEF) 154 | configure 時にビルドディレクトリー（`cef/`）へダウンロード、バージョン管理外。ランタイムはバイナリーの隣にコピー（`libcef.so`/`.dll`、`resources.pak`、`icudtl.dat`、`locales/`） | BSD-3-Clause | The Chromium Embedded Framework Authors |
| meshoptimizer v0.22 | configure 時に FetchContent でビルドディレクトリへダウンロード（バージョン管理外） | MIT | Copyright (c) 2016-2024 Arseny Kapoulkine |

## ライセンス本文

### MIT (Dear ImGui, ImGuizmo, nlohmann/json, GLM, meshoptimizer)

> Permission is hereby granted, free of charge, to any person obtaining a copy
> of this software and associated documentation files (the "Software"), to deal
> in the Software without restriction, including without limitation the rights
> to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
> copies of the Software, and to permit persons to whom the Software is
> furnished to do so, subject to the following conditions:
>
> The above copyright notice and this permission notice shall be included in all
> copies or substantial portions of the Software.
>
> THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
> IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
> FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
> AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
> LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
> OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
> SOFTWARE.

- **Dear ImGui**：完全な通知は `imgui.h` / `imgui.cpp` のヘッダーにあります。
  プロジェクト：https://github.com/ocornut/imgui
- **ImGuizmo**：完全な通知は `FunshiEngineGL/ImGuizmo/LICENSE` にあります。
  プロジェクト：https://github.com/CedricGuillemet/ImGuizmo
- **nlohmann/json**：`SPDX-License-Identifier: MIT` と
  `SPDX-FileCopyrightText: 2013-2023 Niels Lohmann` を持つ *single-header* の
  ファイル。プロジェクト：https://github.com/nlohmann/json
- **GLM**：https://github.com/g-truc/glm

### stb_image

> stb_image - v2.16 - public domain image loader - http://nothings.org/stb_image.h
> no warranty implied; use at your own risk

パブリックドメインです。あなたの法域でパブリックドメインが適用されない場合に備えて、作者は MIT
ライセンスで使う選択肢も提供しています（ファイルのヘッダーを参照）。

### miniaudio

> This software is dual-licensed. You are free to choose which license you want
> to use. If you are unsure which license you want to use, it is recommended you
> use the MIT-0 license.

David Reid、2016-2024。`miniaudio.h` のヘッダーを参照：パブリックドメイン（CC0）、または
MIT-0 / MIT から選択。Linux のインストーラーでは、完全な通知は
`data/licencia/third-party/miniaudio-copyright` にあります。

### Chromium Embedded Framework (CEF)

> Redistribution and use in source and binary forms, with or without
> modification, are permitted provided that the following conditions are met:
>
> - Redistributions of source code must retain the above copyright notice, this
>   list of conditions and the following disclaimer.
> - Redistributions in binary form must reproduce the above copyright notice,
>   this list of conditions and the following disclaimer in the documentation
>   and/or other materials provided with the distribution.
> - Neither the name of Google Inc. nor the name Chromium Embedded Framework
>   nor the names of its contributors may be used to endorse or promote
>   products derived from this software without specific prior written
>   permission.
>
> THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS"
> AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
> IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE
> ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT OWNER OR CONTRIBUTORS BE
> LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR
> CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF
> SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS
> INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN
> CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE)
> ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE
> POSSIBILITY OF SUCH DAMAGE.

固定バージョン：`154.0.34+g14c5a08+chromium-154.0.8037.98`（stable チャンネル、
`https://cef-builds.spotifycdn.com` の `standard` 配布物、Linux の SHA1
`d0a822afcf769371e961344b64f5a461066b6a0f`）。完全な通知は配布物の `LICENSE.txt` に
あります。エクスポートでは `libcef.so` に `strip` をかける必要があり（~1.39 GB → ~260 MB）、
`locales/` を対応言語だけに絞ることもできます（全体 ~83 MB、`en-US.pak` 0.55 MB）：
パッケージする量は ~311 MB。

## 注

FunshiEngineGL 自身のコードへの貢献は Apache License 2.0（セクション 5「Submission of
Contributions」）に従います。新しいサードパーティーのライブラリーを追加する場合は、その
ライセンス、権利者、場所をここに記載してください。

プロジェクト自身のソースファイル（`FunshiEngineGL/src/` と `tests/` の下の `.h`/`.cpp`）は
すべて、先頭に `SPDX-License-Identifier: Apache-2.0` タグ付きの標準の Apache 2.0 ヘッダーを
持っています。新しいファイルを作るときは、既存のどのファイルからでもそのヘッダーをコピーして
ください。上に挙げたサードパーティーのファイルは、元のヘッダーを変更せずに保っています。
