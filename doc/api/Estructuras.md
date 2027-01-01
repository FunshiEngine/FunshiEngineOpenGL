# Referencia de API — Estructuras

**Español** · [English](Estructuras.en.md) · [Português](Estructuras.pt.md) · [Русский](Estructuras.ru.md) · [Deutsch](Estructuras.de.md) · [日本語](Estructuras.ja.md)

Estructuras de datos genéricas basadas en plantillas: listas doblemente enlazadas con centinelas y con prioridad, árboles generales y binarios enlazados, montículos sobre vector y ordenamiento por mezcla. Todas operan sobre la abstracción `Position<E>` y no son dueñas de los elementos que almacenan, solo de sus nodos.

Cada archivo de `FunshiEngineGL/src/` aparece con sus clases, structs, uniones y enums; debajo de cada tipo, una tabla con todas sus funciones miembro. Las funciones que no pertenecen a un tipo (libres, de un namespace o internas del archivo) se listan al final de cada archivo.

## [`Estructuras/Comparable.h`](../../FunshiEngineGL/src/Estructuras/Comparable.h)

### `class Comparable`

Interfaz genérica de comparación: declara `compareTo` para comparar el objeto con otro elemento de tipo `E`.

| Función | Descripción |
|---|---|
| `virtual int compareTo(E * p1) = 0` | Método virtual puro que compara el objeto con el elemento apuntado por `p1` y devuelve un entero que indica el orden relativo. |

## [`Estructuras/ListasEnlazadas/ListasConPrioridad/PriorityListaDE.h`](../../FunshiEngineGL/src/Estructuras/ListasEnlazadas/ListasConPrioridad/PriorityListaDE.h)

### `class PriorityListaDE`

Lista doblemente enlazada que mantiene sus elementos ordenados de menor a mayor distancia a un elemento de referencia. Hereda de `ListaDE<E>` y de `Ordenadora<E>`; `E` debe ser un puntero a un tipo con método `distanciaA`.

| Función | Descripción |
|---|---|
| `PriorityListaDE(E ref)` | Crea la lista vacía y guarda `ref` como elemento de referencia para calcular distancias. |
| `virtual void insertarOrdenado(E e)` | Inserta `e` en orden: recorre la lista y, cada vez que el elemento en mano va antes que el de la posición, los intercambia con `remplace`; al terminar agrega al final el elemento sobrante, que es el de mayor distancia. |
| `bool ordenBy(E p1,E p2) const override` | Devuelve `true` si `p1` está más cerca que `p2` del elemento de referencia según `distanciaA`; devuelve `false` si alguno es nulo. |

## [`Estructuras/ListasEnlazadas/ListasDoblementeEnlazada/ListaDE.h`](../../FunshiEngineGL/src/Estructuras/ListasEnlazadas/ListasDoblementeEnlazada/ListaDE.h)

### `class ListaDE`

Lista doblemente enlazada con nodos centinela de inicio y fin (`DNodo<E>`), que implementa `PositionList<E>`. Es dueña de sus nodos pero no de los elementos; las operaciones con posiciones lanzan `InvalidPositionException`, `EmptyListException` o `InvalidOperationException` ante usos inválidos.

