# API リファレンス — GUI

[Español](GUI.md) · [English](GUI.en.md) · [Português](GUI.pt.md) · [Русский](GUI.ru.md) · [Deutsch](GUI.de.md) · **日本語**

エディターの ImGui ウィンドウの基盤と、その名前の一元的なレジストリ。`GeneralUserInterface` はパネルが実装する、開く、内容を描画する、閉じるというサイクルを定義し、`WindowNames` は dock とパネルが共有する内部識別子と翻訳済みタイトルを提供する。

`FunshiEngineGL/src/` の各ファイルについて、そのクラス・構造体・共用体・列挙型を示し、各型の下にすべてのメンバー関数の表を置きます。型に属さない関数(フリー関数、名前空間レベルの関数、ファイル内部の関数)は各ファイルの末尾に示します。

## `GUI/` 直下のファイル

### [`GUI/GeneralUserInterface.h`](../../FunshiEngineGL/src/GUI/GeneralUserInterface.h)

#### `class GeneralUserInterface`

エディタの ImGui ウィンドウの抽象基底クラス。内部名、表示状態、ウィンドウのフラグを保持する。`initGUI()` と `endGUI()` がウィンドウを開閉し、各派生パネルは `contentGUI()` と `printGUI()` を実装する。

| 関数 | 説明 |
|---|---|
| `GeneralUserInterface(string nameGUI,bool stateGUI,ImGuiWindowFlags flagGUI)` | 内部名、初期の表示状態、ImGui のフラグでウィンドウを構築する。 |
| `virtual ~GeneralUserInterface() = default` | デフォルトの仮想デストラクター。 |
| `void setNameGui(string nameGUI)` | ウィンドウの内部名を置き換える。 |
| `void setStateGui(bool stateGUI)` | ウィンドウの表示状態（開いているか閉じているか）を変更する。 |
| `const string & getNameGui() const` | ウィンドウの内部名への const 参照を返す。 |
| `bool getStateGui() const` | ウィンドウの表示状態を返す。 |
| `ImGuiWindowFlags getFlagGui() const` | ウィンドウの ImGui フラグを返す。 |
| `virtual void initGUI()` | `WindowNames::titulo` の翻訳済みタイトル、表示状態（閉じたときに ImGui が `false` にすることがある）、フラグを使って、`ImGui::Begin` でウィンドウを開く。 |
| `virtual void contentGUI() = 0` | 純粋仮想メソッド。開いているウィンドウ内にパネルの内容を描画する。 |
| `virtual void printGUI() = 0` | 純粋仮想メソッド。現在のフレームでパネルのウィンドウ全体を描画する。 |
| `virtual void endGUI()` | `ImGui::End` でウィンドウを閉じる。 |

### [`GUI/RutasAbiertas.h`](../../FunshiEngineGL/src/GUI/RutasAbiertas.h)

#### `class RutasAbiertas::FormaCacheada`

ワークスペースで開いているパスの正規形。一度計算し、パスが同じ間は再利用する。

| 関数 | 説明 |
|---|---|
| `const std::filesystem::path & de(const std::string & ruta)` | `ruta` の正規形を返す。計算するのは初回か、`ruta` が前回と異なるときだけ。 |

#### `class RutasAbiertas::Consulta`

`coinciden` と同じ規則で、あるパスを一つ以上の開いているパスと比較する。問い合わせたパスの正規形は高々一度だけ計算し、各開いているパスの正規形はその `FormaCacheada` から取る。

| 関数 | 説明 |
|---|---|
| `explicit Consulta(const std::string & ruta)` | `ruta` の問い合わせを準備する。問い合わせを使う間、`ruta` は有効でなければならない。 |
| `bool coincide(const std::string & abierta,FormaCacheada & formaAbierta)` | 問い合わせたパスと `abierta` が同じファイルを指していれば（テキストとして等しいか、正規形が同じなら）`true` を返す。`abierta` が空なら `false`。 |

#### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `std::filesystem::path formaCanonica(const std::string & ruta)` | `weakly_canonical` で `ruta` の正規形を返す（`.`、`..`、および存在する部分のシンボリックリンクを解決する）。失敗した場合は空のパスを返す。 |
| `bool coinciden(const std::string & ruta,const std::string & abierta)` | `ruta` と `abierta` が同じファイルを指していれば `true` を返す。テキストとして等しいか、シンボリックリンク経由も含めて正規形が同じ場合である。空の開いているパスは何とも一致しない。 |
| `bool coinciden(const std::string & ruta,const std::filesystem::path & formaRuta,const std::string & abierta,FormaCacheada & formaAbierta)` | 前の関数と同じだが、`ruta` の正規形は `formaRuta` に計算済みで、`abierta` の正規形は `formaAbierta` から取る。 |
| `void calcularFormas(const std::vector<std::string> & rutas,std::vector<std::filesystem::path> & formas)` | `formas` の内容を、`rutas` の各パスの正規形で同じ順序に置き換える。 |
| `std::size_t formasCalculadas() noexcept` | プロセス開始から計算された正規形の数を返す。 |

### [`GUI/WindowNames.h`](../../FunshiEngineGL/src/GUI/WindowNames.h)

#### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `std::string titulo(const std::string & nombre)` | `ImGui::Begin` 用のタイトルを `<nombre traducido>###<nombre>` の形式で返す。これにより ImGui の ID は内部名のみに依存する。ウィンドウに翻訳可能なタイトルがない場合は名前をそのまま返す。 |
| `const char * nombreVisible(const std::string & nombre)` | 現在の言語でのウィンドウの表示名を返す。翻訳可能なタイトルを持たない場合は `nullptr` を返す。 |
| `std::string idImGui(const std::string & nombre)` | ImGui がウィンドウを検索またはドッキングする際に使う名前を返す。翻訳可能なタイトルを持つ場合は `###<nombre>`、それ以外は名前そのままである。 |
| `std::string parteId(const char * nombreImGui)` | ImGui のウィンドウ名の ID 部分を返す。`###` の後に続く部分で、そのシーケンスを含まない場合は名前全体である。 |

### [`GUI/WindowNames.cpp`](../../FunshiEngineGL/src/GUI/WindowNames.cpp)

#### `struct WindowNames::(無名)::TituloVentana`

タイトルの内部テーブルのペア。エディタのウィンドウの内部名と、その翻訳可能なタイトルの `Localizacion::Texto` キーを持つ。

#### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `const TituloVentana * buscar(const std::string & nombre)` | 翻訳可能なタイトルのテーブルで名前を線形探索し、そのエントリを返す。ウィンドウに翻訳可能なタイトルがない場合は `nullptr` を返す。 |

## GUI/DockSpaceGUI

ImGui に基づくエディターのルートのドッキングウィンドウ（DockSpace）。パネルの初期レイアウトを構築し、ドッキングされたウィンドウを領域内に保持し、ワークスペースの切り替え時にアクティブなタブとフォーカスを保存・復元する。

### [`GUI/DockSpaceGUI/DockSpaceInterface.h`](../../FunshiEngineGL/src/GUI/DockSpaceGUI/DockSpaceInterface.h)

#### `class DockSpaceInterface`

メインビューポートを覆う DockSpace を作成し、そこにエディタのパネル（オブジェクトツリー、シーン、ファイル、設定、シーンビュー、フォルダ、ターミナル、カメラリスト）を配置する ImGui インターフェース。フローティング状態になったウィンドウを再ドッキングするために各ウィンドウの最後の有効なノードを記憶し、復元のためにノードごとに選択されたタブを保存する。

| 関数 | 説明 |
|---|---|
| `DockSpaceInterface(bool stateGUI)` | 名前 `WindowNames::EditorDockSpace`、表示状態 `stateGUI`、フラグ `ImGuiWindowFlags_NoDocking` でインターフェースを構築する。 |
| `void initGUI() override` | DockSpace の ID を取得し、ノードがまだ存在しない場合は初期レイアウトを作成する。空間を左カラム（2 分割）、右カラム、下部の帯、中央ノードに分割し、各パネルをそれぞれのノードにドッキングして、それらのノードを各ウィンドウの最後の有効なドッキング先として登録する。 |
| `void contentGUI() override` | メインのビューポート上に、中央ノードを透過（`PassthruCentralNode`）にし `Widgets` のノードフラグを付けた DockSpace を描画し、その呼び出しの前後にエディターのタブスタイルを適用する。 |
| `void endGUI() override` | 空の実装。DockSpace は明示的なクローズを必要としない。 |
| `void printGUI() override` | `initGUI`、`contentGUI`、`endGUI` を順に実行する。 |
| `void repararVentanasFlotantes()` | 既知のパネルとプレビューウィンドウを走査する。DockSpace のリーフにドッキングされたままのものは最後の有効なノードを更新し、フローティングになったものはその最後のノードに、それが存在しなくなっていれば中央ノードまたは最初のリーフに再ドッキングする。マウスの左ボタンでドラッグ中のウィンドウは移動しない。 |
| `void capturarEstadoTabs()` | DockSpace に属する各リーフの選択されたタブと、ナビゲーションのフォーカスを持つウィンドウの ID（ポップアップまたはモーダルの場合を除く）を保存する。 |
| `void solicitarRestaurarEstadoTabs()` | 保存されたタブまたはフォーカスがあれば、続く 2 フレームの間にタブの復元をスケジュールする。 |
| `void cancelarRestauracionTabs()` | 予定されていたタブの復元を取り消す。 |
| `bool restauracionTabsPendiente() const` | タブの復元を待つフレームが残っているかどうかを示す。 |
| `void aplicarRestauracionTabsSiPendiente()` | 復元が予定されておりモーダルが表示されていない場合、各ノードで保存されたタブのうちまだ存在するものを再選択し、保存されたウィンドウがアクティブだった場合はそこにフォーカスを戻し、復元フレームを 1 減らす。 |

## GUI/EditorTexto

エンジンのエディターに統合されたテキストおよびコードエディター。`DocumentoTexto` はファイルをアトミックに読み込んで保存し、ディスク上の変更を検出する。`EditorTextoInterface` はタブ、言語ごとの構文ハイライト、検索、未保存の変更があるドキュメントを閉じる際の確認を備えたウィンドウを表示する。

### [`GUI/EditorTexto/DocumentoTexto.h`](../../FunshiEngineGL/src/GUI/EditorTexto/DocumentoTexto.h)

#### `class DocumentoTexto`

エンジンのエディタで開かれたテキストドキュメント。パス、最後に読み込みまたは保存した内容、ファイルの更新日時を保持する。どの拡張子をエンジン内で編集するか、それがどの言語に対応するかを決定し、アトミックに保存する。`EditorTextoInterface` の各タブが 1 つ保持する。

| 関数 | 説明 |
|---|---|
| `static bool esEditable(const std::string & ruta)` | ファイルの拡張子が、エンジンのエディターで開く形式のリスト（テキスト、C/C++ のコード、Java、Rust、Kotlin、Web、GLSL、Lua、JSON、YAML、INI、`.fnep`、`.log` など）に含まれる場合は `true` を返す。 |
| `static Lenguaje lenguajeDe(const std::string & ruta)` | ファイルの拡張子に対応する `Lenguaje` を返す。認識されない拡張子は `Texto` となる。 |
| `bool abrir(const std::string & ruta,std::string & error)` | ファイル全体をバイナリで読み込み、パスと更新日時とともに保存済みの内容として保持する。開けない場合は `false` を返し、`error` にパスを設定する。 |
| `bool guardar(const std::string & texto,std::string & error)` | `texto` を `.tmp` に書き込み、ファイルに名前を変更して上書きする。成功した場合は保存済みの内容と日時を更新する。書き込みまたは名前変更に失敗した場合は `false` を返し、パスを `error` に残す。 |
| `bool estaSucio(const std::string & textoActual) const` | `textoActual` が最後に保存した内容と異なる場合は `true` を返す。 |
| `bool cambioEnDisco() const` | ディスク上のファイルの更新日時が、開いたときまたは保存したときに記録したものと異なる場合に `true` を返す。 |
| `const std::string & ruta() const` | ドキュメントのパスを返す。 |
| `const std::string & textoGuardado() const` | 最後に読み込んだ、または保存した内容を返す。 |
| `std::string nombre() const` | ドキュメントのファイル名をフォルダーなしで返す。 |
| `static std::string extension(const std::string & ruta)` | ファイルの拡張子を、ドット付きの小文字で返す。 |
| `void recordarFecha()` | ディスク上のファイルの現在の更新日時を記録する。 |

#### `enum DocumentoTexto::Lenguaje`

拡張子に応じてドキュメントに関連付けられる言語：`Texto`、`Cpp`（Java、JavaScript、Rust、Kotlin も含む）、`C`、`Glsl` または `Lua`。

### [`GUI/EditorTexto/EditorTextoInterface.h`](../../FunshiEngineGL/src/GUI/EditorTexto/EditorTextoInterface.h)

#### `class EditorTextoInterface`

`GeneralUserInterface` から派生したエンジンのテキストエディタのウィンドウ。`TextEditor` によるシンタックスハイライト付きの複数のドキュメントタブ、Ctrl+S による保存、Ctrl+F による検索、ディスク上の外部変更の検出、未保存の変更があるドキュメントを閉じる際の確認を扱う。

| 関数 | 説明 |
|---|---|
| `EditorTextoInterface()` | コンストラクタ。名前 `WindowNames::EditorTexto` で、初期状態では閉じており、表示時にフォーカスを取らないウィンドウを登録する。 |
| `void abrir(const std::string & ruta)` | ファイルを新しいタブで開くか、すでに開いている場合は既存のタブにフォーカスし、ウィンドウを前面に表示する。拡張子に応じたハイライト、タブ幅 4、読み込んだ内容を設定する。開けない場合はエラーメッセージを表示する。 |
| `void cerrarTodas()` | すべてのタブを保存せずに閉じ、フォーカス、メッセージ、検索の内部状態をリセットする。 |
| `void solicitarFoco()` | 次のフレームでウィンドウを最前面に移すよう要求する。 |
| `bool focoSolicitado() const` | ウィンドウを前面に表示するよう要求された場合は `true` を返す。 |
| `std::size_t cantidadAbiertos() const` | 開いているタブの数を返す。 |
| `bool estaAbierto(const std::string & ruta) const` | 正規化したパスを比較し、ウィンドウが表示されていて、ファイルがいずれかのタブで開かれている場合は `true` を返す。 |
| `bool esArchivoActivo(const std::string & ruta) const` | ウィンドウが表示されていて、ファイルがアクティブなタブのものである場合は `true` を返す。 |
| `std::string rutaActiva() const` | アクティブなタブのドキュメントのパスを返す。ウィンドウが非表示の場合やアクティブなタブがない場合は空文字列を返す。 |
| `void contentGUI() override` | ウィンドウの内容を描画する。ディスク上の変更の確認、ツールバー、未保存マーク付きの並べ替え可能なタブ、再読み込みまたは無視の選択肢を持つ外部変更の通知、等幅フォントのコード領域とコピー・切り取り・貼り付け・全選択のコンテキストメニュー、ステータスバー、終了時のモーダルである。ウィンドウにフォーカスがあるときは Ctrl+S と Ctrl+F を処理する。 |
| `void printGUI() override` | スケーリングした 760 × 520 ピクセルの初期サイズでウィンドウを描画し、要求されていれば最前面に出して、表示中であれば `contentGUI` を呼び出す。 |
| `void guardar(Pestana & pestana)` | タブのテキストをディスクに保存する。成功した場合は変更マークと外部変更マークをクリアして保存通知を表示し、失敗した場合はエラーメッセージを表示する。 |
| `void recargar(Pestana & pestana)` | タブのファイルを読み直してエディターのテキストを置き換え、未保存の変更を破棄する。外部変更マークは常にクリアする。 |
| `void cerrar(std::size_t indice)` | 指定したインデックスのタブを閉じ、アクティブなインデックスが範囲外になる場合は調整する。 |
| `void revisarDisco()` | 最大で 1 秒に 1 回、開いているファイルがディスク上で変更されたかを確認する。未保存の変更がないものは再読み込みし、未保存の変更があるものには警告マークを付ける。 |
| `void aplicarPaletaTema(TextEditor & editor) const` | ImGui の現在のスタイルのテキスト色の明るさに応じて、ダークまたはライトのパレットをエディタに適用する。 |
| `void dibujarBarraHerramientas()` | 保存（変更がある場合は強調表示）、再読み込み、元に戻す、やり直す、検索のボタンを持つツールバーを描画し、右側に未保存の変更のインジケーターまたは最後のメッセージを表示する。 |
| `void dibujarBarraBusqueda(Pestana & pestana)` | 検索バーが有効であれば描画する。テキストフィールド（Enter で検索、Shift+Enter で逆方向）、前へと次へのボタン、一致数、およびそれを閉じるボタンまたは Escape である。 |
| `void dibujarBarraEstado(const Pestana & pestana)` | 下部のステータスバーを描画する。短いパス（完全なパスをコピーするコンテキストメニュー付き）と、右側にカーソルの行と列、行数、エンコーディング、言語を表示する。 |
| `void dibujarEstadoVacio()` | エディターのタイトルと、開いているファイルがないという通知を含むカードを中央に描画する。 |
| `void dibujarModalCerrar()` | 変更のあるタブが閉じるよう要求している場合、保存して閉じる、変更を破棄して閉じる、またはキャンセル（Escape でも可）を選べるモーダルを表示する。 |
| `void buscarEnPestana(Pestana & pestana,bool haciaAtras)` | ASCII の大文字小文字を区別せずにドキュメント内でフィルタのテキストを探し、一致数を数え、カーソルを基準に次または前の一致を選択する。先頭または末尾で折り返す。 |
| `~EditorTextoInterface() = default` | デフォルトのデストラクター。タブとそのエディターを解放する。 |

#### `struct EditorTextoInterface::Pestana`

エディタのタブの状態。ドキュメント、正規化されたパス、`TextEditor` コントロール、言語名、未保存の変更があるかどうか、ディスク上のファイルが変更されたかどうかを持つ。

### [`GUI/EditorTexto/EditorTextoInterface.cpp`](../../FunshiEngineGL/src/GUI/EditorTexto/EditorTextoInterface.cpp)

#### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `std::string extensionMinusculas(const std::string & ruta)` | ファイルの拡張子を、ドット付きの小文字で返す。 |
| `TextEditor::LanguageDefinition definicionJava()` | C++ の定義をベースに、Java のキーワードと `String`、`List`、`Comportamiento` などの既知の型を加えた、コードエディター用の Java 言語定義を返す。 |
| `TextEditor::LanguageDefinition definicionKotlin()` | C++ の定義をベースに Kotlin のキーワードを加えた、コードエディター用の Kotlin 言語定義を返す。 |
| `TextEditor::LanguageDefinition definicionRust()` | C++ の定義をベースに Rust のキーワードを加えた、コードエディター用の Rust 言語定義を返す。 |
| `TextEditor::LanguageDefinition definicionJson()` | 文字列、数値、識別子、句読点の正規表現を持ち、コメントがなく、キーワード `true`、`false`、`null` を持つ、コードエディター用の JSON 言語定義を返す。 |
| `TextEditor::LanguageDefinition definicionParaRuta(const std::string & ruta,std::string & nombreSalida)` | 拡張子に応じてファイルをハイライトするための言語定義（Java、Kotlin、Rust、JSON、C++、C、GLSL、Lua または JavaScript）を返し、その表示名を `nombreSalida` に書き込む。その他の拡張子には、名前が `HTML`、`CSS`、`Markdown` または `Texto` のプレーンな定義を返す。 |
| `TextEditor::Palette construirPaletaModerna(bool oscuro)` | コードエディターのカラーパレットをダークまたはライトのバリアントで構築する。カーソルと選択には ImGui のアクティブなアクセントカラーを使う。 |
| `std::string textoNormalizado(const TextEditor & editor,const std::string & original)` | 元の内容が改行で終わっていなかったときにコントロールが追加する末尾の改行を除いた、エディターのテキストを返す。 |
| `std::string rutaCorta(const std::string & ruta)` | パスの短縮形 `carpeta/archivo` を返す。親フォルダがない場合はファイル名のみを返す。 |
| `std::string minusculasAscii(std::string s)` | ASCII 文字を小文字に変換した文字列を返す。 |
| `std::string normalizarRutaComparacion(const std::string & ruta)` | 比較のためにパスを正規化する。正規形または字句的に正規化した形で、区切り文字は `/` とする。入力が空の場合は空文字列を返す。 |

## GUI/EfectosGUI

ビジュアルエフェクト専用のエディターウィンドウ。パーティクルプロファイルと `Transform` のアニメーションクリップを設定し、プロジェクトの assets に JSON ファイルとして保存できるエフェクト工房を含む。

### [`GUI/EfectosGUI/AnimacionesParticulasInterface.h`](../../FunshiEngineGL/src/GUI/EfectosGUI/AnimacionesParticulasInterface.h)

#### `class AnimacionesParticulasInterface`

`GeneralUserInterface` から派生したエディタのウィンドウ（エフェクト工房）で、2 つのビューを持つ。一方は独自のパーティクルプロファイル（寿命、速度、加速度、摩擦、テクスチャ、サイズと色のカーブ）を編集して `Particulas/` に `.json` として生成し、もう一方は `ClipAnimacion` を編集して `Animaciones/` に `.anim.json` として保存する。シーンの選択に依存せず、既存のファイルをドラッグして読み込める。

| 関数 | 説明 |
|---|---|
| `AnimacionesParticulasInterface()` | コンストラクタ。名前 `WindowNames::AnimacionesParticulas` で、デフォルトでは閉じた状態かつ ImGui のフラグなしでウィンドウを登録する。 |
| `void contentGUI() override` | ウィンドウの内容を描画する。パーティクルとアニメーションを切り替えるセグメント化されたセレクターを持つバー、選択されたビュー、および存在すれば、エラーまたは成功として色付けされた最後の操作のメッセージである。 |
| `void printGUI() override` | 開いている場合はパネルのスタイルでウィンドウを描画し、内容は `contentGUI` に委譲する。 |
| `void pestanaParticulas()` | パーティクルビューを描画する。一般データ、サイズと色のカーブ、ファイルの読み込みと生成の領域である。 |
| `void pestanaAnimaciones()` | アニメーションビューを描画する。クリップの名前とループ、時間・イージング・任意のチャンネルを持つキーフレームのリスト、キーフレームを追加・削除するボタン、ドラッグした `.anim.json` を読み込む領域、クリップを生成するボタンである。 |
| `void dibujarDatosGenerales()` | プロファイルの一般データ（名前、寿命と速度の範囲、加速度、摩擦）のボックスと、テクスチャのフィールドを描画する。テクスチャのフィールドは有効な画像のドラッグを受け付けてその相対パスを保存し、削除もできる。 |
| `void dibujarCurvaTamanos()` | 生成時のサイズカーブを描画する。点の数のフィールド（0〜64）はリストのサイズを変更して 1 で埋め、点ごとにフィールドを描画する。 |
| `void dibujarCurvaColores()` | 生成時の色カーブを描画する。点の数のフィールド（0〜64）はリストのサイズを変更して不透明な白で埋め、点ごとに RGBA セレクターを描画する。 |
| `void dibujarZonaCarga()` | ファイルのボックスを描画する。プロファイル `.json` をエディターに読み込んで結果を報告するドロップ先、ファイル名のフィールド、`generarPerfil` を呼び出すボタンである。 |
| `void generarPerfil()` | プロファイルをプロジェクトのアセットルート内の `Particulas/<nombre>.json` に保存し、結果をウィンドウのメッセージに残す。名前が空の場合や許可されていない文字を含む場合、開いているプロジェクトがない場合、ファイルがすでに存在する場合、または書き込めない場合は、エラーメッセージとともに失敗する。 |
| `void generarClipAnimacion()` | クリップをアセットルート内の `Animaciones/<nombre>.anim.json` に保存するか、名前がそのベース名と一致する場合は読み込んだファイルを上書きし、結果をウィンドウのメッセージに残す。名前が空になる場合、許可されていない文字を含む場合、開いているプロジェクトがない場合、または書き込めない場合は、エラーメッセージとともに失敗する。 |

### [`GUI/EfectosGUI/AnimacionesParticulasInterface.cpp`](../../FunshiEngineGL/src/GUI/EfectosGUI/AnimacionesParticulasInterface.cpp)

#### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `bool esJson(const char * ruta)` | 大文字小文字を区別せずに比較して、パスが拡張子 `.json` を持つかどうかを示す。 |
| `std::string quitarSufijoClip(std::string nombre)` | 名前からサフィックス `.anim.json`、それがなければ `.json` を（大文字と小文字を区別せずに）取り除き、結果を返す。 |

## GUI/Escenas

プロジェクトのシーンを管理するエディターウィンドウ。インデックスのシーンを一覧表示し、モーダルダイアログでシーンを開く、作成、名前変更、複製、削除、初期シーンとしてのマークを行えるようにし、シーンを切り替える前に変更を保存するかを確認する。プロジェクトには注入された callback を通じてのみアクセスする。

### [`GUI/Escenas/PanelEscenas.h`](../../FunshiEngineGL/src/GUI/Escenas/PanelEscenas.h)

#### `struct AccionesEscenas`

`PanelEscenas` をプロジェクトマネージャに接続するコールバックの集合。シーンのインデックスと現在のシーンの取得、未保存の変更の有無の照会、シーンのオープン、作成、複製、名前変更、削除、初期シーンとしての指定を扱う。操作は失敗すると `false` とエラーメッセージを返す。

#### `class PanelEscenas`

プロジェクトのシーンを検索フィルタ付きで一覧表示し、開いているシーンをハイライトし、初期シーンにマークを付け、シーンごとのコンテキストメニューを提供する `GeneralUserInterface` ウィンドウ「Escenas」。名前、削除、未保存の変更のモーダルダイアログを管理し、これらはウィンドウが閉じていても描画される。シーンのオープンや作成は `procesarOperacionDiferida` まで遅延される。

| 関数 | 説明 |
|---|---|
| `explicit PanelEscenas(bool visible)` | 名前 `WindowNames::Escenas`、指定された表示状態、ImGui のフラグなしでウィンドウを作成する。アクションは接続されていない状態となる。 |
| `void setAcciones(AccionesEscenas acciones)` | パネルとプロジェクトを接続する callback を割り当てる。 |
| `void setIconosGUI(IconosGUI * iconos)` | 各行のシーンアイコンに使うアイコンプロバイダーを割り当てる。`nullptr` も可。 |
| `bool conectado() const` | インデックスのコールバックが割り当てられている場合、つまりプロジェクトが接続されている場合は `true` を返す。 |
| `const IndiceEscenas::Indice * indice() const` | プロジェクトのシーンインデックスへのポインターを返す。パネルが接続されていない場合は `nullptr` を返す。 |
| `std::string actual() const` | 開いているシーンの識別子を返す。パネルが接続されていない場合は空文字列を返す。 |
| `std::string nombreActual() const` | 開いているシーンの表示名を返す。パネルが接続されていない場合は空文字列を返す。 |
| `void solicitarAbrir(const std::string & id)` | シーン `id` を開くよう要求する。接続がない場合、パネルがロックされている場合、またはすでに現在のシーンである場合は何もしない。未保存の変更がある場合は確認ダイアログを開き、ない場合は遅延オープンをスケジュールする。 |
| `void solicitarNueva()` | パネルが接続されていない場合やロックされている場合を除き、名前フィールドを空にして新規シーンのダイアログを開く。 |
| `void procesarOperacionDiferida()` | フレーム中に確定したシーンのオープンまたは作成を、選択されていれば事前に保存したうえで実行し、遅延操作をクリアする。アクションが失敗した場合は、ウィンドウに表示するためにエラーを含むローカライズされた通知を残す。 |
| `bool hayOperacionDiferida() const` | `procesarOperacionDiferida` を待っているシーンのオープンまたは作成がある場合に `true` を返す。 |
| `void contentGUI() override` | 新規シーンボタンと検索フィールドを持つ上部バー、エラーがあればその通知、シーンのリストを含むボックスを描画する。 |
| `void printGUI() override` | パネルが接続されている場合、表示中であればウィンドウを描画し（ロック中は内容を無効化する）、その後ウィンドウが閉じていてもアクティブなダイアログを描画する。 |
| `void setBloqueado(bool bloqueado)` | パネルをロックまたはロック解除する。ロック中はシーンを開くことも作成することもできず、内容は無効状態で表示される。 |
| `bool bloqueado() const` | パネルがロックされている場合に `true` を返す。 |
| `void dibujarLista()` | フィルターを通過した各シーンについて、アイコン、開いているシーンの強調表示、初期シーンのマークを持つ行を描画する。ダブルクリックまたは「開く」で開くよう要求し、コンテキストメニューで名前の変更、複製、初期シーンへの設定、削除ができる。開いているシーンや唯一のシーンでは削除が無効になる。フィルターに結果がない場合は注記を表示する。 |
| `void dibujarDialogos()` | そのフレームで要求されたダイアログのポップアップを開き、アクティブなダイアログを描画する。ポップアップが外部から（例えば Escape で）閉じられた場合は、ダイアログと関連する操作を忘れる。 |
| `void dialogoNombre(const char * titulo,Dialogo tipo)` | シーンの作成、名前の変更、複製のための名前フィールドを持つモーダルを描画する。承認すると名前をトリミングして検証する。新規シーンの場合は作成を予約し（必要であれば先に未保存の変更ダイアログを経由する）、名前の変更や複製の場合はアクションを呼び出して、失敗した場合はエラーを表示する。 |
| `void dialogoBorrar()` | 対象シーンの削除確認モーダルを描画する。確定すると削除アクションを呼び出してダイアログを閉じ、失敗した場合はエラーを表示する。 |
| `void dialogoCambiosSinGuardar()` | 現在のシーンの変更をどうするかを尋ねるモーダルを描画する。保存または破棄は、保存の有無を指定して遅延操作を予約し、キャンセルまたは Escape はそれを破棄する。 |
| `void pedirDialogo(Dialogo d)` | `d` をアクティブなダイアログとしてマークし、次の描画でそのポップアップを開くよう指示して、エラーをクリアする。 |
| `void cerrarDialogo()` | ダイアログを無効化し、エラーを消去して、現在の ImGui ポップアップを閉じる。 |
| `std::string validarNombre(const std::string & nombre,const std::string & idIgnorar) const` | シーン名を検証し、空の場合、ファイル名に使えない文字を含む場合、または `idIgnorar` 以外の別のシーンと一致する場合は、ローカライズされたエラーメッセージを返す。有効な場合は空文字列を返す。 |
| `void ejecutarPendiente(bool guardar)` | 選択された操作（開くまたは作成）を遅延操作に変換し、識別子、対象の名前、事前に保存すべきかどうかをコピーする。操作がない場合は何もしない。 |
| `std::string nombreDe(const std::string & id) const` | 識別子 `id` のシーンの名前を返す。インデックスにない場合は `id` そのものを返す。 |

#### `enum PanelEscenas::Dialogo`

パネルのアクティブなモーダルダイアログ：`Ninguno`、`Nueva`、`Renombrar`、`Duplicar`、`Borrar` または `CambiosSinGuardar`。

#### `enum PanelEscenas::Pendiente`

未保存の変更のダイアログに応答した後に実行される、またはフレームの終わりまで遅延される操作：`Ninguno`、`Abrir` または `Crear`。

### [`GUI/Escenas/PanelEscenas.cpp`](../../FunshiEngineGL/src/GUI/Escenas/PanelEscenas.cpp)

#### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `std::string recortar(const std::string & s)` | 先頭と末尾の空白、タブ、改行を除いた文字列を返す。それらの文字のみを含む場合は空文字列を返す。 |
| `const char * idPopup(int dialogo)` | 指定したダイアログのインデックスに対応するポップアップの固定 ImGui 識別子（`###dlgEscena...`）を返す。インデックス 0 の場合は空文字列を返す。 |
| `std::string tituloPopup(Texto texto,int dialogo)` | `texto` のローカライズされたタイトルにポップアップの固定識別子を連結して返す。これにより ImGui の識別子を変えずに表示タイトルの言語を変更できる。 |

## GUI/EspaciosTrabajo

`EspacioTrabajoEditor` で選択する、エディターのフルスクリーンのワークスペース。アニメーションステートグラフのエディター（`EditorAnimaciones`）、ピクセル単位のスプライトエディター（`EditorSprites`）、GLSL 画面エフェクトの工房（`EditorEfectos`）からなる。非同期サムネイル付きのビジュアルなスプライトエクスプローラーと、その一覧表示と選択の純粋なロジックも含む。

### [`GUI/EspaciosTrabajo/EditorAnimaciones.h`](../../FunshiEngineGL/src/GUI/EspaciosTrabajo/EditorAnimaciones.h)

#### `class EditorAnimaciones`

アニメーション状態グラフ（`.animgraph.json`）を作成・編集するための全画面のワークスペース。ズームとパン可能なノードとトランジションのキャンバス、関連付けられたオブジェクト・ファイル・パラメータのパネル、選択された状態またはトランジションのインスペクタ、`MaquinaEstadosAnimacion` によるライブプレビューを表示する。ディスクに保存し、グラフを `Animador2D`、`AnimadorTransform` または `AnimadorEsqueletico` に割り当て、変更を失う前に確認を求める。

