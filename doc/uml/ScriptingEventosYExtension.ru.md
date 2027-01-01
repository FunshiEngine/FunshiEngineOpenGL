# Скриптинг, события, потоки, моды, сеть и WebUI — FunshiEngineOpenGL

[Español](ScriptingEventosYExtension.md) · [English](ScriptingEventosYExtension.en.md) · [Português](ScriptingEventosYExtension.pt.md) · **Русский** · [Deutsch](ScriptingEventosYExtension.de.md) · [日本語](ScriptingEventosYExtension.ja.md)

Пошаговая техническая документация мультиязычного рантайма скриптов (C++, Java, Kotlin, Rust), ABI-контракта `v0.0.45`, рефлексии, глобальных событий, `DatosPartida`, системы потоков, нативных модов `.fmod`, подсистемы UDP-сети и движка `WebUI`.

---

## 1. Архитектура `ScriptRuntime` и ABI-контракт (`Behaviour/`)

Расположение: `src/Behaviour/{IScriptBehaviour,ComportamientoCargado}.h`, `src/Behaviour/{ScriptRuntime,ScriptGameObject*,ManifiestoScriptsPrecompilados}.{h,cpp}`, `src/Objetos/Componentes/Scripting/Script.*`.

```mermaid
flowchart TD
    COMP["Компонент Script<br/>dllPath, nameClass, valores_, comportamiento_"]
    RT["ScriptRuntime (статический диспетчер)<br/>Сопоставление по расширению: .cpp/.java/.kt/.rs<br/>Владелец TareasScript и хуков alSoltarScript"]
    ABI["Таблицы POD C-ABI (append-only)<br/>versionApiTexto = '0.0.45' (versionRuntimeScript = 45)<br/>ApiScriptGameObject (version = 19)<br/>ScriptServices (version = 32)<br/>GuardiaHiloScript (SOLO_HILO_PRINCIPAL)"]
    MAN["ManifiestoScriptsPrecompilados<br/>scripts_bin/manifiesto.json (проверяет runtimeVersion)"]

    subgraph BACKENDS ["Реализации BackendScript"]
        BCPP["BackendCpp + CacheArtefactosCpp (fnv1a64 + транзитивные #include)"]
        BJAVA["BackendJava + ResolucionJdk + JVM/JNI + Загрузчик child-first"]
        BKOT["BackendKotlin (kotlinc + FunshiSdk.kt поверх общей JVM)"]
        BRUS["BackendRust (rustc rlib + cdylib, Rust ABI v1, JSON fields)"]
    end

    COMP --> RT
    RT --> ABI
    RT --> MAN
    RT --> BACKENDS
```

