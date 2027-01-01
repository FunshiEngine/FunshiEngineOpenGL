# API リファレンス — Entity

[Español](Entity.md) · [English](Entity.en.md) · [Português](Entity.pt.md) · [Русский](Entity.ru.md) · [Deutsch](Entity.de.md) · **日本語**

シーンオブジェクトの共通基盤。`Entity` はコンポーネントの所有、親子階層、グローバル transform の計算、およびオブジェクトのバイナリ形式の共通部分を管理する。

`FunshiEngineGL/src/` の各ファイルについて、そのクラス・構造体・共用体・列挙型を示し、各型の下にすべてのメンバー関数の表を置きます。型に属さない関数(フリー関数、名前空間レベルの関数、ファイル内部の関数)は各ファイルの末尾に示します。

## [`Entity/Entity.h`](../../FunshiEngineGL/src/Entity/Entity.h)

### `class Entity`

シーンオブジェクトの抽象基底クラス。コンポーネントを所有し（常に独自の `Transform` を作成する）、階層内の位置（親、子、元の transform）を保持し、キャッシュ付きでグローバル transform を計算する。バイナリシリアライズの共通部分（ヘッダー、元の transform、ブロックサイズ付きのコンポーネント）を実装し、固有の属性とファイル名は `GameObject` などの派生クラスに委譲する。

