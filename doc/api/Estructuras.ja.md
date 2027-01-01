# API リファレンス — Estructuras

[Español](Estructuras.md) · [English](Estructuras.en.md) · [Português](Estructuras.pt.md) · [Русский](Estructuras.ru.md) · [Deutsch](Estructuras.de.md) · **日本語**

テンプレートに基づく汎用データ構造。番兵付きの双方向連結リストと優先度付きリスト、連結による一般木と二分木、ベクター上のヒープ、マージソートを含む。いずれも抽象化 `Position<E>` の上で動作し、格納する要素ではなくそのノードのみを所有する。

`FunshiEngineGL/src/` の各ファイルについて、そのクラス・構造体・共用体・列挙型を示し、各型の下にすべてのメンバー関数の表を置きます。型に属さない関数(フリー関数、名前空間レベルの関数、ファイル内部の関数)は各ファイルの末尾に示します。

## [`Estructuras/Comparable.h`](../../FunshiEngineGL/src/Estructuras/Comparable.h)

### `class Comparable`

汎用比較インターフェース。オブジェクトを型 `E` の別の要素と比較するための `compareTo` を宣言する。

| 関数 | 説明 |
|---|---|
| `virtual int compareTo(E * p1) = 0` | オブジェクトを `p1` が指す要素と比較し、相対的な順序を示す整数を返す純粋仮想メソッド。 |

## [`Estructuras/ListasEnlazadas/ListasConPrioridad/PriorityListaDE.h`](../../FunshiEngineGL/src/Estructuras/ListasEnlazadas/ListasConPrioridad/PriorityListaDE.h)

### `class PriorityListaDE`

基準要素からの距離が小さい順に要素を並べて保持する双方向連結リスト。`ListaDE<E>` と `Ordenadora<E>` を継承する。`E` は `distanciaA` メソッドを持つ型へのポインタでなければならない。

| 関数 | 説明 |
|---|---|
| `PriorityListaDE(E ref)` | 空のリストを作成し、距離計算の基準要素として `ref` を保存する。 |
| `virtual void insertarOrdenado(E e)` | `e` を順序どおりに挿入する。リストを走査し、手持ちの要素がその位置の要素より前に来るたびに `remplace` で両者を入れ替え、最後に残った要素（距離が最大のもの）を末尾に追加する。 |
| `bool ordenBy(E p1,E p2) const override` | `distanciaA` に基づき、`p1` が `p2` よりも基準要素に近い場合に `true` を返す。いずれかが null の場合は `false` を返す。 |

## [`Estructuras/ListasEnlazadas/ListasDoblementeEnlazada/ListaDE.h`](../../FunshiEngineGL/src/Estructuras/ListasEnlazadas/ListasDoblementeEnlazada/ListaDE.h)

### `class ListaDE`

開始と終了の番兵ノード（`DNodo<E>`）を持ち、`PositionList<E>` を実装する双方向連結リスト。ノードは所有するが要素は所有しない。位置を伴う操作は不正な使用に対して `InvalidPositionException`、`EmptyListException` または `InvalidOperationException` を送出する。

