# API リファレンス — Comandos

[Español](Comandos.md) · [English](Comandos.en.md) · [Português](Comandos.pt.md) · [Русский](Comandos.ru.md) · [Deutsch](Comandos.de.md) · **日本語**

Command パターンに基づくエディターの元に戻す/やり直しシステム。`IComando` は操作を定義し、`GestorComandos` は履歴を保持し、`ComandoAgrupado` は複数のコマンドを結合する。実装はオブジェクト、コンポーネント、変換、地形、tilemap、シーンプロパティを扱い、オブジェクトを id で参照する。

`FunshiEngineGL/src/` の各ファイルについて、そのクラス・構造体・共用体・列挙型を示し、各型の下にすべてのメンバー関数の表を置きます。型に属さない関数(フリー関数、名前空間レベルの関数、ファイル内部の関数)は各ファイルの末尾に示します。

## [`Comandos/ComandoAgrupado.h`](../../FunshiEngineGL/src/Comandos/ComandoAgrupado.h)

### `class ComandoAgrupado`

複数の `IComando` をまとめて履歴上の 1 つの操作として扱う複合コマンド。`ejecutar` は順にそれらを適用し、`deshacer` は逆順に元に戻す。

| 関数 | 説明 |
|---|---|
| `explicit ComandoAgrupado(std::string descripcion)` | 指定された説明で空のグループを作成する。 |
| `void agregar(std::unique_ptr<IComando> comando)` | 所有権を取得してコマンドをグループの末尾に追加する。null ポインタは無視する。 |
| `bool vacio() const` | グループがコマンドを含まない場合は `true` を返す。 |
| `std::size_t cantidad() const` | グループ内のコマンド数を返す。 |
| `void ejecutar() override` | グループのすべてのコマンドを追加された順に実行する。 |
| `void deshacer() override` | グループのすべてのコマンドを逆順に元に戻す。 |
| `std::string descripcion() const override` | グループの構築時に与えられた説明を返す。 |

## [`Comandos/Componentes/AgregarComponenteComando.h`](../../FunshiEngineGL/src/Comandos/Componentes/AgregarComponenteComando.h)

### `class AgregarComponenteComando`

`EditorController` を通じてシーンのオブジェクトにコンポーネントを追加する、元に戻せるコマンド。追加されていない間はコンポーネントを保持し、元に戻す際に回収する。オブジェクトは id で識別する。

| 関数 | 説明 |
|---|---|
| `AgregarComponenteComando(EditorController * ec,GameObject * obj,std::unique_ptr<Component> comp,SceneRegistry * sr)` | コンポーネントの所有権を取得し、対象オブジェクトの id と名前、コンポーネントの型の単純名を保存する。まだ追加はしない。 |
| `~AgregarComponenteComando() override = default` | デフォルトのデストラクター。コマンドがまだコンポーネントを所有していれば解放する。 |
| `void ejecutar() override` | id でオブジェクトを検索し、`EditorController::addComponent`（該当する場合は物理にも登録する）でコンポーネントを追加して、追加されたかどうかとそのポインターを記録する。エディター、レジストリ、オブジェクト、またはコンポーネントが欠けている場合は何もしない。 |
| `void deshacer() override` | コンポーネントが追加されていれば、オブジェクト内でそれを特定し（ポインターで、見つからなければ型名で）、`EditorController::extraerComponente` で取り出して所有権を取り戻す。 |
| `std::string descripcion() const override` | "Agregar componente: <componente> a <objeto>" というテキストを返す。 |

## [`Comandos/Componentes/AjustarPropiedadesEscenaComando.h`](../../FunshiEngineGL/src/Comandos/Componentes/AjustarPropiedadesEscenaComando.h)

### `class AjustarPropiedadesEscenaComando`

インスペクタから編集されたシーンのプロパティ（環境光、フォグ、重力、2D 背景）を変更する、元に戻せるコマンド。変更前後の完全な状態を保存し、適用のたびにルートコンポーネントを検索する。

| 関数 | 説明 |
|---|---|
| `AjustarPropiedadesEscenaComando(EditorController * editor,const funshi::escena::PropiedadesEscena & antes,const funshi::escena::PropiedadesEscena & despues)` | エディタと、変更前後のシーンのプロパティのコピーを保存する。 |
| `void ejecutar() override` | 変更後のプロパティを適用する。 |
| `void deshacer() override` | 変更前のプロパティを適用する。 |
| `std::string descripcion() const override` | シーンプロパティのコンポーネントのローカライズされたテキストを返す。 |
| `void aplicar(const funshi::escena::PropiedadesEscena & datos)` | エディタの現在のシーンのルートから `PropiedadesEscena` コンポーネントを取得し、指定されたデータを設定する。エディタまたはコンポーネントがない場合は何もしない。 |

