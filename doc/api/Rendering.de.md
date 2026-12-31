# API-Referenz — Rendering

[Español](Rendering.md) · [English](Rendering.en.md) · [Português](Rendering.pt.md) · [Русский](Rendering.ru.md) · **Deutsch** · [日本語](Rendering.ja.md)

Jede Datei von `FunshiEngineGL/src/` wird mit ihren Klassen, Structs, Unions und Enums aufgeführt; unter jedem Typ listet eine Tabelle alle seine Memberfunktionen. Funktionen, die zu keinem Typ gehören (frei, auf Namespace-Ebene oder dateiintern), stehen am Ende jeder Datei.

## Rendering/Backend

Grafik-Abstraktionsschicht der Engine. `IRenderBackend` definiert den Vertrag über opake Handles für Meshes, Linien- und Partikel-Batches, 2D-Texturen, Arrays und Cubemaps, Shader-Programme und Uniforms, Render Targets, Shadow-Maps, Pixel-Readback und Pipeline-Zustand; `OpenGL3Backend` implementiert ihn auf OpenGL 3.3 Core oder OpenGL ES 3 mit per Zeiger geladenen Funktionen, `CapacidadesGrafico` beschreibt die optionalen Funktionen des tatsächlichen Kontexts, und `CacheEstadoGL` merkt sich den GL-Zustand, der sich bei jedem Zeichenaufruf ändert, um wiederholte Aufrufe zu vermeiden.

### [`Rendering/Backend/CacheEstadoGL.h`](../../FunshiEngineGL/src/Rendering/Backend/CacheEstadoGL.h)

#### `class Rendering::Backend::CacheEstadoGL`

Kopie des OpenGL-Zustands, den das Backend bei jedem Zeichenaufruf ändert: verwendetes Programm, Blending und seine Funktion, Tiefentest und -maske, Polygon-Offset, aktive Textureinheit und die an jedes (Einheit, Ziel) der ersten 32 Einheiten gebundene Textur. Ruft GL nicht auf: Jede Methode erhält den zu setzenden Wert, merkt ihn sich und gibt nur dann `true` zurück, wenn er vom gemerkten abweicht oder dieser unbekannt ist, also wenn der GL-Aufruf nötig ist. Sie ist nur gültig, wenn jede Änderung dieses Zustands über sie läuft; nach Code, der GL selbst anfasst, oder in einem neuen Kontext wird sie invalidiert.

| Funktion | Beschreibung |
|---|---|
| `CacheEstadoGL()` | Erzeugt die Kopie mit vollständig unbekanntem Zustand. |
| `void invalidar()` | Vergisst den gesamten gemerkten Zustand einschließlich aktiver Einheit und Texturen: Der nächste Aufruf jedes Zustands gibt `true` zurück. |
| `bool programa(std::uint32_t nombre)` | Merkt sich das verwendete Programm (`glUseProgram`); gibt `true` zurück, wenn es sich geändert hat. |
| `void programaBorrado(std::uint32_t nombre)` | Ist `nombre` das gemerkte Programm, wird es unbekannt (GL kann den Namen wiederverwenden). |
| `bool mezcla(bool activa)` | Merkt sich, ob `GL_BLEND` aktiv ist; gibt `true` zurück, wenn es sich geändert hat. |
| `bool funcionMezcla(int modo)` | Merkt sich die Blend-Funktion, identifiziert durch den Blend-Modus des Backends; gibt `true` zurück, wenn sie sich geändert hat. |
| `bool pruebaProfundidad(bool activa)` | Merkt sich, ob `GL_DEPTH_TEST` aktiv ist; gibt `true` zurück, wenn es sich geändert hat. |
| `bool mascaraProfundidad(bool escribe)` | Merkt sich den Wert von `glDepthMask`; gibt `true` zurück, wenn er sich geändert hat. |
| `bool desplazamiento(bool activo)` | Merkt sich, ob `GL_POLYGON_OFFSET_FILL` aktiv ist; gibt `true` zurück, wenn es sich geändert hat. |
| `bool valoresDesplazamiento(float factor,float unidades)` | Merkt sich Faktor und Einheiten von `glPolygonOffset`; gibt `true` zurück, wenn sich einer davon geändert hat. |
| `bool unidadActiva(int unidad)` | Merkt sich die aktive Textureinheit (`glActiveTexture`); gibt `true` zurück, wenn sie sich geändert hat. |
| `bool textura(ObjetivoTextura objetivo,std::uint32_t nombre)` | Merkt sich die an das Ziel der aktiven Einheit gebundene Textur (`glBindTexture`), auch bei Erzeugungen und Uploads, die dort binden; gibt `true` zurück, wenn sie sich geändert hat. Bei unbekannter aktiver Einheit oder einer Einheit außerhalb der gemerkten gibt sie `true` zurück, ohne sich etwas zu merken. |
| `void texturaBorrada(std::uint32_t nombre)` | Macht die Einheiten und Ziele unbekannt, an die die Textur `nombre` gebunden war. |
| `static bool cambiarBool(int & anotado,bool valor)` | Merkt sich einen booleschen Zustand und gibt `true` zurück, wenn er vom gemerkten abwich. |

#### `enum Rendering::Backend::CacheEstadoGL::ObjetivoTextura`

Bindungsziel einer Textur innerhalb einer Einheit: `Textura2D`, `Cubo` oder `Arreglo2D`; jedes wird getrennt gemerkt.

### [`Rendering/Backend/CapacidadesGrafico.h`](../../FunshiEngineGL/src/Rendering/Backend/CapacidadesGrafico.h)

#### `struct Rendering::CapacidadesGrafico`

Tatsächliche Fähigkeiten des Grafikkontexts: Haupt- und Nebenversion, ob es OpenGL ES ist und ob Compute-shader, indirektes Zeichnen, Mehrfachzeichnen von Bereichen und asynchrones Lesen mit Fences und PBO vorhanden sind. Ohne Kontext bleiben alle Felder auf `false`/0; wird verwendet, um optionale Render-Pfade zu wählen, und in den Statistiken.

### [`Rendering/Backend/GLFuncs.h`](../../FunshiEngineGL/src/Rendering/Backend/GLFuncs.h)

#### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `template<typename T> inline void cargarFuncion(const char * nombre,T & destino)` | Ist der Zeiger `destino` null, löst sie ihn anhand des Namens mit `eglGetProcAddress` unter OpenGL ES oder `glfwGetProcAddress` auf dem Desktop auf. |
| `inline bool init()` | Löst die Zeiger der vom Backend verwendeten OpenGL-Funktionen auf (direkte Zuweisung unter OpenGL ES, Laden nach Namen auf dem Desktop) und gibt nur dann `true` zurück, wenn alle obligatorischen aufgelöst wurden; das Ergebnis wird in `inicializado` gespeichert. |
| `inline bool available()` | Gibt an, ob das letzte Laden der OpenGL-Funktionen alle erforderlichen aufgelöst hat. |
| `inline bool instanciadoDisponible()` | Gibt an, ob die Funktionen für instanziertes Zeichnen verfügbar sind (Attribut-Divisor, instanziertes Zeichnen und Deaktivieren von Attributen). |
| `inline bool lecturaAsincronaDisponible()` | Gibt an, ob die Funktionen für asynchrones Lesen verfügbar sind (Fences und Buffer-Mapping). |

### [`Rendering/Backend/IRenderBackend.h`](../../FunshiEngineGL/src/Rendering/Backend/IRenderBackend.h)

#### `struct Rendering::Backend::MeshData`

CPU-Geometrie zum Hochladen auf die GPU: Zeiger und Anzahlen von Vertices, Normalen, UV, Tangenten, Bitangenten, Indizes und optional Knochen-IDs und -gewichten (4 Gleitkommawerte pro Vertex) für das Skinning.

#### `enum Rendering::Backend::TextureFilter`

Sampling-Filter für 2D-Texturen: `Linear` (geglättet, Standard) oder `Nearest` (scharfe Kanten für Pixel-Art).

#### `enum Rendering::Backend::TextureFormat`

Pixelformat eines 2D-Bildes: `RGBA8` (4 Bytes, Farbe), `R8` (1 Byte, Masken) oder `R16` (ein `uint16_t`, Höhen, die der shader in [0, 1] liest).

#### `struct Rendering::Backend::Image2D`

CPU-Bild zum Erstellen oder Aktualisieren von 2D-Texturen: Breite, Höhe, Zeiger auf die Pixel, Format, ob Mipmaps erzeugt werden, Filter und ob an den Rand geklemmt wird.

#### `enum Rendering::Backend::DepthFunc`

Von der Schnittstelle bereitgestellte Tiefenvergleichsfunktion: `Less` (die Basis der Pipeline) oder `LessEqual` (akzeptiert Fragmente auf der fernen Ebene, verwendet für den Hintergrund der Skybox).

#### `enum Rendering::Backend::BlendMode`

Mischmodus eines Batches: `Alpha` (normale Mischung mit dem Darunterliegenden) oder `Additive` (addiert die Farbe).

#### `class Rendering::Backend::IRenderBackend`

Vertrag des Grafik-Backends: erzeugt und zerstört GPU-Ressourcen über opake Handles (Meshes, Linien- und Partikel-Batches, 2D-Texturen, Arrays, Cubemaps, Programme, Render-Targets und Tiefenziele), zeichnet mit der programmierbaren Pipeline und steuert den Zustand des Framebuffers. Implementiert von `OpenGL3Backend`; die Verwender in der Engine nutzen die Grafik-API nicht direkt.

| Funktion | Beschreibung |
|---|---|
| `virtual ~IRenderBackend() = default` | Virtueller Standarddestruktor. |
| `virtual bool init() = 0` | Rein virtuelle Methode: lädt die Funktionen der Grafik-API und gibt `false` zurück, wenn die moderne Pipeline nicht verfügbar ist. |
| `virtual bool available() const = 0` | Rein virtuelle Methode: gibt an, ob das Backend initialisiert und verwendbar ist. |
| `virtual void shutdown()` | Gibt die internen Ressourcen des Backends frei, solange der Grafikkontext noch lebt; die Standardimplementierung tut nichts. |
| `virtual Handle createMesh(const MeshData & data) = 0` | Rein virtuelle Methode: lädt die Geometrie aus `data` auf die GPU hoch und gibt das Handle des Meshs zurück. |
| `virtual void destroyMesh(Handle mesh) = 0` | Rein virtuelle Methode: gibt das Mesh des angegebenen Handles frei. |
| `virtual void drawMesh(Handle mesh,unsigned int firstIndex,unsigned int indexCount) = 0` | Rein virtuelle Methode: zeichnet `indexCount` Indizes des Meshs ab `firstIndex`. |
| `virtual void drawMeshRangos(Handle mesh,const unsigned int * inicios,const unsigned int * cantidades,unsigned int rangos)` | Zeichnet mehrere Indexbereiche desselben Meshs; die Standardimplementierung ruft `drawMesh` einmal pro Bereich auf. |
| `virtual bool soportaInstanciado() const` | Gibt an, ob das Backend instanziiertes Zeichnen unterstützt; gibt standardmäßig `false` zurück. |
| `virtual CapacidadesGrafico capacidades() const` | Gibt die tatsächlichen Fähigkeiten des Grafikkontexts zurück; standardmäßig alle ausgeschaltet. |
| `virtual void drawMeshInstanced(Handle,const float *,unsigned int,unsigned int,unsigned int)` | Zeichnet `cantidad` Instanzen eines Bereichs des Meshs mit den angegebenen Modellmatrizen (16 Floats pro Instanz); die Standardimplementierung tut nichts. |
| `virtual Handle createLineBatch(const float * vertices,std::size_t vertexCount) = 0` | Rein virtuelle Methode: erstellt einen Linien-Batch mit den von `LineBuilder` expandierten Vertices (12 Floats pro Vertex) und gibt sein Handle zurück. |
| `virtual void destroyLineBatch(Handle batch) = 0` | Rein virtuelle Methode: gibt den Linien-Batch frei. |
| `virtual void updateLineBatch(Handle batch,const float * vertices,std::size_t vertexCount) = 0` | Rein virtuelle Methode: Lädt die Vertices des vorhandenen Linien-Batches erneut hoch. |
| `virtual void drawLineBatch(Handle batch,unsigned int vertexCount) = 0` | Rein virtuelle Methode: zeichnet `vertexCount` Vertices des Linien-Batches als Dreiecke. |
| `virtual Handle createParticulasBatch(const float * vertices,std::size_t vertexCount) = 0` | Rein virtuelle Methode: erstellt einen Partikel-Batch mit den Vertices von `ParticulasBuilder` (9 Floats pro Vertex: Position, UV und RGBA) und gibt sein Handle zurück. |
| `virtual void destroyParticulasBatch(Handle batch) = 0` | Rein virtuelle Methode: gibt den Partikel-Batch frei. |
| `virtual void updateParticulasBatch(Handle batch,const float * vertices,std::size_t vertexCount) = 0` | Rein virtuelle Methode: Lädt die Vertices des vorhandenen Partikel-Batches erneut hoch. |
| `virtual void drawParticulasBatch(Handle batch,unsigned int vertexCount) = 0` | Rein virtuelle Methode: zeichnet `vertexCount` Vertices des Partikel-Batches als Dreiecke. |
| `virtual Handle createTexture2D(const Image2D & image) = 0` | Rein virtuelle Methode: erstellt eine 2D-Textur aus dem Bild und gibt ihr Handle zurück. |
| `virtual void destroyTexture2D(Handle texture) = 0` | Rein virtuelle Methode: gibt die 2D-Textur frei. |
| `virtual void bindTexture2D(Handle texture,int unit) = 0` | Rein virtuelle Methode: bindet die 2D-Textur an die Textureinheit `unit`. |
| `virtual void updateTexture2D(Handle texture,const Image2D & image) = 0` | Rein virtuelle Methode: Schreibt den Inhalt einer 2D-Textur neu; stimmen die Abmessungen überein, werden die Pixel ohne Neuzuweisung des Speichers hochgeladen, ändern sie sich, wird er neu zugewiesen. |
| `virtual void updateTexture2DRegion(Handle texture,int x,int y,const Image2D & image) = 0` | Rein virtuelle Methode: Schreibt ein Rechteck einer 2D-Textur ab (`x`, `y`) mit den Pixeln des Bildes im Format der Textur neu. |
| `virtual Handle createTexture2DArray(const DescArregloTexturas2D &)` | Erstellt ein leeres 2D-Textur-Array gemäß dem Deskriptor; die Standardimplementierung gibt `kInvalidHandle` zurück. |
| `virtual void destroyTexture2DArray(Handle)` | Gibt ein 2D-Textur-Array frei; die Standardimplementierung tut nichts. |
| `virtual void bindTexture2DArray(Handle,int)` | Bindet ein 2D-Textur-Array an eine Textureinheit; die Standardimplementierung tut nichts. |
| `virtual void updateTexture2DArray(Handle,int,int,int,const Image2D &)` | Schreibt ein Rechteck einer Schicht des Arrays mit den Pixeln des Bildes; die Standardimplementierung tut nichts. |
| `virtual void generateMipmaps2DArray(Handle)` | Erzeugt die Mipmap-Kette eines mit Mipmaps erstellten Arrays neu; die Standardimplementierung tut nichts. |
| `virtual Handle createTextureCube(const ImageCube & image) = 0` | Rein virtuelle Methode: erstellt eine Cubemap-Textur aus den sechs Flächen und gibt ihr Handle zurück. |
| `virtual void destroyTextureCube(Handle texture) = 0` | Rein virtuelle Methode: gibt die Cubemap-Textur frei. |
| `virtual void bindTextureCube(Handle texture,int unit) = 0` | Rein virtuelle Methode: bindet die Cubemap-Textur an die Textureinheit `unit`. |
| `virtual Handle createProgram(const char * vertexSource,const char * fragmentSource) = 0` | Rein virtuelle Methode: kompiliert und linkt ein Shader-Programm aus den Vertex- und Fragment-Quelltexten und gibt sein Handle zurück; kann bei einem Fehlschlag eine backendspezifische Ausnahme auslösen. |
| `virtual void destroyProgram(Handle program) = 0` | Rein virtuelle Methode: gibt das Shader-Programm frei. |
| `virtual void useProgram(Handle program) = 0` | Rein virtuelle Methode: Aktiviert das Shader-Programm. |
| `virtual int uniformLocation(Handle program,const char * name) = 0` | Rein virtuelle Methode: Gibt die Location der Uniform `name` im Programm zurück. |
| `virtual void setUniformMat4(int location,const glm::mat4 & value) = 0` | Rein virtuelle Methode: Lädt eine 4x4-Matrix in die Uniform der gegebenen Location hoch. |
| `virtual void setUniformMat4Array(int location,const glm::mat4 * values,int count)` | Lädt ein Array von `count` 4x4-Matrizen hoch; die Standardimplementierung lädt nur die erste hoch. |
| `virtual void setUniformMat3(int location,const glm::mat3 & value) = 0` | Rein virtuelle Methode: Lädt eine 3x3-Matrix in die Uniform hoch. |
| `virtual void setUniformVec2(int,float,float)` | Lädt einen `vec2` in die Uniform hoch; die Standardimplementierung tut nichts. |
| `virtual void setUniformVec3(int location,const glm::vec3 & value) = 0` | Rein virtuelle Methode: Lädt einen `vec3` in die Uniform hoch. |
| `virtual void setUniformVec4(int location,const float * value) = 0` | Rein virtuelle Methode: Lädt einen `vec4` (vier Gleitkommawerte) in die Uniform hoch. |
| `virtual void setUniformFloat(int location,float value) = 0` | Rein virtuelle Methode: Lädt einen Gleitkommawert in die Uniform hoch. |
| `virtual void setUniformInt(int location,int value) = 0` | Rein virtuelle Methode: Lädt eine Ganzzahl in die Uniform hoch. |
| `virtual Handle createRenderTarget(int width,int height) = 0` | Rein virtuelle Methode: erstellt ein Render-Target mit Farbtextur von `width` mal `height` und gibt sein Handle zurück. |
| `virtual void destroyRenderTarget(Handle target) = 0` | Rein virtuelle Methode: gibt das Render-Target frei. |
| `virtual void bindRenderTarget(Handle target) = 0` | Rein virtuelle Methode: bindet das Render-Target als Ziel-Framebuffer. |
| `virtual void bindDefaultFramebuffer() = 0` | Rein virtuelle Methode: bindet den Standard-Framebuffer des Fensters. |
| `virtual Handle renderTargetColorTexture(Handle target) const = 0` | Rein virtuelle Methode: Gibt das Handle der Farbtextur des Render Targets zurück. |
| `virtual Handle renderTargetDepthTexture(Handle) const` | Gibt das Handle der Tiefentextur des Render Targets zurück; standardmäßig `kInvalidHandle`. |
| `virtual std::uint64_t iniciarLecturaColor(Handle,int,int)` | Startet das asynchrone Kopieren der Farbe eines Render Targets in den Speicher, ohne auf die GPU zu warten, und gibt eine aufsteigende Kopienummer zurück oder 0, wenn dies nicht möglich ist; die Standardimplementierung gibt 0 zurück. |
| `virtual bool tomarLecturaColor(std::vector<std::uint8_t> &,int &,int &,std::uint64_t &)` | Ist eine asynchrone Kopie abgeschlossen, wird die neueste mit ihrer Größe und Kopiernummer in `rgba` abgelegt und `true` zurückgegeben, ohne zu warten; die Standardimplementierung gibt `false` zurück. |
| `virtual Handle createDepthTarget(int size) = 0` | Rein virtuelle Methode: erstellt ein quadratisches Tiefenziel mit Seitenlänge `size` (Shadow Map) und gibt sein Handle zurück. |
| `virtual Handle createDepthTargetCubo(int size) = 0` | Rein virtuelle Methode: erstellt ein Cubemap-Tiefenziel mit Seitenlänge `size` und einem Framebuffer pro Fläche für Punktlichter. |
| `virtual void bindDepthTargetCuboFace(Handle fbo,int cara) = 0` | Rein virtuelle Methode: bindet den Framebuffer der Tiefen-Cubemap und hängt die Seite `cara` (0 bis 5) als Ziel an. |
| `virtual void destroyDepthTarget(Handle target) = 0` | Rein virtuelle Methode: gibt das Tiefenziel frei. |
| `virtual void bindDepthTarget(Handle target) = 0` | Rein virtuelle Methode: bindet das Tiefenziel als Ziel und passt den Viewport an seine Seitenlänge an. |
| `virtual Handle depthTargetTexture(Handle target) const = 0` | Rein virtuelle Methode: gibt das Handle der Tiefentextur des Ziels zurück. |
| `virtual bool soportaCopiaProfundidad() const` | Gibt an, ob das Backend Tiefen-Buffer zwischen Zielen kopieren kann; standardmäßig `false`. |
| `virtual bool copyDepthTarget(Handle,Handle,int=-1)` | Kopiert die Tiefe zwischen zwei Zielen gleicher Größe (negative Fläche für 2D oder 0 bis 5 für eine Cubemap) und lässt das Ziel gebunden; die Standardimplementierung gibt `false` zurück. |
| `virtual void * imguiTextureId(Handle texture) const = 0` | Rein virtuelle Methode: gibt das Textur-Handle als opaken Deskriptor für `ImGui::Image` zurück. |
| `virtual void setViewport(int x,int y,int width,int height) = 0` | Rein virtuelle Methode: Setzt den Viewport des aktuellen Framebuffers. |
| `virtual void clearScreen(const float color[3]) = 0` | Rein virtuelle Methode: leert Farbe und Tiefe des aktuellen Framebuffers mit der angegebenen Farbe. |
| `virtual void clearScreenRgba(const float color[4])` | Leert den Framebuffer mit einer RGBA-Farbe; die Standardimplementierung delegiert an `clearScreen`. |
| `virtual void clearDepth()` | Leert nur den Tiefenpuffer; die Standardimplementierung tut nichts. |
| `virtual void applyBaseState() = 0` | Rein virtuelle Methode: wendet den Basiszustand des soeben erzeugten Kontexts an (Tiefentest und Multisampling). |
| `virtual void invalidarEstadoCacheado()` | Vergisst den Zustand, den sich das Backend gemerkt hat, um wiederholte Aufrufe zu vermeiden (Programm, Blending, Tiefe, Texturen pro Einheit); wird nach Code aufgerufen, der den Zustand am Backend vorbei ändert, etwa dem Zeichnen von ImGui. Die Standardimplementierung tut nichts. |
| `virtual void setClearColor(const float color[3]) = 0` | Rein virtuelle Methode: Setzt die Löschfarbe des Framebuffers. |
| `virtual const char * diagnosticoGPU() const = 0` | Rein virtuelle Methode: gibt einen Text mit Informationen über GPU und Kontext für die Startprotokolle zurück. |
| `virtual void setBlendEnabled(bool enabled) = 0` | Rein virtuelle Methode: Aktiviert oder deaktiviert das Blending des Framebuffers. |
| `virtual void setBlendMode(BlendMode mode) = 0` | Rein virtuelle Methode: Setzt den Blending-Modus, der beim erneuten Aktivieren erhalten bleibt. |
| `virtual void setDepthTestEnabled(bool enabled) = 0` | Rein virtuelle Methode: Aktiviert oder deaktiviert den Tiefentest. |
| `virtual void setDepthMask(bool enabled) = 0` | Rein virtuelle Methode: Aktiviert oder deaktiviert das Schreiben in den Tiefen-Buffer. |
| `virtual void setPolygonOffset(bool,float=0.0f,float=0.0f)` | Aktiviert oder deaktiviert den Tiefen-Bias pro Polygon mit dem gegebenen Faktor und den gegebenen Einheiten; die Standardimplementierung tut nichts. |
| `virtual void setDepthFunc(DepthFunc func) = 0` | Rein virtuelle Methode: Setzt die Tiefenvergleichsfunktion. |
| `virtual bool supportsWireframe() const` | Gibt an, ob das Backend das Zeichnen im Kantenmodus unterstützt; standardmäßig `false`. |
| `virtual void setWireframeEnabled(bool)` | Aktiviert oder deaktiviert das Zeichnen im Kantenmodus; die Standardimplementierung tut nichts. |
| `virtual void setDescarteCarasTraseras(bool)` | Aktiviert oder deaktiviert das Backface-Culling; die Standardimplementierung tut nichts. |
| `virtual void setFrenteHorario(bool)` | Setzt die Orientierung der Vorderseite der Dreiecke (im Uhrzeigersinn, wenn `horario` wahr ist); die Standardimplementierung tut nichts. |
| `virtual bool readWindowPixels(int,int,std::vector<unsigned char> &)` | Liest den Standard-Framebuffer in RGBA8 mit Zeile 0 unten; die Standardimplementierung gibt `false` zurück. |
| `virtual void drawFullscreenTriangle() = 0` | Rein virtuelle Methode: zeichnet mit dem verwendeten Programm ein Dreieck, das den Viewport abdeckt, ohne Vertex-Attribute. |

#### `struct Rendering::Backend::IRenderBackend::DescArregloTexturas2D`

Deskriptor eines 2D-Textur-Arrays: Breite, Höhe, Anzahl der Schichten, Format, Filter, ob Mipmaps erzeugt werden und ob an den Rand geklemmt wird.

#### `struct Rendering::Backend::IRenderBackend::ImageCube`

RGBA8-Bilder der sechs Seiten einer Cubemap (+X, -X, +Y, -Y, +Z, -Z) mit gemeinsamen Abmessungen und Option zum Erzeugen von Mipmaps.

#### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `int bytesPorPixel(TextureFormat formato)` | Gibt die Bytes pro Pixel des Formats zurück: 4 für `RGBA8`, 2 für `R16` und 1 für `R8`. |
| `IRenderBackend & activeBackend()` | Gibt das aktive Grafik-Backend des Prozesses zurück: eine statische Instanz von `OpenGL3Backend`, die bei der ersten Verwendung erzeugt wird. |
| `void registrarCapacidadesGrafico()` | Fragt die Fähigkeiten des aktiven Backends ab, speichert sie in den globalen Statistiken und gibt eine Zusammenfassung auf der Standardausgabe aus; erfordert einen erstellten Grafikkontext. |

### [`Rendering/Backend/OpenGL3Backend.h`](../../FunshiEngineGL/src/Rendering/Backend/OpenGL3Backend.h)

#### `class Rendering::Backend::OpenGL3Backend`

Implementierung von `IRenderBackend` auf OpenGL 3.3 Core oder OpenGL ES 3. Übersetzt die Handles in die tatsächlichen GL-Namen, hält Tabellen von Meshes, Batches, Render-Targets, Tiefenzielen, Texturen und Arrays mit ihren Größen, merkt sich in einem `CacheEstadoGL` Programm, Blending, Tiefe, Polygon-Offset und Texturen pro Einheit (zusätzlich zum Face-Zustand), um GL nur bei Änderungen aufzurufen, und verwaltet den Instanz-VBO, den Vollbild-VAO und die asynchronen Farbkopien.

| Funktion | Beschreibung |
|---|---|
| `bool init() override` | Invalidiert den gemerkten Zustand, lädt die OpenGL-Funktionen mit `GLFuncs::init` und bei Erfolg auch die Framebuffer-Funktionen; gibt das Ergebnis des Hauptladens zurück. |
| `bool available() const override` | Gibt `GLFuncs::available()` zurück. |
| `void shutdown() override` | Gibt das Instanz-VBO und das Vollbild-VAO frei, falls vorhanden. |
| `Handle createMesh(const MeshData & data) override` | Erstellt ein VAO mit bis zu acht Buffern: Positionen (Attribut 0, Pflicht), Normalen (1), UV (2), Tangenten und Bitangenten (3 und 4), Knochenkennungen und -gewichte (5 und 6) und Indizes. Die optionalen Attribute werden nur hochgeladen, wenn je Vertex eines vorhanden ist; gibt das VAO als Handle zurück oder `kInvalidHandle`, wenn Daten fehlen oder das Hochladen fehlschlägt. |
| `void destroyMesh(Handle mesh) override` | Löscht das VAO und die acht Buffer des Meshs und entfernt es aus der Tabelle; ignoriert ungültige oder unbekannte Handles. |
| `void drawMesh(Handle mesh,unsigned int firstIndex,unsigned int indexCount) override` | Bindet das VAO und den Indexbuffer des Meshs und zeichnet `indexCount` Indizes als Dreiecke ab `firstIndex`, wobei der Zeichenaufruf in den Statistiken registriert wird. In Debug-Builds wird gewarnt, wenn kein Programm aktiv ist oder GL einen Fehler meldet. |
| `bool soportaInstanciado() const override` | Gibt `GLFuncs::instanciadoDisponible()` zurück. |
| `CapacidadesGrafico capacidades() const override` | Fragt die Version des Kontexts ab und leitet die Fähigkeiten ab: bei OpenGL ES Compute und indirektes Zeichnen ab 3.1 und kein Mehrfachzeichnen; auf dem Desktop Compute ab 4.3, indirektes Zeichnen ab 4.0 und Mehrfachzeichnen, wenn `glMultiDrawElements` geladen wurde. Ohne Kontext gibt sie alle Fähigkeiten ausgeschaltet zurück. |
| `std::uint64_t iniciarLecturaColor(Handle target,int ancho,int alto) override` | Liest die Farbe des Render Targets in einen freien PBO (von dreien), ohne auf die GPU zu warten, setzt einen Fence und gibt die Kopienummer zurück oder 0, wenn die Parameter ungültig sind, kein asynchrones Lesen verfügbar ist oder alle drei Kopien belegt sind. Stellt den vorherigen Lese-Framebuffer wieder her. |
| `bool tomarLecturaColor(std::vector<std::uint8_t> & rgba,int & ancho,int & alto,std::uint64_t & copia) override` | Sucht ohne zu blockieren die neueste abgeschlossene Kopie, gibt die vorherigen frei, mappt ihren PBO und kopiert die Pixel mit ihrer Größe und Kopiernummer nach `rgba`. Gibt `false` zurück, wenn keine abgeschlossen ist oder das Mapping fehlschlägt. |
| `void drawMeshRangos(Handle mesh,const unsigned int * inicios,const unsigned int * cantidades,unsigned int rangos) override` | Zeichnet mehrere Indexbereiche des Meshs mit einem einzigen Aufruf von `glMultiDrawElements`; gibt es nur einen Bereich, ist diese Funktion nicht verfügbar oder existiert das Mesh nicht, wird an die Standardimplementierung delegiert. |
| `void drawMeshInstanced(Handle mesh,const float * modelos,unsigned int cantidad,unsigned int firstIndex,unsigned int indexCount) override` | Lädt die Modellmatrizen in das Instanz-VBO hoch, konfiguriert sie als Attribute 7 bis 10 mit Divisor 1 und zeichnet `cantidad` Instanzen des Bereichs mit `glDrawElementsInstanced`; am Ende bleibt das VAO ohne Instanzattribute. Tut nichts, wenn Unterstützung, Daten oder das Mesh fehlen. |
| `Handle createLineBatch(const float * vertices,std::size_t vertexCount) override` | Erstellt ein VAO mit einem einzigen verschachtelten VBO im Format von `LineBuilder` (Anfang, Ende, Seite, Fortschritt und Farbe in den Attributen 0 bis 4) und gibt das VAO als Handle zurück oder `kInvalidHandle`, wenn keine Vertices vorhanden sind. |
| `void destroyLineBatch(Handle batch) override` | Löscht VAO und VBO des Linien-Batches und entfernt ihn aus der Tabelle. |
| `void updateLineBatch(Handle batch,const float * vertices,std::size_t vertexCount) override` | Lädt die Vertices des Linien-Batches mit `glBufferData` im dynamischen Modus erneut hoch; ignoriert unbekannte Handles oder leere Daten. |
| `void drawLineBatch(Handle batch,unsigned int vertexCount) override` | Zeichnet `vertexCount` Vertices des Linien-Batches als Dreiecke und registriert den Zeichenaufruf in den Statistiken. |
| `Handle createParticulasBatch(const float * vertices,std::size_t vertexCount) override` | Erstellt ein VAO mit einem einzigen verschachtelten VBO im Format von `ParticulasBuilder` (Position, UV und Farbe in den Attributen 0 bis 2) und gibt das VAO als Handle zurück oder `kInvalidHandle`, wenn keine Vertices vorhanden sind. |
| `void destroyParticulasBatch(Handle batch) override` | Löscht VAO und VBO des Partikel-Batches und entfernt ihn aus der Tabelle. |
| `void updateParticulasBatch(Handle batch,const float * vertices,std::size_t vertexCount) override` | Lädt die Vertices des Partikel-Batches mit `glBufferData` im dynamischen Modus erneut hoch; ignoriert unbekannte Handles oder leere Daten. |
| `void drawParticulasBatch(Handle batch,unsigned int vertexCount) override` | Zeichnet `vertexCount` Vertices des Partikel-Batches als Dreiecke und registriert den Zeichenaufruf in den Statistiken. |
| `Handle createTexture2D(const Image2D & image) override` | Erstellt eine 2D-Textur mit Format, Filter und Randanpassung des Bildes (der Nearest-Filter erzwingt Clamp-to-Edge), erzeugt Mipmaps, wenn angefordert und verfügbar, und registriert ihre Größe (unter OpenGL ES wird `R16` in Gleitkommazahlen umgewandelt). Gibt den Texturnamen als Handle zurück oder `kInvalidHandle`, wenn das Bild ungültig ist. |
| `void destroyTexture2D(Handle texture) override` | Löscht die 2D-Textur und ihren Größeneintrag; die Einheiten, an die sie gebunden war, werden im Zustandscache unbekannt. |
| `void bindTexture2D(Handle texture,int unit) override` | Aktiviert die Einheit `unit` und bindet die 2D-Textur (oder hebt die Bindung auf, wenn das Handle ungültig ist); jeder GL-Aufruf erfolgt nur, wenn sich die aktive Einheit oder die in dieser Einheit gemerkte Textur ändert. |
| `void updateTexture2D(Handle texture,const Image2D & image) override` | Schreibt die gesamte Textur mit `glTexSubImage2D` neu, wenn registrierte Größe und registriertes Format übereinstimmen; andernfalls wird der Speicher mit `glTexImage2D` neu zugewiesen und die Registrierung aktualisiert. Ignoriert ungültige Handles oder Bilder. |
| `Handle createTexture2DArray(const DescArregloTexturas2D & desc) override` | Erstellt ein leeres `GL_TEXTURE_2D_ARRAY` mit Abmessungen, Ebenen, Format, Filter und Randanpassung des Deskriptors und registriert seine Daten. Gibt `kInvalidHandle` zurück, wenn der Deskriptor ungültig ist, 3D-Funktionen fehlen oder GL einen Fehler meldet. |
| `void destroyTexture2DArray(Handle texture) override` | Löscht das Textur-Array und seinen Eintrag; die Einheiten, an die es gebunden war, werden im Zustandscache unbekannt. |
| `void bindTexture2DArray(Handle texture,int unit) override` | Aktiviert die Einheit `unit` und bindet das Textur-Array (oder hebt die Bindung auf, wenn das Handle ungültig ist); jeder GL-Aufruf erfolgt nur, wenn sich die aktive Einheit oder das in dieser Einheit gemerkte Array ändert. |
| `void updateTexture2DArray(Handle texture,int capa,int x,int y,const Image2D & image) override` | Schreibt ein Rechteck der Schicht `capa` des Arrays mit `glTexSubImage3D`; tut nichts, wenn Region oder Schicht außerhalb des Arrays liegen, das Format nicht übereinstimmt oder Funktionen fehlen. |
| `void generateMipmaps2DArray(Handle texture) override` | Erzeugt die Mipmaps des Arrays neu, wenn es mit Mipmaps erstellt wurde und die Funktion verfügbar ist. |
| `void updateTexture2DRegion(Handle texture,int x,int y,const Image2D & image) override` | Schreibt ein Rechteck der 2D-Textur mit `glTexSubImage2D`; tut nichts, wenn die Region nicht in die registrierte Textur passt oder das Format nicht übereinstimmt. |
| `Handle createTextureCube(const ImageCube & image) override` | Erstellt eine RGBA8-Cubemap-Textur mit den sechs Flächen, linearem Filter, Clamp-to-Edge und optionalen Mipmaps. Gibt `kInvalidHandle` zurück, wenn die Abmessungen ungültig sind oder eine Fläche fehlt. |
| `void destroyTextureCube(Handle texture) override` | Löscht die Cubemap-Textur; die Einheiten, an die sie gebunden war, werden im Zustandscache unbekannt. |
| `void bindTextureCube(Handle texture,int unit) override` | Aktiviert die Einheit `unit` und bindet die Cubemap-Textur (oder hebt die Bindung auf, wenn das Handle ungültig ist); jeder GL-Aufruf erfolgt nur, wenn sich die aktive Einheit oder die in dieser Einheit gemerkte Cubemap ändert. |
| `Handle createProgram(const char * vertexSource,const char * fragmentSource) override` | Kompiliert die Vertex- und Fragment-Stufen, linkt sie zu einem Programm und gibt sein Handle zurück. Löst `ShaderUnavailableException` aus, wenn GL nicht verfügbar ist, `ShaderCompileException`, wenn eine Kompilierung fehlschlägt, und `ShaderLinkException` mit dem Protokoll, wenn das Linken fehlschlägt. |
| `void destroyProgram(Handle program) override` | Löscht das Shader-Programm, wenn das Handle gültig ist; war es als verwendet gemerkt, wird es unbekannt. |
| `void useProgram(Handle program) override` | Aktiviert das Programm mit `glUseProgram` nur, wenn es nicht das als verwendet gemerkte ist. |
| `int uniformLocation(Handle program,const char * name) override` | Gibt die Location der Uniform im Programm zurück oder -1, wenn das Handle ungültig ist oder die Funktion fehlt. |
| `void setUniformMat4(int location,const glm::mat4 & value) override` | Lädt eine 4x4-Matrix in die Uniform hoch; ignoriert negative Locations. |
| `void setUniformMat4Array(int location,const glm::mat4 * values,int count) override` | Lädt `count` zusammenhängende 4x4-Matrizen in die Uniform hoch; ignoriert negative Locations, Nullzeiger oder nicht positive Anzahlen. |
| `void setUniformMat3(int location,const glm::mat3 & value) override` | Lädt eine 3x3-Matrix in die Uniform hoch; ignoriert negative Locations. |
| `void setUniformVec2(int location,float x,float y) override` | Lädt einen `vec2` in die Uniform hoch; ignoriert negative Locations. |
| `void setUniformVec3(int location,const glm::vec3 & value) override` | Lädt einen `vec3` in die Uniform hoch; ignoriert negative Locations. |
| `void setUniformVec4(int location,const float * value) override` | Lädt einen `vec4` in die Uniform hoch; ignoriert negative Locations oder Nullzeiger. |
| `void setUniformFloat(int location,float value) override` | Lädt einen Gleitkommawert in die Uniform hoch; ignoriert negative Locations. |
| `void setUniformInt(int location,int value) override` | Lädt eine Ganzzahl in die Uniform hoch; ignoriert negative Locations. |
| `Handle createRenderTarget(int width,int height) override` | Erstellt einen Framebuffer mit einer RGBA8-Farbtextur und einer aus Shadern lesbaren 24-Bit-Tiefentextur und gibt das FBO als Handle zurück. Gibt `kInvalidHandle` zurück, wenn die Abmessungen ungültig sind oder keine Framebuffer-Funktionen vorhanden sind; meldet über `std::cerr`, wenn er unvollständig bleibt. |
| `void destroyRenderTarget(Handle target) override` | Entfernt das Render-Target aus der Tabelle und löscht seinen Framebuffer sowie seine Farb- und Tiefentexturen. |
| `void bindRenderTarget(Handle target) override` | Bindet den Framebuffer des Render-Targets und setzt dessen Farbanhang 0 als Zeichen- und Lesepuffer; ignoriert unbekannte Handles. |
| `void bindDefaultFramebuffer() override` | Bindet den Standard-Framebuffer (0). |
| `Handle renderTargetColorTexture(Handle target) const override` | Gibt das Handle der Farbtextur des Render Targets zurück oder `kInvalidHandle`, wenn es nicht existiert. |
| `Handle renderTargetDepthTexture(Handle target) const override` | Gibt das Handle der Tiefentextur des Render Targets zurück oder `kInvalidHandle`, wenn es nicht existiert. |
| `void * imguiTextureId(Handle texture) const override` | Gibt den Namen der Textur als Zeiger umgewandelt zurück, um ihn als `ImTextureID` zu verwenden, oder `nullptr`, wenn das Handle ungültig ist. |
| `Handle createDepthTarget(int size) override` | Erstellt einen Framebuffer ohne Farbe mit einer quadratischen Tiefentextur im Vergleichsmodus (für `sampler2DShadow`), linearem Filter und weißem Rand und gibt das FBO als Handle zurück. Gibt `kInvalidHandle` zurück, wenn die Größe ungültig ist, Framebuffer-Funktionen fehlen oder er unvollständig bleibt. |
| `Handle createDepthTargetCubo(int size) override` | Erstellt einen Framebuffer ohne Farbe und eine Cubemap-Tiefentextur mit 24 Bit pro Fläche ohne Vergleichsmodus, mit angehängter Fläche +X, und gibt das FBO als Handle zurück. Gibt `kInvalidHandle` zurück, wenn die Größe ungültig ist, Framebuffer-Funktionen fehlen oder er unvollständig bleibt. |
| `void bindDepthTargetCuboFace(Handle fbo,int cara) override` | Bindet den Framebuffer der Tiefen-Cubemap, hängt die Seite `cara` ihrer Textur an und passt den Viewport an die Seitenlänge der Map an. |
| `void destroyDepthTarget(Handle target) override` | Löscht den Framebuffer und die Textur des Tiefenziels, ob 2D oder Cubemap, und entfernt es aus seiner Tabelle. |
| `void bindDepthTarget(Handle target) override` | Bindet den Framebuffer des 2D-Tiefenziels und passt den Viewport an seine Seitenlänge an; ignoriert unbekannte Handles. |
| `Handle depthTargetTexture(Handle target) const override` | Gibt das Handle der Tiefentextur des 2D- oder Cubemap-Ziels zurück oder `kInvalidHandle`, wenn es nicht existiert. |
| `bool soportaCopiaProfundidad() const override` | Gibt an, ob die Framebuffer-Funktionen geladen sind und `glBlitFramebuffer` existiert. |
| `bool copyDepthTarget(Handle origen,Handle destino,int cara=-1) override` | Kopiert die Tiefe zwischen zwei Zielen gleicher Größe mit `glBlitFramebuffer`, in 2D, wenn `cara` negativ ist, oder die angegebene Fläche zweier Cubemaps, und lässt das Ziel mit seinem Viewport gebunden. Gibt `false` zurück, wenn ein Ziel nicht existiert, die Größen abweichen, die Fläche ungültig ist oder Funktionen fehlen. |
| `void setViewport(int x,int y,int width,int height) override` | Setzt den Viewport mit `glViewport`; ignoriert nicht positive Breiten oder Höhen. |
| `void clearScreen(const float color[3]) override` | Ist `color` nicht null, wird die Löschfarbe mit Alpha 1 gesetzt und die Farb- und Tiefenpuffer werden geleert. |
| `void clearScreenRgba(const float color[4]) override` | Ist `color` nicht null, wird die RGBA-Löschfarbe gesetzt und die Farb- und Tiefenpuffer werden geleert. |
| `void clearDepth() override` | Leert nur den Tiefenpuffer. |
| `void applyBaseState() override` | Invalidiert den gemerkten Zustand, aktiviert den Tiefentest mit dem Vergleich `Less`, deaktiviert das Face-Culling mit gegen den Uhrzeigersinn gerichteter Vorderseite und setzt dessen Cache zurück und aktiviert auf dem Desktop das Multisampling. |
| `void invalidarEstadoCacheado() override` | Invalidiert den `CacheEstadoGL` und den gemerkten Face-Zustand: Der nächste Aufruf jedes Zustands geht an GL. |
| `void setClearColor(const float color[3]) override` | Setzt die Löschfarbe mit Alpha 1 oder Schwarz, wenn `color` null ist. |
| `const char * diagnosticoGPU() const override` | Gibt einen Text in einem statischen Puffer pro Thread zurück, mit dem Renderer, der GL-Version, der GLSL-Version und dem Kontextprofil. |
| `void setBlendEnabled(bool enabled) override` | Aktiviert das Blending mit dem aktuellen Modus oder deaktiviert es; `glEnable`/`glDisable` werden nur aufgerufen, wenn sich der gemerkte Wert ändert. |
| `void setDescarteCarasTraseras(bool activo) override` | Aktiviert oder deaktiviert `GL_CULL_FACE` nur, wenn sich der gecachte Wert ändert. |
| `void setFrenteHorario(bool horario) override` | Setzt die Vorderseite der Dreiecke auf im Uhrzeigersinn (`GL_CW`) oder gegen den Uhrzeigersinn (`GL_CCW`), nur wenn sich der gecachte Wert ändert. |
| `void setBlendMode(BlendMode mode) override` | Speichert den Blend-Modus und setzt seine Funktion in GL, wenn sie nicht die aktuelle ist. |
| `void setDepthTestEnabled(bool enabled) override` | Aktiviert oder deaktiviert `GL_DEPTH_TEST` nur, wenn sich der gemerkte Wert ändert. |
| `void setDepthMask(bool enabled) override` | Aktiviert oder deaktiviert das Schreiben in den Tiefenpuffer mit `glDepthMask` nur, wenn sich der gemerkte Wert ändert. |
| `void setPolygonOffset(bool enabled,float factor=0.0f,float units=0.0f) override` | Aktiviert `GL_POLYGON_OFFSET_FILL` mit dem angegebenen Faktor und den Einheiten oder deaktiviert es; Aktivierung und Werte gehen nur an GL, wenn sie von den gemerkten abweichen. |
| `bool supportsWireframe() const override` | Gibt unter Desktop-OpenGL `true` und unter OpenGL ES `false` zurück. |
| `void setWireframeEnabled(bool enabled) override` | Zeichnet auf dem Desktop die Polygone mit `glPolygonMode` im Linien- oder Füllmodus; unter OpenGL ES geschieht nichts. |
| `bool readWindowPixels(int width,int height,std::vector<unsigned char> & rgba) override` | Liest den Back Buffer des Standard-Framebuffers in RGBA8 mit 1-Byte-Ausrichtung und stellt diese anschließend wieder her. Gibt `false` zurück, wenn die Abmessungen ungültig sind oder GL einen Fehler meldet. |
| `void setDepthFunc(DepthFunc func) override` | Setzt `glDepthFunc` je nach `func` auf `GL_LEQUAL` oder `GL_LESS`. |
| `void drawFullscreenTriangle() override` | Bindet ein eigenes leeres VAO (beim ersten Gebrauch erstellt) und zeichnet drei Vertices als Dreieck, das den Viewport abdeckt, wobei der Zeichenaufruf in den Statistiken registriert wird. |
| `bool fboFuncionesCargadas()` | Lädt einmalig die Framebuffer-Funktionen (und unter OpenGL ES auch die für Mipmaps und 3D-Texturen) und gibt zurück, ob die obligatorischen verfügbar sind. |
| `void aplicarBlend()` | Ist die Funktion des aktuellen Blend-Modus bereits gesetzt, tut sie nichts; sonst übersetzt sie sie in GL: additiv (`SRC_ALPHA`, `ONE`) oder Alpha (`SRC_ALPHA`, `ONE_MINUS_SRC_ALPHA`), mit `glBlendFuncSeparate`, wenn verfügbar, um das Alpha des Ziels zu erhalten. |
| `void enlazarEnActiva(CacheEstadoGL::ObjetivoTextura objetivo,unsigned int nombre)` | Bindet die Textur mit `glBindTexture` an das Ziel der aktiven Einheit, wenn sie von der gemerkten abweicht. Wird von den Bindungen pro Einheit und von den Erzeugungen und Uploads von Texturen, Render-Targets, Tiefenkarten und Arrays verwendet. |
| `void enlazarEnUnidad(CacheEstadoGL::ObjetivoTextura objetivo,Handle textura,int unidad)` | Aktiviert die Einheit, wenn sie nicht aktiv ist, und bindet die Textur daran (0 bei ungültigem Handle) über den Cache; tut nichts, wenn `glActiveTexture` fehlt. |
| `void borrarTextura(unsigned int nombre)` | Löscht die Textur mit `glDeleteTextures` und macht im Cache die Einheiten unbekannt, an die sie gebunden war; ignoriert den Namen 0. |

