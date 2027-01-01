# API-Referenz — GestorDeArchivos

[Español](GestorDeArchivos.md) · [English](GestorDeArchivos.en.md) · [Português](GestorDeArchivos.pt.md) · [Русский](GestorDeArchivos.ru.md) · **Deutsch** · [日本語](GestorDeArchivos.ja.md)

Dateisystemzugriff für den Explorer des Editors: Baut mit `std::filesystem` einen verketteten Baum aus Ordnern und Dateien eines Projekts auf und bietet Operationen zum Erstellen, Löschen, Kopieren, Umbenennen und Verschieben. Enthält die Hierarchie `File`/`Carpeta`, die die Knoten des Baums bildet, und `Binario`, einen Wrapper zum Öffnen von Binärdateien zum Lesen oder Schreiben.

Jede Datei von `FunshiEngineGL/src/` wird mit ihren Klassen, Structs, Unions und Enums aufgeführt; unter jedem Typ listet eine Tabelle alle seine Memberfunktionen. Funktionen, die zu keinem Typ gehören (frei, auf Namespace-Ebene oder dateiintern), stehen am Ende jeder Datei.

## [`GestorDeArchivos/Binario.h`](../../FunshiEngineGL/src/GestorDeArchivos/Binario.h)

### `class Binario`

Wrapper einer über ihren Pfad identifizierten Binärdatei, der einen bei Bedarf erzeugten `std::ofstream` und `std::ifstream` zum Schreiben oder Lesen besitzt. Nicht kopierbar. Er kann auch in einen bereits geöffneten externen `std::ostream`/`std::istream` (zum Beispiel im Speicher), den er nicht besitzt, schreiben oder daraus lesen, mit denselben Bytes wie in der Datei.

| Funktion | Beschreibung |
|---|---|
| `explicit Binario(std::string path)` | Speichert den Pfad der Datei, ohne einen Stream zu öffnen. |
| `explicit Binario(std::ostream & salida)` | Verwendet `salida` als Schreibstrom, ohne ihn zu besitzen, ohne Pfad (`getPath()` gibt eine leere Zeichenkette zurück). Der Strom muss bis `ofCloseBinary()` bestehen. |
| `explicit Binario(std::istream & entrada)` | Verwendet `entrada` als Lesestrom, ohne ihn zu besitzen, ohne Pfad (`getPath()` gibt eine leere Zeichenkette zurück). Der Strom muss bis `ifCloseBinary()` bestehen. |
| `~Binario()` | Schließt die erstellten Schreib- und Lese-Streams und gibt sie frei. |
| `Binario(const Binario &) = delete` | Gelöschter Kopierkonstruktor: `Binario` kann nicht kopiert werden. |
| `Binario & operator =(const Binario &) = delete` | Gelöschter Kopierzuweisungsoperator: `Binario` kann nicht kopiert werden. |
| `std::string getPath()` | Gibt den Pfad der Datei zurück. |
| `bool ofOpenBinary()` | Verwirft den vorherigen Schreibstrom und öffnet einen neuen im Binärmodus, wobei die Datei gekürzt wird. Gibt `false` zurück und meldet es über `std::cerr`, wenn sie nicht geöffnet werden kann; in diesem Fall bleibt die vorhandene Datei unverändert. Mit einem externen Strom öffnet er nichts und gibt zurück, ob der Strom in gutem Zustand ist. |
| `bool ifOpenBinary()` | Verwirft den vorherigen Lesestrom und öffnet einen neuen im Binärmodus. Gibt `false` zurück und meldet es über `std::cerr`, wenn sie nicht geöffnet werden kann. Mit einem externen Strom öffnet er nichts und gibt zurück, ob der Strom in gutem Zustand ist. |
| `void ofCloseBinary()` | Schließt den Schreibstrom, falls vorhanden, ohne ihn freizugeben. Einen externen Strom leert er mit `flush()` und gibt ihn ab, ohne ihn zu schließen. |
| `void ifCloseBinary()` | Schließt den Lesestrom, falls vorhanden, ohne ihn freizugeben. Einen externen Strom gibt er ab, ohne ihn zu schließen. |
| `std::ofstream * getOfBinariFile()` | Gibt den Datei-Schreibstrom zurück (im Besitz von `Binario`) oder `nullptr`, wenn er nie geöffnet wurde oder ein externer Strom verwendet wird. |
| `std::ifstream * getIfBinariFile()` | Gibt den Datei-Lesestrom zurück (im Besitz von `Binario`) oder `nullptr`, wenn er nie geöffnet wurde oder ein externer Strom verwendet wird. |
| `std::ostream * getSalida()` | Gibt den aktuellen Schreibstrom zurück: den externen oder den der Datei (auch wenn sie nicht geöffnet werden konnte); `nullptr`, wenn keiner vorhanden ist. |
| `std::istream * getEntrada()` | Gibt den aktuellen Lesestrom zurück: den externen oder den der Datei (auch wenn sie nicht geöffnet werden konnte); `nullptr`, wenn keiner vorhanden ist. |
| `bool salidaAbierta() const` | Gibt an, ob ein nutzbarer Schreibstrom vorhanden ist: der externe oder die geöffnete Datei. |
| `bool entradaAbierta() const` | Gibt an, ob ein nutzbarer Lesestrom vorhanden ist: der externe oder die geöffnete Datei. |

