# Persistencia, Herramientas, Control, Inspección y Exportación — FunshiEngineOpenGL

**Español** · [English](PersistenciaHerramientasYExportacion.en.md) · [Português](PersistenciaHerramientasYExportacion.pt.md) · [Русский](PersistenciaHerramientasYExportacion.ru.md) · [Deutsch](PersistenciaHerramientasYExportacion.de.md) · [日本語](PersistenciaHerramientasYExportacion.ja.md)

Documentación técnica paso a paso de la gestión de assets, sistema de archivos y procesos, configuración y proyectos, integración Git, canal UDP de control del editor, API headless de inspección, terminal PTY, pipeline de exportación Desktop/Android, gestor de toolchains y diagnósticos.

---

## 1. Gestión de Assets (`Assets/`)

Ubicación: `src/Assets/{AssetPath.h,AssetException.h}`, `Assets/Mallas/`, `Assets/Imagenes/`, `Assets/Tiles/`, `Assets/Tipos/`.

Convenciones de relaciones: `<|--` herencia, `<|..` implementación de interfaz, `*--` composición (propiedad), `o--` agregación, `-->` asociación/uso, `..>` dependencia (uso sin propiedad).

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

- **`AssetPath::normalize()`**: unifica separadores en `/` y conserva los prefijos UNC y de unidad (`C:/`).
- **`AssetManager`** (Flyweight): caché `meshes_` por ruta normalizada y caché negativa `fallos_`.
- **`AssimpMeshLoader`**: `Triangulate | JoinIdenticalVertices | GenSmoothNormals | GenUVCoords | CalcTangentSpace | LimitBoneWeights` (hasta `kMaxHuesos` = 100 huesos y `kMaxInfluenciasVertice` = 4 pesos por vértice), `PreTransformVertices` cuando la malla no tiene huesos y aviso cuando más del 50 % de las caras están invertidas.
- **`TextureManager`** (Flyweight): caché `textures_` y contador monótono `version_`.
- **`StbImageLoader`**: `stbi_load` en RGBA con volteo vertical seguro entre hilos; `dimensiones()` usa `stbi_info` sin decodificar.

| Clase o función | Función |
|---|---|
| `LienzoSprite` | Lienzo del editor de pixel art: máximo 2048 px por lado, 50 niveles de deshacer, exportación PNG con miniz |
| `Tileset` | Tileset en JSON de Tiled: IDs base 1, `uvDeTile` con margen de medio téxel y colisiones por tile |
| `TiposArchivo::clasificar()` | Clasifica un archivo por extensión y, en JSON de hasta 4 MB, por contenido en uno de los 15 `TipoArchivo` |

---

## 2. Sistema de Archivos, Watchers, Drop, Portapapeles y Procesos (`FileManager/`, `GestorDeArchivos/`)

Ubicación: `src/FileManager/`, `src/GestorDeArchivos/`.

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

- **`GestorDeArchivos`**: árbol `ArbolEnlazado<File*>` (`File` / `Carpeta`), CRUD y `mover()` con protección contra sobrescritura y ciclos.
- **`FileSystemWatcher`**: en Linux, `inotify_init1(IN_NONBLOCK | IN_CLOEXEC)` con un watch por carpeta, vaciado una vez por cuadro desde el hilo de la GUI. En plataformas sin inotify, `huboCambiosYConsumir()` compara cada 3000 ms (`INTERVALO_POLLING_DEFECTO`) el `std::filesystem::last_write_time` de la raíz con `ultimoMtimeRaiz_`; la resolución de esa marca depende de la biblioteca estándar (con el CRT de MinGW proviene de `stat` y tiene resolución de 1 s), de modo que varios cambios dentro del mismo segundo producen una sola detección. Con `vigilarContenido` en `false` la máscara deja fuera `IN_MODIFY`: así lo crea `FileManager` para el explorador, que solo muestra rutas; los vigilantes de `Memory` y de los binarios de la escena conservan el aviso por escrituras.
- **`FileSelection`**: estado compartido entre el árbol y la cuadrícula del explorador; `contadorCambios` sube con cada operación de archivos del editor, y `TreeFilesInterface` reconstruye el árbol cuando difiere de `ultimoContadorVisto`.
- **Caché de `ContentFolderInterface`**: guarda el listado de la carpeta visible por ruta y `mtime` (`cacheCarpeta`, `cacheMtime`); `invalidarCache()` la vacía en el mismo cuadro de cada borrado, pegado, importación, arrastre o cambio de carpeta, sin esperar a que cambie el `mtime` del directorio.
- **Drop (`ReceptorDropGlfw`)**: el callback de GLFW encola las rutas en una cola con mutex y la vista las drena (`drenar()`) durante su cuadro de GUI.
- **Portapapeles (`PortapapelesSistema`)**: `PortapapelesParsers` traduce `text/uri-list` (Linux) y `CF_HDROP` UTF-16 a UTF-8 (Windows).
- `GUIManager` posee `ReceptorDropGlfw` y `PortapapelesSistema` y los inyecta en `FileManager` (`setReceptorDrop`, `setPortapapeles`), que solo guarda punteros.

