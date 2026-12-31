# API リファレンス — UI

[Español](UI.md) · [English](UI.en.md) · [Português](UI.pt.md) · [Русский](UI.ru.md) · [Deutsch](UI.de.md) · **日本語**

グラフィックスに依存しない純粋なロジックによるネイティブのゲームインターフェース（HUD）。ウィジェットの型、アンカーによるレイアウトを持つキャンバス、Canvas 要素のレイアウトと編集、および複数のポインタに対応したインタラクションシステムを含む。さらに、Kotlin で書かれたインターフェースからキャンバスを構築するランタイムも含む。

`FunshiEngineGL/src/` の各ファイルについて、そのクラス・構造体・共用体・列挙型を示し、各型の下にすべてのメンバー関数の表を置きます。型に属さない関数(フリー関数、名前空間レベルの関数、ファイル内部の関数)は各ファイルの末尾に示します。

## [`UI/EdicionRectUI.h`](../../FunshiEngineGL/src/UI/EdicionRectUI.h)

### `struct MarcoPantallaUI`

エディタのビュー内でゲーム画面が表示される枠。左上隅（`x`、`y`）と、画面ピクセルからビューピクセルへのスケールを持つ。

### `struct LadosAsaUI`

リサイズハンドルが各軸でドラッグする辺。-1 は開始側の辺（左または上）、1 は終了側の辺、0 はなしを表す。

### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `MarcoPantallaUI encuadrarPantalla(const RectUI & vista,float anchoPantalla,float altoPantalla,float margen)` | ビュー内に `anchoPantalla` × `altoPantalla` の画面を表示する最大の枠を、縦横比を保ち、中央揃えで、周囲に `margen` ピクセルを空けて返す。寸法が正でない場合は、スケール 1 でビューの角を返す。 |
| `GeometriaUI moverRectUI(const GeometriaUI & inicial,float dx,float dy,float escala)` | スケールによって基準ピクセルに変換した画面ピクセル `dx`、`dy` だけ位置をずらした初期ジオメトリーを返す。有限でない移動量は無視する。 |
| `GeometriaUI redimensionarRectUI(const GeometriaUI & inicial,const RectUI & rectInicial,LadosAsaUI lados,float dx,float dy,float escala,float minimo=1.0f)` | 初期状態からハンドルの辺を `dx`、`dy` ピクセルドラッグした結果のジオメトリーを、反対側の辺を固定し、辺が `minimo` ピクセルを下回らないようにして返す。 |
| `GeometriaUI moverPivoteUI(const GeometriaUI & inicial,const RectUI & rectInicial,const RectUI & padre,float px,float py,float escala)` | ピボットを画面上の点（`px`、`py`）に移動し（矩形内に制限する）、矩形が動かないよう位置を調整したジオメトリーを返す。 |

## [`UI/EdicionRectUI.cpp`](../../FunshiEngineGL/src/UI/EdicionRectUI.cpp)

### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `float valida(float escala)` | 受け取ったスケールが有限かつ正であればそれを返し、そうでなければ 1 を返す。 |
| `float fraccion(float v)` | [0, 1] に制限した値を返す。有限でない場合は 0 を返す。 |
| `void redimensionarEje(float largoInicial,int lado,float delta,float escala,float minimo,float pivote,float * tamano,float * posicion)` | 1 つの軸について、`lado`（-1 始端、1 終端）で示される辺のドラッグを適用する。基準ピクセル単位の増分を最小値を下回らないようにサイズに加え、反対側の辺が動かないようピボットに応じて位置をずらす。`lado` が 0 の場合や増分が有限でない場合は何もしない。 |
| `void pivoteEje(float inicio,float largo,float padreInicio,float padreLargo,float anclaMin,float anclaMax,float punto,float escala,float * pivote,float * posicion)` | 1 つの軸について、ピボット（矩形内の点の割合を制限したもの）と、そのピボットと親のアンカーで矩形の始点を同じ位置に保つ位置を計算する。長さが 0 の場合や点が有限でない場合は何もしない。 |

