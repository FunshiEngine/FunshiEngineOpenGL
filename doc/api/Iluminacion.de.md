# API-Referenz — Iluminacion

[Español](Iluminacion.md) · [English](Iluminacion.en.md) · [Português](Iluminacion.pt.md) · [Русский](Iluminacion.ru.md) · **Deutsch** · [日本語](Iluminacion.ja.md)

Beleuchtungsberechnung auf der CPU. `LightSystem` extrahiert die Daten der Lichter der Szene, `SeleccionLuces` wählt die Lichter aus, die jeden Zeichenaufruf beeinflussen, und `MatrizLuz` erstellt die View- und Projektionsmatrizen der Shadow-Maps für gerichtete, Spot- und Cube-Schatten.

Jede Datei von `FunshiEngineGL/src/` wird mit ihren Klassen, Structs, Unions und Enums aufgeführt; unter jedem Typ listet eine Tabelle alle seine Memberfunktionen. Funktionen, die zu keinem Typ gehören (frei, auf Namespace-Ebene oder dateiintern), stehen am Ende jeder Datei.

## [`Iluminacion/LightSystem.h`](../../FunshiEngineGL/src/Iluminacion/LightSystem.h)

### `struct LightData`

CPU-Beschreibung eines Lichts der Szene, bereit zum Hochladen als Uniforms des shaders: Typ (0 gerichtet, 1 Punkt, 2 Spot), Position in der Welt (Richtung bei gerichteten Lichtern), Richtung, Umgebungs-, diffuse und spekulare Farbe, konstante, lineare und quadratische Abschwächungskoeffizienten und Cutoff-Winkel des Spots in Grad.

### `class LightSystem`

Beleuchtungssubsystem auf der CPU ohne OpenGL-Zustand: durchläuft die Objekte der Szene, übernimmt deren aktive `Light`-Komponenten und exportiert pro Licht ein `LightData` für den Renderer. Speichert das globale Umgebungslicht und definiert `kMaxLights` (16), das Maximum an Lichtern pro Zeichenvorgang.

| Funktion | Beschreibung |
|---|---|
| `LightSystem()` | Standardkonstruktor: schwaches graues globales Umgebungslicht (0.15, 0.15, 0.15, 1). |
| `~LightSystem() = default` | Standarddestruktor. |
| `void setGlobalAmbient(float r,float g,float b)` | Setzt die Farbe des globalen Umgebungslichts mit Alpha 1. |
| `const float * getGlobalAmbient() const` | Gibt einen Zeiger auf die vier RGBA-Komponenten des globalen Umgebungslichts zurück. |
| `void collectLights(ListaDE<GameObject * > * objects,std::vector<LightData> & luces,std::vector<GameObject * > * duenos=nullptr) const` | Leert `luces` und füllt es in der Reihenfolge der Liste mit den Daten jedes in der Hierarchie aktiven Objekts, das `Light` besitzt, ohne Mengenbegrenzung. Wird `duenos` übergeben, wird es parallel mit dem Objekt jedes Lichts gefüllt. |
| `void collectLights(SceneRegistry & registro,std::vector<LightData> & luces,std::vector<GameObject * > * duenos=nullptr) const` | Wie die Version mit Liste, über die Objekte der Szene der Registry: durchläuft deren `Light`-Ansicht (nur die Objekte mit Licht, in der Reihenfolge der linearen Ansicht) statt aller Objekte. |

## [`Iluminacion/LightSystem.cpp`](../../FunshiEngineGL/src/Iluminacion/LightSystem.cpp)

### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `void rotarAdelante(float anguloGrados,const float * eje,float out[3])` | Dreht den Vorwärtsvektor (0, 0, -1) um den Winkel in Grad um die gegebene Achse (Rodrigues-Formel) und schreibt das Ergebnis in `out`; ist der Winkel 0 oder die Achse nahezu null, bleibt (0, 0, -1). |
| `void extraerDatosLuz(Light * light,Transform * transform,LightData & out)` | Füllt ein `LightData` mit Typ, Umgebungs-, Diffus- und Spekularfarbe, Abschwächung und Cutoff-Winkel der Komponente `Light`, der Position des globalen Transforms und, außer bei Punktlichtern, der gedrehten Vorwärtsrichtung; bei gerichteten Lichtern speichert die Position die Richtung. |
| `void recogerLuces(ListaDE<GameObject * > * objetos,SceneRegistry * registro,std::vector<LightData> & luces,std::vector<GameObject * > * duenos)` | Leert `luces` (und `duenos`) und sammelt die Lichter der aktiven Objekte mit `Light` in der Reihenfolge von `objetos`, über die Lichtansicht, wenn `registro` ihr Besitzer ist; beide Überladungen von `collectLights` verwenden sie. |