## [`GestorDeArchivos/Carpeta.h`](../../FunshiEngineGL/src/GestorDeArchivos/Carpeta.h)

### `class Carpeta`

Ordnerknoten des Dateibaums, abgeleitet von `File`, mit einem Kennzeichen, ob er im Explorer geöffnet (aufgeklappt) ist.

| Funktion | Beschreibung |
|---|---|
| `explicit Carpeta(std::string pathName)` | Konstruiert den Ordner mit seinem Namen und lässt ihn geschlossen. |
| `bool isOpen()` | Gibt `true` zurück, wenn der Ordner als geöffnet markiert ist. |
| `void setStateOpenOrClose(bool open)` | Markiert den Ordner als geöffnet oder geschlossen. |

## [`GestorDeArchivos/File.h`](../../FunshiEngineGL/src/GestorDeArchivos/File.h)

### `class File`

Basisknoten des Dateibaums: speichert den Namen des Elements und den Pfad des Ordners, der es enthält. `Carpeta` spezialisiert ihn für Verzeichnisse.

| Funktion | Beschreibung |
|---|---|
| `explicit File(std::string pathName)` | Konstruiert den Knoten mit seinem Namen und einem leeren übergeordneten Pfad. |
| `virtual ~File() = default` | Virtueller Standarddestruktor. |
| `virtual std::string getPathRoot()` | Gibt den Pfad des Ordners zurück, der das Element enthält. |
| `virtual std::string getPathName()` | Gibt den Namen des Elements zurück. |
| `virtual void setPathRoot(std::string pathRoot)` | Weist den Pfad des Ordners zu, der das Element enthält. |

## [`GestorDeArchivos/GestorDeArchivos.h`](../../FunshiEngineGL/src/GestorDeArchivos/GestorDeArchivos.h)

### `class GestorDeArchivos`

Dateisystemverwaltung des Explorers: baut einen `ArbolEnlazado<File*>` mit den Ordnern und Dateien eines Projekts auf (ohne symbolischen Links zu folgen) und führt Festplattenoperationen mit `std::filesystem` aus. Besitzt den Baum, den sie aufbaut, und gibt die `File*` seiner Knoten frei; nicht kopierbar.

