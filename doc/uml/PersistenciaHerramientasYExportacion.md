# Persistencia, Herramientas, Control, Inspección y Exportación — FunshiEngineOpenGL

**Español** · [English](PersistenciaHerramientasYExportacion.en.md) · [Português](PersistenciaHerramientasYExportacion.pt.md) · [Русский](PersistenciaHerramientasYExportacion.ru.md) · [Deutsch](PersistenciaHerramientasYExportacion.de.md) · [日本語](PersistenciaHerramientasYExportacion.ja.md)

Documentación técnica paso a paso de la gestión de assets, sistema de archivos y procesos, configuración y proyectos, integración Git, canal UDP de control del editor, API headless de inspección, terminal PTY, pipeline de exportación Desktop/Android, gestor de toolchains y diagnósticos.

---

## 1. Gestión de Assets (`Assets/`)

Ubicación: `src/Assets/{AssetPath.h,AssetException.h}`, `Assets/Mallas/`, `Assets/Imagenes/`, `Assets/Tiles/`, `Assets/Tipos/`.

```mermaid
graph LR
    PATH["AssetPath::normalize()<br/>unifica / preservando UNC y C:/"]
    AM["AssetManager (Flyweight)<br/>meshes_ + cache negativa fallos_"]
    ASS["AssimpMeshLoader (IMeshLoader)<br/>Triangulate | JoinIdentical | GenSmoothNormals<br/>CalcTangentSpace | LimitBoneWeights (100 huesos, 4 pesos)<br/>PreTransformVertices si sin huesos · aviso caras invertidas >50%"]
    TM["TextureManager (Flyweight)<br/>textures_ + version_ monotona"]
    STB["StbImageLoader (ITextureLoader)<br/>stbi_load RGBA + voltearVertical thread-safe<br/>dimensiones() via stbi_info sin decodificar"]
    SPR["LienzoSprite (editor pixel art)<br/>max 2048px · 50 undo · PNG via miniz"]
    TIL["Tileset (JSON Tiled)<br/>IDs base 1 · uvDeTile con half-texel inset · colisiones"]
    TIP["TiposArchivo::clasificar()<br/>inspecciona extension y JSON (<=4MB) -> 15 TipoArchivo"]

    PATH --> AM --> ASS
    PATH --> TM --> STB
```

---

## 2. Sistema de Archivos, Watchers, Drop, Portapapeles y Procesos (`FileManager/`, `GestorDeArchivos/`)

Ubicación: `src/FileManager/`, `src/GestorDeArchivos/`.

```mermaid
graph TD
    FM["FileManager (Fachada)"] --> GA["GestorDeArchivos<br/>ArbolEnlazado~File*~ (File / Carpeta)<br/>CRUD + mover() anti-sobrescritura y anti-ciclo"]
    FM --> FSW["FileSystemWatcher<br/>Linux: inotify_init1(NONBLOCK|CLOEXEC) recursivo<br/>Otros SO: polling mtime cada 3000 ms"]
    FM --> SEL["FileSelection (estado compartido entre Tree y Grid)"]
    FM --> DROP["IServicioDrop -> ReceptorDropGlfw<br/>cola mutex llenada en callback GLFW, drenada en frame GUI"]
    FM --> CLIP["IServicioPortapapeles -> PortapapelesSistema<br/>PortapapelesParsers: text/uri-list (Linux) y CF_HDROP UTF-16->UTF-8 (Windows)"]
    PROC["Proceso::ejecutar / ejecutarConBloque (sin shell)<br/>Windows: CreateProcessW (CREATE_NO_WINDOW + bloque UTF-16)<br/>POSIX: argv/envp pre-fork + dup2 + execvp + waitpid"]
    BIN["Binario (wrapper no copiable de ofstream/ifstream binarios)"]
```

---

## 3. Configuración, Ciclo de Vida de Proyectos y Git (`Configuracion/`, `Proyectos/`, `ControlVersiones/`)

Ubicación: `src/Configuracion/`, `src/Proyectos/`, `src/ControlVersiones/`.

### 3.1 Resolución de Raíz de Datos (`ProjectPaths::directorioBase()`) y Persistencia Atómica (`ConfigPersistence`)

```mermaid
flowchart TD
    P1{"1. FUNSHI_DATA_DIR / FUNSHI_PROJECTS_DATA_DIR?"}
    P2{"2. FUNSHI_HOME definido?"}
    P3{"3. Existe .funshi-portable junto al ejecutable<br/>y supera prueba de escritura (.funshi_prueba_escritura)?"}
    P4["4. &lt;directorioFunshiHome()&gt;/FunshiEngine-DATA<br/>(Win: %LOCALAPPDATA%/FunshiEngine · Linux: $XDG_DATA_HOME o ~/.local/share/FunshiEngine)"]
    P5["5. Respaldo: &lt;exeDir&gt;/FunshiEngine-DATA o datos de usuario legacy"]

    P1 -->|Si| USE1["Usar variable"]
    P1 -->|No| P2
    P2 -->|Si| USE2["FUNSHI_HOME/FunshiEngine-DATA"]
    P2 -->|No| P3
    P3 -->|Si| USE3["&lt;exeDir&gt;/FunshiEngine-DATA"]
    P3 -->|No| P4 --> P5
```