## [`Comandos/Componentes/AjustarRectUIComando.h`](../../FunshiEngineGL/src/Comandos/Componentes/AjustarRectUIComando.h)

### `class AjustarRectUIComando`

シーンビューでマウスにより調整された Canvas 要素の `RectTransformUI` を変更する、元に戻せるコマンド。変更前後の完全な値を保存し、実行時には新しい値を再設定する。

| 関数 | 説明 |
|---|---|
| `AjustarRectUIComando(SceneRegistry * registro,int idObjeto,const funshi::escena::RectTransformUI & antes,const funshi::escena::RectTransformUI & despues)` | レジストリ、オブジェクトの id、変更前後の矩形を保存する。 |
| `void ejecutar() override` | 変更後の矩形を適用する。 |
| `void deshacer() override` | 変更前の矩形を適用する。 |
| `std::string descripcion() const override` | "Ajustar el rectangulo de interfaz del objeto <id>" を返す。 |
| `void poner(const funshi::escena::RectTransformUI & valor)` | id でオブジェクトを探し、`RectTransformUI` を持つ場合は指定したデータを設定する。レジストリ、オブジェクト、またはコンポーネントがない場合は何もしない。 |

## [`Comandos/Componentes/AjustarVariableComando.h`](../../FunshiEngineGL/src/Comandos/Componentes/AjustarVariableComando.h)

### `class AjustarVariableComando`

テキストで動作する注入されたリーダーとライターによって、オブジェクトのコンポーネントの変数を調整する、元に戻せるコマンド。構築時に以前の値を取得し、最後の書き込みのエラーを記録する。

| 関数 | 説明 |
|---|---|
| `AjustarVariableComando(EditorController * ec,SceneRegistry * sr,int idObjeto,std::string nombreComponente,std::string nombreVariable,Lector lector,Escritor escritor,std::string valorNuevo)` | 参照、名前、アクセス関数、新しい値を保存し、オブジェクト（id 0 はシーンのルート）とコンポーネントが存在する場合は、リーダーで変数の現在値を読み取って以前の値とする。 |
| `~AjustarVariableComando() override = default` | デフォルトのデストラクター。 |
| `void ejecutar() override` | 新しい値を変数に書き込む。 |
| `void deshacer() override` | コマンドの構築時に取得した以前の値を書き込む。 |
| `std::string descripcion() const override` | "Ajustar <variable> de <componente> en el objeto <id>" を返す。 |
| `const std::string & valorAnterior() const` | 調整前に変数が持っていた値をテキストで返す。 |
| `const std::string & ultimoError() const` | 直前の書き込みのエラーメッセージを返す。受け入れられた場合は空になる。 |
| `void escribir(const std::string & valor)` | 最後のエラーをクリアし、名前でオブジェクトとコンポーネントを検索して、ライターで値を書き込む。ライターがそれを拒否した場合は、その理由を最後のエラーに保存する。 |

## [`Comandos/Componentes/QuitarComponenteComando.h`](../../FunshiEngineGL/src/Comandos/Componentes/QuitarComponenteComando.h)

### `class QuitarComponenteComando`

`EditorController` を通じてオブジェクトからコンポーネント（名前で指定）を取り除く、元に戻せるコマンド。取り出したコンポーネントを保持し、元に戻す際に再挿入する。

| 関数 | 説明 |
|---|---|
| `QuitarComponenteComando(EditorController * ec,GameObject * obj,const std::string & nombreComp,SceneRegistry * sr)` | エディタ、レジストリ、コンポーネント名、オブジェクトの id と名前を保存する。まだ何も取り除かない。 |
| `~QuitarComponenteComando() override = default` | デフォルトのデストラクター。コマンドが所有していれば、取り出したコンポーネントを解放する。 |
| `void ejecutar() override` | オブジェクト内で名前によってコンポーネントを検索し、`EditorController::extraerComponente`（物理からの登録解除も行う）で取り出す。すでに取り出したコンポーネントを持っている場合やデータが欠けている場合は何もしない。 |
| `void deshacer() override` | 取り出したコンポーネントを `EditorController::addComponent` によってオブジェクトに再挿入する。 |
| `std::string descripcion() const override` | "Quitar componente: <componente> de <objeto>" を返す。 |