| Componente | Función |
|---|---|
| `Proceso::ejecutar` / `ejecutarConBloque` (`FileManager/Procesos/`) | Lanza procesos sin shell. Windows: `CreateProcessW` con `CREATE_NO_WINDOW`; la función interna `lanzar()`, que recibe el bloque de entorno UTF-16, añade `CREATE_UNICODE_ENVIRONMENT` cuando hay bloque. POSIX: `argv`/`envp` preparados antes de `fork`, `dup2`, `execvp` y `waitpid` |
| `Binario` (`GestorDeArchivos/`) | Envoltorio no copiable de `ofstream`/`ifstream` binarios o de un flujo externo ya abierto |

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
    P5["5. Respaldo: &lt;exeDir&gt;/FunshiEngine-DATA si es escribible, o &lt;directorioDatosPorUsuario()&gt;/FunshiEngine-DATA<br/>(Win: %APPDATA%/FunshiEngineGL · Linux: $XDG_DATA_HOME/FunshiEngineGL o ~/.local/share/FunshiEngineGL)"]

    P1 -->|"Sí"| USE1["Usar variable"]
    P1 -->|"No"| P2
    P2 -->|"Sí"| USE2["FUNSHI_HOME/FunshiEngine-DATA"]
    P2 -->|"No"| P3
    P3 -->|"Sí"| USE3["&lt;exeDir&gt;/FunshiEngine-DATA"]
    P3 -->|"No"| P4 --> P5
