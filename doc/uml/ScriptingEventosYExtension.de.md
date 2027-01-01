# Scripting, Ereignisse, Threads, Mods, Netzwerk und WebUI — FunshiEngineOpenGL

[Español](ScriptingEventosYExtension.md) · [English](ScriptingEventosYExtension.en.md) · [Português](ScriptingEventosYExtension.pt.md) · [Русский](ScriptingEventosYExtension.ru.md) · **Deutsch** · [日本語](ScriptingEventosYExtension.ja.md)

Technische Schritt-für-Schritt-Dokumentation der mehrsprachigen Skript-Runtime (C++, Java, Kotlin, Rust), des ABI-Vertrags `v0.0.45`, der Reflexion, der globalen Ereignisse, von `DatosPartida`, des Thread-Systems, der nativen `.fmod`-Mods, des UDP-Netzwerksubsystems und der `WebUI`-Engine.

---

## 1. Architektur von `ScriptRuntime` und ABI-Vertrag (`Behaviour/`)

Speicherort: `src/Behaviour/{IScriptBehaviour,ComportamientoCargado}.h`, `src/Behaviour/{ScriptRuntime,ScriptGameObject*,ManifiestoScriptsPrecompilados}.{h,cpp}`, `src/Objetos/Componentes/Scripting/Script.*`.

```mermaid
flowchart TD
    COMP["Komponente Script<br/>dllPath, nameClass, valores_, comportamiento_"]
    RT["ScriptRuntime (statischer Dispatcher)<br/>Mapping nach Dateiendung: .cpp/.java/.kt/.rs<br/>Eigentümer von TareasScript und alSoltarScript-Hooks"]
    ABI["POD C-ABI-Tabellen (append-only)<br/>versionApiTexto = '0.0.45' (versionRuntimeScript = 45)<br/>ApiScriptGameObject (version = 19)<br/>ScriptServices (version = 32)<br/>GuardiaHiloScript (SOLO_HILO_PRINCIPAL)"]
    MAN["ManifiestoScriptsPrecompilados<br/>scripts_bin/manifiesto.json (validiert runtimeVersion)"]

    subgraph BACKENDS ["BackendScript-Implementierungen"]
        BCPP["BackendCpp + CacheArtefactosCpp (fnv1a64 + transitive #include)"]
        BJAVA["BackendJava + ResolucionJdk + JVM/JNI + Child-First-Loader"]
        BKOT["BackendKotlin (kotlinc + FunshiSdk.kt auf gemeinsamer JVM)"]
        BRUS["BackendRust (rustc rlib + cdylib, Rust-ABI v1, JSON-Felder)"]
    end

    COMP --> RT
    RT --> ABI
    RT --> MAN
    RT --> BACKENDS
```

