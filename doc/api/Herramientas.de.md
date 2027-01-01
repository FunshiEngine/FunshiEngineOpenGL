# API-Referenz — Herramientas

[Español](Herramientas.md) · [English](Herramientas.en.md) · [Português](Herramientas.pt.md) · [Русский](Herramientas.ru.md) · **Deutsch** · [日本語](Herramientas.ja.md)

Übergreifende Hilfsfunktionen der Engine: Laden und Cachen von Oberflächensymbolen, Auflösung von Ressourcenordnern relativ zur ausführbaren Datei, Validierung von aus Binärdateien gelesenen Längen, plattformabhängiger Pfadvergleich, portable Namen von RTTI-Typen, Material-Presets und die generische Baumtraversierung zum Zeichnen von Hierarchien mit ImGui.

Jede Datei von `FunshiEngineGL/src/` wird mit ihren Klassen, Structs, Unions und Enums aufgeführt; unter jedem Typ listet eine Tabelle alle seine Memberfunktionen. Funktionen, die zu keinem Typ gehören (frei, auf Namespace-Ebene oder dateiintern), stehen am Ende jeder Datei.

## [`Herramientas/IconosGUI/CatalogoIconos.h`](../../FunshiEngineGL/src/Herramientas/IconosGUI/CatalogoIconos.h)

### `class CatalogoIconos`

Implementierung von `IResolutorIconos`, die eine `IReglaIcono` (welche Datei jedem Komponententyp entspricht) mit `IconosGUI` kombiniert (das diese Datei bei Bedarf als Textur lädt). Ist der Symbolauflöser für Komponenten, den die GUI verwendet.

| Funktion | Beschreibung |
|---|---|
| `CatalogoIconos(IconosGUI & iconos,const IReglaIcono & regla)` | Konstruiert den Katalog und speichert nicht besitzende Zeiger auf die Symbolverwaltung und die Regel. |
| `ImTextureID iconoPara(const std::string & tipo) const override` | Ermittelt aus der Regel den Symbolpfad des Komponententyps und lädt ihn über `IconosGUI::getIconoComponente`. Gibt `ImTextureID_Invalid` zurück, wenn die Regel oder der Manager fehlt, der Typ kein Symbol hat oder das Bild nicht geladen werden konnte. |

## [`Herramientas/IconosGUI/IReglaIcono.h`](../../FunshiEngineGL/src/Herramientas/IconosGUI/IReglaIcono.h)

### `class IReglaIcono`

Schnittstelle, die entscheidet, welche Symboldatei jedem Komponententyp entspricht, und einen Pfad relativ zum Bilderordner zurückgibt. Ist CPU-Logik ohne grafische Abhängigkeiten; `ReglaIconoCatalogo` implementiert sie durch Abfrage von `CatalogoComponentes`.

| Funktion | Beschreibung |
|---|---|
| `virtual ~IReglaIcono() = default` | Virtueller Standarddestruktor. |
| `virtual std::string rutaIconoPara(const std::string & tipo) const = 0` | Rein virtuelle Methode, die den Pfad des Symbols des Komponententyps relativ zum Bildordner der Engine zurückgibt oder eine leere Zeichenkette, wenn der Typ kein Symbol hat. |

## [`Herramientas/IconosGUI/IResolutorIconos.h`](../../FunshiEngineGL/src/Herramientas/IconosGUI/IResolutorIconos.h)

### `class IResolutorIconos`

Schnittstelle, die das Symbol eines Komponententyps zur Textur `ImTextureID` auflöst, die die GUI zeichnet, und den Inspektor vom Grafik-Backend und von der Symbolverwaltung isoliert. Implementiert von `CatalogoIconos`.

| Funktion | Beschreibung |
|---|---|
| `virtual ~IResolutorIconos() = default` | Virtueller Standarddestruktor. |
| `virtual ImTextureID iconoPara(const std::string & tipo) const = 0` | Rein virtuelle Methode, die die Textur des Symbols des Komponententyps zurückgibt oder `ImTextureID_Invalid`, wenn er kein Symbol hat oder das Bild nicht geladen werden konnte. |

## [`Herramientas/IconosGUI/IconosGUI.h`](../../FunshiEngineGL/src/Herramientas/IconosGUI/IconosGUI.h)

### `class IconosGUI`