| 関数 | 説明 |
|---|---|
| `virtual DNodo<E> * checkPosition(Position<E> * p)` | 位置を検証して `DNodo<E>*` に変換する。リストが空の場合、位置が null の場合、またはその要素が null の場合は `InvalidPositionException` を送出する。 |
| `ListaDE()` | 開始と終了の番兵が互いにリンクされ、サイズが 0 の空のリストを作成する。 |
| `virtual ~ListaDE()` | 番兵を含むリストのすべてのノードを解放する。要素は解放しない。 |
| `bool isEmpty() override` | リストに要素がない場合に `true` を返す。 |
| `int tam() override` | リストの要素数を返す。 |
| `Position<E> * first() override` | 最初の要素の位置を返す。リストが空の場合は `EmptyListException` を送出する。 |
| `Position<E> * last() override` | 最後の要素の位置を返す。リストが空の場合は `EmptyListException` をスローする。 |
| `void addLast(E e) override` | `e` を持つノードを作成し、終了の番兵の前、末尾にリンクする。 |
| `void addFirst(E e) override` | `e` を持つノードを作成し、開始の番兵の後、先頭にリンクする。 |
| `void addAfter(Position<E> * pl,E e) override` | 位置 `pl` の直後に `e` を持つ新しいノードを挿入する。位置が無効な場合は `InvalidPositionException` を送出する。 |
| `void addBefore(Position<E> * pr,E e) override` | 指定された位置の直前に `e` を持つ新しいノードを挿入する。位置が無効な場合は `InvalidPositionException` を送出する。 |
| `E remplace(Position<E> * p,E e) override` | 位置 `p` の要素を `e` で置き換え、以前の要素を返す。 |
| `E remove(Position<E> * p) override` | 位置 `p` のノードのリンクを外して解放し、その要素を返す。呼び出し後、その位置は無効になる。 |
| `Position<E> * next(Position<E> * p) override` | `p` の次の位置を返す。`p` が最後の位置の場合は `InvalidOperationException` をスローする。 |
| `Position<E> * prev(Position<E> * p) override` | `p` の前の位置を返す。`p` が最初の位置の場合は `InvalidOperationException` をスローする。 |
| `bool isElement(E p) override` | リストを走査し、いずれかのノードが要素 `p` を厳密に含む（等価比較）場合に `true` を返す。リストが空の場合や `p` が null の場合は `false` を返す。 |
| `Position<E> * whatElementPosition(E p) override` | 要素が `p` と等しい最初のノードの位置を返す。存在しない場合、リストが空の場合、または `p` が null の場合は `nullptr` を返す。 |
| `void clear() override` | 要素を持つすべてのノードを削除して解放し、番兵同士をリンクした状態にしてサイズを 0 にする。要素自体は解放しない。 |
| `virtual void deleteByElement(E e)` | 要素が `e` と等しい最初のノードを削除する。見つからない場合、リストが空の場合、または `e` が null の場合は何もしない。 |
| `void swapPositions(Position<E> * p1,Position<E> * p2) override` | 隣接しているかどうかにかかわらず、隣接ノードを再リンクして `p1` と `p2` のノードの位置を入れ替える。両方の位置が同じ場合やリストの要素が 2 つ未満の場合は `InvalidOperationException` を投げる。 |

## [`Estructuras/ListasEnlazadas/PositionList.h`](../../FunshiEngineGL/src/Estructuras/ListasEnlazadas/PositionList.h)

### `class PositionList`

汎用の位置リストインターフェース。サイズと所属の照会、先頭と末尾へのアクセス、位置を基準とした挿入、走査、置換、交換、削除を提供する。`ListaDE<E>` がその実装である。

| 関数 | 説明 |
|---|---|
| `virtual bool isEmpty() = 0` | リストが空の場合に `true` を返す純粋仮想メソッド。 |
| `virtual int tam() = 0` | 要素数を返す純粋仮想メソッド。 |
| `virtual bool isElement(E p) = 0` | 要素 `p` がリストに属するかどうかを示す純粋仮想メソッド。 |
| `virtual Position<E> * whatElementPosition(E p) = 0` | 要素 `p` の位置を返す純粋仮想メソッド。存在しない場合は `nullptr` を返す。 |
| `virtual Position<E> * first() = 0` | 最初の要素の位置を返す純粋仮想メソッド。 |
| `virtual Position<E> * last() = 0` | 最後の要素の位置を返す純粋仮想メソッド。 |
| `virtual void addFirst(E e) = 0` | リストの先頭に `e` を挿入する純粋仮想メソッド。 |
| `virtual void addLast(E e) = 0` | リストの末尾に `e` を挿入する純粋仮想メソッド。 |
| `virtual void addAfter(Position<E> * pl,E e) = 0` | 位置 `pl` の後に `e` を挿入する純粋仮想メソッド。 |
| `virtual void addBefore(Position<E> * pr,E e) = 0` | 指定された位置の前に `e` を挿入する純粋仮想メソッド。 |
| `virtual Position<E> * next(Position<E> * p) = 0` | `p` の次の位置を返す純粋仮想メソッド。 |
| `virtual Position<E> * prev(Position<E> * p) = 0` | `p` の前の位置を返す純粋仮想メソッド。 |
| `virtual E remove(Position<E> * p) = 0` | 位置 `p` を削除してその要素を返す純粋仮想メソッド。 |
| `virtual E remplace(Position<E> * p,E e) = 0` | `p` の要素を `e` で置き換えて以前のものを返す純粋仮想メソッド。 |
| `virtual void swapPositions(Position<E> * p1,Position<E> * p2) = 0` | 位置 `p1` と `p2` の場所を入れ替える純粋仮想メソッド。 |
| `virtual void clear() = 0` | リストのすべての要素を削除する純粋仮想メソッド。 |
| `virtual void deleteByElement(E e) = 0` | リストから要素 `e` を削除する純粋仮想メソッド。 |

