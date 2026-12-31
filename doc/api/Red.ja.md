# API リファレンス — Red

[Español](Red.md) · [English](Red.en.md) · [Português](Red.pt.md) · [Русский](Red.ru.md) · [Deutsch](Red.de.md) · **日本語**

UDP 上のエンジンのマルチプレイヤーサブシステム。パケットのバイナリ形式とセッション `SesionRed`（権威サーバー、またはチャレンジによるハンドシェイクを行うクライアント、信頼性ありとなしのチャネル、ACK、再送、ping、タイムアウト）を定義し、その上にスクリプト用のネットワーク API `RedScripts` を構築する。これは型付きメッセージ、順序保証チャネル、分割メッセージ、リスナーへの通知、同期されたシーン切り替えを備える。

`FunshiEngineGL/src/` の各ファイルについて、そのクラス・構造体・共用体・列挙型を示し、各型の下にすべてのメンバー関数の表を置きます。型に属さない関数(フリー関数、名前空間レベルの関数、ファイル内部の関数)は各ファイルの末尾に示します。

## [`Red/ProtocoloRed.h`](../../FunshiEngineGL/src/Red/ProtocoloRed.h)

### `enum FunshiRed::TipoPaquete`

UDP プロトコルのパケットの種類：ハンドシェイク（`HandshakeReq`、`Desafio`、`Respuesta`、`HandshakeAck`、`Rechazo`）、データ（`DatosUnreliable`、`DatosReliable`）、確認応答（`Ack`）、ハートビート（`Ping`、`Pong`）、`Desconexion`。

### `enum FunshiRed::MotivoRed`

接続が閉じられた、または開けなかった理由。相手側またはローカルでのクローズ、応答なし、サーバー満員、バージョンまたはゲームの不一致、誤ったキー、信頼性のある送信の喪失、サーバーによる拒否またはキック、名前の未解決、参加の未完了などがある。`Rechazo` または `Desconexion` パケットの `ack` フィールドで送られ、スクリプトから参照できる。

### `struct FunshiRed::CabeceraPaquete`

各パケットの 14 バイトのヘッダー。マジックナンバー `FNSH`、種類、チャンネルバイト（ビット 0 は信頼性あり、ビット 1 はスクリプト API のメッセージ）、シーケンス番号、`ack` フィールド、ピアの id、ペイロードのサイズを持つ。

### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `int codificarPaquete(const CabeceraPaquete & cab,const void * payload,std::uint8_t * outBuf,int maxOut)` | ヘッダーをリトルエンディアンでシリアライズし、ペイロードを `outBuf` にコピーする。書き込んだバイト数を返す。buffer が null の場合、ペイロードが最大値を超える場合、または `maxOut` に収まらない場合は 0 を返す。 |
| `bool decodificarPaquete(const std::uint8_t * buf,int tam,CabeceraPaquete & outCab,const std::uint8_t * & outPayload)` | `buf` のヘッダーを読み込み、マジックナンバーと、宣言されたペイロードサイズが最大値と `tam` に収まることを検証し、`outPayload` をペイロードに向ける（空の場合は `nullptr`）。パケットが無効な場合は `false` を返す。 |
| `inline void escribirU16(std::uint8_t * p,std::uint16_t v)` | リトルエンディアンの 16 ビット整数を `p` に書き込む。 |
| `inline void escribirU32(std::uint8_t * p,std::uint32_t v)` | リトルエンディアンの 32 ビット整数を `p` に書き込む。 |
| `inline void escribirU64(std::uint8_t * p,std::uint64_t v)` | リトルエンディアンの 64 ビット整数を `p` に書き込む。 |
| `inline std::uint16_t leerU16(const std::uint8_t * p)` | `p` からリトルエンディアンの 16 ビット整数を読み込んで返す。 |
| `inline std::uint32_t leerU32(const std::uint8_t * p)` | `p` からリトルエンディアンの 32 ビット整数を読み込んで返す。 |
| `inline std::uint64_t leerU64(const std::uint8_t * p)` | `p` からリトルエンディアンの 64 ビット整数を読み込んで返す。 |
| `std::uint64_t sipHash24(const std::uint8_t clave[16],const void * datos,std::size_t tam)` | 16 バイトのキーを用いて、`datos` の `tam` バイトの 64 ビット SipHash-2-4 ダイジェストを計算する。ハンドシェイクのチャレンジとキーの検証に使用し、暗号化は行わない。 |
| `inline bool seqEsMasReciente(std::uint16_t a,std::uint16_t b)` | 16 ビットの循環オーバーフローを考慮して、シーケンス `a` が `b` より後であれば `true` を返す。 |

## [`Red/ProtocoloRed.cpp`](../../FunshiEngineGL/src/Red/ProtocoloRed.cpp)

### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `inline std::uint64_t rotl(std::uint64_t x,int b)` | `x` を左に `b` ビット回転した値を返す。 |
| `inline void ronda(std::uint64_t & v0,std::uint64_t & v1,std::uint64_t & v2,std::uint64_t & v3)` | 4 つの状態 `v0`〜`v3` に SipHash の SipRound を 1 ラウンド適用し、その場で変更する。 |

## [`Red/RedScripts.h`](../../FunshiEngineGL/src/Red/RedScripts.h)

### `enum FunshiRed::CanalRed`

