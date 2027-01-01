# API リファレンス — GUIManager

[Español](GUIManager.md) · [English](GUIManager.en.md) · [Português](GUIManager.pt.md) · [Русский](GUIManager.ru.md) · [Deutsch](GUIManager.de.md) · **日本語**

エディターのインターフェースの中心的な構成。`GUIManager` は GUI のすべてのウィンドウとサービスを作成して所有し、それらを相互に、またエディターのイベントバスと接続し、アクティブなシーンのリソースにリンクし、登録済みのウィンドウの表示状態を永続化する。

`FunshiEngineGL/src/` の各ファイルについて、そのクラス・構造体・共用体・列挙型を示し、各型の下にすべてのメンバー関数の表を置きます。型に属さない関数(フリー関数、名前空間レベルの関数、ファイル内部の関数)は各ファイルの末尾に示します。

## [`GUIManager/FirmaClaves.h`](../../FunshiEngineGL/src/GUIManager/FirmaClaves.h)

### `class FirmaClaves`

状態マップ（メニューのウィンドウのマップ）を最後に作ったときのキーの並び。あるフレームの並びが保存済みのものと同じなら、マップには既にそれらのキーがあり値の更新だけで済む。異なれば作り直す必要がある。新しい並びは文字列を再利用して保存する。

| 関数 | 説明 |
|---|---|
| `void comenzar() noexcept` | フレームの並びのたどりを始める。 |
| `bool agregar(const std::string & clave)` | 次のキーを追加し、そのキーまでの並びが保存済みのものとまだ等しければ `true` を返す。最初の違い以降は新しいキーを保存して `false` を返す。 |
| `bool terminar()` | 並び全体が保存済みのものと等しければ `true` を返し、このフレームの並びを保存しておく。 |
| `void olvidar() noexcept` | 保存済みの並びを忘れる。次の並びは決して等しくならない。 |

## [`GUIManager/GUIManager.h`](../../FunshiEngineGL/src/GUIManager/GUIManager.h)

### `class GUIManager`

エディタのパネル（スタートメニュー、ファイルエクスプローラー、階層、インスペクタ、メニューバー、ドック、コンソール、テキストエディタ、シーン、mod のパネル、エフェクト工房、アニメーション・スプライト・エフェクトのワークスペース）、`EditorEventBus`、クリップボードとドロップのサービスの所有者かつアクセスポイント。パネルをシーンに関連付け・解除し、アクティブなワークスペースと、表示状態が永続化され名前で切り替えられるウィンドウのレジストリを保持する。