## [`Comandos/GestorComandos.h`](../../FunshiEngineGL/src/Comandos/GestorComandos.h)

### `class GestorComandos`

`IComando` に基づくエディタの元に戻す／やり直し履歴。デフォルトで 50 コマンドの上限を持つ 2 つのスタックを保持し、コマンドを実行または記録し、最後のコマンドの取り出しや、あるマーク以降に積まれたコマンドの破棄ができる。

| 関数 | 説明 |
|---|---|
| `GestorComandos() = default` | デフォルトコンストラクタ。履歴は空で、上限は 50 コマンドである。 |
| `~GestorComandos() = default` | デフォルトのデストラクター。両方のスタックのコマンドを解放する。 |
| `void ejecutar(std::unique_ptr<IComando> comando)` | コマンドを実行し、元に戻す履歴に積み（上限を超えた場合は最も古いものを破棄する）、やり直す履歴を空にする。 |
| `std::string deshacer()` | 最後のコマンドを元に戻し、やり直すスタックに移す。その説明を返し、元に戻すものがなかった場合は空文字列を返す。 |
| `std::string rehacer()` | 最後に元に戻したコマンドを再実行し、元に戻すスタックへ移す。その説明を返し、やり直すものがなかった場合は空文字列を返す。 |
| `void registrar(std::unique_ptr<IComando> comando)` | 効果がすでに適用済みのコマンドを、実行せずにスタックへ積む。上限を守り、やり直し履歴を空にする。null ポインタは無視する。 |
| `const IComando * ultimo() const` | 元に戻すスタックの最後のコマンドを返す。空の場合は `nullptr` を返す。 |
| `std::unique_ptr<IComando> extraerUltimo()` | 元に戻すスタックの最後のコマンドを、元に戻さずに取り出して返す。空の場合は `nullptr` を返す。 |
| `bool puedeDeshacer() const` | 元に戻せるコマンドがある場合に `true` を返す。 |
| `bool puedeRehacer() const` | やり直せるコマンドがある場合に `true` を返す。 |
| `size_t cantidadDeshacer() const` | 元に戻すスタック内のコマンド数を返す。 |
| `void limpiar()` | 履歴の両方のスタックを空にする。 |
| `void descartarHastaMarca(size_t cantidadPrevia,const IComando * ultimoPrevio)` | その位置のコマンドがまだ `ultimoPrevio` であれば、元に戻すスタックをサイズ `cantidadPrevia` に切り詰める（やり直すスタックは空にする）。マークが 0 の場合や一致しない場合は、両方のスタックを空にする。 |
| `size_t getMaxHistorial() const` | 元に戻す履歴のコマンド数の上限を返す。 |
| `void setMaxHistorial(size_t max)` | 元に戻す履歴のコマンド数の上限を設定する。次回以降の挿入時に適用される。 |

## [`Comandos/IComando.h`](../../FunshiEngineGL/src/Comandos/IComando.h)

### `class IComando`

エディタの元に戻せる操作のインターフェース（Command パターン）。各実装は実行、元に戻す、自身の説明の方法を知っている。`GestorComandos` と `ComandoAgrupado` が使用する。

| 関数 | 説明 |
|---|---|
| `virtual ~IComando() = default` | デフォルトの仮想デストラクター。 |
| `virtual void ejecutar() = 0` | コマンドの効果を適用する。 |
| `virtual void deshacer() = 0` | コマンドの効果を元に戻す。 |
| `virtual std::string descripcion() const = 0` | コマンドを説明する読みやすいテキストを返す。 |

## [`Comandos/Objetos/BorrarObjetoComando.h`](../../FunshiEngineGL/src/Comandos/Objetos/BorrarObjetoComando.h)

### `class BorrarObjetoComando`

`EditorController` を通じてオブジェクトとそのサブツリーを削除する、元に戻せるコマンド。破棄する代わりに取り出したオブジェクトを保持し、元に戻す際に元の親の下に復元する。

| 関数 | 説明 |
|---|---|
| `BorrarObjetoComando(EditorController * ec,GameObject * obj,SceneRegistry * sr)` | エディタ、レジストリ、削除するオブジェクトの id・名前・親の id を保存する。 |
| `~BorrarObjetoComando() override = default` | デフォルトのデストラクター。コマンドが保持している取り出したオブジェクトを解放する。 |
| `void ejecutar() override` | id でオブジェクトを検索し、その親の id を更新して、`EditorController::extraerSubarbol`（物理ボディの登録を解除し、選択をクリアする）でそのサブツリーを取り出し、元に戻すために保存する。 |
| `void deshacer() override` | 取り出したサブツリーを、`EditorController::restaurarSubarbol` によって元の親（id で検索）の下に復元する。 |
| `std::string descripcion() const override` | "Borrar objeto: <nombre>" を返す。 |