| Funktion | Beschreibung |
|---|---|
| `void recorrerDir(const std::string & path,Position<File * > * parent)` | Durchläuft rekursiv das Verzeichnis `path` und fügt als Kinder von `parent` pro Eintrag einen `Carpeta` oder eine `File` mit ihrem enthaltenden Pfad hinzu. Lässt symbolische Links und fehlerhafte Einträge aus und bewirkt nichts, wenn das Verzeichnis nicht geöffnet werden kann. |
| `void liberarPreOrden(ArbolEnlazado<File * > * arbol,Position<File * > * p)` | Gibt in Preorder die `File*` des bei `p` beginnenden Teilbaums frei, ohne die Knoten des Baums zu zerstören. |
| `bool compareTreesByPath(ArbolEnlazado<File * > * first,ArbolEnlazado<File * > * second)` | Gibt `true` zurück, wenn beide Bäume dieselbe Struktur mit gleichen Namen und Pfaden in jedem Knoten haben; zwei leere Bäume sind gleich. |
| `bool preOrdenNoExaustivo(ArbolEnlazado<File * > * first,ArbolEnlazado<File * > * second,Position<File * > * left,Position<File * > * right)` | Vergleicht rekursiv in Preorder die Teilbäume von `left` und `right` (Name, Pfad, Anzahl und Reihenfolge der Kinder) und gibt beim ersten Unterschied `false` zurück. |
| `explicit GestorDeArchivos(std::string pathProyect,std::string rootName="FunshiEngine-DATA")` | Erzeugt einen leeren Baum und baut ihn mit `setTreeFilePath` aus `pathProyect` auf, wobei `rootName` (standardmäßig "FunshiEngine-DATA") als Name der Wurzel verwendet wird. |
| `~GestorDeArchivos()` | Gibt die `File*` aller Knoten und den Baum frei. |
| `GestorDeArchivos(const GestorDeArchivos &) = delete` | Gelöschter Kopierkonstruktor: `GestorDeArchivos` kann nicht kopiert werden. |
| `GestorDeArchivos & operator =(const GestorDeArchivos &) = delete` | Gelöschter Kopierzuweisungsoperator: `GestorDeArchivos` kann nicht kopiert werden. |
| `ArbolEnlazado<File * > * getTreeFilePath()` | Gibt den aktuellen Dateibaum zurück (Eigentum des Managers). |
| `bool setTreeFilePath(const std::string & path,std::string name)` | Baut den Baum ab `path` mit einer Wurzel `Carpeta` namens `name` neu auf (oder mit dem aktuellen Namen, wenn dieser leer ist). Unterscheidet sich das Ergebnis vom vorherigen Baum, wird dieser ersetzt, der alte freigegeben und `true` zurückgegeben; ist es identisch, wird der neue verworfen und `false` zurückgegeben. |
| `const std::string & getRootName() const` | Gibt den Namen des Wurzelordners des Baums zurück. |
| `bool eliminarCarpeta(const std::string & path)` | Entfernt den Ordner oder die Datei unter `path` rekursiv. Gibt `true` zurück, wenn kein Fehler auftrat und mindestens ein Element gelöscht wurde. |
| `bool eliminarArchivo(const std::string & path)` | Entfernt die reguläre Datei unter `path`. Gibt `false` zurück, wenn der Pfad leer ist, keine reguläre Datei ist oder das Löschen fehlschlägt. |
| `bool crearCarpeta(const std::string & path)` | Erstellt das Verzeichnis unter `path`. Gibt `false` zurück, wenn der Pfad leer ist, bereits existierte oder das System die Erstellung ablehnt. |
| `bool crearArchivo(const std::string & path,const std::string & contenido)` | Erstellt oder kürzt die Datei unter `path` im Binärmodus und schreibt `contenido`. Gibt `false` zurück, wenn der Pfad leer ist oder das Öffnen oder Schreiben fehlschlägt. |
| `bool copiarCarpeta(const std::string & origen,const std::string & destino)` | Kopiert `origen` rekursiv nach `destino` und überschreibt vorhandene Dateien. Gibt `false` zurück, wenn ein Pfad leer ist, das Ziel innerhalb der Quelle liegt oder das Kopieren fehlschlägt bzw. kein Verzeichnis in `destino` hinterlässt. |
| `bool copiarArchivo(const std::string & origen,const std::string & destino)` | Kopiert die Datei `origen` nach `destino` und überschreibt sie, falls sie existiert. Gibt `false` zurück, wenn ein Pfad leer ist oder das Kopieren fehlschlägt. |
| `bool renombrar(const std::string & ruta,const std::string & nuevoNombre)` | Benennt das Element von `ruta` innerhalb desselben Ordners in `nuevoNombre` um. Gibt `false` zurück, wenn ein Argument leer ist, der Name `/` oder `\` enthält, das Ziel existiert und ein anderes Element ist oder die Umbenennung fehlschlägt. |
| `bool mover(const std::string & origen,const std::string & destino)` | Verschiebt eine Datei oder einen Ordner mit `rename` an den vollständigen Pfad `destino` und kopiert, falls dies fehlschlägt (zum Beispiel zwischen Datenträgern), und löscht die Quelle. Gibt `false` zurück, wenn die Quelle nicht existiert, das Ziel bereits existiert, ein Ordner in sich selbst verschoben würde oder die Operation fehlschlägt. |

## [`GestorDeArchivos/GestorDeArchivos.cpp`](../../FunshiEngineGL/src/GestorDeArchivos/GestorDeArchivos.cpp)

### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `bool destinoDentroDelOrigen(const std::filesystem::path & origen,const std::filesystem::path & destino)` | Gibt `true` zurück, wenn der lexikalisch normalisierte Zielpfad innerhalb des Quellpfads liegt oder mit ihm übereinstimmt (komponentenweiser Vergleich mit `rutaBajo`). |
