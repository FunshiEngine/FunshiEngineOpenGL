# API リファレンス — Proyectos

[Español](Proyectos.md) · [English](Proyectos.en.md) · [Português](Proyectos.pt.md) · [Русский](Proyectos.ru.md) · [Deutsch](Proyectos.de.md) · **日本語**

エディターにおけるアクティブなプロジェクトのライフサイクル。スタートメニューからの要求に応じてプロジェクトに入る、作成する、名前を変更する、インポートする、削除する操作を行い、そのシーンと設定を保存し、インデックスを通じてプロジェクトの複数のシーンを管理する。プロジェクトごとの ImGui レイアウトの扱い（`LayoutInterfazProyecto`）と、`Memory/` のファイルの外部変更の監視（`VigilanteArchivosMemory`）を含む。

`FunshiEngineGL/src/` の各ファイルについて、そのクラス・構造体・共用体・列挙型を示し、各型の下にすべてのメンバー関数の表を置きます。型に属さない関数(フリー関数、名前空間レベルの関数、ファイル内部の関数)は各ファイルの末尾に示します。

## [`Proyectos/GestorDeProyectos.h`](../../FunshiEngineGL/src/Proyectos/GestorDeProyectos.h)

### `class GestorDeProyectos`

エディタのアクティブなプロジェクトを統括する。起動時に準備し、設定・ウィンドウ・シーンを復元して別のプロジェクトに入り、`MenuGUI` の要求（開く、作成、名前変更、削除、関連付け解除、インポート）を実行し、プロジェクトとシーンを保存し、ファイルの移動時にパスを書き換える。さらにプロジェクトのシーンインデックス（開く、作成、複製、名前変更、削除、初期シーンの指定）を管理し、`VigilanteArchivosMemory` が検出した外部の変更を適用する。`EditorConfig`、`GameScene`、`GUIManager`、`MenuGUI` を注入によって受け取る。

