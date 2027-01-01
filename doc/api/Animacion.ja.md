# API リファレンス — Animacion

[Español](Animacion.md) · [English](Animacion.en.md) · [Português](Animacion.pt.md) · [Русский](Animacion.ru.md) · [Deutsch](Animacion.de.md) · **日本語**

OpenGL にも ImGui にも依存しないエンジンのアニメーションロジック。JSON でのロードと保存を備えた `Transform` のキーフレームクリップ、スキニングを伴うスケルトンのデータと CPU での評価、およびアニメーションステートグラフとその実行用ステートマシンを含む。さらに、グラフのビジュアルエディターがノードと遷移の弧を描画し、ポインタのヒットテストを解決するために使う 2D ジオメトリも含む。

`FunshiEngineGL/src/` の各ファイルについて、そのクラス・構造体・共用体・列挙型を示し、各型の下にすべてのメンバー関数の表を置きます。型に属さない関数(フリー関数、名前空間レベルの関数、ファイル内部の関数)は各ファイルの末尾に示します。

## [`Animacion/ClipAnimacion.h`](../../FunshiEngineGL/src/Animacion/ClipAnimacion.h)

### `enum EasingAnimacion`

あるキーフレームと次のキーフレームの間に適用される補間カーブ：`Lineal` または `Suave`（smoothstep）。

### `struct KeyframeTransform`

2D または 3D の `Transform` のキーフレーム。秒単位の時刻と、位置・回転（`[ánguloEnGrados, ejeX, ejeY, ejeZ]`、`Transform::setRotatef` と同じ規約）・スケールの任意チャンネル、および次のキーフレームへの easing を持つ。各チャンネルには `tiene*` フラグがあり、クリップは一部のチャンネルだけをアニメーションできる。

### `struct PoseAnimacion`

ある時点で `ClipAnimacion` を評価した結果のポーズ。位置・回転・スケールを持ち、それぞれにクリップがそのチャンネルを定義したかどうかを示すフラグがある。

### `struct ClipAnimacion`

名前、ループフラグ、`KeyframeTransform` のリストからなる、`Transform` の宣言的アニメーションクリップ。OpenGL や ImGui に依存せずにチャンネルごとに補間されたポーズを評価する。`AnimadorTransform`、エディタ、ウィンドウなしのテストが使用する。

| 関数 | 説明 |
|---|---|
| `float duracion() const` | クリップの長さ、すなわちキーフレームの最大時刻を返す。キーフレームがない場合は 0 を返す。 |
| `void ordenarKeyframes()` | キーフレームを時間の昇順で安定ソートする。同じ時間のキーフレームは相対的な順序を保つ。 |
| `PoseAnimacion evaluar(float tiempo) const` | 各チャンネルを、それを定義するキーフレームの間でのみ補間して、時刻 `tiempo`（秒）の姿勢を評価する。位置とスケールは線形に、回転はクォータニオンの slerp で補間し、前のキーフレームのイージングを適用する。範囲外では端のキーフレームを使う。キーフレームを持たないチャンネルは、返される `PoseAnimacion` でマークされないままになる。キーフレームが時間順に並んでおり（NaN なし）、`tiempo` が NaN でない場合は、二分探索で時刻の位置を求め、チャンネルごとに切れ目より前でそのチャンネルを持つ最後のキーフレームと、切れ目以降の最初のキーフレームを取る。そうでない場合はすべてのキーフレームを走査する。どちらの経路も同じ組を選ぶ。 |

### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `bool cargarClipDesdeJson(const std::string & rutaAbsoluta,ClipAnimacion & out,std::string & error)` | `nombre`、`bucle`、リスト `keyframes` を持つ JSON ファイルから `ClipAnimacion` を読み込み、型、サイズ、時刻が有限かつ負でないことを検証する。成功すると `true` を返して `out` に書き込み、ファイルを開けない場合、JSON が有効なオブジェクトでない場合、またはいずれかのフィールドが不正な場合は、`error` に理由を設定して `false` を返す。 |
| `bool guardarClipAJson(const std::string & rutaAbsoluta,const ClipAnimacion & clip,std::string & error)` | クリップをインデント付き JSON（バージョン、名前、ループ、時間順に並べたキーフレームとそのチャンネルおよびイージング）で保存する。親フォルダーがなければ作成する。いずれかの時間が負または有限でない場合、あるいはフォルダーの作成やファイルの書き込みができない場合は `false` を返し、理由を `error` に格納する。 |

## [`Animacion/ClipAnimacion.cpp`](../../FunshiEngineGL/src/Animacion/ClipAnimacion.cpp)

### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `float aplicarEasing(float t,EasingAnimacion easing)` | [0, 1] に切り詰めた正規化係数 `t` に easing カーブを適用する。`EasingAnimacion::Suave` では smoothstep 補間 `t²(3 − 2t)` を返し、`Lineal` では `t` をそのまま返す。 |
| `glm::quat rotacionACuaternion(const float r[4])` | `[ánguloEnGrados, ejeX, ejeY, ejeZ]` 形式の回転を、軸を正規化してクォータニオンに変換する。軸の長さがほぼ 0 の場合は Y 軸を使う。 |
| `void cuaternionARotacion(const glm::quat & qIn,float out[4])` | クォータニオンを `[ánguloEnGrados, ejeX, ejeY, ejeZ]` の形式に変換して `out` に書き込む。正規化し、`w` を非負に強制し、角度がほぼゼロの場合は Y 軸を使う。 |
| `bool leerVectorFloat(const nlohmann::json & arr,int n,float * out)` | JSON リストからちょうど `n` 個の数値を `out` に読み込む。値がサイズ `n` の JSON リストでない場合や、いずれかの要素が数値でないか有限でない場合は `false` を返す。 |
| `const char * nombreEasing(EasingAnimacion e)` | シリアライズ用にイージングのテキスト名を返す。`EasingAnimacion::Suave` の場合は `"suave"`、それ以外の場合は `"lineal"` である。 |
| `bool keyframesOrdenados(const std::vector<KeyframeTransform> & keyframes)` | キーフレームの時間が減少せず、NaN を含まない場合に `true` を返す。 |

## [`Animacion/Esqueleto.h`](../../FunshiEngineGL/src/Animacion/Esqueleto.h)

### `struct Hueso`

スキニングされたスケルトンのボーン。名前とバインドポーズの逆行列（Assimp がインポートした `offsetMatrix`）を持つ。

### `struct NodoEsqueleto`

スケルトン階層のノード。名前、ローカル変換、関連付けられたボーンのインデックス、親のインデックスを持つ。ノードは前順（preorder）で格納されるため、親のインデックスは常に子より小さい。`-1` はボーンなしまたは親なしを示す。

### `struct ClaveVec3`

`glm::vec3`（位置またはスケール）のアニメーションキー。ティック単位の時刻を持つ。

### `struct ClaveQuat`

回転（`glm::quat`）のアニメーションキー。ティック単位の時刻を持つ。

### `struct CanalHueso`

クリップ内のスケルトンノード 1 つのアニメーショントラック。ノード名と、位置・回転・スケールのキーのリストを持つ。

### `struct ClipEsqueletico`

インポートされたスケルタルアニメーションクリップ（Assimp の `aiAnimation` に相当）。名前、ティック単位の長さ、1 秒あたりのティック数、アニメーションされるノードごとの `CanalHueso` を持つ。

| 関数 | 説明 |
|---|---|
| `float duracionSegundos() const` | ティックを `ticksPorSegundo`（正でない場合は 25）で割って、クリップの長さを秒単位で返す。ティック単位の長さが正でない場合は 0 を返す。 |

### `struct DatosEsqueleto`

スキニングされたメッシュに関連付けられた完全なスケルトン。ルートのグローバル変換の逆行列、名前→インデックスのマップを伴うボーンテーブル、前順のノード階層、インポートされたクリップを持つ。`EvaluadorEsqueleto` の入力となる。

| 関数 | 説明 |
|---|---|
| `int buscarClip(const std::string & nombre) const` | 名前でクリップを探し、`clips` 内のインデックスを返す。存在しない場合は -1 を返す。 |

## [`Animacion/EvaluadorEsqueleto.h`](../../FunshiEngineGL/src/Animacion/EvaluadorEsqueleto.h)

### `class EvaluadorEsqueleto`

静的メソッドを持つ CPU 上のスケルタルポーズ評価器。1 つのクリップ、または 2 つのクリップのブレンドについて、各ボーンの最終スキニング行列（`inversaRaizGlobal × global del nodo × offsetMatrix`）を OpenGL に依存せずに計算する。

