# API-Referenz — UI

[Español](UI.md) · [English](UI.en.md) · [Português](UI.pt.md) · [Русский](UI.ru.md) · **Deutsch** · [日本語](UI.ja.md)

Native Spieloberfläche (HUD) als reine Logik ohne grafische Abhängigkeiten: Widget-Typen, Leinwand mit ankerbasiertem Layout, Layout und Bearbeitung von Canvas-Elementen sowie ein Interaktionssystem mit mehreren Zeigern. Enthält außerdem die Runtime, die Leinwände aus in Kotlin geschriebenen Oberflächen erstellt.

Jede Datei von `FunshiEngineGL/src/` wird mit ihren Klassen, Structs, Unions und Enums aufgeführt; unter jedem Typ listet eine Tabelle alle seine Memberfunktionen. Funktionen, die zu keinem Typ gehören (frei, auf Namespace-Ebene oder dateiintern), stehen am Ende jeder Datei.

## [`UI/EdicionRectUI.h`](../../FunshiEngineGL/src/UI/EdicionRectUI.h)

### `struct MarcoPantallaUI`

Rahmen, in dem ein Spielbildschirm innerhalb einer Editoransicht angezeigt wird: obere linke Ecke (`x`, `y`) und Skalierung von Bildschirmpixeln auf Ansichtspixel.

### `struct LadosAsaUI`

Ränder, die ein Größenänderungs-Anfasser auf jeder Achse zieht: -1 der Anfangsrand (links oder oben), 1 der Endrand und 0 keiner.

### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `MarcoPantallaUI encuadrarPantalla(const RectUI & vista,float anchoPantalla,float altoPantalla,float margen)` | Gibt den größten Rahmen zurück, der einen Bildschirm von `anchoPantalla` mal `altoPantalla` innerhalb der Ansicht unter Beibehaltung des Seitenverhältnisses zentriert und mit `margen` Pixeln Abstand anzeigt; bei nicht positiven Abmessungen wird die Ecke der Ansicht mit Skalierung 1 zurückgegeben. |
| `GeometriaUI moverRectUI(const GeometriaUI & inicial,float dx,float dy,float escala)` | Gibt die Anfangsgeometrie zurück, deren Position um `dx`, `dy` Bildschirmpixel verschoben wurde, die mithilfe der Skalierung in Referenzpixel umgerechnet werden; nicht endliche Deltas werden ignoriert. |
| `GeometriaUI redimensionarRectUI(const GeometriaUI & inicial,const RectUI & rectInicial,LadosAsaUI lados,float dx,float dy,float escala,float minimo=1.0f)` | Gibt die Geometrie zurück, die sich ergibt, wenn die Ränder des Griffs vom Anfangszustand aus um `dx`, `dy` Pixel gezogen werden, wobei der gegenüberliegende Rand stillsteht und die Seite nicht unter `minimo` Pixel fällt. |
| `GeometriaUI moverPivoteUI(const GeometriaUI & inicial,const RectUI & rectInicial,const RectUI & padre,float px,float py,float escala)` | Gibt die Geometrie zurück, deren Pivot auf den Bildschirmpunkt (`px`, `py`) verschoben und innerhalb des Rechtecks begrenzt wurde, wobei die Position so angepasst wird, dass sich das Rechteck nicht bewegt. |

## [`UI/EdicionRectUI.cpp`](../../FunshiEngineGL/src/UI/EdicionRectUI.cpp)

### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `float valida(float escala)` | Gibt die empfangene Skalierung zurück, wenn sie endlich und positiv ist, andernfalls 1. |
| `float fraccion(float v)` | Gibt den auf [0, 1] begrenzten Wert zurück oder 0, wenn er nicht endlich ist. |
| `void redimensionarEje(float largoInicial,int lado,float delta,float escala,float minimo,float pivote,float * tamano,float * posicion)` | Wendet auf einer Achse das Ziehen des durch `lado` angegebenen Randes (-1 Anfang, 1 Ende) an: addiert zur Größe den Zuwachs in Referenzpixeln, ohne unter das Minimum zu fallen, und verschiebt die Position gemäß dem Pivot, damit der gegenüberliegende Rand stillsteht; bewirkt nichts, wenn `lado` 0 ist oder das Delta nicht endlich ist. |
| `void pivoteEje(float inicio,float largo,float padreInicio,float padreLargo,float anclaMin,float anclaMax,float punto,float escala,float * pivote,float * posicion)` | Berechnet auf einer Achse den Pivot (begrenzter Anteil des Punkts innerhalb des Rechtecks) und die Position, die den Anfang des Rechtecks mit diesem Pivot und den Ankern des Elternteils an seinem Platz hält; bewirkt nichts, wenn die Länge 0 ist oder der Punkt nicht endlich ist. |

## [`UI/EntradaUI.h`](../../FunshiEngineGL/src/UI/EntradaUI.h)

### `struct PunteroUI`

Einzelner Zeiger (Maus oder Finger) in Bildschirmpixeln: ID, Position, ob er gedrückt ist und ob er in diesem Frame gedrückt wurde.

### `struct EntradaUI`

Zeigereingabe eines Frames, die `SistemaUI` verarbeitet: Position, gehaltene linke Taste und Klickflanke eines einzelnen Zeigers sowie eine optionale Liste gleichzeitiger Zeiger; ist die Liste nicht leer, wird nur die Liste ausgewertet.

## [`UI/EstiloWidgetUI.h`](../../FunshiEngineGL/src/UI/EstiloWidgetUI.h)

### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `inline ColorUI fondoBoton(const WidgetUI & widget,bool sobre,bool pulsado)` | Gibt die Hintergrundfarbe einer Schaltfläche je nach Zustand zurück: auf 60 % abgeschwächt, wenn sie nicht interaktiv ist, `colorPulsado` oder `colorSobre`, wenn sie Zustandsfarben verwendet, oder die um 0.25 aufgehellte Farbe, wenn die Maus darüber ist. |

## [`UI/KotlinUI/MotorInterfazKotlin.h`](../../FunshiEngineGL/src/UI/KotlinUI/MotorInterfazKotlin.h)

### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `bool sincronizarCapa(CapaInterfaz & capa,EstadoInterfazCompartido & estadoCompartido,float anchoPantalla,float altoPantalla)` | Lädt bei einer Kotlin-Ebene die Instanz oder lädt sie neu, wenn sie nicht existiert oder sich die Quelle geändert hat, ruft `sincronizarSiSucio` mit der Bildschirmgröße und dem gemeinsamen Zustand in JSON auf, wendet die zurückgegebenen Widgets auf die native Leinwand der Ebene an und sammelt die Zustandsänderungen ein. Gibt `false` zurück, wenn die Ebene keine Kotlin-Ebene ist, nicht lädt, eine Ausnahme wirft oder die Engine keine JVM-Unterstützung hat. |
| `bool despacharEvento(CapaInterfaz & capa,EstadoInterfazCompartido & estadoCompartido,const std::string & idWidget,const std::string & tipoEvento)` | Übergibt der Kotlin-Instanz der Ebene das Ereignis `tipoEvento` des Widgets `idWidget` und sammelt die Zustandsänderungen ein. Gibt `true` zurück, wenn die Oberfläche es verarbeitet hat, und `false`, wenn keine Instanz vorhanden ist, die ID leer ist, eine Ausnahme ausgelöst wurde oder keine JVM-Unterstützung besteht. |
| `void destruirInstancia(std::uint64_t handle)` | Gibt die JNI-Referenzen der Instanz mit diesem Handle frei und entfernt sie aus der Registry; tut nichts bei Handle 0, einem unbekannten Handle oder ohne JVM-Unterstützung. |
| `void limpiarTodas()` | Gibt alle registrierten Kotlin-UI-Instanzen frei und leert das Register. |

