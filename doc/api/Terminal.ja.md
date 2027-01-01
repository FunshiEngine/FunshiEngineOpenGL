# API リファレンス — Terminal

[Español](Terminal.md) · [English](Terminal.en.md) · [Português](Terminal.pt.md) · [Русский](Terminal.ru.md) · [Deutsch](Terminal.de.md) · **日本語**

エディターの統合ターミナル。`TerminalSession` は疑似端末（Windows では ConPTY、POSIX では `openpty`）でシェルを実行し、独自のスレッドでその出力を読み取る。`TerminalEmulator` はその出力の xterm/VT シーケンスをセルのグリッド上で解釈し、`TerminalUnicode` は UTF-8 をデコードして各文字の幅を計算する。

`FunshiEngineGL/src/` の各ファイルについて、そのクラス・構造体・共用体・列挙型を示し、各型の下にすべてのメンバー関数の表を置きます。型に属さない関数(フリー関数、名前空間レベルの関数、ファイル内部の関数)は各ファイルの末尾に示します。

## [`Terminal/BufferSalidaTerminal.h`](../../FunshiEngineGL/src/Terminal/BufferSalidaTerminal.h)

### `class BufferSalidaTerminal`

まだ読まれていない端末の出力を、リングバッファで最後の `maximo` バイト（既定 1 MiB）に制限して保持する。バッファが満杯なら、新しいブロックは残りをずらさずに最も古いバイトを上書きする。最大を超えると、末尾から `maximo` バイトの位置のバイトが残る最初のバイトになる。その直前のバイトが UTF-8 の継続バイト（`0x80`-`0xBF`）なら、切る位置を最大 `kRetrocesoMaximo`（3）までそれらの上に戻し、それらも残す。

| 関数 | 説明 |
|---|---|
| `explicit BufferSalidaTerminal(std::size_t maximo=kMaximoPorDefecto)` | 指定した最大（最低 1）で空のバッファを作成する。満杯のリングの容量は `maximo` に `kRetrocesoMaximo` を足したもの。最初の `agregar` まではメモリを確保しない。 |
| `void agregar(const char * datos,std::size_t cantidad)` | 末尾に `cantidad` バイトを追加する。保持分が最大を超えたら切り詰めの規則に従って先頭を捨てる。リングが満杯なら新しいバイトだけをコピーする。 |
| `std::string extraer()` | 保持している内容を順に返し、バッファを空にする。リングが 64 KiB を超えて大きくなっていれば解放する。 |
| `std::size_t tamano() const` | 保持しているバイト数を返す。 |
| `bool vacio() const` | 保持しているバイトがないかどうかを示す。 |
| `std::size_t maximo() const` | 切り詰めるときに残すバイト数を返す。 |
| `std::uint64_t bytesMovidos() const` | 拡大時にバッファ内でコピーしたバイト数を返す。`agregar` で入るバイトと `extraer` で出るバイトは数えない。 |
| `void asegurarCapacidad(std::size_t necesaria)` | `necesaria` バイトが入るようにリングを拡大し（4 KiB から容量まで倍増）、保持分を新しいリングの先頭に置く。 |
| `char byteEn(std::uint64_t posicion) const` | ストリームの絶対位置 `posicion` のバイトを返す。 |
| `void copiarDesde(std::uint64_t posicion,const char * datos,std::size_t cantidad)` | 絶対位置 `posicion` から `cantidad` バイトを 1 つか 2 つの区間でリングにコピーする。 |

## [`Terminal/BufferSalidaTerminal.cpp`](../../FunshiEngineGL/src/Terminal/BufferSalidaTerminal.cpp)

### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `bool esContinuacionUtf8(char c)` | バイトが UTF-8 の継続バイト（`0x80`-`0xBF`）かどうかを示す。 |

## [`Terminal/TerminalEmulator.h`](../../FunshiEngineGL/src/Terminal/TerminalEmulator.h)

### `class TerminalEmulator`

