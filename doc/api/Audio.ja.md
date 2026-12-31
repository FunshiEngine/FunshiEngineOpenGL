# API リファレンス — Audio

[Español](Audio.md) · [English](Audio.en.md) · [Português](Audio.pt.md) · [Русский](Audio.ru.md) · [Deutsch](Audio.de.md) · **日本語**

エンジンのオーディオサブシステム。`AudioEngine` は効果音、リスナー、音楽のコマンドを独自のスレッドでキューに入れ、`IAudioBackend`（miniaudio または null）上で実行する。`GestorMusica` は `IMusicaBackend` 上でトラックのリスト、クロスフェード、音楽バスを管理する。

`FunshiEngineGL/src/` の各ファイルについて、そのクラス・構造体・共用体・列挙型を示し、各型の下にすべてのメンバー関数の表を置きます。型に属さない関数(フリー関数、名前空間レベルの関数、ファイル内部の関数)は各ファイルの末尾に示します。

## [`Audio/AudioEngine.h`](../../FunshiEngineGL/src/Audio/AudioEngine.h)

### `class AudioEngine`

オーディオサブシステムのファサード。効果音（再生、音量、減衰、3D 位置）、リスナー、音楽のコマンドを専用のワーカースレッドにブロックせずにキューイングし、`IAudioBackend` 上で実行する。バックエンドがない場合は `NullAudioBackend` を使用する。ファイルはパスで参照され、音楽はオーディオスレッド上で動作する `GestorMusica` が再生する。

