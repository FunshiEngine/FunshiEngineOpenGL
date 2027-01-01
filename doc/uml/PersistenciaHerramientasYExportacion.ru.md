# Персистентность, инструменты, управление, инспекция и экспорт — FunshiEngineOpenGL

[Español](PersistenciaHerramientasYExportacion.md) · [English](PersistenciaHerramientasYExportacion.en.md) · [Português](PersistenciaHerramientasYExportacion.pt.md) · **Русский** · [Deutsch](PersistenciaHerramientasYExportacion.de.md) · [日本語](PersistenciaHerramientasYExportacion.ja.md)

Пошаговая техническая документация управления ассетами, файловой системой и процессами, конфигурации и проектов, интеграции Git, UDP-канала управления редактором, headless API инспекции, PTY-терминала, конвейера экспорта Desktop/Android, менеджера тулчейнов и диагностики.

---

## 1. Управление ассетами (`Assets/`)

Расположение: `src/Assets/{AssetPath.h,AssetException.h}`, `Assets/Mallas/`, `Assets/Imagenes/`, `Assets/Tiles/`, `Assets/Tipos/`.

Обозначения связей: `<|--` наследование, `<|..` реализация интерфейса, `*--` композиция (владение), `o--` агрегация, `-->` ассоциация/использование, `..>` зависимость (использование без владения).

```mermaid
classDiagram
    class AssetPath {
        <<namespace>>
        +normalize(path) string
    }
    class IMeshLoader {
        <<interface>>
        +load(path) shared_ptr~Mesh~
    }
    class AssimpMeshLoader
    class AssetManager {
        -meshes_: unordered_map~string, Mesh~
        -fallos_: unordered_map~string, string~
        -loader_: unique_ptr~IMeshLoader~
        +getMesh(path) shared_ptr~const Mesh~
    }
    class ITextureLoader {
        <<interface>>
        +load(path) shared_ptr~Image~
    }
    class StbImageLoader {
        +dimensiones(path, w, h) bool
    }
    class TextureManager {
        -textures_: unordered_map~string, Image~
        -loader_: unique_ptr~ITextureLoader~
        -version_: uint64_t
        +getTexture(path) shared_ptr~const Image~
    }

    AssetManager ..> AssetPath
    TextureManager ..> AssetPath
    AssetManager *-- IMeshLoader
    IMeshLoader <|.. AssimpMeshLoader
    TextureManager *-- ITextureLoader
    ITextureLoader <|.. StbImageLoader
```

- **`AssetPath::normalize()`**: приводит разделители к `/` и сохраняет префиксы UNC и диска (`C:/`).
- **`AssetManager`** (Flyweight): кэш `meshes_` по нормализованному пути и негативный кэш `fallos_`.
- **`AssimpMeshLoader`**: `Triangulate | JoinIdenticalVertices | GenSmoothNormals | GenUVCoords | CalcTangentSpace | LimitBoneWeights` (до `kMaxHuesos` = 100 костей и `kMaxInfluenciasVertice` = 4 веса на вершину), `PreTransformVertices`, если у меша нет костей, и предупреждение, если инвертировано более 50 % граней.
- **`TextureManager`** (Flyweight): кэш `textures_` и монотонный счётчик `version_`.
- **`StbImageLoader`**: `stbi_load` в RGBA с потокобезопасным вертикальным отражением; `dimensiones()` использует `stbi_info` без декодирования.

| Класс или функция | Назначение |
|---|---|
| `LienzoSprite` | Холст редактора пиксель-арта: максимум 2048 px по стороне, 50 уровней отмены, экспорт PNG через miniz |
| `Tileset` | Тайлсет в JSON-формате Tiled: ID начинаются с 1, `uvDeTile` с отступом в полтекселя и коллизии для каждого тайла |
| `TiposArchivo::clasificar()` | Классифицирует файл по расширению, а JSON размером до 4 МБ — по содержимому, относя его к одному из 15 `TipoArchivo` |

---

## 2. Файловая система, наблюдатели, перетаскивание, буфер обмена и процессы (`FileManager/`, `GestorDeArchivos/`)

Расположение: `src/FileManager/`, `src/GestorDeArchivos/`.