型付きメッセージのチャンネル：`NoConfiable`（失われる可能性があり、各プレイヤーの最新のもののみ配信される）、`Confiable`（必ず届くが順序は任意）または `EnOrden`（必ず届き、送信順に届く）。

### `enum FunshiRed::AvisoRed`

`RedScripts` のリスナーが受け取る通知。サーバーでのプレイヤーの参加と退出（`ConectarJugador`、`DesconectarJugador`、`PedirEntrada`）、クライアントでの接続・失敗・切断（`Conectarse`、`FallarConexion`、`PerderConexion`）、メッセージの到着（`Recibir`）、全員でのシーン読み込み完了（`EscenaListaEnTodos`）がある。

### `enum FunshiRed::EstadoRed`

スクリプトのネットワーク API の状態：`Desconectado`、`Servidor`、`Conectando`（名前の解決中、ハンドシェイク中、承認待ち）または `Conectado`。

### `struct FunshiRed::DatosAvisoRed`

ネットワークリスナーが受け取るデータ。通知、プレイヤー、理由、メッセージの種類・バイト列・チャンネル、参加要求時に送られたテキストまたはシーン名、および `PedirEntrada` のリスナーが拒否するために `false` にする `aceptar` を持つ。ポインタは呼び出しの間のみ有効である。

### `struct FunshiRed::OpcionesServidorRed`

サーバー開始時のオプション。マッチのキー（空 = キーなし）、ゲームの識別子、待ち受け IP、サーバーがローカルプレイヤー（id 0）を持つかどうかを持つ。

### `struct FunshiRed::OpcionesConexionRed`

クライアントとして接続する際のオプション。マッチのキー、サーバー向けの参加テキスト（例：プレイヤー名）、ゲームの識別子を持つ。

### `class FunshiRed::RedScripts`

`SesionRed` 上に構築されたスクリプト向けのネットワーク API。キーの証明と手動承認を伴う 2 段階の参加、3 つのチャンネルでの型付きメッセージ、断片に分割される最大 64 KB の信頼性のあるメッセージ、各スクリプトが登録したリスナーをメインスレッドで呼び出す通知、バックグラウンドでの名前解決、サーバーとクライアント間で同期されたシーン変更を追加する。

