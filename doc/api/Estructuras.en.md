# API Reference — Estructuras

[Español](Estructuras.md) · **English** · [Português](Estructuras.pt.md) · [Русский](Estructuras.ru.md) · [Deutsch](Estructuras.de.md) · [日本語](Estructuras.ja.md)

Generic template-based data structures: doubly linked lists with sentinels and with priority, linked general and binary trees, vector-based heaps and merge sort. All of them operate on the `Position<E>` abstraction and do not own the elements they store, only their nodes.

Each file of `FunshiEngineGL/src/` is listed with its classes, structs, unions and enums; under each type, a table lists all of its member functions. Functions that do not belong to a type (free, namespace-level or file-internal) are listed at the end of each file.

## [`Estructuras/Comparable.h`](../../FunshiEngineGL/src/Estructuras/Comparable.h)

### `class Comparable`

Generic comparison interface: declares `compareTo` to compare the object with another element of type `E`.

| Function | Description |
|---|---|
| `virtual int compareTo(E * p1) = 0` | Pure virtual method that compares the object with the element pointed to by `p1` and returns an integer indicating the relative order. |

## [`Estructuras/ListasEnlazadas/ListasConPrioridad/PriorityListaDE.h`](../../FunshiEngineGL/src/Estructuras/ListasEnlazadas/ListasConPrioridad/PriorityListaDE.h)

### `class PriorityListaDE`

Doubly linked list that keeps its elements sorted from smallest to largest distance to a reference element. Inherits from `ListaDE<E>` and `Ordenadora<E>`; `E` must be a pointer to a type with a `distanciaA` method.

| Function | Description |
|---|---|
| `PriorityListaDE(E ref)` | Creates the empty list and stores `ref` as the reference element for computing distances. |
| `virtual void insertarOrdenado(E e)` | Inserts `e` in order: traverses the list and, each time the element in hand goes before the one at the position, swaps them with `remplace`; at the end it appends the leftover element, which is the one with the greatest distance. |
| `bool ordenBy(E p1,E p2) const override` | Returns `true` if `p1` is closer than `p2` to the reference element according to `distanciaA`; returns `false` if either is null. |

## [`Estructuras/ListasEnlazadas/ListasDoblementeEnlazada/ListaDE.h`](../../FunshiEngineGL/src/Estructuras/ListasEnlazadas/ListasDoblementeEnlazada/ListaDE.h)

### `class ListaDE`

Doubly linked list with start and end sentinel nodes (`DNodo<E>`), implementing `PositionList<E>`. It owns its nodes but not the elements; operations with positions throw `InvalidPositionException`, `EmptyListException` or `InvalidOperationException` on invalid usage.