| Función | Descripción |
|---|---|
| `virtual DNodo<E> * checkPosition(Position<E> * p)` | Valida una posición y la convierte en `DNodo<E>*`. Lanza `InvalidPositionException` si la lista está vacía, si la posición es nula o si su elemento es nulo. |
| `ListaDE()` | Crea una lista vacía con los centinelas de inicio y fin enlazados entre sí y tamaño 0. |
| `virtual ~ListaDE()` | Libera todos los nodos de la lista, incluidos los centinelas; no libera los elementos. |
| `bool isEmpty() override` | Devuelve `true` si la lista no tiene elementos. |
| `int tam() override` | Devuelve la cantidad de elementos de la lista. |
| `Position<E> * first() override` | Devuelve la posición del primer elemento; lanza `EmptyListException` si la lista está vacía. |
| `Position<E> * last() override` | Devuelve la posición del último elemento; lanza `EmptyListException` si la lista está vacía. |
| `void addLast(E e) override` | Crea un nodo con `e` y lo enlaza al final, antes del centinela de fin. |
| `void addFirst(E e) override` | Crea un nodo con `e` y lo enlaza al principio, después del centinela de inicio. |
| `void addAfter(Position<E> * pl,E e) override` | Inserta un nuevo nodo con `e` inmediatamente después de la posición `pl`; lanza `InvalidPositionException` si la posición no es válida. |
| `void addBefore(Position<E> * pr,E e) override` | Inserta un nuevo nodo con `e` inmediatamente antes de la posición indicada; lanza `InvalidPositionException` si la posición no es válida. |
| `E remplace(Position<E> * p,E e) override` | Reemplaza el elemento de la posición `p` por `e` y devuelve el elemento anterior. |
| `E remove(Position<E> * p) override` | Desenlaza y libera el nodo de la posición `p` y devuelve su elemento; la posición deja de ser válida después de la llamada. |
| `Position<E> * next(Position<E> * p) override` | Devuelve la posición siguiente a `p`; lanza `InvalidOperationException` si `p` es la última. |
| `Position<E> * prev(Position<E> * p) override` | Devuelve la posición anterior a `p`; lanza `InvalidOperationException` si `p` es la primera. |
| `bool isElement(E p) override` | Recorre la lista y devuelve `true` si algún nodo contiene exactamente el elemento `p` (comparación por igualdad); devuelve `false` si la lista está vacía o `p` es nulo. |
| `Position<E> * whatElementPosition(E p) override` | Devuelve la posición del primer nodo cuyo elemento es igual a `p`, o `nullptr` si no existe, la lista está vacía o `p` es nulo. |
| `void clear() override` | Elimina y libera todos los nodos con elementos, deja enlazados los centinelas y el tamaño en 0; no libera los elementos. |
| `virtual void deleteByElement(E e)` | Elimina el primer nodo cuyo elemento es igual a `e`; no hace nada si no lo encuentra, si la lista está vacía o si `e` es nulo. |
| `void swapPositions(Position<E> * p1,Position<E> * p2) override` | Intercambia de lugar los nodos de `p1` y `p2` reenlazando sus vecinos, tanto si son adyacentes como si no. Lanza `InvalidOperationException` si ambas posiciones son la misma o la lista tiene menos de dos elementos. |

## [`Estructuras/ListasEnlazadas/PositionList.h`](../../FunshiEngineGL/src/Estructuras/ListasEnlazadas/PositionList.h)

### `class PositionList`

Interfaz de lista posicional genérica: consultas de tamaño y pertenencia, acceso al primero y al último, inserción relativa a posiciones, navegación, reemplazo, intercambio y eliminación. `ListaDE<E>` es su implementación.

| Función | Descripción |
|---|---|
| `virtual bool isEmpty() = 0` | Método virtual puro que devuelve `true` si la lista está vacía. |
| `virtual int tam() = 0` | Método virtual puro que devuelve la cantidad de elementos. |
| `virtual bool isElement(E p) = 0` | Método virtual puro que indica si el elemento `p` pertenece a la lista. |
| `virtual Position<E> * whatElementPosition(E p) = 0` | Método virtual puro que devuelve la posición del elemento `p`, o `nullptr` si no está. |
| `virtual Position<E> * first() = 0` | Método virtual puro que devuelve la posición del primer elemento. |
| `virtual Position<E> * last() = 0` | Método virtual puro que devuelve la posición del último elemento. |
| `virtual void addFirst(E e) = 0` | Método virtual puro que inserta `e` al principio de la lista. |
| `virtual void addLast(E e) = 0` | Método virtual puro que inserta `e` al final de la lista. |
| `virtual void addAfter(Position<E> * pl,E e) = 0` | Método virtual puro que inserta `e` después de la posición `pl`. |
| `virtual void addBefore(Position<E> * pr,E e) = 0` | Método virtual puro que inserta `e` antes de la posición indicada. |
| `virtual Position<E> * next(Position<E> * p) = 0` | Método virtual puro que devuelve la posición siguiente a `p`. |
| `virtual Position<E> * prev(Position<E> * p) = 0` | Método virtual puro que devuelve la posición anterior a `p`. |
| `virtual E remove(Position<E> * p) = 0` | Método virtual puro que elimina la posición `p` y devuelve su elemento. |
| `virtual E remplace(Position<E> * p,E e) = 0` | Método virtual puro que reemplaza el elemento de `p` por `e` y devuelve el anterior. |
| `virtual void swapPositions(Position<E> * p1,Position<E> * p2) = 0` | Método virtual puro que intercambia de lugar las posiciones `p1` y `p2`. |
| `virtual void clear() = 0` | Método virtual puro que elimina todos los elementos de la lista. |
| `virtual void deleteByElement(E e) = 0` | Método virtual puro que elimina el elemento `e` de la lista. |

