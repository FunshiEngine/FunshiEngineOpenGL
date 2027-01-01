# API-Referenz — Particulas

[Español](Particulas.md) · [English](Particulas.en.md) · [Português](Particulas.pt.md) · [Русский](Particulas.ru.md) · **Deutsch** · [日本語](Particulas.ja.md)

CPU-Partikelsystem ohne OpenGL-Abhängigkeiten: Emissionsparameter, Zustand jedes Partikels, Simulation mit begrenztem Budget und Erzeugung der Quad-Geometrie für den Renderer. Enthält die Effektprofile mit Größen- und Farbkurven, Frame-Atlanten sowie deren Lesen und Schreiben in JSON.

Jede Datei von `FunshiEngineGL/src/` wird mit ihren Klassen, Structs, Unions und Enums aufgeführt; unter jedem Typ listet eine Tabelle alle seine Memberfunktionen. Funktionen, die zu keinem Typ gehören (frei, auf Namespace-Ebene oder dateiintern), stehen am Ende jeder Datei.

## [`Particulas/ParametrosEmisor.h`](../../FunshiEngineGL/src/Particulas/ParametrosEmisor.h)

### `struct ParametrosEmisor`

Bearbeitbare Parameter eines Partikelemitters: Anzahl pro Sekunde, Bereiche für Lebensdauer, Geschwindigkeit und Größe, Anfangsfarbe, Richtung und Öffnung des Emissionskegels, Schwerkraft, Reibung und Anfangsrotation mit ihrer Geschwindigkeit. `SistemaParticulas` liest sie beim Emittieren und kopiert die benötigten in jedes Partikel.

## [`Particulas/Particula.h`](../../FunshiEngineGL/src/Particulas/Particula.h)

### `struct Particula`

Zustand eines lebenden Partikels: Position, Geschwindigkeit, Schwerkraft, Farbe, verbleibende und gesamte Lebensdauer, Basis- und effektive Größe, Reibung, Rotation und ihre Geschwindigkeit, Index seines Effektprofils in der Tabelle von `SistemaParticulas` (`indicePerfil`), ID des optionalen Texturpfads, der den des Profils ersetzt (`idTexturaOverride`), und Anfangsframe des Atlas; `kSinIndice` bedeutet kein Profil bzw. kein Pfad. `SistemaParticulas` simuliert es, der Renderer zeichnet es.

| Funktion | Beschreibung |
|---|---|
| `bool viva() const` | Gibt `true` zurück, wenn das Partikel noch Lebenszeit hat. |
| `float fraccionVida() const` | Gibt den vergangenen Lebensdaueranteil zurück, von 0 bei der Geburt bis 1 beim Tod; gibt 1 zurück, wenn die maximale Lebensdauer nicht positiv ist. |

## [`Particulas/ParticulasBuilder.h`](../../FunshiEngineGL/src/Particulas/ParticulasBuilder.h)

### `class ParticulasBuilder`

CPU-Generator der Partikelgeometrie: erweitert jedes Partikel zu einem Viereck aus zwei Dreiecken (6 Vertices ohne Indizes) mit angewendeter Größe und Rotation, wobei jeder Vertex Position, UV und RGBA-Farbe in 9 floats enthält. Stellt den Stride und die Attribut-Offsets zur Konfiguration des VAO bereit.