xterm/VT シーケンス互換のターミナルエミュレータ。シェルの出力バイトを解釈し、属性付きのセルのグリッド、カーソル、スクロールマージン、代替画面、最大 2000 行の履歴、同期出力（DEC 2026）、カーソル・ペースト・マウスのモードを保持する。シェルに送り返すべき応答を蓄積する。

| 関数 | 説明 |
|---|---|
| `TerminalEmulator()` | コンストラクタ。初期サイズで空のセルが詰まったグリッドを作成する。 |
| `void redimensionar(unsigned columnas,unsigned filas)` | 保存されたメイン画面も含めて左上の角の内容を保持しながら、グリッドのサイズ（1–500 列、1–300 行に制限）を変更する。マージンをリセットし、同期フレームを破棄して、カーソルを制限する。サイズが変わらない場合は何もしない。 |
| `void procesar(const std::string & bytes)` | ステートマシンでバイトのブロックを処理する。テキストを書き込み、ESC シーケンス（カーソルの保存と復元、インデックス、リセット `ESC c`、文字セット）、CSI、OSC（BEL または ST で終端）を実行し、DCS、APC、PM、SOS の内容は無視する。 |
| `std::string tomarRespuestas()` | シェルに送信待ちの応答（カーソル報告、デバイス属性、問い合わせられた色）を返して空にする。 |
| `const std::vector<Celda> & celdas() const` | 常に最新の状態にある現在の内部グリッドを返す。 |
| `const std::vector<Celda> & celdasVisibles() const` | 描画に適したグリッドを返す。同期出力（DEC 2026）が有効な間は凍結された最後の完全なフレームを、それ以外の場合は現在のグリッドを返す。 |
| `const std::deque<std::vector<Celda>> & historial() const` | メイン画面の外にスクロールアウトした行の履歴を返す。 |
| `void limpiarHistorial()` | 行の履歴を消去する。 |
| `unsigned columnas() const` | グリッドの列数を返す。 |
| `unsigned filas() const` | グリッドの行数を返す。 |
| `unsigned cursorX() const` | カーソルの列を返す。 |
| `unsigned cursorY() const` | カーソルの行を返す。 |
| `bool cursorVisible() const` | アプリケーションがカーソルを表示状態にした場合（DEC 25 モード）は `true` を返す。 |
| `FormaCursor formaCursor() const` | アプリケーションが要求したカーソルの形状を返す。 |
| `bool enPantallaAlternativa() const` | 代替画面（モード 47、1047 または 1049）が有効な場合は `true` を返す。 |
| `bool cursorAplicacion() const` | 矢印キーが送信するシーケンスを変更するアプリケーションカーソルモード（DECCKM）が有効な場合は `true` を返す。 |
| `bool pegadoCorchetes() const` | ブラケットペーストモード（モード 2004）が有効な場合に `true` を返す。 |
| `int modoRaton() const` | 有効なマウス追跡モード（1000、1002、または 1003）を返す。無効な場合は 0 を返す。 |
| `bool ratonSgr() const` | マウスを SGR エンコーディング（モード 1006）で報告すべき場合に `true` を返す。 |
| `bool salidaSincronizada() const` | 同期出力（DEC 2026）が有効な場合は `true` を返す。 |
| `static void resolverColor256(int indice,std::uint8_t & r,std::uint8_t & g,std::uint8_t & b)` | 256 色パレットのインデックスを RGB に変換する。基本 16 色、6 × 6 × 6 のキューブ、24 段階のグレーランプを扱う。 |
| `Celda celdaConFondoActual() const` | 現在の背景色を保持した空のセルを返す。消去やスクロールの際に使用される。 |
| `void reiniciarAtributos()` | 描画属性をデフォルト値に戻す。 |
| `void guardarCursor()` | カーソル位置と現在の属性を保存する。 |
| `void restaurarCursor()` | 保存されたカーソル位置（グリッド内に制限）と属性を復元する。何も保存されていない場合は何もしない。 |
| `void poner(unsigned char byte)` | テキストの 1 バイトを処理する。複数バイトの UTF-8 シーケンスを完成させ、キャリッジリターン、改行、バックスペース、8 列ごとのタブを解釈し、その他の制御文字を破棄して、印字可能な文字を書き込む。DEC グラフィック文字セットが有効な場合はそれを変換する。 |
| `void escribirGrafico(const std::string & utf8)` | 現在の属性で、カーソル位置に UTF-8 のグリフを書き込む。幅ゼロの記号は前のセルに付加し、全角のグリフは 2 つのセルを占める。自動折り返しを調整し、カーソルを進める。 |
| `void limpiarMitadAncha(unsigned x,unsigned y)` | セル (`x`, `y`) が全角グリフの一部である場合、グリッドにグリフの半分だけが残らないよう両方の半分を消去する。 |
| `void ajustarCursorEscritura(int anchoNecesario)` | `anchoNecesario` 列のグリフを書き込むためにカーソルを準備する。収まらない場合は次の行に移り（下マージンにある場合はスクロールする）、自動折り返しがない場合は右端に留める。 |
| `void ejecutarCsi(char final)` | CSI シーケンスをその終端文字に応じて実行する。カーソル移動、画面と行の消去、文字と行の挿入・削除、スクロール、SGR 属性、状態とデバイスのレポート、カーソル形状、ウィンドウサイズ、マージン、プライベートモード（カーソル、折り返し、可視性、貼り付け、マウス、同期出力、代替画面）、カーソルの保存・復元である。 |
| `void ejecutarSgr(const std::string & cuerpo)` | `;` と `:` で区切られた SGR シーケンスのパラメータを解釈する。リセット、テキストスタイルとその解除、通常と高輝度の 16 色、256 色、`;` と `:` の両方の形式による RGB カラー、デフォルト色である。 |
| `void ejecutarOsc()` | 前景色と背景色の OSC 10 と 11 の問い合わせに、端末のデフォルト色で応答する。その他の OSC シーケンスは無視する。 |
| `void limpiarLinea(unsigned modo)` | 現在の背景色でカーソル行の一部を消去する。カーソルから末尾まで（モード 0）、先頭からカーソルまで（1）、または行全体（2）である。 |
| `void limpiarPantalla(unsigned modo)` | 現在の背景色で画面の一部を消去する。カーソルから末尾まで（モード 0）、先頭からカーソルまで（1）、画面全体（2）、または画面と履歴（3）である。 |
| `void borrarCaracteres(unsigned n)` | 残りを移動させずにカーソルから `n` セルを消去し、影響を受ける全角グリフをクリアする。 |
| `void insertarCaracteres(unsigned n)` | カーソル位置に `n` 個の空セルを挿入し、行の残りを右へずらす。端からはみ出した部分は失われる。 |
| `void eliminarCaracteres(unsigned n)` | カーソル位置で `n` 個のセルを削除して行の残りを左にずらし、末尾を空のセルで埋める。 |
| `void insertarLineas(unsigned n)` | スクロール領域内のカーソル行に `n` 行の空行を挿入し、後続の行を下へ押し出す。カーソルがマージンの外にある場合は何もしない。 |
| `void eliminarLineas(unsigned n)` | スクロール領域内のカーソル行で `n` 行を削除し、後続の行を上げて下を空行で埋める。カーソルがマージンの外にある場合は何もしない。 |
| `void desplazarArriba(unsigned lineas)` | スクロール領域を `lineas` 回上方向にスクロールし、下を空行で埋める。領域がメイン画面全体である場合は、はみ出した行を履歴に保存する（最大 2000 行）。 |
| `void desplazarAbajo(unsigned lineas)` | スクロール領域を `lineas` 回下方向にスクロールし、上を空行で埋める。 |
| `void indiceReverso()` | リバースインデックス（`ESC M`）を実行する。カーソルを 1 行上に移動するか、上マージンにある場合は領域を下方向にスクロールする。 |
| `unsigned indice(unsigned x,unsigned y) const` | グリッド内のセル (`x`, `y`) の線形インデックスを返す。座標は現在のサイズに制限される。 |
| `unsigned parametro(std::size_t indice,unsigned defecto) const` | 現在の CSI シーケンスの数値パラメーター `idx` を返す。存在しない場合や値が 0 の場合は `defecto` を返す。 |
| `std::vector<unsigned> parametros() const` | 現在の CSI シーケンスの `;` で区切られた数値パラメーターを返す。プライベートプレフィックス（`?`、`>`、`<`、`=`）と末尾の中間バイトは無視する。 |