## [`Estructuras/MetodosDeOrdenamiento/ListMergeSort.h`](../../FunshiEngineGL/src/Estructuras/MetodosDeOrdenamiento/ListMergeSort.h)

### `class ListMergeSort`

Ordenamiento por mezcla (merge sort) en O(n log n) que ordena en el lugar una `ListaDE<E>`. Mueve los elementos entre listas auxiliares con la interfaz pública de la lista, sin copiarlos; `Cmp` decide si un elemento va antes que otro (por defecto `std::less<E>`).

| Función | Descripción |
|---|---|
| `static void split(ListaDE<E> & lista,ListaDE<E> & izq,ListaDE<E> & der)` | Vacía `lista` repartiendo sus elementos en orden: la primera mitad pasa a `izq` y el resto a `der`. |
| `static void merge(ListaDE<E> & destino,ListaDE<E> & izq,ListaDE<E> & der,const Cmp & cmp)` | Fusiona dos listas ordenadas en `destino`: toma el primero de `izq` si `cmp` indica que va antes que el primero de `der`, y si no el de `der`; al final agrega los restantes. |
| `static void ordenar(ListaDE<E> & lista,const Cmp & cmp)` | Ordena recursivamente la lista: si tiene más de un elemento la divide en dos mitades, ordena cada una y las fusiona de nuevo en `lista`. |
| `static void sort(ListaDE<E> & lista,Cmp cmp=Cmp{})` | Punto de entrada público: ordena `lista` en el lugar según el comparador `cmp`. |

## [`Estructuras/Nodos/BNodo.h`](../../FunshiEngineGL/src/Estructuras/Nodos/BNodo.h)

### `class BNodo`

Nodo de árbol binario enlazado que implementa `Position<E>`: guarda el elemento y punteros al hijo izquierdo, al derecho y al padre. Es dueño de su subárbol; lo usa `ArbolBinarioEnlazado`.

| Función | Descripción |
|---|---|
| `BNodo(E elem)` | Crea un nodo con el elemento `elem`, sin hijos ni padre. |
| `BNodo(E elem,BNodo<E> * padre)` | Crea un nodo con el elemento `elem`, sin hijos, con `padre` como nodo padre. |
| `E getElement() override` | Devuelve el elemento almacenado en el nodo. |
| `void setElement(E e)` | Reemplaza el elemento almacenado por `e`. |
| `BNodo<E> * getLeft()` | Devuelve el hijo izquierdo, o `nullptr` si no tiene. |
| `BNodo<E> * getRight()` | Devuelve el hijo derecho, o `nullptr` si no tiene. |
| `BNodo<E> * getDad()` | Devuelve el nodo padre, o `nullptr` si es raíz. |
| `void setLeft(BNodo<E> * l)` | Asigna `l` como hijo izquierdo. |
| `void setRight(BNodo<E> * r)` | Asigna `r` como hijo derecho. |
| `void setDad(BNodo<E> * d)` | Asigna `d` como nodo padre. |
| `~BNodo()` | Libera recursivamente los hijos izquierdo y derecho, y con ellos el subárbol completo; no libera el elemento. |

## [`Estructuras/Nodos/DNodo.h`](../../FunshiEngineGL/src/Estructuras/Nodos/DNodo.h)

### `class DNodo`

Nodo de lista doblemente enlazada que implementa `Position<E>`: guarda el elemento y punteros al nodo anterior (`left`) y siguiente (`right`). Lo usa `ListaDE` para sus elementos y centinelas.

| Función | Descripción |
|---|---|
| `DNodo(E elem)` | Crea un nodo con el elemento `elem` y los enlaces anterior y siguiente en `nullptr`. |
| `E getElement() override` | Devuelve el elemento almacenado en el nodo. |
| `void setElement(E element)` | Reemplaza el elemento almacenado. |
| `DNodo<E> * getLeft()` | Devuelve el nodo anterior. |
| `DNodo<E> * getRight()` | Devuelve el nodo siguiente. |
| `void setLeft(DNodo<E> * l)` | Asigna `l` como nodo anterior. |
| `void setRight(DNodo<E> * r)` | Asigna `r` como nodo siguiente. |
| `~DNodo()` | Destructor vacío: no libera nodos vecinos ni el elemento. |

## [`Estructuras/Nodos/TNodo.h`](../../FunshiEngineGL/src/Estructuras/Nodos/TNodo.h)

### `class TNodo`

Nodo de árbol general enlazado que implementa `Position<E>`: guarda el elemento, el nodo padre y una `ListaDE` propia con punteros a sus hijos. Es dueño de su subárbol; lo usa `ArbolEnlazado`.

