# Персистентность, инструменты, управление, инспекция и экспорт — FunshiEngineOpenGL

[Español](PersistenciaHerramientasYExportacion.md) · [English](PersistenciaHerramientasYExportacion.en.md) · [Português](PersistenciaHerramientasYExportacion.pt.md) · **Русский** · [Deutsch](PersistenciaHerramientasYExportacion.de.md) · [日本語](PersistenciaHerramientasYExportacion.ja.md)

Пошаговая техническая документация управления ассетами, файловой системой и процессами, конфигурации и проектов, интеграции Git, UDP-канала управления редактором, headless API инспекции, PTY-терминала, конвейера экспорта Desktop/Android, менеджера тулчейнов и диагностики.

---

## 1. Управление ассетами (`Assets/`)

Расположение: `src/Assets/{AssetPath.h,AssetException.h}`, `Assets/Mallas/`, `Assets/Imagenes/`, `Assets/Tiles/`, `Assets/Tipos/`.

```mermaid
graph LR
    PATH["AssetPath::normalize()<br/>унифицирует /, сохраняя UNC и C:/"]
    AM["AssetManager (Flyweight)<br/>meshes_ + негативный кэш fallos_"]
    ASS["AssimpMeshLoader (IMeshLoader)<br/>Triangulate | JoinIdentical | GenSmoothNormals<br/>CalcTangentSpace | LimitBoneWeights (100 костей, 4 веса)<br/>PreTransformVertices при отсутствии костей · предупреждение об инвертированных гранях >50%"]
    TM["TextureManager (Flyweight)<br/>textures_ + монотонная version_"]
    STB["StbImageLoader (ITextureLoader)<br/>stbi_load RGBA + потокобезопасный voltearVertical<br/>dimensiones() через stbi_info без декодирования"]
    SPR["LienzoSprite (редактор пиксель-арта)<br/>макс. 2048px · 50 undo · PNG через miniz"]
    TIL["Tileset (JSON Tiled)<br/>ID с 1 · uvDeTile с half-texel inset · коллизии"]
    TIP["TiposArchivo::clasificar()<br/>проверяет расширение и JSON (<=4MB) -> 15 TipoArchivo"]

    PATH --> AM --> ASS
    PATH --> TM --> STB
```

---

## 2. Файловая система, наблюдатели, перетаскивание, буфер обмена и процессы (`FileManager/`, `GestorDeArchivos/`)

Расположение: `src/FileManager/`, `src/GestorDeArchivos/`.

```mermaid
graph TD
    FM["FileManager (Фасад)"] --> GA["GestorDeArchivos<br/>ArbolEnlazado~File*~ (File / Carpeta)<br/>CRUD + mover() с защитой от перезаписи и циклов"]
    FM --> FSW["FileSystemWatcher<br/>Linux: рекурсивный inotify_init1(NONBLOCK|CLOEXEC)<br/>Другие ОС: опрос mtime каждые 3000 мс"]
    FM --> SEL["FileSelection (общее состояние между Tree и Grid)"]
    FM --> DROP["IServicioDrop -> ReceptorDropGlfw<br/>очередь под мьютексом из колбэка GLFW, разбирается в кадре GUI"]
    FM --> CLIP["IServicioPortapapeles -> PortapapelesSistema<br/>PortapapelesParsers: text/uri-list (Linux) и CF_HDROP UTF-16->UTF-8 (Windows)"]
    PROC["Proceso::ejecutar / ejecutarConBloque (без shell)<br/>Windows: CreateProcessW (CREATE_NO_WINDOW + блок UTF-16)<br/>POSIX: argv/envp до fork + dup2 + execvp + waitpid"]
    BIN["Binario (некопируемая обёртка над бинарными ofstream/ifstream)"]
```

---

## 3. Конфигурация, жизненный цикл проектов и Git (`Configuracion/`, `Proyectos/`, `ControlVersiones/`)

