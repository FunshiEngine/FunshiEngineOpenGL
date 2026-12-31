# API リファレンス — Configuracion

[Español](Configuracion.md) · [English](Configuracion.en.md) · [Português](Configuracion.pt.md) · [Русский](Configuracion.ru.md) · [Deutsch](Configuracion.de.md) · **日本語**

エディターの永続的な設定とディスク上のプロジェクト管理。データのルート `FunshiEngine-DATA` と各プロジェクトのパスを解決し、全体設定とプロジェクト設定（外観、キーボードショートカット、パフォーマンス、テーマ、拡張子ごとの外部アプリケーション）を JSON で読み書きし、プロジェクトのレジストリ、`.fnep` ファイル、プロジェクトのインポート、および他のツールのためのエンジンの場所の公開を管理する。

`FunshiEngineGL/src/` の各ファイルについて、そのクラス・構造体・共用体・列挙型を示し、各型の下にすべてのメンバー関数の表を置きます。型に属さない関数(フリー関数、名前空間レベルの関数、ファイル内部の関数)は各ファイルの末尾に示します。

## [`Configuracion/Apariencia.h`](../../FunshiEngineGL/src/Configuracion/Apariencia.h)

### `enum RolTema`

ユーザーがカスタマイズできるインターフェースの色の役割の列挙型：`FondoVentana`、`FondoPanel`、`FondoPopup`、`Texto`、`TextoAtenuado`、`Borde`、`BarraMenu`、`BarraTitulo`、`Campo`。`Count` は役割の数を示し、`Apariencia::roles` のサイズを定める。

### `enum RolEstado`

インターフェースの状態色の列挙型：`Error`、`Aviso`、`Exito`、`Atenuado`。`Count` はその数を与え、`Apariencia::estados` のインデックスとなる。

### `enum SkyboxPreset`

ビューポートのスカイボックスの手続き的プリセットの列挙型：`Personalizado`（ユーザーが定義した背景色を使用）、`DiaDespejado`、`Atardecer`、`NocheEstrellada`、`Nublado`、`Estudio`。整数値が設定に永続化される。

### `struct ColorOpcional`

カスタマイズされている場合とされていない場合がある RGBA カラー。`personalizado` が偽のとき `rgba` の値は無視され、利用側はテーマの色を使用する。`Apariencia` の役割、状態、ハイライト、マーカーが使用する。

| 関数 | 説明 |
|---|---|
| `void fijar(float r,float g,float b,float a=1.0f)` | 色をカスタムとしてマークし、成分 `r`、`g`、`b`、`a`（デフォルトのアルファは 1）を割り当てる。 |
| `void restablecer()` | 色を初期状態、すなわちカスタムなしで RGBA (0, 0, 0, 1) に戻す。 |

### `struct Apariencia`

エディタの外観プロファイル。ライトまたはダークのテーマ、白黒モード、アクセントカラー、ビューポートの空の色またはスカイボックスのプリセット、床のぼかし半径、コライダーのワイヤーフレームの色、および役割・状態・ハイライト・ライトとカメラのマーカーごとのカスタマイズ可能な色を持つ。全般設定に保存され、`AparienciaUtil` を通じて ImGui のテーマとビューポートの描画が利用する。

| 関数 | 説明 |
|---|---|
| `ColorOpcional & rol(RolTema r)` | ロール `r` のカスタマイズ可能な色への変更可能な参照を返す。 |
| `const ColorOpcional & rol(RolTema r) const` | ロール `r` のカスタマイズ可能な色への定数参照を返す。 |
| `ColorOpcional & estado(RolEstado e)` | 状態 `e` の色への変更可能な参照を返す。 |
| `const ColorOpcional & estado(RolEstado e) const` | 状態 `e` の色への const 参照を返す。 |
| `void restablecer()` | プロファイル全体を `Apariencia` のデフォルト値に戻す。 |

### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `inline bool operator ==(const ColorOpcional & a,const ColorOpcional & b)` | 2 つの `ColorOpcional` を比較する。両方ともカスタムでない場合、または両方ともカスタムで 4 つの成分がすべて同一の場合に等しいとする。 |
| `inline bool operator !=(const ColorOpcional & a,const ColorOpcional & b)` | 2 つの `ColorOpcional` 間の `operator==` の否定を返す。 |
| `inline bool operator ==(const Apariencia & a,const Apariencia & b)` | 2 つの外観プロファイルをフィールドごとに比較する。アクセント、背景、コライダーの色、ロール、状態、テーマのフラグ、スカイボックスのプリセット、ぼかし半径、ハイライト、マーカーである。 |
| `inline bool operator !=(const Apariencia & a,const Apariencia & b)` | 2 つの `Apariencia` 間の `operator==` の否定を返す。 |
| `inline float luminancia(float r,float g,float b)` | 係数 0.2126、0.7152、0.0722 を使って RGB 色の線形輝度を返す。 |
| `inline void aGris(const float in[3],float out[3])` | 色 `in` をグレーに変換し、その輝度を `out` の 3 成分に書き込む。 |
| `inline bool esSkyboxPresetValido(int valor)` | `valor` が有効なスカイボックスプリセットの範囲内にある場合は `true` を返す。 |
| `inline SkyboxPreset skyboxPresetDesdeEntero(int valor)` | 整数を `SkyboxPreset` に変換する。値が範囲外の場合は `Personalizado` を返す。 |
| `inline const char * claveSkyboxPreset(SkyboxPreset p)` | シリアライズ時に使用される、スカイボックスプリセットのテキストキー（`"personalizado"`、`"dia_despejado"`、`"atardecer"`、`"noche_estrellada"`、`"nublado"` または `"estudio"`）を返す。 |
| `inline SkyboxPreset skyboxPresetDesdeClave(const char * clave)` | テキストキーを `SkyboxPreset` に変換する。キーが null の場合や認識されない場合は `Personalizado` を返す。 |
| `inline SkyboxPreset skyboxPresetEfectivo(const Apariencia & ap)` | 実際に適用される skybox のプリセットを返す。白黒モードが有効な場合は `Personalizado`、それ以外は検証済みの保存されたプリセットを返す。 |
| `inline void fondoEfectivoSuperior(const Apariencia & ap,float out[3])` | 空の上部の色を `out` に書き込む。白黒モードではテーマに応じて白または黒、そうでなければアクティブなプリセットの固定色、プリセットが `Personalizado` の場合は `fondoSuperior` である。 |
| `inline void fondoEfectivoInferior(const Apariencia & ap,float out[3])` | 空の下部の色を `out` に書き込む。白黒モードではテーマに応じて白または黒、そうでなければアクティブなプリセットの固定色、プリセットが `Personalizado` の場合は `fondoInferior` である。 |
| `inline void fondoEfectivo(const Apariencia & ap,float out[3])` | 空の上側と下側の実効色の平均を `out` に書き込む。単一の背景色として使われる。 |
| `inline void colorColliderEfectivo(const Apariencia & ap,bool colorPersonalizado,const float colorPropio[4],float out[4])` | コライダーのワイヤーフレームの色を `out` に書き込む。`colorPersonalizado` が真で `colorPropio` が null でなければそれを使い、そうでなければプロファイルのグローバルな色を使う。白黒モードではアルファを保持したまま RGB を黒（ライトテーマ）または白（ダークテーマ）に強制する。 |
| `inline void colorColliderEfectivo(const Apariencia & ap,float out[4])` | コンポーネント独自の色を使わずに、コライダーのワイヤーフレームのグローバルな色を `out` に書き込む。 |
| `inline void grillaEfectiva(const Apariencia & ap,const float componente[3],float out[3])` | グリッドの色を `out` に書き込む。受け取った `componente`、または白黒モードではライトテーマで黒、ダークテーマで白となる。 |
| `inline void ejeContraste(const float base[3],const float grilla[3],float out[3])` | 軸の色を、その輝度がグリッドの輝度と少なくとも `kContrasteEjeMin` だけ異なるように、`base` を暗くまたは明るくスケーリングして調整する（係数は最大 3、成分は 1 に切り詰める）。すでに十分なコントラストがある場合やベースが黒の場合は、`base` を変更せずにコピーする。 |
| `inline const char * claveRolTema(RolTema r)` | テーマロールの JSON キー（例えば `"fondoVentana"` や `"texto"`）を返す。`Count` に対しては空文字列を返す。 |
| `inline const char * claveRolEstado(RolEstado e)` | 状態ロールの JSON キー（`"error"`、`"aviso"`、`"exito"` または `"atenuado"`）を返す。`Count` に対しては空文字列を返す。 |
| `inline float luminanciaRelativa(const float c[3])` | WCAG に従って色の sRGB 相対輝度を計算する。各成分を [0, 1] に切り詰めて線形化し、係数 0.2126、0.7152、0.0722 を適用する。 |
| `inline float contraste(const float a[3],const float b[3])` | 2 色間の WCAG コントラスト比 `(L1 + 0.05) / (L2 + 0.05)` を返す。L1 は大きい方の相対輝度である。結果は 1 から 21 の間になる。 |
| `inline void resaltadoEfectivo(const Apariencia & ap,float out[3])` | 選択ハイライトの色を `out` に書き込む。`resaltado` のカスタム色を使い、カスタムでない場合はアクセントを使う。白黒モードでは、ライトテーマで黒、ダークテーマで白を使う。 |
| `inline void marcadorEfectivo(const Apariencia & ap,const ColorOpcional & c,const float porDefecto[3],float out[3])` | ビューポートのマーカー（ライトまたはカメラ）の色を `out` に書き込む。`c` がカスタムであればその色を、そうでなければ `porDefecto` を使う。白黒モードでは輝度によってグレーに変換する。 |

## [`Configuracion/AppsPorExtension.h`](../../FunshiEngineGL/src/Configuracion/AppsPorExtension.h)

### `struct AppsPorExtension::detalle::Cache`

ディスクから読み込まれた拡張子 → アプリケーションのマップのメモリ内キャッシュ。パス、ファイルが存在したかどうか、その更新日時、マップ、エントリが有効かどうかを保存する。

### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `inline std::string rutaPorDefecto()` | 全体設定と同じフォルダにあるファイル `AppsPorExtension.json` のパスを返す。 |
| `inline std::string normalizarExtension(std::string ext)` | 拡張子を正規化する。両端の空白を除き、ピリオドがなければ先頭に付け、小文字にする。入力が空白のみだった場合は空文字列を返す。 |
| `inline std::string recortar(std::string s)` | 先頭と末尾の空白を除いた文字列を返す。 |
| `inline std::string nombreLegible(const std::string & comandoApp)` | インターフェースに表示するため、外部アプリケーションのコマンドのファイル名（パスの最後の要素）を返す。ファイルの要素がない場合はトリムしたコマンドを、コマンドが空の場合は空を返す。 |
| `inline std::mutex & mutexCache()` | アプリケーションマップのキャッシュへのアクセスを保護する静的 mutex を返す。 |
| `inline Cache & cache()` | アプリケーションマップのキャッシュの唯一の静的インスタンスを返す。 |
| `inline std::string resolverRuta(const std::string & ruta)` | `ruta` を返す。空の場合は `AppsPorExtension.json` のデフォルトパスを返す。 |
| `inline std::map<std::string,std::string> cargarSinCache(const std::string & ruta)` | キャッシュを使わずに `ruta` の JSON を読み込み、正規化した拡張子からコマンドへのマップを返す。エントリはキー `"apps"` の下でもルートでも受け付け、テキストでない値や空になる値は無視する。 |
| `inline std::map<std::string,std::string> leerTodos(const std::string & rutaArchivo={})` | 拡張子 → アプリケーションコマンドの完全なマップを返す。パス、ファイルの存在、更新日時が変わっていない場合はキャッシュを再利用し、そうでない場合はディスクから再読み込みする。キャッシュの mutex を取得する。 |
| `inline std::string obtener(const std::string & extension,const std::string & rutaArchivo={})` | （正規化した）`extension` に割り当てられた外部アプリケーションのコマンドを返す。ない場合は空文字列を返し、その場合ファイルはエンジンのテキストエディターで開かれる。 |
| `inline void guardarMapa(const std::map<std::string,std::string> & mapa,const std::string & rutaArchivo={})` | 正規化したマップを `ConfigPersistence::escribirJson` によって `{"version": 1, "apps": {...}}` 形式でディスクに書き込み、mutex の下でマップと新しい更新日時でキャッシュを更新する。 |
| `inline void establecer(const std::string & extension,const std::string & comandoApp,const std::string & rutaArchivo={})` | 指定した拡張子に `comandoApp` を割り当て、マップをディスクに保存する。コマンドが空になる場合はエントリを削除する。拡張子が空の場合は何もしない。 |
| `inline void quitar(const std::string & extension,const std::string & rutaArchivo={})` | 拡張子に割り当てられたアプリケーションを削除し、マップを保存する。空のコマンドを指定した `establecer` と同等である。 |
| `inline void invalidarCache()` | 次回の読み込みでファイルを読み直すよう、mutex の下でアプリケーションマップのキャッシュを空にする。 |

## [`Configuracion/AtajosTecladoEditor.h`](../../FunshiEngineGL/src/Configuracion/AtajosTecladoEditor.h)

### `enum AccionEditor`

キーボードショートカットに割り当てられるエディタのアクションの列挙型：カメラの移動、カーソルのキャプチャ、保存、元に戻す・やり直し、選択、インターフェースの表示・非表示、シミュレーションの制御、ギズモのモード、軸ガイド。`Total` はアクションの数を与え、組み合わせとメタデータの配列のインデックスとなる。

### `enum CategoriaAtajoEditor`

設定画面でエディタのショートカットがグループ化されるカテゴリの列挙型：`Navegacion`、`Edicion`、`Interfaz`、`Simulacion`、`Gizmo`。

### `struct CombinacionTecla`

アクションに割り当てられたキーの組み合わせ。プレフィックスなしの GLFW 形式のキーの正規名（例：`"W"`、`"SPACE"`、`"F5"`、`"D1"`）と、Ctrl・Shift・Alt の修飾キーを持つ。キーも修飾キーもない組み合わせは空である。

| 関数 | 説明 |
|---|---|
| `bool tieneModificadores() const` | 組み合わせが Ctrl、Shift、Alt の修飾キーを少なくとも 1 つ含む場合は `true` を返す。 |
| `bool vacia() const` | 組み合わせがキーも修飾キーも持たない場合、すなわちアクションが未割り当ての場合は `true` を返す。 |
| `bool operator ==(const CombinacionTecla & o) const` | 両方の組み合わせが同じキーと同じ修飾キーを持つ場合に `true` を返す。 |
| `bool operator !=(const CombinacionTecla & o) const` | 2 つの組み合わせ間の `operator==` の否定を返す。 |
| `std::string formatear() const` | 組み合わせの読みやすいテキスト（例えば `"Ctrl+Shift+S"`）を返す。数字キー `D0`–`D9` はその数字として表示し、修飾キーのみの組み合わせは末尾の `+` を省略し、空の組み合わせは `"Sin asignar"` を返す。 |

### `struct MetadatoAccionEditor`

エディタのアクションの静的メタデータ。JSON キー、インターフェース用のラベル、カテゴリ、デフォルトの組み合わせ、連続移動かどうか（修飾キーなしで、キーが押されている間評価される）、修飾キーのみで発火するかどうかを持つ。

### `class MapaAtajosEditor`

エディタのショートカットマップ。各 `AccionEditor` に対して `CombinacionTecla` を 1 つ保存し、GLFW のキー名とキーコードのテーブル、各アクションのメタデータ、3D および 2D プロジェクト用のデフォルト値、キーボードイベントとの一致判定、競合の検出を提供する。

| 関数 | 説明 |
|---|---|
| `MapaAtajosEditor()` | コンストラクタ。すべてのアクションを 3D モードのデフォルトの組み合わせで初期化する。 |
| `static inline const std::array<std::pair<const char *,int>,85> & tablaTeclas()` | 正規名から GLFW キーコードへの 85 組の静的テーブル（文字、数字 `D0`〜`D9`、記号、ナビゲーションキー、F1〜F12、テンキー、`LEFT_SHIFT`）を返す。 |
| `static inline std::string normalizarNombre(const std::string & raw)` | キー名を大文字にし、単独の数字をプレフィックス `D` 付きの正規形に変換する（例えば `"1"` → `"D1"`）。 |
| `static inline int codigoDeNombre(const std::string & nombre)` | 正規化されたキー名に対応する GLFW コードを返す。左右両方の Shift、Control、Alt も含む。名前が空の場合や認識できない場合は -1 を返す。 |
| `static inline std::string nombreDeCodigo(int codigo)` | 右側の修飾キーや Control、Alt を含め、GLFW キーコードの正規名を返す。コードがテーブルにない場合は空文字列を返す。 |
| `static inline bool esModificadorPuro(int codigo)` | GLFW のコードが修飾キー（左または右の Shift、Control、Alt、Super。コード 340〜347）に対応する場合は `true` を返す。 |
| `static inline const char * nombreCategoria(CategoriaAtajoEditor cat)` | ショートカットのカテゴリーの表示名を返す。`Gizmo` は `"Gizmo y guias"` と表示され、不明な値は `"General"` と表示される。 |
| `static inline const std::array<MetadatoAccionEditor,kTotalAccionesEditor> & metadatos()` | エディターのすべてのアクションのメタデータの静的テーブルを返す。JSON キー、ラベル、カテゴリー、デフォルトのキーの組み合わせ（例えばカメラは WASD、保存は Ctrl+S、シミュレーションは F5–F7）を含む。 |
| `static inline const MetadatoAccionEditor & metadato(AccionEditor accion)` | 指定したアクションのメタデータを返す。 |
| `static inline bool accionPorClaveJson(const std::string & clave,AccionEditor & out)` | JSON キーが `clave` に一致するアクションを探し、`out` に書き込む。存在しない場合は `false` を返す。 |
| `static inline MapaAtajosEditor porDefecto3D()` | 3D プロジェクト用のデフォルトのキーの組み合わせを持つマップを返す。 |
| `static inline MapaAtajosEditor porDefecto2D()` | 2D プロジェクト用のデフォルトのキーの組み合わせを持つマップを返す。前進と後退には Space と左 Shift を、上昇と下降には W と S を使う。 |
| `void restablecer(bool modo2D=false)` | すべてのアクションをデフォルトの組み合わせに戻す。`modo2D` が真の場合は 2D 版を使う。 |
| `void restablecerAccion(AccionEditor accion,bool modo2D=false)` | アクションをデフォルトの組み合わせに戻す。2D モードでは、カメラの前進/後退と上昇/下降のキーを入れ替える。 |
| `const CombinacionTecla & obtener(AccionEditor accion) const` | アクションに割り当てられたキーの組み合わせを返す。 |
| `void establecer(AccionEditor accion,CombinacionTecla combinacion)` | 制約を適用して組み合わせをアクションに割り当てる。修飾キーのみのアクションではキーを破棄し、キー名を正規化し、キーが認識できなければ割り当てを無視し、キーが空になれば修飾キーを消去し、連続移動では常に修飾キーを破棄する。 |
| `bool coincide(AccionEditor accion,int codigoGlfw,int modsGlfw) const` | GLFW イベントのキーコードと修飾子マスクがアクションの組み合わせと完全に一致する場合は `true` を返す。アクションにキーがない場合は `false` を返す。 |
| `bool coincideModificadores(AccionEditor accion,bool ctrl,bool shift,bool alt) const` | アクションが修飾キーのみに割り当てられていて、受け取った Ctrl、Shift、Alt の状態がそれらと完全に一致する場合は `true` を返す。 |
| `bool coincideModificadoresGlfw(AccionEditor accion,int modsGlfw) const` | `coincideModificadores` と同じだが、GLFW の修飾子マスク（`0x1` Shift、`0x2` Ctrl、`0x4` Alt）を受け取る。 |
| `bool coincideTecla(AccionEditor accion,int codigoGlfw) const` | GLFW のキーコードがアクションのキーと一致する場合は、修飾キーを比較せずに `true` を返す。連続移動のアクションに使用される。 |
| `std::vector<AccionEditor> conflictosPara(AccionEditor accion) const` | `accion` とまったく同じ組み合わせを持つ他のアクションを返す。アクションが割り当てられていない場合、リストは空になる。 |
| `bool operator ==(const MapaAtajosEditor & o) const` | 両方のマップがすべてのアクションについて同じキーの組み合わせを持つ場合に `true` を返す。 |
| `bool operator !=(const MapaAtajosEditor & o) const` | 2 つのショートカットマップ間の `operator==` の否定を返す。 |

### `struct GestorPerfilesAtajosEditor`

エディタのショートカットプロファイルのマネージャ。3D と 2D のグローバルプロファイル、名前付きのカスタムプロファイル、各プロジェクトへのプロファイルの割り当てを保持する。プロジェクトとその次元に応じてアクティブなマップを解決し、エディタの設定内に永続化される。

