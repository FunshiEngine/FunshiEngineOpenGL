# API-Referenz — Configuracion

[Español](Configuracion.md) · [English](Configuracion.en.md) · [Português](Configuracion.pt.md) · [Русский](Configuracion.ru.md) · **Deutsch** · [日本語](Configuracion.ja.md)

Persistente Konfiguration des Editors und Verwaltung von Projekten auf der Festplatte. Löst die Datenwurzel `FunshiEngine-DATA` und die Pfade jedes Projekts auf, liest und schreibt die allgemeine und die Projektkonfiguration in JSON (Erscheinungsbild, Tastenkürzel, Leistung, Themes, externe Anwendungen pro Endung) und verwaltet die Projekt-Registry, die `.fnep`-Dateien, den Import von Projekten und die Veröffentlichung des Engine-Speicherorts für andere Werkzeuge.

Jede Datei von `FunshiEngineGL/src/` wird mit ihren Klassen, Structs, Unions und Enums aufgeführt; unter jedem Typ listet eine Tabelle alle seine Memberfunktionen. Funktionen, die zu keinem Typ gehören (frei, auf Namespace-Ebene oder dateiintern), stehen am Ende jeder Datei.

## [`Configuracion/Apariencia.h`](../../FunshiEngineGL/src/Configuracion/Apariencia.h)

### `enum RolTema`

Aufzählung der Farbrollen der Oberfläche, die der Benutzer anpassen kann: `FondoVentana`, `FondoPanel`, `FondoPopup`, `Texto`, `TextoAtenuado`, `Borde`, `BarraMenu`, `BarraTitulo` und `Campo`. `Count` gibt die Anzahl der Rollen an und bestimmt die Größe von `Apariencia::roles`.

### `enum RolEstado`

Aufzählung der Statusfarben der Oberfläche: `Error`, `Aviso`, `Exito` und `Atenuado`; `Count` gibt die Anzahl an und indiziert `Apariencia::estados`.

### `enum SkyboxPreset`

Aufzählung der prozeduralen Skybox-Presets des Viewports: `Personalizado` (verwendet die vom Benutzer definierten Hintergrundfarben), `DiaDespejado`, `Atardecer`, `NocheEstrellada`, `Nublado` und `Estudio`. Ihre Ganzzahlwerte werden in der Konfiguration gespeichert.

### `struct ColorOpcional`

RGBA-Farbe, die angepasst sein kann oder nicht. Ist `personalizado` falsch, wird der Wert von `rgba` ignoriert, und der Verwender nutzt die Farbe des Themes; verwendet von den Rollen, Status, der Hervorhebung und den Markierungen von `Apariencia`.

| Funktion | Beschreibung |
|---|---|
| `void fijar(float r,float g,float b,float a=1.0f)` | Markiert die Farbe als benutzerdefiniert und weist die Komponenten `r`, `g`, `b` und `a` zu (standardmäßig Alpha 1). |
| `void restablecer()` | Setzt die Farbe auf den Anfangszustand zurück: nicht benutzerdefiniert und RGBA (0, 0, 0, 1). |

### `struct Apariencia`

Erscheinungsbildprofil des Editors: helles oder dunkles Theme, Schwarzweißmodus, Akzentfarbe, Himmelsfarben des Viewports oder Skybox-Preset, Radius der Bodenausblendung, Farbe des Collider-Wireframes und anpassbare Farben pro Rolle, Status, Hervorhebung und Markierungen für Lichter und Kameras. Wird in der allgemeinen Konfiguration gespeichert und vom ImGui-Theme und vom Viewport-Rendering über `AparienciaUtil` verwendet.

| Funktion | Beschreibung |
|---|---|
| `ColorOpcional & rol(RolTema r)` | Gibt eine änderbare Referenz auf die anpassbare Farbe der Rolle `r` zurück. |
| `const ColorOpcional & rol(RolTema r) const` | Gibt eine konstante Referenz auf die anpassbare Farbe der Rolle `r` zurück. |
| `ColorOpcional & estado(RolEstado e)` | Gibt eine veränderbare Referenz auf die Farbe des Zustands `e` zurück. |
| `const ColorOpcional & estado(RolEstado e) const` | Gibt eine konstante Referenz auf die Farbe des Zustands `e` zurück. |
| `void restablecer()` | Setzt das gesamte Profil auf die Standardwerte von `Apariencia` zurück. |

### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `inline bool operator ==(const ColorOpcional & a,const ColorOpcional & b)` | Vergleicht zwei `ColorOpcional`: sie sind gleich, wenn beide nicht benutzerdefiniert sind oder wenn beide es sind und alle vier Komponenten identisch haben. |
| `inline bool operator !=(const ColorOpcional & a,const ColorOpcional & b)` | Gibt die Negation von `operator==` zwischen zwei `ColorOpcional` zurück. |
| `inline bool operator ==(const Apariencia & a,const Apariencia & b)` | Vergleicht zwei Erscheinungsprofile Feld für Feld: Akzent, Hintergründe, Collider-Farbe, Rollen, Zustände, Theme-Flags, Skybox-Preset, Weichzeichnungsradius, Hervorhebung und Marker. |
| `inline bool operator !=(const Apariencia & a,const Apariencia & b)` | Gibt die Negation von `operator==` zwischen zwei `Apariencia` zurück. |
| `inline float luminancia(float r,float g,float b)` | Gibt die lineare Luminanz einer RGB-Farbe mit den Koeffizienten 0.2126, 0.7152 und 0.0722 zurück. |
| `inline void aGris(const float in[3],float out[3])` | Wandelt die Farbe `in` in Grau um, indem ihre Luminanz in die drei Komponenten von `out` geschrieben wird. |
| `inline bool esSkyboxPresetValido(int valor)` | Gibt `true` zurück, wenn `valor` im Bereich der gültigen Skybox-Presets liegt. |
| `inline SkyboxPreset skyboxPresetDesdeEntero(int valor)` | Wandelt eine Ganzzahl in `SkyboxPreset` um; gibt `Personalizado` zurück, wenn der Wert außerhalb des Bereichs liegt. |
| `inline const char * claveSkyboxPreset(SkyboxPreset p)` | Gibt den beim Serialisieren verwendeten Textschlüssel eines Skybox-Presets zurück (`"personalizado"`, `"dia_despejado"`, `"atardecer"`, `"noche_estrellada"`, `"nublado"` oder `"estudio"`). |
| `inline SkyboxPreset skyboxPresetDesdeClave(const char * clave)` | Wandelt einen Textschlüssel in `SkyboxPreset` um; gibt `Personalizado` zurück, wenn der Schlüssel null ist oder nicht erkannt wird. |
| `inline SkyboxPreset skyboxPresetEfectivo(const Apariencia & ap)` | Gibt das tatsächlich angewendete Skybox-Preset zurück: `Personalizado`, wenn der Schwarz-Weiß-Modus aktiv ist, andernfalls das validierte gespeicherte Preset. |
| `inline void fondoEfectivoSuperior(const Apariencia & ap,float out[3])` | Schreibt in `out` die Farbe des oberen Himmelsbereichs: im Schwarzweißmodus Weiß oder Schwarz je nach Theme, die feste Farbe des aktiven Presets oder `fondoSuperior`, wenn das Preset `Personalizado` ist. |
| `inline void fondoEfectivoInferior(const Apariencia & ap,float out[3])` | Schreibt in `out` die Farbe des unteren Himmelsbereichs: im Schwarzweißmodus Weiß oder Schwarz je nach Theme, die feste Farbe des aktiven Presets oder `fondoInferior`, wenn das Preset `Personalizado` ist. |
| `inline void fondoEfectivo(const Apariencia & ap,float out[3])` | Schreibt in `out` den Durchschnitt der effektiven oberen und unteren Himmelsfarben, der als einheitliche Hintergrundfarbe verwendet wird. |
| `inline void colorColliderEfectivo(const Apariencia & ap,bool colorPersonalizado,const float colorPropio[4],float out[4])` | Schreibt die Farbe des Wireframes eines Colliders in `out`: verwendet `colorPropio`, wenn `colorPersonalizado` wahr und nicht null ist, andernfalls die globale Farbe des Profils; im Schwarzweißmodus wird RGB unter Beibehaltung des Alphawerts auf Schwarz (helles Theme) oder Weiß (dunkles Theme) gezwungen. |
| `inline void colorColliderEfectivo(const Apariencia & ap,float out[4])` | Schreibt die globale Farbe des Collider-Wireframes ohne eigene Farbe der Komponente in `out`. |
| `inline void grillaEfectiva(const Apariencia & ap,const float componente[3],float out[3])` | Schreibt die Farbe des Rasters in `out`: die übergebene `componente` oder im Schwarzweißmodus Schwarz beim hellen Theme und Weiß beim dunklen Theme. |
| `inline void ejeContraste(const float base[3],const float grilla[3],float out[3])` | Passt die Farbe einer Achse so an, dass sich ihre Leuchtdichte um mindestens `kContrasteEjeMin` von der des Rasters unterscheidet, indem `base` dunkler oder heller skaliert wird (maximaler Faktor 3, Komponenten auf 1 beschnitten). Ist bereits genügend Kontrast vorhanden oder ist die Basis schwarz, wird `base` unverändert kopiert. |
| `inline const char * claveRolTema(RolTema r)` | Gibt den JSON-Schlüssel einer Theme-Rolle zurück (zum Beispiel `"fondoVentana"` oder `"texto"`); gibt für `Count` eine leere Zeichenkette zurück. |
| `inline const char * claveRolEstado(RolEstado e)` | Gibt den JSON-Schlüssel einer Statusrolle zurück (`"error"`, `"aviso"`, `"exito"` oder `"atenuado"`); gibt für `Count` eine leere Zeichenkette zurück. |
| `inline float luminanciaRelativa(const float c[3])` | Berechnet die relative sRGB-Luminanz einer Farbe gemäß WCAG: begrenzt jede Komponente auf [0, 1], linearisiert sie und wendet die Koeffizienten 0.2126, 0.7152 und 0.0722 an. |
| `inline float contraste(const float a[3],const float b[3])` | Gibt das WCAG-Kontrastverhältnis zwischen zwei Farben zurück, `(L1 + 0.05) / (L2 + 0.05)`, wobei L1 die größere relative Leuchtdichte ist; das Ergebnis liegt zwischen 1 und 21. |
| `inline void resaltadoEfectivo(const Apariencia & ap,float out[3])` | Schreibt in `out` die Hervorhebungsfarbe der Auswahl: die benutzerdefinierte Farbe von `resaltado` oder, falls keine gesetzt ist, die Akzentfarbe; im Schwarz-Weiß-Modus wird bei hellem Theme Schwarz und bei dunklem Theme Weiß verwendet. |
| `inline void marcadorEfectivo(const Apariencia & ap,const ColorOpcional & c,const float porDefecto[3],float out[3])` | Schreibt in `out` die Farbe eines Markers des Viewports (Licht oder Kamera): die von `c`, wenn sie benutzerdefiniert ist, andernfalls `porDefecto`; im Schwarzweißmodus wird sie nach Luminanz in Grau umgewandelt. |

## [`Configuracion/AppsPorExtension.h`](../../FunshiEngineGL/src/Configuracion/AppsPorExtension.h)

### `struct AppsPorExtension::detalle::Cache`

Speicher-Cache der von der Festplatte gelesenen Zuordnung Dateiendung → Anwendung. Speichert den Pfad, ob die Datei existierte, ihr Änderungsdatum, die Zuordnung und ob der Eintrag gültig ist.

### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `inline std::string rutaPorDefecto()` | Gibt den Pfad der Datei `AppsPorExtension.json` zurück, die sich im selben Ordner wie die allgemeine Konfiguration befindet. |
| `inline std::string normalizarExtension(std::string ext)` | Normalisiert eine Dateierweiterung: entfernt Leerzeichen an den Enden, stellt einen Punkt voran, falls er fehlt, und wandelt sie in Kleinbuchstaben um. Gibt eine leere Zeichenkette zurück, wenn die Eingabe nur aus Leerzeichen bestand. |
| `inline std::string recortar(std::string s)` | Gibt die Zeichenkette ohne Leerraum am Anfang und am Ende zurück. |
| `inline std::string nombreLegible(const std::string & comandoApp)` | Gibt den Dateinamen des Befehls einer externen Anwendung (die letzte Komponente des Pfads) zur Anzeige in der Oberfläche zurück; ohne Dateikomponente wird der gekürzte Befehl zurückgegeben und eine leere Zeichenkette, wenn der Befehl leer ist. |
| `inline std::mutex & mutexCache()` | Gibt den statischen mutex zurück, der den Zugriff auf den Cache der Anwendungszuordnung schützt. |
| `inline Cache & cache()` | Gibt die einzige statische Instanz des Caches der Anwendungszuordnung zurück. |
| `inline std::string resolverRuta(const std::string & ruta)` | Gibt `ruta` zurück oder den Standardpfad von `AppsPorExtension.json`, wenn er leer ist. |
| `inline std::map<std::string,std::string> cargarSinCache(const std::string & ruta)` | Liest das JSON aus `ruta` ohne Cache und gibt die Zuordnung von normalisierten Erweiterungen zu Befehlen zurück; akzeptiert die Einträge unter dem Schlüssel `"apps"` oder auf der obersten Ebene und ignoriert Werte, die kein Text sind oder leer bleiben. |
| `inline std::map<std::string,std::string> leerTodos(const std::string & rutaArchivo={})` | Gibt die vollständige Zuordnung Dateierweiterung → Anwendungsbefehl zurück. Verwendet den Cache erneut, wenn sich Pfad, Existenz der Datei und ihr Änderungsdatum nicht geändert haben; andernfalls wird von der Festplatte neu geladen. Sperrt den mutex des Caches. |
| `inline std::string obtener(const std::string & extension,const std::string & rutaArchivo={})` | Gibt den `extension` (normalisiert) zugewiesenen Befehl der externen Anwendung zurück oder eine leere Zeichenkette, wenn keiner vorhanden ist; in diesem Fall wird die Datei mit dem Texteditor der Engine geöffnet. |
| `inline void guardarMapa(const std::map<std::string,std::string> & mapa,const std::string & rutaArchivo={})` | Schreibt die normalisierte Zuordnung mit dem Format `{"version": 1, "apps": {...}}` über `ConfigPersistence::escribirJson` auf die Festplatte und aktualisiert den Cache mit der Zuordnung und dem neuen Änderungsdatum unter dem mutex. |
| `inline void establecer(const std::string & extension,const std::string & comandoApp,const std::string & rutaArchivo={})` | Weist der angegebenen Erweiterung `comandoApp` zu und speichert die Zuordnung auf der Festplatte; bleibt der Befehl leer, wird der Eintrag entfernt. Tut nichts, wenn die Erweiterung leer ist. |
| `inline void quitar(const std::string & extension,const std::string & rutaArchivo={})` | Entfernt die der Erweiterung zugewiesene Anwendung und speichert die Zuordnung; entspricht `establecer` mit einem leeren Befehl. |
| `inline void invalidarCache()` | Leert den Cache der Anwendungszuordnung unter dem mutex, sodass beim nächsten Lesen die Datei erneut gelesen wird. |

## [`Configuracion/AtajosTecladoEditor.h`](../../FunshiEngineGL/src/Configuracion/AtajosTecladoEditor.h)

### `enum AccionEditor`

Aufzählung der Editoraktionen, die einem Tastenkürzel zugewiesen werden können: Kamerabewegung, Cursorerfassung, Speichern, Rückgängig und Wiederholen, Auswahl, Ein- und Ausblenden der Oberfläche, Steuerung der Simulation, Gizmo-Modi und Achsenführungen. `Total` gibt die Anzahl der Aktionen an und indiziert die Arrays der Kombinationen und Metadaten.

### `enum CategoriaAtajoEditor`

Aufzählung der Kategorien, in die die Tastenkürzel des Editors in der Konfigurationsoberfläche gruppiert werden: `Navegacion`, `Edicion`, `Interfaz`, `Simulacion` und `Gizmo`.

### `struct CombinacionTecla`

Einer Aktion zugewiesene Tastenkombination: kanonischer Name der Taste im GLFW-Format ohne Präfix (zum Beispiel `"W"`, `"SPACE"`, `"F5"`, `"D1"`) und die Modifikatoren Strg, Umschalt und Alt. Eine Kombination ohne Taste und ohne Modifikatoren ist leer.

| Funktion | Beschreibung |
|---|---|
| `bool tieneModificadores() const` | Gibt `true` zurück, wenn die Kombination mindestens einen der Modifikatoren Strg, Umschalt oder Alt enthält. |
| `bool vacia() const` | Gibt `true` zurück, wenn die Kombination weder Taste noch Modifikatoren hat, das heißt, wenn die Aktion nicht zugewiesen ist. |
| `bool operator ==(const CombinacionTecla & o) const` | Gibt `true` zurück, wenn beide Kombinationen dieselbe Taste und dieselben Modifikatoren haben. |
| `bool operator !=(const CombinacionTecla & o) const` | Gibt die Negation von `operator==` zwischen zwei Kombinationen zurück. |
| `std::string formatear() const` | Gibt den lesbaren Text der Kombination zurück, zum Beispiel `"Ctrl+Shift+S"`; die Zifferntasten `D0`–`D9` werden als ihre Ziffer angezeigt, eine reine Modifikatorkombination lässt das abschließende `+` weg und eine leere ergibt `"Sin asignar"`. |

### `struct MetadatoAccionEditor`

Statische Metadaten einer Editoraktion: JSON-Schlüssel, Beschriftung für die Oberfläche, Kategorie, Standardkombination, ob es sich um eine kontinuierliche Bewegung handelt (ohne Modifikatoren, wird ausgewertet, solange die Taste gedrückt ist) und ob sie nur mit Modifikatoren ausgelöst wird.

### `class MapaAtajosEditor`

Tastenkürzelzuordnung des Editors: speichert eine `CombinacionTecla` für jede `AccionEditor` und bietet die Tabelle der GLFW-Tastennamen und -codes, die Metadaten jeder Aktion, Standardwerte für 3D- und 2D-Projekte, Abfragen zur Übereinstimmung mit Tastaturereignissen und die Erkennung von Konflikten.

| Funktion | Beschreibung |
|---|---|
| `MapaAtajosEditor()` | Konstruktor: initialisiert alle Aktionen mit ihren Standardkombinationen für den 3D-Modus. |
| `static inline const std::array<std::pair<const char *,int>,85> & tablaTeclas()` | Gibt die statische Tabelle mit 85 Paaren kanonischer Name → GLFW-Tastencode zurück (Buchstaben, Ziffern `D0`–`D9`, Zeichen, Navigationstasten, F1–F12, Ziffernblock und `LEFT_SHIFT`). |
| `static inline std::string normalizarNombre(const std::string & raw)` | Wandelt den Tastennamen in Großbuchstaben um und überführt eine einzelne Ziffer in ihre kanonische Form mit dem Präfix `D` (zum Beispiel `"1"` → `"D1"`). |
| `static inline int codigoDeNombre(const std::string & nombre)` | Gibt den GLFW-Code zurück, der dem normalisierten Tastennamen entspricht, einschließlich Shift, Control und Alt beider Seiten; gibt -1 zurück, wenn der Name leer ist oder nicht erkannt wird. |
| `static inline std::string nombreDeCodigo(int codigo)` | Gibt den kanonischen Namen eines GLFW-Tastencodes zurück, einschließlich der rechten Modifikatoren und von Strg oder Alt; gibt eine leere Zeichenkette zurück, wenn der Code nicht in der Tabelle steht. |
| `static inline bool esModificadorPuro(int codigo)` | Gibt `true` zurück, wenn der GLFW-Code einer Modifikatortaste entspricht (Shift, Control, Alt oder Super, links oder rechts; Codes 340 bis 347). |
| `static inline const char * nombreCategoria(CategoriaAtajoEditor cat)` | Gibt den sichtbaren Namen einer Tastenkürzelkategorie zurück; `Gizmo` wird als `"Gizmo y guias"` angezeigt und ein unbekannter Wert als `"General"`. |
| `static inline const std::array<MetadatoAccionEditor,kTotalAccionesEditor> & metadatos()` | Gibt die statische Metadatentabelle aller Aktionen des Editors zurück, mit ihrem JSON-Schlüssel, ihrer Bezeichnung, ihrer Kategorie und ihrer Standardkombination (zum Beispiel WASD für die Kamera, Strg+S zum Speichern und F5–F7 für die Simulation). |
| `static inline const MetadatoAccionEditor & metadato(AccionEditor accion)` | Gibt die Metadaten der angegebenen Aktion zurück. |
| `static inline bool accionPorClaveJson(const std::string & clave,AccionEditor & out)` | Sucht die Aktion, deren JSON-Schlüssel mit `clave` übereinstimmt, und schreibt sie in `out`. Gibt `false` zurück, wenn keine existiert. |
| `static inline MapaAtajosEditor porDefecto3D()` | Gibt eine Belegung mit den Standardkombinationen für 3D-Projekte zurück. |
| `static inline MapaAtajosEditor porDefecto2D()` | Gibt eine Belegung mit den Standardkombinationen für 2D-Projekte zurück, in der Vorwärts und Rückwärts Leertaste und linke Umschalttaste verwenden und Auf und Ab W und S. |
| `void restablecer(bool modo2D=false)` | Setzt alle Aktionen auf ihre Standardkombination zurück, in der 2D-Variante, wenn `modo2D` wahr ist. |
| `void restablecerAccion(AccionEditor accion,bool modo2D=false)` | Setzt eine Aktion auf ihre Standardkombination zurück; im 2D-Modus werden die Tasten für vorwärts/rückwärts und hoch/runter der Kamera vertauscht. |
| `const CombinacionTecla & obtener(AccionEditor accion) const` | Gibt die der Aktion zugewiesene Kombination zurück. |
| `void establecer(AccionEditor accion,CombinacionTecla combinacion)` | Weist einer Aktion eine Kombination unter Anwendung ihrer Einschränkungen zu: bei reinen Modifikatoraktionen wird die Taste verworfen, der Tastenname normalisiert, die Zuweisung ignoriert, wenn die Taste nicht erkannt wird, die Modifikatoren gelöscht, wenn die Taste leer bleibt, und bei kontinuierlichen Bewegungen werden sie immer verworfen. |
| `bool coincide(AccionEditor accion,int codigoGlfw,int modsGlfw) const` | Gibt `true` zurück, wenn Tastencode und Modifikatormaske eines GLFW-Ereignisses exakt mit der Kombination der Aktion übereinstimmen; gibt `false` zurück, wenn die Aktion keine Taste hat. |
| `bool coincideModificadores(AccionEditor accion,bool ctrl,bool shift,bool alt) const` | Gibt `true` zurück, wenn die Aktion nur Modifikatoren zugewiesen ist und der empfangene Zustand von Ctrl, Shift und Alt exakt mit ihnen übereinstimmt. |
| `bool coincideModificadoresGlfw(AccionEditor accion,int modsGlfw) const` | Wie `coincideModificadores`, nimmt aber die GLFW-Modifikatormaske entgegen (`0x1` Shift, `0x2` Ctrl, `0x4` Alt). |
| `bool coincideTecla(AccionEditor accion,int codigoGlfw) const` | Gibt `true` zurück, wenn der GLFW-Tastencode mit der Taste der Aktion übereinstimmt, ohne Modifikatoren zu vergleichen; wird für Aktionen mit kontinuierlicher Bewegung verwendet. |
| `std::vector<AccionEditor> conflictosPara(AccionEditor accion) const` | Gibt die übrigen Aktionen zurück, die exakt dieselbe Kombination wie `accion` haben; die Liste bleibt leer, wenn die Aktion nicht zugewiesen ist. |
| `bool operator ==(const MapaAtajosEditor & o) const` | Gibt `true` zurück, wenn beide Belegungen für alle Aktionen dieselben Kombinationen haben. |
| `bool operator !=(const MapaAtajosEditor & o) const` | Gibt die Negation von `operator==` zwischen zwei Tastenkürzelbelegungen zurück. |

### `struct GestorPerfilesAtajosEditor`

Verwaltung der Tastenkürzelprofile des Editors: enthält die globalen 3D- und 2D-Profile, benutzerdefinierte Profile nach Name und die Profilzuweisung zu jedem Projekt. Ermittelt die aktive Zuordnung anhand des Projekts und seiner Dimension und wird innerhalb der Editorkonfiguration gespeichert.

