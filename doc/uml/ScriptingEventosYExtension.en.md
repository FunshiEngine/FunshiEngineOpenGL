# Scripting, Events, Threading, Mods, Networking, and WebUI — FunshiEngineOpenGL

[Español](ScriptingEventosYExtension.md) · **English** · [Português](ScriptingEventosYExtension.pt.md) · [Русский](ScriptingEventosYExtension.ru.md) · [Deutsch](ScriptingEventosYExtension.de.md) · [日本語](ScriptingEventosYExtension.ja.md)

Step-by-step technical documentation of the multi-language scripting runtime (C++, Java, Kotlin, Rust), the `v0.0.45` ABI contract, reflection, global events, `DatosPartida`, the threading system, native `.fmod` mods, the UDP networking subsystem, and the `WebUI` engine.

---

## 1. `ScriptRuntime` Architecture and ABI Contract (`Behaviour/`)

Location: `src/Behaviour/{IScriptBehaviour,ComportamientoCargado}.h`, `src/Behaviour/{ScriptRuntime,ScriptGameObject*,ManifiestoScriptsPrecompilados}.{h,cpp}`, `src/Objetos/Componentes/Scripting/Script.*`.

```mermaid
flowchart TD
    COMP["Script Component<br/>dllPath, nameClass, valores_, comportamiento_"]
    RT["ScriptRuntime (static dispatcher)<br/>Extension mapping: .cpp/.java/.kt/.rs<br/>Owner of TareasScript and alSoltarScript hooks"]
    ABI["POD C-ABI Tables (append-only)<br/>versionApiTexto = '0.0.45' (versionRuntimeScript = 45)<br/>ApiScriptGameObject (version = 19)<br/>ScriptServices (version = 32)<br/>GuardiaHiloScript (SOLO_HILO_PRINCIPAL)"]
    MAN["ManifiestoScriptsPrecompilados<br/>scripts_bin/manifiesto.json (validates runtimeVersion)"]

    subgraph BACKENDS ["BackendScript Implementations"]
        BCPP["BackendCpp + CacheArtefactosCpp (fnv1a64 + transitive #include)"]
        BJAVA["BackendJava + ResolucionJdk + JVM/JNI + child-first Cargador"]
        BKOT["BackendKotlin (kotlinc + FunshiSdk.kt on shared JVM)"]
        BRUS["BackendRust (rustc rlib + cdylib, Rust ABI v1, JSON fields)"]
    end

    COMP --> RT
    RT --> ABI
    RT --> MAN
    RT --> BACKENDS
```

### ABI contracts, thread affinity, and deferred mutations
- **Versioning**: `versionApiMayor = 0`, `versionApiMenor = 0`, `versionApiParche = 45` (`versionRuntimeScript = mayor*10000 + menor*100 + parche = 45`). Included in all cache keys and in `ManifiestoScriptsPrecompilados`.
- **`ApiScriptGameObject` (v19)**: name, local/global transform, console (thread-safe), `RigidBody` (horizontal/linear/angular velocity, jump, impulses, torque, mass, gravity, friction, freeze, active), `EmisorParticulas`, `Animador2D`/`SpriteRenderer`, `Material`/`Materiales` (diffuse, emission, opacity, transparency mode + alpha cutoff, `uvOffset`, `uvScale`, per-material `.frag`/`.vert` custom shader), `AnimadorTransform`, `AnimadorEsqueletico` (root motion, hidden bones, shadows, bone transform), `SocketHueso`, `CameraComponent` (FOV, foreground near/FOV), `Model` (draw layer, local bounds, runtime dynamic vertex read/write), `Terreno` (height, normal, hole, dominant layer), animation state machine (`animSetBool/Int/Float`, `animTrigger`, `animEstadoActual`).
- **`ScriptServices` (v32)**: SFX audio (with bus, volume, and per-handle attenuation), music, object queries (`objetoPorNombre/Id/Etiqueta`, unbounded `objetosPorNombre/Etiqueta`), keyboard/mouse/gamepad/`MapaAccionesJuego`, global gravity, deferred mutations (`crearObjeto`, `destruirObjeto`, `clonarObjeto`, `agregarCollider*`, `agregarRigidBody`, `instanciarPrefab`), raycast with layers and ignored objects, WebUI, native UI (buttons, sliders, checkboxes, dropdowns), `InterfazGrafica`, UDP networking and `RedScripts`, scene switching and `DatosPartida` (including synchronous and asynchronous saving in the portable user folder), `EventosScript`, `TareasScript`, `EfectosPantalla`, quality profiles, `NavGrid2D` (`navHornear`, `navBuscarCamino`), `Ventana` (resolution, fullscreen, VSync), time scale (`fijarEscalaTiempo`, `deltaTimeSinEscala`), `EstadoPantallaCarga`, and `cerrarJuego`.
- **Thread guard (`GuardiaHiloScript`)**: wraps nearly all entries of `ApiScriptGameObject` and `ScriptServices` except `imprimirConsola` and the `tarea*`/`esHiloPrincipal` functions; off-main-thread calls are logged once and return neutral values.
- **Deferred mutations**: object creations, in-memory clones (`std::stringstream` in `ClonadorObjetos`), prefab instantiations (`Prefab::deserializarNodos`), component additions, and deletions are queued in `altasPendientes_`, `componentesPendientes_`, and `bajasPendientes_` and applied at the end of the `GameScene::update` iteration (`procesarPeticionesObjetos()`).

