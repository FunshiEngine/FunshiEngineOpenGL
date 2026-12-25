# プロジェクトの構成と関係

[Español](PROJECT_STRUCTURE.md) · [English](PROJECT_STRUCTURE.en.md) · [Português](PROJECT_STRUCTURE.pt.md) · [Русский](PROJECT_STRUCTURE.ru.md) · [Deutsch](PROJECT_STRUCTURE.de.md) · **日本語**

## 1. 概要

`FunshiEngineGL` は C++17 で書かれた 3D グラフィックのエディター／エンジンです。実行ファイルは
次のものを組み合わせています：

- GLFW によるウィンドウと OpenGL 3.3 **core** コンテキスト。
- 1 本の現代的なパイプラインによる描画：モデルは `MeshRenderer`（VBO/VAO + シェーダー）を、線は
  ピクセル単位の太さのシェーダーを使う GPU のバッチを使います。即時モード（`glBegin/glEnd`）、
  互換プロファイルの行列、固定機能のマテリアルやライトはもうありません。グリッドは独立したパスで
  描くコンポーネント（`Grid`）で、display list はもう使いません。ライト／カメラのマーカーと
  コライダーのギズモも同じ線のパイプラインで描きます。3 本の軸（X 赤、Y 緑、Z 青）はシーン全体で
  基準色が 1 つ —ギズモが基準にする軸ガイドの色— で、グリッドとガイドは下にある色とのコントラストに
  合わせてそれを調整します。
- Dear ImGui によるエディターの UI と ImGuizmo によるギズモ。
- 独自の連結木に基づくエンティティの階層。
- 切り離したファサードの裏にある Bullet Physics による物理シミュレーション。
- Assimp による 3D モデルの読み込み。
- 先行順によるシーンのバイナリーシリアライズ（階層全体）。
- サブシステム間を切り離して通知する EventBus。
- 明示的なステートマシン（`ApplicationStateMachine`）。
- 独自のファサードと変更監視を持つ、プロジェクトのファイルブラウザー。
- JSON に保存するエディターの設定（`EditorConfig`）。
- Flyweight による共有アセットキャッシュ（CPU 上のメッシュと画像）
  （`AssetManager` / `TextureManager`）。
- `IScriptBehaviour` の上で、`SerializeField` 風のリフレクションとホットリロード
  （`ScriptRuntime` + C++/Java バックエンド）を備えた動的スクリプト（`.so`/`.dll`）。
- 独自の汎用データ構造と例外の階層。

**エディター** のエントリーポイントは `FunshiEngineGL/src/main.cpp` です。**エクスポートした
ゲーム** のエントリーポイントは `FunshiEngineGL/src/Runtime/main_juego.cpp` です（エディターの
コード、つまり GUIManager、MenuGUI、パネルは含みません）。ビルドの設定は
`FunshiEngineGL/CMakeLists.txt` にあり、サポートするビルドはこれだけです。CMake は選んだビルド
ディレクトリー（例：`FunshiEngineGL/build-win/FunshiEngineGL.sln`）の中に Visual Studio の
ソリューションを生成するので、リポジトリーに手で保守する Visual Studio のプロジェクトはありません。
ヘッドレスのテストは `tests/` に、CI は `.github/workflows/ci.yml` にあります。

`funshi_diagnostics_core` はエンジン内の共有ライブラリーです。ImGui に依存せず、その形式を扱える
フロントエンドならどれでも利用できます。

`Throwable` は投げられたときのメッセージを保持し、例外を `std::exception` として捕まえた場合も
`what()` で返します。`RuntimeException` はスタックトレースと例外の型を保持します。障害を報告
すべきと判断する境界がそれを `RegistroDiagnosticos` に送ります。例外の中には内部の制御に使う
ものがあるので、例外のコンストラクターは自動では登録しません。レジストリーはステータス用に
メモリー上の限られた範囲を保持し、エディターの外からの呼び出しでも同じ履歴を問い合わせられるよう、
イベントを JSON Lines で保存します。各プロジェクトには専用のログ
（`Proyects/<P>/Memory/Diagnosticos/diagnosticos.jsonl`、隣に「ログを消去」のバックアップ）が
あります。プロジェクトに入るとレジストリーはファイルを切り替え（`usarProyecto`）、ステータスの
コンソールはそのログだけを表示します。プロジェクトがなければ全体のもの
（`<データ>/logs/FunshiEngineGL_diagnosticos.jsonl`）を使います。GUI はレジストリーを所有せず、
診断モジュールは ImGui に依存しません。発行側は、独立したテストのために明示的なレジストリーの
インスタンスを受け取れます。本番の呼び出しは共有のグローバルインスタンスを使います。
`SceneSerializer::load` は、再構築が部分的に終わったり失敗したりすると `false` を返します。
インデックスのない新しいシーンは、エラーを登録せずに空で作られます。壊れたインデックスは警告を、
読めないオブジェクトはその識別子とパス付きのエラーを出します。
`Modelos3D` は `AssetManager` の型付きエラーを同じレジストリーに出力します。パスのキーにより、
キャッシュが同じ失敗を再び返してもイベントは繰り返されません。
`Script::cargarSiNecesario` はコンパイル／読み込みの失敗をそれぞれ `SCRIPT_LOAD_FAILED` として
出力し、コンテキスト表示のためにメッセージをコンポーネントに保持します。失敗した試行を問い合わせ
直しても別のイベントは出ませんが、新しい試行は再び登録されます。独立したテストのために、
レジストリーをコンポーネントに注入できます。
C++ と Java のバックエンドは、コールバックの例外を自分の実行境界の中に閉じ込め、最初の失敗を
`ComportamientoCargado` に保持して `SCRIPT_CALLBACK_FAILED` として出力します。その振る舞いは
再読み込みされるまで無効になります。

エディターのターミナルは `GUI/Terminal/TerminalInterface` と `Terminal/TerminalSession` で
できています。前者は `GUIManager`、ウィンドウメニュー、ドックに登録された常設のウィンドウです。
セッションはプロジェクトの固定ディレクトリーでシェルを起動し、疑似端末が閉じるまで読み続ける
読み取りスレッドで出力を渡します（シェルの終了時の出力も含みます。`TerminalInterface` は
セッションがアクティブな間だけでなく、常にそれを処理します）。Windows のバックエンドは ConPTY を、
POSIX のバックエンドはマスター側をノンブロッキングにした `forkpty` を使います。セッションは同期的で
対話的な端末を提供しない `Proceso` を再利用しません。
`TerminalEmulator` は VT のグリッド、カーソル、一般的な ANSI 属性、代替画面、カーソルの問い合わせ
への応答を扱い、`TerminalInterface` はセルとキーを ImGui に変換します。UTF-8 の入力は疑似端末に
送られます。エミュレーションは一般的な制御シーケンスに対応しますが、true-color/256 色、マウス、
クリップボードといった拡張はありません。

---

## 2. 関係するファイルツリー

ビルドで生成されるディレクトリー（`build/`、`build_temp/`）、エディターの一時ファイル
（`*.swp`、`*.swo`）、サードパーティーの依存ライブラリーの中身は省略しています。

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
        │   ├── RedScript.h / EscenaScript.h ← ネットワーク、シーン、ゲームデータの C++ SDK
        │   ├── AvisosEscenaScript.*     ← スクリプト向けのシーン読み込み・破棄の通知
        │   ├── DatosPartida.*           ← ゲームデータ(シーンをまたいで保持、保存/読み込み)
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

## 3. 実行の流れ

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

`main.cpp` はコンポジションルートです。GLFW のキーボードとマウスのコールバックは
`src/Input/EditorInput` モジュール（`EditorInput::registrarCallbacks`、`main` が作る唯一の
インスタンス）にあり、それらをエディターの操作に変換し、カメラ移動のステートマシンを保持します。
このモジュールは何も描きません。キーボードやマウスがウィジェットのものかを知るには
`IEstadoInterfaz`（`GUI/Estado/EstadoInterfazImGui` で ImGui の上に実装）を通して UI の状態を
問い合わせ、オービットのバーの描画は、入力を読む代わりに状態（`Input/EstadoOrbita`）を受け取る
`GUI/Navegacion/SidebarOrbitaGUI` にあります。メニューの状態は、毎フレーム
`ApplicationStateMachine` から同期される `MenuGUI` パッケージのモデルが管理します。`GameScene`
は内部で `GUIManager`、`SceneRegistry`、`EditorController`、`SceneSerializer`、`EventBus` を
構成します。アクティブなプロジェクトのライフサイクル（起動時のプロジェクトの決定、
開く／保存／名前の変更／削除、エクスポート、プロジェクトの `imgui.ini`）は
`src/Proyectos/GestorDeProyectos` にあり、`EditorConfig`、`GameScene`、`GUIManager`、
`MenuGUI` ファサードを注入します。`main` は起動とループのオーケストレーターとしてだけ残ります。

---

## 4. モジュール間の関係

### アプリケーションとシーン

- `main.cpp` は主要なオブジェクトを作り、それらの参照をつなぎます。唯一のコンポジションルートです。
- `GestorDeProyectos` はアクティブなプロジェクトのライフサイクル（起動、開く、Ctrl+S による状態と
  シーンの保存、名前の変更、削除、エクスポート、プロジェクトの `imgui.ini`）のファサードです。
  `EditorConfig`、`GameScene`、`GUIManager`、`MenuGUI` ファサードが注入され、`ImGuiIO` は
  `ImGui::CreateContext` の後に設定されます。「どのプロジェクトか」の判断はメニューのファサードから
  読みます（シーンと GUI の間と同じ分離）。
- `GameScene` は `unique_ptr` で `SceneRegistry`、`PhysicsEngine`、`EditorController`、
  `SceneSerializer` を所有します。`GUIManager` は注入で受け取ります。
- `SceneRegistry` は `std::vector<std::unique_ptr<GameObject>>` によって `GameObject` を所有する
  唯一の持ち主です。木とリストは所有しないビューです。
- `EditorController` はレジストリー、物理、EventBus を注入で受け取ります。作成、削除、親の変更、
  コンポーネントの変更を一手に引き受けます。また **物理の中央レジストリー**（`RigidBody` の
  登録／解除）であり、`GizmoTarget`（ギズモが操作するオブジェクトまたはコライダーのオフセット）の
  持ち主でもあります。操作が成功するたびに `EventBus` にイベントを公開します。
- `SceneRegistry::reparent` は移動を検証します。ルート、自分自身を親にすること、新しい親の祖先を
  拒否します（循環は作れません）。
- `EventBus` はトークン（`size_t`）による型付きの購読を実装しています。`ObjectCreated`、
  `ObjectDeleted`、`ObjectReparented`、`ComponentChanged`、`SceneCleared`、`ObjectSelected`、
  `ComponentStructureChanged`（コンポーネントの追加または削除。インスペクターはこれだけで照合
  します）に対応します。グローバルではなく、`GameScene` の中にあります。
- `LightSystem` はライトの GL 状態の持ち主です。毎フレームオブジェクトを走査し、`Light`
  コンポーネントを取って `GL_LIGHT0..7` のスロットを設定します。ループにもコンポーネントにも
  ライトのロジックは残っていません。
- `ApplicationStateMachine` は `MainMenu`、`Editing`、`Debugging`、`Playing`（ゲーム）、
  `Exiting` をモデル化します。`OrquestadorEstadoGUI` は Escape、スタジオを開始、F5／デバッグ、
  ゲーム、一時停止、Reset、終了を判断します。`GameScene` は開始時にシリアライズしたスナップショットを
  保持し、それを復元するときに物理と参照を作り直します。`menuActivo` は GUI のパネルだけを制御し、
  シミュレーションのフラグは `GameScene` で両方のモードを表します。
- `EditorController` は、各変更（作成／削除／親の変更、transform の変更、コンポーネントの
  追加／削除、シーンの消去）を `IComando` で包む `GestorComandos` を所有します。GUI の操作は
  `SceneRegistry` に直接ではなく必ずマネージャーを通るので、Ctrl+Z/Ctrl+Y が全体で機能します。
  スタックは最大 50 個のコマンドを保持し、新しい操作をするたびにやり直しのスタックは無効になります。
  シーンのルート（id=0）は設計上 delete/clear の対象外です。
- GUI ↔ CLI の等価性（契約）：編集用 GUI のすべての操作は、明示的な引数を持つ `IComando` を
  通らなければなりません（既存のもの：作成／削除／親の変更、transform、コンポーネントの追加／
  削除、変数の調整、タグ付け、シーンの消去）。こうしてエディターのどの操作にも、GUI なしで呼べる
  同等のものができます。これにより、GUI とやり取りせずに同じコマンドでゲーム作りを操作する
  コマンドラインのエディターが可能になります。ルール：GUI からのシーンの変更はマネージャーを
  飛ばしません。新しいコマンドは `Comandos/` のクラスと `tests/ComandosTests.cpp` のケースとして
  追加します。
- パーティクルシステム（`src/Particulas/`）：シミュレーションは **CPU のみ**（OpenGL も glm も
  触りません）なので、`LineBuilder` と同じくヘッドレスのターゲットで丸ごとテストできます。
  - `SistemaParticulas` は放出し、積分し（空気抵抗と重力）、寿命の尽きたパーティクルを取り除き、
    生きている数に上限を設けます。上限に達すると最も古いものを捨てるので、フレームごとのコストは
    インスペクターで何を編集しても変わりません。乱数はシード付きの `mt19937` から取り、実数は手で
    組み立てます（仕様が定まっておらず実装ごとに異なる `uniform_real_distribution` は使いません）。
    シミュレーションは再現可能です。
  - `ParticulasBuilder` は各パーティクルを、サイズと回転を適用済みの 2 つの三角形からなる quad に
    展開します。頂点シェーダーは投影するだけです。`LineBuilder` と同じパターンです（インター
    リーブした VBO 1 つ、EBO なし）。
  - **エフェクトプロファイル** は、パーティクルの一生の筋書き（テクスチャ、寿命、速度、重力、
    サイズと色のカーブ）です。エミッターのコンポーネントがそれを保持し、パーティクルがそれを
    共有するので、エミッターがシーンから消えても生き続けます。
  - `EmisorParticulas` コンポーネントはエミッターのデータを保持します。実行時の状態（放出の
    累積値）はシリアライズしません。`Animador2D` がフレームについてそうしているのと同じです。
    システムを進め、各エミッターにパーティクルを放出させるのは `GameScene` です。シミュレーションは
    ゲーム中だけでなくエディターでも動きます。
  - レンダラー（`src/Rendering/ParticulasRenderer.*`）はエミッターを知りません。他のレンダラーと
    同じく、システムを受け取ってそこにあるものを描きます。
  - グラフィックのバックエンドにはパーティクルのバッチと **加算合成モード**（`BlendMode`）が
    加わりました。炎や火花は背景と混ざるのではなく、色を足し合わせます。
