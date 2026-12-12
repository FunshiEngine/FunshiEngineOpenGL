# Paket MenuGUI — Startoberfläche (Menü) der Engine

[Español](README.md) · [English](README.en.md) · [Português](README.pt.md) · [Русский](README.ru.md) · **Deutsch** · [日本語](README.ja.md)

Paket, das das Startmenü der Engine mit einer soliden Architektur modularisiert
und dabei bewährte Praktiken des Softwareentwurfs befolgt: **Trennung der
Verantwortlichkeiten** (SRP), **geringe Kopplung** zwischen den Schichten,
**hohe Kohäsion** innerhalb jeder Klasse, **Abhängigkeitsumkehr** (DIP) und
**Offen/Geschlossen** (OCP), um Bildschirme ohne Umschreiben der Logik
hinzuzufügen.

> Ursprünglich ordnete es nur das bisherige Menü neu; **Phase 3** brachte echte
> Funktionalität in das Paket: Live-Übersetzung der Beschriftungen, Beobachter
> für Änderungen (Veröffentlichung auf dem Bus) und Zurücksetzen der
> Einstellungen. Das Modell bleibt rein und testbar (ohne ImGui/GLFW).

## Dateien des Pakets

| Datei | Schicht | Verantwortung (SRP) |
|---|---|---|
| `MenuModel.h` | **Modell / reine Logik** | Zustand und Navigation zwischen den Ansichten + Konfigurationsdaten (Projektname, Sprache). **Ohne ImGui und GLFW** → testbar und wiederverwendbar. |
| `MenuView.h/.cpp` | **Ansicht / Darstellung** | Zeichnen mit ImGui. Liest nur das Modell und gibt Aktionen zurück (MVP). Trifft keine Entscheidungen und besitzt keine Fachdaten. |
| `StartMenuPresenter.h` | **Presenter / Brücke** | Übersetzt das Modell in „Menü offen/geschlossen“ für den Rest der Engine und synchronisiert externe Änderungen zurück. Zeichnet nicht. |
| `MenuGUI.h/.cpp` | **Fassade** | Setzt das Paket zusammen und stellt die stabile öffentliche Schnittstelle bereit. Der Rest der Engine spricht nur mit ihr. |
| `README.md` | Dokumentation | Diese Datei: Architektur, Regeln und Erweiterungsleitfaden. |

## Architektur und Abhängigkeitsrichtung (nur eine)

```
                 main.cpp (solo ve la fachada)
                        │  ConsultarMenu / SetMenuActivo
                        ▼
   ┌────────────── MenuGUI (fachada) ──────────────┐
   │  StartMenuPresenter ──► MenuModel ◄── MenuView│
   │  (puente motor)         (lógica)   (ImGui)    │
   └───────────────────────────────────────────────┘
```

- `MenuGUI` → `StartMenuPresenter` → `MenuModel` ← `MenuView`.
- Das Modell **weiß nicht**, dass es die Ansicht gibt (Abhängigkeitsumkehr: Die
  Logik hängt nicht von der UI ab).
- Die Ansicht **weiß nicht**, dass es main gibt (sie kennt das Modell nur über einen Zeiger).
- main **kennt** die internen Klassen des Pakets **nicht** (die Fassade kapselt sie).

## Vertrag von `MenuModel`

```cpp
enum class Vista { Principal, Opciones, ConfigProyecto, Ninguna };

void mostrarMenu();        // abre el menú (Vista::Principal)
void iniciarEstudio();     // cierra el menú (Vista::Ninguna)
void abrirOpciones();
void abrirConfigProyecto();
void volver();             // de Opciones/ConfigProyecto → Principal

bool estaVisible() const noexcept;
Vista getVista() const noexcept;
// datos: nombreProyecto (get/set), idioma (get/set), idiomas (get),
// sensibilidadCamara (get/set, multiplicador del mouse look en Opciones),
// traducir(Texto::Nombre) (texto de Localizacion/Textos.inc en el idioma activo),
// setOnCampoCambio(observer) y restablecerConfiguracion() (reset de opciones)
```

Alle Übergänge sind einfache Zuweisungen des Enums `vista`.

## Bildschirme (Verhalten beibehalten)

| Ansicht | Inhalt |
|---|---|
| `Principal` | Zentrierte Karte: Logo, Name und Version; Box **Aktuelles Projekt** (Name, Typ 2D/3D und Datum der letzten Änderung oder ein Hinweis, wenn kein Projekt gewählt ist) mit der Schaltfläche „Studio starten“ (ohne Projekt deaktiviert); Zeilen „Projekt konfigurieren“, „Optionen“ und „Beenden“ mit Symbol und Beschreibung. |
| `Opciones` | Titel „Optionen“, Box **Allgemein** mit der Sprache und segmentierte Reiter (Audio, Darstellung, Steuerung, Tastenkürzel, Projekte); jeder Reiter ist eine Box bis zum unteren Rand. „Zurück“ zentriert unten. |
| `ConfigProyecto` | Links eine Box „Projekt konfigurieren“ mit Projekt erstellen, Projekte (mit Anzahl) und Projekt importieren sowie „Zurück“ unten. Rechts der gewählte Bereich: 2D/3D-Karten und Box **Projektdaten** (Name und Schaltfläche „Projekt erstellen“, ohne Popup), die Projektliste (Doppelklick öffnet; Rechtsklick benennt um oder löscht) oder der Import. |
| `Ninguna` | Menü ausgeblendet → der Editor läuft (entspricht „Studio starten“). |