| 関数 | 説明 |
|---|---|
| `explicit RedScripts(SesionRed & sesion)` | 指定されたセッション上に、`Desconectado` 状態で API を作成する。 |
| `~RedScripts()` | 接続を閉じ、すべてのリスナーを取り除いて、その解放関数を呼び出す。 |
| `RedScripts(const RedScripts &) = delete` | 削除されたコピーコンストラクタ。`RedScripts` はコピーできない。 |
| `RedScripts & operator =(const RedScripts &) = delete` | 削除されたコピー代入演算子。`RedScripts` はコピーできない。 |
| `bool iniciarServidor(int puerto,int maxJugadores,const OpcionesServidorRed & opciones={})` | 既存の接続をすべて閉じ、ゲーム id を設定し、最大プレイヤー数と指定したオプションで `puerto`（0 の場合はシステムが選択）でサーバーとしてセッションを開始する。ポートが無効な場合や開けなかった場合は `false` を返す。 |
| `bool conectar(const std::string & direccion,int puerto,const OpcionesConexionRed & opciones={})` | 既存の接続をすべて閉じ、クライアントとして接続を開始する。IP の場合はただちにハンドシェイクを開始する。名前の場合はそれを解決するデタッチされたスレッドを起動して `true` を返し、名前が存在しなければ `FallarConexion` 通知が届く。アドレスが空の場合やポートが無効な場合は `false` を返す。 |
| `void desconectar()` | 通知を発行せずにセッションを閉じ、状態をリセットして、保留中の通知とメッセージを破棄する。リスナーは登録されたままである。 |
| `bool expulsar(int jugador)` | サーバーで、理由 `Expulsado` でプレイヤーを追放する。サーバーでない場合やプレイヤーが存在しない場合は `false` を返す。 |
| `EstadoRed estado() const` | ネットワーク API の現在の状態を返す。 |
| `bool esServidor() const` | サーバーとして動作している場合は `true` を返す。 |
| `bool estaConectado() const` | 接続済みで承認されたクライアントである場合は `true` を返す。 |
| `int miId() const` | サーバーでは 0 を、接続済みのクライアントでは割り当てられた id を、それ以外では -1 を返す。 |
| `std::vector<int> jugadores() const` | セッションのプレイヤーの id を返す。サーバーでは、ローカルプレイヤーがいれば 0 と承認済みのクライアントを、クライアントではサーバー（0）と自身の id を返す。 |
| `int cantidadConectados() const` | 接続されている他の承認済み機器の数を返す。サーバーでは承認済みのクライアント数、接続中のクライアントでは 1、接続がない場合は 0 である。 |
| `float ping(int jugador) const` | そのプレイヤーとの往復時間をミリ秒単位で返す。承認されていない場合や該当しない場合（クライアントではプレイヤー 0 のみ有効）は -1 を返す。 |
| `float perdida(int jugador) const` | そのプレイヤーとの間の最近のパケット損失率（0 から 1）を返す。承認されていない場合や該当しない場合は -1 を返す。 |
| `MotivoRed ultimoMotivo() const` | 直前の接続の終了または障害の理由を返す。 |
| `bool enviar(int destino,const std::string & tipo,const void * datos,int tam,CanalRed canal)` | 指定したチャネルで型付きメッセージを、承認済みのプレイヤー、全員（-1、サーバーから）、またはサーバー（クライアントから）に送信する。型やサイズが無効な場合、宛先が適切でない場合、またはいずれかの送信をキューに入れられなかった場合は `false` を返す。 |
| `int recibir(int * jugador,std::string * tipo,CanalRed * canal,void * buffer,int maxTam)` | どのリスナーにも取得されなかった次の型付きメッセージを取り出し、プレイヤー、型、チャンネルを書き込む。そのサイズを返し、ない場合（またはメッセージが空の場合）は 0 を返す。buffer が足りない場合は必要なサイズを負の値で返し、メッセージをキューに残す。 |
| `bool enviarCrudo(int destino,const void * datos,int tam,bool confiable)` | 型付きメッセージ層の外で、承認済みのピア間でのみ型なしのバイトを送信する。クライアントからサーバーへ、サーバーからプレイヤーまたは全員へである。有効な宛先がない場合やいずれかの送信に失敗した場合は `false` を返す。 |
| `int recibirCrudo(int * jugador,void * buffer,int maxTam)` | 次の型なしメッセージを取り出し、送信元のプレイヤーを書き込む。そのサイズを返し、ない場合は 0 を、buffer が足りない場合は必要なサイズを負の値で返す。 |
| `int suscribir(Dueno dueno,AvisoRed aviso,const std::string & tipo,Oyente oyente,Funcion liberar={})` | 指定された通知に対する所有者のリスナーを登録し（`Recibir` の場合は `tipo` でフィルタリングし、空は任意を意味する）、その id（> 0）を返す。リスナーが空の場合や型が最大長を超える場合は 0 を返して `liberar` を呼び出す。 |
| `bool desuscribir(int id)` | その id のリスナーを取り除き、その `liberar` を呼び出す（実行中であれば進行中の呼び出しの終了時に）。存在しない場合は `false` を返す。 |
| `void quitarDe(Dueno dueno)` | 所有者のすべてのリスナーを取り除く。`nullptr` の場合はすべてのリスナーを取り除く。 |
| `std::size_t oyentes(Dueno dueno=nullptr) const` | 所有者のリスナー数を返す。`nullptr` の場合は総数を返す。 |
| `void actualizar(float dt)` | フレームごとに 1 回呼び出される。保留されていた通知を配信し、実行中の名前解決を完了させ、セッションを進め、そのイベントとメッセージを処理してリスナーを呼び出し、`kTiempoEntrada` 秒以内に参加を完了しなかったクライアントをキックする（または自身の接続を失敗させる）。 |
| `void retenerAvisos(bool retener)` | 通知の保留を有効または無効にする。有効な間（たとえばゲームの一時停止中）は `PedirEntrada` を除いて通知をキューに入れ、無効にしたときに順に配信する。 |
| `std::size_t avisosRetenidos() const` | 配信を待って保留されている通知の数を返す。 |
| `void fijarPedirEscena(PedirEscena pedir)` | API がゲームに名前でシーンの読み込みを要求するための関数を設定する。この関数は、シーンが存在しない場合やすでに切り替えが要求されている場合に `false` を返す必要がある。 |
| `bool cambiarEscenaParaTodos(const std::string & nombre)` | サーバーで、シーンをローカルに読み込むよう要求し、承認済みの各クライアントにそこへ切り替える要求を送信する。全員が完了すると `EscenaListaEnTodos` が発行される。サーバーでない場合、名前が無効な場合、別の変更が進行中の場合、またはシーンを要求できなかった場合は `false` を返す。 |
| `bool cambiandoEscenaParaTodos() const` | 要求したシーンの読み込みを全員が終えるのをサーバーが待っている間、`true` を返す。 |
| `const std::string & escenaDeLaPartida() const` | サーバーが全員に対して要求した最後のシーンを返す。何も要求していない場合は空文字列を返す。 |
| `void empezarCargaEscena()` | シーンの読み込み開始をマークする。この時点から届くメッセージと通知は新しいシーンのために保持される。 |
| `void terminarCargaEscena()` | シーンのロード終了をマークする。クライアントでは要求したシーンをロードしたことをサーバーに通知し、ロード中に保留したものを配信する。同期中のサーバーでは自身を準備完了としてマークし、全員がロードを終えたかを確認する。 |
| `bool cargandoEscena() const` | シーンの読み込みが進行中の間、`true` を返す。 |
| `std::size_t retenidosPorEscena() const` | シーンのロード完了を待っているメッセージと通知の数を返す。 |
| `SesionRed & sesion()` | 基盤となる `SesionRed` を返す。 |
| `static RedScripts & global()` | `sesionRedGlobal()` の上に構築された `RedScripts` のグローバルインスタンスを返す。 |
| `void reiniciarEstado()` | `Desconectado` に戻り、名前解決、チーム、メッセージキュー、シーンの同期状態をクリアする。 |
| `void procesarEventosSesion()` | セッションのイベントを消費する。サーバーでは、新しいプレイヤーのチームを作成してウェルカムメッセージを送り、去ったプレイヤーを取り除き、承認済みであった場合は `DesconectarJugador` を通知する。クライアントでは、接続時にサーバーのチームを準備し、切断時には `FallarConexion` または `PerderConexion` を通知する。 |
| `void procesarMensajes()` | セッションからメッセージを取り出し、スクリプト層または型なしメッセージのキューに振り分ける。クライアントが承認を待っている間は順序付きのメッセージのみを処理し、残りは保持する。 |
| `void procesarCapa(Equipo & equipo,int jugador,MensajeRecibido & msg)` | スクリプト層のメッセージを処理する。シーケンス番号を持つ（かつ信頼性がある）場合は到着順の処理に回し、そうでなければ直接展開する。 |
| `void procesarEnOrden(Equipo & equipo,int jugador,MensajeRecibido msg)` | シーケンス番号が期待どおりであれば、そのメッセージと後ろで待っていたメッセージを順に展開する。それより後であれば順序外として（上限まで）保存し、それより前であれば破棄する。 |
| `void procesarDesempaquetado(Equipo & equipo,int jugador,const std::uint8_t * p,int tam,std::uint8_t marca)` | マークに応じてメッセージの本体を解釈する。制御メッセージであれば `procesarControl` に渡し、分割片を蓄積して最後の片を受け取った時点で組み立てたメッセージを渡すか、単純な型付きメッセージを渡す。承認されていないクライアントのデータや矛盾した分割片は破棄する。 |
| `void procesarControl(Equipo & equipo,int jugador,const std::uint8_t * p,int tam)` | 制御メッセージを処理する。サーバーでは、パスワードの証明でクライアントの参加を検証する（一致しない場合は `ClaveIncorrecta` でキックする）か、シーンを読み込んだことを記録する。クライアントでは、ウェルカムメッセージに証明とテキストで応答し、受け入れられると参加し、シーンの要求に対応する。 |
| `void entregar(int jugador,std::string tipo,CanalRed canal,const std::uint8_t * datos,int tam)` | 型付きメッセージを配信する。シーンを読み込み中であれば保持し、その型を受け付けるリスナーがいれば `Recibir` を通知し、そうでなければ `recibir` 用にキューに入れる。キューが一杯の場合は最も古いものを破棄する。 |
| `void entregarCrudo(MensajeRecibido msg)` | 型なしメッセージを `recibirCrudo` 用にキューに入れる。キューが一杯の場合は最も古いものを破棄する。 |
| `void avisar(DatosAvisoRed & datos)` | 通知を発行する。シーンの読み込み中、または通知が保留されている場合（`PedirEntrada` を除く）は保留し、そうでなければリスナーを呼び出す。 |
| `void llamarOyentes(DatosAvisoRed & datos)` | 所有者をスレッドに設定したうえで、その通知（`Recibir` の場合は型も）を購読しているアクティブな各リスナーを呼び出し、例外を捕捉して記録する。自身の呼び出し中に削除されたリスナーは解放する。 |
| `void entregarRetenidos()` | 通知の保持が無効であれば、保持していた通知を順に配信する。 |
| `void retenerPorEscena(bool mensaje,const DatosAvisoRed & datos)` | シーンのロード完了時に配信するため、メッセージまたは通知のコピーをそのバイト列とともに保存する。上限を超えた場合は最も古いものを破棄する。 |
| `void entregarRetenidosEscena()` | シーンの読み込みがない間、読み込み中に保持していたものをメッセージまたは通知として順に再配信する。 |
| `bool mandarEscena(int jugador,const std::string & nombre)` | 指定したシーンへの切り替えを要求する制御メッセージをプレイヤーに送信する。キューに入れられたかどうかを返す。 |
| `void recibirPedidoEscena(const std::string & nombre)` | クライアントで、届くものの保持を開始し、サーバーが要求したシーンの読み込みをゲームに要求する。できない場合は読み込みを終了し、現在のシーンにとどまる。 |
| `void marcarListo(int jugador)` | シーンの読み込みが未完了のプレイヤーからそのプレイヤーを除き、全員がそろったかを確認する。 |
| `void comprobarEscenaLista()` | サーバーが同期中で、すでにローカルで読み込みを終え、欠けているプレイヤーがいなければ、同期を終了してシーン名付きで `EscenaListaEnTodos` を発行する。 |
| `void soltar(const std::shared_ptr<Suscripcion> & s)` | 購読を無効化してレジストリから削除する。使用中でなければその `liberar` を呼び出して関数を解放し、使用中であれば進行中の呼び出しの終了時にそれを行う。 |
| `bool enviarCapa(int jugador,Equipo & equipo,std::uint8_t marcaBase,const std::vector<std::uint8_t> & cuerpo,bool confiable)` | マーク、該当する場合はピアのシーケンス番号、本文でスクリプト層のパケットを構築し、セッションを通じて送信する。キューに入れられなかった場合は `false` を返す。シーケンスは送信された場合にのみ進める。 |
| `bool enviarControl(int jugador,std::uint8_t codigo,const std::vector<std::uint8_t> & datos)` | 指定したコードとデータで、信頼性のある順序付きの制御メッセージをプレイヤーに送信する。ピアが存在しない場合やキューに入れられなかった場合は `false` を返す。 |
| `bool enviarA(int jugador,Equipo & equipo,const std::string & tipo,const void * datos,int tam,CanalRed canal)` | 型付きメッセージをピアに送信する。収まれば 1 つのパケットで、信頼性キューにすべての分の空きがあれば信頼性のある順序付きの断片に分割して送る。信頼性のないチャネルで収まらない場合や空きが不足している場合は `false` を返す。 |
| `void empezarConexion(const DireccionUdp & direccion)` | 解決されたアドレスへのセッションの接続を開始する。失敗した場合は理由を保存し、`Desconectado` に戻る。 |
| `void fallar(MotivoRed motivo)` | セッションを閉じ、状態をリセットし、理由を保存して、通知 `FallarConexion` を発行する。 |
| `void aprobar(int jugador,Equipo & equipo,const std::string & texto)` | クライアントのテキストで `PedirEntrada` を発行する。リスナーが拒否した場合は `RechazadoPorServidor` でキックし、そうでなければ承認済みとしてマークし、参加を確認し、`ConectarJugador` を通知し、マッチのシーンがあればその読み込みを要求する。 |
| `void entrarCliente()` | クライアントを `Conectado` に遷移させ、`Conectarse` を発行して、承認前に保持していたメッセージを処理する。 |
| `std::uint64_t pruebaClave(const std::string & clave,std::uint64_t numero) const` | パスワードの証明を返す。SipHash でパスワードから 16 バイトの鍵を導出し、それでウェルカムメッセージの番号に署名する。これによりパスワードはネットワーク上を流れない。 |

