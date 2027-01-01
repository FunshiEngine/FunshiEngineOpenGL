# Referência da API — Estructuras

[Español](Estructuras.md) · [English](Estructuras.en.md) · **Português** · [Русский](Estructuras.ru.md) · [Deutsch](Estructuras.de.md) · [日本語](Estructuras.ja.md)

Estruturas de dados genéricas baseadas em templates: listas duplamente encadeadas com sentinelas e com prioridade, árvores gerais e binárias encadeadas, heaps sobre vetor e ordenação por mesclagem (merge sort). Todas operam sobre a abstração `Position<E>` e não são donas dos elementos que armazenam, apenas de seus nós.

Cada arquivo de `FunshiEngineGL/src/` aparece com suas classes, structs, uniões e enums; abaixo de cada tipo, uma tabela com todas as suas funções membro. As funções que não pertencem a um tipo (livres, de um namespace ou internas do arquivo) são listadas no final de cada arquivo.

## [`Estructuras/Comparable.h`](../../FunshiEngineGL/src/Estructuras/Comparable.h)

### `class Comparable`

Interface genérica de comparação: declara `compareTo` para comparar o objeto com outro elemento do tipo `E`.

| Função | Descrição |
|---|---|
| `virtual int compareTo(E * p1) = 0` | Método virtual puro que compara o objeto com o elemento apontado por `p1` e retorna um inteiro que indica a ordem relativa. |

## [`Estructuras/ListasEnlazadas/ListasConPrioridad/PriorityListaDE.h`](../../FunshiEngineGL/src/Estructuras/ListasEnlazadas/ListasConPrioridad/PriorityListaDE.h)

### `class PriorityListaDE`

Lista duplamente encadeada que mantém seus elementos ordenados da menor para a maior distância até um elemento de referência. Herda de `ListaDE<E>` e de `Ordenadora<E>`; `E` deve ser um ponteiro para um tipo com método `distanciaA`.

| Função | Descrição |
|---|---|
| `PriorityListaDE(E ref)` | Cria a lista vazia e guarda `ref` como elemento de referência para calcular distâncias. |
| `virtual void insertarOrdenado(E e)` | Insere `e` em ordem: percorre a lista e, cada vez que o elemento em mãos vem antes do da posição, troca-os com `remplace`; ao terminar, adiciona no final o elemento restante, que é o de maior distância. |
| `bool ordenBy(E p1,E p2) const override` | Retorna `true` se `p1` se encontra mais perto do elemento de referência que `p2` de acordo com `distanciaA`; retorna `false` se algum for nulo. |

## [`Estructuras/ListasEnlazadas/ListasDoblementeEnlazada/ListaDE.h`](../../FunshiEngineGL/src/Estructuras/ListasEnlazadas/ListasDoblementeEnlazada/ListaDE.h)

### `class ListaDE`

Lista duplamente encadeada com nós sentinela de início e fim (`DNodo<E>`), que implementa `PositionList<E>`. É dona de seus nós, mas não dos elementos; as operações com posições lançam `InvalidPositionException`, `EmptyListException` ou `InvalidOperationException` diante de usos inválidos.