Расположение: `src/Configuracion/`, `src/Proyectos/`, `src/ControlVersiones/`.

### 3.1 Разрешение корня данных (`ProjectPaths::directorioBase()`) и атомарная запись (`ConfigPersistence`)

```mermaid
flowchart TD
    P1{"1. Заданы FUNSHI_DATA_DIR / FUNSHI_PROJECTS_DATA_DIR?"}
    P2{"2. Задана FUNSHI_HOME?"}
    P3{"3. Существует .funshi-portable рядом с исполняемым файлом<br/>и проходит тест записи (.funshi_prueba_escritura)?"}
    P4["4. &lt;directorioFunshiHome()&gt;/FunshiEngine-DATA<br/>(Win: %LOCALAPPDATA%/FunshiEngine · Linux: $XDG_DATA_HOME или ~/.local/share/FunshiEngine)"]
    P5["5. Резерв: &lt;exeDir&gt;/FunshiEngine-DATA или legacy-данные пользователя"]

    P1 -->|Да| USE1["Использовать переменную"]
    P1 -->|Нет| P2
    P2 -->|Да| USE2["FUNSHI_HOME/FunshiEngine-DATA"]
    P2 -->|Нет| P3
    P3 -->|Да| USE3["&lt;exeDir&gt;/FunshiEngine-DATA"]
    P3 -->|Нет| P4 --> P5
```

- **Атомарная запись (`ConfigPersistence::escribirJson`)**: записывает отформатированный JSON в `<ruta>.tmp.<pid>.<seq>`, вызывает `flush()`, проверяет `out.good()` и заменяет целевой файл через `std::filesystem::rename` (сохраняя неизвестные ключи).
- **Трёхстороннее слияние (`guardarProyectoFusionado` / `EditorConfig::recargarProyectoExterno`)**: сравнивает локальное состояние в памяти со снимком `baseProyectoDisco_` и с файлом на диске по полям и по ключам словарей (`escenas`, `estadoVentanas`, `mods`), сохраняя внешние правки (например, от CLI), которые редактор не изменял.
- **Отложенное сохранение (`EditorConfig`)**: `solicitarGuardadoGeneral()` накапливает изменения в реальном времени, а `volcarGuardadoGeneral()` выполняет запись не чаще одного раза в `250 ms`.
- **Производительность (`ConfigRendimiento`)**: `Memory/Rendimiento.json` (`kVersion = 1`) с профилями (`Bajo`, `Medio`, `Alto`, `Personalizado`) и блоками `Dibujado`, `Calidad`, `Sombras` и `Fisica` (включая матрицу 32 слоёв `noChocan`).

### 3.2 Жизненный цикл проекта (`GestorDeProyectos`) и контроль версий (`ControlVersiones/`)

```mermaid
sequenceDiagram
    participant MENU as "MenuGUI / Запуск"
    participant GP as "GestorDeProyectos"
    participant CFG as "EditorConfig + ProjectManager"
    participant LAY as "LayoutInterfazProyecto"
    participant VIG as "VigilanteArchivosMemory"
    participant GS as "GameScene + GUIManager"

    MENU->>GP: sincronizarProyectoDesdeMenu() / prepararProyectoAlArrancar()
    GP->>GP: guardarEstadoActivo() уходящего проекта (если есть)
    GP->>CFG: RegistroProyectos::marcarAcceso() + RegistroDiagnosticos::usarProyecto()
    GP->>CFG: EditorConfig::fijarRaizAssets(src&lt;Proyecto&gt;/)
    GP->>GS: очистка TagRegistry, PrefabLibrary и кэша AudioEngine; настройка GUI и сцены
    GP->>LAY: сохранение уходящего imgui.ini и постановка в очередь отложенной загрузки нового Memory/imgui.ini
    GP->>CFG: cargarProyecto() + cargarIndiceEscenas(Memory/Escenas.json)
    GP->>GS: restaurarEstadosVentanas() -> enfocarVistaEscenaAlEntrar() -> cargarEscenaActual()
    GP->>VIG: наблюдение за Memory/ (debounce 0.15с; изменения на диске во время Play откладываются до Stop)
```