#### `struct Rendering::Backend::OpenGL3Backend::GpuMesh`

GL-Ressourcen eines Meshes: der VAO und acht buffer (Positionen, Normalen, Tangenten, Bitangenten, UV, Indizes, Knochen-IDs und -gewichte).

#### `struct Rendering::Backend::OpenGL3Backend::GpuLineBatch`

GL-Ressourcen eines Linien-Batches: VAO und verschachtelter VBO.

#### `struct Rendering::Backend::OpenGL3Backend::GpuParticulasBatch`

GL-Ressourcen eines Partikel-Batches: VAO und verschachtelter VBO.

#### `struct Rendering::Backend::OpenGL3Backend::GpuTarget`

GL-Ressourcen eines Render-Targets: Framebuffer, Tiefentextur und Farbtextur.

#### `struct Rendering::Backend::OpenGL3Backend::GpuDepthTarget`

GL-Ressourcen einer 2D-Shadow-Map: Framebuffer, Tiefentextur und Seitenlänge in Pixeln.

#### `struct Rendering::Backend::OpenGL3Backend::GpuDepthCuboTarget`

GL-Ressourcen einer Cubemap-Shadow-Map: von den sechs Seiten gemeinsam genutzter Framebuffer, Cubemap-Tiefentextur und Seitenlänge in Pixeln.

#### `struct Rendering::Backend::OpenGL3Backend::InfoTextura2D`

Registrierte Größe und registriertes Format einer 2D-Textur, die verwendet werden, um zwischen teilweisem Überschreiben und Neuzuweisung zu entscheiden.

#### `struct Rendering::Backend::OpenGL3Backend::InfoArreglo2D`

Registrierte Daten eines 2D-Textur-Arrays: Breite, Höhe, Schichten, Format und ob es Mipmaps hat.

#### `struct Rendering::Backend::OpenGL3Backend::LecturaColor`

Laufende asynchrone Farbkopie: PBO, Fence, gelesene Größe, reservierte Kapazität und Ordnungsnummer.

### [`Rendering/Backend/OpenGL3BackendArreglos.cpp`](../../FunshiEngineGL/src/Rendering/Backend/OpenGL3BackendArreglos.cpp)

#### `struct Rendering::Backend::(anonym)::FormatoArregloGL`

Internes Format, Format und Pixeltyp von GL für ein Textur-Array.

#### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `FormatoArregloGL formatoArregloGL(TextureFormat formato)` | Gibt das GL-Format eines Arrays entsprechend dem `TextureFormat` zurück: `GL_R8`, `GL_R16` oder `GL_RGBA8`. |
| `bool funcionesArreglo()` | Lädt bei Bedarf `glTexImage3D` und `glTexSubImage3D` und gibt zurück, ob beide verfügbar sind. |

### [`Rendering/Backend/OpenGL3BackendDetalle.h`](../../FunshiEngineGL/src/Rendering/Backend/OpenGL3BackendDetalle.h)

#### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `template<typename T> void cargar(const char * nombre,T & destino)` | Ist der Zeiger `destino` null, löst sie die Funktion anhand ihres Namens mit `eglGetProcAddress` unter OpenGL ES oder `glfwGetProcAddress` auf dem Desktop auf. |
| `void drenarErroresPrevios(const char * contexto)` | Verbraucht die angesammelten GL-Fehler (bis zu 16) und meldet den ersten mit dem angegebenen `contexto` über `std::cerr`. |
| `bool subirBuffer(GLenum target,GLuint buffer,const float * data,std::size_t count)` | Bindet den Buffer und lädt `count` Gleitkommawerte im statischen Modus hoch. Gibt `false` zurück, wenn keine Daten vorhanden sind oder GL einen Fehler meldet, der über `std::cerr` ausgegeben wird. |
| `std::string infoLog(GLuint object,void (* getiv)(GLuint,GLenum,GLint *),void (* getInfoLog)(GLuint,GLsizei,GLsizei *,GLchar *))` | Gibt das Informationsprotokoll eines Shaders oder Programms mithilfe der angegebenen Abfragefunktionen zurück oder eine leere Zeichenkette, wenn kein Protokoll vorhanden ist. |
| `GLuint compilarEtapa(GLenum stage,const char * source)` | Erstellt und kompiliert einen Shader der angegebenen Stufe mit dem gegebenen Quelltext und gibt seinen Namen zurück. Löst `ShaderUnavailableException` aus, wenn er nicht erstellt werden konnte, und `ShaderCompileException` mit dem Protokoll, wenn die Kompilierung fehlschlägt. |

### [`Rendering/Backend/OpenGL3BackendTexturas.cpp`](../../FunshiEngineGL/src/Rendering/Backend/OpenGL3BackendTexturas.cpp)

#### `struct Rendering::Backend::(anonym)::FormatoGL`

Internes Format, Format und Pixeltyp von GL für eine 2D-Textur.

#### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `FormatoGL formatoGL(TextureFormat formato)` | Gibt das GL-Format einer 2D-Textur entsprechend dem `TextureFormat` zurück: `GL_R8`, `GL_RGBA8` und für `R16` `GL_R16` auf dem Desktop oder `GL_R32F` unter OpenGL ES. |
| `std::vector<float> convertirR16AFloat(const void * pixels,int w,int h)` | Wandelt `uint16_t`-Pixel von `w` mal `h` in normalisierte Gleitkommazahlen in [0, 1] um; wird nur für OpenGL ES kompiliert. |

## Rendering/Cielo

CPU-Berechnungen für Hintergrund und Himmel der Szene, ohne OpenGL-Abhängigkeiten. Löst die Farben und Parameter des Verlaufshimmels gemäß dem Erscheinungsbildprofil, die Löschfarbe des Framebuffers, die radiale Ausblendung des Editorbodens und den Cache-Schlüssel der Cubemap einer Skybox auf.

### [`Rendering/Cielo/CacheCubemap.h`](../../FunshiEngineGL/src/Rendering/Cielo/CacheCubemap.h)

#### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `inline std::string claveDeCaras(const std::string rutas[6],const std::int64_t mtimes[6])` | Bildet den Identitätsschlüssel der Cubemap einer Skybox, indem in der Reihenfolge der Flächen (+X, -X, +Y, -Y, +Z, -Z) Länge, Pfad und Änderungsdatum jeder Datei verkettet werden; ändert sich der Schlüssel, muss die Cubemap erneut auf die GPU hochgeladen werden. |

### [`Rendering/Cielo/Cielo.h`](../../FunshiEngineGL/src/Rendering/Cielo/Cielo.h)

#### `struct Cielo::ParametrosCielo`

Aufgelöste Parameter des prozeduralen Himmels: Preset-Modus (0 benutzerdefiniert, 1 klarer Tag, 2 Sonnenuntergang, 3 Sternennacht, 4 bewölkt, 5 Studio), obere, untere und Horizontfarbe, Richtung und Farbe der Sonne und Breite des Übergangs.

#### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `inline void coloresEfectivos(const Apariencia & ap,float sup[3],float inf[3])` | Schreibt in `sup` und `inf` die obere und untere Farbe des Himmelsverlaufs gemäß dem Erscheinungsprofil und löst dabei Schwarzweißmodus und Theme auf. |
| `inline void normalizarVec3(float v[3])` | Normalisiert den Vektor an Ort und Stelle; ist seine Länge nahezu null, wird er durch (0, 1, 0) ersetzt. |
| `inline ParametrosCielo parametrosEfectivos(const Apariencia & ap,float transicionBase=0.35f)` | Gibt die `ParametrosCielo` des effektiven Skybox-Presets des Profils zurück: übernimmt die Farben des Verlaufs und weist Horizont, Richtung und Farbe der Sonne entsprechend dem jeweiligen Preset zu (im benutzerdefinierten Modus ist der Horizont der Mittelwert der beiden Farben), mit normalisierter Sonnenrichtung. |

### [`Rendering/Cielo/Difuminado.h`](../../FunshiEngineGL/src/Rendering/Cielo/Difuminado.h)

#### `struct Difuminado`

Radiale Ausblendkurve des Editorbodens, die vom Gitter und der Achsenführung gemeinsam genutzt wird: volle Deckkraft bis `inicio` und quadratischer Abfall bis 0 bei `fin`, das zugleich der Grenzradius des Zeichnens ist; `subdivisiones` gibt an, in wie viele Abschnitte jede Linie unterteilt wird.

| Funktion | Beschreibung |
|---|---|
| `static Difuminado desdeRadio(float radio,int subdivisiones)` | Erstellt ein `Difuminado` für den angegebenen Radius: ersetzt ihn durch den Standardwert, wenn er nicht endlich ist, begrenzt ihn auf den zulässigen Bereich, leitet `inicio` mit dem Verhältnis `kProporcionInicio` ab und erzwingt mindestens eine Unterteilung. |
| `float opacidad(float distancia) const` | Gibt die Deckkraft in [0, 1] bei der angegebenen Entfernung zurück: 1 bis `inicio`, `1 - t²` im Übergang und 0 ab `fin`; eine nicht endliche Entfernung liefert 1. |

### [`Rendering/Cielo/FondoEscena.h`](../../FunshiEngineGL/src/Rendering/Cielo/FondoEscena.h)

#### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `inline void color(const Apariencia & apariencia,float out[3])` | Schreibt die Hintergrundfarbe des 3D-Viewports gemäß dem Erscheinungsprofil in `out`. |
| `inline void limpiar(Rendering::Backend::IRenderBackend & backend,const Apariencia & apariencia)` | Legt den Hintergrund des Erscheinungsprofils als Löschfarbe fest und löscht Farbe und Tiefe des Framebuffers des Fensters über das Backend. |
| `inline void limpiar(Rendering::Backend::IRenderBackend & backend,const float fondo[3])` | Legt die bereits aufgelöste Farbe als Löschfarbe fest und löscht Farbe und Tiefe des Framebuffers des Fensters über das Backend. |

## Rendering/Efectos

Bildschirmeffekte (Postprocessing) der Engine. Führt den Zustand der von Skripten eingeschalteten Effekte, löst auf, welche Komponenteneffekte in jedem Frame je nach Kamera oder Zone sichtbar sind, wendet die Fragment-Kette mit zwei abwechselnden Targets auf das Szenenbild an und bietet die Uniform-Reflexion, die Vorlage und die Vorschau, die die Effektwerkstatt des Editors verwendet.

### [`Rendering/Efectos/EfectosPantalla.h`](../../FunshiEngineGL/src/Rendering/Efectos/EfectosPantalla.h)

#### `class Rendering::EfectosPantalla`

Globaler Zustand ohne GL-Abhängigkeiten für die Bildschirmeffekte, die die Skripte einschalten: Jeder Effekt ist ein Fragment `.frag` oder `.glsl` mit Intensität 0 bis 1, optionaler Überblendung, vier Parametern und eigener Zeit, angewendet in der Reihenfolge, in der er eingeschaltet wurde. `PasadaEfectos` liest ihn in jedem Frame zum Zeichnen.

| Funktion | Beschreibung |
|---|---|
| `static EfectosPantalla & global()` | Gibt die einzige Instanz des Zustands der Bildschirmeffekte der Engine zurück. |
| `bool fijar(const std::string & nombre,float intensidad,float segundos,const std::string & archivo=std::string ())` | Führt den Effekt in `segundos` (0 oder nicht endlich: sofort) auf `intensidad` (auf 0..1 begrenzt), erstellt ihn, falls er nicht existiert, und wendet die ausstehenden Parameter an; ist er danach ausgeschaltet, wird er entfernt. `archivo` ist der aufgelöste Pfad des Fragments. Gibt `false` zurück, wenn der Name nicht auf `.frag` oder `.glsl` endet. |
| `float intensidad(const std::string & nombre) const` | Gibt die aktuelle Intensität des Effekts zurück oder 0, wenn er nicht eingeschaltet ist. |
| `bool fijarParametro(const std::string & nombre,int indice,float valor)` | Legt den Parameter `indice` (0 bis 3) des Effekts fest; ist der Effekt nicht eingeschaltet, wird der Wert bis zum Einschalten zurückgehalten. Gibt `false` zurück, wenn der Index außerhalb des Bereichs liegt oder der Name kein Fragment ist. |
| `float parametro(const std::string & nombre,int indice) const` | Gibt den Parameter `indice` des eingeschalteten Effekts zurück oder, falls er nicht eingeschaltet ist, den in Wartestellung gespeicherten Wert; gibt 0 zurück, wenn kein Wert vorhanden ist oder der Index außerhalb des Bereichs liegt. |
| `void quitarTodos()` | Entfernt alle ausstehenden Effekte und Parameter und setzt die globale Zeit und den Reihenfolgezähler zurück. |
| `void avanzar(float dt)` | Lässt die globale Zeit und die jedes Effekts um `dt` Sekunden voranschreiten (begrenzt auf 0,25 s; ignoriert nicht positive oder nicht endliche Werte), bewegt die Intensitäten gemäß ihrer Überblendgeschwindigkeit auf ihr Ziel zu und entfernt die Effekte, die ausgeschaltet sind. |
| `float tiempo() const` | Gibt die seit dem letzten `quitarTodos` durch `avanzar` akkumulierten Sekunden zurück. |
| `std::vector<const Efecto * > activos() const` | Gibt Zeiger auf die in diesem Frame sichtbaren Effekte zurück (Intensität größer als der Ausschaltschwellenwert und ohne Kompilierfehler), sortiert nach ihrer Einschaltreihenfolge. |
| `bool hayActivos() const` | Gibt `true` zurück, wenn mindestens ein Effekt eine sichtbare Intensität hat und nicht als fehlerhaft markiert ist. |
| `void marcarFallo(const std::string & nombre)` | Markiert den Effekt mit diesem Namen als fehlgeschlagen, damit er nicht mehr gezeichnet und nicht in jedem Frame erneut versucht wird. |
| `void quitarFallo(const std::string & archivo)` | Entfernt die Fehlermarkierung aller Effekte, deren Fragment-Shader `archivo` ist, damit sie erneut versucht werden. |
| `static bool esArchivo(const std::string & nombre)` | Gibt an, ob der Name ohne Unterscheidung der Groß- und Kleinschreibung auf `.frag` oder `.glsl` endet. |
| `Efecto * buscar(const std::string & nombre)` | Gibt einen änderbaren Zeiger auf den Effekt mit diesem Namen zurück oder `nullptr`, wenn er nicht existiert. |
| `const Efecto * buscar(const std::string & nombre) const` | Gibt einen konstanten Zeiger auf den Effekt mit diesem Namen zurück oder `nullptr`, wenn er nicht existiert. |

#### `struct Rendering::EfectosPantalla::Efecto`

Eingeschalteter Bildschirmeffekt: vom Skript vergebener Name, absoluter Pfad des Fragments, aktuelle und Zielintensität, Überblendgeschwindigkeit, vier Parameter, Sekunden seit dem Einschalten, Reihenfolge in der Kette und Markierung für Kompilierfehler.

### [`Rendering/Efectos/EfectosPantalla.cpp`](../../FunshiEngineGL/src/Rendering/Efectos/EfectosPantalla.cpp)

#### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `bool terminaEn(const std::string & texto,const char * fin)` | Gibt an, ob `texto` mit dem Suffix `fin` endet, wobei das Ende in Kleinbuchstaben verglichen wird. |
| `float acotar01(float v)` | Begrenzt den Wert auf den Bereich `[0, 1]`; ein NaN ergibt 0. |

### [`Rendering/Efectos/PasadaEfectos.h`](../../FunshiEngineGL/src/Rendering/Efectos/PasadaEfectos.h)

#### `class Rendering::PasadaEfectos`

Post-Processing-Durchlauf: zeichnet die Szene in ein eigenes `RenderTarget` und führt sie durch die Fragmente der Komponenteneffekte und anschließend der per Skript eingeschalteten Effekte, wobei zwei Zwischenbilder abgewechselt werden; der letzte Schritt schreibt in das tatsächliche Ziel. Lädt die Fragmente von der Festplatte, lädt sie bei Änderungen neu und führt den Kompilierfehler jedes einzelnen.

| Funktion | Beschreibung |
|---|---|
| `explicit PasadaEfectos(Backend::IRenderBackend & backend)` | Konstruiert den Durchlauf auf dem gegebenen Grafik-Backend, ohne shader-Verwaltung, ohne Texturverwaltung und ohne erzeugte Targets. |
| `~PasadaEfectos()` | Standarddestruktor; gibt die noch im Besitz befindlichen Targets und Texturen frei. |
| `void setGestorShaders(GestorShaders * gestor)` | Weist den Shader-Manager zu, in dem die Effekt-Fragmente registriert und kompiliert werden (nicht besitzender Zeiger). |
| `void setTextureManager(TextureManager * texturas)` | Weist den Textur-Manager zu, der zum Laden der Parameter vom Typ Textur verwendet wird (nicht besitzender Zeiger). |
| `void revisarArchivos(EfectosPantalla & estado)` | Prüft höchstens alle 500 ms Änderungsdatum und Existenz jedes bereits gelesenen Fragments; hat es sich geändert, wird es neu geladen und die Fehlermarkierung seiner Effekte in `estado` entfernt. |
| `static bool hayQueDibujar(const EfectosPantalla & estado,const std::vector<EfectoResuelto> & componentes)` | Gibt `true` zurück, wenn aufgelöste Komponenteneffekte oder aus Skripten eingeschaltete aktive Effekte vorhanden sind. |
| `bool preparar(int ancho,int alto)` | Erstellt das Szenenbild mit Tiefe oder ändert seine Größe, bindet es als Zeichenziel und legt den Viewport fest. Gibt `false` zurück, wenn die Größe ungültig ist, kein Shader-Manager vorhanden ist, das Backend nicht verfügbar ist oder die Farbtextur nicht erstellt werden konnte. |
| `void aplicar(EfectosPantalla & estado,const std::vector<EfectoResuelto> & componentes,RenderTarget * destino,int ancho,int alto)` | Stellt die Kette aus den Komponenteneffekten und den aktiven Effekten von `estado` zusammen (wobei nicht kompilierende als fehlgeschlagen markiert werden) und zeichnet jeden Schritt mit einem Vollbild-Dreieck und den Engine-Uniforms (`uEscena`, `uResolucion`, `uTiempo`, `uIntensidad`, `uTiempoEfecto`, `uParametros`) sowie den benannten Uniforms. Der letzte Schritt schreibt in `destino` oder in das Fenster; ohne Effekte kopiert sie die Szene mit `efecto_paso`. Deaktiviert Tiefe und Mischung und stellt sie wieder her. |
| `std::string errorDe(const std::string & archivo) const` | Gibt die Meldung des letzten Lade- oder Kompilierungsfehlschlags des Fragments dieses Pfads zurück oder eine leere Zeichenkette, wenn es kompiliert oder nicht versucht wurde. |
| `void destruir()` | Gibt das Szenenbild, die Zwischenbilder und die Parametertexturen frei und lässt den Shader-Manager die Programme der geladenen Fragments vergessen. Muss bei aktivem Grafikkontext aufgerufen werden. |
| `RenderTarget * imagenEscena() const` | Gibt das `RenderTarget` zurück, in das die Szene nach `preparar` gezeichnet wurde, oder `nullptr`, wenn es noch nicht existiert. |
| `Archivo * archivo(const std::string & ruta)` | Gibt den Eintrag des Fragments dieses Pfads zurück; existiert er nicht, erzeugt sie ihn mit dem Programm `efecto_archivo:<ruta>` und lädt ihn. Gibt `nullptr` zurück, wenn keine shader-Verwaltung vorhanden ist oder der Pfad leer ist. |
| `TextureGL * textura(const std::string & ruta)` | Gibt die GPU-Textur eines Parameters vom Typ Textur zurück und lädt sie beim ersten Mal über den Textur-Manager; leert den Cache, wenn sich die Version des Managers geändert hat. Gibt `nullptr` zurück, wenn der Pfad leer ist, kein Manager vorhanden ist oder das Laden fehlgeschlagen ist (Fehler werden gemerkt). |
| `bool cargar(Archivo & archivo)` | Aktualisiert Datum und Existenz des Fragments, vergisst sein vorheriges Programm und registriert es, wenn die Datei gelesen werden kann, im shader-Manager zusammen mit dem Vertex-shader für Effekte. Gibt `false` zurück und speichert den Fehler, wenn die Datei nicht existiert. |

#### `struct Rendering::PasadaEfectos::Archivo`

Dem Durchlauf bekanntes Effektfragment: Pfad auf der Festplatte, Name des im shader-Manager registrierten Programms, Änderungsdatum, ob es existiert, ob die Kompilierung fehlgeschlagen ist, und die Fehlermeldung.

### [`Rendering/Efectos/PasadaEfectos.cpp`](../../FunshiEngineGL/src/Rendering/Efectos/PasadaEfectos.cpp)

#### `struct Rendering::PasadaEfectos::Paso`

Zeichenbereiter Schritt der Effektkette: shader-Programm, Intensität, Zeit des Effekts, Zeiger auf die vier Parameter und bei Komponenteneffekten die Liste der benannten Uniforms.

### [`Rendering/Efectos/PlantillaEfecto.h`](../../FunshiEngineGL/src/Rendering/Efectos/PlantillaEfecto.h)

#### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `std::string plantillaEfecto()` | Gibt den GLSL-Code eines neuen Effekts zurück: bindet `efecto_comun` ein, deklariert ein Farb-Uniform `uTinte` und eines für die Vignette und mischt das Originalbild mit dem verarbeiteten gemäß `uIntensidad`. |
| `std::string nombreArchivoEfecto(const std::string & nombre)` | Wandelt einen Namen in einen gültigen Effekt-Dateinamen um: schneidet Leerzeichen ab, entfernt eine Erweiterung `.frag` oder `.glsl`, behält nur Buchstaben, Ziffern, `_` und `-` (Leerzeichen werden zu `_`) und hängt `.frag` an. Gibt eine leere Zeichenkette zurück, wenn kein signifikantes Zeichen übrig bleibt. |
| `std::vector<std::uint8_t> patronPruebaEfecto(int ancho,int alto)` | Erzeugt die RGBA-Pixel eines Testbildes von `ancho` mal `alto`: horizontaler Verlauf mit 32-Pixel-Schachbrett und drei Kreisen in Rot, Grün und Blau. |

### [`Rendering/Efectos/PlantillaEfecto.cpp`](../../FunshiEngineGL/src/Rendering/Efectos/PlantillaEfecto.cpp)

#### `struct Rendering::patronPruebaEfecto::Circulo`

Lokale Struktur von `patronPruebaEfecto`, die einen Kreis des Testmusters beschreibt: Mittelpunkt und Radius in normalisierten Koordinaten und RGB-Farbe.

### [`Rendering/Efectos/ReflexionUniforms.h`](../../FunshiEngineGL/src/Rendering/Efectos/ReflexionUniforms.h)

#### `struct Rendering::UniformEfecto`

Aus dem Quelltext gelesene eigene Uniform eines Effektfragments: Name und Typ von `ParametroEfecto` (Gleitkomma, vec2, vec3, vec4, Farbe oder Textur).

#### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `std::vector<UniformEfecto> reflejarUniforms(const std::string & fuente)` | Analysiert die GLSL-Quelle Zeile für Zeile, ignoriert Kommentare und gibt die einzeln deklarierten Uniforms vom Typ `float`, `vec2`, `vec3`, `vec4` und `sampler2D` ohne Wiederholungen zurück, ausgenommen die von der Engine gesetzten; ein `vec4` mit `color` in seinem Kommentar wird als Farbe markiert. |
| `bool sincronizarParametros(const std::vector<UniformEfecto> & uniforms,std::vector<funshi::escena::ParametroEfecto> & parametros)` | Baut `parametros` in der Reihenfolge von `uniforms` neu auf, wobei die Werte der nach Name und Typ übereinstimmenden erhalten und die neuen mit 0 initialisiert werden (Farben mit Weiß). Gibt `true` zurück, wenn sich die Liste geändert hat. |

### [`Rendering/Efectos/ReflexionUniforms.cpp`](../../FunshiEngineGL/src/Rendering/Efectos/ReflexionUniforms.cpp)

#### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `bool esIdentificador(const std::string & s)` | Gibt an, ob die Zeichenkette ein gültiger GLSL-Bezeichner ist: nicht leer, beginnt mit einem Buchstaben oder `_` und enthält nur Buchstaben, Ziffern oder `_`. |

### [`Rendering/Efectos/ResolucionEfectos.h`](../../FunshiEngineGL/src/Rendering/Efectos/ResolucionEfectos.h)

#### `struct Rendering::FuenteEfecto`

Eingabe der Auflösung von Komponenteneffekten: Daten der Komponente `EfectoPantalla`, Weltmatrix des Objekts und Zeiger auf seinen Spielzustand (Gewicht, ob das Gewicht initialisiert ist, und sichtbare Zeit), die gelesen und aktualisiert werden.

#### `struct Rendering::EfectoResuelto`

Komponenteneffekt, der im Frame gezeichnet wird: Pfad des Fragments, endgültige Intensität, sichtbare Zeit, Zeiger auf seine benannten Uniforms, Reihenfolge und Priorität.

#### `struct Rendering::VistaEfectos`

Ansichtsdaten zur Auflösung von Effekten: Position der Kamera, Name des zeichnenden Kameraobjekts, ob es die Editoransicht ist (die nur Effekte mit Vorschau anzeigt), und Zeitdelta.

#### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `float distanciaZona(const funshi::escena::EfectoPantalla & datos,const glm::mat4 & mundo,const glm::vec3 & punto)` | Berechnet den Abstand in Welteinheiten von `punto` zur Zone des Effekts (Box oder Kugel der Größe `tamano`, transformiert durch `mundo`); gibt 0 zurück, wenn der Punkt innerhalb liegt, und `1e30`, wenn die Matrix nicht invertierbar ist. |
| `float pesoObjetivo(const funshi::escena::EfectoPantalla & datos,const glm::mat4 & mundo,const VistaEfectos & vista)` | Gibt das Zielgewicht (0 bis 1) des Effekts für die Ansicht vor Überblendungen zurück: im Zonenmodus 1 innerhalb und außerhalb gemäß `distanciaMezcla` abnehmend; im Kameramodus 1, wenn keine Kamera benannt ist oder die zeichnende benannt ist. |
| `std::vector<EfectoResuelto> resolverEfectos(std::vector<FuenteEfecto> & fuentes,const VistaEfectos & vista)` | Aktualisiert das Gewicht jeder Quelle in Richtung ihres Ziels gemäß den Ein- und Ausblendzeiten und ihrer sichtbaren Zeit und gibt die Kette der sichtbaren Effekte zurück: ein Effekt pro Shader (es gewinnt die höchste Priorität und danach die höchste Intensität), sortiert nach `orden`, absteigender Priorität und Auftreten. |

### [`Rendering/Efectos/ResolucionEfectos.cpp`](../../FunshiEngineGL/src/Rendering/Efectos/ResolucionEfectos.cpp)

#### `struct Rendering::resolverEfectos::Candidato`

Lokale Struktur von `resolverEfectos`, die einen aufgelösten Effekt und den Index seiner Quelle speichert, der zum Auflösen von Gleichständen in der Reihenfolge dient.

#### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `float positivo(float v)` | Gibt den Wert zurück, wenn er endlich und positiv ist, andernfalls 0. |

### [`Rendering/Efectos/VistaPreviaEfecto.h`](../../FunshiEngineGL/src/Rendering/Efectos/VistaPreviaEfecto.h)

#### `class Rendering::VistaPreviaEfecto`

Vorschau der Effektwerkstatt: kompiliert ein Fragment mit einem eigenen shader-Manager und wendet es auf ein Testmuster oder ein Bild des Projekts in einem eigenen `RenderTarget` an, dessen Textur die Oberfläche anzeigt.

| Funktion | Beschreibung |
|---|---|
| `explicit VistaPreviaEfecto(Backend::IRenderBackend & backend)` | Konstruiert die Vorschau auf dem gegebenen Backend und erzeugt ihre eigene `GestorShaders`. |
| `~VistaPreviaEfecto()` | Standarddestruktor; gibt den Shader-Manager, das Target und die besessenen Texturen frei. |
| `std::string compilar(const std::string & fuente)` | Registriert den Quelltext mit dem Effekt-Vertex-Shader unter dem Programm `taller:vista` und kompiliert ihn. Gibt eine leere Zeichenkette zurück, wenn er kompiliert, andernfalls die Fehlermeldung. |
| `bool compilado() const` | Gibt `true` zurück, wenn die letzte Kompilierung erfolgreich war. |
| `bool fijarImagen(const std::string & ruta,TextureManager * texturas)` | Legt das Quellbild fest, indem `ruta` aus dem Texturmanager geladen und auf die GPU hochgeladen wird; mit leerem Pfad wird zum Testmuster zurückgekehrt. Gibt `false` zurück, wenn das Laden fehlschlägt oder bei nicht leerem Pfad der Manager fehlt. |
| `void * dibujar(int ancho,int alto,const Valores & valores,TextureManager * texturas)` | Zeichnet den kompilierten Effekt in ein Target der angeforderten Größe über das Quellbild, wobei die Engine-Uniforms und die benannten Uniforms gesetzt werden (die Parametertexturen werden einmal pro Pfad geladen), und stellt den Grafikzustand wieder her. Gibt die Texturkennung für ImGui zurück oder `nullptr`, wenn kein gültiger Shader vorhanden ist, die Größe ungültig ist oder das Target nicht erstellt werden konnte. |
| `void destruir()` | Gibt das eigene Testmuster, das Bild, die Parametertexturen und das Target frei, macht den Shader-Manager ungültig und markiert als nicht kompiliert. Muss bei aktivem Grafikkontext aufgerufen werden. |
| `void asegurarPatron()` | Erzeugt die Textur des Testmusters von 256x256, falls noch keine Ursprungstextur existiert und das Backend verfügbar ist. |

#### `struct Rendering::VistaPreviaEfecto::Valores`

Werte, mit denen die Vorschau gezeichnet wird: Intensität, Zeit, vier Parameter und optionaler Zeiger auf die benannten Uniforms.

## Rendering/Escena

Rendern der 3D- und 2D-Szene des Editors und des Spiels. `SceneRenderer` orchestriert jeden Frame (Himmel, Raster, Schatten, Objekte, Sprites, Tilemaps, Terrains, Partikel, 3D-Canvas, Markierungen, Auswahlhervorhebung und Kameravorschauen), gestützt auf CPU-Module für Culling nach Frustum, Distanz und Größe, Hi-Z-Occlusion, Sortierung und Gruppierung von Zeichenaufrufen, kombinierte statische Batches und Render-to-Texture-Ziele.

### [`Rendering/Escena/DescarteObjetos.h`](../../FunshiEngineGL/src/Rendering/Escena/DescarteObjetos.h)

#### `struct Rendering::Frustum`

Sechs normalisierte Ebenen der Kamera (links, rechts, unten, oben, nah und fern), extrahiert aus Projektion mal Ansicht, mit nach innen gerichteter Normale.

| Funktion | Beschreibung |
|---|---|
| `static Frustum desdeMatriz(const glm::mat4 & proyeccionPorVista)` | Extrahiert die sechs Ebenen des Frustums aus der Matrix Projektion mal View (Methode von Gribb und Hartmann) und normalisiert sie. |
| `bool cajaVisible(const glm::vec3 & minimo,const glm::vec3 & maximo) const` | Gibt an, ob die Weltbox das Kameravolumen berührt, indem die innerste Ecke gegen jede Ebene getestet wird; ist konservativ und kann eine große Box nahe einer Ecke als sichtbar einstufen. |

#### `struct Rendering::ReglasDescarte`

Culling-Regeln eines Durchlaufs: ob nach Frustum und nach Entfernung verworfen wird, die maximale Entfernung (0 oder weniger ohne Limit) und die minimale Größe in Bildschirmpixeln (0 ohne Minimum, nur bei Perspektive).

#### `class Rendering::DescarteObjetos`

Culling von Objekten eines Durchlaufs anhand ihrer Boxen in der Welt, ohne GPU-Zugriff: verwirft sie, weil sie außerhalb des Frustums liegen, weiter entfernt sind als die maximale Entfernung oder weniger Pixel als das Minimum einnehmen, und berechnet den Bildschirmanteil zur Wahl der Detailstufe.

| Funktion | Beschreibung |
|---|---|
| `DescarteObjetos(const glm::mat4 & vista,const glm::mat4 & proyeccion,int altoPx,const ReglasDescarte & reglas)` | Konstruiert den Culler: extrahiert das Frustum aus Projektion mal Ansicht, die Kameraposition aus der Inversen der Ansicht, ob die Projektion perspektivisch ist, und die Skalierungen zur Umrechnung von Größen in Pixel und in Bildschirmanteil mit der Höhe `altoPx`. |
| `bool descartar(const glm::vec3 & minimo,const glm::vec3 & maximo,MotivoDescarte & motivo) const` | Gibt `true` zurück, wenn das Objekt mit dieser Box nicht gezeichnet wird, und hinterlegt den Grund in `motivo`: außerhalb des Frustums, Abstand zum nächstgelegenen Punkt größer oder gleich dem Maximum oder projizierter Durchmesser kleiner als das Minimum in Pixeln. |
| `const glm::vec3 & camara() const` | Gibt die Position der Kamera in der Welt zurück. |
| `float fraccionPantalla(const glm::vec3 & minimo,const glm::vec3 & maximo) const` | Gibt den Anteil der Bildschirmhöhe zurück, den der Durchmesser der die Box umschließenden Kugel einnimmt; bei orthografischer Projektion hängt er nicht vom Abstand ab. |

#### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `void cajaEnMundo(const glm::mat4 & modelo,const glm::vec3 & minimoLocal,const glm::vec3 & maximoLocal,glm::vec3 & minimo,glm::vec3 & maximo)` | Berechnet die achsenparallele Box in der Welt aus einer durch `modelo` transformierten lokalen Box, indem der Mittelpunkt transformiert und die Hälfte mit dem Absolutwert der Matrix erweitert wird (Arvo-Methode). |
| `float distanciaMasLejana(const glm::vec3 & punto,const glm::vec3 & minimo,const glm::vec3 & maximo)` | Gibt den Abstand von `punto` zur am weitesten entfernten Ecke der Box zurück. |

### [`Rendering/Escena/LoteEstatico.h`](../../FunshiEngineGL/src/Rendering/Escena/LoteEstatico.h)

#### `struct Rendering::PiezaLoteEstatico`

Statisches Sub-Mesh als Kandidat für die Zusammenfassung in einem Batch, unabhängig von OpenGL: Ursprungsindex des Aufrufers, Objekt, Mesh und Indexbereich, Material und seine Signatur, Modellmatrix, Mittelpunkt in der Welt, Fernentfernung und Render-Priorität.

#### `struct Rendering::ClaveLoteEstatico`

Gruppierungsschlüssel eines statischen Batches: XZ-Zelle, Materialsignatur, Render-Priorität, Flags der Vertex-Attribute und Partitionsnummer innerhalb der Gruppe.

| Funktion | Beschreibung |
|---|---|
| `bool operator ==(const ClaveLoteEstatico & o) const` | Vergleicht zwei Schlüssel Feld für Feld. |

#### `struct Rendering::HashClaveLoteEstatico`

Hash-Funktor von `ClaveLoteEstatico` für ungeordnete Container.

| Funktion | Beschreibung |
|---|---|
| `std::size_t operator ()(const ClaveLoteEstatico & k) const` | Gibt den FNV-1a-Hash aller Felder des Schlüssels zurück. |

#### `struct Rendering::LoteEstaticoHorneado`

Zeichenbereiter statischer Batch: zusammengeführtes Mesh im Weltraum, Index des repräsentativen Teils, Anzahl unterschiedlicher Objekte und Fernentfernung (-1, wenn ein Teil sie nicht festlegt).

#### `class Rendering::CacheLotesEstaticos`

Cache der pro Szene gebackenen statischen Batches. Gruppiert die Teile nach Zelle, Material, Priorität und Attributen, teilt die Gruppen, die `kMaxVerticesLote` überschreiten, verwendet die Meshes wieder, solange sich ihr Fingerabdruck nicht ändert, und benachrichtigt den Aufrufer, wenn er ein Mesh verwirft, damit dieser seine GPU-Kopie freigibt.

| Funktion | Beschreibung |
|---|---|
| `Resultado construir(const std::vector<PiezaLoteEstatico> & piezas,const std::function<void (std::uint64_t)> & alDescartarMalla=nullptr)` | Gruppiert die Teile, unterteilt jede Gruppe in Blöcke, die das Vertex-Maximum einhalten, verwendet das Mesh jedes Blocks aus zwei oder mehr Teilen wieder oder backt es neu und verdrängt Einträge, die länger als 120 Bilder nicht verwendet wurden, wobei für jedes verworfene Mesh `alDescartarMalla` mit dessen ID aufgerufen wird. Gibt die Batches und die nicht gruppierten Teile zurück. |
| `void limpiar(const std::function<void (std::uint64_t)> & alDescartarMalla=nullptr)` | Leert den Cache und ruft dabei `alDescartarMalla`, sofern übergeben, mit der id jedes gespeicherten Meshes auf. |
| `std::size_t cantidadEnCache() const` | Gibt die Anzahl der im Cache gespeicherten Batches zurück. |
| `std::size_t bytesEnCache() const` | Gibt die Bytes der Geometrie der zwischengespeicherten Batches zurück, wie sie auf die GPU hochgeladen werden: Positionen, Normalen, UVs, zweiter UV-Satz, Tangenten, Bitangenten und Indizes. |

#### `struct Rendering::CacheLotesEstaticos::Resultado`

Ergebnis von `construir`: zu zeichnende Batches, Ursprungsindizes der Teile, die einzeln gezeichnet werden, und Anzahlen der neu aufgebauten und wiederverwendeten Batches.

#### `struct Rendering::CacheLotesEstaticos::Entrada`

Cache-Eintrag: Fingerabdruck der Teile, gebackenes Mesh und letzter Verwendungsframe.

#### `class Rendering::CacheLotesPorVista`

Caches statischer Batches pro Ansicht: Der Hauptdurchlauf und die Vorschau jeder Kamera haben jeweils einen eigenen, weil jede Ansicht mit ihrer Kamera aussortiert und andere Teile sieht, sodass zwei Ansichten derselben Zelle und desselben Materials den Batch nicht in jedem Frame neu backen. Der zusätzliche Speicher ist die gebackene Geometrie jeder lebenden Vorschau.

| Funktion | Beschreibung |
|---|---|
| `CacheLotesEstaticos & vista(IdVista id)` | Gibt den Cache der Ansicht zurück (`nullptr` ist der Hauptdurchlauf; eine Vorschau wird durch das Objekt ihrer Kamera bestimmt) und legt ihn beim ersten Mal an. Die Referenz bleibt gültig, solange die Ansicht nicht verdrängt wird. |
| `void conservarVistas(const std::vector<IdVista> & vivas,const std::function<void (std::uint64_t)> & alDescartarMalla=nullptr)` | Verdrängt die Caches der Vorschauen, die nicht in `vivas` stehen (die Kamera wurde gelöscht, zeichnet nicht mehr oder es gibt keine Editor-Oberfläche), und ruft `alDescartarMalla` mit der ID jedes verworfenen Meshes auf. Der Cache des Hauptdurchlaufs wird nicht verdrängt. |
| `void limpiar(const std::function<void (std::uint64_t)> & alDescartarMalla=nullptr)` | Leert alle Caches einschließlich des Hauptdurchlaufs und meldet jedes verworfene Mesh. |
| `std::size_t cantidadVistasPrevias() const` | Gibt die Anzahl der Vorschauen mit Cache zurück, ohne den Hauptdurchlauf. |
| `std::size_t cantidadEnCache() const` | Gibt die Anzahl der gespeicherten Batches über alle Ansichten zurück. |
| `std::size_t bytesEnCache() const` | Gibt die Bytes der zwischengespeicherten Geometrie über alle Ansichten zurück. |

#### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `std::shared_ptr<Mesh> hornearLoteEstatico(const std::vector<PiezaLoteEstatico> & piezas,const std::string & nombreSubMalla)` | Erstellt aus den Teilen ein kombiniertes Mesh im Weltraum: transformiert Vertices, Normalen und Tangenten mit der Matrix jedes Teils, kehrt die Reihenfolge der Dreiecke um, wenn die Determinante negativ ist, lässt Teile ohne Normalen oder mit ungültigen Indizes aus und erstellt ein Submesh mit `nombreSubMalla`. |
| `std::uint64_t huellaPiezasLote(const std::vector<PiezaLoteEstatico> & piezas)` | Gibt einen FNV-1a-Fingerabdruck der Zusammensetzung der Gruppe zurück: Anzahl, Objekte, Meshes, Indexbereiche, Materialsignaturen und Matrizen (mit -0 auf 0 normalisiert). |

### [`Rendering/Escena/LoteEstatico.cpp`](../../FunshiEngineGL/src/Rendering/Escena/LoteEstatico.cpp)

#### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `void mezclarBytes(std::uint64_t & h,const void * data,std::size_t len)` | Mischt `len` Bytes in den 64-Bit-FNV-1a-Hash `h`. |
| `template<typename T> void mezclarPod(std::uint64_t & h,const T & v)` | Mischt die Bytes eines trivialen Werts in den FNV-1a-Hash `h`. |
| `bool mat3Finita(const glm::mat3 & m)` | Gibt an, ob die neun Elemente der Matrix endlich sind. |
| `std::uint8_t flagsDeMalla(const Mesh * m)` | Gibt die Attributflags des Meshs zurück: Bit 0 UVs, Bit 1 Tangenten und Bit 2 vollständiger zweiter UV-Satz; 0, wenn das Mesh null ist. |
| `int celdaCoord(float v)` | Gibt den Zellindex der Koordinate zurück, indem durch `kTamCelda` (24 Einheiten) geteilt und abgerundet wird. |

### [`Rendering/Escena/OclusionHiZ.h`](../../FunshiEngineGL/src/Rendering/Escena/OclusionHiZ.h)

#### `class Rendering::OclusionHiZ`

Hi-Z-Okklusion des Hauptdurchlaufs. Reduziert nach den opaken Objekten die Tiefe der Szene auf ein kleines Bild und fordert dessen asynchrones Auslesen von der GPU an; wenn es eintrifft, baut er eine `PiramideProfundidad` auf und verwirft verdeckte Objekte, solange die Kamera der bei der Aufnahme ähnlich bleibt.

| Funktion | Beschreibung |
|---|---|
| `explicit OclusionHiZ(Backend::IRenderBackend & backend)` | Konstruiert die Okklusion auf dem gegebenen Backend, ohne Aufnahmen und ohne Pyramide. |
| `~OclusionHiZ()` | Standarddestruktor: gibt das reduzierte Ziel und den Reduktions-Shader frei. |
| `OclusionHiZ(const OclusionHiZ &) = delete` | Gelöschter Kopierkonstruktor: `OclusionHiZ` kann nicht kopiert werden. |
| `OclusionHiZ & operator =(const OclusionHiZ &) = delete` | Gelöschter Kopierzuweisungsoperator: `OclusionHiZ` kann nicht kopiert werden. |
| `void empezarPasada(const glm::mat4 & vista,const glm::mat4 & proyeccion)` | Speichert die aktuelle Kamera, holt die abgeschlossene Auslesung aus dem Backend ab, falls sie zu einer laufenden Aufnahme gehört, baut damit die Pyramide neu auf und aktiviert das Verwerfen nur, wenn die Pyramide gültig ist und die Kamera der der Aufnahme ähnelt. |
| `void capturar(GestorShaders & shaders,RenderTarget & destino,int ancho,int alto)` | Reduziert die Tiefe des Ziels mit dem shader `hiz_reducir` auf ein Bild von bis zu 256 px Breite, startet dessen asynchrones Auslesen und bindet das Ziel erneut mit seinem Viewport und Tiefentest. Tut nichts, wenn kein asynchrones Lesen, keine lesbare Tiefe oder kein shader vorhanden ist oder bereits drei Lesevorgänge laufen. |
| `bool tapada(const glm::vec3 & minimo,const glm::vec3 & maximo) const` | Gibt an, ob die Box laut Pyramide verdeckt ist; gibt nur `true` zurück, solange das Culling aktiv ist. |
| `bool activa() const` | Gibt an, ob das Okklusions-Culling im aktuellen Durchlauf aktiv ist. |
| `void terminarPasada()` | Deaktiviert das Occlusion Culling am Ende des Durchlaufs. |
| `void invalidar()` | Verwirft die Pyramide und die laufenden Lesevorgänge und deaktiviert das Culling, etwa bei einer neuen Szene oder einem Kameraschnitt. |
| `static bool camaraParecida(const glm::mat4 & vistaA,const glm::mat4 & proyA,const glm::mat4 & vistaB,const glm::mat4 & proyB)` | Gibt an, ob zwei Kameras dieselbe Projektion, Positionen mit weniger als 1 Einheit Abstand und Richtungen mit weniger als 10 Grad Abweichung haben. |

#### `struct Rendering::OclusionHiZ::Captura`

Laufender Tiefen-Lesevorgang: Kennung der Kopie im Backend sowie Ansicht und Projektion, mit denen aufgenommen wurde.

### [`Rendering/Escena/OrdenDibujo.h`](../../FunshiEngineGL/src/Rendering/Escena/OrdenDibujo.h)

#### `struct Rendering::ClaveDibujo`

Daten eines sichtbaren Meshes zum Sortieren: ob es transparent ist, Entfernung der Kamera zum Mittelpunkt seiner Box, Identität des Materials der ersten Region und Index in der Hierarchie zum Auflösen von Gleichständen.

#### `struct Rendering::ClaveInstancia`

Daten eines sichtbaren Meshes für das Instancing: ob es gruppiert werden kann, das Mesh, die Materialsignatur, ob seine Matrix gespiegelt ist, und die Detailstufe.

#### `struct Rendering::TramoDibujo`

Abschnitt aufeinanderfolgender Zeichnungen einer Folge: Startposition und Anzahl.

#### `struct Rendering::ClaveSprite`

Daten eines bereits sortierten Sprites, die die Sprites eines instanzierten Zeichenaufrufs teilen: Texturpfad (null oder leer für Flächenfarbe), Nächster-Nachbar-Filter, UV-Bereich und Tönung.

#### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `void ordenarDibujos(std::vector<ClaveDibujo> & claves)` | Sortiert die Zeichenvorgänge des Frames: zuerst die opaken nach Entfernungsabschnitt, Material und von vorne nach hinten; am Ende die transparenten von hinten nach vorne, bei Gleichstand nach Index. |
| `void mezclarFirmaMaterial(std::size_t & firma,const IMaterial & material)` | Mischt in `firma` die Werte, mit denen ein Material gezeichnet wird: Farben, Glanz, UV-Skalierung und -Versatz, Pfade von Maps und Shadern, Doppelseitigkeit, Transparenzmodus und Alpha-Cutout-Schwellenwert. |
| `void mezclarFirma(std::size_t & firma,std::size_t valor)` | Kombiniert `valor` in `firma` mit der Hash-Mischung im Stil von `hash_combine`. |
| `void mezclarFirma(std::size_t & firma,const float * valores,int cantidad)` | Kombiniert in `firma` die Bits jedes der `cantidad` floats. |
| `std::vector<std::vector<std::size_t>> agruparInstancias(const std::vector<ClaveInstancia> & claves)` | Gruppiert die Kandidaten-Meshes mit demselben Mesh, derselben Signatur, Spiegelung und Detailstufe. Gibt die Gruppen als Positionen in `claves` in der Reihenfolge ihres ersten Mitglieds zurück; die Nichtkandidaten bleiben in eigenen Gruppen. |
| `std::vector<TramoDibujo> agruparSpritesContiguos(const std::vector<ClaveSprite> & claves)` | Teilt die Sprite-Folge in Abschnitte aufeinanderfolgender Sprites mit gleichem Texturpfad, Filter, Bereich und Tönung, ohne umzuordnen: Die Abschnitte decken die Folge der Reihe nach ab, sodass das Zeichnen jedes Abschnitts in einem Aufruf dasselbe in derselben Reihenfolge rastert. |
| `std::vector<TramoDibujo> agruparTramosIguales(const std::vector<int> & clases)` | Teilt eine Folge von Klassen in aufeinanderfolgende Abschnitte derselben Klasse, ohne umzuordnen; das Terrain nutzt dies mit dem Indexbereich jedes Knotens. |

### [`Rendering/Escena/OrdenDibujo.cpp`](../../FunshiEngineGL/src/Rendering/Escena/OrdenDibujo.cpp)

#### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `int tramo(float distancia)` | Gibt die Distanzstufe zurück: 0 bis 1 Einheit und danach eine pro Zweierpotenz. |
| `bool mismaRuta(const char * a,const char * b)` | Gibt an, ob zwei Texturpfade gleich sind; ein Null- und ein leerer Pfad gelten als gleich (Flächenfarbe). |
| `bool spritesCompatibles(const ClaveSprite & a,const ClaveSprite & b)` | Gibt an, ob zwei Sprites in denselben Zeichenaufruf passen: gleicher Pfad, Filter, Bereich und Tönung mit exakten Werten. |

### [`Rendering/Escena/PiramideProfundidad.h`](../../FunshiEngineGL/src/Rendering/Escena/PiramideProfundidad.h)

#### `class Rendering::PiramideProfundidad`

Tiefenpyramide auf der CPU für Hi-Z-Okklusion: Stufen halber Größe, in denen jedes Pixel die entfernteste Tiefe seines Blocks speichert. Eine Box ist verdeckt, wenn ihr nächstgelegener Punkt hinter dem Maximum der Pixel liegt, die sie abdeckt.

| Funktion | Beschreibung |
|---|---|
| `void fijar(std::vector<float> nivel0,int ancho,int alto,const glm::mat4 & vistaProyeccion)` | Übernimmt Stufe 0 der Fenstertiefen und die View-Projection ihres Durchlaufs und baut die Stufen auf, indem 2x2-Blöcke auf ihr Maximum reduziert werden, bis 1x1. Lässt die Pyramide ungültig, wenn die Abmessungen nicht zu den Daten passen. |
| `void invalidar()` | Löscht alle Ebenen; die Pyramide wird ungültig. |
| `bool valida() const` | Gibt an, ob die Pyramide Ebenen hat. |
| `const glm::mat4 & vistaProyeccion() const` | Gibt die View-Projection-Matrix des Durchlaufs zurück, der die Tiefe erzeugt hat. |
| `int ancho() const` | Gibt die Breite von Stufe 0 zurück oder 0, wenn sie ungültig ist. |
| `int alto() const` | Gibt die Höhe von Stufe 0 zurück oder 0, wenn sie ungültig ist. |
| `bool tapada(const glm::vec3 & minimo,const glm::vec3 & maximo) const` | Projiziert die acht Ecken der Box, wählt die Ebene, auf der sie höchstens 4x4 Pixel bedeckt, und gibt `true` zurück, wenn ihre nächstgelegene Tiefe größer als die maximale dieser Pixel ist. Gibt `false` zurück, wenn sie ungültig ist, die Box die Kameraebene schneidet oder außerhalb des Bildschirms liegt. |
| `static void empacar(float profundidad,std::uint8_t rgba[4])` | Kodiert eine Tiefe in [0, 1] aufgerundet in 24 Bit RGB, mit Alpha 255. |
| `static float desempacar(const std::uint8_t rgba[4])` | Dekodiert die in den RGB-Kanälen gespeicherte 24-Bit-Tiefe. |
| `float maximoEn(int nivel,int x0,int y0,int x1,int y1) const` | Gibt die maximale Tiefe des auf seine Grenzen zugeschnittenen Pixelrechtecks der angegebenen Ebene zurück. |

### [`Rendering/Escena/ProyeccionCamara.h`](../../FunshiEngineGL/src/Rendering/Escena/ProyeccionCamara.h)

#### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `inline bool esOrtografica(const float p[16])` | Gibt an, ob die Projektionsmatrix in Spaltenreihenfolge orthografisch ist (Element 11 gleich 0). |
| `inline float nearDesdeProyeccion(const float p[16])` | Gibt die Entfernung zur nahen Clippingebene einer perspektivischen Projektion zurück, berechnet mit den Elementen 10 und 14; gibt bei orthografischer Projektion 0 zurück und 0.01, wenn die Matrix keinen positiven endlichen Wert liefert. |

### [`Rendering/Escena/RenderTarget.h`](../../FunshiEngineGL/src/Rendering/Escena/RenderTarget.h)

#### `class RenderTarget`

RAII-Wrapper für ein Render-to-Texture-Ziel des Backends (ein FBO in OpenGL) mit Farb- und Tiefentexturen. Verwendet von den Kameravorschauen, der Hervorhebung und der Hi-Z-Okklusion. Die verwendete Größe entspricht der Texturgröße, außer bei `resizeReservando`, das die Texturen größer lässt und in das Teilrechteck (0, 0, Breite, Höhe) zeichnet; das Szenenpanel verwendet es während des Viewport-Übergangs.

| Funktion | Beschreibung |
|---|---|
| `void destroy()` | Zerstört das Ziel im Backend, falls vorhanden, und lässt die Handles ungültig sowie die verwendete Größe und die Texturgröße auf 0. |
| `void crear(int anchoTexturas,int altoTexturas)` | Zerstört das aktuelle Ziel, erstellt eines mit Texturen von `anchoTexturas` mal `altoTexturas` und übernimmt dessen Farb- und Tiefentexturen; schlägt die Erstellung fehl, bleibt es leer. |
| `explicit RenderTarget(Rendering::Backend::IRenderBackend & backend)` | Konstruiert ein leeres Ziel, das dem Backend zugeordnet ist, mit dem es seine Ressourcen erzeugt. |
| `~RenderTarget()` | Destruktor: zerstört das Ziel im Backend. |
| `RenderTarget(const RenderTarget &) = delete` | Gelöschter Kopierkonstruktor: `RenderTarget` kann nicht kopiert werden. |
| `RenderTarget & operator =(const RenderTarget &) = delete` | Gelöschter Kopierzuweisungsoperator: `RenderTarget` kann nicht kopiert werden. |
| `void resize(int w,int h)` | Lässt das Ziel mit Texturen genau der angegebenen Größe und holt seine Farb- und Tiefentexturen: Es wird neu erstellt, wenn die verwendete Größe oder die Texturgröße abweicht. Tut nichts, wenn die Größe nicht positiv ist oder bereits genau so ist; schlägt die Erstellung fehl, bleibt es leer. |
| `void resizeReservando(int w,int h,int reservaAncho,int reservaAlto)` | Setzt die verwendete Größe auf `w` mal `h`, ohne das Ziel neu zu erstellen, solange seine Texturen ausreichen; andernfalls erstellt es sie mit `max(w, reservaAncho)` mal `max(h, reservaAlto)` neu. Gezeichnet wird in das Rechteck (0, 0, `w`, `h`), angezeigt mit den UV aus `getUvMaxU` und `getUvMaxV`. Tut nichts, wenn die Größe nicht positiv ist; schlägt die Erstellung fehl, bleibt es leer. |
| `void bind()` | Bindet das Ziel als Zeichen-Framebuffer, falls es existiert. |
| `void unbind()` | Bindet den Standard-Framebuffer des Fensters erneut. |
| `Rendering::Backend::Handle getTargetHandle() const` | Gibt das Handle des Ziels im Backend zurück. |
| `Rendering::Backend::Handle getColorTexture() const` | Gibt das Handle der Farbtextur zurück. |
| `Rendering::Backend::Handle getDepthTexture() const` | Gibt das Handle der Tiefentextur zurück oder `kInvalidHandle`, wenn das Backend sie nicht bereitstellt. |
| `int getWidth() const` | Gibt die verwendete Breite in Pixeln zurück. |
| `int getHeight() const` | Gibt die verwendete Höhe in Pixeln zurück. |
| `int getAllocatedWidth() const` | Gibt die Texturbreite in Pixeln zurück; sie entspricht der verwendeten Breite außer bei `resizeReservando`. |
| `int getAllocatedHeight() const` | Gibt die Texturhöhe in Pixeln zurück; sie entspricht der verwendeten Höhe außer bei `resizeReservando`. |
| `float getUvMaxU() const` | Gibt die U-Koordinate zurück, an der die verwendete Breite endet (verwendete Breite geteilt durch die Texturbreite), oder 1, wenn es keine Texturen gibt. |
| `float getUvMaxV() const` | Gibt die V-Koordinate zurück, an der die verwendete Höhe endet (verwendete Höhe geteilt durch die Texturhöhe), oder 1, wenn es keine Texturen gibt. |

### [`Rendering/Escena/ResaltadoSeleccion.h`](../../FunshiEngineGL/src/Rendering/Escena/ResaltadoSeleccion.h)

#### `struct ResaltadoSeleccion::Parametros`

Aufgelöste Parameter des Auswahlrands: Farbe, Breiten von Kern und Abfall, Stärke, Periode und Alpha der Linie des verdeckten Teils und Radius in Pixeln, den die Distanz-shader durchlaufen.

#### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `Parametros resolver(const Apariencia * apariencia,float escalaInterfaz)` | Gibt die Parameter der Hervorhebung zurück: effektive Hervorhebungsfarbe des Profils (oder die Standardfarbe, wenn es null ist) und mit der auf [0.5, 4] begrenzten Oberflächenskalierung skalierte Breiten (1, wenn sie nicht endlich ist), mit auf [1, 20] begrenztem Radius. |
| `float alfaHalo(float distancia,const Parametros & p)` | Gibt das Alpha des Rands in der gegebenen Entfernung in Pixeln zurück: 1 innerhalb des Kerns und mit `smoothstep` bis 0 am Ende des Abfalls fallend; 0 für negative oder nicht endliche Entfernungen. |
| `float alfaOculto(float distancia,float x,float y,const Parametros & p)` | Gibt das Alpha der gestrichelten Linie des verdeckten Teils am Pixel (`x`, `y`) zurück: `alfaOculto` in der Hälfte jeder diagonalen Periode innerhalb der Stärke und andernfalls 0. |
| `float distanciaVista(float profundidad,float p10,float p14,bool ortografica)` | Wandelt eine Z-Buffer-Tiefe in [0, 1] mithilfe der Elemente 10 und 14 der Projektion in einen positiven View-Abstand um, perspektivisch oder orthografisch; gibt 0 zurück, wenn der Nenner null ist. |
| `float margen(float distancia)` | Gibt die Tiefentoleranz zurück, ab der ein Fragment als sichtbar gilt: 0.2 % der Entfernung mit einem Minimum von 0.01. |
| `bool esVisible(float distanciaObjeto,float distanciaEscena)` | Gibt an, ob das Fragment des Objekts vor dem in der Szene Sichtbaren liegt, mit dem Tiefenspielraum für diesen Abstand. |

### [`Rendering/Escena/ResaltadoSeleccion.cpp`](../../FunshiEngineGL/src/Rendering/Escena/ResaltadoSeleccion.cpp)

#### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `float acotar(float v,float minimo,float maximo)` | Gibt den auf [`minimo`, `maximo`] begrenzten Wert zurück. |
| `float smoothstep(float a,float b,float x)` | Gibt die kubische Smooth-Interpolation von `x` zwischen `a` und `b` zurück; wenn `b <= a`, wird eine Stufe bei `a` zurückgegeben. |

### [`Rendering/Escena/SceneRenderer.h`](../../FunshiEngineGL/src/Rendering/Escena/SceneRenderer.h)

#### `class SceneRenderer`

Render-Durchlauf der Szene, der die `GameObject` nur als Daten über einen `FrameContext` verwendet. Besitzt den `MeshRenderer` und die Renderer für Gitter, Schatten, Sprites, Tilemaps, Terrains, Partikel, 3D-Canvas und Impostoren, den Cache statischer Batches, die Hi-Z-Okklusion, die Bildschirmeffekte sowie die Ziele für Vorschauen und Hervorhebung und greift ausschließlich über `IRenderBackend` auf die GPU zu.