## [`Estructuras/MetodosDeOrdenamiento/ListMergeSort.h`](../../FunshiEngineGL/src/Estructuras/MetodosDeOrdenamiento/ListMergeSort.h)

### `class ListMergeSort`

`ListaDE<E>` をインプレースで整列する O(n log n) のマージソート。要素をコピーせずにリストの公開インターフェースで補助リスト間を移動する。`Cmp` はある要素が別の要素より前に来るかどうかを決める（デフォルトは `std::less<E>`）。

| 関数 | 説明 |
|---|---|
| `static void split(ListaDE<E> & lista,ListaDE<E> & izq,ListaDE<E> & der)` | 要素を順に振り分けて `lista` を空にする。前半は `izq` へ、残りは `der` へ移す。 |
| `static void merge(ListaDE<E> & destino,ListaDE<E> & izq,ListaDE<E> & der,const Cmp & cmp)` | 2 つのソート済みリストを `destino` にマージする。`cmp` が `izq` の先頭が `der` の先頭より前に来ると示す場合は前者を、そうでなければ `der` の先頭を取り、最後に残りを追加する。 |
| `static void ordenar(ListaDE<E> & lista,const Cmp & cmp)` | リストを再帰的にソートする。要素が 2 つ以上ある場合は 2 つに分割し、それぞれをソートして `lista` に再びマージする。 |
| `static void sort(ListaDE<E> & lista,Cmp cmp=Cmp{})` | 公開エントリポイント。比較関数 `cmp` に従って `lista` をその場でソートする。 |

## [`Estructuras/Nodos/BNodo.h`](../../FunshiEngineGL/src/Estructuras/Nodos/BNodo.h)

### `class BNodo`

`Position<E>` を実装する連結二分木のノード。要素と、左の子・右の子・親へのポインタを保持する。自身のサブツリーを所有する。`ArbolBinarioEnlazado` が使用する。

| 関数 | 説明 |
|---|---|
| `BNodo(E elem)` | 子も親も持たない、要素 `elem` のノードを作成する。 |
| `BNodo(E elem,BNodo<E> * padre)` | 子を持たず、`padre` を親ノードとする、要素 `elem` のノードを作成する。 |
| `E getElement() override` | ノードに格納された要素を返す。 |
| `void setElement(E e)` | 格納されている要素を `e` で置き換える。 |
| `BNodo<E> * getLeft()` | 左の子を返す。ない場合は `nullptr` を返す。 |
| `BNodo<E> * getRight()` | 右の子を返す。存在しない場合は `nullptr` を返す。 |
| `BNodo<E> * getDad()` | 親ノードを返す。ルートの場合は `nullptr` を返す。 |
| `void setLeft(BNodo<E> * l)` | `l` を左の子として割り当てる。 |
| `void setRight(BNodo<E> * r)` | `r` を右の子として割り当てる。 |
| `void setDad(BNodo<E> * d)` | `d` を親ノードとして割り当てる。 |
| `~BNodo()` | 左右の子を再帰的に解放し、それとともにサブツリー全体を解放する。要素は解放しない。 |

## [`Estructuras/Nodos/DNodo.h`](../../FunshiEngineGL/src/Estructuras/Nodos/DNodo.h)

### `class DNodo`

`Position<E>` を実装する双方向連結リストのノード。要素と、前のノード（`left`）と次のノード（`right`）へのポインタを保持する。`ListaDE` が要素と番兵に使用する。

| 関数 | 説明 |
|---|---|
| `DNodo(E elem)` | 要素 `elem` を持ち、前後のリンクが `nullptr` のノードを作成する。 |
| `E getElement() override` | ノードに格納された要素を返す。 |
| `void setElement(E element)` | 格納されている要素を置き換える。 |
| `DNodo<E> * getLeft()` | 前のノードを返す。 |
| `DNodo<E> * getRight()` | 次のノードを返す。 |
| `void setLeft(DNodo<E> * l)` | `l` を前のノードとして割り当てる。 |
| `void setRight(DNodo<E> * r)` | `r` を次のノードとして割り当てる。 |
| `~DNodo()` | 空のデストラクター。隣接ノードも要素も解放しない。 |

## [`Estructuras/Nodos/TNodo.h`](../../FunshiEngineGL/src/Estructuras/Nodos/TNodo.h)

### `class TNodo`

`Position<E>` を実装する連結一般木のノード。要素、親ノード、子へのポインタを持つ専用の `ListaDE` を保持する。自身のサブツリーを所有する。`ArbolEnlazado` が使用する。