### `enum TerminalEmulator::FormaCursor`

アプリケーションが DECSCUSR で要求するカーソルの形状：`Bloque`、`Subrayado` または `Barra`。

### `struct TerminalEmulator::Celda`

ターミナルのグリッドのセル。グリフの UTF-8 テキスト、前景色と背景色（256 色のインデックスまたは RGB）、太字・淡色・斜体・下線・反転・取り消し線の属性、全角グリフの後半部分かどうかを持つ。

### `enum TerminalEmulator::Estado`

バイトを解釈するマシンの状態。テキスト、エスケープ、中間バイト付きエスケープ、CSI、OSC、DCS、APC に加え、終端子 ST を検出するための OSC・DCS・APC 内のエスケープ状態を持つ。

### `struct TerminalEmulator::Atributos`

書き込まれる各文字に適用される現在の描画属性。前景色と背景色（インデックスまたは RGB）とテキストスタイルを持つ。

### `struct TerminalEmulator::CursorGuardado`

DECSC または `CSI s` で保存されたカーソルの位置と属性。有効性のフラグを持つ。

## [`Terminal/TerminalEmulator.cpp`](../../FunshiEngineGL/src/Terminal/TerminalEmulator.cpp)

### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `TerminalEmulator::Celda celdaVacia()` | デフォルトの属性（空白、前景色 7、背景未定義）を持つ空のセルを返す。 |
| `std::string mapearGraficoDec(char c)` | DEC Special Graphics 文字セットの文字を UTF-8 グリフ（ボックスの角と線、`▒`、`◆`、`·`）に変換する。その他の文字はそのまま返す。 |
| `std::vector<unsigned> dividirSubparametros(const std::string & token)` | SGR パラメータを `:` で数値のサブパラメータに分割する。空のものは 0 とみなす。 |

