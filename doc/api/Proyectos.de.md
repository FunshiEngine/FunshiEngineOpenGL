# API-Referenz — Proyectos

[Español](Proyectos.md) · [English](Proyectos.en.md) · [Português](Proyectos.pt.md) · [Русский](Proyectos.ru.md) · **Deutsch** · [日本語](Proyectos.ja.md)

Lebenszyklus des aktiven Projekts im Editor: ein Projekt betreten, erstellen, umbenennen, importieren oder löschen gemäß den Anforderungen des Startmenüs, seine Szene und Konfiguration speichern und die verschiedenen Szenen des Projekts über seinen Index verwalten. Enthält die Verwaltung des ImGui-Layouts pro Projekt (`LayoutInterfazProyecto`) und die Überwachung externer Änderungen an den Dateien in `Memory/` (`VigilanteArchivosMemory`).

Jede Datei von `FunshiEngineGL/src/` wird mit ihren Klassen, Structs, Unions und Enums aufgeführt; unter jedem Typ listet eine Tabelle alle seine Memberfunktionen. Funktionen, die zu keinem Typ gehören (frei, auf Namespace-Ebene oder dateiintern), stehen am Ende jeder Datei.

## [`Proyectos/GestorDeProyectos.h`](../../FunshiEngineGL/src/Proyectos/GestorDeProyectos.h)

### `class GestorDeProyectos`

Orchestriert das aktive Projekt des Editors: bereitet es beim Start vor, wechselt in ein anderes Projekt unter Wiederherstellung von Konfiguration, Fenstern und Szene, führt die Anforderungen des `MenuGUI` aus (Öffnen, Erstellen, Umbenennen, Löschen, Trennen, Importieren), speichert Projekt und Szene und schreibt Pfade beim Verschieben von Dateien um. Verwaltet außerdem den Szenenindex des Projekts (Öffnen, Erstellen, Duplizieren, Umbenennen, Löschen, als Anfangsszene markieren) und wendet von `VigilanteArchivosMemory` erkannte externe Änderungen an; erhält `EditorConfig`, `GameScene`, `GUIManager` und `MenuGUI` per Injektion.