| 関数 | 説明 |
|---|---|
| `void clearComponents()` | コンポーネントリストと `getComponent` の型別インデックスを空にし、その後エンティティが所有するすべてのコンポーネントを破棄する。 |
| `void invalidarConsultasPorTipo()` | `getComponent` の型別インデックスを空にする。`addComponent`、`deleteComponent`、`extractComponent` がリストを変更した後（取り除いたコンポーネントを破棄する前）と `clearComponents` から呼ばれる。 あわせて `avisarCambioJerarquia` で階層の変更を通知する。 |
| `void avisarCambioComponentes()` | エンティティがシーンレジストリのコンポーネント変更カウンタを持っていれば、それを増やす。`addComponent` (追加したとき)、`deleteComponent`、`extractComponent`、`clearComponents` が呼ぶ。 |
| `template<typename T> T * buscarComponente() const` | `getComponent<T>` を型別インデックスから解決する。その型がまだなければ、`T` であるか `T` から派生した最初のコンポーネントまでリストを `dynamic_cast` で走査し、結果を記録する（`nullptr` の場合も記録する）。 |
| `virtual std::uint32_t serializeFlags() const` | エンティティのバイナリのヘッダーに書き込むフラグを返す。基本実装は 0 を返す。 |
| `virtual void serializeLocalAtributes() = 0` | 具体的なエンティティ固有の属性（id、名前、状態、tag）をバイナリに書き込む。各派生クラスが実装する。 |
| `virtual void deserializeLocalAtributes() = 0` | 具体的なエンティティ固有の属性をバイナリから読み込む。各派生クラスが実装する。 |
| `void serializeGlobalAtributes()` | バイナリのヘッダー（マーカー `FOB2`、バージョン 2、派生クラスのフラグ）を書き込み、次に原点の transform、最後に派生クラスのローカル属性を書き込む。 |
| `void serializeExternalAtributes()` | エンティティ固有でない属性を書き込む。現在は原点の transform である。 |
| `void serializeTransformOrigin()` | 原点の transform があるかを示すバイトを書き込み、ある場合は型名 `TransformOrigin`、ブロックサイズ、`Transform` のデータを書き込む。最後に戻って実際に書き込んだサイズを埋める。 |
| `void deserializeGlobalAtributes()` | ヘッダー `FOB2` を検出し、有効であればバージョンと読み込みフラグを保存する。そうでなければ巻き戻し、バージョン 1 の形式とみなす。その後、元の transform と派生クラスのローカル属性を読み込む。 |
| `void deserializeExternalAtributes()` | エンティティ固有でない属性を読み込む。現在は元の transform である。 |
| `void deserializeTransformOrigin()` | バイナリのバージョンに応じて元の transform を読み込む。存在し、名前が `TransformOrigin` であれば、独自の `Transform` がない場合はそれを作成してデータを読み込む。バージョン 2 では、読み込みがブロックのサイズを超えないようにし（`AdaptadorFlujo::LimitePayload`）、その後ブロックの末尾にジャンプする。データが欠けているか無効な場合は、元の transform を `nullptr` のままにする。 終了時に `avisarCambioJerarquia` で階層の変更を通知する。 |
| `void serializeEntityComponents()` | コンポーネント数と、各コンポーネントを型名、ブロックサイズ、データとして書き込む。2 パスで行い、まず `PropiedadesEscena` と `RigidBody` 以外のすべてを、その後にこの 2 つを書き込む。これにより読み込み時に `RigidBody` が自身の collider を見つけられる。 |
| `void deserializeEntityComponents(GameObject & owner)` | コンポーネントを空にし、バイナリから件数と各コンポーネントを読み込む。各コンポーネントは `owner` 向けに `ComponentFactory` で作成し、データを読み込んで追加する。バージョン 2 では各コンポーネントの読み込みがそのブロックのサイズを超えないようにし（`AdaptadorFlujo::LimitePayload`）、未知の型をサイズ分スキップし、不正な値があれば中断する。最後に、`addComponent` が受け入れた各コンポーネントで `onLoaded(owner)` を呼び出す。 |
| `virtual void serializeEntity()` | 書き込みの拡張ポイント。基本実装は `serializeGlobalAtributes` でグローバル属性を書き込む。 |
| `virtual void deserializeEntity()` | 読み込みの拡張ポイント。基底実装は `deserializeGlobalAtributes` でグローバル属性を読み込む。 |
| `Entity()` | 独自の `Transform` を含むコンポーネントリストを持つ、親のないエンティティを作成する。 |
| `Entity(Entity * origin)` | 独自の `Transform` を持つエンティティを作成し、`origin` を親、その `Transform` を元の transform とし、`origin` が null でなければその子として自身を登録する。 |
| `virtual ~Entity()` | 親の子リストから自身を取り除き、子のリンクを解除し（親と原点の transform を `nullptr` にする）、コンポーネントを破棄する。 あわせて `avisarCambioJerarquia` で階層の変更を通知する。 |
| `Binario * getMyBinario()` | エンティティの読み書きに使う `Binario` を返す。ない場合は `nullptr` を返す。 |
| `void setOriginTransform(Transform * newOriginTransform)` | 自身が所有する原点の transform があれば解放し、指定された transform を所有権を取得せずに原点として使う。 あわせて `avisarCambioJerarquia` で階層の変更を通知する。 |
| `Transform * getOriginTransform() const` | 元の transform（親のもの、またはバイナリから読み込んだもの）を返す。ない場合は `nullptr` を返す。 |
| `void setParentEntity(Entity * parent)` | 親を変更する。以前の親の子から自身を外し、新しい親の子に追加し、その `Transform` を原点の transform として使う（親が `nullptr` の場合はなし）。親が変わらない場合は何もしない。 |
| `Entity * getParentEntity() const` | 親エンティティを返す。ない場合は `nullptr` を返す。 |
| `const std::vector<Entity * > & getChildEntities() const` | 直接の子エンティティのリストを返す。 |
| `bool addComponent(Component * component)` | ポインタがすでにエンティティのコンポーネントであれば、触れずに `false` を返す。そうでなければ所有権を取得し、`std::unique_ptr` を受け取るオーバーロードで追加して、その結果を返す。 |
| `bool addComponent(std::unique_ptr<Component> component)` | null の場合を除き、所有権を取得してコンポーネントを追加する。オブジェクトあたりコライダーは 1 つ、各型のコンポーネントは 1 つまで受け付けるが、`CatalogoComponentes` が複数可とマークした型は例外である。拒否された場合、コンポーネントは破棄される。追加された場合は `true`、拒否された場合は `false` を返す。 |
| `void deleteComponent(Component * component)` | コンポーネントをリストから取り除いて破棄する。null の場合やエンティティに属さない場合は何もしない。 |
| `std::unique_ptr<Component> extractComponent(Component * component)` | コンポーネントを破棄せずにエンティティから取り除き、その所有権を返す。null の場合やエンティティに属さない場合は `nullptr` を返す。 |
| `Component * getComponentByName(const std::string & typeName)` | 型の単純名が `typeName` と一致する最初のコンポーネントを返す。ない場合は `nullptr` を返す。 |
| `void fijarContadorCambiosComponentes(std::uint64_t * contador)` | エンティティが属するシーンレジストリのコンポーネント変更カウンタを設定する。レジストリは登録時にそれを渡し、取り外すときに `nullptr` を渡す。シーンの外ではコンポーネントの追加や削除は誰にも通知されない。 |
| `const Component * getComponentByName(const std::string & typeName) const` | const 版。コンポーネントを走査し、`nombreSimpleTipo` のキャッシュから得た型の単純名が `typeName` と一致する最初のものを返す。ない場合は `nullptr` を返す。 |
| `bool hasComponent(const std::string & typeName) const` | エンティティがその単純な型名を持つコンポーネントを持つ場合に `true` を返す。 |
| `ListaDE<Component * > * getComponents()` | エンティティのコンポーネントの（非所有の）リストを返す。参照専用で、追加と削除は `getComponent` の型別インデックスを保守する `addComponent`、`deleteComponent`、`extractComponent` を通す。 |
| `const ListaDE<Component * > * getComponents() const` | エンティティのコンポーネントの（非所有の）リストを const 版で返す。 |
| `template<typename T> T * getComponent()` | 挿入順で最初の、`T` であるか `T` から派生したコンポーネントを返すテンプレート（`getComponent<Collider>()` は任意のコライダーを見つける）。ない場合は `nullptr` を返す。答えはエンティティの型別インデックスから得るため、型の有無にかかわらず同じ問い合わせを繰り返してもリストを再び走査しない。 |
| `template<typename T> const T * getComponent() const` | 変更可能版と同じ結果を `const T *` として返す読み取り専用のテンプレート。型別インデックスを共有する。 |
| `virtual bool saveEntity(std::string filename) = 0` | エンティティをそのバイナリファイルに保存する（最終的な名前は派生クラスが決める）。ファイルを開けなかった場合は `false` を返す。 |
| `virtual bool loadEntity(std::string filename) = 0` | エンティティをそのバイナリーファイルから読み込む（最終的な名前は派生クラスが決める）。ファイルを開けなかった場合は `false` を返す。 |
| `virtual Transform * getGlobalTransform()` | グローバルな `Transform` を返す。ローカルのものを親のグローバルなもの（または元の transform）と合成し、アクティブな `SocketHueso` がある場合は親の `AnimadorEsqueletico` のボーンの行列とも合成する。各階層での `SocketHueso` の問い合わせは `getComponent` の型別インデックスから得るため、ない場合にリストを走査しない。親がない場合や親が単位変換の場合はローカルのものを返し、何も変わっていなければ計算を再利用し、常に同じ内部メンバーを指す。`Transform` がない場合は `nullptr` を返す。 使用したローカルの `Transform` と親のグローバルが同じオブジェクトで同じリビジョン（`Transform::getRevision()`）である間は計算を再利用し、有効な `SocketHueso` がある場合は問い合わせのたびに再計算する。`SceneRegistry::actualizarTransformsGlobales` のパスがエンティティのグローバルを固定し、その後 `Transform` のリビジョンも階層も変わっていなければ、親をたどらずに固定された結果を返す。自身または祖先に `SocketHueso` があるエンティティは固定されない。 |
| `static void avisarCambioJerarquia()` | `Transform` を書き込まずにグローバル Transform を変えうる変更（エンティティの親、原点 Transform、コンポーネント）のグローバルカウンターを増やす。 |
| `static std::uint64_t empezarPasadaTransforms()` | グローバル Transform のパスを開始する。前のパスで固定された結果を無効にし、新しいパスの番号を返す。 |
| `void actualizarGlobalEnPasada(std::uint64_t pasada)` | 同じパスで固定された親のグローバル（親がパスを通っていない場合は `getGlobalTransform` で問い合わせたもの）からエンティティのグローバルを計算し、パス番号とともに固定する。グローバルがボーンに追従しうるかを記録する（エンティティが `SocketHueso` を持つ、親が追従している、または親がパスを通っていない場合）。 |
| `static void terminarPasadaTransforms(std::uint64_t pasada)` | `Transform` のリビジョンカウンターと階層変更カウンターを記録し、パスを有効にする。 |
| `static bool pasadaTransformsVigente(std::uint64_t pasada)` | そのパスが最後に終了したパスで、その後 `Transform` のリビジョンも階層も変わっていなければ `true` を返す。 |
| `Transform * calcularGlobal(Transform * local,Transform * parentGlobal)` | ローカルの `Transform` を親のグローバル（または原点 Transform）と合成する。親がなければローカルを返し、有効な `SocketHueso` と親の `AnimadorEsqueletico` があればボーン行列を通して常に再計算し、親が単位変換ならローカルを返す。それ以外は、使用した `Transform` とそのリビジョンが変わっていなければ `globalTransformCache` を再利用し、変わっていれば再計算して分解する。 |

