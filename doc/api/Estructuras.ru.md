# Справочник API — Estructuras

[Español](Estructuras.md) · [English](Estructuras.en.md) · [Português](Estructuras.pt.md) · **Русский** · [Deutsch](Estructuras.de.md) · [日本語](Estructuras.ja.md)

Обобщённые структуры данных на основе шаблонов: двусвязные списки со сторожевыми узлами и с приоритетом, связные деревья общего вида и двоичные деревья, кучи на основе вектора и сортировка слиянием. Все они работают с абстракцией `Position<E>` и владеют не хранимыми элементами, а только своими узлами.

Каждый файл `FunshiEngineGL/src/` приводится со своими классами, структурами, объединениями и перечислениями; под каждым типом — таблица со всеми его функциями-членами. Функции, не принадлежащие типу (свободные, уровня пространства имён или внутренние для файла), перечислены в конце каждого файла.

## [`Estructuras/Comparable.h`](../../FunshiEngineGL/src/Estructuras/Comparable.h)

### `class Comparable`

Обобщённый интерфейс сравнения: объявляет `compareTo` для сравнения объекта с другим элементом типа `E`.

| Функция | Описание |
|---|---|
| `virtual int compareTo(E * p1) = 0` | Чисто виртуальный метод, сравнивающий объект с элементом, на который указывает `p1`, и возвращающий целое число, обозначающее относительный порядок. |

## [`Estructuras/ListasEnlazadas/ListasConPrioridad/PriorityListaDE.h`](../../FunshiEngineGL/src/Estructuras/ListasEnlazadas/ListasConPrioridad/PriorityListaDE.h)

### `class PriorityListaDE`

Двусвязный список, хранящий элементы упорядоченными по возрастанию расстояния до опорного элемента. Наследуется от `ListaDE<E>` и `Ordenadora<E>`; `E` должен быть указателем на тип с методом `distanciaA`.

| Функция | Описание |
|---|---|
| `PriorityListaDE(E ref)` | Создаёт пустой список и сохраняет `ref` как опорный элемент для вычисления расстояний. |
| `virtual void insertarOrdenado(E e)` | Вставляет `e` по порядку: проходит по списку и всякий раз, когда удерживаемый элемент идёт раньше элемента в текущей позиции, меняет их местами с помощью `remplace`; в конце добавляет в хвост оставшийся элемент, имеющий наибольшее расстояние. |
| `bool ordenBy(E p1,E p2) const override` | Возвращает `true`, если `p1` ближе к опорному элементу, чем `p2`, согласно `distanciaA`; возвращает `false`, если какой-либо из них нулевой. |

## [`Estructuras/ListasEnlazadas/ListasDoblementeEnlazada/ListaDE.h`](../../FunshiEngineGL/src/Estructuras/ListasEnlazadas/ListasDoblementeEnlazada/ListaDE.h)

### `class ListaDE`

Двусвязный список с узлами-стражами начала и конца (`DNodo<E>`), реализующий `PositionList<E>`. Владеет своими узлами, но не элементами; операции с позициями выбрасывают `InvalidPositionException`, `EmptyListException` или `InvalidOperationException` при недопустимом использовании.