| Funktion | Beschreibung |
|---|---|
| `static inline bool esReservado(const std::string & id)` | Gibt `true` zurück, wenn die Kennung reserviert ist: leer, `"__global_3d__"`, `"__global_2d__"` oder `"__auto__"`. |
| `void restablecer()` | Setzt die globalen Profile auf ihre Standardwerte zurück und löscht die benutzerdefinierten Profile und die projektbezogenen Zuordnungen. |
| `const MapaAtajosEditor & resolverParaProyecto(const std::string & nombreProyecto,bool esProyecto2D) const` | Gibt die dem Projekt entsprechende Tastenkürzelzuordnung zurück: das zugewiesene Profil, falls vorhanden; gibt es keine gültige Zuordnung, die globale 2D- oder 3D-Zuordnung je nach `esProyecto2D`. |
| `std::string perfilAsignadoA(const std::string & nombreProyecto) const` | Gibt die Kennung des dem Projekt zugewiesenen Profils zurück oder eine leere Zeichenkette, wenn keine Zuordnung besteht, die Automatik aktiv ist oder das zugewiesene benutzerdefinierte Profil nicht existiert. |
| `void asignarPerfilAProyecto(const std::string & nombreProyecto,const std::string & perfilId)` | Weist einem Projekt ein Profil zu, wenn das Profil global oder ein vorhandenes benutzerdefiniertes Profil ist; bei leerer Kennung oder `"__auto__"` entfernt sie die Zuweisung, damit das automatische Profil verwendet wird. |
| `bool crearPerfil(const std::string & nombre,const MapaAtajosEditor & base)` | Erstellt ein benutzerdefiniertes Profil mit dem angegebenen Namen und der angegebenen Basiszuordnung. Gibt `false` zurück, wenn der Name reserviert ist oder bereits existiert. |
| `std::string crearOAsignarPerfilParaProyecto(const std::string & nombreProyecto,bool esProyecto2D)` | Stellt sicher, dass das Projekt ein eigenes Profil namens `"Proyecto: <nombre>"` hat, erstellt es als Kopie der aktuell aufgelösten Zuordnung, falls es nicht existiert, und weist es dem Projekt zu. Gibt den Namen des Profils zurück oder eine leere Zeichenkette, wenn der Projektname leer ist. |
| `bool eliminarPerfil(const std::string & nombre)` | Entfernt ein benutzerdefiniertes Profil und entfernt die Zuweisungen der Projekte, die es verwendeten. Gibt `false` zurück, wenn der Name reserviert ist oder nicht existiert. |
| `MapaAtajosEditor * obtenerMutable(const std::string & perfilId)` | Gibt einen veränderbaren Zeiger auf das angegebene Profil (global oder benutzerdefiniert) zurück oder `nullptr`, wenn es nicht existiert. |
| `const MapaAtajosEditor & obtener(const std::string & perfilId,bool fallback2D=false) const` | Gibt das angegebene Profil zurück; existiert es nicht, wird je nach `fallback2D` das globale 2D- oder 3D-Profil zurückgegeben. |
| `void renombrarProyecto(const std::string & anterior,const std::string & nuevo)` | Überträgt die Profilzuordnung eines umbenannten Projekts auf seinen neuen Namen; verwendete das Projekt sein automatisches Profil `"Proyecto: <anterior>"` und ist der neue Name frei, wird auch dieses Profil umbenannt. |
| `void eliminarProyecto(const std::string & nombre)` | Entfernt die Profilzuweisung des angegebenen Projekts. |
| `bool operator ==(const GestorPerfilesAtajosEditor & o) const` | Gibt `true` zurück, wenn beide Manager gleiche globale Profile, benutzerdefinierte Profile und Zuordnungen haben. |
| `bool operator !=(const GestorPerfilesAtajosEditor & o) const` | Gibt die Negation von `operator==` zwischen zwei Profilmanagern zurück. |

## [`Configuracion/CamaraEdicion.h`](../../FunshiEngineGL/src/Configuracion/CamaraEdicion.h)

### `struct CamaraEdicion`

Gespeicherter Zustand der freien Kamera des Editor-Viewports für eine Szene: ob sie konfiguriert ist, Position, Rotation als Quaternion, Sichtfeld, orthografische Größe und Projektionstyp (0 perspektivisch, 1 orthografisch). Wird in der Projektkonfiguration gespeichert.

| Funktion | Beschreibung |
|---|---|
| `bool operator ==(const CamaraEdicion & o) const` | Gibt `true` zurück, wenn beide Kameras gleichen Konfigurationsindikator, gleiche Position, Rotation, gleiches Sichtfeld, gleiche orthografische Größe und Projektion haben. |
| `bool operator !=(const CamaraEdicion & o) const` | Gibt die Negation von `operator==` zwischen zwei `CamaraEdicion` zurück. |

### `struct EstadoEscenaEditor`

Einer Szene zugeordneter Editorzustand: Kennung der aktiven Kamera (-1, falls keine) und die freie Bearbeitungskamera. `ConfigPersistence::Proyecto` speichert einen pro Szene.

| Funktion | Beschreibung |
|---|---|
| `bool operator ==(const EstadoEscenaEditor & o) const` | Gibt `true` zurück, wenn beide Zustände dieselbe aktive Kamera und dieselbe Bearbeitungskamera haben. |
| `bool operator !=(const EstadoEscenaEditor & o) const` | Gibt die Negation von `operator==` zwischen zwei `EstadoEscenaEditor` zurück. |

## [`Configuracion/ConfigPersistence.h`](../../FunshiEngineGL/src/Configuracion/ConfigPersistence.h)

### `class ConfigPersistence`

Serialisierung der Editorkonfiguration in JSON. Definiert die Strukturen `General` (globale Konfiguration) und `Proyecto` (Konfiguration pro Projekt) und bietet statische Funktionen, um sie auf der Festplatte zu lesen und zu schreiben, sowie um `Apariencia` in JSON umzuwandeln und umgekehrt.

| Funktion | Beschreibung |
|---|---|
| `static void escribirJson(const std::string & ruta,const nlohmann::json & j)` | Schreibt das JSON atomar nach `ruta` und erstellt die Elternverzeichnisse; delegiert an die interne Funktion `escribirJson`. |
| `static nlohmann::json leerJson(const std::string & ruta)` | Liest das JSON aus `ruta`; gibt ein leeres Objekt zurück, wenn die Datei fehlt oder ungültig ist. |
| `static General cargarGeneral(const std::string & ruta="")` | Lädt die allgemeine Konfiguration aus `ruta` oder, wenn diese leer ist, aus dem kanonischen Pfad und toleriert eine fehlende oder ungültige Datei mit Standardwerten. Liest die normalisierte Sprache, Empfindlichkeiten, Lautstärke, Skalierung, Erscheinungsbild, 3D- und 2D-Tastenkürzelzuordnungen, benutzerdefinierte Profile, projektbezogene Zuweisungen und Mods; ist kein `ultimoProyecto` vorhanden, liest sie auch den Abschnitt `menu`. |
| `static void guardarGeneral(const General & g,const std::string & ruta="")` | Serialisiert die allgemeine Konfiguration als JSON (Sprache, Empfindlichkeiten, Lautstärke, Skalierung, Erscheinungsbild, 3D- und 2D-Tastenkürzelbelegungen, benutzerdefinierte Profile, projektspezifische Zuordnungen und Mods) und schreibt sie atomar nach `ruta` oder in den kanonischen Pfad. Als 3D-Belegung wird `atajosEditor` verwendet, wenn die globale 3D-Belegung die Standardwerte hat und `atajosEditor` nicht. |
| `static Proyecto cargarProyecto(const std::string & nombreProyecto,const std::string & ruta="")` | Lädt die Projektkonfiguration aus `ruta` oder aus ihrem kanonischen Pfad; ist dieser leer und gibt es keinen expliziten Pfad, wird `Memory/Configuracion.json` versucht. Liest den Abschnitt `editor` (Gizmo, Kameras, Szenen, Dimension, Fenster) und die Mods, mit Standardwerten für fehlende Angaben. |
| `static void guardarProyecto(const Proyecto & p,const std::string & nombreProyecto,const std::string & ruta="")` | Speichert die Projektkonfiguration über das vorhandene JSON auf der Festplatte und behält unbekannte Schlüssel bei; entspricht `guardarProyectoFusionado` ohne Basiszustand. |
| `static Proyecto guardarProyectoFusionado(const Proyecto & actual,const Proyecto * base,const std::string & nombreProyecto,const std::string & ruta="")` | Schreibt die Projektkonfiguration und behält unbekannte Schlüssel der Datei bei. Existiert sie auf der Festplatte und wird `base` übergeben, übernimmt jedes Feld den lokalen Wert, wenn er sich von `base` unterscheidet, andernfalls den Wert von der Festplatte; die Zuordnungen von Szenen, Fenstern und Mods werden schlüsselweise zusammengeführt. Gibt die resultierende, geschriebene Konfiguration zurück. |
| `static nlohmann::json aparienciaToJson(const Apariencia & a)` | Wandelt eine `Apariencia` in JSON mit Theme, Schwarzweiß, Akzent, oberer und unterer Himmelsfarbe, Schlüssel des Skybox-Presets, Ausblendradius, Collider-Farbe und, falls vorhanden, dem Objekt `colores` mit den benutzerdefinierten Farben um. |
| `static Apariencia jsonToApariencia(const nlohmann::json & j)` | Erstellt eine `Apariencia` aus JSON und validiert dabei jedes Feld: fehlen `fondoSuperior` oder `fondoInferior`, wird der Schlüssel `fondo` verwendet; die Farben des Himmels und des Colliders werden auf [0, 1] begrenzt, das Preset wird als Schlüssel oder Ganzzahl akzeptiert, `radioDifuminado` auf den zulässigen Bereich beschränkt und die benutzerdefinierten Farben werden gelesen. |
| `static nlohmann::json coloresToJson(const Apariencia & a)` | Gibt ein JSON-Objekt zurück, das nur die benutzerdefinierten Farben des Erscheinungsbilds (Rollen, Zustände, Hervorhebung und Markierungen) enthält, indiziert nach ihrem Schlüssel. |
| `static void jsonAColores(const nlohmann::json & j,Apariencia & a)` | Liest aus dem JSON-Objekt `colores` die benutzerdefinierten Farben für Rollen, Zustände, Hervorhebung und Marker und setzt sie in `a`; ungültige Einträge werden ignoriert. |

### `struct ConfigPersistence::General`

In `Configuraciones/Configuracion.json` gespeicherte globale Editorkonfiguration: zuletzt geöffnetes Projekt, Sprache, Kameraempfindlichkeiten, Master-Lautstärke, Oberflächenskalierung, Erscheinungsbildprofil, Tastenkürzel und Tastenkürzelprofile sowie aktivierte Engine-Mods.

### `struct ConfigPersistence::Proyecto`

In `Memory/ConfiguracionProyecto.json` gespeicherte Konfiguration eines Projekts: Kamerafenster, Operation und Raum des Gizmos, aktive Kamera und Bearbeitungskamera der geöffneten Szene, Zustand pro Szene, 2D/3D-Dimension, geöffnete Panels und aktivierte Mods des Projekts.

## [`Configuracion/ConfigPersistence.cpp`](../../FunshiEngineGL/src/Configuracion/ConfigPersistence.cpp)

### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `int pidActualConfig()` | Gibt die Kennung des aktuellen Prozesses zurück (`_getpid` unter Windows, `getpid` auf den übrigen Systemen), die zum Benennen temporärer Dateien verwendet wird. |
| `void escribirJson(const std::string & ruta,const nlohmann::json & j)` | Schreibt das JSON atomar mit 2 Leerzeichen Einrückung: erstellt die Elternverzeichnisse, schreibt in eine pro Prozess und Sequenz eindeutige temporäre Datei und benennt diese auf `ruta` um. Schlägt das Umbenennen fehl, wird die temporäre Datei gelöscht und direkt auf das Ziel geschrieben; kann die temporäre Datei nicht geöffnet werden, wird nichts geschrieben. |
| `nlohmann::json leerJson(const std::string & ruta)` | Liest und parst das JSON aus `ruta`. Gibt ein leeres Objekt zurück, wenn die Datei nicht existiert, der Inhalt kein Objekt ist oder das Parsen fehlschlägt; in letzterem Fall wird eine Diagnosewarnung protokolliert. |
| `void leerCamaraEdicion(const nlohmann::json & ce,CamaraEdicion & out)` | Füllt `out` aus dem JSON-Objekt `camaraEdicion` und akzeptiert nur endliche numerische Werte: Position mit 3 Komponenten, Rotation mit 4, Sichtfeld zwischen 1 und 179, orthografische Größe größer als 0.01 und Projektion 0 oder 1. Markiert die Kamera nur dann als konfiguriert, wenn die Position gültig ist. |
| `nlohmann::json camaraEdicionAJson(const CamaraEdicion & c)` | Wandelt eine `CamaraEdicion` in ein JSON-Objekt mit `posicion`, `rotacion`, `fov`, `orthoSize` und `proyeccion` um. |
| `nlohmann::json colorAJson(const ColorOpcional & c)` | Wandelt eine `ColorOpcional` in eine JSON-RGBA-Liste aus vier Zahlen um. |
| `bool jsonAColor(const nlohmann::json & j,ColorOpcional & out)` | Liest eine JSON-Farbe `[r,g,b]` oder `[r,g,b,a]`, begrenzt jeden Kanal auf [0, 1] und setzt sie als benutzerdefiniert in `out`. Gibt `false` zurück, wenn es keine Liste aus 3 oder 4 endlichen Zahlen ist. |