## [`Terminal/TerminalSession.h`](../../FunshiEngineGL/src/Terminal/TerminalSession.h)

### `class TerminalSession`

擬似端末上のシェルセッション。`TERM=xterm-256color` と `COLORTERM=truecolor` を設定して指定ディレクトリでシェルを起動し（Windows では Job Object を伴う ConPTY、POSIX では `openpty` と `fork`）、専用スレッドでその出力を mutex で保護されたバッファに読み込み、入力の書き込み、リサイズ、停止ができる。プラットフォームの詳細は `Impl` にある。

| 関数 | 説明 |
|---|---|
| `TerminalSession()` | コンストラクタ。実行中のプロセスなしでセッションの内部状態を作成する。 |
| `~TerminalSession()` | デストラクター。シェルを停止し、読み取りスレッドを待機し、疑似端末のリソースを解放する。 |
| `TerminalSession(const TerminalSession &) = delete` | 削除されたコピーコンストラクタ。`TerminalSession` はコピーできない。 |
| `TerminalSession & operator =(const TerminalSession &) = delete` | 削除されたコピー代入演算子。`TerminalSession` は代入できない。 |
| `bool iniciar(const std::string & shell,const std::string & directorio,unsigned columnas,unsigned filas,std::string & error)` | 既存のセッションを停止し、ターミナル環境を設定した `columnas` × `filas` の疑似端末内で `directorio` を作業ディレクトリーとして `shell` を起動し、読み取りスレッドを開始する。シェルまたはディレクトリーが指定されていない場合、ディレクトリーが存在しない場合、あるいは疑似端末またはプロセスの作成に失敗した場合は `false` を返し、理由を `error` に格納する。 |
| `bool escribir(const std::string & texto)` | 制御用の mutex を取得して、テキスト全体を疑似端末の入力に書き込む。POSIX では `EAGAIN` に対して短い待機を挟んで最大 3 回再試行し、`SIGPIPE` を無視する。セッションがアクティブでない場合や書き込みに失敗した場合は `false` を返す。 |
| `void redimensionar(unsigned columnas,unsigned filas)` | 制御用の mutex の下で、Windows では `ResizePseudoConsole`、POSIX では `TIOCSWINSZ` を使って疑似端末のサイズ（最小 1 × 1）を変更する。 |
| `std::string leerSalida()` | 出力用の mutex を取得し、読み取りスレッドが蓄積した出力（最大で最後の 1 MiB）を返して空にする。 |
| `bool estaActiva() const` | シェルが実行中で、その出力の読み取りが続いている間は `true` を返す。 |
| `void detener()` | セッションを停止する。Windows では疑似コンソールを閉じ、読み取りスレッドを待ち、プロセスが 2 秒以内に終了しなければ Job Object を終了する。POSIX ではシェルのグループに `SIGHUP` を送信し、時間制限付きで読み取りスレッドを待ち、終了していなければ `SIGKILL` を送信し、疑似端末を閉じて子プロセスを回収する。数秒間ブロックすることがある。 |

