# Hinweise zu Drittanbieterkomponenten (Third-Party Notices)

[Español](THIRD_PARTY_NOTICES.md) · [English](THIRD_PARTY_NOTICES.en.md) · [Português](THIRD_PARTY_NOTICES.pt.md) · [Русский](THIRD_PARTY_NOTICES.ru.md) · **Deutsch** · [日本語](THIRD_PARTY_NOTICES.ja.md)

Dieses Repository enthält Bibliotheken von Drittanbietern. **Sie fallen nicht
unter die Apache License 2.0 des Projekts** (siehe `LICENSE` und `NOTICE`):
Sie behalten ihre ursprünglichen Lizenzen, die unten zusammen mit ihrem
Speicherort zusammengefasst sind.

| Komponente | Speicherort | Lizenz | Inhaber |
|---|---|---|---|
| Dear ImGui v1.92.2 | `FunshiEngineGL/src/ImGui/` | MIT | Copyright (c) 2014-2025 Omar Cornut |
| ImGuizmo | `FunshiEngineGL/ImGuizmo/` | MIT (mit eigener `LICENSE`) | Copyright (c) 2016 Cedric Guillemet |
| nlohmann/json v3.11.3 | `FunshiEngineGL/External/nlohmann/` | MIT (SPDX in `json.hpp`) | Copyright (c) 2013-2023 Niels Lohmann |
| stb_image v2.16 | `FunshiEngineGL/src/Herramientas/IconosGUI/stb_image.h` | Gemeinfrei (dual MIT) | Sean Barrett |
| OpenGL Mathematics (GLM) | Systemabhängigkeit, mit Ersatzkopie, falls im System gefunden | MIT / The Happy Bunny License | OpenGL Mathematics |
| miniaudio | `FunshiEngineGL/src/Audio/miniaudio.h` | Gemeinfrei (wahlweise MIT-0 / MIT / CC0) | David Reid |
| Chromium Embedded Framework (CEF) 154 | Beim Configure ins Build-Verzeichnis (`cef/`) heruntergeladen, nicht versioniert; Laufzeit neben die Binärdatei kopiert (`libcef.so`/`.dll`, `resources.pak`, `icudtl.dat`, `locales/`) | BSD-3-Clause | The Chromium Embedded Framework Authors |
| meshoptimizer v0.22 | Beim Configure (FetchContent) ins Build-Verzeichnis geladen, nicht versioniert | MIT | Copyright (c) 2016-2024 Arseny Kapoulkine |

## Lizenztexte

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

- **Dear ImGui**: vollständiger Hinweis im Header von `imgui.h` / `imgui.cpp`.
  Projekt: https://github.com/ocornut/imgui
- **ImGuizmo**: vollständiger Hinweis in `FunshiEngineGL/ImGuizmo/LICENSE`.
  Projekt: https://github.com/CedricGuillemet/ImGuizmo
- **nlohmann/json**: *Single-Header*-Datei mit
  `SPDX-License-Identifier: MIT` und
  `SPDX-FileCopyrightText: 2013-2023 Niels Lohmann`. Projekt:
  https://github.com/nlohmann/json
- **GLM**: https://github.com/g-truc/glm

### stb_image

> stb_image - v2.16 - public domain image loader - http://nothings.org/stb_image.h
> no warranty implied; use at your own risk

Gemeinfrei. Der Autor bietet außerdem an, es unter der MIT-Lizenz zu nutzen,
falls Gemeinfreiheit in Ihrer Rechtsordnung nicht gilt (siehe Dateikopf).

### miniaudio

> This software is dual-licensed. You are free to choose which license you want
> to use. If you are unsure which license you want to use, it is recommended you
> use the MIT-0 license.

David Reid, 2016-2024. Siehe Kopf von `miniaudio.h`: gemeinfrei (CC0) oder
wahlweise MIT-0 / MIT. Im Linux-Installer liegt der vollständige Hinweis in
`data/licencia/third-party/miniaudio-copyright`.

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

Festgelegte Version: `154.0.34+g14c5a08+chromium-154.0.8037.98` (Kanal stable,
Distribution `standard` von `https://cef-builds.spotifycdn.com`, SHA1
`d0a822afcf769371e961344b64f5a461066b6a0f` unter Linux). Vollständiger Hinweis
in der `LICENSE.txt` der Distribution. Der Export muss `libcef.so` per `strip`
verkleinern (~1.39 GB → ~260 MB) und kann `locales/` auf die unterstützte
Sprache reduzieren (vollständiger Satz ~83 MB, `en-US.pak` 0.55 MB): zu
packender Umfang ~311 MB.

## Hinweis

Beiträge zum eigenen Code von FunshiEngineGL unterliegen der Apache License 2.0
(Abschnitt 5, „Submission of Contributions“). Wenn Sie eine neue
Drittanbieterbibliothek hinzufügen, dokumentieren Sie hier Lizenz, Inhaber und
Speicherort.

Alle eigenen Quelldateien (`.h`/`.cpp` unter `FunshiEngineGL/src/` und
`tests/`) beginnen mit dem Standard-Header der Apache 2.0 mit der Kennzeichnung
`SPDX-License-Identifier: Apache-2.0`. Kopieren Sie diesen Header beim Anlegen
neuer Dateien aus einer beliebigen vorhandenen Datei. Die oben aufgeführten
Dateien von Drittanbietern behalten ihre ursprünglichen Header unverändert.
