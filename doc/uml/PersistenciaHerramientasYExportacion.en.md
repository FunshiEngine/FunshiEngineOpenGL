# Persistence, Tools, Control, Inspection, and Export — FunshiEngineOpenGL

[Español](PersistenciaHerramientasYExportacion.md) · **English** · [Português](PersistenciaHerramientasYExportacion.pt.md) · [Русский](PersistenciaHerramientasYExportacion.ru.md) · [Deutsch](PersistenciaHerramientasYExportacion.de.md) · [日本語](PersistenciaHerramientasYExportacion.ja.md)

Step-by-step technical documentation of asset management, filesystem and processes, configuration and projects, Git integration, the editor's UDP control channel, the headless inspection API, the PTY terminal, the Desktop/Android export pipeline, the toolchain manager, and diagnostics.

---

## 1. Asset Management (`Assets/`)

Location: `src/Assets/{AssetPath.h,AssetException.h}`, `Assets/Mallas/`, `Assets/Imagenes/`, `Assets/Tiles/`, `Assets/Tipos/`.

Relationship conventions: `<|--` inheritance, `<|..` interface implementation, `*--` composition (ownership), `o--` aggregation, `-->` association/use, `..>` dependency (use without ownership).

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

- **`AssetPath::normalize()`**: unifies separators to `/` and preserves UNC and drive (`C:/`) prefixes.
- **`AssetManager`** (Flyweight): `meshes_` cache by normalized path and `fallos_` negative cache.
- **`AssimpMeshLoader`**: `Triangulate | JoinIdenticalVertices | GenSmoothNormals | GenUVCoords | CalcTangentSpace | LimitBoneWeights` (up to `kMaxHuesos` = 100 bones and `kMaxInfluenciasVertice` = 4 weights per vertex), `PreTransformVertices` when the mesh has no bones, and a warning when more than 50 % of the faces are inverted.
- **`TextureManager`** (Flyweight): `textures_` cache and monotonic `version_` counter.
- **`StbImageLoader`**: `stbi_load` in RGBA with thread-safe vertical flip; `dimensiones()` uses `stbi_info` without decoding.

| Class or function | Purpose |
|---|---|
| `LienzoSprite` | Pixel art editor canvas: maximum 2048 px per side, 50 undo levels, PNG export with miniz |
| `Tileset` | Tiled JSON tileset: 1-based IDs, `uvDeTile` with a half-texel inset, and per-tile collisions |
| `TiposArchivo::clasificar()` | Classifies a file by extension and, for JSON up to 4 MB, by content into one of the 15 `TipoArchivo` values |

---

## 2. Filesystem, Watchers, Drop, Clipboard, and Processes (`FileManager/`, `GestorDeArchivos/`)

Location: `src/FileManager/`, `src/GestorDeArchivos/`.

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

- **`GestorDeArchivos`**: `ArbolEnlazado<File*>` tree (`File` / `Carpeta`), CRUD, and `mover()` with protection against overwrites and cycles.
- **`FileSystemWatcher`**: on Linux, `inotify_init1(IN_NONBLOCK | IN_CLOEXEC)` with one watch per folder, drained once per frame from the GUI thread. On platforms without inotify, `huboCambiosYConsumir()` compares every 3000 ms (`INTERVALO_POLLING_DEFECTO`) the root's `std::filesystem::last_write_time` with `ultimoMtimeRaiz_`; the resolution of that timestamp depends on the standard library (with the MinGW CRT it comes from `stat` and has 1 s resolution), so several changes within the same second produce a single detection. With `vigilarContenido` set to `false` the mask leaves out `IN_MODIFY`: that is how `FileManager` creates it for the explorer, which only shows paths; the `Memory` and scene binaries watchers keep reporting writes.
- **`FileSelection`**: state shared between the file browser's tree and grid; `contadorCambios` increases with each editor file operation, and `TreeFilesInterface` rebuilds the tree when it differs from `ultimoContadorVisto`.
- **`ContentFolderInterface` cache**: stores the listing of the visible folder by path and `mtime` (`cacheCarpeta`, `cacheMtime`); `invalidarCache()` clears it in the same frame as each delete, paste, import, drag, or folder change, without waiting for the directory's `mtime` to change.
- **Drop (`ReceptorDropGlfw`)**: the GLFW callback enqueues the paths into a mutex-protected queue and the view drains them (`drenar()`) during its GUI frame.
- **Clipboard (`PortapapelesSistema`)**: `PortapapelesParsers` translates `text/uri-list` (Linux) and UTF-16 `CF_HDROP` to UTF-8 (Windows).
- `GUIManager` owns `ReceptorDropGlfw` and `PortapapelesSistema` and injects them into `FileManager` (`setReceptorDrop`, `setPortapapeles`), which only stores pointers.