| Função | Descrição |
|---|---|
| `virtual DNodo<E> * checkPosition(Position<E> * p)` | Valida uma posição e a converte em `DNodo<E>*`. Lança `InvalidPositionException` se a lista estiver vazia, se a posição for nula ou se seu elemento for nulo. |
| `ListaDE()` | Cria uma lista vazia com as sentinelas de início e fim ligadas entre si e tamanho 0. |
| `virtual ~ListaDE()` | Libera todos os nós da lista, incluindo as sentinelas; não libera os elementos. |
| `bool isEmpty() override` | Retorna `true` se a lista não tem elementos. |
| `int tam() override` | Retorna a quantidade de elementos da lista. |
| `Position<E> * first() override` | Retorna a posição do primeiro elemento; lança `EmptyListException` se a lista estiver vazia. |
| `Position<E> * last() override` | Retorna a posição do último elemento; lança `EmptyListException` se a lista for vazia. |
| `void addLast(E e) override` | Cria um nó com `e` e o liga ao final, antes da sentinela de fim. |
| `void addFirst(E e) override` | Cria um nó com `e` e o liga ao início, após a sentinela de início. |
| `void addAfter(Position<E> * pl,E e) override` | Insere um novo nó com `e` imediatamente após a posição `pl`; lança `InvalidPositionException` se a posição não for válida. |
| `void addBefore(Position<E> * pr,E e) override` | Insere um novo nó com `e` imediatamente antes da posição indicada; lança `InvalidPositionException` se a posição não for válida. |
| `E remplace(Position<E> * p,E e) override` | Substitui o elemento da posição `p` por `e` e retorna o elemento anterior. |
| `E remove(Position<E> * p) override` | Desvincula e libera o nó da posição `p` e retorna seu elemento; a posição deixa de ser válida após a chamada. |
| `Position<E> * next(Position<E> * p) override` | Retorna a posição seguinte a `p`; lança `InvalidOperationException` se `p` for a última. |
| `Position<E> * prev(Position<E> * p) override` | Retorna a posição anterior a `p`; lança `InvalidOperationException` se `p` for a primeira. |
| `bool isElement(E p) override` | Percorre a lista e retorna `true` se algum nó contém exatamente o elemento `p` (comparação por igualdade); retorna `false` se a lista for vazia ou `p` for nulo. |
| `Position<E> * whatElementPosition(E p) override` | Retorna a posição do primeiro nó cujo elemento é igual a `p`, ou `nullptr` se não existir, se a lista estiver vazia ou se `p` for nulo. |
| `void clear() override` | Remove e libera todos os nós com elementos, deixa as sentinelas encadeadas e o tamanho em 0; não libera os elementos. |
| `virtual void deleteByElement(E e)` | Remove o primeiro nó cujo elemento seja igual a `e`; não faz nada se não o encontrar, se a lista estiver vazia ou se `e` for nulo. |
| `void swapPositions(Position<E> * p1,Position<E> * p2) override` | Troca de lugar os nós de `p1` e `p2` religando seus vizinhos, sejam eles adjacentes ou não. Lança `InvalidOperationException` se ambas as posições forem a mesma ou se a lista tiver menos de dois elementos. |

## [`Estructuras/ListasEnlazadas/PositionList.h`](../../FunshiEngineGL/src/Estructuras/ListasEnlazadas/PositionList.h)

### `class PositionList`

Interface de lista posicional genérica: consultas de tamanho e pertencimento, acesso ao primeiro e ao último, inserção relativa a posições, navegação, substituição, troca e remoção. `ListaDE<E>` é sua implementação.

| Função | Descrição |
|---|---|
| `virtual bool isEmpty() = 0` | Método virtual puro que retorna `true` se a lista for vazia. |
| `virtual int tam() = 0` | Método virtual puro que retorna a quantidade de elementos. |
| `virtual bool isElement(E p) = 0` | Método virtual puro que indica se o elemento `p` pertence à lista. |
| `virtual Position<E> * whatElementPosition(E p) = 0` | Método virtual puro que retorna a posição do elemento `p`, ou `nullptr` se ele não constar. |
| `virtual Position<E> * first() = 0` | Método virtual puro que retorna a posição do primeiro elemento. |
| `virtual Position<E> * last() = 0` | Método virtual puro que retorna a posição do último elemento. |
| `virtual void addFirst(E e) = 0` | Método virtual puro que insere `e` no início da lista. |
| `virtual void addLast(E e) = 0` | Método virtual puro que insere `e` no final da lista. |
| `virtual void addAfter(Position<E> * pl,E e) = 0` | Método virtual puro que insere `e` após a posição `pl`. |
| `virtual void addBefore(Position<E> * pr,E e) = 0` | Método virtual puro que insere `e` antes da posição indicada. |
| `virtual Position<E> * next(Position<E> * p) = 0` | Método virtual puro que retorna a posição seguinte a `p`. |
| `virtual Position<E> * prev(Position<E> * p) = 0` | Método virtual puro que retorna a posição anterior a `p`. |
| `virtual E remove(Position<E> * p) = 0` | Método virtual puro que remove a posição `p` e retorna seu elemento. |
| `virtual E remplace(Position<E> * p,E e) = 0` | Método virtual puro que substitui o elemento de `p` por `e` e retorna o anterior. |
| `virtual void swapPositions(Position<E> * p1,Position<E> * p2) = 0` | Método virtual puro que troca de lugar as posições `p1` e `p2`. |
| `virtual void clear() = 0` | Método virtual puro que remove todos os elementos da lista. |
| `virtual void deleteByElement(E e) = 0` | Método virtual puro que remove o elemento `e` da lista. |