| 関数 | 説明 |
|---|---|
| `GestorDeProyectos(EditorConfig & config,GameScene * escena,GUIManager * gui,MenuGUI * menu)` | 設定、シーン、GUI マネージャ、メニューのファサードへの所有権のない参照を保存する。アクティブなプロジェクトはない状態で始まる。 |
| `const std::string & proyectoActual() const` | アクティブなプロジェクトの名前を返す。ない場合は空である。 |
| `void fijarProyectoActual(const std::string & nombre)` | 何も読み込まずに、アクティブなプロジェクトの名前を割り当てる。 |
| `bool hayProyecto() const` | アクティブなプロジェクトがある場合に `true` を返す。 |
| `void fijarAlCambiarProyecto(std::function<void ()> cb)` | アクティブなプロジェクトが読み込まれるか変わるたびに呼び出される関数を登録する。 |
| `void fijarImguiIO(ImGuiIO * io)` | 起動時にマネージャーの後で作成された `ImGuiIO` を、レイアウトマネージャーに渡す。 |
| `void aplicarImguiIniDelProyectoActual()` | ImGui がアクティブなプロジェクトのレイアウトファイルを使うようにする。プロジェクトがない場合はファイルを使わない。 |
| `void prepararProyectoAlArrancar()` | アクティブなプロジェクトがある場合、そのフォルダー構成を確保し、アクセスを記録し、診断ログをプロジェクトに向け、設定とシーンインデックスを再読み込みし、GUI とシーンを設定し、メニューバーを更新し、シーンビューにフォーカスして、プロジェクトの変更を通知する。 |
| `void guardarProyectoCompleto(bool forzarGuardarEscena=true)` | 開いているシーンを保存し（`forzarGuardarEscena` の場合は常に、それ以外は変更がある場合のみ）、メニュー、ウィンドウ、ギズモ、カメラの現在値を設定に取り込み、全般設定とプロジェクト設定を保存して、ステータスバーにメッセージを表示する。アクティブなプロジェクトがない場合は、保存するものがないことを通知するだけである。 |
| `void sincronizarProyectoDesdeMenu()` | 選択された名前がアクティブなものと異なる場合、メニューからのプロジェクト要求を実行する。保留中の名前変更があればフォルダの名前を変更して切り替え、そうでなければフォルダの有無に応じてプロジェクトを開くか作成する。その前にアクティブなプロジェクトの状態を保存し、新しいプロジェクトの次元を永続化する。既存のフォルダ上での作成や存在しないフォルダを開くことは拒否し、メニューの意図と場所は常に消費する。 |
| `void eliminarProyectoDesdeMenu()` | プロジェクトの削除（フォルダを削除する）または関連付け解除（レジストリから取り除く）の要求を処理し、ショートカットのプロファイルとリストを更新する。それがアクティブなプロジェクトであった場合は、プロジェクトなしの状態に戻り、アセットルートとレイアウトをクリアする。 |
| `void importarProyectoDesdeMenu()` | インポート要求がある場合、ソースを再度解析し、要求された場所にコピーするか元の場所でリンクして、結果をメニューに残す。成功した場合はアクティブなプロジェクトの状態を保存し、インポートしたプロジェクトに入る。 |
| `void reflejarProyectoEnMenuBar() const` | エクスポートダイアログのために、アクティブなプロジェクトと、それが 2D かどうかをメニューバーに伝える。プロジェクトがない場合は何もしない。 |
| `void manejarArchivosReubicados(const std::string & rutaAnterior,const std::string & rutaNueva)` | シーン内の `rutaAnterior` 配下を指していたリソースのパスを `rutaNueva` 配下を指すように書き換え、変更があった場合は直ちにシーンを保存する。 |
| `const IndiceEscenas::Indice & indiceEscenas() const` | アクティブなプロジェクトのシーンインデックスを返す。 |
| `const IndiceEscenas::Entrada & escenaActual() const` | 開いているシーンのインデックスのエントリを返す。現在の識別子がインデックスにない場合は初期シーンを返す。 |
| `std::string prefijoEscenaActual() const` | プロジェクト内で開いているシーンのファイルのパスプレフィックスを返す。 |
| `std::string rutaBBDDEscenaActual() const` | 開いているシーンのオブジェクトインデックス（`BBDDObjetos.txt`）のパスを返す。 |
| `std::string rutaDirEscenaActual() const` | 開いているシーンのオブジェクトファイルを含むフォルダを返す。 |
| `bool abrirEscena(const std::string & id,bool guardarAntes)` | プロジェクトの別のシーンを開く。任意で現在のシーンを保存し、そのアクティブカメラと編集用カメラを保持し、遷移先のシーンのカメラを復元し、シーンを読み込み、設定を保存する。プロジェクトがない場合、id が存在しない場合、またはゲームが実行中の場合は `false` を返し、すでに開いているシーンの場合は `true` を返す。 |
| `bool crearEscena(const std::string & nombre,bool guardarAntes,std::string & error)` | シーンをインデックスに追加し、そのフォルダを作成し、インデックスを書き出し、シーンを開いてディスクに保存する。プロジェクトがない場合、ゲームが実行中の場合、または検証、フォルダ作成、書き込みに失敗した場合は、`error` に理由を設定して `false` を返す。 |
| `bool duplicarEscena(const std::string & id,const std::string & nombre,std::string & error)` | シーン `id` のファイルをディスク上でコピーして新しいシーンを作成し（開いているシーンであれば先に保存する）、インデックスに追加する。シーンが存在しない場合や、コピーまたはインデックスの書き込みに失敗した場合は、部分的なコピーを削除し、`error` に理由を設定して `false` を返す。 |
| `bool renombrarEscena(const std::string & id,const std::string & nombre,std::string & error)` | インデックス内のシーンの表示名を変更し、ディスクに書き込む。検証または書き込みに失敗した場合は、メモリ上のインデックスを変更せず、理由を `error` に入れて `false` を返す。 |
| `bool borrarEscena(const std::string & id,std::string & error)` | インデックスからシーンを取り除いて書き込み、その後そのファイルと保存された状態を削除する。存在しない場合、開いているシーンである場合、またはインデックスの書き込みに失敗した場合は、`error` に理由を設定して `false` を返す。 |
| `bool marcarEscenaInicial(const std::string & id,std::string & error)` | シーンをゲームの開始シーンとしてマークし、インデックスを書き込む。検証または書き込みに失敗した場合は `false` を返し、理由を `error` に格納する。 |
| `void fijarAlCambiarEscena(std::function<void ()> cb)` | 開いているシーンまたはシーンインデックスが変わったときに呼び出される関数を登録する。 |
| `void revisarArchivosExternosProyecto(float dt)` | `Memory/` の監視を更新し、設定またはインデックスの外部変更を記録する。ゲームモード外では外部の設定を適用してインデックスを再読み込みし、開いていたシーンが消えた場合は初期シーンを開く。 |
| `void revisarIndiceEscenasExterno()` | ステップ 0.016 s で `revisarArchivosExternosProyecto` を呼び出す。 |
| `void notificarConfigProyectoGuardada()` | 自身による保存の後、プロジェクト設定をディスクと同期済みとしてマークし、外部の変更として扱われないようにする。 |
| `CatalogoEscenasJuego::Catalogo catalogoJuego()` | インデックスと設定がディスク上で変更されていれば再読み込みし、実行中のゲーム向けに、各シーンのアクティブカメラを含むシーンカタログを返す。プロジェクトがない場合は空を返す。 |
| `void fijarArrancarEnEscenaInicial(bool inicial)` | インデックスの読み込み時に、エディターで最後に開いたシーンの代わりに初期シーンを開くかどうかを示す。 |
| `void configurarVigilanteMemory()` | 待機中の外部変更を消去し、アクティブなプロジェクトの `Memory/` フォルダ、設定、インデックスを対象に監視機構を設定する。プロジェクトがない場合は監視機構をクリアする。 |
| `void recordarSelloIndice()` | シーンインデックスをディスクと同期済みとしてマークする。 |
| `void recordarSelloConfig()` | プロジェクト設定をディスクと同期済みとしてマークする。 |
| `bool refrescarIndiceDesdeDiscoSiCambio()` | ディスク上のインデックスが変わっていれば読み直し、同期済みとしてマークする。置き換えた場合は `true` を返し、プロジェクトがない場合、変わっていない場合、または読み込めなかった場合は `false` を返す。 |
| `void aplicarConfigExternaEnEditor()` | エディタの外部で変更されたプロジェクトの設定を再読み込みし、変更があればウィンドウ、ギズモ、アクティブカメラ、編集用カメラをシーンと GUI に適用する。 |
| `void cargarIndiceEscenas()` | プロジェクトのシーンインデックスを読み込み（破損している場合はデフォルトのインデックスを使用する）、監視機構を設定して、開くシーンを選択する。要求があれば初期シーンを、そうでなければ最後に開いたシーンがまだ存在する場合はそれを選ぶ。さらに、そのシーンに保存されたカメラを調整する。 |
| `bool escribirIndiceEscenas(std::string & error)` | シーンインデックスをディスクに書き出し、同期済みとしてマークする。失敗した場合は `error` に理由を設定して `false` を返す。 |
| `void cargarEscenaActual()` | 元に戻す履歴をクリアし、次元を設定し、開いているシーンを読み込み、保存されたアクティブカメラと編集用カメラを適用する。 |
| `void guardarEstadoActivo()` | アクティブなプロジェクトがある場合、ウィンドウ、ギズモ、カメラの状態をその設定に保存し、ディスクに書き込む。 |
| `void entrar(const std::string & destino)` | アクティブなプロジェクトを `destino` に切り替える。アクセスを記録し、アセットルートを設定し、グローバルなレジストリとキャッシュをクリアし、レイアウトを切り替え、設定とインデックスを読み込み、ウィンドウを復元し、正しい次元でシーンを読み込み、ギズモとカメラを適用して、プロジェクトとシーンの変更を通知する。 |
| `void procesarCargaIniDiferida()` | プロジェクトのレイアウトの保留中の読み込みを実行する。`ImGui::NewFrame()` の後に呼び出す必要がある。 |
| `void enfocarVistaEscenaAlEntrar()` | シーンワークスペースを有効にし、テキストエディターを閉じて、レイアウトが読み込まれたらシーンビューのタブにフォーカスするよう要求する。 |
| `void aplicarFocoVistaEscenaSiPendiente()` | 保留中の要求があり、レイアウトがすでに読み込まれていれば、シーンビューのタブにフォーカスする。 |