| 関数 | 説明 |
|---|---|
| `EditorAnimaciones()` | 初期状態が `Sprite2D` 型の新しいグラフでエディタを作成する。 |
| `~EditorAnimaciones()` | プレビューのテクスチャを解放する。 |
| `EditorAnimaciones(const EditorAnimaciones &) = delete` | 削除されたコピーコンストラクタ。`EditorAnimaciones` はコピーできない。 |
| `EditorAnimaciones & operator =(const EditorAnimaciones &) = delete` | 削除されたコピー代入演算子。`EditorAnimaciones` はコピーできない。 |
| `void setSceneRegistry(SceneRegistry * scene)` | リンクされたオブジェクトを検索するシーンを設定する。 |
| `void configurarProyecto(const std::string & raizAssets,DimensionProyecto dimension)` | プロジェクト用にエディターをリセットする。次元を設定し、オブジェクトの関連付けを解除し、保留中のアクション、フィルター、プレビューテクスチャ、スプライトエクスプローラーを破棄し、プロジェクトのデフォルトの種類でグラフを作成して、そのファイルを再スキャンする。 |
| `void setDimensionProyecto(DimensionProyecto dimension)` | プロジェクトの次元を変更し、グラフがデフォルトの空のグラフである場合は初期状態の種類を調整する（2D では `Sprite2D`、3D では `Esqueletico`）。 |
| `DimensionProyecto dimensionProyecto() const` | 設定されたプロジェクトの次元（2D または 3D）を返す。 |
| `const std::vector<std::string> & archivosGrafoProyecto() const` | プロジェクトで見つかった `.animgraph.json` ファイルの絶対パスを返す。 |
| `const GrafoAnimacion & grafoActual() const` | 編集中のアニメーショングラフを返す。 |
| `void abrirParaObjeto(GameObject * objeto)` | オブジェクトを関連付け、そのアニメーターにすでに割り当てられているグラフを開く。ない場合や読み込めない場合は、コンポーネント（フレーム、テクスチャ、クリップ、速度、ブレンド）から設定した初期状態を持つ、アニメーターの種類の新しいグラフを作成する。 |
| `bool abrirArchivo(const std::string & rutaAbsoluta)` | JSON ファイルからグラフを読み込んで置き換え、名前と選択を更新し、グラフを保存済みとしてマークし、プレビューをリセットする。読み込みに失敗した場合は `false` を返し、エラーを表示する。 |
| `static ModoConfirmacionGrafo evaluarConfirmacion(bool sucio,bool vacioPorDefecto,AccionPendienteGrafo accion)` | アクションの扱い方を決定する。未保存の変更があれば `GuardarODescartar`、新しいグラフが要求され現在のものがデフォルトの空のグラフでなければ `ConfirmarNuevo`、それ以外の場合やアクションがない場合は `EjecutarDirecto` である。 |
| `void solicitarNuevoGrafo()` | 新しいグラフを即座に作成するか、確認が必要な場合は保留中のアクションとし、モーダルを開くよう要求する。 |
| `void solicitarAbrirArchivo(const std::string & rutaAbsoluta)` | ファイルを即座に開くか、未保存の変更がある場合は確認待ちにする。パスが空の場合や、変更のない同じファイルがすでに開いている場合は何もしない。 |
| `void solicitarAbrirParaObjeto(GameObject * objeto)` | オブジェクトのグラフを即座に開くか、未保存の変更がある場合はその id を確認待ちのアクションとして保存する。 |
| `AccionPendienteGrafo accionPendiente() const` | 確認を待っているアクションを返す。 |
| `bool modalConfirmacionPendiente() const` | 次の描画で確認モーダルを開く必要がある場合に `true` を返す。 |
| `void renderizarPantallaCompleta(float x,float y,float ancho,float alto)` | assets のルートが変わった場合はプロジェクトを再設定または再スキャンし、プレビューを進め、指定された矩形に固定ウィンドウを描画する。そこには上部バー（Ctrl+S で保存）、左パネル、中央のキャンバス、プレビュー付きのインスペクター、さらにスプライトエクスプローラーとモーダルが含まれる。 |
| `bool tieneCambiosSinGuardar() const` | グラフに未保存の変更がある場合は `true` を返す。 |
| `const std::string & rutaAbierta() const` | 開いているファイルのパスを返す。グラフが保存されていない場合は空を返す。 |
| `TipoEstadoAnimacion tipoPorDefectoProyecto() const` | 2D プロジェクトでは `Sprite2D`、3D プロジェクトでは `Esqueletico` を返す。 |
| `void nuevoGrafo()` | プロジェクトのデフォルトの状態の種類で新しいグラフを作成する。 |
| `void nuevoGrafo(TipoEstadoAnimacion tipoInicial)` | グラフを、指定した種類の初期状態を持つデフォルトのグラフで置き換えて選択し、開いているパスを空にし、名前を `controlador` に戻して、プレビューをリセットする。 |
| `bool guardarActual()` | 開いているファイルの名前が維持されている場合は上書きし、リンクされたオブジェクトのアニメーターのうちそのグラフを使うものにグラフを再読み込みする。そうでない場合は `guardarComo` で保存する。書き込みに失敗した場合は `false` を返し、エラーを表示する。 |
| `bool guardarComo(const std::string & nombreBase)` | `Animaciones` フォルダーがなければ作成し、グラフを `<nombre>.animgraph.json` として書き込む。このファイルが開いているファイルになる。失敗した場合は `false` を返し、エラーを表示する。 |
| `void asignarAObjetoVinculado()` | 必要であればグラフを保存し、その相対パスを関連付けられたオブジェクトのアニメーターに割り当てて変更済みとしてマークする。オブジェクトがない場合、またはアニメーターを持たない場合はエラーを報告する。 |
| `GameObject * resolverObjetoVinculado() const` | リンクされた id を持つシーン内のオブジェクトを返す。なければ `nullptr` を返す。 |
| `void refrescarArchivosProyecto()` | アセットのルートを再帰的にたどり、グラフ（`.animgraph.json`）、クリップ（`.anim.json`）、テクスチャ（`.png`、`.jpg`、`.jpeg`、`.tga`）のリストを並べ替えて作り直し、各グラフの正規形を計算する。リストはこれを使って開いているグラフを強調表示する。 |
| `void dibujarBarraSuperior()` | グラフ名とその変更マーク、新規、保存、状態の追加、ビューの中央揃え、オブジェクトへの割り当てのボタン、状態メッセージを持つバーを描画する。 |
| `void dibujarPanelIzquierdo(float ancho)` | 関連付けられたオブジェクトのセレクター、プロジェクトのグラフの絞り込み可能なリスト、パラメータの編集を持つ左パネルを描画する。パラメータの値はライブプレビューも制御する。 |
| `void dibujarCanvasCentral()` | グリッド、ズーム、パンを伴うキャンバスを描画し、遷移をドラッグ可能なハンドル付きの弧として、Any State ノードと状態ノードをそのポートとともに描画する。ノードのドラッグ、遷移の作成・選択・削除、コンテキストメニューを処理する。 |
| `void dibujarInspectorDerecho(float ancho)` | 選択中の状態（名前、種類、テクスチャとフレーム、クリップ、速度、ブレンド、ボーン）または選択中の遷移（ブレンド、カーブ、条件）のインスペクターを描画し、変更をグラフに適用する。 |
| `void dibujarVistaPrevia(float ancho)` | アクティブな状態、一時停止とリスタートのボタン、およびスプライトの状態ではテクスチャの現在のコマを市松模様の上に描いたプレビューを描画する。 |
| `void actualizarPreview(float dt)` | プレビューが再生中の場合、マシンのトランジションを評価し、スプライトの状態では FPS に従ってフレームを進め、ループで繰り返すかクリップの終了をマークする。評価の前にマシンのインデックスを無効にする。エディタがグラフをその場で変更するためである。 |
| `void asegurarTexturaPreview(const std::string & rutaTextura)` | 指定された画像、または空の場合は関連付けられたオブジェクトの `SpriteRenderer` の画像をプレビューテクスチャとして読み込む。すでに読み込まれていれば何もせず、変更時には以前のものを解放する。 |
| `void liberarTexturaPreview()` | レンダーバックエンドでプレビューのテクスチャを破棄し、そのパスと寸法を破棄する。 |
| `void sincronizarPreviewMaquina(bool reiniciar=false)` | `reiniciar` の場合は、プレビューのマシンをグラフでリセットしフレームを 0 に戻す。そうでなければグラフへの参照のみを更新する。 |
| `void marcarSucio()` | グラフを未保存の変更ありとしてマークし、プレビュー用マシンの参照を更新する。 |
| `bool grafoEsVacioPorDefecto() const` | グラフが未保存で変更がなく、ステートが高々 1 つで、トランジションもパラメーターもない場合に `true` を返す。 |
| `void limpiarEstadoInteraccion()` | ノードやハンドルのドラッグ、トランジションの作成、キャンバスのコンテキストメニューをすべてキャンセルする。 |
| `void ejecutarAccionPendiente()` | 待機中のアクションをクリアして実行する。新しいグラフの作成、保存済みファイルを開く、またはオブジェクトがまだ存在すればそのグラフを開く、のいずれかである。 |
| `void dibujarModales()` | 確認モーダルを描画する。新しいグラフの場合は新規作成またはキャンセルを、未保存の変更がある場合は保存（保存できれば続行）、破棄、またはキャンセルを提示する。 |

#### `enum EditorAnimaciones::AccionPendienteGrafo`

ユーザーの確認を待つアクション：`Ninguna`、`NuevoGrafo`、`AbrirArchivo` または `AbrirObjeto`。

#### `enum EditorAnimaciones::ModoConfirmacionGrafo`

アクションを評価した結果：`EjecutarDirecto`、`ConfirmarNuevo`（グラフの置き換えの確認を求める）または `GuardarODescartar`（未保存の変更がある）。

### [`GUI/EspaciosTrabajo/EditorAnimaciones.cpp`](../../FunshiEngineGL/src/GUI/EspaciosTrabajo/EditorAnimaciones.cpp)

#### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `std::string aMinusculas(std::string s)` | `s` の各 ASCII 文字を小文字にしたコピーを返す。 |
| `bool terminaCon(const std::string & texto,const std::string & sufijo)` | `texto` が `sufijo` で終わる場合は `true` を返す。 |
| `std::string quitarSufijoGrafo(std::string nombre)` | 拡張子 `.animgraph.json` または `.json` を（大文字と小文字を区別せずに）除いた名前を返す。どちらもない場合はそのまま返す。 |
| `std::string carpetaAnimacionesProyecto()` | 設定済みのアセットルートの下にある `Animaciones` フォルダを返す。ルートが設定されていない場合はカレントディレクトリの下のものを返す。 |
| `const char * nombreTipoEstado(TipoEstadoAnimacion t)` | 状態の種類の表示名を返す。`Sprite 2D`、`Transform`、または `Esqueletico` である。 |
| `const char * nombreTipoParam(TipoParametroAnimacion t)` | パラメーターの種類の表示名を返す。`Bool`、`Int`、`Float`、または `Trigger` である。 |
| `const char * nombreOperador(OperadorCondicionAnim op)` | トランジション条件の演算子の表示テキスト（`es true`、`==`、`>=`、`disparado` など）を返す。 |
| `void dibujarPuntaFlecha(ImDrawList * dl,ImVec2 punta,GeometriaGrafoAnimacion::Vec2Anim tangente,ImU32 color,float tamano)` | `punta` に頂点を持ち、接線に沿って向けられた、指定したサイズの塗りつぶした三角形を描画する。 |
| `void dibujarArcoCuadratico(ImDrawList * dl,ImVec2 pIni,ImVec2 ctrl,ImVec2 pFin,ImVec2 pMid,GeometriaGrafoAnimacion::Vec2Anim tangMid,GeometriaGrafoAnimacion::Vec2Anim tangFin,ImU32 color,float grosor,float escalaFlecha)` | 始点と終点の間に制御点を持つ 2 次ベジェ曲線を描画し、中点と終点に矢印の先端を描く。 |
| `bool tieneAlgunAnimador(GameObject * obj)` | オブジェクトが `Animador2D`、`AnimadorTransform`、または `AnimadorEsqueletico` コンポーネントを持つ場合は `true` を返す。 |
| `bool esTemaOscuro()` | ImGui のスタイルのテキスト色が明るい、すなわちダークテーマであることを示す場合は `true` を返す。 |
| `ImVec4 acentoConAlfa(float alfa)` | スタイルのアクセントカラー（`CheckMark` の色）を指定されたアルファで返す。 |
| `ImVec4 colorConAlfa(const ImVec4 & base,float alfa)` | アルファを置き換えたベースカラーを返す。 |
| `ImU32 textoSobre(const ImVec4 & fondo)` | 輝度に応じて、指定された背景上で読みやすい暗いまたは明るいテキスト色を返す。 |
| `void dibujarFondoAjedrez(ImDrawList * dl,const ImVec2 & minP,const ImVec2 & maxP,float celda)` | ライトテーマまたはダークテーマに応じた色調で、指定したサイズのセルの市松模様で矩形を塗りつぶす。 |

### [`GUI/EspaciosTrabajo/EditorAnimacionesModales.cpp`](../../FunshiEngineGL/src/GUI/EspaciosTrabajo/EditorAnimacionesModales.cpp)

#### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `bool rutasMismoArchivo(const std::string & a,const std::string & b)` | 空でない 2 つのパスが等しいか、正規形で同じファイルを指す場合に `true` を返す。 |

### [`GUI/EspaciosTrabajo/EditorEfectos.h`](../../FunshiEngineGL/src/GUI/EspaciosTrabajo/EditorEfectos.h)

#### `class EditorEfectos`

画面エフェクトを編集するための Efectos ワークスペース。プロジェクトのフラグメント shader を一覧表示し、テンプレートからの作成、GLSL ハイライト付きの編集、宣言された uniform を使ってテスト画像上で `VistaPreviaEfecto` によりライブでコンパイルされた結果の表示ができる。選択されたオブジェクトに `EfectoPantalla` コンポーネントとして追加できる。

| 関数 | 説明 |
|---|---|
| `EditorEfectos()` | アクティブなレンダーバックエンド上の `VistaPreviaEfecto` でエディタを作成する。 |
| `~EditorEfectos()` | `destruir` を呼び出し、プレビューのリソースを解放する。 |
| `void configurarProyecto(const std::string & raizAssets)` | プロジェクトのアセットルートを設定し、開いているドキュメントを閉じ、メッセージとコンパイルエラーを消去して、shader を再度一覧化する。 |
| `void bindEditor(SceneRegistry * escena,EditorController * editor)` | 選択されたオブジェクトにエフェクトを追加するために使うシーンとエディタのコントローラを設定する。 |
| `void setTextureManager(TextureManager * texturas)` | プレビューが画像のロードに使うテクスチャマネージャーを設定する。 |
| `bool abrirArchivo(const std::string & rutaAbsoluta)` | 指定された shader を開く。未保存の変更がある場合は保留にして確認を求める。すでに開いていたか開いた状態になった場合は `true` を、保留になったか失敗した場合は `false` を返す。 |
| `void renderizarPantallaCompleta(float x,float y,float ancho,float alto)` | 指定された矩形に固定ウィンドウを描画する。上部バー、shader のリスト、中央のテキストエディター、右側のプレビュー、およびモーダルを含む。 |
| `void destruir()` | プレビューの GL リソースを解放し、再コンパイルが必要であることをマークする。GL コンテキストが有効な状態で呼び出す必要がある。 |
| `bool tieneCambiosSinGuardar() const` | テキストが保存されたものと異なる開いているファイルがある場合は `true` を返す。 |
| `const std::string & rutaAbierta() const` | 開いている shader のパスを返す。何も開いていない場合は空を返す。 |
| `void refrescarLista(bool forzar)` | アセットのルートを走査し（隠しフォルダーと `build` は除外）、最大 500 件のエフェクトファイルをソートして一覧にする。`forzar` を指定しない場合は、最大で 2 秒に 1 回だけ実行する。 |
| `void abrirAhora(const std::string & ruta)` | ファイルを `DocumentoTexto` で開き、テーマに応じたパレットで GLSL テキストエディタを作成する。再コンパイルをマークし、テスト値をクリアする。開けない場合はエラーを表示する。 |
| `bool guardar()` | エディターのテキストを開いているファイルに書き込む。元のファイルに末尾の改行がない場合はそれを維持する。ファイルがないか書き込みに失敗した場合は `false` を返す。 |
| `void crearNuevo()` | `Efectos` フォルダに、エフェクトのテンプレートと入力された名前でファイルを作成し、リストを更新してそれを開く。名前が無効な場合、ファイルがすでに存在する場合、または書き込めない場合はエラーを報告する。 |
| `void agregarAlSeleccionado()` | 元に戻せるコマンドによって、選択されたオブジェクトに、開いている shader とテスト値で初期化したパラメータを持つ `EfectoPantalla` を追加する。 |
| `void dibujarBarraSuperior()` | shader 名とその変更マーク、新規、保存（変更がある場合に有効）、再読み込みのボタン、最後のメッセージを持つバーを描画する。 |
| `void dibujarLista(float alto)` | 検索ボックスと相対パスによる shader のリストを持つ左パネルを描画し、開いているものを強調表示する。行をクリックするとそれを開く。 |
| `void dibujarEstadoVacio()` | shader を選択する必要があることを示すカードを中央に描画する。 |
| `void dibujarBarraEstado()` | ファイル名と、カーソルの行、列、総行数を含むエディターのフッターを描画する。 |
| `void dibujarEditor(float alto)` | GLSL テキストエディター（または空の状態）を描画する。ローカルの変更がなくディスク上でファイルが変更されていれば再読み込みし、Ctrl+S で保存し、編集時に再コンパイルをマークし、コンパイルエラーとステータスバーを表示する。 |
| `void dibujarVista(float alto)` | 変更がないまま 400 ms 経過したらフラグメントを再コンパイルし、その uniform をリフレクションして、コンパイル状態、テスト画像、強度、時間の一時停止、汎用パラメータ、テスト値、選択中のオブジェクトに追加するボタンとともに 16:9 のプレビューを描画する。 |
| `void dibujarValoresPrueba()` | リフレクションされた各 uniform について、その型（浮動小数点、ベクトル、色、テクスチャ）に応じたフィールドを持つセクションを描画し、テスト値を編集できるようにする。 |
| `void dibujarModales()` | ファイル名を指定して新しいエフェクトを作成するモーダルと、別のファイルを開く前に保存、破棄、キャンセルの選択肢を提示する未保存の変更のモーダルを描画する。 |

### [`GUI/EspaciosTrabajo/EditorEfectosVista.cpp`](../../FunshiEngineGL/src/GUI/EspaciosTrabajo/EditorEfectosVista.cpp)

#### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `bool esImagen(const std::string & ruta)` | 拡張子が `.png`、`.jpg`、`.jpeg`、`.bmp` または `.tga` の場合は `true` を返す。 |
| `void sincronizarPaletaEditor(TextEditor & editor)` | 現在のテーマに応じて、テキストエディターにダークまたはライトのパレットを適用し、背景をウィジェットのフィールド色にする。 |

### [`GUI/EspaciosTrabajo/EditorSprites.h`](../../FunshiEngineGL/src/GUI/EspaciosTrabajo/EditorSprites.h)

#### `enum HerramientaSprite`

スプライトエディタのアクティブなツール：`Pincel`、`Borrador`、`Cubeta`、`Cuentagotas`、`Linea`、`Rectangulo`、`Elipse` または `Seleccion`。

#### `class EditorSprites`

PNG スプライトまたはスプライトシートをピクセル単位で作成・編集するための全画面のワークスペース。GPU テクスチャと同期した、元に戻す・やり直し付きの `LienzoSprite` を保持し、対称描画付きの描画ツール、矩形選択、パレットと最近使った色を伴うプライマリとセカンダリの色、変形、プロジェクトの画像一覧、アニメーションプレビューを提供する。保存時にはエンジンで再読み込みされるよう `TextureManager` 内のテクスチャを無効化する。

| 関数 | 説明 |
|---|---|
| `EditorSprites()` | 32×32 ピクセルの透明なキャンバスでエディタを作成する。 |
| `~EditorSprites()` | キャンバスの GPU テクスチャを解放する。 |
| `EditorSprites(const EditorSprites &) = delete` | 削除されたコピーコンストラクタ。`EditorSprites` はコピーできない。 |
| `EditorSprites & operator =(const EditorSprites &) = delete` | 削除されたコピー代入演算子。`EditorSprites` はコピーできない。 |
| `void setTextureManager(TextureManager * manager)` | スプライトの保存時にエントリを無効化するテクスチャマネージャーを設定する。 |
| `void setOnSpriteGuardado(std::function<void (const std::string &)> cb)` | 保存された各 PNG の絶対パスを受け取るオプションの callback を設定する。 |
| `bool abrirArchivo(const std::string & rutaAbsoluta)` | ファイルのリストを更新し、画像をキャンバスに読み込み、名前とフレーミングを更新する。読み込めなかった場合は `false` を返し、エラーを表示する。 |
| `void nuevoLienzo(int ancho,int alto,ColorPixel relleno={0, 0, 0, 0})` | 指定した寸法で指定した色で塗りつぶしたキャンバスを、関連付けられたファイルなしで名前 `nuevo_sprite` としてメモリー上に作成する。 |
| `void renderizarPantallaCompleta(float x,float y,float ancho,float alto)` | assets のルートが変わった場合はプロジェクトを再設定または再スキャンし、キャンバスのテクスチャを同期し、指定された矩形に固定ウィンドウを描画する。そこにはショートカット、上部バー、サイドパネル、中央のキャンバス、モーダルが含まれる。 |
| `void configurarProyecto(const std::string & raizAssets)` | プロジェクト用にエディターをリセットする。ストローク、選択、モーダルをキャンセルし、変更なしの 32×32 の透明なキャンバスを作成して、指定したルートの画像を再スキャンする。 |
| `bool tieneCambiosSinGuardar() const` | キャンバスに未保存の変更がある場合は `true` を返す。 |
| `const std::string & rutaAbierta() const` | 開いているファイルのパスを返す。キャンバスが保存されていない場合は空を返す。 |
| `const std::vector<std::string> & archivosProyecto() const` | プロジェクトで見つかった画像の絶対パスを返す。 |
| `bool guardarActual()` | 開いているファイルの名前が維持されている場合は PNG を上書きし、その再読み込みを通知する。そうでない場合は `guardarComo` で保存する。書き込みに失敗した場合は `false` を返し、エラーを表示する。 |
| `bool guardarComo(const std::string & nombreBase)` | `Sprites` フォルダーがなければ作成し、キャンバスを `<nombre>.png` として保存して開いているファイルとし、テクスチャの再読み込みを通知する。失敗した場合は `false` を返し、エラーを表示する。 |
| `void notificarRecargaTextura(const std::string & rutaAbsoluta)` | テクスチャマネージャーで絶対パスと相対パスによってテクスチャを無効化し、スプライト保存のコールバックを呼び出す。 |
| `void refrescarArchivosProyecto()` | アセットのルートを再帰的にたどり、`.png`、`.jpg`、`.jpeg`、`.bmp`、`.tga` の画像リストを並べ替えて作り直し、各画像の正規形を計算する。リストはこれを使って開いている画像を強調表示する。 |
| `void sincronizarTexturaGpu()` | キャンバスのバージョンまたはサイズが変わった場合、レンダーバックエンドでそのニアレストフィルタリングの RGBA テクスチャを更新し、寸法が変わった場合は再作成する。 |
| `void liberarTexturaGpu()` | レンダーバックエンドでキャンバスのテクスチャを破棄し、その寸法とバージョンをリセットする。 |
| `void encuadrarEnCanvas(float canvasAncho,float canvasAlto)` | スプライトがキャンバス領域の 78 % を占めるような整数のズーム（1〜32）を計算し、中央に配置する。 |
| `void manejarAtajosTeclado()` | アクティブなテキストフィールドがない場合、Ctrl+S（保存）、Ctrl+Z と Ctrl+Y（元に戻す・やり直し）、各ツールのキー、X（色の入れ替え）、Escape（選択解除）、Delete（選択範囲の消去）を処理する。 |
| `void dibujarBarraSuperior()` | ファイル名とその変更マーク、新規、保存、元に戻す、やり直す、フレームに収めるのボタン、状態メッセージを持つバーを描画する。 |
| `void dibujarPanelIzquierdo()` | ツールとそのオプション（サイズ、塗りつぶし、対称性、選択範囲の消去）、変換（反転、回転、サイズ変更）、およびプロジェクトの画像の絞り込み可能なリストを持つ左パネルを描画する。 |
| `void dibujarCanvasCentral()` | カーソルを中心とするズームとパン、市松模様の背景、テクスチャ、ピクセルとスプライトシートのグリッドを伴うキャンバスを描画し、描画時にアクティブなツールを適用し（右クリックで色を取得する）、図形のプレビュー、カーソル、下部のインジケーターを表示する。 |
| `void dibujarPanelDerecho()` | プライマリカラーとセカンダリカラー、基本パレット、最近使った色、および FPS 付きのスプライトシートのアニメーションプレビューを持つ右パネルを描画する。 |
| `void dibujarModales()` | 新規スプライトのモーダル（幅、高さ、透明な背景）と、サイズ変更のモーダル（新しいサイズ、最近傍による再スケーリングの有無）を描画する。 |
| `ColorPixel colorPrimarioPx() const` | プライマリカラーを RGBA バイトに変換して返す。 |
| `ColorPixel colorSecundarioPx() const` | セカンダリカラーを RGBA バイトに変換して返す。 |
| `void setColorPrimario(ColorPixel c)` | RGBA のバイト色からプライマリカラーを設定する。 |
| `void registrarColorReciente(ColorPixel c)` | 色を最近使った色の先頭へ移動または挿入する。重複はなく、最大 12 個である。 |

### [`GUI/EspaciosTrabajo/EditorSprites.cpp`](../../FunshiEngineGL/src/GUI/EspaciosTrabajo/EditorSprites.cpp)

#### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `std::string aMinusculas(std::string s)` | `s` の各 ASCII 文字を小文字にしたコピーを返す。 |
| `std::string quitarExtensionPng(std::string nombre)` | 拡張子 `.png` を（大文字と小文字を区別せずに）除いた名前を返す。拡張子がない場合はそのまま返す。 |
| `std::string carpetaSpritesProyecto()` | 設定済みのアセットルートの下にある `Sprites` フォルダを返す。ルートが設定されていない場合はカレントディレクトリの下のものを返す。 |
| `const char * nombreHerramienta(HerramientaSprite h)` | ショートカット付きのツールの表示名を返す。例えば `Pincel (B)` である。 |
| `std::uint8_t floatAByte(float v)` | [0, 1] の色成分を、丸めて制限した [0, 255] のバイトに変換する。 |
| `bool esTemaOscuro()` | テキスト色の輝度を 0.5 と比較し、ImGui のアクティブなテーマがダークかどうかを示す。 |
| `ImVec4 acentoConAlfa(float alfa)` | ImGui のスタイルのアクセントカラー（`ImGuiCol_CheckMark`）を不透明度 `alfa` で返す。 |
| `ImVec4 colorConAlfa(const ImVec4 & base,float alfa)` | アルファチャンネルを `alfa` に置き換えた色 `base` を返す。 |
| `void dibujarFondoAjedrez(ImDrawList * dl,const ImVec2 & minP,const ImVec2 & maxP,float celda)` | `dl` に、矩形 `minP`-`maxP` 内に辺長 `celda` の交互の市松模様の背景を、エディターのアクティブなテーマに応じた明るいまたは暗い色調で描画する。 |

### [`GUI/EspaciosTrabajo/EspacioTrabajo.h`](../../FunshiEngineGL/src/GUI/EspaciosTrabajo/EspacioTrabajo.h)

#### `enum EspacioTrabajoEditor`

ツールバーから選択するエディタのアクティブなワークスペース：`Escena`、`Animaciones`、`Sprites` または `Efectos`。

### [`GUI/EspaciosTrabajo/ExploradorSprites.h`](../../FunshiEngineGL/src/GUI/EspaciosTrabajo/ExploradorSprites.h)

#### `class ExploradorSprites`

プロジェクトの asset フォルダをサムネイル付きで閲覧し、1 枚の画像（任意で列数と行数を指定したスプライトシートとして）または複数の個別画像を選択するための再利用可能なモーダルダイアログ。サムネイルは共有スレッドプールでデコードし、レンダースレッドからテクスチャとしてアップロードする。

| 関数 | 説明 |
|---|---|
| `ExploradorSprites() = default` | デフォルトコンストラクタ。エクスプローラーは閉じており、フォルダもサムネイルもない。 |
| `~ExploradorSprites()` | `liberarMiniaturas` を呼び出し、サムネイルのテクスチャを破棄する。 |
| `ExploradorSprites(const ExploradorSprites &) = delete` | 削除されたコピーコンストラクタ。`ExploradorSprites` はコピーできない。 |
| `ExploradorSprites & operator =(const ExploradorSprites &) = delete` | 削除されたコピー代入演算子。`ExploradorSprites` はコピーできない。 |
| `void abrir(const std::string & raizAssets,const std::string & rutaRelativaInicial="",int columnasActual=1,int filasActual=1)` | `raizAssets` 以下でエクスプローラーを開く。初期パスがある場合はそのフォルダに移動して事前選択し、ない場合は最後に訪れたフォルダ（ルート内に制限）を維持する。現在の列数と行数を取得し（どちらかが 1 より大きければスプライトシート）、フォルダを一覧表示する。 |
| `bool dibujar(ExploradorSpritesDatos::Resultado & out)` | デコードされたサムネイルをアップロードし、パンくずリスト、検索ボックス、サブフォルダ、選択可能なサムネイルのグリッド、スプライトシートのオプションを持つモーダルを描画する。ユーザーが確定した（ボタンまたはダブルクリック）フレームで `true` を返し、選択内容を `out` に格納する。閉じるとサムネイルを解放する。 |
| `void liberarMiniaturas()` | 世代を増やして進行中のデコードを無効化し、完了済みのものを破棄して、レンダーバックエンドですべてのサムネイルテクスチャを破棄する。 |
| `void reiniciarProyecto()` | サムネイルを解放し、状態全体（ルート、フォルダ、フィルタ、エントリ、選択、スプライトシートのオプション）を初期値に戻す。 |
| `void recargarEntradas()` | テキストフィルターを適用して、現在のフォルダーのサブフォルダーと画像を一覧表示し直す。 |
| `void drenarMiniaturasListas()` | 1 フレームあたり最大 6 個のデコード済みサムネイルを取得し、以前の世代のものや読み込み済みのものを破棄して、最近傍フィルタリングの RGBA テクスチャを作成する。 |
| `Rendering::Backend::Handle obtenerMiniatura(const std::string & rutaAbsoluta)` | 画像のサムネイルテクスチャがすでに存在すればそれを返す。存在しない場合は、`stbi_load` によるデコードと一辺 128 ピクセルへの縮小を共有プールのキューに入れ、その間は `kInvalidHandle` を返す。 |

#### `struct ExploradorSprites::MiniaturaDecodificada`

バックグラウンドでデコードされたサムネイル。パス、要求された世代、寸法、1 辺最大 128 ピクセルの RGBA ピクセルを持つ。

#### `struct ExploradorSprites::EstadoMiniaturasAsync`

デコードタスクと共有される状態。mutex、準備済みサムネイルのキュー、以前の要求を無効化するアトミックな世代カウンタを持つ。

### [`GUI/EspaciosTrabajo/ExploradorSpritesDatos.h`](../../FunshiEngineGL/src/GUI/EspaciosTrabajo/ExploradorSpritesDatos.h)

#### `struct ExploradorSpritesDatos::Entrada`

エクスプローラーの一覧のエントリ。名前、asset ルートからの相対パス（`/` 区切り）、絶対パス、フォルダかどうかを持つ。

#### `struct ExploradorSpritesDatos::Resultado`

エクスプローラーで確定された選択。確定されたかどうか、画像をスプライトシートとして使うかどうかとその列数と行数、選択された相対パスを持つ。

#### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `inline std::string aMinusculas(std::string texto)` | 小文字に変換したテキストを返す。 |
| `inline bool esImagenSprite(const std::string & ruta)` | 大文字小文字を区別せずに、拡張子が `.png`、`.jpg`、`.jpeg`、`.tga` または `.bmp` の場合は `true` を返す。 |
| `inline bool coincideFiltro(const std::string & nombre,const std::string & filtro)` | フィルターが空の場合、または大文字小文字を区別せずに名前の中に現れる場合は `true` を返す。 |
| `inline std::filesystem::path acotarACarpetaRaiz(const std::string & raizAssets,const std::string & carpeta)` | 正規化したフォルダが存在し `raizAssets` 内にある場合はそれを返す。存在しない、空、またはルートより上にある場合はルートを返す。ルートが空の場合は空のパスを返す。 |
| `inline std::vector<Entrada> listarCarpeta(const std::string & raizAssets,const std::string & carpetaActual,const std::string & filtro="")` | ルートに制限して現在のフォルダーの内容を一覧表示する。まずサブフォルダー、次にスプライト画像を並べ、各グループは大文字と小文字を区別せずに名前順で並べる。隠しファイルは除外し、フィルターを適用する。 |
| `inline std::vector<std::string> partesMigas(const std::string & raizAssets,const std::string & carpetaActual)` | ナビゲーション用パンくずリストのパスのセグメントを返す。ルートの名前（または `Assets`）の後に、現在のフォルダーまでの各フォルダーが続く。 |
| `inline std::string rutaDesdeMiga(const std::string & raizAssets,const std::vector<std::string> & partes,int indice)` | パンくず `indice`（0 = ルート）に対応するフォルダの絶対パスを返す。 |
| `inline void aplicarSeleccionClick(std::vector<std::string> & seleccion,std::string & ancla,const std::vector<std::string> & ordenImagenes,const std::string & ruta,bool conCtrl,bool conShift)` | 画像のクリックを適用する。Shift とアンカーがある場合は両者の間の範囲を選択し、Ctrl の場合は画像を切り替え、修飾キーなしの場合はそれだけを選択する。範囲選択の場合を除きアンカーを更新する。 |

## GUI/Estadisticas

エディターのシーンビュー上に重ねるパフォーマンス統計のオーバーレイ。フレームの平均化されたカウンタ（レンダー、シャドウ、物理）を書式設定し、ImGui で描画する。

### [`GUI/Estadisticas/OverlayEstadisticas.h`](../../FunshiEngineGL/src/GUI/Estadisticas/OverlayEstadisticas.h)

#### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `std::vector<std::string> lineas(const Rendering::EstadisticasCuadro & promedio)` | 平均化したカウンターから、統計ボックスのローカライズされたテキスト行を返す。フレーム時間と FPS、描画（ms、呼び出し数、三角形数）、描画されたオブジェクトとカリングされたオブジェクト、シャドウ（再利用されたマップがあればそれも）、物理（サブステップの上限に達した場合は警告付き）、その他の描画呼び出しである。 |
| `void dibujar(ImDrawList * lista,float x,float y,float ancho,float alto)` | 指定した矩形の左上隅に、グローバルな平均統計の行を含む半透明の枠を、その矩形に切り抜いて `ImDrawList` に描画する。リストが null の場合や矩形の 1 辺が 40 ピクセル未満の場合は何もしない。 |

### [`GUI/Estadisticas/OverlayEstadisticas.cpp`](../../FunshiEngineGL/src/GUI/Estadisticas/OverlayEstadisticas.cpp)

#### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `std::string miles(unsigned long long n)` | 千の位の区切りとして空白を挿入して数値をテキストに変換する（例えば 1234567 は "1 234 567" になる）。 |

## GUI/Estado

エンジンの状態を伝えるエディターのパネルとユーティリティ。外部 toolchain を伴うコンソールのログ、シーンのスクリプトの状態と診断、および ImGui がキーボードやマウスをキャプチャしているかの照会を含む。プログレスバーの書式設定とログ行のグループ化のための純粋なロジック（ImGui なし）も含む。

### [`GUI/Estado/BarraProgresoTexto.h`](../../FunshiEngineGL/src/GUI/Estado/BarraProgresoTexto.h)

#### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `inline int porcentaje(std::size_t hecha,std::size_t total)` | `hecha` を `total` に制限したうえで、`total` に対する `hecha` の `[0, 100]` の整数パーセンテージを計算する。`total` が 0 の場合は 0 を返す。 |
| `inline std::string formatear(std::size_t hecha,std::size_t total,std::size_t ancho=10)` | `total` に対する `hecha` の割合に比例した `#` と、残りを空白で構成した、幅 `ancho` 文字のテキストバーを構築する。`total` が 0 の場合は空文字列を返す。 |

### [`GUI/Estado/EstadoInterfazImGui.h`](../../FunshiEngineGL/src/GUI/Estado/EstadoInterfazImGui.h)

#### `class EstadoInterfazImGui`

インターフェースがキーボードまたはマウスをキャプチャしているかどうかを知るために ImGui のコンテキストを照会する `IEstadoInterfaz` の実装。ImGui のこの状態を読み取るエンジン内の唯一の箇所であり、それ以外は抽象インターフェースを使用する。

| 関数 | 説明 |
|---|---|
| `bool capturaTeclado() const override` | ImGui がキーボードを要求している（`WantCaptureKeyboard`）場合、またはメニューやポップアップが開いている場合に `true` を返す。ImGui のコンテキストが存在しない場合は `false` を返す。 |
| `bool capturaMouse() const override` | ImGui がマウスを要求している（`WantCaptureMouse`）場合に `true` を返す。ImGui のコンテキストが存在しない場合は `false` を返す。 |
| `std::string motivoCapturaTeclado() const override` | `motivoDeCaptura` に委譲して、どのウィジェットがキーボードを保持しているかの読みやすい説明を返す。ImGui のコンテキストがない場合は "sin captura" を返す。 |

### [`GUI/Estado/EstadoInterfazImGui.cpp`](../../FunshiEngineGL/src/GUI/Estado/EstadoInterfazImGui.cpp)

#### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `std::string motivoDeCaptura()` | ImGui でキーボードを保持しているものを識別するテキストを、優先順位に従って返す。モーダルポップアップ（その名前付き）、開いているメニューまたはポップアップ、編集中のテキストフィールド、またはアクティブなウィジェット（そのウィンドウの名前付き）である。いずれもない場合は "sin captura" を返す。 |

### [`GUI/Estado/LineasConsola.h`](../../FunshiEngineGL/src/GUI/Estado/LineasConsola.h)

#### `enum LineasConsola::Nivel`

コンソールのログ行の重大度レベル：`Info`、`Aviso` または `Error`。整数値はレベルごとのフィルタとカウンタのインデックスとして使用される。

#### `struct LineasConsola::Linea`

コンソールのログの 1 行。レベル、フォーマット済みのローカル時刻（または空）、1 行のテキスト、選択時に表示される詳細、グループ化された繰り返しの回数を持つ。

#### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `inline std::vector<Linea> agrupar(const std::vector<Linea> & lineas)` | 同じレベルとテキストを持つ行を 1 行にまとめ、繰り返し回数を合計する。各グループは最後に出現したときの位置、時刻、詳細を保持するため、結果は到着順を維持する。 |
| `inline std::string unaLinea(std::string texto)` | 改行、復帰文字、タブを空白に置き換えたテキストを返す。 |
| `inline std::string horaLocal(const std::string & fechaUtc)` | ISO 8601 形式（`AAAA-MM-DDTHH:MM:SS...`）の UTC 日時を、マシンのローカル時刻の `HH:MM:SS` 形式に変換する。日時を解釈または変換できない場合は空文字列を返す。 |

### [`GUI/Estado/StatusBarInterface.h`](../../FunshiEngineGL/src/GUI/Estado/StatusBarInterface.h)

#### `class StatusBarInterface`

`GeneralUserInterface` から派生したエディタのログパネルで、コンソールの「Registro」タブに描画される。外部ツールチェーン（C++ コンパイラ、javac、libjvm、成果物キャッシュ）、シーンのスクリプトの状態、診断を表示し、レベルによるフィルタ、検索、クリップボードへのコピー、ログファイルの復元可能なバックアップを伴うクリアを提供する。