---

## 2. Reflection and Field Serialization (`Behaviour/Reflection/`)

Location: `src/Behaviour/Reflection/BehaviourReflection.{h,cpp}`, `BehaviourReflectionValores.cpp`.

- **17 types (`TagTipo`)**: `Entero`, `Flotante`, `Doble`, `Booleano`, `Texto`, `Vec3`, their 6 array variants (`Enteros..Vec3s`), `Grupo`, `Grupos`, `Objeto`, `Objetos`, and `Componente`.
- **C++ macros**: `REFLECT_INICIO(CLASE)`, `REFLECT_CAMPO(M)`, `REFLECT_RANGO(M, MIN, MAX)`, `REFLECT_ARRAY(M)`, `REFLECT_COMPONENTE(M, TIPO)`, `REFLECT_GRUPO(M)`, `REFLECT_GRUPOS(M)`, `REFLECT_FIN`.
- **Serialization and alignment**: `guardarValoresCampos` / `cargarValoresCampos` validate all lengths and depth against `LimitesSerializacion`. On script reload, `alinearValores()` matches previous values by name against the current `DefCampo` definitions, applies safe coercion between numeric scalars or `Texto -> Objeto`, and restores the default value when a field's type changes. `Objeto` and `Componente` references are persisted by owner name and resolved through hooks injected by `GameScene`.

---

## 3. Step-by-Step Flow of the 4 Scripting Backends

### 3.1 `BackendCpp` and Transitive `#include` Cache (`CacheArtefactosCpp.h`)

```mermaid
flowchart TD
    S1["1. Android? -> direct dlopen libfunshi_script_&lt;stem&gt;.so from nativeLibraryDir"]
    S2["2. Desktop: ManifiestoScriptsPrecompilados::buscarArtefacto('cpp', versionRuntimeScript)<br/>If present: reuses handle in modulosPrecompilados without compiling"]
    S3["3. Cache key (CacheArtefactosCpp):<br/>hashBase = hex64(fnv1a64Texto(canonical(fuente) | compiler | flags | runtime=versionRuntimeScript))<br/>version = huellaVersionFuenteMemo(fuente, dirsInclude)<br/>(one fingerprint per source in each CompiladorScriptsEscena step, with SesionHuellas)<br/>(recursive fnv1a64 of .cpp + all local/SDK #includes, max depth 32, max 256 files)"]
    S4["4. Per-artifact mutex lockCompilacion(ruta):<br/>If artefactoDisponible + sidecars (.strict_ok/.warnings) satisfy options -> skip compilation"]
    S5["5. Compile into tmp_&lt;id&gt;/modulo.&lt;ext&gt; via Proceso::ejecutar / ejecutarConBloque(vcvars64 UTF-16)<br/>GCC/Clang: -std=c++17 -shared -fPIC -O2 -fno-gnu-unique<br/>MSVC: /LD /std:c++17 /O2 /MD[d] /EHsc /EXPORT:FUNSHI_CREAR_COMPORTAMIENTO"]
    S6["6. Atomically rename to &lt;tmp&gt;/funshi_scripts/script_&lt;hashBase&gt;_&lt;version&gt;.&lt;ext&gt;"]
    S7["7. Dynamic load (mtxCargaDinamica): dlopen(RTLD_NOW|RTLD_LOCAL) / LoadLibraryA<br/>Resolve FUNSHI_CREAR_COMPORTAMIENTO -> connect api + servicios -> camposReflejados()<br/>registrarCarga(): increments refcount and cleans unreferenced stale artifacts"]
    S8["8. Safe unload:<br/>soltarScript() (cancels/awaits TareasScript + clears subscriptions) -> onStop -> delete instance<br/>-> destroy ComportamientoCargado (DefCampo std::function) -> dlclose/FreeLibrary -> registrarDescarga()"]

    S1 --> S2 --> S3 --> S4 --> S5 --> S6 --> S7 --> S8
```