### ABI-Verträge, Thread-Affinität und verzögerte Mutationen
- **Versionierung**: `versionApiMayor = 0`, `versionApiMenor = 0`, `versionApiParche = 45` (`versionRuntimeScript = mayor*10000 + menor*100 + parche = 45`). Bestandteil aller Cache-Schlüssel und von `ManifiestoScriptsPrecompilados`.
- **`ApiScriptGameObject` (v19)**: Name, lokales/globales Transform, Konsole (thread-sicher), `RigidBody` (horizontale/lineare/Winkelgeschwindigkeit, Sprung, Impulse, Drehmoment, Masse, Schwerkraft, Reibung, Freeze, aktiv), `EmisorParticulas`, `Animador2D`/`SpriteRenderer`, `Material`/`Materiales` (Diffus, Emission, Opazität, Transparenzmodus + Alpha-Cutoff, `uvOffset`, `uvScale`, benutzerdefinierter `.frag`/`.vert`-Shader), `AnimadorTransform`, `AnimadorEsqueletico` (Root-Motion, ausgeblendete Knochen, Schatten, Knochen-Transform), `SocketHueso`, `CameraComponent` (FOV, Vordergrund-Near/FOV), `Model` (Zeichenebene, lokale Bounds, Lesen und Bearbeiten dynamischer Vertices zur Laufzeit), `Terreno` (Höhe, Normale, Loch, dominante Schicht), Animations-Zustandsautomat (`animSetBool/Int/Float`, `animTrigger`, `animEstadoActual`).
- **`ScriptServices` (v32)**: SFX-Audio (mit Bus, Lautstärke und Dämpfung pro Handle), Musik, Objektabfragen (`objetoPorNombre/Id/Etiqueta`, `objetosPorNombre/Etiqueta` ohne Obergrenze), Tastatur/Maus/Gamepad/`MapaAccionesJuego`, globale Schwerkraft, verzögerte Mutationen (`crearObjeto`, `destruirObjeto`, `clonarObjeto`, `agregarCollider*`, `agregarRigidBody`, `instanciarPrefab`), Raycast mit Ebenen und ignorierten Objekten, WebUI, native UI (Schaltflächen, Schieberegler, Kontrollkästchen, Dropdowns), `InterfazGrafica`, UDP-Netzwerk und `RedScripts`, Szenenwechsel und `DatosPartida` (einschließlich synchronem und asynchronem Speichern im portablen Benutzerordner), `EventosScript`, `TareasScript`, `EfectosPantalla`, Qualitätsprofile, `NavGrid2D` (`navHornear`, `navBuscarCamino`), `Ventana` (Auflösung, Vollbild, VSync), Zeitskalierung (`fijarEscalaTiempo`, `deltaTimeSinEscala`), `EstadoPantallaCarga` und `cerrarJuego`.
- **Thread-Wächter (`GuardiaHiloScript`)**: umschließt nahezu alle Einstiegspunkte von `ApiScriptGameObject` und `ScriptServices` außer `imprimirConsola` und den `tarea*`/`esHiloPrincipal`-Funktionen; Aufrufe außerhalb des Hauptthreads werden einmalig protokolliert und liefern neutrale Rückgabewerte.
- **Verzögerte Mutationen**: Erstellungen, In-Memory-Klone (`std::stringstream` in `ClonadorObjetos`), Prefab-Instanziierungen (`Prefab::deserializarNodos`), Komponenten und Löschungen von Objekten werden in `altasPendientes_`, `componentesPendientes_` und `bajasPendientes_` eingereiht und am Ende der Iteration von `GameScene::update` (`procesarPeticionesObjetos()`) angewendet.

---

## 2. Reflexion und Feldserialisierung (`Behaviour/Reflection/`)

Speicherort: `src/Behaviour/Reflection/BehaviourReflection.{h,cpp}`, `BehaviourReflectionValores.cpp`.

- **17 Typen (`TagTipo`)**: `Entero`, `Flotante`, `Doble`, `Booleano`, `Texto`, `Vec3`, deren 6 Array-Varianten (`Enteros..Vec3s`), `Grupo`, `Grupos`, `Objeto`, `Objetos` und `Componente`.
- **C++-Makros**: `REFLECT_INICIO(CLASE)`, `REFLECT_CAMPO(M)`, `REFLECT_RANGO(M, MIN, MAX)`, `REFLECT_ARRAY(M)`, `REFLECT_COMPONENTE(M, TIPO)`, `REFLECT_GRUPO(M)`, `REFLECT_GRUPOS(M)`, `REFLECT_FIN`.
- **Serialisierung und Abgleich**: `guardarValoresCampos` / `cargarValoresCampos` validieren alle Längen und Verschachtelungstiefen mit `LimitesSerializacion`. Beim Neuladen eines Skripts ordnet `alinearValores()` frühere Werte nach Namen den aktuellen `DefCampo`-Definitionen zu, führt sichere Typkonvertierungen zwischen numerischen Skalaren oder `Texto -> Objeto` durch und stellt bei einem Typwechsel den Standardwert wieder her. Referenzen vom Typ `Objeto` und `Componente` werden über den Namen des Eigentümers gespeichert und über von `GameScene` injizierte Hooks aufgelöst.

---

## 3. Schritt-für-Schritt-Ablauf der 4 Scripting-Backends

### 3.1 `BackendCpp` und transitiver `#include`-Cache (`CacheArtefactosCpp.h`)

