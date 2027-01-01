# API-Referenz — Estructuras

[Español](Estructuras.md) · [English](Estructuras.en.md) · [Português](Estructuras.pt.md) · [Русский](Estructuras.ru.md) · **Deutsch** · [日本語](Estructuras.ja.md)

Generische, auf Templates basierende Datenstrukturen: doppelt verkettete Listen mit Sentinels und mit Priorität, verkettete allgemeine und binäre Bäume, Heaps auf Vektorbasis und Mergesort. Alle arbeiten mit der Abstraktion `Position<E>` und besitzen nicht die gespeicherten Elemente, sondern nur deren Knoten.

Jede Datei von `FunshiEngineGL/src/` wird mit ihren Klassen, Structs, Unions und Enums aufgeführt; unter jedem Typ listet eine Tabelle alle seine Memberfunktionen. Funktionen, die zu keinem Typ gehören (frei, auf Namespace-Ebene oder dateiintern), stehen am Ende jeder Datei.

## [`Estructuras/Comparable.h`](../../FunshiEngineGL/src/Estructuras/Comparable.h)

### `class Comparable`

Generische Vergleichsschnittstelle: deklariert `compareTo`, um das Objekt mit einem anderen Element vom Typ `E` zu vergleichen.

| Funktion | Beschreibung |
|---|---|
| `virtual int compareTo(E * p1) = 0` | Rein virtuelle Methode, die das Objekt mit dem Element vergleicht, auf das `p1` zeigt, und eine Ganzzahl zurückgibt, die die relative Reihenfolge angibt. |

## [`Estructuras/ListasEnlazadas/ListasConPrioridad/PriorityListaDE.h`](../../FunshiEngineGL/src/Estructuras/ListasEnlazadas/ListasConPrioridad/PriorityListaDE.h)

### `class PriorityListaDE`

Doppelt verkettete Liste, die ihre Elemente nach aufsteigender Entfernung zu einem Referenzelement sortiert hält. Erbt von `ListaDE<E>` und von `Ordenadora<E>`; `E` muss ein Zeiger auf einen Typ mit der Methode `distanciaA` sein.

| Funktion | Beschreibung |
|---|---|
| `PriorityListaDE(E ref)` | Erzeugt die leere Liste und speichert `ref` als Referenzelement zur Berechnung der Entfernungen. |
| `virtual void insertarOrdenado(E e)` | Fügt `e` sortiert ein: durchläuft die Liste und vertauscht jedes Mal, wenn das gehaltene Element vor dem an der Position einzuordnen ist, beide mit `remplace`; am Ende wird das übrige Element, das mit der größten Entfernung, angehängt. |
| `bool ordenBy(E p1,E p2) const override` | Gibt `true` zurück, wenn `p1` laut `distanciaA` näher am Referenzelement liegt als `p2`; gibt `false` zurück, wenn eines davon null ist. |

## [`Estructuras/ListasEnlazadas/ListasDoblementeEnlazada/ListaDE.h`](../../FunshiEngineGL/src/Estructuras/ListasEnlazadas/ListasDoblementeEnlazada/ListaDE.h)

### `class ListaDE`

Doppelt verkettete Liste mit Wächterknoten für Anfang und Ende (`DNodo<E>`), die `PositionList<E>` implementiert. Besitzt ihre Knoten, aber nicht die Elemente; die Operationen mit Positionen lösen bei ungültiger Verwendung `InvalidPositionException`, `EmptyListException` oder `InvalidOperationException` aus.