## Menüoptionen (Ansicht Optionen) — sofortige Wirkung und Speicherung

| Option | Sofortige Wirkung | Speicherung | Kanal / Test |
|---|---|---|---|
| **Sprache** (`setIdioma`) | Die Menübeschriftungen werden sofort übersetzt (`MenuModel::traducir`) | **Allgemeine** Konfiguration bei Änderung (`guardarGeneral`) | `IdiomaCambio`; `menu-tests` (Übersetzung) |
| **Kameraempfindlichkeit** (`setSensibilidadCamara`) | Wird beim Loslassen des Schiebereglers auf die Szene angewendet (Mouse-Look) | **Allgemeine** Konfiguration bei Änderung | `SensibilidadCambio`; `eventbus-tests` |
| **Darstellung** | Vollständiger ImGui-Stil (Design, RGB-Akzent in allen Rollen, bläuliche Werksgrautöne zu neutralem Grau), Hintergrund und Raster des Viewports sofort | **Allgemeine** Konfiguration bei Änderung | `AparienciaCambio`; `eventbus-tests` und `tema-tests` (Abdeckung des Akzents) |
| **Darstellung zurücksetzen** | Setzt das Profil auf die Werkswerte zurück | **Allgemeine** Konfiguration | Ereignis `AparienciaCambio` mit dem Standardprofil; `menu-tests` |
| **Einstellungen zurücksetzen** | Setzt Sprache/Empfindlichkeit/Darstellung auf Werkswerte zurück + Projektzustand (Fenster, Gizmo, Kamera) | Allgemein + Projekt sofort | `ReiniciarConfiguracion`; `menu-tests` (Reset) und `EditorConfigTests` (`restablecer`) |

Regeln des Ablaufs:
- Jede Änderung des Modells (Ansicht oder Fassade) meldet `MenuModel::Campo`;
  die Fassade übersetzt das Feld in ein Bus-Ereignis (`MenuGUI::publicarCambio`) und
  **main** wendet es auf die Szene an und speichert es. Die Ansicht kennt den Bus nicht.
- Der **Projektname** bleibt beim Zurücksetzen erhalten: Er bestimmt den Ordner/das
  Projekt (`src<Name>` + `Memory`), und ein Reset darf das Projekt nicht wechseln.
- Texte: Keiner steht in den Ansichten; sie stammen aus `Localizacion/Textos.inc`
  (ein Block pro Sprache, Position `numeroIdioma * N + texto`). Auch die
  Sprachliste der Auswahl kommt von dort. Siehe „Texte und Sprachen“ in
  `doc/PROJECT_STRUCTURE.de.md`.
- Speicherung: `apariencia`, `idioma` (Code `es`/`en`/...), `sensibilidadCamara` liegen in der
  **allgemeinen** Konfiguration; `estadoVentanas`, `gizmoOperacion`, `camaraActivaId` in der
  des **Projekts** (siehe `EditorConfig`).

## Einbindung in `main.cpp`

`main` schaut nicht mehr auf interne Zustände der GUI-Klassen: Es spricht nur
mit der Fassade `MenuGUI`.

```cpp
MenuGUI menu(window);          // ensamblado por inyección de la ventana

// en el bucle principal:
const bool menuAbierto = menu.ConsultarMenu();
if (menuAbierto) {
    menu.SetMenuActivo(true);
    menu.ConsultarCierre();    // "Iniciar Estudio" → cierra (consumo único)
} else {
    menu.SetMenuActivo(false); // mantiene el modelo en Ninguna
}
```

Der Zustandsautomat (`src/States/ApplicationStateMachine.h`, `MainMenu`/
`Editing`) bleibt als **maßgebliche Quelle** für den Übergang verfügbar;
die Fassade meldet nur den Zustand des Menüs.

## Erweiterungsregeln (Leitfaden für die Zukunft)

1. **Neuer Bildschirm**: (a) neuer Wert in `MenuModel::Vista`, (b) Übergangsmethode
   im Modell, (c) neuer Fall im `switch` von `MenuView::contentGUI`
   + Render-Methode. OCP: Bestehende Logik wird nicht umgeschrieben.
2. **Neue Datenquelle** (z. B. Projektpfad): Eigenschaft in
   `MenuModel` + Zugriffsmethoden + Synchronisierung aus `StartMenuPresenter`
   (niemals aus der Ansicht).
3. **`MenuModel` muss frei von ImGui/GLFW bleiben** — das hält die
   Logik testbar und die UI austauschbar.
4. Die Ansicht darf ImGui voraussetzen (das ist ihre Aufgabe), darf aber keine
   Engine-Header außerhalb des Pakets einbinden.
5. Externe Änderungen am Menüzustand (Öffnen/Schließen, Daten) kommen über
   `MenuGUI` (Fassade) herein, niemals durch direktes Ändern der internen Klassen.