## [`UI/KotlinUI/MotorInterfazKotlin.cpp`](../../FunshiEngineGL/src/UI/KotlinUI/MotorInterfazKotlin.cpp)

### `struct MotorInterfazKotlin::(anonym)::InstanciaKotlinUI`

In der JVM geladene Instanz einer Kotlin-Oberfläche: globale Referenzen auf das Objekt, seinen Klassenlader und seine Klasse, die IDs der Methoden `sincronizarSiSucio`, `despacharEvento` und `extraerCambiosEstadoJson` sowie Pfad, Änderungsdatum und Klassenname der Quelle.

### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `bool aplicarJsonWidgetsALienzo(const std::string & jsonWidgets,LienzoUI & lienzo)` | Interpretiert ein JSON-Array von Widgets (ID, Typ von 0 bis 3, Anker, Position, Größe, Farben, Text, gegen die Assets aufgelöste Textur, Textgröße, Sichtbarkeit, Ausrichtung und Zeilenumbruch) und ersetzt die Leinwand damit. Gibt `false` zurück, wenn die JSON kein Array ist oder nicht interpretiert werden kann. |
| `std::unordered_map<std::uint64_t,InstanciaKotlinUI> & instancias()` | Gibt die statische Zuordnung der nach Handle indizierten Kotlin-UI-Instanzen zurück. |
| `std::atomic<std::uint64_t> & siguienteHandle()` | Gibt den statischen atomaren Zähler für Instanz-Handles zurück, der bei 1 beginnt. |
| `std::string mtimeDe(const std::string & ruta)` | Gibt das Datum der letzten Änderung der Datei als Text zurück oder eine leere Zeichenkette, wenn es nicht gelesen werden kann. |
| `std::string leerLog(const std::string & ruta)` | Gibt den vollständigen Inhalt der angegebenen Textdatei zurück. |
| `void liberarInstanciaInterna(InstanciaKotlinUI & inst)` | Entfernt die globalen JNI-Referenzen auf das Objekt, den Loader und die Klasse der Instanz, sofern eine JNI-Umgebung vorhanden ist, und lässt sie leer. |
| `bool compilarYCargarInterfaz(CapaInterfaz & capa)` | Kompiliert die Kotlin-Datei der Ebene mit `kotlinc`, wenn ihre `.class` fehlt oder älter als der Quelltext ist, startet die JVM, lädt die Klasse mit dem `Cargador`, prüft, dass sie von `InterfazKotlin` erbt, instanziiert sie und registriert sie mit einem neuen Handle (wobei die vorherige Instanz der Ebene zerstört wird). Gibt bei jedem Problem `false` zurück und hinterlegt den Grund in `errorKotlinRuntime`. |
| `void drenarCambiosEstado(JNIEnv * env,const InstanciaKotlinUI & inst,EstadoInterfazCompartido & estado)` | Ruft `extraerCambiosEstadoJson` der Instanz auf und wendet, falls Text zurückgegeben wird, diesen auf den gemeinsamen Zustand an; verwirft Java-Ausnahmen. |

## [`UI/LayoutCanvas.h`](../../FunshiEngineGL/src/UI/LayoutCanvas.h)

### `struct GeometriaUI`

Geometrie eines Canvas-Elements relativ zum Rechteck seines Elternelements: minimaler und maximaler Anker (Anteile von 0 bis 1), Pivot, Position des Pivots und Größe in Pixeln der Referenzauflösung; bei unterschiedlichen Ankern auf einer Achse wird das Element gestreckt, und die Größe wird zum Abschnitt addiert.

### `enum ModoEscaladoUI`

Art, wie ein Canvas seine Referenzauflösung an den Bildschirm anpasst: `PixelesConstantes` (fester Faktor) oder `EscalarConPantalla` (folgt der Bildschirmgröße).

