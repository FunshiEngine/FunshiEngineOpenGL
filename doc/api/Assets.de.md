# API-Referenz — Assets

[Español](Assets.md) · [English](Assets.en.md) · [Português](Assets.pt.md) · [Русский](Assets.ru.md) · **Deutsch** · [日本語](Assets.ja.md)

Lädt, cacht und beschreibt die Projektressourcen auf der CPU, ohne von OpenGL abzuhängen: Meshes (`Mesh`, `AssetManager`, `AssimpMeshLoader`), Bilder (`Image`, `TextureManager`, `StbImageLoader`), Tilesets, geometrische Primitive und die bearbeitbare Sprite-Leinwand. Enthält Pfad-Hilfsfunktionen (`AssetPath`), die Klassifizierung von Dateien nach Typ (`TiposArchivo`) und die Ausnahmen, die geworfen werden, wenn eine Ressource fehlt oder nicht geladen werden kann.

Jede Datei von `FunshiEngineGL/src/` wird mit ihren Klassen, Structs, Unions und Enums aufgeführt; unter jedem Typ listet eine Tabelle alle seine Memberfunktionen. Funktionen, die zu keinem Typ gehören (frei, auf Namespace-Ebene oder dateiintern), stehen am Ende jeder Datei.

## [`Assets/AssetException.h`](../../FunshiEngineGL/src/Assets/AssetException.h)

### `class AssetNotFoundException`

Von `RuntimeException` abgeleitete Ausnahme, die ausgelöst wird, wenn ein Asset angefordert wird, das nicht existiert oder nicht gefunden werden kann (zum Beispiel `AssetManager::getMesh` ohne registrierten Loader).

| Funktion | Beschreibung |
|---|---|
| `explicit AssetNotFoundException(const std::string & assetPath)` | Konstruiert die Ausnahme mit der Meldung "Asset no encontrado: " gefolgt von `assetPath` und dem Typnamen `AssetNotFoundException`. |

### `class AssetLoadException`

Von `RuntimeException` abgeleitete Ausnahme, die angibt, dass ein Asset gefunden wurde, sein Laden aber fehlgeschlagen ist (beschädigte Datei, nicht unterstütztes Format oder leere Geometrie).

| Funktion | Beschreibung |
|---|---|
| `explicit AssetLoadException(const std::string & assetPath,const std::string & detail="")` | Konstruiert die Ausnahme mit der Meldung "No se pudo cargar el asset '<ruta>'", an die ": " und `detail` angehängt werden, wenn dieses nicht leer ist. |

## [`Assets/AssetPath.h`](../../FunshiEngineGL/src/Assets/AssetPath.h)

### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `inline std::string normalize(std::string path)` | Normalisiert einen Pfad: wandelt `\` in `/` um, fasst wiederholte Schrägstriche zusammen und entfernt den abschließenden Schrägstrich, wobei das UNC-Präfix `//` und die Laufwerkswurzel `C:/` erhalten bleiben. Pfade mit dem Präfix `\\?\` oder `\\.\` werden unverändert zurückgegeben. |
| `inline std::string lowercase(std::string s)` | Gibt eine Kopie der Zeichenkette zurück, deren Zeichen alle mit `std::tolower` in Kleinbuchstaben umgewandelt wurden. |
| `inline std::string extension(const std::string & path)` | Gibt die Erweiterung des normalisierten Pfads ohne Punkt und in Kleinbuchstaben zurück (zum Beispiel `obj`) oder eine leere Zeichenkette, wenn der letzte Bestandteil keinen Punkt hat. |
| `inline bool hasExtension(const std::string & path,const std::string & ext)` | Gibt `true` zurück, wenn die Erweiterung von `path` ohne Berücksichtigung der Groß-/Kleinschreibung mit `ext` übereinstimmt. |
| `inline std::string join(const std::string & base,const std::string & rel)` | Verbindet einen Basispfad mit einem relativen Pfad durch Einfügen von `/` und normalisiert das Ergebnis; ist einer der beiden leer, wird der andere normalisiert zurückgegeben. |
| `inline bool isAbsolute(const std::string & path)` | Gibt `true` zurück, wenn der normalisierte Pfad gemäß `std::filesystem::path::is_absolute` absolut ist. |
| `inline std::string basename(const std::string & path)` | Gibt den Namen der letzten Pfadkomponente ohne ihre Dateiendung zurück (zum Beispiel ergibt `models/cubo.obj` `cubo`). |

## [`Assets/Imagenes/Image.h`](../../FunshiEngineGL/src/Assets/Imagenes/Image.h)

### `struct Image`

Auf der CPU dekodiertes Bild, unabhängig von OpenGL, mit Breite, Höhe, Kanälen (immer 4, RGBA8) und dem Pixelvektor. Erzeugt wird es von den `ITextureLoader`, `TextureManager` teilt es zwischen Materialien, und der Renderer lädt es als `TextureGL` auf die GPU hoch; jede Instanz hat eine eindeutige `idInstancia`.

| Funktion | Beschreibung |
|---|---|
| `static std::uint64_t generarIdInstancia()` | Gibt eine eindeutige, aufsteigende Kennung für eine neue Instanz von `Image` zurück, entnommen aus einem statischen atomaren Zähler, der bei 1 beginnt. |
| `bool isEmpty() const` | Gibt `true` zurück, wenn das Bild keine Pixel hat. |

## [`Assets/Imagenes/LienzoSprite.h`](../../FunshiEngineGL/src/Assets/Imagenes/LienzoSprite.h)

### `struct ColorPixel`

RGBA-Farbe mit 8 Bit pro Kanal, die von `LienzoSprite` verwendet wird; standardmäßig deckendes Weiß (255, 255, 255, 255).