| Функция | Описание |
|---|---|
| `virtual DNodo<E> * checkPosition(Position<E> * p)` | Проверяет позицию и преобразует её в `DNodo<E>*`. Выбрасывает `InvalidPositionException`, если список пуст, если позиция равна null или если её элемент равен null. |
| `ListaDE()` | Создаёт пустой список со связанными между собой стражами начала и конца и размером 0. |
| `virtual ~ListaDE()` | Освобождает все узлы списка, включая сторожевые; элементы не освобождает. |
| `bool isEmpty() override` | Возвращает `true`, если в списке нет элементов. |
| `int tam() override` | Возвращает количество элементов списка. |
| `Position<E> * first() override` | Возвращает позицию первого элемента; выбрасывает `EmptyListException`, если список пуст. |
| `Position<E> * last() override` | Возвращает позицию последнего элемента; выбрасывает `EmptyListException`, если список пуст. |
| `void addLast(E e) override` | Создаёт узел с `e` и связывает его в конце, перед стражем конца. |
| `void addFirst(E e) override` | Создаёт узел с `e` и связывает его в начале, после стража начала. |
| `void addAfter(Position<E> * pl,E e) override` | Вставляет новый узел с `e` сразу после позиции `pl`; выбрасывает `InvalidPositionException`, если позиция недопустима. |
| `void addBefore(Position<E> * pr,E e) override` | Вставляет новый узел с `e` непосредственно перед указанной позицией; выбрасывает `InvalidPositionException`, если позиция недопустима. |
| `E remplace(Position<E> * p,E e) override` | Заменяет элемент в позиции `p` на `e` и возвращает предыдущий элемент. |
| `E remove(Position<E> * p) override` | Отсоединяет и освобождает узел в позиции `p` и возвращает его элемент; после вызова позиция становится недействительной. |
| `Position<E> * next(Position<E> * p) override` | Возвращает позицию, следующую за `p`; выбрасывает `InvalidOperationException`, если `p` последняя. |
| `Position<E> * prev(Position<E> * p) override` | Возвращает позицию, предшествующую `p`; выбрасывает `InvalidOperationException`, если `p` первая. |
| `bool isElement(E p) override` | Проходит по списку и возвращает `true`, если какой-либо узел содержит в точности элемент `p` (сравнение на равенство); возвращает `false`, если список пуст или `p` нулевой. |
| `Position<E> * whatElementPosition(E p) override` | Возвращает позицию первого узла, элемент которого равен `p`, или `nullptr`, если такого нет, список пуст или `p` нулевой. |
| `void clear() override` | Удаляет и освобождает все узлы с элементами, оставляет сторожевые узлы связанными, а размер равным 0; не освобождает сами элементы. |
| `virtual void deleteByElement(E e)` | Удаляет первый узел, элемент которого равен `e`; ничего не делает, если такой узел не найден, если список пуст или если `e` равен null. |
| `void swapPositions(Position<E> * p1,Position<E> * p2) override` | Меняет местами узлы `p1` и `p2`, перепривязывая их соседей, независимо от того, смежные они или нет. Выбрасывает `InvalidOperationException`, если обе позиции совпадают или в списке меньше двух элементов. |

## [`Estructuras/ListasEnlazadas/PositionList.h`](../../FunshiEngineGL/src/Estructuras/ListasEnlazadas/PositionList.h)

### `class PositionList`

Обобщённый интерфейс позиционного списка: запросы размера и принадлежности, доступ к первому и последнему элементу, вставка относительно позиций, навигация, замена, обмен и удаление. `ListaDE<E>` является его реализацией.

| Функция | Описание |
|---|---|
| `virtual bool isEmpty() = 0` | Чисто виртуальный метод, возвращающий `true`, если список пуст. |
| `virtual int tam() = 0` | Чисто виртуальный метод, возвращающий количество элементов. |
| `virtual bool isElement(E p) = 0` | Чисто виртуальный метод, сообщающий, принадлежит ли элемент `p` списку. |
| `virtual Position<E> * whatElementPosition(E p) = 0` | Чисто виртуальный метод, возвращающий позицию элемента `p` или `nullptr`, если его нет. |
| `virtual Position<E> * first() = 0` | Чисто виртуальный метод, возвращающий позицию первого элемента. |
| `virtual Position<E> * last() = 0` | Чисто виртуальный метод, возвращающий позицию последнего элемента. |
| `virtual void addFirst(E e) = 0` | Чисто виртуальный метод, вставляющий `e` в начало списка. |
| `virtual void addLast(E e) = 0` | Чисто виртуальный метод, вставляющий `e` в конец списка. |
| `virtual void addAfter(Position<E> * pl,E e) = 0` | Чисто виртуальный метод, вставляющий `e` после позиции `pl`. |
| `virtual void addBefore(Position<E> * pr,E e) = 0` | Чисто виртуальный метод, вставляющий `e` перед указанной позицией. |
| `virtual Position<E> * next(Position<E> * p) = 0` | Чисто виртуальный метод, возвращающий позицию, следующую за `p`. |
| `virtual Position<E> * prev(Position<E> * p) = 0` | Чисто виртуальный метод, возвращающий позицию, предшествующую `p`. |
| `virtual E remove(Position<E> * p) = 0` | Чисто виртуальный метод, удаляющий позицию `p` и возвращающий её элемент. |
| `virtual E remplace(Position<E> * p,E e) = 0` | Чисто виртуальный метод, заменяющий элемент `p` на `e` и возвращающий предыдущий. |
| `virtual void swapPositions(Position<E> * p1,Position<E> * p2) = 0` | Чисто виртуальный метод, меняющий местами позиции `p1` и `p2`. |
| `virtual void clear() = 0` | Чисто виртуальный метод, удаляющий все элементы списка. |
| `virtual void deleteByElement(E e) = 0` | Чисто виртуальный метод, удаляющий элемент `e` из списка. |

