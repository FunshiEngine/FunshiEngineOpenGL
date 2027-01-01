# Persistenz, Werkzeuge, Steuerung, Inspektion und Export — FunshiEngineOpenGL

[Español](PersistenciaHerramientasYExportacion.md) · [English](PersistenciaHerramientasYExportacion.en.md) · [Português](PersistenciaHerramientasYExportacion.pt.md) · [Русский](PersistenciaHerramientasYExportacion.ru.md) · **Deutsch** · [日本語](PersistenciaHerramientasYExportacion.ja.md)

Technische Schritt-für-Schritt-Dokumentation der Asset-Verwaltung, des Dateisystems und der Prozessausführung, der Konfiguration und Projekte, der Git-Integration, des UDP-Steuerungskanals des Editors, der Headless-Inspektions-API, des PTY-Terminals, der Desktop-/Android-Exportpipeline, der Toolchain-Verwaltung und der Diagnose.

---

## 1. Asset-Verwaltung (`Assets/`)

Speicherort: `src/Assets/{AssetPath.h,AssetException.h}`, `Assets/Mallas/`, `Assets/Imagenes/`, `Assets/Tiles/`, `Assets/Tipos/`.

Beziehungskonventionen: `<|--` Vererbung, `<|..` Schnittstellenimplementierung, `*--` Komposition (Eigentümerschaft), `o--` Aggregation, `-->` Assoziation/Nutzung, `..>` Abhängigkeit (Nutzung ohne Eigentümerschaft).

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

- **`AssetPath::normalize()`**: Vereinheitlicht Trennzeichen zu `/` und erhält UNC- und Laufwerkspräfixe (`C:/`).
- **`AssetManager`** (Flyweight): Cache `meshes_` nach normalisiertem Pfad und Negativ-Cache `fallos_`.
- **`AssimpMeshLoader`**: `Triangulate | JoinIdenticalVertices | GenSmoothNormals | GenUVCoords | CalcTangentSpace | LimitBoneWeights` (bis zu `kMaxHuesos` = 100 Knochen und `kMaxInfluenciasVertice` = 4 Gewichte pro Vertex), `PreTransformVertices`, wenn das Mesh keine Knochen hat, und eine Warnung, wenn mehr als 50 % der Flächen invertiert sind.
- **`TextureManager`** (Flyweight): Cache `textures_` und monotoner Zähler `version_`.
- **`StbImageLoader`**: `stbi_load` in RGBA mit thread-sicherem vertikalem Spiegeln; `dimensiones()` verwendet `stbi_info` ohne Dekodierung.

 Klasse oder Funktion | Funktion |
---|---|
 `LienzoSprite` | Zeichenfläche des Pixel-Art-Editors: maximal 2048 px pro Seite, 50 Undo-Stufen, PNG-Export mit miniz |
 `Tileset` | Tileset im Tiled-JSON-Format: 1-basierte IDs, `uvDeTile` mit Half-Texel-Inset und Kollisionen pro Tile |
 `TiposArchivo::clasificar()` | Klassifiziert eine Datei nach Dateiendung und, bei JSON bis 4 MB, nach Inhalt in einen der 15 `TipoArchivo` |

---

## 2. Dateisystem, Watcher, Drop, Zwischenablage und Prozesse (`FileManager/`, `GestorDeArchivos/`)

Speicherort: `src/FileManager/`, `src/GestorDeArchivos/`.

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