| Funktion | Beschreibung |
|---|---|
| `bool operator ==(const ColorPixel & o) const` | Gibt `true` zurück, wenn die vier Kanäle (r, g, b, a) denen von `o` entsprechen. |
| `bool operator !=(const ColorPixel & o) const` | Gibt `true` zurück, wenn sich ein Kanal von `o` unterscheidet; ist die Negation von `operator==`. |

### `class LienzoSprite`

RGBA-Pixelleinwand auf der CPU für den Sprite-Editor mit bis zu 2048 px pro Seite. Bietet Werkzeuge für Pinsel, Linie, Rechteck, Ellipse, Fülleimer, Spiegeln, Drehen und Größenänderung, einen Rückgängig/Wiederholen-Verlauf von bis zu 50 Schritten, das Laden von Bildern mit stb_image und das Speichern als PNG mit miniz; führt einen Versionszähler und eine Änderungsmarkierung.

| Funktion | Beschreibung |
|---|---|
| `LienzoSprite() = default` | Standardkonstruktor: hinterlässt eine leere Leinwand (0x0, ohne Pixel und ohne Verlauf), die `valido()` als ungültig meldet. |
| `bool crearNuevo(int ancho,int alto,ColorPixel relleno={0, 0, 0, 0})` | Erstellt eine Leinwand von `ancho` x `alto`, gefüllt mit `relleno` (standardmäßig transparent), leert den Verlauf, erhöht die Version und markiert sie als geändert. Gibt ohne Änderungen `false` zurück, wenn eine Dimension kleiner als 1 oder größer als 2048 ist. |
| `bool cargarDesdeArchivo(const std::string & rutaAbsoluta,std::string & error)` | Dekodiert das Bild unter `rutaAbsoluta` mit stb_image zu RGBA, ersetzt den Inhalt der Leinwand, leert den Verlauf und markiert sie als nicht geändert. Gibt `false` zurück und beschreibt den Grund in `error`, wenn es nicht dekodiert werden kann oder 2048 px pro Seite überschreitet. |
| `bool guardarPng(const std::string & rutaAbsoluta,std::string & error) const` | Kodiert die Leinwand mit miniz im Speicher als PNG, erstellt fehlende Zielordner und schreibt die Datei nach `rutaAbsoluta`. Gibt `false` mit dem Grund in `error` zurück, wenn die Leinwand leer ist oder das Kodieren, das Erstellen der Ordner oder das Schreiben fehlschlägt. |
| `int ancho() const` | Gibt die Breite der Leinwand in Pixeln zurück. |
| `int alto() const` | Gibt die Höhe der Leinwand in Pixeln zurück. |
| `bool valido() const` | Gibt `true` zurück, wenn die Leinwand eine positive Breite und Höhe und einen nicht leeren Pixelpuffer hat. |
| `const std::vector<std::uint8_t> & pixeles() const` | Gibt eine konstante Referenz auf den RGBA-Pixelpuffer zurück, Zeile für Zeile ab der obersten. |
| `std::uint64_t version() const` | Gibt den Versionszähler zurück, der bei jeder Änderung des Inhalts erhöht wird; dient dazu, zu erkennen, wann die Textur erneut hochgeladen werden muss. |
| `bool modificado() const` | Gibt `true` zurück, wenn die Leinwand Änderungen nach dem letzten Speichern oder Laden hat. |
| `void marcarGuardado()` | Löscht die Änderungsmarkierung und zeigt damit an, dass der aktuelle Inhalt bereits gespeichert ist. |
| `ColorPixel obtenerPixel(int x,int y) const` | Gibt die Farbe des Pixels (`x`, `y`) zurück oder transparent (0, 0, 0, 0), wenn die Leinwand ungültig ist oder die Koordinate außerhalb des Bereichs liegt. |
| `void pintarPixel(int x,int y,ColorPixel color)` | Malt ein einzelnes Pixel mit `color`, wenn es innerhalb der Leinwand liegt und seine aktuelle Farbe abweicht; in diesem Fall werden die Version erhöht und die Leinwand als geändert markiert. |
| `void pintarPincel(int cx,int cy,int radioPx,ColorPixel color,bool simetriaH=false,bool simetriaV=false)` | Malt einen quadratischen Block der Seitenlänge `radioPx` (begrenzt auf 1 bis 32) zentriert bei (`cx`, `cy`) und spiegelt ihn je nach `simetriaH` und `simetriaV` horizontal, vertikal oder beides. Erhöht die Version und markiert die Leinwand als geändert. |
| `void dibujarLinea(int x0,int y0,int x1,int y1,int radioPx,ColorPixel color,bool simetriaH=false,bool simetriaV=false)` | Durchläuft die Linie zwischen (`x0`, `y0`) und (`x1`, `y1`) mit dem Bresenham-Algorithmus und wendet an jedem Punkt `pintarPincel` mit der angegebenen Größe und den angegebenen Symmetrien an. |
| `void dibujarRectangulo(int x0,int y0,int x1,int y1,bool relleno,int grosor,ColorPixel color)` | Zeichnet das durch die beiden Ecken begrenzte Rechteck, auf die Leinwand beschnitten, gefüllt oder nur mit einem Rand von `grosor` Pixeln (mindestens 1). Erhöht die Version und markiert die Leinwand als geändert. |
| `void dibujarElipse(int x0,int y0,int x1,int y1,bool relleno,ColorPixel color)` | Zeichnet die in das Rechteck der beiden Ecken eingeschriebene Ellipse, gefüllt oder als etwa ein Pixel breiter Umriss, indem für jedes Pixel die normalisierte Ellipsengleichung ausgewertet wird. Erhöht die Version und markiert die Leinwand als geändert. |
| `int rellenarCubeta(int x,int y,ColorPixel nuevoColor)` | Füllt per Flutfüllung (BFS mit 4er-Nachbarschaft) die zusammenhängende Region in der Farbe des Pixels (`x`, `y`) mit `nuevoColor`. Gibt die Anzahl der gefärbten Pixel zurück oder 0, wenn die Koordinate ungültig ist oder die Farbe bereits übereinstimmt. |
| `void voltearHorizontal()` | Speichert einen Snapshot im Verlauf und spiegelt die Leinwand von links nach rechts; erhöht die Version und markiert sie als geändert. |
| `void voltearVertical()` | Speichert einen Snapshot im Verlauf und spiegelt die Leinwand von oben nach unten; erhöht die Version und markiert sie als geändert. |
| `void rotar90Horario()` | Speichert einen Snapshot und dreht die Leinwand um 90° im Uhrzeigersinn, wobei Breite und Höhe vertauscht werden; erhöht die Version und markiert sie als geändert. |
| `void limpiarRectangulo(int x0,int y0,int x1,int y1)` | Speichert einen Snapshot und färbt das von den beiden Ecken begrenzte gefüllte Rechteck transparent (0, 0, 0, 0). |
| `bool redimensionar(int nuevoAncho,int nuevoAlto,bool reescalarVecino=false)` | Ändert die Größe der Leinwand, wobei zuvor ein Snapshot gespeichert wird: schneidet ab oder erweitert mit Transparenz von der oberen linken Ecke aus oder skaliert per Nearest Neighbor neu, wenn `reescalarVecino` `true` ist. Gibt `false` zurück, wenn die Leinwand ungültig ist oder die Größe außerhalb von 1..2048 liegt, und `true` ohne Änderungen, wenn die Größe gleich ist. |
| `void guardarSnapshot()` | Legt den aktuellen Zustand (Abmessungen und Pixel) auf den Rückgängig-Stapel, verwirft den ältesten, wenn 50 Einträge überschritten werden, und leert den Wiederherstellen-Stapel. Bewirkt nichts, wenn die Leinwand ungültig ist. |
| `bool puedeDeshacer() const` | Gibt `true` zurück, wenn mindestens ein Snapshot auf dem Rückgängig-Stapel liegt. |
| `bool puedeRehacer() const` | Gibt `true` zurück, wenn mindestens ein Snapshot auf dem Wiederherstellen-Stapel liegt. |
| `bool deshacer()` | Verschiebt den aktuellen Zustand auf den Wiederholen-Stapel und stellt den letzten Rückgängig-Snapshot wieder her; erhöht die Version und markiert die Leinwand als geändert. Gibt `false` zurück, wenn nichts rückgängig zu machen ist. |
| `bool rehacer()` | Verschiebt den aktuellen Zustand auf den Rückgängig-Stapel und stellt den letzten Wiederherstellen-Snapshot wieder her; erhöht die Version und markiert die Leinwand als geändert. Gibt `false` zurück, wenn nichts wiederherzustellen ist. |
| `void escribirCrudo(int x,int y,ColorPixel c)` | Schreibt die Farbe in das Pixel (`x`, `y`), ohne die Version oder die Änderungsmarkierung zu verändern; ignoriert Koordinaten außerhalb der Leinwand. |

