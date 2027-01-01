# API-Referenz — Animacion

[Español](Animacion.md) · [English](Animacion.en.md) · [Português](Animacion.pt.md) · [Русский](Animacion.ru.md) · **Deutsch** · [日本語](Animacion.ja.md)

Animationslogik der Engine ohne Abhängigkeiten von OpenGL oder ImGui: Keyframe-Clips von `Transform` mit Laden und Speichern in JSON, Daten und CPU-Auswertung von Skeletten mit Skinning sowie Animationszustandsgraphen mit ihrer Laufzeit-Zustandsmaschine. Enthält außerdem die 2D-Geometrie, die der visuelle Editor des Graphen verwendet, um Knoten und Übergangsbögen zu zeichnen und das Hit-Testing des Zeigers aufzulösen.

Jede Datei von `FunshiEngineGL/src/` wird mit ihren Klassen, Structs, Unions und Enums aufgeführt; unter jedem Typ listet eine Tabelle alle seine Memberfunktionen. Funktionen, die zu keinem Typ gehören (frei, auf Namespace-Ebene oder dateiintern), stehen am Ende jeder Datei.

## [`Animacion/ClipAnimacion.h`](../../FunshiEngineGL/src/Animacion/ClipAnimacion.h)

### `enum EasingAnimacion`

Interpolationskurve, die zwischen einem Keyframe und dem nächsten angewendet wird: `Lineal` oder `Suave` (smoothstep).

### `struct KeyframeTransform`

Keyframe eines 2D- oder 3D-`Transform` mit seiner Zeit in Sekunden und optionalen Kanälen für Position, Rotation (`[ánguloEnGrados, ejeX, ejeY, ejeZ]`, dieselbe Konvention wie `Transform::setRotatef`) und Skalierung sowie dem Easing zum nächsten Keyframe. Jeder Kanal hat sein Flag `tiene*`, sodass ein Clip nur einige davon animieren kann.

### `struct PoseAnimacion`

Pose, die sich aus der Auswertung eines `ClipAnimacion` zu einem Zeitpunkt ergibt: Position, Rotation und Skalierung, jeweils mit einem Flag, das angibt, ob der Clip diesen Kanal definiert hat.

### `struct ClipAnimacion`

Deklarativer Animationsclip für `Transform`, bestehend aus einem Namen, einem Schleifen-Flag und einer Liste von `KeyframeTransform`. Wertet pro Kanal interpolierte Posen aus, ohne von OpenGL oder ImGui abzuhängen; verwendet wird er von `AnimadorTransform`, dem Editor und den fensterlosen Tests.

| Funktion | Beschreibung |
|---|---|
| `float duracion() const` | Gibt die Dauer des Clips zurück, die die größte Zeit unter seinen Keyframes ist, oder 0, wenn er keine Keyframes hat. |
| `void ordenarKeyframes()` | Sortiert die Keyframes mit einem stabilen Sortierverfahren aufsteigend nach Zeit, sodass Keyframes mit gleicher Zeit ihre relative Reihenfolge beibehalten. |
| `PoseAnimacion evaluar(float tiempo) const` | Wertet die Pose zum Zeitpunkt `tiempo` (Sekunden) aus, indem jeder Kanal nur zwischen den Keyframes interpoliert wird, die ihn definieren: Position und Skalierung linear und Rotation mit Quaternion-Slerp, unter Anwendung des Easings des vorherigen Keyframes. Außerhalb des Bereichs wird der äußerste Keyframe verwendet; Kanäle ohne Keyframes bleiben in der zurückgegebenen `PoseAnimacion` unmarkiert. Sind die Keyframes nach Zeit sortiert (ohne NaN) und ist `tiempo` nicht NaN, ermittelt sie den Zeitpunkt per Binärsuche und nimmt je Kanal den letzten Keyframe mit diesem Kanal vor dem Schnitt und den ersten ab dem Schnitt; andernfalls durchläuft sie alle Keyframes. Beide Wege wählen dasselbe Paar. |

### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `bool cargarClipDesdeJson(const std::string & rutaAbsoluta,ClipAnimacion & out,std::string & error)` | Lädt einen `ClipAnimacion` aus einer JSON-Datei mit `nombre`, `bucle` und der Liste `keyframes` und validiert dabei Typen, Größen und dass die Zeiten endlich und nicht negativ sind. Gibt `true` zurück und schreibt `out` oder gibt `false` mit dem Grund in `error` zurück, wenn sich die Datei nicht öffnen lässt, die JSON kein gültiges Objekt ist oder ein Feld fehlerhaft ist. |
| `bool guardarClipAJson(const std::string & rutaAbsoluta,const ClipAnimacion & clip,std::string & error)` | Speichert den Clip als eingerücktes JSON (Version, Name, Schleife und nach Zeit sortierte Keyframes mit ihren Kanälen und ihrem Easing) und erstellt fehlende übergeordnete Ordner. Gibt `false` mit dem Grund in `error` zurück, wenn eine Zeit negativ oder nicht endlich ist oder der Ordner nicht erstellt bzw. die Datei nicht geschrieben werden kann. |

## [`Animacion/ClipAnimacion.cpp`](../../FunshiEngineGL/src/Animacion/ClipAnimacion.cpp)

### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `float aplicarEasing(float t,EasingAnimacion easing)` | Wendet die Easing-Kurve auf den normalisierten Faktor `t` an, der auf [0, 1] beschnitten wird: mit `EasingAnimacion::Suave` gibt sie die smoothstep-Interpolation `t²(3 − 2t)` zurück und mit `Lineal` gibt sie `t` unverändert zurück. |
| `glm::quat rotacionACuaternion(const float r[4])` | Wandelt eine Rotation im Format `[ánguloEnGrados, ejeX, ejeY, ejeZ]` in eine Quaternion um, wobei die Achse normalisiert wird; hat die Achse eine nahezu verschwindende Länge, wird die Y-Achse verwendet. |
| `void cuaternionARotacion(const glm::quat & qIn,float out[4])` | Wandelt eine Quaternion in das Format `[ánguloEnGrados, ejeX, ejeY, ejeZ]` um und schreibt sie in `out`: normalisiert, erzwingt ein nicht negatives `w` und verwendet die Y-Achse, wenn der Winkel nahezu null ist. |
| `bool leerVectorFloat(const nlohmann::json & arr,int n,float * out)` | Liest genau `n` Zahlen aus einer JSON-Liste in `out`. Gibt `false` zurück, wenn der Wert keine JSON-Liste der Größe `n` ist oder ein Element nicht numerisch oder nicht endlich ist. |
| `const char * nombreEasing(EasingAnimacion e)` | Gibt den textuellen Namen des Easings zur Serialisierung zurück: `"suave"` für `EasingAnimacion::Suave` und `"lineal"` in allen anderen Fällen. |
| `bool keyframesOrdenados(const std::vector<KeyframeTransform> & keyframes)` | Gibt `true` zurück, wenn die Zeiten der Keyframes nicht abnehmen und keine NaN ist. |

## [`Animacion/Esqueleto.h`](../../FunshiEngineGL/src/Animacion/Esqueleto.h)

### `struct Hueso`

Knochen eines Skeletts mit Skinning: sein Name und die inverse Matrix der Bind-Pose (`offsetMatrix`, von Assimp importiert).

### `struct NodoEsqueleto`

Knoten der Skeletthierarchie mit seinem Namen, seiner lokalen Transformation, dem Index des zugehörigen Knochens und dem Index des Elternknotens. Die Knoten werden in Preorder gespeichert, sodass der Elternknoten stets einen kleineren Index als seine Kinder hat; `-1` bedeutet kein Knochen bzw. kein Elternknoten.

### `struct ClaveVec3`

Animationsschlüssel eines `glm::vec3` (Position oder Skalierung) mit seiner Zeit in Ticks.

### `struct ClaveQuat`

Animationsschlüssel für die Rotation (`glm::quat`) mit seiner Zeit in Ticks.

### `struct CanalHueso`

Animationsspur eines Skelettknotens innerhalb eines Clips: Name des Knotens und Listen der Positions-, Rotations- und Skalierungsschlüssel.

### `struct ClipEsqueletico`

Importierter Skelettanimationsclip (entspricht `aiAnimation` von Assimp): Name, Dauer in Ticks, Ticks pro Sekunde und ein `CanalHueso` pro animiertem Knoten.

| Funktion | Beschreibung |
|---|---|
| `float duracionSegundos() const` | Gibt die Dauer des Clips in Sekunden zurück, indem die Ticks durch `ticksPorSegundo` geteilt werden, das 25 beträgt, wenn es nicht positiv ist; gibt 0 zurück, wenn die Dauer in Ticks nicht positiv ist. |

### `struct DatosEsqueleto`

Vollständiges Skelett, das einem Mesh mit Skinning zugeordnet ist: inverse Matrix der globalen Transformation der Wurzel, Knochentabelle mit ihrer Zuordnung Name→Index, Knotenhierarchie in Preorder und importierte Clips. Dient als Eingabe für `EvaluadorEsqueleto`.

| Funktion | Beschreibung |
|---|---|
| `int buscarClip(const std::string & nombre) const` | Sucht einen Clip nach Namen und gibt seinen Index in `clips` zurück oder -1, wenn er nicht existiert. |

## [`Animacion/EvaluadorEsqueleto.h`](../../FunshiEngineGL/src/Animacion/EvaluadorEsqueleto.h)

### `class EvaluadorEsqueleto`

Auswerter für Skelettposen auf der CPU mit statischen Methoden. Berechnet die finalen Skinning-Matrizen jedes Knochens (`inversaRaizGlobal × global del nodo × offsetMatrix`) für einen Clip oder für die Mischung zweier Clips, ohne von OpenGL abzuhängen.