| 関数 | 説明 |
|---|---|
| `TNodo(E element,TNodo<E> * rootDad)` | `element` を持ち、`rootDad` を親とし、子のリストが空のノードを作成する。 |
| `TNodo(E element)` | `element` を持ち、親がなく、子のリストが空のルートノードを作成する。 |
| `~TNodo()` | 各子を再帰的に取り出して解放し、その後子のリストを解放する。要素は解放しない。 |
| `void setRootDad(TNodo<E> * rootDad)` | 親ノードを割り当てる。 |
| `void setElement(E element)` | 格納されている要素を置き換える。 |
| `ListaDE<TNodo<E> * > * getChilds()` | ツリー側から変更される、ノードの子のリストを返す。 |
| `TNodo<E> * getRootDad()` | 親ノードを返す。ルートの場合は `nullptr` を返す。 |
| `E getElement() override` | ノードに格納された要素を返す。 |

## [`Estructuras/Ordenadora.h`](../../FunshiEngineGL/src/Estructuras/Ordenadora.h)

### `class Ordenadora`

順序基準のインターフェース。ある要素が別の要素より前に来るかどうかを決める `ordenBy` を宣言する。`PriorityListaDE` が実装する。

| 関数 | 説明 |
|---|---|
| `virtual bool ordenBy(E p1,E p2) const = 0` | `p1` が `p2` より前に来るべき場合に `true` を返す純粋仮想メソッド。 |

## [`Estructuras/Position/Position.h`](../../FunshiEngineGL/src/Estructuras/Position/Position.h)

### `class Position`

連結構造における最小限の位置インターフェース。格納された要素を読み取れる。ノード `DNodo`、`BNodo`、`TNodo` が実装する。

| 関数 | 説明 |
|---|---|
| `virtual E getElement() = 0` | その位置に格納された要素を返す純粋仮想メソッド。 |

## [`Estructuras/Trees/ArbolesEnlazados/ArbolBinarioEnlazado.h`](../../FunshiEngineGL/src/Estructuras/Trees/ArbolesEnlazados/ArbolBinarioEnlazado.h)

### `class ArbolBinarioEnlazado`

`Tree<E>` インターフェースを実装し、二分木の操作（`addLeft`、`addRight`、`leftOf`、`rightOf`、`hasLeft`、`hasRight`）と前順走査を追加する、`BNodo<E>` ノード上の連結二分木。ノードは所有するが要素は所有しない。