### `struct LienzoSprite::Snapshot`

Gespeicherter Zustand der Leinwand für den Rückgängig/Wiederholen-Verlauf: Breite, Höhe und vollständige Kopie der RGBA-Pixel.

## [`Assets/Imagenes/StbImageLoader.h`](../../FunshiEngineGL/src/Assets/Imagenes/StbImageLoader.h)

### `class StbImageLoader`

Auf stb_image basierende Implementierung von `ITextureLoader`: dekodiert Bilder zu RGBA mit 4 Kanälen und spiegelt sie vertikal, sodass die erste Zeile unten liegt, wie es OpenGL erwartet.

| Funktion | Beschreibung |
|---|---|
| `static void voltearVertical(Image & imagen)` | Kehrt die Reihenfolge der Zeilen des Bildes auf einer Kopie seiner Pixel um, ohne die globale Option von stb_image zu verwenden. Tut nichts, wenn die Abmessungen nicht positiv sind oder der Puffer kleiner als Breite x Höhe x 4 ist. |
| `std::shared_ptr<Image> load(const std::string & path) override` | Dekodiert die Datei aus `path` mit `stbi_load` zu RGBA, kopiert sie vertikal gespiegelt in ein neues `Image` und gibt es zurück. Wirft `TextureLoadException` mit dem Grund von stb_image, wenn die Datei nicht existiert oder nicht dekodiert werden kann. |
| `static bool dimensiones(const std::string & path,int & ancho,int & alto)` | Liest mit `stbi_info` nur den Header der Datei und schreibt ihre Breite und Höhe in Pixeln. Gibt `false` zurück, ohne die Ausgaben zu ändern, wenn die Datei nicht existiert oder ihr Format nicht ermittelt werden kann; löst keine Ausnahmen aus. |

## [`Assets/Imagenes/TextureException.h`](../../FunshiEngineGL/src/Assets/Imagenes/TextureException.h)

### `class TextureNotFoundException`

Von `RuntimeException` abgeleitete Ausnahme, die `TextureManager` auslöst, wenn eine Textur angefordert wird, die nicht im Cache liegt und für die kein Loader zum Laden vorhanden ist.