- ネイティブのゲーム UI（`src/UI/`）：Web ブラウザーを使わずにエンジンが描く HUD です。Web
  インターフェース（`InterfaceComponent`）と共存します。2 つは別のシステムで、1 つのシーンに
  両方を置けます。
  - このモジュールは **CPU のみ**（OpenGL、glm、ImGui に触れません）なので、`src/Particulas/` と
    同じくヘッドレスのターゲットで丸ごとテストします。`LienzoUI` がウィジェットを配置し（9 つの
    アンカー、オフセット、サイズ）、`SistemaUI` がマウスがどのウィジェットの上にあり、どれが
    押されたかを答えます。操作の状態は毎フレーム作り直され、シリアライズしません。
  - インターフェースはオブジェクトで組み立てる。ルートに `Canvas`、要素ごとに子オブジェクト（`RectTransformUI` と `PanelUI`、`ImagenUI`、`TextoUI`、`BotonUI` のいずれか）。データと形式はシーンライブラリーのもの。`RecolectorCanvas`（`src/Scenes/Juego/`）が有効な各 Canvas のヒエラルキーをたどり、フレームごとに `LienzoUI` を組み立てる。操作の状態はコンポーネントにあり、シリアライズしない。
  - エディターでは `HerramientaCanvas`（`src/Scenes/Editor/`）が選択中の Canvas をシーンビューの上に描き、要素の矩形をマウスで編集する（移動、ハンドル、ピボット。元に戻せる）。計算は `src/UI/EdicionRectUI.*` にある。これらの要素では 3D ギズモは使わない。
  - **カメラ** と **ワールド** モードの Canvas は 3D シーンに描く。`Canvas3D` と `PlanoCanvas`（`src/Scenes/Juego/`）がそれぞれの平面（カメラの前、または Transform の XY 平面）を求め、マウスのレイと交差させる。手前の `CubeCollider` や `EsfereCollider` はクリックを遮る。`GeometriaCanvas` がレイアウトをその平面上のクアッドにし、`CanvasRenderer3D` がパーティクルの後に `ui3d` シェーダーで深度テスト付きで描く。テキストは `AtlasFuente`（`src/Rendering/UI/`）の SDF アトラスを使う。エディターでは `HerramientaCanvas3D` が編集カメラからのレイで要素を選択・ドラッグする。
  - レンダラー（`src/Rendering/UIRenderer.*`）は、システムの中で ImGui を知る **唯一** の場所です。
    レイアウトの矩形を、前面の draw list の `AddRectFilled` / `AddText` / `AddImage` に変換します。
    コンポーネントは知らず、配置済みのキャンバスを受け取ります。
  - マウスは `ImGuiIO` を通って HUD に届き、スクリプトが動く前に `GameScene` が処理するので、
    スクリプトは同じフレームでクリックを確認できます。ポインターがボタンの上にあるとき、ゲームは
    マウスによるカメラの回転をやめます（`EditorInput` がシーンに問い合わせます）。
  - クリックの通知はコールバックではなく **問い合わせ** です。エンジンはスクリプトを呼ぶだけで、
    逆はありません。
- 検査 API（`src/Inspeccion/`）：外部ツールのためのエンジンの公開契約です。CLI
  （`FunshiEngineCLI`）はこの契約を使う **別のプロジェクト** です。エンジンが API を公開し、CLI が
  それを使います。
  - `IApiEscena`（`ApiEscena.h`）が提供するもの：組み合わせ可能なフィルター（コンポーネント、タグ、
    id、名前の完全一致または部分一致、オブジェクトの型、上限）によるオブジェクトの一覧、オブジェクト
    の表示、オブジェクトのコンポーネントとその変数・値の表示、コンポーネントの作成／削除、変数の
    代入、グローバル位置の問い合わせ、オブジェクトの作成、タグ付け、シーンの保存と読み込み。
    `versionApiEscena` はこの契約のバージョンで、`versionRuntimeScript`（スクリプトのキャッシュ）
    とは **独立** しています。一方を上げても他方は無効になりません。
  - `PropiedadesComponentes` は、コンポーネントの型ごとの変数（名前、型、受け付ける値、
    getter/setter の組）のカタログです。以前はこの一覧がなく、GUI の各パネルがそれぞれのキャストで
    コンポーネントを編集しており、名前で変数を読み書きする方法がありませんでした。アクセスは常に
    コンポーネントの公開 getter と setter を通し、内部データには直接触れません。`Transform` は
    状態のコピーを 2 つ（シリアライズ用と描画用）持っており、それらを同期させるのは setter だけ
    だからです。
  - `TextoValor` はテキストと値（整数、浮動小数点、真偽値、ベクトル、名前による列挙値）の間を
    変換します。値はコマンドをキューに入れる **前に検証** されるので、不正なテキストがシーンを
    中途半端な状態にすることはありません。
  - API による変更はすべて `GestorComandos` を通るので、エディターと同じように元に戻せます。
    `GestorComandos::ejecutar` は失敗できないため、API はキューに入れる前に検証し（オブジェクトが
    存在する、コンポーネントの型が既知、カタログの前提条件を満たす、値を解釈できる）、拒否の理由を
    返します。
  - シーンは、エンジンがプロジェクトを保存するときと同じく、パスの **接頭辞** 付きで保存・
    読み込みされます（`<接頭辞>BBDDObjetos.txt` がインデックス、`<接頭辞>/` がオブジェクトごとに
    1 つのバイナリーを置くフォルダー）。
- コードから操作できる設定：コンポーネントのパネル（`Settings*`）が表示する公開データには、コード
  から書き込める対応物が必要です。コンポーネントの setter や、スクリプトのテーブル
  （`ApiScriptGameObject`/`ScriptServices`、append-only）の項目です。こうすれば、インスペクター
  でスライダーやチェックボックスで調整するものをスクリプトからも作って操作でき、コードによる
  オブジェクトの作成が GUI に依存しません。

### エンティティ、オブジェクト、コンポーネント

- `Entity` はシーンの実質的な基底です。自分のコンポーネント（`ListaDE<Component*>` と所有者）を
  所有し、階層内の位置と元の transform を知り、シリアライズの共通部分（ブロックの順序、transform、
  コンポーネントの一覧）とグローバルな transform を実装します。派生クラスは自分の属性だけを
  担当します（`serializeLocalAtributes`/`deserializeLocalAtributes`）。
- `GameObject` は `Entity` を拡張し、`Comparable<GameObject>` を実装します。追加するもの：整数の
  id、名前（`inputName[25]`）、補助色（`auxColor`）、状態（`bool`）、`update(dt)` のサイクル、
  具体的なバイナリーシリアライズのロジック。
- `Modelos3D` は `GameObject` を拡張します。Assimp でジオメトリー（頂点、法線、インデックス）を
  読み込み、モデルファイルのパスも追加でシリアライズします。描画メソッドは持ちません。
  エンティティは Rendering レイヤーを知らず、`MeshRenderer` を通してそれを描くのは
  `SceneRenderer` です。
- `GameObject` は具体的なコンポーネントをインクルードしません。宣言だけを行い、使う側がその
  ヘッダーをインクルードします。こうしてドメインは物理のコンポーネント（と Bullet）やモデルの
  コンポーネント（と Assimp）を引き込みません。単純な型 `color`（RGBA）は、オブジェクトが
  `Color` コンポーネントに依存しないよう `TypeUtils.h` にあります。
- 具体的なコンポーネントは次のとおりです：`Transform`、`Color`、`Model`、`Material`、`Light`、
  `AudioSource`、`Musica`、`InterfaceComponent`、`Grid`、`Script`、`EsfereCollider`、
  `CubeCollider`、`MallaCollider`、`RigidBody`。すべて `Component` を継承し、バイナリーデータを
  シリアライズします。
- `ComponentFactory` は、GUI からもデシリアライズ時も、型名による作成を一手に引き受けます
  （`"CameraComponent"` は別名 `"Camera"` も受け付けます）。
- カタログは各コンポーネント型の **アイコン**（`Imagenes/GUI-Image/Component-Image/` 内の PNG の
  パス）も宣言します。アイコンは **型から導かれ**、シリアライズしません。型名がすでにシーンの保存
  データなので、アイコンも保存すると信頼できる情報源が二重になるからです。インスペクターは
  `IResolutorIconos` で解決したアイコンをコンポーネント名の左に描きます（ルールがカタログを読み、
  テクスチャは必要に応じて GPU に読み込みます）。
- `Component` はシリアライズのフックを 2 つ（`serializeComponent` と `deserializeComponent`）宣言
  します。各コンポーネントが実装するのはこの 2 つのメソッドです。基底クラスはエンジンの入口として
  `saveComponent` と `loadComponent` を提供し、これらはフックに転送するだけで再実装しないので、
  コンポーネントのシリアライズは 1 か所にまとまります。
- `Component::onLoaded(GameObject&)` は読み込み後の多態的なフックです。
  `deserializeEntityComponents` は `loadComponent()` を適用してからこのフックを呼び、型名で分岐
  しません。`Color` はこれを使って値を `GameObject::auxColor`（インスペクターのバッファー）に
  反映します。読み込み後に依存関係を持つ新しいコンポーネントは、読み込み側のオブジェクトに手を
  入れる代わりにこれを実装します。
- `Transform` は GLM を使ってローカルとグローバルの変換を提供し、ImGuizmo 用に行列の分解を公開し、
  自分の連鎖を NaN から守ります（有限でない値は状態にも描画にも入りません）。
- 物理の連鎖：コライダーが `btCollisionShape` を作り（半径が変われば作り直し）、`RigidBody` が
  それを `PhysicsEngine` のワールドにつなぎます。オブジェクト、コライダー、ボディの間の変換の
  同期は、ばらばらの差分ではなく合成した行列（持ち主のグローバル T + コライダーのオフセット）で
  行います。

### 階層とコンテナー

- `ArbolEnlazado<GameObject*>` は `SceneRegistry` 内の親子の階層を表します。指しているオブジェクトは
  解放しません（所有はベクターにあります）。
- `ListaDE<GameObject*>` は `SceneRegistry` の作り直せる線形ビューで、GUI、描画、ライティング、
  更新が使います。これも所有しません。
- `TNodo` は `ListaDE<TNodo<E>*>` で子を保持します。`DNodo` は双方向連結リストのノードを、`BNodo` は
  二分木のノード（部分木を再帰的に消すデストラクター付き）を実装します。
- 汎用の構造は、テンプレートをインスタンス化できるようヘッダーのみで作られています。
- 構造の状態（`tests/EstructurasTests.cpp` を参照）：

- **エンジンが使っているもの**：`ListaDE`、`PriorityListaDE`、`ArbolEnlazado`。ListaDE と
    ArbolEnlazado は修正済みで（ノードの初期化、`addFirst`、`remove` とデストラクターでのノードの
    解放、`deleteRoot`/`deleteInternalNode`/`deleteExternalNode` の削除順）、その振る舞いは
    テストスイートでカバーされています。
  - **利用可能でテスト済みだが、まだ使われていないもの**：`MinHeap`、`MaxHeap`、
    `ListMergeSort`、`ArbolBinarioEnlazado`。実装され（以前は README が完成扱いしていた空の
    スタブでした）、同じテストで検証済みなので、必要になればエンジンで使えます。

### GUI

- `GeneralUserInterface` は共通のインターフェース（`initGUI`、`contentGUI`、`printGUI`、`endGUI`）を定義します。
- `GUIManager` はエディターのすべてのウィンドウのファクトリー兼中央レジストリーです。型付きの
  メソッド（`getMenuGUI`、`getTreeFilesGUI` など）を公開し、ウィンドウの開閉状態を保存／復元し、
  プロジェクトの **`FileManager` を所有** します。