| 関数 | 説明 |
|---|---|
| `const std::vector<LineasConsola::Linea> & obtenerLineasCacheadas()` | ログのグループ化された行を返す。診断のリビジョン、ローカルの状態、言語が変わった場合、シーンがあり前回の更新から 500 ms 経過した場合、またはツールチェーンの非同期結果が届いた場合（その mutex の下で取得する）にのみ `recogerLineas` で再構築する。 |
| `std::vector<LineasConsola::Linea> recogerLineas()` | ログの行のリストを組み立てる。ツールチェーンのデータ（初回は `MotorHilos` で非同期の調査を起動し、キューに入れられない場合はインラインで行う）、シーンの各 `Script` の状態、最新 500 件の診断、一時メッセージである。重複をまとめ、レベルごとのカウンターを更新して結果を返す。 |
| `void limpiarRegistro()` | 診断ログファイルの現在の内容をバックアップファイルにコピーし、`limpiarTodo` でグローバルレジストリを空にして、選択中の行の選択を解除する。 |
| `void recuperarRegistro()` | バックアップファイルから最大 10000 件のイベントを読み込み、診断レジストリの現在の内容の前に挿入して、バックアップファイルを空にする。 |
| `void revisarArchivoLog()` | 診断ログのファイルが変わった場合、バックアップのパス（同名で拡張子 `.respaldo.jsonl`）を再計算し、空でないバックアップが存在するかを判定する。 |
| `std::string textoRegistroVisible(bool soloElegida)` | レベルと検索のフィルタを通過した行を、角括弧で囲んだ時刻とその下の詳細付きのプレーンテキストとして返す。`soloElegida` の場合は選択された行のみを含める。 |
| `explicit StatusBarInterface(bool stateGUI)` | ウィンドウ名 `WindowNames::Status`、初期の表示状態 `stateGUI`、ウィンドウフラグなしでパネルを構築する。 |
| `void bindScene(SceneRegistry * scene)` | スクリプトをログに一覧表示するシーンを関連付ける。変わった場合は行のキャッシュを無効化する。 |
| `void setEditorEventBus(EditorEventBus * bus)` | エディターの `EditorEventBus` への非所有ポインタを保存する。 |
| `void setEstadoCompilacion(bool enCurso,const std::string & actual,std::size_t hecha,std::size_t total,const std::vector<ScriptRuntime::ResultadoCarga> & resultados,bool overlayProgreso,bool overlayResultado)` | スクリプトのロード状態を受け取る。有効な進捗がある間は、バーとパーセンテージ付きの一時メッセージを生成し、現在のスクリプト、進捗、結果を保存し、変わった場合はキャッシュを無効化する。オーバーレイのパラメータは無視する。 |
| `void mostrarMensaje(const std::string & mensaje)` | `mensaje` をログの一時的な行として 4 秒間表示する。 |
| `void dibujarBarraRegistro()` | ログのコントロールバーを描画する。クリア、復元（バックアップがある場合のみ）、コピーのボタン、件数とツールチップ付きのレベル別フィルター、右揃えの検索フィールドである。 |
| `void contentGUI() override` | フィルターされたログの行を、レベル記号、時刻、切り詰めたテキスト、繰り返し回数のバッジを持つ行として描画する。行を選択すると選択可能なフィールドで詳細を表示でき、Ctrl+C またはコンテキストメニューでコピーできる。メッセージや結果がない場合は通知を表示する。 ウィンドウに入る行だけを、高さの揃った 2 つの区間に分けて `ImGuiListClipper` で描く。詳細のぶん高い選択行はその間に別に描き、コンテキストメニューを開いている行はウィンドウ外でも描く。 |
| `void printGUI() override` | 独自のウィンドウは描画しない。一時メッセージの時間を減らし、期限が来たらメッセージを消去して行のキャッシュを無効化するだけである。 |
| `std::size_t lineasDibujadas() const` | 直前の `contentGUI()` が描いたログ行の数を返す。ウィンドウに入る行、選択行、コンテキストメニューを開いている行。 |

#### `struct StatusBarInterface::EstadoToolchainAsync`

`StatusBarInterface` と、外部ツールを調査する `MotorHilos` のタスクの間で共有される状態。mutex、`listo` フラグ、取得した `ScriptRuntime::EstadoHerramientas` のデータを持つ。

### [`GUI/Estado/StatusBarInterface.cpp`](../../FunshiEngineGL/src/GUI/Estado/StatusBarInterface.cpp)

#### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `std::string conFormato(const char * formato,const std::string & valor)` | 書式文字列 `formato` と、唯一の `%s` 引数としての `valor` で、1024 文字のバッファに `snprintf` を適用し、その結果を返す。 |
| `Linea info(std::string texto)` | 指定したテキストを 1 行に変換して、レベル `Info` の `Linea` を作成する。 |
| `Nivel nivelDe(NivelDiagnostico nivel)` | `NivelDiagnostico` をコンソールのレベルに変換する。`Advertencia` は `Aviso` に、`Error` と `Critico` は `Error` に、その他は `Info` になる。 |
| `std::string claveLinea(const Linea & l)` | ログの行を識別するキーを返す。数値のレベルとテキストを文字 `\x1f` で区切って構成される。選択された行を記憶するために使われる。 |
| `bool esClaveDe(const Linea & l,const std::string & clave)` | 文字列を組み立てずに、`clave` がその行のキー（`claveLinea` が返すもの）かどうかを示す。 |

## GUI/Export

エディターのゲームエクスポート用インターフェース。モーダルダイアログ `ExportDialog` は設定（Linux、Windows、または Android のプラットフォーム、名前、アイコン、デジタル署名、Android のオプション）を収集し、独自のスレッドプールで `GameExporter` を起動し、ドメインの状態 `EstadoExportacion` に基づいて進捗と結果を表示する。

### [`GUI/Export/ExportDialog.h`](../../FunshiEngineGL/src/GUI/Export/ExportDialog.h)

#### `class ExportDialog`

ゲームのエクスポートのモーダルダイアログ。フォームのフィールド（名前、プラットフォーム、アイコン、署名、Android のオプションとデバイス）を保持し、専用の `MotorHilos` 上で `GameExporter` によるエクスポートを開始し、エクスポートスレッドからのメッセージ・進捗・完了を mutex で保護されたキューで受け取り、処理の状態を `EstadoExportacion` に委譲して、自身はその描画のみを行う。

| 関数 | 説明 |
|---|---|
| `explicit ExportDialog(const std::string & proyectoActual="")` | 指定されたプロジェクトのダイアログを作成し、実行ファイル名、エクスポート名、Android パッケージをそこから導出した値で埋める。 |
| `~ExportDialog()` | mutex とキューを解放する前に、まずエクスポーターを破棄し、そのワーカースレッドを待機する。 |
| `void render()` | エクスポートスレッドのキューを処理し、対応するビューでモーダルを描画する（エクスポート中は閉じるボタンなし）。閉じられたときに `debeCerrarse` をマークする。 |
| `void setProyectoActual(const std::string & proyecto)` | エクスポートするプロジェクトを変更し、そこから導かれるデフォルト名を再適用する。 |
| `void seleccionarPlataformaAndroid(bool desplegarAlFinalizar=false)` | プラットフォームとして Android を選択し、エクスポート名を調整し、App Bundle なしのデバッグモードに設定し、バックグラウンドで adb デバイスを問い合わせる。要求された場合は、デバイスがあれば終了時にアプリをインストールして開くよう予約する。 |
| `const std::string & proyecto() const` | エクスポートするプロジェクトの名前を返す。ない場合は空である。 |
| `const EstadoExportacion & estado() const` | エクスポートの状態（フェーズ、結果、進捗、メッセージ）を返す。 |
| `void iniciarExportacion()` | プロジェクトの前提条件を確認し、フォームのデータ（Android のオプションを含む）で `GameExporter` の設定を組み立て、アイコンと署名を検証して、メッセージをキューに入れるコールバック付きで 1 スレッドのプールでエクスポートを起動する。いずれかが失敗した場合は、エクスポートしていない状態にエラーを残す。 |
| `Vista vista() const` | エクスポート状態の現在のフェーズに対応するビューを返す。 |
| `bool debeCerrarse() const` | ダイアログが閉じられた場合は `true` を返す。所有者は `render` の後にこれを確認し、その時点で初めてダイアログを破棄する必要がある。 |
| `void aplicarValoresPorDefectoProyecto()` | プロジェクトがある場合、実行ファイル名をプロジェクト名で、エクスポート名を接尾辞 `Export` 付きで、Android パッケージを `com.funshi.<nombre>` として埋める。 |
| `void refrescarDispositivosAndroid()` | すでに実行中でない限り、状態が `device` の adb デバイスの問い合わせを共有プールのキューに入れる。結果は `procesarColas` で回収される。 |
| `void encolarLog(const std::string & msg)` | mutex のもとでログメッセージをキューに入れる。エクスポートスレッドから呼び出される。 |
| `void encolarProgreso(float p,const std::string & etapa)` | mutex のもとで、段階を伴う進捗の更新をキューに入れる。エクスポートスレッドから呼び出される。 |
| `void encolarFinalizado(bool exito,const std::string & msg)` | mutex のもとで、結果とメッセージを伴う終了通知をキューに入れる。エクスポートスレッドから呼び出される。 |
| `void procesarColas()` | UI スレッドで、届いていれば adb デバイスのリストを取り込み、キューに入っているメッセージ、進捗、終了通知を `EstadoExportacion` に反映する。 |
| `void renderFormulario()` | フォームを描画する。プロジェクト、名前、プラットフォームとアイコン、プラットフォームに応じたデジタル署名（Authenticode、Android の keystore、または GPG）、デバイス選択と依存関係の状態を含む Android のオプション、前提条件のエラー、およびエクスポート、エクスポートして実行、キャンセルの各ボタンを表示する。 |
| `void renderProgreso()` | 進捗ビューを描画する。エクスポート名、ステージ付きの回転インジケーター、プログレスバー、ログ、およびエクスポート中は無効化される閉じるボタンを表示する。 |
| `void renderResultado()` | コピー可能なメッセージとともに結果を描画する。APK を伴う Android エクスポートが成功した場合は、デバイスへのインストールと実行を提案し、デプロイの結果を表示する。再エクスポートまたは閉じる操作ができる。 |
| `void renderSpinner(float radius=16.0f,float thickness=3.0f)` | アクティビティインジケーターとして 4 分の 3 円のアニメーション付き円弧を描画し、レイアウト上にその領域を確保する。 |

#### `enum ExportDialog::Vista`

エクスポートのフェーズに応じてダイアログが表示するビュー：`Formulario`（設定）、`Progreso`（エクスポート実行中）、`Resultado`（成功またはエラーで完了）。

#### `struct ExportDialog::LogMsg`

エクスポートスレッドからキューに入れられたログメッセージ。

#### `struct ExportDialog::ProgresoMsg`

エクスポートスレッドからキューに入れられた進捗。進捗の割合と段階の名前を持つ。

#### `struct ExportDialog::FinalizadoMsg`

エクスポートスレッドからキューに入れられた完了通知。成功で終了したかどうかと最終メッセージを持つ。

#### `struct ExportDialog::EstadoAdbAsync`

adb デバイスの非同期照会の共有状態。mutex、照会が実行中かどうか、結果が準備できているかどうか、見つかったデバイスを持つ。

### [`GUI/Export/ExportDialog.cpp`](../../FunshiEngineGL/src/GUI/Export/ExportDialog.cpp)

#### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `std::string slugPaqueteAndroid(const std::string & nombre)` | Android のパッケージ名を作るため、英数字のみを含む小文字の名前を返す。空になった場合や数字で始まる場合は先頭に `juego` を付ける。 |

### [`GUI/Export/ExportDialogVistas.cpp`](../../FunshiEngineGL/src/GUI/Export/ExportDialogVistas.cpp)

#### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `void campoRutaSistema(const char * label,const char * id,char * buffer,std::size_t tamano,const char * pista,bool conQuitar)` | システムのファイルセレクタを開いて選んだパスをバッファにコピーする参照ボタンを持つラベル付きのパスフィールドと、任意でそれを空にする削除ボタンを描画する。 |

## GUI/FileManagerGUI

プロジェクトのファイルエクスプローラーのパネル。`TreeFilesInterface` はフォルダのツリーを表示し、`ContentFolderInterface` は選択中のフォルダのエントリをカードで表示する。両者は `FileManager` の選択と、要素の作成、名前変更、移動、コピー、インポート、およびその移動をエディターのイベントバスに発行するユーティリティを共有する。

### [`GUI/FileManagerGUI/CarpetaPadre.h`](../../FunshiEngineGL/src/GUI/FileManagerGUI/CarpetaPadre.h)

#### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `inline std::string rutaCarpetaPadre(const std::string & pathRoot,const std::string & pathName,const std::string & nombreRaiz)` | 表示中のフォルダ（`pathRoot`）の親フォルダのパスを返す。表示中のフォルダがプロジェクトのルートである場合やデータが欠けている場合は空文字列を返す。コンテンツパネルの上の階層へ移動するボタンが使用する。 |

### [`GUI/FileManagerGUI/ContentFolderInterface.h`](../../FunshiEngineGL/src/GUI/FileManagerGUI/ContentFolderInterface.h)

#### `class ContentFolderInterface`

`GeneralUserInterface` から派生したファイルエクスプローラーのコンテンツパネル。選択されたフォルダのエントリをカードで表示し（ディレクトリの更新日時によるキャッシュ付き）、パンくずバー、検索、サイズ調整を備え、フォルダ・ファイル・スクリプトの作成、名前変更、削除、ドラッグによる移動またはコピー、システムからのインポート、対応するエディタでのファイルのオープンができる。

| 関数 | 説明 |
|---|---|
| `std::string crearNuevoElemento()` | 表示中のフォルダに要求された要素を作成する。`CrearCarpeta` によるフォルダ、または指定した名前のファイルである。スクリプトの場合は言語の拡張子（`.cpp`、`.java`、`.rs`、`.kt`）を付け、`FileManager` のコンポーネントテンプレートで内容を埋める。作成できた場合は空文字列を、そうでなければエラーの理由を返す。 |
| `void dibujarBarra(FileSelection * sel)` | パネルのバーを描画する。親フォルダへ上がるボタン（ルートでは無効）、押すと移動するプロジェクト相対パスのパンくずリスト、検索フィールド、カードサイズのスライダーである。 |
| `void irACarpeta(FileSelection * sel,const std::string & ruta)` | `ruta` のフォルダーに移動する。それを表示中のパスとして設定し、ツリーが再解決するよう現在のフォルダーを無効にし、変更カウンターを増やしてキャッシュを無効化する。 |
| `void recorrer(const std::string & path)` | フォルダー `path` のカードを描画する。パスまたはその更新日時が変わった場合にのみディレクトリーを一覧表示し直す。各カードでは、選択、ダブルクリックによるオープン（フォルダー、アニメーション、スプライト、テキストはエンジンのエディター、設定されたアプリケーション、またはシステムのアプリケーション）、オープン・名前変更・削除のコンテキストメニュー、移動のためのドラッグアンドドロップ（Ctrl でコピー）が可能である。 |
| `void importarRutas(const std::vector<std::string> & rutas,const std::string & destino)` | 受け取ったパスを `ImportarArchivos::pegar` でフォルダー `destino` にコピーし、キャッシュを無効化し、フォルダーがコピーされた場合はカウンターを増やし、インポートした数または最初のエラーをステータスバーに表示する。 |
| `void atenderPegadoDelSistema(const std::string & destino)` | ウィンドウにフォーカスがあり、アクティブなテキストフィールドがなく、Ctrl+V が押された場合、システムクリップボードのファイルを `destino` にインポートする。クリップボードサービスがない場合、利用できない場合、またはファイルを含まない場合はステータスバーに通知を表示する。 |
| `void invalidarCache()` | 次のフレームでディレクトリーの一覧を再取得させるため、エントリーのキャッシュを無効にする。 |
| `ContentFolderInterface(bool stateGUI,FileManager * fileManager)` | コンストラクタ。名前 `WindowNames::ShowFolder`、初期の表示状態、ツリーと選択を提供する `FileManager` でウィンドウを登録する。 |
| `void setIconosGUI(IconosGUI * iconosG)` | カードとメニューで使うアイコンプロバイダーを割り当てる。 |
| `void setEditorEventBus(EditorEventBus * bus)` | ファイルを開く操作と移動が発行されるエディターのイベントバスを割り当てる。 |
| `void setStatusBar(StatusBarInterface * barra)` | インポートとクリップボードのメッセージを表示するステータスバーを割り当てる。 |
| `void setConsultaArchivoAbierto(std::function<int (const std::string &)> consulta)` | パスを受け取り、そのファイルが別のパネルで開かれているかを示す関数を割り当てる。カードにマークを付けるために使う。 |
| `void initGUI() override` | ウィンドウを開き、メニューとモーダルを描画する。スクリプト、フォルダー、ファイルの作成および既存のフォルダーやファイルのコピーを行うコンテキストメニュー、新しい要素の名前のモーダル、名前変更のモーダル、拡張子ごとの外部アプリケーションのモーダル、スクリプトの種類の選択、ファイルとフォルダーの削除確認モーダルである。 |
| `void contentGUI() override` | 確定された削除を実行し（表示中のフォルダが削除される場合は親フォルダへ移動する）、システムからドロップされたファイルをインポートし、Ctrl+V を処理し、バーとグリッドを描画し、空き領域に要素をドロップできるゾーンを有効にする。空き領域での左クリックは選択を解除し、右クリックは作成メニューを開く。 |
| `void endGUI() override` | ImGui のウィンドウを閉じ、スタイルを復元する。 |
| `void printGUI() override` | カウンターが変わったか外部の変更があった場合は `FileManager` のツリーを更新し、ドック内の位置を保つためにウィンドウを毎フレーム描画する。内容は表示中であるか選択されたフォルダーがある場合に描画される。 |

### [`GUI/FileManagerGUI/ContentFolderInterface.cpp`](../../FunshiEngineGL/src/GUI/FileManagerGUI/ContentFolderInterface.cpp)

#### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `std::string tipoLegible(const FileManager::EntradaDirectorio & entrada)` | エクスプローラーのエントリのカードに表示する可読な種類を返す。フォルダ、マテリアル、prefab、3D モデル、画像、オーディオ、tileset、パーティクル、アニメーション、HTML インターフェース、C++/Java/Rust/Kotlin スクリプト、またはプロジェクトであり、種類が認識されない場合は大文字の拡張子を返す。 |

### [`GUI/FileManagerGUI/CrearCarpeta.h`](../../FunshiEngineGL/src/GUI/FileManagerGUI/CrearCarpeta.h)

#### `struct CrearCarpeta::Resultado`

フォルダ作成の結果。作成されたかどうかと、作成されなかった場合にユーザーに表示する理由を持つ。

#### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `inline bool nombreValido(const std::string & nombre)` | 名前が空でなく、`.` でも `..` でもなく、`/` も `\` も含まない場合に `true` を返す。 |
| `inline Resultado crear(FileManager * fileManager,const std::string & rutaPadre,const std::string & nombre)` | `FileManager::crearCarpeta` で `rutaPadre` 内にフォルダ `nombre` を作成し、選択の変更カウンターを増やす。プロジェクトがない場合、名前が空の場合、区切り文字を含む場合、その名前の要素がすでに存在する場合、またはファイルシステムが作成を拒否した場合は、理由を含む `Resultado` を返す。 |

### [`GUI/FileManagerGUI/ImportarArchivos.h`](../../FunshiEngineGL/src/GUI/FileManagerGUI/ImportarArchivos.h)

#### `struct ImportarArchivos::Resultado`

ファイルまたはフォルダのインポートの結果。コピーされた要素の数、そのうちフォルダの数、各コピーの最終パス、コピーできなかった各元要素の理由を持つ。

#### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `inline Resultado pegar(FileManager * fileManager,const std::string & destino,const std::vector<std::string> & rutas)` | 各コピー元パスを、`FileManager::nombreUnico` が生成した空き名で、必要に応じてフォルダーまたはファイルとして `destino` にコピーする。行ったコピーとエラーを含む `Resultado` を返す。 |

### [`GUI/FileManagerGUI/MigasRuta.h`](../../FunshiEngineGL/src/GUI/FileManagerGUI/MigasRuta.h)

#### `struct MigasRuta::Parte`

パンくずバーのセグメント。表示名と、そのセグメントまでの累積の絶対パスを持つ。

#### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `inline std::string sinSeparadorFinal(std::string ruta)` | 少なくとも 1 文字は残したまま、末尾の区切り文字を除いたパスを返す。 |
| `inline std::vector<Parte> partes(const std::string & raiz,const std::string & nombreRaiz,const std::string & actual)` | パス `actual` を、プロジェクトのルートを起点に、`nombreRaiz` を最初のセグメントとするパンくずのセグメントに分割する。パスがルート内にない場合は、その最後の要素を持つ単一のセグメントを返す。 |

### [`GUI/FileManagerGUI/RenombrarElemento.h`](../../FunshiEngineGL/src/GUI/FileManagerGUI/RenombrarElemento.h)

#### `struct RenombrarElemento::Resultado`

名前変更モーダルの結果。確定されたかどうか、要素のパス、新しい名前、フォルダかどうかを持つ。

#### `class RenombrarElemento::Modal`

ツリーとコンテンツパネルで共有される名前変更モーダル。要素のパス、フォルダかどうか、編集されたテキストを保持し、確定されたフレームでのみ確定された名前を返す。

| 関数 | 説明 |
|---|---|
| `void solicitar(const std::string & rutaCompleta,bool esCarpeta,const std::string & nombreActual)` | 名前を変更する要素を登録し、現在の名前をあらかじめ読み込む。モーダルは次回の `dibujar` 呼び出しで開く。 |
| `bool activo() const` | 名前変更を待っている登録済みの要素がある場合に `true` を返す。 |
| `Resultado dibujar()` | 要素が登録されていれば名前変更のモーダルを描画する。選択された名前を持つフィールドと、名前の変更（または Enter）とキャンセル（または Escape）のボタンである。確定したフレームでのみ確定済みの `Resultado` を返す。モーダルが別の方法で閉じられた場合は要求を破棄する。 |

#### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `inline std::string rutaConNombreNuevo(const std::string & ruta,const std::string & nombreNuevo)` | 最後の要素を `nombreNuevo` に置き換えたパスを返す。 |
| `inline void publicarReubicacion(EditorEventBus * bus,const std::string & rutaAnterior,const std::string & rutaNueva)` | 以前のパスと新しいパスを持つ `ArchivosReubicados` イベントをバスに発行する。バスが null の場合は何もしない。 |
| `inline bool ejecutar(FileManager * fileManager,EditorEventBus * bus,const std::string & ruta,const std::string & nombreNuevo)` | `FileManager::renombrar` で `ruta` の要素を `nombreNuevo` に名前変更し、移動をバスに発行する。名前が空の場合、パスが変わらない場合、または名前変更に失敗した場合は `false` を返す。 |

### [`GUI/FileManagerGUI/RevisionFiltroArbol.h`](../../FunshiEngineGL/src/GUI/FileManagerGUI/RevisionFiltroArbol.h)

#### `class RevisionFiltroArbol`

ファイルツリーパネルが要素数、サブフォルダー、検索フィルターのためにフォルダーを再びたどるタイミングを決める。ツリーが再スキャンされたとき、別のツリーのとき、テキストが変わったとき、またはパネルが前のフレームで描画されなかったときである。

| 関数 | 説明 |
|---|---|
| `void invalidar() noexcept` | ツリーが変わったことを記録する。次の問い合わせは再計算を求める。 |
| `bool necesitaRecalcular(const void * arbol,const char * filtro,int cuadro)` | フレーム `cuadro` でそのツリーとフィルターについて再計算が必要なら `true` を返し（null のフィルターは空として扱う）、次の問い合わせのために使った値を記録する。 |

### [`GUI/FileManagerGUI/SoltarEnCarpeta.h`](../../FunshiEngineGL/src/GUI/FileManagerGUI/SoltarEnCarpeta.h)

#### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `inline bool ctrlOCmd()` | Ctrl または Super キー（Cmd）が押されている場合は `true` を返す。 |
| `inline bool soltarEnCarpeta(FileManager * fileManager,EditorEventBus * eventoArchivos,const std::string & origen,const std::string & destFolder,bool copiar,std::string * origenCarpetaOut=nullptr)` | `copiar` に応じて、要素 `origen` を `destFolder` 内へ移動またはコピーする。移動の場合は `ArchivosReubicados` を発行する。成功した場合は変更カウンタをインクリメントし、移動元フォルダを `origenCarpetaOut` で返す。データが欠けている場合、移動先が同じフォルダである場合、または操作に失敗した場合は `false` を返す。 |

### [`GUI/FileManagerGUI/TreeFilesInterface.h`](../../FunshiEngineGL/src/GUI/FileManagerGUI/TreeFilesInterface.h)

#### `class TreeFilesInterface`

`GeneralUserInterface` から派生したファイルエクスプローラーのツリーパネル。検索フィルタと要素数を伴うツリーとしてプロジェクトのフォルダを表示し、パスごとに展開状態を保存し、フォルダの作成、名前変更、削除、ドラッグができる。選択されたフォルダを `FileSelection` を通じてコンテンツパネルと同期する。

| 関数 | 説明 |
|---|---|
| `TreeFilesInterface(bool stateGUI,FileManager * fileManager)` | コンストラクタ。名前 `WindowNames::BrowseFile` でウィンドウを登録し、`FileManager` のツリーを取得し、ルートフォルダを展開した状態にする。 |
| `TreeFilesInterface(const TreeFilesInterface &) = delete` | 削除されたコピーコンストラクタ。`TreeFilesInterface` はコピーできない。 |
| `TreeFilesInterface & operator =(const TreeFilesInterface &) = delete` | 削除されたコピー代入演算子。`TreeFilesInterface` は代入できない。 |
| `void setIconosGUI(IconosGUI * iconosG)` | 行とメニューで使うアイコンプロバイダーを割り当てる。 |
| `void setEditorEventBus(EditorEventBus * bus)` | ファイルの移動が発行されるエディターのイベントバスを割り当てる。 |
| `void initGUI() override` | ウィンドウを開き、モーダルを描画する。フォルダー削除の確認（現在のツリーに対して解決される）、新規フォルダーの作成、および名前変更であり、名前変更では表示中のパスと展開されたパスを更新して再スキャンを要求する。 |
| `void contentGUI() override` | カウンターが変わった場合や外部変更があった場合はツリーを更新し、要求されたナビゲーションを適用し、作成ボタンと検索を持つバー、ルートフォルダのボックスとその行ツリーを描画し、最後に遅延削除を実行する。その際、選択が削除されるブランチ内にあれば先に選択を解除する。 |
| `void endGUI() override` | ImGui のウィンドウを閉じ、スタイルを復元する。 |
| `void printGUI() override` | ドック内の位置を保つためにウィンドウを毎フレーム描画し、内容は表示中の場合のみ描画する。 |
| `void refrescarArbol()` | `FileManager` のツリーを再スキャンして新しいツリーを取り込み、キューにある削除を破棄し、処理済みの変更カウンターを記録して、フィルターを再計算するよう印を付ける。 |
| `void aplicarNavegacionPendiente()` | 選択で要求されたナビゲーションを適用する。現在のツリーに対してパスを解決し、現在のフォルダおよび表示フォルダとして設定し、すべての親を展開する。 |
| `TreeIG::RowResult drawFolderRow(File * element,bool wasOpen)` | フォルダの行を描画する。選択の背景、サブフォルダがあれば矢印（フィルター時は強制的に開く）、アイコン、名前、要素数である。クリックで選択し、ドラッグ元として使え、ドロップされた要素を受け付ける。ノードが開いたままかどうかと、切り替えられたかどうかを返す。 |
| `void prepararFiltro()` | ツリーか検索テキストが変わったとき、またはパネルが前のフレームで描画されなかったときに、ツリーをたどって各フォルダーの子の数とサブフォルダーの有無を計算する。フィルターが有効なら一致するフォルダーとその親を表示対象にし、一致がなければそれを示す。何も変わっていなければ計算済みの結果をそのまま使う。 |
| `void menuCarpeta(Carpeta * carpeta)` | フォルダーのコンテキストメニューを描画する。名前変更と削除（ルートを除く）、サブフォルダーの作成のオプションを持つ。 |
| `void destinoSoltar(Carpeta * carpeta)` | 最後の要素をドロップ先にする。パスをドラッグして重ねると通知を表示し、ドロップすると `soltarEnCarpeta` で要素をフォルダに移動する。 |
| `void dibujarMenuCrear()` | 選択中のフォルダ（またはルート）用に作成ボタンのメニューを描画する。新規フォルダまたは新規スクリプトであり、スクリプトはコンテンツパネルに要求され、そのパネルが前面に表示される。 |
| `std::string etiquetaCarpeta(Carpeta * carpeta) const` | フォルダの表示名を返す。ルートであればプロジェクトのルートの表示名を、それ以外の場合はそのフォルダ名を返す。 |

### [`GUI/FileManagerGUI/TreeFilesInterface.cpp`](../../FunshiEngineGL/src/GUI/FileManagerGUI/TreeFilesInterface.cpp)

#### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `std::string rutaDe(Carpeta * c)` | ツリー内のフォルダの完全なパス（`pathRoot` + 区切り文字 + `pathName`）を返す。 |
| `std::string rutaDeElemento(File * elemento)` | ファイルツリー内の要素の完全なパスを返す。 |
| `void limpiarYLiberarSubarbol(ArbolEnlazado<File * > * arbol,Position<File * > * p,std::set<std::string> & openPaths)` | `p` からサブツリーを走査し、そのパスを `openPaths` から取り除き、後順でツリーのノードを削除して各 `File` を解放する。 |
| `void trasladarPrefijoEnPaths(std::set<std::string> & paths,const std::string & prefixViejo,const std::string & prefixNuevo)` | パスの集合内で、プレフィックス `prefixViejo` の配下にある各パスについて、そのプレフィックスを `prefixNuevo` に置き換える。 |
| `bool estaEnSubarbol(ArbolEnlazado<File * > * arbol,Carpeta * carpeta,Carpeta * objetivo)` | 親をたどって、`carpeta` が `objetivo` またはツリー内のその子孫の 1 つである場合は `true` を返す。 |

## GUI/MenusGUI

モデル・ビュー・プレゼンターの構成でエディターのスタートメニューを実装する。`MenuModel` は ImGui に依存せずに状態と設定を保持し、`MenuView` はメイン、オプション、プロジェクト設定の各画面を描画し、`StartMenuPresenter` はメニューが開いているか閉じるべきかをエンジンの他の部分に伝える。`MenuGUI` は 3 つの部品を組み立てるファサードであり、ディスクからプロジェクトのリストを更新し、設定の各変更を `EditorEventBus` に発行する。

### [`GUI/MenusGUI/MenuGUI.h`](../../FunshiEngineGL/src/GUI/MenusGUI/MenuGUI.h)

#### `class MenuGUI`

スタートメニューのファサード。`MenuModel`、`StartMenuPresenter`、`MenuView` を所有し、メインループが使用するインターフェース（クローズの照会または要求、描画、設定の読み書き、プロジェクトに関する要求）を公開する。モデルの各変更を `EditorEventBus` のイベントに変換し、更新日時に基づくプロジェクトリストとその次元のキャッシュを保持する。

| 関数 | 説明 |
|---|---|
| `MenuGUI(GLFWwindow * window)` | モデル、プレゼンター、ビュー（終了ボタン用に GLFW ウィンドウを受け取る）を構築し、モデルの変更を `publicarCambio` で発行するためにファサードを購読させる。 |
| `bool ConsultarMenu() const` | `StartMenuPresenter::MenuEstaActivo` に従い、メニューが表示されている場合に `true` を返す。 |
| `void SetMenuActivo(bool abierto)` | `abierto` が `true` の場合はメニューを Principal ビューで開く。`false` でメニューが表示されている場合は、モデルを `Ninguna` ビューにしてメニューを閉じる。 |
| `void Renderizar()` | `MenuView::printGUI` に委譲してメニューのアクティブな画面を描画する。メニューが表示されていない場合は何も描画しない。 |
| `bool ConsultarCierre()` | 待機中のクローズ要求ごとに一度だけ `true` を返す（`StartMenuPresenter::DebeCerrar` が消費し、さらにメニューを非表示にする）。 |
| `void PedirCierre()` | プレゼンターにメニューのクローズ要求を登録する。これは `ConsultarCierre` で消費される。 |
| `float getSensibilidadCamara() const` | モデルに保存されている、マウスによるカメラ回転の感度を返す。 |
| `void setSensibilidadCamara(float sensibilidad)` | モデルにカメラ回転の感度を割り当てる。値が正の場合はバス上で `SensibilidadCambio` が発行される。 |
| `float getSensibilidadMovimientoCamara() const` | エディターカメラの移動速度（WASD）の倍率を返す。 |
| `void setSensibilidadMovimientoCamara(float sensibilidad)` | モデルにカメラ移動の倍率を割り当てる。正の場合は `SensibilidadMovimientoCambio` が発行される。 |
| `float getVolumenMaestro() const` | 効果音のマスター音量（0 から 1）を返す。 |
| `void setVolumenMaestro(float volumen)` | モデルにマスター音量を割り当てる。[0, 1] の範囲内であれば `VolumenCambio` が発行される。 |
| `float getEscalaInterfaz() const` | インターフェースのスケールを返す（0 はモニターに応じた自動を意味する）。 |
| `void setEscalaInterfaz(float escala)` | モデルにインターフェーススケールを割り当てる。0 または 0.5〜4 の範囲であれば `EscalaInterfazCambio` が発行される。 |
| `const Apariencia & getApariencia() const` | モデルに保存されたエディターの外観プロファイルを返す。 |
| `void setApariencia(const Apariencia & valor)` | モデルに外観プロファイルを割り当てる。現在のものと異なる場合は `AparienciaCambio` が発行される。 |
| `const MapaAtajosEditor & getAtajosEditor() const` | グローバル 3D プロファイルのショートカットマップを返す。 |
| `void setAtajosEditor(const MapaAtajosEditor & valor)` | グローバル 3D プロファイルのショートカットマップを置き換える。変わった場合は `AtajosEditorCambio` が発行される。 |
| `const GestorPerfilesAtajosEditor & getPerfilesAtajos() const` | エディターのショートカットプロファイルの完全なマネージャーを返す。 |
| `void setPerfilesAtajos(const GestorPerfilesAtajosEditor & valor)` | ショートカットプロファイルのマネージャーを置き換える。変わった場合は `AtajosEditorCambio` が発行される。 |
| `void reiniciarConfiguracion()` | モデル内の言語、感度、音量、スケール、外観、ショートカットをデフォルト値に戻す。これにより `ReiniciarConfiguracion` が発行される。 |
| `const std::string & getNombreProyecto() const` | メニューで選択されたプロジェクトの名前を返す。 |
| `void setNombreProyecto(const std::string & nombre)` | モデルに選択中のプロジェクト名を割り当てる。 |
| `const std::string & getProyectoARenombrar() const` | 名前変更待ちのプロジェクトの元の名前を返す。ない場合は空文字列を返す。 |
| `void setProyectoARenombrar(const std::string & nombre)` | 名前を変更するプロジェクトの元の名前をモデルに登録する。 |
| `void limpiarProyectoARenombrar()` | 保留中の名前変更要求を破棄する。 |
| `const std::string & getProyectoAEliminar() const` | 削除待ちのプロジェクトの名前を返す。ない場合は空文字列を返す。 |
| `void setProyectoAEliminar(const std::string & nombre)` | 削除が確定したプロジェクトをモデルに登録する。 |
| `void limpiarProyectoAEliminar()` | 保留中の削除要求を破棄する。 |
| `const std::string & getProyectoADesvincular() const` | レジストリからの削除を待っているプロジェクトの名前を返す。ない場合は空文字列を返す。 |
| `void setProyectoADesvincular(const std::string & nombre)` | ファイルを削除せずにレジストリから除外するプロジェクトをモデルに登録する。 |
| `void limpiarProyectoADesvincular()` | 保留中のリンク解除要求を破棄する。 |
| `const MenuModel::PedidoImportar & getImportacion() const` | 待機中のプロジェクトのインポート要求を返す（ない場合はフォルダが空）。 |
| `void limpiarImportacion()` | 保留中のインポート要求を破棄する。 |
| `void setResultadoImportacion(const MenuModel::ResultadoImportar & resultado)` | ビューが表示できるよう、直前のインポートの結果をモデルに保存する。 |
| `MenuModel::SeccionConfig getSeccionConfig() const` | 「プロジェクト設定」ビューでアクティブなセクションを返す。 |
| `void setSeccionConfig(MenuModel::SeccionConfig seccion)` | プロジェクト設定ビューのアクティブなセクションを変更する。 |
| `MenuModel::AccionProyecto getAccionProyecto() const` | ユーザーの最後のプロジェクト操作の意図（`Ninguna`、`Abrir` または `Crear`）を返す。 |
| `void setAccionProyecto(MenuModel::AccionProyecto accion)` | 直前のプロジェクトアクションの意図を登録する。 |
| `void limpiarAccionProyecto()` | プロジェクトアクションの意図を `Ninguna` に戻す。 |
| `DimensionProyecto getDimensionProyecto() const` | 新規プロジェクト用に選ばれた次元（2D または 3D）を返す。 |
| `void setDimensionProyecto(DimensionProyecto dimension)` | 新しいプロジェクトに選択された次元を割り当てる。 |
| `const std::string & getUbicacionCrearProyecto() const` | プロジェクト作成用に選択された親フォルダーを返す（空の場合はデフォルトのプロジェクトフォルダーを意味する）。 |
| `void setUbicacionCrearProyecto(const std::string & ubicacion)` | 新しいプロジェクトを作成する親フォルダを割り当てる。 |
| `void limpiarUbicacionCrearProyecto()` | プロジェクト作成用に選択された親フォルダーを空にする。 |
| `const std::string & getUltimoProyectoCreado() const` | セッション中に作成されたプロジェクトの名前を返す。最近のプロジェクト一覧で優先表示される。 |
| `void setUltimoProyectoCreado(const std::string & nombre)` | セッション中に作成されたプロジェクトの名前を登録する。 |
| `void actualizarProyectos()` | `ProjectManager::descubrirProyectos` でプロジェクトを検出し、それぞれの次元を取得し（設定が変わっていなければキャッシュを再利用）、最大 4 件の最近のプロジェクトを計算する。名前、パス、次元、最近のプロジェクトをモデルに保存し、プロジェクトフォルダとレジストリの更新日時を記憶する。 |
| `void refrescarProyectosSiCorresponde()` | リストが読み込まれていない場合、無効化されている場合、または最後に作成したプロジェクトが変わった場合は `actualizarProyectos` を呼び出す。そうでない場合は 2 秒ごとにプロジェクトフォルダーと `proyectos.json` の存在と更新日時を比較し、いずれかが変わった場合にのみ更新する。 |
| `void invalidarCacheProyectos()` | 次の `refrescarProyectosSiCorresponde` で再読み込みされるよう、プロジェクトリストを古いものとしてマークする。 |
| `const std::string & getIdioma() const` | アクティブな言語のコード（例えば `es`）を返す。 |
| `void setIdioma(const std::string & valor)` | モデルに言語（コードに正規化したもの）を割り当てる。これにより `IdiomaCambio` が発行される。 |
| `void setEditorEventBus(EditorEventBus * bus)` | 設定の変更が発行されるエディターのイベントバス（非所有）を割り当てる。 |
| `void setIconosGUI(IconosGUI * iconos)` | エディターのアイコンプロバイダーをビューに渡す。プロバイダーがない場合、画面は画像なしで描画される。 |
| `void publicarCambio(MenuModel::Campo campo)` | モデルの変更されたフィールドを、その現在値を持つ対応する `EditorEvent`（言語、感度、音量、スケール、外観、ショートカット、またはリセット）に変換し、バスに発行する。バスがない場合やフィールド `Nombre` の場合は何もしない。 |