### ABI-контракты, привязка к потоку и отложенные изменения
- **Версионирование**: `versionApiMayor = 0`, `versionApiMenor = 0`, `versionApiParche = 45` (`versionRuntimeScript = mayor*10000 + menor*100 + parche = 45`). Включается во все ключи кэша и в `ManifiestoScriptsPrecompilados`.
- **`ApiScriptGameObject` (v19)**: имя, локальный/глобальный transform, консоль (потокобезопасная), `RigidBody` (горизонтальная/линейная/угловая скорость, прыжок, импульсы, крутящий момент, масса, гравитация, трение, заморозка, активность), `EmisorParticulas`, `Animador2D`/`SpriteRenderer`, `Material`/`Materiales` (диффузный цвет, эмиссия, непрозрачность, режим прозрачности + порог альфа-отсечения, `uvOffset`, `uvScale`, пользовательский `.frag`/`.vert`-шейдер), `AnimadorTransform`, `AnimadorEsqueletico` (root motion, скрытые кости, тени, трансформация кости), `SocketHueso`, `CameraComponent` (FOV, near/FOV переднего плана), `Model` (слой отрисовки, локальные границы, чтение и изменение вершин динамического меша в рантайме), `Terreno` (высота, нормаль, отверстие, доминирующий слой), конечный автомат анимации (`animSetBool/Int/Float`, `animTrigger`, `animEstadoActual`).
- **`ScriptServices` (v32)**: SFX-аудио (с шиной, громкостью и затуханием по handle), музыка, запросы объектов (`objetoPorNombre/Id/Etiqueta`, `objetosPorNombre/Etiqueta` без ограничения), клавиатура/мышь/геймпад/`MapaAccionesJuego`, глобальная гравитация, отложенные изменения (`crearObjeto`, `destruirObjeto`, `clonarObjeto`, `agregarCollider*`, `agregarRigidBody`, `instanciarPrefab`), рейкаст со слоями и исключениями, WebUI, нативный UI (кнопки, слайдеры, флажки, выпадающие списки), `InterfazGrafica`, UDP-сеть и `RedScripts`, смена сцены и `DatosPartida` (включая синхронное и асинхронное сохранение в переносимую пользовательскую папку), `EventosScript`, `TareasScript`, `EfectosPantalla`, профили качества, `NavGrid2D` (`navHornear`, `navBuscarCamino`), `Ventana` (разрешение, полноэкранный режим, VSync), масштаб времени (`fijarEscalaTiempo`, `deltaTimeSinEscala`), `EstadoPantallaCarga` и `cerrarJuego`.
- **Страж потока (`GuardiaHiloScript`)**: оборачивает почти все точки входа `ApiScriptGameObject` и `ScriptServices`, кроме `imprimirConsola` и функций `tarea*`/`esHiloPrincipal`; вызовы из стороннего потока фиксируются в логе один раз и возвращают нейтральные значения.
- **Отложенные изменения**: создание, клонирование в памяти (`std::stringstream` в `ClonadorObjetos`), инстанцирование префабов (`Prefab::deserializarNodos`), добавление компонентов и удаление объектов помещаются в очереди `altasPendientes_`, `componentesPendientes_` и `bajasPendientes_` и применяются по завершении итерации `GameScene::update` (`procesarPeticionesObjetos()`).

---

## 2. Рефлексия и сериализация полей (`Behaviour/Reflection/`)

Расположение: `src/Behaviour/Reflection/BehaviourReflection.{h,cpp}`, `BehaviourReflectionValores.cpp`.

- **17 типов (`TagTipo`)**: `Entero`, `Flotante`, `Doble`, `Booleano`, `Texto`, `Vec3`, их 6 массивных вариантов (`Enteros..Vec3s`), `Grupo`, `Grupos`, `Objeto`, `Objetos` и `Componente`.
- **Макросы C++**: `REFLECT_INICIO(CLASE)`, `REFLECT_CAMPO(M)`, `REFLECT_RANGO(M, MIN, MAX)`, `REFLECT_ARRAY(M)`, `REFLECT_COMPONENTE(M, TIPO)`, `REFLECT_GRUPO(M)`, `REFLECT_GRUPOS(M)`, `REFLECT_FIN`.
- **Сериализация и выравнивание**: `guardarValoresCampos` / `cargarValoresCampos` проверяют все длины и глубину вложенности через `LimitesSerializacion`. При перезагрузке скрипта `alinearValores()` сопоставляет прежние значения по имени с текущими `DefCampo`, выполняет безопасное приведение между числовыми скалярами или `Texto -> Objeto` и возвращает значение по умолчанию при смене типа. Ссылки `Objeto` и `Componente` сохраняются по имени владельца и разрешаются через хуки, внедряемые `GameScene`.

---

## 3. Пошаговый поток 4 бэкендов скриптинга

### 3.1 `BackendCpp` и транзитивный кэш `#include` (`CacheArtefactosCpp.h`)