| 関数 | 説明 |
|---|---|
| `static inline bool esReservado(const std::string & id)` | 識別子が予約されている（空、`"__global_3d__"`、`"__global_2d__"` または `"__auto__"`）場合は `true` を返す。 |
| `void restablecer()` | グローバルプロファイルをデフォルト値に戻し、カスタムプロファイルとプロジェクトごとの割り当てを削除する。 |
| `const MapaAtajosEditor & resolverParaProyecto(const std::string & nombreProyecto,bool esProyecto2D) const` | プロジェクトに対応するショートカットマップを返す。割り当てられたプロファイルが存在すればそれを返し、有効な割り当てがない場合は `esProyecto2D` に応じてグローバルの 2D または 3D のものを返す。 |
| `std::string perfilAsignadoA(const std::string & nombreProyecto) const` | プロジェクトに割り当てられたプロファイルの識別子を返す。割り当てがない場合、自動の場合、または割り当てられたカスタムプロファイルが存在しない場合は空文字列を返す。 |
| `void asignarPerfilAProyecto(const std::string & nombreProyecto,const std::string & perfilId)` | プロファイルがグローバルまたは既存のカスタムのものであれば、プロジェクトに割り当てる。識別子が空または `"__auto__"` の場合は、自動プロファイルが使われるよう割り当てを削除する。 |
| `bool crearPerfil(const std::string & nombre,const MapaAtajosEditor & base)` | 指定した名前とベースマップでカスタムプロファイルを作成する。名前が予約済みの場合やすでに存在する場合は `false` を返す。 |
| `std::string crearOAsignarPerfilParaProyecto(const std::string & nombreProyecto,bool esProyecto2D)` | プロジェクトが `"Proyecto: <nombre>"` という名前の独自プロファイルを持つことを保証する。存在しない場合は現在解決されているマップのコピーとして作成し、それをプロジェクトに割り当てる。プロファイル名を返し、プロジェクト名が空の場合は空文字列を返す。 |
| `bool eliminarPerfil(const std::string & nombre)` | カスタムプロファイルを削除し、それを使っていたプロジェクトの割り当てを取り除く。名前が予約済みの場合や存在しない場合は `false` を返す。 |
| `MapaAtajosEditor * obtenerMutable(const std::string & perfilId)` | 指定したプロファイル（グローバルまたはカスタム）への変更可能なポインターを返す。存在しない場合は `nullptr` を返す。 |
| `const MapaAtajosEditor & obtener(const std::string & perfilId,bool fallback2D=false) const` | 指定したプロファイルを返す。存在しない場合は `fallback2D` に応じてグローバルの 2D または 3D プロファイルを返す。 |
| `void renombrarProyecto(const std::string & anterior,const std::string & nuevo)` | 名前変更されたプロジェクトのプロファイル割り当てを新しい名前へ移す。プロジェクトが自動プロファイル `"Proyecto: <anterior>"` を使っており、新しい名前が空いている場合は、そのプロファイルの名前も変更する。 |
| `void eliminarProyecto(const std::string & nombre)` | 指定したプロジェクトのプロファイル割り当てを削除する。 |
| `bool operator ==(const GestorPerfilesAtajosEditor & o) const` | 両方のマネージャーのグローバルプロファイル、カスタムプロファイル、割り当てが等しい場合に `true` を返す。 |
| `bool operator !=(const GestorPerfilesAtajosEditor & o) const` | 2 つのプロファイルマネージャー間の `operator==` の否定を返す。 |

## [`Configuracion/CamaraEdicion.h`](../../FunshiEngineGL/src/Configuracion/CamaraEdicion.h)

### `struct CamaraEdicion`

あるシーンに対するエディタのビューポートのフリーカメラの永続化された状態。設定済みかどうか、位置、クォータニオンによる回転、視野角、正射影のサイズ、投影の種類（0 透視、1 正射影）を持つ。プロジェクトの設定に保存される。

| 関数 | 説明 |
|---|---|
| `bool operator ==(const CamaraEdicion & o) const` | 両方のカメラの設定フラグ、位置、回転、視野角、正投影サイズ、投影が等しい場合に `true` を返す。 |
| `bool operator !=(const CamaraEdicion & o) const` | 2 つの `CamaraEdicion` 間の `operator==` の否定を返す。 |

### `struct EstadoEscenaEditor`

シーンに関連付けられたエディタの状態。アクティブなカメラの識別子（ない場合は -1）と編集用のフリーカメラを持つ。`ConfigPersistence::Proyecto` はシーンごとに 1 つ保存する。

| 関数 | 説明 |
|---|---|
| `bool operator ==(const EstadoEscenaEditor & o) const` | 両方の状態が同じアクティブカメラと同じ編集用カメラを持つ場合に `true` を返す。 |
| `bool operator !=(const EstadoEscenaEditor & o) const` | 2 つの `EstadoEscenaEditor` 間の `operator==` の否定を返す。 |

## [`Configuracion/ConfigPersistence.h`](../../FunshiEngineGL/src/Configuracion/ConfigPersistence.h)

### `class ConfigPersistence`

エディタの設定の JSON シリアライズ。`General`（グローバル設定）と `Proyecto`（プロジェクトごとの設定）の構造体を定義し、それらをディスクに読み書きする静的関数と、`Apariencia` と JSON の相互変換を提供する。

| 関数 | 説明 |
|---|---|
| `static void escribirJson(const std::string & ruta,const nlohmann::json & j)` | 親ディレクトリを作成し、JSON を `ruta` にアトミックに書き出す。内部関数 `escribirJson` に委譲する。 |
| `static nlohmann::json leerJson(const std::string & ruta)` | `ruta` の JSON を読み込む。ファイルがない場合や有効でない場合は空のオブジェクトを返す。 |
| `static General cargarGeneral(const std::string & ruta="")` | `ruta`、または空の場合は正規のパスから全般設定を読み込み、ファイルがないか無効な場合はデフォルト値で許容する。正規化された言語、感度、音量、スケール、外観、3D と 2D のショートカットマップ、カスタムプロファイル、プロジェクトごとの割り当て、mod を読み取る。`ultimoProyecto` がない場合はセクション `menu` も読み取る。 |
| `static void guardarGeneral(const General & g,const std::string & ruta="")` | 全般設定を JSON にシリアライズし（言語、感度、音量、スケール、外観、3D および 2D のショートカットマップ、カスタムプロファイル、プロジェクトごとの割り当て、mod）、`ruta` または正規パスにアトミックに書き込む。3D マップとしては、グローバル 3D がデフォルト値で `atajosEditor` がそうでない場合に `atajosEditor` を使う。 |
| `static Proyecto cargarProyecto(const std::string & nombreProyecto,const std::string & ruta="")` | `ruta` またはその正規パスからプロジェクト設定を読み込む。空で明示的なパスもない場合は `Memory/Configuracion.json` を試す。`editor` セクション（ギズモ、カメラ、シーン、次元、ウィンドウ）と mod を読み込み、欠けている項目にはデフォルト値を使う。 |
| `static void guardarProyecto(const Proyecto & p,const std::string & nombreProyecto,const std::string & ruta="")` | ディスク上の既存の JSON に対してプロジェクト設定を保存し、未知のキーを保持する。ベース状態なしの `guardarProyectoFusionado` と同等である。 |
| `static Proyecto guardarProyectoFusionado(const Proyecto & actual,const Proyecto * base,const std::string & nombreProyecto,const std::string & ruta="")` | ファイルの未知のキーを保持しつつプロジェクト設定を書き込む。ディスク上に存在し `base` が渡された場合、各フィールドは `base` と異なればローカルの値を、そうでなければディスクの値をとり、シーン、ウィンドウ、mod のマップはキーごとにマージされる。書き込まれた結果の設定を返す。 |
| `static nlohmann::json aparienciaToJson(const Apariencia & a)` | `Apariencia` を、テーマ、白黒、アクセント、空の上部と下部の色、skybox プリセットのキー、ぼかし半径、コライダーの色、およびカスタム色がある場合はそれらを持つオブジェクト `colores` を含む JSON に変換する。 |
| `static Apariencia jsonToApariencia(const nlohmann::json & j)` | 各フィールドを検証しながら JSON から `Apariencia` を構築する。`fondoSuperior` または `fondoInferior` がない場合はキー `fondo` を使い、空とコライダーの色を [0, 1] に制限し、プリセットをキーまたは整数として受け付け、`radioDifuminado` を許容範囲に制限して、カスタム色を読み込む。 |
| `static nlohmann::json coloresToJson(const Apariencia & a)` | 外観のカスタム色（ロール、状態、ハイライト、マーカー）のみを、そのキーでインデックス付けした JSON オブジェクトとして返す。 |
| `static void jsonAColores(const nlohmann::json & j,Apariencia & a)` | JSON オブジェクト `colores` から、ロール、状態、ハイライト、マーカーのカスタム色を読み込んで `a` に設定する。無効なエントリーは無視する。 |

### `struct ConfigPersistence::General`

`Configuraciones/Configuracion.json` に保存されるエディタのグローバル設定。最後に開いたプロジェクト、言語、カメラの感度、マスター音量、インターフェースのスケール、外観プロファイル、ショートカットとショートカットプロファイル、有効なエンジンの mod を持つ。

### `struct ConfigPersistence::Proyecto`

`Memory/ConfiguracionProyecto.json` に保存されるプロジェクトの設定。カメラウィンドウ、ギズモの操作と空間、開いているシーンのアクティブカメラと編集用カメラ、シーンごとの状態、2D/3D の次元、開いているパネル、プロジェクトで有効な mod を持つ。

## [`Configuracion/ConfigPersistence.cpp`](../../FunshiEngineGL/src/Configuracion/ConfigPersistence.cpp)

### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `int pidActualConfig()` | 一時ファイルの命名に使われる、現在のプロセスの識別子を返す（Windows では `_getpid`、それ以外では `getpid`）。 |
| `void escribirJson(const std::string & ruta,const nlohmann::json & j)` | 2 スペースのインデントで JSON をアトミックに書き出す。親ディレクトリを作成し、プロセスとシーケンスごとに一意な一時ファイルに書き込み、`ruta` の上に名前変更する。名前変更に失敗した場合は一時ファイルを削除して出力先に直接書き込む。一時ファイルを開けない場合は何も書き込まない。 |
| `nlohmann::json leerJson(const std::string & ruta)` | `ruta` の JSON を読み込んでパースする。ファイルが存在しない場合、内容がオブジェクトでない場合、またはパースに失敗した場合は空のオブジェクトを返す。パースに失敗した場合は診断の警告を記録する。 |
| `void leerCamaraEdicion(const nlohmann::json & ce,CamaraEdicion & out)` | JSON オブジェクト `camaraEdicion` から `out` を埋める。有限な数値のみを受け付け、位置は 3 成分、回転は 4 成分、視野角は 1 から 179、正投影サイズは 0.01 より大きく、投影は 0 または 1 である。位置が有効な場合にのみ、カメラを設定済みとしてマークする。 |
| `nlohmann::json camaraEdicionAJson(const CamaraEdicion & c)` | `CamaraEdicion` を、`posicion`、`rotacion`、`fov`、`orthoSize`、`proyeccion` を持つ JSON オブジェクトに変換する。 |
| `nlohmann::json colorAJson(const ColorOpcional & c)` | `ColorOpcional` を 4 つの数値からなる RGBA の JSON リストに変換する。 |
| `bool jsonAColor(const nlohmann::json & j,ColorOpcional & out)` | JSON の色 `[r,g,b]` または `[r,g,b,a]` を読み込み、各チャンネルを [0, 1] に制限して、カスタム色として `out` に設定する。3 つまたは 4 つの有限な数値のリストでない場合は `false` を返す。 |

## [`Configuracion/ConfigRendimiento.h`](../../FunshiEngineGL/src/Configuracion/ConfigRendimiento.h)

### `struct ConfigRendimiento`