| 関数 | 説明 |
|---|---|
| `explicit AudioEngine(std::unique_ptr<IAudioBackend> backend)` | 受け取ったバックエンド（`nullptr` の場合は `NullAudioBackend`）で内部状態を作成し、`Iniciar` コマンドをキューに入れ、オーディオスレッドを起動する。 |
| `AudioEngine()` | デフォルトコンストラクタ。`nullptr` を渡してバックエンド付きのコンストラクタに委譲するため、`NullAudioBackend` を使用する。 |
| `~AudioEngine()` | エンジンを終了済みとしてマークし、コマンド `Cierre`（音楽プレイヤーを破棄しバックエンドを閉じる）をキューに入れ、オーディオスレッドがキューを空にし終えるまで `join` で待機する。 |
| `AudioEngine(const AudioEngine &) = delete` | 削除されたコピーコンストラクタ。`AudioEngine` はコピーできない。 |
| `AudioEngine & operator =(const AudioEngine &) = delete` | 削除されたコピー代入演算子。`AudioEngine` はコピーできない。 |
| `int reproducir(const std::string & ruta,float volumen=1.0f,bool bucle=false,const float * posicion=nullptr)` | `ruta` のファイルの再生を、指定された音量とループで、独自の減衰なしにキューに入れる。`posicion` を受け取った場合、サウンドは空間的（3D）になる。`reproducirConAtenuacion` に委譲し、0 以上の handle を返す。パスが空の場合やファイルが存在しない場合は -1 を返す。 |
| `int reproducirConAtenuacion(const std::string & ruta,float volumen,bool bucle,const float * posicion,float distMin,float rolloff,float distMax=150.0f)` | 相対パスを assets のルートに対して解決し、ファイルが存在することを確認し（検証済みのパスはキャッシュする）、新しい handle で再生をキューに入れる。`distMin > 0` かつ `rolloff >= 0` の場合はその 3D 減衰を適用する。handle を返し、パスが空の場合やファイルが存在しない場合は -1 を返す（ログに報告する）。 |
| `void detener(int handle)` | `handle` で識別されるサウンドの停止をキューに入れる。オーディオスレッドがバックエンドでそれを停止し、ハンドルを忘れる。 |
| `void detenerTodo()` | アクティブなすべてのエフェクトの停止をキューに入れる。オーディオスレッドはさらに、登録されたすべてのハンドルを破棄する。 |
| `void limpiarCacheEfectos()` | 検証済みパスのキャッシュを空にし、アクティブな効果音を停止してバックエンドのデコード済み buffer を解放し、登録されたハンドルを破棄するコマンドをキューに入れる。 |
| `void setVolumenMaestro(float volumen)` | バックエンドのマスター音量の変更をキューに入れる。 |
| `void setVolumenEfectos(float volumen)` | 音量を最小 0 に制限し、現在の効果音音量として保存して、効果音バスへの適用をキューに入れる。これは音楽に触れずに再生中のすべての効果音に影響する。 |
| `float volumenEfectos() const` | mutex の下で、最後に要求された効果音バスの音量を返す。 |
| `void setVolumenSonido(int handle,float volumen)` | 再生中のサウンドの音量変更（最小 0 に制限）をキューに入れる。`handle` が負の場合は何もしない。 |
| `void setAtenuacionSonido(int handle,float distMin,float rolloff,float distMax=150.0f)` | 再生中のサウンドの 3D 減衰の設定をキューに入れる。最小距離を 0.01 に、`rolloff` を 0 以上に、最大距離を最小距離より大きい値に制限する。`handle` が負の場合は何もしない。 |
| `void setPosicionSonido(int handle,float x,float y,float z)` | アクティブなサウンドがそのオブジェクトに追従するよう、ワールド内での再配置をキューに入れる。 |
| `void setListenerPosition(float x,float y,float z)` | 3D 空間化のためのリスナーの新しい位置をキューに入れる。最後に送信した位置との差が各軸で 1e-4 未満の場合は何もキューに入れない。 |
| `void setListenerOrientacion(const float frente[3],const float arriba[3])` | リスナーの前方ベクトルと上方ベクトルを正規化し、向きをキューに入れる。いずれかが null または長さがほぼ 0 の場合、あるいは最後に送信したものと（許容誤差 1e-4 で）一致する場合は何もしない。 |
| `void establecerMusicas(const std::vector<std::string> & rutas,bool repetir=true)` | トラックの順序付きリストと繰り返すかどうかを保存し、オーディオスレッドの `GestorMusica` への送信をキューに入れる。 |
| `std::vector<std::string> musicas() const` | mutex の下で読み取った、現在の音楽トラックリストのコピーを返す。 |
| `bool reproducirMusica(const std::string & ruta,float volumen=1.0f,float duracionFundido=-1.0f,bool bucle=false)` | パスを解決し、ファイルが存在することを確認し、音量、フェード、ループ付きでトラックの再生をキューに入れ、そのパスで音楽が再生中であると即座にマークする。`duracionFundido` が負の場合はプレイヤーの値を使い、0 の場合は即座に切り替える。パスが空の場合やファイルが存在しない場合は `false` を返す。 |
| `void detenerMusica(float duracionFundido=0.0f)` | 指定したフェードアウトでミュージックの停止をキューに入れる。長さが 0 以下の場合は、ミュージックが再生されておらず現在のトラックもない状態としてただちにマークする。 |
| `bool musicaSonando() const` | 最後に観測可能だった状態（または最後に要求された再生）に基づき、トラックが再生中の場合に `true` を返す。内部状態がない場合は `false` を返す。 |
| `std::string musicaActual() const` | アクティブなトラックのパスを返す。フェード中はフェードインしてくるトラックのパスを返す。ない場合は空文字列を返す。 |
| `void setVolumenMusica(float volumen)` | 音楽バスの音量の変更をキューに入れる。 |
| `void silenciarMusica(bool silenciado)` | 要求された音量を失わずに、音楽バスのミュートまたは再有効化をキューに入れる。 |
| `void actualizarMusica(float deltaTime)` | `deltaTime` で音楽プレーヤーの進行（進行中のフェードと次のトラックへの自動移行）をキューに入れる。デルタが負の場合、または再生中・待機中の音楽がない場合は何もキューに入れない。 |
| `void esperarPilaVacia()` | キューが空で実行中のコマンドがなくなるか、エンジンが終了するまで、呼び出し元のスレッドをブロックする。 |
| `std::size_t pendientes() const` | キューに入っているコマンド数に、実行中のコマンドがあれば 1 を加えた数を返す。 |