```mermaid
flowchart TD
    S1["1. Android? -> прямой dlopen libfunshi_script_&lt;stem&gt;.so из nativeLibraryDir"]
    S2["2. Desktop: ManifiestoScriptsPrecompilados::buscarArtefacto('cpp', versionRuntimeScript)<br/>Если найден: переиспользует handle в modulosPrecompilados без компиляции"]
    S3["3. Ключ кэша (CacheArtefactosCpp):<br/>hashBase = hex64(fnv1a64Texto(canonical(fuente) | компилятор | флаги | runtime=versionRuntimeScript))<br/>version = huellaVersionFuenteMemo(fuente, dirsInclude)<br/>(один отпечаток на исходник за каждый шаг CompiladorScriptsEscena, через SesionHuellas)<br/>(рекурсивный fnv1a64 для .cpp + всех локальных/SDK #include, макс. глубина 32, макс. 256 файлов)"]
    S4["4. Мьютекс на артефакт lockCompilacion(ruta):<br/>Если artefactoDisponible + sidecar-файлы (.strict_ok/.warnings) соответствуют опциям -> пропуск компиляции"]
    S5["5. Компиляция в tmp_&lt;id&gt;/modulo.&lt;ext&gt; через Proceso::ejecutar / ejecutarConBloque(vcvars64 UTF-16)<br/>GCC/Clang: -std=c++17 -shared -fPIC -O2 -fno-gnu-unique<br/>MSVC: /LD /std:c++17 /O2 /MD[d] /EHsc /EXPORT:FUNSHI_CREAR_COMPORTAMIENTO"]
    S6["6. Атомарное переименование в &lt;tmp&gt;/funshi_scripts/script_&lt;hashBase&gt;_&lt;version&gt;.&lt;ext&gt;"]
    S7["7. Динамическая загрузка (mtxCargaDinamica): dlopen(RTLD_NOW|RTLD_LOCAL) / LoadLibraryA<br/>Разрешение FUNSHI_CREAR_COMPORTAMIENTO -> conectarApi + servicios -> camposReflejados()<br/>registrarCarga(): увеличивает счётчик ссылок и удаляет устаревшие неиспользуемые артефакты"]
    S8["8. Безопасная выгрузка:<br/>soltarScript() (отменяет/ждёт TareasScript + очищает подписки) -> onStop -> delete экземпляра<br/>-> уничтожение ComportamientoCargado (std::function из DefCampo) -> dlclose/FreeLibrary -> registrarDescarga()"]

    S1 --> S2 --> S3 --> S4 --> S5 --> S6 --> S7 --> S8
```

- **Критерий перекомпиляции**: зависит только от файла. `BackendCpp::tieneArtefactoVigente()` и шаг 4 в `compilarYCargar()` проверяют наличие непустого артефакта (`artefactoDisponible()`) по пути `script_<hashBase>_<version>` или предкомпилированного артефакта в `ManifiestoScriptsPrecompilados`. Поскольку `version` — это отпечаток содержимого исходника и его `#include`, изменённый исходник даёт другой путь и компилируется в новый артефакт без перезаписи существующего.

### 3.2 `BackendJava`, `BackendKotlin` и `BackendRust`