| 関数 | 説明 |
|---|---|
| `BNodo<E> * checkPosition(Position<E> * p)` | 位置を `BNodo<E>*` に変換する。ツリーが空の場合、または位置が null の場合は `InvalidPositionException` を送出する。 |
| `void intentarAgregar(BNodo<E> * dad,BNodo<E> * hijo,bool aLaDerecha,const char * mensaje)` | `aLaDerecha` に応じて、`hijo` を `dad` の右または左のスロットに接続する。スロットが使用中の場合は `hijo` を解放し、`mensaje` 付きで `InvalidOperationException` をスローする。 |
| `ArbolBinarioEnlazado()` | 空の二分木を作成する。 |
| `ArbolBinarioEnlazado(E e)` | `e` を含むルートを持つ二分木を作成する。 |
| `~ArbolBinarioEnlazado()` | ルートを解放し、連鎖的にツリーのすべてのノードを解放する。要素は解放しない。 |
| `int tam() const override` | ツリーのノード数を返す。 |
| `bool isEmpty() const override` | ツリーにノードがない場合に `true` を返す。 |
| `Position<E> * rootOfTree() override` | ルートの位置を返す。ツリーが空の場合は `EmptyTreeException` を投げる。 |
| `ListaDE<Position<E> * > * childsOf(Position<E> * p) override` | `p` に存在する子（左、次に右）を含む、呼び出し側が所有する新しいリストを返す。 |
| `Position<E> * dadOf(Position<E> * p) override` | `p` の親の位置を返す。`p` がルートの場合は `InvalidOperationException` を送出する。 |
| `Position<E> * leftOf(Position<E> * p)` | `p` の左の子の位置を返す。存在しない場合は `nullptr` を返す。 |
| `Position<E> * rightOf(Position<E> * p)` | `p` の右の子の位置を返す。ない場合は `nullptr` を返す。 |
| `bool hasLeft(Position<E> * p)` | `p` が左の子を持つ場合に `true` を返す。 |
| `bool hasRight(Position<E> * p)` | `p` が右の子を持つ場合に `true` を返す。 |
| `bool isRoot(Position<E> * p) override` | `p` がツリーのルートの場合に `true` を返す。 |
| `bool isInternal(Position<E> * p) override` | `p` が少なくとも 1 つの子を持つ場合に `true` を返す。 |
| `bool isExternal(Position<E> * p) override` | `p` が子を持たない（葉である）場合に `true` を返す。 |
| `Position<E> * createRoot(E e) override` | `e` でルートを作成して返す。すでにルートが存在する場合は `InvalidOperationException` を送出する。 |
| `Position<E> * addNodeChildOf(Position<E> * p,E e) override` | `p` の最初の空きスロット（左、次に右）に `e` を持つ子を追加して返す。`p` にすでに 2 つの子がある場合は `InvalidOperationException` を送出する。 |
| `Position<E> * addNodeChildAfterOf(Position<E> * dad,Position<E> * plChild,E e) override` | 参照がその左の子である場合に、`e` を `dad` の右の子として追加する。検証では `dad` を参照ノードとして扱う（`plChild` は参照しない）ため、`dad` 自身はその左の子ではないので `InvalidPositionException` を送出する。 |
| `Position<E> * addNodeChildBeforeOf(Position<E> * dad,Position<E> * prChild,E e) override` | 参照がその右の子である場合に、`e` を `dad` の左の子として追加する。検証では `dad` を参照ノードとして扱う（`prChild` は参照しない）ため、`dad` 自身はその右の子ではないので `InvalidPositionException` を送出する。 |
| `Position<E> * addLeft(Position<E> * dad,E e)` | `dad` に `e` を持つ左の子を追加して返す。左のスロットが埋まっている場合は `InvalidOperationException` を送出する。 |
| `Position<E> * addRight(Position<E> * dad,E e)` | `dad` に `e` を持つ右の子を追加して返す。右のスロットが埋まっている場合は `InvalidOperationException` を送出する。 |
| `E deleteRoot() override` | ルートが葉である場合にのみ削除してその要素を返し、ツリーを空にする。ツリーが空の場合やルートが子を持つ場合は `InvalidOperationException` を送出する。 |
| `E deleteInternalNode(Position<E> * p) override` | 子を持つノードを削除し、その要素を返す。左の子（左がなければ右の子）がその位置を占め、両方あった場合は右のサブツリーを左の子の最も右の子孫の下にぶら下げる。`p` が葉の場合は `InvalidOperationException` を送出する。 |
| `E deleteExternalNode(Position<E> * p) override` | 葉を削除し、親から切り離して（ルートの場合はツリーを空にして）その要素を返す。`p` が子を持つ場合は `InvalidOperationException` を送出する。 |
| `E deleteNode(Position<E> * p) override` | 子を持つかどうかに応じて `deleteInternalNode` または `deleteExternalNode` に委譲して `p` を削除し、削除した要素を返す。 |
| `Position<E> * whatIsPositionOf(E e) override` | 要素が `e` と等しい最初のノードを先行順で検索し、その位置を返す。存在しない場合、ツリーが空の場合、または `e` が null の場合は `nullptr` を返す。 |
| `virtual void positionToChildOf(Position<E> * dad,Position<E> * pChild)` | `pChild` を `dad` の最初の空きスロットの子になるよう移動する。現在の親から切り離すか、ルートの場合はその最初の子をルートに昇格させる。すでに直接の子である場合は何もしない。`dad` がすでに 2 つの子を持つ場合は `InvalidOperationException` をスローする。 |
| `ListaDE<Position<E> * > * preorden()` | ツリーの位置を前順（ルート、左、右）で並べた新しいリストを返す。リストの所有権は呼び出し側にある。ツリーにノードがない場合は空である。 |
| `void recorridoPreOrden(BNodo<E> * node,ListaDE<Position<E> * > * lista)` | `node` とその左右のサブツリーを再帰的に `lista` に追加する。 |
| `Position<E> * busquedaDeElementoPreOrden(BNodo<E> * node,E e)` | `node` から前順で再帰的に、要素が `e` に等しいノードを探し、その位置を返す。見つからない場合は `nullptr` を返す。 |

## [`Estructuras/Trees/ArbolesEnlazados/ArbolEnlazado.h`](../../FunshiEngineGL/src/Estructuras/Trees/ArbolesEnlazados/ArbolEnlazado.h)

### `class ArbolEnlazado`