| Funktion | Beschreibung |
|---|---|
| `explicit SceneRenderer(Rendering::Backend::IRenderBackend & backend)` | Konstruiert den Renderer auf dem injizierten Backend: erzeugt den `MeshRenderer` und den Effektdurchlauf und weist allen internen Renderern das Backend zu. |
| `~SceneRenderer()` | Standarddestruktor: gibt die besessenen Renderer und Ziele frei. |
| `void setTextureManager(TextureManager * textureManager)` | Injiziert den Manager für gemeinsam genutzte Texturen in den `MeshRenderer`, die Renderer für Sprites, Tilemaps, Terrains, Partikel und 3D-Canvas sowie in den Effektdurchlauf. |
| `void setResolvedorMateriales(IResolutorMateriales * resolvedor)` | Injiziert in den `MeshRenderer` den Resolver, der das Material jeder Region eines Meshes bestimmt. |
| `void setGestorShaders(Rendering::GestorShaders * gestorShaders)` | Speichert den Shader-Manager und verteilt ihn an den Effektdurchlauf, den `MeshRenderer`, die Impostoren, den globalen Linien-Renderer und die Renderer für Sprites, Tilemaps, Terrains, Partikel und 3D-Canvas. |
| `Rendering::TerrenoRenderer & getTerrenoRenderer()` | Gibt den internen `TerrenoRenderer` zurück, den das Pinselwerkzeug verwendet, um den geänderten Bereich hochzuladen und den Pinselring zu zeichnen. |
| `void render(const FrameContext & ctx,GameObject * activeCameraObject,CameraComponent * camara)` | Rendert den Frame aus der aktiven Kamera: Bereitet die Schatten vor, zeichnet die Vorschauen, sammelt die Hervorhebung und löst die Bildschirmeffekte auf und zeichnet anschließend den Hauptdurchlauf in das Ziel des Panels oder in das Fenster, wobei ein eigenes Ziel verwendet wird, wenn Effekte, Hervorhebung oder Occlusion vorhanden sind. Bringt der Kontext eine Reserve für das Panelziel mit, reserviert es mit `resizeReservando` und zeichnet in das Teilrechteck der angeforderten Größe. |
| `const std::vector<std::unique_ptr<RenderTarget>> & viewportTargets() const` | Gibt die Renderziele der im letzten Frame erzeugten Kameravorschauen zurück; leer, wenn der Frame keine Editoroberfläche hat. |
| `const std::vector<GameObject * > & viewportObjects() const` | Gibt die Kameraobjekte zurück, die jede Vorschau erzeugt haben, in derselben Reihenfolge wie `viewportTargets()`. |
| `const Rendering::CacheLotesPorVista & lotesEstaticos() const` | Gibt die Caches des statischen Batches des Hauptdurchlaufs und jeder Vorschau zurück. |
| `void limpiarCachesEscena()` | Gibt die an die aktuelle Szene gebundenen GPU-Caches frei (statische Batches, Impostoren, Meshes von Tilemaps und des `MeshRenderer`, Partikel, Canvas und Terrains), ohne Shader oder gemeinsam genutzte Texturen zu verwerfen. |
| `void purgarTexturasExpiradas()` | Fordert den `MeshRenderer` auf, abgelaufene gemeinsam genutzte Texturen freizugeben. |
| `void destruir()` | Gibt bei aktivem Grafikkontext alle GPU-Ressourcen des Renderers frei: Batches, Impostoren, Raster, Effekte, Cubemap und Würfel der Skybox, Sprites, Partikel, Canvas, Tilemaps, Terrains, den Shader des Linien-Renderers sowie die Ziele und Programme der Hervorhebung. |
| `static void colorFondo(const FrameContext & ctx,float out[3])` | Schreibt die Löschfarbe des Frames in `out`: die des Kontexts, falls dieser eine mitbringt, oder den effektiven Hintergrund des Erscheinungsprofils (Schwarz, wenn auch kein Profil vorhanden ist). |
| `void dibujarViewportsPrevios(const FrameContext & ctx)` | Zeichnet für jede Kamera mit aktiver Vorschau die Szene in ein Ziel von 400x250, wobei das des vorherigen Frames für dasselbe Objekt wiederverwendet wird, und ersetzt die Listen der Ziele und Objekte. Tut nichts, wenn das Backend nicht verfügbar ist. Ohne Editoroberfläche (`hayInterfazEditor` falsch) verknüpft sie jede Kamera mit Vorschau mit ihrem Objekt, zeichnet aber nichts, erstellt keine Ziele und lässt die Listen leer. Am Ende verdrängt sie die Caches statischer Batches der Vorschauen, die in diesem Frame nicht gezeichnet wurden. |
| `void dibujarEscena(const FrameContext & ctx,const float view[16],const float projection[16],GameObject * camaraOjo,int viewportAncho,int viewportAlto,bool esPasadaPrincipal)` | Zeichnet die Szene mit der angegebenen View und Projektion: konfiguriert den Linien-Renderer und den Horizont, zeichnet den Himmel (außerhalb von 2D) und das Raster, setzt Nebel und Lichter und zeichnet Objekte, Terrains, Tilemaps, Sprites (gegebenenfalls im Mesh-Modus), Partikel, 3D-Canvas und im Hauptdurchlauf die Achsenführung. Die Objekte verwenden den Cache statischer Batches der Ansicht: den des Hauptdurchlaufs oder den der Vorschaukamera. |
| `void prepararLucesFrame(const FrameContext & ctx)` | Übergibt dem `MeshRenderer` die Lichter des Frames und das globale Umgebungslicht. |
| `void prepararSombras(const FrameContext & ctx,CameraComponent * camara)` | Erstellt den Eintrag von `PasadaSombras` mit den Lichtern und ihren Besitzern, den Objekten, den Terrains (außerhalb von 2D), der Framebuffer-Größe sowie Position und Blickrichtung der Kamera und führt den Durchlauf aus, der die Tiefenmaps des Frames erzeugt. |
| `void dibujarGameObjectsConOjo(const FrameContext & ctx,GameObject * camaraOjo,const float view[16],const float projection[16],int anchoPx,int altoPx)` | Zeichnet die Meshes der Objekte unter Anwendung der Verwerfungsregeln von `ConfigRendimiento`, Cluster-Culling, Hi-Z-Verdeckung, Zeichenreihenfolge, Instancing, statischen Batches und Impostoren gemäß der Konfiguration; danach werden die Debug-Markierungen und zuletzt die Vordergrund- und Overlay-Ebenen mit der Vordergrundprojektion nach dem Leeren der Tiefe gezeichnet. Mit aktivierter Sortierung, Instanzierung oder Batches löst sie das Material jedes Bereichs jedes sichtbaren Meshes nur einmal auf und verwendet es für Sortierung, Instanzierung, Batch und Zeichnen. |
| `void dibujarObjectConOjo(const FrameContext & ctx,GameObject * object,GameObject * camaraOjo,const float view[16],const float projection[16],bool mallas=true,bool marcadores=true)` | Verarbeitet ein aktives Objekt: ist `mallas` wahr, wird sein Mesh aufgelöst, verworfen oder an den Impostor bzw. an die Liste ausstehender Objekte seiner Ebene übergeben oder direkt mit der gewählten Detailstufe gezeichnet; ist `marcadores` wahr, werden die Licht- und Kameramarkierungen und der sichtbare Collider gezeichnet. |
| `bool cajaMalla(const Mesh * malla,const float modelo[16],glm::vec3 & minimo,glm::vec3 & maximo)` | Berechnet die Weltbox des Meshes mit der gegebenen Matrix und speichert die lokale Box pro Mesh anhand seiner Vertexanzahl und Geometrierevision im Cache. Gibt `false` zurück, wenn das Mesh null ist, Knochen hat oder seine Grenzen nicht berechnet werden können. |
| `bool descartarMalla(const FrameContext & ctx,GameObject * object,const glm::vec3 & minimo,const glm::vec3 & maximo)` | Gibt an, ob das Objekt mit dieser Box aufgrund von Frustum, Abstand, Größe oder Verdeckung nicht gezeichnet wird, und registriert den Grund in den Statistiken. Das ausgewählte Objekt wird nie verworfen. |
| `void dibujarCanvas3D(const FrameContext & ctx,const float view[16],const float projection[16],GameObject * camaraOjo,int viewportAncho,int viewportAlto,bool esPasadaPrincipal)` | Zeichnet die Canvas im Kameramodus (nur aus ihrer Kamera oder in der Editoransicht) und im Weltmodus, sortiert vom entferntesten zum nächstgelegenen; im Hauptdurchlauf des Editors wird der Umriss des ausgewählten Canvas und des ausgewählten Elements hinzugefügt. |
| `void dibujarParticulas(const FrameContext & ctx,const float view[16],const float projection[16])` | Zeichnet die Partikel des Szenensystems, falls es existiert und Partikel hat. |
| `void dibujarSprites(const FrameContext & ctx,const float view[16],const float projection[16])` | Sammelt die aktiven Objekte mit `SpriteRenderer`, sortiert sie stabil nach dem Z ihrer Weltmatrix (von hinten nach vorne) und zeichnet jedes Sprite mit seiner Textur, Tönung, Größe, seinem UV-Rechteck (invertiert bei horizontaler Spiegelung) und Filter. Zeichnet sie in Abschnitten aufeinanderfolgender Sprites mit gleicher Textur, Filter, Bereich und Tönung (`agruparSpritesContiguos`), jeden Abschnitt mit `SpriteRenderer::dibujarLote`, ohne die Reihenfolge zu ändern. |
| `void dibujarTilemaps(const FrameContext & ctx,const float view[16],const float projection[16])` | Sammelt die aktiven Objekte mit `Tilemap` und gebackenem Mesh, sortiert sie stabil nach dem Z ihrer Weltmatrix und zeichnet jedes Mesh mit dem Bild seines Tilesets. |
| `void dibujarTerrenos(const FrameContext & ctx,const float view[16],const float projection[16])` | Startet den Frame des `TerrenoRenderer` und zeichnet jede aktive Komponente `Terreno` mit Daten unter Verwendung der Weltmatrix ihres Objekts und der Lichtumgebung des `MeshRenderer`. |
| `bool recogerResaltado(const FrameContext & ctx)` | Sammelt die Meshes (mit ihren Knochen, wenn eine Pose vorliegt), Sprites und Tilemaps des ausgewählten Objekts und seiner aktiven Nachkommen. Gibt `true` zurück, wenn etwas hervorzuheben ist; `false`, wenn keine Auswahl besteht, keine Debug-Visualisierungen angezeigt werden oder die Shader fehlgeschlagen sind. |
| `std::vector<Rendering::EfectoResuelto> resolverEfectosComponentes(const FrameContext & ctx,GameObject * camaraObjeto,CameraComponent * camara)` | Sammelt die `EfectoPantalla`-Komponenten der aktiven Objekte mit ihrer Weltmatrix und löst sie für die zeichnende Kamera auf, wobei ihre Gewichte und Überblendungen aktualisiert werden. Gibt die Liste der aufgelösten Effekte zurück, leer, wenn keine Kamera oder keine Effekte vorhanden sind. |
| `void dibujarResaltado(const FrameContext & ctx,const float view[16],const float projection[16],RenderTarget & destino,int ancho,int alto)` | Zeichnet den Auswahlrand über `destino` in drei Schritten: Silhouette in einer mit der Szenentiefe verglichenen Maske (sichtbar und verdeckt), Abstand zur Maske in einem separaten Durchlauf und Komposition des Rands mit Alpha. Markiert die Hervorhebung als fehlgeschlagen, wenn ihre Shader nicht abgerufen werden können. |
| `bool dibujarVentanaConResaltado(const FrameContext & ctx,GameObject * activeCameraObject,CameraComponent * camara)` | Zeichnet den Hauptdurchlauf in ein eigenes Ziel in Fenstergröße, wendet die Hervorhebung an und kopiert das Ergebnis mit dem Shader `copia_pantalla` in das Fenster. Gibt `false` zurück, wenn kein Shader-Manager, keine gültige Größe, kein Kopier-Shader oder kein Ziel vorhanden ist. |
| `void dibujarMarcadorLuz(GameObject * object,const Apariencia * apariencia)` | Zeichnet ein Drahtgitter-Oktaeder mit Radius 0.5 an der Position des Objekts, mit der Lichtmarkierungsfarbe des Profils oder dem Standardgelb. |
| `void dibujarMarcadorCamara(const FrameContext & ctx,GameObject * object)` | Zeichnet als Drahtgitter das Frustum der Kamera des Objekts (Pyramidenstumpf bei Perspektive oder Box bei orthografischer Projektion) mit dem Seitenverhältnis des Ziels oder von ImGui und der Kameramarkierungsfarbe des Profils oder dem Standard-Cyan. |
| `void dibujarCielo(const FrameContext & ctx,const float view[16],const float projection[16],const float camaraMundo[3])` | Zeichnet den Szenenhintergrund ohne Tiefenschreiben: die Cubemap der ersten sichtbaren `Skybox`, wenn sie alle sechs Flächen hat und gezeichnet werden kann, andernfalls den prozeduralen Verlaufshimmel mit einem bildschirmfüllenden Dreieck und den effektiven Parametern des Profils. Tut ohne Erscheinungsprofil nichts. |
| `bool dibujarSkyboxCubemap(const Skybox * skybox,const float view[16],const float projection[16])` | Zeichnet die Cubemap der `Skybox` in einen auf die Kamera zentrierten Würfel (View ohne Translation, Tiefenvergleich kleiner-gleich und ohne Tiefenschreiben) und lädt sie neu, wenn sich der Schlüssel aus Pfaden und Daten ändert, was höchstens einmal pro Sekunde geprüft wird. Gibt `false` zurück, wenn eine Fläche fehlt, die Cubemap nicht geladen werden konnte oder Shader oder Mesh fehlen. |
| `bool cargarCubemap(const std::string rutas[6])` | Dekodiert die sechs Seiten mit stb_image als RGBA und erzeugt die Cubemap-Textur mit Mipmaps. Gibt `false` zurück und meldet über `stderr`, wenn eine Seite nicht gelesen werden kann, sie nicht quadratisch sind oder nicht dieselbe Größe haben oder wenn das Backend die Textur nicht erzeugt. |
| `void dibujarGuiaEje(const FrameContext & ctx,const float camaraMundo[3])` | Zeichnet die Führungsgerade der aktiven Achse über dem ausgewählten Objekt, in globalen oder lokalen Koordinaten, bis zum Horizont mit der Ausblendung des Rasters und der an den Kontrast zum Raster oder Hintergrund angepassten Achsenfarbe. |
| `void dibujarGrillaEditor(const FrameContext & ctx,const float camaraMundo[3],const float projection[16])` | Ist das Raster aktiviert, wird im 2D-Modus das 2D-Raster oder das des ersten Objekts mit Komponente `Grid` gezeichnet. |
| `void dibujarGrilla2D(const FrameContext & ctx,const float camaraMundo[3],const float projection[16])` | Zeichnet ein Raster in der XY-Ebene, das die orthografische Ansicht abdeckt, mit einer Schrittweite, die in Faktoren von 5 wächst, um die Dichte zu begrenzen, Hauptlinien alle 5 und farbigen X- und Y-Achsen, mit Grautönen je nach Helligkeit des Hintergrunds. |
| `void dibujarGrilla(const FrameContext & ctx,GameObject * object,const float camaraMundo[3])` | Zeichnet das unendliche Raster der Komponente `Grid` des Objekts mit dessen Weltmatrix, der effektiven Farbe des Profils und der Ausblendung des aktuellen Radius. Tut nichts, wenn das Raster nicht sichtbar ist oder das Profil fehlt. |
| `static float radioDifuminado(const FrameContext & ctx)` | Gibt den Weichzeichnungsradius des Bodens aus dem Erscheinungsprofil zurück (oder ohne Profil den Standardwert), begrenzt durch `Difuminado::desdeRadio`. |
| `bool colorReferenciaGuia(const FrameContext & ctx,float out[3]) const` | Schreibt in `out` die Farbe, gegen die der Kontrast der Achsenführung gemessen wird: die effektive Farbe des ersten Rasters, wenn es sichtbar ist, oder die Hintergrundfarbe. Gibt `false` zurück, wenn kein Erscheinungsprofil vorhanden ist oder `out` null ist. |
| `bool oclusionPedida() const` | Gibt an, ob die Okklusion in der Leistungskonfiguration aktiviert ist und das Backend asynchrones Lesen unterstützt. |

#### `struct SceneRenderer::FrameContext`

Szenendaten für einen Render-Frame, nur während `render` gültig: Objektliste, Erscheinungsbildprofil, `AssetManager`, Zeitdelta, Auswahl, Lichter und deren Besitzer, Größe des Framebuffers und optionales Ziel des Panels, Achsenführung, 2D-Modus, Partikelsystem, Szeneneigenschaften, Hintergrundfarbe, Spielkamera, Ansichtsflags des Editors, Gitter und Mesh-Modus, Oberflächenskalierung sowie ob es eine Editoroberfläche gibt, die die Kameravorschauen anzeigt. Optional enthält er die Registry, der die Liste gehört: Mit ihr durchlaufen die Durchgänge für Terrains, Tilemaps, Sprites und 3D-Canvas deren Ansichten pro Typ statt der ganzen Liste.

#### `struct SceneRenderer::MallaPendiente`

Gesammeltes sichtbares Mesh zum späteren Zeichnen: Objekt, Mesh, Modellmatrix, Fern- und Mittelpunktentfernung, Mittelpunkt in der Welt und Detailstufe.

#### `struct SceneRenderer::CajaCacheMalla`

Zwischengespeicherte lokale Box eines Meshes zusammen mit der Vertexanzahl und der Geometrierevision, mit der sie berechnet wurde.

#### `struct SceneRenderer::MallaResaltada`

Hervorzuhebendes Mesh: Mesh, Modellmatrix und optionale Knochenmatrizen mit ihrer Anzahl.

#### `struct SceneRenderer::SpriteResaltado`

Hervorzuhebender Sprite mit seiner Modellmatrix.

#### `struct SceneRenderer::TilemapResaltado`

Hervorzuhebende Tilemap mit ihrer Modellmatrix und dem Pfad ihres Tilesets.

### [`Rendering/Escena/SceneRenderer.cpp`](../../FunshiEngineGL/src/Rendering/Escena/SceneRenderer.cpp)

#### `struct SceneRenderer::render::PasadaEscena`

Lokaler Guard von `render`, der einen Szenendurchlauf in den globalen Statistiken öffnet und die Zeichenzeit misst, solange er besteht, und den Durchlauf beim Verlassen auf jedem Weg schließt.

| Funktion | Beschreibung |
|---|---|
| `PasadaEscena()` | Öffnet einen Szenendurchlauf in `Estadisticas::global()` und startet die Zeichen-Stoppuhr. |
| `~PasadaEscena()` | Schließt den Szenendurchlauf in den globalen Statistiken; die Stoppuhr addiert die vergangene Zeichenzeit. |

#### `struct SceneRenderer::render::FinFrameCanvas`

Lokaler Guard von `render`, der beim Verlassen `finFrame()` des 3D-Canvas-Renderers aufruft, um die Batches der im Frame nicht gezeichneten Canvas freizugeben.

| Funktion | Beschreibung |
|---|---|
| `~FinFrameCanvas()` | Ruft `finFrame()` des referenzierten `CanvasRenderer3D` auf. |

### [`Rendering/Escena/SceneRendererCanvas.cpp`](../../FunshiEngineGL/src/Rendering/Escena/SceneRendererCanvas.cpp)

#### `struct SceneRenderer::dibujarCanvas3D::Visible`

Im Durchlauf sichtbarer Canvas: Objekt, Ebene, in die gezeichnet wird, und Entfernung seines Mittelpunkts zum Auge.

#### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `void agregarRect(LineBuilder & builder,const PlanoCanvas & plano,float x,float y,float w,float h,const glm::vec3 & ojo,const float color[4])` | Fügt dem Linien-Builder den geschlossenen Umriss des gegebenen Rechtecks in der Ebene des Canvas hinzu, mit leicht zum Auge hin versetzten Ecken. |

### [`Rendering/Escena/SceneRendererDetalle.h`](../../FunshiEngineGL/src/Rendering/Escena/SceneRendererDetalle.h)

#### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `static std::int64_t mtimeSegundos(const std::string & ruta)` | Gibt das Datum der letzten Änderung der Datei als Zählerstand der Dateisystemuhr seit deren Epoche zurück oder 0, wenn sie nicht existiert oder nicht abgefragt werden kann. |

### [`Rendering/Escena/SceneRendererObjetos.cpp`](../../FunshiEngineGL/src/Rendering/Escena/SceneRendererObjetos.cpp)

#### `struct SceneRenderer::dibujarSprites::Entrada`

Zu zeichnender Sprite mit seiner Sortier-Z und seiner Weltmatrix.

#### `struct SceneRenderer::dibujarTilemaps::Entrada`

Zu zeichnende Tilemap mit ihrer Weltmatrix, ihrer Sortier-Z und dem Pfad ihres Tilesets.

#### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `bool objetoEstaticoElegibleParaLote(GameObject * obj,const Mesh * malla)` | Gibt an, ob das Objekt in einen statischen Batch kombiniert werden kann: nicht leeres Mesh mit Normalen, ohne Knochen oder veränderte Geometrie und mit bis zu `kMaxTriangulosPieza` Dreiecken, ohne Animatoren, ohne Rigid Body mit Masse und ohne Skripte an ihm oder seinen Vorfahren. |

### [`Rendering/Escena/SceneRendererResaltado.cpp`](../../FunshiEngineGL/src/Rendering/Escena/SceneRendererResaltado.cpp)

#### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `bool esParteDeLaSeleccion(GameObject * objeto,GameObject * seleccionado)` | Gibt an, ob das Objekt das ausgewählte ist oder von ihm abstammt, wobei bis zu 1024 Elternebenen durchlaufen werden. |

## Rendering/Estadisticas

Leistungszähler der Engine pro Frame. `Estadisticas` akkumuliert Draw-Calls, Dreiecke, nach Grund verworfene Objekte, Batches, Impostoren, Cluster, Shadow-Maps sowie Zeichen- und Physikzeiten, schließt jeden Frame ab und führt einen gleitenden Durchschnitt, den das Overlay des Viewports und der Befehl `stats` des Steuerkanals lesen.

### [`Rendering/Estadisticas/EstadisticasCuadro.h`](../../FunshiEngineGL/src/Rendering/Estadisticas/EstadisticasCuadro.h)

#### `enum Rendering::MotivoDescarte`

Grund, aus dem ein Objekt nicht gezeichnet wurde: `Frustum`, `Distancia`, `Tamano` oder `Oclusion`; `Cantidad` ist die Anzahl der Gründe.

#### `struct Rendering::EstadisticasFisica`

Zustand der Physiksimulation in einem Frame: aktive und schlafende Körper, Paare der Broadphase und ob das Maximum an Teilschritten erreicht wurde.

#### `struct Rendering::EstadisticasCuadro`

Zähler eines Frames: Draw-Calls und Dreiecke der Szene und anderer Ansichten, gezeichnete und nach Grund verworfene Objekte, Instanzen, statische Batches, Impostoren, Cluster, Schattendurchläufe (gezeichnet und wiederverwendet), CPU-Zeiten für Zeichnen, Physik und Frame in Millisekunden und der Zustand der Physik.

| Funktion | Beschreibung |
|---|---|
| `std::uint32_t totalDescartados() const` | Gibt die Summe der aus allen Gründen verworfenen Objekte zurück. |

#### `class Rendering::Estadisticas`

Globaler Akkumulator der Render-Statistiken. Summiert die Zähler des laufenden Frames vom Hauptthread aus, speichert ihn beim Abschluss als letzten Frame und in einem Ringverlauf von `kVentana` (60) Frames zur Berechnung von Mittelwerten und bewahrt die Fähigkeiten des Grafikkontexts.

| Funktion | Beschreibung |
|---|---|
| `static Estadisticas & global()` | Gibt die einzige Instanz von `Estadisticas` zurück, die bei der ersten Verwendung erstellt wird. |
| `void cerrarCuadro(float msCuadro)` | Schließt das laufende Bild mit seiner Dauer `msCuadro` ab: speichert es als letztes Bild und im Verlauf, erhöht die Gesamtzahl und beginnt ein leeres Bild, das den Physikzustand beibehält; schließt außerdem jeden offenen Szenendurchlauf. |
| `void registrarDibujo(std::uint64_t triangulos)` | Zählt einen Draw-Call mit seinen Dreiecken: Innerhalb eines Szenendurchlaufs wird er zu den Szenenzählern addiert, außerhalb zu denen anderer Ansichten. |
| `void abrirPasadaEscena()` | Öffnet einen (verschachtelbaren) Szenendurchlauf: Die registrierten Zeichenvorgänge zählen für die Szene. |
| `void cerrarPasadaEscena()` | Schließt einen offenen Szenendurchlauf; fällt nicht unter null. |
| `bool enPasadaEscena() const` | Gibt an, ob mindestens ein Szenendurchlauf offen ist. |
| `void registrarObjetoDibujado(std::uint32_t n=1)` | Addiert `n` gezeichnete Objekte zum laufenden Frame. |
| `void registrarDescarte(MotivoDescarte motivo)` | Addiert ein aus dem angegebenen Grund verworfenes Objekt; ignoriert Werte außerhalb des Bereichs. |
| `void registrarInstancias(std::uint32_t n)` | Addiert `n` gezeichnete Instanzen zum laufenden Frame. |
| `void registrarLoteEstatico(std::uint32_t objetosAgrupados)` | Zählt einen gezeichneten statischen Batch und addiert die darin gruppierten Objekte. |
| `void registrarImpostores(std::uint32_t dibujados,std::uint32_t horneados=0)` | Addiert die im laufenden Frame gezeichneten und gebackenen Impostoren. |
| `void registrarClusteres(std::uint32_t dibujados,std::uint32_t descartados)` | Addiert die im laufenden Frame gezeichneten und verworfenen Cluster großer Meshes. |
| `void registrarMapaSombra()` | Zählt einen gezeichneten Tiefendurchlauf (eine Shadow-Map oder eine Fläche einer Cubemap). |
| `void registrarMapaSombraReutilizado(std::uint32_t pasadas=1)` | Addiert Schattendurchläufe, die nicht gezeichnet wurden, weil die Map des vorherigen Frames wiederverwendet wurde. |
| `void registrarMapaSombraEstaticoReutilizado(std::uint32_t pasadas=1)` | Addiert Schattendurchläufe, in denen die statische Map kopiert und nur die dynamischen Objekte neu gezeichnet wurden. |
| `void sumarMallasEnSombra(std::uint32_t n)` | Addiert `n` in Schattendurchläufen gezeichnete Meshes. |
| `void sumarMsDibujo(float ms)` | Addiert CPU-Millisekunden zur Zeichenzeit des laufenden Frames. |
| `void sumarMsFisica(float ms)` | Addiert CPU-Millisekunden zur Physikzeit des laufenden Frames. |
| `void fijarFisica(const EstadisticasFisica & f)` | Ersetzt den Physikzustand des laufenden Bildes. |
| `void fijarCapacidades(const CapacidadesGrafico & c)` | Speichert die Fähigkeiten des Grafikkontexts; `reiniciar` löscht sie nicht. |
| `const CapacidadesGrafico & capacidades() const` | Gibt die gespeicherten Fähigkeiten des Grafikkontexts zurück. |
| `const EstadisticasCuadro & ultimo() const` | Gibt die Zähler des zuletzt abgeschlossenen Frames zurück. |
| `EstadisticasCuadro promedio() const` | Gibt den Mittelwert der Frames des Verlaufs (bis zu 60) zurück, mit auf die nächste Ganzzahl gerundeten Zählern und dem Physikstatus des letzten Frames; sind keine Frames vorhanden, werden Zähler mit null zurückgegeben. |
| `int cuadrosEnPromedio() const` | Gibt zurück, wie viele Bilder in den aktuellen Durchschnitt eingehen. |
| `std::uint64_t cuadrosTotales() const` | Gibt die Gesamtzahl der seit dem letzten Zurücksetzen abgeschlossenen Bilder zurück. |
| `void reiniciar()` | Setzt alle Zähler, den Verlauf und die Summen auf null zurück, wobei die Fähigkeiten des Grafikkontexts erhalten bleiben. |

#### `class Rendering::CronometroEstadisticas`

Bereichs-Stoppuhr: misst die Zeit zwischen ihrer Konstruktion und ihrer Zerstörung und addiert sie zur Zeichen- oder Physikzeit von `Estadisticas::global()`.

| Funktion | Beschreibung |
|---|---|
| `explicit CronometroEstadisticas(Destino destino)` | Speichert das Ziel und den Startzeitpunkt der Messung. |
| `~CronometroEstadisticas()` | Berechnet die seit der Konstruktion vergangenen Millisekunden und addiert sie zur Zeichen- oder Physikzeit der globalen Statistiken. |
| `CronometroEstadisticas(const CronometroEstadisticas &) = delete` | Gelöschter Kopierkonstruktor: `CronometroEstadisticas` kann nicht kopiert werden. |
| `CronometroEstadisticas & operator =(const CronometroEstadisticas &) = delete` | Gelöschter Kopierzuweisungsoperator: `CronometroEstadisticas` kann nicht kopiert werden. |

#### `enum Rendering::CronometroEstadisticas::Destino`

Zähler, zu dem die gemessene Zeit addiert wird: `Dibujo` oder `Fisica`.

### [`Rendering/Estadisticas/EstadisticasCuadro.cpp`](../../FunshiEngineGL/src/Rendering/Estadisticas/EstadisticasCuadro.cpp)

#### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `std::int64_t ahoraNs()` | Gibt den aktuellen Zeitpunkt der monotonen Uhr (`steady_clock`) in Nanosekunden zurück. |

## Rendering/Lineas

Zeichnen dicker Linien im Editor mit der modernen OpenGL-Pipeline: Jedes Segment wird zu einem Quad aus zwei Dreiecken erweitert, dessen Breite in Pixeln der Shader auflöst. Enthält den CPU-Geometrie-Builder, den GPU-Batch, den Linien-Renderer mit seinem Shader, das unendliche Raster mit radialer Ausblendung und die Achsenführungen der Objekte.

### [`Rendering/Lineas/GrillaRenderer.h`](../../FunshiEngineGL/src/Rendering/Lineas/GrillaRenderer.h)

#### `class GrillaRenderer`

Renderer des Editorgitters: eine unendliche Ebene mit festem Abstand (Nebenlinien jede Einheit und Hauptlinien alle 5), beschnitten auf einen um die Kamera zentrierten Horizontkreis, mit radialer Ausblendung pro Vertex und farbigen X-, Y- und Z-Achsen. Hält einen `LineBuilder` und einen `LineBatch` pro Linienbreite (1, 2 und 3 px) und baut die Geometrie nur neu auf, wenn sich die lokale Kamera, der Radius oder die Farbe ändern.

| Funktion | Beschreibung |
|---|---|
| `explicit GrillaRenderer(Rendering::Backend::IRenderBackend & backend)` | Konstruktor: speichert das injizierte Render-Backend und erzeugt damit die drei Linien-Batches (Neben-, Hauptlinien und Achsen). |
| `~GrillaRenderer()` | Destruktor: verwirft die CPU-Geometrie durch Aufruf von `destruir`; die Batches geben ihre GPU-Ressourcen in ihren eigenen Destruktoren frei. |
| `void dibujar(const float model[16],const float colorGrilla[3],const float camaraMundo[3],const Difuminado & dif)` | Zeichnet das Raster mit der Matrix `model` des Objekts „Grilla“: transformiert die Kamera in den lokalen Raum, begrenzt die Ausblendung, baut die Geometrie nur dann neu auf und lädt sie erneut hoch, wenn sich der Schlüssel (Kamera, Radius, Unterteilungen oder Farbe) geändert hat, und zeichnet die drei Batches mit Breiten von 1, 2 und 3 px bei aktiviertem Blending. Tut nichts, wenn ein Zeiger fehlt oder das Backend nicht verfügbar ist. |
| `void destruir()` | Leert die CPU-Geometrie der drei Breiten und macht den Cache-Schlüssel ungültig, sodass der nächste Aufruf von `dibujar` das Raster neu aufbaut. |
| `void reconstruir(const float color[3],float camX,float camZ,const Difuminado & dif)` | Baut die vollständige Geometrie für die angegebene Farbe, die lokale Kamera und die Weichzeichnung neu auf: Neben- und Hauptlinien innerhalb des Radius in X und in Z, X- und Z-Achse auf der Ebene und ein vertikales Segment der Y-Achse mit dem Alpha, das der Entfernung der Kamera zum Ursprung entspricht. |

### [`Rendering/Lineas/GrillaRenderer.cpp`](../../FunshiEngineGL/src/Rendering/Lineas/GrillaRenderer.cpp)

#### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `void agregarSegmentoRGBA(LineBuilder & out,const float color[3],float ax,float az,float alphaA,float bx,float bz,float alphaB)` | Fügt dem `LineBuilder` ein Gittersegment auf der Ebene Y = 0 zwischen (`ax`, `az`) und (`bx`, `bz`) mit der gegebenen Farbe und einem unterschiedlichen Alpha an jedem Ende hinzu, das der Batch entlang des Segments interpoliert. |
| `void emitirLineaPlano(LineBuilder & out,const float color[3],float fija,float camX,float camZ,bool variaZ,const Difuminado & dif)` | Gibt eine Rasterlinie parallel zu Z (wenn `variaZ`) oder zu X an der Koordinate `fija` aus, beschnitten auf den Kreis mit Radius `dif.fin` um die Kamera und unterteilt in `kSubdivisiones` Abschnitte mit dem Alpha jedes Vertex entsprechend seinem radialen Abstand. Gibt nichts aus, wenn die Linie außerhalb des Kreises liegt. |
| `void colorEjeConContraste(int eje,const float colorGrilla[3],float out[3])` | Schreibt in `out` die RGB-Farbe der angegebenen Achse (X rot, Y grün, Z blau), angepasst an den Kontrast zur effektiven Farbe des Rasters, mithilfe von `GuiaEje::colorEfectivo`. |

### [`Rendering/Lineas/GuiaEje.h`](../../FunshiEngineGL/src/Rendering/Lineas/GuiaEje.h)

#### `struct GuiaEje::Eje`

Gerade einer Achsenführung: Ursprung (Position des Objekts in der Welt) und Einheitsrichtung.

#### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `bool calcularEje(const float matrizGlobal[16],int eje,bool coordenadasGlobales,Eje * out)` | Berechnet in `out` die Gerade der Führung der Achse `eje` aus der globalen Matrix in Column-Major: Der Ursprung ist die Translation, und die Richtung ist die Weltachse im globalen Modus oder die normalisierte Spalte der Achse im lokalen Modus. Gibt `false` zurück, ohne `out` zu ändern, wenn die Achse ungültig ist, die Matrix nicht endliche Werte hat oder die Spalte entartet ist. |
| `void emitir(LineBuilder & out,const Eje & eje,const float camaraMundo[3],const float color[3],const Difuminado & dif)` | Fügt `out` die Achsenführung hinzu, analytisch beschnitten auf die auf die Kamera zentrierte Horizontkugel und die Bodenebene (Y = −0.5), unterteilt in `dif.subdivisiones` Abschnitte mit dem Alpha jedes Vertex entsprechend seinem 3D-Abstand zur Kamera. Gibt nichts aus, wenn die Daten ungültig sind oder die Gerade außerhalb des Horizonts oder unter dem Boden liegt. |
| `void colorEje(int eje,float rgba[4])` | Schreibt in `rgba` die deckende Grundfarbe der Achse: X rot, Y grün, Z blau und Weiß für eine ungültige Achse; tut nichts, wenn `rgba` `nullptr` ist. |
| `void colorEfectivo(int eje,const float referencia[3],float rgba[4])` | Schreibt in `rgba` die Grundfarbe der Achse, angepasst an den Kontrast zur Farbe `referencia` mit `AparienciaUtil::ejeContraste`; ist `referencia` null, bleibt die Grundfarbe erhalten, und ist `rgba` null, geschieht nichts. |

### [`Rendering/Lineas/LineBatch.h`](../../FunshiEngineGL/src/Rendering/Lineas/LineBatch.h)

#### `class LineBatch`

GPU-Seite eines `LineBuilder`: besitzt per RAII ein opakes Handle auf den Linien-Batch des Backends (VAO und VBO in OpenGL 3) und dessen Vertexanzahl. Wird von Gitter, Markierungen und Collidern Frame für Frame wiederverwendet, wobei die Geometrie beim ersten Mal hochgeladen und danach aktualisiert wird, mit einem einzigen Draw-Call pro Durchgang.

| Funktion | Beschreibung |
|---|---|
| `void destroy()` | Zerstört den Batch im Backend, falls er existiert, macht das Handle ungültig und setzt die Anzahl der Vertices auf null. |
| `explicit LineBatch(Rendering::Backend::IRenderBackend & backend)` | Konstruktor: speichert das Backend, mit dem die Ressourcen erzeugt und zerstört werden, ohne bereits eine zu erzeugen. |
| `~LineBatch()` | Destruktor: gibt die GPU-Ressource des Batches frei, falls vorhanden. |
| `LineBatch(const LineBatch &) = delete` | Gelöschter Kopierkonstruktor: `LineBatch` kann nicht kopiert werden. |
| `LineBatch & operator =(const LineBatch &) = delete` | Gelöschter Kopierzuweisungsoperator: `LineBatch` kann nicht kopiert werden. |
| `LineBatch(LineBatch && other)` | Move-Konstruktor: übernimmt das Backend, das Handle und die Vertexanzahl von `other` und lässt `other` ohne Ressource zurück. |
| `LineBatch & operator =(LineBatch && other)` | Verschiebezuweisung: gibt die eigene Ressource frei und übernimmt Backend, Handle und Vertexanzahl von `other`, das danach keine Ressource mehr hat. Gibt `*this` zurück. |
| `void upload(const LineBuilder & builder)` | Erstellt im Backend eine neue Ressource mit den Vertices des Builders, wobei zuvor die vorherige freigegeben wird; ist der Builder leer, geschieht nichts. |
| `void update(const LineBuilder & builder)` | Lädt die Geometrie des Builders erneut in die vorhandene Ressource hoch oder erstellt sie mit `upload`, falls sie noch nicht existiert. Bei einem leeren Builder wird die Vertexanzahl auf 0 gesetzt und die Ressource beibehalten. |
| `bool isUploaded() const` | Gibt an, ob der Batch eine im Backend erstellte Ressource hat. |
| `std::size_t getVertexCount() const` | Gibt die Anzahl der hochgeladenen Vertices zurück. |
| `void draw() const` | Zeichnet den Batch über das Backend als Dreiecke; tut nichts, wenn keine Ressource oder keine Vertices vorhanden sind. |

### [`Rendering/Lineas/LineBuilder.h`](../../FunshiEngineGL/src/Rendering/Lineas/LineBuilder.h)

#### `class LineBuilder`

CPU-Builder für die Geometrie dicker Linien (Gitter, Licht- und Kameramarkierungen, Collider-Wireframes): Jedes Segment wird in sechs Vertices zu je 12 floats mit Anfangs- und Endpunkt, Seite, Fortschritt und RGBA-Farbe umgewandelt, die der shader zu einem Quad erweitert. Hängt weder von OpenGL noch von glm ab, sodass er ohne Fenster getestet werden kann.

| Funktion | Beschreibung |
|---|---|
| `static std::size_t stride()` | Gibt die Größe eines Vertex in Bytes zurück (12 Floats), die als Stride des VAO verwendet wird. |
| `static std::size_t offsetInicio()` | Gibt den Byte-Offset des Anfangspunkts innerhalb des Vertex zurück (0). |
| `static std::size_t offsetFin()` | Gibt den Byte-Offset des Endpunkts innerhalb des Vertex zurück (3 floats). |
| `static std::size_t offsetLado()` | Gibt den Byte-Offset des Seitenattributs innerhalb des Vertex zurück (6 floats). |
| `static std::size_t offsetAvance()` | Gibt den Byte-Offset des Fortschrittsattributs innerhalb des Vertex zurück (7 floats). |
| `static std::size_t offsetColor()` | Gibt den Byte-Offset der RGBA-Farbe innerhalb des Vertex zurück (8 floats). |
| `void limpiar()` | Verwirft die angesammelte Geometrie unter Beibehaltung der reservierten Kapazität. |
| `void agregarSegmento(const float inicio[3],const float fin[3],const float rgba[4])` | Fügt ein Segment mit derselben RGBA-Farbe an beiden Enden hinzu. |
| `void agregarSegmento(const float inicio[3],const float fin[3],const float rgbaInicio[4],const float rgbaFin[4])` | Fügt ein Segment mit einer RGBA-Farbe an jedem Ende hinzu, die das Quad entlang des Segments interpoliert; ignoriert den Aufruf, wenn ein Zeiger null ist. |
| `void agregarPolilinea(const float * puntos,std::size_t cantidad,bool cerrada,const float rgba[4])` | Fügt eine Polylinie aus `cantidad` zusammenhängenden XYZ-Punkten mit einer einheitlichen Farbe hinzu und verbindet den letzten mit dem ersten, wenn `cerrada`; fügt nichts hinzu, wenn weniger als zwei Punkte vorliegen oder ein Zeiger null ist. |
| `void agregarPolilineaVertices(const float * puntosRGBA,std::size_t cantidad,bool cerrada)` | Fügt eine Polylinie mit Farbe pro Vertex aus Punkten mit 7 floats (XYZ und RGBA) hinzu und schließt sie, wenn `cerrada`; fügt nichts hinzu, wenn weniger als zwei Punkte vorliegen oder der Zeiger null ist. |
| `void agregarAristas(const float * vertices,std::size_t cantidad,const int * aristas,std::size_t pares,const float rgba[4])` | Fügt für jedes Indexpaar von `aristas` auf der XYZ-Vertexliste ein Segment mit einer einheitlichen Farbe hinzu; ignoriert negative Indizes oder Indizes außerhalb des Bereichs. |
| `void agregarAristasColoreadas(const float * verticesRGBA,std::size_t cantidad,const int * aristas,std::size_t pares)` | Fügt für jedes Indexpaar von `aristas` auf Vertices mit 7 floats (XYZ und RGBA) ein Segment hinzu, mit der Farbe jedes Vertex an seinem Ende; ignoriert negative Indizes oder Indizes außerhalb des Bereichs. |
| `void agregarCaja(const float centro[3],const float semilado[3],const float rgba[4])` | Fügt die 12 Kanten des Wireframes einer durch `centro` und `semilado` definierten achsenparallelen Box mit einer einheitlichen Farbe hinzu; ignoriert den Aufruf, wenn ein Zeiger null ist. |
| `bool vacio() const` | Gibt an, ob keine akkumulierte Geometrie vorhanden ist. |
| `std::size_t cantidadVertices() const` | Gibt die Anzahl der akkumulierten Vertices zurück (floats geteilt durch 12). |
| `std::size_t cantidadSegmentos() const` | Gibt die Anzahl der akkumulierten Segmente zurück (Vertices geteilt durch 6). |
| `const float * vertices() const` | Gibt einen Zeiger auf die Floats der Vertices zurück oder `nullptr`, wenn keine Geometrie vorhanden ist. |
| `std::size_t bytes() const` | Gibt die Größe der akkumulierten Vertices in Bytes zurück. |
| `void agregarQuad(const float a[3],const float b[3],const float rgbaA[4],const float rgbaB[4])` | Fügt die sechs Vertices der beiden Dreiecke hinzu, die das Segment `a`–`b` abdecken, mit Seite und Fortschritt jedes Vertex und der Farbe des entsprechenden Endpunkts (`rgbaA` bei Fortschritt 0 und `rgbaB` bei Fortschritt 1). |
| `void copiarEndpoint(std::size_t base,const float punto[3])` | Kopiert die drei Komponenten eines XYZ-Punkts ab `base` in die Floats der Vertices. |