## [`Comandos/Objetos/CrearObjetoComando.h`](../../FunshiEngineGL/src/Comandos/Objetos/CrearObjetoComando.h)

### `class CrearObjetoComando`

ファクトリが構築済みのオブジェクトをシーンに挿入する、元に戻せるコマンド。親を id で保存して実行のたびに解決する。元に戻す際には作成したサブツリーを取り出し、やり直しのために保持する。

| 関数 | 説明 |
|---|---|
| `GameObject * resolverPadre() const` | id で検索した親オブジェクトを返し、存在しない場合はシーンのルートを返す。レジストリがない場合は `nullptr` を返す。 |
| `CrearObjetoComando(EditorController * ec,SceneRegistry * sr,std::unique_ptr<GameObject> o,GameObject * p=nullptr)` | オブジェクトの所有権を取得し、親の id（指定がない場合はルートの 0）と、オブジェクトの名前（ない場合はその型名）を保存する。 |
| `~CrearObjetoComando() override = default` | デフォルトのデストラクター。コマンドが保持しているオブジェクトまたはサブツリーを解放する。 |
| `void ejecutar() override` | 初回は、解決された親の下に `EditorController::createGameObject` でオブジェクトを挿入する。やり直し時は保存したサブツリーを復元する。いずれの場合も、作成されたオブジェクトの id を記録する。 |
| `void deshacer() override` | 作成したオブジェクトのサブツリーをシーンから取り出し、やり直し用に保存して、作成した id を -1 にする。 |
| `std::string descripcion() const override` | "Crear objeto: <nombre>" を返す。 |
| `int idCreado() const` | 最後の実行で作成されたオブジェクトの id を返す。まだ実行されていないか元に戻された場合は -1 を返す。 |

## [`Comandos/Objetos/DuplicarObjetoComando.h`](../../FunshiEngineGL/src/Comandos/Objetos/DuplicarObjetoComando.h)

### `class DuplicarObjetoComando`

クローンしたボディを登録しイベントを発行する `EditorController` を通じて、オブジェクトをそのサブツリーとともに複製する、元に戻せるコマンド。id のみを保存し、元に戻すとコピーを削除し、やり直すと元のオブジェクトを再び複製する。

| 関数 | 説明 |
|---|---|
| `DuplicarObjetoComando(EditorController * ec,GameObject * obj,GameObject * padre,SceneRegistry * sr)` | エディタ、レジストリ、元のオブジェクトの id と名前、コピーの親の id を保存する。 |
| `~DuplicarObjetoComando() override = default` | デフォルトのデストラクター。 |
| `void ejecutar() override` | `EditorController::duplicarObjeto` で元のオブジェクトを指定した親の下に複製し、コピーを再帰的に走査して、作成されたすべてのオブジェクトの id を記録する。 |
| `void deshacer() override` | 作成したオブジェクトのうちまだ存在するものを `EditorController::deleteGameObject` で逆順に削除し、id のリストを空にする。 |
| `std::string descripcion() const override` | "Duplicar objeto: <nombre>" を返す。 |

## [`Comandos/Objetos/EstablecerTagComando.h`](../../FunshiEngineGL/src/Comandos/Objetos/EstablecerTagComando.h)

### `class EstablecerTagComando`

オブジェクトのラベル（タグ）を設定し、元に戻す際に以前のものを復元する、元に戻せるコマンド。

| 関数 | 説明 |
|---|---|
| `EstablecerTagComando(EditorController * ec,SceneRegistry * sr,GameObject * obj,std::string nuevaEtiqueta)` | 新しいタグと、オブジェクトの id、名前、現在のタグを保存する。 |
| `~EstablecerTagComando() override = default` | デフォルトのデストラクター。 |
| `void ejecutar() override` | id でオブジェクトを検索し、新しいタグを割り当てる。 |
| `void deshacer() override` | id でオブジェクトを検索し、以前のタグを復元する。 |
| `std::string descripcion() const override` | "Etiquetar <objeto> como <etiqueta>" を返す。 |