| 関数 | 説明 |
|---|---|
| `std::vector<GeneralUserInterface * > ventanasPersistentes() const` | 表示状態が永続化される登録済みのウィンドウを返す。オブジェクトインスペクターは登録されないため含まれない。 |
| `GUIManager(GLFWwindow * window)` | エディタのウィンドウとサービスを作成する。空のファイルエクスプローラーと `window` 上のクリップボードおよびドロップ受信器、アイコンとそのカタログ、ステータスバー、コンソール、テキストエディタ、シーンパネル、ワークスペース、インターフェースの状態を作成する。それらを互いに、およびエディタのバスに接続し、永続ウィンドウを登録し、エディタでのオープンイベントとアクティブカメラの変更イベントを購読する。 |
| `~GUIManager()` | パネルを解放する前に、シーンのリンクを解除し、エディターのバスの購読をキャンセルし、エクスプローラーからクリップボードとドロップの受信側を取り除く。 |
| `void bindScene(SceneRegistry * scene,EditorController * editor,EventBus * events,std::function<DimensionProyecto ()> dimensionProvider={})` | 階層、ステータスバー、インスペクタ、アニメーションとエフェクトのワークスペースを、指定されたシーンレジストリ、エディタのコントローラ、イベントバスに関連付ける。インスペクタにはオーディオエンジンと、受け取った場合はプロジェクトの次元のプロバイダも渡す。 |
| `void unbindScene()` | シーン、エディター、オーディオエンジン、マテリアルプレビューへの参照を無効化し、階層、ステータスバー、インスペクター、ワークスペース、メニューバーの callback をそれらから切り離す。シーンを破棄する前に呼び出す必要がある。 |
| `EditorEventBus * getEditorEventBus()` | マネージャーが所有するエディターの内部イベントバスを返す。 |
| `MenuGUI * getMenuGUI()` | エンジンの開始メニューのファサードを返す。 |
| `TreeFilesInterface * getTreeFilesGUI()` | ファイルエクスプローラーのツリーパネルを返す。 |
| `SettingsObjectInterface * getSettingGUI(GameObject * gameObject)` | オブジェクトインスペクターを返す。`nullptr` を渡すと非表示にし、オブジェクトを渡すとエディターコントローラーを割り当て、現在のものと異なる場合は検査対象のオブジェクトを切り替えて表示する。 |
| `void removeSettingsGUI()` | オブジェクトインスペクターを非表示にする。 |
| `SceneMenuBarInterface * getMenuBarGUI()` | シーンのメニューバーを返す。 |
| `SceneMenuBarInterface * getMenuBarGUI(bool * targetBool)` | `targetBool` をメニューバーの有効化フラグとして割り当て、バーを返す。 |
| `SceneSelectedInterface * getSelecteableGUI()` | シーンの階層パネルを返す。 |
| `ContentFolderInterface * getContentFolderGUI()` | ファイルエクスプローラーのフォルダ内容パネルを返す。 |
| `DockSpaceInterface * getDockSpaceGUI()` | エディターのウィンドウを配置するドックパネルを返す。 |
| `IconosGUI * getIconosGUI()` | GUI のアイコンマネージャーを返す。 |
| `StatusBarInterface * getStatusBarGUI()` | エディターのステータスバーを返す。 |
| `TerminalInterface * getTerminalGUI()` | コンソールウィンドウを返す。 |
| `EditorTextoInterface * getEditorTextoGUI()` | テキストエディターのウィンドウを返す。 |
| `PanelesModsInterface * getPanelesModsGUI()` | 読み込まれた mod が提供するパネルのコンテナを返す。 |
| `AnimacionesParticulasInterface * getAnimacionesParticulasGUI()` | アニメーションとパーティクルのワークショップのウィンドウを返す。 |
| `PanelEscenas * getPanelEscenasGUI()` | プロジェクトのシーンパネルを返す。 |
| `EditorAnimaciones * getEditorAnimacionesGUI()` | アニメーションのワークスペースを返す。 |
| `EditorEfectos * getEditorEfectosGUI()` | エフェクトのワークスペースを返す。 |
| `EditorSprites * getEditorSpritesGUI()` | スプライトのワークスペースを返す。 |
| `EspacioTrabajoEditor espacioActivo() const` | アクティブなエディターのワークスペースを返す。 |
| `void setEspacioActivo(EspacioTrabajoEditor espacio)` | アクティブなワークスペースを変更する。シーンのワークスペースを離れるときに dock のタブの状態をキャプチャし、戻るときにその復元を要求する。メニューバーも更新する。ワークスペースが変わらない場合は何もしない。 |
| `void setTextureManager(TextureManager * manager)` | スプライトとエフェクトのワークスペースにテクスチャマネージャーを割り当てる。 |
| `IEstadoInterfaz * getEstadoInterfaz()` | 入力モジュールが参照する、ImGui のキーボードとマウスのキャプチャ状態を返す。 |
| `SidebarOrbitaGUI * getSidebarOrbitaGUI()` | カメラの軌道半径を表示するサイドバーを返す。 |
| `void setAudioEngine(AudioEngine * motor)` | シーンのオーディオエンジンを保存し、オーディオコンポーネント用にインスペクターへ渡す。 |
| `void setPreviewMaterial(IPreviewMaterial * preview)` | シーンのマテリアルプレビューサービス（`nullptr` も可）を保存し、インスペクターに渡す。 |
| `void registrarVentana(GeneralUserInterface * ventana)` | ウィンドウが `nullptr` でなく、まだ登録されていなければ中央レジストリに追加する。その表示状態は永続化されるようになり、名前で切り替えられる。 |
| `void configurarProyecto(const std::string & nombreProyecto)` | プロジェクト `nombreProyecto` 用に GUI を準備する。シーンワークスペースに戻り、テキストエディターのファイルを閉じ、コンソールのディレクトリを設定し、ファイルエクスプローラーとアニメーション、エフェクト、スプライトの各ワークスペースにプロジェクトの `src` フォルダを設定する。 |
| `void setDimensionProyecto(DimensionProyecto dimension)` | プロジェクトの次元（2D または 3D）を保存し、アニメーションのワークスペースに伝播する。 |
| `void restaurarEstadosVentanas(const std::map<std::string,bool> & estados)` | 登録済みの各ウィンドウに、その名前で保存された表示状態を適用する。テキストエディターはエントリがない場合は非表示になる。マップにある mod のパネルの状態も復元する。 |
| `std::map<std::string,bool> obtenerEstadosVentanas() const` | ウィンドウ名でインデックス付けされた、登録済みの各ウィンドウと各 mod パネルの現在の表示状態のマップを返す。 |
| `void setEstadoVentana(const std::string & nombre,bool abierta)` | その名前で登録されたウィンドウの表示状態を変更する。テキストエディターが開かれる場合はフォーカスを要求する。登録済みのパネルがどれも一致しない場合は、その名前の mod パネルに状態を適用する。 |
| `void sincronizarVentanasMenu(bool ventanaCamarasAbierta=false)` | ウィンドウメニューのチェックボックスを、`ventanaCamarasAbierta` に従うカメラウィンドウを含む各ウィンドウの現在の表示状態と mod パネルのリストで更新する。ウィンドウのキーが前のフレームと同じならメニューのマップの値だけを変え、変わっていればマップを作り直す。mod パネルのリストは変わったときだけ置き換える。フレームごとに一度呼ばれる。 |