```mermaid
classDiagram
    class FileManager {
        -gestor: unique_ptr~GestorDeArchivos~
        -vigilante: unique_ptr~FileSystemWatcher~
        -selection: FileSelection
        -portapapeles: IServicioPortapapeles*
        -receptorDrop: IServicioDrop*
        +refrescar()
        +mover(origen, destino) bool
    }
    class GestorDeArchivos {
        -treeFilePath: ArbolEnlazado~File*~
        +mover(origen, destino) bool
        +compareTreesByPath(first, second) bool
    }
    class File
    class Carpeta
    class FileSystemWatcher {
        +huboCambiosYConsumir() bool
        +tieneVigilanciaNativa() bool
        +vigilaContenido() bool
    }
    class FileSelection {
        <<struct>>
        +contadorCambios: unsigned long
    }
    class IServicioDrop {
        <<interface>>
        +drenar() vector~string~
    }
    class ReceptorDropGlfw
    class IServicioPortapapeles {
        <<interface>>
        +archivosEnPortapapeles() vector~string~
    }
    class PortapapelesSistema
    class PortapapelesParsers {
        <<namespace>>
    }
    class GUIManager

    FileManager *-- GestorDeArchivos
    FileManager *-- FileSystemWatcher
    FileManager *-- FileSelection
    FileManager --> IServicioDrop
    FileManager --> IServicioPortapapeles
    GestorDeArchivos o-- File
    File <|-- Carpeta
    IServicioDrop <|.. ReceptorDropGlfw
    IServicioPortapapeles <|.. PortapapelesSistema
    PortapapelesSistema ..> PortapapelesParsers
    GUIManager *-- ReceptorDropGlfw
    GUIManager *-- PortapapelesSistema
```

- **`GestorDeArchivos`**: дерево `ArbolEnlazado<File*>` (`File` / `Carpeta`), CRUD и `mover()` с защитой от перезаписи и циклов.
- **`FileSystemWatcher`**: в Linux — `inotify_init1(IN_NONBLOCK | IN_CLOEXEC)` с одним watch на каталог, опустошаемый один раз за кадр из потока GUI. На платформах без inotify `huboCambiosYConsumir()` каждые 3000 мс (`INTERVALO_POLLING_DEFECTO`) сравнивает `std::filesystem::last_write_time` корня с `ultimoMtimeRaiz_`; разрешение этой отметки зависит от стандартной библиотеки (в CRT MinGW она берётся из `stat` и имеет разрешение 1 с), поэтому несколько изменений в пределах одной секунды дают одно срабатывание. При `vigilarContenido`, равном `false`, маска не включает `IN_MODIFY`: так его создаёт `FileManager` для проводника, который показывает только пути; наблюдатели `Memory` и бинарных файлов сцены по-прежнему сообщают о записи.
- **`FileSelection`**: общее состояние дерева и сетки проводника; `contadorCambios` увеличивается при каждой файловой операции редактора, и `TreeFilesInterface` перестраивает дерево, когда значение отличается от `ultimoContadorVisto`.
- **Кэш `ContentFolderInterface`**: хранит список видимого каталога по пути и `mtime` (`cacheCarpeta`, `cacheMtime`); `invalidarCache()` очищает его в том же кадре при каждом удалении, вставке, импорте, перетаскивании или смене каталога, не дожидаясь изменения `mtime` каталога.
- **Drop (`ReceptorDropGlfw`)**: колбэк GLFW помещает пути в очередь под мьютексом, а представление разбирает их (`drenar()`) в своём кадре GUI.
- **Буфер обмена (`PortapapelesSistema`)**: `PortapapelesParsers` преобразует `text/uri-list` (Linux) и `CF_HDROP` UTF-16 в UTF-8 (Windows).
- `GUIManager` владеет `ReceptorDropGlfw` и `PortapapelesSistema` и внедряет их в `FileManager` (`setReceptorDrop`, `setPortapapeles`), который хранит только указатели.