#### `struct MenuGUI::CacheDimensionProyecto`

プロジェクトの次元のキャッシュのエントリ。設定ファイルのパス、存在したかどうか、その更新日時、読み取った次元を持つ。

### [`GUI/MenusGUI/MenuModel.h`](../../FunshiEngineGL/src/GUI/MenusGUI/MenuModel.h)

#### `class MenuModel`

ImGui にも GLFW にも依存しないスタートメニューの状態。アクティブなビューとセクション、作成または開くプロジェクトのデータ、パスと次元を伴うプロジェクトのリスト、名前変更・削除・関連付け解除・インポートの要求、グローバル設定（言語、感度、音量、スケール、外観、ショートカット）を持つ。設定の各変更を `setOnCampoCambio` によって単一のオブザーバーに通知する。

| 関数 | 説明 |
|---|---|
| `void mostrarMenu()` | ビューを `Principal` に設定し、メニューを開く。 |
| `void iniciarEstudio()` | ビューを `Ninguna` に設定し、メニューを閉じてエディターに移行する。 |
| `void abrirOpciones()` | ビューを `Opciones` にする。 |
| `void abrirConfigProyecto()` | ビューを `ConfigProyecto` にする。 |
| `void volver()` | `Opciones` または `ConfigProyecto` から `Principal` に戻る。`ConfigProyecto` を離れる際はセクションを `CrearProyecto` に戻す。その他のビューでは何もしない。 |
| `bool estaVisible() const` | アクティブなビューが `Ninguna` でない場合は `true` を返す。 |
| `Vista getVista() const` | メニューのアクティブなビューを返す。 |
| `SeccionConfig getSeccionConfig() const` | 「プロジェクト設定」でアクティブなセクションを返す。 |
| `void setSeccionConfig(SeccionConfig seccion)` | プロジェクト設定のアクティブなセクションを割り当てる。 |
| `AccionProyecto getAccionProyecto() const` | 記録されたプロジェクト操作の意図を返す。 |
| `void setAccionProyecto(AccionProyecto accion)` | プロジェクトアクションの意図を登録する。 |
| `void limpiarAccionProyecto()` | プロジェクトアクションの意図を `Ninguna` に戻す。 |
| `DimensionProyecto getDimensionProyecto() const` | 新規プロジェクト用に選ばれた次元を返す（デフォルトは 3D）。 |
| `void setDimensionProyecto(DimensionProyecto dimension)` | 新しいプロジェクトの次元を割り当てる。 |
| `const std::string & getUbicacionCrearProyecto() const` | プロジェクト作成用に選択された親フォルダーを返す。 |
| `void setUbicacionCrearProyecto(const std::string & ubicacion)` | プロジェクトを作成する親フォルダを割り当てる。 |
| `void limpiarUbicacionCrearProyecto()` | プロジェクト作成用に選択された親フォルダーを空にする。 |
| `const std::string & getNombreProyecto() const` | 選択されたプロジェクトの名前を返す（デフォルトは "Nuevo Proyecto"）。 |
| `void setNombreProyecto(const std::string & nombre)` | 選択中のプロジェクト名を割り当て、`Campo::Nombre` でオブザーバーに通知する。 |
| `const std::vector<std::string> & getProyectosDisponibles() const` | 利用可能なプロジェクト名のリストを返す。 |
| `void setProyectosDisponibles(const std::vector<std::string> & proyectos)` | 利用可能なプロジェクトのリストを置き換える。 |
| `const std::vector<std::string> & getProyectosRecientes() const` | 最近開いたプロジェクトのリストを返す。 |
| `void setProyectosRecientes(const std::vector<std::string> & proyectos)` | 最近のプロジェクトのリストを置き換える。 |
| `const std::string & getUltimoProyectoCreado() const` | セッション中に最後に作成されたプロジェクトの名前を返す。 |
| `void setUltimoProyectoCreado(const std::string & nombre)` | セッション中に最後に作成されたプロジェクトの名前を登録する。 |
| `bool existeProyecto(const std::string & nombre) const` | 名前が利用可能なプロジェクトのリストに含まれる場合は `true` を返す。Windows では大文字小文字を区別せずに、その他のシステムでは完全一致で比較する。空の名前は `false` を返す。 |
| `const std::string & getProyectoARenombrar() const` | 名前変更待ちのプロジェクトの元の名前を返す。 |
| `void setProyectoARenombrar(const std::string & nombre)` | 名前を変更するプロジェクトの元の名前を登録する。 |
| `void limpiarProyectoARenombrar()` | 名前変更要求を空にする。 |
| `const std::string & getProyectoAEliminar() const` | 削除待ちのプロジェクトの名前を返す。 |
| `void setProyectoAEliminar(const std::string & nombre)` | 削除するプロジェクトを登録する。 |
| `void limpiarProyectoAEliminar()` | 削除要求を空にする。 |
| `const std::string & getProyectoADesvincular() const` | レジストリからの削除を待っているプロジェクトの名前を返す。 |
| `void setProyectoADesvincular(const std::string & nombre)` | ファイルを削除せずにレジストリから除外するプロジェクトを登録する。 |
| `void limpiarProyectoADesvincular()` | リンク解除要求を空にする。 |
| `const PedidoImportar & getImportacion() const` | 待機中のインポート要求を返す。 |
| `void pedirImportacion(const std::string & carpeta,const std::string & nombre,bool copiar=false,const std::string & destinoPadre=std::string ())` | フォルダー、名前、コピーまたはリンクのモード、出力先を持つインポート要求を記録し、前回のインポートの結果を消去する。 |
| `void limpiarImportacion()` | インポート要求を空にする。 |
| `const ResultadoImportar & getResultadoImportacion() const` | 最後のインポートの結果を返す。 |
| `void setResultadoImportacion(const ResultadoImportar & resultado)` | 直前のインポートの結果を保存する。 |
| `const std::string & getIdioma() const` | アクティブな言語のコードを返す。 |
| `void setIdioma(const std::string & valor)` | `Localizacion::normalizarIdioma` で正規化して言語を割り当て（コードと完全な名前の両方を受け付ける）、`Campo::Idioma` を通知する。 |
| `const std::vector<std::string> & getIdiomas() const` | `Localizacion` のすべての言語のコードを順に返す。静的なベクターで一度だけ計算される。 |
| `const char * traducir(Localizacion::Texto texto) const` | `Localizacion::texto` で解決した、指定されたテキストをアクティブな言語で返す。 |
| `float getSensibilidadCamara() const` | マウスによるカメラ回転の感度を返す（デフォルトは 0.15）。 |
| `void setSensibilidadCamara(float sensibilidad)` | カメラ回転の感度を割り当て、`Campo::SensibilidadCamara` を通知する。0 以下の値は無視する。 |
| `float getSensibilidadMovimientoCamara() const` | エディターカメラの移動倍率を返す（デフォルトは 1）。 |
| `void setSensibilidadMovimientoCamara(float sensibilidad)` | カメラ移動の倍率を割り当て、`Campo::SensibilidadMovimientoCamara` を通知する。0 以下の値は無視する。 |
| `float getVolumenMaestro() const` | 効果音のマスター音量を返す（デフォルトは 1）。 |
| `void setVolumenMaestro(float volumen)` | マスター音量を割り当て、`Campo::VolumenMaestro` を通知する。[0, 1] の範囲外の値は無視する。 |
| `float getEscalaInterfaz() const` | インターフェースのスケールを返す（0 = 自動）。 |
| `void setEscalaInterfaz(float escala)` | インターフェーススケールを割り当て、`Campo::EscalaInterfaz` を通知する。0 または 0.5〜4 の値のみ受け付ける。 |
| `const Apariencia & getApariencia() const` | エディターの外観プロファイルを返す。 |
| `void setApariencia(const Apariencia & valor)` | 外観プロファイルを置き換え、`Campo::Apariencia` を通知する。値が現在のものと等しい場合は何もしない。 |
| `const MapaAtajosEditor & getAtajosEditor() const` | プロファイルマネージャーのグローバル 3D プロファイルのショートカットマップを返す。 |
| `void setAtajosEditor(const MapaAtajosEditor & valor)` | グローバル 3D のショートカットマップを置き換え、`Campo::AtajosEditor` を通知する。変わらない場合は何もしない。 |
| `const GestorPerfilesAtajosEditor & getPerfilesAtajos() const` | ショートカットプロファイルのマネージャーを返す。 |
| `void setPerfilesAtajos(const GestorPerfilesAtajosEditor & valor)` | ショートカットプロファイルのマネージャーを置き換え、`Campo::AtajosEditor` を通知する。変わらない場合は何もしない。 |
| `void setDimensionesProyectos(std::map<std::string,DimensionProyecto> dims)` | プロジェクト名から次元へのマップを置き換える。 |
| `DimensionProyecto getDimensionDeProyecto(const std::string & nombre) const` | プロジェクトの既知の次元を返す。登録されておらず選択中のプロジェクトであれば選ばれた次元を、それ以外の場合は 3D を返す。 |
| `void setRutasProyectos(std::map<std::string,std::string> rutas)` | プロジェクト名からディスク上のパスへのマップを置き換える。 |
| `const std::string & getRutaDeProyecto(const std::string & nombre) const` | 指定したプロジェクトのパスを返す。不明な場合は空文字列を返す。 |
| `void restablecerConfiguracion()` | プロジェクト名は保持したまま、基本言語、感度、音量、スケール、外観、ショートカットプロファイルをデフォルト値に戻し、`Campo::Reiniciar` を通知する。 |
| `void setOnCampoCambio(OnCampoCambio cb)` | 通知される変更ごとに、変更された `Campo` を伴って呼び出される関数を登録する。以前のオブザーバーを置き換える。 |

#### `enum MenuModel::Vista`

メニューのアクティブな画面：`Principal`、`Opciones`、`ConfigProyecto` または `Ninguna`（メニューが閉じている）。

#### `enum MenuModel::SeccionConfig`

「プロジェクトの設定」ビューのアクティブなセクション：`CrearProyecto`、`Proyectos` または `Importar`。

#### `enum MenuModel::AccionProyecto`

ユーザーの最後のプロジェクト操作の意図：`Ninguna`、`Abrir` または `Crear`。プロジェクトマネージャのメッセージの文言にのみ影響する。

#### `struct MenuModel::PedidoImportar`

プロジェクトのインポート要求。元のフォルダ、名前、コピーするか（`copiar`）その場所で関連付けるか、コピー先の親フォルダを持つ。フォルダが空の場合は要求がないことを示す。

#### `struct MenuModel::ResultadoImportar`

最後のインポートの結果。結果があるかどうか、成功したかどうか、表示するローカライズ済みテキスト（名前用の `%s` を含む）、プロジェクト名を持つ。

#### `enum MenuModel::Campo`

オブザーバーへの通知で使用される、変更されたモデルのフィールド：`Nombre`、`Idioma`、`SensibilidadCamara`、`SensibilidadMovimientoCamara`、`Apariencia`、`VolumenMaestro`、`EscalaInterfaz`、`AtajosEditor` または `Reiniciar`。

### [`GUI/MenusGUI/MenuView.h`](../../FunshiEngineGL/src/GUI/MenusGUI/MenuView.h)

#### `class MenuView`

`GeneralUserInterface` から派生したスタートメニューの全画面 ImGui ビュー。`MenuModel` のアクティブなビューに応じて、メインカード、オプションウィンドウ（言語、オーディオ、外観、操作、ショートカット、ツールチェーン）、プロジェクトの設定（プロジェクトの作成、一覧表示、インポート）を描画し、ユーザーのアクションをモデルまたはプレゼンターに伝える。ダイアログとテキストバッファの状態のみを保持する。

| 関数 | 説明 |
|---|---|
| `void elegirOrigenImportar(const std::string & ruta)` | 選択されたフォルダまたはファイルを `ImportarProyecto::analizarParaRegistro` で一度だけ解析し、インポート元として保存して、その名前をバッファに事前に読み込む。空のパス（キャンセルされたダイアログ）は無視する。 |
| `ImTextureID icono(const char * ruta) const` | `IconosGUI` からアイコン `GUI-Image/<ruta>` のテクスチャを返す。アイコンプロバイダーがない場合は `ImTextureID_Invalid` を返す。 |
| `const std::string & fechaModificacion(const std::string & proyecto)` | 保存されたシーンとプロジェクト設定のうち最も新しい更新日時を `dd/mm/aaaa hh:mm` の形式で返す。どちらも存在しない場合は空を返す。値はプロジェクトごとに一度計算し、変わらない間は再利用する。 |
| `void renderizarPrincipal()` | メインメニューの中央カードを描画する。ロゴとバージョン、現在のプロジェクトのボックス（種類、日付、およびプロジェクトがない場合は無効になるスタジオ起動ボタン）、ならびにプロジェクト設定、オプション、終了の各行を表示する。終了は GLFW ウィンドウのクローズをマークする。 |
| `void renderizarOpciones()` | オプションウィンドウを描画する。言語セレクターと、オーディオ、外観（スケール、グリッド半径、テーマ、アクセント、空、色）、コントロール、ショートカット（プロファイル、プロジェクトごとの割り当て、検索、キーのキャプチャ）、プロジェクトの各タブを表示する。各変更をモデルに適用し、戻ると、モーダル確認付きの設定リセットを提供する。 |
| `bool renderizarColoresApariencia(Apariencia & ap)` | インターフェース、ステータス、ビューの色を扱う折りたたみセクションをコントラスト警告付きで描画し、保存済みテーマの管理（保存、適用、削除、エクスポート、インポート）も描画する。`ap` を変更し、何か変わった場合は `true` を返す。 |
| `void renderizarPestanaProyectosOpciones()` | toolchain のタブを描画する。管理フォルダ、ディスクの空き容量、エクスポートシステムとテストシステムのカード、Android デバイス、エミュレーターと scrcpy を起動するボタン、およびダウンロードの進捗とログを表示する。開始時またはダウンロード完了時に状態を再スキャンする。 `adb` のデバイス一覧は `ConsultaDispositivosAdb` で要求し、届いたフレームで表示する。最初の結果までは問い合わせ中であることを示す。 |
| `void renderizarConfigProyecto()` | プロジェクト設定ビューを描画する。左側にセクションのリスト（作成、件数付きのプロジェクト、インポート）と戻るボタン、右側にアクティブなセクションを表示し、その後に名前変更と削除のモーダルを描画する。 |
| `void renderizarSeccionCrearProyecto()` | プロジェクト作成セクションを描画する。2D または 3D を選ぶカード、フォルダ選択付きの名前と場所のフィールド、検証（有効かつ一意な名前、空でない場所、空きフォルダ）、および場所、名前、意図 `Crear` をモデルに登録するボタンを表示する。その下に最近のプロジェクトを一覧表示する。 |
| `void renderizarSeccionProyectos()` | `renderizarListaProyectos` を使って、利用可能なプロジェクトの完全なリストを描画する。 |
| `void renderizarListaProyectos(const std::vector<std::string> & proyectos,Localizacion::Texto titulo,Localizacion::Texto textoVacio,const char * idCaja,bool hastaAbajo)` | プロジェクトのリスト（または空のテキスト）を含むボックスを描画する。クリックすると意図 `Abrir` で選択され、ダブルクリックではさらにメニューを閉じるよう要求し、コンテキストメニューでは開く、名前変更、リストから除外、削除ができる。 |
| `void renderizarModalesProyectos()` | プロジェクトの名前変更と削除のモーダルを開いて描画する。確定時に、名前変更（元の名前と新しい名前）または削除をモデルに登録する。 |
| `void renderizarSeccionImportar()` | プロジェクトのインポートセクションのボックスとその内容を描画する。 |
| `void renderizarContenidoImportar()` | インポート画面を描画する。フォルダまたは `.fnep` ファイルを選ぶボタン、前回の結果、インポート元の解析、リンクまたはコピーのモード、検証付きの名前と場所、およびモデルに要求を登録するボタンを表示する。 |
| `MenuView(MenuModel * model,StartMenuPresenter * presenter,GLFWwindow * window)` | モデル、プレゼンター、GLFW ウィンドウへの所有権のないポインタを保存し、タイトルバーなし、固定、ドッキングなしの ImGui ウィンドウ「Menu」を構築する。 |
| `void setIconosGUI(IconosGUI * iconos)` | 画面が使うアイコンプロバイダー（非所有）を割り当てる。 |
| `void initGUI() override` | アクティブなテーマから導いた背景でウィンドウを全画面で開き、エディターの 1.3 倍の大きさのフォントをスタックに積む。 |
| `void contentGUI() override` | モデルのアクティブなビュー（メイン、オプション、プロジェクト設定）に対応する画面を描画する。 |
| `void endGUI() override` | フォントをポップし、ImGui のウィンドウを閉じ、角丸のスタイルをポップする。 |
| `void printGUI() override` | モデルが表示中であれば `initGUI`、`contentGUI`、`endGUI` を実行する。そうでなければ何も描画しない。 |

### [`GUI/MenusGUI/MenuViewDetalle.h`](../../FunshiEngineGL/src/GUI/MenusGUI/MenuViewDetalle.h)

#### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `std::string etiqueta(const MenuModel * model,Texto texto)` | 翻訳したテキストの後に `##` とテキストの内部名を付けたものを返す。これにより、言語を切り替えてもウィジェットの ImGui ID が変わらない。 |

### [`GUI/MenusGUI/MenuViewOpciones.cpp`](../../FunshiEngineGL/src/GUI/MenusGUI/MenuViewOpciones.cpp)

#### `struct MenuView::renderizarOpciones::MapaImGuiTecla`

`ImGuiKey` とショートカットで使用されるキー名を関連付ける `renderizarOpciones` のローカルなペア。キャプチャ可能なキーのテーブルを構成する。

### [`GUI/MenusGUI/MenuViewOpcionesColores.cpp`](../../FunshiEngineGL/src/GUI/MenusGUI/MenuViewOpcionesColores.cpp)

#### `struct (無名)::FilaRol`

インターフェースの色の行の記述。テーマの役割、関連付けられた ImGui の色、ラベルのテキスト、透明度を許可するかどうかを持つ。

#### `struct (無名)::EstadoTemas`

保存済みテーマのセクションのフレーム間で永続する状態。名前とパスのバッファ、最後のメッセージ、それがエラーかどうか、読み込まれたテーマのリストを持つ。

#### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `bool filaColor(const MenuModel * model,const char * id,Texto rotulo,ColorOpcional & c,const ImVec4 & vigente,Texto sinPersonalizar,bool conAlfa)` | 任意の色の行を描画する。ラベル、テーマに従っていることの表示、セレクター（現在の色から始まる）、およびカスタムであればリセットボタンである。色が変更された場合は `true` を返す。 |
| `void avisoContraste(ImGuiCol texto)` | 指定されたテキスト色とウィンドウの背景のコントラストが `AparienciaUtil` の最小値より小さい場合に警告を表示する。 |
| `ImVec4 aVec(const float c[3])` | 3 成分の RGB カラーを不透明な `ImVec4` に変換する。 |
| `EstadoTemas & estadoTemas()` | `EstadoTemas` の唯一の静的インスタンスを返す。 |

### [`GUI/MenusGUI/MenuViewProyectos.cpp`](../../FunshiEngineGL/src/GUI/MenusGUI/MenuViewProyectos.cpp)

#### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `bool filaLista(const char * id,ImTextureID icono,const char * texto,const char * extra,bool elegida,bool habilitada=true)` | アイコン、テキスト、右側の補助情報を持つ選択可能な行を描画する。クリックされ、有効である場合は `true` を返す。 |
| `ImU32 conAlfa(ImVec4 c,float alfa)` | 透明度を `alfa` に置き換え、`ImU32` に変換した色を返す。 |
| `ImU32 mezclar(const ImVec4 & a,const ImVec4 & b,float t,float alfa=1.0f)` | `t` に応じて 2 つの色の間を線形補間し、透明度 `alfa` を適用した結果を `ImU32` として返す。 |
| `void dibujarEscena2D(bool elegida)` | 最後のアイテムの上半分に 2D シーンのイラスト（プラットフォーム、キャラクター、収集アイテム、X/Y 軸）を描画し、カードが選択されていれば強調表示する。 |
| `void dibujarEscena3D(bool elegida)` | 最後のアイテムの上半分に 3D シーンのイラスト（透視グリッド、山、ブロック、影付きのキャラクター、X/Y/Z 軸）を描画し、カードが選択されていれば強調表示する。 |

### [`GUI/MenusGUI/MenuViewProyectosOpciones.cpp`](../../FunshiEngineGL/src/GUI/MenusGUI/MenuViewProyectosOpciones.cpp)

#### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `ImVec4 colorEstadoToolchain(EstadoToolchain e)` | ツールチェーンの状態に対応する色を返す。`Listo` には成功色、`Incompleto` には琥珀色、`NoInstalado` にはエラー色を返す。 |
| `void dibujarTarjetaToolchain(const EstadoSistemaToolchain & st,GestorToolchains & gestor,const GestorToolchains::EstadoTarea & tareaPropia,std::uint64_t espacioLibreMB,std::uint64_t espacioReservadoMB,bool espacioConocido,bool & pedirReescaneo,int & logAbiertoId,std::string & contenidoLogAbierto)` | ツールチェーンのカードを描画する。タイトル、状態、説明とライセンス、パスとコンポーネント、インストール・更新・検証・ダウンロードのキャンセルのボタン、プログレスバー、再読み込み・クリア・コピーの操作を持つログビューアーである。 |

### [`GUI/MenusGUI/StartMenuPresenter.h`](../../FunshiEngineGL/src/GUI/MenusGUI/StartMenuPresenter.h)

#### `class StartMenuPresenter`

`MenuModel` とエンジンの他の部分の仲介役。メニューが開いているかどうかに応答し、一度だけ消費されるクローズ要求を管理し、外部からプロジェクト名を同期する。何も描画しない。

| 関数 | 説明 |
|---|---|
| `explicit StartMenuPresenter(MenuModel * modelo)` | モデルへの所有権のないポインタを保存する。待機中のクローズ要求はない状態で始まる。 |
| `bool MenuEstaActivo() const` | モデルが表示されている場合に `true` を返す。 |
| `void PedirCierre()` | メニューのクローズ要求をマークする。 |
| `bool DebeCerrar()` | クローズ要求がある場合はそれを消費し、モデル上でメニューが表示されていれば閉じて `true` を返す。要求がない場合は `false` を返す。 |
| `void NotificarNombreProyecto(const std::string & nombre)` | メニューの外部から受け取ったプロジェクト名をモデルに設定する。 |
| `const MenuModel * GetModel() const` | モデルへの const ポインタを返す。 |

### [`GUI/MenusGUI/TextosImportar.h`](../../FunshiEngineGL/src/GUI/MenusGUI/TextosImportar.h)

#### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `inline Localizacion::Texto textoProblemaImportar(ImportarProyecto::Problema problema)` | 各 `ImportarProyecto::Problema`（存在しない、プロジェクトではない、すでにプロジェクトにある、名前が無効または重複、コピーエラー）を説明する `Localizacion::Texto` を返す。`Ninguno` の場合はプロジェクトのインポート完了のテキストを返す。 |

## GUI/ModsGUI

ロードされた mod が登録したパネルを収容するエディターのウィンドウ。エンジンが各ウィンドウを作成して開き、その中で mod が渡した描画 callback を呼び出し、コレクションを `RegistroPanelesMods` と同期させる。

### [`GUI/ModsGUI/PanelModInterface.h`](../../FunshiEngineGL/src/GUI/ModsGUI/PanelModInterface.h)

#### `class PanelModInterface`

mod が登録したパネルをラップする、`GeneralUserInterface` から派生したエディタのウィンドウ。エンジンは表示タイトルと一意の永続化キーでウィンドウを開き、その中で mod の描画コールバックを呼び出す。

| 関数 | 説明 |
|---|---|
| `PanelModInterface(const std::string & nombreVentana,const std::string & titulo)` | ウィンドウキー `nombreVentana`（ImGui の ID と永続化に使用）と表示タイトルでラッパーを構築する。初期状態では閉じている。 |
| `void printGUI() override` | `RegistroPanelesMods` でパネルを探してその開閉状態を取得し、エディターのスタイルで ImGui ウィンドウ `titulo##clave` を開き、内容を描画して、結果の状態（例えば X で閉じられたかどうか）をレジストリに戻す。パネルが登録されていない場合は何もしない。 |
| `void contentGUI() override` | エンジンの ImGui コンテキスト、利用可能な領域、デルタタイムで `ContextoMod` を構築し、所有者の mod をレジストリ上で実行中の mod としてマークして、その描画コールバックを呼び出す。その後、以前の実行中の mod を復元する。 |
| `const std::string & getTitulo() const` | パネルウィンドウの表示タイトルを返す。 |

### [`GUI/ModsGUI/PanelesModsInterface.h`](../../FunshiEngineGL/src/GUI/ModsGUI/PanelesModsInterface.h)

#### `class PanelesModsInterface`

mod が登録したパネルのための `PanelModInterface` ウィンドウのコレクション。フレームごとに `RegistroPanelesMods` と同期し、新しいパネルのラッパーを作成し、アンロードされた mod のラッパーを削除する。

| 関数 | 説明 |
|---|---|
| `PanelesModsInterface()` | コレクションを構築し、直ちにパネルのレジストリと同期する。 |
| `void printGUI()` | コレクションをレジストリと同期し、各パネルを描画する。 |
| `std::vector<std::pair<std::string,std::string>> etiquetas() const` | ウィンドウメニュー用に、登録されたすべてのパネルの (ウィンドウキー, 表示タイトル) のペアを返す。 |
| `bool mismasEtiquetas(const std::vector<std::pair<std::string,std::string>> & etiquetas) const` | `etiquetas` が登録済みパネルと同じ（ウィンドウキー, 表示タイトル）の組を同じ順序で持っていれば、リストを作らずに `true` を返す。 |
| `void sincronizar()` | パネルが `RegistroPanelesMods` にないラッパーを削除し、まだラッパーを持たない登録済みの各パネルに `PanelModInterface` を作成する。 |

## GUI/Navegacion

エディタービューのナビゲーション用の視覚的補助。エディターを非表示にしてオービット中のオービット半径など、入力モジュールが生成するカメラ情報を ImGui で描画する。

### [`GUI/Navegacion/SidebarOrbitaGUI.h`](../../FunshiEngineGL/src/GUI/Navegacion/SidebarOrbitaGUI.h)

#### `class SidebarOrbitaGUI`

カメラの軌道の現在の半径を、最小値と最大値を伴う塗りつぶされた縦バーとして表示する ImGui オーバーレイ。入力モジュールが生成した `EstadoOrbita` を読み取り、独自の状態は保持しない。

| 関数 | 説明 |
|---|---|
| `void dibujar(const EstadoOrbita & estado)` | オービットが有効であれば、左上隅に装飾なしの ImGui ウィンドウを描画する。ローカライズされたタイトル、`progreso` に応じて塗りつぶされる縦のバー、最小と最大の限界値を伴う現在の半径を表示する。オービットが無効な場合は何も描画しない。 |
| `static float progreso(float radio,float radioMinimo,float radioMaximo)` | `radioMinimo` と `radioMaximo` の間での `radio` の正規化した位置を [0, 1] に制限して返す。範囲が空または逆転している場合は 0 を返す。 |

## GUI/ObjetosGUI

エディターのインスペクターと、各種コンポーネントの編集パネル。`SettingsObjectInterface` は選択中のオブジェクトをそのコンポーネントとともに折りたたみ可能なボックスで表示し、`SettingsComponent` の各派生クラスは ImGui でそのコンポーネントのフィールドを描画し、元に戻せるコマンドで変更を適用する。プロジェクトのファイルセレクター、複数編集、地形と tilemap のペイントツールを含む。

### [`GUI/ObjetosGUI/Animador2D/SettingsAnimador2D.h`](../../FunshiEngineGL/src/GUI/ObjetosGUI/Animador2D/SettingsAnimador2D.h)

#### `class SettingsAnimador2D`

`Animador2D` 用のインスペクタのパネル。状態図 `.animgraph.json` を関連付け、現在の状態または読み込みエラーを表示し、オブジェクトを Animaciones タブで開くためのイベントを発行する。オブジェクトに `SpriteRenderer` が必要である。

| 関数 | 説明 |
|---|---|
| `explicit SettingsAnimador2D(GameObject * objeto)` | 指定されたオブジェクト用のパネルを構築し、編集対象のコンポーネントの型として `Animador2D` を登録する。 |
| `void showDataComponent() override` | オブジェクトが `SpriteRenderer` を持つ場合、ステート図のフィールド（assets のルートからの相対パスで保存し、現在のフレームを適用してオブジェクトを変更済みとしてマークする）、現在の状態またはグラフのエラー、およびエディターのバスに `AbrirEnAnimaciones` を発行するボタンを描画する。`SpriteRenderer` がない場合は警告のみを表示する。 |
| `Component * getComponent() override` | パネルが編集する `Animador2D` コンポーネントを返す。インスペクターが設定したもの、なければオブジェクトのその型の最初のものである。 |

### [`GUI/ObjetosGUI/Animador2D/SettingsAnimador2D.cpp`](../../FunshiEngineGL/src/GUI/ObjetosGUI/Animador2D/SettingsAnimador2D.cpp)

#### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `bool esGrafoJson(const std::string & ruta)` | パスが空でなく、大文字小文字を区別せずに拡張子が `.json` である場合は `true` を返す。 |

### [`GUI/ObjetosGUI/ArrastreComponente.h`](../../FunshiEngineGL/src/GUI/ObjetosGUI/ArrastreComponente.h)

#### `struct ArrastreComponente::Payload`

インスペクタからコンポーネントをドラッグするための ImGui のペイロード（`COMPONENT_DRAG`）。元のパネル（インスペクタ内での並べ替え用）、元のオブジェクトの id、コンポーネント（階層内の別のオブジェクトにクローンするため）、表示名を持つ。

### [`GUI/ObjetosGUI/Audio/SettingsAudioSource.h`](../../FunshiEngineGL/src/GUI/ObjetosGUI/Audio/SettingsAudioSource.h)

#### `class SettingsAudioSource`

`AudioSource` 用のインスペクタのパネル。ドラッグまたはセレクタで割り当てられるオーディオファイル、音量、空間サウンド、ループ、自動再生、注入された `AudioEngine` を使う再生・停止ボタンを持つ。

| 関数 | 説明 |
|---|---|
| `void asignarClip(const std::string & ruta)` | 元に戻せるコマンドによってオーディオのパスをコンポーネントに割り当てる。パスが現在のものと同じ場合、またはオーディオ形式（wav、ogg、mp3、flac）でない場合は無視し、`stderr` に報告する。空のパスはオーディオを削除する。 |
| `explicit SettingsAudioSource(GameObject * gameObject)` | 指定されたオブジェクト用のパネルを構築し、編集対象のコンポーネントの型として `AudioSource` を登録する。 |
| `void setAudioEngine(AudioEngine * motor)` | 再生のプレビューに使うオーディオエンジンを割り当てる。 |
| `void showDataComponent() override` | オーディオファイルのフィールド（ドロップとプロジェクトのセレクター付き）、音量、空間化、ループ、自動再生のチェックボックス、再生/停止ボタン、およびエンジンのすべてのサウンドを停止するボタンを描画する。コンポーネントがエンジンを持たない場合はインスペクターのエンジンを共有し、エンジンがない場合はボタンを無効にする。 |
| `Component * getComponent() override` | パネルが編集する `AudioSource` コンポーネントを返す。インスペクターが設定したもの、なければオブジェクトのその型の最初のものである。 |

### [`GUI/ObjetosGUI/Audio/SettingsMusica.h`](../../FunshiEngineGL/src/GUI/ObjetosGUI/Audio/SettingsMusica.h)

#### `class SettingsMusica`

`Musica` 用のインスペクタのパネル。上へ移動・下へ移動・削除のコントロールを伴う順序付きのトラックリスト、トラック追加用のフィールド、音量、フェード時間、リストのリピート、自動再生、再生・停止ボタンを持つ。

| 関数 | 説明 |
|---|---|
| `explicit SettingsMusica(GameObject * gameObject)` | 指定されたオブジェクト用のパネルを構築し、編集対象のコンポーネントの型として `Musica` を登録する。 |
| `void setAudioEngine(AudioEngine * motor)` | 再生ボタンを有効にするために使うオーディオエンジンを割り当てる。 |
| `void showDataComponent() override` | 番号、アイコン、名前とともに各トラックとその移動・削除ボタン、トラックを追加するフィールド（オーディオ形式のみ、ドロップまたはセレクター）、音量、フェード、繰り返し、自動再生、および再生と停止のボタンを描画する。ボタンはエンジンやトラックがない場合は無効になる。 |
| `Component * getComponent() override` | パネルが編集する `Musica` コンポーネントを返す。インスペクターが設定したもの、なければオブジェクトのその型の最初のものである。 |

### [`GUI/ObjetosGUI/Audio/SettingsMusica.cpp`](../../FunshiEngineGL/src/GUI/ObjetosGUI/Audio/SettingsMusica.cpp)

#### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `std::string nombreArchivo(const std::string & ruta)` | 最後の区切り文字 `/` または `\` に続く `ruta` の部分を返す。区切り文字がない場合はパス全体を返す。 |

### [`GUI/ObjetosGUI/CambioPanel.h`](../../FunshiEngineGL/src/GUI/ObjetosGUI/CambioPanel.h)

#### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `void ejecutar(EditorController * editor,std::string descripcion,std::function<void ()> hacer,std::function<void ()> deshacer)` | パネルの変更を、エディターの `GestorComandos` で元に戻せるコマンドとして実行する。エディターもマネージャーもない場合は `hacer` を適用するだけにする。 |
| `std::function<Component * ()> localizador(EditorController * editor,GameObject * objeto,Component * componente,std::function<Component * (GameObject *)> tipoDe)` | 呼び出されるとエディターのシーンでオブジェクトを id で探し直し、同じコンポーネントがまだそのオブジェクトにあればそれを、なければ `tipoDe` が返すものを返す関数を返す。オブジェクトがシーンに存在しない場合、その関数は `nullptr` を返す。 |

### [`GUI/ObjetosGUI/CambioPanel.cpp`](../../FunshiEngineGL/src/GUI/ObjetosGUI/CambioPanel.cpp)

#### `class CambioPanel::(無名)::ComandoFuncion`

任意の 2 つの関数によって実行と取り消しを行い、固定の説明を返す `IComando` の実装。`CambioPanel::ejecutar` が使用する。

| 関数 | 説明 |
|---|---|
| `ComandoFuncion(std::string descripcion,std::function<void ()> hacer,std::function<void ()> deshacer)` | 説明と、実行および取り消しの関数でコマンドを構築する。 |
| `void ejecutar() override` | 実行関数があれば呼び出す。 |
| `void deshacer() override` | 元に戻す関数があれば呼び出す。 |
| `std::string descripcion() const override` | コマンドの説明を返す。 |

#### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `bool tieneComponente(GameObject * objeto,Component * componente)` | コンポーネントがオブジェクトのコンポーネントリストにある場合は `true` を返す。 |

### [`GUI/ObjetosGUI/Camera/SettingsCamera.h`](../../FunshiEngineGL/src/GUI/ObjetosGUI/Camera/SettingsCamera.h)

#### `class SettingsCamera`

`CameraComponent` 用のインスペクタのパネル。投影、正射影ズーム、視野角、クリッピング面、前景（viewmodel）のパラメータ、速度、プレビューを持つ。2D プロジェクトでは投影と透視のフィールドを非表示にする。

| 関数 | 説明 |
|---|---|
| `explicit SettingsCamera(GameObject * gameObject)` | 指定されたオブジェクト用のパネルを構築し、編集対象のコンポーネントの型として `CameraComponent` を登録する。 |
| `void setDimension(DimensionProyecto dimension)` | 透視投影のフィールドを非表示にするかを決める、プロジェクトの次元を設定する。 |
| `void showDataComponent() override` | カメラのフィールドを描画する。3D では投影、視野角、前景のニアクリップ面と FOV を、投影が正射影の場合は正射影のズームを描画し、ニアクリップ面とファークリップ面、速度、プレビューのチェックボックスも描画する。 |
| `Component * getComponent() override` | パネルが編集する `CameraComponent` コンポーネントを返す。インスペクターが設定したもの、なければオブジェクトのその型の最初のものである。 |

### [`GUI/ObjetosGUI/Colliders/SettingsColliderCapsula.h`](../../FunshiEngineGL/src/GUI/ObjetosGUI/Colliders/SettingsColliderCapsula.h)

#### `class SettingsColliderCapsula`

`CapsuleCollider` 用のインスペクタのパネル。コライダーの表示コントロール、元に戻す履歴付きのカプセルの半径・高さ・軸、ローカル変換のパネルを持つ。