## [`Estructuras/MetodosDeOrdenamiento/ListMergeSort.h`](../../FunshiEngineGL/src/Estructuras/MetodosDeOrdenamiento/ListMergeSort.h)

### `class ListMergeSort`

Сортировка слиянием (merge sort) за O(n log n), упорядочивающая `ListaDE<E>` на месте. Перемещает элементы между вспомогательными списками через публичный интерфейс списка, не копируя их; `Cmp` определяет, предшествует ли один элемент другому (по умолчанию `std::less<E>`).

| Функция | Описание |
|---|---|
| `static void split(ListaDE<E> & lista,ListaDE<E> & izq,ListaDE<E> & der)` | Опустошает `lista`, распределяя её элементы по порядку: первая половина переходит в `izq`, а остальное — в `der`. |
| `static void merge(ListaDE<E> & destino,ListaDE<E> & izq,ListaDE<E> & der,const Cmp & cmp)` | Сливает два упорядоченных списка в `destino`: берёт первый элемент `izq`, если `cmp` указывает, что он идёт раньше первого элемента `der`, иначе элемент `der`; в конце добавляет оставшиеся. |
| `static void ordenar(ListaDE<E> & lista,const Cmp & cmp)` | Рекурсивно сортирует список: если в нём больше одного элемента, делит его на две половины, сортирует каждую и снова сливает их в `lista`. |
| `static void sort(ListaDE<E> & lista,Cmp cmp=Cmp{})` | Публичная точка входа: сортирует `lista` на месте в соответствии с компаратором `cmp`. |

## [`Estructuras/Nodos/BNodo.h`](../../FunshiEngineGL/src/Estructuras/Nodos/BNodo.h)

### `class BNodo`

Узел связного двоичного дерева, реализующий `Position<E>`: хранит элемент и указатели на левого и правого потомков и на родителя. Владеет своим поддеревом; используется `ArbolBinarioEnlazado`.

| Функция | Описание |
|---|---|
| `BNodo(E elem)` | Создаёт узел с элементом `elem` без потомков и родителя. |
| `BNodo(E elem,BNodo<E> * padre)` | Создаёт узел с элементом `elem` без потомков, с `padre` в качестве родительского узла. |
| `E getElement() override` | Возвращает элемент, хранящийся в узле. |
| `void setElement(E e)` | Заменяет хранимый элемент на `e`. |
| `BNodo<E> * getLeft()` | Возвращает левый дочерний узел или `nullptr`, если его нет. |
| `BNodo<E> * getRight()` | Возвращает правого потомка или `nullptr`, если его нет. |
| `BNodo<E> * getDad()` | Возвращает родительский узел или `nullptr`, если это корень. |
| `void setLeft(BNodo<E> * l)` | Назначает `l` левым потомком. |
| `void setRight(BNodo<E> * r)` | Назначает `r` правым потомком. |
| `void setDad(BNodo<E> * d)` | Назначает `d` родительским узлом. |
| `~BNodo()` | Рекурсивно освобождает левого и правого потомков, а вместе с ними всё поддерево; элемент не освобождает. |

## [`Estructuras/Nodos/DNodo.h`](../../FunshiEngineGL/src/Estructuras/Nodos/DNodo.h)

### `class DNodo`

Узел двусвязного списка, реализующий `Position<E>`: хранит элемент и указатели на предыдущий (`left`) и следующий (`right`) узлы. Используется `ListaDE` для элементов и стражей.

| Функция | Описание |
|---|---|
| `DNodo(E elem)` | Создаёт узел с элементом `elem` и ссылками на предыдущий и следующий узлы, равными `nullptr`. |
| `E getElement() override` | Возвращает элемент, хранящийся в узле. |
| `void setElement(E element)` | Заменяет хранимый элемент. |
| `DNodo<E> * getLeft()` | Возвращает предыдущий узел. |
| `DNodo<E> * getRight()` | Возвращает следующий узел. |
| `void setLeft(DNodo<E> * l)` | Назначает `l` предыдущим узлом. |
| `void setRight(DNodo<E> * r)` | Назначает `r` следующим узлом. |
| `~DNodo()` | Пустой деструктор: не освобождает соседние узлы и элемент. |

## [`Estructuras/Nodos/TNodo.h`](../../FunshiEngineGL/src/Estructuras/Nodos/TNodo.h)

### `class TNodo`

Узел связного дерева общего вида, реализующий `Position<E>`: хранит элемент, родительский узел и собственный `ListaDE` с указателями на потомков. Владеет своим поддеревом; используется `ArbolEnlazado`.