## [`Iluminacion/MatrizLuz.h`](../../FunshiEngineGL/src/Iluminacion/MatrizLuz.h)

### `struct FocoLuz`

Parameter des orthografischen Frustums, aus dem ein Licht die Shadow-Map projiziert: Position, Einheitsrichtung, halbe Seitenlänge (`radio`) sowie nahe und ferne Ebene.

### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `glm::mat4 vistaLuz(const glm::vec3 & posicion,const glm::vec3 & direccion)` | Gibt die View-Matrix zurück, die von `posicion` in die normalisierte `direccion` blickt (nach unten, wenn diese null ist), mit einem Aufwärtsvektor, der eine Entartung bei vertikalen Richtungen vermeidet. |
| `glm::mat4 proyeccionLuz(float radio,float cerca,float lejos)` | Gibt die orthografische Projektion einer Box der Seitenlänge `2*radio` zwischen der nahen und der fernen Clippingebene zurück, wobei ein Mindestradius von 0.001 und eine ferne Ebene vor der nahen erzwungen werden. |
| `glm::mat4 matrizLuz(const FocoLuz & foco)` | Gibt die vollständige Matrix des Spotlights zurück: orthografische Projektion mal Lichtansicht. |
| `FocoLuz focoPosicional(const glm::vec3 & posicion,const glm::vec3 & direccion,float radio,float alcance)` | Gibt einen `FocoLuz` an der Position des Lichts mit der angegebenen Richtung und dem angegebenen Radius zurück, mit Nahebene 0.05 und Fernebene gleich `alcance`. |
| `FocoLuz focoDireccional(const glm::vec3 & centro,const glm::vec3 & direccion,float radio,float alcance)` | Gibt einen `FocoLuz` für ein gerichtetes Licht zurück: normalisiert die Richtung, setzt die Position `alcance` Einheiten hinter das Zentrum und verwendet Ebenen von 0.05 bis `2*alcance`. |
| `glm::mat4 matrizDireccionalEstable(const glm::vec3 & centro,const glm::vec3 & direccion,float radio,float alcance,int resolucion)` | Gibt die Matrix eines gerichteten Lichts zurück, dessen Zentrum im Lichtraum auf das Texelraster der Map mit `resolucion` gerundet wird, damit sich der Schatten nur um ganze Texel verschiebt; bei nicht positiver Auflösung wird nicht gerundet. |
| `glm::mat4 matrizDireccionalEnvolvente(const glm::vec3 & centro,const glm::vec3 & direccion,float radio,int resolucion,float profMin,float profMax)` | Gibt die Matrix eines gerichteten Lichts zurück, die eine Box der Seitenlänge `2*radio` um das am Texelraster ausgerichtete Zentrum und eine Tiefe von `profMin` bis `profMax` entlang der Richtung mit einem Spielraum abdeckt; ist der Bereich ungültig, wird ±`radio` verwendet. |
| `bool cajaFueraDelVolumen(const glm::mat4 & matriz,const glm::vec3 & minimo,const glm::vec3 & maximo)` | Gibt `true` zurück, wenn die acht Ecken der Weltbox in Clip-Koordinaten der Matrix auf der Außenseite derselben Ebene des Volumens liegen. Kann eine Box, die das Volumen nicht berührt, als innen betrachten, aber niemals umgekehrt. |
| `glm::vec3 centroSombraDireccional(const glm::vec3 & posicionCamara,const glm::vec3 & frenteCamara,float alturaPlano,float radio)` | Gibt das Zentrum des gerichteten Schattens zurück: den Punkt, an dem die Blickrichtung der Kamera die horizontale Ebene in `alturaPlano` schneidet, wenn sie nach unten blickt und nicht mehr als 20 Radien entfernt ist, andernfalls den Punkt einen halben Radius vor der Kamera. |
| `float campoSpotGrados(float anguloCorteGrados)` | Gibt das Sichtfeld in Grad der Perspektive eines Spots zurück: das Doppelte des Cutoff-Winkels plus 4 Grad, begrenzt zwischen 2 und 170. |
| `glm::mat4 matrizLuzSpot(const glm::vec3 & posicion,const glm::vec3 & direccion,float anguloCorteGrados,float alcance)` | Gibt die Matrix eines Spotlights zurück: quadratische Perspektive mit dem Sichtfeld `campoSpotGrados` und Ebenen von `planoCercanoLuz(alcance)` bis `alcance`, multipliziert mit der Lichtansicht. |
| `float planoCercanoLuz(float alcance)` | Gibt die nahe Clippingebene der perspektivischen Projektionen der Lichter zurück: 0.2 % der Reichweite, mindestens 0.05. |
| `void matricesCaraCubo(const glm::vec3 & posicion,float alcance,glm::mat4 salida[kCarasCuboLuz])` | Schreibt in `salida` die sechs Matrizen (90-Grad-Perspektive pro Ansicht) eines Punktlichts, eine pro Cubemap-Fläche, in der Reihenfolge und mit den Aufwärtsvektoren der OpenGL-Konvention (+X, -X, +Y, -Y, +Z, -Z). |