## [`Estructuras/MetodosDeOrdenamiento/ListMergeSort.h`](../../FunshiEngineGL/src/Estructuras/MetodosDeOrdenamiento/ListMergeSort.h)

### `class ListMergeSort`

Ordenação por intercalação (merge sort) em O(n log n) que ordena in-place uma `ListaDE<E>`. Move os elementos entre listas auxiliares com a interface pública da lista, sem copiá-los; `Cmp` decide se um elemento vem antes de outro (por padrão, `std::less<E>`).

| Função | Descrição |
|---|---|
| `static void split(ListaDE<E> & lista,ListaDE<E> & izq,ListaDE<E> & der)` | Esvazia `lista` distribuindo seus elementos em ordem: a primeira metade passa para `izq` e o resto para `der`. |
| `static void merge(ListaDE<E> & destino,ListaDE<E> & izq,ListaDE<E> & der,const Cmp & cmp)` | Mescla duas listas ordenadas em `destino`: toma o primeiro de `izq` se `cmp` indicar que ele vem antes do primeiro de `der`, e caso contrário o de `der`; no final, adiciona os restantes. |
| `static void ordenar(ListaDE<E> & lista,const Cmp & cmp)` | Ordena a lista recursivamente: se ela tiver mais de um elemento, divide-a em duas metades, ordena cada uma e as mescla novamente em `lista`. |
| `static void sort(ListaDE<E> & lista,Cmp cmp=Cmp{})` | Ponto de entrada público: ordena `lista` no próprio lugar segundo o comparador `cmp`. |

## [`Estructuras/Nodos/BNodo.h`](../../FunshiEngineGL/src/Estructuras/Nodos/BNodo.h)

### `class BNodo`

Nó de árvore binária encadeada que implementa `Position<E>`: guarda o elemento e ponteiros para o filho esquerdo, o direito e o pai. É dono de sua subárvore; é usado por `ArbolBinarioEnlazado`.

| Função | Descrição |
|---|---|
| `BNodo(E elem)` | Cria um nó com o elemento `elem`, sem filhos nem pai. |
| `BNodo(E elem,BNodo<E> * padre)` | Cria um nó com o elemento `elem`, sem filhos, com `padre` como nó pai. |
| `E getElement() override` | Retorna o elemento armazenado no nó. |
| `void setElement(E e)` | Substitui o elemento armazenado por `e`. |
| `BNodo<E> * getLeft()` | Retorna o filho esquerdo, ou `nullptr` se não tiver. |
| `BNodo<E> * getRight()` | Retorna o filho direito, ou `nullptr` se não houver. |
| `BNodo<E> * getDad()` | Retorna o nó pai, ou `nullptr` se for raiz. |
| `void setLeft(BNodo<E> * l)` | Atribui `l` como filho esquerdo. |
| `void setRight(BNodo<E> * r)` | Atribui `r` como filho direito. |
| `void setDad(BNodo<E> * d)` | Atribui `d` como nó pai. |
| `~BNodo()` | Libera recursivamente os filhos esquerdo e direito, e com eles a subárvore completa; não libera o elemento. |

## [`Estructuras/Nodos/DNodo.h`](../../FunshiEngineGL/src/Estructuras/Nodos/DNodo.h)

### `class DNodo`

Nó de lista duplamente encadeada que implementa `Position<E>`: guarda o elemento e ponteiros para o nó anterior (`left`) e o seguinte (`right`). É usado por `ListaDE` para seus elementos e sentinelas.

| Função | Descrição |
|---|---|
| `DNodo(E elem)` | Cria um nó com o elemento `elem` e os links anterior e seguinte em `nullptr`. |
| `E getElement() override` | Retorna o elemento armazenado no nó. |
| `void setElement(E element)` | Substitui o elemento armazenado. |
| `DNodo<E> * getLeft()` | Retorna o nó anterior. |
| `DNodo<E> * getRight()` | Retorna o nó seguinte. |
| `void setLeft(DNodo<E> * l)` | Atribui `l` como nó anterior. |
| `void setRight(DNodo<E> * r)` | Atribui `r` como nó seguinte. |
| `~DNodo()` | Destrutor vazio: não libera nós vizinhos nem o elemento. |

## [`Estructuras/Nodos/TNodo.h`](../../FunshiEngineGL/src/Estructuras/Nodos/TNodo.h)

### `class TNodo`

Nó de árvore geral encadeada que implementa `Position<E>`: guarda o elemento, o nó pai e uma `ListaDE` própria com ponteiros para seus filhos. É dono de sua subárvore; é usado por `ArbolEnlazado`.