### `struct FunshiRed::RedScripts::MensajeTipado`

スクリプトが `recibir` で読み取るのを待っている型付きメッセージ。送信元のプレイヤー、種類、チャンネル、バイト列を持つ。

### `struct FunshiRed::RedScripts::Armado`

断片に分割されたメッセージの組み立て状態。アクティブかどうか、種類、チャンネル、想定される合計サイズ、これまでに受信したバイト列を持つ。

### `struct FunshiRed::RedScripts::Equipo`

リモート機器ごとの状態。承認されたかどうか、ウェルカムの番号、参加の待機時間、順序付きの送信・受信シーケンス、順序外で届いたメッセージ、断片の組み立て、クライアントでは承認前に受信したメッセージを持つ。

### `struct FunshiRed::RedScripts::Suscripcion`

リスナーのレコード。id、所有者、フィルタする通知と種類、リスナー関数、解放関数、まだアクティブかどうか、それを使用している実行中の呼び出し数を持つ。

### `struct FunshiRed::RedScripts::AvisoRetenido`

通知が一時停止されている間に保留される通知。メッセージのバイト列の独自のコピーを持つ。

### `struct FunshiRed::RedScripts::RetenidoEscena`

シーンの読み込み中に保留されるメッセージまたは通知。そのバイト列のコピーを持つ。`mensaje` はメッセージとして再配信するか通知として再配信するかを示す。