## [`Audio/AudioEngine.cpp`](../../FunshiEngineGL/src/Audio/AudioEngine.cpp)

### `enum (無名)::TipoComando`

オーディオキューの各コマンドの種類を識別する内部列挙型：バックエンドの開始と終了（`Iniciar`、`Cierre`）、効果音（`Reproducir`、`Detener`、`DetenerTodo`、`LimpiarCacheEfectos`）、音量（`Volumen`、`VolumenEfectos`、`VolumenSonido`）、空間化（`AtenuacionSonido`、`PosicionSonido`、`PosicionListener`、`OrientacionListener`）、音楽（`EstablecerMusicas`、`ReproducirMusica`、`DetenerMusica`、`VolumenMusica`、`SilenciarMusica`、`TickMusica`）。

### `struct (無名)::Comando`

ゲームスレッドがオーディオスレッド向けにキューに入れるメッセージ。`TipoComando` と、取りうるすべての引数（ハンドル、パスまたはパスのリスト、音量、フェード時間、時間デルタ、ループ、位置と上方向ベクトル、減衰パラメータ、ミュート、リストのリピート、音楽のシーケンス番号）をまとめる。

### `struct AudioEngine::Impl`

`AudioEngine` の内部状態（pimpl）。mutex と条件変数、コマンドキュー、ワーカースレッド、バックエンドと `GestorMusica`、エンジンのハンドルからバックエンドの id へのマップ、シーケンスカウンタ付きの観測可能な音楽状態、最後に送信されたリスナーの値、ディスク上で検証済みのパスのキャッシュを持つ。音楽マネージャが先に破棄されるよう、バックエンドは音楽マネージャより前に宣言される。

| 関数 | 説明 |
|---|---|
| `explicit Impl(std::unique_ptr<IAudioBackend> b)` | 受け取ったバックエンドの所有権を取得して内部状態を構築する。その他のメンバーはデフォルト値のままとなる。 |

### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `void ejecutarComando(struct AudioEngine::Impl * imp,const Comando & c)` | オーディオスレッドでバックエンドに対して `Comando` を実行する。エンジンのハンドルをバックエンドの id に変換し、開始時に `GestorMusica` を作成して、終了前に破棄する。ミュージックのコマンドの後、未処理のより新しいミュージックコマンドが残っていない場合にのみ、mutex のもとで観測可能な状態（再生中、アクティビティあり、現在のトラック）を更新する。 |
| `void bucleAudio(AudioEngine::Impl * imp)` | オーディオスレッドの本体。新しいコマンドまたは終了を最大 200 ms 待ち、取り出したコマンドを `ejecutarComando` で実行し、終了したサウンドを回収するために毎回バックエンドの `despachar(0.2f)` を呼び出し、キューを待っている側に通知する。エンジンが閉じられキューが空になると終了する。 |

## [`Audio/ExtensionesAudio.h`](../../FunshiEngineGL/src/Audio/ExtensionesAudio.h)

### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `inline bool esArchivoAudio(const std::filesystem::path & archivo)` | 小文字に変換したファイルの拡張子が `.wav`、`.ogg`、`.mp3` または `.flac` の場合は `true` を返す。 |

## [`Audio/GestorMusica.h`](../../FunshiEngineGL/src/Audio/GestorMusica.h)

### `class GestorMusica`

音楽プレーヤー。順序付きのトラックリスト（パス単位）、現在のトラックと次に入るトラック、トラック間のクロスフェード、次のトラックへの自動移行、バスの音量とミュートを管理する。スレッドを意識せず、`IMusicaBackend` 上で動作し、シーンの時間デルタで進行する。エンジンでは `AudioEngine` のオーディオスレッドがこれを作成・使用する。