| Função | Descrição |
|---|---|
| `TNodo(E element,TNodo<E> * rootDad)` | Cria um nó com `element`, com `rootDad` como pai e uma lista de filhos vazia. |
| `TNodo(E element)` | Cria um nó raiz com `element`, sem pai e com uma lista de filhos vazia. |
| `~TNodo()` | Extrai e libera recursivamente cada filho e em seguida libera a lista de filhos; não libera o elemento. |
| `void setRootDad(TNodo<E> * rootDad)` | Atribui o nó pai. |
| `void setElement(E element)` | Substitui o elemento armazenado. |
| `ListaDE<TNodo<E> * > * getChilds()` | Retorna a lista de filhos do nó, que é modificada a partir da árvore. |
| `TNodo<E> * getRootDad()` | Retorna o nó pai, ou `nullptr` se for raiz. |
| `E getElement() override` | Retorna o elemento armazenado no nó. |

## [`Estructuras/Ordenadora.h`](../../FunshiEngineGL/src/Estructuras/Ordenadora.h)

### `class Ordenadora`

Interface de critério de ordenação: declara `ordenBy` para decidir se um elemento vem antes de outro. É implementada por `PriorityListaDE`.

| Função | Descrição |
|---|---|
| `virtual bool ordenBy(E p1,E p2) const = 0` | Método virtual puro que retorna `true` se `p1` deve vir antes de `p2`. |

## [`Estructuras/Position/Position.h`](../../FunshiEngineGL/src/Estructuras/Position/Position.h)

### `class Position`

Interface mínima de posição em uma estrutura encadeada: permite ler o elemento armazenado. É implementada pelos nós `DNodo`, `BNodo` e `TNodo`.

| Função | Descrição |
|---|---|
| `virtual E getElement() = 0` | Método virtual puro que retorna o elemento armazenado na posição. |

## [`Estructuras/Trees/ArbolesEnlazados/ArbolBinarioEnlazado.h`](../../FunshiEngineGL/src/Estructuras/Trees/ArbolesEnlazados/ArbolBinarioEnlazado.h)

### `class ArbolBinarioEnlazado`

Árvore binária encadeada sobre nós `BNodo<E>` que implementa a interface `Tree<E>` e adiciona operações binárias (`addLeft`, `addRight`, `leftOf`, `rightOf`, `hasLeft`, `hasRight`) e percurso em pré-ordem. É dona dos nós, mas não dos elementos.