## [`Red/RedScripts.cpp`](../../FunshiEngineGL/src/Red/RedScripts.cpp)

### `struct FunshiRed::RedScripts::Resolucion`

別スレッドでのホスト名解決の共有状態。mutex、完了したかどうか、成功したかどうか、見つかったアドレスを持つ。

### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `bool usaOrden(std::uint8_t marca)` | スクリプト層のメッセージのマーカーが、順序保証チャネル、制御メッセージ、または分割片を示す場合、すなわちシーケンス番号を持つ場合は `true` を返す。 |
| `std::uint64_t numeroAlAzar()` | `std::random_device` で一度だけシードした `mt19937_64` ジェネレーターから、ゼロでない 64 ビットの乱数を返す。 |
| `void agregar(std::vector<std::uint8_t> & v,const void * p,std::size_t n)` | `p` から `n` バイトをベクトルの末尾に追加する。 |

## [`Red/SesionRed.h`](../../FunshiEngineGL/src/Red/SesionRed.h)

### `enum FunshiRed::EstadoSesion`

`SesionRed` の状態：`Desconectado`、`Host`（サーバー）、`Conectando`（ハンドシェイク中のクライアント）または `Conectado`。

### `struct FunshiRed::MensajeRecibido`

セッションが受信したメッセージ。送信元ピアの id、信頼性のあるチャンネルで届いたかどうか、スクリプト層に属するかどうか（`capa`）、そのバイト列を持つ。

### `enum FunshiRed::TipoEventoRed`

セッションのイベント。サーバーでは `JugadorConectado` と `JugadorDesconectado`、クライアントでは `Conectado`、`ConexionFallida`、`ConexionPerdida`。

### `struct FunshiRed::EventoRed`

種類、影響を受けるピア（0 = クライアントから見たサーバー）、理由を持つセッションのイベント。

### `class FunshiRed::SesionRed`

権威サーバー（最大 16 クライアント）またはクライアントとして動作する UDP マルチプレイヤーセッション。チャレンジ付きのハンドシェイク、シーケンス付きの非信頼チャンネル、ACK・再送・重複検出を伴う信頼チャンネル、ping と損失を計測するハートビート、タイムアウト、キック、メッセージとイベントのキューを実装する。スレッドセーフではなく、メインスレッドから使用する。