| Funktion | Beschreibung |
|---|---|
| `static std::size_t stride()` | Gibt die Größe eines Vertex in Bytes zurück (9 Floats). |
| `static std::size_t offsetPosicion()` | Gibt den Byte-Offset der Position innerhalb des Vertex zurück (0). |
| `static std::size_t offsetUv()` | Gibt den Byte-Offset der UV-Koordinaten innerhalb des Vertex zurück (3 floats). |
| `static std::size_t offsetColor()` | Gibt den Byte-Offset der Farbe innerhalb des Vertex zurück (5 floats). |
| `void limpiar()` | Verwirft die angesammelten Vertices unter Beibehaltung der reservierten Kapazität und setzt die Partikelanzahl auf 0. |
| `void agregarParticula(const Particula & particula,const float uv[4])` | Fügt das in der XY-Ebene erweiterte Viereck des Partikels mit der Texturregion `uv` (u0, v0, u1, v1) hinzu. |
| `void agregarParticula(const Particula & particula,const float uv[4],const float cameraRight[3],const float cameraUp[3])` | Fügt das zur Kamera ausgerichtete Viereck des Partikels hinzu: erweitert und dreht jede Ecke entlang der Achsen `cameraRight` und `cameraUp` (XY, wenn sie null sind), weist die UVs innerhalb der Region `uv` und die Farbe des Partikels zu. |
| `bool vacio() const` | Gibt `true` zurück, wenn keine akkumulierten Vertices vorhanden sind. |
| `std::size_t cantidadVertices() const` | Gibt die Anzahl der akkumulierten Vertices zurück. |
| `std::size_t cantidadParticulas() const` | Gibt die Anzahl der hinzugefügten Partikel zurück. |
| `const float * vertices() const` | Gibt einen Zeiger auf die akkumulierten Vertices zurück oder `nullptr`, wenn keine vorhanden sind. |
| `std::size_t bytes() const` | Gibt die Größe der akkumulierten Vertices in Bytes zurück. |

## [`Particulas/Perfil/EscritorPerfil.h`](../../FunshiEngineGL/src/Particulas/Perfil/EscritorPerfil.h)

### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `bool guardarPerfilAJson(const std::string & rutaAbsoluta,const PerfilParticula & perfil,std::string & error)` | Validiert das Profil (positive Mindestlebensdauer, Minima nicht größer als Maxima, nicht negative Reibung) und schreibt es als JSON nach `rutaAbsoluta`, wobei der Ordner bei Bedarf erstellt wird; nur optionale Felder mit Inhalt werden geschrieben und Drehungen in Grad umgerechnet. Gibt `false` zurück und beschreibt den Grund in `error`, wenn die Validierung oder das Schreiben fehlschlägt. |

## [`Particulas/Perfil/LectorPerfil.h`](../../FunshiEngineGL/src/Particulas/Perfil/LectorPerfil.h)

### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `bool cargarPerfilDesdeJson(const std::string & rutaAbsoluta,PerfilParticula & out,std::string & error)` | Lädt ein Effektprofil aus einer JSON-Datei und prüft Typen und Wertebereiche jedes Felds (Lebensdauer, Geschwindigkeit, Beschleunigung, Reibung, Größen- und Farbkurven, Mischung, Drehungen in Grad, Atlas mit 1 bis 64 Kacheln pro Seite, Atlasmodus und Bilder pro Sekunde). Schreibt nur dann in `out`, wenn die gesamte Datei gültig ist; andernfalls wird `false` mit dem Grund in `error` zurückgegeben. |

## [`Particulas/Perfil/LectorPerfil.cpp`](../../FunshiEngineGL/src/Particulas/Perfil/LectorPerfil.cpp)

### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `bool leerNumeros(const nlohmann::json & objeto,const char * campo,std::size_t cantidad,std::vector<float> & salida,std::string & error)` | Liest aus dem JSON-Objekt das Feld `campo` als JSON-Array mit genau `cantidad` Zahlen in `salida`. Gibt `true` zurück, wenn das Feld nicht existiert, und `false` mit dem Grund in `error`, wenn es nicht die erwartete Form hat. |

## [`Particulas/Perfil/PerfilParticula.h`](../../FunshiEngineGL/src/Particulas/Perfil/PerfilParticula.h)

### `struct PerfilParticula`

Partikeleffektprofil: Textur, Bereiche für Lebensdauer und Geschwindigkeit, Beschleunigung, Reibung, Kurven für den Größenmultiplikator und die RGBA-Farbe nach Lebensanteil, additive oder Alpha-Mischung, Bereiche für zufällige Drehung und Frame-Atlas mit seinem Auswahlmodus. Wird zwischen dem Emitter und seinen Partikeln geteilt.