| Funktion | Beschreibung |
|---|---|
| `virtual DNodo<E> * checkPosition(Position<E> * p)` | Prüft eine Position und wandelt sie in `DNodo<E>*` um. Löst `InvalidPositionException` aus, wenn die Liste leer ist, die Position null ist oder ihr Element null ist. |
| `ListaDE()` | Erzeugt eine leere Liste mit miteinander verknüpften Anfangs- und Endwächtern und Größe 0. |
| `virtual ~ListaDE()` | Gibt alle Knoten der Liste einschließlich der Sentinels frei; gibt die Elemente nicht frei. |
| `bool isEmpty() override` | Gibt `true` zurück, wenn die Liste keine Elemente hat. |
| `int tam() override` | Gibt die Anzahl der Elemente der Liste zurück. |
| `Position<E> * first() override` | Gibt die Position des ersten Elements zurück; löst `EmptyListException` aus, wenn die Liste leer ist. |
| `Position<E> * last() override` | Gibt die Position des letzten Elements zurück; wirft `EmptyListException`, wenn die Liste leer ist. |
| `void addLast(E e) override` | Erzeugt einen Knoten mit `e` und verknüpft ihn am Ende, vor dem Endwächter. |
| `void addFirst(E e) override` | Erzeugt einen Knoten mit `e` und verknüpft ihn am Anfang, nach dem Anfangswächter. |
| `void addAfter(Position<E> * pl,E e) override` | Fügt unmittelbar nach der Position `pl` einen neuen Knoten mit `e` ein; löst `InvalidPositionException` aus, wenn die Position ungültig ist. |
| `void addBefore(Position<E> * pr,E e) override` | Fügt unmittelbar vor der angegebenen Position einen neuen Knoten mit `e` ein; löst `InvalidPositionException` aus, wenn die Position ungültig ist. |
| `E remplace(Position<E> * p,E e) override` | Ersetzt das Element an der Position `p` durch `e` und gibt das vorherige Element zurück. |
| `E remove(Position<E> * p) override` | Löst den Knoten an der Position `p` aus der Verkettung, gibt ihn frei und gibt sein Element zurück; die Position ist nach dem Aufruf nicht mehr gültig. |
| `Position<E> * next(Position<E> * p) override` | Gibt die auf `p` folgende Position zurück; wirft `InvalidOperationException`, wenn `p` die letzte ist. |
| `Position<E> * prev(Position<E> * p) override` | Gibt die Position vor `p` zurück; wirft `InvalidOperationException`, wenn `p` die erste ist. |
| `bool isElement(E p) override` | Durchläuft die Liste und gibt `true` zurück, wenn ein Knoten genau das Element `p` enthält (Vergleich auf Gleichheit); gibt `false` zurück, wenn die Liste leer oder `p` null ist. |
| `Position<E> * whatElementPosition(E p) override` | Gibt die Position des ersten Knotens zurück, dessen Element gleich `p` ist, oder `nullptr`, wenn er nicht existiert, die Liste leer ist oder `p` null ist. |
| `void clear() override` | Entfernt alle Knoten mit Elementen und gibt sie frei, verknüpft die Wächterknoten miteinander und setzt die Größe auf 0; gibt die Elemente nicht frei. |
| `virtual void deleteByElement(E e)` | Entfernt den ersten Knoten, dessen Element gleich `e` ist; tut nichts, wenn er nicht gefunden wird, die Liste leer ist oder `e` null ist. |
| `void swapPositions(Position<E> * p1,Position<E> * p2) override` | Vertauscht die Knoten von `p1` und `p2`, indem ihre Nachbarn neu verkettet werden, unabhängig davon, ob sie benachbart sind oder nicht. Wirft `InvalidOperationException`, wenn beide Positionen dieselbe sind oder die Liste weniger als zwei Elemente hat. |

## [`Estructuras/ListasEnlazadas/PositionList.h`](../../FunshiEngineGL/src/Estructuras/ListasEnlazadas/PositionList.h)

### `class PositionList`

Generische Schnittstelle einer Positionsliste: Abfragen von Größe und Zugehörigkeit, Zugriff auf das erste und letzte Element, Einfügen relativ zu Positionen, Navigation, Ersetzen, Vertauschen und Entfernen. `ListaDE<E>` ist ihre Implementierung.

| Funktion | Beschreibung |
|---|---|
| `virtual bool isEmpty() = 0` | Rein virtuelle Methode, die `true` zurückgibt, wenn die Liste leer ist. |
| `virtual int tam() = 0` | Rein virtuelle Methode, die die Anzahl der Elemente zurückgibt. |
| `virtual bool isElement(E p) = 0` | Rein virtuelle Methode, die angibt, ob das Element `p` zur Liste gehört. |
| `virtual Position<E> * whatElementPosition(E p) = 0` | Rein virtuelle Methode, die die Position des Elements `p` zurückgibt oder `nullptr`, wenn es nicht enthalten ist. |
| `virtual Position<E> * first() = 0` | Rein virtuelle Methode, die die Position des ersten Elements zurückgibt. |
| `virtual Position<E> * last() = 0` | Rein virtuelle Methode, die die Position des letzten Elements zurückgibt. |
| `virtual void addFirst(E e) = 0` | Rein virtuelle Methode, die `e` am Anfang der Liste einfügt. |
| `virtual void addLast(E e) = 0` | Rein virtuelle Methode, die `e` am Ende der Liste einfügt. |
| `virtual void addAfter(Position<E> * pl,E e) = 0` | Rein virtuelle Methode, die `e` nach der Position `pl` einfügt. |
| `virtual void addBefore(Position<E> * pr,E e) = 0` | Rein virtuelle Methode, die `e` vor der angegebenen Position einfügt. |
| `virtual Position<E> * next(Position<E> * p) = 0` | Rein virtuelle Methode, die die auf `p` folgende Position zurückgibt. |
| `virtual Position<E> * prev(Position<E> * p) = 0` | Rein virtuelle Methode, die die Position vor `p` zurückgibt. |
| `virtual E remove(Position<E> * p) = 0` | Rein virtuelle Methode, die die Position `p` entfernt und ihr Element zurückgibt. |
| `virtual E remplace(Position<E> * p,E e) = 0` | Rein virtuelle Methode, die das Element von `p` durch `e` ersetzt und das vorherige zurückgibt. |
| `virtual void swapPositions(Position<E> * p1,Position<E> * p2) = 0` | Rein virtuelle Methode, die die Positionen `p1` und `p2` vertauscht. |
| `virtual void clear() = 0` | Rein virtuelle Methode, die alle Elemente der Liste entfernt. |
| `virtual void deleteByElement(E e) = 0` | Rein virtuelle Methode, die das Element `e` aus der Liste entfernt. |

## [`Estructuras/MetodosDeOrdenamiento/ListMergeSort.h`](../../FunshiEngineGL/src/Estructuras/MetodosDeOrdenamiento/ListMergeSort.h)

### `class ListMergeSort`

