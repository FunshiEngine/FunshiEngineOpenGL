# Scripting, Eventos, Hilos, Mods, Red y WebUI — FunshiEngineOpenGL

**Español** · [English](ScriptingEventosYExtension.en.md) · [Português](ScriptingEventosYExtension.pt.md) · [Русский](ScriptingEventosYExtension.ru.md) · [Deutsch](ScriptingEventosYExtension.de.md) · [日本語](ScriptingEventosYExtension.ja.md)

Documentación técnica paso a paso del runtime de scripts multi-lenguaje (C++, Java, Kotlin, Rust), el contrato ABI `v0.0.45`, la reflexión, los eventos globales, `DatosPartida`, el sistema de hilos, los mods nativos `.fmod`, el subsistema de red UDP y el motor `WebUI`.

---

## 1. Arquitectura de `ScriptRuntime` y Contrato ABI (`Behaviour/`)

Ubicación: `src/Behaviour/{IScriptBehaviour,ComportamientoCargado,ScriptRuntime,ScriptGameObject*,ManifiestoScriptsPrecompilados}.{h,cpp}`, `src/Objetos/Componentes/Scripting/Script.*`.

```mermaid
graph TD
    COMP["Componente Script<br/>dllPath, nameClass, valores_, comportamiento_"]
    RT["ScriptRuntime (despachador estatico)<br/>Mapeo extension: .cpp/.java/.kt/.rs<br/>Propietario de TareasScript y hooks alSoltarScript"]
    ABI["Tablas POD C-ABI (append-only)<br/>versionApiTexto = '0.0.45' (versionRuntimeScript = 45)<br/>ApiScriptGameObject (version = 19)<br/>ScriptServices (version = 32)<br/>GuardiaHiloScript (SOLO_HILO_PRINCIPAL)"]
    MAN["ManifiestoScriptsPrecompilados<br/>scripts_bin/manifiesto.json (valida runtimeVersion)"]

    subgraph BACKENDS ["Implementaciones BackendScript"]
        BCPP["BackendCpp + CacheArtefactosCpp (FNV-1a + #include transitivos)"]
        BJAVA["BackendJava + ResolucionJdk + JVM/JNI + Cargador child-first"]
        BKOT["BackendKotlin (kotlinc + FunshiSdk.kt sobre JVM compartida)"]
        BRUS["BackendRust (rustc rlib + cdylib, ABI Rust v1, JSON fields)"]
    end

    COMP --> RT
    RT --> ABI
    RT --> MAN
    RT --> BACKENDS
```