- **Escritura atómica (`ConfigPersistence::escribirJson`)**: escribe JSON formateado en `<ruta>.tmp.<pid>.<seq>`, hace `flush()`, comprueba `out.good()` y reemplaza mediante `std::filesystem::rename` (preservando claves desconocidas).
- **Fusión 3-vías (`guardarProyectoFusionado` / `EditorConfig::recargarProyectoExterno`)**: compara estado local en memoria contra la instantánea `baseProyectoDisco_` y contra el archivo en disco, campo por campo y clave por clave en mapas (`escenas`, `estadoVentanas`, `mods`), conservando ediciones externas (p. ej. CLI) que el editor no modificó.
- **Guardado diferido (`EditorConfig`)**: `solicitarGuardadoGeneral()` acumula cambios en vivo y `volcarGuardadoGeneral()` escribe como máximo una vez cada `250 ms`.
- **Rendimiento (`ConfigRendimiento`)**: `Memory/Rendimiento.json` (`kVersion = 1`) con perfiles (`Bajo`, `Medio`, `Alto`, `Personalizado`) y bloques `Dibujado`, `Calidad`, `Sombras` y `Fisica` (incluyendo matriz de 32 capas `noChocan`).

### 3.2 Ciclo de Vida de Proyecto (`GestorDeProyectos`) y Control de Versiones (`ControlVersiones/`)

```mermaid
sequenceDiagram
    participant MENU as "MenuGUI / Arranque"
    participant GP as "GestorDeProyectos"
    participant CFG as "EditorConfig + ProjectManager"
    participant LAY as "LayoutInterfazProyecto"
    participant VIG as "VigilanteArchivosMemory"
    participant GS as "GameScene + GUIManager"

    MENU->>GP: sincronizarProyectoDesdeMenu() / prepararProyectoAlArrancar()
    GP->>GP: guardarEstadoActivo() del proyecto saliente (si existe)
    GP->>CFG: RegistroProyectos::marcarAcceso() + RegistroDiagnosticos::usarProyecto()
    GP->>CFG: EditorConfig::fijarRaizAssets(src&lt;Proyecto&gt;/)
    GP->>GS: limpiar TagRegistry, PrefabLibrary y cache AudioEngine; configurar GUI y escena
    GP->>LAY: guardar imgui.ini saliente y encolar carga diferida del nuevo Memory/imgui.ini
    GP->>CFG: cargarProyecto() + cargarIndiceEscenas(Memory/Escenas.json)
    GP->>GS: restaurarEstadosVentanas() -> enfocarVistaEscenaAlEntrar() -> cargarEscenaActual()
    GP->>VIG: vigilar Memory/ (debounce 0.15s; si cambia disco durante Play se difiere hasta Stop)
```

- **Archivo `.fnep` (`ArchivoProyecto`) y `RegistroProyectos`**: cada proyecto contiene `<Proyecto>.fnep` (`formato: "fnep"`, versión 1) y se indexa en `<Proyects>/proyectos.json`. `ImportarProyecto::importarEn()` copia primero en carpeta oculta `.importando-<Nombre>`, renombra `src<Origen>` y `.fnep`, y mueve atómicamente al destino final.
- **Git (`GitProyecto` + `ServicioGit`)**: invoca `git` y `gh` vía `Proceso::ejecutar` con `GIT_TERMINAL_PROMPT=0` y `GH_PROMPT_DISABLED=1` (nunca bloquea ni almacena credenciales; rechaza URLs con credenciales embebidas). `ServicioGit` ejecuta operaciones en un hilo de fondo único con refresco automático de `InfoGit`.

---

## 4. Canal de Control UDP del Editor (`Control/`)

Ubicación: `src/Control/{ProtocoloControl,PuenteControlEditor,AccionesControlEditor,EstadisticasControl}.{h,cpp}`.

