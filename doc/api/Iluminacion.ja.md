# API リファレンス — Iluminacion

[Español](Iluminacion.md) · [English](Iluminacion.en.md) · [Português](Iluminacion.pt.md) · [Русский](Iluminacion.ru.md) · [Deutsch](Iluminacion.de.md) · **日本語**

CPU でのライティング計算。`LightSystem` はシーンのライトのデータを抽出し、`SeleccionLuces` は各描画に影響するライトを選び、`MatrizLuz` は方向ライト、スポット、キューブのシャドウマップのビュー行列と投影行列を構築する。

`FunshiEngineGL/src/` の各ファイルについて、そのクラス・構造体・共用体・列挙型を示し、各型の下にすべてのメンバー関数の表を置きます。型に属さない関数(フリー関数、名前空間レベルの関数、ファイル内部の関数)は各ファイルの末尾に示します。

## [`Iluminacion/LightSystem.h`](../../FunshiEngineGL/src/Iluminacion/LightSystem.h)

### `struct LightData`

shader の uniform としてアップロードできる状態のシーンのライトの CPU 上の記述。種類（0 ディレクショナル、1 ポイント、2 スポット）、ワールド内の位置（ディレクショナルでは方向）、方向、環境色・拡散色・鏡面色、定数・一次・二次の減衰係数、度単位のスポットのカットオフ角を持つ。

### `class LightSystem`

OpenGL の状態を持たない CPU 上のライティングサブシステム。シーンのオブジェクトを走査し、アクティブな `Light` コンポーネントを取得し、ライトごとに 1 つの `LightData` をレンダラー向けに出力する。グローバルな環境光を保持し、描画あたりの最大ライト数 `kMaxLights`（16）を定義する。

| 関数 | 説明 |
|---|---|
| `LightSystem()` | デフォルトコンストラクタ。グローバル環境光を淡いグレー (0.15, 0.15, 0.15, 1) にする。 |
| `~LightSystem() = default` | デフォルトのデストラクター。 |
| `void setGlobalAmbient(float r,float g,float b)` | グローバルな環境光の色をアルファ 1 で設定する。 |
| `const float * getGlobalAmbient() const` | グローバルな環境光の 4 つの RGBA 成分へのポインターを返す。 |
| `void collectLights(ListaDE<GameObject * > * objects,std::vector<LightData> & luces,std::vector<GameObject * > * duenos=nullptr) const` | `luces` を空にし、階層内でアクティブかつ `Light` を持つ各オブジェクトのデータを、リストの順序で件数の制限なく格納する。`duenos` を受け取った場合は、各ライトのオブジェクトをそれに並行して格納する。 |
| `void collectLights(SceneRegistry & registro,std::vector<LightData> & luces,std::vector<GameObject * > * duenos=nullptr) const` | リスト版と同じだが、レジストリのシーンのオブジェクトを対象とし、すべてのオブジェクトではなくその `Light` のビュー (ライトを持つオブジェクトだけを線形ビューの順序で) を走査する。 |

## [`Iluminacion/LightSystem.cpp`](../../FunshiEngineGL/src/Iluminacion/LightSystem.cpp)

### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `void rotarAdelante(float anguloGrados,const float * eje,float out[3])` | 前方ベクトル (0, 0, -1) を指定された軸まわりに度単位の角度で回転させ（ロドリゲスの公式）、結果を `out` に書き込む。角度が 0 の場合や軸がほぼ 0 の場合は (0, 0, -1) のままにする。 |
| `void extraerDatosLuz(Light * light,Transform * transform,LightData & out)` | `Light` コンポーネントの種類、環境光・拡散・鏡面反射の色、減衰、カットオフ角、グローバルな transform の位置、およびポイントライト以外では回転させた前方方向で `LightData` を埋める。ディレクショナルライトでは位置に方向を格納する。 |
| `void recogerLuces(ListaDE<GameObject * > * objetos,SceneRegistry * registro,std::vector<LightData> & luces,std::vector<GameObject * > * duenos)` | `luces` (と `duenos`) を空にし、`objetos` の順序で `Light` を持つアクティブなオブジェクトのライトを集める。`registro` が所有者であればライトのビューを使う。`collectLights` の 2 つのオーバーロードが共有する。 |

## [`Iluminacion/MatrizLuz.h`](../../FunshiEngineGL/src/Iluminacion/MatrizLuz.h)

### `struct FocoLuz`

ライトがシャドウマップを投影する正射影フラスタムのパラメータ。位置、単位方向ベクトル、半辺長（`radio`）、ニア面とファー面を持つ。

### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `glm::mat4 vistaLuz(const glm::vec3 & posicion,const glm::vec3 & direccion)` | `posicion` から正規化した `direccion`（null の場合は下向き）を見るビュー行列を、垂直方向での縮退を避ける上方ベクトルとともに返す。 |
| `glm::mat4 proyeccionLuz(float radio,float cerca,float lejos)` | 一辺 `2*radio` のボックスのニアクリップ面とファークリップ面の間の正投影を返す。半径の最小値を 0.001 とし、ファークリップ面をニアクリップ面より前に強制する。 |
| `glm::mat4 matrizLuz(const FocoLuz & foco)` | スポットの完全な行列を返す。ライトのビューに正投影の投影を掛けたものである。 |
| `FocoLuz focoPosicional(const glm::vec3 & posicion,const glm::vec3 & direccion,float radio,float alcance)` | ライトの位置に配置し、指定した方向と半径、近平面 0.05、`alcance` に等しい遠平面を持つ `FocoLuz` を返す。 |
| `FocoLuz focoDireccional(const glm::vec3 & centro,const glm::vec3 & direccion,float radio,float alcance)` | ディレクショナルライト用の `FocoLuz` を返す。方向を正規化し、位置を中心から `alcance` 単位後方に置き、0.05 から `2*alcance` までの平面を使う。 |
| `glm::mat4 matrizDireccionalEstable(const glm::vec3 & centro,const glm::vec3 & direccion,float radio,float alcance,int resolucion)` | シャドウがテクセル単位でのみ移動するよう、中心をライト空間で `resolucion` のマップのテクセルグリッドに丸めたディレクショナルライトの行列を返す。解像度が正でない場合は丸めない。 |
| `glm::mat4 matrizDireccionalEnvolvente(const glm::vec3 & centro,const glm::vec3 & direccion,float radio,int resolucion,float profMin,float profMax)` | テクセルグリッドに揃えた中心の周りの一辺 `2*radio` のボックスと、方向に沿った `profMin` から `profMax` までの深度を、マージン付きで包含するディレクショナルライトの行列を返す。範囲が無効な場合は ±`radio` を使う。 |
| `bool cajaFueraDelVolumen(const glm::mat4 & matriz,const glm::vec3 & minimo,const glm::vec3 & maximo)` | ワールドボックスの 8 つのコーナーが、行列のクリップ座標において、ボリュームの同じ平面の外側にある場合に `true` を返す。ボリュームに触れていないボックスを内側とみなすことはあるが、その逆はない。 |
| `glm::vec3 centroSombraDireccional(const glm::vec3 & posicionCamara,const glm::vec3 & frenteCamara,float alturaPlano,float radio)` | ディレクショナルシャドウの中心を返す。カメラが下を向いていて距離が半径の 20 倍以内であれば、カメラの視線が高さ `alturaPlano` の水平面と交わる点を、それ以外の場合はカメラの前方半径の半分の位置にある点を返す。 |
| `float campoSpotGrados(float anguloCorteGrados)` | スポットライトの透視投影の視野角（度）を返す。カットオフ角の 2 倍に 4 度を加え、2 から 170 の範囲に制限したものである。 |
| `glm::mat4 matrizLuzSpot(const glm::vec3 & posicion,const glm::vec3 & direccion,float anguloCorteGrados,float alcance)` | スポットライトの行列を返す。`campoSpotGrados` の視野、`planoCercanoLuz(alcance)` から `alcance` までのクリップ面を持つ正方形の透視投影に、ライトのビューを掛けたものである。 |
| `float planoCercanoLuz(float alcance)` | ライトの透視投影のニアクリップ面を返す。到達距離の 0.2 % で、最小値は 0.05 である。 |
| `void matricesCaraCubo(const glm::vec3 & posicion,float alcance,glm::mat4 salida[kCarasCuboLuz])` | ポイントライトの 6 つの行列（ビューごとの 90 度の透視投影）を `salida` に書き込む。キューブマップの各面に 1 つずつ、OpenGL の規約の順序と上方ベクトル（+X、-X、+Y、-Y、+Z、-Z）で書き込む。 |

## [`Iluminacion/MatrizLuz.cpp`](../../FunshiEngineGL/src/Iluminacion/MatrizLuz.cpp)

### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `glm::vec3 auxiliarVista(const glm::vec3 & direccion)` | ライトのビュー用の補助的な上方向ベクトルを返す。方向がほぼ垂直であれば (0, 0, 1)、そうでなければ (0, 1, 0) である。 |
| `glm::vec3 direccionUnitaria(const glm::vec3 & direccion)` | 正規化した方向を返す。長さがほぼゼロの場合は (0, -1, 0) を返す。 |

## [`Iluminacion/SeleccionLuces.h`](../../FunshiEngineGL/src/Iluminacion/SeleccionLuces.h)

### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `float intensidadA(const LightData & luz,float distancia)` | 指定した距離でライトがもたらす強度（ディフューズまたはスペキュラーの最大成分）を、定数・線形・二次の減衰で割った値を返す。ディレクショナルライトでは距離に依存しない。 |
| `int seleccionar(const LightData * luces,int cantidad,const float centro[3],float radio,int salida[LightSystem::kMaxLights])` | 球（中心、半径）を伴う描画のために最大 `LightSystem::kMaxLights` 個のライトを選ぶ。まず十分な強度を持つ方向ライトを選び、次に球の縁で少なくとも `kUmbralLuz` を寄与する（かつコーンが球に触れる）ポイントライトとスポットライトを強いものから選ぶ。ソートしたインデックスを `salida` に書き込み、その数を返す。 |

## [`Iluminacion/SeleccionLuces.cpp`](../../FunshiEngineGL/src/Iluminacion/SeleccionLuces.cpp)

### `struct SeleccionLuces::seleccionar::Candidata`

描画の候補となるポイントライトまたはスポットライト。球の最も近い点における強度と、ライト配列内のインデックスを持つ。

### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `float maximo3(const float v[3])` | ベクトルの 3 つの成分のうち最大のものを返す。 |
| `bool fueraDelCono(const LightData & luz,const float centro[3],float radio)` | 球（中心、半径）がスポットライトの円錐の完全に外側にある場合、すなわち軸と中心のなす角が開き角に球の占める角度を加えた値を超える場合は `true` を返す。開き角が 90 度以上の場合や、ライトが球の内側にある場合は `false` を返す。 |