| Бэкенд | Обнаружение тулчейна | Компиляция и кэш | Загрузка и рефлексия |
|---|---|---|---|
| **`BackendJava`** (`FUNSHI_JAVA`) | `ResolucionJdk`: подбирает `libjvm` и `javac` из **одного корня JDK** (`FUNSHI_LIBJVM`, `<exe>/jre`, `Toolchains/jdk`, `JAVA_HOME`, реестр/система) | Компилирует встроенный SDK (`Comportamiento`, `Nativo`, `Cargador`, `Red`, `Escena`, `Partida`, `Eventos*`) в `<tmp>/funshi_scripts/java/runtime_<ver>/clases` | `JNI_CreateJavaVM` (или `adoptarJvmExterna` в Android ART), `RegisterNatives` (223 метода в `Nativo`, `BackendJavaRegistro.cpp`), `Cargador` (анонимный подкласс `ClassLoader`, child-first: `findClass` читает `.class` из `clasesDir` и определяет его через `defineClass`, а `loadClass` делегирует родителю классы SDK и стандартной библиотеки, а также те, которых нет в `clasesDir`; кэшируется по `clasesDir + clase + mtime` исходника), рефлексия через `Class.getFields()` |
| **`BackendKotlin`** (`FUNSHI_JAVA`) | `ResolucionKotlin`: находит `kotlinc` и `kotlin-stdlib.jar` (`FUNSHI_KOTLINC`, `Toolchains/kotlin`, `KOTLIN_HOME`, PATH) | Компилирует `FunshiSdk.kt` вслед за Java SDK, а затем `.kt` командой `kotlinc -cp <clasesDir> -d <clasesDir>` | Разделяет JVM и `Cargador` через `BackendJava`; рефлексия включает несинтетические приватные поля (`Class.getDeclaredFields()`, исключая `static` и `$`) |
| **`BackendRust`** | `ResolucionRust`: `FUNSHI_RUSTC`, `CARGO_HOME/bin`, `~/.cargo/bin`, `PATH` | Однократно компилирует `SdkRustEmbebido` (`kVersionAbiRust = 1`) в `libfunshi_sdk.rlib`, а каждый `.rs` — в `cdylib` (`--extern funshi_sdk=...`) | `FUNSHI_DLOPEN`, проверяет `funshi_rs_version_abi() == 1`, разрешает `funshi_rs_{crear,destruir,iniciar,activar,desactivar,actualizar,detener,contacto,campos_json,inyectar_json}` |

- **Разрешение инструментов во время выполнения**: пути, зашитые CMake, используются только в крайнем случае — после переопределения переменной окружения и расположений на машине. Компилятор C++ (`compilador()` в `BackendCpp.cpp`, доступный через `BackendCpp::compiladorRuta()`) применяет `CompilacionCpp::elegirCompilador()`: `FUNSHI_CXX`; затем зашитый `FUNSHI_CXX_COMPILER`, если он существует на диске; затем `cl`, если `vcvars64EnRaices(raicesVisualStudio())` находит набор инструментов Visual Studio, иначе `g++`. `RutaCabecerasScript::resolver()` принимает `FUNSHI_SRC_DIR` или зашитое значение, только если оно существует как абсолютный путь, путь относительно рабочего каталога или относительно исполняемого файла (`include` в установленном пакете). `ResolucionJdk::conBibliotecaHorneada()` выводит корень JDK из зашитой библиотеки JVM, только если файл существует и ранее в системе не был найден другой корень.

---

## 4. Глобальные события, `DatosPartida` и `Hilos` / `TareasScript`

Расположение: `src/Behaviour/{EventosScript,AvisosEscenaScript,DatosPartida}.{h,cpp}`, `src/Hilos/{HiloActual,MotorHilos,TareasScript}.{h,cpp}`.

```mermaid
sequenceDiagram
    participant SCR as "Скрипт (C++/Java/Kotlin/Rust)"
    participant EV as "EventosScript::global()"
    participant TS as "TareasScript (2 воркера)"
    participant DP as "DatosPartida"
    participant GS as "GameScene::update (Главный поток)"

    SCR->>EV: suscribir / alColisionInicio / alPasoFijo (владелец = TareasScript::duenoActual())
    Note over EV: Зарезервированные события движка:<br/>ColisionInicio, ColisionPersistencia, ColisionFin,<br/>EscenaCargada, EscenaDescargada, PasoFijo<br/>Доставка FIFO по снимку · предел рекурсии 16

    SCR->>TS: enSegundoPlano(trabajo, alTerminar) / despues(seg, fn)
    TS->>TS: воркер выполняет trabajo() с g_canceladaActual
    GS->>TS: procesar(dtJuego) в главном потоке
    TS->>SCR: вызывает alTerminar / Despues / HiloPrincipal под DuenoEnCurso

    SCR->>DP: partidaGuardarEnUsuarioAsincrono(archivo)
    Note over DP: Сериализует JSON в главном потоке -> атомарная запись (.tmp + rename)<br/>в MotorHilos::compartido() -> уведомляет в главном потоке через TareasScript

    Note over GS,TS: При остановке или перезагрузке скрипта: ScriptRuntime::soltarScript(instancia)<br/>1. tareas.detenerDe(instancia) ждёт текущих воркеров и вызывает liberar()<br/>2. Отменяет подписки в EventosScript, AvisosEscenaScript, DatosPartida и RedScripts
```

