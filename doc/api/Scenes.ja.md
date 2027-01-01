# API リファレンス — Scenes

[Español](Scenes.md) · [English](Scenes.en.md) · [Português](Scenes.pt.md) · [Русский](Scenes.ru.md) · [Deutsch](Scenes.de.md) · **日本語**

エンジンのゲームおよび編集用のシーン。`GameScene` はオブジェクトのレジストリ、物理、assets、shader、レンダラー、オーディオ、スクリプト入力、パーティクルを所有し、play モードでシミュレーションを進め、シーンの切り替えと永続オブジェクトを管理し、シミュレーション前の状態を保存して復元し、シーンとエディターのウィンドウを描画する。`VigilanteEscenaExterna` は他のプロセスによるディスク上の変更を検出する。

`FunshiEngineGL/src/` の各ファイルについて、そのクラス・構造体・共用体・列挙型を示し、各型の下にすべてのメンバー関数の表を置きます。型に属さない関数(フリー関数、名前空間レベルの関数、ファイル内部の関数)は各ファイルの末尾に示します。

## `Scenes/` 直下のファイル

### [`Scenes/GameScene.h`](../../FunshiEngineGL/src/Scenes/GameScene.h)

#### `class GameScene`

エディタとエクスポートされたゲーム（`GUIManager` なし）が使用するエンジンのシーン。`SceneRegistry`、物理、asset・テクスチャ・マテリアル・shader のマネージャ、`SceneRenderer`、`EditorController`、シリアライズ、オーディオ、スクリプト入力、パーティクル、カメラ、ゲームインターフェースを所有する。`update` でシミュレーションを進め、`gameScene` でフレームごとに描画し、エディタではシーンパネル、ギズモ、補助ウィンドウを表示する。

| 関数 | 説明 |
|---|---|
| `void asegurarGrilla()` | グリッドを配置すべきプロジェクト（3D）では、シーンにその名前のオブジェクトがまだなければ、y = -0.5 の `Transform` と `Grid` コンポーネントを持つ `Grilla` という名前のシンプルなオブジェクトをルートの下に作成する。 |
| `void configurarResolverObjetosScripts()` | `ReflejoScripts` に、名前によるオブジェクトのリゾルバーとコンポーネントのリゾルバーをインストールする。後者はオブジェクトの `InterfaceComponent` と `Canvas` を名前で解決し、コンポーネントを所有するオブジェクトの名前を取得する。 |
| `void configurarResolverObjetosEditor()` | play 時と同じオブジェクトとコンポーネントのリゾルバーをエディターで使うためにインストールする（シリアライズと、オブジェクトのスクリプトフィールドへのドラッグ）。 |
| `void sincronizarAudioPlay(bool entrarEnPlay,bool conservarMusica=false)` | シーンの `AudioSource` と `Musica` にオーディオエンジンを注入する。play 開始時には自動再生のものを再生し（`conservarMusica` の場合は同じ音楽リストを中断しない）、終了時にはそれらを停止し、音楽を保持しない限りすべての音楽も停止して音量をリセットする。 |
| `void recargarEscenaDesdeDisco()` | 未使用のオブジェクト、メッシュ、テクスチャを解放したうえで現在のシーンをディスクから読み込み直し、ツリーの選択と展開されたノードを復元する。シーンのファイルが存在しない場合は何もしない。再読み込みをステータスバーに通知する。 |
| `void limpiarDirtyEscena()` | ルートとシーン内のすべてのオブジェクトから変更済みマークを取り除く。 |
| `bool guardarSnapshotSimulacion()` | シミュレーションの停止・再開時や開始シーンへの復帰時に復元するため、シーンをメモリに保存し（インデックスとオブジェクトごとの FOB2 バイナリ。ディスクへの保存と同じバイトで、動作中のシーンの id 0 を振り直す）、アクティブカメラを記憶する。スナップショットは保存時に一度だけ検証する。有効なスナップショットを作成できなかった場合は `false` を返す。 |
| `bool snapshotSimulacionDisponible() const` | 有効なシミュレーションのスナップショットがメモリにあるかを示す。 |
| `bool restaurarSnapshotSimulacion()` | `snapshotSimulacionDisponible` でスナップショットを検証し、`restaurarSnapshotSimulacionValidado` で復元する。有効なスナップショットがない場合は `false` を返す。 |
| `bool restaurarSnapshotSimulacionValidado()` | スナップショットを再検証せずに、ゲームインターフェース、canvas ツール、レンダラーのキャッシュをクリアしたうえでシミュレーションのスナップショットからシーンをロードし、保存されたアクティブカメラでシーンを準備し、ツリーの選択と開いているノードを保持する。スクリプトを停止する前にスナップショットを検証するリセットが使用する。シリアライザーがない場合は `false` を返す。 |
| `void eliminarSnapshotSimulacion()` | メモリ上のシミュレーションのスナップショットがあれば解放する。 |
| `void conectarEscenasScript()` | 利用可能なシーンを設定し、シーンサービス（名前またはインデックスによる切り替え要求、再読み込み、現在のシーンの照会、シーン間でのオブジェクトの持ち越しや保持）をスクリプトに公開する。また、ネットワークサーバーがシーンの切り替えを要求できるようにする。 |
| `void inicializarSimulacionEscena(bool porCambioEscena)` | プレイ開始時またはシーン変更後にシミュレーションを準備する。プレイ開始時には元に戻すマークと変更状態を保存し、シーンカタログを開始してスナップショットを作成する（エディター内のみ）。その後、剛体をそのオブジェクトと同期し、オーディオを開始し、スクリプトサービスを注入して、スクリプトの読み込みをキューに入れる。剛体はレジストリの `RigidBody` のビューから取り出す。 |
| `void ejecutarInicioScriptsEscena()` | アクティブなオブジェクトの各スクリプトで `iniciarSiNecesario` を呼び出す。走査中の追加と削除に耐えられるよう、各オブジェクトをハンドルで解決する。オブジェクトはレジストリの `Script` のビューから取り出し、スクリプトを呼ぶ前にその handle をコピーする。 |
| `void sincronizarScriptsActivosEscena()` | すべてのオブジェクト（アクティブかどうかを問わない）の各スクリプトで `sincronizarEstadoActivo` を呼び出し、状態に応じて `onEnable` と `onDisable` を発行する。各オブジェクトは handle で解決する。オブジェクトはレジストリの `Script` のビューから取り出し、スクリプトを呼ぶ前にその handle をコピーする。 |
| `void aplicarCambioEscenaPendiente()` | スクリプトが要求したシーンの変更を適用する。破棄を通知し、永続するサブツリーや持ち越すサブツリーを取り出し、離れるシーンのスクリプトを停止し、遷移先を読み込み（初期シーンの場合はスナップショットから）、一意の永続オブジェクトの重複を削除し、移したサブツリーを復元し、新しいシーンをそのスクリプトとともに開始する。 |
| `void avisarEscenaCargadaSiCorresponde()` | 読み込み通知がマークされており、コンパイルすべきものが残っていなければ、スクリプトに通知とシーン読み込み完了のイベントを発行し、読み込み中に保留されていたネットワークメッセージを解放する。 |
| `bool cargarEscenaJuego(const CatalogoEscenasJuego::Escena & escena)` | カタログのシーンをそのファイルと asset マニフェストから読み込み、アクティブなカメラで準備し、未使用のメッシュとテクスチャを解放する。シリアライザがない場合、またはシーンのファイルが存在しない場合は `false` を返す。 |
| `void prepararEscenaCargadaJuego(int camaraActivaId,bool preservarEstado=false)` | 読み込んだシーンの剛体を登録し、インスペクターを取り除き、選択なしでオブジェクトツリーを再リンクし（`preservarEstado` の場合はその状態を保持する）、キャッシュとカメラのカウンターをリセットして、指定した id のカメラをアクティブにする。 |
| `bool llevarObjetoAEscena(GameObject * objeto)` | 次のシーンに移動させるためにオブジェクトをマークする。プレイ中でない場合、ルートである場合、またはシーンに属していない場合は `false` を返す。 |
| `bool mantenerObjetoEntreEscenas(GameObject * objeto,bool mantener)` | シーン間で存続するオブジェクトのリストにオブジェクトを追加または削除する。削除する場合は一意の永続オブジェクトからも外す。プレイ中でない場合、ルートである場合、またはシーンに属していない場合は `false` を返す。 |
| `bool mantenerObjetoUnicoEntreEscenas(GameObject * objeto,const std::string & clave,bool reemplazarCopiasPorNombre=false)` | 指定したキーでオブジェクトを一意の永続オブジェクトとして登録する。そのキーを持つ別の生存オブジェクトがすでにある場合は、このオブジェクトを非アクティブにして破棄を要求し、`false` を返す。プレイ中でない場合、キーが空の場合、またはオブジェクトが有効でない場合も `false` を返す。 |
| `bool esObjetoPersistente(const GameObject * objeto) const` | play 中にオブジェクトがシーン間で永続とマークされているかどうかを示す。いずれかのマークがそのアドレスを保持し、その handle がまだそのアドレスに解決される場合である。受け取ったポインタは参照外しない。 |
| `void pintarPanelSceneView()` | エディターのシーンパネルのウィンドウを、コントロールバー、レンダーのテクスチャ（または電話シミュレーターの枠）、統計オーバーレイとともに描画し、その矩形とマウスが上にあるかどうかを保存する。ゲームモードや GUI が非表示の場合は何も描画しない。 |
| `void pintarViewportsGUI()` | カメラのプレビューごとに、上下反転したテクスチャを持つウィンドウを描画し、その上にファイルをドロップして対応するオブジェクトを作成できるようにする。 |
| `void pintarInterfacesJuego()` | プレイ中に電話シミュレーターが有効な場合はその枠と、ゲームインターフェースの Web HUD を描画する。HUD は ImGui がマウスをキャプチャしていない場合に入力を受け取る。 |
| `void actualizarInterfazNativa()` | フレームのスクリプトが実行される前に、アクティブなカメラとスクリプト入力でネイティブインターフェースのウィジェットの状態を更新する。 |
| `void pintarInterfazNativa()` | シーンのネイティブインターフェース（スクリーン Canvas）を描画する。 |
| `VistaEscena vistaEscenaEditor(bool usarPanelSceneView) const` | エディターのシーンビューを返す。シーンパネルの矩形とマウスがその上にあるかどうか、またはウィンドウ全体と ImGui がマウスをキャプチャしていないかどうかを返す。 |
| `PantallaCanvasEditor pantallaCanvasEditor() const` | エディターで電話シミュレーターが有効な場合はその固定画面（位置、スケール、解像度）を、それ以外の場合は固定されていない画面を返す。 |
| `bool interfazNativaHabilitada() const` | ネイティブインターフェースが有効かどうかを示す。エクスポートされたゲーム内またはゲームモードで有効になる。 |
| `void pintarVistaInterfaz()` | 選択されたオブジェクトについて、エディターのインターフェースプレビューウィンドウを描画する。 |
| `void pintarMenuContextualViewport()` | 単純なオブジェクトの作成とカメラの追加のアクションを持つ、ビューポートのコンテキストメニューを描画する。 |
| `void encolarScriptsIniciales()` | シミュレーション開始時に、シーンのスクリプトをスクリプトコンパイラのキューに入れる。 |
| `void procesarColaCompilacion()` | シーンのスクリプトのコンパイルと読み込みのキューを進める。 |
| `void limpiarColaCompilacion()` | シーンのスクリプトコンパイルキューを空にする。 |
| `GameScene(GUIManager * managerGUI,Rendering::Backend::IRenderBackend & backend)` | 指定されたバックエンド上にすべてのサブシステムを持つシーンを構築する。`GUIManager` がある場合はさらにギズモ、マテリアルプレビュー、変更トラッカーを作成し、エディタの GUI を関連付ける。グリッドを確保し、スクリプトのリゾルバを設定する。 |
| `~GameScene()` | GUI とコンパイラのリンクを解除し、スクリプトのリゾルバーを取り除き、スナップショットを削除し、レンダラーとゲームインターフェースのリソースを解放して、シーンを空にする。 |
| `ListaDE<GameObject * > * getGameObjectsScene()` | レジストリのオブジェクトビューを更新し、シーンの `GameObject` のリストを返す。 |
| `void saveScene(const std::string & filename)` | 指定されたプレフィックスでシーンを保存し、変更済みマークをクリアし、assets のマニフェスト `SceneAssets.json` を再生成し、変更トラッカーに保存を記録する。 |
| `bool isStart()` | シミュレーションが実行中（プレイモード）かどうかを示す。 |
| `void setStart(bool activo)` | シミュレーションが進行中かどうかを設定する。これは各フレームの開始時にステートマシンが決定する。 |
| `void setModoJuego(bool juego)` | シーンがゲームモード（エディターの GUI なし）かデバッグモードかを設定する。 |
| `void solicitarResetSimulacion()` | シミュレーションが進行中であれば、次の `update` で初期状態に復元するよう要求する。 |
| `void cerrarSimulacionAntesDeGuardar()` | 保存前にシミュレーションを終了する。実行中であれば、以前の状態を復元する停止用の `update` を実行し、そうでなければスナップショットを消去するだけにする。 |
| `void limpiarRuntimeSimulacion(bool finPartida=true)` | スクリプトを停止し（`detener`）、コンパイルキューを空にし、オーディオを停止して、スクリプトサービスを切断する。`finPartida` の場合はさらに保存の完了を待ち、タスクをキャンセルし、永続オブジェクトを削除し、ネットワークを切断して、セーブデータとイベントリスナーをクリアする。 |
| `bool isSimulacionPausada() const` | シミュレーションが一時停止中かどうかを示す。 |
| `void setSimulacionPausada(bool pausada)` | play を終了せずにシミュレーションを一時停止または再開する。 |
| `void loadScene(const std::string & pathTxt,const std::string & semiPath)` | インデックスとバイナリーのディレクトリーからシーンを読み込む。プロジェクトの `Memory` ディレクトリーを推定し、アセットマニフェストを適用し、剛体を登録する。エディターではグリッドを確保し、存在しないパスを修復し（修復があれば保存する）、未使用のリソースを解放して、変更トラッカーに読み込みを記録する。 |
| `bool tieneCambiosSinGuardar() const` | 変更トラッカーがシーンに未保存の変更があるとマークしているかを示す。 |
| `void limpiarDeshacer()` | エディターの元に戻す履歴を空にし、変更トラッカーに記録されたサイズをリセットする。 |
| `static bool validarIndiceSnapshot(const std::string & indicePath,const std::string & directorioScene)` | スナップショットのインデックスを検証する。空でないファイルが少なくとも 1 つのオブジェクトを列挙し、列挙された各名前（マーカーとコメントを除く）が `directorioScene` 内の空でないファイルである必要がある。 |
| `void fijarFuenteEscenas(std::function<CatalogoEscenasJuego::Catalogo ()> fuente)` | play に入る際にゲームのシーンカタログを提供する関数を設定する。 |
| `bool solicitarCambioEscena(const std::string & nombreOId)` | その名前または id のシーンへの切り替えを要求する。切り替えは `update` の終わりに適用される。play 外の場合やシーンが利用できない場合は `false` を返す。 |
| `const std::string & escenaJuegoActual() const` | 現在のゲームのシーンの id を返す。 |
| `void configurarProyecto(const std::string & nombreProyecto)` | アクティブなプロジェクトを設定する。名前を設定し、`Memory` ディレクトリを作成し、そこから入力アクションとパフォーマンス設定を読み込み、Git ウィンドウをプロジェクトに関連付ける。 |
| `AudioEngine * getAudioEngine() const` | シーンのオーディオエンジンを返す。 |
| `void GUI()` | エディタの GUI を描画する。オブジェクトツリー、インスペクタ、シーンパネル、プレビュー、補助ウィンドウ、ステータスバー、シーンパネル一覧、メニューバー、ターミナル、テキストエディタ、エフェクト工房を、エディタの表示状態に応じた透明度で描画する。`GUIManager` がない場合は何もしない。 |
| `void pintarVentanaCamaras()` | シーンのカメラのリスト（アクティブなものを選ぶ、プレビューを有効にする、または削除する）と、アクティブなビューにカメラを作成するボタンを持つカメラウィンドウを描画する。 |
| `void pintarVentanaAccionesJuego()` | ゲームの入力アクションの編集ウィンドウを描画する。 |
| `void pintarVentanaRendimiento()` | パフォーマンスのトグルのウィンドウを描画する。設定はプロジェクトのファイルに保存される。 |
| `void pintarVentanaGit()` | バージョン管理ウィンドウを描画する。シミュレーション実行中はロックされる。 |
| `void solicitarMenuContextualViewport(float x,float y)` | 指定された位置で viewport のコンテキストメニューを開くよう要求する。ゲームモードでは無視される。 |
| `void update(float deltaTime)` | 1 フレーム進める。音楽、外部変更の追跡、ネイティブインターフェース、パーティクルを処理し、リセットおよび play への出入りの遷移（スナップショットの復元を含む）を管理する。一時停止もアクティブなギズモもない play 中は、物理を進め、接触と衝突を通知し、タスクを処理し、オブジェクトを更新し、スクリプトが要求した追加、削除、シーン切り替えを適用する。 パーティクルを放出する前に `SceneRegistry::actualizarTransformsGlobales` でグローバル Transform を前順で計算する。 |
| `void emitirParticulas(float deltaTime)` | アクティブな各 `EmisorParticulas` に、そのグローバルな位置と回転から放出させる。設定されていれば、前フレームのカメラからの距離に応じて放出を減らす。`deltaTime` が正でない場合は何もしない。レジストリの `EmisorParticulas` のビューを走査する。 |
| `void registrarTeclaScript(int key,int action)` | スクリプト入力とゲームインターフェースにキーボードのイベントを登録する。 |
| `void registrarMouseScript(double x,double y)` | スクリプト入力にマウスの移動を登録する。 |
| `void registrarBotonMouseScript(int button,int action)` | スクリプト入力にマウスボタンのイベントを登録する。 |
| `void registrarGamepadScript(const unsigned char * botones,int numBotones,const float * ejes,int numEjes)` | スクリプト入力におけるゲームパッドのボタンと軸の状態を更新する。 |
| `void descartarDeltaMouseScript()` | スクリプト入力において累積したマウスの移動量を破棄する。 |
| `InputScripts & getInputScripts()` | シーンのスクリプト入力を返す。 |
| `const InputScripts & getInputScripts() const` | シーンのスクリプト入力を const 参照として返す。 |
| `bool cargarAccionesJuego(const std::string & rutaArchivo,bool esBase=true)` | ベースとして、またはプレイヤーのプロファイルとして、ファイルから入力アクションを読み込む。成功した場合は `true` を返す。 |
| `bool guardarAccionesJuego() const` | 入力アクションのプロファイルを保存する。成功した場合は `true` を返す。 |
| `bool cursorBloqueadoPorScripts() const` | スクリプトがカーソルをロックしたかどうかを示す。 |
| `bool ratonSobreInterfazNativa() const` | マウスがネイティブインターフェースのウィジェットの上にあるかどうかを示す。 |
| `bool resolverCentroWidgetCanvas(const std::string & nombreWidget,float & outX,float & outY)` | 画面の canvas から表示中のウィジェットを名前で検索し（最後のものから順に）、その中心をウィンドウ座標で書き込む（電話シミュレーターを考慮する）。見つからない場合は `false` を返す。 |
| `void actualizarCanvas3D(const EntradaUI & entrada,Vec2UI raton,float anchoVista,float altoVista,bool capturado)` | アクティブなカメラを使い、UI 入力、マウスの位置、ビューのサイズで 3D キャンバスのインタラクションを更新する。 |
| `void gameScene()` | フレームを描画する。ライトを収集し、`FrameContext` を構築し、描画先（パネル、全画面、またはその間の遷移）を決定し、オーディオのリスナーを更新し、シーンをレンダリングし、タイルマップ、地形、Canvas のツール、選択、GUI、ファイルのドラッグ、ゲームのインターフェース、ロード画面、ギズモを処理する。 ライトを収集する前に `SceneRegistry::actualizarTransformsGlobales` でグローバル Transform を前順で計算する。 |
| `void setGizmoOperation(OperacionGizmo operation)` | ギズモの操作（移動、回転、またはスケール）を設定する。 |
| `void setProveedorAtajos(std::function<const MapaAtajosEditor * ()> proveedor)` | エディターのショートカットマップをギズモに提供する関数を設定する。 |
| `OperacionGizmo getGizmoOperation() const` | ギズモの操作を返す。ギズモがない場合は `Trasladar` を返す。 |
| `bool isGizmoGlobal() const` | ギズモがグローバル座標で動作しているかどうかを示す。 |
| `void setGizmoGlobal(bool global)` | ギズモがグローバル座標とローカル座標のどちらで動作するかを設定する。 |
| `bool isGizmoCapturingInput() const` | ギズモが入力をキャプチャしているかどうかを示す。 |
| `bool gizmoInUse() const` | ギズモが操作中かどうかを示す。 |
| `void alternarGuiaEje(int eje)` | 選択されたオブジェクト上の指定された軸のガイドを切り替える。選択がない場合はガイドを削除する。 |
| `int getGuiaEje() const` | アクティブなガイドの軸を返す。ない場合は -1 を返す。 |
| `bool hayGuiaEje() const` | アクティブな軸ガイドがあるかどうかを示す。 |
| `void clearGuiaEje()` | アクティブな軸ガイドを取り除く。 |
| `void mostrarMensaje(const std::string & mensaje)` | エディターのステータスバーにメッセージを表示する。`GUIManager` がない場合は何もしない。 |
| `GameObject * pickObject(float mouseX,float mouseY)` | ビューポートのカメラで、マウス位置の下にあるオブジェクトを返す。ギズモがない場合やオブジェクトがない場合は `nullptr` を返す。 |
| `CameraComponent * getActiveCamera()` | ゲームのアクティブカメラを返す。必要であれば、プロジェクトの次元に応じてカメラを用意する。 |
| `CameraComponent * getEditorCamera()` | エディターのフリーカメラを返す。 |
| `GameObject * getEditorCameraObject()` | エディターのフリーカメラのオブジェクトを返す。 |
| `CameraComponent * getViewportCamera()` | ビューポートのカメラを返す。ゲームモードまたはエクスポートされたゲームではゲームのカメラを、それ以外ではエディターのカメラを返す。 |
| `GameObject * getViewportCameraObject()` | `getViewportCamera` と同じ基準で、ビューポートのカメラのオブジェクトを返す。 |
| `CamaraEdicion obtenerEstadoCamaraEdicion() const` | 保存可能なエディターカメラの状態を返す。 |
| `void aplicarEstadoCamaraEdicion(const CamaraEdicion & estado)` | 保存された状態をエディタのカメラに適用する。 |
| `void setDimension(DimensionProyecto dimension)` | プロジェクトの次元（2D または 3D）を設定し、カメラをそれに合わせる。 |
| `DimensionProyecto getDimensionProyecto() const` | プロジェクトの次元を返す。 |
| `void setActiveCamera(GameObject * object)` | ゲームのアクティブカメラのオブジェクトを設定する。 |
| `int getActiveCameraId() const` | アクティブカメラの id を返す。ない場合は -1 を返す。 |
| `void setActiveCameraById(int id)` | オブジェクトの id でアクティブカメラを設定する。 |
| `GameObject * agregarCamaraEnVistaActiva()` | アクティブなビューの位置にカメラを作成して返す。できなかった場合は `nullptr` を返す。 |
| `GameObject * crearObjetoSimple()` | 元に戻せるコマンドによってルートの下に単純なオブジェクトを作成し、それを選択する。ゲームモードの場合、またはコントローラーやレジストリがない場合は `nullptr` を返す。 |
| `void toggleEditorInterfaces()` | エディターの GUI の表示を切り替える。 |
| `void setMenuActivo(bool activo)` | エディターの GUI を表示または非表示にする。 |
| `void habilitarEditorInmediato()` | ビューポートのトランジションなしでエディターの GUI を表示する。 |
| `bool isEditorActivo() const` | エディターの GUI が表示されているかどうかを示す。 |
| `bool isEditorGUIVisible() const` | エディターの GUI が表示されているかどうかを示す。 |
| `float alphaEditorGUI() const` | エディタの GUI の不透明度を返す。ゲームモードまたはエディタなしでは 0、ビューポートの遷移中は滑らかなカーブ、それ以外は表示状態に応じて 1 または 0 である。 |
| `bool isModoJuego() const` | シーンがゲームモードかどうかを示す。 |
| `bool ratonSobreSceneView() const` | シーンパネルがアクティブで、マウスがその上にあるかどうかを示す。 |
| `ModoViewport getModoViewport() const` | ビューポートの操作モードを返す。コントローラーがない場合は `Seleccion` を返す。 |
| `void setModoViewport(ModoViewport modo)` | viewport のインタラクションモードを設定する。 |
| `bool viewportPanBloqueado() const` | viewport のスクロールがロックされているかを示す。ギズモまたは canvas がマウスを使用している場合、あるいは地形ツールや `Tilemap` を持つオブジェクト上の tilemap ツールがアクティブな場合にロックされる。 |
| `float altoViewportActivo() const` | シーンパネルがアクティブであればその高さを、そうでなければ最後のフレームバッファの高さ（デフォルトは 720）を返す。 |
| `void solicitarSeleccionClic(float x,float y,bool conShift)` | 次のフレームで処理するため、指定された位置での選択クリックを Shift の有無とともに記録する。 |
| `void clearSelection()` | オブジェクトツリーの選択を解除する。 |
| `std::vector<GameObject * > objetosVisiblesArbol() const` | エディターのツリーの表示順でオブジェクトを返す（ルートを除く）。ツリーが何も返さない場合はシーンのすべてのオブジェクトを返す。 |
| `SistemaParticulas & getSistemaParticulas()` | シーンのパーティクルシステムを返す。 |
| `const SistemaParticulas & getSistemaParticulas() const` | シーンのパーティクルシステムを定数参照として返す。 |
| `EditorController * getEditorController()` | エディターのコントローラーを返す。 |
| `const EditorController * getEditorController() const` | エディターのコントローラーを const ポインターとして返す。 |
| `float getSensibilidadCamara() const` | エディターカメラの回転感度を返す（カメラマネージャーがない場合は 0.15）。 |
| `void setSensibilidadCamara(float sensibilidad)` | エディターカメラの回転感度を設定する。 |
| `float getSensibilidadMovimientoCamara() const` | エディターカメラの移動感度を返す（カメラマネージャーがない場合は 1）。 |
| `void setSensibilidadMovimientoCamara(float sensibilidad)` | エディターカメラの移動感度を設定する。 |
| `const Apariencia & getApariencia() const` | シーンの外観プロファイルを返す。 |
| `void setApariencia(const Apariencia & valor)` | シーンの外観プロファイルを置き換える。 |
| `PropiedadesEscena * propiedadesEscena() const` | ルートの `PropiedadesEscena` コンポーネントを返す。存在しない場合は `nullptr` を返す。 |
| `void colorFondo(float out[3]) const` | フレームの背景色を書き込む。2D プロジェクトでシーン独自の 2D 背景が有効であればそれを、そうでなければ外観プロファイルの実効背景色を使う。 |
| `void aplicarPropiedadesEscena()` | シーンのプロパティの環境光をライトシステムに適用し、重力が変わった場合はそれを物理に適用する。 |
| `bool getVentanaCamarasAbierta() const` | カメラウィンドウが開いているかどうかを示す。 |
| `void setVentanaCamarasAbierta(bool abierta)` | カメラのウィンドウを開くか閉じる。 |
| `bool getVentanaAccionesAbierta() const` | ゲームアクションウィンドウが開いているかどうかを示す。 |
| `void setVentanaAccionesAbierta(bool abierta)` | ゲームアクションのウィンドウを開くか閉じる。 |
| `void setVentanaRendimientoAbierta(bool abierta)` | パフォーマンスのウィンドウを開くか閉じる。 |
| `void setVentanaGitAbierta(bool abierta)` | バージョン管理のウィンドウを開くか閉じる。 |
| `void fijarGuardarProyecto(std::function<void ()> guardar)` | Git ウィンドウがバージョンを記録する前に呼び出す、シーンとプロジェクトの保存関数を設定する。 |
| `bool cargarRendimiento(const std::string & rutaArchivo)` | `ConfigRendimiento::actual()` にあるファイルからパフォーマンス設定を読み込み（存在しない場合はデフォルト値）、エラーを `stderr` に報告する。成功した場合は `true` を返す。 |
| `bool guardarRendimiento() const` | 現在のパフォーマンス設定をプロジェクトのファイルに保存する。プロジェクトが設定されていない場合や書き込みに失敗した場合は `false` を返す。 |
| `void setMargenesSegurosUI(float izquierda,float derecha,float arriba,float abajo)` | ゲームインターフェースの画面上のセーフマージンを設定する。 |
| `bool compilacionEnCurso() const` | コンパイル中または読み込み中のスクリプトがあるかどうかを示す。 |
| `const std::string & cargaActual() const` | 読み込み中のスクリプトの名前を返す。 |
| `std::size_t cargaHecha() const` | 現在の読み込みですでに読み込まれたスクリプトの数を返す。 |
| `std::size_t cargaTotal() const` | 現在の読み込みのスクリプトの総数を返す。 |
| `const std::vector<ScriptRuntime::ResultadoCarga> & resultadosCarga() const` | 各スクリプトのロード結果を返す。 |
| `void descargarScripts()` | シーンのすべてのスクリプトをアンロードする。 |