- ファイルブラウザーは 3 つの部品からなる構成です。`FileManager`（`GestorDeArchivos` モデルと
  ドメインの操作 —作成／名前の変更／削除／コピー／**移動**— を所有するファサードで、**システムの
  ネイティブな入出力もすべて** 担当します：フォルダー／ファイル選択ダイアログ、既定のアプリで
  開く、シンボリックリンクに安全なディレクトリーの一覧、C++/Java スクリプトのテンプレート）、
  `FileSelection`（共有のナビゲーション状態）、そして `TreeFilesInterface`/
  `ContentFolderInterface` のビューです。ビューはファサードとだけやり取りします（独自の
  `system()`/`popen()`/`ShellExecute*` や `directory_iterator` は持ちません）。
  `FileSystemWatcher` は外部の変更（inotify）を知らせ、再スキャンさせます。
  **ドラッグ** は両方のビューが共有する `SoltarEnCarpeta.h` が処理します。グリッド内でドロップすると
  移動し（`Ctrl` ならコピー）、ツリーの行にドロップすると常に移動します（切り取りと貼り付け、
  コピーの選択肢なし）。移動すると `ArchivosReubicados` を公開し、プロジェクトのマネージャーが
  シーンの参照を書き換えて保存します。その接頭辞の比較は `PathUtils::rutaBajo` にあり、Windows では
  `/` と `\` を同じ区切りとして扱います。ブラウザーは `std::filesystem` から `\` 付きのパスを受け取り、
  シーンは `/` で解決するためです。**右クリックによる名前の変更**（グリッドとツリー）は
  `RenombrarElemento.h` にあります。両方のパネルで同じモーダルを使い、ディスク上の処理も 1 本で、
  変更が行われれば同じ `ArchivosReubicados` を公開します。名前を変える側は自分のナビゲーションを
  引き続き管理します（ツリーは再スキャンの前に `rutaVisible` とパスによる枝の展開を移します）。
  `GestorDeArchivos::renombrar` も既存の移動先を上書きしません（移動と同じ基準で、大文字小文字の
  変更などのため **同じ** 要素だけを許します）。`GestorDeArchivos::mover` はアトミックな `rename` を
  使い、移動先が別のボリュームにある場合だけコピー＋削除に切り替えます。使用中の移動先の上書きや、
  フォルダーを自分自身の中に入れることは拒否します。シーンを読み込むとき、`GameScene::loadScene`
  は同じモジュールを呼んで壊れた参照を修復します（プロジェクトのルートの下で名前を探します）。
  一致が 1 つなら修復して保存し、複数またはゼロならログで警告して推測はしません。
  プロジェクトの **外** から来るもの（システムのファイルエクスプローラーからのドラッグと、システムの
  クリップボードからの `Ctrl+V` での貼り付け）は、エディターがファサードに注入する 2 つの契約
  `IServicioDrop` と `IServicioPortapapeles` を通って入ります。ファイルのモジュールはシステムの
  API も GLFW も知りません。`ReceptorDropGlfw` はドロップされたパスをキューに入れ（システムは GUI の
  フレームの外でそれを渡します）、`PortapapelesSistema` はプラットフォームのクリップボード
  （Windows では `CF_HDROP`、Linux では `text/uri-list`）から読み取ります。純粋なパーサーは
  `PortapapelesParsers.h` にあります。インポートの方針は `ImportarArchivos.h` にあり、上書きせずに
  コピーし（一意の名前を作ります）、フォルダーは再帰的にコピーし、1 つの元が失敗しても残りは
  中断しません。
- `SceneSelectedInterface` は注入されたシーンを監視し、編集操作を `EditorController` に任せます。
  オブジェクトの作成には `GameObjectFactory` を使います。
- `SceneObjectTree` はオブジェクトのツリーを描きます（ドラッグ＆ドロップで親を変更）。
- `SettingsObjectInterface` は選択された `GameObject` を検査し、存在する各コンポーネントに固有の
  `Settings*` パネルを作成／更新します。`SettingsTransform` の **「ギズモ有効」** チェックボックスは、
  選択を解除せずにその transform（オブジェクトのもの、またはコライダーのオフセット）のギズモを
  オン／オフします。
- `SceneMenuBarInterface` はデバッグ／ゲームの操作を、シミュレーション中は一時停止／Reset／終了を
  提供します。遷移はオーケストレーターを通ります。
- `MenuGUI` は `MenusGUI` パッケージ（メインメニュー）のファサードです：`MenuModel`（純粋な
  ロジック）+ `MenuView`（ImGui）+ `StartMenuPresenter`（エンジンとの橋渡し）。
  `src/GUI/MenusGUI/README.ja.md` を参照。
- **解像度に合わせて変わる GUI：** 基本のフォントサイズは 15 px で、`TemaEditor` は
  `EscalaInterfaz::vigente()`（モニターの倍率、またはユーザーがオプションで設定した倍率）で余白、
  角の丸み、フォントを拡大縮小します。倍率の変更（オプションまたは
  `glfwSetWindowContentScaleCallback`）は、`MainBucle` で `ImGui::NewFrame()` の前に適用し直します。
  新しいコードのルール：GUI のサイズを固定のピクセルで書かず、13 px の基本フォントに対する `n` を
  表す `Ui::px(n)`（`GUI/Tema/Escala.h`）を書くか、`GetFrameHeight()`/
  `GetContentRegionAvail()` を使います。

### テキストと言語

エンジンが表示するテキストはすべて 1 つのファイル `src/Localizacion/Textos.inc` に、**位置で
対応させる** 形式で入っています：

- ファイルには言語ごとに 1 つのブロックがあります。各ブロックは `IDIOMA(番号, "コード", "名前")` で
  始まり、番号は順番どおりです：`0` はスペイン語（基準言語）、`1` は英語、`2` はポルトガル語
  （ブラジル）、`3` はロシア語、`4` はドイツ語、`5` は日本語。名前はその言語自身で書きます
  （`"Español"`、`"Русский"`、`"日本語"`）。コンボボックスに表示されるのがこれです。
- すべてのブロックが同じ **N** 個のテキストを同じ順で持ちます（`Localizacion::kCantidadTextos`）。
  N はある言語と次の言語の間隔です。
- 言語 `n` の位置 `i` のテキストは、1 つの表の `n * N + i` にあります。コードは
  `Localizacion::texto(numeroIdioma, Texto::Nombre)` で取得します。`Texto::Nombre` はブロック 0
  から生成した位置 `i` なので、誰も裸の数字を書きません。
- コンパイラーは（`static_assert` で）言語の番号が順番どおりで、各ブロックが同じテキストを同じ位置に
  持つことを確認します。欠けたテキストや位置のずれたテキストはコンパイルできません。
- ある言語の空のテキスト（`""`）は言語 0 のものを表示します。存在しない言語番号は言語 0 を
  使います。
- 設定には番号や名前ではなく **コード**（`"es"`、`"en"`）を保存するので、言語の並べ替えや名前の
  変更で保存内容が壊れることはありません。古い値（ñ のない `"Espanol"`、`"English"`）は読み込み時に
  移行します。
- テキストの追加：**すべての** ブロックの同じ位置に `TEXTO(Nombre, "...")` の行を 1 行。言語の
  追加：`ExtractorTextosCpp --nuevo-idioma <コード> <名前>` が空のテキストのブロックを末尾に追加し、
  `--traducciones <json> --bloque N` でそれを読み込みます。言語は自動で言語のコンボに現れます。
  未翻訳のテキストが残っている場合（`Localizacion::textosSinTraducir`）や、ある文字のグリフが
  `Fuentes/` のフォントにない場合、`idiomas-tests` は失敗します。
- ImGui 向けには `Localizacion::etiqueta(Texto::X)` が `"<テキスト>###X"` を作ります。言語を変えても
  ID は変わりません。モーダルはタイトルを翻訳し、固定の ID（`"###DialogoRenombrar"`）を保ちます。
  その `OpenPopup` も同じ ID を使います。
- エディターの現在の言語：起動時に `main` が、言語の変更時に `MainGUI` が設定します
  （`Localizacion::fijarIdiomaActual`）。ウィンドウは `Localizacion::tr(Texto::X)` で読み、すぐに
  切り替わります。
- 書き方の規則：ファイルは UTF-8 で、テキストは正しい綴りで書きます（アクセント、ñ、`¿?`、キリル
  文字、かなと漢字。`FuentesEditor` が読み込む Noto フォントで描かれ、MSVC は `/utf-8` で
  コンパイルします）。スペイン語は voseo（「Escribí」「Seleccioná」）を使い、大文字は最初の 1 文字
  だけ（「Eliminar carpeta」）。英語も同様です（「Delete folder」）。常に文全体で書きます。別の言語
  では同じように文を組み立てられないので、単語だけを差し込む「del %s」は使いません。ポルトガル語、
  ロシア語、ドイツ語は丁寧な言い方、日本語は丁寧語（です／ます）と全角の句読点を使います。翻訳は
  同じ `%` 指定子を同じ順で保ちます（ツールと `idiomas-tests` が確認します）。
- ツール：テキストは `ExtractorTextosCpp`（別のリポジトリー `TheOpenTool`）でコードから
  `Textos.inc` に移します。

状況：エディターが ImGui に直接渡すテキストはすべて `Textos.inc` から来ます（スタートメニュー、
メニューバー、階層、ブラウザー、インスペクター、ステータスバー、エクスポート、パーティクル、
ターミナル、カメラ）。コンボの一覧は `Texto` で組み立て、描画時に翻訳します。コンポーネントの名前
（「コンポーネントを追加」メニューとインスペクターの見出し）とスカイボックスの面も同様です。検査 API
とログのメッセージは意図的に対象外です。

ウィンドウのタイトル：各ウィンドウは内部名（`WindowNames::Settings`）を保ち、これが保存状態、ドック、
Mod のキーになります。`ImGui::Begin` は `WindowNames::titulo(nombre)` を受け取り、これが
`"Inspector###Settings"` を作ります。ImGui は `###` 以降の部分だけで ID を計算するので、言語を
変えても別のウィンドウが作られたり移動したりしません。ドックは `WindowNames::idImGui(nombre)`
（`"###Settings"`）で探して固定します。この方式に移ったとき、保存されていた `imgui.ini`（ID に
`"Settings"` を使っていた）は一度だけ一致しなくなり、ウィンドウは既定の位置に戻ります。

### 保存

- `BBDDObjetos.txt` ファイルと個々の `.db` を担当するのは `SceneSerializer` だけです。先行順で保存
  します。各オブジェクトのバイナリーを書いてパスを記録し、子のブロックを開くには `=>`、閉じるには
  `<=` を挿入します。
- 読み込みはシーンを **再帰的に** 作り直し（マーカーを先読みする `loadPreOrder`）、親と子を復元
  します。各オブジェクトは `EditorController` を通して `SceneRegistry` に直接挿入します。インデックスは
  **バイナリー** モードで開き（先読みの `seekg(tellg())` は CRLF のテキストモードでは信頼できません。
  `DocuTecnicoBugs.ja.md` §7 を参照）、各行を厳格なパターン `ObjectN<整数>.db` で検証します。
  一致しないもの —またはルートのバイナリー `ObjectN0.db` を読んでしまう id 0 の子— は警告付きで
  飛ばします。
- `Binario` はエンティティが使うバイナリーストリームをカプセル化します。
- `GameObject::saveEntity/loadEntity` は独自のバイナリーシリアライズ（グローバルとローカルの属性、
  コンポーネント）を調整します。
- エディターの設定は **唯一の信頼できる情報源** で JSON に保存します：
  `Configuracion/ProjectPaths.{h,cpp}`（パス）の上の `Configuracion/ConfigPersistence.{h,cpp}`
  （純粋な JSON、状態なし）で、`EditorConfig.{h,cpp}` が main、シーン、テストに `datos()` と
  `cargar*/guardar*` を公開する安定したファサードです。**プロジェクトのライフサイクル**
  （`asegurarEstructuraProyecto`、`asegurarEstructuraBase`、`renombrarProyecto`、
  `eliminarProyecto`）は EditorConfig には実装されていません。CRUD、旧構成からの移行、デバイス間の
  コピーの代替手段の唯一の持ち主である **`ProjectManager` への委譲** です（移行ではデータのルートに
  散らばったフォルダーを `Proyects/` に移します。エンジンの予約フォルダー —`Proyects`、
  `Configuraciones`、`Exportaciones`、`Mods`、`cache`（Mod のキャッシュ）、`logs` など— は
  `ProjectPaths::esReservado` で除外します）。起動時にどのプロジェクトを開いておくかの方針
  （`--proyecto` がなければメニュー、そして初回起動かどうか）は、ディスクにも UI にも触れずに
  `Configuracion/ProyectoInicial.h` に分離されています。このファサードの上でプロジェクトの流れ全体
  （起動、開く、保存、名前の変更、削除、エクスポートで何をするか、現在の `imgui.ini` はどれか）を
  統括するのは `Proyectos/GestorDeProyectos`（`main.cpp` から切り出し）です。バイナリーの隣に
  2 つのファイルを保存し（Linux と Windows）、各フィールドはマシンの設定か開いているプロジェクトの
  設定かによってどちらかに入ります：
  `<directorioEjecutable>/FunshiEngine-DATA/Configuraciones/Configuracion.json`
  （**全体**：最後のプロジェクト、言語（コード `es`/`en`）、カメラの感度、移動の感度、外観の
  プロファイル）と `Proyects/<プロジェクト>/Memory/ConfiguracionProyecto.json`
  （**プロジェクトごと**：ギズモの操作と座標系、カメラのウィンドウ、`GUIManager` のウィンドウの
  開閉状態、id によるアクティブカメラ）。

ファイルがなかったり壊れていたりしても動きます。既定値は `EditorConfig.h`/
  `ConfigPersistence.h` にあります。
  ルート `FunshiEngine-DATA` は常に `<directorioEjecutable>/FunshiEngine-DATA` とは限りません。
  `ProjectPaths::directorioBase()` は書き込めるかを試して決め、書き込めなければユーザーのデータ
  フォルダー（Windows では `%APPDATA%`、Linux では `$XDG_DATA_HOME` または `~/.local/share`）に
  切り替えます。下の「データのルートの決め方」を参照。
  - **アトミックな書き込み**：`ConfigPersistence::escribirJson` は `<ファイル>.tmp` に書いてから
    上書きの名前変更をします。書き込みの途中で中断しても、途切れた JSON や残った一時ファイルは
    残りません。
  - **全体設定の遅延保存**：`EditorConfig::solicitarGuardadoGeneral` はオプションでのその場の
    変更をキューに入れ、`volcarGuardadoGeneral()`（main が毎フレーム 1 回呼ぶ）は
    `kIntervaloEscritura`（250 ms）ごとに最大 1 回だけ書き込みます。`guardarGeneral()`
    （Ctrl+S、終了、リセット）は待たずに保留分を書き出します。
  - レイアウトの `imgui.ini` もプロジェクトの隣に保存します（CWD ではありません）。
- `Proyects/<プロジェクト>/Memory/Rendimiento.json`：ゲームのパフォーマンス設定（プロファイル、描画、品質、影、物理）。**プロジェクトのパフォーマンス** ウィンドウで編集します。`Configuracion/ConfigRendimiento.h`（GL なし、ヘッダーのみ）が読み込みとアトミックな書き込みを行い、各値を範囲内に収め、知らないキーは保持します。エディターはプロジェクトを開くときに、エクスポートされたゲームは `Data/Rendimiento.json` から読み込みます（デスクトップと Android のエクスポーターがコピーします）。ファイルがなければ従来どおりの動作になります。エンジンの他の部分は `ConfigRendimiento::actual()` で参照します。 裏面カリング（`dibujado.descarteCarasTraseras`）: `MeshRendererDibujo` は描画ごとに `GL_CULL_FACE` を有効にします。ただし両面マテリアル（`IMaterial::esDobleCara()`。Material v4 `FMtD` として保存され、両面でなければ従来どおり v3 `FMtC` で書き込まれます）は除き、負のスケールでは表面の向きを反転します。`ProjectManager` は新しいプロジェクトをカリング有効で作成し、`AssimpMeshLoader` はモデルの面の大半が裏返っていると警告します（`Mesh::proporcionCarasInvertidas()`）。 `dibujado.ordenarObjetos` が有効なとき、シーンのパスは見えるメッシュを集めて `Rendering::ordenarDibujos`（`Rendering/Escena/OrdenDibujo`）で並べ替えます。不透明なものは距離の段階、マテリアル、手前から奥の順、透明なものは最後に奥から手前へ、デバッグ用マーカーはその後です。常に（スイッチなしで）、`ShaderProgram` はすでに同じ値を持つ uniform を再送しません（そのプログラムがアクティブな間のみ）。また、地平線のフェードに届かない不透明な領域はブレンドなしで描画します。 `dibujado.instanciado` がオンで、バックエンドに `glDrawElementsInstanced` がある場合（`IRenderBackend::soportaInstanciado()`）、`Rendering::agruparInstancias` は骨のない不透明なコピーのうち、メッシュ、マテリアルのシグネチャ（`mezclarFirmaMaterial`: ポインタではなく値）、行列式の符号が同じものをまとめます。各グループは `drawMeshInstanced` で描画します（行列は属性 7-10、メッシュシェーダーの `uInstanciado`）。 `PasadaSombras` はマップごとにシグネチャを作ります（`Rendering/Sombras/CacheSombras`: ライトの行列、マップのテクスチャと解像度、その範囲に触れる各メッシュと地形。地形があるときはカメラも）。`sombras.estaticasCacheadas` がオンなら、シグネチャが最後の完全な描画と同じスロットは描き直しません。ボーンを持つキャスターはシグネチャを無効にします。 `calidad.lod` と `calidad.lodAutomatico` がオンなら、`Rendering/Mallas/NivelesDetalle`（meshoptimizer、境界固定）が同じ頂点の上にインデックスのレベルを作ります。`MeshRenderer::obtenerGpu` はそれをメッシュのインデックスの後ろに同じ EBO で送り（`MeshGPU::fijarIndicesBase`）、シーンのパスは `DescarteObjetos::fraccionPantalla` と `elegirNivelDetalle` でレベルを選びます（インスタンシングのキーにも含めます）。
- プロジェクトのフォルダー：`Proyects/<プロジェクト>/` に `Memory/`（シーン、プロジェクトの設定、
  `imgui.ini`）と、アセットのルート `src<プロジェクト>/`（メッシュ、テクスチャ、マテリアル、
  ユーザーが作るアセットのフォルダー。エフェクトのウィンドウで生成したエフェクトプロファイルは
  `src<プロジェクト>/Particulas/` に、プレハブは `src<プロジェクト>/Prefabs/` に入ります）。これらの
  パスは `ProjectPaths`（`directorioSrc`、`directorioScripts`）から取ります。スタンドアロンの
  ゲームのエクスポーターも、プロジェクトのフォルダーから自分で組み立てるのではなく、
  `Exportador/RutasExportacion.h`（純粋なロジック、ヘッダーのみ）を通してそこから取得します。
  手で組み立てていたころはコピーが黙って飛ばされ、エクスポートしたゲームには音もユーザーの
  スクリプトも設定もありませんでした。