`Memory/Rendimiento.json` に永続化されるプロジェクトのパフォーマンス設定。プロファイル、描画オプション、品質、シャドウ、物理を持つ。OpenGL にも GLFW にも依存しないため、エディタ、エクスポートされたゲーム、CLI が使用する。保存時にファイル内の未知のキーを保持し、`actual()` がグローバルインスタンスを公開する。

| 関数 | 説明 |
|---|---|
| `static const char * nombre(Perfil p)` | プロファイルの小文字の名前（`"bajo"`、`"medio"`、`"alto"`、または `"personalizado"`）を返す。 |
| `static bool perfilDesdeNombre(const std::string & n,Perfil & p)` | 名前 `n` を `Perfil` に変換して `p` に書き込む。名前が認識できない場合は `false` を返す。 |
| `static const char * nombre(AnimacionFueraDeCamara a)` | カメラ外アニメーションモードの小文字の名前（`"normal"`、`"reducir"`、または `"pausar"`）を返す。 |
| `static bool animacionDesdeNombre(const std::string & n,AnimacionFueraDeCamara & a)` | 名前 `n` を `AnimacionFueraDeCamara` のモードに変換し、`a` に書き込む。名前が認識されない場合は `false` を返す。 |
| `void aplicarPerfil(Perfil p)` | 定義済みのプロファイルを適用する。最小ピクセルサイズ、LOD のバイアス、距離によるパーティクル、カメラ外のアニメーション、シャドウの距離と解像度を調整し、フラスタムと距離によるカリング、インスタンシング、静的バッチ、LOD、シャドウキャッシュを有効にする。`Personalizado` ではプロファイルのみを変更する。物理は決して変更しない。 |
| `int validar()` | すべての値を有効な範囲に制限する。対象は距離、サイズ、LOD バイアス、インポスターの解像度（64〜512 の 2 のべき乗）、インポスターのビュー数（1、4、8、または 16）、シャドウの解像度（256〜8192 の 2 のべき乗）、物理の Hz とサブステップ、レイヤー数、およびソート済みで範囲内かつ重複のない `noChocan` のペアである。修正した値の数を返す。 |
| `nlohmann::json aJson() const` | 未知のキーが保持されるよう `original` のコピー上で設定を JSON にシリアライズし、バージョン、プロファイル、グループ `dibujado`、`calidad`、`sombras`、`fisica` を書き込む。 |
| `static ConfigRendimiento desdeJson(const nlohmann::json & j,std::string * error=nullptr)` | 既知の各キーをその型で読み取って JSON から設定を構築する。型が誤っている値は無視し、`error` が null でなければ最初の問題をそこに書き込む。JSON を `original` に保存し、最後に `validar()` を呼び出す。 |
| `static bool cargar(const std::string & ruta,ConfigRendimiento & salida,std::string * error=nullptr)` | `ruta` から設定を `salida` に読み込む。ファイルが存在しない場合はデフォルト値のままにして `true` を返す。開けない場合、または JSON が無効な場合は、`error` に理由を設定して `false` を返す。 |
| `bool guardar(const std::string & ruta,std::string * error=nullptr) const` | 親ディレクトリーを作成したうえで設定を `ruta` に書き込む。`.tmp` ファイルに書いてから出力先に名前を変更して上書きする。書き込みまたは置き換えに失敗した場合は `false` を返し、理由を `error` に格納する。 |
| `static ConfigRendimiento & actual()` | 実行中のエンジンが使用するパフォーマンス設定の静的なグローバルインスタンスを返す。 |

### `enum ConfigRendimiento::Perfil`

定義済みのパフォーマンスプロファイル：`Bajo`、`Medio`、`Alto` または `Personalizado`（値を手動で調整する）。

### `enum ConfigRendimiento::AnimacionFueraDeCamara`

カメラ外のオブジェクトのアニメーションの挙動：`Normal`（常に更新する）、`Reducir`（更新頻度を下げる）または `Pausar`。

### `struct ConfigRendimiento::Dibujado`

描画オプション。フラスタム、距離、最小ピクセルサイズによるカリング、背面カリング、オブジェクトのソート、インスタンシング、静的バッチ、オクルージョン、メッシュのクラスタ分割とその最小三角形数、フラスタムのマージン、常に読み込まれる近傍半径を持つ。

### `struct ConfigRendimiento::Calidad`

品質オプション。詳細度（LOD）とそのバイアスおよび自動生成、遠方メッシュ用のインポスターとそのしきい値・ビューごとの解像度・ビュー数、距離によるパーティクルの削減、カメラ外のアニメーションの挙動を持つ。

### `struct ConfigRendimiento::Sombras`

シャドウオプション。最大距離（0 は各ライトの距離を使用）、静的シャドウマップの再利用、マップの最大解像度を持つ。

### `struct ConfigRendimiento::Fisica`

物理オプション。Hz 単位のシミュレーション周波数、最大サブステップ数、補間、ボディのスリープ、y = -1 の不可視の床、大きな `MallaCollider` 用の簡略化された凸包、衝突レイヤーの名前（最大 32）、互いに衝突しないレイヤーのペアを持つ。

| 関数 | 説明 |
|---|---|
| `std::uint32_t mascaraCapa(int capa) const` | `capa` が衝突する相手レイヤーの 32 ビットマスクを返す。すべて有効な状態から始め、`noChocan` でそのレイヤーとペアを形成する各レイヤーのビットをオフにする。 |
| `bool chocan(int a,int b) const` | `noChocan` に基づき、レイヤー `a` と `b` が互いに衝突する場合は `true` を返す。 |
| `void fijarChocan(int a,int b,bool si)` | レイヤー `a` と `b` が衝突するかどうかを定義する。`noChocan` からそのペアを取り除き、`si` が偽であれば順序を揃えて再度追加する。 |

## [`Configuracion/DimensionProyecto.h`](../../FunshiEngineGL/src/Configuracion/DimensionProyecto.h)

### `enum DimensionProyecto`

作成時に選択されるプロジェクトの次元：`DosD`（値 2、正射影カメラを使う XY 平面）または `TresD`（値 3、奥行きのあるワールド）。JSON に永続化されるのは整数値である。

### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `inline int dimensionProyectoAEntero(DimensionProyecto d)` | 次元の永続化された整数（2 または 3）を返す。 |
| `inline DimensionProyecto dimensionProyectoDesdeEntero(int valor)` | 永続化された整数を `DimensionProyecto` に変換する。2 は `DosD` に、その他の値は `TresD` になる。 |

## [`Configuracion/EditorConfig.h`](../../FunshiEngineGL/src/Configuracion/EditorConfig.h)

### `class EditorConfig`

メモリ上のエディタの設定。全般設定とアクティブなプロジェクトの設定を `Datos` にまとめ、`ConfigPersistence` を通じて読み込み・保存し、`ProjectPaths` のパスと `ProjectManager` のプロジェクト管理を静的関数として公開し、asset のパスを絶対パスとプロジェクトの `src` フォルダからの相対パスの間で変換する。