### Contratos ABI, afinidad de hilo y mutaciones diferidas
- **Versionado**: `versionApiMayor = 0`, `versionApiMenor = 0`, `versionApiParche = 45` (`versionRuntimeScript = mayor*10000 + menor*100 + parche = 45`). Incluido en todas las claves de caché y en `ManifiestoScriptsPrecompilados`.
- **`ApiScriptGameObject` (v19)**: nombre, transform local/global, consola (thread-safe), `RigidBody` (velocidad horizontal/lineal/angular, salto, impulsos, torque, masa, gravedad, fricción, freeze, activo), `EmisorParticulas`, `Animador2D`/`SpriteRenderer`, `Material`/`Materiales` (difuso, emisión, opacidad, modo de transparencia + umbral de recorte alfa, `uvOffset`, `uvScale`, shader personalizado `.frag`/`.vert`), `AnimadorTransform`, `AnimadorEsqueletico` (root motion, huesos ocultos, sombras, transform de hueso), `SocketHueso`, `CameraComponent` (FOV, near/FOV primer plano), `Model` (capa dibujo, bounds locales, lectura y edición de vértices dinámicos en runtime), `Terreno` (altura, normal, hueco, capa dominante), máquina de estados de animación (`animSetBool/Int/Float`, `animTrigger`, `animEstadoActual`).
- **`ScriptServices` (v32)**: audio SFX (con bus, volumen y atenuación por handle), música, consultas de objetos (`objetoPorNombre/Id/Etiqueta`, `objetosPorNombre/Etiqueta` sin tope), teclado/ratón/gamepad/`MapaAccionesJuego`, gravedad global, mutaciones diferidas (`crearObjeto`, `destruirObjeto`, `clonarObjeto`, `agregarCollider*`, `agregarRigidBody`, `instanciarPrefab`), raycast con capas e ignorados, WebUI, UI nativa (botones, sliders, casillas, desplegables), `InterfazGrafica`, red UDP y `RedScripts`, cambio de escena y `DatosPartida` (incluyendo guardado en carpeta portable de usuario síncrono y asíncrono), `EventosScript`, `TareasScript`, `EfectosPantalla`, perfiles de calidad, `NavGrid2D` (`navHornear`, `navBuscarCamino`), `Ventana` (resolución, pantalla completa, VSync), escala de tiempo (`fijarEscalaTiempo`, `deltaTimeSinEscala`), `EstadoPantallaCarga` y `cerrarJuego`.
- **Guardia de hilo (`GuardiaHiloScript`)**: envuelve casi todas las entradas de `ApiScriptGameObject` y `ScriptServices` excepto `imprimirConsola` y las funciones `tarea*`/`esHiloPrincipal`; llamadas fuera del hilo principal se registran una vez y devuelven valores neutros.
- **Mutaciones diferidas**: altas, clonados (en RAM mediante `std::stringstream` en `ClonadorObjetos`), instanciación de prefabs (`Prefab::deserializarNodos`), componentes y bajas de objetos se encolan en `altasPendientes_`, `componentesPendientes_` y `bajasPendientes_` y se aplican al concluir la iteración de `GameScene::update` (`procesarPeticionesObjetos()`).

---

## 2. Reflexión y Serialización de Campos (`Behaviour/Reflection/`)

Ubicación: `src/Behaviour/Reflection/BehaviourReflection.{h,cpp}`, `BehaviourReflectionValores.cpp`.

- **17 tipos (`TagTipo`)**: `Entero`, `Flotante`, `Doble`, `Booleano`, `Texto`, `Vec3`, sus 6 variantes de arreglo (`Enteros..Vec3s`), `Grupo`, `Grupos`, `Objeto`, `Objetos` y `Componente`.
- **Macros C++**: `REFLECT_INICIO(CLASE)`, `REFLECT_CAMPO(M)`, `REFLECT_RANGO(M, MIN, MAX)`, `REFLECT_ARRAY(M)`, `REFLECT_COMPONENTE(M, TIPO)`, `REFLECT_GRUPO(M)`, `REFLECT_GRUPOS(M)`, `REFLECT_FIN`.
- **Serialización y alineación**: `guardarValoresCampos` / `cargarValoresCampos` validan todas las longitudes y profundidad con `LimitesSerializacion`. Al recargar un script, `alinearValores()` empareja valores previos por nombre contra los `DefCampo` actuales, aplica coerción segura entre escalares numéricos o `Texto -> Objeto`, y restituye el valor por defecto cuando cambia el tipo. Las referencias `Objeto` y `Componente` se persisten por nombre del dueño y se resuelven mediante ganchos inyectados por `GameScene`.

---

## 3. Flujo Paso a Paso de los 4 Backends de Scripting

### 3.1 `BackendCpp` y Caché Transitiva de `#include` (`CacheArtefactosCpp.h`)