| Funktion | Beschreibung |
|---|---|
| `static void evaluarPose(const DatosEsqueleto & esqueleto,int indiceClip,float tiempoSegundos,bool bucle,std::vector<glm::mat4> & outMatrices,std::vector<glm::mat4> * outGlobalesHuesos=nullptr,bool ignorarRootMotion=false,Memoria * memoria=nullptr,CacheEsqueleto * cache=nullptr)` | Wertet einen Clip zum Zeitpunkt `tiempoSegundos` aus, indem die Hierarchie in Preorder durchlaufen wird, und schreibt in `outMatrices` eine Skinning-Matrix pro Knochen (bis zu `kMaxHuesos`); wird `outGlobalesHuesos` übergeben, wird auch die globale Pose jedes Knochens gespeichert. Bei einem ungültigen Clip-Index wird die Ruhepose ausgewertet, und mit `ignorarRootMotion` bleibt die Ruhetranslation des Wurzelknochens erhalten. Mit `memoria` werden deren Arbeitsvektoren wiederverwendet, statt neue anzulegen. Mit `cache` entnimmt sie ihm den Kanal jedes Knotens, ob die Schlüssel jedes Kanals sortiert sind, und den Wurzelknoten der Knochen und ergänzt, was fehlt; bei sortierten Schlüsseln sucht sie den Abschnitt per Binärsuche. |
| `static void evaluarPoseConBlend(const DatosEsqueleto & esqueleto,int indiceClipA,float tiempoA,bool bucleA,int indiceClipB,float tiempoB,bool bucleB,float factorBlend,std::vector<glm::mat4> & outMatrices,std::vector<glm::mat4> * outGlobalesHuesos=nullptr,bool ignorarRootMotion=false,Memoria * memoria=nullptr,CacheEsqueleto * cache=nullptr)` | Wertet zwei Clips aus und mischt ihre lokalen Kanäle per TRS (lineare Interpolation von Position und Skalierung, Slerp der Rotation) gemäß dem auf [0, 1] beschnittenen `factorBlend`, wobei 0 nur A und 1 nur B entspricht. An den Extremen oder bei einem negativen Index wird an `evaluarPose` delegiert; Knoten ohne Kanal in einem Clip verwenden ihre Ruhetransformation. Mit `memoria` werden deren Arbeitsvektoren wiederverwendet, statt neue anzulegen. Mit `cache` entnimmt sie ihm den Kanal jedes Knotens, ob die Schlüssel jedes Kanals sortiert sind, und den Wurzelknoten der Knochen und ergänzt, was fehlt; bei sortierten Schlüsseln sucht sie den Abschnitt per Binärsuche. |

### `struct EvaluadorEsqueleto::Memoria`

Optionaler Arbeitsspeicher der Auswertungen: globale Transformationen der Knoten und die Kanäle der Clips A und B, sortiert nach Knotenname (und bei gleichen Namen nach Position im Clip). Ein häufiger Aufrufer wie `AnimadorEsqueletico` behält ihn, um die Kapazität seiner Vektoren wiederzuverwenden; zwischen Aufrufen speichert er keine Ergebnisse.

### `struct EvaluadorEsqueleto::CacheEsqueleto`

Aus einem Skelett abgeleitete Daten, die sich zwischen Auswertungen nicht ändern: je Clip der Kanal jedes Knotens und ob die Positions-, Rotations- und Skalierungsschlüssel jedes Kanals nach Zeit sortiert sind; außerdem der Wurzelknoten der Knochen. Sie werden beim ersten Bedarf einer Auswertung berechnet. Wer ihn übergibt, garantiert, dass er zum ausgewerteten Skelett gehört und dieses sich seit dem Füllen nicht geändert hat.

| Funktion | Beschreibung |
|---|---|
| `void reiniciar()` | Leert den Cache, um ihn mit einem anderen Skelett zu verwenden: verwirft die Daten aller Clips und den Wurzelknoten. |

### `struct EvaluadorEsqueleto::CacheEsqueleto::Clip`

Daten eines Clips im Cache: ob sie bereits berechnet sind, der Index des Kanals jedes Knotens in `ClipEsqueletico::canales` (der letzte, wenn der Clip mehrere für denselben Knoten hat, -1 ohne Kanal) und je Kanal die Bits sortierter Schlüssel (1 Position, 2 Rotation, 4 Skalierung).

## [`Animacion/EvaluadorEsqueleto.cpp`](../../FunshiEngineGL/src/Animacion/EvaluadorEsqueleto.cpp)

### `struct (anonym)::TrsLocal`

Lokale Zerlegung in Translation, Rotation (Quaternion) und Skalierung, die beim Abtasten und Mischen von Skelettkanälen verwendet wird.

### `struct (anonym)::CanalesDeClip`

Suche des Kanals jedes Knotens für einen Clip: verwendet die Tabelle je Knoten und die Bits sortierter Schlüssel aus dem Cache oder ohne Cache den nach Namen sortierten Kanalindex.

| Funktion | Beschreibung |
|---|---|
| `const CanalHueso * canalDe(std::size_t nodo,const std::string & nombre) const` | Gibt den Kanal des Knotens `nodo` (mit Namen `nombre`) aus der Cache-Tabelle oder ohne Cache per Namenssuche im Index zurück; `nullptr`, wenn er keinen Kanal hat. |
| `std::uint8_t ordenDe(const CanalHueso & canal) const` | Gibt die Bits sortierter Schlüssel des Kanals aus dem Cache zurück oder 0 ohne Cache (lineare Suche). |

### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `float tiempoEnTicks(const ClipEsqueletico & clip,float tiempoSegundos,bool bucle)` | Wandelt eine Zeit in Sekunden in Ticks des Clips um (25 Ticks pro Sekunde, wenn der Clip keinen positiven Wert definiert). Mit `bucle` wird das Ergebnis innerhalb der Dauer umgebrochen; ohne Schleife wird es auf [0, Dauer] begrenzt. Gibt 0 zurück, wenn der Clip keine Dauer hat. |
| `glm::vec3 muestrearVec3(const std::vector<ClaveVec3> & claves,float ticks,const glm::vec3 & porDefecto,bool ordenadas)` | Tastet eine Liste von `ClaveVec3`-Schlüsseln bei `ticks` ab, indem zwischen den beiden umgebenden Schlüsseln linear interpoliert wird; außerhalb des Bereichs gibt sie den äußersten Schlüssel zurück und bei leerer Liste `porDefecto`. Mit `ordenadas` sucht sie den Abschnitt per Binärsuche (derselbe Abschnitt wie bei der linearen Suche). |
| `glm::quat muestrearQuat(const std::vector<ClaveQuat> & claves,float ticks,bool ordenadas)` | Tastet eine Liste von Rotationsschlüsseln bei `ticks` mit Slerp zwischen den benachbarten Schlüsseln ab und gibt die normalisierte Quaternion zurück; außerhalb des Bereichs gibt sie den äußersten Schlüssel zurück und bei leerer Liste die Identität. Mit `ordenadas` sucht sie den Abschnitt per Binärsuche. |
| `TrsLocal descomponerMat4(const glm::mat4 & m)` | Zerlegt eine 4×4-Matrix in Translation, Skalierung (Länge jeder Spalte) und Rotation (normalisierte Quaternion der Spalten ohne Skalierung). |
| `glm::mat4 componerMat4(const TrsLocal & trs)` | Setzt eine 4×4-Matrix aus einem `TrsLocal` in der Reihenfolge Translation × Rotation × Skalierung zusammen. |
| `TrsLocal muestrearCanal(const CanalHueso & canal,float ticks,std::uint8_t ordenadas)` | Tastet die Positions-, Rotations- und Skalierungsschlüssel eines `CanalHueso` bei `ticks` ab und gibt das resultierende `TrsLocal` zurück, standardmäßig mit Position 0 und Skalierung 1. `ordenadas` gibt mit Bits (1 Position, 2 Rotation, 4 Skalierung) an, welche Schlüssellisten nach Zeit sortiert sind. |
| `void indexarCanales(const ClipEsqueletico * clip,std::vector<std::pair<const std::string *,const CanalHueso * >> & indice)` | Füllt `indice` (unter Wiederverwendung seiner Kapazität) mit den Kanälen des Clips, sortiert nach Knotenname und bei gleichen Namen nach ihrer Position im Clip; ist `clip` `nullptr`, bleibt er leer. |
| `const CanalHueso * buscarCanal(const std::vector<std::pair<const std::string *,const CanalHueso * >> & indice,const std::string & nombre)` | Sucht per binärer Suche in `indice` den Kanal des Knotens `nombre`; hat der Clip mehrere für diesen Knoten, wird der letzte zurückgegeben. Gibt `nullptr` zurück, wenn es keinen gibt. |
| `int encontrarIndiceNodoRaizHueso(const DatosEsqueleto & esqueleto)` | Gibt den Index des ersten Knotens mit Knochen zurück, der keinen Vorfahren mit Knochen hat (die Wurzel der Knochenhierarchie), oder -1, wenn keiner vorhanden ist. |
| `template<class Clave> bool clavesOrdenadas(const std::vector<Clave> & claves)` | Gibt `true` zurück, wenn die Zeiten der Schlüssel nicht abnehmen und keine NaN ist. |
| `template<class Clave> std::size_t buscarTramo(const std::vector<Clave> & claves,float ticks,bool ordenadas)` | Gibt den ersten Index `i` mit `ticks < claves[i + 1].tiempo` zurück oder `claves.size() - 1`, wenn es keinen gibt. Mit `ordenadas` und mindestens 8 Schlüsseln sucht sie ihn per Binärsuche, mit demselben Ergebnis wie der lineare Durchlauf. |
| `CanalesDeClip prepararCanales(const DatosEsqueleto & esqueleto,int indiceClip,const ClipEsqueletico * clip,IndiceCanales & indice,EvaluadorEsqueleto::CacheEsqueleto * cache)` | Bereitet die Kanalsuche des Clips `indiceClip` vor (`clip` ist `nullptr`, wenn der Index ungültig ist). Mit `cache` berechnet sie je Clip einmalig den Kanal jedes Knotens und die Bits sortierter Schlüssel und nutzt `indice` als Arbeitsspeicher; ohne Cache legt sie in `indice` die nach Namen sortierten Kanäle ab. |
| `int indiceNodoRaiz(const DatosEsqueleto & esqueleto,EvaluadorEsqueleto::CacheEsqueleto * cache)` | Gibt den Wurzelknoten der Knochen (`encontrarIndiceNodoRaizHueso`) zurück, aus dem Cache entnommen und dort gespeichert, wenn einer übergeben wird. |

## [`Animacion/GeometriaGrafoAnimacion.h`](../../FunshiEngineGL/src/Animacion/GeometriaGrafoAnimacion.h)

### `struct GeometriaGrafoAnimacion::Vec2Anim`

2D-Vektor aus `float`, der von der Geometrie des Animationsgraph-Editors verwendet wird.

### `struct GeometriaGrafoAnimacion::RectNodoAnim`

Achsenparalleles Rechteck eines Knotens im Animationsgraphen mit der ID des Knotens sowie seinen minimalen und maximalen Grenzen.

| Funktion | Beschreibung |
|---|---|
| `Vec2Anim centro() const` | Gibt den Mittelpunkt des Rechtecks zurück. |

### `struct GeometriaGrafoAnimacion::GeometriaArcoAnim`