## [`UI/EntradaUI.h`](../../FunshiEngineGL/src/UI/EntradaUI.h)

### `struct PunteroUI`

画面ピクセル単位の個々のポインタ（マウスまたは指）。id、位置、押されているかどうか、このフレームで押されたかどうかを持つ。

### `struct EntradaUI`

`SistemaUI` が消費する 1 フレームのポインタ入力。単一ポインタの位置、左ボタンの押下状態、クリックのエッジに加え、任意の同時ポインタのリストを持つ。リストが空でない場合はリストのみが評価される。

## [`UI/EstiloWidgetUI.h`](../../FunshiEngineGL/src/UI/EstiloWidgetUI.h)

### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `inline ColorUI fondoBoton(const WidgetUI & widget,bool sobre,bool pulsado)` | 状態に応じたボタンの背景色を返す。操作不可の場合は 60 % に減光した色、状態色を使う場合は `colorPulsado` または `colorSobre`、マウスが重なっている場合は 0.25 明るくした色である。 |

## [`UI/KotlinUI/MotorInterfazKotlin.h`](../../FunshiEngineGL/src/UI/KotlinUI/MotorInterfazKotlin.h)

### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `bool sincronizarCapa(CapaInterfaz & capa,EstadoInterfazCompartido & estadoCompartido,float anchoPantalla,float altoPantalla)` | Kotlin 型のレイヤーについて、インスタンスが存在しない場合やソースが変わった場合はロードまたは再ロードし、画面サイズと JSON の共有状態を伴って `sincronizarSiSucio` を呼び出し、返されたウィジェットをレイヤーのネイティブキャンバスに適用し、状態の変更を収集する。レイヤーが Kotlin でない場合、ロードできない場合、例外が投げられた場合、またはエンジンが JVM をサポートしない場合は `false` を返す。 |
| `bool despacharEvento(CapaInterfaz & capa,EstadoInterfazCompartido & estadoCompartido,const std::string & idWidget,const std::string & tipoEvento)` | ウィジェット `idWidget` のイベント `tipoEvento` をレイヤーの Kotlin インスタンスに渡し、状態の変更を収集する。インターフェースがそれを処理した場合は `true` を返し、インスタンスがない場合、id が空の場合、例外が送出された場合、または JVM のサポートがない場合は `false` を返す。 |
| `void destruirInstancia(std::uint64_t handle)` | そのハンドルのインスタンスの JNI 参照を解放し、レジストリから取り除く。ハンドルが 0 の場合、未知の場合、または JVM のサポートがない場合は何もしない。 |
| `void limpiarTodas()` | 登録されたすべての Kotlin UI インスタンスを解放し、レジストリを空にする。 |

## [`UI/KotlinUI/MotorInterfazKotlin.cpp`](../../FunshiEngineGL/src/UI/KotlinUI/MotorInterfazKotlin.cpp)

### `struct MotorInterfazKotlin::(無名)::InstanciaKotlinUI`

JVM に読み込まれた Kotlin インターフェースのインスタンス。オブジェクト、そのローダー、そのクラスへのグローバル参照、メソッド `sincronizarSiSucio`、`despacharEvento`、`extraerCambiosEstadoJson` の id、ソースのパス、更新日時、クラス名を持つ。

### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `bool aplicarJsonWidgetsALienzo(const std::string & jsonWidgets,LienzoUI & lienzo)` | ウィジェット（id、0 から 3 の種類、アンカー、位置、サイズ、色、テキスト、asset に対して解決したテクスチャ、テキストサイズ、表示、配置、行の折り返し）の JSON 配列を解釈し、それでキャンバスを置き換える。JSON が配列でない場合、または解釈できない場合は `false` を返す。 |
| `std::unordered_map<std::uint64_t,InstanciaKotlinUI> & instancias()` | ハンドルでインデックス付けされた Kotlin UI インスタンスの静的マップを返す。 |
| `std::atomic<std::uint64_t> & siguienteHandle()` | 1 から始まる、インスタンス handle 用の静的なアトミックカウンタを返す。 |
| `std::string mtimeDe(const std::string & ruta)` | ファイルの最終更新日時をテキストとして返す。読み取れない場合は空文字列を返す。 |
| `std::string leerLog(const std::string & ruta)` | 指定したテキストファイルの内容全体を返す。 |
| `void liberarInstanciaInterna(InstanciaKotlinUI & inst)` | JNI 環境がある場合、インスタンスのオブジェクト、ローダー、クラスの JNI グローバル参照を削除し、インスタンスを空にする。 |
| `bool compilarYCargarInterfaz(CapaInterfaz & capa)` | `.class` がない場合やソースより古い場合はレイヤーの Kotlin ファイルを `kotlinc` でコンパイルし、JVM を起動し、`Cargador` でクラスを読み込み、それが `InterfazKotlin` を継承していることを確認して、インスタンス化し新しいハンドルで登録する（レイヤーの以前のインスタンスは破棄する）。何らかの問題があれば `false` を返し、`errorKotlinRuntime` に理由を残す。 |
| `void drenarCambiosEstado(JNIEnv * env,const InstanciaKotlinUI & inst,EstadoInterfazCompartido & estado)` | インスタンスの `extraerCambiosEstadoJson` を呼び出し、テキストが返されれば共有状態に適用する。Java の例外は破棄する。 |

## [`UI/LayoutCanvas.h`](../../FunshiEngineGL/src/UI/LayoutCanvas.h)

### `struct GeometriaUI`

親の矩形に対する Canvas 要素のジオメトリ。最小・最大アンカー（0 から 1 の割合）、ピボット、ピボットの位置、基準解像度のピクセル単位のサイズを持つ。ある軸でアンカーが異なる場合、要素は伸縮し、サイズはその区間に加算される。

### `enum ModoEscaladoUI`

Canvas が基準解像度を画面に適応させる方法：`PixelesConstantes`（固定係数）または `EscalarConPantalla`（画面サイズに追従）。

### `struct EscaladoCanvas`

Canvas のスケーリングパラメータ。モード、基準解像度（デフォルトは 1920x1080）、幅と高さのどちらに追従するかのブレンド、固定係数を持つ。

| 関数 | 説明 |
|---|---|
| `float factor(float anchoPantalla,float altoPantalla) const` | 基準ピクセルを画面ピクセルに変換する係数を返す。一定モードでは固定係数、そうでなければ基準に対する幅と高さの比の間を `mezcla` に従って対数補間した値である。無効な値に対しては 1 を返す。 |

### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `RectUI resolverRectUI(const GeometriaUI & geometria,const RectUI & padre,float escala)` | `padre` 内における要素の画面上の矩形を返す。基準ピクセルを `escala`（正または有限でない場合は 1）で変換する。幅と高さは負にならない。 |

## [`UI/LayoutCanvas.cpp`](../../FunshiEngineGL/src/UI/LayoutCanvas.cpp)

### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `float finito(float v,float porDefecto)` | `v` が有限数であればそれを返す。NaN または無限大の場合は `porDefecto` を返す。 |
| `float fraccion(float v)` | `v` を区間 [0, 1] に制限して返す。有限でない値は 0 とみなす。 |
| `void resolverEje(float padreInicio,float padreLargo,float anclaMin,float anclaMax,float pivote,float posicion,float tamano,float escala,float * inicio,float * largo)` | 1 つの軸について要素の開始位置と長さを計算する。長さはアンカー間の区間にスケーリングしたサイズを加えたもの（負にはならない）であり、開始位置はその区間上のピボットの基準点にスケーリングした位置を加え、長さのピボット割合を引いたものである。 |

## [`UI/LienzoUI.h`](../../FunshiEngineGL/src/UI/LienzoUI.h)