- エンジンが作るのは `Memory/`、`src<プロジェクト>/`、全体の `Mods/` フォルダーだけです。アセットの
  フォルダー（`Sonidos/`、`Scripts/`、プロジェクトの `Mods/`）はユーザーがブラウザーから作ります。
  アセットはパスで参照するので、特定のフォルダーに依存するものはありません。
- 既知の制限：バイナリーシリアライズのバージョン管理は **部分的** です（いくつかのコンポーネントは
  マジックとバージョンを持ち、シーンはインデックスを厳格に検証しますが、コンポーネントの型ごとの
  全体的なバージョン管理やサイズの正式な検証はありません）。バージョンのないコンポーネントの属性の
  構造を変えると、保存済みのシーンは今も無効になります。

### 動的スクリプト

- `Script`（コンポーネント）はモジュールのライフサイクルを統括し、フィールド（`SerializeField`）の
  値をシーンのバイナリーシリアライズに保存します。
- `ScriptRuntime` は拡張子ごとにバックエンドを登録し、ソースをコンパイル／読み込みし、更新日時を
  比べてホットリロードを行います（値を保持し、フィールド名で再注入します）。
- `IScriptBehaviour` はインターフェース `onStart`/`onUpdate`/`onStop` と `camposReflejados()`
  を定義します。エンジンは、スクリプトがエンジンとリンクしなくて済むよう、テーブル
  `MotorScript::ApiScriptGameObject`（名前、回転／スケールの getter を含む transform 全体、
  ログ、`RigidBody` による水平移動／ジャンプの制御）とテーブル `MotorScript::ScriptServices`
  （パスによるオーディオと音楽、名前・id・タグによるオブジェクト検索、`InputScripts` による
  キーボードの問い合わせ。シミュレーション開始時に `GameScene` が注入）を注入します。どちらの
  テーブルも、実行時の確認用に末尾に `version` フィールドを置く APPEND-ONLY のバージョン管理です。
  transform の API の位置はローカルです。終了時、GameScene は `onStop` が終わるまでサービスを保ち、
  スクリプトが鳴らしたオーディオのハンドルを止めてからコンテキストを切り離します。コンポーネントの
  オーディオの所有には影響しません。`InputScripts` は現在のフレームでのキーボードのエッジと
  マウスの移動量（ピクセル）を公開します。
-   `BehaviourReflection` はマクロ（`REFLECT_INICIO`、`CAMPO`、`ARRAY`、`GRUPO`、`GRUPOS`、
  `COMPONENTE`、`FIN`）によるリフレクション、型付きの値の変換、フィールドの自己記述的な
  バイナリーシリアライズを実装します。
- 別のオブジェクトのコンポーネントへの参照（`TagTipo::Componente`、マクロ
  `REFLECT_COMPONENTE(campo, "Tipo")`）は **持ち主のオブジェクトの名前** でシリアライズします。
  エンジンは `GameScene` が注入する 2 つのフック（`fijarResolverComponentes`）で解決します：
  名前＋型 → ポインター、ポインター → 持ち主の名前。
- API は物理プロパティ（質量、ボディごとの重力、摩擦、固定）、全体の重力、オブジェクト管理
  （作成／複製／破棄、コライダーとボディの追加）をカバーし、フレームの終わりまで遅らせるキューを
  使います。`ClonadorObjetos`（シリアライズの往復によるディープコピー）は、スクリプトとエディターの
  Ctrl+C/V（`EditorController::duplicarObjeto`）が共有します。
- `BackendCpp` は設定されたコンパイラーで `.cpp` を `.so`/`.dll` にコンパイルし、
  `dlopen`/`LoadLibrary` で読み込みます。`BackendJava`（任意、`-DFUNSHI_JAVA=ON`）は `javac` で
  コンパイルし、JNI で動的に読み込んだ JVM の上で実行します。Java は、モジュールと直接リンクせずに、
  `Nativo` のネイティブ関数を通して同じオブジェクトの関数とシーンのサービスを使います。C++ と Java
  のキャッシュはスクリプトのランタイムのバージョンを含むので、API／ランタイムが変わるとソースを
  再コンパイルします。エンジンのバージョン間のバイナリー ABI は提供しません。
  Java のツールチェーンの選択は `Behaviour/Backends/ResolucionJdk.h` にあり、純粋なコード（JNI
  なしなので、ヘッドレスのテストで確認できます）です。候補のルートを決まった順に調べ、同じルートの
  `libjvm` と `javac` を **組み合わせる** ので、`.class` は実行するのと同じ JDK でコンパイル
  されます（ツールチェーンが 2 つあると、JVM より新しい `javac` が `UnsupportedClassVersionError`
  を生み、エンジンはそれを「クラスが見つからない」と報告していました）。`FUNSHI_LIBJVM` と
  `JAVAC` は引き続き探索より優先されます。選んだルートに `javac` がない（JRE である）場合、別の
  コンパイラーは探しません。`FindJNI` が渡すライブラリーはルートではなく **ファイル** のパスとして
  埋め込まれるので、別に処理し、そのファイルがマシンに存在する場合だけ使います。ルートの一覧に
  通すと必ず捨てられていたからです（`<ファイル>/lib/server/libjvm.so` を探していました）。
  JNI の境界を越えるテキスト（`NewStringUTF`）は `std::filesystem::path::u8string` で UTF-8 に
  変換します。Windows ではネイティブの ANSI エンコーディングを UTF-8 に変換するためです。
  `JavaVMOption` と `Proceso::ejecutar` に渡すパスは、これらの API がネイティブのエンコーディングを
  使うので、意図的にナロー文字列のままにしています。
  スクリプトをコンパイルするフラグは `Behaviour/Backends/ComandoCompilacionCpp.h` にあり、
  エンジンと同じ CRT の取り決め（構成に応じて `/MD` または `/MDd`、加えて `/EHsc`）に従います。
  リフレクションは、一方のモジュールが確保し他方が解放する STL オブジェクトとともに `.dll` の境界を
  越えるので、別の CRT（例：静的な `/MT`）を使うとヒープが分かれてメモリーが壊れます。
- エディター（`SettingsScript`）はリフレクションされたフィールド（スカラー、配列、グループ、
  `GameObject` や `InterfaceComponent` のようなコンポーネントへの参照。インスペクターから
  ドラッグして割り当て可能）を描き、再コンパイルを起動します。
- どのコンパイラーを呼ぶかは、他と同じ基準で `BackendCpp::compilador()` が決めます：環境の
  `FUNSHI_CXX` があればそれ（常に優先）、CMake が埋め込んだ値は **ディスク上に存在する場合だけ**
  —埋め込まれたパスはビルドしたマシンのもので、ユーザーのマシンには存在しません—、それ以外では
  マシンに MSVC のツールセットがあれば PATH の `cl`、他のプラットフォームでは `g++`。MSVC の環境は
  `vcvars64EnRaices` から得ます。これは Visual Studio のルートから 2 階層下
  （`<ルート>/<年>/<エディション>`、同じ構造の Build Tools も）で `vcvars64.bat` を探します。
  Visual Studio があれば、vcvars の環境自体が PATH に入れるので単に `cl` を呼びます。そのため
  エンジンはインストールされたバージョンに縛られません。2 つの判断は、偽のパスで Windows なしに
  テストできるよう、`ComandoCompilacionCpp.h` の純粋な関数（`elegirCompilador` と、ルートを
  引数で受け取る `vcvars64EnRaices`）になっています。
- スクリプトがコンパイル時にインクルードするヘッダー（`Behaviour/IScriptBehaviour.h` と、それが
  引き込む 3 つ）は `RutaCabecerasScript` で解決します。エンジンはソースのフォルダーを
  `FUNSHI_SRC_DIR` で受け取ります。パッケージはこれを相対名 `include` にしておき、エディターは
  実行ファイルのフォルダーを基準に解決します（開発用のビルドはチェックアウトの絶対パスで上書き
  します）。そのフォルダーがなければ、存在しない `-I` でコンパイラーを失敗させるのではなく、
  バックエンドが呼び出す前に警告します。

### Web のゲーム UI

ゲームのグラフィカルな UI（HUD）は HTML/CSS/JS で書き、組み込みの Web エンジンの上に載せます。
このサブシステムは `src/WebUI/` にあり、オーディオとスクリプトのバックエンドと同じ Strategy +
レジストリーのパターンに従います：

- `InterfaceComponent` は `.html` のパス（と配置：アンカー、オフセット、サイズ、`z`）だけを
  保持します。相対的なリソース（CSS、JS、画像）は Web エンジン自身が解決します。
- `IWebUIBackend` は Web エンジンの契約です：`ejecutarSubproceso`（Web エンジンのサブプロセスの
  役割。`main` で何よりも先に実行）、`inicializar`（GL の準備ができた後、プロセスごとに 1 回の
  起動）、`bombear`（フレームごとのメッセージループ）、`cargar`、`redimensionar`、`actualizar`、
  `establecerEstado`（JSON の状態をページに渡す）、`leerSalida`（`FunshiUI.salida` を集める）、
  `render`（ImGui 用のテクスチャハンドルを返す）、中立的な入力（`BotonRatonWebUI` によるマウス、
  ホイール、GLFW のコードによるキーボード、フォーカス）、`descargar`、`apagar`。どのメソッドにも
  既定の振る舞いはありません。各バックエンドが自分で宣言するので、不完全なバックエンドは、エンジンが
  気づかない沈黙を継承するのではなく、コンパイルできなくなります。
- `WebUIRuntime` は振り分けのファサードです。バックエンドのレジストリーを持ち、アクティブなものを
  選びます（設定により、名前が不明なら null に切り替え）。全体のサイクル（`ejecutarSubproceso`、
  `inicializar`、`bombear`、`apagar`。`main.cpp` と `main_juego.cpp` が呼びます）を公開し、各ビューの
  サイクルをアクティブなバックエンドに転送します。エンジンの他の部分が使う唯一の入口です。
- `BackendNullWebUI` は、ヘッドレスのテストと CI のために、Web エンジンも GL もなしでサイクル全体を
  実行します。
- `BackendCefWebUI` は CEF 154（Chromium）の上の本物のバックエンドです。ビューごとに 1 つの
  オフスクリーン（OSR）ウィンドウ、`updateTexture2D` による BGRA ビットマップからテクスチャへの
  転送、`console.log` の目印による JS の出力、GLFW→VK の対応表によるキーボード。独自の C++20 の
  ユニット（`BackendCef.cpp`、pimpl で、他の場所に CEF のヘッダーはありません）にあり、
  `-DFUNSHI_CEF=ON`（`-DFUNSHI_WEBUI=ON` が必要）のときだけコンパイルされます。CMake は固定した
  配布物をビルドディレクトリーにダウンロードし、ランタイムをバイナリーの隣にコピーします。CEF が
  なければランタイムは null に切り替わります。
- `EstadoInterfaces` は、生きている UI ごとに 2 つの JSON ツリーを保持します：エンジンがページに
  渡す **状態** と、ページが返す **出力** です。JSON Pointer 風のパスで操作します。純粋なロジック
  （pimpl + nlohmann）で、GL もバックエンドもなく、スクリプトはサービスのテーブルを通して操作
  します。
- `VistasWebUI` はシーンの生きているビュー（アクティブな UI ごとに 1 つ）を管理します。登録し、
  `.html` のパスが変わったときやディスク上のファイルが変わったとき（`mtime` の印、スクリプトの
  `cambioElFuente` パターン）に再読み込みし、サイズを変え、保留中の状態を渡し、出力を集め、進め、
  アクティブでなくなったものを捨てます。
- `GameScene` はアクティブな UI を集め（`InterfacesJuego`）、`VistasWebUI` をゲーム領域のサイズと
  その `EstadoInterfaces` に同期させ、各ビューをテクスチャとともに ImGui の *draw list* で、`z` の
  順を守って描きます。エディターでは、選択した UI のビューを表示するドッキング可能な
  `インターフェースビュー` ウィンドウも描きます（プレビュー + ホバーでフォーカスするローカル入力）。

---

## 5. 外部の依存関係

| 依存ライブラリー | 用途 | 組み込み方 |
|---|---|---|
| GLFW | ウィンドウ、OpenGL コンテキスト、入力イベント | `find_package(glfw3)` |
| OpenGL 3.3 core | `GLFuncs` による描画（シェーダー、VBO/VAO、FBO） | `find_package(OpenGL)`（GLU なし） |
| Bullet Physics | 物理と衝突（btDiscreteDynamicsWorld） | `find_package(Bullet)`、従来のターゲットへの代替あり。**RTTI なし** でビルドされる（vcpkg は `USE_MSVC_DISABLE_RTTI=ON` で `bullet3` を入れる）ので、shape は `dynamic_cast` ではなく「shape type」（`TiposShapeBullet`）で識別します。 |
| Assimp | 3D モデルの読み込み（`USE_ASSIMP` で任意） | `find_package(assimp)` |
| GLM | Transform とカメラの数学（`GLM_ENABLE_EXPERIMENTAL`） | `External/glm` があればそれを、なければシステムの `find_package(glm)` を使う |
| nlohmann/json | `EditorConfig`（設定の保存） | `External/nlohmann` に同梱 |
| Dear ImGui | エディターの UI | `src/ImGui/` に組み込み |
| ImGuizmo | 変換のギズモ | `FunshiEngineGL/ImGuizmo/` に組み込み |
| ncurses / X11 | Linux でのリンク | `find_package(Curses)` + X11/Xrandr/Xi |

Windows ではさらに `opengl32` と `dbghelp`（`RuntimeException` のスタックトレース用）をリンク
します。`glu32` はもうリンクしません。即時モードがなくなり、使われている `glu*` は残っていません。

---

## 6. コードの構成

基本の規則はクラスごとに `.h`/`.cpp` の組です。例外は次のとおりです：