```mermaid
flowchart TD
    S1["1. Android? -> dlopen directo libfunshi_script_&lt;stem&gt;.so desde nativeLibraryDir"]
    S2["2. Desktop: ManifiestoScriptsPrecompilados::buscarArtefacto('cpp', versionRuntimeScript)<br/>Si existe: reutiliza handle en modulosPrecompilados sin compilar"]
    S3["3. Clave de cache (CacheArtefactosCpp):<br/>hashBase = FNV1a64(canonical(fuente) | compilador | flags | runtimeVersion)<br/>versionHex = huellaVersionFuente(fuente, dirsInclude)<br/>(FNV1a64 recursivo del .cpp + todos los #include locales/SDK, max prof 32, max 256 archivos)"]
    S4["4. Mutex por artefacto lockCompilacion(ruta):<br/>Si artefactoDisponible + sidecars (.strict_ok/.warnings) cumplen opciones -> saltar compilacion"]
    S5["5. Compilar en tmp_&lt;id&gt;/modulo.&lt;ext&gt; via Proceso::ejecutar / ejecutarConBloque(vcvars64 UTF-16)<br/>GCC/Clang: -std=c++17 -shared -fPIC -O2 -fno-gnu-unique<br/>MSVC: /LD /std:c++17 /O2 /MD[d] /EHsc /EXPORT:FUNSHI_CREAR_COMPORTAMIENTO"]
    S6["6. Renombrar atomicamente a &lt;tmp&gt;/funshi_scripts/script_&lt;hashBase&gt;_&lt;versionHex&gt;.&lt;ext&gt;"]
    S7["7. Carga dinamica (mtxCargaDinamica): dlopen(RTLD_NOW|RTLD_LOCAL) / LoadLibraryA<br/>Resolver FUNSHI_CREAR_COMPORTAMIENTO -> conectarApi + servicios -> camposReflejados()<br/>registrarCarga(): incrementa refcount y limpia artefactos obsoletos sin referencias"]
    S8["8. Descarga segura:<br/>soltarScript() (cancela/espera TareasScript + limpia suscripciones) -> onStop -> delete instancia<br/>-> destruir ComportamientoCargado (std::function de DefCampo) -> dlclose/FreeLibrary -> registrarDescarga()"]

    S1 --> S2 --> S3 --> S4 --> S5 --> S6 --> S7 --> S8
```

### 3.2 `BackendJava`, `BackendKotlin` y `BackendRust`

| Backend | Detección de toolchain | Compilación y caché | Carga y reflexión |
|---|---|---|---|
| **`BackendJava`** (`FUNSHI_JAVA`) | `ResolucionJdk`: empareja `libjvm` y `javac` desde la **misma raíz JDK** (`FUNSHI_LIBJVM`, `<exe>/jre`, `Toolchains/jdk`, `JAVA_HOME`, registro/sistema) | Compila SDK embebido (`Comportamiento`, `Nativo`, `Cargador`, `Red`, `Escena`, `Partida`, `Eventos*`) en `<tmp>/funshi_scripts/java/runtime_<ver>/clases` | `JNI_CreateJavaVM` (o `adoptarJvmExterna` en Android ART), `RegisterNatives` (~180 métodos en `Nativo`), `Cargador` (`URLClassLoader` child-first cacheado por `clasesDir + clase + mtime`), reflexión vía `Class.getFields()` |
| **`BackendKotlin`** (`FUNSHI_JAVA`) | `ResolucionKotlin`: localiza `kotlinc` y `kotlin-stdlib.jar` (`FUNSHI_KOTLINC`, `Toolchains/kotlin`, `KOTLIN_HOME`, PATH) | Compila `FunshiSdk.kt` tras el SDK Java y luego el `.kt` con `kotlinc -cp <clasesDir> -d <clasesDir>` | Comparte JVM y `Cargador` vía `BackendJava`; reflexión incluye campos privados no sintéticos (`Class.getDeclaredFields()`, excluye `static` y `$`) |
| **`BackendRust`** | `ResolucionRust`: `FUNSHI_RUSTC`, `CARGO_HOME/bin`, `~/.cargo/bin`, `PATH` | Compila `SdkRustEmbebido` (`kVersionAbiRust = 1`) una vez a `libfunshi_sdk.rlib` y cada `.rs` a `cdylib` (`--extern funshi_sdk=...`) | `FUNSHI_DLOPEN`, valida `funshi_rs_version_abi() == 1`, resuelve `funshi_rs_{crear,destruir,iniciar,activar,desactivar,actualizar,detener,contacto,campos_json,inyectar_json}` |

---

## 4. Eventos Globales, `DatosPartida` e `Hilos` / `TareasScript`

Ubicación: `src/Behaviour/{EventosScript,AvisosEscenaScript,DatosPartida}.{h,cpp}`, `src/Hilos/{HiloActual,MotorHilos,TareasScript}.{h,cpp}`.