| 関数 | 説明 |
|---|---|
| `explicit GestorMusica(IMusicaBackend & backend)` | 指定された音楽バックエンド上に、トラックなし、再生なし、バスの音量 1、デフォルトのフェード 2 秒、リストのリピート有効でプレーヤーを構築する。 |
| `~GestorMusica()` | プレイヤーが開いているすべてのトラック（現在、次、および進行中のフェードのもの）をバックエンドで停止して閉じる。 |
| `GestorMusica(const GestorMusica &) = delete` | 削除されたコピーコンストラクタ。`GestorMusica` はコピーできない。 |
| `GestorMusica & operator =(const GestorMusica &) = delete` | 削除されたコピー代入演算子。`GestorMusica` はコピーできない。 |
| `void establecerPistas(const std::vector<std::string> & rutas)` | トラックのリストを受け取ったパスで同じ順序のまま置き換え、空のものは破棄する。 |
| `void anadirPista(const std::string & ruta)` | トラックのリストの末尾にパスを追加する。空のパスは無視する。 |
| `void limpiarPistas()` | トラックリストを空にする。 |
| `std::vector<std::string> pistas() const` | 再生順のトラックリストのコピーを返す。 |
| `bool tienePista(const std::string & ruta) const` | パスがトラックのリストにある場合は `true` を返す。 |
| `int indiceDe(const std::string & ruta) const` | トラックリスト内でのパスの位置を返す。存在しない場合は -1 を返す。 |
| `void establecerRepetirLista(bool repetir)` | 最後のトラックが終わったときに、最初のトラックに戻る（`true`）か、ミュージックを停止する（`false`）かを定義する。 |
| `bool repetirLista() const` | トラックのリストが終了時に繰り返されるかどうかを返す。 |
| `bool reproducir(const std::string & ruta,float volumen=1.0f,float duracionFundido=-1.0f,bool bucle=false)` | `ruta` のトラックを [0, 1] に制限した音量で再生する。そのトラックがすでにフェードイン中または再生中であれば、再起動せずに音量とループのみを調整する。そうでなければフェード付きの切り替えを開始する（負の場合はデフォルトの長さ、0 の場合は即時）。パスが空の場合やバックエンドが開けなかった場合は `false` を返す。 |
| `bool reproducirSiguiente(float volumen=1.0f,float duracionFundido=-1.0f)` | リストの次のトラックへのフェード付き切り替えを開始する。次がない場合（リストが空、現在のトラックがリスト外、または繰り返しなしで終端）や開けなかった場合は `false` を返す。 |
| `void detener(float duracionFundido=0.0f)` | フェードイン中のトラックをキャンセルし、現在のトラックがあればそれを停止する。`duracionFundido > 0` の場合は音量 0 までのフェードアウトを開始し、そうでなければただちに停止して閉じ、現在の状態をクリアする。 |
| `void volumenBus(float volumen)` | 音楽バスの音量を [0, 1] に制限して設定し、バックエンドに適用する。 |
| `float volumenBusActual() const` | 音楽バスの音量を返す。 |
| `void silenciarBus(bool silenciado)` | 音楽バスのミュート状態を保存し、バックエンドに適用する。 |
| `bool busSilenciado() const` | 音楽バスがミュートされているかどうかを返す。 |
| `void duracionFundido(float segundos)` | フェードのデフォルトの長さを秒単位で設定する（最小 0）。 |
| `float duracionFundidoActual() const` | フェードのデフォルトの長さを秒単位で返す。 |
| `void actualizar(float deltaTime)` | プレーヤーを進める。進行中のフェードを進めるか、現在のトラックが終了していれば、ループの場合は再開し、そうでなければリストの次のトラックに移る（ない場合は停止する）。ループなしの場合、現在のトラックの残り時間がフェード時間以下になると次のトラックへのクロスフェードを開始する。 |
| `const std::string & pistaActual() const` | 再生中のトラックのパスを返す。ない場合は空である。 |
| `const std::string & pistaSiguiente() const` | 進行中のクロスフェードでフェードインしているトラックのパスを返す。ない場合は空である。 |
| `bool sonando() const` | 現在のトラック、またはフェードイン中のトラックがある場合は `true` を返す。 |
| `bool enFundido() const` | フェードが進行中の場合は `true` を返す。 |
| `float progresoFundido() const` | 進行中のクロスフェードの進捗を 0 から 1 で返す（フェードがない場合は 0）。 |
| `bool iniciarCambio(const std::string & ruta,float volumen,float duracionFundido,bool bucle=false)` | 進行中のフェードインをキャンセルし、新しいトラックを開いて音量 0 で開始し、現在のトラックからのクロスフェードを設定する。所要時間が 0 の場合は即座に切り替えを完了する。パスが空の場合や、バックエンドが開けないか再生できなかった場合は `false` を返す。 |
| `void avanzarFundido(float deltaTime)` | フェードに `deltaTime` を加え、[0, 1] の進捗を計算し、出ていくトラックの音量を線形に下げ、入ってくるトラックの音量を目標に向けて上げる。1 に達するとフェードを完了する。 |
| `void completarFundido()` | フェードを終了する。出ていくトラックを停止して閉じ、入ってくるトラックを目標音量にして現在のトラックとし、次のトラックとフェードの状態をリセットする。 |
| `void cancelarEntrada()` | アクティブなフェードがある場合、入ってくるトラックを停止して閉じ、フェードと次のトラックの状態をリセットし、現在のトラックはそのままにする。 |
| `std::string rutaSiguienteDeLista() const` | 現在のトラックの次のパスを返す。何も再生されていない場合は最初のもの、現在のトラックがリストにない場合や繰り返しなしで終端に達した場合は空、繰り返しありで終端に達した場合は最初のものを返す。 |