## [`Iluminacion/MatrizLuz.cpp`](../../FunshiEngineGL/src/Iluminacion/MatrizLuz.cpp)

### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `glm::vec3 auxiliarVista(const glm::vec3 & direccion)` | Gibt den Hilfsvektor nach oben für die Lichtansicht zurück: (0, 0, 1), wenn die Richtung nahezu senkrecht ist, andernfalls (0, 1, 0). |
| `glm::vec3 direccionUnitaria(const glm::vec3 & direccion)` | Gibt die normalisierte Richtung zurück oder (0, -1, 0), wenn ihre Länge nahezu null ist. |

## [`Iluminacion/SeleccionLuces.h`](../../FunshiEngineGL/src/Iluminacion/SeleccionLuces.h)

### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `float intensidadA(const LightData & luz,float distancia)` | Gibt die Intensität (die größte diffuse oder spiegelnde Komponente) zurück, die das Licht in der angegebenen Entfernung beiträgt, geteilt durch die konstante, lineare und quadratische Abschwächung; bei gerichteten Lichtern hängt sie nicht von der Entfernung ab. |
| `int seleccionar(const LightData * luces,int cantidad,const float centro[3],float radio,int salida[LightSystem::kMaxLights])` | Wählt bis zu `LightSystem::kMaxLights` Lichter für ein Zeichnen mit Kugel (Mittelpunkt, Radius) aus: zuerst die gerichteten mit ausreichender Intensität und dann die Punkt- und Spotlichter, die am Rand der Kugel mindestens `kUmbralLuz` beitragen (und sie mit ihrem Kegel berühren), die intensivsten zuerst. Schreibt die sortierten Indizes in `salida` und gibt die Anzahl zurück. |

## [`Iluminacion/SeleccionLuces.cpp`](../../FunshiEngineGL/src/Iluminacion/SeleccionLuces.cpp)

### `struct SeleccionLuces::seleccionar::Candidata`

Kandidat eines Punkt- oder Spotlichts für einen Zeichenvorgang: seine Intensität am nächstgelegenen Punkt der Kugel und sein Index im Lichterarray.

### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `float maximo3(const float v[3])` | Gibt die größte der drei Komponenten des Vektors zurück. |
| `bool fueraDelCono(const LightData & luz,const float centro[3],float radio)` | Gibt `true` zurück, wenn die Kugel (Zentrum, Radius) vollständig außerhalb des Spot-Kegels liegt, das heißt, wenn der Winkel zwischen der Achse und dem Zentrum die Öffnung plus den von der Kugel eingenommenen Winkel überschreitet; bei einer Öffnung von 90 Grad oder mehr oder wenn das Licht innerhalb der Kugel liegt, wird `false` zurückgegeben. |