## [`Terminal/TerminalSessionDetalle.h`](../../FunshiEngineGL/src/Terminal/TerminalSessionDetalle.h)

### `struct TerminalSession::Impl`

`TerminalSession` の内部状態。出力バッファと mutex、アクティブフラグ、リーダースレッド、プラットフォームのハンドル（Windows では擬似コンソール、パイプ、プロセス、Job Object。POSIX ではマスターの記述子、PID、停止と読み取り終了のシグナル、条件変数）を持つ。

| 関数 | 説明 |
|---|---|
| `void leer(HANDLE pipeLectura)` | Windows の読み取りスレッドのループ。ConPTY の出力パイプから 4 KiB のブロックを読み込み、閉じられるまでバッファーに追加する。終了時にセッションを非アクティブとしてマークする。 |
| `void leer(int fdTerminal,pid_t pidHijo)` | POSIX の読み取りスレッドのループ。50 ms ごとに `poll` でデータを待ち、読み込んだものをバッファーに追加する。停止が要求された後も最大 350 ms 読み続け、残りを排出する。ファイル終端に達するとブロックせずに子プロセスの回収を試み、読み取りの終了を通知する。 |
| `void drenarResto(int fdTerminal,char * bloque,std::size_t tam)` | 疑似端末で読み取り可能な残りのデータを、64 KiB と 20 ms の制限付きで読み込み、出力バッファに追加する。 |

### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `void agregarSalida(std::mutex & mutex,BufferSalidaTerminal & destino,const char * datos,std::size_t cantidad)` | mutex の下で出力用の `BufferSalidaTerminal` にバイトを追加する。バッファは最後の 1 MiB を保持する。 |
| `std::wstring convertirAncho(const std::string & texto)` | `MultiByteToWideChar` で UTF-8 テキストを `std::wstring` に変換する。入力が空の場合や有効な UTF-8 でない場合は空文字列を返す。Windows でのみ存在する。 |
| `inline void ignorarSigpipeUnaVez()` | 閉じた疑似端末への書き込みでプログラムが終了しないよう、プロセス内で一度だけ `SIGPIPE` を無視するように設定する。 |

## [`Terminal/TerminalUnicode.h`](../../FunshiEngineGL/src/Terminal/TerminalUnicode.h)

### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `inline char32_t decodificarUtf8(const std::string & s)` | 文字列の最初の UTF-8 文字をデコードし、そのコードを返す。空の場合は 0 を、シーケンスが無効または不完全な場合は `U+FFFD` を返す。 |
| `inline int anchoColumnas(char32_t cp)` | Unicode コードの列幅を返す。制御文字、結合記号、ゼロ幅文字は 0、東アジアの広い文字や全角の範囲と主要な絵文字は 2、それ以外は 1 である。 |