| Funktion | Beschreibung |
|---|---|
| `GestorDeProyectos(EditorConfig & config,GameScene * escena,GUIManager * gui,MenuGUI * menu)` | Speichert die nicht besitzenden Referenzen auf die Konfiguration, die Szene, die GUI-Verwaltung und die Fassade des Menüs, ohne aktives Projekt. |
| `const std::string & proyectoActual() const` | Gibt den Namen des aktiven Projekts zurück, leer, wenn keines vorhanden ist. |
| `void fijarProyectoActual(const std::string & nombre)` | Weist den Namen des aktiven Projekts zu, ohne etwas zu laden. |
| `bool hayProyecto() const` | Gibt `true` zurück, wenn ein Projekt aktiv ist. |
| `void fijarAlCambiarProyecto(std::function<void ()> cb)` | Registriert die Funktion, die bei jedem Laden oder Wechsel des aktiven Projekts aufgerufen wird. |
| `void fijarImguiIO(ImGuiIO * io)` | Übergibt dem Layout-Manager das `ImGuiIO`, das beim Start nach dem Manager erstellt wird. |
| `void aplicarImguiIniDelProyectoActual()` | Lässt ImGui die Layoutdatei des aktiven Projekts verwenden oder keine, wenn kein Projekt vorhanden ist. |
| `void prepararProyectoAlArrancar()` | Ist ein Projekt aktiv, wird seine Ordnerstruktur sichergestellt, der Zugriff registriert, das Diagnose-Log auf das Projekt gelenkt, seine Konfiguration und sein Szenenindex neu geladen, GUI und Szene konfiguriert, die Menüleiste aktualisiert, die Szenenansicht fokussiert und der Projektwechsel gemeldet. |
| `void guardarProyectoCompleto(bool forzarGuardarEscena=true)` | Speichert die geöffnete Szene (immer bei `forzarGuardarEscena`, sonst nur bei Änderungen), übernimmt die aktuellen Werte von Menü, Fenstern, Gizmo und Kameras in die Konfiguration, speichert die allgemeine und die Projektkonfiguration und zeigt eine Meldung in der Statusleiste an. Ohne aktives Projekt wird nur gemeldet, dass nichts zu speichern ist. |
| `void sincronizarProyectoDesdeMenu()` | Führt die Projektanforderung des Menüs aus, wenn sich der gewählte Name vom aktiven unterscheidet: Benennt den Ordner um oder wechselt, wenn eine Umbenennung aussteht, oder öffnet bzw. erstellt das Projekt, je nachdem, ob sein Ordner existiert, wobei zuvor der Zustand des aktiven Projekts gespeichert und die Dimension eines neuen Projekts persistiert wird. Lehnt das Erstellen über einem existierenden Ordner oder das Öffnen eines nicht existierenden ab und verbraucht stets die Absicht und den Speicherort des Menüs. |
| `void eliminarProyectoDesdeMenu()` | Verarbeitet die Anforderungen, ein Projekt zu entfernen (löscht den Ordner) oder zu entkoppeln (entfernt es aus der Registry), aktualisiert Tastenkürzel-Profile und Liste; war es das aktive, wird in den Zustand ohne Projekt zurückgekehrt und Asset-Stammverzeichnis und Layout werden geleert. |
| `void importarProyectoDesdeMenu()` | Liegt eine Importanforderung vor, wird die Quelle erneut analysiert und an den angeforderten Ort kopiert oder an ihrem Platz verknüpft, das Ergebnis im Menü hinterlegt und bei Erfolg der Zustand des aktiven Projekts gespeichert und das importierte Projekt geöffnet. |
| `void reflejarProyectoEnMenuBar() const` | Teilt der Menüleiste für den Exportdialog das aktive Projekt und mit, ob es 2D ist; bewirkt nichts ohne Projekt. |
| `void manejarArchivosReubicados(const std::string & rutaAnterior,const std::string & rutaNueva)` | Schreibt in der Szene die Ressourcenpfade, die unter `rutaAnterior` lagen, so um, dass sie auf `rutaNueva` zeigen, und speichert die Szene bei Änderungen sofort. |
| `const IndiceEscenas::Indice & indiceEscenas() const` | Gibt den Szenenindex des aktiven Projekts zurück. |
| `const IndiceEscenas::Entrada & escenaActual() const` | Gibt den Indexeintrag der geöffneten Szene zurück oder die Startszene, wenn die aktuelle Kennung nicht im Index steht. |
| `std::string prefijoEscenaActual() const` | Gibt das Pfadpräfix der Dateien der geöffneten Szene innerhalb des Projekts zurück. |
| `std::string rutaBBDDEscenaActual() const` | Gibt den Pfad des Objektindex (`BBDDObjetos.txt`) der geöffneten Szene zurück. |
| `std::string rutaDirEscenaActual() const` | Gibt den Ordner mit den Objektdateien der geöffneten Szene zurück. |
| `bool abrirEscena(const std::string & id,bool guardarAntes)` | Öffnet eine andere Szene des Projekts: speichert optional die aktuelle, behält ihre aktive und ihre Bearbeitungskamera, stellt die der Zielszene wieder her, lädt sie und speichert die Konfiguration. Gibt `false` zurück, wenn kein Projekt vorhanden ist, die ID nicht existiert oder das Spiel läuft, und `true`, wenn sie bereits geöffnet war. |
| `bool crearEscena(const std::string & nombre,bool guardarAntes,std::string & error)` | Fügt dem Index eine Szene hinzu, erstellt ihren Ordner, schreibt den Index, öffnet die Szene und speichert sie auf der Festplatte. Gibt `false` mit dem Grund in `error` zurück, wenn kein Projekt vorhanden ist, das Spiel läuft oder die Validierung, der Ordner oder das Schreiben fehlschlägt. |
| `bool duplicarEscena(const std::string & id,const std::string & nombre,std::string & error)` | Erstellt eine neue Szene, indem die Dateien der Szene `id` auf der Festplatte kopiert werden (sie wird zuvor gespeichert, wenn sie die geöffnete ist), und fügt sie dem Index hinzu. Gibt `false` mit dem Grund in `error` zurück, wenn die Szene nicht existiert oder das Kopieren bzw. Schreiben des Index fehlschlägt, wobei die Teilkopie gelöscht wird. |
| `bool renombrarEscena(const std::string & id,const std::string & nombre,std::string & error)` | Ändert den sichtbaren Namen der Szene im Index und schreibt ihn auf die Festplatte. Gibt `false` mit dem Grund in `error` zurück, wenn die Validierung oder das Schreiben fehlschlägt, ohne den Index im Speicher zu ändern. |
| `bool borrarEscena(const std::string & id,std::string & error)` | Entfernt die Szene aus dem Index, schreibt ihn und löscht anschließend ihre Dateien und ihren gespeicherten Zustand. Gibt `false` mit dem Grund in `error` zurück, wenn sie nicht existiert, die geöffnete Szene ist oder das Schreiben des Index fehlschlägt. |
| `bool marcarEscenaInicial(const std::string & id,std::string & error)` | Markiert die Szene als diejenige, mit der das Spiel beginnt, und schreibt den Index. Gibt `false` mit dem Grund in `error` zurück, wenn die Validierung oder das Schreiben fehlschlägt. |
| `void fijarAlCambiarEscena(std::function<void ()> cb)` | Registriert die Funktion, die aufgerufen wird, wenn sich die geöffnete Szene oder der Szenenindex ändert. |
| `void revisarArchivosExternosProyecto(float dt)` | Aktualisiert den Watcher von `Memory/` und registriert externe Änderungen an Konfiguration oder Index; außerhalb des Spielmodus wird die externe Konfiguration angewendet und der Index neu gelesen, wobei die Startszene geöffnet wird, falls die geöffnete verschwunden ist. |
| `void revisarIndiceEscenasExterno()` | Ruft `revisarArchivosExternosProyecto` mit einem Zeitschritt von 0.016 s auf. |
| `void notificarConfigProyectoGuardada()` | Markiert die Projektkonfiguration nach einem eigenen Speichervorgang als mit der Festplatte synchronisiert, damit sie nicht als externe Änderung gewertet wird. |
| `CatalogoEscenasJuego::Catalogo catalogoJuego()` | Aktualisiert Index und Konfiguration, falls sie sich auf der Festplatte geändert haben, und gibt den Szenenkatalog für das laufende Spiel zurück, mit der aktiven Kamera jeder Szene; leer, wenn kein Projekt vorhanden ist. |
| `void fijarArrancarEnEscenaInicial(bool inicial)` | Gibt an, ob beim Laden des Index die Startszene statt der zuletzt im Editor geöffneten geöffnet wird. |
| `void configurarVigilanteMemory()` | Löscht die wartenden externen Änderungen und konfiguriert den Überwacher für den Ordner `Memory/`, die Konfiguration und den Index des aktiven Projekts oder leert ihn, wenn kein Projekt vorhanden ist. |
| `void recordarSelloIndice()` | Markiert den Szenenindex als mit der Festplatte synchronisiert. |
| `void recordarSelloConfig()` | Markiert die Projektkonfiguration als mit der Festplatte synchronisiert. |
| `bool refrescarIndiceDesdeDiscoSiCambio()` | Hat sich der Index auf der Festplatte geändert, wird er erneut gelesen und als synchronisiert markiert. Gibt `true` zurück, wenn er ersetzt wurde, und `false`, wenn kein Projekt vorhanden ist, er sich nicht geändert hat oder nicht gelesen werden konnte. |
| `void aplicarConfigExternaEnEditor()` | Lädt die außerhalb des Editors geänderte Projektkonfiguration neu und wendet, falls sie sich geändert hat, Fenster, Gizmo, aktive Kamera und Bearbeitungskamera auf die Szene und die GUI an. |
| `void cargarIndiceEscenas()` | Liest den Szenenindex des Projekts (oder verwendet den Standardindex, wenn er beschädigt ist), konfiguriert den Überwacher und wählt die zu öffnende Szene: die Startszene, falls angefordert, oder die zuletzt geöffnete, sofern sie noch existiert; passt die gespeicherten Kameras dieser Szene an. |
| `bool escribirIndiceEscenas(std::string & error)` | Schreibt den Szenenindex auf die Festplatte und markiert ihn als synchronisiert. Gibt bei einem Fehlschlag `false` mit dem Grund in `error` zurück. |
| `void cargarEscenaActual()` | Leert den Rückgängig-Verlauf, setzt die Dimension, lädt die geöffnete Szene und wendet die gespeicherte aktive und Bearbeitungskamera auf sie an. |
| `void guardarEstadoActivo()` | Wenn ein Projekt aktiv ist, speichert es in dessen Konfiguration den Zustand von Fenstern, Gizmo und Kameras und schreibt sie auf die Festplatte. |
| `void entrar(const std::string & destino)` | Wechselt das aktive Projekt zu `destino`: registriert den Zugriff, legt das Asset-Stammverzeichnis fest, leert globale Registrierungen und Caches, schaltet das Layout um, lädt Konfiguration und Index, stellt Fenster wieder her, lädt die Szene mit der richtigen Dimension, wendet Gizmo und Kameras an und benachrichtigt über die Projekt- und Szenenänderungen. |
| `void procesarCargaIniDiferida()` | Führt den wartenden Ladevorgang des Projektlayouts aus; muss nach `ImGui::NewFrame()` aufgerufen werden. |
| `void enfocarVistaEscenaAlEntrar()` | Aktiviert den Arbeitsbereich Escena, schließt den Texteditor und fordert an, den Tab der Szenenansicht zu fokussieren, sobald das Layout geladen ist. |
| `void aplicarFocoVistaEscenaSiPendiente()` | Fokussiert den Tab Szenenansicht, falls eine Anforderung ausstand und das Layout bereits geladen ist. |