### `struct Entity::CacheTransformGlobal`

最後に計算したグローバル Transform の入力。有効かどうか、その計算で使用したローカルの `Transform` と親のグローバル（または原点 Transform）、およびそれらのリビジョンを保持する。

### `struct Entity::ConsultaPorTipo`

`getComponent` の型別インデックスの項目。要求された型の `std::type_info` のアドレスと、見つかったコンポーネントを `void *` として持つ（ない場合は `nullptr`）。

## [`Entity/EntitySerializacion.cpp`](../../FunshiEngineGL/src/Entity/EntitySerializacion.cpp)

### `struct Entity::deserializeTransformOrigin::AvisoAlSalir`

`Entity::deserializeTransformOrigin` のローカルガード。どの経路で関数を抜けても階層の変更を通知する。

| 関数 | 説明 |
|---|---|
| `~AvisoAlSalir()` | `Entity::avisarCambioJerarquia` を呼ぶ。 |

### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `void saltarInterfazNativaAnterior(std::ifstream * file)` | オブジェクトの読み取り位置を揃えるため、`UIComponent` コンポーネントのバイナリブロック（マーカー、バージョン、アクティブ、z、サイズ、データ）をストリーム上で読み飛ばす。マーカーが一致しない場合やサイズが 4 MiB を超える場合は `failbit` を立てる。 |
| `bool esTransformIdentidad(const Transform * t)` | transform の平行移動がゼロ、回転角がゼロ、3 軸すべてのスケールが 1（許容誤差 1e-6）である場合は `true` を返す。 |