### `struct EscaladoCanvas`

Skalierungsparameter eines Canvas: Modus, Referenzauflösung (standardmäßig 1920x1080), Mischung zwischen dem Folgen der Breite oder der Höhe und fester Faktor.

| Funktion | Beschreibung |
|---|---|
| `float factor(float anchoPantalla,float altoPantalla) const` | Gibt den Faktor zurück, der Referenzpixel in Bildschirmpixel umrechnet: den festen Faktor im konstanten Modus oder die logarithmische Interpolation gemäß `mezcla` zwischen den Breiten- und Höhenverhältnissen zur Referenz. Gibt bei ungültigen Werten 1 zurück. |

### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `RectUI resolverRectUI(const GeometriaUI & geometria,const RectUI & padre,float escala)` | Gibt das Bildschirmrechteck des Elements innerhalb von `padre` zurück, wobei Referenzpixel mit `escala` umgerechnet werden (1, wenn nicht positiv oder nicht endlich); Breite und Höhe werden nie negativ. |

## [`UI/LayoutCanvas.cpp`](../../FunshiEngineGL/src/UI/LayoutCanvas.cpp)

### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `float finito(float v,float porDefecto)` | Gibt `v` zurück, wenn es eine endliche Zahl ist; ist es NaN oder unendlich, wird `porDefecto` zurückgegeben. |
| `float fraccion(float v)` | Gibt `v` auf das Intervall [0, 1] begrenzt zurück; nicht endliche Werte werden als 0 behandelt. |
| `void resolverEje(float padreInicio,float padreLargo,float anclaMin,float anclaMax,float pivote,float posicion,float tamano,float escala,float * inicio,float * largo)` | Berechnet auf einer Achse Anfang und Länge eines Elements: Die Länge ist die Strecke zwischen den Ankern plus die skalierte Größe (nie negativ), und der Anfang ist der Referenzpunkt des Pivots auf dieser Strecke plus die skalierte Position minus den Pivot-Anteil der Länge. |

## [`UI/LienzoUI.h`](../../FunshiEngineGL/src/UI/LienzoUI.h)

### `class LienzoUI`

Leinwand der nativen Spieloberfläche: die geordnete Liste der `WidgetUI` (das letzte wird oben gezeichnet) und die für jedes berechneten Bildschirmrechtecke. Berechnet das Layout nur neu, wenn sich die Bildschirmgröße oder die Liste ändert, die eine Revisionsnummer führt.