## [`Proyectos/GestorDeProyectosEscenas.cpp`](../../FunshiEngineGL/src/Proyectos/GestorDeProyectosEscenas.cpp)

### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `std::string bbddDe(const std::string & prefijo)` | シーンのオブジェクトインデックスのパスを返す。プレフィックスの後に `BBDDObjetos.txt` が続く。 |
| `std::string manifiestoDe(const std::string & prefijo)` | シーンのアセットマニフェストのパスを返す。プレフィックスの後に `SceneAssets.json` が続く。 |
| `std::string carpetaDe(const std::string & prefijo)` | シーンのオブジェクトフォルダ、すなわちプレフィックスの後に `/` を付けたものを返す。 |

## [`Proyectos/LayoutInterfazProyecto.h`](../../FunshiEngineGL/src/Proyectos/LayoutInterfazProyecto.h)

### `class LayoutInterfazProyecto`

アクティブなプロジェクトの `Memory/` フォルダに保存される ImGui のレイアウトファイル（`imgui.ini`）を管理する。ImGui が使用するファイルを決め、離れるプロジェクトのレイアウトを書き出し、入ってくるプロジェクトのレイアウトをそのウィンドウが存在する次のフレームで読み込む。

| 関数 | 説明 |
|---|---|
| `void fijarImguiIO(ImGuiIO * io)` | レイアウトファイルを設定する対象の `ImGuiIO` を割り当てる。 |
| `void aplicarProyecto(const std::string & nombreProyecto)` | 指定されたプロジェクトの `imgui.ini` を ImGui のレイアウトファイルとして設定する。名前が空の場合はファイルを使わない。 |
| `void conmutarProyecto(const std::string & nombreProyecto)` | 現在のレイアウトを書き出し、指定したプロジェクトのレイアウトを適用して、その遅延読み込みとシーンビューへのフォーカスを予約する。 |
| `void volcarLayoutVigente()` | ImGui のアクティブなファイルがあれば、現在のレイアウトをそこにディスク書き込みする。 |
| `void procesarCargaDiferida()` | 保留中の読み込みがある場合、`ImGui::LoadIniSettingsFromDisk` でディスクからレイアウトを読み込み、ドッキングを維持するようにドックノードを現在のフレームで生存しているものとしてマークする。 |
| `void pedirFocoVistaEscena()` | 「Vista de escena」タブにフォーカスする要求を記録する。 |
| `void aplicarFocoVistaEscenaSiPendiente()` | フォーカスの要求があり、保留中の読み込みが残っていなければ、ドック内のシーンビューのタブを選択してフォーカスを与える。ウィンドウがまだ存在しない場合は待機する。 |