- **Файл `.fnep` (`ArchivoProyecto`) и `RegistroProyectos`**: каждый проект содержит `<Proyecto>.fnep` (`formato: "fnep"`, версия 1) и индексируется в `<Proyects>/proyectos.json`. `ImportarProyecto::importarEn()` сначала копирует данные в скрытый каталог `.importando-<Nombre>`, переименовывает `src<Origen>` и `.fnep`, а затем атомарно перемещает в конечную папку.
- **Git (`GitProyecto` + `ServicioGit`)**: вызывает `git` и `gh` через `Proceso::ejecutar` с переменными `GIT_TERMINAL_PROMPT=0` и `GH_PROMPT_DISABLED=1` (никогда не блокируется и не хранит учётные данные; отклоняет URL со встроенными учётными данными). `ServicioGit` выполняет операции в единственном фоновом потоке с автоматическим обновлением `InfoGit`.

---

## 4. UDP-канал управления редактором (`Control/`)

Расположение: `src/Control/{ProtocoloControl,PuenteControlEditor,AccionesControlEditor,EstadisticasControl}.{h,cpp}`.

```mermaid
sequenceDiagram
    participant CLI as "Внешний инструмент (FunshiCLI / Скрипт)"
    participant REG as "FUNSHI_HOME/registry/engine-control.json (0600)"
    participant PTE as "PuenteControlEditor (127.0.0.1:эфемерный порт)"
    participant ACC as "AccionesControlEditor"
    participant ED as "MainBucle / OrquestadorEstadoGUI / GameScene"

    ED->>PTE: abrir() -> bind UDP 127.0.0.1:0 + случайный 128-битный токен
    PTE->>REG: атомарная запись (.tmp -> chmod 0600 -> rename) с port, token, pid, version
    CLI->>REG: читает host, port, token и проверяет pid

    loop Каждый кадр редактора
        ED->>PTE: alComenzarCuadro() -> выбирает до 64 датаграмм (<= 60 KiB JSON)
        CLI->>PTE: {"version":1,"token":"...","id":"7","cmd":"step","args":{"frames":30}}
        Note over PTE: Проверка токена за постоянное время (tokensIguales);<br/>без валидного токена молча отбрасывается
        PTE->>ACC: ejecutar(pedido)
        alt Немедленная команда (status, stats, play, debug, pause, resume, stop, reset, keys, mouse, console)
            ACC-->>PTE: Listo / Error
            PTE-->>CLI: {"version":1,"id":"7","ok":true,"result":{...}}
        else Отложенная команда (step или screenshot)
            PTE->>PTE: ставит в очередь avance_ или capturas_ (прочие команды, кроме status/stats/console -> busy)
        end
        ED->>PTE: alTerminarCuadro(leerVentana) (перед SwapBuffers)
        Note over PTE: screenshot: glReadPixels RGBA8 -> вертикальный переворот PNG через miniz -> ответ<br/>step: по завершении frames или при simulation_stopped -> ответ
    end
```

- **Поддерживаемые команды (`AccionesControlEditor`)**: `status`, `stats` (`EstadisticasControl::estadisticasJson`), `play`, `debug`, `pause`, `resume`, `stop`, `reset`, `step` (`1..10000` кадров), `keys` (`hold`/`release`/`tap`/`releaseAll`), `mouse` (`dx`/`dy`/`x`/`y`/`widget`/`button`/`action`), `screenshot` (абсолютный `path`), `console` (`limit 1..500`, `since: play|session|all`, `module`, `contains`).
- Отключается переменной `FUNSHI_CONTROL_EDITOR=0`; никогда не открывается в экспортированных играх.

---

## 5. Headless API инспекции (`Inspeccion/`) и встроенный терминал (`Terminal/`)