---

## 5. Система нативных модов (`.fmod`) (`Mods/`)

Расположение: `src/Mods/Api/{ApiMod.h,RegistroPanelesMods.*,ServiciosMods.*,DatosEscenaMods.*}`, `src/Mods/Formato/{ModVersion.*,ManifiestoMod.*,LectorZip.*}`, `src/Mods/Carga/{CargaDinamica.h,GestorMods.*,CargadorMods.*}`.

```mermaid
flowchart TD
    M1["1. GestorMods::descubrir(каталоги Motor и Proyecto)<br/>Сканирует *.fmod, отсортированные по пути"]
    M2["2. LectorZip::leerEntrada('ManifiestoMod.json') -> ManifiestoMod::parsear()<br/>esquemaVersion==1, id='Autor.Nombre', версия semver, tipo='nativo', puntoEntrada"]
    M3["3. Проверки набора:<br/>- Отклоняет все дубликаты id<br/>- Проверяет versionMotor (RangoVersion) против FUNSHI_VERSION_STR<br/>- Отклоняет объявленные конфликты<br/>- Неподвижная точка обязательных зависимостей и versionMin"]
    M4["4. Детерминированная топологическая сортировка Кана<br/>(Antes/обязательная: dep -> mod; Despues: mod -> dep; ничьи по алфавиту id)<br/>Оставшиеся узлы отклоняются как циклы"]
    M5["5. CargadorMods::cargar():<br/>Распаковывает в cache/mods/&lt;id&gt; при смене штампа (.funshi_sello = size:mtime:entry)<br/>LectorZip::extraerTodo() применяет защиту anti-zip-slip в 2 прохода (пути + canonical prefix)"]
    M6["6. FUNSHI_DLOPEN + dlsym('funshi_mod_api')<br/>Проверяет 0 &lt; versionApi &lt;= versionApiMod (2) и version по смещению 0 в ApiModServicios"]
    M7["7. fijarModEnEjecucion(id) -> IMod::init(tablaServicios()) -> limpiarModEnEjecucion()<br/>Если IMod::dibujar != nullptr, регистрирует панель 'Mod:&lt;id&gt;:__propio' в RegistroPanelesMods"]
    M8["8. Выгрузка в обратном порядке: удалить панели -> IMod::shutdown() -> FUNSHI_DLOPENCERRAR"]

    M1 --> M2 --> M3 --> M4 --> M5 --> M6 --> M7 --> M8
```

---

## 6. Подсистема UDP-сети и `RedScripts` (`Red/`)

Расположение: `src/Red/{SocketUdp,ProtocoloRed,SesionRed,RedScripts}.{h,cpp}`.

```mermaid
sequenceDiagram
    participant CLI as "Клиент (RedScripts + SesionRed)"
    participant SRV as "Сервер (SesionRed + RedScripts)"

    Note over CLI,SRV: ProtocoloRed v3: Magic 'FNSH' (0x464E5348), заголовок 14Б, макс. payload 1180Б (итого 1194Б)
    CLI->>SRV: 1. HandshakeReq (version=3, idJuego)
    SRV-->>CLI: 2. Desafio (stateless-токен SipHash-2-4, привязанный к IP/порту и окну 10с)
    CLI->>SRV: 3. Respuesta (version, idJuego, desafio)
    SRV-->>CLI: 4. HandshakeAck (назначает peerId, макс. 16 клиентов, 64-битный токен отключения)

    Note over CLI,SRV: Прикладной слой RedScripts (бит канала 1)
    SRV-->>CLI: 5. kBienvenida (u64 nonce)
    CLI->>SRV: 6. kEntrada (SipHash-2-4(clave, nonce) + до 256Б datosEntrada)
    Note over SRV: Проверяет ключ + синхронный вызов AvisoRed::PedirEntrada (таймаут 6с -> SinEntrada)
    SRV-->>CLI: 7. kAceptado -> вызывает ConectarJugador

    Note over CLI,SRV: Данные: NoConfiable (<=1100Б), Confiable и EnOrden (<=64КБ фрагментами по 1100Б)<br/>Повторная передача 0.14с · Ping 1.5с · Таймаут 8с · EWMA RTT (0.875/0.125) и потери<br/>Смена сцены: SRV шлёт kEscena -> CLI отвечает kEscenaLista -> EscenaListaEnTodos<br/>DNS имён хостов выполняется в отдельном потоке, сообщения удерживаются (макс. 4096) при паузе или загрузке
```