| Funktion | Beschreibung |
|---|---|
| `int cuadros() const` | Gibt die Anzahl der Bilder des Atlas zurück (Spalten mal Zeilen). |
| `int cuadroEn(float fraccion,float edad,int cuadroInicial) const` | Gibt das Atlas-Bild für ein Partikel je nach Modus zurück: proportional zu `fraccion` bei `Vida`, `cuadroInicial` bei `Azar` oder `cuadroInicial` plus `edad` mal `cuadrosPorSegundo` modulo bei `Bucle`. Gibt 0 zurück, wenn der Atlas nur ein Bild hat. |
| `void regionCuadro(int cuadro,float uv[4]) const` | Schreibt in `uv` den Bereich (u0, v0, u1, v1) des Frames innerhalb der Textur, wobei der Atlas zeilenweise von oben links durchlaufen wird und v nach oben wächst. |
| `bool tieneCurvas() const` | Gibt `true` zurück, wenn das Profil eine Größen- oder Farbkurve hat. |
| `float multiplicadorTamano(float f) const` | Gibt den Größenmultiplikator beim Lebensanteil `f` zurück, linear interpoliert zwischen den Punkten der Kurve; gibt 1 zurück, wenn keine Kurve vorhanden ist. |
| `void colorEn(float f,float salida[4]) const` | Schreibt in `salida` die RGBA-Farbe beim Lebensdaueranteil `f`, linear zwischen den Punkten der Kurve interpoliert; ohne Kurve wird deckendes Weiß geschrieben. |

### `enum PerfilParticula::ModoAtlas`

Art, wie jedes Partikel den Frame des Atlas wählt: `Vida` (durchläuft alle Frames über die Lebensdauer), `Azar` (ein fester, bei der Entstehung gewählter Frame) oder `Bucle` (beginnt bei einem zufälligen Frame und schreitet mit `cuadrosPorSegundo` voran).

## [`Particulas/SistemaParticulas.h`](../../FunshiEngineGL/src/Particulas/SistemaParticulas.h)

### `class SistemaParticulas`

Partikelsimulation auf der CPU mit begrenztem Budget an lebenden Partikeln: emittiert Partikel von einem Punkt aus mit Emitterparametern und optionalem Profil, integriert Reibung, Schwerkraft und Rotation, wendet die Kurven des Profils an und entfernt die toten. Ist das Budget erschöpft, verwirft sie das älteste; verwendet einen `std::mt19937` mit konfigurierbarem Seed für reproduzierbare Ergebnisse. Es führt eine Tabelle der Profile und eine der eigenen Texturpfade, mit einem Eintrag pro unterschiedlichem Profil oder Pfad mit lebenden Partikeln und der Anzahl der Partikel, die ihn verwenden: Der Eintrag behält das Profil, solange noch ein Partikel davon lebt, auch wenn der Emitter verschwindet, und gibt es frei, wenn das letzte stirbt.