Verwaltung der Symboltexturen des Editors. Lädt bei der Initialisierung das Logo und die übrigen Symbole (Explorer, Menüleiste, Dateiendungen und Komponenten) bei Bedarf, legt sie als Texturen des aktiven Grafik-Backends im Cache ab und übergibt sie als `ImTextureID` an ImGui.

| Funktion | Beschreibung |
|---|---|
| `IconosGUI()` | Standardkonstruktor: lässt die Verwaltung uninitialisiert, ohne Logo und mit leerem Cache. |
| `~IconosGUI()` | Zerstört im aktiven Grafik-Backend die Logotextur und alle gecachten Texturen und leert den Cache und das Register fehlgeschlagener Symbole. |
| `void init()` | Lädt das Logo der Engine (`Logo/FunshiEngineGL_Isotipo_Blanco.png`), registriert seine Abmessungen mit einer Mindesthöhe von 1 und markiert den Manager als initialisiert. Spätere Aufrufe bewirken nichts. |
| `bool estaInicializado() const` | Gibt `true` zurück, wenn `init` bereits aufgerufen wurde. |
| `ImTextureID getIconoCarpeta() const` | Gibt die Textur des Ordnersymbols (`File-Image/folder.png`) zurück und lädt sie bei Bedarf. |
| `ImTextureID getIconoArchivo() const` | Gibt die Textur des generischen Dateisymbols (`File-Image/file.png`) zurück und lädt sie bei Bedarf. |
| `ImTextureID getIconoCpp() const` | Gibt die Textur des C++-Quelltextsymbols (`File-Image/cpp.png`) zurück und lädt sie bei Bedarf. |
| `ImTextureID getIconoHpp() const` | Gibt die Textur des C++-Header-Symbols (`File-Image/hpp.png`) zurück und lädt sie bei Bedarf. |
| `ImTextureID getIconoJava() const` | Gibt die Textur des Java-Quelltextsymbols (`File-Image/java.png`) zurück und lädt sie bei Bedarf. |
| `ImTextureID getIconoGameObject() const` | Gibt die Textur des `GameObject`-Symbols des Inspektors (`GUI-Image/Inspector/cubo.png`) zurück und lädt sie bei Bedarf. |
| `ImTextureID getIconoEscena() const` | Gibt die Textur des Szenensymbols des Inspektors zurück und lädt sie bei Bedarf. |
| `ImTextureID getIconoLogo() const` | Gibt die in `init` geladene Textur des Engine-Logos zurück oder `ImTextureID_Invalid`, wenn sie nicht geladen wurde. |
| `ImTextureID getIconoDepuracion() const` | Gibt die Textur der Debug-Schaltfläche der Menüleiste zurück und lädt sie bei Bedarf. |
| `ImTextureID getIconoPlay() const` | Gibt die Textur der Wiedergabe-Schaltfläche der Menüleiste zurück und lädt sie bei Bedarf. |
| `ImTextureID getIconoPausa() const` | Gibt die Textur der Pause-Schaltfläche der Menüleiste zurück und lädt sie bei Bedarf. |
| `ImTextureID getIconoReset() const` | Gibt die Textur der Neustart-Schaltfläche der Menüleiste zurück und lädt sie bei Bedarf. |
| `ImTextureID getIconoStop() const` | Gibt die Textur der Stopp-Schaltfläche der Menüleiste zurück und lädt sie bei Bedarf. |
| `float aspectoLogo() const` | Gibt das Seitenverhältnis Breite/Höhe des Logos zurück oder 1, wenn es nicht geladen wurde. |
| `ImTextureID getIconoPorExtension(const std::string & extension) const` | Gibt die Textur des Symbols zurück, das der Dateierweiterung entspricht (in Kleinbuchstaben verglichen): C/C++/Java-Quelltexte, Modelle, Bilder, Audio, Schriftarten, Daten und komprimierte Dateien; `.fnep` verwendet das Logo und eine unbekannte Erweiterung das generische Dateisymbol. |
| `ImTextureID getIconoComponente(const std::string & rutaRelativa)` | Gibt die Textur des durch seinen relativen Pfad zum Bilderordner angegebenen Komponentensymbols zurück und lädt sie beim ersten Mal und speichert sie im Cache. |
| `static ImTextureID aImTexture(Rendering::Backend::Handle handle)` | Wandelt ein Textur-Handle des Backends in die von ImGui verwendete `ImTextureID` um, indem es den Deskriptor beim aktiven Backend anfordert. Gibt `ImTextureID_Invalid` zurück, wenn das Handle ungültig ist oder das Backend keinen Deskriptor liefert. |
| `static Rendering::Backend::Handle cargarPNG(const char * nombrePNG)` | Lädt ein PNG aus dem Bilderordner als Textur des Backends und verwirft seine Abmessungen; delegiert an die Überladung mit Breite und Höhe. |
| `static Rendering::Backend::Handle cargarPNG(const char * nombrePNG,int * ancho,int * alto)` | Löst den Pfad des PNG mit `RutasIconos` auf, dekodiert es mit stb_image nach RGBA, erstellt im aktiven Backend eine 2D-Textur mit Mipmaps und schreibt Breite und Höhe. Gibt das Handle zurück oder `kInvalidHandle` (mit Meldung in `stderr`), wenn die Datei nicht existiert, nicht dekodiert werden kann oder die Textur nicht erstellt wird. |
| `ImTextureID obtenerIcono(const std::string & rutaRelativa) const` | Gibt die Textur des Symbols dieses relativen Pfads aus dem Cache zurück; ist sie nicht vorhanden, wird sie geladen und gespeichert. Fehlgeschlagene Pfade werden gemerkt, um sie nicht erneut zu versuchen, und liefern `ImTextureID_Invalid`, ebenso wie ein leerer Pfad. |

