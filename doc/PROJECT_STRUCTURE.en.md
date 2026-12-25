# Project structure and relationships

[Español](PROJECT_STRUCTURE.md) · **English** · [Português](PROJECT_STRUCTURE.pt.md) · [Русский](PROJECT_STRUCTURE.ru.md) · [Deutsch](PROJECT_STRUCTURE.de.md) · [日本語](PROJECT_STRUCTURE.ja.md)

## 1. Overview

`FunshiEngineGL` is a 3D graphics editor/engine in C++17. The executable
combines:

- Window and OpenGL 3.3 **core** context through GLFW.
- Rendering with a single modern pipeline: models use `MeshRenderer`
  (VBO/VAO + shaders) and lines a GPU batch with a pixel-width shader. There is
  no immediate mode left (`glBegin/glEnd`), nor compatibility matrices, nor
  fixed-function materials or lights. The grid is a component (`Grid`) in an
  independent pass that no longer uses display lists; light/camera markers and
  collider gizmos are drawn with the same line pipeline. The three axes (X red,
  Y green, Z blue) have a single base color across the whole scene —the axis
  guide's, which the gizmo uses as a reference— and the grid and the guide
  adjust it for contrast against the color beneath them.
- Editor interface with Dear ImGui and gizmos with ImGuizmo.
- Entity hierarchy based on the project's own linked trees.
- Physics simulation through Bullet Physics behind a decoupled facade.
- 3D model loading through Assimp.
- Binary pre-order scene serialization (full hierarchy).
- EventBus for decoupled notifications between subsystems.
- Explicit state machine (`ApplicationStateMachine`).
- Project file browser with its own facade and change watching.
- Editor configuration persisted in JSON (`EditorConfig`).
- Shared asset cache (CPU meshes and images) through Flyweight
  (`AssetManager` / `TextureManager`).
- Dynamic scripts (`.so`/`.dll`) with `SerializeField`-style reflection and hot
  reload (`ScriptRuntime` + C++/Java backends) on top of `IScriptBehaviour`.
- The project's own generic data structures and exception hierarchy.

The **editor's** entry point is `FunshiEngineGL/src/main.cpp`. The entry point
of **exported games** is `FunshiEngineGL/src/Runtime/main_juego.cpp` (without
editor code: GUIManager, MenuGUI, panels). The build configuration is in
`FunshiEngineGL/CMakeLists.txt`, which is the only supported build: CMake
generates the Visual Studio solution inside the build directory of your choice
(for example `FunshiEngineGL/build-win/FunshiEngineGL.sln`), so there are no
hand-maintained Visual Studio projects in the repository. The headless tests
live in `tests/` and the CI in `.github/workflows/ci.yml`.

`funshi_diagnostics_core` is a shared library inside the engine; it does not
depend on ImGui and any front end that speaks its format can consume it.

`Throwable` stores the message it is thrown with and returns it in `what()`,
also when the exception is caught as `std::exception`; `RuntimeException`
keeps the stack trace and the exception type. The boundaries that decide a
failure is reportable send it to `RegistroDiagnosticos`; the exception's
constructor does not register automatically because some exceptions are used
for internal control flow. The registry keeps a bounded in-memory window for
Status and persists events in JSON Lines so that an invocation outside the
editor can query the same history. Each project has its own log
(`Proyects/<P>/Memory/Diagnosticos/diagnosticos.jsonl`, with the "Clear log"
backup next to it): when entering a project the registry switches files
(`usarProyecto`) and the status console shows only that log; without a
project the global one is used (`<data>/logs/FunshiEngineGL_diagnosticos.jsonl`).
The GUI does not own the registry and the diagnostics module does not depend
on ImGui. Publishers accept an explicit registry instance for isolated tests;
production calls use the shared global instance.
`SceneSerializer::load` returns `false` if the reconstruction ends up partial
or fails. A new scene without an index is created empty without registering an
error; corrupt indexes produce warnings, and objects that cannot be read
produce errors with their identifier and path.
`Modelos3D` publishes `AssetManager`'s typed errors to the same registry; the
path key avoids repeating the event when the cache hands back the failure
again.
`Script::cargarSiNecesario` publishes each build/load failure as
`SCRIPT_LOAD_FAILED` and keeps the message in the component for its contextual
view. Repeating the query of a failed attempt does not generate another event;
a new attempt is registered again. The registry can be injected into the
component for isolated tests.
The C++ and Java backends contain callback exceptions within their execution
boundary, keep the first failure in `ComportamientoCargado` and publish it as
`SCRIPT_CALLBACK_FAILED`; the behavior stays disabled until it is reloaded.

The editor's terminal is made of `GUI/Terminal/TerminalInterface` and
`Terminal/TerminalSession`. The first is a persistent window registered in
`GUIManager`, the Windows menu and the dock; the session launches a shell
inside the project's fixed directory and delivers its output through a reader
thread that drains until the pseudo-terminal closes (including the output
emitted when the shell ends, which `TerminalInterface` always processes, not
only while the session is active). The Windows backend uses ConPTY and the
POSIX one uses `forkpty` with the master in non-blocking mode; the session does
not reuse `Proceso`, which is synchronous and does not expose an interactive
terminal.
`TerminalEmulator` keeps the VT grid, cursor, common ANSI attributes, alternate
screen and answers to cursor queries; `TerminalInterface` translates cells and
keys to ImGui. UTF-8 input is sent to the pseudo-terminal. The emulation covers
the usual set of control sequences, without extensions such as true-color/256
colors, mouse or clipboard.

---

## 2. Relevant file tree

The directories generated by the build (`build/`, `build_temp/`), editor
temporary files (`*.swp`, `*.swo`) and the internal contents of third-party
dependencies are omitted.