| Function | Description |
|---|---|
| `virtual DNodo<E> * checkPosition(Position<E> * p)` | Validates a position and converts it to `DNodo<E>*`. Throws `InvalidPositionException` if the list is empty, if the position is null or if its element is null. |
| `ListaDE()` | Creates an empty list with the start and end sentinels linked to each other and size 0. |
| `virtual ~ListaDE()` | Frees all nodes of the list, including the sentinels; does not free the elements. |
| `bool isEmpty() override` | Returns `true` if the list has no elements. |
| `int tam() override` | Returns the number of elements in the list. |
| `Position<E> * first() override` | Returns the position of the first element; throws `EmptyListException` if the list is empty. |
| `Position<E> * last() override` | Returns the position of the last element; throws `EmptyListException` if the list is empty. |
| `void addLast(E e) override` | Creates a node with `e` and links it at the end, before the end sentinel. |
| `void addFirst(E e) override` | Creates a node with `e` and links it at the beginning, after the start sentinel. |
| `void addAfter(Position<E> * pl,E e) override` | Inserts a new node with `e` immediately after position `pl`; throws `InvalidPositionException` if the position is not valid. |
| `void addBefore(Position<E> * pr,E e) override` | Inserts a new node with `e` immediately before the given position; throws `InvalidPositionException` if the position is not valid. |
| `E remplace(Position<E> * p,E e) override` | Replaces the element at position `p` with `e` and returns the previous element. |
| `E remove(Position<E> * p) override` | Unlinks and frees the node at position `p` and returns its element; the position becomes invalid after the call. |
| `Position<E> * next(Position<E> * p) override` | Returns the position following `p`; throws `InvalidOperationException` if `p` is the last one. |
| `Position<E> * prev(Position<E> * p) override` | Returns the position before `p`; throws `InvalidOperationException` if `p` is the first one. |
| `bool isElement(E p) override` | Traverses the list and returns `true` if any node contains exactly the element `p` (equality comparison); returns `false` if the list is empty or `p` is null. |
| `Position<E> * whatElementPosition(E p) override` | Returns the position of the first node whose element is equal to `p`, or `nullptr` if it does not exist, the list is empty or `p` is null. |
| `void clear() override` | Removes and frees all nodes with elements, leaves the sentinels linked and the size at 0; does not free the elements. |
| `virtual void deleteByElement(E e)` | Removes the first node whose element equals `e`; does nothing if it is not found, if the list is empty or if `e` is null. |
| `void swapPositions(Position<E> * p1,Position<E> * p2) override` | Swaps the nodes of `p1` and `p2` by relinking their neighbours, whether or not they are adjacent. Throws `InvalidOperationException` if both positions are the same or the list has fewer than two elements. |

## [`Estructuras/ListasEnlazadas/PositionList.h`](../../FunshiEngineGL/src/Estructuras/ListasEnlazadas/PositionList.h)

### `class PositionList`

Generic positional list interface: size and membership queries, access to the first and last element, insertion relative to positions, navigation, replacement, swapping and removal. `ListaDE<E>` is its implementation.

| Function | Description |
|---|---|
| `virtual bool isEmpty() = 0` | Pure virtual method that returns `true` if the list is empty. |
| `virtual int tam() = 0` | Pure virtual method that returns the number of elements. |
| `virtual bool isElement(E p) = 0` | Pure virtual method that indicates whether the element `p` belongs to the list. |
| `virtual Position<E> * whatElementPosition(E p) = 0` | Pure virtual method that returns the position of element `p`, or `nullptr` if it is not present. |
| `virtual Position<E> * first() = 0` | Pure virtual method that returns the position of the first element. |
| `virtual Position<E> * last() = 0` | Pure virtual method that returns the position of the last element. |
| `virtual void addFirst(E e) = 0` | Pure virtual method that inserts `e` at the beginning of the list. |
| `virtual void addLast(E e) = 0` | Pure virtual method that inserts `e` at the end of the list. |
| `virtual void addAfter(Position<E> * pl,E e) = 0` | Pure virtual method that inserts `e` after position `pl`. |
| `virtual void addBefore(Position<E> * pr,E e) = 0` | Pure virtual method that inserts `e` before the given position. |
| `virtual Position<E> * next(Position<E> * p) = 0` | Pure virtual method that returns the position following `p`. |
| `virtual Position<E> * prev(Position<E> * p) = 0` | Pure virtual method that returns the position before `p`. |
| `virtual E remove(Position<E> * p) = 0` | Pure virtual method that removes position `p` and returns its element. |
| `virtual E remplace(Position<E> * p,E e) = 0` | Pure virtual method that replaces the element at `p` with `e` and returns the previous one. |
| `virtual void swapPositions(Position<E> * p1,Position<E> * p2) = 0` | Pure virtual method that swaps positions `p1` and `p2`. |
| `virtual void clear() = 0` | Pure virtual method that removes all elements from the list. |
| `virtual void deleteByElement(E e) = 0` | Pure virtual method that removes element `e` from the list. |

## [`Estructuras/MetodosDeOrdenamiento/ListMergeSort.h`](../../FunshiEngineGL/src/Estructuras/MetodosDeOrdenamiento/ListMergeSort.h)