| 関数 | 説明 |
|---|---|
| `explicit SettingsColliderCapsula(GameObject * objeto)` | オブジェクトの最初の `CapsuleCollider` を取得してパネルを構築し、コライダーのローカル変換用の `SettingsTransform` を作成する。 |
| `~SettingsColliderCapsula()` | パネル内部の `SettingsTransform` を解放する。 |
| `void setEditor(EditorController * editor)` | オブジェクトのリジッドボディを再構築するために使う `EditorController` を割り当てる。 |
| `void showDataComponent() override` | collider の表示コントロールと、カプセルをリアルタイムで更新し離したときに単一のコマンドを登録する半径と高さのフィールド、および変更を即座に登録する軸セレクターを描画する。その下にローカル変換を表示する。 |
| `void alFijarObjetivo() override` | 設定された対象コンポーネントが `CapsuleCollider` であれば、それをパネルが編集するコライダーとして取得する。 |
| `Component * getComponent() override` | パネルが編集する `CapsuleCollider` を返す。 |
| `Forma formaActual() const` | 編集中のカプセルの現在の形状（半径、高さ、軸）を返す。 |
| `void fijarAhora(const Forma & forma)` | 履歴を記録せずに、形状をカプセルに適用し、そのコリジョンを再構築する。 |
| `void registrar(const Forma & nueva,const Forma & anterior)` | 形状 `anterior` から `nueva` への変更を元に戻せるコマンドとして実行する。適用時にカプセルを再特定し、そのコリジョンを再構築する。 |

#### `struct SettingsColliderCapsula::Forma`

1 つの単位として適用、取り消し、やり直しされるカプセルの完全な形状（半径、高さ、軸）。

| 関数 | 説明 |
|---|---|
| `bool operator ==(const Forma & o) const` | 半径、高さ、軸が一致する場合に `true` を返す。 |
| `bool operator !=(const Forma & o) const` | 形状の半径、高さ、または軸が異なる場合に `true` を返す。 |

### [`GUI/ObjetosGUI/Colliders/SettingsColliderCapsula.cpp`](../../FunshiEngineGL/src/GUI/ObjetosGUI/Colliders/SettingsColliderCapsula.cpp)

#### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `void reconstruir(EditorController * ed,CapsuleCollider * c)` | カプセルの衝突を再構築する。エディターがあり所有者が `RigidBody` を持つ場合は `refreshRigidBody` でボディを再作成し、そうでない場合は衝突形状を無効化する。 |
| `void aplicarForma(CapsuleCollider * c,const SettingsColliderCapsula::Forma & f)` | シェイプの半径、高さ、軸をカプセルに割り当てる。 |

### [`GUI/ObjetosGUI/Colliders/SettingsColliderCubo.h`](../../FunshiEngineGL/src/GUI/ObjetosGUI/Colliders/SettingsColliderCubo.h)

#### `class SettingsColliderCubo`

`CubeCollider` 用のインスペクタのパネル。コライダーの表示コントロール、元に戻す履歴付きの半径、ローカル変換のパネルを持つ。

| 関数 | 説明 |
|---|---|
| `void aplicarRadio(float nuevo,float anterior)` | `CubeCollider` の半径の `anterior` から `nuevo` への変更を元に戻せるコマンドとして記録する。エディタがあればそれでオブジェクトの剛体を再構築し、エディタがなければ衝突シェイプを無効化する。 |
| `explicit SettingsColliderCubo(GameObject * objeto)` | オブジェクトの最初の `CubeCollider` を取得してパネルを構築し、コライダーのローカル変換用の `SettingsTransform` を作成する。 |
| `~SettingsColliderCubo()` | パネル内部の `SettingsTransform` を解放する。 |
| `void setEditor(EditorController * editor)` | オブジェクトのリジッドボディを再構築するために使う `EditorController` を割り当てる。 |
| `void showDataComponent() override` | collider の表示コントロールと半径フィールドを描画する。半径フィールドはドラッグ中に `CubeCollider` をリアルタイムで更新し（形状を再構築する）、離したときに単一のコマンドを登録し、無効な値の場合は元に戻す。その下にローカル変換のパネルを表示する。 |
| `void alFijarObjetivo() override` | 設定された対象コンポーネントが `CubeCollider` であれば、それをパネルが編集するコライダーとして取得する。 |
| `Component * getComponent() override` | パネルが編集する `CubeCollider` を返す。 |

### [`GUI/ObjetosGUI/Colliders/SettingsColliderEsfera.h`](../../FunshiEngineGL/src/GUI/ObjetosGUI/Colliders/SettingsColliderEsfera.h)

#### `class SettingsColliderEsfera`

`EsfereCollider` 用のインスペクタのパネル。コライダーの表示コントロール、元に戻す履歴付きの半径、ローカル変換のパネルを持つ。

| 関数 | 説明 |
|---|---|
| `void aplicarRadio(float nuevo,float anterior)` | `EsfereCollider` の半径の `anterior` から `nuevo` への変更を元に戻せるコマンドとして記録する。エディタがあればそれでオブジェクトの剛体を再構築し、エディタがなければ衝突シェイプを無効化する。 |
| `explicit SettingsColliderEsfera(GameObject * objeto)` | オブジェクトの最初の `EsfereCollider` を取得してパネルを構築し、コライダーのローカル変換用の `SettingsTransform` を作成する。 |
| `~SettingsColliderEsfera()` | パネル内部の `SettingsTransform` を解放する。 |
| `void setEditor(EditorController * editor)` | オブジェクトのリジッドボディを再構築するために使う `EditorController` を割り当てる。 |
| `void showDataComponent() override` | collider の表示コントロールと半径フィールドを描画する。半径フィールドはドラッグ中に `EsfereCollider` をリアルタイムで更新し（形状を再構築する）、離したときに単一のコマンドを登録し、無効な値の場合は元に戻す。その下にローカル変換のパネルを表示する。 |
| `void alFijarObjetivo() override` | 設定された対象コンポーネントが `EsfereCollider` であれば、それをパネルが編集するコライダーとして取得する。 |
| `Component * getComponent() override` | パネルが編集する `EsfereCollider` を返す。 |

### [`GUI/ObjetosGUI/Colliders/SettingsColliderMalla.h`](../../FunshiEngineGL/src/GUI/ObjetosGUI/Colliders/SettingsColliderMalla.h)

#### `class SettingsColliderMalla`

`MallaCollider` 用のインスペクタのパネル。コライダーの表示コントロール、凹モード（静的のみ）、元に戻す履歴付きの半径、ローカル変換のパネルを持つ。

| 関数 | 説明 |
|---|---|
| `void aplicarRadio(float nuevo,float anterior)` | `MallaCollider` の半径の `anterior` から `nuevo` への変更を元に戻せるコマンドとして記録する。エディタがあればそれでオブジェクトの剛体を再構築し、エディタがなければ衝突シェイプを無効化する。 |
| `void aplicarConcava(bool nuevo,bool anterior)` | `MallaCollider` の凹モードの変更を元に戻せるコマンドとして記録する。所有者が `RigidBody` を持っていれば剛体を再作成し、持っていなければ衝突シェイプを無効化する。 |
| `explicit SettingsColliderMalla(GameObject * objeto)` | オブジェクトの最初の `MallaCollider` を取得してパネルを構築し、コライダーのローカル変換用の `SettingsTransform` を作成する。 |
| `~SettingsColliderMalla()` | パネル内部の `SettingsTransform` を解放する。 |
| `void setEditor(EditorController * editor)` | オブジェクトのリジッドボディを再構築するために使う `EditorController` を割り当てる。 |
| `void showDataComponent() override` | collider の表示コントロール、凹形状メッシュのチェックボックス、および半径フィールドを描画する。半径フィールドはドラッグ中に `MallaCollider` をリアルタイムで更新し（形状を再構築する）、離したときに単一のコマンドを登録し、無効な値の場合は元に戻す。その下にローカル変換のパネルを表示する。 |
| `void alFijarObjetivo() override` | 設定された対象コンポーネントが `MallaCollider` であれば、それをパネルが編集するコライダーとして取得する。 |
| `Component * getComponent() override` | パネルが編集する `MallaCollider` を返す。 |

### [`GUI/ObjetosGUI/Colliders/SettingsColliderTerreno.h`](../../FunshiEngineGL/src/GUI/ObjetosGUI/Colliders/SettingsColliderTerreno.h)

#### `class SettingsColliderTerreno`

`TerrenoCollider` 用のインスペクタのパネル。コライダーの表示コントロール、地形の物理シェイプのブロック情報、衝突を再読み込みするボタン、ローカル変換のパネルを持つ。

| 関数 | 説明 |
|---|---|
| `explicit SettingsColliderTerreno(GameObject * objeto)` | オブジェクトの最初の `TerrenoCollider` を取得してパネルを構築し、コライダーのローカル変換用の `SettingsTransform` を作成する。 |
| `void setEditor(EditorController * editor)` | オブジェクトのリジッドボディを再構築するために使う `EditorController` を割り当てる。 |
| `void showDataComponent() override` | collider の表示コントロール、形状の heightfield ブロック、メッシュブロック、空ブロックの数を示すヘルプテキスト、コリジョンを再構築するボタン（`refreshRigidBody` または形状の無効化による）、およびローカル変換を描画する。 |
| `void alFijarObjetivo() override` | 設定された対象コンポーネントが `TerrenoCollider` であれば、それをパネルが編集するコライダーとして取得する。 |
| `Component * getComponent() override` | パネルが編集する `TerrenoCollider` を返す。 |
| `~SettingsColliderTerreno()` | パネル内部の `SettingsTransform` を解放する。 |

### [`GUI/ObjetosGUI/Colliders/SettingsColliderTilemap.h`](../../FunshiEngineGL/src/GUI/ObjetosGUI/Colliders/SettingsColliderTilemap.h)

#### `class SettingsColliderTilemap`

`TilemapCollider` 用のインスペクタのパネル。コライダーの表示コントロール、説明テキスト、現在のタイルから衝突を再構築するボタン、ローカル変換のパネルを持つ。

| 関数 | 説明 |
|---|---|
| `explicit SettingsColliderTilemap(GameObject * objeto)` | オブジェクトの最初の `TilemapCollider` を取得してパネルを構築し、コライダーのローカル変換用の `SettingsTransform` を作成する。 |
| `~SettingsColliderTilemap()` | パネル内部の `SettingsTransform` を解放する。 |
| `void setEditor(EditorController * editor)` | オブジェクトのリジッドボディを再構築するために使う `EditorController` を割り当てる。 |
| `void showDataComponent() override` | collider の表示コントロール、説明テキスト、タイルからコリジョンを再構築するボタン（`refreshRigidBody` または形状の無効化による）とそのツールチップ、およびローカル変換を描画する。 |
| `void alFijarObjetivo() override` | 設定された対象コンポーネントが `TilemapCollider` であれば、それをパネルが編集するコライダーとして取得する。 |
| `Component * getComponent() override` | パネルが編集する `TilemapCollider` を返す。 |

### [`GUI/ObjetosGUI/Colliders/SettingsColliderVisual.h`](../../FunshiEngineGL/src/GUI/ObjetosGUI/Colliders/SettingsColliderVisual.h)

#### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `inline void dibujar(Collider * collider)` | コライダー共通の表示コントロールを描画する。シーンでの可視性のチェックボックス、カスタム色のチェックボックス、およびそれが有効な場合は RGBA カラーピッカーである。 |

### [`GUI/ObjetosGUI/Color/SettingsColor.h`](../../FunshiEngineGL/src/GUI/ObjetosGUI/Color/SettingsColor.h)

#### `class SettingsColor`

`Color` コンポーネント用のインスペクタのパネル。オブジェクトの補助色を編集し、適用する。

| 関数 | 説明 |
|---|---|
| `explicit SettingsColor(GameObject * gameObject)` | 指定されたオブジェクト用のパネルを構築し、編集対象のコンポーネントの型として `Color` を登録する。 |
| `void showDataComponent() override` | オブジェクトの補助色のセレクターを描画し、毎フレーム `setColor` で適用する。 |
| `Component * getComponent() override` | パネルが編集する `Color` コンポーネントを返す。インスペクターが設定したもの、なければオブジェクトのその型の最初のものである。 |

### [`GUI/ObjetosGUI/Efectos/SettingsEfectoPantalla.h`](../../FunshiEngineGL/src/GUI/ObjetosGUI/Efectos/SettingsEfectoPantalla.h)

#### `class SettingsEfectoPantalla`

`EfectoPantalla` 用のインスペクタのパネル。エフェクトの shader、カメラモードまたはゾーンモード（形状、サイズ、ブレンド距離）、カメラ、強度、順序、優先度、フェード、エディタでのプレビュー、フラグメントの uniform から得られるパラメータを持つ。各調整は元に戻すステップとして記録される。

| 関数 | 説明 |
|---|---|
| `SettingsEfectoPantalla(GameObject * objeto,EditorController * editor)` | 指定されたオブジェクト用のパネルを構築し、編集対象の型として `EfectoPantalla` を登録し、元に戻す操作とカメラの一覧表示に使うエディタを保存する。 |
| `void showDataComponent() override` | エフェクトのデータに対してすべてのフィールドを描画する。変更を検出すると以前の状態を保存し、アクティブなコントロールがなくなった時点でそれを単一の元に戻すコマンドとして登録する。 |
| `Component * getComponent() override` | パネルが編集する `EfectoPantalla` コンポーネントを返す。インスペクターが設定したもの、なければオブジェクトのその型の最初のものである。 |
| `void releerUniforms(const std::string & ruta)` | ファイルのパスまたは更新日時が変わった場合にのみ、fragment を再読み込みしてその uniform をリフレクションする。読み込めない場合はリストを空にし、読み込みを失敗としてマークする。 |
| `bool editarCamara(funshi::escena::EfectoPantalla & d)` | アクティブなカメラと、`CameraComponent` を持つシーンのオブジェクトのコンボを描画し、保存されたカメラが存在しない場合は警告する。選択が変わった場合は `true` を返す。 |
| `bool editarParametros(funshi::escena::EfectoPantalla & d)` | パラメータを shader の uniform と同期し（読み取れない場合はエラーを表示する）、型（浮動小数点、ベクトル、色、画像）に応じてパラメータごとのフィールドを持つセクションを描画する。何か変更された場合は `true` を返す。 |
| `void registrarCambio(EfectoPantalla & efecto)` | 変更前に保存したデータからエフェクトの現在のデータへの変更を、元に戻せるコマンドとして登録する。適用時にコンポーネントを再特定する。 |

### [`GUI/ObjetosGUI/Efectos/SettingsEfectoPantalla.cpp`](../../FunshiEngineGL/src/GUI/ObjetosGUI/Efectos/SettingsEfectoPantalla.cpp)

#### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `bool esImagen(const std::string & ruta)` | `ruta` の拡張子が `.png`、`.jpg`、`.jpeg`、`.bmp`、または `.tga` であるかを示す。 |

### [`GUI/ObjetosGUI/Escena/SettingsPropiedadesEscena.h`](../../FunshiEngineGL/src/GUI/ObjetosGUI/Escena/SettingsPropiedadesEscena.h)

#### `class SettingsPropiedadesEscena`

ルートの `PropiedadesEscena` 用のインスペクタのパネル。3D では環境光とフォグ、2D では独自の背景色、両方で重力を扱う。1 回のドラッグ全体が 1 つの元に戻せる変更として記録される。

| 関数 | 説明 |
|---|---|
| `SettingsPropiedadesEscena(GameObject * raiz,EditorController * editor,DimensionProyecto dimension)` | エディタとプロジェクトの次元を使ってシーンのルート用のパネルを構築し、編集対象の型として `PropiedadesEscena` を登録する。 |
| `void showDataComponent() override` | 次元に応じてプロパティのフィールドを描画し、アクティブなコントロールがなくなった時点で、以前の状態と現在の状態を伴う `AjustarPropiedadesEscenaComando` を実行する。 |
| `Component * getComponent() override` | パネルが編集する `PropiedadesEscena` コンポーネントを返す。インスペクターが設定したもの、なければオブジェクトのその型の最初のものである。 |

### [`GUI/ObjetosGUI/Grid/SettingsGrid.h`](../../FunshiEngineGL/src/GUI/ObjetosGUI/Grid/SettingsGrid.h)

#### `class SettingsGrid`

`Grid` 用のインスペクタのパネル。無限グリッドの表示と色を扱い、その密度が固定であることについての注記を持つ。

| 関数 | 説明 |
|---|---|
| `explicit SettingsGrid(GameObject * gameObject)` | 指定されたオブジェクト用のパネルを構築し、編集対象のコンポーネントの型として `Grid` を登録する。 |
| `void showDataComponent() override` | グリッドの表示チェックボックスと色セレクター、および情報ノートを描画する。 |
| `Component * getComponent() override` | パネルが編集する `Grid` コンポーネントを返す。インスペクターが設定したもの、なければオブジェクトのその型の最初のものである。 |

### [`GUI/ObjetosGUI/Interface/SettingsInterface.h`](../../FunshiEngineGL/src/GUI/ObjetosGUI/Interface/SettingsInterface.h)

#### `class SettingsInterface`

`InterfaceComponent` 用のインスペクタのパネル。インターフェースの HTML ファイル、アンカー、オフセット、自動または固定のサイズ、Z オーダーを扱い、ヘッダーにアクティブのチェックボックスと、インターフェースをスクリプトのフィールドに割り当てるためのドラッグ元を持つ。

| 関数 | 説明 |
|---|---|
| `explicit SettingsInterface(GameObject * gameObject)` | 指定されたオブジェクト用のパネルを構築し、編集対象のコンポーネントの型として `InterfaceComponent` を登録する。 |
| `void showDataComponent() override` | `.html` ファイルのフィールド、アンカー、オフセット、自動または手動のサイズ、Z 値、およびオブジェクト名を伴う `COMPONENTE_INTERFAZ` のドラッグ元として機能するボタンを描画する。 |
| `bool tieneActivoEnCabecera() override` | オブジェクトが `InterfaceComponent` を持つ場合は `true` を返す。 |
| `bool activoEnCabecera() override` | `InterfaceComponent` が存在しアクティブな場合に `true` を返す。 |
| `void fijarActivoEnCabecera(bool activo) override` | 編集中の `InterfaceComponent` を有効または無効にする。 |
| `Component * getComponent() override` | パネルが編集する `InterfaceComponent` コンポーネントを返す。インスペクターが設定したもの、なければオブジェクトのその型の最初のものである。 |

### [`GUI/ObjetosGUI/Interface/SettingsInterface.cpp`](../../FunshiEngineGL/src/GUI/ObjetosGUI/Interface/SettingsInterface.cpp)

#### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `bool esHtml(const std::string & ruta)` | パスが大文字小文字を区別せずに `.html` で終わる場合は `true` を返す。 |

### [`GUI/ObjetosGUI/Interfaz/SettingsCanvasUI.h`](../../FunshiEngineGL/src/GUI/ObjetosGUI/Interfaz/SettingsCanvasUI.h)

#### `class SettingsComponenteUI`

Canvas の UI コンポーネントのパネルの基底テンプレート。型 `C` を登録し、そのコンポーネントを返し、各派生クラスが実装する仮想メソッド `dibujar(C&)` に描画を委譲する。

| 関数 | 説明 |
|---|---|
| `virtual void dibujar(C & componente) = 0` | 受け取った UI コンポーネントのフィールドを描画する純粋仮想メソッド。 |
| `explicit SettingsComponenteUI(GameObject * objeto)` | 指定されたオブジェクト用のパネルを構築し、編集対象のコンポーネントとして型 `C` を登録する。 |
| `Component * getComponent() override` | パネルが編集する型 `C` のコンポーネントを返す。 |
| `void showDataComponent() override` | 型 `C` のコンポーネントが存在する場合、`dibujar` でそれを描画する。 |

#### `class SettingsCanvas`

`Canvas` 用のインスペクタのパネル。描画モード（画面、カメラ、ワールド）、カメラと平面の距離、単位あたりのピクセル数、順序、固定係数または基準解像度とブレンドによるスケーリングモード、スクリプトに割り当てるためのドラッグ元を持つ。

| 関数 | 説明 |
|---|---|
| `SettingsCanvas(GameObject * objeto,EditorController * editor)` | `Canvas` のパネルを構築し、シーンのカメラを提示するために使うエディタ（`nullptr` も可）を保存する。 |
| `void dibujar(Canvas & canvas) override` | ドラッグ元 `COMPONENTE_INTERFAZ`、固有のフィールド（カメラと距離、または 1 単位あたりのピクセル数）を伴う描画モード、順序、スケーリングを描画し、各値をその範囲に制限する。 |
| `void editarCamara(funshi::escena::Canvas & datos)` | アクティブなカメラと、名前によるシーンのカメラのコンボを描画し、変更時に編集を通知して、保存されたカメラが存在しない場合は警告する。 |

#### `class SettingsRectTransformUI`

`RectTransformUI` 用のインスペクタのパネル。アンカーとピボットのプリセット、位置、サイズ、最小・最大アンカー、ピボットを持つ。

| 関数 | 説明 |
|---|---|
| `void dibujar(RectTransformUI & rect) override` | オブジェクトが `Canvas` 内にない場合は警告し、アンカーとピボットを書き換えるプリセットのコンボ（9 つの位置またはストレッチ）と、`[0, 1]` に制限された位置、サイズ、アンカー、ピボットのフィールドを描画する。 |

#### `class SettingsImagenUI`

`ImagenUI` 用のインスペクタのパネル。テクスチャ、色、マウスのブロックを持つ。

| 関数 | 説明 |
|---|---|
| `void dibujar(ImagenUI & imagen) override` | 要素の警告を表示し、画像フィールド、RGBA カラー、マウスブロックのチェックボックスを描画する。 |

#### `class SettingsPanelUI`

`PanelUI` 用のインスペクタのパネル。色とマウスのブロックを持つ。

| 関数 | 説明 |
|---|---|
| `void dibujar(PanelUI & panel) override` | 要素の警告を表示し、RGBA カラーとマウスブロックのチェックボックスを描画する。 |

#### `class SettingsTextoUI`

`TextoUI` 用のインスペクタのパネル。テキスト、フォントサイズ、色、配置、行の折り返しを持つ。

| 関数 | 説明 |
|---|---|
| `void dibujar(TextoUI & texto) override` | 要素の警告を表示し、複数行テキスト、フォントサイズ（4..512 に制限）、色、配置、行の折り返しのチェックボックスを描画する。 |

#### `class SettingsBotonUI`

`BotonUI` 用のインスペクタのパネル。インタラクティブ性と、通常時・ホバー時・押下時の色を持つ。

| 関数 | 説明 |
|---|---|
| `void dibujar(BotonUI & boton) override` | 要素の警告を表示し、操作可否のチェックボックス、3 つの状態の色、ヘルプノートを描画する。 |

#### `class SettingsGrupoUI`

`GrupoUI` 用のインスペクタのパネル。グループのアルファ、インタラクティブ性、マウスのブロックを持つ。

| 関数 | 説明 |
|---|---|
| `void dibujar(GrupoUI & grupo) override` | グループのアルファのスライダー（0..1 に制限）と、操作可否およびマウスブロックのチェックボックスを描画する。 |

#### `class SettingsDeslizadorUI`

`DeslizadorUI` 用のインスペクタのパネル。インタラクティブ性、最小値、最大値、値、ステップ、背景・塗り・つまみの色を持つ。

| 関数 | 説明 |
|---|---|
| `void dibujar(DeslizadorUI & deslizador) override` | 要素の警告を表示し、操作可否、最小値と最大値（最大値は決して最小値を下回らない）、範囲に制限された値、非負の刻み幅、3 つの色を描画する。 |

#### `class SettingsCasillaUI`

`CasillaUI` 用のインスペクタのパネル。チェック状態、インタラクティブ性、テキスト、フォントサイズ、背景・チェックマーク・テキストの色を持つ。

| 関数 | 説明 |
|---|---|
| `void dibujar(CasillaUI & casilla) override` | 要素の警告を表示し、チェック状態と操作可否のチェックボックス、テキスト、制限されたフォントサイズ、背景・チェックマーク・テキストの色を描画する。 |

#### `class SettingsDesplegableUI`

`DesplegableUI` 用のインスペクタのパネル。インタラクティブ性、選択肢、選択されたインデックス、フォントサイズ、背景・リスト・ハイライト・テキストの色を持つ。

| 関数 | 説明 |
|---|---|
| `void dibujar(DesplegableUI & desplegable) override` | 要素の警告を表示し、操作可否、複数行テキストとしての選択肢（1 行に 1 つ、空行なし）、選択肢の範囲に制限された選択インデックス、フォントサイズ、4 つの色を描画する。 |

### [`GUI/ObjetosGUI/Interfaz/SettingsCanvasUI.cpp`](../../FunshiEngineGL/src/GUI/ObjetosGUI/Interfaz/SettingsCanvasUI.cpp)

#### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `void avisosElemento(GameObject * objeto)` | オブジェクトが `Canvas` 内にない場合、または `RectTransformUI` を持たない場合に警告を表示する。 |
| `bool campoComboByte(const char * etiqueta,std::uint8_t & valor,const Texto * opciones,int cantidad)` | 1 バイトの値に対して最大 8 つの翻訳済みの選択肢を持つコンボを描画する。選択が変わった場合は `true` を返す。 |
| `void campoFraccion2(const char * etiqueta,float * v)` | 2 成分のフィールドを描画し、編集時に両方の値を範囲 `[0, 1]` に制限する。 |

### [`GUI/ObjetosGUI/Interfaz/SettingsInterfazGrafica.h`](../../FunshiEngineGL/src/GUI/ObjetosGUI/Interfaz/SettingsInterfazGrafica.h)

#### `class SettingsInterfazGrafica`

`InterfazGrafica` 用のインスペクタのパネル。Z オーダー、追加・並べ替え・有効化・設定のための Nativa・Web・Kotlin レイヤーのリスト、選択されたレイヤーと共有のキー／値状態の編集を扱い、ヘッダーにアクティブのチェックボックスを持つ。

| 関数 | 説明 |
|---|---|
| `explicit SettingsInterfazGrafica(GameObject * gameObject)` | 指定されたオブジェクト用のパネルを構築し、編集対象のコンポーネントの型として `InterfazGrafica` を登録する。 |
| `void showDataComponent() override` | Z 順、操作とレイヤー追加ボタンを含むレイヤーのセクション、選択中のレイヤーのセクション（ネイティブキャンバスのウィジェット、HTML ファイルと Web のサイズ、または Kotlin のスクリプト、クラス、再ロード）、および共有状態のセクションを描画する。 |
| `bool tieneActivoEnCabecera() override` | オブジェクトが `InterfazGrafica` を持つ場合は `true` を返す。 |
| `bool activoEnCabecera() override` | `InterfazGrafica` が存在しアクティブな場合に `true` を返す。 |
| `void fijarActivoEnCabecera(bool activo) override` | 編集中の `InterfazGrafica` を有効または無効にする。 |
| `Component * getComponent() override` | パネルが編集する `InterfazGrafica` コンポーネントを返す。インスペクターが設定したもの、なければオブジェクトのその型の最初のものである。 |

### [`GUI/ObjetosGUI/Interfaz/SettingsInterfazGrafica.cpp`](../../FunshiEngineGL/src/GUI/ObjetosGUI/Interfaz/SettingsInterfazGrafica.cpp)

#### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `bool terminaEn(const std::string & ruta,const char * extension)` | 小文字にしたパスの拡張子が `extension` と等しい場合は `true` を返す。 |
| `bool editarTexto(const char * etiqueta,std::string & valor,char * buffer,std::size_t tamano)` | 指定したバッファを使って、文字列のテキストフィールドを描画する。編集された場合は `true` を返し、`valor` を更新する。 |
| `int filaCapa(CapaInterfaz & capa,bool seleccionada,bool primera,bool ultima)` | アクティブのチェックボックス、種類・id・z 付きの選択可能な名前、上へ・下へ・削除のボタンを持つレイヤーの行を描画する。選択された場合は 0、上へは 1、下へは 2、削除は 3、操作がなければ -1 を返す。 |

### [`GUI/ObjetosGUI/Light/SettingsLight.h`](../../FunshiEngineGL/src/GUI/ObjetosGUI/Light/SettingsLight.h)

#### `class SettingsLight`

`Light` 用のインスペクタのパネル。ライトの種類、拡散色・環境色・鏡面色、スポットライトのカットオフ角、非指向性ライトの減衰を持つ。

| 関数 | 説明 |
|---|---|
| `explicit SettingsLight(GameObject * gameObject)` | 指定されたオブジェクト用のパネルを構築し、編集対象のコンポーネントの型として `Light` を登録する。 |
| `void showDataComponent() override` | ライトの種類、3 つの色、スポットの場合はカットオフ角、方向ライトでない場合は定数、線形、二次の減衰を含むセクションを描画する。 |
| `Component * getComponent() override` | パネルが編集する `Light` コンポーネントを返す。インスペクターが設定したもの、なければオブジェクトのその型の最初のものである。 |

### [`GUI/ObjetosGUI/Material/EditorMaterialGUI.h`](../../FunshiEngineGL/src/GUI/ObjetosGUI/Material/EditorMaterialGUI.h)

#### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `bool dibujarEditorMaterial(Material & material,int & presetAplicado,IPreviewMaterial * preview=nullptr,const std::string & clave=std::string (),const EntornoPanel * entorno=nullptr)` | マテリアルのエディターを描画する。プリセット、拡散・環境光・鏡面反射・発光の色、光沢度、両面表示、不透明度、切り抜きしきい値付きの透明モード、4 つのテクスチャマップ、カスタム shader である。`preview` が利用可能であれば、`clave` のサンプル球を無効化して再レンダリングし、それを表示する。マテリアルが変更された場合は `true` を返す。 |

### [`GUI/ObjetosGUI/Material/SettingsMaterial.h`](../../FunshiEngineGL/src/GUI/ObjetosGUI/Material/SettingsMaterial.h)

#### `class SettingsMaterial`

`Material` 用のインスペクタのパネル。オブジェクトの id で識別される任意のプレビューとともに `dibujarEditorMaterial` に委譲する。

| 関数 | 説明 |
|---|---|
| `SettingsMaterial(GameObject * gameObject,IPreviewMaterial * preview=nullptr)` | 任意のプレビューを伴って指定されたオブジェクト用のパネルを構築し、編集対象の型として `Material` を登録する。 |
| `~SettingsMaterial()` | デストラクター。独自のリソースは解放しない。 |
| `void showDataComponent() override` | プレビューキー `material:<id>` でオブジェクトのマテリアルのエディターを描画する。 |
| `Component * getComponent() override` | パネルが編集する `Material` コンポーネントを返す。インスペクターが設定したもの、なければオブジェクトのその型の最初のものである。 |

### [`GUI/ObjetosGUI/Materiales/SettingsMateriales.h`](../../FunshiEngineGL/src/GUI/ObjetosGUI/Materiales/SettingsMateriales.h)

#### `class SettingsMateriales`

メッシュの領域ごとのマテリアルである `Materiales` 用のインスペクタのパネル。領域を `Model` のサブメッシュと同期し、領域の追加と削除を可能にし、各領域のマテリアルを `dibujarEditorMaterial` で編集する。

| 関数 | 説明 |
|---|---|
| `SettingsMateriales(GameObject * gameObject,EditorController * editor,IPreviewMaterial * preview=nullptr)` | オブジェクト、エディタ（`AssetManager` からメッシュを取得するため）、任意のプレビューを使ってパネルを構築し、編集対象の型として `Materiales` を登録する。 |
| `~SettingsMateriales()` | デストラクター。独自のリソースは解放しない。 |
| `void showDataComponent() override` | ノート、領域をモデルのサブメッシュのマテリアル名と同期するボタン、結果メッセージ付きの新しい領域を追加するフィールド、および領域ごとのマテリアルエディターと削除ボタンを含むセクションを描画する。 |
| `Component * getComponent() override` | パネルが編集する `Materiales` コンポーネントを返す。インスペクターが設定したもの、なければオブジェクトのその型の最初のものである。 |

### [`GUI/ObjetosGUI/Model/SettingsModel.h`](../../FunshiEngineGL/src/GUI/ObjetosGUI/Model/SettingsModel.h)

#### `class SettingsModel`

`Model` 用のインスペクタのパネル。ドラッグまたはプロジェクトのセレクタで割り当てられるメッシュ、描画レイヤー、レンダー優先度、インポスターモード、バウンディングボックスの範囲を持ち、変更は元に戻せる。

| 関数 | 説明 |
|---|---|
| `void asignarRuta(const std::string & ruta)` | 元に戻せるコマンドとしてメッシュのパスを `Model` に割り当てる。現在のものと同じ場合、または Assimp がその形式を読めない場合は無視し、`stderr` に報告する。 |
| `explicit SettingsModel(GameObject * objeto)` | オブジェクトの最初の `Model` を取得してパネルを構築し、それを編集対象の型として登録する。 |
| `void showDataComponent() override` | メッシュのフィールド（ドロップと Assimp の形式で絞り込んだセレクター付き）、描画レイヤー、レンダー優先度、インポスターのモードを元に戻せるコマンドとして描画し、利用可能であればバウンディングボックスの寸法と中心を描画する。 |
| `void alFijarObjetivo() override` | 設定された対象コンポーネントが `Model` であれば、それをパネルが編集するモデルとして取得する。 |
| `Component * getComponent() override` | パネルが編集する `Model` を返す。 |

### [`GUI/ObjetosGUI/Particulas/SettingsAnimadorEsqueletico.h`](../../FunshiEngineGL/src/GUI/ObjetosGUI/Particulas/SettingsAnimadorEsqueletico.h)

#### `class SettingsAnimadorEsqueletico`

`AnimadorEsqueletico` 用のインスペクタのパネル。再生、ループ、速度、ブレンド時間、ルートモーション、非表示のボーン、アクティブなクリップ、状態図、Animaciones タブへのアクセスを持つ。

| 関数 | 説明 |
|---|---|
| `explicit SettingsAnimadorEsqueletico(GameObject * gameObject)` | 指定されたオブジェクト用のパネルを構築し、編集対象のコンポーネントの型として `AnimadorEsqueletico` を登録する。 |
| `void showDataComponent() override` | 再生コントロールと非表示ボーンを描画する。オブジェクトの `Model` がクリップを持つスケルトンを含む場合はクリップのコンボ（ボーン、クリップ、時間のデータ付き）を、そうでなければ自由入力のテキストを提供する。リセット、状態またはエラー付きのステート図、および `AbrirEnAnimaciones` を発行するボタンを含む。何か変更されるとオブジェクトを変更済みとしてマークする。 |
| `Component * getComponent() override` | パネルが編集する `AnimadorEsqueletico` コンポーネントを返す。インスペクターが設定したもの、なければオブジェクトのその型の最初のものである。 |

### [`GUI/ObjetosGUI/Particulas/SettingsAnimadorEsqueletico.cpp`](../../FunshiEngineGL/src/GUI/ObjetosGUI/Particulas/SettingsAnimadorEsqueletico.cpp)

#### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `bool esGrafoJson(const std::string & ruta)` | `ruta` が空でなく、アニメーションステートグラフの形式である拡張子 `.json`（大文字小文字を区別しない）を持つかを示す。 |

### [`GUI/ObjetosGUI/Particulas/SettingsAnimadorTransform.h`](../../FunshiEngineGL/src/GUI/ObjetosGUI/Particulas/SettingsAnimadorTransform.h)

#### `class SettingsAnimadorTransform`

`AnimadorTransform` 用のインスペクタのパネル。再生、ループ、速度、時刻とリセットを伴う `.anim.json` クリップ、状態図、Animaciones タブへのアクセスを持つ。

| 関数 | 説明 |
|---|---|
| `explicit SettingsAnimadorTransform(GameObject * gameObject)` | 指定されたオブジェクト用のパネルを構築し、編集対象のコンポーネントの型として `AnimadorTransform` を登録する。 |
| `void showDataComponent() override` | 再生コントロール、クリップのフィールド（ドロップまたはセレクター、相対パスで保存）、編集可能な時間とリセット（オブジェクトにポーズを適用する）を伴うクリップ情報またはそのエラー、ステート図、および `AbrirEnAnimaciones` を発行するボタンを描画する。 |
| `Component * getComponent() override` | パネルが編集する `AnimadorTransform` コンポーネントを返す。インスペクターが設定したもの、なければオブジェクトのその型の最初のものである。 |

### [`GUI/ObjetosGUI/Particulas/SettingsAnimadorTransform.cpp`](../../FunshiEngineGL/src/GUI/ObjetosGUI/Particulas/SettingsAnimadorTransform.cpp)

#### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `bool esClipJson(const char * ruta)` | パスが null でも空でもなく、大文字小文字を区別せずに拡張子が `.json` である場合は `true` を返す。 |

### [`GUI/ObjetosGUI/Particulas/SettingsEmisorParticulas.h`](../../FunshiEngineGL/src/GUI/ObjetosGUI/Particulas/SettingsEmisorParticulas.h)

#### `class SettingsEmisorParticulas`

`EmisorParticulas` 用のインスペクタのパネル。アクティブ、1 秒あたりのパーティクル数、寿命・速度・サイズの範囲、色、方向、拡散、重力、摩擦、回転、JSON のエフェクトプロファイル、パーティクルのテクスチャを持つ。

| 関数 | 説明 |
|---|---|
| `explicit SettingsEmisorParticulas(GameObject * gameObject)` | 指定されたオブジェクト用のパネルを構築し、編集対象のコンポーネントの型として `EmisorParticulas` を登録する。 |
| `void showDataComponent() override` | `ParametrosEmisor` に対するエミッターのパラメータ、エラーまたはロード済みの名前を伴うエフェクトプロファイルのフィールド、およびパーティクルのテクスチャのフィールドを描画する。 |
| `Component * getComponent() override` | パネルが編集する `EmisorParticulas` コンポーネントを返す。インスペクターが設定したもの、なければオブジェクトのその型の最初のものである。 |