| 関数 | 説明 |
|---|---|
| `SesionRed() = default` | デフォルトコンストラクタ。セッションは切断状態で、ソケットは開かれていない。 |
| `~SesionRed()` | `cerrar` を呼び出し、ピアに切断を通知してソケットを閉じる。 |
| `SesionRed(const SesionRed &) = delete` | 削除されたコピーコンストラクタ。`SesionRed` はコピーできない。 |
| `SesionRed & operator =(const SesionRed &) = delete` | 削除されたコピー代入演算子。`SesionRed` はコピーできない。 |
| `bool iniciarHost(std::uint16_t puerto,int maxClientes=10,const std::string & ipEscucha=std::string ())` | 以前のセッションを閉じ、`ipEscucha`（空の場合はすべてのインターフェース）の `puerto` でサーバーとしてソケットを開き、チャレンジ用のシークレットを生成して、最大 `maxClientes` クライアント（1 から 16）の `Host` に移行する。IP が無効な場合やソケットを開けなかった場合は `false` を返す。 |
| `bool conectarCliente(const std::string & ip,std::uint16_t puerto)` | `ip`（名前の場合があり、問い合わせ中にブロックすることがある）を解決し、クライアントとして接続する。解決できなかった場合は理由 `NombreNoResuelto` で `false` を返す。 |
| `bool conectarCliente(const DireccionUdp & direccion)` | 以前のセッションを閉じ、クライアントソケットを開き、サーバーをピア 0 として登録し、`Conectando` に遷移して最初のハンドシェイクを送信する。アドレスが無効な場合やソケットを開けなかった場合は `false` を返す。 |
| `void cerrar()` | ソケットが開いていれば、そのトークンを付けた `Desconexion` を各クライアント（サーバーとして）またはサーバー（接続済みクライアントとして）に送信し、理由 `CerradaLocal` を設定する。その後セッションをリセットする。 |
| `bool expulsar(int peerId,MotivoRed motivo)` | サーバーで、理由付きの `Desconexion` をクライアントに 2 回送信し、それを解放する。サーバーでない場合やピアがアクティブでない場合は `false` を返す。 |
| `void actualizar(float dt)` | クロックを進め（`dt` は 0.25 秒に制限）、受信パケットを処理する。ハンドシェイク中のクライアントではハンドシェイクを再送しタイムアウトで失敗させ、接続中は ping を送信し、未確認の信頼パケットを再送し、`SinRespuesta` または `EnvioPerdido` で切り離すか閉じる。 |
| `bool enviar(int peerDestino,const void * datos,int tam,bool confiable,bool capa=false)` | 信頼性のあるチャネルまたはないチャネルで、クライアント（`peerDestino` > 0）、全員（サーバーから -1）、またはサーバー（クライアントから）にデータを送信する。`capa` を指定すると、メッセージをスクリプト API のものとしてマークする。接続がない場合、サイズが無効な場合、またはいずれかの宛先で失敗した場合は `false` を返す。 |
| `int recibir(int * outPeerId,void * buffer,int maxTam)` | 受信パケットを処理し、次のメッセージを `buffer` にコピーする。そのサイズを返し、メッセージがない場合は 0 を返す。buffer が足りないか null の場合は必要なサイズを負の値で返し、メッセージをキューに残す。 |
| `bool tomarMensaje(MensajeRecibido & out)` | 受信パケットを処理し、次の完全なメッセージを `out` に移す。ない場合は `false` を返す。 |
| `bool tomarEvento(EventoRed & out)` | キューから次のイベントを `out` に取り出す。ない場合は `false` を返す。 |
| `void fijarIdJuego(std::uint32_t id)` | ハンドシェイクで送信されるゲーム識別子を設定する。0 はあらゆるものを受け付ける。 |
| `std::uint32_t idJuego() const` | 設定されたゲーム識別子を返す。 |
| `MotivoRed ultimoMotivo() const` | 直前の終了または拒否の理由を返す。 |
| `EstadoSesion estado() const` | セッションの現在の状態を返す。 |
| `int miPeerId() const` | 自身の id を返す。サーバーでは 0、接続済みのクライアントでは割り当てられた id、ない場合は -1 である。 |
| `int cantidadPeers() const` | サーバーではアクティブなクライアント数、接続中のクライアントでは 1、それ以外では 0 を返す。 |
| `std::vector<int> peersActivos() const` | サーバーではアクティブなクライアントの id を、接続済みのクライアントでは `{0}` を返す。 |
| `float ping(int peerId) const` | ピアとの平滑化した往復時間をミリ秒単位で返す。測定値がない場合やピアが存在しない場合は -1 を返す。 |
| `float perdida(int peerId) const` | ピアとのパケット損失の移動平均（0 から 1）を返す。ピアが存在しない場合は -1 を返す。 |
| `std::uint16_t puertoLocal() const` | ソケットのローカルポートを返す。 |
| `int espacioConfiable(int peerId) const` | 上限 `kMaxPendientes` に達するまでに、そのピアに対してあといくつ信頼性メッセージをキューに入れられるかを返す。ピアが存在しない場合は -1 を返す。 |
| `int pendientesAck() const` | すべてのピアで確認応答を待っている信頼性パケットの総数を返す。 |
| `void simularPerdida(int porcentaje)` | テスト用に、送信せずに破棄する送信パケットの割合を設定する。0 でシミュレーションを無効にする。 |
| `void procesarEntrantes()` | ソケットから最大 256 個のデータグラムを読み込み、デコードできないものは破棄して、状態に応じてサーバーまたはクライアントのハンドラーに振り分ける。 |
| `void procesarPaqueteHost(const DireccionUdp & origen,const CabeceraPaquete & cab,const std::uint8_t * payload)` | サーバーでは、挨拶に対してアドレスに紐づくチャレンジで応答し、応答（バージョン、ゲーム、現在または直前の時間帯のチャレンジ）を検証してスロットを割り当てるか、満員として拒否する。既知のピアについては ACK、ping、pong、トークン付きの切断、データを処理する。 |
| `void procesarPaqueteCliente(const DireccionUdp & origen,const CabeceraPaquete & cab,const std::uint8_t * payload)` | クライアントでは、サーバーからのパケットのみを受け付ける。チャレンジに応答し、拒否された場合は閉じ、`HandshakeAck` の id とトークンで `Conectado` に移行し、ACK、ping、pong、トークン付きの切断、データを処理する。 |
| `void manejarDatosRecibidos(PeerRemoto & peer,const CabeceraPaquete & cab,const std::uint8_t * payload)` | 信頼性のあるデータを ACK で確認して重複を破棄し、最後に受信したものより古い信頼性のないデータを破棄し、空でないメッセージをキューに入れる。キューが満杯の場合は最も古いものを破棄する。 |
| `bool enviarAPeer(PeerRemoto & peer,const void * datos,int tam,bool confiable,bool capa)` | チャネルの次のシーケンス番号でデータパケットをエンコードしてピアに送信する。信頼性がある場合は再送のために保存する。ピアがアクティブでない場合、サイズが無効な場合、または信頼性キューが一杯の場合は `false` を返す。 |
| `void enviarPaquete(const DireccionUdp & dest,TipoPaquete tipo,std::uint16_t peerId,std::uint16_t ack=0,const void * payload=nullptr,int tamPayload=0)` | 指定した種類、ピア id、`ack` フィールド、ペイロードで小さな制御パケットをエンコードして送信する。 |
| `bool enviarCrudo(const DireccionUdp & dest,const void * datos,int tam)` | 損失シミュレーションが破棄を決定しない限り、バイトをソケットで送信する（破棄する場合は送信せずに `true` を返す）。送信が完全であったかどうかを返す。 |
| `void enviarSaludoCliente()` | プロトコルのバージョンとゲーム id を含むハンドシェイクをサーバーに送信する。チャレンジをすでに受け取っていればそれを含む `Respuesta` として、そうでなければ `HandshakeReq` として送る。 |
| `PeerRemoto * buscarPeerPorDireccion(const DireccionUdp & dir)` | そのアドレスを持つアクティブなクライアントを返す。ない場合は `nullptr` を返す。 |
| `PeerRemoto * asignarNuevoPeer(const DireccionUdp & dir)` | そのアドレスを持つ既存のピアを返すか、最後に使用した位置から次の空き位置を乱数トークン付きで割り当てる。サーバーが満員の場合は `nullptr` を返す。 |
| `void confirmarAck(PeerRemoto & peer,std::uint16_t seqAck)` | ピアの保留中のものからそのシーケンスの信頼性パケットを取り除き、再送されていなかった場合は損失なしで配信されたものとして数える。 |
| `bool yaRecibidoConfiable(PeerRemoto & peer,std::uint16_t seq)` | ピアから受信した信頼性ありの 1024 件のウィンドウにシーケンスを記録し、より新しい場合はウィンドウを進める。すでに受信済みの場合や古すぎてウィンドウ外になる場合は `true` を返す。 |
| `std::uint64_t desafioPara(const DireccionUdp & dir,std::uint64_t franja) const` | 指定したアドレスと時間帯に対するチャレンジを、セッションのシークレットを使った SipHash として計算する。 |
| `MotivoRed validarSaludo(const CabeceraPaquete & cab,const std::uint8_t * payload,int tamMinimo) const` | ハンドシェイクのサイズ、プロトコルのバージョン、ゲーム id を検証する。受け入れ可能な場合は `Ninguno`、そうでなければ `VersionDistinta` または `JuegoDistinto` を返す。 |
| `void soltarPeerHost(PeerRemoto & peer,MotivoRed motivo)` | クライアントの枠を解放し（理由が `EnvioPerdido` の場合は切断を通知する）、未読のメッセージを破棄し、理由を伴う `JugadorDesconectado` イベントをキューに入れる。 |
| `const PeerRemoto * peerPorId(int peerId) const` | 状態に応じて、その id のアクティブなピア（サーバーではクライアント 1 から 16、接続済みのクライアントでは 0）を返す。ない場合は `nullptr` を返す。 |
| `void recibirPong(PeerRemoto & peer,std::uint16_t seq)` | ピアの非アクティブ時間をリセットし、pong が待機中の ping に対応する場合は平滑化した RTT と損失率を更新する。 |
| `static void anotarPerdida(PeerRemoto & peer,bool perdido)` | ピアの損失の移動平均を更新する。各パケットの重みは 10 % である。 |
| `void cerrarPorMotivo(MotivoRed motivo)` | 要求されていない理由でセッションを閉じる。クライアントであった場合は `ConexionFallida` または `ConexionPerdida` をキューに入れ、送信が失われた場合はサーバーに通知し、理由を保存してリセットする。 |
| `void reiniciar()` | ソケットを閉じ、`Desconectado` に戻り、ピア、メッセージキュー、受信したチャレンジ、自身のトークンをクリアする。 |