```mermaid
sequenceDiagram
    participant SCR as "Script (C++/Java/Kotlin/Rust)"
    participant EV as "EventosScript::global()"
    participant TS as "TareasScript (2 workers)"
    participant DP as "DatosPartida"
    participant GS as "GameScene::update (Hilo Principal)"

    SCR->>EV: suscribir / alColisionInicio / alPasoFijo (dueno = TareasScript::duenoActual())
    Note over EV: Eventos reservados del motor:<br/>ColisionInicio, ColisionPersistencia, ColisionFin,<br/>EscenaCargada, EscenaDescargada, PasoFijo<br/>Despacho FIFO por snapshot · tope recursion 16

    SCR->>TS: enSegundoPlano(trabajo, alTerminar) / despues(seg, fn)
    TS->>TS: worker ejecuta trabajo() con g_canceladaActual
    GS->>TS: procesar(dtJuego) en hilo principal
    TS->>SCR: dispara alTerminar / Despues / HiloPrincipal bajo DuenoEnCurso

    SCR->>DP: partidaGuardarEnUsuarioAsincrono(archivo)
    Note over DP: Serializa JSON en hilo principal -> escribe atomico (.tmp + rename)<br/>en MotorHilos::compartido() -> notifica en hilo principal via TareasScript

    Note over GS,TS: Al detener o recargar script: ScriptRuntime::soltarScript(instancia)<br/>1. tareas.detenerDe(instancia) espera workers en curso y ejecuta liberar()<br/>2. Cancela suscripciones en EventosScript, AvisosEscenaScript, DatosPartida y RedScripts
```

---

## 5. Sistema de Mods Nativos (`.fmod`) (`Mods/`)

Ubicación: `src/Mods/Api/{ApiMod.h,RegistroPanelesMods.*,ServiciosMods.*,DatosEscenaMods.*}`, `src/Mods/Formato/{ModVersion.*,ManifiestoMod.*,LectorZip.*}`, `src/Mods/Carga/{CargaDinamica.h,GestorMods.*,CargadorMods.*}`.

```mermaid
flowchart TD
    M1["1. GestorMods::descubrir(carpetas Motor y Proyecto)<br/>Escanea *.fmod ordenados por ruta"]
    M2["2. LectorZip::leerEntrada('ManifiestoMod.json') -> ManifiestoMod::parsear()<br/>esquemaVersion==1, id='Autor.Nombre', version semver, tipo='nativo', puntoEntrada"]
    M3["3. Validaciones de conjunto:<br/>- Rechaza todos los duplicados de id<br/>- Valida versionMotor (RangoVersion) contra FUNSHI_VERSION_STR<br/>- Rechaza conflictos declarados<br/>- Punto fijo de dependencias requeridas y versionMin"]
    M4["4. Orden topologico determinista de Kahn<br/>(Antes/requerida: dep -> mod; Despues: mod -> dep; empates por id alfabetico)<br/>Nodos restantes rechazados como ciclos"]
    M5["5. CargadorMods::cargar():<br/>Extrae a cache/mods/&lt;id&gt; si cambia sello (.funshi_sello = size:mtime:entry)<br/>LectorZip::extraerTodo() aplica anti-zip-slip en 2 pasadas (rutas + canonical prefix)"]
    M6["6. FUNSHI_DLOPEN + dlsym('funshi_mod_api')<br/>Valida 0 &lt; versionApi &lt;= versionApiMod (2) y version en offset 0 de ApiModServicios"]
    M7["7. fijarModEnEjecucion(id) -> IMod::init(tablaServicios()) -> limpiarModEnEjecucion()<br/>Si IMod::dibujar != nullptr registra panel 'Mod:&lt;id&gt;:__propio' en RegistroPanelesMods"]
    M8["8. Descarga en orden inverso: quitar paneles -> IMod::shutdown() -> FUNSHI_DLOPENCERRAR"]

    M1 --> M2 --> M3 --> M4 --> M5 --> M6 --> M7 --> M8
```

---

## 6. Subsistema de Red UDP y `RedScripts` (`Red/`)

Ubicación: `src/Red/{SocketUdp,ProtocoloRed,SesionRed,RedScripts}.{h,cpp}`.