| Funktion | Beschreibung |
|---|---|
| `explicit TextureNotFoundException(const std::string & texturePath)` | Konstruiert die Ausnahme mit der Meldung "Textura no encontrada: " gefolgt von `texturePath` und dem Typnamen `TextureNotFoundException`. |

### `class TextureLoadException`

Von `RuntimeException` abgeleitete Ausnahme, die angibt, dass ein Bild gefunden wurde, aber nicht dekodiert werden konnte oder leer war.

| Funktion | Beschreibung |
|---|---|
| `TextureLoadException(const std::string & texturePath,const std::string & detail="")` | Konstruiert die Ausnahme mit der Meldung "No se pudo cargar la textura '<ruta>'", an die ": " und `detail` angehängt werden, wenn dieses nicht leer ist. |

## [`Assets/Imagenes/TextureManager.h`](../../FunshiEngineGL/src/Assets/Imagenes/TextureManager.h)

### `class ITextureLoader`

Schnittstelle zum Laden von Bildern von der Festplatte, die `TextureManager` per Injektion erhält. `StbImageLoader` implementiert sie mit stb_image; Tests ohne Grafikkontext können eigene Implementierungen verwenden.

| Funktion | Beschreibung |
|---|---|
| `virtual ~ITextureLoader() = default` | Virtueller Standarddestruktor. |
| `virtual std::shared_ptr<Image> load(const std::string & path) = 0` | Rein virtuelle Funktion: muss das in RGBA dekodierte Bild der Datei aus `path` zurückgeben oder bei einem Fehler `TextureLoadException` werfen. |

### `class TextureManager`

Zentrales Register für CPU-Bilder, indiziert nach normalisiertem Pfad: Wird derselbe Pfad angefordert, wird dasselbe gemeinsam genutzte `Image` zurückgegeben, sodass jede Datei nur einmal dekodiert wird. Verwendet einen injizierten `ITextureLoader`, führt einen Versionszähler, der sich bei jedem Hinzufügen, Entfernen oder Invalidieren ändert, und legt kein OpenGL offen; nicht kopierbar, aber verschiebbar.

| Funktion | Beschreibung |
|---|---|
| `explicit TextureManager(std::unique_ptr<ITextureLoader> loader=nullptr)` | Konstruiert das leere Register und übernimmt den Besitz von `loader`, das `nullptr` sein kann. |
| `~TextureManager() = default` | Standarddestruktor: gibt die Referenzen auf die gecachten Bilder und den Loader frei. |
| `TextureManager(const TextureManager &) = delete` | Gelöschter Kopierkonstruktor: `TextureManager` kann nicht kopiert werden. |
| `TextureManager & operator =(const TextureManager &) = delete` | Gelöschter Kopierzuweisungsoperator: `TextureManager` kann nicht kopiert werden. |
| `TextureManager(TextureManager &&) = default` | Standard-Move-Konstruktor (`noexcept`): überträgt den Cache, den Loader und die Version. |
| `TextureManager & operator =(TextureManager &&) = default` | Standard-Verschiebezuweisungsoperator (`noexcept`). |
| `std::shared_ptr<const Image> getTexture(const std::string & path)` | Gibt das zwischengespeicherte Bild für den normalisierten Pfad zurück oder lädt es, falls nicht vorhanden, mit dem Loader und legt es im Cache ab. Wirft `TextureNotFoundException`, wenn kein Loader vorhanden ist, und `TextureLoadException`, wenn der Loader fehlschlägt oder ein leeres Bild zurückgibt. |
| `void putTexture(const std::string & path,std::shared_ptr<Image> image)` | Fügt das mit dem normalisierten Pfad verknüpfte Bild ein oder ersetzt es und erhöht die Version. Wirft `TextureLoadException`, wenn das Bild null oder leer ist. |
| `bool containsTexture(const std::string & path) const` | Gibt `true` zurück, wenn für den normalisierten Pfad ein zwischengespeichertes Bild vorhanden ist. |
| `size_t textureCount() const` | Gibt die Anzahl der Bilder im Cache zurück. |
| `void removeTexture(const std::string & path)` | Entfernt das Bild des normalisierten Pfads aus dem Cache, falls vorhanden, und erhöht die Version. |
| `void invalidarTextura(const std::string & path)` | Entfernt das Bild aus dem Cache und erhöht die Version, damit die nächste Anforderung es erneut von der Festplatte liest und die Renderer ihre GPU-Textur neu laden; wird nach dem Bearbeiten und Speichern eines Bildes verwendet. |
| `std::uint64_t version() const` | Gibt den monotonen Änderungszähler des Caches zurück (Einfügungen, Löschungen und Invalidierungen). |
| `void clearUnusedTextures()` | Entfernt die Bilder aus dem Cache, die nur von der Registry selbst referenziert werden (`use_count() == 1`), und erhöht die Version, wenn eines gelöscht wurde. |
| `void conservarSolo(const std::unordered_set<std::string> & rutasActivas)` | Entfernt Bilder ohne externe Nutzer, deren normalisierter Pfad nicht in `rutasActivas` steht, und behält die weiterhin verwendeten oder in der Menge enthaltenen; erhöht die Version, wenn eines gelöscht wurde. |
| `void setLoader(std::unique_ptr<ITextureLoader> loader)` | Ersetzt den Loader, der zum Laden von Bildern verwendet wird, die nicht im Cache sind. |
| `const ITextureLoader * loader() const` | Gibt einen nicht besitzenden Zeiger auf den aktuellen Loader zurück oder `nullptr`, wenn keiner vorhanden ist. |

## [`Assets/Mallas/AssetManager.h`](../../FunshiEngineGL/src/Assets/Mallas/AssetManager.h)

### `class IMeshLoader`