| Component | Purpose |
|---|---|
| `Proceso::ejecutar` / `ejecutarConBloque` (`FileManager/Procesos/`) | Launches processes without a shell. Windows: `CreateProcessW` with `CREATE_NO_WINDOW`; the internal function `lanzar()`, which receives the UTF-16 environment block, adds `CREATE_UNICODE_ENVIRONMENT` when a block is present. POSIX: `argv`/`envp` prepared before `fork`, `dup2`, `execvp`, and `waitpid` |
| `Binario` (`GestorDeArchivos/`) | Non-copyable wrapper over binary `ofstream`/`ifstream` or an already open external stream |

---

## 3. Configuration, Project Lifecycle, and Git (`Configuracion/`, `Proyectos/`, `ControlVersiones/`)

Location: `src/Configuracion/`, `src/Proyectos/`, `src/ControlVersiones/`.

### 3.1 Data Root Resolution (`ProjectPaths::directorioBase()`) and Atomic Persistence (`ConfigPersistence`)

```mermaid
flowchart TD
    P1{"1. FUNSHI_DATA_DIR / FUNSHI_PROJECTS_DATA_DIR?"}
    P2{"2. FUNSHI_HOME defined?"}
    P3{"3. .funshi-portable exists next to executable<br/>and passes write probe (.funshi_prueba_escritura)?"}
    P4["4. &lt;directorioFunshiHome()&gt;/FunshiEngine-DATA<br/>(Win: %LOCALAPPDATA%/FunshiEngine · Linux: $XDG_DATA_HOME or ~/.local/share/FunshiEngine)"]
    P5["5. Fallback: &lt;exeDir&gt;/FunshiEngine-DATA if writable, or &lt;directorioDatosPorUsuario()&gt;/FunshiEngine-DATA<br/>(Win: %APPDATA%/FunshiEngineGL · Linux: $XDG_DATA_HOME/FunshiEngineGL or ~/.local/share/FunshiEngineGL)"]

    P1 -->|"Yes"| USE1["Use env var"]
    P1 -->|"No"| P2
    P2 -->|"Yes"| USE2["FUNSHI_HOME/FunshiEngine-DATA"]
    P2 -->|"No"| P3
    P3 -->|"Yes"| USE3["&lt;exeDir&gt;/FunshiEngine-DATA"]
    P3 -->|"No"| P4 --> P5
```

- **Reserved names in the data root**: `ProjectPaths::esNombreValido()` rejects the names that `esReservado()` (`ProjectPaths.cpp`) declares reserved: `Proyects`, `Configuraciones`, `Exportaciones`, `Binarios`, `Memory`, `Interfaces`, `Sonidos`, `Configuracion.json`, `imgui.ini`, `logs`, `Mods`, `cache`, `Toolchains`, and names starting with `src`. `ProjectManager::migrarProyectosAntiguosEn()` only moves root folders with a valid name into `Proyects/`, so the engine's folders remain in the root.
- **Atomic write (`ConfigPersistence::escribirJson`)**: writes formatted JSON to `<ruta>.tmp.<pid>.<seq>`, calls `flush()`, checks `out.good()`, and replaces via `std::filesystem::rename` (preserving unknown keys).
- **3-way merge (`guardarProyectoFusionado` / `EditorConfig::recargarProyectoExterno`)**: compares in-memory local state against the `baseProyectoDisco_` snapshot and the on-disk file, field-by-field and key-by-key in maps (`escenas`, `estadoVentanas`, `mods`), preserving external edits (e.g., CLI) not modified by the editor.
- **Deferred save (`EditorConfig`)**: `solicitarGuardadoGeneral()` coalesces live changes and `volcarGuardadoGeneral()` writes at most once every `250 ms`.
- **Performance (`ConfigRendimiento`)**: `Memory/Rendimiento.json` (`kVersion = 1`) with profiles (`Bajo`, `Medio`, `Alto`, `Personalizado`) and `Dibujado`, `Calidad`, `Sombras`, and `Fisica` blocks (including the 32-layer `noChocan` matrix).

### 3.2 Project Lifecycle (`GestorDeProyectos`) and Version Control (`ControlVersiones/`)

