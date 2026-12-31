# API-Referenz — FunshiEngineGL

[Español](README.md) · [English](README.en.md) · [Português](README.pt.md) · [Русский](README.ru.md) · **Deutsch** · [日本語](README.ja.md)

Vollständige Referenz der Klassen, Structs, Unions, Enums und Funktionen des Quellcodes in `FunshiEngineGL/src/`, gegliedert nach Modul (Ordner der ersten Ebene). Bibliotheken von Drittanbietern (`ImGui`, `miniaudio`, `ImGuizmo` und `External/`) sind nicht Teil dieser Referenz. Die Architektur und das Zusammenspiel der Module sind in [doc/uml](../uml/ArquitecturaUML.de.md) beschrieben.

| Modul | Typen | Funktionen | Inhalt |
|---|---:|---:|---|
| [Animacion](Animacion.de.md) | 27 | 71 | Animationslogik der Engine ohne Abhängigkeiten von OpenGL oder ImGui: Keyframe-Clips von `Transform` mit Laden und Speichern in JSON, Daten und CPU-Auswertung von Skeletten mit Skinning sowie Animationszustandsgraphen mit ihrer Laufzeit-Zustandsmaschine. |
| [Assets](Assets.de.md) | 21 | 127 | Lädt, cacht und beschreibt die Projektressourcen auf der CPU, ohne von OpenGL abzuhängen: Meshes (`Mesh`, `AssetManager`, `AssimpMeshLoader`), Bilder (`Image`, `TextureManager`, `StbImageLoader`), Tilesets, geometrische Primitive und die bearbeitbare Sprite-Leinwand. |
| [Audio](Audio.de.md) | 13 | 144 | Audio-Subsystem der Engine. |
| [Behaviour](Behaviour.de.md) | 71 | 1127 | Skriptsystem der Engine: Definiert die Schnittstelle `IScriptBehaviour` und die C-Funktionstabellen (`ApiScriptGameObject` und `ScriptServices`), die C++-, Rust-, Java- und Kotlin-Skripte verwenden, um auf Objekte und Dienste zuzugreifen, ohne gegen die Engine zu linken. |
| [Comandos](Comandos.de.md) | 19 | 112 | Rückgängig-/Wiederherstellen-System des Editors auf Basis des Command-Musters. |
| [Configuracion](Configuracion.de.md) | 39 | 296 | Persistente Konfiguration des Editors und Verwaltung von Projekten auf der Festplatte. |
| [Control](Control.de.md) | 7 | 52 | Lokaler Steuerkanal des Editors für externe Werkzeuge wie die CLI. |
| [ControlVersiones](ControlVersiones.de.md) | 7 | 45 | Integration des Editors mit der Versionsverwaltung des Projekts über das `git` des Systems und die GitHub-CLI `gh`. |
| [Diagnosticos](Diagnosticos.de.md) | 4 | 26 | Strukturiertes Diagnoseregister der Engine. |
| [Entity](Entity.de.md) | 2 | 40 | Gemeinsame Basis der Szenenobjekte. |
| [Estructuras](Estructuras.de.md) | 16 | 179 | Generische, auf Templates basierende Datenstrukturen: doppelt verkettete Listen mit Sentinels und mit Priorität, verkettete allgemeine und binäre Bäume, Heaps auf Vektorbasis und Mergesort. |
| [Events](Events.de.md) | 10 | 18 | Publish/Subscribe-Ereignisbusse der Engine. |
| [ExcepcionesCPP](ExcepcionesCPP.de.md) | 6 | 14 | Ausnahmehierarchie der Engine auf Basis von `std::runtime_error`. |
| [Exportador](Exportador.de.md) | 16 | 120 | Export von Editorprojekten als eigenständige Spiele für Linux, Windows (nativ oder per Cross-Kompilierung mit MinGW) und Android. |
| [FileManager](FileManager.de.md) | 8 | 88 | Fassade des Datei-Explorers des Editors und zugehörige Systemdienste. |
| [Fisicas](Fisicas.de.md) | 16 | 81 | Physiksimulations-Subsystem der Engine auf Basis von Bullet. |
| [GestorDeArchivos](GestorDeArchivos.de.md) | 4 | 39 | Dateisystemzugriff für den Explorer des Editors: Baut mit `std::filesystem` einen verketteten Baum aus Ordnern und Dateien eines Projekts auf und bietet Operationen zum Erstellen, Löschen, Kopieren, Umbenennen und Verschieben. |
| [GUI](GUI.de.md) | 144 | 1094 | Basis der ImGui-Fenster des Editors und zentrale Registry ihrer Namen. |
| [GUIManager](GUIManager.de.md) | 1 | 39 | Zentrale Komposition der Editoroberfläche. |
| [Herramientas](Herramientas.de.md) | 6 | 57 | Übergreifende Hilfsfunktionen der Engine: Laden und Cachen von Oberflächensymbolen, Auflösung von Ressourcenordnern relativ zur ausführbaren Datei, Validierung von aus Binärdateien gelesenen Längen, plattformabhängiger Pfadvergleich, portable Namen von RTTI-Typen, Material-Presets und die generische Baumtraversierung zum Zeichnen von Hierarchien mit ImGui. |
| [Hilos](Hilos.de.md) | 6 | 47 | Nebenläufigkeitsinfrastruktur der Engine. |
| [Iluminacion](Iluminacion.de.md) | 4 | 26 | Beleuchtungsberechnung auf der CPU. |
| [Input](Input.de.md) | 14 | 127 | Eingabe der Engine: der Eingabemanager des Editors auf Basis von GLFW (Tastenkürzel, Navigation und Orbit der Kamera, Cursorerfassung) und das von GLFW unabhängige Eingabemodul für Skripte, das Tastatur, Maus, Gamepad und Touch-Steuerelemente registriert. |
| [Inspeccion](Inspeccion.de.md) | 9 | 78 | API zur Inspektion und Bearbeitung von Szenen ohne grafische Oberfläche, die von der CLI und von fensterlosen Tests verwendet wird. |
| [Localizacion](Localizacion.de.md) | 2 | 17 | Mehrsprachiges Textsystem der Engine. |
| [Matematicas](Matematicas.de.md) | 2 | 14 | Grundlegende mathematische Typen der Engine. |
| [Mods](Mods.de.md) | 26 | 82 | System nativer Mods des Editors. |
| [Navegacion](Navegacion.de.md) | 3 | 20 | Navigation von Agenten auf einem 2.5D-Raster. |
| [Objetos](Objetos.de.md) | 107 | 1032 | Szenenobjekte der Engine: `GameObject` und seine Varianten, seine Laufzeitkennung, eindeutige Namen und die Tag-Registry. |
| [Particulas](Particulas.de.md) | 6 | 37 | CPU-Partikelsystem ohne OpenGL-Abhängigkeiten: Emissionsparameter, Zustand jedes Partikels, Simulation mit begrenztem Budget und Erzeugung der Quad-Geometrie für den Renderer. |
| [Principal](Principal.de.md) | 5 | 32 | Dateien der Wurzel des Quellcodes: der Einstiegspunkt der ausführbaren Datei und die Phasen Start, Konfiguration der Oberfläche, Hauptschleife und Beenden des Editors, zusammen mit dem GLFW-Fenster samt OpenGL-Kontext und der globalen Frame-Uhr. |
| [Proyectos](Proyectos.de.md) | 5 | 69 | Lebenszyklus des aktiven Projekts im Editor: ein Projekt betreten, erstellen, umbenennen, importieren oder löschen gemäß den Anforderungen des Startmenüs, seine Szene und Konfiguration speichern und die verschiedenen Szenen des Projekts über seinen Index verwalten. |
| [Red](Red.de.md) | 27 | 148 | Mehrspieler-Subsystem der Engine auf Basis von UDP. |
| [Rendering](Rendering.de.md) | 162 | 817 | Grafik-Abstraktionsschicht der Engine. |
| [Runtime](Runtime.de.md) | 3 | 32 | Einstiegspunkte und Ausführungskern des exportierten Spiels, ohne Editorcode. |
| [Scenes](Scenes.de.md) | 58 | 641 | Spiel- und Bearbeitungsszene der Engine. |
| [States](States.de.md) | 4 | 22 | Globaler Zustand der Anwendung und Übergangsregeln zwischen Startmenü, Editor und Simulation. |
| [Terminal](Terminal.de.md) | 8 | 67 | Integriertes Terminal des Editors. |
| [Toolchains](Toolchains.de.md) | 10 | 77 | Verwaltung der externen Werkzeuge, die die Engine zum Exportieren, Kompilieren von Skripten und Testen unter Android verwendet. |
| [UI](UI.de.md) | 19 | 71 | Native Spieloberfläche (HUD) als reine Logik ohne grafische Abhängigkeiten: Widget-Typen, Leinwand mit ankerbasiertem Layout, Layout und Bearbeitung von Canvas-Elementen sowie ein Interaktionssystem mit mehreren Zeigern. |
| [WebUI](WebUI.de.md) | 16 | 138 | Subsystem für im Spiel eingebettete HTML-Oberflächen. |

Gesamt: 933 Typen und 7363 Funktionen.

## So liest man die Referenz

- Jedes Modul hat ein eigenes Dokument; darin gibt es pro Datei einen Abschnitt mit Link zum Quellcode.
- Die Signatur jeder Funktion ist die ihrer Deklaration: Rückgabetyp, Name und Parameter, gegebenenfalls mit `static`, `virtual`, `explicit`, `inline`, `override`, `= 0`, `= delete` oder `= default`.
- Verschachtelte Typen erscheinen mit ihrem qualifizierten Namen (`Aussen::Innen`). Typen und Funktionen in einem anonymen Namespace werden als `(anonym)::name` gezeigt und sind nur innerhalb ihrer Datei sichtbar.
