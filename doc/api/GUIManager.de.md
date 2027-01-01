# API-Referenz — GUIManager

[Español](GUIManager.md) · [English](GUIManager.en.md) · [Português](GUIManager.pt.md) · [Русский](GUIManager.ru.md) · **Deutsch** · [日本語](GUIManager.ja.md)

Zentrale Komposition der Editoroberfläche. `GUIManager` erstellt und besitzt alle GUI-Fenster und -Dienste, verbindet sie untereinander und mit dem Ereignisbus des Editors, verknüpft sie mit den Ressourcen der aktiven Szene und persistiert die Sichtbarkeit der registrierten Fenster.

Jede Datei von `FunshiEngineGL/src/` wird mit ihren Klassen, Structs, Unions und Enums aufgeführt; unter jedem Typ listet eine Tabelle alle seine Memberfunktionen. Funktionen, die zu keinem Typ gehören (frei, auf Namespace-Ebene oder dateiintern), stehen am Ende jeder Datei.

## [`GUIManager/FirmaClaves.h`](../../FunshiEngineGL/src/GUIManager/FirmaClaves.h)

### `class FirmaClaves`

Schlüsselfolge, mit der eine Zustands-Map (die der Fenster des Menüs) zuletzt aufgebaut wurde. Ist die Folge eines Frames dieselbe wie die gespeicherte, hat die Map diese Schlüssel bereits und es genügt, ihre Werte zu aktualisieren; andernfalls muss sie neu aufgebaut werden. Die neue Folge wird unter Wiederverwendung der Strings gespeichert.

| Funktion | Beschreibung |
|---|---|
| `void comenzar() noexcept` | Beginnt, die Folge des Frames zu durchlaufen. |
| `bool agregar(const std::string & clave)` | Fügt den nächsten Schlüssel hinzu und gibt `true` zurück, wenn die Folge bis einschließlich dieses Schlüssels noch der gespeicherten entspricht; ab dem ersten Unterschied speichert es die neuen Schlüssel und gibt `false` zurück. |
| `bool terminar()` | Gibt `true` zurück, wenn die gesamte Folge der gespeicherten entspricht, und behält die Folge des Frames gespeichert. |
| `void olvidar() noexcept` | Vergisst die gespeicherte Folge: Die nächste ist nie gleich. |

## [`GUIManager/GUIManager.h`](../../FunshiEngineGL/src/GUIManager/GUIManager.h)

### `class GUIManager`

Besitzer und Zugriffspunkt der Editor-Panels (Startmenü, Datei-Explorer, Hierarchie, Inspektor, Menüleiste, Dock, Konsole, Texteditor, Szenen, Mod-Panels, Effektwerkstatt und Arbeitsbereiche für Animationen, Sprites und Effekte), des `EditorEventBus` sowie der Zwischenablage- und Drop-Dienste. Verknüpft die Panels mit der Szene und trennt sie wieder, hält den aktiven Arbeitsbereich und ein Register von Fenstern, deren Sichtbarkeit gespeichert und nach Name umgeschaltet wird.