| Функция | Описание |
|---|---|
| `TNodo(E element,TNodo<E> * rootDad)` | Создаёт узел с `element`, с `rootDad` в качестве родителя и пустым списком потомков. |
| `TNodo(E element)` | Создаёт корневой узел с `element`, без родителя и с пустым списком потомков. |
| `~TNodo()` | Рекурсивно извлекает и освобождает каждого потомка, а затем освобождает список потомков; элемент не освобождает. |
| `void setRootDad(TNodo<E> * rootDad)` | Назначает родительский узел. |
| `void setElement(E element)` | Заменяет хранимый элемент. |
| `ListaDE<TNodo<E> * > * getChilds()` | Возвращает список дочерних узлов, изменяемый деревом. |
| `TNodo<E> * getRootDad()` | Возвращает родительский узел или `nullptr`, если узел корневой. |
| `E getElement() override` | Возвращает элемент, хранящийся в узле. |

## [`Estructuras/Ordenadora.h`](../../FunshiEngineGL/src/Estructuras/Ordenadora.h)

### `class Ordenadora`

Интерфейс критерия упорядочения: объявляет `ordenBy` для определения того, предшествует ли один элемент другому. Реализуется `PriorityListaDE`.

| Функция | Описание |
|---|---|
| `virtual bool ordenBy(E p1,E p2) const = 0` | Чисто виртуальный метод, возвращающий `true`, если `p1` должен идти раньше `p2`. |

## [`Estructuras/Position/Position.h`](../../FunshiEngineGL/src/Estructuras/Position/Position.h)

### `class Position`

Минимальный интерфейс позиции в связной структуре: позволяет читать хранимый элемент. Реализуется узлами `DNodo`, `BNodo` и `TNodo`.

| Функция | Описание |
|---|---|
| `virtual E getElement() = 0` | Чисто виртуальный метод, возвращающий элемент, хранящийся в позиции. |

## [`Estructuras/Trees/ArbolesEnlazados/ArbolBinarioEnlazado.h`](../../FunshiEngineGL/src/Estructuras/Trees/ArbolesEnlazados/ArbolBinarioEnlazado.h)

### `class ArbolBinarioEnlazado`

Связное двоичное дерево на узлах `BNodo<E>`, реализующее интерфейс `Tree<E>` и добавляющее двоичные операции (`addLeft`, `addRight`, `leftOf`, `rightOf`, `hasLeft`, `hasRight`) и обход в прямом порядке. Владеет узлами, но не элементами.