### `class LienzoUI`

ネイティブのゲームインターフェースのキャンバス。`WidgetUI` の順序付きリスト（最後のものが上に描画される）と、それぞれについて計算された画面上の矩形を持つ。画面サイズまたはリビジョン番号を持つリストが変わったときのみレイアウトを再計算する。

| 関数 | 説明 |
|---|---|
| `static RectUI colocar(AnclaUI ancla,const Vec2UI & desplazamiento,const Vec2UI & tamano,float anchoPantalla,float altoPantalla)` | ウィジェットの矩形を返す。アンカー点はアンカーに対応する画面上の割合であり、そこにオフセットを加え、ウィジェットのサイズの同じ割合を差し引いて位置を揃える。 |
| `std::vector<WidgetUI> & widgets()` | 書き込みアクセス付きでウィジェットのリストを返す。この経路での変更はリビジョンをインクリメントしない。 |
| `const std::vector<WidgetUI> & widgets() const` | ウィジェットのリストを読み取り専用で返す。 |
| `std::size_t agregar(WidgetUI widget)` | ウィジェットをリストの末尾に追加し、リビジョンを増やし、そのインデックスを返す。 |
| `bool quitar(std::size_t indice)` | そのインデックスのウィジェットを取り除き、リビジョンを増やす。インデックスが存在しない場合は `false` を返す。 |
| `bool mover(std::size_t desde,std::size_t hasta)` | 重なり順において、ウィジェットを `desde` から位置 `hasta` に移動し、リビジョンを増やす。いずれかのインデックスが存在しない場合は `false` を返し、両者が等しい場合は変更せずに `true` を返す。 |
| `bool actualizar(std::size_t indice,const WidgetUI & widget)` | インデックスのウィジェットを置き換え、リビジョンを増やす。インデックスが存在しない場合は `false` を返す。 |
| `std::size_t indiceDe(const std::string & id) const` | その id を持つ最初のウィジェットのインデックスを返す。id が空または存在しない場合は `kNoEncontrado` を返す。 |
| `bool existe(const std::string & id) const` | その id のウィジェットがある場合は `true` を返す。 |
| `std::string textoDe(const std::string & id) const` | その id のウィジェットのテキストのコピーを返す。存在しない場合は空文字列を返す。 |
| `bool visibleDe(const std::string & id) const` | その id のウィジェットが存在し表示されている場合は `true` を返す。 |
| `const std::vector<RectUI> & layout(float anchoPantalla,float altoPantalla)` | 指定した画面に対する各ウィジェットの矩形を `colocar` で計算し、リストの順序で返す。サイズもリビジョンも変わっていない場合は前回の結果を再利用する。 |
| `const std::vector<RectUI> & rectangulos() const` | 再計算せずに、直前に計算したレイアウトの矩形を返す。 |
| `std::size_t revision() const` | リストのリビジョン番号を返す。これはキャンバスのメソッドによる変更ごとに変わる。 |

## [`UI/LienzoUI.cpp`](../../FunshiEngineGL/src/UI/LienzoUI.cpp)

### `struct (無名)::AnclajeUI`

`AnclaUI` に対応する画面の水平・垂直方向の割合。アンカーに揃えるウィジェットの点としても使用される。

### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `AnclajeUI anclajeDe(AnclaUI ancla)` | `AnclaUI` の 9 つの位置それぞれに対応する割合（各軸で 0、0.5 または 1）を返す。未知の値の場合は (0, 0) を返す。 |

## [`UI/SistemaUI.h`](../../FunshiEngineGL/src/UI/SistemaUI.h)

### `class SistemaUI`

各フレームにおける `LienzoUI` のウィジェットのインタラクション状態。どのウィジェットの上にポインタがあるか、どれが押されているかまたはクリックを受けたか、スライダー・チェックボックス・ドロップダウンの値を持つ。複数の同時ポインタを受け付け、残りを下位のレイヤーに渡すためにどのポインタを遮ったかを示す。OpenGL にも ImGui にも依存しない。