```text
FunshiEngineGL/                          ← raíz del repo
├── README.md                            ← visión general, build, ejecución y enlaces a la documentación
├── doc/                                 ← documentación del proyecto
│   ├── PROJECT_STRUCTURE.md             ← este documento
│   ├── MANUAL_DE_USO.md                 ← manual de usuario (editor + scripting C++/Java)
│   ├── CAMARAS_VISTAS_PREVIAS.md        ← cámaras componente + vistas previas
│   ├── ARQUITECTURA_ESTADOS_GUI.md      ← estados/menú/GUI internas (diseño + Fases 1-3)
│   ├── DocuTecnicoBugs.md               ← registro técnico de bugs (patrón, síntomas, fix)
│   └── FLUJO_DE_RAMAS.md                ← convención de ramas (develop/test/staging/release)
├── Skills/                              ← convenciones para agentes de código
│   ├── Arquitectura/Arquitectura.md     ← reglas de arquitectura y memoria de trabajo
│   ├── Plan/Plan_De_Trabajo.md          ← convenciones del código y flujo de trabajo
│   ├── Plan/Depuracion.md               ← pruebas, depuración y orden por dependencia
│   └── Repositorio/Repositorio.md       ← comandos esenciales y ejecución del editor
├── .github/workflows/ci.yml             ← CI: engine en Ubuntu y en Windows (MSVC) + pruebas headless
├── .github/workflows/release.yml        ← instaladores Qt IFW (.run) e Inno (.exe) por tag
├── .github/workflows/windows-release.yml← setup.exe de Windows, solo a mano
├── .gitignore / .gitattributes
├── tests/                               ← suites headless (CTest), una por sistema
│   ├── FileManagerTests.cpp             ← headless del explorador de archivos
│   ├── ImportarProyectoTests.cpp        ← headless de "Importar proyecto" (copiar a
│   │                                      Proyects/ un proyecto externo, con o sin
│   │                                      nombre nuevo; no deja nada a medias)
│   ├── ImportarArchivosTests.cpp        ← headless de la importación de archivos del
│   │                                      sistema (no pisar, carpetas recursivas y los
│   │                                      parsers del portapapeles: uri-list y DROPFILES)
│   ├── EditorConfigTests.cpp            ← headless de la configuración JSON
│   ├── EditorEventBusTests.cpp          ← headless del canal tipado de GUI (Fase 2)
│   ├── MenuModelTests.cpp               ← headless del modelo del menú (Fase 3)
│   ├── AssetManagerTests.cpp            ← caché Flyweight de meshes (AssetPath/Mesh)
│   ├── TextureManagerTests.cpp          ← caché Flyweight de imágenes (TextureManager)
│   ├── EstructurasTests.cpp             ← listas, árboles, heaps y ordenamiento propios
│   ├── ScriptsTests.cpp                 ← reflexión SerializeField + round-trip binario
│   ├── ScriptsRuntimeTests.cpp          ← BackendCpp end-to-end (compila y dlopen un .so)
│   ├── ScriptsJavaTests.cpp             ← BackendJava end-to-end (solo con FUNSHI_JAVA)
│   ├── AudioEngineTests.cpp             ← AudioEngine con NullAudioBackend (por ruta)
│   ├── MusicaTests.cpp                  ← GestorMusica: lista ordenada, fundido y repetición
│   ├── SceneSerializationTests.cpp      ← round-trip de escena + nombres por defecto
│   ├── SerializacionTests.cpp           ← lectura de datos serializados (formatos y tamaños)
│   ├── ModelSerializationTests.cpp      ← round-trip binario del componente Model
│   ├── RenderingTests.cpp               ← geometría de líneas (LineBuilder) y guía de eje
│   ├── EditorInputTests.cpp             ← separación entre el input del editor y la interfaz
│   ├── ProcesoTests.cpp                 ← runner de procesos sin shell (argv, log, entorno)
│   ├── HilosTests.cpp                   ← pool de hilos del motor
│   ├── BarraProgresoTextoTests.cpp      ← formato de la barra de progreso en texto
│   ├── DiagnosticRegistryTests.cpp       ← registro de diagnósticos del motor
│   ├── ComandosTests.cpp                ← undo/redo del patrón Command
│   ├── CatalogoComponentesTests.cpp     ← catálogo declarativo de componentes
│   ├── IconosComponentesTests.cpp       ← iconos de componente (regla y catálogo)
│   ├── MallaRegionesTests.cpp           ← regiones con material propio de una malla
│   ├── MaterialesRegionesTests.cpp      ← materiales por región
│   ├── Primitivas3DTests.cpp            ← primitivas 3D generadas en CPU
│   ├── PreviewMaterialTests.cpp         ← vista previa de un material
│   ├── IluminacionTests.cpp             ← recogida y estado de las luces de la escena
│   ├── SombrasTests.cpp                 ← mapas de sombras
│   ├── ShadersTests.cpp                 ← sistema de shaders
│   ├── TemaEditorTests.cpp              ← TemaEditor (perfil de apariencia del editor)
│   ├── WidgetsTests.cpp                 ← controles del editor y logica de sus paneles
│   ├── RotacionEulerTests.cpp           ← rotacion del Transform en grados de Euler
│   ├── PrefabTests.cpp                  ← prefabs: guardar → instanciar → round-trip
│   ├── TilemapTests.cpp                 ← tileset (JSON estilo Tiled) y componente Tilemap
│   ├── InterfaceComponentTests.cpp      ← round-trip binario del InterfaceComponent
│   ├── InterfacesJuegoTests.cpp         ← recolección de interfaces (HUD) de la escena
│   ├── WebUIRuntimeTests.cpp            ← runtime de interfaces web
│   ├── ManifiestoAssetsTests.cpp        ← núcleo del manifiesto de assets de la escena
│   ├── OrquestadorEstadoTests.cpp       ← orquestador de estados de la GUI
│   ├── ExportacionTests.cpp             ← exportación del juego standalone
│   ├── TerminalEmulatorTests.cpp        ← emulador de terminal (ANSI, rejilla, scrollback)
│   ├── TerminalSessionTests.cpp         ← E/S real del pseudo-terminal
│   ├── ModsTests.cpp                    ← núcleo del sistema de mods (semver, manifiesto, ZIP)
│   ├── ModsTestPlugin.cpp               ← plugin binario de prueba que carga ModsTests
│   └── TempPruebas.h                    ← carpeta temporal por prueba (limpieza al salir)
└── FunshiEngineGL/                      ← proyecto CMake principal
    ├── CMakeLists.txt                   ← GLOB de fuentes, dependencias, sanitizers,
    │                                      pruebas (CTest), opción BUILD_ENGINE y la
    │                                      versión del producto (FUNSHI_VERSION, variable
    │                                      de caché: la de project() y la del
    │                                      VERSIONINFO del .exe salen de ahí; el
    │                                      workflow la fija con -DFUNSHI_VERSION al
    │                                      publicar por tag). Backend gráfico (IRenderBackend),
    │                                      backend audio (IAudioBackend), backend físico
    │                                      (IPhysicsBackend) y backends de scripts (C++/Java)
    │                                      siguen patrón Strategy.
    ├── Imagenes/                        ← íconos del explorador (cpp, cubo, file, folder, hpp)
    ├── Fuentes/                         ← Noto Sans y Noto Sans JP (OFL 1.1, licencias y
    │                                       LEEME.md al lado); las carga FuentesEditor
    ├── ImGuizmo/                        ← dependencia integrada (ImGuizmo.cpp/.h, etc.)
    ├── External/nlohmann/json.hpp       ← nlohmann/json vendoriado (EditorConfig)
    ├── External/miniz/                   ← miniz 3.0.2 vendoriado (módulos separados;
    │                                       lectura/escritura de ZIP de los .fmod)
    ├── External/stb_image/              ← stb_image vendoriado (decodificador de
    │                                       imágenes; su implementación va en una
    │                                       unidad propia, no en un módulo del motor)

    └── src/
        ├── main.cpp                     ← composition root: ventanas, callbacks, bucle, config
        ├── EngineTime.h / EngineTime.cpp← delta time y limitador de FPS
        ├── Ventana.h / Ventana.cpp      ← inicialización GLFW y contexto 3.3 core
        ├── Assets/                      ← caché Flyweight compartida (meshes e imágenes)
        │   ├── AssetManager.h/.cpp      ← registro de AssetPath→Mesh (loader inyectable)
        │   ├── TextureManager.h/.cpp    ← registro de AssetPath→Image (loader inyectable)
        │   ├── Tileset.h/.cpp           ← parseo de tilesets estilo Tiled (image, grilla,
        │   │                                margin/spacing, flag solid) y UV por tile
        │   ├── AssetPath.h / Image.h    ← rutas normalizadas y metadatos de imagen
        │   ├── AssetException.h / TextureException.h ← errores de carga con mensaje y ruta
        │   ├── Mesh.h/.cpp              ← geometría CPU (vértices, normales, índices) y
        │   │                              regiones con material propio (rango de índices
        │   │                              y nombre del material del archivo)
        │   ├── AssimpMeshLoader.*       ← loader Assimp→Mesh (conserva el material de
        │   │                              cada sub-malla como región)
        │   ├── Primitivas2D.h            ← quad 2D unitario (CPU puro, testeable)
        │   ├── Primitivas3D.h            ← esfera UV (CPU puro, testeable): es la
        │   │                              muestra con la que el editor enseña un material
        │   └── StbImageLoader.*         ← loader stb_image→Image (solo engine) +
        │                                   `dimensiones()`: lee la cabecera del
        │                                   archivo sin decodificar; el volteo
        │                                   vertical se hace sobre la imagen
        │                                   decodificada (no con el estado global
        │                                   de la librería)
        ├── Audio/                       ← audio del motor (backend inyectable)
        │   ├── AudioEngine.h/.cpp       ← fachada thread-safe (cola de comandos + hilo)
        │   ├── ExtensionesAudio.h       ← extensiones de audio comparadas normalizadas
        │   ├── IAudioBackend.h          ← contrato Strategy del backend de audio
        │   ├── IMusicaBackend.h         ← contrato del backend de música (pista, bus, fundido)
        │   ├── GestorMusica.h/.cpp      ← reproductor de música (fundido cruzado, bus, playlist)
        │   ├── MiniAudioBackend.*       ← backend concreto (miniaudio vendoriado)
        │   ├── NullAudioBackend.h       ← backend nulo para pruebas headless
        ├── Behaviour/
        │   ├── IScriptBehaviour.h       ← interfaz de scripts (onStart/onUpdate/onStop, campos)
        │   ├── ScriptGameObject.*       ← tablas versionadas de GameObject y servicios
        │   │                                (audio, teclado, mouse y movimiento físico)
        │   ├── ScriptRuntime.*          ← registro de backends, compilación y hot reload
        │   ├── ComportamientoCargado.h  ← instancia compilada (módulo + campos)
        │   ├── RedScript.h / EscenaScript.h ← C++ SDK for networking, scenes and game data
        │   ├── AvisosEscenaScript.*     ← scene load/unload notifications for scripts
        │   ├── DatosPartida.*           ← game data (carried across scenes; save/load)
        │   ├── Backends/
        │   │   ├── BackendScript.h      ← interfaz de backend (C++/Java)
        │   │   ├── BackendCpp.*         ← compila .cpp→.so/.dll y lo carga (dlopen)
        │   │   ├── RutaCabecerasScript.h ← resuelve include/ junto al ejecutable o la ruta del checkout
        │   │   ├── ResolucionJdk.h    ← empareja libjvm y javac de una misma raíz de JDK
        │   │   └── BackendJava.*        ← Java vía JNI/JVM dinámico (solo con FUNSHI_JAVA)
        │   └── Reflection/
        │       └── BehaviourReflection.* ← reflexión, macros SerializeField y serialización
        │                                    de valores de script
        ├── Configuracion/
        │   ├── Apariencia.h             ← perfil de apariencia (tema/acento/fondo/B-N) + utilidades
        │   ├── EditorConfig.h/.cpp      ← fachada de la configuración (datos() + cargar*/guardar*, guardado
        │   │                              diferido) y punto de entrada estable del CRUD de proyectos, que
        │   │                              DELEGA en ProjectManager (una sola implementación)
        │   ├── ConfigPersistence.h/.cpp ← JSON puro de la config: general + proyecto (escritura atómica)
        │   ├── ProjectPaths.h/.cpp      ← rutas canónicas del motor (una sola fuente de verdad)
        │   ├── ProjectManager.h/.cpp    ← ciclo de vida de proyectos; creación estricta para CLI separada
        │   │                              del aseguramiento/migración usado por el editor
        │   └── Proyecto/
        │       ├── ArchivoProyecto.h/.cpp  ← archivo .fnep (leer, escribir, resolver apertura)
        │       └── ImportarProyecto.h/.cpp ← copiar a Proyects/ un proyecto externo (carpeta o .fnep),
        │                                     con otro nombre si hace falta; copia en carpeta oculta
        ├── Diagnosticos/
        │   └── RegistroDiagnosticos.h/.cpp ← historial acotado en memoria y persistencia JSON Lines
        ├── Terminal/
        │   ├── TerminalSession.h/.cpp      ← shell interactiva mediante ConPTY o pseudo-terminal POSIX
        │   └── TerminalEmulator.h/.cpp     ← cuadrícula VT y parser de secuencias ANSI
        ├── Entity/
        │   ├── Entity.h                 ← base real: componentes, jerarquía, transform y
        │   │                              serialización común (el derivado aporta sus
        │   │                              atributos propios)
        │   └── Entity.cpp
        ├── Estructuras/                 ← contenedores genéricos, header-only
        │   ├── Comparable.h / Ordenadora.h
        │   ├── ListasEnlazadas/
        │   │   ├── ListasDoblementeEnlazada/ListaDE.h
        │   │   ├── ListasConPrioridad/PriorityListaDE.h
        │   │   └── PositionList.h
        │   ├── MetodosDeOrdenamiento/ListMergeSort.h
        │   ├── Nodos/DNodo.h + TNodo.h + BNodo.h  ← nodos de listas, árbol n-ario y binario
        │   ├── Position/Position.h
        │   └── Trees/
        │       ├── Tree.h
        │       ├── Heap/Heap.h + MinHeap.h + MaxHeap.h  ← colas de prioridad (vector)
        │       └── ArbolesEnlazados/
        │           ├── ArbolEnlazado.h  ← árbol n-ario: jerarquía de GameObjects
        │           └── ArbolBinarioEnlazado.h ← binario con addLeft/addRight y preorden
        ├── Events/
        │   ├── EventBus.h/.cpp          ← pub/sub tipado de escena con token de suscripción
        │   └── EditorEventBus.h/.cpp    ← canal tipado de GUI interna (ventanas; Fase 2,
        │                                  dueño: GUIManager)
        ├── ExcepcionesCPP/              ← Throwable, RuntimeException, excepciones de
        │                                  contenedores (ExcepcionesEstructuras/)
        ├── Exportador/
        │   ├── GameExporter.h/.cpp      ← exporta el juego standalone: proyecto CMake temporal,
        │   │                              compila el runtime (sin editor), empaqueta ejecutable +
        │   │                              scenes/scripts/assets en estructura simplificada.
        │   │                              Deja su traza en un archivo propio (logs/Exportacion_*.log):
        │   │                              la salida de la compilación queda ahi, y el mensaje
        │   │                              final la menciona. Cada exportación compila en su
        │   │                              propio directorio temporal (reservado de forma atómica:
        │   │                              dos exportaciones a la vez no se pisan)
        │   ├── EstadoExportacion.h/.cpp ← estado de la exportación (fase, resultado, progreso,
        │   │                              mensaje): reglas de dominio, sin ImGui, para que el
        │   │                              resultado no se pierda y se pueda comprobar headless
        │   ├── PrecondicionesExportacion.h/.cpp ← comprueba que la exportación se puede lanzar
        │   │                              (proyecto elegido y con carpeta) y devuelve el motivo
        │   ├── ImportacionesPE.h/.cpp   ← lee la tabla de importaciones de un binario PE (Windows):
        │   │                              las DLL que el juego exportado necesita para arrancar
        │   ├── ConfigJuegoExportado.h   ← manifiesto JuegoExportado.json (header-only)
        │   ├── RaizEngine.h             ← búsqueda de la raíz del engine para add_subdirectory
        │   └── RutasExportacion.h       ← helpers de rutas del proyecto (header-only)
        ├── Fisicas/
        │   ├── IPhysicsBackend.h        ← contrato Strategy del backend de física
        │   ├── ContactoFisico.h           ← transiciones de contacto entre colliders
        │   ├── PhysicsEngine.h/.cpp        ← fachada PIMPL; el header no expone Bullet
        │   └── BulletPhysicsAdapter.h/.cpp ← adaptador concreto de Bullet (RAII)
        ├── FileManager/
        │   ├── FileManager.h/.cpp       ← fachada del explorador (alto nivel): orquesta modelo,
        │   │                              operaciones de dominio y toda la E/S nativa (diálogos,
        │   │                              abrir con la app del sistema, listado de directorio,
        │   │                              plantillas de scripts). Usa GestorDeArchivos internamente.
        │   ├── FileSelection.h          ← estado de navegación compartido entre vistas
        │   ├── FileSystemWatcher.h/.cpp ← vigilancia de cambios externos (inotify
        │   │                              en Linux; polling con mtime en el resto)
        │   ├── IServicioPortapapeles.h  ← contrato: archivos que el sistema tiene en el
        │   │                              portapapeles (el motor no habla con la API del SO)
        │   ├── IServicioDrop.h          ← contrato: archivos soltados sobre la ventana del
        │   │                              editor (el servicio los encola y la vista los drena)
        │   ├── PortapapelesParsers.h    ← parsers puros del portapapeles: text/uri-list
        │   │                              (Linux) y DROPFILES/CF_HDROP (Windows), con la
        │   │                              conversión UTF-16 → UTF-8
        │   ├── PortapapelesSistema.h/.cpp ← lectura del portapapeles en la plataforma del host
        │   │                              (CF_HDROP en Windows; texto del portapapeles en Linux)
        │   ├── ReceptorDropGlfw.h/.cpp  ← recepción del drop con GLFW: encola las rutas y
        │   │                              las entrega al explorador en su frame
        │   └── Proceso.h/.cpp           ← runner de procesos SIN shell (argv propio:
        │                                  CreateProcessW / fork+execvp, log por handles/fd,
        │                                  cwd, entorno extra; el log se trunca por defecto y
        │                                  puede abrirse en modo "agregar al final" para que
        │                                  varias etapas compartan archivo; única vía a
        │                                  `cmd.exe` es la receta cruda del harvest de vcvars)
        ├── GestorDeArchivos/            ← modelo/infra de bajo nivel: Binario (streams binarios),
        │                                  File, Carpeta, GestorDeArchivos (exploración del filesystem).
        │                                  FileManager lo consume como modelo del árbol.
        ├── GUI/
        │   ├── GeneralUserInterface.h/.cpp ← interfaz base de paneles ImGui
        │   ├── WindowNames.h
        │   ├── DockSpaceGUI/               ← dock principal del editor
        │   ├── Estado/
        │   │   ├── StatusBarInterface.h/.cpp ← registro del editor: toolchain (compilador, javac,
        │   │   │                              libjvm), scripts de la escena y diagnósticos. No tiene
        │   │   │                              ventana propia: se dibuja en la pestaña Registro de la Consola
        │   │   └── EstadoInterfazImGui.h/.cpp ← estado de la interfaz leído de ImGui (si el
        │   │                                  teclado o el mouse pertenecen a un widget)
        │   ├── Navegacion/
        │   │   └── SidebarOrbitaGUI.h/.cpp ← barra lateral con el radio de la órbita de la
        │   │                                  cámara (el input entrega el estado, la GUI dibuja)
        │   ├── Terminal/
        │   │   └── TerminalInterface.h/.cpp ← ventana "Consola": pestañas Registro (StatusBarInterface)
        │   │                                 y Terminal (shell integrada con cwd del proyecto)
        │   ├── EditorTexto/
        │   │   ├── DocumentoTexto.h     ← archivo abierto: leer, guardado atómico, cambio en disco
        │   │   │                          y lenguaje por extensión (header-only, con test)
        │   │   └── EditorTextoInterface.h/.cpp ← ventana con pestañas sobre ImGuiColorTextEdit
        │   │                              (External/, MIT); abre con doble clic del explorador
        │   ├── ModsGUI/                   ← paneles que aportan los mods cargados
        │   │   ├── PanelModInterface.h/.cpp  ← ventana de un panel de mod: abre la ventana de
        │   │   │                              ImGui y llama al callback que entrego el mod
        │   │   └── PanelesModsInterface.h/.cpp ← colección de esos paneles; se sincroniza con
        │   │                                  Mods/Api/RegistroPanelesMods cada frame (los mods
        │   │                                  pueden registrar paneles en caliente)
        │   ├── EfectosGUI/                 ← taller de efectos: la ventana dedicada
        │   │   └── AnimacionesParticulasInterface.h/.cpp ← pestañas Particulas (editor y
        │   │                                  generación de perfiles de efecto a los assets,
        │   │                                  con carga por arrastre) y Animaciones
        │   │                                  (referencia al inspector de Animador2D). Los
        │   │                                  prefabs no tienen panel: se instancian
        │   │                                  arrastrando el .prefab sobre SelectedObjects
        │   ├── Tema/
        │   │   ├── TemaEditor.h/.cpp      ← aplica el perfil Apariencia al estilo ImGui en vivo
        │   │   │                              (tema claro/oscuro, acento RGB en TODOS los roles de ImGui
        │   │   │                              y grises azulados de fábrica a gris neutro; ver tests/TemaEditorTests.cpp).
        │   │   │                              Arma el estilo desde cero y lo escala con EscalaInterfaz
        │   │   ├── EscalaInterfaz.h/.cpp  ← escala vigente: la del monitor o la elegida en Opciones,
        │   │   │                              acotada a [0.5, 4]; tomarCambio() pide reaplicar el estilo
        │   │   ├── FuentesEditor.h/.cpp   ← carga Noto Sans + Noto Sans JP (fusionada) desde Fuentes/,
        │   │   │                              y Noto Sans Bold para los titulos de las cajas (negrita());
        │   │   │                              si faltan, usa la fuente interna de ImGui
        │   │   └── Escala.h               ← Ui::px(n): medida fija de la GUI escalada con la fuente
        │   ├── Widgets/
        │   │   └── Widgets.h/.cpp         ← controles del inspector: cajas con cabecera (flecha, icono,
        │   │                                  titulo en negrita, casilla de activo y menu de tres puntos),
        │   │                                  filas etiqueta/valor (etiqueta al 38 %) y vectores X/Y/Z en
        │   │                                  una fila. Trae su paleta gris (paleta, comenzarEstilo/terminarEstilo),
        │   │                                  color con muestra + hex, campo de objeto con boton redondo,
        │   │                                  campo de archivo, rango minimo/maximo, deslizador con el numero
        │   │                                  aparte, botones segmentados y bloque de icono del objeto;
        │   │                                  ver tests/WidgetsTests.cpp
        │   ├── FileManagerGUI/             ← TreeFilesInterface + ContentFolderInterface
        │   │                                  (vistas del explorador; conversan con FileManager)
        │   │   ├── SoltarEnCarpeta.h       ← helper header-only del arrastre: mueve y publica
        │   │   │                              ArchivosReubicados; lo usan las dos vistas (en el
        │   │   │                              grid Ctrl copia; soltar en el árbol siempre mueve)
        │   │   ├── ImportarArchivos.h     ← helper header-only de la importación desde el
        │   │   │                              sistema: copia sin pisar (nombre único) y copia
        │   │   │                              recursiva de carpetas; lo usan el drop del SO y el
        │   │   │                              pegado con Ctrl+V
        │   │   └── RenombrarElemento.h     ← helper header-only del renombre por click derecho:
        │   │                                  modal (campo enfocado al abrir, Enter confirma) y
        │   │                                  camino único de disco + ArchivosReubicados, también
        │   │                                  compartido por el grid y el árbol
        │   ├── MenusGUI/                   ← paquete del menú de inicio (MVP); ver su README.md
        │   │   ├── MenuModel.h/.cpp        ← lógica pura sin ImGui/GLFW
        │   │   ├── MenuView.h/.cpp         ← dibujo ImGui
        │   │   ├── StartMenuPresenter.h/.cpp ← puente motor ↔ modelo
        │   │   └── MenuGUI.h/.cpp          ← fachada pública del paquete
        │   ├── ObjetosGUI/
        │   │   ├── SettingsObjectInterface.h/.cpp ← inspector: crea Settings* por componente
        │   │   ├── SettingsObjectInterfaceMultiple.cpp ← inspector con varios objetos seleccionados
        │   │   │                                 y dibuja cada componente en una caja
        │   │   │                                 (Widgets) con su icono (IResolutorIconos)
        │   │   ├── SettingsComponent.h
        │   │   ├── SelectorArchivoProyecto.h/.cpp ← elige un archivo del proyecto por extensión
        │   │   │                                 (popup con buscador) para los campos de archivo
        │   │   ├── CambioPanel.h/.cpp      ← deshacer de los paneles: guarda el cambio en
        │   │   │                                 GestorComandos y vuelve a hallar el objeto por id
        │   │   ├── Transform/SettingsTransform.h/.cpp ← transform en filas X/Y/Z con deshacer
        │   │   │                                 + checkbox "Gizmo activo"
        │   │   ├── Transform/RotacionEuler.h/.cpp ← angulo + eje <-> grados de Euler del inspector
        │   │   ├── Color/  Model/  Script/
        │   │   ├── Material/SettingsMaterial.*  Light/SettingsLight.*
        │   │   ├── Material/EditorMaterialGUI.* ← editor de un material (preset, colores
        │   │   │                                 y texturas), compartido por el panel del
        │   │   │                                 material y el de materiales por region
        │   │   ├── Materiales/SettingsMateriales.* ← una entrada por region con su
        │   │   │                                 material y sus texturas
        │   │   ├── Camera/SettingsCamera.*       ← FOV, planos, velocidad, vista previa
        │   │   ├── Grid/SettingsGrid.*           ← visible y color de la grilla (infinita,
        │   │   │                                 densidad fija: no hay tamaño/separación)
        │   │   ├── Audio/SettingsAudioSource.*    ← ruta del archivo de audio
        │   │   │                                 (drag & drop), volumen, loop
        │   │   ├── Audio/SettingsMusica.*        ← lista ordenada de pistas de música
        │   │   │                                 (drag & drop), volumen, fundido, repetición
        │   │   ├── Interface/SettingsInterface.* ← ruta del .html de la interfaz
        │   │   │                                 (drag & drop) + activa, ancla, tamaño y z
        │   │   ├── Interfaz/SettingsCanvasUI.* ← paneles del Canvas y de sus elementos:
        │   │   │                                 escalado, rectángulo con anclas y pivote,
        │   │   │                                 colores, texto, imagen y estados del botón
        │   │   ├── Skybox/SettingsSkybox.*       ← visible + las seis caras del cubemap
        │   │   │   └── SelectorArchivoCubemap.h ← modal de elección de cara (header-only):
        │   │   │                                la lógica que decide (extensiones válidas,
        │   │   │                                caras faltantes, resolución dispares) son
        │   │   │                                `inline` puras fuera del dibujo, para que
        │   │   │                                las ejercite un target headless sin ImGui
        │   │   ├── RigidBody/SettingsRigidBody.*
        │   │   ├── Prefab/SettingsPrefab.*      ← alta de prefabs desde el inspector
        │   │   ├── Sprite/SettingsSpriteRenderer.* ← tile del sprite: color, mezcla, z
        │   │   ├── Tilemap/SettingsTilemap.*    ← tileset y tamaño del tilemap
        │   │   ├── Animador2D/SettingsAnimador2D.* ← fotogramas, velocidad y loop
        │   │   ├── Sombras/SettingsSombras.*   ← resolución del mapa, sesbio, fuerza, radio
        │   │   │                                y distancia de la sombra de la luz
        │   │   └── Colliders/ (Esfera, Cubo, Malla, Tilemap) ← sync transform/shape con física
        │   ├── Export/
        │   │   └── ExportDialog.h/.cpp           ← diálogo de exportación del juego standalone
        │   │                                      (arma `GameExporter::Config` y lo lanza; el
        │   │                                      estado vive en EstadoExportacion)
        │   └── SceneGUI/
        │       ├── SceneSelectedInterface.h/.cpp  ← jerarquía y selección; usa EditorController
        │       ├── SceneObjectTree.h/.cpp         ← árbol de objetos (drag & drop para reparentar;
        │       │                                  soltar un .prefab instancia en la raíz y
        │       │                                  Crear prefab guarda la selección)
        │       └── SceneMenuBarInterface.h/.cpp   ← franjas fijas del editor: barra de menú (Archivo,
        │                                           Editar, Objeto, Ventanas, Gizmo, Android, Ayuda), barra de
        │                                           herramientas (gizmo, simulación) y barra de estado
        ├── GUIManager/
        │   └── GUIManager.h/.cpp         ← fábrica de ventanas y su registro (cada
        │                                  ventana se registra al crearse); posee
        │                                  FileManager
        ├── Herramientas/
        │   ├── TypeUtils.h/.cpp          ← nombres legibles de tipos
        │   ├── PathUtils.h               ← PATH_SEP + regla de cotejo de rutas (rutaBajo)
        │   ├── MaterialPresets.h         ← presets de Material como datos (reemplaza a materiales.h)
        │   ├── TreeGUI/TreeGUI.h         ← widget de árbol genérico para ImGui
        │   └── IconosGUI/                ← carga de íconos (usa stb_image, que ya
        │                                   vive en External/stb_image)
        │       ├── RutasIconos.h        ← dónde se buscan los assets de imagen
        │       │                           (junto al ejecutable y junto al cwd);
        │       │                           el orden de búsqueda es una pieza
        │       │                           testeable en headless
        │       ├── IReglaIcono.h        ← contrato: tipo de componente → ruta de icono
        │       ├── ReglaIconoCatalogo.h/.cpp ← la regla que lee el catálogo (fuente única)
        │       ├── IResolutorIconos.h   ← contrato: tipo de componente → textura
        │       └── CatalogoIconos.h/.cpp← une la regla con la carga en GPU (a demanda)
        ├── Localizacion/
        │   ├── Textos.inc               ← TODOS los textos del motor, un bloque por idioma
        │   │                              (formato posicional; ver "Textos e idiomas")
        │   └── Localizacion.h/.cpp      ← enum Texto, idiomas numerados y busqueda
        │                                  numeroIdioma * N + texto (biblioteca funshi_localizacion)
        ├── Iluminacion/
        │   ├── LightSystem.h/.cpp        ← dueño del estado GL de luces (GL_LIGHT0..7) por frame
        │   │                              (además devuelve el objeto dueño de cada luz)
        │   └── MatrizLuz.h/.cpp          ← matriz de luz del mapa de sombras (CPU puro):
        │                                  vista desde la luz, proyección ortográfica
        │                                  y frustum de foco posicional/direccional
        ├── Input/
        │   ├── EditorInput.h/.cpp       ← callbacks GLFW de teclado/mouse + máquina de
        │   │                              movimiento de cámara (extraídas de main.cpp).
        │   │                              Traduce los eventos y no dibuja: el estado de la
        │   │                              interfaz le llega por IEstadoInterfaz
        │   ├── IEstadoInterfaz.h        ← estado de la interfaz que consulta el input (¿el
        │   │                              teclado es de un widget?) y su motivo
        │   ├── EstadoOrbita.h           ← datos de la órbita de la cámara que la GUI dibuja
        │   └── AtajosEditor.h           ← reglas de los atajos que compiten con el teclado
        │                                  de la interfaz
        ├── ImGui/                        ← Dear ImGui v1.x integrado (+ backends glfw/opengl3)
        ├── Matematicas/
        │   └── StructVec3.h              ← vec3 propio
        ├── Mods/
        │   ├── ManifiestoMod.h/.cpp      ← parseo y validación de ManifiestoMod.json
        │   ├── ModVersion.h/.cpp         ← versiones X.Y.Z y rangos (versionMotor/versionMin)
        │   ├── LectorZip.h/.cpp          ← manifiesto desde el .fmod y extracción anti zip-slip
        │   ├── GestorMods.h/.cpp         ← descubrimiento en Mods/, orden topológico, ciclos,
        │   │                                ámbito motor/proyecto y reporte a diagnósticos
        │   ├── ApiMod.h                  ← API pública del mod (POD, tabla de punteros a
        │   │                                función; append-only, y en la tabla de servicios
        │   │                                `version` va primero para que su offset no se mueva)
        │   ├── CargaDinamica.h           ← macros multiplataforma de carga de bibliotecas
        │   │                                compartidas (dlopen/LoadLibrary), compartidas con
        │   │                                Behaviour/Backends/BackendCpp.cpp
        │   ├── CargadorMods.h/.cpp       ← carga nativa: extrae el .fmod a la caché, abre el
        │   │                                binario, pide la interfaz por `funshi_mod_api` e
        │   │                                inicializa; descarga en orden inverso al salir
        │   ├── RegistroPanelesMods.h/.cpp ← registro de los paneles de GUI que aportan los
        │   │                                mods (sin ImGui: testeable headless). Atribuye cada
        │   │                                panel al mod que lo registró y guarda su estado
        │   │                                abierto/cerrado por clave de ventana
        │   ├── ServiciosMods.h/.cpp      ← tabla de servicios que el motor entrega al mod
        │   │                                (POD, punteros a función). Solo inyecta lo que
        │   │                                recibe: fuente de datos de la escena, nombre del
        │   │                                proyecto y contexto de ImGui
        │   └── DatosEscenaMods.h/.cpp    ← fuente de datos real de la escena para los mods
        │                                    (única unidad que conoce GameObject/GameScene)
        ├── Rendering/
        │   ├── SceneRenderer.h/.cpp       ← renderizador de la escena: skybox, modelos,
        │   │                                  iluminación, horizonte común de grilla/render,
        │   │                                  ejes y gizmos (pipeline de líneas) y el pase
        │   │                                  de sombras (elige proyectores, dibuja la escena
        │   │                                  desde cada luz y deja los mapas para el shader)
        │   ├── MeshRenderer.h/.cpp         ← dibujo de meshes con difuminado radial al horizonte
        │   │                                  y el pase de profundidad del mapa de sombras
        │   ├── TilemapRenderer.h/.cpp      ← sube la malla horneada del Tilemap a GPU (caché
        │   │                                  por revisión) y la dibuja con el shader de sprites
        │   ├── MeshGPU.h/.cpp              ← wrapper RAII de VBO/VAO/EBO
        │   ├── DibujoModelo.h/.cpp         ← helpers de render por modelo
        │   ├── LineBatch.h/.cpp            ← batch GPU de líneas expandidas
        │   ├── LineBuilder.h/.cpp          ← expansión de segmentos a quads
        │   ├── LineRenderer.h/.cpp         ← API de dibujo de líneas (grilla, ejes, gizmos,
        │   │                                wireframes de los colliders): es la única vía de
        │   │                                dibujo de líneas (VBO/VAO + shader de líneas
        │   │                                gruesas; el glLineWidth quedó eliminado)
        │   ├── ParticulasRenderer.h/.cpp   ← dibuja el lote de particulas: agrupa por
        │   │                                perfil y textura (la textura de particula
        │   │                                del emisor sobreescribe la del perfil) y
        │   │                                sube un lote por grupo
        │   ├── UIRenderer.h/.cpp          ← dibuja la interfaz de juego nativa con el
        │   │                                draw list de ImGui (el unico punto del sistema
        │   │                                que sabe de ImGui) y cachea las texturas
        │   ├── UI/                        ← Canvas en modo Cámara y Mundo
        │   │   ├── AtlasFuente.h/.cpp     ← atlas SDF de Noto Sans (ASCII, Latin-1 y €),
        │   │   │                            medidas de glifos y corte de líneas
        │   │   ├── GeometriaCanvas.h/.cpp ← quads del lienzo ya colocado sobre el plano
        │   │   │                            del Canvas (paneles, imágenes y texto)
        │   │   └── CanvasRenderer3D.h/.cpp ← sube esos quads por Canvas y los dibuja con
        │   │                                el shader "ui3d" (prueba de profundidad)
        │   ├── GrillaRenderer.h/.cpp       ← geometría/lógica de grilla infinita
        │   ├── GuiaEje.h/.cpp              ← guía de eje con contraste
        │   ├── TextureGL.h/.cpp            ← wrapper de textura 2D + cubemap
        │   ├── RenderTarget.h/.cpp         ← FBO (viewport/vista previa)
        │   ├── Preview/                   ← vista previa de material (la esfera de muestra)
        │   │   ├── IPreviewMaterial.h     ← contrato para la GUI: una vista por clave
        │   │   │                              (la textura y su estado de "sucia")
        │   │   └── PreviewMaterial.h/.cpp ← render target propio + renderer con luces
        │   │                                fijas: dibuja la esfera de muestra con el
        │   │                                material que se está editando
        │   ├── Cielo.h/.cpp                ← cielo degradado
        │   ├── Difuminado.h/.cpp           ← cálculo de difuminado radial
        │   ├── CacheCubemap.h             ← caché de caras del cubemap
        │   ├── FondoEscena.h              ← color de fondo del perfil de apariencia y limpieza
        │   │                                del framebuffer (color y profundidad) al inicio del
        │   │                                frame; lo usan el editor y el juego exportado
        │   ├── Backend/                    ← abstracción de backend gráfico (Strategy)
        │   │   ├── IRenderBackend.h        ← contrato (handles opacos, MeshData, Image2D,
        │   │   │                              DepthFunc, recursos GPU, estados, FBO,
        │   │   │                              objetivo de profundidad del mapa de sombras)
        │   │   ├── OpenGL3Backend.h/.cpp   ← implementación OpenGL 3.3 core
        │   │   └── GLFuncs.h                ← carga perezosa de funciones GL
        │   ├── Sombras/                    ← mapa de sombras de las luces
        │   │   ├── MapaSombras.h/.cpp     ← selección de proyectores (luces que proyectan)
        │   │   │                          y dueño de los objetivos de profundidad por slot
        │   │   ├── PasadaSombras.h/.cpp   ← pasada del frame: candidatos (componente
        │   │   │                          Sombras), mapas, geometría desde la luz
        │   │   └── UniformsSombras.h/.cpp ← samplers/uniforms/texturas por slot del
        │   │                              shader de mallas
        │   └── Shaders/                    ← sistema de shaders (gestor + GLSL embebido)
        │       ├── GestorShaders.h/.cpp   ← dueño de los programas: uno por nombre,
        │       │                              compilado una vez y compartido
        │       ├── PreprocesadorShaders.h/.cpp ← resuelve #include "..." en CPU
        │       │                              (GL 3.3 no tiene ARB_shading_language_include)
        │       ├── ShaderProgram.h/.cpp    ← programa compilado (backend inyectado)
        │       ├── ShaderException.h      ← errores de compilación e inclusión
        │       └── ShaderSources.h        ← GLSL embebido (inline) de los 6 programas
        │                                  (malla, linea, sprite, cielo, cubemap y el de
        │                                  profundidad del mapa de sombras)
        ├── Objetos/
        │   ├── GameObject.h/.cpp         ← id, nombre, tag, estado, update y serialización binaria
        │   ├── TagRegistry.h             ← registro dinámico de tags para el Inspector
        │   ├── GameObjectFactory.h/.cpp
        │   ├── Prefab.h/.cpp            ← formato .prefab (magic PREB, arbol recursivo con componentes/hijos)
        │   ├── PrefabLibrary.h/.cpp     ← cache + escaneo (solo lectura) de Prefabs/ en la
        │   │                              raíz de assets, crear/obtener/listar/borrar/renombrar
        │   ├── ClonadorObjetos.h/.cpp   ← copia profunda por roundtrip de serializacion (scripts + Ctrl+C/V)
        │   ├── SimpleObject.h            ← GameObject sin geometría (Transform/Grid/Light...)
        │   ├── Modelos3D.h/.cpp          ← carga Assimp y datos de la malla (el dibujado
        │   │                                es de SceneRenderer, vía MeshRenderer)
        │   └── Componentes/
        │       ├── Component.h           ← interfaz base polimórfica (serialize/deserialize)
        │       ├── ComponentFactory.h/.cpp ← creación por nombre (GUI y deserialización)
        │       ├── CatalogoComponentes.h/.cpp ← tabla única de tipos de componente: nombre,
        │       │                            dimensión, submenú, icono, requisitos, creador y panel
        │       ├── Transform.h/.cpp      ← local/global con GLM; anti-NaN; flag gizmoHabilitado
        │       ├── CameraComponent.h/.cpp ← cámara componente: vista, FPS, flag de vista previa
        │       ├── Material.h/.cpp       ← AMBIENT/DIFFUSE/SPECULAR/EMISSION/SHININESS
        │       ├── Materiales.h/.cpp     ← materiales por region: una entrada por parte de
        │       │                            la malla (el nombre con el que el archivo
        │       │                            declara el material) con su material
        │       ├── IMaterial.h           ← contrato de material (colores y texturas)
        │       ├── IResolutorMateriales.h ← contrato: objeto + region → material
        │       ├── ResolvedorMateriales.h/.cpp ← decide el material de cada region y el
        │       │                            material unico del objeto
        │       ├── Light.h/.cpp          ← luz puntual serializable
        │       ├── Sombras/Sombras.h/.cpp ← ajustes de la sombra que proyecta la luz de su
        │       │                           objeto: resolución, sesbio, fuerza, radio y distancia
        │       ├── Grid.h/.cpp           ← grilla del suelo: pasada independiente, visible/color
        │       │                            (los campos tam/separacion quedan solo para que las
        │       │                            escenas viejas se lean igual; no se dibujan con ellos)
        │       ├── Skybox.h/.cpp         ← cubemap de 6 caras que reemplaza al cielo degradado
        │       ├── SpriteRenderer.h/.cpp ← quad texturizado con UV recortable (planilla/frames)
        │       ├── Animador2D.h/.cpp     ← anima la region UV del SpriteRenderer sobre una grilla
        │       ├── Tilemap.h/.cpp        ← capas de tiles (visible/colision), pintado, malla
        │       │                            horneada cacheada por revision y serial binaria FTM1
        │       ├── Color.h / Model.h / Script.h ← varios scripts por objeto,
        │       │                                    nombre editable y metadatos reflejados
        │       │                                    serializados para el inspector
        │       ├── AudioSource.h/.cpp    ← fuente de sonido: ruta del archivo, volumen y loop
        │       ├── Musica.h/.cpp        ← reproductor de música: lista ordenada de pistas
        │       │                            (rutas), volumen, fundido y repetición de la lista
        │       ├── EmisorParticulas.h/.cpp ← emisor de partículas: tasa, vida, velocidad,
        │       │                            tamaño, color, cono de emisión y perfil de
        │       │                            efecto opcional (serial FPT1)
        │       ├── CanvasUI.h/.cpp        ← interfaz de juego nativa: el Canvas y sus
        │       │                            elementos (rectángulo, imagen, panel, texto
        │       │                            y botón) con los datos de la librería de escena
        │       ├── RigidBody/RigidBody.h/.cpp ← cuerpo Bullet sincronizado, habilitable, con detección de apoyo (RAII); masa, gravedad por cuerpo (uso+escala), friccion y freeze por ejes via setGravity/setFriction/setLinearFactor/setAngularFactor, serial v3 con lectura de v1 y v2
        │       └── Colliders/
        │           ├── Collider.h/.cpp   ← base abstracta; radio; visibilidad persistente y gizmo
        │           │                        con wireframe por el batch de líneas
        │           ├── EsfereCollider.*  ← btSphereShape
        │           ├── CubeCollider.*    ← btBoxShape (half extents = radio)
        │           ├── MallaCollider.*   ← btConvexHullShape a partir de la malla
        │           ├── TilemapCollider.*  ← btCompoundShape (una caja por tramo de tiles solidos)
        │           └── TiposShapeBullet.h ← identifica las shapes por su "shape type",
        │                                   sin RTTI (Bullet se compila sin ella: vcpkg
        │                                   instala bullet3 con USE_MSVC_DISABLE_RTTI=ON)
        ├── Proyectos/
        │   ├── GestorDeProyectos.h/.cpp  ← ciclo de vida del proyecto activo (entrar,
        │   │                              guardar estado y escena Ctrl+S, renombrar, eliminar,
        │   │                              exportar); extraído de main.cpp
        │   └── LayoutInterfazProyecto.h/.cpp ← layout de la interfaz del proyecto (imgui.ini):
        │                                  qué archivo usa ImGui, volcado al abandonar un
        │                                  proyecto y carga diferida del entrante
        ├── Runtime/
        │   └── main_juego.cpp            ← punto de entrada de juegos exportados (sin editor:
        │                                  GUIManager, MenuGUI, paneles). ImGui básico para runtime,
        │                                  carga escenas desde estructura simplificada (scenes/),
        │                                  limpia el framebuffer al inicio de cada frame. Lo
        │                                  compila el target `runtime-compile-check` del motor
        │                                  (el exportador genera su propio proyecto, pero el
        │                                  motor lo compila igual para que sus errores no
        │                                  aparezcan al exportar)
        ├── Comandos/
        │   ├── IComando.h              ← interfaz Command: ejecutar(), deshacer(), descripcion()
        │   ├── GestorComandos.h/.cpp   ← pilas undo/redo (máx 50), ejecuta/deshace/rehace
        │   ├── ComandoAgrupado.h       ← varios comandos como un solo paso de deshacer
        │   ├── CrearObjetoComando.h/.cpp ← crea cualquier GameObject (modelo o simple)
        │   ├── BorrarObjetoComando.h/.cpp
        │   ├── DuplicarObjetoComando.h/.cpp ← Ctrl+C/V por la puerta del editor
        │   ├── ReparentarComando.h/.cpp
        │   ├── TransformComando.h/.cpp
        │   ├── AgregarComponenteComando.h/.cpp
        │   ├── QuitarComponenteComando.h/.cpp
        │   ├── AjustarVariableComando.h/.cpp ← escribe una variable de un componente
        │   │                                (los accesores se inyectan: el comando no
        │   │                                depende del catálogo de propiedades)
        │   ├── AjustarRectUIComando.h/.cpp ← rectángulo de un elemento de Canvas editado con el ratón
        │   ├── EstablecerTagComando.h/.cpp ← fija la etiqueta (tag) de un objeto
        │   └── LimpiarEscenaComando.h/.cpp
        ├── Inspeccion/                  ← API publica del motor para herramientas
        │   │                              externas (la CLI, que es un proyecto aparte)
        │   ├── ApiEscena.h              ← contrato (IApiEscena) + versión propia
        │   │                                (versionApiEscena, independiente de la
        │   │                                de los scripts) y los tipos de las vistas
        │   ├── TextoValor.h/.cpp        ← conversiones texto <-> valor (numero,
        │   │                                booleano, vector) sin dependencias del motor
        │   ├── PropiedadesComponentes.h/.cpp ← catálogo de las variables de cada
        │   │                                tipo de componente (getter/setter por
        │   │                                variable); es la lista que antes solo
        │   │                                existía dentro de los paneles de la GUI
        │   └── InspeccionEscena.h/.cpp   ← implementación sobre SceneRegistry y
        │                                    EditorController; toda mutación pasa por
        │                                    el gestor de comandos
        ├── Particulas/                 ← sistema de particulas (CPU puro)
        │   ├── Particula.h             ← estado de una particula viva (dato plano)
        │   ├── ParametrosEmisor.h      ← los datos que edita el inspector
        │   ├── PerfilParticula.h/.cpp  ← perfil de efecto: curvas de tamano y color
        │   ├── LectorPerfil.h/.cpp     ← carga del perfil de efecto (JSON)
        │   ├── EscritorPerfil.h/.cpp   ← escritura del perfil de efecto (JSON): misma
        │   │                              invariante que la carga, para que un perfil
        │   │                              guardado nunca sea uno que la carga rechace
        │   ├── SistemaParticulas.h/.cpp ← simulacion: emision, integracion, muerte
        │   │                              y presupuesto de particulas vivas
        │   └── ParticulasBuilder.h/.cpp← expansion de cada particula a un quad
        │                                  (CPU puro, como LineBuilder)
        ├── UI/                          ← interfaz de juego nativa (HUD del motor)
        │   ├── TiposUI.h                ← tipo de widget, anclaje (9), vectores,
        │   │                               colores y rectangulo en pixeles
        │   ├── WidgetUI.h               ← datos de un widget: identificador, tipo,
        │   │                               anclaje, desplazamiento, tamano, colores,
        │   │                               texto, ruta de textura y visibilidad
        │   ├── LienzoUI.h/.cpp          ← lista de widgets y colocacion en pantalla
        │   │                              (se recalcula al cambiar el tamano)
        │   ├── EntradaUI.h              ← posicion y estado del raton de un frame
        │   └── SistemaUI.h/.cpp         ← estado de interaccion: que widget tiene el
        │                                  raton encima, cual se pulso (CPU puro)
        ├── WebUI/
        │   ├── VistaWebUI.h             ← una interfaz web ya montada por un backend
        │   │                               (estado opaco + ruta .html + sello mtime +
        │   │                               textura/handle + área)
        │   ├── IWebUIBackend.h          ← contrato del motor web (Strategy): subproceso,
        │   │                               init/bombeo/apagado globales, cargar,
        │   │                               redimensionar, actualizar, estado/salida,
        │   │                               render, input (ratón/tecla/rueda/foco),
        │   │                               descargar
        │   ├── BackendNull.h            ← backend sin motor (no-op): corre el ciclo
        │   │                               completo headless, sin CEF ni GL (tests/CI)
        │   ├── BackendCef.h             ← backend CEF real (pimpl sin headers CEF,
        │   │                               el motor en C++17 nunca ve a CEF)
        │   ├── BackendCef.cpp           ← única unidad con CEF (C++20, target
        │   │                               funshi_webui_cef): OSR, textura, mapa
        │   │                               GLFW→VK, sentinela de salida JS
        │   ├── WebUIRuntime.h/.cpp      ← registro + selección de backend (por config,
        │   │                               con fallback al nulo) y despacho del ciclo
        │   │                               global (subproceso/init/pump/apagado) y de
        │   │                               cada vista
        │   ├── EstadoInterfaces.h/.cpp  ← estado de runtime por interfaz: dos árboles JSON
        │   │                               (estado motor→JS y salida JS→motor) por rutas JSON
        │   │                               Pointer; lógica sin GL/backend (pimpl + nlohmann)
        │   └── VistasWebUI.h/.cpp       ← vistas vivas de una escena, una por interfaz
        │                                   activa: carga, recarga por cambio de .html
        │                                   o por mtime en disco, redimensiona,
        │                                   entrega el estado y recoge la salida,
        │                                   y descarga (lógica sin GL)
        └── Scenes/
            ├── GameScene.h/.cpp          ← coordinador del frame: render, GUI, física, gizmo,
            │                                previews y pasada de la grilla
            ├── InterfacesJuego.h/.cpp    ← recolección de las interfaces de juego (HUD) de la
            │                                escena: recorre TODOS los objetos y devuelve las
            │                                InterfaceComponent activas y con ruta, ordenadas por
            │                                z (lógica pura, sin GL ni GUI, probada headless)
            ├── Juego/Canvas3D.h/.cpp     ← Canvas en modo Cámara y Mundo: su plano, los
            │                                cortes del rayo del ratón y la oclusión por
            │                                colisionadores
            ├── Juego/PlanoCanvas.h/.cpp  ← plano de un Canvas: delante de una cámara o en
            │                                el XY de un Transform; píxel ↔ punto de mundo
            ├── GizmoController.h/.cpp   ← gizmo ImGuizmo + picking (desde GameScene): estado
            │                                (operación/global/listo), arrastre con
            │                                TransformComando (historial) y congelación de
            │                                hijos; interacción vía ImGuizmo + raycast AABB
            ├── SceneRegistry.h/.cpp      ← ownership único (unique_ptr) + árbol + vista lineal
            ├── EditorController.h/.cpp   ← mutaciones + GizmoTarget + registro de física
            ├── EdicionMultiple.h/.cpp    ← componentes comunes y réplica de lo editado en varios objetos
            ├── SceneSerializer.h/.cpp    ← save/load binario preorden con marcadores =>/<=
            ├── RutasReescritura.h/.cpp   ← reescribe referencias (model/textura/script) al
            │                                mover/renombrar assets en el explorador y sanea
            │                                al cargar las que apuntan a un archivo que ya no
            │                                existe (una coincidencia del nombre bajo la raíz
            │                                → repara y guarda; varias/ninguna → avisa)
            ├── ManifiestoAssets.h/.cpp   ← manifiesto SceneAssets.json (add-on del .db):
            │                                guarda/carga rutas de asset por objeto con
            │                                precedencia sobre el binario (Ctrl+S)
            ├── ManifiestoAssetsCore.h/.cpp ← núcleo puro headless (JSON + relativizar/
            │                                absolutizar + precedencia, con las 6 caras del
            │                                Skybox); tests propios
        └── States/
            ├── ApplicationStateMachine.h/.cpp ← MainMenu/Editing/Debugging/Playing/Exiting
            └── OrquestadorEstadoGUI.h/.cpp    ← reglas de transición menú↔editor y de
                                                   Depuración/Juego: pausa, reset, término y
                                                   Escape; headless, con tests propios
                                                   (orquestador-estado-tests)
```