Schnittstelle zum Laden von Meshes von der Festplatte, die `AssetManager` per Injektion erhält. `AssimpMeshLoader` implementiert sie mit Assimp; Tests ohne Grafikkontext können eigene Implementierungen verwenden.

| Funktion | Beschreibung |
|---|---|
| `virtual ~IMeshLoader() = default` | Virtueller Standarddestruktor. |
| `virtual std::shared_ptr<Mesh> load(const std::string & path) = 0` | Rein virtuelle Funktion: muss das aus `path` geladene Mesh zurückgeben oder bei einem Fehler `AssetLoadException` werfen. |

### `class AssetManager`

Zentrales Register für CPU-Meshes, indiziert nach normalisiertem Pfad: Wird derselbe Pfad angefordert, wird dasselbe gemeinsam genutzte `Mesh` zurückgegeben, sodass die Datei nur einmal geparst wird. Verwendet einen injizierten `IMeshLoader`, merkt sich die Pfade, deren Laden fehlgeschlagen ist, um die E/A nicht zu wiederholen, und erlaubt das Neuladen eines Meshes, ohne diejenigen zu invalidieren, die das vorherige behalten; nicht kopierbar, aber verschiebbar.

| Funktion | Beschreibung |
|---|---|
| `explicit AssetManager(std::unique_ptr<IMeshLoader> loader=nullptr)` | Konstruiert das leere Register und übernimmt den Besitz von `loader`, das `nullptr` sein kann. |
| `~AssetManager() = default` | Standarddestruktor: gibt die Referenzen auf die Meshes, das Fehlerregister und den Loader frei. |
| `AssetManager(const AssetManager &) = delete` | Gelöschter Kopierkonstruktor: `AssetManager` kann nicht kopiert werden. |
| `AssetManager & operator =(const AssetManager &) = delete` | Gelöschter Kopierzuweisungsoperator: `AssetManager` kann nicht kopiert werden. |
| `AssetManager(AssetManager &&) = default` | Standard-Move-Konstruktor (`noexcept`): überträgt den Cache, die registrierten Fehlschläge und den Loader. |
| `AssetManager & operator =(AssetManager &&) = default` | Standard-Verschiebezuweisungsoperator (`noexcept`). |
| `std::shared_ptr<const Mesh> getMesh(const std::string & path)` | Gibt das zwischengespeicherte Mesh für den normalisierten Pfad zurück oder lädt es mit dem Loader und speichert es. Ist der Pfad bereits fehlgeschlagen, wird `AssetLoadException` erneut ausgelöst, ohne die Festplatte zu berühren; ohne Loader wird `AssetNotFoundException` ausgelöst, und schlägt das Laden fehl oder ist das Mesh leer, wird der Grund registriert und die Ausnahme erneut ausgelöst. |
| `void putMesh(const std::string & path,std::shared_ptr<Mesh> mesh)` | Fügt das Mesh des normalisierten Pfads ein oder ersetzt es und löscht den für diesen Pfad registrierten Fehler. Wirft `AssetLoadException`, wenn das Mesh null oder leer ist. |
| `bool containsMesh(const std::string & path) const` | Gibt `true` zurück, wenn für den normalisierten Pfad ein zwischengespeichertes Mesh vorhanden ist. |
| `size_t meshCount() const` | Gibt die Anzahl der Meshes im Cache zurück. |
| `void removeMesh(const std::string & path)` | Entfernt das Mesh des normalisierten Pfads aus dem Cache und vergisst seinen registrierten Fehler, falls vorhanden. |
| `void clearUnusedMeshes()` | Entfernt die Meshes aus dem Cache, die nur von der Registry selbst referenziert werden (`use_count() == 1`). |
| `void clearFailedMeshes()` | Vergisst alle registrierten Ladefehler, sodass diese Pfade beim nächsten `getMesh` erneut versucht werden. |
| `bool hasFailedMesh(const std::string & path) const` | Gibt `true` zurück, wenn für den normalisierten Pfad ein Ladefehler registriert ist. |
| `size_t failedMeshCount() const` | Gibt die Anzahl der Pfade mit registriertem Ladefehler zurück. |
| `void reloadMesh(const std::string & path)` | Vergisst den Fehler des Pfads und lädt das Mesh erneut mit dem Loader, wobei der Cache-Eintrag durch ein neues `Mesh` ersetzt wird; wer das vorherige behält, arbeitet weiter mit gültigen Daten. War der Pfad nicht im Cache, erfolgt das erste Laden mit `getMesh`; wirft `AssetLoadException`, wenn kein Loader vorhanden ist. |
| `void setLoader(std::unique_ptr<IMeshLoader> loader)` | Ersetzt den Loader und vergisst alle registrierten Fehler, damit die Pfade erneut versucht werden können. |
| `const IMeshLoader * loader() const` | Gibt einen nicht besitzenden Zeiger auf den aktuellen Loader zurück oder `nullptr`, wenn keiner vorhanden ist. |

## [`Assets/Mallas/AssimpMeshLoader.h`](../../FunshiEngineGL/src/Assets/Mallas/AssimpMeshLoader.h)

### `class AssimpMeshLoader`

Implementierung von `IMeshLoader` mit Assimp: liest Vertices, Normalen, Tangenten, UVs, Indizes, Sub-Meshes pro Material und, falls Knochen vorhanden sind, das Skelett mit seinen Animationen. Ohne `FUNSHI_USE_ASSIMP` löst das Laden immer `AssetLoadException` aus.