```mermaid
flowchart TD
    S1["1. Android? -> direktes dlopen libfunshi_script_&lt;stem&gt;.so aus nativeLibraryDir"]
    S2["2. Desktop: ManifiestoScriptsPrecompilados::buscarArtefacto('cpp', versionRuntimeScript)<br/>Falls vorhanden: Handle aus modulosPrecompilados ohne Kompilierung wiederverwenden"]
    S3["3. Cache-Schlüssel (CacheArtefactosCpp):<br/>hashBase = hex64(fnv1a64Texto(canonical(fuente) | compilador | flags | runtime=versionRuntimeScript))<br/>version = huellaVersionFuenteMemo(fuente, dirsInclude)<br/>(ein Fingerabdruck pro Quelldatei in jedem Schritt von CompiladorScriptsEscena, mit SesionHuellas)<br/>(rekursiver fnv1a64 der .cpp + aller lokalen/SDK-#include, max. Tiefe 32, max. 256 Dateien)"]
    S4["4. Mutex pro Artefakt lockCompilacion(ruta):<br/>Falls artefactoDisponible + Sidecars (.strict_ok/.warnings) den Optionen entsprechen -> Kompilierung überspringen"]
    S5["5. Kompilieren in tmp_&lt;id&gt;/modulo.&lt;ext&gt; über Proceso::ejecutar / ejecutarConBloque(vcvars64 UTF-16)<br/>GCC/Clang: -std=c++17 -shared -fPIC -O2 -fno-gnu-unique<br/>MSVC: /LD /std:c++17 /O2 /MD[d] /EHsc /EXPORT:FUNSHI_CREAR_COMPORTAMIENTO"]
    S6["6. Atomar umbenennen nach &lt;tmp&gt;/funshi_scripts/script_&lt;hashBase&gt;_&lt;version&gt;.&lt;ext&gt;"]
    S7["7. Dynamisches Laden (mtxCargaDinamica): dlopen(RTLD_NOW|RTLD_LOCAL) / LoadLibraryA<br/>FUNSHI_CREAR_COMPORTAMIENTO auflösen -> conectarApi + servicios -> camposReflejados()<br/>registrarCarga(): erhöht Refcount und bereinigt veraltete Artefakte ohne Referenzen"]
    S8["8. Sicheres Entladen:<br/>soltarScript() (bricht TareasScript ab/wartet + löscht Abonnements) -> onStop -> delete Instanz<br/>-> ComportamientoCargado zerstören (std::function von DefCampo) -> dlclose/FreeLibrary -> registrarDescarga()"]

    S1 --> S2 --> S3 --> S4 --> S5 --> S6 --> S7 --> S8
```

- **Kriterium für die Neukompilierung**: Es hängt nur von der Datei ab. `BackendCpp::tieneArtefactoVigente()` und Schritt 4 von `compilarYCargar()` prüfen, ob unter dem Pfad `script_<hashBase>_<version>` ein nicht leeres Artefakt existiert (`artefactoDisponible()`) oder ob ein vorkompiliertes Artefakt in `ManifiestoScriptsPrecompilados` vorliegt. Da `version` der Fingerabdruck des Inhalts der Quelle und ihrer `#include` ist, erzeugt eine geänderte Quelle einen anderen Pfad und wird in ein neues Artefakt kompiliert, ohne das vorhandene zu überschreiben.

### 3.2 `BackendJava`, `BackendKotlin` und `BackendRust`

| Backend | Toolchain-Erkennung | Kompilierung und Cache | Laden und Reflexion |
|---|---|---|---|
 **`BackendJava`** (`FUNSHI_JAVA`) | `ResolucionJdk`: paart `libjvm` und `javac` aus **demselben JDK-Stammverzeichnis** (`FUNSHI_LIBJVM`, `<exe>/jre`, `Toolchains/jdk`, `JAVA_HOME`, Registry/System) | Kompiliert eingebettetes SDK (`Comportamiento`, `Nativo`, `Cargador`, `Red`, `Escena`, `Partida`, `Eventos*`) nach `<tmp>/funshi_scripts/java/runtime_<ver>/clases` | `JNI_CreateJavaVM` (oder `adoptarJvmExterna` unter Android ART), `RegisterNatives` (223 Methoden in `Nativo`, `BackendJavaRegistro.cpp`), `Cargador` (anonyme Unterklasse von `ClassLoader`, Child-First: `findClass` liest die `.class` aus `clasesDir` und definiert sie mit `defineClass`, und `loadClass` delegiert die Klassen des SDK und der Standardbibliothek sowie diejenigen, die nicht in `clasesDir` liegen, an den Eltern-Loader; gecached nach `clasesDir + clase + mtime` der Quelle), Reflexion via `Class.getFields()` |