## [`Proyectos/VigilanteArchivosMemory.h`](../../FunshiEngineGL/src/Proyectos/VigilanteArchivosMemory.h)

### `class VigilanteArchivosMemory`

`Memory/` 内の `ConfiguracionProyecto.json` と `Escenas.json` の外部変更を、スタンプ（存在、日付、サイズ）を比較して検出する。ディスクを照会するタイミングを知るために `FileSystemWatcher` を使用し、予備のポーリングと、変更を報告する前の安定化時間を持つ。コピーはできない。

| 関数 | 説明 |
|---|---|
| `VigilanteArchivosMemory()` | デフォルトコンストラクタ。未設定の監視器を作成する。 |
| `~VigilanteArchivosMemory()` | デフォルトのデストラクター。所有する `FileSystemWatcher` を解放する。 |
| `VigilanteArchivosMemory(const VigilanteArchivosMemory &) = delete` | 削除されたコピーコンストラクタ。`VigilanteArchivosMemory` はコピーできない。 |
| `VigilanteArchivosMemory & operator =(const VigilanteArchivosMemory &) = delete` | 削除されたコピー代入演算子。`VigilanteArchivosMemory` はコピーできない。 |
| `void configurar(const std::string & directorioMemory,const std::string & rutaConfig,const std::string & rutaIndice,float debounceSegundos=0.15f)` | 設定とインデックスのパス、および安定化時間を設定し、`Memory/` フォルダが存在すればそれを対象とする `FileSystemWatcher` を作成して、現在のスタンプを同期済みとして扱う。 |
| `void limpiar()` | ウォッチャーを解放し、未設定の状態に戻る。 |
| `void marcarConfigSincronizada()` | ウォッチャーの通知を消費し、設定の現在のスタンプを同期済みとして取り込み、進行中の安定化を破棄する。 |
| `void marcarIndiceSincronizado()` | ウォッチャーの通知を消費し、インデックスの現在のスタンプを同期済みとして取り込み、進行中の安定化を破棄する。 |
| `void actualizar(float dt,bool & outCambioConfig,bool & outCambioIndice)` | `dt` だけ進め、スタンプを照会するかどうかを決める。watcher がアクティビティを通知したとき、または予備のポーリングの期限（ネイティブ監視ありで 2.5 秒、なしで 0.5 秒）が来たときに照会する。設定またはインデックスが安定的に変化したかどうかを出力に書き込む。 |
| `bool configCambioEnDisco() const` | 設定の現在のスタンプを計算し、同期済みのものと異なる場合は `true` を返す。 |
| `bool indiceCambioEnDisco() const` | インデックスの現在のスタンプを計算し、同期済みのものと異なる場合に `true` を返す。 |
| `static SelloArchivo calcularSello(const std::string & ruta)` | `ruta` の通常ファイルのスタンプ（存在、ナノ秒単位の日時、サイズ）を返す。パスが空の場合、または通常ファイルでない場合は存在しないことを示すスタンプを返す。 |
| `bool evaluarArchivo(EstadoArchivo & estado,float dt,bool revisarSello)` | `revisarSello` の場合は現在のスタンプを同期済みのものと比較し、安定化を開始または再開する。スタンプが安定化時間の間変わらなければ、同期済みのものと異なる場合に `true` を返し、それ以外の場合はすべて `false` を返す。 |

### `struct VigilanteArchivosMemory::SelloArchivo`

変更を検出するためのファイルのフィンガープリント。存在するかどうか、ナノ秒単位の更新日時、バイト単位のサイズを持つ。

| 関数 | 説明 |
|---|---|
| `bool operator ==(const SelloArchivo & otro) const` | 存在、日時、サイズが一致する場合に `true` を返す。 |
| `bool operator !=(const SelloArchivo & otro) const` | 3 つのフィールドのいずれかが異なる場合に `true` を返す。 |

### `struct VigilanteArchivosMemory::EstadoArchivo`

ファイルの監視状態。パス、最後に同期したスタンプ、最後に観測したスタンプ、待機中の安定化時間のアキュムレータを持つ。