## [`Configuracion/ConfigRendimiento.h`](../../FunshiEngineGL/src/Configuracion/ConfigRendimiento.h)

### `struct ConfigRendimiento`

Leistungsschalter eines Projekts, gespeichert in `Memory/Rendimiento.json`: Profil, Zeichenoptionen, Qualität, Schatten und Physik. Hängt weder von OpenGL noch von GLFW ab und wird daher vom Editor, vom exportierten Spiel und von der CLI verwendet; bewahrt beim Speichern unbekannte Schlüssel der Datei, und `actual()` stellt die globale Instanz bereit.

| Funktion | Beschreibung |
|---|---|
| `static const char * nombre(Perfil p)` | Gibt den kleingeschriebenen Namen eines Profils zurück (`"bajo"`, `"medio"`, `"alto"` oder `"personalizado"`). |
| `static bool perfilDesdeNombre(const std::string & n,Perfil & p)` | Wandelt den Namen `n` in ein `Perfil` um und schreibt es in `p`. Gibt `false` zurück, wenn der Name nicht erkannt wird. |
| `static const char * nombre(AnimacionFueraDeCamara a)` | Gibt den kleingeschriebenen Namen des Animationsmodus außerhalb der Kamera zurück (`"normal"`, `"reducir"` oder `"pausar"`). |
| `static bool animacionDesdeNombre(const std::string & n,AnimacionFueraDeCamara & a)` | Wandelt den Namen `n` in einen Modus `AnimacionFueraDeCamara` um und schreibt ihn in `a`. Gibt `false` zurück, wenn der Name nicht erkannt wird. |
| `void aplicarPerfil(Perfil p)` | Wendet ein vordefiniertes Profil an: passt die minimale Größe in Pixeln, den LOD-Bias, die entfernungsabhängigen Partikel, die Animation außerhalb der Kamera sowie Entfernung und Auflösung der Schatten an und aktiviert Culling nach Frustum und Entfernung, Instancing, statisches Batching, LOD und Schatten-Cache. Mit `Personalizado` ändert sie nur das Profil; die Physik ändert sie nie. |
| `int validar()` | Begrenzt alle Werte auf ihre gültigen Bereiche: Distanzen, Größen, LOD-Bias, Impostor-Auflösung (Zweierpotenz zwischen 64 und 512), Impostor-Ansichten (1, 4, 8 oder 16), Schattenauflösung (Zweierpotenz zwischen 256 und 8192), Physik-Hz und -Teilschritte, Anzahl der Ebenen und `noChocan`-Paare sortiert, im Bereich und ohne Wiederholung. Gibt die Anzahl der korrigierten Werte zurück. |
| `nlohmann::json aJson() const` | Serialisiert die Konfiguration als JSON auf einer Kopie von `original`, sodass unbekannte Schlüssel erhalten bleiben, und schreibt Version, Profil und die Gruppen `dibujado`, `calidad`, `sombras` und `fisica`. |
| `static ConfigRendimiento desdeJson(const nlohmann::json & j,std::string * error=nullptr)` | Erstellt eine Konfiguration aus JSON, indem jeder bekannte Schlüssel mit seinem Typ gelesen wird; Werte falschen Typs werden ignoriert und das erste Problem wird in `error` geschrieben, sofern nicht null. Speichert das JSON in `original` und ruft abschließend `validar()` auf. |
| `static bool cargar(const std::string & ruta,ConfigRendimiento & salida,std::string * error=nullptr)` | Lädt die Konfiguration aus `ruta` in `salida`. Existiert die Datei nicht, behält sie die Standardwerte bei und gibt `true` zurück; gibt `false` mit dem Grund in `error` zurück, wenn sie nicht geöffnet werden kann oder die JSON ungültig ist. |
| `bool guardar(const std::string & ruta,std::string * error=nullptr) const` | Schreibt die Konfiguration nach `ruta`, legt dabei die übergeordneten Verzeichnisse an und verwendet eine `.tmp`-Datei, die anschließend über das Ziel umbenannt wird. Gibt `false` mit dem Grund in `error` zurück, wenn das Schreiben oder Ersetzen fehlschlägt. |
| `static ConfigRendimiento & actual()` | Gibt die statische globale Instanz der Leistungskonfiguration zurück, die die laufende Engine verwendet. |

### `enum ConfigRendimiento::Perfil`

Vordefiniertes Leistungsprofil: `Bajo`, `Medio`, `Alto` oder `Personalizado` (die Werte werden manuell eingestellt).

### `enum ConfigRendimiento::AnimacionFueraDeCamara`

Verhalten der Animationen von Objekten außerhalb der Kamera: `Normal` (werden immer aktualisiert), `Reducir` (werden seltener aktualisiert) oder `Pausar`.

### `struct ConfigRendimiento::Dibujado`

Zeichenoptionen: Culling nach Frustum, nach Entfernung und nach minimaler Größe in Pixeln, Backface-Culling, Sortierung der Objekte, Instancing, statisches Batching, Okklusion und Aufteilung von Meshes in Cluster mit ihrer Mindestanzahl an Dreiecken, Frustum-Rand und stets geladenem Nahbereichsradius.

### `struct ConfigRendimiento::Calidad`

Qualitätsoptionen: Detailstufen (LOD) mit ihrem Bias und automatischer Generierung, Impostoren für entfernte Meshes mit ihrem Schwellenwert, Auflösung pro Ansicht und Anzahl der Ansichten, entfernungsabhängige Reduzierung der Partikel und Verhalten der Animationen außerhalb der Kamera.

### `struct ConfigRendimiento::Sombras`

Schattenoptionen: maximale Entfernung (0 verwendet die jedes Lichts), Wiederverwendung statischer Shadow-Maps und maximale Auflösung der Map.

### `struct ConfigRendimiento::Fisica`

Physikoptionen: Simulationsfrequenz in Hz, maximale Teilschritte, Interpolation, Ruhezustand von Körpern, unsichtbarer Boden bei y = -1, vereinfachte Hülle für große `MallaCollider`, Namen der Kollisionsebenen (bis zu 32) und Ebenenpaare, die nicht miteinander kollidieren.

| Funktion | Beschreibung |
|---|---|
| `std::uint32_t mascaraCapa(int capa) const` | Gibt die 32-Bit-Maske der Ebenen zurück, mit denen `capa` kollidiert: ausgehend von allen aktiven wird das Bit jeder Ebene gelöscht, die mit ihr ein Paar in `noChocan` bildet. |
| `bool chocan(int a,int b) const` | Gibt `true` zurück, wenn die Ebenen `a` und `b` laut `noChocan` miteinander kollidieren. |
| `void fijarChocan(int a,int b,bool si)` | Legt fest, ob die Ebenen `a` und `b` kollidieren: entfernt das Paar aus `noChocan` und fügt es, wenn `si` falsch ist, sortiert wieder hinzu. |

## [`Configuracion/DimensionProyecto.h`](../../FunshiEngineGL/src/Configuracion/DimensionProyecto.h)

### `enum DimensionProyecto`

Dimension eines Projekts, die bei seiner Erstellung gewählt wird: `DosD` (Wert 2, XY-Ebene mit orthografischer Kamera) oder `TresD` (Wert 3, Welt mit Tiefe). Der Ganzzahlwert ist derjenige, der in JSON gespeichert wird.

### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `inline int dimensionProyectoAEntero(DimensionProyecto d)` | Gibt die persistierte Ganzzahl der Dimension (2 oder 3) zurück. |
| `inline DimensionProyecto dimensionProyectoDesdeEntero(int valor)` | Wandelt die persistierte Ganzzahl in `DimensionProyecto` um: 2 ergibt `DosD`, jeder andere Wert `TresD`. |

## [`Configuracion/EditorConfig.h`](../../FunshiEngineGL/src/Configuracion/EditorConfig.h)

### `class EditorConfig`

Editorkonfiguration im Speicher. Fasst in `Datos` die allgemeine Konfiguration und die des aktiven Projekts zusammen, lädt und speichert sie über `ConfigPersistence`, stellt die Pfade von `ProjectPaths` und die Projektverwaltung von `ProjectManager` als statische Funktionen bereit und wandelt Asset-Pfade zwischen absolut und relativ zum Ordner `src` des Projekts um.

