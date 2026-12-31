# FunshiEngineGL

[Español](README.md) · [English](README.en.md) · [Português](README.pt.md) · **Русский** · [Deutsch](README.de.md) · [日本語](README.ja.md)

<div align="center" style="background:#1a1a2e;padding:20px;border-radius:8px">
  <img src="FunshiEngineGL/Imagenes/Logo/FunshiEngineGL_Logo_Principal_Blanco.svg" alt="FunshiEngineGL Logo" width="400"/>
  <br/>
  <strong>Игровой движок и редактор реального времени</strong>
  <br/>
  Написан на C++17 · Dear ImGui · OpenGL 3.3 Core
</div>

---

## Требования

### Операционная система
- **Linux** (проверено на Ubuntu 22.04/24.04, Debian 12)
- **Windows** (через MSVC + vcpkg, см. CI)
  - Также с MinGW (MSYS2): сборка копирует нужные DLL рядом с `FunshiEngineGL.exe` (`FunshiEngineGL/cmake/CopiarDependenciasMinGW.cmake`), поэтому он запускается и вне терминала MSYS2. Если сборка сообщает `no encontradas en ...`, установите этот пакет через `pacman`.
- **macOS** (экспериментально, без отдельной CI)

### Системные зависимости (Linux)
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

### Необязательные
- **JDK 17+** — нужен для `FUNSHI_JAVA=ON` (скрипты Java через JNI)
- **CEF** — нужен для `FUNSHI_WEBUI=ON` + `FUNSHI_CEF=ON` (веб-интерфейсы)

---

## Установка и сборка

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

### Основные параметры CMake

| Параметр | По умолчанию | Описание |
|----------|--------------|----------|
| `BUILD_ENGINE` | `ON` | Собрать библиотеку и исполняемый файл движка |
| `FUNSHI_JAVA` | `ON` | Поддержка скриптов Java (нужен JDK) |
| `FUNSHI_WEBUI` | `ON` | Поддержка веб-интерфейсов (бэкенд CEF) |
| `FUNSHI_CEF` | `OFF` | Собрать настоящий бэкенд CEF (~200 МБ) |
| `BUILD_RUNTIME` | `OFF` | Только библиотека движка (без редактора и тестов) |
| `USE_ASSIMP` | `ON` | Загрузка моделей через Assimp |
| `ENABLE_ASAN` | `OFF` | AddressSanitizer (только Debug) |

---

## Запуск

```bash
# Desde la raíz del repo
cd FunshiEngineGL && ./build/FunshiEngineGL
```

Редактор открывается с пустой сценой. Используйте **Файл → Создать** или перетащите ассеты в область файлов.

---

## Тесты

В проекте около 60 наборов тестов (модульные, интеграционные, рендеринг без окна, частицы, UI, звук, скрипты и т. д.).

```bash
# Ejecutar todas las pruebas
cd FunshiEngineGL/build && ctest --output-on-failure -j$(nproc)

# Ejecutar una suite concreta
./particulas-tests
./rendering-tests
./scripts-tests
```

В CI (GitHub Actions) они запускаются на Ubuntu, Windows (MSVC, генератор с несколькими конфигурациями) и Windows (MinGW, без движка).

---

## Снимки редактора

<div align="center">
  <img src="FunshiEngineGL/Imagenes/Logo/FunshiEngineGL_Demo_Escritorio.png" alt="FunshiEngineGL Demo - редактор в работе" width="800"/>
  <br/>
  <em>Редактор FunshiEngineGL с загруженной сценой (пример)</em>
</div>

---

## Документация

- [doc/api/README.ru.md](doc/api/README.ru.md) – Справочник API: каждый класс, struct, enum и функция из `FunshiEngineGL/src/`, по модулям
- [doc/uml/ArquitecturaUML.ru.md](doc/uml/ArquitecturaUML.ru.md) – Слоистая архитектура, карта модулей, зависимости и шаблоны проектирования
- [doc/uml/DiagramaClases.ru.md](doc/uml/DiagramaClases.ru.md) – UML-диаграммы классов всех подсистем
- [doc/uml/FlujoArranqueYBucle.ru.md](doc/uml/FlujoArranqueYBucle.ru.md) – Запуск, покадровый цикл, конечный автомат, ввод, GUI/MVP, локализация и команды
- [doc/uml/PipelineRenderizado.ru.md](doc/uml/PipelineRenderizado.ru.md) – Бэкенд OpenGL/GLES3, шейдеры, тени, видимость, `LoteEstatico`, кластеры, Hi-Z, ландшафт и постобработка
- [doc/uml/EscenaFisicaAudioAnimacion.ru.md](doc/uml/EscenaFisicaAudioAnimacion.ru.md) – Сущности, компоненты, сериализация, симуляция, физика Bullet, анимация, навигация, частицы, аудио и UI
- [doc/uml/ScriptingEventosYExtension.ru.md](doc/uml/ScriptingEventosYExtension.ru.md) – Среда скриптов (C++/Java/Kotlin/Rust), ABI `v0.0.44`, рефлексия, события, потоки, моды `.fmod`, сеть UDP и WebUI
- [doc/uml/PersistenciaHerramientasYExportacion.ru.md](doc/uml/PersistenciaHerramientasYExportacion.ru.md) – Ассеты, файлы, конфигурация, проекты, Git, UDP-канал управления, инспекция, терминал, экспорт и диагностика
- [doc/DocuTecnicoBugs.ru.md](doc/DocuTecnicoBugs.ru.md) – Технический реестр сбоев из-за ограничений внешних инструментов

---

## Лицензия

**Copyright 2026 Gianfranco Ivan Enrique**

Собственный код движка распространяется по **Apache License 2.0** (см. [LICENSE](LICENSE) и [NOTICE](NOTICE)).

Встроенные сторонние библиотеки (Dear ImGui, ImGuizmo, nlohmann/json, stb_image, GLM) сохраняют свои исходные лицензии —в основном MIT— и **не подпадают под Apache License 2.0**. Подробности о лицензиях, правообладателях и расположении см. в [THIRD_PARTY_NOTICES.ru.md](THIRD_PARTY_NOTICES.ru.md).
