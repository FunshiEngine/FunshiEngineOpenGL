# Projektstruktur und Beziehungen

[Español](PROJECT_STRUCTURE.md) · [English](PROJECT_STRUCTURE.en.md) · [Português](PROJECT_STRUCTURE.pt.md) · [Русский](PROJECT_STRUCTURE.ru.md) · **Deutsch** · [日本語](PROJECT_STRUCTURE.ja.md)

## 1. Überblick

`FunshiEngineGL` ist ein 3D-Grafikeditor bzw. eine 3D-Engine in C++17. Die
ausführbare Datei vereint:

- Fenster und OpenGL-3.3-**Core**-Kontext über GLFW.
- Rendering mit einer einzigen modernen Pipeline: Modelle verwenden
  `MeshRenderer` (VBO/VAO + Shader) und Linien einen GPU-Batch mit einem Shader
  für Breiten in Pixeln. Es gibt keinen Immediate Mode (`glBegin/glEnd`) mehr,
  keine Kompatibilitätsmatrizen und keine Materialien oder Lichter der festen
  Pipeline. Das Raster ist eine Komponente (`Grid`) in einem eigenen Durchgang,
  der keine Display Lists mehr verwendet; Licht-/Kameramarker und
  Collider-Gizmos werden mit derselben Linien-Pipeline gezeichnet. Die drei
  Achsen (X rot, Y grün, Z blau) haben in der ganzen Szene eine einzige
  Grundfarbe —die der Achsführung, an der sich das Gizmo orientiert—, und
  Raster und Führung passen sie an den Kontrast zur darunterliegenden Farbe an.
- Editoroberfläche mit Dear ImGui und Gizmos mit ImGuizmo.
- Entitätshierarchie auf Basis eigener verketteter Bäume.
- Physiksimulation mit Bullet Physics hinter einer entkoppelten Fassade.
- Laden von 3D-Modellen mit Assimp.
- Binäre Serialisierung von Szenen in Preorder (vollständige Hierarchie).
- EventBus für entkoppelte Benachrichtigungen zwischen Subsystemen.
- Expliziter Zustandsautomat (`ApplicationStateMachine`).
- Dateibrowser des Projekts mit eigener Fassade und Änderungsüberwachung.
- In JSON gespeicherte Editorkonfiguration (`EditorConfig`).
- Gemeinsamer Asset-Cache (CPU-Meshes und Bilder) nach dem Flyweight-Muster
  (`AssetManager` / `TextureManager`).
- Dynamische Skripte (`.so`/`.dll`) mit Reflexion im Stil von `SerializeField`
  und Hot Reload (`ScriptRuntime` + C++/Java-Backends) auf Basis von
  `IScriptBehaviour`.
- Eigene generische Datenstrukturen und Ausnahmehierarchie.

Der Einstiegspunkt des **Editors** ist `FunshiEngineGL/src/main.cpp`. Der
Einstiegspunkt **exportierter Spiele** ist
`FunshiEngineGL/src/Runtime/main_juego.cpp` (ohne Editor-Code: GUIManager,
MenuGUI, Panels). Die Build-Konfiguration liegt in
`FunshiEngineGL/CMakeLists.txt`, dem einzigen unterstützten Build: CMake erzeugt
die Visual-Studio-Projektmappe im Build-Verzeichnis Ihrer Wahl (zum Beispiel
`FunshiEngineGL/build-win/FunshiEngineGL.sln`), daher gibt es im Repository
keine von Hand gepflegten Visual-Studio-Projekte. Die Headless-Tests liegen in
`tests/` und die CI in `.github/workflows/ci.yml`.

`funshi_diagnostics_core` ist eine gemeinsam genutzte Bibliothek innerhalb der
Engine; sie hängt nicht von ImGui ab, und jedes Frontend, das ihr Format
versteht, kann sie nutzen.

`Throwable` speichert die Nachricht, mit der die Ausnahme geworfen wird, und gibt
sie in `what()` zurück, auch wenn die Ausnahme als `std::exception` gefangen
wird; `RuntimeException` behält den Stacktrace und den Ausnahmetyp. Die
Grenzen, die entscheiden, dass ein Fehler meldenswert ist, schicken ihn an
`RegistroDiagnosticos`; der Konstruktor der Ausnahme registriert nicht
automatisch, weil manche Ausnahmen zur internen Ablaufsteuerung dienen. Die
Registry hält ein begrenztes Fenster im Speicher für Status vor und speichert
Ereignisse in JSON Lines, damit ein Aufruf außerhalb des Editors denselben
Verlauf abfragen kann. Jedes Projekt hat sein eigenes Log
(`Proyects/<P>/Memory/Diagnosticos/diagnosticos.jsonl`, mit der Sicherung von
„Log leeren“ daneben): Beim Betreten eines Projekts wechselt die Registry die
Datei (`usarProyecto`), und die Statuskonsole zeigt nur dieses Log; ohne
Projekt wird das globale verwendet
(`<daten>/logs/FunshiEngineGL_diagnosticos.jsonl`). Die GUI besitzt die
Registry nicht, und das Diagnosemodul hängt nicht von ImGui ab. Herausgeber
akzeptieren eine explizite Registry-Instanz für isolierte Tests;
Produktionsaufrufe verwenden die gemeinsame globale Instanz.
`SceneSerializer::load` gibt `false` zurück, wenn die Rekonstruktion
unvollständig bleibt oder fehlschlägt. Eine neue Szene ohne Index wird leer
angelegt, ohne einen Fehler zu registrieren; beschädigte Indizes erzeugen
Warnungen, und Objekte, die nicht gelesen werden können, Fehler mit ihrer
Kennung und ihrem Pfad.
`Modelos3D` veröffentlicht die typisierten Fehler von `AssetManager` in
derselben Registry; der Pfadschlüssel verhindert, dass das Ereignis wiederholt
wird, wenn der Cache den Fehler erneut liefert.
`Script::cargarSiNecesario` veröffentlicht jeden Kompilier-/Ladefehler als
`SCRIPT_LOAD_FAILED` und behält die Meldung in der Komponente für ihre
kontextbezogene Ansicht. Die wiederholte Abfrage eines fehlgeschlagenen
Versuchs erzeugt kein weiteres Ereignis; ein neuer Versuch wird erneut
registriert. Die Registry kann für isolierte Tests in die Komponente injiziert
werden.
Die C++- und Java-Backends halten Ausnahmen aus Callbacks innerhalb ihrer
Ausführungsgrenze, speichern den ersten Fehler in `ComportamientoCargado` und
veröffentlichen ihn als `SCRIPT_CALLBACK_FAILED`; das Verhalten bleibt bis zum
Neuladen deaktiviert.

Das Terminal des Editors besteht aus `GUI/Terminal/TerminalInterface` und
`Terminal/TerminalSession`. Ersteres ist ein dauerhaftes Fenster, registriert in
`GUIManager`, im Menü Fenster und im Dock; die Sitzung startet eine Shell im
festen Verzeichnis des Projekts und liefert ihre Ausgabe über einen
Lese-Thread, der bis zum Schließen des Pseudoterminals liest (einschließlich der
Ausgabe beim Beenden der Shell, die `TerminalInterface` immer verarbeitet, nicht
nur während die Sitzung aktiv ist). Das Windows-Backend verwendet ConPTY und das
POSIX-Backend `forkpty` mit dem Master im nicht blockierenden Modus; die
Sitzung verwendet `Proceso` nicht, das synchron ist und kein interaktives
Terminal bietet.
`TerminalEmulator` verwaltet das VT-Raster, den Cursor, gängige ANSI-Attribute,
den alternativen Bildschirm und Antworten auf Cursorabfragen;
`TerminalInterface` übersetzt Zellen und Tasten nach ImGui. UTF-8-Eingaben
werden an das Pseudoterminal gesendet. Die Emulation deckt den üblichen Satz an
Steuersequenzen ab, ohne Erweiterungen wie True-Color/256 Farben, Maus oder
Zwischenablage.

---

## 2. Relevanter Dateibaum

Ausgelassen werden die vom Build erzeugten Verzeichnisse (`build/`,
`build_temp/`), temporäre Editordateien (`*.swp`, `*.swo`) und der innere
Inhalt der Drittanbieterabhängigkeiten.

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
        │   ├── RedScript.h / EscenaScript.h ← C++-SDK für Netzwerk, Szenen und Spieldaten
        │   ├── AvisosEscenaScript.*     ← Benachrichtigungen über Laden/Entladen von Szenen für Skripte
        │   ├── DatosPartida.*           ← Spieldaten (über Szenen hinweg; speichern/laden)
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

## 3. Ausführungsablauf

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

`main.cpp` ist die Composition Root; die Tastatur- und Maus-Callbacks von GLFW
liegen im Modul `src/Input/EditorInput` (`EditorInput::registrarCallbacks`,
einzige Instanz, von `main` erzeugt), das sie in Editoraktionen übersetzt und
den Zustandsautomaten der Kamerabewegung führt. Dieses Modul zeichnet nichts:
Um zu wissen, ob Tastatur oder Maus zu einem Widget gehören, fragt es den
Oberflächenzustand über `IEstadoInterfaz` ab (auf ImGui-Basis implementiert in
`GUI/Estado/EstadoInterfazImGui`), und das Zeichnen der Orbit-Leiste liegt in
`GUI/Navegacion/SidebarOrbitaGUI`, das den Zustand (`Input/EstadoOrbita`)
erhält, statt die Eingabe zu lesen. Den Menüzustand steuert das Modell des
Pakets `MenuGUI`, das in jedem Frame aus `ApplicationStateMachine`
synchronisiert wird. `GameScene` konfiguriert intern `GUIManager`,
`SceneRegistry`, `EditorController`, `SceneSerializer` und `EventBus`. Der
Lebenszyklus des aktiven Projekts (Projekt beim Start bestimmen,
öffnen/speichern/umbenennen/löschen, exportieren und die `imgui.ini` des
Projekts) liegt in `src/Proyectos/GestorDeProyectos`, das `EditorConfig`,
`GameScene`, `GUIManager` und die Fassade `MenuGUI` injiziert; `main` bleibt nur
als Orchestrator für Start und Schleife.

---

## 4. Beziehungen zwischen den Modulen

### Anwendung und Szene

- `main.cpp` baut die Hauptobjekte und verbindet ihre Referenzen. Es ist die einzige Composition Root.
- `GestorDeProyectos` ist die Fassade des Lebenszyklus des aktiven Projekts
  (Start, Öffnen, Speichern von Zustand und Szene mit Strg+S, Umbenennen,
  Löschen, Exportieren und die `imgui.ini` des Projekts). Ihm werden
  `EditorConfig`, `GameScene`, `GUIManager` und die Fassade `MenuGUI` injiziert;
  `ImGuiIO` wird nach `ImGui::CreateContext` gesetzt. Die Entscheidungen
  „welches Projekt“ liest er aus der Menüfassade (dieselbe Trennung wie
  zwischen Szene und GUI).
- `GameScene` besitzt über `unique_ptr`: `SceneRegistry`, `PhysicsEngine`,
  `EditorController` und `SceneSerializer`. Den `GUIManager` erhält es per Injektion.
- `SceneRegistry` ist der einzige Besitzer der `GameObject`s, über
  `std::vector<std::unique_ptr<GameObject>>`. Baum und Liste sind nicht besitzende Ansichten.
- `EditorController` erhält Registry, Physik und EventBus per Injektion. Er
  bündelt Erstellen, Löschen, Umhängen und Ändern von Komponenten; außerdem ist
  er die **zentrale Physik-Registry** (Hinzufügen/Entfernen von `RigidBody`) und
  Besitzer des `GizmoTarget` (Objekt oder Collider-Offset, den das Gizmo
  bearbeitet). Nach jeder erfolgreichen Operation veröffentlicht er Ereignisse
  im `EventBus`.
- `SceneRegistry::reparent` prüft die Verschiebung: Es lehnt die Wurzel, das
  Umhängen an sich selbst und jeden Vorfahren des neuen Elternobjekts ab (es
  können keine Zyklen entstehen).
- `EventBus` implementiert typisierte Abonnements über Tokens (`size_t`). Er
  unterstützt `ObjectCreated`, `ObjectDeleted`, `ObjectReparented`,
  `ComponentChanged`, `SceneCleared`, `ObjectSelected` und
  `ComponentStructureChanged` (Komponente hinzugefügt oder entfernt; der
  Inspektor gleicht nur bei Letzterem ab). Er ist nicht global: Er lebt in
  `GameScene`.
- `LightSystem` besitzt den GL-Zustand der Lichter: In jedem Frame durchläuft es
  die Objekte, nimmt die `Light`-Komponenten und parametriert die Slots
  `GL_LIGHT0..7`. In der Schleife und den Komponenten bleibt keine Lichtlogik.
- `ApplicationStateMachine` modelliert `MainMenu`, `Editing`, `Debugging`,
  `Playing` (Spiel) und `Exiting`. `OrquestadorEstadoGUI` entscheidet über
  Escape, Studio starten, F5/Debug, Spiel, Pause, Reset und Beenden; `GameScene`
  behält beim Start einen serialisierten Snapshot und baut beim
  Wiederherstellen Physik und Referenzen neu auf. `menuActivo` steuert nur
  GUI-Panels; das Simulationsflag bildet beide Modi in `GameScene` ab.
- `EditorController` besitzt einen `GestorComandos`, der jede Änderung
  (erstellen/löschen/umhängen, Transform-Änderungen, Komponenten
  hinzufügen/entfernen, Szene leeren) in einen `IComando` verpackt.
  GUI-Operationen laufen über den Manager, nie direkt an den `SceneRegistry`,
  sodass Strg+Z/Strg+Y übergreifend funktionieren. Der Stapel hält höchstens 50
  Befehle; jede neue Aktion verwirft den Redo-Stapel. Die Wurzel der Szene
  (id=0) ist absichtlich von delete/clear ausgenommen.
- Gleichwertigkeit GUI ↔ CLI (Vertrag): Jede Bearbeitungsoperation der GUI muss
  über einen `IComando` mit expliziten Parametern laufen (die vorhandenen:
  erstellen/löschen/umhängen, Transform, Komponenten hinzufügen/entfernen, eine
  Variable anpassen, taggen, Szene leeren), damit jede Editoraktion ein
  Gegenstück hat, das ohne GUI aufgerufen werden kann. Das ermöglicht einen
  Kommandozeilen-Editor, der die Erstellung des Spiels mit denselben Befehlen
  steuert, ohne mit der GUI zu interagieren. Regel: Keine Szenenänderung aus der
  GUI umgeht den Manager; ein neuer Befehl wird mit seiner Klasse in
  `Comandos/` und seinem Fall in `tests/ComandosTests.cpp` hinzugefügt.
- Partikelsystem (`src/Particulas/`): Die Simulation ist **reine CPU** (sie
  berührt weder OpenGL noch glm) und lässt sich daher vollständig in den
  Headless-Targets testen, wie `LineBuilder`.
  - `SistemaParticulas` emittiert, integriert (Luftwiderstand und Schwerkraft),
    entfernt tote Partikel und begrenzt, wie viele leben: Ist das Limit
    erreicht, wird das älteste verworfen, sodass die Kosten pro Frame nicht davon
    abhängen, was im Inspektor bearbeitet wird. Der Zufall stammt aus einem
    `mt19937` mit Seed, und die Gleitkommazahl wird von Hand gebildet (nicht mit
    `uniform_real_distribution`, die nicht spezifiziert ist und sich zwischen
    Implementierungen unterscheidet): Die Simulation ist reproduzierbar.
  - `ParticulasBuilder` erweitert jedes Partikel zu einem Quad aus zwei
    Dreiecken mit bereits angewandter Größe und Rotation: Der Vertex-Shader
    projiziert nur. Es ist dasselbe Muster wie bei `LineBuilder` (ein
    verschachtelter VBO, ohne EBO).
  - Das **Effektprofil** ist das Drehbuch eines Partikels über seine
    Lebensdauer (Textur, Lebensdauer, Geschwindigkeit, Schwerkraft und die
    Größen- und Farbkurven). Die Emitterkomponente speichert es, und das Partikel
    teilt es, sodass es weiterlebt, auch wenn der Emitter aus der Szene
    verschwindet.
  - Die Komponente `EmisorParticulas` speichert die Daten des Emitters; ihr
    Laufzeitzustand (der Emissionsakkumulator) wird nicht serialisiert, wie es
    `Animador2D` mit seinem Frame macht. `GameScene` treibt das System voran und
    bittet jeden Emitter, seine Partikel freizugeben: Die Simulation läuft auch
    im Editor, nicht nur im Spiel.
  - Der Renderer (`src/Rendering/ParticulasRenderer.*`) kennt den Emitter
    nicht: Er erhält das System und zeichnet, was da ist, wie die anderen
    Renderer.
  - Das Grafik-Backend hat einen Partikel-Batch und einen **additiven
    Blendmodus** (`BlendMode`) erhalten: Feuer und Funken addieren ihre Farbe,
    statt sich mit dem Hintergrund zu mischen.