| 関数 | 説明 |
|---|---|
| `static void evaluarPose(const DatosEsqueleto & esqueleto,int indiceClip,float tiempoSegundos,bool bucle,std::vector<glm::mat4> & outMatrices,std::vector<glm::mat4> * outGlobalesHuesos=nullptr,bool ignorarRootMotion=false,Memoria * memoria=nullptr,CacheEsqueleto * cache=nullptr)` | 階層を先行順に走査して `tiempoSegundos` におけるクリップを評価し、ボーンごとのスキニング行列（最大 `kMaxHuesos`）を `outMatrices` に書き込む。`outGlobalesHuesos` が渡された場合は各ボーンのグローバルな姿勢も保存する。クリップのインデックスが無効な場合はレストポーズを評価し、`ignorarRootMotion` ではルートボーンのレストポーズの平行移動を保持する。`memoria` を渡すと、新しく作る代わりにその作業用ベクターを再利用する。`cache` がある場合は、各ノードのチャンネル、各チャンネルのキーが整列しているかどうか、ボーンのルートノードをそこから取り、不足分を補う。キーが整列していれば区間を二分探索で求める。 |
| `static void evaluarPoseConBlend(const DatosEsqueleto & esqueleto,int indiceClipA,float tiempoA,bool bucleA,int indiceClipB,float tiempoB,bool bucleB,float factorBlend,std::vector<glm::mat4> & outMatrices,std::vector<glm::mat4> * outGlobalesHuesos=nullptr,bool ignorarRootMotion=false,Memoria * memoria=nullptr,CacheEsqueleto * cache=nullptr)` | 2 つのクリップを評価し、[0, 1] に切り詰めた `factorBlend` に従って、そのローカルチャンネルを TRS ごとに（位置とスケールは線形補間、回転は slerp）ブレンドする。0 は A のみ、1 は B のみに相当する。両端の値や負のインデックスの場合は `evaluarPose` に委譲する。一方のクリップにチャンネルがないノードはレスト時の変換を使う。`memoria` を渡すと、新しく作る代わりにその作業用ベクターを再利用する。`cache` がある場合は、各ノードのチャンネル、各チャンネルのキーが整列しているかどうか、ボーンのルートノードをそこから取り、不足分を補う。キーが整列していれば区間を二分探索で求める。 |

### `struct EvaluadorEsqueleto::Memoria`

評価用の任意の作業メモリ。ノードのグローバル変換と、ノード名順（同名の場合はクリップ内の位置順）に並べたクリップ A と B のチャンネルを持つ。`AnimadorEsqueletico` のように頻繁に呼び出す側がこれを保持し、ベクターの容量を再利用する。呼び出し間で結果は保持しない。

### `struct EvaluadorEsqueleto::CacheEsqueleto`

評価の間で変わらない、スケルトンから導かれるデータ。クリップごとに各ノードのチャンネルと、各チャンネルの位置・回転・スケールのキーが時間順に並んでいるかどうか、さらにボーンのルートノードを持つ。評価が初めて必要としたときに計算される。渡す側は、評価するスケルトンに対応し、埋められて以降そのスケルトンが変更されていないことを保証する。

| 関数 | 説明 |
|---|---|
| `void reiniciar()` | 別のスケルトンで使うためにキャッシュを空にする。すべてのクリップのデータとルートノードを破棄する。 |

### `struct EvaluadorEsqueleto::CacheEsqueleto::Clip`

キャッシュ内のクリップのデータ。計算済みかどうか、`ClipEsqueletico::canales` における各ノードのチャンネルのインデックス（同じノードに複数ある場合は最後のもの、ない場合は -1）、チャンネルごとの整列済みキーのビット（1 位置、2 回転、4 スケール）を持つ。

## [`Animacion/EvaluadorEsqueleto.cpp`](../../FunshiEngineGL/src/Animacion/EvaluadorEsqueleto.cpp)

### `struct (無名)::TrsLocal`

スケルタルチャンネルのサンプリングとブレンドで使用される、平行移動・回転（クォータニオン）・スケールへのローカル分解。

### `struct (無名)::CanalesDeClip`

クリップについて各ノードのチャンネルを探す仕組み。キャッシュのノード別テーブルと整列済みキーのビットを使い、キャッシュがない場合は名前順に並べたチャンネルの索引を使う。

| 関数 | 説明 |
|---|---|
| `const CanalHueso * canalDe(std::size_t nodo,const std::string & nombre) const` | ノード `nodo`（名前 `nombre`）のチャンネルを、キャッシュのテーブルから、キャッシュがない場合は索引を名前で探して返す。チャンネルがない場合は `nullptr` を返す。 |
| `std::uint8_t ordenDe(const CanalHueso & canal) const` | キャッシュにあるチャンネルの整列済みキーのビットを返す。キャッシュがない場合は 0（線形探索）を返す。 |

### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `float tiempoEnTicks(const ClipEsqueletico & clip,float tiempoSegundos,bool bucle)` | 秒単位の時間をクリップの tick に変換する（クリップが正の値を定義しない場合は 1 秒あたり 25 tick）。`bucle` の場合は結果を長さの範囲内にラップし、ループなしの場合は [0, 長さ] に切り詰める。クリップに長さがない場合は 0 を返す。 |
| `glm::vec3 muestrearVec3(const std::vector<ClaveVec3> & claves,float ticks,const glm::vec3 & porDefecto,bool ordenadas)` | `ClaveVec3` キーのリストを `ticks` で、それを挟む 2 つのキー間の線形補間によりサンプリングする。範囲外では端のキーを返し、リストが空の場合は `porDefecto` を返す。`ordenadas` の場合は区間を二分探索で求める（線形探索と同じ区間）。 |
| `glm::quat muestrearQuat(const std::vector<ClaveQuat> & claves,float ticks,bool ordenadas)` | 回転キーのリストを `ticks` で、隣接するキー間の slerp によりサンプリングし、正規化したクォータニオンを返す。範囲外では端のキーを返し、リストが空の場合は単位クォータニオンを返す。`ordenadas` の場合は区間を二分探索で求める。 |
| `TrsLocal descomponerMat4(const glm::mat4 & m)` | 4×4 行列を平行移動、スケール（各列の長さ）、回転（スケールを除いた列から得た正規化クォータニオン）に分解する。 |
| `glm::mat4 componerMat4(const TrsLocal & trs)` | `TrsLocal` から、平行移動 × 回転 × スケールの順で 4×4 行列を合成する。 |
| `TrsLocal muestrearCanal(const CanalHueso & canal,float ticks,std::uint8_t ordenadas)` | `CanalHueso` の位置、回転、スケールのキーを `ticks` でサンプリングし、結果の `TrsLocal` を返す。デフォルトでは位置は 0、スケールは 1 である。`ordenadas` はビット（1 位置、2 回転、4 スケール）で、どのキーのリストが時間順に並んでいるかを示す。 |
| `void indexarCanales(const ClipEsqueletico * clip,std::vector<std::pair<const std::string *,const CanalHueso * >> & indice)` | クリップのチャンネルをノード名順（同名の場合はクリップ内の位置順）に並べて `indice` に入れる（容量は再利用する）。`clip` が `nullptr` の場合は空にする。 |
| `const CanalHueso * buscarCanal(const std::vector<std::pair<const std::string *,const CanalHueso * >> & indice,const std::string & nombre)` | `indice` を二分探索してノード `nombre` のチャンネルを探す。クリップにそのノードのチャンネルが複数ある場合は最後のものを返す。ない場合は `nullptr` を返す。 |
| `int encontrarIndiceNodoRaizHueso(const DatosEsqueleto & esqueleto)` | ボーンを持つ祖先が 1 つもない、ボーンを持つ最初のノード（ボーン階層のルート）のインデックスを返す。存在しない場合は -1 を返す。 |
| `template<class Clave> bool clavesOrdenadas(const std::vector<Clave> & claves)` | キーの時間が減少せず、NaN を含まない場合に `true` を返す。 |
| `template<class Clave> std::size_t buscarTramo(const std::vector<Clave> & claves,float ticks,bool ordenadas)` | `ticks < claves[i + 1].tiempo` となる最初のインデックス `i` を返し、ない場合は `claves.size() - 1` を返す。`ordenadas` でキーが 8 個以上ある場合は二分探索で求め、結果は線形走査と同じである。 |
| `CanalesDeClip prepararCanales(const DatosEsqueleto & esqueleto,int indiceClip,const ClipEsqueletico * clip,IndiceCanales & indice,EvaluadorEsqueleto::CacheEsqueleto * cache)` | クリップ `indiceClip` のチャンネル探索を準備する（インデックスが無効な場合 `clip` は `nullptr`）。`cache` がある場合は、`indice` を作業メモリとして、クリップごとに一度だけ各ノードのチャンネルと整列済みキーのビットを計算する。キャッシュがない場合は、名前順に並べたチャンネルを `indice` に入れる。 |
| `int indiceNodoRaiz(const DatosEsqueleto & esqueleto,EvaluadorEsqueleto::CacheEsqueleto * cache)` | ボーンのルートノード（`encontrarIndiceNodoRaizHueso`）を返す。キャッシュが渡された場合はそこから取り、そこに保存する。 |

## [`Animacion/GeometriaGrafoAnimacion.h`](../../FunshiEngineGL/src/Animacion/GeometriaGrafoAnimacion.h)

### `struct GeometriaGrafoAnimacion::Vec2Anim`

アニメーショングラフエディタのジオメトリで使用される `float` の 2D ベクトル。

### `struct GeometriaGrafoAnimacion::RectNodoAnim`