| 関数 | 説明 |
|---|---|
| `static std::string directorioBaseDatos()` | ルートディレクトリ `FunshiEngine-DATA` を返す。`ProjectPaths::directorioBase` に委譲する。 |
| `static std::string directorioProyecto(const std::string & nombreProyecto="Nuevo Proyecto")` | プロジェクトレジストリから、または `Proyects/` の下で解決したプロジェクトのルートディレクトリを返す。`ProjectPaths::directorioProyecto` に委譲する。 |
| `static std::string directorioMemory(const std::string & nombreProyecto="Nuevo Proyecto")` | プロジェクトの `Memory` ディレクトリを返す。`ProjectPaths::directorioMemory` に委譲する。 |
| `static std::string directorioSrc(const std::string & nombreProyecto="Nuevo Proyecto")` | ファイルエクスプローラーのルートであるプロジェクトの `src<Proyecto>` ディレクトリを返す。`ProjectPaths::directorioSrc` に委譲する。 |
| `static std::string nombreRaizSrc(const std::string & nombreProyecto="Nuevo Proyecto")` | フォルダー `src<Proyecto>` の名前を返す。`ProjectPaths::nombreRaizSrc` に委譲する。 |
| `static std::string rutaConfiguracionGeneral()` | `Configuraciones/Configuracion.json` のパスを返す。`ProjectPaths::rutaConfiguracionGeneral` に委譲する。 |
| `static std::string rutaConfiguracionProyecto(const std::string & nombreProyecto="Nuevo Proyecto")` | プロジェクトの `Memory/ConfiguracionProyecto.json` のパスを返す。`ProjectPaths::rutaConfiguracionProyecto` に委譲する。 |
| `static std::string directorioBinarios(const std::string & nombreProyecto="Nuevo Proyecto")` | プロジェクトの `Memory/Binarios` ディレクトリを返す。`ProjectPaths::directorioBinarios` に委譲する。 |
| `static std::string rutaScenePrefijo(const std::string & nombreProyecto="Nuevo Proyecto")` | シーンのバイナリファイルのプレフィックス `Memory/Binarios/Scene` を返す。`ProjectPaths::rutaScenePrefijo` に委譲する。 |
| `static std::string rutaSceneBBDD(const std::string & nombreProyecto="Nuevo Proyecto")` | `Memory/Binarios/SceneBBDDObjetos.txt` のパスを返す。`ProjectPaths::rutaSceneBBDD` に委譲する。 |
| `static std::string rutaSceneDir(const std::string & nombreProyecto="Nuevo Proyecto")` | プロジェクトのディレクトリ `Memory/Binarios/Scene/` を返す。`ProjectPaths::rutaSceneDir` に委譲する。 |
| `static std::string rutaImguiIni(const std::string & nombreProyecto="Nuevo Proyecto")` | `Memory` 内にあるプロジェクトの `imgui.ini` のパスを返す。`ProjectPaths::rutaImguiIni` に委譲する。 |
| `static std::string directorioScripts(const std::string & nombreProyecto="Nuevo Proyecto")` | `src<Proyecto>` 内の `Scripts` ディレクトリを返す。`ProjectPaths::directorioScripts` に委譲する。 |
| `static std::string directorioExportaciones()` | `FunshiEngine-DATA` の `Exportaciones` ディレクトリを返す。`ProjectPaths::directorioExportaciones` に委譲する。 |
| `static std::string directorioExportacion(const std::string & nombreExportacion)` | `Exportaciones` 内の特定のエクスポートのディレクトリを返す。`ProjectPaths::directorioExportacion` に委譲する。 |
| `static std::string directorioProyects()` | `FunshiEngine-DATA` の `Proyects` ディレクトリを返す。`ProjectPaths::directorioProyects` に委譲する。 |
| `static std::string directorioConfiguraciones()` | `FunshiEngine-DATA` の `Configuraciones` ディレクトリを返す。`ProjectPaths::directorioConfiguraciones` に委譲する。 |
| `static void asegurarEstructuraProyecto(const std::string & nombreProyecto="Nuevo Proyecto")` | `ProjectManager` によって、データの基本構造と指定されたプロジェクト（名前が空の場合は `"Nuevo Proyecto"`）の構造を作成する。 |
| `static void asegurarEstructuraBase()` | プロジェクトを作成せずに `FunshiEngine-DATA` の基本構造を作成する。`ProjectManager::asegurarEstructuraBase` に委譲する。 |
| `static bool renombrarProyecto(const std::string & viejo,const std::string & nuevo)` | ディスク上のプロジェクト名を変更する。`ProjectManager::renombrarProyecto` に委譲し、その結果を返す。 |
| `static bool eliminarProyecto(const std::string & nombre)` | プロジェクトを削除する。`ProjectManager::eliminarProyecto` に委譲し、その結果を返す。 |
| `static void fijarRaizAssets(const std::string & srcRoot)` | 保存されたパスを相対化・絶対化する際に使うアセットルートを設定する。 |
| `static void limpiarRaizAssets()` | アセットのルートを空にする。これによりパスは変換されなくなる。 |
| `static bool hayRaizAssets()` | アセットのルートが設定されている場合に `true` を返す。 |
| `static const std::string & raizAssetsFijada()` | 設定されたアセットのルートを返す（ない場合は空）。 |
| `static std::string relativizarRuta(const std::string & rutaAbsoluta)` | 絶対パスが assets のルート配下にある場合は、ルートからの相対パスに変換する（ルートと一致する場合は空文字列）。それ以外の場合、またはルートが設定されていない場合はそのまま返す。 |
| `static std::string absolutizarRuta(const std::string & rutaGuardada)` | asset ルートを前置して、保存された相対パスを絶対パスに変換する。パスが空の場合、すでに絶対パスの場合、またはルートが設定されていない場合はそのまま返す。 |
| `static std::string reemplazarPrefijoRuta(const std::string & ruta,const std::string & anterior,const std::string & reemplazo)` | `ruta` がプレフィックス `anterior` の配下にある場合、そのプレフィックスを `reemplazo` に置き換えたパスを返す。配下にない場合、`anterior` が空の場合、または両方のプレフィックスが等しい場合は空文字列を返す。 |
| `static std::string rutaPorDefecto()` | 全体設定のパスを返す。これは引数なしで起動したときにロードされるものである。 |
| `static std::string directorioProyectoPorDefecto()` | プロジェクト `"Nuevo Proyecto"` の `Memory` ディレクトリを返す。 |
| `void cargar(const std::string & ruta)` | `ruta`（または正規のパス）から全般設定を読み込み、その後アクティブとなったプロジェクトの設定を読み込む。 |
| `void guardar(const std::string & ruta)` | 全般設定を `ruta` に、アクティブなプロジェクトの設定をその正規パスに保存する。 |
| `void guardarGeneral(const std::string & ruta="")` | `Datos` の全般フィールドを `ConfigPersistence::General` に移し、即座にディスクに書き込む。グローバル 3D プロファイルがデフォルト値で `atajosEditor` がそうでない場合は、後者をプロファイルにコピーする。遅延保存を完了済みとし、書き込み時刻を記録する。 |
| `void cargarGeneral(const std::string & ruta="")` | 一般設定を読み込み、プロジェクト側のフィールドには触れずにその各フィールドを `Datos` へコピーする。アクティブなプロジェクトは、ファイルに `ultimoProyecto` がある場合にのみ置き換えられる。 |
| `void guardarProyecto(const std::string & nombreProyecto,const std::string & ruta="")` | ディスクとマージしてプロジェクト設定を保存する。開いているシーンをシーンマップに含め、外部の変更を保持するために同じパスで最後に読み書きした状態をベースとして使い、マージ結果を `Datos` に採用して新しいベースとして記録する。 |
| `void cargarProyecto(const std::string & nombreProyecto,const std::string & ruta="")` | プロジェクト設定を読み込み、`Datos` のプロジェクト側フィールドを置き換える（以前のプロジェクトとはマージしない）。読み込んだ内容とパスを、以降のマージの基準として記録する。 |
| `bool recargarProyectoExterno(const std::string & nombreProyecto,const std::string & ruta="")` | ディスクからプロジェクト設定を読み直し、外部で変更されエディターでは変更されていない値のみを採用する。シーン、ウィンドウ、mod はキーごとにマージする。そのパスのベースがない場合は完全な読み込みを行う。ベースを更新し、いずれかのデータが変わった場合は `true` を返す。 |
| `void solicitarGuardadoGeneral(const std::string & ruta="")` | 全体設定を `ruta` に保存するようマークし、即座に書き出しを試みる。 |
| `void volcarGuardadoGeneral()` | 前回の書き込みから少なくとも 250 ms 経過していれば、保存用にマークされた全体設定を書き込む。何もマークされていない場合や間隔が経過していない場合は何もしない。 |
| `const Datos & datos() const` | 設定データへの const 参照を返す。 |
| `Datos & datos()` | 設定データへの変更可能な参照を返す。 |
| `const MapaAtajosEditor & resolverAtajosActivos() const` | 割り当てられたプロファイルと 2D または 3D の次元に応じて、現在のプロジェクトで有効なショートカットマップを返す。 |
| `void restablecer()` | データをデフォルト値に戻し、プロジェクトのディスク上のベースを破棄する。 |

### `struct EditorConfig::Datos`

エディタの設定データ。アクティブなプロジェクト、言語、カメラの感度、マスター音量、インターフェースのスケール（全般部分）、ギズモの状態、アクティブカメラと編集用カメラ、開いているシーンとシーンごとの状態、プロジェクトの次元、開いているパネル（プロジェクト部分）、エンジンとプロジェクトの mod、外観、ショートカットを持つ。

### `struct EditorConfig::BaseProyectoDisco`

最後にディスクから読み込んだ、または書き込んだときのプロジェクトのフィールドのコピーとそのパス。保存または再読み込みの際に、エディタで何が変わったか、外部で何が変わったかを検出するための基準となる。

## [`Configuracion/EditorConfig.cpp`](../../FunshiEngineGL/src/Configuracion/EditorConfig.cpp)

### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `std::string & raizAssets()` | アクティブなプロジェクトのアセットのルート（フォルダー `src<Proyecto>`）を保持する静的文字列への参照を返す。設定されていない場合は空である。 |
| `bool esRutaAbsoluta(const std::string & ruta)` | パスが `/` または `\`、あるいはドライブ文字とそれに続く `:` で始まる場合は `true` を返す。 |

## [`Configuracion/ProjectManager.h`](../../FunshiEngineGL/src/Configuracion/ProjectManager.h)

### `class ProjectManager`

ディスク上のプロジェクトの管理。`FunshiEngine-DATA` の基本構造を作成し、プロジェクトの検出、検索、作成、名前変更、削除、関連付け解除を行い、`proyectos.json` レジストリと各プロジェクトの `.fnep` ファイルを同期させる。すべての関数は静的である。

| 関数 | 説明 |
|---|---|
| `static void asegurarEstructuraBase()` | `Proyects`、`Configuraciones`、`Exportaciones`、`Mods` の各フォルダを作成し、データルートにあるプロジェクトフォルダを `Proyects` に移動し、`Configuraciones` に `Configuracion.json` がなければルートからコピーし、`proyectos.json` を `Proyects` と同期し、`.fnep` を持たない有効なプロジェクトに対してそれを生成する。繰り返し呼び出すことができる。 |
| `static std::vector<Proyecto> descubrirProyectos()` | ディスク上に存在するプロジェクトを名前順に並べたリストを返す。まず `proyectos.json` から、次に `Proyects` のフォルダから取得し、名前による重複を除き、無効な名前やドットで始まる名前は除外する。 |
| `static std::optional<Proyecto> buscarProyecto(const std::string & nombre)` | レジストリまたは `Proyects` からフォルダを解決して、名前でプロジェクトを探す。名前が無効な場合、またはフォルダが存在しない場合は `std::nullopt` を返す。 |
| `static bool crearProyecto(const std::string & nombre,const std::string & ubicacionPadre=std::string ())` | `ubicacionPadre` または `Proyects` にプロジェクトの構造（`Memory/Binarios/Scene` と `src<nombre>`）を作成または補完し、`proyectos.json` に登録して、その `.fnep` を確保する。名前が無効な場合や書き込みに失敗した場合は `false` を返す。 |
| `static bool crearProyectoNuevo(const std::string & nombre,std::error_code & error,const std::string & ubicacionPadre=std::string ())` | フォルダを排他的に確保して新しいプロジェクトを作成し（すでに存在する場合は失敗する）、`Memory/Binarios/Scene` と `src<nombre>` を作成し、登録して `.fnep` を生成し、デフォルトの `Rendimiento.json` を書き出す。何かが失敗した場合は作成したフォルダを元に戻し、`error` に理由（`invalid_argument`、`file_exists` または `io_error`）を残す。 |
| `static bool renombrarProyecto(const std::string & viejo,const std::string & nuevo)` | プロジェクトフォルダを同じ親フォルダ内で、そのサブフォルダ `src<viejo>` とともに名前変更し、`proyectos.json` を更新し、`.fnep` を新しい名前のものに置き換える。いずれかの名前が無効な場合、移動元が存在しない場合、移動先がすでに存在する場合、またはディスク操作に失敗した場合は `false` を返す。 |
| `static bool eliminarProyecto(const std::string & nombre)` | プロジェクトのフォルダを再帰的に削除し、`proyectos.json` から取り除く。この操作は元に戻せない。名前が無効な場合、フォルダが存在しない場合、または削除に失敗した場合は `false` を返す。 |
| `static bool desvincularProyecto(const std::string & nombre)` | フォルダを削除せずに、プロジェクトを `proyectos.json` から取り除く。名前が無効な場合やレジストリの書き込みに失敗した場合は `false` を返す。 |
| `static void migrarProyectosAntiguosEn(const std::string & base,const std::string & destino)` | `base` の各サブフォルダーのうち、名前が有効なプロジェクト名であり、`destino` にまだ存在しないものを `destino` に移動する。`destino` がなければ作成する。 |
| `static void migrarProyectosAntiguos()` | データルートの直下にあるプロジェクトフォルダーを `Proyects` に移動する。 |
| `static void migrarConfiguracionGlobal()` | データルートに `Configuracion.json` が存在し、出力先にまだ存在しない場合、それを `Configuraciones` にコピーする。 |
| `static bool crearEstructuraProyecto(const std::string & nombre)` | プロジェクトのフォルダ `Memory/Binarios/Scene` と `src<nombre>` を作成する。プロジェクトに `SceneBBDDObjetos.txt` がなく、データルートの `Binarios` に存在する場合は、それをその `Scene` フォルダとともにコピーする。いずれかのフォルダを作成できない場合は `false` を返す。 |

### `struct ProjectManager::Proyecto`

検出されたプロジェクトの記述。名前、フォルダのパス、`src<nombre>` フォルダのパス、有効かどうか（`Memory` と `src<nombre>` が存在するか）を持つ。

## [`Configuracion/ProjectManager.cpp`](../../FunshiEngineGL/src/Configuracion/ProjectManager.cpp)

### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `std::error_code makeEc()` | 空の `std::error_code` を返す。 |
| `bool crearDirs(const std::string & path,std::error_code & ec)` | `path` とその親ディレクトリを作成する。エラーがなかった場合は `true` を返し、エラーは `ec` に格納する。 |
| `bool existeDir(const std::string & path)` | 例外を送出せずに、`path` が存在しディレクトリである場合は `true` を返す。 |

## [`Configuracion/ProjectPaths.h`](../../FunshiEngineGL/src/Configuracion/ProjectPaths.h)

### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `std::string elegirRaizDeDatos(const std::string & rutaOriginal,const std::string & rutaUsuario)` | `rutaOriginal` が書き込み可能であればそれを返し、そうでなければ `rutaUsuario` が空でなく書き込み可能であればそれを返す。どちらも書き込み可能でない場合は `rutaOriginal` を返す。 |
| `std::string directorioEjecutable()` | 末尾に区切り文字を付けた実行ファイルのディレクトリを返す。取得できない場合は空文字列を返す。 |
| `std::string rutaEjecutable()` | プロセスの実行ファイルの完全なパス（Windows では `GetModuleFileNameA`、Linux では `/proc/self/exe`）を返す。取得できない場合は空文字列を返す。 |
| `std::string directorioDatosPorUsuario()` | ユーザーごとのデータフォルダ `FunshiEngineGL` を返す。プロセスにユーザーの環境変数がない場合は空文字列を返す。 |
| `void fijarNombreJuegoActual(const std::string & nombreJuego)` | 名前が渡されないときに `directorioGuardadoJuego` が使う、アクティブなゲームの名前を設定する。 |
| `std::string directorioGuardadoJuego(const std::string & nombreJuego="")` | ゲームのセーブデータのフォルダを返す。`FUNSHI_SAVE_DIR` が定義されていればそれを、そうでなければ `<base>/Saves/<nombre saneado>` を返す。ベースは `FUNSHI_HOME`、`FUNSHI_DATA_DIR`、`FUNSHI_PROJECTS_DATA_DIR`、Funshi Hub のインストールの `home` フォルダ、ユーザーごとのフォルダ、データルートの順に決まる。 |
| `std::string directorioFunshiHome()` | 環境とプラットフォームに応じて解決した、FunshiEngine エコシステムの共有ルート `FUNSHI_HOME` を返す。 |
| `std::string directorioBase()` | プロジェクト、シーン、設定が置かれるルート `FunshiEngine-DATA` を返す。プロセスごとに一度だけ解決される。 |
| `std::string directorioBaseOriginal()` | 選択されたルートかどうかにかかわらず、実行ファイルの隣にある `FunshiEngine-DATA` のパスを返す。 |
| `bool datosEnRutaDeUsuario()` | 解決されたデータルートが実行ファイルの隣の場所と異なる場合は `true` を返す。 |
| `bool migrarDatosDesdeRutaOriginal(std::string & mensaje)` | データルートが実行ファイルの隣の場所でない場合、出力先が空のときに限り、その場所のデータを（それが空ならユーザーごとのフォルダー `FunshiEngine-DATA` のデータを）データルートにコピーする。何かをコピーした場合は `true` を返し、ユーザー向けのテキストを `mensaje` に格納する。コピーするものがなかった場合は `mensaje` を空にして、コピーに失敗した場合はエラーを格納して、`false` を返す。 |
| `bool copiarArbolSiDestinoVacio(const std::string & origen,const std::string & destino,std::string & error)` | `destino` が存在しないか空の場合にのみ、シンボリックリンクを保持したまま `origen` を `destino` 内に再帰的にコピーする。コピー先にすでに内容があった場合は `error` を空にして `false` を返し、コピー元がディレクトリでない場合やコピーに失敗した場合は理由を設定して `false` を返す。 |
| `std::string directorioProyects()` | データルート内の `Proyects` フォルダを返す。 |
| `std::string directorioConfiguraciones()` | データルート内の `Configuraciones` フォルダを返す。 |
| `std::string directorioExportaciones()` | データルート内の `Exportaciones` フォルダを返す。 |
| `std::string directorioToolchains()` | ダウンロードしたビルドツールが保存される、データルート内の `Toolchains` フォルダを返す。 |
| `std::string rutaRegistroProyectos()` | `Proyects` 内にあるプロジェクトレジストリ `proyectos.json` のパスを返す。 |
| `std::string directorioProyectoEn(const std::string & ubicacionPadre,const std::string & nombreProyecto)` | プロジェクトのフォルダ `<ubicacionPadre>/<nombre>` を返す。場所が空の場合や正規化できない場合は `Proyects/<nombre>` を返す。名前が空の場合は `"Nuevo Proyecto"` を使う。 |
| `std::string directorioProyecto(const std::string & nombreProyecto)` | `proyectos.json` に登録されたプロジェクトのフォルダを返す。登録されていない場合は `Proyects/<nombre>` を返す。名前が空の場合は `"Nuevo Proyecto"` を使う。 |
| `std::string directorioMemory(const std::string & nombreProyecto)` | プロジェクトの設定、シーン、インデックスを含む `Memory` フォルダを返す。 |
| `std::string directorioBinarios(const std::string & nombreProyecto)` | プロジェクトの `Memory/Binarios` フォルダを返す。 |
| `std::string nombreRaizSrc(const std::string & nombreProyecto)` | プロジェクトのアセットフォルダーの名前 `src<nombre>` を返す。名前が空の場合は `"Nuevo Proyecto"` を使う。 |
| `std::string directorioSrc(const std::string & nombreProyecto)` | ファイルエクスプローラーのルートであるプロジェクトのアセットフォルダ `src<nombre>` を返す。 |
| `std::string directorioScripts(const std::string & nombreProyecto)` | プロジェクトのアセットフォルダ内の `Scripts` フォルダを返す。 |
| `std::string rutaConfiguracionGeneral()` | 全体設定 `Configuraciones/Configuracion.json` のパスを返す。 |
| `std::string rutaConfiguracionProyecto(const std::string & nombreProyecto)` | プロジェクト設定 `Memory/ConfiguracionProyecto.json` のパスを返す。 |
| `std::string rutaScenePrefijo(const std::string & nombreProyecto)` | プロジェクトのシーンのバイナリファイルのプレフィックス `Memory/Binarios/Scene` を返す。 |
| `std::string rutaSceneBBDD(const std::string & nombreProyecto)` | プロジェクトの `Memory/Binarios/SceneBBDDObjetos.txt` のパスを返す。 |
| `std::string rutaSceneDir(const std::string & nombreProyecto)` | プロジェクトのフォルダ `Memory/Binarios/Scene/` を末尾の区切り文字付きで返す。 |
| `std::string rutaIndiceEscenas(const std::string & nombreProyecto)` | プロジェクトのシーンインデックス `Memory/Escenas.json` のパスを返す。 |
| `std::string rutaEscena(const std::string & nombreProyecto,const std::string & prefijoRelativo)` | プロジェクトの `Memory` フォルダからの相対プレフィックスをもとに、シーンの絶対パスを返す。 |
| `std::string rutaImguiIni(const std::string & nombreProyecto)` | `Memory` 内にあるプロジェクトの `imgui.ini` のパスを返す。 |
| `std::string directorioExportacion(const std::string & nombreExportacion)` | `Exportaciones` 内の特定のエクスポートのフォルダを返す。 |
| `bool esNombreValido(const std::string & nombre)` | 名前が空でなく、`/ \ : * ? " < > \|` を含まず、予約名でない場合は `true` を返す。 |
| `std::string directorioMods()` | データルート内にあるエンジンのグローバルな mod フォルダ `Mods` を返す。 |
| `std::string directorioModsProyecto(const std::string & nombreProyecto)` | プロジェクトの `Mods` フォルダを返す。 |

## [`Configuracion/ProjectPaths.cpp`](../../FunshiEngineGL/src/Configuracion/ProjectPaths.cpp)

### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `std::string exeDir()` | 末尾に区切り文字を付けた実行ファイルのディレクトリを返す。Windows では `GetModuleFileNameA`、Linux では `/proc/self/exe` で取得する。特定できない場合は空文字列を返す。 |
| `bool esReservado(const std::string & nombre)` | 名前がデータルートの予約されたフォルダまたはファイル（`Proyects`、`Configuraciones`、`Exportaciones`、`Binarios`、`Memory`、`Mods`、`cache`、`Toolchains`、`logs` など）と一致する場合、または `src` の後にさらに文字が続く場合は `true` を返す。 |
| `std::string directorioDatosUsuario()` | ユーザーごとのデータフォルダ `FunshiEngineGL` を返す。Windows では `%APPDATA%` の下、Linux では `$XDG_DATA_HOME` または `~/.local/share` の下である。ユーザーの環境変数がない場合は空を返す。 |
| `std::string funshiHomeResuelto()` | ルート `FUNSHI_HOME` を解決する。環境変数が定義されていればそれ（絶対パスに正規化）、実行ファイルが `version.json` とともに `<version>/motor` にあれば Funshi Hub がインストールしたバージョンの `home` フォルダ、そうでなければ Windows では `%LOCALAPPDATA%`/`%APPDATA%`、Linux では `$XDG_DATA_HOME`/`~/.local/share` の下の `FunshiEngine` である。 |
| `bool modoPortableActivado()` | 実行ファイルの隣にマーカーファイル `.funshi-portable` が存在する場合に `true` を返す。 |
| `bool esEscribible(const std::string & dir)` | `dir` に書き込めるかどうかを確認する。ディレクトリがなければ作成し、テストファイルを作成して削除する。いずれかの手順が失敗した場合は `false` を返す。 |
| `std::string baseOriginal()` | 実行ファイルの隣にある `FunshiEngine-DATA` のパスを返す。実行ファイルのディレクトリが不明な場合は作業ディレクトリからの相対パスを返す。 |
| `std::string normalizarRutaAbsoluta(const std::string & ruta)` | パスを絶対パスにして字句的に正規化する。空の場合や変換に失敗した場合はそのまま返す。 |
| `std::string baseResuelta()` | プロセスごとに一度だけ、次の順序で `FunshiEngine-DATA` ルートを解決する：`FUNSHI_DATA_DIR` または `FUNSHI_PROJECTS_DATA_DIR`、変数が定義されていれば `FUNSHI_HOME/FunshiEngine-DATA`、ポータブルモードでは実行ファイルの隣のフォルダ、書き込み可能であればエコシステムのルート、最後に実行ファイルの隣のフォルダかユーザーごとのフォルダのうち書き込み可能な方。 |
| `std::string & nombreJuegoGuardado()` | 保存フォルダーに使われる、アクティブなゲームの名前を持つ静的文字列への参照を返す。 |
| `std::string sanitizarNombreGuardado(const std::string & texto)` | 保存フォルダとして使うために名前をサニタイズする。文字、数字、`-`、`_` は保持し、空白とドットは `_` に変換し、それ以外は破棄する。結果が空になった場合は `"Juego"` を返す。 |