### `class ListMergeSort`

O(n log n) merge sort that sorts a `ListaDE<E>` in place. Moves the elements between auxiliary lists using the list's public interface, without copying them; `Cmp` decides whether an element goes before another (by default `std::less<E>`).

| Function | Description |
|---|---|
| `static void split(ListaDE<E> & lista,ListaDE<E> & izq,ListaDE<E> & der)` | Empties `lista` by distributing its elements in order: the first half goes to `izq` and the rest to `der`. |
| `static void merge(ListaDE<E> & destino,ListaDE<E> & izq,ListaDE<E> & der,const Cmp & cmp)` | Merges two sorted lists into `destino`: takes the first of `izq` if `cmp` indicates that it goes before the first of `der`, and otherwise that of `der`; at the end it appends the remaining ones. |
| `static void ordenar(ListaDE<E> & lista,const Cmp & cmp)` | Recursively sorts the list: if it has more than one element it splits it into two halves, sorts each one and merges them back into `lista`. |
| `static void sort(ListaDE<E> & lista,Cmp cmp=Cmp{})` | Public entry point: sorts `lista` in place according to comparator `cmp`. |

## [`Estructuras/Nodos/BNodo.h`](../../FunshiEngineGL/src/Estructuras/Nodos/BNodo.h)

### `class BNodo`

Linked binary tree node implementing `Position<E>`: stores the element and pointers to the left child, the right child and the parent. It owns its subtree; it is used by `ArbolBinarioEnlazado`.

| Function | Description |
|---|---|
| `BNodo(E elem)` | Creates a node with the element `elem`, without children or parent. |
| `BNodo(E elem,BNodo<E> * padre)` | Creates a node with the element `elem`, without children, with `padre` as the parent node. |
| `E getElement() override` | Returns the element stored in the node. |
| `void setElement(E e)` | Replaces the stored element with `e`. |
| `BNodo<E> * getLeft()` | Returns the left child, or `nullptr` if it has none. |
| `BNodo<E> * getRight()` | Returns the right child, or `nullptr` if there is none. |
| `BNodo<E> * getDad()` | Returns the parent node, or `nullptr` if it is the root. |
| `void setLeft(BNodo<E> * l)` | Assigns `l` as the left child. |
| `void setRight(BNodo<E> * r)` | Assigns `r` as the right child. |
| `void setDad(BNodo<E> * d)` | Assigns `d` as the parent node. |
| `~BNodo()` | Recursively frees the left and right children, and with them the whole subtree; does not free the element. |

## [`Estructuras/Nodos/DNodo.h`](../../FunshiEngineGL/src/Estructuras/Nodos/DNodo.h)

### `class DNodo`

Doubly linked list node implementing `Position<E>`: stores the element and pointers to the previous (`left`) and next (`right`) node. It is used by `ListaDE` for its elements and sentinels.

| Function | Description |
|---|---|
| `DNodo(E elem)` | Creates a node with the element `elem` and the previous and next links set to `nullptr`. |
| `E getElement() override` | Returns the element stored in the node. |
| `void setElement(E element)` | Replaces the stored element. |
| `DNodo<E> * getLeft()` | Returns the previous node. |
| `DNodo<E> * getRight()` | Returns the next node. |
| `void setLeft(DNodo<E> * l)` | Assigns `l` as the previous node. |
| `void setRight(DNodo<E> * r)` | Assigns `r` as the next node. |
| `~DNodo()` | Empty destructor: does not free neighbouring nodes or the element. |

## [`Estructuras/Nodos/TNodo.h`](../../FunshiEngineGL/src/Estructuras/Nodos/TNodo.h)

### `class TNodo`

Linked general tree node implementing `Position<E>`: stores the element, the parent node and its own `ListaDE` with pointers to its children. It owns its subtree; it is used by `ArbolEnlazado`.