アニメーショングラフのノードの軸平行矩形。ノードの識別子と最小・最大の境界を持つ。

| 関数 | 説明 |
|---|---|
| `Vec2Anim centro() const` | 矩形の中心点を返す。 |

### `struct GeometriaGrafoAnimacion::GeometriaArcoAnim`

2 次ベジェ曲線として計算されたグラフのトランジションのジオメトリ。トランジションとその状態の識別子、始点・制御点・終点、曲線の中点、中心間の中点、中点と終点における接線、制御点が手動かどうかを持つ。

### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `Vec2Anim anclajeBordeRect(const RectNodoAnim & rect,Vec2Anim objetivo)` | 矩形の中心から `objetivo` へ向かうレイと矩形の境界との交点を求め、そのアンカー点を返す。矩形が縮退している場合は中心を返し、目標が中心と一致する場合は右辺の中点を返す。 |
| `Vec2Anim evaluarCuadratica(Vec2Anim p0,Vec2Anim q,Vec2Anim p2,float t)` | 点 `p0`、`q`、`p2` の 2 次ベジェ曲線をパラメータ `t` で評価し、得られた点を返す。 |
| `float distanciaPuntoSegmento(Vec2Anim p,Vec2Anim a,Vec2Anim b)` | 点 `p` から線分 `a`–`b` までの最小ユークリッド距離を返す。線分が縮退している場合は `a` までの距離を返す。 |
| `int hitPuertoSalida(const std::vector<RectNodoAnim> & nodosPantalla,float mouseX,float mouseY,float zoom)` | 画面座標でポインターの下に出力ポート（右端）があるノードを検出する。`zoom` に応じて大きくなる許容半径と側方の帯を使い、ノードを逆 z 順に走査する。ノードの識別子を返し、該当がない場合は 0 を返す。 |
| `int buscarDestinoTransicion(const std::vector<RectNodoAnim> & nodosPantalla,int desdeId,float mouseX,float mouseY,float zoom,bool permitirAutoTransicion=false)` | トランジションをドロップした際の遷移先ノードを探す。まずポインタを内部に含むノードを探し、なければノードの周囲のマージン内、または左側の入力ポートの周囲の半径内で最も近いノードを探す（どちらも `zoom` でスケールされる）。「任意の状態」と、`permitirAutoTransicion` が `true` でない限り遷移元ノードは除外する。遷移先が見つからない場合は 0 を返す。 |
| `std::vector<GeometriaArcoAnim> calcularGeometriasTransiciones(const GrafoAnimacion & grafo,float anchoNodo,float altoNodo,float anchoAny,float altoAny)` | グラフの各トランジションの `GeometriaArcoAnim` をワールド座標で計算する。双方向または平行なトランジションは垂直方向のオフセットで自動的に離し、自己トランジションは上辺の上にループとして描き、保存された手動オフセットを尊重する。状態が存在しないトランジションは省略する。 |
| `void calcularOffsetDesdePuntoMedio(const RectNodoAnim & rectA,const RectNodoAnim & rectB,Vec2Anim puntoMedioObjetivoMundo,float & outOffsetX,float & outOffsetY)` | 曲線が `t = 0.5` で `puntoMedioObjetivoMundo` を通るよう、中心間の中点に対する制御点のオフセットを `outOffsetX` と `outOffsetY` に計算する。自己トランジションでは直接解き、それ以外では各ノードの境界に端点を再アンカーしながら 4 回反復する。 |
| `int hitTransicionPantalla(const std::vector<GeometriaArcoAnim> & arcosMundo,float origenX,float origenY,float zoom,float mouseX,float mouseY,float umbralPx=10.0f)` | 各アークを `origenX`、`origenY`、`zoom` で画面座標に変換して 20 個の線分で近似し、`umbralPx` 未満でポインターに最も近いトランジションの識別子を返す。しきい値内に収まるものがない場合は 0 を返す。 |

## [`Animacion/GeometriaGrafoAnimacion.cpp`](../../FunshiEngineGL/src/Animacion/GeometriaGrafoAnimacion.cpp)

### `struct GeometriaGrafoAnimacion::(無名)::ClavePar`

トランジションの遷移元と遷移先の識別子のペアからなるキー。同じ状態間のトランジションをグループ化するのに使用される。

| 関数 | 説明 |
|---|---|
| `bool operator ==(const ClavePar & o) const` | 2 つの `ClavePar` を比較する。送信元と送信先の両方が一致する場合に `true` を返す。 |

### `struct GeometriaGrafoAnimacion::(無名)::HashClavePar`

`ClavePar` 用のハッシュファンクタ。2 つの識別子を `std::size_t` に結合する。

