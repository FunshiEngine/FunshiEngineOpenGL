# API リファレンス — Hilos

[Español](Hilos.md) · [English](Hilos.en.md) · [Português](Hilos.pt.md) · [Русский](Hilos.ru.md) · [Deutsch](Hilos.de.md) · **日本語**

エンジンの並行処理基盤。メインスレッド（OpenGL、ImGui、その他スレッドセーフでない API のためのスレッドアフィニティ）を登録して照会し、スレッドプール `MotorHilos` とマネージャー `TareasScript` を提供する。後者はスクリプトのビヘイビアに代わって、バックグラウンド処理、メインスレッドへの呼び出し、待機を実行する。

`FunshiEngineGL/src/` の各ファイルについて、そのクラス・構造体・共用体・列挙型を示し、各型の下にすべてのメンバー関数の表を置きます。型に属さない関数(フリー関数、名前空間レベルの関数、ファイル内部の関数)は各ファイルの末尾に示します。

## [`Hilos/HiloActual.h`](../../FunshiEngineGL/src/Hilos/HiloActual.h)

### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `void fijarHiloPrincipal()` | 呼び出し元のスレッドをエンジンのメインスレッドとして登録し、設定済みであることをマークする。 |
| `bool esHiloPrincipal()` | 呼び出し元のスレッドが登録されたメインスレッドである場合は `true` を返す。そうでない場合や、まだ `fijarHiloPrincipal` が呼ばれていない場合は `false` を返す。 |
| `bool hiloPrincipalFijado()` | `fijarHiloPrincipal` でメインスレッドがすでに登録されている場合に `true` を返す。 |

## [`Hilos/MotorHilos.h`](../../FunshiEngineGL/src/Hilos/MotorHilos.h)

### `class MotorHilos`

エンジンのスレッドプール。構築時に作成される少数のスレッドが実行する `std::function<void()>` タスクのキュー。各タスクは 1 回実行され、例外はプールを止めずに診断チャンネルに記録され、終了時にはキューを空にしてスレッドを待機する。使用箇所に注入され、プロセス共有のプールも提供する。

| 関数 | 説明 |
|---|---|
| `explicit MotorHilos(std::size_t numHilos=0,RegistroDiagnosticos * registro=nullptr)` | タスクを待つ `numHilos` 個のワーカースレッド（0 = ハードウェアから推定した数）を作成する。`registro` は失敗を記録する診断レジストリである（`nullptr` = グローバルなもの）。 |
| `~MotorHilos()` | `cerrar` を呼び出す。タスクの受け付けを停止し、キューを空にし、スレッドを待機する。 |
| `MotorHilos(const MotorHilos &) = delete` | 削除されたコピーコンストラクタ。`MotorHilos` はコピーできない。 |
| `MotorHilos & operator =(const MotorHilos &) = delete` | 削除されたコピー代入演算子。`MotorHilos` はコピーできない。 |
| `bool encolar(Tarea tarea)` | mutex のもとでタスクをキューに追加し、スレッドを 1 つ起こす。タスクが空の場合やプールがすでに終了処理中の場合は `false` を返す。 |
| `void esperar()` | キューが空になり、実行中のタスクがなくなるまでブロックする。 |
| `void cerrar()` | プールを終了処理中としてマークし、すべてのスレッドを起こしてキューを消化させ、各スレッドを `join` で待機する。プール自身のスレッドから呼ばれた場合、そのスレッドはデタッチされる。冪等である。 |
| `std::size_t numHilos() const` | 生存しているワーカースレッドの数を返す。 |
| `std::size_t pendientes() const` | キューにあるタスクと実行中のタスクの合計を返す。 |
| `std::size_t tareasEjecutadas() const` | 例外の有無にかかわらず実行を終えたタスクの数を返す。 |
| `std::size_t tareasFallidas() const` | 例外を投げたタスクの数を返す。 |
| `bool cerrado() const` | プールがすでに終了処理を開始している場合は `true` を返す。 |
| `static MotorHilos & compartido()` | プロセス共有のプールを返す。存在しない場合やすでに閉じられている場合は、デフォルトのスレッド数で作成する。静的な mutex を取得する。 |
| `static void apagarCompartido()` | mutex の下で共有プールを取り外して閉じ、保留中のタスクの完了を待つ。 |
| `void bucleHilo()` | 各ワーカースレッドのループ。タスクを待ち、キューから取り出して実行し、カウンタを更新し、待っている側に通知する。プールが閉じられキューが空になると終了する。 |
| `void ejecutarTarea(const Tarea & tarea)` | あらゆる例外を捕捉しながらタスクを実行する。例外が送出された場合は失敗カウンターを増やし、コード `hilos-tarea` で記録する。 |
| `void registrarFallo(const std::string & codigo,const std::string & mensaje)` | カテゴリ `Hilos` の障害を、注入された診断レジストリに記録する。注入されていない場合はグローバルのものに記録する。 |