| Function | Description |
|---|---|
| `TNodo(E element,TNodo<E> * rootDad)` | Creates a node with `element`, with `rootDad` as parent and an empty list of children. |
| `TNodo(E element)` | Creates a root node with `element`, without a parent and with an empty list of children. |
| `~TNodo()` | Extracts and recursively frees each child and then frees the child list; does not free the element. |
| `void setRootDad(TNodo<E> * rootDad)` | Assigns the parent node. |
| `void setElement(E element)` | Replaces the stored element. |
| `ListaDE<TNodo<E> * > * getChilds()` | Returns the node's child list, which is modified from the tree. |
| `TNodo<E> * getRootDad()` | Returns the parent node, or `nullptr` if it is the root. |
| `E getElement() override` | Returns the element stored in the node. |

## [`Estructuras/Ordenadora.h`](../../FunshiEngineGL/src/Estructuras/Ordenadora.h)

### `class Ordenadora`

Ordering criterion interface: declares `ordenBy` to decide whether an element goes before another. It is implemented by `PriorityListaDE`.

| Function | Description |
|---|---|
| `virtual bool ordenBy(E p1,E p2) const = 0` | Pure virtual method that returns `true` if `p1` must go before `p2`. |

## [`Estructuras/Position/Position.h`](../../FunshiEngineGL/src/Estructuras/Position/Position.h)

### `class Position`

Minimal interface of a position in a linked structure: allows reading the stored element. It is implemented by the `DNodo`, `BNodo` and `TNodo` nodes.

| Function | Description |
|---|---|
| `virtual E getElement() = 0` | Pure virtual method that returns the element stored at the position. |

## [`Estructuras/Trees/ArbolesEnlazados/ArbolBinarioEnlazado.h`](../../FunshiEngineGL/src/Estructuras/Trees/ArbolesEnlazados/ArbolBinarioEnlazado.h)

### `class ArbolBinarioEnlazado`

Linked binary tree over `BNodo<E>` nodes that implements the `Tree<E>` interface and adds binary operations (`addLeft`, `addRight`, `leftOf`, `rightOf`, `hasLeft`, `hasRight`) and preorder traversal. It owns the nodes but not the elements.