---

## 7. Встроенный движок `WebUI` (`WebUI/`)

Расположение: `src/WebUI/{IWebUIBackend.h,VistaWebUI.h,BackendNull.h,WebUIRuntime.*,BackendCef.*,BackendAndroidWebView.*,VistasWebUI.*,EstadoInterfaces.*,ColocacionInterfaz.*}`.

```mermaid
sequenceDiagram
    participant MAIN as "MainArranque.cpp (редактор) / main_juego.cpp (экспортированная игра)"
    participant RT as "WebUIRuntime"
    participant CEF as "BackendCefWebUI (C++20 pimpl)"
    participant VIS as "VistasWebUI + EstadoInterfaces"
    participant GPU as "OpenGL3Backend"

    MAIN->>RT: 1. ejecutarSubproceso(argc, argv) (первый шаг запуска, до лога, окна и GL)
    RT->>CEF: CefExecuteProcess() -> если >= 0, завершается как подпроцесс Chromium
    MAIN->>RT: 2. inicializar(argc, argv) (редактор: в prepararArranque(), до создания окна · экспортированная игра: после создания контекста GL)
    RT->>CEF: CefInitialize (windowless_rendering=true, external_message_pump=true)

    loop Каждый кадр в главном потоке
        MAIN->>RT: 3. bombear() -> CefDoMessageLoopWork()
        MAIN->>VIS: 4. sincronizar(interfaces, ...)
        Note over VIS: Создаёт новые представления, перезагружает при смене пути или mtime HTML,<br/>отправляет EstadoInterfaces (JSON Pointer RFC 6901) через ExecuteJavaScript(FunshiUI.actualizar)
        VIS->>CEF: actualizar() -> читает console.log('__funshi_salida__' + JSON) -> EstadoInterfaces::definirSalida
        VIS->>CEF: render(vista)
        CEF->>GPU: Если OnPaint выставил frameNuevo: swizzle BGRA->RGBA8 -> updateTexture2D()
    end

    MAIN->>RT: 5. выгрузить представления -> apagar() -> CefShutdown() (до уничтожения ImGui/GL)
```

- **Файлы ресурсов CEF**: при сборке редактора (`CMakeLists.txt`, `POST_BUILD`) `libcef.so`/`libcef.dll`, `icudtl.dat`, `resources.pak`, `chrome_100_percent.pak`, `chrome_200_percent.pak` и `locales/` копируются в каталог исполняемого файла, так что библиотека CEF и её ресурсы находятся в одной папке. `GameExporter` (`copiarRuntimeCef()`) копирует этот набор, а также `v8_context_snapshot.bin`, `snapshot_blob.bin` и имеющиеся библиотеки EGL/GLES/SwiftShader, из папки редактора в выходной каталог экспортированной игры.
- **Откат и Android**: без `FUNSHI_CEF` или при сбое `CefInitialize` система `WebUIRuntime` автоматически переключается на `BackendNullWebUI` (`"null"`). На Android `BackendAndroidWebView` (`"android_webview"`) делегирует работу нативному `WebView` из `MainActivity.kt` и получает вывод JS через `registrarSalidaDesdeJni()`.