### [`Rendering/Lineas/LineRenderer.h`](../../FunshiEngineGL/src/Rendering/Lineas/LineRenderer.h)

#### `class LineRenderer`

Linien-Renderer der Engine mit der modernen Pipeline (VBO/VAO und der shader `linea`): lädt die Matrizen des Durchlaufs, den Viewport, die Breite in Pixeln und den Ausblendhorizont hoch und zeichnet Batches mit Blending. Die Verwender besitzen ihren eigenen `LineBuilder` und `LineBatch`; auf die aktive Instanz wird mit `lineRenderer()` zugegriffen.

| Funktion | Beschreibung |
|---|---|
| `LineRenderer()` | Standardkonstruktor. |
| `~LineRenderer()` | Standarddestruktor. |
| `bool available() const` | Gibt an, ob der Linien-shader geladen ist und der Renderer zeichnen kann. |
| `void setGestorShaders(Rendering::GestorShaders * gestorShaders)` | Weist den Shader-Manager der Engine zu, aus dem das Linienprogramm bezogen wird; ohne Manager zeichnet der Renderer nicht. |
| `void setVista(const float view[16],const float projection[16])` | Speichert die View- und Projektionsmatrizen des Durchlaufs und berechnet die Kameraposition aus der Inversen der View-Matrix; ist eine davon null, wird die Ansicht als ungültig markiert und nicht gezeichnet. |
| `void setViewport(int width,int height)` | Speichert die Größe des Ziel-Framebuffers in Pixeln, die zur Umrechnung der Linienbreite in NDC verwendet wird; nicht positive Werte werden als 0 gespeichert. |
| `void setHorizonteVisual(float inicio,float fin)` | Setzt die Anfangs- und Enddistanzen der distanzabhängigen Ausblendung; sind die Werte nicht endlich oder ist `fin` nicht positiv, werden 0 und 150 verwendet, andernfalls wird `inicio` auf [0, `fin`] begrenzt. |
| `void dibujar(const LineBatch & batch,const float model[16],float anchoPx)` | Zeichnet einen bereits hochgeladenen Batch mit der Breite `anchoPx`, wobei `model` als Objektmatrix verwendet wird oder die Einheitsmatrix, wenn sie null ist, mit während des Zeichnens aktiviertem Blending. Tut nichts, wenn der Batch leer ist oder `preparar` fehlschlägt. |
| `void dibujar(LineBuilder & builder,LineBatch & batch,const float model[16],float anchoPx)` | Initialisiert den Renderer, lädt den Builder unter Wiederverwendung seiner Ressource in den Batch hoch und zeichnet ihn mit `model` und `anchoPx`; tut nichts, wenn der Builder leer ist oder die Initialisierung fehlschlägt. |
| `void reset()` | Gibt den Linien-Shader frei, zum Beispiel beim Neustart des Grafikkontexts. |
| `bool inicializar()` | Holt beim ersten Mal nach dem Initialisieren des Backends den Shader `linea` vom Shader-Manager. Wirft keine Ausnahmen: bei einem Fehler wird dieser in der Diagnose protokolliert und `false` zurückgegeben; gibt `true` zurück, wenn der Shader verfügbar ist. |
| `bool preparar(const float model[16],float anchoPx)` | Aktiviert den Shader und lädt die gemeinsamen Uniforms hoch (Matrizen, Viewport, Breite, nahe Clippingebene, Kameraposition und Horizont). Gibt `false` zurück, wenn kein Shader vorhanden ist, die Ansicht ungültig ist oder der Viewport keine Größe hat. |

#### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `LineRenderer & lineRenderer()` | Gibt den aktiven `LineRenderer` der Engine zurück, eine einzige statische Instanz, die beispielsweise die Kollisionskomponenten verwenden, um ihre Gizmos aus der GUI zu zeichnen. |

## Rendering/LuzHorneada

Vorbereitung von Meshes für gebackene Beleuchtung. Erzeugt mit xatlas einen zweiten überlappungsfreien UV-Koordinatensatz für Lightmaps, berechnet eine Signatur des Quell-Meshes und speichert oder lädt das Ergebnis in einer durch diese Signatur validierten binären Cache-Datei.

### [`Rendering/LuzHorneada/UvLightmap.h`](../../FunshiEngineGL/src/Rendering/LuzHorneada/UvLightmap.h)

#### `struct Rendering::OpcionesUv2`

Optionen zur Erzeugung des zweiten UV-Koordinatensatzes für Lightmaps: Texeldichte pro Welteinheit (`texelesPorUnidad`, standardmäßig 16) und Texelabstand zwischen Inseln (`relleno`, standardmäßig 2).

#### `struct Rendering::ResultadoUv2`

Ergebnis der Erzeugung oder des Ladens der UV2 eines Meshes: Kennzeichen `ok`, das neu aufgebaute Mesh mit in [0, 1] normalisierten `uvs2`, die vorgeschlagene Größe der Lightmap (`ancho`, `alto`) und die `firma` des Ursprungs-Meshes.

#### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `std::uint64_t firmaMalla(const Mesh & malla)` | Berechnet eine 64-Bit-FNV-1a-Signatur des Meshs aus Vertices, Normalen, UVs, Indizes und Bereichen jedes Teil-Meshs. Wird verwendet, um zu prüfen, ob eine zwischengespeicherte UV2-Datei zum aktuellen Mesh gehört. |
| `ResultadoUv2 generarUv2(const Mesh & malla,const OpcionesUv2 & opciones={})` | Wickelt das Mesh mit xatlas ab und gibt eine neu indizierte Kopie mit normalisierten `uvs2`, der Atlasgröße und der Quellsignatur zurück. Gibt ein Ergebnis mit `ok = false` zurück, wenn das Mesh leer ist, nicht aus Dreiecken besteht, Indizes außerhalb des Bereichs hat, Skinning besitzt oder xatlas fehlschlägt. |
| `bool guardarUv2(const std::string & ruta,const ResultadoUv2 & r)` | Schreibt nach `ruta` eine Binärdatei mit Header "FUV2", Version, Signatur, Atlasgröße, den Vektoren des Meshes und seinen Submeshes. Gibt `false` zurück, wenn `r.ok` falsch ist oder das Schreiben fehlschlägt. |
| `bool cargarUv2(const std::string & ruta,std::uint64_t firmaEsperada,ResultadoUv2 & r)` | Liest eine mit `guardarUv2` gespeicherte UV2-Datei und legt sie nur dann in `r` ab, wenn Header, Version und Signatur mit `firmaEsperada` übereinstimmen und die Daten konsistent sind; in allen anderen Fällen wird `false` zurückgegeben, ohne `r` zu verändern. |

### [`Rendering/LuzHorneada/UvLightmap.cpp`](../../FunshiEngineGL/src/Rendering/LuzHorneada/UvLightmap.cpp)

#### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `void mezclar(std::uint64_t & h,const void * datos,std::size_t bytes)` | Wendet den 64-Bit-FNV-1a-Hash auf `bytes` Bytes von `datos` an und aktualisiert den Akkumulator `h`. |
| `template<class T> void mezclarVector(std::uint64_t & h,const std::vector<T> & v)` | Mischt in den Hash `h` die Größe des Vektors und, wenn er nicht leer ist, den binären Inhalt seiner Elemente. |
| `template<class T> void escribirVector(std::ofstream & out,const std::vector<T> & v)` | Schreibt in den Binärstream die Größe des Vektors als 64-Bit-Ganzzahl, gefolgt vom rohen Inhalt seiner Elemente. |
| `template<class T> bool leerVector(std::ifstream & in,std::vector<T> & v)` | Liest aus dem Binärstream eine 64-Bit-Größe und diese Anzahl von Elementen in `v`. Gibt `false` zurück, wenn das Lesen fehlschlägt oder die Größe 2^28 Elemente überschreitet. |

## Rendering/Mallas

Zeichnen von 3D-Meshes auf dem Render-Backend. `MeshRenderer` lädt die Meshes auf die GPU hoch (`MeshGPU`), wendet Materialien, Texturen, Lichter, Nebel und Schatten an und zeichnet mit Instancing, Detailstufen und Culling nach Clustern; außerdem enthält es den Cache benutzerdefinierter Shader pro Material, die Erzeugung von Detailstufen und Clustern mit meshoptimizer sowie die in Atlanten gebackenen Impostoren, die entfernte Meshes ersetzen.

### [`Rendering/Mallas/CacheShadersMaterial.h`](../../FunshiEngineGL/src/Rendering/Mallas/CacheShadersMaterial.h)

#### `class Rendering::CacheShadersMaterial`

Cache benutzerdefinierter GLSL-Programme pro Material, indiziert nach dem Paar aus Vertex- und Fragment-Pfad. Liest die Quelltexte des Projekts, registriert und kompiliert sie in `GestorShaders`, prüft höchstens alle 500 ms auf Änderungen auf der Festplatte, um im laufenden Betrieb neu zu kompilieren, und merkt sich Fehler, um nicht in jedem Frame einen neuen Versuch zu unternehmen; bei jedem Fehlschlag gibt er `nullptr` zurück, damit der Standard-shader verwendet wird.

| Funktion | Beschreibung |
|---|---|
| `void setGestorShaders(GestorShaders * gestor)` | Weist den Shader-Manager zu; ändert er sich, werden die Einträge des Caches geleert. |
| `std::shared_ptr<ShaderProgram> obtener(const std::string & rutaVertex,const std::string & rutaFragment)` | Gibt das Programm für das Pfadpaar zurück, kompiliert es beim ersten Mal (ein leerer Pfad verwendet den entsprechenden Standard-Shader) und kompiliert es neu, wenn sich die Dateien auf der Festplatte geändert haben. Gibt `nullptr` zurück, wenn kein Manager vorhanden ist, beide Pfade leer sind oder das Kompilieren fehlschlug. |
| `std::string ultimoError(const std::string & rutaVertex,const std::string & rutaFragment) const` | Gibt die letzte Fehlermeldung des Pfadpaars zurück oder eine leere Zeichenkette, wenn es kompiliert wurde oder nie versucht wurde. |
| `void limpiar()` | Entfernt die vom Cache registrierten Programme aus dem Shader-Manager und leert die Einträge. |
| `static std::string claveDe(const std::string & rutaVertex,const std::string & rutaFragment)` | Gibt den Cache-Schlüssel zurück, der aus den beiden durch einen Zeilenumbruch getrennten Pfaden besteht. |
| `bool archivoCambio(const std::string & ruta,bool & existia,std::filesystem::file_time_type & mtime) const` | Prüft, ob die Datei unter `ruta` aufgetaucht, verschwunden ist oder ihr Änderungsdatum gegenüber `existia` und `mtime` geändert hat, und aktualisiert diese. Gibt `true` zurück, wenn eine Änderung vorlag; `false` bei leerem Pfad. |
| `void compilar(const std::string & rutaVertex,const std::string & rutaFragment,Entrada & entrada)` | Liest die angegebenen Quelltexte (oder die Standardquelltexte, wenn der Pfad leer ist), ersetzt das Programm im Manager und holt es kompiliert ab. Gibt es keinen Manager, schlägt das Lesen fehl oder löst die Kompilierung eine Ausnahme aus, wird der Eintrag mit der Meldung als fehlgeschlagen markiert und dies in der Diagnose und in `std::cerr` gemeldet. |

#### `struct Rendering::CacheShadersMaterial::Entrada`

Cache-Eintrag: Name des registrierten Programms, Änderungsdatum und Existenz jeder Datei, ob ein Fehlschlag vorlag, die Fehlermeldung und das kompilierte Programm.

### [`Rendering/Mallas/CacheShadersMaterial.cpp`](../../FunshiEngineGL/src/Rendering/Mallas/CacheShadersMaterial.cpp)

#### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `std::uint64_t hashFnv1a(const std::string & texto)` | Gibt den 64-Bit-FNV-1a-Hash des Textes zurück. |
| `bool leerArchivoTexto(const std::string & ruta,std::string & salida)` | Liest die Datei aus `ruta` binär in `salida`. Gibt `false` zurück, wenn sie nicht geöffnet werden kann oder leer ist. |

### [`Rendering/Mallas/Clusteres.h`](../../FunshiEngineGL/src/Rendering/Mallas/Clusteres.h)

#### `struct Rendering::Cluster`

Fragment eines großen Meshes mit bis zu 124 Dreiecken mit zusammenhängenden Indizes im EBO, mit seiner Hüllkugel und einem Normalenkegel (Achse und Cutoff) im Modellraum, um es per Frustum oder wegen Abgewandtheit zu verwerfen; ein Cutoff von 1 bedeutet, dass der Kegel kein Verwerfen erlaubt.

#### `struct Rendering::ClusteresMalla`

Nach Region gruppierte Cluster eines Meshes in der Reihenfolge von `Mesh::subMallas`, zusammen mit den gemäß den Clustern umgeordneten Indizes, die die des Meshes im EBO ersetzen.

| Funktion | Beschreibung |
|---|---|
| `bool vacio() const` | Gibt `true` zurück, wenn keine Region Cluster hat. |

#### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `ClusteresMalla armarClusteres(const Mesh & malla,std::size_t minimoTriangulos=kTriangulosMinimosClusteres)` | Teilt jede Region des Meshes mit meshoptimizer in Cluster (64 Vertices und 124 Dreiecke oder 32 und 32 in mittelgroßen Regionen, wenn `minimoTriangulos` gesenkt wird) und berechnet deren Grenzen. Gibt ein leeres Ergebnis zurück, wenn das Mesh Knochen, weniger Dreiecke als das Minimum oder Indizes außerhalb des Bereichs hat; eine zu kleine oder unvollständige Region bleibt ohne Cluster. |
| `std::vector<RangoIndices> juntarRangos(const std::vector<Cluster> & clusteres,const std::vector<bool> & visibles)` | Gruppiert die als sichtbar markierten Cluster in Indexbereiche und führt die im EBO zusammenhängenden zusammen. |
| `std::vector<RangoIndices> juntarRangosAcotados(const std::vector<Cluster> & clusteres,const std::vector<bool> & visibles,std::size_t maxRangos=kMaxRangosClusteres)` | Wie `juntarRangos`, führt jedoch, solange es mehr als `maxRangos` Bereiche gibt, die beiden Nachbarn mit dem geringsten Abstand einschließlich der dazwischenliegenden Indizes zusammen. |
| `bool clusterVisibleEnFrustumConMargen(const float planos[6][4],const float centro[3],float radio,const float camara[3],float margenFrustum,float radioCercano,bool * enZonaCercanaOut=nullptr)` | Gibt `true` zurück, wenn die Kugel des Clusters weniger als `radioCercano` von der Kamera entfernt ist oder außerhalb keiner Ebene des Frustums liegt, wobei der Radius um einen zur Größe und Entfernung proportionalen Rand erweitert wird. Gibt in `enZonaCercanaOut` an, ob er in den Nahbereich fiel. |
| `bool clusterDeEspaldas(const float centro[3],float radio,const float eje[3],float corte,const float camara[3])` | Gibt `true` zurück, wenn der Cluster bei perspektivischer Projektion laut seinem Normalenkegel von der Kamera abgewandt ist; verwirft nie, wenn der Grenzwert größer oder gleich 1 ist. |
| `bool clusterDeEspaldasOrto(const float eje[3],float corte,const float direccionVista[3])` | Gibt `true` zurück, wenn der Normalenkegel des Clusters bei orthografischer Projektion in Blickrichtung zeigt; verwirft nie, wenn der Grenzwert größer oder gleich 1 ist. |

### [`Rendering/Mallas/DibujoModelo.h`](../../FunshiEngineGL/src/Rendering/Mallas/DibujoModelo.h)

#### `struct DibujoModelo`

Ergebnis der Auflösung des Zeichnens eines Objekts mit `Model`: das zu zeichnende Mesh (geliehen; es wird vom `AssetManager` oder von der Komponente gehalten), die aus dem globalen `Transform` abgeleitete Weltmatrix und ob das Ergebnis gültig ist.

#### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `DibujoModelo resolverDibujoModelo(GameObject * objeto,AssetManager & assets)` | Holt das Mesh der Komponente `Model` des Objekts oder fordert es, falls es nicht geladen ist, über seinen Pfad beim `AssetManager` an und berechnet die Weltmatrix mit dem globalen `Transform`. Gibt `valido = false` zurück, wenn Modell, Transform oder Mesh fehlen; Ladefehler werden in der Diagnose und in `std::cerr` registriert. |

### [`Rendering/Mallas/Impostor.h`](../../FunshiEngineGL/src/Rendering/Mallas/Impostor.h)

#### `struct Rendering::AtlasImpostor`

Anordnung der orthografischen Ansichten eines Impostors in einer Atlastextur: Anzahl der Ansichten, Spalten, Zeilen, Zellgröße, Gesamtabmessungen und ein halber Texel UV-Rand, um ein Ausbluten zwischen Zellen zu vermeiden.

#### `struct Rendering::EncuadreImpostor`

Orthografischer Bildausschnitt eines Meshes in seinem lokalen Raum: ob er gültig ist, der Mittelpunkt, die horizontale halbe Breite (Radius in XZ), die halbe Höhe und die Tiefe der Backkamera.

#### `struct Rendering::CamaraHorneadoImpostor`

Orthografische Backkamera einer azimutalen Ansicht um die Y-Achse: Ansichts- und Projektionsmatrizen, Richtung zur Kamera und Winkel im Bogenmaß.

#### `struct Rendering::ClaveImpostor`

Cache-Schlüssel eines gebackenen Impostors: Mesh-Kennung, Anzahl der Vertices und Indizes, Materialsignatur, Auflösung und Anzahl der Ansichten.

| Funktion | Beschreibung |
|---|---|
| `bool operator ==(const ClaveImpostor & o) const` | Gibt `true` zurück, wenn alle Felder beider Schlüssel übereinstimmen. |

#### `struct Rendering::HashClaveImpostor`

Hash-Funktor von `ClaveImpostor` für ungeordnete Container.

| Funktion | Beschreibung |
|---|---|
| `std::size_t operator ()(const ClaveImpostor & k) const` | Kombiniert alle Felder des Schlüssels mit FNV-1a und gibt den Hash zurück. |

#### `struct Rendering::MatrizBillboardImpostor`

Gepackte Matrix einer Impostor-Billboard-Instanz, kompatibel mit den Instanzattributen 7 bis 10: rechte und obere Spalte, skaliert auf die Weltgröße (mit dem Ansichtsindex in der ersten), Einheits-Frontvektor und Mittelpunkt in der Welt. Enthält außerdem den Ansichtsindex, den Mittelpunkt und den Radius in der Welt.

#### `enum Rendering::ModoImpostorRegla`

Impostor-Modus, den `debeUsarImpostor` auswertet: `Automatico`, `Siempre` oder `Nunca`.

#### `struct Rendering::ContextoDecisionImpostor`

Daten, anhand derer entschieden wird, ob ein Objekt als Impostor gezeichnet wird: globaler Schalter, Schwellenwert für den Bildschirmanteil, Modus des Objekts, ob es Knochen hat, ob es transparent ist, ob es außerhalb der Weltebene liegt, ob es ausgewählt ist, Anzahl der Dreiecke und eingenommener Bildschirmanteil.

#### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `AtlasImpostor calcularAtlasImpostor(int resolucionCelda,int vistas)` | Normalisiert die Zellauflösung (Zweierpotenz zwischen 64 und 512) und die Anzahl der Ansichten (1, 4, 8 oder 16) und gibt den Atlas mit seinem Raster (1x1, 2x2, 4x2 oder 4x4), seinen Abmessungen und seinem UV-Rand zurück. |
| `void rectanguloCeldaImpostor(const AtlasImpostor & atlas,int indiceVista,int & x,int & y,int & ancho,int & alto)` | Schreibt in `x`, `y`, `ancho` und `alto` das Pixelrechteck der Zelle der Ansicht `indiceVista`, modulo der Anzahl der Ansichten genommen. |
| `EncuadreImpostor calcularEncuadreImpostor(const glm::vec3 & minLocal,const glm::vec3 & maxLocal)` | Berechnet den Bildausschnitt aus der lokalen Box mit einem Rand von 4 %. Gibt einen ungültigen Bildausschnitt zurück, wenn die Grenzen nicht endlich, vertauscht oder die Box entartet ist. |
| `EncuadreImpostor calcularEncuadreImpostor(const Mesh & malla)` | Berechnet den Bildausschnitt aus der lokalen Bounding Box des Meshes; gibt einen ungültigen zurück, wenn das Mesh leer ist oder keine Grenzen hat. |
| `CamaraHorneadoImpostor calcularCamaraHorneado(const EncuadreImpostor & encuadre,int indiceVista,int totalVistas)` | Konstruiert die orthografische Kamera der Ansicht `indiceVista` von `totalVistas`, um den Mittelpunkt im entsprechenden Azimutwinkel platziert und auf ihn ausgerichtet, mit einer Projektion, die den Bildausschnitt abdeckt. |
| `int elegirVistaImpostor(const glm::vec3 & direccionHaciaCamaraMundo,const glm::vec3 & ejeXMundo,const glm::vec3 & ejeZMundo,int totalVistas)` | Projiziert die Richtung zur Kamera auf die X- und Z-Achse des Objekts und gibt den Index der nächstgelegenen azimutalen Ansicht zurück; gibt bei nur einer Ansicht oder degenerierter Richtung 0 zurück. |
| `MatrizBillboardImpostor calcularBillboardImpostor(const EncuadreImpostor & encuadre,const float modeloMundo[16],const glm::vec3 & camaraMundo,int totalVistas)` | Konstruiert die Matrix eines zylindrischen Billboards um die Y-Achse des Objekts, zur Kamera ausgerichtet und gemäß der Weltmatrix skaliert, und wählt die entsprechende Ansicht des Atlas aus. Verwendet Ersatzachsen, wenn die Kamera genau von oben oder unten blickt. |
| `bool debeUsarImpostor(const ContextoDecisionImpostor & ctx)` | Gibt `false` zurück, wenn das Objekt außerhalb der Welt liegt, Knochen hat, transparent ist, keine Dreiecke hat oder sein Modus `Nunca` ist, und `true`, wenn er `Siempre` ist. Im automatischen Modus sind der globale Schalter, dass es nicht ausgewählt ist, mindestens 64 Dreiecke und ein endlicher Bildschirmanteil kleiner oder gleich dem Schwellenwert erforderlich. |
| `Mesh construirQuadImpostor()` | Gibt ein Mesh eines Einheits-Quads in [-1, 1] x [-1, 1] auf Z = 0 zurück, mit UVs von 0 bis 1 und Normale +Z. |

### [`Rendering/Mallas/Impostor.cpp`](../../FunshiEngineGL/src/Rendering/Mallas/Impostor.cpp)

#### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `int normalizarResolucion(int r)` | Begrenzt die Auflösung auf [64, 512] und rundet sie auf die nächstkleinere Zweierpotenz ab. |
| `int normalizarVistas(int v)` | Rundet die Anzahl der Ansichten auf 16, 8, 4 oder 1 ab. |
| `void mezclarHash(std::size_t & h,std::uint64_t v)` | Mischt `v` mit einem FNV-1a-Schritt (XOR und Multiplikation mit der FNV-Primzahl) in den Hash `h`. |
| `glm::vec3 normalizarSeguroVec(const glm::vec3 & v,const glm::vec3 & respaldo)` | Gibt `v` normalisiert zurück oder `respaldo`, wenn seine Länge nicht endlich oder nahezu null ist. |

### [`Rendering/Mallas/ImpostorRenderer.h`](../../FunshiEngineGL/src/Rendering/Mallas/ImpostorRenderer.h)

#### `class Rendering::ImpostorRenderer`

GPU-Dienst für 3D-Impostoren: backt jedes Mesh mit seinem Material über das eigene Backend in zwei Atlas-`RenderTarget` (Albedo mit transparentem Hintergrund und Normal-Map), speichert bis zu 64 Atlanten pro `ClaveImpostor` im Cache, wobei der am wenigsten verwendete verdrängt wird, und zeichnet die Instanzen als Billboards aus zwei Dreiecken, instanziiert ab zwei Kopien, mit Beleuchtung, Schatten, Nebel und Horizontausblendung des `MeshRenderer`.

| Funktion | Beschreibung |
|---|---|
| `explicit ImpostorRenderer(Backend::IRenderBackend & backend)` | Erzeugt den Dienst auf dem angegebenen Backend, ohne shader, Quad oder Cache. |
| `~ImpostorRenderer()` | Standarddestruktor: gibt den Atlas-Cache, das GPU-Quad und die Shader frei. |
| `void setGestorShaders(GestorShaders * gestorShaders)` | Weist den Shader-Manager zu; ändert er sich, werden die bezogenen Shader und der Fehlerindikator verworfen, um sie erneut zu beziehen. |
| `bool disponible() const` | Gibt `true` zurück, wenn das Backend verfügbar ist, ein Shader-Manager vorhanden ist und die Impostor-Shader nicht fehlgeschlagen sind. |
| `ResultadoDibujo dibujarLote(const std::vector<InstanciaPendiente> & instancias,const ContextoPasada & ctx,MeshRenderer & meshRenderer,std::vector<std::size_t> * fallidos=nullptr)` | Gruppiert die Instanzen nach Schlüssel, backt die fehlenden Atlanten, wobei danach Ziel und Viewport wiederhergestellt werden, und zeichnet jede Gruppe mit ihrem Atlas, ihren Lichtern und ihrer Überblendung, instanziiert oder einzeln. Ändert den GL-Zustand für Tiefe, Blending, Flächen und Texturen. Fügt `fallidos` die Indizes hinzu, die nicht gezeichnet werden konnten. |
| `void limpiarEscena()` | Leert den Cache der gebackenen Atlanten. |
| `void destruir()` | Gibt den Cache, das Quad auf der GPU und die Shader frei und setzt den Fehlerindikator zurück. |
| `std::size_t cantidadEnCache() const` | Gibt die Anzahl der zwischengespeicherten gebackenen Atlanten zurück. |
| `bool asegurarRecursos()` | Beschafft die shader zum Backen von Albedo und Normalen sowie zum Zeichnen und lädt das Quad des Impostors auf die GPU hoch, falls sie fehlen. Löst das Beschaffen der shader eine Ausnahme aus, protokolliert sie diese und markiert die shader als fehlgeschlagen. Gibt `true` zurück, wenn shader und Quad bereit sind. |
| `EntradaCache * hornear(const ClaveImpostor & clave,const InstanciaPendiente & representante,MeshRenderer & meshRenderer,bool wireframeActivo)` | Erstellt die beiden Render Targets des Atlas und zeichnet das Mesh des Repräsentanten in jeder Zelle mit dessen orthografischer Kamera, zuerst die Albedo und dann die Normalen, wobei der Drahtgittermodus vorübergehend deaktiviert wird; verdrängt den ältesten Eintrag, wenn der Cache voll ist, und speichert den neuen. Gibt `nullptr` zurück, wenn das Mesh keine Normalen hat, der Bildausschnitt oder die Targets ungültig sind oder ein Zeichenvorgang fehlschlägt. |
| `void desalojarMasAntiguo()` | Entfernt den Eintrag mit der am längsten zurückliegenden letzten Verwendung aus dem Cache. |

#### `struct Rendering::ImpostorRenderer::InstanciaPendiente`

Im Batch als Impostor zu zeichnendes Objekt: das `GameObject`, sein Mesh, die Materialsignatur, die Modellmatrix und die Fernentfernung seiner Box (-1, falls unbekannt).

#### `struct Rendering::ImpostorRenderer::ContextoPasada`

Durchlaufdaten zum Zeichnen von Impostoren: Ansichts- und Projektionsmatrizen, Kameraposition, nach dem Backen wiederherzustellendes Render-Target und Viewport, ob Instancing erlaubt ist, ob der Drahtgittermodus aktiv ist, sowie Auflösung und Anzahl der Ansichten des Atlas.

#### `struct Rendering::ImpostorRenderer::ResultadoDibujo`

Zähler eines Impostor-Batches: wie viele Instanzen gezeichnet und wie viele Atlanten gebacken wurden.

#### `struct Rendering::ImpostorRenderer::EntradaCache`

Zwischengespeicherter gebackener Atlas: Bildausschnitt, Atlasanordnung, Render-Targets für Albedo und Normalen, Beleuchtungseigenschaften des Materials (Umgebung, spekular und Glanz) und die Nummer des Frames der letzten Verwendung.

### [`Rendering/Mallas/ImpostorRenderer.cpp`](../../FunshiEngineGL/src/Rendering/Mallas/ImpostorRenderer.cpp)

#### `struct Rendering::(anonym)::PausaPasadaEscena`

RAII-Guard, der, falls die Frame-Statistiken gerade den Szenendurchlauf zählen, diesen bei der Konstruktion schließt und bei der Zerstörung wieder öffnet, damit das Offscreen-Backen von Impostoren nicht als Zeichnen der Szene gezählt wird.

| Funktion | Beschreibung |
|---|---|
| `PausaPasadaEscena()` | Schließt den Szenendurchlauf der globalen Statistiken, falls er geöffnet war, und merkt sich, dass er ihn wieder öffnen muss. |
| `~PausaPasadaEscena()` | Öffnet den Szenendurchlauf der globalen Statistiken erneut, falls er bei der Konstruktion des Objekts geschlossen wurde. |

#### `struct Rendering::ImpostorRenderer::dibujarLote::Grupo`

Lokale Gruppe von `dibujarLote`: ein `ClaveImpostor` und die Indizes der Instanzen, die ihn teilen, in stabiler Reihenfolge.

### [`Rendering/Mallas/MeshGPU.h`](../../FunshiEngineGL/src/Rendering/Mallas/MeshGPU.h)

#### `class MeshGPU`

GPU-Darstellung eines Meshes, unabhängig von der Grafik-API: besitzt per RAII ein opakes Handle des `IRenderBackend` mit den buffern für Position, Normale, UV, Tangente, Bitangente und Knochen, die Anzahl der hochgeladenen Indizes und wie viele davon zum Original-Mesh gehören (die übrigen gehören zu Detailstufen). `MeshRenderer` speichert sie pro Mesh im Cache.

| Funktion | Beschreibung |
|---|---|
| `void destroy()` | Zerstört die Mesh-Ressource im Backend, falls sie existiert, und setzt die Indexzähler auf null. |
| `explicit MeshGPU(Rendering::Backend::IRenderBackend & backend)` | Erzeugt das dem angegebenen Backend zugeordnete Objekt ohne GPU-Ressourcen. |
| `~MeshGPU()` | Zerstört die Mesh-Ressource im Backend. |
| `MeshGPU(const MeshGPU &) = delete` | Gelöschter Kopierkonstruktor: `MeshGPU` kann nicht kopiert werden. |
| `MeshGPU & operator =(const MeshGPU &) = delete` | Gelöschter Kopierzuweisungsoperator: `MeshGPU` kann nicht kopiert werden. |
| `MeshGPU(MeshGPU && other)` | Move-Konstruktor: übernimmt das Backend, das Handle und die Zähler von `other` und lässt es ohne Ressource zurück. |
| `MeshGPU & operator =(MeshGPU && other)` | Verschiebezuweisung: zerstört die eigene Ressource, übernimmt die von `other` und lässt es ohne Ressource zurück. |
| `void upload(const float * vertices,std::size_t vertexCount,const float * normals,std::size_t normalCount,const float * uvs,std::size_t uvCount,const float * tangents,std::size_t tangentCount,const float * bitangents,std::size_t bitangentCount,const unsigned int * indices,std::size_t indexCount,const float * boneIds=nullptr,std::size_t boneIdCount=0,const float * boneWeights=nullptr,std::size_t boneWeightCount=0)` | Zerstört die vorherige Ressource und erstellt im Backend die Buffer mit den Daten für Vertices, Normalen, UV, Tangenten, Bitangenten, Indizes sowie Knochenkennungen und -gewichte. Tut nichts, wenn keine Indizes oder Vertices vorhanden sind. Alle Indizes gelten als Basis, bis `fijarIndicesBase` aufgerufen wird. |
| `bool isUploaded() const` | Gibt `true` zurück, wenn eine im Backend erstellte Mesh-Ressource vorhanden ist. |
| `void fijarIndicesBase(std::size_t cantidad)` | Gibt an, wie viele der hochgeladenen Indizes zum ursprünglichen Mesh gehören, begrenzt auf die Gesamtzahl; der Rest entspricht Detailstufen. |
| `unsigned int getIndexCount() const` | Gibt die Gesamtzahl der hochgeladenen Indizes zurück. |
| `void draw() const` | Zeichnet die Indizes des ursprünglichen Meshs; tut nichts, wenn keine Ressource oder keine Indizes vorhanden sind. |
| `void draw(unsigned int firstIndex,unsigned int indexCount) const` | Zeichnet den angegebenen Indexbereich; ignoriert ihn, wenn er leer ist oder die hochgeladenen Indizes überschreitet. |
| `void drawRangos(const unsigned int * inicios,const unsigned int * cantidades,unsigned int rangos) const` | Zeichnet mehrere Indexbereiche in einem Backend-Aufruf; überschreitet einer die hochgeladenen Indizes, wird nichts gezeichnet. |
| `void drawInstanciado(const float * modelos,unsigned int cantidad) const` | Zeichnet das ursprüngliche Mesh einmal für jede Weltmatrix aus `modelos` (je 16 `float`) in einem einzigen instanziierten Aufruf. |
| `void drawInstanciado(const float * modelos,unsigned int cantidad,unsigned int firstIndex,unsigned int indexCount) const` | Zeichnet den angegebenen Indexbereich instanziiert für jede Matrix aus `modelos`; ignoriert ihn, wenn der Bereich leer ist oder die hochgeladenen Indizes überschreitet. |

### [`Rendering/Mallas/MeshRenderer.h`](../../FunshiEngineGL/src/Rendering/Mallas/MeshRenderer.h)

#### `class MeshRenderer`

Mesh-Renderer auf dem Grafik-Backend mit shadern: speichert nach Mesh-Identität die `MeshGPU` (mit Detailstufen und Clustern gemäß der Leistungskonfiguration) und nach Bild die GPU-Texturen im Cache, löst das Material jeder Region auf, lädt Lichter, Nebel, Horizont und Shadow-Maps hoch und zeichnet normale und instanziierte Meshes, Materialvorschauen, Tiefe für Schatten, Silhouetten und das Backen von Impostoren. Verwendet den Cache benutzerdefinierter shader pro Material.

