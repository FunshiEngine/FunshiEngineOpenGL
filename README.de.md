# FunshiEngineGL

[Español](README.md) · [English](README.en.md) · [Português](README.pt.md) · [Русский](README.ru.md) · **Deutsch** · [日本語](README.ja.md)

<div align="center" style="background:#1a1a2e;padding:20px;border-radius:8px">
  <img src="FunshiEngineGL/Imagenes/Logo/FunshiEngineGL_Logo_Principal_Blanco.svg" alt="FunshiEngineGL Logo" width="400"/>
  <br/>
  <strong>Echtzeit-Spiele-Engine und Editor</strong>
  <br/>
  Geschrieben in C++17 · Dear ImGui · OpenGL 3.3 Core
</div>

---

## Voraussetzungen

### Betriebssystem
- **Linux** (getestet mit Ubuntu 22.04/24.04, Debian 12)
- **Windows** (über MSVC + vcpkg, siehe CI)
  - Auch mit MinGW (MSYS2): Der Build kopiert die benötigten DLLs neben `FunshiEngineGL.exe` (`FunshiEngineGL/cmake/CopiarDependenciasMinGW.cmake`), damit es auch außerhalb des MSYS2-Terminals startet. Meldet der Build `no encontradas en ...`, dieses Paket mit `pacman` installieren.
- **macOS** (experimentell, ohne eigene CI)

### Systemabhängigkeiten (Linux)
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
- **JDK 17+** — erforderlich für `FUNSHI_JAVA=ON` (Java-Skripte über JNI)
- **CEF** — erforderlich für `FUNSHI_WEBUI=ON` + `FUNSHI_CEF=ON` (Web-Oberflächen)

---

## Installation und Kompilierung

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

### Wichtige CMake-Optionen

| Option | Standard | Beschreibung |
|--------|----------|--------------|
| `BUILD_ENGINE` | `ON` | Bibliothek und ausführbare Datei der Engine bauen |
| `FUNSHI_JAVA` | `ON` | Unterstützung für Java-Skripte (benötigt ein JDK) |
| `FUNSHI_WEBUI` | `ON` | Unterstützung für Web-Oberflächen (CEF-Backend) |
| `FUNSHI_CEF` | `OFF` | Echtes CEF-Backend bauen (~200 MB) |
| `BUILD_RUNTIME` | `OFF` | Nur die Engine-Bibliothek (ohne Editor und Tests) |
| `USE_ASSIMP` | `ON` | Modelle über Assimp laden |
| `ENABLE_ASAN` | `OFF` | AddressSanitizer (nur Debug) |

---

## Ausführen

```bash
# Desde la raíz del repo
cd FunshiEngineGL && ./build/FunshiEngineGL
```

Der Editor öffnet sich mit einer leeren Szene. Verwenden Sie **Datei → Neu** oder ziehen Sie Assets in die Dateiansicht.

---

## Tests

Das Projekt enthält ~60 Test-Suiten (Unit-, Integrations-, Headless-Rendering-, Partikel-, UI-, Audio-, Skripttests usw.).

```bash
# Ejecutar todas las pruebas
cd FunshiEngineGL/build && ctest --output-on-failure -j$(nproc)

# Ejecutar una suite concreta
./particulas-tests
./rendering-tests
./scripts-tests
```

In der CI (GitHub Actions) laufen sie unter Ubuntu, Windows (MSVC) und in mehreren Konfigurationen (Debug/Release/RelWithDebInfo/MinSizeRel).

---

## Screenshots des Editors

<div align="center">
  <img src="FunshiEngineGL/Imagenes/Logo/FunshiEngineGL_Demo_Escritorio.png" alt="FunshiEngineGL Demo - Editor in Betrieb" width="800"/>
  <br/>
  <em>FunshiEngineGL-Editor mit geladener Szene (Referenzbild)</em>
</div>

---

## Dokumentation

- [doc/MANUAL_DE_USO.de.md](doc/MANUAL_DE_USO.de.md) – Benutzerhandbuch für Editor und Skripte
- [doc/PROJECT_STRUCTURE.de.md](doc/PROJECT_STRUCTURE.de.md) – Architektur und Projektstruktur
- [doc/FLUJO_DE_RAMAS.de.md](doc/FLUJO_DE_RAMAS.de.md) – Branch-Konvention
- [doc/CANAL_CONTROL_EDITOR.de.md](doc/CANAL_CONTROL_EDITOR.de.md) – Steuerkanal des Editors (Spielmodus und Debugging über die CLI steuern)
- [doc/DocuTecnicoBugs.de.md](doc/DocuTecnicoBugs.de.md) – Technisches Fehlerprotokoll

---

## Lizenz

**Copyright 2026 Gianfranco Ivan Enrique**

Der eigene Code der Engine wird unter der **Apache License 2.0** verbreitet (siehe [LICENSE](LICENSE) und [NOTICE](NOTICE)).

Die eingebundenen Bibliotheken von Drittanbietern (Dear ImGui, ImGuizmo, nlohmann/json, stb_image, GLM) behalten ihre ursprünglichen Lizenzen —überwiegend MIT— und **fallen nicht unter die Apache License 2.0**. Alle Details zu Lizenzen, Rechteinhabern und Speicherorten finden Sie in [THIRD_PARTY_NOTICES.de.md](THIRD_PARTY_NOTICES.de.md).