### 5.1 `IApiEscena` (`Inspeccion/`)

Расположение: `src/Inspeccion/{ApiEscena.h,InspeccionEscena.*,PropiedadesComponentes*,TextoValor.*}`.

- Контракт `versionApiEscena = 1` без зависимостей от GUI и OpenGL.
- **Соглашение для корня (`idObjeto == 0`)**: указывает на `SceneRegistry::getRoot()` и ограничивает чтение/редактирование только компонентами с `descriptor->soloRaiz` (`PropiedadesEscena`).
- **Безопасная мутация**: `InspeccionEscena` проверяет существование объекта, каноническое имя в `CatalogoComponentes`, уникальность/предусловия и `DefPropiedad::validar()` (`TextoValor` отклоняет NaN/Inf) **до** отправки `CrearObjetoComando`, `EstablecerTagComando`, `AgregarComponenteComando`, `QuitarComponenteComando` или `AjustarVariableComando` в `GestorComandos`.
- **`CatalogoPropiedades`**: регистрирует 28 типов компонентов в 5 семействах (`Escena`, `Fisica`, `Render`, `Interfaz`, `Efectos`), всегда обращаясь к ним через публичные геттеры/сеттеры каждого компонента.

### 5.2 Встроенный терминал (`Terminal/`)

Расположение: `src/Terminal/{TerminalSession.*,TerminalEmulator.*,TerminalUnicode.h}`.

- **`TerminalSession`**:
  - **Windows**: `CreatePseudoConsole` (ConPTY) + `CreateProcessW` с флагами `EXTENDED_STARTUPINFO_PRESENT | CREATE_UNICODE_ENVIRONMENT` + Job Object с `JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE`.
  - **POSIX**: `openpty()` + `FD_CLOEXEC`, предварительная сборка `argv`/`envp` до `fork()`, закрытие дескрипторов `>= 3` в дочернем процессе через `SYS_close_range`, чтение мастер-дескриптора `O_NONBLOCK` через `poll()`, корректное завершение по `SIGHUP`, окно ожидания `350 ms` и `SIGKILL` при неответе.
  - Буфер вывода ограничен `1 MiB` с выравниванием по границам кодовых точек UTF-8.
- **`TerminalEmulator`**: конечный автомат из 10 состояний (`Texto`, `Escape`, `EscapeIntermedio`, `Csi`, `Osc`, `OscEscape`, `Dcs`, `DcsEscape`, `Apc`, `ApcEscape`), история на `2000` строк, полные атрибуты SGR (256-цветная палитра и 24-битный RGB `38;2`/`48;2`), альтернативный экран, DEC 1006 (мышь SGR), DEC 2026 (синхронизированный вывод) и расчёт ширины колонок Unicode (`TerminalUnicode`).

---

## 6. Конвейер экспорта Desktop / Android и тулчейны (`Exportador/`, `Toolchains/`)

Расположение: `src/Exportador/`, `src/Toolchains/`.