```mermaid
sequenceDiagram
    participant MENU as "MenuGUI / Startup"
    participant GP as "GestorDeProyectos"
    participant CFG as "EditorConfig + ProjectManager"
    participant LAY as "LayoutInterfazProyecto"
    participant VIG as "VigilanteArchivosMemory"
    participant GS as "GameScene + GUIManager"

    MENU->>GP: sincronizarProyectoDesdeMenu() / prepararProyectoAlArrancar()
    GP->>GP: guardarEstadoActivo() of outgoing project (if any)
    GP->>CFG: RegistroProyectos::marcarAcceso() + RegistroDiagnosticos::usarProyecto()
    GP->>CFG: EditorConfig::fijarRaizAssets(src#lt;Proyecto#gt;/)
    GP->>GS: clear TagRegistry, PrefabLibrary, and AudioEngine cache, configure GUI and scene
    GP->>LAY: save outgoing imgui.ini and queue deferred load of new Memory/imgui.ini
    GP->>CFG: cargarProyecto() + cargarIndiceEscenas(Memory/Escenas.json)
    GP->>GS: restaurarEstadosVentanas() -> enfocarVistaEscenaAlEntrar() -> cargarEscenaActual()
    GP->>VIG: watch Memory/ (0.15s debounce, a disk change during Play is applied on Stop)
```

- **`.fnep` file (`ArchivoProyecto`) and `RegistroProyectos`**: each project contains `<Proyecto>.fnep` (`formato: "fnep"`, version 1) and is indexed in `<Proyects>/proyectos.json`. `ImportarProyecto::importarEn()` first copies into a hidden `.importando-<Nombre>` folder, renames `src<Origen>` and `.fnep`, and atomically moves into the final destination.
- **Git (`GitProyecto` + `ServicioGit`)**: invokes `git` and `gh` via `Proceso::ejecutar` with `GIT_TERMINAL_PROMPT=0` and `GH_PROMPT_DISABLED=1` (never blocks or stores credentials; rejects URLs with embedded credentials). `ServicioGit` runs operations on a single background thread with automatic `InfoGit` refresh.

---

## 4. Editor UDP Control Channel (`Control/`)

Location: `src/Control/{ProtocoloControl,PuenteControlEditor,AccionesControlEditor,EstadisticasControl}.{h,cpp}`.

```mermaid
sequenceDiagram
    participant CLI as "External Tool (FunshiCLI / Script)"
    participant REG as "FUNSHI_HOME/registry/engine-control.json (0600)"
    participant PTE as "PuenteControlEditor (127.0.0.1:ephemeral port)"
    participant ACC as "AccionesControlEditor"
    participant ED as "MainBucle / OrquestadorEstadoGUI / GameScene"

    ED->>PTE: abrir() -> bind UDP 127.0.0.1:0 + 128-bit random token
    PTE->>REG: atomic write (.tmp -> chmod 0600 -> rename) with port, token, pid, version
    CLI->>REG: reads host, port, token and verifies pid

    loop Each editor frame
        ED->>PTE: alComenzarCuadro() -> drains up to 64 datagrams (<= 60 KiB JSON)
        CLI->>PTE: {"version":1,"token":"...","id":"7","cmd":"step","args":{"frames":30}}
        Note over PTE: Constant-time token check (tokensIguales),<br/>silently drops requests without a valid token
        PTE->>ACC: ejecutar(pedido)
        alt Immediate command (status, stats, play, debug, pause, resume, stop, reset, keys, mouse, console)
            ACC-->>PTE: Listo / Error
            PTE-->>CLI: {"version":1,"id":"7","ok":true,"result":{...}}
        else Deferred command (step or screenshot)
            PTE->>PTE: queues avance_ or capturas_ (other commands except status/stats/console -> busy)
        end
        ED->>PTE: alTerminarCuadro(leerVentana) (before SwapBuffers)
        Note over PTE: screenshot: glReadPixels RGBA8 -> vertical-flip PNG via miniz -> replies<br/>step: on completing frames or simulation_stopped -> replies
    end
```

- **Supported commands (`AccionesControlEditor`)**: `status`, `stats` (`EstadisticasControl::estadisticasJson`), `play`, `debug`, `pause`, `resume`, `stop`, `reset`, `step` (`1..10000` frames), `keys` (`hold`/`release`/`tap`/`releaseAll`), `mouse` (`dx`/`dy`/`x`/`y`/`widget`/`button`/`action`), `screenshot` (absolute `path`), `console` (`limit 1..500`, `since: play|session|all`, `module`, `contains`).
- Can be disabled with `FUNSHI_CONTROL_EDITOR=0`; never opened in exported games.

