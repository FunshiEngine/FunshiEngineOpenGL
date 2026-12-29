# Persistenz, Werkzeuge, Steuerung, Inspektion und Export — FunshiEngineOpenGL

[Español](PersistenciaHerramientasYExportacion.md) · [English](PersistenciaHerramientasYExportacion.en.md) · [Português](PersistenciaHerramientasYExportacion.pt.md) · [Русский](PersistenciaHerramientasYExportacion.ru.md) · **Deutsch** · [日本語](PersistenciaHerramientasYExportacion.ja.md)

Technische Schritt-für-Schritt-Dokumentation der Asset-Verwaltung, des Dateisystems und der Prozessausführung, der Konfiguration und Projekte, der Git-Integration, des UDP-Steuerungskanals des Editors, der Headless-Inspektions-API, des PTY-Terminals, der Desktop-/Android-Exportpipeline, der Toolchain-Verwaltung und der Diagnose.

---

## 1. Asset-Verwaltung (`Assets/`)

Speicherort: `src/Assets/{AssetPath.h,AssetException.h}`, `Assets/Mallas/`, `Assets/Imagenes/`, `Assets/Tiles/`, `Assets/Tipos/`.

```mermaid
graph LR
    PATH["AssetPath::normalize()<br/>vereinheitlicht / unter Erhalt von UNC und C:/"]
    AM["AssetManager (Flyweight)<br/>meshes_ + Negativ-Cache fallos_"]
    ASS["AssimpMeshLoader (IMeshLoader)<br/>Triangulate | JoinIdentical | GenSmoothNormals<br/>CalcTangentSpace | LimitBoneWeights (100 Knochen, 4 Gewichte)<br/>PreTransformVertices ohne Knochen · Warnung bei >50% invertierten Flächen"]
    TM["TextureManager (Flyweight)<br/>textures_ + monotones version_"]
    STB["StbImageLoader (ITextureLoader)<br/>stbi_load RGBA + thread-sicheres voltearVertical<br/>dimensiones() via stbi_info ohne Dekodierung"]
    SPR["LienzoSprite (Pixel-Art-Editor)<br/>max. 2048px · 50 Undo · PNG via miniz"]
    TIL["Tileset (Tiled-JSON)<br/>1-basierte IDs · uvDeTile mit Half-Texel-Inset · Kollisionen"]
    TIP["TiposArchivo::clasificar()<br/>prüft Dateiendung und JSON (<=4MB) -> 15 TipoArchivo"]

    PATH --> AM --> ASS
    PATH --> TM --> STB
```

---

## 2. Dateisystem, Watcher, Drop, Zwischenablage und Prozesse (`FileManager/`, `GestorDeArchivos/`)

Speicherort: `src/FileManager/`, `src/GestorDeArchivos/`.

```mermaid
graph TD
    FM["FileManager (Fassade)"] --> GA["GestorDeArchivos<br/>ArbolEnlazado~File*~ (File / Carpeta)<br/>CRUD + mover() mit Überschreib- und Zyklusschutz"]
    FM --> FSW["FileSystemWatcher<br/>Linux: rekursives inotify_init1(NONBLOCK|CLOEXEC)<br/>Andere OS: mtime-Polling alle 3000 ms"]
    FM --> SEL["FileSelection (geteilter Zustand zwischen Tree und Grid)"]
    FM --> DROP["IServicioDrop -> ReceptorDropGlfw<br/>Mutex-Queue im GLFW-Callback gefüllt, im GUI-Frame geleert"]
    FM --> CLIP["IServicioPortapapeles -> PortapapelesSistema<br/>PortapapelesParsers: text/uri-list (Linux) und CF_HDROP UTF-16->UTF-8 (Windows)"]
    PROC["Proceso::ejecutar / ejecutarConBloque (ohne Shell)<br/>Windows: CreateProcessW (CREATE_NO_WINDOW + UTF-16-Block)<br/>POSIX: argv/envp vor fork + dup2 + execvp + waitpid"]
    BIN["Binario (nicht-kopierbarer Wrapper um binäre ofstream/ifstream)"]
```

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
    P5["5. Rückfall: &lt;exeDir&gt;/FunshiEngine-DATA oder Legacy-Benutzerdaten"]

    P1 -->|Ja| USE1["Variable verwenden"]
    P1 -->|Nein| P2
    P2 -->|Ja| USE2["FUNSHI_HOME/FunshiEngine-DATA"]
    P2 -->|Nein| P3
    P3 -->|Ja| USE3["&lt;exeDir&gt;/FunshiEngine-DATA"]
    P3 -->|Nein| P4 --> P5
