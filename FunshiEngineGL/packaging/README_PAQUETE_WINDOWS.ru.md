# Пакет для Windows: beta / alpha / demo

[Español](README_PAQUETE_WINDOWS.md) · [English](README_PAQUETE_WINDOWS.en.md) · [Português](README_PAQUETE_WINDOWS.pt.md) · **Русский** · [Deutsch](README_PAQUETE_WINDOWS.de.md) · [日本語](README_PAQUETE_WINDOWS.ja.md)

В этом каталоге есть ВСЁ необходимое для сборки установщика FunshiEngineGL для
Windows (его также использует конвейер GitHub Actions).

## Что создаётся

```
packaging/
├── FunshiEngineGL_setup.iss      Script Inno Setup 6 (el instalador)
├── HacerInstalador.bat           UN CLIC: dependencias + build + dist + setup.exe
├── stage_dist_win.ps1            Monta packaging\dist\ (exe + dlls + Imagenes)
├── README_PAQUETE_WINDOWS.md     (este archivo)
└── dist\                         Montaje de lo que se instala (autogenerado)
└── instalador\                   Setup final: FunshiEngineGL-<version>-<canal>-setup.exe
```

## Требования (один раз, на вашем ПК с Windows)

1. Visual Studio 2022 (Desktop C++).
2. CMake в PATH.
3. Клонированный vcpkg (http://vcpkg.io + `bootstrap-vcpkg.bat`). Он
   определяется через `VCPKG_ROOT`, или `C:\Users\gianf\vcpkg`, или
   `C:\vcpkg`.
4. Inno Setup 6 (https://jrsoftware.org/isinfo.php) — **необязательно**: без
   него собирается только `dist\`, без установщика.

## Сборка установщика

```bat
cd FunshiEngineGL\packaging
HacerInstalador.bat            REM build + dist + setup.exe
```

Выполняемые шаги:

1. `vcpkg install glfw3 assimp bullet3 glm --triplet x64-windows`
   (скачивает зависимости; в первый раз занимает несколько минут).
2. `cmake` настраивает `build-win` с toolchain vcpkg в режиме **Release**.
3. Собирает `FunshiEngineGL.exe` и запускает `ctest` (если тесты не проходят,
   установщик **не** создаётся: красное не публикуется).
4. `stage_dist_win.ps1` собирает `dist\`:
   - `FunshiEngineGL.exe`
   - DLL из vcpkg (`glfw3.dll`, `assimp-*.dll`, `Bullet*.dll`, `zlib1.dll`, ...)
   - среда выполнения VC++ (`msvcp140.dll`, `vcruntime140*.dll`), если есть
     redist
   - `Imagenes\` (значки редактора, обязательны)
5. Если есть Inno Setup, компилирует
   `dist\instalador\FunshiEngineGL-<версия>-<канал>-setup.exe` (папку вывода
   задаёт `.iss`: `OutputDir` указывается относительно `SourceDir`, то есть
   `dist`). Это тот же путь, который публикует CI, поэтому установщик, собранный
   вручную, загружается как артефакт без перемещений.

## Что устанавливает setup.exe

- Программу, DLL и папки в `%LOCALAPPDATA%\Programs\FunshiEngineGL\` (папка
  программ пользователя).
- Ярлыки в меню «Пуск» и на рабочем столе, которые запускаются в папке
  приложения, чтобы `IconosGUI` нашёл свои изображения, а скрипты C++ — свои
  заголовки.
- Создаёт пустой корень `{app}\FunshiEngine-DATA\`: там живут проекты,
  которые создаёт пользователь (`<имя>\Memory\Binarios\Scene`,
  `<имя>\src<имя>`), и конфигурация (`Configuracion.json`, `imgui.ini`).
  Фиксированные папки `Modelos\Texturas\Imagenes` не устанавливаются.
- По желанию, флажками на странице компонентов: **FunshiEngineCLI** и
  **FunshiEngineAI**. Они не входят в установщик: если флажок отмечен, они
  скачиваются из последнего релиза своего репозитория и устанавливаются сами в
  `{app}\FunshiEngineCLI\` (добавляется в `PATH` пользователя) и
  `{app}\FunshiEngineAI\` (с ярлыком в меню «Пуск»). Без интернета движок всё
  равно устанавливается, а в конце показывается предупреждение. При удалении
  они тоже удаляются.

Установка выполняется **для пользователя и без UAC**
(`PrivilegesRequired=lowest`). Она не запрашивает пароль администратора и
ничего не пишет в `Program Files`.

> Единственное исключение: если вы соглашаетесь скачать JDK, который предлагает
> установщик, MSI Temurin устанавливается для всей машины, и этот шаг может
> запросить повышение прав, потому что прописывает `JAVA_HOME` в окружение
> компьютера.

### Обновление с версии, установленной с правами администратора

Старые установки с `PrivilegesRequired=admin` остались в
`C:\Program Files\FunshiEngineGL` и зарегистрированы в HKLM. Новая
регистрируется для пользователя (HKCU), поэтому Inno не считает их одним и тем
же приложением: **удалите предыдущую версию перед установкой новой**, иначе
останутся две копии. Ваши проекты не потеряются: они лежат в папке
`FunshiEngine-DATA` старой установки, и движок копирует только недостающее,
когда находит исходную папку недоступной для записи (миграция `ProjectPaths`).

### Где движок хранит данные пользователя

Любая запись идёт в один корень — тот, который определяет
`ProjectPaths::directorioBase()`: `{app}\FunshiEngine-DATA` (рядом с
исполняемым файлом), если туда можно писать, а иначе папка данных пользователя
(`%APPDATA%\FunshiEngineGL\FunshiEngine-DATA`). Движок выбирает корень,
действительно проверяя возможность записи, а не предполагая, где он находится.

При установке для пользователя обычно срабатывает первый вариант, потому что
`{app}` находится в вашем профиле. Второй появляется, когда движок запущен с
повышенными правами из установки в `Program Files` или когда папка
исполняемого файла доступна только для чтения.

Журнал пишется в `logs\` внутри того же корня, поэтому он всегда создаётся
(`FunshiEngineGL_<AAAAMMDD_HHMMSS>.log`, время UTC).

Проверено на реальном исполняемом файле: при папке только для чтения он ничего
туда не пишет, и всё дерево (`Configuraciones`, `Proyects`, `Exportaciones`,
`logs`) появляется в папке данных пользователя. Это не гипотеза: без
запасного варианта запись молча не удавалась — ни один вызывающий код не
проверял результат, — и движок нормально читал, но не мог сохранить ни
конфигурацию, ни сцены.

## Версии для demo/alpha/beta

У версии продукта один источник: `FUNSHI_VERSION` в
`FunshiEngineGL/CMakeLists.txt`. Из неё берутся версия проекта и ресурс
`VERSIONINFO` у `.exe`. Её можно изменить, не трогая файл:

```bash
cmake -B build -S FunshiEngineGL -DFUNSHI_VERSION=0.6.0
```

У `.iss` свой `MiVersion` для имени установщика и канала:

```iss
#define MiVersion "0.5.6"
#define MiCanal "alpha"   ; demo | alpha | beta | rc
```

Он должен совпадать с версией упаковываемого `.exe`; иначе установщик
объявит одну версию, а внутри окажется другая. При публикации из GitHub Actions
за этим следить не нужно: workflow передаёт номер тега в `-DFUNSHI_VERSION` и
переписывает `MiVersion` в `.iss` тем же значением (установщик для Linux на Qt
IFW версионируется так же: workflow переписывает `Version` в
`packaging/ifw/config/config.xml`, а также `Version` и `ReleaseDate` в
`packaging/ifw/packages/com.funshi.engine/meta/package.xml`). При ручной сборке
меняйте оба места.

Каждая комбинация создаёт свой файл, поэтому сборки не смешиваются (например,
`FunshiEngineGL-0.5.6-beta-setup.exe`).

## Первый запуск и демо-сцена

- В первый раз сцена пустая (редактор создаёт `SceneBBDDObjetos.txt` при
  загрузке).
- При создании проекта папки создаются автоматически в
  `{app}\FunshiEngine-DATA\<имя>\` (`Memory\Binarios\Scene` + `src<имя>`).
  Перетаскивайте сетки из дерева файлов (корень `src<имя>`) во вьюпорт, чтобы
  собрать демо-сцену.
- Пути к ресурсам сохраняются **относительно корня проекта** (`src<имя>`),
  поэтому переживают перенос папки проекта.

## GitHub Actions (автоматический установщик)

Workflow `.github/workflows/windows-release.yml` собирает установщик на
Windows-раннере и публикует его как артефакт, не трогая ваш ПК:

- Вручную: `Actions` -> `Windows (instalador)` -> `Run workflow`.
- Автоматически: при создании тега `v*` (например, `git tag v0.5.0-alpha`).

Первый запуск занимает ~10-15 мин (собирает Assimp и Bullet из vcpkg); потом
всё кэшируется и работает намного быстрее.

## Известные ограничения (исправить на пути к 1.0)

1. **Абсолютные пути проекта**: пути к ресурсам сохраняются относительно корня
   открытого проекта (`src<имя>`), а не папки исполняемого файла. Папку проекта
   можно переносить, и они остаются верными. Пока не решён случай сохранённого
   пути, пришедшего с другого компьютера.
2. **Сцены с путями Linux**: файлы `.db` хранят абсолютные пути, которые были
   загружены. Сцена, сделанная в Linux (`/home/.../FunshiEngine-DATA/...`), не
   найдёт свои ресурсы в Windows как есть; нужно заново импортировать модели из
   дерева или пересоздать сцену в Windows.