`Tree<E>` を実装する `TNodo<E>` ノード上の連結一般木。各ノードは子を順序付きで `ListaDE` に保持する。子を持つノードを削除すると、最初の子がその位置を占め、兄弟を引き取る。ノードは所有するが要素は所有しない。

| 関数 | 説明 |
|---|---|
| `TNodo<E> * checkPosition(Position<E> * p)` | 位置を検証して `TNodo<E>*` に変換する。ツリーが空の場合、位置またはその要素が null の場合、あるいはルートでないノードが親の子リストに含まれていない場合は `InvalidPositionException` を送出する。 |
| `ArbolEnlazado()` | 空の木を作成する。 |
| `ArbolEnlazado(E e)` | `e` を含むルートを持つ木を作成する。 |
| `~ArbolEnlazado()` | ルートを解放し、再帰的にツリーのすべてのノードを解放する。要素は解放しない。 |
| `int tam() const override` | ツリーのノード数を返す。 |
| `bool isEmpty() const override` | ツリーにノードがない場合に `true` を返す。 |
| `Position<E> * rootOfTree() override` | ルートの位置を返す。ツリーが空の場合は `EmptyTreeException` を投げる。 |
| `ListaDE<Position<E> * > * childsOf(Position<E> * p) override` | `p` の子の位置を順に含む、呼び出し側が所有する新しいリストを返す。`p` が葉の場合は `InvalidOperationException` を送出する。 |
| `Position<E> * dadOf(Position<E> * p) override` | `p` の親の位置を返す。`p` がルートの場合は `InvalidOperationException` を送出する。 |
| `bool isRoot(Position<E> * p) override` | `p` がツリーのルートの場合に `true` を返す。 |
| `bool isInternal(Position<E> * p) override` | `p` が少なくとも 1 つの子を持つ場合に `true` を返す。 |
| `bool isExternal(Position<E> * p) override` | `p` が子を持たない場合に `true` を返す。 |
| `Position<E> * createRoot(E e) override` | `e` でルートを作成して返す。すでにルートが存在する場合は `InvalidOperationException` を送出する。 |
| `Position<E> * addNodeChildOf(Position<E> * p,E e) override` | `p` の子のリストの末尾に `e` を持つ新しい子を追加し、その位置を返す。 |
| `Position<E> * addNodeChildAfterOf(Position<E> * dad,Position<E> * plChild,E e) override` | 参照となる子の後に、`e` を `dad` の子として挿入する。検証では `dad` を参照する子として扱う（`plChild` は参照しない）ため、`dad` 自身はその子ではないので `InvalidPositionException` を送出する。 |
| `Position<E> * addNodeChildBeforeOf(Position<E> * dad,Position<E> * prChild,E e) override` | 参照となる子の前に、`e` を `dad` の子として挿入する。検証では `dad` を参照する子として扱う（`prChild` は参照しない）ため、`dad` 自身はその子ではないので `InvalidPositionException` を送出する。 |
| `E deleteRoot() override` | ルートを削除し、その要素を返す。子を持つ場合は最初の子が新しいルートになり、残りの子を引き取る。葉の場合はツリーが空になる。ツリーが空の場合は `InvalidOperationException` を送出する。 |
| `E deleteInternalNode(Position<E> * p) override` | 子を持つノードを削除し、その要素を返す。最初の子が兄弟リスト内でその位置を占め（またはルートになり）、残りの子を引き取る。`p` が葉の場合は `InvalidOperationException` を送出する。 |
| `E deleteExternalNode(Position<E> * p) override` | 葉を削除し、親の子リストから取り除いて（ルートの場合はツリーを空にして）その要素を返す。`p` が子を持つ場合は `InvalidOperationException` を送出する。 |
| `E deleteNode(Position<E> * p) override` | 子を持つかどうかに応じて `deleteInternalNode` または `deleteExternalNode` に委譲して `p` を削除し、削除した要素を返す。 |
| `Position<E> * whatIsPositionOf(E e) override` | 要素が `e` と等しいノードを先行順で検索し、その位置を返す。存在しない場合、ツリーが空の場合、または `e` が null の場合は `nullptr` を返す。 |
| `virtual void positionToChildOf(Position<E> * dad,Position<E> * pChild)` | `pChild` を現在の親から取り除き、`dad` の子リストの末尾に移動する。循環を作らないよう、`dad` が `pChild` 自身またはその子孫である場合は何もしない。 |
| `template<typename Visitante> void recorrerDescendientesPreorden(Visitante && visitar)` | ルートより下のノードを前順で走査し（ルートは訪問しない）、それぞれについて `visitar(elementoPadre, elementoHijo)` を呼ぶ。兄弟は子リストの順に訪れる。ノードを直接読み、`checkPosition` で各位置を検証せず、一時的な子リストを作らず、再帰の代わりに独自のスタックを使う。訪問者はツリーを変更してはならない。 |
| `bool busquedaDePositionPreOrden(TNodo<E> * root,TNodo<E> * e)` | サブツリーを前順で走査し、ノード `e` が `root` またはその子孫である場合に `true` を返す。 |
| `Position<E> * busquedaDeElementoPreOrden(Position<E> * root,E e)` | `root` から前順で再帰的に、要素が `e` に等しいノードを探し、その位置を返す。見つからない場合は `nullptr` を返す。 |

