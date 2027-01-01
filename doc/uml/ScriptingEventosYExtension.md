# Scripting, Eventos, Hilos, Mods, Red y WebUI — FunshiEngineOpenGL

**Español** · [English](ScriptingEventosYExtension.en.md) · [Português](ScriptingEventosYExtension.pt.md) · [Русский](ScriptingEventosYExtension.ru.md) · [Deutsch](ScriptingEventosYExtension.de.md) · [日本語](ScriptingEventosYExtension.ja.md)

Documentación técnica paso a paso del runtime de scripts multi-lenguaje (C++, Java, Kotlin, Rust), el contrato ABI `v0.0.45`, la reflexión, los eventos globales, `DatosPartida`, el sistema de hilos, los mods nativos `.fmod`, el subsistema de red UDP y el motor `WebUI`.

---

## 1. Arquitectura de `ScriptRuntime` y Contrato ABI (`Behaviour/`)

Ubicación: `src/Behaviour/{IScriptBehaviour,ComportamientoCargado}.h`, `src/Behaviour/{ScriptRuntime,ScriptGameObject*,ManifiestoScriptsPrecompilados}.{h,cpp}`, `src/Objetos/Componentes/Scripting/Script.*`.

```mermaid
flowchart TD
    COMP["Componente Script<br/>dllPath, nameClass, valores_, comportamiento_"]
    RT["ScriptRuntime (despachador estático)<br/>Mapeo por extensión: .cpp/.java/.kt/.rs<br/>Propietario de TareasScript y hooks alSoltarScript"]
    ABI["Tablas POD C-ABI (append-only)<br/>versionApiTexto = '0.0.45' (versionRuntimeScript = 45)<br/>ApiScriptGameObject (version = 19)<br/>ScriptServices (version = 32)<br/>GuardiaHiloScript (SOLO_HILO_PRINCIPAL)"]
    MAN["ManifiestoScriptsPrecompilados<br/>scripts_bin/manifiesto.json (valida runtimeVersion)"]

    subgraph BACKENDS ["Implementaciones BackendScript"]
        BCPP["BackendCpp + CacheArtefactosCpp (fnv1a64 + #include transitivos)"]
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
    S3["3. Clave de caché (CacheArtefactosCpp):<br/>hashBase = hex64(fnv1a64Texto(canonical(fuente) | compilador | flags | runtime=versionRuntimeScript))<br/>version = huellaVersionFuenteMemo(fuente, dirsInclude)<br/>(una huella por fuente en cada paso de CompiladorScriptsEscena, con SesionHuellas)<br/>(fnv1a64 recursivo del .cpp + todos los #include locales/SDK, profundidad máx. 32, máx. 256 archivos)"]
    S4["4. Mutex por artefacto lockCompilacion(ruta):<br/>Si artefactoDisponible + sidecars (.strict_ok/.warnings) cumplen opciones -> saltar compilación"]
    S5["5. Compilar en tmp_&lt;id&gt;/modulo.&lt;ext&gt; vía Proceso::ejecutar / ejecutarConBloque(vcvars64 UTF-16)<br/>GCC/Clang: -std=c++17 -shared -fPIC -O2 -fno-gnu-unique<br/>MSVC: /LD /std:c++17 /O2 /MD[d] /EHsc /EXPORT:FUNSHI_CREAR_COMPORTAMIENTO"]
    S6["6. Renombrar atómicamente a &lt;tmp&gt;/funshi_scripts/script_&lt;hashBase&gt;_&lt;version&gt;.&lt;ext&gt;"]
    S7["7. Carga dinámica (mtxCargaDinamica): dlopen(RTLD_NOW|RTLD_LOCAL) / LoadLibraryA<br/>Resolver FUNSHI_CREAR_COMPORTAMIENTO -> conectarApi + servicios -> camposReflejados()<br/>registrarCarga(): incrementa refcount y limpia artefactos obsoletos sin referencias"]
    S8["8. Descarga segura:<br/>soltarScript() (cancela/espera TareasScript + limpia suscripciones) -> onStop -> delete instancia<br/>-> destruir ComportamientoCargado (std::function de DefCampo) -> dlclose/FreeLibrary -> registrarDescarga()"]

    S1 --> S2 --> S3 --> S4 --> S5 --> S6 --> S7 --> S8
```

- **Criterio de recompilación**: depende solo del archivo. `BackendCpp::tieneArtefactoVigente()` y el paso 4 de `compilarYCargar()` comprueban que exista un artefacto no vacío (`artefactoDisponible()`) en la ruta `script_<hashBase>_<version>` o un artefacto precompilado en `ManifiestoScriptsPrecompilados`. Como `version` es la huella del contenido de la fuente y de sus `#include`, una fuente modificada produce otra ruta y se compila en un artefacto nuevo sin reescribir el existente.