- テンプレートのインスタンス化のためにヘッダーのみでなければならない汎用データ構造。
- 現在の結合のため一部をインラインにしている小さなコンポーネントと一部の GUI インターフェース。
- 元の構成を保つサードパーティーのヘッダー。

### 6.1 モジュールごとのサブフォルダー

ファイルの多いモジュールは、責務ごとのサブフォルダーにまとめています（どのフォルダーの階層にも、
ばらのファイルを十数個以上は置きません）：

| モジュール | サブフォルダー |
|--------|-------------|
| `Objetos/Componentes/` | `Nucleo/`（Component、ComponentFactory、CatalogoComponentes）、`Escena/`（Transform、CameraComponent、Light、Grid）、`Render/`（Model、Material(es)、リゾルバー、Color、Skybox、SpriteRenderer）、`Audio/`、`Interfaz/`（InterfaceComponent、CanvasUI）、`Juego2D/`（Tilemap、Animador2D）、`Efectos/`（EmisorParticulas、EfectoPantalla）、`Scripting/`（Script）、`Colliders/`、`RigidBody/`、`Sombras/` |
| `Rendering/` | `Lineas/`、`Mallas/`（MeshGPU、MeshRenderer、DibujoModelo）、`Cielo/`、`Render2D/`（Sprite、Tilemap、パーティクル、UI）、`Escena/`（SceneRenderer、RenderTarget、ProyeccionCamara、DescarteObjetos）、`Texturas/`、`Sombras/`、`Shaders/`、`Backend/`、`Preview/`、`Efectos/`（EfectosPantalla、PasadaEfectos、ResolucionEfectos、ReflexionUniforms、VistaPreviaEfecto、PlantillaEfecto）、`Estadisticas/`（EstadisticasCuadro） |
| `Comandos/` | `Objetos/`、`Componentes/`、`Transform/`（`IComando.h` と `GestorComandos.h` はルート） |
| `Scenes/` | `Serializacion/`、`Editor/`（EditorController、GizmoController）、`Registro/`（SceneRegistry）、`Juego/`（InterfacesJuego、CameraFrameSafety、Canvas3D、PlanoCanvas）。`GameScene` はルート |
| `Assets/` | `Mallas/`、`Imagenes/`、`Tiles/`（`AssetPath.h` と `AssetException.h` はルート） |
| `Mods/` | `Formato/`（ZIP、マニフェスト、バージョン）、`Carga/`、`Api/` |
| `FileManager/` | `Portapapeles/`、`Drop/`、`Procesos/` |
| `Particulas/` | `Perfil/`（プロファイルの読み書き） |

### 6.2 サイズで分割したファイル

エンジン自身のファイルはどれも 450 行を超えません（サードパーティーのもの —ImGui、miniaudio、
stb、json、miniz、ImGuiColorTextEdit— はそのままです）。例外は `Localizacion/Textos.inc` です。
すべてのテキストを持つデータファイルで、言語ごとに大きくなるので分割しません。大きなクラスは、
同じ接頭辞を持ち、それぞれ 1 つの責務を持つ複数のユニットに分けます。例：`GameScene.cpp`、
`GameSceneSimulacion.cpp`、`GameSceneCamaras.cpp`、`GameSceneGUI.cpp`、
`GameSceneUpdate.cpp`、`GameSceneScripts.cpp`、`GameSceneFrame.cpp`。共有するもの（インクルード、
定数、補助関数）は、それらのユニットだけがインクルードする内部ヘッダー `<名前>Detalle.h` に
置きます：

- 状態を持たない補助関数は内部リンケージのままにします（ユニットごとに 1 つのコピー）。
- 自分の状態を持つもの（ローカルの `static` 変数）と、元のユニットのグローバル変数は定義を 1 つだけ
  持ち、内部ヘッダーで `extern` 宣言します。
- ユニット間で共有する型は名前空間 `<名前>Detalle` に置きます。

エディターは `main.cpp`（`EjecutarMotor`）で始まり、そこでオブジェクトを作って、
`ContextoEditor` を渡しながら `MainArranque.cpp`、`MainGUI.cpp`、`MainBucle.cpp` の段階を呼びます
（`MainDetalle.h` を参照）。

`CMakeLists.txt` は `GLOB_RECURSE CONFIGURE_DEPENDS` で `src/` の下の `.cpp` と `.h` を自動で
見つけます。新しい実装ファイルは手で列挙しなくてもビルドに入ります。ImGui のファイルは
`src/ImGui/` から、ImGuizmo のファイルは `ImGuizmo/`（`src/` の外）から別に集めます。

実行ファイルのほかに、プロジェクトは CTest に登録した **51 個のヘッドレスのテストターゲット** を
定義しています（`scripts-java-tests` は `-DFUNSHI_JAVA=ON` のときだけ登録されます。そのうち 27 個は
`BUILD_ENGINE=ON` のときだけ存在します —`catalogo-componentes-tests`、`comandos-tests`、
`emisor-particulas-tests`、`escena-serializacion-tests`、`exportacion-tests`、
`iconos-componentes-tests`、`iluminacion-tests`、`inspeccion-escena-tests`、
`interface-component-tests`、`interfaces-juego-tests`、`malla-regiones-tests`、
`manifiesto-assets-tests`、`materiales-regiones-tests`、`orquestador-estado-tests`、
`prefab-tests`、`preview-material-tests`、`primitivas3d-tests`、`scripts-java-tests`、
`serializacion-tests`、`shaders-tests`、`sombras-tests`、`tema-tests`、`widgets-tests`、`rotacion-euler-tests`、`tilemap-tests`、
`canvas-tests`、`webui-runtime-tests`— 。残りの 24 個は `BUILD_ENGINE=OFF` でも
ビルドできます）：

- `filemanager-tests`（Linux で 190、Windows の MinGW で 181、MSVC で 183）：一時的なプロジェクトに
  対して、ウィンドウもグラフィックスタックもなしに `GestorDeArchivos`/`FileManager`/
  `FileSystemWatcher` を試します。移動元と移動先のフォルダーでグリッドのキャッシュを明示的に
  無効にするドラッグ、ブラウザーのビューでの右クリックによる名前の変更、フォルダーの作成
  （ツリーとグリッドが共有する `CrearCarpeta`：名前を検証し、重複した名前はモーダルを閉じずに
  警告し、カウンターは 1 回だけ増やします）を含みます。さらに `SelectorArchivoCubemap` の純粋な
  ロジック（キューブマップの拡張子のフィルターと、面の不足や解像度の不一致の警告）も含みます。
  これはモーダルの描画の外にあるので、ここで ImGui のコンテキストを作らずに試します。
- `importar-proyecto-tests`（24）：「プロジェクトの設定」の「プロジェクトをインポート」。
  プロジェクトをフォルダーまたは `.fnep`（手で名前を変えたフォルダーも）で認識し、プロジェクトで
  ないもの、存在しないもの、すでに `Proyects/` にあるものを拒否します。コピーは正しい名前の
  `.fnep` を 1 つだけ残し、元には触れず、一時フォルダーも残しません。別の名前なら `src<名前>` の
  名前を変えます。重複した名前や不正な名前では何もインポートしません。
- `importar-archivos-tests`（45）：プロジェクトの外から来るファイル（システムのファイル
  エクスプローラーからのドラッグや Ctrl+V での貼り付け）のインポート。コピーは何も上書きせず一意の
  名前を作り（`a.txt` → `a (1).txt`）、フォルダーは再帰的にコピーし、存在しない元はエラーにしても
  残りは中断しません。クリップボードのパーサーは純粋な関数としてテストします（空白や非 ASCII を
  含むパスの Linux の `text/uri-list`、ANSI と UTF-16 の Windows の `DROPFILES` ブロックと、その
  UTF-8 への変換）。
- `proceso-tests`（30）：シェルを使わないプロセス実行 `Proceso`：argv のバイト単位の往復
  （バイナリーが空白を含むフォルダーにコピーした自分自身を、意地の悪い引数で再起動）、終了コード、
  ログの切り詰め、「末尾に追記」モード（複数の段階が互いに上書きせず同じファイルに書く）、`cwd`、
  追加の環境、`citar()` の表、そして Windows では vcvars の環境を集める `cmd.exe` の生のレシピ。
- `configuracion-tests`（174）：`EditorConfig` の JSON の往復（全体とプロジェクトごと、
  `ConfigPersistence`/`ProjectPaths` で）、ファイルがない／壊れている／不完全なときの寛容な読み込み、
  旧来の `menu/*` より新しいキーの優先、`restablecer`、アトミックな書き込みと遅延保存、初期
  プロジェクトの方針 `ProyectoInicial::resolver`、空の色（保存したとおりに保たれ —明るい空も含む—、
  `[0, 1]` の外の成分だけを範囲内に収める）、接頭辞の比較 `rutaBajo`（Windows では `/` と `\` を
  同じとみなし大文字小文字を区別しない。Linux では区別する）、データのルートの選択
  （`ProjectPathsDetalle::elegirRaizDeDatos`：書き込めるなら実行ファイルの隣、そうでなければ
  ユーザーのデータフォルダーで、実行ファイルの隣にあったものを移行）。
- `eventbus-tests`（17）：GUI の型付き経路の購読／公開／購読解除。
- `menu-tests`（91）：メニューの純粋なロジック（翻訳、変更の observer —同じ外観を適用し直しても
  通知しない—、リセット）と `Localizacion`（番号付きの言語、位置 `numeroIdioma * N + texto`、
  言語 0 への代替、古い言語名の移行）。
- `assetmanager-tests`（95）：メッシュの Flyweight キャッシュ（`AssetPath` のパス。正規化しても
  UNC と `\\?` の接頭辞を保つ）と、`computeBounds`、`computeNormals` —法線のあるサブメッシュと
  ないサブメッシュが混ざったアセットのための `soloFaltantes` モードを含む—、`computeTangents` に
  よる `Mesh` のジオメトリー。人工のローダーを使う共有レジストリー。
- `texturemanager-tests`（15）：CPU 上の画像の Flyweight キャッシュ（グラフィックスタックには
  入りません）。
- `estructuras-tests`（91）：`ListaDE`、`ArbolEnlazado`、`PriorityListaDE`、
  `MinHeap`/`MaxHeap`、`ListMergeSort`、`ArbolBinarioEnlazado`。さらに `Throwable` の契約
  （例外を `std::exception` として捕まえた側にメッセージがそのまま届く）。
- `rendering-tests`（199）：現代的なパイプラインの線のジオメトリー（`LineBuilder`）：各線分を
  シェーダーが太らせる quad に展開、端点ごとの色（グリッドのフェード）、ポリライン、範囲外の
  インデックスを持つ辺、12 辺の箱。さらに軸ガイド（`GuiaEje`）：ワールドでの原点と方向、
  オブジェクトとともに回転するローカルの方向、スケールに対する正規化、軸ごとの色、同じ色の
  グリッドから軸を浮かせつつ規則（X 赤、Y 緑、Z 青）と不透明度を失わない実効色、カメラまでの
  3D 距離による地平線までの直線の切り取り、頂点ごとのフェード、防御的な拒否（不正な軸、NaN/Inf、
  退化した軸、退化した地平線、地平線の外の直線）。さらに床のフェード（`Difuminado`）：選んだ半径
  から一定の比率で求めた開始位置、範囲に収めた半径（有限、巨大、負、ゼロ）、半径に依存しない
  カーブの形。さらにグラデーションの空の実効色（`Cielo`）：白黒とテーマを解決した両端。そして
  スカイボックスのキューブマップの同一性（`CacheCubemap`）：GPU に再アップロードする頻度を決める
  キーは、パスかその更新日時が変わったときだけ変わります。さらに、シェーディング |
  ワイヤーフレームとグリッド | ギズモに応じてシーンビューが描く補助表示
  （`OpcionesVistaEscena`）と、ゲーム中は何も描かないことも確認します。CPU のみで、OpenGL なし。
- `scripts-tests`（173）：`SerializeField` のリフレクション（スカラー、配列、入れ子のグループ、
  `REFLECT_COMPONENTE` によるコンポーネントへの参照と、持ち主のオブジェクト名による解決）と、その
  バイナリーの往復。`BackendCpp` がスクリプトをコンパイルするフラグの契約（CRT、`/EHsc`、
  コンパイラーの系統、シェルもリダイレクトも使わずに組み立てた ARGV）。スクリプトのヘッダーの
  フォルダーの解決（`RutaCabecerasScript`：チェックアウトの絶対パス、またはインストールした
  アプリで実行ファイルのフォルダーを基準に解決する相対名 `include`）。ユーザーのマシンの MSVC
  ツールセットの検出（`vcvars64EnRaices`。偽のツリーでテストできるようルートは引数：Build Tools の
  ある 2 階層、優先順で最初のルート）と、呼ぶコンパイラーの決定（`elegirCompilador`：環境による
  上書き、ディスクに存在する場合だけ埋め込み値、ツールセットがあれば PATH の `cl`、なければ
  `g++`）。vcvars の環境の収集（`cmd` の生のレシピ、UTF-16 のパーサー、multi-sz ブロック）。
  ツールチェーンの確認の契約（ランナーが開くヌルデバイス `NUL`/`/dev/null`、`std::system` なし）。
  同じ JDK のルートの `libjvm` と `javac` の組み合わせ（`ResolucionJdk`：環境による上書き、POSIX と
  Windows のレイアウトでのライブラリーのパスからのルートの推定、プロセスに渡すコンパイラーが実行
  可能であること、CMake が埋め込んだライブラリー —ルートではなくファイルのパス— は、そのファイルが
  マシンに存在する場合に最後の手段としてだけ使うこと）と、インストーラーの JDK の要件
  （`jvm.dll` **と** `javac.exe` を要求）との一致。
- `scripts-runtime-tests`：`BackendCpp` で本物の `.cpp` をコンパイルし、`dlopen`/`LoadLibrary` で
  読み込んでサイクル + ホットリロードを実行します。**同じ** ソースを使う 2 つ目のコンポーネントが、
  もう一度リンクする代わりに最新の成果物を再利用すること、エンジンのヘッダーがなければ
  バックエンドが独自のメッセージで警告することを確認します（SKIP 77 はビルドのコンパイラーの確認が
  失敗したときだけ。MSVC では `BackendCpp` がツールセットの環境を `vcvars64.bat` から得ます）。
- `scripts-java-tests`：Java（JNI）バックエンドのエンドツーエンドのテスト。`FUNSHI_JAVA=ON` のときだけ。
- `model-serialization-tests`（16）：`Model` コンポーネントのバイナリーシリアライズ（長さの
  接頭辞付きのパス。長いパスを持つシーンを読み込んだときのコアダンプの回帰）。
- `audio-tests`（25）：`NullAudioBackend` を使う `AudioEngine`（コマンドキューの契約：パスによる
  再生、ハンドル、キューへの追加、停止、音量）と、偽のバックエンドを使う音楽のキュー（パスによる
  トラックの一覧、その再生、バス、無音、停止、シーンの tick）。
- `interface-component-tests`（16）：`InterfaceComponent` のバイナリーシリアライズ（`.html` の
  パス + 配置）：新しい形式の往復と、オブジェクトの残りの位置をずらす余分なバイトを読まずに
  古い形式（名前のみ）を読むこと。
- `interfaz-ui-tests`（113）：ネイティブのゲーム UI（CPU のみ。エンジンなしのビルドでも動きます）：
  9 つのアンカーとオフセットによるウィジェットの配置、画面サイズが変わったときのレイアウトの
  再計算、識別子による検索、テキストと表示の変更、ウィジェット上のマウスの当たり判定と押下の
  エッジ（クリックは起きたフレームだけで記録）、重なり（上のウィジェットがマウスを受け取る）、
  非表示のウィジェット（描かれず、マウスも受け取らない）。マウスでの編集（ビューへの画面の収め方、移動、反対側を固定した各辺からのサイズ変更、矩形を動かさないピボットの移動）も。
- `canvas-tests`（99）：ヒエラルキーから組み立てる Canvas。別の Canvas の下にない有効な Canvas だけを集めること、描画順、矩形と別解像度へのスケーリング、画像とテキストを持つボタン、パネルと画像はマウスを遮りテキストは遮らないこと、要素は Canvas の中にしか追加できないこと。解決済みの要素と親の矩形、オブジェクトのいちばん外側の Canvas、スクリーンモードの Canvas の中にあるかどうかも。カメラモードとワールドモードの平面、レイの交差、ヒットの順序、`CubeCollider` による遮蔽も。
- `atlas-tests`（26）：`AtlasFuente` の SDF アトラス。ASCII・Latin-1・€ のグリフ、`?` への置き換え、テキストの幅、UTF-8 の解読、改行、平面上のパネルとテキストのジオメトリ。
- `barra-progreso-tests`（8）：`BarraProgresoTexto`（ステータスウィンドウのバーの形式。
  `hecha > total` と `total == 0` のときも範囲内に収める）。
- `webui-runtime-tests`（57）：null バックエンド上の `WebUIRuntime`、`VistasWebUI`、
  `EstadoInterfaces`：名前が不明なら null に切り替えるバックエンドの選択、Web エンジンなしのビューの
  ライフサイクル（`cargar`→`actualizar`→`render`→`descargar`）、シーンのビューのマネージャー
  （登録、`.html` のパスが変わったときや `mtime` でディスク上のファイルが変わったときの
  再読み込み、サイズ変更、アクティブでなくなったものの破棄）、JSON Pointer のパスによる UI ごとの
  状態、ビューのサイクルでの保留中／忘れた状態のやり取り。
- `shaders-tests`（35）：組み込みの GLSL の `#include` プリプロセッサー（include はその場所に
  挿入。入れ子、存在しない include、循環、入れ子の上限はきれいなエラーに）とシェーダーの
  マネージャー（名前ごとに 1 つのプログラムを 1 回だけコンパイルし、求める側で共有）。