```mermaid
sequenceDiagram
    participant CLI as "Cliente (RedScripts + SesionRed)"
    participant SRV as "Servidor (SesionRed + RedScripts)"

    Note over CLI,SRV: ProtocoloRed v3: Magic 'FNSH' (0x464E5348), cabecera 14B, max payload 1180B (total 1194B)
    CLI->>SRV: 1. HandshakeReq (version=3, idJuego)
    SRV-->>CLI: 2. Desafio (token SipHash-2-4 sin estado ligado a IP/puerto y ventana 10s)
    CLI->>SRV: 3. Respuesta (version, idJuego, desafio)
    SRV-->>CLI: 4. HandshakeAck (asigna peerId, max 16 clientes, token de desconexion 64-bit)

    Note over CLI,SRV: Capa aplicacion RedScripts (canal bit 1)
    SRV-->>CLI: 5. kBienvenida (u64 nonce)
    CLI->>SRV: 6. kEntrada (SipHash-2-4(clave, nonce) + hasta 256B datosEntrada)
    Note over SRV: Valida clave + disparo sincrono AvisoRed::PedirEntrada (expira a los 6s -> SinEntrada)
    SRV-->>CLI: 7. kAceptado -> dispara ConectarJugador

    Note over CLI,SRV: Datos: NoConfiable (<=1100B), Confiable y EnOrden (<=64KB en trozos de 1100B)<br/>Retransmision 0.14s · Ping 1.5s · Timeout 8s · EWMA RTT (0.875/0.125) y perdida<br/>Cambio de escena: SRV envia kEscena -> CLI responde kEscenaLista -> EscenaListaEnTodos<br/>DNS de hostnames corre en hilo separado; mensajes retenidos (max 4096) durante pausa o carga
```

---

## 7. Motor Embebido `WebUI` (`WebUI/`)

Ubicación: `src/WebUI/{IWebUIBackend.h,VistaWebUI.h,BackendNull.h,WebUIRuntime.*,BackendCef.*,BackendAndroidWebView.*,VistasWebUI.*,EstadoInterfaces.*,ColocacionInterfaz.*}`.

```mermaid
sequenceDiagram
    participant MAIN as "main.cpp / main_juego.cpp"
    participant RT as "WebUIRuntime"
    participant CEF as "BackendCefWebUI (C++20 pimpl)"
    participant VIS as "VistasWebUI + EstadoInterfaces"
    participant GPU as "OpenGL3Backend"

    MAIN->>RT: 1. ejecutarSubproceso(argc, argv) (primera linea de main)
    RT->>CEF: CefExecuteProcess() -> si >= 0 termina como subproceso Chromium
    MAIN->>RT: 2. inicializar(argc, argv) (tras crear contexto GL)
    RT->>CEF: CefInitialize (windowless_rendering=true, external_message_pump=true)

    loop Cada cuadro en hilo principal
        MAIN->>RT: 3. bombear() -> CefDoMessageLoopWork()
        MAIN->>VIS: 4. sincronizar(interfacesActivas)
        Note over VIS: Crea vistas nuevas, recarga si cambia ruta o mtime HTML,<br/>envia EstadoInterfaces (JSON Pointer RFC 6901) via ExecuteJavaScript(FunshiUI.actualizar)
        VIS->>CEF: actualizar() -> lee console.log('__funshi_salida__' + JSON) -> EstadoInterfaces::definirSalida
        VIS->>CEF: render(vista)
        CEF->>GPU: Si OnPaint marco frameNuevo: swizzle BGRA->RGBA8 -> updateTexture2D()
    end

    MAIN->>RT: 5. descargar vistas -> apagar() -> CefShutdown() (antes de destruir ImGui/GL)
```

- **Fallback y Android**: sin `FUNSHI_CEF` o ante fallo de `CefInitialize`, `WebUIRuntime` conmuta automáticamente a `BackendNullWebUI` (`"null"`). En Android, `BackendAndroidWebView` (`"android_webview"`) delega en el `WebView` nativo de `MainActivity.kt` y recibe salida JS mediante `registrarSalidaDesdeJni()`.