## [`Comandos/Objetos/LimpiarEscenaComando.h`](../../FunshiEngineGL/src/Comandos/Objetos/LimpiarEscenaComando.h)

### `class LimpiarEscenaComando`

ゲームの最初のカメラを含むものを除き、ルートの直接の子サブツリーをそれぞれ取り出してシーンを空にする、元に戻せるコマンド。元に戻す際に階層を同じように復元するため、サブツリーを順序どおりに、カメラの位置とともに保存する。

| 関数 | 説明 |
|---|---|
| `LimpiarEscenaComando(EditorController * ec,SceneRegistry * sr)` | エディタとレジストリを保存する。まだ何も取り出さない。 |
| `~LimpiarEscenaComando() override = default` | デフォルトのデストラクター。コマンドが保持している取り出したサブツリーを解放する。 |
| `void ejecutar() override` | `CameraComponent` を持つ最初のオブジェクトを含むルートの直接の子を特定して保持し、その位置を記録する。ルートの他のすべての直接の子を `EditorController::extraerSubarbol` で取り出し、そのサブツリーを順に保存する。 |
| `void deshacer() override` | 保持していたカメラのサブツリーを一時的に取り出し、保存したすべてのサブツリーをルートの下に復元して、カメラのサブツリーを元の位置に再挿入する。 |
| `std::string descripcion() const override` | シーンを空にするアクションのローカライズされたテキストを返す。 |

## [`Comandos/Objetos/ReparentarComando.h`](../../FunshiEngineGL/src/Comandos/Objetos/ReparentarComando.h)

### `class ReparentarComando`

`EditorController::reparentGameObject` によって階層内のオブジェクトの親を変更する、元に戻せるコマンド。以前の親と新しい親の id を保存する。

| 関数 | 説明 |
|---|---|
| `ReparentarComando(EditorController * ec,GameObject * obj,GameObject * nuevoPadre,SceneRegistry * sr)` | オブジェクトの id と名前、現在の親の id、新しい親の id を保存する。 |
| `~ReparentarComando() override = default` | デフォルトのデストラクター。 |
| `void ejecutar() override` | id でオブジェクトと新しい親を検索し、`EditorController::reparentGameObject` でオブジェクトをその下に移動する。物理ボディは姿勢を保持したまま更新される。いずれかが存在しない場合は何もしない。 |
| `void deshacer() override` | id でオブジェクトと以前の親を検索し、その親の下に戻す。いずれかが存在しない場合は何もしない。 |
| `std::string descripcion() const override` | "Reparentar: <nombre>" を返す。 |

## [`Comandos/Terreno/CapasTerrenoComando.h`](../../FunshiEngineGL/src/Comandos/Terreno/CapasTerrenoComando.h)

### `class CapasTerrenoComando`

`Terreno` のペイントレイヤーの追加または削除を履歴に記録する、元に戻せるコマンド。変更前後の `EstadoCapasTerreno` を保存する。変更が適用済みの状態で作成されるため、最初の実行では何もしない。

| 関数 | 説明 |
|---|---|
| `CapasTerrenoComando(SceneRegistry * escena,int idObjeto,EstadoCapasTerreno antes,EstadoCapasTerreno despues,std::string descripcion)` | レジストリ、オブジェクトの id、変更前後のレイヤー状態、説明を保存し、変更を適用済みとしてマークする。 |
| `void ejecutar() override` | 初回は、変更適用済みのマークを外すだけにする。2 回目以降（やり直し）は、`Terreno` に変更後のレイヤー状態を復元する。 |
| `void deshacer() override` | `Terreno` に以前のレイヤー状態を復元する。 |
| `std::string descripcion() const override` | コマンドの構築時に受け取った説明を返す。 |
| `Terreno * terreno() const` | id で検索したオブジェクトの `Terreno` コンポーネントを返す。オブジェクトまたはコンポーネントが存在しない場合は `nullptr` を返す。 |

## [`Comandos/Terreno/PincelTerrenoComando.h`](../../FunshiEngineGL/src/Comandos/Terreno/PincelTerrenoComando.h)

### `class PincelTerrenoComando`

`Terreno` 上のブラシのストローク全体を `ParcheTerreno` として表す、元に戻せるコマンド。ストロークはペイント時にすでに適用されているため、最初の実行では何もせず、やり直しでは変更後の状態を、元に戻すでは変更前の状態を書き込む。