## [`Hilos/MotorHilos.cpp`](../../FunshiEngineGL/src/Hilos/MotorHilos.cpp)

### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `std::size_t numeroDeHilosPorDefecto()` | デフォルトのプールのスレッド数を返す。ハードウェアのコア数から 1 を引いた値で、最小 1、最大 4 である。 |
| `std::mutex & mutexPoolCompartido()` | 共有プールの作成と終了を保護する静的 mutex を返す。 |
| `std::unique_ptr<MotorHilos> & instanciaPoolCompartido()` | プロセスの共有プールを保持する静的な `std::unique_ptr` への参照を返す。 |

## [`Hilos/TareasScript.h`](../../FunshiEngineGL/src/Hilos/TareasScript.h)

### `class TareasScript`

専用の `MotorHilos` 上で動作するスクリプトのタスクマネージャ。メインスレッドでの任意のコールバックを伴うバックグラウンド処理、メインスレッドでの関数、ゲーム内の秒数による待機を実行する。各タスクには所有者（要求したビヘイビア）があり、`detenerDe` は開始していないものをキャンセルし、実行中のものを待ち、その関数を解放する。

| 関数 | 説明 |
|---|---|
| `explicit TareasScript(std::size_t numHilos=0,RegistroDiagnosticos * registro=nullptr)` | `numHilos` 個（0 の場合は 2）のスレッドで内部プールを作成し、失敗を記録する診断レジストリを保存する。 |
| `~TareasScript()` | マネージャーを終了中としてマークし、進行中の作業を待ってすべてのタスクを停止し、プールを閉じる。 |
| `TareasScript(const TareasScript &) = delete` | 削除されたコピーコンストラクタ。`TareasScript` はコピーできない。 |
| `TareasScript & operator =(const TareasScript &) = delete` | 削除されたコピー代入演算子。`TareasScript` はコピーできない。 |
| `int enSegundoPlano(Dueno dueno,Funcion trabajo,Funcion alTerminar={},Funcion liberar={})` | `trabajo` をプールにキューイングし、その後 `alTerminar` を `procesar` 内でメインスレッドで実行するタスクを登録する。id（> 0）を返す。`trabajo` が空の場合やマネージャーが終了処理中の場合は 0 を返し、その場合は `liberar` を呼び出す。任意のスレッドから呼び出せる。 |
| `int enHiloPrincipal(Dueno dueno,Funcion funcion,Funcion liberar={})` | 次の `procesar` でメインスレッド上で実行される関数を登録する。id を返し、関数が空の場合やマネージャーが終了処理中の場合は（`liberar` を呼び出して）0 を返す。 |
| `int despues(Dueno dueno,float segundos,Funcion funcion,Funcion liberar={})` | `procesar` がゲーム時間を `segundos` 秒消化した時点（0 = 次のフレーム）にメインスレッドで実行される関数を登録する。id を返し、関数が空の場合やマネージャーが終了処理中の場合は 0 を返す。 |
| `bool cancelar(int id)` | `alTerminar` を呼び出さないよう、タスクをキャンセル済みとしてマークする。すでに実行中の処理は終了まで続く。タスクが存在し、キャンセルされていなかった場合は `true` を返す。 |
| `static bool canceladaActual()` | バックグラウンド処理の中では、そのタスクがキャンセルされた場合に `true` を返す。処理の外では `false` を返す。 |
| `static Dueno duenoActual()` | このスレッドで実行中のコードの所有者（進行中のタスクのもの、または `DuenoEnCurso` で設定されたもの）を返す。不明な場合は `nullptr` を返す。 |
| `void procesar(float segundos)` | メインスレッドで、タスクのコピーを登録順に走査する。キャンセルされていない完了済みジョブの `alTerminar`、メインスレッド用に要求された関数、残り時間がゼロになった待機を実行し、完了またはキャンセルされたタスクを取り除く。走査中に要求されたものは次のフレームに回される。 |
| `void detenerDe(Dueno dueno)` | 所有者のすべてのタスクをキャンセルし、進行中のバックグラウンド処理が終わるまでブロックして、それらの `liberar` を呼び出して取り除く。メインスレッドから呼び出す必要がある。 |
| `void detenerTodo()` | すべての所有者のタスクをキャンセルし、待機して、取り除く。 |
| `std::size_t activas(Dueno dueno=nullptr) const` | 所有者が持つ未回収のタスク数を返す。`dueno` が `nullptr` の場合は合計を返す。 |
| `void fijarAvisoEspera(float segundos)` | 所有者の停止時に、バックグラウンド処理がまだ実行中であるという警告を記録し始める待機秒数を設定する。 |
| `int alta(Ptr entrada)` | mutex の下で、エントリに次の空いている正の id を割り当て、タスクのマップと順序付きリストに追加する。id を返し、マネージャが終了処理中の場合は 0 を返す。 |
| `void correrTrabajo(const Ptr & entrada)` | エントリの処理がまだ開始されておらずキャンセルもされていなければ、キャンセルフラグとスレッドの所有者を設定したうえで、プールのスレッドで実行する。終了すると `Lista` としてマークし、待機している側に通知する。 |
| `void ejecutarSeguro(const Funcion & funcion,const char * que)` | あらゆる例外を捕捉しながら関数を実行し、例外を `tarea-script` の失敗として診断ログに、ログがない場合は `std::cerr` に報告する。 |
| `void retirar(const std::vector<Ptr> & entradas)` | エントリを撤去済みかつキャンセル済みとしてマークし、マップとリストから削除したあと、mutex の外でその `liberar` を呼び出して関数を破棄する。 |
| `void detenerSi(const std::function<bool (const Entrada &)> & condicion)` | 条件を満たすタスクをキャンセルし、プールで実行中のものが終わるのを待って（しきい値を超えた場合は警告を記録する）、それらを取り除く。実行中のメインスレッドの関数は `procesar` に任せる。 |