| Funktion | Beschreibung |
|---|---|
| `MeshRenderer()` | Standardkonstruktor: ohne Backend, shader-Verwaltung, Texturen oder Auflöser, mit Umgebung 0.15, Horizont von 40 bis 150 und deaktiviertem Nebel. |
| `~MeshRenderer()` | Standarddestruktor: gibt die Meshes und Texturen auf der GPU, die Programme und die Caches frei. |
| `bool available() const` | Gibt `true` zurück, wenn das Standardprogramm für Meshes verfügbar ist. |
| `void setBackend(Rendering::Backend::IRenderBackend & backend)` | Weist das Backend zu, mit dem die GPU-Ressourcen erstellt und zerstört werden; ohne Backend wird nicht gezeichnet. |
| `void setGestorShaders(Rendering::GestorShaders * gestorShaders)` | Weist den Shader-Manager der Engine zu und gibt ihn an den Cache der Material-Shader weiter. |
| `void avanzarTiempo(float deltaTime)` | Addiert `deltaTime` zur akkumulierten Uhr, die als `uTime` hochgeladen wird, wenn es positiv und endlich ist. |
| `float tiempoAcumulado() const` | Gibt die akkumulierte Zeit des Renderers in Sekunden zurück. |
| `void setTextureManager(TextureManager * textureManager)` | Weist den Manager für gemeinsam genutzte Bilder zu; ohne ihn werden die Materialien ohne Texturen gezeichnet. Erneuert die Texturgeneration des Caches pro Material. |
| `void setResolvedorMateriales(IResolutorMateriales * resolvedor)` | Weist den Resolver zu, der das Material jeder Region bestimmt; ohne ihn werden die Regionen ohne Material gezeichnet. |
| `void setLuces(const LightData * luces,int lucesCount,const float * globalAmbient)` | Speichert die Lichter des Durchlaufs und das globale Umgebungslicht (0.15, wenn `nullptr`), addiert das Umgebungslicht jedes Lichts zum gesamten Umgebungslicht und lädt die Lichter hoch, falls das Programm existiert. |
| `void setHorizonteVisual(float inicio,float fin)` | Weist die Anfangs- und Enddistanzen der Horizontausblendung zu, jenseits derer die Pixel verworfen werden. |
| `float horizonteInicio() const` | Gibt die Startentfernung der Horizontüberblendung zurück. |
| `float horizonteFin() const` | Gibt die Endentfernung der Horizontüberblendung zurück. |
| `void setNiebla(bool activa,const float color[3],float inicio,float fin)` | Konfiguriert den Nebel: Aktivierung, Farbe (falls nicht `nullptr`) sowie Anfangs- und Enddistanz. |
| `void fijarVistaClusteres(const Rendering::VistaClusteres * vista)` | Weist die Kameraansicht des Hauptdurchlaufs zu, um große Meshes nach Clustern zu beschneiden, oder außerhalb davon `nullptr`; die Ansicht muss gültig bleiben, solange sie zugewiesen ist. |
| `bool intentarRenderMesh(GameObject * contexto,const Mesh * mesh,const float modelo[16],const float view[16],const float projection[16],float deltaTime,float distanciaLejana=-1.0f,int nivelDetalle=0,const IMaterial * const * materiales=nullptr)` | Zeichnet das Mesh des Objekts mit der angegebenen Weltmatrix und dem für jeden Bereich mit dem Objekt als Kontext aufgelösten Material unter Verwendung der angegebenen Detailstufe. `deltaTime` wird nicht verwendet. Gibt `false` zurück, wenn `contexto` null ist oder das Mesh nicht gezeichnet werden kann. Mit `materiales` verwendet sie das bereits mit `resolverMateriales` aufgelöste Material jedes Bereichs. |
| `void resolverMateriales(GameObject * contexto,const Mesh * mesh,std::vector<const IMaterial * > & salida) const` | Hängt an `salida` das mit dem Objekt als Kontext aufgelöste Material jedes Bereichs an: eines pro Teilmesh oder nur eines, wenn das Mesh keine Bereiche hat. Der Objektdurchlauf ruft sie einmal pro Objekt auf und gibt die Liste an `materialPrincipal`, `esTransparente`, `firmaMateriales` und an das Zeichnen weiter; die Zeiger gelten innerhalb des Durchlaufs. |
| `const IMaterial * materialPrincipal(GameObject * contexto,const Mesh * mesh,const IMaterial * const * materiales=nullptr) const` | Gibt das Material des ersten Bereichs des Meshes zurück oder das des gesamten Meshes, wenn es keine Bereiche hat. Mit `materiales` verwendet sie das bereits mit `resolverMateriales` aufgelöste Material jedes Bereichs. |
| `bool esTransparente(GameObject * contexto,const Mesh * mesh,const IMaterial * const * materiales=nullptr) const` | Gibt `true` zurück, wenn eine nicht leere Region des Meshs mit Transparenz gezeichnet wird, durch den Modus `Transparente` oder durch einen Diffus-Alphawert kleiner als 1 ohne Cutoff-Modus. Mit `materiales` verwendet sie das bereits mit `resolverMateriales` aufgelöste Material jedes Bereichs. |
| `bool puedeInstanciar(const Mesh * mesh) const` | Gibt `true` zurück, wenn das Backend Instanziierung unterstützt und das Mesh existiert, keine Knochen hat und nicht dynamisch ist. |
| `bool renderMeshInstanciada(GameObject * contexto,const Mesh * mesh,const float * modelos,unsigned int cantidad,const float view[16],const float projection[16],float distanciaLejana,int nivelDetalle=0,const IMaterial * const * materiales=nullptr)` | Zeichnet das Mesh einmal für jede der `cantidad` Matrizen von `modelos` mit einem Aufruf pro Region unter Verwendung der Materialien des Objekts `contexto`. Gibt `false` zurück, wenn kein Instancing möglich ist oder keine Matrizen vorhanden sind. Mit `materiales` verwendet sie das bereits mit `resolverMateriales` aufgelöste Material jedes Bereichs. |
| `std::size_t firmaMateriales(GameObject * contexto,const Mesh * mesh,const IMaterial * const * materiales=nullptr) const` | Gibt einen Hash der Werte zurück, mit denen jede nicht leere Region gezeichnet wird (Material, Objektfarbe oder Standardwerte), sowie der Render-Priorität des Modells; Objekte mit derselben Signatur können zusammen gezeichnet werden. Mit `materiales` verwendet sie das bereits mit `resolverMateriales` aufgelöste Material jedes Bereichs. |
| `std::size_t firmaMaterialRegion(GameObject * contexto,const std::string & nombreRegion) const` | Gibt den Hash der Zeichenwerte einer einzelnen Region und der Render-Priorität des Modells zurück. |
| `std::size_t firmaMaterialResuelto(GameObject * contexto,const IMaterial * material) const` | Gibt dieselbe Signatur wie `firmaMaterialRegion` für einen Bereich zurück, dessen Material bereits aufgelöst ist. |
| `bool renderMeshConMaterial(const Mesh * mesh,const IMaterial * material,const float modelo[16],const float view[16],const float projection[16])` | Zeichnet das gesamte Mesh mit einem einzigen gegebenen Material, ohne Kontextobjekt und ohne Regionen; wird in der Materialvorschau verwendet. |
| `bool intentarRenderSombra(const Mesh * mesh,const float modelo[16],const ParametrosProfundidad & pase,int nivelDetalle=0)` | Zeichnet das Mesh im Tiefendurchlauf mit dem gerichteten oder Cubemap-Schattenprogramm, mit Knochen, falls vorhanden, und mit der angegebenen Detailstufe, wenn es keine Knochen hat, wobei zusammenhängende Bereiche vereint werden. Deaktiviert das Blending. Gibt `false` zurück, wenn kein Programm vorhanden, die Matrix nicht endlich oder das Mesh nicht zeichenbar ist. |
| `bool intentarRenderSombraInstanciada(const Mesh * mesh,const float * modelos,unsigned int cantidad,const ParametrosProfundidad & pase,int nivelDetalle=0)` | Zeichnet instanziert mehrere knochenlose Kopien des Meshes im Tiefendurchlauf, übergibt die Matrix des Lichts und verwendet die angegebene Detailstufe. Gibt `false` zurück, wenn nicht instanziert werden kann, kein Programm vorhanden oder das Mesh nicht zeichenbar ist. |
| `bool intentarRenderSilueta(const Mesh * mesh,const float modelo[16],const glm::mat4 & vistaProyeccion,ShaderProgram & programa,const glm::mat4 * huesos,int cantidadHuesos)` | Zeichnet das vollständige Mesh mit dem angegebenen Silhouettenprogramm, lädt pro Modell die View-Projection-Matrix und gegebenenfalls die Knochen hoch. Gibt `false` zurück, wenn das Mesh nicht zeichenbar oder die Matrix nicht endlich ist. |
| `bool intentarRenderHornearImpostor(GameObject * contexto,const Mesh * mesh,const float view[16],const float projection[16],ShaderProgram & programa,bool incluirEmision,bool incluirNormalMap)` | Zeichnet das Mesh mit einem Impostor-Bake-Programm und den angegebenen Matrizen und konfiguriert pro Bereich die UV-Transformation, die Diffuse-Textur und je nach Indikatoren Farbe, Emission und Normal Map sowie das Face Culling. Gibt `false` zurück, wenn das Mesh keine Normalen hat oder nicht zeichenbar ist. |
| `void propiedadesIluminacionImpostor(GameObject * contexto,const Mesh * mesh,float ambientOut[3],float specularOut[3],float & shininessOut) const` | Schreibt die Umgebung (verdoppelt und auf [0, 1] begrenzt), den Specular-Anteil und den Glanz (auf [0, 128] begrenzt) des Hauptmaterials, um den Impostor zu beleuchten; nur mit `Color` werden Umgebung 0.4 ohne Specular verwendet, ohne beides die Standardwerte von `Material`. |
| `bool lucesPorDibujo() const` | Gibt `true` zurück, wenn die Szene mehr Lichter als `LightSystem::kMaxLights` hat, sodass jeder Zeichenvorgang seine eigene Auswahl hochlädt. |
| `void aplicarLucesPara(ShaderProgram & programa,const float centro[3],float radio,LucesSubidas & subidas) const` | Wählt bei Auswahl pro Zeichenvorgang die Lichter, die die gegebene Kugel am stärksten erreichen, und lädt sie nur dann in das Programm hoch, wenn sie von den in `subidas` registrierten abweichen. Ohne Auswahl pro Zeichenvorgang tut sie nichts. |
| `void setSombras(const Rendering::ProyectorSombra * proyectores,int cantidad)` | Speichert die Schattenprojektoren des Durchlaufs, wobei diejenigen ohne gültige Textur ausgelassen werden, und lädt sie in das Programm hoch, falls es existiert. |
| `void aplicarEntorno(ShaderProgram & programa)` | Aktiviert das Programm und lädt die Lichter, die Sampler und Uniforms der Schatten und den Nebel hoch und bindet die Texturen der Shadow-Maps; lässt es in Verwendung. |
| `void clearCache()` | Gibt alle Meshes und Texturen auf der GPU, die Detailstufen, Cluster, lokalen Boxen und Fehlerprotokolle frei und leert den Cache der Material-Shader. Vergisst außerdem die Texturen pro Material und erneuert die Texturgeneration. |
| `void limpiarMallas()` | Gibt die Meshes auf der GPU mit ihren Detailstufen, Clustern und lokalen Boxen frei und behält die Texturen auf der GPU bei. Vergisst außerdem die Texturen pro Material. |
| `void descartarMallaGpu(std::uint64_t idInstancia)` | Gibt das Mesh auf der GPU und die zugehörigen Daten des Meshs mit der Kennung `idInstancia` frei. |
| `void purgarTexturasExpiradas()` | Entfernt die GPU-Texturen, deren Bild freigegeben wurde, vergisst die fehlgeschlagenen Pfade und synchronisiert die Version des Texturmanagers. Erneuert die Texturgeneration, sodass die Texturen pro Material erneut aufgelöst werden. |
| `bool inicializar()` | Holt vom Manager das Programm `malla` und optional die Tiefenprogramme und konfiguriert Sampler, Lichter und Schatten. Schlägt das Hauptprogramm fehl, wird der Fehler protokolliert und kein neuer Versuch unternommen. Gibt `true` zurück, wenn das Programm verfügbar ist. |
| `bool renderMesh(GameObject * contexto,const Mesh * mesh,const float modelo[16],const float view[16],const float projection[16],const ProveedorMaterial & proveedor,float distanciaLejana=-1.0f,const float * modelosInstancias=nullptr,unsigned int cantidadInstancias=0,int nivelDetalle=0,const IMaterial * const * materialesRegion=nullptr)` | Zeichnet das Mesh Region für Region mit dem Material des Providers: Wählt das Standard- oder das benutzerdefinierte Programm, lädt Matrizen, Kamera, Zeit, Knochen und Lichter hoch und konfiguriert Blending, Tiefe, Flächen und Polygon-Offset; verwendet je nach Fall Detailstufen, Instancing oder Culling nach Clustern. Stellt am Ende den GL-Zustand wieder her. Gibt `false` zurück, wenn das Mesh keine Normalen hat oder nicht hochgeladen werden kann. Mit `materialesRegion` nimmt sie das Material jedes Bereichs aus dieser Liste statt vom Anbieter. |
| `const IMaterial * materialDeRegion(GameObject * contexto,const std::string & nombreRegion) const` | Gibt das vom Resolver mit dem Objekt als Kontext aufgelöste Material des Bereichs zurück oder `nullptr`, wenn kein Resolver vorhanden ist. |
| `void configurarSamplers(ShaderProgram * programa=nullptr)` | Aktiviert das angegebene Programm (oder das Standardprogramm) und weist die Textureinheiten der Sampler für Diffus, Spekular, Emission, Normalen und Schattenmaps zu. |
| `void aplicarLuces()` | Aktiviert das Standardprogramm, lädt die Lichter hoch und markiert, dass die Auswahl pro Zeichenvorgang erneut hochgeladen werden muss. |
| `void subirLuces(ShaderProgram & programa) const` | Lädt das gesamte Umgebungslicht hoch und, wenn alle Lichter passen, die Lichter an ihre Positionen; bei Auswahl pro Zeichenaufruf wird die Anzahl der Lichter auf 0 gesetzt. |
| `void subirSlotsLuces(ShaderProgram & programa,const int * indices,int cantidad) const` | Lädt die Lichter der gegebenen Indizes (Typ, Position, Richtung, diffus, spekular, Abschwächung und Kosinus des Kegels, ohne Umgebungslicht) an die ersten Positionen in das Programm hoch und weist jeder Shadow-Map die Position ihres Lichts oder -1 zu. Verwendet die Location-Tabellen pro Slot des Programms, ohne die Namen bei jedem Upload zu bilden. |
| `bool esferaDibujo(const Mesh * mesh,const float * modelos,unsigned int cantidad,float centro[3],float & radio)` | Berechnet die Weltkugel, die alle Kopien des Meshs gemäß ihren Matrizen umschließt, unter Verwendung der zwischengespeicherten lokalen Box, die um 25 % vergrößert wird, wenn das Mesh Knochen hat. Gibt `false` zurück, wenn Daten fehlen oder das Mesh keine Grenzen hat. |
| `void aplicarMaterial(GameObject * objeto,const IMaterial * material,ShaderProgram * programa=nullptr)` | Lädt die Uniforms des Materials hoch: Farben, Glanz, UV-Transformation, Verwendung des Texturalphas und Clipping-Schwellenwert. Ohne Material verwendet sie die `Color` des Objekts mit schwacher Umgebung und ohne Spekular oder die Standardwerte von `Material`. |
| `void aplicarSombras()` | Lädt die Uniforms der Shadow-Maps in das Standardprogramm hoch und markiert, dass die Lichtauswahl erneut hochgeladen werden muss. |
| `void enlazarTexturasSombra()` | Bindet die Texturen der Shadow Maps an ihre reservierten Einheiten, sofern Programm und Backend vorhanden sind. |
| `const MeshGPU * obtenerGpu(const Mesh * mesh)` | Gibt die zwischengespeicherte `MeshGPU` des Meshes zurück oder erstellt sie: baut gemäß der Konfiguration Cluster und Detailstufen auf (außer bei dynamischen Meshes), wandelt die Knochenkennungen um und lädt alle Buffer hoch. Lädt sie erneut hoch, wenn sich die Revision geändert hat, die Stufen aktiviert wurden oder sich der Cluster-Schwellenwert geändert hat. Gibt `nullptr` ohne Mesh oder ohne Backend zurück. |
| `const std::vector<Rendering::Cluster> * clusteresDeRegion(const Mesh * mesh,std::size_t region) const` | Gibt die Cluster der Region zurück, wenn eine Cluster-Ansicht zugewiesen ist, das Culling in der Konfiguration aktiv ist und das Mesh welche besitzt; andernfalls `nullptr`. |
| `void dibujarRecortado(const MeshGPU & gpu,const std::vector<Rendering::Cluster> & clusteres,const GameObject * contexto,const float modelo[16],const IMaterial * material,unsigned int inicio,unsigned int cantidad)` | Ermittelt, welche Cluster der Region durch Frustum mit Rand, Normalenkegel (bei gleichmäßiger Skalierung und verworfenen Rückseiten) und Hi-Z-Verdeckung außerhalb des Nahbereichs sichtbar sind, registriert die Statistiken und zeichnet nur ihre Bereiche. Zeichnet die gesamte Region, wenn alle sichtbar sind oder die Bereiche 95 % abdecken. |
| `void aplicarTexturas(const IMaterial * material,const Mesh * mesh,ShaderProgram * programa=nullptr)` | Lädt das Verwendungsflag jedes der vier Textur-Slots einmal pro Zeichnung mit seinem Endwert hoch: Falls eine Verwaltung und ein Material vorhanden sind und das Mesh UVs hat, bindet sie die diffuse, spekulare und Emissionstextur und, falls das Mesh Tangenten hat, die Normal-Map, wobei jede Verwendung entsprechend dem Ergebnis aktiviert wird; andernfalls bleiben sie deaktiviert. Hat das Material eine Revision, speichert sie pro Material die beim ersten Mal aufgelöste GPU-Textur jedes Slots und verwendet sie wieder, solange sich weder die Revision noch die Texturgeneration ändert; vorher bereinigt sie, wenn sich die Version des Managers geändert hat. |
| `bool enlazarSlotTextura(const std::string & path,int unit,const char * samplerUniform,ShaderProgram * programa=nullptr)` | Holt das Bild unter `path` vom Manager, lädt es auf die GPU hoch, falls es nicht im Cache ist, bindet es an `unit` und weist den Sampler zu. Löst das Laden eine Ausnahme aus, wird der Pfad als fehlgeschlagen registriert, um ihn nicht erneut zu versuchen. Gibt `true` zurück, wenn es gebunden wurde. Die Textur stammt aus `texturaGpu`. |
| `TextureGL * texturaGpu(const std::string & path)` | Gibt die GPU-Textur des Bildes unter `path` zurück, lädt sie beim ersten Mal hoch und bereinigt vorher, wenn sich die Version des Managers geändert hat; wirft das Laden eine Ausnahme, wird der Pfad als fehlgeschlagen vermerkt und nicht erneut versucht. Gibt `nullptr` zurück, wenn der Pfad leer ist, kein Manager oder Backend vorhanden ist oder das Laden fehlschlägt. |

#### `struct MeshRenderer::TexturasMaterial`

GPU-Texturen der vier Slots eines Materials (diffus, spekular, Emission und Normale), beim ersten Zeichnen aufgelöst, mit der Revision des Materials und der Texturgeneration, für die sie gelten. Der Schlüssel der Map ist die Adresse des Materials und wird nur verglichen: Ein neues Material an derselben Adresse hat eine andere Revision.

#### `struct MeshRenderer::ParametrosProfundidad`

Parameter des Tiefendurchgangs einer Shadow-Map: Matrix des Lichts oder der Cubemap-Seite, ob es eine Cubemap ist, Position und Reichweite des Lichts und optionale Knochenmatrizen.

#### `struct MeshRenderer::LucesSubidas`

Eintrag darüber, welche Lichter in ein Programm hochgeladen wurden, wenn die Szene mehr Lichter als das Maximum pro Zeichenvorgang hat: Indizes und Anzahl, mit -1 als Hinweis, dass keines hochgeladen wurde.

#### `struct MeshRenderer::TexturaCache`

Zwischengespeicherte GPU-Textur zusammen mit einer schwachen Referenz auf das Ursprungsbild, die es ermöglicht zu erkennen, wann es abgelaufen ist.

#### `struct MeshRenderer::CajaLocal`

Zwischengespeicherte lokale Bounding Box eines Meshes mit der Vertexanzahl und der Geometrierevision, mit der sie berechnet wurde; wird zur Auswahl der Lichter pro Zeichenvorgang verwendet.

### [`Rendering/Mallas/MeshRendererDibujo.cpp`](../../FunshiEngineGL/src/Rendering/Mallas/MeshRendererDibujo.cpp)

#### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `float alfaDifuso(GameObject * objeto,const IMaterial * material)` | Gibt das diffuse Alpha zurück, mit dem eine Region gezeichnet wird: das des Materials oder, ohne Material, das der `Color` des Objekts oder das des Standard-`Material`. |
| `bool regionEsTransparente(GameObject * objeto,const IMaterial * material)` | Gibt `true` zurück, wenn die Region mit Blending gezeichnet wird: Modus `Transparente` oder diffuses Alpha kleiner als 0.999, wenn sich das Material nicht im Cutout-Modus befindet. |
| `bool matrizFinita(const glm::mat3 & m)` | Gibt `true` zurück, wenn die neun Elemente der Matrix endlich sind. |

### [`Rendering/Mallas/NivelesDetalle.h`](../../FunshiEngineGL/src/Rendering/Mallas/NivelesDetalle.h)

#### `struct Rendering::RangoIndices`

Indexbereich des EBO eines Meshes: Anfang und Anzahl.

#### `struct Rendering::NivelDetalle`

Detailstufe eines Meshes: ein Indexbereich pro Region und die Gesamtzahl der Dreiecke.

#### `struct Rendering::NivelesDetalle`

Detailstufen eines Meshes: Stufe 0 ist das Original, die folgenden werden immer einfacher, alle auf denselben Vertices. Enthält die zusätzlichen Indizes der vereinfachten Stufen, die im EBO nach denen des Meshes liegen.

#### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `NivelesDetalle generarNivelesDetalle(const Mesh & malla)` | Erzeugt pro Region mit `meshopt_simplify` und gesperrten Rändern bis zu drei vereinfachte Stufen (50 %, 25 % und 12,5 % der Dreiecke) und bricht ab, wenn eine Stufe um weniger als 10 % reduziert. Ein Mesh mit Knochen, mit weniger als 512 Dreiecken oder mit Regionen außerhalb des Bereichs gibt nur Stufe 0 zurück. |
| `int elegirNivelDetalle(float fraccionPantalla,float sesgo,int cantidadNiveles)` | Wählt die Detailstufe anhand des Anteils der Bildschirmhöhe, den das Objekt einnimmt, geteilt durch `sesgo` (Schwellenwerte 0.25, 0.12 und 0.06), und begrenzt sie auf die Anzahl der verfügbaren Stufen. |

### [`Rendering/Mallas/NivelesDetalle.cpp`](../../FunshiEngineGL/src/Rendering/Mallas/NivelesDetalle.cpp)

#### `struct Rendering::(anonym)::ObjetivoNivel`

Ziel einer vereinfachten Detailstufe: zu erhaltender Dreiecksanteil und zulässiger relativer Fehler.

### [`Rendering/Mallas/VistaClusteres.h`](../../FunshiEngineGL/src/Rendering/Mallas/VistaClusteres.h)

#### `struct Rendering::VistaClusteres`

Kameradaten des Hauptdurchlaufs zum Beschneiden großer Meshes nach Clustern: Frustum, Position, Projektionstyp, Blickrichtung, ob Rückseiten verworfen werden, Vorlade-Rand des Frustums, Nahbereichsradius, aktive Hi-Z-Okklusion und ausgewähltes Objekt (das nicht per Okklusion beschnitten wird).

## Rendering/Preview

Materialvorschauen für den Editor. Zeichnet eine Musterkugel mit dem bearbeiteten Material in ein eigenes Render Target, mit fester, von der Szene unabhängiger Kamera und Beleuchtung, und stellt die resultierende Textur als opaken Deskriptor bereit, um sie mit `ImGui::Image` anzuzeigen.

### [`Rendering/Preview/IPreviewMaterial.h`](../../FunshiEngineGL/src/Rendering/Preview/IPreviewMaterial.h)

#### `class IPreviewMaterial`

Schnittstelle des Materialvorschau-Dienstes, die die GUI verwendet, ohne von OpenGL abzuhängen. Verwaltet über einen Schlüssel identifizierte Ansichten: ermöglicht das Abfragen von Verfügbarkeit und Größe, das Abrufen des Texturdeskriptors einer Ansicht, ihr Zeichnen mit einem `IMaterial` und ihr Markieren als veraltet. `PreviewMaterial` ist die Implementierung auf dem Render-Backend.

| Funktion | Beschreibung |
|---|---|
| `virtual ~IPreviewMaterial() = default` | Virtueller Standarddestruktor. |
| `virtual bool disponible() const = 0` | Gibt `true` zurück, wenn der Dienst Vorschauen zeichnen kann. |
| `virtual int lado() const = 0` | Gibt die Seitenlänge in Pixeln der quadratischen Textur jeder Ansicht zurück, damit die GUI sie unverzerrt zeichnet. |
| `virtual const void * descriptorTextura(const std::string & clave) const = 0` | Gibt den opaken Deskriptor der Textur der Ansicht `clave` zur Übergabe an `ImGui::Image` zurück oder `nullptr`, wenn diese Ansicht noch nicht existiert. |
| `virtual bool renderizar(const std::string & clave,const IMaterial & material) = 0` | Zeichnet die Musterkugel mit `material` in der Ansicht `clave`. Gibt `false` zurück, wenn sie nicht gezeichnet werden konnte. |
| `virtual bool sucia(const std::string & clave) const = 0` | Gibt `true` zurück, wenn die Ansicht `clave` neu gezeichnet werden muss. |
| `virtual void invalidar(const std::string & clave) = 0` | Markiert die Ansicht `clave` als verschmutzt, damit sie neu gezeichnet wird. |

### [`Rendering/Preview/PreviewMaterial.h`](../../FunshiEngineGL/src/Rendering/Preview/PreviewMaterial.h)

#### `class PreviewMaterial`

Implementierung von `IPreviewMaterial` auf einem `IRenderBackend`. Hält bis zu `kMaxVistas` (16) Ansichten pro Schlüssel, jede mit einem `RenderTarget` von `kLado` (128) Pixeln, und zeichnet eine UV-Kugel mit einem eigenen `MeshRenderer`, der zwei feste gerichtete Lichter und eine Produktkamera hat, ohne von den Lichtern der Szene abzuhängen oder sie zu verändern.

| Funktion | Beschreibung |
|---|---|
| `~PreviewMaterial() = default` | Standarddestruktor: gibt die Ansichten mit ihren Render Targets, den eigenen Renderer und die Musterkugel frei. |
| `PreviewMaterial(Rendering::Backend::IRenderBackend & backend,Rendering::GestorShaders * gestorShaders,TextureManager * texturas)` | Erzeugt die UV-Musterkugel, konfiguriert den eigenen `MeshRenderer` mit dem Backend, der shader-Verwaltung und der Texturverwaltung (beide können `nullptr` sein), setzt die Lichter und bereitet die Ansicht und die perspektivische Projektion mit 35 Grad vor, die die Kugel frontal und leicht von oben einrahmen. |
| `bool disponible() const override` | Gibt `true` zurück, wenn ein Render-Backend zugewiesen ist. |
| `int lado() const override` | Gibt `kLado` (128) zurück, die Seitenlänge in Pixeln der Textur jeder Ansicht. |
| `const void * descriptorTextura(const std::string & clave) const override` | Gibt die Texturkennung für ImGui zurück, die das Backend der Farbtextur des Render-Targets der Ansicht `clave` zuordnet, oder `nullptr`, wenn kein Backend vorhanden ist, die Ansicht nicht existiert oder ihre Textur ungültig ist. |
| `bool renderizar(const std::string & clave,const IMaterial & material) override` | Holt oder erstellt die Ansicht `clave`, passt ihr Render Target an und bindet es, löscht mit einem dunklen Hintergrund und zeichnet die Kugel mit `material`; anschließend wird der Standard-Framebuffer wieder gebunden. Ändert den GL-Viewport und -Framebuffer. Markiert die Ansicht nur dann als sauber, wenn das Zeichnen erfolgreich war, und gibt dieses Ergebnis zurück. |
| `bool sucia(const std::string & clave) const override` | Gibt `true` zurück, wenn die Ansicht `clave` als verschmutzt markiert ist oder noch nicht existiert. |
| `void invalidar(const std::string & clave) override` | Holt oder erstellt die Ansicht `clave` und markiert sie als verschmutzt. |
| `Vista * obtenerVista(const std::string & clave)` | Gibt die mit `clave` verknüpfte Ansicht zurück und erstellt sie mit einem neuen `RenderTarget`, falls sie nicht existiert. Sind bereits `kMaxVistas` Ansichten vorhanden, werden alle verworfen, bevor die neue erstellt wird. |
| `void configurarLuces()` | Konfiguriert im eigenen Renderer zwei feste gerichtete Lichter, ein warmes Hauptlicht von oben links und ein kühles Fülllicht von rechts, zusammen mit einem schwachen Umgebungslicht. |

#### `struct PreviewMaterial::Vista`

Vorschau eines Materials: sein `RenderTarget` mit der Farbtextur und das Kennzeichen, dass es neu gezeichnet werden muss, wahr beim Erstellen und nach jeder Invalidierung.

## Rendering/Render2D

2D- und Oberflächen-Renderdurchläufe. Zeichnet Sprites, Tilemaps und Partikel auf dem `IRenderBackend` mit Mesh- und Textur-Caches sowie das native Spiel-HUD über die Zeichenliste von ImGui.

### [`Rendering/Render2D/ParticulasRenderer.h`](../../FunshiEngineGL/src/Rendering/Render2D/ParticulasRenderer.h)

#### `class Rendering::ParticulasRenderer`

Render-Durchlauf für Partikel: erhält ein `SistemaParticulas`, gruppiert die lebenden Partikel nach Profil und Textur, baut zur Kamera ausgerichtete Billboards auf und zeichnet sie als Batches mit eigenem VBO, die zwischen Frames erhalten bleiben. Zeichnet zuerst die Gruppen mit Alpha-Mischung (von hinten nach vorne sortiert) und dann die additiven, ohne Tiefe zu schreiben.

| Funktion | Beschreibung |
|---|---|
| `bool inicializar()` | Holt den Shader `particulas` vom Shader-Manager, falls er noch nicht vorhanden ist. Gibt `false` zurück, wenn das Backend oder der Manager fehlt oder das Holen des Shaders eine Ausnahme wirft (die im Log gemeldet wird). |
| `bool enlazarTextura(const PerfilParticula * perfil,const std::string & texturaOverride=std::string ())` | Löst die Ersatztextur oder die des Profils gegen den Asset-Ordner auf, lädt sie beim ersten Mal mit Mipmaps auf die GPU hoch (pro Bild zwischengespeichert) und bindet sie an Einheit 0. Gibt `false` zurück, wenn keine Textur oder kein Texturmanager vorhanden ist oder das Laden fehlschlägt; fehlgeschlagene Pfade werden nicht erneut versucht. |
| `ParticulasRenderer()` | Standardkonstruktor: ohne Backend, Verwaltungen, shader, Batches oder Texturen. |
| `~ParticulasRenderer()` | Gibt Batches, Texturen und Shader durch Aufruf von `destruir()` frei. |
| `void setBackend(Backend::IRenderBackend * backend)` | Weist das Render-Backend zu, mit dem die Batches erstellt und gezeichnet werden. |
| `void setGestorShaders(GestorShaders * gestor)` | Weist den Shader-Manager zu, aus dem das Partikelprogramm bezogen wird. |
| `void setTextureManager(TextureManager * manager)` | Weist den Bild-Manager zu, der zum Laden der Texturen der Profile verwendet wird. |
| `void dibujar(const SistemaParticulas & sistema,const float view[16],const float projection[16])` | Zeichnet die lebenden Partikel: gruppiert sie nach Profil und Textur, sortiert die mit Alpha-Blending nach Tiefe, erzeugt die zur Kamera ausgerichteten Quads (mit der Atlasregion, wenn das Profil mehrere Bilder hat), erstellt oder aktualisiert den Batch des Profils und zeichnet ihn mit Alpha- oder additivem Blending, Tiefentest und ohne Tiefenschreiben; anschließend wird der Blending-Zustand wiederhergestellt. Die Gruppen werden mit dem Schlüssel (Profilindex, Pfad-ID) jedes Partikels gebildet, ohne den Pfad zu kopieren, und in der Reihenfolge von `grupoAntes` gezeichnet. |
| `static bool grupoAntes(const PerfilParticula * perfilA,const std::string & rutaA,const PerfilParticula * perfilB,const std::string & rutaB)` | Gibt an, ob Gruppe A innerhalb eines Durchlaufs vor Gruppe B gezeichnet wird: nach Profiladresse (Null zuerst) und dann nach eigenem Texturpfad (leer zuerst). In dieser Reihenfolge mischen sich die Gruppen untereinander. |
| `void limpiarEscena()` | Zerstört im Backend die Partikel-Batches und leert die Caches für Batches, Texturen und fehlgeschlagene Pfade, wobei der Shader erhalten bleibt. Leert außerdem die Gruppen des Frames. |
| `void destruir()` | Gibt Batches und Texturen mit `limpiarEscena()` frei und lässt den Shader los. |

#### `struct Rendering::ParticulasRenderer::Lote`

Geometrie-Batch eines Partikelprofils: das Handle des buffers im Backend und die Anzahl der hochgeladenen Vertices.

#### `struct Rendering::ParticulasRenderer::Grupo`

Gruppe von Partikeln des Frames mit gleichem Profil und gleicher eigener Textur: das Profil, der Pfad und die Partikel. Die Gruppen werden zwischen Frames wiederverwendet.

### [`Rendering/Render2D/SpriteRenderer.h`](../../FunshiEngineGL/src/Rendering/Render2D/SpriteRenderer.h)

#### `struct Rendering::SpriteDraw`

Flache Daten eines zu zeichnenden Sprites: Zeiger auf die Modell-, Ansichts- und Projektionsmatrizen, Texturpfad (kann für einfarbige Darstellung null sein), RGBA-Tönung, Größe in Welteinheiten, UV-Region und ob Nearest-Neighbor-Filterung verwendet wird.

#### `class Rendering::SpriteRenderer`

2D-Sprite-Durchlauf: zeichnet auf dem `IRenderBackend` ein texturiertes, unbeleuchtetes Einheits-Quad mit dem shader `sprite`, skaliert auf die Größe des Sprites. Erzeugt Mesh und shader einmalig und cacht die GPU-Texturen nach Bild und Filter; zeichnet mit Alpha-Mischung, Tiefentest und ohne Tiefe zu schreiben.

| Funktion | Beschreibung |
|---|---|
| `SpriteRenderer()` | Standardkonstruktor: ohne Backend, shader, Mesh oder Texturen. |
| `~SpriteRenderer()` | Standarddestruktor; die GPU-Ressourcen werden explizit mit `destruir()` freigegeben. |
| `SpriteRenderer(const SpriteRenderer &) = delete` | Gelöschter Kopierkonstruktor: `SpriteRenderer` kann nicht kopiert werden. |
| `SpriteRenderer & operator =(const SpriteRenderer &) = delete` | Gelöschter Kopierzuweisungsoperator: `SpriteRenderer` kann nicht kopiert werden. |
| `void setTextureManager(TextureManager * textureManager)` | Weist den Manager für gemeinsam genutzte Bilder zu; ohne ihn werden die Sprites als einfarbige Fläche gezeichnet. |
| `void setBackend(Rendering::Backend::IRenderBackend & backend)` | Weist das Render-Backend zu, mit dem die GPU-Ressourcen erstellt, gezeichnet und zerstört werden. |
| `void setGestorShaders(Rendering::GestorShaders * gestorShaders)` | Weist den Shader-Manager zu; ohne ihn erhält der Renderer kein Programm und zeichnet nicht. |
| `bool dibujar(const SpriteDraw & sprite)` | Zeichnet das Sprite: initialisiert bei Bedarf die Pipeline, bindet seine Textur (oder verwendet eine Volltonfarbe, wenn keine vorhanden ist oder sie nicht lädt), skaliert das Modell nach der Größe und setzt Matrizen, UV-Region und Tönung; zeichnet das Quad mit Alpha-Blending und ohne Tiefenschreiben. Gibt `false` zurück, wenn Matrizen fehlen oder die Pipeline nicht verfügbar ist. |
| `bool dibujarLote(const SpriteDraw * sprites,std::size_t cantidad)` | Zeichnet `cantidad` aufeinanderfolgende Sprites mit gemeinsamem Texturpfad, Filter, Bereich und Tönung sowie gleicher Ansicht und Projektion. Mit Instanzierung im Backend gehen sie in einen einzigen Zeichenaufruf, mit der Matrix jedes Sprites (mit seiner Größe) als Instanzattribut und `uInstanciado` auf 1; die Kopien werden in der Reihenfolge des Arrays gerastert. Ohne Instanzierung oder mit nur einem Sprite zeichnet sie sie einzeln mit `dibujar`. Sie lässt `uInstanciado` auf 0 und gibt `false` zurück, wenn keines gezeichnet wurde. |
| `bool dibujarSilueta(const SpriteDraw & sprite,ShaderProgram & programa)` | Zeichnet dasselbe Quad des Sprites mit seiner Region, Tönung und Textur in Einheit 0, aber mit dem empfangenen Programm, für die Auswahlhervorhebung. Gibt `false` zurück, wenn Matrizen fehlen oder die Pipeline nicht verfügbar ist. |
| `void destruir()` | Zerstört das Mesh des Quads im Backend, gibt die zwischengespeicherten Texturen frei und lässt den Shader los. |
| `bool inicializar()` | Initialisiert das Backend, holt den Shader `sprite` und erstellt das Mesh des 2D-Quads, jeweils nur einmal. Gibt `false` zurück, wenn das Backend oder der Manager fehlt, der Shader nicht verfügbar ist (kein erneuter Versuch) oder das Mesh nicht erstellt werden konnte. |
| `bool enlazarTextura(const std::string & path,bool filtroCercano)` | Holt die GPU-Textur des Pfads und bindet sie an Einheit 0 des Shaders. Gibt `false` zurück, wenn sie nicht geladen werden konnte. |
| `TextureGL * texturaGpu(const std::string & path,bool filtroCercano)` | Gibt die GPU-Textur des Bildes des Pfads (gegen die Assets aufgelöst) mit dem angeforderten Filter zurück und lädt sie beim ersten Mal hoch; leert den Cache, wenn sich die Version des Bild-Managers geändert hat. Gibt `nullptr` zurück, wenn kein Pfad, Manager oder Backend vorhanden ist oder das Laden fehlschlägt (der Pfad wird nicht erneut versucht). |

### [`Rendering/Render2D/TilemapRenderer.h`](../../FunshiEngineGL/src/Rendering/Render2D/TilemapRenderer.h)

#### `struct Rendering::TilemapDraw`

Flache Daten einer zu zeichnenden Tilemap: Instanz-ID, Revision, die sich beim Bearbeiten ändert, auf der CPU gebackenes Mesh, Pfad des Atlas, Modell-, Ansichts- und Projektionsmatrizen sowie RGBA-Tönung.

#### `class Rendering::TilemapRenderer`

2D-Tilemap-Durchlauf: lädt das gebackene Mesh jeder Tilemap auf die GPU hoch, verwendet es wieder, solange sich seine Revision nicht ändert, und zeichnet es in einem einzigen Aufruf mit dem Sprite-shader und dem nach Bild zwischengespeicherten Atlas. Verwendet Alpha-Mischung, Tiefentest und schreibt keine Tiefe.