| Funktion | Beschreibung |
|---|---|
| `std::shared_ptr<Mesh> load(const std::string & path) override` | Importiert die Datei mit Assimp (trianguliert, glatte Normalen und Tangenten; die Vertices werden vortransformiert, wenn keine Knochen vorhanden sind) und erstellt ein `Mesh` mit Submeshes pro Material, normalisierten Knocheneinflüssen, Skelett und Clips. Berechnet Null-Normalen neu und protokolliert eine Diagnose, wenn mehr als die Hälfte der Flächen umgekehrt ist; wirft `AssetLoadException`, wenn das Lesen fehlschlägt oder keine Geometrie vorhanden ist. |
| `bool puedeLeerFormato(const std::string &)` | Variante, die kompiliert wird, wenn `FUNSHI_USE_ASSIMP` nicht definiert ist: gibt immer `false` zurück, da ohne Assimp keine importierbaren 3D-Formate vorhanden sind. |
| `static bool puedeLeerFormato(const std::string & path)` | Gibt `true` zurück, wenn Assimp für die Erweiterung der Datei einen registrierten Importer hat (fragt `aiIsExtensionSupported` ab); gibt `false` zurück, wenn der Pfad keine Erweiterung hat. |

## [`Assets/Mallas/AssimpMeshLoader.cpp`](../../FunshiEngineGL/src/Assets/Mallas/AssimpMeshLoader.cpp)

### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `std::string nombreMaterial(const aiScene * scene,unsigned int indice)` | Gibt den Namen des Materials mit Index `indice` in der Assimp-Szene zurück oder eine leere Zeichenkette, wenn die Szene null ist, der Index außerhalb des Bereichs liegt oder das Material keinen Namen hat. |
| `glm::mat4 aGlmMat4(const aiMatrix4x4 & m)` | Wandelt eine `aiMatrix4x4` (zeilenweise) durch Transponieren ihrer Elemente in eine `glm::mat4` (spaltenweise) um. |
| `void agregarInfluencia(std::array<int,kMaxInfluenciasVertice> & ids,std::array<float,kMaxInfluenciasVertice> & pesos,int boneId,float peso)` | Fügt einem Vertex den Einfluss eines Knochens hinzu: speichert ihn im ersten freien Platz mit Gewicht 0 oder ersetzt, falls keiner vorhanden ist, den mit dem geringsten Gewicht, wenn das neue Gewicht größer ist. Ignoriert Gewichte kleiner oder gleich 0. |
| `void construirJerarquiaNodos(const aiNode * nodo,int indicePadre,DatosEsqueleto & esqueleto)` | Durchläuft rekursiv den Knotenbaum von Assimp und fügt jeden Knoten mit seinem Namen, seiner lokalen Transformation, dem Index des Elternknotens und dem Knochenindex, falls sein Name in `mapaHuesos` steht, zu `esqueleto.nodos` hinzu. |
| `void cargarAnimaciones(const aiScene * scene,DatosEsqueleto & esqueleto)` | Wandelt jede Animation der Szene in einen `ClipEsqueletico` mit Name (oder `Animacion_<n>`, falls sie keinen hat), Dauer und Ticks pro Sekunde (standardmäßig 25) um und kopiert pro Kanal die Positions-, Rotations- und Skalierungsschlüssel. |

## [`Assets/Mallas/Mesh.h`](../../FunshiEngineGL/src/Assets/Mallas/Mesh.h)

### `struct SubMalla`

Bereich eines `Mesh` mit eigenem Material: der in der Datei deklarierte Materialname und der zusammenhängende Indexbereich (`indiceInicio`, `indiceCantidad`), der ihn zeichnet.

### `struct Mesh`

Geometrie eines Meshes auf der CPU, unabhängig von OpenGL: Vertices, Normalen, Tangenten, Bitangenten, zwei UV-Sätze, Indizes, Sub-Meshes pro Material und optionale Skinning-Daten (Knochen pro Vertex und `DatosEsqueleto`). Erzeugt wird sie von den Loadern oder prozeduralem Code, `AssetManager` teilt sie, und der Renderer lädt sie auf die GPU hoch; trägt eine eindeutige `idInstancia` und eine Geometrierevision für bearbeitbare Meshes.

| Funktion | Beschreibung |
|---|---|
| `static std::uint64_t generarIdInstancia()` | Gibt eine eindeutige, aufsteigende Kennung für eine neue Instanz von `Mesh` zurück, entnommen aus einem statischen atomaren Zähler, der bei 1 beginnt. |
| `bool isEmpty() const` | Gibt `true` zurück, wenn das Mesh keine Vertices hat. |
| `bool hasNormals() const` | Gibt `true` zurück, wenn es genau eine Normale pro Vertex gibt, ohne zu prüfen, ob sie ungleich null sind. |
| `bool hasValidNormals() const` | Gibt `true` zurück, wenn es eine Normale pro Vertex gibt und mindestens eine einen Betrag größer als 1e-6 hat. |
| `bool hasTangents() const` | Gibt `true` zurück, wenn es eine Tangente und eine Bitangente pro Vertex gibt. |
| `bool hasUvs() const` | Gibt `true` zurück, wenn es genau eine UV-Koordinate pro Vertex gibt. |
| `bool hasSkinning() const` | Gibt `true` zurück, wenn das Mesh ein Skelett mit Knochen sowie an den Vertices ausgerichtete Listen von Knochen-IDs und Knochengewichten hat. |
| `bool computeNormals(bool soloFaltantes=false)` | Berechnet Normalen pro Vertex, indem das Kreuzprodukt jedes Dreiecks (flächengewichtet) akkumuliert und normalisiert wird; Vertices ohne Flächen erhalten eine Nullnormale. Mit `soloFaltantes` werden nur die Nullnormalen gefüllt. Gibt `false` zurück, wenn keine triangulierten Indizes vorhanden sind. |
| `bool computeTangents()` | Berechnet Tangenten und Bitangenten pro Vertex aus den Positionen und UVs jedes Dreiecks, wobei Flächen mit degenerierter UV-Fläche übersprungen werden, und normalisiert sie. Gibt `false` zurück, wenn UVs, Normalen oder triangulierte Indizes fehlen. |
| `bool computeBounds(vec3 & outMin,vec3 & outMax) const` | Berechnet die achsenausgerichtete Box (AABB) im lokalen Raum und schreibt sie in `outMin` und `outMax`. Gibt `false` zurück, wenn das Mesh keine Vertices hat. |
| `float proporcionCarasInvertidas() const` | Gibt den Anteil (0..1) der Dreiecke zurück, deren Vorderseite gemäß der Reihenfolge gegen den Uhrzeigersinn entgegen der Summe ihrer Normalen zeigt; ignoriert entartete Dreiecke oder solche mit Null-Normalen und gibt 0 zurück, wenn keines messbar ist. |
| `const SubMalla * regionDeIndice(unsigned int indice) const` | Gibt das Submesh zurück, dessen Bereich `indice` enthält, oder `nullptr`, wenn keines ihn enthält (einschließlich des Falls eines Meshes ohne Submeshes). |