### `struct FunshiRed::SesionRed::EnvioConfiable`

送信済みでまだ確認されていない信頼性のあるパケット。シーケンス、再送用にエンコード済みのパケット、最後の送信からの時間、合計時間、すでに再送したかどうかを持つ。

### `struct FunshiRed::SesionRed::PeerRemoto`

リモートピアの状態。アドレス、切断トークン、非アクティブ時間と ping の時間、RTT と損失の計測、送信シーケンス、最後に受信した非信頼シーケンス、受信済みの信頼パケットのウィンドウ、保留中の信頼パケットのキューを持つ。

### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `SesionRed & sesionRedGlobal()` | スクリプト API が使用する `SesionRed` のグローバルインスタンスを返す。 |

## [`Red/SesionRed.cpp`](../../FunshiEngineGL/src/Red/SesionRed.cpp)

### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `std::uint64_t aleatorio64()` | `std::random_device` で一度だけシードした `mt19937_64` 生成器から、0 でない 64 ビットの乱数を返す。 |

## [`Red/SocketUdp.h`](../../FunshiEngineGL/src/Red/SocketUdp.h)

### `struct FunshiRed::DireccionUdp`

IPv4 アドレスと UDP ポート（IP はネットワークバイトオーダー、ポートはホストバイトオーダー）。テキストとの相互変換を持つ。