| Função | Descrição |
|---|---|
| `BNodo<E> * checkPosition(Position<E> * p)` | Converte uma posição em `BNodo<E>*`; lança `InvalidPositionException` se a árvore estiver vazia ou a posição for nula. |
| `void intentarAgregar(BNodo<E> * dad,BNodo<E> * hijo,bool aLaDerecha,const char * mensaje)` | Engata `hijo` no slot direito ou esquerdo de `dad` de acordo com `aLaDerecha`; se o slot estiver ocupado, libera `hijo` e lança `InvalidOperationException` com `mensaje`. |
| `ArbolBinarioEnlazado()` | Cria uma árvore binária vazia. |
| `ArbolBinarioEnlazado(E e)` | Cria uma árvore binária com uma raiz que contém `e`. |
| `~ArbolBinarioEnlazado()` | Libera a raiz e, em cascata, todos os nós da árvore; não libera os elementos. |
| `int tam() const override` | Retorna a quantidade de nós da árvore. |
| `bool isEmpty() const override` | Retorna `true` se a árvore não tem nós. |
| `Position<E> * rootOfTree() override` | Retorna a posição da raiz; lança `EmptyTreeException` se a árvore estiver vazia. |
| `ListaDE<Position<E> * > * childsOf(Position<E> * p) override` | Retorna uma nova lista, de propriedade do chamador, com os filhos existentes de `p` (esquerdo e depois direito). |
| `Position<E> * dadOf(Position<E> * p) override` | Retorna a posição do pai de `p`; lança `InvalidOperationException` se `p` for a raiz. |
| `Position<E> * leftOf(Position<E> * p)` | Retorna a posição do filho esquerdo de `p`, ou `nullptr` se não houver. |
| `Position<E> * rightOf(Position<E> * p)` | Retorna a posição do filho direito de `p`, ou `nullptr` se não tiver. |
| `bool hasLeft(Position<E> * p)` | Retorna `true` se `p` tem filho esquerdo. |
| `bool hasRight(Position<E> * p)` | Retorna `true` se `p` tem filho direito. |
| `bool isRoot(Position<E> * p) override` | Retorna `true` se `p` for a raiz da árvore. |
| `bool isInternal(Position<E> * p) override` | Retorna `true` se `p` tem pelo menos um filho. |
| `bool isExternal(Position<E> * p) override` | Retorna `true` se `p` não tem filhos (é uma folha). |
| `Position<E> * createRoot(E e) override` | Cria a raiz com `e` e a retorna; lança `InvalidOperationException` se já existir uma raiz. |
| `Position<E> * addNodeChildOf(Position<E> * p,E e) override` | Adiciona um filho com `e` na primeira posição livre de `p` (esquerda e depois direita) e o retorna; lança `InvalidOperationException` se `p` já tiver dois filhos. |
| `Position<E> * addNodeChildAfterOf(Position<E> * dad,Position<E> * plChild,E e) override` | Adiciona `e` como filho direito de `dad` quando a referência é seu filho esquerdo. A validação toma `dad` como nó de referência (não consulta `plChild`), por isso lança `InvalidPositionException` porque `dad` não é filho esquerdo de si mesmo. |
| `Position<E> * addNodeChildBeforeOf(Position<E> * dad,Position<E> * prChild,E e) override` | Adiciona `e` como filho esquerdo de `dad` quando a referência é seu filho direito. A validação toma `dad` como nó de referência (não consulta `prChild`), por isso lança `InvalidPositionException` porque `dad` não é filho direito de si mesmo. |
| `Position<E> * addLeft(Position<E> * dad,E e)` | Adiciona um filho esquerdo com `e` a `dad` e o retorna; lança `InvalidOperationException` se a posição esquerda já estiver ocupada. |
| `Position<E> * addRight(Position<E> * dad,E e)` | Adiciona um filho direito com `e` a `dad` e o retorna; lança `InvalidOperationException` se a posição direita já estiver ocupada. |
| `E deleteRoot() override` | Remove a raiz somente se for folha e retorna seu elemento, deixando a árvore vazia; lança `InvalidOperationException` se a árvore estiver vazia ou a raiz tiver filhos. |
| `E deleteInternalNode(Position<E> * p) override` | Remove um nó com filhos e retorna seu elemento: o filho esquerdo (ou o direito, se não houver esquerdo) ocupa seu lugar e, se tinha ambos, a subárvore direita é pendurada no descendente mais à direita do esquerdo. Lança `InvalidOperationException` se `p` for uma folha. |
| `E deleteExternalNode(Position<E> * p) override` | Remove uma folha, desengata-a de seu pai (ou esvazia a árvore se for a raiz) e retorna seu elemento; lança `InvalidOperationException` se `p` tiver filhos. |
| `E deleteNode(Position<E> * p) override` | Remove `p` delegando para `deleteInternalNode` ou `deleteExternalNode` conforme tenha filhos ou não, e retorna o elemento removido. |
| `Position<E> * whatIsPositionOf(E e) override` | Busca em pré-ordem o primeiro nó cujo elemento é igual a `e` e retorna sua posição, ou `nullptr` se não existir, se a árvore estiver vazia ou se `e` for nulo. |
| `virtual void positionToChildOf(Position<E> * dad,Position<E> * pChild)` | Move `pChild` para que seja filho de `dad` em seu primeiro slot livre: desengata-o de seu pai atual ou, se for a raiz, promove seu primeiro filho a raiz. Não faz nada se já for filho direto; lança `InvalidOperationException` se `dad` já tiver dois filhos. |
| `ListaDE<Position<E> * > * preorden()` | Retorna uma nova lista, propriedade do chamador, com as posições da árvore em pré-ordem (raiz, esquerda, direita); vazia se a árvore não tiver nós. |
| `void recorridoPreOrden(BNodo<E> * node,ListaDE<Position<E> * > * lista)` | Adiciona recursivamente `node` e depois suas subárvores esquerda e direita a `lista`. |
| `Position<E> * busquedaDeElementoPreOrden(BNodo<E> * node,E e)` | Busca recursivamente em pré-ordem a partir de `node` o nó cujo elemento é igual a `e` e retorna sua posição, ou `nullptr` se ele não aparecer. |

## [`Estructuras/Trees/ArbolesEnlazados/ArbolEnlazado.h`](../../FunshiEngineGL/src/Estructuras/Trees/ArbolesEnlazados/ArbolEnlazado.h)