```mermaid
sequenceDiagram
    participant CLI as "Herramienta Externa (FunshiCLI / Script)"
    participant REG as "FUNSHI_HOME/registry/engine-control.json (0600)"
    participant PTE as "PuenteControlEditor (127.0.0.1:puerto efimero)"
    participant ACC as "AccionesControlEditor"
    participant ED as "MainBucle / OrquestadorEstadoGUI / GameScene"

    ED->>PTE: abrir() -> bind UDP 127.0.0.1:0 + token aleatorio 128-bit
    PTE->>REG: escritura atomica (.tmp -> chmod 0600 -> rename) con port, token, pid, version
    CLI->>REG: lee host, port, token y verifica pid

    loop Cada cuadro del editor
        ED->>PTE: alComenzarCuadro() -> drena hasta 64 datagramas (<= 60 KiB JSON)
        CLI->>PTE: {"version":1,"token":"...","id":"7","cmd":"step","args":{"frames":30}}
        Note over PTE: Verifica token en tiempo constante (tokensIguales);<br/>sin token valido descarta en silencio
        PTE->>ACC: ejecutar(pedido)
        alt Comando inmediato (status, stats, play, debug, pause, resume, stop, reset, keys, mouse, console)
            ACC-->>PTE: Listo / Error
            PTE-->>CLI: {"version":1,"id":"7","ok":true,"result":{...}}
        else Comando diferido (step o screenshot)
            PTE->>PTE: encola avance_ o capturas_ (otros comandos salvo status/stats/console -> busy)
        end
        ED->>PTE: alTerminarCuadro(leerVentana) (antes de SwapBuffers)
        Note over PTE: screenshot: glReadPixels RGBA8 -> PNG vertical flip via miniz -> responde<br/>step: al completar frames o simulation_stopped -> responde
    end
```

- **Comandos soportados (`AccionesControlEditor`)**: `status`, `stats` (`EstadisticasControl::estadisticasJson`), `play`, `debug`, `pause`, `resume`, `stop`, `reset`, `step` (`1..10000` cuadros), `keys` (`hold`/`release`/`tap`/`releaseAll`), `mouse` (`dx`/`dy`/`x`/`y`/`widget`/`button`/`action`), `screenshot` (`path` absoluto), `console` (`limit 1..500`, `since: play|session|all`, `module`, `contains`).
- Desactivable con `FUNSHI_CONTROL_EDITOR=0`; nunca se abre en juegos exportados.

---

## 5. API Headless de Inspección (`Inspeccion/`) y Terminal Integrada (`Terminal/`)

### 5.1 `IApiEscena` (`Inspeccion/`)

Ubicación: `src/Inspeccion/{ApiEscena.h,InspeccionEscena.*,PropiedadesComponentes*,TextoValor.*}`.

- Contrato `versionApiEscena = 1` sin dependencias de GUI ni OpenGL.
- **Convención de raíz (`idObjeto == 0`)**: apunta a `SceneRegistry::getRoot()` y restringe lectura/edición únicamente a componentes con `descriptor->soloRaiz` (`PropiedadesEscena`).
- **Mutación segura**: `InspeccionEscena` valida existencia, nombre canónico en `CatalogoComponentes`, unicidad/prerrequisitos y `DefPropiedad::validar()` (`TextoValor` rechaza NaN/Inf) **antes** de despachar `CrearObjetoComando`, `EstablecerTagComando`, `AgregarComponenteComando`, `QuitarComponenteComando` o `AjustarVariableComando` en `GestorComandos`.
- **`CatalogoPropiedades`**: registra 28 tipos de componentes en 5 familias (`Escena`, `Fisica`, `Render`, `Interfaz`, `Efectos`), accediendo siempre por los getters/setters públicos de cada componente.

### 5.2 Terminal Integrada (`Terminal/`)

Ubicación: `src/Terminal/{TerminalSession.*,TerminalEmulator.*,TerminalUnicode.h}`.

- **`TerminalSession`**:
  - **Windows**: `CreatePseudoConsole` (ConPTY) + `CreateProcessW` con `EXTENDED_STARTUPINFO_PRESENT | CREATE_UNICODE_ENVIRONMENT` + Job Object con `JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE`.
  - **POSIX**: `openpty()` + `FD_CLOEXEC`, preconstrucción de `argv`/`envp` antes de `fork()`, cierre de descriptores `>= 3` en el hijo vía `SYS_close_range`, maestro `O_NONBLOCK` leído con `poll()`, apagado ordenado con `SIGHUP`, ventana de drenado de `350 ms` y `SIGKILL` si no termina.
  - Búfer de salida acotado a `1 MiB` alineado a límites de codepoint UTF-8.
- **`TerminalEmulator`**: máquina de 10 estados (`Texto`, `Escape`, `EscapeIntermedio`, `Csi`, `Osc`, `OscEscape`, `Dcs`, `DcsEscape`, `Apc`, `ApcEscape`), historial de `2000` líneas, atributos SGR completos (paleta 256 y RGB 24-bit `38;2`/`48;2`), pantalla alternativa, DEC 1006 (ratón SGR), DEC 2026 (salida sincronizada) y ancho de columnas Unicode (`TerminalUnicode`).

---

## 6. Pipeline de Exportación Desktop / Android y Toolchains (`Exportador/`, `Toolchains/`)

Ubicación: `src/Exportador/`, `src/Toolchains/`.

