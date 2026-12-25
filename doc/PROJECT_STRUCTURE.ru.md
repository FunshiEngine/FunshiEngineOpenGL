# Структура проекта и связи

[Español](PROJECT_STRUCTURE.md) · [English](PROJECT_STRUCTURE.en.md) · [Português](PROJECT_STRUCTURE.pt.md) · **Русский** · [Deutsch](PROJECT_STRUCTURE.de.md) · [日本語](PROJECT_STRUCTURE.ja.md)

## 1. Общее описание

`FunshiEngineGL` — 3D-редактор/графический движок на C++17. Исполняемый файл
объединяет:

- Окно и контекст OpenGL 3.3 **core** через GLFW.
- Отрисовку единым современным конвейером: модели используют `MeshRenderer`
  (VBO/VAO + шейдеры), а линии — пакет на GPU с шейдером ширины в пикселях.
  Немедленного режима (`glBegin/glEnd`), матриц совместимости, материалов и
  источников света фиксированного конвейера больше нет. Сетка — это компонент
  (`Grid`) в отдельном проходе, который больше не использует display lists;
  маркеры света/камер и гизмо коллайдеров рисуются тем же конвейером линий.
  У трёх осей (X красная, Y зелёная, Z синяя) один базовый цвет на всю сцену —
  цвет направляющей оси, на который ориентируется гизмо, — а сетка и
  направляющая подстраивают его по контрасту с цветом под ними.
- Интерфейс редактора на Dear ImGui и гизмо на ImGuizmo.
- Иерархию сущностей на основе собственных связных деревьев.
- Физическую симуляцию через Bullet Physics за развязанным фасадом.
- Загрузку 3D-моделей через Assimp.
- Двоичную сериализацию сцен в прямом порядке обхода (вся иерархия).
- EventBus для развязанных уведомлений между подсистемами.
- Явный конечный автомат (`ApplicationStateMachine`).
- Обозреватель файлов проекта с собственным фасадом и отслеживанием изменений.
- Конфигурацию редактора, сохраняемую в JSON (`EditorConfig`).
- Общий кэш ресурсов (сетки в памяти CPU и изображения) по шаблону Flyweight
  (`AssetManager` / `TextureManager`).
- Динамические скрипты (`.so`/`.dll`) с отражением в стиле `SerializeField` и
  горячей перезагрузкой (`ScriptRuntime` + бэкенды C++/Java) поверх
  `IScriptBehaviour`.
- Собственные обобщённые структуры данных и иерархию исключений.

Точка входа **редактора** — `FunshiEngineGL/src/main.cpp`. Точка входа
**экспортированных игр** — `FunshiEngineGL/src/Runtime/main_juego.cpp` (без
кода редактора: GUIManager, MenuGUI, панелей). Конфигурация сборки находится в
`FunshiEngineGL/CMakeLists.txt`, это единственная поддерживаемая сборка: CMake
генерирует решение Visual Studio в выбранном вами каталоге сборки (например,
`FunshiEngineGL/build-win/FunshiEngineGL.sln`), поэтому в репозитории нет
проектов Visual Studio, поддерживаемых вручную. Тесты без окна лежат в
`tests/`, а CI — в `.github/workflows/ci.yml`.

`funshi_diagnostics_core` — общая библиотека внутри движка; она не зависит от
ImGui, и её может использовать любой интерфейс, понимающий её формат.

`Throwable` хранит сообщение, с которым выброшено исключение, и возвращает его в
`what()`, в том числе когда исключение перехватывается как `std::exception`;
`RuntimeException` сохраняет трассировку стека и тип исключения. Границы,
решающие, что сбой нужно сообщить, отправляют его в `RegistroDiagnosticos`;
конструктор исключения не регистрирует его автоматически, потому что некоторые
исключения используются для внутреннего управления. Реестр хранит
ограниченное окно в памяти для окна Состояния и сохраняет события в JSON Lines,
чтобы внешний к редактору вызов мог запросить ту же историю. У каждого проекта
свой журнал (`Proyects/<P>/Memory/Diagnosticos/diagnosticos.jsonl`, рядом —
резервная копия от «Очистить журнал»): при входе в проект реестр переключает
файл (`usarProyecto`), и консоль состояния показывает только этот журнал; без
проекта используется общий (`<данные>/logs/FunshiEngineGL_diagnosticos.jsonl`).
GUI не владеет реестром, а модуль диагностики не зависит от ImGui. Издатели
принимают явный экземпляр реестра для изолированных тестов; в рабочем коде
используется общий глобальный экземпляр.
`SceneSerializer::load` возвращает `false`, если восстановление получилось
частичным или не удалось. Новая сцена без индекса создаётся пустой без
регистрации ошибки; повреждённые индексы дают предупреждения, а объекты,
которые не удаётся прочитать, — ошибки с их идентификатором и путём.
`Modelos3D` публикует типизированные ошибки `AssetManager` в тот же реестр;
ключ пути не даёт повторять событие, когда кэш снова возвращает сбой.
`Script::cargarSiNecesario` публикует каждый сбой компиляции/загрузки как
`SCRIPT_LOAD_FAILED` и сохраняет сообщение в компоненте для контекстного
отображения. Повторный запрос неудачной попытки не порождает нового события;
новая попытка регистрируется заново. Реестр можно внедрить в компонент для
изолированных тестов.
Бэкенды C++ и Java удерживают исключения обратных вызовов в пределах своей
границы выполнения, сохраняют первый сбой в `ComportamientoCargado` и публикуют
его как `SCRIPT_CALLBACK_FAILED`; поведение остаётся отключённым до
перезагрузки.

Терминал редактора состоит из `GUI/Terminal/TerminalInterface` и
`Terminal/TerminalSession`. Первый — постоянное окно, зарегистрированное в
`GUIManager`, меню «Окна» и доке; сеанс запускает оболочку в фиксированном
каталоге проекта и передаёт её вывод через поток-читатель, который читает до
закрытия псевдотерминала (включая вывод при завершении оболочки, который
`TerminalInterface` обрабатывает всегда, а не только пока сеанс активен).
Бэкенд Windows использует ConPTY, а POSIX — `forkpty` с ведущей стороной в
неблокирующем режиме; сеанс не использует `Proceso`, который синхронен и не
даёт интерактивного терминала.
`TerminalEmulator` хранит сетку VT, курсор, распространённые атрибуты ANSI,
альтернативный экран и ответы на запросы курсора; `TerminalInterface`
переводит ячейки и клавиши в ImGui. Ввод в UTF-8 отправляется в
псевдотерминал. Эмуляция охватывает обычный набор управляющих
последовательностей, без расширений вроде true-color/256 цветов, мыши или
буфера обмена.

---

## 2. Значимое дерево файлов

Каталоги, создаваемые сборкой (`build/`, `build_temp/`), временные файлы
редакторов (`*.swp`, `*.swo`) и внутреннее содержимое сторонних зависимостей
опущены.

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
        │   ├── RedScript.h / EscenaScript.h ← C++ SDK сети, сцен и данных партии
        │   ├── AvisosEscenaScript.*     ← уведомления скриптам о загрузке и выгрузке сцены
        │   ├── DatosPartida.*           ← данные партии (переходят между сценами; сохранение/загрузка)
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

## 3. Порядок выполнения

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

`main.cpp` — composition root; обратные вызовы клавиатуры и мыши GLFW живут в
модуле `src/Input/EditorInput` (`EditorInput::registrarCallbacks`,
единственный экземпляр, создаваемый `main`), который превращает их в действия
редактора и ведёт конечный автомат перемещения камеры. Этот модуль ничего не
рисует: чтобы узнать, принадлежат ли клавиатура или мышь виджету, он
запрашивает состояние интерфейса через `IEstadoInterfaz` (реализовано поверх
ImGui в `GUI/Estado/EstadoInterfazImGui`), а отрисовка панели орбиты находится в
`GUI/Navegacion/SidebarOrbitaGUI`, которая получает состояние
(`Input/EstadoOrbita`), а не читает ввод. Состоянием меню управляет модель
пакета `MenuGUI`, синхронизируемая на каждом кадре из
`ApplicationStateMachine`. `GameScene` внутри себя настраивает `GUIManager`,
`SceneRegistry`, `EditorController`, `SceneSerializer` и `EventBus`. Жизненный
цикл активного проекта (определение проекта при запуске,
вход/сохранение/переименование/удаление, экспорт и `imgui.ini` проекта) живёт в
`src/Proyectos/GestorDeProyectos`, который внедряет `EditorConfig`,
`GameScene`, `GUIManager` и фасад `MenuGUI`; `main` остаётся лишь
оркестратором запуска и цикла.

---

## 4. Связи между модулями

### Приложение и сцена

- `main.cpp` создаёт основные объекты и связывает их ссылки. Это единственный composition root.
- `GestorDeProyectos` — фасад жизненного цикла активного проекта (запуск, вход,
  сохранение состояния и сцены по Ctrl+S, переименование, удаление, экспорт и
  `imgui.ini` проекта). В него внедряются `EditorConfig`, `GameScene`,
  `GUIManager` и фасад `MenuGUI`; `ImGuiIO` задаётся после
  `ImGui::CreateContext`. Решения о том, «какой проект», он берёт из фасада меню
  (то же разделение, что между сценой и GUI).
- `GameScene` владеет через `unique_ptr`: `SceneRegistry`, `PhysicsEngine`,
  `EditorController` и `SceneSerializer`. `GUIManager` он получает через внедрение.
- `SceneRegistry` — единственный владелец объектов `GameObject` через
  `std::vector<std::unique_ptr<GameObject>>`. Дерево и список — невладеющие представления.
- `EditorController` получает реестр, физику и EventBus через внедрение. Он
  централизует создание, удаление, смену родителя и изменение компонентов;
  также это **центральный реестр физики** (добавление/удаление `RigidBody`) и
  владелец `GizmoTarget` (объект или смещение коллайдера, которыми управляет
  гизмо). После каждой успешной операции публикует события в `EventBus`.
- `SceneRegistry::reparent` проверяет перемещение: отвергает корень, назначение
  самого себя родителем и любого предка нового родителя (циклы создать нельзя).
- `EventBus` реализует типизированную подписку через токены (`size_t`).
  Поддерживает `ObjectCreated`, `ObjectDeleted`, `ObjectReparented`,
  `ComponentChanged`, `SceneCleared`, `ObjectSelected` и
  `ComponentStructureChanged` (добавление или удаление компонента; инспектор
  сверяется только по последнему). Он не глобальный: живёт внутри `GameScene`.
- `LightSystem` владеет GL-состоянием источников света: на каждом кадре он
  перебирает объекты, берёт компоненты `Light` и настраивает слоты
  `GL_LIGHT0..7`. Логики освещения в цикле и компонентах не осталось.
- `ApplicationStateMachine` моделирует `MainMenu`, `Editing`, `Debugging`,
  `Playing` (Игра) и `Exiting`. `OrquestadorEstadoGUI` решает Escape, «Открыть
  студию», F5/Отладку, Игру, паузу, Reset и завершение; `GameScene` сохраняет
  сериализованный снимок при запуске и восстанавливает физику и ссылки при
  возврате к нему. `menuActivo` управляет только панелями GUI; флаг симуляции
  отражает оба режима в `GameScene`.
- `EditorController` владеет `GestorComandos`, который оборачивает каждое
  изменение (создание/удаление/смена родителя, изменения transform,
  добавление/удаление компонентов, очистка сцены) в `IComando`. Операции GUI
  идут через менеджер, никогда напрямую в `SceneRegistry`, поэтому
  Ctrl+Z/Ctrl+Y работают сквозным образом. Стек хранит не более 50 команд;
  каждое новое действие сбрасывает стек повтора. Корень сцены (id=0) по
  замыслу исключён из delete/clear.
- Эквивалентность GUI ↔ CLI (контракт): любая операция редактирования в GUI
  должна идти через `IComando` с явными параметрами (уже существующие:
  создание/удаление/смена родителя, transform, добавление/удаление
  компонентов, изменение переменной, метки, очистка сцены), чтобы у каждого
  действия редактора был эквивалент, вызываемый без GUI. Это позволяет сделать
  редактор командной строки, который управляет созданием игры теми же
  командами, не взаимодействуя с GUI. Правило: ни одно изменение сцены из GUI не
  обходит менеджер; новая команда добавляется своим классом в `Comandos/` и
  своим случаем в `tests/ComandosTests.cpp`.
- Система частиц (`src/Particulas/`): симуляция **полностью на CPU** (не
  затрагивает OpenGL и glm), поэтому её можно целиком тестировать в целях без
  окна, как и `LineBuilder`.
  - `SistemaParticulas` испускает, интегрирует (сопротивление и гравитация),
    убирает отжившие частицы и ограничивает число живых: при достижении предела
    отбрасывается самая старая, поэтому стоимость кадра не зависит от того, что
    редактируется в инспекторе. Случайность берётся из `mt19937` с зерном, а
    вещественное число собирается вручную (не через
    `uniform_real_distribution`, которая не специфицирована и отличается в
    разных реализациях): симуляция воспроизводима.
  - `ParticulasBuilder` разворачивает каждую частицу в quad из двух
    треугольников с уже применёнными размером и поворотом: вершинный шейдер
    только проецирует. Это тот же шаблон, что у `LineBuilder` (один
    чередующийся VBO, без EBO).
  - **Профиль эффекта** — сценарий частицы на протяжении её жизни (текстура,
    время жизни, скорость, гравитация и кривые размера и цвета). Его хранит
    компонент-излучатель, а частица его разделяет, поэтому он живёт, даже если
    излучатель исчезнет из сцены.
  - Компонент `EmisorParticulas` хранит данные излучателя; его состояние
    выполнения (накопитель испускания) не сериализуется, как и кадр у
    `Animador2D`. `GameScene` продвигает систему и просит каждый излучатель
    выпустить свои частицы: симуляция идёт и в редакторе, а не только в игре.
  - Рендерер (`src/Rendering/ParticulasRenderer.*`) не знает излучателя: он
    получает систему и рисует то, что есть, как и остальные рендереры.
  - Графический бэкенд получил пакет частиц и **аддитивный режим смешивания**
    (`BlendMode`): огонь и искры складывают цвет, а не смешиваются с фоном.