## [`Configuracion/Proyecto/ArchivoProyecto.h`](../../FunshiEngineGL/src/Configuracion/Proyecto/ArchivoProyecto.h)

### `struct ArchivoProyecto::Datos`

プロジェクトファイル `.fnep` の内容。プロジェクト名、形式のバージョン、それを書き込んだエンジンのバージョンを持つ。

### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `std::string rutaDe(const std::string & nombreProyecto)` | プロジェクトの `.fnep` ファイルのパス `<carpeta del proyecto>/<nombre>.fnep` を返す。 |
| `bool escribir(const std::string & ruta,const Datos & datos,std::string & error)` | `formato`、`version`、`nombre`、`motor`（`datos.motor` が空の場合は現在のエンジンバージョン）を含む `.fnep` を、出力先の上に名前変更する `.tmp` を介して `ruta` に書き出す。書き込みまたは置き換えに失敗した場合は、`error` に理由を設定して `false` を返す。 |
| `std::optional<Datos> leer(const std::string & ruta,std::string & error)` | `.fnep` を読み込んで検証する。ファイルが存在し、最大サイズを超えず、`formato` が `"fnep"` に等しい JSON で、サポートされたバージョンと有効なプロジェクト名を持つ必要がある。データを返すか、`std::nullopt` を返して理由を `error` に格納する。 |
| `bool asegurar(const std::string & nombreProyecto,std::string & error)` | プロジェクトの `.fnep` がまだ存在しなければ作成する。すでに存在していたか書き込んだ場合は `true` を返し、プロジェクトフォルダが存在しない場合または書き込みに失敗した場合は、`error` に理由を設定して `false` を返す。 |
| `std::optional<std::string> resolverApertura(const std::string & rutaFnep,std::string & error)` | 開こうとする `.fnep` を検証する。読み込み、そのフォルダに `Memory` と `src<nombre>` があること、および同じ名前の別プロジェクトが他の既存フォルダに登録されていないことを確認し、場所を `proyectos.json` に登録する。プロジェクト名を返すか、理由を `error` に入れて `std::nullopt` を返す。 |

## [`Configuracion/Proyecto/ArchivoProyecto.cpp`](../../FunshiEngineGL/src/Configuracion/Proyecto/ArchivoProyecto.cpp)

### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `bool mismaRuta(const fs::path & a,const fs::path & b)` | 正規形（`weakly_canonical`）を比較して、2 つのパスが同じ場所を指す場合に `true` を返す。正規化できない場合は、字句的に正規化した形を比較する。 |

## [`Configuracion/Proyecto/ImportarProyecto.h`](../../FunshiEngineGL/src/Configuracion/Proyecto/ImportarProyecto.h)

### `enum ImportarProyecto::Problema`

プロジェクトの解析またはインポートの結果：`Ninguno`、`NoExiste`（パスが存在しない）、`NoEsProyecto`（`Memory` と `src<Nombre>` がない）、`YaEstaEnProyectos`、`NombreInvalido`、`NombreRepetido` または `ErrorCopia`（コピーまたは名前変更時のディスク障害）。

### `struct ImportarProyecto::Origen`

インポートまたは関連付けのために解析された元のプロジェクト。検出された問題、正規化されたフォルダ、プロジェクト名（その `src<Nombre>` フォルダの名前）、および `.fnep` に記載されたエンジンのバージョン（ある場合）を持つ。

| 関数 | 説明 |
|---|---|
| `bool valido() const` | 解析で問題が 1 つも見つからなかった場合は `true` を返す。 |

### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `Origen analizar(const std::string & ruta,const std::string & raizProyectos)` | プロジェクトフォルダまたはその `.fnep` を解析する。存在することを確認し、`src<Nombre>` と `Memory` を持つ方に応じてフォルダまたは `.fnep` から名前を取得し、`raizProyectos` 内にある場合は `YaEstaEnProyectos` をマークする。見つかった問題を含む `Origen` を返す。 |
| `Origen analizar(const std::string & ruta)` | データルートの `Proyects` フォルダをプロジェクトルートとして、指定されたフォルダまたは `.fnep` を解析する。 |
| `Origen analizarParaRegistro(const std::string & ruta,const std::string & rutaRegistro=std::string ())` | プロジェクトルートを確認せずにフォルダを解析し、そのフォルダがすでにレジストリ `rutaRegistro` に登録されている場合は `YaEstaEnProyectos` をマークする。 |
| `Problema validarNombre(const std::string & nombre,const std::string & raizProyectos)` | インポート先の名前を検証する。有効でない場合やドットで始まる場合は `NombreInvalido`、`raizProyectos` にその名前のエントリがすでに存在する場合は `NombreRepetido`、それ以外は `Ninguno` を返す。 |
| `Problema importar(const Origen & origen,const std::string & nombreDestino,const std::string & raizProyectos)` | プロジェクトのコピーを `raizProyectos` にインポートする。フォルダーを隠し一時フォルダーにコピーし（リンクはリンクとしてコピーする）、名前が変わる場合は `src<Origen>` の名前を変更し、出力先の名前を持つ `.fnep` を 1 つだけ残し、最後にのみ出力先へ名前を変更する。いずれかの段階で失敗した場合は一時フォルダーを削除し、問題を返す。 |
| `Problema importar(const Origen & origen,const std::string & nombreDestino)` | プロジェクトのコピーを指定した名前で `Proyects` にインポートし、`proyectos.json` に登録する。処理は `importarEn` に委譲する。 |
| `Problema importarEn(const Origen & origen,const std::string & nombreDestino,const std::string & ubicacionDestino,const std::string & rutaRegistro=std::string ())` | プロジェクトのコピーを `ubicacionDestino`（空の場合は `Proyects`）にインポートし、レジストリ `rutaRegistro` に登録する。同じ名前のプロジェクトが既存のフォルダーで登録済みの場合は `NombreRepetido` を、それ以外はコピーまたは登録の問題を返す。 |
| `Problema vincular(const Origen & origen,const std::string & nombreDestino,const std::string & rutaRegistro=std::string ())` | プロジェクトをコピーせずに現在の場所で登録する。インポート先の名前が異なる場合は、その場で `src<Nombre>` の名前を変更し `.fnep` を置き換える。フォルダがすでに登録されている場合は `YaEstaEnProyectos`、名前が使用中の場合は `NombreRepetido`、ディスク操作に失敗した場合は `ErrorCopia` を返す。 |

## [`Configuracion/Proyecto/ImportarProyecto.cpp`](../../FunshiEngineGL/src/Configuracion/Proyecto/ImportarProyecto.cpp)

### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `bool esDirectorio(const fs::path & p)` | 例外を送出せずに、パスが存在するディレクトリである場合は `true` を返す。 |
| `bool tieneEstructura(const fs::path & carpeta,const std::string & nombre)` | 名前が空でなく、フォルダがサブフォルダ `Memory` と `src<nombre>` を含む場合は `true` を返す。 |
| `fs::path normalizada(const fs::path & p)` | 正規パス（`weakly_canonical`）を返す。失敗した場合は字句的に正規化した絶対パスを返す。 |
| `bool estaDentroDe(const fs::path & p,const fs::path & raiz)` | 構成要素ごとに比較し、正規化したパス `p` が `raiz` の内側にあるか、それと一致する場合は `true` を返す。 |
| `bool leerFnep(const fs::path & carpeta,ArchivoProyecto::Datos & datos)` | フォルダー内で読み取り可能な `.fnep` を探し（まず `<nombre de carpeta>.fnep`、次にその拡張子を持つ他のファイル）、その内容を `datos` に格納する。有効なものが見つからない場合は `false` を返す。 |
| `void borrarSinError(const fs::path & p)` | あらゆるエラーを無視してパスを再帰的に削除する。 |

## [`Configuracion/Proyecto/RegistroProyectos.h`](../../FunshiEngineGL/src/Configuracion/Proyecto/RegistroProyectos.h)

### `struct RegistroProyectos::Entrada`

プロジェクトレジストリのエントリ。名前、フォルダの正規化されたパス、最後に開いたまたは作成したときのミリ秒単位のタイムスタンプ（エディタから一度も開かれていない場合は 0）を持つ。

### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `std::string rutaPorDefecto()` | レジストリのデフォルトパス `Proyects/proyectos.json` を返す。 |
| `std::string normalizarRuta(const std::string & ruta)` | 比較と保存のためにパスを正規化する。正規形、または失敗した場合は字句的に正規化した絶対パスで、末尾の区切り文字は付けない。入力が空の場合は空文字列を返す。 |
| `bool mismosNombres(const std::string & a,const std::string & b)` | 2 つのプロジェクト名を比較する。Windows では大文字と小文字を区別せず、それ以外では完全一致で比較する。 |
| `bool mismasRutas(const std::string & a,const std::string & b)` | 正規化した 2 つのパスが一致する場合に `true` を返す（Windows では大文字と小文字を区別しない）。いずれかが空になる場合は `false` を返す。 |
| `std::vector<Entrada> leer(const std::string & rutaArchivo=std::string ())` | プロジェクトレジストリのエントリーを返す。ファイルが変更されていない場合はキャッシュを使う。 |
| `bool guardar(const std::vector<Entrada> & entradas,std::string & error,const std::string & rutaArchivo=std::string ())` | レジストリをアトミックに（一時ファイルと名前変更で）書き込む。無効なエントリーを破棄し、パスを正規化し、名前の重複を取り除き、名前順に並べ替えたうえで、mutex の下でキャッシュを更新する。フォルダーの作成、ファイルの書き込み、または置き換えができない場合は `false` を返し、理由を `error` に格納する。 |
| `std::optional<std::string> buscarRuta(const std::string & nombre,const std::string & rutaArchivo=std::string ())` | その名前のプロジェクトの登録されたパスを返す。名前が空の場合、または登録されていない場合は `std::nullopt` を返す。 |
| `std::optional<Entrada> buscarPorRuta(const std::string & rutaCarpeta,const std::string & rutaArchivo=std::string ())` | ディレクトリが `rutaCarpeta` に一致するエントリを返す。ない場合は `std::nullopt` を返す。 |
| `bool registrar(const std::string & nombre,const std::string & rutaCarpeta,std::string & error,const std::string & rutaArchivo=std::string ())` | 正規化したパスでプロジェクトのエントリを追加または更新し、レジストリを保存する。内容が同一でファイルが存在する場合は書き込まない。名前またはパスが無効な場合や書き込みに失敗した場合は、理由を `error` に入れて `false` を返す。 |
| `bool eliminar(const std::string & nombre,std::string & error,const std::string & rutaArchivo=std::string ())` | その名前のエントリをレジストリから取り除き、レジストリを保存する。名前が空の場合や登録されていなかった場合は、書き込まずに `true` を返す。 |
| `bool renombrar(const std::string & viejo,const std::string & nuevo,const std::string & rutaNueva,std::string & error,const std::string & rutaArchivo=std::string ())` | エントリ `viejo` の名前とパスを `nuevo` と `rutaNueva` に変更し（エントリが存在しなかった場合は追加する）、レジストリを保存する。パラメータが無効な場合や書き込みに失敗した場合は `false` を返す。 |
| `bool sincronizarConCarpeta(const std::string & raizProyects,std::string & error,const std::string & rutaArchivo=std::string ())` | `raizProyects` のサブフォルダのうち、有効な名前を持ち未登録のものをレジストリに追加し、変更があった場合やファイルが存在しなかった場合は保存する。書き込みに失敗した場合は理由を `error` に入れて `false` を返す。 |
| `bool marcarAcceso(const std::string & nombre,std::string & error,const std::string & rutaArchivo=std::string ())` | プロジェクトを、レジストリ内の他のどれよりも厳密に大きいタイムスタンプで、今開いたものとしてマークする。登録されておらずデフォルトのレジストリを使っている場合は、フォルダーが存在すればそれを追加する。名前が無効な場合、プロジェクトが見つからない場合、または書き込みに失敗した場合は `false` を返す。 |
| `std::vector<std::string> recientes(std::size_t limite=4,const std::string & priorizado=std::string (),const std::string & rutaArchivo=std::string ())` | 一度でも開かれたプロジェクトの名前を、アクセスの新しい順に最大 `limite` 件返す。`priorizado` が登録されている場合はそれを先頭に置く。 |
| `void invalidarCache()` | ファイルの再読み込みを強制するため、mutex の下でレジストリのキャッシュを空にする。 |

