# FunshiEngineGL

[Español](README.md) · **English** · [Português](README.pt.md) · [Русский](README.ru.md) · [Deutsch](README.de.md) · [日本語](README.ja.md)

<div align="center" style="background:#1a1a2e;padding:20px;border-radius:8px">
  <img src="FunshiEngineGL/Imagenes/Logo/FunshiEngineGL_Logo_Principal_Blanco.svg" alt="FunshiEngineGL Logo" width="400"/>
  <br/>
  <strong>Real-time game engine and editor</strong>
  <br/>
  Written in C++17 · Dear ImGui · OpenGL 3.3 Core
</div>

---

## Requirements

### Operating system
- **Linux** (tested on Ubuntu 22.04/24.04, Debian 12)
- **Windows** (via MSVC + vcpkg, see CI)
  - Also with MinGW (MSYS2): the build copies the DLLs it needs next to `FunshiEngineGL.exe` (`FunshiEngineGL/cmake/CopiarDependenciasMinGW.cmake`), so it starts outside the MSYS2 terminal. If the build reports `no encontradas en ...`, install that package with `pacman`.
- **macOS** (experimental, no dedicated CI)

### System dependencies (Linux)
```bash
sudo apt-get update && sudo apt-get install -y \
  libglfw3-dev \
  libgl1-mesa-dev \
  libglu1-mesa-dev \
  libglm-dev \
  libncurses-dev \
  libassimp-dev \
  libbullet-dev \
  libasound2-dev \
  libxrandr-dev \
  libxi-dev \
  glslang-tools \
  cmake ninja-build
```

### Optional
- **JDK 17+** — required for `FUNSHI_JAVA=ON` (Java scripts via JNI)
- **CEF** — required for `FUNSHI_WEBUI=ON` + `FUNSHI_CEF=ON` (web interfaces)

---

## Installation and build

```bash
# 1. Clonar el repositorio
git clone https://github.com/FunshiEngine/FunshiEngineOpenGL.git
cd FunshiEngineOpenGL

# 2. Configurar (Release, ASAN off, Java on)
cmake -B build -S FunshiEngineGL -G Ninja \
  -DCMAKE_BUILD_TYPE=Release \
  -DENABLE_ASAN=OFF \
  -DFUNSHI_JAVA=ON

# 3. Compilar
cmake --build build -j$(nproc)
```

### Main CMake options

| Option | Default | Description |
|--------|---------|-------------|
| `BUILD_ENGINE` | `ON` | Build the engine library and executable |
| `FUNSHI_JAVA` | `ON` | Java script support (requires a JDK) |
| `FUNSHI_WEBUI` | `ON` | Web interface support (CEF backend) |
| `FUNSHI_CEF` | `OFF` | Build the real CEF backend (~200 MB) |
| `BUILD_RUNTIME` | `OFF` | Engine library only (no editor, no tests) |
| `USE_ASSIMP` | `ON` | Model loading through Assimp |
| `ENABLE_ASAN` | `OFF` | AddressSanitizer (Debug only) |

---

## Running

```bash
# Desde la raíz del repo
cd FunshiEngineGL && ./build/FunshiEngineGL
```

The editor opens with an empty scene. Use **File → New** or drag assets onto the file view.

---

## Tests

The project includes ~60 test suites (unit, integration, headless rendering, particles, UI, audio, scripts, etc.).

```bash
# Ejecutar todas las pruebas
cd FunshiEngineGL/build && ctest --output-on-failure -j$(nproc)

# Ejecutar una suite concreta
./particulas-tests
./rendering-tests
./scripts-tests
```

In CI (GitHub Actions) they run on Ubuntu, Windows (MSVC, multi-config generator) and Windows (MinGW, without the engine).

---

## Editor screenshots

<div align="center">
  <img src="FunshiEngineGL/Imagenes/Logo/FunshiEngineGL_Demo_Escritorio.png" alt="FunshiEngineGL Demo - Editor running" width="800"/>
  <br/>
  <em>FunshiEngineGL editor with a loaded scene (reference image)</em>
</div>

---

## Documentation

- [doc/api/README.en.md](doc/api/README.en.md) – API reference: every class, struct, enum, and function in `FunshiEngineGL/src/`, by module
- [doc/uml/ArquitecturaUML.en.md](doc/uml/ArquitecturaUML.en.md) – Layered architecture, module map, dependencies and design patterns
- [doc/uml/DiagramaClases.en.md](doc/uml/DiagramaClases.en.md) – UML class diagrams for all engine subsystems
- [doc/uml/FlujoArranqueYBucle.en.md](doc/uml/FlujoArranqueYBucle.en.md) – Startup, per-frame loop, state machine, input, GUI/MVP, localization and commands
- [doc/uml/PipelineRenderizado.en.md](doc/uml/PipelineRenderizado.en.md) – OpenGL/GLES3 backend, shaders, shadows, visibility, `LoteEstatico`, clusters, Hi-Z, terrain and post-processing
- [doc/uml/EscenaFisicaAudioAnimacion.en.md](doc/uml/EscenaFisicaAudioAnimacion.en.md) – Entities, components, serialization, simulation, Bullet physics, animation, navigation, particles, audio and UI
- [doc/uml/ScriptingEventosYExtension.en.md](doc/uml/ScriptingEventosYExtension.en.md) – Script runtime (C++/Java/Kotlin/Rust), ABI `v0.0.44`, reflection, events, threads, `.fmod` mods, UDP networking and WebUI
- [doc/uml/PersistenciaHerramientasYExportacion.en.md](doc/uml/PersistenciaHerramientasYExportacion.en.md) – Assets, filesystem, configuration, projects, Git, UDP control channel, inspection, terminal, export and diagnostics
- [doc/DocuTecnicoBugs.en.md](doc/DocuTecnicoBugs.en.md) – Technical log of external-tool limitation bugs

---

## License

**Copyright 2026 Gianfranco Ivan Enrique**

The engine's own code is distributed under the **Apache License 2.0** (see [LICENSE](LICENSE) and [NOTICE](NOTICE)).

The bundled third-party libraries (Dear ImGui, ImGuizmo, nlohmann/json, stb_image, GLM) keep their original licenses —mostly MIT— and **are not covered by the Apache License 2.0**. See [THIRD_PARTY_NOTICES.en.md](THIRD_PARTY_NOTICES.en.md) for the full details of licenses, holders and locations.