### `struct GestorMusica::Fundido`

進行中のフェードの状態。アクティブかどうか、出ていくトラックと入ってくるトラックの id（ない場合は 0）、長さ、経過時間と進捗、出ていく側・入ってくる側・目標の音量、両トラックのリストインデックス、入ってくるトラックをループ再生するかどうかを持つ。

## [`Audio/GestorMusica.cpp`](../../FunshiEngineGL/src/Audio/GestorMusica.cpp)

### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `float limitar(float valor,float minimo,float maximo)` | 区間 [`minimo`, `maximo`] に制限した `valor` を返す。 |

## [`Audio/IAudioBackend.h`](../../FunshiEngineGL/src/Audio/IAudioBackend.h)

### `class IAudioBackend`

`AudioEngine` がすべての再生を委譲する効果音バックエンドのインターフェース。デバイスのオープンとクローズ、2D または 3D ファイルの再生、音量、減衰、サウンドとリスナーの位置、終了したサウンドの回収を扱う。さらに `IMusicaBackend` を提供することもできる。`MiniAudioBackend`（miniaudio）と `NullAudioBackend`（デバイスなし）が実装する。

| 関数 | 説明 |
|---|---|
| `virtual ~IAudioBackend() = default` | デフォルトの仮想デストラクター。 |
| `virtual bool iniciar() = 0` | オーディオデバイスを開く。利用可能なハードウェアがない場合やドライバーを初期化できなかった場合は `false` を返す。 |
| `virtual void cerrar() = 0` | オーディオデバイスを閉じ、そのリソースを解放する。 |
| `virtual int reproducirArchivo(const std::string & ruta,float volumen,bool bucle,const float * posicion=nullptr) = 0` | 音量とループを指定してオーディオファイルを再生する。`posicion` を受け取った場合、サウンドは空間的（3D）になりその座標に配置される。`nullptr` の場合はグローバル（2D）になる。開始した場合は 0 より大きい id を返し、再生できなかった場合は 0 を返す。 |
| `virtual void detener(int id) = 0` | 指定した id のサウンドを停止する。 |
| `virtual void detenerTodo() = 0` | アクティブなすべてのエフェクトサウンドを停止する。 |
| `virtual void limpiarCacheEfectos()` | デコード済み効果音のキャッシュを解放する。デフォルトの実装は何もしない。 |
| `virtual void setVolumenMaestro(float volumen) = 0` | デバイスのマスター音量を設定する。 |
| `virtual void setVolumenEfectos(float)` | 効果音バスの音量を設定する。これは音楽に触れずにアクティブなすべての効果音にリアルタイムで影響する。デフォルトの実装は何もしない。 |
| `virtual void setVolumenSonido(int,float)` | 再生中のサウンドの音量を変更する。デフォルトの実装は何もしない。 |
| `virtual void setAtenuacionSonido(int,float,float,float)` | サウンドの 3D 減衰（最小距離、`rolloff` 係数、最大距離）を設定する。デフォルトの実装は何もしない。 |
| `virtual void setPosicionSonido(int id,float x,float y,float z) = 0` | アクティブなサウンドをワールド内で再配置する。 |
| `virtual void setListenerPosition(float x,float y,float z) = 0` | 3D 空間化のためにリスナー（カメラ）の位置を設定する。 |
| `virtual void setListenerOrientacion(float,float,float,float,float,float)` | ワールドの前方ベクトル（`fx`、`fy`、`fz`）と上方ベクトル（`ux`、`uy`、`uz`）でリスナーの向きを設定する。デフォルトの実装は何もしない。 |
| `virtual void despachar(float deltaTime) = 0` | 自然に終了したサウンドを回収して解放する。`deltaTime` は前回の呼び出しからの秒数である。 |
| `virtual IMusicaBackend * backendMusica()` | このバックエンドの音楽契約を返す。デフォルト実装は `nullptr`（音楽なし）を返す。 |