- **`GestorDeArchivos`**: Baum `ArbolEnlazado<File*>` (`File` / `Carpeta`), CRUD und `mover()` mit Schutz vor Überschreiben und Zyklen.
- **`FileSystemWatcher`**: Unter Linux `inotify_init1(IN_NONBLOCK | IN_CLOEXEC)` mit einem Watch pro Ordner, einmal pro Frame aus dem GUI-Thread geleert. Auf Plattformen ohne inotify vergleicht `huboCambiosYConsumir()` alle 3000 ms (`INTERVALO_POLLING_DEFECTO`) die `std::filesystem::last_write_time` der Wurzel mit `ultimoMtimeRaiz_`; die Auflösung dieses Zeitstempels hängt von der Standardbibliothek ab (mit der CRT von MinGW stammt er aus `stat` und hat eine Auflösung von 1 s), sodass mehrere Änderungen innerhalb derselben Sekunde eine einzige Erkennung ergeben. Mit `vigilarContenido` auf `false` lässt die Maske `IN_MODIFY` weg: So erzeugt ihn `FileManager` für den Explorer, der nur Pfade zeigt; die Watcher für `Memory` und die Binärdateien der Szene melden Schreibvorgänge weiterhin.
- **`FileSelection`**: Geteilter Zustand zwischen Baum und Raster des Explorers; `contadorCambios` steigt mit jeder Dateioperation des Editors, und `TreeFilesInterface` baut den Baum neu auf, wenn er von `ultimoContadorVisto` abweicht.
- **Cache von `ContentFolderInterface`**: Speichert die Auflistung des sichtbaren Ordners nach Pfad und `mtime` (`cacheCarpeta`, `cacheMtime`); `invalidarCache()` leert ihn im selben Frame bei jedem Löschen, Einfügen, Importieren, Ziehen oder Ordnerwechsel, ohne auf eine Änderung der `mtime` des Verzeichnisses zu warten.
- **Drop (`ReceptorDropGlfw`)**: Der GLFW-Callback reiht die Pfade in eine mutexgeschützte Queue ein, und die Ansicht leert sie (`drenar()`) während ihres GUI-Frames.
- **Zwischenablage (`PortapapelesSistema`)**: `PortapapelesParsers` übersetzt `text/uri-list` (Linux) und `CF_HDROP` UTF-16 nach UTF-8 (Windows).
- `GUIManager` besitzt `ReceptorDropGlfw` und `PortapapelesSistema` und injiziert sie in `FileManager` (`setReceptorDrop`, `setPortapapeles`), das nur Zeiger speichert.

 Komponente | Funktion |
---|---|
 `Proceso::ejecutar` / `ejecutarConBloque` (`FileManager/Procesos/`) | Startet Prozesse ohne Shell. Windows: `CreateProcessW` mit `CREATE_NO_WINDOW`; die interne Funktion `lanzar()`, die den UTF-16-Umgebungsblock erhält, fügt `CREATE_UNICODE_ENVIRONMENT` hinzu, wenn ein Block vorhanden ist. POSIX: `argv`/`envp` vor `fork` vorbereitet, `dup2`, `execvp` und `waitpid` |
 `Binario` (`GestorDeArchivos/`) | Nicht kopierbarer Wrapper um binäre `ofstream`/`ifstream` oder um einen bereits geöffneten externen Strom |

---

## 3. Konfiguration, Projektlebenszyklus und Git (`Configuracion/`, `Proyectos/`, `ControlVersiones/`)

Speicherort: `src/Configuracion/`, `src/Proyectos/`, `src/ControlVersiones/`.

### 3.1 Auflösung des Daten-Stammverzeichnisses (`ProjectPaths::directorioBase()`) und atomare Persistenz (`ConfigPersistence`)

```mermaid
flowchart TD
    P1{"1. FUNSHI_DATA_DIR / FUNSHI_PROJECTS_DATA_DIR?"}
    P2{"2. FUNSHI_HOME definiert?"}
    P3{"3. Existiert .funshi-portable neben der ausführbaren Datei<br/>und besteht den Schreibtest (.funshi_prueba_escritura)?"}
    P4["4. &lt;directorioFunshiHome()&gt;/FunshiEngine-DATA<br/>(Win: %LOCALAPPDATA%/FunshiEngine · Linux: $XDG_DATA_HOME oder ~/.local/share/FunshiEngine)"]
    P5["5. Rückfall: &lt;exeDir&gt;/FunshiEngine-DATA, falls beschreibbar, sonst &lt;directorioDatosPorUsuario()&gt;/FunshiEngine-DATA<br/>(Win: %APPDATA%/FunshiEngineGL · Linux: $XDG_DATA_HOME/FunshiEngineGL oder ~/.local/share/FunshiEngineGL)"]

    P1 -->|"Ja"| USE1["Variable verwenden"]
    P1 -->|"Nein"| P2
    P2 -->|"Ja"| USE2["FUNSHI_HOME/FunshiEngine-DATA"]
    P2 -->|"Nein"| P3
    P3 -->|"Ja"| USE3["&lt;exeDir&gt;/FunshiEngine-DATA"]
    P3 -->|"Nein"| P4 --> P5
```

