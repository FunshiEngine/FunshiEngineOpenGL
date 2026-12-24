# Avisos de terceiros (Third-Party Notices)

[Español](THIRD_PARTY_NOTICES.md) · [English](THIRD_PARTY_NOTICES.en.md) · **Português** · [Русский](THIRD_PARTY_NOTICES.ru.md) · [Deutsch](THIRD_PARTY_NOTICES.de.md) · [日本語](THIRD_PARTY_NOTICES.ja.md)

Este repositório integra bibliotecas de terceiros. **Elas não são cobertas pela
Apache License 2.0 do projeto** (ver `LICENSE` e `NOTICE`): mantêm suas
licenças originais, resumidas a seguir junto com sua localização.

| Componente | Localização | Licença | Titular |
|---|---|---|---|
| Dear ImGui v1.92.2 | `FunshiEngineGL/src/ImGui/` | MIT | Copyright (c) 2014-2025 Omar Cornut |
| ImGuizmo | `FunshiEngineGL/ImGuizmo/` | MIT (inclui `LICENSE` próprio) | Copyright (c) 2016 Cedric Guillemet |
| nlohmann/json v3.11.3 | `FunshiEngineGL/External/nlohmann/` | MIT (SPDX em `json.hpp`) | Copyright (c) 2013-2023 Niels Lohmann |
| stb_image v2.16 | `FunshiEngineGL/src/Herramientas/IconosGUI/stb_image.h` | Domínio público (dual MIT) | Sean Barrett |
| OpenGL Mathematics (GLM) | Dependência do sistema, com cópia de reserva se for detectada no sistema | MIT / The Happy Bunny License | OpenGL Mathematics |
| miniaudio | `FunshiEngineGL/src/Audio/miniaudio.h` | Domínio público (dual MIT-0 / MIT / CC0) | David Reid |
| Chromium Embedded Framework (CEF) 154 | Baixado no configure dentro do diretório de build (`cef/`), não versionado; runtime copiado ao lado do binário (`libcef.so`/`.dll`, `resources.pak`, `icudtl.dat`, `locales/`) | BSD-3-Clause | The Chromium Embedded Framework Authors |
| meshoptimizer v0.22 | Baixado no configure (FetchContent) sob o build dir, não versionado | MIT | Copyright (c) 2016-2024 Arseny Kapoulkine |

## Textos de licença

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

- **Dear ImGui**: aviso completo no cabeçalho de `imgui.h` / `imgui.cpp`.
  Projeto: https://github.com/ocornut/imgui
- **ImGuizmo**: aviso completo em `FunshiEngineGL/ImGuizmo/LICENSE`.
  Projeto: https://github.com/CedricGuillemet/ImGuizmo
- **nlohmann/json**: cabeçalho *single-header* com
  `SPDX-License-Identifier: MIT` e
  `SPDX-FileCopyrightText: 2013-2023 Niels Lohmann`. Projeto:
  https://github.com/nlohmann/json
- **GLM**: https://github.com/g-truc/glm

### stb_image

> stb_image - v2.16 - public domain image loader - http://nothings.org/stb_image.h
> no warranty implied; use at your own risk

Domínio público. O autor oferece também a opção de usá-lo sob licença MIT se o
domínio público não se aplicar na sua jurisdição (ver cabeçalho do arquivo).

### miniaudio

> This software is dual-licensed. You are free to choose which license you want
> to use. If you are unsure which license you want to use, it is recommended you
> use the MIT-0 license.

David Reid, 2016-2024. Ver cabeçalho de `miniaudio.h`: domínio público (CC0), ou
MIT-0 / MIT à escolha. No instalador Linux, o aviso completo fica em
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

Versão fixada: `154.0.34+g14c5a08+chromium-154.0.8037.98` (canal stable,
distribuição `standard` de `https://cef-builds.spotifycdn.com`, SHA1
`d0a822afcf769371e961344b64f5a461066b6a0f` no Linux). Aviso completo em
`LICENSE.txt` da distribuição. A exportação deve fazer `strip` de `libcef.so`
(~1.39 GB → ~260 MB) e pode podar `locales/` para o idioma suportado (conjunto
completo ~83 MB, `en-US.pak` 0.55 MB): conjunto a empacotar ~311 MB.

## Nota

As contribuições ao código próprio do FunshiEngineGL são regidas pela Apache
License 2.0 (seção 5, "Submission of Contributions"). Se você adicionar uma nova
biblioteca de terceiros, documente aqui sua licença, titular e localização.

Todos os arquivos-fonte próprios (`.h`/`.cpp` sob `FunshiEngineGL/src/` e
`tests/`) incluem no início o cabeçalho padrão Apache 2.0 com sua etiqueta
`SPDX-License-Identifier: Apache-2.0`. Ao criar arquivos novos, copie esse
cabeçalho de qualquer arquivo existente. Os arquivos de terceiros listados
acima mantêm seus cabeçalhos originais sem modificação.