Berechnete Geometrie einer Graph-Transition als quadratische Bézierkurve: IDs der Transition und ihrer Zustände, Start-, Kontroll- und Endpunkt, Mittelpunkt der Kurve, Mittelpunkt zwischen den Zentren, Tangenten in der Mitte und am Ende sowie die Angabe, ob der Kontrollpunkt manuell gesetzt ist.

### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `Vec2Anim anclajeBordeRect(const RectNodoAnim & rect,Vec2Anim objetivo)` | Schneidet den Strahl, der vom Mittelpunkt des Rechtecks nach `objetivo` verläuft, mit dem Rand des Rechtecks und gibt diesen Ankerpunkt zurück. Ist das Rechteck entartet, gibt sie den Mittelpunkt zurück, und fällt das Ziel mit dem Mittelpunkt zusammen, gibt sie den Mittelpunkt des rechten Rands zurück. |
| `Vec2Anim evaluarCuadratica(Vec2Anim p0,Vec2Anim q,Vec2Anim p2,float t)` | Wertet die quadratische Bézierkurve mit den Punkten `p0`, `q` und `p2` am Parameter `t` aus und gibt den resultierenden Punkt zurück. |
| `float distanciaPuntoSegmento(Vec2Anim p,Vec2Anim a,Vec2Anim b)` | Gibt den minimalen euklidischen Abstand des Punkts `p` zum Segment `a`–`b` zurück; ist das Segment degeneriert, den Abstand zu `a`. |
| `int hitPuertoSalida(const std::vector<RectNodoAnim> & nodosPantalla,float mouseX,float mouseY,float zoom)` | Ermittelt, welcher Knoten seinen Ausgangsport (rechter Rand) unter dem Zeiger in Bildschirmkoordinaten hat, wobei ein toleranter Radius und ein seitlicher Streifen verwendet werden, die mit `zoom` wachsen, und die Knoten in umgekehrter z-Reihenfolge durchlaufen werden. Gibt die Kennung des Knotens zurück oder 0, wenn keiner gefunden wird. |
| `int buscarDestinoTransicion(const std::vector<RectNodoAnim> & nodosPantalla,int desdeId,float mouseX,float mouseY,float zoom,bool permitirAutoTransicion=false)` | Sucht beim Ablegen einer Transition den Zielknoten: zuerst den Knoten, dessen Inneres den Zeiger enthält, und andernfalls den nächstgelegenen innerhalb eines Rands um den Knoten oder eines Radius um den linken Eingangsport, beide mit `zoom` skaliert. Schließt „Beliebiger Zustand“ und, sofern `permitirAutoTransicion` nicht `true` ist, den Ursprungsknoten aus; gibt 0 zurück, wenn kein Ziel gefunden wird. |
| `std::vector<GeometriaArcoAnim> calcularGeometriasTransiciones(const GrafoAnimacion & grafo,float anchoNodo,float altoNodo,float anchoAny,float altoAny)` | Berechnet in Weltkoordinaten die `GeometriaArcoAnim` jeder Transition des Graphen. Trennt bidirektionale oder parallele Transitionen automatisch durch senkrechte Versätze, zeichnet Selbsttransitionen als Schleife über dem oberen Rand und beachtet den gespeicherten manuellen Versatz; lässt Transitionen aus, deren Zustände nicht existieren. |
| `void calcularOffsetDesdePuntoMedio(const RectNodoAnim & rectA,const RectNodoAnim & rectB,Vec2Anim puntoMedioObjetivoMundo,float & outOffsetX,float & outOffsetY)` | Berechnet in `outOffsetX` und `outOffsetY` den Versatz des Kontrollpunkts relativ zum Mittelpunkt zwischen den Zentren, damit die Kurve bei `t = 0.5` durch `puntoMedioObjetivoMundo` verläuft. Für Selbsttransitionen löst sie dies direkt, andernfalls iteriert sie viermal und verankert die Endpunkte erneut am Rand jedes Knotens. |
| `int hitTransicionPantalla(const std::vector<GeometriaArcoAnim> & arcosMundo,float origenX,float origenY,float zoom,float mouseX,float mouseY,float umbralPx=10.0f)` | Rechnet jeden Bogen mit `origenX`, `origenY` und `zoom` in Bildschirmkoordinaten um, nähert ihn mit 20 Segmenten an und gibt die Kennung des dem Zeiger am nächsten liegenden Übergangs unterhalb von `umbralPx` zurück oder 0, wenn keiner innerhalb des Schwellenwerts liegt. |

## [`Animacion/GeometriaGrafoAnimacion.cpp`](../../FunshiEngineGL/src/Animacion/GeometriaGrafoAnimacion.cpp)

### `struct GeometriaGrafoAnimacion::(anonym)::ClavePar`

Schlüssel aus dem Paar von Quell- und Ziel-ID einer Transition, der zum Gruppieren von Transitionen zwischen denselben Zuständen dient.

| Funktion | Beschreibung |
|---|---|
| `bool operator ==(const ClavePar & o) const` | Vergleicht zwei `ClavePar`: gibt `true` zurück, wenn sowohl Ursprung als auch Ziel übereinstimmen. |

### `struct GeometriaGrafoAnimacion::(anonym)::HashClavePar`

Hash-Funktor für `ClavePar`, der die beiden IDs zu einem `std::size_t` kombiniert.