| Funktion | Beschreibung |
|---|---|
| `static RectUI colocar(AnclaUI ancla,const Vec2UI & desplazamiento,const Vec2UI & tamano,float anchoPantalla,float altoPantalla)` | Gibt das Rechteck eines Widgets zurück: der Ankerpunkt ist der dem Anker entsprechende Bruchteil des Bildschirms, der Versatz wird addiert und das Widget wird ausgerichtet, indem derselbe Bruchteil seiner Größe abgezogen wird. |
| `std::vector<WidgetUI> & widgets()` | Gibt die Widget-Liste mit Schreibzugriff zurück; Änderungen auf diesem Weg erhöhen die Revision nicht. |
| `const std::vector<WidgetUI> & widgets() const` | Gibt die Widget-Liste schreibgeschützt zurück. |
| `std::size_t agregar(WidgetUI widget)` | Hängt das Widget am Ende der Liste an, erhöht die Revision und gibt seinen Index zurück. |
| `bool quitar(std::size_t indice)` | Entfernt das Widget des Index und erhöht die Revision. Gibt `false` zurück, wenn der Index nicht existiert. |
| `bool mover(std::size_t desde,std::size_t hasta)` | Verschiebt das Widget in der Stapelreihenfolge von `desde` an die Position `hasta` und erhöht die Revision. Gibt `false` zurück, wenn ein Index nicht existiert, und `true` ohne Änderungen, wenn beide gleich sind. |
| `bool actualizar(std::size_t indice,const WidgetUI & widget)` | Ersetzt das Widget am Index und erhöht die Revision. Gibt `false` zurück, wenn der Index nicht existiert. |
| `std::size_t indiceDe(const std::string & id) const` | Gibt den Index des ersten Widgets mit dieser id zurück oder `kNoEncontrado`, wenn die id leer ist oder nicht existiert. |
| `bool existe(const std::string & id) const` | Gibt `true` zurück, wenn ein Widget mit dieser ID vorhanden ist. |
| `std::string textoDe(const std::string & id) const` | Gibt eine Kopie des Textes des Widgets mit dieser ID zurück oder eine leere Zeichenkette, wenn es nicht existiert. |
| `bool visibleDe(const std::string & id) const` | Gibt `true` zurück, wenn das Widget mit dieser ID existiert und sichtbar ist. |
| `const std::vector<RectUI> & layout(float anchoPantalla,float altoPantalla)` | Berechnet mit `colocar` das Rechteck jedes Widgets für den angegebenen Bildschirm und gibt sie in der Reihenfolge der Liste zurück; verwendet das vorherige Ergebnis erneut, wenn sich weder die Größe noch die Revision geändert hat. |
| `const std::vector<RectUI> & rectangulos() const` | Gibt die Rechtecke des zuletzt berechneten Layouts zurück, ohne neu zu berechnen. |
| `std::size_t revision() const` | Gibt die Revisionsnummer der Liste zurück, die sich bei jeder Änderung durch die Methoden der Leinwand ändert. |

## [`UI/LienzoUI.cpp`](../../FunshiEngineGL/src/UI/LienzoUI.cpp)

### `struct (anonym)::AnclajeUI`

Horizontaler und vertikaler Bildschirmanteil, die einem `AnclaUI` entsprechen und auch als der Punkt des Widgets dienen, der am Anker ausgerichtet wird.

### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `AnclajeUI anclajeDe(AnclaUI ancla)` | Gibt die Anteile (0, 0.5 oder 1 pro Achse) zurück, die jeder der neun Positionen von `AnclaUI` entsprechen; bei einem unbekannten Wert gibt sie (0, 0) zurück. |

## [`UI/SistemaUI.h`](../../FunshiEngineGL/src/UI/SistemaUI.h)

### `class SistemaUI`

Interaktionszustand der Widgets einer `LienzoUI` in jedem Frame: welches Widget einen Zeiger über sich hat, welches gedrückt ist oder den Klick erhalten hat, und die Werte von Schiebereglern, Kontrollkästchen und Dropdowns. Unterstützt mehrere gleichzeitige Zeiger, gibt an, welche Zeiger es verdeckt hat, um den Rest an untere Ebenen weiterzugeben, und hängt weder von OpenGL noch von ImGui ab.