## [`Herramientas/IconosGUI/ReglaIconoCatalogo.h`](../../FunshiEngineGL/src/Herramientas/IconosGUI/ReglaIconoCatalogo.h)

### `class ReglaIconoCatalogo`

Implementierung von `IReglaIcono`, die den von jeder Komponente in `CatalogoComponentes` deklarierten Symbolpfad übernimmt und auch die vom Katalog erkannten Namensaliase akzeptiert.

| Funktion | Beschreibung |
|---|---|
| `std::string rutaIconoPara(const std::string & tipo) const override` | Sucht den Typ in `CatalogoComponentes` und gibt das Feld `icono` seines Deskriptors zurück oder eine leere Zeichenkette, wenn der Typ nicht registriert ist. |

## [`Herramientas/IconosGUI/RutasIconos.h`](../../FunshiEngineGL/src/Herramientas/IconosGUI/RutasIconos.h)

### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `inline std::string directorioEjecutable()` | Gibt das Verzeichnis der ausführbaren Datei mit abschließendem Trennzeichen zurück, ermittelt mit `GetModuleFileNameA` unter Windows oder `/proc/self/exe` unter Linux und nur einmal berechnet. Gibt eine leere Zeichenkette zurück, wenn es nicht bestimmt werden kann. |
| `inline std::vector<std::string> carpetasRecurso(const std::string & sub)` | Gibt die Kandidatenordner für den Ressourcen-Unterordner `sub` (zum Beispiel `Imagenes` oder `Fuentes`) in Prioritätsreihenfolge zurück: zuerst relativ zum Verzeichnis der ausführbaren Datei und danach zum Arbeitsverzeichnis, mit mehreren Präfixen `../` und `FunshiEngineGL/`. |
| `inline std::vector<std::string> carpetasImagenes()` | Gibt die Kandidatenordner des Unterordners `Imagenes` zurück. |
| `inline std::string resolverRecurso(const std::string & sub,const std::string & nombreRelativo)` | Gibt den tatsächlichen Pfad der Datei `nombreRelativo` im ersten Kandidatenordner von `sub` zurück, in dem sie existiert, wobei zuerst der zuletzt für diesen Unterordner gefundene Ordner geprüft wird (durch einen Mutex geschützter Cache). Gibt eine leere Zeichenkette zurück, wenn sie in keinem existiert. |
| `inline std::string resolverRuta(const std::string & nombreRelativo)` | Gibt den tatsächlichen Pfad einer Datei relativ zum Ordner `Imagenes` zurück oder eine leere Zeichenkette, wenn sie nicht existiert. |
| `inline bool existe(const std::string & nombreRelativo)` | Gibt `true` zurück, wenn die relativ zum Ordner `Imagenes` angegebene Datei in einem der Kandidatenordner existiert. |

## [`Herramientas/LimitesSerializacion.h`](../../FunshiEngineGL/src/Herramientas/LimitesSerializacion.h)

### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `inline bool hayContenidoSuficiente(std::istream & in,std::size_t bytes)` | Gibt an, ob noch mindestens `bytes` im Stream zu lesen sind, indem der Abstand zum Ende mit `seekg` gemessen und die Position wiederhergestellt wird. Lässt der Stream dies nicht zu, wird `true` zurückgegeben. |
| `template<class T> bool leerLongitud(std::istream & in,T & longitud,std::size_t cota,std::size_t bytesPorElemento,std::size_t minimo=1)` | Liest aus der Binärdatei eine Länge vom Typ `T` und validiert sie: sie muss zwischen `minimo` und `cota` liegen, und der Stream muss mindestens `longitud * bytesPorElemento` Bytes enthalten. Gibt `false` zurück, wenn das Lesen fehlschlägt oder der Wert ungültig ist, wobei die Länge auf 0 gesetzt wird, wenn das Lesen nicht abgeschlossen wurde. |
| `inline bool longitudValida(std::istream & in,std::size_t longitud,std::size_t cota,std::size_t bytesPorElemento)` | Validiert eine bereits gelesene Länge: gibt `false` zurück, wenn sie 0 ist oder `cota` überschreitet, und andernfalls, ob der Stream genügend Bytes für `longitud * bytesPorElemento` enthält. |

## [`Herramientas/MaterialPresets.h`](../../FunshiEngineGL/src/Herramientas/MaterialPresets.h)

### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `static inline void bronze(Material & m)` | Konfiguriert das `Material` mit den Umgebungs-, Diffus-, Spekular- und Glanzkoeffizienten von Bronze. |
| `static inline void copper(Material & m)` | Konfiguriert das `Material` mit den Koeffizienten für Umgebung, Diffus, Spekular und Glanz von Kupfer. |
| `static inline void chrome(Material & m)` | Konfiguriert das `Material` mit den Koeffizienten für Umgebung, Diffus, Spekular und Glanz von Chrom. |
| `static inline void brass(Material & m)` | Konfiguriert das `Material` mit den Umgebungs-, Diffus-, Spekular- und Glanzkoeffizienten von Messing. |
| `static inline void jade(Material & m)` | Konfiguriert das `Material` mit den Koeffizienten für Umgebung, diffus, spiegelnd und Glanz von Jade. |
| `static inline void luz(Material & m)` | Konfiguriert das `Material` als sichtbare Lichtquelle: Umgebung, diffus, spiegelnd und Glanz auf null und gelbe Emission `(1, 1, 0)`. |

## [`Herramientas/PathUtils.h`](../../FunshiEngineGL/src/Herramientas/PathUtils.h)

### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `inline bool esSeparadorPath(char c)` | Gibt an, ob das Zeichen beim Vergleich von Pfaden ein Pfadtrennzeichen ist: `/` und `\` unter Windows, nur `/` auf den übrigen Plattformen. |
| `inline bool bytesRutaEquivalentes(char a,char b)` | Gibt an, ob zwei Pfadbytes gleichwertig sind: gleich, beide Trennzeichen gemäß `esSeparadorPath` oder, nur unter Windows, gleich ohne Unterscheidung von Groß- und Kleinschreibung. |
| `inline std::string::size_type indiceSeparadorFinal(const std::string & ruta)` | Gibt den Index des letzten Pfadtrennzeichens gemäß `esSeparadorPath` zurück oder `std::string::npos`, wenn der Pfad keines enthält. |
| `inline bool rutaBajo(const std::string & ruta,const std::string & prefijo)` | Gibt an, ob `ruta` gleich `prefijo` ist oder darunter liegt (das Präfix stimmt byteweise mit `bytesRutaEquivalentes` überein und wird von einem Trennzeichen gefolgt), sodass `srcA` nicht `srcAb` abdeckt. |

## [`Herramientas/TreeGUI/TreeGUI.h`](../../FunshiEngineGL/src/Herramientas/TreeGUI/TreeGUI.h)

### `struct TreeIG::RowResult`

Vom Renderer einer Baumzeile zurückgegebenes Ergebnis: `open` gibt an, ob der Knoten geöffnet blieb (und seine Kinder durchlaufen werden müssen), und `toggled`, ob der Benutzer den Pfeil in diesem Frame umgeschaltet hat.

### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `template<typename T,typename Fn> void forEachChild(TNodo<T> * node,Fn && fn)` | Ruft `fn` für jedes Kind des Knotens auf, wobei direkt seine interne Kinderliste durchlaufen wird; tut nichts, wenn der Knoten keine Kinder hat. |
| `template<typename T,typename Row,typename OpenSet,typename KeyOf> void drawTreeKeyed(ArbolEnlazado<T> * tree,Position<T> * pos,OpenSet & openState,Row && drawRow,KeyOf && keyOf,bool drawRoot=false)` | Durchläuft den Baum ab `pos` in Preorder und ruft pro Knoten `drawRow(elemento, estabaAbierto)` auf, mit `PushID` per ganzzahligem Schlüssel oder Zeiger, aktualisiert `openState` mit dem Schlüssel `keyOf(elemento)`, wenn die Zeile umgeschaltet wird, und ruft in geöffneten Knoten `TreePop` auf. Die Wurzel wird als Container behandelt, außer mit `drawRoot`; Null-Elemente werden übersprungen. |
| `template<typename T,typename Row> void drawTree(ArbolEnlazado<T> * tree,Position<T> * pos,OpenState & openNodes,Row && drawRow)` | Zeichnet den Baum mit `drawTreeKeyed`, wobei der Zeiger jedes Elements als Einklapp-Schlüssel dient. |

## [`Herramientas/TypeUtils.h`](../../FunshiEngineGL/src/Herramientas/TypeUtils.h)

### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `std::string demangle(const char * name)` | Gibt den lesbaren Namen eines RTTI-Typnamens zurück: unter GCC/Clang wird `abi::__cxa_demangle` verwendet (oder bei einem Fehlschlag der ursprüngliche Name), unter MSVC wird das Class-Key-Präfix entfernt. |
| `std::string nombreSimpleTipo(const std::string & nombre)` | Gibt den einfachen und portablen Namen eines Typs zurück: entwirrt ihn mit `demangle`, entfernt das Class-Key-Präfix und behält die letzte Komponente nach `::`. Akzeptiert rohe Namen von `typeid` oder bereits persistierte Namen. |
| `const std::string & nombreSimpleTipo(const std::type_info & tipo)` | Gibt den einfachen Namen des durch `type_info` beschriebenen Typs zurück, denselben, den `nombreSimpleTipo` für dessen `name()` liefert. Er wird nur einmal pro Typ berechnet und in einem threadsicheren globalen Cache gespeichert; spätere Abfragen geben eine Referenz auf den gespeicherten Namen zurück, die während der gesamten Ausführung gültig ist, ohne Demangling und ohne Kopie. |

## [`Herramientas/TypeUtils.cpp`](../../FunshiEngineGL/src/Herramientas/TypeUtils.cpp)

### `struct (anonym)::CacheNombresTipo`

Globaler Cache der einfachen Typnamen: ein `std::shared_mutex` und eine Zuordnung vom rohen `typeid()`-Namen zum einfachen Namen. Er wird nie zerstört und kann daher auch beim Beenden des Programms abgefragt werden.

### `struct (anonym)::EntradaAtajoNombre`

Eintrag der threadlokalen Abkürzung von `nombreSimpleTipo`: die Adresse des `type_info`, der im globalen Cache gespeicherte rohe Name und der einfache Name. Die Abkürzung ist ein `thread_local`-Array mit 64 Einträgen, indiziert nach der Adresse des `type_info`; jeder Treffer wird durch Vergleich des rohen Namens bestätigt.

### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `void quitarPrefijoClassKey(std::string & nombre)` | Entfernt am Anfang des Namens das erste gefundene Class-Key-Präfix (`class `, `struct `, `union ` oder `enum `) und verändert dabei die übergebene Zeichenkette. |
| `CacheNombresTipo & cacheNombresTipo()` | Gibt den globalen Cache der Typnamen zurück, der bei der ersten Verwendung erzeugt und nie zerstört wird. |
| `const std::pair<const std::string,std::string> & buscarOCalcularNombre(const std::type_info & tipo)` | Sucht den Typ unter einer Lesesperre über seinen rohen Namen im globalen Cache; fehlt er, wird sein einfacher Name berechnet und unter einer Schreibsperre eingefügt. Gibt den Eintrag (roher Name, einfacher Name) zurück, dessen Referenzen stabil sind. |