| **`BackendKotlin`** (`FUNSHI_JAVA`) | `ResolucionKotlin`: lokalisiert `kotlinc` und `kotlin-stdlib.jar` (`FUNSHI_KOTLINC`, `Toolchains/kotlin`, `KOTLIN_HOME`, PATH) | Kompiliert `FunshiSdk.kt` nach dem Java-SDK und anschließend die `.kt`-Datei mit `kotlinc -cp <clasesDir> -d <clasesDir>` | Teilt JVM und `Cargador` über `BackendJava`; Reflexion umfasst private nicht-synthetische Felder (`Class.getDeclaredFields()`, schließt `static` und `$` aus) |
| **`BackendRust`** | `ResolucionRust`: `FUNSHI_RUSTC`, `CARGO_HOME/bin`, `~/.cargo/bin`, `PATH` | Kompiliert `SdkRustEmbebido` (`kVersionAbiRust = 1`) einmalig zu `libfunshi_sdk.rlib` und jede `.rs`-Datei zu `cdylib` (`--extern funshi_sdk=...`) | `FUNSHI_DLOPEN`, prüft `funshi_rs_version_abi() == 1`, löst `funshi_rs_{crear,destruir,iniciar,activar,desactivar,actualizar,detener,contacto,campos_json,inyectar_json}` auf |

- **Auflösung der Werkzeuge zur Laufzeit**: Die von CMake eingebrannten Pfade werden nur als letzter Ausweg verwendet, nach der Überschreibung per Umgebungsvariable und den Speicherorten auf dem Rechner. Der C++-Compiler (`compilador()` in `BackendCpp.cpp`, bereitgestellt über `BackendCpp::compiladorRuta()`) wendet `CompilacionCpp::elegirCompilador()` an: `FUNSHI_CXX`; danach das eingebrannte `FUNSHI_CXX_COMPILER`, falls es auf dem Datenträger existiert; danach `cl`, falls `vcvars64EnRaices(raicesVisualStudio())` ein Visual-Studio-Toolset findet, oder `g++`. `RutaCabecerasScript::resolver()` akzeptiert `FUNSHI_SRC_DIR` oder den eingebrannten Wert nur, wenn er als absoluter Pfad, relativ zum Arbeitsverzeichnis oder relativ zur ausführbaren Datei (`include` im installierten Paket) existiert. `ResolucionJdk::conBibliotecaHorneada()` leitet das JDK-Stammverzeichnis nur dann aus der eingebrannten JVM-Bibliothek ab, wenn die Datei existiert und zuvor kein Stammverzeichnis im System gefunden wurde.

---

## 4. Globale Ereignisse, `DatosPartida` und `Hilos` / `TareasScript`

Speicherort: `src/Behaviour/{EventosScript,AvisosEscenaScript,DatosPartida}.{h,cpp}`, `src/Hilos/{HiloActual,MotorHilos,TareasScript}.{h,cpp}`.

```mermaid
sequenceDiagram
    participant SCR as "Skript (C++/Java/Kotlin/Rust)"
    participant EV as "EventosScript::global()"
    participant TS as "TareasScript (2 Worker)"
    participant DP as "DatosPartida"
    participant GS as "GameScene::update (Hauptthread)"

    SCR->>EV: suscribir / alColisionInicio / alPasoFijo (dueno = TareasScript::duenoActual())
    Note over EV: Reservierte Engine-Ereignisse:<br/>ColisionInicio, ColisionPersistencia, ColisionFin,<br/>EscenaCargada, EscenaDescargada, PasoFijo<br/>FIFO-Dispatch per Snapshot · Rekursionslimit 16

    SCR->>TS: enSegundoPlano(trabajo, alTerminar) / despues(seg, fn)
    TS->>TS: Worker führt trabajo() mit g_canceladaActual aus
    GS->>TS: procesar(dtJuego) im Hauptthread
    TS->>SCR: löst alTerminar / Despues / HiloPrincipal unter DuenoEnCurso aus

    SCR->>DP: partidaGuardarEnUsuarioAsincrono(archivo)
    Note over DP: Serialisiert JSON im Hauptthread -> schreibt atomar (.tmp + rename)<br/>auf MotorHilos::compartido() -> benachrichtigt im Hauptthread über TareasScript

    Note over GS,TS: Beim Stoppen oder Neuladen eines Skripts: ScriptRuntime::soltarScript(instancia)<br/>1. tareas.detenerDe(instancia) wartet auf laufende Worker und führt liberar() aus<br/>2. Kündigt Abonnements in EventosScript, AvisosEscenaScript, DatosPartida und RedScripts
```