| Funktion | Beschreibung |
|---|---|
| `std::size_t operator ()(const ClavePar & k) const` | Berechnet den Hash des Schlüssels, indem die Ursprungskennung um 32 Bit verschoben und per XOR mit der Zielkennung kombiniert wird. |

### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `Vec2Anim normalizar(Vec2Anim v,Vec2Anim respaldo)` | Normalisiert den Vektor `v`; ist seine Länge nahezu null, wird `respaldo` zurückgegeben. |
| `float distanciaPuntoRect(float px,float py,const RectNodoAnim & r)` | Gibt den euklidischen Abstand des Punkts (`px`, `py`) zum Rechteck `r` zurück, der 0 ist, wenn der Punkt innerhalb liegt. |
| `bool obtenerRectMundo(const GrafoAnimacion & grafo,int id,float anchoNodo,float altoNodo,float anchoAny,float altoAny,RectNodoAnim & out)` | Ermittelt in `out` das Rechteck des Knotens `id` in Weltkoordinaten: für `kIdCualquierEstado` werden die Position des Knotens "Cualquier Estado" und seine eigene Größe verwendet, für einen Zustand dessen Position und die Knotengröße. Gibt `false` zurück, wenn der Zustand nicht existiert. |

## [`Animacion/GrafoAnimacion.h`](../../FunshiEngineGL/src/Animacion/GrafoAnimacion.h)

### `enum TipoParametroAnimacion`

Typ eines Parameters des Animationsgraphen: `Bool`, `Int`, `Float` oder `Trigger` (Boolescher Wert, der beim Auslösen einer Transition verbraucht wird).

### `struct ParametroAnimacion`

In einem `GrafoAnimacion` deklarierter Parameter mit seinem Namen, Typ und den booleschen, ganzzahligen und Gleitkomma-Anfangswerten.

### `enum TipoEstadoAnimacion`

Animationstyp, den ein Zustand des Graphen abspielt: `Sprite2D` (Spritesheet mit `Animador2D`), `Transform` (Clip `.anim.json`) oder `Esqueletico` (Clip eines Skeletts).

### `struct EstadoAnimacion`

Zustand eines `GrafoAnimacion`: ID, Name, Position im Editor, ob es der Anfangszustand ist, und sein Typ. Speichert die Spritesheet-Konfiguration (Textur, Spalten, Zeilen, Frame-Bereich und fps) und die Clip-Konfiguration (Pfad oder Name, Geschwindigkeit, Blend-Dauer und Schleife).

### `enum OperadorCondicionAnim`

Vergleichsoperator einer Transitionsbedingung: `EsTrue`, `EsFalse`, `Igual`, `Distinto`, `Mayor`, `MayorIgual`, `Menor`, `MenorIgual` oder `Disparado` (für Trigger).

### `struct CondicionTransicionAnim`

Bedingung einer Transition, die einen Parameter anhand seines Namens mit einem Operator und einem ganzzahligen oder Gleitkomma-Schwellenwert vergleicht.

### `struct TransicionAnimacion`

Transition zwischen zwei Zuständen des Graphen (`desdeId` gleich `kIdCualquierEstado` bedeutet, dass sie von „Beliebiger Zustand“ ausgeht). Legt fest, ob auf das Ende des Clips gewartet wird, die Blend-Dauer, die Liste der Bedingungen, die alle erfüllt sein müssen, und einen optionalen manuellen Versatz des Bogens im Editor.

### `struct GrafoAnimacion`

Serialisierbarer Zustandsgraph für Animationen: Name, Position des Knotens „Beliebiger Zustand“, Parameter, Zustände und Transitionen. Bietet Suchen nach ID oder Name und das Erzeugen von IDs; ausgewertet wird er von `MaquinaEstadosAnimacion`, bearbeitet vom visuellen Graph-Editor.

| Funktion | Beschreibung |
|---|---|
| `int siguienteIdEstado() const` | Gibt eine freie Zustandskennung zurück: die größte Kennung der Zustände plus eins. |
| `int siguienteIdTransicion() const` | Gibt eine freie Übergangskennung zurück: die größte Kennung der Übergänge plus eins. |
| `const EstadoAnimacion * buscarEstado(int id) const` | Sucht einen Zustand nach Kennung und gibt einen konstanten Zeiger darauf zurück oder `nullptr`, wenn er nicht existiert. |
| `EstadoAnimacion * buscarEstado(int id)` | Sucht einen Zustand nach Kennung und gibt einen änderbaren Zeiger darauf zurück oder `nullptr`, wenn er nicht existiert. |
| `const EstadoAnimacion * buscarEstadoPorNombre(const std::string & nombre) const` | Sucht den ersten Zustand mit dem angegebenen Namen und gibt einen Zeiger darauf zurück oder `nullptr`, wenn er nicht existiert. |
| `const EstadoAnimacion * estadoInicial() const` | Gibt den ersten als initial markierten Zustand zurück; ist keiner markiert, den ersten Zustand, oder `nullptr`, wenn der Graph keine Zustände hat. |
| `const ParametroAnimacion * buscarParametro(const std::string & nombre) const` | Sucht einen Parameter nach Namen und gibt einen konstanten Zeiger darauf zurück oder `nullptr`, wenn er nicht existiert. |
| `ParametroAnimacion * buscarParametro(const std::string & nombre)` | Sucht einen Parameter nach Namen und gibt einen änderbaren Zeiger darauf zurück oder `nullptr`, wenn er nicht existiert. |
| `static GrafoAnimacion crearPorDefecto(const std::string & nombre="Controlador")` | Erstellt einen Graphen mit dem angegebenen Namen (`"Controlador"`, wenn leer) und einem einzigen Anfangszustand `Sprite2D` namens „Idle“ mit der Kennung 1. |