```mermaid
flowchart TD
    EXP["GameExporter::exportar(Config)<br/>EstadoExportacion: Configuracion -> Exportando -> Resultado<br/>Log dedicado: logs/Exportacion_UTC.log"]
    PLAT{"Plataforma?"}

    subgraph DESK ["Desktop (Linux / Windows MinGW o MSVC)"]
        D1["1. DescubrimientoScripts::descubrirEnProyecto()<br/>escanea binarios buscando magic 'FSS1' + Scripts/"]
        D2["2. generarProyectoCMake(CacheExportacion/...)<br/>BUILD_RUNTIME=ON, ENABLE_ASAN=OFF, entrada main_juego.cpp<br/>+ targets MODULE funshi_script_* + toolchain-mingw.cmake si cross-compile"]
        D3["3. compilarEngineRuntime() -> funshi_engine (Ninja + ccache si disponibles)<br/>4. compilarJuego() -> ejecutable + funshi_scripts_export"]
        D4["5. copiarAssetsYDependencias():<br/>ExportarEscenas -> scenes/ · Data/{InputActions,Rendimiento}.json<br/>Windows: cierre transitivo PE32/PE32+ (ImportacionesPE::leer)<br/>Linux: .so runtime en lib/ · kotlin-stdlib / CEF si usados"]
        D5["6. empaquetarDistribucion():<br/>strip (Linux) · scripts_bin/cpp/ + scripts_bin/manifiesto.json<br/>IconoYFirmaExportacion (.ico/.rc, .desktop, Authenticode/GPG) · JuegoExportado.json"]
    end

    subgraph AND ["Android (ExportadorAndroid)"]
        A1["1. detectarEntorno(): Android SDK, NDK mas reciente, Gradle, JDK 17/21"]
        A2["2. generarProyectoGradle(): Gradle 8.5.2 + Kotlin 1.9.24 + GameActivity 3.0.5<br/>CMakeLists.txt (FUNSHI_GLES3=ON, BUILD_RUNTIME=ON, c++_shared)<br/>libfunshi_game.so + libfunshi_script_&lt;stem&gt;.so"]
        A3["3. Empaquetar assets/Data/ + funshi_manifest.txt + funshi_build_id.txt (FNV1a64)<br/>Copiar scripts .java/.kt a src/main/java/ (ART/DEX)"]
        A4["4. Ejecutar Gradle (assembleDebug / assembleRelease / bundleRelease)<br/>+ despliegue opcional via GestorToolchains::desplegarApkEnDispositivo()"]
    end

    EXP --> PLAT
    PLAT -->|Linux / Windows| D1 --> D2 --> D3 --> D4 --> D5
    PLAT -->|Android| A1 --> A2 --> A3 --> A4
```

- **`GestorToolchains`** (`src/Toolchains/`): gestiona `<FunshiEngine-DATA>/Toolchains/` para `AndroidExport`, `EscritorioNativo`, `ScriptingJava`, `ScriptingKotlin`, `ScriptingRust`, `AndroidEmulator` y `Scrcpy`. Permite instalaciones concurrentes en `SlotTarea` independientes serializando únicamente directorios compartidos (`mutexJdk_`, `mutexAndroidSdk_`), verifica espacio libre en disco antes de instalar e integra `adb`, `emulator` (`FunshiPhone_API34`) y `scrcpy`.

---

## 7. Sistema de Diagnósticos (`Diagnosticos/`)

Ubicación: `src/Diagnosticos/RegistroDiagnosticos.{h,cpp}`.

```mermaid
flowchart LR
    PUB["Publicadores (SceneSerializer, Model, Script,<br/>GestorMods, MotorHilos, main terminate)"]
    REG["RegistroDiagnosticos (mutex_ + atomic revision_)<br/>registrar() · registrarUnaVez(clave, 3s)<br/>Buffer acotado en memoria (max 2000 eventos)"]
    JSONL["Persistencia JSON Lines (.jsonl)<br/>Global: logs/FunshiEngineGL_diagnosticos.jsonl<br/>Proyecto: Proyects/&lt;P&gt;/Memory/Diagnosticos/diagnosticos.jsonl"]
    CONS["Consumidores sin bloqueo innecesario:<br/>StatusBarInterface / TerminalInterface / Control (console)<br/>consultan revision() antes de reconstruir"]

    PUB --> REG --> JSONL
    REG --> CONS
```

- Cada línea JSONL registra `{"timestamp","level","module","message","project","exception","stack"}` con `nlohmann::json::error_handler_t::replace`.
- `registrarExcepcionDiagnostica()` captura tipo y traza de `RuntimeException` cuando aplica; al cambiar de proyecto `usarProyecto(nombre)` cambia de archivo y recarga hasta las últimas `2000` líneas válidas tolerando líneas truncadas.