| 関数 | 説明 |
|---|---|
| `void actualizar(const LienzoUI & lienzo,const EntradaUI & entrada)` | キャンバスの値からウィジェットごとの状態をリセットし、各ポインタ（または単一ポインタ）を評価する。ドラッグ中のスライダーのキャプチャを維持し、開いているドロップダウンのリストを優先し、上から下へヒットテストを行って、ハイライト、押下、クリック、スライダーの値、チェックボックス、ドロップダウンの開閉を更新する。キャンバスのレイアウトが計算済みである必要がある。 |
| `bool valorCambio(const std::string & id) const` | その id のコントロールの値がこのフレームでインタラクションによって変わった場合は `true` を返す。 |
| `float valorActual(const std::string & id,float porDefecto=0.0f) const` | その id のコントロールの現在の値を返す。存在しない場合は `porDefecto` を返す。 |
| `bool marcadoActual(const std::string & id,bool porDefecto=false) const` | その id のチェックボックスがチェックされているかどうかを返す。存在しない場合は `porDefecto` を返す。 |
| `int indiceSeleccionadoActual(const std::string & id,int porDefecto=0) const` | その id を持つドロップダウンの選択インデックスを返す。存在しない場合は `porDefecto` を返す。 |
| `bool desplegableAbierto(const std::string & id) const` | その id のドロップダウンが開いている場合は `true` を返す。 |
| `bool desplegableAbiertoIndice(std::size_t indice) const` | そのインデックスのドロップダウンが開いている場合は `true` を返す。インデックスが存在しない場合は `false` を返す。 |
| `int opcionSobreIndice(std::size_t indice) const` | そのインデックスのドロップダウンで、ポインターが上にある選択肢のインデックスを返す。ない場合やインデックスが存在しない場合は -1 を返す。 |
| `float valorDeslizadorIndice(std::size_t indice,float respaldo) const` | インデックスのスライダーの値を返す。インデックスが存在しない場合は `respaldo` を返す。 |
| `bool marcadoCasillaIndice(std::size_t indice,bool respaldo) const` | そのインデックスのチェックボックスがチェックされているかどうかを返す。インデックスが存在しない場合は `respaldo` を返す。 |
| `int seleccionDesplegableIndice(std::size_t indice,int respaldo) const` | インデックスのドロップダウンで選択されたインデックスを返す。インデックスが存在しない場合は `respaldo` を返す。 |
| `bool estaSobre(const std::string & id) const` | その id のウィジェットの上にポインターがある場合は `true` を返す。 |
| `bool sobreIndice(std::size_t indice) const` | ポインタがそのインデックスのウィジェット上にある場合は `true` を返す。インデックスが存在しない場合は `false` を返す。 |
| `bool estaPulsado(const std::string & id) const` | その id のウィジェットが押されたままである場合は `true` を返す。 |
| `bool pulsadoIndice(std::size_t indice) const` | そのインデックスのウィジェットが押され続けている場合に `true` を返す。インデックスが存在しない場合は `false` を返す。 |
| `bool hayAlgunPulsado() const` | キャンバスのいずれかのウィジェットがポインターで押さえられている場合に `true` を返す。 |
| `bool fuePulsado(const std::string & id) const` | その id のウィジェットが現在のフレームでクリックを受け取った場合は `true` を返す。 |
| `bool hayInteractivoSobre() const` | いずれかのポインターがインタラクティブなウィジェットの上にある場合に `true` を返す。 |
| `bool ratonTapado() const` | いずれかのポインターがインタラクティブなウィジェットまたはマウスをブロックするウィジェットの上にあり、ゲームがそのクリックを使うべきでない場合に `true` を返す。 |
| `const std::string & interactivoSobre() const` | ポインターが上にある最初のインタラクティブなウィジェットの id を返す。ない場合は空文字列を返す。 |
| `std::string idPulsado() const` | 現在のフレームでクリックを受け取った最初のウィジェットの id を返す。ない場合は空文字列を返す。 |
| `std::vector<std::string> idsPulsados() const` | 現在のフレームでクリックを受け取ったすべてのウィジェットの id を返す。 |
| `EntradaUI filtrarNoTapados(const EntradaUI & entrada) const` | このシステムが最後の `actualizar` で遮ったポインターを除いた入力のコピーを返す。ポインターが 1 つの場合、遮られていれば画面外で押下なしの入力を、そうでなければ変更なしの入力を返す。 |
| `void limpiarClics()` | すべてのウィジェットで、現在のフレームのクリックおよび値変更のエッジを消去する。 |
| `std::size_t indiceDeEstado(const std::string & id) const` | 直近の `actualizar` の id に基づき、その id を持つウィジェットの位置を返す。id が空または存在しない場合は `LienzoUI::kNoEncontrado` を返す。 |