| 関数 | 説明 |
|---|---|
| `std::size_t operator ()(const ClavePar & k) const` | 送信元の識別子を 32 ビットシフトし、送信先の識別子と XOR で組み合わせてキーのハッシュを計算する。 |

### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `Vec2Anim normalizar(Vec2Anim v,Vec2Anim respaldo)` | ベクトル `v` を正規化する。長さがほぼゼロの場合は `respaldo` を返す。 |
| `float distanciaPuntoRect(float px,float py,const RectNodoAnim & r)` | 点 (`px`, `py`) から矩形 `r` までのユークリッド距離を返す。点が内側にある場合は 0 である。 |
| `bool obtenerRectMundo(const GrafoAnimacion & grafo,int id,float anchoNodo,float altoNodo,float anchoAny,float altoAny,RectNodoAnim & out)` | ノード `id` のワールド座標での矩形を `out` に取得する。`kIdCualquierEstado` の場合は「Cualquier Estado」ノードの位置とその固有のサイズを使い、状態の場合はその位置とノードサイズを使う。状態が存在しない場合は `false` を返す。 |

## [`Animacion/GrafoAnimacion.h`](../../FunshiEngineGL/src/Animacion/GrafoAnimacion.h)

### `enum TipoParametroAnimacion`

アニメーショングラフのパラメータの型：`Bool`、`Int`、`Float` または `Trigger`（トランジションの発火時に消費されるブール値）。

### `struct ParametroAnimacion`

`GrafoAnimacion` で宣言されたパラメータ。名前、型、ブール・整数・浮動小数点の初期値を持つ。

### `enum TipoEstadoAnimacion`

グラフの状態が再生するアニメーションの種類：`Sprite2D`（`Animador2D` を使うスプライトシート）、`Transform`（`.anim.json` クリップ）または `Esqueletico`（スケルトンのクリップ）。

### `struct EstadoAnimacion`

`GrafoAnimacion` の状態。識別子、名前、エディタ上の位置、初期状態かどうか、種類を持つ。スプライトシートの設定（テクスチャ、列数、行数、フレーム範囲、fps）とクリップの設定（パスまたは名前、速度、ブレンド時間、ループ）を保持する。

### `enum OperadorCondicionAnim`

トランジション条件の比較演算子：`EsTrue`、`EsFalse`、`Igual`、`Distinto`、`Mayor`、`MayorIgual`、`Menor`、`MenorIgual` または `Disparado`（トリガー用）。

### `struct CondicionTransicionAnim`

名前で指定したパラメータを演算子と整数または浮動小数点のしきい値で比較するトランジション条件。

### `struct TransicionAnimacion`

グラフの 2 つの状態間のトランジション（`desdeId` が `kIdCualquierEstado` に等しい場合は「任意の状態」から出発することを示す）。クリップの終了を待つかどうか、ブレンド時間、すべて満たす必要がある条件のリスト、エディタ上の円弧の任意の手動オフセットを定義する。

### `struct GrafoAnimacion`

シリアライズ可能なアニメーション状態グラフ。名前、「任意の状態」ノードの位置、パラメータ、状態、トランジションを持つ。識別子または名前による検索と識別子の生成を提供する。`MaquinaEstadosAnimacion` が評価し、グラフのビジュアルエディタが編集する。

| 関数 | 説明 |
|---|---|
| `int siguienteIdEstado() const` | 空いている状態識別子、すなわち状態の最大識別子に 1 を加えた値を返す。 |
| `int siguienteIdTransicion() const` | 空いている遷移識別子、すなわち遷移の最大識別子に 1 を加えた値を返す。 |
| `const EstadoAnimacion * buscarEstado(int id) const` | 識別子で状態を探し、それへの const ポインタを返す。存在しない場合は `nullptr` を返す。 |
| `EstadoAnimacion * buscarEstado(int id)` | 識別子で状態を探し、それへの変更可能なポインタを返す。存在しない場合は `nullptr` を返す。 |
| `const EstadoAnimacion * buscarEstadoPorNombre(const std::string & nombre) const` | 指定された名前を持つ最初の状態を探し、それへのポインタを返す。存在しない場合は `nullptr` を返す。 |
| `const EstadoAnimacion * estadoInicial() const` | 初期状態としてマークされた最初の状態を返す。どれもマークされていなければ最初の状態を返し、グラフが状態を持たない場合は `nullptr` を返す。 |
| `const ParametroAnimacion * buscarParametro(const std::string & nombre) const` | 名前でパラメータを探し、それへの const ポインタを返す。存在しない場合は `nullptr` を返す。 |
| `ParametroAnimacion * buscarParametro(const std::string & nombre)` | 名前でパラメータを探し、それへの変更可能なポインタを返す。存在しない場合は `nullptr` を返す。 |
| `static GrafoAnimacion crearPorDefecto(const std::string & nombre="Controlador")` | 指定した名前（空の場合は `"Controlador"`）で、識別子 1 の "Idle" という名前の `Sprite2D` 初期状態を 1 つだけ持つグラフを作成する。 |