| Funktion | Beschreibung |
|---|---|
| `explicit SistemaParticulas(std::size_t presupuesto=kPresupuestoPorDefecto)` | Erzeugt das leere System mit dem angegebenen Budget (standardmäßig 4000) und den Zufallsgenerator mit dem Seed 12345. |
| `void emitir(const ParametrosEmisor & parametros,const float origen[3],const std::shared_ptr<const PerfilParticula> & perfil=nullptr,const std::string & texturaOverride=std::string ())` | Erstellt ein Partikel in `origen` mit zufälliger Lebensdauer, Größe, Geschwindigkeit und Richtung innerhalb der Bereiche und des Kegels des Emitters; ist ein Profil vorhanden, wird der erste Punkt seiner Kurven angewendet und eine zufällige Drehung sowie ein zufälliges Atlasbild hinzugefügt. Ist das Budget voll, wird das älteste verworfen; tut nichts, wenn das Budget 0 ist. Profil und Pfad werden einmal in den Tabellen registriert und das Partikel speichert ihre Indizes. |
| `void actualizar(float deltaTime)` | Lässt die Simulation um `deltaTime` Sekunden voranschreiten: zieht Lebensdauer ab, wendet Reibung und Schwerkraft an, integriert Position und Rotation, aktualisiert Größe und Farbe gemäß dem Profil und entfernt die toten Partikel. Tut nichts, wenn `deltaTime` nicht positiv ist. Sterbende Partikel geben ihr Profil und ihren Pfad frei. |
| `void limpiar()` | Entfernt alle Partikel. Leert außerdem die Profil- und Pfadtabellen. |
| `const std::deque<Particula> & particulas() const` | Gibt die Sammlung der lebenden Partikel vom ältesten bis zum neuesten zurück. |
| `std::size_t cantidad() const` | Gibt die Anzahl der lebenden Partikel zurück. |
| `const PerfilParticula * perfil(std::uint32_t indice) const` | Gibt das Profil eines Partikels anhand seines `indicePerfil` zurück, oder `nullptr`, wenn es keines hat. |
| `const std::string & texturaOverride(std::uint32_t id) const` | Gibt den eigenen Texturpfad eines Partikels anhand seiner `idTexturaOverride` zurück, oder eine leere Zeichenkette, wenn es keinen hat. |
| `std::size_t perfilesEnUso() const` | Gibt die Anzahl unterschiedlicher Profile mit lebenden Partikeln zurück. |
| `std::size_t rutasEnUso() const` | Gibt die Anzahl unterschiedlicher eigener Texturpfade mit lebenden Partikeln zurück. |
| `std::size_t presupuesto() const` | Gibt das maximale Budget an lebenden Partikeln zurück. |
| `void fijarPresupuesto(std::size_t nuevo)` | Ändert das Budget und verwirft die ältesten Partikel, bis es nicht mehr überschritten wird. Verworfene Partikel geben ihr Profil und ihren Pfad frei. |
| `void fijarSemilla(std::uint32_t semilla)` | Initialisiert den Zufallsgenerator mit dem angegebenen Seed neu. |
| `float uniforme(float minimo,float maximo)` | Gibt eine Zufallszahl in [`minimo`, `maximo`) zurück, indem die Ausgabe des Generators durch dessen Maximum plus eins geteilt wird; gibt `minimo` zurück, ohne den Generator zu verbrauchen, wenn der Bereich leer ist. |
| `void direccionAleatoria(const float direccion[3],float dispersion,float salida[3])` | Schreibt in `salida` eine zufällige Richtung innerhalb des Kegels um `direccion`, mit einer maximalen Öffnung von 90 Grad mal `dispersion` und flächengleichmäßiger Verteilung; ist `direccion` null, wird ein zufälliger Punkt auf der Einheitskugel gewählt. |
| `std::uint32_t registrarPerfil(const std::shared_ptr<const PerfilParticula> & perfil)` | Gibt den Eintrag des Profils in der Tabelle zurück und erhöht dessen Nutzungen: den des zuletzt registrierten Profils, einen genutzten Eintrag mit diesem Profil oder einen freien bzw. neuen. Ohne Profil gibt sie `kSinIndice` zurück. |
| `std::uint32_t registrarRuta(const std::string & ruta)` | Wie `registrarPerfil` für einen eigenen Texturpfad; gibt bei leerem Pfad `kSinIndice` zurück. |
| `void soltar(const Particula & particula)` | Zieht die Nutzung von Profil und Pfad eines ausscheidenden Partikels ab; ein Eintrag ohne Nutzungen gibt das Profil frei bzw. leert den Pfad und wird frei. |

### `struct SistemaParticulas::EntradaPerfil`

Eintrag der Profiltabelle: das gemeinsam genutzte Profil und die Anzahl lebender Partikel, die es verwenden.

### `struct SistemaParticulas::EntradaRuta`

Eintrag der Tabelle eigener Texturpfade: der Pfad und die Anzahl lebender Partikel, die ihn verwenden.

## [`Particulas/SistemaParticulas.cpp`](../../FunshiEngineGL/src/Particulas/SistemaParticulas.cpp)

### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `void productoVectorial(const float a[3],const float b[3],float salida[3])` | Berechnet das Vektorprodukt von `a` und `b` und schreibt es in `salida`. |
| `float norma(const float v[3])` | Gibt die euklidische Norm des dreikomponentigen Vektors zurück. |
| `void normalizar(float v[3])` | Normalisiert den Vektor an Ort und Stelle; ist seine Norm nahezu null, bleibt er unverändert. |