### [`GUI/ObjetosGUI/Particulas/SettingsEmisorParticulas.cpp`](../../FunshiEngineGL/src/GUI/ObjetosGUI/Particulas/SettingsEmisorParticulas.cpp)

#### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `bool esPerfilJson(const std::string & ruta)` | 大文字小文字を区別せずに、パスの拡張子が `.json` である場合は `true` を返す。 |

### [`GUI/ObjetosGUI/Particulas/SettingsSocketHueso.h`](../../FunshiEngineGL/src/GUI/ObjetosGUI/Particulas/SettingsSocketHueso.h)

#### `class SettingsSocketHueso`

`SocketHueso` 用のインスペクタのパネル。有効化と、アンカーするボーンの名前を持つ。

| 関数 | 説明 |
|---|---|
| `explicit SettingsSocketHueso(GameObject * gameObject)` | 指定されたオブジェクト用のパネルを構築し、編集対象のコンポーネントの型として `SocketHueso` を登録する。 |
| `void showDataComponent() override` | アクティブのチェックボックスとボーン名のテキストフィールドを描画する。 |
| `Component * getComponent() override` | パネルが編集する `SocketHueso` コンポーネントを返す。インスペクターが設定したもの、なければオブジェクトのその型の最初のものである。 |

### [`GUI/ObjetosGUI/RigidBody/SettingsRigidBody.h`](../../FunshiEngineGL/src/GUI/ObjetosGUI/RigidBody/SettingsRigidBody.h)

#### `class SettingsRigidBody`

`RigidBody` 用のインスペクタのパネル。質量、重力とそのスケール、摩擦、センサー、衝突レイヤー、CCD モード、スリープの可否、位置と回転の軸ロックを持ち、ヘッダーにアクティブのチェックボックスを持つ。

| 関数 | 説明 |
|---|---|
| `explicit SettingsRigidBody(GameObject * objeto)` | オブジェクトの最初の `RigidBody` を取得してパネルを構築し、それを編集対象の型として登録する。 |
| `void setEditor(EditorController * editor)` | 静的から動的、またはその逆に変わったときにボディを再構築するために使う `EditorController` を割り当てる。 |
| `void showDataComponent() override` | リジッドボディのフィールドを描画する。質量が 0（静的）と正の値の間をまたいで変化した場合は、`refreshRigidBody` でボディを再構築する。 |
| `bool tieneActivoEnCabecera() override` | パネルが `RigidBody` を持つ場合は `true` を返す。 |
| `bool activoEnCabecera() override` | `RigidBody` が存在しアクティブな場合に `true` を返す。 |
| `void fijarActivoEnCabecera(bool activo) override` | 編集中の `RigidBody` を有効または無効にする。 |
| `void alFijarObjetivo() override` | 設定された対象コンポーネントが `RigidBody` であれば、それをパネルが編集するボディとして取得する。 |
| `Component * getComponent() override` | パネルが編集する `RigidBody` を返す。 |

### [`GUI/ObjetosGUI/Script/SettingsScript.h`](../../FunshiEngineGL/src/GUI/ObjetosGUI/Script/SettingsScript.h)

#### `class SettingsScript`

`Script` 用のインスペクタのパネル。コンポーネントの名前変更、再コンパイル付きのスクリプトのソース（`.cpp`、`.java`、`.rs` または `.kt`）、リフレクションされたシリアライズ済みフィールド（スカラー、参照、リスト、グループ）の編集を扱う。

| 関数 | 説明 |
|---|---|
| `explicit SettingsScript(Script * script)` | 指定された `Script` 用のパネルを構築し、それを編集対象の型として登録する。 |
| `void iniciarEdicionNombre()` | コンポーネントの現在の名前を編集用バッファーにコピーし、名前変更モードを有効にする。 |
| `bool estaEditandoNombre() const` | パネルが名前変更モードにある場合は `true` を返す。 |
| `void showDataComponent() override` | 有効な場合は名前変更、スクリプトのソースのフィールド（ドロップまたは選択するとパスを設定し、ロードを次のフレームに延期する）、ダブルクリックまたはボタンによる再コンパイル、およびリフレクションされた各フィールドの型に応じたエディターを描画し、変更を実行中のインスタンスに書き込む。 |
| `void alFijarObjetivo() override` | 設定された対象コンポーネントが `Script` であれば、それをパネルが編集するスクリプトとして取得する。 |
| `Component * getComponent() override` | パネルが編集する `Script` を返す。 |

### [`GUI/ObjetosGUI/Script/SettingsScriptCampos.cpp`](../../FunshiEngineGL/src/GUI/ObjetosGUI/Script/SettingsScriptCampos.cpp)

#### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `bool campoReferencia(std::string & nombre,const char * vacio,const char * ayuda)` | 保存された名前または空のテキストを表示するラベルなしの参照フィールドと、それを削除するメニューを描画する。既存の参照が削除された場合は `true` を返す。 |

### [`GUI/ObjetosGUI/Script/SettingsScriptDetalle.h`](../../FunshiEngineGL/src/GUI/ObjetosGUI/Script/SettingsScriptDetalle.h)

#### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `bool editarReferenciaObjeto(std::string & nombre)` | 階層からドラッグされたオブジェクト（`ENTITY_NODE`）を受け付けるオブジェクト参照のフィールドを描画し、その名前を保存する。参照が変更された場合は `true` を返す。 |
| `bool editarReferenciaComponente(std::string & nombre,const std::string & tipo)` | `tipo` が `InterfaceComponent` または `Canvas` の場合にドラッグ `COMPONENTE_INTERFAZ` を受け付ける、コンポーネント参照のフィールドを描画し、所有者オブジェクトの名前を保存する。変更された場合は `true` を返す。 |
| `bool editarScalar(ReflejoScripts::ValorCampo & valor,const ReflejoScripts::DefCampo * def=nullptr)` | リフレクションされた値のウィジェットを、その型（整数、浮動小数点、倍精度浮動小数点（`def` が範囲を持てばスライダー）、真偽値、テキスト、3 次元ベクトル、オブジェクト参照）に応じてラベルなしで描画する。`valor` を変更した場合は `true` を返す。 |
| `bool etiquetaElemento(int indice)` | ラベルの列にリスト要素のインデックスとそれを削除するボタンを描画し、カーソルを値の列に置く。削除が押された場合は `true` を返す。 |

### [`GUI/ObjetosGUI/Script/SettingsScriptGUI.cpp`](../../FunshiEngineGL/src/GUI/ObjetosGUI/Script/SettingsScriptGUI.cpp)

#### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `bool esFuenteScript(const std::string & ruta)` | パスの拡張子が `.cpp`、`.java`、`.rs` または `.kt` の場合は `true` を返す。 |
| `template<typename T,typename Editar> bool editarLista(const std::string & nombre,std::vector<T> & lista,const T & nuevo,Editar editar)` | シリアライズされたフィールドのリストを、件数付きのセクションとして、要素ごとに `editar` で編集し削除ボタンを持つ行と、末尾に `nuevo` を追加するボタンとともに描画する。リストが変更された場合は `true` を返す。 |
| `bool editarGrupo(const std::vector<ReflejoScripts::DefCampo> & subcampos,std::vector<ReflejoScripts::ValorCampo> & valores)` | グループのサブフィールドごとに、その名前と `editarScalar` で編集した値を持つ行を描画する。いずれかの値が変更された場合は `true` を返す。 |

### [`GUI/ObjetosGUI/SelectorArchivoProyecto.h`](../../FunshiEngineGL/src/GUI/ObjetosGUI/SelectorArchivoProyecto.h)

#### `class SelectorArchivoProyecto`

フィルタを通過したプロジェクトのファイル（最大 `kMaximo`）をアイコン、相対パス、検索ボックスとともに一覧表示し、選択されたパスを返すポップアップ。インスペクタのパネルの asset フィールドから使用される。

| 関数 | 説明 |
|---|---|
| `void abrir(const EntornoPanel & entorno,const Filtro & filtro)` | プロジェクトフォルダを再帰的に走査してフィルタを通過するファイルを最大 `kMaximo` 個集め、相対パスでソートし、現在のフィールドの下にポップアップの位置と幅を計算して開く。 |
| `bool dibujar(const EntornoPanel & entorno,const std::string & actual,const Textos & textos,std::string & elegida)` | ポップアップが開いていれば、検索ボックス、任意の「なし」の行、アイコン付きでフィルターされたエントリを描画し、現在のものを強調表示する。行が選択されたフレームで `true` を返し、`elegida` に絶対パスまたは空文字列を格納する。 |
| `static std::string extension(const std::string & ruta)` | パスの拡張子を、ドットを含む小文字で返す。 |

#### `struct SelectorArchivoProyecto::Textos`

セレクタのポップアップのテキスト。検索ボックスのヒント、ファイルがないときのメッセージ、パスを削除するための「なし」行の任意のラベルを持つ。

#### `struct SelectorArchivoProyecto::Entrada`

セレクタが一覧表示するファイル。絶対パスとプロジェクトフォルダからの相対パスを持つ。

#### `struct CampoArchivo`

インスペクタのファイル行の設定。ラベル、ファイルがないときに表示するテキスト、リストにファイルを削除する行を用意するかどうかを持つ。

#### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `bool campoArchivo(const EntornoPanel * entorno,const CampoArchivo & campo,const std::string & actual,const SelectorArchivoProyecto::Filtro & filtro,std::string & nueva)` | アイコンと名前を持つファイル行を描画する。エクスプローラーからドロップされたファイル（`ARCHIVO_PATH`）を受け付け、選択ボタンで共有セレクタを開く。フィルタを通過しないパスは無視する。`nueva` に得られたパスが `actual` と異なる場合は `true` を返す。 |

### [`GUI/ObjetosGUI/SelectorArchivoProyecto.cpp`](../../FunshiEngineGL/src/GUI/ObjetosGUI/SelectorArchivoProyecto.cpp)

#### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `std::string minusculas(std::string texto)` | 小文字に変換したテキストのコピーを返す。 |

### [`GUI/ObjetosGUI/SettingsComponent.h`](../../FunshiEngineGL/src/GUI/ObjetosGUI/SettingsComponent.h)

#### `struct EntornoPanel`

インスペクタが各パネルの描画前に渡すデータ。`EditorController`、検査対象の `GameObject`、アイコンマネージャ、プロジェクトの `FileManager` を持つ。

#### `class SettingsComponent`

コンポーネントを編集するインスペクタのパネルの抽象基底クラス。型名、対象のコンポーネント、エディタ、パネルの環境を保持する。各派生クラスはフィールドを描画する `showDataComponent` と、編集対象のコンポーネントを返す `getComponent` を実装する。

| 関数 | 説明 |
|---|---|
| `SettingsComponent() = default` | デフォルトコンストラクタ。 |
| `explicit SettingsComponent(const std::string & tipo)` | 編集するコンポーネントの型名を保存してパネルを構築する。 |
| `virtual ~SettingsComponent() = default` | デフォルトの仮想デストラクター。 |
| `virtual void showDataComponent() = 0` | ImGui でコンポーネントのフィールドを描画する純粋仮想メソッド。 |
| `virtual Component * getComponent() = 0` | パネルが編集するコンポーネントを返す純粋仮想メソッド。 |
| `virtual bool retieneFoco() const` | パネルが展開されている間、シーンでのクリックに対してオブジェクトが選択を保持するかどうかを示す。基本実装は `false` を返す。 |
| `virtual void alFijarObjetivo()` | 対象コンポーネントを設定する際に呼び出される仮想フック。基底実装は何もしない。 |
| `const std::string & getTipoComponente() const` | パネルが編集するコンポーネント型の名前を返す。 |
| `void fijarObjetivo(Component * componente)` | パネルが編集する具体的なコンポーネントを設定し、`alFijarObjetivo` を呼び出す。 |
| `Component * componenteDelPanel()` | 設定されたターゲットコンポーネントを返す。ない場合は `getComponent` が返すものを返す。 |
| `void setMostrarVisualesDepuracion(bool mostrar)` | パネルのデバッグ補助表示を有効または無効にする。 |
| `void fijarEditor(EditorController * editor)` | パネルの `EditorController` を、その環境にも割り当てる。 |
| `void fijarContexto(const EntornoPanel & contexto)` | パネルの環境をコピーし、そこからエディターを取得する。 |
| `void setEditorEventBus(EditorEventBus * bus)` | エディターの内部イベントバス（非所有ポインタ）を割り当てる。 |
| `virtual bool tieneActivoEnCabecera()` | インスペクターがボックスのヘッダーにチェックボックスとして表示するアクティブフラグをコンポーネントが持つかどうかを示す。基本実装は `false` を返す。 |
| `virtual bool activoEnCabecera()` | ヘッダーのアクティブフラグの値を返す。基底実装は `true` を返す。 |
| `virtual void fijarActivoEnCabecera(bool)` | ヘッダーのアクティブフラグを変更する。基底実装は何もしない。 |

### [`GUI/ObjetosGUI/SettingsObjectInterface.h`](../../FunshiEngineGL/src/GUI/ObjetosGUI/SettingsObjectInterface.h)

#### `class SettingsObjectInterface`

`GeneralUserInterface` から派生したエディタのインスペクタウィンドウ。選択されたオブジェクトの名前、id、タグと、コンポーネントごとの `SettingsComponent` パネル（`CatalogoComponentes` に従って作成される）を表示し、コンポーネントごとのメニュー、ドラッグ、コンポーネントの追加と削除、ファイルのドロップ、複数の選択オブジェクトへの複製編集を提供する。シーンのイベントと整合を取る。

| 関数 | 説明 |
|---|---|
| `std::vector<GameObject * > otrosSeleccionados() const` | エディターで選択されている、検査対象とルートを除いた他のオブジェクトを返す。検査対象がルートであるか選択に含まれていない場合は空を返す。 |
| `void dibujarCabeceraMultiple(std::size_t cantidad)` | 複数選択用のインスペクターのヘッダーを描画する。オブジェクトのアイコン、選択されたオブジェクトの数、ヘルプテキストである。 |
| `void cerrarEdicionMultiple()` | 複製編集を終了する。他のオブジェクトに対する複製コマンドを取得し（それらを変更済みとしてマークし、剛体を更新する）、編集中にメインパネルが積んだコマンドと合わせて、1 つの元に戻すステップにまとめる。 |
| `void agregarEnSeleccion(const DescriptorComponente & descriptor,const std::vector<GameObject * > & objetos)` | コマンドマネージャで実行される `AgregarComponenteComando` の `ComandoAgrupado` によって、記述子のコンポーネントを、それを受け付ける各オブジェクトに追加する。 |
| `void quitarEnSeleccion(const std::string & clave,const std::vector<GameObject * > & objetos)` | `QuitarComponenteComando` の `ComandoAgrupado` によって、キーで識別されるコンポーネントがその型の最初のものと一致する場合に、各オブジェクトからそれを取り除く。 |
| `void desvincular()` | すべてのコンポーネントパネルを解放し、インスペクターをオブジェクトも同期済みタグもない状態にする。 |
| `void reconciliarComponentes()` | コンポーネントの追加または削除があった場合、調整カウンターを増やし、孤立したパネルを削除して足りないパネルを作成し、有効なパネルは維持する。 |
| `void purgarSettingsHuerfanos()` | コンポーネントがオブジェクトの生存リストにないか、型が期待したものと一致しないパネルを削除する。オブジェクトにコンポーネントがない場合はすべて削除する。 |
| `void crearSettingsFaltantes()` | `CatalogoComponentes` のディスクリプタを順に走査し、オブジェクトのコンポーネントのうちまだパネルを持たないもの（ルートでは `soloRaiz` のもののみ）ごとにパネルを作成し、そのターゲットとエディターのバスを設定する。作成したパネルのカウンターを更新する。 |
| `bool tieneSettingsPara(Component * componente)` | 既存のいずれかのパネルがそのコンポーネントを編集している場合は `true` を返す。 |
| `SettingsObjectInterface(GameObject * object,bool stateGUI)` | 指定された表示状態でウィンドウ `Settings` を構築し、パネルのリストを作成し、オブジェクトがコンポーネントを持つ場合はそのパネルを読み込む。 |
| `~SettingsObjectInterface()` | シーンのイベントバスの購読をキャンセルし、パネルとそれを含むリストを解放する。 |
| `void setEditor(EditorController * editor)` | `EditorController` を割り当て、すでにインスペクト中のオブジェクトがある場合は不足しているパネルを作成する。 |
| `DimensionProyecto dimensionProyecto() const` | 注入されたプロバイダーに問い合わせて、プロジェクトの現在の次元（2D または 3D）を返す。プロバイダーがない場合は保存された値（3D）を返す。 |
| `void setDimensionProvider(std::function<DimensionProyecto ()> provider)` | 提供するコンポーネントをフィルタリングするために使う、プロジェクトの次元を通知する関数を割り当てる。 |
| `void setMostrarVisualesDepuracion(bool mostrar)` | デバッグ補助表示を有効または無効にする。 |
| `void setAudioEngine(AudioEngine * motor)` | オーディオパネルがプレビューに使うオーディオエンジンを割り当てる（`nullptr` も可）。 |
| `void setEventBus(EventBus * bus)` | シーンのイベントバスを変更する。以前の購読をキャンセルして新しいバスを購読し、インスペクト中のオブジェクトの削除やシーンのクリア時にリンクを解除し、描画処理の外で起きたコンポーネント構造の変更に対してパネルを整合させる。 |
| `void setEditorEventBus(EditorEventBus * bus)` | パネルに渡すエディターの内部イベントバスを割り当てる。 |
| `void setResolutorIconos(IResolutorIconos * resolutor)` | コンポーネントのアイコンリゾルバーを割り当てる。`nullptr` の場合、コンポーネントはアイコンなしで一覧表示される。 |
| `void setIconosGUI(IconosGUI * iconos)` | ファイルとオブジェクトのアイコンマネージャーを割り当てる。 |
| `void setArchivos(const FileManager * archivos)` | パネルから assets を選ぶために使う、プロジェクトの `FileManager` を割り当てる。 |
| `void setPreviewMaterial(IPreviewMaterial * preview)` | マテリアルパネルが表示するマテリアルプレビューを割り当てる（`nullptr` も可）。 |
| `void loadComponents()` | 孤立したパネルを削除し、検査中のオブジェクトに足りないパネルを作成する。これは調整としてはカウントしない。 |
| `size_t reconstruccionesSettings() const` | コンポーネントの追加または削除によって発生した調整の回数を返す。 |
| `size_t settingsCreados() const` | 作成されたコンポーネントパネルの累計数を返す。 |
| `SettingsComponent * settingsEnIndice(size_t indice)` | 指定位置のパネルを返す。範囲外の場合は `nullptr` を返す。 |
| `void setTargetObject(GameObject * newObject)` | ウィンドウを再作成せずにインスペクト対象のオブジェクトを変更する。パネルを解放して新しいオブジェクトのパネルをロードする。`nullptr` の場合はリンクを解除する。同じオブジェクトの場合は何もしない。 |
| `virtual GameObject * getObjectInInspector()` | インスペクト中のオブジェクトを返す。ない場合は `nullptr` を返す。 |
| `void initGUI() override` | インスペクターのスタイルを適用し、タイトルとフラグを指定して ImGui ウィンドウを開き、オブジェクトのポインターを ID としてプッシュする。 |
| `void contentGUI() override` | インスペクターの内容を描画する。名前、id、タグを持つヘッダー（または複数選択用のヘッダー）、コンポーネントごとにアイコン、有効チェックボックス、メニュー（名前の変更、コピー、貼り付け、移動、削除）とそのパネルを持つボックス、コンポーネントとファイルのドラッグ、カタログで絞り込んだコンポーネント追加メニューである。最後に遅延操作と複製編集を適用する。 |
| `void endGUI() override` | オブジェクトの ID を取り除き、ImGui のウィンドウを閉じ、スタイルを復元する。 |
| `void printGUI() override` | ウィンドウが表示中であれば `initGUI`、`contentGUI`、`endGUI` を実行する。 |

### [`GUI/ObjetosGUI/Skybox/SelectorArchivoCubemap.h`](../../FunshiEngineGL/src/GUI/ObjetosGUI/Skybox/SelectorArchivoCubemap.h)

#### `struct SelectorArchivoCubemap::Dimensiones`

キューブマップの 1 面のピクセル単位の幅と高さ。値が 0 の場合は計測できなかったことを示す。

#### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `inline bool esImagenCubemap(const std::string & ruta)` | パスがキューブマップの面として許容される画像の拡張子（png、jpg、jpeg、tga、bmp、psd、hdr）を持つ場合は `true` を返す。 |
| `inline int carasSinAsignar(const std::string rutas[kCaras])` | 6 つの面のパスのうち空のものの数を返す。 |
| `inline int caraConDimensionDistinta(const Dimensiones d[kCaras])` | 計測された面のうち、+X の面とサイズが異なる最初の面のインデックスを返す。すべて一致する場合、または +X を計測できなかった場合は -1 を返す。 |

### [`GUI/ObjetosGUI/Skybox/SettingsSkybox.h`](../../FunshiEngineGL/src/GUI/ObjetosGUI/Skybox/SettingsSkybox.h)

#### `class SettingsSkybox`

`Skybox` 用のインスペクタのパネル。表示とキューブマップの 6 面を扱い、未割り当ての面やサイズの異なる面についての警告と、シーンのプロパティへ移動するボタンを持つ。

| 関数 | 説明 |
|---|---|
| `void sondearDimensiones(const std::string rutas[SelectorArchivoCubemap::kCaras])` | 前回の測定以降にパスが変わった面のみを `StbImageLoader` で測定し、空の面や読めない面は 0 のままにする。 |
| `explicit SettingsSkybox(GameObject * gameObject,EditorController * editor=nullptr)` | 任意のエディタを伴って指定されたオブジェクト用のパネルを構築し、編集対象の型として `Skybox` を登録する。 |
| `void showDataComponent() override` | 表示状態と面ごとの画像フィールド（+X から -Z）を描画し、不足している面の数や +X と寸法が異なる面を警告し、シーンのルートを選択するボタンを提供する。 |
| `Component * getComponent() override` | パネルが編集する `Skybox` コンポーネントを返す。インスペクターが設定したもの、なければオブジェクトのその型の最初のものである。 |

### [`GUI/ObjetosGUI/Skybox/SettingsSkybox.cpp`](../../FunshiEngineGL/src/GUI/ObjetosGUI/Skybox/SettingsSkybox.cpp)

#### `struct SettingsSkybox::showDataComponent::Cara`

キューブマップの各面にそのテキストと `Skybox` の getter および setter へのポインタを関連付ける、`SettingsSkybox::showDataComponent` のローカル構造体。

### [`GUI/ObjetosGUI/Sombras/SettingsSombras.h`](../../FunshiEngineGL/src/GUI/ObjetosGUI/Sombras/SettingsSombras.h)

#### `class SettingsSombras`

`Sombras` 用のインスペクタのパネル。シャドウの投影、マップの解像度、バイアス、強さ、半径（ディレクショナルライト）または距離（スポットライトとポイントライト）を持つ。

| 関数 | 説明 |
|---|---|
| `explicit SettingsSombras(GameObject * gameObject)` | 指定されたオブジェクト用のパネルを構築し、編集対象のコンポーネントの型として `Sombras` を登録する。 |
| `void showDataComponent() override` | シャドウ投影のチェックボックス、解像度（256〜4096）、バイアス、強さを描画し、オブジェクトの `Light` の種類に応じて、方向ライトの場合は領域の半径を、それ以外は距離を描画する。 |
| `Component * getComponent() override` | パネルが編集する `Sombras` コンポーネントを返す。インスペクターが設定したもの、なければオブジェクトのその型の最初のものである。 |

### [`GUI/ObjetosGUI/Sprite/SettingsSpriteRenderer.h`](../../FunshiEngineGL/src/GUI/ObjetosGUI/Sprite/SettingsSpriteRenderer.h)

#### `class SettingsSpriteRenderer`

`SpriteRenderer` 用のインスペクタのパネル。ドラッグまたはセレクタで割り当てられるテクスチャ、Sprites タブへのアクセス、ピクセルフィルタ、ワールド単位のサイズ、RGBA の色合い、UV 領域を持つ。

| 関数 | 説明 |
|---|---|
| `void asignarTextura(const std::string & ruta)` | 元に戻せるコマンドとしてテクスチャをスプライトに割り当てる。現在のものと同じ場合、または画像の寸法を読み取れない場合は無視する。空のパスはテクスチャを削除する。 |
| `explicit SettingsSpriteRenderer(GameObject * objeto)` | 指定されたオブジェクト用のパネルを構築し、編集対象のコンポーネントの型として `SpriteRenderer` を登録する。 |
| `void showDataComponent() override` | テクスチャのフィールド（ドロップと画像セレクター付き）、`AbrirEnEditorSprites` を発行するボタン、ニアレストフィルタのチェックボックス（オブジェクトを変更済みとしてマークする）、サイズ、ティント、およびヘルプ付きの UV 領域を描画する。 |
| `Component * getComponent() override` | パネルが編集する `SpriteRenderer` コンポーネントを返す。インスペクターが設定したもの、なければオブジェクトのその型の最初のものである。 |

### [`GUI/ObjetosGUI/Terreno/SettingsTerreno.h`](../../FunshiEngineGL/src/GUI/ObjetosGUI/Terreno/SettingsTerreno.h)

#### `class SettingsTerreno`

`Terreno` 用のインスペクタのパネル。データファイル `.ftern`、解像度の変更、手続き的生成または平面、寸法、詳細距離、ブレンドのコントラスト、ペイントレイヤー、シーン内での編集ブラシを持つ。

| 関数 | 説明 |
|---|---|
| `SettingsTerreno(GameObject * objeto,EditorController * editor)` | エディタ（コマンド、ブラシ、衝突の再構築に使用）を伴って指定されたオブジェクト用のパネルを構築し、編集対象の型として `Terreno` を登録する。 |
| `Component * getComponent() override` | パネルが編集する `Terreno` コンポーネントを返す。インスペクターが設定したもの、なければオブジェクトのその型の最初のものである。 |
| `void showDataComponent() override` | データと生成のセクションを描画し、地形がデータを持つ場合はブラシ、寸法、レイヤーも描画する。最後に直前のメッセージをノートまたはエラーとして表示する。 |
| `void dibujarDatos(Terreno & terreno)` | `.ftern` ファイルのフィールド（選択すると読み込む）、頂点のセレクターとその数、最後のエラー、および未保存の変更がある場合は保存と再読み込みのボタンを描画する。 |
| `void dibujarVertices(Terreno & terreno)` | 1 辺あたりの頂点数を変更するコンボを、詳細の損失やメモリに関する警告とともに描画する。適用すると地形をリサンプリングし、以前のデータと新しいデータで `ResolucionTerrenoComando` を実行する。 |
| `void dibujarGenerar(Terreno & terreno)` | 生成のセクション（種類、解像度、サイズ、抽選付きのシード、平面の高さ）を描画し、生成または平面作成が押されると、出力先のパスにデータを作成して結果またはエラーを報告する。 |
| `void dibujarMedidas(Terreno & terreno)` | 地形のサイズ（コントロールを離すと適用される）と、詳細距離およびブレンドのコントラストのフィールドを描画する。 |
| `void dibujarCapas(Terreno & terreno)` | レイヤーごとに、名前、色、テクスチャ、サイズ、法線マップとその強度、繰り返し防止、削除を持つセクションを描画し、さらにレイヤー追加ボタンを描画する。追加や削除は `CapasTerrenoComando` として記録され、ブラシのレイヤーを調整する。 |
| `void dibujarPinceles(Terreno & terreno)` | `HerramientaTerreno` でパネルを開いているとマークし、ブラシのグリッド（なし、上げる、下げる、固定、平滑化、ペイント、穴、埋める）を、半径、強さ、硬さ、高さ、およびモードに応じたペイント用レイヤーのリストとともに描画する。 |
| `std::string rutaDestino(const Terreno & terreno) const` | 地形の現在のデータパスを返す。ない場合は `<raíz de assets>/Terrenos/<objeto>.ftern` を返し、すでに存在する場合は数値の接尾辞を付ける。assets のルートがない場合は空文字列を返す。 |
| `void datosReemplazados()` | コリジョンが地形の新しいデータを使うように、`refreshRigidBody` でオブジェクトの剛体を再構築する。 |

### [`GUI/ObjetosGUI/Terreno/SettingsTerreno.cpp`](../../FunshiEngineGL/src/GUI/ObjetosGUI/Terreno/SettingsTerreno.cpp)

#### `struct (無名)::OpcionPreset`

地形の種類のコンボの選択肢。`FunshiEngineAssets` 内の生成プリセットの識別子と、表示される翻訳可能なテキストを持つ。

#### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `void textoRol(TemaEditor::RolColor rol,const char * texto)` | 指定されたロール（エラーまたは警告）の色で、テキストを選択可能な複数行フィールドとして表示する。 |
| `bool comboResolucion(const char * etiqueta,int & indice)` | 利用可能な地形解像度（1 辺あたり 33〜4097 頂点）のコンボを描画する。選択されたインデックスが変わった場合は `true` を返す。 |
| `bool esFtern(const std::string & ruta)` | パスの拡張子が厳密に `.ftern` である場合は `true` を返す。 |
| `bool esImagen(const std::string & ruta)` | `TiposArchivo::clasificar` が `ruta` を画像として認識するかを示す。 |
| `std::string nombreArchivo(const char * nombreObjeto)` | オブジェクトの名前（空の場合は `Terreno`）からファイル名を作り、ファイルシステムが受け付けない文字を `_` に置き換えて返す。 |

### [`GUI/ObjetosGUI/Terreno/SettingsTerrenoPinceles.cpp`](../../FunshiEngineGL/src/GUI/ObjetosGUI/Terreno/SettingsTerrenoPinceles.cpp)

#### `struct (無名)::BotonPincel`

地形のブラシグリッドのボタン。テキスト、ブラシを選択するか解除するか、関連付けられたブラシモードを持つ。

#### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `bool filaDeslizador(const char * texto,float * valor,float minimo,float maximo,ImGuiSliderFlags banderas=0)` | 値の幅いっぱいの浮動小数点スライダーを持つ行を描画する。変更された場合は `true` を返す。 |

### [`GUI/ObjetosGUI/Tilemap/SettingsTilemap.h`](../../FunshiEngineGL/src/GUI/ObjetosGUI/Tilemap/SettingsTilemap.h)

#### `class SettingsTilemap`

`Tilemap` 用のインスペクタのパネル。タイルセットを割り当て（JSON から、または画像から生成して）、レイヤーを管理し、パレットからツールとタイルを選択し、タイルごとの衝突を編集する。ペイントは `HerramientaTilemap` によってシーン上のクリックで行われるため、オブジェクトのフォーカスを保持する。

| 関数 | 説明 |
|---|---|
| `SettingsTilemap(GameObject * objeto,EditorController * editor)` | エディタ（`HerramientaTilemap` を提供する）を伴って指定されたオブジェクト用のパネルを構築し、編集対象の型として `Tilemap` を登録する。 |
| `Component * getComponent() override` | パネルが編集する `Tilemap` コンポーネントを返す。インスペクターが設定したもの、なければオブジェクトのその型の最初のものである。 |
| `void showDataComponent() override` | tileset と待機中の画像を描画する。有効な tileset がない場合はノートまたはエラーを表示する。有効な tileset がある場合は、ツールにパネルが開いていることをマークし、レイヤー、ペイント、パレット、タイルごとのコリジョンのセクションを描画する。 |
| `bool retieneFoco() const override` | `true` を返す。パネルが展開されている間、シーンでのクリックに対してオブジェクトは選択を保持する。 |
| `void dibujarTileset(Tilemap * tilemap)` | タイルセットのフィールドを描画する。画像はタイルセットを生成するために待機状態になり（タイルサイズを調整する）、`.json` は割り当て前に検証される。有効なタイルセットの寸法と、それを再読み込みしてアトラスを解放するボタンを表示する。 |
| `void dibujarImagenPendiente(Tilemap * tilemap)` | 待機中の画像があれば、タイルの幅と高さを尋ね、確定すると画像の隣にタイルセットの JSON を書き出して割り当てる。最後の操作のエラーがあれば表示する。 |
| `void dibujarCapas(Tilemap * tilemap,HerramientaTilemap * herramienta)` | 可視性、コリジョン、上へ・下へ・削除のボタンを持つカードとしてレイヤーを描画し、指定したサイズのレイヤーを追加するコントロールと、アクティブなレイヤーのプロパティ（名前とギズモ付きの変換）を描画して、レイヤーをツールと同期する。 |
| `void dibujarHerramienta(Tilemap * tilemap,HerramientaTilemap & herramienta)` | モードのセレクター（ブラシ、消しゴム、塗りつぶし、矩形）と、一時停止・再開ボタン付きのブラシの状態を描画し、レイヤーのギズモが有効であれば無効にする。 |
| `void dibujarPaleta(Tilemap * tilemap,HerramientaTilemap * herramienta)` | アトラスのタイルパレットを画像ボタンとして（アトラスがない場合は番号付きで）描画し、コリジョンを持つものにマークを付ける。1 つを選ぶとそれをツールに設定し、ペイントを再開して、消しゴムをブラシに切り替える。 |
| `void dibujarEditorColisionTile(Tilemap * tilemap,HerramientaTilemap * herramienta)` | 選択したタイルのコリジョンを編集する。種類（コリジョンなし、ボックス、矩形、ポリゴン）、4 分の 1 単位のグリッドへのスナップ、矩形や頂点を動かすためのインタラクティブな拡大ビューである。変更するとタイルセットに保存し、剛体を再構築する。 |
| `void asegurarAtlas(Tilemap * tilemap)` | パスが変わった場合、stb_image でタイルセットの画像をバックエンドのテクスチャとして読み込み、以前のものを解放する。 |
| `void liberarAtlas()` | アクティブなバックエンドでアトラスのテクスチャを破棄し、そのパスを破棄する。 |
| `~SettingsTilemap()` | パレットのアトラスのテクスチャを解放する。 |

### [`GUI/ObjetosGUI/Tilemap/SettingsTilemap.cpp`](../../FunshiEngineGL/src/GUI/ObjetosGUI/Tilemap/SettingsTilemap.cpp)

#### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `void textoError(const char * texto)` | テーマのエラー色で、テキストを選択可能な複数行フィールドとして表示する。 |
| `bool esTilesetOImagen(const std::string & ruta)` | パスが `.json` または画像として分類されるファイルである場合は `true` を返す。 |

### [`GUI/ObjetosGUI/Tilemap/SettingsTilemapColision.cpp`](../../FunshiEngineGL/src/GUI/ObjetosGUI/Tilemap/SettingsTilemapColision.cpp)

#### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `float ajustarSnap(float v,bool snap)` | 値を `[0, 1]` に制限し、`snap` が有効であれば最も近い 4 分の 1 に丸める。 |
| `std::vector<PuntoColisionTile> poligonoPorDefecto()` | デフォルトの衝突多角形を返す。頂点 `(0,0)`、`(1,0)`、`(1,1)`、`(0,1)` を持つ単位正方形である。 |

### [`GUI/ObjetosGUI/Transform/RotacionEuler.h`](../../FunshiEngineGL/src/GUI/ObjetosGUI/Transform/RotacionEuler.h)

#### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `glm::vec3 aEuler(float anguloGrados,const glm::vec3 & eje)` | 角度・軸による回転（度単位）を `glm::eulerAngles` の規約に従った度単位のオイラー角に変換する。軸または角度が 0 の場合は `(0, 0, 0)` を返す。 |
| `void desdeEuler(const glm::vec3 & eulerGrados,float & anguloGrados,glm::vec3 & eje)` | 度単位のオイラー角を、角度（度、0〜180）と正規化された軸に変換する。回転がない場合は角度 0、軸 Z とする。 |

### [`GUI/ObjetosGUI/Transform/RotacionEuler.cpp`](../../FunshiEngineGL/src/GUI/ObjetosGUI/Transform/RotacionEuler.cpp)

#### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `float limpiar(float v)` | 絶対値が `1e-4` 未満の場合は 0 を、それ以外の場合は値をそのまま返す。 |

### [`GUI/ObjetosGUI/Transform/SettingsTransform.h`](../../FunshiEngineGL/src/GUI/ObjetosGUI/Transform/SettingsTransform.h)

#### `class SettingsTransform`

`Transform` 用のインスペクタのパネル。位置、回転（3D ではオイラー角、2D では Z のみ）、スケール、子の固定、アクティブなギズモを持つ。オブジェクト自身の transform の編集はドラッグごとに `TransformComando` として記録され、物理と同期される。