- Нативный игровой интерфейс (`src/UI/`): HUD, который рисует движок, без
  веб-браузера. Он сосуществует с веб-интерфейсом (`InterfaceComponent`): это
  две разные системы, и в сцене могут быть обе.
  - Модуль **полностью на CPU** (не затрагивает OpenGL, glm и ImGui), поэтому
    целиком тестируется в целях без окна, как `src/Particulas/`. `LienzoUI`
    размещает виджеты (девять привязок, смещение и размер), а `SistemaUI`
    отвечает, над каким виджетом мышь и какой был нажат. Состояние
    взаимодействия пересоздаётся каждый кадр и не сериализуется.
  - Интерфейс собирается из объектов: `Canvas` в корне и по одному дочернему
    объекту на элемент (`RectTransformUI` с `PanelUI`, `ImagenUI`, `TextoUI`
    или `BotonUI`). Данные и их формат берутся из библиотеки сцены.
    `RecolectorCanvas` (`src/Scenes/Juego/`) обходит иерархию каждого активного
    Canvas и каждый кадр собирает его `LienzoUI`; состояние взаимодействия
    хранится в компоненте и не сериализуется.
  - В редакторе `HerramientaCanvas` (`src/Scenes/Editor/`) рисует выбранный
    Canvas поверх вида сцены и правит прямоугольники его элементов мышью
    (перемещение, маркеры и опорная точка, с отменой); расчёт находится в
    `src/UI/EdicionRectUI.*`. Для этих элементов 3D-гизмо не используется.
  - Canvas в режимах **Камера** и **Мир** рисуются в 3D-сцене. `Canvas3D` и
    `PlanoCanvas` (`src/Scenes/Juego/`) дают каждому плоскость (перед камерой
    или в плоскости XY его Transform) и пересекают с ней луч мыши; более
    близкий `CubeCollider` или `EsfereCollider` перекрывает щелчок.
    `GeometriaCanvas` превращает раскладку в квады на этой плоскости, а
    `CanvasRenderer3D` рисует их шейдером `ui3d` после частиц, с проверкой
    глубины; текст использует SDF-атлас `AtlasFuente` (`src/Rendering/UI/`).
    В редакторе `HerramientaCanvas3D` выделяет и перетаскивает их элементы
    лучом от камеры редактора.
  - Рендерер (`src/Rendering/UIRenderer.*`) — **единственное** место системы,
    знающее об ImGui: он переводит прямоугольники раскладки в
    `AddRectFilled` / `AddText` / `AddImage` переднего draw list. Компонента он
    не знает: получает уже размещённый холст.
  - Мышь попадает в HUD через `ImGuiIO`, и `GameScene` обрабатывает её до
    запуска скриптов, чтобы скрипт увидел щелчок в том же кадре. Когда
    указатель над кнопкой, игра перестаёт вращать камеру мышью (`EditorInput`
    спрашивает у сцены).
  - Уведомление о щелчках идёт **по запросу**, а не обратным вызовом: движок
    только вызывает скрипты, но не наоборот.
- API инспекции (`src/Inspeccion/`): публичный контракт движка для внешних
  инструментов. CLI (`FunshiEngineCLI`) — **отдельный проект**, использующий
  этот контракт; движок публикует API, а CLI им пользуется.
  - `IApiEscena` (`ApiEscena.h`) предоставляет: список объектов с
    комбинируемыми фильтрами (компонент, метка, id, точное или частичное имя,
    тип объекта и лимит), просмотр объекта, просмотр компонентов объекта с их
    переменными и значениями, создание/удаление компонентов, присваивание
    переменной, запрос глобальной позиции, создание объектов, назначение меток,
    сохранение и загрузку сцены. `versionApiEscena` задаёт версию этого
    контракта и **не зависит** от `versionRuntimeScript` (кэша скриптов):
    повышение одной не сбрасывает другую.
  - `PropiedadesComponentes` — каталог переменных каждого типа компонента
    (имя, тип, допустимые значения и пара getter/setter). Раньше такого списка
    не было: каждая панель GUI редактировала свой компонент собственным
    приведением типа, и прочитать или записать переменную по имени было
    нельзя. Доступ всегда идёт через публичные getter и setter компонента,
    никогда через внутренние данные: `Transform` хранит две копии своего
    состояния (сериализуемую и используемую рендером), и только setter
    поддерживают их согласованными.
  - `TextoValor` переводит между текстом и значением (целое, вещественное,
    логическое, векторы и перечисления по имени). Значение **проверяется до**
    постановки команды в очередь, поэтому неверный текст не оставляет сцену в
    промежуточном состоянии.
  - Любое изменение через API проходит через `GestorComandos`, поэтому
    отменяется так же, как в редакторе. Поскольку `GestorComandos::ejecutar` не
    может завершиться неудачей, API проверяет всё до постановки в очередь
    (объект существует, тип компонента известен, условие каталога выполнено,
    значение распознаётся) и возвращает причину отказа.
  - Сцена сохраняется и загружается с **префиксом** пути
    (`<префикс>BBDDObjetos.txt` — индекс, `<префикс>/` — папка с одним двоичным
    файлом на объект), как и при сохранении проекта движком.
- Настройки, управляемые из кода: публичные данные, которые показывают панели
  компонентов (`Settings*`), должны иметь записываемый из кода аналог: setter
  компонента и/или записи в таблицах скриптов
  (`ApiScriptGameObject`/`ScriptServices`, append-only). Тогда то, что
  настраивается ползунками/флажками в инспекторе, можно создавать и менять из
  скриптов, а создание объектов из кода не зависит от GUI.

### Сущности, объекты и компоненты

- `Entity` — настоящая основа сцены: она владеет своими компонентами
  (`ListaDE<Component*>` и владельцы), знает своё место в иерархии и исходный
  transform, реализует общую часть сериализации (порядок блоков, transform и
  список компонентов) и глобальный transform. Наследник добавляет только свои
  атрибуты (`serializeLocalAtributes`/`deserializeLocalAtributes`).
- `GameObject` расширяет `Entity` и реализует `Comparable<GameObject>`.
  Добавляет: целочисленный id, имя (`inputName[25]`), вспомогательный цвет
  (`auxColor`), состояние (`bool`), цикл `update(dt)` и конкретную логику
  двоичной сериализации.
- `Modelos3D` расширяет `GameObject`. Загружает геометрию (вершины, нормали,
  индексы) через Assimp и дополнительно сериализует путь к файлу модели. Метода
  отрисовки у него нет: сущность не знает слой Rendering, её рисует
  `SceneRenderer` через `MeshRenderer`.
- `GameObject` не подключает конкретные компоненты: он их объявляет, а тот, кто
  их использует, подключает заголовок. Так предметная область не тянет за
  собой ни компонент физики (и Bullet), ни компонент модели (и Assimp). Простой
  тип `color` (RGBA) находится в `TypeUtils.h`, чтобы объект не зависел от
  компонента `Color`.
- Конкретные компоненты: `Transform`, `Color`, `Model`, `Material`, `Light`,
  `AudioSource`, `Musica`, `InterfaceComponent`, `Grid`, `Script`,
  `EsfereCollider`, `CubeCollider`, `MallaCollider` и `RigidBody`. Все
  наследуют `Component` и сериализуют свои двоичные данные.
- `ComponentFactory` централизует создание по имени типа как из GUI, так и при
  десериализации (`"CameraComponent"` принимает псевдоним `"Camera"`).
- Каталог также объявляет **значок** каждого типа компонента (путь к PNG в
  `Imagenes/GUI-Image/Component-Image/`). Значок **выводится из типа** и не
  сериализуется: имя типа уже является сохраняемыми данными сцены, так что его
  сохранение дублировало бы источник истины. Инспектор рисует его слева от
  имени компонента, а находит его `IResolutorIconos` (правило читает каталог;
  текстура загружается на GPU по требованию).
- `Component` объявляет две точки расширения сериализации
  (`serializeComponent` и `deserializeComponent`): это два метода, которые
  реализует каждый компонент. База предоставляет `saveComponent` и
  `loadComponent` как вход для движка; они переадресуют вызов этим точкам и не
  переопределяются, поэтому сериализация компонента находится в одном месте.
- `Component::onLoaded(GameObject&)` — полиморфная точка расширения после
  загрузки: `deserializeEntityComponents` применяет `loadComponent()`, а затем
  её, без диспетчеризации по имени типа. `Color` использует её, чтобы отразить
  значение в `GameObject::auxColor` (буфер инспектора); любой новый компонент с
  зависимостями после загрузки реализует её вместо того, чтобы вскрывать
  объекты загрузки.
- `Transform` предоставляет локальные и глобальные преобразования на GLM;
  раскладывает матрицы для ImGuizmo и защищает свою цепочку от NaN (неконечные
  значения не попадают ни в состояние, ни в рендер).
- Физическая цепочка: коллайдеры создают `btCollisionShape` (пересоздаётся при
  изменении радиуса), `RigidBody` подключает её к миру `PhysicsEngine`, а
  синхронизация преобразований между объектом, коллайдером и телом идёт через
  составные матрицы (глобальная T владельца + смещение коллайдера), а не через
  отдельные приращения.

### Иерархия и контейнеры

- `ArbolEnlazado<GameObject*>` представляет иерархию родитель-потомок внутри
  `SceneRegistry`. Он не освобождает объекты, на которые указывает (владение —
  у вектора).
- `ListaDE<GameObject*>` — перестраиваемое линейное представление
  `SceneRegistry`, используемое GUI, рендером, освещением и обновлением. Тоже
  не владеет объектами.
- `TNodo` содержит своих потомков через `ListaDE<TNodo<E>*>`; `DNodo` реализует
  узлы двусвязных списков, а `BNodo` — узлы двоичного дерева (с рекурсивным
  деструктором поддерева).
- Обобщённые структуры сделаны только в заголовках, чтобы шаблоны можно было
  инстанцировать.
- Состояние структур (см. `tests/EstructurasTests.cpp`):

- **Используются движком**: `ListaDE`, `PriorityListaDE`, `ArbolEnlazado`.
    ListaDE и ArbolEnlazado были исправлены (инициализация узлов, `addFirst`,
    освобождение узлов в `remove` и деструкторах, порядок удаления в
    `deleteRoot`/`deleteInternalNode`/`deleteExternalNode`), и их поведение
    покрыто набором тестов.
  - **Доступны и протестированы, но пока не используются**: `MinHeap`,
    `MaxHeap`, `ListMergeSort` и `ArbolBinarioEnlazado`. Они реализованы (раньше
    это были пустые заглушки, которые README считал готовыми) и проверены теми же
    тестами, так что движок может использовать их, когда понадобится.

### GUI

- `GeneralUserInterface` задаёт общий интерфейс (`initGUI`, `contentGUI`, `printGUI`, `endGUI`).
- `GUIManager` служит фабрикой и централизованным реестром всех окон
  редактора. Он предоставляет типизированные методы (`getMenuGUI`,
  `getTreeFilesGUI` и т. д.), сохраняет/восстанавливает открытость окон и
  **владеет `FileManager`** проекта.
