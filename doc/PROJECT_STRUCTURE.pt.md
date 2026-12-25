# Estrutura e relações do projeto

[Español](PROJECT_STRUCTURE.md) · [English](PROJECT_STRUCTURE.en.md) · **Português** · [Русский](PROJECT_STRUCTURE.ru.md) · [Deutsch](PROJECT_STRUCTURE.de.md) · [日本語](PROJECT_STRUCTURE.ja.md)

## 1. Descrição geral

`FunshiEngineGL` é um editor/motor gráfico 3D em C++17. O executável combina:

- Janela e contexto OpenGL 3.3 **core** por meio do GLFW.
- Renderização com um único pipeline moderno: os modelos usam `MeshRenderer`
  (VBO/VAO + shaders) e as linhas um lote na GPU com shader de largura em
  pixels. Não resta modo imediato (`glBegin/glEnd`), nem matrizes de
  compatibilidade, nem materiais ou luzes de estado fixo. A grade é um
  componente (`Grid`) numa passada independente que já não usa display lists;
  os marcadores de luz/câmera e os gizmos dos colliders são desenhados com o
  mesmo pipeline de linhas. Os três eixos (X vermelho, Y verde, Z azul) têm uma
  só cor de base em toda a cena —a da guia de eixo, que o gizmo usa como
  referência— e a grade e a guia a ajustam por contraste contra a cor que têm
  por baixo.
- Interface de editor com Dear ImGui e gizmos com ImGuizmo.
- Hierarquia de entidades baseada em árvores encadeadas próprias.
- Simulação física por meio do Bullet Physics atrás de uma fachada desacoplada.
- Carregamento de modelos 3D por meio do Assimp.
- Serialização binária de cenas em pré-ordem (hierarquia completa).
- EventBus para notificações desacopladas entre subsistemas.
- Máquina de estados explícita (`ApplicationStateMachine`).
- Explorador de arquivos do projeto com fachada própria e vigilância de
  mudanças.
- Configuração do editor persistida em JSON (`EditorConfig`).
- Cache compartilhado de assets (meshes de CPU e imagens) por meio de
  Flyweight (`AssetManager` / `TextureManager`).
- Scripts dinâmicos (`.so`/`.dll`) com reflexão tipo `SerializeField` e hot
  reload (`ScriptRuntime` + backends C++/Java) sobre `IScriptBehaviour`.
- Estruturas de dados genéricas próprias e hierarquia de exceções.

O ponto de entrada do **editor** é `FunshiEngineGL/src/main.cpp`. O ponto de
entrada dos **jogos exportados** é `FunshiEngineGL/src/Runtime/main_juego.cpp`
(sem código do editor: GUIManager, MenuGUI, painéis). A configuração de
compilação está em `FunshiEngineGL/CMakeLists.txt`, que é o único build
suportado: o CMake gera a solução do Visual Studio dentro do diretório de build
que você escolher (por exemplo `FunshiEngineGL/build-win/FunshiEngineGL.sln`),
então não há projetos do Visual Studio mantidos à mão no repositório. Os testes
headless ficam em `tests/` e a CI em `.github/workflows/ci.yml`.

`funshi_diagnostics_core` é uma biblioteca compartilhada dentro do motor; não
depende do ImGui e qualquer frente que fale seu formato pode consumi-la.