| Funktion | Beschreibung |
|---|---|
| `std::vector<GeneralUserInterface * > ventanasPersistentes() const` | Gibt die registrierten Fenster zurück, deren Sichtbarkeit persistiert wird; der Objektinspektor wird nicht registriert und bleibt außen vor. |
| `GUIManager(GLFWwindow * window)` | Erzeugt die Fenster und Dienste des Editors: leeren Datei-Explorer mit Zwischenablage und Drop-Empfänger auf `window`, Symbole und deren Katalog, Statusleiste, Konsole, Texteditor, Szenenpanel, Arbeitsbereiche und Oberflächenzustand. Verbindet sie miteinander und mit dem Editorbus, registriert die persistenten Fenster und abonniert die Ereignisse zum Öffnen in Editoren und zum Wechsel der aktiven Kamera. |
| `~GUIManager()` | Löst die Szene, kündigt die Abonnements des Editor-Busses und entfernt die Zwischenablage und den Drop-Empfänger des Explorers, bevor die Panels freigegeben werden. |
| `void bindScene(SceneRegistry * scene,EditorController * editor,EventBus * events,std::function<DimensionProyecto ()> dimensionProvider={})` | Verknüpft die Hierarchie, die Statusleiste, den Inspektor und die Arbeitsbereiche für Animationen und Effekte mit dem gegebenen Szenenregister, Editor-Controller und Ereignisbus; übergibt dem Inspektor außerdem die Audio-Engine und, falls empfangen, den Anbieter der Projektdimension. |
| `void unbindScene()` | Hebt die Referenzen auf Szene, Editor, Audio-Engine und Materialvorschau auf und löst Hierarchie, Statusleiste, Inspektor, Arbeitsbereiche und die Callbacks der Menüleiste von ihnen. Muss vor dem Zerstören der Szene aufgerufen werden. |
| `EditorEventBus * getEditorEventBus()` | Gibt den internen Ereignisbus des Editors zurück, den der Manager besitzt. |
| `MenuGUI * getMenuGUI()` | Gibt die Fassade des Engine-Startmenüs zurück. |
| `TreeFilesInterface * getTreeFilesGUI()` | Gibt das Baum-Panel des Datei-Explorers zurück. |
| `SettingsObjectInterface * getSettingGUI(GameObject * gameObject)` | Gibt den Objektinspektor zurück. Mit `nullptr` wird er ausgeblendet; mit einem Objekt wird ihm der Editor-Controller zugewiesen, das inspizierte Objekt gewechselt, falls es sich vom aktuellen unterscheidet, und er wird sichtbar gemacht. |
| `void removeSettingsGUI()` | Blendet den Objektinspektor aus. |
| `SceneMenuBarInterface * getMenuBarGUI()` | Gibt die Menüleiste der Szene zurück. |
| `SceneMenuBarInterface * getMenuBarGUI(bool * targetBool)` | Weist `targetBool` als Aktivierungsindikator der Menüleiste zu und gibt die Leiste zurück. |
| `SceneSelectedInterface * getSelecteableGUI()` | Gibt das Hierarchie-Panel der Szene zurück. |
| `ContentFolderInterface * getContentFolderGUI()` | Gibt das Ordnerinhalts-Panel des Datei-Explorers zurück. |
| `DockSpaceInterface * getDockSpaceGUI()` | Gibt das Dock-Panel zurück, das die Fenster des Editors anordnet. |
| `IconosGUI * getIconosGUI()` | Gibt den Symbolmanager der GUI zurück. |
| `StatusBarInterface * getStatusBarGUI()` | Gibt die Statusleiste des Editors zurück. |
| `TerminalInterface * getTerminalGUI()` | Gibt das Konsolenfenster zurück. |
| `EditorTextoInterface * getEditorTextoGUI()` | Gibt das Fenster des Texteditors zurück. |
| `PanelesModsInterface * getPanelesModsGUI()` | Gibt den Container der von den geladenen Mods beigesteuerten Panels zurück. |
| `AnimacionesParticulasInterface * getAnimacionesParticulasGUI()` | Gibt das Fenster der Werkstatt für Animationen und Partikel zurück. |
| `PanelEscenas * getPanelEscenasGUI()` | Gibt das Szenenpanel des Projekts zurück. |
| `EditorAnimaciones * getEditorAnimacionesGUI()` | Gibt den Arbeitsbereich für Animationen zurück. |
| `EditorEfectos * getEditorEfectosGUI()` | Gibt den Arbeitsbereich für Effekte zurück. |
| `EditorSprites * getEditorSpritesGUI()` | Gibt den Arbeitsbereich für Sprites zurück. |
| `EspacioTrabajoEditor espacioActivo() const` | Gibt den aktiven Arbeitsbereich des Editors zurück. |
| `void setEspacioActivo(EspacioTrabajoEditor espacio)` | Ändert den aktiven Arbeitsbereich. Beim Verlassen des Szenen-Arbeitsbereichs wird der Zustand der Dock-Registerkarten erfasst, bei der Rückkehr dessen Wiederherstellung angefordert; außerdem wird die Menüleiste aktualisiert. Tut nichts, wenn sich der Arbeitsbereich nicht ändert. |
| `void setTextureManager(TextureManager * manager)` | Weist den Arbeitsbereichen für Sprites und Effekte den Textur-Manager zu. |
| `IEstadoInterfaz * getEstadoInterfaz()` | Gibt den ImGui-Zustand der Tastatur- und Mauserfassung zurück, den das Eingabemodul abfragt. |
| `SidebarOrbitaGUI * getSidebarOrbitaGUI()` | Gibt die Seitenleiste zurück, die den Orbitradius der Kamera anzeigt. |
| `void setAudioEngine(AudioEngine * motor)` | Speichert die Audio-Engine der Szene und übergibt sie dem Inspektor für die Audiokomponenten. |
| `void setPreviewMaterial(IPreviewMaterial * preview)` | Speichert den Materialvorschau-Dienst der Szene, der `nullptr` sein kann, und übergibt ihn dem Inspektor. |
| `void registrarVentana(GeneralUserInterface * ventana)` | Fügt das Fenster der zentralen Registry hinzu, wenn es nicht `nullptr` ist und noch nicht registriert war; seine Sichtbarkeit wird fortan persistiert und kann über den Namen umgeschaltet werden. |
| `void configurarProyecto(const std::string & nombreProyecto)` | Bereitet die GUI für das Projekt `nombreProyecto` vor: kehrt in den Szenenbereich zurück, schließt die Dateien des Texteditors, legt das Verzeichnis der Konsole fest und konfiguriert den Ordner `src` des Projekts im Datei-Explorer und in den Bereichen für Animationen, Effekte und Sprites. |
| `void setDimensionProyecto(DimensionProyecto dimension)` | Speichert die Dimension des Projekts (2D oder 3D) und gibt sie an den Animations-Arbeitsbereich weiter. |
| `void restaurarEstadosVentanas(const std::map<std::string,bool> & estados)` | Wendet auf jedes registrierte Fenster die unter seinem Namen gespeicherte Sichtbarkeit an; der Texteditor bleibt ausgeblendet, wenn er keinen Eintrag hat. Stellt außerdem den Zustand der in der Map vorhandenen Mod-Panels wieder her. |
| `std::map<std::string,bool> obtenerEstadosVentanas() const` | Gibt eine Zuordnung mit der aktuellen Sichtbarkeit jedes registrierten Fensters und jedes Mod-Panels zurück, indiziert nach Fensternamen. |
| `void setEstadoVentana(const std::string & nombre,bool abierta)` | Ändert die Sichtbarkeit des unter diesem Namen registrierten Fensters; handelt es sich um den Texteditor und wird er geöffnet, wird für ihn der Fokus angefordert. Stimmt kein registriertes Panel überein, wird der Zustand auf das Mod-Panel mit diesem Namen angewendet. |
| `void sincronizarVentanasMenu(bool ventanaCamarasAbierta=false)` | Aktualisiert die Kontrollkästchen des Menüs Fenster mit der aktuellen Sichtbarkeit der Fenster, einschließlich des Kamerafensters gemäß `ventanaCamarasAbierta`, und die Liste der Mod-Panels. Sind die Fensterschlüssel dieselben wie im vorherigen Frame, ändert es nur die Werte der Map des Menüs; haben sie sich geändert, baut es sie neu auf. Die Liste der Mod-Panels wird nur ersetzt, wenn sie sich ändert. Wird einmal pro Frame aufgerufen. |
