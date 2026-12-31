# FunshiEngineGL

**Español** · [English](README.en.md) · [Português](README.pt.md) · [Русский](README.ru.md) · [Deutsch](README.de.md) · [日本語](README.ja.md)

<div align="center" style="background:#1a1a2e;padding:20px;border-radius:8px">
  <img src="FunshiEngineGL/Imagenes/Logo/FunshiEngineGL_Logo_Principal_Blanco.svg" alt="FunshiEngineGL Logo" width="400"/>
  <br/>
  <strong>Motor y editor de juegos en tiempo real</strong>
  <br/>
  Escrito en C++17 · Dear ImGui · OpenGL 3.3 Core
</div>

---

## Requisitos

### Sistema operativo
- **Linux** (probado en Ubuntu 22.04/24.04, Debian 12)
- **Windows** (via MSVC + vcpkg, ver CI)
  - También con MinGW (MSYS2): el build copia junto a `FunshiEngineGL.exe` las DLL que necesita (`FunshiEngineGL/cmake/CopiarDependenciasMinGW.cmake`), así arranca fuera de la terminal de MSYS2. Si al compilar avisa `no encontradas en ...`, falta instalar ese paquete con `pacman`.
- **macOS** (experimental, sin CI dedicado)

### Dependencias de sistema (Linux)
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

### Opcionales
- **JDK 17+** — requerido para `FUNSHI_JAVA=ON` (scripts Java vía JNI)
- **CEF** — requerido para `FUNSHI_WEBUI=ON` + `FUNSHI_CEF=ON` (interfaces web)

---

## Instalación y compilación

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

### Opciones CMake principales

| Opción | Default | Descripción |
|--------|---------|-------------|
| `BUILD_ENGINE` | `ON` | Compilar librería y ejecutable del motor |
| `FUNSHI_JAVA` | `ON` | Soporte scripts Java (requiere JDK) |
| `FUNSHI_WEBUI` | `ON` | Soporte interfaces web (backend CEF) |
| `FUNSHI_CEF` | `OFF` | Compilar backend CEF real (pesa ~200 MB) |
| `BUILD_RUNTIME` | `OFF` | Solo librería del motor (sin editor ni tests) |
| `USE_ASSIMP` | `ON` | Carga de modelos vía Assimp |
| `ENABLE_ASAN` | `OFF` | AddressSanitizer (solo Debug) |

---

## Ejecución

```bash
# Desde la raíz del repo
cd FunshiEngineGL && ./build/FunshiEngineGL
```

El editor abre con una escena vacía. Usa **Archivo → Nuevo** o arrastra assets a la vista de archivos.

---

## Pruebas

El proyecto incluye ~60 suites de tests (unitarias, integración, rendering headless, partículas, UI, audio, scripts, etc.).

```bash
# Ejecutar todas las pruebas
cd FunshiEngineGL/build && ctest --output-on-failure -j$(nproc)

# Ejecutar una suite concreta
./particulas-tests
./rendering-tests
./scripts-tests
```

En CI (GitHub Actions) se ejecutan en Ubuntu, Windows (MSVC, generador multi-config) y Windows (MinGW, sin motor).

---

## Capturas del editor

<div align="center">
  <img src="FunshiEngineGL/Imagenes/Logo/FunshiEngineGL_Demo_Escritorio.png" alt="FunshiEngineGL Demo - Editor en ejecución" width="800"/>
  <br/>
  <em>Editor FunshiEngineGL con escena cargada (imagen de referencia)</em>
</div>

---

## Documentación

- [doc/api/README.md](doc/api/README.md) – Referencia de API: cada clase, struct, enum y función de `FunshiEngineGL/src/`, por módulo
- [doc/uml/ArquitecturaUML.md](doc/uml/ArquitecturaUML.md) – Arquitectura en capas, mapa de módulos, dependencias y patrones
- [doc/uml/DiagramaClases.md](doc/uml/DiagramaClases.md) – Diagramas UML de clases de todos los subsistemas
- [doc/uml/FlujoArranqueYBucle.md](doc/uml/FlujoArranqueYBucle.md) – Arranque, bucle por cuadro, estados, entrada, GUI/MVP, localización y comandos
- [doc/uml/PipelineRenderizado.md](doc/uml/PipelineRenderizado.md) – Backend OpenGL/GLES3, shaders, sombras, visibilidad, `LoteEstatico`, clústeres, Hi-Z, terreno y post-procesado
- [doc/uml/EscenaFisicaAudioAnimacion.md](doc/uml/EscenaFisicaAudioAnimacion.md) – Entidades, componentes, serialización, simulación, física Bullet, animación, navegación, partículas, audio y UI
- [doc/uml/ScriptingEventosYExtension.md](doc/uml/ScriptingEventosYExtension.md) – Runtime de scripts (C++/Java/Kotlin/Rust), ABI `v0.0.44`, reflexión, eventos, hilos, mods `.fmod`, red UDP y WebUI
- [doc/uml/PersistenciaHerramientasYExportacion.md](doc/uml/PersistenciaHerramientasYExportacion.md) – Assets, archivos, configuración, proyectos, Git, canal UDP de control, inspección, terminal, exportación y diagnósticos
- [doc/DocuTecnicoBugs.md](doc/DocuTecnicoBugs.md) – Registro técnico de fallos por limitaciones de herramientas externas

---

## Licencia

**Copyright 2026 Gianfranco Ivan Enrique**

El código propio del motor se distribuye bajo la **Apache License 2.0** (ver [LICENSE](LICENSE) y [NOTICE](NOTICE)).

Las bibliotecas de terceros integradas (Dear ImGui, ImGuizmo, nlohmann/json, stb_image, GLM) conservan sus licencias originales —principalmente MIT— y **no están cubiertas por la Apache License 2.0**. Consulta [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md) para el detalle completo de licencias, titulares y ubicaciones.