### `class MaquinaEstadosAnimacion`

`GrafoAnimacion` の実行時評価器。グラフを所有せず参照のみを持つ。ブール・整数・浮動小数点・トリガーの各パラメータの現在値とアクティブな状態を保持し、フレームごとにトランジションを評価する。遷移の条件は最初に評価されるときに値とパラメータのインデックスへ解決され、遷移は遷移元の状態ごとにまとめられる。

| 関数 | 説明 |
|---|---|
| `void reiniciarConGrafo(const GrafoAnimacion * grafo)` | マシンを指定されたグラフに関連付けて状態をリセットする。各パラメータの初期値を型に応じてロードし、トリガーを `false` にし、グラフの初期状態をアクティブにする（グラフがない場合や状態を持たない場合は 0）。解決済みのインデックスを無効にする。 |
| `void actualizarReferenciaGrafo(const GrafoAnimacion * grafo)` | パラメータをリセットせずに参照先のグラフを変更する。アクティブな状態が新しいグラフに存在しない場合は初期状態に移り、`nullptr` の場合はアクティブな状態を 0 にする。解決済みのインデックスを無効にする。 |
| `void setBool(const std::string & nombre,bool valor)` | ブール型パラメータ `nombre` の値を割り当てる。 |
| `void setInt(const std::string & nombre,int valor)` | 整数型パラメータ `nombre` の値を割り当てる。 |
| `void setFloat(const std::string & nombre,float valor)` | 浮動小数点型パラメータ `nombre` の値を割り当てる。有限でない値は無視する。 |
| `void dispararTrigger(const std::string & nombre)` | トリガー `nombre` を有効にする。遷移がそれを消費するか `limpiarTriggers` が呼ばれるまで有効なままになる。 |
| `void limpiarTriggers()` | すべてのトリガーを `false` にする。 |
| `bool getBool(const std::string & nombre,bool defecto=false) const` | 真偽値パラメータ `nombre` の現在値を返す。登録されていない場合は `defecto` を返す。 |
| `int getInt(const std::string & nombre,int defecto=0) const` | 整数パラメータ `nombre` の現在値を返す。登録されていない場合は `defecto` を返す。 |
| `float getFloat(const std::string & nombre,float defecto=0.0f) const` | 浮動小数点パラメータ `nombre` の現在値を返す。登録されていない場合は `defecto` を返す。 |
| `int estadoActualId() const` | アクティブな状態の識別子を返す（ない場合は 0）。 |
| `const EstadoAnimacion * estadoActual() const` | 参照しているグラフのアクティブな状態を返す。グラフやアクティブな状態がない場合は `nullptr` を返す。 |
| `std::string nombreEstadoActual() const` | アクティブな状態の名前を返す。ない場合は空文字列を返す。 |
| `bool forzarEstadoPorId(int id)` | 遷移を評価せずに、識別子 `id` の状態を直接有効にする。グラフがない場合や状態が存在しない場合は `false` を返す。 |
| `bool forzarEstadoPorNombre(const std::string & nombre)` | 指定した名前を持つ最初の状態を直接有効にする。グラフがない場合や状態が存在しない場合は `false` を返す。 |
| `bool evaluarTransiciones(bool clipFinalizado,float * blendOut=nullptr)` | まずアクティブな状態から出る遷移を、次に「Any State」からの遷移を評価し、すべての条件を満たす最初のものを適用する（`clipFinalizado` で `esperarFinClip` を考慮する。条件のない遷移はクリップの終了時にのみ発火する）。適用時にはそのトリガーを消費し、状態を変更し、`blendOut` が null でなければブレンドの長さを書き込んで、`true` を返す。事前に、インデックスが無効な場合やパラメータまたは遷移の数が変わった場合はインデックスを解決し、遷移元の状態ごとにまとめた遷移をグラフの順に走査する。 |
| `void invalidarIndices()` | 次の評価でパラメータと遷移のインデックスを解決し直すようにする。参照しているグラフがその場で変更されたときに呼ぶ。 |
| `bool cumpleCondicion(const CondicionTransicionAnim & cond,const CondicionResuelta & resuelta) const` | 解決済みの条件をパラメータの現在値に対して評価する。現在値がない場合は宣言されたパラメータの初期値を使う。パラメータの型（整数、真偽値、または等価判定に許容誤差 1e-4 を用いる浮動小数点）に応じて比較し、条件を満たす場合は `true` を返す。 |
| `void consumirTriggersDe(std::size_t transicion)` | そのインデックスの遷移の `Disparado` 条件で使われるトリガーを `false` にする。 |
| `int indiceValores(const std::string & nombre)` | 名前の現在値のインデックスを返す。まだ存在しない場合は（すべて未設定として）作成する。 |
| `const ValoresParametro * buscarValores(const std::string & nombre) const` | 名前の現在値を返す。存在しない場合は `nullptr` を返す。 |
| `int indiceParametro(const std::string & nombre) const` | その名前を持つ最初に宣言されたパラメータのインデックスを返す。ない場合は -1 を返す。 |
| `CondicionResuelta resolverCondicion(const CondicionTransicionAnim & cond) const` | 値を作成せずに条件を名前で解決する。インデックスの解決後に条件の数が変わった遷移で使われる。 |
| `void asegurarIndices()` | インデックスが無効な場合や、グラフのパラメータまたは遷移の数が変わった場合に、すべての遷移の条件を解決し、遷移元の状態ごとにまとめる。 |
| `bool condicionesResueltas(std::size_t transicion) const` | 遷移の解決済み条件が、現在の条件の数とまだ一致する場合に `true` を返す。 |