```mermaid
flowchart TD
    EXP["GameExporter::exportar(Config)<br/>EstadoExportacion: Configuracion -> Exportando -> Resultado<br/>Отдельный лог: logs/Exportacion_UTC.log"]
    PLAT{"Платформа?"}

    subgraph DESK ["Desktop (Linux / Windows MinGW или MSVC)"]
        D1["1. DescubrimientoScripts::descubrirEnProyecto()<br/>сканирует бинарники в поисках magic 'FSS1' + Scripts/"]
        D2["2. generarProyectoCMake(CacheExportacion/...)<br/>BUILD_RUNTIME=ON, ENABLE_ASAN=OFF, точка входа main_juego.cpp<br/>+ таргеты MODULE funshi_script_* + toolchain-mingw.cmake при кросс-компиляции"]
        D3["3. compilarEngineRuntime() -> funshi_engine (Ninja + ccache при наличии)<br/>4. compilarJuego() -> исполняемый файл + funshi_scripts_export"]
        D4["5. copiarAssetsYDependencias():<br/>ExportarEscenas -> scenes/ · Data/{InputActions,Rendimiento}.json<br/>Windows: транзитивное замыкание PE32/PE32+ (ImportacionesPE::leer)<br/>Linux: runtime .so в lib/ · kotlin-stdlib / CEF при использовании"]
        D5["6. empaquetarDistribucion():<br/>strip (Linux) · scripts_bin/cpp/ + scripts_bin/manifiesto.json<br/>IconoYFirmaExportacion (.ico/.rc, .desktop, Authenticode/GPG) · JuegoExportado.json"]
    end

    subgraph AND ["Android (ExportadorAndroid)"]
        A1["1. detectarEntorno(): Android SDK, новейший NDK, Gradle, JDK 17/21"]
        A2["2. generarProyectoGradle(): Gradle 8.5.2 + Kotlin 1.9.24 + GameActivity 3.0.5<br/>CMakeLists.txt (FUNSHI_GLES3=ON, BUILD_RUNTIME=ON, c++_shared)<br/>libfunshi_game.so + libfunshi_script_&lt;stem&gt;.so"]
        A3["3. Упаковать assets/Data/ + funshi_manifest.txt + funshi_build_id.txt (FNV1a64)<br/>Скопировать скрипты .java/.kt в src/main/java/ (ART/DEX)"]
        A4["4. Запустить Gradle (assembleDebug / assembleRelease / bundleRelease)<br/>+ опциональное развёртывание через GestorToolchains::desplegarApkEnDispositivo()"]
    end

    EXP --> PLAT
    PLAT -->|Linux / Windows| D1 --> D2 --> D3 --> D4 --> D5
    PLAT -->|Android| A1 --> A2 --> A3 --> A4
```

- **`GestorToolchains`** (`src/Toolchains/`): управляет каталогом `<FunshiEngine-DATA>/Toolchains/` для `AndroidExport`, `EscritorioNativo`, `ScriptingJava`, `ScriptingKotlin`, `ScriptingRust`, `AndroidEmulator` и `Scrcpy`. Поддерживает параллельную установку в независимых `SlotTarea`, сериализуя только доступ к общим каталогам (`mutexJdk_`, `mutexAndroidSdk_`), проверяет свободное место на диске перед установкой и интегрирует `adb`, `emulator` (`FunshiPhone_API34`) и `scrcpy`.

---

## 7. Система диагностики (`Diagnosticos/`)

Расположение: `src/Diagnosticos/RegistroDiagnosticos.{h,cpp}`.

```mermaid
flowchart LR
    PUB["Издатели (SceneSerializer, Model, Script,<br/>GestorMods, MotorHilos, main terminate)"]
    REG["RegistroDiagnosticos (mutex_ + atomic revision_)<br/>registrar() · registrarUnaVez(clave, 3s)<br/>Ограниченный буфер в памяти (макс. 2000 событий)"]
    JSONL["Персистентность JSON Lines (.jsonl)<br/>Глобально: logs/FunshiEngineGL_diagnosticos.jsonl<br/>Проект: Proyects/&lt;P&gt;/Memory/Diagnosticos/diagnosticos.jsonl"]
    CONS["Потребители без лишних блокировок:<br/>StatusBarInterface / TerminalInterface / Control (console)<br/>проверяют revision() перед пересборкой"]

    PUB --> REG --> JSONL
    REG --> CONS
```

- Каждая строка JSONL фиксирует `{"timestamp","level","module","message","project","exception","stack"}` с политикой `nlohmann::json::error_handler_t::replace`.
- `registrarExcepcionDiagnostica()` захватывает тип и трассировку стека `RuntimeException`, когда применимо; при смене проекта `usarProyecto(nombre)` переключает файл и загружает до последних `2000` валидных строк, корректно пропуская обрезанные строки.