- **Reservierte Namen in der Datenwurzel**: `ProjectPaths::esNombreValido()` weist die Namen zurück, die `esReservado()` (`ProjectPaths.cpp`) als reserviert deklariert: `Proyects`, `Configuraciones`, `Exportaciones`, `Binarios`, `Memory`, `Interfaces`, `Sonidos`, `Configuracion.json`, `imgui.ini`, `logs`, `Mods`, `cache`, `Toolchains` sowie Namen, die mit `src` beginnen. `ProjectManager::migrarProyectosAntiguosEn()` verschiebt nur Ordner der Wurzel mit gültigem Namen nach `Proyects/`, sodass die Ordner der Engine in der Wurzel bleiben.
- **Atomares Schreiben (`ConfigPersistence::escribirJson`)**: schreibt formatiertes JSON nach `<ruta>.tmp.<pid>.<seq>`, ruft `flush()` auf, prüft `out.good()` und ersetzt über `std::filesystem::rename` (unbekannte Schlüssel bleiben erhalten).
- **3-Wege-Merge (`guardarProyectoFusionado` / `EditorConfig::recargarProyectoExterno`)**: vergleicht den lokalen Zustand im Speicher mit der Momentaufnahme `baseProyectoDisco_` sowie der Datei auf dem Datenträger Feld für Feld und Schlüssel für Schlüssel in Maps (`escenas`, `estadoVentanas`, `mods`), sodass externe Änderungen (z. B. CLI), die der Editor nicht berührt hat, erhalten bleiben.
- **Verzögertes Speichern (`EditorConfig`)**: `solicitarGuardadoGeneral()` sammelt Live-Änderungen und `volcarGuardadoGeneral()` schreibt höchstens einmal alle `250 ms`.
- **Leistung (`ConfigRendimiento`)**: `Memory/Rendimiento.json` (`kVersion = 1`) mit Profilen (`Bajo`, `Medio`, `Alto`, `Personalizado`) und Blöcken `Dibujado`, `Calidad`, `Sombras` und `Fisica` (einschließlich 32-Ebenen-Matrix `noChocan`).

### 3.2 Projektlebenszyklus (`GestorDeProyectos`) und Versionskontrolle (`ControlVersiones/`)

```mermaid
sequenceDiagram
    participant MENU as "MenuGUI / Start"
    participant GP as "GestorDeProyectos"
    participant CFG as "EditorConfig + ProjectManager"
    participant LAY as "LayoutInterfazProyecto"
    participant VIG as "VigilanteArchivosMemory"
    participant GS as "GameScene + GUIManager"

    MENU->>GP: sincronizarProyectoDesdeMenu() / prepararProyectoAlArrancar()
    GP->>GP: guardarEstadoActivo() des ausgehenden Projekts (falls vorhanden)
    GP->>CFG: RegistroProyectos::marcarAcceso() + RegistroDiagnosticos::usarProyecto()
    GP->>CFG: EditorConfig::fijarRaizAssets(src#lt;Proyecto#gt;/)
    GP->>GS: TagRegistry, PrefabLibrary und AudioEngine-Cache leeren, GUI und Szene konfigurieren
    GP->>LAY: ausgehende imgui.ini speichern und verzögertes Laden der neuen Memory/imgui.ini einreihen
    GP->>CFG: cargarProyecto() + cargarIndiceEscenas(Memory/Escenas.json)
    GP->>GS: restaurarEstadosVentanas() -> enfocarVistaEscenaAlEntrar() -> cargarEscenaActual()
    GP->>VIG: Memory/ überwachen (Debounce 0.15s, eine Dateiänderung während Play wird bei Stop angewendet)
```

- **`.fnep`-Datei (`ArchivoProyecto`) und `RegistroProyectos`**: jedes Projekt enthält `<Proyecto>.fnep` (`formato: "fnep"`, Version 1) und wird in `<Proyects>/proyectos.json` indiziert. `ImportarProyecto::importarEn()` kopiert zunächst in einen versteckten Ordner `.importando-<Nombre>`, benennt `src<Origen>` und `.fnep` um und verschiebt atomar an das endgültige Ziel.
- **Git (`GitProyecto` + `ServicioGit`)**: ruft `git` und `gh` über `Proceso::ejecutar` mit `GIT_TERMINAL_PROMPT=0` und `GH_PROMPT_DISABLED=1` auf (blockiert nie, speichert keine Zugangsdaten und lehnt URLs mit eingebetteten Zugangsdaten ab). `ServicioGit` führt Operationen in einem einzelnen Hintergrundthread mit automatischer Aktualisierung von `InfoGit` aus.

---

## 4. UDP-Steuerungskanal des Editors (`Control/`)