| Funktion | Beschreibung |
|---|---|
| `TilemapRenderer()` | Standardkonstruktor: ohne Backend, shader, Meshes oder Texturen. |
| `~TilemapRenderer()` | Standarddestruktor; die GPU-Ressourcen werden explizit mit `destruir()` freigegeben. |
| `TilemapRenderer(const TilemapRenderer &) = delete` | Gelöschter Kopierkonstruktor: `TilemapRenderer` kann nicht kopiert werden. |
| `TilemapRenderer & operator =(const TilemapRenderer &) = delete` | Gelöschter Kopierzuweisungsoperator: `TilemapRenderer` kann nicht kopiert werden. |
| `void setTextureManager(TextureManager * textureManager)` | Weist den Manager für gemeinsam genutzte Bilder zu, der zum Laden der Atlanten verwendet wird. |
| `void setBackend(Rendering::Backend::IRenderBackend & backend)` | Weist das Render-Backend zu, mit dem die GPU-Ressourcen erstellt, gezeichnet und zerstört werden. |
| `void setGestorShaders(Rendering::GestorShaders * gestorShaders)` | Weist den Shader-Manager zu; ohne ihn erhält der Renderer kein Programm und zeichnet nicht. |
| `bool dibujar(const TilemapDraw & draw)` | Stellt das Mesh auf der GPU sicher, bindet den Atlas (oder verwendet eine Volltonfarbe, wenn er nicht lädt), setzt Matrizen, vollständige UV-Region und Tönung und zeichnet das Mesh mit Tiefentest, Alpha-Blending und ohne Tiefenschreiben. Gibt `false` zurück, wenn Daten fehlen, das Mesh leer ist oder die Pipeline nicht verfügbar ist. |
| `void limpiarMallas()` | Zerstört im Backend alle zwischengespeicherten Meshes und leert den Cache. |
| `bool dibujarSilueta(const TilemapDraw & draw,ShaderProgram & programa)` | Zeichnet dasselbe gebackene Mesh und denselben Atlas der Tilemap mit dem empfangenen Programm, für die Auswahlhervorhebung. Gibt `false` zurück, wenn Daten fehlen oder das Mesh nicht verfügbar ist. |
| `void destruir()` | Gibt die zwischengespeicherten Meshes, die Texturen und den Shader frei. |
| `bool inicializar()` | Initialisiert das Backend und holt den Shader `sprite`, jeweils nur einmal. Gibt `false` zurück, wenn das Backend oder der Manager fehlt oder der Shader nicht verfügbar ist (kein erneuter Versuch). |
| `bool enlazarTextura(const std::string & path)` | Holt die GPU-Textur des Atlas und bindet sie an Einheit 0 des Shaders. Gibt `false` zurück, wenn sie nicht geladen werden konnte. |
| `TextureGL * texturaGpu(const std::string & path)` | Gibt die GPU-Textur des Atlas (gegen die Assets aufgelöst) mit Nearest-Neighbor-Filterung zurück und lädt sie beim ersten Mal hoch; leert den Cache, wenn sich die Version des Bild-Managers geändert hat. Gibt `nullptr` zurück, wenn kein Pfad, Manager oder Backend vorhanden ist oder das Laden fehlschlägt (der Pfad wird nicht erneut versucht). |
| `bool asegurarMalla(std::uint64_t id,const Mesh & malla,std::uint64_t revision,Backend::Handle & outMalla,int & outIndices)` | Gibt in `outMalla` und `outIndices` das zwischengespeicherte Mesh der Tilemap zurück, wenn Revision und Indexanzahl übereinstimmen; andernfalls zerstört sie das vorherige und lädt das neue hoch. Gibt `false` zurück, wenn das Mesh leer ist oder nicht erzeugt werden konnte (in diesem Fall wird es nicht zwischengespeichert). |

#### `struct Rendering::TilemapRenderer::MallaCacheada`

Eintrag des Tilemap-Mesh-Caches: Handle des Meshes im Backend, Revision, mit der es hochgeladen wurde, und Anzahl der Indizes.

### [`Rendering/Render2D/UIRenderer.h`](../../FunshiEngineGL/src/Rendering/Render2D/UIRenderer.h)

#### `class UIRenderer`

Zeichnet die native Spieloberfläche (HUD) mit der Zeichenliste von ImGui: übersetzt jedes bereits platzierte Widget der `LienzoUI` (Panels, Bilder, Beschriftungen, Schaltflächen, Schieberegler, Kontrollkästchen und Dropdowns) in Primitive und verwendet dabei den Interaktionszustand des `SistemaUI`. Lädt die Bilder einmal pro Pfad auf die GPU hoch und cacht sie.

| Funktion | Beschreibung |
|---|---|
| `explicit UIRenderer(Rendering::Backend::IRenderBackend & backend)` | Speichert die Referenz auf das Render-Backend, das zum Hochladen und Zerstören von Texturen verwendet wird. |
| `~UIRenderer()` | Zerstört die gecachten GPU-Texturen mit `limpiarTexturas()`. |
| `UIRenderer(const UIRenderer &) = delete` | Gelöschter Kopierkonstruktor: `UIRenderer` kann nicht kopiert werden. |
| `UIRenderer & operator =(const UIRenderer &) = delete` | Gelöschter Kopierzuweisungsoperator: `UIRenderer` kann nicht kopiert werden. |
| `void setTextureManager(TextureManager * manager)` | Weist den Bild-Manager der Szene zu; mit `nullptr` werden die Bild-Widgets nicht gezeichnet. |
| `void limpiarTexturas()` | Zerstört im Backend alle zwischengespeicherten 2D-Texturen und leert den Cache. |
| `void dibujar(const LienzoUI & lienzo,const SistemaUI & sistema,ImDrawList * dibujo,float origenX=0.0f,float origenY=0.0f,float escala=1.0f)` | Zeichnet in die `ImDrawList` die sichtbaren Widgets der Leinwand, um den Ursprung verschoben und skaliert, mit ihrem Erscheinungsbild entsprechend dem Interaktionszustand des Systems (Hervorhebung, gedrückt, Wert, markiert, Auswahl); in einem zweiten Durchlauf werden die Listen der geöffneten Dropdowns darüber gezeichnet. Tut nichts, wenn die Liste null ist oder die Leinwand kein berechnetes Layout hat. |
| `ImTextureID texturaDe(const std::string & ruta)` | Gibt die ImGui-Texturkennung des Bildes des Pfads zurück und lädt es beim ersten Mal mit Mipmaps auf die GPU hoch. Gibt `ImTextureID_Invalid` zurück, wenn kein Pfad oder Manager vorhanden ist oder das Bild nicht geladen oder hochgeladen werden kann (das fehlgeschlagene Ergebnis bleibt gecacht). |

### [`Rendering/Render2D/UIRenderer.cpp`](../../FunshiEngineGL/src/Rendering/Render2D/UIRenderer.cpp)

#### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `ImU32 colorU32(const ColorUI & color)` | Wandelt eine `ColorUI` mit Komponenten von 0 bis 1 (begrenzt) in die gepackte 32-Bit-Farbe von ImGui um. |
| `float tamanoTextoEfectivo(const WidgetUI & widget)` | Gibt die Textgröße des Widgets zurück oder die Größe der aktiven ImGui-Schriftart, wenn sie 0 oder kleiner ist. |

## Rendering/Shaders

Verwaltung der GLSL-Shader-Programme der Engine. `GestorShaders` registriert die in die Binärdatei eingebetteten Quelltexte und kompiliert bei Bedarf ein nach Namen gemeinsam genutztes Programm, `PreprocesadorShaders` löst auf der CPU die Direktiven `#include "nombre"` gegen registrierte Fragmente auf, `AdaptadorGlslEs3` wandelt bei Kompilierungen für OpenGL ES GLSL 3.30 in GLSL ES 3.00 um, und `ShaderProgram` umhüllt das Handle des Programms mit einem Uniform-Cache. Fehler werden über die Ausnahmehierarchie von `ShaderException.h` gemeldet.

### [`Rendering/Shaders/AdaptadorGlslEs3.h`](../../FunshiEngineGL/src/Rendering/Shaders/AdaptadorGlslEs3.h)

#### `class Rendering::AdaptadorGlslEs3`

Statisches Hilfsmittel, das GLSL-330-Core-Quelltexte an das unter Android und in Builds mit `FUNSHI_GLES3` verwendete Profil OpenGL ES 3.00 anpasst: ersetzt die Direktive `#version` und fügt die vorgeschriebenen Qualifizierer `precision highp` ein.

| Funktion | Beschreibung |
|---|---|
| `static std::string adaptar(const std::string & glsl330)` | Gibt den Quelltext zurück, bei dem die erste `#version`-Zeile durch `#version 300 es` ersetzt ist, gefolgt von den `precision highp`-Deklarationen für `float`, `int` und die verwendeten Sampler-Typen; entfernt die abschließenden `\r` jeder Zeile. Hat der Quelltext kein `#version`, stellt sie beides dem Originaltext voran. |
| `static bool esValidoEs3(const std::string & fuente)` | Gibt `true` zurück, wenn `fuente` `#version 300 es` und `precision highp float;` enthält und `#version 330` nicht enthält. |

### [`Rendering/Shaders/GestorShaders.h`](../../FunshiEngineGL/src/Rendering/Shaders/GestorShaders.h)

#### `class Rendering::GestorShaders`

Besitzer der shader-Programme der Engine. Speichert nach Namen die Vertex- und Fragment-Quelltexte und die einbindbaren Fragmente und kompiliert jedes Programm, wenn es zum ersten Mal angefordert wird, um es danach über `std::shared_ptr` gemeinsam zu nutzen; erhält das `IRenderBackend` per Injektion.

| Funktion | Beschreibung |
|---|---|
| `explicit GestorShaders(Backend::IRenderBackend & backend)` | Speichert die Referenz auf das Render-Backend und registriert die eingebauten shader und Fragmente der Engine, ohne einen davon zu kompilieren. |
| `void registrarFragmento(const std::string & nombre,std::string fuente)` | Registriert oder ersetzt das GLSL-Fragment `nombre`, damit Shader es mit `#include "nombre"` einbinden. |
| `void registrarShader(const std::string & nombre,std::string vertex,std::string fragment)` | Registriert oder ersetzt die Vertex- und Fragment-Quelltexte des Shaders `nombre`; kompiliert nicht und invalidiert kein bereits kompiliertes Programm mit diesem Namen. |
| `std::shared_ptr<ShaderProgram> obtener(const std::string & nombre)` | Gibt das Programm `nombre` zurück und kompiliert und speichert es beim ersten Mal nach dem Vorverarbeiten seiner Includes. Wirft `ShaderIncludeException`, wenn der Name nicht registriert ist oder ein Include fehlschlägt, und leitet Kompilierungs- oder Linkausnahmen weiter, ohne einen Eintrag im Cache zu hinterlassen. |
| `bool tiene(const std::string & nombre) const` | Gibt `true` zurück, wenn ein Shader mit diesem Namen registriert ist, ob kompiliert oder nicht. |
| `void invalidar()` | Verwirft alle kompilierten Programme aus dem Cache; die folgenden `obtener` kompilieren sie erneut. Wer einen `shared_ptr` behält, hält sein Programm am Leben. |
| `void olvidar(const std::string & nombre)` | Verwirft nur das kompilierte Programm `nombre` aus dem Cache, das beim nächsten `obtener` neu kompiliert wird. |
| `std::size_t cantidadProgramas() const` | Gibt die Anzahl der kompilierten Programme im Cache zurück. |
| `void registrarIncorporados()` | Registriert die Fragmente (`iluminacion`, `resaltado_mascara`, `efecto_comun`) und die eingebetteten Shader der Engine: Mesh, Terrain, Linie, Sprite, Partikel, 3D-UI, Himmel, Cubemap, Tiefe für Schatten, Auswahlhervorhebung, Kopie auf den Bildschirm, Hi-Z-Reduktion, Impostoren und den Durchreich-Bildschirmeffekt. |

### [`Rendering/Shaders/PreprocesadorShaders.h`](../../FunshiEngineGL/src/Rendering/Shaders/PreprocesadorShaders.h)

#### `class Rendering::PreprocesadorShaders`

Statischer GLSL-Präprozessor, der auf der CPU die `#include "nombre"` gegen eine Zuordnung eingebetteter Fragmente auflöst, nach Quelle nummerierte `#line`-Direktiven einfügt und Zyklen sowie übermäßige Verschachtelung erkennt. Die `#include <...>` bleiben unverändert.

| Funktion | Beschreibung |
|---|---|
| `static std::string preprocesar(const std::string & fuente,const Fragmentos & fragmentos)` | Gibt die zusammengesetzte Quelle mit allen aufgelösten Includes zurück (der Shader ist Quelle 0, und jedes Fragment erhält eine Nummer ab 1); bei Builds für OpenGL ES wird sie zusätzlich mit `AdaptadorGlslEs3` angepasst. Wirft `ShaderIncludeException` bei einem nicht existierenden Include, einem Zyklus oder einer Verschachtelung tiefer als 16. |

### [`Rendering/Shaders/PreprocesadorShaders.cpp`](../../FunshiEngineGL/src/Rendering/Shaders/PreprocesadorShaders.cpp)

#### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `std::string recortar(const std::string & texto)` | Gibt `texto` ohne Leerzeichen, Tabulatoren und Zeilenumbrüche am Anfang und am Ende zurück; gibt eine leere Zeichenkette zurück, wenn es nur diese Zeichen enthält. |
| `std::string nombreDeInclude(const std::string & linea)` | Beginnt `linea` mit `#include`, gefolgt von einem Namen in doppelten Anführungszeichen, wird dieser Name zurückgegeben; andernfalls, einschließlich `#include <...>`, eine leere Zeichenkette. |
| `std::size_t contarLineas(const std::string & texto)` | Gibt die Anzahl der Zeichen `\n` in `texto` zurück. |
| `std::string preprocesarInterno(const std::string & fuente,const PreprocesadorShaders::Fragmentos & fragmentos,std::unordered_set<std::string> & enCurso,NumerosFuente & numeros,int profundidad,const std::string & nombreOrigen)` | Ersetzt rekursiv jedes `#include "nombre"` in `fuente` durch das entsprechende Fragment, umgeben von einem Kommentar mit seiner Quellnummer und `#line`-Direktiven, die die ursprüngliche Nummerierung erhalten. Wirft `ShaderIncludeException`, wenn das Fragment nicht existiert, ein Include-Zyklus vorliegt oder die maximale Tiefe von 16 überschritten wird. |

### [`Rendering/Shaders/ShaderException.h`](../../FunshiEngineGL/src/Rendering/Shaders/ShaderException.h)

#### `class ShaderUnavailableException`

Von `RuntimeException` abgeleitete Ausnahme, die angibt, dass die modernen OpenGL-Funktionen für shader und VAO nicht verfügbar sind.

| Funktion | Beschreibung |
|---|---|
| `ShaderUnavailableException()` | Konstruiert die Ausnahme mit einer festen Meldung, die angibt, dass die OpenGL-Funktionen für shader und VAO nicht geladen werden konnten. |

#### `class ShaderCompileException`

Von `RuntimeException` abgeleitete Ausnahme, die angibt, dass eine shader-Stufe nicht kompiliert wurde; die Meldung enthält die Stufe und das Log des Treibers.

| Funktion | Beschreibung |
|---|---|
| `ShaderCompileException(const std::string & stage,const std::string & infoLog)` | Konstruiert die Ausnahme mit einer Meldung, die die Stufe `stage` benennt, und fügt das Kompilierungslog `infoLog` an. |

#### `class ShaderLinkException`

Von `RuntimeException` abgeleitete Ausnahme, die angibt, dass das shader-Programm nicht gelinkt werden konnte; die Meldung enthält das Log des Treibers.

| Funktion | Beschreibung |
|---|---|
| `ShaderLinkException(const std::string & infoLog)` | Konstruiert die Ausnahme mit einer Link-Fehlermeldung, an die das Log `infoLog` angefügt wird. |

#### `class ShaderIncludeException`

Von `RuntimeException` abgeleitete Ausnahme für Fehler beim Zusammenstellen des Quelltexts eines shaders: nicht registrierter shader-Name, nicht vorhandenes Include, zyklisches Include oder übermäßige Verschachtelung.

| Funktion | Beschreibung |
|---|---|
| `explicit ShaderIncludeException(const std::string & mensaje)` | Konstruiert die Ausnahme mit der angegebenen Meldung. |

### [`Rendering/Shaders/ShaderProgram.h`](../../FunshiEngineGL/src/Rendering/Shaders/ShaderProgram.h)

#### `class ShaderProgram`

RAII-shader-Programm: wird mit `fromSource` über ein injiziertes `IRenderBackend` erzeugt und gibt das Handle im Destruktor frei. Ist nur verschiebbar; seine Uniform-Setter cachen die Locations (gesucht mit dem Namen in der übergebenen Form, ohne Strings zu erzeugen), lösen indizierte Uniforms in Tabellen pro Programm auf und lassen den Aufruf an das Backend aus, wenn der Wert bereits im aktiven Programm geladen ist.

| Funktion | Beschreibung |
|---|---|
| `bool yaSubido(int loc,std::uint8_t tipo,const void * datos,std::size_t bytes)` | Gibt `true` zurück, wenn dieses Programm das aktive ist und die Location `loc` bereits denselben Typ und dieselben Bytes hat; andernfalls wird der neue Wert notiert und `false` zurückgegeben. Bei einem anderen aktiven Programm oder bei `loc` größer oder gleich 1024 wird `false` zurückgegeben, ohne zu notieren. |
| `int findUniform(const char * name) const` | Gibt die Location des Uniforms `name` zurück, wobei sie im Cache mit dem Namen in der übergebenen Form gesucht wird (ohne einen `std::string` zu erzeugen) und nur beim ersten Mal beim Backend abgefragt wird; gibt -1 zurück, wenn der Name null ist, das Uniform nicht existiert oder das Programm ungültig ist. |
| `Rendering::Backend::IRenderBackend & backend() const` | Gibt das Render-Backend zurück, mit dem das Programm erzeugt wurde. |
| `ShaderProgram() = default` | Privater Standardkonstruktor: Programm mit ungültigem Handle und ohne Backend; wird nur von `fromSource` verwendet. |
| `~ShaderProgram()` | Zerstört das Programm im Backend, wenn es gültig ist, und hebt seine Registrierung als aktives Programm auf, falls es das aktive war. |
| `ShaderProgram(const ShaderProgram &) = delete` | Gelöschter Kopierkonstruktor: `ShaderProgram` kann nicht kopiert werden. |
| `ShaderProgram & operator =(const ShaderProgram &) = delete` | Gelöschter Kopierzuweisungsoperator: `ShaderProgram` kann nicht kopiert werden. |
| `ShaderProgram(ShaderProgram && other)` | Move-Konstruktor: übernimmt Handle, Backend und Caches von `other` (Locations, indizierte Tabellen und Werte), das mit ungültigem Handle, ohne Backend und mit leeren Caches zurückbleibt. |
| `ShaderProgram & operator =(ShaderProgram && other)` | Move-Zuweisung: zerstört das eigene Programm, falls gültig, übernimmt Handle und Backend von `other`, das ungültig wird, und leert die Caches für Locations, indizierte Tabellen und Werte beider. Gibt `*this` zurück. |
| `static ShaderProgram fromSource(Rendering::Backend::IRenderBackend & backend,const char * vertexSource,const char * fragmentSource)` | Kompiliert und linkt mittels `backend.createProgram` ein Programm mit den Vertex- und Fragment-Quelltexten und gibt es zurück; setzt die Registrierung des aktiven Programms zurück. Leitet die vom Backend ausgelösten Ausnahmen wegen Kompilierung, Linken oder fehlender Unterstützung weiter. |
| `Rendering::Backend::Handle getProgramId() const` | Gibt das Handle des Programms im Backend zurück. |
| `bool isValid() const` | Gibt `true` zurück, wenn das Handle des Programms gültig ist. |
| `void use() const` | Aktiviert das Programm im Backend und registriert es als aktives Programm; tut nichts, wenn das Handle ungültig ist. |
| `static void unbind(Rendering::Backend::IRenderBackend & backend)` | Hinterlässt die Pipeline des Backends ohne aktives Programm und löscht die Registrierung des aktiven Programms. |
| `const int * ubicacionesIndexadas(const char * formato,int cantidad) const` | Gibt die Locations der Uniforms zurück, die `formato` (ein `printf`-Format mit einem `%d`) mit den Indizes 0 bis `cantidad`-1 bildet, zum Beispiel `uLightTypes[%d]` oder `uShadowMap%d`. Sie werden einmal pro Programm und Format mit derselben Suche nach Namen aufgelöst; die im Programm fehlenden sind -1. Der Zeiger bleibt gültig, solange dasselbe Format nicht mit mehr Indizes angefordert und diesem Objekt kein anderes Programm zugewiesen wird. |
| `void setMat4En(int location,const glm::mat4 & value)` | Lädt eine 4x4-Matrix in eine bereits aufgelöste Location; tut nichts, wenn sie -1 ist oder diesen Wert schon hat. |
| `void setVec3En(int location,const glm::vec3 & value)` | Lädt einen Vektor mit drei Komponenten in eine bereits aufgelöste Location; tut nichts, wenn sie -1 ist oder diesen Wert schon hat. |
| `void setFloatEn(int location,float value)` | Lädt einen Float in eine bereits aufgelöste Location; tut nichts, wenn sie -1 ist oder diesen Wert schon hat. |
| `void setIntEn(int location,int value)` | Lädt eine ganze Zahl in eine bereits aufgelöste Location; tut nichts, wenn sie -1 ist oder diesen Wert schon hat. |
| `void setMat4(const char * name,const glm::mat4 & value)` | Lädt eine 4x4-Matrix in die Uniform `name`; tut nichts, wenn die Uniform nicht existiert oder bereits diesen Wert hat. |
| `void setMat4Array(const char * name,const glm::mat4 * values,int count)` | Lädt `count` 4x4-Matrizen in die Array-Uniform `name`, ohne Wert-Cache; tut nichts, wenn `values` null ist, `count` nicht positiv ist oder die Uniform nicht existiert. |
| `void setMat3(const char * name,const glm::mat3 & value)` | Lädt eine 3x3-Matrix in die Uniform `name`; tut nichts, wenn die Uniform nicht existiert oder bereits diesen Wert hat. |
| `void setVec2(const char * name,float x,float y)` | Lädt einen Vektor mit zwei Komponenten in die Uniform `name`; tut nichts, wenn die Uniform nicht existiert oder bereits diesen Wert hat. |
| `void setVec3(const char * name,const glm::vec3 & value)` | Lädt einen Vektor mit drei Komponenten in die Uniform `name`; tut nichts, wenn die Uniform nicht existiert oder bereits diesen Wert hat. |
| `void setVec4(const char * name,const float * value)` | Lädt die vier Floats, auf die `value` zeigt, in die Uniform `name`; tut nichts, wenn `value` null ist, die Uniform nicht existiert oder bereits diesen Wert hat. |
| `void setFloat(const char * name,float value)` | Lädt einen Float in die Uniform `name`; tut nichts, wenn die Uniform nicht existiert oder bereits diesen Wert hat. |
| `void setInt(const char * name,int value)` | Lädt eine Ganzzahl in die Uniform `name`; tut nichts, wenn die Uniform nicht existiert oder bereits diesen Wert hat. |

#### `struct ShaderProgram::ValorUniform`

Zuletzt in eine Uniform-Location hochgeladener Wert: ein Typcode (0, wenn kein Wert bekannt ist) und bis zu 16 floats an Daten.

## Rendering/Sombras

Schattendurchlauf des Renderers: Wählt bis zu vier Lichter mit aktiver Komponente `Sombras` aus, berechnet ihre Lichtmatrizen, erstellt die 2D- oder Cubemap-Tiefenmaps im Backend und zeichnet darin die Geometrie und die Terrains, die das Volumen jedes Lichts berühren. Verwendet Maps wieder, deren Signatur sich nicht geändert hat, trennt die gecachte statische Geometrie von der dynamischen und lädt die Projektoren und ihre Texturen in den Mesh-Shader hoch.

### [`Rendering/Sombras/CacheSombras.h`](../../FunshiEngineGL/src/Rendering/Sombras/CacheSombras.h)

#### `class Rendering::FirmaSombra`

Kumulative 64-Bit-Signatur des Inhalts, der in eine Shadow-Map eingeht (Lichtmatrizen, Meshes, Terrains, Auflösung und Textur); zwei gleiche Signaturen erzeugen dieselbe Tiefe. Kann als ungültig markiert werden, wenn sich der Inhalt von selbst ändert.

| Funktion | Beschreibung |
|---|---|
| `void agregar(std::uint64_t valor)` | Mischt einen 64-Bit-Wert mit einer Streufunktion vom Typ splitmix in die Signatur ein, sodass die Reihenfolge der Werte eine Rolle spielt. |
| `void agregar(const float * valores,int cantidad)` | Mischt die Bits jedes der `cantidad` floats des Vektors in die Signatur ein. |
| `void agregar(const void * puntero)` | Mischt die Adresse des Zeigers in die Signatur ein. |
| `void invalidar()` | Markiert die Signatur als ungültig, damit die entsprechende Map nicht im Cache gespeichert wird. |
| `bool valida() const` | Gibt `true` zurück, wenn die Signatur nicht invalidiert wurde. |
| `std::uint64_t valor() const` | Gibt den akkumulierten Wert der Signatur zurück. |

#### `class Rendering::CacheSombras`

Cache des Inhalts jedes Shadow-Map-Slots: speichert pro Slot die Signatur, mit der gezeichnet wurde, um zu wissen, ob er ohne erneutes Zeichnen wiederverwendet werden kann.

| Funktion | Beschreibung |
|---|---|
| `bool vigente(int slot,const FirmaSombra & firma) const` | Gibt `true` zurück, wenn der Slot gültig ist und bereits mit genau dieser Signatur gezeichnet wurde; eine ungültige Signatur ist niemals aktuell. |
| `void recordar(int slot,const FirmaSombra & firma)` | Registriert, dass der Slot mit der Signatur gezeichnet wurde, und vergrößert den Cache bei Bedarf; eine ungültige Signatur lässt den Slot ohne Gültigkeit. |
| `void olvidar(int slot)` | Markiert den Slot als nicht aktuell. |
| `void olvidarDesde(int slot)` | Entfernt die Einträge ab dem angegebenen Slot. |
| `void olvidarTodo()` | Entfernt alle Einträge aus dem Cache. |

#### `struct Rendering::CacheSombras::Slot`

Eintrag des Schatten-Caches: ob er gültig ist, und die Signatur, mit der der Slot gezeichnet wurde.

### [`Rendering/Sombras/MapaSombras.h`](../../FunshiEngineGL/src/Rendering/Sombras/MapaSombras.h)

#### `enum Rendering::TipoLuzProyector`

Lichttyp, der Schatten werfen kann: `Direccional`, `Spot` oder `Puntual`.

#### `struct Rendering::CandidatoProyector`

Licht als Kandidat für den Schattenwurf mit den Einstellungen seiner Komponente `Sombras`: Position, Richtung, Typ, Index des Lichts in den Uniforms, Auflösung, Radius des gerichteten Frustums, Reichweite, Bias, Stärke und Cutoff-Winkel des Spots.

#### `struct Rendering::ProyectorSombra`

Ausgewählter Schattenwerfer: Lichtmatrix (oder eine pro Cubemap-Seite bei Punktlichtern), Lichtindex, Auflösung, Bias, Stärke, Position und Reichweite des Lichts, Texelgröße in der Welt, Tangens des halben Sichtfelds und Textur der Map. Seine Position in der ausgewählten Liste ist sein Slot im Mesh-shader.

#### `struct Rendering::ResultadoSeleccion`

Ergebnis der Auswahl der Schattenwerfer: wie viele ausgewählt wurden und wie viele wegen des Limits ausgeschlossen blieben.

#### `class Rendering::AvisoLimiteProyectores`

Entscheidet, wann vor Lichtern mit Schatten gewarnt wird, die wegen des Map-Limits ausgeschlossen bleiben: Es wird gewarnt, wenn sich die Anzahl der Ausgeschlossenen ändert und nicht 0 ist; nach der Rückkehr zu 0 wird beim nächsten Überschreiten des Limits erneut gewarnt.

| Funktion | Beschreibung |
|---|---|
| `bool debeAvisar(int porLimite)` | Erhält die Anzahl der im Frame ausgeschlossenen Lichter und gibt `true` zurück, wenn sie von der vorherigen abweicht und größer als 0 ist. Merkt sich die Anzahl für den nächsten Frame. |

#### `class Rendering::MapaSombras`

Besitzer der Tiefenziele der Shadow-Maps im Backend: erzeugt pro Slot eine 2D- oder Cubemap-Map, wenn sie fehlt oder sich ihre Auflösung oder ihr Typ ändert, und gibt die nicht mehr verwendeten frei.

| Funktion | Beschreibung |
|---|---|
| `explicit MapaSombras(Backend::IRenderBackend & backend)` | Erzeugt die Verwaltung ohne Maps, dem Render-Backend zugeordnet. |
| `~MapaSombras()` | Zerstört im Backend alle erstellten Tiefenziele. |
| `MapaSombras(const MapaSombras &) = delete` | Gelöschter Kopierkonstruktor: `MapaSombras` kann nicht kopiert werden. |
| `MapaSombras & operator =(const MapaSombras &) = delete` | Gelöschter Kopierzuweisungsoperator: `MapaSombras` kann nicht kopiert werden. |
| `bool preparar(int indice,int resolucion,bool esCubemap=false)` | Stellt sicher, dass der Slot eine Map mit dieser Auflösung und diesem Typ hat, und erstellt sie neu, falls sich etwas geändert hat. Gibt `false` zurück, wenn der Index negativ ist, die Auflösung nicht positiv ist oder das Backend das Ziel nicht erstellen kann. |
| `const Mapa & mapa(int indice) const` | Gibt die Map des Slots zurück oder eine leere Map, wenn der Index nicht vorbereitet ist. |
| `void liberarDesde(int indice)` | Zerstört die Maps ab dem angegebenen Slot und verkleinert die Liste. |
| `int activos() const` | Gibt die Anzahl der Map-Slots in der Liste zurück. |
| `void liberar(Mapa & entrada)` | Zerstört im Backend das Tiefenziel des Eintrags und lässt ihn leer. |

#### `struct Rendering::MapaSombras::Mapa`

Shadow-Map auf der GPU: Handle des Tiefenziels, Handle seiner Textur, ob es eine Cubemap ist, und seine Auflösung.

#### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `ResultadoSeleccion seleccionarProyectores(const CandidatoProyector * candidatos,int cantidad,int limite,const glm::vec3 & centroEscena,ProyectorSombra * salida,const glm::vec3 * limiteMin=nullptr,const glm::vec3 * limiteMax=nullptr)` | Durchläuft die Kandidaten der Reihe nach und berechnet bis `limite` in `salida` jeden Projektor: sechs Cubemap-Matrizen für Punktlichter, eine auf `centroEscena` zentrierte orthografische Matrix für gerichtete Lichter (die bei Angabe die Box der Szene umfasst) und eine perspektivische Matrix für Spots, zusammen mit der Texelgröße. Gibt die ausgewählten und die wegen des Limits verworfenen zurück. |
| `void aplicarTopesProyecto(CandidatoProyector & candidato,const ConfigRendimiento::Sombras & tope)` | Begrenzt die Auflösung des Kandidaten auf das Maximum des Projekts und begrenzt, falls eine Schattenentfernung konfiguriert ist, seine Reichweite und seinen Radius auf diesen Wert. |

### [`Rendering/Sombras/MapaSombras.cpp`](../../FunshiEngineGL/src/Rendering/Sombras/MapaSombras.cpp)

#### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `float texelPerspectiva(float campoGrados,float alcance,int resolucion)` | Gibt die ungefähre Größe eines Texels in Welteinheiten für eine perspektivische Projektion mit diesem Sichtfeld und dieser Auflösung zurück, gemessen bei der halben Reichweite. |
| `void profundidadesCaja(const glm::vec3 & centro,const glm::vec3 & direccion,const glm::vec3 & minimo,const glm::vec3 & maximo,float & profMin,float & profMax)` | Berechnet die minimale und maximale Tiefe der Ecken der Box (und des Mittelpunkts) entlang der Lichtrichtung, nach außen in Schritten von 8 Einheiten gerundet. |

### [`Rendering/Sombras/PasadaSombras.h`](../../FunshiEngineGL/src/Rendering/Sombras/PasadaSombras.h)

#### `class Rendering::PasadaSombras`

Schattendurchlauf eines Frames: sammelt die Lichter mit aktivem `Sombras`, priorisiert gerichtete Lichter und die dem Kamerafokus nächstgelegenen, bereitet die Maps vor, zeichnet von jedem Licht aus die Geometrie mit `Model` und die Terrains, die sein Volumen berühren, und übergibt die Schattenwerfer an den `MeshRenderer`. Verwendet unveränderte Maps anhand ihrer Signatur wieder und kombiniert, falls Tiefe kopiert werden kann, eine zwischengespeicherte statische Map mit dem Zeichnen der dynamischen Objekte.

| Funktion | Beschreibung |
|---|---|
| `explicit PasadaSombras(Backend::IRenderBackend & backend)` | Erzeugt den dem Backend zugeordneten Durchlauf mit den Verwaltungen für normale und statische Maps. |
| `void ejecutar(const Entrada & entrada,MeshRenderer & meshRenderer)` | Führt den Durchlauf aus: sammelt Kandidaten und Geometrie, rahmt das gerichtete Licht vor der Kamera ein, wählt bis zu 4 Projektoren, bereitet jede Map vor und zeichnet sie oder verwendet sie wieder, gibt überzählige Slots frei, stellt Framebuffer und Viewport des Fensters wieder her und übergibt die Projektoren an den `MeshRenderer`. Meldet über die Fehlerausgabe die wegen des Limits verworfenen Lichter, nur wenn sich ihre Anzahl ändert, und Maps, die nicht erstellt werden konnten. |
| `const std::vector<ProyectorSombra> & proyectores() const` | Gibt die Projektoren mit Map des letzten Frames zurück. |
| `int mallasDibujadas() const` | Gibt die Anzahl der im letzten Frame in den Maps gezeichneten Meshes zurück, wobei Flächen und Lichter addiert werden. |
| `void recogerCandidatos(const Entrada & entrada)` | Erstellt die Kandidatenliste mit den Lichtern, deren besitzendes Objekt die Komponente `Sombras` aktiv hat, unter Anwendung der Leistungsobergrenzen des Projekts. |
| `bool recogerGeometria(const Entrada & entrada)` | Durchläuft die aktiven Objekte und sammelt die Terrains mit Daten und die `Model`-Meshes der Hauptebene mit ihrer Matrix und ihrer Box in der Welt (lokale Box pro Mesh zwischengespeichert) und akkumuliert die Box der Szene, wobei für dynamische Objekte die Bounding Sphere verwendet wird. Gibt `false` zurück, wenn keine Geometrie vorhanden ist. |
| `void dibujarGeometria(MeshRenderer & meshRenderer,const glm::mat4 & matriz,const ProyectorSombra & proyector,FiltroGeometria filtro=FiltroGeometria::Todas)` | Zeichnet in die aktive Map die Tiefe der gefilterten Geometrie, die das Lichtvolumen berührt, mit LOD nach Abstand und Instancing gemäß der Konfiguration, markiert Animatoren als gezeichnet und zeichnet die Terrains. Schlägt eine Zeichnung fehl, wird die Map als unvollständig markiert. |
| `FirmaSombra firmaDe(const ProyectorSombra & proyector,const MapaSombras::Mapa & mapa,FiltroGeometria filtro=FiltroGeometria::Todas) const` | Berechnet die Signatur der Map aus ihrer Textur, Auflösung, dem Typ, der Position und Reichweite des Lichts, seinen Matrizen und jedem gefilterten Mesh oder Terrain, das das Volumen berührt; ein Mesh mit Knochen macht die Signatur ungültig. |

#### `struct Rendering::PasadaSombras::Entrada`

Eingabedaten des Schattendurchlaufs: Lichter mit ihren besitzenden Objekten, Objektliste der Szene, Asset-Verwaltung, Terrain-Renderer, Position und Blickrichtung der Kamera und Größe des Fenster-Framebuffers zu seiner Wiederherstellung.

#### `struct Rendering::PasadaSombras::Geometria`

Mesh eines schattenwerfenden Objekts bereits in der Welt: Modellmatrix, Bounding Box, Knochenmatrizen und Animator, falls vorhanden, und ob es statisch ist.

#### `enum Rendering::PasadaSombras::FiltroGeometria`

Auswahl der zu zeichnenden oder zu signierenden Geometrie: `Todas`, `SoloEstaticas` oder `SoloDinamicas`.

#### `struct Rendering::PasadaSombras::GeometriaTerreno`

Schattenwerfendes Terrain mit seiner Modellmatrix und seiner Box in der Welt.

#### `struct Rendering::PasadaSombras::CajaCacheMalla`

Zwischengespeicherte lokale Box eines Meshes zusammen mit der Vertexanzahl und der Geometrierevision, die zu ihrer Invalidierung verwendet werden.

### [`Rendering/Sombras/PasadaSombras.cpp`](../../FunshiEngineGL/src/Rendering/Sombras/PasadaSombras.cpp)

#### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `TipoLuzProyector tipoDe(int tipoLuz)` | Wandelt den Lichttyp von `LightData` (0 gerichtet, 2 Spot, sonst Punkt) in `TipoLuzProyector` um. |
| `bool objetoEstaticoParaSombra(GameObject * obj,const Mesh * malla,bool tieneHuesos)` | Gibt `true` zurück, wenn das Objekt für den Schatten als statisch behandelt werden kann: es hat ein Mesh ohne Knochen oder veränderte Geometrie, keine Animatoren, sein `RigidBody` hat keine positive Masse und weder es noch seine Vorfahren haben Skripte. |