- **Recompilation criterion**: depends only on the file. `BackendCpp::tieneArtefactoVigente()` and step 4 of `compilarYCargar()` check that a non-empty artifact exists (`artefactoDisponible()`) at the `script_<hashBase>_<version>` path or that a precompiled artifact exists in `ManifiestoScriptsPrecompilados`. Since `version` is the fingerprint of the content of the source and its `#include`s, a modified source produces a different path and is compiled into a new artifact without overwriting the existing one.

### 3.2 `BackendJava`, `BackendKotlin`, and `BackendRust`

| Backend | Toolchain detection | Compilation and caching | Loading and reflection |
|---|---|---|---|
| **`BackendJava`** (`FUNSHI_JAVA`) | `ResolucionJdk`: pairs `libjvm` and `javac` from the **same JDK root** (`FUNSHI_LIBJVM`, `<exe>/jre`, `Toolchains/jdk`, `JAVA_HOME`, registry/system) | Compiles embedded SDK (`Comportamiento`, `Nativo`, `Cargador`, `Red`, `Escena`, `Partida`, `Eventos*`) into `<tmp>/funshi_scripts/java/runtime_<ver>/clases` | `JNI_CreateJavaVM` (or `adoptarJvmExterna` on Android ART), `RegisterNatives` (223 methods on `Nativo`, `BackendJavaRegistro.cpp`), `Cargador` (anonymous `ClassLoader` subclass, child-first: `findClass` reads the `.class` from `clasesDir` and defines it with `defineClass`, and `loadClass` delegates to the parent the SDK and standard library classes, and those not in `clasesDir`; cached by `clasesDir + clase + mtime` of the source), reflection via `Class.getFields()` |
| **`BackendKotlin`** (`FUNSHI_JAVA`) | `ResolucionKotlin`: locates `kotlinc` and `kotlin-stdlib.jar` (`FUNSHI_KOTLINC`, `Toolchains/kotlin`, `KOTLIN_HOME`, PATH) | Compiles `FunshiSdk.kt` after the Java SDK and then the `.kt` with `kotlinc -cp <clasesDir> -d <clasesDir>` | Shares JVM and `Cargador` via `BackendJava`; reflection includes non-synthetic private fields (`Class.getDeclaredFields()`, excluding `static` and `$`) |
| **`BackendRust`** | `ResolucionRust`: `FUNSHI_RUSTC`, `CARGO_HOME/bin`, `~/.cargo/bin`, `PATH` | Compiles `SdkRustEmbebido` (`kVersionAbiRust = 1`) once into `libfunshi_sdk.rlib` and each `.rs` into `cdylib` (`--extern funshi_sdk=...`) | `FUNSHI_DLOPEN`, validates `funshi_rs_version_abi() == 1`, resolves `funshi_rs_{crear,destruir,iniciar,activar,desactivar,actualizar,detener,contacto,campos_json,inyectar_json}` |

- **Runtime tool resolution**: the paths baked in by CMake are used only as a last resort, after the environment variable override and the machine's locations. The C++ compiler (`compilador()` in `BackendCpp.cpp`, exposed by `BackendCpp::compiladorRuta()`) applies `CompilacionCpp::elegirCompilador()`: `FUNSHI_CXX`; then the baked `FUNSHI_CXX_COMPILER` if it exists on disk; then `cl` if `vcvars64EnRaices(raicesVisualStudio())` finds a Visual Studio toolset, or `g++`. `RutaCabecerasScript::resolver()` accepts `FUNSHI_SRC_DIR` or the baked value only if it exists as an absolute path, relative to the working directory, or relative to the executable (`include` in the installed package). `ResolucionJdk::conBibliotecaHorneada()` derives the JDK root from the baked JVM library only if the file exists and no system root was found before.

---

## 4. Global Events, `DatosPartida`, and `Hilos` / `TareasScript`