Mergesort in O(n log n), der eine `ListaDE<E>` an Ort und Stelle sortiert. Verschiebt die Elemente über die öffentliche Schnittstelle der Liste zwischen Hilfslisten, ohne sie zu kopieren; `Cmp` entscheidet, ob ein Element vor einem anderen kommt (standardmäßig `std::less<E>`).

| Funktion | Beschreibung |
|---|---|
| `static void split(ListaDE<E> & lista,ListaDE<E> & izq,ListaDE<E> & der)` | Leert `lista`, indem ihre Elemente der Reihe nach verteilt werden: Die erste Hälfte geht an `izq` und der Rest an `der`. |
| `static void merge(ListaDE<E> & destino,ListaDE<E> & izq,ListaDE<E> & der,const Cmp & cmp)` | Führt zwei sortierte Listen in `destino` zusammen: nimmt das erste Element von `izq`, wenn `cmp` angibt, dass es vor dem ersten von `der` einzuordnen ist, andernfalls das von `der`; am Ende werden die übrigen angehängt. |
| `static void ordenar(ListaDE<E> & lista,const Cmp & cmp)` | Sortiert die Liste rekursiv: hat sie mehr als ein Element, wird sie in zwei Hälften geteilt, jede sortiert und beide wieder in `lista` zusammengeführt. |
| `static void sort(ListaDE<E> & lista,Cmp cmp=Cmp{})` | Öffentlicher Einstiegspunkt: sortiert `lista` direkt gemäß dem Komparator `cmp`. |

## [`Estructuras/Nodos/BNodo.h`](../../FunshiEngineGL/src/Estructuras/Nodos/BNodo.h)

### `class BNodo`

Knoten eines verketteten Binärbaums, der `Position<E>` implementiert: speichert das Element und Zeiger auf das linke Kind, das rechte Kind und den Elternknoten. Besitzt seinen Teilbaum; verwendet von `ArbolBinarioEnlazado`.

| Funktion | Beschreibung |
|---|---|
| `BNodo(E elem)` | Erzeugt einen Knoten mit dem Element `elem` ohne Kinder und ohne Elternknoten. |
| `BNodo(E elem,BNodo<E> * padre)` | Erzeugt einen Knoten mit dem Element `elem` ohne Kinder, mit `padre` als Elternknoten. |
| `E getElement() override` | Gibt das im Knoten gespeicherte Element zurück. |
| `void setElement(E e)` | Ersetzt das gespeicherte Element durch `e`. |
| `BNodo<E> * getLeft()` | Gibt das linke Kind zurück oder `nullptr`, wenn keines vorhanden ist. |
| `BNodo<E> * getRight()` | Gibt das rechte Kind zurück oder `nullptr`, falls keines vorhanden ist. |
| `BNodo<E> * getDad()` | Gibt den Elternknoten zurück oder `nullptr`, wenn er die Wurzel ist. |
| `void setLeft(BNodo<E> * l)` | Weist `l` als linkes Kind zu. |
| `void setRight(BNodo<E> * r)` | Weist `r` als rechtes Kind zu. |
| `void setDad(BNodo<E> * d)` | Weist `d` als Elternknoten zu. |
| `~BNodo()` | Gibt rekursiv das linke und rechte Kind und mit ihnen den gesamten Teilbaum frei; gibt das Element nicht frei. |

## [`Estructuras/Nodos/DNodo.h`](../../FunshiEngineGL/src/Estructuras/Nodos/DNodo.h)

### `class DNodo`

Knoten einer doppelt verketteten Liste, der `Position<E>` implementiert: speichert das Element und Zeiger auf den vorherigen (`left`) und den nächsten (`right`) Knoten. Wird von `ListaDE` für ihre Elemente und Wächter verwendet.

| Funktion | Beschreibung |
|---|---|
| `DNodo(E elem)` | Erzeugt einen Knoten mit dem Element `elem` und den Verknüpfungen zum vorherigen und nächsten Knoten auf `nullptr`. |
| `E getElement() override` | Gibt das im Knoten gespeicherte Element zurück. |
| `void setElement(E element)` | Ersetzt das gespeicherte Element. |
| `DNodo<E> * getLeft()` | Gibt den vorherigen Knoten zurück. |
| `DNodo<E> * getRight()` | Gibt den nächsten Knoten zurück. |
| `void setLeft(DNodo<E> * l)` | Weist `l` als vorherigen Knoten zu. |
| `void setRight(DNodo<E> * r)` | Weist `r` als nächsten Knoten zu. |
| `~DNodo()` | Leerer Destruktor: gibt weder Nachbarknoten noch das Element frei. |

## [`Estructuras/Nodos/TNodo.h`](../../FunshiEngineGL/src/Estructuras/Nodos/TNodo.h)

### `class TNodo`

Knoten eines verketteten allgemeinen Baums, der `Position<E>` implementiert: speichert das Element, den Elternknoten und eine eigene `ListaDE` mit Zeigern auf seine Kinder. Besitzt seinen Teilbaum; verwendet von `ArbolEnlazado`.