## [`Proyectos/GestorDeProyectosEscenas.cpp`](../../FunshiEngineGL/src/Proyectos/GestorDeProyectosEscenas.cpp)

### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `std::string bbddDe(const std::string & prefijo)` | Gibt den Pfad des Objektindex einer Szene zurück: das Präfix gefolgt von `BBDDObjetos.txt`. |
| `std::string manifiestoDe(const std::string & prefijo)` | Gibt den Pfad des Asset-Manifests einer Szene zurück: das Präfix gefolgt von `SceneAssets.json`. |
| `std::string carpetaDe(const std::string & prefijo)` | Gibt den Objektordner einer Szene zurück: das Präfix gefolgt von `/`. |

## [`Proyectos/LayoutInterfazProyecto.h`](../../FunshiEngineGL/src/Proyectos/LayoutInterfazProyecto.h)

### `class LayoutInterfazProyecto`

Verwaltet die ImGui-Layoutdatei (`imgui.ini`) des aktiven Projekts, die in dessen Ordner `Memory/` gespeichert wird: entscheidet, welche Datei ImGui verwendet, schreibt das Layout des ausgehenden Projekts heraus und lädt das des eingehenden im nächsten Frame, wenn dessen Fenster bereits existieren.

| Funktion | Beschreibung |
|---|---|
| `void fijarImguiIO(ImGuiIO * io)` | Weist das `ImGuiIO` zu, auf dem die Layout-Datei konfiguriert wird. |
| `void aplicarProyecto(const std::string & nombreProyecto)` | Setzt die `imgui.ini` des angegebenen Projekts als ImGui-Layoutdatei oder keine, wenn der Name leer ist. |
| `void conmutarProyecto(const std::string & nombreProyecto)` | Sichert das aktuelle Layout, wendet das des angegebenen Projekts an und plant dessen verzögertes Laden sowie den Fokus auf die Szenenansicht ein. |
| `void volcarLayoutVigente()` | Schreibt das aktuelle Layout in die aktive ImGui-Datei auf die Festplatte, falls eine vorhanden ist. |
| `void procesarCargaDiferida()` | Liegt ein wartender Ladevorgang vor, wird das Layout mit `ImGui::LoadIniSettingsFromDisk` von der Festplatte gelesen und die Dock-Knoten werden im aktuellen Frame als lebendig markiert, damit sie ihre Andockung behalten. |
| `void pedirFocoVistaEscena()` | Registriert eine Anforderung, den Tab Szenenansicht zu fokussieren. |
| `void aplicarFocoVistaEscenaSiPendiente()` | Liegt eine Fokusanforderung vor und ist kein Laden mehr ausstehend, wählt sie den Tab Szenenansicht in seinem Dock aus und gibt ihm den Fokus; wartet, wenn das Fenster noch nicht existiert. |