- `sombras-tests`（91）：ライトの行列（ライトからのビューと平行投影。方向のないライト、不正な半径や
  範囲などの退化したケースを含む）、テクセルのグリッドに合わせたディレクショナル、透視投影の
  スポット、OpenGL の規則による 6 面のキューブマップ、設定を持つ `Sombras` コンポーネント、影を
  落とすものの選択（マップの上限と選ぶ順序）。
- `musica-tests`（84）：偽のバックエンドを使う音楽プレーヤー：順序付きのトラック一覧（パスによる）、
  再生、クロスフェード（出ていくトラックが下がる間に入ってくるトラックが上がる）、現在のトラックが
  終わったときやフェードの分しか残っていないときの次のトラックへの自動の切り替え、一覧の終わり
  （繰り返しあり・なし）、フェードあり・なしの停止、バスの音量。
- `iluminacion-tests`（17）：シーンのライトの収集（走査する順序、各オブジェクトの `Transform` から
  得るデータ、スロットの上限）と、ライトの一覧と持ち主の一覧の対応：影のパスはライトの
  インデックスで各マップがどのライトのものかを知るので、2 つの一覧がずれてはいけません。
- `tema-tests`（39）：`TemaEditor`（`Apariencia` プロファイルの適用）：アクセントは ImGui の
  すべての役割に届き、白黒モードはパレットを単色にします。UI の倍率は適用し直しても累積せず、
  範囲内に収まります。
- `widgets-tests`（30）：インスペクターのコントロール（`GUI/Widgets`）：ボックスはヘッダーを最後の項目として残し、初期状態を守り、内容の右端を狭め、描画リストを分割したままにしません。ラベルは幅の 38% を占め、ベクトルは右端で揃って終わります。
- `rotacion-euler-tests`（30）：`Transform` の回転（角度 + 軸）とオイラー角（度）の相互変換を、エンジンが組み立てる行列と比べて確認します。
- `idiomas-tests`（25）：`Textos.inc` の 6 つの言語が順番どおりで自分の名前を持つこと、未翻訳の
  テキストがないこと、言語 0 と同じ `%` を持つこと、各テキストの各文字のグリフが Noto Sans /
  Noto Sans JP にあること。
- `comandos-tests`（77）：エディターの元に戻す／やり直し（7 つのコマンド、複数段のやり直しの連鎖、
  50 件の上限、適用したコマンドの説明）。
- `manifiesto-assets-tests`（37）：マニフェスト `SceneAssets.json`（メッシュ、テクスチャ、
  スクリプト、キューブマップの 6 面の JSON の往復、壊れたマニフェストへの耐性、`.db` に対する
  優先）。
- `mods-tests`（243）：`.fmod` の Mod システム：`ManifiestoMod.json` の解析と検証（必須
  フィールド、`esquemaVersion`、`作者.名前` 形式の `id`、ネイティブの `tipo`）、semver と範囲
  （`versionMotor`、`versionMin`）、ZIP からのマニフェストの読み込みと、`../`／絶対パスを拒否する
  展開（zip-slip 対策）、`Mods/` での検出（トポロジカル順、循環の検出、重複した `id` の拒否、
  依存／競合／エンジンのバージョンの確認、エンジンかプロジェクトかの範囲、`RegistroDiagnosticos`
  への報告）。テスト用の `.fmod` は miniz の書き込み機能で作ります。ネイティブの読み込みは本物の
  バイナリーで試します。ターゲット `mods-test-plugin-a/b`（`funshi_mod_api` をエクスポートする
  共有ライブラリー）と `mods-test-plugin-sin-simbolo` を `.fmod` にパッケージして実際に読み込み、
  キャッシュへの展開、初期化、逆順のアンロード、拒否（エントリーポイントなし、パッケージに
  バイナリーなし、エクスポートされたシンボルなし）をカバーします。パネルのレジストリーと
  サービスのテーブルは別にカバーします：パネルの登録（Mod とパネルごとに一意のウィンドウキー）、
  実行中の Mod への帰属、ウィンドウごとの開閉状態、Mod のアンロード時のパネルの削除、固定
  オフセットの `version`、シーンのデータの問い合わせの注入されたソースへの振り分け。
- `orquestador-estado-tests`：デバッグ／ゲームの遷移、一時停止、消費される Reset の要求、状態ごとの
  終了／Escape、エディターのキーと ImGui に対するショートカット。
- `escena-serializacion-tests`（358）：シーンの完全な往復（保存 → 再読み込み → 名前、id、階層を
  保つ）、シーンのインデックスの防御（壊れた行は警告して飛ばす、id 0 の子の自己修復）、存在しない
  `Binario` ファイルを破壊的な `std::remove()` なしで警告付きで開くこと、移動／名前の変更時の参照の
  書き換え（移動した接頭辞の下のスクリプト、メッシュ、テクスチャ。他はそのまま）、読み込み時の
  壊れた参照の修復（ルートの下で名前の一致が 1 つ → 修復。複数またはゼロ → 推測せず警告）、
  オブジェクトのワールド行列による `Model` コンポーネントの解決、シーンのバスでの構造の
  イベント（`ComponentStructureChanged`）とプロパティのイベントの分離：フィールドを編集しても
  インスペクターのパネルは作り直さず、コンポーネントを追加しても足りないものだけを作ります。親の
  変更もカバーします：ローカルを `inverse(親) × ワールド` で書き直してワールドの姿勢を保ち
  （子孫は跳ばない）、オブジェクトの物理ボディを更新し、ディスク上のローカルを一貫させます。
  スクリプトのサービスのテーブルも確認します：音楽はパスで再生され（オーディオエンジンの接続
  あり・なし）、バスの音量と検出が適用されます。
- `diagnostic-registry-tests`（32）：`RegistroDiagnosticos`：診断イベントの登録（レベル、
  モジュール、UTC のタイムスタンプ）、保持期間と範囲を限った読み取りを持つ JSONL の履歴、キー
  による重複排除、`RuntimeException` のダンプ、プロジェクトごとのログ（ファイルを切り替えると
  そのログだけを読み直す）。
- `catalogo-componentes-tests`（52）：コンポーネントごとに次元（2D/3D）、要件、作成関数、パネルを
  宣言する唯一の表：名前の重複がない完全な記述子、カタログから作成する `ComponentFactory`
  （MSVC の接頭辞と後方互換の別名を許容）、未知の型や満たされない要件で nullptr を返すこと、次元に
  よるフィルターとサブメニュー。
- `tilemap-tests`（57）：Tiled 風の JSON のタイルセット（解析、グリッドのジオメトリー、タイルごとの
  固体フラグ）、レイヤーとセルごとの塗り、メッシュのベイク（タイルマップごとに 1 つのメッシュ、
  タイルごとに 1 つの quad）、バイナリーの往復、`TilemapCollider` の複合 shape。
- `interfaces-juego-tests`（9）：ゲーム UI（HUD）の収集：シーンのオブジェクトの一覧に対する
  `InterfacesJuego::recolectarDeEscena`（null や空の一覧では結果なし、`InterfaceComponent` の
  ないオブジェクトは何も加えない、複数の UI があるシーンでは z 順に並べて **すべて** 返す、パスの
  ない UI や非アクティブな UI は走査を止めずに飛ばす）。
- `prefab-tests`（103）：プレハブのシステム：名前、タグ、階層、コンポーネント、`Transform` を保つ
  保存 → インスタンス化の往復、さらに `PrefabLibrary` のキャッシュ、壊れたファイルの検証、
  読み取り専用の走査としての更新（`Prefabs/` フォルダーがなければ何も作らない）。安定した保存域を
  持つスクリプト API `listarPrefabs`（次の呼び出しまで有効）。
- `particulas-perfil-tests`（38）：エフェクトプロファイルの書き込み（`EscritorPerfil`）と
  エミッターまでの完全なサイクル：ファイル↔メモリーのフィールドごとの往復、読み込みが課すのと同じ
  不変条件による拒否、`setRutaPerfil`（インスペクターのドラッグ＆ドロップの経路）による読み込み、
  バイナリーシリアライズでのプロファイルのパスの保持。
- `terminal-emulator-tests`（24）：`TerminalEmulator` の VT のグリッド：CR/LF、カーソルの位置指定と
  問い合わせ（`H`/`DSR`）、SGR シーケンス（色、太字、背景）、消去。折り返し待ちのカーソルでの
  CSI 1K、既定のサイズに変えたばかりのグリッド、サイズ変更を伴う代替画面（復元したカーソルを
  範囲内に収める）。
- `terminal-session-tests`（14）：疑似端末の実際の入出力（POSIX では `forkpty`、Windows では
  ConPTY）：決定的な拒否、起動、PTY を通したコマンドのエコーとその出力、`detener()` が固まらず、
  終了中に出た出力も失わないこと（ConPTY が使えなければ SKIP 77）。

`BUILD_ENGINE=ON` のときだけ存在する **25 個** のターゲットは、`funshi_engine` をリンクするもの
（`comandos-tests`、`escena-serializacion-tests`、`serializacion-tests`、
`catalogo-componentes-tests`、`tilemap-tests`、`interfaces-juego-tests`、`prefab-tests`、
`iluminacion-tests`、`exportacion-tests`、`iconos-componentes-tests`、`malla-regiones-tests`、
`materiales-regiones-tests`、`preview-material-tests`、`primitivas3d-tests`、
`emisor-particulas-tests`、`inspeccion-escena-tests`、`canvas-tests`）、glm が必要なもの
（`interface-component-tests`、`webui-runtime-tests`、`shaders-tests`、`sombras-tests`）、ImGui の
ソースをコンパイルするもの（`tema-tests`）、診断のコアだけを使うもの（`manifiesto-assets-tests`
と `orquestador-estado-tests`）、そして Java バックエンド（`scripts-java-tests`）です。残りは
ソースを直接コンパイルし（`barra-progreso-tests` を含む）、`BUILD_ENGINE=OFF` でも動きます。
エンジンありでは 47 個のスイートが実行され（49 個を登録、2 個は無効）、エンジンなしでは 23 個
（24 個を登録、1 個は無効）です。

オプション `BUILD_ENGINE=OFF` はテストだけをビルドします（CI やグラフィックのライブラリーがない
プラットフォームで便利です）。`ENABLE_ASAN`（Debug では既定で ON）は GCC/Clang で ASan+UBSan を
有効にします。

---

## 7. 主なデータの流れ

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

## 8. 適用しているパターンと現在の限界

| パターン | 現在の適用 | アーキテクチャ上の効果 |
|---|---|---|
| RAII／明示的な所有 | `GameScene`、`SceneRegistry`、`GUIManager`、`FileManager` の `unique_ptr`。Bullet のコライダーとボディは `Collider`/`RigidBody` が管理 | 持ち主が明確で、解放が自動。 |
| Composite | `ArbolEnlazado` 内の `GameObject` の n 分木 | 親子の階層と入れ子の変換を表します。 |
| Registry / Repository | `SceneRegistry` | 検索、所有、シーンの操作を一手に引き受けます。 |
| Controller | `EditorController` | GUI は変更を直接調整しません。物理はここで登録します。 |
| Factory | `ComponentFactory`、`GameObjectFactory` | GUI とシリアライズでの具体的な `new` を減らします。 |
| Facade | `PhysicsEngine`（PIMPL）と `FileManager` | Bullet とファイルシステムをドメインの操作の裏に隠します。 |
| Adapter | `BulletPhysicsAdapter` | `PhysicsEngine` を変えずに物理バックエンドを差し替えられます。 |
| Strategy | `IPhysicsBackend` | コンストラクターで注入するバックエンドの契約（nullptr ならワールドなしでファサードを組めます）。 |
| MVP | `MenusGUI` パッケージ（`MenuModel`/`MenuView`/`StartMenuPresenter`） | ImGui/GLFW から独立した、テスト可能なメニューのロジック。 |
| Observer | `EventBus`（トークン方式） | サブシステム間のシーンと選択の通知を切り離します。 |
| State | `ApplicationStateMachine` | アプリケーションの主なモードを明示します。 |
| Flyweight / Cache | `AssetManager`（メッシュ）と `TextureManager`（画像） | パス（`AssetPath`）で共有する CPU 上のリソース。ローダーを注入でき、参照カウントで解放します。 |
| Service（注入） | `GestorShaders`（プログラムの持ち主）と `TextureManager` | レンダラーはリソースを自分で探すのではなく setter で受け取ります。名前ごとに 1 つのプログラムを 1 回だけコンパイルして共有し、描画バックエンドはグローバルで探すのではなく注入します。 |