### 3.2 `BackendJava`, `BackendKotlin` y `BackendRust`

| Backend | Detección de toolchain | Compilación y caché | Carga y reflexión |
|---|---|---|---|
| **`BackendJava`** (`FUNSHI_JAVA`) | `ResolucionJdk`: empareja `libjvm` y `javac` desde la **misma raíz JDK** (`FUNSHI_LIBJVM`, `<exe>/jre`, `Toolchains/jdk`, `JAVA_HOME`, registro/sistema) | Compila SDK embebido (`Comportamiento`, `Nativo`, `Cargador`, `Red`, `Escena`, `Partida`, `Eventos*`) en `<tmp>/funshi_scripts/java/runtime_<ver>/clases` | `JNI_CreateJavaVM` (o `adoptarJvmExterna` en Android ART), `RegisterNatives` (223 métodos en `Nativo`, `BackendJavaRegistro.cpp`), `Cargador` (subclase anónima de `ClassLoader`, child-first: `findClass` lee el `.class` de `clasesDir` y lo define con `defineClass`, y `loadClass` delega en el padre las clases del SDK y de la biblioteca estándar, y las que no están en `clasesDir`; cacheado por `clasesDir + clase + mtime` de la fuente), reflexión vía `Class.getFields()` |
| **`BackendKotlin`** (`FUNSHI_JAVA`) | `ResolucionKotlin`: localiza `kotlinc` y `kotlin-stdlib.jar` (`FUNSHI_KOTLINC`, `Toolchains/kotlin`, `KOTLIN_HOME`, PATH) | Compila `FunshiSdk.kt` tras el SDK Java y luego el `.kt` con `kotlinc -cp <clasesDir> -d <clasesDir>` | Comparte JVM y `Cargador` vía `BackendJava`; reflexión incluye campos privados no sintéticos (`Class.getDeclaredFields()`, excluye `static` y `$`) |
| **`BackendRust`** | `ResolucionRust`: `FUNSHI_RUSTC`, `CARGO_HOME/bin`, `~/.cargo/bin`, `PATH` | Compila `SdkRustEmbebido` (`kVersionAbiRust = 1`) una vez a `libfunshi_sdk.rlib` y cada `.rs` a `cdylib` (`--extern funshi_sdk=...`) | `FUNSHI_DLOPEN`, valida `funshi_rs_version_abi() == 1`, resuelve `funshi_rs_{crear,destruir,iniciar,activar,desactivar,actualizar,detener,contacto,campos_json,inyectar_json}` |

- **Resolución de herramientas en tiempo de ejecución**: las rutas que hornea CMake se usan solo como último recurso, después del override por variable de entorno y de las ubicaciones de la máquina. El compilador C++ (`compilador()` en `BackendCpp.cpp`, expuesto por `BackendCpp::compiladorRuta()`) aplica `CompilacionCpp::elegirCompilador()`: `FUNSHI_CXX`; luego `FUNSHI_CXX_COMPILER` horneado si existe en disco; luego `cl` si `vcvars64EnRaices(raicesVisualStudio())` encuentra un toolset de Visual Studio, o `g++`. `RutaCabecerasScript::resolver()` acepta `FUNSHI_SRC_DIR` o el valor horneado solo si existe como ruta absoluta, relativa al directorio de trabajo o relativa al ejecutable (`include` en el paquete instalado). `ResolucionJdk::conBibliotecaHorneada()` deriva la raíz del JDK de la biblioteca JVM horneada solo si el archivo existe y no se encontró antes una raíz en el sistema.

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

    SCR->>EV: suscribir / alColisionInicio / alPasoFijo (dueño = TareasScript::duenoActual())
    Note over EV: Eventos reservados del motor:<br/>ColisionInicio, ColisionPersistencia, ColisionFin,<br/>EscenaCargada, EscenaDescargada, PasoFijo<br/>Despacho FIFO por snapshot · tope de recursión 16

    SCR->>TS: enSegundoPlano(trabajo, alTerminar) / despues(seg, fn)
    TS->>TS: worker ejecuta trabajo() con g_canceladaActual
    GS->>TS: procesar(dtJuego) en hilo principal
    TS->>SCR: dispara alTerminar / Despues / HiloPrincipal bajo DuenoEnCurso

    SCR->>DP: partidaGuardarEnUsuarioAsincrono(archivo)
    Note over DP: Serializa JSON en hilo principal -> escribe atómico (.tmp + rename)<br/>en MotorHilos::compartido() -> notifica en hilo principal vía TareasScript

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
    M4["4. Orden topológico determinista de Kahn<br/>(Antes/requerida: dep -> mod; Despues: mod -> dep; empates por id alfabético)<br/>Nodos restantes rechazados como ciclos"]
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

    Note over CLI,SRV: ProtocoloRed v3: Magic 'FNSH' (0x464E5348), cabecera 14B, payload máx. 1180B (total 1194B)
    CLI->>SRV: 1. HandshakeReq (version=3, idJuego)
    SRV-->>CLI: 2. Desafio (token SipHash-2-4 sin estado, ligado a IP/puerto y ventana de 10s)
    CLI->>SRV: 3. Respuesta (version, idJuego, desafio)
    SRV-->>CLI: 4. HandshakeAck (asigna peerId, máx. 16 clientes, token de desconexión 64-bit)

    Note over CLI,SRV: Capa de aplicación RedScripts (canal bit 1)
    SRV-->>CLI: 5. kBienvenida (u64 nonce)
    CLI->>SRV: 6. kEntrada (SipHash-2-4(clave, nonce) + hasta 256B datosEntrada)
    Note over SRV: Valida clave + disparo síncrono AvisoRed::PedirEntrada (expira a los 6s -> SinEntrada)
    SRV-->>CLI: 7. kAceptado -> dispara ConectarJugador

    Note over CLI,SRV: Datos: NoConfiable (<=1100B), Confiable y EnOrden (<=64KB en trozos de 1100B)<br/>Retransmisión 0.14s · Ping 1.5s · Timeout 8s · EWMA RTT (0.875/0.125) y pérdida<br/>Cambio de escena: SRV envía kEscena -> CLI responde kEscenaLista -> EscenaListaEnTodos<br/>DNS de hostnames corre en hilo separado, mensajes retenidos (máx. 4096) durante pausa o carga