### `struct ArbolEnlazado::recorrerDescendientesPreorden::Marco`

`recorrerDescendientesPreorden` の明示的スタックの要素。親ノード、その子のリスト、次に訪れる子の位置を持つ。

## [`Estructuras/Trees/Heap/Heap.h`](../../FunshiEngineGL/src/Estructuras/Trees/Heap/Heap.h)

### `class Heap`

`E` に対する優先度付きキュー（ヒープ）のインターフェース。挿入、端の要素の参照と取り出し、サイズ、空にする操作を持つ。`MinHeap` は最小の要素を、`MaxHeap` は最大の要素を先頭に置く。

| 関数 | 説明 |
|---|---|
| `virtual ~Heap() = default` | デフォルトの仮想デストラクター。 |
| `virtual bool isEmpty() const = 0` | ヒープが空の場合に `true` を返す純粋仮想メソッド。 |
| `virtual int tam() const = 0` | 要素数を返す純粋仮想メソッド。 |
| `virtual void push(E e) = 0` | ヒープ条件を保ちながら `e` を挿入する純粋仮想メソッド。 |
| `virtual E top() const = 0` | 極値の要素を取り出さずに返す純粋仮想メソッド。 |
| `virtual E pop() = 0` | 極値の要素を取り出して返す純粋仮想メソッド。 |
| `virtual void clear() = 0` | すべての要素を削除する純粋仮想メソッド。 |

## [`Estructuras/Trees/Heap/MaxHeap.h`](../../FunshiEngineGL/src/Estructuras/Trees/Heap/MaxHeap.h)

### `class MaxHeap`

`std::vector<E>` に格納される二分最大ヒープ。最大の要素が先頭になる。`push` と `pop` は O(log n)、`top` は O(1) である。要素は `operator<` で比較される。

| 関数 | 説明 |
|---|---|
| `static int indicePadre(int i)` | ベクター内でのノード `i` の親のインデックス `(i - 1) / 2` を返す。 |
| `static int indiceHijoIzq(int i)` | ノード `i` の左の子のインデックス `2 * i + 1` を返す。 |
| `static int indiceHijoDer(int i)` | ノード `i` の右の子のインデックス `2 * i + 2` を返す。 |
| `void siftUp(int i)` | 親が小さい間、親と交換しながらインデックス `i` の要素を上へ移動する。 |
| `void siftDown(int i)` | いずれかの子がインデックス `i` の要素より大きい間、大きい方の子と交換しながらその要素を下へ移動する。 |
| `MaxHeap() = default` | デフォルトコンストラクタ。空のヒープを作成する。 |
| `bool isEmpty() const override` | ヒープに要素がない場合に `true` を返す。 |
| `int tam() const override` | ヒープの要素数を返す。 |
| `void push(E e) override` | `e` をベクターの末尾に追加し、その位置まで上げていく。 |
| `E top() const override` | 最大の要素を取り出さずに返す。`assert` によりヒープが空でないことを要求する。 |
| `E pop() override` | 最大の要素を取り出して返す。最後の要素を先頭に移し、ヒープ条件が回復するまで下げていく。`assert` により空でないことを要求する。 |
| `void clear() override` | ベクターのすべての要素を削除する。 |

## [`Estructuras/Trees/Heap/MinHeap.h`](../../FunshiEngineGL/src/Estructuras/Trees/Heap/MinHeap.h)

### `class MinHeap`

`std::vector<E>` に格納される二分最小ヒープ。最小の要素が先頭になる。`push` と `pop` は O(log n)、`top` は O(1) である。要素は `operator<` で比較される。