| Función | Descripción |
|---|---|
| `TNodo(E element,TNodo<E> * rootDad)` | Crea un nodo con `element`, con `rootDad` como padre y una lista de hijos vacía. |
| `TNodo(E element)` | Crea un nodo raíz con `element`, sin padre y con una lista de hijos vacía. |
| `~TNodo()` | Extrae y libera recursivamente cada hijo y luego libera la lista de hijos; no libera el elemento. |
| `void setRootDad(TNodo<E> * rootDad)` | Asigna el nodo padre. |
| `void setElement(E element)` | Reemplaza el elemento almacenado. |
| `ListaDE<TNodo<E> * > * getChilds()` | Devuelve la lista de hijos del nodo, que se modifica desde el árbol. |
| `TNodo<E> * getRootDad()` | Devuelve el nodo padre, o `nullptr` si es raíz. |
| `E getElement() override` | Devuelve el elemento almacenado en el nodo. |

## [`Estructuras/Ordenadora.h`](../../FunshiEngineGL/src/Estructuras/Ordenadora.h)

### `class Ordenadora`

Interfaz de criterio de orden: declara `ordenBy` para decidir si un elemento va antes que otro. La implementa `PriorityListaDE`.

| Función | Descripción |
|---|---|
| `virtual bool ordenBy(E p1,E p2) const = 0` | Método virtual puro que devuelve `true` si `p1` debe ir antes que `p2`. |

## [`Estructuras/Position/Position.h`](../../FunshiEngineGL/src/Estructuras/Position/Position.h)

### `class Position`

Interfaz mínima de posición en una estructura enlazada: permite leer el elemento almacenado. La implementan los nodos `DNodo`, `BNodo` y `TNodo`.

| Función | Descripción |
|---|---|
| `virtual E getElement() = 0` | Método virtual puro que devuelve el elemento almacenado en la posición. |

## [`Estructuras/Trees/ArbolesEnlazados/ArbolBinarioEnlazado.h`](../../FunshiEngineGL/src/Estructuras/Trees/ArbolesEnlazados/ArbolBinarioEnlazado.h)

### `class ArbolBinarioEnlazado`

Árbol binario enlazado sobre nodos `BNodo<E>` que implementa la interfaz `Tree<E>` y agrega operaciones binarias (`addLeft`, `addRight`, `leftOf`, `rightOf`, `hasLeft`, `hasRight`) y recorrido en preorden. Es dueño de los nodos pero no de los elementos.