| Funktion | Beschreibung |
|---|---|
| `static std::string directorioBaseDatos()` | Gibt das Stammverzeichnis `FunshiEngine-DATA` zurück; delegiert an `ProjectPaths::directorioBase`. |
| `static std::string directorioProyecto(const std::string & nombreProyecto="Nuevo Proyecto")` | Gibt das Stammverzeichnis des Projekts zurück, aufgelöst aus der Projekt-Registry oder unter `Proyects/`; delegiert an `ProjectPaths::directorioProyecto`. |
| `static std::string directorioMemory(const std::string & nombreProyecto="Nuevo Proyecto")` | Gibt das Verzeichnis `Memory` des Projekts zurück; delegiert an `ProjectPaths::directorioMemory`. |
| `static std::string directorioSrc(const std::string & nombreProyecto="Nuevo Proyecto")` | Gibt das Verzeichnis `src<Proyecto>` des Projekts zurück, das Stammverzeichnis des Datei-Explorers; delegiert an `ProjectPaths::directorioSrc`. |
| `static std::string nombreRaizSrc(const std::string & nombreProyecto="Nuevo Proyecto")` | Gibt den Namen des Ordners `src<Proyecto>` zurück; delegiert an `ProjectPaths::nombreRaizSrc`. |
| `static std::string rutaConfiguracionGeneral()` | Gibt den Pfad von `Configuraciones/Configuracion.json` zurück; delegiert an `ProjectPaths::rutaConfiguracionGeneral`. |
| `static std::string rutaConfiguracionProyecto(const std::string & nombreProyecto="Nuevo Proyecto")` | Gibt den Pfad von `Memory/ConfiguracionProyecto.json` des Projekts zurück; delegiert an `ProjectPaths::rutaConfiguracionProyecto`. |
| `static std::string directorioBinarios(const std::string & nombreProyecto="Nuevo Proyecto")` | Gibt das Verzeichnis `Memory/Binarios` des Projekts zurück; delegiert an `ProjectPaths::directorioBinarios`. |
| `static std::string rutaScenePrefijo(const std::string & nombreProyecto="Nuevo Proyecto")` | Gibt das Präfix `Memory/Binarios/Scene` der binären Szenendateien zurück; delegiert an `ProjectPaths::rutaScenePrefijo`. |
| `static std::string rutaSceneBBDD(const std::string & nombreProyecto="Nuevo Proyecto")` | Gibt den Pfad von `Memory/Binarios/SceneBBDDObjetos.txt` zurück; delegiert an `ProjectPaths::rutaSceneBBDD`. |
| `static std::string rutaSceneDir(const std::string & nombreProyecto="Nuevo Proyecto")` | Gibt das Verzeichnis `Memory/Binarios/Scene/` des Projekts zurück; delegiert an `ProjectPaths::rutaSceneDir`. |
| `static std::string rutaImguiIni(const std::string & nombreProyecto="Nuevo Proyecto")` | Gibt den Pfad der `imgui.ini` des Projekts in `Memory` zurück; delegiert an `ProjectPaths::rutaImguiIni`. |
| `static std::string directorioScripts(const std::string & nombreProyecto="Nuevo Proyecto")` | Gibt das Verzeichnis `Scripts` innerhalb von `src<Proyecto>` zurück; delegiert an `ProjectPaths::directorioScripts`. |
| `static std::string directorioExportaciones()` | Gibt das Verzeichnis `Exportaciones` von `FunshiEngine-DATA` zurück; delegiert an `ProjectPaths::directorioExportaciones`. |
| `static std::string directorioExportacion(const std::string & nombreExportacion)` | Gibt das Verzeichnis eines konkreten Exports innerhalb von `Exportaciones` zurück; delegiert an `ProjectPaths::directorioExportacion`. |
| `static std::string directorioProyects()` | Gibt das Verzeichnis `Proyects` von `FunshiEngine-DATA` zurück; delegiert an `ProjectPaths::directorioProyects`. |
| `static std::string directorioConfiguraciones()` | Gibt das Verzeichnis `Configuraciones` von `FunshiEngine-DATA` zurück; delegiert an `ProjectPaths::directorioConfiguraciones`. |
| `static void asegurarEstructuraProyecto(const std::string & nombreProyecto="Nuevo Proyecto")` | Erzeugt über `ProjectManager` die Basisdatenstruktur und die des angegebenen Projekts (`"Nuevo Proyecto"`, wenn der Name leer ist). |
| `static void asegurarEstructuraBase()` | Erzeugt die Grundstruktur von `FunshiEngine-DATA`, ohne ein Projekt zu erstellen; delegiert an `ProjectManager::asegurarEstructuraBase`. |
| `static bool renombrarProyecto(const std::string & viejo,const std::string & nuevo)` | Benennt ein Projekt auf der Festplatte um; delegiert an `ProjectManager::renombrarProyecto` und gibt dessen Ergebnis zurück. |
| `static bool eliminarProyecto(const std::string & nombre)` | Entfernt ein Projekt; delegiert an `ProjectManager::eliminarProyecto` und gibt dessen Ergebnis zurück. |
| `static void fijarRaizAssets(const std::string & srcRoot)` | Legt das Asset-Stammverzeichnis fest, das zum Relativieren und Absolutieren gespeicherter Pfade verwendet wird. |
| `static void limpiarRaizAssets()` | Leert die Asset-Wurzel, sodass Pfade nicht mehr umgewandelt werden. |
| `static bool hayRaizAssets()` | Gibt `true` zurück, wenn eine Asset-Wurzel festgelegt ist. |
| `static const std::string & raizAssetsFijada()` | Gibt die festgelegte Asset-Wurzel zurück (leer, wenn keine vorhanden ist). |
| `static std::string relativizarRuta(const std::string & rutaAbsoluta)` | Wandelt einen absoluten Pfad in einen Pfad relativ zur Asset-Wurzel um, wenn er unter ihr liegt (leere Zeichenkette, wenn er mit der Wurzel übereinstimmt); andernfalls oder ohne gesetzte Wurzel wird er unverändert zurückgegeben. |
| `static std::string absolutizarRuta(const std::string & rutaGuardada)` | Wandelt einen gespeicherten relativen Pfad in einen absoluten um, indem das Asset-Stammverzeichnis vorangestellt wird; gibt den Pfad unverändert zurück, wenn er leer ist, bereits absolut ist oder kein Stammverzeichnis gesetzt ist. |
| `static std::string reemplazarPrefijoRuta(const std::string & ruta,const std::string & anterior,const std::string & reemplazo)` | Fällt `ruta` unter das Präfix `anterior`, wird der Pfad mit diesem durch `reemplazo` ersetzten Präfix zurückgegeben; gibt eine leere Zeichenkette zurück, wenn er nicht darunter fällt, `anterior` leer ist oder beide Präfixe gleich sind. |
| `static std::string rutaPorDefecto()` | Gibt den Pfad der allgemeinen Konfiguration zurück, die beim Start ohne Argumente geladen wird. |
| `static std::string directorioProyectoPorDefecto()` | Gibt das Verzeichnis `Memory` des Projekts `"Nuevo Proyecto"` zurück. |
| `void cargar(const std::string & ruta)` | Lädt die allgemeine Konfiguration aus `ruta` (oder der kanonischen) und anschließend die Konfiguration des Projekts, das als aktiv verblieben ist. |
| `void guardar(const std::string & ruta)` | Speichert die allgemeine Konfiguration in `ruta` und die des aktiven Projekts in dessen kanonischem Pfad. |
| `void guardarGeneral(const std::string & ruta="")` | Überträgt die allgemeinen Felder von `Datos` nach `ConfigPersistence::General` und schreibt sie sofort auf die Festplatte; wenn das globale 3D-Profil Standardwerte hat und `atajosEditor` nicht, wird dieses in das Profil kopiert. Markiert das verzögerte Speichern als erledigt und protokolliert den Schreibzeitpunkt. |
| `void cargarGeneral(const std::string & ruta="")` | Lädt die allgemeine Konfiguration und kopiert ihre Felder nach `Datos`, ohne die des Projekts zu verändern; das aktive Projekt wird nur ersetzt, wenn die Datei `ultimoProyecto` enthält. |
| `void guardarProyecto(const std::string & nombreProyecto,const std::string & ruta="")` | Speichert die Projektkonfiguration durch Zusammenführen mit der Festplatte: nimmt die geöffnete Szene in die Szenenzuordnung auf, verwendet als Basis den zuletzt gelesenen oder geschriebenen Zustand desselben Pfads, um externe Änderungen zu erhalten, übernimmt das zusammengeführte Ergebnis in `Datos` und registriert es als neue Basis. |
| `void cargarProyecto(const std::string & nombreProyecto,const std::string & ruta="")` | Lädt die Projektkonfiguration und ersetzt die Projektfelder von `Datos` (ohne Zusammenführung mit dem vorherigen Projekt). Speichert das Gelesene und den Pfad als Grundlage für spätere Zusammenführungen. |
| `bool recargarProyectoExterno(const std::string & nombreProyecto,const std::string & ruta="")` | Liest die Projektkonfiguration erneut von der Festplatte und übernimmt nur die extern geänderten Werte, die im Editor nicht verändert wurden, wobei Szenen, Fenster und Mods schlüsselweise zusammengeführt werden. Gibt es für diesen Pfad keine Basis, wird vollständig geladen. Aktualisiert die Basis und gibt `true` zurück, wenn sich ein Datum geändert hat. |
| `void solicitarGuardadoGeneral(const std::string & ruta="")` | Markiert die allgemeine Konfiguration zum Speichern in `ruta` und versucht, sie sofort zu schreiben. |
| `void volcarGuardadoGeneral()` | Schreibt die zum Speichern markierte allgemeine Konfiguration, wenn seit dem letzten Schreiben mindestens 250 ms vergangen sind; ist nichts markiert oder das Intervall nicht verstrichen, geschieht nichts. |
| `const Datos & datos() const` | Gibt eine konstante Referenz auf die Konfigurationsdaten zurück. |
| `Datos & datos()` | Gibt eine veränderbare Referenz auf die Konfigurationsdaten zurück. |
| `const MapaAtajosEditor & resolverAtajosActivos() const` | Gibt die aktive Tastenkürzelzuordnung für das aktuelle Projekt gemäß seinem zugewiesenen Profil und seiner Dimension 2D oder 3D zurück. |
| `void restablecer()` | Setzt die Daten auf ihre Standardwerte zurück und verwirft die Festplattenbasis des Projekts. |

### `struct EditorConfig::Datos`

Konfigurationsdaten des Editors: aktives Projekt, Sprache, Kameraempfindlichkeiten, Master-Lautstärke und Oberflächenskalierung (allgemeiner Teil), Gizmo-Zustand, aktive und Bearbeitungskamera, geöffnete Szene und Zustand pro Szene, Projektdimension und geöffnete Panels (Projektteil), Engine- und Projekt-Mods, Erscheinungsbild und Tastenkürzel.

### `struct EditorConfig::BaseProyectoDisco`

Kopie der Projektfelder, wie sie zuletzt von der Festplatte gelesen oder auf sie geschrieben wurden, zusammen mit ihrem Pfad; dient als Grundlage, um beim Speichern oder Neuladen zu erkennen, was im Editor und was extern geändert wurde.

## [`Configuracion/EditorConfig.cpp`](../../FunshiEngineGL/src/Configuracion/EditorConfig.cpp)

### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `std::string & raizAssets()` | Gibt eine Referenz auf die statische Zeichenkette zurück, die die Asset-Wurzel des aktiven Projekts (Ordner `src<Proyecto>`) speichert, leer, wenn keine festgelegt ist. |
| `bool esRutaAbsoluta(const std::string & ruta)` | Gibt `true` zurück, wenn der Pfad mit `/` oder `\` oder mit einem Laufwerksbuchstaben gefolgt von `:` beginnt. |

## [`Configuracion/ProjectManager.h`](../../FunshiEngineGL/src/Configuracion/ProjectManager.h)

### `class ProjectManager`

Verwaltung von Projekten auf der Festplatte: erstellt die Grundstruktur von `FunshiEngine-DATA`, entdeckt, sucht, erstellt, benennt um, löscht und trennt Projekte und hält dabei das Register `proyectos.json` und die Datei `.fnep` jedes Projekts synchron. Alle ihre Funktionen sind statisch.

| Funktion | Beschreibung |
|---|---|
| `static void asegurarEstructuraBase()` | Erzeugt die Ordner `Proyects`, `Configuraciones`, `Exportaciones` und `Mods`, verschiebt die im Datenstammverzeichnis liegenden Projektordner nach `Proyects`, kopiert `Configuracion.json` aus dem Stammverzeichnis nach `Configuraciones`, falls sie dort fehlt, synchronisiert `proyectos.json` mit `Proyects` und erzeugt die `.fnep` der gültigen Projekte, denen sie fehlt. Kann wiederholt aufgerufen werden. |
| `static std::vector<Proyecto> descubrirProyectos()` | Gibt die nach Namen sortierte Liste der auf der Festplatte vorhandenen Projekte zurück, zuerst aus `proyectos.json` und danach aus den Ordnern von `Proyects`, ohne Duplikate nach Namen und unter Verwerfung ungültiger oder mit einem Punkt beginnender Namen. |
| `static std::optional<Proyecto> buscarProyecto(const std::string & nombre)` | Sucht ein Projekt nach Namen, indem sein Ordner aus dem Register oder aus `Proyects` aufgelöst wird; gibt `std::nullopt` zurück, wenn der Name ungültig ist oder der Ordner nicht existiert. |
| `static bool crearProyecto(const std::string & nombre,const std::string & ubicacionPadre=std::string ())` | Erstellt oder vervollständigt die Struktur eines Projekts (`Memory/Binarios/Scene` und `src<nombre>`) in `ubicacionPadre` oder in `Proyects`, registriert es in `proyectos.json` und stellt seine `.fnep` sicher. Gibt `false` zurück, wenn der Name ungültig ist oder das Schreiben fehlschlägt. |
| `static bool crearProyectoNuevo(const std::string & nombre,std::error_code & error,const std::string & ubicacionPadre=std::string ())` | Erstellt ein neues Projekt, indem sein Ordner exklusiv reserviert wird (schlägt fehl, wenn er bereits existiert), erstellt `Memory/Binarios/Scene` und `src<nombre>`, registriert es, erzeugt die `.fnep` und schreibt eine Standard-`Rendimiento.json`. Schlägt etwas fehl, werden die erstellten Ordner zurückgenommen und der Grund in `error` hinterlegt (`invalid_argument`, `file_exists` oder `io_error`). |
| `static bool renombrarProyecto(const std::string & viejo,const std::string & nuevo)` | Benennt den Projektordner innerhalb desselben übergeordneten Ordners um, zusammen mit seinem Unterordner `src<viejo>`, aktualisiert `proyectos.json` und ersetzt die `.fnep` durch eine mit dem neuen Namen. Gibt `false` zurück, wenn ein Name ungültig ist, die Quelle nicht existiert, das Ziel bereits existiert oder ein Festplattenvorgang fehlschlägt. |
| `static bool eliminarProyecto(const std::string & nombre)` | Entfernt den Projektordner rekursiv und nimmt das Projekt aus `proyectos.json`; die Operation kann nicht rückgängig gemacht werden. Gibt `false` zurück, wenn der Name ungültig ist, der Ordner nicht existiert oder das Löschen fehlschlägt. |
| `static bool desvincularProyecto(const std::string & nombre)` | Entfernt das Projekt aus `proyectos.json`, ohne seinen Ordner zu löschen. Gibt `false` zurück, wenn der Name ungültig ist oder das Schreiben der Registry fehlschlägt. |
| `static void migrarProyectosAntiguosEn(const std::string & base,const std::string & destino)` | Verschiebt jeden Unterordner von `base`, dessen Name ein gültiger Projektname ist und der in `destino` noch nicht existiert, nach `destino`; erstellt `destino`, falls es fehlt. |
| `static void migrarProyectosAntiguos()` | Verschiebt die Projektordner, die sich direkt in der Datenwurzel befinden, nach `Proyects`. |
| `static void migrarConfiguracionGlobal()` | Kopiert `Configuracion.json` aus der Datenwurzel nach `Configuraciones`, wenn sie dort existiert und im Ziel noch nicht vorhanden ist. |
| `static bool crearEstructuraProyecto(const std::string & nombre)` | Erstellt die Ordner `Memory/Binarios/Scene` und `src<nombre>` des Projekts; hat das Projekt keine `SceneBBDDObjetos.txt` und existiert eine in `Binarios` des Daten-Stammverzeichnisses, wird sie zusammen mit ihrem Ordner `Scene` kopiert. Gibt `false` zurück, wenn ein Ordner nicht erstellt werden kann. |

### `struct ProjectManager::Proyecto`

Beschreibung eines entdeckten Projekts: Name, Pfad seines Ordners, Pfad seines Ordners `src<nombre>` und ob es gültig ist (`Memory` und `src<nombre>` existieren).

## [`Configuracion/ProjectManager.cpp`](../../FunshiEngineGL/src/Configuracion/ProjectManager.cpp)

### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `std::error_code makeEc()` | Gibt einen leeren `std::error_code` zurück. |
| `bool crearDirs(const std::string & path,std::error_code & ec)` | Erstellt `path` und seine Elternverzeichnisse; gibt `true` zurück, wenn kein Fehler auftrat, und hinterlegt den Fehler in `ec`. |
| `bool existeDir(const std::string & path)` | Gibt `true` zurück, wenn `path` existiert und ein Verzeichnis ist, ohne Ausnahmen auszulösen. |

## [`Configuracion/ProjectPaths.h`](../../FunshiEngineGL/src/Configuracion/ProjectPaths.h)

### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `std::string elegirRaizDeDatos(const std::string & rutaOriginal,const std::string & rutaUsuario)` | Gibt `rutaOriginal` zurück, wenn er beschreibbar ist, andernfalls `rutaUsuario`, wenn dieser nicht leer und beschreibbar ist; ist keiner beschreibbar, wird `rutaOriginal` zurückgegeben. |
| `std::string directorioEjecutable()` | Gibt das Verzeichnis der ausführbaren Datei mit abschließendem Trennzeichen zurück oder eine leere Zeichenkette, wenn es nicht ermittelt werden kann. |
| `std::string rutaEjecutable()` | Gibt den vollständigen Pfad der ausführbaren Datei des Prozesses zurück (`GetModuleFileNameA` unter Windows, `/proc/self/exe` unter Linux) oder eine leere Zeichenkette, wenn er nicht ermittelt werden kann. |
| `std::string directorioDatosPorUsuario()` | Gibt den benutzerspezifischen Datenordner `FunshiEngineGL` zurück oder eine leere Zeichenkette, wenn der Prozess keine Benutzerumgebungsvariablen hat. |
| `void fijarNombreJuegoActual(const std::string & nombreJuego)` | Legt den Namen des aktiven Spiels fest, der von `directorioGuardadoJuego` verwendet wird, wenn kein Name übergeben wird. |
| `std::string directorioGuardadoJuego(const std::string & nombreJuego="")` | Gibt den Ordner für gespeicherte Spielstände zurück: `FUNSHI_SAVE_DIR`, falls definiert, oder `<base>/Saves/<nombre saneado>`, wobei die Basis in dieser Reihenfolge `FUNSHI_HOME`, `FUNSHI_DATA_DIR`, `FUNSHI_PROJECTS_DATA_DIR`, der Ordner `home` einer Funshi-Hub-Installation, der benutzerspezifische Ordner oder das Daten-Stammverzeichnis ist. |
| `std::string directorioFunshiHome()` | Gibt das gemeinsame Stammverzeichnis `FUNSHI_HOME` des FunshiEngine-Ökosystems zurück, aufgelöst nach Umgebung und Plattform. |
| `std::string directorioBase()` | Gibt das Stammverzeichnis `FunshiEngine-DATA` zurück, in dem Projekte, Szenen und Konfiguration liegen, einmal pro Prozess aufgelöst. |
| `std::string directorioBaseOriginal()` | Gibt den Pfad `FunshiEngine-DATA` neben der ausführbaren Datei zurück, unabhängig davon, ob es das gewählte Stammverzeichnis ist. |
| `bool datosEnRutaDeUsuario()` | Gibt `true` zurück, wenn das aufgelöste Daten-Stammverzeichnis vom Speicherort neben der ausführbaren Datei abweicht. |
| `bool migrarDatosDesdeRutaOriginal(std::string & mensaje)` | Ist die Datenwurzel nicht der Ort neben der ausführbaren Datei, werden die Daten von diesem Ort oder, falls er leer ist, aus dem benutzerspezifischen Ordner `FunshiEngine-DATA` dorthin kopiert, jedoch nur, wenn das Ziel leer ist. Gibt `true` und einen Text für den Benutzer in `mensaje` zurück, wenn etwas kopiert wurde; gibt `false` mit leerem `mensaje` zurück, wenn nichts zu kopieren war, oder mit dem Fehler, wenn das Kopieren fehlschlug. |
| `bool copiarArbolSiDestinoVacio(const std::string & origen,const std::string & destino,std::string & error)` | Kopiert `origen` rekursiv in `destino` unter Beibehaltung symbolischer Links, jedoch nur, wenn `destino` nicht existiert oder leer ist. Gibt `false` mit leerem `error` zurück, wenn das Ziel bereits Inhalt hatte, und `false` mit dem Grund, wenn die Quelle kein Verzeichnis ist oder das Kopieren fehlschlägt. |
| `std::string directorioProyects()` | Gibt den Ordner `Proyects` innerhalb des Daten-Stammverzeichnisses zurück. |
| `std::string directorioConfiguraciones()` | Gibt den Ordner `Configuraciones` innerhalb des Daten-Stammverzeichnisses zurück. |
| `std::string directorioExportaciones()` | Gibt den Ordner `Exportaciones` innerhalb des Daten-Stammverzeichnisses zurück. |
| `std::string directorioToolchains()` | Gibt den Ordner `Toolchains` innerhalb des Daten-Stammverzeichnisses zurück, in dem die heruntergeladenen Build-Werkzeuge gespeichert werden. |
| `std::string rutaRegistroProyectos()` | Gibt den Pfad der Projekt-Registry `proyectos.json` innerhalb von `Proyects` zurück. |
| `std::string directorioProyectoEn(const std::string & ubicacionPadre,const std::string & nombreProyecto)` | Gibt den Ordner `<ubicacionPadre>/<nombre>` eines Projekts zurück oder `Proyects/<nombre>`, wenn der Speicherort leer ist oder nicht normalisiert werden kann; verwendet `"Nuevo Proyecto"`, wenn der Name leer ist. |
| `std::string directorioProyecto(const std::string & nombreProyecto)` | Gibt den in `proyectos.json` registrierten Projektordner zurück oder, falls nicht registriert, `Proyects/<nombre>`; verwendet `"Nuevo Proyecto"`, wenn der Name leer ist. |
| `std::string directorioMemory(const std::string & nombreProyecto)` | Gibt den Ordner `Memory` des Projekts zurück, der dessen Konfiguration, Szenen und Indizes enthält. |
| `std::string directorioBinarios(const std::string & nombreProyecto)` | Gibt den Ordner `Memory/Binarios` des Projekts zurück. |
| `std::string nombreRaizSrc(const std::string & nombreProyecto)` | Gibt den Namen des Asset-Ordners des Projekts zurück, `src<nombre>`, wobei `"Nuevo Proyecto"` verwendet wird, wenn der Name leer ist. |
| `std::string directorioSrc(const std::string & nombreProyecto)` | Gibt den Asset-Ordner `src<nombre>` des Projekts zurück, das Stammverzeichnis des Datei-Explorers. |
| `std::string directorioScripts(const std::string & nombreProyecto)` | Gibt den Ordner `Scripts` innerhalb des Asset-Ordners des Projekts zurück. |
| `std::string rutaConfiguracionGeneral()` | Gibt den Pfad der allgemeinen Konfiguration `Configuraciones/Configuracion.json` zurück. |
| `std::string rutaConfiguracionProyecto(const std::string & nombreProyecto)` | Gibt den Pfad der Projektkonfiguration `Memory/ConfiguracionProyecto.json` zurück. |
| `std::string rutaScenePrefijo(const std::string & nombreProyecto)` | Gibt das Präfix `Memory/Binarios/Scene` der binären Szenendateien des Projekts zurück. |
| `std::string rutaSceneBBDD(const std::string & nombreProyecto)` | Gibt den Pfad von `Memory/Binarios/SceneBBDDObjetos.txt` des Projekts zurück. |
| `std::string rutaSceneDir(const std::string & nombreProyecto)` | Gibt den Ordner `Memory/Binarios/Scene/` des Projekts mit abschließendem Trennzeichen zurück. |
| `std::string rutaIndiceEscenas(const std::string & nombreProyecto)` | Gibt den Pfad des Szenenindex `Memory/Escenas.json` des Projekts zurück. |
| `std::string rutaEscena(const std::string & nombreProyecto,const std::string & prefijoRelativo)` | Gibt den absoluten Pfad einer Szene anhand ihres Präfixes relativ zum Ordner `Memory` des Projekts zurück. |
| `std::string rutaImguiIni(const std::string & nombreProyecto)` | Gibt den Pfad der `imgui.ini` des Projekts in `Memory` zurück. |
| `std::string directorioExportacion(const std::string & nombreExportacion)` | Gibt den Ordner eines konkreten Exports innerhalb von `Exportaciones` zurück. |
| `bool esNombreValido(const std::string & nombre)` | Gibt `true` zurück, wenn der Name nicht leer ist, keines der Zeichen `/ \ : * ? " < > \|` enthält und kein reservierter Name ist. |
| `std::string directorioMods()` | Gibt den globalen Mod-Ordner der Engine, `Mods`, innerhalb des Daten-Stammverzeichnisses zurück. |
| `std::string directorioModsProyecto(const std::string & nombreProyecto)` | Gibt den Ordner `Mods` des Projekts zurück. |

## [`Configuracion/ProjectPaths.cpp`](../../FunshiEngineGL/src/Configuracion/ProjectPaths.cpp)

### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `std::string exeDir()` | Gibt das Verzeichnis der ausführbaren Datei mit abschließendem Trennzeichen zurück, ermittelt mit `GetModuleFileNameA` unter Windows oder `/proc/self/exe` unter Linux; gibt eine leere Zeichenkette zurück, wenn es nicht bestimmt werden kann. |
| `bool esReservado(const std::string & nombre)` | Gibt `true` zurück, wenn der Name einem reservierten Ordner oder einer reservierten Datei des Daten-Stammverzeichnisses entspricht (unter anderem `Proyects`, `Configuraciones`, `Exportaciones`, `Binarios`, `Memory`, `Mods`, `cache`, `Toolchains`, `logs`) oder mit `src` gefolgt von weiteren Zeichen beginnt. |
| `std::string directorioDatosUsuario()` | Gibt den benutzerspezifischen Datenordner `FunshiEngineGL` zurück: unter `%APPDATA%` unter Windows oder unter `$XDG_DATA_HOME` bzw. `~/.local/share` unter Linux; leer, wenn keine Benutzerumgebungsvariablen vorhanden sind. |
| `std::string funshiHomeResuelto()` | Löst das Stammverzeichnis `FUNSHI_HOME` auf: die Umgebungsvariable, falls definiert (in einen absoluten Pfad normalisiert), den Ordner `home` einer von Funshi Hub installierten Version, wenn sich die ausführbare Datei in `<version>/motor` neben `version.json` befindet, oder `FunshiEngine` unter `%LOCALAPPDATA%`/`%APPDATA%` unter Windows bzw. `$XDG_DATA_HOME`/`~/.local/share` unter Linux. |
| `bool modoPortableActivado()` | Gibt `true` zurück, wenn die Markierungsdatei `.funshi-portable` neben der ausführbaren Datei existiert. |
| `bool esEscribible(const std::string & dir)` | Prüft, ob in `dir` geschrieben werden kann: erstellt das Verzeichnis, falls es fehlt, erstellt und löscht eine Testdatei. Gibt `false` zurück, wenn einer der Schritte fehlschlägt. |
| `std::string baseOriginal()` | Gibt den Pfad `FunshiEngine-DATA` neben der ausführbaren Datei zurück oder relativ zum Arbeitsverzeichnis, wenn das Verzeichnis der ausführbaren Datei nicht bekannt ist. |
| `std::string normalizarRutaAbsoluta(const std::string & ruta)` | Wandelt den Pfad in einen absoluten, lexikalisch normalisierten Pfad um; ist er leer oder schlägt die Umwandlung fehl, wird er unverändert zurückgegeben. |
| `std::string baseResuelta()` | Ermittelt einmal pro Prozess das Stammverzeichnis `FunshiEngine-DATA` in dieser Reihenfolge: `FUNSHI_DATA_DIR` oder `FUNSHI_PROJECTS_DATA_DIR`, `FUNSHI_HOME/FunshiEngine-DATA`, falls die Variable definiert ist, der Ordner neben der ausführbaren Datei im portablen Modus, das Stammverzeichnis des Ökosystems, falls beschreibbar, und zuletzt der Ordner neben der ausführbaren Datei oder der benutzerspezifische Ordner, je nachdem, welcher beschreibbar ist. |
| `std::string & nombreJuegoGuardado()` | Gibt eine Referenz auf die statische Zeichenkette mit dem Namen des aktiven Spiels zurück, der für den Speicherordner verwendet wird. |
| `std::string sanitizarNombreGuardado(const std::string & texto)` | Bereinigt einen Namen zur Verwendung als Speicherordner: Behält Buchstaben, Ziffern, `-` und `_` bei, wandelt Leerzeichen und Punkte in `_` um und verwirft den Rest. Gibt `"Juego"` zurück, wenn das Ergebnis leer ist. |