| Funktion | Beschreibung |
|---|---|
| `TNodo(E element,TNodo<E> * rootDad)` | Erzeugt einen Knoten mit `element`, mit `rootDad` als Elternknoten und leerer Kinderliste. |
| `TNodo(E element)` | Erzeugt einen Wurzelknoten mit `element`, ohne Elternknoten und mit leerer Kinderliste. |
| `~TNodo()` | Extrahiert jedes Kind rekursiv und gibt es frei und gibt anschließend die Kinderliste frei; gibt das Element nicht frei. |
| `void setRootDad(TNodo<E> * rootDad)` | Weist den Elternknoten zu. |
| `void setElement(E element)` | Ersetzt das gespeicherte Element. |
| `ListaDE<TNodo<E> * > * getChilds()` | Gibt die Kinderliste des Knotens zurück, die vom Baum aus geändert wird. |
| `TNodo<E> * getRootDad()` | Gibt den Elternknoten zurück oder `nullptr`, wenn es sich um die Wurzel handelt. |
| `E getElement() override` | Gibt das im Knoten gespeicherte Element zurück. |

## [`Estructuras/Ordenadora.h`](../../FunshiEngineGL/src/Estructuras/Ordenadora.h)

### `class Ordenadora`

Schnittstelle für ein Ordnungskriterium: deklariert `ordenBy`, um zu entscheiden, ob ein Element vor einem anderen kommt. Implementiert von `PriorityListaDE`.

| Funktion | Beschreibung |
|---|---|
| `virtual bool ordenBy(E p1,E p2) const = 0` | Rein virtuelle Methode, die `true` zurückgibt, wenn `p1` vor `p2` einzuordnen ist. |

## [`Estructuras/Position/Position.h`](../../FunshiEngineGL/src/Estructuras/Position/Position.h)

### `class Position`

Minimale Positionsschnittstelle in einer verketteten Struktur: ermöglicht das Lesen des gespeicherten Elements. Implementiert von den Knoten `DNodo`, `BNodo` und `TNodo`.

| Funktion | Beschreibung |
|---|---|
| `virtual E getElement() = 0` | Rein virtuelle Methode, die das an der Position gespeicherte Element zurückgibt. |

## [`Estructuras/Trees/ArbolesEnlazados/ArbolBinarioEnlazado.h`](../../FunshiEngineGL/src/Estructuras/Trees/ArbolesEnlazados/ArbolBinarioEnlazado.h)

### `class ArbolBinarioEnlazado`

Verketteter Binärbaum auf `BNodo<E>`-Knoten, der die Schnittstelle `Tree<E>` implementiert und binäre Operationen (`addLeft`, `addRight`, `leftOf`, `rightOf`, `hasLeft`, `hasRight`) sowie eine Preorder-Traversierung hinzufügt. Besitzt die Knoten, aber nicht die Elemente.