Speicherort: `src/Control/{ProtocoloControl,PuenteControlEditor,AccionesControlEditor,EstadisticasControl}.{h,cpp}`.

```mermaid
sequenceDiagram
    participant CLI as "Externes Werkzeug (FunshiCLI / Skript)"
    participant REG as "FUNSHI_HOME/registry/engine-control.json (0600)"
    participant PTE as "PuenteControlEditor (127.0.0.1:ephemerer Port)"
    participant ACC as "AccionesControlEditor"
    participant ED as "MainBucle / OrquestadorEstadoGUI / GameScene"

    ED->>PTE: abrir() -> UDP-Bind 127.0.0.1:0 + zufälliges 128-Bit-Token
    PTE->>REG: atomares Schreiben (.tmp -> chmod 0600 -> rename) mit port, token, pid, version
    CLI->>REG: liest host, port, token und prüft pid

    loop Jeder Frame des Editors
        ED->>PTE: alComenzarCuadro() -> leert bis zu 64 Datagramme (<= 60 KiB JSON)
        CLI->>PTE: {"version":1,"token":"...","id":"7","cmd":"step","args":{"frames":30}}
        Note over PTE: Prüft Token in konstanter Zeit (tokensIguales),<br/>ohne gültiges Token stillschweigend verworfen
        PTE->>ACC: ejecutar(pedido)
        alt Sofortiger Befehl (status, stats, play, debug, pause, resume, stop, reset, keys, mouse, console)
            ACC-->>PTE: Listo / Error
            PTE-->>CLI: {"version":1,"id":"7","ok":true,"result":{...}}
        else Verzögerter Befehl (step oder screenshot)
            PTE->>PTE: reiht avance_ oder capturas_ ein (andere Befehle außer status/stats/console -> busy)
        end
        ED->>PTE: alTerminarCuadro(leerVentana) (vor SwapBuffers)
        Note over PTE: screenshot: glReadPixels RGBA8 -> vertikaler PNG-Flip über miniz -> Antwort<br/>step: nach Abschluss der Frames oder simulation_stopped -> Antwort
    end
```

- **Unterstützte Befehle (`AccionesControlEditor`)**: `status`, `stats` (`EstadisticasControl::estadisticasJson`), `play`, `debug`, `pause`, `resume`, `stop`, `reset`, `step` (`1..10000` Frames), `keys` (`hold`/`release`/`tap`/`releaseAll`), `mouse` (`dx`/`dy`/`x`/`y`/`widget`/`button`/`action`), `screenshot` (absoluter `path`), `console` (`limit 1..500`, `since: play|session|all`, `module`, `contains`).
- Über `FUNSHI_CONTROL_EDITOR=0` deaktivierbar; wird in exportierten Spielen niemals geöffnet.

---

## 5. Headless-Inspektions-API (`Inspeccion/`) und integriertes Terminal (`Terminal/`)

### 5.1 `IApiEscena` (`Inspeccion/`)

Speicherort: `src/Inspeccion/{ApiEscena.h,InspeccionEscena.*,PropiedadesComponentes*,TextoValor.*}`.

- Vertrag `versionApiEscena = 1` ohne GUI- oder OpenGL-Abhängigkeiten.
- **Wurzelkonvention (`idObjeto == 0`)**: zeigt auf `SceneRegistry::getRoot()` und beschränkt Lesen/Bearbeiten ausschließlich auf Komponenten mit `descriptor->soloRaiz` (`PropiedadesEscena`).
- **Sichere Mutation**: `InspeccionEscena` validiert Existenz, kanonischen Namen in `CatalogoComponentes`, Eindeutigkeit/Voraussetzungen sowie `DefPropiedad::validar()` (`TextoValor` lehnt NaN/Inf ab), **bevor** `CrearObjetoComando`, `EstablecerTagComando`, `AgregarComponenteComando`, `QuitarComponenteComando` oder `AjustarVariableComando` an `GestorComandos` übergeben werden.
- **`CatalogoPropiedades`**: registriert 31 Komponententypen in 5 Familien (`Escena`, `Fisica`, `Render`, `Interfaz`, `Efectos`) und greift stets über die öffentlichen Getter/Setter jeder Komponente zu.

### 5.2 Integriertes Terminal (`Terminal/`)

Speicherort: `src/Terminal/{BufferSalidaTerminal.*,TerminalSession.*,TerminalEmulator.*,TerminalUnicode.h}`.