### `class ArbolEnlazado`

Árvore geral encadeada sobre nós `TNodo<E>` que implementa `Tree<E>`; cada nó guarda seus filhos ordenados em uma `ListaDE`. Ao remover um nó com filhos, o primeiro filho ocupa seu lugar e adota seus irmãos; é dona dos nós, mas não dos elementos.

| Função | Descrição |
|---|---|
| `TNodo<E> * checkPosition(Position<E> * p)` | Valida uma posição e a converte em `TNodo<E>*`: lança `InvalidPositionException` se a árvore estiver vazia, se a posição ou seu elemento forem nulos, ou se um nó que não é raiz não constar na lista de filhos de seu pai. |
| `ArbolEnlazado()` | Cria uma árvore vazia. |
| `ArbolEnlazado(E e)` | Cria uma árvore com uma raiz que contém `e`. |
| `~ArbolEnlazado()` | Libera a raiz e, recursivamente, todos os nós da árvore; não libera os elementos. |
| `int tam() const override` | Retorna a quantidade de nós da árvore. |
| `bool isEmpty() const override` | Retorna `true` se a árvore não tem nós. |
| `Position<E> * rootOfTree() override` | Retorna a posição da raiz; lança `EmptyTreeException` se a árvore estiver vazia. |
| `ListaDE<Position<E> * > * childsOf(Position<E> * p) override` | Retorna uma nova lista, de propriedade do chamador, com as posições dos filhos de `p` em ordem; lança `InvalidOperationException` se `p` for uma folha. |
| `Position<E> * dadOf(Position<E> * p) override` | Retorna a posição do pai de `p`; lança `InvalidOperationException` se `p` for a raiz. |
| `bool isRoot(Position<E> * p) override` | Retorna `true` se `p` for a raiz da árvore. |
| `bool isInternal(Position<E> * p) override` | Retorna `true` se `p` tem pelo menos um filho. |
| `bool isExternal(Position<E> * p) override` | Retorna `true` se `p` não tem filhos. |
| `Position<E> * createRoot(E e) override` | Cria a raiz com `e` e a retorna; lança `InvalidOperationException` se já existir uma raiz. |
| `Position<E> * addNodeChildOf(Position<E> * p,E e) override` | Adiciona um novo filho com `e` ao final da lista de filhos de `p` e retorna sua posição. |
| `Position<E> * addNodeChildAfterOf(Position<E> * dad,Position<E> * plChild,E e) override` | Insere `e` como filho de `dad` logo após um filho de referência. A validação toma `dad` como filho de referência (não consulta `plChild`), por isso lança `InvalidPositionException` porque `dad` não é filho de si mesmo. |
| `Position<E> * addNodeChildBeforeOf(Position<E> * dad,Position<E> * prChild,E e) override` | Insere `e` como filho de `dad` antes de um filho de referência. A validação toma `dad` como filho de referência (não consulta `prChild`), por isso lança `InvalidPositionException` porque `dad` não é filho de si mesmo. |
| `E deleteRoot() override` | Remove a raiz e retorna seu elemento: se tiver filhos, o primeiro passa a ser a nova raiz e adota os demais; se for folha, a árvore fica vazia. Lança `InvalidOperationException` se a árvore estiver vazia. |
| `E deleteInternalNode(Position<E> * p) override` | Remove um nó com filhos e retorna seu elemento: o primeiro filho ocupa seu lugar na lista de irmãos (ou passa a ser raiz) e adota os demais filhos. Lança `InvalidOperationException` se `p` for uma folha. |
| `E deleteExternalNode(Position<E> * p) override` | Remove uma folha, retira-a da lista de filhos de seu pai (ou esvazia a árvore se for a raiz) e retorna seu elemento; lança `InvalidOperationException` se `p` tiver filhos. |
| `E deleteNode(Position<E> * p) override` | Remove `p` delegando para `deleteInternalNode` ou `deleteExternalNode` conforme tenha filhos ou não, e retorna o elemento removido. |
| `Position<E> * whatIsPositionOf(E e) override` | Busca em pré-ordem o nó cujo elemento é igual a `e` e retorna sua posição, ou `nullptr` se não existir, se a árvore estiver vazia ou se `e` for nulo. |
| `virtual void positionToChildOf(Position<E> * dad,Position<E> * pChild)` | Move `pChild` para o final da lista de filhos de `dad`, removendo-o de seu pai atual; não faz nada se `dad` for o próprio `pChild` ou um descendente dele, para não formar ciclos. |
| `template<typename Visitante> void recorrerDescendientesPreorden(Visitante && visitar)` | Percorre em pré-ordem os nós abaixo da raiz (a raiz não é visitada) e chama `visitar(elementoPadre, elementoHijo)` para cada um, com os irmãos na ordem de sua lista de filhos. Lê os nós diretamente: não valida cada posição com `checkPosition`, não cria listas de filhos temporárias e usa uma pilha própria em vez de recursão. O visitante não deve modificar a árvore. |
| `bool busquedaDePositionPreOrden(TNodo<E> * root,TNodo<E> * e)` | Retorna `true` se o nó `e` for `root` ou um descendente dele, percorrendo a subárvore em pré-ordem. |
| `Position<E> * busquedaDeElementoPreOrden(Position<E> * root,E e)` | Busca recursivamente em pré-ordem a partir de `root` o nó cujo elemento é igual a `e` e retorna sua posição, ou `nullptr` se ele não aparecer. |