### `class MaquinaEstadosAnimacion`

Laufzeitauswerter eines `GrafoAnimacion`, der den Graphen nicht besitzt, sondern nur referenziert. Hält die aktuellen Werte der booleschen, ganzzahligen, Gleitkomma- und Trigger-Parameter sowie den aktiven Zustand und wertet in jedem Frame die Transitionen aus. Die Bedingungen der Übergänge werden beim ersten Auswerten in Wert- und Parameterindizes aufgelöst, und die Übergänge werden nach Ausgangszustand gruppiert.

| Funktion | Beschreibung |
|---|---|
| `void reiniciarConGrafo(const GrafoAnimacion * grafo)` | Ordnet die Maschine dem angegebenen Graphen zu und setzt ihren Zustand zurück: Lädt die Anfangswerte jedes Parameters je nach Typ, setzt die Trigger auf `false` und aktiviert den Anfangszustand des Graphen (0, wenn es keinen Graphen gibt oder er keine Zustände hat). Macht die aufgelösten Indizes ungültig. |
| `void actualizarReferenciaGrafo(const GrafoAnimacion * grafo)` | Ändert den referenzierten Graphen, ohne die Parameter zurückzusetzen; existiert der aktive Zustand im neuen Graphen nicht, wechselt sie in den Anfangszustand, und mit `nullptr` setzt sie den aktiven Zustand auf 0. Macht die aufgelösten Indizes ungültig. |
| `void setBool(const std::string & nombre,bool valor)` | Weist den Wert des booleschen Parameters `nombre` zu. |
| `void setInt(const std::string & nombre,int valor)` | Weist den Wert des ganzzahligen Parameters `nombre` zu. |
| `void setFloat(const std::string & nombre,float valor)` | Weist den Wert des Gleitkommaparameters `nombre` zu; ignoriert nicht endliche Werte. |
| `void dispararTrigger(const std::string & nombre)` | Aktiviert den Trigger `nombre`, der aktiv bleibt, bis ein Übergang ihn verbraucht oder `limpiarTriggers` aufgerufen wird. |
| `void limpiarTriggers()` | Setzt alle Trigger auf `false`. |
| `bool getBool(const std::string & nombre,bool defecto=false) const` | Gibt den Live-Wert des booleschen Parameters `nombre` zurück oder `defecto`, wenn er nicht registriert ist. |
| `int getInt(const std::string & nombre,int defecto=0) const` | Gibt den Live-Wert des ganzzahligen Parameters `nombre` zurück oder `defecto`, wenn er nicht registriert ist. |
| `float getFloat(const std::string & nombre,float defecto=0.0f) const` | Gibt den Live-Wert des Gleitkommaparameters `nombre` zurück oder `defecto`, wenn er nicht registriert ist. |
| `int estadoActualId() const` | Gibt die Kennung des aktiven Zustands zurück (0, wenn keiner vorhanden ist). |
| `const EstadoAnimacion * estadoActual() const` | Gibt den aktiven Zustand des referenzierten Graphen zurück oder `nullptr`, wenn kein Graph oder kein aktiver Zustand vorhanden ist. |
| `std::string nombreEstadoActual() const` | Gibt den Namen des aktiven Zustands zurück oder eine leere Zeichenkette, wenn keiner vorhanden ist. |
| `bool forzarEstadoPorId(int id)` | Aktiviert direkt den Zustand mit der Kennung `id`, ohne Übergänge auszuwerten. Gibt `false` zurück, wenn kein Graph vorhanden ist oder der Zustand nicht existiert. |
| `bool forzarEstadoPorNombre(const std::string & nombre)` | Aktiviert direkt den ersten Zustand mit dem angegebenen Namen. Gibt `false` zurück, wenn kein Graph vorhanden ist oder der Zustand nicht existiert. |
| `bool evaluarTransiciones(bool clipFinalizado,float * blendOut=nullptr)` | Wertet zuerst die Übergänge aus, die vom aktiven Zustand ausgehen, und danach die von „Cualquier Estado“, und wendet den ersten an, dessen Bedingungen alle erfüllt sind (unter Beachtung von `esperarFinClip` mit `clipFinalizado`; ein Übergang ohne Bedingungen löst nur am Clip-Ende aus). Beim Anwenden werden seine Trigger verbraucht, der Zustand gewechselt, die Blend-Dauer in `blendOut` geschrieben, sofern nicht null, und `true` zurückgegeben. Vorher löst sie die Indizes auf, wenn sie ungültig sind oder sich die Anzahl der Parameter oder Übergänge geändert hat, und durchläuft die nach Ausgangszustand gruppierten Übergänge in der Reihenfolge des Graphen. |
| `void invalidarIndices()` | Lässt die nächste Auswertung die Indizes von Parametern und Übergängen erneut auflösen. Wird aufgerufen, wenn der referenzierte Graph an Ort und Stelle geändert wurde. |
| `bool cumpleCondicion(const CondicionTransicionAnim & cond,const CondicionResuelta & resuelta) const` | Wertet eine bereits aufgelöste Bedingung gegen die aktuellen Parameterwerte aus und verwendet den Anfangswert des deklarierten Parameters, wenn kein aktueller Wert vorhanden ist. Vergleicht je nach Parametertyp (Ganzzahl, Boolean oder Gleitkomma mit Toleranz 1e-4 bei Gleichheit) und gibt `true` zurück, wenn sie erfüllt ist. |
| `void consumirTriggersDe(std::size_t transicion)` | Setzt die von den `Disparado`-Bedingungen des Übergangs mit diesem Index verwendeten Trigger auf `false`. |
| `int indiceValores(const std::string & nombre)` | Gibt den Index der aktuellen Werte des Namens zurück und legt sie (alle abwesend) an, wenn sie noch nicht existieren. |
| `const ValoresParametro * buscarValores(const std::string & nombre) const` | Gibt die aktuellen Werte des Namens zurück oder `nullptr`, wenn sie nicht existieren. |
| `int indiceParametro(const std::string & nombre) const` | Gibt den Index des ersten deklarierten Parameters mit diesem Namen zurück oder -1. |
| `CondicionResuelta resolverCondicion(const CondicionTransicionAnim & cond) const` | Löst eine Bedingung über den Namen auf, ohne Werte anzulegen; wird bei einem Übergang verwendet, dessen Anzahl an Bedingungen sich seit dem Auflösen der Indizes geändert hat. |
| `void asegurarIndices()` | Löst die Bedingungen aller Übergänge auf und gruppiert sie nach Ausgangszustand, wenn die Indizes ungültig sind oder sich die Anzahl der Parameter oder Übergänge des Graphen geändert hat. |
| `bool condicionesResueltas(std::size_t transicion) const` | Gibt `true` zurück, wenn die aufgelösten Bedingungen des Übergangs noch der aktuellen Anzahl seiner Bedingungen entsprechen. |

