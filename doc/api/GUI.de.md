# API-Referenz — GUI

[Español](GUI.md) · [English](GUI.en.md) · [Português](GUI.pt.md) · [Русский](GUI.ru.md) · **Deutsch** · [日本語](GUI.ja.md)

Basis der ImGui-Fenster des Editors und zentrale Registry ihrer Namen. `GeneralUserInterface` definiert den Zyklus Öffnen, Inhalt zeichnen und Schließen, den die Panels implementieren, und `WindowNames` stellt die internen Kennungen und die übersetzten Titel bereit, die Dock und Panels gemeinsam nutzen.

Jede Datei von `FunshiEngineGL/src/` wird mit ihren Klassen, Structs, Unions und Enums aufgeführt; unter jedem Typ listet eine Tabelle alle seine Memberfunktionen. Funktionen, die zu keinem Typ gehören (frei, auf Namespace-Ebene oder dateiintern), stehen am Ende jeder Datei.

## Dateien im Stammverzeichnis von `GUI/`

### [`GUI/GeneralUserInterface.h`](../../FunshiEngineGL/src/GUI/GeneralUserInterface.h)

#### `class GeneralUserInterface`

Abstrakte Basisklasse der ImGui-Fenster des Editors. Speichert den internen Namen, den Sichtbarkeitszustand und die Flags des Fensters; `initGUI()` und `endGUI()` öffnen und schließen das Fenster, und jedes abgeleitete Panel implementiert `contentGUI()` und `printGUI()`.

| Funktion | Beschreibung |
|---|---|
| `GeneralUserInterface(string nameGUI,bool stateGUI,ImGuiWindowFlags flagGUI)` | Konstruiert das Fenster mit seinem internen Namen, seinem anfänglichen Sichtbarkeitszustand und seinen ImGui-Flags. |
| `virtual ~GeneralUserInterface() = default` | Virtueller Standarddestruktor. |
| `void setNameGui(string nameGUI)` | Ersetzt den internen Namen des Fensters. |
| `void setStateGui(bool stateGUI)` | Ändert den Sichtbarkeitszustand (geöffnet oder geschlossen) des Fensters. |
| `const string & getNameGui() const` | Gibt eine konstante Referenz auf den internen Fensternamen zurück. |
| `bool getStateGui() const` | Gibt den Sichtbarkeitszustand des Fensters zurück. |
| `ImGuiWindowFlags getFlagGui() const` | Gibt die ImGui-Flags des Fensters zurück. |
| `virtual void initGUI()` | Öffnet das Fenster mit `ImGui::Begin` unter Verwendung des übersetzten Titels aus `WindowNames::titulo`, des Sichtbarkeitszustands (den ImGui beim Schließen auf `false` setzen kann) und der Flags. |
| `virtual void contentGUI() = 0` | Rein virtuelle Methode: zeichnet den Inhalt des Panels im geöffneten Fenster. |
| `virtual void printGUI() = 0` | Rein virtuelle Methode: zeichnet das vollständige Fenster des Panels im aktuellen Frame. |
| `virtual void endGUI()` | Schließt das Fenster mit `ImGui::End`. |

### [`GUI/RutasAbiertas.h`](../../FunshiEngineGL/src/GUI/RutasAbiertas.h)

#### `class RutasAbiertas::FormaCacheada`

Kanonische Form des in einem Arbeitsbereich geöffneten Pfads: Sie wird einmal berechnet und wiederverwendet, solange der Pfad gleich bleibt.

| Funktion | Beschreibung |
|---|---|
| `const std::filesystem::path & de(const std::string & ruta)` | Gibt die kanonische Form von `ruta` zurück; sie wird nur beim ersten Mal oder wenn sich `ruta` vom vorherigen unterscheidet berechnet. |

#### `class RutasAbiertas::Consulta`

Vergleicht einen Pfad mit einem oder mehreren geöffneten Pfaden nach derselben Regel wie `coinciden`: Die kanonische Form des abgefragten Pfads wird höchstens einmal berechnet, die jedes geöffneten Pfads stammt aus seiner `FormaCacheada`.

| Funktion | Beschreibung |
|---|---|
| `explicit Consulta(const std::string & ruta)` | Bereitet die Abfrage für `ruta` vor, das gültig bleiben muss, solange die Abfrage verwendet wird. |
| `bool coincide(const std::string & abierta,FormaCacheada & formaAbierta)` | Gibt `true` zurück, wenn der abgefragte Pfad und `abierta` dieselbe Datei bezeichnen (als Text gleich oder mit derselben kanonischen Form); `false`, wenn `abierta` leer ist. |

#### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `std::filesystem::path formaCanonica(const std::string & ruta)` | Gibt die kanonische Form von `ruta` mit `weakly_canonical` zurück (löst `.`, `..` und die symbolischen Links des existierenden Teils auf) oder einen leeren Pfad, wenn es fehlschlägt. |
| `bool coinciden(const std::string & ruta,const std::string & abierta)` | Gibt `true` zurück, wenn `ruta` und `abierta` dieselbe Datei bezeichnen: Sie sind als Text gleich oder haben dieselbe kanonische Form, auch über symbolische Links. Ein leerer geöffneter Pfad passt zu nichts. |
| `bool coinciden(const std::string & ruta,const std::filesystem::path & formaRuta,const std::string & abierta,FormaCacheada & formaAbierta)` | Wie die vorige, wobei die kanonische Form von `ruta` bereits in `formaRuta` berechnet ist und die von `abierta` aus `formaAbierta` stammt. |
| `void calcularFormas(const std::vector<std::string> & rutas,std::vector<std::filesystem::path> & formas)` | Ersetzt den Inhalt von `formas` durch die kanonische Form jedes Pfads aus `rutas`, in derselben Reihenfolge. |
| `std::size_t formasCalculadas() noexcept` | Gibt zurück, wie viele kanonische Formen seit dem Start des Prozesses berechnet wurden. |

### [`GUI/WindowNames.h`](../../FunshiEngineGL/src/GUI/WindowNames.h)

#### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `std::string titulo(const std::string & nombre)` | Gibt den Titel für `ImGui::Begin` im Format `<nombre traducido>###<nombre>` zurück, sodass die ImGui-ID nur vom internen Namen abhängt; hat das Fenster keinen übersetzbaren Titel, wird der Name unverändert zurückgegeben. |
| `const char * nombreVisible(const std::string & nombre)` | Gibt den sichtbaren Namen des Fensters in der aktuellen Sprache zurück oder `nullptr`, wenn es keinen übersetzbaren Titel hat. |
| `std::string idImGui(const std::string & nombre)` | Gibt den Namen zurück, unter dem ImGui das Fenster sucht oder andockt: `###<nombre>`, wenn es einen übersetzbaren Titel hat, sonst den Namen unverändert. |
| `std::string parteId(const char * nombreImGui)` | Gibt den ID-Teil eines ImGui-Fensternamens zurück: das, was auf `###` folgt, oder den gesamten Namen, wenn er diese Sequenz nicht enthält. |

### [`GUI/WindowNames.cpp`](../../FunshiEngineGL/src/GUI/WindowNames.cpp)

#### `struct WindowNames::(anonym)::TituloVentana`

Paar der internen Titeltabelle: interner Name eines Editorfensters und der Schlüssel `Localizacion::Texto` seines übersetzbaren Titels.

#### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `const TituloVentana * buscar(const std::string & nombre)` | Sucht den Namen linear in der Tabelle der übersetzbaren Titel und gibt seinen Eintrag zurück oder `nullptr`, wenn das Fenster keinen übersetzbaren Titel hat. |

## GUI/DockSpaceGUI

Wurzel-Andockfenster (DockSpace) des Editors auf Basis von ImGui. Erstellt das anfängliche Panel-Layout, hält die angedockten Fenster innerhalb des Bereichs und speichert und stellt beim Wechsel des Arbeitsbereichs die aktiven Registerkarten und den Fokus wieder her.

### [`GUI/DockSpaceGUI/DockSpaceInterface.h`](../../FunshiEngineGL/src/GUI/DockSpaceGUI/DockSpaceInterface.h)

#### `class DockSpaceInterface`

ImGui-Oberfläche, die den DockSpace erzeugt, der den Haupt-Viewport abdeckt, und darin die Panels des Editors anordnet (Objektbaum, Szenen, Dateien, Einstellungen, Szenenansicht, Ordner, Terminal und Kameraliste). Merkt sich den letzten gültigen Knoten jedes Fensters, um schwebende Fenster wieder anzudocken, und speichert die ausgewählten Tabs pro Knoten, um sie wiederherzustellen.

| Funktion | Beschreibung |
|---|---|
| `DockSpaceInterface(bool stateGUI)` | Konstruiert die Oberfläche mit dem Namen `WindowNames::EditorDockSpace`, dem Sichtbarkeitszustand `stateGUI` und dem Flag `ImGuiWindowFlags_NoDocking`. |
| `void initGUI() override` | Ermittelt die ID des DockSpace und erstellt, falls der Knoten noch nicht existiert, das anfängliche Layout: teilt den Bereich in eine linke Spalte (zweigeteilt), eine rechte Spalte, einen unteren Streifen und einen zentralen Knoten, dockt jedes Panel in seinem Knoten an und registriert diese Knoten als letztes gültiges Ziel jedes Fensters. |
| `void contentGUI() override` | Zeichnet den DockSpace über dem Haupt-Viewport mit transparentem Zentralknoten (`PassthruCentralNode`) und den Knotenflags von `Widgets`, wobei um den Aufruf herum der Tab-Stil des Editors angewendet wird. |
| `void endGUI() override` | Leere Implementierung: der DockSpace erfordert kein explizites Schließen. |
| `void printGUI() override` | Führt der Reihe nach `initGUI`, `contentGUI` und `endGUI` aus. |
| `void repararVentanasFlotantes()` | Durchläuft die bekannten Panels und die Vorschaufenster; diejenigen, die weiterhin an einem Blatt des DockSpace angedockt sind, aktualisieren ihren letzten gültigen Knoten, und die frei schwebend gebliebenen werden an diesem letzten Knoten oder, falls er nicht mehr existiert, am zentralen Knoten oder am ersten Blatt wieder angedockt. Verschiebt keine Fenster, während sie mit der linken Maustaste gezogen werden. |
| `void capturarEstadoTabs()` | Speichert den ausgewählten Tab jedes Blatts, das zum DockSpace gehört, und die ID des Fensters mit Navigationsfokus, sofern es kein Popup oder Modal ist. |
| `void solicitarRestaurarEstadoTabs()` | Plant die Wiederherstellung der Registerkarten während der zwei folgenden Frames, falls Registerkarten oder ein Fokus gespeichert sind. |
| `void cancelarRestauracionTabs()` | Hebt die geplante Wiederherstellung der Tabs auf. |
| `bool restauracionTabsPendiente() const` | Gibt an, ob noch Frames für die Wiederherstellung von Registerkarten ausstehen. |
| `void aplicarRestauracionTabsSiPendiente()` | Ist eine Wiederherstellung geplant und kein Modal sichtbar, wählt sie in jedem Knoten erneut den gespeicherten Tab aus, der noch vorhanden ist, gibt dem gespeicherten Fenster den Fokus zurück, falls es aktiv war, und zieht einen Wiederherstellungsframe ab. |

## GUI/EditorTexto

In den Editor der Engine integrierter Text- und Code-Editor. `DocumentoTexto` liest und speichert Dateien atomar und erkennt Änderungen auf der Festplatte, und `EditorTextoInterface` bietet ein Fenster mit Registerkarten, sprachabhängiger Syntaxhervorhebung, Suche und Bestätigung beim Schließen von Dokumenten mit ungespeicherten Änderungen.

### [`GUI/EditorTexto/DocumentoTexto.h`](../../FunshiEngineGL/src/GUI/EditorTexto/DocumentoTexto.h)

#### `class DocumentoTexto`

Im Editor der Engine geöffnetes Textdokument: speichert den Pfad, den zuletzt gelesenen oder gespeicherten Inhalt und das Änderungsdatum der Datei. Entscheidet, welche Dateiendungen in der Engine bearbeitet werden und welcher Sprache sie entsprechen, und speichert atomar; jeder Tab von `EditorTextoInterface` enthält eines.

| Funktion | Beschreibung |
|---|---|
| `static bool esEditable(const std::string & ruta)` | Gibt `true` zurück, wenn die Dateierweiterung in der Liste der Formate steht, die im Editor der Engine geöffnet werden (unter anderem Text, C/C++-Code, Java, Rust, Kotlin, Web, GLSL, Lua, JSON, YAML, INI, `.fnep`, `.log`). |
| `static Lenguaje lenguajeDe(const std::string & ruta)` | Gibt die der Dateierweiterung entsprechende `Lenguaje` zurück; nicht erkannte Erweiterungen ergeben `Texto`. |
| `bool abrir(const std::string & ruta,std::string & error)` | Liest die gesamte Datei binär und speichert sie als gespeicherten Inhalt zusammen mit dem Pfad und ihrem Änderungsdatum. Gibt `false` zurück und hinterlegt den Pfad in `error`, wenn sie nicht geöffnet werden kann. |
| `bool guardar(const std::string & texto,std::string & error)` | Schreibt `texto` in eine `.tmp`-Datei und benennt sie über die Datei um; bei Erfolg werden der gespeicherte Inhalt und das Datum aktualisiert. Gibt `false` zurück und hinterlegt den Pfad in `error`, wenn das Schreiben oder Umbenennen fehlschlägt. |
| `bool estaSucio(const std::string & textoActual) const` | Gibt `true` zurück, wenn `textoActual` vom zuletzt gespeicherten Inhalt abweicht. |
| `bool cambioEnDisco() const` | Gibt `true` zurück, wenn das Änderungsdatum der Datei auf der Festplatte von dem beim Öffnen oder Speichern registrierten abweicht. |
| `const std::string & ruta() const` | Gibt den Pfad des Dokuments zurück. |
| `const std::string & textoGuardado() const` | Gibt den zuletzt gelesenen oder gespeicherten Inhalt zurück. |
| `std::string nombre() const` | Gibt den Dateinamen des Dokuments ohne den Ordner zurück. |
| `static std::string extension(const std::string & ruta)` | Gibt die Dateierweiterung in Kleinbuchstaben mit dem Punkt zurück. |
| `void recordarFecha()` | Registriert das aktuelle Änderungsdatum der Datei auf der Festplatte. |

#### `enum DocumentoTexto::Lenguaje`

Einem Dokument anhand seiner Dateiendung zugeordnete Sprache: `Texto`, `Cpp` (auch Java, JavaScript, Rust und Kotlin), `C`, `Glsl` oder `Lua`.

### [`GUI/EditorTexto/EditorTextoInterface.h`](../../FunshiEngineGL/src/GUI/EditorTexto/EditorTextoInterface.h)

#### `class EditorTextoInterface`

Fenster des Texteditors der Engine, abgeleitet von `GeneralUserInterface`. Verwaltet mehrere Dokument-Tabs mit Syntaxhervorhebung über `TextEditor`, Speichern mit Strg+S, Suchen mit Strg+F, Erkennung externer Änderungen auf der Festplatte und Bestätigung beim Schließen von Dokumenten mit ungespeicherten Änderungen.

| Funktion | Beschreibung |
|---|---|
| `EditorTextoInterface()` | Konstruktor: registriert das Fenster unter dem Namen `WindowNames::EditorTexto`, anfänglich geschlossen und ohne beim Erscheinen den Fokus zu übernehmen. |
| `void abrir(const std::string & ruta)` | Öffnet die Datei in einem neuen Tab oder fokussiert den vorhandenen, falls sie bereits geöffnet war, und bringt das Fenster in den Vordergrund. Konfiguriert die Hervorhebung gemäß der Dateiendung, eine Tabulatorbreite von 4 und den gelesenen Inhalt; kann sie nicht geöffnet werden, zeigt sie eine Fehlermeldung an. |
| `void cerrarTodas()` | Schließt alle Tabs ohne zu speichern und setzt den internen Zustand von Fokus, Meldungen und Suche zurück. |
| `void solicitarFoco()` | Fordert an, dass das Fenster im nächsten Frame in den Vordergrund kommt. |
| `bool focoSolicitado() const` | Gibt `true` zurück, wenn angefordert wurde, das Fenster in den Vordergrund zu holen. |
| `std::size_t cantidadAbiertos() const` | Gibt die Anzahl der geöffneten Tabs zurück. |
| `bool estaAbierto(const std::string & ruta) const` | Gibt `true` zurück, wenn das Fenster sichtbar und die Datei in einem Tab geöffnet ist, wobei normalisierte Pfade verglichen werden. |
| `bool esArchivoActivo(const std::string & ruta) const` | Gibt `true` zurück, wenn das Fenster sichtbar ist und die Datei die des aktiven Tabs ist. |
| `std::string rutaActiva() const` | Gibt den Pfad des Dokuments der aktiven Registerkarte zurück oder eine leere Zeichenkette, wenn das Fenster ausgeblendet ist oder keine aktive Registerkarte vorhanden ist. |
| `void contentGUI() override` | Zeichnet den Fensterinhalt: prüft Änderungen auf der Festplatte, Werkzeugleiste, umsortierbare Tabs mit Markierung ungespeicherter Änderungen, Hinweis auf externe Änderung mit Optionen zum Neuladen oder Ignorieren, Codebereich mit Monospace-Schrift und Kontextmenü zum Kopieren, Ausschneiden, Einfügen und Auswählen des gesamten Texts, Statusleiste und Schließ-Modal. Verarbeitet Strg+S und Strg+F, wenn das Fenster den Fokus hat. |
| `void printGUI() override` | Zeichnet das Fenster mit einer Anfangsgröße von 760 × 520 skalierten Pixeln, holt es auf Anforderung in den Vordergrund und ruft `contentGUI` auf, wenn es sichtbar ist. |
| `void guardar(Pestana & pestana)` | Speichert den Text des Tabs auf der Festplatte; bei Erfolg werden die Markierungen für Änderungen und externe Änderungen gelöscht und ein Speicherhinweis angezeigt, bei einem Fehlschlag wird eine Fehlermeldung angezeigt. |
| `void recargar(Pestana & pestana)` | Liest die Datei des Tabs erneut und ersetzt den Text des Editors, wobei ungespeicherte Änderungen verworfen werden; löscht immer die Markierung für externe Änderungen. |
| `void cerrar(std::size_t indice)` | Schließt den Tab mit dem angegebenen Index und passt den aktiven Index an, wenn dieser außerhalb des Bereichs liegt. |
| `void revisarDisco()` | Prüft höchstens einmal pro Sekunde, ob sich die geöffneten Dateien auf der Festplatte geändert haben: Lädt diejenigen ohne ungespeicherte Änderungen neu und markiert die übrigen mit einem Hinweis. |
| `void aplicarPaletaTema(TextEditor & editor) const` | Wendet auf den Editor die dunkle oder helle Palette gemäß der Helligkeit der Textfarbe des aktuellen ImGui-Stils an. |
| `void dibujarBarraHerramientas()` | Zeichnet die Werkzeugleiste mit den Schaltflächen Guardar (hervorgehoben bei Änderungen), Recargar, Deshacer, Rehacer und Buscar und rechts einen Indikator für ungespeicherte Änderungen oder die letzte Meldung. |
| `void dibujarBarraBusqueda(Pestana & pestana)` | Zeichnet die Suchleiste, wenn sie aktiv ist: Textfeld (Enter sucht, Shift+Enter rückwärts), Schaltflächen Anterior und Siguiente, Anzahl der Treffer und eine Schaltfläche oder Escape zum Schließen. |
| `void dibujarBarraEstado(const Pestana & pestana)` | Zeichnet die untere Statusleiste mit dem kurzen Pfad (Kontextmenü zum Kopieren des vollständigen Pfads) und rechts Zeile und Spalte des Cursors, Zeilenanzahl, Kodierung und Sprache. |
| `void dibujarEstadoVacio()` | Zeichnet eine zentrierte Karte mit dem Titel des Editors und dem Hinweis, dass keine Dateien geöffnet sind. |
| `void dibujarModalCerrar()` | Fordert ein Tab mit Änderungen das Schließen an, wird ein Modal angezeigt, um zu speichern und zu schließen, die Änderungen zu verwerfen und zu schließen oder abzubrechen (auch mit Escape). |
| `void buscarEnPestana(Pestana & pestana,bool haciaAtras)` | Sucht den Text des Filters im Dokument ohne Unterscheidung der ASCII-Groß- und Kleinschreibung, zählt die Treffer und wählt den nächsten oder vorherigen relativ zum Cursor aus, mit Umbruch zum Anfang bzw. zum Ende. |
| `~EditorTextoInterface() = default` | Standarddestruktor; gibt die Registerkarten und ihre Editoren frei. |

#### `struct EditorTextoInterface::Pestana`

Zustand eines Editor-Tabs: Dokument, normalisierter Pfad, `TextEditor`-Steuerelement, Name der Sprache, ob ungespeicherte Änderungen vorliegen und ob sich die Datei auf der Festplatte geändert hat.

### [`GUI/EditorTexto/EditorTextoInterface.cpp`](../../FunshiEngineGL/src/GUI/EditorTexto/EditorTextoInterface.cpp)

#### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `std::string extensionMinusculas(const std::string & ruta)` | Gibt die Dateierweiterung in Kleinbuchstaben mit dem Punkt zurück. |
| `TextEditor::LanguageDefinition definicionJava()` | Gibt eine Java-Sprachdefinition für den Code-Editor zurück, basierend auf der für C++ mit den Java-Schlüsselwörtern und bekannten Typen wie `String`, `List` oder `Comportamiento`. |
| `TextEditor::LanguageDefinition definicionKotlin()` | Gibt eine Kotlin-Sprachdefinition für den Code-Editor zurück, basierend auf der für C++ mit den Kotlin-Schlüsselwörtern. |
| `TextEditor::LanguageDefinition definicionRust()` | Gibt eine Rust-Sprachdefinition für den Code-Editor zurück, basierend auf der für C++ mit den Rust-Schlüsselwörtern. |
| `TextEditor::LanguageDefinition definicionJson()` | Gibt eine JSON-Sprachdefinition für den Code-Editor zurück, mit regulären Ausdrücken für Zeichenketten, Zahlen, Bezeichner und Satzzeichen, ohne Kommentare und mit den Schlüsselwörtern `true`, `false` und `null`. |
| `TextEditor::LanguageDefinition definicionParaRuta(const std::string & ruta,std::string & nombreSalida)` | Gibt die Sprachdefinition zum Hervorheben der Datei entsprechend ihrer Erweiterung zurück (Java, Kotlin, Rust, JSON, C++, C, GLSL, Lua oder JavaScript) und schreibt ihren Anzeigenamen in `nombreSalida`; für andere Erweiterungen wird eine einfache Definition mit dem Namen `HTML`, `CSS`, `Markdown` oder `Texto` zurückgegeben. |
| `TextEditor::Palette construirPaletaModerna(bool oscuro)` | Erstellt die Farbpalette des Code-Editors in dunkler oder heller Variante; Cursor und Auswahl übernehmen die aktive Akzentfarbe von ImGui. |
| `std::string textoNormalizado(const TextEditor & editor,const std::string & original)` | Gibt den Text des Editors zurück, wobei der abschließende Zeilenumbruch entfernt wird, den das Steuerelement hinzufügt, wenn der ursprüngliche Inhalt nicht mit einem endete. |
| `std::string rutaCorta(const std::string & ruta)` | Gibt eine Kurzform des Pfads zurück: `carpeta/archivo` oder nur die Datei, wenn sie keinen übergeordneten Ordner hat. |
| `std::string minusculasAscii(std::string s)` | Gibt die Zeichenkette mit in Kleinbuchstaben umgewandelten ASCII-Zeichen zurück. |
| `std::string normalizarRutaComparacion(const std::string & ruta)` | Normalisiert einen Pfad zum Vergleichen: kanonische oder lexikalisch normalisierte Form mit Trennzeichen `/`. Gibt eine leere Zeichenkette zurück, wenn die Eingabe leer ist. |

## GUI/EfectosGUI

Editorfenster für visuelle Effekte. Enthält die Effektwerkstatt, mit der Partikelprofile und Animationsclips von `Transform` konfiguriert und als JSON-Dateien in den Assets des Projekts gespeichert werden können.

### [`GUI/EfectosGUI/AnimacionesParticulasInterface.h`](../../FunshiEngineGL/src/GUI/EfectosGUI/AnimacionesParticulasInterface.h)

#### `class AnimacionesParticulasInterface`

Editorfenster (Effektwerkstatt), abgeleitet von `GeneralUserInterface`, mit zwei Ansichten: Die eine bearbeitet ein eigenes Partikelprofil (Lebensdauer, Geschwindigkeit, Beschleunigung, Reibung, Textur sowie Größen- und Farbkurven) und erzeugt es als `.json` in `Particulas/`; die andere bearbeitet einen `ClipAnimacion` und speichert ihn als `.anim.json` in `Animaciones/`. Hängt nicht von der Auswahl in der Szene ab und ermöglicht das Laden vorhandener Dateien per Drag-and-drop.

| Funktion | Beschreibung |
|---|---|
| `AnimacionesParticulasInterface()` | Konstruktor: registriert das Fenster unter dem Namen `WindowNames::AnimacionesParticulas`, standardmäßig geschlossen und ohne ImGui-Flags. |
| `void contentGUI() override` | Zeichnet den Fensterinhalt: eine Leiste mit einer segmentierten Auswahl zwischen Partikeln und Animationen, die gewählte Ansicht und, falls vorhanden, die Meldung der letzten Operation, als Fehler oder Erfolg eingefärbt. |
| `void printGUI() override` | Zeichnet das Fenster im Stil der Panels, sofern es geöffnet ist, und delegiert den Inhalt an `contentGUI`. |
| `void pestanaParticulas()` | Zeichnet die Partikelansicht: allgemeine Daten, Größen- und Farbkurven sowie den Bereich zum Laden und Erzeugen der Datei. |
| `void pestanaAnimaciones()` | Zeichnet die Animationsansicht: Name und Schleife des Clips, die Liste der Keyframes mit Zeit, Easing und optionalen Kanälen, Schaltflächen zum Hinzufügen und Entfernen von Keyframes, den Bereich zum Laden einer hineingezogenen `.anim.json` und die Schaltfläche, die den Clip erzeugt. |
| `void dibujarDatosGenerales()` | Zeichnet die Box mit den allgemeinen Daten des Profils (Name, Bereiche für Lebensdauer und Geschwindigkeit, Beschleunigung, Reibung) und das Texturfeld, das per Ziehen ein gültiges Bild akzeptiert, dessen relativen Pfad speichert und das Entfernen erlaubt. |
| `void dibujarCurvaTamanos()` | Zeichnet die Größenkurve bei der Geburt: ein Feld für die Anzahl der Punkte (0 bis 64), das die Liste in der Größe anpasst und mit 1 auffüllt, und ein Feld pro Punkt. |
| `void dibujarCurvaColores()` | Zeichnet die Farbkurve bei der Geburt: ein Feld für die Anzahl der Punkte (0 bis 64), das die Liste in der Größe anpasst und mit deckendem Weiß auffüllt, und eine RGBA-Auswahl pro Punkt. |
| `void dibujarZonaCarga()` | Zeichnet die Dateibox: ein Ablageziel, das ein `.json`-Profil in den Editor lädt und das Ergebnis meldet, das Feld für den Dateinamen und die Schaltfläche, die `generarPerfil` aufruft. |
| `void generarPerfil()` | Speichert das Profil in `Particulas/<nombre>.json` innerhalb des Asset-Stammverzeichnisses des Projekts und hinterlegt das Ergebnis in der Meldung des Fensters. Schlägt mit einer Fehlermeldung fehl, wenn der Name leer ist oder unzulässige Zeichen enthält, kein Projekt geöffnet ist, die Datei bereits existiert oder nicht geschrieben werden kann. |
| `void generarClipAnimacion()` | Speichert den Clip in `Animaciones/<nombre>.anim.json` innerhalb des Asset-Stammverzeichnisses oder überschreibt die geladene Datei, wenn der Name mit ihrem Basisnamen übereinstimmt, und hinterlegt das Ergebnis in der Meldung des Fensters. Schlägt mit einer Fehlermeldung fehl, wenn der Name leer bleibt, unzulässige Zeichen enthält, kein Projekt geöffnet ist oder nicht geschrieben werden kann. |

### [`GUI/EfectosGUI/AnimacionesParticulasInterface.cpp`](../../FunshiEngineGL/src/GUI/EfectosGUI/AnimacionesParticulasInterface.cpp)

#### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `bool esJson(const char * ruta)` | Gibt an, ob der Pfad die Erweiterung `.json` hat, wobei ohne Unterscheidung der Groß- und Kleinschreibung verglichen wird. |
| `std::string quitarSufijoClip(std::string nombre)` | Entfernt vom Namen das Suffix `.anim.json` oder, falls nicht vorhanden, `.json` (ohne Berücksichtigung der Groß-/Kleinschreibung) und gibt das Ergebnis zurück. |

## GUI/Escenas

Editorfenster zur Verwaltung der Szenen eines Projekts. Listet die Szenen des Index auf, ermöglicht über modale Dialoge das Öffnen, Erstellen, Umbenennen, Duplizieren, Löschen und Markieren der Startszene und fragt vor einem Szenenwechsel, ob die Änderungen gespeichert werden sollen. Greift auf das Projekt nur über injizierte Callbacks zu.

### [`GUI/Escenas/PanelEscenas.h`](../../FunshiEngineGL/src/GUI/Escenas/PanelEscenas.h)

#### `struct AccionesEscenas`

Satz von Callbacks, die `PanelEscenas` mit der Projektverwaltung verbinden: den Szenenindex und die aktuelle Szene ermitteln, abfragen, ob ungespeicherte Änderungen vorliegen, sowie eine Szene öffnen, erstellen, duplizieren, umbenennen, löschen und als Anfangsszene markieren. Die Operationen geben bei einem Fehlschlag `false` und eine Fehlermeldung zurück.

#### `class PanelEscenas`

Fenster `GeneralUserInterface` „Szenen“, das die Szenen des Projekts mit Suchfilter auflistet, die geöffnete hervorhebt, die Anfangsszene markiert und pro Szene ein Kontextmenü anbietet. Verwaltet die modalen Dialoge für Name, Löschen und ungespeicherte Änderungen, die auch bei geschlossenem Fenster gezeichnet werden, und schiebt das Öffnen oder Erstellen von Szenen bis `procesarOperacionDiferida` auf.

| Funktion | Beschreibung |
|---|---|
| `explicit PanelEscenas(bool visible)` | Erzeugt das Fenster mit dem Namen `WindowNames::Escenas`, der angegebenen Sichtbarkeit und ohne ImGui-Flags; bleibt ohne verbundene Aktionen. |
| `void setAcciones(AccionesEscenas acciones)` | Weist die Callbacks zu, die das Panel mit dem Projekt verbinden. |
| `void setIconosGUI(IconosGUI * iconos)` | Weist den Symbol-Provider zu, der für das Szenensymbol jeder Zeile verwendet wird; kann `nullptr` sein. |
| `bool conectado() const` | Gibt `true` zurück, wenn ein Index-Callback zugewiesen ist, das heißt, wenn ein Projekt verbunden ist. |
| `const IndiceEscenas::Indice * indice() const` | Gibt einen Zeiger auf den Szenenindex des Projekts zurück oder `nullptr`, wenn das Panel nicht verbunden ist. |
| `std::string actual() const` | Gibt die Kennung der geöffneten Szene zurück oder eine leere Zeichenkette, wenn das Panel nicht verbunden ist. |
| `std::string nombreActual() const` | Gibt den sichtbaren Namen der geöffneten Szene zurück oder eine leere Zeichenkette, wenn das Panel nicht verbunden ist. |
| `void solicitarAbrir(const std::string & id)` | Fordert das Öffnen der Szene `id` an. Tut nichts, wenn keine Verbindung besteht, das Panel gesperrt ist oder es bereits die aktuelle Szene ist; gibt es ungespeicherte Änderungen, wird der Bestätigungsdialog geöffnet, andernfalls wird das verzögerte Öffnen geplant. |
| `void solicitarNueva()` | Leert das Namensfeld und öffnet den Dialog für eine neue Szene, sofern das Panel verbunden und nicht gesperrt ist. |
| `void procesarOperacionDiferida()` | Führt das während des Frames bestätigte Öffnen oder Erstellen einer Szene aus, wobei zuvor gespeichert wird, wenn dies gewählt wurde, und löscht die verzögerte Operation. Schlägt die Aktion fehl, wird ein lokalisierter Hinweis mit dem Fehler zur Anzeige im Fenster hinterlegt. |
| `bool hayOperacionDiferida() const` | Gibt `true` zurück, wenn ein Öffnen oder Erstellen einer Szene auf `procesarOperacionDiferida` wartet. |
| `void contentGUI() override` | Zeichnet die obere Leiste mit der Schaltfläche für eine neue Szene und dem Suchfeld, den Fehlerhinweis, falls vorhanden, und die Box, die die Szenenliste enthält. |
| `void printGUI() override` | Ist das Panel verbunden, wird das Fenster gezeichnet, wenn es sichtbar ist (mit deaktiviertem Inhalt, solange es gesperrt ist), und anschließend werden die aktiven Dialoge gezeichnet, auch wenn das Fenster geschlossen ist. |
| `void setBloqueado(bool bloqueado)` | Sperrt oder entsperrt das Panel; im gesperrten Zustand können keine Szenen geöffnet oder erstellt werden, und sein Inhalt wird deaktiviert angezeigt. |
| `bool bloqueado() const` | Gibt `true` zurück, wenn das Panel gesperrt ist. |
| `void dibujarLista()` | Zeichnet eine Zeile für jede Szene, die den Filter besteht, mit Symbol, Hervorhebung der geöffneten und Startmarkierung. Doppelklick oder die Option Abrir fordern das Öffnen an, und das Kontextmenü erlaubt Umbenennen, Duplizieren, Als Startszene markieren oder Löschen; das Löschen ist für die geöffnete oder die einzige Szene deaktiviert. Zeigt einen Hinweis, wenn der Filter keine Ergebnisse liefert. |
| `void dibujarDialogos()` | Öffnet das Popup des im Frame angeforderten Dialogs und zeichnet den aktiven Dialog. Wurde das Popup von außen geschlossen, zum Beispiel mit Escape, werden der Dialog und die zugehörige Operation vergessen. |
| `void dialogoNombre(const char * titulo,Dialogo tipo)` | Zeichnet das Modal mit Namensfeld zum Erstellen, Umbenennen oder Duplizieren einer Szene. Beim Bestätigen wird der Name getrimmt und geprüft; für eine neue Szene wird die Erstellung eingeplant (gegebenenfalls zuvor über den Dialog für ungespeicherte Änderungen), für Umbenennen oder Duplizieren wird die Aktion aufgerufen und bei einem Fehlschlag der Fehler angezeigt. |
| `void dialogoBorrar()` | Zeichnet das Modal zur Bestätigung des Löschens der Zielszene; bei Bestätigung wird die Löschaktion aufgerufen und der Dialog geschlossen oder bei einem Fehlschlag der Fehler angezeigt. |
| `void dialogoCambiosSinGuardar()` | Zeichnet das Modal, das fragt, was mit den Änderungen der aktuellen Szene geschehen soll: Guardar oder Descartar planen die verzögerte Operation mit oder ohne Speichern ein, Cancelar oder Escape verwerfen sie. |
| `void pedirDialogo(Dialogo d)` | Markiert `d` als aktiven Dialog, gibt an, dass sein Popup beim nächsten Zeichnen geöffnet werden soll, und löscht den Fehler. |
| `void cerrarDialogo()` | Deaktiviert den Dialog, löscht den Fehler und schließt das aktuelle ImGui-Popup. |
| `std::string validarNombre(const std::string & nombre,const std::string & idIgnorar) const` | Validiert einen Szenennamen und gibt die lokalisierte Fehlermeldung zurück, wenn er leer ist, in Dateinamen ungültige Zeichen enthält oder mit einer anderen Szene als `idIgnorar` übereinstimmt; gibt eine leere Zeichenkette zurück, wenn er gültig ist. |
| `void ejecutarPendiente(bool guardar)` | Wandelt die gewählte Operation (Öffnen oder Erstellen) in die verzögerte Operation um und kopiert dabei die Kennung, den Zielnamen und ob zuvor gespeichert werden soll; tut nichts, wenn keine Operation vorhanden ist. |
| `std::string nombreDe(const std::string & id) const` | Gibt den Namen der Szene mit der Kennung `id` zurück oder die `id` selbst, wenn sie nicht im Index steht. |

#### `enum PanelEscenas::Dialogo`

Aktiver modaler Dialog des Panels: `Ninguno`, `Nueva`, `Renombrar`, `Duplicar`, `Borrar` oder `CambiosSinGuardar`.

#### `enum PanelEscenas::Pendiente`

Operation, die nach der Antwort auf den Dialog für ungespeicherte Änderungen ausgeführt wird oder bis zum Ende des Frames aufgeschoben bleibt: `Ninguno`, `Abrir` oder `Crear`.

### [`GUI/Escenas/PanelEscenas.cpp`](../../FunshiEngineGL/src/GUI/Escenas/PanelEscenas.cpp)

#### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `std::string recortar(const std::string & s)` | Gibt die Zeichenkette ohne Leerzeichen, Tabulatoren und Zeilenumbrüche am Anfang und am Ende zurück; gibt eine leere Zeichenkette zurück, wenn sie nur diese Zeichen enthält. |
| `const char * idPopup(int dialogo)` | Gibt die feste ImGui-Kennung (`###dlgEscena...`) des Popups zum angegebenen Dialogindex zurück oder eine leere Zeichenkette für den Index 0. |
| `std::string tituloPopup(Texto texto,int dialogo)` | Gibt den lokalisierten Titel von `texto` verkettet mit der festen Kennung des Popups zurück, sodass der sichtbare Titel die Sprache wechseln kann, ohne die ImGui-Kennung zu ändern. |

## GUI/EspaciosTrabajo

Vollbild-Arbeitsbereiche des Editors, die mit `EspacioTrabajoEditor` gewählt werden: der Editor für Animationszustandsgraphen (`EditorAnimaciones`), der pixelgenaue Sprite-Editor (`EditorSprites`) und die Werkstatt für GLSL-Bildschirmeffekte (`EditorEfectos`). Enthält den visuellen Sprite-Explorer mit asynchronen Miniaturen und seine reine Auflistungs- und Auswahllogik.

### [`GUI/EspaciosTrabajo/EditorAnimaciones.h`](../../FunshiEngineGL/src/GUI/EspaciosTrabajo/EditorAnimaciones.h)

#### `class EditorAnimaciones`

Vollbild-Arbeitsbereich zum Erstellen und Bearbeiten von Animationszustandsgraphen (`.animgraph.json`). Zeigt eine Leinwand mit Knoten und Transitionen mit Zoom und Verschieben, ein Panel mit dem verknüpften Objekt, den Dateien und den Parametern, einen Inspektor für den ausgewählten Zustand oder die ausgewählte Transition und eine Live-Vorschau mit `MaquinaEstadosAnimacion`; speichert auf der Festplatte und weist den Graphen `Animador2D`, `AnimadorTransform` oder `AnimadorEsqueletico` zu, wobei vor dem Verlust von Änderungen eine Bestätigung angefordert wird.

| Funktion | Beschreibung |
|---|---|
| `EditorAnimaciones()` | Erzeugt den Editor mit einem neuen Graphen, dessen Anfangszustand vom Typ `Sprite2D` ist. |
| `~EditorAnimaciones()` | Gibt die Textur der Vorschau frei. |
| `EditorAnimaciones(const EditorAnimaciones &) = delete` | Gelöschter Kopierkonstruktor: `EditorAnimaciones` kann nicht kopiert werden. |
| `EditorAnimaciones & operator =(const EditorAnimaciones &) = delete` | Gelöschter Kopierzuweisungsoperator: `EditorAnimaciones` kann nicht kopiert werden. |
| `void setSceneRegistry(SceneRegistry * scene)` | Setzt die Szene, in der die verknüpften Objekte gesucht werden. |
| `void configurarProyecto(const std::string & raizAssets,DimensionProyecto dimension)` | Setzt den Editor für ein Projekt zurück: legt die Dimension fest, entkoppelt das Objekt, verwirft ausstehende Aktionen, Filter, die Vorschautextur und den Sprite-Explorer, erstellt einen Graphen mit dem Standardtyp des Projekts und scannt dessen Dateien erneut. |
| `void setDimensionProyecto(DimensionProyecto dimension)` | Ändert die Dimension des Projekts und passt, wenn der Graph der leere Standardgraph ist, den Typ seines Anfangszustands an (`Sprite2D` in 2D, `Esqueletico` in 3D). |
| `DimensionProyecto dimensionProyecto() const` | Gibt die Dimension (2D oder 3D) des konfigurierten Projekts zurück. |
| `const std::vector<std::string> & archivosGrafoProyecto() const` | Gibt die absoluten Pfade der im Projekt gefundenen `.animgraph.json`-Dateien zurück. |
| `const GrafoAnimacion & grafoActual() const` | Gibt den Animationsgraphen zurück, der gerade bearbeitet wird. |
| `void abrirParaObjeto(GameObject * objeto)` | Verknüpft das Objekt und öffnet den Graphen, der seinem Animator bereits zugewiesen ist; hat er keinen oder kann dieser nicht geladen werden, erzeugt sie einen neuen Graphen vom Typ des Animators mit dem aus der Komponente konfigurierten Anfangszustand (Frames, Textur, Clip, Geschwindigkeit, Mischung). |
| `bool abrirArchivo(const std::string & rutaAbsoluta)` | Lädt den Graphen aus der JSON-Datei, ersetzt ihn, aktualisiert Name und Auswahl, markiert den Graphen als gespeichert und startet die Vorschau neu. Gibt `false` zurück und zeigt den Fehler an, wenn das Laden fehlschlägt. |
| `static ModoConfirmacionGrafo evaluarConfirmacion(bool sucio,bool vacioPorDefecto,AccionPendienteGrafo accion)` | Entscheidet, wie eine Aktion behandelt wird: `GuardarODescartar` bei ungespeicherten Änderungen, `ConfirmarNuevo`, wenn ein neuer Graph angefordert wird und der aktuelle nicht der leere Standardgraph ist, und `EjecutarDirecto` in den übrigen Fällen oder ohne Aktion. |
| `void solicitarNuevoGrafo()` | Erstellt sofort einen neuen Graphen oder stellt ihn, falls eine Bestätigung erforderlich ist, als wartende Aktion zurück und fordert das Öffnen des Modals an. |
| `void solicitarAbrirArchivo(const std::string & rutaAbsoluta)` | Öffnet die Datei sofort oder stellt sie bis zur Bestätigung zurück, wenn ungespeicherte Änderungen vorhanden sind; tut nichts, wenn der Pfad leer ist oder es sich um dieselbe geöffnete Datei ohne Änderungen handelt. |
| `void solicitarAbrirParaObjeto(GameObject * objeto)` | Öffnet den Graphen des Objekts sofort oder speichert seine ID als auf Bestätigung wartende Aktion, wenn ungespeicherte Änderungen vorhanden sind. |
| `AccionPendienteGrafo accionPendiente() const` | Gibt die Aktion zurück, die auf eine Bestätigung wartet. |
| `bool modalConfirmacionPendiente() const` | Gibt `true` zurück, wenn das Bestätigungs-Modal beim nächsten Zeichnen geöffnet werden soll. |
| `void renderizarPantallaCompleta(float x,float y,float ancho,float alto)` | Konfiguriert oder scannt das Projekt neu, wenn sich die Asset-Wurzel geändert hat, aktualisiert die Vorschau und zeichnet im gegebenen Rechteck ein festes Fenster mit der oberen Leiste (Strg+S speichert), dem linken Panel, der zentralen Leinwand und dem Inspektor mit der Vorschau sowie dem Sprite-Explorer und den Modals. |
| `bool tieneCambiosSinGuardar() const` | Gibt `true` zurück, wenn der Graph ungespeicherte Änderungen hat. |
| `const std::string & rutaAbierta() const` | Gibt den Pfad der geöffneten Datei zurück oder einen leeren, wenn der Graph nicht gespeichert wurde. |
| `TipoEstadoAnimacion tipoPorDefectoProyecto() const` | Gibt in 2D-Projekten `Sprite2D` und in 3D-Projekten `Esqueletico` zurück. |
| `void nuevoGrafo()` | Erstellt einen neuen Graphen mit dem Standard-Zustandstyp des Projekts. |
| `void nuevoGrafo(TipoEstadoAnimacion tipoInicial)` | Ersetzt den Graphen durch einen Standardgraphen mit dem Anfangszustand des angegebenen Typs, wählt ihn aus, leert den geöffneten Pfad, stellt den Namen `controlador` wieder her und setzt die Vorschau zurück. |
| `bool guardarActual()` | Behält die geöffnete Datei ihren Namen, wird sie überschrieben und der Graph in den Animatoren des verknüpften Objekts, die ihn verwenden, neu geladen; andernfalls wird mit `guardarComo` gespeichert. Gibt `false` zurück und zeigt den Fehler an, wenn das Schreiben fehlschlägt. |
| `bool guardarComo(const std::string & nombreBase)` | Erstellt den Ordner `Animaciones`, falls er fehlt, und schreibt den Graphen als `<nombre>.animgraph.json`, das zur geöffneten Datei wird. Gibt `false` zurück und zeigt den Fehler an, wenn dies fehlschlägt. |
| `void asignarAObjetoVinculado()` | Speichert den Graphen, falls nötig, und weist seinen relativen Pfad dem Animator des verknüpften Objekts zu, das als geändert markiert wird; meldet einen Fehler, wenn kein Objekt vorhanden ist oder es keinen Animator hat. |
| `GameObject * resolverObjetoVinculado() const` | Gibt das Szenenobjekt mit der verknüpften ID zurück oder `nullptr`. |
| `void refrescarArchivosProyecto()` | Durchläuft rekursiv die Asset-Wurzel und baut die Listen der Graphen (`.animgraph.json`), Clips (`.anim.json`) und Texturen (`.png`, `.jpg`, `.jpeg`, `.tga`) sortiert neu auf, und berechnet die kanonische Form jedes Graphen, mit der die Liste den geöffneten hervorhebt. |
| `void dibujarBarraSuperior()` | Zeichnet die Leiste mit dem Namen des Graphen und seiner Änderungsmarkierung, den Schaltflächen Nuevo, Guardar, Zustand hinzufügen, Centrar vista und Asignar al objeto sowie der Statusmeldung. |
| `void dibujarPanelIzquierdo(float ancho)` | Zeichnet das linke Panel mit der Auswahl des verknüpften Objekts, der filterbaren Liste der Graphen des Projekts und der Parameterbearbeitung, deren Werte auch die Live-Vorschau steuern. |
| `void dibujarCanvasCentral()` | Zeichnet die Leinwand mit Raster, Zoom und Verschieben, die Übergänge als Bögen mit ziehbarem Griff, den Knoten Cualquier Estado und die Zustandsknoten mit ihren Ports und verwaltet das Ziehen von Knoten, das Erstellen, Auswählen und Löschen von Übergängen sowie das Kontextmenü. |
| `void dibujarInspectorDerecho(float ancho)` | Zeichnet den Inspektor des ausgewählten Zustands (Name, Typ, Textur und Frames, Clip, Geschwindigkeit, Mischung, Knochen) oder des ausgewählten Übergangs (Mischung, Kurve und Bedingungen) und wendet die Änderungen auf den Graphen an. |
| `void dibujarVistaPrevia(float ancho)` | Zeichnet die Vorschau mit dem aktiven Zustand, den Schaltflächen für Pause und Neustart und für Sprite-Zustände das aktuelle Bild der Textur auf einem Schachbrett. |
| `void actualizarPreview(float dt)` | Wird die Vorschau abgespielt, wertet sie die Transitionen der Maschine aus und schaltet bei Sprite-Zuständen die Frames gemäß den FPS weiter, wobei sie in einer Schleife wiederholt oder das Ende des Clips markiert. Vor dem Auswerten macht sie die Indizes der Maschine ungültig, weil der Editor den Graphen an Ort und Stelle ändert. |
| `void asegurarTexturaPreview(const std::string & rutaTextura)` | Lädt das angegebene Bild oder, wenn es leer ist, das des `SpriteRenderer` des verknüpften Objekts als Vorschautextur; tut nichts, wenn es bereits geladen ist, und gibt das vorherige beim Wechsel frei. |
| `void liberarTexturaPreview()` | Zerstört die Textur der Vorschau im Render-Backend und vergisst ihren Pfad und ihre Abmessungen. |
| `void sincronizarPreviewMaquina(bool reiniciar=false)` | Mit `reiniciar` wird die Vorschaumaschine mit dem Graphen zurückgesetzt und der Frame auf null gesetzt; andernfalls wird nur ihre Referenz auf den Graphen aktualisiert. |
| `void marcarSucio()` | Markiert den Graphen als ungespeichert geändert und aktualisiert die Referenz der Vorschau-Zustandsmaschine. |
| `bool grafoEsVacioPorDefecto() const` | Gibt `true` zurück, wenn der Graph nicht gespeichert wurde, keine Änderungen hat und höchstens einen Zustand besitzt, ohne Übergänge oder Parameter. |
| `void limpiarEstadoInteraccion()` | Bricht jedes Ziehen eines Knotens oder Griffs, das Erstellen von Übergängen und das Kontextmenü der Leinwand ab. |
| `void ejecutarAccionPendiente()` | Löscht die wartende Aktion und führt sie aus: erstellt einen neuen Graphen, öffnet die gespeicherte Datei oder öffnet den Graphen des Objekts, sofern es noch existiert. |
| `void dibujarModales()` | Zeichnet das Bestätigungsmodal: für einen neuen Graphen werden Crear nuevo oder Cancelar angeboten; bei ungespeicherten Änderungen Guardar (und Fortfahren, wenn gespeichert wurde), Descartar oder Cancelar. |

#### `enum EditorAnimaciones::AccionPendienteGrafo`

Aktion, die auf eine Bestätigung durch den Benutzer wartet: `Ninguna`, `NuevoGrafo`, `AbrirArchivo` oder `AbrirObjeto`.

#### `enum EditorAnimaciones::ModoConfirmacionGrafo`

Ergebnis der Auswertung einer Aktion: `EjecutarDirecto`, `ConfirmarNuevo` (Bestätigung zum Ersetzen des Graphen anfordern) oder `GuardarODescartar` (es liegen ungespeicherte Änderungen vor).

### [`GUI/EspaciosTrabajo/EditorAnimaciones.cpp`](../../FunshiEngineGL/src/GUI/EspaciosTrabajo/EditorAnimaciones.cpp)

#### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `std::string aMinusculas(std::string s)` | Gibt eine Kopie von `s` zurück, in der jedes ASCII-Zeichen in Kleinbuchstaben umgewandelt ist. |
| `bool terminaCon(const std::string & texto,const std::string & sufijo)` | Gibt `true` zurück, wenn `texto` mit `sufijo` endet. |
| `std::string quitarSufijoGrafo(std::string nombre)` | Gibt den Namen ohne die Erweiterung `.animgraph.json` oder `.json` ohne Berücksichtigung der Groß-/Kleinschreibung zurück; hat er keine davon, wird er unverändert zurückgegeben. |
| `std::string carpetaAnimacionesProyecto()` | Gibt den Ordner `Animaciones` unter dem festgelegten Asset-Stammverzeichnis zurück oder, falls keines festgelegt ist, unter dem aktuellen Verzeichnis. |
| `const char * nombreTipoEstado(TipoEstadoAnimacion t)` | Gibt den sichtbaren Namen des Zustandstyps zurück: `Sprite 2D`, `Transform` oder `Esqueletico`. |
| `const char * nombreTipoParam(TipoParametroAnimacion t)` | Gibt den sichtbaren Namen des Parametertyps zurück: `Bool`, `Int`, `Float` oder `Trigger`. |
| `const char * nombreOperador(OperadorCondicionAnim op)` | Gibt den sichtbaren Text des Operators einer Übergangsbedingung zurück (`es true`, `==`, `>=`, `disparado` usw.). |
| `void dibujarPuntaFlecha(ImDrawList * dl,ImVec2 punta,GeometriaGrafoAnimacion::Vec2Anim tangente,ImU32 color,float tamano)` | Zeichnet ein gefülltes Dreieck mit Spitze in `punta`, entsprechend der Tangente ausgerichtet und in der angegebenen Größe. |
| `void dibujarArcoCuadratico(ImDrawList * dl,ImVec2 pIni,ImVec2 ctrl,ImVec2 pFin,ImVec2 pMid,GeometriaGrafoAnimacion::Vec2Anim tangMid,GeometriaGrafoAnimacion::Vec2Anim tangFin,ImU32 color,float grosor,float escalaFlecha)` | Zeichnet eine quadratische Bézierkurve zwischen Anfangs- und Endpunkt mit ihrem Kontrollpunkt sowie Pfeilspitzen in der Mitte und am Endpunkt. |
| `bool tieneAlgunAnimador(GameObject * obj)` | Gibt `true` zurück, wenn das Objekt eine Komponente `Animador2D`, `AnimadorTransform` oder `AnimadorEsqueletico` hat. |
| `bool esTemaOscuro()` | Gibt `true` zurück, wenn die Textfarbe des ImGui-Stils hell ist, was auf ein dunkles Theme hinweist. |
| `ImVec4 acentoConAlfa(float alfa)` | Gibt die Akzentfarbe des Stils (die von `CheckMark`) mit dem angegebenen Alpha zurück. |
| `ImVec4 colorConAlfa(const ImVec4 & base,float alfa)` | Gibt die Grundfarbe mit ersetztem Alphawert zurück. |
| `ImU32 textoSobre(const ImVec4 & fondo)` | Gibt je nach Luminanz eine dunkle oder helle Textfarbe zurück, die auf dem angegebenen Hintergrund lesbar ist. |
| `void dibujarFondoAjedrez(ImDrawList * dl,const ImVec2 & minP,const ImVec2 & maxP,float celda)` | Füllt das Rechteck mit einem Schachbrettmuster aus Zellen der angegebenen Größe, mit Tönen je nach hellem oder dunklem Theme. |

### [`GUI/EspaciosTrabajo/EditorAnimacionesModales.cpp`](../../FunshiEngineGL/src/GUI/EspaciosTrabajo/EditorAnimacionesModales.cpp)

#### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `bool rutasMismoArchivo(const std::string & a,const std::string & b)` | Gibt `true` zurück, wenn beide nicht leeren Pfade gleich sind oder gemäß ihrer kanonischen Form auf dieselbe Datei verweisen. |

### [`GUI/EspaciosTrabajo/EditorEfectos.h`](../../FunshiEngineGL/src/GUI/EspaciosTrabajo/EditorEfectos.h)

#### `class EditorEfectos`

Arbeitsbereich Effekte zum Bearbeiten von Bildschirmeffekten. Listet die Fragment-shader des Projekts auf, ermöglicht es, einen aus einer Vorlage zu erstellen, ihn mit GLSL-Hervorhebung zu bearbeiten und ihn mit `VistaPreviaEfecto` live kompiliert auf einem Testbild mit den von ihm deklarierten Uniforms anzusehen; kann ihn als Komponente `EfectoPantalla` zum ausgewählten Objekt hinzufügen.

| Funktion | Beschreibung |
|---|---|
| `EditorEfectos()` | Erzeugt den Editor mit einer `VistaPreviaEfecto` auf dem aktiven Render-Backend. |
| `~EditorEfectos()` | Ruft `destruir` auf und gibt die Ressourcen der Vorschau frei. |
| `void configurarProyecto(const std::string & raizAssets)` | Legt das Asset-Stammverzeichnis des Projekts fest, schließt das geöffnete Dokument, löscht Meldungen und Kompilierungsfehler und listet die Shader erneut auf. |
| `void bindEditor(SceneRegistry * escena,EditorController * editor)` | Setzt die Szene und den Editor-Controller, die verwendet werden, um den Effekt zum ausgewählten Objekt hinzuzufügen. |
| `void setTextureManager(TextureManager * texturas)` | Setzt den Textur-Manager, den die Vorschau zum Laden von Bildern verwendet. |
| `bool abrirArchivo(const std::string & rutaAbsoluta)` | Öffnet den angegebenen shader; liegen ungespeicherte Änderungen vor, stellt sie ihn zurück und fordert eine Bestätigung an. Gibt `true` zurück, wenn er bereits geöffnet war oder geöffnet wurde, und `false`, wenn er zurückgestellt wurde oder das Öffnen fehlschlug. |
| `void renderizarPantallaCompleta(float x,float y,float ancho,float alto)` | Zeichnet im angegebenen Rechteck ein festes Fenster mit der oberen Leiste, der Shader-Liste, dem Texteditor in der Mitte, der Vorschau rechts und den Modals. |
| `void destruir()` | Gibt die GL-Ressourcen der Vorschau frei und markiert, dass sie neu kompiliert werden muss; muss bei aktivem GL-Kontext aufgerufen werden. |
| `bool tieneCambiosSinGuardar() const` | Gibt `true` zurück, wenn eine Datei geöffnet ist, deren Text vom gespeicherten abweicht. |
| `const std::string & rutaAbierta() const` | Gibt den Pfad des geöffneten Shaders zurück oder einen leeren, wenn keiner geöffnet ist. |
| `void refrescarLista(bool forzar)` | Durchläuft die Asset-Wurzel (unter Auslassung versteckter Ordner und `build`) und listet bis zu 500 Effektdateien sortiert auf; ohne `forzar` geschieht dies höchstens alle zwei Sekunden. |
| `void abrirAhora(const std::string & ruta)` | Öffnet die Datei in einem `DocumentoTexto` und erzeugt einen GLSL-Texteditor mit der dem Theme entsprechenden Palette; markiert zum Neukompilieren und löscht die Testwerte. Kann sie nicht geöffnet werden, zeigt sie den Fehler an. |
| `bool guardar()` | Schreibt den Text des Editors in die geöffnete Datei und behält dabei ein fehlendes abschließendes Zeilenende des Originals bei. Gibt `false` zurück, wenn keine Datei vorhanden ist oder das Schreiben fehlschlägt. |
| `void crearNuevo()` | Erstellt im Ordner `Efectos` eine Datei mit der Effektvorlage und dem eingegebenen Namen, aktualisiert die Liste und öffnet sie; meldet einen Fehler, wenn der Name ungültig ist, die Datei bereits existiert oder nicht geschrieben werden kann. |
| `void agregarAlSeleccionado()` | Fügt dem ausgewählten Objekt über einen rückgängig machbaren Befehl einen `EfectoPantalla` mit dem geöffneten shader und seinen mit den Testwerten initialisierten Parametern hinzu. |
| `void dibujarBarraSuperior()` | Zeichnet die Leiste mit dem Namen des Shaders und seiner Änderungsmarkierung, den Schaltflächen Nuevo, Guardar (bei Änderungen aktiviert) und Recargar sowie der letzten Meldung. |
| `void dibujarLista(float alto)` | Zeichnet das linke Panel mit der Suche und der Liste der Shader nach relativem Pfad, wobei der geöffnete hervorgehoben wird; ein Klick auf eine Zeile öffnet ihn. |
| `void dibujarEstadoVacio()` | Zeichnet eine zentrierte Karte, die angibt, dass ein Shader gewählt werden muss. |
| `void dibujarBarraEstado()` | Zeichnet die Fußzeile des Editors mit dem Dateinamen sowie Zeile, Spalte und Gesamtzeilenzahl des Cursors. |
| `void dibujarEditor(float alto)` | Zeichnet den GLSL-Texteditor (oder den leeren Zustand), lädt die Datei neu, wenn sie sich auf der Festplatte ohne lokale Änderungen geändert hat, speichert mit Strg+S, markiert beim Bearbeiten zur Neukompilierung und zeigt die Kompilierungsfehler und die Statusleiste an. |
| `void dibujarVista(float alto)` | Kompiliert das Fragment nach 400 ms ohne Änderungen neu, reflektiert seine Uniforms und zeichnet die 16:9-Vorschau mit Kompilierungsstatus, Testbild, Intensität, Zeitpause, generischen Parametern, Testwerten und der Schaltfläche, um es dem ausgewählten Objekt hinzuzufügen. |
| `void dibujarValoresPrueba()` | Zeichnet einen Abschnitt mit einem Feld pro reflektiertem Uniform je nach Typ (Gleitkomma, Vektoren, Farbe oder Textur), um die Testwerte zu bearbeiten. |
| `void dibujarModales()` | Zeichnet das Modal zum Erstellen eines neuen Effekts mit seinem Dateinamen und das Modal für ungespeicherte Änderungen mit den Optionen Guardar, Descartar oder Cancelar vor dem Öffnen einer anderen Datei. |

### [`GUI/EspaciosTrabajo/EditorEfectosVista.cpp`](../../FunshiEngineGL/src/GUI/EspaciosTrabajo/EditorEfectosVista.cpp)

#### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `bool esImagen(const std::string & ruta)` | Gibt `true` zurück, wenn die Erweiterung `.png`, `.jpg`, `.jpeg`, `.bmp` oder `.tga` ist. |
| `void sincronizarPaletaEditor(TextEditor & editor)` | Wendet auf den Texteditor je nach aktuellem Theme die dunkle oder helle Palette an, mit dem Hintergrund in der Feldfarbe der Widgets. |

### [`GUI/EspaciosTrabajo/EditorSprites.h`](../../FunshiEngineGL/src/GUI/EspaciosTrabajo/EditorSprites.h)

#### `enum HerramientaSprite`

Aktives Werkzeug des Sprite-Editors: `Pincel`, `Borrador`, `Cubeta`, `Cuentagotas`, `Linea`, `Rectangulo`, `Elipse` oder `Seleccion`.

#### `class EditorSprites`

Vollbild-Arbeitsbereich zum Erstellen und Bearbeiten von PNG-Sprites Pixel für Pixel oder von Spritesheets. Hält eine `LienzoSprite` mit Rückgängig und Wiederholen, synchronisiert mit einer GPU-Textur, Zeichenwerkzeuge mit Symmetrie, rechteckige Auswahl, Primär- und Sekundärfarbe mit Palette und zuletzt verwendeten Farben, Transformationen, eine Liste der Projektbilder und eine animierte Vorschau; beim Speichern invalidiert er die Textur im `TextureManager`, damit sie in der Engine neu geladen wird.

| Funktion | Beschreibung |
|---|---|
| `EditorSprites()` | Erzeugt den Editor mit einer transparenten Leinwand von 32×32 Pixeln. |
| `~EditorSprites()` | Gibt die GPU-Textur der Leinwand frei. |
| `EditorSprites(const EditorSprites &) = delete` | Gelöschter Kopierkonstruktor: `EditorSprites` kann nicht kopiert werden. |
| `EditorSprites & operator =(const EditorSprites &) = delete` | Gelöschter Kopierzuweisungsoperator: `EditorSprites` kann nicht kopiert werden. |
| `void setTextureManager(TextureManager * manager)` | Setzt den Textur-Manager, dessen Einträge beim Speichern eines Sprites invalidiert werden. |
| `void setOnSpriteGuardado(std::function<void (const std::string &)> cb)` | Setzt den optionalen Callback, der den absoluten Pfad jeder gespeicherten PNG erhält. |
| `bool abrirArchivo(const std::string & rutaAbsoluta)` | Aktualisiert die Dateiliste und lädt das Bild in die Leinwand, wobei Name und Bildausschnitt aktualisiert werden. Gibt `false` zurück und zeigt den Fehler an, wenn es nicht geladen werden konnte. |
| `void nuevoLienzo(int ancho,int alto,ColorPixel relleno={0, 0, 0, 0})` | Erstellt im Speicher eine Leinwand mit den angegebenen Abmessungen, gefüllt mit der angegebenen Farbe, ohne zugehörige Datei und mit dem Namen `nuevo_sprite`. |
| `void renderizarPantallaCompleta(float x,float y,float ancho,float alto)` | Konfiguriert oder scannt das Projekt neu, wenn sich die Asset-Wurzel geändert hat, synchronisiert die Textur der Leinwand und zeichnet im gegebenen Rechteck ein festes Fenster mit Tastenkürzeln, oberer Leiste, Seitenpanels, zentraler Leinwand und Modals. |
| `void configurarProyecto(const std::string & raizAssets)` | Setzt den Editor für ein Projekt zurück: bricht Striche, Auswahl und Modale ab, erstellt eine transparente, unveränderte 32×32-Leinwand und scannt die Bilder des angegebenen Stammverzeichnisses erneut. |
| `bool tieneCambiosSinGuardar() const` | Gibt `true` zurück, wenn die Leinwand ungespeicherte Änderungen hat. |
| `const std::string & rutaAbierta() const` | Gibt den Pfad der geöffneten Datei zurück oder einen leeren, wenn die Leinwand nicht gespeichert wurde. |
| `const std::vector<std::string> & archivosProyecto() const` | Gibt die absoluten Pfade der im Projekt gefundenen Bilder zurück. |
| `bool guardarActual()` | Behält die geöffnete Datei ihren Namen, wird das PNG überschrieben und dessen Neuladen gemeldet; andernfalls wird mit `guardarComo` gespeichert. Gibt `false` zurück und zeigt den Fehler an, wenn das Schreiben fehlschlägt. |
| `bool guardarComo(const std::string & nombreBase)` | Erstellt den Ordner `Sprites`, falls er fehlt, speichert die Leinwand als `<nombre>.png`, setzt sie als geöffnete Datei und meldet das Neuladen der Textur. Gibt `false` zurück und zeigt den Fehler an, wenn dies fehlschlägt. |
| `void notificarRecargaTextura(const std::string & rutaAbsoluta)` | Invalidiert die Textur im Texturmanager anhand ihres absoluten und relativen Pfads und ruft den Callback für gespeicherte Sprites auf. |
| `void refrescarArchivosProyecto()` | Durchläuft rekursiv die Asset-Wurzel und baut die Liste der Bilder `.png`, `.jpg`, `.jpeg`, `.bmp` und `.tga` sortiert neu auf, und berechnet die kanonische Form jedes Bildes, mit der die Liste das geöffnete hervorhebt. |
| `void sincronizarTexturaGpu()` | Haben sich Version oder Größe der Leinwand geändert, wird ihre RGBA-Textur mit Nearest-Filterung im Render-Backend aktualisiert und bei geänderten Abmessungen neu erstellt. |
| `void liberarTexturaGpu()` | Zerstört die Leinwandtextur im Render-Backend und setzt ihre Abmessungen und Version zurück. |
| `void encuadrarEnCanvas(float canvasAncho,float canvasAlto)` | Berechnet einen ganzzahligen Zoom (zwischen 1 und 32), bei dem das Sprite 78 % der Leinwandfläche einnimmt, und zentriert es. |
| `void manejarAtajosTeclado()` | Verarbeitet ohne aktives Textfeld Strg+S (Speichern), Strg+Z und Strg+Y (Rückgängig und Wiederherstellen), die Tasten der einzelnen Werkzeuge, X (Farben tauschen), Escape (Auswahl aufheben) und Entf (Auswahl löschen). |
| `void dibujarBarraSuperior()` | Zeichnet die Leiste mit dem Dateinamen und seiner Änderungsmarkierung, den Schaltflächen Nuevo, Guardar, Deshacer, Rehacer und Encuadrar sowie der Statusmeldung. |
| `void dibujarPanelIzquierdo()` | Zeichnet das linke Panel mit den Werkzeugen und ihren Optionen (Größe, Füllung, Symmetrien, Auswahl löschen), den Transformationen (spiegeln, drehen, Größe ändern) und der filterbaren Liste der Bilder des Projekts. |
| `void dibujarCanvasCentral()` | Zeichnet die Leinwand mit am Cursor zentriertem Zoom und Verschieben, Schachbretthintergrund, der Textur, den Pixel- und Sprite-Sheet-Rastern, wendet beim Zeichnen das aktive Werkzeug an (Rechtsklick übernimmt die Farbe) und zeigt die Formvorschau, den Cursor und eine untere Anzeige. |
| `void dibujarPanelDerecho()` | Zeichnet das rechte Panel mit der Primär- und Sekundärfarbe, der Basispalette, den zuletzt verwendeten Farben und der animierten Vorschau des Sprite-Sheets mit seinen FPS. |
| `void dibujarModales()` | Zeichnet das Modal für ein neues Sprite (Breite, Höhe und transparenter Hintergrund) und das Modal zum Ändern der Größe (neue Größe, mit oder ohne Nearest-Neighbor-Skalierung). |
| `ColorPixel colorPrimarioPx() const` | Gibt die Primärfarbe in RGBA-Bytes umgewandelt zurück. |
| `ColorPixel colorSecundarioPx() const` | Gibt die Sekundärfarbe in RGBA-Bytes umgewandelt zurück. |
| `void setColorPrimario(ColorPixel c)` | Setzt die Primärfarbe anhand einer RGBA-Farbe in Bytes. |
| `void registrarColorReciente(ColorPixel c)` | Verschiebt die Farbe an den Anfang der zuletzt verwendeten oder fügt sie dort ein, ohne Duplikate und mit höchstens 12 Einträgen. |

### [`GUI/EspaciosTrabajo/EditorSprites.cpp`](../../FunshiEngineGL/src/GUI/EspaciosTrabajo/EditorSprites.cpp)

#### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `std::string aMinusculas(std::string s)` | Gibt eine Kopie von `s` zurück, in der jedes ASCII-Zeichen in Kleinbuchstaben umgewandelt ist. |
| `std::string quitarExtensionPng(std::string nombre)` | Gibt den Namen ohne die Erweiterung `.png` (ohne Berücksichtigung der Groß-/Kleinschreibung) zurück; hat er sie nicht, wird er unverändert zurückgegeben. |
| `std::string carpetaSpritesProyecto()` | Gibt den Ordner `Sprites` unter dem festgelegten Asset-Stammverzeichnis zurück oder, falls keines festgelegt ist, unter dem aktuellen Verzeichnis. |
| `const char * nombreHerramienta(HerramientaSprite h)` | Gibt den sichtbaren Namen des Werkzeugs mit seinem Tastenkürzel zurück, zum Beispiel `Pincel (B)`. |
| `std::uint8_t floatAByte(float v)` | Wandelt eine Farbkomponente in [0, 1] in ein Byte in [0, 255] um, gerundet und begrenzt. |
| `bool esTemaOscuro()` | Gibt an, ob das aktive ImGui-Theme dunkel ist, indem die Luminanz der Textfarbe mit 0,5 verglichen wird. |
| `ImVec4 acentoConAlfa(float alfa)` | Gibt die Akzentfarbe des ImGui-Stils (`ImGuiCol_CheckMark`) mit der Deckkraft `alfa` zurück. |
| `ImVec4 colorConAlfa(const ImVec4 & base,float alfa)` | Gibt die Farbe `base` zurück, deren Alphakanal durch `alfa` ersetzt ist. |
| `void dibujarFondoAjedrez(ImDrawList * dl,const ImVec2 & minP,const ImVec2 & maxP,float celda)` | Zeichnet in `dl` einen Schachbretthintergrund mit der Seitenlänge `celda` im Rechteck `minP`-`maxP`, mit hellen oder dunklen Tönen je nach aktivem Theme des Editors. |

### [`GUI/EspaciosTrabajo/EspacioTrabajo.h`](../../FunshiEngineGL/src/GUI/EspaciosTrabajo/EspacioTrabajo.h)

#### `enum EspacioTrabajoEditor`

Aktiver Arbeitsbereich des Editors, der in der Werkzeugleiste ausgewählt wird: `Escena`, `Animaciones`, `Sprites` oder `Efectos`.

### [`GUI/EspaciosTrabajo/ExploradorSprites.h`](../../FunshiEngineGL/src/GUI/EspaciosTrabajo/ExploradorSprites.h)

#### `class ExploradorSprites`

Wiederverwendbarer modaler Dialog zum Durchsuchen der Asset-Ordner des Projekts mit Miniaturansichten und zur Auswahl eines Bildes (optional als Spritesheet mit Spalten und Zeilen) oder mehrerer einzelner Bilder. Dekodiert die Miniaturansichten im gemeinsamen Thread-Pool und lädt sie vom Render-Thread aus als Texturen hoch.

| Funktion | Beschreibung |
|---|---|
| `ExploradorSprites() = default` | Standardkonstruktor: Explorer geschlossen, ohne Ordner und ohne Miniaturansichten. |
| `~ExploradorSprites()` | Ruft `liberarMiniaturas` auf und zerstört die Miniaturtexturen. |
| `ExploradorSprites(const ExploradorSprites &) = delete` | Gelöschter Kopierkonstruktor: `ExploradorSprites` kann nicht kopiert werden. |
| `ExploradorSprites & operator =(const ExploradorSprites &) = delete` | Gelöschter Kopierzuweisungsoperator: `ExploradorSprites` kann nicht kopiert werden. |
| `void abrir(const std::string & raizAssets,const std::string & rutaRelativaInicial="",int columnasActual=1,int filasActual=1)` | Öffnet den Explorer unter `raizAssets`: Gibt es einen Anfangspfad, navigiert sie zu dessen Ordner und wählt ihn vor, andernfalls behält sie den zuletzt besuchten Ordner bei (begrenzt auf das Stammverzeichnis); übernimmt die aktuellen Spalten und Zeilen (Spritesheet, wenn eine davon größer als 1 ist) und listet den Ordner auf. |
| `bool dibujar(ExploradorSpritesDatos::Resultado & out)` | Lädt die dekodierten Miniaturen hoch und zeichnet das Modal mit Brotkrumen, Suche, Unterordnern, einem Raster auswählbarer Miniaturen und Sprite-Sheet-Optionen. Gibt in dem Bild `true` zurück, in dem der Benutzer bestätigt (Schaltfläche oder Doppelklick), und legt die Auswahl in `out` ab; beim Schließen werden die Miniaturen freigegeben. |
| `void liberarMiniaturas()` | Invalidiert laufende Dekodierungen durch Erhöhen der Generation, verwirft die bereits fertigen und zerstört im Render-Backend alle Miniaturtexturen. |
| `void reiniciarProyecto()` | Gibt die Miniaturen frei und setzt den gesamten Zustand (Wurzel, Ordner, Filter, Einträge, Auswahl und Sprite-Sheet-Optionen) auf seine Anfangswerte zurück. |
| `void recargarEntradas()` | Listet die Unterordner und Bilder des aktuellen Ordners unter Anwendung des Textfilters erneut auf. |
| `void drenarMiniaturasListas()` | Nimmt bis zu sechs dekodierte Miniaturen pro Bild entgegen, verwirft die aus früheren Generationen oder bereits geladene und erstellt ihre RGBA-Texturen mit Nearest-Filterung. |
| `Rendering::Backend::Handle obtenerMiniatura(const std::string & rutaAbsoluta)` | Gibt die Miniaturtextur des Bildes zurück, falls sie bereits existiert; andernfalls wird im gemeinsam genutzten Pool ihre Dekodierung mit `stbi_load` und die Verkleinerung auf 128 Pixel pro Seite in die Warteschlange gestellt, und bis dahin wird `kInvalidHandle` zurückgegeben. |

#### `struct ExploradorSprites::MiniaturaDecodificada`

Im Hintergrund dekodierte Miniaturansicht: Pfad, Generation, in der sie angefordert wurde, Abmessungen und RGBA-Pixel mit bis zu 128 Pixeln pro Seite.

#### `struct ExploradorSprites::EstadoMiniaturasAsync`

Mit den Dekodieraufgaben geteilter Zustand: mutex, Warteschlange fertiger Miniaturansichten und atomarer Generationszähler, der frühere Anforderungen invalidiert.

### [`GUI/EspaciosTrabajo/ExploradorSpritesDatos.h`](../../FunshiEngineGL/src/GUI/EspaciosTrabajo/ExploradorSpritesDatos.h)

#### `struct ExploradorSpritesDatos::Entrada`

Eintrag der Explorer-Auflistung: Name, Pfad relativ zum Asset-Stammverzeichnis (mit `/`), absoluter Pfad und ob es ein Ordner ist.

#### `struct ExploradorSpritesDatos::Resultado`

Im Explorer bestätigte Auswahl: ob sie bestätigt wurde, ob das Bild als Spritesheet mit seinen Spalten und Zeilen verwendet wird, und die ausgewählten relativen Pfade.

#### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `inline std::string aMinusculas(std::string texto)` | Gibt den in Kleinbuchstaben umgewandelten Text zurück. |
| `inline bool esImagenSprite(const std::string & ruta)` | Gibt `true` zurück, wenn die Erweiterung ohne Unterscheidung der Groß- und Kleinschreibung `.png`, `.jpg`, `.jpeg`, `.tga` oder `.bmp` ist. |
| `inline bool coincideFiltro(const std::string & nombre,const std::string & filtro)` | Gibt `true` zurück, wenn der Filter leer ist oder ohne Unterscheidung der Groß- und Kleinschreibung im Namen vorkommt. |
| `inline std::filesystem::path acotarACarpetaRaiz(const std::string & raizAssets,const std::string & carpeta)` | Gibt den kanonischen Ordner zurück, wenn er existiert und innerhalb von `raizAssets` liegt; existiert er nicht, ist er leer oder liegt er oberhalb des Stammverzeichnisses, gibt sie das Stammverzeichnis zurück. Bei leerem Stammverzeichnis gibt sie einen leeren Pfad zurück. |
| `inline std::vector<Entrada> listarCarpeta(const std::string & raizAssets,const std::string & carpetaActual,const std::string & filtro="")` | Listet den auf die Wurzel begrenzten aktuellen Ordner auf: zuerst die Unterordner und dann die Sprite-Bilder, jede Gruppe ohne Berücksichtigung der Groß-/Kleinschreibung nach Namen sortiert, wobei versteckte Elemente ausgelassen werden und der Filter angewendet wird. |
| `inline std::vector<std::string> partesMigas(const std::string & raizAssets,const std::string & carpetaActual)` | Gibt die Segmente des Pfads für die Navigations-Breadcrumbs zurück: den Namen der Wurzel (oder `Assets`), gefolgt von jedem Ordner bis zum aktuellen. |
| `inline std::string rutaDesdeMiga(const std::string & raizAssets,const std::vector<std::string> & partes,int indice)` | Gibt den absoluten Pfad des Ordners zurück, der dem Brotkrumen-Element `indice` entspricht (0 = die Wurzel). |
| `inline void aplicarSeleccionClick(std::vector<std::string> & seleccion,std::string & ancla,const std::vector<std::string> & ordenImagenes,const std::string & ruta,bool conCtrl,bool conShift)` | Wendet einen Klick auf ein Bild an: mit Umschalt und Anker wählt sie den Bereich zwischen beiden aus, mit Strg schaltet sie das Bild um, und ohne Modifikatoren macht sie es zur einzigen Auswahl; aktualisiert den Anker außer beim Bereich. |

## GUI/Estadisticas

Überlagerung mit Leistungsstatistiken über der Szenenansicht des Editors. Formatiert die gemittelten Zähler des Frames (Rendering, Schatten und Physik) und zeichnet sie mit ImGui.

### [`GUI/Estadisticas/OverlayEstadisticas.h`](../../FunshiEngineGL/src/GUI/Estadisticas/OverlayEstadisticas.h)

#### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `std::vector<std::string> lineas(const Rendering::EstadisticasCuadro & promedio)` | Gibt die lokalisierten Textzeilen des Statistikfelds auf Basis der gemittelten Zähler zurück: Frame-Zeit und FPS, Zeichnen (ms, Aufrufe, Dreiecke), gezeichnete und verworfene Objekte, Schatten (und wiederverwendete Maps, falls vorhanden), Physik (mit Warnung, wenn das Maximum an Teilschritten erreicht wurde) und sonstige Zeichenaufrufe. |
| `void dibujar(ImDrawList * lista,float x,float y,float ancho,float alto)` | Zeichnet in die `ImDrawList` einen halbtransparenten Kasten mit den Zeilen der globalen Durchschnittsstatistiken in der oberen linken Ecke des angegebenen Rechtecks, auf dieses beschnitten; tut nichts, wenn die Liste null ist oder das Rechteck eine Seitenlänge von weniger als 40 Pixeln hat. |

### [`GUI/Estadisticas/OverlayEstadisticas.cpp`](../../FunshiEngineGL/src/GUI/Estadisticas/OverlayEstadisticas.cpp)

#### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `std::string miles(unsigned long long n)` | Wandelt die Zahl in Text um und fügt ein Leerzeichen als Tausendertrennzeichen ein (zum Beispiel ergibt 1234567 "1 234 567"). |

## GUI/Estado

Panels und Hilfsfunktionen des Editors, die über den Zustand der Engine informieren: das Konsolen-Log mit der externen Toolchain, den Zustand der Skripte der Szene und die Diagnose sowie die Abfrage, ob ImGui Tastatur oder Maus erfasst. Enthält reine Logik (ohne ImGui) zum Formatieren von Fortschrittsbalken und Gruppieren von Logzeilen.

### [`GUI/Estado/BarraProgresoTexto.h`](../../FunshiEngineGL/src/GUI/Estado/BarraProgresoTexto.h)

#### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `inline int porcentaje(std::size_t hecha,std::size_t total)` | Berechnet den ganzzahligen Prozentsatz in `[0, 100]` von `hecha` bezogen auf `total`, wobei `hecha` auf `total` begrenzt wird. Gibt 0 zurück, wenn `total` 0 ist. |
| `inline std::string formatear(std::size_t hecha,std::size_t total,std::size_t ancho=10)` | Erstellt eine Textleiste von `ancho` Zeichen mit `#` proportional zum Prozentsatz von `hecha` an `total` und dem Rest als Leerzeichen. Gibt eine leere Zeichenkette zurück, wenn `total` 0 ist. |

### [`GUI/Estado/EstadoInterfazImGui.h`](../../FunshiEngineGL/src/GUI/Estado/EstadoInterfazImGui.h)

#### `class EstadoInterfazImGui`

Implementierung von `IEstadoInterfaz`, die den ImGui-Kontext abfragt, um zu erfahren, ob die Oberfläche Tastatur oder Maus erfasst. Ist die einzige Stelle der Engine, die diesen Zustand von ImGui liest; der Rest verwendet die abstrakte Schnittstelle.

| Funktion | Beschreibung |
|---|---|
| `bool capturaTeclado() const override` | Gibt `true` zurück, wenn ImGui die Tastatur anfordert (`WantCaptureKeyboard`) oder ein Menü oder Popup geöffnet ist. Gibt `false` zurück, wenn kein ImGui-Kontext existiert. |
| `bool capturaMouse() const override` | Gibt `true` zurück, wenn ImGui die Maus anfordert (`WantCaptureMouse`); gibt `false` zurück, wenn kein ImGui-Kontext existiert. |
| `std::string motivoCapturaTeclado() const override` | Gibt eine lesbare Beschreibung zurück, welches Widget die Tastatur hält, und delegiert dazu an `motivoDeCaptura`; ohne ImGui-Kontext wird "sin captura" zurückgegeben. |

### [`GUI/Estado/EstadoInterfazImGui.cpp`](../../FunshiEngineGL/src/GUI/Estado/EstadoInterfazImGui.cpp)

#### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `std::string motivoDeCaptura()` | Gibt einen Text zurück, der in Prioritätsreihenfolge angibt, was in ImGui die Tastatur hält: ein modales Popup (mit seinem Namen), ein beliebiges geöffnetes Menü oder Popup, ein Textfeld in Bearbeitung oder ein aktives Widget (mit dem Namen seines Fensters); trifft nichts davon zu, wird "sin captura" zurückgegeben. |

### [`GUI/Estado/LineasConsola.h`](../../FunshiEngineGL/src/GUI/Estado/LineasConsola.h)

#### `enum LineasConsola::Nivel`

Schweregrad einer Zeile des Konsolenprotokolls: `Info`, `Aviso` oder `Error`; ihr Ganzzahlwert dient als Index in den Filtern und Zählern pro Stufe.

#### `struct LineasConsola::Linea`

Zeile des Konsolenprotokolls: Stufe, formatierte Ortszeit (oder leer), Text in einer einzigen Zeile, erweitertes Detail, das bei ihrer Auswahl angezeigt wird, und Anzahl der gruppierten Wiederholungen.

#### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `inline std::vector<Linea> agrupar(const std::vector<Linea> & lineas)` | Fasst die Zeilen mit derselben Stufe und demselben Text zu einer einzigen zusammen und summiert ihre Wiederholungen. Jede Gruppe behält Position, Zeit und Detail ihres letzten Auftretens bei, sodass das Ergebnis die Eintreffreihenfolge beibehält. |
| `inline std::string unaLinea(std::string texto)` | Gibt den Text zurück, wobei Zeilenumbrüche, Wagenrückläufe und Tabulatoren durch Leerzeichen ersetzt sind. |
| `inline std::string horaLocal(const std::string & fechaUtc)` | Wandelt ein UTC-Datum im Format ISO 8601 (`AAAA-MM-DDTHH:MM:SS...`) in die lokale Uhrzeit des Rechners im Format `HH:MM:SS` um. Gibt eine leere Zeichenkette zurück, wenn das Datum nicht interpretiert oder umgewandelt werden kann. |

### [`GUI/Estado/StatusBarInterface.h`](../../FunshiEngineGL/src/GUI/Estado/StatusBarInterface.h)

#### `class StatusBarInterface`

Protokollpanel des Editors, abgeleitet von `GeneralUserInterface`, das im Tab „Protokoll“ der Konsole gezeichnet wird. Zeigt die externe Toolchain (C++-Compiler, javac, libjvm, Artefakt-Cache), den Zustand der Skripte der Szene und die Diagnosen an, mit Filtern nach Stufe, Suche, Kopieren in die Zwischenablage und Leeren mit wiederherstellbarer Sicherung der Logdatei.

| Funktion | Beschreibung |
|---|---|
| `const std::vector<LineasConsola::Linea> & obtenerLineasCacheadas()` | Gibt die gruppierten Zeilen des Protokolls zurück und baut sie nur dann mit `recogerLineas` neu auf, wenn sich die Diagnoserevision, der lokale Zustand oder die Sprache geändert hat, wenn eine Szene vorhanden ist und seit der letzten Aktualisierung 500 ms vergangen sind oder wenn das asynchrone Ergebnis der Toolchain eingetroffen ist (das unter seinem mutex übernommen wird). |
| `std::vector<LineasConsola::Linea> recogerLineas()` | Erstellt die Liste der Protokollzeilen: Toolchain-Daten (startet beim ersten Mal ihre asynchrone Abfrage in `MotorHilos` oder führt sie inline aus, wenn sie nicht in die Warteschlange gestellt werden kann), den Zustand jedes `Script` der Szene, die letzten 500 Diagnosen und die temporäre Meldung. Gruppiert Wiederholungen, aktualisiert die Zähler pro Stufe und gibt das Ergebnis zurück. |
| `void limpiarRegistro()` | Kopiert den aktuellen Inhalt der Diagnose-Logdatei in die Sicherungsdatei, leert das globale Register mit `limpiarTodo` und hebt die Auswahl der gewählten Zeile auf. |
| `void recuperarRegistro()` | Liest bis zu 10000 Ereignisse aus der Sicherungsdatei, fügt sie vor dem aktuellen Inhalt des Diagnoseregisters ein und leert die Sicherungsdatei. |
| `void revisarArchivoLog()` | Hat sich die Datei des Diagnoseregisters geändert, wird der Pfad der Sicherung neu berechnet (gleicher Name mit der Endung `.respaldo.jsonl`) und ermittelt, ob eine nicht leere Sicherung existiert. |
| `std::string textoRegistroVisible(bool soloElegida)` | Gibt als Klartext die Zeilen zurück, die die Stufen- und Suchfilter bestehen, mit der Uhrzeit in eckigen Klammern und dem Detail darunter; mit `soloElegida` wird nur die ausgewählte Zeile aufgenommen. |
| `explicit StatusBarInterface(bool stateGUI)` | Konstruiert das Panel mit dem Fensternamen `WindowNames::Status`, der anfänglichen Sichtbarkeit `stateGUI` und ohne Fensterflags. |
| `void bindScene(SceneRegistry * scene)` | Ordnet die Szene zu, deren Skripte im Protokoll aufgelistet werden; ändert sie sich, wird der Zeilen-Cache invalidiert. |
| `void setEditorEventBus(EditorEventBus * bus)` | Speichert den nicht besitzenden Zeiger auf den `EditorEventBus` des Editors. |
| `void setEstadoCompilacion(bool enCurso,const std::string & actual,std::size_t hecha,std::size_t total,const std::vector<ScriptRuntime::ResultadoCarga> & resultados,bool overlayProgreso,bool overlayResultado)` | Empfängt den Ladezustand der Skripte: Solange gültiger Fortschritt vorliegt, wird eine temporäre Meldung mit Balken und Prozentsatz erzeugt, und das aktuelle Skript, der Fortschritt und die Ergebnisse werden gespeichert, wobei der Cache invalidiert wird, falls sie sich geändert haben. Die Overlay-Parameter werden ignoriert. |
| `void mostrarMensaje(const std::string & mensaje)` | Zeigt `mensaje` 4 Sekunden lang als temporäre Zeile des Protokolls an. |
| `void dibujarBarraRegistro()` | Zeichnet die Steuerleiste des Protokolls: Schaltflächen Limpiar, Recuperar (nur wenn eine Sicherung vorhanden ist) und Copiar, die Filter nach Stufe mit ihrer Anzahl und Tooltip sowie das rechtsbündige Suchfeld. |
| `void contentGUI() override` | Zeichnet die gefilterten Protokollzeilen als Zeilen mit Stufensymbol, Uhrzeit, gekürztem Text und Wiederholungsabzeichen; erlaubt, eine Zeile auszuwählen, um ihre Details in einem auswählbaren Feld anzuzeigen, mit Strg+C oder Kontextmenü zu kopieren, und zeigt einen Hinweis an, wenn keine Meldungen oder Ergebnisse vorhanden sind. Es werden nur die Zeilen gezeichnet, die ins Fenster fallen, mit `ImGuiListClipper` in zwei Abschnitten gleicher Höhe; die ausgewählte Zeile, wegen ihres Details höher, wird separat dazwischen gezeichnet, und die Zeile mit geöffnetem Kontextmenü wird auch außerhalb des Fensters gezeichnet. |
| `void printGUI() override` | Zeichnet kein eigenes Fenster: zieht nur die Zeit der temporären Meldung ab und löscht sie nach Ablauf, wobei der Zeilencache invalidiert wird. |
| `std::size_t lineasDibujadas() const` | Gibt zurück, wie viele Protokollzeilen das letzte `contentGUI()` gezeichnet hat: die im Fenster, die ausgewählte und die mit geöffnetem Kontextmenü. |

#### `struct StatusBarInterface::EstadoToolchainAsync`

Zwischen `StatusBarInterface` und der `MotorHilos`-Aufgabe, die die externen Werkzeuge abfragt, geteilter Zustand: ein mutex, ein Flag `listo` und die ermittelten Daten `ScriptRuntime::EstadoHerramientas`.

### [`GUI/Estado/StatusBarInterface.cpp`](../../FunshiEngineGL/src/GUI/Estado/StatusBarInterface.cpp)

#### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `std::string conFormato(const char * formato,const std::string & valor)` | Wendet `snprintf` mit der Formatzeichenkette `formato` und `valor` als einzigem `%s`-Argument in einem Puffer von 1024 Zeichen an und gibt das Ergebnis zurück. |
| `Linea info(std::string texto)` | Erstellt eine `Linea` der Stufe `Info` mit dem angegebenen, in eine einzige Zeile umgewandelten Text. |
| `Nivel nivelDe(NivelDiagnostico nivel)` | Übersetzt ein `NivelDiagnostico` in die Stufe der Konsole: `Advertencia` wird zu `Aviso`, `Error` und `Critico` werden zu `Error` und der Rest zu `Info`. |
| `std::string claveLinea(const Linea & l)` | Gibt den Schlüssel zurück, der eine Protokollzeile identifiziert, bestehend aus ihrer numerischen Stufe und ihrem Text, getrennt durch das Zeichen `\x1f`; wird verwendet, um sich die ausgewählte Zeile zu merken. |
| `bool esClaveDe(const Linea & l,const std::string & clave)` | Gibt an, ob `clave` der Schlüssel der Zeile ist (den `claveLinea` liefert), ohne die Zeichenkette zu bilden. |

## GUI/Export

Spielexport-Oberfläche des Editors. Der modale Dialog `ExportDialog` sammelt die Konfiguration (Plattform Linux, Windows oder Android, Namen, Symbol, digitale Signatur und Android-Optionen), startet `GameExporter` in einem eigenen Thread-Pool und zeigt Fortschritt und Ergebnis anhand des Domänenzustands `EstadoExportacion` an.

### [`GUI/Export/ExportDialog.h`](../../FunshiEngineGL/src/GUI/Export/ExportDialog.h)

#### `class ExportDialog`

Modaler Dialog zum Exportieren eines Spiels. Hält die Formularfelder (Namen, Plattform, Symbol, Signatur, Android-Optionen und -Gerät), startet den Export mit `GameExporter` in einem eigenen `MotorHilos`, empfängt über durch einen mutex geschützte Warteschlangen die Meldungen, den Fortschritt und den Abschluss vom Export-Thread und delegiert den Prozesszustand an `EstadoExportacion`, wobei er sich darauf beschränkt, ihn zu zeichnen.

| Funktion | Beschreibung |
|---|---|
| `explicit ExportDialog(const std::string & proyectoActual="")` | Erzeugt den Dialog für das angegebene Projekt und füllt den Namen der ausführbaren Datei, den des Exports und das Android-Paket mit daraus abgeleiteten Werten. |
| `~ExportDialog()` | Zerstört zuerst den Exporter und wartet auf seinen Worker-Thread, bevor der Mutex und die Warteschlangen freigegeben werden. |
| `void render()` | Verarbeitet die Warteschlangen des Export-Threads und zeichnet das Modal mit der entsprechenden Ansicht (ohne Schließen-Schaltfläche während des Exports); beim Schließen wird `debeCerrarse` gesetzt. |
| `void setProyectoActual(const std::string & proyecto)` | Ändert das zu exportierende Projekt und wendet die daraus abgeleiteten Standardnamen erneut an. |
| `void seleccionarPlataformaAndroid(bool desplegarAlFinalizar=false)` | Wählt Android als Plattform aus, passt den Namen des Exports an, setzt den Debug-Modus ohne App Bundle, fragt im Hintergrund die adb-Geräte ab und plant, falls angefordert, die App nach Abschluss zu installieren und zu öffnen, sobald ein Gerät vorhanden ist. |
| `const std::string & proyecto() const` | Gibt den Namen des zu exportierenden Projekts zurück; leer, wenn keines vorhanden ist. |
| `const EstadoExportacion & estado() const` | Gibt den Zustand des Exports zurück (Phase, Ergebnis, Fortschritt und Meldung). |
| `void iniciarExportacion()` | Prüft die Vorbedingungen des Projekts, erstellt die Konfiguration von `GameExporter` mit den Formulardaten (einschließlich der Android-Optionen), validiert Symbol und Signatur und startet den Export in einem Pool mit einem Thread und Callbacks, die Meldungen in die Warteschlange stellen. Schlägt etwas fehl, wird der Fehler im Zustand ohne Export hinterlegt. |
| `Vista vista() const` | Gibt die Ansicht zurück, die der aktuellen Phase des Exportzustands entspricht. |
| `bool debeCerrarse() const` | Gibt `true` zurück, wenn der Dialog geschlossen wurde; sein Besitzer sollte dies nach `render` abfragen und ihn erst dann zerstören. |
| `void aplicarValoresPorDefectoProyecto()` | Ist ein Projekt vorhanden, füllt sie den Namen der ausführbaren Datei mit dem des Projekts, den des Exports mit dem Suffix `Export` und das Android-Paket als `com.funshi.<nombre>`. |
| `void refrescarDispositivosAndroid()` | Stellt im gemeinsam genutzten Pool eine Abfrage der adb-Geräte im Status `device` in die Warteschlange, sofern nicht bereits eine läuft; das Ergebnis wird in `procesarColas` abgeholt. |
| `void encolarLog(const std::string & msg)` | Reiht unter dem mutex eine Protokollnachricht ein; wird aus dem Export-Thread aufgerufen. |
| `void encolarProgreso(float p,const std::string & etapa)` | Reiht unter dem mutex einen Fortschrittsschritt mit seiner Etappe ein; wird aus dem Export-Thread aufgerufen. |
| `void encolarFinalizado(bool exito,const std::string & msg)` | Reiht unter dem mutex die Abschlussmeldung mit ihrem Ergebnis und ihrer Nachricht ein; wird aus dem Export-Thread aufgerufen. |
| `void procesarColas()` | Übernimmt im Oberflächen-Thread die adb-Geräteliste, sofern sie eingetroffen ist, und überträgt die in die Warteschlange gestellten Meldungen, Fortschritte und Abschlussbenachrichtigungen in den `EstadoExportacion`. |
| `void renderFormulario()` | Zeichnet das Formular: Projekt, Namen, Plattform und Symbol, digitale Signatur je nach Plattform (Authenticode, Android-Keystore oder GPG), Android-Optionen mit Geräteauswahl und Abhängigkeitsstatus, den Vorbedingungsfehler und die Schaltflächen Exportieren, Exportieren und ausführen sowie Abbrechen. |
| `void renderProgreso()` | Zeichnet die Fortschrittsansicht: Name des Exports, drehende Anzeige mit der Phase, Fortschrittsbalken, Log und Schließen-Schaltfläche, die während des Exports deaktiviert ist. |
| `void renderResultado()` | Zeichnet das Ergebnis mit seiner kopierbaren Meldung; bei einem erfolgreichen Android-Export mit APK wird angeboten, es auf dem Gerät zu installieren und auszuführen, und das Ergebnis der Bereitstellung angezeigt. Ermöglicht einen erneuten Export oder das Schließen. |
| `void renderSpinner(float radius=16.0f,float thickness=3.0f)` | Zeichnet einen animierten Dreiviertelkreisbogen als Aktivitätsanzeige und reserviert dessen Platz im Layout. |

#### `enum ExportDialog::Vista`

Ansicht, die den Dialog je nach Exportphase anzeigt: `Formulario` (Konfiguration), `Progreso` (laufender Export) oder `Resultado` (mit Erfolg oder Fehler abgeschlossen).

#### `struct ExportDialog::LogMsg`

Vom Export-Thread in die Warteschlange gestellte Protokollmeldung.

#### `struct ExportDialog::ProgresoMsg`

Vom Export-Thread in die Warteschlange gestellter Fortschritt: Fortschrittsanteil und Name der Etappe.

#### `struct ExportDialog::FinalizadoMsg`

Vom Export-Thread in die Warteschlange gestellte Abschlussbenachrichtigung: ob erfolgreich abgeschlossen wurde, und die abschließende Meldung.

#### `struct ExportDialog::EstadoAdbAsync`

Gemeinsamer Zustand der asynchronen Abfrage von adb-Geräten: mutex, ob eine Abfrage läuft, ob ein Ergebnis bereitsteht, und die gefundenen Geräte.

### [`GUI/Export/ExportDialog.cpp`](../../FunshiEngineGL/src/GUI/Export/ExportDialog.cpp)

#### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `std::string slugPaqueteAndroid(const std::string & nombre)` | Gibt den Namen in Kleinbuchstaben mit ausschließlich alphanumerischen Zeichen zurück, um einen Android-Paketnamen zu bilden; stellt `juego` voran, wenn er leer bleibt oder mit einer Ziffer beginnt. |

### [`GUI/Export/ExportDialogVistas.cpp`](../../FunshiEngineGL/src/GUI/Export/ExportDialogVistas.cpp)

#### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `void campoRutaSistema(const char * label,const char * id,char * buffer,std::size_t tamano,const char * pista,bool conQuitar)` | Zeichnet ein beschriftetes Pfadfeld mit einer Schaltfläche Durchsuchen, die die Dateiauswahl des Systems öffnet und den gewählten Pfad in den buffer kopiert, und optional eine Schaltfläche Entfernen, die ihn leert. |

## GUI/FileManagerGUI

Panels des Datei-Explorers des Projekts. `TreeFilesInterface` zeigt den Ordnerbaum und `ContentFolderInterface` die Einträge des ausgewählten Ordners als Karten an; sie teilen die Auswahl von `FileManager` und Hilfsfunktionen zum Erstellen, Umbenennen, Verschieben, Kopieren und Importieren von Elementen sowie zum Veröffentlichen ihrer Verschiebungen auf dem Ereignisbus des Editors.

### [`GUI/FileManagerGUI/CarpetaPadre.h`](../../FunshiEngineGL/src/GUI/FileManagerGUI/CarpetaPadre.h)

#### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `inline std::string rutaCarpetaPadre(const std::string & pathRoot,const std::string & pathName,const std::string & nombreRaiz)` | Gibt den Pfad des übergeordneten Ordners des sichtbaren Ordners (`pathRoot`) zurück oder eine leere Zeichenkette, wenn der sichtbare Ordner die Projektwurzel ist oder Daten fehlen; wird von der Schaltfläche zum Wechseln in die übergeordnete Ebene im Inhaltspanel verwendet. |

### [`GUI/FileManagerGUI/ContentFolderInterface.h`](../../FunshiEngineGL/src/GUI/FileManagerGUI/ContentFolderInterface.h)

#### `class ContentFolderInterface`

Inhaltspanel des Datei-Explorers, abgeleitet von `GeneralUserInterface`. Zeigt die Einträge des ausgewählten Ordners als Karten an (mit Cache nach Änderungsdatum des Verzeichnisses), mit Brotkrumenleiste, Suche und Größe, und ermöglicht das Erstellen von Ordnern, Dateien und Skripten, Umbenennen, Löschen, Ziehen zum Verschieben oder Kopieren, Importieren aus dem System und Öffnen von Dateien im jeweils passenden Editor.

| Funktion | Beschreibung |
|---|---|
| `std::string crearNuevoElemento()` | Erstellt das angeforderte Element im sichtbaren Ordner: einen Ordner mit `CrearCarpeta` oder eine Datei mit dem angegebenen Namen; handelt es sich um ein Skript, wird die Spracherweiterung (`.cpp`, `.java`, `.rs`, `.kt`) angehängt und es mit der Komponentenvorlage von `FileManager` gefüllt. Gibt eine leere Zeichenkette zurück, wenn es erstellt wurde, andernfalls den Fehlergrund. |
| `void dibujarBarra(FileSelection * sel)` | Zeichnet die Leiste des Panels: Schaltfläche zum Wechseln in den Elternordner (im Stammverzeichnis deaktiviert), Brotkrumen des projektrelativen Pfads, die beim Anklicken navigieren, Suchfeld und Schieberegler für die Kartengröße. |
| `void irACarpeta(FileSelection * sel,const std::string & ruta)` | Navigiert zum Ordner von `ruta`: legt ihn als sichtbaren Pfad fest, setzt den aktuellen Ordner zurück, damit der Baum ihn erneut auflöst, erhöht den Änderungszähler und invalidiert den Cache. |
| `void recorrer(const std::string & path)` | Zeichnet die Karten des Ordners `path`, wobei das Verzeichnis nur dann erneut aufgelistet wird, wenn sich der Pfad oder sein Änderungsdatum geändert hat. Jede Karte erlaubt Auswählen, Öffnen per Doppelklick (Ordner, Animationen, Sprites, Text im Editor der Engine, konfigurierte oder System-Anwendung), ein Kontextmenü zum Öffnen, Umbenennen und Löschen sowie Drag & Drop zum Verschieben oder, mit Strg, Kopieren. |
| `void importarRutas(const std::vector<std::string> & rutas,const std::string & destino)` | Kopiert die übergebenen Pfade mit `ImportarArchivos::pegar` in den Ordner `destino`, invalidiert den Cache, erhöht den Zähler, wenn Ordner kopiert wurden, und zeigt in der Statusleiste die importierte Anzahl oder den ersten Fehler an. |
| `void atenderPegadoDelSistema(const std::string & destino)` | Hat das Fenster den Fokus, ist kein Textfeld aktiv und wird Strg+V gedrückt, importiert sie die Dateien der System-Zwischenablage nach `destino`; zeigt einen Hinweis in der Statusleiste, wenn kein Zwischenablagedienst vorhanden ist, dieser nicht verfügbar ist oder keine Dateien enthält. |
| `void invalidarCache()` | Invalidiert den Eintrags-Cache, um im nächsten Frame eine neue Auflistung des Verzeichnisses zu erzwingen. |
| `ContentFolderInterface(bool stateGUI,FileManager * fileManager)` | Konstruktor: registriert das Fenster unter dem Namen `WindowNames::ShowFolder`, seine anfängliche Sichtbarkeit und den `FileManager`, der Baum und Auswahl bereitstellt. |
| `void setIconosGUI(IconosGUI * iconosG)` | Weist den Symbol-Provider zu, der in Karten und Menüs verwendet wird. |
| `void setEditorEventBus(EditorEventBus * bus)` | Weist den Ereignisbus des Editors zu, auf dem Dateiöffnungen und Verschiebungen veröffentlicht werden. |
| `void setStatusBar(StatusBarInterface * barra)` | Weist die Statusleiste zu, in der die Import- und Zwischenablagemeldungen angezeigt werden. |
| `void setConsultaArchivoAbierto(std::function<int (const std::string &)> consulta)` | Weist die Funktion zu, die für einen Pfad angibt, ob die Datei in einem anderen Panel geöffnet ist, um ihre Karte zu markieren. |
| `void initGUI() override` | Öffnet das Fenster und zeichnet seine Menüs und Modals: Kontextmenü zum Erstellen von Skript, Ordner oder Datei und zum Kopieren vorhandener Ordner oder Dateien, Modal für den Namen des neuen Elements, Umbenennungs-Modal, Modal für eine externe Anwendung nach Dateierweiterung, Auswahl des Skripttyps und Bestätigungs-Modals zum Löschen von Dateien und Ordnern. |
| `void contentGUI() override` | Führt die bestätigten Löschungen aus (und navigiert zum Elternordner, wenn der sichtbare gelöscht wird), importiert die aus dem System abgelegten Dateien, verarbeitet Strg+V, zeichnet die Leiste und das Raster und aktiviert eine Ablagezone für Elemente auf dem leeren Bereich. Ein Linksklick ins Leere löscht die Auswahl, ein Rechtsklick öffnet das Erstellungsmenü. |
| `void endGUI() override` | Schließt das ImGui-Fenster und stellt den Stil wieder her. |
| `void printGUI() override` | Aktualisiert den Baum von `FileManager`, wenn sich der Zähler geändert hat oder externe Änderungen vorlagen, und zeichnet das Fenster in jedem Frame, damit es seine Position im Dock behält; der Inhalt wird gezeichnet, wenn es sichtbar ist oder ein Ordner ausgewählt ist. |

### [`GUI/FileManagerGUI/ContentFolderInterface.cpp`](../../FunshiEngineGL/src/GUI/FileManagerGUI/ContentFolderInterface.cpp)

#### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `std::string tipoLegible(const FileManager::EntradaDirectorio & entrada)` | Gibt den lesbaren Typ eines Explorer-Eintrags zur Anzeige auf seiner Karte zurück: Ordner, Material, Prefab, 3D-Modell, Bild, Audio, Tileset, Partikel, Animation, HTML-Oberfläche, C++-/Java-/Rust-/Kotlin-Skript oder Projekt, oder die Endung in Großbuchstaben, wenn der Typ nicht erkannt wird. |

### [`GUI/FileManagerGUI/CrearCarpeta.h`](../../FunshiEngineGL/src/GUI/FileManagerGUI/CrearCarpeta.h)

#### `struct CrearCarpeta::Resultado`

Ergebnis der Erstellung eines Ordners: ob er erstellt wurde und, falls nicht, der Grund, der dem Benutzer angezeigt wird.

#### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `inline bool nombreValido(const std::string & nombre)` | Gibt `true` zurück, wenn der Name nicht leer ist, weder `.` noch `..` ist und weder `/` noch `\` enthält. |
| `inline Resultado crear(FileManager * fileManager,const std::string & rutaPadre,const std::string & nombre)` | Erstellt den Ordner `nombre` innerhalb von `rutaPadre` mit `FileManager::crearCarpeta` und erhöht den Änderungszähler der Auswahl. Gibt ein `Resultado` mit dem Grund zurück, wenn kein Projekt vorhanden ist, der Name leer ist, Trennzeichen enthält, bereits ein Element mit diesem Namen existiert oder das Dateisystem die Erstellung ablehnt. |

### [`GUI/FileManagerGUI/ImportarArchivos.h`](../../FunshiEngineGL/src/GUI/FileManagerGUI/ImportarArchivos.h)

#### `struct ImportarArchivos::Resultado`

Ergebnis des Imports von Dateien oder Ordnern: Anzahl der kopierten Elemente, wie viele davon Ordner waren, endgültiger Pfad jeder Kopie und Grund für jede Quelle, die nicht kopiert werden konnte.

#### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `inline Resultado pegar(FileManager * fileManager,const std::string & destino,const std::vector<std::string> & rutas)` | Kopiert jeden Quellpfad mit einem von `FileManager::nombreUnico` erzeugten freien Namen nach `destino`, je nach Fall als Ordner oder Datei. Gibt das `Resultado` mit den durchgeführten Kopien und den Fehlern zurück. |

### [`GUI/FileManagerGUI/MigasRuta.h`](../../FunshiEngineGL/src/GUI/FileManagerGUI/MigasRuta.h)

#### `struct MigasRuta::Parte`

Segment der Brotkrumenleiste: sichtbarer Name und bis zu diesem Segment kumulierter absoluter Pfad.

#### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `inline std::string sinSeparadorFinal(std::string ruta)` | Gibt den Pfad ohne abschließende Trennzeichen zurück, wobei mindestens ein Zeichen erhalten bleibt. |
| `inline std::vector<Parte> partes(const std::string & raiz,const std::string & nombreRaiz,const std::string & actual)` | Teilt den Pfad `actual` ab der Projektwurzel in Breadcrumb-Segmente, mit `nombreRaiz` als erstem Segment; liegt der Pfad nicht innerhalb der Wurzel, wird ein einziges Segment mit seiner letzten Komponente zurückgegeben. |

### [`GUI/FileManagerGUI/RenombrarElemento.h`](../../FunshiEngineGL/src/GUI/FileManagerGUI/RenombrarElemento.h)

#### `struct RenombrarElemento::Resultado`

Ergebnis des Umbenennungs-Modals: ob bestätigt wurde, der Pfad des Elements, der neue Name und ob es ein Ordner ist.

#### `class RenombrarElemento::Modal`

Vom Baum und vom Inhaltspanel gemeinsam genutztes Umbenennungs-Modal: speichert den Pfad des Elements, ob es ein Ordner ist, und den bearbeiteten Text und gibt den bestätigten Namen nur im Frame der Bestätigung zurück.

| Funktion | Beschreibung |
|---|---|
| `void solicitar(const std::string & rutaCompleta,bool esCarpeta,const std::string & nombreActual)` | Registriert das umzubenennende Element und lädt den aktuellen Namen vor; das Modal öffnet sich beim nächsten Aufruf von `dibujar`. |
| `bool activo() const` | Gibt `true` zurück, wenn ein registriertes Element auf das Umbenennen wartet. |
| `Resultado dibujar()` | Zeichnet das Umbenennen-Modal, wenn ein Element registriert ist: Feld mit dem ausgewählten Namen und den Schaltflächen Renombrar (oder Enter) und Cancelar (oder Escape). Gibt nur in dem Bild ein bestätigtes `Resultado` zurück, in dem bestätigt wird; wurde das Modal auf anderem Weg geschlossen, wird die Anforderung verworfen. |

#### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `inline std::string rutaConNombreNuevo(const std::string & ruta,const std::string & nombreNuevo)` | Gibt den Pfad zurück, dessen letzte Komponente durch `nombreNuevo` ersetzt ist. |
| `inline void publicarReubicacion(EditorEventBus * bus,const std::string & rutaAnterior,const std::string & rutaNueva)` | Veröffentlicht im Bus ein Ereignis `ArchivosReubicados` mit dem vorherigen und dem neuen Pfad; bewirkt nichts, wenn der Bus null ist. |
| `inline bool ejecutar(FileManager * fileManager,EditorEventBus * bus,const std::string & ruta,const std::string & nombreNuevo)` | Benennt das Element unter `ruta` mit `FileManager::renombrar` in `nombreNuevo` um und veröffentlicht die Verschiebung im Bus. Gibt `false` zurück, wenn der Name leer ist, den Pfad nicht ändert oder das Umbenennen fehlschlägt. |

### [`GUI/FileManagerGUI/RevisionFiltroArbol.h`](../../FunshiEngineGL/src/GUI/FileManagerGUI/RevisionFiltroArbol.h)

#### `class RevisionFiltroArbol`

Entscheidet, wann das Panel des Dateibaums die Ordner erneut für die Elementanzahl, die Unterordner und den Suchfilter durchläuft: wenn der Baum neu gescannt wurde, wenn es ein anderer Baum ist, wenn sich der Text geändert hat oder wenn das Panel im vorherigen Frame nicht gezeichnet wurde.

| Funktion | Beschreibung |
|---|---|
| `void invalidar() noexcept` | Markiert, dass sich der Baum geändert hat: Die nächste Abfrage verlangt eine Neuberechnung. |
| `bool necesitaRecalcular(const void * arbol,const char * filtro,int cuadro)` | Gibt `true` zurück, wenn im Frame `cuadro` mit diesem Baum und diesem Filter neu berechnet werden muss (ein Null-Filter zählt als leer), und merkt sich das Verwendete für die nächste Abfrage. |

### [`GUI/FileManagerGUI/SoltarEnCarpeta.h`](../../FunshiEngineGL/src/GUI/FileManagerGUI/SoltarEnCarpeta.h)

#### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `inline bool ctrlOCmd()` | Gibt `true` zurück, wenn Strg oder die Super-Taste (Cmd) gedrückt ist. |
| `inline bool soltarEnCarpeta(FileManager * fileManager,EditorEventBus * eventoArchivos,const std::string & origen,const std::string & destFolder,bool copiar,std::string * origenCarpetaOut=nullptr)` | Verschiebt oder kopiert (je nach `copiar`) das Element `origen` in `destFolder`. Bei einer Verschiebung wird `ArchivosReubicados` veröffentlicht; bei Erfolg wird der Änderungszähler erhöht und in `origenCarpetaOut` der Quellordner zurückgegeben. Gibt `false` zurück, wenn Daten fehlen, das Ziel derselbe Ordner ist oder der Vorgang fehlschlägt. |

### [`GUI/FileManagerGUI/TreeFilesInterface.h`](../../FunshiEngineGL/src/GUI/FileManagerGUI/TreeFilesInterface.h)

#### `class TreeFilesInterface`

Baumpanel des Datei-Explorers, abgeleitet von `GeneralUserInterface`. Zeigt die Ordner des Projekts als Baum mit Suchfilter und Elementanzahl an, speichert den Aufklappzustand pro Pfad und ermöglicht das Erstellen, Umbenennen, Löschen und Ziehen von Ordnern; synchronisiert den ausgewählten Ordner über `FileSelection` mit dem Inhaltspanel.

| Funktion | Beschreibung |
|---|---|
| `TreeFilesInterface(bool stateGUI,FileManager * fileManager)` | Konstruktor: registriert das Fenster unter dem Namen `WindowNames::BrowseFile`, übernimmt den Baum von `FileManager` und lässt den Stammordner aufgeklappt. |
| `TreeFilesInterface(const TreeFilesInterface &) = delete` | Gelöschter Kopierkonstruktor: `TreeFilesInterface` kann nicht kopiert werden. |
| `TreeFilesInterface & operator =(const TreeFilesInterface &) = delete` | Gelöschter Kopierzuweisungsoperator: `TreeFilesInterface` kann nicht zugewiesen werden. |
| `void setIconosGUI(IconosGUI * iconosG)` | Weist den Symbol-Provider zu, der in Zeilen und Menüs verwendet wird. |
| `void setEditorEventBus(EditorEventBus * bus)` | Weist den Ereignisbus des Editors zu, auf dem Dateiverschiebungen veröffentlicht werden. |
| `void initGUI() override` | Öffnet das Fenster und zeichnet seine Modals: Bestätigung zum Löschen eines Ordners (aufgelöst gegen den aktuellen Baum), Erstellen eines neuen Ordners und Umbenennen, das den sichtbaren Pfad und die aufgeklappten Pfade aktualisiert und einen neuen Scan anfordert. |
| `void contentGUI() override` | Aktualisiert den Baum, wenn sich der Zähler geändert hat oder externe Änderungen vorlagen, wendet die angeforderte Navigation an, zeichnet die Leiste mit Erstellen-Schaltfläche und Suche sowie die Box des Stammordners mit seinem Zeilenbaum und führt am Ende die verzögerte Löschung aus, wobei zuvor die Auswahl aufgehoben wird, falls sie im gelöschten Zweig lag. |
| `void endGUI() override` | Schließt das ImGui-Fenster und stellt den Stil wieder her. |
| `void printGUI() override` | Zeichnet das Fenster in jedem Frame, damit es seine Position im Dock behält, und seinen Inhalt nur, wenn es sichtbar ist. |
| `void refrescarArbol()` | Scannt den Baum von `FileManager` erneut, übernimmt den neuen Baum, verwirft das eingereihte Löschen, merkt sich den bereits verarbeiteten Änderungszähler und markiert den Filter zur Neuberechnung. |
| `void aplicarNavegacionPendiente()` | Wendet die in der Auswahl angeforderte Navigation an: löst den Pfad gegen den aktuellen Baum auf, setzt ihn als aktuellen und sichtbaren Ordner und klappt alle seine Elternordner auf. |
| `TreeIG::RowResult drawFolderRow(File * element,bool wasOpen)` | Zeichnet die Zeile eines Ordners: Auswahlhintergrund, Pfeil, wenn er Unterordner hat (beim Filtern zwangsweise geöffnet), Symbol, Name und Anzahl der Elemente. Ein Klick wählt ihn aus, er kann als Quelle gezogen werden und nimmt abgelegte Elemente auf. Gibt zurück, ob der Knoten geöffnet blieb und ob er umgeschaltet wurde. |
| `void prepararFiltro()` | Wenn sich der Baum oder der Suchtext geändert hat oder das Panel im vorherigen Frame nicht gezeichnet wurde, durchläuft es den Baum und berechnet für jeden Ordner die Anzahl der Kinder und ob er Unterordner hat; bei aktivem Filter markiert es die passenden Ordner und ihre Eltern als sichtbar und zeigt an, wenn es keine Treffer gibt. Hat sich nichts geändert, behält es das Berechnete bei. |
| `void menuCarpeta(Carpeta * carpeta)` | Zeichnet das Kontextmenü eines Ordners mit Optionen zum Umbenennen und Löschen (außer bei der Wurzel) und zum Erstellen eines Unterordners. |
| `void destinoSoltar(Carpeta * carpeta)` | Macht das letzte Element zum Ablageziel: zeigt beim Überfahren mit einem gezogenen Pfad einen Hinweis an und verschiebt beim Ablegen das Element mit `soltarEnCarpeta` in den Ordner. |
| `void dibujarMenuCrear()` | Zeichnet das Menü der Erstellen-Schaltfläche für den ausgewählten Ordner (oder das Stammverzeichnis): neuer Ordner oder neues Skript; das Skript wird beim Inhaltspanel angefordert, das in den Vordergrund geholt wird. |
| `std::string etiquetaCarpeta(Carpeta * carpeta) const` | Gibt den anzuzeigenden Namen eines Ordners zurück: den sichtbaren Namen des Projektstammverzeichnisses, wenn es die Wurzel ist, andernfalls seinen Ordnernamen. |

### [`GUI/FileManagerGUI/TreeFilesInterface.cpp`](../../FunshiEngineGL/src/GUI/FileManagerGUI/TreeFilesInterface.cpp)

#### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `std::string rutaDe(Carpeta * c)` | Gibt den vollständigen Pfad eines Ordners des Baums zurück (`pathRoot` + Trennzeichen + `pathName`). |
| `std::string rutaDeElemento(File * elemento)` | Gibt den vollständigen Pfad eines Elements des Dateibaums zurück. |
| `void limpiarYLiberarSubarbol(ArbolEnlazado<File * > * arbol,Position<File * > * p,std::set<std::string> & openPaths)` | Durchläuft den Teilbaum ab `p`, entfernt seine Pfade aus `openPaths`, löscht die Knoten des Baums in Postorder und gibt jede `File` frei. |
| `void trasladarPrefijoEnPaths(std::set<std::string> & paths,const std::string & prefixViejo,const std::string & prefixNuevo)` | Ersetzt in der Pfadmenge das Präfix `prefixViejo` durch `prefixNuevo` in jedem Pfad, der darunter liegt. |
| `bool estaEnSubarbol(ArbolEnlazado<File * > * arbol,Carpeta * carpeta,Carpeta * objetivo)` | Gibt `true` zurück, wenn `carpeta` `objetivo` oder einer seiner Nachkommen im Baum ist, wobei die Eltern aufwärts durchlaufen werden. |

## GUI/MenusGUI

Implementiert das Startmenü des Editors nach einem Model-View-Presenter-Schema: `MenuModel` speichert Zustand und Konfiguration, ohne von ImGui abzuhängen, `MenuView` zeichnet die Bildschirme Hauptmenü, Optionen und Projekt konfigurieren, und `StartMenuPresenter` teilt dem Rest der Engine mit, ob das Menü geöffnet ist oder geschlossen werden muss. `MenuGUI` ist die Fassade, die die drei Teile zusammensetzt, die Projektliste von der Festplatte aktualisiert und jede Konfigurationsänderung auf dem `EditorEventBus` veröffentlicht.

### [`GUI/MenusGUI/MenuGUI.h`](../../FunshiEngineGL/src/GUI/MenusGUI/MenuGUI.h)

#### `class MenuGUI`

Fassade des Startmenüs: besitzt das `MenuModel`, den `StartMenuPresenter` und die `MenuView` und stellt die Schnittstelle bereit, die die Hauptschleife verwendet (Schließen abfragen oder anfordern, rendern, Konfiguration lesen und schreiben sowie Projektanforderungen). Übersetzt jede Änderung des Modells in ein Ereignis des `EditorEventBus` und hält einen auf Änderungsdaten basierenden Cache der Projektliste und ihrer Dimensionen.

| Funktion | Beschreibung |
|---|---|
| `MenuGUI(GLFWwindow * window)` | Konstruiert das Modell, den Presenter und die Ansicht (die das GLFW-Fenster für die Schaltfläche Beenden erhält) und abonniert die Fassade für die Änderungen des Modells, um sie mit `publicarCambio` zu veröffentlichen. |
| `bool ConsultarMenu() const` | Gibt `true` zurück, wenn das Menü sichtbar ist, gemäß `StartMenuPresenter::MenuEstaActivo`. |
| `void SetMenuActivo(bool abierto)` | Öffnet das Menü in der Hauptansicht, wenn `abierto` `true` ist; ist es `false` und das Menü sichtbar, schließt sie es, indem sie das Modell in die Ansicht `Ninguna` versetzt. |
| `void Renderizar()` | Zeichnet den aktiven Bildschirm des Menüs durch Delegation an `MenuView::printGUI`, das nichts zeichnet, wenn das Menü nicht sichtbar ist. |
| `bool ConsultarCierre()` | Gibt pro ausstehender Schließanforderung genau einmal `true` zurück (verbraucht von `StartMenuPresenter::DebeCerrar`, das außerdem das Menü ausblendet). |
| `void PedirCierre()` | Registriert im Presenter eine Schließanforderung für das Menü, die mit `ConsultarCierre` verbraucht wird. |
| `float getSensibilidadCamara() const` | Gibt die im Modell gespeicherte Empfindlichkeit der Kameradrehung mit der Maus zurück. |
| `void setSensibilidadCamara(float sensibilidad)` | Weist im Modell die Empfindlichkeit der Kameradrehung zu; ist der Wert positiv, wird `SensibilidadCambio` auf dem Bus veröffentlicht. |
| `float getSensibilidadMovimientoCamara() const` | Gibt den Multiplikator der Bewegungsgeschwindigkeit (WASD) der Editor-Kamera zurück. |
| `void setSensibilidadMovimientoCamara(float sensibilidad)` | Weist im Modell den Bewegungsmultiplikator der Kamera zu; ist er positiv, wird `SensibilidadMovimientoCambio` veröffentlicht. |
| `float getVolumenMaestro() const` | Gibt die Master-Lautstärke der Soundeffekte zurück (0 bis 1). |
| `void setVolumenMaestro(float volumen)` | Weist im Modell die Master-Lautstärke zu; liegt sie in [0, 1], wird `VolumenCambio` veröffentlicht. |
| `float getEscalaInterfaz() const` | Gibt die Skalierung der Oberfläche zurück (0 bedeutet automatisch gemäß dem Monitor). |
| `void setEscalaInterfaz(float escala)` | Weist im Modell die Oberflächenskalierung zu; ist sie 0 oder liegt sie zwischen 0.5 und 4, wird `EscalaInterfazCambio` veröffentlicht. |
| `const Apariencia & getApariencia() const` | Gibt das im Modell gespeicherte Erscheinungsprofil des Editors zurück. |
| `void setApariencia(const Apariencia & valor)` | Weist im Modell das Erscheinungsbildprofil zu; weicht es vom aktuellen ab, wird `AparienciaCambio` veröffentlicht. |
| `const MapaAtajosEditor & getAtajosEditor() const` | Gibt die Tastenkürzel-Zuordnung des globalen 3D-Profils zurück. |
| `void setAtajosEditor(const MapaAtajosEditor & valor)` | Ersetzt die Tastenkürzelzuordnung des globalen 3D-Profils; ändert sie sich, wird `AtajosEditorCambio` veröffentlicht. |
| `const GestorPerfilesAtajosEditor & getPerfilesAtajos() const` | Gibt den vollständigen Manager der Tastenkürzel-Profile des Editors zurück. |
| `void setPerfilesAtajos(const GestorPerfilesAtajosEditor & valor)` | Ersetzt den Tastenkürzelprofil-Manager; ändert er sich, wird `AtajosEditorCambio` veröffentlicht. |
| `void reiniciarConfiguracion()` | Setzt im Modell Sprache, Empfindlichkeiten, Lautstärke, Skalierung, Erscheinungsbild und Tastenkürzel auf ihre Standardwerte zurück, was `ReiniciarConfiguracion` veröffentlicht. |
| `const std::string & getNombreProyecto() const` | Gibt den Namen des im Menü ausgewählten Projekts zurück. |
| `void setNombreProyecto(const std::string & nombre)` | Weist im Modell den Namen des ausgewählten Projekts zu. |
| `const std::string & getProyectoARenombrar() const` | Gibt den ursprünglichen Namen des Projekts mit ausstehender Umbenennung zurück oder eine leere Zeichenkette, wenn keines vorhanden ist. |
| `void setProyectoARenombrar(const std::string & nombre)` | Registriert im Modell den ursprünglichen Namen des umzubenennenden Projekts. |
| `void limpiarProyectoARenombrar()` | Verwirft die wartende Umbenennungsanforderung. |
| `const std::string & getProyectoAEliminar() const` | Gibt den Namen des Projekts mit ausstehender Löschung zurück oder eine leere Zeichenkette, wenn keines vorhanden ist. |
| `void setProyectoAEliminar(const std::string & nombre)` | Registriert im Modell das Projekt, dessen Löschung bestätigt wurde. |
| `void limpiarProyectoAEliminar()` | Verwirft die wartende Löschanforderung. |
| `const std::string & getProyectoADesvincular() const` | Gibt den Namen des Projekts zurück, das auf die Entfernung aus der Registry wartet, oder eine leere Zeichenkette, wenn keines vorhanden ist. |
| `void setProyectoADesvincular(const std::string & nombre)` | Registriert im Modell das Projekt, das aus der Registry entfernt werden soll, ohne seine Dateien zu löschen. |
| `void limpiarProyectoADesvincular()` | Verwirft die wartende Anforderung zum Aufheben der Verknüpfung. |
| `const MenuModel::PedidoImportar & getImportacion() const` | Gibt die wartende Projektimportanforderung zurück (leerer Ordner, wenn keine vorhanden ist). |
| `void limpiarImportacion()` | Verwirft die wartende Importanforderung. |
| `void setResultadoImportacion(const MenuModel::ResultadoImportar & resultado)` | Speichert im Modell das Ergebnis des letzten Imports, damit die Ansicht es anzeigt. |
| `MenuModel::SeccionConfig getSeccionConfig() const` | Gibt den aktiven Abschnitt der Ansicht „Projekt konfigurieren“ zurück. |
| `void setSeccionConfig(MenuModel::SeccionConfig seccion)` | Ändert den aktiven Abschnitt der Ansicht Projekt konfigurieren. |
| `MenuModel::AccionProyecto getAccionProyecto() const` | Gibt die Absicht der letzten Projektaktion des Benutzers zurück (`Ninguna`, `Abrir` oder `Crear`). |
| `void setAccionProyecto(MenuModel::AccionProyecto accion)` | Registriert die Absicht der letzten Projektaktion. |
| `void limpiarAccionProyecto()` | Setzt die Absicht der Projektaktion auf `Ninguna` zurück. |
| `DimensionProyecto getDimensionProyecto() const` | Gibt die für das neue Projekt gewählte Dimension (2D oder 3D) zurück. |
| `void setDimensionProyecto(DimensionProyecto dimension)` | Weist die für das neue Projekt gewählte Dimension zu. |
| `const std::string & getUbicacionCrearProyecto() const` | Gibt den für die Projekterstellung gewählten übergeordneten Ordner zurück (leer bedeutet den Standard-Projektordner). |
| `void setUbicacionCrearProyecto(const std::string & ubicacion)` | Weist den übergeordneten Ordner zu, in dem das neue Projekt erstellt wird. |
| `void limpiarUbicacionCrearProyecto()` | Leert den für die Projekterstellung gewählten übergeordneten Ordner. |
| `const std::string & getUltimoProyectoCreado() const` | Gibt den Namen des in der Sitzung erstellten Projekts zurück, das in der Liste der zuletzt verwendeten Projekte bevorzugt wird. |
| `void setUltimoProyectoCreado(const std::string & nombre)` | Registriert den Namen des in der Sitzung erstellten Projekts. |
| `void actualizarProyectos()` | Erkennt die Projekte mit `ProjectManager::descubrirProyectos`, ermittelt die Dimension jedes einzelnen (unter Wiederverwendung des Caches, wenn sich die Konfiguration nicht geändert hat) und berechnet bis zu 4 zuletzt verwendete. Speichert im Modell Namen, Pfade, Dimensionen und zuletzt verwendete Projekte und merkt sich die Änderungsdaten des Projektordners und des Registers. |
| `void refrescarProyectosSiCorresponde()` | Ruft `actualizarProyectos` auf, wenn die Liste nicht geladen wurde, invalidiert ist oder sich das zuletzt erstellte Projekt geändert hat; andernfalls werden alle 2 Sekunden Existenz und Änderungsdatum des Projektordners und von `proyectos.json` verglichen, und es wird nur aktualisiert, wenn sich eines davon geändert hat. |
| `void invalidarCacheProyectos()` | Markiert die Projektliste als veraltet, damit das nächste `refrescarProyectosSiCorresponde` sie erneut liest. |
| `const std::string & getIdioma() const` | Gibt den Code der aktiven Sprache zurück (zum Beispiel `es`). |
| `void setIdioma(const std::string & valor)` | Weist im Modell die Sprache zu (auf ihren Code normalisiert), was `IdiomaCambio` veröffentlicht. |
| `void setEditorEventBus(EditorEventBus * bus)` | Weist den (nicht besitzenden) Ereignisbus des Editors zu, auf dem Konfigurationsänderungen veröffentlicht werden. |
| `void setIconosGUI(IconosGUI * iconos)` | Übergibt der Ansicht den Symbol-Provider des Editors; ohne ihn werden die Bildschirme ohne Bilder gezeichnet. |
| `void publicarCambio(MenuModel::Campo campo)` | Wandelt ein geändertes Feld des Modells in das entsprechende `EditorEvent` um (Sprache, Empfindlichkeiten, Lautstärke, Skalierung, Erscheinungsbild, Tastenkürzel oder Neustart) mit seinem aktuellen Wert und veröffentlicht es im Bus. Bewirkt nichts ohne Bus oder für das Feld `Nombre`. |

#### `struct MenuGUI::CacheDimensionProyecto`

Eintrag des Caches der Projektdimensionen: Pfad der Konfigurationsdatei, ob sie existierte, ihr Änderungsdatum und die gelesene Dimension.

### [`GUI/MenusGUI/MenuModel.h`](../../FunshiEngineGL/src/GUI/MenusGUI/MenuModel.h)

#### `class MenuModel`

Zustand des Startmenüs ohne Abhängigkeiten von ImGui oder GLFW: aktive Ansicht und aktiver Abschnitt, Daten des zu erstellenden oder zu öffnenden Projekts, Projektlisten mit ihrem Pfad und ihrer Dimension, Anforderungen zum Umbenennen, Löschen, Trennen und Importieren sowie die globale Konfiguration (Sprache, Empfindlichkeiten, Lautstärke, Skalierung, Erscheinungsbild und Tastenkürzel). Meldet jede Konfigurationsänderung über `setOnCampoCambio` an einen einzigen Beobachter.

| Funktion | Beschreibung |
|---|---|
| `void mostrarMenu()` | Setzt die Ansicht auf `Principal` und öffnet damit das Menü. |
| `void iniciarEstudio()` | Setzt die Ansicht auf `Ninguna` und schließt damit das Menü, um zum Editor zu wechseln. |
| `void abrirOpciones()` | Setzt die Ansicht auf `Opciones`. |
| `void abrirConfigProyecto()` | Setzt die Ansicht auf `ConfigProyecto`. |
| `void volver()` | Kehrt von `Opciones` oder `ConfigProyecto` zu `Principal` zurück; beim Verlassen von `ConfigProyecto` wird der Abschnitt auf `CrearProyecto` zurückgesetzt. In anderen Ansichten geschieht nichts. |
| `bool estaVisible() const` | Gibt `true` zurück, wenn die aktive Ansicht nicht `Ninguna` ist. |
| `Vista getVista() const` | Gibt die aktive Ansicht des Menüs zurück. |
| `SeccionConfig getSeccionConfig() const` | Gibt den aktiven Abschnitt von „Projekt konfigurieren“ zurück. |
| `void setSeccionConfig(SeccionConfig seccion)` | Weist den aktiven Abschnitt von Projekt konfigurieren zu. |
| `AccionProyecto getAccionProyecto() const` | Gibt die registrierte Absicht der Projektaktion zurück. |
| `void setAccionProyecto(AccionProyecto accion)` | Registriert die Absicht der Projektaktion. |
| `void limpiarAccionProyecto()` | Setzt die Absicht der Projektaktion auf `Ninguna` zurück. |
| `DimensionProyecto getDimensionProyecto() const` | Gibt die für das neue Projekt gewählte Dimension zurück (standardmäßig 3D). |
| `void setDimensionProyecto(DimensionProyecto dimension)` | Weist die Dimension des neuen Projekts zu. |
| `const std::string & getUbicacionCrearProyecto() const` | Gibt den für die Projekterstellung gewählten übergeordneten Ordner zurück. |
| `void setUbicacionCrearProyecto(const std::string & ubicacion)` | Weist den übergeordneten Ordner zu, in dem das Projekt erstellt werden soll. |
| `void limpiarUbicacionCrearProyecto()` | Leert den für die Projekterstellung gewählten übergeordneten Ordner. |
| `const std::string & getNombreProyecto() const` | Gibt den Namen des ausgewählten Projekts zurück (standardmäßig „Nuevo Proyecto“). |
| `void setNombreProyecto(const std::string & nombre)` | Weist den Namen des ausgewählten Projekts zu und benachrichtigt den Beobachter mit `Campo::Nombre`. |
| `const std::vector<std::string> & getProyectosDisponibles() const` | Gibt die Liste der Namen verfügbarer Projekte zurück. |
| `void setProyectosDisponibles(const std::vector<std::string> & proyectos)` | Ersetzt die Liste der verfügbaren Projekte. |
| `const std::vector<std::string> & getProyectosRecientes() const` | Gibt die Liste der zuletzt geöffneten Projekte zurück. |
| `void setProyectosRecientes(const std::vector<std::string> & proyectos)` | Ersetzt die Liste der zuletzt verwendeten Projekte. |
| `const std::string & getUltimoProyectoCreado() const` | Gibt den Namen des zuletzt in der Sitzung erstellten Projekts zurück. |
| `void setUltimoProyectoCreado(const std::string & nombre)` | Registriert den Namen des zuletzt in der Sitzung erstellten Projekts. |
| `bool existeProyecto(const std::string & nombre) const` | Gibt `true` zurück, wenn der Name in der Liste der verfügbaren Projekte steht; unter Windows wird ohne Unterscheidung der Groß- und Kleinschreibung verglichen, auf anderen Systemen exakt. Ein leerer Name ergibt `false`. |
| `const std::string & getProyectoARenombrar() const` | Gibt den ursprünglichen Namen des Projekts mit ausstehender Umbenennung zurück. |
| `void setProyectoARenombrar(const std::string & nombre)` | Registriert den ursprünglichen Namen des umzubenennenden Projekts. |
| `void limpiarProyectoARenombrar()` | Leert die Umbenennungsanforderung. |
| `const std::string & getProyectoAEliminar() const` | Gibt den Namen des Projekts mit ausstehender Löschung zurück. |
| `void setProyectoAEliminar(const std::string & nombre)` | Registriert das zu löschende Projekt. |
| `void limpiarProyectoAEliminar()` | Leert die Löschanforderung. |
| `const std::string & getProyectoADesvincular() const` | Gibt den Namen des Projekts zurück, das auf die Entfernung aus der Registry wartet. |
| `void setProyectoADesvincular(const std::string & nombre)` | Registriert das Projekt, das aus der Registry entfernt werden soll, ohne seine Dateien zu löschen. |
| `void limpiarProyectoADesvincular()` | Leert die Anforderung zum Aufheben der Verknüpfung. |
| `const PedidoImportar & getImportacion() const` | Gibt die wartende Importanforderung zurück. |
| `void pedirImportacion(const std::string & carpeta,const std::string & nombre,bool copiar=false,const std::string & destinoPadre=std::string ())` | Registriert eine Importanforderung mit Ordner, Name, Kopier- oder Verknüpfungsmodus und Ziel und löscht das Ergebnis des vorherigen Imports. |
| `void limpiarImportacion()` | Leert die Importanforderung. |
| `const ResultadoImportar & getResultadoImportacion() const` | Gibt das Ergebnis des letzten Imports zurück. |
| `void setResultadoImportacion(const ResultadoImportar & resultado)` | Speichert das Ergebnis des letzten Imports. |
| `const std::string & getIdioma() const` | Gibt den Code der aktiven Sprache zurück. |
| `void setIdioma(const std::string & valor)` | Weist die Sprache zu, normalisiert mit `Localizacion::normalizarIdioma` (akzeptiert Codes oder vollständige Namen), und meldet `Campo::Idioma`. |
| `const std::vector<std::string> & getIdiomas() const` | Gibt die Codes aller Sprachen von `Localizacion` der Reihe nach zurück, einmalig in einem statischen Vektor berechnet. |
| `const char * traducir(Localizacion::Texto texto) const` | Gibt den angegebenen Text in der aktiven Sprache zurück, aufgelöst durch `Localizacion::texto`. |
| `float getSensibilidadCamara() const` | Gibt die Empfindlichkeit der Kameradrehung mit der Maus zurück (standardmäßig 0.15). |
| `void setSensibilidadCamara(float sensibilidad)` | Weist die Empfindlichkeit der Kameradrehung zu und meldet `Campo::SensibilidadCamara`; ignoriert Werte kleiner oder gleich 0. |
| `float getSensibilidadMovimientoCamara() const` | Gibt den Bewegungsmultiplikator der Editor-Kamera zurück (standardmäßig 1). |
| `void setSensibilidadMovimientoCamara(float sensibilidad)` | Weist den Bewegungsmultiplikator der Kamera zu und meldet `Campo::SensibilidadMovimientoCamara`; ignoriert Werte kleiner oder gleich 0. |
| `float getVolumenMaestro() const` | Gibt die Master-Lautstärke der Effekte zurück (standardmäßig 1). |
| `void setVolumenMaestro(float volumen)` | Weist die Master-Lautstärke zu und meldet `Campo::VolumenMaestro`; ignoriert Werte außerhalb von [0, 1]. |
| `float getEscalaInterfaz() const` | Gibt die Skalierung der Oberfläche zurück (0 = automatisch). |
| `void setEscalaInterfaz(float escala)` | Weist die Oberflächenskalierung zu und meldet `Campo::EscalaInterfaz`; akzeptiert nur 0 oder Werte zwischen 0.5 und 4. |
| `const Apariencia & getApariencia() const` | Gibt das Erscheinungsprofil des Editors zurück. |
| `void setApariencia(const Apariencia & valor)` | Ersetzt das Erscheinungsbildprofil und meldet `Campo::Apariencia`; ist der Wert gleich dem aktuellen, geschieht nichts. |
| `const MapaAtajosEditor & getAtajosEditor() const` | Gibt die Tastenkürzel-Zuordnung des globalen 3D-Profils des Profilmanagers zurück. |
| `void setAtajosEditor(const MapaAtajosEditor & valor)` | Ersetzt die globale 3D-Tastenkürzelzuordnung und meldet `Campo::AtajosEditor`; tut nichts, wenn sie sich nicht ändert. |
| `const GestorPerfilesAtajosEditor & getPerfilesAtajos() const` | Gibt den Manager der Tastenkürzel-Profile zurück. |
| `void setPerfilesAtajos(const GestorPerfilesAtajosEditor & valor)` | Ersetzt den Tastenkürzelprofil-Manager und meldet `Campo::AtajosEditor`; tut nichts, wenn er sich nicht ändert. |
| `void setDimensionesProyectos(std::map<std::string,DimensionProyecto> dims)` | Ersetzt die Zuordnung von Projektname zu Dimension. |
| `DimensionProyecto getDimensionDeProyecto(const std::string & nombre) const` | Gibt die bekannte Dimension des Projekts zurück; ist sie nicht verzeichnet und ist es das ausgewählte Projekt, wird die gewählte Dimension zurückgegeben, andernfalls 3D. |
| `void setRutasProyectos(std::map<std::string,std::string> rutas)` | Ersetzt die Zuordnung von Projektname zu Pfad auf der Festplatte. |
| `const std::string & getRutaDeProyecto(const std::string & nombre) const` | Gibt den Pfad des angegebenen Projekts zurück oder eine leere Zeichenkette, wenn es nicht bekannt ist. |
| `void restablecerConfiguracion()` | Setzt Basissprache, Empfindlichkeiten, Lautstärke, Skalierung, Erscheinungsbild und Tastenkürzelprofile auf ihre Standardwerte zurück, behält den Projektnamen bei und meldet `Campo::Reiniciar`. |
| `void setOnCampoCambio(OnCampoCambio cb)` | Registriert die Funktion, die bei jeder gemeldeten Änderung mit dem geänderten `Campo` aufgerufen wird; ersetzt den vorherigen Beobachter. |

#### `enum MenuModel::Vista`

Aktiver Bildschirm des Menüs: `Principal`, `Opciones`, `ConfigProyecto` oder `Ninguna` (Menü geschlossen).

#### `enum MenuModel::SeccionConfig`

Aktiver Abschnitt der Ansicht „Projekt konfigurieren“: `CrearProyecto`, `Proyectos` oder `Importar`.

#### `enum MenuModel::AccionProyecto`

Absicht der letzten Projektaktion des Benutzers: `Ninguna`, `Abrir` oder `Crear`; beeinflusst nur die Formulierung der Meldungen der Projektverwaltung.

#### `struct MenuModel::PedidoImportar`

Anforderung zum Projektimport: Quellordner, Name, ob kopiert (`copiar`) oder an seinem Speicherort verknüpft wird, und übergeordneter Zielordner für die Kopie. Ein leerer Ordner bedeutet, dass keine Anforderung vorliegt.

#### `struct MenuModel::ResultadoImportar`

Ergebnis des letzten Imports: ob ein Ergebnis vorliegt, ob er erfolgreich war, der anzuzeigende lokalisierte Text (mit `%s` für den Namen) und der Name des Projekts.

#### `enum MenuModel::Campo`

Geändertes Feld des Modells, das bei der Benachrichtigung des Beobachters verwendet wird: `Nombre`, `Idioma`, `SensibilidadCamara`, `SensibilidadMovimientoCamara`, `Apariencia`, `VolumenMaestro`, `EscalaInterfaz`, `AtajosEditor` oder `Reiniciar`.

### [`GUI/MenusGUI/MenuView.h`](../../FunshiEngineGL/src/GUI/MenusGUI/MenuView.h)

#### `class MenuView`

ImGui-Vollbildansicht des Startmenüs, abgeleitet von `GeneralUserInterface`. Zeichnet je nach aktiver Ansicht des `MenuModel` die Hauptkarte, das Fenster Optionen (Sprache, Audio, Erscheinungsbild, Steuerung, Tastenkürzel und Toolchains) und „Projekt konfigurieren“ (Projekte erstellen, auflisten und importieren) und leitet die Aktionen des Benutzers an das Modell oder den Presenter weiter; speichert nur den Zustand von Dialogen und Textpuffern.

| Funktion | Beschreibung |
|---|---|
| `void elegirOrigenImportar(const std::string & ruta)` | Analysiert den gewählten Ordner oder die gewählte Datei einmal mit `ImportarProyecto::analizarParaRegistro`, speichert ihn als Importquelle und lädt seinen Namen vorab in den Puffer. Ignoriert leere Pfade (abgebrochener Dialog). |
| `ImTextureID icono(const char * ruta) const` | Gibt die Textur des Symbols `GUI-Image/<ruta>` aus `IconosGUI` zurück oder `ImTextureID_Invalid`, wenn kein Symbolanbieter vorhanden ist. |
| `const std::string & fechaModificacion(const std::string & proyecto)` | Gibt das jüngste Änderungsdatum der gespeicherten Szene und der Projektkonfiguration im Format `dd/mm/aaaa hh:mm` zurück oder einen leeren Wert, wenn keine davon existiert. Berechnet den Wert einmal pro Projekt und verwendet ihn wieder, solange er sich nicht ändert. |
| `void renderizarPrincipal()` | Zeichnet die zentrierte Karte des Hauptmenüs: Logo und Version, das Feld des aktuellen Projekts (Typ, Datum und Schaltfläche Studio starten, ohne Projekt deaktiviert) und die Zeilen Projekt konfigurieren, Optionen und Beenden; Beenden markiert das GLFW-Fenster zum Schließen. |
| `void renderizarOpciones()` | Zeichnet das Optionsfenster: Sprachauswahl und die Registerkarten Audio, Erscheinungsbild (Skalierung, Rasterradius, Theme, Akzent, Himmel und Farben), Steuerung, Tastenkürzel (Profile, Zuordnung pro Projekt, Suche und Tastenerfassung) und Projekte. Wendet jede Änderung auf das Modell an und bietet Zurück sowie Konfiguration zurücksetzen mit modaler Bestätigung. |
| `bool renderizarColoresApariencia(Apariencia & ap)` | Zeichnet die einklappbaren Abschnitte für Oberflächen-, Status- und Ansichtsfarben mit Kontrastwarnung sowie die Verwaltung gespeicherter Themes (speichern, anwenden, löschen, exportieren und importieren). Ändert `ap` und gibt `true` zurück, wenn sich etwas geändert hat. |
| `void renderizarPestanaProyectosOpciones()` | Zeichnet die Registerkarte Toolchains: verwalteter Ordner, freier Speicherplatz, Karten der Export- und Testsysteme, Android-Geräte, Schaltflächen zum Starten des Emulators und von scrcpy sowie Fortschritt und Log der Downloads. Scannt den Zustand beim Start oder nach Abschluss eines Downloads erneut. Die `adb`-Geräteliste wird mit `ConsultaDispositivosAdb` angefordert und in dem Frame angezeigt, in dem sie eintrifft; bis zum ersten Ergebnis wird angezeigt, dass abgefragt wird. |
| `void renderizarConfigProyecto()` | Zeichnet die Ansicht Projekt konfigurieren: links die Liste der Abschnitte (Erstellen, Projekte mit ihrer Anzahl, Importieren) und die Zurück-Schaltfläche, rechts den aktiven Abschnitt und anschließend die Modals zum Umbenennen und Löschen. |
| `void renderizarSeccionCrearProyecto()` | Zeichnet den Abschnitt Projekt erstellen: Karten zur Auswahl von 2D oder 3D, Felder für Name und Speicherort mit Ordnerauswahl, Validierung (gültiger und eindeutiger Name, nicht leerer Speicherort und freier Ordner) und die Schaltfläche, die Speicherort, Name und die Absicht `Crear` im Modell registriert; darunter werden die zuletzt verwendeten Projekte aufgelistet. |
| `void renderizarSeccionProyectos()` | Zeichnet die vollständige Liste der verfügbaren Projekte mit `renderizarListaProyectos`. |
| `void renderizarListaProyectos(const std::vector<std::string> & proyectos,Localizacion::Texto titulo,Localizacion::Texto textoVacio,const char * idCaja,bool hastaAbajo)` | Zeichnet ein Feld mit der Projektliste (oder dem Leertext): Ein Klick wählt ein Projekt mit der Absicht `Abrir` aus, ein Doppelklick fordert zusätzlich das Schließen des Menüs an, und das Kontextmenü erlaubt Öffnen, Umbenennen, Entfernen aus der Liste oder Löschen. |
| `void renderizarModalesProyectos()` | Öffnet und zeichnet die Modals zum Umbenennen und Löschen eines Projekts; beim Bestätigen wird im Modell die Umbenennung (ursprünglicher und neuer Name) oder die Löschung registriert. |
| `void renderizarSeccionImportar()` | Zeichnet das Feld des Abschnitts Projekt importieren und seinen Inhalt. |
| `void renderizarContenidoImportar()` | Zeichnet den Import: Schaltflächen zur Auswahl eines Ordners oder einer `.fnep`-Datei, das vorherige Ergebnis, die Analyse der Quelle, den Modus Verknüpfen oder Kopieren, Name und Speicherort mit Validierung sowie die Schaltfläche, die die Anforderung im Modell registriert. |
| `MenuView(MenuModel * model,StartMenuPresenter * presenter,GLFWwindow * window)` | Konstruiert das ImGui-Fenster "Menu" ohne Titelleiste, fixiert und ohne Docking, und speichert nicht besitzende Zeiger auf das Modell, den Presenter und das GLFW-Fenster. |
| `void setIconosGUI(IconosGUI * iconos)` | Weist den (nicht besitzenden) Symbol-Provider zu, der von den Bildschirmen verwendet wird. |
| `void initGUI() override` | Öffnet das Fenster im Vollbild mit einem vom aktiven Theme abgeleiteten Hintergrund und legt eine Schrift auf den Stapel, die 1.3-mal größer als die des Editors ist. |
| `void contentGUI() override` | Zeichnet den Bildschirm, der der aktiven Ansicht des Modells entspricht (Principal, Opciones oder Configurar proyecto). |
| `void endGUI() override` | Nimmt die Schriftart vom Stapel, schließt das ImGui-Fenster und nimmt den Rundungsstil vom Stapel. |
| `void printGUI() override` | Ist das Modell sichtbar, werden `initGUI`, `contentGUI` und `endGUI` ausgeführt; andernfalls wird nichts gezeichnet. |

### [`GUI/MenusGUI/MenuViewDetalle.h`](../../FunshiEngineGL/src/GUI/MenusGUI/MenuViewDetalle.h)

#### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `std::string etiqueta(const MenuModel * model,Texto texto)` | Gibt den übersetzten Text gefolgt von `##` und dem internen Namen des Texts zurück, sodass sich die ImGui-ID des Widgets beim Sprachwechsel nicht ändert. |

### [`GUI/MenusGUI/MenuViewOpciones.cpp`](../../FunshiEngineGL/src/GUI/MenusGUI/MenuViewOpciones.cpp)

#### `struct MenuView::renderizarOpciones::MapaImGuiTecla`

Lokales Paar von `renderizarOpciones`, das eine `ImGuiKey` dem in den Tastenkürzeln verwendeten Tastennamen zuordnet; bildet die Tabelle der Tasten, die erfasst werden können.

### [`GUI/MenusGUI/MenuViewOpcionesColores.cpp`](../../FunshiEngineGL/src/GUI/MenusGUI/MenuViewOpcionesColores.cpp)

#### `struct (anonym)::FilaRol`

Beschreibung einer Zeile für eine Oberflächenfarbe: Rolle des Themes, zugehörige ImGui-Farbe, Beschriftungstext und ob Transparenz unterstützt wird.

#### `struct (anonym)::EstadoTemas`

Zwischen Frames persistenter Zustand des Abschnitts der gespeicherten Themes: Namens- und Pfadpuffer, letzte Meldung, ob es sich um einen Fehler handelt, und die geladene Themenliste.

#### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `bool filaColor(const MenuModel * model,const char * id,Texto rotulo,ColorOpcional & c,const ImVec4 & vigente,Texto sinPersonalizar,bool conAlfa)` | Zeichnet die Zeile einer optionalen Farbe: Beschriftung, Hinweis, dass sie dem Theme folgt, Auswahl (ausgehend von der aktuellen Farbe) und Schaltfläche Restablecer, wenn sie benutzerdefiniert ist. Gibt `true` zurück, wenn sich die Farbe geändert hat. |
| `void avisoContraste(ImGuiCol texto)` | Zeigt einen Hinweis an, wenn der Kontrast zwischen der angegebenen Textfarbe und dem Fensterhintergrund kleiner als das Minimum von `AparienciaUtil` ist. |
| `ImVec4 aVec(const float c[3])` | Wandelt eine RGB-Farbe mit drei Komponenten in einen deckenden `ImVec4` um. |
| `EstadoTemas & estadoTemas()` | Gibt die einzige statische Instanz von `EstadoTemas` zurück. |

### [`GUI/MenusGUI/MenuViewProyectos.cpp`](../../FunshiEngineGL/src/GUI/MenusGUI/MenuViewProyectos.cpp)

#### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `bool filaLista(const char * id,ImTextureID icono,const char * texto,const char * extra,bool elegida,bool habilitada=true)` | Zeichnet eine auswählbare Zeile mit Symbol, Text und einem rechtsbündigen Zusatzwert; gibt `true` zurück, wenn darauf geklickt wurde und sie aktiviert ist. |
| `ImU32 conAlfa(ImVec4 c,float alfa)` | Gibt die Farbe mit durch `alfa` ersetzter Transparenz zurück, umgewandelt in `ImU32`. |
| `ImU32 mezclar(const ImVec4 & a,const ImVec4 & b,float t,float alfa=1.0f)` | Interpoliert linear zwischen zwei Farben gemäß `t` und gibt das Ergebnis mit der Transparenz `alfa` als `ImU32` zurück. |
| `void dibujarEscena2D(bool elegida)` | Zeichnet in der oberen Hälfte des letzten Elements eine Illustration einer 2D-Szene (Plattformen, Figur, Sammelobjekt und X/Y-Achsen), hervorgehoben, wenn die Karte ausgewählt ist. |
| `void dibujarEscena3D(bool elegida)` | Zeichnet in der oberen Hälfte des letzten Elements eine Illustration einer 3D-Szene (Raster in Perspektive, Berge, Block, Figur mit Schatten und X/Y/Z-Achsen), hervorgehoben, wenn die Karte ausgewählt ist. |

### [`GUI/MenusGUI/MenuViewProyectosOpciones.cpp`](../../FunshiEngineGL/src/GUI/MenusGUI/MenuViewProyectosOpciones.cpp)

#### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `ImVec4 colorEstadoToolchain(EstadoToolchain e)` | Gibt die dem Zustand einer Toolchain zugeordnete Farbe zurück: Erfolg für `Listo`, Bernstein für `Incompleto` und Fehler für `NoInstalado`. |
| `void dibujarTarjetaToolchain(const EstadoSistemaToolchain & st,GestorToolchains & gestor,const GestorToolchains::EstadoTarea & tareaPropia,std::uint64_t espacioLibreMB,std::uint64_t espacioReservadoMB,bool espacioConocido,bool & pedirReescaneo,int & logAbiertoId,std::string & contenidoLogAbierto)` | Zeichnet die Karte einer Toolchain: Titel, Status, Beschreibung und Lizenz, Pfade und Komponenten, Schaltflächen zum Installieren, Aktualisieren, Prüfen oder Abbrechen ihres Downloads, Fortschrittsbalken und Log-Anzeige mit den Aktionen Neu laden, Leeren und Kopieren. |

### [`GUI/MenusGUI/StartMenuPresenter.h`](../../FunshiEngineGL/src/GUI/MenusGUI/StartMenuPresenter.h)

#### `class StartMenuPresenter`

Vermittler zwischen `MenuModel` und dem Rest der Engine: beantwortet, ob das Menü geöffnet ist, verwaltet eine nur einmal verbrauchbare Schließanforderung und synchronisiert den Projektnamen von außen. Zeichnet nichts.

| Funktion | Beschreibung |
|---|---|
| `explicit StartMenuPresenter(MenuModel * modelo)` | Speichert den nicht besitzenden Zeiger auf das Modell, ohne ausstehende Schließanforderung. |
| `bool MenuEstaActivo() const` | Gibt `true` zurück, wenn das Modell sichtbar ist. |
| `void PedirCierre()` | Markiert eine Schließanforderung für das Menü. |
| `bool DebeCerrar()` | Verbraucht eine vorhandene Schließanforderung, schließt das Menü im Modell, falls es sichtbar war, und gibt `true` zurück; liegt keine Anforderung vor, gibt sie `false` zurück. |
| `void NotificarNombreProyecto(const std::string & nombre)` | Weist im Modell den von außerhalb des Menüs empfangenen Projektnamen zu. |
| `const MenuModel * GetModel() const` | Gibt einen konstanten Zeiger auf das Modell zurück. |

### [`GUI/MenusGUI/TextosImportar.h`](../../FunshiEngineGL/src/GUI/MenusGUI/TextosImportar.h)

#### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `inline Localizacion::Texto textoProblemaImportar(ImportarProyecto::Problema problema)` | Gibt den `Localizacion::Texto` zurück, der jedes `ImportarProyecto::Problema` erklärt (nicht vorhanden, kein Projekt, bereits in den Projekten, ungültiger oder doppelter Name, Kopierfehler); `Ninguno` liefert den Text für ein importiertes Projekt. |

## GUI/ModsGUI

Editorfenster, die die von den geladenen Mods registrierten Panels beherbergen. Die Engine erstellt und öffnet jedes Fenster und ruft darin den vom Mod übergebenen Zeichen-Callback auf, wobei die Sammlung mit `RegistroPanelesMods` synchron gehalten wird.

### [`GUI/ModsGUI/PanelModInterface.h`](../../FunshiEngineGL/src/GUI/ModsGUI/PanelModInterface.h)

#### `class PanelModInterface`

Editorfenster, abgeleitet von `GeneralUserInterface`, das ein von einem Mod registriertes Panel umschließt. Die Engine öffnet das Fenster mit dem sichtbaren Titel und einem eindeutigen Persistenzschlüssel und ruft darin den Zeichen-Callback des Mods auf.

| Funktion | Beschreibung |
|---|---|
| `PanelModInterface(const std::string & nombreVentana,const std::string & titulo)` | Konstruiert den Wrapper mit dem Fensterschlüssel `nombreVentana` (als ImGui- und Persistenz-ID verwendet) und dem sichtbaren Titel, anfänglich geschlossen. |
| `void printGUI() override` | Sucht das Panel in `RegistroPanelesMods`, übernimmt von dort seinen Öffnungszustand, öffnet das ImGui-Fenster `titulo##clave` im Stil des Editors, zeichnet den Inhalt und gibt den resultierenden Zustand an das Register zurück (zum Beispiel, ob es mit dem X geschlossen wurde). Bewirkt nichts, wenn das Panel nicht registriert ist. |
| `void contentGUI() override` | Erstellt einen `ContextoMod` mit dem ImGui-Kontext der Engine, dem verfügbaren Bereich und dem Zeitdelta, markiert den besitzenden Mod in der Registry als laufenden Mod und ruft seinen Zeichen-Callback auf, wobei anschließend der vorherige laufende Mod wiederhergestellt wird. |
| `const std::string & getTitulo() const` | Gibt den sichtbaren Titel des Panel-Fensters zurück. |

### [`GUI/ModsGUI/PanelesModsInterface.h`](../../FunshiEngineGL/src/GUI/ModsGUI/PanelesModsInterface.h)

#### `class PanelesModsInterface`

Sammlung von `PanelModInterface`-Fenstern für die von den Mods registrierten Panels. Wird in jedem Frame mit `RegistroPanelesMods` synchronisiert, wobei Wrapper für neue Panels erzeugt und die von entladenen Mods entfernt werden.

| Funktion | Beschreibung |
|---|---|
| `PanelesModsInterface()` | Konstruiert die Sammlung und synchronisiert sie sofort mit dem Panel-Register. |
| `void printGUI()` | Synchronisiert die Sammlung mit dem Register und zeichnet jedes Panel. |
| `std::vector<std::pair<std::string,std::string>> etiquetas() const` | Gibt für das Fenstermenü die Paare (Fensterschlüssel, sichtbarer Titel) aller registrierten Panels zurück. |
| `bool mismasEtiquetas(const std::vector<std::pair<std::string,std::string>> & etiquetas) const` | Gibt `true` zurück, wenn `etiquetas` dieselben Paare (Fensterschlüssel, sichtbarer Titel) in derselben Reihenfolge wie die registrierten Panels enthält, ohne die Liste aufzubauen. |
| `void sincronizar()` | Entfernt die Wrapper, deren Panel nicht in `RegistroPanelesMods` ist, und erstellt ein `PanelModInterface` für jedes registrierte Panel, das noch keines hat. |

## GUI/Navegacion

Visuelle Navigationshilfen der Editoransicht. Zeichnet mit ImGui die vom Eingabemodul erzeugten Kamerainformationen, etwa den Orbitradius, während der Benutzer bei ausgeblendetem Editor orbitiert.

### [`GUI/Navegacion/SidebarOrbitaGUI.h`](../../FunshiEngineGL/src/GUI/Navegacion/SidebarOrbitaGUI.h)

#### `class SidebarOrbitaGUI`

ImGui-Overlay, das den aktuellen Radius der Kameraumlaufbahn als gefüllten vertikalen Balken mit seinen Minimal- und Maximalwerten anzeigt. Liest einen vom Eingabemodul erzeugten `EstadoOrbita` und speichert keinen eigenen Zustand.

| Funktion | Beschreibung |
|---|---|
| `void dibujar(const EstadoOrbita & estado)` | Ist der Orbit aktiv, wird in der oberen linken Ecke ein ImGui-Fenster ohne Dekoration mit dem lokalisierten Titel, einem gemäß `progreso` gefüllten vertikalen Balken und dem aktuellen Radius mit den Mindest- und Höchstgrenzen gezeichnet. Ohne aktiven Orbit wird nichts gezeichnet. |
| `static float progreso(float radio,float radioMinimo,float radioMaximo)` | Gibt die normalisierte Position von `radio` zwischen `radioMinimo` und `radioMaximo` zurück, begrenzt auf [0, 1]; gibt 0 zurück, wenn der Bereich null oder umgekehrt ist. |

## GUI/ObjetosGUI

Inspektor des Editors und Bearbeitungspanels für jeden Komponententyp. `SettingsObjectInterface` zeigt das ausgewählte Objekt mit seinen Komponenten in einklappbaren Feldern an, und jede von `SettingsComponent` abgeleitete Klasse zeichnet mit ImGui die Felder ihrer Komponente und wendet die Änderungen über rückgängig machbare Befehle an; enthält Dateiauswahlen für das Projekt, Mehrfachbearbeitung und Malwerkzeuge für Terrain und Tilemap.

### [`GUI/ObjetosGUI/Animador2D/SettingsAnimador2D.h`](../../FunshiEngineGL/src/GUI/ObjetosGUI/Animador2D/SettingsAnimador2D.h)

#### `class SettingsAnimador2D`

Inspektor-Panel für `Animador2D`: verknüpft das Zustandsdiagramm `.animgraph.json`, zeigt den aktuellen Zustand oder den Ladefehler an und veröffentlicht ein Ereignis, um das Objekt im Tab Animationen zu öffnen. Erfordert einen `SpriteRenderer` am Objekt.

| Funktion | Beschreibung |
|---|---|
| `explicit SettingsAnimador2D(GameObject * objeto)` | Konstruiert das Panel für das angegebene Objekt und registriert `Animador2D` als bearbeiteten Komponententyp. |
| `void showDataComponent() override` | Hat das Objekt einen `SpriteRenderer`, werden das Feld des Zustandsdiagramms (relativ zur Asset-Wurzel gespeichert, wobei der aktuelle Frame angewendet und das Objekt als geändert markiert wird), der aktuelle Zustand oder der Fehler des Graphen sowie eine Schaltfläche gezeichnet, die `AbrirEnAnimaciones` auf dem Bus des Editors veröffentlicht; ohne `SpriteRenderer` wird nur ein Hinweis angezeigt. |
| `Component * getComponent() override` | Gibt die vom Panel bearbeitete Komponente `Animador2D` zurück: die vom Inspektor festgelegte oder, falls keine vorhanden ist, die erste dieses Typs im Objekt. |

### [`GUI/ObjetosGUI/Animador2D/SettingsAnimador2D.cpp`](../../FunshiEngineGL/src/GUI/ObjetosGUI/Animador2D/SettingsAnimador2D.cpp)

#### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `bool esGrafoJson(const std::string & ruta)` | Gibt `true` zurück, wenn der Pfad nicht leer ist und seine Erweiterung ohne Unterscheidung der Groß- und Kleinschreibung `.json` ist. |

### [`GUI/ObjetosGUI/ArrastreComponente.h`](../../FunshiEngineGL/src/GUI/ObjetosGUI/ArrastreComponente.h)

#### `struct ArrastreComponente::Payload`

ImGui-Nutzlast (`COMPONENT_DRAG`) zum Ziehen einer Komponente aus dem Inspektor: das Ursprungspanel (zum Umordnen innerhalb des Inspektors), die ID des Ursprungsobjekts, die Komponente (um sie auf ein anderes Objekt der Hierarchie zu klonen) und der sichtbare Name.

### [`GUI/ObjetosGUI/Audio/SettingsAudioSource.h`](../../FunshiEngineGL/src/GUI/ObjetosGUI/Audio/SettingsAudioSource.h)

#### `class SettingsAudioSource`

Inspektor-Panel für `AudioSource`: per Ziehen oder Auswahl zuweisbare Audiodatei, Lautstärke, räumlicher Klang, Schleife, automatische Wiedergabe und Schaltflächen zum Abspielen und Stoppen, die die injizierte `AudioEngine` verwenden.

| Funktion | Beschreibung |
|---|---|
| `void asignarClip(const std::string & ruta)` | Weist der Komponente den Audiopfad über einen rückgängig machbaren Befehl zu; ignoriert den Pfad, wenn er dem aktuellen entspricht oder kein Audioformat ist (wav, ogg, mp3, flac), und meldet dies in `stderr`. Ein leerer Pfad entfernt das Audio. |
| `explicit SettingsAudioSource(GameObject * gameObject)` | Konstruiert das Panel für das angegebene Objekt und registriert `AudioSource` als bearbeiteten Komponententyp. |
| `void setAudioEngine(AudioEngine * motor)` | Weist die Audio-Engine zu, die zur Vorschau der Wiedergabe verwendet wird. |
| `void showDataComponent() override` | Zeichnet das Feld der Audiodatei (mit Ablegen und Auswahl aus dem Projekt), die Lautstärke, Kontrollkästchen für räumlich, Schleife und automatische Wiedergabe, die Schaltfläche Abspielen/Stoppen und eine weitere, die alle Sounds der Engine stoppt; teilt die Engine des Inspektors mit der Komponente, falls diese keine hat, und deaktiviert die Schaltflächen ohne Engine. |
| `Component * getComponent() override` | Gibt die vom Panel bearbeitete Komponente `AudioSource` zurück: die vom Inspektor festgelegte oder, falls keine vorhanden ist, die erste dieses Typs im Objekt. |

### [`GUI/ObjetosGUI/Audio/SettingsMusica.h`](../../FunshiEngineGL/src/GUI/ObjetosGUI/Audio/SettingsMusica.h)

#### `class SettingsMusica`

Inspektor-Panel für `Musica`: geordnete Titelliste mit Steuerelementen zum Hoch- und Runterschieben und Entfernen, Feld zum Hinzufügen von Titeln, Lautstärke, Überblenddauer, Listenwiederholung, automatische Wiedergabe und Schaltflächen zum Abspielen und Stoppen.

| Funktion | Beschreibung |
|---|---|
| `explicit SettingsMusica(GameObject * gameObject)` | Konstruiert das Panel für das angegebene Objekt und registriert `Musica` als bearbeiteten Komponententyp. |
| `void setAudioEngine(AudioEngine * motor)` | Weist die Audio-Engine zu, die zum Aktivieren der Wiedergabeschaltflächen verwendet wird. |
| `void showDataComponent() override` | Zeichnet jeden Titel mit Nummer, Symbol und Namen sowie seinen Schaltflächen zum Verschieben und Entfernen, das Feld zum Hinzufügen eines Titels (nur Audioformate, per Ablegen oder Auswahl), Lautstärke, Überblendung, Wiederholung und automatische Wiedergabe sowie die Schaltflächen Abspielen und Stoppen, die ohne Engine oder ohne Titel deaktiviert sind. |
| `Component * getComponent() override` | Gibt die vom Panel bearbeitete Komponente `Musica` zurück: die vom Inspektor festgelegte oder, falls keine vorhanden ist, die erste dieses Typs im Objekt. |

### [`GUI/ObjetosGUI/Audio/SettingsMusica.cpp`](../../FunshiEngineGL/src/GUI/ObjetosGUI/Audio/SettingsMusica.cpp)

#### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `std::string nombreArchivo(const std::string & ruta)` | Gibt den Teil von `ruta` zurück, der auf das letzte Trennzeichen `/` oder `\` folgt, oder den gesamten Pfad, wenn er keine Trennzeichen hat. |

### [`GUI/ObjetosGUI/CambioPanel.h`](../../FunshiEngineGL/src/GUI/ObjetosGUI/CambioPanel.h)

#### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `void ejecutar(EditorController * editor,std::string descripcion,std::function<void ()> hacer,std::function<void ()> deshacer)` | Führt eine Panel-Änderung als rückgängig machbaren Befehl im `GestorComandos` des Editors aus; sind weder Editor noch Manager vorhanden, wird nur `hacer` angewendet. |
| `std::function<Component * ()> localizador(EditorController * editor,GameObject * objeto,Component * componente,std::function<Component * (GameObject *)> tipoDe)` | Gibt eine Funktion zurück, die beim Aufruf das Objekt erneut anhand seiner id in der Szene des Editors sucht und dieselbe Komponente zurückgibt, wenn sie noch daran hängt, andernfalls die von `tipoDe` gelieferte; gibt `nullptr` zurück, wenn das Objekt nicht in der Szene existiert. |

### [`GUI/ObjetosGUI/CambioPanel.cpp`](../../FunshiEngineGL/src/GUI/ObjetosGUI/CambioPanel.cpp)

#### `class CambioPanel::(anonym)::ComandoFuncion`

Implementierung von `IComando`, die über zwei beliebige Funktionen ausführt und rückgängig macht und eine feste Beschreibung zurückgibt; verwendet von `CambioPanel::ejecutar`.

| Funktion | Beschreibung |
|---|---|
| `ComandoFuncion(std::string descripcion,std::function<void ()> hacer,std::function<void ()> deshacer)` | Konstruiert den Befehl mit seiner Beschreibung und den Funktionen zum Ausführen und Rückgängigmachen. |
| `void ejecutar() override` | Ruft die Ausführen-Funktion auf, falls vorhanden. |
| `void deshacer() override` | Ruft die Rückgängig-Funktion auf, falls vorhanden. |
| `std::string descripcion() const override` | Gibt die Beschreibung des Befehls zurück. |

#### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `bool tieneComponente(GameObject * objeto,Component * componente)` | Gibt `true` zurück, wenn die Komponente in der Komponentenliste des Objekts enthalten ist. |

### [`GUI/ObjetosGUI/Camera/SettingsCamera.h`](../../FunshiEngineGL/src/GUI/ObjetosGUI/Camera/SettingsCamera.h)

#### `class SettingsCamera`

Inspektor-Panel für `CameraComponent`: Projektion, orthografischer Zoom, Sichtfeld, Clipping-Ebenen, Vordergrundparameter (Viewmodel), Geschwindigkeit und Vorschau. In 2D-Projekten werden die Projektion und die Perspektivfelder ausgeblendet.

| Funktion | Beschreibung |
|---|---|
| `explicit SettingsCamera(GameObject * gameObject)` | Konstruiert das Panel für das angegebene Objekt und registriert `CameraComponent` als bearbeiteten Komponententyp. |
| `void setDimension(DimensionProyecto dimension)` | Setzt die Dimension des Projekts, die bestimmt, ob die Perspektivfelder ausgeblendet werden. |
| `void showDataComponent() override` | Zeichnet die Felder der Kamera: in 3D Projektion, Sichtfeld sowie Near-Ebene und FOV für den Vordergrund; den orthografischen Zoom, wenn die Projektion orthografisch ist; Near- und Far-Ebene, Geschwindigkeit und das Kontrollkästchen für die Vorschau. |
| `Component * getComponent() override` | Gibt die vom Panel bearbeitete Komponente `CameraComponent` zurück: die vom Inspektor festgelegte oder, falls keine vorhanden ist, die erste dieses Typs im Objekt. |

### [`GUI/ObjetosGUI/Colliders/SettingsColliderCapsula.h`](../../FunshiEngineGL/src/GUI/ObjetosGUI/Colliders/SettingsColliderCapsula.h)

#### `class SettingsColliderCapsula`

Inspektor-Panel für `CapsuleCollider`: visuelle Steuerelemente des Colliders, Radius, Höhe und Achse der Kapsel mit Rückgängig-Verlauf sowie das Panel seiner lokalen Transformation.

| Funktion | Beschreibung |
|---|---|
| `explicit SettingsColliderCapsula(GameObject * objeto)` | Konstruiert das Panel mit dem ersten `CapsuleCollider` des Objekts und erzeugt ein `SettingsTransform` für die lokale Transformation des Colliders. |
| `~SettingsColliderCapsula()` | Gibt das interne `SettingsTransform` des Panels frei. |
| `void setEditor(EditorController * editor)` | Weist den `EditorController` zu, der zum Neuaufbau des Starrkörpers des Objekts verwendet wird. |
| `void showDataComponent() override` | Zeichnet die visuellen Steuerelemente des Colliders und die Felder für Radius und Höhe, die die Kapsel live aktualisieren und beim Loslassen einen einzigen Befehl registrieren, sowie die Achsenauswahl, die die Änderung sofort registriert; darunter wird seine lokale Transformation angezeigt. |
| `void alFijarObjetivo() override` | Ist die gesetzte Zielkomponente ein `CapsuleCollider`, übernimmt sie diesen als vom Panel bearbeiteten Collider. |
| `Component * getComponent() override` | Gibt den vom Panel bearbeiteten `CapsuleCollider` zurück. |
| `Forma formaActual() const` | Gibt die aktuelle Form (Radius, Höhe und Achse) der bearbeiteten Kapsel zurück. |
| `void fijarAhora(const Forma & forma)` | Wendet die Form auf die Kapsel an und baut ihre Kollision neu auf, ohne Verlauf zu registrieren. |
| `void registrar(const Forma & nueva,const Forma & anterior)` | Führt den Übergang von der Form `anterior` zu `nueva` als rückgängig machbaren Befehl aus, wobei die Kapsel beim Anwenden neu lokalisiert und ihre Kollision neu aufgebaut wird. |

#### `struct SettingsColliderCapsula::Forma`

Vollständige Form der Kapsel (Radius, Höhe und Achse), die als Einheit angewendet, rückgängig gemacht und wiederholt wird.

| Funktion | Beschreibung |
|---|---|
| `bool operator ==(const Forma & o) const` | Gibt `true` zurück, wenn Radius, Höhe und Achse übereinstimmen. |
| `bool operator !=(const Forma & o) const` | Gibt `true` zurück, wenn sich die Formen in Radius, Höhe oder Achse unterscheiden. |

### [`GUI/ObjetosGUI/Colliders/SettingsColliderCapsula.cpp`](../../FunshiEngineGL/src/GUI/ObjetosGUI/Colliders/SettingsColliderCapsula.cpp)

#### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `void reconstruir(EditorController * ed,CapsuleCollider * c)` | Baut die Kollision der Kapsel neu auf: ist ein Editor vorhanden und hat der Besitzer einen `RigidBody`, wird der Körper mit `refreshRigidBody` neu erstellt; andernfalls wird die Kollisionsform invalidiert. |
| `void aplicarForma(CapsuleCollider * c,const SettingsColliderCapsula::Forma & f)` | Weist der Kapsel Radius, Höhe und Achse der Form zu. |

### [`GUI/ObjetosGUI/Colliders/SettingsColliderCubo.h`](../../FunshiEngineGL/src/GUI/ObjetosGUI/Colliders/SettingsColliderCubo.h)

#### `class SettingsColliderCubo`

Inspektor-Panel für `CubeCollider`: visuelle Steuerelemente des Colliders, Radius mit Rückgängig-Verlauf und das Panel seiner lokalen Transformation.

| Funktion | Beschreibung |
|---|---|
| `void aplicarRadio(float nuevo,float anterior)` | Registriert die Radiusänderung des `CubeCollider` von `anterior` zu `nuevo` als rückgängig machbaren Befehl, wobei der Starrkörper des Objekts mit dem Editor neu aufgebaut oder, ohne Editor, die Kollisionsform invalidiert wird. |
| `explicit SettingsColliderCubo(GameObject * objeto)` | Konstruiert das Panel mit dem ersten `CubeCollider` des Objekts und erzeugt ein `SettingsTransform` für die lokale Transformation des Colliders. |
| `~SettingsColliderCubo()` | Gibt das interne `SettingsTransform` des Panels frei. |
| `void setEditor(EditorController * editor)` | Weist den `EditorController` zu, der zum Neuaufbau des Starrkörpers des Objekts verwendet wird. |
| `void showDataComponent() override` | Zeichnet die visuellen Steuerelemente des Colliders und das Radiusfeld, das den `CubeCollider` während des Ziehens live aktualisiert (wobei seine Form neu aufgebaut wird) und beim Loslassen einen einzigen Befehl registriert, wobei der Wert wiederhergestellt wird, wenn er ungültig ist; darunter wird das Panel seiner lokalen Transformation angezeigt. |
| `void alFijarObjetivo() override` | Ist die gesetzte Zielkomponente ein `CubeCollider`, übernimmt sie diesen als vom Panel bearbeiteten Collider. |
| `Component * getComponent() override` | Gibt den vom Panel bearbeiteten `CubeCollider` zurück. |

### [`GUI/ObjetosGUI/Colliders/SettingsColliderEsfera.h`](../../FunshiEngineGL/src/GUI/ObjetosGUI/Colliders/SettingsColliderEsfera.h)

#### `class SettingsColliderEsfera`

Inspektor-Panel für `EsfereCollider`: visuelle Steuerelemente des Colliders, Radius mit Rückgängig-Verlauf und das Panel seiner lokalen Transformation.

| Funktion | Beschreibung |
|---|---|
| `void aplicarRadio(float nuevo,float anterior)` | Registriert die Radiusänderung des `EsfereCollider` von `anterior` zu `nuevo` als rückgängig machbaren Befehl, wobei der Starrkörper des Objekts mit dem Editor neu aufgebaut oder, ohne Editor, die Kollisionsform invalidiert wird. |
| `explicit SettingsColliderEsfera(GameObject * objeto)` | Konstruiert das Panel mit dem ersten `EsfereCollider` des Objekts und erzeugt ein `SettingsTransform` für die lokale Transformation des Colliders. |
| `~SettingsColliderEsfera()` | Gibt das interne `SettingsTransform` des Panels frei. |
| `void setEditor(EditorController * editor)` | Weist den `EditorController` zu, der zum Neuaufbau des Starrkörpers des Objekts verwendet wird. |
| `void showDataComponent() override` | Zeichnet die visuellen Steuerelemente des Colliders und das Radiusfeld, das den `EsfereCollider` während des Ziehens live aktualisiert (wobei seine Form neu aufgebaut wird) und beim Loslassen einen einzigen Befehl registriert, wobei der Wert wiederhergestellt wird, wenn er ungültig ist; darunter wird das Panel seiner lokalen Transformation angezeigt. |
| `void alFijarObjetivo() override` | Ist die gesetzte Zielkomponente ein `EsfereCollider`, übernimmt sie diesen als vom Panel bearbeiteten Collider. |
| `Component * getComponent() override` | Gibt den vom Panel bearbeiteten `EsfereCollider` zurück. |

### [`GUI/ObjetosGUI/Colliders/SettingsColliderMalla.h`](../../FunshiEngineGL/src/GUI/ObjetosGUI/Colliders/SettingsColliderMalla.h)

#### `class SettingsColliderMalla`

Inspektor-Panel für `MallaCollider`: visuelle Steuerelemente des Colliders, konkaver Modus (nur statisch), Radius mit Rückgängig-Verlauf und das Panel seiner lokalen Transformation.

| Funktion | Beschreibung |
|---|---|
| `void aplicarRadio(float nuevo,float anterior)` | Registriert die Radiusänderung des `MallaCollider` von `anterior` zu `nuevo` als rückgängig machbaren Befehl, wobei der Starrkörper des Objekts mit dem Editor neu aufgebaut oder, ohne Editor, die Kollisionsform invalidiert wird. |
| `void aplicarConcava(bool nuevo,bool anterior)` | Registriert die Änderung des konkaven Modus des `MallaCollider` als rückgängig machbaren Befehl, wobei der Starrkörper neu erzeugt wird, wenn der Besitzer einen `RigidBody` hat, oder andernfalls die Kollisionsform invalidiert wird. |
| `explicit SettingsColliderMalla(GameObject * objeto)` | Konstruiert das Panel mit dem ersten `MallaCollider` des Objekts und erzeugt ein `SettingsTransform` für die lokale Transformation des Colliders. |
| `~SettingsColliderMalla()` | Gibt das interne `SettingsTransform` des Panels frei. |
| `void setEditor(EditorController * editor)` | Weist den `EditorController` zu, der zum Neuaufbau des Starrkörpers des Objekts verwendet wird. |
| `void showDataComponent() override` | Zeichnet die visuellen Steuerelemente des Colliders, das Kontrollkästchen für ein konkaves Mesh und das Radiusfeld, das den `MallaCollider` während des Ziehens live aktualisiert (wobei seine Form neu aufgebaut wird) und beim Loslassen einen einzigen Befehl registriert, wobei der Wert wiederhergestellt wird, wenn er ungültig ist; darunter wird das Panel seiner lokalen Transformation angezeigt. |
| `void alFijarObjetivo() override` | Ist die gesetzte Zielkomponente ein `MallaCollider`, übernimmt sie diesen als vom Panel bearbeiteten Collider. |
| `Component * getComponent() override` | Gibt den vom Panel bearbeiteten `MallaCollider` zurück. |

### [`GUI/ObjetosGUI/Colliders/SettingsColliderTerreno.h`](../../FunshiEngineGL/src/GUI/ObjetosGUI/Colliders/SettingsColliderTerreno.h)

#### `class SettingsColliderTerreno`

Inspektor-Panel für `TerrenoCollider`: visuelle Steuerelemente des Colliders, Informationen zu den Blöcken der physikalischen Terrainform, Schaltfläche zum Neuladen der Kollision und das Panel seiner lokalen Transformation.

| Funktion | Beschreibung |
|---|---|
| `explicit SettingsColliderTerreno(GameObject * objeto)` | Konstruiert das Panel mit dem ersten `TerrenoCollider` des Objekts und erzeugt ein `SettingsTransform` für die lokale Transformation des Colliders. |
| `void setEditor(EditorController * editor)` | Weist den `EditorController` zu, der zum Neuaufbau des Starrkörpers des Objekts verwendet wird. |
| `void showDataComponent() override` | Zeichnet die visuellen Steuerelemente des Colliders, einen Hilfetext mit der Anzahl der Heightfield-, Mesh- und leeren Blöcke der Form, die Schaltfläche, die die Kollision neu aufbaut (mit `refreshRigidBody` oder durch Invalidieren der Form), und die lokale Transformation. |
| `void alFijarObjetivo() override` | Ist die gesetzte Zielkomponente ein `TerrenoCollider`, übernimmt sie diesen als vom Panel bearbeiteten Collider. |
| `Component * getComponent() override` | Gibt den vom Panel bearbeiteten `TerrenoCollider` zurück. |
| `~SettingsColliderTerreno()` | Gibt das interne `SettingsTransform` des Panels frei. |

### [`GUI/ObjetosGUI/Colliders/SettingsColliderTilemap.h`](../../FunshiEngineGL/src/GUI/ObjetosGUI/Colliders/SettingsColliderTilemap.h)

#### `class SettingsColliderTilemap`

Inspektor-Panel für `TilemapCollider`: visuelle Steuerelemente des Colliders, Erläuterungstext, Schaltfläche zum Neuaufbau der Kollision aus den aktuellen Tiles und das Panel seiner lokalen Transformation.

| Funktion | Beschreibung |
|---|---|
| `explicit SettingsColliderTilemap(GameObject * objeto)` | Konstruiert das Panel mit dem ersten `TilemapCollider` des Objekts und erzeugt ein `SettingsTransform` für die lokale Transformation des Colliders. |
| `~SettingsColliderTilemap()` | Gibt das interne `SettingsTransform` des Panels frei. |
| `void setEditor(EditorController * editor)` | Weist den `EditorController` zu, der zum Neuaufbau des Starrkörpers des Objekts verwendet wird. |
| `void showDataComponent() override` | Zeichnet die visuellen Steuerelemente des Colliders, einen erklärenden Text, die Schaltfläche, die die Kollision aus den Tiles neu aufbaut (mit `refreshRigidBody` oder durch Invalidieren der Form), samt ihrem Tooltip, und die lokale Transformation. |
| `void alFijarObjetivo() override` | Ist die gesetzte Zielkomponente ein `TilemapCollider`, übernimmt sie diesen als vom Panel bearbeiteten Collider. |
| `Component * getComponent() override` | Gibt den vom Panel bearbeiteten `TilemapCollider` zurück. |

### [`GUI/ObjetosGUI/Colliders/SettingsColliderVisual.h`](../../FunshiEngineGL/src/GUI/ObjetosGUI/Colliders/SettingsColliderVisual.h)

#### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `inline void dibujar(Collider * collider)` | Zeichnet die gemeinsamen visuellen Steuerelemente eines Colliders: Kontrollkästchen für die Sichtbarkeit in der Szene, Kontrollkästchen für benutzerdefinierte Farbe und, falls aktiv, die RGBA-Farbauswahl. |

### [`GUI/ObjetosGUI/Color/SettingsColor.h`](../../FunshiEngineGL/src/GUI/ObjetosGUI/Color/SettingsColor.h)

#### `class SettingsColor`

Inspektor-Panel für die Komponente `Color`: bearbeitet die Hilfsfarbe des Objekts und wendet sie an.

| Funktion | Beschreibung |
|---|---|
| `explicit SettingsColor(GameObject * gameObject)` | Konstruiert das Panel für das angegebene Objekt und registriert `Color` als bearbeiteten Komponententyp. |
| `void showDataComponent() override` | Zeichnet die Auswahl der Hilfsfarbe des Objekts und wendet sie in jedem Frame mit `setColor` an. |
| `Component * getComponent() override` | Gibt die vom Panel bearbeitete Komponente `Color` zurück: die vom Inspektor festgelegte oder, falls keine vorhanden ist, die erste dieses Typs im Objekt. |

### [`GUI/ObjetosGUI/Efectos/SettingsEfectoPantalla.h`](../../FunshiEngineGL/src/GUI/ObjetosGUI/Efectos/SettingsEfectoPantalla.h)

#### `class SettingsEfectoPantalla`

Inspektor-Panel für `EfectoPantalla`: shader des Effekts, Kamera- oder Zonenmodus (Form, Größe und Überblendabstand), Kamera, Intensität, Reihenfolge, Priorität, Überblendungen, Vorschau im Editor und die Parameter, die sich aus den Uniforms des Fragment-shaders ergeben. Jede Einstellung wird als Rückgängig-Schritt registriert.

| Funktion | Beschreibung |
|---|---|
| `SettingsEfectoPantalla(GameObject * objeto,EditorController * editor)` | Konstruiert das Panel für das angegebene Objekt, registriert `EfectoPantalla` als bearbeiteten Typ und speichert den Editor, der zum Rückgängigmachen und zum Auflisten von Kameras verwendet wird. |
| `void showDataComponent() override` | Zeichnet alle Felder des Effekts über seinen Daten; bei einer erkannten Änderung wird der vorherige Zustand gespeichert und, sobald kein Steuerelement mehr aktiv ist, als einzelner Rückgängig-Befehl registriert. |
| `Component * getComponent() override` | Gibt die vom Panel bearbeitete Komponente `EfectoPantalla` zurück: die vom Inspektor festgelegte oder, falls keine vorhanden ist, die erste dieses Typs im Objekt. |
| `void releerUniforms(const std::string & ruta)` | Liest das Fragment erneut und reflektiert seine Uniforms nur, wenn sich der Pfad oder das Änderungsdatum der Datei geändert hat; kann es nicht gelesen werden, bleibt die Liste leer und das Lesen wird als fehlgeschlagen markiert. |
| `bool editarCamara(funshi::escena::EfectoPantalla & d)` | Zeichnet das Kombinationsfeld mit der aktiven Kamera und den Objekten der Szene, die `CameraComponent` besitzen, und weist darauf hin, wenn die gespeicherte Kamera nicht existiert. Gibt `true` zurück, wenn sich die Auswahl geändert hat. |
| `bool editarParametros(funshi::escena::EfectoPantalla & d)` | Synchronisiert die Parameter mit den Uniforms des Shaders (oder zeigt einen Fehler an, wenn er nicht gelesen wird) und zeichnet einen Abschnitt mit einem Feld pro Parameter je nach Typ: Gleitkomma, Vektor, Farbe oder Bild. Gibt `true` zurück, wenn sich etwas geändert hat. |
| `void registrarCambio(EfectoPantalla & efecto)` | Registriert den Übergang von den vor der Änderung gespeicherten Daten zu den aktuellen Daten des Effekts als rückgängig machbaren Befehl, wobei die Komponente beim Anwenden neu lokalisiert wird. |

### [`GUI/ObjetosGUI/Efectos/SettingsEfectoPantalla.cpp`](../../FunshiEngineGL/src/GUI/ObjetosGUI/Efectos/SettingsEfectoPantalla.cpp)

#### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `bool esImagen(const std::string & ruta)` | Gibt an, ob die Endung von `ruta` `.png`, `.jpg`, `.jpeg`, `.bmp` oder `.tga` ist. |

### [`GUI/ObjetosGUI/Escena/SettingsPropiedadesEscena.h`](../../FunshiEngineGL/src/GUI/ObjetosGUI/Escena/SettingsPropiedadesEscena.h)

#### `class SettingsPropiedadesEscena`

Inspektor-Panel für `PropiedadesEscena` der Wurzel: in 3D Umgebungslicht und Nebel; in 2D eigene Hintergrundfarbe; in beiden die Schwerkraft. Jeder vollständige Ziehvorgang wird als eine einzige rückgängig machbare Änderung registriert.

| Funktion | Beschreibung |
|---|---|
| `SettingsPropiedadesEscena(GameObject * raiz,EditorController * editor,DimensionProyecto dimension)` | Konstruiert das Panel für die Szenenwurzel mit dem Editor und der Projektdimension und registriert `PropiedadesEscena` als bearbeiteten Typ. |
| `void showDataComponent() override` | Zeichnet die Felder der Eigenschaften je nach Dimension und führt, sobald keine Steuerelemente mehr aktiv sind, einen `AjustarPropiedadesEscenaComando` mit dem vorherigen und dem aktuellen Zustand aus. |
| `Component * getComponent() override` | Gibt die vom Panel bearbeitete Komponente `PropiedadesEscena` zurück: die vom Inspektor festgelegte oder, falls keine vorhanden ist, die erste dieses Typs im Objekt. |

### [`GUI/ObjetosGUI/Grid/SettingsGrid.h`](../../FunshiEngineGL/src/GUI/ObjetosGUI/Grid/SettingsGrid.h)

#### `class SettingsGrid`

Inspektor-Panel für `Grid`: Sichtbarkeit und Farbe des unendlichen Gitters, mit einem Hinweis auf seine feste Dichte.

| Funktion | Beschreibung |
|---|---|
| `explicit SettingsGrid(GameObject * gameObject)` | Konstruiert das Panel für das angegebene Objekt und registriert `Grid` als bearbeiteten Komponententyp. |
| `void showDataComponent() override` | Zeichnet das Sichtbarkeits-Kontrollkästchen und die Farbauswahl des Rasters sowie einen Informationshinweis. |
| `Component * getComponent() override` | Gibt die vom Panel bearbeitete Komponente `Grid` zurück: die vom Inspektor festgelegte oder, falls keine vorhanden ist, die erste dieses Typs im Objekt. |

### [`GUI/ObjetosGUI/Interface/SettingsInterface.h`](../../FunshiEngineGL/src/GUI/ObjetosGUI/Interface/SettingsInterface.h)

#### `class SettingsInterface`

Inspektor-Panel für `InterfaceComponent`: HTML-Datei der Oberfläche, Anker, Versatz, automatische oder feste Größe und Z-Reihenfolge, mit dem Aktiv-Kontrollkästchen in der Kopfzeile und einer Ziehquelle, um die Oberfläche einem Skriptfeld zuzuweisen.

| Funktion | Beschreibung |
|---|---|
| `explicit SettingsInterface(GameObject * gameObject)` | Konstruiert das Panel für das angegebene Objekt und registriert `InterfaceComponent` als bearbeiteten Komponententyp. |
| `void showDataComponent() override` | Zeichnet das Feld der `.html`-Datei, den Anker, den Versatz, die automatische oder manuelle Größe, den Z-Wert und eine Schaltfläche, die als Ziehquelle `COMPONENTE_INTERFAZ` mit dem Namen des Objekts dient. |
| `bool tieneActivoEnCabecera() override` | Gibt `true` zurück, wenn das Objekt eine `InterfaceComponent` hat. |
| `bool activoEnCabecera() override` | Gibt `true` zurück, wenn das `InterfaceComponent` existiert und aktiv ist. |
| `void fijarActivoEnCabecera(bool activo) override` | Aktiviert oder deaktiviert die bearbeitete `InterfaceComponent`. |
| `Component * getComponent() override` | Gibt die vom Panel bearbeitete Komponente `InterfaceComponent` zurück: die vom Inspektor festgelegte oder, falls keine vorhanden ist, die erste dieses Typs im Objekt. |

### [`GUI/ObjetosGUI/Interface/SettingsInterface.cpp`](../../FunshiEngineGL/src/GUI/ObjetosGUI/Interface/SettingsInterface.cpp)

#### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `bool esHtml(const std::string & ruta)` | Gibt `true` zurück, wenn der Pfad ohne Unterscheidung der Groß- und Kleinschreibung auf `.html` endet. |

### [`GUI/ObjetosGUI/Interfaz/SettingsCanvasUI.h`](../../FunshiEngineGL/src/GUI/ObjetosGUI/Interfaz/SettingsCanvasUI.h)

#### `class SettingsComponenteUI`

Basis-Template der Panels für die UI-Komponenten des Canvas: registriert den Typ `C`, gibt seine Komponente zurück und delegiert das Zeichnen an die virtuelle Methode `dibujar(C&)`, die jede abgeleitete Klasse implementiert.

| Funktion | Beschreibung |
|---|---|
| `virtual void dibujar(C & componente) = 0` | Rein virtuelle Methode, die die Felder der empfangenen UI-Komponente zeichnet. |
| `explicit SettingsComponenteUI(GameObject * objeto)` | Konstruiert das Panel für das angegebene Objekt und registriert den Typ `C` als bearbeitete Komponente. |
| `Component * getComponent() override` | Gibt die vom Panel bearbeitete Komponente vom Typ `C` zurück. |
| `void showDataComponent() override` | Existiert die Komponente vom Typ `C`, wird sie mit `dibujar` gezeichnet. |

#### `class SettingsCanvas`

Inspektor-Panel für `Canvas`: Zeichenmodus (Bildschirm, Kamera oder Welt), Kamera und Ebenenabstand, Pixel pro Einheit, Reihenfolge, Skalierungsmodus mit festem Faktor oder Referenzauflösung und Mischung sowie eine Ziehquelle, um ihn Skripten zuzuweisen.

| Funktion | Beschreibung |
|---|---|
| `SettingsCanvas(GameObject * objeto,EditorController * editor)` | Konstruiert das Panel des `Canvas` und speichert den Editor, der dazu dient, die Kameras der Szene anzubieten (kann `nullptr` sein). |
| `void dibujar(Canvas & canvas) override` | Zeichnet die Ziehquelle `COMPONENTE_INTERFAZ`, den Zeichenmodus mit seinen spezifischen Feldern (Kamera und Abstand oder Pixel pro Einheit), die Reihenfolge und die Skalierung, wobei jeder Wert auf seinen Bereich begrenzt wird. |
| `void editarCamara(funshi::escena::Canvas & datos)` | Zeichnet das Kombinationsfeld mit der aktiven Kamera und den Kameras der Szene nach Namen, meldet die Bearbeitung bei einer Änderung und weist darauf hin, wenn die gespeicherte Kamera nicht existiert. |

#### `class SettingsRectTransformUI`

Inspektor-Panel für `RectTransformUI`: Voreinstellungen für Anker und Pivot, Position, Größe, minimaler und maximaler Anker und Pivot.

| Funktion | Beschreibung |
|---|---|
| `void dibujar(RectTransformUI & rect) override` | Weist darauf hin, wenn das Objekt nicht in einem `Canvas` liegt, zeichnet das Kombinationsfeld der Voreinstellungen (neun Positionen oder Strecken), das Anker und Pivot neu schreibt, sowie die auf `[0, 1]` begrenzten Felder für Position, Größe, Anker und Pivot. |

#### `class SettingsImagenUI`

Inspektor-Panel für `ImagenUI`: Textur, Farbe und Mausblockierung.

| Funktion | Beschreibung |
|---|---|
| `void dibujar(ImagenUI & imagen) override` | Zeigt die Hinweise des Elements an und zeichnet das Bildfeld, die RGBA-Farbe und das Kontrollkästchen für Mausblockierung. |

#### `class SettingsPanelUI`

Inspektor-Panel für `PanelUI`: Farbe und Mausblockierung.

| Funktion | Beschreibung |
|---|---|
| `void dibujar(PanelUI & panel) override` | Zeigt die Hinweise des Elements an und zeichnet die RGBA-Farbe und das Kontrollkästchen für Mausblockierung. |

#### `class SettingsTextoUI`

Inspektor-Panel für `TextoUI`: Text, Schriftgröße, Farbe, Ausrichtung und Zeilenumbruch.

| Funktion | Beschreibung |
|---|---|
| `void dibujar(TextoUI & texto) override` | Zeigt die Hinweise des Elements an und zeichnet den mehrzeiligen Text, die Schriftgröße (auf 4..512 begrenzt), die Farbe, die Ausrichtung und das Kontrollkästchen für den Zeilenumbruch. |

#### `class SettingsBotonUI`

Inspektor-Panel für `BotonUI`: Interaktivität und Farben für normal, beim Überfahren und gedrückt.

| Funktion | Beschreibung |
|---|---|
| `void dibujar(BotonUI & boton) override` | Zeigt die Hinweise des Elements an und zeichnet das Kontrollkästchen für Interaktivität, die drei Zustandsfarben und einen Hilfehinweis. |

#### `class SettingsGrupoUI`

Inspektor-Panel für `GrupoUI`: Alpha der Gruppe, Interaktivität und Mausblockierung.

| Funktion | Beschreibung |
|---|---|
| `void dibujar(GrupoUI & grupo) override` | Zeichnet den Alpha-Schieberegler der Gruppe (auf 0..1 begrenzt) und die Kontrollkästchen für Interaktivität und Mausblockierung. |

#### `class SettingsDeslizadorUI`

Inspektor-Panel für `DeslizadorUI`: Interaktivität, Minimum, Maximum, Wert, Schrittweite sowie Farben für Hintergrund, Füllung und Knopf.

| Funktion | Beschreibung |
|---|---|
| `void dibujar(DeslizadorUI & deslizador) override` | Zeigt die Hinweise des Elements an und zeichnet interaktiv, Minimum und Maximum (wobei das Maximum nie kleiner als das Minimum ist), den auf den Bereich begrenzten Wert, die nicht negative Schrittweite und die drei Farben. |

#### `class SettingsCasillaUI`

Inspektor-Panel für `CasillaUI`: Aktivierungszustand, Interaktivität, Text, Schriftgröße sowie Farben für Hintergrund, Häkchen und Text.

| Funktion | Beschreibung |
|---|---|
| `void dibujar(CasillaUI & casilla) override` | Zeigt die Hinweise des Elements an und zeichnet die Kontrollkästchen für markiert und interaktiv, den Text, die begrenzte Schriftgröße sowie die Farben für Hintergrund, Markierung und Text. |

#### `class SettingsDesplegableUI`

Inspektor-Panel für `DesplegableUI`: Interaktivität, Optionen, ausgewählter Index, Schriftgröße sowie Farben für Hintergrund, Liste, Hervorhebung und Text.

| Funktion | Beschreibung |
|---|---|
| `void dibujar(DesplegableUI & desplegable) override` | Zeigt die Hinweise des Elements an und zeichnet interaktiv, die Optionen als mehrzeiligen Text (eine pro Zeile, ohne Leerzeilen), den auf die Optionen begrenzten ausgewählten Index, die Schriftgröße und die vier Farben. |

### [`GUI/ObjetosGUI/Interfaz/SettingsCanvasUI.cpp`](../../FunshiEngineGL/src/GUI/ObjetosGUI/Interfaz/SettingsCanvasUI.cpp)

#### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `void avisosElemento(GameObject * objeto)` | Zeigt Hinweise an, wenn sich das Objekt nicht innerhalb eines `Canvas` befindet oder kein `RectTransformUI` hat. |
| `bool campoComboByte(const char * etiqueta,std::uint8_t & valor,const Texto * opciones,int cantidad)` | Zeichnet eine Kombobox mit bis zu 8 übersetzten Optionen über einen Ein-Byte-Wert. Gibt `true` zurück, wenn sich die Auswahl geändert hat. |
| `void campoFraccion2(const char * etiqueta,float * v)` | Zeichnet ein Feld mit zwei Komponenten und begrenzt beim Bearbeiten beide Werte auf den Bereich `[0, 1]`. |

### [`GUI/ObjetosGUI/Interfaz/SettingsInterfazGrafica.h`](../../FunshiEngineGL/src/GUI/ObjetosGUI/Interfaz/SettingsInterfazGrafica.h)

#### `class SettingsInterfazGrafica`

Inspektor-Panel für `InterfazGrafica`: Z-Reihenfolge, Liste der Ebenen Nativ, Web und Kotlin zum Hinzufügen, Ordnen, Aktivieren und Konfigurieren, Bearbeitung der ausgewählten Ebene und des gemeinsamen Schlüssel-Wert-Zustands, mit dem Aktiv-Kontrollkästchen in der Kopfzeile.

| Funktion | Beschreibung |
|---|---|
| `explicit SettingsInterfazGrafica(GameObject * gameObject)` | Konstruiert das Panel für das angegebene Objekt und registriert `InterfazGrafica` als bearbeiteten Komponententyp. |
| `void showDataComponent() override` | Zeichnet die Z-Reihenfolge, den Ebenenabschnitt mit seinen Aktionen und Schaltflächen zum Hinzufügen von Ebenen, den Abschnitt der ausgewählten Ebene (Widgets der nativen Leinwand, HTML-Datei und Größe der Webansicht oder Kotlin-Skript, -Klasse und -Neuladen) und den Abschnitt des gemeinsamen Zustands. |
| `bool tieneActivoEnCabecera() override` | Gibt `true` zurück, wenn das Objekt eine `InterfazGrafica` hat. |
| `bool activoEnCabecera() override` | Gibt `true` zurück, wenn die `InterfazGrafica` existiert und aktiv ist. |
| `void fijarActivoEnCabecera(bool activo) override` | Aktiviert oder deaktiviert die bearbeitete `InterfazGrafica`. |
| `Component * getComponent() override` | Gibt die vom Panel bearbeitete Komponente `InterfazGrafica` zurück: die vom Inspektor festgelegte oder, falls keine vorhanden ist, die erste dieses Typs im Objekt. |

### [`GUI/ObjetosGUI/Interfaz/SettingsInterfazGrafica.cpp`](../../FunshiEngineGL/src/GUI/ObjetosGUI/Interfaz/SettingsInterfazGrafica.cpp)

#### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `bool terminaEn(const std::string & ruta,const char * extension)` | Gibt `true` zurück, wenn die Endung des Pfads in Kleinbuchstaben gleich `extension` ist. |
| `bool editarTexto(const char * etiqueta,std::string & valor,char * buffer,std::size_t tamano)` | Zeichnet ein Textfeld über eine Zeichenkette unter Verwendung des angegebenen Puffers. Gibt `true` zurück und aktualisiert `valor`, wenn bearbeitet wurde. |
| `int filaCapa(CapaInterfaz & capa,bool seleccionada,bool primera,bool ultima)` | Zeichnet die Zeile einer Ebene mit Aktiv-Kontrollkästchen, auswählbarem Namen mit Typ, ID und z sowie Schaltflächen zum Hoch- und Runterschieben und Entfernen. Gibt 0 zurück, wenn sie ausgewählt wurde, 1 für hoch, 2 für runter, 3 für entfernen oder -1, wenn keine Aktion erfolgte. |

### [`GUI/ObjetosGUI/Light/SettingsLight.h`](../../FunshiEngineGL/src/GUI/ObjetosGUI/Light/SettingsLight.h)

#### `class SettingsLight`

Inspektor-Panel für `Light`: Lichttyp, diffuse, Umgebungs- und spekulare Farbe, Cutoff-Winkel für Spotlichter und Abschwächung für nicht gerichtete Lichter.

| Funktion | Beschreibung |
|---|---|
| `explicit SettingsLight(GameObject * gameObject)` | Konstruiert das Panel für das angegebene Objekt und registriert `Light` als bearbeiteten Komponententyp. |
| `void showDataComponent() override` | Zeichnet den Lichttyp, die drei Farben, den Cutoff-Winkel bei einem Spotlicht und, falls es nicht gerichtet ist, einen Abschnitt mit der konstanten, linearen und quadratischen Abschwächung. |
| `Component * getComponent() override` | Gibt die vom Panel bearbeitete Komponente `Light` zurück: die vom Inspektor festgelegte oder, falls keine vorhanden ist, die erste dieses Typs im Objekt. |

### [`GUI/ObjetosGUI/Material/EditorMaterialGUI.h`](../../FunshiEngineGL/src/GUI/ObjetosGUI/Material/EditorMaterialGUI.h)

#### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `bool dibujarEditorMaterial(Material & material,int & presetAplicado,IPreviewMaterial * preview=nullptr,const std::string & clave=std::string (),const EntornoPanel * entorno=nullptr)` | Zeichnet den Editor eines Materials: Voreinstellung, Farben für Diffus, Umgebung, Spekular und Emission, Glanz, Doppelseitigkeit, Deckkraft, Transparenzmodus mit Cutoff-Schwellenwert, die vier Texturmaps und benutzerdefinierte Shader; ist `preview` verfügbar, wird die Beispielkugel von `clave` ungültig gemacht, neu gerendert und angezeigt. Gibt `true` zurück, wenn sich das Material geändert hat. |

### [`GUI/ObjetosGUI/Material/SettingsMaterial.h`](../../FunshiEngineGL/src/GUI/ObjetosGUI/Material/SettingsMaterial.h)

#### `class SettingsMaterial`

Inspektor-Panel für `Material`: delegiert an `dibujarEditorMaterial` mit einer optionalen, über die ID des Objekts identifizierten Vorschau.

| Funktion | Beschreibung |
|---|---|
| `SettingsMaterial(GameObject * gameObject,IPreviewMaterial * preview=nullptr)` | Konstruiert das Panel für das angegebene Objekt mit der optionalen Vorschau und registriert `Material` als bearbeiteten Typ. |
| `~SettingsMaterial()` | Destruktor; gibt keine eigenen Ressourcen frei. |
| `void showDataComponent() override` | Zeichnet den Materialeditor des Objekts mit dem Vorschauschlüssel `material:<id>`. |
| `Component * getComponent() override` | Gibt die vom Panel bearbeitete Komponente `Material` zurück: die vom Inspektor festgelegte oder, falls keine vorhanden ist, die erste dieses Typs im Objekt. |

### [`GUI/ObjetosGUI/Materiales/SettingsMateriales.h`](../../FunshiEngineGL/src/GUI/ObjetosGUI/Materiales/SettingsMateriales.h)

#### `class SettingsMateriales`

Inspektor-Panel für `Materiales`, die Materialien pro Mesh-Region: synchronisiert die Regionen mit den Sub-Meshes des `Model`, ermöglicht das Hinzufügen und Entfernen von Regionen und bearbeitet das Material jeder Region mit `dibujarEditorMaterial`.

| Funktion | Beschreibung |
|---|---|
| `SettingsMateriales(GameObject * gameObject,EditorController * editor,IPreviewMaterial * preview=nullptr)` | Konstruiert das Panel mit dem Objekt, dem Editor (um das Mesh aus dem `AssetManager` zu beziehen) und der optionalen Vorschau und registriert `Materiales` als bearbeiteten Typ. |
| `~SettingsMateriales()` | Destruktor; gibt keine eigenen Ressourcen frei. |
| `void showDataComponent() override` | Zeichnet einen Hinweis, die Schaltfläche, die die Regionen mit den Materialnamen der Teil-Meshes des Modells synchronisiert, das Feld zum Hinzufügen einer neuen Region mit seiner Ergebnismeldung und einen Abschnitt pro Region mit ihrem Materialeditor und der Schaltfläche zum Entfernen. |
| `Component * getComponent() override` | Gibt die vom Panel bearbeitete Komponente `Materiales` zurück: die vom Inspektor festgelegte oder, falls keine vorhanden ist, die erste dieses Typs im Objekt. |

### [`GUI/ObjetosGUI/Model/SettingsModel.h`](../../FunshiEngineGL/src/GUI/ObjetosGUI/Model/SettingsModel.h)

#### `class SettingsModel`

Inspektor-Panel für `Model`: per Ziehen oder Projektauswahl zuweisbares Mesh, Zeichenebene, Render-Priorität, Impostor-Modus und die Abmessungen der Bounding Box, mit rückgängig machbaren Änderungen.

| Funktion | Beschreibung |
|---|---|
| `void asignarRuta(const std::string & ruta)` | Weist dem `Model` den Mesh-Pfad als rückgängig machbaren Befehl zu; ignoriert ihn, wenn er dem aktuellen entspricht oder Assimp sein Format nicht lesen kann, und meldet dies in `stderr`. |
| `explicit SettingsModel(GameObject * objeto)` | Konstruiert das Panel mit dem ersten `Model` des Objekts und registriert es als bearbeiteten Typ. |
| `void showDataComponent() override` | Zeichnet das Mesh-Feld (mit Ablegen und einer nach Assimp-Formaten gefilterten Auswahl), die Zeichenebene, die Render-Priorität und den Impostor-Modus als rückgängig machbare Befehle sowie die Abmessungen und den Mittelpunkt der Bounding Box, falls verfügbar. |
| `void alFijarObjetivo() override` | Ist die gesetzte Zielkomponente ein `Model`, übernimmt sie dieses als vom Panel bearbeitetes Modell. |
| `Component * getComponent() override` | Gibt das vom Panel bearbeitete `Model` zurück. |

### [`GUI/ObjetosGUI/Particulas/SettingsAnimadorEsqueletico.h`](../../FunshiEngineGL/src/GUI/ObjetosGUI/Particulas/SettingsAnimadorEsqueletico.h)

#### `class SettingsAnimadorEsqueletico`

Inspektor-Panel für `AnimadorEsqueletico`: Wiedergabe, Schleife, Geschwindigkeit, Blending-Dauer, Root Motion, ausgeblendete Knochen, aktiver Clip, Zustandsdiagramm und Zugriff auf den Tab Animationen.

| Funktion | Beschreibung |
|---|---|
| `explicit SettingsAnimadorEsqueletico(GameObject * gameObject)` | Konstruiert das Panel für das angegebene Objekt und registriert `AnimadorEsqueletico` als bearbeiteten Komponententyp. |
| `void showDataComponent() override` | Zeichnet die Wiedergabesteuerung und die ausgeblendeten Knochen; hat das `Model` des Objekts ein Skelett mit Clips, wird eine Combo-Box mit Clips (mit Knochen-, Clip- und Zeitdaten) angeboten, andernfalls ein Freitextfeld. Enthält Zurücksetzen, das Zustandsdiagramm mit seinem Zustand oder Fehler und die Schaltfläche, die `AbrirEnAnimaciones` veröffentlicht; markiert das Objekt bei jeder Änderung als geändert. |
| `Component * getComponent() override` | Gibt die vom Panel bearbeitete Komponente `AnimadorEsqueletico` zurück: die vom Inspektor festgelegte oder, falls keine vorhanden ist, die erste dieses Typs im Objekt. |

### [`GUI/ObjetosGUI/Particulas/SettingsAnimadorEsqueletico.cpp`](../../FunshiEngineGL/src/GUI/ObjetosGUI/Particulas/SettingsAnimadorEsqueletico.cpp)

#### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `bool esGrafoJson(const std::string & ruta)` | Gibt an, ob `ruta` nicht leer ist und die Endung `.json` hat (ohne Unterscheidung von Groß- und Kleinschreibung), das Format des Animationszustandsgraphen. |

### [`GUI/ObjetosGUI/Particulas/SettingsAnimadorTransform.h`](../../FunshiEngineGL/src/GUI/ObjetosGUI/Particulas/SettingsAnimadorTransform.h)

#### `class SettingsAnimadorTransform`

Inspektor-Panel für `AnimadorTransform`: Wiedergabe, Schleife, Geschwindigkeit, Clip `.anim.json` mit seiner Zeit und Neustart, Zustandsdiagramm und Zugriff auf den Tab Animationen.

| Funktion | Beschreibung |
|---|---|
| `explicit SettingsAnimadorTransform(GameObject * gameObject)` | Konstruiert das Panel für das angegebene Objekt und registriert `AnimadorTransform` als bearbeiteten Komponententyp. |
| `void showDataComponent() override` | Zeichnet die Wiedergabesteuerung, das Clip-Feld (per Ablegen oder Auswahl, relativ gespeichert), die Clip-Informationen mit bearbeitbarer Zeit und Zurücksetzen (wobei die Pose auf das Objekt angewendet wird) oder dessen Fehler, das Zustandsdiagramm und die Schaltfläche, die `AbrirEnAnimaciones` veröffentlicht. |
| `Component * getComponent() override` | Gibt die vom Panel bearbeitete Komponente `AnimadorTransform` zurück: die vom Inspektor festgelegte oder, falls keine vorhanden ist, die erste dieses Typs im Objekt. |

### [`GUI/ObjetosGUI/Particulas/SettingsAnimadorTransform.cpp`](../../FunshiEngineGL/src/GUI/ObjetosGUI/Particulas/SettingsAnimadorTransform.cpp)

#### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `bool esClipJson(const char * ruta)` | Gibt `true` zurück, wenn der Pfad weder null noch leer ist und seine Erweiterung ohne Unterscheidung der Groß- und Kleinschreibung `.json` ist. |

### [`GUI/ObjetosGUI/Particulas/SettingsEmisorParticulas.h`](../../FunshiEngineGL/src/GUI/ObjetosGUI/Particulas/SettingsEmisorParticulas.h)

#### `class SettingsEmisorParticulas`

Inspektor-Panel für `EmisorParticulas`: aktiv, Partikel pro Sekunde, Bereiche für Lebensdauer, Geschwindigkeit und Größe, Farbe, Richtung, Streuung, Schwerkraft, Reibung, Rotation, JSON-Effektprofil und Partikeltextur.

| Funktion | Beschreibung |
|---|---|
| `explicit SettingsEmisorParticulas(GameObject * gameObject)` | Konstruiert das Panel für das angegebene Objekt und registriert `EmisorParticulas` als bearbeiteten Komponententyp. |
| `void showDataComponent() override` | Zeichnet die Parameter des Emitters über `ParametrosEmisor`, das Feld des Effektprofils mit seinem Fehler oder geladenen Namen und das Feld der Partikeltextur. |
| `Component * getComponent() override` | Gibt die vom Panel bearbeitete Komponente `EmisorParticulas` zurück: die vom Inspektor festgelegte oder, falls keine vorhanden ist, die erste dieses Typs im Objekt. |

### [`GUI/ObjetosGUI/Particulas/SettingsEmisorParticulas.cpp`](../../FunshiEngineGL/src/GUI/ObjetosGUI/Particulas/SettingsEmisorParticulas.cpp)

#### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `bool esPerfilJson(const std::string & ruta)` | Gibt `true` zurück, wenn die Erweiterung des Pfads ohne Unterscheidung der Groß- und Kleinschreibung `.json` ist. |

### [`GUI/ObjetosGUI/Particulas/SettingsSocketHueso.h`](../../FunshiEngineGL/src/GUI/ObjetosGUI/Particulas/SettingsSocketHueso.h)

#### `class SettingsSocketHueso`

Inspektor-Panel für `SocketHueso`: Aktivierung und Name des Knochens, an dem es verankert wird.

| Funktion | Beschreibung |
|---|---|
| `explicit SettingsSocketHueso(GameObject * gameObject)` | Konstruiert das Panel für das angegebene Objekt und registriert `SocketHueso` als bearbeiteten Komponententyp. |
| `void showDataComponent() override` | Zeichnet das Aktiv-Kontrollkästchen und das Textfeld für den Namen des Knochens. |
| `Component * getComponent() override` | Gibt die vom Panel bearbeitete Komponente `SocketHueso` zurück: die vom Inspektor festgelegte oder, falls keine vorhanden ist, die erste dieses Typs im Objekt. |

### [`GUI/ObjetosGUI/RigidBody/SettingsRigidBody.h`](../../FunshiEngineGL/src/GUI/ObjetosGUI/RigidBody/SettingsRigidBody.h)

#### `class SettingsRigidBody`

Inspektor-Panel für `RigidBody`: Masse, Schwerkraft und ihre Skalierung, Reibung, Sensor, Kollisionsebene, CCD-Modus, Möglichkeit zum Schlafen und Sperren der Positions- und Rotationsachsen, mit dem Aktiv-Kontrollkästchen in der Kopfzeile.

| Funktion | Beschreibung |
|---|---|
| `explicit SettingsRigidBody(GameObject * objeto)` | Konstruiert das Panel mit dem ersten `RigidBody` des Objekts und registriert es als bearbeiteten Typ. |
| `void setEditor(EditorController * editor)` | Weist den `EditorController` zu, der zum Neuaufbau des Körpers verwendet wird, wenn er von statisch zu dynamisch wechselt oder umgekehrt. |
| `void showDataComponent() override` | Zeichnet die Felder des Starrkörpers; wechselt die Masse zwischen 0 (statisch) und einem positiven Wert, wird der Körper mit `refreshRigidBody` neu aufgebaut. |
| `bool tieneActivoEnCabecera() override` | Gibt `true` zurück, wenn das Panel einen `RigidBody` hat. |
| `bool activoEnCabecera() override` | Gibt `true` zurück, wenn der `RigidBody` existiert und aktiv ist. |
| `void fijarActivoEnCabecera(bool activo) override` | Aktiviert oder deaktiviert den bearbeiteten `RigidBody`. |
| `void alFijarObjetivo() override` | Ist die gesetzte Zielkomponente ein `RigidBody`, übernimmt sie diesen als vom Panel bearbeiteten Körper. |
| `Component * getComponent() override` | Gibt den vom Panel bearbeiteten `RigidBody` zurück. |

### [`GUI/ObjetosGUI/Script/SettingsScript.h`](../../FunshiEngineGL/src/GUI/ObjetosGUI/Script/SettingsScript.h)

#### `class SettingsScript`

Inspektor-Panel für `Script`: Umbenennen der Komponente, Quelltext des Skripts (`.cpp`, `.java`, `.rs` oder `.kt`) mit Neukompilierung und Bearbeitung der reflektierten serialisierten Felder (Skalare, Referenzen, Listen und Gruppen).

| Funktion | Beschreibung |
|---|---|
| `explicit SettingsScript(Script * script)` | Konstruiert das Panel für das angegebene `Script` und registriert es als bearbeiteten Typ. |
| `void iniciarEdicionNombre()` | Kopiert den aktuellen Namen der Komponente in den Bearbeitungspuffer und aktiviert den Umbenennungsmodus. |
| `bool estaEditandoNombre() const` | Gibt `true` zurück, wenn sich das Panel im Umbenennungsmodus befindet. |
| `void showDataComponent() override` | Zeichnet die Umbenennung, falls aktiv, das Feld der Skriptquelle (beim Ablegen oder Auswählen wird der Pfad gesetzt und das Laden auf den nächsten Frame verschoben), die Neukompilierung per Doppelklick oder Schaltfläche und einen Editor für jedes reflektierte Feld je nach Typ, wobei die Änderungen in die laufende Instanz geschrieben werden. |
| `void alFijarObjetivo() override` | Ist die gesetzte Zielkomponente ein `Script`, übernimmt sie dieses als vom Panel bearbeitetes Skript. |
| `Component * getComponent() override` | Gibt das vom Panel bearbeitete `Script` zurück. |

### [`GUI/ObjetosGUI/Script/SettingsScriptCampos.cpp`](../../FunshiEngineGL/src/GUI/ObjetosGUI/Script/SettingsScriptCampos.cpp)

#### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `bool campoReferencia(std::string & nombre,const char * vacio,const char * ayuda)` | Zeichnet ein Referenzfeld ohne Beschriftung mit dem gespeicherten Namen oder dem Leertext und einem Menü zum Entfernen. Gibt `true` zurück, wenn eine vorhandene Referenz entfernt wurde. |

### [`GUI/ObjetosGUI/Script/SettingsScriptDetalle.h`](../../FunshiEngineGL/src/GUI/ObjetosGUI/Script/SettingsScriptDetalle.h)

#### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `bool editarReferenciaObjeto(std::string & nombre)` | Zeichnet ein Objektreferenzfeld, das aus der Hierarchie gezogene Objekte (`ENTITY_NODE`) akzeptiert und deren Namen speichert. Gibt `true` zurück, wenn sich die Referenz geändert hat. |
| `bool editarReferenciaComponente(std::string & nombre,const std::string & tipo)` | Zeichnet ein Komponentenreferenzfeld, das das Ziehen von `COMPONENTE_INTERFAZ` akzeptiert, wenn `tipo` `InterfaceComponent` oder `Canvas` ist, und den Namen des Besitzerobjekts speichert. Gibt `true` zurück, wenn es sich geändert hat. |
| `bool editarScalar(ReflejoScripts::ValorCampo & valor,const ReflejoScripts::DefCampo * def=nullptr)` | Zeichnet ohne Beschriftung das Widget eines reflektierten Werts je nach Typ: Ganzzahl, Gleitkomma oder Double (Schieberegler, wenn `def` einen Bereich hat), boolesch, Text, Vektor 3 oder Objektreferenz. Gibt `true` zurück, wenn `valor` geändert wurde. |
| `bool etiquetaElemento(int indice)` | Zeichnet in der Beschriftungsspalte den Index eines Listenelements und eine Schaltfläche zum Entfernen und belässt den Cursor in der Wertspalte. Gibt `true` zurück, wenn Entfernen gedrückt wurde. |

### [`GUI/ObjetosGUI/Script/SettingsScriptGUI.cpp`](../../FunshiEngineGL/src/GUI/ObjetosGUI/Script/SettingsScriptGUI.cpp)

#### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `bool esFuenteScript(const std::string & ruta)` | Gibt `true` zurück, wenn die Erweiterung des Pfads `.cpp`, `.java`, `.rs` oder `.kt` ist. |
| `template<typename T,typename Editar> bool editarLista(const std::string & nombre,std::vector<T> & lista,const T & nuevo,Editar editar)` | Zeichnet eine Liste eines serialisierten Felds als Abschnitt mit ihrer Anzahl, einer mit `editar` bearbeiteten Zeile pro Element und einer Schaltfläche zum Entfernen sowie einer Schaltfläche, um `nuevo` am Ende hinzuzufügen. Gibt `true` zurück, wenn sich die Liste geändert hat. |
| `bool editarGrupo(const std::vector<ReflejoScripts::DefCampo> & subcampos,std::vector<ReflejoScripts::ValorCampo> & valores)` | Zeichnet eine Zeile pro Unterfeld der Gruppe mit dessen Namen und seinem mit `editarScalar` bearbeiteten Wert. Gibt `true` zurück, wenn sich ein Wert geändert hat. |

### [`GUI/ObjetosGUI/SelectorArchivoProyecto.h`](../../FunshiEngineGL/src/GUI/ObjetosGUI/SelectorArchivoProyecto.h)

#### `class SelectorArchivoProyecto`

Popup, das die Projektdateien auflistet, die einen Filter passieren (bis zu `kMaximo`), mit Symbol, relativem Pfad und Suchfeld, und den ausgewählten Pfad zurückgibt. Wird von den Asset-Feldern der Inspektor-Panels aus verwendet.

| Funktion | Beschreibung |
|---|---|
| `void abrir(const EntornoPanel & entorno,const Filtro & filtro)` | Durchläuft rekursiv den Projektordner und sammelt bis zu `kMaximo` Dateien, die den Filter passieren, sortiert sie nach relativem Pfad, berechnet Position und Breite des Popups unterhalb des aktuellen Felds und öffnet es. |
| `bool dibujar(const EntornoPanel & entorno,const std::string & actual,const Textos & textos,std::string & elegida)` | Zeichnet das Popup, wenn es geöffnet ist, mit Suche, optionaler Zeile „ninguno“ und den gefilterten Einträgen mit ihrem Symbol, wobei der aktuelle hervorgehoben wird. Gibt in dem Frame `true` zurück, in dem eine Zeile gewählt wird, und legt in `elegida` den absoluten Pfad oder eine leere Zeichenkette ab. |
| `static std::string extension(const std::string & ruta)` | Gibt die Erweiterung des Pfads in Kleinbuchstaben einschließlich des Punkts zurück. |

#### `struct SelectorArchivoProyecto::Textos`

Texte des Auswahl-Popups: Hinweis des Suchfelds, Meldung, wenn keine Dateien vorhanden sind, und optionale Beschriftung der Zeile „keine“ zum Entfernen des Pfads.

#### `struct SelectorArchivoProyecto::Entrada`

Von der Auswahl aufgelistete Datei: absoluter Pfad und Pfad relativ zum Projektordner.

#### `struct CampoArchivo`

Konfiguration einer Dateizeile des Inspektors: Beschriftung, Text, der angezeigt wird, wenn keine Datei vorhanden ist, und ob die Liste die Zeile zum Entfernen anbietet.

#### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `bool campoArchivo(const EntornoPanel * entorno,const CampoArchivo & campo,const std::string & actual,const SelectorArchivoProyecto::Filtro & filtro,std::string & nueva)` | Zeichnet eine Dateizeile mit Symbol und Namen, die aus dem Explorer abgelegte Dateien (`ARCHIVO_PATH`) akzeptiert und mit der Auswahlschaltfläche eine gemeinsame Auswahl öffnet; ignoriert Pfade, die den Filter nicht passieren. Gibt `true` zurück, wenn der resultierende Pfad in `nueva` von `actual` abweicht. |

### [`GUI/ObjetosGUI/SelectorArchivoProyecto.cpp`](../../FunshiEngineGL/src/GUI/ObjetosGUI/SelectorArchivoProyecto.cpp)

#### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `std::string minusculas(std::string texto)` | Gibt eine in Kleinbuchstaben umgewandelte Kopie des Textes zurück. |

### [`GUI/ObjetosGUI/SettingsComponent.h`](../../FunshiEngineGL/src/GUI/ObjetosGUI/SettingsComponent.h)

#### `struct EntornoPanel`

Daten, die der Inspektor jedem Panel vor dem Zeichnen übergibt: den `EditorController`, das inspizierte `GameObject`, die Symbolverwaltung und den `FileManager` des Projekts.

#### `class SettingsComponent`

Abstrakte Basisklasse der Inspektor-Panels, die eine Komponente bearbeiten. Speichert den Namen des Typs, die Zielkomponente, den Editor und die Umgebung des Panels; jede abgeleitete Klasse implementiert `showDataComponent`, um ihre Felder zu zeichnen, und `getComponent`, um die bearbeitete Komponente zurückzugeben.

| Funktion | Beschreibung |
|---|---|
| `SettingsComponent() = default` | Standardkonstruktor. |
| `explicit SettingsComponent(const std::string & tipo)` | Konstruiert das Panel und speichert den Namen des Komponententyps, den es bearbeitet. |
| `virtual ~SettingsComponent() = default` | Virtueller Standarddestruktor. |
| `virtual void showDataComponent() = 0` | Rein virtuelle Methode, die die Felder der Komponente mit ImGui zeichnet. |
| `virtual Component * getComponent() = 0` | Rein virtuelle Methode, die die vom Panel bearbeitete Komponente zurückgibt. |
| `virtual bool retieneFoco() const` | Gibt an, ob das Objekt bei Klicks in der Szene die Auswahl behält, solange das Panel ausgeklappt ist. Die Basisimplementierung gibt `false` zurück. |
| `virtual void alFijarObjetivo()` | Virtueller Hook, der beim Setzen der Zielkomponente aufgerufen wird; die Basisimplementierung tut nichts. |
| `const std::string & getTipoComponente() const` | Gibt den Namen des Komponententyps zurück, den das Panel bearbeitet. |
| `void fijarObjetivo(Component * componente)` | Legt die konkrete Komponente fest, die das Panel bearbeitet, und ruft `alFijarObjetivo` auf. |
| `Component * componenteDelPanel()` | Gibt die festgelegte Zielkomponente zurück oder, falls keine vorhanden ist, die von `getComponent` zurückgegebene. |
| `void setMostrarVisualesDepuracion(bool mostrar)` | Aktiviert oder deaktiviert die Anzeige der Debug-Hilfen des Panels. |
| `void fijarEditor(EditorController * editor)` | Weist den `EditorController` des Panels zu, auch in seiner Umgebung. |
| `void fijarContexto(const EntornoPanel & contexto)` | Kopiert die Umgebung des Panels und übernimmt daraus den Editor. |
| `void setEditorEventBus(EditorEventBus * bus)` | Weist den Bus für interne Ereignisse des Editors zu (nicht besitzender Zeiger). |
| `virtual bool tieneActivoEnCabecera()` | Gibt an, ob die Komponente ein Aktiv-Flag hat, das der Inspektor als Kontrollkästchen im Kopf des Feldes anzeigt. Die Basisimplementierung gibt `false` zurück. |
| `virtual bool activoEnCabecera()` | Gibt den Wert des Aktiv-Flags der Kopfzeile zurück. Die Basisimplementierung gibt `true` zurück. |
| `virtual void fijarActivoEnCabecera(bool)` | Ändert das Aktiv-Flag des Kopfes. Die Basisimplementierung tut nichts. |

### [`GUI/ObjetosGUI/SettingsObjectInterface.h`](../../FunshiEngineGL/src/GUI/ObjetosGUI/SettingsObjectInterface.h)

#### `class SettingsObjectInterface`

Inspektorfenster des Editors, abgeleitet von `GeneralUserInterface`. Zeigt Name, ID und Tag des ausgewählten Objekts sowie ein `SettingsComponent`-Panel pro Komponente an (erzeugt gemäß `CatalogoComponentes`), mit Menü pro Komponente, Ziehen, Hinzufügen und Entfernen von Komponenten, Ablegen von Dateien und auf mehrere ausgewählte Objekte replizierter Bearbeitung; gleicht sich mit den Szenenereignissen ab.

| Funktion | Beschreibung |
|---|---|
| `std::vector<GameObject * > otrosSeleccionados() const` | Gibt die übrigen im Editor ausgewählten Objekte ohne das inspizierte Objekt und ohne die Wurzel zurück; leer, wenn das inspizierte Objekt die Wurzel ist oder nicht zur Auswahl gehört. |
| `void dibujarCabeceraMultiple(std::size_t cantidad)` | Zeichnet den Kopf des Inspektors für die Mehrfachauswahl: Objektsymbol, Anzahl der ausgewählten Objekte und einen Hilfetext. |
| `void cerrarEdicionMultiple()` | Schließt die replizierte Bearbeitung ab: holt den Replikationsbefehl für die übrigen Objekte (markiert sie als geändert und aktualisiert ihren Starrkörper) und fasst ihn mit den Befehlen, die das Hauptpanel während der Bearbeitung gestapelt hat, zu einem einzigen Rückgängig-Schritt zusammen. |
| `void agregarEnSeleccion(const DescriptorComponente & descriptor,const std::vector<GameObject * > & objetos)` | Fügt die Komponente des Deskriptors jedem Objekt hinzu, das sie zulässt, über einen in der Befehlsverwaltung ausgeführten `ComandoAgrupado` aus `AgregarComponenteComando`. |
| `void quitarEnSeleccion(const std::string & clave,const std::vector<GameObject * > & objetos)` | Entfernt von jedem Objekt die durch den Schlüssel identifizierte Komponente, sofern sie mit der ersten ihres Typs übereinstimmt, mithilfe eines `ComandoAgrupado` aus `QuitarComponenteComando`. |
| `void desvincular()` | Gibt alle Komponentenpanels frei und lässt den Inspektor ohne Objekt und ohne synchronisiertes Tag. |
| `void reconciliarComponentes()` | Erhöht bei einem Hinzufügen oder Entfernen einer Komponente den Abgleichszähler, löscht verwaiste Panels und erstellt die fehlenden, wobei die aktuellen erhalten bleiben. |
| `void purgarSettingsHuerfanos()` | Entfernt die Panels, deren Komponente nicht in der lebenden Liste des Objekts steht oder deren Typ nicht dem erwarteten entspricht; hat das Objekt keine Komponenten, werden alle entfernt. |
| `void crearSettingsFaltantes()` | Durchläuft die Deskriptoren von `CatalogoComponentes` der Reihe nach und erstellt ein Panel für jede Komponente des Objekts, die noch keines hat (in der Wurzel nur die von `soloRaiz`), wobei ihr Ziel und der Editor-Bus festgelegt werden; aktualisiert den Zähler der erstellten Panels. |
| `bool tieneSettingsPara(Component * componente)` | Gibt `true` zurück, wenn ein vorhandenes Panel diese Komponente bearbeitet. |
| `SettingsObjectInterface(GameObject * object,bool stateGUI)` | Konstruiert das Fenster `Settings` mit der angegebenen Sichtbarkeit, erzeugt die Panelliste und lädt die des Objekts, falls es Komponenten hat. |
| `~SettingsObjectInterface()` | Kündigt das Abonnement des Ereignisbusses der Szene und gibt die Panels und die sie enthaltende Liste frei. |
| `void setEditor(EditorController * editor)` | Weist den `EditorController` zu und erstellt, falls bereits ein inspiziertes Objekt vorhanden ist, die fehlenden Panels. |
| `DimensionProyecto dimensionProyecto() const` | Gibt die aktuelle Dimension des Projekts (2D oder 3D) zurück, indem der injizierte Anbieter abgefragt wird, oder den gespeicherten Wert (3D), wenn kein Anbieter vorhanden ist. |
| `void setDimensionProvider(std::function<DimensionProyecto ()> provider)` | Weist die Funktion zu, die die Dimension des Projekts meldet und zum Filtern der angebotenen Komponenten verwendet wird. |
| `void setMostrarVisualesDepuracion(bool mostrar)` | Aktiviert oder deaktiviert die Anzeige der Debug-Hilfen. |
| `void setAudioEngine(AudioEngine * motor)` | Weist die Audio-Engine zu, die die Audio-Panels für die Vorschau verwenden (kann `nullptr` sein). |
| `void setEventBus(EventBus * bus)` | Ändert den Ereignisbus der Szene: Kündigt das vorherige Abonnement und abonniert den neuen, um sich beim Löschen des inspizierten Objekts oder beim Leeren der Szene zu lösen und die Panels bei Änderungen der Komponentenstruktur außerhalb des Zeichendurchlaufs abzugleichen. |
| `void setEditorEventBus(EditorEventBus * bus)` | Weist den Bus für interne Ereignisse des Editors zu, der an die Panels übergeben wird. |
| `void setResolutorIconos(IResolutorIconos * resolutor)` | Weist den Resolver für Komponentensymbole zu; mit `nullptr` werden die Komponenten ohne Symbol aufgelistet. |
| `void setIconosGUI(IconosGUI * iconos)` | Weist den Symbol-Manager für Dateien und das Objekt zu. |
| `void setArchivos(const FileManager * archivos)` | Weist den `FileManager` des Projekts zu, der zur Auswahl von Assets aus den Panels verwendet wird. |
| `void setPreviewMaterial(IPreviewMaterial * preview)` | Weist die Materialvorschau zu, die die Material-Panels anzeigen (kann `nullptr` sein). |
| `void loadComponents()` | Entfernt verwaiste Panels und erstellt die fehlenden für das inspizierte Objekt, ohne dass dies als Abgleich zählt. |
| `size_t reconstruccionesSettings() const` | Gibt die Anzahl der durch Hinzufügen oder Entfernen von Komponenten ausgelösten Abgleiche zurück. |
| `size_t settingsCreados() const` | Gibt die akkumulierte Gesamtzahl der erstellten Komponenten-Panels zurück. |
| `SettingsComponent * settingsEnIndice(size_t indice)` | Gibt das Panel an der angegebenen Position zurück oder `nullptr`, wenn sie außerhalb des Bereichs liegt. |
| `void setTargetObject(GameObject * newObject)` | Ändert das inspizierte Objekt, ohne das Fenster neu zu erstellen: Gibt die Panels frei und lädt die des neuen Objekts; mit `nullptr` wird die Verknüpfung gelöst. Tut nichts, wenn es dasselbe Objekt ist. |
| `virtual GameObject * getObjectInInspector()` | Gibt das inspizierte Objekt zurück oder `nullptr`, wenn keines vorhanden ist. |
| `void initGUI() override` | Wendet den Stil des Inspectors an, öffnet das ImGui-Fenster mit seinem Titel und seinen Flags und legt den Zeiger des Objekts als ID auf den Stapel. |
| `void contentGUI() override` | Zeichnet den Inhalt des Inspektors: Kopf mit Name, ID und Tag (oder den Mehrfachkopf), eine Box pro Komponente mit Symbol, Aktiv-Kontrollkästchen, Menü (umbenennen, kopieren, einfügen, verschieben, löschen) und ihrem Panel, Ziehen von Komponenten und Dateien sowie das nach Katalog gefilterte Menü zum Hinzufügen von Komponenten. Wendet am Ende die verzögerten Operationen und die replizierte Bearbeitung an. |
| `void endGUI() override` | Entfernt die ID des Objekts, schließt das ImGui-Fenster und stellt den Stil wieder her. |
| `void printGUI() override` | Ist das Fenster sichtbar, werden `initGUI`, `contentGUI` und `endGUI` ausgeführt. |

### [`GUI/ObjetosGUI/Skybox/SelectorArchivoCubemap.h`](../../FunshiEngineGL/src/GUI/ObjetosGUI/Skybox/SelectorArchivoCubemap.h)

#### `struct SelectorArchivoCubemap::Dimensiones`

Breite und Höhe einer Cubemap-Seite in Pixeln; Werte von 0 bedeuten, dass nicht gemessen werden konnte.

#### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `inline bool esImagenCubemap(const std::string & ruta)` | Gibt `true` zurück, wenn der Pfad eine als Cubemap-Fläche zulässige Bilderweiterung hat: png, jpg, jpeg, tga, bmp, psd oder hdr. |
| `inline int carasSinAsignar(const std::string rutas[kCaras])` | Gibt zurück, wie viele der sechs Seitenpfade leer sind. |
| `inline int caraConDimensionDistinta(const Dimensiones d[kCaras])` | Gibt den Index der ersten gemessenen Seite zurück, deren Größe von der Seite +X abweicht, oder -1, wenn alle übereinstimmen oder +X nicht gemessen werden konnte. |

### [`GUI/ObjetosGUI/Skybox/SettingsSkybox.h`](../../FunshiEngineGL/src/GUI/ObjetosGUI/Skybox/SettingsSkybox.h)

#### `class SettingsSkybox`

Inspektor-Panel für `Skybox`: Sichtbarkeit und die sechs Seiten der Cubemap, mit Hinweisen auf nicht zugewiesene Seiten oder Seiten abweichender Größe, und eine Schaltfläche, um zu den Szeneneigenschaften zu wechseln.

| Funktion | Beschreibung |
|---|---|
| `void sondearDimensiones(const std::string rutas[SelectorArchivoCubemap::kCaras])` | Misst mit `StbImageLoader` nur die Flächen, deren Pfad sich seit der letzten Messung geändert hat, wobei leere oder unlesbare auf null gesetzt werden. |
| `explicit SettingsSkybox(GameObject * gameObject,EditorController * editor=nullptr)` | Konstruiert das Panel für das angegebene Objekt mit dem optionalen Editor und registriert `Skybox` als bearbeiteten Typ. |
| `void showDataComponent() override` | Zeichnet die Sichtbarkeit und ein Bildfeld pro Fläche (+X bis -Z), weist darauf hin, wie viele Flächen fehlen oder welche andere Maße als +X hat, und bietet eine Schaltfläche, die die Wurzel der Szene auswählt. |
| `Component * getComponent() override` | Gibt die vom Panel bearbeitete Komponente `Skybox` zurück: die vom Inspektor festgelegte oder, falls keine vorhanden ist, die erste dieses Typs im Objekt. |

### [`GUI/ObjetosGUI/Skybox/SettingsSkybox.cpp`](../../FunshiEngineGL/src/GUI/ObjetosGUI/Skybox/SettingsSkybox.cpp)

#### `struct SettingsSkybox::showDataComponent::Cara`

Lokale Struktur von `SettingsSkybox::showDataComponent`, die jeder Seite der Cubemap ihren Text und die Zeiger auf ihren Getter und Setter von `Skybox` zuordnet.

### [`GUI/ObjetosGUI/Sombras/SettingsSombras.h`](../../FunshiEngineGL/src/GUI/ObjetosGUI/Sombras/SettingsSombras.h)

#### `class SettingsSombras`

Inspektor-Panel für `Sombras`: Schattenwurf, Auflösung der Map, Bias, Stärke und Radius (gerichtetes Licht) oder Entfernung (Spot- und Punktlichter).

| Funktion | Beschreibung |
|---|---|
| `explicit SettingsSombras(GameObject * gameObject)` | Konstruiert das Panel für das angegebene Objekt und registriert `Sombras` als bearbeiteten Komponententyp. |
| `void showDataComponent() override` | Zeichnet das Kontrollkästchen für den Schattenwurf, die Auflösung (256 bis 4096), den Bias und die Stärke; je nach Typ des `Light` des Objekts den Bereichsradius, wenn es gerichtet ist, andernfalls die Distanz. |
| `Component * getComponent() override` | Gibt die vom Panel bearbeitete Komponente `Sombras` zurück: die vom Inspektor festgelegte oder, falls keine vorhanden ist, die erste dieses Typs im Objekt. |

### [`GUI/ObjetosGUI/Sprite/SettingsSpriteRenderer.h`](../../FunshiEngineGL/src/GUI/ObjetosGUI/Sprite/SettingsSpriteRenderer.h)

#### `class SettingsSpriteRenderer`

Inspektor-Panel für `SpriteRenderer`: per Ziehen oder Auswahl zuweisbare Textur, Zugriff auf den Tab Sprites, Pixelfilter, Größe in Welteinheiten, RGBA-Tönung und UV-Region.

| Funktion | Beschreibung |
|---|---|
| `void asignarTextura(const std::string & ruta)` | Weist dem Sprite die Textur als rückgängig machbaren Befehl zu; ignoriert sie, wenn sie der aktuellen entspricht oder die Abmessungen des Bildes nicht gelesen werden können. Ein leerer Pfad entfernt die Textur. |
| `explicit SettingsSpriteRenderer(GameObject * objeto)` | Konstruiert das Panel für das angegebene Objekt und registriert `SpriteRenderer` als bearbeiteten Komponententyp. |
| `void showDataComponent() override` | Zeichnet das Texturfeld (mit Ablegen und Bildauswahl), die Schaltfläche, die `AbrirEnEditorSprites` veröffentlicht, das Kontrollkästchen für Nearest-Filterung (wobei das Objekt als geändert markiert wird), die Größe, die Tönung und die UV-Region mit ihrer Hilfe. |
| `Component * getComponent() override` | Gibt die vom Panel bearbeitete Komponente `SpriteRenderer` zurück: die vom Inspektor festgelegte oder, falls keine vorhanden ist, die erste dieses Typs im Objekt. |

### [`GUI/ObjetosGUI/Terreno/SettingsTerreno.h`](../../FunshiEngineGL/src/GUI/ObjetosGUI/Terreno/SettingsTerreno.h)

#### `class SettingsTerreno`

Inspektor-Panel für `Terreno`: Datendatei `.ftern`, Änderung der Auflösung, prozedurale oder flache Generierung, Abmessungen, Detailentfernung, Mischkontrast, Malschichten und die Bearbeitungspinsel in der Szene.

| Funktion | Beschreibung |
|---|---|
| `SettingsTerreno(GameObject * objeto,EditorController * editor)` | Konstruiert das Panel für das angegebene Objekt mit dem Editor (verwendet für Befehle, Pinsel und den Neuaufbau der Kollision) und registriert `Terreno` als bearbeiteten Typ. |
| `Component * getComponent() override` | Gibt die vom Panel bearbeitete Komponente `Terreno` zurück: die vom Inspektor festgelegte oder, falls keine vorhanden ist, die erste dieses Typs im Objekt. |
| `void showDataComponent() override` | Zeichnet die Abschnitte für Daten und Generierung und, wenn das Terrain Daten hat, die Pinsel, die Maße und die Ebenen; am Ende wird die letzte Meldung als Hinweis oder Fehler angezeigt. |
| `void dibujarDatos(Terreno & terreno)` | Zeichnet das Feld der `.ftern`-Datei (die bei Auswahl geladen wird), die Vertex-Auswahl und deren Anzahl, den letzten Fehler und die Schaltflächen zum Speichern oder Neuladen, wenn ungespeicherte Änderungen vorliegen. |
| `void dibujarVertices(Terreno & terreno)` | Zeichnet das Kombinationsfeld zum Ändern der Vertices pro Seite mit Warnungen vor Detail- oder Speicherverlust und tastet beim Anwenden das Terrain neu ab und führt einen `ResolucionTerrenoComando` mit den alten und neuen Daten aus. |
| `void dibujarGenerar(Terreno & terreno)` | Zeichnet den Generierungsabschnitt (Typ, Auflösung, Größe, Seed mit Zufallswahl und Höhe der Ebene) und erstellt beim Klicken auf Generar oder Crear plano die Daten im Zielpfad, wobei das Ergebnis oder der Fehler gemeldet wird. |
| `void dibujarMedidas(Terreno & terreno)` | Zeichnet die Terraingröße, die beim Loslassen des Steuerelements angewendet wird, sowie die Felder für Detailabstand und Mischkontrast. |
| `void dibujarCapas(Terreno & terreno)` | Zeichnet einen Abschnitt pro Ebene mit Name, Farbe, Textur, Größe, Normal Map und deren Stärke, Anti-Wiederholung und Entfernen sowie die Schaltfläche zum Hinzufügen einer Ebene; Hinzufügen oder Entfernen wird als `CapasTerrenoComando` registriert und passt die Ebene des Pinsels an. |
| `void dibujarPinceles(Terreno & terreno)` | Markiert das Panel in `HerramientaTerreno` als geöffnet und zeichnet das Pinselraster (keiner, anheben, absenken, festlegen, glätten, malen, Loch, abdecken) mit Radius, Stärke, Härte, Höhe und der Liste der Ebenen zum Malen je nach Modus. |
| `std::string rutaDestino(const Terreno & terreno) const` | Gibt den aktuellen Datenpfad des Terrains zurück oder, falls keiner vorhanden ist, `<raíz de assets>/Terrenos/<objeto>.ftern` mit einem numerischen Suffix, falls dieser bereits existiert. Gibt eine leere Zeichenkette zurück, wenn keine Asset-Wurzel vorhanden ist. |
| `void datosReemplazados()` | Baut den Starrkörper des Objekts mit `refreshRigidBody` neu auf, damit die Kollision die neuen Terraindaten verwendet. |

### [`GUI/ObjetosGUI/Terreno/SettingsTerreno.cpp`](../../FunshiEngineGL/src/GUI/ObjetosGUI/Terreno/SettingsTerreno.cpp)

#### `struct (anonym)::OpcionPreset`

Option der Kombobox für Terraintypen: Kennung des Generierungs-Presets in `FunshiEngineAssets` und angezeigter übersetzbarer Text.

#### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `void textoRol(TemaEditor::RolColor rol,const char * texto)` | Zeigt den Text als auswählbares mehrzeiliges Feld in der Farbe der angegebenen Rolle (Fehler oder Warnung) an. |
| `bool comboResolucion(const char * etiqueta,int & indice)` | Zeichnet ein Kombinationsfeld mit den verfügbaren Terrainauflösungen (33 bis 4097 Vertices pro Seite). Gibt `true` zurück, wenn sich der gewählte Index geändert hat. |
| `bool esFtern(const std::string & ruta)` | Gibt `true` zurück, wenn die Erweiterung des Pfads genau `.ftern` ist. |
| `bool esImagen(const std::string & ruta)` | Gibt an, ob `TiposArchivo::clasificar` `ruta` als Bild erkennt. |
| `std::string nombreArchivo(const char * nombreObjeto)` | Gibt einen Dateinamen auf Basis des Objektnamens zurück (oder `Terreno`, wenn dieser leer ist), wobei die vom Dateisystem abgelehnten Zeichen durch `_` ersetzt werden. |

### [`GUI/ObjetosGUI/Terreno/SettingsTerrenoPinceles.cpp`](../../FunshiEngineGL/src/GUI/ObjetosGUI/Terreno/SettingsTerrenoPinceles.cpp)

#### `struct (anonym)::BotonPincel`

Schaltfläche des Rasters der Terrainpinsel: Text, ob sie einen Pinsel auswählt oder abwählt, und der zugehörige Pinselmodus.

#### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `bool filaDeslizador(const char * texto,float * valor,float minimo,float maximo,ImGuiSliderFlags banderas=0)` | Zeichnet eine Zeile mit einem Gleitkomma-Schieberegler über die volle Breite des Werts. Gibt `true` zurück, wenn er sich geändert hat. |

### [`GUI/ObjetosGUI/Tilemap/SettingsTilemap.h`](../../FunshiEngineGL/src/GUI/ObjetosGUI/Tilemap/SettingsTilemap.h)

#### `class SettingsTilemap`

Inspektor-Panel für `Tilemap`: weist das Tileset zu (aus JSON oder durch Erzeugen aus einem Bild), verwaltet die Ebenen, wählt Werkzeug und Tile aus der Palette und bearbeitet die Kollision pro Tile. Behält den Fokus des Objekts, da das Malen über Klicks in der Szene mittels `HerramientaTilemap` erfolgt.

| Funktion | Beschreibung |
|---|---|
| `SettingsTilemap(GameObject * objeto,EditorController * editor)` | Konstruiert das Panel für das angegebene Objekt mit dem Editor (der `HerramientaTilemap` bereitstellt) und registriert `Tilemap` als bearbeiteten Typ. |
| `Component * getComponent() override` | Gibt die vom Panel bearbeitete Komponente `Tilemap` zurück: die vom Inspektor festgelegte oder, falls keine vorhanden ist, die erste dieses Typs im Objekt. |
| `void showDataComponent() override` | Zeichnet das Tileset und das ausstehende Bild; ohne gültiges Tileset wird ein Hinweis oder der Fehler angezeigt. Mit gültigem Tileset wird das Panel im Werkzeug als geöffnet markiert, und die Abschnitte für Ebenen, Malen, Palette und Kollision pro Tile werden gezeichnet. |
| `bool retieneFoco() const override` | Gibt `true` zurück: Solange das Panel ausgeklappt ist, behält das Objekt die Auswahl bei Klicks in der Szene. |
| `void dibujarTileset(Tilemap * tilemap)` | Zeichnet das Tileset-Feld: ein Bild bleibt in Wartestellung, um das Tileset zu erzeugen (mit Anpassung der Tile-Größe), eine `.json` wird vor der Zuweisung geprüft. Zeigt die Abmessungen des gültigen Tilesets und eine Schaltfläche zum Neuladen und Freigeben des Atlas an. |
| `void dibujarImagenPendiente(Tilemap * tilemap)` | Ist ein Bild in Wartestellung, werden Breite und Höhe des Tiles abgefragt und nach Bestätigung das Tileset-JSON neben das Bild geschrieben und zugewiesen; zeigt den Fehler der letzten Operation an, falls vorhanden. |
| `void dibujarCapas(Tilemap * tilemap,HerramientaTilemap * herramienta)` | Zeichnet die Ebenen als Karten mit Sichtbarkeit, Kollision und Schaltflächen zum Hoch- und Runterschieben und Entfernen, das Steuerelement zum Hinzufügen einer Ebene der angegebenen Größe und die Eigenschaften der aktiven Ebene (Name und ihre Transformation mit Gizmo), wobei die Ebene mit dem Werkzeug synchronisiert wird. |
| `void dibujarHerramienta(Tilemap * tilemap,HerramientaTilemap & herramienta)` | Zeichnet die Modusauswahl (Pinsel, Radierer, Füllen, Rechteck) und den Zustand des Pinsels mit Schaltflächen zum Pausieren oder Fortsetzen, wobei das Ebenen-Gizmo deaktiviert wird, falls es aktiv ist. |
| `void dibujarPaleta(Tilemap * tilemap,HerramientaTilemap * herramienta)` | Zeichnet die Tile-Palette des Atlas als Bildschaltflächen (oder nummeriert ohne Atlas) und markiert die mit Kollision; beim Wählen eines Tiles wird es im Werkzeug festgelegt, das Malen fortgesetzt und der Radierer durch den Pinsel ersetzt. |
| `void dibujarEditorColisionTile(Tilemap * tilemap,HerramientaTilemap * herramienta)` | Bearbeitet die Kollision des gewählten Tiles: Typ (keine Kollision, Box, Rechteck oder Polygon), Einrasten am Viertelraster und eine vergrößerte interaktive Ansicht zum Verschieben des Rechtecks oder der Vertices; bei Änderungen wird sie im Tileset gespeichert und der Starrkörper neu aufgebaut. |
| `void asegurarAtlas(Tilemap * tilemap)` | Lädt mit stb_image das Bild des Tilesets als Backend-Textur, wenn sich der Pfad geändert hat, und gibt die vorherige frei. |
| `void liberarAtlas()` | Zerstört die Atlastextur im aktiven Backend und vergisst ihren Pfad. |
| `~SettingsTilemap()` | Gibt die Atlastextur der Palette frei. |

### [`GUI/ObjetosGUI/Tilemap/SettingsTilemap.cpp`](../../FunshiEngineGL/src/GUI/ObjetosGUI/Tilemap/SettingsTilemap.cpp)

#### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `void textoError(const char * texto)` | Zeigt den Text als auswählbares mehrzeiliges Feld in der Fehlerfarbe des Themes an. |
| `bool esTilesetOImagen(const std::string & ruta)` | Gibt `true` zurück, wenn der Pfad eine `.json` oder eine als Bild klassifizierte Datei ist. |

### [`GUI/ObjetosGUI/Tilemap/SettingsTilemapColision.cpp`](../../FunshiEngineGL/src/GUI/ObjetosGUI/Tilemap/SettingsTilemapColision.cpp)

#### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `float ajustarSnap(float v,bool snap)` | Begrenzt den Wert auf `[0, 1]` und rundet ihn, wenn `snap` aktiv ist, auf das nächste Viertel. |
| `std::vector<PuntoColisionTile> poligonoPorDefecto()` | Gibt das Standard-Kollisionspolygon zurück: das Einheitsquadrat mit den Vertices `(0,0)`, `(1,0)`, `(1,1)` und `(0,1)`. |

### [`GUI/ObjetosGUI/Transform/RotacionEuler.h`](../../FunshiEngineGL/src/GUI/ObjetosGUI/Transform/RotacionEuler.h)

#### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `glm::vec3 aEuler(float anguloGrados,const glm::vec3 & eje)` | Wandelt eine Winkel-Achse-Rotation (in Grad) in Euler-Winkel in Grad mit der Konvention von `glm::eulerAngles` um; eine Nullachse oder ein Nullwinkel ergibt `(0, 0, 0)`. |
| `void desdeEuler(const glm::vec3 & eulerGrados,float & anguloGrados,glm::vec3 & eje)` | Wandelt Euler-Winkel in Grad in einen Winkel (Grad, zwischen 0 und 180) und eine normalisierte Achse um; ohne Rotation bleiben Winkel 0 und Achse Z. |

### [`GUI/ObjetosGUI/Transform/RotacionEuler.cpp`](../../FunshiEngineGL/src/GUI/ObjetosGUI/Transform/RotacionEuler.cpp)

#### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `float limpiar(float v)` | Gibt 0 zurück, wenn der Absolutwert kleiner als `1e-4` ist, andernfalls den unveränderten Wert. |

### [`GUI/ObjetosGUI/Transform/SettingsTransform.h`](../../FunshiEngineGL/src/GUI/ObjetosGUI/Transform/SettingsTransform.h)

#### `class SettingsTransform`

Inspektor-Panel für `Transform`: Position, Rotation (in Euler in 3D oder nur Z in 2D), Skalierung, Kinder einfrieren und aktives Gizmo. Die Bearbeitungen des eigenen Transforms des Objekts werden pro Ziehvorgang als ein `TransformComando` registriert und mit der Physik synchronisiert.

| Funktion | Beschreibung |
|---|---|
| `~SettingsTransform() = default` | Standarddestruktor; gibt die laufende Bearbeitung frei, falls vorhanden. |
| `bool editaElObjeto() const` | Gibt `true` zurück, wenn ein Editor vorhanden ist und das bearbeitete Transform das eigene des Objekts ist (nicht das eines Colliders oder Offsets), mit einer ID größer als 0. |
| `void empezarEdicion()` | Bearbeitet es das Transform des Objekts und ist keine Bearbeitung im Gange, wird ein `TransformComando` erstellt, der den aktuellen Zustand als vorherigen erfasst. |
| `void terminarEdicion()` | Vervollständigt die laufende Bearbeitung mit dem aktuellen Zustand des Transforms und führt sie im Befehlsmanager aus. |
| `explicit SettingsTransform(Transform * componentTransform,GameObject * ownerObject=nullptr)` | Konstruiert das Panel für den angegebenen `Transform` und sein optionales besitzendes Objekt und registriert `Transform` als bearbeiteten Typ. |
| `void setDimension(DimensionProyecto dimension)` | Setzt die Dimension des Projekts, die in 2D die Rotation auf die Z-Achse beschränkt. |
| `void showDataComponent() override` | Zeichnet Position, Rotation und Skalierung; jede Änderung behält die globale Pose der Kinder bei, wenn diese eingefroren sind, synchronisiert den `RigidBody` und öffnet oder schließt die rückgängig machbare Bearbeitung. Zeigt die Rotation in Euler-Winkeln, ohne sie neu zu berechnen, solange sie nicht von außen geändert wird, sowie die Kontrollkästchen zum Einfrieren der Kinder und für ein aktives Gizmo. Die Felder bearbeiten lokale Kopien und das `Transform` wird nur über seine Setter geschrieben: Position und Skalierung werden angewendet, sobald sich das Feld ändert, bevor die rückgängig machbare Bearbeitung geöffnet wird, und die Rotation beim Anwenden der Bearbeitung. |
| `void alFijarObjetivo() override` | Ist die gesetzte Zielkomponente ein `Transform`, übernimmt sie diesen als vom Panel bearbeiteten Transform. |
| `Component * getComponent() override` | Gibt das vom Panel bearbeitete `Transform` zurück. |

## GUI/SceneGUI

An die Szene gebundene Oberflächen des Editors: die obere Menüleiste mit Werkzeugleiste, Simulationssteuerung und Statusleiste (`SceneMenuBarInterface`), das Hierarchiefenster (`SceneSelectedInterface`) mit seinem wiederverwendbaren Objektbaum (`SceneObjectTree`) und das Untermenü zum Erstellen von Benutzeroberflächenelementen. Enthält reine Regeln für Auswahl, Symbole und Verschachtelung des Baums, die ohne ImGui verwendet werden können.

### [`GUI/SceneGUI/FilasJerarquia.h`](../../FunshiEngineGL/src/GUI/SceneGUI/FilasJerarquia.h)

#### `struct FilaJerarquia`

Vor dem Zeichnen festgelegte Zeile der Hierarchie: das Objekt, die Zeile seines Elternteils in derselben Liste (-1, wenn der Elternteil die Wurzel ist), die Tiefe, ob es Kinder hat, ob sie offen ist, ob der Filter sie offen erzwingt und ob es die umbenannte Zeile ist.

#### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `void aplanarFilasJerarquia(ArbolEnlazado<GameObject * > * arbol,const std::set<int> & abiertos,const std::unordered_set<const GameObject * > * visibles,const std::unordered_set<const GameObject * > & conHijos,const GameObject * renombrando,std::vector<FilaJerarquia> & filas)` | Flacht in Vorordnung die Zeilen ab, die die Hierarchie zeigt: die Kinder der Wurzel und unter jeder offenen Zeile (weil ihre id in `abiertos` steht oder der Filter sie erzwingt) deren Kinder. Mit `visibles` (Filter eingegeben) kommen nur diese Objekte hinein; `nullptr` zeigt alle. Die Zeile von `renombrando` kommt hinein, auch wenn der Filter sie nicht zeigt, und ohne ihre Kinder; ein Knoten ohne Objekt kommt nicht hinein und lässt auch seine Kinder nicht hinein. |

### [`GUI/SceneGUI/FilasJerarquia.cpp`](../../FunshiEngineGL/src/GUI/SceneGUI/FilasJerarquia.cpp)

#### `struct (anonym)::Aplanador`

Durchlauf von `aplanarFilasJerarquia`: hält die offenen Knoten, den Filter, die Objekte mit Kindern, das umbenannte Objekt und die zu füllende Zeilenliste.

| Funktion | Beschreibung |
|---|---|
| `void visitar(TNodo<GameObject * > * nodo,int padre,int profundidad)` | Fügt die Zeile des Knotens mit Elternteil und Tiefe hinzu und durchläuft, wenn sie offen bleibt, ihre Kinder; hält beim umbenannten Objekt und bei den vom Filter verborgenen an. |

### [`GUI/SceneGUI/IconoObjeto.h`](../../FunshiEngineGL/src/GUI/SceneGUI/IconoObjeto.h)

#### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `inline const char * const * tiposRepresentativos(int * cantidad)` | Gibt die statische Liste der Komponententypnamen zurück, die einem Objekt ihr Symbol verleihen, sortiert vom repräsentativsten zum am wenigsten repräsentativen (Kamera, Licht, Modell, Sprite, Terrain usw.), und schreibt ihre Anzahl in `cantidad`, falls nicht null. |
| `template<typename Tiene> std::string tipoParaIcono(Tiene && tiene)` | Gibt den ersten Typ aus `tiposRepresentativos` zurück, für den `tiene(tipo)` wahr ist, oder eine leere Zeichenkette, wenn das Objekt keinen davon hat. |

### [`GUI/SceneGUI/JerarquiaArbol.h`](../../FunshiEngineGL/src/GUI/SceneGUI/JerarquiaArbol.h)

#### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `inline bool esCandidatoADesanidar(const Entity * objeto,const Entity * raiz)` | Gibt `true` zurück, wenn das Objekt ein Elternobjekt hat, das nicht die Wurzel ist, das heißt, wenn das Verschieben zur Wurzel seine Ebene in der Hierarchie ändert. |

### [`GUI/SceneGUI/MenuCrearInterfaz.h`](../../FunshiEngineGL/src/GUI/SceneGUI/MenuCrearInterfaz.h)

#### `enum MenuCrearInterfaz::ElementoUI`

Oberflächenelement, das das Untermenü erzeugt: `Canvas`, `Panel`, `Imagen`, `Texto` oder `Boton`.

#### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `void dibujar(EditorController * editor,SceneRegistry * escena,GameObject * padreExplicito=nullptr,bool usarPadreExplicito=false)` | Zeichnet das Untermenü Interfaz innerhalb eines geöffneten Popups und erstellt sofort das gewählte Element, unter `padreExplicito`, wenn `usarPadreExplicito` wahr ist. |
| `bool dibujarDiferido(ElementoUI & outElemento)` | Zeichnet das Untermenü Interfaz, ohne die Szene zu ändern. Gibt `true` zurück und schreibt das gewählte Element in `outElemento`, wenn der Benutzer eine Option ausgewählt hat. |
| `GameObject * crear(EditorController * editor,SceneRegistry * escena,ElementoUI elemento,GameObject * padreExplicito=nullptr,bool usarPadreExplicito=false)` | Erstellt das Element innerhalb des ausgewählten Objekts (oder des expliziten Elternobjekts), wenn es sich bereits in einem `Canvas` befindet; andernfalls wird zusätzlich ein `Canvas` erstellt, das es enthält. Eine Schaltfläche erhält einen Kind-Text. Die gesamte Erstellung wird in einem Schritt rückgängig gemacht; das Objekt bleibt ausgewählt und wird zurückgegeben, oder `nullptr` bei einem Fehlschlag. |

### [`GUI/SceneGUI/MenuCrearInterfaz.cpp`](../../FunshiEngineGL/src/GUI/SceneGUI/MenuCrearInterfaz.cpp)

#### `struct MenuCrearInterfaz::dibujarDiferido::Opcion`

Lokaler Eintrag des Untermenüs Oberfläche: der lokalisierte Text und das `ElementoUI`, das er erzeugt.

#### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `std::unique_ptr<GameObject> nuevoObjeto(SceneRegistry * escena,const std::string & nombre)` | Erstellt über `GameObjectFactory` ein einfaches Objekt mit dem angegebenen Namen und verwendet dabei die Wurzel der Szene, um doppelte Namen zu vermeiden. |
| `void agregarRect(GameObject & objeto,float ancho,float alto)` | Fügt dem Objekt ein `RectTransformUI` mit der angegebenen Breite und Höhe hinzu. |
| `void agregarRectEstirado(GameObject & objeto)` | Fügt dem Objekt ein `RectTransformUI` mit Ankern von 0 bis 1 und Größe 0 hinzu, das das gesamte Rechteck des Elternelements einnimmt. |
| `void agregarTexto(GameObject & objeto,const std::string & texto)` | Fügt dem Objekt eine Komponente `TextoUI` mit dem angegebenen Text hinzu. |
| `std::unique_ptr<GameObject> armar(SceneRegistry * escena,ElementoUI elemento)` | Konstruiert, ohne es in die Szene einzufügen, das Objekt des angeforderten Elements: einen `Canvas` oder ein Panel, Bild, Text oder eine Schaltfläche mit ihrem `RectTransformUI` in Standardgröße und ihrer visuellen Komponente. |
| `GameObject * crearConComando(EditorController * editor,SceneRegistry * escena,std::unique_ptr<GameObject> objeto,GameObject * padre)` | Fügt das Objekt unter `padre` ein, indem ein (rückgängig machbarer) `CrearObjetoComando` ausgeführt wird, und gibt das bereits in der Szene vorhandene Objekt zurück. |

### [`GUI/SceneGUI/SceneMenuBarInterface.h`](../../FunshiEngineGL/src/GUI/SceneGUI/SceneMenuBarInterface.h)

#### `class SceneMenuBarInterface`

Oberfläche der festen Leisten des Editors, abgeleitet von `GeneralUserInterface`: die Hauptmenüleiste (Datei, Bearbeiten, Objekt, Fenster, Gizmo, Android, Hilfe), die Werkzeugleiste (Viewport-Modus, Werkzeug und Raum des Gizmos, Simulation und Arbeitsbereiche) und die Statusleiste mit der letzten Diagnose. Die Aktionen werden von Callbacks und Editorereignissen ausgeführt; besitzt außerdem den Exportdialog.

| Funktion | Beschreibung |
|---|---|
| `void dibujarMenus()` | Zeichnet die Hauptmenüleiste (im Spielmodus deaktiviert) mit den Menüs Archivo (Szenen, Exportieren und Hilfsfenster), Editar, Objeto, Ventanas (einschließlich der Panels von Mods), Gizmo, Android und Ayuda und anschließend die Hilfe-Modale. |
| `void dibujarHerramientas()` | Zeichnet die feste Werkzeugleiste unter dem Menü: Viewport-Modus, Werkzeug und Raum des Gizmos (nur in Escena und außerhalb des Spiels), Simulationsschaltflächen und Arbeitsbereich-Tabs; danach wird der Exportdialog gezeichnet und beim Schließen zerstört. |
| `void dibujarBotonesSimulacion(float alto)` | Zeichnet zentriert die Simulationsschaltflächen: Juego und Depuración, wenn keine Simulation läuft, oder Pausa/Reanudar, Reset und Terminar mit dem Statustext, wenn eine läuft, und ruft die entsprechende Simulationsaktion auf. |
| `void dibujarEspaciosTrabajo()` | Zeichnet rechtsbündig die segmentierte Gruppe der Arbeitsbereiche (Escena, Animaciones, Sprites, Efectos) und ruft beim Wählen eines anderen den Wechsel-Callback auf. |
| `void dibujarBarraEstado()` | Zeichnet die untere Statusleiste mit der Stufe und der ersten Zeile der letzten Diagnose, der Anzahl der Fehler und Warnungen und den Bildern pro Sekunde; ein Klick darauf öffnet das Protokoll in der Konsole. |
| `void abrirRegistro()` | Veröffentlicht das Öffnen des Konsolenfensters, wählt dessen Tab Protokoll aus und gibt ihm den Fokus. |
| `void dibujarMenuEditar()` | Zeichnet das Menü Editar mit Rückgängig, Wiederholen, Alle Objekte auswählen und Auswahl löschen, zeigt ihre Tastenkürzel an und aktiviert sie entsprechend den Callbacks. |
| `void dibujarMenuObjeto()` | Zeichnet das Menü Objeto mit den Optionen zum Erstellen eines einfachen Objekts und einer Kamera. |
| `void dibujarMenuAyuda()` | Zeichnet das Menü Ayuda und markiert das Öffnen des Modals für Tastenkürzel oder des Modals mit Engine-Informationen. |
| `void dibujarVentanasAyuda()` | Öffnet und zeichnet außerhalb der Menüleiste die Hilfe-Modale: die nach Kategorie gruppierte Tabelle der Editor-Tastenkürzel und das Fenster mit Version, Copyright und Lizenz. |
| `std::string textoAtajo(AccionEditor accion) const` | Gibt den Text der der Aktion in der geltenden Tastenkürzelzuordnung zugewiesenen Tastenkombination zurück oder eine leere Zeichenkette, wenn keine Zuordnung oder kein Tastenkürzel vorhanden ist. |
| `ImTextureID icono(const char * ruta) const` | Gibt die Textur des Symbols unter dem Pfad relativ zu `GUI-Image` zurück oder `ImTextureID_Invalid`, wenn keine Symbole konfiguriert sind. |
| `void publicarVentana(const char * nombre,bool abierta)` | Veröffentlicht im Bus des Editors ein Ereignis `VentanaEstadoCambio`, um das angegebene Fenster zu öffnen oder zu schließen. |
| `SceneMenuBarInterface(bool stateGUI)` | Erzeugt die Oberfläche `MenuBar` mit der gegebenen Sichtbarkeit, mit Menüleiste und ohne Titel, Einklappen oder Scrollen. |
| `void setActivador(bool * targetBool)` | Setzt den Zeiger auf den Indikator für eine aktive Simulation, den die Simulationsschaltflächen abfragen. |
| `void setPausa(bool * pausada)` | Setzt den Zeiger auf den Indikator für eine pausierte Simulation. |
| `void setModoJuego(bool * modoJuego)` | Setzt den Zeiger auf den Spielmodus-Indikator, der Menüs und Werkzeuge deaktiviert. |
| `bool * getActivador()` | Gibt den Zeiger auf den Indikator für aktive Simulation zurück. |
| `void setAccionSimulacion(std::function<void (AccionSimulacion)> accion)` | Setzt den Callback, der die Simulationsaktionen ausführt. |
| `void setIconosGUI(IconosGUI * iconos)` | Setzt den Symbol-Provider der Oberfläche. |
| `void setGizmoGlobal(bool * target)` | Setzt den Zeiger auf den Indikator für den globalen Raum des Gizmos; ohne ihn werden weder das Gizmo-Menü noch seine Auswahl angezeigt. |
| `void setOperacionGizmo(std::function<OperacionGizmo ()> leer,std::function<void (OperacionGizmo)> fijar)` | Setzt die Funktionen zum Lesen und Ändern des Gizmo-Werkzeugs (verschieben, drehen, skalieren). |
| `void setModoViewport(std::function<ModoViewport ()> leer,std::function<void (ModoViewport)> fijar)` | Setzt die Funktionen zum Lesen und Ändern des Viewport-Modus (Auswahl oder Schwenken). |
| `void setMostrarRegistro(std::function<void ()> mostrar)` | Setzt die Funktion, die die Registerkarte Log der Konsole auswählt. |
| `void setAccionesEditor(AccionesEditor acciones)` | Setzt die Callbacks der Menüs Bearbeiten und Objekt. |
| `void setEditorEventBus(EditorEventBus * bus)` | Setzt den Ereignisbus des Editors, auf dem Fensteränderungen veröffentlicht werden. |
| `void setPanelEscenas(PanelEscenas * panel)` | Setzt das Szenen-Panel, das das Menü Datei zum Erstellen und Öffnen von Szenen verwendet. |
| `void setDimensionProyecto(bool dosD)` | Gibt an, ob das geöffnete Projekt 2D ist. |
| `void setVentanas(const std::map<std::string,bool> & estados)` | Kopiert den geöffneten oder geschlossenen Zustand jedes Fensters, das das Menü Fenster anzeigt. |
| `bool actualizarVentana(const std::string & nombre,bool abierta)` | Ändert den geöffneten oder geschlossenen Zustand eines Fensters, das das Menü bereits kennt, ohne die Map neu aufzubauen; gibt `false` zurück, wenn das Fenster nicht in der Map ist. |
| `void setPanelesMods(const std::vector<std::pair<std::string,std::string>> & paneles)` | Kopiert die Liste der von den Mods beigesteuerten Panels (Fensterschlüssel und sichtbare Beschriftung). |
| `const std::vector<std::pair<std::string,std::string>> & panelesMods() const noexcept` | Gibt die Liste der Mod-Panels (Fensterschlüssel und sichtbare Beschriftung) zurück, die das Menü anzeigt. |
| `void setProyectoActual(const std::string & proyecto)` | Setzt das aktive Projekt und gibt es an den Exportdialog weiter, falls dieser existiert. |
| `void setEspacioActivo(EspacioTrabajoEditor espacio)` | Setzt den Arbeitsbereich, der als ausgewählt erscheint. |
| `void setOnCambiarEspacio(std::function<void (EspacioTrabajoEditor)> cb)` | Setzt den Callback, der beim Wählen eines anderen Arbeitsbereichs aufgerufen wird. |
| `void dibujarPanelSimulacion()` | Zeichnet einen schmalen Streifen am oberen Rand des Viewports über der restlichen Oberfläche, nur mit den Schaltflächen und dem Zustand der Simulation. |
| `const std::string & proyectoActual() const` | Gibt den Namen des aktiven Projekts zurück. |
| `void abrirDialogoExportacion()` | Erzeugt den Exportdialog mit dem aktiven Projekt, falls er nicht existiert, und markiert ihn zur Anzeige. |
| `void abrirDialogoExportacionAndroid(bool desplegarEnDispositivo)` | Erzeugt einen neuen Exportdialog mit ausgewähltem Android (und, falls angefordert, Bereitstellung nach Abschluss) und markiert ihn zur Anzeige. |
| `ExportDialog * dialogoExportacion() const` | Gibt den geöffneten Exportdialog zurück oder `nullptr`, wenn keiner geöffnet ist. |
| `void initGUI() override` | Legt die ImGui-Kennung dieser Instanz auf den Stapel. |
| `void contentGUI() override` | Zeichnet die Menüleiste, die Werkzeugleiste und die Statusleiste. |
| `void endGUI() override` | Nimmt die in `initGUI` auf den Stapel gelegte ImGui-Kennung wieder herunter. |
| `void printGUI() override` | Ist die Oberfläche sichtbar, werden `initGUI`, `contentGUI` und `endGUI` ausgeführt. |

#### `enum SceneMenuBarInterface::AccionSimulacion`

Von den Schaltflächen angeforderte Simulationsaktion: `IniciarDepuracion`, `IniciarJuego`, `Pausa`, `Reset` oder `Terminar`.

#### `struct SceneMenuBarInterface::AccionesEditor`

Callbacks der Menüs Bearbeiten und Objekt: Rückgängig, Wiederholen, alle Objekte auswählen, Auswahl löschen, Objekt oder Kamera erstellen, ihre Aktivierungsbedingungen und der Anbieter der Tastenkürzelzuordnung zur Anzeige der Tasten.

### [`GUI/SceneGUI/SceneMenuBarInterface.cpp`](../../FunshiEngineGL/src/GUI/SceneGUI/SceneMenuBarInterface.cpp)

#### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `static const char * etiquetaVentana(const std::string & nombre)` | Gibt den lokalisierten Anzeigenamen der Fenster zurück, die über das Menü Ventanas umgeschaltet werden, oder `nullptr` für die übrigen. |

### [`GUI/SceneGUI/SceneObjectTree.h`](../../FunshiEngineGL/src/GUI/SceneGUI/SceneObjectTree.h)

#### `class SceneObjectTree`

Wiederverwendbares Widget, das die Szenenhierarchie innerhalb des aktiven Fensters zeichnet: eine Zeile pro `GameObject` mit Symbol, Name und ID, persistentem Aufklappzustand pro ID, Suchfilter, Einfach-, Mehrfach- und Bereichsauswahl, Inline-Umbenennung, Kontextmenüs, modalen Dialogen, Kopieren, Ausschneiden und Einfügen sowie Drag-and-drop. Änderungen am Baum werden nach dem Durchlauf über rückgängig machbare Befehle angewendet; abonniert den `EventBus`, um Zeiger auf gelöschte Objekte zu verwerfen. Der Anker der Bereichsauswahl, die Zwischenablage und die Objekte des Löschdialogs werden als `ObjetoHandle` gespeichert und bei der Verwendung in der Registry aufgelöst.

| Funktion | Beschreibung |
|---|---|
| `SceneObjectTree() = default` | Standardkonstruktor: ohne verknüpfte Szene. |
| `~SceneObjectTree()` | Kündigt das Abonnement des Ereignisbusses. |
| `SceneObjectTree(const SceneObjectTree &) = delete` | Gelöschter Kopierkonstruktor: `SceneObjectTree` kann nicht kopiert werden. |
| `SceneObjectTree & operator =(const SceneObjectTree &) = delete` | Gelöschter Kopierzuweisungsoperator: `SceneObjectTree` kann nicht kopiert werden. |
| `void bindScene(SceneRegistry * value,EditorController * controller,EventBus * bus,bool preservarEstado=false)` | Verknüpft den Baum mit der Szene, dem Editor und dem Bus, setzt seinen Zustand zurück (wobei die geöffneten Knoten erhalten bleiben, wenn `preservarEstado`) und abonniert, um Referenzen beim Löschen von Objekten oder Leeren der Szene zu bereinigen. |
| `void setIconosGUI(IconosGUI * iconos)` | Setzt den Symbol-Provider der Oberfläche. |
| `void setNombreEscena(std::function<std::string ()> nombre)` | Setzt die Funktion, die den Namen der geöffneten Szene für die Zeile der Wurzel liefert. |
| `void setResolutorIconos(const CatalogoIconos * resolutor)` | Setzt den Katalog, der das Symbol jeder Zeile anhand der Hauptkomponente des Objekts auflöst. |
| `void setProveedorAtajos(std::function<const MapaAtajosEditor * ()> proveedor)` | Setzt die Funktion, die die geltende Tastenkürzelzuordnung zurückgibt, die für die Modifikatoren der Mehrfachauswahl verwendet wird. |
| `void setFiltro(const char * filtro)` | Setzt den Suchtext; `nullptr` oder leer zeigt alle Objekte an. |
| `void draw()` | Zeichnet die Szenenzeile und den gefilterten Baum, löst beim Loslassen der Maus die Einfach-, Umschalt- oder Bereichsauswahl auf, wendet die verzögerten Operationen an, verarbeitet die Tastenkürzel, hebt mit einem Klick ins Leere die Auswahl auf und zeichnet die modalen Dialoge. Die sichtbaren Zeilen werden vor dem Zeichnen mit `aplanarFilasJerarquia` abgeflacht, und nur die im Fenster werden gezeichnet. |
| `bool sinResultados() const` | Gibt `true` zurück, wenn der letzte `draw` mit Filter kein Objekt gefunden hat. |
| `const std::set<int> & nodosAbiertos() const` | Gibt die ids der Objekte mit aufgeklapptem Knoten zurück. |
| `const std::vector<GameObject * > & ordenVisible() const` | Gibt in Vorordnung die Objekte der sichtbaren Zeilen des letzten Frames zurück (offene Knoten und Filter), ohne die umbenannte Zeile, auch wenn sie außerhalb des Fensters liegen und nicht gezeichnet wurden. |
| `std::size_t filasDibujadas() const` | Gibt zurück, wie viele Objektzeilen das letzte `draw()` gezeichnet hat: die im Fenster, die umbenannte, die mit geöffnetem Kontextmenü und die gezogene. |
| `void fijarNodosAbiertos(const std::set<int> & ids)` | Ersetzt die IDs der geöffneten Knoten und markiert, dass ImGui deren Öffnungszustand beim nächsten Zeichnen synchronisieren soll. |
| `TreeIG::RowResult drawRow(GameObject * object,bool wasOpen)` | Zeichnet die Zeile eines Objekts (Inline-Umbenennungsfeld, wenn bearbeitet wird, oder Hintergrund, Pfeil, Symbol, Name und ID), registriert den Klick für die Auswahl, öffnet mit Doppelklick das Umbenennen, bietet das Kontextmenü an und verarbeitet das Ziehen von Objekten, Dateien und Komponenten, wobei die Operationen verzögert werden. Gibt das Ergebnis der Zeile für den Durchlauf zurück. |
| `void dibujarFilas()` | Zeichnet die abgeflachten Zeilen mit `ImGuiListClipper`. Die umbenannte Zeile (höher) wird separat zwischen dem oberen und dem unteren Abschnitt gezeichnet; die Zeile, deren Kontextmenü im vorherigen Frame offen war, und die gezogene werden auch außerhalb des Fensters einbezogen. |
| `void dibujarFila(std::size_t indice)` | Zeichnet die Zeile `indice` mit demselben ID-Stapel und derselben Einrückung, die sie innerhalb der offenen `TreeNode`s ihrer Vorfahren hätte (für jeden Vorfahren seine id, die id `##fila` und eine Einrückungsebene), und aktualisiert die offenen Knoten, wenn der Benutzer den Pfeil angeklickt hat. |
| `void dibujarFilaEscena()` | Zeichnet die Wurzelzeile mit dem Namen der Szene: wählt sie beim Anklicken aus, bietet ein Menü zum Erstellen von Objekten, Anzeigen der Eigenschaften oder Leeren der Szene und akzeptiert abgelegte Objekte, um sie auf die oberste Ebene zu verschieben. |
| `std::string nombreEscenaVisible() const` | Gibt den von der konfigurierten Funktion gelieferten Namen der Szene zurück oder, wenn dieser leer ist, den Namen des Wurzelobjekts. |
| `void applyDeferredOperations()` | Wendet nach dem Durchlauf mit rückgängig machbaren und gruppierten Befehlen die ausstehenden Operationen an: neu zuordnen, eine abgelegte Datei anwenden, eine gezogene Komponente klonen, Objekte oder Oberflächenelemente erzeugen, auf die Wurzel entschachteln, die Szene leeren, löschen und einfügen (duplizieren und, falls ausgeschnitten wurde, die Originale löschen). |
| `void resetState(bool limpiarNodosAbiertos=true)` | Verwirft die ausstehenden Zeiger und Operationen, die laufende Auswahl und die Zwischenablage; wenn `limpiarNodosAbiertos`, werden auch die geöffneten Knoten vergessen. |
| `void unbind()` | Kündigt das Abonnement des Ereignisbusses, falls vorhanden. |
| `void dibujarDialogosModales()` | Zeichnet den aktiven Dialog: ID ändern (positiv oder 0 für die Wurzel; bei einer ID, die bereits ein anderes Objekt verwendet, bleibt der Dialog offen und zeigt den Hinweis), umbenennen, ein oder mehrere Objekte löschen, die Szene leeren oder ein Prefab erstellen, und wendet bei Bestätigung die Änderung an oder belässt die Operation verzögert. |
| `void manejarAtajos()` | Bei fokussiertem Fenster und ohne aktives Feld wird die Auswahl ohne Nachkommen mit Strg+C oder Strg+X in der Zwischenablage gespeichert und mit Strg+V das Einfügen unter dem ausgewählten Objekt oder in der Wurzel eingeplant. |
| `static bool esDescendiente(GameObject * nodo,GameObject * ancestro)` | Gibt `true` zurück, wenn `ancestro` unter den Eltern von `nodo` vorkommt. |
| `static std::vector<ObjetoHandle> handlesDe(const std::vector<GameObject * > & objetos)` | Gibt die Handles der Nicht-Null-Objekte in derselben Reihenfolge zurück. |
| `std::vector<GameObject * > resolverObjetos(const std::vector<ObjetoHandle> & handles) const` | Gibt die Szenenobjekte mit diesen Handles in derselben Reihenfolge zurück und lässt nicht mehr registrierte aus; ohne gebundene Szene gibt es eine leere Liste zurück. |
| `void prepararFiltro()` | Durchläuft den Baum einmal pro Frame, um die Objekte mit Kindern und, wenn ein Filter vorhanden ist, die sichtbaren (die übereinstimmenden und ihre Vorfahren) zu vermerken; markiert, ob es keine Treffer gab. |
| `ImTextureID iconoDe(GameObject * object) const` | Gibt das Symbol des Objekts entsprechend seiner repräsentativsten Komponente zurück oder das generische Objektsymbol, wenn der Katalog keines liefert. |

#### `enum SceneObjectTree::DialogoTipo`

Aktiver modaler Dialog des Baums: `Ninguno`, `CambiarID`, `Renombrar`, `Eliminar`, `CrearPrefab` oder `VaciarEscena`.

### [`GUI/SceneGUI/SceneSelectedInterface.h`](../../FunshiEngineGL/src/GUI/SceneGUI/SceneSelectedInterface.h)

#### `class SceneSelectedInterface`

Fenster der Szenenhierarchie (`SelectedObjects`), abgeleitet von `GeneralUserInterface`. Zeichnet eine Leiste mit Erstellen-Schaltfläche und Suchfeld und delegiert den Baum an `SceneObjectTree`; die Auswahl wird im `EditorController` gelesen und geschrieben.

| Funktion | Beschreibung |
|---|---|
| `void dibujarMenuCrear()` | Zeichnet, falls geöffnet, das Popup der Erstellen-Schaltfläche mit den Optionen einfaches Objekt und Kamera. |
| `SceneSelectedInterface(bool stateGUI)` | Erzeugt das Fenster `SelectedObjects` mit der gegebenen Sichtbarkeit. |
| `void bindScene(SceneRegistry * value,EditorController * controller,EventBus * bus,bool preservarEstado=false)` | Verknüpft das Fenster und seinen Baum mit der Szene, dem Editor und dem Bus; wird der Zustand nicht bewahrt, löscht sie die Auswahl des Editors. |
| `SceneObjectTree & arbolObjetos()` | Gibt das Baum-Widget des Fensters zurück. |
| `void setNombreEscena(std::function<std::string ()> nombre)` | Übergibt dem Baum die Funktion, die den Namen der Szene liefert. |
| `void setIconosGUI(IconosGUI * iconosG)` | Setzt den Symbol-Provider im Fenster und in seinem Baum. |
| `void setResolutorIconos(const CatalogoIconos * resolutor)` | Übergibt dem Baum den Symbolkatalog pro Komponente. |
| `void setAccionesCrear(std::function<void ()> objeto,std::function<void ()> camara)` | Setzt die Callbacks der Erstellen-Schaltfläche für ein einfaches Objekt und eine Kamera. |
| `void setProveedorAtajos(std::function<const MapaAtajosEditor * ()> proveedor)` | Übergibt dem Baum die Funktion, die die geltende Tastenkürzelzuordnung zurückgibt. |
| `virtual ArbolEnlazado<GameObject * > * getEntitysTree()` | Gibt den Objektbaum der Szene zurück oder `nullptr`, wenn keine Szene vorhanden ist. |
| `virtual GameObject * getReturnableEntity()` | Gibt das im Editor ausgewählte Objekt zurück oder `nullptr`. |
| `virtual void setReturnableEntity(GameObject * object)` | Wählt das Objekt im Editor aus. |
| `virtual ListaDE<GameObject * > * getGameObjects()` | Gibt die Objektliste der Szene zurück oder `nullptr`, wenn keine Szene vorhanden ist. |
| `void initGUI() override` | Wendet den Stil des Editors an, öffnet das Fenster und legt die ImGui-Kennung der Instanz auf den Stapel. |
| `void contentGUI() override` | Zeichnet die Leiste mit der Erstellen-Schaltfläche und der Suche sowie in einem Kindfenster die Box mit dem gefilterten Baum und einem Kontextmenü zum Erstellen eines einfachen Objekts (über einen rückgängig machbaren Befehl) oder eines Oberflächenelements in der Wurzel. |
| `void endGUI() override` | Nimmt die ImGui-Kennung vom Stapel, schließt das Fenster und stellt den Stil wieder her. |
| `void printGUI() override` | Ist das Fenster sichtbar, werden `initGUI`, `contentGUI` und `endGUI` ausgeführt. |
| `void createGameObject(GameObject * newGameObject)` | Übernimmt den Besitz des rohen Objekts und erstellt es über die Überladung mit `std::unique_ptr` in der Wurzel. |
| `void createGameObject(std::unique_ptr<GameObject> object)` | Erstellt das Objekt über den Editor als Kind der Szenenwurzel; tut nichts ohne Objekt oder ohne Editor. |
| `void addChildGameObject(GameObject * parent,GameObject * object)` | Übernimmt den Besitz des Objekts und erzeugt es über den Editor als Kind von `parent`; ohne Elternknoten oder ohne Editor wird das Objekt zerstört. |
| `void replaceRootGameObject(GameObject * newRoot)` | Übernimmt den Besitz des Objekts, leert die Szene vom Editor aus und installiert es als neue Wurzel. |
| `void clearGameObjects()` | Leert die Szene über den Editor oder, ohne Editor, direkt in der Registry. |
| `void refreshGameObjectView()` | Fordert die Szene auf, ihre Objektansicht neu zu erzeugen. |
| `bool deleteObjectByID(int id)` | Entfernt das Objekt mit dieser ID über den Editor. Gibt `true` zurück, wenn es entfernt wurde. |

### [`GUI/SceneGUI/SeleccionArbol.h`](../../FunshiEngineGL/src/GUI/SceneGUI/SeleccionArbol.h)

#### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `template<typename T> T anteriorVisible(const std::vector<T> & ordenVisible,const T & actual,const T & vacio)` | Gibt das Element vor `actual` in der sichtbaren Reihenfolge zurück: `vacio`, wenn die Liste leer ist, das letzte, wenn `actual` nicht vorhanden ist, und das erste, wenn es bereits das erste ist. |
| `template<typename T> std::vector<T> todosSinRaiz(const std::vector<T> & ordenVisible,const T & raiz,const T & vacio)` | Gibt die Elemente der sichtbaren Reihenfolge ohne die Wurzel und ohne die `vacio`-Werte zurück. |

## GUI/SimuladorMovil

Simulation von Bildschirmen mobiler Geräte in der Szenenansicht des Editors. Definiert Profile von Telefonen und Tablets mit ihrer Auflösung und ihrem sicheren Bereich, berechnet den effektiven Bildschirm je nach Ausrichtung und zeichnet das Gehäuse des Geräts mit der Textur der Szene, dem sicheren Bereich und einem Touch-Indikator.

### [`GUI/SimuladorMovil/PerfilDispositivoMovil.h`](../../FunshiEngineGL/src/GUI/SimuladorMovil/PerfilDispositivoMovil.h)

#### `enum OrientacionMovil`

Ausrichtung des simulierten Telefonbildschirms: `Horizontal` oder `Vertical`.

#### `struct SafeAreaMovil`

Ränder des sicheren Bereichs eines Mobilbildschirms in Pixeln: oben, unten, links und rechts.

#### `struct PerfilDispositivoMovil`

Profil eines simulierten Mobilgeräts: Kennung, sichtbarer Name, Auflösung im Querformat, ob es eine Notch hat, und Ränder des sicheren Bereichs im Querformat.

#### `struct ResolucionMovil`

Auflösung des simulierten Bildschirms in Pixeln (Breite und Höhe) für die gewählte Ausrichtung.

#### `struct RectPantallaSimulada`

Rechteck auf dem Bildschirm, in das der simulierte Bildschirm gezeichnet wird: Position, Größe und angewendete Skalierung im Verhältnis zur Geräteauflösung.

| Funktion | Beschreibung |
|---|---|
| `bool valida() const` | Gibt `true` zurück, wenn das Rechteck eine Breite und Höhe größer als 1 und eine positive Skalierung hat. |

#### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `inline const std::array<PerfilDispositivoMovil,5> & perfilesPredefinidos()` | Gibt die statische Tabelle mit fünf vordefinierten Geräteprofilen zurück: Telefon 16:9 HD, Google Pixel 8, Samsung Galaxy S24, Telefon 18:9 und Tablet 16:10. |
| `inline ResolucionMovil calcularResolucionEfectiva(const PerfilDispositivoMovil & perfil,OrientacionMovil orientacion)` | Gibt die effektive Auflösung des Profils zurück (mit einem Minimum von 160 Pixeln pro Seite), wobei Breite und Höhe im Hochformat vertauscht werden. |
| `inline SafeAreaMovil calcularSafeAreaEfectiva(const PerfilDispositivoMovil & perfil,OrientacionMovil orientacion)` | Gibt den effektiven sicheren Bereich zurück: im Querformat den des Profils; im Hochformat wandert der Notch-Rand an den oberen Rand, der untere bleibt erhalten und die seitlichen bleiben auf 0. |
| `inline RectPantallaSimulada ajustarEnContenedor(float panelX,float panelY,float panelW,float panelH,int resW,int resH,float margenBisel=24.0f)` | Berechnet das zentrierte Rechteck, in das der Bildschirm von `resW` × `resH` innerhalb des Panels passt, abzüglich `margenBisel` an jedem Rand und unter Beibehaltung des Seitenverhältnisses (Mindestskalierung 0.05). Gibt ein leeres Rechteck zurück, wenn die Auflösung nicht positiv ist. |
| `inline bool mapearPuntoPantalla(float mouseX,float mouseY,const RectPantallaSimulada & rect,int resW,int resH,float & outX,float & outY)` | Rechnet die Mausposition in Koordinaten des simulierten Bildschirms (in Gerätepixeln) um und schreibt sie in `outX` und `outY`. Gibt `false` zurück, wenn das Rechteck ungültig ist oder der Punkt außerhalb davon liegt. |

### [`GUI/SimuladorMovil/SimuladorTelefonoGUI.h`](../../FunshiEngineGL/src/GUI/SimuladorMovil/SimuladorTelefonoGUI.h)

#### `class SimuladorTelefonoGUI`

Telefonsimulator der Szenenansicht des Editors. Speichert, ob er aktiv ist, das Geräteprofil (vordefiniert oder benutzerdefiniert), die Ausrichtung und die Optionen für sicheren Bereich und Touch-Anzeige; zeichnet die Steuerleiste, das Gehäuse mit der Szenentextur und die Touch-Anzeige und stellt das Bildschirmrechteck zur Zuordnung der Eingabe bereit.

| Funktion | Beschreibung |
|---|---|
| `bool activo() const` | Gibt `true` zurück, wenn die Telefonansicht aktiv ist. |
| `void establecerActivo(bool a)` | Aktiviert oder deaktiviert die Telefonansicht. |
| `void alternar()` | Schaltet die Telefonansicht zwischen aktiv und inaktiv um. |
| `OrientacionMovil orientacion() const` | Gibt die aktuelle Ausrichtung des simulierten Bildschirms zurück. |
| `void alternarOrientacion()` | Schaltet die Ausrichtung zwischen Quer- und Hochformat um. |
| `PerfilDispositivoMovil perfilActual() const` | Gibt das ausgewählte Profil zurück; ist es das benutzerdefinierte, wird eines mit der gewählten, auf 240–3840 × 240–2160 begrenzten Auflösung, ohne Notch und mit einem unteren Rand von 16 erstellt. |
| `ResolucionMovil resolucionActual() const` | Gibt die effektive Auflösung des aktuellen Profils in der aktuellen Ausrichtung zurück. |
| `SafeAreaMovil safeAreaActual() const` | Gibt den effektiven sicheren Bereich des aktuellen Profils in der aktuellen Ausrichtung zurück. |
| `bool mostrarSafeArea() const` | Gibt `true` zurück, wenn der Umriss des sicheren Bereichs gezeichnet wird. |
| `bool simularTactil() const` | Gibt `true` zurück, wenn der Touch-Indikator über dem simulierten Bildschirm gezeichnet wird. |
| `const RectPantallaSimulada & rectPantalla() const` | Gibt das beim letzten Zeichnen berechnete Rechteck des simulierten Bildschirms zurück. |
| `void limpiarRectPantalla()` | Setzt das Rechteck des simulierten Bildschirms auf leer zurück. |
| `float renderBarraControles(ImTextureID iconoEscritorio=ImTextureID_Invalid,ImTextureID iconoTelefono=ImTextureID_Invalid,OpcionesVistaEscena * opcionesVista=nullptr,bool mallaDisponible=true)` | Zeichnet die überlagerte Leiste der Szenenansicht: Auswahl Desktop/Telefon, Modus Schattiert/Gitter (falls `mallaDisponible`), Schalter für Raster, Gizmos und Statistiken sowie bei aktivem Telefon Geräteauswahl und benutzerdefinierte Auflösung, Ausrichtung, sicherer Bereich, Touch und ein Menü zum Starten des Android-Emulators oder von scrcpy. Gibt die verbrauchte Höhe zurück. |
| `RectPantallaSimulada dibujarMarcoYTextura(ImDrawList * drawList,ImTextureID texturaEscena,float areaX,float areaY,float areaW,float areaH)` | Zeichnet mit `drawList` den Hintergrund, das Telefongehäuse mit Schatten und Seitentasten, die Szenentextur mit invertierter V-Koordinate, die Notch, die Gestenleiste und optional den sicheren Bereich. Speichert das Rechteck des simulierten Bildschirms und gibt es zurück, leer, wenn der Bereich zu klein ist. |
| `void dibujarIndicadorTactil(ImDrawList * drawList) const` | Zeichnet einen Kreis unter dem Cursor, wenn er sich über dem simulierten Bildschirm befindet, größer und hervorgehoben, solange die linke Maustaste gedrückt gehalten wird; tut nichts, wenn der Simulator oder die Touch-Option deaktiviert ist. |

## GUI/Tema

Visuelles Theme des Editors auf Basis von ImGui: Oberflächenskalierung je nach Monitor oder Benutzereinstellung, Laden der Schriftarten Noto Sans (normal, fett und monospaced, mit eingebundenem Japanisch) und Anwenden des hellen oder dunklen Stils mit Akzentfarbe. Löst außerdem die semantischen Farben für Fehler, Warnung, Erfolg und abgeschwächten Text auf, die die Panels verwenden.

### [`GUI/Tema/Escala.h`](../../FunshiEngineGL/src/GUI/Tema/Escala.h)

#### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `inline float px(float pixelesDeDiseno)` | Wandelt ein Maß in Designpixeln (ausgelegt für eine 13-px-Schrift) in reale Pixel um, skaliert mit der aktuellen ImGui-Schriftgröße. |
| `inline ImVec2 px(float x,float y)` | Wandelt ein Paar von Maßen in Designpixeln in einen `ImVec2` in realen Pixeln um, indem `px(float)` auf jede Komponente angewendet wird. |

### [`GUI/Tema/EscalaInterfaz.h`](../../FunshiEngineGL/src/GUI/Tema/EscalaInterfaz.h)

#### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `void fijarPreferencia(float factor)` | Speichert die in Opciones gewählte Skalierungspräferenz: 0 bedeutet automatisch (die des Monitors), jeder andere Wert ist der gewählte Faktor; negative Werte werden als 0 gespeichert. |
| `float preferencia()` | Gibt die gespeicherte Skalierungseinstellung zurück (0 bedeutet automatisch). |
| `void fijarEscalaDelMonitor(float escala)` | Speichert die vom System für den Monitor des Fensters gemeldete Skalierung; ignoriert nicht positive Werte. |
| `float vigente()` | Gibt die verwendete Skalierung zurück: die Benutzereinstellung, wenn sie positiv ist, andernfalls die des Monitors, begrenzt auf [0.5, 4]. |
| `bool tomarCambio()` | Gibt `true` zurück, wenn sich die geltende Skalierung seit der letzten Abfrage geändert hat, und registriert sie als gemeldet; wird verwendet, um den Stil außerhalb eines ImGui-Frames nur einmal erneut anzuwenden. |

### [`GUI/Tema/FuentesEditor.h`](../../FunshiEngineGL/src/GUI/Tema/FuentesEditor.h)

#### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `bool cargar()` | Lädt in den ImGui-Atlas Noto Sans Regular, Bold und Monospace, wobei jeder die japanische Schrift beigemischt wird, und setzt die Basisgröße des Stils. Fehlt die Regular-Schrift, verwendet sie die Standardschrift von ImGui und gibt `false` zurück; fehlende optionale Schriften werden über `stderr` gemeldet. |
| `ImFont * negrita()` | Gibt die fette Schrift Noto Sans zurück oder, wenn sie nicht geladen wurde, die aktuelle ImGui-Schrift; gibt nach `cargar` nie `nullptr` zurück. |
| `ImFont * monoespaciada()` | Gibt die vom Terminal und vom Code-Editor verwendete Schrift Noto Sans Mono zurück oder, wenn sie nicht geladen wurde, die aktuelle ImGui-Schrift; gibt nach `cargar` nie `nullptr` zurück. |

### [`GUI/Tema/FuentesEditor.cpp`](../../FunshiEngineGL/src/GUI/Tema/FuentesEditor.cpp)

#### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `void cargarBufferJapones(const std::string & ruta)` | Liest den vollständigen Inhalt der japanischen Schriftdatei unter `ruta` in den internen Puffer; ist der Pfad leer oder schlägt das Lesen fehl, bleibt der Puffer leer. |
| `void fusionarJapones()` | Führt die im Speicher abgelegte japanische Schriftart mit der zuletzt zum ImGui-Atlas hinzugefügten Schriftart zusammen, ohne dass der Atlas den Besitz des Buffers übernimmt; tut nichts, wenn der Buffer leer ist. |

### [`GUI/Tema/TemaEditor.h`](../../FunshiEngineGL/src/GUI/Tema/TemaEditor.h)

#### `enum TemaEditor::RolColor`

Bedeutungstragende Farben, die die Panels anfordern, statt einen `ImVec4` festzulegen: `Error`, `Aviso`, `Exito` und `Atenuado`. Werden je nach hellem oder dunklem Theme und Schwarzweißmodus aufgelöst.

#### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `ImVec4 acento(const Apariencia & ap)` | Gibt die Akzentfarbe des Profils stets deckend zurück; im Schwarzweißmodus gibt sie sie in Grau umgewandelt zurück. |
| `void aplicarEstilo(const Apariencia & ap)` | Wendet auf ImGui den vollständigen Stil des Profils ausgehend vom Werksstil an: helles oder dunkles Theme, benutzerdefinierte Basisrollen, Rundungen und Abstände, von der Akzentfarbe abgeleitete Rollen (Felder, Kopfzeilen, Ränder, Links und Dock-Tabs), Entsättigung im Schwarzweißmodus und aktuelle Skalierung von Größen und Schrift. Speichert das Profil als aktuelles; zweimaliges Anwenden mit demselben Profil ergibt dasselbe Ergebnis. |
| `void reaplicarEstilo()` | Wendet das letzte Erscheinungsprofil erneut mit `aplicarEstilo` an, zum Beispiel beim Ändern der Oberflächenskalierung. |
| `ImVec4 color(RolColor rol,const Apariencia & ap)` | Gibt die Farbe der Rolle für das angegebene Profil zurück: die benutzerdefinierte Farbe des Profils, falls vorhanden, andernfalls einen vordefinierten dunklen Ton für helles Theme bzw. hellen Ton für dunkles Theme; im Schwarzweißmodus wird sie in Grau umgewandelt. Erfordert keinen ImGui-Kontext. |
| `ImVec4 color(RolColor rol)` | Gibt die Farbe der Rolle für das zuletzt mit `aplicarEstilo` angewendete Profil zurück. |
| `void texto(RolColor rol,const char * formato,...)` | Zeichnet formatierten Text im Stil von `printf` in der Farbe der angegebenen Rolle, gleichwertig zu `ImGui::TextColored`. |

### [`GUI/Tema/TemaEditor.cpp`](../../FunshiEngineGL/src/GUI/Tema/TemaEditor.cpp)

#### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `ImVec4 conAlpha(const ImVec4 & c,float a)` | Gibt eine Kopie der Farbe zurück, deren Alphakanal durch `a` ersetzt ist. |
| `ImVec4 escalar(const ImVec4 & c,float f)` | Gibt die Farbe zurück, deren RGB-Komponenten mit `f` multipliziert sind, wobei der Alphawert erhalten bleibt. |
| `ImVec4 aGris(const ImVec4 & c)` | Gibt die gemäß ihrer Luminanz in Grau umgewandelte Farbe zurück und bewahrt das Alpha. |
| `ImVec4 mezclar(const ImVec4 & base,const ImVec4 & con,float t)` | Mischt das RGB von `base` linear in Richtung des von `con` gemäß `t` (0 liefert `base` und 1 liefert `con`) und behält das Alpha von `base` bei. |
| `ImVec4 aImVec4(const ColorOpcional & c)` | Wandelt eine `ColorOpcional` in einen `ImVec4` um, indem ihre vier RGBA-Komponenten kopiert werden. |
| `void pisar(ImGuiStyle & s,const Apariencia & ap,RolTema rol,ImGuiCol col)` | Ersetzt die Farbe `col` des ImGui-Stils durch die Farbe der Rolle `rol` des Erscheinungsprofils, nur wenn der Benutzer sie angepasst hat. |
| `Apariencia & perfilVigente()` | Gibt eine Referenz auf das zuletzt angewendete Erscheinungsprofil zurück, gespeichert in einer statischen Variablen, die die Panels abfragen, wenn sie Farben nach Rolle anfordern. |

## GUI/Terminal

Konsolenfenster des Editors. Vereint in zwei Registerkarten das Log des Editors (von einer anderen Oberfläche bereitgestellt) und ein integriertes Terminal, das mittels `TerminalSession` und `TerminalEmulator` eine Shell im Projektverzeichnis ausführt, sie mit ImGui Zelle für Zelle zeichnet (einschließlich vektorieller Box-, Block- und Braille-Glyphen) und Tastatur, Maus und Zwischenablage in xterm-Sequenzen übersetzt.

### [`GUI/Terminal/TerminalGlifos.h`](../../FunshiEngineGL/src/GUI/Terminal/TerminalGlifos.h)

#### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `inline ImU32 colorConEscalaAlfa(ImU32 col,float factor)` | Gibt die Farbe zurück, deren Alphakanal mit `factor` multipliziert und auf [0, 255] begrenzt ist. |
| `inline bool dibujarVectorial(ImDrawList * dl,char32_t cp,ImVec2 pos,float w,float h,ImU32 col)` | Zeichnet in die Zelle (`pos`, `w`, `h`) Braille-Glyphen (U+2800–U+28FF), Blockelemente (U+2580–U+259F) und Rahmenzeichen (U+2500–U+257F) mit pixelgenau ausgerichteten Vektorprimitiven. Gibt `false` zurück, wenn der Codepunkt nicht zu diesen Bereichen gehört oder nicht unterstützt wird, damit er als Text gezeichnet wird. |

### [`GUI/Terminal/TerminalInterface.h`](../../FunshiEngineGL/src/GUI/Terminal/TerminalInterface.h)

#### `class TerminalInterface`

Konsolenfenster des Editors, abgeleitet von `GeneralUserInterface`. Zeigt einen Tab Protokoll mit von Callbacks bereitgestelltem Inhalt und Leiste sowie einen Tab Terminal, der eine Shell im Projektverzeichnis startet, ihren Bildschirm mit `TerminalEmulator` emuliert und Auswahl, Verlauf, Zwischenablage, Tastatur und Maus verwaltet.

| Funktion | Beschreibung |
|---|---|
| `explicit TerminalInterface(bool visible)` | Erzeugt das Fenster mit der angegebenen Sichtbarkeit, stellt die Liste der verfügbaren Shells zusammen (PowerShell und cmd unter Windows; `$SHELL` und bekannte ausführbare Shells auf anderen Systemen) und dimensioniert den Emulator auf 80×24. |
| `void setDirectorioProyecto(const std::string & directorio)` | Ändert sich das Verzeichnis, wird es gespeichert, die aktive Sitzung gestoppt und Fokus, Auswahl und Scrollposition des Verlaufs zurückgesetzt. |
| `void setContenidoRegistro(std::function<void ()> dibujar)` | Setzt die Funktion, die den Inhalt der Registerkarte Log zeichnet. |
| `void setBarraRegistro(std::function<void ()> dibujar)` | Setzt die Funktion, die die Steuerelemente des Logs in der Leiste der Konsole zeichnet. |
| `void mostrarRegistro()` | Bewirkt, dass der Tab Protokoll im nächsten Frame ausgewählt ist. |
| `void contentGUI() override` | Zeichnet den Tab Terminal: Leiste mit Projekt, Shell-Auswahl und Starten, Unterbrechen oder Schließen; passt Spalten und Zeilen an den Platz an, verarbeitet die Ausgabe der Shell, sendet ihre Antworten zurück und zeichnet Hintergründe, Auswahl, Text, Glyphen und Cursor. Anschließend werden Maus, Kontextmenü und Tastatur verarbeitet. |
| `void printGUI() override` | Öffnet das Fenster, sofern es sichtbar ist, zeichnet die Tab-Auswahl Protokoll und Terminal mit der Protokollleiste und zeigt den Inhalt des gewählten Tabs an; ohne Protokollinhalt wird immer das Terminal angezeigt. |
| `void iniciar()` | Startet die gewählte Shell im Projektverzeichnis mit den aktuellen Abmessungen, setzt Emulator, Verlauf und Auswahl zurück und gibt dem Terminal den Fokus. Ist kein Projekt vorhanden oder startet die Sitzung nicht, wird der Fehler gespeichert. |
| `void limpiarSeleccion()` | Verwirft die Textauswahl und ihren Ziehzustand. |
| `void enviarPegadoPortapapeles()` | Sendet der Shell den Text der Zwischenablage mit in Wagenrückläufe umgewandelten Zeilenumbrüchen und, wenn der Emulator es anfordert, zwischen Bracketed-Paste-Markierungen. |
| `void copiarSeleccionAlPortapapeles() const` | Kopiert den Text der ausgewählten Zellen Zeile für Zeile und ohne nachgestellte Leerzeichen in die Zwischenablage. |
| `void procesarTecladoTerminal()` | Erfasst bei fokussiertem Terminal und ohne geöffnete Popups die Tastatur und sendet an die Shell die Sequenzen für Enter, Tab, Rückschritt, Escape, xterm-Sondertasten, Strg-Kombinationen und UTF-8-Text (mit ESC-Präfix für Alt) und verarbeitet Kopieren und Einfügen. |
| `void procesarRatonTerminal(const ImVec2 & origen,float anchoCaracter,float altoLinea,bool hovered)` | Rechnet die Mausposition in eine Zelle um und sendet, wenn die Terminalanwendung die Maus erfasst, Klicks, Ziehvorgänge, Bewegung und Mausrad an sie; andernfalls wird mit dem Rad im Verlauf gescrollt und die Auswahl verwaltet. Ein Klick außerhalb entfernt den Fokus. |
| `void enviarEventoRaton(int boton,int col1,int fila1,bool presionado,bool movimiento)` | Sendet der Shell ein Mausereignis mit Taste, Spalte und Zeile (1-basiert) und Modifikatoren, im SGR-Format, wenn der Emulator es angefordert hat, oder im X10-Format, wenn die Koordinaten 223 nicht überschreiten. |
| `const TerminalEmulator::Celda * celdaVisibleEn(unsigned x,unsigned y) const` | Gibt die sichtbare Zelle an (`x`, `y`) unter Berücksichtigung des Verlaufs-Scrollens zurück oder `nullptr`, wenn sie außerhalb des Bereichs liegt. |
| `~TerminalInterface()` | Stoppt die Shell-Sitzung. |

### [`GUI/Terminal/TerminalInterface.cpp`](../../FunshiEngineGL/src/GUI/Terminal/TerminalInterface.cpp)

#### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `std::string caracterUtf8(unsigned int caracter)` | Codiert einen Unicode-Codepunkt in UTF-8; gibt für Surrogate oder Werte außerhalb des Bereichs eine leere Zeichenkette zurück. |
| `void resolverColoresCelda(const TerminalEmulator::Celda & c,ImU32 & fg,ImU32 & bg,bool & pintarBg)` | Berechnet die Vorder- und Hintergrundfarben einer Zelle aus ihrer RGB-Farbe oder aus der 256er-Palette (mit Helligkeit bei Fettdruck), wendet inverse Darstellung und Abdunklung an und gibt in `pintarBg` an, ob der Hintergrund gezeichnet werden muss. |
| `int codigoModificadorXterm(const ImGuiIO & io)` | Gibt den xterm-Modifikatorcode (1 + Shift·1 + Alt·2 + Ctrl·4) entsprechend den gedrückten Tasten zurück. |
| `std::string secuenciaEspecialXterm(ImGuiKey tecla,int mod,bool cursorApp)` | Gibt die xterm-Escape-Sequenz für Pfeiltasten, Pos1, Ende, Einfügen, Entfernen, Bild auf, Bild ab und F1–F12 mit dem gegebenen Modifikator zurück, wobei der Anwendungs-Cursormodus verwendet wird, wenn `cursorApp`; leere Zeichenkette für andere Tasten. |
| `bool esAsciiSimpleBatch(const std::string & texto)` | Gibt `true` zurück, wenn der Text ein einzelnes druckbares ASCII-Zeichen ist, das sich zur Gruppierung in einem Textabschnitt eignet. |

## GUI/Widgets

Bibliothek gemeinsam genutzter ImGui-Steuerelemente der Editorpanels. Definiert die aus dem Theme abgeleitete Graupalette, den kompakten Stil des Inspektors, Zeilen mit Beschriftung und Wert (Zahlen, Vektoren mit farbigen Achsen, Schieberegler, Farben, Combo-Boxen, Text), einklappbare Komponentenfelder, Standard-Modals und Panel-Steuerelemente wie Registerkarten, Suchfelder, segmentierte Gruppen, Listenzeilen, Brotkrumen, Karten, Menüs und Stufenfilter; enthält außerdem die Übereinstimmungsregeln der Suchfelder.

### [`GUI/Widgets/Busqueda.h`](../../FunshiEngineGL/src/GUI/Widgets/Busqueda.h)

#### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `inline char minuscula(char c)` | Gibt den ASCII-Großbuchstaben `c` in Kleinbuchstaben umgewandelt zurück; jedes andere Byte, einschließlich UTF-8-Bytes, wird unverändert zurückgegeben. |
| `inline bool filtroVacio(const char * filtro)` | Gibt an, ob der Filter null, leer oder nur aus Leerzeichen und Tabulatoren besteht, in welchem Fall er nichts filtert. |
| `inline bool coincide(const char * texto,const char * filtro)` | Gibt an, ob `texto` den `filtro` enthält, ohne ASCII-Groß- und Kleinschreibung zu unterscheiden und unter Ignorierung von Leerzeichen und Tabulatoren an den Enden des Filters. Gibt `true` zurück, wenn der Filter leer ist, und `false`, wenn `texto` null ist. |
| `inline bool coincide(const std::string & texto,const char * filtro)` | Überladung von `coincide` für einen `std::string`: wendet dieselbe Suche auf `texto.c_str()` an. |

### [`GUI/Widgets/Widgets.h`](../../FunshiEngineGL/src/GUI/Widgets/Widgets.h)

#### `struct Widgets::Edicion`

Von den Steuerelementen zurückgegebener Bearbeitungszustand: `cambio` (hat sich in diesem Frame geändert), `empezo` (das Feld wurde aktiviert) und `termino` (wurde nach einer Änderung losgelassen). Ermöglicht es den Panels, einen Ziehvorgang zu einem einzigen Rückgängig-Befehl zusammenzufassen.

| Funktion | Beschreibung |
|---|---|
| `Edicion & operator \|=(const Edicion & otra)` | Kombiniert eine andere Bearbeitung feldweise mit logischem OR mit dieser und gibt `*this` zurück. |
| `explicit operator bool() const` | Explizite Umwandlung in `bool`: gibt `cambio` zurück. |

#### `struct Widgets::Paleta`

Neutrale Grautöne des Editors für Fenster, Boxen, Kopfzeilen, Ränder, Felder (normal, unter dem Cursor, aktiv, Rand) und Schaltflächen. Werden aus dem aktuellen Theme abgeleitet: dunkle Grautöne beim dunklen Theme und helle beim hellen Theme.

#### `struct Widgets::CampoObjeto`

Daten eines Referenzfelds auf ein Asset oder Objekt: angezeigter Name, Text für den leeren Zustand, Detail für den Tooltip und Symbol.

#### `struct Widgets::AccionCampoObjeto`

In einem Referenzfeld erkannte Aktionen: `elegir` (die Auswahlschaltfläche wurde gedrückt) und `doble` (Doppelklick auf das Feld).

#### `struct Widgets::OpcionesCaja`

Optionen einer Komponentenbox: Symbol, Zeiger auf das Aktiv-Kontrollkästchen (`nullptr` ohne Kontrollkästchen), ob sie geöffnet startet, ob sie in diesem Frame geöffnet erzwungen wird, ob sich der Hintergrund bis zum Ende des Fensters streckt und ob das Drei-Punkte-Menü weggelassen wird.

#### `struct Widgets::ResultadoCaja`

Ergebnis von `comenzarCaja`: ob die Box geöffnet blieb, ob das Drei-Punkte-Menü gedrückt wurde und ob sich das Aktiv-Kontrollkästchen geändert hat.

#### `struct Widgets::Segmento`

Segment einer Gruppe zusammenhängender Schaltflächen: optionales Symbol, optionaler Text und optionaler Tooltip.

#### `enum Widgets::Nivel`

Stufe einer Meldung für die Symbole und Filter der Konsole: `Info`, `Aviso` oder `Error`.

#### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `std::uint64_t contadorEdiciones()` | Gibt den globalen Zähler der von den Steuerelementen in `Widgets` erzeugten Bearbeitungen zurück; der Inspektor vergleicht ihn vor und nach dem Zeichnen eines Panels, um das Objekt als geändert zu markieren. |
| `void notificarEdicion()` | Erhöht den globalen Bearbeitungszähler um eins. |
| `void fijarFuenteTitulo(ImFont * fuente)` | Registriert die fette Schriftart, die die Titel der Boxen und Karten verwenden. |
| `ImFont * fuenteNegrita()` | Gibt die registrierte Titelschriftart zurück oder, falls keine vorhanden ist, die aktuelle Schriftart von ImGui. |
| `Paleta paleta()` | Gibt die dem aktuellen Theme entsprechende `Paleta` zurück, mit unterschiedlichen festen Werten für das dunkle und das helle Theme. |
| `void comenzarEstilo()` | Legt die Farben der Palette (Fensterhintergrund, Felder, Ränder, Schaltflächen, Trenner, Schieberegler) und die kompakten Maße des Inspektors auf den Stapel und erhöht den Verschachtelungszähler. Muss vor `ImGui::Begin` aufgerufen und mit `terminarEstilo` abgeschlossen werden. |
| `void terminarEstilo()` | Nimmt die von `comenzarEstilo` gestapelten Farben und Maße vom Stapel und verringert die Verschachtelung; ist kein Stil geöffnet, geschieht nichts. |
| `ImVec4 colorBarraFija()` | Gibt die Hintergrundfarbe der festen Leisten (Menüleiste und Statusleiste) zurück: Dunkelgrau bei dunklem Theme und Hellgrau bei hellem Theme. |
| `float anchoModalEstandar()` | Gibt die Standardbreite der Modals zurück (460 skalierte Pixel). |
| `bool comenzarModal(const char * titulo,bool * abierto=nullptr,ImGuiWindowFlags flags=ImGuiWindowFlags_AlwaysAutoResize\|ImGuiWindowFlags_NoSavedSettings,const ImVec2 & tamanoInicial=ImVec2 (0.0f,0.0f))` | Öffnet ein im Viewport zentriertes modales Popup im Stil des Editors. Mit `AlwaysAutoResize` wird die Breite festgelegt (`tamanoInicial.x` oder der Standardwert, bis zu 90 % des Viewports) und nur die Höhe angepasst; gibt `true` zurück, wenn das Modal offen ist, und hat bei Rückgabe von `false` den Stil bereits wiederhergestellt. |
| `void terminarModal()` | Schließt das modale Popup und nimmt die von `comenzarModal` angewendete Hintergrundfarbe und den Stil vom Stapel. |
| `float ladoIconoCabecera()` | Gibt die Seitenlänge der Kopfzeilensymbole der Boxen zurück: das 1,4-Fache der Schriftgröße, gerundet. |
| `ImU32 colorEje(int eje)` | Gibt die Farbe der Achse `eje` zurück (0 = X rot, 1 = Y grün, 2 = Z blau, auf diesen Bereich begrenzt); im Schwarzweiß-Theme werden drei unterscheidbare Grautöne zurückgegeben. |
| `float bordeDerecho()` | Gibt die Bildschirm-X-Koordinate des rechten Rands des verfügbaren Inhalts zurück (der geöffneten Box oder des Fensters). |
| `float anchoEtiqueta()` | Gibt die Breite der Beschriftungsspalte der aktuellen Zeile zurück: 38 % der Zeile mit einem Minimum von 70 skalierten Pixeln, ohne die Hälfte der Zeile zu überschreiten. |
| `void etiqueta(const char * texto)` | Zeichnet die Beschriftung einer Zeile, mit Auslassungspunkten gekürzt, zeigt den vollständigen Text in einem Tooltip an, wenn er nicht hineinpasst, und belässt den Cursor in derselben Zeile am Anfang der Wertspalte, auf ein ganzes Pixel ausgerichtet. |
| `float anchoValor()` | Gibt die Breite vom Cursor bis zum rechten Rand zurück, mit einem Minimum von 1. |
| `Edicion campoFloat(const char * texto,float * valor,float paso=0.05f,float minimo=0.0f,float maximo=0.0f,const char * formato="%.2f")` | Zeichnet eine Zeile mit Beschriftung und einem `DragFloat`, der die Wertspalte einnimmt, mit der gegebenen Schrittweite, den Grenzen und dem Format, und gibt seine `Edicion` zurück. |
| `Edicion campoVector(const char * texto,float * valores,int componentes,float paso=0.05f,float minimo=0.0f,float maximo=0.0f,const char * formato="%.2f")` | Zeichnet eine Zeile mit 1 bis 4 Gleitkommakomponenten in einer einzigen Zeile; jede trägt ein farbiges Kennzeichen mit dem Buchstaben der Achse, das ebenfalls gezogen werden kann, um den Wert zu ändern. Mit null `texto` zeichnet sie nur die Werte ab dem Cursor; gibt die kombinierte `Edicion` zurück. |
| `inline Edicion campoVector3(const char * texto,float valores[3],float paso=0.05f,float minimo=0.0f,float maximo=0.0f,const char * formato="%.2f")` | Abkürzung für `campoVector` mit drei Komponenten (X, Y, Z). |
| `inline Edicion campoVector2(const char * texto,float valores[2],float paso=0.05f,float minimo=0.0f,float maximo=0.0f,const char * formato="%.2f")` | Abkürzung für `campoVector` mit zwei Komponenten (X, Y). |
| `bool casilla(const char * texto,bool * valor)` | Zeichnet eine Zeile mit Beschriftung und einem Kontrollkästchen; gibt `true` zurück, wenn es sich geändert hat, und erhöht den Bearbeitungszähler. |
| `bool ejesBool(const char * texto,bool * x,bool * y,bool * z)` | Zeichnet eine Zeile mit drei Kontrollkästchen X, Y und Z; gibt `true` zurück, wenn sich eines geändert hat, und erhöht den Bearbeitungszähler. |
| `Edicion campoEntero(const char * texto,int * valor,float paso=0.1f,int minimo=0,int maximo=0)` | Zeichnet eine Zeile mit Beschriftung und einem `DragInt` mit der gegebenen Schrittweite und den gegebenen Grenzen und gibt seine `Edicion` zurück. |
| `Edicion campoDeslizador(const char * texto,float * valor,float minimo,float maximo,const char * formato="%.2f",int banderas=0)` | Zeichnet eine Zeile mit einem textlosen Schieberegler, der den Großteil des Werts einnimmt, und einem ziehbaren numerischen Feld rechts daneben, stets auf `[minimo, maximo]` begrenzt; gibt die kombinierte `Edicion` beider zurück. |
| `Edicion campoDeslizadorEntero(const char * texto,int * valor,int minimo,int maximo,const char * formato="%d")` | Ganzzahlige Version von `campoDeslizador`: ein `SliderInt` und rechts ein begrenzter `DragInt`; gibt die kombinierte `Edicion` zurück und meldet die Bearbeitungen. |
| `Edicion campoRango(const char * texto,float * minimo,float * maximo,float paso=0.05f,float limiteBajo=0.0f,float limiteAlto=0.0f,const char * formato="%.2f")` | Zeichnet eine Zeile mit zwei Gleitkommafeldern, Minimum und Maximum, getrennt durch einen Bindestrich; liegt das Maximum unter dem Minimum, wird es angeglichen. Gibt die kombinierte `Edicion` zurück. |
| `bool campoCombo(const char * texto,int * actual,const char * const * opciones,int cantidad)` | Zeichnet eine Zeile mit Beschriftung und einem Dropdown mit `cantidad` Optionen; gibt `true` zurück, wenn sich die Auswahl geändert hat, und erhöht den Bearbeitungszähler. |
| `bool campoTexto(const char * texto,char * buffer,size_t tamano,int banderas=0)` | Zeichnet eine Zeile mit Beschriftung und einem `InputText` auf `buffer` mit `tamano` Bytes und den gegebenen Flags; gibt das Ergebnis von `InputText` zurück und erhöht den Bearbeitungszähler, wenn sich etwas geändert hat. |
| `bool campoTextoMultilinea(const char * texto,std::string & valor,float alto=0.0f)` | Zeichnet eine Zeile mit einem mehrzeiligen Textfeld auf `valor` (Standardhöhe 3,5 Zeilen) unter Verwendung eines temporären Puffers mit 1024 zusätzlichen Bytes; bei Änderung aktualisiert sie `valor`, meldet die Bearbeitung und gibt `true` zurück. |
| `void barraProgreso(float fraccion,const char * texto=nullptr,float ancho=-1.0f)` | Zeichnet einen abgerundeten Fortschrittsbalken mit Feldhintergrund, Füllung in der Akzentfarbe gemäß `fraccion` (begrenzt auf [0, 1]), Rand und optionalem zentriertem Text; mit `ancho` kleiner oder gleich 0 nimmt er die verfügbare Breite ein. |
| `void nota(const char * formato,...)` | Zeichnet formatierten Text im Stil von `printf` in gedämpfter Farbe und mit automatischem Zeilenumbruch. |
| `void notaValor(const char * texto)` | Zeichnet gedämpften Text, der in der Wertespalte beginnt und am rechten Rand der Box umbricht. |
| `void textoSeleccionable(const char * id,const std::string & texto,float ancho=-1.0f,bool fondoTransparente=true,const ImVec4 * colorTexto=nullptr)` | Zeichnet ein schreibgeschütztes `InputText` mit einer Kopie von `texto`, optional ohne Rahmen und Hintergrund und mit eigener Textfarbe, sowie ein Kontextmenü, das den gesamten Text in die Zwischenablage kopiert. |
| `void textoMultilineaSeleccionable(const char * id,const std::string & texto,const ImVec2 & tamano=ImVec2 (-1.0f,0.0f),bool fondoTransparente=false,const ImVec4 * colorTexto=nullptr,float maxAlto=240.0f)` | Zeichnet ein schreibgeschütztes mehrzeiliges Feld mit Bildlauf und einem Kontextmenü zum Kopieren des gesamten Textes. Ist `tamano.y` kleiner oder gleich 0, wird die Höhe anhand der Zeilen und der verfügbaren Breite bis `maxAlto` geschätzt. |
| `Edicion campoColor(const char * texto,float * rgb,bool conHex=true)` | Zeichnet eine Zeile mit einem RGB-Farbmuster, das beim Drücken eine Auswahl öffnet, und, falls `conHex`, einen Hexadezimal-Editor daneben; gibt die kombinierte `Edicion` zurück. |
| `Edicion campoColor4(const char * texto,float * rgba,bool conHex=true)` | Wie `campoColor`, aber mit Alphakanal: Das Muster lässt die Transparenz erkennen, und die Auswahl enthält einen Alpha-Balken. |
| `int filaBotones(const char * const * textos,int cantidad,bool deshabilitado=false)` | Zeichnet `cantidad` Schaltflächen, die sich die Zeilenbreite auf ganze Pixel ausgerichtet teilen; gibt den Index der gedrückten Schaltfläche zurück oder -1. Mit `deshabilitado` werden sie inaktiv angezeigt. |
| `bool segmentado(const char * const * textos,int cantidad,int * elegido,int columnas=0,float ancho=0.0f)` | Zeichnet Optionsschaltflächen mit Einfachauswahl, verteilt auf `columnas` (alle in einer Zeile, wenn 0), über `ancho` oder die Zeilenbreite, wobei die gewählte hervorgehoben wird; gibt im Frame, in dem eine gedrückt wird, `true` zurück und speichert ihren Index in `elegido`. |
| `AccionCampoObjeto campoObjeto(const char * texto,const CampoObjeto & campo)` | Zeichnet eine Zeile mit einem vertieften Feld, das Symbol und Namen der Referenz (oder den leeren Text in Grau) anzeigt, und einer Schaltfläche mit Auswahlsymbol rechts. Lässt das Feld als letztes Element, um Drag-and-drop zu akzeptieren, und gibt die erkannten Aktionen zurück. |
| `bool seccion(const char * titulo,bool abiertaPorDefecto=false)` | Öffnet eine einklappbare Untergruppe (`TreeNodeEx`) ohne Hintergrund und Rahmen, die die verfügbare Breite einnimmt; gibt `true` zurück, wenn sie geöffnet ist, und wird in diesem Fall mit `terminarSeccion` geschlossen. |
| `void terminarSeccion()` | Schließt die von `seccion` geöffnete Untergruppe mit `TreePop`. |
| `bool botonAncho(const char * texto)` | Zeichnet eine zentrierte Schaltfläche von mindestens 160 skalierten Pixeln oder 60 % der verfügbaren Breite; gibt beim Drücken `true` zurück. |
| `void bloqueIcono(ImTextureID icono)` | Zeichnet einen quadratischen Block von der Höhe zweier Zeilen mit Kopfzeilenhintergrund und zentriertem Symbol und lässt den Cursor rechts davon in der ersten Zeile. |
| `ResultadoCaja comenzarCaja(const char * titulo,const char * id,const OpcionesCaja & opciones={})` | Öffnet eine Komponentenbox: zeichnet den Kopf mit Pfeil, Symbol, optionalem Kontrollkästchen, fettem Titel und Menü, schaltet beim Anklicken den eingeklappten Zustand um und wendet, wenn sie offen ist, eine Einrückung an und begrenzt den Arbeitsbereich. Belässt den Kopf als letztes Element und legt den Zustand auf einen Stapel (bis zu 8 verschachtelte Boxen); wird immer mit `terminarCaja` geschlossen. |
| `void terminarCaja()` | Schließt das zuletzt geöffnete Feld: Stellt die Einrückung und den Arbeitsbereich wieder her, zeichnet im Hintergrundkanal den Körper und den Rahmen mit der endgültigen Höhe, führt die Kanäle zusammen und setzt den Cursor unter das Feld. |
| `void comenzarEstiloPestanas()` | Legt Farben und Maße der Tabs der angedockten Fenster auf den Stapel, überschreibt die in jedem angedockten Fenster gespeicherten Tab-Farben und blendet die Fenstermenü-Schaltfläche sowie das Schließkreuz des ausgewählten Tabs aus, bis die Maus darüberfährt. |
| `void terminarEstiloPestanas()` | Nimmt die Farben und Maße der Registerkarten vom Stapel und stellt die gespeicherte Position der Fenstermenü-Schaltfläche und die gespeicherte Mindestbreite des Schließen-Kreuzes wieder her. |
| `int banderasNodosDock()` | Gibt die Knotenflags des DockSpace zurück, die den Tab-Stil begleiten: ohne Fenstermenü-Schaltfläche und ohne Schließen-Schaltfläche. |
| `void comenzarBarraPanel()` | Zeichnet am oberen Rand des aktuellen Fensters einen grauen Streifen von Rand zu Rand mit einer unteren Linie und zentriert den Cursor darin vertikal für die Steuerelemente der Leiste. |
| `void terminarBarraPanel()` | Setzt den Cursor mit einem zusätzlichen Rand unter den Streifen der Panel-Leiste. |
| `bool campoBuscar(const char * id,char * buffer,size_t tamano,float ancho=0.0f,const char * pista=nullptr)` | Zeichnet ein Suchfeld mit grauem Hinweis und einer links gezeichneten Lupe; mit `ancho` kleiner oder gleich 0 nimmt es den Rest der Zeile ein. Gibt `true` zurück, wenn sich der Text geändert hat. |
| `bool botonMas(const char * id,const char * ayuda=nullptr)` | Zeichnet eine Schaltfläche mit einem "+"-Zeichen und einem nach unten gerichteten Pfeil, der anzeigt, dass sie ein Menü öffnet, mit optionalem Tooltip; gibt beim Drücken `true` zurück. |
| `bool botonIcono(const char * id,ImTextureID icono,const char * ayuda=nullptr)` | Zeichnet eine quadratische Schaltfläche von der Höhe einer Zeile mit zentriertem Symbol und optionalem Tooltip; gibt beim Drücken `true` zurück. |
| `bool grupoSegmentado(const char * id,const Segmento * segmentos,int cantidad,int * elegido)` | Zeichnet eine Gruppe von Segmenten mit Einfachauswahl und hebt das gewählte hervor; gibt `true` zurück, wenn ein anderes als das aktuelle gedrückt wird, und speichert dessen Index in `elegido`. |
| `float anchoGrupo(const Segmento * segmentos,int cantidad)` | Gibt die Gesamtbreite einer Segmentgruppe zurück, einschließlich des Abstands von einem Pixel zwischen ihnen. |
| `int grupoInterruptores(const char * id,const Segmento * segmentos,int cantidad,const bool * activos)` | Zeichnet eine Gruppe von Segmenten, die als unabhängige Schalter fungieren und gemäß `activos` hervorgehoben werden; gibt den Index des gedrückten Segments zurück oder -1. |
| `float altoFila()` | Gibt die gemeinsame Zeilenhöhe der Listen zurück: die Zeilenhöhe plus 6 skalierte Pixel, gerundet. |
| `void fondoFila(const ImVec2 & minimo,const ImVec2 & maximo,bool seleccionada,bool encima)` | Zeichnet den Hintergrund einer Listenzeile: weicher Akzent mit linker Markierung, wenn sie ausgewählt ist, oder Hervorhebungsgrau, wenn sich der Cursor darüber befindet. |
| `void contenidoFila(const ImVec2 & inicio,float alto,ImTextureID icono,const char * texto,const char * extra,float derecha)` | Zeichnet den Inhalt einer Listenzeile: kleines Symbol, mit Auslassungspunkten gekürzter Text und optional einen grauen, an `derecha` ausgerichteten Wert. |
| `int migas(const char * id,const char * const * partes,int cantidad,ImTextureID icono,float ancho)` | Zeichnet einen Pfad als Breadcrumbs in einer vertieften Box mit einem Symbol am Anfang und Pfeilen zwischen den Teilen; der letzte Teil erscheint in normaler Farbe, die vorherigen in Grau und sind anklickbar. Gibt den Index des angeklickten Teils zurück oder -1. |
| `void tarjeta(const ImVec2 & minimo,const ImVec2 & maximo,ImTextureID icono,const char * nombre,const char * tipo,bool seleccionada,bool encima,bool abierto=false,bool activo=false)` | Zeichnet eine Karte des Inhaltspanels mit Symbolbereich, Name und Typ in Grau; hebt den Rahmen hervor, wenn sie ausgewählt oder aktiv ist, und zeigt eine obere Markierung und einen Punkt, wenn die Datei im Editor geöffnet ist. Zeichnet nur, ohne interaktive Elemente zu erstellen. |
| `void comenzarEstiloMenus()` | Legt den Stil der Dropdown-Menüs auf den Stapel: abgerundete Ränder, Abstände, grauer Hintergrund und graue Ränder sowie graue Köpfe für die geöffnete Option. |
| `void terminarEstiloMenus()` | Nimmt die von `comenzarEstiloMenus` gestapelten Farben und Maße vom Stapel. |
| `bool opcionMenu(const char * texto,ImTextureID icono=ImTextureID_Invalid,const char * atajo=nullptr,bool marcada=false,bool habilitada=true)` | Zeichnet einen Menüeintrag mit Symbol oder Häkchen, Text und Tastenkürzel in einer grauen Pille rechts und zeigt ihn gedämpft an, wenn er deaktiviert ist. Gibt `true` zurück, wenn er im aktivierten Zustand gewählt wird. |
| `bool botonPrincipal(const char * texto,const ImVec2 & tamano)` | Zeichnet eine Schaltfläche mit Hintergrund in der Akzentfarbe und weißem Text; mit Breite 0 nimmt sie die gesamte verfügbare Breite ein. Gibt beim Drücken `true` zurück. |
| `bool filaMenu(const char * id,ImTextureID icono,const char * titulo,const char * descripcion)` | Zeichnet eine große Zeile des Startmenüs über die volle Breite mit Symbol, Titel, grauer Beschreibung und einem Pfeil rechts; gibt beim Anklicken `true` zurück. |
| `bool tarjetaOpcion(const char * id,const ImVec2 & tamano,const char * titulo,const char * texto,bool elegida,ImTextureID imagen=ImTextureID_Invalid)` | Zeichnet eine Auswahlkarte mit Bildbereich in der oberen Hälfte, fettem Titel und umbrochenem Text; die gewählte erhält einen Akzentrahmen und ein Häkchen. Gibt beim Anklicken `true` zurück. |
| `ImU32 colorNivel(Nivel nivel)` | Gibt die Farbe des Stufensymbols zurück: Graublau für Informationen, Bernstein für Warnungen und Rot für Fehler. |
| `void simboloNivel(ImDrawList * lista,const ImVec2 & centro,Nivel nivel,float radio)` | Zeichnet in `lista` einen Kreis in der Farbe der Stufe mit ihrem zentrierten Buchstaben (`i`, `!` oder `x`). |
| `ImU32 colorTextoNivel(Nivel nivel)` | Gibt die Textfarbe einer Meldung entsprechend ihrer Stufe zurück: rötliche Töne für Fehler, Bernstein für Warnungen (unterschiedlich bei dunklem und hellem Theme) und die normale Farbe für Informationen. |
| `int filtrosNivel(const char * id,const int * cantidades,const bool * activos)` | Zeichnet drei aneinandergrenzende Schaltflächen (Informationen, Warnungen und Fehler) mit ihrem Symbol und der Anzahl aus `cantidades`, wobei die inaktiven abgeschwächt werden; gibt den Index der gedrückten zurück oder -1. |
| `void insigniaCantidad(ImDrawList * lista,float derecha,float centroY,int cantidad)` | Zeichnet in `lista` ein abgerundetes Badge mit der Zahl `cantidad`, rechtsbündig an `derecha` und vertikal an `centroY` zentriert. |

### [`GUI/Widgets/Widgets.cpp`](../../FunshiEngineGL/src/GUI/Widgets/Widgets.cpp)

#### `struct Widgets::(anonym)::Colores`

Bereits in `ImU32` umgewandelte Farben, die die Komponentenboxen verwenden: Körper, Kopfzeile, Kopfzeile unter dem Cursor, Rand, Text und abgeschwächter Text.

#### `struct Widgets::(anonym)::EstadoCaja`

Zustand einer geöffneten Box im Box-Stapel: Splitter der Zeichenliste in zwei Kanäle (Inhalt und Hintergrund), Startposition, rechter Rand, Ende der Kopfzeile, ob sie geöffnet ist oder sich bis nach unten streckt, und die Grenzen des Arbeitsbereichs, die beim Schließen wiederhergestellt werden.

#### `struct Widgets::comenzarEstilo::Par`

Lokales Paar von `comenzarEstilo`, das einer ImGui-Farbrolle die Palettenfarbe zuordnet, die dafür auf den Stapel gelegt wird.

#### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `ImVec4 gris(float v)` | Gibt einen opaken grauen `ImVec4` zurück, dessen drei Kanäle gleich `v` sind. |
| `bool temaOscuro()` | Gibt an, ob das geltende Theme dunkel ist, das heißt, ob die Luminanz der ImGui-Textfarbe 0,5 übersteigt. |
| `Colores colores()` | Erstellt die `Colores` der Boxen aus der aktuellen `Paleta` und den Textfarben des ImGui-Stils. |
| `bool temaEnGrises()` | Gibt an, ob das Theme schwarz-weiß ist, indem geprüft wird, ob die Kanäle der Farbe `CheckMark` praktisch gleich sind. |
| `float redondeo()` | Gibt den Rundungsradius der Boxen zurück (4 skalierte Pixel). |
| `float margenCaja()` | Gibt den inneren seitlichen Abstand der Boxen zurück (8 skalierte Pixel). |
| `float margenArribaCaja()` | Gibt den Abstand zwischen der Kopfzeile und dem Inhalt einer Box zurück (5 skalierte Pixel). |
| `Edicion edicionDeArrastre(ImGuiID id,bool cambio)` | Erstellt die `Edicion` eines Steuerelements, das kein ImGui-Feld ist (die Achsenchips): markiert die Änderung im Zustandsspeicher mit `id`, erhöht den globalen Bearbeitungszähler und meldet beim Deaktivieren `termino`, wenn es während des Ziehens Änderungen gab. |
| `Edicion edicionDelItem(bool cambio)` | Erstellt die `Edicion` des letzten ImGui-Elements: erhöht den globalen Zähler, wenn `cambio` vorlag, und übernimmt `empezo` aus `IsItemActivated` und `termino` aus `IsItemDeactivatedAfterEdit`. |

### [`GUI/Widgets/WidgetsModales.cpp`](../../FunshiEngineGL/src/GUI/Widgets/WidgetsModales.cpp)

#### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `bool esTemaOscuro()` | Gibt anhand der Leuchtdichte der ImGui-Textfarbe an, ob das aktuelle Theme dunkel ist. |
| `Edicion edicionControl(bool cambio)` | Erstellt die `Edicion` des letzten ImGui-Elements und ruft `notificarEdicion` auf, wenn eine Änderung vorlag. |

### [`GUI/Widgets/WidgetsPanel.cpp`](../../FunshiEngineGL/src/GUI/Widgets/WidgetsPanel.cpp)

#### `struct Widgets::(anonym)::EstiloGuardado`

Werte des globalen Stils, die `comenzarEstiloPestanas` außerhalb des ImGui-Stapels ändert (Position der Fenstermenü-Schaltfläche und Mindestbreite des Schließkreuzes) und die `terminarEstiloPestanas` wiederherstellt.

#### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `ImVec4 gris(float v,float a=1.0f)` | Gibt einen grauen `ImVec4` zurück, dessen drei Kanäle gleich `v` sind und dessen Deckkraft `a` ist. |
| `ImVec4 acento(float alfa)` | Gibt die Akzentfarbe des Themes (die von `CheckMark`) mit der Deckkraft `alfa` zurück. |
| `ImU32 u32(const ImVec4 & c)` | Wandelt einen `ImVec4` in `ImU32` um, wobei das globale Alpha des Stils angewendet wird. |
| `float redondeoControl()` | Gibt den Rundungsradius der Steuerelemente der Panels zurück (3 skalierte Pixel). |
| `float anchoSegmento(const Segmento & s)` | Berechnet die Breite eines Segments anhand seines Textes und Symbols und des Rahmenabstands; ein Segment ohne Text hat mindestens die Zeilenhöhe plus 6 skalierte Pixel. |
| `template<typename Activo> int dibujarSegmentos(const char * id,const Segmento * segmentos,int cantidad,Activo && activo)` | Zeichnet eine Reihe aneinandergrenzender Segmente mit unsichtbaren Schaltflächen, Akzenthintergrund für die von `activo(i)` markierten, Symbol, Text, Tooltip und gemeinsamem Rand; gibt den Index des angeklickten Segments zurück oder -1. |