| Funktion | Beschreibung |
|---|---|
| `void actualizar(const LienzoUI & lienzo,const EntradaUI & entrada)` | Setzt den Zustand pro Widget aus den Werten der Leinwand zurück und wertet jeden Zeiger (oder den einzelnen Zeiger) aus: behält die Erfassung des gezogenen Schiebereglers bei, gibt der Liste des geöffneten Dropdowns Vorrang und führt den Hit-Test von oben nach unten durch, wobei Hervorhebung, Drücken, Klick, Schiebereglerwert, Kontrollkästchen und das Öffnen von Dropdowns aktualisiert werden. Die Leinwand muss ihr Layout berechnet haben. |
| `bool valorCambio(const std::string & id) const` | Gibt `true` zurück, wenn sich der Wert des Steuerelements mit dieser ID in diesem Frame durch Interaktion geändert hat. |
| `float valorActual(const std::string & id,float porDefecto=0.0f) const` | Gibt den aktuellen Wert des Steuerelements mit dieser ID zurück oder `porDefecto`, wenn es nicht existiert. |
| `bool marcadoActual(const std::string & id,bool porDefecto=false) const` | Gibt zurück, ob das Kontrollkästchen mit dieser id angehakt ist, oder `porDefecto`, wenn es nicht existiert. |
| `int indiceSeleccionadoActual(const std::string & id,int porDefecto=0) const` | Gibt den ausgewählten Index der Dropdown-Liste mit dieser id zurück oder `porDefecto`, wenn sie nicht existiert. |
| `bool desplegableAbierto(const std::string & id) const` | Gibt `true` zurück, wenn das Dropdown mit dieser ID geöffnet ist. |
| `bool desplegableAbiertoIndice(std::size_t indice) const` | Gibt `true` zurück, wenn das Dropdown des Index geöffnet ist; `false`, wenn der Index nicht existiert. |
| `int opcionSobreIndice(std::size_t indice) const` | Gibt den Index der Option zurück, über der sich der Zeiger in der Dropdown-Liste des Index befindet, oder -1, wenn keine vorhanden ist oder der Index nicht existiert. |
| `float valorDeslizadorIndice(std::size_t indice,float respaldo) const` | Gibt den Wert des Schiebereglers des Index zurück oder `respaldo`, wenn der Index nicht existiert. |
| `bool marcadoCasillaIndice(std::size_t indice,bool respaldo) const` | Gibt zurück, ob das Kontrollkästchen des Index angehakt ist, oder `respaldo`, wenn der Index nicht existiert. |
| `int seleccionDesplegableIndice(std::size_t indice,int respaldo) const` | Gibt den ausgewählten Index des Dropdowns für den Index zurück oder `respaldo`, wenn der Index nicht existiert. |
| `bool estaSobre(const std::string & id) const` | Gibt `true` zurück, wenn sich ein Zeiger über dem Widget mit dieser ID befindet. |
| `bool sobreIndice(std::size_t indice) const` | Gibt `true` zurück, wenn sich ein Zeiger über dem Widget des Index befindet; `false`, wenn der Index nicht existiert. |
| `bool estaPulsado(const std::string & id) const` | Gibt `true` zurück, wenn das Widget mit dieser ID gedrückt gehalten wird. |
| `bool pulsadoIndice(std::size_t indice) const` | Gibt `true` zurück, wenn das Widget des Index gedrückt gehalten wird; `false`, wenn der Index nicht existiert. |
| `bool hayAlgunPulsado() const` | Gibt `true` zurück, wenn ein Widget der Leinwand von einem Zeiger gehalten wird. |
| `bool fuePulsado(const std::string & id) const` | Gibt `true` zurück, wenn das Widget mit dieser ID im aktuellen Bild den Klick erhalten hat. |
| `bool hayInteractivoSobre() const` | Gibt `true` zurück, wenn sich ein Zeiger über einem interaktiven Widget befindet. |
| `bool ratonTapado() const` | Gibt `true` zurück, wenn sich ein Zeiger über einem interaktiven Widget oder einem die Maus blockierenden Widget befindet, sodass das Spiel diesen Klick nicht verwenden soll. |
| `const std::string & interactivoSobre() const` | Gibt die id des ersten interaktiven Widgets mit einem Zeiger darüber zurück oder eine leere Zeichenkette, wenn keines vorhanden ist. |
| `std::string idPulsado() const` | Gibt die id des ersten Widgets zurück, das im aktuellen Frame den Klick erhalten hat, oder eine leere Zeichenkette, wenn keines. |
| `std::vector<std::string> idsPulsados() const` | Gibt die ids aller Widgets zurück, die im aktuellen Frame den Klick erhalten haben. |
| `EntradaUI filtrarNoTapados(const EntradaUI & entrada) const` | Gibt eine Kopie der Eingabe ohne die Zeiger zurück, die dieses System im letzten `actualizar` verdeckt hat; bei einem einzigen Zeiger wird eine Eingabe außerhalb des Bildschirms und ohne Druck zurückgegeben, wenn er verdeckt war, andernfalls die unveränderte Eingabe. |
| `void limpiarClics()` | Löscht in allen Widgets die Klick- und Wertänderungsflanken des aktuellen Frames. |
| `std::size_t indiceDeEstado(const std::string & id) const` | Gibt die Position des Widgets mit dieser id gemäß den ids des letzten `actualizar` zurück oder `LienzoUI::kNoEncontrado`, wenn die id leer ist oder nicht existiert. |