| Function | Description |
|---|---|
| `BNodo<E> * checkPosition(Position<E> * p)` | Converts a position to `BNodo<E>*`; throws `InvalidPositionException` if the tree is empty or the position is null. |
| `void intentarAgregar(BNodo<E> * dad,BNodo<E> * hijo,bool aLaDerecha,const char * mensaje)` | Attaches `hijo` to the right or left slot of `dad` according to `aLaDerecha`; if the slot is occupied it releases `hijo` and throws `InvalidOperationException` with `mensaje`. |
| `ArbolBinarioEnlazado()` | Creates an empty binary tree. |
| `ArbolBinarioEnlazado(E e)` | Creates a binary tree with a root that contains `e`. |
| `~ArbolBinarioEnlazado()` | Frees the root and, in cascade, all nodes of the tree; does not free the elements. |
| `int tam() const override` | Returns the number of nodes in the tree. |
| `bool isEmpty() const override` | Returns `true` if the tree has no nodes. |
| `Position<E> * rootOfTree() override` | Returns the position of the root; throws `EmptyTreeException` if the tree is empty. |
| `ListaDE<Position<E> * > * childsOf(Position<E> * p) override` | Returns a new list, owned by the caller, with the existing children of `p` (left and then right). |
| `Position<E> * dadOf(Position<E> * p) override` | Returns the position of the parent of `p`; throws `InvalidOperationException` if `p` is the root. |
| `Position<E> * leftOf(Position<E> * p)` | Returns the position of the left child of `p`, or `nullptr` if it has none. |
| `Position<E> * rightOf(Position<E> * p)` | Returns the position of the right child of `p`, or `nullptr` if it has none. |
| `bool hasLeft(Position<E> * p)` | Returns `true` if `p` has a left child. |
| `bool hasRight(Position<E> * p)` | Returns `true` if `p` has a right child. |
| `bool isRoot(Position<E> * p) override` | Returns `true` if `p` is the root of the tree. |
| `bool isInternal(Position<E> * p) override` | Returns `true` if `p` has at least one child. |
| `bool isExternal(Position<E> * p) override` | Returns `true` if `p` has no children (it is a leaf). |
| `Position<E> * createRoot(E e) override` | Creates the root with `e` and returns it; throws `InvalidOperationException` if a root already exists. |
| `Position<E> * addNodeChildOf(Position<E> * p,E e) override` | Adds a child with `e` in the first free slot of `p` (left, then right) and returns it; throws `InvalidOperationException` if `p` already has two children. |
| `Position<E> * addNodeChildAfterOf(Position<E> * dad,Position<E> * plChild,E e) override` | Adds `e` as the right child of `dad` when the reference is its left child. Validation takes `dad` as the reference node (it does not consult `plChild`), so it throws `InvalidPositionException` because `dad` is not the left child of itself. |
| `Position<E> * addNodeChildBeforeOf(Position<E> * dad,Position<E> * prChild,E e) override` | Adds `e` as the left child of `dad` when the reference is its right child. Validation takes `dad` as the reference node (it does not consult `prChild`), so it throws `InvalidPositionException` because `dad` is not the right child of itself. |
| `Position<E> * addLeft(Position<E> * dad,E e)` | Adds a left child with `e` to `dad` and returns it; throws `InvalidOperationException` if the left slot is occupied. |
| `Position<E> * addRight(Position<E> * dad,E e)` | Adds a right child with `e` to `dad` and returns it; throws `InvalidOperationException` if the right slot is occupied. |
| `E deleteRoot() override` | Removes the root only if it is a leaf and returns its element, leaving the tree empty; throws `InvalidOperationException` if the tree is empty or the root has children. |
| `E deleteInternalNode(Position<E> * p) override` | Removes a node with children and returns its element: the left child (or the right one if there is no left) takes its place and, if it had both, the right subtree is hung from the rightmost descendant of the left one. Throws `InvalidOperationException` if `p` is a leaf. |
| `E deleteExternalNode(Position<E> * p) override` | Removes a leaf, detaches it from its parent (or empties the tree if it is the root) and returns its element; throws `InvalidOperationException` if `p` has children. |
| `E deleteNode(Position<E> * p) override` | Removes `p` by delegating to `deleteInternalNode` or `deleteExternalNode` depending on whether it has children, and returns the removed element. |
| `Position<E> * whatIsPositionOf(E e) override` | Searches in preorder for the first node whose element is equal to `e` and returns its position, or `nullptr` if it does not exist, the tree is empty or `e` is null. |
| `virtual void positionToChildOf(Position<E> * dad,Position<E> * pChild)` | Moves `pChild` so that it becomes a child of `dad` in its first free slot: detaches it from its current parent or, if it is the root, promotes its first child to root. Does nothing if it is already a direct child; throws `InvalidOperationException` if `dad` already has two children. |
| `ListaDE<Position<E> * > * preorden()` | Returns a new list, owned by the caller, with the tree's positions in preorder (root, left, right); empty if the tree has no nodes. |
| `void recorridoPreOrden(BNodo<E> * node,ListaDE<Position<E> * > * lista)` | Recursively adds `node` and then its left and right subtrees to `lista`. |
| `Position<E> * busquedaDeElementoPreOrden(BNodo<E> * node,E e)` | Recursively searches in preorder from `node` for the node whose element is equal to `e` and returns its position, or `nullptr` if it does not appear. |

## [`Estructuras/Trees/ArbolesEnlazados/ArbolEnlazado.h`](../../FunshiEngineGL/src/Estructuras/Trees/ArbolesEnlazados/ArbolEnlazado.h)

### `class ArbolEnlazado`