| Компонент | Назначение |
|---|---|
| `Proceso::ejecutar` / `ejecutarConBloque` (`FileManager/Procesos/`) | Запускает процессы без shell. Windows: `CreateProcessW` с `CREATE_NO_WINDOW`; внутренняя функция `lanzar()`, получающая блок окружения UTF-16, добавляет `CREATE_UNICODE_ENVIRONMENT`, если блок передан. POSIX: `argv`/`envp` подготавливаются до `fork`, `dup2`, `execvp` и `waitpid` |
| `Binario` (`GestorDeArchivos/`) | Некопируемая обёртка над бинарными `ofstream`/`ifstream` или над уже открытым внешним потоком |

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
    P5["5. Резервный вариант: &lt;exeDir&gt;/FunshiEngine-DATA, если доступен для записи, иначе &lt;directorioDatosPorUsuario()&gt;/FunshiEngine-DATA<br/>(Win: %APPDATA%/FunshiEngineGL · Linux: $XDG_DATA_HOME/FunshiEngineGL или ~/.local/share/FunshiEngineGL)"]

    P1 -->|"Да"| USE1["Использовать переменную"]
    P1 -->|"Нет"| P2
    P2 -->|"Да"| USE2["FUNSHI_HOME/FunshiEngine-DATA"]
    P2 -->|"Нет"| P3
    P3 -->|"Да"| USE3["&lt;exeDir&gt;/FunshiEngine-DATA"]
    P3 -->|"Нет"| P4 --> P5
```

- **Зарезервированные имена в корне данных**: `ProjectPaths::esNombreValido()` отклоняет имена, которые `esReservado()` (`ProjectPaths.cpp`) объявляет зарезервированными: `Proyects`, `Configuraciones`, `Exportaciones`, `Binarios`, `Memory`, `Interfaces`, `Sonidos`, `Configuracion.json`, `imgui.ini`, `logs`, `Mods`, `cache`, `Toolchains`, а также имена, начинающиеся с `src`. `ProjectManager::migrarProyectosAntiguosEn()` перемещает в `Proyects/` только каталоги корня с допустимым именем, поэтому каталоги движка остаются в корне.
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
    GP->>CFG: EditorConfig::fijarRaizAssets(src#lt;Proyecto#gt;/)
    GP->>GS: очистка TagRegistry, PrefabLibrary и кэша AudioEngine, настройка GUI и сцены
    GP->>LAY: сохранение уходящего imgui.ini и постановка в очередь отложенной загрузки нового Memory/imgui.ini
    GP->>CFG: cargarProyecto() + cargarIndiceEscenas(Memory/Escenas.json)
    GP->>GS: restaurarEstadosVentanas() -> enfocarVistaEscenaAlEntrar() -> cargarEscenaActual()
    GP->>VIG: наблюдение за Memory/ (debounce 0.15с, изменение на диске во время Play применяется при Stop)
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
        Note over PTE: Проверка токена за постоянное время (tokensIguales),<br/>без валидного токена молча отбрасывается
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
- **`CatalogoPropiedades`**: регистрирует 31 тип компонентов в 5 семействах (`Escena`, `Fisica`, `Render`, `Interfaz`, `Efectos`), всегда обращаясь к ним через публичные геттеры/сеттеры каждого компонента.

### 5.2 Встроенный терминал (`Terminal/`)

Расположение: `src/Terminal/{BufferSalidaTerminal.*,TerminalSession.*,TerminalEmulator.*,TerminalUnicode.h}`.

- **`TerminalSession`**:
  - **Windows**: `CreatePseudoConsole` (ConPTY) + `CreateProcessW` с флагами `EXTENDED_STARTUPINFO_PRESENT | CREATE_UNICODE_ENVIRONMENT` + Job Object с `JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE`.
  - **POSIX**: `openpty()` + `FD_CLOEXEC`, предварительная сборка `argv`/`envp` до `fork()`, закрытие дескрипторов `>= 3` в дочернем процессе через `SYS_close_range`, чтение мастер-дескриптора `O_NONBLOCK` через `poll()`, корректное завершение по `SIGHUP`, окно ожидания `350 ms` и `SIGKILL` при неответе.
  - Непрочитанный вывод хранится в `BufferSalidaTerminal`: кольцо, ограниченное `1 MiB`, где каждый новый блок перезаписывает самые старые байты без сдвига остальных; срез отступает на предшествующие ему байты продолжения UTF-8.
- **`TerminalEmulator`**: конечный автомат из 10 состояний (`Texto`, `Escape`, `EscapeIntermedio`, `Csi`, `Osc`, `OscEscape`, `Dcs`, `DcsEscape`, `Apc`, `ApcEscape`), история на `2000` строк, полные атрибуты SGR (256-цветная палитра и 24-битный RGB `38;2`/`48;2`), альтернативный экран, DEC 1006 (мышь SGR), DEC 2026 (синхронизированный вывод) и расчёт ширины колонок Unicode (`TerminalUnicode`).

---

## 6. Конвейер экспорта Desktop / Android и тулчейны (`Exportador/`, `Toolchains/`)

Расположение: `src/Exportador/`, `src/Toolchains/`.

```mermaid
flowchart TD
    EXP["GameExporter::exportar(Config)<br/>EstadoExportacion: Configuracion -> Exportando -> Resultado<br/>Отдельный лог: logs/Exportacion_&lt;UTC&gt;.log"]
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
        A3["3. Упаковать assets/Data/ + funshi_manifest.txt + funshi_build_id.txt (FNV-1a 64)<br/>Скопировать скрипты .java/.kt в src/main/java/ (ART/DEX)"]
        A4["4. Запустить Gradle (assembleDebug / assembleRelease / bundleRelease)<br/>+ опциональное развёртывание через GestorToolchains::desplegarApkEnDispositivo()"]
    end

    EXP --> PLAT
    PLAT -->|"Linux / Windows"| D1 --> D2 --> D3 --> D4 --> D5
    PLAT -->|"Android"| A1 --> A2 --> A3 --> A4