| Función | Descripción |
|---|---|
| `BNodo<E> * checkPosition(Position<E> * p)` | Convierte una posición en `BNodo<E>*`; lanza `InvalidPositionException` si el árbol está vacío o la posición es nula. |
| `void intentarAgregar(BNodo<E> * dad,BNodo<E> * hijo,bool aLaDerecha,const char * mensaje)` | Engancha `hijo` en la ranura derecha o izquierda de `dad` según `aLaDerecha`; si la ranura está ocupada libera `hijo` y lanza `InvalidOperationException` con `mensaje`. |
| `ArbolBinarioEnlazado()` | Crea un árbol binario vacío. |
| `ArbolBinarioEnlazado(E e)` | Crea un árbol binario con una raíz que contiene `e`. |
| `~ArbolBinarioEnlazado()` | Libera la raíz y, en cascada, todos los nodos del árbol; no libera los elementos. |
| `int tam() const override` | Devuelve la cantidad de nodos del árbol. |
| `bool isEmpty() const override` | Devuelve `true` si el árbol no tiene nodos. |
| `Position<E> * rootOfTree() override` | Devuelve la posición de la raíz; lanza `EmptyTreeException` si el árbol está vacío. |
| `ListaDE<Position<E> * > * childsOf(Position<E> * p) override` | Devuelve una nueva lista, propiedad del llamador, con los hijos existentes de `p` (izquierdo y luego derecho). |
| `Position<E> * dadOf(Position<E> * p) override` | Devuelve la posición del padre de `p`; lanza `InvalidOperationException` si `p` es la raíz. |
| `Position<E> * leftOf(Position<E> * p)` | Devuelve la posición del hijo izquierdo de `p`, o `nullptr` si no tiene. |
| `Position<E> * rightOf(Position<E> * p)` | Devuelve la posición del hijo derecho de `p`, o `nullptr` si no tiene. |
| `bool hasLeft(Position<E> * p)` | Devuelve `true` si `p` tiene hijo izquierdo. |
| `bool hasRight(Position<E> * p)` | Devuelve `true` si `p` tiene hijo derecho. |
| `bool isRoot(Position<E> * p) override` | Devuelve `true` si `p` es la raíz del árbol. |
| `bool isInternal(Position<E> * p) override` | Devuelve `true` si `p` tiene al menos un hijo. |
| `bool isExternal(Position<E> * p) override` | Devuelve `true` si `p` no tiene hijos (es una hoja). |
| `Position<E> * createRoot(E e) override` | Crea la raíz con `e` y la devuelve; lanza `InvalidOperationException` si ya existe una raíz. |
| `Position<E> * addNodeChildOf(Position<E> * p,E e) override` | Agrega un hijo con `e` en la primera ranura libre de `p` (izquierda y luego derecha) y lo devuelve; lanza `InvalidOperationException` si `p` ya tiene dos hijos. |
| `Position<E> * addNodeChildAfterOf(Position<E> * dad,Position<E> * plChild,E e) override` | Agrega `e` como hijo derecho de `dad` cuando la referencia es su hijo izquierdo. La validación toma `dad` como nodo de referencia (no consulta `plChild`), por lo que lanza `InvalidPositionException` al no ser `dad` hijo izquierdo de sí mismo. |
| `Position<E> * addNodeChildBeforeOf(Position<E> * dad,Position<E> * prChild,E e) override` | Agrega `e` como hijo izquierdo de `dad` cuando la referencia es su hijo derecho. La validación toma `dad` como nodo de referencia (no consulta `prChild`), por lo que lanza `InvalidPositionException` al no ser `dad` hijo derecho de sí mismo. |
| `Position<E> * addLeft(Position<E> * dad,E e)` | Agrega un hijo izquierdo con `e` a `dad` y lo devuelve; lanza `InvalidOperationException` si la ranura izquierda está ocupada. |
| `Position<E> * addRight(Position<E> * dad,E e)` | Agrega un hijo derecho con `e` a `dad` y lo devuelve; lanza `InvalidOperationException` si la ranura derecha está ocupada. |
| `E deleteRoot() override` | Elimina la raíz solo si es hoja y devuelve su elemento, dejando el árbol vacío; lanza `InvalidOperationException` si el árbol está vacío o la raíz tiene hijos. |
| `E deleteInternalNode(Position<E> * p) override` | Elimina un nodo con hijos y devuelve su elemento: el hijo izquierdo (o el derecho si no hay izquierdo) ocupa su lugar y, si tenía ambos, el subárbol derecho se cuelga del descendiente más a la derecha del izquierdo. Lanza `InvalidOperationException` si `p` es una hoja. |
| `E deleteExternalNode(Position<E> * p) override` | Elimina una hoja, la desengancha de su padre (o vacía el árbol si es la raíz) y devuelve su elemento; lanza `InvalidOperationException` si `p` tiene hijos. |
| `E deleteNode(Position<E> * p) override` | Elimina `p` delegando en `deleteInternalNode` o `deleteExternalNode` según tenga hijos o no, y devuelve el elemento eliminado. |
| `Position<E> * whatIsPositionOf(E e) override` | Busca en preorden el primer nodo cuyo elemento es igual a `e` y devuelve su posición, o `nullptr` si no existe, el árbol está vacío o `e` es nulo. |
| `virtual void positionToChildOf(Position<E> * dad,Position<E> * pChild)` | Mueve `pChild` para que sea hijo de `dad` en su primera ranura libre: lo desengancha de su padre actual o, si es la raíz, promueve su primer hijo a raíz. No hace nada si ya es hijo directo; lanza `InvalidOperationException` si `dad` ya tiene dos hijos. |
| `ListaDE<Position<E> * > * preorden()` | Devuelve una nueva lista, propiedad del llamador, con las posiciones del árbol en preorden (raíz, izquierda, derecha); vacía si el árbol no tiene nodos. |
| `void recorridoPreOrden(BNodo<E> * node,ListaDE<Position<E> * > * lista)` | Agrega recursivamente `node` y luego sus subárboles izquierdo y derecho a `lista`. |
| `Position<E> * busquedaDeElementoPreOrden(BNodo<E> * node,E e)` | Busca recursivamente en preorden desde `node` el nodo cuyo elemento es igual a `e` y devuelve su posición, o `nullptr` si no aparece. |

## [`Estructuras/Trees/ArbolesEnlazados/ArbolEnlazado.h`](../../FunshiEngineGL/src/Estructuras/Trees/ArbolesEnlazados/ArbolEnlazado.h)