### `struct ArbolEnlazado::recorrerDescendientesPreorden::Marco`

Elemento da pilha explícita de `recorrerDescendientesPreorden`: o nó pai, a lista de seus filhos e a posição do próximo filho a visitar.

## [`Estructuras/Trees/Heap/Heap.h`](../../FunshiEngineGL/src/Estructuras/Trees/Heap/Heap.h)

### `class Heap`

Interface de fila de prioridade (heap) sobre `E`: inserção, consulta e extração do extremo, tamanho e esvaziamento. `MinHeap` deixa o menor no topo e `MaxHeap`, o maior.

| Função | Descrição |
|---|---|
| `virtual ~Heap() = default` | Destrutor virtual padrão. |
| `virtual bool isEmpty() const = 0` | Método virtual puro que retorna `true` se o heap for vazio. |
| `virtual int tam() const = 0` | Método virtual puro que retorna a quantidade de elementos. |
| `virtual void push(E e) = 0` | Método virtual puro que insere `e` mantendo a propriedade do heap. |
| `virtual E top() const = 0` | Método virtual puro que retorna o elemento extremo sem extraí-lo. |
| `virtual E pop() = 0` | Método virtual puro que extrai e retorna o elemento extremo. |
| `virtual void clear() = 0` | Método virtual puro que remove todos os elementos. |

## [`Estructuras/Trees/Heap/MaxHeap.h`](../../FunshiEngineGL/src/Estructuras/Trees/Heap/MaxHeap.h)

### `class MaxHeap`

Heap binário de máximo armazenado em um `std::vector<E>`: o maior elemento fica no topo. `push` e `pop` custam O(log n) e `top`, O(1); os elementos são comparados com `operator<`.

| Função | Descrição |
|---|---|
| `static int indicePadre(int i)` | Retorna o índice do pai do nó `i` no vetor, `(i - 1) / 2`. |
| `static int indiceHijoIzq(int i)` | Retorna o índice do filho esquerdo do nó `i`, `2 * i + 1`. |
| `static int indiceHijoDer(int i)` | Retorna o índice do filho direito do nó `i`, `2 * i + 2`. |
| `void siftUp(int i)` | Sobe o elemento do índice `i` trocando-o com seu pai enquanto o pai for menor. |
| `void siftDown(int i)` | Desce o elemento do índice `i` trocando-o com seu filho maior enquanto algum filho for maior que ele. |
| `MaxHeap() = default` | Construtor padrão: cria um heap vazio. |
| `bool isEmpty() const override` | Retorna `true` se o heap não tem elementos. |
| `int tam() const override` | Retorna a quantidade de elementos do heap. |
| `void push(E e) override` | Adiciona `e` ao final do vetor e o sobe até sua posição. |
| `E top() const override` | Retorna o maior elemento sem extraí-lo; um `assert` exige que o heap não esteja vazio. |
| `E pop() override` | Extrai e retorna o maior elemento: move o último para o topo e o desce até restaurar a propriedade; um `assert` exige que não seja vazio. |
| `void clear() override` | Remove todos os elementos do vetor. |

## [`Estructuras/Trees/Heap/MinHeap.h`](../../FunshiEngineGL/src/Estructuras/Trees/Heap/MinHeap.h)

### `class MinHeap`

Heap binário de mínimo armazenado em um `std::vector<E>`: o menor elemento fica no topo. `push` e `pop` custam O(log n) e `top`, O(1); os elementos são comparados com `operator<`.