#### `struct GameScene::ObjetoRetenido`

次のシーンへ持ち込む、またはシーン間で保持するためにフレームをまたいでマークされたオブジェクト。アドレスと `ObjetoHandle` を持つ。レジストリがその handle を同じアドレスに解決する間だけ有効である。

#### `struct GameScene::PersistenteUnico`

シーン間で永続する一意のオブジェクトの記録。キー、オブジェクト、元のシーンの id、元の id と名前、遷移先のシーンで同じ名前のコピーを削除すべきかどうかを持つ。オブジェクトは `ObjetoHandle` とともに保存され、レジストリがその handle を同じアドレスに解決する間だけ有効である。

### [`Scenes/GameSceneEscenasJuego.cpp`](../../FunshiEngineGL/src/Scenes/GameSceneEscenasJuego.cpp)

#### `struct GameScene::aplicarCambioEscenaPendiente::SubarbolTransferido`

遷移先のシーンで復元するために、離れるシーンから取り出された、オブジェクトの所有権を伴うオブジェクトのサブツリー。

#### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `bool archivosEscenaExisten(const CatalogoEscenasJuego::Escena & escena)` | シーンのインデックスファイルが存在するかどうかを示す。 |
| `bool esDescendienteDeAlguno(const GameObject * candidato,const std::unordered_set<const GameObject * > & conjunto)` | オブジェクトのいずれかの祖先が集合に属しているかどうかを示す。 |
| `bool esElMismo(GameObject * objeto,ObjetoHandle handle,const GameObject * vivo)` | 保存されたインスタンス(アドレスと handle)が生存中のオブジェクト `vivo` であるか、つまりアドレスと handle が同じかどうかを示す。 |
| `void quitarRigidBodiesDeSubarbol(GameObject * raiz,PhysicsEngine * fisica)` | オブジェクトとそのすべての子孫の剛体を物理から取り除く。 |
| `void refrescarRigidBodiesDeSubarbol(GameObject * raiz,EditorController * editor)` | オブジェクトとそのすべての子孫の剛体を物理に再登録する。 |
| `bool subarbolContiene(const GameObject * raiz,const GameObject * buscado)` | `buscado` がサブツリーのルートまたはその子孫のいずれかであるかを示す。 |

### [`Scenes/GameSceneSimulacion.cpp`](../../FunshiEngineGL/src/Scenes/GameSceneSimulacion.cpp)

#### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `std::unordered_set<std::string> recolectarRutasTexturaEscena(ListaDE<GameObject * > * objs)` | シーンが使用するすべてのテクスチャの絶対パスを返す。マテリアルのマップ、スプライト、タイルセット、パーティクル、地形のレイヤー、スカイボックスの面である。 |

### [`Scenes/VigilanteEscenaExterna.h`](../../FunshiEngineGL/src/Scenes/VigilanteEscenaExterna.h)

#### `class VigilanteEscenaExterna`

他のプロセスによる変更を検出するためにディスク上のシーンファイル（インデックス、マニフェスト、`.db` バイナリ）をデバウンス付きで監視し、未保存のローカル変更がある場合はエディタの PID を記した `Memory/.editor_dirty` フラグを維持する。

| 関数 | 説明 |
|---|---|
| `VigilanteEscenaExterna()` | デフォルトコンストラクタ。パスは設定されていない。 |
| `~VigilanteEscenaExterna()` | デストラクター。未保存の変更のフラグを削除する。 |
| `VigilanteEscenaExterna(const VigilanteEscenaExterna &) = delete` | 削除されたコピーコンストラクタ。`VigilanteEscenaExterna` はコピーできない。 |
| `VigilanteEscenaExterna & operator =(const VigilanteEscenaExterna &) = delete` | 削除されたコピー代入演算子。`VigilanteEscenaExterna` はコピーできない。 |
| `void configurar(const std::string & directorioMemory,const std::string & pathTxt,const std::string & semiPath,float debounceSegundos=0.18f)` | `Memory` ディレクトリと監視対象のシーンのパスを設定し、以前のフラグを削除し、`Memory/Binarios` が存在すればそれを対象とする `FileSystemWatcher` を作成して、現在のスタンプを同期済みとして記録する。 |
| `void marcarSincronizadoConDisco()` | ウォッチャーの保留中の変更を消費し、ディスクの現在のスタンプを自身のものとして記録する。 |
| `void fijarCambiosSinGuardar(bool sucia)` | 未保存の変更の状態を変更する。ダーティになった場合は `pid=<pid>` を含む `.editor_dirty` を作成し、そうでなければ削除する。 |
| `bool tieneCambiosSinGuardar() const` | 未保存のローカル変更があるかどうかを示す。 |
| `void limpiarBanderaDirty()` | シーンを変更なしとしてマークし、ファイル `.editor_dirty` を削除する。 |
| `bool actualizarYDetectarCambioExterno(float dt)` | クロックを進め、監視器からの通知があったとき、またはポーリング間隔（ネイティブ監視ありで 2.5 秒、なしで 0.35 秒）が経過したときに、ディスクのスタンプを比較する。ディスクが同期済みのスタンプと異なり、かつデバウンスの期間中に変化しなかった場合に一度だけ `true` を返す。 |
| `static bool hayCambiosSinGuardarEnDisco(const std::string & directorioMemory,int * outPid=nullptr)` | ディレクトリー `Memory` に `.editor_dirty` が存在し、それが生存中のプロセスに属するかどうかを示し、その PID を `outPid` に返す。プロセスが存在しない場合はファイルを削除して `false` を返す。 |
| `static std::string rutaBanderaDirty(const std::string & directorioMemory)` | `Memory` ディレクトリ内の `.editor_dirty` のパスを返す。ディレクトリが空の場合は空文字列を返す。 |
| `static SelloEscena calcularSelloDisco(const std::string & pathTxt,const std::string & semiPath)` | インデックス、そのマニフェスト `SceneAssets.json`、バイナリディレクトリの `.db` ファイルからシーンのスタンプを計算する。 |

#### `struct VigilanteEscenaExterna::SelloEscena`

シーンのディスク上の状態のスタンプ。ナノ秒単位の最大更新日時、ファイル数、合計バイト数を持つ。

| 関数 | 説明 |
|---|---|
| `bool operator ==(const SelloEscena & otro) const` | スタンプの 3 つのフィールドを比較する。 |
| `bool operator !=(const SelloEscena & otro) const` | 等価性の否定を返す。 |

### [`Scenes/VigilanteEscenaExterna.cpp`](../../FunshiEngineGL/src/Scenes/VigilanteEscenaExterna.cpp)

#### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `int pidActual()` | 現在のプロセスの識別子を返す。 |
| `bool procesoEstaVivo(int pid)` | その識別子を持つ生存中のプロセスが存在するかどうかを示す。 |
| `void acumularArchivo(const fs::path & ruta,VigilanteEscenaExterna::SelloEscena & sello)` | パスが通常ファイルであれば、ナノ秒単位の最大更新日時でスタンプを更新し、サイズを加算し、ファイル数を増やす。 |
| `std::string rutaManifiestoDesdeTxt(const std::string & pathTxt)` | `BBDDObjetos.txt` で終わるインデックスに対応するマニフェスト `SceneAssets.json` のパスを返す。その接尾辞を持たない場合は空文字列を返す。 |

## Scenes/Editor

シーンエディターのロジック。オブジェクト、コンポーネント、物理の選択、作成、削除、および元に戻す/やり直しを一元化するコントローラー、ピッキング付きの変換ギズモ、viewport 内の編集ツール（2D と 3D の Canvas、tilemap、地形）、シーンへのファイルのドラッグ、複数編集、未保存の変更の追跡、およびエディターの各種補助ウィンドウ（Git、ゲームアクション、パフォーマンス）を含む。

### [`Scenes/Editor/ArrastreArchivos.h`](../../FunshiEngineGL/src/Scenes/Editor/ArrastreArchivos.h)

#### `struct ArrastreArchivos::Destino`

シーンにドロップされたファイルの行き先。親オブジェクト（ルートの場合は null）と、分かっている場合はドロップされたワールド内の位置を持つ。

#### `struct ArrastreArchivos::Resultado`

ドラッグされたファイルを使用した結果。成功したかどうか、作成または変更されたオブジェクト、失敗した場合の理由を持つ。

#### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `bool aceptaEnEscena(TipoArchivo tipo)` | そのファイルの種類をシーンにドロップできるかどうかを示す。`Desconocido` と `Proyecto` 以外はすべて可能である。 |
| `bool aceptaEnObjeto(TipoArchivo tipo)` | そのファイルの種類をオブジェクトにドロップできるかどうかを示す。`aceptaEnEscena` と同じ基準を使用する。 |
| `Resultado crearDesdeArchivo(EditorController & editor,const std::string & ruta,const Destino & destino)` | ドロップされたファイルからシーンにオブジェクトを作成する。プレハブはインスタンス化し、それ以外は内容を検証して、ファイル名と対応するコンポーネントを持つオブジェクトを作成し、ドロップ先に配置して、コマンドマネージャーがあれば `CrearObjetoComando` で挿入する。作成されたオブジェクトまたは失敗の理由を含む `Resultado` を返す。 |
| `Resultado aplicarAObjeto(EditorController & editor,GameObject & objeto,const std::string & ruta)` | ドロップされたファイルを既存のオブジェクトに適用する。プレハブは子としてインスタンス化し、それ以外は対応するコンポーネントを設定し、新規であればコマンドマネージャがある場合に `AgregarComponenteComando` で追加する。オブジェクトまたは失敗理由を含む `Resultado` を返す。 |

### [`Scenes/Editor/ArrastreArchivos.cpp`](../../FunshiEngineGL/src/Scenes/Editor/ArrastreArchivos.cpp)

#### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `Resultado fallo(const std::string & mensaje)` | 指定したメッセージを持つ失敗の `Resultado` を返す。 |
| `bool contenidoValido(TipoArchivo tipo,const std::string & ruta,std::string & motivo)` | 何かを作成する前に、ファイルが使用可能であることを検証する。3D モデルは Assimp がインポートできる形式であり、画像は読み込み可能である必要がある。そうでない場合は `motivo` に理由を設定して `false` を返す。 |
| `template<typename T> T * componenteDe(GameObject & objeto,std::unique_ptr<Component> & nuevo)` | オブジェクトの型 `T` のコンポーネントがすでに存在すればそれを返す。なければ新しく作成し、オブジェクトには追加せずに `nuevo` に格納して、そのポインターを返す。 |
| `bool configurar(EditorController & editor,GameObject & objeto,TipoArchivo tipo,const std::string & ruta,std::unique_ptr<Component> & nuevo)` | ファイルの種類に対応するコンポーネントを `ruta` を指すようにオブジェクトに設定する（モデル、スプライト、オーディオ、初期レイヤーを 1 つ持つタイルマップ、パーティクルエミッター、アニメーター、既存のアニメーター上のアニメーショングラフ、HTML インターフェース、または新しいスクリプト）。コンポーネントを作成する必要がある場合は `nuevo` に格納する。種類がサポートされていない場合は `false` を返す。 |
| `void colocar(GameObject * objeto,const Destino & destino)` | ターゲットが位置を持ち、オブジェクトが `Transform` を持つ場合、オブジェクトをターゲットの位置に移動する。 |
| `Resultado instanciarPrefab(EditorController & editor,const std::string & ruta,GameObject * padre,const Destino & destino)` | エディターのプレハブライブラリーから `ruta` のプレハブを `padre` の下にインスタンス化し、出力先に配置する。インスタンス化されたオブジェクトを含む `Resultado` を返す。プレハブを読み込めない場合やインスタンス化できない場合は失敗を返す。 |

### [`Scenes/Editor/DropEscena.h`](../../FunshiEngineGL/src/Scenes/Editor/DropEscena.h)

#### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `void procesar(EditorController & editor,CameraComponent * camara,ListaDE<GameObject * > * objetos,GizmoController * picking,bool modo2D,bool enPanelSceneView=false,bool sobreSceneView=false,float vpX=0.f,float vpY=0.f,float vpW=0.f,float vpH=0.f)` | シーンビュー上でのファイルのドラッグを処理する。カーソルの横にアクションの表示を描画し、ドロップ時には、マウスの下のオブジェクトにスクリプトを追加するか、指定したワールド上の点にオブジェクトを作成して選択する。エディターの別のウィンドウ上でのドラッグは無視する。失敗した場合は `stderr` に報告する。 |

### [`Scenes/Editor/DropEscena.cpp`](../../FunshiEngineGL/src/Scenes/Editor/DropEscena.cpp)

#### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `bool puntoBajoMouse(CameraComponent * camara,bool modo2D,glm::vec3 & punto,bool enPanel,float vpX,float vpY,float vpW,float vpH)` | 2D では平面 Z = 0、3D では Y = 0 とカメラのレイとの交点を求め、マウスの下のワールド位置を `punto` に計算する。交差しない場合はレイ上の固定距離の点を使う。カメラがない場合、領域が空の場合、またはレイを構築できない場合は `false` を返す。 |
| `bool esScript(TipoArchivo tipo)` | ファイルの種類がスクリプト（C++、Java、Rust または Kotlin）であるかどうかを示す。 |

### [`Scenes/Editor/EdicionCanvasComun.h`](../../FunshiEngineGL/src/Scenes/Editor/EdicionCanvasComun.h)

#### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `inline GeometriaUI geometriaDe(const funshi::escena::RectTransformUI & d)` | `RectTransformUI` のシリアライズされたデータ（アンカー、ピボット、位置、サイズ）を `GeometriaUI` に変換する。 |
| `inline void escribir(const GeometriaUI & g,funshi::escena::RectTransformUI & d)` | `GeometriaUI` のピボット、位置、サイズを `RectTransformUI` のデータにコピーする。アンカーは変更しない。 |
| `inline bool iguales(const funshi::escena::RectTransformUI & a,const funshi::escena::RectTransformUI & b)` | 2 つの `RectTransformUI` のアンカー、ピボット、位置、サイズが完全に一致するかどうかを示す。 |
| `inline GameObject * hijoHacia(GameObject * ancestro,GameObject * objeto)` | `objeto` への経路上にある `ancestro` の直接の子を返す。`ancestro` が `objeto` を含まない場合は `nullptr` を返す（最大 256 階層まで走査する）。 |
| `inline GameObject * elegirDelMismoNivel(GameObject * canvas,GameObject * seleccionado,GameObject * arriba)` | `arriba`（マウスの下にある最上位の要素）上のクリックが選択すべき要素を返す。それは選択との共通祖先の子のうち `arriba` へ至るものであり、ボタンのラベルをクリックするとボタンが選択される。 |

### [`Scenes/Editor/EdicionMultiple.h`](../../FunshiEngineGL/src/Scenes/Editor/EdicionMultiple.h)

#### `class EdicionMultiple::Replicador`

メインオブジェクトのコンポーネントに加えられた変更を、選択されている他のオブジェクトに複製する。パネルを描画する前に変数のスナップショットを取り、後で比較して差分を書き込み、書き込みを蓄積して単一の元に戻すコマンドを生成する。

| 関数 | 説明 |
|---|---|
| `void antes(Component & primario,const std::string & clave)` | パネルを描画する前に、キーとメインコンポーネントの変数のスナップショットを保存する。 |
| `std::size_t despues(Component & primario,const std::vector<GameObject * > & otros,const AlEscribir & alEscribir)` | 主コンポーネントの現在の変数をスナップショットと比較し、変更された各変数を他のオブジェクトの同じコンポーネントに書き込んで、元の値と最終的な値を記録し、スナップショットを更新する。変更された変数の数を返す。 |
| `bool hayPendiente() const` | コマンドとして確定されていない複製済みの書き込みがあるかどうかを示す。 |
| `std::unique_ptr<IComando> cerrar(Localizar localizar,AlEscribir alEscribir)` | 保留中の書き込みから適用済みのコマンドを作成し、リストを空にする。このコマンドは元に戻す・やり直す際に識別子でオブジェクトを特定する。書き込みがない場合は `nullptr` を返す。 |
| `void descartar()` | コマンドを作成せずに、保留中の書き込みを破棄する。 |
| `const std::vector<Escritura> & escrituras() const` | 保留中の書き込みのリストを返す。 |

#### `struct EdicionMultiple::Replicador::Escritura`

オブジェクトへの複製された書き込み。オブジェクトの識別子、コンポーネントのキー、変数名、テキストでの元の値と最終値を持つ。

#### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `std::string clave(Component & componente)` | 異なるオブジェクト間で同じコンポーネントを識別するキーを返す。型名であり、`Script` の場合はさらにそのファイルのパスを加える。 |
| `std::string tipoDeClave(const std::string & clave)` | キーに含まれるカタログの型、すなわち最初の `:` より前のテキストを返す（`"Script:ruta"` は `"Script"` になる）。 |
| `Component * buscar(GameObject & objeto,const std::string & clave)` | 指定されたキーを持つオブジェクトの最初のコンポーネントを返す。ない場合は `nullptr` を返す。 |
| `std::vector<std::string> clavesComunes(const std::vector<GameObject * > & objetos)` | すべてのオブジェクトに存在するコンポーネントキーを、最初のオブジェクトに現れる順序で重複なく返す。 |
| `bool tieneVariables(const std::string & clave)` | プロパティのカタログがキーの型に対する変数を知っているか、すなわちその変更を複製できるかどうかを示す。 |
| `Valores leer(Component & componente,const std::string & clave)` | そのコンポーネントについて、カタログの変数の（名前、テキスト値）のペアを返す。その型に変数がない場合は空のリストを返す。 |

### [`Scenes/Editor/EdicionMultiple.cpp`](../../FunshiEngineGL/src/Scenes/Editor/EdicionMultiple.cpp)

#### `class EdicionMultiple::(無名)::ComandoReplica`

複数のオブジェクトに複製された書き込みの集合を適用する元に戻すコマンド。実行時には最終値を書き込み、元に戻す際には元の値を逆順に復元し、オブジェクトは識別子で特定する。

| 関数 | 説明 |
|---|---|
| `ComandoReplica(std::vector<Replicador::Escritura> escrituras,Replicador::Localizar localizar,Replicador::AlEscribir alEscribir)` | コンストラクタ。書き込み、識別子でオブジェクトを特定する関数、各書き込み後に呼び出されるコールバックを保存する。 |
| `void ejecutar() override` | 複製された各書き込みの最終的な値を各オブジェクトに書き込む。 |
| `void deshacer() override` | 複製された各書き込みの元の値を逆順に復元する。 |
| `std::string descripcion() const override` | 履歴用のコマンドの説明 "Editar varios objetos" を返す。 |
| `void aplicar(const Replicador::Escritura & e,const std::string & valor)` | 書き込みの対象オブジェクトを特定し、指定された値を書き込み、書き込みが成功すれば事後コールバックを呼び出す。 |

#### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `template<typename F> void recorrer(GameObject & objeto,F && f)` | オブジェクトのコンポーネントを走査して各コンポーネントで `f` を呼び出し、`f` が `true` を返した時点で停止する。 |
| `bool escribirEn(GameObject & objeto,const std::string & k,const std::string & variable,const std::string & valor)` | プロパティカタログを使って、オブジェクトのキー `k` のコンポーネントの変数 `variable` に `valor` を書き込む。コンポーネントやプロパティが存在しない場合、または書き込みに失敗した場合は `false` を返す。 |

### [`Scenes/Editor/EditorController.h`](../../FunshiEngineGL/src/Scenes/Editor/EditorController.h)

#### `struct PrefabLibraryDeleter`

`.cpp` で定義された `std::unique_ptr<PrefabLibrary>` 用のデリーター。ヘッダーに完全な定義を含めずにポインタを使えるようにする。

| 関数 | 説明 |
|---|---|
| `void operator ()(PrefabLibrary * ptr)` | 指定した `PrefabLibrary` を破棄する。 |

#### `struct GizmoTarget`

ギズモの対象。編集するローカルの `Transform`、それと合成される親コンテキストのグローバル transform、終了時に `RigidBody` を同期する所有者オブジェクトを持つ。同じギズモで、オブジェクトの transform やコライダーなどのコンポーネントのローカルオフセットを編集できる。

#### `class EditorController`

シーンに対するエディタの操作のコントローラ。レジストリも物理ワールドも所有せず、注入によって受け取る。単一・複数選択、ギズモの対象、軸ガイドの唯一の情報源である。オブジェクトの作成、削除、移動、複製、物理の同期を保ったコンポーネントの追加と削除、シーンイベントの発行を行い、コマンドマネージャ、タイルマップと地形のツール、プレハブライブラリを含む。

| 関数 | 説明 |
|---|---|
| `bool proyectoEs2D() const` | 注入された次元プロバイダーに基づき、現在のプロジェクトが 2D かどうかを示す。 |
| `void notificarCambioSeleccion(GameObject * anteriorPrimario)` | 主オブジェクトが変わった場合はギズモの対象と軸ガイドをクリアし、その後、現在の主オブジェクトとともにイベント `ObjectSelected` を発行する。 |
| `void depurarSeleccionSubarbol(GameObject * raizSubarbol)` | 指定したルートとそのすべての子孫を選択から外し、主オブジェクトがその中に含まれていた場合は、残った最後のものを主オブジェクトに選んで変更を通知する。 |
| `EditorController(SceneRegistry * scene,PhysicsEngine * physics=nullptr,EventBus * events=nullptr,AssetManager * assetsManager=nullptr)` | コンストラクタ。注入されたシーンレジストリ、物理エンジン、イベントバス、asset マネージャを保存し、プレハブライブラリを作成する。 |
| `void setScene(SceneRegistry * scene)` | シーンレジストリを変更し、選択とギズモの対象を空にする。 |
| `SceneRegistry * getScene() const` | 関連付けられたシーンレジストリを返す。 |
| `void setDimensionProvider(std::function<DimensionProyecto ()> provider)` | プロジェクトの次元のプロバイダーを注入する。プロバイダーがない場合、コントローラーは 3D とみなし軸を制限しない。 |
| `void setEventBus(EventBus * events)` | シーンの変更が発行されるイベントバスを割り当てる。 |
| `void setAssetManager(AssetManager * assetsManager)` | 作成されるモデルへ伝播するメッシュ assets マネージャーを割り当てる。 |
| `AssetManager * getAssetManager() const` | モデルのデータを必要とするパネルが参照する、メッシュのアセットマネージャーを返す。 |
| `PrefabLibrary * getPrefabLibrary()` | エディターのプレハブライブラリを返す。 |
| `const PrefabLibrary * getPrefabLibrary() const` | エディターのプレハブライブラリを読み取り専用で返す。 |
| `GameObject * createGameObject(std::unique_ptr<GameObject> object,GameObject * parent=nullptr)` | オブジェクトが `Model` を持っていればそれにアセットマネージャーを注入し、オブジェクトを `parent` の下でシーンに挿入して、`ObjectCreated` を発行する。挿入したオブジェクト（非所有ポインター）を返し、シーンがない場合は `nullptr` を返す。 |
| `bool deleteGameObject(GameObject * object)` | `extraerSubarbol` を使って、オブジェクトをそのサブツリー全体とともにシーンから削除し（ルートの場合はシーンを空にする）、子から親に向かってノードを破棄する。オブジェクトがシーンにない場合は `false` を返す。 |
| `bool deleteObjectByID(int id)` | シーンのオブジェクトとルートの中から識別子でオブジェクトを検索し、`deleteGameObject` で削除する。見つからない場合や削除できない場合は `false` を返す。 |
| `bool reparentGameObject(GameObject * object,GameObject * parent)` | シーン内でオブジェクトの親を変更し、変わった場合はポーズを保つよう物理ボディを再構築して `ObjectReparented` を発行する。親が変わった場合は `true` を返す。 |
| `GameObject * duplicarObjeto(GameObject * original,GameObject * parent)` | オブジェクトとそのサブツリーを一意な名前で `parent`（またはルート）の子としてディープコピーし、各コピーを挿入して、`RigidBody` を持つものの物理ボディを再構築する。ルートのコピーを返し、元のオブジェクトが無効な場合やシーンのルートである場合は `nullptr` を返す。 |
| `std::vector<std::unique_ptr<GameObject>> extraerSubarbol(GameObject * object)` | 元に戻す際に復元できるよう、オブジェクトのサブツリーを破棄せずに取り出す。その物体を物理ワールドから取り除き、選択とギズモのターゲットを整理し、レジストリから外して、各オブジェクトについて `ObjectDeleted` を発行する。取り出したノードを返し、オブジェクトが無効な場合やルートの場合は空のリストを返す。 |
| `GameObject * restaurarSubarbol(std::vector<std::unique_ptr<GameObject>> nodos,GameObject * parent)` | 取り出したサブツリーを `parent`（null の場合やシーンにない場合はルート）の下に復元し、その物理ボディを再登録して `ObjectCreated` を発行する。復元したルートを返し、失敗した場合は `nullptr` を返す。 |
| `void clearScene()` | すべてのオブジェクトの物体を物理ワールドから取り除き、シーン、選択、ギズモのターゲットを空にして、`SceneCleared` と空の選択を発行する。 |
| `bool addComponent(GameObject * object,std::unique_ptr<Component> component)` | コンポーネントカタログが許可する場合にオブジェクトにコンポーネントを追加する。モデルに asset マネージャを注入し、2D プロジェクトでは `RigidBody` を平面に制限して物理に登録し、オブジェクトを変更済みとしてマークし、`ComponentStructureChanged` を発行する。追加できなかった場合は `false` を返す。 |
| `bool removeComponent(GameObject * object,Component * component)` | `extraerComponente` を使ってオブジェクトからコンポーネントを取り外して破棄する。オブジェクトに存在していた場合は `true` を返す。 |
| `std::unique_ptr<Component> extraerComponente(GameObject * object,Component * component)` | 元に戻すために、オブジェクトからコンポーネントを破棄せずに取り出す。その前に、ギズモのターゲットがそれを指していればクリアし、オブジェクトの `RigidBody` からコライダーを切り離し、影響を受ける物体を物理ワールドから取り除く。`ComponentStructureChanged` を発行する。取り出したコンポーネントを返し、存在しなかった場合は `nullptr` を返す。 |
| `bool aplicarBytesComponente(GameObject * object,Component * target,const std::vector<char> & bytes)` | コンポーネントのクリップボードのバイナリスナップショットをオブジェクトの既存のコンポーネントに適用する。その前に `RigidBody` を物理ワールドから取り外し、その後、型に応じて物理、コライダー、transform、タイルマップを同期する。適用に成功した場合は `true` を返す。 |
| `void registerSceneRigidBodies()` | ルートを含むシーン内のすべてのオブジェクトを走査し、`RigidBody` を持つものについてボディを再構築して物理ワールドに登録する。シーンのロード後に使用する。 |
| `void refreshRigidBody(GameObject * object)` | オブジェクトの物理ボディを再構築する。キャッシュされた衝突形状を無効化し、該当する場合は 2D の制約を適用し、古いボディをワールドから取り除いて、新しいボディを作成して再度追加する。オブジェクトが `RigidBody` を持たない場合は何もしない。 |
| `void sincronizarTerrenos(ListaDE<GameObject * > * objetos)` | リスト内の地形のコリジョンを最新にする。領域が変わった場合はボディをワールドに再登録し、全体が変わった場合は再構築する。1 フレームに 1 回呼び出される。自分のシーンの線形ビューを受け取ったときは、レジストリの `TerrenoCollider` のビューを走査する。 |
| `void sincronizarTilemaps(ListaDE<GameObject * > * objetos)` | リスト内のオブジェクトのうち、`TilemapCollider` がセル、レイヤー、またはコリジョン形状の変更を報告したものの物理ボディを再構築する。プロセス内に生存中の `TilemapCollider` がなければ、リストを走査せずに戻る。自分のシーンの線形ビューを受け取ったときは、レジストリの `TilemapCollider` のビューを走査する。 |
| `GameObject * getSelectedObject() const` | 選択の主オブジェクトを返す。選択がない場合は `nullptr` を返す。 |
| `const std::vector<GameObject * > & getSeleccion() const` | 複数選択を順序どおりに返す。主オブジェクトが存在する場合はそれも含む。 |
| `std::size_t cantidadSeleccion() const` | 選択されたオブジェクトの数を返す。 |
| `bool estaSeleccionado(const GameObject * object) const` | オブジェクトが選択に含まれているかどうかを示す。 |
| `void selectObject(GameObject * object)` | 指定されたオブジェクトのみを選択し（`nullptr` の場合は選択を空にする）、変更を通知する。シーンに属さないオブジェクトは無視する。 |
| `void agregarASeleccion(GameObject * object)` | オブジェクトを複数選択に追加してメインにし、ルートが含まれていれば取り除く。オブジェクトがルートの場合はそれだけを選択する。シーンにないオブジェクトは無視する。 |
| `void quitarDeSeleccion(GameObject * object)` | オブジェクトを選択から取り除き、それが主オブジェクトであった場合は残っている最後のものを主オブジェクトにする。オブジェクトが選択されていた場合にのみ変更を通知する。 |
| `void alternarSeleccion(GameObject * object)` | オブジェクトがすでに選択に含まれていれば取り除き、そうでなければ追加する。 |
| `void seleccionarLista(const std::vector<GameObject * > & objetos,GameObject * primario=nullptr)` | ルートとシーン外のオブジェクトを除いたリスト内の有効なオブジェクトで選択を置き換え、`primario` が含まれていればそれを、含まれていなければ最後のものをプライマリとし、変更を通知する。 |
| `std::vector<GameObject * > seleccionSinDescendientes() const` | 一括操作を適用するため、ルート、シーン外のオブジェクト、および祖先も選択されているオブジェクトを除いた選択を返す。 |
| `void clearSelection()` | 選択を空にする。 |
| `void setGizmoTarget(const GizmoTarget & target)` | 選択中のオブジェクトの transform の代わりにギズモが編集すべき transform を設定する。 |
| `void clearGizmoTarget()` | ギズモのターゲットを空にリセットする。 |
| `bool hasGizmoTarget() const` | ローカル Transform を持つ外部のギズモ対象があるかどうかを示す。 |
| `const GizmoTarget & getGizmoTarget() const` | 現在のギズモのターゲットを返す。 |
| `int getGuiaEje() const` | アクティブなガイドの軸（0 = X、1 = Y、2 = Z）を返す。ガイドがない場合は -1 を返す。 |
| `bool hayGuiaEje() const` | アクティブな軸ガイドがあるかどうかを示す。 |
| `void setGuiaEje(int eje)` | 指定された軸ガイドを設定する。0〜2 の範囲外の値は無効化する。 |
| `void alternarGuiaEje(int eje)` | 指定された軸のガイドを有効にし、すでにその軸であれば無効にする。0 から 2 の範囲外の値は無視する。 |
| `void clearGuiaEje()` | 軸ガイドを無効にする。 |
| `GestorComandos * getGestorComandos()` | エディターの元に戻す・やり直すのコマンドマネージャーを返す。 |
| `HerramientaTilemap & getHerramientaTilemap()` | タイルマップのパネルとシーンが共有するタイルマップのペイントツールを返す。 |
| `HerramientaTerreno & getHerramientaTerreno()` | 地形のパネルとシーンが共有する地形ブラシのツールを返す。 |
| `ModoViewport getModoViewport() const` | ビューポートの現在のモードを返す。 |
| `void setModoViewport(ModoViewport modo)` | viewport のモードを変更する。 |
| `void retenerFoco()` | このフレームでインスペクターのパネルがフォーカスを保持していることをマークし、シーンでのクリックで選択が変わらないようにする。 |
| `bool tomarFocoRetenido()` | このフレームでいずれかのパネルがフォーカスを保持したかを返し、その通知を消費する。 |
| `std::string deshacer()` | 最後のコマンドを元に戻し、その説明を返す。元に戻すものがなかった場合は空文字列を返す。 |
| `std::string rehacer()` | 最後に元に戻したコマンドをやり直し、その説明を返す。やり直すものがなかった場合は空文字列を返す。 |
| `bool puedeDeshacer() const` | 元に戻せるコマンドがあるかどうかを示す。 |
| `bool puedeRehacer() const` | やり直せるコマンドがあるかどうかを示す。 |

### [`Scenes/Editor/EditorController.cpp`](../../FunshiEngineGL/src/Scenes/Editor/EditorController.cpp)

#### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `void cuerposDeSubarbol(GameObject * raiz,std::vector<RigidBody * > & salida)` | ルートとそのすべての子孫の `RigidBody` を `salida` に追加する。 |
| `void objetosDeSubarbol(GameObject * raiz,std::vector<GameObject * > & salida)` | ルートから始めて、サブツリーのオブジェクトを前順で `salida` に追加する。 |
| `bool estaDentro(GameObject * nodo,GameObject * ancestro)` | `ancestro` が `nodo` の厳密な祖先であるかどうかを示す。 |

### [`Scenes/Editor/EditorControllerSeleccion.cpp`](../../FunshiEngineGL/src/Scenes/Editor/EditorControllerSeleccion.cpp)

#### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `bool esDescendienteDe(const GameObject * nodo,const GameObject * ancestro)` | 階層内で `ancestro` が `nodo` の厳密な祖先であるかどうかを示す。 |

### [`Scenes/Editor/GizmoController.h`](../../FunshiEngineGL/src/Scenes/Editor/GizmoController.h)

#### `class GizmoController`

ImGuizmo 上のエディタの変形ギズモのコントローラ。各フレームでシーンに対するピッキングによるクリック選択を処理し、エディタがアクティブなときは対応する対象（外部の対象、タイルマップのレイヤー、コライダー、オブジェクトの transform）上にギズモを描画・操作し、ドラッグごとに `TransformComando` を記録して終了時に物理を同期する。

| 関数 | 説明 |
|---|---|
| `void tomarFotoTransform(Transform * t,EstadoTransform & destino) const` | transform の現在の位置、回転、スケールを `destino` にコピーする。`t` が null の場合は何もしない。 |
| `static bool transformDistinguible(const EstadoTransform & a,const EstadoTransform & b)` | 2 つの transform のスナップショットが、いずれかの成分で許容誤差 1e-4 を超えて異なるかを示す。 |
| `GizmoController(EditorController * controlador,SceneRegistry * registro,SceneSelectedInterface * seleccion)` | コンストラクタ。注入されたエディタのコントローラ、シーンレジストリ、選択インターフェースを保存する。 |
| `~GizmoController()` | デフォルトのデストラクター。進行中のドラッグコマンドを完全な型で破棄するために `.cpp` で定義されている。 |
| `void setGizmoOperation(OperacionGizmo operation)` | ギズモの操作（移動、回転、スケール、またはなし）を変更する。 |
| `void setProveedorAtajos(std::function<const MapaAtajosEditor * ()> proveedor)` | 複数選択の修飾キーを認識するために使う、エディターのショートカットマップを返す関数を割り当てる。 |
| `OperacionGizmo getGizmoOperation() const` | ギズモの現在の操作を返す。 |
| `void setGizmoGlobal(bool global)` | ギズモがワールドのグローバル軸（`true`）とオブジェクトのローカル軸（`false`）のどちらを使うかを選択する。 |
| `void setViewportRect(float x,float y,float w,float h,bool enPanel,bool hovered,ImDrawList * drawList=nullptr)` | アクティブな viewport の矩形、それがパネル内にあるかどうか、マウスがその上にあるかどうか、およびギズモを描画する描画リストを保存する。 |
| `bool isGizmoGlobal() const` | ギズモがグローバル軸を使っているかどうかを示す。 |
| `bool isCapturingInput() const` | ポインターがギズモの上にあるかドラッグ中であるために、このフレームでギズモがマウスをキャプチャしているかどうかを示す。 |
| `bool gizmoInUse() const` | ギズモが現在ドラッグ中かどうかを示す。 |
| `void setCambioSeleccionBloqueado(bool bloqueado)` | パネルがフォーカスを保持している間などに、シーンでのクリックによる選択変更をロックまたはロック解除する。 |
| `void procesarSeleccion(ImGuiIO & io,CameraComponent * camara,ListaDE<GameObject * > * objetos)` | フレームのために ImGuizmo を準備し（矩形、正投影、描画リスト、有効化）、シーン上のクリックを解決する。マウスの下のオブジェクトを選択するか、複数選択の修飾キーでその選択を切り替えるか、空の領域をクリックした場合は選択を空にする。選択がロックされている場合、ポップアップが開いている場合、またはギズモがマウスをキャプチャしている場合は選択を変更しない。 |
| `void seleccionarEnPosicion(float mouseX,float mouseY,bool conShift,CameraComponent * camara,ListaDE<GameObject * > * objetos)` | 指定された位置の下にあるオブジェクトを選択する（`conShift` の場合は切り替える）。何もなく Shift も押されていない場合は選択を空にする。操作が `Ninguna` だった場合は移動に切り替える。たとえばスクロールモードでの遅延クリックに使用する。 |
| `void apagar()` | 現在のフレームでギズモを無効にする。 |
| `void dibujarYRastrear(ImGuiIO & io,CameraComponent * camara,bool modo2D)` | 優先度が最も高いターゲット上でギズモを描画・操作する。軸ガイドを単一軸の平行移動として適用し、2D では回転を Z に制限し、操作前にスケールを取り除いて後で戻し、有限でない行列を破棄し、結果をローカル transform に書き込み、変更があれば離したときに `TransformComando` を記録して、子のものも含め物理ボディを同期する。 |
| `GameObject * pickObject(float mouseX,float mouseY,CameraComponent * camara,ListaDE<GameObject * > * objetos)` | 画面上の位置からレイを飛ばし、ローカルバウンディングボックス（モデル、スプライト、コライダーのもの、またはデフォルトでは単位立方体）が交差する最も近いオブジェクトを返す。ない場合は `nullptr` を返す。 |
| `bool * direccionGizmoGlobal()` | エディターのメニューが直接変更する、グローバル軸のインジケーターへのポインターを返す。 |

#### `struct GizmoController::EstadoTransform`

ギズモのドラッグの開始時と終了時に取得される、transform の位置・回転・スケールのスナップショット。

### [`Scenes/Editor/GizmoControllerDetalle.h`](../../FunshiEngineGL/src/Scenes/Editor/GizmoControllerDetalle.h)

#### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `static bool matrizNoFinita(glm::mat4 m)` | 4×4 行列に有限でない要素（NaN または無限大）があるかどうかを示す。 |
| `static bool intersectRayAABB(const glm::vec3 & rayOrigin,const glm::vec3 & rayDir,const glm::vec3 & boxMin,const glm::vec3 & boxMax,float & tHit)` | スラブ法でレイと軸平行ボックスの交差を計算する。交差しない場合や交点が原点の後方にある場合は `false` を返す。交差する場合は進入距離を `tHit` に書き込む（原点が内部にある場合は 0）。 |

### [`Scenes/Editor/HerramientaCanvas.h`](../../FunshiEngineGL/src/Scenes/Editor/HerramientaCanvas.h)

#### `struct PantallaCanvasEditor`

シーンビュー内の Canvas の画面の配置。`fija` が `true`（電話シミュレータ）の場合は指定された位置、スケール、サイズを使用し、そうでない場合はツールが Canvas の基準解像度をビューに収める。

#### `class HerramientaCanvas`

シーンビュー上でのスクリーンモードの Canvas 編集ツール。ゲームで表示されるとおりのインターフェースを伴う画面の枠を表示し、クリックによる要素の選択（選択と同じ階層の要素を選び、ダブルクリックで子に入る）、移動、ハンドルによるサイズ変更、ピボットの変更ができる。各ドラッグは `AjustarRectUIComando` として記録される。