### `class TareasScript::DuenoEnCurso`

存続中はスレッドの現在の所有者（`duenoActual`）を設定し、破棄時に以前の所有者を復元する RAII ガード。エンジンはビヘイビアのメソッドを呼び出す際にこれを使用する。

| 関数 | 説明 |
|---|---|
| `explicit DuenoEnCurso(Dueno dueno)` | スレッドの現在の所有者を保存し、`dueno` を新しい現在の所有者として設定する。 |
| `~DuenoEnCurso()` | ガードの構築前に進行中だった所有者を復元する。 |
| `DuenoEnCurso(const DuenoEnCurso &) = delete` | 削除されたコピーコンストラクタ。`DuenoEnCurso` はコピーできない。 |
| `DuenoEnCurso & operator =(const DuenoEnCurso &) = delete` | 削除されたコピー代入演算子。`DuenoEnCurso` はコピーできない。 |

### `enum TareasScript::Tipo`

タスクの種類：`SegundoPlano`（後続のコールバックを伴うプール上の処理）、`HiloPrincipal`（次のフレームのための関数）または `Despues`（ゲーム内の秒数による待機後の関数）。

### `enum TareasScript::Estado`

タスクの状態：未開始（初期値）、`Corriendo` または `Lista`（完了）。

### `struct TareasScript::Entrada`

タスクの内部レコード。id、所有者、種類、状態、キャンセルのアトミックフラグ、すでに取り除かれたかどうか、残りの待機時間、関数 `trabajo`、`alTerminar`、`liberar` を持つ。