- **`TerminalSession`**:
  - **Windows**: `CreatePseudoConsole` (ConPTY) + `CreateProcessW` mit `EXTENDED_STARTUPINFO_PRESENT | CREATE_UNICODE_ENVIRONMENT` + Job Object mit `JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE`.
  - **POSIX**: `openpty()` + `FD_CLOEXEC`, Aufbau von `argv`/`envp` vor `fork()`, Schließen von Deskriptoren `>= 3` im Kindprozess via `SYS_close_range`, nicht-blockierender Master `O_NONBLOCK` über `poll()` gelesen, geordnetes Beenden mit `SIGHUP`, `350 ms` Auslauffrist und `SIGKILL` falls nicht beendet.
  - Ungelesene Ausgabe in `BufferSalidaTerminal`: ein auf `1 MiB` begrenzter Ring, in dem jeder neue Block die ältesten Bytes überschreibt, ohne den Rest zu verschieben; der Schnitt weicht über die vorausgehenden UTF-8-Folgebytes zurück.
- **`TerminalEmulator`**: 10-Zustands-Automat (`Texto`, `Escape`, `EscapeIntermedio`, `Csi`, `Osc`, `OscEscape`, `Dcs`, `DcsEscape`, `Apc`, `ApcEscape`), Verlauf von `2000` Zeilen, vollständige SGR-Attribute (256-Farben-Palette und 24-Bit-RGB `38;2`/`48;2`), alternativer Bildschirm, DEC 1006 (SGR-Maus), DEC 2026 (synchronisierte Ausgabe) und Unicode-Spaltenbreite (`TerminalUnicode`).

---

## 6. Desktop-/Android-Exportpipeline und Toolchains (`Exportador/`, `Toolchains/`)

Speicherort: `src/Exportador/`, `src/Toolchains/`.

```mermaid
flowchart TD
    EXP["GameExporter::exportar(Config)<br/>EstadoExportacion: Configuracion -> Exportando -> Resultado<br/>Eigenes Log: logs/Exportacion_&lt;UTC&gt;.log"]
    PLAT{"Plattform?"}

    subgraph DESK ["Desktop (Linux / Windows MinGW oder MSVC)"]
        D1["1. DescubrimientoScripts::descubrirEnProyecto()<br/>scannt Binärdateien nach Magic 'FSS1' + Scripts/"]
        D2["2. generarProyectoCMake(CacheExportacion/...)<br/>BUILD_RUNTIME=ON, ENABLE_ASAN=OFF, Einstieg main_juego.cpp<br/>+ MODULE-Targets funshi_script_* + toolchain-mingw.cmake bei Cross-Compile"]
        D3["3. compilarEngineRuntime() -> funshi_engine (Ninja + ccache falls verfügbar)<br/>4. compilarJuego() -> ausführbare Datei + funshi_scripts_export"]
        D4["5. copiarAssetsYDependencias():<br/>ExportarEscenas -> scenes/ · Data/{InputActions,Rendimiento}.json<br/>Windows: transitiver PE32/PE32+-Abschluss (ImportacionesPE::leer)<br/>Linux: Runtime-.so in lib/ · kotlin-stdlib / CEF falls verwendet"]
        D5["6. empaquetarDistribucion():<br/>strip (Linux) · scripts_bin/cpp/ + scripts_bin/manifiesto.json<br/>IconoYFirmaExportacion (.ico/.rc, .desktop, Authenticode/GPG) · JuegoExportado.json"]
    end

    subgraph AND ["Android (ExportadorAndroid)"]
        A1["1. detectarEntorno(): Android SDK, neuestes NDK, Gradle, JDK 17/21"]
        A2["2. generarProyectoGradle(): Gradle 8.5.2 + Kotlin 1.9.24 + GameActivity 3.0.5<br/>CMakeLists.txt (FUNSHI_GLES3=ON, BUILD_RUNTIME=ON, c++_shared)<br/>libfunshi_game.so + libfunshi_script_&lt;stem&gt;.so"]
        A3["3. assets/Data/ + funshi_manifest.txt + funshi_build_id.txt (FNV-1a 64) paketieren<br/>.java/.kt-Skripte nach src/main/java/ kopieren (ART/DEX)"]
        A4["4. Gradle ausführen (assembleDebug / assembleRelease / bundleRelease)<br/>+ optionales Deployment über GestorToolchains::desplegarApkEnDispositivo()"]
    end

    EXP --> PLAT
    PLAT -->|"Linux / Windows"| D1 --> D2 --> D3 --> D4 --> D5
    PLAT -->|"Android"| A1 --> A2 --> A3 --> A4
```