### `struct SistemaUI::Estado`

キャンバスのリスト内と同じ位置にあるウィジェットのインタラクション状態。そのフレームでのハイライト、押下、クリック、値の変更、値、チェック状態、選択されたインデックス、ドロップダウンが開いているかどうか、ポインタが上にある選択肢を持つ。

## [`UI/SistemaUI.cpp`](../../FunshiEngineGL/src/UI/SistemaUI.cpp)

### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `float cuantizarValor(float valor,float vmin,float vmax,float paso)` | 値を範囲 [`vmin`, `vmax`] に制限し（逆転している場合は入れ替える）、`paso` が正であれば、最小値から数えて最も近い刻み幅の倍数に丸める。 |
| `float altoItemDesplegable(const RectUI & rect)` | ドロップダウンの各選択肢の高さを返す。ウィジェットの高さで、最小は 24 ピクセルである。 |
| `RectUI rectOpcionDesplegable(const RectUI & rect,std::size_t idx)` | ウィジェットの下に積み重ねられた、ドロップダウンのリストの選択肢 `idx` の矩形を返す。 |

## [`UI/TiposUI.h`](../../FunshiEngineGL/src/UI/TiposUI.h)

### `enum TipoWidgetUI`

ネイティブ HUD のウィジェットの種類で、数値がシリアライズされる：`Panel`、`Etiqueta`、`Imagen`、`Boton`、`Deslizador`、`Casilla`、`Desplegable`。

### `enum AnclaUI`

ウィジェットがアンカーされる画面上の点で、9 つの位置（3 行 × 3 列、`ArribaIzquierda` から `AbajoDerecha` まで）から選ぶ。数値がシリアライズされる。

### `enum AlineacionTextoUI`

ウィジェット内のテキストの水平配置：`Izquierda`、`Centro` または `Derecha`。

### `struct Vec2UI`

ネイティブインターフェースモジュールが使用するピクセル単位の 2 成分ベクトル。

### `struct ColorUI`

成分が 0 から 1 の RGBA カラー（デフォルトは不透明な白）。

### `struct RectUI`

左上隅、幅、高さで定義される画面ピクセル単位の矩形。

| 関数 | 説明 |
|---|---|
| `bool contiene(float px,float py) const` | 点が境界を含めて矩形の内側にある場合は `true` を返す。 |

### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `inline bool widgetEsInteractivo(TipoWidgetUI tipo)` | クリックまたはドラッグを受け取る種類、すなわち `Boton`、`Deslizador`、`Casilla`、`Desplegable` に対して `true` を返す。 |

## [`UI/WidgetUI.h`](../../FunshiEngineGL/src/UI/WidgetUI.h)

### `struct WidgetUI`

シリアライズされ描画される HUD のウィジェットのフラットなデータ。スクリプト用の id、種類、アンカー、オフセットとサイズ、色、テキストとその書式、テクスチャ、表示、マウスのブロックとインタラクティブ性、状態の色、スライダー・チェックボックス・ドロップダウン固有のフィールドを持つ。