### `struct MaquinaEstadosAnimacion::ValoresParametro`

Aktuelle Werte eines Parameternamens: einer je Typ (Boolean, Ganzzahl, Gleitkomma und Trigger), jeder vorhanden oder abwesend; abwesend bedeutet, dass Lesezugriffe den Standardwert verwenden.

### `struct MaquinaEstadosAnimacion::CondicionResuelta`

Aufgelöste Bedingung: Index der aktuellen Werte ihres Parameters und des ersten deklarierten Parameters mit diesem Namen (-1, wenn es keinen gibt).

### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `bool cargarGrafoAnimacionDesdeJson(const std::string & rutaAbsoluta,GrafoAnimacion & out,std::string & error)` | Lädt einen `GrafoAnimacion` aus JSON und wendet dabei Standardwerte und Mindestgrenzen auf die Felder an (Spalten und Zeilen mindestens 1, fps mindestens 0.1, Geschwindigkeiten und Blends nicht negativ). Verwirft Parameter ohne Namen, Bedingungen ohne Parameter und Übergänge ohne Ziel; gibt `false` mit dem Grund in `error` zurück, wenn sich die Datei nicht öffnen lässt oder kein JSON-Objekt ist. |
| `bool guardarGrafoAnimacionAJson(const std::string & rutaAbsoluta,const GrafoAnimacion & grafo,std::string & error)` | Serialisiert den Graphen als eingerücktes JSON (Version, Name, Position von "Cualquier Estado", Parameter, Zustände und Übergänge mit ihren Bedingungen) und schreibt ihn nach `rutaAbsoluta`, wobei die übergeordneten Ordner erstellt werden. Gibt `false` mit dem Grund in `error` zurück, wenn der Ordner nicht erstellt oder die Datei nicht geschrieben werden kann. |

## [`Animacion/GrafoAnimacion.cpp`](../../FunshiEngineGL/src/Animacion/GrafoAnimacion.cpp)

### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `const char * tipoParamATexto(TipoParametroAnimacion t)` | Gibt den Textnamen eines `TipoParametroAnimacion` (`"bool"`, `"int"`, `"float"` oder `"trigger"`) zur Serialisierung zurück. |
| `TipoParametroAnimacion tipoParamDesdeTexto(const std::string & s)` | Wandelt einen Text in `TipoParametroAnimacion` um; jeder nicht erkannte Wert ergibt `Bool`. |
| `const char * tipoEstadoATexto(TipoEstadoAnimacion t)` | Gibt den Textnamen eines `TipoEstadoAnimacion` (`"sprite2d"`, `"transform"` oder `"esqueletico"`) zur Serialisierung zurück. |
| `TipoEstadoAnimacion tipoEstadoDesdeTexto(const std::string & s)` | Wandelt einen Text in `TipoEstadoAnimacion` um; jeder nicht erkannte Wert ergibt `Sprite2D`. |
| `const char * operadorATexto(OperadorCondicionAnim op)` | Gibt den Text eines `OperadorCondicionAnim` zur Serialisierung zurück (`"es_true"`, `"es_false"`, `"=="`, `"!="`, `">"`, `">="`, `"<"`, `"<="` oder `"disparado"`). |
| `OperadorCondicionAnim operadorDesdeTexto(const std::string & s)` | Wandelt einen Text in einen `OperadorCondicionAnim` um; jeder nicht erkannte Wert liefert `EsTrue`. |