### `struct SistemaUI::Estado`

Interaktionszustand eines Widgets an derselben Position wie in der Liste der Leinwand: Hervorhebung, Drücken, Klick und Wertänderung im Frame, Wert, Aktivierung, ausgewählter Index, ob das Dropdown geöffnet ist, und die Option, über der sich der Zeiger befindet.

## [`UI/SistemaUI.cpp`](../../FunshiEngineGL/src/UI/SistemaUI.cpp)

### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `float cuantizarValor(float valor,float vmin,float vmax,float paso)` | Begrenzt den Wert auf den Bereich [`vmin`, `vmax`] (und vertauscht diese, wenn sie umgekehrt sind) und rundet ihn, wenn `paso` positiv ist, auf das nächste Vielfache der Schrittweite ab dem Minimum. |
| `float altoItemDesplegable(const RectUI & rect)` | Gibt die Höhe jeder Option eines Dropdowns zurück: die Höhe des Widgets mit einem Minimum von 24 Pixeln. |
| `RectUI rectOpcionDesplegable(const RectUI & rect,std::size_t idx)` | Gibt das Rechteck der Option `idx` der Liste einer Dropdown-Liste zurück, unterhalb des Widgets gestapelt. |

## [`UI/TiposUI.h`](../../FunshiEngineGL/src/UI/TiposUI.h)

### `enum TipoWidgetUI`

Widget-Typ des nativen HUD mit serialisiertem numerischem Wert: `Panel`, `Etiqueta`, `Imagen`, `Boton`, `Deslizador`, `Casilla` und `Desplegable`.

### `enum AnclaUI`

Bildschirmpunkt, an dem ein Widget verankert wird, aus neun Positionen (drei Zeilen mal drei Spalten, von `ArribaIzquierda` bis `AbajoDerecha`), mit serialisiertem numerischem Wert.

### `enum AlineacionTextoUI`

Horizontale Ausrichtung des Textes innerhalb eines Widgets: `Izquierda`, `Centro` oder `Derecha`.

### `struct Vec2UI`

Vektor mit zwei Komponenten in Pixeln, der vom Modul der nativen Oberfläche verwendet wird.

### `struct ColorUI`

RGBA-Farbe mit Komponenten von 0 bis 1 (standardmäßig deckendes Weiß).

### `struct RectUI`

Rechteck in Bildschirmpixeln, definiert durch seine obere linke Ecke, Breite und Höhe.

| Funktion | Beschreibung |
|---|---|
| `bool contiene(float px,float py) const` | Gibt `true` zurück, wenn der Punkt innerhalb des Rechtecks liegt, Ränder eingeschlossen. |

### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `inline bool widgetEsInteractivo(TipoWidgetUI tipo)` | Gibt `true` für die Typen zurück, die Klicks oder Ziehen empfangen: `Boton`, `Deslizador`, `Casilla` und `Desplegable`. |

## [`UI/WidgetUI.h`](../../FunshiEngineGL/src/UI/WidgetUI.h)

### `struct WidgetUI`

Flache Daten eines HUD-Widgets, die serialisiert und gezeichnet werden: ID für Skripte, Typ, Anker, Versatz und Größe, Farben, Text und dessen Format, Textur, Sichtbarkeit, Mausblockierung und Interaktivität, Zustandsfarben sowie die spezifischen Felder für Schieberegler, Kontrollkästchen und Dropdown.