## [`Audio/IMusicaBackend.h`](../../FunshiEngineGL/src/Audio/IMusicaBackend.h)

### `enum EstadoPista`

音楽トラックの状態：`Detenida`（鳴っていない）、`Reproduciendo`（鳴っている）または `Terminada`（終端に達し、ループしていない）。

### `class IMusicaBackend`

`GestorMusica` がトラックを再生するために必要な最小限のインターフェース。トラックのオープンとクローズ、再生と停止、音量とループの変更、バスの音量とミュートの制御、状態・位置・長さの照会を扱う。`MiniAudioBackend` と `NullAudioBackend` が実装する。

| 関数 | 説明 |
|---|---|
| `virtual ~IMusicaBackend() = default` | デフォルトの仮想デストラクター。 |
| `virtual int abrirPista(const std::string & ruta) = 0` | ファイルを開いてトラックを準備する。0 より大きい識別子を返し、開けなかった場合は 0 を返す。 |
| `virtual void cerrarPista(int id) = 0` | トラックを解放する。再生を止め、そのリソースを手放す。 |
| `virtual bool reproducirPista(int id,float volumen) = 0` | 指定された音量（0〜1）でトラックを開始する。トラックがバックエンドに存在しない場合は `false` を返す。 |
| `virtual void detenerPista(int id) = 0` | トラックを停止する。 |
| `virtual void volumenPista(int id,float volumen) = 0` | 再生中であっても、トラックの音量（0〜1）を設定する。 |
| `virtual void fijarBuclePista(int id,bool bucle)` | トラックのネイティブなループを有効または無効にする。デフォルト実装は何もしない。 |
| `virtual void volumenBus(float volumen) = 0` | すべての音楽トラックの共通音量（0〜1）を設定する。 |
| `virtual void silenciarBus(bool silenciado) = 0` | 要求された音量を失わずに音楽バスをミュートまたは再有効化する。 |
| `virtual EstadoPista estadoPista(int id) = 0` | トラックの `EstadoPista` を返す。 |
| `virtual float posicionPista(int id) = 0` | トラックの再生位置を秒単位で返す（不明な場合は 0）。 |
| `virtual float duracionPista(int id) = 0` | トラックの全体の長さを秒単位で返す（ストリーミングのトラックのように、まだ不明な場合は 0）。 |

## [`Audio/MiniAudioBackend.h`](../../FunshiEngineGL/src/Audio/MiniAudioBackend.h)

### `class MiniAudioBackend`

`IAudioBackend` と `IMusicaBackend` を実装する miniaudio ベースの具象オーディオバックエンド。効果音はパスごとに 1 回メモリにデコードされ、再生ごとに効果音バス上で複製される。3D サウンドには逆距離減衰が適用される。音楽トラックは独自の音量を持つ音楽バス上でストリーミングとして開かれる。