```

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
    GP->>CFG: EditorConfig::fijarRaizAssets(src&lt;Proyecto&gt;/)
    GP->>GS: TagRegistry, PrefabLibrary und AudioEngine-Cache leeren; GUI und Szene konfigurieren
    GP->>LAY: ausgehende imgui.ini speichern und verzögertes Laden der neuen Memory/imgui.ini einreihen
    GP->>CFG: cargarProyecto() + cargarIndiceEscenas(Memory/Escenas.json)
    GP->>GS: restaurarEstadosVentanas() -> enfocarVistaEscenaAlEntrar() -> cargarEscenaActual()
    GP->>VIG: Memory/ überwachen (Debounce 0.15s; Dateiänderung während Play wird bis Stop verzögert)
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
        Note over PTE: Prüft Token in konstanter Zeit (tokensIguales);<br/>ohne gültiges Token stillschweigend verworfen
        PTE->>ACC: ejecutar(pedido)
        alt Sofortiger Befehl (status, stats, play, debug, pause, resume, stop, reset, keys, mouse, console)
            ACC-->>PTE: Listo / Error
            PTE-->>CLI: {"version":1,"id":"7","ok":true,"result":{...}}
        else Verzögerter Befehl (step oder screenshot)
            PTE->>PTE: reiht avance_ oder capturas_ ein (andere Befehle außer status/stats/console -> busy)
        end
        ED->>PTE: alTerminarCuadro(leerVentana) (vor SwapBuffers)
        Note over PTE: screenshot: glReadPixels RGBA8 -> vertikaler PNG-Flip via miniz -> Antwort<br/>step: nach Abschluss der Frames oder simulation_stopped -> Antwort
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
- **`CatalogoPropiedades`**: registriert 28 Komponententypen in 5 Familien (`Escena`, `Fisica`, `Render`, `Interfaz`, `Efectos`) und greift stets über die öffentlichen Getter/Setter jeder Komponente zu.

### 5.2 Integriertes Terminal (`Terminal/`)

Speicherort: `src/Terminal/{TerminalSession.*,TerminalEmulator.*,TerminalUnicode.h}`.

- **`TerminalSession`**:
  - **Windows**: `CreatePseudoConsole` (ConPTY) + `CreateProcessW` mit `EXTENDED_STARTUPINFO_PRESENT | CREATE_UNICODE_ENVIRONMENT` + Job Object mit `JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE`.
  - **POSIX**: `openpty()` + `FD_CLOEXEC`, Aufbau von `argv`/`envp` vor `fork()`, Schließen von Deskriptoren `>= 3` im Kindprozess via `SYS_close_range`, nicht-blockierender Master `O_NONBLOCK` über `poll()` gelesen, geordnetes Beenden mit `SIGHUP`, `350 ms` Auslauffrist und `SIGKILL` falls nicht beendet.
  - Ausgabepuffer auf `1 MiB` begrenzt und an UTF-8-Codepoint-Grenzen ausgerichtet.
- **`TerminalEmulator`**: 10-Zustands-Automat (`Texto`, `Escape`, `EscapeIntermedio`, `Csi`, `Osc`, `OscEscape`, `Dcs`, `DcsEscape`, `Apc`, `ApcEscape`), Verlauf von `2000` Zeilen, vollständige SGR-Attribute (256-Farben-Palette und 24-Bit-RGB `38;2`/`48;2`), alternativer Bildschirm, DEC 1006 (SGR-Maus), DEC 2026 (synchronisierte Ausgabe) und Unicode-Spaltenbreite (`TerminalUnicode`).

---

## 6. Desktop-/Android-Exportpipeline und Toolchains (`Exportador/`, `Toolchains/`)

Speicherort: `src/Exportador/`, `src/Toolchains/`.

```mermaid
flowchart TD
    EXP["GameExporter::exportar(Config)<br/>EstadoExportacion: Configuracion -> Exportando -> Resultado<br/>Eigenes Log: logs/Exportacion_UTC.log"]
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
        A3["3. assets/Data/ + funshi_manifest.txt + funshi_build_id.txt (FNV1a64) paketieren<br/>.java/.kt-Skripte nach src/main/java/ kopieren (ART/DEX)"]
        A4["4. Gradle ausführen (assembleDebug / assembleRelease / bundleRelease)<br/>+ optionales Deployment via GestorToolchains::desplegarApkEnDispositivo()"]
    end

    EXP --> PLAT
    PLAT -->|Linux / Windows| D1 --> D2 --> D3 --> D4 --> D5
    PLAT -->|Android| A1 --> A2 --> A3 --> A4
```

- **`GestorToolchains`** (`src/Toolchains/`): verwaltet `<FunshiEngine-DATA>/Toolchains/` für `AndroidExport`, `EscritorioNativo`, `ScriptingJava`, `ScriptingKotlin`, `ScriptingRust`, `AndroidEmulator` und `Scrcpy`. Ermöglicht nebenläufige Installationen in unabhängigen `SlotTarea`-Instanzen bei Serialisierung ausschließlich gemeinsam genutzter Verzeichnisse (`mutexJdk_`, `mutexAndroidSdk_`), prüft vor der Installation den freien Speicherplatz und integriert `adb`, `emulator` (`FunshiPhone_API34`) sowie `scrcpy`.

---

## 7. Diagnosesystem (`Diagnosticos/`)

Speicherort: `src/Diagnosticos/RegistroDiagnosticos.{h,cpp}`.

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