```

- **Лог экспорта**: `GameExporter::rutaLogExportacion()` создаёт `logs/Exportacion_<UTC>.log` с отметкой `%Y%m%d_%H%M%S` в UTC и добавляет `_2`, `_3`…, если такое имя уже существует.
- **Каталог сборки**: `GameExporter::directorioBuildTemporal()` резервирует `<temp>/funshi_export_<UTC>_<n>` через `std::filesystem::create_directory`, который атомарен: каждый экспорт получает собственный одноразовый каталог (до 1000 попыток подбора `n`). Компиляция скриптов C++ аналогично использует собственный `tmp_<id>` для каждой компиляции (`CacheArtefactosCpp::siguienteIdTemporal()`).
- **Среда выполнения CEF**: при `FUNSHI_CEF` `copiarRuntimeCef()` копирует из папки исполняемого файла редактора `libcef.so`/`libcef.dll`, `chrome_elf.dll`, имеющиеся библиотеки EGL/GLES/SwiftShader, `icudtl.dat`, `v8_context_snapshot.bin`, `snapshot_blob.bin`, `resources.pak`, `chrome_100_percent.pak`, `chrome_200_percent.pak` и `locales/` в выходной каталог игры, рядом с экспортированным исполняемым файлом.
- **`GestorToolchains`** (`src/Toolchains/`): управляет каталогом `<FunshiEngine-DATA>/Toolchains/` для `AndroidExport`, `EscritorioNativo`, `ScriptingJava`, `ScriptingKotlin`, `ScriptingRust`, `AndroidEmulator` и `Scrcpy`. Поддерживает параллельную установку в независимых `SlotTarea`, сериализуя только доступ к общим каталогам (`mutexJdk_`, `mutexAndroidSdk_`), проверяет свободное место на диске перед установкой и интегрирует `adb`, `emulator` (`FunshiPhone_API34`) и `scrcpy`.

---

## 7. Система диагностики (`Diagnosticos/`)

Расположение: `src/Diagnosticos/{RegistroDiagnosticos,EscritorDiagnosticos}.{h,cpp}`.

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
- Строки записываются через `EscritorDiagnosticos` под mutex и попадают на диск до возврата из `registrar()`. В POSIX файл остаётся открытым между событиями (`O_APPEND`) и открывается заново, если путь больше не указывает на тот же файл; `limpiarTodo()` и `insertarAntes()` перезаписывают его с усечением, а `cambiarArchivo()` освобождает. В Windows файл открывается и закрывается при каждом событии.
