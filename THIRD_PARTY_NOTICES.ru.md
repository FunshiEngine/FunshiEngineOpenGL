# Уведомления о сторонних компонентах (Third-Party Notices)

[Español](THIRD_PARTY_NOTICES.md) · [English](THIRD_PARTY_NOTICES.en.md) · [Português](THIRD_PARTY_NOTICES.pt.md) · **Русский** · [Deutsch](THIRD_PARTY_NOTICES.de.md) · [日本語](THIRD_PARTY_NOTICES.ja.md)

Этот репозиторий включает сторонние библиотеки. **На них не распространяется
Apache License 2.0 проекта** (см. `LICENSE` и `NOTICE`): они сохраняют свои
исходные лицензии, кратко перечисленные ниже вместе с расположением.

| Компонент | Расположение | Лицензия | Правообладатель |
|---|---|---|---|
| Dear ImGui v1.92.2 | `FunshiEngineGL/src/ImGui/` | MIT | Copyright (c) 2014-2025 Omar Cornut |
| ImGuizmo | `FunshiEngineGL/ImGuizmo/` | MIT (включает собственный `LICENSE`) | Copyright (c) 2016 Cedric Guillemet |
| nlohmann/json v3.11.3 | `FunshiEngineGL/External/nlohmann/` | MIT (SPDX в `json.hpp`) | Copyright (c) 2013-2023 Niels Lohmann |
| stb_image v2.16 | `FunshiEngineGL/src/Herramientas/IconosGUI/stb_image.h` | Общественное достояние (двойная MIT) | Sean Barrett |
| OpenGL Mathematics (GLM) | Системная зависимость, с резервной копией, если найдена в системе | MIT / The Happy Bunny License | OpenGL Mathematics |
| miniaudio | `FunshiEngineGL/src/Audio/miniaudio.h` | Общественное достояние (на выбор MIT-0 / MIT / CC0) | David Reid |
| Chromium Embedded Framework (CEF) 154 | Скачивается при configure в каталог сборки (`cef/`), не версионируется; среда выполнения копируется рядом с двоичным файлом (`libcef.so`/`.dll`, `resources.pak`, `icudtl.dat`, `locales/`) | BSD-3-Clause | The Chromium Embedded Framework Authors |
| meshoptimizer v0.22 | Скачивается при configure (FetchContent) в каталог сборки, не версионируется | MIT | Copyright (c) 2016-2024 Arseny Kapoulkine |

## Тексты лицензий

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

- **Dear ImGui**: полное уведомление в заголовке `imgui.h` / `imgui.cpp`.
  Проект: https://github.com/ocornut/imgui
- **ImGuizmo**: полное уведомление в `FunshiEngineGL/ImGuizmo/LICENSE`.
  Проект: https://github.com/CedricGuillemet/ImGuizmo
- **nlohmann/json**: заголовок *single-header* с
  `SPDX-License-Identifier: MIT` и
  `SPDX-FileCopyrightText: 2013-2023 Niels Lohmann`. Проект:
  https://github.com/nlohmann/json
- **GLM**: https://github.com/g-truc/glm

### stb_image

> stb_image - v2.16 - public domain image loader - http://nothings.org/stb_image.h
> no warranty implied; use at your own risk

Общественное достояние. Автор также предлагает использовать его по лицензии
MIT, если общественное достояние не применяется в вашей юрисдикции (см.
заголовок файла).

### miniaudio

> This software is dual-licensed. You are free to choose which license you want
> to use. If you are unsure which license you want to use, it is recommended you
> use the MIT-0 license.

David Reid, 2016-2024. См. заголовок `miniaudio.h`: общественное достояние
(CC0) или MIT-0 / MIT на выбор. В установщике для Linux полное уведомление
лежит в `data/licencia/third-party/miniaudio-copyright`.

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

Закреплённая версия: `154.0.34+g14c5a08+chromium-154.0.8037.98` (канал stable,
дистрибутив `standard` с `https://cef-builds.spotifycdn.com`, SHA1
`d0a822afcf769371e961344b64f5a461066b6a0f` для Linux). Полное уведомление — в
`LICENSE.txt` дистрибутива. При экспорте нужно выполнить `strip` для
`libcef.so` (~1.39 GB → ~260 MB) и можно оставить в `locales/` только
поддерживаемый язык (полный набор ~83 MB, `en-US.pak` 0.55 MB): набор для
упаковки ~311 MB.

## Примечание

Вклад в собственный код FunshiEngineGL регулируется Apache License 2.0
(раздел 5, «Submission of Contributions»). Если вы добавляете новую стороннюю
библиотеку, опишите здесь её лицензию, правообладателя и расположение.

Все собственные исходные файлы (`.h`/`.cpp` в `FunshiEngineGL/src/` и
`tests/`) начинаются со стандартного заголовка Apache 2.0 с меткой
`SPDX-License-Identifier: Apache-2.0`. При создании новых файлов скопируйте
этот заголовок из любого существующего файла. Перечисленные выше сторонние
файлы сохраняют свои исходные заголовки без изменений.