Linked general tree over `TNodo<E>` nodes that implements `Tree<E>`; each node stores its children in order in a `ListaDE`. When a node with children is removed, the first child takes its place and adopts its siblings; it owns the nodes but not the elements.

| Function | Description |
|---|---|
| `TNodo<E> * checkPosition(Position<E> * p)` | Validates a position and converts it to `TNodo<E>*`: throws `InvalidPositionException` if the tree is empty, the position or its element is null, or if a non-root node is not in its parent's child list. |
| `ArbolEnlazado()` | Creates an empty tree. |
| `ArbolEnlazado(E e)` | Creates a tree with a root that contains `e`. |
| `~ArbolEnlazado()` | Frees the root and, recursively, all nodes of the tree; does not free the elements. |
| `int tam() const override` | Returns the number of nodes in the tree. |
| `bool isEmpty() const override` | Returns `true` if the tree has no nodes. |
| `Position<E> * rootOfTree() override` | Returns the position of the root; throws `EmptyTreeException` if the tree is empty. |
| `ListaDE<Position<E> * > * childsOf(Position<E> * p) override` | Returns a new list, owned by the caller, with the positions of the children of `p` in order; throws `InvalidOperationException` if `p` is a leaf. |
| `Position<E> * dadOf(Position<E> * p) override` | Returns the position of the parent of `p`; throws `InvalidOperationException` if `p` is the root. |
| `bool isRoot(Position<E> * p) override` | Returns `true` if `p` is the root of the tree. |
| `bool isInternal(Position<E> * p) override` | Returns `true` if `p` has at least one child. |
| `bool isExternal(Position<E> * p) override` | Returns `true` if `p` has no children. |
| `Position<E> * createRoot(E e) override` | Creates the root with `e` and returns it; throws `InvalidOperationException` if a root already exists. |
| `Position<E> * addNodeChildOf(Position<E> * p,E e) override` | Adds a new child with `e` at the end of the list of children of `p` and returns its position. |
| `Position<E> * addNodeChildAfterOf(Position<E> * dad,Position<E> * plChild,E e) override` | Inserts `e` as a child of `dad` after a reference child. Validation takes `dad` as the reference child (it does not consult `plChild`), so it throws `InvalidPositionException` because `dad` is not a child of itself. |
| `Position<E> * addNodeChildBeforeOf(Position<E> * dad,Position<E> * prChild,E e) override` | Inserts `e` as a child of `dad` before a reference child. Validation takes `dad` as the reference child (it does not consult `prChild`), so it throws `InvalidPositionException` because `dad` is not a child of itself. |
| `E deleteRoot() override` | Removes the root and returns its element: if it has children, the first one becomes the new root and adopts the others; if it is a leaf, the tree becomes empty. Throws `InvalidOperationException` if the tree is empty. |
| `E deleteInternalNode(Position<E> * p) override` | Removes a node with children and returns its element: the first child takes its place in the sibling list (or becomes the root) and adopts the rest of the children. Throws `InvalidOperationException` if `p` is a leaf. |
| `E deleteExternalNode(Position<E> * p) override` | Removes a leaf, removes it from its parent's child list (or empties the tree if it is the root) and returns its element; throws `InvalidOperationException` if `p` has children. |
| `E deleteNode(Position<E> * p) override` | Removes `p` by delegating to `deleteInternalNode` or `deleteExternalNode` depending on whether it has children, and returns the removed element. |
| `Position<E> * whatIsPositionOf(E e) override` | Searches in preorder for the node whose element is equal to `e` and returns its position, or `nullptr` if it does not exist, the tree is empty or `e` is null. |
| `virtual void positionToChildOf(Position<E> * dad,Position<E> * pChild)` | Moves `pChild` to the end of the child list of `dad`, removing it from its current parent; does nothing if `dad` is `pChild` itself or one of its descendants, so as not to form cycles. |
| `template<typename Visitante> void recorrerDescendientesPreorden(Visitante && visitar)` | Walks in preorder the nodes below the root (the root is not visited) and calls `visitar(elementoPadre, elementoHijo)` for each one, with siblings in the order of their child list. It reads the nodes directly: it does not validate each position with `checkPosition`, creates no temporary child lists and uses its own stack instead of recursion. The visitor must not modify the tree. |
| `bool busquedaDePositionPreOrden(TNodo<E> * root,TNodo<E> * e)` | Returns `true` if node `e` is `root` or one of its descendants, traversing the subtree in preorder. |
| `Position<E> * busquedaDeElementoPreOrden(Position<E> * root,E e)` | Recursively searches in preorder from `root` for the node whose element is equal to `e` and returns its position, or `nullptr` if it does not appear. |