---

## 5. Headless Inspection API (`Inspeccion/`) and Integrated Terminal (`Terminal/`)

### 5.1 `IApiEscena` (`Inspeccion/`)

Location: `src/Inspeccion/{ApiEscena.h,InspeccionEscena.*,PropiedadesComponentes*,TextoValor.*}`.

- `versionApiEscena = 1` contract with no GUI or OpenGL dependencies.
- **Root convention (`idObjeto == 0`)**: targets `SceneRegistry::getRoot()` and restricts reading/editing strictly to components with `descriptor->soloRaiz` (`PropiedadesEscena`).
- **Safe mutation**: `InspeccionEscena` validates existence, canonical name in `CatalogoComponentes`, uniqueness/prerequisites, and `DefPropiedad::validar()` (`TextoValor` rejects NaN/Inf) **before** dispatching `CrearObjetoComando`, `EstablecerTagComando`, `AgregarComponenteComando`, `QuitarComponenteComando`, or `AjustarVariableComando` into `GestorComandos`.
- **`CatalogoPropiedades`**: registers 31 component types across 5 families (`Escena`, `Fisica`, `Render`, `Interfaz`, `Efectos`), always accessing each component through its public getters/setters.

### 5.2 Integrated Terminal (`Terminal/`)

Location: `src/Terminal/{BufferSalidaTerminal.*,TerminalSession.*,TerminalEmulator.*,TerminalUnicode.h}`.

- **`TerminalSession`**:
  - **Windows**: `CreatePseudoConsole` (ConPTY) + `CreateProcessW` with `EXTENDED_STARTUPINFO_PRESENT | CREATE_UNICODE_ENVIRONMENT` + Job Object with `JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE`.
  - **POSIX**: `openpty()` + `FD_CLOEXEC`, pre-building `argv`/`envp` before `fork()`, closing file descriptors `>= 3` in the child via `SYS_close_range`, non-blocking master (`O_NONBLOCK`) read with `poll()`, orderly shutdown with `SIGHUP`, `350 ms` drain window, and `SIGKILL` if it does not exit.
  - Unread output in `BufferSalidaTerminal`: a ring capped at `1 MiB` where each new block overwrites the oldest bytes without shifting the rest; the cut moves back over the UTF-8 continuation bytes that precede it.
- **`TerminalEmulator`**: 10-state machine (`Texto`, `Escape`, `EscapeIntermedio`, `Csi`, `Osc`, `OscEscape`, `Dcs`, `DcsEscape`, `Apc`, `ApcEscape`), `2000`-line scrollback, full SGR attributes (256-color palette and 24-bit RGB `38;2`/`48;2`), alternate screen, DEC 1006 (SGR mouse), DEC 2026 (synchronized output), and Unicode column widths (`TerminalUnicode`).

---

## 6. Desktop / Android Export Pipeline and Toolchains (`Exportador/`, `Toolchains/`)

Location: `src/Exportador/`, `src/Toolchains/`.

```mermaid
flowchart TD
    EXP["GameExporter::exportar(Config)<br/>EstadoExportacion: Configuracion -> Exportando -> Resultado<br/>Dedicated log: logs/Exportacion_&lt;UTC&gt;.log"]
    PLAT{"Platform?"}

    subgraph DESK ["Desktop (Linux / Windows MinGW or MSVC)"]
        D1["1. DescubrimientoScripts::descubrirEnProyecto()<br/>scans binaries for magic 'FSS1' + Scripts/"]
        D2["2. generarProyectoCMake(CacheExportacion/...)<br/>BUILD_RUNTIME=ON, ENABLE_ASAN=OFF, entry main_juego.cpp<br/>+ MODULE targets funshi_script_* + toolchain-mingw.cmake if cross-compiling"]
        D3["3. compilarEngineRuntime() -> funshi_engine (Ninja + ccache if available)<br/>4. compilarJuego() -> executable + funshi_scripts_export"]
        D4["5. copiarAssetsYDependencias():<br/>ExportarEscenas -> scenes/ · Data/{InputActions,Rendimiento}.json<br/>Windows: PE32/PE32+ transitive closure (ImportacionesPE::leer)<br/>Linux: runtime .so in lib/ · kotlin-stdlib / CEF if used"]
        D5["6. empaquetarDistribucion():<br/>strip (Linux) · scripts_bin/cpp/ + scripts_bin/manifiesto.json<br/>IconoYFirmaExportacion (.ico/.rc, .desktop, Authenticode/GPG) · JuegoExportado.json"]
    end

    subgraph AND ["Android (ExportadorAndroid)"]
        A1["1. detectarEntorno(): Android SDK, latest NDK, Gradle, JDK 17/21"]
        A2["2. generarProyectoGradle(): Gradle 8.5.2 + Kotlin 1.9.24 + GameActivity 3.0.5<br/>CMakeLists.txt (FUNSHI_GLES3=ON, BUILD_RUNTIME=ON, c++_shared)<br/>libfunshi_game.so + libfunshi_script_&lt;stem&gt;.so"]
        A3["3. Package assets/Data/ + funshi_manifest.txt + funshi_build_id.txt (FNV-1a 64)<br/>Copy .java/.kt scripts to src/main/java/ (ART/DEX)"]
        A4["4. Run Gradle (assembleDebug / assembleRelease / bundleRelease)<br/>+ optional deployment via GestorToolchains::desplegarApkEnDispositivo()"]
    end

    EXP --> PLAT
    PLAT -->|"Linux / Windows"| D1 --> D2 --> D3 --> D4 --> D5
    PLAT -->|"Android"| A1 --> A2 --> A3 --> A4
```