| 関数 | 説明 |
|---|---|
| `MiniAudioBackend()` | miniaudio エンジンを初期化せずに内部状態を作成する。 |
| `bool iniciar() override` | `ma_engine` をステレオ、10 ms の周期で初期化し（Android では 48 kHz の低遅延な専用 AAudio デバイスを使用）、音楽バスと効果音バスを作成してそれぞれの音量を適用する。すでに開始済みか開始できた場合は `true` を、エンジン、デバイス、または音楽バスを作成できなかった場合は `false` を返す。 |
| `void cerrar() override` | 初期化済みであれば、エフェクトキャッシュを解放し、すべてのトラックを停止して閉じ、エフェクトバスとミュージックバスを破棄し、自前のデバイスを停止して、エンジンの初期化を解除する。 |
| `int reproducirArchivo(const std::string & ruta,float volumen,bool bucle,const float * posicion=nullptr) override` | 必要に応じてバックエンドを開始し、ファイルのプロトタイプを取得またはデコードしてキャッシュし、それをエフェクトバス上の新しいサウンドに音量とループ付きで複製する。`posicion` がある場合はデフォルトの逆数減衰で 3D に配置し、ない場合は空間化を無効にする。サウンドの id を返し、開始、デコード、起動のいずれかに失敗した場合は 0 を返す。 |
| `void detener(int id) override` | その id のアクティブなサウンドを停止して解放する。存在しない場合は何もしない。 |
| `void detenerTodo() override` | アクティブなすべてのエフェクトサウンドを停止して解放する。 |
| `void limpiarCacheEfectos() override` | アクティブな効果音をすべて停止し、キャッシュ内のデコード済みプロトタイプを解放する。エンジンが開始されていない場合はキャッシュを空にするだけである。 |
| `void setVolumenMaestro(float volumen) override` | 開始されていれば `ma_engine` の音量を設定する。 |
| `void setVolumenEfectos(float volumen) override` | 最小 0 に制限した効果音の音量を保存し、効果音バスが存在すればそれに適用する。 |
| `void setVolumenSonido(int id,float volumen) override` | その id のアクティブなサウンドの音量（最小 0）を設定する。存在しない場合は何もしない。 |
| `void setAtenuacionSonido(int id,float distMin,float rolloff,float distMax) override` | アクティブなサウンドに、最小距離（0.01 以上）、`rolloff`（0 以上）、最大距離（最小距離より大きい）による逆数減衰モデルを適用する。id が存在しない場合は何もしない。 |
| `void despachar(float deltaTime) override` | アクティブなサウンドを走査し、最後まで再生したものを解放して削除する。 |
| `void setPosicionSonido(int id,float x,float y,float z) override` | その id のアクティブなサウンドの新しい位置を保存して適用する。存在しない場合は何もしない。 |
| `void setListenerPosition(float x,float y,float z) override` | エンジンが開始されていれば、エンジンのリスナー 0 の位置を設定する。 |
| `void setListenerOrientacion(float fx,float fy,float fz,float ux,float uy,float uz) override` | エンジンが開始されていれば、エンジンのリスナー 0 の方向と上方ベクトルを設定する。 |
| `IMusicaBackend * backendMusica() override` | このオブジェクト自身を `IMusicaBackend` として返す。 |
| `int abrirPista(const std::string & ruta) override` | 音楽バスにぶら下がるストリーミングトラックとしてファイルを開く。トラックの id を返し、エンジンまたはバスが開始されていない場合、パスが空の場合、または開けなかった場合は 0 を返す。 |
| `void cerrarPista(int id) override` | その id のトラックを停止、解放、削除する。存在しない場合は何もしない。 |
| `bool reproducirPista(int id,float volumen) override` | トラックの音量を設定して開始する。トラックが存在しない場合や開始できなかった場合は `false` を返す。 |
| `void detenerPista(int id) override` | トラックを解放せずに停止する。存在しない場合は何もしない。 |
| `void volumenPista(int id,float volumen) override` | トラックの音量を設定する。存在しない場合は何もしない。 |
| `void fijarBuclePista(int id,bool bucle) override` | トラックのループを有効または無効にする。存在しない場合は何もしない。 |
| `void volumenBus(float volumen) override` | 音楽バスの音量を保存し、ミュート状態を考慮して適用する。 |
| `void silenciarBus(bool silenciado) override` | 音楽バスのミュート状態を保存し、その実効音量を再適用する。 |
| `EstadoPista estadoPista(int id) override` | トラックが最後まで達していれば `Terminada`、再生中であれば `Reproduciendo`、それ以外の場合や存在しない場合は `Detenida` を返す。 |
| `float posicionPista(int id) override` | トラックの位置を秒単位で返す（フレーム単位のカーソルをエンジンのサンプリング周波数で割ったもの）。存在しない場合や取得できない場合は 0 を返す。 |
| `float duracionPista(int id) override` | トラックの長さを秒単位で返す。存在しない場合やその長さがまだ不明な場合は 0 を返す。 |
| `~MiniAudioBackend()` | `cerrar()` でバックエンドを閉じ、内部状態を解放する。 |
| `void aplicarVolumenBus()` | 音楽バスのグループに実効音量を適用する。ミュートされている場合は 0、そうでなければ保存された音量である。バスが存在しない場合は何もしない。 |