### `struct ArbolEnlazado::recorrerDescendientesPreorden::Marco`

Entry of the explicit stack of `recorrerDescendientesPreorden`: the parent node, its list of children and the position of the next child to visit.

## [`Estructuras/Trees/Heap/Heap.h`](../../FunshiEngineGL/src/Estructuras/Trees/Heap/Heap.h)

### `class Heap`

Priority queue (heap) interface over `E`: insertion, query and extraction of the extreme element, size and clearing. `MinHeap` keeps the smallest on top and `MaxHeap` the largest.

| Function | Description |
|---|---|
| `virtual ~Heap() = default` | Default virtual destructor. |
| `virtual bool isEmpty() const = 0` | Pure virtual method that returns `true` if the heap is empty. |
| `virtual int tam() const = 0` | Pure virtual method that returns the number of elements. |
| `virtual void push(E e) = 0` | Pure virtual method that inserts `e` while maintaining the heap property. |
| `virtual E top() const = 0` | Pure virtual method that returns the extreme element without extracting it. |
| `virtual E pop() = 0` | Pure virtual method that extracts and returns the extreme element. |
| `virtual void clear() = 0` | Pure virtual method that removes all elements. |

## [`Estructuras/Trees/Heap/MaxHeap.h`](../../FunshiEngineGL/src/Estructuras/Trees/Heap/MaxHeap.h)

### `class MaxHeap`

Binary max-heap stored in a `std::vector<E>`: the largest element stays at the top. `push` and `pop` cost O(log n) and `top` O(1); elements are compared with `operator<`.

| Function | Description |
|---|---|
| `static int indicePadre(int i)` | Returns the index of the parent of node `i` in the vector, `(i - 1) / 2`. |
| `static int indiceHijoIzq(int i)` | Returns the index of the left child of node `i`, `2 * i + 1`. |
| `static int indiceHijoDer(int i)` | Returns the index of the right child of node `i`, `2 * i + 2`. |
| `void siftUp(int i)` | Sifts up the element at index `i` by swapping it with its parent while the parent is smaller. |
| `void siftDown(int i)` | Sifts down the element at index `i` by swapping it with its larger child while any child is larger than it. |
| `MaxHeap() = default` | Default constructor: creates an empty heap. |
| `bool isEmpty() const override` | Returns `true` if the heap has no elements. |
| `int tam() const override` | Returns the number of elements in the heap. |
| `void push(E e) override` | Appends `e` to the end of the vector and sifts it up to its position. |
| `E top() const override` | Returns the largest element without extracting it; an `assert` requires the heap not to be empty. |
| `E pop() override` | Extracts and returns the largest element: moves the last one to the top and sifts it down until the property is restored; an `assert` requires that it is not empty. |
| `void clear() override` | Removes all elements from the vector. |

## [`Estructuras/Trees/Heap/MinHeap.h`](../../FunshiEngineGL/src/Estructuras/Trees/Heap/MinHeap.h)

### `class MinHeap`

Binary min-heap stored in a `std::vector<E>`: the smallest element stays at the top. `push` and `pop` cost O(log n) and `top` O(1); elements are compared with `operator<`.