```

---

## 7. Motor Embebido `WebUI` (`WebUI/`)

Ubicación: `src/WebUI/{IWebUIBackend.h,VistaWebUI.h,BackendNull.h,WebUIRuntime.*,BackendCef.*,BackendAndroidWebView.*,VistasWebUI.*,EstadoInterfaces.*,ColocacionInterfaz.*}`.

```mermaid
sequenceDiagram
    participant MAIN as "MainArranque.cpp (editor) / main_juego.cpp (juego exportado)"
    participant RT as "WebUIRuntime"
    participant CEF as "BackendCefWebUI (C++20 pimpl)"
    participant VIS as "VistasWebUI + EstadoInterfaces"
    participant GPU as "OpenGL3Backend"

    MAIN->>RT: 1. ejecutarSubproceso(argc, argv) (primer paso del arranque, antes de log, ventana y GL)
    RT->>CEF: CefExecuteProcess() -> si >= 0 termina como subproceso Chromium
    MAIN->>RT: 2. inicializar(argc, argv) (editor: en prepararArranque(), antes de la ventana · juego exportado: tras crear el contexto GL)
    RT->>CEF: CefInitialize (windowless_rendering=true, external_message_pump=true)

    loop Cada cuadro en hilo principal
        MAIN->>RT: 3. bombear() -> CefDoMessageLoopWork()
        MAIN->>VIS: 4. sincronizar(interfaces, ...)
        Note over VIS: Crea vistas nuevas, recarga si cambia ruta o mtime HTML,<br/>envía EstadoInterfaces (JSON Pointer RFC 6901) vía ExecuteJavaScript(FunshiUI.actualizar)
        VIS->>CEF: actualizar() -> lee console.log('__funshi_salida__' + JSON) -> EstadoInterfaces::definirSalida
        VIS->>CEF: render(vista)
        CEF->>GPU: Si OnPaint marcó frameNuevo: swizzle BGRA->RGBA8 -> updateTexture2D()
    end

    MAIN->>RT: 5. descargar vistas -> apagar() -> CefShutdown() (antes de destruir ImGui/GL)
```

- **Recursos de CEF**: en el build del editor (`CMakeLists.txt`, `POST_BUILD`), `libcef.so`/`libcef.dll`, `icudtl.dat`, `resources.pak`, `chrome_100_percent.pak`, `chrome_200_percent.pak` y `locales/` se copian en el directorio del ejecutable, de modo que la biblioteca de CEF y sus recursos comparten carpeta. `GameExporter` (`copiarRuntimeCef()`) copia ese conjunto, más `v8_context_snapshot.bin`, `snapshot_blob.bin` y las bibliotecas de EGL/GLES/SwiftShader presentes, desde la carpeta del editor a la salida del juego exportado.
- **Fallback y Android**: sin `FUNSHI_CEF` o ante fallo de `CefInitialize`, `WebUIRuntime` conmuta automáticamente a `BackendNullWebUI` (`"null"`). En Android, `BackendAndroidWebView` (`"android_webview"`) delega en el `WebView` nativo de `MainActivity.kt` y recibe salida JS mediante `registrarSalidaDesdeJni()`.