- Native Spieloberfläche (`src/UI/`): das HUD, das die Engine ohne Webbrowser
  zeichnet. Es existiert neben der Weboberfläche (`InterfaceComponent`): Es
  sind zwei verschiedene Systeme, und eine Szene kann beide haben.
  - Das Modul ist **reine CPU** (es berührt weder OpenGL, glm noch ImGui) und
    wird daher vollständig in den Headless-Targets getestet, wie
    `src/Particulas/`. `LienzoUI` platziert die Widgets (die neun Anker, Versatz
    und Größe), und `SistemaUI` beantwortet, über welchem Widget die Maus ist und
    welches gedrückt wurde. Der Interaktionszustand wird in jedem Frame neu
    aufgebaut: Er wird nicht serialisiert.
  - Die Oberfläche besteht aus Objekten: ein `Canvas` an der Wurzel und ein
    Kindobjekt pro Element (`RectTransformUI` mit `PanelUI`, `ImagenUI`,
    `TextoUI` oder `BotonUI`). Die Daten und ihr Format kommen aus der
    Szenenbibliothek. `RecolectorCanvas` (`src/Scenes/Juego/`) durchläuft die
    Hierarchie jedes aktiven Canvas und baut in jedem Frame dessen `LienzoUI`;
    der Interaktionszustand lebt in der Komponente und wird nicht serialisiert.
  - Im Editor zeichnet `HerramientaCanvas` (`src/Scenes/Editor/`) den
    ausgewählten Canvas über der Szenenansicht und bearbeitet die Rechtecke
    seiner Elemente mit der Maus (verschieben, Griffe und Pivot, mit
    Rückgängig); die Rechnung steckt in `src/UI/EdicionRectUI.*`. Bei diesen
    Elementen wird das 3D-Gizmo nicht verwendet.
  - Canvas im Modus **Kamera** und **Welt** werden in der 3D-Szene
    gezeichnet. `Canvas3D` und `PlanoCanvas` (`src/Scenes/Juego/`) liefern
    jeweils die Ebene (vor einer Kamera oder auf der XY-Ebene des Transforms)
    und schneiden den Mausstrahl mit ihr; ein näherer `CubeCollider` oder
    `EsfereCollider` blockiert den Klick. `GeometriaCanvas` macht aus dem
    Layout Quads auf dieser Ebene, und `CanvasRenderer3D` zeichnet sie nach den
    Partikeln mit dem Shader `ui3d` und Tiefentest; Text nutzt den SDF-Atlas
    von `AtlasFuente` (`src/Rendering/UI/`). Im Editor wählt
    `HerramientaCanvas3D` ihre Elemente mit einem Strahl von der Editorkamera
    aus und zieht sie.
  - Der Renderer (`src/Rendering/UIRenderer.*`) ist der **einzige** Punkt des
    Systems, der ImGui kennt: Er übersetzt die Rechtecke des Layouts in
    `AddRectFilled` / `AddText` / `AddImage` der Vordergrund-Draw-List. Die
    Komponente kennt er nicht: Er erhält die bereits platzierte Leinwand.
  - Die Maus erreicht das HUD über `ImGuiIO`, und `GameScene` verarbeitet sie,
    bevor die Skripte laufen, damit ein Skript den Klick im selben Frame sieht.
    Steht der Zeiger über einer Schaltfläche, dreht das Spiel die Kamera nicht
    mehr mit der Maus (`EditorInput` fragt die Szene).
  - Die Benachrichtigung über Klicks erfolgt **per Abfrage**, nicht per
    Callback: Die Engine ruft nur die Skripte auf, nie umgekehrt.
- Inspektions-API (`src/Inspeccion/`): der öffentliche Vertrag der Engine für
  externe Werkzeuge. Die CLI (`FunshiEngineCLI`) ist ein **eigenes Projekt**,
  das diesen Vertrag nutzt; die Engine veröffentlicht die API und die CLI
  verwendet sie.
  - `IApiEscena` (`ApiEscena.h`) bietet: Objekte mit kombinierbaren Filtern
    auflisten (Komponente, Tag, ID, exakter oder Teilname, Objekttyp und Limit),
    ein Objekt ansehen, die Komponenten eines Objekts mit ihren Variablen und
    Werten ansehen, Komponenten erstellen/entfernen, eine Variable zuweisen, die
    globale Position abfragen, Objekte erstellen, sie taggen, die Szene
    speichern und laden. `versionApiEscena` versioniert diesen Vertrag und ist
    **unabhängig** von `versionRuntimeScript` (dem Skript-Cache): Das Erhöhen
    der einen verwirft die andere nicht.
  - `PropiedadesComponentes` ist der Katalog der Variablen jedes
    Komponententyps (Name, Typ, zulässige Werte und das Getter/Setter-Paar).
    Diese Liste gab es vorher nicht: Jedes GUI-Panel bearbeitete seine
    Komponente mit seinem eigenen Cast, und es gab keine Möglichkeit, eine
    Variable über ihren Namen zu lesen oder zu schreiben. Der Zugriff erfolgt
    immer über die öffentlichen Getter und Setter der Komponente, nie über die
    internen Daten: `Transform` hält zwei Kopien seines Zustands (die
    serialisierte und die vom Rendering genutzte), und nur die Setter halten sie
    synchron.
  - `TextoValor` übersetzt zwischen Text und Wert (Ganzzahl, Gleitkommazahl,
    Boolean, Vektoren und Aufzählungen über ihren Namen). Ein Wert wird **vor**
    dem Einreihen des Befehls **geprüft**, sodass ungültiger Text die Szene nicht
    halb verändert zurücklässt.
  - Jede Änderung über die API läuft über den `GestorComandos` und lässt sich
    daher genauso rückgängig machen wie im Editor. Da `GestorComandos::ejecutar`
    nicht fehlschlagen kann, prüft die API vor dem Einreihen (Objekt
    vorhanden, Komponententyp bekannt, Katalogvoraussetzung erfüllt, Wert
    interpretierbar) und gibt den Grund der Ablehnung zurück.
  - Die Szene wird mit einem Pfad-**Präfix** gespeichert und geladen
    (`<präfix>BBDDObjetos.txt` ist der Index und `<präfix>/` der Ordner mit
    einer Binärdatei pro Objekt), genau wie die Engine beim Speichern eines
    Projekts.
- Per Code steuerbare Einstellungen: Die öffentlichen Daten, die die
  Komponentenpanels (`Settings*`) anzeigen, müssen ein per Code beschreibbares
  Gegenstück haben: Setter der Komponente und/oder Einträge in den
  Skripttabellen (`ApiScriptGameObject`/`ScriptServices`, append-only). So kann
  das, was im Inspektor mit Schiebereglern/Kontrollkästchen eingestellt wird,
  auch aus Skripten erzeugt und gesteuert werden, und das Erstellen von Objekten
  per Code hängt nicht von der GUI ab.

### Entitäten, Objekte und Komponenten

- `Entity` ist die eigentliche Basis der Szene: Sie besitzt ihre Komponenten
  (`ListaDE<Component*>` plus die Besitzer), kennt ihren Platz in der Hierarchie
  und ihren Ursprungs-Transform und implementiert den gemeinsamen Teil der
  Serialisierung (Reihenfolge der Blöcke, Transform und Komponentenliste) sowie
  den globalen Transform. Die abgeleitete Klasse steuert nur ihre eigenen
  Attribute bei (`serializeLocalAtributes`/`deserializeLocalAtributes`).
- `GameObject` erweitert `Entity` und implementiert `Comparable<GameObject>`.
  Es fügt hinzu: eine ganzzahlige ID, einen Namen (`inputName[25]`), eine
  Hilfsfarbe (`auxColor`), einen Zustand (`bool`), den Zyklus `update(dt)` und
  die konkrete Logik der binären Serialisierung.
- `Modelos3D` erweitert `GameObject`. Es lädt Geometrie (Eckpunkte, Normalen,
  Indizes) über Assimp und serialisiert zusätzlich den Pfad der Modelldatei. Es
  hat keine Zeichenmethode: Die Entität kennt die Rendering-Schicht nicht, und
  `SceneRenderer` zeichnet sie über `MeshRenderer`.
- `GameObject` bindet die konkreten Komponenten nicht ein: Es deklariert sie,
  und wer sie verwendet, bindet ihren Header ein. So zieht die Domäne weder die
  Physikkomponente (noch Bullet) noch die Modellkomponente (noch Assimp) mit.
  Der einfache Typ `color` (RGBA) liegt in `TypeUtils.h`, damit das Objekt nicht
  von der Komponente `Color` abhängt.
- Die konkreten Komponenten sind: `Transform`, `Color`, `Model`, `Material`,
  `Light`, `AudioSource`, `Musica`, `InterfaceComponent`, `Grid`, `Script`,
  `EsfereCollider`, `CubeCollider`, `MallaCollider` und `RigidBody`. Alle erben
  von `Component` und serialisieren ihre binären Daten.
- `ComponentFactory` bündelt die Erstellung über den Typnamen sowohl aus der GUI
  als auch beim Deserialisieren (`"CameraComponent"` akzeptiert den Alias
  `"Camera"`).
- Der Katalog legt außerdem das **Symbol** jedes Komponententyps fest (den Pfad
  des PNG in `Imagenes/GUI-Image/Component-Image/`). Das Symbol wird **aus dem
  Typ abgeleitet** und nicht serialisiert: Der Typname ist bereits das
  gespeicherte Datum der Szene, daher würde das Speichern des Symbols die
  Quelle der Wahrheit verdoppeln. Der Inspektor zeichnet es links neben den
  Komponentennamen, aufgelöst durch `IResolutorIconos` (die Regel liest den
  Katalog; die Textur wird bei Bedarf auf die GPU geladen).
- `Component` deklariert zwei Serialisierungs-Hooks (`serializeComponent` und
  `deserializeComponent`): Das sind die zwei Methoden, die jede Komponente
  implementiert. Die Basis bietet `saveComponent` und `loadComponent` als
  Einstieg für die Engine; sie leiten an die Hooks weiter und werden nicht neu
  implementiert, sodass die Serialisierung einer Komponente an einer einzigen
  Stelle liegt.
- `Component::onLoaded(GameObject&)` ist der polymorphe Hook nach dem Laden:
  `deserializeEntityComponents` wendet `loadComponent()` und danach den Hook an,
  ohne über den Typnamen zu verzweigen. `Color` nutzt ihn, um seinen Wert in
  `GameObject::auxColor` (den Puffer des Inspektors) zu spiegeln; jede neue
  Komponente mit Abhängigkeiten nach dem Laden implementiert ihn, statt die
  Ladeobjekte aufzubrechen.
- `Transform` liefert lokale und globale Transformationen mit GLM; es stellt
  die Matrixzerlegung für ImGuizmo bereit und schützt seine Kette gegen NaN
  (nicht endliche Werte gelangen weder in den Zustand noch ins Rendering).
- Die Physikkette: Die Collider erzeugen die `btCollisionShape` (neu aufgebaut,
  wenn sich der Radius ändert), `RigidBody` verbindet sie mit der Welt von
  `PhysicsEngine`, und die Synchronisierung der Transformationen zwischen
  Objekt, Collider und Körper erfolgt mit zusammengesetzten Matrizen (globales T
  des Besitzers + Collider-Offset), nicht mit losen Deltas.

### Hierarchie und Container

- `ArbolEnlazado<GameObject*>` bildet die Eltern-Kind-Hierarchie in
  `SceneRegistry` ab. Es gibt die Objekte, auf die es zeigt, nicht frei (der
  Besitz liegt im Vektor).
- `ListaDE<GameObject*>` ist eine neu aufbaubare lineare Ansicht von
  `SceneRegistry`, genutzt von GUI, Rendering, Beleuchtung und Aktualisierung.
  Auch sie besitzt nichts.
- `TNodo` hält seine Kinder über eine `ListaDE<TNodo<E>*>`; `DNodo` implementiert
  die Knoten doppelt verketteter Listen und `BNodo` die des Binärbaums (mit
  rekursivem Teilbaum-Destruktor).
- Die generischen Strukturen sind Header-only, um die Instanziierung von
  Templates zu ermöglichen.
- Zustand der Strukturen (siehe `tests/EstructurasTests.cpp`):

- **Von der Engine verwendet**: `ListaDE`, `PriorityListaDE`, `ArbolEnlazado`.
    ListaDE und ArbolEnlazado wurden korrigiert (Knoteninitialisierung,
    `addFirst`, Freigabe von Knoten in `remove` und Destruktoren,
    Löschreihenfolge in `deleteRoot`/`deleteInternalNode`/`deleteExternalNode`),
    und ihr Verhalten ist durch die Suite abgedeckt.
  - **Verfügbar und getestet, aber noch ohne Nutzer**: `MinHeap`, `MaxHeap`,
    `ListMergeSort` und `ArbolBinarioEnlazado`. Sie wurden implementiert (vorher
    waren es leere Stubs, die das README als fertig ansah) und mit denselben
    Tests validiert, bereit für die Engine, sobald sie gebraucht werden.

### GUI

- `GeneralUserInterface` definiert die gemeinsame Schnittstelle (`initGUI`, `contentGUI`, `printGUI`, `endGUI`).
- `GUIManager` dient als Fabrik und zentrale Registry aller Fenster des
  Editors. Er bietet typisierte Methoden (`getMenuGUI`, `getTreeFilesGUI` usw.),
  speichert/stellt den Offen/Geschlossen-Zustand der Fenster wieder her und
  **besitzt den `FileManager`** des Projekts.