| Funktion | Beschreibung |
|---|---|
| `BNodo<E> * checkPosition(Position<E> * p)` | Wandelt eine Position in `BNodo<E>*` um; löst `InvalidPositionException` aus, wenn der Baum leer oder die Position null ist. |
| `void intentarAgregar(BNodo<E> * dad,BNodo<E> * hijo,bool aLaDerecha,const char * mensaje)` | Hängt `hijo` je nach `aLaDerecha` in den rechten oder linken Platz von `dad` ein; ist der Platz belegt, wird `hijo` freigegeben und `InvalidOperationException` mit `mensaje` geworfen. |
| `ArbolBinarioEnlazado()` | Erzeugt einen leeren Binärbaum. |
| `ArbolBinarioEnlazado(E e)` | Erzeugt einen Binärbaum mit einer Wurzel, die `e` enthält. |
| `~ArbolBinarioEnlazado()` | Gibt die Wurzel und kaskadierend alle Knoten des Baums frei; gibt die Elemente nicht frei. |
| `int tam() const override` | Gibt die Anzahl der Knoten des Baums zurück. |
| `bool isEmpty() const override` | Gibt `true` zurück, wenn der Baum keine Knoten hat. |
| `Position<E> * rootOfTree() override` | Gibt die Position der Wurzel zurück; wirft `EmptyTreeException`, wenn der Baum leer ist. |
| `ListaDE<Position<E> * > * childsOf(Position<E> * p) override` | Gibt eine neue Liste im Besitz des Aufrufers mit den vorhandenen Kindern von `p` zurück (zuerst links, dann rechts). |
| `Position<E> * dadOf(Position<E> * p) override` | Gibt die Position des Elternknotens von `p` zurück; löst `InvalidOperationException` aus, wenn `p` die Wurzel ist. |
| `Position<E> * leftOf(Position<E> * p)` | Gibt die Position des linken Kindes von `p` zurück oder `nullptr`, wenn es keines hat. |
| `Position<E> * rightOf(Position<E> * p)` | Gibt die Position des rechten Kindes von `p` zurück oder `nullptr`, wenn keines vorhanden ist. |
| `bool hasLeft(Position<E> * p)` | Gibt `true` zurück, wenn `p` ein linkes Kind hat. |
| `bool hasRight(Position<E> * p)` | Gibt `true` zurück, wenn `p` ein rechtes Kind hat. |
| `bool isRoot(Position<E> * p) override` | Gibt `true` zurück, wenn `p` die Wurzel des Baums ist. |
| `bool isInternal(Position<E> * p) override` | Gibt `true` zurück, wenn `p` mindestens ein Kind hat. |
| `bool isExternal(Position<E> * p) override` | Gibt `true` zurück, wenn `p` keine Kinder hat (ein Blatt ist). |
| `Position<E> * createRoot(E e) override` | Erstellt die Wurzel mit `e` und gibt sie zurück; löst `InvalidOperationException` aus, wenn bereits eine Wurzel existiert. |
| `Position<E> * addNodeChildOf(Position<E> * p,E e) override` | Fügt im ersten freien Platz von `p` (zuerst links, dann rechts) ein Kind mit `e` hinzu und gibt es zurück; löst `InvalidOperationException` aus, wenn `p` bereits zwei Kinder hat. |
| `Position<E> * addNodeChildAfterOf(Position<E> * dad,Position<E> * plChild,E e) override` | Fügt `e` als rechtes Kind von `dad` hinzu, wenn die Referenz sein linkes Kind ist. Die Validierung verwendet `dad` als Referenzknoten (fragt `plChild` nicht ab), weshalb sie `InvalidPositionException` auslöst, da `dad` nicht linkes Kind seiner selbst ist. |
| `Position<E> * addNodeChildBeforeOf(Position<E> * dad,Position<E> * prChild,E e) override` | Fügt `e` als linkes Kind von `dad` hinzu, wenn die Referenz sein rechtes Kind ist. Die Validierung verwendet `dad` als Referenzknoten (fragt `prChild` nicht ab), weshalb sie `InvalidPositionException` auslöst, da `dad` nicht rechtes Kind seiner selbst ist. |
| `Position<E> * addLeft(Position<E> * dad,E e)` | Fügt `dad` ein linkes Kind mit `e` hinzu und gibt es zurück; löst `InvalidOperationException` aus, wenn der linke Platz belegt ist. |
| `Position<E> * addRight(Position<E> * dad,E e)` | Fügt `dad` ein rechtes Kind mit `e` hinzu und gibt es zurück; löst `InvalidOperationException` aus, wenn der rechte Platz belegt ist. |
| `E deleteRoot() override` | Entfernt die Wurzel nur, wenn sie ein Blatt ist, und gibt ihr Element zurück, wobei der Baum leer bleibt; löst `InvalidOperationException` aus, wenn der Baum leer ist oder die Wurzel Kinder hat. |
| `E deleteInternalNode(Position<E> * p) override` | Entfernt einen Knoten mit Kindern und gibt sein Element zurück: das linke Kind (oder das rechte, wenn kein linkes vorhanden ist) nimmt seinen Platz ein, und hatte er beide, wird der rechte Teilbaum an den am weitesten rechts liegenden Nachkommen des linken gehängt. Löst `InvalidOperationException` aus, wenn `p` ein Blatt ist. |
| `E deleteExternalNode(Position<E> * p) override` | Entfernt ein Blatt, hängt es von seinem Elternknoten ab (oder leert den Baum, wenn es die Wurzel ist) und gibt sein Element zurück; löst `InvalidOperationException` aus, wenn `p` Kinder hat. |
| `E deleteNode(Position<E> * p) override` | Entfernt `p`, indem je nachdem, ob er Kinder hat, an `deleteInternalNode` oder `deleteExternalNode` delegiert wird, und gibt das entfernte Element zurück. |
| `Position<E> * whatIsPositionOf(E e) override` | Sucht in Preorder den ersten Knoten, dessen Element gleich `e` ist, und gibt seine Position zurück oder `nullptr`, wenn er nicht existiert, der Baum leer ist oder `e` null ist. |
| `virtual void positionToChildOf(Position<E> * dad,Position<E> * pChild)` | Verschiebt `pChild` so, dass es Kind von `dad` in dessen erstem freien Platz wird: löst es von seinem aktuellen Elternteil oder befördert, wenn es die Wurzel ist, sein erstes Kind zur Wurzel. Bewirkt nichts, wenn es bereits direktes Kind ist; wirft `InvalidOperationException`, wenn `dad` bereits zwei Kinder hat. |
| `ListaDE<Position<E> * > * preorden()` | Gibt eine neue Liste im Besitz des Aufrufers mit den Positionen des Baums in Preorder (Wurzel, links, rechts) zurück; leer, wenn der Baum keine Knoten hat. |
| `void recorridoPreOrden(BNodo<E> * node,ListaDE<Position<E> * > * lista)` | Fügt rekursiv `node` und anschließend seinen linken und rechten Teilbaum zu `lista` hinzu. |
| `Position<E> * busquedaDeElementoPreOrden(BNodo<E> * node,E e)` | Sucht rekursiv in Preorder ab `node` den Knoten, dessen Element gleich `e` ist, und gibt seine Position zurück oder `nullptr`, wenn er nicht vorkommt. |

## [`Estructuras/Trees/ArbolesEnlazados/ArbolEnlazado.h`](../../FunshiEngineGL/src/Estructuras/Trees/ArbolesEnlazados/ArbolEnlazado.h)

### `class ArbolEnlazado`

Verketteter allgemeiner Baum auf `TNodo<E>`-Knoten, der `Tree<E>` implementiert; jeder Knoten speichert seine Kinder geordnet in einer `ListaDE`. Beim Entfernen eines Knotens mit Kindern nimmt das erste Kind seinen Platz ein und übernimmt seine Geschwister; besitzt die Knoten, aber nicht die Elemente.