描画バックエンド（`IRenderBackend`）は、`main` からシーンへの経路で **注入** されます。`main` が
`GameScene` に渡し、それが `SceneRenderer` に渡し、そこからレンダラーと GPU のリソース
（`MeshGPU`、`TextureGL`、`LineBatch`、`RenderTarget`。作成時に受け取ります）に渡ります。
こうしてそれらのリソースはグローバルに依存せず、偽のバックエンドでテストできます。グローバルな
`activeBackend()` が残っているのは、まだ移行していない箇所（ウィンドウ、起動、GUI のアイコン、Web
バックエンド、コライダーのワイヤーフレームの描画）だけです。

まだ実装していないもの：
- 拡張可能なインスペクターのための `Visitor`（現在、インスペクターのパネルはコンポーネントの型
  ごとに `dynamic_cast` で作り、それ以外は宣言的なカタログ `CatalogoComponentes` がカバーします）。

### 8.1 データのルートの決め方

ユーザーのデータ（プロジェクト、シーン、設定、`imgui.ini`）はすべて 1 つのルート
`FunshiEngine-DATA` の下にあり、パスの階層全体は `ProjectPaths::directorioBase()` から来ます。
この関数はルートを計算するのではなく **判断して決めます**：

1. 従来の場所 `<directorioEjecutable>/FunshiEngine-DATA` から始めます。
2. そこに **書き込める** かを確認します。ディレクトリーが存在して読めるだけでは足りないので、
   試験用のファイルを開いて閉じます。`C:\Program Files` ではフォルダーは読めても、プロセスは中に
   何も作れないからです（インストーラーが `Program Files` の ACL で作り、実行ファイルには昇格の
   マニフェストがありません）。
3. 書き込めなければ、ユーザーのデータフォルダーに切り替えます：Windows では
   `%APPDATA%\FunshiEngineGL`、Linux と macOS では `$XDG_DATA_HOME/FunshiEngineGL` または
   `~/.local/share/FunshiEngineGL`。Windows のインストーラーはユーザー単位
   （`PrivilegesRequired=lowest`）なので、通常のインストールでは 2 が満たされ、フォルダーは
   `%LOCALAPPDATA%\Programs\FunshiEngineGL` になります。手順 3 は、`Program Files` にコピー
   した場合、読み取り専用のフォルダー、管理者として起動したエンジンのための安全網です。
4. 使えるユーザーのフォルダーもなければ、従来のパスを保ちます。有効なパスのないエンジンより、
   目に見える形で失敗する既知のパスのほうがましです。

判断はプロセスごとにキャッシュされ（呼び出しごとではなく起動時の判断です）、
`ProjectPaths::datosEnRutaDeUsuario()`、`directorioBaseOriginal()`、
`migrarDatosDesdeRutaOriginal()` で公開します。最後のものは、従来のパスに残っていたものを、移動先が
空の場合に限り 1 回だけコピーします。

これが重要な理由：この手順がないと書き込みは **黙って** 失敗し（`crearArchivo` などの戻り値を
誰も確認していませんでした）、エンジンは読み込みはできても何も保存できませんでした。読んだものと
書いたつもりのものの食い違いがスクリプトの `SerializeField` のツリーをずらし、インスペクターを
開くと `std::bad_variant_access` になっていました。

シーン内のアセットのパスはプロジェクトのアセットのルートからの **相対パス** で保存し
（`EditorConfig::relativizarRuta`）、読み込み時に絶対パスにするので、ルートを移動しても既存の
シーンは無効になりません。

---

## 9. アーキテクチャについての所見

- `SceneRegistry` は `std::vector<unique_ptr<GameObject>>` で唯一の所有を確立します。GUI、選択、
  物理、線形のビューは所有しない生の参照だけを持ちます。
- `PhysicsEngine` はバックエンドを注入する PIMPL のファサード（`IPhysicsBackend`）です。ヘッダーは
  Bullet を公開せず、ファサードはワールドなしでも存在できます（テストやシミュレーションなしの
  エディターに便利）。契約には既定の振る舞いがなく、バックエンドが渡す接触と扱う全体の重力を
  宣言するので、不完全なものはコンパイルできません。
- `GameScene` は今も幅広い調整役で、フレームのサイクル、GUI、物理、ギズモ、シミュレーションの
  状態が混ざっています。描画はすでに `SceneRenderer`（プレビューも描きます）に切り出しており、
  `PhysicsSystem` と `ScriptSystem` を切り出せば残りも軽くなるでしょう。
- `ApplicationStateMachine` は状態を明示し、遷移はどのモードかを判断する
  `OrquestadorEstadoGUI` を通ります（`main.cpp` はその判断をシーンに反映するだけです）。旧来の
  UI のフラグ（`menuActivo`）は `GameScene` にあります。
- `EventBus` は生の `GameObject*` を運びます。受け取る側は `ObjectDeleted` を受け取った後にその
  ポインターを保持してはいけません。`EditorController::deleteGameObject` はオブジェクトを破棄する
  **前に** イベントを公開するので、監視側は間に合うように参照を無効にできます（過去の
  use-after-free の修正）。
- ギズモの操作はユーザーがドラッグしている間 `stepSimulation` を止め、物理はデバッグかゲームの
  ときだけ動きます。コライダー↔rigidbody↔オブジェクトの同期は持ち主の合成したグローバル行列を
  使うので、コライダーを動かしてもボディがずれません。
- ユーザーのパス（`<directorioEjecutable>/FunshiEngine-DATA`）は、設定とレイアウトについては
  `EditorConfig` に、プロジェクトのパスは `ProjectPaths`（唯一の信頼できる情報源：
  `directorioSrc`、`directorioScripts` など）に集めています。`PathUtils.h` は区切り文字
  （`PATH_SEP`）とパスの比較の唯一のルール（`rutaBajo`/`esSeparadorPath`）を共有します。
  Windows では `/` と `\` を同じとみなすので、ブラウザーが `\` 付きのパスを渡し `ProjectPaths` が
  `/` でパスを作っても、シーンの参照を書き換えられます。
- バイナリーシリアライズのバージョン管理は **部分的** です。いくつかのコンポーネントはマジックと
  バージョンを持ち（`RigidBody` v1/v2/v3、`InterfaceComponent`、`Animador2D`、`Tilemap`、
  `Prefab`）、シーンはインデックスを厳格に検証しますが、コンポーネントの型ごとの全体的な
  バージョン管理やサイズの正式な検証はありません。バージョンのないコンポーネントの属性の構造を
  変えると、保存済みのシーンは今も無効になります。
- `SettingsObjectInterface` と一部のコンポーネントは、まだ具体的な詳細をインクルードして組み立てて
  います。次の切り離しの段階は、`EditorController` とコンポーネントの記述子の利用を完成させる
  ことです。
- レンダラーのパイプラインは 1 本です：メッシュには `MeshRenderer`（VBO/VAO + シェーダー）、
  グリッド、マーカー、コライダーのギズモには線のバッチ（GPU + ピクセル単位の太さのシェーダー）。
  即時モードも固定機能の状態もなく、ライティングは uniform として、変換は行列の uniform として
  渡すので、コンテキストは厳格な OpenGL 3.3 core です。
- core プロファイルは好みではなく **必須の要件** です。`Ventana::initVentana` は
  `GLFW_OPENGL_CORE_PROFILE` + バージョン 3.3 + `GLFW_OPENGL_FORWARD_COMPAT` で要求し、
  `glfwCreateWindow` が失敗した場合（3.3 core のないドライバー）や `GLFuncs::init()` に関数が
  足りない場合は、最初の描画で失敗するまで進む（説明のない黒い画面に見えます）のではなく、
  コンソールにメッセージを出して起動を中止します。実際の要件は、シェーダーが課す GLSL 330
  （`layout in/out`）です。

---

## 10. アプリケーションのレイヤー

```text
Aplicación:      main.cpp, MiAPP, ApplicationStateMachine, GUIManager, EditorConfig
Dominio:         GameScene, SceneRegistry, EditorController, GameObject, Component,
                 EventBus, FileManager, LightSystem
Infraestructura: BulletPhysicsAdapter, OpenGL/GLFW (Ventana), Assimp (Modelos3D),
                 Binario/SceneSerializer, Script (dlopen/LoadLibrary), FileSystemWatcher
Dependencias:    ImGui, ImGuizmo, nlohmann/json, GLM (integradas o vendoriadas)
```

主な関係：

```text
GUI → EditorController → SceneRegistry
                       └─ PhysicsEngine → IPhysicsBackend → BulletPhysicsAdapter → Bullet
                       └─ EventBus → suscriptores (SceneSelectedInterface, etc.)