| Функция | Описание |
|---|---|
| `BNodo<E> * checkPosition(Position<E> * p)` | Преобразует позицию в `BNodo<E>*`; выбрасывает `InvalidPositionException`, если дерево пусто или позиция равна null. |
| `void intentarAgregar(BNodo<E> * dad,BNodo<E> * hijo,bool aLaDerecha,const char * mensaje)` | Прикрепляет `hijo` в правый или левый слот `dad` в зависимости от `aLaDerecha`; если слот занят, освобождает `hijo` и выбрасывает `InvalidOperationException` с `mensaje`. |
| `ArbolBinarioEnlazado()` | Создаёт пустое двоичное дерево. |
| `ArbolBinarioEnlazado(E e)` | Создаёт двоичное дерево с корнем, содержащим `e`. |
| `~ArbolBinarioEnlazado()` | Освобождает корень и каскадно все узлы дерева; элементы не освобождает. |
| `int tam() const override` | Возвращает количество узлов дерева. |
| `bool isEmpty() const override` | Возвращает `true`, если в дереве нет узлов. |
| `Position<E> * rootOfTree() override` | Возвращает позицию корня; выбрасывает `EmptyTreeException`, если дерево пусто. |
| `ListaDE<Position<E> * > * childsOf(Position<E> * p) override` | Возвращает новый список, принадлежащий вызывающему, с существующими дочерними узлами `p` (сначала левым, затем правым). |
| `Position<E> * dadOf(Position<E> * p) override` | Возвращает позицию родителя `p`; выбрасывает `InvalidOperationException`, если `p` является корнем. |
| `Position<E> * leftOf(Position<E> * p)` | Возвращает позицию левого потомка `p` или `nullptr`, если его нет. |
| `Position<E> * rightOf(Position<E> * p)` | Возвращает позицию правого потомка `p` или `nullptr`, если его нет. |
| `bool hasLeft(Position<E> * p)` | Возвращает `true`, если у `p` есть левый потомок. |
| `bool hasRight(Position<E> * p)` | Возвращает `true`, если у `p` есть правый потомок. |
| `bool isRoot(Position<E> * p) override` | Возвращает `true`, если `p` — корень дерева. |
| `bool isInternal(Position<E> * p) override` | Возвращает `true`, если у `p` есть хотя бы один потомок. |
| `bool isExternal(Position<E> * p) override` | Возвращает `true`, если у `p` нет потомков (это лист). |
| `Position<E> * createRoot(E e) override` | Создаёт корень с `e` и возвращает его; выбрасывает `InvalidOperationException`, если корень уже существует. |
| `Position<E> * addNodeChildOf(Position<E> * p,E e) override` | Добавляет потомка с `e` в первую свободную позицию `p` (сначала левую, затем правую) и возвращает его; выбрасывает `InvalidOperationException`, если у `p` уже есть два потомка. |
| `Position<E> * addNodeChildAfterOf(Position<E> * dad,Position<E> * plChild,E e) override` | Добавляет `e` как правого потомка `dad`, когда опорный узел является его левым потомком. Проверка использует `dad` как опорный узел (не обращаясь к `plChild`), поэтому выбрасывает `InvalidPositionException`, так как `dad` не является левым потомком самого себя. |
| `Position<E> * addNodeChildBeforeOf(Position<E> * dad,Position<E> * prChild,E e) override` | Добавляет `e` как левого потомка `dad`, когда опорный узел является его правым потомком. Проверка использует `dad` как опорный узел (не обращаясь к `prChild`), поэтому выбрасывает `InvalidPositionException`, так как `dad` не является правым потомком самого себя. |
| `Position<E> * addLeft(Position<E> * dad,E e)` | Добавляет к `dad` левого потомка с `e` и возвращает его; выбрасывает `InvalidOperationException`, если левая позиция занята. |
| `Position<E> * addRight(Position<E> * dad,E e)` | Добавляет к `dad` правого потомка с `e` и возвращает его; выбрасывает `InvalidOperationException`, если правая позиция занята. |
| `E deleteRoot() override` | Удаляет корень, только если он является листом, и возвращает его элемент, оставляя дерево пустым; выбрасывает `InvalidOperationException`, если дерево пусто или у корня есть дочерние узлы. |
| `E deleteInternalNode(Position<E> * p) override` | Удаляет узел с дочерними узлами и возвращает его элемент: левый дочерний узел (или правый, если левого нет) занимает его место, а если были оба, правое поддерево прикрепляется к самому правому потомку левого. Выбрасывает `InvalidOperationException`, если `p` является листом. |
| `E deleteExternalNode(Position<E> * p) override` | Удаляет лист, отцепляет его от родителя (или очищает дерево, если это корень) и возвращает его элемент; выбрасывает `InvalidOperationException`, если у `p` есть дочерние узлы. |
| `E deleteNode(Position<E> * p) override` | Удаляет `p`, делегируя `deleteInternalNode` или `deleteExternalNode` в зависимости от наличия дочерних узлов, и возвращает удалённый элемент. |
| `Position<E> * whatIsPositionOf(E e) override` | Ищет в прямом порядке первый узел, элемент которого равен `e`, и возвращает его позицию или `nullptr`, если такого нет, дерево пусто или `e` нулевой. |
| `virtual void positionToChildOf(Position<E> * dad,Position<E> * pChild)` | Перемещает `pChild`, делая его потомком `dad` в первом свободном слоте: отцепляет его от текущего родителя или, если он корень, делает корнем его первого потомка. Ничего не делает, если он уже прямой потомок; выбрасывает `InvalidOperationException`, если у `dad` уже два потомка. |
| `ListaDE<Position<E> * > * preorden()` | Возвращает новый список, принадлежащий вызывающему, с позициями дерева в прямом порядке (корень, левый, правый); пустой, если в дереве нет узлов. |
| `void recorridoPreOrden(BNodo<E> * node,ListaDE<Position<E> * > * lista)` | Рекурсивно добавляет в `lista` узел `node`, а затем его левое и правое поддеревья. |
| `Position<E> * busquedaDeElementoPreOrden(BNodo<E> * node,E e)` | Рекурсивно ищет в прямом порядке от `node` узел, элемент которого равен `e`, и возвращает его позицию или `nullptr`, если он не встречается. |

## [`Estructuras/Trees/ArbolesEnlazados/ArbolEnlazado.h`](../../FunshiEngineGL/src/Estructuras/Trees/ArbolesEnlazados/ArbolEnlazado.h)

### `class ArbolEnlazado`

Связное дерево общего вида на узлах `TNodo<E>`, реализующее `Tree<E>`; каждый узел хранит упорядоченных потомков в `ListaDE`. При удалении узла с потомками его место занимает первый потомок, который усыновляет своих братьев; владеет узлами, но не элементами.