### `class ArbolEnlazado`

Árbol general enlazado sobre nodos `TNodo<E>` que implementa `Tree<E>`; cada nodo guarda sus hijos ordenados en una `ListaDE`. Al eliminar un nodo con hijos, el primer hijo ocupa su lugar y adopta a sus hermanos; es dueño de los nodos pero no de los elementos.

| Función | Descripción |
|---|---|
| `TNodo<E> * checkPosition(Position<E> * p)` | Valida una posición y la convierte en `TNodo<E>*`: lanza `InvalidPositionException` si el árbol está vacío, la posición o su elemento son nulos, o si un nodo que no es raíz no figura en la lista de hijos de su padre. |
| `ArbolEnlazado()` | Crea un árbol vacío. |
| `ArbolEnlazado(E e)` | Crea un árbol con una raíz que contiene `e`. |
| `~ArbolEnlazado()` | Libera la raíz y, recursivamente, todos los nodos del árbol; no libera los elementos. |
| `int tam() const override` | Devuelve la cantidad de nodos del árbol. |
| `bool isEmpty() const override` | Devuelve `true` si el árbol no tiene nodos. |
| `Position<E> * rootOfTree() override` | Devuelve la posición de la raíz; lanza `EmptyTreeException` si el árbol está vacío. |
| `ListaDE<Position<E> * > * childsOf(Position<E> * p) override` | Devuelve una nueva lista, propiedad del llamador, con las posiciones de los hijos de `p` en orden; lanza `InvalidOperationException` si `p` es una hoja. |
| `Position<E> * dadOf(Position<E> * p) override` | Devuelve la posición del padre de `p`; lanza `InvalidOperationException` si `p` es la raíz. |
| `bool isRoot(Position<E> * p) override` | Devuelve `true` si `p` es la raíz del árbol. |
| `bool isInternal(Position<E> * p) override` | Devuelve `true` si `p` tiene al menos un hijo. |
| `bool isExternal(Position<E> * p) override` | Devuelve `true` si `p` no tiene hijos. |
| `Position<E> * createRoot(E e) override` | Crea la raíz con `e` y la devuelve; lanza `InvalidOperationException` si ya existe una raíz. |
| `Position<E> * addNodeChildOf(Position<E> * p,E e) override` | Agrega un nuevo hijo con `e` al final de la lista de hijos de `p` y devuelve su posición. |
| `Position<E> * addNodeChildAfterOf(Position<E> * dad,Position<E> * plChild,E e) override` | Inserta `e` como hijo de `dad` a continuación de un hijo de referencia. La validación toma `dad` como hijo de referencia (no consulta `plChild`), por lo que lanza `InvalidPositionException` al no ser `dad` hijo de sí mismo. |
| `Position<E> * addNodeChildBeforeOf(Position<E> * dad,Position<E> * prChild,E e) override` | Inserta `e` como hijo de `dad` antes de un hijo de referencia. La validación toma `dad` como hijo de referencia (no consulta `prChild`), por lo que lanza `InvalidPositionException` al no ser `dad` hijo de sí mismo. |
| `E deleteRoot() override` | Elimina la raíz y devuelve su elemento: si tiene hijos, el primero pasa a ser la nueva raíz y adopta a los demás; si es hoja, el árbol queda vacío. Lanza `InvalidOperationException` si el árbol está vacío. |
| `E deleteInternalNode(Position<E> * p) override` | Elimina un nodo con hijos y devuelve su elemento: el primer hijo ocupa su lugar en la lista de hermanos (o pasa a ser raíz) y adopta al resto de los hijos. Lanza `InvalidOperationException` si `p` es una hoja. |
| `E deleteExternalNode(Position<E> * p) override` | Elimina una hoja, la quita de la lista de hijos de su padre (o vacía el árbol si es la raíz) y devuelve su elemento; lanza `InvalidOperationException` si `p` tiene hijos. |
| `E deleteNode(Position<E> * p) override` | Elimina `p` delegando en `deleteInternalNode` o `deleteExternalNode` según tenga hijos o no, y devuelve el elemento eliminado. |
| `Position<E> * whatIsPositionOf(E e) override` | Busca en preorden el nodo cuyo elemento es igual a `e` y devuelve su posición, o `nullptr` si no existe, el árbol está vacío o `e` es nulo. |
| `virtual void positionToChildOf(Position<E> * dad,Position<E> * pChild)` | Mueve `pChild` al final de la lista de hijos de `dad`, quitándolo de su padre actual; no hace nada si `dad` es el propio `pChild` o un descendiente suyo, para no formar ciclos. |
| `template<typename Visitante> void recorrerDescendientesPreorden(Visitante && visitar)` | Recorre en preorden los nodos debajo de la raíz (la raíz no se visita) y llama a `visitar(elementoPadre, elementoHijo)` por cada uno, con los hermanos en el orden de su lista de hijos. Lee los nodos directamente: no valida cada posición con `checkPosition`, no crea listas de hijos temporales y usa una pila propia en lugar de recursión. El visitante no debe modificar el árbol. |
| `bool busquedaDePositionPreOrden(TNodo<E> * root,TNodo<E> * e)` | Devuelve `true` si el nodo `e` es `root` o un descendiente suyo, recorriendo el subárbol en preorden. |
| `Position<E> * busquedaDeElementoPreOrden(Position<E> * root,E e)` | Busca recursivamente en preorden desde `root` el nodo cuyo elemento es igual a `e` y devuelve su posición, o `nullptr` si no aparece. |