| 関数 | 説明 |
|---|---|
| `bool operator ==(const DireccionUdp & o) const` | IP とポートが一致する場合に `true` を返す。 |
| `bool operator !=(const DireccionUdp & o) const` | IP またはポートが異なる場合に `true` を返す。 |
| `bool valida() const` | IP とポートが 0 以外の場合は `true` を返す。 |
| `static bool desdeTexto(const std::string & host,std::uint16_t puertoHost,DireccionUdp & out)` | リテラル IP またはホスト名を、指定したポートのアドレスに変換する。名前の場合は `getaddrinfo` に問い合わせるため、ブロックすることがある。ホストが空の場合、ポートが 0 の場合、または名前を解決できない場合は `false` を返す。 |
| `static bool esIpLiteral(const std::string & host)` | テキストが数字で書かれた IPv4 である場合は `true` を返す。 |
| `std::string aTexto() const` | アドレスをテキスト `ip:puerto` として返す。 |

### `class FunshiRed::SocketUdp`

`SesionRed` が使用するクロスプラットフォーム（POSIX と Winsock2）のノンブロッキング IPv4 UDP ソケット。サーバーモードまたはクライアントモードで開き、データグラムを送受信し、記述子を閉じる。

| 関数 | 説明 |
|---|---|
| `SocketUdp() = default` | デフォルトコンストラクタ。ソケットは閉じている。 |
| `~SocketUdp()` | `cerrar` を呼び出してディスクリプタを解放し、Windows では Winsock も解放する。 |
| `SocketUdp(const SocketUdp &) = delete` | 削除されたコピーコンストラクタ。`SocketUdp` はコピーできない。 |
| `SocketUdp & operator =(const SocketUdp &) = delete` | 削除されたコピー代入演算子。`SocketUdp` はコピーできない。 |
| `bool abrirServidor(std::uint16_t puerto,std::uint32_t ipRed=0)` | ノンブロッキングソケットを作成し、指定されたポートとインターフェース（0 = すべて）にバインドする。Windows では排他使用とし、ポート到達不能の通知を無視する。実際のローカルポートを保存し、失敗した場合は `false` を返す。 |
| `bool abrirCliente()` | すべてのインターフェースで、システムが選んだポートでソケットを開く。失敗した場合は `false` を返す。 |
| `void cerrar()` | ディスクリプタが開いていれば閉じ、ローカルポートを 0 にし、Windows では Winsock を解放する。 |
| `bool abierto() const` | ソケットが有効な記述子を持つ場合に `true` を返す。 |
| `std::uint16_t puertoLocal() const` | バインドされたローカルポートを返す。閉じている場合は 0 を返す。 |
| `bool enviar(const DireccionUdp & destino,const void * datos,int tam) const` | データグラムを `destino` に送信する。すべてのバイトが送信された場合は `true` を返し、ソケットが閉じている場合、データや宛先が無効な場合、または送信に失敗した場合は `false` を返す。 |
| `int recibir(DireccionUdp & origen,void * buffer,int maxTam) const` | 利用可能なデータグラムを 1 つ読み込み、その送信元を書き込む。読み込んだバイト数を返し、パケットがなかった場合（または Windows でポート到達不能の通知があった場合）は 0 を、エラーの場合は -1 を返す。 |
| `bool crearNoBloqueante()` | 以前のソケットを閉じ、Windows では Winsock を初期化して、ノンブロッキングモードの UDP ソケットを作成する。失敗した場合は `false` を返す。 |

## [`Red/SocketUdp.cpp`](../../FunshiEngineGL/src/Red/SocketUdp.cpp)

### `struct FunshiRed::DireccionUdp::desdeTexto::LimpiarWsa`

関数を抜けるときに `WSACleanup` を呼び出す、`DireccionUdp::desdeTexto` 内の Windows のローカルガード。

| 関数 | 説明 |
|---|---|
| `~LimpiarWsa()` | `WSACleanup` を呼び出して Winsock の初期化を解放する。 |