---

## 5. System für native Mods (`.fmod`) (`Mods/`)

Speicherort: `src/Mods/Api/{ApiMod.h,RegistroPanelesMods.*,ServiciosMods.*,DatosEscenaMods.*}`, `src/Mods/Formato/{ModVersion.*,ManifiestoMod.*,LectorZip.*}`, `src/Mods/Carga/{CargaDinamica.h,GestorMods.*,CargadorMods.*}`.

```mermaid
flowchart TD
    M1["1. GestorMods::descubrir(Ordner Motor und Proyecto)<br/>Scannt *.fmod sortiert nach Pfad"]
    M2["2. LectorZip::leerEntrada('ManifiestoMod.json') -> ManifiestoMod::parsear()<br/>esquemaVersion==1, id='Autor.Nombre', Semver-Version, tipo='nativo', puntoEntrada"]
    M3["3. Mengenvalidierungen:<br/>- Lehnt alle doppelten id ab<br/>- Prüft versionMotor (RangoVersion) gegen FUNSHI_VERSION_STR<br/>- Lehnt deklarierte Konflikte ab<br/>- Fixpunkt für erforderliche Abhängigkeiten und versionMin"]
    M4["4. Deterministische topologische Sortierung nach Kahn<br/>(Antes/erforderlich: dep -> mod; Despues: mod -> dep; Gleichstand alphabetisch nach id)<br/>Verbleibende Knoten werden als Zyklen abgewiesen"]
    M5["5. CargadorMods::cargar():<br/>Entpackt nach cache/mods/&lt;id&gt; bei geändertem Siegel (.funshi_sello = size:mtime:entry)<br/>LectorZip::extraerTodo() wendet Anti-Zip-Slip in 2 Durchläufen an (Pfade + kanonisches Präfix)"]
    M6["6. FUNSHI_DLOPEN + dlsym('funshi_mod_api')<br/>Prüft 0 &lt; versionApi &lt;= versionApiMod (2) und version an Offset 0 von ApiModServicios"]
    M7["7. fijarModEnEjecucion(id) -> IMod::init(tablaServicios()) -> limpiarModEnEjecucion()<br/>Falls IMod::dibujar != nullptr: registriert Panel 'Mod:&lt;id&gt;:__propio' in RegistroPanelesMods"]
    M8["8. Entladen in umgekehrter Reihenfolge: Panels entfernen -> IMod::shutdown() -> FUNSHI_DLOPENCERRAR"]

    M1 --> M2 --> M3 --> M4 --> M5 --> M6 --> M7 --> M8
```

---

## 6. UDP-Netzwerksubsystem und `RedScripts` (`Red/`)

Speicherort: `src/Red/{SocketUdp,ProtocoloRed,SesionRed,RedScripts}.{h,cpp}`.

```mermaid
sequenceDiagram
    participant CLI as "Client (RedScripts + SesionRed)"
    participant SRV as "Server (SesionRed + RedScripts)"

    Note over CLI,SRV: ProtocoloRed v3: Magic 'FNSH' (0x464E5348), Header 14B, max. Payload 1180B (gesamt 1194B)
    CLI->>SRV: 1. HandshakeReq (version=3, idJuego)
    SRV-->>CLI: 2. Desafio (zustandsloses SipHash-2-4-Token, gebunden an IP/Port und ein 10s-Fenster)
    CLI->>SRV: 3. Respuesta (version, idJuego, desafio)
    SRV-->>CLI: 4. HandshakeAck (vergibt peerId, max. 16 Clients, 64-Bit-Trennungs-Token)

    Note over CLI,SRV: Anwendungsschicht RedScripts (Kanal-Bit 1)
    SRV-->>CLI: 5. kBienvenida (u64 Nonce)
    CLI->>SRV: 6. kEntrada (SipHash-2-4(clave, nonce) + bis zu 256B datosEntrada)
    Note over SRV: Validiert Schlüssel + synchrones Ereignis AvisoRed::PedirEntrada (läuft nach 6s ab -> SinEntrada)
    SRV-->>CLI: 7. kAceptado -> löst ConectarJugador aus

    Note over CLI,SRV: Daten: NoConfiable (<=1100B), Confiable und EnOrden (<=64KB in 1100B-Fragmenten)<br/>Wiederholung 0.14s · Ping 1.5s · Timeout 8s · EWMA-RTT (0.875/0.125) und Paketverlust<br/>Szenenwechsel: SRV sendet kEscena -> CLI antwortet kEscenaLista -> EscenaListaEnTodos<br/>Hostname-DNS läuft in eigenem Thread, Nachrichten werden bei Pause/Laden zurückgehalten (max. 4096)
```