```

- **Nombres reservados en la raíz de datos**: `ProjectPaths::esNombreValido()` rechaza los nombres que `esReservado()` (`ProjectPaths.cpp`) declara reservados: `Proyects`, `Configuraciones`, `Exportaciones`, `Binarios`, `Memory`, `Interfaces`, `Sonidos`, `Configuracion.json`, `imgui.ini`, `logs`, `Mods`, `cache`, `Toolchains` y los nombres que empiezan por `src`. `ProjectManager::migrarProyectosAntiguosEn()` solo mueve a `Proyects/` las carpetas de la raíz con nombre válido, de modo que las carpetas del motor permanecen en la raíz.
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
    GP->>CFG: EditorConfig::fijarRaizAssets(src#lt;Proyecto#gt;/)
    GP->>GS: limpiar TagRegistry, PrefabLibrary y caché de AudioEngine, configurar GUI y escena
    GP->>LAY: guardar imgui.ini saliente y encolar carga diferida del nuevo Memory/imgui.ini
    GP->>CFG: cargarProyecto() + cargarIndiceEscenas(Memory/Escenas.json)
    GP->>GS: restaurarEstadosVentanas() -> enfocarVistaEscenaAlEntrar() -> cargarEscenaActual()
    GP->>VIG: vigilar Memory/ (debounce 0.15s, un cambio en disco durante Play se aplica en Stop)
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
    PTE->>REG: escritura atómica (.tmp -> chmod 0600 -> rename) con port, token, pid, version
    CLI->>REG: lee host, port, token y verifica pid

    loop Cada cuadro del editor
        ED->>PTE: alComenzarCuadro() -> drena hasta 64 datagramas (<= 60 KiB JSON)
        CLI->>PTE: {"version":1,"token":"...","id":"7","cmd":"step","args":{"frames":30}}
        Note over PTE: Verifica token en tiempo constante (tokensIguales),<br/>sin token válido descarta en silencio
        PTE->>ACC: ejecutar(pedido)
        alt Comando inmediato (status, stats, play, debug, pause, resume, stop, reset, keys, mouse, console)
            ACC-->>PTE: Listo / Error
            PTE-->>CLI: {"version":1,"id":"7","ok":true,"result":{...}}
        else Comando diferido (step o screenshot)
            PTE->>PTE: encola avance_ o capturas_ (otros comandos salvo status/stats/console -> busy)
        end
        ED->>PTE: alTerminarCuadro(leerVentana) (antes de SwapBuffers)
        Note over PTE: screenshot: glReadPixels RGBA8 -> PNG vertical flip vía miniz -> responde<br/>step: al completar frames o simulation_stopped -> responde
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
- **`CatalogoPropiedades`**: registra 31 tipos de componentes en 5 familias (`Escena`, `Fisica`, `Render`, `Interfaz`, `Efectos`), accediendo siempre por los getters/setters públicos de cada componente.

### 5.2 Terminal Integrada (`Terminal/`)

Ubicación: `src/Terminal/{BufferSalidaTerminal.*,TerminalSession.*,TerminalEmulator.*,TerminalUnicode.h}`.

- **`TerminalSession`**:
  - **Windows**: `CreatePseudoConsole` (ConPTY) + `CreateProcessW` con `EXTENDED_STARTUPINFO_PRESENT | CREATE_UNICODE_ENVIRONMENT` + Job Object con `JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE`.
  - **POSIX**: `openpty()` + `FD_CLOEXEC`, preconstrucción de `argv`/`envp` antes de `fork()`, cierre de descriptores `>= 3` en el hijo vía `SYS_close_range`, maestro `O_NONBLOCK` leído con `poll()`, apagado ordenado con `SIGHUP`, ventana de drenado de `350 ms` y `SIGKILL` si no termina.
  - Salida sin leer en `BufferSalidaTerminal`: un anillo acotado a `1 MiB` donde cada bloque nuevo pisa los bytes más viejos sin desplazar el resto; el corte retrocede sobre los bytes de continuación UTF-8 que lo preceden.
- **`TerminalEmulator`**: máquina de 10 estados (`Texto`, `Escape`, `EscapeIntermedio`, `Csi`, `Osc`, `OscEscape`, `Dcs`, `DcsEscape`, `Apc`, `ApcEscape`), historial de `2000` líneas, atributos SGR completos (paleta 256 y RGB 24-bit `38;2`/`48;2`), pantalla alternativa, DEC 1006 (ratón SGR), DEC 2026 (salida sincronizada) y ancho de columnas Unicode (`TerminalUnicode`).

---

## 6. Pipeline de Exportación Desktop / Android y Toolchains (`Exportador/`, `Toolchains/`)

Ubicación: `src/Exportador/`, `src/Toolchains/`.

```mermaid
flowchart TD
    EXP["GameExporter::exportar(Config)<br/>EstadoExportacion: Configuracion -> Exportando -> Resultado<br/>Log dedicado: logs/Exportacion_&lt;UTC&gt;.log"]
    PLAT{"¿Plataforma?"}

    subgraph DESK ["Desktop (Linux / Windows MinGW o MSVC)"]
        D1["1. DescubrimientoScripts::descubrirEnProyecto()<br/>escanea binarios buscando magic 'FSS1' + Scripts/"]
        D2["2. generarProyectoCMake(CacheExportacion/...)<br/>BUILD_RUNTIME=ON, ENABLE_ASAN=OFF, entrada main_juego.cpp<br/>+ targets MODULE funshi_script_* + toolchain-mingw.cmake si cross-compile"]
        D3["3. compilarEngineRuntime() -> funshi_engine (Ninja + ccache si disponibles)<br/>4. compilarJuego() -> ejecutable + funshi_scripts_export"]
        D4["5. copiarAssetsYDependencias():<br/>ExportarEscenas -> scenes/ · Data/{InputActions,Rendimiento}.json<br/>Windows: cierre transitivo PE32/PE32+ (ImportacionesPE::leer)<br/>Linux: .so runtime en lib/ · kotlin-stdlib / CEF si usados"]
        D5["6. empaquetarDistribucion():<br/>strip (Linux) · scripts_bin/cpp/ + scripts_bin/manifiesto.json<br/>IconoYFirmaExportacion (.ico/.rc, .desktop, Authenticode/GPG) · JuegoExportado.json"]
    end

    subgraph AND ["Android (ExportadorAndroid)"]
        A1["1. detectarEntorno(): Android SDK, NDK más reciente, Gradle, JDK 17/21"]
        A2["2. generarProyectoGradle(): Gradle 8.5.2 + Kotlin 1.9.24 + GameActivity 3.0.5<br/>CMakeLists.txt (FUNSHI_GLES3=ON, BUILD_RUNTIME=ON, c++_shared)<br/>libfunshi_game.so + libfunshi_script_&lt;stem&gt;.so"]
        A3["3. Empaquetar assets/Data/ + funshi_manifest.txt + funshi_build_id.txt (FNV-1a 64)<br/>Copiar scripts .java/.kt a src/main/java/ (ART/DEX)"]
        A4["4. Ejecutar Gradle (assembleDebug / assembleRelease / bundleRelease)<br/>+ despliegue opcional vía GestorToolchains::desplegarApkEnDispositivo()"]
    end

    EXP --> PLAT
    PLAT -->|"Linux / Windows"| D1 --> D2 --> D3 --> D4 --> D5
    PLAT -->|"Android"| A1 --> A2 --> A3 --> A4