| 関数 | 説明 |
|---|---|
| `~SettingsTransform() = default` | デフォルトのデストラクター。進行中の編集があれば解放する。 |
| `bool editaElObjeto() const` | エディターがあり、編集された transform がオブジェクト自身のもの（コライダーやオフセットのものではない）で、id が 0 より大きい場合は `true` を返す。 |
| `void empezarEdicion()` | オブジェクトの transform を編集していて進行中の編集がなければ、現在の状態を以前の状態として取得する `TransformComando` を作成する。 |
| `void terminarEdicion()` | transform の現在の状態で進行中の編集を完成させ、コマンドマネージャーで実行する。 |
| `explicit SettingsTransform(Transform * componentTransform,GameObject * ownerObject=nullptr)` | 指定された `Transform` とその任意の所有者オブジェクト用のパネルを構築し、編集対象の型として `Transform` を登録する。 |
| `void setDimension(DimensionProyecto dimension)` | プロジェクトの次元を設定する。2D では回転を Z 軸に制限する。 |
| `void showDataComponent() override` | 位置、回転、スケールを描画する。各変更では、子が固定されている場合はそのグローバルポーズを保持し、`RigidBody` を同期し、元に戻せる編集を開始または終了する。回転は外部から変更されない限り再計算せずにオイラー角で表示し、子の固定とアクティブなギズモのチェックボックスも表示する。 フィールドはローカルのコピーを編集し、`Transform` はセッターでのみ書き込まれる。位置とスケールはフィールドが変わった時点で、元に戻せる編集を開く前に適用され、回転は編集の適用時に適用される。 |
| `void alFijarObjetivo() override` | 設定された対象コンポーネントが `Transform` であれば、それをパネルが編集する transform として取得する。 |
| `Component * getComponent() override` | パネルが編集する `Transform` を返す。 |

## GUI/SceneGUI

シーンに結び付いたエディターのインターフェース。ツールバー、シミュレーションコントロール、ステータスバーを含む上部メニューバー（`SceneMenuBarInterface`）、再利用可能なオブジェクトツリー（`SceneObjectTree`）を持つ階層ウィンドウ（`SceneSelectedInterface`）、およびユーザーインターフェース要素を作成するサブメニューを含む。ImGui なしで使える、ツリーの選択、アイコン、ネストに関する純粋なルールも含む。

### [`GUI/SceneGUI/FilasJerarquia.h`](../../FunshiEngineGL/src/GUI/SceneGUI/FilasJerarquia.h)

#### `struct FilaJerarquia`

描く前に決めた階層の行。オブジェクト、同じリスト内の親の行（親がルートなら -1）、深さ、子を持つか、開いているか、フィルターで強制的に開いているか、名前変更中の行か。

#### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `void aplanarFilasJerarquia(ArbolEnlazado<GameObject * > * arbol,const std::set<int> & abiertos,const std::unordered_set<const GameObject * > * visibles,const std::unordered_set<const GameObject * > & conHijos,const GameObject * renombrando,std::vector<FilaJerarquia> & filas)` | 階層に表示する行を前順で平坦化する。ルートの子と、開いた行（id が `abiertos` にあるか、フィルターで強制的に開く）の下にその子を並べる。`visibles`（フィルター入力時）があればそのオブジェクトだけを含め、`nullptr` ならすべて表示する。`renombrando` の行はフィルターが表示しなくても子なしで含める。オブジェクトのないノードは含めず、その子も含めない。 |

### [`GUI/SceneGUI/FilasJerarquia.cpp`](../../FunshiEngineGL/src/GUI/SceneGUI/FilasJerarquia.cpp)

#### `struct (無名)::Aplanador`

`aplanarFilasJerarquia` の走査。開いたノード、フィルター、子を持つオブジェクト、名前変更中のオブジェクト、埋めていく行のリストを保持する。

| 関数 | 説明 |
|---|---|
| `void visitar(TNodo<GameObject * > * nodo,int padre,int profundidad)` | ノードの行を親と深さとともに追加し、開いたままならその子を走査する。名前変更中のオブジェクトとフィルターで隠れるオブジェクトで止まる。 |

### [`GUI/SceneGUI/IconoObjeto.h`](../../FunshiEngineGL/src/GUI/SceneGUI/IconoObjeto.h)

#### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `inline const char * const * tiposRepresentativos(int * cantidad)` | オブジェクトにアイコンを与えるコンポーネント型名の静的リストを、最も代表的なものから順（カメラ、ライト、モデル、スプライト、地形など）に返し、`cantidad` が null でなければその数を書き込む。 |
| `template<typename Tiene> std::string tipoParaIcono(Tiene && tiene)` | `tiene(tipo)` が真になる `tiposRepresentativos` の最初の型を返す。オブジェクトがどれも持たない場合は空文字列を返す。 |

### [`GUI/SceneGUI/JerarquiaArbol.h`](../../FunshiEngineGL/src/GUI/SceneGUI/JerarquiaArbol.h)

#### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `inline bool esCandidatoADesanidar(const Entity * objeto,const Entity * raiz)` | オブジェクトがルート以外の親を持つ場合、すなわちルートに移動すると階層のレベルが変わる場合は `true` を返す。 |

### [`GUI/SceneGUI/MenuCrearInterfaz.h`](../../FunshiEngineGL/src/GUI/SceneGUI/MenuCrearInterfaz.h)

#### `enum MenuCrearInterfaz::ElementoUI`

サブメニューが作成するインターフェース要素：`Canvas`、`Panel`、`Imagen`、`Texto` または `Boton`。

#### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `void dibujar(EditorController * editor,SceneRegistry * escena,GameObject * padreExplicito=nullptr,bool usarPadreExplicito=false)` | 開いているポップアップ内にインターフェースのサブメニューを描画し、選択された要素を、`usarPadreExplicito` が真であれば `padreExplicito` の下に、ただちに作成する。 |
| `bool dibujarDiferido(ElementoUI & outElemento)` | シーンを変更せずにインターフェースのサブメニューを描画する。ユーザーが選択肢を選んだ場合は `true` を返し、選ばれた要素を `outElemento` に書き込む。 |
| `GameObject * crear(EditorController * editor,SceneRegistry * escena,ElementoUI elemento,GameObject * padreExplicito=nullptr,bool usarPadreExplicito=false)` | 選択されたオブジェクト（または明示的な親）がすでに `Canvas` 内にあれば、その中に要素を作成する。そうでなければ、それを含む `Canvas` も作成する。ボタンには子のテキストが付く。作成全体は 1 ステップで元に戻せる。オブジェクトを選択状態にしてそれを返し、失敗した場合は `nullptr` を返す。 |

### [`GUI/SceneGUI/MenuCrearInterfaz.cpp`](../../FunshiEngineGL/src/GUI/SceneGUI/MenuCrearInterfaz.cpp)

#### `struct MenuCrearInterfaz::dibujarDiferido::Opcion`

インターフェースサブメニューのローカルエントリ。ローカライズされたテキストと、作成する `ElementoUI` を持つ。

#### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `std::unique_ptr<GameObject> nuevoObjeto(SceneRegistry * escena,const std::string & nombre)` | 名前の重複を避けるためにシーンのルートを参照し、`GameObjectFactory` で指定した名前の単純なオブジェクトを作成する。 |
| `void agregarRect(GameObject & objeto,float ancho,float alto)` | 指定された幅と高さの `RectTransformUI` をオブジェクトに追加する。 |
| `void agregarRectEstirado(GameObject & objeto)` | アンカーが 0 から 1 でサイズ 0 の、親の矩形全体を占める `RectTransformUI` をオブジェクトに追加する。 |
| `void agregarTexto(GameObject & objeto,const std::string & texto)` | 指定されたテキストを持つ `TextoUI` コンポーネントをオブジェクトに追加する。 |
| `std::unique_ptr<GameObject> armar(SceneRegistry * escena,ElementoUI elemento)` | 要求された要素のオブジェクトを、シーンに挿入せずに構築する。`Canvas`、またはデフォルトサイズの `RectTransformUI` と視覚コンポーネントを持つパネル、画像、テキスト、ボタンのいずれかである。 |
| `GameObject * crearConComando(EditorController * editor,SceneRegistry * escena,std::unique_ptr<GameObject> objeto,GameObject * padre)` | `CrearObjetoComando`（元に戻せる）を実行してオブジェクトを `padre` の下に挿入し、シーンに配置済みのオブジェクトを返す。 |

### [`GUI/SceneGUI/SceneMenuBarInterface.h`](../../FunshiEngineGL/src/GUI/SceneGUI/SceneMenuBarInterface.h)

#### `class SceneMenuBarInterface`

`GeneralUserInterface` から派生したエディタの固定帯のインターフェース。メインメニューバー（ファイル、編集、オブジェクト、ウィンドウ、ギズモ、Android、ヘルプ）、ツールバー（ビューポートのモード、ギズモのツールと空間、シミュレーション、ワークスペース）、最新の診断を表示するステータスバーを扱う。アクションはエディタのコールバックとイベントが実行する。エクスポートダイアログも所有する。

| 関数 | 説明 |
|---|---|
| `void dibujarMenus()` | ファイル（シーン、エクスポート、補助ウィンドウ）、編集、オブジェクト、ウィンドウ（mod のパネルを含む）、ギズモ、Android、ヘルプの各メニューを持つメインメニューバー（ゲームモードでは無効）を描画し、その後ヘルプのモーダルを描画する。 |
| `void dibujarHerramientas()` | メニューの下に固定ツールバーを描画する。ビューポートのモード、ギズモのツールと空間（シーン内かつゲーム外のみ）、シミュレーションのボタン、ワークスペースのタブである。その後エクスポートダイアログを描画し、閉じられたら破棄する。 |
| `void dibujarBotonesSimulacion(float alto)` | シミュレーションのボタンを中央揃えで描画する。シミュレーションがない場合はゲームとデバッグ、ある場合は一時停止/再開、リセット、終了と状態のテキストを表示し、対応するシミュレーションのアクションを呼び出す。 |
| `void dibujarEspaciosTrabajo()` | ワークスペース（シーン、アニメーション、スプライト、エフェクト）のセグメント化されたグループを右揃えで描画し、別のものが選ばれると変更コールバックを呼び出す。 |
| `void dibujarBarraEstado()` | 最後の診断のレベルと最初の行、エラーと警告の数、毎秒フレーム数を含む下部のステータスバーを描画する。クリックするとコンソールでログが開く。 |
| `void abrirRegistro()` | コンソールウィンドウのオープンを発行し、その Registro タブを選択してフォーカスを与える。 |
| `void dibujarMenuEditar()` | 元に戻す、やり直す、すべてのオブジェクトの選択、選択の削除を持つ編集メニューを描画し、それらのショートカットを表示して、コールバックに応じて有効にする。 |
| `void dibujarMenuObjeto()` | 単純なオブジェクトとカメラを作成する選択肢を持つオブジェクトメニューを描画する。 |
| `void dibujarMenuAyuda()` | ヘルプメニューを描画し、キーボードショートカットのモーダルまたはエンジン情報のモーダルを開くようマークする。 |
| `void dibujarVentanasAyuda()` | メニューバーの外でヘルプのモーダルを開いて描画する。カテゴリ別にまとめたエディターのショートカット表と、バージョン、著作権、ライセンスを表示するウィンドウである。 |
| `std::string textoAtajo(AccionEditor accion) const` | 現在のショートカットマップでアクションに割り当てられたキーの組み合わせのテキストを返す。マップやショートカットがない場合は空文字列を返す。 |
| `ImTextureID icono(const char * ruta) const` | `GUI-Image` からの相対パスにあるアイコンのテクスチャを返す。アイコンが設定されていない場合は `ImTextureID_Invalid` を返す。 |
| `void publicarVentana(const char * nombre,bool abierta)` | 指定したウィンドウを開閉するための `VentanaEstadoCambio` イベントをエディターのバスに発行する。 |
| `SceneMenuBarInterface(bool stateGUI)` | 指定された表示状態で、メニューバーを持ち、タイトル・折りたたみ・スクロールのない `MenuBar` インターフェースを作成する。 |
| `void setActivador(bool * targetBool)` | シミュレーションボタンが参照する、シミュレーションがアクティブかどうかのインジケーターへのポインタを設定する。 |
| `void setPausa(bool * pausada)` | シミュレーション一時停止のインジケーターへのポインタを設定する。 |
| `void setModoJuego(bool * modoJuego)` | メニューとツールを無効にするゲームモードのインジケーターへのポインタを設定する。 |
| `bool * getActivador()` | シミュレーション有効フラグへのポインターを返す。 |
| `void setAccionSimulacion(std::function<void (AccionSimulacion)> accion)` | シミュレーションのアクションを実行する callback を設定する。 |
| `void setIconosGUI(IconosGUI * iconos)` | インターフェースのアイコンプロバイダーを設定する。 |
| `void setGizmoGlobal(bool * target)` | ギズモのグローバル空間インジケーターへのポインタを設定する。ポインタがない場合、ギズモメニューとそのセレクターは表示されない。 |
| `void setOperacionGizmo(std::function<OperacionGizmo ()> leer,std::function<void (OperacionGizmo)> fijar)` | ギズモのツール（移動、回転、スケール）を読み取り、変更するための関数を設定する。 |
| `void setModoViewport(std::function<ModoViewport ()> leer,std::function<void (ModoViewport)> fijar)` | viewport のモード（選択またはパン）を読み取り、変更するための関数を設定する。 |
| `void setMostrarRegistro(std::function<void ()> mostrar)` | コンソールのログタブを選択する関数を設定する。 |
| `void setAccionesEditor(AccionesEditor acciones)` | 編集メニューとオブジェクトメニューの callback を設定する。 |
| `void setEditorEventBus(EditorEventBus * bus)` | ウィンドウの変更が発行されるエディターのイベントバスを設定する。 |
| `void setPanelEscenas(PanelEscenas * panel)` | ファイルメニューがシーンの作成と開く操作に使うシーンパネルを設定する。 |
| `void setDimensionProyecto(bool dosD)` | 開いているプロジェクトが 2D かどうかを示す。 |
| `void setVentanas(const std::map<std::string,bool> & estados)` | ウィンドウメニューに表示される各ウィンドウの開閉状態をコピーする。 |
| `bool actualizarVentana(const std::string & nombre,bool abierta)` | メニューが既に知っているウィンドウの開閉状態を、マップを作り直さずに変更する。ウィンドウがマップにない場合は `false` を返す。 |
| `void setPanelesMods(const std::vector<std::pair<std::string,std::string>> & paneles)` | mod が提供するパネルのリスト（ウィンドウキーと表示ラベル）をコピーする。 |
| `const std::vector<std::pair<std::string,std::string>> & panelesMods() const noexcept` | メニューが表示する mod パネルのリスト（ウィンドウキーと表示ラベル）を返す。 |
| `void setProyectoActual(const std::string & proyecto)` | アクティブなプロジェクトを設定し、エクスポートダイアログが存在すればそこに伝播する。 |
| `void setEspacioActivo(EspacioTrabajoEditor espacio)` | 選択状態で表示されるワークスペースを設定する。 |
| `void setOnCambiarEspacio(std::function<void (EspacioTrabajoEditor)> cb)` | 別のワークスペースを選択したときに呼び出される callback を設定する。 |
| `void dibujarPanelSimulacion()` | ビューポートの上部に、他のインターフェースよりも上に、シミュレーションのボタンと状態だけを持つ細い帯を描画する。 |
| `const std::string & proyectoActual() const` | アクティブなプロジェクトの名前を返す。 |
| `void abrirDialogoExportacion()` | エクスポートダイアログが存在しない場合はアクティブなプロジェクトで作成し、表示するようマークする。 |
| `void abrirDialogoExportacionAndroid(bool desplegarEnDispositivo)` | Android を選択した状態で（要求された場合は完了時のデプロイ付きで）新しいエクスポートダイアログを作成し、表示するようマークする。 |
| `ExportDialog * dialogoExportacion() const` | 開いているエクスポートダイアログを返す。ない場合は `nullptr` を返す。 |
| `void initGUI() override` | このインスタンスの ImGui 識別子をプッシュする。 |
| `void contentGUI() override` | メニューバー、ツールバー、ステータスバーを描画する。 |
| `void endGUI() override` | `initGUI` でプッシュした ImGui の識別子を取り除く。 |
| `void printGUI() override` | インターフェースが表示中であれば `initGUI`、`contentGUI`、`endGUI` を実行する。 |

#### `enum SceneMenuBarInterface::AccionSimulacion`

ボタンが要求するシミュレーションのアクション：`IniciarDepuracion`、`IniciarJuego`、`Pausa`、`Reset` または `Terminar`。

#### `struct SceneMenuBarInterface::AccionesEditor`

編集メニューとオブジェクトメニューのコールバック。元に戻す、やり直し、すべてのオブジェクトの選択、選択の削除、オブジェクトまたはカメラの作成、それらの有効化条件、キーを表示するためのショートカットマップのプロバイダを持つ。

### [`GUI/SceneGUI/SceneMenuBarInterface.cpp`](../../FunshiEngineGL/src/GUI/SceneGUI/SceneMenuBarInterface.cpp)

#### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `static const char * etiquetaVentana(const std::string & nombre)` | ウィンドウメニューから切り替えるウィンドウのローカライズされた表示名を返す。その他のウィンドウには `nullptr` を返す。 |

### [`GUI/SceneGUI/SceneObjectTree.h`](../../FunshiEngineGL/src/GUI/SceneGUI/SceneObjectTree.h)

#### `class SceneObjectTree`

アクティブなウィンドウ内にシーンの階層を描画する再利用可能なウィジェット。`GameObject` ごとにアイコン・名前・id を伴う 1 行を表示し、id ごとの永続的な展開状態、検索フィルタ、単一・複数・範囲選択、インラインでの名前変更、コンテキストメニュー、モーダルダイアログ、コピー・切り取り・貼り付け、ドラッグ＆ドロップを提供する。ツリーの変更は走査の後に元に戻せるコマンドで適用される。削除されたオブジェクトへのポインタを破棄するために `EventBus` を購読する。範囲選択のアンカー、クリップボード、削除ダイアログのオブジェクトは `ObjetoHandle` として保存され、使用時にレジストリで解決される。

| 関数 | 説明 |
|---|---|
| `SceneObjectTree() = default` | デフォルトコンストラクタ。シーンは関連付けられていない。 |
| `~SceneObjectTree()` | イベントバスの購読をキャンセルする。 |
| `SceneObjectTree(const SceneObjectTree &) = delete` | 削除されたコピーコンストラクタ。`SceneObjectTree` はコピーできない。 |
| `SceneObjectTree & operator =(const SceneObjectTree &) = delete` | 削除されたコピー代入演算子。`SceneObjectTree` はコピーできない。 |
| `void bindScene(SceneRegistry * value,EditorController * controller,EventBus * bus,bool preservarEstado=false)` | ツリーをシーン、エディタ、バスに関連付け、その状態をリセットし（`preservarEstado` の場合は開いているノードを保持）、オブジェクトの削除やシーンを空にする操作の際に参照をクリーンアップするために購読する。 |
| `void setIconosGUI(IconosGUI * iconos)` | インターフェースのアイコンプロバイダーを設定する。 |
| `void setNombreEscena(std::function<std::string ()> nombre)` | ルートの行に表示する、開いているシーンの名前を返す関数を設定する。 |
| `void setResolutorIconos(const CatalogoIconos * resolutor)` | オブジェクトの主要コンポーネントに応じて各行のアイコンを解決するカタログを設定する。 |
| `void setProveedorAtajos(std::function<const MapaAtajosEditor * ()> proveedor)` | 複数選択の修飾キーに使う、現在のショートカットマップを返す関数を設定する。 |
| `void setFiltro(const char * filtro)` | 検索テキストを設定する。`nullptr` または空の場合はすべてのオブジェクトを表示する。 |
| `void draw()` | シーンの行とフィルターされたツリーを描画し、マウスを離した時点で単一選択、トグル選択、範囲選択を確定し、遅延操作を適用し、ショートカットを処理し、空き領域のクリックで選択を解除して、モーダルダイアログを描画する。 表示する行は描く前に `aplanarFilasJerarquia` で平坦化し、ウィンドウに入る行だけを描く。 |
| `bool sinResultados() const` | フィルタ付きの直前の `draw` でオブジェクトが 1 つも見つからなかった場合は `true` を返す。 |
| `const std::set<int> & nodosAbiertos() const` | ノードが展開されているオブジェクトの id を返す。 |
| `const std::vector<GameObject * > & ordenVisible() const` | 直前のフレームで表示される行（開いたノードとフィルター）のオブジェクトを前順で返す。名前変更中の行は含まず、ウィンドウ外で描かれなかった行も含む。 |
| `std::size_t filasDibujadas() const` | 直前の `draw()` が描いたオブジェクトの行の数を返す。ウィンドウに入る行、名前変更中の行、コンテキストメニューを開いている行、ドラッグ中の行。 |
| `void fijarNodosAbiertos(const std::set<int> & ids)` | 開いているノードの id を置き換え、次の描画で ImGui がその開閉状態を同期すべきことをマークする。 |
| `TreeIG::RowResult drawRow(GameObject * object,bool wasOpen)` | オブジェクトの行を描画する（編集中であればインラインの名前変更フィールド、そうでなければ背景、矢印、アイコン、名前、id）。選択のためにクリックを記録し、ダブルクリックで名前変更を開き、コンテキストメニューを提供し、オブジェクト、ファイル、コンポーネントのドラッグを処理して、操作を遅延させる。走査のための行の結果を返す。 |
| `void dibujarFilas()` | 平坦化した行を `ImGuiListClipper` で描く。名前変更中の行（高い）は上下の区間の間に別に描き、前のフレームでコンテキストメニューを開いていた行とドラッグ中の行はウィンドウ外でも含める。 |
| `void dibujarFila(std::size_t indice)` | 行 `indice` を、祖先の開いた `TreeNode` の中にあるときと同じ ID スタックと字下げで描く（祖先ごとにその id、`##fila` の id、字下げ 1 段）。ユーザーが矢印を押したら開いたノードを更新する。 |
| `void dibujarFilaEscena()` | シーン名を持つルートの行を描画する。クリックで選択し、オブジェクトの作成、プロパティの表示、シーンを空にするためのメニューを提供し、ドロップされたオブジェクトを受け付けて最上位レベルに移動する。 |
| `std::string nombreEscenaVisible() const` | 設定された関数が返すシーン名を返す。それが空の場合はルートオブジェクトの名前を返す。 |
| `void applyDeferredOperations()` | 走査の後に、保留中の操作を元に戻せるグループ化されたコマンドで適用する。親の変更、ドロップされたファイルの適用、ドラッグされたコンポーネントのクローン、オブジェクトまたはインターフェース要素の作成、ルートへの階層解除、シーンを空にする、削除、貼り付け（複製し、切り取りの場合は元を削除）を扱う。 |
| `void resetState(bool limpiarNodosAbiertos=true)` | 保留中のポインタと操作、進行中の選択、クリップボードを破棄する。`limpiarNodosAbiertos` の場合は開いているノードも破棄する。 |
| `void unbind()` | イベントバスの購読があればキャンセルする。 |
| `void dibujarDialogosModales()` | アクティブなダイアログを描画する。id の変更（正の値、またはルートの場合は 0。別のオブジェクトがすでに使っている id ではダイアログが開いたまま警告を表示する）、名前の変更、1 つまたは複数のオブジェクトの削除、シーンを空にする、プレハブの作成であり、確定すると変更を適用するか操作を遅延させる。 |
| `void manejarAtajos()` | ウィンドウにフォーカスがあり、アクティブな入力フィールドがない場合、Ctrl+C または Ctrl+X で子孫を除いた選択をクリップボードに保存し、Ctrl+V で選択中のオブジェクトの下またはルートへの貼り付けを予約する。 |
| `static bool esDescendiente(GameObject * nodo,GameObject * ancestro)` | `ancestro` が `nodo` の親の中に現れる場合は `true` を返す。 |
| `static std::vector<ObjetoHandle> handlesDe(const std::vector<GameObject * > & objetos)` | null でないオブジェクトの handle を同じ順序で返す。 |
| `std::vector<GameObject * > resolverObjetos(const std::vector<ObjetoHandle> & handles) const` | それらの handle を持つシーンのオブジェクトを同じ順序で返し、登録されなくなったものは省く。シーンが結び付いていない場合は空のリストを返す。 |
| `void prepararFiltro()` | フレームごとに 1 回ツリーを走査して子を持つオブジェクトを記録し、フィルターがある場合は表示対象（一致するものとその祖先）を記録する。一致がなかったかどうかをマークする。 |
| `ImTextureID iconoDe(GameObject * object) const` | 最も代表的なコンポーネントに応じたオブジェクトのアイコンを返す。カタログが何も返さない場合は汎用のオブジェクトアイコンを返す。 |

#### `enum SceneObjectTree::DialogoTipo`

ツリーのアクティブなモーダルダイアログ：`Ninguno`、`CambiarID`、`Renombrar`、`Eliminar`、`CrearPrefab` または `VaciarEscena`。

### [`GUI/SceneGUI/SceneSelectedInterface.h`](../../FunshiEngineGL/src/GUI/SceneGUI/SceneSelectedInterface.h)

#### `class SceneSelectedInterface`

`GeneralUserInterface` から派生したシーン階層のウィンドウ（`SelectedObjects`）。作成ボタンと検索ボックスを持つバーを描画し、ツリーは `SceneObjectTree` に委譲する。選択は `EditorController` で読み書きされる。

| 関数 | 説明 |
|---|---|
| `void dibujarMenuCrear()` | 開いていれば、単純なオブジェクトとカメラの選択肢を持つ作成ボタンのポップアップを描画する。 |
| `SceneSelectedInterface(bool stateGUI)` | 指定された表示状態でウィンドウ `SelectedObjects` を作成する。 |
| `void bindScene(SceneRegistry * value,EditorController * controller,EventBus * bus,bool preservarEstado=false)` | ウィンドウとそのツリーをシーン、エディタ、バスに関連付ける。状態を保持しない場合はエディタの選択をクリアする。 |
| `SceneObjectTree & arbolObjetos()` | ウィンドウのツリーウィジェットを返す。 |
| `void setNombreEscena(std::function<std::string ()> nombre)` | シーンの名前を返す関数をツリーに渡す。 |
| `void setIconosGUI(IconosGUI * iconosG)` | ウィンドウとそのツリーにアイコンプロバイダーを設定する。 |
| `void setResolutorIconos(const CatalogoIconos * resolutor)` | コンポーネントごとのアイコンカタログをツリーに渡す。 |
| `void setAccionesCrear(std::function<void ()> objeto,std::function<void ()> camara)` | 単純なオブジェクトとカメラ用の作成ボタンの callback を設定する。 |
| `void setProveedorAtajos(std::function<const MapaAtajosEditor * ()> proveedor)` | 現在のショートカットマップを返す関数をツリーに渡す。 |
| `virtual ArbolEnlazado<GameObject * > * getEntitysTree()` | シーンのオブジェクトツリーを返す。シーンがない場合は `nullptr` を返す。 |
| `virtual GameObject * getReturnableEntity()` | エディターで選択されているオブジェクトを返す。なければ `nullptr` を返す。 |
| `virtual void setReturnableEntity(GameObject * object)` | エディターでオブジェクトを選択する。 |
| `virtual ListaDE<GameObject * > * getGameObjects()` | シーンのオブジェクトのリストを返す。シーンがない場合は `nullptr` を返す。 |
| `void initGUI() override` | エディターのスタイルを適用してウィンドウを開き、インスタンスの ImGui 識別子をプッシュする。 |
| `void contentGUI() override` | 作成ボタンと検索ボックスを持つバーを描画し、子ウィンドウ内に、フィルターされたツリーを含むボックスと、ルートに単純なオブジェクト（元に戻せるコマンドによって）またはインターフェース要素を作成するコンテキストメニューを描画する。 |
| `void endGUI() override` | ImGui の識別子を取り除き、ウィンドウを閉じ、スタイルを復元する。 |
| `void printGUI() override` | ウィンドウが表示中であれば `initGUI`、`contentGUI`、`endGUI` を実行する。 |
| `void createGameObject(GameObject * newGameObject)` | 生のオブジェクトの所有権を取得し、`std::unique_ptr` を受け取るオーバーロードによってルートに作成する。 |
| `void createGameObject(std::unique_ptr<GameObject> object)` | エディター経由で、オブジェクトをシーンのルートの子として作成する。オブジェクトまたはエディターがない場合は何もしない。 |
| `void addChildGameObject(GameObject * parent,GameObject * object)` | オブジェクトの所有権を取得し、エディタを通じて `parent` の子として作成する。親またはエディタがない場合、オブジェクトは破棄される。 |
| `void replaceRootGameObject(GameObject * newRoot)` | オブジェクトの所有権を取得し、エディターからシーンを空にして、それを新しいルートとして設定する。 |
| `void clearGameObjects()` | エディター経由で、またはエディターがない場合はレジストリ上で直接、シーンを空にする。 |
| `void refreshGameObjectView()` | シーンにオブジェクトのビューを再生成するよう要求する。 |
| `bool deleteObjectByID(int id)` | エディター経由で、その id のオブジェクトを削除する。削除された場合は `true` を返す。 |

### [`GUI/SceneGUI/SeleccionArbol.h`](../../FunshiEngineGL/src/GUI/SceneGUI/SeleccionArbol.h)

#### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `template<typename T> T anteriorVisible(const std::vector<T> & ordenVisible,const T & actual,const T & vacio)` | 表示順で `actual` の前の要素を返す。リストが空の場合は `vacio`、`actual` が含まれていない場合は最後の要素、すでに最初の要素である場合は最初の要素を返す。 |
| `template<typename T> std::vector<T> todosSinRaiz(const std::vector<T> & ordenVisible,const T & raiz,const T & vacio)` | ルートと `vacio` の値を除いた、表示順の要素を返す。 |

## GUI/SimuladorMovil

エディターのシーンビューにおけるモバイルデバイスの画面のシミュレーション。解像度とセーフエリアを持つ電話とタブレットのプロファイルを定義し、向きに応じた実効画面を計算し、シーンのテクスチャ、セーフエリア、タッチインジケーターとともにデバイスの筐体を描画する。

### [`GUI/SimuladorMovil/PerfilDispositivoMovil.h`](../../FunshiEngineGL/src/GUI/SimuladorMovil/PerfilDispositivoMovil.h)

#### `enum OrientacionMovil`

シミュレートされた電話の画面の向き：`Horizontal` または `Vertical`。

#### `struct SafeAreaMovil`

モバイル画面のセーフエリアのマージン（ピクセル単位）：上、下、左、右。

#### `struct PerfilDispositivoMovil`

シミュレートされたモバイルデバイスのプロファイル。識別子、表示名、横向きでの解像度、ノッチの有無、横向きでのセーフエリアのマージンを持つ。

#### `struct ResolucionMovil`

選択された向きに対するシミュレート画面のピクセル単位の解像度（幅と高さ）。

#### `struct RectPantallaSimulada`

シミュレート画面が描画される画面上の矩形。位置、サイズ、デバイスの解像度に対して適用されるスケールを持つ。

| 関数 | 説明 |
|---|---|
| `bool valida() const` | 矩形の幅と高さが 1 より大きく、スケールが正の場合は `true` を返す。 |

#### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `inline const std::array<PerfilDispositivoMovil,5> & perfilesPredefinidos()` | 5 つの定義済みデバイスプロファイルの静的テーブルを返す。16:9 HD の電話、Google Pixel 8、Samsung Galaxy S24、18:9 の電話、16:10 のタブレットである。 |
| `inline ResolucionMovil calcularResolucionEfectiva(const PerfilDispositivoMovil & perfil,OrientacionMovil orientacion)` | プロファイルの実効解像度（1 辺最小 160 ピクセル）を返す。縦向きでは幅と高さを入れ替える。 |
| `inline SafeAreaMovil calcularSafeAreaEfectiva(const PerfilDispositivoMovil & perfil,OrientacionMovil orientacion)` | 実効的なセーフエリアを返す。横向きではプロファイルのもの、縦向きではノッチのマージンが上端に移り、下端は保持され、左右は 0 になる。 |
| `inline RectPantallaSimulada ajustarEnContenedor(float panelX,float panelY,float panelW,float panelH,int resW,int resH,float margenBisel=24.0f)` | 各辺から `margenBisel` を差し引き、縦横比を保って（最小スケール 0.05）、パネル内に `resW` × `resH` の画面が収まる中央の矩形を計算する。解像度が正でない場合は空の矩形を返す。 |
| `inline bool mapearPuntoPantalla(float mouseX,float mouseY,const RectPantallaSimulada & rect,int resW,int resH,float & outX,float & outY)` | マウスの位置をシミュレートされた画面の座標（デバイスのピクセル単位）に変換し、`outX` と `outY` に書き込む。矩形が無効な場合や点がその外にある場合は `false` を返す。 |

### [`GUI/SimuladorMovil/SimuladorTelefonoGUI.h`](../../FunshiEngineGL/src/GUI/SimuladorMovil/SimuladorTelefonoGUI.h)

#### `class SimuladorTelefonoGUI`

エディタのシーンビューの電話シミュレータ。アクティブかどうか、デバイスプロファイル（定義済みまたはカスタム）、向き、セーフエリアとタッチインジケータのオプションを保持する。コントロールバー、シーンのテクスチャを伴う筐体、タッチインジケータを描画し、入力をマッピングするための画面の矩形を公開する。

| 関数 | 説明 |
|---|---|
| `bool activo() const` | 電話ビューがアクティブな場合に `true` を返す。 |
| `void establecerActivo(bool a)` | スマートフォンビューを有効または無効にする。 |
| `void alternar()` | 電話ビューのアクティブと非アクティブを切り替える。 |
| `OrientacionMovil orientacion() const` | シミュレートされた画面の現在の向きを返す。 |
| `void alternarOrientacion()` | 向きを横と縦の間で切り替える。 |
| `PerfilDispositivoMovil perfilActual() const` | 選択されたプロファイルを返す。カスタムの場合は、選択した解像度を 240–3840 × 240–2160 に制限し、ノッチなし、下マージン 16 のプロファイルを構築する。 |
| `ResolucionMovil resolucionActual() const` | 現在の向きにおける現在のプロファイルの実効解像度を返す。 |
| `SafeAreaMovil safeAreaActual() const` | 現在の向きにおける現在のプロファイルの実効セーフエリアを返す。 |
| `bool mostrarSafeArea() const` | セーフエリアの輪郭を描画する場合に `true` を返す。 |
| `bool simularTactil() const` | シミュレートされた画面上にタッチインジケーターを描画する場合は `true` を返す。 |
| `const RectPantallaSimulada & rectPantalla() const` | 直前の描画で計算した、シミュレートされた画面の矩形を返す。 |
| `void limpiarRectPantalla()` | シミュレートされた画面の矩形を空にリセットする。 |
| `float renderBarraControles(ImTextureID iconoEscritorio=ImTextureID_Invalid,ImTextureID iconoTelefono=ImTextureID_Invalid,OpcionesVistaEscena * opcionesVista=nullptr,bool mallaDisponible=true)` | シーンビューに重ねるバーを描画する。デスクトップ/電話の切り替え、シェーディング/メッシュモード（`mallaDisponible` の場合）、グリッド、ギズモ、統計のスイッチを表示し、電話が有効な場合はデバイスとカスタム解像度の選択、向き、セーフエリア、タッチ、および Android エミュレーターまたは scrcpy を起動するメニューも表示する。消費した高さを返す。 |
| `RectPantallaSimulada dibujarMarcoYTextura(ImDrawList * drawList,ImTextureID texturaEscena,float areaX,float areaY,float areaW,float areaH)` | `drawList` で、背景、影と側面ボタン付きのスマートフォンの筐体、V 座標を反転したシーンのテクスチャ、ノッチ、ジェスチャーバー、および任意でセーフエリアを描画する。シミュレートされた画面の矩形を保存して返す。領域が小さすぎる場合は空を返す。 |
| `void dibujarIndicadorTactil(ImDrawList * drawList) const` | カーソルがシミュレートされた画面上にあれば、その下に円を描画し、左ボタンが押されている間は大きく強調表示する。シミュレーターまたはタッチのオプションが無効な場合は何もしない。 |

## GUI/Tema

ImGui に基づくエディターのビジュアルテーマ。モニターまたはユーザー設定に応じたインターフェースのスケール、Noto Sans フォント（レギュラー、ボールド、等幅、日本語を統合）のロード、およびアクセントカラー付きのライトまたはダークスタイルの適用を扱う。パネルが使う、エラー、警告、成功、減光テキストのセマンティックな色も解決する。

### [`GUI/Tema/Escala.h`](../../FunshiEngineGL/src/GUI/Tema/Escala.h)

#### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `inline float px(float pixelesDeDiseno)` | デザインピクセル単位（13 px のフォントを想定）の寸法を、ImGui の現在のフォントサイズでスケーリングして実ピクセルに変換する。 |
| `inline ImVec2 px(float x,float y)` | 各成分に `px(float)` を使って、デザインピクセル単位の寸法の組を実ピクセル単位の `ImVec2` に変換する。 |

### [`GUI/Tema/EscalaInterfaz.h`](../../FunshiEngineGL/src/GUI/Tema/EscalaInterfaz.h)

#### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `void fijarPreferencia(float factor)` | オプションで選択されたスケールの設定を保存する。0 は自動（モニターのもの）を意味し、それ以外の値は選択された係数である。負の値は 0 として保存する。 |
| `float preferencia()` | 保存されたスケールの設定を返す（0 は自動を示す）。 |
| `void fijarEscalaDelMonitor(float escala)` | ウィンドウのモニターについてシステムが報告するスケールを保存する。正でない値は無視する。 |
| `float vigente()` | 使用中のスケールを返す。ユーザー設定が正であればそれを、そうでなければモニターのスケールを使い、[0.5, 4] に切り詰める。 |
| `bool tomarCambio()` | 前回の問い合わせ以降に現在のスケールが変わった場合は `true` を返し、通知済みとして記録する。ImGui のフレーム外でスタイルを 1 回だけ再適用するために使う。 |

### [`GUI/Tema/FuentesEditor.h`](../../FunshiEngineGL/src/GUI/Tema/FuentesEditor.h)

#### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `bool cargar()` | ImGui のアトラスに Noto Sans のレギュラー、ボールド、等幅を読み込み、それぞれに日本語フォントを統合し、スタイルの基本サイズを設定する。レギュラーがない場合は ImGui のデフォルトフォントを使って `false` を返す。不足している任意のフォントは `stderr` に報告する。 |
| `ImFont * negrita()` | Noto Sans 太字フォントを返す。読み込まれていない場合は ImGui の現在のフォントを返す。`cargar` の後は決して `nullptr` を返さない。 |
| `ImFont * monoespaciada()` | ターミナルとコードエディターが使用する Noto Sans Mono フォントを返す。読み込まれていない場合は ImGui の現在のフォントを返す。`cargar` の後は決して `nullptr` を返さない。 |

### [`GUI/Tema/FuentesEditor.cpp`](../../FunshiEngineGL/src/GUI/Tema/FuentesEditor.cpp)

#### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `void cargarBufferJapones(const std::string & ruta)` | `ruta` の日本語フォントファイルの内容全体を内部バッファに読み込む。パスが空の場合、または読み込みに失敗した場合、バッファは空のままになる。 |
| `void fusionarJapones()` | メモリに格納された日本語フォントを、ImGui のアトラスに最後に追加されたフォントにマージする。アトラスは buffer の所有権を取得しない。buffer が空の場合は何もしない。 |

### [`GUI/Tema/TemaEditor.h`](../../FunshiEngineGL/src/GUI/Tema/TemaEditor.h)

#### `enum TemaEditor::RolColor`

パネルが `ImVec4` を固定する代わりに要求する意味を持つ色：`Error`、`Aviso`、`Exito`、`Atenuado`。ライトまたはダークのテーマと白黒モードに応じて解決される。

#### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `ImVec4 acento(const Apariencia & ap)` | プロファイルのアクセントカラーを常に不透明で返す。白黒モードではグレーに変換して返す。 |
| `void aplicarEstilo(const Apariencia & ap)` | 工場出荷時のスタイルを起点に、プロファイルの完全なスタイルを ImGui に適用する。ライトまたはダークのテーマ、カスタマイズされた基本の役割、角の丸みと間隔、アクセントカラーから導出される役割（フィールド、ヘッダー、枠線、リンク、ドックのタブ）、白黒モードでの彩度の低減、現在のサイズとフォントのスケールを扱う。プロファイルを現在のものとして保存する。同じプロファイルで 2 回適用しても結果は同じである。 |
| `void reaplicarEstilo()` | 例えばインターフェースのスケールを変更したときに、`aplicarEstilo` で最後の外観プロファイルを再適用する。 |
| `ImVec4 color(RolColor rol,const Apariencia & ap)` | 指定したプロファイルにおけるロールの色を返す。プロファイルにカスタム色があればそれを、なければライトテーマには暗い、ダークテーマには明るい定義済みの色調を返す。白黒モードではグレーに変換する。ImGui のコンテキストは不要である。 |
| `ImVec4 color(RolColor rol)` | `aplicarEstilo` で最後に適用されたプロファイルにおけるロールの色を返す。 |
| `void texto(RolColor rol,const char * formato,...)` | `ImGui::TextColored` と同等に、指定されたロールの色を使って `printf` 形式の書式付きテキストを描画する。 |

### [`GUI/Tema/TemaEditor.cpp`](../../FunshiEngineGL/src/GUI/Tema/TemaEditor.cpp)

#### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `ImVec4 conAlpha(const ImVec4 & c,float a)` | アルファチャンネルを `a` に置き換えた色のコピーを返す。 |
| `ImVec4 escalar(const ImVec4 & c,float f)` | アルファを保持したまま、RGB 成分に `f` を掛けた色を返す。 |
| `ImVec4 aGris(const ImVec4 & c)` | 輝度に従ってグレーに変換した色を、アルファを保持して返す。 |
| `ImVec4 mezclar(const ImVec4 & base,const ImVec4 & con,float t)` | `t` に応じて `base` の RGB を `con` の RGB に向けて線形に混合し（0 は `base`、1 は `con` を返す）、`base` のアルファを維持する。 |
| `ImVec4 aImVec4(const ColorOpcional & c)` | 4 つの RGBA 成分をコピーして、`ColorOpcional` を `ImVec4` に変換する。 |
| `void pisar(ImGuiStyle & s,const Apariencia & ap,RolTema rol,ImGuiCol col)` | ユーザーがカスタマイズしている場合にのみ、ImGui のスタイルの色 `col` を外観プロファイルのロール `rol` の色で置き換える。 |
| `Apariencia & perfilVigente()` | 最後に適用された外観プロファイルへの参照を返す。これは静的変数に保存されており、パネルがロールごとの色を要求するときに参照される。 |

## GUI/Terminal

エディターのコンソールウィンドウ。2 つのタブに、エディターのログ（別のインターフェースが提供する）と、`TerminalSession` と `TerminalEmulator` を介してプロジェクトのディレクトリでシェルを実行する統合ターミナルをまとめる。ターミナルを ImGui でセル単位に描画し（ボックス、ブロック、点字のベクターグリフを含む）、キーボード、マウス、クリップボードを xterm シーケンスに変換する。

### [`GUI/Terminal/TerminalGlifos.h`](../../FunshiEngineGL/src/GUI/Terminal/TerminalGlifos.h)

#### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `inline ImU32 colorConEscalaAlfa(ImU32 col,float factor)` | アルファチャンネルに `factor` を掛け、[0, 255] に制限した色を返す。 |
| `inline bool dibujarVectorial(ImDrawList * dl,char32_t cp,ImVec2 pos,float w,float h,ImU32 col)` | セル (`pos`, `w`, `h`) に、点字（U+2800–U+28FF）、ブロック要素（U+2580–U+259F）、罫線素片（U+2500–U+257F）のグリフを、ピクセルに揃えたベクタープリミティブで描画する。コードがそれらの範囲に属さない場合やサポートされていない場合は、テキストとして描画されるように `false` を返す。 |

### [`GUI/Terminal/TerminalInterface.h`](../../FunshiEngineGL/src/GUI/Terminal/TerminalInterface.h)

#### `class TerminalInterface`

`GeneralUserInterface` から派生したエディタのコンソールウィンドウ。コールバックが提供する内容とバーを持つ Registro タブと、プロジェクトのディレクトリでシェルを起動し、`TerminalEmulator` でその画面をエミュレートし、選択、履歴、クリップボード、キーボード、マウスを扱う Terminal タブを表示する。

| 関数 | 説明 |
|---|---|
| `explicit TerminalInterface(bool visible)` | 指定された表示状態でウィンドウを作成し、利用可能なシェルのリスト（Windows では PowerShell と cmd、他のシステムでは `$SHELL` と既知の実行可能なシェル）を組み立て、エミュレータを 80×24 に設定する。 |
| `void setDirectorioProyecto(const std::string & directorio)` | ディレクトリが変わった場合はそれを保存し、アクティブなセッションを停止し、フォーカス、選択、履歴のスクロールをリセットする。 |
| `void setContenidoRegistro(std::function<void ()> dibujar)` | ログタブの内容を描画する関数を設定する。 |
| `void setBarraRegistro(std::function<void ()> dibujar)` | コンソールのバーにログのコントロールを描画する関数を設定する。 |
| `void mostrarRegistro()` | 次のフレームで「Registro」タブが選択された状態にする。 |
| `void contentGUI() override` | ターミナルタブを描画する。プロジェクト、シェルセレクター、起動・中断・終了を持つバーであり、列と行を領域に合わせて調整し、シェルの出力を処理してその応答を返し、背景、選択範囲、テキスト、グリフ、カーソルを描画する。その後、マウス、コンテキストメニュー、キーボードを処理する。 |
| `void printGUI() override` | 表示中であればウィンドウを開き、「Registro」と「Terminal」のタブセレクターをログのバーとともに描画して、選択したタブの内容を表示する。ログの内容がない場合は常にターミナルを表示する。 |
| `void iniciar()` | 選択したシェルをプロジェクトのディレクトリーで現在の寸法で起動し、エミュレーター、履歴、選択をリセットしてターミナルにフォーカスを与える。プロジェクトがない場合やセッションが起動しない場合はエラーを保存する。 |
| `void limpiarSeleccion()` | テキスト選択とそのドラッグ状態を破棄する。 |
| `void enviarPegadoPortapapeles()` | 改行をキャリッジリターンに変換したクリップボードのテキストを、エミュレーターが要求していればブラケットペーストのマーカーで囲んでシェルに送信する。 |
| `void copiarSeleccionAlPortapapeles() const` | 選択されたセルのテキストを、1 行ずつ末尾の空白を除いてクリップボードにコピーする。 |
| `void procesarTecladoTerminal()` | ターミナルにフォーカスがありポップアップが開いていない場合、キーボードをキャプチャし、Enter、Tab、Backspace、Escape、xterm の特殊キー、Ctrl の組み合わせ、UTF-8 テキスト（Alt の場合は ESC プレフィックス付き）のシーケンスをシェルに送り、コピーと貼り付けを処理する。 |
| `void procesarRatonTerminal(const ImVec2 & origen,float anchoCaracter,float altoLinea,bool hovered)` | マウスの位置をセルに変換し、ターミナルのアプリケーションがマウスをキャプチャしている場合はクリック、ドラッグ、移動、ホイールを送る。そうでない場合はホイールで履歴をスクロールし、選択を処理する。外側をクリックするとフォーカスが外れる。 |
| `void enviarEventoRaton(int boton,int col1,int fila1,bool presionado,bool movimiento)` | ボタン、列と行（1 始まり）、修飾キーを含むマウスイベントをシェルに送信する。エミュレーターが要求していれば SGR 形式で、座標が 223 を超えなければ X10 形式で送る。 |
| `const TerminalEmulator::Celda * celdaVisibleEn(unsigned x,unsigned y) const` | 履歴のスクロール量を考慮して、(`x`、`y`) に表示されているセルを返す。範囲外の場合は `nullptr` を返す。 |
| `~TerminalInterface()` | シェルのセッションを停止する。 |

### [`GUI/Terminal/TerminalInterface.cpp`](../../FunshiEngineGL/src/GUI/Terminal/TerminalInterface.cpp)

#### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `std::string caracterUtf8(unsigned int caracter)` | Unicode のコードポイントを UTF-8 にエンコードする。サロゲートまたは範囲外の値の場合は空文字列を返す。 |
| `void resolverColoresCelda(const TerminalEmulator::Celda & c,ImU32 & fg,ImU32 & bg,bool & pintarBg)` | セルの前景色と背景色を、その RGB 色または 256 色パレット（太字の場合は明るい色）から計算し、反転表示と減光を適用して、背景を描画すべきかを `pintarBg` で示す。 |
| `int codigoModificadorXterm(const ImGuiIO & io)` | 押されているキーに応じて xterm の修飾子コード（1 + Shift·1 + Alt·2 + Ctrl·4）を返す。 |
| `std::string secuenciaEspecialXterm(ImGuiKey tecla,int mod,bool cursorApp)` | 矢印、Home、End、Insert、Delete、PageUp、PageDown、F1〜F12 の xterm エスケープシーケンスを指定された修飾キー付きで返す。`cursorApp` の場合はアプリケーションカーソルモードを使う。その他のキーでは空文字列を返す。 |
| `bool esAsciiSimpleBatch(const std::string & texto)` | テキストが単一の印字可能な ASCII 文字であり、テキスト区間にまとめられる場合は `true` を返す。 |

## GUI/Widgets

エディターのパネルが共有する ImGui コントロールのライブラリ。テーマから派生したグレーのパレット、インスペクターのコンパクトなスタイル、ラベルと値の行（数値、色付きの軸を持つベクトル、スライダー、色、コンボ、テキスト）、コンポーネントの折りたたみボックス、標準モーダル、およびタブ、検索ボックス、セグメント化グループ、リストの行、パンくず、カード、メニュー、レベルフィルタなどのパネルコントロールを定義する。検索ボックスの一致ルールも含む。

### [`GUI/Widgets/Busqueda.h`](../../FunshiEngineGL/src/GUI/Widgets/Busqueda.h)

#### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `inline char minuscula(char c)` | ASCII の大文字 `c` を小文字に変換して返す。UTF-8 のバイトを含むその他のバイトはそのまま返す。 |
| `inline bool filtroVacio(const char * filtro)` | フィルターが null、空、またはスペースとタブのみで構成されていて、何も絞り込まないかどうかを示す。 |
| `inline bool coincide(const char * texto,const char * filtro)` | `texto` が `filtro` を含むかどうかを、ASCII の大文字小文字を区別せず、フィルターの両端の空白とタブを無視して示す。フィルターが空の場合は `true`、`texto` が null の場合は `false` を返す。 |
| `inline bool coincide(const std::string & texto,const char * filtro)` | `std::string` 向けの `coincide` のオーバーロード。`texto.c_str()` に対して同じ検索を適用する。 |

### [`GUI/Widgets/Widgets.h`](../../FunshiEngineGL/src/GUI/Widgets/Widgets.h)

#### `struct Widgets::Edicion`

コントロールが返す編集の状態：`cambio`（このフレームで変更された）、`empezo`（フィールドがアクティブになった）、`termino`（変更後に離された）。パネルが 1 回のドラッグを 1 つの元に戻すコマンドにまとめられるようにする。

| 関数 | 説明 |
|---|---|
| `Edicion & operator \|=(const Edicion & otra)` | 別の編集をフィールドごとの論理 OR でこの編集に結合し、`*this` を返す。 |
| `explicit operator bool() const` | `bool` への明示的変換。`cambio` を返す。 |

#### `struct Widgets::Paleta`

ウィンドウ、ボックス、ヘッダー、枠線、フィールド（通常、カーソル下、アクティブ、枠線）、ボタン用のエディタのニュートラルなグレー。現在のテーマから導出され、ダークテーマでは濃いグレー、ライトテーマでは明るいグレーとなる。

#### `struct Widgets::CampoObjeto`

asset またはオブジェクトへの参照フィールドのデータ。表示名、空の状態のテキスト、ツールチップ用の詳細、アイコンを持つ。

#### `struct Widgets::AccionCampoObjeto`

参照フィールドで検出されたアクション：`elegir`（選択ボタンが押された）と `doble`（フィールド上でのダブルクリック）。

#### `struct Widgets::OpcionesCaja`

コンポーネントのボックスのオプション。アイコン、アクティブのチェックボックスへのポインタ（チェックボックスなしは `nullptr`）、開いた状態で始まるかどうか、このフレームで強制的に開くかどうか、背景をウィンドウの最後まで伸ばすかどうか、3 点メニューを省略するかどうかを持つ。

#### `struct Widgets::ResultadoCaja`

`comenzarCaja` の結果。ボックスが開いた状態になったかどうか、3 点メニューが押されたかどうか、アクティブのチェックボックスが変更されたかどうかを持つ。

#### `struct Widgets::Segmento`

連結されたボタングループのセグメント。任意のアイコン、テキスト、ツールチップを持つ。

#### `enum Widgets::Nivel`

コンソールの記号とフィルタのためのメッセージのレベル：`Info`、`Aviso` または `Error`。

#### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `std::uint64_t contadorEdiciones()` | `Widgets` のコントロールによって生じた編集のグローバルカウンターを返す。インスペクターはパネルの描画前後でこれを比較し、オブジェクトを変更済みとしてマークする。 |
| `void notificarEdicion()` | グローバルな編集カウンターを 1 増やす。 |
| `void fijarFuenteTitulo(ImFont * fuente)` | ボックスとカードのタイトルに使われる太字フォントを登録する。 |
| `ImFont * fuenteNegrita()` | 登録されたタイトル用フォントを返す。何も登録されていない場合は ImGui の現在のフォントを返す。 |
| `Paleta paleta()` | 現在のテーマに対応する `Paleta` を返す。ダークテーマとライトテーマで異なる固定値を持つ。 |
| `void comenzarEstilo()` | パレットの色（ウィンドウ背景、フィールド、枠線、ボタン、区切り線、スライダー）とインスペクターのコンパクトな寸法をスタックに積み、入れ子カウンターを増やす。`ImGui::Begin` の前に呼び出し、`terminarEstilo` で閉じる必要がある。 |
| `void terminarEstilo()` | `comenzarEstilo` が積んだ色と寸法をポップし、ネストを 1 減らす。開いているスタイルがない場合は何もしない。 |
| `ImVec4 colorBarraFija()` | 固定帯（メニューバーとステータスバー）の背景色を返す。ダークテーマでは濃いグレー、ライトテーマでは薄いグレーである。 |
| `float anchoModalEstandar()` | モーダルの標準幅（スケールした 460 ピクセル）を返す。 |
| `bool comenzarModal(const char * titulo,bool * abierto=nullptr,ImGuiWindowFlags flags=ImGuiWindowFlags_AlwaysAutoResize\|ImGuiWindowFlags_NoSavedSettings,const ImVec2 & tamanoInicial=ImVec2 (0.0f,0.0f))` | エディターのスタイルで、ビューポートの中央にモーダルポップアップを開く。`AlwaysAutoResize` では幅を固定し（`tamanoInicial.x` または標準値、最大でビューポートの 90 %）、高さのみを調整可能にする。モーダルが開いている場合は `true` を返す。`false` を返す場合は、すでにスタイルを元に戻している。 |
| `void terminarModal()` | モーダルポップアップを閉じ、`comenzarModal` が適用した背景色とスタイルをポップする。 |
| `float ladoIconoCabecera()` | ボックスのヘッダーアイコンの一辺の長さを返す。フォントサイズの 1,4 倍を丸めた値である。 |
| `ImU32 colorEje(int eje)` | 軸 `eje` の色を返す（0 = X 赤、1 = Y 緑、2 = Z 青。この範囲に制限される）。白黒テーマでは区別可能な 3 つのグレーを返す。 |
| `float bordeDerecho()` | 利用可能な内容（開いているボックスまたはウィンドウ）の右端の画面上の X 座標を返す。 |
| `float anchoEtiqueta()` | 現在の行のラベル列の幅を返す。行の 38 % で、最小はスケールした 70 ピクセル、最大は行の半分である。 |
| `void etiqueta(const char * texto)` | 行のラベルを三点リーダーで切り詰めて描画し、収まらない場合は完全なテキストをツールチップで表示し、カーソルを同じ行の値の列の先頭に、整数ピクセルに揃えて置く。 |
| `float anchoValor()` | カーソルから右端までの幅を返す。最小は 1 である。 |
| `Edicion campoFloat(const char * texto,float * valor,float paso=0.05f,float minimo=0.0f,float maximo=0.0f,const char * formato="%.2f")` | 値の列を占め、指定されたステップ、範囲、書式を持つラベル付きの `DragFloat` の行を描画し、その `Edicion` を返す。 |
| `Edicion campoVector(const char * texto,float * valores,int componentes,float paso=0.05f,float minimo=0.0f,float maximo=0.0f,const char * formato="%.2f")` | 1 から 4 個の float 成分を 1 行に並べた行を描画する。各成分には軸の文字を持つ色付きのタブがあり、それをドラッグしても値を変更できる。`texto` が null の場合は、カーソル位置から値のみを描画する。合成した `Edicion` を返す。 |
| `inline Edicion campoVector3(const char * texto,float valores[3],float paso=0.05f,float minimo=0.0f,float maximo=0.0f,const char * formato="%.2f")` | 3 成分（X、Y、Z）の `campoVector` のショートカット。 |
| `inline Edicion campoVector2(const char * texto,float valores[2],float paso=0.05f,float minimo=0.0f,float maximo=0.0f,const char * formato="%.2f")` | 2 成分（X、Y）の `campoVector` のショートカット。 |
| `bool casilla(const char * texto,bool * valor)` | ラベルとチェックボックスを持つ行を描画する。変更された場合は `true` を返し、編集カウンターを増やす。 |
| `bool ejesBool(const char * texto,bool * x,bool * y,bool * z)` | X、Y、Z の 3 つのチェックボックスを持つ行を描画する。いずれかが変更された場合は `true` を返し、編集カウンターを増やす。 |
| `Edicion campoEntero(const char * texto,int * valor,float paso=0.1f,int minimo=0,int maximo=0)` | 指定されたステップと範囲を持つラベル付きの `DragInt` の行を描画し、その `Edicion` を返す。 |
| `Edicion campoDeslizador(const char * texto,float * valor,float minimo,float maximo,const char * formato="%.2f",int banderas=0)` | 値の大部分を占めるテキストなしのスライダーと、右側のドラッグ可能な数値フィールドを持つ行を描画する。値は常に `[minimo, maximo]` に制限される。両者を合成した `Edicion` を返す。 |
| `Edicion campoDeslizadorEntero(const char * texto,int * valor,int minimo,int maximo,const char * formato="%d")` | `campoDeslizador` の整数版。`SliderInt` と右側の制限付き `DragInt` を持つ。合成した `Edicion` を返し、編集を通知する。 |
| `Edicion campoRango(const char * texto,float * minimo,float * maximo,float paso=0.05f,float limiteBajo=0.0f,float limiteAlto=0.0f,const char * formato="%.2f")` | ハイフンで区切られた最小値と最大値の 2 つの float フィールドを持つ行を描画する。最大値が最小値を下回った場合は等しくする。合成した `Edicion` を返す。 |
| `bool campoCombo(const char * texto,int * actual,const char * const * opciones,int cantidad)` | ラベルと `cantidad` 個の選択肢を持つドロップダウンの行を描画する。選択が変わった場合は `true` を返し、編集カウンタを増やす。 |
| `bool campoTexto(const char * texto,char * buffer,size_t tamano,int banderas=0)` | `tamano` バイトの `buffer` に対して指定されたフラグで、ラベル付きの `InputText` の行を描画する。`InputText` の結果を返し、変更があった場合は編集カウンタを増やす。 |
| `bool campoTextoMultilinea(const char * texto,std::string & valor,float alto=0.0f)` | 1024 バイト余分に確保した一時バッファを使い、`valor` に対する複数行テキストフィールド（デフォルトの高さは 3.5 行）の行を描画する。変更があれば `valor` を更新し、編集を通知して `true` を返す。 |
| `void barraProgreso(float fraccion,const char * texto=nullptr,float ancho=-1.0f)` | フィールドの背景、`fraccion`（[0, 1] に制限）に応じたアクセントカラーの塗り、枠線、任意の中央テキストを持つ角丸のプログレスバーを描画する。`ancho` が 0 以下の場合は利用可能な幅全体を占める。 |
| `void nota(const char * formato,...)` | `printf` 形式で書式化したテキストを、薄い色で自動折り返し付きで描画する。 |
| `void notaValor(const char * texto)` | 値の列から始まり、ボックスの右端で折り返す薄い色のテキストを描画する。 |
| `void textoSeleccionable(const char * id,const std::string & texto,float ancho=-1.0f,bool fondoTransparente=true,const ImVec4 * colorTexto=nullptr)` | `texto` のコピーを持つ読み取り専用の `InputText` を描画する。オプションで枠と背景をなくし、独自のテキスト色を使うことができ、テキスト全体をクリップボードにコピーするコンテキストメニューを備える。 |
| `void textoMultilineaSeleccionable(const char * id,const std::string & texto,const ImVec2 & tamano=ImVec2 (-1.0f,0.0f),bool fondoTransparente=false,const ImVec4 * colorTexto=nullptr,float maxAlto=240.0f)` | スクロールとテキスト全体をコピーするコンテキストメニューを備えた、読み取り専用の複数行フィールドを描画する。`tamano.y` が 0 以下の場合は、行数と利用可能な幅から高さを `maxAlto` まで見積もる。 |
| `Edicion campoColor(const char * texto,float * rgb,bool conHex=true)` | 押すとセレクタが開く RGB カラーのサンプルと、`conHex` の場合はその隣に 16 進エディタを持つ行を描画する。合成した `Edicion` を返す。 |
| `Edicion campoColor4(const char * texto,float * rgba,bool conHex=true)` | `campoColor` と同じだがアルファチャンネルを持つ。サンプルは透明度を表示し、セレクタにはアルファバーが含まれる。 |
| `int filaBotones(const char * const * textos,int cantidad,bool deshabilitado=false)` | 行の幅を分け合う `cantidad` 個のボタンを、整数ピクセルに揃えて描画する。押されたボタンのインデックスを返し、なければ -1 を返す。`deshabilitado` の場合は非アクティブ状態で表示する。 |
| `bool segmentado(const char * const * textos,int cantidad,int * elegido,int columnas=0,float ancho=0.0f)` | 単一選択のボタンを `columnas` 列（0 の場合はすべて 1 行）に分けて `ancho` またはその行の幅に配置して描画し、選択中のものを強調表示する。いずれかが押されたフレームで `true` を返し、そのインデックスを `elegido` に保存する。 |
| `AccionCampoObjeto campoObjeto(const char * texto,const CampoObjeto & campo)` | 参照のアイコンと名前（またはグレーの空のテキスト）を表示するくぼんだフィールドと、右側に選択記号のボタンを持つ行を描画する。ドラッグ＆ドロップを受け付けるためにフィールドを最後のアイテムとして残し、検出したアクションを返す。 |
| `bool seccion(const char * titulo,bool abiertaPorDefecto=false)` | 利用可能な幅を占める、背景も枠もない折りたたみ可能なサブグループ（`TreeNodeEx`）を開く。開いている場合は `true` を返し、その場合は `terminarSeccion` で閉じる。 |
| `void terminarSeccion()` | `seccion` が開いたサブグループを `TreePop` で閉じる。 |
| `bool botonAncho(const char * texto)` | スケールした 160 ピクセル以上、または利用可能な幅の 60 % の中央揃えのボタンを描画する。押されたときに `true` を返す。 |
| `void bloqueIcono(ImTextureID icono)` | ヘッダーの背景と中央のアイコンを持つ 2 行分の高さの正方形のブロックを描画し、カーソルを最初の行のその右側に置く。 |
| `ResultadoCaja comenzarCaja(const char * titulo,const char * id,const OpcionesCaja & opciones={})` | コンポーネントボックスを開く。矢印、アイコン、任意のチェックボックス、太字のタイトル、メニューを持つヘッダーを描画し、クリックで折りたたみ状態を切り替え、開いている場合はインデントを適用して作業領域を制限する。ヘッダーを最後のアイテムとして残し、状態をスタックに積む（入れ子のボックスは最大 8 個）。必ず `terminarCaja` で閉じる。 |
| `void terminarCaja()` | 最後に開いたボックスを閉じる。インデントと作業領域を復元し、背景チャンネルに最終的な高さで本体と枠を描画し、チャンネルを統合して、カーソルをボックスの下に置く。 |
| `void comenzarEstiloPestanas()` | ドッキングされたウィンドウのタブの色と寸法をスタックに積み、各ドッキングウィンドウに保存されたタブの色を上書きし、選択中のタブのウィンドウメニューボタンと閉じるボタンをマウスを重ねるまで非表示にする。 |
| `void terminarEstiloPestanas()` | タブの色と寸法をポップし、保存していたウィンドウメニューボタンの位置と閉じるボタンの最小幅を復元する。 |
| `int banderasNodosDock()` | タブのスタイルに伴う DockSpace のノードフラグを返す。ウィンドウメニューボタンなし、閉じるボタンなしである。 |
| `void comenzarBarraPanel()` | 現在のウィンドウの上部に端から端までグレーの帯を下線付きで描画し、バーのコントロールのためにカーソルをその中で垂直方向に中央揃えする。 |
| `void terminarBarraPanel()` | パネルバーの帯の下に追加のマージン付きでカーソルを配置する。 |
| `bool campoBuscar(const char * id,char * buffer,size_t tamano,float ancho=0.0f,const char * pista=nullptr)` | グレーのヒントと左側に描かれた虫眼鏡を持つ検索フィールドを描画する。`ancho` が 0 以下の場合は行の残り全体を占める。テキストが変更された場合は `true` を返す。 |
| `bool botonMas(const char * id,const char * ayuda=nullptr)` | メニューを開くことを示す "+" 記号と下向き矢印を持ち、任意のツールチップを伴うボタンを描画する。押されたときに `true` を返す。 |
| `bool botonIcono(const char * id,ImTextureID icono,const char * ayuda=nullptr)` | アイコンを中央に配置し任意のツールチップを持つ、1 行分の高さの正方形のボタンを描画する。押されたときに `true` を返す。 |
| `bool grupoSegmentado(const char * id,const Segmento * segmentos,int cantidad,int * elegido)` | 選択されたものを強調表示する単一選択のセグメント群を描画する。現在とは異なるセグメントが押されると `true` を返し、そのインデックスを `elegido` に保存する。 |
| `float anchoGrupo(const Segmento * segmentos,int cantidad)` | セグメントのグループが占める合計幅を、セグメント間の 1 ピクセルの間隔を含めて返す。 |
| `int grupoInterruptores(const char * id,const Segmento * segmentos,int cantidad,const bool * activos)` | `activos` に応じて強調表示される、独立したトグルとして機能するセグメント群を描画する。押されたセグメントのインデックス、または -1 を返す。 |
| `float altoFila()` | リストの行の共通の高さを返す。行の高さにスケールした 6 ピクセルを加えて丸めたものである。 |
| `void fondoFila(const ImVec2 & minimo,const ImVec2 & maximo,bool seleccionada,bool encima)` | リストの行の背景を描画する。選択されている場合は左側のマーク付きの淡いアクセント、カーソルが重なっている場合はハイライトのグレーである。 |
| `void contenidoFila(const ImVec2 & inicio,float alto,ImTextureID icono,const char * texto,const char * extra,float derecha)` | リストの行の内容を描画する。小さなアイコン、三点リーダーで切り詰めたテキスト、および任意で `derecha` に揃えたグレーの付加情報である。 |
| `int migas(const char * id,const char * const * partes,int cantidad,ImTextureID icono,float ancho)` | 先頭にアイコン、各部分の間に矢印を置いた凹んだボックス内に、パスをパンくずリストとして描画する。最後の部分は通常の色で、それより前の部分はグレーで表示され、押すことができる。押された部分のインデックス、または -1 を返す。 |
| `void tarjeta(const ImVec2 & minimo,const ImVec2 & maximo,ImTextureID icono,const char * nombre,const char * tipo,bool seleccionada,bool encima,bool abierto=false,bool activo=false)` | アイコン領域、名前、灰色の種類を含むコンテンツパネルのカードを描画する。選択中またはアクティブの場合は枠を強調し、ファイルがエディターで開かれている場合は上部のマークと点を表示する。描画のみを行い、インタラクティブな項目は作成しない。 |
| `void comenzarEstiloMenus()` | ドロップダウンメニューのスタイルをスタックに積む。角丸の枠線、余白、グレーの背景と枠線、開いている項目のグレーのヘッダーである。 |
| `void terminarEstiloMenus()` | `comenzarEstiloMenus` が積んだ色と寸法をポップする。 |
| `bool opcionMenu(const char * texto,ImTextureID icono=ImTextureID_Invalid,const char * atajo=nullptr,bool marcada=false,bool habilitada=true)` | アイコンまたはチェックマーク、テキスト、右側のグレーのピルに入ったショートカットからなるメニュー項目を描画し、無効な場合は薄く表示する。有効な状態で選択されると `true` を返す。 |
| `bool botonPrincipal(const char * texto,const ImVec2 & tamano)` | アクセントカラーの背景と白いテキストのボタンを描画する。幅が 0 の場合は利用可能な幅全体を占める。押されたときに `true` を返す。 |
| `bool filaMenu(const char * id,ImTextureID icono,const char * titulo,const char * descripcion)` | アイコン、タイトル、グレーの説明、右側の矢印を持つ、幅いっぱいの開始メニューの大きな行を描画する。押されると `true` を返す。 |
| `bool tarjetaOpcion(const char * id,const ImVec2 & tamano,const char * titulo,const char * texto,bool elegida,ImTextureID imagen=ImTextureID_Invalid)` | 上半分の画像領域、太字のタイトル、折り返したテキストを持つ選択カードを描画する。選択されたものにはアクセントの枠とチェックマークが付く。押されたときに `true` を返す。 |
| `ImU32 colorNivel(Nivel nivel)` | レベル記号の色を返す。情報は青灰色、警告は琥珀色、エラーは赤である。 |
| `void simboloNivel(ImDrawList * lista,const ImVec2 & centro,Nivel nivel,float radio)` | `lista` に、レベルの色の円とその中央に配置した文字（`i`、`!`、または `x`）を描画する。 |
| `ImU32 colorTextoNivel(Nivel nivel)` | メッセージのレベルに応じたテキスト色を返す。エラーには赤みがかった色調、警告には琥珀色（ダークテーマとライトテーマで異なる）、情報には通常の色を使う。 |
| `int filtrosNivel(const char * id,const int * cantidades,const bool * activos)` | 隣接した 3 つのボタン（情報、警告、エラー）を、その記号と `cantidades` の件数とともに描画し、非アクティブなものは薄く表示する。押されたもののインデックスを返し、なければ -1 を返す。 |
| `void insigniaCantidad(ImDrawList * lista,float derecha,float centroY,int cantidad)` | `lista` に数値 `cantidad` を表示する角丸のバッジを描画する。`derecha` で右揃えし、`centroY` で垂直方向に中央揃えする。 |

### [`GUI/Widgets/Widgets.cpp`](../../FunshiEngineGL/src/GUI/Widgets/Widgets.cpp)

#### `struct Widgets::(無名)::Colores`

コンポーネントのボックスが使用する `ImU32` に変換済みの色。本体、ヘッダー、カーソル下のヘッダー、枠線、テキスト、薄いテキストを持つ。

#### `struct Widgets::(無名)::EstadoCaja`

ボックスのスタックにある開いたボックスの状態。描画リストを 2 つのチャンネル（内容と背景）に分ける分割器、開始位置、右端、ヘッダーの終わり、開いているかどうか、下まで伸びるかどうか、閉じるときに復元する作業領域の境界を持つ。

#### `struct Widgets::comenzarEstilo::Par`

ImGui の色の役割と、それに対してプッシュするパレットの色を関連付ける `comenzarEstilo` のローカルなペア。

#### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `ImVec4 gris(float v)` | 3 つのチャンネルがすべて `v` に等しい不透明なグレーの `ImVec4` を返す。 |
| `bool temaOscuro()` | 現在のテーマがダークかどうか、すなわち ImGui のテキスト色の輝度が 0.5 を超えるかどうかを示す。 |
| `Colores colores()` | 現在の `Paleta` と ImGui のスタイルのテキスト色から、ボックスの `Colores` を構築する。 |
| `bool temaEnGrises()` | 色 `CheckMark` のチャンネルが実質的に等しいかを確認し、テーマが白黒かどうかを示す。 |
| `float redondeo()` | ボックスの角丸の半径（スケーリングした 4 ピクセル）を返す。 |
| `float margenCaja()` | ボックスの内側の左右マージン（スケーリングした 8 ピクセル）を返す。 |
| `float margenArribaCaja()` | ボックスのヘッダーと内容の間のマージン（スケーリングした 5 ピクセル）を返す。 |
| `Edicion edicionDeArrastre(ImGuiID id,bool cambio)` | ImGui のフィールドではないコントロール（軸のチップ）の `Edicion` を構築する。`id` で状態ストレージに変更をマークし、編集のグローバルカウンターを増やし、ドラッグ中に変更があった場合は非アクティブになったときに `termino` を報告する。 |
| `Edicion edicionDelItem(bool cambio)` | ImGui の最後のアイテムの `Edicion` を構築する。`cambio` があればグローバルカウンターを増やし、`empezo` を `IsItemActivated` から、`termino` を `IsItemDeactivatedAfterEdit` から取得する。 |

### [`GUI/Widgets/WidgetsModales.cpp`](../../FunshiEngineGL/src/GUI/Widgets/WidgetsModales.cpp)

#### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `bool esTemaOscuro()` | ImGui のテキスト色の輝度に基づき、現在のテーマがダークかどうかを示す。 |
| `Edicion edicionControl(bool cambio)` | ImGui の最後のアイテムの `Edicion` を構築し、変更があれば `notificarEdicion` を呼び出す。 |

### [`GUI/Widgets/WidgetsPanel.cpp`](../../FunshiEngineGL/src/GUI/Widgets/WidgetsPanel.cpp)

#### `struct Widgets::(無名)::EstiloGuardado`

`comenzarEstiloPestanas` が ImGui のスタックの外で変更し、`terminarEstiloPestanas` が復元するグローバルスタイルの値（ウィンドウメニューボタンの位置と閉じるボタンの最小幅）。

#### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `ImVec4 gris(float v,float a=1.0f)` | 3 つのチャンネルが `v` に等しく、不透明度が `a` のグレーの `ImVec4` を返す。 |
| `ImVec4 acento(float alfa)` | テーマのアクセントカラー（`CheckMark` の色）を不透明度 `alfa` で返す。 |
| `ImU32 u32(const ImVec4 & c)` | スタイルのグローバルアルファを適用して `ImVec4` を `ImU32` に変換する。 |
| `float redondeoControl()` | パネルのコントロールの角丸の半径（スケーリングした 3 ピクセル）を返す。 |
| `float anchoSegmento(const Segmento & s)` | テキストとアイコン、枠のパディングに応じてセグメントの幅を計算する。テキストのないセグメントの幅は最小でも行の高さにスケールした 6 ピクセルを加えたものになる。 |
| `template<typename Activo> int dibujarSegmentos(const char * id,const Segmento * segmentos,int cantidad,Activo && activo)` | 透明なボタン、`activo(i)` がマークするものにはアクセントカラーの背景、アイコン、テキスト、ツールチップ、共通の枠線を持つ、隣接したセグメントの行を描画する。押されたセグメントのインデックスを返し、なければ -1 を返す。 |