## [`Configuracion/Proyecto/ArchivoProyecto.h`](../../FunshiEngineGL/src/Configuracion/Proyecto/ArchivoProyecto.h)

### `struct ArchivoProyecto::Datos`

Inhalt einer Projektdatei `.fnep`: Name des Projekts, Formatversion und Version der Engine, die sie geschrieben hat.

### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `std::string rutaDe(const std::string & nombreProyecto)` | Gibt den Pfad der `.fnep`-Datei des Projekts zurück: `<carpeta del proyecto>/<nombre>.fnep`. |
| `bool escribir(const std::string & ruta,const Datos & datos,std::string & error)` | Schreibt eine `.fnep` nach `ruta` mit `formato`, `version`, `nombre` und `motor` (der aktuellen Engine-Version, wenn `datos.motor` leer ist), über eine `.tmp`, die auf das Ziel umbenannt wird. Gibt `false` mit dem Grund in `error` zurück, wenn Schreiben oder Ersetzen fehlschlagen. |
| `std::optional<Datos> leer(const std::string & ruta,std::string & error)` | Liest und validiert eine `.fnep`: sie muss existieren, darf die maximale Größe nicht überschreiten und muss JSON mit `formato` gleich `"fnep"`, einer unterstützten Version und einem gültigen Projektnamen sein. Gibt die Daten zurück oder `std::nullopt` mit dem Grund in `error`. |
| `bool asegurar(const std::string & nombreProyecto,std::string & error)` | Erzeugt die `.fnep` des Projekts, falls sie noch nicht existiert. Gibt `true` zurück, wenn sie bereits existierte oder geschrieben wurde, und `false` mit dem Grund in `error`, wenn der Projektordner nicht existiert oder das Schreiben fehlschlägt. |
| `std::optional<std::string> resolverApertura(const std::string & rutaFnep,std::string & error)` | Validiert eine zu öffnende `.fnep`: Liest sie, prüft, ob ihr Ordner `Memory` und `src<nombre>` enthält und kein anderes Projekt mit demselben Namen in einem anderen existierenden Ordner registriert ist, und registriert den Speicherort in `proyectos.json`. Gibt den Projektnamen zurück oder `std::nullopt` mit dem Grund in `error`. |

## [`Configuracion/Proyecto/ArchivoProyecto.cpp`](../../FunshiEngineGL/src/Configuracion/Proyecto/ArchivoProyecto.cpp)

### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `bool mismaRuta(const fs::path & a,const fs::path & b)` | Gibt `true` zurück, wenn zwei Pfade auf denselben Ort zeigen, indem ihre kanonischen Formen (`weakly_canonical`) verglichen werden; lassen sie sich nicht kanonisieren, werden ihre lexikalisch normalisierten Formen verglichen. |

## [`Configuracion/Proyecto/ImportarProyecto.h`](../../FunshiEngineGL/src/Configuracion/Proyecto/ImportarProyecto.h)

### `enum ImportarProyecto::Problema`

Ergebnis der Analyse oder des Imports eines Projekts: `Ninguno`, `NoExiste` (der Pfad existiert nicht), `NoEsProyecto` (`Memory` und `src<Nombre>` fehlen), `YaEstaEnProyectos`, `NombreInvalido`, `NombreRepetido` oder `ErrorCopia` (Festplattenfehler beim Kopieren oder Umbenennen).

### `struct ImportarProyecto::Origen`

Zum Importieren oder Verknüpfen analysiertes Quellprojekt: erkanntes Problem, normalisierter Ordner, Name des Projekts (der seines Ordners `src<Nombre>`) und in seiner `.fnep` angegebene Engine-Version, falls vorhanden.

| Funktion | Beschreibung |
|---|---|
| `bool valido() const` | Gibt `true` zurück, wenn die Analyse kein Problem gefunden hat. |

### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `Origen analizar(const std::string & ruta,const std::string & raizProyectos)` | Analysiert einen Projektordner oder seine `.fnep`: prüft, ob er existiert, übernimmt den Namen des Ordners oder der `.fnep`, je nachdem, welcher `src<Nombre>` und `Memory` hat, und markiert `YaEstaEnProyectos`, wenn er sich innerhalb von `raizProyectos` befindet. Gibt den `Origen` mit dem gefundenen Problem zurück. |
| `Origen analizar(const std::string & ruta)` | Analysiert den angegebenen Ordner oder die angegebene `.fnep` und verwendet als Projektstammverzeichnis den Ordner `Proyects` des Datenstammverzeichnisses. |
| `Origen analizarParaRegistro(const std::string & ruta,const std::string & rutaRegistro=std::string ())` | Analysiert den Ordner, ohne das Projektstammverzeichnis zu prüfen, und markiert `YaEstaEnProyectos`, wenn dieser Ordner bereits im Register `rutaRegistro` eingetragen ist. |
| `Problema validarNombre(const std::string & nombre,const std::string & raizProyectos)` | Validiert den Zielnamen eines Imports: `NombreInvalido`, wenn er ungültig ist oder mit einem Punkt beginnt, `NombreRepetido`, wenn in `raizProyectos` bereits ein Eintrag mit diesem Namen existiert, und `Ninguno` in allen anderen Fällen. |
| `Problema importar(const Origen & origen,const std::string & nombreDestino,const std::string & raizProyectos)` | Importiert eine Kopie des Projekts in `raizProyectos`: kopiert den Ordner in einen versteckten temporären Ordner (Links werden als Links kopiert), benennt `src<Origen>` um, wenn sich der Name ändert, belässt eine einzige `.fnep` mit dem Zielnamen und benennt ihn erst zum Schluss in das Ziel um. Bei jedem Fehler wird der temporäre Ordner gelöscht und das Problem zurückgegeben. |
| `Problema importar(const Origen & origen,const std::string & nombreDestino)` | Importiert eine Kopie des Projekts mit dem angegebenen Namen in `Proyects` und registriert sie in `proyectos.json`; delegiert an `importarEn`. |
| `Problema importarEn(const Origen & origen,const std::string & nombreDestino,const std::string & ubicacionDestino,const std::string & rutaRegistro=std::string ())` | Importiert eine Kopie des Projekts in `ubicacionDestino` (oder in `Proyects`, wenn leer) und registriert sie im Register `rutaRegistro`. Gibt `NombreRepetido` zurück, wenn bereits ein Projekt mit diesem Namen in einem vorhandenen Ordner registriert ist, oder das Problem beim Kopieren oder Registrieren. |
| `Problema vincular(const Origen & origen,const std::string & nombreDestino,const std::string & rutaRegistro=std::string ())` | Registriert das Projekt an seinem aktuellen Speicherort, ohne es zu kopieren; weicht der Zielname ab, wird `src<Nombre>` an Ort und Stelle umbenannt und die `.fnep` ersetzt. Gibt `YaEstaEnProyectos` zurück, wenn der Ordner bereits registriert ist, `NombreRepetido`, wenn der Name belegt ist, oder `ErrorCopia`, wenn ein Festplattenvorgang fehlschlägt. |

## [`Configuracion/Proyecto/ImportarProyecto.cpp`](../../FunshiEngineGL/src/Configuracion/Proyecto/ImportarProyecto.cpp)

### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `bool esDirectorio(const fs::path & p)` | Gibt `true` zurück, wenn der Pfad ein existierendes Verzeichnis ist, ohne Ausnahmen auszulösen. |
| `bool tieneEstructura(const fs::path & carpeta,const std::string & nombre)` | Gibt `true` zurück, wenn der Name nicht leer ist und der Ordner die Unterordner `Memory` und `src<nombre>` enthält. |
| `fs::path normalizada(const fs::path & p)` | Gibt den kanonischen Pfad (`weakly_canonical`) zurück oder, wenn dies fehlschlägt, den lexikalisch normalisierten absoluten Pfad. |
| `bool estaDentroDe(const fs::path & p,const fs::path & raiz)` | Gibt `true` zurück, wenn der normalisierte Pfad `p` innerhalb von `raiz` liegt oder mit ihm übereinstimmt, wobei komponentenweise verglichen wird. |
| `bool leerFnep(const fs::path & carpeta,ArchivoProyecto::Datos & datos)` | Sucht im Ordner eine lesbare `.fnep`, zuerst `<nombre de carpeta>.fnep` und dann jede andere mit dieser Erweiterung, und legt ihren Inhalt in `datos` ab. Gibt `false` zurück, wenn keine gültige gefunden wird. |
| `void borrarSinError(const fs::path & p)` | Löscht den Pfad rekursiv und ignoriert dabei jeden Fehler. |

## [`Configuracion/Proyecto/RegistroProyectos.h`](../../FunshiEngineGL/src/Configuracion/Proyecto/RegistroProyectos.h)

### `struct RegistroProyectos::Entrada`

Eintrag des Projektregisters: Name, normalisierter Pfad seines Ordners und Zeitstempel in Millisekunden des letzten Öffnens oder Erstellens (0, falls es nie im Editor geöffnet wurde).

### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `std::string rutaPorDefecto()` | Gibt den Standardpfad der Registry zurück, `Proyects/proyectos.json`. |
| `std::string normalizarRuta(const std::string & ruta)` | Normalisiert einen Pfad zum Vergleichen und Speichern: kanonische Form oder, wenn dies fehlschlägt, lexikalisch normalisierter absoluter Pfad ohne abschließendes Trennzeichen. Gibt eine leere Zeichenkette zurück, wenn die Eingabe leer ist. |
| `bool mismosNombres(const std::string & a,const std::string & b)` | Vergleicht zwei Projektnamen: unter Windows ohne Berücksichtigung der Groß-/Kleinschreibung und auf den übrigen Systemen exakt. |
| `bool mismasRutas(const std::string & a,const std::string & b)` | Gibt `true` zurück, wenn zwei normalisierte Pfade übereinstimmen (unter Windows ohne Berücksichtigung der Groß-/Kleinschreibung); gibt `false` zurück, wenn einer leer ist. |
| `std::vector<Entrada> leer(const std::string & rutaArchivo=std::string ())` | Gibt die Einträge des Projektregisters zurück und verwendet dabei den Cache, wenn sich die Datei nicht geändert hat. |
| `bool guardar(const std::vector<Entrada> & entradas,std::string & error,const std::string & rutaArchivo=std::string ())` | Schreibt das Register atomar (temporäre Datei und Umbenennung), verwirft ungültige Einträge, normalisiert Pfade, entfernt Duplikate nach Namen, sortiert nach Namen und aktualisiert den Cache unter dem mutex. Gibt `false` mit dem Grund in `error` zurück, wenn der Ordner nicht erstellt oder die Datei nicht geschrieben oder ersetzt werden kann. |
| `std::optional<std::string> buscarRuta(const std::string & nombre,const std::string & rutaArchivo=std::string ())` | Gibt den registrierten Pfad des Projekts mit diesem Namen zurück oder `std::nullopt`, wenn der Name leer ist oder nicht registriert ist. |
| `std::optional<Entrada> buscarPorRuta(const std::string & rutaCarpeta,const std::string & rutaArchivo=std::string ())` | Gibt den Eintrag zurück, dessen Verzeichnis mit `rutaCarpeta` übereinstimmt, oder `std::nullopt`, wenn keiner vorhanden ist. |
| `bool registrar(const std::string & nombre,const std::string & rutaCarpeta,std::string & error,const std::string & rutaArchivo=std::string ())` | Fügt den Projekteintrag mit dem normalisierten Pfad hinzu oder aktualisiert ihn und speichert die Registry; war er bereits identisch und existiert die Datei, wird nichts geschrieben. Gibt `false` mit dem Grund in `error` zurück, wenn Name oder Pfad ungültig sind oder das Schreiben fehlschlägt. |
| `bool eliminar(const std::string & nombre,std::string & error,const std::string & rutaArchivo=std::string ())` | Entfernt den Eintrag mit diesem Namen aus der Registry und speichert sie. Gibt `true` zurück, ohne zu schreiben, wenn der Name leer ist oder nicht registriert war. |
| `bool renombrar(const std::string & viejo,const std::string & nuevo,const std::string & rutaNueva,std::string & error,const std::string & rutaArchivo=std::string ())` | Ändert Name und Pfad des Eintrags `viejo` in `nuevo` und `rutaNueva` (oder fügt den Eintrag hinzu, falls er nicht existierte) und speichert die Registry. Gibt `false` zurück, wenn die Parameter ungültig sind oder das Schreiben fehlschlägt. |
| `bool sincronizarConCarpeta(const std::string & raizProyects,std::string & error,const std::string & rutaArchivo=std::string ())` | Fügt der Registry die Unterordner von `raizProyects` mit gültigem Namen hinzu, die noch nicht registriert sind, und speichert sie, wenn es Änderungen gab oder die Datei nicht existierte. Gibt `false` mit dem Grund in `error` zurück, wenn das Schreiben fehlschlägt. |
| `bool marcarAcceso(const std::string & nombre,std::string & error,const std::string & rutaArchivo=std::string ())` | Markiert das Projekt als jetzt geöffnet mit einem Zeitstempel, der strikt größer ist als jeder andere im Register; ist es nicht registriert und wird das Standardregister verwendet, wird es hinzugefügt, sofern sein Ordner existiert. Gibt `false` zurück, wenn der Name ungültig ist, das Projekt nicht gefunden wird oder das Schreiben fehlschlägt. |
| `std::vector<std::string> recientes(std::size_t limite=4,const std::string & priorizado=std::string (),const std::string & rutaArchivo=std::string ())` | Gibt bis zu `limite` Namen jemals geöffneter Projekte zurück, sortiert vom jüngsten bis zum ältesten Zugriff; ist `priorizado` registriert, erscheint es zuerst. |
| `void invalidarCache()` | Leert den Cache des Registers unter dem mutex, um ein erneutes Lesen der Datei zu erzwingen. |