## [`Configuracion/Proyecto/RegistroProyectos.cpp`](../../FunshiEngineGL/src/Configuracion/Proyecto/RegistroProyectos.cpp)

### `struct RegistroProyectos::(無名)::CacheArchivo`

プロジェクトレジストリのメモリ内キャッシュ。ファイルのパス、存在したかどうか、更新日時、サイズ、読み込んだエントリ、有効性を持つ。

### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `std::mutex & mutexCache()` | プロジェクトレジストリのキャッシュを保護する静的 mutex を返す。 |
| `CacheArchivo & cache()` | プロジェクトレジストリのキャッシュの唯一の静的インスタンスを返す。 |
| `std::string resolverRutaArchivo(const std::string & rutaArchivo)` | `rutaArchivo` を返す。空の場合は `proyectos.json` のデフォルトパスを返す。 |
| `std::string quitarBarraFinal(std::string s)` | パスの末尾の区切り文字 `/` と `\` を取り除く。ルート（`/`、または Windows では `C:\`）は保持する。 |
| `std::vector<Entrada> parsearDesdeDisco(const std::string & ruta)` | キャッシュを使わずに `proyectos.json` を読み込む。形式とバージョンを検証し、有効な名前と正規化されたパスを持つエントリーを、名前の重複をマージして（最後のパスと最大の `ultimoAcceso` を保持する）、名前順に並べて返す。ファイルがない場合や無効な場合は空のリストを返す。 |
| `std::vector<Entrada> leerConCache(const std::string & rutaArchivo)` | ファイルのパス、存在、更新日時、サイズが変わっていない場合はキャッシュを使ってレジストリのエントリーを返し、そうでない場合は読み直す。キャッシュの mutex を取得する。 |

## [`Configuracion/ProyectoInicial.h`](../../FunshiEngineGL/src/Configuracion/ProyectoInicial.h)

### `struct ProyectoInicial::Resolucion`

エディタ起動時に初期プロジェクトを決定した結果。開くプロジェクトの名前（選択または作成のためのメニューを表示すべき場合は空）と、初回起動かどうか（全般設定が存在しない）を持つ。

### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `inline Resolucion resolver(const std::string & nombrePersistido,const std::string & proyectoCLI,bool hayConfigGeneral)` | 初期プロジェクトを決定する。コマンドラインでプロジェクトが渡された場合はそれを使い、初回起動を破棄する。そうでなければ `nombrePersistido` を使わずに名前を空のままにし、メニューが表示されるようにする。全体設定がない場合は初回起動としてマークする。 |

## [`Configuracion/RutasLog.h`](../../FunshiEngineGL/src/Configuracion/RutasLog.h)

### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `inline std::vector<std::string> candidatas(const std::string & raizDatos,const std::string & dirEjecutable,const std::string & dirTemp)` | ログを書き込む候補となる `logs` フォルダを、順序どおり重複なしで返す。データルートの下、実行ファイルのディレクトリの下、`<dirTemp>/FunshiEngineGL` の下で、空のベースは省略する。 |

## [`Configuracion/TemasGuardados.h`](../../FunshiEngineGL/src/Configuracion/TemasGuardados.h)

### `struct TemasGuardados::Tema`

ユーザーが保存した外観テーマ。表示名と関連付けられた `Apariencia` プロファイルを持つ。

### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `std::string carpetaPorDefecto()` | 保存済みテーマのデフォルトフォルダ `Configuraciones/Temas` を返す。 |
| `std::string nombreArchivo(const std::string & nombre)` | テーマの名前を、制御文字やパスとして無効な文字を取り除き、両端の空白とピリオドを削って、ファイル名 `<nombre>.json` に変換する。何も残らない場合は空文字列を返す。 |
| `nlohmann::json aJson(const std::string & nombre,const Apariencia & ap)` | テーマを `version`、`nombre`、`apariencia`（全般設定と同じ形式で、`radioDifuminado` を除く）を持つ JSON にシリアライズする。 |
| `bool desdeJson(const nlohmann::json & j,const Apariencia & base,Tema & out,std::string & error)` | JSON からテーマを構築する。サポートされている値以下の整数のバージョンと `apariencia` オブジェクトを必須とする。欠けているフィールドは `base` の値を取り、カスタム色は丸ごと置き換え、`radioDifuminado` は `base` のものを保持する。JSON が無効な場合は `error` に理由を設定して `false` を返す。 |
| `std::vector<Tema> listar(const std::string & carpeta,const Apariencia & base)` | フォルダー内の読み取り可能な `.json` テーマを名前順に並べて返す。名前のないものはファイル名を名前とし、無効なものは除外する。 |
| `bool guardar(const std::string & carpeta,const std::string & nombre,const Apariencia & ap,std::string & error)` | 外観をテーマとして `<carpeta>/<nombre>.json` に保存する。名前が空になるか書き込みに失敗した場合は `false` を返し、理由を `error` に格納する。 |
| `bool eliminar(const std::string & carpeta,const std::string & nombre)` | フォルダ内のその名前のテーマファイルを削除する。ファイルが存在して削除された場合にのみ `true` を返す。 |
| `bool exportar(const std::string & ruta,const std::string & nombre,const Apariencia & ap,std::string & error)` | 共有するために、外観をテーマとして指定したパスに書き出す。書き込みに失敗した場合は `error` に理由を設定して `false` を返す。 |
| `bool importar(const std::string & ruta,const Apariencia & base,Tema & out,std::string & error)` | 指定したパスからテーマを読み込み、欠けているフィールドを `base` で補完する。読み込めない場合や有効なテーマでない場合は `false` を返し、理由を `error` に格納する。 |

## [`Configuracion/TemasGuardados.cpp`](../../FunshiEngineGL/src/Configuracion/TemasGuardados.cpp)

### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `bool escribir(const std::string & ruta,const nlohmann::json & j,std::string & error)` | 親ディレクトリを作成し、2 スペースのインデントで JSON を `ruta` に書き出す。ファイルを開けない場合や書き込めない場合は、`error` に理由を設定して `false` を返す。 |
| `bool leer(const std::string & ruta,nlohmann::json & j,std::string & error)` | `ruta` の JSON を読み込んで `j` にパースする。ファイルを開けない場合や内容が有効な JSON でない場合は `false` を返し、理由を `error` に格納する。 |

## [`Configuracion/UbicacionMotor.h`](../../FunshiEngineGL/src/Configuracion/UbicacionMotor.h)

### `struct UbicacionMotor::Datos`

他のツール向けに公開されるエディタの所在。`FunshiEngine-DATA` ルートと実行ファイルのパスを持つ。

### `struct UbicacionMotor::RegistroHerramienta`

`registry/<tool>.json` に保存される FunshiEngine エコシステムのツールの登録情報。識別子（`engine`、`cli`、`assets`、`ai` または `mcp`）、バージョン、実行ファイル、データルート、引数付きの起動コマンド、トランスポート（例：`stdio`）を持つ。

### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `std::string archivoPorDefecto()` | ユーザーごとのデータフォルダ内の `ubicacion-motor.json` のパスを返す。ユーザーフォルダがない場合は空文字列を返す。 |
| `std::string directorioRegistro()` | `FUNSHI_HOME` 内の `registry` フォルダを返す。解決できない場合は空文字列を返す。 |
| `std::string archivoRegistroHerramienta(const std::string & tool)` | ツールの登録情報のパス `registry/<tool>.json` を返す。名前が空の場合、または登録フォルダがない場合は空文字列を返す。 |
| `bool anotar(const std::string & archivo,const Datos & datos,std::string & error)` | バージョン、正規化したデータルート、実行ファイルを `archivo` にアトミックに書き込む。ファイルまたはルートが欠けている場合、あるいは書き込みに失敗した場合は、`error` に理由を設定して `false` を返す。 |
| `bool leer(const std::string & archivo,Datos & datos)` | キー `dataDir` または `raizDatos`、および `executable` または `ejecutable` を受け付けて、エディターの場所を読み込む。ファイルが存在しない場合、JSON オブジェクトでない場合、ルートがない場合、またはルートが既存のディレクトリーでない場合は `false` を返す。その場合 `datos` は変更しない。 |
| `bool anotarHerramienta(const std::string & archivo,const RegistroHerramienta & reg,std::string & error)` | `schemaVersion`、`tool`、空でない任意のフィールド（`version`、`executable`、`dataDir`、`command`、`args`、`transport`）を含むツールの登録情報をアトミックに書き込む。ファイルまたはツールが欠けている場合、あるいは書き込みに失敗した場合は、`error` に理由を設定して `false` を返す。 |
| `bool leerHerramienta(const std::string & archivo,RegistroHerramienta & reg)` | ツールの登録情報を読み込む。キー `tool` を必須とし、その他のフィールドは期待した型であれば取り込む。ファイルが存在しない場合や有効でない場合は、`reg` を変更せずに `false` を返す。 |
| `bool anotarEsteProceso(std::string & error)` | 現在のプロセスの所在を公開する。バージョン、実行ファイル、データルートを含む `registry/engine.json` と、ユーザーごとのフォルダ内の `ubicacion-motor.json` を書き込む。少なくとも 1 つの書き込みが成功した場合は `true` を返し、そうでなければ `error` にエラーを設定する。 |

## [`Configuracion/UbicacionMotor.cpp`](../../FunshiEngineGL/src/Configuracion/UbicacionMotor.cpp)

### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `bool escribirJsonAtomico(const std::string & archivo,const nlohmann::json & j,std::string & error)` | JSON を `archivo` にアトミックに書き出す。親ディレクトリを作成し、`.tmp` に書き込んで名前変更する。名前変更に失敗した場合は出力先を削除して再試行する。失敗した場合は `error` に理由を設定して `false` を返す。 |