| 関数 | 説明 |
|---|---|
| `bool procesar(EditorController & editor,SceneRegistry * registro,const VistaEscena & vista,const PantallaCanvasEditor & pantalla)` | シーンのクリック選択の前にマウスを処理する。進行中のドラッグ（移動、ハンドル、ピボット）を新しいジオメトリーを書き込みながら継続し、離すと終了する。クリックで選択要素のピボットまたはハンドルのドラッグを開始し、ダブルクリックで子に入り、別の要素または Canvas 自体を選択する。このフレームのマウスがツールに属する場合は `true` を返す。 |
| `void dibujar(ImDrawList * dibujo,UIRenderer * renderer,GameObject * seleccionado,const VistaEscena & vista,const PantallaCanvasEditor & pantalla,const float acento[4])` | ビュー上に、画面の枠（シミュレーターがない場合はベールと解像度のラベル付き）、ゲーム内と同じようにレンダリングしたインターフェース、各要素の輪郭、および選択中の要素についてはアクセントカラーでその矩形、ハンドル、アンカー、ピボットを描画し、マウスの下にあるものに応じてカーソルを調整する。 |
| `static bool mostrarTodoEnRaiz(const GameObject * seleccionado,const GameObject * raiz)` | すべてのインターフェースを合成したビューを表示すべきかどうかを示す。これは選択されたオブジェクトがシーンのルートである場合に該当する。 |
| `void dibujarEscenaCompleta(ImDrawList * dibujo,UIRenderer * renderer,ListaDE<GameObject * > * objetos,const VistaEscena & vista,const PantallaCanvasEditor & pantalla)` | シーンビューの上に、ベールやハンドルなしで、スクリーンモードのすべての Canvas とシーンのグラフィカルインターフェースのアクティブなレイヤーを、画面またはシミュレーターの領域内に重ねて描画する。 |
| `bool activa() const` | 編集中の Canvas があるかどうかを示す。ある場合、3D ギズモはその要素には使用されない。 |
| `void reiniciar()` | 編集中の Canvas を破棄し、進行中のドラッグを記録せずにキャンセルする。 |
| `void preparar(GameObject * seleccionado,const VistaEscena & vista,const PantallaCanvasEditor & pantalla)` | 選択されたオブジェクトがスクリーンモードの Canvas に属する場合はそのルート Canvas を特定し、表示する枠（シミュレーターの枠、またはビューに収めた基準解像度）、Canvas のスケール、その要素の矩形を計算する。 |
| `const RecolectorCanvas::ElementoCanvas * elementoDe(const GameObject * objeto) const` | 指定したオブジェクトに対応する、解決済みの Canvas の要素を返す。ない場合は `nullptr` を返す。 |
| `void terminarArrastre(EditorController & editor,SceneRegistry * registro)` | 進行中のドラッグを終了し、`RectTransformUI` のデータが開始時から変わっていれば、初期値と最終値を伴う `AjustarRectUIComando` を実行する。 |

#### `enum HerramientaCanvas::Arrastre`

Canvas ツールで実行中のドラッグの種類：`Nada`、`Mover`、`Asa` または `Pivote`。

### [`Scenes/Editor/HerramientaCanvas.cpp`](../../FunshiEngineGL/src/Scenes/Editor/HerramientaCanvas.cpp)

#### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `float lado(float inicio,float largo,int cual)` | ハンドルの一辺のビュー上の座標を返す。`cual` が負の場合は `inicio`、正の場合は `inicio + largo`、0 の場合は中点である。 |
| `ImGuiMouseCursor cursorDe(LadosAsaUI lados)` | ハンドルに対応する ImGui のリサイズカーソルを返す。動かす辺に応じて、垂直、水平、または斜めである。 |
| `ImU32 colorAcento(const float c[4],float alfa)` | 指定した RGBA カラーを `ImU32` に変換し、そのアルファに `alfa` を掛ける。 |

### [`Scenes/Editor/HerramientaCanvas3D.h`](../../FunshiEngineGL/src/Scenes/Editor/HerramientaCanvas3D.h)

#### `class HerramientaCanvas3D`

3D シーン内でのカメラモードとワールドモードの Canvas 編集ツール。クリックすると、ヒットした最も近い Canvas でマウスの下にある要素（スクリーンモードと同じ階層規則）を、空の領域であれば Canvas を選択する。選択した要素をドラッグすると Canvas の平面上で移動し、変更を元に戻す履歴に記録する。

| 関数 | 説明 |
|---|---|
| `bool procesar(EditorController & editor,SceneRegistry * registro,const VistaEscena & vista,CameraComponent * camaraEditor,ListaDE<GameObject * > * objetos,GameObject * camaraJuego)` | シーンのクリック選択の前にマウスを処理する。ドラッグ中は Canvas の平面上で要素を移動し、離すと終了する。クリックではレイが交差する Canvas を探し、対応する要素または Canvas を選んで選択し、ドラッグを開始する。このフレームのマウスがツールに属する場合は `true` を返す。 |
| `void reiniciar()` | 進行中のドラッグを記録せずにキャンセルする。 |
| `bool rayo(const VistaEscena & vista,CameraComponent * camara,glm::vec3 & origen,glm::vec3 & direccion) const` | エディターのカメラとシーンビューから、ワールド座標でのマウスのレイを計算する。カメラがない場合、ビューが無効な場合、またはレイを構築できない場合は `false` を返す。 |
| `void terminarArrastre(EditorController & editor,SceneRegistry * registro)` | 進行中のドラッグを終了し、`RectTransformUI` のデータが変わっていれば、初期値と最終値を伴う `AjustarRectUIComando` を実行する。 |

### [`Scenes/Editor/HerramientaCanvas3D.cpp`](../../FunshiEngineGL/src/Scenes/Editor/HerramientaCanvas3D.cpp)

#### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `bool pixelEnPlano(const PlanoCanvas & plano,const glm::vec3 & origen,const glm::vec3 & direccion,float & x,float & y)` | レイと Canvas の平面との交点を求め、矩形の外であっても対応する Canvas のピクセルを `x` と `y` に書き込む。レイが平面と交差しない場合は `false` を返す。 |

### [`Scenes/Editor/HerramientaTerreno.h`](../../FunshiEngineGL/src/Scenes/Editor/HerramientaTerreno.h)

#### `class HerramientaTerreno`

シーン内の地形ブラシツール。選択されたオブジェクトの Terreno パネルが展開され、ブラシが選択されている間アクティブになる。マウスのレイを地形のローカル空間に変換し、クリックを押し続けている間ブラシを適用し（Shift でモードを反転、Fijar で Ctrl + クリックすると高さを取得、`[` と `]` で半径を変更、Esc でブラシを解除）、各ストロークを元に戻すコマンドとして記録する。

| 関数 | 説明 |
|---|---|
| `bool activa() const` | 最後に処理したフレームでツールがアクティブだったかどうかを示す。 |
| `void marcarPanelAbierto()` | 地形パネルがこのフレームで描画されたことをマークする。インスペクターが毎フレーム呼び出す。 |
| `bool hayPincel() const` | ブラシが選択されているかどうかを示す。 |
| `void elegir(ModoPincelTerreno modo)` | 指定したブラシモードを選択し、ブラシを有効にする。 |
| `void soltar()` | ブラシを離し、ツールを無効にする。 |
| `OpcionesPincelTerreno & opciones()` | 変更用にブラシのオプション（モード、半径、レイヤー、高さなど）を返す。 |
| `const OpcionesPincelTerreno & opciones() const` | ブラシのオプションを読み取り専用で返す。 |
| `bool procesar(CameraComponent * camara,GameObject * seleccionado,SceneRegistry * escena,GestorComandos * comandos,Rendering::TerrenoRenderer * renderer,const VistaEscena & vista)` | ツールの 1 フレームを処理する。アクティブかどうかを判定し、オブジェクトが変わった場合はストロークを終了し、キー入力を処理し、ストローク開始時点の地形に対してレイの交点を求め、レンダラーにブラシのリングを表示して、クリックが押されている間ブラシを適用する。マウスを消費した場合は `true` を返し、シーンがピッキングやギズモの移動を行わないようにする。 |
| `void terminarTrazo(GameObject * objeto,SceneRegistry * escena,GestorComandos * comandos)` | 進行中のストロークを終了し、変更が生じた場合は結果として生じた高さとペイントの変更を伴う `PincelTerrenoComando` を実行する。オブジェクトが地形を持たない場合はストロークをキャンセルする。 |

### [`Scenes/Editor/HerramientaTerreno.cpp`](../../FunshiEngineGL/src/Scenes/Editor/HerramientaTerreno.cpp)

#### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `bool rayoLocal(CameraComponent * camara,GameObject * objeto,const VistaEscena & vistaEscena,Rayo & salida)` | ビューの角からマウスを数え、そのアスペクト比を使って、オブジェクトのローカル空間でのマウスのレイを計算する。方向は正規化しない。カメラまたは Transform がない場合、ビューが無効な場合、または方向がゼロの場合は `false` を返す。 |
| `ModoPincelTerreno invertido(ModoPincelTerreno modo)` | 逆のブラシモード（上げると下げる、くぼみと埋め）を返す。その他のモードはそのまま返す。 |
| `glm::vec3 colorAnillo(const Terreno & terreno,const OpcionesPincelTerreno & o)` | モードに応じたブラシのリングの色を返す。ペイント時は選択したレイヤーの色、穴あけ、埋め戻し、下げ、その他のモードには固定色を使う。 |

### [`Scenes/Editor/HerramientaTilemap.h`](../../FunshiEngineGL/src/Scenes/Editor/HerramientaTilemap.h)

#### `class HerramientaTilemap`

ブラシ、消しゴム、塗りつぶし、矩形の各モードと、Shift によるセルの矩形選択を備えたシーン内のタイルマップのペイントツール。マウスのレイをローカル空間でレイヤーの Z = 0 平面と交差させ、各ストロークと選択範囲の消去を `PintarTilesComando` として記録する。その状態はインスペクタのパネルとシーンが `EditorController` を通じて共有する。

| 関数 | 説明 |
|---|---|
| `bool activa() const` | 最後に処理したフレームでツールがアクティブだったかどうかを示す。 |
| `void marcarPanelAbierto()` | タイルマップパネルがこのフレームで描画されたことをマークする。インスペクターが毎フレーム呼び出す。 |
| `void pausar()` | ツールを一時停止する。ツールを無効にし、セルの選択を解除して、進行中のストロークを記録せずに破棄する。 |
| `void retomar()` | 一時停止後にツールを再開する。 |
| `bool pausado() const` | ツールが一時停止中かどうかを示す。 |
| `bool haySeleccion() const` | セルの矩形選択があるかどうかを示す。 |
| `void limpiarSeleccion()` | セルの選択を解除する。 |
| `void setSeleccion(CeldaTilemap a,CeldaTilemap b)` | セル `a` と `b` の間の矩形選択を設定する。 |
| `bool borrarSeleccion(GameObject * objeto,SceneRegistry * escena,GestorComandos * comandos)` | アクティブなレイヤーで選択範囲のタイルを単一の `PintarTilesComando` として消去し、選択を解除する。選択、タイルマップ、コマンドマネージャのいずれかがない場合、または消去するタイルがなかった場合は `false` を返す。 |
| `Modo modo() const` | ツールの現在のモードを返す。 |
| `void setModo(Modo valor)` | ツールのモードを変更する。 |
| `std::uint32_t tile() const` | ペイントに使うタイルの識別子を返す。 |
| `void setTile(std::uint32_t valor)` | ペイントに使うタイルの識別子を変更する。 |
| `int capa() const` | アクティブなレイヤーのインデックスを返す。 |
| `void setCapa(int valor)` | アクティブなレイヤーを変更する。負の値は 0 に変換する。 |
| `bool procesar(CameraComponent * camara,GameObject * seleccionado,SceneRegistry * escena,GestorComandos * comandos,const VistaEscena & vista,ImDrawList * drawList=nullptr)` | ツールの 1 フレームを処理する。アクティブなレイヤーの領域を強調表示し、アクティブかどうか（パネルが開いていて、一時停止しておらず、レイヤーのギズモがない）を判定し、Esc、Shift による選択、モードに応じた塗りを処理して、ストロークの変更を蓄積し、離したときに矩形を適用する。マウスを消費した場合は `true` を返す。 |
| `void terminarTrazo(GameObject * objeto,SceneRegistry * escena,GestorComandos * comandos)` | ストロークを終了し、変更がある場合は指定されたオブジェクトに対してそれらを伴う `PintarTilesComando` を実行する。その後ストロークを空にする。 |
| `void cortarTrazo()` | コマンドを記録せずに、進行中のストロークと選択を破棄する。 |

#### `enum HerramientaTilemap::Modo`

タイルマップツールのモード：`Pincel`、`Borrador`、`Relleno` または `Rectangulo`。

### [`Scenes/Editor/HerramientaTilemap.cpp`](../../FunshiEngineGL/src/Scenes/Editor/HerramientaTilemap.cpp)

#### `struct (無名)::Matrices`

シーン内でタイルマップをペイントするための行列とデータ。投影×ビュー、レイヤーのモデル行列、ローカル空間でのマウスのレイ、レイが有効かどうか、シーンビューを持つ。

#### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `bool calcular(CameraComponent * camara,GameObject * objeto,const Tilemap * tilemap,int indiceCapa,const VistaEscena & vistaEscena,Matrices & m)` | 投影×ビューの行列、レイヤーの行列と合成したオブジェクトのモデル行列、正規化されたローカル空間でのマウスのレイを `m` に計算する。カメラまたは transform が欠けている場合、あるいはビューが無効な場合は `false` を返す。レイのみが失敗した場合は、レイを無効としてマークして `true` を返す。 |
| `bool aPantalla(const Matrices & m,glm::vec3 local,ImVec2 & salida)` | レイヤーのローカルな点をビュー内の画面座標に投影する。点がカメラの後ろにある場合は `false` を返す。 |
| `void dibujarCeldas(const Matrices & m,ImDrawList * lista,int x0,int y0,int x1,int y1,ImU32 color,float grosor)` | レイヤーのセル矩形 [`x0`, `x1`] × [`y0`, `y1`] の輪郭を、指定した色と太さでビューに切り抜いて描画する。 |
| `void dibujarAreaCapa(const Matrices & m,ImDrawList * lista,const CapaTilemap & capa,bool gizmoActivo)` | アクティブなレイヤーの矩形全体を、柔らかい塗りつぶし、画面上のサイズに応じて刻みが変わるグリッド、強調された枠線、隅のラベルでハイライトし、ビューに切り抜く。 |

### [`Scenes/Editor/MenuContextualViewportGUI.h`](../../FunshiEngineGL/src/Scenes/Editor/MenuContextualViewportGUI.h)

#### `struct MenuContextualViewportGUI::Contexto`

ビューポートのコンテキストメニューが必要とするデータ。GUI マネージャ、エディタのコントローラ、シーンレジストリ、ゲームモードかどうか、メニューがアクティブ・カメラウィンドウが開いている・メニューのオープンが要求されたことを示すフラグへのポインタ、開く位置、シンプルなオブジェクトまたはカメラを作成するためのコールバックを持つ。

#### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `void dibujar(const Contexto & ctx)` | 指定した位置にビューポートのコンテキストメニューを開いて描画する。単純なオブジェクト、カメラ、インターフェース要素の作成、イベントを発行することによるエディターのパネル（mod のものを含む）の表示・非表示、パネルの復元、インターフェースの表示・非表示である。ゲームモードの場合やデータが欠けている場合は何もしない。 |

### [`Scenes/Editor/ModoViewport.h`](../../FunshiEngineGL/src/Scenes/Editor/ModoViewport.h)

#### `enum ModoViewport`

シーンのビューポート上での左クリックのインタラクションモード：`Seleccion`（選択またはギズモの操作）または `Pan`（ドラッグでカメラを移動）。

#### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `inline bool esPan(ModoViewport modo)` | ビューポートのモードが `Pan` であるかどうかを示す。 |
| `inline bool superoUmbralArrastre(float acumuladoPx)` | マウスの累積移動量が有限であり、ピクセル単位のドラッグしきい値に達しているかを示す。 |
| `inline void desplazamientoMundo(float dxPx,float dyPx,bool ortografica,float orthoSize,float altoViewportPx,float sensibilidadMovimiento,float & outDerecha,float & outArriba)` | ピクセル単位のマウスの移動量を、逆方向のカメラの移動量（右、上）に変換する。正射影では正射影サイズとビューポートの高さに応じて、透視投影では移動感度に応じてスケーリングする。入力が有限でない場合は 0 を返す。 |

### [`Scenes/Editor/OpcionesVistaEscena.h`](../../FunshiEngineGL/src/Scenes/Editor/OpcionesVistaEscena.h)

#### `struct OpcionesVistaEscena`

シーンビューのバーのオプション。シェーディングまたはワイヤーフレームの描画、グリッド、ギズモ（矢印、軸ガイド、マーカー）、パフォーマンス統計のボックスを持つ。

#### `struct AyudasVistaEscena`

ビューのオプションに応じてメインパスが描画するエディタの補助表示：グリッド、ギズモ、ワイヤーフレーム表示。

#### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `inline AyudasVistaEscena resolverAyudasVistaEscena(const OpcionesVistaEscena & opciones,bool modoJuego,bool mallaDisponible)` | ビューのオプションから描画する補助表示を計算する。ゲームモードではすべて無効になり、メッシュビューはバックエンドがエッジを描画できる場合にのみ有効になる。 |

### [`Scenes/Editor/OperacionGizmo.h`](../../FunshiEngineGL/src/Scenes/Editor/OperacionGizmo.h)

#### `enum OperacionGizmo`

ImGuizmo のマスクと同じ値を持つギズモの操作で、設定に永続化される：`Ninguna`、`Trasladar`、`Rotar`、`Escalar`、`Universal`。

#### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `OperacionGizmo operacionDesdeNumero(int valor)` | 永続化された番号を `OperacionGizmo` に変換する。不明な値の場合は `Trasladar` を返す。 |
| `int numeroDeOperacion(OperacionGizmo operacion)` | ギズモの操作の永続化された番号を返す。 |

### [`Scenes/Editor/RastreadorCambiosEscena.h`](../../FunshiEngineGL/src/Scenes/Editor/RastreadorCambiosEscena.h)

#### `class RastreadorCambiosEscena`

シーンの変更を追跡するエディタ専用のサブシステム。イベントバスを購読して未保存の変更やシミュレーション中の編集をマークし、ディスク上のシーンファイルを監視して外部の変更を検出し、読み込み中に追跡を停止する RAII ガードを提供する。

| 関数 | 説明 |
|---|---|
| `static GuardCarga guardCargaDe(RastreadorCambiosEscena * rastreador)` | 指定したトラッカーのフラグに対するロードガードを返す。null の場合は何もしないガードを返す。 |
| `RastreadorCambiosEscena(EventBus & events,std::function<bool ()> enSimulacion,std::function<bool ()> enModoJuego)` | コンストラクタ。ファイル監視器を作成し、イベントバスを購読して、コンポーネントの作成・削除・移動・変更によってシーンを未保存の変更ありとしてマークするか、ゲームモード以外のシミュレーション中であればデバッグ中に編集されたものとしてマークする。読み込み中のイベントは無視する。 |
| `~RastreadorCambiosEscena()` | デストラクター。イベントバスの購読をキャンセルし、監視機構の変更フラグをクリアする。 |
| `GuardCarga guardCarga()` | 自身のフラグに対するロードガードを返す。 |
| `VigilanteEscenaExterna * vigilante()` | シーンの外部変更の監視機構を返す。 |
| `const VigilanteEscenaExterna * vigilante() const` | シーンの外部変更の監視機構を読み取り専用で返す。 |
| `bool actualizarFrame(float dt,bool enSimulacion,bool gizmoEnUso,std::size_t tamUndo,SceneRegistry * registry,ListaDE<GameObject * > * objetos)` | フレームごとに 1 回、変更（使用中のギズモ、元に戻す履歴のサイズの変化、マークされたオブジェクト）があるかどうかを評価し、シミュレーションの有無に応じて未保存の変更またはデバッグ中の編集として記録し、ディスクの監視器を照会する。シーンを直ちに再読み込みする必要がある場合は `true` を返す。シミュレーション中は再読み込みを後で行うようマークしておく。 |
| `void configurarDisco(const std::string & directorioMemory,const std::string & rutaEscenaTxt,const std::string & directorioEscena)` | 監視機構が監視するパス（`Memory` フォルダ、シーンファイルとそのフォルダ）を設定し、未保存の変更と外部再読み込みのマークをリセットする。 |
| `void registrarGuardado(std::size_t tamUndo)` | シーンが保存されたことを記録する。未保存の変更をクリアし、ディスクを同期済みとしてマークし、外部リロードのマークと編集マークを取り消し、履歴の現在のサイズを保存する。 |
| `void registrarCarga(std::size_t tamUndo)` | シーンがロードされたことを記録する。編集マークをクリアし、履歴の現在のサイズを保存する。 |
| `void registrarRecarga()` | シーンがディスクから再ロードされたことを記録する。未保存の変更をクリアし、ディスクを同期済みとしてマークし、外部リロードのマークを取り消す。 |
| `bool tieneCambiosSinGuardar() const` | 監視機構によると、シーンに未保存の変更があるかどうかを示す。 |
| `void fijarCambiosSinGuardar(bool dirty)` | 監視機構において、シーンを未保存の変更ありとしてマークまたはマーク解除する。 |
| `void limpiarBanderaDirty()` | ウォッチャーの変更フラグをクリアする。 |
| `bool recargaExternaPendiente() const` | シミュレーション中に検出され、停止時に実行される予定のディスクからの再読み込みがマークされているかどうかを示す。 |
| `void setRecargaExternaPendiente(bool v)` | ディスクからの外部リロードのマークを設定する。 |
| `bool cambiosAntesDeSimulacion() const` | シミュレーション開始前に未保存の変更があったかどうかを示す。 |
| `void setCambiosAntesDeSimulacion(bool v)` | シミュレーション開始前に未保存の変更があったかどうかを設定する。 |
| `bool edicionEnDepuracion() const` | デバッグモードのシミュレーション中にシーンが編集されたかどうかを示す。 |
| `void setEdicionEnDepuracion(bool v)` | デバッグモードのシミュレーション中にシーンが編集されたかどうかを設定する。 |
| `std::size_t ultimoTamUndo() const` | 元に戻す履歴の最後に記録されたサイズを返す。 |
| `void setUltimoTamUndo(std::size_t v)` | 元に戻す履歴の最後に記録されたサイズを設定する。 |

#### `class RastreadorCambiosEscena::GuardCarga`

存続中はシーン読み込みフラグを `true` にし、破棄時に以前の値を復元する RAII ガード。ムーブのみ可能である。