---

## 7. Eingebettete `WebUI`-Engine (`WebUI/`)

Speicherort: `src/WebUI/{IWebUIBackend.h,VistaWebUI.h,BackendNull.h,WebUIRuntime.*,BackendCef.*,BackendAndroidWebView.*,VistasWebUI.*,EstadoInterfaces.*,ColocacionInterfaz.*}`.

```mermaid
sequenceDiagram
    participant MAIN as "MainArranque.cpp (Editor) / main_juego.cpp (exportiertes Spiel)"
    participant RT as "WebUIRuntime"
    participant CEF as "BackendCefWebUI (C++20 Pimpl)"
    participant VIS as "VistasWebUI + EstadoInterfaces"
    participant GPU as "OpenGL3Backend"

    MAIN->>RT: 1. ejecutarSubproceso(argc, argv) (erster Startschritt, vor Log, Fenster und GL)
    RT->>CEF: CefExecuteProcess() -> falls >= 0 beendet als Chromium-Subprozess
    MAIN->>RT: 2. inicializar(argc, argv) (Editor: in prepararArranque(), vor dem Fenster · exportiertes Spiel: nach Erstellung des GL-Kontexts)
    RT->>CEF: CefInitialize (windowless_rendering=true, external_message_pump=true)

    loop Jeder Frame im Hauptthread
        MAIN->>RT: 3. bombear() -> CefDoMessageLoopWork()
        MAIN->>VIS: 4. sincronizar(interfaces, ...)
        Note over VIS: Erstellt neue Views, lädt bei geändertem HTML-Pfad oder mtime neu,<br/>sendet EstadoInterfaces (JSON Pointer RFC 6901) über ExecuteJavaScript(FunshiUI.actualizar)
        VIS->>CEF: actualizar() -> liest console.log('__funshi_salida__' + JSON) -> EstadoInterfaces::definirSalida
        VIS->>CEF: render(vista)
        CEF->>GPU: Falls OnPaint frameNuevo markiert hat: Swizzle BGRA->RGBA8 -> updateTexture2D()
    end

    MAIN->>RT: 5. Views entladen -> apagar() -> CefShutdown() (vor Zerstörung von ImGui/GL)
```

- **CEF-Ressourcen**: Beim Editor-Build (`CMakeLists.txt`, `POST_BUILD`) werden `libcef.so`/`libcef.dll`, `icudtl.dat`, `resources.pak`, `chrome_100_percent.pak`, `chrome_200_percent.pak` und `locales/` in das Verzeichnis der ausführbaren Datei kopiert, sodass die CEF-Bibliothek und ihre Ressourcen denselben Ordner teilen. `GameExporter` (`copiarRuntimeCef()`) kopiert diesen Satz, zusätzlich `v8_context_snapshot.bin`, `snapshot_blob.bin` und die vorhandenen EGL/GLES/SwiftShader-Bibliotheken, aus dem Editor-Ordner in die Ausgabe des exportierten Spiels.
- **Fallback und Android**: Ohne `FUNSHI_CEF` oder bei Fehlschlag von `CefInitialize` schaltet `WebUIRuntime` automatisch auf `BackendNullWebUI` (`"null"`) um. Unter Android delegiert `BackendAndroidWebView` (`"android_webview"`) an die native `WebView` von `MainActivity.kt` und empfängt JS-Ausgaben über `registrarSalidaDesdeJni()`.