- Der Dateibrowser besteht aus drei Teilen: `FileManager` (Fassade, die das
  Modell `GestorDeArchivos` und die Domänenoperationen
  —erstellen/umbenennen/löschen/kopieren/**verschieben**— besitzt, **plus die
  gesamte native E/A des Systems**: Dialoge zur Ordner-/Dateiauswahl, Öffnen mit
  der Standardanwendung, symlink-sichere Verzeichnisauflistung und Vorlagen für
  C++/Java-Skripte), `FileSelection` (gemeinsamer Navigationszustand) und die
  Ansichten `TreeFilesInterface`/`ContentFolderInterface`, die nur mit der
  Fassade sprechen (ohne eigene `system()`/`popen()`/`ShellExecute*` oder
  `directory_iterator`).
  `FileSystemWatcher` meldet externe Änderungen (inotify), damit neu gescannt
  wird.
  Das **Ziehen** übernimmt `SoltarEnCarpeta.h`, das beide Ansichten teilen: Im
  Raster verschiebt das Ablegen (mit `Strg` kopiert es), auf einer Zeile des
  Baums verschiebt es immer (Ausschneiden und Einfügen, ohne Kopieroption);
  beim Verschieben veröffentlicht es `ArchivosReubicados`, damit der
  Projektmanager die Referenzen der Szene umschreibt und speichert; der
  Vergleich dieses Präfixes liegt in `PathUtils::rutaBajo` und behandelt `/` und
  `\` unter Windows als denselben Trenner, weil der Browser die Pfade aus
  `std::filesystem` mit `\` erhält und die Szene sie mit `/` auflöst. Das
  **Umbenennen per Rechtsklick** (Raster und Baum) liegt in
  `RenombrarElemento.h`: derselbe Modal in beiden Panels und ein einziger
  Festplattenpfad, der, wenn die Änderung erfolgt ist, dasselbe
  `ArchivosReubicados` veröffentlicht; wer umbenennt, bleibt Herr seiner
  Navigation (der Baum verschiebt `rutaVisible` und die pfadbasierte
  Erweiterung des Zweigs vor dem erneuten Scannen).
  `GestorDeArchivos::renombrar` weigert sich ebenfalls, ein vorhandenes Ziel zu
  überschreiben (dasselbe Kriterium wie beim Verschieben, erlaubt ist nur
  DASSELBE Element, z. B. bei Änderungen der Groß-/Kleinschreibung);
  `GestorDeArchivos::mover` verwendet `rename`, das atomar ist, und weicht nur
  auf Kopieren+Löschen aus, wenn das Ziel auf einem anderen Laufwerk liegt; es
  lehnt ab, ein belegtes Ziel zu überschreiben oder einen Ordner in sich selbst
  zu verschieben. Beim Laden der Szene ruft `GameScene::loadScene` dasselbe
  Modul auf, um defekte Referenzen zu heilen (es sucht den Namen unter der
  Projektwurzel): Bei genau einem Treffer repariert und speichert es; bei
  mehreren oder keinem warnt es im Log und rät nicht.
  Was von **außerhalb** des Projekts kommt (Ziehen aus dem Dateimanager des
  Systems und Einfügen mit `Strg+V` aus der Zwischenablage des Systems), tritt
  über zwei Verträge ein, `IServicioDrop` und `IServicioPortapapeles`, die der
  Editor in die Fassade injiziert: Das Dateimodul kennt weder die System-API
  noch GLFW. `ReceptorDropGlfw` reiht die abgelegten Pfade ein (das System
  liefert sie außerhalb des GUI-Frames), und `PortapapelesSistema` liest sie aus
  der Zwischenablage der Plattform (`CF_HDROP` unter Windows, `text/uri-list`
  unter Linux), mit den reinen Parsern in `PortapapelesParsers.h`. Die
  Importrichtlinie liegt in `ImportarArchivos.h`: Sie kopiert ohne zu
  überschreiben (sie erzeugt einen eindeutigen Namen), kopiert Ordner rekursiv,
  und eine fehlgeschlagene Quelle bricht den Rest nicht ab.
- `SceneSelectedInterface` beobachtet die injizierte Szene und delegiert
  Bearbeitungsoperationen an `EditorController`. Zum Erstellen von Objekten
  verwendet es `GameObjectFactory`.
- `SceneObjectTree` zeichnet den Objektbaum (mit Drag & Drop zum Umhängen).
- `SettingsObjectInterface` inspiziert ein ausgewähltes `GameObject` und
  erstellt/aktualisiert die spezifischen `Settings*`-Panels jeder vorhandenen
  Komponente. Das Kontrollkästchen **„Gizmo aktiv“** von `SettingsTransform`
  schaltet das Gizmo dieses Transforms (des Objekts oder des Collider-Offsets)
  ein/aus, ohne die Auswahl aufzuheben.
- `SceneMenuBarInterface` bietet die Steuerelemente für Debug/Spiel und während
  einer Simulation Pause/Reset/Beenden; die Übergänge laufen über den
  Orchestrator.
- `MenuGUI` ist die Fassade des Pakets `MenusGUI` (Hauptmenü): `MenuModel`
  (reine Logik) + `MenuView` (ImGui) + `StartMenuPresenter` (Brücke zur
  Engine). Siehe `src/GUI/MenusGUI/README.de.md`.
- **An die Auflösung angepasste GUI:** Die Grundschriftgröße ist 15 px, und
  `TemaEditor` skaliert Abstände, Radien und Schrift mit
  `EscalaInterfaz::vigente()` (die Skalierung des Monitors oder die aus den
  Optionen, falls der Benutzer sie festgelegt hat). Eine Änderung der Skalierung
  (Option oder `glfwSetWindowContentScaleCallback`) wird in `MainBucle` vor
  `ImGui::NewFrame()` erneut angewandt. Regel für neuen Code: Keine GUI-Größe
  steht in festen Pixeln; man schreibt `Ui::px(n)` (aus `GUI/Tema/Escala.h`),
  das `n` relativ zur Grundschrift von 13 px ausdrückt, oder verwendet
  `GetFrameHeight()`/`GetContentRegionAvail()`.

### Texte und Sprachen

Alle Texte, die die Engine anzeigt, liegen in einer einzigen Datei,
`src/Localizacion/Textos.inc`, in einem **positionsbasierten** Format:

- Die Datei hat einen Block pro Sprache. Jeder Block beginnt mit
  `IDIOMA(nummer, "code", "name")`, und die Nummern sind fortlaufend: `0` ist
  Spanisch (Basissprache), `1` Englisch, `2` Portugiesisch (Brasilien), `3`
  Russisch, `4` Deutsch und `5` Japanisch. Der Name steht in der jeweiligen
  Sprache (`"Español"`, `"Русский"`, `"日本語"`): Das zeigt das Auswahlfeld an.
- Alle Blöcke haben dieselben **N** Texte in derselben Reihenfolge
  (`Localizacion::kCantidadTextos`). N ist der Abstand zwischen einer Sprache
  und der nächsten.
- Der Text an Position `i` der Sprache `n` liegt bei `n * N + i` einer einzigen
  Tabelle. Der Code fragt ihn mit
  `Localizacion::texto(numeroIdioma, Texto::Nombre)` ab; `Texto::Nombre` ist die
  Position `i`, erzeugt aus Block 0, sodass niemand lose Zahlen schreibt.
- Der Compiler prüft (`static_assert`), dass die Sprachen fortlaufend nummeriert
  sind und jeder Block dieselben Texte an denselben Positionen hat: Ein
  fehlender oder verrutschter Text kompiliert nicht.
- Ein leerer Text (`""`) in einer Sprache zeigt den aus Sprache 0. Eine nicht
  vorhandene Sprachnummer verwendet Sprache 0.
- Die Konfiguration speichert den **Code** (`"es"`, `"en"`), nicht die Nummer
  oder den Namen, sodass Umsortieren oder Umbenennen von Sprachen Gespeichertes
  nicht beschädigt. Alte Werte (`"Espanol"` ohne ñ, `"English"`) werden beim
  Laden migriert.
- Einen Text hinzufügen: eine Zeile `TEXTO(Nombre, "...")` in **jedem** Block,
  an derselben Position. Eine Sprache hinzufügen:
  `ExtractorTextosCpp --nuevo-idioma <code> <name>` hängt den Block mit leeren
  Texten am Ende an, und `--traducciones <json> --bloque N` lädt sie; die Sprache
  erscheint von selbst im Auswahlfeld. `idiomas-tests` schlägt fehl, wenn
  unübersetzte Texte übrig bleiben (`Localizacion::textosSinTraducir`) oder wenn
  ein Zeichen in den Schriften aus `Fuentes/` keine Glyphe hat.
- Für ImGui baut `Localizacion::etiqueta(Texto::X)` `"<text>###X"`: Die ID
  ändert sich beim Sprachwechsel nicht. Modale übersetzen den Titel und behalten
  eine feste ID (`"###DialogoRenombrar"`); ihr `OpenPopup` verwendet dieselbe ID.
- Aktuelle Sprache des Editors: `main` legt sie beim Start fest und `MainGUI`
  beim Sprachwechsel (`Localizacion::fijarIdiomaActual`); die Fenster lesen sie
  mit `Localizacion::tr(Texto::X)` und ändern sich sofort.
- Schreibregeln: Die Datei ist UTF-8, und die Texte behalten ihre Rechtschreibung
  (Akzente, ñ, `¿?`, Kyrillisch, Kana und Kanji; sie werden von der Schrift Noto
  gezeichnet, die `FuentesEditor` lädt, und MSVC kompiliert mit `/utf-8`). Im
  Spanischen wird Voseo verwendet („Escribí“, „Seleccioná“) und nur der erste
  Buchstabe großgeschrieben („Eliminar carpeta“); im Englischen ebenso („Delete
  folder“). Immer ganze Sätze: kein „del %s“ mit einem losen Wort, weil eine
  andere Sprache den Satz nicht gleich bildet. Portugiesisch, Russisch und
  Deutsch verwenden die Höflichkeitsform; Japanisch die höfliche Form
  (desu/masu) und Satzzeichen in voller Breite. Übersetzungen behalten dieselben
  `%`-Platzhalter in derselben Reihenfolge (das prüfen das Werkzeug und
  `idiomas-tests`).
- Werkzeug: Die Texte werden mit `ExtractorTextosCpp` (eigenes Repository,
  `TheOpenTool`) aus dem Code nach `Textos.inc` übertragen.

Stand: Jeder Text, den der Editor direkt an ImGui übergibt, stammt aus
`Textos.inc` (Startmenü, Menüleiste, Hierarchie, Browser, Inspektor,
Statusleiste, Export, Partikel, Terminal, Kameras). Die Listen der
Auswahlfelder werden mit `Texto` gebildet und beim Zeichnen übersetzt. Die
Namen der Komponenten (Menü „Komponente hinzufügen“ und Überschriften im
Inspektor) und die Skybox-Flächen ebenfalls. Bewusst ausgenommen sind die
Meldungen der Inspektions-API und der Logs.

Fenstertitel: Jedes Fenster behält seinen internen Namen
(`WindowNames::Settings`), der Schlüssel für gespeicherten Zustand, Dock und
Mods ist. `ImGui::Begin` erhält `WindowNames::titulo(nombre)`, das
`"Inspector###Settings"` bildet: ImGui berechnet die ID nur aus dem Teil ab
`###`, daher erzeugt ein Sprachwechsel kein neues Fenster und verschiebt es
nicht. Das Dock sucht und verankert mit `WindowNames::idImGui(nombre)`
(`"###Settings"`). Beim Umstieg auf dieses Schema passt die gespeicherte
`imgui.ini` (die `"Settings"` als ID verwendete) einmalig nicht mehr, und die
Fenster kehren an ihren Standardplatz zurück.

### Persistenz

- `SceneSerializer` ist allein für die Datei `BBDDObjetos.txt` und die einzelnen
  `.db`-Dateien zuständig. Er speichert in Preorder: Er schreibt die
  Binärdatei jedes Objekts und erfasst den Pfad; er fügt `=>` ein, um einen
  Block von Kindern zu öffnen, und `<=`, um ihn zu schließen.
- Das Laden baut die Szene **rekursiv** wieder auf (`loadPreOrder` mit
  Vorausschau auf Marker) und stellt Eltern und Kinder wieder her; jedes Objekt
  wird über `EditorController` direkt in `SceneRegistry` eingefügt. Der Index
  wird **binär** geöffnet (das `seekg(tellg())` der Vorausschau ist im
  Textmodus mit CRLF nicht zuverlässig, siehe `DocuTecnicoBugs.de.md` §7), und
  jede Zeile wird gegen das strikte Muster `ObjectN<ganzzahl>.db` geprüft: Was
  nicht passt —oder ein Kind mit ID 0, das `ObjectN0.db`, die Binärdatei der
  Wurzel, lesen würde— wird mit Warnung übersprungen.
- `Binario` kapselt die Binärströme, die die Entitäten verwenden.
- `GameObject::saveEntity/loadEntity` koordiniert die eigene binäre
  Serialisierung (globale und lokale Attribute, Komponenten).
- Die Editorkonfiguration wird in JSON mit **einer einzigen Quelle der
  Wahrheit** gespeichert: `Configuracion/ConfigPersistence.{h,cpp}` (reines
  JSON, zustandslos) auf `Configuracion/ProjectPaths.{h,cpp}` (Pfade), mit
  `EditorConfig.{h,cpp}` als stabiler Fassade, die `datos()` und
  `cargar*/guardar*` für main, Szenen und Tests bereitstellt. Der
  **Lebenszyklus der Projekte** (`asegurarEstructuraProyecto`,
  `asegurarEstructuraBase`, `renombrarProyecto`, `eliminarProyecto`) ist nicht in
  EditorConfig implementiert: Es sind **Delegationen an `ProjectManager`**, den
  einzigen Besitzer von CRUD, den Migrationen der alten Struktur und den
  Ausweichpfaden beim Kopieren zwischen Geräten (die Migration verschiebt lose
  Ordner der Datenwurzel nach `Proyects/`; die reservierten Ordner der Engine
  —`Proyects`, `Configuraciones`, `Exportaciones`, `Mods`, `cache` (Mod-Cache),
  `logs` und weitere— werden durch `ProjectPaths::esReservado` ausgeschlossen).
  Die Regel, welches Projekt beim Start geöffnet bleibt (Menü, außer bei
  `--proyecto`, und ob es der erste Start ist), liegt isoliert, ohne Festplatte
  oder UI, in `Configuracion/ProyectoInicial.h`. Die Orchestrierung des gesamten
  Projektablaufs auf dieser Fassade (was beim Start, Öffnen, Speichern,
  Umbenennen, Löschen und Exportieren geschieht und welche `imgui.ini` gilt)
  liegt in `Proyectos/GestorDeProyectos` (aus `main.cpp` herausgelöst). Sie
  speichert zwei Dateien neben der Binärdatei (Linux und Windows), und jedes Feld
  landet in der einen oder anderen, je nachdem, ob es eine Einstellung der
  Maschine oder des geöffneten Projekts ist:
  `<directorioEjecutable>/FunshiEngine-DATA/Configuraciones/Configuracion.json`
  (**allgemein**: letztes Projekt, Sprache (Code `es`/`en`),
  Kameraempfindlichkeit, Bewegungsempfindlichkeit und Erscheinungsprofil) und
  `Proyects/<projekt>/Memory/ConfiguracionProyecto.json` (**pro Projekt**:
  Operation und Koordinatensystem des Gizmos, Kamerafenster, Offen/Geschlossen-
  Zustand der Fenster von `GUIManager` und aktive Kamera per ID).

Tolerant gegenüber fehlenden oder beschädigten Dateien: Die Standardwerte
  liegen in `EditorConfig.h`/`ConfigPersistence.h`.
  Die Wurzel `FunshiEngine-DATA` ist nicht immer
  `<directorioEjecutable>/FunshiEngine-DATA`: `ProjectPaths::directorioBase()`
  ermittelt sie, indem es prüft, ob sie beschreibbar ist, und weicht andernfalls
  auf den Datenordner des Benutzers aus (`%APPDATA%` unter Windows,
  `$XDG_DATA_HOME` oder `~/.local/share` unter Linux). Siehe „Ermittlung der
  Datenwurzel“ weiter unten.
  - **Atomares Schreiben**: `ConfigPersistence::escribirJson` schreibt in
    `<datei>.tmp` und benennt darüber um; eine Unterbrechung mitten im
    Schreiben hinterlässt weder ein abgeschnittenes JSON noch herumliegende
    temporäre Dateien.
  - **Verzögertes Speichern der allgemeinen Konfiguration**:
    `EditorConfig::solicitarGuardadoGeneral` reiht Live-Änderungen aus den
    Optionen ein, und `volcarGuardadoGeneral()` (von main einmal pro Frame
    aufgerufen) schreibt höchstens einmal pro `kIntervaloEscritura` (250 ms);
    `guardarGeneral()` (Strg+S, Beenden, Zurücksetzen) schreibt Ausstehendes
    sofort.
  - Das Layout `imgui.ini` wird ebenfalls beim Projekt gespeichert (nicht im
    CWD).
- `Proyects/<projekt>/Memory/Rendimiento.json`: die Leistungsschalter des Spiels (Profil, Zeichnen, Qualität, Schatten und Physik), bearbeitet im Fenster **Projektleistung**. `Configuracion/ConfigRendimiento.h` (ohne GL, nur Header) liest und schreibt sie atomar, begrenzt jeden Wert auf seinen Bereich und behält unbekannte Schlüssel. Der Editor lädt sie beim Öffnen des Projekts, das exportierte Spiel aus `Data/Rendimiento.json` (die Exporter für Desktop und Android kopieren sie). Ohne Datei entsprechen die Werte dem gewohnten Verhalten. Der Rest der Engine liest sie über `ConfigRendimiento::actual()`. Rückseitenentfernung (`dibujado.descarteCarasTraseras`): `MeshRendererDibujo` aktiviert `GL_CULL_FACE` pro Zeichenaufruf, außer bei doppelseitigen Materialien (`IMaterial::esDobleCara()`, gespeichert als Material v4 `FMtD`; ohne diese Option wird weiterhin v3 `FMtC` geschrieben), und dreht die Vorderseite bei negativer Skalierung um. `ProjectManager` legt neue Projekte mit aktivierter Entfernung an, und `AssimpMeshLoader` warnt, wenn die meisten Flächen eines Modells umgedreht sind (`Mesh::proporcionCarasInvertidas()`). Mit `dibujado.ordenarObjetos` sammelt der Szenendurchgang die sichtbaren Meshes und sortiert sie mit `Rendering::ordenarDibujos` (`Rendering/Escena/OrdenDibujo`): opake nach Entfernungsstufe, Material und von vorne nach hinten; transparente zuletzt, von hinten nach vorne; Debug-Markierungen kommen danach. Immer, ohne Schalter: `ShaderProgram` lädt ein Uniform, das schon diesen Wert hat, nicht erneut hoch (nur solange es das aktive Programm ist), und ein opaker Bereich, der die Horizontausblendung nicht erreicht, wird ohne Blending gezeichnet. Mit `dibujado.instanciado` und wenn das Backend `glDrawElementsInstanced` hat (`IRenderBackend::soportaInstanciado()`), fasst `Rendering::agruparInstancias` opake Kopien ohne Knochen mit demselben Mesh, derselben Materialsignatur (`mezclarFirmaMaterial`: Werte, keine Zeiger) und demselben Vorzeichen der Determinante zusammen; jede Gruppe wird mit `drawMeshInstanced` gezeichnet (Matrizen in den Attributen 7-10, `uInstanciado` im Mesh-Shader). `PasadaSombras` bildet pro Karte eine Signatur (`Rendering/Sombras/CacheSombras`: Lichtmatrizen, Textur und Auflösung der Karte, jedes Mesh und Terrain, das ihr Volumen berührt; mit Terrain auch die Kamera) und zeichnet mit `sombras.estaticasCacheadas` den Slot nicht neu, wenn die Signatur der des letzten vollständigen Zeichnens entspricht; ein Schattenwerfer mit Knochen macht die Signatur ungültig. Mit `calidad.lod` und `calidad.lodAutomatico` baut `Rendering/Mallas/NivelesDetalle` (meshoptimizer, feste Ränder) Indexstufen über denselben Vertices; `MeshRenderer::obtenerGpu` lädt sie im selben EBO nach den Mesh-Indizes hoch (`MeshGPU::fijarIndicesBase`), und der Szenendurchgang wählt die Stufe mit `DescarteObjetos::fraccionPantalla` und `elegirNivelDetalle` (auch Teil des Instanziierungsschlüssels).
- Ordner eines Projekts: `Proyects/<projekt>/` mit `Memory/` (Szene,
  Projektkonfiguration und `imgui.ini`) und der Asset-Wurzel `src<projekt>/`
  (Meshes, Texturen, Materialien und die Asset-Ordner, die der Benutzer anlegt:
  im Effektfenster erzeugte Effektprofile landen in `src<projekt>/Particulas/`
  und Prefabs in `src<projekt>/Prefabs/`). Diese Pfade stammen aus
  `ProjectPaths` (`directorioSrc`, `directorioScripts`), auch für den Exporter
  des eigenständigen Spiels, der sie dort über `Exportador/RutasExportacion.h`
  (reine Logik, Header-only) anfordert, statt sie aus dem Projektordner
  zusammenzusetzen: Als sie von Hand zusammengesetzt wurden, wurden Kopien
  stillschweigend übersprungen, und das exportierte Spiel kam ohne Sounds, ohne
  die Skripte des Benutzers und ohne Konfiguration heraus.
- Die Engine legt nur `Memory/`, `src<projekt>/` und ihren globalen Ordner
  `Mods/` an: Die Asset-Ordner (`Sonidos/`, `Scripts/`, die `Mods/` des
  Projekts) legt der Benutzer im Browser an. Assets werden über ihren Pfad
  referenziert, daher hängt keines von einem bestimmten Ordner ab.
- Bekannte Einschränkung: Die binäre Serialisierung ist nur **teilweise**
  versioniert (mehrere Komponenten tragen eine Magic-Nummer und eine Version,
  und die Szene prüft den Index streng, aber es gibt keine globale
  Versionierung pro Komponententyp und keine formale Größenprüfung): Eine
  Änderung an der Attributstruktur einer unversionierten Komponente macht
  gespeicherte Szenen weiterhin ungültig.

### Dynamische Skripte

- `Script` (Komponente) steuert den Lebenszyklus des Moduls und speichert die
  Werte der Felder (`SerializeField`) in der binären Serialisierung der Szene.
- `ScriptRuntime` registriert die Backends nach Dateiendung,
  kompiliert/lädt die Quelle und wendet Hot Reload an, indem es das
  Änderungsdatum vergleicht (es behält die Werte und injiziert sie über den
  Feldnamen neu).
- `IScriptBehaviour` definiert die Schnittstelle: `onStart`/`onUpdate`/`onStop`
  und `camposReflejados()`; die Engine injiziert die Tabelle
  `MotorScript::ApiScriptGameObject` (Name, vollständiger Transform mit Gettern
  für Rotation/Skalierung, Log und horizontale Steuerung/Sprung über
  `RigidBody`) und die Tabelle `MotorScript::ScriptServices` (Audio und Musik
  per Pfad, Objektsuche nach Name, ID oder Tag und Tastaturabfrage über
  `InputScripts`, von `GameScene` beim Start der Simulation injiziert), damit
  das Skript nicht gegen die Engine linkt. Beide Tabellen folgen einer
  APPEND-ONLY-Versionierung mit einem abschließenden Feld `version` für
  Laufzeitprüfungen. Die Positionen der Transform-API sind lokal. Beim Beenden
  behält GameScene die Dienste, bis `onStop` abgeschlossen ist, stoppt die von
  Skripten gestarteten Audio-Handles und trennt dann den Kontext, ohne den
  Audiobesitz der Komponenten zu berühren. `InputScripts` stellt die
  Tastaturflanken und das Maus-Delta in Pixeln im aktuellen Frame bereit.
-   `BehaviourReflection` implementiert die Reflexion über Makros
  (`REFLECT_INICIO`, `CAMPO`, `ARRAY`, `GRUPO`, `GRUPOS`, `COMPONENTE`, `FIN`),
  die Umwandlung typisierter Werte und die selbstbeschreibende binäre
  Serialisierung der Felder.
- Eine Referenz auf eine Komponente eines anderen Objekts (`TagTipo::Componente`,
  Makro `REFLECT_COMPONENTE(campo, "Tipo")`) wird über den **Namen des
  Besitzerobjekts** serialisiert. Die Engine löst sie mit zwei Hooks auf, die
  `GameScene` injiziert (`fijarResolverComponentes`): Name+Typ → Zeiger und
  Zeiger → Besitzername.
- Die API umfasst physikalische Eigenschaften (Masse, Schwerkraft pro Körper,
  Reibung, Sperren), globale Schwerkraft und Objektverwaltung
  (erstellen/klonen/zerstören, Collider und Körper hinzufügen) mit einer bis
  zum Frame-Ende verzögerten Warteschlange; `ClonadorObjetos` (tiefe Kopie per
  Serialisierungs-Roundtrip) teilen sich die Skripte und Strg+C/V des Editors
  (`EditorController::duplicarObjeto`).
- `BackendCpp` kompiliert die `.cpp` mit dem konfigurierten Compiler zu
  `.so`/`.dll` und lädt sie mit `dlopen`/`LoadLibrary`; `BackendJava`
  (optional, `-DFUNSHI_JAVA=ON`) kompiliert mit `javac` und führt auf einer
  dynamisch über JNI geladenen JVM aus. Java erreicht dieselben Objektfunktionen
  und Szenendienste über die nativen Funktionen von `Nativo`, ohne direkt gegen
  die Module zu linken. Die C++- und Java-Caches enthalten die Version der
  Skript-Laufzeit, sodass eine API-/Laufzeitänderung die Quellen neu kompiliert;
  eine binäre ABI zwischen Engine-Versionen wird nicht angeboten.
  Die Wahl der Java-Toolchain liegt in `Behaviour/Backends/ResolucionJdk.h`,
  reinem Code (ohne JNI, damit er headless getestet werden kann): Er durchläuft
  die Kandidatenwurzeln in fester Reihenfolge und **paart** `libjvm` und `javac`
  aus derselben Wurzel, damit die `.class` mit demselben JDK kompiliert wird,
  das sie ausführt (bei zwei verschiedenen Toolchains erzeugt ein `javac`, der
  neuer als die JVM ist, `UnsupportedClassVersionError`, das die Engine als
  „Klasse nicht gefunden“ meldete). `FUNSHI_LIBJVM` und `JAVAC` haben weiterhin
  Vorrang vor der Suche; enthält die gewählte Wurzel kein `javac` (es ist ein
  JRE), wird kein anderer Compiler gesucht. Die Bibliothek, die `FindJNI`
  liefert, wird als Pfad der **Datei** eingebaut, nicht als Wurzel: Sie wird
  getrennt aufgelöst und nur, wenn diese Datei auf der Maschine existiert, weil
  sie beim Durchlauf über die Liste der Wurzeln immer verworfen wurde (es wurde
  `<datei>/lib/server/libjvm.so` gesucht). Text, der die JNI-Grenze überquert
  (`NewStringUTF`), wird mit `std::filesystem::path::u8string` nach UTF-8
  umgewandelt, das unter Windows die native ANSI-Kodierung nach UTF-8
  konvertiert; die Pfade, die an `JavaVMOption` und `Proceso::ejecutar` gehen,
  bleiben absichtlich schmal, weil diese APIs die native Kodierung verwenden.
  Die Flags, mit denen das Skript kompiliert wird, liegen in
  `Behaviour/Backends/ComandoCompilacionCpp.h` und erfüllen denselben
  CRT-Vertrag wie die Engine (`/MD` oder `/MDd` je nach Konfiguration, plus
  `/EHsc`): Die Reflexion überquert die Grenze der `.dll` mit STL-Objekten, die
  ein Modul reserviert und das andere freigibt, daher trennt eine andere CRT
  (z. B. die statische `/MT`) die Heaps und beschädigt den Speicher.
- Der Editor (`SettingsScript`) zeichnet die reflektierten Felder (Skalare,
  Arrays, Gruppen, Referenzen auf `GameObject` und auf Komponenten wie
  `InterfaceComponent`, zuweisbar per Ziehen aus ihrem Inspektor) und löst das
  Neukompilieren aus.
- Welcher Compiler aufgerufen wird, entscheidet `BackendCpp::compilador()` nach
  demselben Kriterium wie der Rest: `FUNSHI_CXX` aus der Umgebung, falls gesetzt
  (hat immer Vorrang), der von CMake eingebaute Wert **nur, wenn er auf der
  Festplatte existiert** —der eingebaute Pfad gehört zur Maschine, die gebaut
  hat, und existiert auf der des Benutzers nicht—, andernfalls `cl` aus dem
  PATH, wenn auf der Maschine ein MSVC-Toolset vorhanden ist, oder `g++` auf den
  übrigen Plattformen. Die MSVC-Umgebung stammt aus `vcvars64EnRaices`, das
  `vcvars64.bat` zwei Ebenen unter den Visual-Studio-Wurzeln sucht
  (`<wurzel>/<jahr>/<edition>` und auch die Build Tools, die genauso liegen);
  ist Visual Studio vorhanden, wird einfach `cl` aufgerufen, weil die
  vcvars-Umgebung es selbst in den PATH setzt, sodass die Engine nicht an die
  installierte Version gebunden ist. Beide Entscheidungen liegen als reine
  Funktionen in `ComandoCompilacionCpp.h` (`elegirCompilador` und
  `vcvars64EnRaices`, letztere mit den Wurzeln als Parameter), damit sie mit
  falschen Pfaden getestet werden können, ohne von Windows abzuhängen.
- Die Header, die das Skript beim Kompilieren einbindet
  (`Behaviour/IScriptBehaviour.h` und die drei, die es nach sich zieht), werden
  mit `RutaCabecerasScript` aufgelöst: Die Engine erhält den Quellordner über
  `FUNSHI_SRC_DIR`, den das Paket als relativen Namen `include` belässt und den
  der Editor gegen den Ordner der ausführbaren Datei auflöst (der
  Entwicklungsbuild überschreibt ihn mit dem absoluten Pfad des Checkouts).
  Fehlt dieser Ordner, warnt das Backend, bevor es den Compiler aufruft, statt
  ihn mit einem nicht vorhandenen `-I` scheitern zu lassen.

### Web-Spieloberflächen

Die grafischen Oberflächen der Spiele (HUD) werden in HTML/CSS/JS geschrieben
und auf einer eingebetteten Web-Engine aufgesetzt. Das Subsystem liegt in
`src/WebUI/` und folgt dem Muster Strategy + Registry der Audio- und
Skript-Backends:

- `InterfaceComponent` speichert nur den Pfad der `.html` (mit ihrer
  Platzierung: Anker, Versatz, Größe und `z`); die Web-Engine löst relative
  Ressourcen (CSS, JS, Bilder) selbst auf.
- `IWebUIBackend` ist der Vertrag der Web-Engine: `ejecutarSubproceso` (Rolle
  als Unterprozess der Web-Engine, vor allem anderen in `main`), `inicializar`
  (Start einmal pro Prozess, wenn GL bereit ist), `bombear` (Nachrichtenschleife
  pro Frame), `cargar`, `redimensionar`, `actualizar`, `establecerEstado`
  (übergibt den JSON-Zustand an die Seite), `leerSalida` (sammelt
  `FunshiUI.salida` ein), `render` (gibt das Textur-Handle für ImGui zurück),
  die neutrale Eingabe (Maus mit `BotonRatonWebUI`, Mausrad, Tastatur per
  GLFW-Code und Fokus), `descargar` und `apagar`. Keine dieser Methoden hat ein
  Standardverhalten: Jedes Backend deklariert sie, sodass ein unvollständiges
  Backend nicht kompiliert, statt ein Schweigen zu erben, das die Engine nicht
  bemerkt.
- `WebUIRuntime` ist die Verteilerfassade: Sie hält eine Registry von Backends
  und wählt das aktive (per Konfiguration, mit Rückfall auf das Null-Backend bei
  unbekanntem Namen). Sie stellt den globalen Zyklus bereit
  (`ejecutarSubproceso`, `inicializar`, `bombear`, `apagar`, die `main.cpp` und
  `main_juego.cpp` aufrufen) und leitet den Zyklus jeder Ansicht an das aktive
  Backend weiter. Sie ist die einzige Tür, die der Rest der Engine benutzt.
- `BackendNullWebUI` durchläuft den ganzen Zyklus ohne Web-Engine und ohne GL,
  für Headless-Tests und CI.
- `BackendCefWebUI` ist das echte Backend auf Basis von CEF 154 (Chromium): ein
  Offscreen-Fenster (OSR) pro Ansicht, BGRA-Bitmap zur Textur über
  `updateTexture2D`, JS-Ausgabe über einen Marker in `console.log`, Tastatur
  über eine GLFW→VK-Zuordnung. Es liegt in einer eigenen C++20-Einheit
  (`BackendCef.cpp`, Pimpl ohne CEF-Header anderswo) und wird nur mit
  `-DFUNSHI_CEF=ON` kompiliert (erfordert `-DFUNSHI_WEBUI=ON`); CMake lädt die
  festgelegte Distribution ins Build-Verzeichnis herunter und kopiert die
  Laufzeit neben die Binärdatei. Ohne CEF fällt die Laufzeit auf das
  Null-Backend zurück.
- `EstadoInterfaces` hält pro lebender Oberfläche zwei JSON-Bäume: den
  **Zustand**, den die Engine der Seite übergibt, und die **Ausgabe**, die die
  Seite zurückgibt. Sie werden über Pfade im Stil von JSON Pointer bearbeitet.
  Es ist reine Logik (Pimpl + nlohmann), ohne GL und Backend, und Skripte
  bearbeiten sie über die Diensttabelle.
- `VistasWebUI` verwaltet die lebenden Ansichten einer Szene (eine pro aktiver
  Oberfläche): Es registriert sie, lädt neu, wenn sich der Pfad der `.html` oder
  die Datei auf der Festplatte ändert (`mtime`-Stempel, Muster
  `cambioElFuente` der Skripte), ändert die Größe, übergibt den ausstehenden
  Zustand, sammelt die Ausgabe ein, schreitet voran und verwirft die, die nicht
  mehr aktiv sind.
- `GameScene` sammelt die aktiven Oberflächen (`InterfacesJuego`), synchronisiert
  `VistasWebUI` mit der Größe des Spielbereichs und seinem `EstadoInterfaces`
  und zeichnet jede Ansicht mit ihrer Textur über die *Draw List* von ImGui,
  unter Beachtung der Reihenfolge nach `z`. Im Editor zeichnet es außerdem das
  andockbare Fenster `Oberflächenansicht` mit der Ansicht der ausgewählten
  Oberfläche (Vorschau + lokale Eingabe mit Fokus beim Darüberfahren).

---

## 5. Externe Abhängigkeiten

| Abhängigkeit | Verwendung | Einbindung |
|---|---|---|
| GLFW | Fenster, OpenGL-Kontext und Eingabeereignisse | `find_package(glfw3)` |
| OpenGL 3.3 core | Rendering (Shader, VBO/VAO, FBO) über `GLFuncs` | `find_package(OpenGL)` (ohne GLU) |
| Bullet Physics | Physik und Kollisionen (btDiscreteDynamicsWorld) | `find_package(Bullet)` mit Rückfall auf die klassischen Targets. Wird **ohne RTTI** gebaut (vcpkg installiert `bullet3` mit `USE_MSVC_DISABLE_RTTI=ON`), daher werden Shapes über ihren „Shape Type“ (`TiposShapeBullet`) erkannt und nie mit `dynamic_cast`. |
| Assimp | Laden von 3D-Modellen (optional über `USE_ASSIMP`) | `find_package(assimp)` |
| GLM | Mathematik für Transform und Kameras (`GLM_ENABLE_EXPERIMENTAL`) | Verwendet `External/glm`, falls vorhanden; sonst das `find_package(glm)` des Systems |
| nlohmann/json | `EditorConfig` (Persistenz der Konfiguration) | Mitgeliefert in `External/nlohmann` |
| Dear ImGui | Oberfläche des Editors | Eingebunden in `src/ImGui/` |
| ImGuizmo | Transformations-Gizmos | Eingebunden in `FunshiEngineGL/ImGuizmo/` |
| ncurses / X11 | Linken unter Linux | `find_package(Curses)` + X11/Xrandr/Xi |

Unter Windows werden außerdem `opengl32` und `dbghelp` (Stacktraces von
`RuntimeException`) gelinkt. `glu32` wird nicht mehr gelinkt: Ohne Immediate
Mode wird kein `glu*` mehr verwendet.

---

## 6. Organisation des Codes

Die allgemeine Konvention ist ein `.h`/`.cpp`-Paar pro Klasse. Die Ausnahmen sind:

- Generische Datenstrukturen, die für die Template-Instanziierung Header-only sein müssen.
- Kleine Komponenten und einige GUI-Schnittstellen, wegen der aktuellen Kopplung teilweise inline.
- Header von Drittanbietern, die ihre ursprüngliche Organisation behalten.

### 6.1 Unterordner pro Modul

Module mit vielen Dateien sind nach Verantwortung in Unterordnern gruppiert
(keine Ordnerebene versammelt mehr als etwa zehn lose Dateien):

| Modul | Unterordner |
|--------|-------------|
| `Objetos/Componentes/` | `Nucleo/` (Component, ComponentFactory, CatalogoComponentes), `Escena/` (Transform, CameraComponent, Light, Grid), `Render/` (Model, Material(es), Resolver, Color, Skybox, SpriteRenderer), `Audio/`, `Interfaz/` (InterfaceComponent, CanvasUI), `Juego2D/` (Tilemap, Animador2D), `Efectos/` (EmisorParticulas, EfectoPantalla), `Scripting/` (Script), `Colliders/`, `RigidBody/`, `Sombras/` |
| `Rendering/` | `Lineas/`, `Mallas/` (MeshGPU, MeshRenderer, DibujoModelo), `Cielo/`, `Render2D/` (Sprite, Tilemap, Partikel, UI), `Escena/` (SceneRenderer, RenderTarget, ProyeccionCamara, DescarteObjetos), `Texturas/`, `Sombras/`, `Shaders/`, `Backend/`, `Preview/`, `Efectos/` (EfectosPantalla, PasadaEfectos, ResolucionEfectos, ReflexionUniforms, VistaPreviaEfecto, PlantillaEfecto), `Estadisticas/` (EstadisticasCuadro) |
| `Comandos/` | `Objetos/`, `Componentes/`, `Transform/` (`IComando.h` und `GestorComandos.h` in der Wurzel) |
| `Scenes/` | `Serializacion/`, `Editor/` (EditorController, GizmoController), `Registro/` (SceneRegistry), `Juego/` (InterfacesJuego, CameraFrameSafety, Canvas3D, PlanoCanvas); `GameScene` in der Wurzel |
| `Assets/` | `Mallas/`, `Imagenes/`, `Tiles/` (`AssetPath.h` und `AssetException.h` in der Wurzel) |
| `Mods/` | `Formato/` (ZIP, Manifest, Version), `Carga/`, `Api/` |
| `FileManager/` | `Portapapeles/`, `Drop/`, `Procesos/` |
| `Particulas/` | `Perfil/` (Lesen/Schreiben des Profils) |

### 6.2 Nach Größe aufgeteilte Dateien

Keine eigene Datei der Engine überschreitet 450 Zeilen (die von Drittanbietern
—ImGui, miniaudio, stb, json, miniz, ImGuiColorTextEdit— bleiben, wie sie
sind). Die Ausnahme ist `Localizacion/Textos.inc`: Es ist eine Datendatei mit
allen Texten und wächst mit jeder Sprache, daher wird sie nicht aufgeteilt.
Eine große Klasse wird auf mehrere Einheiten mit demselben Präfix und je einer
Verantwortung verteilt, zum Beispiel `GameScene.cpp`, `GameSceneSimulacion.cpp`,
`GameSceneCamaras.cpp`, `GameSceneGUI.cpp`, `GameSceneUpdate.cpp`,
`GameSceneScripts.cpp` und `GameSceneFrame.cpp`. Was sie teilen (Includes,
Konstanten, Hilfsfunktionen), liegt in einem internen Header
`<Name>Detalle.h`, den nur diese Einheiten einbinden:

- zustandslose Hilfsfunktionen behalten interne Bindung (eine Kopie pro
  Einheit);
- die mit eigenem Zustand (lokale `static`-Variablen) und die globalen
  Variablen der ursprünglichen Einheit haben eine einzige Definition und werden
  im internen Header `extern` deklariert;
- die Typen, die die Einheiten teilen, liegen im Namespace `<Name>Detalle`.

Der Editor startet in `main.cpp` (`EjecutarMotor`), das die Objekte erzeugt und
die Phasen aus `MainArranque.cpp`, `MainGUI.cpp` und `MainBucle.cpp` mit einem
`ContextoEditor` aufruft (siehe `MainDetalle.h`).

`CMakeLists.txt` findet die `.cpp`- und `.h`-Dateien unter `src/` automatisch
über `GLOB_RECURSE CONFIGURE_DEPENDS`. Neue Implementierungsdateien kommen in
den Build, ohne sie von Hand aufzulisten. Die Dateien von ImGui werden separat
aus `src/ImGui/` gesammelt und die von ImGuizmo aus `ImGuizmo/` (außerhalb von
`src/`).

Neben der ausführbaren Datei definiert das Projekt **einundfünfzig
Headless-Test-Targets**, die in CTest registriert sind (`scripts-java-tests`
wird nur mit `-DFUNSHI_JAVA=ON` registriert; siebenundzwanzig davon existieren
nur mit `BUILD_ENGINE=ON` —`catalogo-componentes-tests`, `comandos-tests`,
`emisor-particulas-tests`, `escena-serializacion-tests`, `exportacion-tests`,
`iconos-componentes-tests`, `iluminacion-tests`, `inspeccion-escena-tests`,
`interface-component-tests`, `interfaces-juego-tests`,
`malla-regiones-tests`, `manifiesto-assets-tests`,
`materiales-regiones-tests`, `orquestador-estado-tests`, `prefab-tests`,
`preview-material-tests`, `primitivas3d-tests`, `scripts-java-tests`,
`serializacion-tests`, `shaders-tests`, `sombras-tests`, `tema-tests`, `widgets-tests`, `rotacion-euler-tests`,
`tilemap-tests`, `canvas-tests` und `webui-runtime-tests`—; die übrigen
vierundzwanzig bauen auch mit `BUILD_ENGINE=OFF`):

- `filemanager-tests` (190 unter Linux; 181 unter Windows mit MinGW, 183 mit
  MSVC): prüft `GestorDeArchivos`/`FileManager`/`FileSystemWatcher` an einem
  temporären Projekt, ohne Fenster oder Grafikstapel; enthält das Ziehen mit
  expliziter Invalidierung des Raster-Caches in Quell- und Zielordner, das
  Umbenennen per Rechtsklick in den Browseransichten und das Anlegen von
  Ordnern (`CrearCarpeta`, von Baum und Raster gemeinsam genutzt: prüft den
  Namen, warnt bei einem doppelten Namen, ohne den Modal zu schließen, und
  erhöht den Zähler nur einmal). Außerdem die reine Logik von
  `SelectorArchivoCubemap` (Erweiterungsfilter der Cubemap und Warnung bei
  fehlenden Flächen oder unterschiedlichen Auflösungen), die, weil sie
  außerhalb des Zeichnens des Modals liegt, hier ohne ImGui-Kontext geprüft
  wird.
- `importar-proyecto-tests` (24): „Projekt importieren“ aus „Projekt
  konfigurieren“. Erkennt das Projekt an seinem Ordner oder seiner `.fnep`
  (auch einen von Hand umbenannten Ordner), lehnt ab, was kein Projekt ist,
  nicht existiert oder schon in `Proyects/` liegt; die Kopie hinterlässt eine
  einzige `.fnep` mit dem richtigen Namen, berührt die Quelle nicht und lässt
  keinen temporären Ordner zurück; bei einem anderen Namen wird `src<Name>`
  umbenannt; ein doppelter oder ungültiger Name importiert nichts.
- `importar-archivos-tests` (45): der Import von Dateien von außerhalb des
  Projekts (aus dem Dateimanager des Systems gezogen oder mit Strg+V
  eingefügt): Die Kopie überschreibt nichts und erzeugt einen eindeutigen Namen
  (`a.txt` → `a (1).txt`), Ordner werden rekursiv kopiert, eine nicht
  vorhandene Quelle gibt einen Fehler, ohne den Rest abzubrechen, und die Parser
  der Zwischenablage werden als reine Funktionen getestet (das `text/uri-list`
  von Linux mit Pfaden mit Leerzeichen und Nicht-ASCII-Zeichen und der
  `DROPFILES`-Block von Windows in ANSI und UTF-16, mit Umwandlung nach UTF-8).
- `proceso-tests` (30): der Prozess-Runner ohne Shell `Proceso`: Byte-für-Byte-
  Roundtrip von argv (die Binärdatei startet sich selbst, in einen Ordner mit
  Leerzeichen kopiert, mit feindseligen Argumenten neu), Exit-Codes, Kürzen des
  Logs, der Modus „anhängen“ (mehrere Stufen schreiben in dieselbe Datei, ohne
  sich zu überschreiben), `cwd`, zusätzliche Umgebung, die `citar()`-Tabelle
  und unter Windows das rohe `cmd.exe`-Rezept für das Einsammeln der
  vcvars-Umgebung.
- `configuracion-tests` (174): JSON-Roundtrip von `EditorConfig` (allgemein und
  pro Projekt, mit `ConfigPersistence`/`ProjectPaths`), tolerantes Laden bei
  fehlenden/beschädigten/unvollständigen Dateien, Vorrang der modernen Schlüssel
  vor dem veralteten `menu/*`, `restablecer`, atomares Schreiben und
  verzögertes Speichern, die Regel für das Startprojekt
  `ProyectoInicial::resolver`, die Himmelsfarben (sie bleiben so, wie sie
  gespeichert wurden —ein heller Himmel eingeschlossen—, und nur Komponenten
  außerhalb von `[0, 1]` werden begrenzt), der Präfixvergleich `rutaBajo` (unter
  Windows sind `/` und `\` gleichwertig und die Groß-/Kleinschreibung wird
  ignoriert; unter Linux wird sie beachtet) und die Wahl der Datenwurzel
  (`ProjectPathsDetalle::elegirRaizDeDatos`: neben der ausführbaren Datei, wenn
  dort geschrieben werden kann; sonst der Datenordner des Benutzers, wobei
  migriert wird, was schon neben der ausführbaren Datei lag).
- `eventbus-tests` (17): Abonnieren/Veröffentlichen/Abmelden des typisierten
  GUI-Kanals.
- `menu-tests` (91): reine Menülogik (Übersetzung, Änderungsbeobachter —ohne
  Benachrichtigung beim erneuten Anwenden eines identischen
  Erscheinungsbilds— und Zurücksetzen) und `Localizacion` (nummerierte
  Sprachen, Position `numeroIdioma * N + texto`, Rückfall auf Sprache 0,
  Migration alter Sprachnamen).
- `assetmanager-tests` (95): Flyweight-Cache für Meshes (Pfade `AssetPath`,
  wobei die Präfixe UNC und `\\?` beim Normalisieren erhalten bleiben) und
  Geometrie von `Mesh` mit `computeBounds`, `computeNormals` —einschließlich des
  Modus `soloFaltantes` für Assets, die Teil-Meshes mit und ohne Normalen
  mischen— und `computeTangents`; gemeinsame Registry mit einem künstlichen
  Loader.
- `texturemanager-tests` (15): Flyweight-Cache für CPU-Bilder (ohne den
  Grafikstapel zu berühren).
- `estructuras-tests` (91): `ListaDE`, `ArbolEnlazado`, `PriorityListaDE`,
  `MinHeap`/`MaxHeap`, `ListMergeSort` und `ArbolBinarioEnlazado`; dazu der
  Vertrag von `Throwable` (die Nachricht kommt unverändert bei dem an, der die
  Ausnahme als `std::exception` fängt).
- `rendering-tests` (199): Geometrie der Linien der modernen Pipeline
  (`LineBuilder`): Erweiterung jedes Segments zu dem Quad, das der Shader
  verbreitert, Farbe pro Endpunkt (Ausblenden des Rasters), Polylinien, Kanten
  mit Indizes außerhalb des Bereichs und eine Box mit 12 Kanten; dazu die
  Achsführung (`GuiaEje`): Ursprung und Richtung im Weltraum, lokale Richtung,
  mit dem Objekt gedreht, Normalisierung gegenüber der Skalierung, Farben pro
  Achse, die effektive Farbe, die die Achse von einem gleichfarbigen Raster
  abhebt, ohne die Konvention (X rot, Y grün, Z blau) oder ihre Deckkraft zu
  verlieren, Beschneiden der Geraden bis zum Horizont mit dem 3D-Abstand zur
  Kamera, Ausblenden pro Vertex und die defensiven Ablehnungen (ungültige Achse,
  NaN/Inf, entartete Achse, entarteter Horizont, Gerade außerhalb des
  Horizonts); dazu das Ausblenden des Bodens (`Difuminado`): der Beginn, in
  konstantem Verhältnis aus dem gewählten Radius abgeleitet, der begrenzte
  Radius (endlich, riesig, negativ und null) und die Form der Kurve, die nicht
  vom Radius abhängt; dazu die effektiven Farben des Verlaufshimmels (`Cielo`):
  beide Enden mit aufgelöstem S/W und Design; und die Identität der
  Skybox-Cubemap (`CacheCubemap`): Der Schlüssel, der entscheidet, wann sie
  erneut auf die GPU geladen wird, ändert sich nur, wenn sich ein Pfad oder sein
  Änderungsdatum ändert; und welche Hilfen die Szenenansicht mit Schattiert |
  Drahtgitter und Raster | Gizmos zeichnet (`OpcionesVistaEscena`), im Spiel
  keine. Nur CPU, ohne OpenGL.
- `scripts-tests` (173): Reflexion von `SerializeField` (Skalare, Arrays,
  verschachtelte Gruppen und Referenzen auf Komponenten über
  `REFLECT_COMPONENTE`, mit ihrer Auflösung über den Namen des Besitzerobjekts)
  und ihr binärer Roundtrip; der Flag-Vertrag, mit dem `BackendCpp` Skripte
  kompiliert (CRT, `/EHsc`, Compilerfamilie, ARGV ohne Shell oder Umleitung
  gebaut); die Auflösung des Header-Ordners des Skripts (`RutaCabecerasScript`:
  absoluter Pfad des Checkouts oder relativer Name `include`, in der
  installierten Anwendung gegen den Ordner der ausführbaren Datei aufgelöst);
  das Auffinden des MSVC-Toolsets auf der Maschine des Benutzers
  (`vcvars64EnRaices`, mit den Wurzeln als Parameter, damit es mit einem
  falschen Baum getestet werden kann: zwei Ebenen, wo die Build Tools liegen,
  und die erste Wurzel nach Präferenz) und die Entscheidung, welcher Compiler
  aufgerufen wird (`elegirCompilador`: Umgebungsüberschreibung, eingebauter
  Wert nur, wenn er auf der Festplatte existiert, `cl` aus dem PATH, wenn ein
  Toolset vorhanden ist, oder `g++`); das Einsammeln der vcvars-Umgebung (rohes
  `cmd`-Rezept, UTF-16-Parser, Multi-SZ-Block); der Vertrag der
  Toolchain-Prüfung (Nullgerät `NUL`/`/dev/null`, vom Runner geöffnet, ohne
  `std::system`); das Paaren von `libjvm` und `javac` aus derselben JDK-Wurzel
  (`ResolucionJdk`, mit seinen Umgebungsüberschreibungen und der Ableitung der
  Wurzel aus dem Bibliothekspfad in den Layouts von POSIX und Windows, dass der
  an den Prozess übergebene Compiler ausführbar ist und dass die von CMake
  eingebaute Bibliothek —der Pfad der Datei, keine Wurzel— nur als letztes
  Mittel verwendet wird, wenn diese Datei auf der Maschine existiert) und die
  Übereinstimmung mit der JDK-Anforderung des Installers (der `jvm.dll` **und**
  `javac.exe` verlangt).
- `scripts-runtime-tests`: kompiliert eine echte `.cpp` mit `BackendCpp`, lädt
  sie mit `dlopen`/`LoadLibrary` und führt den Zyklus + Hot Reload aus, prüft,
  dass eine zweite Komponente auf **derselben** Quelle das bereits aktuelle
  Artefakt wiederverwendet, statt es erneut zu linken, und dass das Backend
  ohne die Header der Engine mit einer eigenen Meldung warnt (SKIP 77 nur, wenn
  die Prüfung des Build-Compilers fehlschlägt; bei MSVC holt `BackendCpp` die
  Toolset-Umgebung aus `vcvars64.bat`).
- `scripts-java-tests`: End-to-End-Test des Java-Backends (JNI); nur mit `FUNSHI_JAVA=ON`.
- `model-serialization-tests` (16): binäre Serialisierung der Komponente `Model`
  (Pfad mit Längenpräfix; Regression des Core Dumps beim Laden von Szenen mit
  langen Pfaden).
- `audio-tests` (25): `AudioEngine` mit `NullAudioBackend` (Vertrag der
  Befehlswarteschlange: Wiedergabe per Pfad, Handles, Einreihen, Stoppen,
  Lautstärke) und die Musikwarteschlange mit einem falschen Backend (die
  Titelliste per Pfad, ihre Wiedergabe, der Bus, Stille, Stoppen und der Tick
  der Szene).
- `interface-component-tests` (16): binäre Serialisierung von
  `InterfaceComponent` (Pfad der `.html` + Platzierung): Roundtrip des neuen
  Formats und Lesen des alten Formats (nur der Name), ohne zu viele Bytes zu
  verbrauchen, was den Rest des Objekts verschieben würde.
- `interfaz-ui-tests` (113): die native Spieloberfläche (reine CPU, läuft auch im
  Build ohne Engine): Platzierung der Widgets mit den neun Ankern und ihrem
  Versatz, Neuberechnung des Layouts bei geänderter Bildschirmgröße, Suche nach
  Bezeichner, Ändern von Text und Sichtbarkeit, Treffertest der Maus auf einem
  Widget und die Druckflanke (ein Klick wird nur in dem Frame markiert, in dem
  er geschieht), Stapelung (das obere Widget bekommt die Maus) und das
  unsichtbare Widget (es wird weder gezeichnet noch bekommt es die Maus).
  Außerdem die Bearbeitung mit der Maus: Einpassen des Bildschirms in die
  Ansicht, Verschieben, Größenänderung an jeder Kante bei fester Gegenkante
  und Verschieben des Pivots, ohne das Rechteck zu bewegen.
- `canvas-tests` (99): der aus der Hierarchie gebaute Canvas: Es werden nur
  aktive Canvas gesammelt, die nicht unter einem anderen hängen; die
  Zeichenreihenfolge, die Rechtecke und die Skalierung auf eine andere
  Auflösung, die Schaltfläche mit Bild und Text, dass Panels und Bilder die Maus
  blockieren und Texte nicht, und dass Elemente nur in einem Canvas
  hinzugefügt werden.
  Außerdem die aufgelösten Elemente mit dem Rechteck ihres Elternteils, der
  äußerste Canvas eines Objekts und ob es in einem Canvas im Bildschirmmodus
  liegt.
  Außerdem die Ebene der Modi Kamera und Welt, der Strahlschnitt, die
  Reihenfolge der Treffer und die Verdeckung durch einen `CubeCollider`.
- `atlas-tests` (26): der SDF-Atlas von `AtlasFuente`: Glyphen für ASCII,
  Latin-1 und €, der Ersatz durch `?`, die Breite eines Texts, das Lesen von
  UTF-8, der Zeilenumbruch und die Geometrie eines Panels und eines Texts auf
  der Ebene.
- `barra-progreso-tests` (8): `BarraProgresoTexto` (Format der Leiste im Fenster
  „Status“, begrenzt bei `hecha > total` und `total == 0`).
- `webui-runtime-tests` (57): `WebUIRuntime`, `VistasWebUI` und
  `EstadoInterfaces` auf dem Null-Backend: Backend-Auswahl mit Rückfall auf das
  Null-Backend bei unbekanntem Namen, Lebenszyklus einer Ansicht ohne Web-Engine
  (`cargar`→`actualizar`→`render`→`descargar`), der Ansichtsmanager einer Szene
  (Registrieren, Neuladen bei geändertem Pfad der `.html` oder geänderter Datei
  auf der Festplatte per `mtime`, Größenänderung und Verwerfen nicht mehr
  aktiver Ansichten), der Zustand pro Oberfläche über JSON-Pointer-Pfade und der
  Austausch des ausstehenden/vergessenen Zustands im Ansichtszyklus.
- `shaders-tests` (35): der `#include`-Präprozessor des eingebetteten GLSL (das
  Include wird an Ort und Stelle eingefügt; verschachtelte Includes, ein
  fehlendes Include, ein Zyklus und die Verschachtelungsgrenze geben einen
  sauberen Fehler) und der Shader-Manager (ein Programm pro Name, einmal
  kompiliert und zwischen den Anfragenden geteilt).
- `sombras-tests` (91): die Lichtmatrix (Ansicht vom Licht und orthografische
  Projektion, mit den entarteten Fällen: Licht ohne Richtung, ungültiger Radius
  oder ungültige Reichweite), das an das Texelraster ausgerichtete gerichtete
  Licht, der Spot in Perspektive, die 6 Cubemap-Flächen nach der Konvention von
  OpenGL, die Komponente `Sombras` mit ihren Einstellungen und die Auswahl der
  Schattenwerfer (das Kartenlimit und die Reihenfolge der Auswahl).
- `musica-tests` (84): der Musikplayer mit einem falschen Backend: die
  geordnete Titelliste (per Pfad), die Wiedergabe, die Überblendung (der
  ausgehende Titel wird leiser, während der eingehende lauter wird), der
  automatische Wechsel zum nächsten Titel, wenn der aktuelle endet oder nur
  noch die Überblendung übrig ist, das Ende der Liste (mit oder ohne
  Wiederholung), das Stoppen mit und ohne Ausblenden und die Lautstärke des
  Busses.
- `iluminacion-tests` (17): das Einsammeln der Lichter der Szene (die
  Reihenfolge des Durchlaufs, die Daten aus dem `Transform` jedes Objekts und
  das Slot-Limit) und die Parallelität zwischen der Lichterliste und der
  Besitzerliste: Der Schattendurchgang verwendet den Index des Lichts, um zu
  wissen, zu welchem Licht jede Karte gehört, daher dürfen die beiden Listen
  nicht auseinanderlaufen.
- `tema-tests` (39): `TemaEditor` (Anwenden des Profils `Apariencia`): Der
  Akzent erreicht alle ImGui-Rollen, und der S/W-Modus macht die Palette
  einfarbig; die Oberflächenskalierung summiert sich beim erneuten Anwenden
  nicht auf und bleibt begrenzt.
- `widgets-tests` (59): Steuerelemente des Inspektors (`GUI/Widgets`): Die Box
  lässt ihre Kopfzeile als letztes Element zurück, beachtet ihren Anfangszustand,
  verkleinert den rechten Rand des Inhalts und hinterlässt keine geteilte
  Zeichenliste; die Beschriftung nimmt 38 % ein, und Vektoren enden bündig am
  Rand.
  Außerdem prüft er die segmentierten Gruppen (`anchoGrupo` misst, was gezeichnet
  wird, ohne Klick ändert sich nichts), die Box `hastaAbajo`, die ohne
  Bildlaufleiste bis unten reicht, und die Logik der Panels: Suche ohne
  Groß-/Kleinschreibung, Objektsymbol, Pfadleiste von Inhalt und Gruppierung der
  Konsole.
- `rotacion-euler-tests` (30): Umrechnung der `Transform`-Rotation (Winkel +
  Achse) in Euler-Grad und zurück, mit Vergleich der Matrizen, die die Engine
  aufbaut.
- `idiomas-tests` (25): die sechs Sprachen von `Textos.inc` in Reihenfolge und
  mit ihrem eigenen Namen, kein unübersetzter Text, dieselben `%` wie Sprache 0
  und eine Glyphe in Noto Sans / Noto Sans JP für jedes Zeichen jedes Texts.
- `comandos-tests` (77): Undo/Redo des Editors (7 Befehle, mehrstufige
  Redo-Kette, Limit von 50 Einträgen und Beschreibung des angewandten Befehls).
- `manifiesto-assets-tests` (37): Manifest `SceneAssets.json` (JSON-Roundtrip
  von Mesh, Texturen, Skript und den sechs Cubemap-Flächen, Toleranz gegenüber
  beschädigten Manifesten und Vorrang vor der `.db`).
- `mods-tests` (243): das Mod-System `.fmod`: Parsen und Validieren von
  `ManifiestoMod.json` (Pflichtfelder, `esquemaVersion`, `id` im Format
  `Autor.Name`, nativer `tipo`), Semver und Bereiche (`versionMotor`,
  `versionMin`), Lesen des Manifests aus dem ZIP und Extraktion mit Ablehnung
  von `../`-/absoluten Pfaden (Schutz gegen Zip-Slip), und Erkennung in `Mods/`
  mit topologischer Reihenfolge, Zykluserkennung, Ablehnung doppelter `id`s,
  Prüfungen von Abhängigkeiten/Konflikten/Engine-Version, Bereich Engine vs.
  Projekt und Meldung an `RegistroDiagnosticos`. Die Test-`.fmod`-Dateien werden
  mit dem Schreiber von miniz erzeugt. Das native Laden wird mit echten
  Binärdateien geprüft: Die Targets `mods-test-plugin-a/b` (gemeinsam genutzte
  Bibliotheken, die `funshi_mod_api` exportieren) und
  `mods-test-plugin-sin-simbolo` werden als `.fmod` gepackt und tatsächlich
  geladen, was die Extraktion in den Cache, die Initialisierung, die
  umgekehrte Entladereihenfolge und die Ablehnungen abdeckt (kein
  Einstiegspunkt, keine Binärdatei im Paket, kein exportiertes Symbol). Die
  Panel-Registry und die Diensttabelle werden separat abgedeckt: Registrieren von
  Panels (mit einem pro Mod und Panel eindeutigen Fensterschlüssel), Zuordnung
  zum laufenden Mod, Offen/Geschlossen-Zustand pro Fenster, Entfernen der Panels
  beim Entladen des Mods, `version` an festem Offset und Weiterleiten der
  Szenendatenabfragen an die injizierte Quelle.
- `orquestador-estado-tests`: Übergänge Debug/Spiel, Pause, verbrauchbare
  Reset-Anforderung, Ende/Escape pro Zustand, Editortasten und Kürzel gegenüber
  ImGui.
- `escena-serializacion-tests` (358): vollständiger Szenen-Roundtrip (speichern →
  neu laden → Name, ID und Hierarchie behalten), Schutz des Szenenindex
  (beschädigte Zeilen mit Warnung übersprungen, Selbstheilung von Kindern mit ID
  0), gewarntes Öffnen nicht vorhandener `Binario`-Dateien ohne zerstörerisches
  `std::remove()`, Umschreiben von Referenzen beim Verschieben/Umbenennen
  (Skript, Mesh und Textur unter dem verschobenen Präfix, die übrigen
  unberührt), Heilen defekter Referenzen beim Laden (ein einziger Treffer des
  Namens unter der Wurzel → repariert; mehrere oder keiner → rät nicht und
  warnt), Auflösen der Komponente `Model` mit der Weltmatrix des Objekts und
  Trennen des strukturellen Ereignisses (`ComponentStructureChanged`) vom
  Eigenschaftsereignis im Szenenbus: Das Bearbeiten eines Felds baut die Panels
  des Inspektors nicht neu auf, und das Hinzufügen einer Komponente erstellt nur
  die fehlende. Abgedeckt ist auch das Umhängen: Es bewahrt die Weltpose, indem
  es die lokale als `inverse(eltern) × welt` neu schreibt (Nachkommen springen
  nicht), aktualisiert den Physikkörper des Objekts und lässt die lokale Pose
  auf der Festplatte konsistent. Außerdem wird die Diensttabelle der Skripte
  geprüft: Musik wird per Pfad abgespielt (mit und ohne angeschlossene
  Audio-Engine), und Buslautstärke und Erkennung werden angewandt.
- `diagnostic-registry-tests` (32): `RegistroDiagnosticos`: Registrieren von
  Diagnoseereignissen (Stufe, Modul, UTC-Zeitstempel), JSONL-Verlauf mit
  Aufbewahrung und begrenztem Lesen, Deduplizierung nach Schlüssel, der Dump von
  `RuntimeException` und das Log pro Projekt (ein Dateiwechsel lädt nur dieses
  Log neu).
- `catalogo-componentes-tests` (52): die einzige Tabelle, die pro Komponente
  ihre Dimension (2D/3D), Voraussetzungen, Ersteller und Panel festlegt:
  vollständige Deskriptoren ohne doppelte Namen, `ComponentFactory`, die aus dem
  Katalog erstellt (mit Toleranz für das MSVC-Präfix und den abwärtskompatiblen
  Alias), unbekannte Typen und nicht erfüllte Voraussetzungen, die nullptr
  zurückgeben, sowie der Dimensionsfilter und die Untermenüs.
- `tilemap-tests` (57): JSON-Tileset im Stil von Tiled (Parsen, Rastergeometrie,
  Fest-Flag pro Tile), Ebenen und Malen pro Zelle, Backen des Meshes (ein Mesh
  pro Tilemap, ein Quad pro Tile), binärer Roundtrip und die zusammengesetzte
  Shape von `TilemapCollider`.
- `interfaces-juego-tests` (9): das Einsammeln der Spieloberflächen (HUD):
  `InterfacesJuego::recolectarDeEscena` über die Objektliste der Szene (null
  oder leere Liste ohne Ergebnis, Objekte ohne `InterfaceComponent` tragen
  nichts bei, eine Szene mit mehreren Oberflächen gibt ALLE nach z sortiert
  zurück, und Oberflächen ohne Pfad oder inaktive werden übersprungen, ohne den
  Durchlauf abzubrechen).
- `prefab-tests` (103): das Prefab-System: Roundtrip speichern → instanziieren
  mit Erhalt von Name, Tag, Hierarchie, Komponenten und `Transform`, dazu der
  Cache von `PrefabLibrary`, die Prüfung beschädigter Dateien und das
  Aktualisieren als reiner Lese-Scan (ohne Ordner `Prefabs/` wird nichts
  angelegt); die Skript-API `listarPrefabs` mit stabilem Speicher (gültig bis
  zum nächsten Aufruf).
- `particulas-perfil-tests` (38): der Schreiber für Effektprofile
  (`EscritorPerfil`) und der vollständige Zyklus bis zum Emitter: Roundtrip
  Datei↔Speicher Feld für Feld, Ablehnung derselben Invarianten, die das Laden
  erzwingt, Laden über `setRutaPerfil` (der Drag-&-Drop-Weg des Inspektors) und
  Erhalt des Profilpfads in der binären Serialisierung.
- `terminal-emulator-tests` (24): das VT-Raster von `TerminalEmulator`: CR/LF,
  Positionierung und Abfrage des Cursors (`H`/`DSR`), SGR-Sequenzen (Farbe,
  fett, Hintergrund) und Löschen; CSI 1K mit dem Cursor im ausstehenden
  Umbruch, ein gerade auf die Standardmaße verkleinertes Raster und der
  alternative Bildschirm mit Größenänderung (wiederhergestellter Cursor
  begrenzt).
- `terminal-session-tests` (14): echte E/A des Pseudoterminals (`forkpty` unter
  POSIX, ConPTY unter Windows): deterministische Ablehnungen, Start, Echo des
  Befehls und seine Ausgabe über das PTY sowie dass `detener()` weder hängt noch
  die beim Schließen ausgegebene Ausgabe verliert (SKIP 77, wenn ConPTY nicht
  verfügbar ist).

Die **fünfundzwanzig** Targets, die nur mit `BUILD_ENGINE=ON` existieren, sind
die, die `funshi_engine` linken (`comandos-tests`,
`escena-serializacion-tests`, `serializacion-tests`,
`catalogo-componentes-tests`, `tilemap-tests`, `interfaces-juego-tests`,
`prefab-tests`, `iluminacion-tests`, `exportacion-tests`,
`iconos-componentes-tests`, `malla-regiones-tests`,
`materiales-regiones-tests`, `preview-material-tests`, `primitivas3d-tests`,
`emisor-particulas-tests`, `inspeccion-escena-tests` und `canvas-tests`),
die, die glm brauchen (`interface-component-tests`, `webui-runtime-tests`,
`shaders-tests` und `sombras-tests`), die, die die Quellen von ImGui kompilieren
(`tema-tests`), die, die nur den Diagnosekern verwenden
(`manifiesto-assets-tests` und `orquestador-estado-tests`), und das
Java-Backend (`scripts-java-tests`). Der Rest kompiliert seine Quellen direkt
(darunter `barra-progreso-tests`) und läuft auch mit `BUILD_ENGINE=OFF`: Mit
der Engine laufen 47 Suiten (49 registriert, zwei deaktiviert), ohne sie 23 (24
registriert, eine deaktiviert).

Die Option `BUILD_ENGINE=OFF` baut nur die Tests (nützlich in der CI und auf
Plattformen ohne die Grafikbibliotheken), und `ENABLE_ASAN` (in Debug
standardmäßig ON) aktiviert ASan+UBSan unter GCC/Clang.

---

## 7. Hauptdatenfluss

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

## 8. Angewandte Muster und aktuelle Grenzen

| Muster | Aktuelle Anwendung | Architektonische Wirkung |
|---|---|---|
| RAII / expliziter Besitz | `unique_ptr` in `GameScene`, `SceneRegistry`, `GUIManager`, `FileManager`; Bullet-Collider und -Körper werden von `Collider`/`RigidBody` verwaltet | Klare Besitzer und automatische Freigabe. |
| Composite | N-ärer Baum von `GameObject` in `ArbolEnlazado` | Bildet die Eltern-Kind-Hierarchie und verschachtelte Transformationen ab. |
| Registry / Repository | `SceneRegistry` | Bündelt Suche, Besitz und Szenenoperationen. |
| Controller | `EditorController` | Die GUI koordiniert Änderungen nicht direkt; die Physik wird hier registriert. |
| Factory | `ComponentFactory`, `GameObjectFactory` | Verringert konkrete `new`-Aufrufe in GUI und Serialisierung. |
| Facade | `PhysicsEngine` (PIMPL) und `FileManager` | Verbergen Bullet und das Dateisystem hinter Domänenoperationen. |
| Adapter | `BulletPhysicsAdapter` | Erlaubt, das Physik-Backend zu ersetzen, ohne `PhysicsEngine` zu ändern. |
| Strategy | `IPhysicsBackend` | Per Konstruktor injizierter Backend-Vertrag (mit nullptr lässt sich die Fassade ohne Welt aufbauen). |
| MVP | Paket `MenusGUI` (`MenuModel`/`MenuView`/`StartMenuPresenter`) | Testbare Menülogik, unabhängig von ImGui/GLFW. |
| Observer | `EventBus` (Token-basiert) | Entkoppelt Szenen- und Auswahlbenachrichtigungen zwischen Subsystemen. |
| State | `ApplicationStateMachine` | Macht die Hauptmodi der Anwendung explizit. |
| Flyweight / Cache | `AssetManager` (Meshes) und `TextureManager` (Bilder) | Per Pfad (`AssetPath`) geteilte CPU-Ressourcen mit injizierbarem Loader und Freigabe über Referenzzählung. |
| Service (Injektion) | `GestorShaders` (Besitzer der Programme) und `TextureManager` | Die Renderer erhalten die Ressourcen per Setter, statt sie selbst zu suchen: ein Programm pro Name, einmal kompiliert und geteilt, und das Render-Backend wird injiziert, statt über eine globale Variable gefunden zu werden. |

Das Render-Backend (`IRenderBackend`) kommt **injiziert** über den Weg von
`main` zur Szene: `main` übergibt es an `GameScene`, diese an `SceneRenderer`
und von dort an die Renderer und die GPU-Ressourcen (`MeshGPU`, `TextureGL`,
`LineBatch` und `RenderTarget`, die es beim Erzeugen erhalten). So hängen diese
Ressourcen nicht von einer globalen Variable ab und lassen sich mit einem
falschen Backend testen. Das globale `activeBackend()` bleibt nur an den
Stellen, die noch nicht umgestellt sind (das Fenster, der Start, die
GUI-Symbole, das Web-Backend und das Zeichnen des Collider-Drahtgitters).

Noch nicht implementiert:
- `Visitor` für erweiterbare Inspektoren (heute werden die Inspektor-Panels per
  `dynamic_cast` auf jeden Komponententyp aufgebaut, und der deklarative
  Katalog `CatalogoComponentes` deckt den Rest ab).

### 8.1 Ermittlung der Datenwurzel

Alle Benutzerdaten (Projekte, Szenen, Konfigurationen, `imgui.ini`) hängen an
einer einzigen Wurzel, `FunshiEngine-DATA`, und die ganze Pfadhierarchie stammt
aus `ProjectPaths::directorioBase()`. Diese Funktion **ermittelt** die Wurzel,
statt sie zu berechnen:

1. Sie beginnt bei `<directorioEjecutable>/FunshiEngine-DATA`, dem
   historischen Ort.
2. Sie prüft, ob sie dort **schreiben** kann. Es genügt nicht, dass das
   Verzeichnis existiert und lesbar ist: Eine Testdatei wird geöffnet und
   geschlossen, denn in `C:\Program Files` ist der Ordner lesbar, und der Prozess
   kann darin trotzdem nichts anlegen (der Installer hat ihn mit den ACLs von
   `Program Files` erstellt; die ausführbare Datei hat kein
   Erhöhungsmanifest).
3. Kann sie es nicht, weicht sie auf den Datenordner des Benutzers aus:
   `%APPDATA%\FunshiEngineGL` unter Windows, `$XDG_DATA_HOME/FunshiEngineGL`
   oder `~/.local/share/FunshiEngineGL` unter Linux und macOS. Der
   Windows-Installer installiert pro Benutzer (`PrivilegesRequired=lowest`),
   daher ist bei einer normalen Installation Punkt 2 erfüllt, und der Ordner
   liegt in `%LOCALAPPDATA%\Programs\FunshiEngineGL`: Schritt 3 ist das
   Sicherheitsnetz für eine Kopie in `Program Files`, einen schreibgeschützten
   Ordner oder die als Administrator gestartete Engine.
4. Gibt es auch keinen nutzbaren Benutzerordner, behält sie den historischen
   Pfad: Ein bekannter Pfad, der sichtbar scheitert, ist besser, als die Engine
   ohne gültige Pfade zu lassen.

Die Entscheidung wird pro Prozess zwischengespeichert (es ist eine
Startentscheidung, keine pro Aufruf) und über
`ProjectPaths::datosEnRutaDeUsuario()`, `directorioBaseOriginal()` und
`migrarDatosDesdeRutaOriginal()` bereitgestellt. Letztere kopiert einmalig, was
im historischen Pfad liegen geblieben ist, und nur, wenn das Ziel leer ist.

Warum das wichtig ist: Ohne diesen Schritt schlugen Schreibvorgänge
**stillschweigend** fehl (niemand prüfte den Rückgabewert von `crearArchivo`
oder den anderen), sodass die Engine korrekt las, aber nichts speichern konnte.
Diese Abweichung zwischen Gelesenem und vermeintlich Geschriebenem brachte den
`SerializeField`-Baum der Skripte aus dem Takt und endete beim Öffnen des
Inspektors in einem `std::bad_variant_access`.

Asset-Pfade in der Szene werden **relativ** zur Asset-Wurzel des Projekts
gespeichert (`EditorConfig::relativizarRuta`) und beim Laden absolut gemacht,
sodass das Verschieben der Wurzel bestehende Szenen nicht ungültig macht.

---

## 9. Anmerkungen zur Architektur

- `SceneRegistry` legt den alleinigen Besitz über
  `std::vector<unique_ptr<GameObject>>` fest. GUI, Auswahl, Physik und lineare
  Ansichten halten nur nicht besitzende rohe Referenzen.
- `PhysicsEngine` ist eine PIMPL-Fassade mit dem injizierten Backend
  (`IPhysicsBackend`): Der Header legt Bullet nicht offen, und die Fassade kann
  ohne Welt existieren (nützlich für Tests und für den Editor ohne Simulation).
  Der Vertrag hat kein Standardverhalten: Das Backend deklariert die Kontakte,
  die es liefert, und die globale Schwerkraft, die es verwaltet, daher kompiliert
  ein unvollständiges nicht.
- `GameScene` ist weiterhin ein breiter Koordinator: Es mischt Frame-Zyklus,
  GUI, Physik, Gizmo und Simulationszustand. Das Rendering ist bereits in
  `SceneRenderer` ausgelagert (das auch die Vorschauen zeichnet); das Auslagern
  von `PhysicsSystem` und `ScriptSystem` würde den Rest entlasten.
- `ApplicationStateMachine` macht die Zustände explizit, und die Übergänge
  laufen über `OrquestadorEstadoGUI`, das entscheidet, welcher Modus aktiv ist
  (`main.cpp` spiegelt die Entscheidung nur in der Szene); die veralteten
  UI-Flags (`menuActivo`) liegen in `GameScene`.
- `EventBus` transportiert rohe `GameObject*`. Ein Verbraucher darf diese Zeiger
  nach dem Empfang von `ObjectDeleted` nicht behalten.
  `EditorController::deleteGameObject` veröffentlicht das Ereignis **vor** dem
  Zerstören des Objekts, damit die Beobachter ihre Referenzen rechtzeitig
  verwerfen (Behebung eines historischen Use-after-free).
- Das Bedienen des Gizmos pausiert `stepSimulation`, solange der Benutzer zieht,
  und die Physik läuft nur im Debug- oder Spielmodus; die Synchronisierung
  Collider↔Rigidbody↔Objekt verwendet die zusammengesetzte globale Matrix des
  Besitzers, sodass das Verschieben eines Colliders den Körper nicht aus dem
  Takt bringt.
- Die Benutzerpfade (`<directorioEjecutable>/FunshiEngine-DATA`) sind für
  Konfiguration und Layout in `EditorConfig` zentralisiert und die des Projekts
  in `ProjectPaths` (der einzigen Quelle der Wahrheit: `directorioSrc`,
  `directorioScripts` und der Rest); `PathUtils.h` teilt das Trennzeichen
  (`PATH_SEP`) und die einzige Regel für den Pfadvergleich
  (`rutaBajo`/`esSeparadorPath`): Unter Windows sind `/` und `\` gleichwertig,
  was das Umschreiben der Szenenreferenzen erlaubt, wenn der Browser Pfade mit
  `\` liefert und `ProjectPaths` seine eigenen mit `/` bildet.
- Die binäre Serialisierung ist nur **teilweise** versioniert: Mehrere
  Komponenten tragen eine Magic-Nummer und eine Version (`RigidBody` v1/v2/v3,
  `InterfaceComponent`, `Animador2D`, `Tilemap`, `Prefab`), und die Szene prüft
  den Index streng, aber es gibt keine globale Versionierung pro Komponententyp
  und keine formale Größenprüfung: Eine Änderung an der Attributstruktur einer
  unversionierten Komponente macht gespeicherte Szenen weiterhin ungültig.
- `SettingsObjectInterface` und einige Komponenten binden noch konkrete Details
  ein und bauen sie auf; der nächste Entkopplungsschritt ist, die Nutzung von
  `EditorController` und Komponenten-Deskriptoren zu vervollständigen.
- Der Renderer hat eine einzige Pipeline: `MeshRenderer` (VBO/VAO + Shader) für
  Meshes und den Linien-Batch (GPU + Shader für Breiten in Pixeln) für Raster,
  Marker und Collider-Gizmos. Es gibt weder Immediate Mode noch festen Zustand:
  Die Beleuchtung reist als Uniforms und die Transformationen als
  Matrix-Uniforms, daher ist der Kontext striktes OpenGL 3.3 Core.
- Das Core-Profil ist eine **harte Anforderung**, keine Vorliebe:
  `Ventana::initVentana` fordert es mit `GLFW_OPENGL_CORE_PROFILE` + Version 3.3
  + `GLFW_OPENGL_FORWARD_COMPAT` an, und wenn `glfwCreateWindow` fehlschlägt
  (Treiber ohne 3.3 Core) oder `GLFuncs::init()` eine Funktion fehlt, bricht es
  den Start mit einer Konsolenmeldung ab, statt bis zum Scheitern beim ersten
  Draw weiterzumachen (was wie ein schwarzer Bildschirm ohne Erklärung
  aussähe). Die eigentliche Anforderung ist GLSL 330, die die Shader vorgeben
  (`layout in/out`).

---

## 10. Schichten der Anwendung

```text
Aplicación:      main.cpp, MiAPP, ApplicationStateMachine, GUIManager, EditorConfig
Dominio:         GameScene, SceneRegistry, EditorController, GameObject, Component,
                 EventBus, FileManager, LightSystem
Infraestructura: BulletPhysicsAdapter, OpenGL/GLFW (Ventana), Assimp (Modelos3D),
                 Binario/SceneSerializer, Script (dlopen/LoadLibrary), FileSystemWatcher
Dependencias:    ImGui, ImGuizmo, nlohmann/json, GLM (integradas o vendoriadas)
```

Wichtige Beziehungen:

```text
GUI → EditorController → SceneRegistry
                       └─ PhysicsEngine → IPhysicsBackend → BulletPhysicsAdapter → Bullet
                       └─ EventBus → suscriptores (SceneSelectedInterface, etc.)
Vistas del explorador → FileManager → GestorDeArchivos / FileSystemWatcher
SceneSerializer → SceneRegistry / EditorController
GameScene → coordina todos los subsistemas del frame
```

---

## 11. Tests und CI

- `tests/FileManagerTests.cpp`: Aufbau und erneutes Auflösen des Dateibaums,
  Domänenoperationen (Datei und Ordner erstellen, umbenennen, kopieren,
  löschen, Suche) und `FileSystemWatcher` (Erkennen externer Änderungen:
  inotify unter Linux; anderswo Abfrage der mtime mit dem Startwert im
  Konstruktor und einem injizierbaren Intervall zum Testen).
- `tests/EditorConfigTests.cpp`: JSON-Roundtrip (allgemein, pro Projekt und
  veraltetes `menu/*`), Toleranz gegenüber fehlenden/beschädigten/
  unvollständigen Dateien, atomares Schreiben (ohne herumliegende temporäre
  Dateien) und verzögertes Speichern
  (`solicitarGuardadoGeneral`/`volcarGuardadoGeneral` mit `kIntervaloEscritura`).
- `tests/AssetManagerTests.cpp` und `tests/TextureManagerTests.cpp`:
  Flyweight-Caches mit einem künstlichen Loader; sie prüfen normalisierte Pfade,
  gemeinsame Nutzung und den Lebenszyklus der Ressourcen.
- `tests/EstructurasTests.cpp`: Suite der eigenen Strukturen. Sie deckt die
  Regression von `ListaDE::addFirst` ab, das Freigeben von Knoten in `remove`,
  das Löschen in `ArbolEnlazado` (Blatt, innerer Knoten und Wurzel),
  `PriorityListaDE`, die geordnete Entnahme aus `MinHeap`/`MaxHeap`, die
  Stabilität von `ListMergeSort` und den Binärbaum (addLeft/addRight, childsOf,
  Preorder RID, Löschen von Blatt und innerem Knoten).
- `tests/ModelSerializationTests.cpp`: binäre Serialisierung der Komponente
  `Model` (Pfad mit Längenpräfix). Deckt die Regression des Core Dumps beim
  Laden von Szenen ab: Sie prüft, dass ein Pfad, der länger als der Lesepuffer
  ist, den Stream nicht verschiebt, dazu Roundtrips mit kurzem/langem/leerem
  Pfad und abgeschnittene Dateien.
- `tests/SceneSerializationTests.cpp`: vollständiger Szenen-Roundtrip
  (speichern → neu laden → Name, ID und Hierarchie behalten), der Standardname
  neuer Objekte (`GameObjectFactory` + `NombreUnico.h`, der sich im Baum nicht
  wiederholen darf), das Speichern mit leerem Baum (leere Datei **mit Warnung im
  Log**, nie ein stilles Abschneiden) und das Melden von Öffnungsfehlern in
  `Binario` (ohne vorheriges zerstörerisches `std::remove`, mit `bool` als
  Rückgabewert und Weitergabe in `saveEntity`/`loadEntity`). Sie prüft auch,
  dass der Zeiger auf eine während der UI gelöschte Kamera ungültig gemacht wird,
  bevor er im Gizmo verwendet wird. Es ist die Suite, die fehlte: Bis dahin gab
  es nur `ModelSerializationTests`, die die Komponente `Model` isoliert abdeckt.
- `tests/TemaEditorTests.cpp`: Anwenden des Profils `Apariencia` auf den Stil von
  ImGui (`TemaEditor::aplicarEstilo`, nur ImGui-Kontext, ohne Grafikstapel). Sie
  deckt die Regression „die Akzentfarbe erreicht nicht die ganze Oberfläche“ ab:
  Mit einem nicht blauen Akzent prüft sie, dass **keine** Rolle der Palette das
  werkseitige Blau von Dear ImGui behält (`FrameBg` —Felder und Spur des
  Schiebereglers—, `Tab`/`TabDimmed`, `Border`/`Separator`, `TableHeaderBg`,
  `TextLink`, `DragDropTarget`), dass der Standardakzent das bisherige Aussehen
  und die Transparenzen behält, dass ein durchscheinender Akzent die Rollen im
  Vordergrund nicht abdunkelt (das Alpha des Profils fließt nicht ins Design
  ein), dass zweimaliges Anwenden desselben Profils idempotent ist und dass der
  Schwarzweißmodus die Palette einfarbig macht. Sie deckt auch `EscalaInterfaz`
  ab: Mit Skalierung 2 verdoppeln sich die Abstände nur einmal, auch wenn der
  Stil zweimal angewandt wird, die automatische Einstellung folgt dem Monitor,
  der Wert wird auf [0.5, 4] begrenzt, und jede Änderung wird nur einmal
  gemeldet.
- `tests/WidgetsTests.cpp`: gemeinsame Steuerelemente des Inspektors
  (`GUI/Widgets`), nur mit dem ImGui-Kontext. Zeichnet ganze Frames und prüft,
  dass nach `comenzarCaja` die Kopfzeile das letzte Element ist (an ihr hängen
  Kontextmenü und Ziehen), dass die Box je nach Optionen offen, geschlossen oder
  erzwungen beginnt, dass der Inhalt einen Abstand vor dem Rand endet (auch in
  verschachtelten Boxen) und nach dem Schließen wieder am Fensterrand liegt, dass
  die Zeichenliste nicht geteilt bleibt, dass die Wertspalte bei 38 % der Breite
  beginnt, dass zwei Vektorzeilen bündig am Rand enden und dass die Achsen X/Y/Z
  verschiedene Farben haben, im Schwarz-Weiß-Modus Grautöne.
  Außerdem prüft er die segmentierten Gruppen (`anchoGrupo` misst, was gezeichnet
  wird, ohne Klick ändert sich nichts), die Box `hastaAbajo`, die ohne
  Bildlaufleiste bis unten reicht, und die Logik der Panels: Suche ohne
  Groß-/Kleinschreibung, Objektsymbol, Pfadleiste von Inhalt und Gruppierung der
  Konsole.
- `tests/RotacionEulerTests.cpp`: `RotacionEuler` (Winkel + Achse ↔ Euler-Grad des
  Inspektors). Ohne Rotation ergibt sich (0, 0, 0); die Hauptachsen ergeben den
  erwarteten Winkel; und für mehrere Euler-Werte liefert der Hin- und Rückweg eine
  normierte Achse, den kürzesten Winkel und dieselbe Matrix, die die Engine mit
  `glm::rotate` aufbaut.
- `tests/IdiomasTests.cpp`: die Sprachen des Editors. Sie prüft, dass die sechs
  Blöcke in Reihenfolge vorhanden sind (`es`, `en`, `pt`, `ru`, `de`, `ja`), dass
  keiner leere Texte lässt, dass jede Übersetzung dieselben printf-Platzhalter
  wie das Spanische hat (ein überzähliges `%s` bricht `Localizacion::formato`)
  und dass die Schriften in `Fuentes/` für jedes Zeichen eine Glyphe haben, mit
  einer Kontrolle (einem thailändischen Zeichen), damit die Glyphenabfrage nicht
  immer true liefert.
- `tests/ComandosTests.cpp`: die 8 Befehle des Editors (`CrearObjetoComando`,
  `BorrarObjetoComando`, `ReparentarComando`, `TransformComando`,
  `AgregarComponenteComando`, `QuitarComponenteComando`,
  `LimpiarEscenaComando`, `DuplicarObjetoComando`) mit Rückgängig/
  Wiederherstellen, die mehrstufige Redo-Kette, das Verlaufslimit, die
  Beschreibung, die der Verlauf für die Meldung in der Statusleiste zurückgibt,
  und das Registrieren von Physikkörpern beim Löschen/Duplizieren/
  Hinzufügen/Entfernen.
- `tests/IconosComponentesTests.cpp`: Der Komponentenkatalog ist die einzige
  Quelle des Symbols jedes Typs. Die Suite prüft, dass jede Komponente ein
  Symbol deklariert, dass das Bild auf der Festplatte existiert, dass die Regel
  über den Typnamen, den Alias („Camera“) und mit dem Präfix auflöst, das MSVC
  voranstellt („class Transform“), und dass ein unbekannter Typ kein Symbol
  liefert.
- `tests/MallaRegionesTests.cpp`: Eine Datei mit mehreren Materialien (eine
  `.obj` mit zwei `usemtl`) erzeugt eine Region pro Material: einen
  zusammenhängenden Indexbereich mit dem Namen des Materials. Die Suite
  schreibt die `.obj` und ihre `.mtl` in einen temporären Ordner, lädt sie mit dem
  echten Importer und prüft, dass die Regionen in Reihenfolge, lückenlos und
  alle Indizes abdeckend herauskommen.
- `tests/MaterialesRegionesTests.cpp`: die Komponente `Materiales` (eine Region
  pro Teil des Meshes mit ihrem Material) und der Resolver, der entscheidet,
  welches Material in jeder Region gezeichnet wird: das der Region, das einzige
  Material des Objekts oder keines. Die Suite prüft das Hinzufügen und Entfernen
  von Regionen, die Synchronisierung mit den vom Modell deklarierten, den
  binären Roundtrip (mit dem Material jeder Region darin) und die drei Antworten
  des Resolvers.

- `tests/ExportacionTests.cpp`: der Exportdialog, sein Zustand
  (`EstadoExportacion`) und die Abhängigkeiten des exportierten Spiels. Die
  Suite prüft, dass die Vorbedingungen den Grund nennen, wenn kein Export möglich
  ist (kein Projekt oder dessen Ordner existiert nicht), dass das Ergebnis
  (Erfolg oder Fehler) nach dem Export erhalten bleibt, statt verloren zu gehen,
  dass die Menüleiste dem Dialog das aktive Projekt übergibt, dass der
  PE-Importleser die DLLs findet, die die Binärdatei verlangt (an einem eigens
  gebauten PE), dass die Abhängigkeitshülle DLLs der zweiten Ebene erreicht und
  dass die Spur des Exports in einer eigenen Datei angelegt wird, die ein
  zweiter Export nicht wiederverwendet.
- `tests/Primitivas3DTests.cpp`: Die Musterkugel eines Materials ist reine
  Geometrie (ohne OpenGL): Die Suite prüft, dass die Eckpunkte auf der Kugel
  liegen, die Normalen Einheitslänge haben, die UVs in [0,1] liegen, die Indizes
  auf gültige Eckpunkte zeigen und kein Dreieck entartet ist (ein wiederholter
  Eckpunkt würde ein unsichtbares Stück hinterlassen).
- `tests/PreviewMaterialTests.cpp`: die Vorschau eines Materials (die
  Musterkugel des Panels). Die Suite prüft sie mit einem falschen Backend (ohne
  GPU): Jedes bearbeitete Material hat seine eigene Ansicht, die Ansicht wird in
  ein Render Target ihrer Größe mit ihrem Viewport gezeichnet und kehrt zum
  Framebuffer des Fensters zurück, das bearbeitete Material erreicht den Shader
  (die diffuse Farbe wird hochgeladen), und beim Invalidieren wird sie als
  schmutzig markiert, um neu gezeichnet zu werden.
- `tests/InterfazUITests.cpp`: die native Spieloberfläche (das Modul ist reine
  CPU, daher läuft die Suite auch im Build ohne Engine). Sie prüft die
  Platzierung der Widgets mit den neun Ankern und ihrem Versatz, die
  Neuberechnung des Layouts bei geänderter Bildschirmgröße, die Suche nach
  Bezeichner, das Ändern von Text und Sichtbarkeit, den Maus-Treffertest auf
  einem Widget und die Druckflanke, die Stapelung (das obere Widget bekommt die
  Maus) und dass ein unsichtbares Widget weder gezeichnet wird noch die Maus
  bekommt.
- `tests/CanvasTests.cpp`: der aus der Objekthierarchie gebaute Canvas:
  Sammeln, Zeichenreihenfolge, Rechtecke und Skalierung, die Schaltfläche mit
  Bild und Text, welches Element die Maus bekommt und die Canvas-Voraussetzung
  des Katalogs.
- Die Test-Suiten laufen mit `ctest`: Der Build mit Engine registriert **49**
  Tests (47 aktiviert und 2 deaktiviert), der Headless-Build
  (`BUILD_ENGINE=OFF`) registriert **24** (23 aktiviert und 1 deaktiviert).
- `tests/BancoFisica.cpp` (Target `banco-fisica`, außerhalb von `all` und
  `ctest`) misst die Physikkosten pro Frame in Release: fallende Kisten,
  Stapel, viele statische Körper und viele Sensoren. Es wird von Hand
  gestartet (`banco-fisica [escala]`), vor und nach Änderungen an der Physik.
  `DetectorColisionesSinCuerpo` findet Paare per Sweep entlang X (nicht alle
  gegen alle) und verarbeitet die Kandidaten in Szenenreihenfolge;
  `BulletPhysicsAdapter` baut die Ereignisse mit wiederverwendeten Vektoren und
  nimmt Schritt, Teilschritt-Limit, Schlafen und unsichtbaren Boden aus
  `ConfigRendimiento::actual().fisica`; `RigidBody::syncPhysicsToGameObject`
  überspringt die Berechnung, wenn sich seit dem letzten Schreiben nichts
  geändert hat.
  `Fisicas/CascoConvexo` baut die Hülle von `MallaCollider`: immer
  `optimizeConvexHull()` (nur die Hüllenpunkte) und mit
  `fisica.cascoSimplificado` `btShapeHull` oberhalb von `kMaxPuntosCasco` (64).
  Ebenen: `fisica.capas`/`fisica.noChocan` (Matrix `mascaraCapa`); der Adapter
  fügt jeden Körper mit Gruppe und Maske seiner Ebene ein (`FiltroCapasFisica`
  in der Broadphase) und fügt ihn neu ein, wenn sich die Matrix oder
  `RigidBody::revisionCapas()` ändert; `DetectorColisionesSinCuerpo` wendet
  dieselbe Matrix an. `RigidBody` v4 (Ebene, CCD, puedeDormir) wird nur
  geschrieben, wenn einer der Werte nicht dem Standard entspricht.
- `.github/workflows/ci.yml` läuft in PRs und bei Pushes auf `master`, `test` und
  `develop`. Zuerst prüft sie die Dokumentation und berechnet den Fingerabdruck
  des Codes (den Baum ohne die `.md`-Dateien und `doc/`): Hat dieser Code die
  vollständige CI bereits bestanden, werden die Builds übersprungen. Andernfalls
  baut sie die vollständige Engine unter Ubuntu (Release, ohne ASan) und führt
  die Tests aus; außerdem führt sie die Headless-Tests unter Linux/Windows mit
  `BUILD_ENGINE=OFF` und das Java-Backend unter Ubuntu mit JDK aus. Der
  Windows-Job mit MSVC verwendet den **Multi-Config-Generator** (Visual Studio),
  bei dem jede Konfiguration in ihrem eigenen Ordner baut: Was das Projekt zur
  Konfigurationszeit erzeugt, muss pro Konfiguration sein.
- Die CI baut und **linkt** die Engine auch unter Windows mit MSVC
  (Standardgenerator und vcpkg-Abhängigkeiten), was der Job tut, der den
  Installer veröffentlicht: Ohne dieses Linken würde ein Fehler, der nur mit
  Visual Studio auftritt (zum Beispiel ein Symbol, dessen Name vom *Class-Key*
  des Typs abhängt), erst beim Veröffentlichen entdeckt, wenn seine Behebung
  erzwingt, den Tag neu zu erstellen.
- Build-Caches der CI: Ubuntu nutzt sccache und Windows (MSVC) nutzt ccache:
  `ci.yml` und `release.yml` bauen mit Ninja (Umgebung aus `vcvars64.bat`) und
  ccache als `CMAKE_<LANG>_COMPILER_LAUNCHER`, mit demselben Cache-Schlüssel
  (`ccache-msvc-ninja-`). Beide holen es mit der Action
  `.github/actions/ccache-msvc` und nutzen `-DFUNSHI_MSVC_MP=OFF`. Die headless Tests unter Windows (MinGW gcc) nutzen dasselbe `ccache.exe` mit eigenem Schlüssel (`ccache-mingw-`), die unter Linux und Java nutzen sccache. `ctest` führt die Suiten parallel aus (`--parallel 4`, die Kerne des Runners): Jede Suite nutzt eigene temporäre Ordner (`tests/TempPruebas.h`) und ephemere Ports, und eine neue Suite muss das ebenso tun. Die Suiten, die JVM-Skripte kompilieren (deren Cache in `$TEMP/funshi_scripts` liegt), erhalten über `funshi_temp_propio()` in CMake einen eigenen temporären Ordner, und die längsten haben `COST`, damit ctest sie zuerst startet. Die Engine-Version steht im
  generierten Header `VersionMotor.h` (aus `src/VersionMotor.h.in`) statt in
  einer globalen Definition: Ein Versionswechsel kompiliert nur die Dateien neu,
  die ihn einbinden. CMake bricht die Konfiguration ab, wenn eine Datei
  `FUNSHI_VERSION_STR` ohne den Header verwendet. `release.yml` baut einen
  bereits gebauten Baum nicht erneut (`release-ok-<huella>`) und wiederholt die
  Tests beim Push von Code, der die CI schon bestanden hat, nicht
  (`ci-ok-<huella>`). `limpiar-caches.yml` löscht die Caches, die kein Lauf
  lesen kann: die geschlossener PRs, gelöschter Branches, veröffentlichter Tags
  und alte Kopien derselben Familie.
- Der *Class-Key* (`class` oder `struct`), mit dem ein Typ deklariert wird, ist
  in MSVC Teil des Symbolnamens: Eine Vorwärtsdeklaration mit dem einen Key und
  die Definition mit dem anderen erzeugen zwei verschiedene Symbole, und das
  Linken scheitert mit `LNK2019`, obwohl der Code identisch ist (GCC und Clang
  ignorieren es). Deshalb warnt der Build, und die Warnung ist ein Fehler: C4099
  in MSVC (`/we4099`) und `-Werror=mismatched-tags` in GCC und Clang.
- `typeid(x).name()` ist nicht der Typname: MSVC schreibt `"class Transform"`,
  GCC/Clang schreiben das *Mangling* (`"9Transform"`). Deshalb erzeugt den Namen,
  unter dem eine Komponente **gespeichert** wird (Prefabs, Szenen, Katalog), ein
  einziger Helfer, `nombreSimpleTipo()` aus `Herramientas/TypeUtils`, der das
  Class-Key-Präfix entfernt und die letzte Namespace-Komponente behält. Es ist
  derselbe Helfer beim Schreiben, Lesen und Vergleichen, sodass ein auf einer
  Plattform geschriebenes Artefakt auf der anderen gelesen wird.
- `.github/workflows/release.yml` führt die Suite (und `estructuras-tests`)
  ebenfalls aus, wenn die Installer per Tag erzeugt werden; `windows-release.yml`
  macht dasselbe nur für Windows und nur bei manuellem Start. Der Windows-Job
  verwendet den Standardgenerator (Multi-Config), denselben wie der Windows-Job
  der CI mit MSVC.
- Die Liste der Targets, die jeder Job baut, muss alle in diesem Build-Modus
  registrierten Suiten abdecken (41 mit `BUILD_ENGINE=ON`, 21 mit
  `BUILD_ENGINE=OFF`): `ctest` führt alle im Build registrierten Tests aus, nicht
  nur die kompilierten, und fehlende bleiben `Not Run`, was den Job scheitern
  lässt. Suiten mit `DISABLED TRUE` können weggelassen werden, weil `ctest` sie
  überspringt.
- Der Einstiegspunkt des exportierten Spiels (`src/Runtime/main_juego.cpp`)
  gehört nicht zur Engine-Bibliothek: Ihn kompiliert das Projekt, das der
  Exporter erzeugt, und dieses Projekt existiert nur, wenn der Benutzer
  exportiert. Damit seine Fehler nicht erst dann auftauchen, kompiliert die
  Engine ihn im Target `runtime-compile-check`, das die CI unter Linux und
  Windows baut.

Die Fehler aus Phase 2 (Kameras/Vorschauen) und ihre Korrekturen sind in
[CAMARAS_VISTAS_PREVIAS.de.md](CAMARAS_VISTAS_PREVIAS.de.md) dokumentiert.

---

## 12. Bekannte offene Punkte

- [ ] 3D-Animation: Zustandsautomat, Skelett- und Interpolationsanimation (die
      bildweise 2D-Animation mit ihrem Panel ist bereits fertig: `Animador2D`).
- [ ] Filter und erweiterte Navigation im Diagnoseverlauf im Editor.
- [ ] Verwaiste Binärdateien beim Löschen eines Objekts aufräumen (beim
      Erstellen werden doppelte IDs bereits vermieden: Es wird die nächste
      freie vergeben).
- [ ] Die Popups des Inspektors fertigstellen.
- [ ] Globale Versionierung pro Komponente in der binären Serialisierung
      (mehrere Komponenten tragen bereits eine Magic-Nummer und eine Version,
      und die Szene prüft den Index streng).
- [ ] `PhysicsSystem` und `ScriptSystem` aus `GameScene` auslagern (das
      Rendering ist bereits in `SceneRenderer` ausgelagert).
- [ ] Die internen Strukturen von `SceneRegistry` kapseln (die rohen
      Kompatibilitäts-Getter entfernen).
- [ ] Per Klick auswählbare Kameravorschauen (heute sind sie passiv).

---

## 13. Analyse: reguläre Ausdrücke (Urteil)

Im Code der Engine wurde nach `std::regex` / `boost::regex` gesucht (Suche nach
`regex|regular_expression` in `src/`, Tests und Werkzeugen). **Es gibt keinen
Nutzer regulärer Ausdrücke** (das einzige Vorkommen ist ein Kommentar in
`ImGui/imgui.cpp`, Code eines Drittanbieters), und die Stellen, an denen eine
Engine sie üblicherweise braucht, sind mit anderen Werkzeugen gelöst:

- **Asset-Pfade**: `AssetPath` normalisiert mit `std::filesystem` (es stützt
  sich auf `std::path` mit den Trennzeichen und den Segmenten `.`/`..` der API
  selbst), ohne Muster.
- **Dateiendungen**: direkte Prädikate (`entrada.path().extension()`,
  `std::string`-Vergleiche) in `GestorDeArchivos` und `AssetManager`.
- **Editorkonfiguration**: `ConfigPersistence` (von der Fassade `EditorConfig`
  aufgerufen) parst JSON mit **nlohmann/json** (eine bereits in `External/`
  mitgelieferte Bibliothek); die Schlüssel werden über strukturierten Zugriff
  geprüft, nicht über Muster.
- **Szenenserialisierung**: `SceneSerializer` verwendet ein binäres
  Preorder-Format mit den literalen Markern `=>`/`<=`, die mit exakten
  `std::string`-Vergleichen erkannt werden (Suche der Vorausschau), nicht mit
  Mustererkennung; das Muster der Indexzeilen (`ObjectN<ganzzahl>.db`) wird von
  Hand geprüft, ohne Regex.
- **Typnamen**: `ComponentFactory`/`TypeUtils` vergleichen Namen exakt
  (`"CameraComponent"` und den Alias `"Camera"`), ohne Muster.

**Fazit**: Es wird keine Regex-Abhängigkeit aufgenommen. Die aktuellen
Anforderungen an das Parsen sind strukturiert (Dateisystem, JSON, binär,
literaler Vergleich), und eine Implementierung mit `std::regex` würde Kosten bei
Kompilierung und Laufzeit hinzufügen, ohne einen echten Fall abzudecken. Sollten
später Dateinamen oder Felder mit Mustern geprüft werden müssen (z. B.
Prefab-Präfixe), würde die Entscheidung im Einzelfall mit `std::regex` neu
bewertet (ohne zusätzliche Abhängigkeit).