| Função | Descrição |
|---|---|
| `static int indicePadre(int i)` | Retorna o índice do pai do nó `i` no vetor, `(i - 1) / 2`. |
| `static int indiceHijoIzq(int i)` | Retorna o índice do filho esquerdo do nó `i`, `2 * i + 1`. |
| `static int indiceHijoDer(int i)` | Retorna o índice do filho direito do nó `i`, `2 * i + 2`. |
| `void siftUp(int i)` | Sobe o elemento do índice `i` trocando-o com seu pai enquanto for menor que ele. |
| `void siftDown(int i)` | Desce o elemento do índice `i` trocando-o com seu filho menor enquanto algum filho for menor que ele. |
| `MinHeap() = default` | Construtor padrão: cria um heap vazio. |
| `bool isEmpty() const override` | Retorna `true` se o heap não tem elementos. |
| `int tam() const override` | Retorna a quantidade de elementos do heap. |
| `void push(E e) override` | Adiciona `e` ao final do vetor e o sobe até sua posição. |
| `E top() const override` | Retorna o menor elemento sem extraí-lo; um `assert` exige que o heap não esteja vazio. |
| `E pop() override` | Extrai e retorna o menor elemento: move o último para o topo e o desce até restaurar a propriedade; um `assert` exige que não seja vazio. |
| `void clear() override` | Remove todos os elementos do vetor. |

## [`Estructuras/Trees/Tree.h`](../../FunshiEngineGL/src/Estructuras/Trees/Tree.h)

### `class Tree`

Interface genérica de árvore sobre posições: consultas de tamanho, raiz, filhos, pai e tipo de nó, busca por elemento, inserção e remoção de nós. É implementada por `ArbolEnlazado` (árvore geral) e `ArbolBinarioEnlazado`.

| Função | Descrição |
|---|---|
| `virtual int tam() const = 0` | Método virtual puro que retorna a quantidade de nós. |
| `virtual bool isEmpty() const = 0` | Método virtual puro que retorna `true` se a árvore for vazia. |
| `virtual Position<E> * rootOfTree() = 0` | Método virtual puro que retorna a posição da raiz. |
| `virtual ListaDE<Position<E> * > * childsOf(Position<E> * p) = 0` | Método virtual puro que retorna uma lista com as posições dos filhos de `p`. |
| `virtual Position<E> * dadOf(Position<E> * p) = 0` | Método virtual puro que retorna a posição do pai de `p`. |
| `virtual Position<E> * whatIsPositionOf(E e) = 0` | Método virtual puro que retorna a posição do nó que contém `e`. |
| `virtual bool isRoot(Position<E> * p) = 0` | Método virtual puro que indica se `p` é a raiz. |
| `virtual bool isInternal(Position<E> * p) = 0` | Método virtual puro que indica se `p` tem filhos. |
| `virtual bool isExternal(Position<E> * p) = 0` | Método virtual puro que indica se `p` é uma folha. |
| `virtual Position<E> * createRoot(E e) = 0` | Método virtual puro que cria a raiz com `e` e retorna sua posição. |
| `virtual Position<E> * addNodeChildOf(Position<E> * p,E e) = 0` | Método virtual puro que adiciona um filho com `e` a `p` e retorna sua posição. |
| `virtual Position<E> * addNodeChildAfterOf(Position<E> * dad,Position<E> * plChild,E e) = 0` | Método virtual puro que adiciona um filho com `e` a `dad` após o filho `plChild`. |
| `virtual Position<E> * addNodeChildBeforeOf(Position<E> * dad,Position<E> * prChild,E e) = 0` | Método virtual puro que adiciona um filho com `e` a `dad` antes do filho `prChild`. |
| `virtual void positionToChildOf(Position<E> * dad,Position<E> * pChild) = 0` | Método virtual puro que torna `pChild` filho de `dad`. |
| `virtual E deleteRoot() = 0` | Método virtual puro que remove a raiz e retorna seu elemento. |
| `virtual E deleteInternalNode(Position<E> * p) = 0` | Método virtual puro que remove um nó com filhos e retorna seu elemento. |
| `virtual E deleteExternalNode(Position<E> * p) = 0` | Método virtual puro que remove uma folha e retorna seu elemento. |
| `virtual E deleteNode(Position<E> * p) = 0` | Método virtual puro que remove o nó `p`, seja folha ou interno, e retorna seu elemento. |