Location: `src/Behaviour/{EventosScript,AvisosEscenaScript,DatosPartida}.{h,cpp}`, `src/Hilos/{HiloActual,MotorHilos,TareasScript}.{h,cpp}`.

```mermaid
sequenceDiagram
    participant SCR as "Script (C++/Java/Kotlin/Rust)"
    participant EV as "EventosScript::global()"
    participant TS as "TareasScript (2 workers)"
    participant DP as "DatosPartida"
    participant GS as "GameScene::update (Main Thread)"

    SCR->>EV: suscribir / alColisionInicio / alPasoFijo (owner = TareasScript::duenoActual())
    Note over EV: Engine-reserved events:<br/>ColisionInicio, ColisionPersistencia, ColisionFin,<br/>EscenaCargada, EscenaDescargada, PasoFijo<br/>Snapshot FIFO dispatch · recursion cap 16

    SCR->>TS: enSegundoPlano(trabajo, alTerminar) / despues(seg, fn)
    TS->>TS: worker executes trabajo() with g_canceladaActual
    GS->>TS: procesar(dtJuego) on main thread
    TS->>SCR: fires alTerminar / Despues / HiloPrincipal under DuenoEnCurso

    SCR->>DP: partidaGuardarEnUsuarioAsincrono(archivo)
    Note over DP: Serializes JSON on main thread -> atomic write (.tmp + rename)<br/>on MotorHilos::compartido() -> notifies on main thread via TareasScript

    Note over GS,TS: On script stop or reload: ScriptRuntime::soltarScript(instancia)<br/>1. tareas.detenerDe(instancia) awaits active workers and runs liberar()<br/>2. Cancels subscriptions in EventosScript, AvisosEscenaScript, DatosPartida, and RedScripts
```

---

## 5. Native Mod System (`.fmod`) (`Mods/`)

Location: `src/Mods/Api/{ApiMod.h,RegistroPanelesMods.*,ServiciosMods.*,DatosEscenaMods.*}`, `src/Mods/Formato/{ModVersion.*,ManifiestoMod.*,LectorZip.*}`, `src/Mods/Carga/{CargaDinamica.h,GestorMods.*,CargadorMods.*}`.

```mermaid
flowchart TD
    M1["1. GestorMods::descubrir(Motor and Project folders)<br/>Scans *.fmod sorted by path"]
    M2["2. LectorZip::leerEntrada('ManifiestoMod.json') -> ManifiestoMod::parsear()<br/>esquemaVersion==1, id='Autor.Nombre', semver version, tipo='nativo', puntoEntrada"]
    M3["3. Set-level validations:<br/>- Rejects all duplicate ids<br/>- Validates versionMotor (RangoVersion) against FUNSHI_VERSION_STR<br/>- Rejects declared conflicts<br/>- Fixed-point resolution of required dependencies and versionMin"]
    M4["4. Deterministic Kahn topological sort<br/>(Antes/required: dep -> mod; Despues: mod -> dep; ties broken alphabetically by id)<br/>Remaining nodes rejected as cycles"]
    M5["5. CargadorMods::cargar():<br/>Extracts to cache/mods/&lt;id&gt; if stamp changes (.funshi_sello = size:mtime:entry)<br/>LectorZip::extraerTodo() enforces 2-pass anti-zip-slip (paths + canonical prefix)"]
    M6["6. FUNSHI_DLOPEN + dlsym('funshi_mod_api')<br/>Validates 0 &lt; versionApi &lt;= versionApiMod (2) and version at offset 0 of ApiModServicios"]
    M7["7. fijarModEnEjecucion(id) -> IMod::init(tablaServicios()) -> limpiarModEnEjecucion()<br/>If IMod::dibujar != nullptr registers panel 'Mod:&lt;id&gt;:__propio' in RegistroPanelesMods"]
    M8["8. Unload in reverse order: remove panels -> IMod::shutdown() -> FUNSHI_DLOPENCERRAR"]

    M1 --> M2 --> M3 --> M4 --> M5 --> M6 --> M7 --> M8
```

---

## 6. UDP Networking Subsystem and `RedScripts` (`Red/`)

Location: `src/Red/{SocketUdp,ProtocoloRed,SesionRed,RedScripts}.{h,cpp}`.