### `struct ArbolEnlazado::recorrerDescendientesPreorden::Marco`

Elemento de la pila explícita de `recorrerDescendientesPreorden`: el nodo padre, la lista de sus hijos y la posición del próximo hijo por visitar.

## [`Estructuras/Trees/Heap/Heap.h`](../../FunshiEngineGL/src/Estructuras/Trees/Heap/Heap.h)

### `class Heap`

Interfaz de cola de prioridad (montículo) sobre `E`: inserción, consulta y extracción del extremo, tamaño y vaciado. `MinHeap` deja arriba el menor y `MaxHeap` el mayor.

| Función | Descripción |
|---|---|
| `virtual ~Heap() = default` | Destructor virtual por defecto. |
| `virtual bool isEmpty() const = 0` | Método virtual puro que devuelve `true` si el montículo está vacío. |
| `virtual int tam() const = 0` | Método virtual puro que devuelve la cantidad de elementos. |
| `virtual void push(E e) = 0` | Método virtual puro que inserta `e` manteniendo la propiedad del montículo. |
| `virtual E top() const = 0` | Método virtual puro que devuelve el elemento extremo sin extraerlo. |
| `virtual E pop() = 0` | Método virtual puro que extrae y devuelve el elemento extremo. |
| `virtual void clear() = 0` | Método virtual puro que elimina todos los elementos. |

## [`Estructuras/Trees/Heap/MaxHeap.h`](../../FunshiEngineGL/src/Estructuras/Trees/Heap/MaxHeap.h)

### `class MaxHeap`

Montículo binario de máximos almacenado en un `std::vector<E>`: el mayor elemento queda en la cima. `push` y `pop` cuestan O(log n) y `top` O(1); los elementos se comparan con `operator<`.

| Función | Descripción |
|---|---|
| `static int indicePadre(int i)` | Devuelve el índice del padre del nodo `i` en el vector, `(i - 1) / 2`. |
| `static int indiceHijoIzq(int i)` | Devuelve el índice del hijo izquierdo del nodo `i`, `2 * i + 1`. |
| `static int indiceHijoDer(int i)` | Devuelve el índice del hijo derecho del nodo `i`, `2 * i + 2`. |
| `void siftUp(int i)` | Sube el elemento del índice `i` intercambiándolo con su padre mientras el padre sea menor. |
| `void siftDown(int i)` | Baja el elemento del índice `i` intercambiándolo con su hijo mayor mientras algún hijo sea mayor que él. |
| `MaxHeap() = default` | Constructor por defecto: crea un montículo vacío. |
| `bool isEmpty() const override` | Devuelve `true` si el montículo no tiene elementos. |
| `int tam() const override` | Devuelve la cantidad de elementos del montículo. |
| `void push(E e) override` | Agrega `e` al final del vector y lo sube hasta su posición. |
| `E top() const override` | Devuelve el mayor elemento sin extraerlo; un `assert` exige que el montículo no esté vacío. |
| `E pop() override` | Extrae y devuelve el mayor elemento: mueve el último a la cima y lo baja hasta restaurar la propiedad; un `assert` exige que no esté vacío. |
| `void clear() override` | Elimina todos los elementos del vector. |

## [`Estructuras/Trees/Heap/MinHeap.h`](../../FunshiEngineGL/src/Estructuras/Trees/Heap/MinHeap.h)

### `class MinHeap`

Montículo binario de mínimos almacenado en un `std::vector<E>`: el menor elemento queda en la cima. `push` y `pop` cuestan O(log n) y `top` O(1); los elementos se comparan con `operator<`.