`Throwable` guarda a mensagem com que é lançada e a devolve em `what()`, também
quando a exceção é capturada como `std::exception`; `RuntimeException` mantém o
rastro de pilha e o tipo de exceção. Os limites que decidem que uma falha é
reportável a enviam ao `RegistroDiagnosticos`; o construtor da exceção não
registra automaticamente porque algumas exceções são usadas como controle
interno. O registro mantém uma janela limitada em memória para o Estado e
persiste eventos em JSON Lines para que uma invocação externa ao editor possa
consultar o mesmo histórico. Cada projeto tem seu próprio log
(`Proyects/<P>/Memory/Diagnosticos/diagnosticos.jsonl`, com o backup do "Limpar
log" ao lado): ao entrar num projeto o registro troca de arquivo
(`usarProyecto`) e o console de estado mostra só esse log; sem projeto, usa-se o
global (`<dados>/logs/FunshiEngineGL_diagnosticos.jsonl`). A GUI não é dona do
registro e o módulo de diagnósticos não depende do ImGui. Os publicadores
aceitam uma instância explícita do registro para testes isolados; as chamadas
de produção usam a instância global compartilhada.
`SceneSerializer::load` retorna `false` se a reconstrução ficar parcial ou
falhar. Uma cena nova sem índice é criada vazia sem registrar um erro; os
índices corrompidos produzem avisos, e os objetos que não podem ser lidos,
erros com seu identificador e caminho.
`Modelos3D` publica os erros tipados do `AssetManager` no mesmo registro; a
chave de caminho evita repetir o evento quando o cache volta a entregar a
falha.
`Script::cargarSiNecesario` publica cada falha de compilação/carga como
`SCRIPT_LOAD_FAILED` e mantém a mensagem no componente para sua vista
contextual. Repetir a consulta de uma tentativa fracassada não gera outro
evento; uma nova tentativa é registrada de novo. O registro pode ser injetado
no componente para testes isolados.
Os backends C++ e Java contêm as exceções de callback dentro do seu limite de
execução, guardam a primeira falha em `ComportamientoCargado` e a publicam como
`SCRIPT_CALLBACK_FAILED`; o comportamento fica desabilitado até a recarga.

O terminal do editor é composto por `GUI/Terminal/TerminalInterface` e
`Terminal/TerminalSession`. O primeiro é uma janela persistente registrada no
`GUIManager`, no menu Janelas e no dock; a sessão lança um shell dentro do
diretório fixo do projeto e entrega sua saída por meio de uma thread leitora
que drena até o fechamento do pseudoterminal (incluindo a saída emitida ao
terminar o shell, que o `TerminalInterface` processa sempre, não só enquanto a
sessão está ativa). O backend Windows usa ConPTY e o POSIX usa `forkpty` com o
mestre em modo não bloqueante; a sessão não reutiliza `Proceso`, que é síncrono
e não expõe um terminal interativo.
`TerminalEmulator` mantém a grade VT, o cursor, os atributos ANSI comuns, a
tela alternativa e as respostas a consultas de cursor; `TerminalInterface`
traduz células e teclas para o ImGui. A entrada UTF-8 é enviada ao
pseudoterminal. A emulação cobre o conjunto usual de sequências de controle,
sem extensões como cores true-color/256, mouse ou área de transferência.

---

## 2. Árvore de arquivos relevante

São omitidos os diretórios gerados pelo build (`build/`, `build_temp/`), os
arquivos temporários de editor (`*.swp`, `*.swo`) e o conteúdo interno das
dependências de terceiros.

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
        │   ├── RedScript.h / EscenaScript.h ← SDK C++ de rede, cenas e dados da partida
        │   ├── AvisosEscenaScript.*     ← avisos de carga e descarga de cena para scripts
        │   ├── DatosPartida.*           ← dados da partida (passam entre cenas; salvar/carregar)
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

## 3. Fluxo de execução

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

`main.cpp` é o composition root; os callbacks de teclado e mouse do GLFW ficam
no módulo `src/Input/EditorInput` (`EditorInput::registrarCallbacks`, instância
única criada por `main`), que os traduz em ações do editor e mantém a máquina
de estados do movimento da câmera. Esse módulo não desenha nada: para saber se
o teclado ou o mouse pertencem a um widget, consulta o estado da interface por
`IEstadoInterfaz` (implementado sobre o ImGui em
`GUI/Estado/EstadoInterfazImGui`), e o desenho da barra da órbita fica em
`GUI/Navegacion/SidebarOrbitaGUI`, que recebe o estado (`Input/EstadoOrbita`)
em vez de ler o input. O estado do menu é governado pelo modelo do pacote
`MenuGUI`, sincronizado a cada frame a partir do `ApplicationStateMachine`.
`GameScene` configura internamente `GUIManager`, `SceneRegistry`,
`EditorController`, `SceneSerializer` e `EventBus`. O ciclo de vida do projeto
ativo (determinar o projeto ao iniciar, entrar/salvar/renomear/excluir,
exportar e o `imgui.ini` do projeto) fica em `src/Proyectos/GestorDeProyectos`,
que injeta `EditorConfig`, `GameScene`, `GUIManager` e a fachada `MenuGUI`;
`main` fica apenas como orquestrador de inicialização e laço.

---

## 4. Relações entre os módulos

### Aplicação e cena

- `main.cpp` constrói os objetos principais e conecta suas referências. É o único composition root.
- `GestorDeProyectos` é a fachada do ciclo de vida do projeto ativo
  (inicialização, entrar, salvar estado e cena com Ctrl+S, renomear, excluir,
  exportar e o `imgui.ini` do projeto). São injetados nele `EditorConfig`,
  `GameScene`, `GUIManager` e a fachada `MenuGUI`; o `ImGuiIO` é definido depois
  de `ImGui::CreateContext`. As decisões de "qual projeto" ele lê da fachada do
  menu (a mesma separação que a da cena com a GUI).
- `GameScene` possui por meio de `unique_ptr`: `SceneRegistry`, `PhysicsEngine`,
  `EditorController` e `SceneSerializer`. Recebe o `GUIManager` por injeção.
- `SceneRegistry` é o único dono dos `GameObject`, por meio de
  `std::vector<std::unique_ptr<GameObject>>`. A árvore e a lista são vistas sem posse.
- `EditorController` recebe o registro, a física e o EventBus por injeção.
  Centraliza criar, excluir, reparentar e modificar componentes; também é o
  **registro central de física** (inclusão/remoção de `RigidBody`) e o dono do
  `GizmoTarget` (objeto ou offset de collider manipulado pelo gizmo). Publica
  eventos no `EventBus` depois de cada operação bem-sucedida.
- `SceneRegistry::reparent` valida o movimento: rejeita a raiz, o
  autorreparentamento e qualquer ancestral do novo pai (não é possível criar
  ciclos).
- `EventBus` implementa assinatura tipada por meio de tokens (`size_t`).
  Suporta `ObjectCreated`, `ObjectDeleted`, `ObjectReparented`,
  `ComponentChanged`, `SceneCleared`, `ObjectSelected` e
  `ComponentStructureChanged` (inclusão ou remoção de componente; o inspetor
  reconcilia só com este último). Não é global: vive dentro do `GameScene`.
- `LightSystem` é o dono do estado GL das luzes: a cada frame percorre os
  objetos, pega os componentes `Light` e parametriza os slots `GL_LIGHT0..7`.
  Não resta lógica de luz no laço nem nos componentes.
- `ApplicationStateMachine` modela `MainMenu`, `Editing`, `Debugging`, `Playing`
  (Jogo) e `Exiting`. `OrquestadorEstadoGUI` decide Escape, Iniciar estúdio,
  F5/Depuração, Jogo, pausa, Reset e encerramento; o `GameScene` guarda um
  snapshot serializado ao iniciar e reconstrói a física e as referências ao
  restaurá-lo. `menuActivo` só governa painéis da GUI; o flag de simulação
  reflete os dois modos no `GameScene`.
- `EditorController` possui um `GestorComandos` que envolve cada mutação
  (criar/excluir/reparentar, mudanças de transform, adicionar/remover
  componentes, limpar a cena) num `IComando`. As operações da GUI passam pelo
  gestor, nunca diretamente pelo `SceneRegistry`, de modo que Ctrl+Z/Ctrl+Y
  funcionam de forma transversal. A pilha mantém um máximo de 50 comandos; cada
  nova ação invalida a pilha de redo. A raiz da cena (id=0) é excluída de
  delete/clear por design.
- Equivalência GUI ↔ CLI (contrato): toda operação da GUI de edição deve passar
  por um `IComando` com parâmetros explícitos (os que já existem:
  criar/excluir/reparentar, transform, adicionar/remover componentes, ajustar
  uma variável, etiquetar, limpar a cena), de modo que cada ação do editor tenha
  um equivalente invocável sem GUI. Isso habilita um editor por linha de
  comando que manipula a criação do jogo com os mesmos comandos, sem interagir
  com a GUI. Regra: nenhuma mutação de cena a partir da GUI pula o gestor; um
  comando novo é adicionado com sua classe em `Comandos/` e seu caso em
  `tests/ComandosTests.cpp`.
- Sistema de partículas (`src/Particulas/`): a simulação é **CPU pura** (não
  toca OpenGL nem glm), então pode ser testada inteira nos targets headless,
  igual ao `LineBuilder`.
  - `SistemaParticulas` emite, integra (atrito e gravidade), remove as
    partículas sem vida e limita quantas estão vivas: ao chegar ao limite, a
    mais velha é descartada, de modo que o custo por frame não depende do que se
    edita no inspetor. O acaso vem de um `mt19937` com semente, e o número real
    é montado à mão (não com `uniform_real_distribution`, que não é
    especificada e difere entre implementações): a simulação é reproduzível.
  - `ParticulasBuilder` expande cada partícula num quad de dois triângulos com o
    tamanho e a rotação já aplicados: o vertex shader só projeta. É o mesmo
    padrão do `LineBuilder` (um VBO interleaved, sem EBO).
  - O **perfil de efeito** é o roteiro de uma partícula ao longo da vida
    (textura, vida, velocidade, gravidade e as curvas de tamanho e cor). O
    componente emissor o guarda e a partícula o compartilha, então ele continua
    vivo mesmo que o emissor desapareça da cena.
  - O componente `EmisorParticulas` guarda os dados do emissor; seu estado de
    execução (o acumulador de emissão) não é serializado, como faz o
    `Animador2D` com seu quadro. É o `GameScene` que avança o sistema e pede a
    cada emissor que solte as suas: a simulação também roda no editor, não só no
    jogo.
  - O renderer (`src/Rendering/ParticulasRenderer.*`) não conhece o emissor:
    recebe o sistema e desenha o que há, como os demais renderers.
  - O backend gráfico ganhou um lote de partículas e um **modo de mistura
    aditivo** (`BlendMode`): o fogo e as faíscas somam a cor em vez de se
    fundirem com o fundo.
- Interface de jogo nativa (`src/UI/`): o HUD que o motor desenha, sem
  navegador web. Convive com a interface web (`InterfaceComponent`): são dois
  sistemas distintos e uma cena pode ter os dois.
  - O módulo é **CPU puro** (não toca OpenGL, glm nem ImGui), então é testado
    inteiro nos targets headless, igual a `src/Particulas/`. `LienzoUI`
    posiciona os widgets (as nove âncoras, deslocamento e tamanho) e `SistemaUI`
    responde qual widget está com o mouse em cima e qual foi pressionado. O
    estado de interação é reconstruído a cada frame: não é serializado.
  - A interface é montada com objetos: um `Canvas` na raiz e um objeto filho
    por elemento (`RectTransformUI` com `PanelUI`, `ImagenUI`, `TextoUI` ou
    `BotonUI`). Os dados e seu formato vêm da biblioteca de cena.
    `RecolectorCanvas` (`src/Scenes/Juego/`) percorre a hierarquia de cada
    Canvas ativo e monta seu `LienzoUI` a cada frame; o estado de interação
    vive no componente e não é serializado.
  - No editor, `HerramientaCanvas` (`src/Scenes/Editor/`) desenha o Canvas
    selecionado sobre a vista da cena e edita o retângulo dos seus elementos
    com o mouse (mover, alças e pivô, com desfazer); a conta fica em
    `src/UI/EdicionRectUI.*`. Com esses elementos o gizmo 3D não é usado.
  - Os Canvas nos modos **Câmera** e **Mundo** são desenhados na cena 3D.
    `Canvas3D` e `PlanoCanvas` (`src/Scenes/Juego/`) dão o plano de cada um (à
    frente de uma câmera ou no XY do seu Transform) e cortam o raio do mouse
    com ele; um `CubeCollider` ou `EsfereCollider` mais próximo bloqueia o
    clique. `GeometriaCanvas` transforma o layout em quads sobre esse plano e
    `CanvasRenderer3D` os desenha com o shader `ui3d` depois das partículas,
    com teste de profundidade; o texto usa o atlas SDF de `AtlasFuente`
    (`src/Rendering/UI/`). No editor, `HerramientaCanvas3D` seleciona e arrasta
    os seus elementos com um raio a partir da câmera de edição.
  - O renderer (`src/Rendering/UIRenderer.*`) é o **único** ponto do sistema
    que sabe do ImGui: traduz os retângulos do layout para `AddRectFilled` /
    `AddText` / `AddImage` da draw list de primeiro plano. Não conhece o
    componente: recebe a tela já posicionada.
  - O mouse chega ao HUD pelo `ImGuiIO` e o `GameScene` o processa antes que os
    scripts rodem, para que um script veja o clique no mesmo frame. Quando o
    ponteiro está sobre um botão, o jogo deixa de girar a câmera com o mouse (o
    `EditorInput` consulta a cena).
  - A notificação dos cliques é **por consulta**, não por callback: o motor só
    chama os scripts, nunca o contrário.
- API de inspeção (`src/Inspeccion/`): contrato público do motor para
  ferramentas externas. A CLI (`FunshiEngineCLI`) é um **projeto à parte** que
  consome este contrato; o motor publica a API e a CLI a usa.
  - `IApiEscena` (`ApiEscena.h`) expõe: listar objetos com filtros combináveis
    (componente, etiqueta, id, nome exato ou parcial, tipo de objeto e limite),
    ver um objeto, ver os componentes de um objeto com suas variáveis e
    valores, criar/remover componentes, atribuir uma variável, consultar a
    posição global, criar objetos, etiquetá-los, salvar e carregar a cena.
    `versionApiEscena` versiona este contrato e é **independente** de
    `versionRuntimeScript` (o cache de scripts): subir uma não invalida a outra.
  - `PropiedadesComponentes` é o catálogo das variáveis de cada tipo de
    componente (nome, tipo, valores aceitos e o par getter/setter). Antes essa
    lista não existia: cada painel da GUI editava seu componente com seu próprio
    cast, e não havia como ler ou escrever uma variável pelo nome. O acesso é
    sempre pelos getters e setters públicos do componente, nunca pelo dado
    interno: `Transform` guarda duas cópias do seu estado (a que serializa e a
    que o render usa) e só os setters as mantêm sincronizadas.
  - `TextoValor` traduz entre texto e valor (inteiro, flutuante, booleano,
    vetores e enumerações pelo nome). Um valor é **validado antes** de
    enfileirar o comando, então um texto inválido não deixa a cena pela metade.
  - Toda mutação da API passa pelo `GestorComandos`, de modo que é desfeita
    igual a no editor. Como `GestorComandos::ejecutar` não pode falhar, a API
    valida antes de enfileirar (objeto existente, tipo de componente conhecido,
    pré-requisito do catálogo cumprido, valor interpretável) e retorna o motivo
    da rejeição.
  - A cena é salva e carregada com um **prefixo** de caminho
    (`<prefixo>BBDDObjetos.txt` é o índice e `<prefixo>/` a pasta com um binário
    por objeto), como faz o motor ao salvar um projeto.
- Settings manipuláveis por código: os dados públicos que os painéis de
  componentes (`Settings*`) mostram devem ter sua contrapartida gravável por
  código: setters do componente e/ou entradas nas tabelas de scripts
  (`ApiScriptGameObject`/`ScriptServices`, append-only). Assim, o que se ajusta
  com sliders/checkboxes no inspetor também é gerado e manipulado a partir de
  scripts, e a criação de objetos por código não depende da GUI.

### Entidades, objetos e componentes

- `Entity` é a base real da cena: é dona dos seus componentes
  (`ListaDE<Component*>` mais os donos), conhece seu lugar na hierarquia e seu
  transform de origem, e implementa a parte comum da serialização (a ordem dos
  blocos, o transform e a lista de componentes) e o transform global. O
  derivado só contribui com os atributos que são seus
  (`serializeLocalAtributes`/`deserializeLocalAtributes`).
- `GameObject` estende `Entity` e implementa `Comparable<GameObject>`.
  Acrescenta: id inteiro, nome (`inputName[25]`), cor auxiliar (`auxColor`),
  estado (`bool`), ciclo `update(dt)` e a lógica de serialização binária
  concreta.
- `Modelos3D` estende `GameObject`. Carrega geometria (vértices, normais,
  índices) por meio do Assimp e serializa também o caminho do arquivo do
  modelo. Não tem método de desenho: a entidade não conhece a camada de
  Rendering, e é o `SceneRenderer` que a pinta via `MeshRenderer`.
- `GameObject` não inclui os componentes concretos: os declara, e quem os usa
  inclui seu cabeçalho. Assim o domínio não arrasta o componente de física (nem
  o Bullet) nem o de modelo (nem o Assimp). O tipo plano `color` (RGBA) fica em
  `TypeUtils.h` para que o objeto não dependa do componente `Color`.
- Os componentes concretos são: `Transform`, `Color`, `Model`, `Material`,
  `Light`, `AudioSource`, `Musica`, `InterfaceComponent`, `Grid`, `Script`,
  `EsfereCollider`, `CubeCollider`, `MallaCollider` e `RigidBody`. Todos herdam
  de `Component` e serializam seus dados binários.
- `ComponentFactory` centraliza a criação por nome de tipo tanto a partir da GUI
  quanto durante a desserialização (`"CameraComponent"` aceita o alias
  `"Camera"`).
- O catálogo declara também o **ícone** de cada tipo de componente (o caminho
  do PNG dentro de `Imagenes/GUI-Image/Component-Image/`). O ícone é
  **derivado do tipo** e não é serializado: o nome do tipo já é o dado
  persistido da cena, então salvá-lo também seria duplicar a fonte de verdade.
  O inspetor o pinta à esquerda do nome do componente, resolvido por
  `IResolutorIconos` (a regra lê o catálogo; a textura é carregada na GPU sob
  demanda).
- `Component` declara dois hooks de serialização (`serializeComponent` e
  `deserializeComponent`): são os dois métodos que cada componente implementa.
  A base oferece `saveComponent` e `loadComponent` como entrada do motor, que
  repassam aos hooks e não são reimplementados, então a serialização de um
  componente fica num só lugar.
- `Component::onLoaded(GameObject&)` é o hook polimórfico pós-carga:
  `deserializeEntityComponents` aplica `loadComponent()` e depois o hook, sem
  despachar pelo nome do tipo. `Color` o usa para refletir seu valor em
  `GameObject::auxColor` (o buffer do inspetor); qualquer componente novo com
  dependências pós-carga o implementa em vez de abrir os objetos de carga.
- `Transform` fornece transformações locais e globais usando GLM; expõe a
  decomposição de matrizes para o ImGuizmo e blinda sua cadeia contra NaN
  (valores não finitos não entram no estado nem no render).
- A cadeia física: os colliders criam a `btCollisionShape` (reconstruída se o
  raio mudar), o `RigidBody` a conecta ao mundo do `PhysicsEngine`, e a
  sincronização de transformações entre objeto, collider e corpo é feita com
  matrizes compostas (T global do dono + offset do collider), não com deltas
  soltos.

### Hierarquia e contêineres

- `ArbolEnlazado<GameObject*>` representa a hierarquia pai-filho dentro do
  `SceneRegistry`. Não libera os objetos apontados (a posse está no vetor).
- `ListaDE<GameObject*>` é uma vista linear reconstruível do `SceneRegistry`,
  usada pela GUI, render, iluminação e atualização. Também não tem posse.
- `TNodo` contém seus filhos por meio de uma `ListaDE<TNodo<E>*>`; `DNodo`
  implementa os nós das listas duplamente encadeadas e `BNodo` os da árvore
  binária (com destrutor recursivo de subárvore).
- As estruturas genéricas são header-only para permitir a instanciação de
  templates.
- Estado das estruturas (ver `tests/EstructurasTests.cpp`):

- **Usadas pelo motor**: `ListaDE`, `PriorityListaDE`, `ArbolEnlazado`.
    ListaDE e ArbolEnlazado foram corrigidas (inicialização de nós, `addFirst`,
    liberação de nós em `remove` e destrutores, ordem de exclusão em
    `deleteRoot`/`deleteInternalNode`/`deleteExternalNode`) e seu comportamento
    está coberto pela suíte.
  - **Disponíveis e testadas, ainda sem consumidores**: `MinHeap`, `MaxHeap`,
    `ListMergeSort` e `ArbolBinarioEnlazado`. Foram implementadas (antes eram
    stubs vazios que o README dava como prontos) e validadas com os mesmos
    testes, aptas para uso pelo motor quando forem necessárias.

### GUI

- `GeneralUserInterface` define a interface comum (`initGUI`, `contentGUI`, `printGUI`, `endGUI`).
- `GUIManager` atua como fábrica e registro centralizado de todas as janelas do
  editor. Expõe métodos tipados (`getMenuGUI`, `getTreeFilesGUI` etc.),
  salva/restaura o estado aberto/fechado das janelas e **possui o
  `FileManager`** do projeto.
- O explorador de arquivos é uma arquitetura de três peças: `FileManager`
  (fachada dona do modelo `GestorDeArchivos` e das operações de domínio
  —criar/renomear/excluir/copiar/**mover**— **mais toda a E/S nativa do
  sistema**: diálogos de seleção de pasta/arquivo, abrir com o app padrão,
  listagem de diretório segura com symlinks e modelos de scripts C++/Java),
  `FileSelection` (estado de navegação compartilhado) e as vistas
  `TreeFilesInterface`/`ContentFolderInterface`, que só conversam com a fachada
  (sem `system()`/`popen()`/`ShellExecute*` nem `directory_iterator` próprios).
  `FileSystemWatcher` avisa sobre mudanças externas (inotify) para reescanear.
  O **arrasto** é resolvido por `SoltarEnCarpeta.h`, compartilhado pelas duas
  vistas: dentro da grade soltar move (com `Ctrl` copia) e sobre uma linha da
  árvore sempre move (recortar e colar, sem opção de cópia); ao mover, publica
  `ArchivosReubicados` para que o gestor de projetos reescreva e salve as
  referências da cena; a comparação desse prefixo fica em `PathUtils::rutaBajo`
  e trata `/` e `\` como o mesmo separador no Windows, porque o explorador traz
  os caminhos do `std::filesystem` com `\` e a cena os resolve com `/`. A
  **renomeação por clique direito** (grade e árvore) fica em
  `RenombrarElemento.h`: o mesmo modal nos dois painéis e um único caminho de
  disco que, se a mudança foi feita, publica o mesmo `ArchivosReubicados`;
  quem renomeia continua dono da sua navegação (a árvore reposiciona
  `rutaVisible` e a expansão por caminho do ramo antes do reescaneamento).
  `GestorDeArchivos::renombrar` também se recusa a sobrescrever um destino
  existente (mesmo critério de mover, permitido só o MESMO elemento, p. ex.
  para mudanças de maiúsculas); `GestorDeArchivos::mover` usa `rename`, que é
  atômico, e só recorre a copiar+apagar se o destino estiver em outro volume;
  recusa sobrescrever um destino ocupado e colocar uma pasta dentro de si
  mesma. Ao carregar a cena, `GameScene::loadScene` invoca o mesmo módulo para
  curar as referências quebradas (procura o nome sob a raiz do projeto): com
  uma só coincidência repara e salva; com várias ou nenhuma avisa no log e não
  adivinha.
  O que vem de **fora** do projeto (o arrasto a partir do explorador do sistema
  e a colagem com `Ctrl+V` da área de transferência do sistema) entra por dois
  contratos, `IServicioDrop` e `IServicioPortapapeles`, que o editor injeta na
  fachada: o módulo de arquivos não conhece nem a API do sistema nem o GLFW.
  `ReceptorDropGlfw` enfileira os caminhos do drop (o sistema os entrega fora
  do frame da GUI) e `PortapapelesSistema` os lê da área de transferência da
  plataforma (`CF_HDROP` no Windows, `text/uri-list` no Linux), com os parsers
  puros em `PortapapelesParsers.h`. A política de importação fica em
  `ImportarArchivos.h`: copia sem sobrescrever (gera um nome único), copia as
  pastas recursivamente e uma origem que falhe não aborta o resto.
- `SceneSelectedInterface` observa a cena injetada e delega as operações de
  edição ao `EditorController`. Usa `GameObjectFactory` para criar objetos.
- `SceneObjectTree` desenha a árvore de objetos (com drag & drop para reparentar).
- `SettingsObjectInterface` inspeciona um `GameObject` selecionado e
  cria/atualiza os painéis `Settings*` específicos de cada componente presente.
  A caixa **"Gizmo ativo"** de `SettingsTransform` liga/desliga o gizmo desse
  transform (do objeto ou do offset do collider) sem desselecionar.
- `SceneMenuBarInterface` oferece os controles de Depuração/Jogo e, durante uma
  simulação, Pausa/Reset/Encerrar; as transições passam pelo orquestrador.
- `MenuGUI` é a fachada do pacote `MenusGUI` (menu principal): `MenuModel`
  (lógica pura) + `MenuView` (ImGui) + `StartMenuPresenter` (ponte com o motor).
  Ver `src/GUI/MenusGUI/README.pt.md`.
- **GUI adaptável à resolução:** o tamanho base da fonte é 15 px e `TemaEditor`
  escala preenchimentos, raios e fonte com `EscalaInterfaz::vigente()` (a escala
  do monitor, ou a de Opções se o usuário a definiu). Uma mudança de escala
  (opção ou `glfwSetWindowContentScaleCallback`) é reaplicada em `MainBucle`
  antes de `ImGui::NewFrame()`. Regra para código novo: nenhum tamanho da GUI
  vai em pixels fixos; escreve-se `Ui::px(n)` (de `GUI/Tema/Escala.h`), que
  expressa `n` relativo à fonte base de 13 px, ou usa-se
  `GetFrameHeight()`/`GetContentRegionAvail()`.

### Textos e idiomas

Todos os textos que o motor mostra ficam num só arquivo,
`src/Localizacion/Textos.inc`, em formato **posicional**:

- O arquivo tem um bloco por idioma. Cada bloco começa com
  `IDIOMA(número, "código", "nome")` e os números vão em ordem: `0` é o
  espanhol (idioma base), `1` o inglês, `2` o português (do Brasil), `3` o
  russo, `4` o alemão e `5` o japonês. O nome vai escrito no próprio idioma
  (`"Español"`, `"Русский"`, `"日本語"`): é o que o combo mostra.
- Todos os blocos têm os mesmos **N** textos na mesma ordem
  (`Localizacion::kCantidadTextos`). N é a distância entre um idioma e o
  seguinte.
- O texto na posição `i` do idioma `n` está em `n * N + i` de uma só tabela. O
  código o pede com `Localizacion::texto(numeroIdioma, Texto::Nombre)`;
  `Texto::Nombre` é a posição `i`, gerada do bloco 0, assim ninguém escreve
  números soltos.
- O compilador verifica (`static_assert`) que os idiomas estejam numerados em
  ordem e que cada bloco tenha os mesmos textos nas mesmas posições: um texto
  faltando ou fora do lugar não compila.
- Um texto vazio (`""`) num idioma mostra o do idioma 0. Um número de idioma
  inexistente usa o idioma 0.
- A configuração guarda o **código** (`"es"`, `"en"`), não o número nem o nome,
  assim reordenar ou renomear idiomas não quebra o que foi salvo. Os valores
  antigos (`"Espanol"` sem eñe, `"English"`) são migrados ao carregar.
- Adicionar um texto: uma linha `TEXTO(Nombre, "...")` em **cada** bloco, na
  mesma posição. Adicionar um idioma: `ExtractorTextosCpp --nuevo-idioma
  <código> <nome>` acrescenta o bloco no final com os textos vazios e
  `--traducciones <json> --bloque N` os carrega; ele aparece sozinho no combo
  de idioma. `idiomas-tests` falha se restarem textos sem tradução
  (`Localizacion::textosSinTraducir`) ou se um caractere não tiver glifo nas
  fontes de `Fuentes/`.
- Para o ImGui, `Localizacion::etiqueta(Texto::X)` monta `"<texto>###X"`: o ID
  não muda ao trocar de idioma. Os modais traduzem o título e mantêm um ID fixo
  (`"###DialogoRenombrar"`); seu `OpenPopup` usa esse mesmo ID.
- Idioma vigente do editor: é definido por `main` ao iniciar e por `MainGUI` ao
  trocar o idioma (`Localizacion::fijarIdiomaActual`); as janelas o leem com
  `Localizacion::tr(Texto::X)` e mudam na hora.
- Normas de redação: o arquivo está em UTF-8 e os textos levam sua ortografia
  (acentos, ñ, `¿?`, cirílico, kana e kanji; são desenhados pela fonte Noto que
  o `FuentesEditor` carrega, e o MSVC compila com `/utf-8`). Em espanhol usa-se
  o voseo ("Escribí", "Seleccioná") e só a primeira letra em maiúscula
  ("Eliminar carpeta"); em inglês também ("Delete folder"). Sempre frases
  inteiras: nada de "del %s" com uma palavra solta, porque outro idioma não
  monta a frase do mesmo jeito. Português, russo e alemão usam tratamento
  formal; o japonês, forma educada (desu/masu) e pontuação de largura total. As
  traduções mantêm os mesmos especificadores `%` na mesma ordem (a ferramenta e
  `idiomas-tests` verificam).
- Ferramenta: os textos são passados do código para `Textos.inc` com
  `ExtractorTextosCpp` (repositório à parte, `TheOpenTool`).

Estado: todo texto que o editor passa direto ao ImGui sai de `Textos.inc` (menu
inicial, barra de menus, hierarquia, explorador, inspetor, barra de estado,
exportação, partículas, terminal, câmeras). As listas dos combos são montadas
com `Texto` e traduzidas ao desenhar. Os nomes dos componentes (menu
"Adicionar componente" e cabeçalhos do inspetor) e as faces do skybox também.
Ficam de fora, de propósito, as mensagens da API de inspeção e dos logs.

Títulos de janela: cada janela mantém seu nome interno
(`WindowNames::Settings`), que é a chave do estado salvo, do dock e dos mods.
`ImGui::Begin` recebe `WindowNames::titulo(nombre)`, que monta
`"Inspector###Settings"`: o ImGui calcula o ID só com a parte a partir de
`###`, então trocar de idioma não cria outra janela nem a move. O dock procura
e ancora com `WindowNames::idImGui(nombre)` (`"###Settings"`). Ao passar para
este esquema, o `imgui.ini` salvo (que usava `"Settings"` como ID) deixa de
coincidir uma vez e as janelas voltam ao seu lugar padrão.

### Persistência

- `SceneSerializer` é o único responsável pelo arquivo `BBDDObjetos.txt` e
  pelos `.db` individuais. Salva em pré-ordem: escreve o binário de cada objeto
  e registra o caminho; insere `=>` para abrir um bloco de filhos e `<=` para
  fechá-lo.
- A carga reconstrói a cena **de forma recursiva** (`loadPreOrder` com
  look-ahead de marcadores), restaurando pais e filhos; insere cada objeto
  diretamente no `SceneRegistry` via `EditorController`. O índice é aberto em
  **binário** (o `seekg(tellg())` do look-ahead não é confiável em modo texto
  com CRLF, ver `DocuTecnicoBugs.pt.md` §7) e cada linha é validada contra o
  padrão estrito `ObjectN<inteiro>.db`: o que não cumpre —ou um filho com id 0,
  que leria `ObjectN0.db`, o binário da raiz— é pulado com aviso.
- `Binario` encapsula os streams binários usados pelas entidades.
- `GameObject::saveEntity/loadEntity` coordena a serialização binária própria
  (atributos globais, locais, componentes).
- A configuração do editor é persistida em JSON com **uma única fonte de
  verdade**: `Configuracion/ConfigPersistence.{h,cpp}` (JSON puro, sem estado)
  sobre `Configuracion/ProjectPaths.{h,cpp}` (caminhos), com
  `EditorConfig.{h,cpp}` como fachada estável que expõe `datos()` e
  `cargar*/guardar*` ao main, às cenas e aos testes. O **ciclo de vida dos
  projetos** (`asegurarEstructuraProyecto`, `asegurarEstructuraBase`,
  `renombrarProyecto`, `eliminarProyecto`) não é implementado no EditorConfig:
  são **delegações ao `ProjectManager`**, único dono do CRUD, das migrações da
  estrutura antiga e dos fallbacks de cópia entre dispositivos (a migração move
  para `Proyects/` as pastas soltas da raiz de dados; as pastas reservadas do
  motor —`Proyects`, `Configuraciones`, `Exportaciones`, `Mods`, `cache` (cache
  de mods), `logs`, entre outras— ficam excluídas por
  `ProjectPaths::esReservado`). A política de qual projeto fica aberto ao
  iniciar (menu, salvo `--proyecto`, e se é a primeira inicialização) fica
  isolada e sem disco nem UI em `Configuracion/ProyectoInicial.h`. A
  orquestração de todo o fluxo de projetos sobre essa fachada (o que fará ao
  iniciar, entrar, salvar, renomear, excluir, exportar e qual é o `imgui.ini`
  vigente) fica em `Proyectos/GestorDeProyectos` (extraído de `main.cpp`).
  Salva dois arquivos ao lado do binário (Linux e Windows), e cada campo vai
  para um ou outro conforme seja uma preferência da máquina ou do projeto
  aberto:
  `<directorioEjecutable>/FunshiEngine-DATA/Configuraciones/Configuracion.json`
  (**geral**: último projeto, idioma (código `es`/`en`), sensibilidade da
  câmera, sensibilidade de movimento e perfil de aparência) e
  `Proyects/<projeto>/Memory/ConfiguracionProyecto.json` (**por projeto**:
  operação e sistema de coordenadas do gizmo, janela de câmeras, estado
  aberto/fechado das janelas do `GUIManager` e câmera ativa por id).

Tolerante a arquivos ausentes ou corrompidos: os padrões ficam em
  `EditorConfig.h`/`ConfigPersistence.h`.
  A raiz `FunshiEngine-DATA` nem sempre é
  `<directorioEjecutable>/FunshiEngine-DATA`: `ProjectPaths::directorioBase()` a
  resolve testando se é possível escrever nela e, se não for, recorre à pasta de
  dados do usuário (`%APPDATA%` no Windows, `$XDG_DATA_HOME` ou `~/.local/share`
  no Linux). Ver "Resolução da raiz de dados" mais abaixo.
  - **Escrita atômica**: `ConfigPersistence::escribirJson` escreve em
    `<arquivo>.tmp` e renomeia por cima; uma interrupção no meio da escrita não
    deixa o JSON cortado nem temporários pendurados.
  - **Salvamento diferido da geral**: `EditorConfig::solicitarGuardadoGeneral`
    enfileira as mudanças ao vivo de Opções e `volcarGuardadoGeneral()` (chamado
    pelo main uma vez por frame) escreve no máximo uma vez a cada
    `kIntervaloEscritura` (250 ms); `guardarGeneral()` (Ctrl+S, saída, reset)
    grava o pendente sem esperar.
  - O layout `imgui.ini` também é salvo junto ao projeto (não no CWD).
- `Proyects/<projeto>/Memory/Rendimiento.json`: interruptores de desempenho do jogo (perfil, desenho, qualidade, sombras e física), editados na janela **Desempenho do projeto**. `Configuracion/ConfigRendimiento.h` (sem GL, header-only) o lê e escreve de forma atômica, limita cada valor à sua faixa e conserva as chaves que não conhece. O editor o carrega ao abrir o projeto e o jogo exportado a partir de `Data/Rendimiento.json` (os exportadores de desktop e Android o copiam). Sem o arquivo, os valores reproduzem o comportamento de sempre. O resto do motor o lê com `ConfigRendimiento::actual()`. Descarte de faces de trás (`dibujado.descarteCarasTraseras`): `MeshRendererDibujo` liga `GL_CULL_FACE` por desenho, exceto em materiais de dupla face (`IMaterial::esDobleCara()`, salvo como Material v4 `FMtD`; sem dupla face continua sendo escrito v3 `FMtC`), e inverte a frente com escala negativa. `ProjectManager` cria os projetos novos com o descarte ligado, e `AssimpMeshLoader` avisa se a maioria das faces de um modelo está invertida (`Mesh::proporcionCarasInvertidas()`). Com `dibujado.ordenarObjetos` a passada de cena junta as malhas visíveis e as ordena com `Rendering::ordenarDibujos` (`Rendering/Escena/OrdenDibujo`): opacas por faixa de distância, material e da frente para trás; transparentes no fim, de trás para a frente; os marcadores de depuração vêm depois. Sempre, sem interruptor: `ShaderProgram` não reenvia um uniform que já tem esse valor (só enquanto é o programa ativo), e uma região opaca que não chega ao esmaecimento do horizonte é desenhada sem mistura. Com `dibujado.instanciado` e se o backend tiver `glDrawElementsInstanced` (`IRenderBackend::soportaInstanciado()`), `Rendering::agruparInstancias` junta as cópias opacas sem ossos com a mesma malha, a mesma assinatura de material (`mezclarFirmaMaterial`: valores, não ponteiros) e o mesmo sinal de determinante; cada grupo é desenhado com `drawMeshInstanced` (matrizes nos atributos 7-10, `uInstanciado` no shader de malhas). `PasadaSombras` monta uma assinatura por mapa (`Rendering/Sombras/CacheSombras`: matrizes da luz, textura e resolução do mapa, cada malha e terreno que toca seu volume; com terreno também a câmera) e, com `sombras.estaticasCacheadas`, não redesenha o slot se a assinatura for a do último desenho completo; um projetor com ossos invalida a assinatura. Com `calidad.lod` e `calidad.lodAutomatico`, `Rendering/Mallas/NivelesDetalle` (meshoptimizer, bordas fixas) monta níveis de índices sobre os mesmos vértices; `MeshRenderer::obtenerGpu` os envia no mesmo EBO depois dos da malha (`MeshGPU::fijarIndicesBase`), e a passada de cena escolhe o nível com `DescarteObjetos::fraccionPantalla` e `elegirNivelDetalle` (também na chave do instanciamento).
- Pasta de um projeto: `Proyects/<projeto>/` com `Memory/` (cena, configuração
  do projeto e `imgui.ini`) e a raiz de assets `src<projeto>/` (meshes,
  texturas, materiais e as pastas de assets que o usuário criar: os perfis de
  efeito gerados a partir da janela de efeitos ficam em
  `src<projeto>/Particulas/` e os prefabs em `src<projeto>/Prefabs/`). Esses
  caminhos saem do `ProjectPaths` (`directorioSrc`, `directorioScripts`),
  inclusive para o exportador do jogo standalone, que os pede ali por meio de
  `Exportador/RutasExportacion.h` (lógica pura, header-only) em vez de
  compô-los a partir da pasta do projeto: compondo-os à mão, as cópias eram
  puladas em silêncio e o jogo exportado saía sem sons, sem os scripts do
  usuário e sem configuração.
- O motor só cria `Memory/`, `src<projeto>/` e sua pasta global de `Mods/`: as
  pastas de assets (`Sonidos/`, `Scripts/`, os `Mods/` do projeto) são criadas
  pelo usuário a partir do explorador. Os assets são referenciados por caminho,
  então nenhum depende de uma pasta específica.
- Limitação conhecida: a serialização binária tem versionamento **parcial**
  (vários componentes levam magic e versão e a cena valida o índice de forma
  estrita, mas não há versionamento global por tipo de componente nem validação
  formal de tamanhos): uma mudança na estrutura de atributos de um componente
  sem versão continua invalidando cenas salvas.

### Scripts dinâmicos

- `Script` (componente) orquestra o ciclo de vida do módulo e guarda os valores
  dos campos (`SerializeField`) na serialização binária da cena.
- `ScriptRuntime` registra os backends por extensão, compila/carrega o fonte e
  aplica hot reload comparando a data de modificação (mantém e reinjeta os
  valores pelo nome do campo).
- `IScriptBehaviour` define a interface: `onStart`/`onUpdate`/`onStop` e
  `camposReflejados()`; o motor injeta a tabela
  `MotorScript::ApiScriptGameObject` (nome, transform completo com getters de
  rotação/escala, log e controle horizontal/salto sobre `RigidBody`) e a tabela
  `MotorScript::ScriptServices` (áudio e música por caminho, busca de objetos
  por nome, id ou etiqueta e consulta de teclado via `InputScripts`, injetadas
  pelo `GameScene` ao iniciar a simulação) para que o script não linke contra o
  motor. As duas tabelas seguem versionamento APPEND-ONLY com um campo
  `version` final para guardas em tempo de execução. As posições da API de
  transform são locais. Durante o encerramento, o GameScene mantém os serviços
  até completar `onStop`, para os handles de áudio iniciados por scripts e
  depois desconecta o contexto, sem afetar a posse de áudio dos componentes.
  `InputScripts` expõe as bordas do teclado e o delta do mouse em pixels durante
  o frame atual.
-   `BehaviourReflection` implementa a reflexão por macros (`REFLECT_INICIO`,
  `CAMPO`, `ARRAY`, `GRUPO`, `GRUPOS`, `COMPONENTE`, `FIN`), a conversão de
  valores tipados e a serialização binária autodescritiva dos campos.
- Uma referência a um componente de outro objeto (`TagTipo::Componente`, macro
  `REFLECT_COMPONENTE(campo, "Tipo")`) é serializada pelo **nome do objeto
  dono**. O motor a resolve com dois ganchos que o `GameScene` injeta
  (`fijarResolverComponentes`): nome+tipo → ponteiro, e ponteiro → nome do dono.
- A API cobre propriedades físicas (massa, gravidade por corpo, atrito,
  freeze), gravidade global e gestão de objetos (criar/clonar/destruir,
  adicionar collider e corpo) com fila diferida para o fim do frame;
  `ClonadorObjetos` (cópia profunda por ida e volta de serialização) é
  compartilhado pelos scripts e pelo Ctrl+C/V do editor
  (`EditorController::duplicarObjeto`).
- `BackendCpp` compila o `.cpp` para `.so`/`.dll` com o compilador configurado e
  o carrega com `dlopen`/`LoadLibrary`; `BackendJava` (opcional,
  `-DFUNSHI_JAVA=ON`) compila com `javac` e executa sobre uma JVM carregada
  dinamicamente via JNI. O Java acessa as mesmas funções de objeto e serviços de
  cena por meio das funções nativas de `Nativo`, sem se linkar diretamente com
  os módulos. Os caches C++ e Java incluem a versão do runtime de scripts, de
  modo que uma mudança de API/runtime recompila os fontes e não oferece ABI
  binária entre versões do motor.
  A escolha do toolchain Java fica em `Behaviour/Backends/ResolucionJdk.h`, que é
  código puro (sem JNI, para poder testá-lo num teste headless): percorre as
  raízes candidatas numa ordem fixa e **pareia** `libjvm` e `javac` de uma mesma
  raiz, para que o `.class` seja compilado com o mesmo JDK que o executa (com
  dois toolchains diferentes, um `javac` mais novo que a JVM produz
  `UnsupportedClassVersionError`, que o motor reportava como "classe não
  encontrada"). `FUNSHI_LIBJVM` e `JAVAC` continuam mandando acima da busca; se
  a raiz escolhida não tiver `javac` (é um JRE), não se procura outro
  compilador. A biblioteca que o `FindJNI` entrega chega embutida como o caminho
  do **arquivo**, não como uma raiz: é resolvida à parte e só se esse arquivo
  existir na máquina, porque, passada pela lista de raízes, era sempre
  descartada (procurava `<arquivo>/lib/server/libjvm.so`). O texto que cruza a
  fronteira JNI (`NewStringUTF`) é convertido para UTF-8 com
  `std::filesystem::path::u8string`, que no Windows converte a codificação ANSI
  nativa para UTF-8; os caminhos que vão para `JavaVMOption` e para
  `Proceso::ejecutar` são deixados estreitos de propósito, porque essas APIs
  usam a codificação nativa.
  As flags com que o script é compilado ficam em
  `Behaviour/Backends/ComandoCompilacionCpp.h` e cumprem o mesmo contrato de CRT
  que o engine (`/MD` ou `/MDd` segundo a configuração, mais `/EHsc`): a
  reflexão cruza a fronteira da `.dll` com objetos STL que um módulo aloca e o
  outro libera, então um CRT diferente (p. ex. o estático `/MT`) separa os heaps
  e corrompe a memória.
- O editor (`SettingsScript`) desenha os campos refletidos (escalares, arrays,
  grupos, referências a `GameObject` e a componentes como o
  `InterfaceComponent`, atribuíveis arrastando do seu inspetor) e dispara a
  recompilação.
- Qual compilador é invocado é decidido por `BackendCpp::compilador()` com o
  mesmo critério do resto: `FUNSHI_CXX` do ambiente, se existir (manda
  sempre), o valor que o CMake embute **só se existir no disco** —o caminho
  embutido é o da máquina que compilou, e na do usuário não existe—, e senão
  `cl` do PATH quando há um toolset MSVC na máquina, ou `g++` nas demais
  plataformas. O ambiente do MSVC sai de `vcvars64EnRaices`, que procura
  `vcvars64.bat` dois níveis abaixo das raízes do Visual Studio
  (`<raiz>/<ano>/<edição>` e também as Build Tools, que ficam do mesmo jeito);
  com o Visual Studio presente, invoca-se apenas `cl`, porque o próprio ambiente
  do vcvars o coloca no PATH, então o motor não fica preso à versão instalada.
  As duas decisões ficam como funções puras em `ComandoCompilacionCpp.h`
  (`elegirCompilador` e `vcvars64EnRaices`, esta com as raízes por parâmetro)
  para poder testá-las com caminhos falsos, sem depender de um Windows.
- Os cabeçalhos que o script inclui ao ser compilado
  (`Behaviour/IScriptBehaviour.h` e os três que ele arrasta) são resolvidos com
  `RutaCabecerasScript`: o motor recebe a pasta de fontes por `FUNSHI_SRC_DIR`,
  que o pacote deixa como o nome relativo `include` e o editor resolve contra a
  pasta do executável (o build de desenvolvimento o sobrescreve com o caminho
  absoluto do checkout). Sem essa pasta o backend avisa antes de invocar o
  compilador, em vez de deixá-lo falhar com um `-I` inexistente.

### Interfaces de jogo web

As interfaces gráficas dos jogos (HUD) são escritas em HTML/CSS/JS e montadas
sobre um motor web embutido. O subsistema fica em `src/WebUI/` e segue o padrão
Strategy + registro dos backends de áudio e de scripts:

- O `InterfaceComponent` guarda só o caminho do `.html` (com seu
  posicionamento: âncora, deslocamento, tamanho e `z`); o motor web resolve os
  recursos relativos (CSS, JS, imagens) por conta própria.
- `IWebUIBackend` é o contrato do motor web: `ejecutarSubproceso` (papel de
  subprocesso do motor web, antes de tudo no `main`), `inicializar`
  (inicialização uma vez por processo, com o GL pronto), `bombear` (laço de
  mensagens por frame), `cargar`, `redimensionar`, `actualizar`,
  `establecerEstado` (entrega o estado JSON à página), `leerSalida` (recolhe
  `FunshiUI.salida`), `render` (que retorna o handle de textura para o ImGui), o
  input neutro (mouse com `BotonRatonWebUI`, roda, teclado por código GLFW e
  foco), `descargar` e `apagar`. Nenhum desses métodos tem comportamento
  padrão: cada backend os declara, de modo que um backend incompleto não
  compila em vez de herdar um silêncio que o motor não vê.
- `WebUIRuntime` é a fachada de despacho: mantém um registro de backends e
  seleciona o ativo (por configuração, recorrendo ao nulo diante de um nome
  desconhecido). Expõe o ciclo global (`ejecutarSubproceso`, `inicializar`,
  `bombear`, `apagar`, que `main.cpp` e `main_juego.cpp` invocam) e repassa o
  ciclo de cada vista ao backend ativo. É a única porta que o resto do motor
  usa.
- `BackendNullWebUI` roda o ciclo completo sem motor web nem GL, para testes
  headless e CI.
- `BackendCefWebUI` é o backend real sobre o CEF 154 (Chromium): uma janela
  off-screen (OSR) por vista, bitmap BGRA para textura via `updateTexture2D`,
  saída JS por sentinela no `console.log`, teclado por mapa GLFW→VK. Fica na sua
  própria unidade C++20 (`BackendCef.cpp`, pimpl sem cabeçalhos do CEF no
  resto) e só é compilado com `-DFUNSHI_CEF=ON` (requer `-DFUNSHI_WEBUI=ON`); o
  CMake baixa a distribuição fixada sob o diretório de build e copia o runtime
  ao lado do binário. Sem CEF o runtime recorre ao nulo.
- `EstadoInterfaces` guarda, por interface viva, duas árvores JSON: o
  **estado** que o motor entrega à página e a **saída** que a página devolve.
  São manipuladas por caminhos no estilo JSON Pointer. É lógica pura (pimpl +
  nlohmann), sem GL nem backend, e os scripts a manipulam pela tabela de
  serviços.
- `VistasWebUI` governa as vistas vivas de uma cena (uma por interface ativa):
  registra-as, recarrega ao mudar o caminho do `.html` ou ao mudar o arquivo no
  disco (selo `mtime`, padrão `cambioElFuente` dos scripts), redimensiona,
  entrega o estado pendente, recolhe a saída, avança e descarta as que deixam
  de estar ativas.
- `GameScene` recolhe as interfaces ativas (`InterfacesJuego`), sincroniza
  `VistasWebUI` com o tamanho da área de jogo e seu `EstadoInterfaces`, e
  desenha cada vista com sua textura via a *draw list* do ImGui, respeitando a
  ordem por `z`. No editor, além disso, pinta a janela acoplável `Vista da
  interface` com a vista da interface selecionada (prévia + input local com
  foco por hover).

---

## 5. Dependências externas

| Dependência | Uso | Integração |
|---|---|---|
| GLFW | Janela, contexto OpenGL e eventos de input | `find_package(glfw3)` |
| OpenGL 3.3 core | Renderização (shaders, VBO/VAO, FBO) via `GLFuncs` | `find_package(OpenGL)` (sem GLU) |
| Bullet Physics | Física e colisões (btDiscreteDynamicsWorld) | `find_package(Bullet)` com fallback para os targets clássicos. É compilado **sem RTTI** (o vcpkg instala `bullet3` com `USE_MSVC_DISABLE_RTTI=ON`), então as shapes são identificadas pelo "shape type" (`TiposShapeBullet`) e nunca com `dynamic_cast`. |
| Assimp | Carregamento de modelos 3D (opcional via `USE_ASSIMP`) | `find_package(assimp)` |
| GLM | Matemática de Transform e câmeras (`GLM_ENABLE_EXPERIMENTAL`) | Usa `External/glm` se existir; senão, o `find_package(glm)` do sistema |
| nlohmann/json | `EditorConfig` (persistência de configuração) | Incluído em `External/nlohmann` |
| Dear ImGui | Interface do editor | Integrado em `src/ImGui/` |
| ImGuizmo | Gizmos de transformação | Integrado em `FunshiEngineGL/ImGuizmo/` |
| ncurses / X11 | Linkagem no Linux | `find_package(Curses)` + X11/Xrandr/Xi |

No Windows também são linkados `opengl32` e `dbghelp` (stack traces de
`RuntimeException`). `glu32` já não é linkado: sem modo imediato, não resta
nenhum `glu*` em uso.

---

## 6. Organização do código

A convenção geral é um par `.h`/`.cpp` por classe. As exceções são:

- Estruturas de dados genéricas, que devem ser header-only para a instanciação de templates.
- Componentes pequenos e algumas interfaces GUI, parcialmente inline pelo acoplamento atual.
- Cabeçalhos de terceiros, que mantêm a organização original.

### 6.1 Subpastas por módulo

Os módulos com muitos arquivos são agrupados em subpastas por responsabilidade
(nenhum nível de pasta junta mais de uma dezena de arquivos soltos):

| Módulo | Subpastas |
|--------|-------------|
| `Objetos/Componentes/` | `Nucleo/` (Component, ComponentFactory, CatalogoComponentes), `Escena/` (Transform, CameraComponent, Light, Grid), `Render/` (Model, Material(es), resolvedores, Color, Skybox, SpriteRenderer), `Audio/`, `Interfaz/` (InterfaceComponent, CanvasUI), `Juego2D/` (Tilemap, Animador2D), `Efectos/` (EmisorParticulas, EfectoPantalla), `Scripting/` (Script), `Colliders/`, `RigidBody/`, `Sombras/` |
| `Rendering/` | `Lineas/`, `Mallas/` (MeshGPU, MeshRenderer, DibujoModelo), `Cielo/`, `Render2D/` (Sprite, Tilemap, Partículas, UI), `Escena/` (SceneRenderer, RenderTarget, ProyeccionCamara, DescarteObjetos), `Texturas/`, `Sombras/`, `Shaders/`, `Backend/`, `Preview/`, `Efectos/` (EfectosPantalla, PasadaEfectos, ResolucionEfectos, ReflexionUniforms, VistaPreviaEfecto, PlantillaEfecto), `Estadisticas/` (EstadisticasCuadro) |
| `Comandos/` | `Objetos/`, `Componentes/`, `Transform/` (`IComando.h` e `GestorComandos.h` na raiz) |
| `Scenes/` | `Serializacion/`, `Editor/` (EditorController, GizmoController), `Registro/` (SceneRegistry), `Juego/` (InterfacesJuego, CameraFrameSafety, Canvas3D, PlanoCanvas); `GameScene` na raiz |
| `Assets/` | `Mallas/`, `Imagenes/`, `Tiles/` (`AssetPath.h` e `AssetException.h` na raiz) |
| `Mods/` | `Formato/` (ZIP, manifesto, versão), `Carga/`, `Api/` |
| `FileManager/` | `Portapapeles/`, `Drop/`, `Procesos/` |
| `Particulas/` | `Perfil/` (leitura/escrita do perfil) |

### 6.2 Arquivos divididos por tamanho

Nenhum arquivo próprio do motor passa de 450 linhas (os de terceiros —ImGui,
miniaudio, stb, json, miniz, ImGuiColorTextEdit— ficam como vêm). A exceção é
`Localizacion/Textos.inc`: é um arquivo de dados com todos os textos e cresce a
cada idioma, então não é dividido. Uma classe grande é repartida em várias
unidades com o mesmo prefixo e uma responsabilidade cada, por exemplo
`GameScene.cpp`, `GameSceneSimulacion.cpp`, `GameSceneCamaras.cpp`,
`GameSceneGUI.cpp`, `GameSceneUpdate.cpp`, `GameSceneScripts.cpp` e
`GameSceneFrame.cpp`. O que elas compartilham (includes, constantes, funções
auxiliares) fica num cabeçalho interno `<Nome>Detalle.h` que só essas unidades
incluem:

- as auxiliares sem estado ficam com linkagem interna (uma cópia por unidade);
- as que têm estado próprio (variáveis `static` locais) e as variáveis globais
  da unidade original têm uma única definição e são declaradas `extern` no
  cabeçalho interno;
- os tipos que as unidades compartilham vão no namespace `<Nome>Detalle`.

O editor começa em `main.cpp` (`EjecutarMotor`), que cria os objetos e chama as
fases de `MainArranque.cpp`, `MainGUI.cpp` e `MainBucle.cpp` com um
`ContextoEditor` (ver `MainDetalle.h`).

`CMakeLists.txt` descobre automaticamente os `.cpp` e `.h` sob `src/` por meio
de `GLOB_RECURSE CONFIGURE_DEPENDS`. Os novos arquivos de implementação entram
no build sem enumerá-los à mão. Os arquivos do ImGui são reunidos à parte a
partir de `src/ImGui/` e os do ImGuizmo a partir de `ImGuizmo/` (fora de
`src/`).

Além do executável, o projeto define **cinquenta e um targets de teste
headless** registrados no CTest (`scripts-java-tests` só é registrado com
`-DFUNSHI_JAVA=ON`; vinte e sete deles só existem com `BUILD_ENGINE=ON`
—`catalogo-componentes-tests`, `comandos-tests`, `emisor-particulas-tests`,
`escena-serializacion-tests`, `exportacion-tests`, `iconos-componentes-tests`,
`iluminacion-tests`, `inspeccion-escena-tests`, `interface-component-tests`,
`interfaces-juego-tests`, `malla-regiones-tests`, `manifiesto-assets-tests`,
`materiales-regiones-tests`, `orquestador-estado-tests`, `prefab-tests`,
`preview-material-tests`, `primitivas3d-tests`, `scripts-java-tests`,
`serializacion-tests`, `shaders-tests`, `sombras-tests`, `tema-tests`, `widgets-tests`, `rotacion-euler-tests`,
`tilemap-tests`, `canvas-tests` e `webui-runtime-tests`—; os vinte e
quatro restantes também compilam com `BUILD_ENGINE=OFF`):

- `filemanager-tests` (190 no Linux; 181 no Windows com MinGW, 183 com MSVC):
  exercita `GestorDeArchivos`/`FileManager`/`FileSystemWatcher` contra um
  projeto temporário, sem janelas nem pilha gráfica; inclui o arrasto com
  invalidação explícita do cache da grade nas pastas de origem e destino, a
  renomeação por clique direito nas vistas do explorador e a criação de pastas
  (`CrearCarpeta`, compartilhada pela árvore e pela grade: valida o nome, avisa
  do nome repetido sem fechar o modal e sobe o contador uma só vez). Também a
  lógica pura de `SelectorArchivoCubemap` (filtro de extensões do cubemap e
  aviso de faces faltando ou de resoluções diferentes), que, por ficar fora do
  desenho do modal, é exercitada aqui sem criar contexto do ImGui.
- `importar-proyecto-tests` (24): "Importar projeto" de Configurar projeto.
  Reconhece o projeto pela pasta ou pelo `.fnep` (também uma pasta renomeada à
  mão), rejeita o que não é projeto, o inexistente e o que já está em
  `Proyects/`; a cópia deixa um só `.fnep` com o nome correto, não mexe na
  origem nem deixa a pasta temporária; com outro nome, renomeia `src<Nome>`; um
  nome repetido ou inválido não importa nada.
- `importar-archivos-tests` (45): a importação de arquivos que vêm de fora do
  projeto (arrastados do explorador do sistema ou colados com Ctrl+V): a cópia
  não sobrescreve nada e gera um nome único (`a.txt` → `a (1).txt`), as pastas
  são copiadas recursivamente, uma origem inexistente dá erro sem abortar o
  resto, e os parsers da área de transferência são testados como funções puras
  (o `text/uri-list` do Linux com caminhos com espaços e não ASCII, e o bloco
  `DROPFILES` do Windows em ANSI e em UTF-16, com sua conversão para UTF-8).
- `proceso-tests` (30): o runner de processos sem shell `Proceso`: ida e volta
  de argv byte a byte (o binário se relança copiado numa pasta com espaços, com
  argumentos hostis), exit codes, truncamento do log, o modo "acrescentar ao
  final" (várias etapas escrevem no mesmo arquivo sem se sobrescrever), `cwd`,
  ambiente extra, tabela de `citar()` e, no Windows, a receita crua do
  `cmd.exe` para a coleta do vcvars.
- `configuracion-tests` (174): ida e volta do JSON do `EditorConfig` (geral e
  por projeto, com `ConfigPersistence`/`ProjectPaths`), carga tolerante com
  arquivos ausentes/corrompidos/parciais, prioridade das chaves modernas sobre o
  `menu/*` legado, `restablecer`, escrita atômica e salvamento diferido, a
  política de projeto inicial `ProyectoInicial::resolver`, as cores do céu
  (mantidas como foram salvas —um céu claro incluído— e só os componentes fora
  de `[0, 1]` são limitados), a comparação de prefixos `rutaBajo` (no Windows
  `/` e `\` equivalem e maiúsculas e minúsculas são ignoradas; no Linux
  continua diferenciando), e a escolha da raiz de dados
  (`ProjectPathsDetalle::elegirRaizDeDatos`: ao lado do executável se ali for
  possível escrever; senão, a pasta de dados do usuário, migrando o que já
  houvesse ao lado do executável).
- `eventbus-tests` (17): assinatura/publicação/cancelamento do canal tipado da GUI.
- `menu-tests` (91): lógica pura do menu (tradução, observer de mudanças —sem
  notificar ao reaplicar uma aparência idêntica— e reset) e `Localizacion`
  (idiomas numerados, posição `numeroIdioma * N + texto`, recurso ao idioma 0,
  migração de nomes antigos de idioma).
- `assetmanager-tests` (95): cache Flyweight de meshes (caminhos `AssetPath`,
  com os prefixos UNC e `\\?` preservados ao normalizar) e geometria de `Mesh`
  com `computeBounds`, `computeNormals` —incluindo o modo `soloFaltantes` para
  assets que misturam submalhas com e sem normais— e `computeTangents`; registro
  compartilhado com um loader artificial.
- `texturemanager-tests` (15): cache Flyweight de imagens de CPU (sem entrar na
  pilha gráfica).
- `estructuras-tests` (91): `ListaDE`, `ArbolEnlazado`, `PriorityListaDE`,
  `MinHeap`/`MaxHeap`, `ListMergeSort` e `ArbolBinarioEnlazado`; mais o contrato
  de `Throwable` (a mensagem chega intacta a quem captura a exceção como
  `std::exception`).
- `rendering-tests` (199): geometria das linhas do pipeline moderno
  (`LineBuilder`): expansão de cada segmento no quad que o shader alarga, cor
  por extremo (esmaecimento da grade), polilinhas, arestas com índices fora do
  intervalo e caixa de 12 arestas; mais a guia de eixo (`GuiaEje`): origem e
  direção no mundo, direção local girada com o objeto, normalização frente à
  escala, cores por eixo, a cor efetiva que afasta o eixo de uma grade da mesma
  cor sem perder a convenção (X vermelho, Y verde, Z azul) nem sua opacidade,
  recorte da reta até o horizonte com a distância 3D à câmera, esmaecimento por
  vértice e as rejeições defensivas (eixo inválido, NaN/Inf, eixo degenerado,
  horizonte degenerado, reta fora do horizonte); mais o esmaecimento do piso
  (`Difuminado`): o início derivado em proporção constante do raio escolhido, o
  raio limitado (finito, enorme, negativo e nulo) e a forma da curva, que não
  depende do raio; mais as cores efetivas do céu em degradê (`Cielo`): os dois
  extremos com P/B e tema resolvidos; e a identidade do cubemap do Skybox
  (`CacheCubemap`): a chave que decide de quanto em quanto voltar a enviá-lo à
  GPU só muda se mudar um caminho ou sua data de modificação; e quais ajudas a
  vista da cena desenha com Sombreado | Malha e Grade | Gizmos
  (`OpcionesVistaEscena`), nenhuma no Jogo. Só CPU, sem OpenGL.
- `scripts-tests` (173): reflexão `SerializeField` (escalares, arrays, grupos
  aninhados e referências a componentes por `REFLECT_COMPONENTE`, com sua
  resolução pelo nome do objeto dono) e sua ida e volta binária; o contrato de
  flags com que o `BackendCpp` compila os scripts (CRT, `/EHsc`, família de
  compilador, ARGV montados sem shell nem redirecionamento); a resolução da
  pasta de cabeçalhos do script (`RutaCabecerasScript`: absoluta do checkout ou
  nome relativo `include` resolvido contra a pasta do executável no app
  instalado); a descoberta do toolset MSVC da máquina do usuário
  (`vcvars64EnRaices`, com as raízes por parâmetro para poder testá-la com uma
  árvore falsa: dois níveis, que é onde ficam as Build Tools, e a primeira raiz
  por preferência) e a decisão de qual compilador é invocado
  (`elegirCompilador`: override do ambiente, valor embutido só se existir no
  disco, `cl` do PATH se houver toolset, ou `g++`); a coleta do ambiente do
  vcvars (receita crua do `cmd`, parser UTF-16, bloco multi-sz); o contrato da
  sondagem do toolchain (dispositivo nulo `NUL`/`/dev/null` aberto pelo runner,
  sem `std::system`); o pareamento de `libjvm` e `javac` de uma mesma raiz de
  JDK (`ResolucionJdk`, com seus overrides por ambiente e a dedução da raiz a
  partir do caminho da biblioteca nos layouts POSIX e Windows, que o compilador
  passado ao processo seja executável, e que a biblioteca embutida pelo CMake
  —que é o caminho do arquivo, não uma raiz— só seja usada se esse arquivo
  existir na máquina, como último recurso) e a paridade do requisito de JDK do
  instalador (que exige `jvm.dll` **e** `javac.exe`).
- `scripts-runtime-tests`: compila um `.cpp` real com o `BackendCpp`, carrega-o
  com `dlopen`/`LoadLibrary` e executa o ciclo + hot reload, verifica que um
  segundo componente sobre o **mesmo** fonte reutiliza o artefato já atualizado
  em vez de linká-lo de novo, e que sem os cabeçalhos do motor o backend avisa
  com sua própria mensagem (SKIP 77 só se a sondagem do compilador do build
  falhar; com MSVC, o `BackendCpp` obtém o ambiente do toolset a partir do
  `vcvars64.bat`).
- `scripts-java-tests`: teste ponta a ponta do backend Java (JNI); só com `FUNSHI_JAVA=ON`.
- `model-serialization-tests` (16): serialização binária do componente `Model`
  (caminho com prefixo de tamanho; regressão do core dump ao carregar cenas com
  caminhos longos).
- `audio-tests` (25): `AudioEngine` com `NullAudioBackend` (contrato da fila de
  comandos: reprodução por caminho, handles, enfileiramento, parada, volume) e a
  fila de música com um backend falso (a lista de faixas por caminho, sua
  reprodução, o bus, o silêncio, a parada e o tick da cena).
- `interface-component-tests` (16): serialização binária do
  `InterfaceComponent` (caminho do `.html` + posicionamento): ida e volta do
  formato novo e leitura do formato antigo (só o nome) sem consumir bytes a
  mais, o que desalinharia o resto do objeto.
- `interfaz-ui-tests` (113): a interface de jogo nativa (CPU pura, roda também
  no build sem motor): o posicionamento dos widgets com as nove âncoras e seu
  deslocamento, o recálculo do layout quando o tamanho da tela muda, a busca por
  identificador, a mudança de texto e de visibilidade, o acerto do mouse sobre
  um widget e a borda de pressão (um clique é marcado só no frame em que
  ocorre), o empilhamento (o widget de cima recebe o mouse) e o widget invisível
  (não é desenhado nem recebe o mouse).
  Também a edição com o mouse: o enquadramento da tela na vista, mover,
  redimensionar a partir de cada borda com a oposta parada e mover o pivô sem
  mover o retângulo.
- `canvas-tests` (99): o Canvas montado a partir da hierarquia: só são
  coletados os Canvas ativos que não estão pendurados em outro, a ordem de
  desenho, os retângulos e a escala para outra resolução, o botão com sua
  imagem e seu texto, que painéis e imagens bloqueiem o mouse e os textos não,
  e que os elementos só sejam adicionados dentro de um Canvas.
  Também os elementos resolvidos com o retângulo do pai, o Canvas mais
  externo de um objeto e se ele está dentro de um Canvas no modo Tela.
  Também o plano dos modos Câmera e Mundo, o corte do raio, a ordem dos
  impactos e a oclusão por um `CubeCollider`.
- `atlas-tests` (26): o atlas SDF de `AtlasFuente`: glifos ASCII, Latin-1 e €,
  a troca por `?`, a largura de um texto, a leitura de UTF-8, a quebra de
  linhas e a geometria de um painel e de um texto sobre o plano.
- `barra-progreso-tests` (8): `BarraProgresoTexto` (formato da barra da janela
  Estado, limitado diante de `hecha > total` e `total == 0`).
- `webui-runtime-tests` (57): `WebUIRuntime`, `VistasWebUI` e
  `EstadoInterfaces` sobre o backend nulo: seleção de backend com recurso ao
  nulo diante de um nome desconhecido, ciclo de vida de uma vista sem motor web
  (`cargar`→`actualizar`→`render`→`descargar`), o gestor de vistas de uma cena
  (registro, recarga ao mudar o caminho do `.html` ou ao mudar o arquivo no
  disco por `mtime`, redimensionamento e descarte das que deixam de estar
  ativas), o estado por interface por caminhos JSON Pointer e a troca do estado
  pendente/esquecido no ciclo de vistas.
- `shaders-tests` (35): o pré-processador de `#include` do GLSL embutido (o
  include é inserido no lugar; os aninhados, o include inexistente, o ciclo e o
  limite de aninhamento dão erro limpo) e o gestor de shaders (um programa por
  nome, compilado uma vez e compartilhado entre os que o pedem).
- `sombras-tests` (91): a matriz da luz (vista a partir da luz e projeção
  ortográfica, com os casos degenerados: luz sem direção, raio ou alcance
  inválidos), a direcional ajustada à grade de texels, a spot em perspectiva,
  as 6 faces do cubemap com a convenção do OpenGL, o componente `Sombras` com
  seus ajustes e a seleção de projetores (o limite de mapas e a ordem em que
  são escolhidos).
- `musica-tests` (84): o reprodutor de música com um backend falso: a lista
  ordenada de faixas (por caminho), a reprodução, o crossfade (a faixa que sai
  abaixa enquanto a que entra sobe), a passagem automática para a faixa seguinte
  quando a atual acaba ou quando só falta o fade, o fim da lista (com ou sem
  repetição), a parada com e sem fade e o volume do bus.
- `iluminacion-tests` (17): a coleta das luzes da cena (a ordem em que são
  percorridas, os dados que saem do `Transform` de cada objeto e o limite de
  slots) e o paralelismo entre a lista de luzes e a de donos: a passada de
  sombras usa o índice da luz para saber a que luz pertence cada mapa, então as
  duas listas não podem se separar.
- `tema-tests` (39): `TemaEditor` (aplicação do perfil `Apariencia`): o destaque
  chega a todos os papéis do ImGui e o modo P/B deixa a paleta monocromática; a
  escala da interface não se acumula ao reaplicar e fica limitada.
- `widgets-tests` (59): controles do Inspetor (`GUI/Widgets`): a caixa deixa o
  cabeçalho como último item, respeita o seu estado inicial, encolhe a borda
  direita do conteúdo e não deixa a lista de desenho dividida; o rótulo ocupa 38%
  e os vetores terminam alinhados na borda.
  Também cobre os grupos segmentados (`anchoGrupo` mede o que é desenhado, sem
  clique não mudam), a caixa `hastaAbajo` que chega ao fundo sem barra de rolagem
  e a lógica dos painéis: busca sem maiúsculas, ícone do objeto, trilha do
  Conteúdo e agrupamento do Console.
- `rotacion-euler-tests` (30): conversão da rotação do `Transform` (ângulo + eixo)
  para graus de Euler e de volta, comparando as matrizes que o motor monta.
- `idiomas-tests` (25): os seis idiomas de `Textos.inc` em ordem e com seu
  próprio nome, nenhum texto sem tradução, os mesmos `%` que o idioma 0 e um
  glifo no Noto Sans / Noto Sans JP para cada caractere de cada texto.
- `comandos-tests` (77): undo/redo do editor (7 comandos, cadeia de redo
  múltipla, limite de 50 entradas e descrição do comando aplicado).
- `manifiesto-assets-tests` (37): manifesto `SceneAssets.json` (ida e volta JSON
  de malha, texturas, script e as seis faces do cubemap, tolerância a
  manifestos corrompidos e precedência sobre o `.db`).
- `mods-tests` (243): sistema de mods `.fmod`: parsing e validação de
  `ManifiestoMod.json` (campos obrigatórios, `esquemaVersion`, `id` com formato
  `Autor.Nome`, `tipo` nativo), semver e intervalos (`versionMotor`,
  `versionMin`), leitura do manifesto a partir do ZIP e extração com rejeição de
  caminhos `../`/absolutos (anti zip-slip), e descoberta em `Mods/` com ordem
  topológica, detecção de ciclos, rejeição de `id` duplicado, verificações de
  dependência/conflito/versão do motor, âmbito motor vs projeto e relatório ao
  `RegistroDiagnosticos`. Os `.fmod` de teste são gerados com o escritor do
  miniz. A carga nativa é exercitada com binários reais: os targets
  `mods-test-plugin-a/b` (bibliotecas compartilhadas que exportam
  `funshi_mod_api`) e `mods-test-plugin-sin-simbolo` são empacotados como
  `.fmod` e carregados de verdade, cobrindo a extração para o cache, a
  inicialização, a ordem inversa de descarga e as rejeições (sem ponto de
  entrada, sem binário no pacote, sem o símbolo exportado). O registro de
  painéis e a tabela de serviços são cobertos à parte: registro de painéis (com
  sua chave de janela única por mod e painel), atribuição ao mod em execução,
  estado aberto/fechado por janela, retirada dos painéis ao descarregar o mod,
  `version` em offset fixo, e o repasse das consultas de dados da cena à fonte
  injetada.
- `orquestador-estado-tests`: transições de Depuração/Jogo, pausa, solicitação
  consumível de Reset, fim/Escape por estado, teclas do editor e atalhos frente
  ao ImGui.
- `escena-serializacion-tests` (358): ida e volta completa da cena (salvar →
  recarregar → manter nome, id e hierarquia), defesas do índice de cena (linhas
  corrompidas puladas com aviso, autocura de filhos com id 0), abertura avisada
  de arquivos `Binario` inexistentes sem `std::remove()` destrutivo, a
  reescrita de referências ao mover/renomear (script, malha e textura sob o
  prefixo reposicionado, os demais intactos), a cura de referências quebradas ao
  carregar (uma só coincidência do nome sob a raiz → repara; várias ou nenhuma →
  não adivinha e avisa), a resolução do componente `Model` com a matriz mundial
  do objeto e a separação do evento estrutural (`ComponentStructureChanged`) do
  de propriedade no bus de cena: editar um campo não reconstrói os painéis do
  Inspetor e adicionar um componente cria apenas o que falta. Cobre também o
  reparentamento: preserva a pose mundial reescrevendo o local como
  `inverse(pai) × mundo` (os descendentes não pulam), atualiza o corpo físico do
  objeto e deixa o local consistente no disco. Verifica também a tabela de
  serviços de scripts: a música é reproduzida por caminho (com e sem motor de
  áudio conectado) e o volume do bus e a detecção são aplicados.
- `diagnostic-registry-tests` (32): `RegistroDiagnosticos`: registro de eventos
  de diagnóstico (nível, módulo, timestamp UTC), histórico JSONL com retenção e
  leitura limitada, deduplicação por chave, o despejo de `RuntimeException` e o
  log por projeto (trocar de arquivo recarrega só esse log).
- `catalogo-componentes-tests` (52): a tabela única que declara, por componente,
  sua dimensão (2D/3D), requisitos, criador e painel: descritores completos e
  sem nomes repetidos, `ComponentFactory` criando a partir do catálogo
  (tolerando o prefixo do MSVC e o alias retrocompatível), tipos desconhecidos e
  requisitos não cumpridos retornando nullptr, e o filtro por dimensão e os
  submenus.
- `tilemap-tests` (57): tileset JSON no estilo Tiled (parsing, geometria da
  grade, flag de solidez por tile), camadas e pintura por célula, cozimento da
  malha (uma malha por tilemap, um quad por tile), ida e volta binária e a shape
  composta do `TilemapCollider`.
- `interfaces-juego-tests` (9): a coleta de interfaces de jogo (HUD):
  `InterfacesJuego::recolectarDeEscena` sobre a lista de objetos da cena (lista
  nula ou vazia sem resultados, objetos sem `InterfaceComponent` que não
  contribuem, uma cena com várias interfaces que as devolve TODAS ordenadas por
  z e as interfaces sem caminho ou inativas omitidas sem cortar o percurso).
- `prefab-tests` (103): sistema de Prefabs: ida e volta salvar → instanciar
  mantendo nome, tag, hierarquia, componentes e `Transform`, mais o cache da
  `PrefabLibrary`, a validação de arquivos corrompidos e a atualização como
  varredura somente leitura (sem pasta `Prefabs/` nada é criado); a API de
  scripts `listarPrefabs` com armazenamento estável (válido até a chamada
  seguinte).
- `particulas-perfil-tests` (38): o escritor de perfis de efeito
  (`EscritorPerfil`) e o ciclo completo até o emissor: ida e volta
  arquivo↔memória campo por campo, rejeição das mesmas invariantes que a carga
  impõe, carga por `setRutaPerfil` (o caminho do drag & drop do inspetor) e
  manutenção do caminho do perfil na serialização binária.
- `terminal-emulator-tests` (24): grade VT do `TerminalEmulator`: CR/LF,
  posicionamento e consulta do cursor (`H`/`DSR`), sequências SGR (cor, negrito,
  fundo) e apagamento; CSI 1K com o cursor em wrap pendente, grade recém
  redimensionada às dimensões padrão, e tela alternativa com resize (cursor
  restaurado limitado).
- `terminal-session-tests` (14): E/S real do pseudoterminal (`forkpty` no POSIX,
  ConPTY no Windows): rejeições determinísticas, inicialização, eco do comando e
  sua saída pelo PTY, e que `detener()` não trava nem perde a saída emitida
  durante o fechamento (SKIP 77 se o ConPTY não estiver disponível).

Os **vinte e cinco** targets que só existem com `BUILD_ENGINE=ON` são os que
linkam `funshi_engine` (`comandos-tests`, `escena-serializacion-tests`,
`serializacion-tests`, `catalogo-componentes-tests`, `tilemap-tests`,
`interfaces-juego-tests`, `prefab-tests`, `iluminacion-tests`,
`exportacion-tests`, `iconos-componentes-tests`, `malla-regiones-tests`,
`materiales-regiones-tests`, `preview-material-tests`, `primitivas3d-tests`,
`emisor-particulas-tests`, `inspeccion-escena-tests` e `canvas-tests`), os
que precisam de glm (`interface-component-tests`, `webui-runtime-tests`,
`shaders-tests` e `sombras-tests`), os que compilam as fontes do ImGui
(`tema-tests`), os que usam só o core de diagnóstico
(`manifiesto-assets-tests` e `orquestador-estado-tests`) e o backend Java
(`scripts-java-tests`). O resto compila suas fontes diretamente
(`barra-progreso-tests` entre elas) e roda também com `BUILD_ENGINE=OFF`: com o
motor há 47 suítes que são executadas (49 registradas, duas desabilitadas) e
sem ele 23 (24 registradas, uma desabilitada).

A opção `BUILD_ENGINE=OFF` compila só os testes (útil na CI e em plataformas
sem as bibliotecas gráficas), e `ENABLE_ASAN` (ON por padrão em Debug) ativa
ASan+UBSan no GCC/Clang.

---

## 7. Fluxo de dados principal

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

## 8. Padrões aplicados e limites atuais

| Padrão | Aplicação atual | Efeito arquitetônico |
|---|---|---|
| RAII / posse explícita | `unique_ptr` em `GameScene`, `SceneRegistry`, `GUIManager`, `FileManager`; colliders e corpos do Bullet gerenciados por `Collider`/`RigidBody` | Donos claros e liberação automática. |
| Composite | Árvore n-ária de `GameObject` em `ArbolEnlazado` | Modela a hierarquia pai-filho e as transformações aninhadas. |
| Registry / Repository | `SceneRegistry` | Centraliza busca, posse e operações de cena. |
| Controller | `EditorController` | A GUI não coordena mutações diretamente; a física é registrada aqui. |
| Factory | `ComponentFactory`, `GameObjectFactory` | Reduz `new` concretos na GUI e na serialização. |
| Facade | `PhysicsEngine` (PIMPL) e `FileManager` | Ocultam o Bullet e o sistema de arquivos atrás de operações do domínio. |
| Adapter | `BulletPhysicsAdapter` | Permite substituir o backend de física sem modificar o `PhysicsEngine`. |
| Strategy | `IPhysicsBackend` | Contrato de backend injetado pelo construtor (com nullptr é possível montar a fachada sem mundo). |
| MVP | Pacote `MenusGUI` (`MenuModel`/`MenuView`/`StartMenuPresenter`) | Lógica do menu testável, independente do ImGui/GLFW. |
| Observer | `EventBus` (baseado em tokens) | Desacopla notificações de cena e seleção entre subsistemas. |
| State | `ApplicationStateMachine` | Explicita os modos principais da aplicação. |
| Flyweight / Cache | `AssetManager` (meshes) e `TextureManager` (imagens) | Recursos de CPU compartilhados por caminho (`AssetPath`) com loader injetável e liberação por contagem de referências. |
| Service (injeção) | `GestorShaders` (dono dos programas) e `TextureManager` | Os renderers recebem os recursos por setter em vez de procurá-los por conta própria: um programa por nome, compilado uma vez e compartilhado, e o backend de render é injetado em vez de ser localizado por um global. |

O backend de render (`IRenderBackend`) chega **injetado** pelo caminho que vai
do `main` à cena: o `main` o passa ao `GameScene`, este ao `SceneRenderer` e
dali aos renderers e aos recursos de GPU (`MeshGPU`, `TextureGL`, `LineBatch` e
`RenderTarget`, que o recebem ao serem construídos). Assim esses recursos não
dependem de um global e podem ser testados com um backend falso. O global
`activeBackend()` fica só nos pontos que ainda não foram migrados (a janela, a
inicialização, os ícones da GUI, o backend web e o desenho do wireframe dos
colliders).

Ainda não estão implementados:
- `Visitor` para inspetores extensíveis (hoje os painéis do inspetor são
  construídos com `dynamic_cast` sobre cada tipo de componente, e o catálogo
  declarativo `CatalogoComponentes` cobre o resto).

### 8.1 Resolução da raiz de dados

Todos os dados do usuário (projetos, cenas, configurações, `imgui.ini`) saem de
uma única raiz, `FunshiEngine-DATA`, e toda a hierarquia de caminhos sai de
`ProjectPaths::directorioBase()`. Essa função **resolve** a raiz em vez de
calculá-la:

1. Parte de `<directorioEjecutable>/FunshiEngine-DATA`, a localização
   histórica.
2. Verifica se pode **escrever** ali. Não basta o diretório existir e ser
   legível: um arquivo de teste é aberto e fechado, porque em
   `C:\Program Files` a pasta é legível e mesmo assim o processo não consegue
   criar nada dentro (o instalador a criou com as ACLs de `Program Files`; o
   executável não tem manifesto de elevação).
3. Se não puder, recorre à pasta de dados do usuário:
   `%APPDATA%\FunshiEngineGL` no Windows, `$XDG_DATA_HOME/FunshiEngineGL` ou
   `~/.local/share/FunshiEngineGL` no Linux e no macOS. O instalador do Windows
   é por usuário (`PrivilegesRequired=lowest`), então numa instalação normal o
   ponto 2 se cumpre e a pasta fica em `%LOCALAPPDATA%\Programs\FunshiEngineGL`:
   o passo 3 é a rede que cobre uma cópia em `Program Files`, uma pasta somente
   leitura ou o motor iniciado como administrador.
4. Se também não houver pasta de usuário utilizável, mantém o caminho
   histórico: é preferível um caminho conhecido que falhe de forma visível a
   deixar o motor sem caminhos válidos.

A decisão é guardada em cache por processo (é uma decisão de inicialização, não
por chamada) e é exposta com `ProjectPaths::datosEnRutaDeUsuario()`,
`directorioBaseOriginal()` e `migrarDatosDesdeRutaOriginal()`. Esta última copia
uma única vez o que tiver ficado no caminho histórico, e só se o destino estiver
vazio.

Por que importa: sem esse passo, as escritas falhavam **em silêncio** (ninguém
verificava o retorno de `crearArchivo` nem dos demais), de modo que o motor lia
bem, mas não conseguia salvar nada. Essa divergência entre o que era lido e o
que se acreditava ter escrito dessincronizava a árvore de `SerializeField` dos
scripts e terminava num `std::bad_variant_access` ao abrir o inspetor.

Os caminhos de assets dentro da cena são salvos **relativos** à raiz de assets
do projeto (`EditorConfig::relativizarRuta`) e tornados absolutos ao carregar,
então mover a raiz não invalida as cenas existentes.

---

## 9. Observações de arquitetura

- `SceneRegistry` estabelece posse única por meio de
  `std::vector<unique_ptr<GameObject>>`. GUI, seleção, física e vistas lineares
  só mantêm referências raw sem posse.
- `PhysicsEngine` é uma fachada PIMPL com o backend injetado
  (`IPhysicsBackend`): o cabeçalho não expõe o Bullet e a fachada pode existir
  sem mundo (útil para testes e para o editor sem simulação). O contrato não tem
  comportamento padrão: o backend declara os contatos que entrega e a gravidade
  global que maneja, então um incompleto não compila.
- `GameScene` continua sendo um coordenador amplo: mistura ciclo de frame, GUI,
  física, gizmo e estado da simulação. O render já foi extraído para o
  `SceneRenderer` (que também desenha as pré-visualizações); extrair
  `PhysicsSystem` e `ScriptSystem` aliviaria o resto.
- `ApplicationStateMachine` explicita os estados e as transições passam pelo
  `OrquestadorEstadoGUI`, que decide em que modo se está (`main.cpp` só reflete a
  decisão na cena); os flags de UI legados (`menuActivo`) ficam no `GameScene`.
- `EventBus` transporta `GameObject*` crus. Um consumidor não deve guardar esses
  ponteiros depois de receber `ObjectDeleted`.
  `EditorController::deleteGameObject` publica o evento **antes** de destruir o
  objeto, para que os observadores invalidem suas referências a tempo
  (correção de um use-after-free histórico).
- A manipulação do gizmo pausa `stepSimulation` enquanto o usuário arrasta e a
  física só roda em Depuração ou Jogo; a sincronização
  collider↔rigidbody↔objeto usa a matriz global composta do dono, de modo que
  mover um collider não dessincroniza o corpo.
- Os caminhos de usuário (`<directorioEjecutable>/FunshiEngine-DATA`) estão
  centralizados no `EditorConfig` para a configuração e o layout, e os do
  projeto no `ProjectPaths` (que é a única fonte de verdade: `directorioSrc`,
  `directorioScripts` e o resto); `PathUtils.h` compartilha o separador
  (`PATH_SEP`) e a regra única de comparação de caminhos
  (`rutaBajo`/`esSeparadorPath`): no Windows `/` e `\` equivalem, o que permite
  reescrever as referências da cena quando o explorador traz caminhos com `\` e
  o `ProjectPaths` monta os seus com `/`.
- A serialização binária tem versionamento **parcial**: vários componentes
  levam magic e versão (`RigidBody` v1/v2/v3, `InterfaceComponent`,
  `Animador2D`, `Tilemap`, `Prefab`) e a cena valida o índice de forma estrita,
  mas não há versionamento global por tipo de componente nem validação formal de
  tamanhos: uma mudança na estrutura de atributos de um componente sem versão
  continua invalidando cenas salvas.
- `SettingsObjectInterface` e alguns componentes ainda incluem e constroem
  detalhes concretos; o próximo passo de desacoplamento é completar o uso do
  `EditorController` e de descritores de componentes.
- O renderer é de um único pipeline: `MeshRenderer` (VBO/VAO + shaders) para
  malhas e o lote de linhas (GPU + shader de largura em pixels) para grade,
  marcadores e gizmos de collider. Não há modo imediato nem estado fixo: a
  iluminação viaja como uniforms e as transformações como uniforms de matriz,
  então o contexto é OpenGL 3.3 core estrito.
- O perfil core é um **requisito rígido**, não uma preferência:
  `Ventana::initVentana` o pede com `GLFW_OPENGL_CORE_PROFILE` + versão 3.3 +
  `GLFW_OPENGL_FORWARD_COMPAT`, e se `glfwCreateWindow` falhar (driver sem 3.3
  core) ou se faltar alguma função a `GLFuncs::init()`, aborta a inicialização
  com uma mensagem no console em vez de seguir até falhar no primeiro draw (o que
  se veria como uma tela preta sem explicação). O requisito real é GLSL 330, que
  é o que os shaders impõem (`layout in/out`).

---

## 10. Camadas da aplicação

```text
Aplicación:      main.cpp, MiAPP, ApplicationStateMachine, GUIManager, EditorConfig
Dominio:         GameScene, SceneRegistry, EditorController, GameObject, Component,
                 EventBus, FileManager, LightSystem
Infraestructura: BulletPhysicsAdapter, OpenGL/GLFW (Ventana), Assimp (Modelos3D),
                 Binario/SceneSerializer, Script (dlopen/LoadLibrary), FileSystemWatcher
Dependencias:    ImGui, ImGuizmo, nlohmann/json, GLM (integradas o vendoriadas)
```

Relações-chave:

```text
GUI → EditorController → SceneRegistry
                       └─ PhysicsEngine → IPhysicsBackend → BulletPhysicsAdapter → Bullet
                       └─ EventBus → suscriptores (SceneSelectedInterface, etc.)
Vistas del explorador → FileManager → GestorDeArchivos / FileSystemWatcher
SceneSerializer → SceneRegistry / EditorController
GameScene → coordina todos los subsistemas del frame
```

---

## 11. Testes e CI

- `tests/FileManagerTests.cpp`: construção e re-resolução da árvore de arquivos,
  operações de domínio (criar, renomear, copiar, excluir arquivo e pasta, busca)
  e `FileSystemWatcher` (detecção de mudanças externas: inotify no Linux; no
  resto, o polling de mtime com sua semente no construtor e o intervalo injetável
  para testá-lo).
- `tests/EditorConfigTests.cpp`: ida e volta do JSON (geral, por projeto e o
  legado `menu/*`), tolerância a arquivos ausentes/corrompidos/parciais, escrita
  atômica (sem temporários pendurados) e salvamento diferido
  (`solicitarGuardadoGeneral`/`volcarGuardadoGeneral` com `kIntervaloEscritura`).
- `tests/AssetManagerTests.cpp` e `tests/TextureManagerTests.cpp`: caches
  Flyweight com loader artificial; validam caminhos normalizados,
  compartilhamento e ciclo de vida dos recursos.
- `tests/EstructurasTests.cpp`: suíte das estruturas próprias. Cobre a regressão
  de `ListaDE::addFirst`, a liberação de nós em `remove`, a exclusão em
  `ArbolEnlazado` (folha, nó interno e raiz), `PriorityListaDE`, a extração
  ordenada de `MinHeap`/`MaxHeap`, a estabilidade de `ListMergeSort` e a árvore
  binária (addLeft/addRight, childsOf, pré-ordem RID, exclusão de folha e de nó
  interno).
- `tests/ModelSerializationTests.cpp`: serialização binária do componente
  `Model` (caminho com prefixo de tamanho). Cobre a regressão do core dump ao
  carregar cenas: verifica que um caminho mais longo que o buffer de leitura não
  desalinhe o stream, além de ida e volta curta/longa/vazia e arquivos
  truncados.
- `tests/SceneSerializationTests.cpp`: ida e volta completa da cena (salvar →
  recarregar → manter nome, id e hierarquia), o nome padrão dos objetos novos
  (`GameObjectFactory` + `NombreUnico.h`, que não pode se repetir na árvore), o
  salvamento com a árvore vazia (arquivo vazio **com aviso no log**, nunca um
  truncamento silencioso) e o relatório de falhas de abertura em `Binario` (sem
  `std::remove` destrutivo prévio, com valor de retorno `bool` e propagação em
  `saveEntity`/`loadEntity`). Também verifica que o ponteiro para uma câmera
  excluída durante a UI seja invalidado antes de ser usado no gizmo. É a suíte
  que faltava: até então só existia `ModelSerializationTests`, que cobre o
  componente `Model` isolado.
- `tests/TemaEditorTests.cpp`: aplicação do perfil `Apariencia` ao estilo do
  ImGui (`TemaEditor::aplicarEstilo`, só contexto do ImGui, sem pilha gráfica).
  Cobre a regressão "a cor de destaque não chega a toda a interface": com um
  destaque não azul, verifica que **nenhum** papel da paleta mantenha o azul de
  fábrica do Dear ImGui (`FrameBg` —campos e trilho do slider—,
  `Tab`/`TabDimmed`, `Border`/`Separator`, `TableHeaderBg`, `TextLink`,
  `DragDropTarget`), que o destaque padrão mantenha o aspecto e as
  transparências históricas, que um destaque translúcido não apague os papéis
  de primeiro plano (o alpha do perfil não participa do tema), que aplicar o
  mesmo perfil duas vezes seja idempotente e que o modo preto e branco deixe a
  paleta monocromática. Também cobre `EscalaInterfaz`: com escala 2 os
  preenchimentos dobram uma única vez mesmo que o estilo seja aplicado duas
  vezes, a preferência automática segue o monitor, o valor é limitado a
  [0.5, 4] e cada mudança é informada uma única vez.
- `tests/WidgetsTests.cpp`: controles compartilhados do Inspetor (`GUI/Widgets`),
  só com o contexto do ImGui. Desenha quadros inteiros e verifica que depois de
  `comenzarCaja` o último item seja o cabeçalho (dele dependem o menu de contexto
  e o arraste), que a caixa comece aberta, fechada ou forçada conforme as suas
  opções, que o conteúdo termine uma margem antes da borda (também em caixas
  aninhadas) e volte à borda da janela ao fechá-la, que a lista de desenho não
  fique dividida, que a coluna do valor comece em 38% da largura, que duas linhas
  de vetores terminem alinhadas na borda e que os eixos X/Y/Z tenham cores
  diferentes, cinzas no modo preto e branco.
  Também cobre os grupos segmentados (`anchoGrupo` mede o que é desenhado, sem
  clique não mudam), a caixa `hastaAbajo` que chega ao fundo sem barra de rolagem
  e a lógica dos painéis: busca sem maiúsculas, ícone do objeto, trilha do
  Conteúdo e agrupamento do Console.
- `tests/RotacionEulerTests.cpp`: `RotacionEuler` (ângulo + eixo ↔ graus de Euler
  do Inspetor). Sem rotação dá (0, 0, 0); os eixos principais dão o ângulo
  esperado; e para vários Euler a ida e volta dá um eixo normalizado, o ângulo
  mais curto e a mesma matriz que o motor monta com `glm::rotate`.
- `tests/IdiomasTests.cpp`: idiomas do editor. Verifica que estejam os seis
  blocos em ordem (`es`, `en`, `pt`, `ru`, `de`, `ja`), que nenhum deixe textos
  vazios, que cada tradução tenha os mesmos especificadores printf que o
  espanhol (um `%s` a mais quebra `Localizacion::formato`) e que as fontes de
  `Fuentes/` tenham um glifo para cada caractere, com um controle (um caractere
  tailandês) para que a consulta de glifos não dê sempre true.
- `tests/ComandosTests.cpp`: os 8 comandos do editor (`CrearObjetoComando`,
  `BorrarObjetoComando`, `ReparentarComando`, `TransformComando`,
  `AgregarComponenteComando`, `QuitarComponenteComando`,
  `LimpiarEscenaComando`, `DuplicarObjetoComando`) com desfazer/refazer, a cadeia
  de redo múltipla, o limite do histórico, a descrição que o histórico devolve
  para avisar na barra de estado e o registro de corpos na física ao
  excluir/duplicar/adicionar/remover.
- `tests/IconosComponentesTests.cpp`: o catálogo de componentes é a fonte única
  do ícone de cada tipo. A suíte verifica que todo componente declare ícone, que
  a imagem exista no disco, que a regra resolva pelo nome do tipo, pelo alias
  ("Camera") e com o prefixo que o MSVC antepõe ("class Transform"), e que um
  tipo desconhecido não devolva ícone.
- `tests/MallaRegionesTests.cpp`: um arquivo com vários materiais (um `.obj` com
  dois `usemtl`) produz uma região por material: um intervalo contíguo de
  índices com o nome do material. A suíte escreve o `.obj` e seu `.mtl` numa
  pasta temporária, carrega-os com o importador real e verifica que as regiões
  saem em ordem, sem buracos e cobrindo todos os índices.
- `tests/MaterialesRegionesTests.cpp`: o componente `Materiales` (uma região por
  parte da malha com seu material) e o resolvedor que decide qual material é
  desenhado em cada região: o da região, o material único do objeto ou nenhum.
  A suíte verifica a inclusão e a remoção de regiões, a sincronização com as que
  o modelo declara, a ida e volta binária (com o material de cada região dentro)
  e as três respostas do resolvedor.

- `tests/ExportacionTests.cpp`: o diálogo de exportação, o estado que ele mantém
  (`EstadoExportacion`) e as dependências do jogo exportado. A suíte verifica
  que as pré-condições digam o motivo quando não é possível exportar (sem
  projeto, ou com a pasta inexistente), que o resultado (sucesso ou erro) seja
  mantido ao terminar a exportação em vez de se perder, que a barra de menu
  passe ao diálogo o projeto ativo, que o leitor de importações PE encontre as
  DLL que o binário pede (sobre um PE construído de propósito), que o
  fechamento de dependências alcance as DLL de segundo nível e que o rastro da
  exportação seja criado num arquivo próprio que uma segunda exportação não
  reutiliza.
- `tests/Primitivas3DTests.cpp`: a esfera de amostra de um material é geometria
  pura (sem OpenGL): a suíte verifica que os vértices estão na esfera, que as
  normais são unitárias, que as UVs estão em [0,1], que os índices apontam para
  vértices válidos e que nenhum triângulo é degenerado (um vértice repetido
  deixaria um pedaço invisível).
- `tests/PreviewMaterialTests.cpp`: a pré-visualização de um material (a esfera
  de amostra do painel). A suíte a exercita com um backend falso (sem GPU): cada
  material editado tem sua própria vista, a vista é desenhada num render target
  do seu tamanho com seu viewport e volta ao framebuffer da janela, o material
  editado chega ao shader (a cor difusa é enviada) e, ao invalidá-la, ela fica
  suja para ser redesenhada.
- `tests/InterfazUITests.cpp`: a interface de jogo nativa (o módulo é CPU pura,
  então a suíte roda também no build sem motor). Verifica o posicionamento dos
  widgets com as nove âncoras e seu deslocamento, o recálculo do layout quando
  o tamanho da tela muda, a busca por identificador, a mudança de texto e de
  visibilidade, o acerto do mouse sobre um widget e a borda de pressão, o
  empilhamento (o widget de cima recebe o mouse) e que um widget invisível não é
  desenhado nem recebe o mouse.
- `tests/CanvasTests.cpp`: o Canvas montado a partir da hierarquia de
  objetos: coleta, ordem de desenho, retângulos e escala, o botão com sua imagem
  e seu texto, quem fica com o mouse e o requisito de Canvas do catálogo.
- As suítes de teste são executadas com `ctest`: o build com motor registra
  **49** testes (47 habilitados e 2 desabilitados) e o build headless
  (`BUILD_ENGINE=OFF`) registra **24** (23 habilitados e 1 desabilitado).
- `tests/BancoFisica.cpp` (target `banco-fisica`, fora de `all` e de `ctest`)
  mede o custo por frame da física em Release: caixas caindo, pilhas, muitos
  estáticos e muitos sensores. Roda-se à mão (`banco-fisica [escala]`) antes e
  depois de mexer na física. `DetectorColisionesSinCuerpo` busca os pares por
  varredura em X (não todos contra todos) e processa os candidatos na ordem da
  cena; `BulletPhysicsAdapter` monta os eventos com vetores reutilizados e
  toma o passo, o limite de subpassos, o repouso e o chão invisível de
  `ConfigRendimiento::actual().fisica`; `RigidBody::syncPhysicsToGameObject`
  pula o cálculo se nada mudou desde a última escrita.
  `Fisicas/CascoConvexo` monta o casco do `MallaCollider`: sempre
  `optimizeConvexHull()` (só os vértices do casco) e, com
  `fisica.cascoSimplificado`, `btShapeHull` acima de `kMaxPuntosCasco` (64).
  Camadas: `fisica.capas`/`fisica.noChocan` (matriz `mascaraCapa`); o adapter
  insere cada corpo com grupo e máscara da sua camada (`FiltroCapasFisica` na
  fase ampla) e o reinsere se a matriz ou `RigidBody::revisionCapas()` mudar;
  `DetectorColisionesSinCuerpo` aplica a mesma matriz. `RigidBody` v4 (camada,
  CCD, puedeDormir) só é escrito se algum não for o padrão.
- `.github/workflows/ci.yml` roda nos PRs e nos pushes para `master`, `test` e
  `develop`. Primeiro valida a documentação e calcula a impressão digital do
  código (a árvore sem os `.md` nem `doc/`): se esse código já passou pela CI
  completa, pula os builds. Caso contrário, compila o engine completo no Ubuntu
  (Release, sem ASan) e executa os testes; além disso, executa os headless no
  Linux/Windows com `BUILD_ENGINE=OFF` e o backend Java no Ubuntu com JDK. O job
  de Windows com MSVC usa o **gerador multi-config** (Visual Studio), onde cada
  configuração compila na sua própria pasta: o que o projeto gera em tempo de
  configuração tem que ser por configuração.
- A CI compila e **linka** o engine também no Windows com MSVC (gerador padrão e
  dependências do vcpkg), que é o que faz o job que publica o instalador: sem
  essa linkagem, uma falha que só aparece com o Visual Studio (por exemplo, um
  símbolo cujo nome depende do *class-key* do tipo) é descoberta ao publicar,
  quando corrigi-la obriga a refazer a tag.
- Caches de compilação da CI: o Ubuntu usa sccache e o Windows (MSVC) usa
  ccache: `ci.yml` e `release.yml` compilam com Ninja (ambiente de
  `vcvars64.bat`) e ccache como `CMAKE_<LANG>_COMPILER_LAUNCHER`, com a mesma
  chave de cache (`ccache-msvc-ninja-`). Os dois o baixam com a ação
  `.github/actions/ccache-msvc` e usam `-DFUNSHI_MSVC_MP=OFF`. Os testes headless do Windows (MinGW gcc) usam o mesmo `ccache.exe` com sua própria chave (`ccache-mingw-`), e os de Linux e Java usam sccache. O `ctest` roda as suítes em paralelo (`--parallel 4`, os núcleos do runner): cada suíte usa pastas temporárias próprias (`tests/TempPruebas.h`) e portas efêmeras, e uma suíte nova tem que fazer o mesmo. As suítes que compilam scripts JVM (que guardam o cache em `$TEMP/funshi_scripts`) recebem sua própria pasta temporária com `funshi_temp_propio()` do CMake, e as mais longas têm `COST` para que o ctest as inicie primeiro. A versão do motor fica no
  cabeçalho gerado `VersionMotor.h` (a partir de `src/VersionMotor.h.in`) e não
  em uma definição global: mudar de versão recompila só os arquivos que o
  incluem. O CMake interrompe a configuração se um arquivo usa
  `FUNSHI_VERSION_STR` sem incluí-lo. `release.yml` não remonta uma árvore que
  já montou (`release-ok-<huella>`) nem repete os testes no push de um código
  que já passou na CI (`ci-ok-<huella>`). `limpiar-caches.yml` apaga os caches
  que nenhuma execução consegue ler: os de PRs fechados, ramos apagados, tags
  publicadas e as cópias antigas de uma mesma família.
- O *class-key* (`class` ou `struct`) com que um tipo é declarado faz parte do
  nome do símbolo no MSVC: uma declaração antecipada com um key e a definição
  com o outro geram dois símbolos distintos e a linkagem falha com `LNK2019`
  mesmo que o código seja idêntico (GCC e Clang o ignoram). Por isso o build
  avisa e o aviso é erro: C4099 no MSVC (`/we4099`) e `-Werror=mismatched-tags`
  no GCC e no Clang.
- `typeid(x).name()` não é o nome do tipo: o MSVC escreve `"class Transform"` e
  o GCC/Clang escrevem o *mangling* (`"9Transform"`). Por isso o nome com que um
  componente é **persistido** (prefabs, cenas, catálogo) é produzido por um único
  helper, `nombreSimpleTipo()` de `Herramientas/TypeUtils`, que tira o prefixo de
  class-key e fica com o último componente do namespace. É o mesmo helper ao
  escrever, ao ler e ao comparar, de modo que um artefato escrito numa
  plataforma é lido na outra.
- `.github/workflows/release.yml` também executa a suíte (e `estructuras-tests`)
  ao gerar os instaladores por tag; `windows-release.yml` faz o mesmo só para
  Windows e só quando executado manualmente. O job de Windows usa o gerador
  padrão (multi-config), o mesmo do job de Windows com MSVC da CI.
- A lista de targets que cada job compila tem que cobrir todas as suítes
  registradas nesse modo de build (41 com `BUILD_ENGINE=ON`, 21 com
  `BUILD_ENGINE=OFF`): o `ctest` executa todos os testes registrados no build,
  não só os compilados, e os que faltam ficam como `Not Run`, o que faz o job
  falhar. As suítes com `DISABLED TRUE` podem ser omitidas porque o `ctest` as
  pula.
- O ponto de entrada do jogo exportado (`src/Runtime/main_juego.cpp`) não faz
  parte da biblioteca do motor: é compilado pelo projeto que o exportador gera,
  e esse projeto só existe quando o usuário exporta. Para que seus erros não
  apareçam nesse momento, o motor o compila no target `runtime-compile-check`,
  que a CI constrói no Linux e no Windows.

Os bugs da Fase 2 (câmeras/pré-visualizações) e suas correções estão
documentados em [CAMARAS_VISTAS_PREVIAS.pt.md](CAMARAS_VISTAS_PREVIAS.pt.md).

---

## 12. Pendências conhecidas

- [ ] Animação 3D: máquina de estados, esquelética e por interpolação (a
      animação 2D por quadros, com seu painel, já está feita: `Animador2D`).
- [ ] Filtros e navegação avançada do histórico de diagnósticos no editor.
- [ ] Limpar os binários órfãos ao excluir um objeto (ao criar, os ids
      duplicados já são evitados: atribui-se o próximo livre).
- [ ] Terminar os popups do inspetor.
- [ ] Versionamento global por componente na serialização binária (vários
      componentes já levam magic e versão, e a cena valida o índice de forma
      estrita).
- [ ] Extrair `PhysicsSystem` e `ScriptSystem` do `GameScene` (o render já foi
      extraído para o `SceneRenderer`).
- [ ] Encapsular as estruturas internas do `SceneRegistry` (eliminar os getters
      raw de compatibilidade).
- [ ] Pré-visualizações de câmera selecionáveis com clique (hoje são passivas).

---

## 13. Análise: expressões regulares (veredito)

Procurou-se o uso de `std::regex` / `boost::regex` no código do motor (busca por
`regex|regular_expression` em `src/`, testes e ferramentas). **Não existe nenhum
consumidor de expressões regulares** (a única aparição é um comentário dentro de
`ImGui/imgui.cpp`, código de terceiros), e os pontos onde um motor costuma
precisar delas estão resolvidos com outras ferramentas:

- **Caminhos de assets**: `AssetPath` normaliza com `std::filesystem` (apoia-se
  em `std::path` com os separadores e segmentos `.`/`..` da própria API), sem
  padrões.
- **Extensão de arquivos**: predicados diretos (`entrada.path().extension()`,
  comparações de `std::string`) em `GestorDeArchivos` e `AssetManager`.
- **Configuração do editor**: `ConfigPersistence` (invocada pela fachada
  `EditorConfig`) faz o parsing de JSON com **nlohmann/json** (biblioteca já
  incluída em `External/`); as chaves são validadas por acesso estruturado, não
  por padrões.
- **Serialização de cenas**: `SceneSerializer` usa um formato binário em
  pré-ordem com marcadores literais `=>`/`<=`, decididos com comparações exatas
  de `std::string` (busca do look-ahead), não com matching; o padrão das linhas
  do índice (`ObjectN<inteiro>.db`) é validado à mão, sem regex.
- **Nomes de tipos**: `ComponentFactory`/`TypeUtils` comparam nomes exatamente
  (`"CameraComponent"` e o alias `"Camera"`), sem padrões.

**Conclusão**: não se incorpora nenhuma dependência de regex. As necessidades
atuais de parsing são estruturadas (sistema de arquivos, JSON, binário,
comparação literal) e uma implementação com `std::regex` acrescentaria custo de
compilação e de execução sem cobrir nenhum caso real. Se mais adiante fosse
preciso validar nomes de arquivos ou campos com padrões (p. ex. prefixos de
prefabs), a decisão seria revista pontualmente com `std::regex` (sem dependência
extra).