- **Export-Log**: `GameExporter::rutaLogExportacion()` erzeugt `logs/Exportacion_<UTC>.log` mit dem Zeitstempel `%Y%m%d_%H%M%S` in UTC und hängt `_2`, `_3`… an, falls der Name bereits existiert.
- **Build-Verzeichnis**: `GameExporter::directorioBuildTemporal()` reserviert `<temp>/funshi_export_<UTC>_<n>` mit `std::filesystem::create_directory`, das atomar ist: Jeder Export erhält ein eigenes, wegwerfbares Verzeichnis (bis zu 1000 Versuche für `n`). Die Kompilierung von C++-Skripten verwendet auf dieselbe Weise ein eigenes `tmp_<id>` pro Kompilierung (`CacheArtefactosCpp::siguienteIdTemporal()`).
- **CEF-Runtime**: Mit `FUNSHI_CEF` kopiert `copiarRuntimeCef()` aus dem Ordner der ausführbaren Datei des Editors `libcef.so`/`libcef.dll`, `chrome_elf.dll`, die vorhandenen EGL/GLES/SwiftShader-Bibliotheken, `icudtl.dat`, `v8_context_snapshot.bin`, `snapshot_blob.bin`, `resources.pak`, `chrome_100_percent.pak`, `chrome_200_percent.pak` und `locales/` in die Ausgabe des Spiels, neben die exportierte ausführbare Datei.
- **`GestorToolchains`** (`src/Toolchains/`): verwaltet `<FunshiEngine-DATA>/Toolchains/` für `AndroidExport`, `EscritorioNativo`, `ScriptingJava`, `ScriptingKotlin`, `ScriptingRust`, `AndroidEmulator` und `Scrcpy`. Ermöglicht nebenläufige Installationen in unabhängigen `SlotTarea`-Instanzen bei Serialisierung ausschließlich gemeinsam genutzter Verzeichnisse (`mutexJdk_`, `mutexAndroidSdk_`), prüft vor der Installation den freien Speicherplatz und integriert `adb`, `emulator` (`FunshiPhone_API34`) sowie `scrcpy`.

---

## 7. Diagnosesystem (`Diagnosticos/`)

Speicherort: `src/Diagnosticos/{RegistroDiagnosticos,EscritorDiagnosticos}.{h,cpp}`.

```mermaid
flowchart LR
    PUB["Herausgeber (SceneSerializer, Model, Script,<br/>GestorMods, MotorHilos, main terminate)"]
    REG["RegistroDiagnosticos (mutex_ + atomic revision_)<br/>registrar() · registrarUnaVez(clave, 3s)<br/>Begrenzter Puffer im Speicher (max. 2000 Ereignisse)"]
    JSONL["JSON-Lines-Persistenz (.jsonl)<br/>Global: logs/FunshiEngineGL_diagnosticos.jsonl<br/>Projekt: Proyects/&lt;P&gt;/Memory/Diagnosticos/diagnosticos.jsonl"]
    CONS["Konsumenten ohne unnötige Sperren:<br/>StatusBarInterface / TerminalInterface / Control (console)<br/>fragen revision() vor dem Neuaufbau ab"]

    PUB --> REG --> JSONL
    REG --> CONS
```

- Jede JSONL-Zeile protokolliert `{"timestamp","level","module","message","project","exception","stack"}` mit `nlohmann::json::error_handler_t::replace`.
- `registrarExcepcionDiagnostica()` erfasst bei Bedarf Typ und Stacktrace von `RuntimeException`; beim Projektwechsel wechselt `usarProyecto(nombre)` die Datei und lädt bis zu den letzten `2000` gültigen Zeilen neu, wobei abgeschnittene Zeilen toleriert werden.
- Die Zeilen werden unter dem mutex mit `EscritorDiagnosticos` geschrieben und erreichen die Platte, bevor `registrar()` zurückkehrt. Unter POSIX bleibt die Datei zwischen Ereignissen offen (`O_APPEND`) und wird neu geöffnet, wenn der Pfad nicht mehr dieselbe Datei benennt; `limpiarTodo()` und `insertarAntes()` schreiben sie gekürzt neu, und `cambiarArchivo()` gibt sie frei. Unter Windows wird sie bei jedem Ereignis geöffnet und geschlossen.