- **Export log**: `GameExporter::rutaLogExportacion()` creates `logs/Exportacion_<UTC>.log` with the `%Y%m%d_%H%M%S` timestamp in UTC and appends `_2`, `_3`… if the name already exists.
- **Build directory**: `GameExporter::directorioBuildTemporal()` reserves `<temp>/funshi_export_<UTC>_<n>` with `std::filesystem::create_directory`, which is atomic: each export gets its own disposable directory (up to 1000 attempts for `n`). C++ script compilation likewise uses its own `tmp_<id>` per compilation (`CacheArtefactosCpp::siguienteIdTemporal()`).
- **CEF runtime**: with `FUNSHI_CEF`, `copiarRuntimeCef()` copies from the editor executable's folder `libcef.so`/`libcef.dll`, `chrome_elf.dll`, the EGL/GLES/SwiftShader libraries present, `icudtl.dat`, `v8_context_snapshot.bin`, `snapshot_blob.bin`, `resources.pak`, `chrome_100_percent.pak`, `chrome_200_percent.pak`, and `locales/` to the game's output, next to the exported executable.
- **`GestorToolchains`** (`src/Toolchains/`): manages `<FunshiEngine-DATA>/Toolchains/` for `AndroidExport`, `EscritorioNativo`, `ScriptingJava`, `ScriptingKotlin`, `ScriptingRust`, `AndroidEmulator`, and `Scrcpy`. Allows concurrent installations in independent `SlotTarea` slots while serializing only shared directories (`mutexJdk_`, `mutexAndroidSdk_`), checks free disk space before installing, and integrates `adb`, `emulator` (`FunshiPhone_API34`), and `scrcpy`.

---

## 7. Diagnostics System (`Diagnosticos/`)

Location: `src/Diagnosticos/{RegistroDiagnosticos,EscritorDiagnosticos}.{h,cpp}`.

```mermaid
flowchart LR
    PUB["Publishers (SceneSerializer, Model, Script,<br/>GestorMods, MotorHilos, main terminate)"]
    REG["RegistroDiagnosticos (mutex_ + atomic revision_)<br/>registrar() · registrarUnaVez(clave, 3s)<br/>Bounded in-memory buffer (max 2000 events)"]
    JSONL["JSON Lines Persistence (.jsonl)<br/>Global: logs/FunshiEngineGL_diagnosticos.jsonl<br/>Project: Proyects/&lt;P&gt;/Memory/Diagnosticos/diagnosticos.jsonl"]
    CONS["Consumers without unnecessary locking:<br/>StatusBarInterface / TerminalInterface / Control (console)<br/>poll revision() before rebuilding"]

    PUB --> REG --> JSONL
    REG --> CONS
```

- Each JSONL line records `{"timestamp","level","module","message","project","exception","stack"}` using `nlohmann::json::error_handler_t::replace`.
- `registrarExcepcionDiagnostica()` captures the type and stack trace of `RuntimeException` when applicable; switching projects via `usarProyecto(nombre)` switches files and reloads up to the last `2000` valid lines while tolerating truncated lines.
- Lines are written with `EscritorDiagnosticos` under the mutex and reach the disk before `registrar()` returns. On POSIX the file stays open between events (`O_APPEND`) and is reopened if the path no longer names the same file; `limpiarTodo()` and `insertarAntes()` rewrite it truncated and `cambiarArchivo()` releases it. On Windows it is opened and closed on every event.
