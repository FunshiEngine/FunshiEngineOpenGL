# FunshiEngineGL

[Español](README.md) · [English](README.en.md) · **Português** · [Русский](README.ru.md) · [Deutsch](README.de.md) · [日本語](README.ja.md)

<div align="center" style="background:#1a1a2e;padding:20px;border-radius:8px">
  <img src="FunshiEngineGL/Imagenes/Logo/FunshiEngineGL_Logo_Principal_Blanco.svg" alt="FunshiEngineGL Logo" width="400"/>
  <br/>
  <strong>Motor e editor de jogos em tempo real</strong>
  <br/>
  Escrito em C++17 · Dear ImGui · OpenGL 3.3 Core
</div>

---

## Requisitos

### Sistema operacional
- **Linux** (testado no Ubuntu 22.04/24.04, Debian 12)
- **Windows** (via MSVC + vcpkg, veja a CI)
  - Também com MinGW (MSYS2): o build copia ao lado de `FunshiEngineGL.exe` as DLLs de que ele precisa (`FunshiEngineGL/cmake/CopiarDependenciasMinGW.cmake`), assim ele inicia fora do terminal do MSYS2. Se a compilação avisar `no encontradas en ...`, instale esse pacote com `pacman`.
- **macOS** (experimental, sem CI dedicada)

### Dependências do sistema (Linux)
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

### Opcionais
- **JDK 17+** — necessário para `FUNSHI_JAVA=ON` (scripts Java via JNI)
- **CEF** — necessário para `FUNSHI_WEBUI=ON` + `FUNSHI_CEF=ON` (interfaces web)

---

## Instalação e compilação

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

### Principais opções do CMake

| Opção | Padrão | Descrição |
|-------|--------|-----------|
| `BUILD_ENGINE` | `ON` | Compilar a biblioteca e o executável do motor |
| `FUNSHI_JAVA` | `ON` | Suporte a scripts Java (requer JDK) |
| `FUNSHI_WEBUI` | `ON` | Suporte a interfaces web (backend CEF) |
| `FUNSHI_CEF` | `OFF` | Compilar o backend CEF real (~200 MB) |
| `BUILD_RUNTIME` | `OFF` | Somente a biblioteca do motor (sem editor nem testes) |
| `USE_ASSIMP` | `ON` | Carregamento de modelos via Assimp |
| `ENABLE_ASAN` | `OFF` | AddressSanitizer (somente Debug) |

---

## Execução

```bash
# Desde la raíz del repo
cd FunshiEngineGL && ./build/FunshiEngineGL
```

O editor abre com uma cena vazia. Use **Arquivo → Novo** ou arraste assets para a vista de arquivos.

---

## Testes

O projeto inclui ~60 suítes de testes (unitários, integração, renderização headless, partículas, UI, áudio, scripts etc.).

```bash
# Ejecutar todas las pruebas
cd FunshiEngineGL/build && ctest --output-on-failure -j$(nproc)

# Ejecutar una suite concreta
./particulas-tests
./rendering-tests
./scripts-tests
```

Na CI (GitHub Actions) eles rodam no Ubuntu, no Windows (MSVC, gerador multi-config) e no Windows (MinGW, sem o engine).

---

## Capturas do editor

<div align="center">
  <img src="FunshiEngineGL/Imagenes/Logo/FunshiEngineGL_Demo_Escritorio.png" alt="FunshiEngineGL Demo - Editor em execução" width="800"/>
  <br/>
  <em>Editor FunshiEngineGL com uma cena carregada (imagem de referência)</em>
</div>

---

## Documentação

- [doc/api/README.pt.md](doc/api/README.pt.md) – Referência de API: cada classe, struct, enum e função de `FunshiEngineGL/src/`, por módulo
- [doc/uml/ArquitecturaUML.pt.md](doc/uml/ArquitecturaUML.pt.md) – Arquitetura em camadas, mapa de módulos, dependências e padrões
- [doc/uml/DiagramaClases.pt.md](doc/uml/DiagramaClases.pt.md) – Diagramas UML de classes de todos os subsistemas
- [doc/uml/FlujoArranqueYBucle.pt.md](doc/uml/FlujoArranqueYBucle.pt.md) – Inicialização, loop por quadro, estados, entrada, GUI/MVP, localização e comandos
- [doc/uml/PipelineRenderizado.pt.md](doc/uml/PipelineRenderizado.pt.md) – Backend OpenGL/GLES3, shaders, sombras, visibilidade, `LoteEstatico`, clusters, Hi-Z, terreno e pós-processamento
- [doc/uml/EscenaFisicaAudioAnimacion.pt.md](doc/uml/EscenaFisicaAudioAnimacion.pt.md) – Entidades, componentes, serialização, simulação, física Bullet, animação, navegação, partículas, áudio e UI
- [doc/uml/ScriptingEventosYExtension.pt.md](doc/uml/ScriptingEventosYExtension.pt.md) – Runtime de scripts (C++/Java/Kotlin/Rust), ABI `v0.0.44`, reflexão, eventos, threads, mods `.fmod`, rede UDP e WebUI
- [doc/uml/PersistenciaHerramientasYExportacion.pt.md](doc/uml/PersistenciaHerramientasYExportacion.pt.md) – Assets, arquivos, configuração, projetos, Git, canal UDP de controle, inspeção, terminal, exportação e diagnósticos
- [doc/DocuTecnicoBugs.pt.md](doc/DocuTecnicoBugs.pt.md) – Registro técnico de falhas por limitações de ferramentas externas

---

## Licença

**Copyright 2026 Gianfranco Ivan Enrique**

O código próprio do motor é distribuído sob a **Apache License 2.0** (veja [LICENSE](LICENSE) e [NOTICE](NOTICE)).

As bibliotecas de terceiros incluídas (Dear ImGui, ImGuizmo, nlohmann/json, stb_image, GLM) mantêm suas licenças originais —principalmente MIT— e **não são cobertas pela Apache License 2.0**. Consulte [THIRD_PARTY_NOTICES.pt.md](THIRD_PARTY_NOTICES.pt.md) para o detalhe completo de licenças, titulares e locais.