## [`Configuracion/Proyecto/RegistroProyectos.cpp`](../../FunshiEngineGL/src/Configuracion/Proyecto/RegistroProyectos.cpp)

### `struct RegistroProyectos::(anonym)::CacheArchivo`

Speicher-Cache des Projektregisters: Dateipfad, ob sie existierte, Änderungsdatum, Größe, gelesene Einträge und Gültigkeit.

### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `std::mutex & mutexCache()` | Gibt den statischen mutex zurück, der den Cache des Projektregisters schützt. |
| `CacheArchivo & cache()` | Gibt die einzige statische Instanz des Caches des Projektregisters zurück. |
| `std::string resolverRutaArchivo(const std::string & rutaArchivo)` | Gibt `rutaArchivo` zurück oder den Standardpfad von `proyectos.json`, wenn er leer ist. |
| `std::string quitarBarraFinal(std::string s)` | Entfernt abschließende Trennzeichen `/` und `\` eines Pfads, wobei die Wurzel (`/` oder unter Windows `C:\`) erhalten bleibt. |
| `std::vector<Entrada> parsearDesdeDisco(const std::string & ruta)` | Liest `proyectos.json` ohne Cache: validiert Format und Version und gibt die Einträge mit gültigem Namen und normalisiertem Pfad zurück, wobei Duplikate nach Namen zusammengeführt werden (der letzte Pfad und das größte `ultimoAcceso` bleiben erhalten), sortiert nach Namen. Gibt eine leere Liste zurück, wenn die Datei fehlt oder ungültig ist. |
| `std::vector<Entrada> leerConCache(const std::string & rutaArchivo)` | Gibt die Einträge des Registers zurück und verwendet den Cache, wenn sich Pfad, Existenz, Änderungsdatum und Größe der Datei nicht geändert haben; andernfalls wird sie erneut gelesen. Sperrt den mutex des Caches. |

## [`Configuracion/ProyectoInicial.h`](../../FunshiEngineGL/src/Configuracion/ProyectoInicial.h)

### `struct ProyectoInicial::Resolucion`

Ergebnis der Entscheidung über das Anfangsprojekt beim Start des Editors: Name des zu öffnenden Projekts (leer, wenn das Menü zur Auswahl oder Erstellung eines Projekts angezeigt werden soll) und ob es der erste Start ist (die allgemeine Konfiguration existiert nicht).

### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `inline Resolucion resolver(const std::string & nombrePersistido,const std::string & proyectoCLI,bool hayConfigGeneral)` | Bestimmt das Startprojekt: Wurde ein Projekt über die Kommandozeile übergeben, wird es verwendet und der Erststart verworfen; andernfalls bleibt der Name leer, damit das Menü angezeigt wird, ohne `nombrePersistido` zu verwenden. Markiert einen Erststart, wenn keine allgemeine Konfiguration vorhanden ist. |

## [`Configuracion/RutasLog.h`](../../FunshiEngineGL/src/Configuracion/RutasLog.h)

### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `inline std::vector<std::string> candidatas(const std::string & raizDatos,const std::string & dirEjecutable,const std::string & dirTemp)` | Gibt in Reihenfolge und ohne Duplikate die Kandidatenordner `logs` zum Schreiben von Protokollen zurück: unter dem Datenstammverzeichnis, unter dem Verzeichnis der ausführbaren Datei und unter `<dirTemp>/FunshiEngineGL`, wobei leere Basen ausgelassen werden. |

## [`Configuracion/TemasGuardados.h`](../../FunshiEngineGL/src/Configuracion/TemasGuardados.h)

### `struct TemasGuardados::Tema`

Vom Benutzer gespeichertes Erscheinungsbild-Theme: sichtbarer Name und zugehöriges `Apariencia`-Profil.

### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `std::string carpetaPorDefecto()` | Gibt den Standardordner für gespeicherte Themes zurück, `Configuraciones/Temas`. |
| `std::string nombreArchivo(const std::string & nombre)` | Wandelt den Namen eines Themes in den Dateinamen `<nombre>.json` um, wobei Steuerzeichen und in Pfaden ungültige Zeichen entfernt sowie Leerzeichen und Punkte an den Enden abgeschnitten werden. Gibt eine leere Zeichenkette zurück, wenn nichts übrig bleibt. |
| `nlohmann::json aJson(const std::string & nombre,const Apariencia & ap)` | Serialisiert ein Theme als JSON mit `version`, `nombre` und `apariencia` (im selben Format wie die allgemeine Konfiguration, ohne `radioDifuminado`). |
| `bool desdeJson(const nlohmann::json & j,const Apariencia & base,Tema & out,std::string & error)` | Erstellt ein Theme aus JSON: verlangt eine ganzzahlige Version nicht größer als die unterstützte und ein Objekt `apariencia`. Fehlende Felder übernehmen den Wert aus `base`, benutzerdefinierte Farben werden vollständig ersetzt und `radioDifuminado` wird aus `base` beibehalten. Gibt `false` mit dem Grund in `error` zurück, wenn das JSON ungültig ist. |
| `std::vector<Tema> listar(const std::string & carpeta,const Apariencia & base)` | Gibt die lesbaren `.json`-Themes des Ordners nach Namen sortiert zurück; solche ohne Namen erhalten den Dateinamen, ungültige werden ausgelassen. |
| `bool guardar(const std::string & carpeta,const std::string & nombre,const Apariencia & ap,std::string & error)` | Speichert das Erscheinungsbild als Theme in `<carpeta>/<nombre>.json`. Gibt `false` mit dem Grund in `error` zurück, wenn der Name leer bleibt oder das Schreiben fehlschlägt. |
| `bool eliminar(const std::string & carpeta,const std::string & nombre)` | Löscht die Theme-Datei mit diesem Namen im Ordner. Gibt nur dann `true` zurück, wenn die Datei existierte und entfernt wurde. |
| `bool exportar(const std::string & ruta,const std::string & nombre,const Apariencia & ap,std::string & error)` | Schreibt das Erscheinungsbild als Theme in den angegebenen Pfad, um es zu teilen. Gibt `false` mit dem Grund in `error` zurück, wenn das Schreiben fehlschlägt. |
| `bool importar(const std::string & ruta,const Apariencia & base,Tema & out,std::string & error)` | Liest ein Theme aus dem angegebenen Pfad und ergänzt fehlende Felder mit `base`. Gibt `false` mit dem Grund in `error` zurück, wenn es nicht gelesen werden kann oder kein gültiges Theme ist. |

## [`Configuracion/TemasGuardados.cpp`](../../FunshiEngineGL/src/Configuracion/TemasGuardados.cpp)

### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `bool escribir(const std::string & ruta,const nlohmann::json & j,std::string & error)` | Schreibt das JSON mit 2 Leerzeichen Einrückung nach `ruta` und erstellt die Elternverzeichnisse. Gibt `false` mit dem Grund in `error` zurück, wenn die Datei nicht geöffnet oder geschrieben werden kann. |
| `bool leer(const std::string & ruta,nlohmann::json & j,std::string & error)` | Liest und parst das JSON aus `ruta` in `j`. Gibt `false` mit dem Grund in `error` zurück, wenn die Datei nicht geöffnet werden kann oder der Inhalt kein gültiges JSON ist. |

## [`Configuracion/UbicacionMotor.h`](../../FunshiEngineGL/src/Configuracion/UbicacionMotor.h)

### `struct UbicacionMotor::Datos`

Für andere Werkzeuge veröffentlichter Standort des Editors: Stammverzeichnis `FunshiEngine-DATA` und Pfad der ausführbaren Datei.

### `struct UbicacionMotor::RegistroHerramienta`

In `registry/<tool>.json` gespeicherter Eintrag eines Werkzeugs des FunshiEngine-Ökosystems: Kennung (`engine`, `cli`, `assets`, `ai` oder `mcp`), Version, ausführbare Datei, Datenstammverzeichnis, Startbefehl mit seinen Argumenten und Transport (zum Beispiel `stdio`).

### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `std::string archivoPorDefecto()` | Gibt den Pfad von `ubicacion-motor.json` im benutzerspezifischen Datenordner zurück oder eine leere Zeichenkette, wenn kein Benutzerordner vorhanden ist. |
| `std::string directorioRegistro()` | Gibt den Ordner `registry` innerhalb von `FUNSHI_HOME` zurück oder eine leere Zeichenkette, wenn er nicht aufgelöst werden kann. |
| `std::string archivoRegistroHerramienta(const std::string & tool)` | Gibt den Pfad `registry/<tool>.json` des Eintrags eines Werkzeugs zurück oder eine leere Zeichenkette, wenn der Name leer ist oder kein Registerordner vorhanden ist. |
| `bool anotar(const std::string & archivo,const Datos & datos,std::string & error)` | Schreibt die Version, das normalisierte Datenstammverzeichnis und die ausführbare Datei atomar in `archivo`. Gibt `false` mit dem Grund in `error` zurück, wenn die Datei oder das Stammverzeichnis fehlt oder das Schreiben fehlschlägt. |
| `bool leer(const std::string & archivo,Datos & datos)` | Liest den Speicherort des Editors und akzeptiert dabei die Schlüssel `dataDir` oder `raizDatos` und `executable` oder `ejecutable`. Gibt `false` zurück, wenn die Datei nicht existiert, kein JSON-Objekt ist, keine Wurzel hat oder die Wurzel kein vorhandenes Verzeichnis ist; in diesem Fall wird `datos` nicht verändert. |
| `bool anotarHerramienta(const std::string & archivo,const RegistroHerramienta & reg,std::string & error)` | Schreibt den Eintrag des Werkzeugs atomar mit `schemaVersion`, `tool` und den nicht leeren optionalen Feldern (`version`, `executable`, `dataDir`, `command`, `args`, `transport`). Gibt `false` mit dem Grund in `error` zurück, wenn die Datei oder das Werkzeug fehlt oder das Schreiben fehlschlägt. |
| `bool leerHerramienta(const std::string & archivo,RegistroHerramienta & reg)` | Liest einen Werkzeugeintrag; erfordert den Schlüssel `tool` und übernimmt die übrigen Felder, wenn sie den erwarteten Typ haben. Gibt `false` zurück, ohne `reg` zu verändern, wenn die Datei nicht existiert oder ungültig ist. |
| `bool anotarEsteProceso(std::string & error)` | Veröffentlicht den Standort des aktuellen Prozesses: schreibt `registry/engine.json` mit Version, ausführbarer Datei und Datenstammverzeichnis sowie `ubicacion-motor.json` in den benutzerspezifischen Ordner. Gibt `true` zurück, wenn mindestens ein Schreibvorgang erfolgreich war; andernfalls hinterlegt sie den Fehler in `error`. |

## [`Configuracion/UbicacionMotor.cpp`](../../FunshiEngineGL/src/Configuracion/UbicacionMotor.cpp)

### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `bool escribirJsonAtomico(const std::string & archivo,const nlohmann::json & j,std::string & error)` | Schreibt das JSON atomar in `archivo`: erstellt die Elternverzeichnisse, schreibt in eine `.tmp` und benennt sie um; schlägt das Umbenennen fehl, wird das Ziel gelöscht und es erneut versucht. Gibt bei einem Fehlschlag `false` mit dem Grund in `error` zurück. |