| 関数 | 説明 |
|---|---|
| `static int indicePadre(int i)` | ベクター内でのノード `i` の親のインデックス `(i - 1) / 2` を返す。 |
| `static int indiceHijoIzq(int i)` | ノード `i` の左の子のインデックス `2 * i + 1` を返す。 |
| `static int indiceHijoDer(int i)` | ノード `i` の右の子のインデックス `2 * i + 2` を返す。 |
| `void siftUp(int i)` | 親より小さい間、親と交換しながらインデックス `i` の要素を上へ移動する。 |
| `void siftDown(int i)` | いずれかの子がインデックス `i` の要素より小さい間、小さい方の子と交換しながらその要素を下へ移動する。 |
| `MinHeap() = default` | デフォルトコンストラクタ。空のヒープを作成する。 |
| `bool isEmpty() const override` | ヒープに要素がない場合に `true` を返す。 |
| `int tam() const override` | ヒープの要素数を返す。 |
| `void push(E e) override` | `e` をベクターの末尾に追加し、その位置まで上げていく。 |
| `E top() const override` | 最小の要素を取り出さずに返す。`assert` によりヒープが空でないことを要求する。 |
| `E pop() override` | 最小の要素を取り出して返す。最後の要素を先頭に移し、ヒープ条件が回復するまで下げていく。`assert` により空でないことを要求する。 |
| `void clear() override` | ベクターのすべての要素を削除する。 |

## [`Estructuras/Trees/Tree.h`](../../FunshiEngineGL/src/Estructuras/Trees/Tree.h)

### `class Tree`

位置に基づく汎用木インターフェース。サイズ、ルート、子、親、ノードの種類の照会、要素による検索、ノードの挿入と削除を提供する。`ArbolEnlazado`（一般木）と `ArbolBinarioEnlazado` が実装する。

| 関数 | 説明 |
|---|---|
| `virtual int tam() const = 0` | ノード数を返す純粋仮想メソッド。 |
| `virtual bool isEmpty() const = 0` | ツリーが空の場合に `true` を返す純粋仮想メソッド。 |
| `virtual Position<E> * rootOfTree() = 0` | ルートの位置を返す純粋仮想メソッド。 |
| `virtual ListaDE<Position<E> * > * childsOf(Position<E> * p) = 0` | `p` の子の位置を含むリストを返す純粋仮想メソッド。 |
| `virtual Position<E> * dadOf(Position<E> * p) = 0` | `p` の親の位置を返す純粋仮想メソッド。 |
| `virtual Position<E> * whatIsPositionOf(E e) = 0` | `e` を含むノードの位置を返す純粋仮想メソッド。 |
| `virtual bool isRoot(Position<E> * p) = 0` | `p` がルートであるかどうかを示す純粋仮想メソッド。 |
| `virtual bool isInternal(Position<E> * p) = 0` | `p` が子を持つかどうかを示す純粋仮想メソッド。 |
| `virtual bool isExternal(Position<E> * p) = 0` | `p` が葉であるかどうかを示す純粋仮想メソッド。 |
| `virtual Position<E> * createRoot(E e) = 0` | `e` でルートを作成し、その位置を返す純粋仮想メソッド。 |
| `virtual Position<E> * addNodeChildOf(Position<E> * p,E e) = 0` | `e` を持つ子を `p` に追加し、その位置を返す純粋仮想メソッド。 |
| `virtual Position<E> * addNodeChildAfterOf(Position<E> * dad,Position<E> * plChild,E e) = 0` | 子 `plChild` の後に、`e` を持つ子を `dad` に追加する純粋仮想メソッド。 |
| `virtual Position<E> * addNodeChildBeforeOf(Position<E> * dad,Position<E> * prChild,E e) = 0` | 子 `prChild` の前に、`e` を持つ子を `dad` に追加する純粋仮想メソッド。 |
| `virtual void positionToChildOf(Position<E> * dad,Position<E> * pChild) = 0` | `pChild` を `dad` の子にする純粋仮想メソッド。 |
| `virtual E deleteRoot() = 0` | ルートを削除し、その要素を返す純粋仮想メソッド。 |
| `virtual E deleteInternalNode(Position<E> * p) = 0` | 子を持つノードを削除し、その要素を返す純粋仮想メソッド。 |
| `virtual E deleteExternalNode(Position<E> * p) = 0` | 葉を削除し、その要素を返す純粋仮想メソッド。 |
| `virtual E deleteNode(Position<E> * p) = 0` | 葉であれ内部ノードであれノード `p` を削除し、その要素を返す純粋仮想メソッド。 |