## [`Assets/Mallas/Primitivas2D.h`](../../FunshiEngineGL/src/Assets/Mallas/Primitivas2D.h)

### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `inline Mesh quad()` | Gibt ein `Mesh` namens `quad2D` zurück: ein 1x1-Quadrat, zentriert im Ursprung in der XY-Ebene (Z = 0), mit UVs von (0,0) bis (1,1) und zwei Dreiecken; es ist das Basis-Mesh des Sprite-Renderers. |

## [`Assets/Mallas/Primitivas3D.h`](../../FunshiEngineGL/src/Assets/Mallas/Primitivas3D.h)

### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `inline Mesh esferaUV(int filas=16,int columnas=24,float radio=1.0f)` | Erzeugt eine UV-Kugel mit Radius `radio`, `filas` Ringen und `columnas` Segmenten: Pol- und Ring-Vertices mit nach außen gerichteten Normalen, UVs in [0,1] und triangulierte Indizes. Gibt ein leeres Mesh zurück, wenn `filas` < 2, `columnas` < 3 oder `radio` <= 0. |

## [`Assets/Tiles/Tileset.h`](../../FunshiEngineGL/src/Assets/Tiles/Tileset.h)

### `enum TipoColisionTile`

Kollisionsform eines Tile-Typs: `Ninguna`, `CajaCompleta`, `Rectangulo` oder `Poligono`, mit normalisierten Koordinaten in [0,1] und Ursprung oben links.

### `struct PuntoColisionTile`

Vertex eines Tile-Kollisionspolygons in normalisierten Koordinaten [0,1] innerhalb des Tiles.

### `struct ColisionTile`

Kollisionsform eines Tiles: der Typ, die Grenzen des Rechtecks (`minX`, `minY`, `maxX`, `maxY`) und die Vertices des Polygons, mit auf das Tile normalisierten Koordinaten.

| Funktion | Beschreibung |
|---|---|
| `bool tieneColision() const` | Gibt `true` zurück, wenn die Form kollidiert: `false` für `Ninguna`, ein Rechteck mit Breite und Höhe größer als 1e-4, ein Polygon mit mindestens 3 Vertices und immer `true` für `CajaCompleta`. |

### `struct Tileset`

Metadaten eines Tilesets für die Komponente `Tilemap`: Pfad des Atlasbildes, Bild- und Tile-Maße, Rand, Abstand, Zeilen, Spalten, Anzahl der Tiles und Kollision pro Tile. Wird in einer Teilmenge des Tiled-JSON geladen und gespeichert und hängt nicht von OpenGL ab; die Tile-IDs sind 1-basiert (0 ist eine leere Zelle).

| Funktion | Beschreibung |
|---|---|
| `bool esValido() const` | Gibt `true` zurück, wenn Bild- und Tile-Maße sowie die Anzahl der Zeilen und Spalten positiv sind. |
| `bool esSolido(std::uint32_t id) const` | Gibt `true` zurück, wenn das Tile `id` (1-basiert) eine gültige Kollisionsform hat oder als solide markiert ist; die ID 0 ist nie solide. |
| `ColisionTile colisionDe(std::uint32_t id) const` | Gibt die Kollisionsform des Tiles `id` (1-basiert) zurück: die explizit definierte, eine vollständige Box, wenn es nur als solide markiert ist, oder andernfalls bzw. wenn `id` 0 ist, eine Kollision `Ninguna`. |
| `void fijarColision(std::uint32_t id,const ColisionTile & col)` | Weist die Kollisionsform des Tiles `id` (1-basiert) zu, passt die internen Vektoren bei Bedarf auf `tileCount` an und aktualisiert seine Solide-Markierung. Ignoriert die ID 0 und IDs außerhalb des Bereichs. |
| `void uvDeTile(std::uint32_t id,float out[4]) const` | Schreibt in `out` die UV-Region `[u0, v0, u1, v1]` des Tiles `id` (1-basiert) gemäß Rand und Abstand, mit invertiertem V für die beim Laden gespiegelte Textur und einem inneren Rand von einem halben Texel. Belässt (0, 0, 1, 1), wenn das Tileset ungültig ist oder die ID außerhalb des Bereichs liegt. |
| `std::string rutaImagenAbsoluta(const std::string & rutaTilesetAbs) const` | Gibt den absoluten Pfad des Bildes zurück, indem der Ordner von `rutaTilesetAbs` mit dem relativen Pfad `rutaImagen` kombiniert wird, oder eine leere Zeichenkette, wenn kein Bild vorhanden ist. |

### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `bool cargarTilesetDesdeJson(const std::string & rutaAbsoluta,Tileset & out,std::string & error)` | Liest das JSON aus `rutaAbsoluta`, prüft Bild und Abmessungen, berechnet Spalten, Zeilen und Anzahl der Tiles und lädt die Kollision jedes Tiles (Objekt `collision` oder Eigenschaft `solid`) in `out`. Gibt `false` mit dem Grund in `error` zurück, wenn sich die Datei nicht öffnen lässt, kein gültiges JSON ist (wird als Diagnose protokolliert) oder Felder fehlen. |
| `bool guardarTilesetAJson(const std::string & rutaAbsoluta,const Tileset & tileset,std::string & error)` | Schreibt das Tileset als eingerücktes JSON nach `rutaAbsoluta`, behält vorhandene Felder der Datei bei, aktualisiert die Maße und ersetzt `tiles` durch die Einträge mit Kollision (Eigenschaft `solid` und Objekt `collision`). Gibt `false` mit dem Grund in `error` zurück, wenn Pfad oder Tileset ungültig sind oder nicht geschrieben werden kann. |

## [`Assets/Tiles/Tileset.cpp`](../../FunshiEngineGL/src/Assets/Tiles/Tileset.cpp)

### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `int leerEntero(const nlohmann::json & objeto,const char * campo,int porDefecto)` | Gibt den Ganzzahlwert des Feldes `campo` des JSON-Objekts zurück oder `porDefecto`, wenn das Feld nicht existiert oder keine Ganzzahl ist. |
| `float acotarUnitario(float v)` | Begrenzt den Wert auf das Intervall [0, 1]. |
| `ColisionTile leerColisionJson(const nlohmann::json & colObj)` | Wandelt das JSON-Objekt `collision` eines Tiles in eine `ColisionTile` um: `full` ergibt eine vollständige Box, `rect` ein Rechteck mit auf [0,1] begrenzten Koordinaten und `polygon` ein Polygon mit bis zu 8 Punkten (gültig ab 3). Jeder andere Inhalt ergibt die Kollision `Ninguna`. |

## [`Assets/Tiles/TilesetDesdeImagen.h`](../../FunshiEngineGL/src/Assets/Tiles/TilesetDesdeImagen.h)

### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `std::string rutaTilesetDeImagen(const std::string & rutaImagen)` | Gibt den Pfad des einem Bild zugeordneten Tilesets zurück: denselben Pfad, wobei die Endung durch `.tileset.json` ersetzt ist. |
| `bool escribirTilesetDesdeImagen(const std::string & rutaImagen,int anchoImagen,int altoImagen,int anchoTile,int altoTile,std::string & rutaTileset,std::string & error)` | Schreibt neben das Bild ein Tileset-JSON mit einem regelmäßigen Raster aus Tiles der angegebenen Größe (ohne Rand und ohne Abstand) und gibt seinen Pfad in `rutaTileset` zurück. Gibt `false` mit dem Grund in `error` zurück, wenn das Tile ungültig oder größer als das Bild ist oder die Datei nicht geschrieben werden kann. |

## [`Assets/Tipos/TiposArchivo.h`](../../FunshiEngineGL/src/Assets/Tipos/TiposArchivo.h)

### `enum TipoArchivo`

Klassifizierung einer Projektdatei, um zu entscheiden, welches Objekt oder welche Komponente beim Ablegen in der Szene oder im Inspektor erzeugt wird: `Desconocido`, `Prefab`, `Modelo3D`, `Imagen`, `Audio`, `Tileset`, `PerfilParticulas`, `ClipAnimacion`, `GrafoAnimacion`, `InterfazHtml`, C++/Java/Rust/Kotlin-Skripte und `Proyecto`.

### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `std::string extension(const std::string & ruta)` | Gibt die Dateierweiterung in Kleinbuchstaben einschließlich des Punkts zurück (zum Beispiel `.png`) oder eine leere Zeichenkette, wenn keine vorhanden ist. |
| `TipoArchivo clasificar(const std::string & ruta)` | Klassifiziert die Datei anhand ihrer Erweiterung als `TipoArchivo`; bei `.json` werden bis zu 4 MiB der Datei gelesen und anhand des Inhalts mit `clasificarJson` entschieden, wobei `Desconocido` zurückgegeben wird, wenn sie sich nicht öffnen lässt oder diese Größe überschreitet. |
| `TipoArchivo clasificarJson(const std::string & texto)` | Klassifiziert einen JSON-Text anhand seiner Schlüssel: `Tileset`, wenn er `tilewidth`, `tileheight` und `image` enthält; `PerfilParticulas`, wenn er `vida` und `velocidad` enthält; `GrafoAnimacion` mit den Listen `estados` und `transiciones`; `ClipAnimacion` mit der Liste `keyframes`; andernfalls oder wenn er nicht geparst werden kann, `Desconocido`. |
| `const char * nombre(TipoArchivo tipo)` | Gibt den lesbaren Namen des Typs für Tooltips und Meldungen zurück (zum Beispiel "Modelo 3D" oder "Perfil de particulas") oder "Desconocido". |

## [`Assets/Tipos/TiposArchivo.cpp`](../../FunshiEngineGL/src/Assets/Tipos/TiposArchivo.cpp)

### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `bool esUna(const std::string & ext,std::initializer_list<const char * > lista)` | Gibt `true` zurück, wenn `ext` einer der Erweiterungen in `lista` entspricht. |
