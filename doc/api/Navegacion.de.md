# API-Referenz — Navegacion

[Español](Navegacion.md) · [English](Navegacion.en.md) · [Português](Navegacion.pt.md) · [Русский](Navegacion.ru.md) · **Deutsch** · [日本語](Navegacion.ja.md)

Navigation von Agenten auf einem 2.5D-Raster. Backt das Raster durch Abfrage der Physik-Engine mit Strahlen, markiert freie, blockierte oder Tür-Zellen mit ihrer Bodenhöhe und berechnet Wege mit A* in acht Richtungen mit Glättung per Sichtlinie.

Jede Datei von `FunshiEngineGL/src/` wird mit ihren Klassen, Structs, Unions und Enums aufgeführt; unter jedem Typ listet eine Tabelle alle seine Memberfunktionen. Funktionen, die zu keinem Typ gehören (frei, auf Namespace-Ebene oder dateiintern), stehen am Ende jeder Datei.

## [`Navegacion/NavGrid2D.h`](../../FunshiEngineGL/src/Navegacion/NavGrid2D.h)

### `class NavGrid2D`

2.5D-Navigationsgitter auf der XZ-Ebene: jede Zelle speichert ihren Zustand (blockiert, frei oder Tür), die Bodenhöhe und Zusatzkosten, die Türen und Ränder an Wänden bestrafen. Wird anhand von Strahlen des `PhysicsEngine` gebacken oder manuell konfiguriert und berechnet Pfade mit A* und Glättung über Sichtlinien.

| Funktion | Beschreibung |
|---|---|
| `void limpiar()` | Leert das Raster, setzt Breite und Höhe auf 0 und gibt Zellen, Höhen und Kosten frei. |
| `bool valida() const` | Gibt `true` zurück, wenn das Raster positive Abmessungen und geladene Zellen hat. |
| `bool hornear(PhysicsEngine & fisica,float minX,float minZ,float maxX,float maxZ,float tamCelda=0.65f,float radioAgente=0.40f,float alturaReferencia=0.0f)` | Erstellt das Raster über dem angegebenen Rechteck (Zellengröße begrenzt auf [0,25, 4] und bis zu 256x256 Zellen): Für jede Zelle wird ein vertikaler Strahl geworfen, um die Bodenhöhe zu ermitteln, sowie kreuzförmige horizontale Strahlen in zwei Höhen im Abstand von `radioAgente`, um sie als blockiert oder als Tür zu markieren, wobei dynamische Agenten ignoriert werden. Gibt `false` zurück, wenn die Grenzen nicht endlich sind oder kein gültiges Rechteck bilden. |
| `void configurarManual(float minX,float minZ,float tamCelda,int ancho,int alto,const std::vector<std::uint8_t> & estados,float altura=0.0f)` | Erstellt das Raster mit den angegebenen Zellzuständen, alle auf derselben Höhe, und berechnet die Kantenkosten. Lässt das Raster leer, wenn die Abmessungen oder die Zellgröße ungültig sind oder Zustände fehlen. |
| `int buscarCamino(float ax,float ay,float az,float bx,float by,float bz,std::vector<std::array<float,3>> & outPuntos,int maxPuntos=64) const` | Berechnet einen Pfad zwischen zwei Weltpunkten mit A* in acht Richtungen, ohne Ecken abzuschneiden oder Höhenunterschiede von mehr als 1,15 m pro Zelle zu überwinden; erreicht er das Ziel nicht, verwendet er die ihm nächstgelegene Zelle. Glättet die Route über Sichtlinien und schreibt bis zu `maxPuntos` Punkte in `outPuntos`, ohne den Startpunkt; gibt die geschriebene Anzahl zurück, 0, wenn kein Pfad existiert. Verwendet die Arbeitsvektoren der Instanz zwischen Abfragen wieder. |
| `int ancho() const` | Gibt die Anzahl der Zellen in X zurück. |
| `int alto() const` | Gibt die Anzahl der Zellen in Z zurück. |
| `float tamCelda() const` | Gibt die Größe der Zelle in Welteinheiten zurück. |
| `std::uint8_t estadoCelda(int gx,int gz) const` | Gibt den Zustand der Zelle `(gx, gz)` zurück oder `Bloqueada`, wenn sie außerhalb des Rasters liegt. |
| `bool enRango(int gx,int gz) const` | Gibt `true` zurück, wenn die Zellkoordinaten innerhalb des Rasters liegen. |
| `int idx(int gx,int gz) const` | Gibt den linearen Index der Zelle in den internen Vektoren zurück, `gz * ancho + gx`. |
| `bool esTransitable(int gx,int gz) const` | Gibt `true` zurück, wenn die Zelle innerhalb des Rasters liegt und nicht blockiert ist. |
| `void mundoAGrid(float wx,float wz,int & gx,int & gz) const` | Rechnet eine Weltposition in Zellkoordinaten um, begrenzt auf die Ränder des Rasters. |
| `void gridAMundo(int gx,int gz,float & wx,float & wy,float & wz) const` | Gibt den Mittelpunkt der Zelle in Weltkoordinaten zurück, mit der für diese Zelle registrierten Bodenhöhe (0 außerhalb des Bereichs). |
| `bool celdaLibreMasCercana(int & gx,int & gz,int radioMax=6) const` | Ist die Zelle nicht begehbar, wird in wachsenden Ringen bis `radioMax` nach der nächstgelegenen begehbaren Zelle gesucht und `gx` und `gz` werden aktualisiert. Gibt `false` zurück, wenn keine gefunden wird. |
| `bool lineaLibreEnGrid(int x0,int z0,int x1,int z1) const` | Durchläuft mit dem Bresenham-Algorithmus die Linie zwischen zwei Zellen und gibt `true` zurück, wenn alle begehbar sind, wobei diagonale Schritte abgelehnt werden, die blockierte Zellen streifen. |
| `void calcularCostesBorde()` | Berechnet die Zusatzkosten jeder begehbaren Zelle: 1,55 für Türen und einen zusätzlichen Faktor von 1,25, wenn einer ihrer acht Nachbarn nicht begehbar ist. |

### `enum NavGrid2D::EstadoCelda`

Zustand einer Gitterzelle: `Bloqueada`, `Libre` oder `Puerta` (begehbar mit Zusatzkosten).

### `struct NavGrid2D::NodoAbierto`

Knoten der offenen A*-Liste in `buscarCamino`: geschätzte Gesamtkosten `f` und Zellindex. Die Liste ist ein Vektor der Instanz, der mit `std::greater` als Heap geführt wird.

| Funktion | Beschreibung |
|---|---|
| `bool operator >(const NodoAbierto & o) const` | Vergleicht zwei Knoten anhand ihrer Kosten `f`; wird verwendet, damit der Heap zuerst den mit den geringsten Kosten liefert. |

## [`Navegacion/NavGrid2D.cpp`](../../FunshiEngineGL/src/Navegacion/NavGrid2D.cpp)

### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `bool esObjetoDinamicoIgnorable(const Collider * col)` | Gibt `true` zurück, wenn der Collider zu einem Objekt gehört, dessen Tag einem dynamischen Agenten entspricht (`Enemigo`, `EnemigoMuerto`, `Jugador`, `Player`, `Fauna` oder `ZonaComunicacion`), den das Backen als Hindernis ignoriert. |
| `bool esObjetoPuerta(const Collider * col)` | Gibt `true` zurück, wenn der Collider zu einem Objekt mit dem Tag `Puerta` gehört. |