## [`Proyectos/VigilanteArchivosMemory.h`](../../FunshiEngineGL/src/Proyectos/VigilanteArchivosMemory.h)

### `class VigilanteArchivosMemory`

Erkennt externe Änderungen an `ConfiguracionProyecto.json` und `Escenas.json` innerhalb von `Memory/` durch Vergleich von Stempeln (Existenz, Datum und Größe). Verwendet `FileSystemWatcher`, um zu wissen, wann die Festplatte abgefragt werden soll, mit einer Ersatzabfrage und einer Stabilisierungszeit, bevor eine Änderung gemeldet wird; nicht kopierbar.

| Funktion | Beschreibung |
|---|---|
| `VigilanteArchivosMemory()` | Standardkonstruktor: unkonfigurierter Überwacher. |
| `~VigilanteArchivosMemory()` | Standarddestruktor: gibt den eigenen `FileSystemWatcher` frei. |
| `VigilanteArchivosMemory(const VigilanteArchivosMemory &) = delete` | Gelöschter Kopierkonstruktor: `VigilanteArchivosMemory` kann nicht kopiert werden. |
| `VigilanteArchivosMemory & operator =(const VigilanteArchivosMemory &) = delete` | Gelöschter Kopierzuweisungsoperator: `VigilanteArchivosMemory` kann nicht kopiert werden. |
| `void configurar(const std::string & directorioMemory,const std::string & rutaConfig,const std::string & rutaIndice,float debounceSegundos=0.15f)` | Konfiguriert die Konfigurations- und Indexpfade sowie die Stabilisierungszeit, erstellt einen `FileSystemWatcher` für den Ordner `Memory/`, falls er existiert, und übernimmt die aktuellen Stempel als synchronisiert. |
| `void limpiar()` | Gibt den Watcher frei und kehrt in den unkonfigurierten Zustand zurück. |
| `void marcarConfigSincronizada()` | Verbraucht die Benachrichtigungen des Watchers und übernimmt den aktuellen Stempel der Konfiguration als synchronisiert, wobei die laufende Stabilisierung verworfen wird. |
| `void marcarIndiceSincronizado()` | Verbraucht die Benachrichtigungen des Watchers und übernimmt den aktuellen Stempel des Index als synchronisiert, wobei die laufende Stabilisierung verworfen wird. |
| `void actualizar(float dt,bool & outCambioConfig,bool & outCambioIndice)` | Schreitet um `dt` voran und entscheidet, ob Stempel abgefragt werden: wenn der Watcher Aktivität gemeldet hat oder die Ersatzabfrage fällig ist (2.5 s mit nativer Überwachung, 0.5 s ohne). Schreibt in die Ausgaben, ob sich die Konfiguration oder der Index stabil geändert haben. |
| `bool configCambioEnDisco() const` | Berechnet den aktuellen Stempel der Konfiguration und gibt `true` zurück, wenn er vom synchronisierten abweicht. |
| `bool indiceCambioEnDisco() const` | Berechnet den aktuellen Stempel des Index und gibt `true` zurück, wenn er sich vom synchronisierten unterscheidet. |
| `static SelloArchivo calcularSello(const std::string & ruta)` | Gibt den Stempel der regulären Datei unter `ruta` zurück (Existenz, Datum in Nanosekunden und Größe); ist der Pfad leer oder keine reguläre Datei, gibt sie einen Stempel für nicht vorhanden zurück. |
| `bool evaluarArchivo(EstadoArchivo & estado,float dt,bool revisarSello)` | Bei `revisarSello` wird der aktuelle Stempel mit dem synchronisierten verglichen und die Stabilisierung gestartet oder neu gestartet; bleibt der Stempel während der Stabilisierungszeit gleich, wird `true` zurückgegeben, wenn er vom synchronisierten abweicht, in allen anderen Fällen `false`. |

### `struct VigilanteArchivosMemory::SelloArchivo`

Fingerabdruck einer Datei zur Erkennung von Änderungen: ob sie existiert, Änderungsdatum in Nanosekunden und Größe in Bytes.

| Funktion | Beschreibung |
|---|---|
| `bool operator ==(const SelloArchivo & otro) const` | Gibt `true` zurück, wenn Existenz, Datum und Größe übereinstimmen. |
| `bool operator !=(const SelloArchivo & otro) const` | Gibt `true` zurück, wenn sich eines der drei Felder unterscheidet. |

### `struct VigilanteArchivosMemory::EstadoArchivo`

Überwachungszustand einer Datei: Pfad, letzter synchronisierter Stempel, letzter beobachteter Stempel und Akkumulator der ausstehenden Stabilisierungszeit.