| Функция | Описание |
|---|---|
| `TNodo<E> * checkPosition(Position<E> * p)` | Проверяет позицию и преобразует её в `TNodo<E>*`: выбрасывает `InvalidPositionException`, если дерево пусто, позиция или её элемент равны null или если некорневой узел отсутствует в списке дочерних узлов своего родителя. |
| `ArbolEnlazado()` | Создаёт пустое дерево. |
| `ArbolEnlazado(E e)` | Создаёт дерево с корнем, содержащим `e`. |
| `~ArbolEnlazado()` | Освобождает корень и рекурсивно все узлы дерева; элементы не освобождает. |
| `int tam() const override` | Возвращает количество узлов дерева. |
| `bool isEmpty() const override` | Возвращает `true`, если в дереве нет узлов. |
| `Position<E> * rootOfTree() override` | Возвращает позицию корня; выбрасывает `EmptyTreeException`, если дерево пусто. |
| `ListaDE<Position<E> * > * childsOf(Position<E> * p) override` | Возвращает новый список, принадлежащий вызывающему, с позициями дочерних узлов `p` по порядку; выбрасывает `InvalidOperationException`, если `p` является листом. |
| `Position<E> * dadOf(Position<E> * p) override` | Возвращает позицию родителя `p`; выбрасывает `InvalidOperationException`, если `p` является корнем. |
| `bool isRoot(Position<E> * p) override` | Возвращает `true`, если `p` — корень дерева. |
| `bool isInternal(Position<E> * p) override` | Возвращает `true`, если у `p` есть хотя бы один потомок. |
| `bool isExternal(Position<E> * p) override` | Возвращает `true`, если у `p` нет потомков. |
| `Position<E> * createRoot(E e) override` | Создаёт корень с `e` и возвращает его; выбрасывает `InvalidOperationException`, если корень уже существует. |
| `Position<E> * addNodeChildOf(Position<E> * p,E e) override` | Добавляет нового потомка с `e` в конец списка потомков `p` и возвращает его позицию. |
| `Position<E> * addNodeChildAfterOf(Position<E> * dad,Position<E> * plChild,E e) override` | Вставляет `e` как потомка `dad` после опорного потомка. Проверка использует `dad` как опорного потомка (не обращаясь к `plChild`), поэтому выбрасывает `InvalidPositionException`, так как `dad` не является потомком самого себя. |
| `Position<E> * addNodeChildBeforeOf(Position<E> * dad,Position<E> * prChild,E e) override` | Вставляет `e` как потомка `dad` перед опорным потомком. Проверка использует `dad` как опорного потомка (не обращаясь к `prChild`), поэтому выбрасывает `InvalidPositionException`, так как `dad` не является потомком самого себя. |
| `E deleteRoot() override` | Удаляет корень и возвращает его элемент: если у него есть дочерние узлы, первый становится новым корнем и принимает остальные; если это лист, дерево остаётся пустым. Выбрасывает `InvalidOperationException`, если дерево пусто. |
| `E deleteInternalNode(Position<E> * p) override` | Удаляет узел с дочерними узлами и возвращает его элемент: первый дочерний узел занимает его место в списке соседних узлов (или становится корнем) и принимает остальные дочерние узлы. Выбрасывает `InvalidOperationException`, если `p` является листом. |
| `E deleteExternalNode(Position<E> * p) override` | Удаляет лист, убирает его из списка дочерних узлов родителя (или очищает дерево, если это корень) и возвращает его элемент; выбрасывает `InvalidOperationException`, если у `p` есть дочерние узлы. |
| `E deleteNode(Position<E> * p) override` | Удаляет `p`, делегируя `deleteInternalNode` или `deleteExternalNode` в зависимости от наличия дочерних узлов, и возвращает удалённый элемент. |
| `Position<E> * whatIsPositionOf(E e) override` | Ищет в прямом порядке узел, элемент которого равен `e`, и возвращает его позицию или `nullptr`, если такого нет, дерево пусто или `e` нулевой. |
| `virtual void positionToChildOf(Position<E> * dad,Position<E> * pChild)` | Перемещает `pChild` в конец списка потомков `dad`, удаляя его у текущего родителя; ничего не делает, если `dad` — сам `pChild` или его потомок, чтобы не образовывать циклы. |
| `template<typename Visitante> void recorrerDescendientesPreorden(Visitante && visitar)` | Обходит в прямом порядке узлы под корнем (корень не посещается) и вызывает `visitar(elementoPadre, elementoHijo)` для каждого, с братьями в порядке их списка потомков. Читает узлы напрямую: не проверяет каждую позицию через `checkPosition`, не создаёт временных списков потомков и использует собственный стек вместо рекурсии. Посетитель не должен изменять дерево. |
| `bool busquedaDePositionPreOrden(TNodo<E> * root,TNodo<E> * e)` | Возвращает `true`, если узел `e` является `root` или его потомком, обходя поддерево в прямом порядке. |
| `Position<E> * busquedaDeElementoPreOrden(Position<E> * root,E e)` | Рекурсивно ищет в прямом порядке от `root` узел, элемент которого равен `e`, и возвращает его позицию или `nullptr`, если он не встречается. |