### `struct MaquinaEstadosAnimacion::ValoresParametro`

パラメータ名の現在値。型（真偽値、整数、浮動小数点、トリガー）ごとに 1 つずつあり、それぞれ設定済みか未設定かを持つ。未設定の場合、読み取りはデフォルト値を使う。

### `struct MaquinaEstadosAnimacion::CondicionResuelta`

解決済みの条件。そのパラメータの現在値のインデックスと、その名前を持つ最初に宣言されたパラメータのインデックス（ない場合は -1）を持つ。

### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `bool cargarGrafoAnimacionDesdeJson(const std::string & rutaAbsoluta,GrafoAnimacion & out,std::string & error)` | JSON から `GrafoAnimacion` を読み込み、各フィールドにデフォルト値と最小値の制限を適用する（列数と行数は 1 以上、fps は 0.1 以上、速度とブレンドは非負）。名前のないパラメータ、パラメータのない条件、遷移先のない遷移は破棄する。ファイルを開けない場合や JSON オブジェクトでない場合は、`error` に理由を設定して `false` を返す。 |
| `bool guardarGrafoAnimacionAJson(const std::string & rutaAbsoluta,const GrafoAnimacion & grafo,std::string & error)` | グラフをインデント付き JSON（バージョン、名前、「Cualquier Estado」の位置、パラメーター、ステート、条件付きのトランジション）にシリアライズし、親フォルダーを作成したうえで `rutaAbsoluta` に書き込む。フォルダーの作成やファイルの書き込みができない場合は `false` を返し、理由を `error` に格納する。 |

## [`Animacion/GrafoAnimacion.cpp`](../../FunshiEngineGL/src/Animacion/GrafoAnimacion.cpp)

### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `const char * tipoParamATexto(TipoParametroAnimacion t)` | シリアライズ用に、`TipoParametroAnimacion` のテキスト名（`"bool"`、`"int"`、`"float"`、または `"trigger"`）を返す。 |
| `TipoParametroAnimacion tipoParamDesdeTexto(const std::string & s)` | テキストを `TipoParametroAnimacion` に変換する。認識されない値はすべて `Bool` を返す。 |
| `const char * tipoEstadoATexto(TipoEstadoAnimacion t)` | シリアライズ用に、`TipoEstadoAnimacion` のテキスト名（`"sprite2d"`、`"transform"`、または `"esqueletico"`）を返す。 |
| `TipoEstadoAnimacion tipoEstadoDesdeTexto(const std::string & s)` | テキストを `TipoEstadoAnimacion` に変換する。認識されない値はすべて `Sprite2D` を返す。 |
| `const char * operadorATexto(OperadorCondicionAnim op)` | シリアライズ用に `OperadorCondicionAnim` のテキスト（`"es_true"`、`"es_false"`、`"=="`、`"!="`、`">"`、`">="`、`"<"`、`"<="`、または `"disparado"`）を返す。 |
| `OperadorCondicionAnim operadorDesdeTexto(const std::string & s)` | テキストを `OperadorCondicionAnim` に変換する。認識できない値の場合は `EsTrue` を返す。 |
