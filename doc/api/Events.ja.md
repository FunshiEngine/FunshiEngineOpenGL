# API リファレンス — Events

[Español](Events.md) · [English](Events.en.md) · [Português](Events.pt.md) · [Русский](Events.ru.md) · [Deutsch](Events.de.md) · **日本語**

エンジンのパブリッシュ/サブスクライブ型イベントバス。`EventBus` はランタイムの handle で識別されるシーンイベント（オブジェクトの作成、削除、親の変更、選択、コンポーネントの変更）を配信し、`EditorEventBus` は互いを知らないエディター GUI のウィンドウ間でイベントを配信する。どちらも各イベントをアクティブな購読者のコピーに同期的に配信し、再入を最大の深さに制限する。

`FunshiEngineGL/src/` の各ファイルについて、そのクラス・構造体・共用体・列挙型を示し、各型の下にすべてのメンバー関数の表を置きます。型に属さない関数(フリー関数、名前空間レベルの関数、ファイル内部の関数)は各ファイルの末尾に示します。

## [`Events/EditorEventBus.h`](../../FunshiEngineGL/src/Events/EditorEventBus.h)

### `enum EditorEventType`

`EditorEvent` の種類。エディタの GUI で何が変わったかを示す。例：ウィンドウの表示状態（`VentanaEstadoCambio`）、外観、アクティブなカメラ、言語、マウスと移動の感度、音量、インターフェースのスケール、キーボードショートカット、移動または名前変更されたファイル（`ArchivosReubicados`）、設定のリセット、テキストエディタ・アニメーションエディタ・スプライトエディタでのファイルのオープン。

### `struct EditorEvent`

`EditorEventBus` を流れるメッセージ。`EditorEventType` とペイロードのフィールド群（ウィンドウの名前と表示状態、言語、スケール、パス、感度、音量、カメラとオブジェクトのハンドル、`Apariencia` プロファイル、ショートカットのマップとプロファイル、旧パスと新パス）を持つ。各種類は対応するフィールドのみを使用し、残りはデフォルト値のままとなる。

### `class EditorEventBus`

`EditorEvent` 用のエディタ GUI のパブリッシュ／サブスクライブバス。ウィンドウはコールバックで購読し、購読解除のためのトークンを受け取る。`publish` はアクティブな購読者にイベントを同期的に配信し、`kMaxProfundidadEmision`（16）を超えるネストした発行を破棄する。所有者は `GUIManager` である。

| 関数 | 説明 |
|---|---|
| `EditorEventBus() = default` | デフォルトコンストラクタ。購読者がなく、次のトークンが 1 のバスとして初期化する。 |
| `~EditorEventBus() = default` | デフォルトのデストラクター。 |
| `EditorEventBus(const EditorEventBus &) = delete` | 削除されたコピーコンストラクタ。`EditorEventBus` はコピーできない。 |
| `EditorEventBus & operator =(const EditorEventBus &) = delete` | 削除されたコピー代入演算子。`EditorEventBus` はコピーできない。 |
| `std::size_t subscribe(Callback callback)` | `callback` をアクティブな購読者として登録し、`unsubscribe` で使う一意で増加するトークンを返す。 |
| `void unsubscribe(std::size_t token)` | `token` の購読を非アクティブとしてマークし、レジストリから削除する。トークンが存在しない場合は何もしない。発行中に購読解除された購読は、発行中のイベントを受け取らない。 |
| `void publish(const EditorEvent & event)` | コールバックからの登録や解除に耐えるようリストのコピーを走査しながら、`event` をすべてのアクティブな購読者に同期的に配信する。ネストした発行の深さが `kMaxProfundidadEmision` に達した場合は、イベントを破棄する。 |

### `struct EditorEventBus::Entrada`

`EditorEventBus` の購読の内部レコード。コールバックと、購読解除時にオフになる `activa` フラグを持つ。

## [`Events/EditorEventBus.cpp`](../../FunshiEngineGL/src/Events/EditorEventBus.cpp)

### `struct (無名)::GuardProfundidadEditor`

`EditorEventBus::publish` 内部の RAII ガード。構築時に発行の深さカウンタを増やし、破棄時に減らす。

| 関数 | 説明 |
|---|---|
| `explicit GuardProfundidadEditor(int & c)` | 深度カウンタへの参照を保存し、その値を増やす。 |
| `~GuardProfundidadEditor()` | 参照している深さカウンタをデクリメントする。 |

## [`Events/EventBus.h`](../../FunshiEngineGL/src/Events/EventBus.h)

### `enum SceneEventType`

`SceneEvent` の種類：`ObjectCreated`、`ObjectDeleted`、`ObjectReparented`、`ComponentChanged`、`SceneCleared`、`ObjectSelected`、`ComponentStructureChanged`。

### `struct SceneEvent`

`EventBus` に発行されるシーンイベント。影響を受けるオブジェクトと関連オブジェクトを生ポインタではなくランタイムの `ObjetoHandle` で識別し、オブジェクトの永続 ID のコピー（`objectId`、該当しない場合は -1）を含む。

### `class EventBus`

シーンイベント（`SceneEvent`）のパブリッシュ／サブスクライブバス。購読者はコールバックで登録し、購読解除のためのトークンを受け取る。`publish` はアクティブな購読者にイベントを同期的に配信し、`kMaxProfundidadEmision`（16）を超えるネストした発行を破棄する。

| 関数 | 説明 |
|---|---|
| `EventBus() = default` | デフォルトコンストラクタ。購読者がなく、次のトークンが 1 のバスとして初期化する。 |
| `~EventBus() = default` | デフォルトのデストラクター。 |
| `EventBus(const EventBus &) = delete` | 削除されたコピーコンストラクタ。`EventBus` はコピーできない。 |
| `EventBus & operator =(const EventBus &) = delete` | 削除されたコピー代入演算子。`EventBus` はコピーできない。 |
| `std::size_t subscribe(Callback callback)` | `callback` をアクティブな購読者として登録し、`unsubscribe` で使う一意で増加するトークンを返す。 |
| `void unsubscribe(std::size_t token)` | `token` の購読を非アクティブとしてマークし、レジストリから削除する。トークンが存在しない場合は何もしない。発行中に購読解除された購読は、発行中のイベントを受け取らない。 |
| `void publish(const SceneEvent & event)` | コールバックからの登録や解除に耐えるようリストのコピーを走査しながら、`event` をすべてのアクティブな購読者に同期的に配信する。ネストした発行の深さが `kMaxProfundidadEmision` に達した場合は、イベントを破棄する。 |

### `struct EventBus::Entrada`

`EventBus` の購読の内部レコード。コールバックと、購読解除時にオフになる `activa` フラグを持つ。

## [`Events/EventBus.cpp`](../../FunshiEngineGL/src/Events/EventBus.cpp)

### `struct (無名)::GuardProfundidad`

`EventBus::publish` 内部の RAII ガード。構築時に発行の深さカウンタを増やし、破棄時に減らす。

| 関数 | 説明 |
|---|---|
| `explicit GuardProfundidad(int & c)` | 深度カウンタへの参照を保存し、その値を増やす。 |
| `~GuardProfundidad()` | 参照している深さカウンタをデクリメントする。 |