Vistas del explorador → FileManager → GestorDeArchivos / FileSystemWatcher
SceneSerializer → SceneRegistry / EditorController
GameScene → coordina todos los subsistemas del frame
```

---

## 11. テストと CI

- `tests/FileManagerTests.cpp`：ファイルツリーの構築と再解決、ドメインの操作（ファイルとフォルダーの
  作成、名前の変更、コピー、削除、検索）、`FileSystemWatcher`（外部の変更の検出：Linux では
  inotify、それ以外ではコンストラクターで初期値を持ち、テスト用に間隔を注入できる mtime の
  ポーリング）。
- `tests/EditorConfigTests.cpp`：JSON の往復（全体、プロジェクトごと、旧来の `menu/*`）、
  ファイルがない／壊れている／不完全なときの耐性、アトミックな書き込み（一時ファイルを残さない）、
  遅延保存（`kIntervaloEscritura` による `solicitarGuardadoGeneral`/`volcarGuardadoGeneral`）。
- `tests/AssetManagerTests.cpp` と `tests/TextureManagerTests.cpp`：人工のローダーを使う
  Flyweight のキャッシュ。正規化したパス、共有、リソースのライフサイクルを検証します。
- `tests/EstructurasTests.cpp`：独自の構造のテストスイート。`ListaDE::addFirst` の回帰、
  `remove` でのノードの解放、`ArbolEnlazado` での削除（葉、内部ノード、ルート）、
  `PriorityListaDE`、`MinHeap`/`MaxHeap` からの順序どおりの取り出し、`ListMergeSort` の安定性、
  二分木（addLeft/addRight、childsOf、RID の先行順、葉と内部ノードの削除）をカバーします。
- `tests/ModelSerializationTests.cpp`：`Model` コンポーネントのバイナリーシリアライズ（長さの
  接頭辞付きのパス）。シーンを読み込むときのコアダンプの回帰をカバーします。読み取りバッファーより
  長いパスでもストリームがずれないこと、さらに短い／長い／空のパスの往復と切り詰められた
  ファイルを確認します。
- `tests/SceneSerializationTests.cpp`：シーンの完全な往復（保存 → 再読み込み → 名前、id、階層を
  保つ）、新しいオブジェクトの既定の名前（ツリー内で重複できない `GameObjectFactory` +
  `NombreUnico.h`）、空のツリーでの保存（黙って切り詰めるのではなく、**ログに警告を出した** 空の
  ファイル）、`Binario` でのオープン失敗の報告（事前の破壊的な `std::remove` なし、戻り値は
  `bool` で、`saveEntity`/`loadEntity` に伝わる）。UI の間に削除したカメラへのポインターが、
  ギズモで使われる前に無効になることも確認します。これは欠けていたスイートです。それまでは
  `Model` コンポーネントを単独でカバーする `ModelSerializationTests` しかありませんでした。
- `tests/TemaEditorTests.cpp`：`Apariencia` プロファイルの ImGui のスタイルへの適用
  （`TemaEditor::aplicarEstilo`。ImGui のコンテキストのみで、グラフィックスタックなし）。
  「アクセントカラーが UI 全体に届かない」という回帰をカバーします。青以外のアクセントで、
  パレットの **どの** 役割も Dear ImGui の標準の青を保たないこと（`FrameBg` —入力欄と
  スライダーの溝—、`Tab`/`TabDimmed`、`Border`/`Separator`、`TableHeaderBg`、`TextLink`、
  `DragDropTarget`）、既定のアクセントが従来の見た目と透明度を保つこと、半透明のアクセントが
  前面の役割を暗くしないこと（プロファイルのアルファはテーマに関与しない）、同じプロファイルを
  2 回適用しても結果が変わらないこと、白黒モードでパレットが単色になることを確認します。
  `EscalaInterfaz` もカバーします：倍率 2 ではスタイルを 2 回適用しても余白は 1 回だけ 2 倍になり、
  自動の設定はモニターに従い、値は [0.5, 4] に収められ、各変更は 1 回だけ通知されます。
- `tests/WidgetsTests.cpp`：インスペクターの共通コントロール（`GUI/Widgets`）を ImGui のコンテキストだけで検証します。フレームを丸ごと描画し、`comenzarCaja` の後の最後の項目がヘッダーであること（コンテキストメニューとドラッグはここに付きます）、ボックスがオプションに応じて開いた状態・閉じた状態・強制的に開いた状態で始まること、内容が右端の手前で終わり（入れ子のボックスでも）、閉じると元のウィンドウの端に戻ること、描画リストが分割されたまま残らないこと、値の列が幅の 38% から始まること、ベクトルの 2 行が右端で揃うこと、X/Y/Z の軸が異なる色で、白黒モードでは灰色になることを確認します。また、セグメント化されたグループ（`anchoGrupo` が描画幅と一致し、クリックしなければ変わらないこと）、スクロールバーを出さずに下端まで伸びる `hastaAbajo` のボックス、パネルのロジック（大文字小文字を区別しない検索、オブジェクトのアイコン、コンテンツのパンくず、コンソールのまとめ表示）も確認します。
- `tests/RotacionEulerTests.cpp`：`RotacionEuler`（角度 + 軸 ↔ インスペクターのオイラー角）。回転なしは (0, 0, 0)、主軸は期待どおりの角度になり、いくつかのオイラー角で往復すると正規化された軸、最短の角度、エンジンが `glm::rotate` で組み立てるのと同じ行列が得られることを確認します。
- `tests/IdiomasTests.cpp`：エディターの言語。6 つのブロックが順番どおりにあること（`es`、`en`、
  `pt`、`ru`、`de`、`ja`）、空のテキストを残すものがないこと、各翻訳がスペイン語と同じ printf の
  指定子を持つこと（余分な `%s` は `Localizacion::formato` を壊します）、`Fuentes/` のフォントに
  各文字のグリフがあることを確認します。グリフの問い合わせが常に true にならないよう、対照
  （タイ文字）も使います。
- `tests/ComandosTests.cpp`：エディターの 8 つのコマンド（`CrearObjetoComando`、
  `BorrarObjetoComando`、`ReparentarComando`、`TransformComando`、
  `AgregarComponenteComando`、`QuitarComponenteComando`、`LimpiarEscenaComando`、
  `DuplicarObjetoComando`）の元に戻す／やり直し、複数段のやり直しの連鎖、履歴の上限、履歴が
  ステータスバーで知らせるために返す説明、削除／複製／追加／削除時の物理ボディの登録。
- `tests/IconosComponentesTests.cpp`：コンポーネントのカタログは各型のアイコンの唯一の情報源です。
  スイートは、すべてのコンポーネントがアイコンを宣言していること、画像がディスク上にあること、
  ルールが型名、別名（"Camera"）、MSVC が付ける接頭辞（"class Transform"）で解決すること、
  未知の型ではアイコンを返さないことを確認します。
- `tests/MallaRegionesTests.cpp`：複数のマテリアルを持つファイル（`usemtl` が 2 つある `.obj`）は
  マテリアルごとに 1 つの領域、つまりマテリアル名付きの連続したインデックスの範囲を作ります。
  スイートは `.obj` とその `.mtl` を一時フォルダーに書き、本物のインポーターで読み込んで、領域が
  順番どおりに、隙間なく、すべてのインデックスを覆って出てくることを確認します。
- `tests/MaterialesRegionesTests.cpp`：`Materiales` コンポーネント（メッシュの部分ごとに
  マテリアル付きの領域を 1 つ）と、各領域にどのマテリアルを描くか —領域のもの、オブジェクトの
  唯一のマテリアル、またはなし— を決めるリゾルバー。スイートは領域の追加と削除、モデルが宣言する
  領域との同期、バイナリーの往復（各領域のマテリアルを含む）、リゾルバーの 3 つの答えを確認
  します。

- `tests/ExportacionTests.cpp`：エクスポートのダイアログ、その状態（`EstadoExportacion`）、
  エクスポートしたゲームの依存関係。スイートは、エクスポートできないとき（プロジェクトがない、
  またはそのフォルダーが存在しない）に前提条件が理由を示すこと、エクスポートの終了時に結果
  （成功またはエラー）が失われずに保たれること、メニューバーがアクティブなプロジェクトを
  ダイアログに渡すこと、PE のインポートの読み取りがバイナリーの求める DLL を見つけること（わざと
  作った PE で）、依存関係の閉包が 2 段目の DLL に届くこと、エクスポートの記録が、2 回目の
  エクスポートでは再利用しない専用のファイルに作られることを確認します。
- `tests/Primitivas3DTests.cpp`：マテリアルの見本の球は純粋なジオメトリー（OpenGL なし）です。
  スイートは、頂点が球上にあること、法線が単位長であること、UV が [0,1] にあること、インデックスが
  有効な頂点を指すこと、退化した三角形がないこと（頂点が重複すると見えない部分が残ります）を
  確認します。
- `tests/PreviewMaterialTests.cpp`：マテリアルのプレビュー（パネルの見本の球）。スイートは偽の
  バックエンド（GPU なし）で試します。編集するマテリアルごとに専用のビューがあり、ビューは自分の
  サイズの render target に自分のビューポートで描かれてからウィンドウのフレームバッファーに戻り、
  編集したマテリアルがシェーダーに届き（拡散色がアップロードされる）、無効にすると描き直しの
  ために汚れた状態になります。
- `tests/InterfazUITests.cpp`：ネイティブのゲーム UI（モジュールは CPU のみなので、スイートは
  エンジンなしのビルドでも動きます）。9 つのアンカーとオフセットによるウィジェットの配置、画面
  サイズが変わったときのレイアウトの再計算、識別子による検索、テキストと表示の変更、ウィジェット上の
  マウスの当たり判定と押下のエッジ、重なり（上のウィジェットがマウスを受け取る）、非表示の
  ウィジェットが描かれずマウスも受け取らないことを確認します。
- `tests/CanvasTests.cpp`：オブジェクトのヒエラルキーから組み立てる Canvas。収集、描画順、矩形とスケーリング、画像とテキストを持つボタン、どの要素がマウスを取るか、カタログの Canvas 必須条件。
- テストスイートは `ctest` で実行します。エンジンありのビルドは **49** 個のテスト（47 個が有効、
  2 個が無効）を、ヘッドレスのビルド（`BUILD_ENGINE=OFF`）は **24** 個（23 個が有効、1 個が無効）
  を登録します。
- `tests/BancoFisica.cpp`（ターゲット `banco-fisica`。`all` と `ctest` の対象外）は、
  Release での物理の 1 フレームあたりのコストを測ります。落下する箱、積み上げ、
  多数の静的物体、多数のセンサーです。物理を変更する前後に手動で実行します
  （`banco-fisica [escala]`）。`DetectorColisionesSinCuerpo` は総当たりではなく X 方向の
  スイープでペアを探し、候補をシーンの順で処理します。`BulletPhysicsAdapter` は
  再利用するベクターでイベントを組み立て、ステップ、サブステップの上限、スリープ、
  見えない床を `ConfigRendimiento::actual().fisica` から取得します。
  `RigidBody::syncPhysicsToGameObject` は前回の書き込みから何も変わっていなければ
  計算を省きます。
  `Fisicas/CascoConvexo` は `MallaCollider` の凸包を作ります。常に
  `optimizeConvexHull()`（凸包の頂点だけ）を使い、`fisica.cascoSimplificado` では
  `kMaxPuntosCasco`（64）を超えると `btShapeHull` を使います。
  レイヤー: `fisica.capas`/`fisica.noChocan`（`mascaraCapa` の行列）。アダプターは
  各ボディをそのレイヤーのグループとマスクで追加し（ブロードフェーズの
  `FiltroCapasFisica`）、行列か `RigidBody::revisionCapas()` が変わると追加し直します。
  `DetectorColisionesSinCuerpo` も同じ行列を使います。`RigidBody` v4（レイヤー、
  CCD、puedeDormir）はどれかが既定値でないときだけ書き出します。
- `.github/workflows/ci.yml` は PR と、`master`・`test`・`develop` への push で実行されます。
  まずドキュメントを検証し、コードの指紋（`.md` と `doc/` を除いたツリー）を計算します。
  そのコードがすでに CI 全体に合格していれば、ビルドを省略します。そうでなければ Ubuntu で
  エンジン全体をビルドし（Release、ASan なし）、テストを実行します。さらに Linux/Windows で
  `BUILD_ENGINE=OFF` のヘッドレスのテストを、Ubuntu で JDK を使う Java バックエンドを実行します。
  MSVC を使う Windows のジョブは **マルチ構成のジェネレーター**（Visual Studio）を使います。
  マルチ構成では各構成が自分のフォルダーでビルドするので、プロジェクトが configure 時に
  生成するものは構成ごとでなければなりません。
- CI は Windows でも MSVC（既定のジェネレーターと vcpkg の依存ライブラリー）でエンジンを
  ビルドし、**リンク** します。インストーラーを公開するジョブがしていることと同じです。この
  リンクがないと、Visual Studio でだけ起きる失敗（例：型の *class-key* によって名前が変わる
  シンボル）が公開時に見つかり、修正のためにタグを作り直す羽目になります。
- CI のビルドキャッシュ: Ubuntu は sccache、Windows（MSVC）は ccache を使います。`ci.yml` と `release.yml` は Ninja（`vcvars64.bat` の環境）でビルドし、ccache を `CMAKE_<LANG>_COMPILER_LAUNCHER` にして、同じキャッシュキー（`ccache-msvc-ninja-`）を共有します。どちらもアクション `.github/actions/ccache-msvc` で取得し、`-DFUNSHI_MSVC_MP=OFF` を使います。Windows のヘッドレステスト（MinGW gcc）は同じ `ccache.exe` を専用キー（`ccache-mingw-`）で使い、Linux と Java のテストは sccache を使います。`ctest` はスイートを並列に実行します（`--parallel 4`、ランナーのコア数）。各スイートは専用の一時フォルダー（`tests/TempPruebas.h`）とエフェメラルポートを使うので、新しいスイートも同じようにする必要があります。JVM スクリプトをコンパイルするスイート（キャッシュは `$TEMP/funshi_scripts`）は CMake の `funshi_temp_propio()` で専用の一時フォルダーを受け取り、時間のかかるスイートには `COST` を付けて ctest が先に開始するようにしています。エンジンのバージョンはグローバル定義ではなく、
  生成ヘッダー `VersionMotor.h`（`src/VersionMotor.h.in` から）にあります。バージョンを
  変えても再コンパイルされるのはそれをインクルードするファイルだけです。
  `FUNSHI_VERSION_STR` をインクルードなしで使うファイルがあると CMake は構成を止めます。
  `release.yml` はすでにビルドしたツリーを再ビルドせず（`release-ok-<huella>`）、CI を
  通過済みのコードの push ではテストを繰り返しません（`ci-ok-<huella>`）。
  `limpiar-caches.yml` はどの実行からも読めないキャッシュを削除します。閉じた PR、
  削除したブランチ、公開済みのタグのもの、同じ系統の古いコピーです。
- 型を宣言するときの *class-key*（`class` または `struct`）は MSVC ではシンボル名の一部です。
  一方のキーによる前方宣言と他方のキーによる定義は別々の 2 つのシンボルになり、コードが同じでも
  リンクが `LNK2019` で失敗します（GCC と Clang は無視します）。そのためビルドは警告を出し、その
  警告はエラーです：MSVC では C4099（`/we4099`）、GCC と Clang では `-Werror=mismatched-tags`。
- `typeid(x).name()` は型の名前ではありません。MSVC は `"class Transform"` と書き、GCC/Clang は
  *mangling*（`"9Transform"`）を書きます。そのため、コンポーネントを **保存する** ときの名前
  （プレハブ、シーン、カタログ）は、唯一の補助関数 `Herramientas/TypeUtils` の
  `nombreSimpleTipo()` が作ります。これは class-key の接頭辞を取り除き、名前空間の最後の部分を
  残します。書き込み、読み込み、比較で同じ補助関数を使うので、あるプラットフォームで書いた成果物を
  別のプラットフォームで読めます。
- `.github/workflows/release.yml` も、タグによってインストーラーを作るときにスイート
  （と `estructuras-tests`）を実行します。`windows-release.yml` は同じことを Windows だけ、
  手動で実行したときだけ行います。Windows のジョブは既定のジェネレーター（マルチ構成）を使い、
  これは CI の MSVC を使う Windows のジョブと同じです。
- 各ジョブがビルドするターゲットの一覧は、そのビルドモードで登録されたすべてのスイート
  （`BUILD_ENGINE=ON` で 41、`BUILD_ENGINE=OFF` で 21）をカバーしなければなりません。`ctest` は
  コンパイルしたものだけでなく、ビルドに登録されたすべてのテストを実行し、足りないものは
  `Not Run` になってジョブが失敗するからです。`DISABLED TRUE` のスイートは `ctest` が飛ばすので
  省略できます。
- エクスポートしたゲームのエントリーポイント（`src/Runtime/main_juego.cpp`）はエンジンの
  ライブラリーには含まれません。エクスポーターが生成するプロジェクトがコンパイルし、その
  プロジェクトはユーザーがエクスポートしたときにだけ存在します。そのときになってエラーが出ない
  よう、エンジンはそれを `runtime-compile-check` ターゲットでコンパイルし、CI は Linux と
  Windows でそれをビルドします。

フェーズ 2（カメラ／プレビュー）の不具合とその修正は
[CAMARAS_VISTAS_PREVIAS.ja.md](CAMARAS_VISTAS_PREVIAS.ja.md) に記載しています。

---

## 12. 既知の未解決の項目

- [ ] 3D アニメーション：ステートマシン、スケルタル、補間による方式（フレームごとの 2D
      アニメーションはパネルも含めて完成済み：`Animador2D`）。
- [ ] エディターでの診断の履歴のフィルターと高度なナビゲーション。
- [ ] オブジェクトを削除したときに孤立したバイナリーを片付ける（作成時の id の重複はすでに
      避けています：空いている次の id を割り当てます）。
- [ ] インスペクターのポップアップを仕上げる。
- [ ] バイナリーシリアライズでのコンポーネントごとの全体的なバージョン管理（いくつかの
      コンポーネントはすでにマジックとバージョンを持ち、シーンはインデックスを厳格に検証します）。
- [ ] `GameScene` から `PhysicsSystem` と `ScriptSystem` を切り出す（描画はすでに
      `SceneRenderer` に切り出し済み）。
- [ ] `SceneRegistry` の内部構造をカプセル化する（互換性のための生の getter を取り除く）。
- [ ] クリックで選べるカメラのプレビュー（現在は受動的）。

---

## 13. 分析：正規表現（結論）

エンジンのコードで `std::regex` / `boost::regex` の使用を探しました（`src/`、テスト、ツールで
`regex|regular_expression` を検索）。**正規表現を使っている箇所はありません**（唯一の出現は
サードパーティーのコード `ImGui/imgui.cpp` の中のコメントです）。エンジンがふつう正規表現を
必要とする箇所は、別の手段で解決しています：

- **アセットのパス**：`AssetPath` は `std::filesystem` で正規化します（API 自身の区切りと
  `.`/`..` のセグメントを持つ `std::path` に頼ります）。パターンは使いません。
- **ファイルの拡張子**：`GestorDeArchivos` と `AssetManager` での直接の判定
  （`entrada.path().extension()`、`std::string` の比較）。
- **エディターの設定**：`ConfigPersistence`（`EditorConfig` ファサードが呼びます）は
  **nlohmann/json**（すでに `External/` に同梱しているライブラリー）で JSON を解析します。キーは
  パターンではなく構造化されたアクセスで検証します。
- **シーンのシリアライズ**：`SceneSerializer` は、文字どおりのマーカー `=>`/`<=` を持つ先行順の
  バイナリー形式を使い、マッチングではなく `std::string` の完全一致の比較（先読みの検索）で判定
  します。インデックスの行のパターン（`ObjectN<整数>.db`）は regex を使わずに手で検証します。
- **型名**：`ComponentFactory`/`TypeUtils` は名前を完全一致で比較します（`"CameraComponent"`
  と別名 `"Camera"`）。パターンは使いません。

**結論**：regex への依存は加えません。現在の解析の必要は構造化されたもの（ファイルシステム、
JSON、バイナリー、文字どおりの比較）で、`std::regex` で実装しても、実際のケースを何もカバーせずに
コンパイルと実行のコストが増えるだけです。将来、ファイル名やフィールドをパターンで検証する必要が
出てきたら（例：プレハブの接頭辞）、その都度 `std::regex` で（追加の依存なしに）判断し直します。