### [`Rendering/Sombras/UniformsSombras.h`](../../FunshiEngineGL/src/Rendering/Sombras/UniformsSombras.h)

#### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `void configurarSamplers(ShaderProgram & shader)` | Aktiviert das Programm und weist den Samplern `uShadowMap<s>` die Einheiten 4 bis 7 und `uShadowCube<s>` die Einheiten 8 bis 11 zu. Die Locations pro Slot werden einmal pro Programm aufgelöst. |
| `void subir(ShaderProgram & shader,const std::vector<ProyectorSombra> & proyectores)` | Aktiviert das Programm und lädt `uShadowCount` sowie für jeden Slot die Matrix, ob es sich um eine Cubemap handelt, den Lichtindex, den Bias, die Stärke, die Texelgröße, den Texel in der Welt, den Tangens des Sichtfelds, die Lichtposition und die Reichweite hoch. Die Locations pro Slot werden einmal pro Programm aufgelöst. |
| `void enlazarTexturas(Backend::IRenderBackend & backend,const std::vector<ProyectorSombra> & proyectores)` | Bindet die Textur jedes Projektors an seine Einheit: Cubemap an Einheit 8 plus Slot und 2D an Einheit 4 plus Slot; überspringt die ohne Textur. |

### [`Rendering/Sombras/UniformsSombras.cpp`](../../FunshiEngineGL/src/Rendering/Sombras/UniformsSombras.cpp)

#### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `int cantidadSlots(const std::vector<ProyectorSombra> & proyectores)` | Gibt die auf `kMaxProyectoresSombra` begrenzte Anzahl der Schattenwerfer zurück. |
| `void nombre(char * destino,std::size_t tam,const char * formato,int indice)` | Schreibt in `destino` den mit dem Index formatierten Namen eines Uniforms. |

## Rendering/Terreno

Rendern der `Terreno`-Komponenten mit kontinuierlicher distanzabhängiger Detailstufe (CDLOD). `QuadtreeTerreno` wählt auf der CPU die zu zeichnenden Knoten der Heightmap mit ihrem Geomorphing aus, und `TerrenoRenderer` hält auf der GPU die Heightmap, die Splatmap, die Lochmaske und die Ebenentexturen jedes Terrains vor, aktualisiert sie nach Revision oder Region und zeichnet die Farb- und Schattengeometrie.

### [`Rendering/Terreno/QuadtreeTerreno.h`](../../FunshiEngineGL/src/Rendering/Terreno/QuadtreeTerreno.h)

#### `struct Rendering::Cdlod::NodoSeleccionado`

Zum Zeichnen ausgewählter Quadtree-Knoten: Ecke und Seitenlänge in Heightmap-Zellen, Detailstufe (0 ist die feinste) und zu zeichnender Quadrant (-1 der ganze Knoten, 0 bis 3 ein Viertel).

#### `struct Rendering::Cdlod::ParametrosSeleccion`

Parameter der Knotenauswahl: Kameraposition im lokalen Raum des Terrains, ob Knoten per Frustum verworfen werden, die sechs Ebenen des Frustums und die Basisreichweite der ersten Stufe (0 verwendet das sichere Minimum).

#### `class Rendering::Cdlod::QuadtreeTerreno`

CDLOD-Quadtree einer Heightmap der Auflösung 2^n + 1 ohne GPU-Zugriff. Speichert die Höhengrenzen jedes Knotens pro Stufe, berechnet die Reichweite und den Geomorphing-Abschnitt jeder Stufe und wählt die zu zeichnenden Knoten (ganz oder pro Quadrant) anhand der Entfernung zur Kamera und des Frustums aus.

| Funktion | Beschreibung |
|---|---|
| `bool construir(int resolucion,const std::vector<std::uint16_t> & alturas,float escalaAltura,float pasoX,float pasoZ)` | Erstellt den Quadtree aus den 16-Bit-Höhen: berechnet die Anzahl der Stufen und die Höhengrenzen der Blätter und kombiniert sie zu den höheren Stufen. Gibt `false` zurück, wenn die Auflösung nicht 2^n + 1 mit mindestens `kCeldasGrilla` Zellen ist oder die Anzahl der Höhen nicht übereinstimmt. |
| `void actualizarRegion(int x0,int z0,int x1,int z1,const std::vector<std::uint16_t> & alturas)` | Berechnet die Höhengrenzen der Blätter, die das angegebene Vertexrechteck berühren, und ihrer Vorfahren auf allen Stufen neu. Tut nichts, wenn der Quadtree ungültig ist oder die Höhen nicht die erwartete Größe haben. |
| `bool valido() const` | Gibt an, ob der Quadtree mit mindestens einer Ebene aufgebaut wurde. |
| `int niveles() const` | Gibt die Anzahl der Detailstufen zurück. |
| `int resolucion() const` | Gibt die Auflösung der Heightmap zurück, mit der sie erstellt wurde. |
| `float rangoBaseMinimo() const` | Gibt den kleinsten Basisbereich zurück, mit dem die Ebenen nahtlos anschließen: die 3D-Diagonale eines Knotens der Ebene 1 (einschließlich der Gesamthöhe des Terrains) mit einem Spielraum von 5 %. Gibt 1 zurück, wenn der Quadtree ungültig ist. |
| `float rango(int nivel,float rangoBase) const` | Gibt die Reichweite der Ebene zurück: den größeren Wert aus `rangoBase` und dem minimalen Basisbereich, multipliziert mit 2^nivel. |
| `void morph(int nivel,float rangoBase,float & inicio,float & fin) const` | Berechnet in `inicio` und `fin` die Entfernungen des Geomorphing-Abschnitts der Ebene: er endet an ihrer Reichweite und beginnt bei 66 % zwischen der Reichweite der vorherigen Ebene und der eigenen; die höchste Ebene erhält unerreichbare Entfernungen. |
| `void seleccionar(const ParametrosSeleccion & parametros,std::vector<NodoSeleccionado> & salida) const` | Leert `salida` und füllt es, ausgehend von den Wurzelknoten, mit den zu zeichnenden Knoten oder Quadranten gemäß den Parametern. Fügt nichts hinzu, wenn der Quadtree ungültig ist. |
| `void cajaNodo(int nivel,int x0,int z0,glm::vec3 & minimo,glm::vec3 & maximo) const` | Berechnet die achsenparallele Box im lokalen Raum des Knotens der gegebenen Stufe, der bei der Zelle (`x0`, `z0`) beginnt, mit der minimalen und maximalen Höhe des Knotens. |
| `static void extraerPlanos(const glm::mat4 & clipDesdeLocal,glm::vec4 planos[6])` | Extrahiert die sechs normalisierten Ebenen des Frustums im lokalen Raum aus der Matrix Projektion mal View mal Modell; ein Punkt liegt innerhalb, wenn `ax + by + cz + d >= 0`. |
| `int nodosPorLado(int nivel) const` | Gibt die Anzahl der Knoten pro Seite der Ebene zurück. |
| `int tamanoNodo(int nivel) const` | Gibt die Seitenlänge eines Knotens der Ebene in Zellen zurück: `kCeldasGrilla` mal 2^Ebene. |
| `void calcularHoja(int ix,int iz,const std::vector<std::uint16_t> & alturas)` | Durchläuft die Höhen des Blatts (`ix`, `iz`) einschließlich seiner Ränder und speichert seine minimale und maximale Höhe, skaliert auf Welteinheiten. |
| `void combinar(int nivel,int ix,int iz)` | Berechnet die Höhengrenzen des Knotens der angegebenen Stufe als Minimum und Maximum seiner vier Kinder. |
| `void seleccionarNodo(const ParametrosSeleccion & p,float rangoBase,int nivel,int ix,int iz,std::vector<NodoSeleccionado> & salida) const` | Wählt rekursiv einen Knoten aus: Verwirft ihn, wenn er außerhalb des Frustums liegt, fügt ihn vollständig hinzu, wenn er ein Blatt ist oder die Kamera den Bereich der unteren Ebene nicht erreicht, und steigt andernfalls zu den erreichten Kindern ab und fügt die sichtbaren Kinder außerhalb dieses Bereichs als Quadranten des Elternknotens hinzu. |
| `bool enFrustum(const ParametrosSeleccion & p,int nivel,int x0,int z0) const` | Gibt an, ob die Box des Knotens zumindest teilweise im Frustum liegt, indem der innerste Vertex gegen jede Ebene geprüft wird; gibt `true` zurück, wenn kein Frustum verwendet wird. |
| `bool tocaEsfera(int nivel,int x0,int z0,const glm::vec3 & centro,float radio) const` | Gibt an, ob sich die Box des Knotens mit der Kugel aus `centro` und `radio` schneidet. |

#### `struct Rendering::Cdlod::QuadtreeTerreno::Limites`

Minimale und maximale Höhe eines Quadtree-Knotens in Welteinheiten.

#### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `void construirGrilla(std::vector<float> & posiciones,std::vector<unsigned int> & indices)` | Erzeugt das allen Knoten gemeinsame Raster: (`kCeldasGrilla` + 1)² Vertices (x, 0, z) in [0, 1] und ihre Dreiecke mit Diagonale von (x, z) nach (x + 1, z + 1), wobei die Indizes nach Quadrant gruppiert sind. |
| `void rangoCuadrante(int cuadrante,unsigned int & inicio,unsigned int & cantidad)` | Gibt in `inicio` und `cantidad` den Indexbereich des Rasters für den Quadranten 0 bis 3 zurück oder für jeden anderen Wert das gesamte Raster. |

### [`Rendering/Terreno/QuadtreeTerreno.cpp`](../../FunshiEngineGL/src/Rendering/Terreno/QuadtreeTerreno.cpp)

#### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `bool esPotenciaDeDos(int n)` | Gibt an, ob `n` eine positive Zweierpotenz ist. |

### [`Rendering/Terreno/TerrenoRenderer.h`](../../FunshiEngineGL/src/Rendering/Terreno/TerrenoRenderer.h)

#### `class Rendering::TerrenoRenderer`

Zeichnet die `Terreno`-Komponenten mit CDLOD. Hält pro Terrain auf der GPU die R16-Heightmap, die geschichtete RGBA8-Splatmap-Textur, die Lochmaske, die Textur- und Normalen-Arrays der Schichten und eine Tabelle der Schichtdaten zusammen mit seinem Quadtree auf der CPU; aktualisiert sie nur, wenn sich die entsprechende Revision ändert, und verwendet die Beleuchtung, die Schatten und den Nebel von `MeshRenderer`.

| Funktion | Beschreibung |
|---|---|
| `TerrenoRenderer()` | Standardkonstruktor: ohne Backend, ohne shader und ohne geladene Terrains. |
| `~TerrenoRenderer()` | Destruktor: ruft `clearCache()` auf, um die GPU-Ressourcen der Terrains und das Mesh des Rasters freizugeben. |
| `TerrenoRenderer(const TerrenoRenderer &) = delete` | Gelöschter Kopierkonstruktor: `TerrenoRenderer` kann nicht kopiert werden. |
| `TerrenoRenderer & operator =(const TerrenoRenderer &) = delete` | Gelöschter Kopierzuweisungsoperator: `TerrenoRenderer` kann nicht kopiert werden. |
| `void setBackend(Backend::IRenderBackend & backend)` | Setzt das Render-Backend, mit dem Texturen und Meshes erstellt werden und gezeichnet wird. |
| `void setGestorShaders(GestorShaders * gestor)` | Setzt den Manager, aus dem die Shader `terreno` und `terreno_profundidad` bezogen werden. |
| `void setTextureManager(TextureManager * manager)` | Setzt den Textur-Manager, mit dem die Bilder der Ebenen geladen werden. |
| `void iniciarFrame()` | Erhöht den Frame-Zähler und gibt die GPU-Ressourcen der Terrains frei, die seit mehr als 120 Frames nicht gezeichnet wurden. Muss einmal pro Frame vor dem Zeichnen aufgerufen werden. |
| `bool dibujar(const Terreno & terreno,const float modelo[16],const float view[16],const float projection[16],MeshRenderer & entorno)` | Synchronisiert die GPU mit dem Terrain, wählt die von der Kamera aus sichtbaren CDLOD-Knoten aus, wendet die Umgebung von `MeshRenderer` (gegebenenfalls Lichter pro Knoten), die Texturen und den Pinsel an und zeichnet jeden Knoten oder Quadranten mit dem gemeinsamen Raster. Gibt `false` zurück, wenn keine Daten, kein Shader oder keine GPU-Ressourcen vorhanden sind. Mit Instanzierung im Backend und ohne Lichter pro Knoten gehen aufeinanderfolgende Knoten mit gleichem Indexbereich in einen instanzierten Zeichenaufruf (`dibujarNodosInstanciados`); sonst einzeln. |
| `bool dibujarProfundidad(const Terreno & terreno,const float modelo[16],const glm::mat4 & matrizLuz,const glm::vec3 & camaraMundo,bool esCubo,const glm::vec3 & posicionLuz,float alcance)` | Zeichnet die Tiefe des Terrains in die gebundene Shadow Map mit dem Shader `terreno_profundidad`, wobei die Knoten mit der Kamera der Ansicht und dem Frustum von `matrizLuz` ausgewählt werden; in Punktlicht-Würfeln wird Abstand durch Reichweite geschrieben. Gibt `false` zurück, wenn der Shader oder die Daten fehlen. Mit Instanzierung im Backend gruppiert sie die Knoten wie `dibujar`. |
| `void setPincel(const Terreno * terreno,const glm::vec3 & centroLocal,float radio,const glm::vec3 & color)` | Setzt den Pinselring des Editors, der über dem angegebenen Terrain gezeichnet wird, mit Mittelpunkt im lokalen Raum, Radius (0 blendet ihn aus) und Farbe. |
| `std::size_t nodosDibujados() const` | Gibt die Anzahl der beim letzten Aufruf von `dibujar` ausgewählten Knoten zurück. |
| `void clearCache()` | Gibt die GPU-Ressourcen aller Terrains, die zwischengespeicherten Ebenenbilder, die Liste fehlgeschlagener Texturen und das Mesh des Rasters frei. |
| `bool inicializar()` | Holt den Shader `terreno` und erstellt das Mesh des CDLOD-Rasters, falls sie noch nicht existieren. Gibt `false` zurück, wenn das Backend oder der Shader-Manager fehlt oder der Shader nicht geholt werden konnte; dieser Fall wird protokolliert und nicht erneut versucht. |
| `GpuTerreno * sincronizar(const Terreno & terreno)` | Aktualisiert die GPU-Kopie des Terrains gemäß seinen Revisionen für Höhen, Bemalung, Ebenen und Löcher, wobei nach Möglichkeit nur die geänderte Region hochgeladen und der Quadtree neu aufgebaut wird, wenn sich die gesamten Höhen ändern. Gibt den GPU-Eintrag zurück oder `nullptr`, wenn keine Heightmap vorhanden ist oder der Quadtree nicht aufgebaut werden konnte. |
| `void subirRegion(GpuTerreno & gpu,const Terreno & terreno,MapaTerreno mapa,const RegionTerreno & region)` | Lädt nur das geänderte Rechteck der angegebenen Map auf die GPU hoch: Höhen (und aktualisiert den Quadtree), Bemalung (in die Auflösung der Splatmap mit einem Texel Rand umgerechnet) oder Löcher (die Zellen mit einem Vertex in der Region). |
| `void subirPintura(GpuTerreno & gpu,const Terreno & terreno)` | Lädt die vollständige Splatmap in eine geschichtete RGBA8-2D-Textur mit einer Schicht pro Gruppe von vier Kanälen hoch und erstellt sie neu, wenn sich die Auflösung oder die Anzahl der Gruppen geändert hat. Tut nichts, wenn die Größe der Daten nicht konsistent ist. |
| `void subirPinturaRegion(GpuTerreno & gpu,const Terreno & terreno,int x0,int z0,int x1,int z1)` | Lädt in jede Schicht der Splatmap-Textur das Texelrechteck [`x0`, `x1`] x [`z0`, `z1`] hoch. |
| `void subirCapas(GpuTerreno & gpu,const Terreno & terreno)` | Erstellt die Arrays der diffusen und Normal-Texturen der Ebenen neu (ohne Pfade zu wiederholen, auf die Seitenlänge der größten bis 2048 neu abgetastet und mit Mipmaps) sowie die Ebenentabelle mit 3 RGBA8-Zeilen mit Farbe, Texturindex, Größe, Normalindex und -stärke sowie Anti-Tiling. |
| `std::shared_ptr<const Image> imagenCapa(const std::string & ruta)` | Gibt das Bild der Ebenentextur dieses Pfads zurück, pfadweise zwischengespeichert. Gibt `nullptr` zurück, wenn der Pfad leer ist, kein Texturmanager vorhanden ist oder das Laden fehlschlug (der Pfad wird als fehlgeschlagen markiert und der Fehler protokolliert). |
| `void dibujarNodosInstanciados(ShaderProgram & s,const Cdlod::QuadtreeTerreno & quadtree,const std::vector<Cdlod::NodoSeleccionado> & nodos,float rangoBase)` | Zeichnet die Knoten mit dem aktiven Programm: teilt die Folge mit `agruparTramosIguales` nach Indexbereich und zeichnet jeden Abschnitt aus zwei oder mehr Knoten in einem instanzierten Zeichenaufruf, mit `uNodo` in Spalte 0 und `uMorph` in Spalte 1 der Matrix jeder Kopie; ein einzelner Knoten geht über die Uniforms. Die Kopien werden in der Reihenfolge von `nodos` gerastert und `uInstanciado` bleibt auf 0. |

### [`Rendering/Terreno/TerrenoRendererCapas.cpp`](../../FunshiEngineGL/src/Rendering/Terreno/TerrenoRendererCapas.cpp)

#### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `std::vector<std::uint8_t> grupo(const funshi::assets::DatosTerrenoAsset & datos,int g,int x0,int z0,int x1,int z1)` | Extrahiert aus der Splatmap die Kanäle 4g bis 4g+3 des Rechtecks [`x0`, `x1`] x [`z0`, `z1`] als zusammenhängende RGBA-Pixel. |
| `std::vector<std::uint8_t> remuestrear(const Image & img,int lado)` | Tastet ein RGBA-Bild mit bilinearer Interpolation auf `lado` x `lado` neu ab, wobei die Ränder kachelartig wiederholt werden; hat es bereits diese Größe, wird es unverändert kopiert. |

### [`Rendering/Terreno/TerrenoRendererDetalle.h`](../../FunshiEngineGL/src/Rendering/Terreno/TerrenoRendererDetalle.h)

#### `struct Rendering::TerrenoRenderer::GpuTerreno`

GPU-Ressourcen eines Terrains: Texturen für Höhen, Löcher und Schichttabelle, Arrays für Splatmap, Schichttexturen und -normalen, Auflösungen, hochgeladene Revisionen jeder Map, zuletzt gezeichneter Frame und der CDLOD-Quadtree.

| Funktion | Beschreibung |
|---|---|
| `~GpuTerreno()` | Destruktor: zerstört im Backend die gültigen 2D-Texturen und Textur-Arrays des Terrains. |
| `void subir(Backend::Handle & textura,const Backend::Image2D & img)` | Erstellt die 2D-Textur mit dem Bild, wenn das Handle ungültig ist, oder aktualisiert ihren Inhalt, falls sie bereits existiert. |

#### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `inline Image2D imagen(int ancho,int alto,const void * pixels,TextureFormat formato,TextureFilter filtro)` | Erstellt eine `Image2D`-Beschreibung mit der angegebenen Größe, den Pixeln, dem Format und dem Filter sowie abgeschnittenen Rändern (`clampToEdge`). |
| `template<typename T> std::vector<T> recorte(const std::vector<T> & origen,int lado,int componentes,int x0,int z0,int ancho,int alto)` | Kopiert in einen neuen Vektor das Rechteck von `ancho` x `alto` Pixeln, das bei (`x0`, `z0`) beginnt, aus einem Bild mit `lado` Pixeln pro Zeile und `componentes` Werten pro Pixel. |

## Rendering/Texturas

GPU-Gegenstück der Bilder der Engine. `TextureGL` lädt ein CPU-`Image` über das injizierte Render-Backend als 2D-Textur hoch und gibt sie beim Zerstören frei; der Renderer cacht sie nach der Identität des Bildes.

### [`Rendering/Texturas/TextureGL.h`](../../FunshiEngineGL/src/Rendering/Texturas/TextureGL.h)

#### `class TextureGL`

2D-Textur auf der GPU, die per RAII ein opakes Handle von `Rendering::Backend::IRenderBackend` besitzt, erzeugt aus einem RGBA8-`Image` mit konfigurierbarem Filter, Randmodus und Mipmaps. Nicht kopierbar, aber verschiebbar; der Renderer cacht sie nach Identität des Bildes.

| Funktion | Beschreibung |
|---|---|
| `void destroy()` | Zerstört die Textur im Backend, falls sie existiert, macht das Handle ungültig und setzt Breite und Höhe auf 0. |
| `explicit TextureGL(Rendering::Backend::IRenderBackend & backend)` | Konstruiert eine leere (nicht hochgeladene) Textur, die dem angegebenen Backend zugeordnet ist. |
| `~TextureGL()` | Zerstört die GPU-Textur, falls sie hochgeladen war. |
| `TextureGL(const TextureGL &) = delete` | Gelöschter Kopierkonstruktor: `TextureGL` kann nicht kopiert werden. |
| `TextureGL & operator =(const TextureGL &) = delete` | Gelöschter Kopierzuweisungsoperator: `TextureGL` kann nicht kopiert werden. |
| `TextureGL(TextureGL && other)` | Move-Konstruktor: übernimmt das Backend, das Handle und die Abmessungen von `other` und lässt es ohne Textur zurück. |
| `TextureGL & operator =(TextureGL && other)` | Verschiebezuweisung: zerstört die eigene Textur, übernimmt Backend, Handle und Abmessungen von `other` und lässt es ohne Textur zurück. |
| `void upload(const Image & image,Rendering::Backend::TextureFilter filter=Rendering::Backend::TextureFilter::Linear,bool clampToEdge=false,bool generateMipmaps=false)` | Ersetzt die aktuelle Textur, indem im Backend eine neue mit den Pixeln von `image`, dem Filter, dem Randmodus (`clampToEdge`) und der angegebenen Mipmap-Erzeugung erstellt wird. Tut nichts, wenn das Bild leer ist; schlägt das Backend fehl, bleibt die Textur nicht hochgeladen. |
| `bool isUploaded() const` | Gibt `true` zurück, wenn eine gültige Textur auf der GPU vorhanden ist. |
| `int getWidth() const` | Gibt die Breite der hochgeladenen Textur zurück oder 0. |
| `int getHeight() const` | Gibt die Höhe der hochgeladenen Textur zurück oder 0. |
| `void bindUnit(int unit) const` | Bindet die Textur über das Backend an die Textureinheit `unit`; tut nichts, wenn sie nicht hochgeladen ist. |

## Rendering/UI

Rendern der Oberflächen-Canvases in den Modi Kamera und Welt innerhalb der 3D-Szene. Wandelt auf der CPU die bereits positionierten Widgets in texturierte Dreiecke auf einer Ebene um, erzeugt aus einer TTF-Schriftart einen SDF-Glyphenatlas und zeichnet die Geometrie in GPU-Batches, die nur bei Änderungen erneut hochgeladen werden.

### [`Rendering/UI/AtlasFuente.h`](../../FunshiEngineGL/src/Rendering/UI/AtlasFuente.h)

#### `class AtlasFuente`

Glyphenatlas einer TTF-Schrift mit vorzeichenbehaftetem Distanzfeld (SDF), auf der CPU mit einem Byte pro Pixel und den Maßen jedes Glyphen erzeugt. Wird vom Text der Canvas im Kamera- und Weltmodus verwendet, der in jeder Entfernung scharf aussieht; wer zeichnet, lädt das Bild einmalig auf die GPU hoch.

| Funktion | Beschreibung |
|---|---|
| `bool cargar(const std::string & rutaTtf,float tamanoBase=48.0f,int margen=8)` | Liest die TTF-Datei unter `rutaTtf` und baut den Atlas mit `cargarDesdeMemoria` auf. Gibt `false` zurück, wenn die Datei nicht gelesen werden kann oder keine gültige Schrift ist. |
| `bool cargarDesdeMemoria(const std::vector<unsigned char> & ttf,float tamanoBase=48.0f,int margen=8)` | Baut den Atlas aus den Bytes einer TTF-Schrift auf: erzeugt das SDF jedes in der Schrift vorhandenen Codepunkts aus `codigosDelAtlas` mit der Basisgröße (mindestens 8) und dem Rand (mindestens 1), ordnet sie zeilenweise auf einem Bild mit fester Breite und einer Zweierpotenz als Höhe an und berechnet die Texturkoordinaten. Gibt `false` zurück, wenn die Daten leer sind oder keine Schrift darstellen. |
| `bool valido() const` | Gibt an, ob der Atlas erzeugte Pixel hat. |
| `const Glifo * glifo(std::uint32_t codigo) const` | Gibt die Glyphe des angegebenen Unicode-Codepunkts zurück oder, wenn die Schrift sie nicht enthält, die von `'?'`; gibt `nullptr` zurück, wenn auch diese nicht existiert. |
| `float tamanoBase() const` | Gibt die Zeilenhöhe in Pixeln zurück, mit der der Atlas erzeugt wurde. |
| `float ascenso() const` | Gibt den Abstand in Pixeln vom oberen Rand der Zeile bis zur Grundlinie zurück. |
| `int ancho() const` | Gibt die Breite des Atlasbildes in Pixeln zurück. |
| `int alto() const` | Gibt die Höhe des Atlasbildes in Pixeln zurück. |
| `const std::vector<unsigned char> & pixeles() const` | Gibt die Pixel des Atlasbildes zurück, ein Byte Distanz pro Pixel. |
| `std::vector<std::uint32_t> codigos() const` | Gibt die im Atlas vorhandenen Unicode-Codepunkte aufsteigend sortiert zurück. |
| `float anchoTexto(const std::string & textoUtf8,float tamano) const` | Gibt die Breite in Pixeln der ersten Zeile des mit der Größe `tamano` gezeichneten UTF-8-Textes zurück, indem die Vorschübe seiner skalierten Glyphen summiert werden. |
| `static std::uint32_t siguienteCodigo(const std::string & texto,std::size_t & i)` | Dekodiert den nächsten Unicode-Codepunkt des UTF-8-Textes ab der Position `i` und rückt `i` vor; gibt U+FFFD bei einem ungültigen Startbyte, einer abgeschnittenen Sequenz oder einem fehlerhaften Fortsetzungsbyte zurück. |

#### `struct AtlasFuente::Glifo`

Maße eines Glyphen in Pixeln der Basisgröße: Vorschub des Stifts, Box relativ zur Grundlinie mit nach unten gerichtetem Y (einschließlich des SDF-Rands), Texturkoordinaten im Atlas und ob er sichtbar ist (Leerzeichen haben keine Pixel).

### [`Rendering/UI/AtlasFuente.cpp`](../../FunshiEngineGL/src/Rendering/UI/AtlasFuente.cpp)

#### `struct AtlasFuente::cargarDesdeMemoria::Mapa`

Lokale Struktur von `cargarDesdeMemoria` mit dem erzeugten SDF eines Glyphen: Unicode-Codepunkt, Größe, Offsets und Zeiger auf die von stb_truetype zurückgegebenen Pixel.

#### `struct AtlasFuente::cargarDesdeMemoria::Lugar`

Lokale Struktur von `cargarDesdeMemoria` mit der Position (x, y) eines Glyphen in Pixeln innerhalb des Atlasbildes.

#### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `std::vector<std::uint32_t> codigosDelAtlas()` | Gibt die Liste der Unicode-Codepunkte zurück, die in den Atlas aufgenommen werden: druckbares ASCII (0x20–0x7E), Latin-1 (0xA0–0xFF) und einige typografische Zeichen (Anführungszeichen, Striche, Auslassungspunkte, Aufzählungszeichen und Euro). |

### [`Rendering/UI/CanvasRenderer3D.h`](../../FunshiEngineGL/src/Rendering/UI/CanvasRenderer3D.h)

#### `class Rendering::CanvasRenderer3D`

Renderer der Canvas im Kamera- und Weltmodus innerhalb der 3D-Szene. Lädt die Geometrie von `GeometriaCanvas` in Backend-Batches im Partikelformat hoch, einen pro Abschnitt, behält die Batches jedes Canvas zwischen Frames und aktualisiert sie nur bei Änderungen; zeichnet mit Alpha-Mischung und Tiefentest ohne Schreiben der Tiefe unter Verwendung des shaders `ui3d`.

| Funktion | Beschreibung |
|---|---|
| `CanvasRenderer3D()` | Standardkonstruktor. |
| `~CanvasRenderer3D()` | Destruktor: gibt alle GPU-Ressourcen durch Aufruf von `destruir` frei. |
| `CanvasRenderer3D(const CanvasRenderer3D &) = delete` | Gelöschter Kopierkonstruktor: `CanvasRenderer3D` kann nicht kopiert werden. |
| `CanvasRenderer3D & operator =(const CanvasRenderer3D &) = delete` | Gelöschter Kopierzuweisungsoperator: `CanvasRenderer3D` kann nicht kopiert werden. |
| `void setBackend(Backend::IRenderBackend & backend)` | Weist das Render-Backend zu, mit dem die Batches und Texturen erstellt, aktualisiert und gezeichnet werden. |
| `void setGestorShaders(GestorShaders * gestor)` | Weist den Shader-Manager zu, aus dem der Shader `ui3d` bezogen wird. |
| `void setTextureManager(TextureManager * manager)` | Weist den Textur-Manager zu, aus dem die Bilder der Widgets geladen werden. |
| `const AtlasFuente * atlas()` | Gibt den Textatlas zurück, den sie beim ersten Mal mit der Schrift Noto Sans der Engine aufbaut; gibt `nullptr` zurück, wenn sie die Schrift nicht gefunden hat oder ihn nicht erzeugen konnte. |
| `void dibujar(const void * clave,const void * vista,const std::vector<GeometriaCanvas::Tramo> & tramos,const float view[16],const float projection[16])` | Zeichnet die Abschnitte eines durch das Paar (`clave`, `vista`) identifizierten Canvas: verwendet einen Batch pro Abschnitt wieder oder erstellt ihn, lädt nur die geänderten erneut hoch, gibt überzählige frei und zeichnet jeden Abschnitt im Farb-, Bild- oder Textmodus, wobei die entsprechende Textur gebunden wird. Ändert den Blending- und Tiefenschreibzustand und stellt ihn am Ende wieder her. |
| `void finFrame()` | Schließt den Frame ab: gibt die Batches der Canvas frei, die seit mehr als `kFramesSinUso` Frames nicht gezeichnet wurden, und erhöht den Frame-Zähler. |
| `void limpiarEscena()` | Gibt die Batches aller Canvas frei und leert den Bildcache und die Liste der fehlgeschlagenen Bilder, wobei der Shader und der Schriftatlas erhalten bleiben. |
| `void destruir()` | Gibt alle Batches, den Bildcache, die Atlastextur und den Shader frei. |
| `bool inicializar()` | Holt beim ersten Mal den Shader `ui3d` vom Shader-Manager. Gibt `true` zurück, wenn der Shader verfügbar ist, und `false`, wenn das Backend oder der Manager fehlt oder das Holen fehlschlug; in diesem Fall wird kein neuer Versuch unternommen. |
| `bool enlazarImagen(const std::string & ruta)` | Lädt das Bild unter `ruta` mit dem Texturmanager, lädt es beim ersten Mal auf die GPU hoch (pro Bildinstanz zwischengespeichert) und bindet es an Einheit 0. Gibt `false` zurück, wenn der Pfad leer ist, Abhängigkeiten fehlen oder das Laden fehlschlägt; ein fehlgeschlagenes Bild wird nicht erneut versucht. |
| `bool enlazarAtlas()` | Erstellt beim ersten Mal die R8-Textur des Textatlas im Backend und bindet sie an Einheit 0. Gibt `false` zurück, wenn kein Atlas oder kein Backend vorhanden ist oder die Textur nicht erstellt werden konnte. |
| `void liberar(Entrada & entrada)` | Zerstört im Backend die Batches des angegebenen Eintrags und leert dessen Liste. |

#### `struct Rendering::CanvasRenderer3D::Lote`

GPU-Batch eines Abschnitts: Handle des Backends, Anzahl der Vertices und Kopie der hochgeladenen Daten, die zum Erkennen von Änderungen dient.

#### `struct Rendering::CanvasRenderer3D::Entrada`

Batches eines Canvas zusammen mit der Nummer des letzten Frames, in dem er gezeichnet wurde.

### [`Rendering/UI/GeometriaCanvas.h`](../../FunshiEngineGL/src/Rendering/UI/GeometriaCanvas.h)

#### `enum GeometriaCanvas::TipoTramo`

Zeichenzustand eines Geometrieabschnitts des Canvas: `Color` (einfarbig), `Imagen` (Textur aus einer Datei) oder `Texto` (Glyphenatlas).

#### `struct GeometriaCanvas::Tramo`

Folge von Dreiecken eines Canvas, die nacheinander mit demselben Zustand gezeichnet werden: Abschnittstyp, Pfad des Bildes (nur bei `Imagen`) und Vertices mit 9 floats (Position, Texturkoordinaten und RGBA-Farbe).

| Funktion | Beschreibung |
|---|---|
| `std::size_t cantidadVertices() const` | Gibt die Vertexanzahl des Abschnitts zurück (floats geteilt durch 9). |

#### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `std::vector<Tramo> construir(const LienzoUI & lienzo,const SistemaUI * sistema,const PlanoCanvas & plano,const AtlasFuente * atlas)` | Erstellt die Geometrieabschnitte der Leinwand, deren Layout bereits berechnet ist, auf der angegebenen Ebene: Panels als Rechtecke, Bilder, Beschriftungen und Schaltflächen mit der Farbe je nach Mauszustand, den `sistema` liefert (kann null sein). Ohne gültigen Atlas wird kein Text erzeugt; gibt eine leere Liste zurück, wenn die Ebene ungültig ist. |
| `std::vector<std::string> lineas(const std::string & texto,float tamano,float anchoMaximo,const AtlasFuente & atlas)` | Teilt den Text an den Zeilenumbrüchen in Zeilen und bricht, wenn `anchoMaximo` positiv ist, jeden Absatz Wort für Wort um, damit diese Breite nicht überschritten wird; ein Wort, das länger als die Breite ist, steht allein in seiner Zeile. |

### [`Rendering/UI/GeometriaCanvas.cpp`](../../FunshiEngineGL/src/Rendering/UI/GeometriaCanvas.cpp)

#### `class GeometriaCanvas::(anonym)::Constructor`

Interner Akkumulator für Geometrieabschnitte: fügt Quads dem letzten Abschnitt hinzu, wenn dieser denselben Typ und dieselbe Textur hat, oder öffnet einen neuen, wobei die Pixelkoordinaten des Canvas auf seine Ebene projiziert werden.

| Funktion | Beschreibung |
|---|---|
| `explicit Constructor(const PlanoCanvas & plano)` | Konstruktor: speichert eine Referenz auf die Ebene des Canvas, auf die die Quads projiziert werden. |
| `void tramo(TipoTramo tipo,const std::string & ruta=std::string ())` | Öffnet einen neuen Abschnitt mit dem angegebenen Typ und Texturpfad, sofern der letzte Abschnitt nicht bereits denselben Typ und denselben Pfad hat. |
| `void quad(float x0,float y0,float x1,float y1,float u0,float v0,float u1,float v1,const ColorUI & c)` | Fügt dem aktuellen Abschnitt die beiden Dreiecke des Rechtecks (`x0`, `y0`)–(`x1`, `y1`) in Canvas-Pixeln hinzu, auf die Ebene projiziert, mit den angegebenen Texturkoordinaten und der Farbe `c`. Ignoriert leere Rechtecke oder vollständig transparente Farben. |
| `std::vector<Tramo> tomar()` | Entfernt die Abschnitte ohne Vertices und gibt die akkumulierte Abschnittsliste zurück, wobei sie aus dem Builder herausbewegt wird. |
| `void vertice(const glm::vec3 & p,float u,float v,const ColorUI & c)` | Fügt dem aktuellen Abschnitt einen Vertex aus 9 Floats hinzu: Position, Texturkoordinaten und RGBA-Farbe. |

#### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `ColorUI multiplicarAlfa(ColorUI c)` | Gibt eine Kopie der Farbe zurück, deren vier RGBA-Komponenten auf [0, 1] begrenzt sind. |
| `void texto(Constructor & c,const AtlasFuente & atlas,const WidgetUI & w,const RectUI & r,bool esBoton)` | Erzeugt die Text-Quads eines Widgets über dem Atlas: Teilt den Text in Zeilen mit optionalem Umbruch an der Breite, richtet den Block im Rechteck je nach Typ (Schaltfläche oder Beschriftung), horizontaler Ausrichtung und vertikaler Zentrierung aus und fügt pro sichtbarem Glyph in einem Textabschnitt ein Quad hinzu. |
| `void imagen(Constructor & c,const std::string & ruta,const RectUI & r,const ColorUI & color)` | Fügt in einem Bildabschnitt mit dem angegebenen Pfad ein Quad hinzu, das das Rechteck mit vertikal gespiegelten Texturkoordinaten und der angegebenen Farbe abdeckt. |
| `void rectangulo(Constructor & c,const RectUI & r,const ColorUI & color)` | Fügt in einem Abschnitt mit einfarbiger Füllung ein Quad hinzu, das das Rechteck mit der angegebenen Farbe abdeckt. |