## [`Audio/MiniAudioBackend.cpp`](../../FunshiEngineGL/src/Audio/MiniAudioBackend.cpp)

### `struct MiniAudioBackend::Impl`

`MiniAudioBackend` の内部状態。`ma_engine` エンジンと、Android では専用デバイス、パスごとにデコード済みの効果音プロトタイプのキャッシュ、id ごとのアクティブなサウンドのマップ、効果音バスと音楽バス用の miniaudio グループとその音量・ミュート、id ごとのストリーミング音楽トラックのマップを持つ。

### `struct MiniAudioBackend::Impl::SonidoActivo`

再生中の効果音。プロトタイプから複製された `ma_sound` と、空間サウンドの場合はワールド内での最後の位置を持つ。

### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `void callbackAudioAndroid(ma_device * dev,void * salida,const void *,ma_uint32 frames)` | Android におけるデバイスのデータコールバック。関連付けられた `ma_engine` から要求された PCM フレームを読み取り、出力 buffer に書き込む。Android でのみコンパイルされる。 |

## [`Audio/NullAudioBackend.h`](../../FunshiEngineGL/src/Audio/NullAudioBackend.h)

### `class NullAudioBackend`

デバイスを持たない、操作が空のオーディオおよび音楽バックエンド。オーディオハードウェアなしで `AudioEngine` を構築できる。再生は 0 を返し、トラックは開かれず、トラックの状態は常に `Detenida` である。

| 関数 | 説明 |
|---|---|
| `bool iniciar() override` | デバイスを開かず、`false` を返す。 |
| `void cerrar() override` | 何もしない。 |
| `int reproducirArchivo(const std::string &,float,bool,const float * =nullptr) override` | 何も再生せず 0 を返す。 |
| `void detener(int) override` | 何もしない。 |
| `void detenerTodo() override` | 何もしない。 |
| `void setVolumenMaestro(float) override` | 何もしない。 |
| `void despachar(float) override` | 何もしない。 |
| `void setPosicionSonido(int,float,float,float) override` | 何もしない。 |
| `void setListenerPosition(float,float,float) override` | 何もしない。 |
| `IMusicaBackend * backendMusica() override` | このオブジェクト自身を `IMusicaBackend` として返す。 |
| `int abrirPista(const std::string &) override` | 何も開かずに 0 を返す。 |
| `void cerrarPista(int) override` | 何もしない。 |
| `bool reproducirPista(int,float) override` | 何も再生せず `false` を返す。 |
| `void detenerPista(int) override` | 何もしない。 |
| `void volumenPista(int,float) override` | 何もしない。 |
| `void volumenBus(float) override` | 何もしない。 |
| `void silenciarBus(bool) override` | 何もしない。 |
| `EstadoPista estadoPista(int) override` | 常に `EstadoPista::Detenida` を返す。 |
| `float posicionPista(int) override` | 常に 0 を返す。 |
| `float duracionPista(int) override` | 常に 0 を返す。 |