```

- **Log de exportación**: `GameExporter::rutaLogExportacion()` crea `logs/Exportacion_<UTC>.log` con la marca `%Y%m%d_%H%M%S` en UTC y añade `_2`, `_3`… si el nombre ya existe.
- **Directorio de compilación**: `GameExporter::directorioBuildTemporal()` reserva `<temp>/funshi_export_<UTC>_<n>` con `std::filesystem::create_directory`, que es atómico: cada exportación obtiene un directorio propio y desechable (hasta 1000 intentos de `n`). La compilación de scripts C++ usa del mismo modo un `tmp_<id>` propio por compilación (`CacheArtefactosCpp::siguienteIdTemporal()`).
- **Runtime de CEF**: con `FUNSHI_CEF`, `copiarRuntimeCef()` copia desde la carpeta del ejecutable del editor `libcef.so`/`libcef.dll`, `chrome_elf.dll`, las bibliotecas de EGL/GLES/SwiftShader presentes, `icudtl.dat`, `v8_context_snapshot.bin`, `snapshot_blob.bin`, `resources.pak`, `chrome_100_percent.pak`, `chrome_200_percent.pak` y `locales/` a la salida del juego, junto al ejecutable exportado.
- **`GestorToolchains`** (`src/Toolchains/`): gestiona `<FunshiEngine-DATA>/Toolchains/` para `AndroidExport`, `EscritorioNativo`, `ScriptingJava`, `ScriptingKotlin`, `ScriptingRust`, `AndroidEmulator` y `Scrcpy`. Permite instalaciones concurrentes en `SlotTarea` independientes serializando únicamente directorios compartidos (`mutexJdk_`, `mutexAndroidSdk_`), verifica espacio libre en disco antes de instalar e integra `adb`, `emulator` (`FunshiPhone_API34`) y `scrcpy`.

---

## 7. Sistema de Diagnósticos (`Diagnosticos/`)

Ubicación: `src/Diagnosticos/{RegistroDiagnosticos,EscritorDiagnosticos}.{h,cpp}`.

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
- Las líneas se escriben con `EscritorDiagnosticos` bajo el mutex y llegan al disco antes de que `registrar()` vuelva. En POSIX el archivo queda abierto entre eventos (`O_APPEND`) y se reabre si la ruta ya no nombra el mismo archivo; `limpiarTodo()` e `insertarAntes()` lo reescriben truncado y `cambiarArchivo()` lo suelta. En Windows se abre y cierra en cada evento.
