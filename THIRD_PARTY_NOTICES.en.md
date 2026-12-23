# Third-party notices

[Español](THIRD_PARTY_NOTICES.md) · **English** · [Português](THIRD_PARTY_NOTICES.pt.md) · [Русский](THIRD_PARTY_NOTICES.ru.md) · [Deutsch](THIRD_PARTY_NOTICES.de.md) · [日本語](THIRD_PARTY_NOTICES.ja.md)

This repository bundles third-party libraries. **They are not covered by the
project's Apache License 2.0** (see `LICENSE` and `NOTICE`): they keep their
original licenses, summarized below together with their location.

| Component | Location | License | Holder |
|---|---|---|---|
| Dear ImGui v1.92.2 | `FunshiEngineGL/src/ImGui/` | MIT | Copyright (c) 2014-2025 Omar Cornut |
| ImGuizmo | `FunshiEngineGL/ImGuizmo/` | MIT (includes its own `LICENSE`) | Copyright (c) 2016 Cedric Guillemet |
| nlohmann/json v3.11.3 | `FunshiEngineGL/External/nlohmann/` | MIT (SPDX in `json.hpp`) | Copyright (c) 2013-2023 Niels Lohmann |
| stb_image v2.16 | `FunshiEngineGL/src/Herramientas/IconosGUI/stb_image.h` | Public domain (dual MIT) | Sean Barrett |
| OpenGL Mathematics (GLM) | System dependency, with a fallback copy if found on the system | MIT / The Happy Bunny License | OpenGL Mathematics |
| miniaudio | `FunshiEngineGL/src/Audio/miniaudio.h` | Public domain (dual MIT-0 / MIT / CC0) | David Reid |
| Chromium Embedded Framework (CEF) 154 | Downloaded at configure time under the build dir (`cef/`), not versioned; runtime copied next to the binary (`libcef.so`/`.dll`, `resources.pak`, `icudtl.dat`, `locales/`) | BSD-3-Clause | The Chromium Embedded Framework Authors |
| meshoptimizer v0.22 | Downloaded at configure (FetchContent) under the build dir, not versioned | MIT | Copyright (c) 2016-2024 Arseny Kapoulkine |

## License texts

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

- **Dear ImGui**: full notice in the header of `imgui.h` / `imgui.cpp`.
  Project: https://github.com/ocornut/imgui
- **ImGuizmo**: full notice in `FunshiEngineGL/ImGuizmo/LICENSE`.
  Project: https://github.com/CedricGuillemet/ImGuizmo
- **nlohmann/json**: *single-header* file with
  `SPDX-License-Identifier: MIT` and
  `SPDX-FileCopyrightText: 2013-2023 Niels Lohmann`. Project:
  https://github.com/nlohmann/json
- **GLM**: https://github.com/g-truc/glm

### stb_image

> stb_image - v2.16 - public domain image loader - http://nothings.org/stb_image.h
> no warranty implied; use at your own risk

Public domain. The author also offers the option of using it under the MIT
license if public domain does not apply in your jurisdiction (see the file
header).

### miniaudio

> This software is dual-licensed. You are free to choose which license you want
> to use. If you are unsure which license you want to use, it is recommended you
> use the MIT-0 license.

David Reid, 2016-2024. See the header of `miniaudio.h`: public domain (CC0), or
MIT-0 / MIT at your choice. In the Linux installer, the full notice lives in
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

Pinned version: `154.0.34+g14c5a08+chromium-154.0.8037.98` (stable channel,
`standard` distribution from `https://cef-builds.spotifycdn.com`, SHA1
`d0a822afcf769371e961344b64f5a461066b6a0f` on Linux). Full notice in the
distribution's `LICENSE.txt`. The export must `strip` `libcef.so`
(~1.39 GB → ~260 MB) and may prune `locales/` to the supported language (full
set ~83 MB, `en-US.pak` 0.55 MB): set to package ~311 MB.

## Note

Contributions to FunshiEngineGL's own code are governed by the Apache License
2.0 (section 5, "Submission of Contributions"). If you add a new third-party
library, document its license, holder and location here.

All of the project's own source files (`.h`/`.cpp` under `FunshiEngineGL/src/`
and `tests/`) start with the standard Apache 2.0 header with its
`SPDX-License-Identifier: Apache-2.0` tag. When creating new files, copy that
header from any existing file. The third-party files listed above keep their
original headers unmodified.