- Обозреватель файлов устроен из трёх частей: `FileManager` (фасад, владеющий
  моделью `GestorDeArchivos` и операциями предметной области —
  создать/переименовать/удалить/копировать/**переместить**, — **а также всем
  системным вводом-выводом**: диалоги выбора папки/файла, открытие в
  приложении по умолчанию, безопасный для символических ссылок список каталога
  и шаблоны скриптов C++/Java), `FileSelection` (общее состояние навигации) и
  представления `TreeFilesInterface`/`ContentFolderInterface`, которые общаются
  только с фасадом (без собственных `system()`/`popen()`/`ShellExecute*` и
  `directory_iterator`).
  `FileSystemWatcher` сообщает о внешних изменениях (inotify) для повторного
  сканирования.
  **Перетаскивание** обрабатывает `SoltarEnCarpeta.h`, общий для обоих
  представлений: внутри сетки отпускание перемещает (с `Ctrl` — копирует), а на
  строку дерева — всегда перемещает (вырезать и вставить, без варианта
  копирования); при перемещении публикуется `ArchivosReubicados`, чтобы
  менеджер проектов переписал и сохранил ссылки сцены; сравнение этого
  префикса находится в `PathUtils::rutaBajo` и считает `/` и `\` одним
  разделителем в Windows, потому что обозреватель получает пути из
  `std::filesystem` с `\`, а сцена разрешает их с `/`. **Переименование по
  правому щелчку** (сетка и дерево) находится в `RenombrarElemento.h`: одно и то
  же модальное окно в обеих панелях и единый путь работы с диском, который,
  если изменение выполнено, публикует тот же `ArchivosReubicados`; тот, кто
  переименовывает, по-прежнему отвечает за свою навигацию (дерево переносит
  `rutaVisible` и раскрытие ветки по пути до повторного сканирования).
  `GestorDeArchivos::renombrar` тоже отказывается перезаписывать существующую
  цель (тот же критерий, что и при перемещении: допускается только ТОТ ЖЕ
  элемент, например при смене регистра); `GestorDeArchivos::mover` использует
  атомарный `rename` и переходит к копированию+удалению, только если цель на
  другом томе; он отказывается перезаписывать занятую цель и вкладывать папку
  саму в себя. При загрузке сцены `GameScene::loadScene` вызывает тот же модуль,
  чтобы исправить битые ссылки (ищет имя под корнем проекта): при единственном
  совпадении исправляет и сохраняет; при нескольких или ни одном —
  предупреждает в журнале и не гадает.
  То, что приходит **извне** проекта (перетаскивание из системного проводника
  и вставка через `Ctrl+V` из системного буфера обмена), поступает через два
  контракта, `IServicioDrop` и `IServicioPortapapeles`, которые редактор
  внедряет в фасад: модуль файлов не знает ни системного API, ни GLFW.
  `ReceptorDropGlfw` ставит в очередь пути из drop (система передаёт их вне
  кадра GUI), а `PortapapelesSistema` читает их из буфера обмена платформы
  (`CF_HDROP` в Windows, `text/uri-list` в Linux), с чистыми парсерами в
  `PortapapelesParsers.h`. Правила импорта находятся в `ImportarArchivos.h`:
  копирование без перезаписи (генерируется уникальное имя), рекурсивное
  копирование папок, а неудача с одним источником не прерывает остальные.
- `SceneSelectedInterface` наблюдает за внедрённой сценой и передаёт операции
  редактирования `EditorController`. Для создания объектов использует
  `GameObjectFactory`.
- `SceneObjectTree` рисует дерево объектов (с перетаскиванием для смены родителя).
- `SettingsObjectInterface` инспектирует выбранный `GameObject` и
  создаёт/обновляет конкретные панели `Settings*` для каждого имеющегося
  компонента. Флажок **«Гизмо включено»** в `SettingsTransform`
  включает/выключает гизмо этого transform (объекта или смещения коллайдера)
  без снятия выделения.
- `SceneMenuBarInterface` предоставляет кнопки Отладки/Игры, а во время
  симуляции — Паузы/Reset/Завершения; переходы идут через оркестратор.
- `MenuGUI` — фасад пакета `MenusGUI` (главное меню): `MenuModel` (чистая
  логика) + `MenuView` (ImGui) + `StartMenuPresenter` (мост к движку). См.
  `src/GUI/MenusGUI/README.ru.md`.
- **GUI, адаптирующийся к разрешению:** базовый размер шрифта — 15 px, и
  `TemaEditor` масштабирует отступы, радиусы и шрифт по
  `EscalaInterfaz::vigente()` (масштаб монитора или тот, что пользователь
  задал в Параметрах). Изменение масштаба (параметр или
  `glfwSetWindowContentScaleCallback`) повторно применяется в `MainBucle` до
  `ImGui::NewFrame()`. Правило для нового кода: никакие размеры GUI не задаются
  в фиксированных пикселях; пишется `Ui::px(n)` (из `GUI/Tema/Escala.h`),
  выражающий `n` относительно базового шрифта 13 px, или используются
  `GetFrameHeight()`/`GetContentRegionAvail()`.

### Тексты и языки

Все тексты, которые показывает движок, находятся в одном файле,
`src/Localizacion/Textos.inc`, в **позиционном** формате:

- В файле по одному блоку на язык. Каждый блок начинается с
  `IDIOMA(номер, "код", "название")`, номера идут по порядку: `0` — испанский
  (базовый язык), `1` — английский, `2` — португальский (бразильский), `3` —
  русский, `4` — немецкий и `5` — японский. Название пишется на самом языке
  (`"Español"`, `"Русский"`, `"日本語"`): именно его показывает выпадающий
  список.
- Во всех блоках одни и те же **N** текстов в одном порядке
  (`Localizacion::kCantidadTextos`). N — расстояние между одним языком и
  следующим.
- Текст в позиции `i` языка `n` находится по индексу `n * N + i` единой
  таблицы. Код запрашивает его через
  `Localizacion::texto(numeroIdioma, Texto::Nombre)`; `Texto::Nombre` — это
  позиция `i`, сгенерированная из блока 0, поэтому никто не пишет «голые»
  числа.
- Компилятор проверяет (`static_assert`), что языки пронумерованы по порядку и
  что в каждом блоке те же тексты на тех же позициях: пропущенный или
  смещённый текст не компилируется.
- Пустой текст (`""`) в каком-либо языке показывает текст языка 0.
  Несуществующий номер языка использует язык 0.
- Конфигурация хранит **код** (`"es"`, `"en"`), а не номер или название, поэтому
  перестановка или переименование языков не ломают сохранённое. Старые значения
  (`"Espanol"` без ñ, `"English"`) переносятся при загрузке.
- Добавить текст: строка `TEXTO(Nombre, "...")` в **каждом** блоке на той же
  позиции. Добавить язык: `ExtractorTextosCpp --nuevo-idioma <код> <название>`
  добавляет блок в конец с пустыми текстами, а `--traducciones <json> --bloque N`
  загружает их; язык сам появляется в списке. `idiomas-tests` падает, если
  остались непереведённые тексты (`Localizacion::textosSinTraducir`) или если
  для символа нет глифа в шрифтах из `Fuentes/`.
- Для ImGui `Localizacion::etiqueta(Texto::X)` формирует `"<текст>###X"`: ID не
  меняется при смене языка. Модальные окна переводят заголовок и сохраняют
  постоянный ID (`"###DialogoRenombrar"`); их `OpenPopup` использует тот же ID.
- Текущий язык редактора: его задают `main` при запуске и `MainGUI` при смене
  языка (`Localizacion::fijarIdiomaActual`); окна читают его через
  `Localizacion::tr(Texto::X)` и меняются сразу.
- Правила написания: файл в UTF-8, тексты пишутся по правилам орфографии
  (ударения, ñ, `¿?`, кириллица, кана и кандзи; их рисует шрифт Noto, который
  загружает `FuentesEditor`, а MSVC компилирует с `/utf-8`). В испанском
  используется voseo («Escribí», «Seleccioná») и заглавная только первая буква
  («Eliminar carpeta»); в английском тоже («Delete folder»). Всегда целые
  фразы: никаких «del %s» с отдельным словом, потому что другой язык строит
  фразу иначе. В португальском, русском и немецком используется вежливое
  обращение; в японском — вежливая форма (desu/masu) и полноширинная
  пунктуация. Переводы сохраняют те же спецификаторы `%` в том же порядке (это
  проверяют инструмент и `idiomas-tests`).
- Инструмент: тексты переносятся из кода в `Textos.inc` с помощью
  `ExtractorTextosCpp` (отдельный репозиторий, `TheOpenTool`).

Состояние: любой текст, который редактор передаёт напрямую в ImGui, берётся из
`Textos.inc` (стартовое меню, строка меню, иерархия, обозреватель, инспектор,
строка состояния, экспорт, частицы, терминал, камеры). Списки выпадающих меню
собираются из `Texto` и переводятся при отрисовке. Имена компонентов (меню
«Добавить компонент» и заголовки инспектора) и грани skybox — тоже. Намеренно
не переводятся сообщения API инспекции и журналов.

Заголовки окон: каждое окно сохраняет внутреннее имя (`WindowNames::Settings`),
которое служит ключом сохранённого состояния, дока и модов. `ImGui::Begin`
получает `WindowNames::titulo(nombre)`, который формирует
`"Inspector###Settings"`: ImGui вычисляет ID только по части начиная с `###`,
поэтому смена языка не создаёт новое окно и не сдвигает его. Док ищет и
закрепляет окна через `WindowNames::idImGui(nombre)` (`"###Settings"`). При
переходе на эту схему сохранённый `imgui.ini` (где ID был `"Settings"`) один раз
перестаёт совпадать, и окна возвращаются на места по умолчанию.

### Сохранение

- `SceneSerializer` единолично отвечает за файл `BBDDObjetos.txt` и отдельные
  файлы `.db`. Сохраняет в прямом порядке: записывает двоичный файл каждого
  объекта и регистрирует путь; вставляет `=>`, чтобы открыть блок потомков, и
  `<=`, чтобы закрыть его.
- Загрузка восстанавливает сцену **рекурсивно** (`loadPreOrder` с просмотром
  маркеров вперёд), восстанавливая родителей и потомков; каждый объект
  вставляется прямо в `SceneRegistry` через `EditorController`. Индекс
  открывается в **двоичном** режиме (`seekg(tellg())` при просмотре вперёд
  ненадёжен в текстовом режиме с CRLF, см. `DocuTecnicoBugs.ru.md` §7), и каждая
  строка проверяется по строгому шаблону `ObjectN<целое>.db`: то, что не
  подходит, — или потомок с id 0, который прочитал бы `ObjectN0.db`, двоичный
  файл корня, — пропускается с предупреждением.
- `Binario` инкапсулирует двоичные потоки, используемые сущностями.
- `GameObject::saveEntity/loadEntity` координирует собственную двоичную
  сериализацию (глобальные и локальные атрибуты, компоненты).
- Конфигурация редактора хранится в JSON с **единым источником истины**:
  `Configuracion/ConfigPersistence.{h,cpp}` (чистый JSON, без состояния) поверх
  `Configuracion/ProjectPaths.{h,cpp}` (пути), а `EditorConfig.{h,cpp}` —
  стабильный фасад, предоставляющий `datos()` и `cargar*/guardar*` для main,
  сцен и тестов. **Жизненный цикл проектов** (`asegurarEstructuraProyecto`,
  `asegurarEstructuraBase`, `renombrarProyecto`, `eliminarProyecto`) в
  EditorConfig не реализован: это **делегирование в `ProjectManager`** —
  единственного владельца CRUD, миграций старой структуры и запасных вариантов
  копирования между устройствами (миграция переносит в `Proyects/` отдельные
  папки из корня данных; зарезервированные папки движка — `Proyects`,
  `Configuraciones`, `Exportaciones`, `Mods`, `cache` (кэш модов), `logs` и
  другие — исключаются через `ProjectPaths::esReservado`). Правило того, какой
  проект открыт при запуске (меню, если нет `--proyecto`, и первый ли это
  запуск), изолировано, без работы с диском и UI, в
  `Configuracion/ProyectoInicial.h`. Оркестровка всего процесса работы с
  проектами поверх этого фасада (что делать при запуске, входе, сохранении,
  переименовании, удалении, экспорте и какой `imgui.ini` действует) находится в
  `Proyectos/GestorDeProyectos` (вынесено из `main.cpp`). Сохраняются два
  файла рядом с двоичным (Linux и Windows), и каждое поле попадает в один или
  другой в зависимости от того, настройка ли это машины или открытого
  проекта:
  `<directorioEjecutable>/FunshiEngine-DATA/Configuraciones/Configuracion.json`
  (**общая**: последний проект, язык (код `es`/`en`), чувствительность камеры,
  чувствительность перемещения и профиль внешнего вида) и
  `Proyects/<проект>/Memory/ConfiguracionProyecto.json` (**для проекта**:
  операция и система координат гизмо, окно камер, открытость окон `GUIManager`
  и активная камера по id).

Устойчиво к отсутствующим или повреждённым файлам: значения по умолчанию
  находятся в `EditorConfig.h`/`ConfigPersistence.h`.
  Корень `FunshiEngine-DATA` не всегда
  `<directorioEjecutable>/FunshiEngine-DATA`: `ProjectPaths::directorioBase()`
  определяет его, проверяя возможность записи, а если записать нельзя,
  переходит к папке данных пользователя (`%APPDATA%` в Windows,
  `$XDG_DATA_HOME` или `~/.local/share` в Linux). См. «Определение корня данных»
  ниже.
  - **Атомарная запись**: `ConfigPersistence::escribirJson` пишет в
    `<файл>.tmp` и переименовывает поверх; прерывание на середине записи не
    оставляет обрезанный JSON или брошенные временные файлы.
  - **Отложенное сохранение общей конфигурации**:
    `EditorConfig::solicitarGuardadoGeneral` ставит в очередь изменения из
    Параметров, а `volcarGuardadoGeneral()` (main вызывает его раз за кадр)
    пишет не чаще одного раза за `kIntervaloEscritura` (250 мс);
    `guardarGeneral()` (Ctrl+S, выход, сброс) сбрасывает ожидающее без
    ожидания.
  - Раскладка `imgui.ini` тоже сохраняется рядом с проектом (не в CWD).
- `Proyects/<проект>/Memory/Rendimiento.json`: переключатели производительности игры (профиль, отрисовка, качество, тени и физика), редактируются в окне **Производительность проекта**. `Configuracion/ConfigRendimiento.h` (без GL, только заголовок) читает и атомарно записывает его, ограничивает каждое значение диапазоном и сохраняет неизвестные ключи. Редактор загружает его при открытии проекта, а экспортированная игра — из `Data/Rendimiento.json` (экспортёры для ПК и Android копируют его). Без файла значения воспроизводят обычное поведение. Остальной движок читает его через `ConfigRendimiento::actual()`. Отсечение задних граней (`dibujado.descarteCarasTraseras`): `MeshRendererDibujo` включает `GL_CULL_FACE` для каждой отрисовки, кроме двусторонних материалов (`IMaterial::esDobleCara()`, сохраняется как Material v4 `FMtD`; без этого по-прежнему пишется v3 `FMtC`), и меняет лицевую сторону при отрицательном масштабе. `ProjectManager` создаёт новые проекты с включённым отсечением, а `AssimpMeshLoader` предупреждает, если у модели вывернута большая часть граней (`Mesh::proporcionCarasInvertidas()`). С `dibujado.ordenarObjetos` проход сцены собирает видимые сетки и сортирует их через `Rendering::ordenarDibujos` (`Rendering/Escena/OrdenDibujo`): непрозрачные — по полосе расстояния, материалу и от ближних к дальним; прозрачные — в конце, от дальних к ближним; отладочные маркеры рисуются после. Всегда, без переключателя: `ShaderProgram` не загружает повторно uniform, у которого уже это значение (только пока программа активна), а непрозрачная область, не доходящая до затухания горизонта, рисуется без смешивания. При `dibujado.instanciado` и если у бэкенда есть `glDrawElementsInstanced` (`IRenderBackend::soportaInstanciado()`), `Rendering::agruparInstancias` объединяет непрозрачные копии без костей с одной сеткой, одной подписью материала (`mezclarFirmaMaterial`: значения, а не указатели) и одним знаком определителя; каждая группа рисуется через `drawMeshInstanced` (матрицы в атрибутах 7-10, `uInstanciado` в шейдере сеток). `PasadaSombras` строит подпись для каждой карты (`Rendering/Sombras/CacheSombras`: матрицы источника, текстура и разрешение карты, каждая сетка и террейн, касающиеся его объёма; при террейне ещё и камера) и при `sombras.estaticasCacheadas` не перерисовывает слот, если подпись совпадает с последней полной отрисовкой; объект с костями делает подпись недействительной. При `calidad.lod` и `calidad.lodAutomatico` `Rendering/Mallas/NivelesDetalle` (meshoptimizer, закреплённые границы) строит уровни индексов поверх тех же вершин; `MeshRenderer::obtenerGpu` загружает их в тот же EBO после индексов сетки (`MeshGPU::fijarIndicesBase`), а проход сцены выбирает уровень через `DescarteObjetos::fraccionPantalla` и `elegirNivelDetalle` (он же входит в ключ инстансинга).
- Папка проекта: `Proyects/<проект>/` с `Memory/` (сцена, конфигурация проекта и
  `imgui.ini`) и корнем ресурсов `src<проект>/` (сетки, текстуры, материалы и
  папки ресурсов, которые создаёт пользователь: профили эффектов, созданные в
  окне эффектов, попадают в `src<проект>/Particulas/`, а префабы — в
  `src<проект>/Prefabs/`). Эти пути берутся из `ProjectPaths` (`directorioSrc`,
  `directorioScripts`), в том числе для экспортёра самостоятельной игры,
  который запрашивает их там через `Exportador/RutasExportacion.h` (чистая
  логика, только заголовок), а не составляет из папки проекта: при ручном
  составлении копирование молча пропускалось, и экспортированная игра
  получалась без звуков, без скриптов пользователя и без конфигурации.
- Движок создаёт только `Memory/`, `src<проект>/` и свою общую папку `Mods/`:
  папки ресурсов (`Sonidos/`, `Scripts/`, `Mods/` проекта) пользователь создаёт
  в обозревателе. На ресурсы ссылаются по пути, поэтому ни один не зависит от
  конкретной папки.
- Известное ограничение: у двоичной сериализации **частичное** версионирование
  (у нескольких компонентов есть магическое число и версия, а сцена строго
  проверяет индекс, но нет общего версионирования по типам компонентов и
  формальной проверки размеров): изменение структуры атрибутов компонента без
  версии по-прежнему делает сохранённые сцены недействительными.

### Динамические скрипты

- `Script` (компонент) управляет жизненным циклом модуля и сохраняет значения
  полей (`SerializeField`) в двоичной сериализации сцены.
- `ScriptRuntime` регистрирует бэкенды по расширению, компилирует/загружает
  исходник и выполняет горячую перезагрузку, сравнивая дату изменения
  (сохраняет значения и заново подставляет их по имени поля).
- `IScriptBehaviour` задаёт интерфейс: `onStart`/`onUpdate`/`onStop` и
  `camposReflejados()`; движок внедряет таблицу
  `MotorScript::ApiScriptGameObject` (имя, полный transform с getter поворота и
  масштаба, журнал и управление горизонтальным движением/прыжком через
  `RigidBody`) и таблицу `MotorScript::ScriptServices` (звук и музыка по пути,
  поиск объектов по имени, id или метке и опрос клавиатуры через
  `InputScripts`; их внедряет `GameScene` при запуске симуляции), чтобы скрипт
  не компоновался с движком. Обе таблицы версионируются по принципу
  APPEND-ONLY с полем `version` в конце для проверок во время выполнения.
  Положения в API transform — локальные. При завершении GameScene сохраняет
  сервисы до окончания `onStop`, останавливает звуки, запущенные скриптами, и
  затем отключает контекст, не затрагивая владение звуком у компонентов.
  `InputScripts` предоставляет фронты клавиатуры и смещение мыши в пикселях за
  текущий кадр.
-   `BehaviourReflection` реализует отражение через макросы (`REFLECT_INICIO`,
  `CAMPO`, `ARRAY`, `GRUPO`, `GRUPOS`, `COMPONENTE`, `FIN`), преобразование
  типизированных значений и самоописывающую двоичную сериализацию полей.
- Ссылка на компонент другого объекта (`TagTipo::Componente`, макрос
  `REFLECT_COMPONENTE(campo, "Tipo")`) сериализуется по **имени
  объекта-владельца**. Движок разрешает её двумя точками расширения, которые
  внедряет `GameScene` (`fijarResolverComponentes`): имя+тип → указатель и
  указатель → имя владельца.
- API охватывает физические свойства (масса, гравитация для тела, трение,
  блокировки), общую гравитацию и управление объектами
  (создание/клонирование/удаление, добавление коллайдера и тела) с очередью,
  отложенной до конца кадра; `ClonadorObjetos` (глубокое копирование через цикл
  сериализации) используют и скрипты, и Ctrl+C/V редактора
  (`EditorController::duplicarObjeto`).
- `BackendCpp` компилирует `.cpp` в `.so`/`.dll` настроенным компилятором и
  загружает через `dlopen`/`LoadLibrary`; `BackendJava` (необязательный,
  `-DFUNSHI_JAVA=ON`) компилирует через `javac` и выполняет на JVM,
  загружаемой динамически через JNI. Java получает те же функции объектов и
  сервисы сцены через нативные функции `Nativo`, не компонуясь напрямую с
  модулями. Кэши C++ и Java учитывают версию среды выполнения скриптов, поэтому
  изменение API/среды перекомпилирует исходники, а двоичная ABI между версиями
  движка не предлагается.
  Выбор Java-тулчейна находится в `Behaviour/Backends/ResolucionJdk.h` — это
  чистый код (без JNI, чтобы его можно было проверить тестом без окна): он
  перебирает корни-кандидаты в фиксированном порядке и **сопоставляет**
  `libjvm` и `javac` из одного корня, чтобы `.class` компилировался тем же JDK,
  который его выполняет (при двух разных тулчейнах `javac` новее JVM даёт
  `UnsupportedClassVersionError`, о котором движок сообщал как «класс не
  найден»). `FUNSHI_LIBJVM` и `JAVAC` по-прежнему главнее поиска; если в
  выбранном корне нет `javac` (это JRE), другой компилятор не ищется.
  Библиотека, которую даёт `FindJNI`, встраивается как путь к **файлу**, а не
  как корень: она обрабатывается отдельно и только если этот файл есть на
  машине, потому что при передаче через список корней она всегда отбрасывалась
  (искался `<файл>/lib/server/libjvm.so`). Текст, пересекающий границу JNI
  (`NewStringUTF`), преобразуется в UTF-8 через
  `std::filesystem::path::u8string`, который в Windows переводит родную
  кодировку ANSI в UTF-8; пути, передаваемые в `JavaVMOption` и
  `Proceso::ejecutar`, намеренно оставлены узкими, потому что эти API
  используют родную кодировку.
  Флаги компиляции скрипта находятся в
  `Behaviour/Backends/ComandoCompilacionCpp.h` и соблюдают тот же контракт CRT,
  что и движок (`/MD` или `/MDd` в зависимости от конфигурации, плюс `/EHsc`):
  отражение пересекает границу `.dll` с объектами STL, которые один модуль
  выделяет, а другой освобождает, поэтому другая CRT (например, статическая
  `/MT`) разделяет кучи и портит память.
- Редактор (`SettingsScript`) рисует отражённые поля (скаляры, массивы,
  группы, ссылки на `GameObject` и на компоненты вроде `InterfaceComponent`,
  назначаемые перетаскиванием из их инспектора) и запускает перекомпиляцию.
- Какой компилятор вызывать, решает `BackendCpp::compilador()` по тому же
  принципу, что и остальное: `FUNSHI_CXX` из окружения, если задан (всегда
  главнее), значение, встроенное CMake, **только если оно существует на
  диске** — встроенный путь принадлежит машине, где шла сборка, а на машине
  пользователя его нет, — а иначе `cl` из PATH, если на машине есть набор
  инструментов MSVC, или `g++` на остальных платформах. Окружение MSVC берётся
  из `vcvars64EnRaices`, который ищет `vcvars64.bat` на два уровня ниже корней
  Visual Studio (`<корень>/<год>/<редакция>`, а также Build Tools,
  расположенные так же); при наличии Visual Studio вызывается просто `cl`,
  потому что окружение vcvars само добавляет его в PATH, и движок не привязан к
  установленной версии. Оба решения оформлены как чистые функции в
  `ComandoCompilacionCpp.h` (`elegirCompilador` и `vcvars64EnRaices`, последняя
  получает корни параметром), чтобы их можно было тестировать с фиктивными
  путями, не завися от Windows.
- Заголовки, которые скрипт подключает при компиляции
  (`Behaviour/IScriptBehaviour.h` и три, которые он тянет), находит
  `RutaCabecerasScript`: движок получает папку исходников через
  `FUNSHI_SRC_DIR`, которую пакет оставляет как относительное имя `include`, а
  редактор разрешает относительно папки исполняемого файла (сборка для
  разработки подменяет его абсолютным путём к рабочей копии). Без этой папки
  бэкенд предупреждает до вызова компилятора, а не даёт ему упасть с
  несуществующим `-I`.

### Веб-интерфейсы игры

Графические интерфейсы игр (HUD) пишутся на HTML/CSS/JS и монтируются на
встроенный веб-движок. Подсистема находится в `src/WebUI/` и следует шаблону
Strategy + реестр, как бэкенды звука и скриптов:

- `InterfaceComponent` хранит только путь к `.html` (с размещением: привязка,
  смещение, размер и `z`); веб-движок сам разрешает относительные ресурсы (CSS,
  JS, изображения).
- `IWebUIBackend` — контракт веб-движка: `ejecutarSubproceso` (роль
  подпроцесса веб-движка, раньше всего в `main`), `inicializar` (запуск раз на
  процесс, когда GL готов), `bombear` (цикл сообщений на каждом кадре),
  `cargar`, `redimensionar`, `actualizar`, `establecerEstado` (передаёт
  странице состояние JSON), `leerSalida` (собирает `FunshiUI.salida`),
  `render` (возвращает дескриптор текстуры для ImGui), нейтральный ввод (мышь
  через `BotonRatonWebUI`, колесо, клавиатура по коду GLFW и фокус),
  `descargar` и `apagar`. Ни у одного из этих методов нет поведения по
  умолчанию: каждый бэкенд объявляет их сам, поэтому неполный бэкенд не
  компилируется, а не наследует молчание, которого движок не замечает.
- `WebUIRuntime` — фасад диспетчеризации: хранит реестр бэкендов и выбирает
  активный (по конфигурации, с переходом на нулевой при неизвестном имени).
  Предоставляет общий цикл (`ejecutarSubproceso`, `inicializar`, `bombear`,
  `apagar`, которые вызывают `main.cpp` и `main_juego.cpp`) и переадресует цикл
  каждого вида активному бэкенду. Это единственная дверь, которой пользуется
  остальной движок.
- `BackendNullWebUI` выполняет весь цикл без веб-движка и GL — для тестов без
  окна и CI.
- `BackendCefWebUI` — настоящий бэкенд на CEF 154 (Chromium): одно окно вне
  экрана (OSR) на вид, растровое изображение BGRA в текстуру через
  `updateTexture2D`, вывод JS через маркер в `console.log`, клавиатура через
  таблицу GLFW→VK. Он находится в собственной единице C++20 (`BackendCef.cpp`,
  pimpl, заголовков CEF больше нигде нет) и компилируется только с
  `-DFUNSHI_CEF=ON` (требует `-DFUNSHI_WEBUI=ON`); CMake скачивает закреплённый
  дистрибутив в каталог сборки и копирует среду выполнения рядом с двоичным
  файлом. Без CEF среда выполнения переходит на нулевой бэкенд.
- `EstadoInterfaces` хранит для каждого живого интерфейса два дерева JSON:
  **состояние**, которое движок передаёт странице, и **вывод**, который
  страница возвращает. С ними работают по путям в стиле JSON Pointer. Это
  чистая логика (pimpl + nlohmann), без GL и бэкенда, и скрипты управляют ею
  через таблицу сервисов.
- `VistasWebUI` управляет живыми видами сцены (по одному на активный
  интерфейс): регистрирует их, перезагружает при смене пути к `.html` или при
  изменении файла на диске (отметка `mtime`, шаблон `cambioElFuente` из
  скриптов), меняет размер, передаёт ожидающее состояние, собирает вывод,
  продвигает и удаляет те, что перестали быть активными.
- `GameScene` собирает активные интерфейсы (`InterfacesJuego`), синхронизирует
  `VistasWebUI` с размером игровой области и её `EstadoInterfaces` и рисует
  каждый вид с его текстурой через *draw list* ImGui, соблюдая порядок по `z`.
  В редакторе он ещё рисует закрепляемое окно `Вид интерфейса` с видом
  выбранного интерфейса (предпросмотр + локальный ввод с фокусом при
  наведении).

---

## 5. Внешние зависимости

| Зависимость | Назначение | Подключение |
|---|---|---|
| GLFW | Окно, контекст OpenGL и события ввода | `find_package(glfw3)` |
| OpenGL 3.3 core | Отрисовка (шейдеры, VBO/VAO, FBO) через `GLFuncs` | `find_package(OpenGL)` (без GLU) |
| Bullet Physics | Физика и столкновения (btDiscreteDynamicsWorld) | `find_package(Bullet)` с откатом на классические цели. Собирается **без RTTI** (vcpkg ставит `bullet3` с `USE_MSVC_DISABLE_RTTI=ON`), поэтому формы распознаются по их «shape type» (`TiposShapeBullet`) и никогда через `dynamic_cast`. |
| Assimp | Загрузка 3D-моделей (необязательно, через `USE_ASSIMP`) | `find_package(assimp)` |
| GLM | Математика для Transform и камер (`GLM_ENABLE_EXPERIMENTAL`) | Использует `External/glm`, если есть; иначе системный `find_package(glm)` |
| nlohmann/json | `EditorConfig` (сохранение конфигурации) | Включён в `External/nlohmann` |
| Dear ImGui | Интерфейс редактора | Встроен в `src/ImGui/` |
| ImGuizmo | Гизмо преобразований | Встроен в `FunshiEngineGL/ImGuizmo/` |
| ncurses / X11 | Компоновка в Linux | `find_package(Curses)` + X11/Xrandr/Xi |

В Windows дополнительно компонуются `opengl32` и `dbghelp` (трассировки стека
`RuntimeException`). `glu32` больше не компонуется: без немедленного режима
никакие `glu*` не используются.

---

## 6. Организация кода

Общее правило — пара `.h`/`.cpp` на класс. Исключения:

- Обобщённые структуры данных, которые должны быть только в заголовках для инстанцирования шаблонов.
- Небольшие компоненты и некоторые интерфейсы GUI, частично встроенные из-за текущей связанности.
- Сторонние заголовки, сохраняющие исходную организацию.

### 6.1 Подпапки по модулям

Модули с большим числом файлов сгруппированы в подпапки по ответственности (ни
на одном уровне папок не лежит больше десятка отдельных файлов):

| Модуль | Подпапки |
|--------|-------------|
| `Objetos/Componentes/` | `Nucleo/` (Component, ComponentFactory, CatalogoComponentes), `Escena/` (Transform, CameraComponent, Light, Grid), `Render/` (Model, Material(es), резолверы, Color, Skybox, SpriteRenderer), `Audio/`, `Interfaz/` (InterfaceComponent, CanvasUI), `Juego2D/` (Tilemap, Animador2D), `Efectos/` (EmisorParticulas, EfectoPantalla), `Scripting/` (Script), `Colliders/`, `RigidBody/`, `Sombras/` |
| `Rendering/` | `Lineas/`, `Mallas/` (MeshGPU, MeshRenderer, DibujoModelo), `Cielo/`, `Render2D/` (Sprite, Tilemap, частицы, UI), `Escena/` (SceneRenderer, RenderTarget, ProyeccionCamara, DescarteObjetos), `Texturas/`, `Sombras/`, `Shaders/`, `Backend/`, `Preview/`, `Efectos/` (EfectosPantalla, PasadaEfectos, ResolucionEfectos, ReflexionUniforms, VistaPreviaEfecto, PlantillaEfecto), `Estadisticas/` (EstadisticasCuadro) |
| `Comandos/` | `Objetos/`, `Componentes/`, `Transform/` (`IComando.h` и `GestorComandos.h` в корне) |
| `Scenes/` | `Serializacion/`, `Editor/` (EditorController, GizmoController), `Registro/` (SceneRegistry), `Juego/` (InterfacesJuego, CameraFrameSafety, Canvas3D, PlanoCanvas); `GameScene` в корне |
| `Assets/` | `Mallas/`, `Imagenes/`, `Tiles/` (`AssetPath.h` и `AssetException.h` в корне) |
| `Mods/` | `Formato/` (ZIP, манифест, версия), `Carga/`, `Api/` |
| `FileManager/` | `Portapapeles/`, `Drop/`, `Procesos/` |
| `Particulas/` | `Perfil/` (чтение/запись профиля) |

### 6.2 Файлы, разделённые по размеру

Ни один собственный файл движка не превышает 450 строк (сторонние — ImGui,
miniaudio, stb, json, miniz, ImGuiColorTextEdit — остаются как есть).
Исключение — `Localizacion/Textos.inc`: это файл данных со всеми текстами, он
растёт с каждым языком, поэтому не делится. Большой класс распределяется по
нескольким единицам с общим префиксом и одной ответственностью у каждой,
например `GameScene.cpp`, `GameSceneSimulacion.cpp`, `GameSceneCamaras.cpp`,
`GameSceneGUI.cpp`, `GameSceneUpdate.cpp`, `GameSceneScripts.cpp` и
`GameSceneFrame.cpp`. Общее (подключения, константы, вспомогательные функции)
лежит во внутреннем заголовке `<Имя>Detalle.h`, который подключают только эти
единицы:

- вспомогательные функции без состояния остаются с внутренним связыванием (по
  копии на единицу);
- функции с собственным состоянием (локальные переменные `static`) и
  глобальные переменные исходной единицы имеют одно определение и объявлены
  `extern` во внутреннем заголовке;
- общие для единиц типы находятся в пространстве имён `<Имя>Detalle`.

Редактор стартует в `main.cpp` (`EjecutarMotor`), который создаёт объекты и
вызывает этапы из `MainArranque.cpp`, `MainGUI.cpp` и `MainBucle.cpp` с
`ContextoEditor` (см. `MainDetalle.h`).

`CMakeLists.txt` автоматически находит `.cpp` и `.h` в `src/` через
`GLOB_RECURSE CONFIGURE_DEPENDS`. Новые файлы реализации попадают в сборку без
ручного перечисления. Файлы ImGui собираются отдельно из `src/ImGui/`, а
ImGuizmo — из `ImGuizmo/` (вне `src/`).

Помимо исполняемого файла, проект определяет **пятьдесят одну целей тестов без
окна**, зарегистрированных в CTest (`scripts-java-tests` регистрируется только
с `-DFUNSHI_JAVA=ON`; двадцать семь из них существуют только с
`BUILD_ENGINE=ON` — `catalogo-componentes-tests`, `comandos-tests`,
`emisor-particulas-tests`, `escena-serializacion-tests`, `exportacion-tests`,
`iconos-componentes-tests`, `iluminacion-tests`, `inspeccion-escena-tests`,
`interface-component-tests`, `interfaces-juego-tests`,
`malla-regiones-tests`, `manifiesto-assets-tests`,
`materiales-regiones-tests`, `orquestador-estado-tests`, `prefab-tests`,
`preview-material-tests`, `primitivas3d-tests`, `scripts-java-tests`,
`serializacion-tests`, `shaders-tests`, `sombras-tests`, `tema-tests`, `widgets-tests`, `rotacion-euler-tests`,
`tilemap-tests`, `canvas-tests` и `webui-runtime-tests`; остальные двадцать
четыре собираются и с `BUILD_ENGINE=OFF`):

- `filemanager-tests` (190 в Linux; 181 в Windows с MinGW, 183 с MSVC):
  проверяет `GestorDeArchivos`/`FileManager`/`FileSystemWatcher` на временном
  проекте, без окон и графического стека; включает перетаскивание с явным
  сбросом кэша сетки в исходной и целевой папках, переименование по правому
  щелчку в представлениях обозревателя и создание папок (`CrearCarpeta`, общее
  для дерева и сетки: проверяет имя, предупреждает о повторе, не закрывая
  модальное окно, и увеличивает счётчик только один раз). А также чистую
  логику `SelectorArchivoCubemap` (фильтр расширений кубической карты и
  предупреждение о недостающих гранях или разных разрешениях), которая живёт
  вне отрисовки модального окна и поэтому проверяется здесь без создания
  контекста ImGui.
- `importar-proyecto-tests` (24): «Импортировать проект» из «Настроить проект».
  Распознаёт проект по папке или по `.fnep` (в том числе папку, переименованную
  вручную), отвергает то, что не является проектом, несуществующее и то, что
  уже есть в `Proyects/`; копия оставляет один `.fnep` с правильным именем, не
  трогает источник и не оставляет временную папку; при другом имени
  переименовывает `src<Имя>`; повторяющееся или недопустимое имя ничего не
  импортирует.
- `importar-archivos-tests` (45): импорт файлов извне проекта (перетащенных из
  системного проводника или вставленных через Ctrl+V): копия ничего не
  перезаписывает и создаёт уникальное имя (`a.txt` → `a (1).txt`), папки
  копируются рекурсивно, несуществующий источник даёт ошибку, не прерывая
  остальное, а парсеры буфера обмена проверяются как чистые функции
  (`text/uri-list` Linux с путями с пробелами и не-ASCII и блок `DROPFILES`
  Windows в ANSI и UTF-16 с преобразованием в UTF-8).
- `proceso-tests` (30): запуск процессов без оболочки `Proceso`: побайтовый
  круговой проход argv (двоичный файл перезапускает себя, скопированный в
  папку с пробелами, с «враждебными» аргументами), коды выхода, обрезка
  журнала, режим «дописывать в конец» (несколько этапов пишут в один файл, не
  затирая друг друга), `cwd`, дополнительное окружение, таблица `citar()` и,
  в Windows, «сырой» рецепт `cmd.exe` для сбора окружения vcvars.
- `configuracion-tests` (174): круговой проход JSON `EditorConfig` (общая и
  проектная, с `ConfigPersistence`/`ProjectPaths`), устойчивая загрузка при
  отсутствующих/повреждённых/неполных файлах, приоритет современных ключей над
  устаревшими `menu/*`, `restablecer`, атомарная запись и отложенное
  сохранение, правило начального проекта `ProyectoInicial::resolver`, цвета неба
  (сохраняются как есть — включая светлое небо — и ограничиваются только
  компоненты вне `[0, 1]`), сравнение префиксов `rutaBajo` (в Windows `/` и `\`
  равнозначны и регистр не учитывается; в Linux учитывается), и выбор корня
  данных (`ProjectPathsDetalle::elegirRaizDeDatos`: рядом с исполняемым файлом,
  если туда можно писать; иначе папка данных пользователя с переносом того, что
  уже было рядом с исполняемым файлом).
- `eventbus-tests` (17): подписка/публикация/отписка типизированного канала GUI.
- `menu-tests` (91): чистая логика меню (перевод, наблюдатель изменений — без
  уведомления при повторном применении того же внешнего вида — и сброс) и
  `Localizacion` (пронумерованные языки, позиция `numeroIdioma * N + texto`,
  откат к языку 0, перенос старых названий языков).
- `assetmanager-tests` (95): кэш сеток Flyweight (пути `AssetPath` с
  сохранением префиксов UNC и `\\?` при нормализации) и геометрия `Mesh` с
  `computeBounds`, `computeNormals` — включая режим `soloFaltantes` для
  ресурсов, где смешаны подсетки с нормалями и без, — и `computeTangents`;
  общий реестр с искусственным загрузчиком.
- `texturemanager-tests` (15): кэш изображений CPU по Flyweight (без
  графического стека).
- `estructuras-tests` (91): `ListaDE`, `ArbolEnlazado`, `PriorityListaDE`,
  `MinHeap`/`MaxHeap`, `ListMergeSort` и `ArbolBinarioEnlazado`; плюс контракт
  `Throwable` (сообщение доходит без изменений до того, кто перехватывает
  исключение как `std::exception`).
- `rendering-tests` (199): геометрия линий современного конвейера
  (`LineBuilder`): разворачивание каждого отрезка в quad, который расширяет
  шейдер, цвет по концам (затухание сетки), полилинии, рёбра с индексами вне
  диапазона и параллелепипед из 12 рёбер; плюс направляющая оси (`GuiaEje`):
  начало и направление в мировых координатах, локальное направление, повёрнутое
  вместе с объектом, нормализация с учётом масштаба, цвета осей, итоговый цвет,
  отличающий ось от сетки того же цвета без потери соглашения (X красная, Y
  зелёная, Z синяя) и непрозрачности, обрезка прямой до горизонта по
  3D-расстоянию до камеры, затухание по вершинам и защитные отказы (недопустимая
  ось, NaN/Inf, вырожденная ось, вырожденный горизонт, прямая за горизонтом);
  плюс затухание пола (`Difuminado`): начало, выводимое в постоянной пропорции
  из выбранного радиуса, ограниченный радиус (конечный, огромный, отрицательный
  и нулевой) и форма кривой, не зависящая от радиуса; плюс итоговые цвета
  градиентного неба (`Cielo`): оба края с учётом Ч/Б и темы; и идентичность
  кубической карты Skybox (`CacheCubemap`): ключ, который решает, когда снова
  загружать её на GPU, меняется, только если меняется путь или дата его
  изменения; а также какие подсказки рисует вид сцены при «Затенение | Каркас» и
  «Сетка | Гизмо» (`OpcionesVistaEscena`), и что в «Игре» их нет. Только CPU,
  без OpenGL.
- `scripts-tests` (173): отражение `SerializeField` (скаляры, массивы,
  вложенные группы и ссылки на компоненты через `REFLECT_COMPONENTE` с
  разрешением по имени объекта-владельца) и его двоичный круговой проход;
  контракт флагов, с которыми `BackendCpp` компилирует скрипты (CRT, `/EHsc`,
  семейство компилятора, ARGV, собранные без оболочки и перенаправлений);
  определение папки заголовков скрипта (`RutaCabecerasScript`: абсолютный путь
  рабочей копии или относительное имя `include`, разрешаемое относительно папки
  исполняемого файла в установленном приложении); обнаружение набора
  инструментов MSVC на машине пользователя (`vcvars64EnRaices` с корнями в
  параметре, чтобы проверять на фиктивном дереве: два уровня, где лежат Build
  Tools, и первый корень по приоритету) и выбор вызываемого компилятора
  (`elegirCompilador`: переопределение из окружения, встроенное значение только
  если оно есть на диске, `cl` из PATH при наличии набора инструментов, или
  `g++`); сбор окружения vcvars («сырой» рецепт `cmd`, парсер UTF-16, блок
  multi-sz); контракт проверки тулчейна (нулевое устройство `NUL`/`/dev/null`,
  открываемое запускателем, без `std::system`); сопоставление `libjvm` и `javac`
  из одного корня JDK (`ResolucionJdk` с переопределениями из окружения и
  выводом корня из пути библиотеки в структурах POSIX и Windows, проверкой, что
  передаваемый процессу компилятор исполняемый, и что встроенная CMake
  библиотека — это путь к файлу, а не корень — используется только если этот
  файл есть на машине, в крайнем случае) и соответствие требования JDK в
  установщике (который требует `jvm.dll` **и** `javac.exe`).
- `scripts-runtime-tests`: компилирует настоящий `.cpp` через `BackendCpp`,
  загружает его через `dlopen`/`LoadLibrary` и выполняет цикл + горячую
  перезагрузку, проверяет, что второй компонент на **том же** исходнике
  использует уже актуальный артефакт, а не компонует его заново, и что без
  заголовков движка бэкенд предупреждает собственным сообщением (SKIP 77 только
  если проверка компилятора сборки не прошла; с MSVC `BackendCpp` получает
  окружение набора инструментов из `vcvars64.bat`).
- `scripts-java-tests`: сквозная проверка бэкенда Java (JNI); только с `FUNSHI_JAVA=ON`.
- `model-serialization-tests` (16): двоичная сериализация компонента `Model`
  (путь с префиксом длины; регрессия аварийного дампа при загрузке сцен с
  длинными путями).
- `audio-tests` (25): `AudioEngine` с `NullAudioBackend` (контракт очереди
  команд: воспроизведение по пути, дескрипторы, постановка в очередь,
  остановка, громкость) и очередь музыки с фиктивным бэкендом (список треков по
  пути, их воспроизведение, шина, тишина, остановка и такт сцены).
- `interface-component-tests` (16): двоичная сериализация `InterfaceComponent`
  (путь к `.html` + размещение): круговой проход нового формата и чтение старого
  (только имя) без лишних байтов, которые сбили бы выравнивание остального
  объекта.
- `interfaz-ui-tests` (113): нативный игровой интерфейс (только CPU, работает и
  в сборке без движка): размещение виджетов по девяти привязкам и смещению,
  пересчёт раскладки при изменении размера экрана, поиск по идентификатору,
  смена текста и видимости, попадание мыши в виджет и фронт нажатия (щелчок
  отмечается только в том кадре, где произошёл), наложение (мышь получает
  верхний виджет) и невидимый виджет (не рисуется и не получает мышь).
  Также правка мышью: вписывание экрана в вид, перемещение, изменение размера
  от каждого края при неподвижном противоположном и перенос опорной точки без
  сдвига прямоугольника.
- `canvas-tests` (99): Canvas, собранный из иерархии: собираются только
  активные Canvas, которые не висят под другим; порядок отрисовки,
  прямоугольники и масштабирование под другое разрешение; кнопка с
  изображением и текстом; панели и изображения перекрывают мышь, а тексты
  нет; элементы добавляются только внутри Canvas.
  Также разрешённые элементы с прямоугольником родителя, самый внешний Canvas
  объекта и то, находится ли он внутри Canvas в режиме «Экран».
  Также плоскость режимов Камера и Мир, пересечение луча, порядок попаданий
  и перекрытие коллайдером `CubeCollider`.
- `atlas-tests` (26): SDF-атлас `AtlasFuente`: глифы ASCII, Latin-1 и €, замена
  на `?`, ширина текста, разбор UTF-8, перенос строк и геометрия панели и
  текста на плоскости.
- `barra-progreso-tests` (8): `BarraProgresoTexto` (формат полосы окна
  «Состояние» с ограничением при `hecha > total` и `total == 0`).
- `webui-runtime-tests` (57): `WebUIRuntime`, `VistasWebUI` и
  `EstadoInterfaces` на нулевом бэкенде: выбор бэкенда с откатом на нулевой
  при неизвестном имени, жизненный цикл вида без веб-движка
  (`cargar`→`actualizar`→`render`→`descargar`), менеджер видов сцены
  (регистрация, перезагрузка при смене пути `.html` или изменении файла на
  диске по `mtime`, изменение размера и удаление переставших быть активными),
  состояние интерфейса по путям JSON Pointer и обмен ожидающим/забытым
  состоянием в цикле видов.
- `shaders-tests` (35): препроцессор `#include` встроенного GLSL (включение
  вставляется на место; вложенные, несуществующее включение, цикл и предел
  вложенности дают аккуратную ошибку) и менеджер шейдеров (одна программа на
  имя, компилируется один раз и разделяется между запросившими).
- `sombras-tests` (91): матрица света (вид от источника и ортографическая
  проекция, с вырожденными случаями: свет без направления, недопустимые радиус
  или дальность), направленный свет, привязанный к сетке текселей, spot в
  перспективе, 6 граней кубической карты по соглашению OpenGL, компонент
  `Sombras` с его настройками и выбор отбрасывающих тени (лимит карт и порядок
  выбора).
- `musica-tests` (84): музыкальный проигрыватель с фиктивным бэкендом:
  упорядоченный список треков (по пути), воспроизведение, перекрёстное
  затухание (уходящий трек затихает, пока входящий нарастает), автоматический
  переход к следующему треку, когда текущий закончился или от него осталось
  только затухание, конец списка (с повтором или без), остановка с затуханием и
  без и громкость шины.
- `iluminacion-tests` (17): сбор источников света сцены (порядок обхода,
  данные из `Transform` каждого объекта и лимит слотов) и параллельность
  списка источников и списка владельцев: проход теней по индексу источника
  определяет, к какому свету относится каждая карта, поэтому списки не могут
  расходиться.
- `tema-tests` (39): `TemaEditor` (применение профиля `Apariencia`): акцент
  доходит до всех ролей ImGui, а режим Ч/Б делает палитру монохромной; масштаб
  интерфейса не накапливается при повторном применении и остаётся в пределах.
- `widgets-tests` (59): элементы управления Инспектора (`GUI/Widgets`): блок
  оставляет заголовок последним элементом, соблюдает начальное состояние, сужает
  правый край содержимого и не оставляет список отрисовки разделённым; подпись
  занимает 38 %, а векторы заканчиваются ровно у края.
  Также проверяются сегментированные группы (`anchoGrupo` совпадает с
  нарисованной шириной, без щелчка ничего не меняется), блок `hastaAbajo`,
  доходящий до низа без полосы прокрутки, и логика панелей: поиск без учёта
  регистра, значок объекта, «хлебные крошки» Содержимого и группировка Консоли.
- `rotacion-euler-tests` (30): преобразование вращения `Transform` (угол + ось) в
  градусы Эйлера и обратно со сравнением матриц, которые строит движок.
- `idiomas-tests` (25): шесть языков `Textos.inc` по порядку и со своими
  названиями, ни одного непереведённого текста, те же `%`, что и в языке 0, и
  глиф в Noto Sans / Noto Sans JP для каждого символа каждого текста.
- `comandos-tests` (77): отмена/повтор в редакторе (7 команд, цепочка из
  нескольких повторов, предел в 50 записей и описание применённой команды).
- `manifiesto-assets-tests` (37): манифест `SceneAssets.json` (круговой проход
  JSON сетки, текстур, скрипта и шести граней кубической карты, устойчивость к
  повреждённым манифестам и приоритет над `.db`).
- `mods-tests` (243): система модов `.fmod`: разбор и проверка
  `ManifiestoMod.json` (обязательные поля, `esquemaVersion`, `id` в формате
  `Автор.Имя`, `tipo` nativo), semver и диапазоны (`versionMotor`,
  `versionMin`), чтение манифеста из ZIP и извлечение с отказом от путей
  `../`/абсолютных (защита от zip-slip), и поиск в `Mods/` с топологическим
  порядком, обнаружением циклов, отказом от повторяющихся `id`, проверками
  зависимостей/конфликтов/версии движка, областью движка или проекта и отчётом в
  `RegistroDiagnosticos`. Тестовые `.fmod` создаются писателем miniz.
  Нативная загрузка проверяется на настоящих двоичных файлах: цели
  `mods-test-plugin-a/b` (разделяемые библиотеки, экспортирующие
  `funshi_mod_api`) и `mods-test-plugin-sin-simbolo` упаковываются как `.fmod`
  и действительно загружаются, покрывая извлечение в кэш, инициализацию,
  обратный порядок выгрузки и отказы (нет точки входа, нет двоичного файла в
  пакете, нет экспортированного символа). Реестр панелей и таблица сервисов
  покрыты отдельно: регистрация панелей (с ключом окна, уникальным для мода и
  панели), привязка к выполняющемуся моду, состояние открыто/закрыто для окна,
  удаление панелей при выгрузке мода, `version` по фиксированному смещению и
  передача запросов данных сцены внедрённому источнику.
- `orquestador-estado-tests`: переходы Отладки/Игры, пауза, потребляемый запрос
  Reset, завершение/Escape по состоянию, клавиши редактора и сочетания против
  ImGui.
- `escena-serializacion-tests` (358): полный круговой проход сцены (сохранение →
  перезагрузка → сохранение имени, id и иерархии), защита индекса сцены
  (повреждённые строки пропускаются с предупреждением, самоисправление потомков
  с id 0), открытие несуществующих файлов `Binario` с предупреждением без
  разрушительного `std::remove()`, переписывание ссылок при
  перемещении/переименовании (скрипт, сетка и текстура под перенесённым
  префиксом, остальные не тронуты), исправление битых ссылок при загрузке (одно
  совпадение имени под корнем → исправить; несколько или ни одного → не гадать и
  предупредить), разрешение компонента `Model` с мировой матрицей объекта и
  разделение структурного события (`ComponentStructureChanged`) и события
  свойства в шине сцены: правка поля не перестраивает панели инспектора, а
  добавление компонента создаёт только недостающий. Покрывает и смену родителя:
  мировая поза сохраняется переписыванием локальной как
  `inverse(родитель) × мир` (потомки не прыгают), физическое тело объекта
  обновляется, а локальная поза на диске остаётся согласованной. Проверяет и
  таблицу сервисов скриптов: музыка воспроизводится по пути (с подключённым
  звуковым движком и без), громкость шины и обнаружение применяются.
- `diagnostic-registry-tests` (32): `RegistroDiagnosticos`: регистрация
  диагностических событий (уровень, модуль, метка времени UTC), история JSONL с
  хранением и ограниченным чтением, дедупликация по ключу, дамп
  `RuntimeException` и журнал по проекту (смена файла перезагружает только этот
  журнал).
- `catalogo-componentes-tests` (52): единая таблица, задающая для каждого
  компонента его размерность (2D/3D), требования, создателя и панель: полные
  описатели без повторяющихся имён, `ComponentFactory`, создающий из каталога
  (с учётом префикса MSVC и псевдонима для обратной совместимости), неизвестные
  типы и невыполненные требования, возвращающие nullptr, а также фильтр по
  размерности и подменю.
- `tilemap-tests` (57): тайлсет JSON в стиле Tiled (разбор, геометрия сетки,
  флаг твёрдости тайла), слои и закраска по ячейкам, запекание сетки (одна
  сетка на tilemap, один quad на тайл), двоичный круговой проход и составная
  форма `TilemapCollider`.
- `interfaces-juego-tests` (9): сбор игровых интерфейсов (HUD):
  `InterfacesJuego::recolectarDeEscena` по списку объектов сцены (пустой или
  нулевой список без результатов, объекты без `InterfaceComponent` ничего не
  дают, сцена с несколькими интерфейсами возвращает ВСЕ, упорядоченные по z, а
  интерфейсы без пути или неактивные пропускаются, не прерывая обход).
- `prefab-tests` (103): система префабов: круговой проход сохранение →
  создание экземпляра с сохранением имени, метки, иерархии, компонентов и
  `Transform`, а также кэш `PrefabLibrary`, проверка повреждённых файлов и
  обновление как сканирование только для чтения (без папки `Prefabs/` ничего
  не создаётся); API скриптов `listarPrefabs` со стабильным хранилищем
  (действительно до следующего вызова).
- `particulas-perfil-tests` (38): писатель профилей эффектов (`EscritorPerfil`)
  и полный цикл до излучателя: круговой проход файл↔память поле за полем, отказ
  по тем же инвариантам, что и при загрузке, загрузка через `setRutaPerfil`
  (путь перетаскивания в инспекторе) и сохранение пути профиля в двоичной
  сериализации.
- `terminal-emulator-tests` (24): сетка VT `TerminalEmulator`: CR/LF,
  позиционирование и запрос курсора (`H`/`DSR`), последовательности SGR (цвет,
  жирный, фон) и стирание; CSI 1K с курсором в ожидании переноса, сетка сразу
  после изменения размера до размеров по умолчанию и альтернативный экран с
  изменением размера (восстановленный курсор ограничен).
- `terminal-session-tests` (14): настоящий ввод-вывод псевдотерминала
  (`forkpty` в POSIX, ConPTY в Windows): детерминированные отказы, запуск, эхо
  команды и её вывод через PTY, а также то, что `detener()` не зависает и не
  теряет вывод, выданный при закрытии (SKIP 77, если ConPTY недоступен).

**Двадцать пять** целей, существующих только с `BUILD_ENGINE=ON`, — это те, что
компонуются с `funshi_engine` (`comandos-tests`,
`escena-serializacion-tests`, `serializacion-tests`,
`catalogo-componentes-tests`, `tilemap-tests`, `interfaces-juego-tests`,
`prefab-tests`, `iluminacion-tests`, `exportacion-tests`,
`iconos-componentes-tests`, `malla-regiones-tests`,
`materiales-regiones-tests`, `preview-material-tests`, `primitivas3d-tests`,
`emisor-particulas-tests`, `inspeccion-escena-tests` и `canvas-tests`),
те, что требуют glm (`interface-component-tests`, `webui-runtime-tests`,
`shaders-tests` и `sombras-tests`), те, что компилируют исходники ImGui
(`tema-tests`), те, что используют только ядро диагностики
(`manifiesto-assets-tests` и `orquestador-estado-tests`), и бэкенд Java
(`scripts-java-tests`). Остальные компилируют свои исходники напрямую (в том
числе `barra-progreso-tests`) и работают и с `BUILD_ENGINE=OFF`: с движком
выполняется 47 наборов (49 зарегистрировано, два отключены), без него — 23 (24
зарегистрировано, один отключён).

Параметр `BUILD_ENGINE=OFF` собирает только тесты (полезно в CI и на
платформах без графических библиотек), а `ENABLE_ASAN` (по умолчанию ON в
Debug) включает ASan+UBSan в GCC/Clang.

---

## 7. Основной поток данных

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

## 8. Применённые шаблоны и текущие ограничения

| Шаблон | Текущее применение | Архитектурный эффект |
|---|---|---|
| RAII / явное владение | `unique_ptr` в `GameScene`, `SceneRegistry`, `GUIManager`, `FileManager`; коллайдеры и тела Bullet управляются `Collider`/`RigidBody` | Ясные владельцы и автоматическое освобождение. |
| Composite | N-арное дерево `GameObject` в `ArbolEnlazado` | Моделирует иерархию родитель-потомок и вложенные преобразования. |
| Registry / Repository | `SceneRegistry` | Централизует поиск, владение и операции со сценой. |
| Controller | `EditorController` | GUI не координирует изменения напрямую; физика регистрируется здесь. |
| Factory | `ComponentFactory`, `GameObjectFactory` | Сокращает конкретные `new` в GUI и сериализации. |
| Facade | `PhysicsEngine` (PIMPL) и `FileManager` | Скрывают Bullet и файловую систему за операциями предметной области. |
| Adapter | `BulletPhysicsAdapter` | Позволяет заменить физический бэкенд, не меняя `PhysicsEngine`. |
| Strategy | `IPhysicsBackend` | Контракт бэкенда, внедряемый через конструктор (с nullptr фасад можно собрать без мира). |
| MVP | Пакет `MenusGUI` (`MenuModel`/`MenuView`/`StartMenuPresenter`) | Тестируемая логика меню, не зависящая от ImGui/GLFW. |
| Observer | `EventBus` (на токенах) | Развязывает уведомления о сцене и выделении между подсистемами. |
| State | `ApplicationStateMachine` | Делает явными основные режимы приложения. |
| Flyweight / Cache | `AssetManager` (сетки) и `TextureManager` (изображения) | Ресурсы CPU, общие по пути (`AssetPath`), с внедряемым загрузчиком и освобождением по счётчику ссылок. |
| Service (внедрение) | `GestorShaders` (владелец программ) и `TextureManager` | Рендереры получают ресурсы через setter, а не ищут их сами: одна программа на имя, компилируется один раз и разделяется, а бэкенд рендера внедряется, а не находится через глобальную переменную. |

Бэкенд рендера (`IRenderBackend`) приходит **внедрённым** по пути от `main` к
сцене: `main` передаёт его `GameScene`, та — `SceneRenderer`, а оттуда — в
рендереры и ресурсы GPU (`MeshGPU`, `TextureGL`, `LineBatch` и `RenderTarget`,
которые получают его при создании). Так эти ресурсы не зависят от глобальной
переменной и могут тестироваться с фиктивным бэкендом. Глобальный
`activeBackend()` остаётся только там, где переход ещё не сделан (окно, запуск,
значки GUI, веб-бэкенд и отрисовка каркаса коллайдеров).

Ещё не реализовано:
- `Visitor` для расширяемых инспекторов (сейчас панели инспектора строятся
  через `dynamic_cast` для каждого типа компонента, а остальное покрывает
  декларативный каталог `CatalogoComponentes`).

### 8.1 Определение корня данных

Все данные пользователя (проекты, сцены, конфигурации, `imgui.ini`) находятся
под единым корнем `FunshiEngine-DATA`, и вся иерархия путей берётся из
`ProjectPaths::directorioBase()`. Эта функция **определяет** корень, а не
вычисляет его:

1. Начинает с `<directorioEjecutable>/FunshiEngine-DATA`, исторического
   расположения.
2. Проверяет, можно ли туда **писать**. Недостаточно, чтобы каталог существовал
   и читался: открывается и закрывается пробный файл, потому что в
   `C:\Program Files` папка читается, но процесс всё равно не может ничего в ней
   создать (её создал установщик с ACL `Program Files`; у исполняемого файла нет
   манифеста повышения прав).
3. Если нельзя, переходит к папке данных пользователя:
   `%APPDATA%\FunshiEngineGL` в Windows, `$XDG_DATA_HOME/FunshiEngineGL` или
   `~/.local/share/FunshiEngineGL` в Linux и macOS. Установщик Windows ставит
   программу для пользователя (`PrivilegesRequired=lowest`), поэтому при
   обычной установке пункт 2 выполняется и папка оказывается в
   `%LOCALAPPDATA%\Programs\FunshiEngineGL`: шаг 3 — страховка для копии в
   `Program Files`, папки только для чтения или движка, запущенного от имени
   администратора.
4. Если и пригодной папки пользователя нет, сохраняется исторический путь:
   лучше известный путь, который явно даёт сбой, чем движок без допустимых
   путей.

Решение кэшируется на процесс (это решение при запуске, а не при каждом вызове)
и доступно через `ProjectPaths::datosEnRutaDeUsuario()`,
`directorioBaseOriginal()` и `migrarDatosDesdeRutaOriginal()`. Последняя один
раз копирует то, что осталось по историческому пути, и только если цель пуста.

Почему это важно: без этого шага запись **молча** не удавалась (никто не
проверял результат `crearArchivo` и других), так что движок нормально читал, но
ничего не мог сохранить. Расхождение между прочитанным и тем, что якобы было
записано, рассинхронизировало дерево `SerializeField` скриптов и заканчивалось
`std::bad_variant_access` при открытии инспектора.

Пути к ресурсам внутри сцены сохраняются **относительно** корня ресурсов проекта
(`EditorConfig::relativizarRuta`) и делаются абсолютными при загрузке, поэтому
перенос корня не делает существующие сцены недействительными.

---

## 9. Замечания об архитектуре

- `SceneRegistry` устанавливает единственное владение через
  `std::vector<unique_ptr<GameObject>>`. GUI, выделение, физика и линейные
  представления хранят только невладеющие сырые ссылки.
- `PhysicsEngine` — фасад PIMPL с внедрённым бэкендом (`IPhysicsBackend`):
  заголовок не раскрывает Bullet, а фасад может существовать без мира (полезно
  для тестов и для редактора без симуляции). У контракта нет поведения по
  умолчанию: бэкенд объявляет передаваемые контакты и общую гравитацию, которой
  управляет, поэтому неполный бэкенд не компилируется.
- `GameScene` по-прежнему широкий координатор: в нём смешаны цикл кадра, GUI,
  физика, гизмо и состояние симуляции. Рендер уже вынесен в `SceneRenderer`
  (который рисует и предпросмотры); вынос `PhysicsSystem` и `ScriptSystem`
  облегчил бы остальное.
- `ApplicationStateMachine` делает состояния явными, а переходы идут через
  `OrquestadorEstadoGUI`, который решает, какой режим активен (`main.cpp` лишь
  отражает решение в сцене); устаревшие флаги UI (`menuActivo`) живут в
  `GameScene`.
- `EventBus` передаёт сырые `GameObject*`. Потребитель не должен хранить эти
  указатели после получения `ObjectDeleted`.
  `EditorController::deleteGameObject` публикует событие **до** уничтожения
  объекта, чтобы наблюдатели вовремя сбросили свои ссылки (исправление
  исторической ошибки use-after-free).
- Работа с гизмо приостанавливает `stepSimulation`, пока пользователь тянет, а
  физика идёт только в Отладке или Игре; синхронизация
  коллайдер↔rigidbody↔объект использует составную глобальную матрицу владельца,
  поэтому перемещение коллайдера не рассинхронизирует тело.
- Пути пользователя (`<directorioEjecutable>/FunshiEngine-DATA`)
  централизованы в `EditorConfig` для конфигурации и раскладки, а пути проекта —
  в `ProjectPaths` (единственный источник истины: `directorioSrc`,
  `directorioScripts` и остальное); `PathUtils.h` разделяет разделитель
  (`PATH_SEP`) и единое правило сравнения путей (`rutaBajo`/`esSeparadorPath`):
  в Windows `/` и `\` равнозначны, что и позволяет переписывать ссылки сцены,
  когда обозреватель даёт пути с `\`, а `ProjectPaths` строит свои с `/`.
- У двоичной сериализации **частичное** версионирование: у нескольких
  компонентов есть магическое число и версия (`RigidBody` v1/v2/v3,
  `InterfaceComponent`, `Animador2D`, `Tilemap`, `Prefab`), а сцена строго
  проверяет индекс, но нет общего версионирования по типам компонентов и
  формальной проверки размеров: изменение структуры атрибутов компонента без
  версии по-прежнему делает сохранённые сцены недействительными.
- `SettingsObjectInterface` и некоторые компоненты всё ещё подключают и
  создают конкретные детали; следующий шаг развязки — довести до конца
  использование `EditorController` и описателей компонентов.
- У рендерера единый конвейер: `MeshRenderer` (VBO/VAO + шейдеры) для сеток и
  пакет линий (GPU + шейдер ширины в пикселях) для сетки, маркеров и гизмо
  коллайдеров. Нет ни немедленного режима, ни фиксированного состояния:
  освещение передаётся как uniform, а преобразования — как uniform матриц,
  поэтому контекст — строгий OpenGL 3.3 core.
- Профиль core — **жёсткое требование**, а не предпочтение:
  `Ventana::initVentana` запрашивает его через `GLFW_OPENGL_CORE_PROFILE` +
  версия 3.3 + `GLFW_OPENGL_FORWARD_COMPAT`, и если `glfwCreateWindow` не
  срабатывает (драйвер без 3.3 core) или в `GLFuncs::init()` не хватает
  какой-то функции, запуск прерывается с сообщением в консоли, а не продолжается
  до сбоя при первой отрисовке (что выглядело бы как чёрный экран без
  объяснений). Реальное требование — GLSL 330, его и задают шейдеры
  (`layout in/out`).

---

## 10. Слои приложения

```text
Aplicación:      main.cpp, MiAPP, ApplicationStateMachine, GUIManager, EditorConfig
Dominio:         GameScene, SceneRegistry, EditorController, GameObject, Component,
                 EventBus, FileManager, LightSystem
Infraestructura: BulletPhysicsAdapter, OpenGL/GLFW (Ventana), Assimp (Modelos3D),
                 Binario/SceneSerializer, Script (dlopen/LoadLibrary), FileSystemWatcher
Dependencias:    ImGui, ImGuizmo, nlohmann/json, GLM (integradas o vendoriadas)
```

Ключевые связи:

```text
GUI → EditorController → SceneRegistry
                       └─ PhysicsEngine → IPhysicsBackend → BulletPhysicsAdapter → Bullet
                       └─ EventBus → suscriptores (SceneSelectedInterface, etc.)
Vistas del explorador → FileManager → GestorDeArchivos / FileSystemWatcher
SceneSerializer → SceneRegistry / EditorController
GameScene → coordina todos los subsistemas del frame
```

---

## 11. Тесты и CI

- `tests/FileManagerTests.cpp`: построение и повторное разрешение дерева файлов,
  операции предметной области (создание, переименование, копирование, удаление
  файла и папки, поиск) и `FileSystemWatcher` (обнаружение внешних изменений:
  inotify в Linux; на остальных — опрос mtime с начальным значением в
  конструкторе и внедряемым интервалом для тестов).
- `tests/EditorConfigTests.cpp`: круговой проход JSON (общая, проектная и
  устаревшая `menu/*`), устойчивость к отсутствующим/повреждённым/неполным
  файлам, атомарная запись (без брошенных временных файлов) и отложенное
  сохранение (`solicitarGuardadoGeneral`/`volcarGuardadoGeneral` с
  `kIntervaloEscritura`).
- `tests/AssetManagerTests.cpp` и `tests/TextureManagerTests.cpp`: кэши
  Flyweight с искусственным загрузчиком; проверяют нормализованные пути,
  совместное использование и жизненный цикл ресурсов.
- `tests/EstructurasTests.cpp`: набор тестов собственных структур. Покрывает
  регрессию `ListaDE::addFirst`, освобождение узлов в `remove`, удаление в
  `ArbolEnlazado` (лист, внутренний узел и корень), `PriorityListaDE`,
  упорядоченное извлечение из `MinHeap`/`MaxHeap`, устойчивость
  `ListMergeSort` и двоичное дерево (addLeft/addRight, childsOf, прямой обход
  RID, удаление листа и внутреннего узла).
- `tests/ModelSerializationTests.cpp`: двоичная сериализация компонента `Model`
  (путь с префиксом длины). Покрывает регрессию аварийного дампа при загрузке
  сцен: проверяет, что путь длиннее буфера чтения не сбивает поток, а также
  круговой проход короткого/длинного/пустого пути и обрезанные файлы.
- `tests/SceneSerializationTests.cpp`: полный круговой проход сцены
  (сохранение → перезагрузка → сохранение имени, id и иерархии), имя новых
  объектов по умолчанию (`GameObjectFactory` + `NombreUnico.h`, которое не может
  повторяться в дереве), сохранение с пустым деревом (пустой файл **с
  предупреждением в журнале**, никогда не молчаливое обрезание) и сообщение о
  сбоях открытия в `Binario` (без предварительного разрушительного
  `std::remove`, с возвращаемым `bool` и передачей в `saveEntity`/`loadEntity`).
  Проверяет также, что указатель на камеру, удалённую во время работы UI,
  сбрасывается до использования в гизмо. Это набор, которого не хватало: до
  него был только `ModelSerializationTests`, покрывающий компонент `Model` в
  отдельности.
- `tests/TemaEditorTests.cpp`: применение профиля `Apariencia` к стилю ImGui
  (`TemaEditor::aplicarEstilo`, только контекст ImGui, без графического стека).
  Покрывает регрессию «акцентный цвет доходит не до всего интерфейса»: с
  не синим акцентом проверяет, что **ни одна** роль палитры не сохраняет
  заводской синий Dear ImGui (`FrameBg` — поля и дорожка ползунка —,
  `Tab`/`TabDimmed`, `Border`/`Separator`, `TableHeaderBg`, `TextLink`,
  `DragDropTarget`), что акцент по умолчанию сохраняет прежний вид и
  прозрачности, что полупрозрачный акцент не гасит роли переднего плана (альфа
  профиля не участвует в теме), что двойное применение одного профиля
  идемпотентно и что чёрно-белый режим делает палитру монохромной. Покрывает и
  `EscalaInterfaz`: при масштабе 2 отступы удваиваются один раз, даже если стиль
  применяется дважды, автоматический выбор следует за монитором, значение
  ограничено [0.5, 4], а о каждом изменении сообщается один раз.
- `tests/WidgetsTests.cpp`: общие элементы управления Инспектора (`GUI/Widgets`),
  только с контекстом ImGui. Рисует целые кадры и проверяет, что после
  `comenzarCaja` последним элементом остаётся заголовок (к нему привязаны
  контекстное меню и перетаскивание), что блок открывается, закрывается или
  открывается принудительно согласно параметрам, что содержимое заканчивается с
  отступом от края (и во вложенных блоках) и после закрытия возвращается к краю
  окна, что список отрисовки не остаётся разделённым, что колонка значения
  начинается на 38 % ширины, что две строки векторов заканчиваются ровно у края и
  что оси X/Y/Z имеют разные цвета, а в чёрно-белом режиме — оттенки серого.
  Также проверяются сегментированные группы (`anchoGrupo` совпадает с
  нарисованной шириной, без щелчка ничего не меняется), блок `hastaAbajo`,
  доходящий до низа без полосы прокрутки, и логика панелей: поиск без учёта
  регистра, значок объекта, «хлебные крошки» Содержимого и группировка Консоли.
- `tests/RotacionEulerTests.cpp`: `RotacionEuler` (угол + ось ↔ градусы Эйлера
  Инспектора). Без вращения получается (0, 0, 0); главные оси дают ожидаемый угол;
  а для нескольких значений Эйлера путь туда и обратно даёт нормированную ось,
  кратчайший угол и ту же матрицу, что строит движок через `glm::rotate`.
- `tests/IdiomasTests.cpp`: языки редактора. Проверяет, что все шесть блоков на
  месте и по порядку (`es`, `en`, `pt`, `ru`, `de`, `ja`), что ни в одном нет
  пустых текстов, что у каждого перевода те же спецификаторы printf, что и в
  испанском (лишний `%s` ломает `Localizacion::formato`), и что в шрифтах из
  `Fuentes/` есть глиф для каждого символа, с контрольным символом (тайским),
  чтобы проверка глифов не возвращала всегда true.
- `tests/ComandosTests.cpp`: 8 команд редактора (`CrearObjetoComando`,
  `BorrarObjetoComando`, `ReparentarComando`, `TransformComando`,
  `AgregarComponenteComando`, `QuitarComponenteComando`,
  `LimpiarEscenaComando`, `DuplicarObjetoComando`) с отменой/повтором, цепочка
  из нескольких повторов, предел истории, описание, которое история возвращает
  для сообщения в строке состояния, и регистрация физических тел при
  удалении/дублировании/добавлении/удалении компонентов.
- `tests/IconosComponentesTests.cpp`: каталог компонентов — единственный
  источник значка каждого типа. Набор проверяет, что каждый компонент объявляет
  значок, что изображение есть на диске, что правило находит его по имени типа,
  по псевдониму («Camera») и с префиксом, который добавляет MSVC («class
  Transform»), и что для неизвестного типа значок не возвращается.
- `tests/MallaRegionesTests.cpp`: файл с несколькими материалами (`.obj` с двумя
  `usemtl`) даёт по области на материал: непрерывный диапазон индексов с именем
  материала. Набор записывает `.obj` и его `.mtl` во временную папку, загружает
  их настоящим импортёром и проверяет, что области идут по порядку, без пропусков
  и покрывают все индексы.
- `tests/MaterialesRegionesTests.cpp`: компонент `Materiales` (по области на
  каждую часть сетки с её материалом) и резолвер, решающий, какой материал
  рисовать в каждой области: материал области, единый материал объекта или
  никакой. Набор проверяет добавление и удаление областей, синхронизацию с
  объявленными в модели, двоичный круговой проход (с материалом каждой области
  внутри) и три ответа резолвера.

- `tests/ExportacionTests.cpp`: диалог экспорта, его состояние
  (`EstadoExportacion`) и зависимости экспортированной игры. Набор проверяет,
  что предусловия называют причину, когда экспорт невозможен (нет проекта или
  его папки), что результат (успех или ошибка) сохраняется по окончании
  экспорта, а не теряется, что строка меню передаёт диалогу активный проект, что
  читатель импортов PE находит DLL, которые требует двоичный файл (на специально
  собранном PE), что замыкание зависимостей доходит до DLL второго уровня и что
  след экспорта создаётся в отдельном файле, который второй экспорт не
  использует повторно.
- `tests/Primitivas3DTests.cpp`: пробная сфера материала — чистая геометрия
  (без OpenGL): набор проверяет, что вершины лежат на сфере, нормали
  единичные, UV в [0,1], индексы указывают на допустимые вершины и ни один
  треугольник не вырожден (повторённая вершина оставила бы невидимый кусок).
- `tests/PreviewMaterialTests.cpp`: предпросмотр материала (пробная сфера
  панели). Набор проверяет его с фиктивным бэкендом (без GPU): у каждого
  редактируемого материала свой вид, вид рисуется в render target своего
  размера со своим вьюпортом и возвращается к framebuffer окна, редактируемый
  материал доходит до шейдера (рассеянный цвет загружается), а после сброса вид
  помечается грязным для перерисовки.
- `tests/InterfazUITests.cpp`: нативный игровой интерфейс (модуль чисто
  CPU-шный, поэтому набор работает и в сборке без движка). Проверяет
  размещение виджетов по девяти привязкам и смещению, пересчёт раскладки при
  изменении размера экрана, поиск по идентификатору, смену текста и видимости,
  попадание мыши в виджет и фронт нажатия, наложение (мышь получает верхний
  виджет) и то, что невидимый виджет не рисуется и не получает мышь.
- `tests/CanvasTests.cpp`: Canvas, собранный из иерархии объектов: сбор,
  порядок отрисовки, прямоугольники и масштабирование, кнопка с изображением и
  текстом, какой элемент забирает мышь и требование Canvas в каталоге.
- Наборы тестов запускаются через `ctest`: сборка с движком регистрирует **49**
  тестов (47 включены, 2 отключены), а сборка без окна (`BUILD_ENGINE=OFF`) —
  **24** (23 включены, 1 отключён).
- `tests/BancoFisica.cpp` (цель `banco-fisica`, вне `all` и `ctest`)
  измеряет стоимость физики за кадр в Release: падающие ящики, стопки, много
  статических тел и много сенсоров. Запускается вручную
  (`banco-fisica [escala]`) до и после изменений физики.
  `DetectorColisionesSinCuerpo` ищет пары проходом по X (а не всех со всеми) и
  обрабатывает кандидатов в порядке сцены; `BulletPhysicsAdapter` собирает
  события в переиспользуемые векторы и берёт шаг, предел подшагов, усыпление
  и невидимый пол из `ConfigRendimiento::actual().fisica`;
  `RigidBody::syncPhysicsToGameObject` пропускает расчёт, если с последней
  записи ничего не изменилось.
  `Fisicas/CascoConvexo` строит оболочку `MallaCollider`: всегда
  `optimizeConvexHull()` (только вершины оболочки), а при
  `fisica.cascoSimplificado` — `btShapeHull` сверх `kMaxPuntosCasco` (64).
  Слои: `fisica.capas`/`fisica.noChocan` (матрица `mascaraCapa`); адаптер
  добавляет каждое тело с группой и маской его слоя (`FiltroCapasFisica` в
  широкой фазе) и добавляет заново при изменении матрицы или
  `RigidBody::revisionCapas()`; `DetectorColisionesSinCuerpo` применяет ту же
  матрицу. `RigidBody` v4 (слой, CCD, puedeDormir) пишется, только если одно из
  значений не по умолчанию.
- `.github/workflows/ci.yml` запускается в PR и при push в `master`, `test` и
  `develop`. Сначала он проверяет документацию и вычисляет отпечаток кода (дерево
  без файлов `.md` и `doc/`): если этот код уже прошёл полный CI, сборки
  пропускаются. Иначе он собирает полный движок в Ubuntu (Release, без ASan) и
  запускает тесты; кроме того, запускает тесты без окна в Linux/Windows с
  `BUILD_ENGINE=OFF` и бэкенд Java в Ubuntu с JDK. Задача для Windows с MSVC
  использует **генератор с несколькими конфигурациями** (Visual Studio), где
  каждая конфигурация собирается в своей папке: всё, что проект генерирует на
  этапе configure, должно быть отдельным для каждой конфигурации.
- CI также собирает и **компонует** движок в Windows с MSVC (генератор по
  умолчанию и зависимости из vcpkg) — это то, что делает задача, публикующая
  установщик: без этой компоновки сбой, проявляющийся только с Visual Studio
  (например, символ, имя которого зависит от *class-key* типа), обнаружился бы
  при публикации, когда исправление требует переделывать тег.
- Кэши сборки в CI: Ubuntu использует sccache, а Windows (MSVC) — ccache:
  `ci.yml` и `release.yml` собирают через Ninja (окружение из `vcvars64.bat`) с
  ccache в `CMAKE_<LANG>_COMPILER_LAUNCHER` и общим ключом кэша
  (`ccache-msvc-ninja-`). Оба получают его действием
  `.github/actions/ccache-msvc` и используют `-DFUNSHI_MSVC_MP=OFF`. Тесты без окна в Windows (MinGW gcc) используют тот же `ccache.exe` со своим ключом (`ccache-mingw-`), а тесты Linux и Java — sccache. `ctest` запускает наборы параллельно (`--parallel 4`, по числу ядер раннера): каждый набор использует свои временные папки (`tests/TempPruebas.h`) и эфемерные порты, и новый набор должен делать так же. Наборы, которые компилируют JVM-скрипты (их кэш лежит в `$TEMP/funshi_scripts`), получают свою временную папку через `funshi_temp_propio()` в CMake, а самые долгие имеют `COST`, чтобы ctest запускал их первыми. Версия движка находится в генерируемом заголовке
  `VersionMotor.h` (из `src/VersionMotor.h.in`), а не в глобальном определении:
  смена версии перекомпилирует только файлы, которые его включают. CMake
  прерывает конфигурацию, если файл использует `FUNSHI_VERSION_STR` без этого
  заголовка. `release.yml` не пересобирает уже собранное дерево
  (`release-ok-<huella>`) и не повторяет тесты при push кода, который уже
  прошёл CI (`ci-ok-<huella>`). `limpiar-caches.yml` удаляет кэши, которые не
  может прочитать ни один запуск: от закрытых PR, удалённых веток,
  опубликованных тегов и старые копии одного семейства.
- *class-key* (`class` или `struct`), с которым объявлен тип, входит в имя
  символа в MSVC: предварительное объявление с одним ключом и определение с
  другим дают два разных символа, и компоновка падает с `LNK2019`, хотя код
  одинаков (GCC и Clang это игнорируют). Поэтому сборка предупреждает, и
  предупреждение считается ошибкой: C4099 в MSVC (`/we4099`) и
  `-Werror=mismatched-tags` в GCC и Clang.
- `typeid(x).name()` — это не имя типа: MSVC пишет `"class Transform"`, а
  GCC/Clang — *mangling* (`"9Transform"`). Поэтому имя, под которым компонент
  **сохраняется** (префабы, сцены, каталог), формирует единственная
  вспомогательная функция `nombreSimpleTipo()` из `Herramientas/TypeUtils`,
  которая убирает префикс class-key и оставляет последний компонент
  пространства имён. Это одна и та же функция при записи, чтении и сравнении,
  поэтому артефакт, записанный на одной платформе, читается на другой.
- `.github/workflows/release.yml` тоже запускает набор (и `estructuras-tests`)
  при сборке установщиков по тегу; `windows-release.yml` делает то же только для
  Windows и только при ручном запуске. Задача для Windows использует генератор по
  умолчанию (с несколькими конфигурациями) — тот же, что и задача CI для Windows
  с MSVC.
- Список целей, которые собирает каждая задача, должен покрывать все наборы,
  зарегистрированные в этом режиме сборки (41 с `BUILD_ENGINE=ON`, 21 с
  `BUILD_ENGINE=OFF`): `ctest` запускает все тесты, зарегистрированные в сборке,
  а не только скомпилированные, и отсутствующие остаются `Not Run`, из-за чего
  задача падает. Наборы с `DISABLED TRUE` можно не собирать, потому что `ctest`
  их пропускает.
- Точка входа экспортированной игры (`src/Runtime/main_juego.cpp`) не входит в
  библиотеку движка: её компилирует проект, который генерирует экспортёр, а этот
  проект существует только когда пользователь экспортирует. Чтобы её ошибки не
  всплывали в этот момент, движок компилирует её в цели
  `runtime-compile-check`, которую CI собирает в Linux и Windows.

Ошибки этапа 2 (камеры/предпросмотры) и их исправления описаны в
[CAMARAS_VISTAS_PREVIAS.ru.md](CAMARAS_VISTAS_PREVIAS.ru.md).

---

## 12. Известные нерешённые задачи

- [ ] 3D-анимация: конечный автомат, скелетная и по интерполяции (покадровая
      2D-анимация со своей панелью уже сделана: `Animador2D`).
- [ ] Фильтры и расширенная навигация по истории диагностики в редакторе.
- [ ] Удалять осиротевшие двоичные файлы при удалении объекта (при создании
      повторяющиеся id уже исключены: назначается следующий свободный).
- [ ] Доделать всплывающие окна инспектора.
- [ ] Общее версионирование по компонентам в двоичной сериализации (у
      нескольких компонентов уже есть магическое число и версия, а сцена строго
      проверяет индекс).
- [ ] Вынести `PhysicsSystem` и `ScriptSystem` из `GameScene` (рендер уже
      вынесен в `SceneRenderer`).
- [ ] Инкапсулировать внутренние структуры `SceneRegistry` (убрать сырые
      getter для совместимости).
- [ ] Предпросмотры камер, выбираемые щелчком (сейчас пассивные).

---

## 13. Анализ: регулярные выражения (вывод)

В коде движка искали использование `std::regex` / `boost::regex` (поиск по
`regex|regular_expression` в `src/`, тестах и инструментах). **Ни одного
потребителя регулярных выражений нет** (единственное упоминание — комментарий в
`ImGui/imgui.cpp`, стороннем коде), а места, где они обычно нужны движку,
решены другими средствами:

- **Пути к ресурсам**: `AssetPath` нормализует через `std::filesystem`
  (опирается на `std::path` с разделителями и сегментами `.`/`..` самого API),
  без шаблонов.
- **Расширения файлов**: прямые предикаты (`entrada.path().extension()`,
  сравнения `std::string`) в `GestorDeArchivos` и `AssetManager`.
- **Конфигурация редактора**: `ConfigPersistence` (вызываемая фасадом
  `EditorConfig`) разбирает JSON через **nlohmann/json** (библиотека уже
  включена в `External/`); ключи проверяются структурированным доступом, а не
  шаблонами.
- **Сериализация сцен**: `SceneSerializer` использует двоичный формат в прямом
  порядке с буквальными маркерами `=>`/`<=`, которые распознаются точным
  сравнением `std::string` (поиск при просмотре вперёд), а не сопоставлением с
  шаблоном; шаблон строк индекса (`ObjectN<целое>.db`) проверяется вручную, без
  regex.
- **Имена типов**: `ComponentFactory`/`TypeUtils` сравнивают имена точно
  (`"CameraComponent"` и псевдоним `"Camera"`), без шаблонов.

**Вывод**: зависимость от regex не добавляется. Текущие потребности в разборе
структурированы (файловая система, JSON, двоичные данные, буквальное
сравнение), а реализация на `std::regex` добавила бы стоимость компиляции и
выполнения, не покрыв ни одного реального случая. Если позже понадобится
проверять имена файлов или поля по шаблонам (например, префиксы префабов),
решение будет пересмотрено точечно с `std::regex` (без дополнительной
зависимости).