| Funktion | Beschreibung |
|---|---|
| `TNodo<E> * checkPosition(Position<E> * p)` | Prüft eine Position und wandelt sie in `TNodo<E>*` um: löst `InvalidPositionException` aus, wenn der Baum leer ist, die Position oder ihr Element null sind oder ein Nicht-Wurzelknoten nicht in der Kinderliste seines Elternknotens steht. |
| `ArbolEnlazado()` | Erzeugt einen leeren Baum. |
| `ArbolEnlazado(E e)` | Erzeugt einen Baum mit einer Wurzel, die `e` enthält. |
| `~ArbolEnlazado()` | Gibt die Wurzel und rekursiv alle Knoten des Baums frei; gibt die Elemente nicht frei. |
| `int tam() const override` | Gibt die Anzahl der Knoten des Baums zurück. |
| `bool isEmpty() const override` | Gibt `true` zurück, wenn der Baum keine Knoten hat. |
| `Position<E> * rootOfTree() override` | Gibt die Position der Wurzel zurück; wirft `EmptyTreeException`, wenn der Baum leer ist. |
| `ListaDE<Position<E> * > * childsOf(Position<E> * p) override` | Gibt eine neue Liste im Besitz des Aufrufers mit den Positionen der Kinder von `p` in Reihenfolge zurück; löst `InvalidOperationException` aus, wenn `p` ein Blatt ist. |
| `Position<E> * dadOf(Position<E> * p) override` | Gibt die Position des Elternknotens von `p` zurück; löst `InvalidOperationException` aus, wenn `p` die Wurzel ist. |
| `bool isRoot(Position<E> * p) override` | Gibt `true` zurück, wenn `p` die Wurzel des Baums ist. |
| `bool isInternal(Position<E> * p) override` | Gibt `true` zurück, wenn `p` mindestens ein Kind hat. |
| `bool isExternal(Position<E> * p) override` | Gibt `true` zurück, wenn `p` keine Kinder hat. |
| `Position<E> * createRoot(E e) override` | Erstellt die Wurzel mit `e` und gibt sie zurück; löst `InvalidOperationException` aus, wenn bereits eine Wurzel existiert. |
| `Position<E> * addNodeChildOf(Position<E> * p,E e) override` | Fügt am Ende der Kinderliste von `p` ein neues Kind mit `e` hinzu und gibt seine Position zurück. |
| `Position<E> * addNodeChildAfterOf(Position<E> * dad,Position<E> * plChild,E e) override` | Fügt `e` als Kind von `dad` nach einem Referenzkind ein. Die Validierung verwendet `dad` als Referenzkind (fragt `plChild` nicht ab), weshalb sie `InvalidPositionException` auslöst, da `dad` nicht Kind seiner selbst ist. |
| `Position<E> * addNodeChildBeforeOf(Position<E> * dad,Position<E> * prChild,E e) override` | Fügt `e` als Kind von `dad` vor einem Referenzkind ein. Die Validierung verwendet `dad` als Referenzkind (fragt `prChild` nicht ab), weshalb sie `InvalidPositionException` auslöst, da `dad` nicht Kind seiner selbst ist. |
| `E deleteRoot() override` | Entfernt die Wurzel und gibt ihr Element zurück: hat sie Kinder, wird das erste zur neuen Wurzel und übernimmt die übrigen; ist sie ein Blatt, bleibt der Baum leer. Löst `InvalidOperationException` aus, wenn der Baum leer ist. |
| `E deleteInternalNode(Position<E> * p) override` | Entfernt einen Knoten mit Kindern und gibt sein Element zurück: das erste Kind nimmt seinen Platz in der Geschwisterliste ein (oder wird zur Wurzel) und übernimmt die übrigen Kinder. Löst `InvalidOperationException` aus, wenn `p` ein Blatt ist. |
| `E deleteExternalNode(Position<E> * p) override` | Entfernt ein Blatt, nimmt es aus der Kinderliste seines Elternknotens (oder leert den Baum, wenn es die Wurzel ist) und gibt sein Element zurück; löst `InvalidOperationException` aus, wenn `p` Kinder hat. |
| `E deleteNode(Position<E> * p) override` | Entfernt `p`, indem je nachdem, ob er Kinder hat, an `deleteInternalNode` oder `deleteExternalNode` delegiert wird, und gibt das entfernte Element zurück. |
| `Position<E> * whatIsPositionOf(E e) override` | Sucht in Preorder den Knoten, dessen Element gleich `e` ist, und gibt seine Position zurück oder `nullptr`, wenn er nicht existiert, der Baum leer ist oder `e` null ist. |
| `virtual void positionToChildOf(Position<E> * dad,Position<E> * pChild)` | Verschiebt `pChild` an das Ende der Kinderliste von `dad` und entfernt es von seinem aktuellen Elternteil; bewirkt nichts, wenn `dad` `pChild` selbst oder einer seiner Nachkommen ist, um keine Zyklen zu bilden. |
| `template<typename Visitante> void recorrerDescendientesPreorden(Visitante && visitar)` | Durchläuft in Preorder die Knoten unterhalb der Wurzel (die Wurzel wird nicht besucht) und ruft für jeden `visitar(elementoPadre, elementoHijo)` auf, mit den Geschwistern in der Reihenfolge ihrer Kinderliste. Liest die Knoten direkt: prüft nicht jede Position mit `checkPosition`, erzeugt keine temporären Kinderlisten und verwendet einen eigenen Stapel statt Rekursion. Der Besucher darf den Baum nicht verändern. |
| `bool busquedaDePositionPreOrden(TNodo<E> * root,TNodo<E> * e)` | Gibt `true` zurück, wenn der Knoten `e` `root` oder ein Nachkomme davon ist, wobei der Teilbaum in Preorder durchlaufen wird. |
| `Position<E> * busquedaDeElementoPreOrden(Position<E> * root,E e)` | Sucht rekursiv in Preorder ab `root` den Knoten, dessen Element gleich `e` ist, und gibt seine Position zurück oder `nullptr`, wenn er nicht vorkommt. |