### `struct ArbolEnlazado::recorrerDescendientesPreorden::Marco`

Элемент явного стека `recorrerDescendientesPreorden`: родительский узел, список его дочерних узлов и позиция следующего дочернего узла для посещения.

## [`Estructuras/Trees/Heap/Heap.h`](../../FunshiEngineGL/src/Estructuras/Trees/Heap/Heap.h)

### `class Heap`

Интерфейс очереди с приоритетом (кучи) над `E`: вставка, просмотр и извлечение крайнего элемента, размер и очистка. `MinHeap` держит наверху наименьший элемент, а `MaxHeap` — наибольший.

| Функция | Описание |
|---|---|
| `virtual ~Heap() = default` | Виртуальный деструктор по умолчанию. |
| `virtual bool isEmpty() const = 0` | Чисто виртуальный метод, возвращающий `true`, если куча пуста. |
| `virtual int tam() const = 0` | Чисто виртуальный метод, возвращающий количество элементов. |
| `virtual void push(E e) = 0` | Чисто виртуальный метод, вставляющий `e` с сохранением свойства кучи. |
| `virtual E top() const = 0` | Чисто виртуальный метод, возвращающий крайний элемент без его извлечения. |
| `virtual E pop() = 0` | Чисто виртуальный метод, извлекающий и возвращающий крайний элемент. |
| `virtual void clear() = 0` | Чисто виртуальный метод, удаляющий все элементы. |

## [`Estructuras/Trees/Heap/MaxHeap.h`](../../FunshiEngineGL/src/Estructuras/Trees/Heap/MaxHeap.h)

### `class MaxHeap`

Двоичная max-куча, хранящаяся в `std::vector<E>`: наибольший элемент находится на вершине. `push` и `pop` выполняются за O(log n), а `top` — за O(1); элементы сравниваются через `operator<`.

| Функция | Описание |
|---|---|
| `static int indicePadre(int i)` | Возвращает индекс родителя узла `i` в векторе, `(i - 1) / 2`. |
| `static int indiceHijoIzq(int i)` | Возвращает индекс левого потомка узла `i`, `2 * i + 1`. |
| `static int indiceHijoDer(int i)` | Возвращает индекс правого потомка узла `i`, `2 * i + 2`. |
| `void siftUp(int i)` | Поднимает элемент с индексом `i`, меняя его местами с родителем, пока родитель меньше. |
| `void siftDown(int i)` | Опускает элемент с индексом `i`, меняя его местами с наибольшим потомком, пока какой-либо потомок больше него. |
| `MaxHeap() = default` | Конструктор по умолчанию: создаёт пустую кучу. |
| `bool isEmpty() const override` | Возвращает `true`, если в куче нет элементов. |
| `int tam() const override` | Возвращает количество элементов кучи. |
| `void push(E e) override` | Добавляет `e` в конец вектора и поднимает его до нужной позиции. |
| `E top() const override` | Возвращает наибольший элемент без его извлечения; `assert` требует, чтобы куча не была пустой. |
| `E pop() override` | Извлекает и возвращает наибольший элемент: перемещает последний на вершину и опускает его до восстановления свойства кучи; `assert` требует, чтобы куча не была пустой. |
| `void clear() override` | Удаляет все элементы вектора. |

## [`Estructuras/Trees/Heap/MinHeap.h`](../../FunshiEngineGL/src/Estructuras/Trees/Heap/MinHeap.h)

### `class MinHeap`

Двоичная min-куча, хранящаяся в `std::vector<E>`: наименьший элемент находится на вершине. `push` и `pop` выполняются за O(log n), а `top` — за O(1); элементы сравниваются через `operator<`.