---

## 3. Execution flow

```text
main.cpp
  ├── Ventana (GLFW init: contexto 3.3 core + carga dura de GLFuncs)
  ├── ImGui init (backends glfw + opengl3; imgui.ini gestionado por el gestor)
  ├── GUIManager (crea el menú y las ventanas y las registra; posee FileManager)
  ├── GameScene(guiManager)
  │   ├── SceneRegistry            ← ownership de objetos
  │   ├── PhysicsEngine (PIMPL)    ← mundo Bullet vía BulletPhysicsAdapter
  │   ├── EditorController         ← mutaciones, gizmo, registro de física
  │   ├── SceneSerializer          ← persistencia
  │   └── EventBus                 ← notificaciones
  ├── GestorDeProyectos            ← ciclo de vida del proyecto activo (entrar/guardar/
  │                                  renombrar/eliminar/exportar + imgui.ini)
  ├── EditorConfig                 ← carga JSON y aplica a menú/GUI/escena
  ├── ApplicationStateMachine      ← MainMenu / Editing / Debugging / Playing / Exiting
  └── bucle principal
      ├── glfwPollEvents
      ├── EngineTime::update (deltaTime)
      ├── ImGui::NewFrame
      ├── refleja el estado del menú en la fachada MenuGUI (guardia de cambio)
      ├── refleja en la escena el modo (Depuración/Juego), start y pausa
      ├── GameScene::update(dt) SIEMPRE: al iniciar guarda un estado serializado
      │   de la escena; Reset lo restaura con la física reconstruida. Al terminar
      │   ambos modos vuelven al estado previo a la simulación.
      │   En ambos modos avanzan física/scripts/audio y F6 pausa sin reinicio.
      ├── pasada de la grilla (Grid + batch de líneas + shader de ancho en
      │   píxeles; solo fuera de Juego, color efectivo según el perfil de
      │   apariencia y referencia de contraste para la guía de eje)
      ├── dibujarGameObjects (MeshRenderer VBO/VAO+shader; único pipeline)
      ├── gizmo ImGuizmo y overlays auxiliares solo fuera de Juego
      ├── GUI() de GameScene + DockSpace siempre enviados durante edición y
      │   simulación; E solo oculta paneles, y las ventanas flotantes se
      │   reanclan a su último dock válido sin reconstruir los splits
      ├── GestorDeProyectos::sincronizar/eliminar (cambios de proyecto desde el menú)
      ├── ImGui::Render + swap buffers
      └── al salir: GestorDeProyectos::guardarProyectoCompleto (escena + config)
```