| 関数 | 説明 |
|---|---|
| `PincelTerrenoComando(SceneRegistry * escena,int idObjeto,ParcheTerreno parche)` | レジストリ、オブジェクトの id、ストロークの `ParcheTerreno` を保存し、ストロークを適用済みとしてマークする。 |
| `void ejecutar() override` | 初回は、ストローク適用済みのマークを外すだけにする。2 回目以降は、ストローク後の状態で `ParcheTerreno` を適用する。 |
| `void deshacer() override` | ストローク前の状態で `ParcheTerreno` を適用する。 |
| `std::string descripcion() const override` | `ParcheTerreno` のサイズをキロバイト単位で含む "Pincel de terreno (<n> KB)" を返す。 |
| `class:Terreno * terreno() const` | id で検索したオブジェクトの `Terreno` コンポーネントを返す。存在しない場合は `nullptr` を返す。 |

## [`Comandos/Terreno/ResolucionTerrenoComando.h`](../../FunshiEngineGL/src/Comandos/Terreno/ResolucionTerrenoComando.h)

### `class ResolucionTerrenoComando`

`Terreno` の頂点数の変更を記録する、元に戻せるコマンド。リサンプリング前後の地形の完全なデータを保存する。変更が適用済みの状態で作成されるため、最初の実行では何もしない。

| 関数 | 説明 |
|---|---|
| `ResolucionTerrenoComando(SceneRegistry * escena,int idObjeto,Datos antes,Datos despues,std::string descripcion)` | レジストリ、オブジェクトの id、変更前後の地形データ（共有）、説明を保存し、変更を適用済みとしてマークする。 |
| `void ejecutar() override` | 初回は、変更適用済みのマークを外すだけにする。2 回目以降は、`Terreno` に変更後のデータを復元する。 |
| `void deshacer() override` | `Terreno` に解像度変更前のデータを復元する。 |
| `std::string descripcion() const override` | コマンドの構築時に受け取った説明を返す。 |
| `Terreno * terreno() const` | id で検索したオブジェクトの `Terreno` コンポーネントを返す。存在しない場合は `nullptr` を返す。 |

## [`Comandos/Tilemap/PintarTilesComando.h`](../../FunshiEngineGL/src/Comandos/Tilemap/PintarTilesComando.h)

### `class PintarTilesComando`

タイルペイントのストロークを `Tilemap` の変更されたセルのリスト（`CambioTile`）として表す、元に戻せるコマンド。実行すると新しい値を再適用し、元に戻すと各セルを以前の値に戻す。

| 関数 | 説明 |
|---|---|
| `PintarTilesComando(SceneRegistry * escena,int idObjeto,std::vector<CambioTile> cambios)` | レジストリ、オブジェクトの id、セルの変更のリストを保存する。 |
| `void ejecutar() override` | `PincelTilemap::rehacer` で、各セルの新しい値を `Tilemap` に再適用する。 |
| `void deshacer() override` | `PincelTilemap::deshacer` で `Tilemap` の各セルを以前の値に戻す。 |
| `std::string descripcion() const override` | 変更数を含む "Pintar tiles (<n> celdas)" を返す。 |
| `class:Tilemap * tilemap() const` | id で検索したオブジェクトの `Tilemap` コンポーネントを返す。存在しない場合は `nullptr` を返す。 |

## [`Comandos/Transform/TransformComando.h`](../../FunshiEngineGL/src/Comandos/Transform/TransformComando.h)

### `class TransformComando`

オブジェクトの `Transform` の位置、回転（角度と軸）、スケールを変更する、元に戻せるコマンド。構築時に以前の状態を取得し、新しい状態を `setNuevoEstado` で受け取る。

| 関数 | 説明 |
|---|---|
| `TransformComando(EditorController * ec,GameObject * obj,SceneRegistry * sr)` | オブジェクトの id と名前を保存し、その `Transform` の現在の平行移動・回転・スケールを以前の状態としてコピーする。 |
| `~TransformComando() override = default` | デフォルトのデストラクター。 |
| `void setNuevoEstado(float px,float py,float pz,float angle,float rx,float ry,float rz,float sx,float sy,float sz)` | 新しい位置、回転の角度と軸、スケールを保存し、新しい状態を利用可能としてマークする。 |
| `void ejecutar() override` | オブジェクトの `Transform` に新しい位置、回転、スケールを適用する。`setNuevoEstado` が呼ばれていない場合やオブジェクトが存在しない場合は何もしない。 |
| `void deshacer() override` | オブジェクトの `Transform` に以前の位置、回転、スケールを復元する。 |
| `std::string descripcion() const override` | "Transformar: <nombre>" を返す。 |