### `struct ArbolEnlazado::recorrerDescendientesPreorden::Marco`

Eintrag des expliziten Stapels von `recorrerDescendientesPreorden`: der Elternknoten, seine Liste der Kinder und die Position des nächsten zu besuchenden Kindes.

## [`Estructuras/Trees/Heap/Heap.h`](../../FunshiEngineGL/src/Estructuras/Trees/Heap/Heap.h)

### `class Heap`

Schnittstelle einer Prioritätswarteschlange (Heap) über `E`: Einfügen, Abfragen und Entnehmen des Extremwerts, Größe und Leeren. `MinHeap` hält das kleinste Element oben, `MaxHeap` das größte.

| Funktion | Beschreibung |
|---|---|
| `virtual ~Heap() = default` | Virtueller Standarddestruktor. |
| `virtual bool isEmpty() const = 0` | Rein virtuelle Methode, die `true` zurückgibt, wenn der Heap leer ist. |
| `virtual int tam() const = 0` | Rein virtuelle Methode, die die Anzahl der Elemente zurückgibt. |
| `virtual void push(E e) = 0` | Rein virtuelle Methode, die `e` unter Wahrung der Heap-Eigenschaft einfügt. |
| `virtual E top() const = 0` | Rein virtuelle Methode, die das extreme Element zurückgibt, ohne es zu entnehmen. |
| `virtual E pop() = 0` | Rein virtuelle Methode, die das extreme Element entnimmt und zurückgibt. |
| `virtual void clear() = 0` | Rein virtuelle Methode, die alle Elemente entfernt. |

## [`Estructuras/Trees/Heap/MaxHeap.h`](../../FunshiEngineGL/src/Estructuras/Trees/Heap/MaxHeap.h)

### `class MaxHeap`

Binärer Max-Heap, gespeichert in einem `std::vector<E>`: das größte Element liegt an der Spitze. `push` und `pop` kosten O(log n) und `top` O(1); die Elemente werden mit `operator<` verglichen.

| Funktion | Beschreibung |
|---|---|
| `static int indicePadre(int i)` | Gibt den Index des Elternteils des Knotens `i` im Vektor zurück, `(i - 1) / 2`. |
| `static int indiceHijoIzq(int i)` | Gibt den Index des linken Kindes des Knotens `i` zurück, `2 * i + 1`. |
| `static int indiceHijoDer(int i)` | Gibt den Index des rechten Kindes des Knotens `i` zurück, `2 * i + 2`. |
| `void siftUp(int i)` | Hebt das Element mit dem Index `i` an, indem es mit seinem Elternelement vertauscht wird, solange das Elternelement kleiner ist. |
| `void siftDown(int i)` | Senkt das Element mit dem Index `i` ab, indem es mit seinem größeren Kind vertauscht wird, solange ein Kind größer als es ist. |
| `MaxHeap() = default` | Standardkonstruktor: erzeugt einen leeren Heap. |
| `bool isEmpty() const override` | Gibt `true` zurück, wenn der Heap keine Elemente hat. |
| `int tam() const override` | Gibt die Anzahl der Elemente des Heaps zurück. |
| `void push(E e) override` | Hängt `e` an das Ende des Vektors an und lässt es bis zu seiner Position aufsteigen. |
| `E top() const override` | Gibt das größte Element zurück, ohne es zu entnehmen; ein `assert` verlangt, dass der Heap nicht leer ist. |
| `E pop() override` | Entnimmt das größte Element und gibt es zurück: verschiebt das letzte an die Spitze und lässt es absinken, bis die Eigenschaft wiederhergestellt ist; ein `assert` verlangt, dass er nicht leer ist. |
| `void clear() override` | Entfernt alle Elemente des Vektors. |

## [`Estructuras/Trees/Heap/MinHeap.h`](../../FunshiEngineGL/src/Estructuras/Trees/Heap/MinHeap.h)

### `class MinHeap`

Binärer Min-Heap, gespeichert in einem `std::vector<E>`: das kleinste Element liegt an der Spitze. `push` und `pop` kosten O(log n) und `top` O(1); die Elemente werden mit `operator<` verglichen.