`main.cpp` is the composition root; GLFW's keyboard and mouse callbacks live in
the `src/Input/EditorInput` module (`EditorInput::registrarCallbacks`, a single
instance created by `main`), which translates them into editor actions and
keeps the camera movement state machine. That module draws nothing: to know
whether the keyboard or the mouse belong to a widget it queries the interface
state through `IEstadoInterfaz` (implemented on top of ImGui in
`GUI/Estado/EstadoInterfazImGui`), and the drawing of the orbit bar lives in
`GUI/Navegacion/SidebarOrbitaGUI`, which receives the state
(`Input/EstadoOrbita`) instead of reading the input. The menu state is governed
by the model of the `MenuGUI` package, synchronized every frame from
`ApplicationStateMachine`. `GameScene` internally configures `GUIManager`,
`SceneRegistry`, `EditorController`, `SceneSerializer` and `EventBus`. The
active project's life cycle (determining the project at startup,
entering/saving/renaming/deleting, exporting and the project's `imgui.ini`)
lives in `src/Proyectos/GestorDeProyectos`, which injects `EditorConfig`,
`GameScene`, `GUIManager` and the `MenuGUI` facade; `main` is left only as the
startup and loop orchestrator.

---

## 4. Relationships between modules

### Application and scene

- `main.cpp` builds the main objects and wires their references. It is the only composition root.
- `GestorDeProyectos` is the facade of the active project's life cycle
  (startup, entering, saving state and scene with Ctrl+S, renaming, deleting,
  exporting and the project's `imgui.ini`). `EditorConfig`, `GameScene`,
  `GUIManager` and the `MenuGUI` facade are injected into it; the `ImGuiIO` is
  set after `ImGui::CreateContext`. It reads the "which project" decisions from
  the menu facade (the same separation as between the scene and the GUI).
- `GameScene` owns through `unique_ptr`: `SceneRegistry`, `PhysicsEngine`,
  `EditorController` and `SceneSerializer`. It receives the `GUIManager` by injection.
- `SceneRegistry` is the only owner of the `GameObject`s, through
  `std::vector<std::unique_ptr<GameObject>>`. The tree and the list are non-owning views.
- `EditorController` receives the registry, physics and the EventBus by
  injection. It centralizes creating, deleting, reparenting and modifying
  components; it is also the **central physics registry** (adding/removing
  `RigidBody`) and the owner of the `GizmoTarget` (object or collider offset
  manipulated by the gizmo). It publishes events to `EventBus` after every
  successful operation.
- `SceneRegistry::reparent` validates the move: it rejects the root,
  self-reparenting and any ancestor of the new parent (cycles cannot be created).
- `EventBus` implements typed subscription through tokens (`size_t`). It
  supports `ObjectCreated`, `ObjectDeleted`, `ObjectReparented`,
  `ComponentChanged`, `SceneCleared`, `ObjectSelected` and
  `ComponentStructureChanged` (a component added or removed; the inspector
  reconciles only on the latter). It is not global: it lives inside `GameScene`.
- `LightSystem` owns the GL light state: every frame it scans the objects, takes
  the `Light` components and parameterizes the `GL_LIGHT0..7` slots. No light
  logic remains in the loop or in the components.
- `ApplicationStateMachine` models `MainMenu`, `Editing`, `Debugging`, `Playing`
  (Game) and `Exiting`. `OrquestadorEstadoGUI` decides Escape, Start studio,
  F5/Debug, Game, pause, Reset and exit; `GameScene` keeps a serialized snapshot
  when starting and rebuilds physics and references when restoring it.
  `menuActivo` only governs GUI panels; the simulation flag reflects both modes
  in `GameScene`.
- `EditorController` owns a `GestorComandos` that wraps each mutation
  (create/delete/reparent, transform changes, adding/removing components,
  clearing the scene) in an `IComando`. GUI operations go through the manager,
  never directly to the `SceneRegistry`, so Ctrl+Z/Ctrl+Y work across the
  board. The stack keeps a maximum of 50 commands; each new action invalidates
  the redo stack. The scene root (id=0) is excluded from delete/clear by
  design.
- GUI ↔ CLI equivalence (contract): every editing GUI operation must go through
  an `IComando` with explicit parameters (the existing ones: create/delete/
  reparent, transform, add/remove components, adjust a variable, tag, clear
  scene), so that every editor action has an equivalent that can be invoked
  without the GUI. This enables a command-line editor that drives the creation
  of the game with the same commands, without interacting with the GUI. Rule:
  no scene mutation from the GUI skips the manager; a new command is added with
  its class in `Comandos/` and its case in `tests/ComandosTests.cpp`.
- Particle system (`src/Particulas/`): the simulation is **pure CPU** (it does
  not touch OpenGL or glm), so it can be tested entirely in the headless
  targets, just like `LineBuilder`.
  - `SistemaParticulas` emits, integrates (drag and gravity), removes dead
    particles and caps how many are alive: when the limit is reached the oldest
    one is discarded, so the per-frame cost does not depend on what is edited in
    the inspector. Randomness comes from a seeded `mt19937`, and the real number
    is built by hand (not with `uniform_real_distribution`, which is unspecified
    and differs between implementations): the simulation is reproducible.
  - `ParticulasBuilder` expands each particle into a two-triangle quad with
    size and rotation already applied: the vertex shader only projects. It is
    the same pattern as `LineBuilder` (one interleaved VBO, no EBO).
  - The **effect profile** is the script of a particle over its life (texture,
    life, speed, gravity and the size and color curves). The emitter component
    stores it and the particle shares it, so it stays alive even if the emitter
    disappears from the scene.
  - The `EmisorParticulas` component stores the emitter's data; its runtime
    state (the emission accumulator) is not serialized, just as `Animador2D`
    does with its frame. `GameScene` advances the system and asks each emitter
    to release its particles: the simulation also runs in the editor, not only
    in game.
  - The renderer (`src/Rendering/ParticulasRenderer.*`) does not know the
    emitter: it receives the system and draws what is there, like the other
    renderers.
  - The graphics backend gained a particle batch and an **additive blend mode**
    (`BlendMode`): fire and sparks add their color instead of blending with the
    background.
- Native game interface (`src/UI/`): the HUD the engine draws, without a web
  browser. It coexists with the web interface (`InterfaceComponent`): they are
  two different systems and a scene can have both.
  - The module is **pure CPU** (it does not touch OpenGL, glm or ImGui), so it
    is tested entirely in the headless targets, like `src/Particulas/`.
    `LienzoUI` places the widgets (the nine anchors, offset and size) and
    `SistemaUI` answers which widget has the mouse over it and which one was
    pressed. The interaction state is rebuilt every frame: it is not
    serialized.
  - The interface is built from objects: a `Canvas` at the root and one child
    object per element (`RectTransformUI` with `PanelUI`, `ImagenUI`, `TextoUI`
    or `BotonUI`). The data and its format come from the scene library.
    `RecolectorCanvas` (`src/Scenes/Juego/`) walks the hierarchy of each active
    Canvas and builds its `LienzoUI` every frame; the interaction state lives in
    the component and is not serialized.
  - In the editor, `HerramientaCanvas` (`src/Scenes/Editor/`) draws the
    selected Canvas over the scene view and edits its elements' rectangles
    with the mouse (move, handles and pivot, with undo); the math lives in
    `src/UI/EdicionRectUI.*`. The 3D gizmo is not used with those elements.
  - **Camera** and **World** mode Canvases are drawn in the 3D scene.
    `Canvas3D` and `PlanoCanvas` (`src/Scenes/Juego/`) give each one its plane
    (in front of a camera or on its Transform's XY) and cut the mouse ray with
    it; a closer `CubeCollider` or `EsfereCollider` blocks the click.
    `GeometriaCanvas` turns the layout into quads on that plane and
    `CanvasRenderer3D` draws them with the `ui3d` shader after particles, with
    depth testing; text uses the SDF atlas from `AtlasFuente`
    (`src/Rendering/UI/`). In the editor, `HerramientaCanvas3D` selects and
    drags their elements with a ray from the editor camera.
  - The renderer (`src/Rendering/UIRenderer.*`) is the **only** point of the
    system that knows about ImGui: it translates the layout's rectangles into
    `AddRectFilled` / `AddText` / `AddImage` of the foreground draw list. It does
    not know the component: it receives the already placed canvas.
  - The mouse reaches the HUD through `ImGuiIO` and `GameScene` processes it
    before the scripts run, so a script sees the click in the same frame. When
    the pointer is over a button, the game stops rotating the camera with the
    mouse (`EditorInput` asks the scene).
  - Click notification is **by polling**, not by callback: the engine only
    calls the scripts, never the other way round.
- Inspection API (`src/Inspeccion/`): the engine's public contract for external
  tools. The CLI (`FunshiEngineCLI`) is a **separate project** that consumes
  this contract; the engine publishes the API and the CLI uses it.
  - `IApiEscena` (`ApiEscena.h`) exposes: listing objects with combinable
    filters (component, tag, id, exact or partial name, object type and limit),
    viewing an object, viewing an object's components with their variables and
    values, creating/removing components, assigning a variable, querying the
    global position, creating objects, tagging them, saving and loading the
    scene. `versionApiEscena` versions this contract and is **independent** of
    `versionRuntimeScript` (the script cache): bumping one does not invalidate
    the other.
  - `PropiedadesComponentes` is the catalog of the variables of each component
    type (name, type, accepted values and the getter/setter pair). That list did
    not exist before: each GUI panel edited its component with its own cast,
    and there was no way to read or write a variable by name. Access always goes
    through the component's public getters and setters, never through the
    internal data: `Transform` keeps two copies of its state (the one it
    serializes and the one the render uses) and only the setters keep them in
    sync.
  - `TextoValor` translates between text and value (integer, float, boolean,
    vectors and enumerations by name). A value is **validated before** the
    command is queued, so invalid text does not leave the scene half-done.
  - Every API mutation goes through the `GestorComandos`, so it is undone the
    same way as in the editor. Since `GestorComandos::ejecutar` cannot fail, the
    API validates before queuing (existing object, known component type,
    catalog prerequisite met, interpretable value) and returns the reason for
    the rejection.
  - The scene is saved and loaded with a path **prefix**
    (`<prefix>BBDDObjetos.txt` is the index and `<prefix>/` the folder with one
    binary per object), just like the engine does when saving a project.
- Settings that code can manipulate: the public data shown by the component
  panels (`Settings*`) must have a writable counterpart in code: component
  setters and/or entries in the script tables
  (`ApiScriptGameObject`/`ScriptServices`, append-only). That way, whatever is
  adjusted with sliders/checkboxes in the inspector can also be generated and
  manipulated from scripts, and creating objects through code does not depend
  on the GUI.

### Entities, objects and components

- `Entity` is the real base of the scene: it owns its components
  (`ListaDE<Component*>` plus the owners), knows its place in the hierarchy and
  its origin transform, and implements the common part of serialization (the
  order of the blocks, the transform and the component list) and the global
  transform. The derived class only contributes its own attributes
  (`serializeLocalAtributes`/`deserializeLocalAtributes`).
- `GameObject` extends `Entity` and implements `Comparable<GameObject>`. It adds:
  an integer id, a name (`inputName[25]`), an auxiliary color (`auxColor`), a
  state (`bool`), the `update(dt)` cycle and the concrete binary serialization
  logic.
- `Modelos3D` extends `GameObject`. It loads geometry (vertices, normals,
  indices) through Assimp and additionally serializes the path of the model
  file. It has no draw method: the entity does not know the Rendering layer,
  and it is `SceneRenderer` that paints it through `MeshRenderer`.
- `GameObject` does not include the concrete components: it declares them, and
  whoever uses them includes their header. That way the domain does not drag in
  the physics component (or Bullet) or the model component (or Assimp). The
  plain `color` type (RGBA) lives in `TypeUtils.h` so the object does not
  depend on the `Color` component.
- The concrete components are: `Transform`, `Color`, `Model`, `Material`,
  `Light`, `AudioSource`, `Musica`, `InterfaceComponent`, `Grid`, `Script`,
  `EsfereCollider`, `CubeCollider`, `MallaCollider` and `RigidBody`. All of them
  inherit from `Component` and serialize their binary data.
- `ComponentFactory` centralizes creation by type name both from the GUI and
  during deserialization (`"CameraComponent"` accepts the `"Camera"` alias).
- The catalog also declares the **icon** of each component type (the path of
  the PNG inside `Imagenes/GUI-Image/Component-Image/`). The icon is **derived
  from the type** and is not serialized: the type name is already the scene's
  persisted data, so saving the icon too would duplicate the source of truth.
  The inspector paints it to the left of the component's name, resolved by
  `IResolutorIconos` (the rule reads the catalog; the texture is loaded on the
  GPU on demand).
- `Component` declares two serialization hooks (`serializeComponent` and
  `deserializeComponent`): they are the two methods each component implements.
  The base offers `saveComponent` and `loadComponent` as the engine's entry
  point; they forward to the hooks and are not reimplemented, so a component's
  serialization lives in a single place.
- `Component::onLoaded(GameObject&)` is the polymorphic post-load hook:
  `deserializeEntityComponents` applies `loadComponent()` and then the hook,
  without dispatching by type name. `Color` uses it to reflect its value in
  `GameObject::auxColor` (the inspector's buffer); any new component with
  post-load dependencies implements it instead of opening up the loading
  objects.
- `Transform` provides local and global transformations using GLM; it exposes
  matrix decomposition for ImGuizmo and shields its chain against NaN
  (non-finite values do not enter the state or the render).
- The physics chain: the colliders create the `btCollisionShape` (rebuilt if
  the radius changes), `RigidBody` connects it to the `PhysicsEngine` world, and
  the transform sync between object, collider and body is done with composed
  matrices (the owner's global T + the collider offset), not with loose deltas.

### Hierarchy and containers

- `ArbolEnlazado<GameObject*>` represents the parent-child hierarchy inside
  `SceneRegistry`. It does not free the objects it points to (ownership is in
  the vector).
- `ListaDE<GameObject*>` is a rebuildable linear view of `SceneRegistry`, used
  by the GUI, render, lighting and update. It does not own anything either.
- `TNodo` holds its children through a `ListaDE<TNodo<E>*>`; `DNodo` implements
  the nodes of doubly linked lists and `BNodo` those of the binary tree (with a
  recursive subtree destructor).
- The generic structures are header-only to allow template instantiation.
- State of the structures (see `tests/EstructurasTests.cpp`):

- **Used by the engine**: `ListaDE`, `PriorityListaDE`, `ArbolEnlazado`.
    ListaDE and ArbolEnlazado were fixed (node initialization, `addFirst`,
    freeing nodes in `remove` and destructors, deletion order in
    `deleteRoot`/`deleteInternalNode`/`deleteExternalNode`) and their behavior
    is covered by the suite.
  - **Available and tested, with no consumers yet**: `MinHeap`, `MaxHeap`,
    `ListMergeSort` and `ArbolBinarioEnlazado`. They were implemented (before
    they were empty stubs that the README took as done) and validated with the
    same tests, ready for the engine to use when needed.

### GUI

- `GeneralUserInterface` defines the common interface (`initGUI`, `contentGUI`, `printGUI`, `endGUI`).
- `GUIManager` acts as the factory and centralized registry of all the editor's
  windows. It exposes typed methods (`getMenuGUI`, `getTreeFilesGUI`, etc.),
  saves/restores the open/closed state of the windows and **owns the project's
  `FileManager`**.
- The file browser is a three-piece architecture: `FileManager` (a facade that
  owns the `GestorDeArchivos` model and the domain operations
  —create/rename/delete/copy/**move**— **plus all the system's native I/O**:
  folder/file selection dialogs, opening with the default app, symlink-safe
  directory listing and C++/Java script templates), `FileSelection` (shared
  navigation state) and the `TreeFilesInterface`/`ContentFolderInterface`
  views, which only talk to the facade (no `system()`/`popen()`/`ShellExecute*`
  or `directory_iterator` of their own).
  `FileSystemWatcher` notifies external changes (inotify) so the browser
  rescans.
  **Dragging** is handled by `SoltarEnCarpeta.h`, shared by both views: inside
  the grid dropping moves (with `Ctrl` it copies) and onto a tree row it always
  moves (cut and paste, no copy option); when moving, it publishes
  `ArchivosReubicados` so the project manager rewrites and saves the scene's
  references; that prefix comparison lives in `PathUtils::rutaBajo` and treats
  `/` and `\` as the same separator on Windows, because the browser brings
  paths from `std::filesystem` with `\` and the scene resolves them with `/`.
  **Renaming by right click** (grid and tree) lives in `RenombrarElemento.h`:
  the same modal in both panels and a single disk path that, if the change was
  made, publishes the same `ArchivosReubicados`; whoever renames still owns
  their navigation (the tree relocates `rutaVisible` and the branch's
  path-based expansion before rescanning). `GestorDeArchivos::renombrar` also
  refuses to overwrite an existing destination (same criterion as moving,
  allowing only the SAME element, e.g. for case changes);
  `GestorDeArchivos::mover` uses `rename`, which is atomic, and only falls back
  to copy+delete if the destination is on another volume; it refuses to
  overwrite an occupied destination or to put a folder inside itself. When
  loading the scene, `GameScene::loadScene` invokes the same module to heal
  broken references (it looks for the name under the project root): with a
  single match it repairs and saves; with several or none it warns in the log
  and does not guess.
  What comes from **outside** the project (dragging from the system's file
  explorer and pasting with `Ctrl+V` from the system clipboard) enters through
  two contracts, `IServicioDrop` and `IServicioPortapapeles`, which the editor
  injects into the facade: the files module knows neither the system API nor
  GLFW. `ReceptorDropGlfw` queues the dropped paths (the system delivers them
  outside the GUI frame) and `PortapapelesSistema` reads them from the
  platform's clipboard (`CF_HDROP` on Windows, `text/uri-list` on Linux), with
  the pure parsers in `PortapapelesParsers.h`. The import policy lives in
  `ImportarArchivos.h`: it copies without overwriting (it generates a unique
  name), copies folders recursively, and one failed source does not abort the
  rest.
- `SceneSelectedInterface` observes the injected scene and delegates editing
  operations to `EditorController`. It uses `GameObjectFactory` to create objects.
- `SceneObjectTree` draws the object tree (with drag & drop to reparent).
- `SettingsObjectInterface` inspects a selected `GameObject` and creates/updates
  the specific `Settings*` panels of each component present. The **"Gizmo
  active"** checkbox of `SettingsTransform` turns that transform's gizmo on/off
  (the object's or the collider offset's) without deselecting.
- `SceneMenuBarInterface` offers the Debug/Game controls and, during a
  simulation, Pause/Reset/Stop; transitions go through the orchestrator.
- `MenuGUI` is the facade of the `MenusGUI` package (main menu): `MenuModel`
  (pure logic) + `MenuView` (ImGui) + `StartMenuPresenter` (engine bridge).
  See `src/GUI/MenusGUI/README.en.md`.
- **Resolution-adaptive GUI:** the base font size is 15 px and `TemaEditor`
  scales paddings, radii and font with `EscalaInterfaz::vigente()` (the
  monitor's scale, or the one in Options if the user set it). A scale change
  (the option or `glfwSetWindowContentScaleCallback`) is reapplied in
  `MainBucle` before `ImGui::NewFrame()`. Rule for new code: no GUI size goes in
  fixed pixels; write `Ui::px(n)` (from `GUI/Tema/Escala.h`), which expresses
  `n` relative to the 13 px base font, or use
  `GetFrameHeight()`/`GetContentRegionAvail()`.

### Texts and languages

Every text the engine shows lives in a single file,
`src/Localizacion/Textos.inc`, in a **positional** format:

- The file has one block per language. Each block starts with
  `IDIOMA(number, "code", "name")` and the numbers go in order: `0` is Spanish
  (the base language), `1` English, `2` Portuguese (Brazil), `3` Russian, `4`
  German and `5` Japanese. The name is written in its own language
  (`"Español"`, `"Русский"`, `"日本語"`): it is what the combo shows.
- All blocks have the same **N** texts in the same order
  (`Localizacion::kCantidadTextos`). N is the distance between one language and
  the next.
- The text at position `i` of language `n` is at `n * N + i` of a single table.
  Code asks for it with `Localizacion::texto(numeroIdioma, Texto::Nombre)`;
  `Texto::Nombre` is position `i`, generated from block 0, so nobody writes
  loose numbers.
- The compiler checks (`static_assert`) that the languages are numbered in
  order and that each block has the same texts in the same positions: a missing
  or misplaced text does not compile.
- An empty text (`""`) in a language shows the one from language 0. A
  non-existent language number uses language 0.
- The configuration saves the **code** (`"es"`, `"en"`), not the number or the
  name, so reordering or renaming languages does not break what was saved. Old
  values (`"Espanol"` without ñ, `"English"`) are migrated on load.
- Adding a text: a `TEXTO(Nombre, "...")` line in **every** block, at the same
  position. Adding a language: `ExtractorTextosCpp --nuevo-idioma <code>
  <name>` appends the block at the end with empty texts and
  `--traducciones <json> --bloque N` loads them; it shows up in the language
  combo by itself. `idiomas-tests` fails if untranslated texts remain
  (`Localizacion::textosSinTraducir`) or if a character has no glyph in the
  fonts in `Fuentes/`.
- For ImGui, `Localizacion::etiqueta(Texto::X)` builds `"<text>###X"`: the ID
  does not change when the language changes. Modals translate the title and
  keep a fixed ID (`"###DialogoRenombrar"`); their `OpenPopup` uses that same
  ID.
- The editor's current language: `main` sets it at startup and `MainGUI` when
  the language changes (`Localizacion::fijarIdiomaActual`); windows read it with
  `Localizacion::tr(Texto::X)` and change immediately.
- Writing rules: the file is in UTF-8 and the texts keep their spelling
  (accents, ñ, `¿?`, Cyrillic, kana and kanji; they are drawn by the Noto font
  that `FuentesEditor` loads, and MSVC compiles with `/utf-8`). Spanish uses
  voseo ("Escribí", "Seleccioná") and only the first letter capitalized
  ("Eliminar carpeta"); English does too ("Delete folder"). Always whole
  sentences: no "del %s" with a loose word, because another language does not
  build the sentence the same way. Portuguese, Russian and German use the
  formal register; Japanese, the polite form (desu/masu) and full-width
  punctuation. Translations keep the same `%` specifiers in the same order (the
  tool and `idiomas-tests` check it).
- Tool: texts are moved from the code to `Textos.inc` with
  `ExtractorTextosCpp` (a separate repository, `TheOpenTool`).

Status: every text the editor passes directly to ImGui comes from `Textos.inc`
(start menu, menu bar, hierarchy, browser, inspector, status bar, export,
particles, terminal, cameras). Combo lists are built with `Texto` and
translated when drawn. Component names ("Add component" menu and inspector
headers) and the skybox faces too. Intentionally left out: the messages of the
inspection API and of the logs.

Window titles: each window keeps its internal name (`WindowNames::Settings`),
which is the key of the saved state, the dock and the mods. `ImGui::Begin`
receives `WindowNames::titulo(nombre)`, which builds `"Inspector###Settings"`:
ImGui computes the ID only from the part starting at `###`, so changing the
language does not create another window or move it. The dock looks up and
anchors with `WindowNames::idImGui(nombre)` (`"###Settings"`). When moving to
this scheme, the saved `imgui.ini` (which used `"Settings"` as the ID) stops
matching once and the windows go back to their default place.

### Persistence

- `SceneSerializer` is solely responsible for the `BBDDObjetos.txt` file and the
  individual `.db` files. It saves in pre-order: it writes each object's binary
  and records the path; it inserts `=>` to open a block of children and `<=` to
  close it.
- Loading rebuilds the scene **recursively** (`loadPreOrder` with marker
  look-ahead), restoring parents and children; it inserts each object directly
  into `SceneRegistry` through `EditorController`. The index is opened in
  **binary** mode (the look-ahead's `seekg(tellg())` is not reliable in text
  mode with CRLF, see `DocuTecnicoBugs.en.md` §7) and each line is validated
  against the strict pattern `ObjectN<integer>.db`: whatever does not match —or
  a child with id 0, which would read `ObjectN0.db`, the root's binary— is
  skipped with a warning.
- `Binario` wraps the binary streams used by the entities.
- `GameObject::saveEntity/loadEntity` coordinates its own binary serialization
  (global attributes, local attributes, components).
- The editor configuration is persisted in JSON with **a single source of
  truth**: `Configuracion/ConfigPersistence.{h,cpp}` (pure JSON, stateless) on
  top of `Configuracion/ProjectPaths.{h,cpp}` (paths), with
  `EditorConfig.{h,cpp}` as the stable facade that exposes `datos()` and
  `cargar*/guardar*` to main, scenes and tests. The **projects' life cycle**
  (`asegurarEstructuraProyecto`, `asegurarEstructuraBase`, `renombrarProyecto`,
  `eliminarProyecto`) is not implemented in EditorConfig: they are
  **delegations to `ProjectManager`**, the sole owner of the CRUD, the
  migrations of the old structure and the cross-device copy fallbacks (the
  migration moves loose folders at the data root into `Proyects/`; the
  engine's reserved folders —`Proyects`, `Configuraciones`, `Exportaciones`,
  `Mods`, `cache` (mods cache), `logs`, among others— are excluded by
  `ProjectPaths::esReservado`). The policy for which project stays open at
  startup (menu unless `--proyecto`, and whether it is the first start) lives
  isolated, with no disk or UI, in `Configuracion/ProyectoInicial.h`. The
  orchestration of the whole project flow on top of this facade (what it does at
  startup, when entering, saving, renaming, deleting, exporting, and which
  `imgui.ini` is current) lives in `Proyectos/GestorDeProyectos` (extracted from
  `main.cpp`). It saves two files next to the binary (Linux and Windows), and
  each field goes to one or the other depending on whether it is a preference of
  the machine or of the open project:
  `<directorioEjecutable>/FunshiEngine-DATA/Configuraciones/Configuracion.json`
  (**general**: last project, language (code `es`/`en`), camera sensitivity,
  movement sensitivity and appearance profile) and
  `Proyects/<project>/Memory/ConfiguracionProyecto.json` (**per project**: gizmo
  operation and coordinate system, cameras window, open/closed state of the
  `GUIManager` windows and active camera by id).

Tolerant of missing or corrupt files: the defaults live in
  `EditorConfig.h`/`ConfigPersistence.h`.
  The `FunshiEngine-DATA` root is not always
  `<directorioEjecutable>/FunshiEngine-DATA`: `ProjectPaths::directorioBase()`
  resolves it by testing whether it is writable and, if not, falls back to the
  user's data folder (`%APPDATA%` on Windows, `$XDG_DATA_HOME` or
  `~/.local/share` on Linux). See "Resolving the data root" below.
  - **Atomic write**: `ConfigPersistence::escribirJson` writes to
    `<file>.tmp` and renames it over the original; an interruption halfway
    through does not leave a truncated JSON or stray temporary files.
  - **Deferred save of the general config**:
    `EditorConfig::solicitarGuardadoGeneral` queues the live changes from
    Options and `volcarGuardadoGeneral()` (called by main once per frame) writes
    at most once every `kIntervaloEscritura` (250 ms); `guardarGeneral()`
    (Ctrl+S, exit, reset) flushes what is pending without waiting.
  - The `imgui.ini` layout is also saved next to the project (not in the CWD).
- `Proyects/<project>/Memory/Rendimiento.json`: the game's performance switches (profile, drawing, quality, shadows and physics), edited in the **Project performance** window. `Configuracion/ConfigRendimiento.h` (no GL, header-only) reads and writes it atomically, clamps each value to its range and keeps the keys it does not know. The editor loads it when opening the project and the exported game from `Data/Rendimiento.json` (the desktop and Android exporters copy it). Without the file, the values reproduce the usual behaviour. The rest of the engine reads it through `ConfigRendimiento::actual()`. Back-face culling (`dibujado.descarteCarasTraseras`): `MeshRendererDibujo` turns on `GL_CULL_FACE` per draw except for double-sided materials (`IMaterial::esDobleCara()`, saved as Material v4 `FMtD`; without it v3 `FMtC` is still written) and flips the front face under negative scale. `ProjectManager` creates new projects with culling on, and `AssimpMeshLoader` warns when most of a model's faces are flipped (`Mesh::proporcionCarasInvertidas()`). With `dibujado.ordenarObjetos` the scene pass gathers the visible meshes and sorts them with `Rendering::ordenarDibujos` (`Rendering/Escena/OrdenDibujo`): opaque by distance band, material and front to back; transparent last, back to front; debug markers go after. Always, without a switch: `ShaderProgram` does not upload a uniform that already has that value (only while it is the active program), and an opaque region that does not reach the horizon fade is drawn without blending. With `dibujado.instanciado` and if the backend has `glDrawElementsInstanced` (`IRenderBackend::soportaInstanciado()`), `Rendering::agruparInstancias` groups opaque copies without bones that share the mesh, the material signature (`mezclarFirmaMaterial`: values, not pointers) and the determinant sign; each group is drawn with `drawMeshInstanced` (matrices in attributes 7-10, `uInstanciado` in the mesh shader). `PasadaSombras` builds a signature per map (`Rendering/Sombras/CacheSombras`: light matrices, map texture and resolution, each mesh and terrain touching its volume; with terrain also the camera) and, with `sombras.estaticasCacheadas`, does not redraw the slot if the signature matches the last complete draw; a caster with bones invalidates the signature. With `calidad.lod` and `calidad.lodAutomatico`, `Rendering/Mallas/NivelesDetalle` (meshoptimizer, locked borders) builds index levels over the same vertices; `MeshRenderer::obtenerGpu` uploads them in the same EBO after the mesh indices (`MeshGPU::fijarIndicesBase`), and the scene pass picks the level with `DescarteObjetos::fraccionPantalla` and `elegirNivelDetalle` (also part of the instancing key).
- A project's folder: `Proyects/<project>/` with `Memory/` (scene, project
  configuration and `imgui.ini`) and the assets root `src<project>/` (meshes,
  textures, materials and the asset folders the user creates: effect profiles
  generated from the effects window end up in `src<project>/Particulas/` and
  prefabs in `src<project>/Prefabs/`). Those paths come from `ProjectPaths`
  (`directorioSrc`, `directorioScripts`), including the standalone game
  exporter, which asks for them there through `Exportador/RutasExportacion.h`
  (pure logic, header-only) instead of composing them from the project folder:
  when they were composed by hand the copies were silently skipped and the
  exported game came out without sounds, without the user's scripts and
  without configuration.
- The engine only creates `Memory/`, `src<project>/` and its global `Mods/`
  folder: the asset folders (`Sonidos/`, `Scripts/`, the project's `Mods/`) are
  created by the user from the browser. Assets are referenced by path, so none
  depends on a specific folder.
- Known limitation: binary serialization has **partial** versioning (several
  components carry a magic and a version, and the scene validates the index
  strictly, but there is no global versioning per component type or formal size
  validation): a change in the attribute structure of an unversioned component
  still invalidates saved scenes.

### Dynamic scripts

- `Script` (component) orchestrates the module's life cycle and saves the
  values of the fields (`SerializeField`) in the scene's binary serialization.
- `ScriptRuntime` registers the backends by extension, compiles/loads the source
  and applies hot reload by comparing the modification date (it keeps and
  re-injects the values by field name).
- `IScriptBehaviour` defines the interface: `onStart`/`onUpdate`/`onStop` and
  `camposReflejados()`; the engine injects the
  `MotorScript::ApiScriptGameObject` table (name, full transform with
  rotation/scale getters, log, and horizontal/jump control on `RigidBody`) and
  the `MotorScript::ScriptServices` table (audio and music by path, object
  lookup by name, id or tag, and keyboard queries through `InputScripts`,
  injected by `GameScene` when the simulation starts) so the script does not
  link against the engine. Both tables follow APPEND-ONLY versioning with a
  final `version` field for runtime guards. The positions of the transform API
  are local. During shutdown, GameScene keeps the services until `onStop`
  completes, stops the audio handles started by scripts and then disconnects
  the context, without affecting the components' audio ownership.
  `InputScripts` exposes keyboard edges and the mouse delta in pixels during the
  current frame.
-   `BehaviourReflection` implements macro-based reflection (`REFLECT_INICIO`,
  `CAMPO`, `ARRAY`, `GRUPO`, `GRUPOS`, `COMPONENTE`, `FIN`), the conversion of
  typed values and the self-describing binary serialization of the fields.
- A reference to a component of another object (`TagTipo::Componente`, macro
  `REFLECT_COMPONENTE(campo, "Tipo")`) is serialized by the **name of the owner
  object**. The engine resolves it with two hooks that `GameScene` injects
  (`fijarResolverComponentes`): name+type → pointer, and pointer → owner name.
- The API covers physics properties (mass, per-body gravity, friction, freeze),
  global gravity and object management (create/clone/destroy, add collider and
  body) with a queue deferred to the end of the frame; `ClonadorObjetos` (deep
  copy through a serialization round trip) is shared by scripts and the
  editor's Ctrl+C/V (`EditorController::duplicarObjeto`).
- `BackendCpp` compiles the `.cpp` to `.so`/`.dll` with the configured compiler
  and loads it with `dlopen`/`LoadLibrary`; `BackendJava` (optional,
  `-DFUNSHI_JAVA=ON`) compiles with `javac` and runs on a JVM loaded
  dynamically through JNI. Java reaches the same object functions and scene
  services through the native functions of `Nativo`, without linking directly
  against the modules. The C++ and Java caches include the script runtime
  version, so an API/runtime change recompiles the sources, and no binary ABI is
  offered between engine versions.
  The choice of the Java toolchain lives in `Behaviour/Backends/ResolucionJdk.h`,
  which is pure code (no JNI, so it can be tested headless): it walks the
  candidate roots in a fixed order and **pairs** `libjvm` and `javac` from the
  same root, so the `.class` is compiled with the same JDK that runs it (with two
  different toolchains, a `javac` newer than the JVM produces
  `UnsupportedClassVersionError`, which the engine reported as "class not
  found"). `FUNSHI_LIBJVM` and `JAVAC` still take precedence over the search; if
  the chosen root has no `javac` (it is a JRE), no other compiler is looked for.
  The library `FindJNI` provides arrives baked in as the path of the **file**,
  not as a root: it is resolved separately and only if that file exists on the
  machine, because when passed through the list of roots it was always
  discarded (it looked for `<file>/lib/server/libjvm.so`). Text crossing the JNI
  boundary (`NewStringUTF`) is converted to UTF-8 with
  `std::filesystem::path::u8string`, which on Windows converts the native ANSI
  encoding to UTF-8; the paths that go to `JavaVMOption` and to
  `Proceso::ejecutar` are deliberately left narrow, because those APIs use the
  native encoding.
  The flags the script is compiled with live in
  `Behaviour/Backends/ComandoCompilacionCpp.h` and follow the same CRT contract
  as the engine (`/MD` or `/MDd` depending on the configuration, plus `/EHsc`):
  reflection crosses the `.dll` boundary with STL objects that one module
  allocates and the other frees, so a different CRT (e.g. the static `/MT`)
  separates the heaps and corrupts memory.
- The editor (`SettingsScript`) draws the reflected fields (scalars, arrays,
  groups, references to `GameObject` and to components such as
  `InterfaceComponent`, assignable by dragging from their inspector) and
  triggers recompilation.
- Which compiler is invoked is decided by `BackendCpp::compilador()` with the
  same criterion as the rest: `FUNSHI_CXX` from the environment if set (it
  always wins), the value CMake bakes in **only if it exists on disk** —the
  baked path belongs to the machine that built it, and does not exist on the
  user's—, and otherwise `cl` from the PATH when there is an MSVC toolset on the
  machine, or `g++` on the other platforms. The MSVC environment comes from
  `vcvars64EnRaices`, which looks for `vcvars64.bat` two levels below the Visual
  Studio roots (`<root>/<year>/<edition>` and also the Build Tools, which hang
  the same way); with Visual Studio present, plain `cl` is invoked because the
  vcvars environment itself puts it in the PATH, so the engine is not tied to
  the installed version. Both decisions live as pure functions in
  `ComandoCompilacionCpp.h` (`elegirCompilador` and `vcvars64EnRaices`, the
  latter taking the roots as a parameter) so they can be tested with fake paths,
  without depending on Windows.
- The headers the script includes when compiled (`Behaviour/IScriptBehaviour.h`
  and the three it pulls in) are resolved with `RutaCabecerasScript`: the
  engine receives the sources folder through `FUNSHI_SRC_DIR`, which the package
  leaves as the relative name `include` and the editor resolves against the
  executable's folder (the development build overrides it with the checkout's
  absolute path). Without that folder the backend warns before invoking the
  compiler, instead of letting it fail with a non-existent `-I`.

### Web game interfaces

Game graphical interfaces (HUD) are written in HTML/CSS/JS and mounted on an
embedded web engine. The subsystem lives in `src/WebUI/` and follows the
Strategy + registry pattern of the audio and script backends:

- `InterfaceComponent` stores only the path of the `.html` (with its placement:
  anchor, offset, size and `z`); the web engine resolves relative resources
  (CSS, JS, images) by itself.
- `IWebUIBackend` is the web engine's contract: `ejecutarSubproceso` (the web
  engine's subprocess role, before anything else in `main`), `inicializar`
  (startup once per process, with GL ready), `bombear` (message loop per frame),
  `cargar`, `redimensionar`, `actualizar`, `establecerEstado` (hands the JSON
  state to the page), `leerSalida` (collects `FunshiUI.salida`), `render`
  (which returns the texture handle for ImGui), neutral input (mouse with
  `BotonRatonWebUI`, wheel, keyboard by GLFW code and focus), `descargar` and
  `apagar`. None of those methods has default behavior: each backend declares
  them, so an incomplete backend does not compile instead of inheriting a
  silence the engine cannot see.
- `WebUIRuntime` is the dispatch facade: it keeps a registry of backends and
  selects the active one (by configuration, falling back to the null one on an
  unknown name). It exposes the global cycle (`ejecutarSubproceso`,
  `inicializar`, `bombear`, `apagar`, which `main.cpp` and `main_juego.cpp`
  invoke) and forwards each view's cycle to the active backend. It is the only
  door the rest of the engine uses.
- `BackendNullWebUI` runs the full cycle without a web engine or GL, for
  headless tests and CI.
- `BackendCefWebUI` is the real backend on top of CEF 154 (Chromium): one
  off-screen (OSR) window per view, BGRA bitmap to texture through
  `updateTexture2D`, JS output through a sentinel in `console.log`, keyboard
  through a GLFW→VK map. It lives in its own C++20 unit (`BackendCef.cpp`, pimpl
  with no CEF headers anywhere else) and is only compiled with
  `-DFUNSHI_CEF=ON` (requires `-DFUNSHI_WEBUI=ON`); CMake downloads the pinned
  distribution under the build dir and copies the runtime next to the binary.
  Without CEF the runtime falls back to the null one.
- `EstadoInterfaces` keeps, per live interface, two JSON trees: the **state**
  the engine hands to the page and the **output** the page returns. They are
  handled through JSON Pointer–style paths. It is pure logic (pimpl +
  nlohmann), with no GL or backend, and scripts manipulate it through the
  services table.
- `VistasWebUI` governs a scene's live views (one per active interface): it
  registers them, reloads when the `.html` path changes or when the file changes
  on disk (`mtime` stamp, the scripts' `cambioElFuente` pattern), resizes,
  hands over the pending state, collects the output, advances and discards the
  ones that stop being active.
- `GameScene` collects the active interfaces (`InterfacesJuego`), syncs
  `VistasWebUI` with the size of the game area and its `EstadoInterfaces`, and
  draws each view with its texture through ImGui's *draw list*, respecting the
  `z` order. In the editor it also paints the dockable `Interface view` window
  with the view of the selected interface (preview + local input with focus on
  hover).

---

## 5. External dependencies

| Dependency | Use | Integration |
|---|---|---|
| GLFW | Window, OpenGL context and input events | `find_package(glfw3)` |
| OpenGL 3.3 core | Rendering (shaders, VBO/VAO, FBO) through `GLFuncs` | `find_package(OpenGL)` (without GLU) |
| Bullet Physics | Physics and collisions (btDiscreteDynamicsWorld) | `find_package(Bullet)` with a fallback to the classic targets. It is built **without RTTI** (vcpkg installs `bullet3` with `USE_MSVC_DISABLE_RTTI=ON`), so shapes are identified by their "shape type" (`TiposShapeBullet`) and never with `dynamic_cast`. |
| Assimp | 3D model loading (optional through `USE_ASSIMP`) | `find_package(assimp)` |
| GLM | Math for Transform and cameras (`GLM_ENABLE_EXPERIMENTAL`) | Uses `External/glm` if it exists; otherwise the system's `find_package(glm)` |
| nlohmann/json | `EditorConfig` (configuration persistence) | Vendored in `External/nlohmann` |
| Dear ImGui | Editor interface | Integrated in `src/ImGui/` |
| ImGuizmo | Transformation gizmos | Integrated in `FunshiEngineGL/ImGuizmo/` |
| ncurses / X11 | Linking on Linux | `find_package(Curses)` + X11/Xrandr/Xi |

On Windows `opengl32` and `dbghelp` (stack traces of `RuntimeException`) are
also linked. `glu32` is no longer linked: without immediate mode there is no
`glu*` left in use.

---

## 6. Code organization

The general convention is one `.h`/`.cpp` pair per class. The exceptions are:

- Generic data structures, which must be header-only for template instantiation.
- Small components and some GUI interfaces, partly inline because of the current coupling.
- Third-party headers, which keep their original organization.

### 6.1 Subfolders per module

Modules with many files are grouped into subfolders by responsibility (no
folder level gathers more than about ten loose files):

| Module | Subfolders |
|--------|-------------|
| `Objetos/Componentes/` | `Nucleo/` (Component, ComponentFactory, CatalogoComponentes), `Escena/` (Transform, CameraComponent, Light, Grid), `Render/` (Model, Material(es), resolvers, Color, Skybox, SpriteRenderer), `Audio/`, `Interfaz/` (InterfaceComponent, CanvasUI), `Juego2D/` (Tilemap, Animador2D), `Efectos/` (EmisorParticulas, EfectoPantalla), `Scripting/` (Script), `Colliders/`, `RigidBody/`, `Sombras/` |
| `Rendering/` | `Lineas/`, `Mallas/` (MeshGPU, MeshRenderer, DibujoModelo), `Cielo/`, `Render2D/` (Sprite, Tilemap, Particles, UI), `Escena/` (SceneRenderer, RenderTarget, ProyeccionCamara, DescarteObjetos), `Texturas/`, `Sombras/`, `Shaders/`, `Backend/`, `Preview/`, `Efectos/` (EfectosPantalla, PasadaEfectos, ResolucionEfectos, ReflexionUniforms, VistaPreviaEfecto, PlantillaEfecto), `Estadisticas/` (EstadisticasCuadro) |
| `Comandos/` | `Objetos/`, `Componentes/`, `Transform/` (`IComando.h` and `GestorComandos.h` at the root) |
| `Scenes/` | `Serializacion/`, `Editor/` (EditorController, GizmoController), `Registro/` (SceneRegistry), `Juego/` (InterfacesJuego, CameraFrameSafety, Canvas3D, PlanoCanvas); `GameScene` at the root |
| `Assets/` | `Mallas/`, `Imagenes/`, `Tiles/` (`AssetPath.h` and `AssetException.h` at the root) |
| `Mods/` | `Formato/` (ZIP, manifest, version), `Carga/`, `Api/` |
| `FileManager/` | `Portapapeles/`, `Drop/`, `Procesos/` |
| `Particulas/` | `Perfil/` (reading/writing the profile) |

### 6.2 Files split by size

No file of the engine's own goes over 450 lines (third-party ones —ImGui,
miniaudio, stb, json, miniz, ImGuiColorTextEdit— stay as they come). The
exception is `Localizacion/Textos.inc`: it is a data file with all the texts
and it grows with every language, so it is not split. A large class is spread
over several units with the same prefix and one responsibility each, for
example `GameScene.cpp`, `GameSceneSimulacion.cpp`, `GameSceneCamaras.cpp`,
`GameSceneGUI.cpp`, `GameSceneUpdate.cpp`, `GameSceneScripts.cpp` and
`GameSceneFrame.cpp`. What they share (includes, constants, helper functions)
lives in an internal header `<Name>Detalle.h` that only those units include:

- stateless helpers keep internal linkage (one copy per unit);
- the ones with their own state (local `static` variables) and the global
  variables of the original unit have a single definition and are declared
  `extern` in the internal header;
- the types the units share go in the `<Name>Detalle` namespace.

The editor starts in `main.cpp` (`EjecutarMotor`), which creates the objects
and calls the phases in `MainArranque.cpp`, `MainGUI.cpp` and `MainBucle.cpp`
with a `ContextoEditor` (see `MainDetalle.h`).

`CMakeLists.txt` automatically discovers the `.cpp` and `.h` files under `src/`
through `GLOB_RECURSE CONFIGURE_DEPENDS`. New implementation files join the
build without listing them by hand. ImGui's files are collected separately
from `src/ImGui/` and ImGuizmo's from `ImGuizmo/` (outside `src/`).

Besides the executable, the project defines **fifty-one headless test
targets** registered in CTest (`scripts-java-tests` is only registered with
`-DFUNSHI_JAVA=ON`; twenty-seven of them only exist with `BUILD_ENGINE=ON`
—`catalogo-componentes-tests`, `comandos-tests`, `emisor-particulas-tests`,
`escena-serializacion-tests`, `exportacion-tests`, `iconos-componentes-tests`,
`iluminacion-tests`, `inspeccion-escena-tests`, `interface-component-tests`,
`interfaces-juego-tests`, `malla-regiones-tests`, `manifiesto-assets-tests`,
`materiales-regiones-tests`, `orquestador-estado-tests`, `prefab-tests`,
`preview-material-tests`, `primitivas3d-tests`, `scripts-java-tests`,
`serializacion-tests`, `shaders-tests`, `sombras-tests`, `tema-tests`, `widgets-tests`, `rotacion-euler-tests`,
`tilemap-tests`, `canvas-tests` and `webui-runtime-tests`—; the remaining
twenty-four also build with `BUILD_ENGINE=OFF`):

- `filemanager-tests` (190 on Linux; 181 on Windows with MinGW, 183 with MSVC):
  exercises `GestorDeArchivos`/`FileManager`/`FileSystemWatcher` against a
  temporary project, without windows or a graphics stack; it includes dragging
  with explicit invalidation of the grid cache in the source and destination
  folders, renaming by right click in the browser views and folder creation
  (`CrearCarpeta`, shared by tree and grid: it validates the name, warns about a
  repeated name without closing the modal and bumps the counter only once). Also
  the pure logic of `SelectorArchivoCubemap` (the cubemap's extension filter and
  the warning about missing faces or mismatched resolutions), which, living
  outside the modal's drawing, is exercised here without creating an ImGui
  context.
- `importar-proyecto-tests` (24): "Import project" from Configure project. It
  recognizes the project by its folder or its `.fnep` (also a folder renamed by
  hand), rejects what is not a project, what does not exist and what is already
  in `Proyects/`; the copy leaves a single `.fnep` with the right name, does not
  touch the source or leave the temporary folder behind; with a different name
  it renames `src<Name>`; a repeated or invalid name imports nothing.
- `importar-archivos-tests` (45): importing files that come from outside the
  project (dragged from the system's file explorer or pasted with Ctrl+V): the
  copy overwrites nothing and generates a unique name (`a.txt` → `a (1).txt`),
  folders are copied recursively, a non-existent source gives an error without
  aborting the rest, and the clipboard parsers are tested as pure functions
  (Linux's `text/uri-list` with paths containing spaces and non-ASCII, and
  Windows's `DROPFILES` block in ANSI and UTF-16, with its conversion to UTF-8).
- `proceso-tests` (30): the shell-less process runner `Proceso`: byte-by-byte
  argv round trip (the binary relaunches itself copied into a folder with
  spaces, with hostile arguments), exit codes, log truncation, the "append"
  mode (several stages write to the same file without overwriting each other),
  `cwd`, extra environment, the `citar()` table and, on Windows, the raw
  `cmd.exe` recipe for the vcvars harvest.
- `configuracion-tests` (174): JSON round trip of `EditorConfig` (general and
  per project, with `ConfigPersistence`/`ProjectPaths`), tolerant loading of
  missing/corrupt/partial files, precedence of the modern keys over the legacy
  `menu/*`, `restablecer`, atomic writing and deferred saving, the initial
  project policy `ProyectoInicial::resolver`, the sky colors (kept exactly as
  saved —a light sky included— and only components outside `[0, 1]` are
  clamped), the `rutaBajo` prefix comparison (on Windows `/` and `\` are
  equivalent and case is ignored; on Linux it stays case-sensitive), and the
  choice of the data root (`ProjectPathsDetalle::elegirRaizDeDatos`: next to the
  executable if it is writable there; otherwise the user's data folder,
  migrating whatever was already next to the executable).
- `eventbus-tests` (17): subscribe/publish/unsubscribe of the typed GUI channel.
- `menu-tests` (91): pure menu logic (translation, change observer —without
  notifying when an identical appearance is reapplied— and reset) and
  `Localizacion` (numbered languages, position `numeroIdioma * N + texto`,
  fallback to language 0, migration of old language names).
- `assetmanager-tests` (95): Flyweight cache of meshes (`AssetPath` paths, with
  the UNC and `\\?` prefixes preserved when normalizing) and `Mesh` geometry with
  `computeBounds`, `computeNormals` —including the `soloFaltantes` mode for
  assets that mix sub-meshes with and without normals— and `computeTangents`;
  a shared registry with an artificial loader.
- `texturemanager-tests` (15): Flyweight cache of CPU images (without touching
  the graphics stack).
- `estructuras-tests` (91): `ListaDE`, `ArbolEnlazado`, `PriorityListaDE`,
  `MinHeap`/`MaxHeap`, `ListMergeSort` and `ArbolBinarioEnlazado`; plus the
  `Throwable` contract (the message reaches intact whoever catches the
  exception as `std::exception`).
- `rendering-tests` (199): geometry of the modern pipeline's lines
  (`LineBuilder`): expansion of each segment into the quad the shader widens,
  per-endpoint color (the grid's fade), polylines, edges with out-of-range
  indices and a 12-edge box; plus the axis guide (`GuiaEje`): origin and
  direction in world space, local direction rotated with the object,
  normalization against scale, per-axis colors, the effective color that moves
  the axis away from a grid of the same color without losing the convention (X
  red, Y green, Z blue) or its opacity, clipping the line to the horizon with
  the 3D distance to the camera, per-vertex fade and the defensive rejections
  (invalid axis, NaN/Inf, degenerate axis, degenerate horizon, line outside the
  horizon); plus the floor fade (`Difuminado`): the start derived in constant
  proportion from the chosen radius, the clamped radius (finite, huge, negative
  and zero) and the shape of the curve, which does not depend on the radius;
  plus the effective colors of the gradient sky (`Cielo`): both ends with B/W
  and theme resolved; and the identity of the Skybox cubemap (`CacheCubemap`):
  the key that decides how often to upload it to the GPU again changes only if a
  path or its modification date changes; and which aids the scene view draws
  with Shaded | Wireframe and Grid | Gizmos (`OpcionesVistaEscena`), none in
  Game. CPU only, no OpenGL.
- `scripts-tests` (173): `SerializeField` reflection (scalars, arrays, nested
  groups and references to components through `REFLECT_COMPONENTE`, with their
  resolution by the owner object's name) and its binary round trip; the flags
  contract `BackendCpp` compiles scripts with (CRT, `/EHsc`, compiler family,
  ARGV built without a shell or redirection); resolving the script's headers
  folder (`RutaCabecerasScript`: the checkout's absolute path or the relative
  name `include` resolved against the executable's folder in the installed
  app); discovering the MSVC toolset on the user's machine (`vcvars64EnRaices`,
  with the roots as a parameter so it can be tested with a fake tree: two
  levels, which is where the Build Tools hang, and the first root by
  preference) and the decision of which compiler is invoked
  (`elegirCompilador`: environment override, baked value only if it exists on
  disk, `cl` from the PATH if there is a toolset, or `g++`); the vcvars
  environment harvest (raw `cmd` recipe, UTF-16 parser, multi-sz block); the
  toolchain probe contract (null device `NUL`/`/dev/null` opened by the runner,
  without `std::system`); pairing `libjvm` and `javac` from the same JDK root
  (`ResolucionJdk`, with its environment overrides and deducing the root from
  the library path in the POSIX and Windows layouts, checking that the compiler
  passed to the process is executable, and that the library baked in by CMake
  —which is the path of the file, not a root— is only used if that file exists
  on the machine, as a last resort) and the parity of the installer's JDK
  requirement (which demands `jvm.dll` **and** `javac.exe`).
- `scripts-runtime-tests`: compiles a real `.cpp` with `BackendCpp`, loads it
  with `dlopen`/`LoadLibrary` and runs the cycle + hot reload, checks that a
  second component on the **same** source reuses the already up-to-date
  artifact instead of linking it again, and that without the engine headers
  the backend warns with its own message (SKIP 77 only if the build compiler
  probe fails; with MSVC, `BackendCpp` gets the toolset environment from
  `vcvars64.bat`).
- `scripts-java-tests`: end-to-end test of the Java (JNI) backend; only with `FUNSHI_JAVA=ON`.
- `model-serialization-tests` (16): binary serialization of the `Model`
  component (length-prefixed path; regression of the core dump when loading
  scenes with long paths).
- `audio-tests` (25): `AudioEngine` with `NullAudioBackend` (the command queue
  contract: playback by path, handles, queuing, stopping, volume) and the music
  queue with a fake backend (the track list by path, its playback, the bus,
  silence, stopping and the scene tick).
- `interface-component-tests` (16): binary serialization of `InterfaceComponent`
  (path of the `.html` + placement): round trip of the new format and reading
  the old format (name only) without consuming extra bytes, which would
  misalign the rest of the object.
- `interfaz-ui-tests` (113): the native game interface (pure CPU, it also runs in
  the build without the engine): placement of the widgets with the nine anchors
  and their offset, recomputing the layout when the screen size changes, lookup
  by identifier, changing text and visibility, mouse hit testing on a widget and
  the press edge (a click is marked only in the frame it happens), stacking (the
  widget on top gets the mouse) and the invisible widget (it is neither drawn
  nor receives the mouse).
  Also mouse editing: fitting the screen in the view, moving, resizing from
  each edge with the opposite one fixed and moving the pivot without moving
  the rectangle.
- `canvas-tests` (99): the Canvas built from the hierarchy: only active
  Canvases that do not hang from another one are collected, the drawing order,
  the rectangles and scaling to another resolution, the button with its image
  and text, panels and images blocking the mouse while texts do not, and
  elements only being added inside a Canvas.
  Also the resolved elements with their parent rectangle, the outermost
  Canvas of an object and whether it is inside a Screen-mode Canvas.
  Also the plane of the Camera and World modes, the ray cut, the order of the
  hits and occlusion by a `CubeCollider`.
- `atlas-tests` (26): the `AtlasFuente` SDF atlas: ASCII, Latin-1 and € glyphs,
  the `?` fallback, the width of a text, UTF-8 decoding, line breaking and the
  geometry of a panel and a text on the plane.
- `barra-progreso-tests` (8): `BarraProgresoTexto` (format of the Status
  window's bar, clamped for `hecha > total` and `total == 0`).
- `webui-runtime-tests` (57): `WebUIRuntime`, `VistasWebUI` and
  `EstadoInterfaces` on the null backend: backend selection falling back to the
  null one on an unknown name, the life cycle of a view without a web engine
  (`cargar`→`actualizar`→`render`→`descargar`), a scene's view manager
  (registration, reload when the `.html` path changes or when the file changes
  on disk by `mtime`, resizing and discarding the ones that stop being active),
  per-interface state through JSON Pointer paths and the exchange of the
  pending/forgotten state in the views cycle.
- `shaders-tests` (35): the `#include` preprocessor of the embedded GLSL (the
  include is inserted in place; nested includes, a missing include, a cycle and
  the nesting limit give a clean error) and the shader manager (one program per
  name, compiled once and shared among those who ask for it).
- `sombras-tests` (91): the light matrix (view from the light and orthographic
  projection, with the degenerate cases: light without direction, invalid
  radius or range), the directional light snapped to the texel grid, the spot in
  perspective, the 6 cubemap faces with OpenGL's convention, the `Sombras`
  component with its settings and the selection of casters (the map limit and
  the order in which they are chosen).
- `musica-tests` (84): the music player with a fake backend: the ordered track
  list (by path), playback, crossfade (the outgoing track goes down while the
  incoming one goes up), automatically moving to the next track when the current
  one ends or when only the fade is left, the end of the list (with or without
  repeat), stopping with and without a fade and the bus volume.
- `iluminacion-tests` (17): collecting the scene's lights (the order in which
  they are visited, the data that comes from each object's `Transform` and the
  slot limit) and the parallelism between the light list and the owner list: the
  shadow pass uses the light's index to know which light each map belongs to, so
  the two lists cannot drift apart.
- `tema-tests` (39): `TemaEditor` (applying the `Apariencia` profile): the accent
  reaches every ImGui role and B/W mode leaves the palette monochrome; the
  interface scale does not accumulate when reapplied and stays clamped.
- `widgets-tests` (59): Inspector controls (`GUI/Widgets`): the box leaves its
  header as the last item, honors its initial state, narrows the content's right
  edge and does not leave the draw list split; the label takes 38% and vectors end
  aligned at the edge.
  It also covers the segmented groups (`anchoGrupo` measures what is drawn, no
  change without a click), the `hastaAbajo` box that reaches the bottom without a
  scroll bar and the panels' logic: case-insensitive search, object icon,
  Content breadcrumbs and Console grouping.
- `rotacion-euler-tests` (30): converting the `Transform` rotation (angle + axis)
  to Euler degrees and back, comparing the matrices the engine builds.
- `idiomas-tests` (25): the six languages of `Textos.inc` in order and with
  their own name, no untranslated text, the same `%` as language 0 and a glyph
  in Noto Sans / Noto Sans JP for every character of every text.
- `comandos-tests` (77): editor undo/redo (7 commands, a multi-step redo chain,
  a 50-entry limit and the description of the applied command).
- `manifiesto-assets-tests` (37): the `SceneAssets.json` manifest (JSON round
  trip of mesh, textures, script and the six cubemap faces, tolerance of corrupt
  manifests and precedence over the `.db`).
- `mods-tests` (243): the `.fmod` mod system: parsing and validation of
  `ManifiestoMod.json` (mandatory fields, `esquemaVersion`, `id` with the
  `Author.Name` format, native `tipo`), semver and ranges (`versionMotor`,
  `versionMin`), reading the manifest from the ZIP and extraction rejecting
  `../`/absolute paths (anti zip-slip), and discovery in `Mods/` with
  topological order, cycle detection, rejection of duplicate `id`s, dependency/
  conflict/engine-version checks, engine vs project scope and reporting to
  `RegistroDiagnosticos`. The test `.fmod` files are generated with miniz's
  writer. Native loading is exercised with real binaries: the
  `mods-test-plugin-a/b` targets (shared libraries that export
  `funshi_mod_api`) and `mods-test-plugin-sin-simbolo` are packaged as `.fmod`
  and actually loaded, covering extraction to the cache, initialization, the
  reverse unload order and the rejections (no entry point, no binary in the
  package, no exported symbol). The panel registry and the services table are
  covered separately: registering panels (with their window key unique per mod
  and panel), attribution to the running mod, per-window open/closed state,
  removing the panels when the mod is unloaded, `version` at a fixed offset, and
  routing scene data queries to the injected source.
- `orquestador-estado-tests`: Debug/Game transitions, pause, consumable Reset
  request, end/Escape per state, editor keys and shortcuts versus ImGui.
- `escena-serializacion-tests` (358): full scene round trip (save → reload →
  keep name, id and hierarchy), defenses of the scene index (corrupt lines
  skipped with a warning, auto-healing of children with id 0), warned opening of
  non-existent `Binario` files without a destructive `std::remove()`, rewriting
  references when moving/renaming (script, mesh and texture under the relocated
  prefix, the others untouched), healing broken references on load (a single
  match of the name under the root → repairs; several or none → does not guess
  and warns), resolving the `Model` component with the object's world matrix and
  separating the structural event (`ComponentStructureChanged`) from the
  property event on the scene bus: editing a field does not rebuild the
  Inspector's panels and adding a component creates only the missing one. It
  also covers reparenting: it preserves the world pose by rewriting the local as
  `inverse(parent) × world` (descendants do not jump), refreshes the object's
  physics body and leaves the local consistent on disk. It also checks the
  scripts' services table: music plays by path (with and without an audio
  engine connected) and the bus volume and detection are applied.
- `diagnostic-registry-tests` (32): `RegistroDiagnosticos`: registering
  diagnostic events (level, module, UTC timestamp), JSONL history with retention
  and bounded reading, deduplication by key, the `RuntimeException` dump and the
  per-project log (switching files reloads only that log).
- `catalogo-componentes-tests` (52): the single table that declares, per
  component, its dimension (2D/3D), requirements, creator and panel: complete
  descriptors without repeated names, `ComponentFactory` creating from the
  catalog (tolerating MSVC's prefix and the backward-compatible alias), unknown
  types and unmet requirements returning nullptr, and the dimension filter and
  the submenus.
- `tilemap-tests` (57): Tiled-style JSON tileset (parsing, grid geometry,
  per-tile solid flag), layers and per-cell painting, baking the mesh (one mesh
  per tilemap, one quad per tile), binary round trip and the compound shape of
  `TilemapCollider`.
- `interfaces-juego-tests` (9): collecting the game interfaces (HUD):
  `InterfacesJuego::recolectarDeEscena` over the scene's object list (a null or
  empty list gives no results, objects without `InterfaceComponent` contribute
  nothing, a scene with several interfaces returns ALL of them ordered by z, and
  interfaces without a path or inactive are skipped without cutting the walk).
- `prefab-tests` (103): the Prefab system: save → instantiate round trip
  keeping name, tag, hierarchy, components and `Transform`, plus the
  `PrefabLibrary` cache, validation of corrupt files and refresh as a read-only
  scan (without a `Prefabs/` folder nothing is created); the `listarPrefabs`
  script API with stable storage (valid until the next call).
- `particulas-perfil-tests` (38): the effect profile writer (`EscritorPerfil`)
  and the full cycle up to the emitter: file↔memory round trip field by field,
  rejecting the same invariants the loader enforces, loading through
  `setRutaPerfil` (the inspector's drag & drop path) and keeping the profile
  path in the binary serialization.
- `terminal-emulator-tests` (24): the `TerminalEmulator`'s VT grid: CR/LF,
  cursor positioning and query (`H`/`DSR`), SGR sequences (color, bold,
  background) and erasing; CSI 1K with the cursor in pending wrap, a grid just
  resized to the default dimensions, and the alternate screen with resize
  (restored cursor clamped).
- `terminal-session-tests` (14): real pseudo-terminal I/O (`forkpty` on POSIX,
  ConPTY on Windows): deterministic rejections, startup, echo of the command and
  its output through the PTY, and that `detener()` neither hangs nor loses the
  output emitted during shutdown (SKIP 77 if ConPTY is not available).

The **twenty-five** targets that only exist with `BUILD_ENGINE=ON` are the ones
that link `funshi_engine` (`comandos-tests`, `escena-serializacion-tests`,
`serializacion-tests`, `catalogo-componentes-tests`, `tilemap-tests`,
`interfaces-juego-tests`, `prefab-tests`, `iluminacion-tests`,
`exportacion-tests`, `iconos-componentes-tests`, `malla-regiones-tests`,
`materiales-regiones-tests`, `preview-material-tests`, `primitivas3d-tests`,
`emisor-particulas-tests`, `inspeccion-escena-tests` and `canvas-tests`),
the ones that need glm (`interface-component-tests`, `webui-runtime-tests`,
`shaders-tests` and `sombras-tests`), the ones that compile ImGui's sources
(`tema-tests`), the ones that use only the diagnostics core
(`manifiesto-assets-tests` and `orquestador-estado-tests`) and the Java backend
(`scripts-java-tests`). The rest compile their sources directly
(`barra-progreso-tests` among them) and also run with `BUILD_ENGINE=OFF`: with
the engine there are 47 suites that run (49 registered, two disabled) and
without it 23 (24 registered, one disabled).

The `BUILD_ENGINE=OFF` option builds only the tests (useful in CI and on
platforms without the graphics libraries), and `ENABLE_ASAN` (ON by default in
Debug) enables ASan+UBSan on GCC/Clang.

---

## 7. Main data flow

```text
main.cpp
  │
  ├─ input GLFW ──► EditorInput (callbacks + máquina de teclas) ──► cámara activa (movimiento continuo)
  │                 (consulta IEstadoInterfaz: ¿el teclado es de un widget?)
  │                                       ──► tecla E: toggleEditorInterfaces()
  │                                       ──► 1/T, 2/R, 3/U: operación del gizmo (y apagan la guía)
  │                                       ──► X/Y/Z: guía de eje del objeto seleccionado
  │                                       ──► Escape: en simulación termina; en editor
  │                                         vuelve al menú (regla en el orquestador)
  │
  ├─ GameScene::GUI()
  │     ├─ SceneMenuBarInterface ──► Depuración/Juego o Pausa/Reset/Terminar
  │     │                          ──► OrquestadorEstadoGUI
  │     ├─ SceneSelectedInterface ──► EditorController (crear/borrar/reparentar GO)
  │     │                         ──► EventBus.publish(ObjectCreated/Deleted/Selected)
  │     ├─ SceneObjectTree ──► selección y reparentado por drag & drop
  │     └─ GUIManager paneles
  │           └─ SettingsObjectInterface ──► EditorController (add/removeComponent,
  │                                          sync colliders, "Gizmo activo")
  │
  ├─ GameScene::update(dt)  (siempre, también con start en false: es donde viven los
  │                          flancos de transición; física/scripts se auto-gatean)
  │     ├─ transición editor→simulación: empuja la pose visual a los cuerpos Bullet
  │     ├─ transición simulación→edición: cola vacía, servicios de script
  │     │   desconectados, audio cortado y onStop a cada script
  │     │   (ambos modos restauran el estado previo a la simulación)
  │     ├─ si start y gizmo libre: PhysicsEngine::stepSimulation(dt)
  │     │               └─ btDiscreteDynamicsWorld::stepSimulation
  │     └─ scripts: IScriptBehaviour::onUpdate (si compilados)
  │
  └─ GameScene::gameScene()
        ├─ LightSystem::beginFrame() [solo CPU: datos de luz para el shader]
        ├─ pasada de la grilla (Grid + batch de líneas; solo fuera de Juego)
        ├─ dibujarGameObjects (MeshRenderer shader; único pipeline)
        ├─ marcadores de luz y cámara (wireframes auxiliares, batch de líneas)
        ├─ ImGuizmo::Manipulate sobre el GizmoTarget activo (objeto o collider)
        ├─ dibujarViewportsPrevios (FBO de cámaras) + paneles ImGui
        ├─ pintarInterfacesJuego (overlay HUD; también corre sin GUI de editor)
        └─ pickObject con el mouse para seleccionar en el viewport
```

---

## 8. Patterns applied and current limits

| Pattern | Current application | Architectural effect |
|---|---|---|
| RAII / explicit ownership | `unique_ptr` in `GameScene`, `SceneRegistry`, `GUIManager`, `FileManager`; Bullet colliders and bodies managed by `Collider`/`RigidBody` | Clear owners and automatic release. |
| Composite | N-ary tree of `GameObject` in `ArbolEnlazado` | Models the parent-child hierarchy and nested transformations. |
| Registry / Repository | `SceneRegistry` | Centralizes lookup, ownership and scene operations. |
| Controller | `EditorController` | The GUI does not coordinate mutations directly; physics is registered here. |
| Factory | `ComponentFactory`, `GameObjectFactory` | Reduces concrete `new` calls in the GUI and serialization. |
| Facade | `PhysicsEngine` (PIMPL) and `FileManager` | They hide Bullet and the filesystem behind domain operations. |
| Adapter | `BulletPhysicsAdapter` | Allows replacing the physics backend without modifying `PhysicsEngine`. |
| Strategy | `IPhysicsBackend` | Backend contract injected through the constructor (with nullptr the facade can be built without a world). |
| MVP | `MenusGUI` package (`MenuModel`/`MenuView`/`StartMenuPresenter`) | Testable menu logic, independent of ImGui/GLFW. |
| Observer | `EventBus` (token-based) | Decouples scene and selection notifications between subsystems. |
| State | `ApplicationStateMachine` | Makes the application's main modes explicit. |
| Flyweight / Cache | `AssetManager` (meshes) and `TextureManager` (images) | CPU resources shared by path (`AssetPath`) with an injectable loader and release by refcount. |
| Service (injection) | `GestorShaders` (owner of the programs) and `TextureManager` | Renderers receive resources through setters instead of looking them up on their own: one program per name, compiled once and shared, and the render backend is injected instead of being located through a global. |

The render backend (`IRenderBackend`) arrives **injected** along the path that
goes from `main` to the scene: `main` passes it to `GameScene`, which passes it
to `SceneRenderer`, and from there to the renderers and the GPU resources
(`MeshGPU`, `TextureGL`, `LineBatch` and `RenderTarget`, which receive it when
constructed). That way those resources do not depend on a global and can be
tested with a fake backend. The global `activeBackend()` remains only at the
points that have not been migrated yet (the window, startup, the GUI icons, the
web backend and drawing the colliders' wireframe).

Not implemented yet:
- `Visitor` for extensible inspectors (today the inspector panels are built
  with `dynamic_cast` on each component type, and the declarative
  `CatalogoComponentes` catalog covers the rest).

### 8.1 Resolving the data root

All user data (projects, scenes, configurations, `imgui.ini`) hangs from a
single root, `FunshiEngine-DATA`, and the whole path hierarchy comes from
`ProjectPaths::directorioBase()`. That function **resolves** the root instead
of computing it:

1. It starts from `<directorioEjecutable>/FunshiEngine-DATA`, the historical
   location.
2. It checks whether it can **write** there. It is not enough for the directory
   to exist and be readable: a test file is opened and closed, because in
   `C:\Program Files` the folder is readable and the process still cannot
   create anything inside it (the installer created it with the ACLs of
   `Program Files`; the executable has no elevation manifest).
3. If it cannot, it falls back to the user's data folder:
   `%APPDATA%\FunshiEngineGL` on Windows, `$XDG_DATA_HOME/FunshiEngineGL` or
   `~/.local/share/FunshiEngineGL` on Linux and macOS. The Windows installer is
   per user (`PrivilegesRequired=lowest`), so in a normal installation point 2
   holds and the folder ends up in `%LOCALAPPDATA%\Programs\FunshiEngineGL`:
   step 3 is the safety net for a copy in `Program Files`, a read-only folder or
   the engine launched as administrator.
4. If there is no usable user folder either, it keeps the historical path: a
   known path that fails visibly is better than leaving the engine without
   valid paths.

The decision is cached per process (it is a startup decision, not a per-call
one) and is exposed through `ProjectPaths::datosEnRutaDeUsuario()`,
`directorioBaseOriginal()` and `migrarDatosDesdeRutaOriginal()`. The latter
copies whatever was left in the historical path only once, and only if the
destination is empty.

Why it matters: without this step, writes failed **silently** (nobody checked
the return value of `crearArchivo` or the others), so the engine read fine but
could save nothing. That divergence between what was read and what was believed
to be written desynchronized the scripts' `SerializeField` tree and ended in a
`std::bad_variant_access` when opening the inspector.

Asset paths inside the scene are saved **relative** to the project's assets
root (`EditorConfig::relativizarRuta`) and made absolute on load, so moving the
root does not invalidate existing scenes.

---

## 9. Architecture notes

- `SceneRegistry` establishes single ownership through
  `std::vector<unique_ptr<GameObject>>`. GUI, selection, physics and linear
  views only keep non-owning raw references.
- `PhysicsEngine` is a PIMPL facade with the injected backend
  (`IPhysicsBackend`): the header does not expose Bullet and the facade can
  exist without a world (useful for tests and for the editor without
  simulation). The contract has no default behavior: the backend declares the
  contacts it delivers and the global gravity it handles, so an incomplete one
  does not compile.
- `GameScene` is still a broad coordinator: it mixes the frame cycle, GUI,
  physics, gizmo and simulation state. Rendering is already extracted into
  `SceneRenderer` (which also draws the previews); extracting `PhysicsSystem`
  and `ScriptSystem` would relieve the rest.
- `ApplicationStateMachine` makes the states explicit and transitions go
  through `OrquestadorEstadoGUI`, which decides which mode is active
  (`main.cpp` only reflects the decision in the scene); the legacy UI flags
  (`menuActivo`) live in `GameScene`.
- `EventBus` carries raw `GameObject*` pointers. A consumer must not keep those
  pointers after receiving `ObjectDeleted`.
  `EditorController::deleteGameObject` publishes the event **before**
  destroying the object, so observers invalidate their references in time (fix
  for a historical use-after-free).
- Manipulating the gizmo pauses `stepSimulation` while the user drags, and
  physics only runs in Debug or Game; the collider↔rigidbody↔object sync uses
  the owner's composed global matrix, so moving a collider does not
  desynchronize the body.
- User paths (`<directorioEjecutable>/FunshiEngine-DATA`) are centralized in
  `EditorConfig` for the configuration and the layout, and the project's paths
  in `ProjectPaths` (which is the single source of truth: `directorioSrc`,
  `directorioScripts` and the rest); `PathUtils.h` shares the separator
  (`PATH_SEP`) and the single path comparison rule
  (`rutaBajo`/`esSeparadorPath`): on Windows `/` and `\` are equivalent, which
  is what allows rewriting the scene's references when the browser brings paths
  with `\` and `ProjectPaths` builds its own with `/`.
- Binary serialization has **partial** versioning: several components carry a
  magic and a version (`RigidBody` v1/v2/v3, `InterfaceComponent`,
  `Animador2D`, `Tilemap`, `Prefab`) and the scene validates the index strictly,
  but there is no global versioning per component type or formal size
  validation: a change in the attribute structure of an unversioned component
  still invalidates saved scenes.
- `SettingsObjectInterface` and some components still include and build
  concrete details; the next decoupling step is to complete the use of
  `EditorController` and component descriptors.
- The renderer has a single pipeline: `MeshRenderer` (VBO/VAO + shaders) for
  meshes and the line batch (GPU + pixel-width shader) for the grid, markers and
  collider gizmos. There is no immediate mode or fixed-function state: lighting
  travels as uniforms and transformations as matrix uniforms, so the context is
  strict OpenGL 3.3 core.
- The core profile is a **hard requirement**, not a preference:
  `Ventana::initVentana` asks for it with `GLFW_OPENGL_CORE_PROFILE` + version
  3.3 + `GLFW_OPENGL_FORWARD_COMPAT`, and if `glfwCreateWindow` fails (a driver
  without 3.3 core) or if `GLFuncs::init()` is missing a function, it aborts
  startup with a console message instead of carrying on until the first draw
  fails (which would look like a black screen with no explanation). The real
  requirement is GLSL 330, which is what the shaders impose (`layout in/out`).

---

## 10. Application layers

```text
Aplicación:      main.cpp, MiAPP, ApplicationStateMachine, GUIManager, EditorConfig
Dominio:         GameScene, SceneRegistry, EditorController, GameObject, Component,
                 EventBus, FileManager, LightSystem
Infraestructura: BulletPhysicsAdapter, OpenGL/GLFW (Ventana), Assimp (Modelos3D),
                 Binario/SceneSerializer, Script (dlopen/LoadLibrary), FileSystemWatcher
Dependencias:    ImGui, ImGuizmo, nlohmann/json, GLM (integradas o vendoriadas)
```

Key relationships:

```text
GUI → EditorController → SceneRegistry
                       └─ PhysicsEngine → IPhysicsBackend → BulletPhysicsAdapter → Bullet
                       └─ EventBus → suscriptores (SceneSelectedInterface, etc.)
Vistas del explorador → FileManager → GestorDeArchivos / FileSystemWatcher
SceneSerializer → SceneRegistry / EditorController
GameScene → coordina todos los subsistemas del frame
```

---

## 11. Tests and CI

- `tests/FileManagerTests.cpp`: building and re-resolving the file tree, domain
  operations (create, rename, copy, delete file and folder, search) and
  `FileSystemWatcher` (detecting external changes: inotify on Linux; elsewhere,
  mtime polling with its seed in the constructor and an injectable interval for
  testing).
- `tests/EditorConfigTests.cpp`: JSON round trip (general, per project and
  legacy `menu/*`), tolerance of missing/corrupt/partial files, atomic writing
  (no stray temporary files) and deferred saving
  (`solicitarGuardadoGeneral`/`volcarGuardadoGeneral` with `kIntervaloEscritura`).
- `tests/AssetManagerTests.cpp` and `tests/TextureManagerTests.cpp`: Flyweight
  caches with an artificial loader; they validate normalized paths, sharing and
  the resources' life cycle.
- `tests/EstructurasTests.cpp`: suite for the project's own structures. It
  covers the `ListaDE::addFirst` regression, freeing nodes in `remove`, deleting
  from `ArbolEnlazado` (leaf, internal node and root), `PriorityListaDE`, the
  ordered extraction of `MinHeap`/`MaxHeap`, the stability of `ListMergeSort`
  and the binary tree (addLeft/addRight, childsOf, RID pre-order, deleting a
  leaf and an internal node).
- `tests/ModelSerializationTests.cpp`: binary serialization of the `Model`
  component (length-prefixed path). It covers the core dump regression when
  loading scenes: it checks that a path longer than the read buffer does not
  misalign the stream, plus short/long/empty round trips and truncated files.
- `tests/SceneSerializationTests.cpp`: full scene round trip (save → reload →
  keep name, id and hierarchy), the default name of new objects
  (`GameObjectFactory` + `NombreUnico.h`, which cannot repeat in the tree),
  saving with an empty tree (an empty file **with a warning in the log**, never a
  silent truncation) and reporting open failures in `Binario` (without a prior
  destructive `std::remove`, with a `bool` return value and propagation in
  `saveEntity`/`loadEntity`). It also checks that the pointer to a camera deleted
  during the UI is invalidated before it is used in the gizmo. It is the suite
  that was missing: until then only `ModelSerializationTests` existed, which
  covers the `Model` component in isolation.
- `tests/TemaEditorTests.cpp`: applying the `Apariencia` profile to ImGui's style
  (`TemaEditor::aplicarEstilo`, ImGui context only, no graphics stack). It covers
  the "the accent color does not reach the whole interface" regression: with a
  non-blue accent it checks that **no** palette role keeps Dear ImGui's stock
  blue (`FrameBg` —fields and the slider track—, `Tab`/`TabDimmed`,
  `Border`/`Separator`, `TableHeaderBg`, `TextLink`, `DragDropTarget`), that the
  default accent keeps the historical look and transparencies, that a
  translucent accent does not dim the foreground roles (the profile's alpha
  does not take part in the theme), that applying the same profile twice is
  idempotent and that black-and-white mode leaves the palette monochrome. It
  also covers `EscalaInterfaz`: with scale 2 the paddings double only once even
  if the style is applied twice, the automatic preference follows the monitor,
  the value is clamped to [0.5, 4] and each change is reported only once.
- `tests/WidgetsTests.cpp`: shared Inspector controls (`GUI/Widgets`), with only
  the ImGui context. It draws whole frames and checks that after `comenzarCaja`
  the last item is the header (the context menu and dragging hang from it), that
  the box starts open, closed or forced according to its options, that the content
  ends a margin before the edge (also in nested boxes) and returns to the window
  edge when the box closes, that the draw list is not left split, that the value
  column starts at 38% of the width, that two vector rows end aligned at the edge
  and that the X/Y/Z axes have different colors, grays in black and white mode.
  It also covers the segmented groups (`anchoGrupo` measures what is drawn, no
  change without a click), the `hastaAbajo` box that reaches the bottom without a
  scroll bar and the panels' logic: case-insensitive search, object icon,
  Content breadcrumbs and Console grouping.
- `tests/RotacionEulerTests.cpp`: `RotacionEuler` (angle + axis ↔ the Inspector's
  Euler degrees). No rotation gives (0, 0, 0); the main axes give the expected
  angle; and for several Euler values the round trip gives a normalized axis, the
  shortest angle and the same matrix the engine builds with `glm::rotate`.
- `tests/IdiomasTests.cpp`: the editor's languages. It checks that the six
  blocks are present in order (`es`, `en`, `pt`, `ru`, `de`, `ja`), that none
  leaves empty texts, that each translation has the same printf specifiers as
  Spanish (one extra `%s` breaks `Localizacion::formato`) and that the fonts in
  `Fuentes/` have a glyph for every character, with a control (a Thai
  character) so the glyph query does not always return true.
- `tests/ComandosTests.cpp`: the editor's 8 commands (`CrearObjetoComando`,
  `BorrarObjetoComando`, `ReparentarComando`, `TransformComando`,
  `AgregarComponenteComando`, `QuitarComponenteComando`,
  `LimpiarEscenaComando`, `DuplicarObjetoComando`) with undo/redo, the
  multi-step redo chain, the history limit, the description the history returns
  to report in the status bar and registering physics bodies when
  deleting/duplicating/adding/removing.
- `tests/IconosComponentesTests.cpp`: the component catalog is the single
  source of each type's icon. The suite checks that every component declares an
  icon, that the image exists on disk, that the rule resolves by type name, by
  alias ("Camera") and with the prefix MSVC prepends ("class Transform"), and
  that an unknown type returns no icon.
- `tests/MallaRegionesTests.cpp`: a file with several materials (an `.obj` with
  two `usemtl`) produces one region per material: a contiguous range of indices
  with the material's name. The suite writes the `.obj` and its `.mtl` to a
  temporary folder, loads them with the real importer and checks that the
  regions come out in order, with no gaps and covering all the indices.
- `tests/MaterialesRegionesTests.cpp`: the `Materiales` component (one region
  per part of the mesh with its material) and the resolver that decides which
  material is drawn in each region: the region's, the object's single material
  or none. The suite checks adding and removing regions, syncing with the ones
  the model declares, the binary round trip (with each region's material inside)
  and the resolver's three answers.

- `tests/ExportacionTests.cpp`: the export dialog, the state it carries
  (`EstadoExportacion`) and the dependencies of the exported game. The suite
  checks that the preconditions give the reason when exporting is not possible
  (no project, or its folder does not exist), that the result (success or
  error) is kept when the export finishes instead of being lost, that the menu
  bar passes the active project to the dialog, that the PE import reader finds
  the DLLs the binary asks for (on a PE built on purpose), that the dependency
  closure reaches second-level DLLs and that the export trace is created in a
  file of its own that a second export does not reuse.
- `tests/Primitivas3DTests.cpp`: a material's sample sphere is pure geometry
  (no OpenGL): the suite checks that the vertices are on the sphere, that the
  normals are unit length, that the UVs are in [0,1], that the indices point to
  valid vertices and that no triangle is degenerate (a repeated vertex would
  leave an invisible piece).
- `tests/PreviewMaterialTests.cpp`: a material's preview (the panel's sample
  sphere). The suite exercises it with a fake backend (no GPU): each edited
  material has its own view, the view is drawn into a render target of its size
  with its viewport and goes back to the window's framebuffer, the edited
  material reaches the shader (the diffuse color is uploaded) and when
  invalidated it is marked dirty to be redrawn.
- `tests/InterfazUITests.cpp`: the native game interface (the module is pure
  CPU, so the suite also runs in the build without the engine). It checks the
  placement of the widgets with the nine anchors and their offset, recomputing
  the layout when the screen size changes, lookup by identifier, changing text
  and visibility, mouse hit testing on a widget and the press edge, stacking
  (the widget on top gets the mouse) and that an invisible widget is neither
  drawn nor receives the mouse.
- `tests/CanvasTests.cpp`: the Canvas built from the object hierarchy:
  collection, drawing order, rectangles and scaling, the button with its image
  and text, which element takes the mouse and the catalog's Canvas
  requirement.
- The test suites run with `ctest`: the build with the engine registers **49**
  tests (47 enabled and 2 disabled) and the headless build (`BUILD_ENGINE=OFF`)
  registers **24** (23 enabled and 1 disabled).
- `tests/BancoFisica.cpp` (target `banco-fisica`, outside `all` and `ctest`)
  measures the per-frame cost of physics in Release: falling boxes, stacks,
  many static bodies and many sensors. It is run by hand
  (`banco-fisica [escala]`) before and after touching physics.
  `DetectorColisionesSinCuerpo` finds pairs with a sweep along X (not all
  against all) and processes the candidates in scene order;
  `BulletPhysicsAdapter` builds the events with reused vectors and takes the
  step, the substep cap, sleeping and the invisible floor from
  `ConfigRendimiento::actual().fisica`; `RigidBody::syncPhysicsToGameObject`
  skips the computation if nothing changed since the last write.
  `Fisicas/CascoConvexo` builds the `MallaCollider` hull: always
  `optimizeConvexHull()` (only the hull vertices) and, with
  `fisica.cascoSimplificado`, `btShapeHull` above `kMaxPuntosCasco` (64).
  Layers: `fisica.capas`/`fisica.noChocan` (`mascaraCapa` matrix); the adapter
  inserts each body with its layer's group and mask (`FiltroCapasFisica` in the
  broadphase) and re-inserts it when the matrix or `RigidBody::revisionCapas()`
  changes; `DetectorColisionesSinCuerpo` applies the same matrix. `RigidBody` v4
  (layer, CCD, canSleep) is written only when one of them is not the default.
- `.github/workflows/ci.yml` runs on PRs and on pushes to `master`, `test` and
  `develop`. It first validates the documentation and computes the code
  fingerprint (the tree without the `.md` files or `doc/`): if that code already
  passed the full CI, the builds are skipped. Otherwise it builds the full engine
  on Ubuntu (Release, without ASan) and runs the tests; it also runs the headless
  ones on Linux/Windows with `BUILD_ENGINE=OFF` and the Java backend on Ubuntu
  with a JDK. The Windows job with MSVC uses the **multi-config generator**
  (Visual Studio), where each configuration builds in its own folder: whatever
  the project generates at configure time has to be per configuration.
- The CI also builds and **links** the engine on Windows with MSVC (the default
  generator and vcpkg dependencies), which is what the job that publishes the
  installer does: without that link, a failure that only shows up with Visual
  Studio (for example, a symbol whose name depends on the type's *class-key*)
  is discovered when publishing, when fixing it forces redoing the tag.
- CI build caches: Ubuntu uses sccache and Windows (MSVC) uses ccache: `ci.yml`
  and `release.yml` build with Ninja (environment from `vcvars64.bat`) and
  ccache as `CMAKE_<LANG>_COMPILER_LAUNCHER`, with the same cache key
  (`ccache-msvc-ninja-`). Both get it with the action
  `.github/actions/ccache-msvc` and use `-DFUNSHI_MSVC_MP=OFF`. The Windows headless tests (MinGW gcc) use the same `ccache.exe` with their own key (`ccache-mingw-`), and the Linux and Java ones use sccache. `ctest` runs the suites in parallel (`--parallel 4`, the runner's cores): each suite uses its own temporary folders (`tests/TempPruebas.h`) and ephemeral ports, and a new suite must do the same. The suites that compile JVM scripts (which keep their cache in `$TEMP/funshi_scripts`) get their own temporary folder through CMake's `funshi_temp_propio()`, and the longest ones carry `COST` so ctest starts them first. The engine version lives in the generated header
  `VersionMotor.h` (from `src/VersionMotor.h.in`) instead of a global
  definition: a version change recompiles only the files that include it. CMake
  stops the configuration if a file uses `FUNSHI_VERSION_STR` without including
  it. `release.yml` does not rebuild a tree it already built
  (`release-ok-<huella>`) nor repeat the tests on a push of code that already
  passed CI (`ci-ok-<huella>`). `limpiar-caches.yml` deletes the caches no run
  can read: those of closed PRs, deleted branches, published tags and old
  copies within the same family.
- The *class-key* (`class` or `struct`) a type is declared with is part of the
  symbol name in MSVC: a forward declaration with one key and the definition
  with the other generate two different symbols, and linking fails with
  `LNK2019` even though the code is identical (GCC and Clang ignore it). That is
  why the build warns and the warning is an error: C4099 in MSVC (`/we4099`) and
  `-Werror=mismatched-tags` in GCC and Clang.
- `typeid(x).name()` is not the type's name: MSVC writes `"class Transform"` and
  GCC/Clang write the *mangling* (`"9Transform"`). That is why the name a
  component is **persisted** with (prefabs, scenes, catalog) is produced by a
  single helper, `nombreSimpleTipo()` in `Herramientas/TypeUtils`, which strips
  the class-key prefix and keeps the last namespace component. It is the same
  helper when writing, reading and comparing, so an artifact written on one
  platform is read on the other.
- `.github/workflows/release.yml` also runs the suite (and `estructuras-tests`)
  when generating the installers by tag; `windows-release.yml` does the same for
  Windows only and only when run by hand. The Windows job uses the default
  generator (multi-config), the same one as the CI's Windows job with MSVC.
- The list of targets each job builds has to cover all the suites registered in
  that build mode (41 with `BUILD_ENGINE=ON`, 21 with `BUILD_ENGINE=OFF`):
  `ctest` runs every test registered in the build, not only the compiled ones,
  and the missing ones end up as `Not Run`, which makes the job fail. Suites
  with `DISABLED TRUE` can be omitted because `ctest` skips them.
- The exported game's entry point (`src/Runtime/main_juego.cpp`) is not part of
  the engine library: it is compiled by the project the exporter generates, and
  that project only exists when the user exports. So that its errors do not show
  up at that moment, the engine compiles it in the `runtime-compile-check`
  target, which the CI builds on Linux and Windows.

The Phase 2 bugs (cameras/previews) and their fixes are documented in
[CAMARAS_VISTAS_PREVIAS.en.md](CAMARAS_VISTAS_PREVIAS.en.md).

---

## 12. Known pending items

- [ ] 3D animation: state machine, skeletal and interpolation-based (frame-based
      2D animation, with its panel, is already done: `Animador2D`).
- [ ] Filters and advanced navigation of the diagnostics history in the editor.
- [ ] Clean up orphan binaries when an object is deleted (when creating,
      duplicate ids are already avoided: the next free one is assigned).
- [ ] Finish the inspector popups.
- [ ] Global per-component versioning in the binary serialization (several
      components already carry a magic and a version, and the scene validates
      the index strictly).
- [ ] Extract `PhysicsSystem` and `ScriptSystem` from `GameScene` (rendering is
      already extracted into `SceneRenderer`).
- [ ] Encapsulate the internal structures of `SceneRegistry` (remove the raw
      compatibility getters).
- [ ] Camera previews selectable with a click (today they are passive).

---

## 13. Analysis: regular expressions (verdict)

The engine's code was searched for `std::regex` / `boost::regex` uses (searching
for `regex|regular_expression` in `src/`, tests and tools). **There is no
consumer of regular expressions** (the only occurrence is a comment inside
`ImGui/imgui.cpp`, third-party code), and the places where an engine usually
needs them are solved with other tools:

- **Asset paths**: `AssetPath` normalizes with `std::filesystem` (it relies on
  `std::path` with the API's own separators and `.`/`..` segments), without
  patterns.
- **File extensions**: direct predicates (`entrada.path().extension()`,
  `std::string` comparisons) in `GestorDeArchivos` and `AssetManager`.
- **Editor configuration**: `ConfigPersistence` (invoked by the `EditorConfig`
  facade) parses JSON with **nlohmann/json** (a library already vendored in
  `External/`); keys are validated by structured access, not by patterns.
- **Scene serialization**: `SceneSerializer` uses a pre-order binary format with
  literal markers `=>`/`<=`, decided with exact `std::string` comparisons (the
  look-ahead search), not with matching; the pattern of the index lines
  (`ObjectN<integer>.db`) is validated by hand, without regex.
- **Type names**: `ComponentFactory`/`TypeUtils` compare names exactly
  (`"CameraComponent"` and the alias `"Camera"`), without patterns.

**Conclusion**: no regex dependency is added. The current parsing needs are
structured (filesystem, JSON, binary, literal comparison) and an implementation
with `std::regex` would add compile-time and runtime cost without covering any
real case. If later on file names or fields had to be validated with patterns
(e.g. prefab prefixes), the decision would be revisited case by case with
`std::regex` (no extra dependency).