```mermaid
sequenceDiagram
    participant CLI as "Client (RedScripts + SesionRed)"
    participant SRV as "Server (SesionRed + RedScripts)"

    Note over CLI,SRV: ProtocoloRed v3: Magic 'FNSH' (0x464E5348), 14B header, max payload 1180B (1194B total)
    CLI->>SRV: 1. HandshakeReq (version=3, idJuego)
    SRV-->>CLI: 2. Desafio (stateless SipHash-2-4 token bound to IP/port and 10s window)
    CLI->>SRV: 3. Respuesta (version, idJuego, desafio)
    SRV-->>CLI: 4. HandshakeAck (assigns peerId, max 16 clients, 64-bit disconnect token)

    Note over CLI,SRV: RedScripts application layer (channel bit 1)
    SRV-->>CLI: 5. kBienvenida (u64 nonce)
    CLI->>SRV: 6. kEntrada (SipHash-2-4(clave, nonce) + up to 256B datosEntrada)
    Note over SRV: Validates key + synchronous AvisoRed::PedirEntrada (expires at 6s -> SinEntrada)
    SRV-->>CLI: 7. kAceptado -> triggers ConectarJugador

    Note over CLI,SRV: Data: NoConfiable (<=1100B), Confiable and EnOrden (<=64KB in 1100B chunks)<br/>Retransmit 0.14s · Ping 1.5s · Timeout 8s · EWMA RTT (0.875/0.125) and packet loss<br/>Scene switch: SRV sends kEscena -> CLI replies kEscenaLista -> EscenaListaEnTodos<br/>Hostname DNS runs on a separate thread, messages buffered (max 4096) during pause or loading
```

---

## 7. Embedded `WebUI` Engine (`WebUI/`)

Location: `src/WebUI/{IWebUIBackend.h,VistaWebUI.h,BackendNull.h,WebUIRuntime.*,BackendCef.*,BackendAndroidWebView.*,VistasWebUI.*,EstadoInterfaces.*,ColocacionInterfaz.*}`.

```mermaid
sequenceDiagram
    participant MAIN as "MainArranque.cpp (editor) / main_juego.cpp (exported game)"
    participant RT as "WebUIRuntime"
    participant CEF as "BackendCefWebUI (C++20 pimpl)"
    participant VIS as "VistasWebUI + EstadoInterfaces"
    participant GPU as "OpenGL3Backend"

    MAIN->>RT: 1. ejecutarSubproceso(argc, argv) (first startup step, before log, window, and GL)
    RT->>CEF: CefExecuteProcess() -> if >= 0 exits as Chromium subprocess
    MAIN->>RT: 2. inicializar(argc, argv) (editor: in prepararArranque(), before the window · exported game: after creating the GL context)
    RT->>CEF: CefInitialize (windowless_rendering=true, external_message_pump=true)

    loop Each frame on main thread
        MAIN->>RT: 3. bombear() -> CefDoMessageLoopWork()
        MAIN->>VIS: 4. sincronizar(interfaces, ...)
        Note over VIS: Creates new views, reloads if HTML path or mtime changes,<br/>pushes EstadoInterfaces (RFC 6901 JSON Pointer) via ExecuteJavaScript(FunshiUI.actualizar)
        VIS->>CEF: actualizar() -> reads console.log('__funshi_salida__' + JSON) -> EstadoInterfaces::definirSalida
        VIS->>CEF: render(vista)
        CEF->>GPU: If OnPaint flagged frameNuevo: swizzle BGRA->RGBA8 -> updateTexture2D()
    end

    MAIN->>RT: 5. unload views -> apagar() -> CefShutdown() (before destroying ImGui/GL)
```

- **CEF resources**: in the editor build (`CMakeLists.txt`, `POST_BUILD`), `libcef.so`/`libcef.dll`, `icudtl.dat`, `resources.pak`, `chrome_100_percent.pak`, `chrome_200_percent.pak`, and `locales/` are copied into the executable's directory, so the CEF library and its resources share a folder. `GameExporter` (`copiarRuntimeCef()`) copies that set, plus `v8_context_snapshot.bin`, `snapshot_blob.bin`, and the EGL/GLES/SwiftShader libraries present, from the editor's folder to the exported game's output.
- **Fallback and Android**: without `FUNSHI_CEF` or if `CefInitialize` fails, `WebUIRuntime` automatically switches to `BackendNullWebUI` (`"null"`). On Android, `BackendAndroidWebView` (`"android_webview"`) delegates to `MainActivity.kt`'s native `WebView` and receives JS output via `registrarSalidaDesdeJni()`.
