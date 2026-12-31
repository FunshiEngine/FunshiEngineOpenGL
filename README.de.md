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

In der CI (GitHub Actions) laufen sie unter Ubuntu, Windows (MSVC, Multi-Config-Generator) und Windows (MinGW, ohne Engine).

---

## Screenshots des Editors

<div align="center">
  <img src="FunshiEngineGL/Imagenes/Logo/FunshiEngineGL_Demo_Escritorio.png" alt="FunshiEngineGL Demo - Editor in Betrieb" width="800"/>
  <br/>
  <em>FunshiEngineGL-Editor mit geladener Szene (Referenzbild)</em>
</div>

---

## Dokumentation

- [doc/api/README.de.md](doc/api/README.de.md) – API-Referenz: jede Klasse, jedes Struct, jedes Enum und jede Funktion aus `FunshiEngineGL/src/`, nach Modul
- [doc/uml/ArquitecturaUML.de.md](doc/uml/ArquitecturaUML.de.md) – Schichtenarchitektur, Modulkarte, Abhängigkeiten und Entwurfsmuster
- [doc/uml/DiagramaClases.de.md](doc/uml/DiagramaClases.de.md) – UML-Klassendiagramme aller Subsysteme
- [doc/uml/FlujoArranqueYBucle.de.md](doc/uml/FlujoArranqueYBucle.de.md) – Startablauf, Frame-Schleife, Zustandsautomat, Eingabe, GUI/MVP, Lokalisierung und Befehle
- [doc/uml/PipelineRenderizado.de.md](doc/uml/PipelineRenderizado.de.md) – OpenGL/GLES3-Backend, Shader, Schatten, Sichtbarkeit, `LoteEstatico`, Cluster, Hi-Z, Terrain und Post-Processing
- [doc/uml/EscenaFisicaAudioAnimacion.de.md](doc/uml/EscenaFisicaAudioAnimacion.de.md) – Entitäten, Komponenten, Serialisierung, Simulation, Bullet-Physik, Animation, Navigation, Partikel, Audio und UI
- [doc/uml/ScriptingEventosYExtension.de.md](doc/uml/ScriptingEventosYExtension.de.md) – Skript-Laufzeit (C++/Java/Kotlin/Rust), ABI `v0.0.44`, Reflexion, Ereignisse, Threads, `.fmod`-Mods, UDP-Netzwerk und WebUI
- [doc/uml/PersistenciaHerramientasYExportacion.de.md](doc/uml/PersistenciaHerramientasYExportacion.de.md) – Assets, Dateisystem, Konfiguration, Projekte, Git, UDP-Steuerkanal, Inspektion, Terminal, Export und Diagnose
- [doc/DocuTecnicoBugs.de.md](doc/DocuTecnicoBugs.de.md) – Technisches Register für Fehler durch Einschränkungen externer Werkzeuge

---

## Lizenz

**Copyright 2026 Gianfranco Ivan Enrique**

Der eigene Code der Engine wird unter der **Apache License 2.0** verbreitet (siehe [LICENSE](LICENSE) und [NOTICE](NOTICE)).

Die eingebundenen Bibliotheken von Drittanbietern (Dear ImGui, ImGuizmo, nlohmann/json, stb_image, GLM) behalten ihre ursprünglichen Lizenzen —überwiegend MIT— und **fallen nicht unter die Apache License 2.0**. Alle Details zu Lizenzen, Rechteinhabern und Speicherorten finden Sie in [THIRD_PARTY_NOTICES.de.md](THIRD_PARTY_NOTICES.de.md).