| Funktion | Beschreibung |
|---|---|
| `static int indicePadre(int i)` | Gibt den Index des Elternteils des Knotens `i` im Vektor zurück, `(i - 1) / 2`. |
| `static int indiceHijoIzq(int i)` | Gibt den Index des linken Kindes des Knotens `i` zurück, `2 * i + 1`. |
| `static int indiceHijoDer(int i)` | Gibt den Index des rechten Kindes des Knotens `i` zurück, `2 * i + 2`. |
| `void siftUp(int i)` | Hebt das Element mit dem Index `i` an, indem es mit seinem Elternelement vertauscht wird, solange es kleiner als dieses ist. |
| `void siftDown(int i)` | Senkt das Element mit dem Index `i` ab, indem es mit seinem kleineren Kind vertauscht wird, solange ein Kind kleiner als es ist. |
| `MinHeap() = default` | Standardkonstruktor: erzeugt einen leeren Heap. |
| `bool isEmpty() const override` | Gibt `true` zurück, wenn der Heap keine Elemente hat. |
| `int tam() const override` | Gibt die Anzahl der Elemente des Heaps zurück. |
| `void push(E e) override` | Hängt `e` an das Ende des Vektors an und lässt es bis zu seiner Position aufsteigen. |
| `E top() const override` | Gibt das kleinste Element zurück, ohne es zu entnehmen; ein `assert` verlangt, dass der Heap nicht leer ist. |
| `E pop() override` | Entnimmt das kleinste Element und gibt es zurück: verschiebt das letzte an die Spitze und lässt es absinken, bis die Eigenschaft wiederhergestellt ist; ein `assert` verlangt, dass er nicht leer ist. |
| `void clear() override` | Entfernt alle Elemente des Vektors. |

## [`Estructuras/Trees/Tree.h`](../../FunshiEngineGL/src/Estructuras/Trees/Tree.h)

### `class Tree`

Generische Baumschnittstelle über Positionen: Abfragen von Größe, Wurzel, Kindern, Elternknoten und Knotentyp, Suche nach Element, Einfügen und Entfernen von Knoten. Implementiert von `ArbolEnlazado` (allgemeiner Baum) und `ArbolBinarioEnlazado`.

| Funktion | Beschreibung |
|---|---|
| `virtual int tam() const = 0` | Rein virtuelle Methode, die die Anzahl der Knoten zurückgibt. |
| `virtual bool isEmpty() const = 0` | Rein virtuelle Methode, die `true` zurückgibt, wenn der Baum leer ist. |
| `virtual Position<E> * rootOfTree() = 0` | Rein virtuelle Methode, die die Position der Wurzel zurückgibt. |
| `virtual ListaDE<Position<E> * > * childsOf(Position<E> * p) = 0` | Rein virtuelle Methode, die eine Liste mit den Positionen der Kinder von `p` zurückgibt. |
| `virtual Position<E> * dadOf(Position<E> * p) = 0` | Rein virtuelle Methode, die die Position des Elternknotens von `p` zurückgibt. |
| `virtual Position<E> * whatIsPositionOf(E e) = 0` | Rein virtuelle Methode, die die Position des Knotens zurückgibt, der `e` enthält. |
| `virtual bool isRoot(Position<E> * p) = 0` | Rein virtuelle Methode, die angibt, ob `p` die Wurzel ist. |
| `virtual bool isInternal(Position<E> * p) = 0` | Rein virtuelle Methode, die angibt, ob `p` Kinder hat. |
| `virtual bool isExternal(Position<E> * p) = 0` | Rein virtuelle Methode, die angibt, ob `p` ein Blatt ist. |
| `virtual Position<E> * createRoot(E e) = 0` | Rein virtuelle Methode, die die Wurzel mit `e` erstellt und ihre Position zurückgibt. |
| `virtual Position<E> * addNodeChildOf(Position<E> * p,E e) = 0` | Rein virtuelle Methode, die `p` ein Kind mit `e` hinzufügt und seine Position zurückgibt. |
| `virtual Position<E> * addNodeChildAfterOf(Position<E> * dad,Position<E> * plChild,E e) = 0` | Rein virtuelle Methode, die `dad` nach dem Kind `plChild` ein Kind mit `e` hinzufügt. |
| `virtual Position<E> * addNodeChildBeforeOf(Position<E> * dad,Position<E> * prChild,E e) = 0` | Rein virtuelle Methode, die `dad` vor dem Kind `prChild` ein Kind mit `e` hinzufügt. |
| `virtual void positionToChildOf(Position<E> * dad,Position<E> * pChild) = 0` | Rein virtuelle Methode, die `pChild` zum Kind von `dad` macht. |
| `virtual E deleteRoot() = 0` | Rein virtuelle Methode, die die Wurzel entfernt und ihr Element zurückgibt. |
| `virtual E deleteInternalNode(Position<E> * p) = 0` | Rein virtuelle Methode, die einen Knoten mit Kindern entfernt und sein Element zurückgibt. |
| `virtual E deleteExternalNode(Position<E> * p) = 0` | Rein virtuelle Methode, die ein Blatt entfernt und sein Element zurückgibt. |
| `virtual E deleteNode(Position<E> * p) = 0` | Rein virtuelle Methode, die den Knoten `p` entfernt, ob Blatt oder innerer Knoten, und sein Element zurückgibt. |