| Función | Descripción |
|---|---|
| `static int indicePadre(int i)` | Devuelve el índice del padre del nodo `i` en el vector, `(i - 1) / 2`. |
| `static int indiceHijoIzq(int i)` | Devuelve el índice del hijo izquierdo del nodo `i`, `2 * i + 1`. |
| `static int indiceHijoDer(int i)` | Devuelve el índice del hijo derecho del nodo `i`, `2 * i + 2`. |
| `void siftUp(int i)` | Sube el elemento del índice `i` intercambiándolo con su padre mientras sea menor que él. |
| `void siftDown(int i)` | Baja el elemento del índice `i` intercambiándolo con su hijo menor mientras algún hijo sea menor que él. |
| `MinHeap() = default` | Constructor por defecto: crea un montículo vacío. |
| `bool isEmpty() const override` | Devuelve `true` si el montículo no tiene elementos. |
| `int tam() const override` | Devuelve la cantidad de elementos del montículo. |
| `void push(E e) override` | Agrega `e` al final del vector y lo sube hasta su posición. |
| `E top() const override` | Devuelve el menor elemento sin extraerlo; un `assert` exige que el montículo no esté vacío. |
| `E pop() override` | Extrae y devuelve el menor elemento: mueve el último a la cima y lo baja hasta restaurar la propiedad; un `assert` exige que no esté vacío. |
| `void clear() override` | Elimina todos los elementos del vector. |

## [`Estructuras/Trees/Tree.h`](../../FunshiEngineGL/src/Estructuras/Trees/Tree.h)

### `class Tree`

Interfaz genérica de árbol sobre posiciones: consultas de tamaño, raíz, hijos, padre y tipo de nodo, búsqueda por elemento, inserción y eliminación de nodos. La implementan `ArbolEnlazado` (árbol general) y `ArbolBinarioEnlazado`.

| Función | Descripción |
|---|---|
| `virtual int tam() const = 0` | Método virtual puro que devuelve la cantidad de nodos. |
| `virtual bool isEmpty() const = 0` | Método virtual puro que devuelve `true` si el árbol está vacío. |
| `virtual Position<E> * rootOfTree() = 0` | Método virtual puro que devuelve la posición de la raíz. |
| `virtual ListaDE<Position<E> * > * childsOf(Position<E> * p) = 0` | Método virtual puro que devuelve una lista con las posiciones de los hijos de `p`. |
| `virtual Position<E> * dadOf(Position<E> * p) = 0` | Método virtual puro que devuelve la posición del padre de `p`. |
| `virtual Position<E> * whatIsPositionOf(E e) = 0` | Método virtual puro que devuelve la posición del nodo que contiene `e`. |
| `virtual bool isRoot(Position<E> * p) = 0` | Método virtual puro que indica si `p` es la raíz. |
| `virtual bool isInternal(Position<E> * p) = 0` | Método virtual puro que indica si `p` tiene hijos. |
| `virtual bool isExternal(Position<E> * p) = 0` | Método virtual puro que indica si `p` es una hoja. |
| `virtual Position<E> * createRoot(E e) = 0` | Método virtual puro que crea la raíz con `e` y devuelve su posición. |
| `virtual Position<E> * addNodeChildOf(Position<E> * p,E e) = 0` | Método virtual puro que agrega un hijo con `e` a `p` y devuelve su posición. |
| `virtual Position<E> * addNodeChildAfterOf(Position<E> * dad,Position<E> * plChild,E e) = 0` | Método virtual puro que agrega un hijo con `e` a `dad` después del hijo `plChild`. |
| `virtual Position<E> * addNodeChildBeforeOf(Position<E> * dad,Position<E> * prChild,E e) = 0` | Método virtual puro que agrega un hijo con `e` a `dad` antes del hijo `prChild`. |
| `virtual void positionToChildOf(Position<E> * dad,Position<E> * pChild) = 0` | Método virtual puro que convierte `pChild` en hijo de `dad`. |
| `virtual E deleteRoot() = 0` | Método virtual puro que elimina la raíz y devuelve su elemento. |
| `virtual E deleteInternalNode(Position<E> * p) = 0` | Método virtual puro que elimina un nodo con hijos y devuelve su elemento. |
| `virtual E deleteExternalNode(Position<E> * p) = 0` | Método virtual puro que elimina una hoja y devuelve su elemento. |
| `virtual E deleteNode(Position<E> * p) = 0` | Método virtual puro que elimina el nodo `p`, sea hoja o interno, y devuelve su elemento. |