| Function | Description |
|---|---|
| `static int indicePadre(int i)` | Returns the index of the parent of node `i` in the vector, `(i - 1) / 2`. |
| `static int indiceHijoIzq(int i)` | Returns the index of the left child of node `i`, `2 * i + 1`. |
| `static int indiceHijoDer(int i)` | Returns the index of the right child of node `i`, `2 * i + 2`. |
| `void siftUp(int i)` | Sifts up the element at index `i` by swapping it with its parent while it is smaller than the parent. |
| `void siftDown(int i)` | Sifts down the element at index `i` by swapping it with its smaller child while any child is smaller than it. |
| `MinHeap() = default` | Default constructor: creates an empty heap. |
| `bool isEmpty() const override` | Returns `true` if the heap has no elements. |
| `int tam() const override` | Returns the number of elements in the heap. |
| `void push(E e) override` | Appends `e` to the end of the vector and sifts it up to its position. |
| `E top() const override` | Returns the smallest element without extracting it; an `assert` requires the heap not to be empty. |
| `E pop() override` | Extracts and returns the smallest element: moves the last one to the top and sifts it down until the property is restored; an `assert` requires that it is not empty. |
| `void clear() override` | Removes all elements from the vector. |

## [`Estructuras/Trees/Tree.h`](../../FunshiEngineGL/src/Estructuras/Trees/Tree.h)

### `class Tree`

Generic tree interface over positions: queries for size, root, children, parent and node type, lookup by element, and insertion and removal of nodes. It is implemented by `ArbolEnlazado` (general tree) and `ArbolBinarioEnlazado`.

| Function | Description |
|---|---|
| `virtual int tam() const = 0` | Pure virtual method that returns the number of nodes. |
| `virtual bool isEmpty() const = 0` | Pure virtual method that returns `true` if the tree is empty. |
| `virtual Position<E> * rootOfTree() = 0` | Pure virtual method that returns the position of the root. |
| `virtual ListaDE<Position<E> * > * childsOf(Position<E> * p) = 0` | Pure virtual method that returns a list with the positions of the children of `p`. |
| `virtual Position<E> * dadOf(Position<E> * p) = 0` | Pure virtual method that returns the position of the parent of `p`. |
| `virtual Position<E> * whatIsPositionOf(E e) = 0` | Pure virtual method that returns the position of the node containing `e`. |
| `virtual bool isRoot(Position<E> * p) = 0` | Pure virtual method that indicates whether `p` is the root. |
| `virtual bool isInternal(Position<E> * p) = 0` | Pure virtual method that indicates whether `p` has children. |
| `virtual bool isExternal(Position<E> * p) = 0` | Pure virtual method that indicates whether `p` is a leaf. |
| `virtual Position<E> * createRoot(E e) = 0` | Pure virtual method that creates the root with `e` and returns its position. |
| `virtual Position<E> * addNodeChildOf(Position<E> * p,E e) = 0` | Pure virtual method that adds a child with `e` to `p` and returns its position. |
| `virtual Position<E> * addNodeChildAfterOf(Position<E> * dad,Position<E> * plChild,E e) = 0` | Pure virtual method that adds a child with `e` to `dad` after the child `plChild`. |
| `virtual Position<E> * addNodeChildBeforeOf(Position<E> * dad,Position<E> * prChild,E e) = 0` | Pure virtual method that adds a child with `e` to `dad` before the child `prChild`. |
| `virtual void positionToChildOf(Position<E> * dad,Position<E> * pChild) = 0` | Pure virtual method that makes `pChild` a child of `dad`. |
| `virtual E deleteRoot() = 0` | Pure virtual method that removes the root and returns its element. |
| `virtual E deleteInternalNode(Position<E> * p) = 0` | Pure virtual method that removes a node with children and returns its element. |
| `virtual E deleteExternalNode(Position<E> * p) = 0` | Pure virtual method that removes a leaf and returns its element. |
| `virtual E deleteNode(Position<E> * p) = 0` | Pure virtual method that removes node `p`, whether leaf or internal, and returns its element. |