| Функция | Описание |
|---|---|
| `static int indicePadre(int i)` | Возвращает индекс родителя узла `i` в векторе, `(i - 1) / 2`. |
| `static int indiceHijoIzq(int i)` | Возвращает индекс левого потомка узла `i`, `2 * i + 1`. |
| `static int indiceHijoDer(int i)` | Возвращает индекс правого потомка узла `i`, `2 * i + 2`. |
| `void siftUp(int i)` | Поднимает элемент с индексом `i`, меняя его местами с родителем, пока элемент меньше родителя. |
| `void siftDown(int i)` | Опускает элемент с индексом `i`, меняя его местами с наименьшим потомком, пока какой-либо потомок меньше него. |
| `MinHeap() = default` | Конструктор по умолчанию: создаёт пустую кучу. |
| `bool isEmpty() const override` | Возвращает `true`, если в куче нет элементов. |
| `int tam() const override` | Возвращает количество элементов кучи. |
| `void push(E e) override` | Добавляет `e` в конец вектора и поднимает его до нужной позиции. |
| `E top() const override` | Возвращает наименьший элемент без его извлечения; `assert` требует, чтобы куча не была пустой. |
| `E pop() override` | Извлекает и возвращает наименьший элемент: перемещает последний на вершину и опускает его до восстановления свойства кучи; `assert` требует, чтобы куча не была пустой. |
| `void clear() override` | Удаляет все элементы вектора. |

## [`Estructuras/Trees/Tree.h`](../../FunshiEngineGL/src/Estructuras/Trees/Tree.h)

### `class Tree`

Обобщённый интерфейс дерева над позициями: запросы размера, корня, потомков, родителя и типа узла, поиск по элементу, вставка и удаление узлов. Реализуется `ArbolEnlazado` (дерево общего вида) и `ArbolBinarioEnlazado`.

| Функция | Описание |
|---|---|
| `virtual int tam() const = 0` | Чисто виртуальный метод, возвращающий количество узлов. |
| `virtual bool isEmpty() const = 0` | Чисто виртуальный метод, возвращающий `true`, если дерево пусто. |
| `virtual Position<E> * rootOfTree() = 0` | Чисто виртуальный метод, возвращающий позицию корня. |
| `virtual ListaDE<Position<E> * > * childsOf(Position<E> * p) = 0` | Чисто виртуальный метод, возвращающий список с позициями дочерних узлов `p`. |
| `virtual Position<E> * dadOf(Position<E> * p) = 0` | Чисто виртуальный метод, возвращающий позицию родителя `p`. |
| `virtual Position<E> * whatIsPositionOf(E e) = 0` | Чисто виртуальный метод, возвращающий позицию узла, содержащего `e`. |
| `virtual bool isRoot(Position<E> * p) = 0` | Чисто виртуальный метод, сообщающий, является ли `p` корнем. |
| `virtual bool isInternal(Position<E> * p) = 0` | Чисто виртуальный метод, сообщающий, есть ли у `p` потомки. |
| `virtual bool isExternal(Position<E> * p) = 0` | Чисто виртуальный метод, сообщающий, является ли `p` листом. |
| `virtual Position<E> * createRoot(E e) = 0` | Чисто виртуальный метод, создающий корень с `e` и возвращающий его позицию. |
| `virtual Position<E> * addNodeChildOf(Position<E> * p,E e) = 0` | Чисто виртуальный метод, добавляющий к `p` потомка с `e` и возвращающий его позицию. |
| `virtual Position<E> * addNodeChildAfterOf(Position<E> * dad,Position<E> * plChild,E e) = 0` | Чисто виртуальный метод, добавляющий к `dad` потомка с `e` после потомка `plChild`. |
| `virtual Position<E> * addNodeChildBeforeOf(Position<E> * dad,Position<E> * prChild,E e) = 0` | Чисто виртуальный метод, добавляющий к `dad` потомка с `e` перед потомком `prChild`. |
| `virtual void positionToChildOf(Position<E> * dad,Position<E> * pChild) = 0` | Чисто виртуальный метод, делающий `pChild` потомком `dad`. |
| `virtual E deleteRoot() = 0` | Чисто виртуальный метод, удаляющий корень и возвращающий его элемент. |
| `virtual E deleteInternalNode(Position<E> * p) = 0` | Чисто виртуальный метод, удаляющий узел с дочерними узлами и возвращающий его элемент. |
| `virtual E deleteExternalNode(Position<E> * p) = 0` | Чисто виртуальный метод, удаляющий лист и возвращающий его элемент. |
| `virtual E deleteNode(Position<E> * p) = 0` | Чисто виртуальный метод, удаляющий узел `p`, будь то лист или внутренний узел, и возвращающий его элемент. |