| 関数 | 説明 |
|---|---|
| `explicit GuardCarga(bool * b)` | コンストラクタ。フラグが null でなければ、その値を保存して `true` にする。 |
| `~GuardCarga()` | デストラクター。ガードが制御している場合はフラグの以前の値を復元する。 |
| `GuardCarga(const GuardCarga &) = delete` | 削除されたコピーコンストラクタ。`GuardCarga` はコピーできない。 |
| `GuardCarga & operator =(const GuardCarga &) = delete` | 削除されたコピー代入演算子。`GuardCarga` はコピーできない。 |
| `GuardCarga(GuardCarga && otro)` | ムーブコンストラクタ。`otro` からフラグの制御を引き継ぎ、移動元はそれを復元しなくなる。 |
| `GuardCarga & operator =(GuardCarga &&) = delete` | 削除されたムーブ代入演算子。`GuardCarga` は再代入できない。 |

### [`Scenes/Editor/RastreadorCambiosEscena.cpp`](../../FunshiEngineGL/src/Scenes/Editor/RastreadorCambiosEscena.cpp)

#### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `bool hayAlgunObjetoDirty(SceneRegistry * registry,ListaDE<GameObject * > * objetos)` | ルートまたはリスト内のいずれかのオブジェクトに変更済みマークがあるかどうかを示す。 |

### [`Scenes/Editor/RayoPantalla.h`](../../FunshiEngineGL/src/Scenes/Editor/RayoPantalla.h)

#### `struct Rayo`

原点と単位方向を持つワールド座標のレイ。オブジェクトのピッキング、タイルのペイント、ファイルのドラッグで、マウスの下に何があるかを知るために使用される。

#### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `bool desdePixel(float x,float y,float ancho,float alto,const glm::mat4 & vista,const glm::mat4 & proyeccion,Rayo & salida)` | 左上を原点とする `ancho` × `alto` の画面のピクセル (`x`、`y`) を通るレイを、射影 × ビューの逆行列で近平面と遠平面を逆投影して `salida` に計算する。画面が空の場合、行列が特異な場合、または方向がゼロの場合は `false` を返す。 |
| `bool cortarPlano(const Rayo & rayo,const glm::vec3 & normal,float distancia,glm::vec3 & punto)` | レイと平面 `dot(normal, p) = distancia` の交点を `punto` に計算する。レイが平面と平行な場合や交点が原点の後ろにある場合は `false` を返す。 |

### [`Scenes/Editor/ReglasSimulacion.h`](../../FunshiEngineGL/src/Scenes/Editor/ReglasSimulacion.h)

#### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `inline bool debeRestaurarSnapshotAlDetener(bool eraModoJuego,bool cambioDeEscena)` | シミュレーション停止時に、開始時に取得したスナップショットを復元するかどうかを示す。ゲームモードでもデバッグモードでも、シーンの切り替えの有無にかかわらず、常に `true` を返す。 |

### [`Scenes/Editor/SeleccionMultiple.h`](../../FunshiEngineGL/src/Scenes/Editor/SeleccionMultiple.h)

#### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `template<typename T> bool contiene(const std::vector<T> & lista,const T & valor)` | リストが値を含むかどうかを示す。 |
| `template<typename T> void agregar(std::vector<T> & lista,const T & valor)` | 値がまだ含まれていなければリストの末尾に追加する。 |
| `template<typename T> bool quitar(std::vector<T> & lista,const T & valor)` | リストから値を取り除く。値が含まれていた場合は `true` を返す。 |
| `template<typename T> bool alternar(std::vector<T> & lista,const T & valor)` | 値があれば削除し、なければ末尾に追加する。追加された状態になった場合は `true` を返す。 |
| `template<typename T> std::vector<T> calcularRango(const std::vector<T> & ordenVisible,const T & ancla,const T & destino)` | `ordenVisible` の要素のうち `ancla` と `destino` の間のもの（両端を含む）を表示順で返す。アンカーが含まれていない場合は遷移先のみを返し、遷移先が含まれていない場合は空のリストを返す。 |
| `template<typename T,typename EsDescendienteFn> std::vector<T> filtrarRaices(const std::vector<T> & seleccion,EsDescendienteFn && esDescendiente)` | 関数 `esDescendiente` に基づき、他の選択要素の子孫でない選択要素を重複なく返す。 |

### [`Scenes/Editor/TransicionViewport.h`](../../FunshiEngineGL/src/Scenes/Editor/TransicionViewport.h)

#### `struct TransicionViewport::RectViewport`

シーンパネルと全画面の間の遷移で使用される、ピクセル単位のビューポートの矩形（位置とサイズ）。

| 関数 | 説明 |
|---|---|
| `bool valido() const` | 矩形の幅と高さが 1 ピクセルより大きいかどうかを示す。 |

#### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `inline float smoothstep(float t)` | [0, 1] に切り詰めた値に smoothstep 曲線を適用する。値が有限でない場合は 0 を返す。 |
| `inline float avanzar(float actual,float objetivo,float dt,float duracion=kDuracionSeg)` | `actual` から `objetivo`（どちらも [0, 1] に切り詰め）への遷移の進捗を、`dt / duracion` の速度で、行き過ぎないように進める。値が有限でない場合や長さが正でない場合は目標に飛び、`dt` が正でない場合は進めない。 |
| `inline RectViewport interpolar(const RectViewport & panel,const RectViewport & completo,float t)` | smoothstep で平滑化した `t` に応じて、パネルの矩形と全画面の矩形の間を補間する。 |
| `inline bool enCurso(float t)` | 遷移が進行中かどうか、すなわち `t` が有限で 0 と 1 の間に厳密に収まっているかどうかを示す。 |

### [`Scenes/Editor/VentanaAccionesJuegoGUI.h`](../../FunshiEngineGL/src/Scenes/Editor/VentanaAccionesJuegoGUI.h)

#### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `void dibujar(bool & abierta,MapaAccionesJuego & mapa,const std::function<bool ()> & guardar,const std::function<void (const std::string &)> & mostrarMensaje)` | ゲームアクションのウィンドウを描画する。押すと適用・保存されるプリセット（FPS、プラットフォーマー、見下ろし視点）、保存ボタン、および名前、種類（デジタルまたは軸）、デバイス・コード・成分・スケールの割り当てを持つアクションの編集可能なリスト（キーのキャプチャを含む）である。ウィンドウが閉じている場合は何もしない。 |

### [`Scenes/Editor/VentanaGitGUI.h`](../../FunshiEngineGL/src/Scenes/Editor/VentanaGitGUI.h)

#### `class VentanaGit`

エディタの「プロジェクトの Git」ウィンドウ。リポジトリの有効化、バージョンの保存、作者の設定、リモートへの接続または GitHub での作成、プッシュ、変更の取得、履歴の表示を行う。git の操作は `ControlVersiones::ServicioGit` のスレッドで実行され、ウィンドウは最後に読み取った状態を表示する。

| 関数 | 説明 |
|---|---|
| `void fijarProyecto(const std::string & carpeta,const std::string & nombre)` | ウィンドウを開いているプロジェクトのフォルダと名前に関連付ける。変わった場合は git サービスのフォルダを更新し、状態とウィンドウのフィールドをリセットする。 |
| `void fijarGuardarProyecto(std::function<void ()> guardar)` | バージョンを保存する前にシーンとプロジェクトを保存する関数を割り当てる。 |
| `void dibujar(bool & abierta,bool jugando,const std::function<void (const std::string &)> & mostrarMensaje)` | ウィンドウが開いていれば描画する。git サービスに初期状態を要求し、完了した各操作の結果を一度だけ通知し、サービスがビジーな間は無効になる各操作のコントロールとともにリポジトリの状態を表示する。`jugando` の場合は、変更の保存も取得も許可しない。 |

### [`Scenes/Editor/VentanaGitGUI.cpp`](../../FunshiEngineGL/src/Scenes/Editor/VentanaGitGUI.cpp)

#### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `void recortar(std::string & s)` | 文字列の末尾の改行、キャリッジリターン、空白を取り除く。 |
| `void filaDato(const char * label,const char * valor)` | ラベルとその値をテキストとして持つ行を描画する。 |

### [`Scenes/Editor/VentanaRendimientoGUI.h`](../../FunshiEngineGL/src/Scenes/Editor/VentanaRendimientoGUI.h)

#### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `void dibujar(bool & abierta,ConfigRendimiento & config,const std::function<bool ()> & guardar,const std::function<void (const std::string &)> & mostrarMensaje)` | パフォーマンスのウィンドウを描画する。プロファイルのセレクター（低、中、高、カスタム）、保存とデフォルト値の復元のボタン、および描画、シャドウ、LOD、インポスター、カメラ外のアニメーション、物理、コリジョンレイヤーのオプションを持つセクションである。ウィンドウが閉じている場合は何もしない。 |

### [`Scenes/Editor/VentanaRendimientoGUI.cpp`](../../FunshiEngineGL/src/Scenes/Editor/VentanaRendimientoGUI.cpp)

#### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `void sinEfecto()` | 直前のコントロールの横に、そのパフォーマンスオプションがエンジンで効果を持たないことを示す "(sin efecto)" マークを描画する。 |
| `bool editarCapas(ConfigRendimiento::Fisica & f)` | コリジョンレイヤーのセクションを描画する。各レイヤーの名前と、どのレイヤーのペアが衝突するかを示すチェックボックスの三角行列であり、レイヤーを追加・削除するボタンを伴う。何か変更された場合は `true` を返す。 |

### [`Scenes/Editor/VistaEscena.h`](../../FunshiEngineGL/src/Scenes/Editor/VistaEscena.h)

#### `struct VistaEscena`

シーンが表示される画面の領域（シーンビューのパネルまたはウィンドウ全体）。位置、サイズ、マウスがシーン上にあるかどうかを持つ。シーン上でマウスを使うツールが使用する。

| 関数 | 説明 |
|---|---|
| `bool valida() const` | ビューの幅と高さが 1 ピクセルより大きいかどうかを示す。 |
| `float aspecto() const` | ビューの幅と高さの比を返す。 |

### [`Scenes/Editor/Zoom2D.h`](../../FunshiEngineGL/src/Scenes/Editor/Zoom2D.h)

#### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `inline float aplicar(float orthoSize,float yoffset)` | ホイールでズームする際の 2D カメラの新しい正射影サイズを、0.9 をスクロール量でべき乗した値を掛けて計算し、[0.1, 200] に制限する。スクロール量が 0 の場合、入力が有限でない場合、またはサイズが正でない場合は現在の値を返す。 |

## Scenes/Indice

実行中のゲーム（エディターでの Play またはエクスポートされたゲーム）で利用可能なシーンと、スクリプトが要求するシーン切り替え。`CatalogoEscenasJuego` はプロジェクトのインデックス、またはエクスポートされたゲームの `Escenas.json` から、ファイルとアクティブカメラを持つシーンのリストを構築し、`CambioEscenaJuego` は開いているシーンとフレームの終わりに行う切り替え要求を記録する。いずれも OpenGL にもエディターにも依存しない。

### [`Scenes/Indice/CambioEscenaJuego.h`](../../FunshiEngineGL/src/Scenes/Indice/CambioEscenaJuego.h)

#### `class CambioEscenaJuego`

実行中のゲームのシーンの状態。カタログ、初期シーン、開いているシーン、フレームの終わりに要求された変更を持つ。各フレームの最初の要求のみを受け付け（それ以降は `false` を返し `std::cerr` に報告する）、シーンを受け付ける前に利用可否の関数を照会できる。

| 関数 | 説明 |
|---|---|
| `void fijarDisponible(Disponible disponible)` | カタログのシーンを開けるかどうか（例えば、保存済みのファイルを持つかどうか）を示す関数を登録する。 |
| `void iniciar(CatalogoEscenasJuego::Catalogo catalogo)` | 指定したカタログでゲームを開始する。開いているシーンおよび初期シーンは `catalogo.actual` となり、保留中の要求は破棄される。 |
| `void terminar()` | カタログ、初期シーンと開いているシーン、および保留中の要求を空にしてゲームを終了する。 |
| `bool enJuego() const` | ゲームが実行中の場合は `true` を返す。 |
| `bool solicitar(const std::string & nombreOId)` | フレームの終わりに、名前（大文字小文字を区別しない）または id で指定されたシーンへの移行を要求する。開いているシーンを再ロードするためにも使える。ゲームがない場合、シーンが存在しない場合、そのフレームですでに要求がある場合、または利用できない場合は、理由を `std::cerr` に報告して `false` を返す。 |
| `bool solicitarIndice(int indice)` | カタログの位置 `indice` のシーンへの移行を要求する。インデックスが範囲外の場合や要求が拒否された場合は `false` を返す。 |
| `bool recargar()` | 開いているシーンを最初から読み込み直すよう要求する。開いているシーンがない場合や要求が拒否された場合は `false` を返す。 |
| `bool hayPendiente() const` | シーン変更が要求されている場合に `true` を返す。 |
| `std::string tomarPendiente()` | 要求されたシーンの id（ない場合は空）を返し、要求を削除する。 |
| `void fijarActual(const std::string & id)` | 開かれたシーンの id を記録する。 |
| `const CatalogoEscenasJuego::Catalogo & catalogo() const` | ゲームのシーンカタログを返す。 |
| `const std::string & inicioId() const` | ゲームを開始したシーンの id を返す。 |
| `const std::string & actualId() const` | 開いているシーンの id を返す。 |
| `const std::string & actualNombre() const` | 開いているシーンの名前を返す。ない場合は空文字列を返す。 |
| `int actualIndice() const` | カタログ内の開いているシーンの位置を返す。ない場合は -1 を返す。 |
| `int cantidad() const` | カタログ内のシーン数を返す。 |
| `const std::string & nombre(int indice) const` | 位置 `indice` のシーンの名前を返す。範囲外の場合は空文字列を返す。 |
| `const std::string & nombreDe(const std::string & id) const` | その id のシーンの名前を返す。存在しない場合は空文字列を返す。 |
| `bool existe(const std::string & nombreOId) const` | その名前（大文字小文字を区別しない）または id のシーンがある場合は `true` を返す。 |

### [`Scenes/Indice/CatalogoEscenasJuego.h`](../../FunshiEngineGL/src/Scenes/Indice/CatalogoEscenasJuego.h)

#### `struct CatalogoEscenasJuego::Escena`

ゲームのカタログのシーン。id、名前、オブジェクトインデックスのパス、オブジェクトフォルダ、アクティブなカメラの id（ない場合は -1）を持つ。

#### `struct CatalogoEscenasJuego::Catalogo`

ゲームのシーンのリストと、開いているシーンの id。

#### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `const Escena * porId(const Catalogo & catalogo,const std::string & id)` | その id のシーンを返す。存在しない場合は `nullptr` を返す。 |
| `const Escena * actual(const Catalogo & catalogo)` | カタログ内の開いているシーンを返す。ない場合は `nullptr` を返す。 |
| `const Escena * buscar(const Catalogo & catalogo,const std::string & nombreOId)` | シーンを名前で大文字小文字を区別せずに探し、見つからなければ id の完全一致で探す。一致がない場合は `nullptr` を返す。 |
| `Catalogo desdeIndice(const IndiceEscenas::Indice & indice,const std::string & actual,const std::map<std::string,int> & camaras,std::string (* prefijoAbsoluto)(const std::string & proyecto,const std::string & relativo),const std::string & proyecto)` | エディターのプロジェクトのインデックスからカタログを構築する。各シーンについて、`prefijoAbsoluto` でオブジェクトインデックスとフォルダのパスを計算し、`camaras` からアクティブカメラを取得する。 |
| `nlohmann::json exportadoAJson(const IndiceEscenas::Indice & indice,const std::map<std::string,int> & camaras)` | エクスポートされたゲームの `Escenas.json` の JSON を返す。形式番号、初期シーンの id、id・名前・アクティブカメラを含むシーンのリストである。 |
| `bool leerExportado(const std::string & carpetaScenes,Catalogo & out,std::string & error)` | `carpetaScenes` 内の `Escenas.json` から（存在しない場合は `Scene.db` から単一のシーンを）エクスポートされたゲームのシーンを読み込む。無効な id を持つエントリーや名前のないエントリーは破棄し、初期シーンを開いた状態にする。使用可能なシーンがない場合や JSON が読み取れない場合は `false` を返し、理由を `error` に格納する。 |

### [`Scenes/Indice/CatalogoEscenasJuego.cpp`](../../FunshiEngineGL/src/Scenes/Indice/CatalogoEscenasJuego.cpp)

#### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `std::string minusculas(std::string s)` | 小文字に変換した文字列を返す。 |
| `bool idValido(const std::string & id)` | id が 1 文字以上 32 文字以下で、すべて英数字、`-`、または `_` の場合に `true` を返す。 |
| `std::string conBarra(const std::string & ruta)` | `/` で終わるパスを返す。まだ `/` または `\` で終わっていなければ追加する。空のパスはそのまま返す。 |
| `std::string textoDe(const nlohmann::json & j,const char * clave)` | JSON オブジェクト内のキーのテキスト値を返す。存在しない場合やテキストでない場合は空文字列を返す。 |
| `int camaraDe(const std::map<std::string,int> & camaras,const std::string & id)` | シーン `id` に登録されたアクティブなカメラを返す。ない場合は -1 を返す。 |

## Scenes/Juego

エディターの Play モードとエクスポートされたランタイムで共有されるゲームシーンのサービス。アクティブカメラと編集用カメラ、進捗通知を伴うスクリプトのコンパイルキュー、シーンのグローバルなプロパティとライティングおよび物理との同期、そしてゲームインターフェース（Web インターフェース、ネイティブ HUD、Canvas からウィジェットへの変換、カメラモードとワールドモードでの Canvas の配置と入力）を管理する。

### [`Scenes/Juego/AplicadorPropiedadesEscena.h`](../../FunshiEngineGL/src/Scenes/Juego/AplicadorPropiedadesEscena.h)

#### `class AplicadorPropiedadesEscena`

シーンのルートのグローバルプロパティをゲームのシステムと同期する。2D の背景色、`LightSystem` の環境光、`PhysicsEngine` の重力を扱う。最後に適用した重力を記憶し、シーン、物理エンジン、値が変わらない限り再設定しない。

| 関数 | 説明 |
|---|---|
| `PropiedadesEscena * propiedades(SceneRegistry * registry) const` | `registry` のルートの `PropiedadesEscena` コンポーネントを返す。存在しない場合は `nullptr` を返す。 |
| `void colorFondo(SceneRegistry * registry,DimensionProyecto dimension,const Apariencia & apariencia,float out[3]) const` | 背景色を `out` に書き込む。シーンのプロパティで独自の背景が定義された 2D プロジェクトではその色を、それ以外の場合は `Apariencia` の実効背景色を使う。 |
| `void aplicar(SceneRegistry * registry,LightSystem & lightSystem,PhysicsEngine * physics)` | シーンのプロパティの環境光を `lightSystem` に適用し、物理エンジンがあれば、最後の適用時と比べてエンジン、プロパティ、重力ベクトルのいずれかが変わったときのみ重力を設定する。ルートがプロパティを持たない場合は何もしない。 |
| `void reiniciarCache()` | 同期済みの物理エンジン、プロパティ、重力を破棄し、次回の `aplicar` 呼び出しで重力が再設定されるようにする。 |

### [`Scenes/Juego/CameraFrameSafety.h`](../../FunshiEngineGL/src/Scenes/Juego/CameraFrameSafety.h)

#### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `inline CameraComponent * validarCamara(const SceneRegistry * escena,GameObject * propietario,CameraComponent * camara)` | シーンが `propietario` を含み、そのオブジェクトの `CameraComponent` がまさに `camara` である場合にのみ `camara` を返す。それ以外の場合、またはいずれかの引数が null の場合は `nullptr` を返す。 |

### [`Scenes/Juego/Canvas3D.h`](../../FunshiEngineGL/src/Scenes/Juego/Canvas3D.h)

#### `enum Canvas3D::Modo`

Canvas の描画モード：`Pantalla`（ビューに重ねる）、`Camara`（カメラの前の平面上）または `Mundo`（オブジェクトのローカル XY 平面上）。

#### `struct Canvas3D::Impacto`

マウスのレイと 3D Canvas の交差。Canvas オブジェクト、その表面のピクセル（`x`、`y`）、レイに沿った距離 `t` を持つ。

#### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `int modoDe(GameObject & canvas)` | オブジェクトの `Canvas` コンポーネントのモードを返す。Canvas がない場合や、保存された値が `Camara` でも `Mundo` でもない場合は `Pantalla` を返す。 |
| `std::vector<GameObject * > recolectarPantalla(ListaDE<GameObject * > * objetos,SceneRegistry * registro=nullptr)` | シーンの `Pantalla` モードのルート Canvas を、`RecolectorCanvas` の描画順で返す。`registro` (`objetos` の所有者) を渡すとその `Canvas` のビューを走査する。 |
| `std::vector<GameObject * > recolectar(ListaDE<GameObject * > * objetos,SceneRegistry * registro=nullptr)` | シーンのルート Canvas のうち 3D で描画されるもの（`Camara` モードと `Mundo` モード）を、`RecolectorCanvas` の描画順で返す。`registro` (`objetos` の所有者) を渡すとその `Canvas` のビューを走査する。 |
| `void recolectarPorModo(ListaDE<GameObject * > * objetos,std::vector<GameObject * > & pantalla,std::vector<GameObject * > & escena,SceneRegistry * registro=nullptr)` | `RecolectorCanvas` による収集を一度だけ行い、安定な分割で振り分ける。`pantalla` には `Pantalla` モードの Canvas、`escena` には `Camara` と `Mundo` モードの Canvas が、`recolectarPantalla` と `recolectar` と同じ順で入る。両方のベクターの内容を置き換え、容量は保つ。`registro` (`objetos` の所有者) を渡すとその `Canvas` のビューを走査する。 |
| `GameObject * camaraDe(GameObject & canvas,ListaDE<GameObject * > * objetos,GameObject * camaraJuego)` | Canvas で指定されたカメラと名前が一致し、`CameraComponent` を持つオブジェクトを返す。Canvas がカメラを指定していない場合、または見つからない場合は `camaraJuego` を返す。 |
| `void tamano(GameObject & canvas,float anchoVista,float altoVista,float & ancho,float & alto)` | Canvas の表面のピクセルサイズを計算する。`Mundo` モードでは基準解像度（最小 1）、その他のモードではビューのサイズとなる。 |
| `bool plano(GameObject & canvas,GameObject * camara,float anchoVista,float altoVista,PlanoCanvas & salida)` | ワールドにおける Canvas の平面を `salida` に計算する。`Mundo` モードではオブジェクトのグローバル変換から、`Camara` モードではカメラの前方、Canvas の距離で、ニアクリップ面より近くならない位置に計算する。Canvas、カメラ、変換のいずれかがない場合、サイズが空の場合、または平面が有効でない場合は `false` を返す。 |
| `void ordenarImpactos(std::vector<Impacto> & impactos)` | 交差を安定ソートする。まず `Camara` モードの Canvas のものを並べ、各グループ内では距離の小さい順に並べる。 |
| `std::vector<Impacto> impactos(const std::vector<GameObject * > & canvases,ListaDE<GameObject * > * objetos,GameObject * camaraJuego,const GameObject * soloCamara,const glm::vec3 & origen,const glm::vec3 & direccion,float anchoVista,float altoVista)` | レイが交差する `canvases` の Canvas を、並べ替えた状態で返す。`Camara` モードのものは自身のカメラまたは `camaraJuego` を使い、`soloCamara` が指定された場合はそのカメラのもののみを数える。最も近いコライダーより遠い交差は破棄される。 |
| `float distanciaColisionador(ListaDE<GameObject * > * objetos,const glm::vec3 & origen,const glm::vec3 & direccion)` | レイに沿った、最も近い球、カプセル、立方体のコライダーまでの距離を返す。これらはローカル軸に平行なボックスとして扱い、Canvas に属するオブジェクトは無視する。どれとも交差しない場合は `float` の最大値を返す。 |

### [`Scenes/Juego/Canvas3D.cpp`](../../FunshiEngineGL/src/Scenes/Juego/Canvas3D.cpp)

#### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `bool cortarCaja(const glm::vec3 & o,const glm::vec3 & d,const glm::vec3 & min,const glm::vec3 & max,float & t)` | スラブ法により、ボックス空間でレイと軸平行ボックスの交差を計算する。交差しない場合は `false` を返す。交差する場合は `t` に進入距離を格納し、原点が内側にあれば 0 を格納する。 |

### [`Scenes/Juego/CapaInterfazJuego.h`](../../FunshiEngineGL/src/Scenes/Juego/CapaInterfazJuego.h)

#### `class CapaInterfazJuego`

エディタの Play モードとエクスポートされたランタイムで共有されるゲームの HUD レイヤー。Web インターフェース（`OverlayInterfaces` による）、スクリーンモードの Canvas と `InterfazGrafica` のネイティブ HUD、アクティブなカメラから投影される 3D Canvas を管理する。マウス入力とタッチをレイヤー間に振り分け、セーフマージンと電話シミュレータを適用し、専用の `UIRenderer` で描画する。

| 関数 | 説明 |
|---|---|
| `CapaInterfazJuego(Rendering::Backend::IRenderBackend & backend,TextureManager * textureManager)` | レンダーバックエンド上に `UIRenderer` を作成し、テクスチャマネージャを割り当てる。 |
| `~CapaInterfazJuego()` | インターフェースのすべての Web ビューをアンロードする。 |
| `void actualizarNativa(ListaDE<GameObject * > * objetos,bool habilitada,bool esEditor,const SimuladorTelefonoGUI * simuladorTelefono,CameraComponent * camaraActiva,GameObject * objetoCamaraActiva,const InputScripts * inputScripts=nullptr,SceneRegistry * registro=nullptr)` | スクリーンの Canvas、3D Canvas、アクティブな `InterfazGrafica` を収集し、有効であれば ImGui（電話シミュレータまたはセーフマージン付き）とタッチからインターフェース入力を構築する。入力をインターフェースと Canvas に上から下へ振り分け、Web レイヤーの状態を同期し、3D Canvas を更新する。`registro` (`objetos` の所有者) を渡すと、Canvas はその `Canvas` のビューから取り出される。 |
| `void actualizarCanvas3D(ListaDE<GameObject * > * objetos,const EntradaUI & entrada,Vec2UI raton,float anchoVista,float altoVista,bool capturado,CameraComponent * camaraActiva,GameObject * objetoCamaraActiva)` | 3D Canvas をサイズとともに構築・配置し、マウスが他のレイヤーにキャプチャされていなければアクティブなカメラからレイを飛ばして、ヒットした各 Canvas に順にローカルピクセル単位の入力を渡す。それ以外の Canvas はブロックされた入力を受け取る。 |
| `void pintarNativa(ListaDE<GameObject * > * objetos,bool habilitada,bool esEditor,const SimuladorTelefonoGUI * simuladorTelefono,SceneRegistry * registro=nullptr)` | 有効な場合、各 `InterfazGrafica` のスクリーン Canvas とアクティブなネイティブレイヤーを（`{{...}}` マーカーをその状態で解決して）、電話シミュレーターの画面内またはセーフマージン内で、ImGui の前景リストに描画する。`registro` (`objetos` の所有者) を渡すと、Canvas はその `Canvas` のビューから取り出される。 |
| `void pintarWebHud(ListaDE<GameObject * > * objetos,float deltaTime,bool recibeInput)` | シーンのインターフェースの Web HUD を描画し、`recibeInput` が真の場合は入力を渡す。 |
| `void pintarVistaPreviaEditor(GameObject * seleccionado,bool modoJuego,float deltaTime,const char * nombreVentana)` | エディターのウィンドウに、選択されたオブジェクトのインターフェースの Web プレビューを表示する。ゲームモードではインターフェースの状態を共有しない。 |
| `bool ratonSobreInterfazNativa() const` | マウスがスクリーン Canvas、3D Canvas、またはインタラクティブな `InterfazGrafica` のいずれかの要素の上にあるかどうかを示す。 |
| `void tecla(int key,int action)` | GLFW のキーをフォーカスを持つ Web インターフェースに転送する。 |
| `void descargarHud()` | HUD の Web ビューのみをアンロードする。 |
| `void limpiarEstadoSimulacion()` | インターフェースの状態、Web ビュー、収集したリスト、レンダラーのテクスチャを空にし、ポインターの解放待ちを有効にする。 |
| `void vaciar()` | Web ビューをアンロードし、収集したリストとレンダラーのテクスチャを空にし、ポインタ解放の待機を無効にする。 |
| `void filtrarEntradaTrasCambioEscena(EntradaUI & entrada)` | シーンの切り替え後にポインターの解放を待っている間、入力の押下とクリックを無効にする。待機は、ボタンもタッチも押されていない最初のフレームで終了する。 |
| `bool esperandoLiberacionPuntero() const` | シーンの切り替え後にポインターが離されるのを待っているかどうかを示す。 |
| `UIRenderer * uiRenderer()` | レイヤーの `UIRenderer` を返す。 |
| `EstadoInterfaces & estadoInterfaces()` | インターフェースの共有状態への変更可能な参照を返す。 |
| `const EstadoInterfaces & estadoInterfaces() const` | インターフェースの共有状態への const 参照を返す。 |
| `const std::vector<GameObject * > & canvases3D() const` | 最後の更新で収集された 3D Canvas を返す。 |
| `void setMargenesSeguros(float izquierda,float derecha,float arriba,float abajo)` | セーフマージンを設定する。負の値は 0 とみなす。 |

#### `struct CapaInterfazJuego::MargenesSeguros`

エディタ外でネイティブ HUD が尊重する画面のセーフマージン（左、右、上、下）のピクセル数。

### [`Scenes/Juego/CompiladorScriptsEscena.h`](../../FunshiEngineGL/src/Scenes/Juego/CompiladorScriptsEscena.h)

#### `class CompiladorScriptsEscena`

フレームごとに 2 段階（スクリプト名の表示、次にコンパイル）で行うシーンのスクリプトのコンパイルキュー。進捗と読み込み結果、ステータスバーの進捗・結果通知のタイマーを持つ。削除されたオブジェクトやコンポーネントのエントリを破棄するためにシーンの `EventBus` を購読する。

| 関数 | 説明 |
|---|---|
| `GameObject * resolverEntradaValida(const CargaPendiente & item,ListaDE<GameObject * > * objs) const` | エントリの所有オブジェクトがまだ存在し（レジストリの handle で解決するか `objs` から検索する）、スクリプトを保持している場合はそのオブジェクトを返す。それ以外の場合は `nullptr` を返す。 |
| `bool avanzarHastaSiguienteValido(ListaDE<GameObject * > * objs)` | 所有者またはスクリプトが無効になったエントリを破棄しながらキューのインデックスを進める。現在の位置に有効なエントリが残っている場合は `true` を返す。 |
| `void invalidarPorObjeto(ObjetoHandle handle)` | 所有者が指定したハンドルを持つキューのエントリーを空にする。 |
| `void invalidarComponentesMuertos(ObjetoHandle handle)` | キューのエントリーのうち（`handle` が有効ならそのオブジェクトの、そうでなければすべての）、所有者が存在しなくなったかスクリプトを含まなくなったものを空にする。リンクされたレジストリがない場合は何もしない。 |
| `void descartarColaSinDesreferenciar()` | キューに入っているスクリプトにはアクセスせずに、キューを空にし、インデックス、フェーズ、コンパイル中フラグ、現在のスクリプト名をリセットする。 |
| `CompiladorScriptsEscena() = default` | デフォルトコンストラクタ。シーンが関連付けられておらず、キューは空である。 |
| `~CompiladorScriptsEscena()` | `desvincularEscena` によってイベントの購読をキャンセルする。 |
| `CompiladorScriptsEscena(const CompiladorScriptsEscena &) = delete` | 削除されたコピーコンストラクタ。`CompiladorScriptsEscena` はコピーできない。 |
| `CompiladorScriptsEscena & operator =(const CompiladorScriptsEscena &) = delete` | 削除されたコピー代入演算子。`CompiladorScriptsEscena` はコピーできない。 |
| `void vincularEscena(SceneRegistry * registry,EventBus * events)` | シーンのレジストリとイベントバスをリンクし、シーンのクリア、オブジェクトの削除、コンポーネント構造の変更の各イベントを購読して、キューのエントリを無効化する。 |
| `void desvincularEscena()` | イベントバスの購読を解除し、レジストリとバスを忘れる。 |
| `void encolarIniciales(ListaDE<GameObject * > * objs,bool inmediato=false)` | コンパイルが必要なシーンのスクリプトを走査する。キャッシュにあるもの（`inmediato` が真であればすべて）は同じフレーム内で読み込み、残りは読み込みを延期してキューに入れる。カウンターと結果をリセットし、有効なエントリが残っていればコンパイルを進行中にする。呼び出しの間は `CacheArtefactosCpp::SesionHuellas` を開いたままにするため、キャッシュの確認と同じソースのすべてのインスタンスの読み込みで、インクルードのフィンガープリントを 1 つだけ共有する。 |
| `void procesar(ListaDE<GameObject * > * objs,bool enSimulacion,bool esRuntimeExportado=false)` | シミュレーション外ではキューを空にする。シミュレーション中は、キューが空であればコンパイルが必要なスクリプトを探し（エクスポートされたランタイムを除く）、エントリーがあればフレームごとに現在のスクリプト名の公開とその読み込みを交互に行い、結果を記録して次の有効なエントリーに進む。各ステップは呼び出しの間だけ `CacheArtefactosCpp::SesionHuellas` を開いたままにする。 |
| `void limpiarCola(ListaDE<GameObject * > * objs=nullptr)` | キューに残っていてまだ有効なスクリプトの読み込み延期を解除し、キューを空にする。 |
| `void descargarTodos(ListaDE<GameObject * > * objs)` | キューを空にし、すべての Kotlin インターフェースをクリアし、シーンのオブジェクトの各 `Script` の振る舞いを解放する。 |
| `void notificarInicioPlay()` | 最低時間 `kOverlayProgresoMin` の間進捗通知を表示し、終了時に結果を表示すべきことをマークする。 |
| `void actualizarOverlay(float dt)` | 通知のタイマーを更新する。コンパイル中は進捗を表示し続け、終了後は最小時間が経過したら非表示にし、結果を `kOverlayResultadoSeg` 秒間表示する。 |
| `bool enCurso() const` | スクリプトのコンパイルが進行中かどうかを示す。 |
| `bool colaVacia() const` | コンパイルキューが空かどうかを示す。 |
| `const std::string & cargaActual() const` | 処理中のスクリプトのパスを返す。 |
| `std::size_t cargaHecha() const` | 現在のバッチですでに読み込まれたスクリプトの数を返す。 |
| `std::size_t cargaTotal() const` | 現在のバッチのスクリプトの総数を返す。 |
| `const std::vector<ScriptRuntime::ResultadoCarga> & resultados() const` | 現在のバッチのロード結果を返す。 |
| `bool overlayProgresoVisible() const` | コンパイルの進捗通知を表示すべきかどうかを示す。 |
| `bool overlayResultadoVisible() const` | コンパイルの結果通知を表示すべきかどうかを示す。 |

#### `struct CompiladorScriptsEscena::CargaPendiente`

コンパイルキューのエントリ。`Script` へのポインタ、所有者オブジェクトのハンドル、有効なハンドルがない場合に使われる所有者へのポインタを持つ。

#### `enum CompiladorScriptsEscena::FaseCarga`

キュー内の現在のスクリプトの処理フェーズ：`Mostrar`（名前を発行する）または `Compilar`（読み込む）。

### [`Scenes/Juego/CompiladorScriptsEscena.cpp`](../../FunshiEngineGL/src/Scenes/Juego/CompiladorScriptsEscena.cpp)

#### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `bool objetoContieneScript(GameObject * owner,const Script * script)` | `owner` のコンポーネントリストが `script` コンポーネントそのものを含むかどうかを示す。いずれかが null の場合やオブジェクトにコンポーネントがない場合は `false` を返す。 |

### [`Scenes/Juego/GestorCamarasEscena.h`](../../FunshiEngineGL/src/Scenes/Juego/GestorCamarasEscena.h)

#### `class GestorCamarasEscena`

シーンのカメラマネージャ。ゲームのアクティブなカメラ（要求されたもの、シーンの最初のもの、またはない場合は作成したもの）を解決し、エディタのビューポートのフリーカメラをレジストリの外で保持し、その状態を保存・適用し、2D または 3D のプロジェクトに適応させ、ナビゲーションの感度を保存する。

| 関数 | 説明 |
|---|---|
| `void asegurarCamaraEdicion(DimensionProyecto dimension)` | 編集用カメラがまだ存在しなければ作成する。次元に応じた初期位置の `Transform` と `CameraComponent`（2D では正射影）を持つ `CamaraEdicion` という名前の `SimpleObject` で、シーンのレジストリには追加されない。 |
| `void fijarCamaraSolicitada(GameObject * object)` | オブジェクトを `ObjetoHandle` とともに要求カメラとして保存する。`nullptr` で要求を取り消す。 |
| `bool camaraSolicitadaVigente() const` | 要求カメラがあり、レジストリがその handle をまだ同じアドレスに解決するかどうかを示す。削除されたオブジェクトは、別のオブジェクトがそのアドレスを占めても無効になる。 |
| `GestorCamarasEscena(SceneRegistry * registry,EditorController * editor)` | シーンレジストリとエディタのコントローラへのポインタを保存する。 |
| `~GestorCamarasEscena()` | デフォルトのデストラクター。独自の編集用カメラを解放する。 |
| `CameraComponent * getActiveCamera(DimensionProyecto dimension)` | ゲームのアクティブカメラを返す。要求されたカメラがまだシーンにあればそれを、なければ `CameraComponent` を持つ最初のものを返し、どれもなければエディターを通じて初期位置にカメラ（2D では正射影）を持つ `CamaraPrincipal` オブジェクトを作成する。レジストリも作成手段もない場合は `nullptr` を返す。要求カメラは handle で検証される。 |
| `GameObject * getActiveCameraObject() const` | `getActiveCamera` の最後の呼び出しで解決されたアクティブカメラのオブジェクトを返す。 |
| `GameObject * getRequestedActiveCamera() const` | アクティブとして要求されたカメラのオブジェクトを返す。ない場合は `nullptr` を返す。 |
| `void limpiarSiEsSolicitada(const GameObject * objeto)` | 要求されたカメラが `objeto` と一致する場合はそれを無効にする。 |
| `void reiniciarContadorCamaras()` | 新しいカメラの番号付けに使うカウンタを 0 にリセットする。 |
| `CameraComponent * getEditorCamera(DimensionProyecto dimension)` | 編集用カメラの `CameraComponent` を返す。必要であればカメラを作成する。 |
| `GameObject * getEditorCameraObject(DimensionProyecto dimension)` | 編集用カメラのオブジェクトを返す。必要であれば作成する。 |
| `CameraComponent * getViewportCamera(bool usarCamaraJuego,DimensionProyecto dimension)` | ビューポートで使うカメラを返す。`usarCamaraJuego` が真の場合はゲームのアクティブカメラを、それ以外の場合は編集用カメラを返す。 |
| `GameObject * getViewportCameraObject(bool usarCamaraJuego,DimensionProyecto dimension)` | ビューポートで使うカメラのオブジェクトを返す。ゲームのアクティブカメラのオブジェクト、または編集用カメラのオブジェクトである。 |
| `CamaraEdicion obtenerEstadoCamaraEdicion() const` | 設定済みとマークした編集用カメラの状態（位置、回転、視野角、正投影サイズ、投影）を返す。カメラまたはそのコンポーネントが存在しない場合はデフォルトの状態を返す。 |
| `void aplicarEstadoCamaraEdicion(const CamaraEdicion & estado,DimensionProyecto dimension)` | 保存された状態を編集用カメラに適用する。2D では正射影、ニュートラルな回転、有効な Z 距離を強制する。設定済みの状態がない場合は、視野角 45、正射影サイズ 5 で初期位置に配置する。 |
| `void ajustarDimension(DimensionProyecto dimension)` | プロジェクトが 2D の場合、編集用カメラをニュートラルな回転で配置し、Z 距離が 1 以下であれば調整し、正射影を強制する。 |
| `void setActiveCamera(GameObject * object)` | 指定されたオブジェクトがシーンにあり `CameraComponent` を持つ場合、それをアクティブカメラとして要求する。そうでなければ要求を取り消す。 |
| `int getActiveCameraId() const` | アクティブとして要求されたカメラのオブジェクトの id を返す。ない場合やシーンからなくなった場合は -1 を返す。 |
| `void setActiveCameraById(int id)` | 指定された id のオブジェクトを持つカメラをアクティブとして要求する。id が負の場合や一致しない場合は要求を取り消す。 |
| `void limpiarCacheCamaraActiva()` | 解決済みのアクティブカメラ、そのオブジェクト、および要求されたカメラを破棄する。 |
| `GameObject * agregarCamaraEnVistaActiva(bool usarCamaraJuego,DimensionProyecto dimension)` | エディタを通じて、ビューポートのカメラの位置と回転に、重複しない名前 `Camara N` を持つ可視の `CameraComponent` 付きオブジェクトを作成する。それをアクティブとして要求し、選択して返す。エディタまたはレジストリがない場合は `nullptr` を返す。 |
| `float getSensibilidadCamara() const` | エディターカメラの回転感度を返す。 |
| `void setSensibilidadCamara(float valor)` | カメラの回転感度を設定する。正でない値は無視する。 |
| `float getSensibilidadMovimientoCamara() const` | エディターカメラの移動感度を返す。 |
| `void setSensibilidadMovimientoCamara(float valor)` | カメラの移動感度を設定する。正でない値は無視する。 |

### [`Scenes/Juego/InterfacesJuego.h`](../../FunshiEngineGL/src/Scenes/Juego/InterfacesJuego.h)

#### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `std::vector<InterfaceComponent * > recolectarDeEscena(ListaDE<GameObject * > * objetos)` | 階層内でアクティブなオブジェクトの、HTML パスを持つアクティブな `InterfaceComponent` を、各 `InterfazGrafica` のアクティブな Web レイヤーのアダプターも含めて、`z` の昇順で安定ソートして返す。 |
| `std::vector<InterfazGrafica * > recolectarInterfacesGraficas(ListaDE<GameObject * > * objetos)` | 階層内でアクティブなオブジェクトのアクティブな `InterfazGrafica` コンポーネントを、`z` の昇順で安定ソートして返す。 |

### [`Scenes/Juego/OverlayInterfaces.h`](../../FunshiEngineGL/src/Scenes/Juego/OverlayInterfaces.h)

#### `class OverlayInterfaces`

シーンの Web（HTML）インターフェースを、ゲーム画面上の HUD として、またエディタのウィンドウ内のプレビューとして、別々の `VistasWebUI` のビュー群で描画する。カーソル下で `z` が最大のビューにマウスを転送し、そのビューがキーボードのフォーカスを得る。

| 関数 | 説明 |
|---|---|
| `void pintarHud(ListaDE<GameObject * > * objetos,EstadoInterfaces * estado,float deltaTime,bool recibeInput)` | アクティブなインターフェースを収集し、そのビューを画面サイズとスクリプトの状態に同期して、アンカーに従って配置し、前景リストに描画する。`recibeInput` が真の場合はマウスをルーティングし、そうでない場合はフォーカスを解放する。 |
| `void pintarVistaPrevia(GameObject * seleccionado,EstadoInterfaces * estado,float deltaTime,const char * nombreVentana)` | ウィンドウ `nombreVentana` に、選択されたオブジェクトのインターフェースの Web ビューを利用可能な幅に合わせて表示する。または読み込み中、エラー、テクスチャなしのメッセージを表示する。カーソルが画像の上にある間はマウスとフォーカスを転送する。オブジェクトが HTML を持つインターフェースを持たない場合はプレビューをアンロードする。 |
| `void tecla(int codigo,int action)` | GLFW のキーをフォーカスを持つビューに送信する。`action` が 0 は離す、1 は押す、2 はリピートである。 |
| `void descargarHud()` | フォーカスを手放し、HUD のビューをアンロードする。 |
| `void vaciar()` | フォーカスを解放し、HUD とプレビューのビューをアンロードする。 |
| `void enrutarRaton(const std::vector<InterfaceComponent * > & interfaces)` | `z` の大きい順に、矩形がマウスを含む読み込み済みのビューを探してフォーカスを与え、マウスをローカル座標で転送する。どれも含まない場合はフォーカスを手放す。 |
| `void soltarFoco()` | キーボードフォーカスを持っていたビューからフォーカスを外し、フォーカスを持つインターフェースを破棄する。 |

### [`Scenes/Juego/OverlayInterfaces.cpp`](../../FunshiEngineGL/src/Scenes/Juego/OverlayInterfaces.cpp)

#### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `ImTextureID aTextura(void * handle)` | 汎用のテクスチャハンドルを `ImTextureID` に変換する。 |
| `void reenviarRaton(VistaWebUI & vista,int x,int y)` | ローカル座標でのマウスの位置、3 つのボタンの押下と解放、ホイールを Web ビューに転送する。 |

### [`Scenes/Juego/PlanoCanvas.h`](../../FunshiEngineGL/src/Scenes/Juego/PlanoCanvas.h)

#### `struct PlanoCanvas`

`Camara` または `Mundo` モードの Canvas の表面のワールド内の配置。ピクセル (0, 0) の点、右方向と下方向への 1 ピクセルあたりのワールドでの変位、ピクセル単位の表面のサイズを持つ。描画、マウス入力、エディタが使用する。

| 関数 | 説明 |
|---|---|
| `glm::vec3 punto(float x,float y) const` | ピクセル (`x`, `y`) に対応するワールド上の点を返す。 |
| `glm::vec3 centro() const` | サーフェスの中心のワールド座標上の点を返す。 |
| `glm::vec3 normal() const` | Canvas が正しく読める側の単位法線を返す。軸が縮退している場合は (0, 0, 1) を返す。 |
| `bool valido() const` | 平面が正のサイズを持ち、軸が 0 でなく平行でもないかどうかを示す。 |

#### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `void tamanoPlanoCamara(bool ortografica,float fovGrados,float mediaAlturaOrto,float aspecto,float distancia,float & ancho,float & alto)` | `distancia` における frustum の断面の幅と高さをワールド単位で計算する。正射影では高さは `mediaAlturaOrto` の 2 倍、透視投影では垂直視野角（1〜179 度に制限）に依存する。幅は高さにアスペクト比を掛けたものである。 |
| `PlanoCanvas deCamara(const glm::mat4 & vista,bool ortografica,float fovGrados,float mediaAlturaOrto,float aspecto,float distancia,float anchoPx,float altoPx)` | `Camara` モードの Canvas の平面を構築する。ビュー行列で定義されるカメラの前方 `distancia` の位置に中央揃えで配置し、視錐台全体を占め、サーフェスは `anchoPx` × `altoPx` ピクセルである。 |
| `PlanoCanvas deMundo(const glm::mat4 & modelo,float anchoPx,float altoPx,float pixelesPorUnidad)` | `Mundo` モードの Canvas の平面を構築する。オブジェクトのローカル XY 平面上で原点を中心とし、オブジェクトのスケール適用前で 1 単位あたり `pixelesPorUnidad` ピクセル（値が正でない場合は 100）とする。 |
| `bool cortar(const PlanoCanvas & plano,const glm::vec3 & origenRayo,const glm::vec3 & direccionRayo,float & x,float & y,float & t)` | 単位方向ベクトルのレイと平面の交差を求め、`x`、`y` にピクセルを、`t` に距離を格納する。平面が無効な場合、レイが平行な場合、交点が原点の後ろにある場合、または点が矩形の外にある場合は `false` を返す。 |
| `void pixelDe(const PlanoCanvas & plano,const glm::vec3 & punto,float & x,float & y)` | ワールド上の点を平面に投影し、対応するピクセルの座標を `x`、`y` に格納する。 |

### [`Scenes/Juego/PlanoCanvas.cpp`](../../FunshiEngineGL/src/Scenes/Juego/PlanoCanvas.cpp)

#### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `float largo2(const glm::vec3 & v)` | ベクトルの長さの 2 乗を返す。 |

### [`Scenes/Juego/RecolectorCanvas.h`](../../FunshiEngineGL/src/Scenes/Juego/RecolectorCanvas.h)

#### `struct RecolectorCanvas::ElementoCanvas`

解決済みの Canvas の要素。オブジェクト、画面ピクセル単位の矩形、配置先の親の矩形、累積アルファ、インタラクティブ性を持つ。

#### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `std::vector<GameObject * > recolectar(ListaDE<GameObject * > * objetos,SceneRegistry * registro=nullptr)` | 階層内でアクティブな `Canvas` を持ち、別の Canvas の中にないオブジェクトを、Canvas の順序で安定ソートして返す。`registro` (`objetos` の所有者) を渡すとその `Canvas` のビューを走査する。 |
| `void construir(GameObject & canvas,float ancho,float alto,LienzoUI & salida)` | `salida` のウィジェットを、`ancho` × `alto` ピクセルの画面に対して解決した Canvas の要素のウィジェットで置き換える。各ウィジェットの id はオブジェクトの名前である。 |
| `void sincronizarDesdeSistema(GameObject & canvas,const SistemaUI & sistema)` | インタラクションによって `SistemaUI` で変わった値を、Canvas の `DeslizadorUI`、`CasillaUI`、`DesplegableUI` の各コンポーネントへ書き戻す。 |
| `float escalaDe(GameObject & canvas,float ancho,float alto)` | `ancho` × `alto` ピクセルの画面に対する Canvas のスケール係数を返す。オブジェクトが Canvas を持たない場合は 1 を返す。 |
| `std::vector<ElementoCanvas> resolver(GameObject & canvas,float ancho,float alto)` | `ancho` x `alto` の画面上で解決した Canvas の要素を描画順に返す。Canvas 自身の `GrupoUI` のアルファとインタラクティブ性を起点とする。オブジェクトが Canvas を持たない場合は空のリストを返す。 |
| `GameObject * canvasRaiz(GameObject & objeto)` | オブジェクトとその祖先のうち最も外側の Canvas（それしかない場合はオブジェクト自身）を返す。どれも Canvas を持たない場合は `nullptr` を返す。 |
| `bool enCanvasDePantalla(GameObject & objeto)` | オブジェクトを含むルートの Canvas がスクリーンモードかどうかを示す。 |
| `bool sinTransformacion(GameObject & objeto)` | オブジェクトを Canvas が配置するため、その 3D 変換が使われないかどうかを示す。任意の Canvas の要素および Canvas 自身では真になるが、ワールドモードのルート Canvas は除く。 |
| `GameObject * elementoPorNombre(GameObject & canvas,const std::string & nombre)` | 階層順で名前が `nombre` と一致する Canvas の最初の要素を返す。ない場合は `nullptr` を返す。 |
| `std::vector<std::string> nombresDeElementos(GameObject & canvas)` | Canvas の要素の名前を階層順で返す。 |

### [`Scenes/Juego/RecolectorCanvas.cpp`](../../FunshiEngineGL/src/Scenes/Juego/RecolectorCanvas.cpp)

#### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `Vec2UI vec2(const float (& v)[2])` | 2 つの浮動小数点数の配列を `Vec2UI` に変換する。 |
| `ColorUI color(const float (& c)[4])` | 4 つの浮動小数点数からなる RGBA 配列を `ColorUI` に変換する。 |
| `ColorUI multiplicar(const ColorUI & a,const ColorUI & b)` | 2 つの色のチャンネルごとの積を返す。 |
| `ColorUI aplicarAlfa(ColorUI c,float alfa)` | アルファに [0, 1] に制限した `alfa` を掛けた色を返す。 |
| `GeometriaUI geometriaDe(const funshi::escena::RectTransformUI & rt)` | `RectTransformUI` のデータ（アンカー、ピボット、位置、サイズ）を `GeometriaUI` に変換する。 |
| `EscaladoCanvas escaladoDe(const funshi::escena::Canvas & c)` | `Canvas` コンポーネントのスケーリングデータを `EscaladoCanvas`（ピクセル一定または画面に応じたスケーリング、基準解像度、ブレンド、固定係数）に変換する。 |
| `WidgetUI widgetBase(const std::string & id,TipoWidgetUI tipo,const RectUI & r)` | 指定された id と種類を持ち、左上にアンカーされ、解決済みの矩形のオフセットとサイズを持つ `WidgetUI` を作成する。 |
| `void agregarWidgets(GameObject & objeto,const RectUI & r,float escala,float alfaGrupo,bool interactivoGrupo,LienzoUI & salida)` | オブジェクトのインターフェースコンポーネントに対応するウィジェット（パネル、画像で着色されたボタン、画像、スライダー、チェックボックス、ドロップダウン、テキスト）を `salida` に追加し、グループから継承したアルファとインタラクティブ性を適用し、フォントサイズをスケーリングする。 |
| `void recorrer(GameObject & padre,const RectUI & rectPadre,float escala,float alfaPadre,bool interactivoPadre,std::vector<ElementoCanvas> & salida,int profundidad)` | `padre` のアクティブな子を最大深度まで再帰的に走査し、`GrupoUI` のアルファとインタラクティブ性を累積しながら、`RectTransformUI` を持つ各子の矩形を親の矩形内で解決する。各要素を描画順で `salida` に追加する。 |
| `template<typename Visitante> bool visitarElementos(GameObject & padre,Visitante && visitar,int profundidad)` | `RectTransformUI` を持つ `padre` の子孫を階層順に再帰的に走査し、それぞれについて `visitar` を呼び出す。ビジターが `true` を返した時点で停止して `true` を返す。 |

## Scenes/Registro

シーンの構造レジストリ。`SceneRegistry` はすべての `GameObject` を所有し、階層を連結ツリーで、必要に応じて再構築される線形ビューと、id、handle、位置、タグによるインデックスで保持し、作成、削除、親の変更、および元に戻すためのサブツリーの取り出しと復元を提供する。さらに、ルートのシーンプロパティへのアクセスと、プロジェクトの次元に応じた初期配置のポリシーを含む。また、コンポーネント型ごとのビューも保持する。線形ビューの順序に並んだ (オブジェクト, コンポーネント) のペアの密なリストで、システムはこれを走査してある型のオブジェクトだけを訪れる。

### [`Scenes/Registro/PropiedadesEscenaRaiz.h`](../../FunshiEngineGL/src/Scenes/Registro/PropiedadesEscenaRaiz.h)

#### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `PropiedadesEscena * de(SceneRegistry * escena)` | シーンのルートの `PropiedadesEscena` コンポーネントを返す。シーンが null の場合、ルートがない場合、またはルートがそれを持たない場合は `nullptr` を返す。 |
| `PropiedadesEscena * de(GameObject * raiz)` | ルートオブジェクトの `PropiedadesEscena` コンポーネントを返す。ルートが null の場合やそれを持たない場合は `nullptr` を返す。 |
| `PropiedadesEscena * garantizar(SceneRegistry & escena)` | ルートが `PropiedadesEscena` を持つことを保証する。存在しない場合は、シーンの最初の表示されている `Skybox` からフォグを取得するインスタンスを作成してルートに追加する。プロパティを返し、ルートがない場合は `nullptr` を返す。 |

### [`Scenes/Registro/RecorridoComponentes.h`](../../FunshiEngineGL/src/Scenes/Registro/RecorridoComponentes.h)

#### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `template<typename T,typename F> void recorrerConComponente(ListaDE<GameObject * > * objetos,SceneRegistry * registro,F && visitar)` | `objetos` の中で `T` コンポーネントを持つ各オブジェクトについて、リストの順序で `visitar(objeto, componente)` を呼び、挿入順で最初のもの (`getComponent<T>` が返すものと同じ) を渡す。`registro` が `objetos` の所有者 (その線形ビュー) であればレジストリの `T` のビューを走査し、そのコンポーネントを持つオブジェクトだけを訪れる。そうでなければリストを走査して各オブジェクトに問い合わせる。ビューによる走査では、`visitar` がシーンや登録済みオブジェクトのコンポーネントを変更してはならない。 |

### [`Scenes/Registro/SceneRegistry.h`](../../FunshiEngineGL/src/Scenes/Registro/SceneRegistry.h)

#### `class SceneRegistry`

シーンのすべての `GameObject` の所有者。それらを `std::unique_ptr` として保持し、階層を `ArbolEnlazado` で管理し、変更後にのみ再構築される前順の線形ビューと、ハンドル・id・ツリー内の位置・タグによるインデックスを持つ。削除で解放された id を再利用し、所有権のないポインタのみを公開する。登録された各オブジェクトに密なスロット(オブジェクトとその `ObjetoHandle` を保持するベクター内のインデックス)を割り当てる。スロットはオブジェクトがシーンから出ると解放され、次に登録されるオブジェクトが使う。handle は決して再利用されないため、スロットの世代として機能する。要求されたコンポーネント型ごとに、その型または派生型のコンポーネントの (オブジェクト, コンポーネント) ペアを前順で、オブジェクト内では挿入順で並べたビューを保持する。登録された各オブジェクトはレジストリのコンポーネント変更カウンタを受け取るため、ビューは構造が変わったとき、または登録済みオブジェクトがコンポーネントを追加・削除・取り出したときにだけ再構築される。

| 関数 | 説明 |
|---|---|
| `void createDefaultRoot()` | デフォルトのルートを作成する。id 0 で親を持たない `ObjetoEscena` をツリーのルートとし、そのインデックスを登録する。 |
| `void refreshTransformOrigins(Position<GameObject * > * parent)` | ツリー内の `parent` の子を再帰的に走査し、各オブジェクトにその親エンティティを設定する。 |
| `void registrarIndicesObjeto(GameObject * obj,Position<GameObject * > * pos)` | オブジェクトを位置と id のインデックスに登録し、handle とともにスロット(最後に解放されたもの、なければ末尾の新しいもの)を割り当て、確認済みの最大 id を更新し、構造リビジョンを増やす。その id を登録済みの別のオブジェクトがすでに使っている場合は、id の重複があることを記録する（この印は `clear` と `replaceRoot` で消える）。新しいオブジェクトを登録するときは、レジストリのコンポーネント変更カウンタを渡す。 |
| `void desregistrarIndicesObjeto(GameObject * obj)` | オブジェクトを位置と id のインデックスから削除し(id のエントリはそれを指している場合のみ)、スロットを再利用のために解放し、構造リビジョンを増やす。オブジェクトはコンポーネントの変更をレジストリに通知しなくなる。 |
| `void vaciarIndices()` | スロット、空きスロットのリスト、handle・位置・id・タグによるインデックスを空にする。その前に、登録済みの各オブジェクトからコンポーネント変更カウンタを外す。 |
| `void asegurarIndiceEtiquetas() const` | 構造リビジョンまたは `GameObject` のタグのグローバルリビジョンが変わった場合、タグによるオブジェクトのインデックスを再構築する。線形ビューが最新であればそれを走査し、そうでなければ所有するオブジェクトを走査する。 |
| `template<typename T> static bool esComponenteDe(const Component * componente)` | `T` のビューのフィルタ。コンポーネントが `T` またはその派生型かどうかを返す (`dynamic_cast`)。 |
| `SceneRegistry()` | コンストラクタ。デフォルトのルートを作成する。 |
| `~SceneRegistry()` | 線形ビューを空にし、ツリーを削除し、インデックスをクリアし、所有するすべてのオブジェクトを破棄する。 |
| `ArbolEnlazado<GameObject * > * getEntitysTree()` | 階層ツリーへの非所有ポインターを返す。 |
| `ListaDE<GameObject * > * getGameObjects()` | オブジェクトの線形ビューへの非所有ポインターを返す。 |
| `void refreshGameObjectView()` | 前回以降に変更があった場合、1 回の前順走査で線形ビューを再構築し（ルートは含めない）、各オブジェクトの親エンティティを同期する。走査には、各位置を兄弟の中で検証しない `ArbolEnlazado::recorrerDescendientesPreorden` を使う。 |
| `void iniciarCargaLote()` | カウンターを増やしてバッチ読み込みモードに入る。このモードが有効な間、挿入によって線形ビューは再構築されない。 |
| `void finalizarCargaLote()` | 一括読み込みのカウンターを減らし、0 になったら、古くなっていれば線形ビューを再構築する。 |
| `GameObject * getRoot() const` | ツリーのルートオブジェクトを返す。ツリーが空の場合は `nullptr` を返す。 |
| `bool contains(GameObject * object) const` | そのアドレスにオブジェクトが登録されているかどうかを示す。削除されたオブジェクトのアドレスを占める新しいオブジェクトも通過するため、フレームをまたいでポインタを保持するコードは `contiene` または `resolver` で handle により検証する。 |
| `GameObject * resolver(ObjetoHandle handle) const` | その handle で登録されたオブジェクトを O(1) で返す。スロットを探して保存された handle と比較する。handle が無効な場合や登録されていない場合は `nullptr` を返す。 |
| `bool contiene(ObjetoHandle handle) const` | ハンドルが登録済みのオブジェクトに対応するかどうかを示す。 |
| `std::uint32_t slotDe(const GameObject * object) const` | オブジェクトのスロットを [0, `capacidadSlots()`) の範囲で返す。null または未登録の場合は `kSinSlot` を返す。 |
| `GameObject * objetoEnSlot(std::uint32_t slot) const` | スロットを占めるオブジェクトを返す。空きまたは範囲外の場合は `nullptr` を返す。 |
| `ObjetoHandle handleEnSlot(std::uint32_t slot) const` | スロットを占めるオブジェクトの handle を返す。空きまたは範囲外の場合は無効な handle を返す。 |
| `std::size_t capacidadSlots() const` | 使用中と空きを含むスロット数を返す。任意のスロットの上限に 1 を加えた値で、オブジェクトごとの並列構造のサイズ決めに使う。 |
| `GameObject * createObject(std::unique_ptr<GameObject> object,GameObject * parent=nullptr)` | オブジェクトの所有権を取得し、`parent`（またはルート）の子として挿入する。ツリーが空の場合はルートにする。オブジェクトの id が 0 の場合は空いている id を割り当て、そうでなければその id を空き id から取り除く。非所有ポインターを返し、オブジェクトが null の場合や親が登録されていない場合は `nullptr` を返す。 |
| `int siguienteIdDisponible() const` | 解放された最小の id を確保せずに返し、ない場合はこれまでに見た最大値以降で未使用の次の id（最小 1）を返す。 |
| `int reservarSiguienteId()` | 解放された最小の id を取得して返し、ない場合は次に利用可能な id を返して、これまでに見た最大 id を更新する。 |
| `bool cambiarId(GameObject * object,int nuevoId)` | 登録済みオブジェクトの id を変更し、id 別のインデックスを更新する。以前の id のエントリがそのオブジェクトを指していれば削除し、新しい id を解放済みの id から外し、これまでに見た最大 id を更新する。以前の id は解放済みの id に加えない。オブジェクトがすでにその id を持っていれば `true` を返し、オブジェクトが登録されていない場合、id が負の場合、または別のオブジェクトがその id を使っている場合は `false` を返す。 |
| `bool replaceRoot(std::unique_ptr<GameObject> root)` | シーンを空にし、受け取ったオブジェクトでルートを置き換え、すべてのインデックスとカウンタをリセットする。オブジェクトが null の場合は `false` を返す。 |
| `bool deleteObject(GameObject * object)` | オブジェクトとそのサブツリー全体を削除し、その id を解放する。ルートの場合はシーンを空にする。オブジェクトが登録されていない場合は `false` を返す。 |
| `bool deleteObjectByID(int id)` | 指定した id のオブジェクトとそのサブツリーを削除する。存在しない場合は `false` を返す。 |
| `bool reparent(GameObject * object,GameObject * parent,bool preservarPoseMundial=true)` | オブジェクトを `parent` の子になるよう移動する。デフォルトではワールド上のポーズを保つようローカル変換を書き換える。オブジェクトを移動した場合は構造リビジョンを増やし、タグ別のインデックスが新しい前順に従うようにする。いずれかが登録されていない場合、同じオブジェクトである場合、オブジェクトがルートである場合、または `parent` がオブジェクトの子孫である場合は `false` を返す。 |
| `void clear()` | シーンを空にする。ツリー、ビュー、インデックス、解放済み id、すべてのオブジェクトを削除し、新しいデフォルトのルートを作成する。スロットは新しいルートから振り直される。 |
| `GameObject * getObjectByID(int id) const` | id によるインデックスを使って指定した id のオブジェクトを返し、見つからなければ所有するオブジェクトを走査する。存在しない場合は `nullptr` を返す。 |
| `bool indicePorIdCoincideConVista() const` | 線形ビューが最新で、どの id も重複していない場合に `true` を返す。そのとき `getObjectByID` が返すオブジェクトは、その id を持つビュー内の最初のオブジェクトか、ビューに含まれないルートである。 |
| `const std::vector<GameObject * > & obtenerObjetosPorEtiqueta(const std::string & etiqueta) const` | 指定したタグを持つオブジェクトのリストを返す。構造またはいずれかのタグが変わった場合にのみタグ別のインデックスを再構築する。一致するものがない場合は空のリストを返す。 |
| `template<typename T> const std::vector<ParComponente> & vistaComponentes()` | 線形ビューを最新にし、型 `T` のビューを返す。`T` またはその派生型である各コンポーネントの (オブジェクト, コンポーネント) ペアを、線形ビューの順序 (前順、ルートなし) で、オブジェクト内では挿入順で並べたもので、その型のコンポーネントを複数持つオブジェクトは複数のペアになる。ビューは構造または登録済みオブジェクトのコンポーネントが変わった場合にだけ再構築される。リストは次のシーン変更まで有効で、走査中に同じビューを要求したりシーンを変更したりしてはならない。 |
| `void actualizarTransformsGlobales()` | 線形ビューを最新にし、ルートとビューの各オブジェクトのグローバル Transform を前順で計算する（各オブジェクトは同じパスで計算済みの親のグローバルから、`Entity::actualizarGlobalEnPasada`）。`Transform` のリビジョンか階層が変わるまで固定したままにする。結果はオブジェクトごとに `getGlobalTransform` を問い合わせた場合と同じである。レジストリの最後のパスがまだ有効で構造が変わっていなければ何も走査しない。 |
| `std::uint64_t revisionComponentes() const` | 登録済みオブジェクトでのコンポーネントの追加、削除、取り出しのカウンタを返す。 |
| `std::uint64_t reconstruccionesVistasComponentes() const` | レジストリが行った型別ビューの構築パスの回数を返す。 |
| `std::vector<std::unique_ptr<GameObject>> takeSubtree(GameObject * object)` | オブジェクトとそのサブツリーをツリーから切り離し、インデックスから削除し、その id を解放して、それらの `std::unique_ptr` を先行順（親が子より先）で返す。オブジェクトが null の場合、ルートである場合、または登録されていない場合は空のベクターを返す。取り出されたオブジェクトは handle を保持し、そのスロットは空きになる。 |
| `GameObject * restoreSubtree(std::vector<std::unique_ptr<GameObject>> objects,GameObject * parent)` | `takeSubtree` で取り出したオブジェクトを `parent`（またはルート）の下に再挿入する。バッチ内部の親子関係を保持し、すでに使用中の id は再割り当てする。最初に復元したオブジェクトを返し、バッチが空の場合や親が登録されていない場合は `nullptr` を返す。復元された各オブジェクトは handle を保持し、空きスロットまたは新しいスロットを使う。 |

#### `struct SceneRegistry::SlotObjeto`

レジストリの密なスロット。そこを占める `GameObject` とその `ObjetoHandle` を持つ。空きスロットはオブジェクトが null で handle が無効である。

### [`Scenes/Registro/SiembraEscena.h`](../../FunshiEngineGL/src/Scenes/Registro/SiembraEscena.h)

#### `struct SiembraEscena::PosicionInicial`

新しいシーンに配置されるメインカメラの初期位置（`x`、`y`、`z`）。

#### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `inline bool sembrarGrilla(DimensionProyecto dimension)` | 新しいシーンがグリッドを含むべきかを示す。`DimensionProyecto::TresD` のプロジェクトでのみ含める。 |
| `inline PosicionInicial posicionCamaraInicial(DimensionProyecto dimension)` | カメラの初期位置を返す。2D プロジェクトでは (0, 0, 40)、3D プロジェクトでは (0, 8, 40) である。 |

### [`Scenes/Registro/VistasComponentes.h`](../../FunshiEngineGL/src/Scenes/Registro/VistasComponentes.h)

#### `struct ParComponente`

シーンのコンポーネントと、それを持つオブジェクトの組。

#### `class VistasComponentes`

`SceneRegistry` が所有する、シーンのコンポーネント型ごとのビュー。要求された型ごとに、その型または派生型のコンポーネントの `ParComponente` を線形ビューの順序で、オブジェクト内では挿入順で並べた密なリストを保持する。ビューは構築時のシーンのリビジョンを覚えており、リビジョンが変わると既知のすべてのビューをオブジェクトの 1 回の走査で再構築し、シーンに変更がないまま初めて要求された型は自分のビューだけを構築する。各ビューは個別のブロックに置かれるため、新しい型を要求しても他のビューのリストは移動しない。

| 関数 | 説明 |
|---|---|
| `const std::vector<ParComponente> & obtener(const std::type_info & tipo,Filtro filtro,ListaDE<GameObject * > & objetos,Revision revision)` | `objetos` (すでに最新の線形ビュー) の上に構築した `tipo` のビューを返し、初回はそれを作成する。`revision` が保存済みのものと異なれば、すべてのビューを空にして 1 回の走査で再構築する。そうでなく型が新しければ、その型のビューだけを構築する。リストはそれを再構築する次の呼び出しまで有効である。 |
| `std::uint64_t reconstrucciones() const` | オブジェクトの作成以降に行った構築パスの回数を返す。 |
| `const TipoConcreto & clasificar(const Component & componente)` | コンポーネントの具象型が属するビューを返す。各ビューのフィルタは具象型ごとに 1 回だけ試す (後から追加されたビューのものも含む)。 |
| `template<typename F> void recorrer(ListaDE<GameObject * > & objetos,F && f)` | `objetos` の各オブジェクトのコンポーネントを順に走査し、オブジェクト、コンポーネント、分類済みの具象型を渡して `f` を呼ぶ。 |

#### `struct VistasComponentes::Revision`

ビューの構築に使うシーンのリビジョン。レジストリの構造リビジョン (追加、削除、親の変更) と登録済みオブジェクトのコンポーネントのリビジョンからなり、両方が一致すれば等しい。

| 関数 | 説明 |
|---|---|
| `bool operator ==(const Revision & otra) const` | 2 つのリビジョンが構造リビジョンとコンポーネントのリビジョンの両方で一致すれば `true` を返す。 |

#### `struct VistasComponentes::Vista`

1 つの型のビュー。要求された型の `type_info`、そのフィルタ、ペアのリストを持つ。

#### `struct VistasComponentes::TipoConcreto`

すでに見た具象コンポーネント型。その `type_info`、属するビューのインデックス、すでに試したビュー (先頭からの数) を持つ。

## Scenes/Serializacion

エンジンのシーンの永続化。`GameObject` のツリーを先行順のテキストインデックス（マーカー `=>` と `<=` を持つ `BBDDObjetos.txt`）とオブジェクトごとの `.db` バイナリとして保存し、ロード時に検証と診断を伴って再構築する。また、ロード時に再適用される assets パスの JSON マニフェストを保持し、ファイルが移動されたときにパスを書き換えたり修復したりできるようにする。

### [`Scenes/Serializacion/AdaptadorFlujo.h`](../../FunshiEngineGL/src/Scenes/Serializacion/AdaptadorFlujo.h)

#### `struct AdaptadorFlujo::detalle::LimiteLectura`

ストリームに対する `leer` の読み込みを制限するペイロードの終端。適用されるストリームと、ペイロードが終わる絶対位置を持つ。ストリームが null の場合は制限がない。

#### `class AdaptadorFlujo::LimitePayload`

存続中は、指定したストリームに対する `leer` がストリームの末尾までではなく、コンポーネントのペイロード（FOB2 v2）の終端までだけをコピーするようにする RAII ガード。破棄時に以前の制限を復元するため、入れ子にできる。

| 関数 | 説明 |
|---|---|
| `LimitePayload(const std::istream * flujo,std::streampos fin)` | コンストラクタ。有効な制限を保存し、`flujo` に対する読み込みの制限として `fin` を設定する。`flujo` が null の場合は読み込みを制限しない。 |
| `~LimitePayload()` | デストラクター。構築時に有効だった制限を復元する。 |
| `LimitePayload(const LimitePayload &) = delete` | 削除されたコピーコンストラクタ。`LimitePayload` はコピーできない。 |
| `LimitePayload & operator =(const LimitePayload &) = delete` | 削除されたコピー代入演算子。`LimitePayload` はコピーできない。 |

#### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `inline void escribir(std::ostream * archivo,const funshi::escena::Escritor & out)` | `Escritor` に蓄積されたバイトを出力ストリームに書き出す。ストリームが null の場合やライターが空の場合は何もしない。 |
| `inline LimiteLectura & limiteActual()` | 現在のスレッドで有効な読み込み制限（`thread_local` 変数）を返す。 |
| `template<class Decodificar> bool leer(std::istream * archivo,Decodificar && decodificar)` | 現在位置からストリームの末尾まで、またはそのストリームに対して `LimitePayload` が有効な場合はペイロードの終端までだけを読み込み、`decodificar(Lector&)` でデコードして、消費した位置の直後にカーソルを置く。ブロックが切り詰められているか無効な場合は、ストリームを末尾に移動して `failbit` を設定し、`false` を返す。 |

### [`Scenes/Serializacion/ManifiestoAssets.h`](../../FunshiEngineGL/src/Scenes/Serializacion/ManifiestoAssets.h)

#### `class ManifiestoAssets`

シーンの asset マニフェスト。`.db` バイナリを補完し、各オブジェクトの asset のパスをプロジェクトのルートからの相対パスで読みやすい JSON（`SceneAssets.json`）に保存する。保存のたびに再生成され、読み込み時には `.db` から読んだパスより優先される。

| 関数 | 説明 |
|---|---|
| `static bool guardar(const std::string & rutaArchivo,ListaDE<GameObject * > * objetos)` | リスト内で少なくとも 1 つのパスを提供するすべてのオブジェクトのパスで、マニフェストを再生成する。パスはアセットのルートからの相対パスに変換され、id でインデックス付けされる。リストが空の場合は空のマニフェストを書き込む。ファイルを書き込めなかった場合は `false` を返す。 |
| `static bool cargar(const std::string & rutaArchivo,ListaDE<GameObject * > * objetos)` | マニフェストを読み込み、id がリストに存在する各エントリについて、そのパスを絶対パス化し、異なる箇所のみオブジェクトに適用する。少なくとも 1 つのパスを適用した場合は `true` を返し、オブジェクトがない場合、マニフェストが存在しない場合、または読み取れない場合は `false` を返す。 |

### [`Scenes/Serializacion/ManifiestoAssets.cpp`](../../FunshiEngineGL/src/Scenes/Serializacion/ManifiestoAssets.cpp)

#### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `EntradaAssets recogerDeObjeto(GameObject & objeto)` | オブジェクトのコンポーネントを走査してその `EntradaAssets` を構築する。`Model` のメッシュ、`Material` の 4 つのテクスチャ、`Script` のパス、`Skybox` の面、インターフェースの HTML、`ImagenUI` のテクスチャ、パーティクルのプロファイルとテクスチャ、アニメーターのクリップとステートグラフである。 |
| `int aplicarCampo(const std::string & persistida,const std::string & vigente,const std::function<void (const std::string &)> & asignar)` | 永続化されたパスが空でなく、現在のパスと異なる場合に、`asignar` によってそれを割り当てる。割り当てた場合は 1、そうでなければ 0 を返す。 |
| `int aplicarEnObjeto(GameObject & objeto,const EntradaAssets & entrada)` | マニフェストのエントリ（絶対パス化済み）をオブジェクトのコンポーネントに適用し、変更されるフィールドのみを割り当てる。スクリプトは出現順に対応付ける。割り当てたパスの数を返す。 |

### [`Scenes/Serializacion/ManifiestoAssetsCore.h`](../../FunshiEngineGL/src/Scenes/Serializacion/ManifiestoAssetsCore.h)

#### `struct EntradaAssets`

マニフェストが保存するシーンのオブジェクトの asset のパス。メッシュ、マテリアルの 4 つのテクスチャ（拡散、鏡面、法線、発光）、スクリプト、skybox のキューブマップの 6 面、インターフェースの HTML、UI のテクスチャ、パーティクルのプロファイルとテクスチャ、アニメーションのクリップとグラフを持つ。

| 関数 | 説明 |
|---|---|
| `EntradaAssets()` | すべてのパスが空のエントリを構築する。 |

#### `class ManifiestoAssetsCore`

`GameObject` に依存しない、静的で状態を持たない asset マニフェストのコア。JSON の読み書き、`EntradaAssets` のパスの相対化と絶対化、どのパスを適用するかの決定を行う。`ManifiestoAssets` とインターフェースなしのテストが使用する。

| 関数 | 説明 |
|---|---|
| `static bool escribirArchivo(const std::string & ruta,const std::map<int,EntradaAssets> & entradas)` | `version`、`formatoEscena`、id でインデックス付けされた `assets` オブジェクトを含む JSON マニフェストを書き出し、ファイルを上書きする。開けなかった場合や書き込めなかった場合は `false` を返す。 |
| `static bool leerArchivo(const std::string & ruta,std::map<int,EntradaAssets> & entradas)` | マニフェストを読み込み、数値の id を持つ各エントリーを `entradas` に追加する。数値でないキーは無視する。ファイルが存在しない場合、`assets` がない場合、または JSON が無効な場合は、例外をスローせずに `false` を返す（JSON が無効な場合は診断の警告を記録する）。 |
| `static void relativizarEntrada(EntradaAssets & entrada)` | `EditorConfig::relativizarRuta` を使って、エントリのすべてのパスを assets のルートからの相対パスに変換する。 |
| `static void absolutizarEntrada(EntradaAssets & entrada)` | エントリのすべてのパスを `EditorConfig::absolutizarRuta` で絶対パスに変換する。すでに絶対パスのものは保持する。 |
| `static std::string resolverRuta(const std::string & persistida,const std::string & actual)` | 永続化されたパスが空でなく現在のパスと異なる場合はそれを返す。それ以外の場合は現在のパスを返す。 |
| `static bool entradaVacia(const EntradaAssets & entrada)` | エントリに空でないパスが 1 つも含まれていない場合は `true` を返す。 |

### [`Scenes/Serializacion/ManifiestoAssetsCore.cpp`](../../FunshiEngineGL/src/Scenes/Serializacion/ManifiestoAssetsCore.cpp)

#### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `std::array<std::string *,6> carasCubemap(EntradaAssets & entrada)` | エントリのキューブマップの 6 面への変更可能なポインタの配列を、+X、-X、+Y、-Y、+Z、-Z の順で返す。 |
| `std::array<const std::string *,6> carasCubemap(const EntradaAssets & entrada)` | エントリのキューブマップの 6 面への const ポインタの配列を、+X、-X、+Y、-Y、+Z、-Z の順で返す。 |
| `nlohmann::json entradaAJson(const EntradaAssets & entrada)` | エントリを JSON オブジェクトに変換する。リスト `texturas` を常に含め、空でないフィールド（メッシュ、スクリプト、面、インターフェース、UI テクスチャ、パーティクル、アニメーション）のみを追加する。 |
| `bool jsonAEntrada(const nlohmann::json & objeto,EntradaAssets & entrada)` | JSON オブジェクトに存在する正しい型のフィールドでエントリーを埋める。スクリプトはリスト `scripts` または文字列 `script` として受け付け、最大 4 つのテクスチャを読み込む。値がオブジェクトでない場合は `false` を返す。 |

### [`Scenes/Serializacion/RutasReescritura.h`](../../FunshiEngineGL/src/Scenes/Serializacion/RutasReescritura.h)

#### `class RutasReescritura`

シーンのオブジェクトの asset パスの静的なメンテナンス。エクスプローラーでファイルやフォルダが移動または名前変更されたときにプレフィックスを書き換え、存在しないファイルへの参照を、そのベース名が asset ルート以下に 1 回だけ現れる場合に修復する。

| 関数 | 説明 |
|---|---|
| `static int reescribirEnEscena(ListaDE<GameObject * > * objetos,const std::string & anterior,const std::string & reemplazo)` | リスト内のすべてのオブジェクトで、`anterior` 配下にあるアセットパスのプレフィックスを `reemplazo` に置き換えて書き換える。変更した参照の数を返し、リストまたはいずれかのプレフィックスが空の場合は 0 を返す。 |
| `static int sanarRutasInexistentes(ListaDE<GameObject * > * objetos)` | すべてのオブジェクトについて、存在しない asset パスのベース名が assets のルート配下に 1 回だけ現れる場合にそのパスを修復する。修復した数を返す。assets のルートが設定されていない場合は何もしない。 |

### [`Scenes/Serializacion/RutasReescritura.cpp`](../../FunshiEngineGL/src/Scenes/Serializacion/RutasReescritura.cpp)

#### `struct (無名)::IndiceAssets`

asset ルート以下に存在するファイルをベース名でグループ化したインデックス。修復操作ごとに 1 回、壊れたパスがある場合にのみ構築される。

#### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `int reescribirPath(const std::string & ruta,const std::string & anterior,const std::string & reemplazo,const std::function<void (const std::string &)> & asignar)` | `EditorConfig::reemplazarPrefijoRuta` でパス内のプレフィックス `anterior` を `reemplazo` に置き換え、結果が変わった場合は `asignar` で割り当てる。書き換えた場合は 1、そうでない場合は 0 を返す。 |
| `void construirIndice(IndiceAssets & indice)` | アセットルートを再帰的に走査し（アクセス拒否はスキップする）、各通常ファイルのパスをそのベース名で登録する。ルートがない場合や走査に失敗した場合でも、インデックスを構築済みとしてマークする。 |
| `int sanarPath(const std::string & ruta,IndiceAssets & indice,const std::function<void (const std::string &)> & asignar)` | パスが存在しない場合、インデックス（必要に応じて構築する）でそのベース名を検索し、一致がちょうど 1 件のときにのみそれを割り当てて `stderr` に報告する。修復した場合は 1、パスが存在する場合や一致がない場合、複数ある場合は 0 を返す。 |
| `template<typename Operar> int paraSlotsDe(Component & componente,Operar && operar)` | コンポーネントの型（`Material`、`Model`、`Script`、`AudioSource`、`Musica`、`Skybox`、`InterfaceComponent`、`ImagenUI`、`EmisorParticulas`、`Terreno`、`AnimadorTransform`、`Animador2D`、`AnimadorEsqueletico`）に応じて、そのアセットパスごとに `operar(ruta, asignar)` を適用し、変更数の合計を返す。 |
| `template<typename Operar> int paraSlotsDeObjeto(GameObject & objeto,Operar && operar)` | オブジェクトの各コンポーネントに `paraSlotsDe` を適用し、変更数の合計を返す。 |
| `template<typename Operar> int paraCadaObjeto(ListaDE<GameObject * > * objetos,Operar && operar)` | シーンのリスト内の null でない各オブジェクトに `operar` を適用し、結果の合計を返す。リストが null または空の場合は 0 を返す。 |
| `int reescribirObjeto(GameObject & objeto,const std::string & anterior,const std::string & reemplazo)` | オブジェクトのアセットパスのうち `anterior` 配下にあるもののプレフィックスをすべて書き換え、変更した数を返す。 |
| `int sanarObjeto(GameObject & objeto,IndiceAssets & indice)` | インデックスを使ってオブジェクトの存在しない asset パスをすべて修復しようとし、修復した数を返す。 |

### [`Scenes/Serializacion/SceneSerializer.h`](../../FunshiEngineGL/src/Scenes/Serializacion/SceneSerializer.h)

#### `struct SnapshotEscena`

`SceneSerializer::save` がディスクに残すのと同じバイトでメモリに保存されたシーン。`indice` は `BBDDObjetos.txt` のテキスト（行は `\n` 区切り）で、`objetos` は各 `ObjectN<id>.db` の名前をそのオブジェクトの FOB2 バイナリに対応付ける。

| 関数 | 説明 |
|---|---|
| `bool valido() const` | `GameScene::validarIndiceSnapshot` と同じ規則を適用する。インデックスが空でなく、少なくとも 1 つのオブジェクトを列挙し、列挙された各名前（マーカーとコメントを除く）に空でないバイナリがある。 |
| `void clear()` | インデックスとバイナリを空にする。 |

#### `class SceneSerializer`

`SceneRegistry` のエンティティツリーを保存・読み込みする。オブジェクトごとに `.db` バイナリを伴う前順のテキストインデックスを書き込み、読み込み時には `EditorController` を通じてオブジェクト（ルートは `ObjetoEscena`、それ以外は `AssetManager` に関連付けられた `Model` コンポーネント付き）を再構築し、失敗を `RegistroDiagnosticos` に発行する。

| 関数 | 説明 |
|---|---|
| `void savePreOrder(Position<GameObject * > * root,std::ostream & archive,const std::string & filename,SnapshotEscena * memoria)` | `root` のオブジェクトとその子孫を先行順で保存する。各オブジェクトのバイナリを `filename`（`memoria` が null でなければ `memoria->objetos`）に、その名前 `ObjectN<id>.db` をインデックスに書き込み、子を `=>` と `<=` で囲む。子の id が 0 の場合は保存前に空き id を予約し、オブジェクトのバイナリが失敗した場合はその部分木を省略する。 |
| `void loadPreOrder(std::istream & file,GameObject * parent,const std::string & semiPath,const SnapshotEscena * memoria,bool & cargaCompleta)` | シーンのインデックスを再帰的に読む。有効な `ObjectN<id>.db` の各行についてオブジェクトを作成し、そのバイナリを `semiPath`（`memoria` が null でなければ `memoria->objetos`。バイナリがない場合は存在しないファイルと同じく失敗する）から読み込み、ルートまたは `parent` の子として挿入し、子の `=>`/`<=` ブロックを処理する。無効な行、id 0 の子、読み込みや挿入の失敗は診断として公開され、`cargaCompleta` を `false` にする。 |
| `bool reconstruir(std::istream & indice,const std::string & etiqueta,const std::string & semiPath,const SnapshotEscena * memoria)` | シーンをクリアし、すでに開いているインデックス `indice` からバッチ読み込みモードで再構築し、ルートのプロパティを保証する。`etiqueta` は診断で読み込み元を示す名前である。読み込みが完全な場合のみ `true` を返し、例外は捕捉して診断として公開する。 |
| `SceneSerializer(SceneRegistry * value,EditorController * controller,AssetManager * assetsManager=nullptr,RegistroDiagnosticos * registro=nullptr)` | シーン、エディタのコントローラ、および任意で `AssetManager` と診断レジストリ（すべて所有権のないポインタ）を使ってシリアライザを構築する。 |
| `void save(const std::string & filename)` | シーン全体を保存する。孤立したバイナリを削除し、`<filename>BBDDObjetos.txt` をバージョンヘッダーとルートからの先行順走査で一から書き直す。ツリーが空の場合はインデックスを空にし、`stderr` に警告する。 |
| `bool load(const std::string & pathTxt,const std::string & semiPath)` | インデックス `pathTxt`（バイナリーで開く）と `semiPath` のバイナリーからシーンを読み込む。インデックスが存在しない場合は空で作成してシーンをクリアし、存在する場合はシーンをクリアしてバッチ読み込みモードで再構築し、ルートのプロパティを保証する。読み込みが完全だった場合にのみ `true` を返す。例外は捕捉して診断として発行する。 |
| `void save(SnapshotEscena & destino)` | `save(filename)` と同じバイト（インデックスとオブジェクトごとのバイナリ。ディスクには触れない）で、動作中のシーンにも同じ効果を与えて、シーンを `destino` に保存する。id 0 の子は書き込み前に空き id を受け取る。ツリーが空の場合はインデックスを空のままにし、`stderr` で警告する。 |
| `bool load(const SnapshotEscena & origen)` | `save(filename)` が書き込んだであろうファイルから `load(pathTxt, semiPath)` が行うのと同じように、`origen` からシーンを再構築する。読み込みが完全な場合のみ `true` を返す。 |

### [`Scenes/Serializacion/SceneSerializer.cpp`](../../FunshiEngineGL/src/Scenes/Serializacion/SceneSerializer.cpp)

#### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `void recolectarIdsRecursivo(SceneRegistry * scene,Position<GameObject * > * root,std::unordered_set<int> & ids)` | `root` のオブジェクトの id と、シーンのエンティティツリーにおけるそのすべての子孫の id を再帰的に `ids` に追加する。 |
| `void limpiarBinariosHué limpiarBinariosHuérfanos(SceneRegistry * scene,const std::string & filename)` | 関数 `limpiarBinariosHuérfanos`。バイナリの `Scene` ディレクトリで、id がシーンの現在のツリーにないファイル `ObjectN<id>.db` を削除する。`ObjectN0.db` は常に保持し、各削除またはエラーを `stderr` に報告する。 |

### [`Scenes/Serializacion/SceneSerializerCarga.cpp`](../../FunshiEngineGL/src/Scenes/Serializacion/SceneSerializerCarga.cpp)

#### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `bool idDesdeLinea(const std::string & name,int & id)` | 厳密なパターン `ObjectN<entero>.db`（負の符号を許容）の名前から id を抽出する。パターンに合わない場合、id が空の場合、または `int` に収まらない場合は `false` を返す。 |
| `void saltarBloqueHijos(std::istream & file)` | 次の行が `=>` の場合は、対応する `<=` までの子ブロック全体を読み飛ばす。そうでなければストリームを元の位置に戻す。 |

### [`Scenes/Serializacion/SceneSerializerDetalle.h`](../../FunshiEngineGL/src/Scenes/Serializacion/SceneSerializerDetalle.h)

#### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `void recolectarIdsArbol(Position<GameObject * > * root,std::unordered_set<int> & ids)` | 空の関数。パラメーターを無視し、id を何も追加しない。 |
| `void publicarFalloEscena(RegistroDiagnosticos * diagnosticos,const std::string & codigo,const std::string & mensaje,NivelDiagnostico nivel)` | モジュール `Scenes/SceneSerializer` の診断失敗を、指定したコード、メッセージ、レベルで、指定したレジストリ（`nullptr` の場合はグローバルレジストリ）に記録する。 |
| `bool getlineLimpio(std::istream & file,std::string & line)` | `std::getline` で 1 行を読み込み、末尾に `\r` があれば取り除く。読み込めなかった場合は `false` を返す。 |

### [`Scenes/Serializacion/SceneSerializerEscena.cpp`](../../FunshiEngineGL/src/Scenes/Serializacion/SceneSerializerEscena.cpp)

#### `struct SceneSerializer::reconstruir::GuardCargaLote`

シーンの再構築中、`SceneRegistry` をバッチ読み込みモードにする `SceneSerializer::reconstruir` のローカルな RAII ガード。

| 関数 | 説明 |
|---|---|
| `explicit GuardCargaLote(SceneRegistry * r)` | シーンレジストリが null でなければ、バッチ読み込みを開始する。 |
| `~GuardCargaLote()` | シーンレジストリが null でなければ、そのバッチロードを終了する。 |

#### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `void publicarExcepcionEscena(RegistroDiagnosticos * diagnosticos,const std::string & pathTxt,const std::exception & excepcion)` | シーン `pathTxt` の読み込み中に発生した例外を、キー `scene-load:<ruta>` で、モジュール `Scenes/SceneSerializer` の診断エラーとして、指定したレジストリまたはグローバルレジストリに記録する。 |
