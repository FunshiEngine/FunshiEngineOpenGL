<!--
    FunshiEngineGL - Motor de juegos 3D con OpenGL e ImGui
    Copyright 2026 Gianfranco Ivan Enrique

    SPDX-License-Identifier: Apache-2.0
-->

# Benutzerhandbuch für FunshiEngineGL

[Español](MANUAL_DE_USO.md) · [English](MANUAL_DE_USO.en.md) · [Português](MANUAL_DE_USO.pt.md) · [Русский](MANUAL_DE_USO.ru.md) · **Deutsch** · [日本語](MANUAL_DE_USO.ja.md)

Praktischer Leitfaden für Benutzer des Editors: wie man eine Szene aufbaut,
Assets per Ziehen zuweist und Skripte mit der genauen API schreibt, die die
Engine bereitstellt.

> Ergänzende Dokumentation: [README.de.md](../README.de.md) (Funktionen und
> Kompilierung), [PROJECT_STRUCTURE.de.md](PROJECT_STRUCTURE.de.md) (Architektur),
> [CAMARAS_VISTAS_PREVIAS.de.md](CAMARAS_VISTAS_PREVIAS.de.md) (Kameras) und
> [DOCUMENTACION.de.md](DOCUMENTACION.de.md) (interne
> Architekturnotizen).

## Inhalt

1. [Voraussetzungen und Schnellstart](#1-voraussetzungen-und-schnellstart)
2. [Projekte und Ordnerstruktur](#2-projekte-und-ordnerstruktur)
3. [Rundgang durch den Editor](#3-rundgang-durch-den-editor)
4. [Objekte und Komponenten](#4-objekte-und-komponenten)
5. [Rückgängig / Wiederherstellen von Editor-Operationen](#5-rückgängig--wiederherstellen-von-editor-operationen)
6. [Assets per Drag & Drop](#6-assets-per-drag--drop)
7. [Physik](#7-physik)
8. [Audio](#8-audio)
9. [Spieloberflächen (HUD)](#9-spieloberflächen-hud)
10. [Kameras](#10-kameras)
11. [Szenen speichern und öffnen](#11-szenen-speichern-und-öffnen)
12. [Darstellung und Einstellungen des Editors](#12-darstellung-und-einstellungen-des-editors)
13. [Skripte: Konzepte und Lebenszyklus](#13-skripte-konzepte-und-lebenszyklus)
14. [C++-Skripte: vollständige Referenz](#14-c-skripte-vollständige-referenz)
15. [Java-Skripte (JNI)](#15-java-skripte-jni)
16. [Hot Reload und Debugging](#16-hot-reload-und-debugging)

17. [Integriertes Terminal](#17-integriertes-terminal)
18. [Editor-Mods (.fmod)](#18-editor-mods-fmod)
19. [API zur Szeneninspektion](#19-api-zur-szeneninspektion)
20. [Partikel und Effekte](#20-partikel-und-effekte)
21. [Native Spieloberfläche (Canvas)](#21-native-spieloberfläche-canvas)
22. [Bildschirmeffekte](#22-bildschirmeffekte)

---

## 1. Voraussetzungen und Schnellstart

**Abhängigkeiten:** CMake >= 3.16, ein C++17-Compiler, OpenGL 3.3 Core (ohne GLU),
GLFW, GLM, Assimp und Bullet. Java ist optional (nur für Java-Skripte): Findet
der Build ein JDK, wird die Unterstützung `FUNSHI_JAVA=ON` automatisch kompiliert.

Das **Core-Profil ist Pflicht**: Die Engine fordert einen OpenGL-3.3-Core-Kontext
an (GLFW `GLFW_OPENGL_CORE_PROFILE` + `GLFW_OPENGL_FORWARD_COMPAT`), weil ihr
gesamtes Rendering mit Shadern arbeitet und keinen festen Funktionszustand nutzt.
Unterstützt die GPU es nicht, bricht der Start mit einer Konsolenmeldung ab und
das Fenster öffnet sich nicht; dann muss der Treiber aktualisiert werden. Die
eigentliche Anforderung ist GLSL 330, das die Shader der Engine voraussetzen.

```bash
cmake -S FunshiEngineGL -B FunshiEngineGL/build
cmake --build FunshiEngineGL/build -j$(nproc)
./FunshiEngineGL/build/FunshiEngineGL
```

**Erste Schritte:**

1. Das Startmenü zeigt die Box **Aktuelles Projekt** mit dem gewählten Projekt
   (Name, Typ 2D oder 3D und Datum der letzten Änderung) und die Schaltfläche
   **Studio starten**. Unter **Optionen** wählen Sie Sprache, Audio,
   Darstellung, Steuerung und Tastenkürzel. Öffnen Sie **Projekt
   konfigurieren**: Die Box links enthält **Projekt erstellen**, **Projekte**
   und **Projekt importieren**. Zum Erstellen wählen Sie die Karte 2D oder 3D
   und geben den Namen in der Box **Projektdaten** ein; die Schaltfläche
   **Projekt erstellen** legt es mit seinen Ordnern an. Unter **Projekte**
   wählen Sie eines per Klick (ein Doppelklick öffnet direkt den Editor). Ein
   Rechtsklick auf ein Projekt öffnet **Namen bearbeiten**: Geben Sie den
   neuen Namen ein, das Modal bestätigt ihn und benennt den Ordner sofort um.
   Dasselbe Kontextmenü bietet **Projekt löschen**: Das Modal fragt nach einer
   Bestätigung und löscht Szene, Assets und Einstellungen dieses Projekts von
   der Festplatte (unwiderruflich). Löschen Sie das geöffnete Projekt, kehrt
   die Engine in den Zustand „kein Projekt“ zurück.
2. Bewegen Sie sich mit `W`/`A`/`S`/`D`, `Leertaste`/`Umschalt` und der Maus durch die Szene (FPS-Navigation).
   `E` blendet die Panels aus; `Escape` kehrt beim Bearbeiten zum Menü zurück. Im
   Debug- oder Spielmodus gehört `Escape` dem Spiel (zum Beispiel für sein
   Pausenmenü) und beendet die Simulation nicht: Sie beenden sie mit der
   Schaltfläche im Simulationspanel ganz oben oder mit `F7`. `E` blendet dieses
   Panel nicht aus. Hat das Spiel den Mauszeiger gefangen, gibt ihn `Strg` +
   Rechtsklick frei, damit Sie die Schaltflächen erreichen; ein Klick ins Spiel
   gibt ihn zurück.

---

## 2. Projekte und Ordnerstruktur

Beim Erstellen eines Projekts legt die Engine die Struktur unter
`{app}/FunshiEngine-DATA/Proyects/<projekt>/` an:

> **Wo die Daten liegen.** `{app}` ist der Ordner der ausführbaren Datei, wenn
> die Engine in einem Ordner liegt, in den sie schreiben darf: der
> Entwicklungs-Build und auch die Windows-Installation, die pro Benutzer erfolgt
> (`%LOCALAPPDATA%\Programs\FunshiEngineGL`, ohne Administratorrechte). Liegt
> die Engine in einem Ordner ohne Schreibrecht —eine Kopie in `Program Files`,
> ein schreibgeschützt eingebundener Ordner, die Engine als Administrator
> gestartet—, verwendet sie stattdessen
> `%APPDATA%\FunshiEngineGL\FunshiEngine-DATA` (Windows) oder
> `$XDG_DATA_HOME/FunshiEngineGL/FunshiEngine-DATA`, ersatzweise
> `~/.local/share/FunshiEngineGL/FunshiEngine-DATA` (Linux und macOS). Der
> tatsächliche Pfad wird beim Start in der Konsole ausgegeben, und die Migration
> des vorherigen Ordners (falls er Inhalt hatte) wird in der Statusleiste
> gemeldet. Migrierte Projekte funktionieren weiter: Asset-Pfade werden relativ
> zum Projekt gespeichert, nicht absolut.
>
> **Die CLI verwendet denselben Ordner.** Beim Start trägt der Editor seinen
> Datenordner in `ubicacion-motor.json` im benutzerspezifischen Datenordner
> ein (`%APPDATA%\FunshiEngineGL` unter Windows,
> `~/.local/share/FunshiEngineGL` unter Linux). FunshiCLI verwendet ihn, wenn
> kein anderer konfiguriert ist (`projectsDataDir` oder `FUNSHI_DATA_DIR`);
> so erscheinen mit der CLI erstellte Projekte im Editor. Ein exportiertes
> Spiel trägt ihn nicht ein.
>
> Das Start-Log (`logs/FunshiEngineGL_<JJJJMMTT_HHMMSS>.log`, siehe Baum)
> liegt ebenfalls in diesem Datenordner, sodass es auch dann geschrieben wird,
> wenn die Engine in einem schreibgeschützten Ordner liegt. Ist auch dieser
> Ordner nicht beschreibbar, weicht die Engine auf den temporären Ordner des
> Systems aus (`%TEMP%\FunshiEngineGL\logs` oder `/tmp/FunshiEngineGL/logs`), und
> nur wenn alle drei Möglichkeiten scheitern, läuft sie ohne Logdatei und
> schreibt in die Konsole.

```
FunshiEngine-DATA/
├── logs/
│   └── FunshiEngineGL_<AAAAMMDD_HHMMSS>.log   ← log de arranque (UTC), uno por ejecucion
├── Proyects/
│   └── <proyecto>/
│       ├── <proyecto>.fnep           ← archivo del proyecto: doble clic lo abre
│       ├── Memory/
│       │   ├── Binarios/Scene        ← escenas binarias
│       │   ├── ConfiguracionProyecto.json
│       │   ├── Rendimiento.json          ← Leistungsschalter (optional)
│       │   └── imgui.ini
│       ├── Mods/                     ← mods del proyecto (.fmod, ver seccion 18)
│       └── src<proyecto>/            ← assets del proyecto (raiz del explorador)
│           ├── modelos/              ← .obj/.fbx que arrastra el editor
│           ├── Sonidos/              ← clips de audio (.wav/.mp3/...)
│           └── Scripts/              ← scripts del usuario (.cpp/.java)
# ├── Mods/                             ← mods globales del motor (.fmod, ver seccion 18)
├── Configuraciones/
│   └── Configuracion.json            ← configuracion global (ultimo proyecto, idioma,
│                                       sensibilidades y apariencia: tema, B/N, acento,
│                                       fondo y radio de difuminado)
└── Exportaciones/
    └── <nombreExportacion>/          ← juegos exportados (ver seccion 10.1)
        ├── <Juego>.exe / <Juego>     ← ejecutable standalone
        ├── Assets/                   ← recursos del proyecto (modelos, texturas, etc.)
        ├── scenes/                   ← escenas del juego
        │   ├── Scene.db
        │   └── SceneDir/
        ├── scripts/                  ← fuentes de usuario (C++, Java)
        ├── cache/                    ← binarios compilados de scripts
        ├── include/                  ← cabeceras del motor (para scripts en runtime)
        ├── lib/                      ← dependencias runtime (.so Linux)
        └── JuegoExportado.json       ← metadatos del proyecto
```

**Projektdatei (`.fnep`).** Jedes Projekt hat eine `<projekt>.fnep` in seinem
Ordner. Wird sie geöffnet (Doppelklick oder `FunshiEngineGL pfad/zum/projekt.fnep`),
startet der Editor direkt in diesem Projekt, ohne Umweg über das Menü. Der
Editor erstellt sie zusammen mit dem Projekt, benennt sie mit dem Projekt um und
erzeugt sie beim Start für Projekte, die noch keine haben. Es ist ein kleines
JSON (`formato`, `version`, `nombre`, `motor`); eine `.fnep`, die außerhalb des
Projektordners kopiert wurde, öffnet sich nicht (der Editor meldet es im Log und
startet im Menü).

**Ein Projekt importieren.** Unter **Projekt konfigurieren → Projekt importieren**
holen Sie ein Projekt, das an einem anderen Ort liegt (zum Beispiel von einem
anderen Computer oder einem USB-Stick kopiert):

1. Klicken Sie auf **Ordner wählen...** und wählen Sie den Projektordner, oder
   auf **.fnep-Datei wählen...** und wählen Sie seine `.fnep`.
2. Der Editor prüft, ob es ein Projekt ist (es hat `Memory/` und `src<Name>/`),
   und schlägt seinen Namen vor. Gibt es bereits ein Projekt mit diesem Namen,
   geben Sie einen anderen ein.
3. Klicken Sie auf **Importieren**: Das Projekt wird in den Projektordner
   (`Proyects/`) **kopiert**; das Original bleibt unverändert. Bei einem anderen
   Namen werden `src<Name>` und die `.fnep` umbenannt.
4. Das Projekt erscheint unter **Projekte**; öffnen Sie es dort wie jedes andere.

Schlägt die Kopie fehl (Festplatte voll, Berechtigungen), bleibt nichts halb
fertig zurück: Die Kopie entsteht zuerst in einem versteckten Ordner und erhält
erst am Ende ihren endgültigen Namen.

Die Erweiterung mit dem Editor verknüpfen:

- **Windows**: Das erledigt das Installationsprogramm.
- **Linux**: Führen Sie einmal `packaging/instalar_asociacion_linux.sh <installationsordner>`
  aus (installiert den Starter und den MIME-Typ für den aktuellen Benutzer).


Im Baum werden die mit `#` markierten Ordner von der Engine angelegt (Sie müssen
sie nicht von Hand erstellen). Die Engine legt ihren globalen Ordner `Mods/` an
und beim Erstellen eines Projekts `Memory/` und `src<projekt>/`: Die
Asset-Ordner (`Sonidos/`, `Scripts/`, die `Mods/` des Projekts) legt der
Benutzer im Datei-Explorer dort an, wo er sie braucht. Kein Asset hängt von
einem bestimmten Ordner ab: Die Engine speichert den **Pfad** der Datei, daher
kann die Datei in jedem Ordner innerhalb von `src<projekt>/` liegen. Der
Dateibaum des Editors zeigt die **Projektwurzel** (`src<name>`).

> **Hinweis zur Paketierung:** Im Windows-Installationsprogramm zeigt der
> Explorer auf die Projektwurzel; ältere Entwicklungs-Builds (Linux) konnten auf
> den Skriptordner zeigen. Erscheint ein Dropdown oder ein Drag & Drop leer,
> prüfen Sie, welche Wurzel Ihr Baum anzeigt.

**Dateioperationen.** Im **Raster** des ausgewählten Ordners (Rechtsklick auf
ein Element) bietet das Kontextmenü „Umbenennen“, „Datei löschen“ oder „Ordner
löschen“ (je nach Element); im **Baum** erscheint dasselbe Menü auf dem Ordner
(zusätzlich „Neuer Ordner“), und beim Umbenennen wird der Name in einem
**Dialog** abgefragt, dessen Feld sofort zur Eingabe bereit ist: `Enter`
bestätigt, `Escape` (oder **Abbrechen**) verwirft. In beiden Panels ist es
derselbe Dialog. Das Löschen verlangt eine Bestätigung in einem Dialog und
**kann nicht rückgängig gemacht werden**: Beim Löschen eines Ordners
verschwindet auch sein gesamter Inhalt, und Baum und Raster werden sofort
aktualisiert. **Rückgängig/Wiederherstellen** (`Strg+Z` / `Strg+Y`) gilt nicht
für gelöschte Dateien.

**Pfade der Szene.** Die Meshes, Texturen, Skriptquellen und Audiodateien,
die die Szene verwendet, werden **relativ** zum Ordner `src<projekt>/`
gespeichert. Deshalb laden die Szenen weiterhin ohne Änderungen, wenn ein
Projekt umbenannt (Startmenü) oder sein ganzer Ordner verschoben wird: Die
Wurzel `src<name>` wandert vollständig mit dem Projekt. Wird im Explorer eine
Datei oder ein Ordner **umbenannt** oder **verschoben**, schreibt die Engine
sofort die Szenenverweise auf diesen Pfad um und speichert die geänderte
Szene. Einschränkungen:
Eine **Kopie** (Ziehen mit `Strg`) wird nicht verfolgt, weil sich keiner der
beiden Pfade ändert; Änderungen **außerhalb** der Engine (Windows-Explorer, ein
Terminal, ein `mv`) aktualisieren nur den Dateibaum und schreiben nichts um, in
diesem Fall muss das Asset also erneut in seinen Inspektor gezogen werden.
Zeigt ein Verweis auf eine Datei, die es nicht mehr gibt, sucht die Engine beim
**Öffnen der Szene** im Projektordner nach dieser Datei anhand des Namens: Bei
**genau einem Treffer** repariert sie den Verweis, vermerkt es im Log
(`[escena] ruta reparada: ...`) und speichert die Szene; bei **mehreren** oder
**keinem** rät sie nicht und lässt den Pfad unverändert, dann muss das Asset
erneut in seinen Inspektor gezogen werden (der Skript-Inspektor warnt zusätzlich
mit `El fuente del script no existe` und dem gesuchten Pfad).

**Asset-Manifest (`SceneAssets.json`).** Neben den Binärdateien der Szene
führt die Engine `Memory/Binarios/SceneAssets.json`, eine lesbare Ergänzung,
die die Asset-Pfade jedes Objekts bündelt (Mesh, die 4 Texturen des Materials
und die Skript-DLL). Sie ersetzt die `.db` nicht: Sie wird bei **jedem**
Speichern neu erzeugt, und beim Laden haben ihre Pfade **Vorrang** vor denen der
`.db` (alte Szenen ohne Manifest laden weiterhin aus der `.db`). Beim
Umbenennen/Verschieben von Assets hält das automatische Speichern sie aktuell.

**Speichern ohne Beenden (Strg+S).** Der Editor speichert das ganze Projekt
(Szene + Manifest + Einstellungen von Fenstern/Gizmo/Kamera) mit `Strg+S`,
zusätzlich zum automatischen Speichern beim Beenden. Das Tastenkürzel
funktioniert **immer**, auch während Sie in ein Textfeld schreiben: Das
Speichern nimmt dem Feld keine Taste weg und verhindert so, dass die gerade
eingegebene Änderung verloren geht (ein Objekt umbenennen und speichern, ohne
woanders zu klicken). `Strg+Z` und `Strg+Y` werden dem Feld überlassen, das dort
sein eigenes Rückgängig/Wiederherstellen hat. Ist kein Projekt geöffnet, warnt
die Statusleiste, statt das Kürzel zu ignorieren.

---

## 3. Rundgang durch den Editor

Oben liegt die **Menüleiste** (Datei, Bearbeiten, Objekt, Fenster, Gizmo, Android und
Hilfe). **Bearbeiten** enthält Rückgängig, Wiederholen und Auswahl löschen; **Objekt**
erstellt ein einfaches Objekt oder eine Kamera; **Hilfe** zeigt die aktuellen
Tastenkürzel und die Version der Engine. Darunter wählt die **Werkzeugleiste** das
Gizmo-Werkzeug (Verschieben, Drehen, Skalieren) und seine Achsen (Lokal oder Global);
in der Mitte liegen die Schaltflächen der Simulation (Spiel und Debug; während
sie läuft, Pause, Reset und Beenden). Projektname und Typ (2D oder 3D)
stehen rechts in der Menüleiste. Ganz
unten zeigt die **Statusleiste** die letzte Meldung des Protokolls und die Anzahl der Fehler und Warnungen sowie die Bilder pro Sekunde; ein Klick öffnet den Tab **Protokoll** der Konsole.

Die Standard-Panels sind **Hierarchie** und **Projekt** links,
**Szenenansicht** in der Mitte, **Inspektor** rechts sowie **Inhalt** und
**Konsole** unten.

Über dem Bild hat die **Leiste der Szenenansicht** drei Gruppen. **Escritorio |
Telefono** wählt, ob die Szene wie am Computer oder im Telefonsimulator gezeigt
wird. **Schattiert | Drahtgitter** zeichnet die Objekte mit Materialien und
Licht oder nur mit den Kanten ihrer Dreiecke. **Raster** und **Gizmos** schalten
jede Hilfe einzeln ein oder aus: Raster blendet den Boden des Editors aus,
Gizmos blendet die Verschiebepfeile, die Achsenführung und die Markierungen von
Lichtern, Kameras und Collidern aus (ein Klick auf ein Objekt wählt es weiterhin
aus). Drahtgitter ändert nur die Szenenansicht (Kameravorschauen und das Spiel
bleiben schattiert) und erscheint nicht unter OpenGL ES (Android), das keine
Kanten zeichnen kann.

**Statistik** in derselben Gruppe zeigt oben links in der Ansicht, wie lange jedes Bild dauert, wie viel gezeichnet wird (Draw-Calls, Dreiecke, Objekte, Schattendurchgänge) und wie lange die Physik braucht, gemittelt über die letzten 60 Bilder. Was die Vorschauen des Editors zeichnen, wird getrennt gezählt. Dieselben Zahlen liefert der Befehl `stats` des Steuerkanals.

**Projektleistung** (Menü Projekt) bündelt die Leistungsschalter des Spiels: ein Profil (niedrig, mittel, hoch oder benutzerdefiniert) und Kontrollkästchen für Zeichnen (nichts außerhalb der Kamera oder weit Entferntes zeichnen, minimale Bildschirmgröße, Rückseiten, Instancing, statisches Bündeln, Okklusion), Qualität (Detailstufen, Partikel in der Ferne, Animationen außerhalb der Kamera), Schatten (Entfernung, unveränderte Schatten wiederverwenden, maximale Auflösung) und Physik (Schritte pro Sekunde, Teilschritte, Glättung, ruhende Körper schlafen lassen). **Speichern** schreibt `Memory/Rendimiento.json`, das der Export neben das Spiel kopiert. Ohne diese Datei gelten die Standardwerte: alle Optimierungen an, außer der Okklusion. Optionen, die die Engine noch nicht anwendet, tragen den Hinweis „noch ohne Wirkung“.

**Große Meshes stückweise zuschneiden** ist standardmäßig eingeschaltet. **Okklusion** (standardmäßig aus) zeichnet keine Objekte, die hinter anderen liegen: Sie nutzt die Tiefe eines früheren Bildes, verkleinert auf ein kleines Bild, und braucht **Objekte sortieren** oder Instancing. Dreht oder bewegt sich die Kamera schnell, wird bis zum nächsten Bild nichts verworfen; ein plötzlich auftauchendes Objekt kann ein Bild später erscheinen. Verworfene Objekte zählen in der Statistik als `occlusion`.

**Große Meshes stückweise zuschneiden** teilt jedes Mesh mit mehr als 8192 Dreiecken (ohne Knochen) in Stücke von bis zu 124 Dreiecken und zeichnet nur die sichtbaren: Stücke außerhalb der Kamera, abgewandte (mit verworfenen Rückseiten) oder (mit Okklusion) verdeckte werden übersprungen. Gilt nicht für Kopien, die per Instancing gezeichnet werden, und nicht für vereinfachte Detailstufen. Die Statistik zählt das unter `clusters`.

**Rückseiten**: Mit aktiviertem Kontrollkästchen werden die Rückseiten der Modelle nicht gezeichnet (fast die Hälfte der Dreiecke). Es ist standardmäßig aktiviert. Ein Material mit **Doppelseitig** (Kontrollkästchen des Materials) zeichnet trotzdem beide Seiten: für Blätter, Stoff oder Flächen, die von beiden Seiten zu sehen sind. Hat ein Modell umgedrehte Flächen (es wäre von innen zu sehen), warnt die Konsole beim Laden. **Objekte beim Zeichnen sortieren** zeichnet zuerst nahe Objekte, nach Material gruppiert, und transparente zuletzt, von hinten nach vorne: Transparente wirken durch andere hindurch richtig und jedes Pixel wird seltener gemalt. Auch diese Option ist standardmäßig aktiviert. **Instanziierung** (standardmäßig aktiviert) zeichnet alle sichtbaren Kopien desselben Modells mit Materialien gleicher Werte in einem einzigen Aufruf: tausend gleiche Kisten kosten fast so viel wie eine. Sie gilt nicht für knochenanimierte Modelle, transparente Objekte und das ausgewählte Objekt. **Unveränderte Schatten wiederverwenden** (standardmäßig aktiviert) zeichnet die Schattenkarte eines Lichts nicht neu, wenn sich weder das Licht noch etwas Schattenwerfendes in seiner Reichweite seit dem vorigen Frame geändert hat: Es sieht gleich aus und eine ruhende Szene kostet bei Schatten fast nichts. Ein knochenanimiertes Modell in Reichweite lässt dieses Licht jedes Mal neu zeichnen. **Detailstufen automatisch erzeugen** (standardmäßig aktiv, unter Detailstufen) vereinfacht Meshes mit mehr als 512 Dreiecken beim Laden: Ein Objekt, das auf dem Bildschirm klein wirkt, zeichnet die Hälfte, ein Viertel oder ein Achtel der Dreiecke. Ein höherer **Bias** senkt das Detail früher. Das ausgewählte Objekt wird immer vollständig gezeichnet.

| Taste / Aktion | Funktion |
|---|---|
| `W` `A` `S` `D` | Die freie Kamera des Editors bewegen (normalisierte Diagonalen). Nur im Bearbeitungs- oder Debug-Modus, mit ausgeblendeten Oberflächen (`E`) oder gedrückter rechter Maustaste über dem Viewport |
| `Leertaste` / `Umschalt links` | Kamera heben / senken (gleiche Bedingung wie `WASD`) |
| Maus / Rechtsklick | Die Maus bewegt die Kamera nur bei ausgeblendetem Cursor (`C`) oder solange die rechte Taste gedrückt ist; der Rechtsklick navigiert, **ohne** die Oberflächen auszublenden, und startet bei sichtbarem Cursor keinen Orbit (Empfindlichkeit unter Optionen) |
| `E` | Nur die GUI-Panels ein-/ausblenden; ausgeblendet bleibt der Cursor sichtbar und dreht die Kamera nicht; Gizmos, Führungen und visuelle Markierungen ändern sich nicht |
| `C` | Bei ausgeblendeter GUI den Cursor aus-/einblenden. Mit ausgeblendetem Cursor kann man sich frei umsehen, und der Rechtsklick startet den Orbit |
| `F5` | Debug starten: simuliert Physik, Skripte und Audio und erlaubt das Bearbeiten der Szene |
| `F6` | Die laufende Simulation pausieren/fortsetzen, ohne sie neu zu starten (Debug oder Spiel) |
| `F7` | Die Simulation beenden und die Szene auf den Zustand vor dem Start zurücksetzen |
| `Strg+S` | Das Projekt im laufenden Betrieb speichern (Szene + Manifest + Konfiguration) |
| `Strg+Z` | Letzte Editor-Aktion rückgängig machen |
| `Strg+Y` | Rückgängig gemachte Aktion wiederherstellen |
| `Strg+C` / `Strg+X` / `Strg+V` | Ausgewähltes Objekt der Hierarchie kopieren / ausschneiden / einfügen (siehe Abschnitt 4) |
| `Strg+D` | Ausgewähltes Objekt ohne Bestätigungsdialog löschen (mit `Strg+Z` wiederherstellbar) |
| `Escape` | Im Debug- oder Spielmodus: geht an das Spiel und beendet die Simulation nicht (beenden mit `F7` oder über das Simulationspanel). Beim Bearbeiten: zurück zum Menü; im Menü: keine Wirkung. Bei geöffnetem Menü oder Popup schließt sie nur dieses |
| `1` / `T` | Gizmo: Verschieben (schaltet die Achsenführung aus) |
| `2` / `R` | Gizmo: Drehen (schaltet die Achsenführung aus) |
| `3` / `U` | Gizmo: Skalieren (das einzelne `Y` belegt die Achsenführung; schaltet die Führung aus) |
| `X` / `Y` / `Z` | Achsenführung des ausgewählten Objekts (siehe unten) |
| `G` | Gizmo lokal / Welt (Gizmo und Achsenführung) |
| Klick auf Objekt | Im Viewport auswählen |

Außerhalb einer Simulation bietet die Szenenleiste **Debug** und **Spiel**.
Während eines der beiden Modi werden diese Schaltflächen durch
**Pause/Fortsetzen**, **Reset** und **Beenden** ersetzt. Debug behält den
gewohnten bearbeitbaren Modus bei: Physik und Skripte laufen weiter, und die
während der Simulation vorgenommenen Änderungen werden beim Beenden verworfen,
die Szene kehrt zum Zustand vor dem Start zurück, genau wie im Spielmodus. Die
Steuerelemente werden als Symbole angezeigt, ihr Name erscheint beim Überfahren
mit dem Cursor. Der Spielmodus führt die Szene aus, ohne Bearbeitungen zu
erlauben, und blendet Raster, Gizmos, Führungen und Hilfsmarkierungen aus; die
Objekte und Komponenten der Szene werden weiter gezeichnet. **Reset** stellt
den vollständigen, beim Start der Simulation gespeicherten Zustand wieder her,
ohne sie zu verlassen.

Ein Klick auf ein Objekt im Baum oder im Viewport wählt es aus; der Inspektor
zeigt rechts seine Komponenten. Im Baum wird die Auswahl beim Loslassen der
Taste bestätigt: Bewegt sich der Zeiger bei gedrückter Taste um mindestens
6 px, gilt das als Ziehen, und das bereits im Inspektor angezeigte Objekt
bleibt erhalten. Ein Klick in einen leeren Bereich des Fensters hebt die
Auswahl auf (um in die Wurzel einzufügen oder die Auswahl zu lösen).

**Mehrere Objekte:** `Umschalt` + Klick (im Baum oder in der Ansicht) fügt
Objekte zur Auswahl hinzu, `Strg` + Klick im Baum schaltet eines um. Bei mehr
als einem zeigt der Inspektor ihre Anzahl und nur die Komponenten, die alle
haben (ohne Name, ID und Tag, die zu jedem Objekt gehören). Was du in einer
Komponente änderst, gilt für alle, aber nur für die Variable, die du berührt
hast (die Skalierung verschiebt zum Beispiel nicht die Position der einzelnen),
und ein `Strg+Z` macht es bei allen rückgängig. **Komponente hinzufügen** fügt
sie allen hinzu, die sie zulassen, und **Komponente entfernen** entfernt sie
bei allen. Was keine eigene Variable hat (ein Terrain oder eine Tilemap
bemalen), ändert sich nur am Hauptobjekt, und das Panel weist darauf hin.

---

## 4. Objekte und Komponenten

- **Objekte erstellen:** „New GameObject“ (erstellt in der Szene ein einfaches Objekt, das nur die Komponente `Transform` hat).
- **Kontextmenü in der Hierarchie:** Ein Rechtsklick auf ein Objekt zeigt vier
  Optionen: **ID ändern**, **Umbenennen**, **In die Wurzel verschieben** und
  **Löschen**. „In die Wurzel verschieben“ erscheint nur, wenn das Objekt an
  einem Zwischenelternteil hängt: Ein direktes Kind der Wurzel ist bereits auf
  der obersten Ebene, es gibt also nichts zu verschieben. Ein Rechtsklick auf
  einen leeren Bereich des Panels zeigt „New GameObject“.
- **Komponenten:** `Transform`, `Color`, `Model`, `Material`, `Materiales`, `Light`,
  `CameraComponent`, `Grid`, `Skybox`, `SpriteRenderer`, `Animador2D`, `Tilemap`, `Terreno`,
  Collider (Kugel / Würfel / Mesh / Tilemap / Gelände), `RigidBody`, `AudioSource`,
  `InterfaceComponent`, `Canvas`, `RectTransformUI`, `ImagenUI`, `PanelUI`, `TextoUI`, `BotonUI`, `EmisorParticulas`, `Sombras` und `Script`.
- **Materialien pro Region (`Materiales`):** Jeder Teil des Meshes (die Seite
  eines Würfels, der Teil einer Figur) kann ein eigenes Material und eigene
  Texturen haben. Das Panel listet einen Eintrag pro Region; „Mit dem Modell
  synchronisieren“ fügt die Regionen hinzu, die die Modelldatei deklariert,
  mit dem Namen des mitgebrachten Materials. Hat eine Region kein eigenes
  Material, wird sie mit dem einzigen Material des Objekts gezeichnet.
- **Materialvorschau:** Das Panel von `Material` (und das jeder Region von
  `Materiales`) zeichnet eine **Musterkugel** mit dem gerade bearbeiteten
  Material und eigenem Licht. Sie wird bei jeder Materialänderung (Farbe, Glanz
  oder Textur) selbst neu gezeichnet, sodass man die Wirkung sieht, ohne das
  Panel zu verlassen. Die Kugel nutzt die Texturen des Diffus-Slots; die übrigen
  Slots wirken wie in der Szene.
- **Inspektor:** Oben stehen der Name des Objekts (über die ganze Breite, mit
  seiner ID in Grau) und sein Tag. Jede Komponente ist eine Box mit Kopfzeile:
  ein Pfeil zum Einklappen, das Symbol, der Name in Fett und ein
  Drei-Punkte-Menü (oder Rechtsklick auf die Kopfzeile) mit Nach oben
  verschieben, Nach unten verschieben und Komponente löschen. Komponenten mit
  einem Aktiv-Schalter (Starrkörper, Spieloberflächen) zeigen ihn als
  Kontrollkästchen in der Kopfzeile. In der Box ist jede Eigenschaft eine Zeile:
  der Name links (38 % der Breite) und der Wert rechts. Vektoren zeigen X, Y und
  Z in einer Zeile, jede Achse mit einem farbigen Reiter, den man ebenfalls
  ziehen kann, um den Wert zu ändern. Der `Transform` zeigt Position, Rotation
  und Skalierung; die Rotation wird in Grad als Euler-Winkel bearbeitet (intern
  weiterhin als Winkel + Achse gespeichert), und Änderungen lassen sich mit
  `Strg+Z` rückgängig machen. Die Schaltfläche „Komponente hinzufügen“ am Ende
  der Liste (oder ein Rechtsklick auf eine freie Stelle) öffnet das
  Komponentenmenü. Das Symbol ergibt sich aus dem Komponententyp (es wird nicht
  in der Szene gespeichert), und der vollständige Bildsatz liegt in
  `Imagenes/GUI-Image/Component-Image/`.
- **Boxen im Inspektor:** Links neben dem Namen steht ein Block mit dem Symbol
  des Objekts; der Tag wird in einer Auswahlliste gewählt, in die man auch einen
  neuen eintippen kann. Das Panel nutzt eine neutrale graue Palette, Blau bleibt
  für Kontrollkästchen, Auswahl und Fokus. Unter **Modell** zeigt die Zeile Mesh
  die Datei mit ihrem Symbol: Ein Modell aus dem Explorer kann darauf gezogen
  werden, oder die runde Schaltfläche öffnet die Liste der 3D-Modelle des
  Projekts mit Suchfeld. Unter **Licht** ist der Typ eine Auswahlliste, Farben
  sind Farbfelder, die den Farbwähler öffnen (Diffus auch hexadezimal), und die
  Abschwächung liegt in einem einklappbaren Abschnitt. Bei **Collidern** wird
  der Radius beim Loslassen des Felds oder mit Enter übernommen, ohne
  Bestätigen-Schaltfläche, und lässt sich mit `Strg+Z` rückgängig machen;
  dasselbe gilt für den Wechsel des Meshes.
- **Hierarchie:** Ziehen Sie im Baum ein Objekt auf ein anderes, um das
  Elternobjekt zu ändern; die Engine lehnt Zyklen und die Wurzel ab. „Kinder
  einfrieren“ friert die Transformation der Kinder ein, während das
  Elternobjekt bearbeitet wird.
- **Kopieren/Einfügen in der Hierarchie:** `Strg+C` kopiert und `Strg+X`
  schneidet das ausgewählte Objekt aus (die Wurzel wird nicht kopiert). `Strg+V`
  fügt eine tiefe Kopie ein (mit Komponenten, mit neuer ID): Ist ein Objekt
  ausgewählt, wird sie dessen Kind, ohne Auswahl kommt sie in die Wurzel. Die
  Zwischenablage bleibt erhalten, um mehrfach einzufügen; Ausschneiden leert sie
  beim Einfügen (es ist ein Verschieben). Einfügen auf das Objekt selbst oder
  einen seiner Nachkommen landet in der Wurzel (damit das Duplikat nicht an
  seinem eigenen Teilbaum hängt).

### Prefabs: ganze Hierarchien wiederverwenden

Ein **Prefab** speichert ein Objekt (Wurzel) mit allen Kindern, Komponenten
und Eigenschaften (Name, Tag, Transform) in einer `.prefab`-Datei im Ordner
`Prefabs/` der Projekt-Assets (`src<Projekt>/Prefabs/`, im Inhalts-Explorer
sichtbar). Beim Instanziieren entsteht eine tiefe Kopie in der Szene mit neuen
IDs; das Original bleibt unberührt.

**Ein Prefab erstellen**

1. Wählen Sie das Wurzelobjekt in der Hierarchie (**Hierarchie**).
2. Klicken Sie mit der rechten Maustaste auf das Objekt und wählen Sie **Prefab erstellen**.
3. Geben Sie den Namen ein und bestätigen Sie. Die Datei erscheint unter
   `Prefabs/<name>.prefab` in den Projekt-Assets und wird im
   Inhalts-Explorer aufgeführt.

**Ein Prefab instanziieren**

Ziehen Sie die `.prefab` aus dem Inhalts-Explorer und legen Sie sie ab:

- auf der **Szene** (Viewport): Die Instanz erscheint dort, wohin die Maus zeigt;
- auf einer **Zeile der Hierarchie** oder auf dem **Inspektor** eines Objekts: Die
  Instanz wird ein **Kind** dieses Objekts.

Die Instanz bleibt ausgewählt und behält **Name, Tag, Transform, die
vollständige Hierarchie und alle Komponenten** des ursprünglichen Prefabs. Die
`.prefab` kann in jedem Ordner des Projekts liegen: Sie wird über ihren Pfad
aufgelöst, nicht über ihren Namen.

### Dateien auf die Szene und den Inspektor ziehen

Jede Datei aus dem Inhalts-Explorer kann auf der Szene abgelegt werden: Der
Editor erkennt ihren Typ und erstellt ein Objekt mit der passenden Komponente
an dem Punkt der Spielebene unter der Maus (z = 0 in 2D, y = 0 in 3D). Während
des Ziehens zeigt ein Hinweis neben dem Cursor, was erstellt wird. Strg+Z macht
das Erstellen rückgängig.

| Datei | Erstelltes Objekt |
|-------|-------------------|
| `.prefab` | Instanz des Prefabs |
| `.obj` `.fbx` `.gltf` `.glb` `.dae` `.3ds` `.blend` ... | Objekt mit `Model` |
| `.png` `.jpg` `.tga` `.bmp` ... | Objekt mit `SpriteRenderer` |
| `.wav` `.ogg` `.mp3` `.flac` | Objekt mit `AudioSource` |
| Tileset-`.json` (Tiled-Stil) | Objekt mit `Tilemap` und einer 16x16-Ebene |
| Partikelprofil-`.json` | Objekt mit `EmisorParticulas` |
| `.html` | Objekt mit `InterfaceComponent` |
| `.cpp` / `.java` | Objekt mit `Script` (wird sie **auf einem Objekt** der Szene abgelegt, wird das Skript diesem Objekt hinzugefügt) |

Auf dem **Inspektor** abgelegt (an jeder Stelle, die kein eigenes Feld einer
Komponente ist) oder auf einer **Zeile der Hierarchie**, wird die Datei auf das
Objekt angewendet: Sie ersetzt den Pfad der Komponente dieses Typs, falls
vorhanden, oder fügt die Komponente hinzu.

**Prefab-Bibliothek (`PrefabLibrary`)**

- Beim Ablegen einer `.prefab` lädt die Bibliothek sie in diesem Moment von der
  Festplatte (nichts muss von Hand aktualisiert werden): Der Inhalts-Explorer
  zeigt bereits, was in `Prefabs/` liegt.
- Sie führt einen **Cache im Speicher** (`std::unordered_map<string, Prefab>`),
  damit das Instanziieren nach dem ersten Mal sofort geht.
- **Automatische Prüfung** vor dem Zwischenspeichern: Sie lehnt Dateien mit
  falscher Magic Number, inkompatibler Version, abgeschnittene oder solche ohne
  Objekte ab (numObjetos = 0). Ungültige Dateien werden in der Konsole
  protokolliert und gelangen nicht in den Cache.

**Dateiformat (.prefab)**

- Binär, nach demselben Schema wie die Szenenserialisierung (Preorder mit den
  Markierungen `=>` / `<=`), aber **nur der Teilbaum des Prefabs**, nicht die
  ganze Szene.
- Header: Magic `0x42415250` („PREB“) + Version `1`.
- Für jedes GameObject: state, id, tam, inputName, tag + Komponentenliste
  (length + typeName + Komponentendaten) + rekursiv die Kinder.
- Die Komponenten werden mit `ComponentFactory::create()` + `loadComponent()`
  deserialisiert (Transform, Color, Model usw.). Unbekannte Komponenten brechen
  das Laden ab.

**Unterschiede zu Kopieren/Einfügen (Strg+C / Strg+V)**

| Aspekt | Kopieren/Einfügen | Prefab |
|---|---|---|
| **Umfang** | Nur das ausgewählte Objekt (ohne Kinder) | Wurzel + **alle Nachkommen** |
| **Speicherung** | Nur in der aktuellen Sitzung (Zwischenablage) | **Datei auf der Festplatte** (`src<Projekt>/Prefabs/`) |
| **Wiederverwendung** | Einmal pro Einfügen | **Unbegrenzt** (mehrere Instanzen) |
| **IDs** | Neu bei jedem Einfügen | **Neu bei jeder Instanziierung** (SceneRegistry) |
| **Arbeitsablauf** | Schnell, ad hoc | **Vordefiniert**, versionierbar, teilbar |

**Bewährte Vorgehensweisen**

- Verwenden Sie beschreibende Namen: `Enemigo_Base`, `Arbol_Pino`, `Item_Medkit`.
- Um ein Prefab umzubenennen oder zu löschen, tun Sie das im Inhalts-Explorer
  (wie bei jeder anderen Datei): Die Bibliothek prüft die Datei vor dem
  Zwischenspeichern und verwirft beschädigte.
- Wenn Sie den Ordner `Prefabs/` im Explorer verschieben oder umbenennen, gehen
  die `.prefab`-Dateien mit.
- Die IDs werden beim Instanziieren neu erzeugt: Sie kollidieren weder mit dem
  Original noch zwischen Instanzen.

---

### Bodenraster

Die Szene enthält ein Objekt namens **„Grilla“** mit der Komponente `Grid`: Es
ist der Boden des Editors und wird immer gezeichnet, solange die Komponente
sichtbar und die Schaltfläche **Raster** der Szenenansicht eingeschaltet ist,
außer im Spielmodus, wo es zusammen mit den übrigen visuellen Hilfen des Editors
ausgeblendet wird. Sein Panel im Inspektor hat nur zwei Steuerelemente:

- **Sichtbar**: schaltet das Raster ein oder aus.
- **Farbe**: die Farbe der Linien. Ab Werk ist es ein fast weißes Eisweiß
  (`0.88, 0.91, 0.89`).

Es gibt weder Größe noch Abstand: Das Raster ist **unendlich** und hat eine
feste Dichte (Nebenlinien bei jeder Einheit, eine Hauptlinie alle fünf). Der
Kreis, in dem es gezeichnet wird, folgt der Kamera, und die Linien **blenden
mit der Entfernung aus**: deckend bis 40 Einheiten von der Kamera und am
Horizont bei 150 Einheiten vollständig ausgeblendet, was zugleich die Grenze
ist: Dahinter wird nichts gezeichnet. Das Rendern der Szene und die
Kameravorschauen nutzen denselben Horizont als radiale Grenze, mit demselben
Ausblenden bis zum Rand, auch wenn die Kamera eine größere `Far Plane` hat;
der einstellbare Wert der Kamera wird nicht verändert. Die drei Achsen des
Rasters (X rot, Y grün, Z blau, dieselben Farben wie beim Gizmo) werden dicker
gezeichnet und in der Helligkeit angepasst, damit sie sich immer von der
Rasterfarbe abheben.

Die Komponente `Grid` kann jedem Objekt über „Komponente hinzufügen“
hinzugefügt werden, gezeichnet wird aber nur das **erste** Objekt der Szene,
das sie hat, und immer mit derselben Dichte und demselben Horizont.

### Achsenführung (`X` / `Y` / `Z`)

Bei ausgewähltem Objekt zeichnen `X`, `Y` oder `Z` die Gerade, entlang der sich
dieses Objekt bewegen kann: Die gedrückte Taste ist die veränderliche Achse, und
**die beiden anderen Koordinaten bleiben** auf denen des Objekts **fest**.

Beispiel: Ein Objekt liegt bei `(3, 2, -5)`, und `X` wird gedrückt: Die Gerade
ist `(t, 2, -5)` für jedes `t`. Das Objekt bewegt sich also nur in X, Höhe (Y)
und Tiefe (Z) bleiben gleich. Mit `Y` ist es umgekehrt: X und Z bleiben fest.

- Jede Achse hat ihre Farbe (X rot, Y grün, Z blau, wie die Rasterachsen und
  das Gizmo), und die Gerade reicht bis zum **Horizont** und blendet nach
  demselben Kriterium wie das Raster aus: deckend nahe der Kamera und
  ausgeblendet an derselben Stelle, an der der Boden endet. So liest sich die
  Führung als Achse, die die ganze Szene durchquert, und nicht als kurzer Stab
  am Objekt. Ähnelt die Rasterfarbe der Achsenfarbe, passt die Engine die
  Helligkeit der Führung an, bis man sie unterscheiden kann.
- Sie ist ein Schalter: Zweimal dieselbe Taste schaltet sie aus. Beim Ein- oder
  Ausschalten erscheint in der Statusleiste ein Hinweis, welche Führung aktiv
  ist und entlang welcher Achse sich das Objekt bewegen kann. Sie schaltet sich
  auch von selbst aus, wenn ein anderes Objekt ausgewählt, die Oberflächen mit
  `E` ausgeblendet oder mit `Escape` zum Menü zurückgekehrt wird.
- Bei aktiver Führung wird das Gizmo **nicht ausgeblendet**: Nur der Pfeil der
  gewählten Achse bleibt, er ist der Griff. Ziehen Sie diesen Pfeil, und das
  Objekt bewegt sich entlang dieser einen Achse, ohne die Gerade zu verlassen.
- Eine andere Gizmo-Operation (`1`/`T`, `2`/`R`, `3`/`U`) schaltet die Führung
  aus: Will man drehen, skalieren oder auf allen drei Achsen verschieben, gilt
  „nur diese Achse“ nicht mehr.
- `G` wechselt zwischen **Welt** (die Gerade folgt der Weltachse) und **lokal**
  (die Gerade folgt der Objektachse und dreht sich mit ihm), genau wie das
  Gizmo. Die Skalierung des Objekts verlängert die Gerade nicht.
- Sie erscheint nur im Haupt-Viewport, nicht in den Kameravorschauen, und
  braucht kein `Strg` (`Strg+Y`/`Strg+Z` bleiben Wiederherstellen/Rückgängig).

---

### Skybox (Cubemap mit sechs Seiten)

Die Komponente `Skybox` ersetzt den Verlaufshimmel durch ein Bild mit sechs
Seiten. Sie wird über „Komponente hinzufügen“ hinzugefügt; die Anzahl der
Skyboxen in der Szene ist nicht begrenzt, gezeichnet wird aber das **erste
sichtbare Objekt**, das sie hat, wie beim `Grid`.

- **Sichtbar**: schaltet die Cubemap ein oder aus. Ausgeschaltet oder mit einem
  nicht zugewiesenen Feld wird wieder der Verlaufshimmel aus Abschnitt 12 gezeichnet.
- Sechs Textfelder mit dem Pfad jeder Seite: `Seite +X (rechts)`,
  `Seite -X (links)`, `Seite +Y (oben)`, `Seite -Y (unten)`, `Seite +Z (vorne)` und
  `Seite -Z (hinten)`. Die Pfade sind **relativ zum Projekt** und werden relativ
  zur Asset-Wurzel gespeichert, wie Mesh, Texturen und Skript: Die Szene bleibt
  gültig, wenn Sie das ganze Projekt umbenennen oder verschieben, und die
  Verweise aktualisieren sich von selbst, wenn Sie eine Seite im Explorer
  verschieben oder umbenennen. Ein Pfad mit `/` oder `\` funktioniert ebenso.
  Unterstützt werden die Formate, die die Bild-Engine lädt (PNG, JPG, TGA,
  BMP, PSD, HDR).
- **Datei im Explorer wählen**: Jedes Feld hat eine Schaltfläche `...`, die
  einen Auswahldialog im Editor öffnet, mit Ordnern zuerst und einem
  Textfilter. Er startet im Ordner der gerade bearbeiteten Seite (ohne Pfad in
  der Asset-Wurzel des Projekts); man navigiert per Doppelklick oder mit der
  Schaltfläche `Nach oben` und wählt per Doppelklick oder mit `Auswählen`. Den
  Pfad muss man weder eintippen noch sich merken.
- **Drag & Drop**: Sie können die Datei auch aus dem Explorer ziehen und direkt
  auf dem Feld ihrer Seite ablegen, wie beim Mesh und beim Skript.
- Das Panel warnt vor den beiden Bedingungen, unter denen die Engine die
  Cubemap verwirft, ohne auf dem Bildschirm etwas zu erklären: wie viele Seiten
  noch nicht zugewiesen sind und ob eine davon nicht so groß ist wie `+X`. In
  diesem Fall nennt es die Auflösung jeder Seite. Gemessen wird in **Pixeln**,
  wie bei der Prüfung im Renderer, und nur durch Lesen des Dateikopfs: Das Bild
  wird nicht dekodiert. Die Dateigröße wird nicht verglichen, weil zwei
  identische Bilder mit unterschiedlicher Kompression unterschiedlich groß sein
  können, ohne andere Abmessungen zu haben.
- Alle sechs Seiten müssen **gleich groß** sein: Fehlt eine, ist sie nicht
  lesbar oder passt sie nicht zu den anderen, warnt die Engine einmal pro
  Seitensatz und zeichnet stattdessen den Verlauf.
- Das Bild wird pro Seitensatz **nur einmal** dekodiert und auf die
  Grafikkarte geladen; erneut nur, wenn sich ein Pfad ändert oder eine Datei
  neu geschrieben wird, sodass das Bearbeiten der Szene mit geladener Skybox
  keine Zusatzkosten pro Frame hat.
- Die Cubemap **begleitet die Kamera**: Sie wird gezeichnet, als wäre sie
  unendlich weit entfernt, daher bringt **Bewegen** sie weder näher noch weiter
  weg, **Drehen** aber durchläuft sie, sodass Wolken und Sonne je nach
  Blickrichtung aus dem richtigen Winkel zu sehen sind. Dadurch wirkt ein
  Bildhimmel wie ein Himmel und nicht wie ein Hintergrundbild. Sie erscheint im
  Haupt-Viewport ebenso wie in den Vorschauen.

### Schatten (von einem Licht geworfener Schatten)

Die Komponente `Sombras` wird **demselben Objekt hinzugefügt, das das Licht
hat**, und lässt es Schatten auf die Szene werfen. Die Engine zeichnet die
Szene aus Sicht des Lichts, speichert diese Tiefe in einer Map und schlägt
beim Zeichnen der Meshes in der Map nach, um Verdecktes abzudunkeln.

- Sie wird nur bei **3D-Objekten angeboten, die bereits ein Licht haben**; das
  Panel erscheint im Inspektor dieses Objekts.
- **Wirft Schatten**: schaltet den Schatten dieses Lichts ein oder aus.
  Ausgeschaltet leuchtet das Licht weiter gleich, nur ohne Schatten.
- **Auflösung**: Kantenlänge der Shadow Map in Pixeln (256 bis 4096). Eine
  größere Map ergibt schärfere Kanten, kostet aber mehr Speicher und
  Zeichenzeit.
- **Bias**: wie weit der schattenempfangende Punkt vor dem Vergleich zum
  Licht rückt, in Welteinheiten. Ohne ihn verschattet sich die
  schattenwerfende Oberfläche selbst (die „Akne“ der Schatten). Der
  Standardwert (0,03) passt für fast jede Szene: Wirkt der Schatten
  gesprenkelt, erhöhen Sie ihn etwas; lösen sich die Schatten von den Objekten,
  verringern Sie ihn. Mit älteren Versionen gespeicherte Szenen erhalten den
  Standardwert.
- **Stärke**: wie stark sich der Schattenbereich verdunkelt. 0 lässt den
  Schatten wirkungslos, 1 macht ihn voll.
- **Radius** (nur gerichtetes Licht): halbe Kantenlänge des Schattenbereichs.
  Der Schatten deckt eine Box mit der Kantenlänge `2 * radius` ab, zentriert
  auf den Punkt, den die Kamera ansieht, auch bei hoher Kamera auf dem Boden:
  Ein großer Radius deckt mehr Szene ab, mit weniger effektiver Auflösung. Der
  Ausschnitt rastet am Texelraster der Map ein, daher „zittert“ der Schatten
  nicht, wenn sich die Kamera bewegt.
- **Entfernung** (Spot und Punkt): Reichweite des Schattens in Einheiten ab
  dem Licht.

Jeder Lichttyp verwendet seine Projektion:

- **Gerichtet**: orthografisch, zentriert auf den Blickpunkt der Kamera; ihre
  Tiefe umfasst die ganze Szene, daher werfen auch weit zum Licht hin liegende
  Objekte Schatten.
- **Spot**: perspektivisch, deckt den Lichtkegel ab (seinen Kegelwinkel).
- **Punkt**: eine Cubemap mit 6 Seiten, die die Entfernung zum Licht speichert,
  mit weicher Filterung am Rand.

Schatten werfen Objekte mit `Model` (dasselbe Mesh, das gezeichnet wird) und
Gelände. Was außerhalb des Volumens eines Lichts liegt, wird nicht in seine
Map gezeichnet. Am Rand des gerichteten Bereichs und nahe der Reichweite von
Spot und Punkt blendet der Schatten aus, statt abrupt abzubrechen.

Der Bias wächst auf Oberflächen, die zum Licht geneigt sind, und der
abgefragte Punkt wird um etwa einen Texel der Map entlang der Normalen
verschoben: So wird Akne vermieden, ohne den Schatten von den Objekten zu
lösen, in jeder Entfernung vom Licht.

Grenze der Engine:

- Höchstens **4 Shadow Maps** gleichzeitig. Gibt es mehr Lichter mit Schatten,
  werden die übrigen in der Konsole gemeldet (die ersten 4 werfen Schatten).

Der Schatten gehört zu dem Licht, das ihn hat: Gibt es zwei Lichter in der
Szene, verschattet jedes nur, was es selbst beleuchtet.

### Gelände (Höhen, Ebenen, Löcher und Pinsel)

Die Komponente `Terreno` zeichnet einen großen Boden aus einer Höhenkarte, im
Stil von Unity. Die großen Daten (16-Bit-Höhen, Bemalung der Ebenen und
Löcher) liegen in einer `.ftern`-Datei des Projekts; die Szene speichert den
Pfad, die Maße und die Ebenen.

- **Erstellen:** Fügen Sie einem 3D-Objekt **Gelände** hinzu. Wählen Sie unter
  **Erzeugen** den Typ (Berge, Hügel, Insel, Wüste, Hochebene, Vulkan oder
  Ebene), die Auflösung (2^n + 1 Eckpunkte pro Seite, von 33 bis 4097), die
  Größe und den Seed und klicken Sie auf **Gelände erzeugen**; **Flach
  erstellen** legt ein ebenes Gelände auf der **Höhe des flachen Geländes** an
  (standardmäßig die halbe Höhe, damit der Boden mit **Absenken** vertieft und
  nicht nur angehoben werden kann). Die Datei landet unter
  `Terrenos/<Objekt>.ftern` in den Assets des Projekts. Eine vorhandene
  `.ftern`-Datei kann auch auf das Feld **.ftern-Datei** gezogen werden.
- **Eckpunkte:** Unter **Daten** ändert **Eckpunkte pro Seite** die Anzahl
  der Eckpunkte eines vorhandenen Geländes (33 bis 4097), ohne es neu zu
  erzeugen: Wert wählen und **Anwenden** klicken. Die Höhen werden neu
  abgetastet; Bemalung und Löcher bleiben erhalten. Mit weniger Eckpunkten
  geht Detail im Relief verloren; rückgängig mit Strg+Z.
- **Maße:** Breite, Höhe und Länge in lokalen Einheiten. Der `Transform`
  platziert, dreht und skaliert das Gelände wie jedes andere Objekt.
- **Ebenen:** eine Liste von Malebenen, die mit vier beginnt (Gras, Fels, Sand
  und Schnee). **Ebene hinzufügen** hängt eine weitere an (bis zu 256), und
  **Ebene entfernen** innerhalb jeder Ebene löscht sie: ihre Bemalung geht an
  die übrigen Ebenen. Hinzufügen und Entfernen lassen sich mit Strg+Z
  rückgängig machen. Jede Ebene hat einen **Namen**, eine Farbe und optional
  eine Textur, die sich alle **Texturgröße** Einheiten wiederholt; die Farbe
  tönt sie. An Hängen wird die Textur auch von den Seiten projiziert, damit sie
  sich nicht streckt. Jede Ebene belegt ein Byte pro Texel in der `.ftern`, in
  Vierergruppen.
- **Pinsel:** Bei aufgeklapptem Panel einen Pinsel wählen und mit der linken
  Maustaste auf das Gelände malen. **Anheben** und **Absenken** heben oder
  senken den Boden; **Höhe setzen** bringt ihn auf die gewählte **Höhe**
  (Strg + Klick übernimmt die Höhe des Punkts); **Glätten** mittelt jeden
  Punkt mit seinen Nachbarn; **Malen** erhöht das Gewicht der gewählten
  **Ebene**; **Loch** schneidet das Gelände aus (es wird weder gezeichnet noch
  kollidiert; nützlich für den Eingang einer Höhle aus einem Modell, da ein
  Höhengelände keine Decke haben kann) und **Füllen** schließt Löcher. **Radius**, **Stärke** und
  **Härte** (der Teil des Radius mit voller Wirkung) werden im Panel
  eingestellt. Umschalt kehrt den Pinsel um, `[` und `]` verkleinern und
  vergrößern den Radius, Esc lässt ihn los. Strg+Z macht einen ganzen Strich
  rückgängig.
- **Speichern:** Änderungen bleiben im Speicher bis **Daten speichern** oder
  bis die Szene gespeichert wird, was auch die `.ftern`-Datei schreibt.
- **Detailstufe:** Nahe der Kamera wird das Gelände mit vollem Detail
  gezeichnet, in der Ferne mit weniger Dreiecken; der Übergang zwischen den
  Stufen ist fließend, ohne Sprünge. **Detailabstand** legt fest, wie weit
  das volle Detail reicht (0 = automatisch).
- **Kollision:** **TerrenoCollider** und einen `RigidBody` hinzufügen (siehe
  Abschnitt 7).
- **Schatten:** Das Gelände empfängt und wirft Schatten von Lichtern mit der
  Komponente `Sombras`; durch seine Löcher fällt Licht.

## 5. Rückgängig / Wiederherstellen von Editor-Operationen

Alle Operationen des Editors sind in Befehle gekapselt (Command-Muster), die
Rückgängig und Wiederherstellen unterstützen. `EditorController` besitzt einen
`GestorComandos`, der zwei Stapel (Rückgängig/Wiederherstellen) mit höchstens
50 Einträgen führt; jede neue Aktion verwirft den Wiederherstellen-Stapel.

| Aktion | Befehl, der sie kapselt |
|---|---|
| Objekt erstellen | `CrearObjetoComando` |
| Objekt löschen | `BorrarObjetoComando` |
| Objekt duplizieren (einfügen) | `DuplicarObjetoComando` |
| Elternobjekt ändern (Ziehen in der Hierarchie) | `ReparentarComando` |
| Transform ändern (Position/Rotation/Skalierung) | `TransformComando` |
| Komponente hinzufügen | `AgregarComponenteComando` |
| Komponente entfernen | `QuitarComponenteComando` |
| Eine Variable einer Komponente anpassen | `AjustarVariableComando` |
| Das Etikett (Tag) eines Objekts ändern | `EstablecerTagComando` |
| Szene leeren (alle Objekte außer der Wurzel löschen) | `LimpiarEscenaComando` |

**Eigenschaften der Befehle:** Jeder Befehl erfasst den Zustand vor der
Änderung (Position des Elternobjekts, ID des Objekts, vorheriger Transform,
Komponenten) und speichert ihn als Wert, um ihn exakt wiederherstellen zu
können. Die Wurzel der Szene (id=0) ist absichtlich von Löschen/Leeren
ausgenommen.
Die Befehle ändern über die Tür des Editors (`EditorController`): Sie melden
die Körper in der Physik ab und wieder an und leeren die Auswahl, sodass
Rückgängig nie Geisterkörper in der Welt hinterlässt. Beim Betreten oder
Verlassen einer Simulation wird der Verlauf geleert (die gespeicherten IDs
verfallen mit der Wiederherstellung).

**Auch das Bewegen eines Objekts mit dem Gizmo lässt sich rückgängig machen:**
Zu Beginn des Ziehens wird ein Schnappschuss des Transforms gemacht, und beim
Loslassen wird **ein einziger** `TransformComando` mit Anfangs- und Endzustand
gespeichert (nicht einer pro Frame), sodass `Strg+Z` das Objekt dorthin
zurückbringt, wo es vor der Bewegung war. Ein Klick auf das Gizmo ohne Ziehen
erzeugt keinen Verlauf.

**Hinweis in der Statusleiste:** `Strg+Z` und `Strg+Y` hinterlassen eine kurze
Meldung (4 s) mit der Beschreibung des angewendeten Befehls, zum Beispiel
`Rückgängig: Transformar: Cubo`, oder `Nichts rückgängig zu machen` /
`Nichts wiederherzustellen`, wenn der Stapel leer war: Das Kürzel schlägt nie
still fehl.

**Bekannte Einschränkung:** Das Ziehen des *lokalen Versatzes eines Colliders*
(das Gizmo, das die Komponente bearbeitet, nicht den Transform des Objekts)
erzeugt noch keinen Befehl.

---

## 6. Assets per Drag & Drop

### 6.1 Verschieben und Kopieren im Explorer

Das Panel **Inhalt** zeigt den Namen des angezeigten Ordners in seiner
oberen Leiste (mit der Maus darüberfahren zeigt den vollständigen Pfad). Es gibt
zwei Ansichten desselben Baums -- das Raster dieses Fensters und den Baum links
--, und das Ziehen einer Datei oder eines Ordners funktioniert in beiden:

| Ablageziel | Ergebnis |
|---|---|
| Eine **Ordner**-Zelle des Rasters | Verschiebt das Element in diesen Ordner |
| Eine **Ordner**-Zeile des Baums | Verschiebt das Element in diesen Ordner |
| Der leere Bereich des Rasters | Verschiebt das Element in den angezeigten Ordner |

Das Ablegen auf einer Zeile des Baums **verschiebt immer** (Ausschneiden und
Einfügen): In Richtung Baum gibt es keine Kopieroption, mit oder ohne Strg.
Innerhalb des Rasters —auf einer Ordnerzelle oder auf dem leeren Bereich—
**kopiert** das Ziehen bei gedrückter `Strg`-Taste (oder `Cmd` unter macOS),
statt zu verschieben; der Tooltip zeigt vor dem Ablegen, was von beidem
geschieht.

Beim Verschieben werden die Szenenverweise auf den alten Pfad (Meshes,
Texturen, Skriptquellen) sofort aktualisiert und die Szene gespeichert;
Kopieren ändert keinen Pfad, es gibt also nichts umzuschreiben. Die
`SceneAssets.json` wird beim Speichern neu erzeugt.

Zwei Fälle werden absichtlich abgelehnt, ohne die Festplatte anzurühren:

- **Ziel belegt:** Gibt es im Zielordner bereits ein Element mit diesem Namen,
  wird das Verschieben abgebrochen und das Original bleibt unverändert. Nichts
  wird überschrieben.
- **Ordner in sich selbst:** `Assets` auf `Assets/Modelos` (oder auf sich
  selbst) abzulegen wird abgebrochen, beim Verschieben wie beim Kopieren. Sonst
  würde die Kopie beim Fortschreiten auf sich selbst stoßen und den Baum halb
  fertig auf der Festplatte hinterlassen.

### 6.2 Ein Asset auf eine Komponente ziehen

Der Datei-Explorer (Baum + Raster) sendet beim Ziehen die ImGui-Payload
`ARCHIVO_PATH` (vollständiger Pfad des Assets). Empfänger im Editor:

| Ablageziel | Komponente | Was gespeichert wird |
|---|---|---|
| Zeile **Mesh** im Panel Modell | `Model` | vollständiger Pfad (Puffer 4096) |
| Panel **Script** im Inspektor | `Script` | vollständiger Pfad der Quelle (`std::string`) |
| Panel **Audioquelle** im Inspektor | `AudioSource` | Pfad der Audiodatei |
| Panel **Musik** im Inspektor | `Musica` | Pfad des Titels (wird der Liste hinzugefügt) |
| Feld **Oberfläche** der InterfaceComponent | `InterfaceComponent` | Pfad der `.html` (wird nicht zugewiesen, wenn es keine `.html` ist) |
| Panel **Tilemap** im Inspektor | `Tilemap` | Pfad des JSON-Tilesets (wird nicht zugewiesen, wenn es nicht gültig ist) |
| Panel **Prefab** im Inspektor | `Prefab` | instanziiert das ganze Prefab (Hierarchie + Komponenten) |

Alle Empfänger speichern den Wert in einem `std::string` oder in Puffern von
mindestens 4096 Bytes, sodass lange Pfade nicht abgeschnitten werden (die
Komponente `Model` hatte als einzige einen Puffer von 100 und wurde auf 4096
vergrößert).

**Verwendung:**

1. Kopieren Sie Ihre Assets in die Projektordner (oder erstellen Sie sie mit
   „Neuer Ordner“ / „Neue Datei“); der FileSystemWatcher scannt bei externen
   Änderungen neu.
2. Wählen Sie das Objekt und ziehen Sie das Asset auf das passende
   Steuerelement des Komponenten-Panels („Ziehen Sie ein Modell hierher“, Feld
   für die Skriptquelle, Schaltfläche der Audioquelle, Titelbereich der Musik,
   Dropdown der Oberfläche).
3. Die Szene speichert den Pfad; beim Neuladen wird er erneut aufgelöst.

**3D-Modelle (.obj/.fbx/..., die Assimp unterstützt):**

1. Wählen Sie in der Hierarchie (**Hierarchie**) das Objekt, das das
   Modell tragen soll, oder erstellen Sie es (Rechtsklick → **New GameObject**).
2. **Add Component → Model**: Im Inspektor erscheint das Panel **Model** mit der
   Schaltfläche „[Ziehen Sie ein Modell hierher]“.
3. Ziehen Sie die `.obj`-Datei aus dem Explorer und legen Sie sie auf dieser
   Schaltfläche ab: Das Panel speichert den Pfad, und das Modell wird mit dem
   Transform des Objekts in der Szene gezeichnet.
4. Ist es nicht zu sehen, prüfen Sie, ob die Kamera auf das Objekt zeigt und ob
   das Objekt einen **Transform** mit der erwarteten Skalierung/Position hat.

Wichtig: Eine `.obj` (oder ein beliebiges Asset) auf dem Panel **Inhalt**
abzulegen verschiebt oder kopiert sie nur zwischen Projektordnern; **in die
Szene kommt sie dadurch nicht**. Um sie als 3D-Modell zu instanziieren,
verwenden Sie das Panel **Model** des Objekts unter **Hierarchie**
(siehe oben).

**Ein Prefab per Drag & Drop instanziieren:**
1. Suchen Sie im Explorer eine `.prefab`-Datei im Ordner `Prefabs/` der
   Projekt-Assets.
2. Ziehen Sie sie auf ein beliebiges Objekt im Panel **Hierarchie**
   (die Hierarchie der Szene) und legen Sie sie dort ab.
3. Die Instanz wird in der Wurzel der Szene erstellt und automatisch
   ausgewählt.

 **Eine Tilemap erstellen und bemalen:**

 1. **Bereiten Sie das Tileset vor**: Es genügt das Bild (PNG, JPG...) mit den
    Tiles im Raster. Beim Ablegen auf dem Tilemap-Panel wird die Tile-Größe
    abgefragt und daneben `<bild>.tileset.json` erzeugt. Auch eine von Hand
    geschriebene `.json` im Tiled-Stil funktioniert, mit `image` (Pfad relativ
    zum PNG), `tilewidth`/`tileheight`, `imagewidth`/`imageheight`, optional
    `margin`/`spacing` und `tiles[]` mit der Eigenschaft `solid: true` bei den
    Tiles, die kollidieren sollen.
 2. Ziehen Sie die Tileset-`.json` aus dem Explorer auf die **Szene**: Es
    entsteht ein Objekt mit `Tilemap`, diesem Tileset und einer 16×16-Ebene.
    (Man kann auch ein Objekt erstellen, **Komponente hinzufügen → Tilemap**
    wählen und die `.json` oder das Bild auf dem Panel ablegen.)
 3. Im **Tilemap-Panel des Inspektors**, Abschnitt **Ebenen**: Wählen Sie die
    aktive Ebene oder fügen Sie eine weitere mit Breite × Höhe hinzu; **Sicht**
    blendet sie aus und **Koll** markiert sie für Kollisionen.
 4. **Solange das Tilemap-Panel ausgeklappt ist, ist der Pinsel aktiv**: Das
    Objekt behält den Fokus (ein Klick in die Szene hebt die Auswahl nicht auf),
    und man malt direkt in der Szene. Das Panel einklappen oder **Pinsel
    beenden** (oder **Esc**) deaktiviert ihn; ein Tile aus der **Palette**
    wählen oder **Weiter malen** aktiviert ihn wieder.
 5. Werkzeuge: **Pinsel** (Klick oder Ziehen), **Radierer**, **Füllen** (füllt
    die zusammenhängende gleiche Region) oder **Rechteck** (von einer Ecke zur
    anderen ziehen).
 6. **Umschalt + Ziehen** wählt ein Rechteck aus Zellen aus, und **Strg+D**
    löscht diese Auswahl (Esc hebt sie auf). Die Zelle unter der Maus und der
    Rand der Ebene werden in der Szene markiert. Jeder Strich und jedes Löschen
    lässt sich mit **Strg+Z** vollständig rückgängig machen.
 7. Für physikalische Kollision: **Add Component → TilemapCollider** (benötigt
    eine Tilemap am selben Objekt) → in seinem Panel auf **Kollision neu laden**
    klicken (baut die Boxen aus den aktuellen festen Tiles neu auf).

### 6.3 Dateien aus dem Betriebssystem übernehmen

Der Explorer des Editors akzeptiert auch Dateien und Ordner von **außerhalb**
des Projekts: aus dem Dateimanager des Systems oder aus der
System-Zwischenablage.

| Wie | Wo es landet |
|---|---|
| Dateien aus dem Dateimanager des Systems auf das Editorfenster **ziehen** | Sie werden in den Ordner kopiert, der im Panel **Inhalt** angezeigt wird |
| **Strg+V** bei fokussiertem Fenster **Inhalt** | Sie werden in den angezeigten Ordner kopiert |

Gut zu wissen:

- **Ziel ist der sichtbare Ordner**, der in der oberen Leiste des Fensters
  steht. Ist kein Ordner sichtbar, wird das Ziehen ignoriert.
- **Nichts wird überschrieben.** Gibt es im Zielordner bereits eine Datei mit
  diesem Namen, erhält die neue einen freien Namen: `notas.txt`,
  `notas (1).txt`, `notas (2).txt`... Die vorhandene Datei behält ihren
  Inhalt. Es ist dieselbe Regel, die der Dateimanager des Systems anwendet.
- **Ordner werden vollständig kopiert**, mit ihrem gesamten Inhalt.
- **Das Ergebnis wird in der Statusleiste gemeldet** (Tab *Protokoll* der Konsole), ob der
  Import gelungen ist oder ein Element nicht kopiert werden konnte. Ein
  fehlschlagendes Element verhindert nicht das Kopieren der übrigen.
- Der Import ändert keinen Pfad der Szene (kein Asset wechselt den Ort), daher
  wird die Szene weder umgeschrieben noch von selbst gespeichert.
- Das Kopieren eines **Ordners** aktualisiert den Ordnerbaum links; beim
  Kopieren nur von Dateien ist das nicht nötig, weil Dateien nicht im Baum
  erscheinen.

**Einschränkungen je Plattform:**

- Unter **Windows** ist die Datei-Zwischenablage eine Liste von Shell-Pfaden:
  `Strg+V` funktioniert mit dem, was im Datei-Explorer kopiert oder
  ausgeschnitten wurde.
- Unter **Linux** ist die Datei-Zwischenablage Text (`text/uri-list`). Es hängt
  davon ab, ob der Dateimanager des Systems sie bereitstellt: Ist nichts da,
  meldet die Engine „Die System-Zwischenablage enthält keine Dateien.“, statt
  zu scheitern. Dateien auf das Fenster zu ziehen funktioniert auf jedem
  Desktop.
- Auf einem Rechner **ohne Desktop** (einem Server) gibt es keine
  Zwischenablage: Die Engine meldet das und arbeitet normal weiter.

---

## 7. Physik

- Kugel-, Würfel-, Mesh- oder `TilemapCollider` (Boxen je Abschnitt fester
  Tiles); mit `RigidBody` nehmen sie an der Bullet-Simulation teil. Simuliert wird nur im **Debug-** oder **Spielmodus**: Beim
  Bearbeiten bewegt das Gizmo das Objekt, und die Engine synchronisiert
  Collider/Körper/Objekt mit der zusammengesetzten globalen Matrix des
  Besitzers, damit das Verschieben eines Colliders den Körper nicht
  desynchronisiert.
- `TerrenoCollider` übernimmt die Form vom `Terreno` desselben Objekts, in
  Blöcke aufgeteilt: Blöcke ohne Löcher nutzen ein Bullet-Heightfield, Blöcke
  mit Löchern ein Mesh ohne die ausgeschnittenen Zellen. Er ist nur statisch
  (der `RigidBody` wird mit Masse 0 simuliert), und Pinsel bauen nur die
  berührten Blöcke neu auf. Die Kollision nutzt nicht das ganze Detail der
  Darstellung: Sie nimmt eine Höhe alle 2, 4, 8 oder 16 Punkte, bis die Zellen
  höchstens 0,5 m groß sind (ein Terrain mit Zellen ab 0,5 m kollidiert mit
  allen Punkten). So bremst ein sehr detailliertes Terrain die Physik nicht:
  Unter jedem Körper sind viel weniger Dreiecke zu prüfen.
- Jeder Collider hat **In der Szene sichtbar**, wodurch sein Drahtgitter als
  Debughilfe sichtbar bleibt, auch wenn sein Objekt nicht ausgewählt ist. Die
  Option wird mit der Szene gespeichert und hängt nicht vom Versatz-Gizmo ab.
- **Aktiv** beim `RigidBody` aktiviert oder pausiert die Teilnahme dieses
  Körpers an Bullet. Der Zustand wird mit der Szene gespeichert; ältere Szenen
  laden die Körper als aktiv.
- Panel `RigidBody`: **Masse** (`0` = statisch), **Schwerkraft verwenden** +
  **Schwerkraftskalierung** (multipliziert die globale Schwerkraft: `1` =
  gleich, `0` = schwebt), Kontakt-**Reibung** (`0` = rutscht) und **Position/
  Rotation sperren** je Achse X/Y/Z. Alles wird mit der Szene gespeichert;
  ältere Szenen übernehmen die Standardwerte (normaler Fall, Reibung `0.5`,
  keine Sperren).
- Die **globale Schwerkraft** der Welt beginnt bei `(0, -9.81, 0)` (die der
  Erde, in m/s^2), ist veränderbar (auch aus Skripten) und wird bei Änderung
  je nach Skalierung erneut auf jeden Körper angewendet. Bis zur vorherigen
  Version begann sie bei `(0, -1, 0)`: Ein Spiel, das von diesem langsamen Fall
  abhängt, kann sie zu Beginn mit `fijarGravedadGlobal(0, -1, 0)` setzen.
- Die Simulation läuft mit einem **festen Schritt** (standardmäßig 60 pro
  Sekunde): Dauert ein Frame länger, werden mehrere Schritte gemacht
  (standardmäßig bis zu 8), damit die simulierte Zeit der realen folgt. Beide
  Werte werden unter **Projektleistung** (Physik) geändert. Braucht ein Frame
  mehr Schritte als das Limit, warnt die Statistik der Ansicht: Die Simulation
  läuft langsamer als die Uhr. Dort lassen sich auch das Schlafen ruhender
  Körper und der **unsichtbare Boden** (eine Ebene bei y = -1 unter allem,
  standardmäßig aktiv) ausschalten.
- Die Hülle eines **MallaCollider** behält nur die äußeren Punkte des Modells
  (gleiche Form, jeder Kontakt kostet weniger). Mit **MallaCollider-Hüllen
  vereinfachen** (standardmäßig aktiv) wird eine Hülle mit mehr als 64
  Punkten durch eine angenäherte mit wenigen Flächen ersetzt: etwa 15-mal
  günstiger, bei kaum anderer Form.
- **Kollisionsebenen**: Jeder RigidBody wählt seine **Kollisionsebene** (0 bis
  31), und unter **Projektleistung** (Physik > Kollisionsebenen) bekommen die
  Ebenen Namen und man legt fest, welche miteinander kollidieren. Zwei nicht
  angehakte Ebenen durchdringen einander und werden gar nicht erst verglichen,
  das spart also auch Zeit. Collider ohne RigidBody und der unsichtbare Boden
  gehören zur Ebene 0.
- **Kontinuierliche Kollision (CCD)** im RigidBody: Ein sehr schneller Körper
  (ein Geschoss) kann zwischen zwei Schritten von einer Seite einer dünnen Wand
  auf die andere springen. Mit **Immer** wird sein Weg in jedem Schritt geprüft,
  mit **Automatisch** nur, wenn er sich in einem Schritt mehr als einen halben
  Radius bewegt. Standardmäßig aus.
- **Darf schlafen** (standardmäßig an): Ausgeschaltet geht dieser Körper nie in
  Ruhe, auch wenn er stillsteht (nützlich, wenn ein Skript ihn bewegt, ohne ihn
  anzustoßen).
- Ein RigidBody mit Ebene, CCD oder ohne Schlafen wird in einem neuen Format
  gespeichert, das frühere Engine-Versionen nicht lesen; einer, der nichts
  davon nutzt, wird wie bisher gespeichert.
- **Aus Skripten** (Dienste v29): `raycastCapas(...)` funktioniert wie
  `raycast`, trifft aber nur die Ebenen einer Maske (`mascaraDeCapa("Enemigos") |
  mascaraDeCapa("Paredes")`); `cuerpoDormido(objeto)` und
  `despertarCuerpo(objeto)` lesen und beenden den Ruhezustand; das Ereignis
  **PasoFijo** (`alPasoFijo` in C++, `Eventos.alPasoFijo` in Java/Kotlin) läuft
  bei jedem Physik-Teilschritt, für Kräfte, die nicht von den Bildern pro
  Sekunde abhängen sollen; `calidadPerfil()` und `calidadFijarPerfil("bajo")`
  ändern das Qualitätsprofil für die laufende Partie (nicht im Projekt
  gespeichert).
- Während das Gizmo bedient wird, ist `stepSimulation` pausiert (die
  Schwerkraft könnte das Objekt „wegschleudern“); nach dem Loslassen geht die
  Simulation weiter.
- Eigenes Physik-Gizmo für den aktiven Collider.

---

## 8. Audio

- Audiodateien werden **über den Pfad** referenziert: Es gibt weder Katalog
  noch reservierten Ordner. Die Datei kann in jedem Ordner innerhalb von
  `src<projekt>/` liegen (wav/ogg/mp3/flac).
- Fügen Sie einem Objekt `AudioSource` hinzu und **ziehen Sie die Audiodatei**
  aus dem Datei-Explorer auf das Panel der Komponente, wie bei Skripten. Das
  Panel zeigt den zugewiesenen Pfad; ist die gezogene Datei kein Audioformat,
  meldet die Engine das im Log und weist sie nicht zu.
- Stellen Sie Lautstärke, Schleife, „automatische Wiedergabe“ und **Räumlich
  (3D)** ein: Aktiviert klingt der Ton von der Position des Objekts und wird mit
  der Entfernung zur aktiven Kamera leiser; deaktiviert klingt er global (2D),
  überall in der Szene gleich. Im Debug- und Spielmodus spielt die
  `AudioEngine` die Datei in ihrem Audio-Thread ab.
- Der Pfad wird in der Szene **relativ** zu `src<projekt>/` gespeichert: Beim
  Verschieben oder Umbenennen des ganzen Projekts funktioniert die Szene weiter.
  Im exportierten Spiel wird er relativ zum Spielordner aufgelöst (dorthin wird
  das ganze `src<projekt>/` kopiert).
- Existiert die Datei nicht, warnt die Engine im Log und spielt nichts ab: Die
  Komponente bleibt stumm.

### 8.1 Musik: Titelliste

- Fügen Sie einem Objekt `Musica` hinzu und **ziehen Sie die Musikdateien** auf
  das Panel: Jede wird der **geordneten Liste** der Titel der Komponente
  hinzugefügt. Die Datei kann in jedem Ordner innerhalb von `src<projekt>/`
  liegen, wie die Soundeffekte.
- Die Reihenfolge der Liste ist die Abspielreihenfolge: `^` und `v` verschieben
  einen Titel und `x` entfernt ihn.
- Stellen Sie **Lautstärke**, **Überblendung (s)** (wie lange der Übergang
  zwischen zwei Titeln dauert), **Liste wiederholen** (nach dem letzten geht es
  zum ersten zurück) und **Beim Aktivieren abspielen** ein.
- Im Debug- und Spielmodus spielt die Engine den ersten Titel und geht, wenn er
  endet, mit einer Überblendung zum nächsten über. Die Schaltfläche
  **Abspielen** im Inspektor startet die Liste jederzeit; **Stoppen** hält sie
  mit derselben Überblendung an.
- Die Liste wird in der Szene **relativ** zu `src<projekt>/` gespeichert, wie
  der Pfad der `AudioSource`: Beim Verschieben oder Umbenennen des ganzen
  Projekts funktioniert sie weiter, und im exportierten Spiel wird sie relativ
  zum Spielordner aufgelöst.

---

## 9. Spieloberflächen (HUD)

Dieser Abschnitt beschreibt die **Web**-Oberfläche (eine `.html`-Seite im
Spiel). Die **native** Oberfläche, die die Engine ohne Browser dazwischen
zeichnet, steht in Abschnitt 21.

- Fügen Sie einem GameObject `InterfaceComponent` hinzu und ziehen Sie eine
  `.html`-Datei auf das Feld im Inspektor. Die `.html` verweist über relative
  Pfade auf ihr CSS und ihr JS, wie jedes andere Asset des Projekts.
- Im Inspektor lassen sich einstellen: **Aktiv** (ob die Oberfläche ins HUD
  kommt), **Anker** (neun Positionen relativ zum Spielbereich), **Versatz** vom
  Anker, **Automatische Größe** (die das CSS der `.html` festlegt) oder eine
  feste **Größe**, und **Z** (Stapelreihenfolge mehrerer Oberflächen).
- Die Szene sammelt die aktiven Oberflächen und sortiert sie nach z für das
  Overlay des Spiels vor der Hauptkamera. Das Overlay ist im exportierten Spiel
  zu sehen und im Editor während des Spielmodus (Play).
- **Platzierung**: Der **Anker** wählt Ecke, Rand oder Mitte des Bildschirms,
  an der die Ansicht anliegt, und der **Versatz** verschiebt sie von dort in
  Pixeln (x nach rechts, y nach unten). Mit **Automatischer Größe** füllt die
  Ansicht den ganzen Bildschirm, und der Anker ändert nichts.
- **Eingabe im Spiel**: Die Maus (Bewegung, Tasten und Rad) erreicht die
  Oberfläche mit dem höchsten z unter dem Cursor, in Seitenkoordinaten, und
  diese Oberfläche erhält den Tastaturfokus. Im Editor erhält die Oberfläche
  keine Eingabe, wenn die Maus über einem Panel ist.
- Das andockbare Fenster **Oberflächenansicht** zeigt die Webansicht der
  Oberfläche des ausgewählten Objekts (Editorvorschau): Maus und Rad
  funktionieren auf der Vorschau, und der Fokus folgt der Maus. Außerhalb des
  Spielmodus erhält die Vorschau den Zustand, den die Skripte setzen. Ohne
  echtes Web-Backend meldet das Fenster, dass keine Textur vorhanden ist.
- **Neuladen im laufenden Betrieb**: Wird die `.html` in einem externen Editor
  gespeichert, lädt sich die Ansicht im nächsten Frame von selbst neu (über
  `mtime`), ohne die Komponente anzufassen.
- Die Web-Engine ist CEF (Chromium): Sie wird mit `-DFUNSHI_CEF=ON` kompiliert
  (benötigt `-DFUNSHI_WEBUI=ON`, das standardmäßig aktiv ist). Ohne CEF läuft
  die Engine mit Ansichten ohne Textur weiter (Null-Backend): Der Zyklus und die
  Skripte funktionieren gleich, nur wird nichts gezeichnet.
- Ein Skript kann eine Oberfläche steuern: Deklarieren Sie ein Feld
  `InterfaceComponent*` mit `REFLECT_COMPONENTE(campo, "InterfaceComponent")` und
  **ziehen Sie die Oberfläche** aus ihrem Inspektor auf das Feld (wie bei einem
  Objekt); im Inspektor der Oberfläche gibt es eine Schaltfläche, die als
  Ausgangspunkt des Ziehens dient. Im Skript ändert man mit dem Handle des
  Felds oder `servicios->interfazDeObjeto("nombre")` die Sichtbarkeit, setzt den
  Zustand, den die Seite erhält (`interfazEstablecerEstado` /
  `interfazEstablecerValor`), und liest die Ausgabe, die die Seite zurückgibt
  (`interfazValor`). Siehe die Diensttabelle in Abschnitt 13.4.

---

## 10. Kameras

- `CameraComponent` mit **Live-Vorschauen** (Rendern in ein FBO); alle Details
  in [CAMARAS_VISTAS_PREVIAS.de.md](CAMARAS_VISTAS_PREVIAS.de.md).
- „Verwenden“ im Kamera-Panel markiert sie als aktiv; die ID wird in der
  Projektkonfiguration (`ConfiguracionProyecto.json`) gespeichert, mit einem
  automatischen Standard, falls die ID beim Laden nicht mehr existiert.

---

## 11. Szenen speichern und öffnen

Gespeichert wird über die Menüleiste der Szene. Szenen sind binär
(`Memory/Binarios/Scene`), serialisiert in Preorder mit den Markierungen
`=>`/`<=`, die die vollständige Hierarchie (Eltern und Kinder) rekursiv
wiederherstellen. Beim Start lädt der Editor die Szene des Projekts.

Jede Szene hat ein automatisches Wurzelobjekt namens **„Scene“** (Typ
`ObjetoEscena`, ohne Geometrie), das alle Entitäten (Objekte, Lichter, Kameras)
als Kinder zusammenfasst. Objekte, die ohne ausdrückliches Elternobjekt erstellt
werden, hängen an dieser Wurzel. Die Wurzel erscheint nicht in der flachen
Liste des Inspektors, strukturiert aber die Hierarchie und wird serialisiert (id 0).

> Szenen sind noch nicht versioniert (in der Roadmap vorgesehen); ändert sich
> das Binärformat einer Komponente, können alte Szenen abgeschnittene Felder
> sicher lesen (die Leser begrenzen mit `std::min`), der lange Wert geht aber
> verloren.

### Das Projekt in git speichern

**Datei > Projekt-Git** speichert Versionen des Projekts mit dem git des Systems und lädt es auf GitHub hoch. Ist git nicht installiert, sagt das Fenster das (Installation über git-scm.com).

- **Git für das Projekt einschalten** legt das Repository im Projektordner an (Branch `main`), mit einer `.gitignore`, die die Sitzungsdateien des Editors auslässt (`Memory/Diagnosticos`, `Memory/papelera`, `imgui.ini`, den Rückgängig-Verlauf und Screenshots), und einer `.gitattributes`, die Szenen und Bilder als binär markiert. Szenen (`Memory/Binarios`), Skripte und Assets kommen ins Repository.
- Beim ersten Mal werden **Name und E-Mail** zum Signieren der Speicherstände abgefragt; sie werden nur in diesem Projekt gespeichert.
- **Version speichern** speichert Szene und Projekt (wie Strg+S) und danach alle Änderungen mit der eingegebenen Nachricht in git.
- **Mit GitHub verbinden**: Mit angemeldeter [GitHub CLI](https://cli.github.com) (`gh`) legt **Repository auf GitHub anlegen** es mit dem Projektnamen an (standardmäßig privat), verbindet es und lädt alles hoch. Ohne `gh` legst du im Web ein leeres Repository an und fügst seine Adresse ein (`https://github.com/user/spiel.git` oder `git@github.com:user/spiel.git`).
- **Hochladen** und **Änderungen holen** verwenden deine üblichen git-Zugangsdaten (den Credential-Helper des Systems oder SSH-Schlüssel): Die Engine speichert keine Passwörter und lehnt eine Adresse mit Benutzer und Passwort ab. Holen nimmt nur Änderungen an, die sich nicht mit deinen vermischen; danach das Projekt erneut öffnen.
- Während das Spiel im Editor läuft, wird nichts gespeichert oder geholt.

Projekte mit vielen großen Assets wachsen in git schnell; dafür empfiehlt sich [Git LFS](https://git-lfs.com).

### 10.1 Spiel exportieren (eigenständige Distribution)

Menü **Datei > Spiel exportieren** (obere Leiste des Editors). Es öffnet einen
modalen Dialog zum Konfigurieren des Exports. Der Dialog zeigt, aus welchem
Projekt exportiert wird (dem in diesem Moment aktiven Projekt):

| Feld | Beschreibung |
|---|---|
| **Name der ausführbaren Datei** | Name der fertigen Binärdatei (ohne Endung). |
| **Name des exportierten Projekts** | Name des Ordners unter `FunshiEngine-DATA/Exportaciones/`. |
| **Zielplattform** | Was der Rechner unterstützt: unter Windows **Windows (nativ)** (es entsteht eine `.exe` mit ihren DLLs daneben); unter Linux **Linux (nativ)** oder **Windows (MinGW-Cross-Kompilierung)** (falls die Cross-Toolchain installiert ist). |

Beim Klick auf **Exportieren** führt die Engine Folgendes aus:

1. Sie erzeugt ein temporäres CMake-Projekt mit `BUILD_RUNTIME=ON`: nur die
   Engine-Bibliothek (ohne Editor-Executable und ohne Tests) und ein Export mit
   Unterstützung für Java-Skripte über JNI (`FUNSHI_JAVA=ON`; die `.java`-Skripte
   des Projekts reisen mit und werden zur Laufzeit ausgeführt).
2. Sie kompiliert die Bibliothek und die ausführbare Datei des Spiels. Die
   Binärdatei nutzt einen eigenen Einstiegspunkt (`main_juego.cpp`), der KEINEN
   Editor-Code enthält (GUIManager, MenuGUI, Panels): nur die Laufzeit des
   Spiels (Szene, Physik, Skripte, Rendering, Eingabe). Beim Start liest sie
   `JuegoExportado.json` neben sich und geht direkt in den Spielmodus.
3. Sie packt alles in `FunshiEngine-DATA/Exportaciones/<name>/` mit
   **vereinfachter** Struktur (ohne die Hierarchie des Editors nachzubilden):
   - Ausführbare Datei (`<name>.exe` unter Windows, `<name>` unter Linux).
   - `Assets/` direkt in der Wurzel (Modelle, Texturen usw.).
   - `scenes/` mit der Szene des Projekts (`Scene.db` und `SceneDir/`).
   - `scripts/` mit den Quellen des Benutzers (C++ und Java).
   - `cache/` mit kompilierten Skript-Binärdateien (falls vorhanden).
   - `include/` mit den Engine-Headern, um Skripte zur Laufzeit zu kompilieren.
   - `lib/` mit den System-`.so`-Dateien unter Linux; unter Windows liegen die
     DLLs neben der `.exe`.
   - `JuegoExportado.json` (Metadaten des Projekts).

> Das exportierte Spiel **bringt die DLLs mit, von denen es abhängt**: Der
> Exporter liest sie aus der Importtabelle der Binärdatei (und aus denen, die
> diese wiederum importieren) und kopiert sie aus dem Ordner der Toolchain (die
> C++-Laufzeit und die Bibliotheken, gegen die die Engine gelinkt ist). So
> startet das Spiel auf einem anderen Rechner, ohne etwas zu installieren.
   
   Dateien des Editors werden **NICHT** aufgenommen:
   `ConfiguracionProyecto.json`, `imgui.ini` und die Struktur
   `FunshiEngine-DATA/Proyects/`.

Der Dialog zeigt einen **unbestimmten Fortschrittsindikator** (einen
symbolischen Fortschrittsbalken), während die Kompilierung läuft; der Vorgang
blockiert den Editor nicht. Solange der Export läuft, **lässt sich der Dialog
nicht schließen** (weder mit dem X noch mit Schließen); am Ende bleibt er offen
und zeigt das Ergebnis, bis der Benutzer ihn schließt.

**Was in jedem Moment zu sehen ist:**

- **Einstellungen**: das Formular und, falls der vorherige Versuch nicht bis zum
  Export kam, der Grund in Rot (zum Beispiel, dass kein Projekt da ist oder sein
  Ordner nicht existiert).
- **Exportieren**: der Indikator, der Fortschrittsbalken, die laufende Phase
  (kompilieren, packen...) und die letzte Zeile des Protokolls.
- **Ergebnis**: die Abschlussmeldung des Exports (der Ordner, in den gepackt
  wurde, oder der Grund des Fehlers), mit den Schaltflächen **Schließen** und
  **Erneut exportieren** (letztere kehrt mit denselben Einstellungen zum
  Formular zurück).

> Zeigt der Dialog „Projekt: (keines)“, gibt es kein aktives Projekt, aus dem
> exportiert werden kann: Wählen oder öffnen Sie vor dem Export ein Projekt.

**Protokoll des Exports:** Jeder Export hinterlässt eine eigene Logdatei im
Ordner `logs/` der Engine
(`FunshiEngine-DATA/logs/Exportacion_<JJJJMMTT_HHMMSS>.log`, Zeitstempel in
UTC). Dort steht **alles, was während der Kompilierung im Terminal ausgegeben
wurde** (das Configure von CMake, der Fortschritt der Kompilierung, Warnungen
von Compiler und Linker), zusammen mit dem Protokoll des Exports. Die
Abschlussmeldung des Dialogs nennt den genauen Pfad der Datei, und die Phasen
werden nacheinander angehängt (das Configure löscht nicht, was die Kompilierung
geschrieben hat). Hier sollte man nachsehen, wenn der Export fehlschlägt oder
der Compiler etwas meldet.

> Die Kompilierung findet in einem eigenen Verzeichnis im temporären Ordner des
> Systems statt: Zwei gleichzeitige Exporte kommen sich nicht in die Quere
> (jeder kompiliert in seinem), und dort bleiben keine Reste fehlgeschlagener
> Exporte zurück.

> Die C++-Skripte des Projekts reisen als Quellen mit und werden beim **ersten
> Start** des Spiels auf dem ausführenden Rechner kompiliert: Dort wird ein
> C++-Compiler benötigt (`g++`/`cl` im PATH oder die Variable `FUNSHI_CXX`).
> Spätere Starts verwenden das bereits kompilierte Artefakt.

**Voraussetzungen für die Windows-Cross-Kompilierung:** MinGW-Toolchain
(`x86_64-w64-mingw32-g++`, `x86_64-w64-mingw32-gcc`, `windres`) und die
Abhängigkeiten der Engine, gebaut für MinGW (GLFW, Bullet, Assimp).

**Das exportierte Spiel starten:**
```bash
# Linux
./FunshiEngine-DATA/Exportaciones/MiJuego/MiJuego

# Windows
FunshiEngine-DATA\Exportaciones\MiJuego\MiJuego.exe
```

> Die exportierte Binärdatei startet direkt im Spielmodus (Doppelklick, ohne
> Argumente). Sie ist eine eigenständige ausführbare Datei, **nicht der
> Editor**: Sie akzeptiert kein `--proyecto` und hat nicht die Struktur des
> Editors.

---

## 12. Darstellung und Einstellungen des Editors

Die Ansicht **Optionen** des Startmenüs hat oben die Box **Allgemein** mit der
Sprache (Español, English, Português, Русский, Deutsch oder 日本語; ändert die
Texte sofort und bleibt beim nächsten Öffnen des Editors erhalten) und darunter
fünf Reiter: Audio, Darstellung, Steuerung, Tastenkürzel und Projekte. Jeder
Reiter ist eine Box:

- **Audio:** *Gesamtlautstärke* (0.0 stumm, 1.0 maximal): wirkt auf alle
  Soundeffekte der Szene (`AudioSource`). Gilt sofort und bleibt nach dem
  Schließen des Editors erhalten.
- **Darstellung:**
  - *Helles Oberflächendesign* — startet **dunkel**.
  - *Schwarzweißmodus (Oberfläche und Viewport)* — entsättigt die gesamte
    Oberfläche und setzt Hintergrund des Viewports und Rasterfarbe auf **Weiß
    beim hellen Design oder Schwarz beim dunklen**: In diesem Modus werden die
    gewählten Hintergrund- und Rasterfarben ignoriert, und bei weißem
    Hintergrund wird das Raster schwarz (und umgekehrt), damit es immer
    sichtbar ist.
  - *Akzentfarbe der Oberfläche* — nur RGB: Die Transparenz jedes Elements
    bestimmt das Design, nicht die gewählte Farbe.
  - *Farbe des oberen Himmels* — Farbe des Verlaufs im oberen Bereich des
    Viewports (standardmäßig dunkelgrau).
  - *Farbe des unteren Himmels* — Farbe des Verlaufs im unteren Bereich des
    Viewports (standardmäßig dunkelgrau).
  - *Ausblendradius* (20 bis 600 Einheiten): Radius des Horizontkreises des
    Bodens; das Raster wird bis dorthin gezeichnet und blendet zum Rand hin aus.
  - *Darstellung zurücksetzen* — setzt das ganze Profil auf die Werkswerte
    zurück (dunkles Design, kein Schwarzweißmodus, blauer Akzent, dunkelgrauer
    Himmel).
  - *Oberflächenskalierung* — *Automatisch* (Standard) übernimmt die
    Skalierung, die das System für den Monitor des Fensters meldet; sie lässt
    sich auch von 75 % bis 200 % festlegen. Sie vergrößert oder verkleinert
    Schrift, Abstände, Schaltflächen und Panels gemeinsam, damit die Oberfläche
    auf Bildschirmen mit hoher Pixeldichte nicht gequetscht und auf kleinen
    nicht riesig wirkt. Sie gilt sofort, folgt dem Monitor, wenn das Fenster auf
    einen anderen verschoben wird, und bleibt beim nächsten Öffnen des Editors
    erhalten. Das allgemeine Zurücksetzen stellt sie wieder auf *Automatisch*.
- **Steuerung:** *Kameraempfindlichkeit*
  (Mouse-Look, 0.02 bis 5.0) und *Bewegungsempfindlichkeit*
  (Geschwindigkeit von `WASD`, 0.1 bis 5.0).

Außerdem gibt es eine Schaltfläche **Einstellungen zurücksetzen** (unten neben
**Zurück**, außerhalb der Registerkarten), die **alle** Einstellungen auf die
Standardwerte zurücksetzt und dabei den Projektnamen behält. Vor dem
Zurücksetzen fragt sie nach einer Bestätigung.

*Ausblendradius* ist der Radius des Horizontkreises des Bodens in
Welteinheiten: Das Raster wird bis dorthin gezeichnet und blendet zum Rand hin
aus, und die Achsenführung verblasst am selben Kreis. Mit einem kleinen Radius
reicht der Boden weniger weit und es werden weniger Linien gezeichnet
(flüssiger); mit einem großen reicht er weiter und kostet mehr. Das Raster wird
nur neu aufgebaut, wenn sich etwas ändert, das es betrifft (Kamera, Radius oder
Farbe): Bei ruhender Kamera kostet das Bearbeiten der Szene keine neue
Geometrie, trotzdem sollte man den nötigen Radius nicht überschreiten. Der
vollständig deckende Abschnitt ist immer derselbe Anteil des Radius (40 von
150), daher wächst der Verlauf beim Vergrößern mit, statt sich zu dehnen. Der
Standardwert ist 150, und *Darstellung zurücksetzen* stellt ihn wieder her.

Der Editor verwendet die Schrift **Noto Sans** (mit Noto Sans JP für
Japanisch), daher erscheinen Texte mit Akzenten, Kyrillisch oder Kana/Kanji ohne
leere Kästchen. Fehlt der Ordner `Fuentes/` in der Installation, startet der
Editor trotzdem mit der eingebauten Schrift von Dear ImGui.

Änderungen gelten **sofort**, ohne Neustart: Der Akzent erreicht **alle** Rollen
der Oberfläche (Schaltflächen, Dock-Registerkarten, Eingabefelder,
Schieberegler, Kontrollkästchen, Links, Rahmen, Trennlinien und Tabellen), und
die bläulichen Werksgrautöne werden zu neutralem Grau, sodass beim
Farbwechsel keine Reste des klassischen Blaus bleiben.

- Der **Himmel** wird als Verlauf zwischen *Farbe des oberen Himmels* und
  *Farbe des unteren Himmels* gerendert. Beide Farben werden genau so
  gespeichert, wie der Benutzer sie wählt —ein heller Himmel ist eine gültige
  Wahl—, und der Verlauf mischt sie. Im Schwarzweißmodus werden beide Teile auf
  Weiß (helles Design) oder Schwarz (dunkles Design) gesetzt. Der Verlauf wird
  als erster Durchgang des Viewports gezeichnet, mit aktivem Tiefentest, aber
  ohne in ihn zu schreiben, sodass er hinter dem Raster und den Objekten
  bleibt. Hat ein Objekt eine sichtbare **Skybox**-Komponente mit allen sechs
  zugewiesenen Seiten, ersetzt ihre Cubemap den Verlauf (siehe „Skybox (Cubemap
  mit sechs Seiten)“ in Abschnitt 4).

- Die Himmelsfarbe hängt davon ab, **wohin die Kamera schaut**, nicht von der
  Position des Pixels auf dem Bildschirm: Der Shader projiziert jedes Pixel auf
  die ferne Ebene zurück und nutzt die vertikale Komponente dieses Sichtstrahls.
  Deshalb bewegt sich der Himmel mit der Kamera, statt wie ein
  Desktop-Hintergrund am Bildschirm zu kleben. In der Praxis:

  - Mit Blick zum **Zenit** sieht man die obere Farbe, mit Blick zum **Boden**
    die untere.
  - Am **Horizont** liegt das Mischband, und die reinen Farben erscheinen etwa
    20 Grad darüber und darunter.
  - Die Kamera von einer Seite zur anderen **drehen** durchläuft den Verlauf
    genauso wie nach oben oder unten schauen; **Bewegen** (Translation) ändert
    ihn nicht, weil die Blickrichtung gleich bleibt.

- Speicherung: **Darstellung**, Sprache und die beiden Empfindlichkeiten werden
  in der allgemeinen Konfiguration im Datenstamm der Engine gespeichert
  (`FunshiEngine-DATA/Configuraciones/Configuracion.json` —neben der
  Binärdatei, wenn die Engine dort schreiben darf, sonst im Datenordner des
  Benutzers (siehe „Wo die Daten liegen“ in Abschnitt 2)—). Das **Gizmo**
  (Operation und Koordinatensystem), das **Kamerafenster**, die **Sichtbarkeit
  der Fenster** und die **aktive Kamera** werden pro Projekt gespeichert, in
  `Proyects/<projekt>/Memory/ConfiguracionProyecto.json`. Das Schreiben ist
  **atomar** (temporäre Datei + Umbenennen: Ein Stromausfall hinterlässt kein
  abgeschnittenes JSON), und die allgemeine Konfiguration wird **verzögert**
  gespeichert: Während Sie Optionen live ändern, wird höchstens alle 250 ms
  geschrieben, und immer beim Beenden oder mit Strg+S. Fehlende oder beschädigte
  Dateien werden toleriert.

---

## 13. Skripte: Konzepte und Lebenszyklus

Das Verhalten des Spiels wird als **dynamische Skripte** geschrieben:
`.cpp`- oder `.java`-Dateien im Projekt, die der Editor im laufenden Betrieb
kompiliert und im Debug- und Spielmodus ausführt.

- Sie werden im Browser angelegt: Rechtsklick auf den aktuellen Ordner > „Neues
  Skript“ und im sich öffnenden Dialog **C++ (`.cpp`)** oder **Java (`.java`)**
  wählen (Letzteres ist verfügbar, wenn die Engine mit JNI-Unterstützung gebaut
  wurde).
- **Der Dateiname muss `<ClassName>.cpp` lauten** (Klasse == Dateiname). Das
  Backend kompiliert die Klasse als `FUNSHI_<ClassName>` über
  `-DFUNSHI_NOMBRE_CLASE=<ClassName>`.
- Lebenszyklus in C++ (`IScriptBehaviour`): `onStart(owner)` beim Eintritt in
  den Debug- oder Spielmodus, `onUpdate(owner, deltaTime)` in jedem
  Simulationsframe und das optionale `onStop(owner)` am Ende.
- **SerializeField:** Felder, die mit den `REFLECT_*`-Makros deklariert werden,
  sind im Inspektor bearbeitbar, werden mit der Szene gespeichert und überleben
  das Hot Reload (sie werden über den Feldnamen neu injiziert).
- Ein GameObject kann mehrere **Script**-Komponenten haben. Jede Komponente
  behält ihre eigene Quelle, ihre reflektierten Felder und ihren Zustand; alle
  werden im Inspektor angezeigt und nehmen getrennt am Lebenszyklus der
  Simulation teil.
- Über das Kontextmenü im Kopf jeder Script-Komponente lässt sich ihr Name
  ändern; er wird gespeichert und ordnet die Panels, ohne den Klassennamen der
  Quelldatei zu ändern. SerializeField-Felder erscheinen im selben Panel unter
  der Quelle, und ihre Namen und Typen bleiben auch nach dem Neuladen der Szene
  verfügbar.
- Drehwinkel verwenden in der Skript-API Bogenmaß, auch wenn die Komponente
  `Transform` sie intern in Grad speichert.
- Hot Reload anhand der mtime der Quelle: Während der Simulation kompiliert das
  Speichern der `.cpp`/`.java` das Verhalten neu und lädt es unter Beibehaltung
  der Werte neu.
- Der Tab **Protokoll** der **Konsole** zeigt die Toolchain (C++-Compiler, javac,
  libjvm, Cache) und das Kompilier-/Ladeergebnis jedes Skripts der Szene.
- Lade- und Kompilierfehler werden im Tab **Protokoll** der **Konsole** und im Log der
  Engine gemeldet (`logs/FunshiEngineGL_*.log` im Datenordner, Abschnitt 2);
  das Panel der Komponente wiederholt sie nicht: Es behält die zugewiesene
  Quelle und ihre SerializeField-Felder.

### Aufgaben im Hintergrund

Eine lange Berechnung (einen Weg suchen, eine Karte erzeugen, eine große Datei
lesen) muss das Spiel nicht blockieren. Das Skript schickt sie in einen
anderen Thread und bekommt das Ergebnis im Hauptthread zurück:

```cpp
enSegundoPlano([this] { ruta = buscarCamino(destino); },  // anderer Thread
               [this] { seguir(ruta); });                  // Hauptthread
despues(2.0f, [this] { abrirPuerta(); });   // nach 2 s Spielzeit (Pause zählt nicht)
```

- In der Arbeit werden `api` und `servicios` nicht benutzt: außerhalb des
  Hauptthreads tun sie nichts und schreiben eine Warnung ins Log. Erst die
  Daten lesen, dann rechnen und das Ergebnis in der zweiten Funktion anwenden.
- `enHiloPrincipal(f)` führt `f` vor dem nächsten `onUpdate` aus und darf aus
  einer Hintergrundarbeit aufgerufen werden. `cancelarTarea(id)` bricht ab;
  in einer langen Arbeit sagt `tareaCancelada()`, ob man aufhören sollte.
  `esHiloPrincipal()` sagt, in welchem Thread man ist.
- Alles Angeforderte gehört dem Skript: Es wird automatisch abgebrochen, wenn
  das Skript stoppt, neu geladen wird oder die Szene wechselt.
- Java: `Nativo.tareaEnSegundoPlano(trabajo, alTerminar)`,
  `Nativo.tareaDespues(segundos, f)` usw. Kotlin: `Tareas.enSegundoPlano({ ... }) { r -> ... }`.
  Rust: `ctx.tareas().en_segundo_plano(...)`.

### Netzwerkspiele

Ein Spieler eröffnet die Partie (Server), die anderen verbinden sich.
Nachrichten haben einen Typ (einen Namen) und Daten, die mit
`EscritorMensaje` gebaut werden; gelesen werden sie mit `LectorMensaje` in
derselben Reihenfolge.

```cpp
void onStart(GameObject*) override {
    red().alConectarJugador([](int jugador) { /* jemand ist beigetreten */ });
    red().alRecibir("disparo", [this](int jugador, MotorScript::LectorMensaje& m) {
        float x = m.real();
        float z = m.real();
        disparar(jugador, x, z);
    });
    red().iniciarServidor(7777);              // oder red().conectar("192.168.0.10", 7777)
}
// ...
red().enviarATodos("disparo",
                   MotorScript::EscritorMensaje().real(x).real(z),
                   MotorScript::CanalRed::EnOrden);
```

- `iniciarServidor(puerto, maxJugadores, clave, idJuego, dedicado)`: Mit
  `clave` kommt nur herein, wer sie kennt; eine `idJuego` ungleich 0 hält
  andere Spiele draußen; mit `dedicado` spielt der Server nicht mit.
  `conectar(direccion, puerto, clave, datosEntrada)` nimmt eine IP oder einen
  Hostnamen; `datosEntrada` erreicht den Server, der in `alPedirEntrada`
  entscheidet. `desconectar()` schließt.
- Kanäle: `NoConfiable` (kann verloren gehen; für oft gesendete Positionen,
  bis 1100 Bytes), `Confiable` (kommt immer an) und `EnOrden` (kommt immer
  an, in Reihenfolge).
- `enviar(jugador, ...)` sendet an einen Spieler; `enviarATodos` sendet vom
  Server an alle oder vom Client an den Server. Der Server ist Spieler 0.
- Benachrichtigungen: `alConectarJugador`, `alDesconectarJugador(jugador,
  motivo)`, `alConectarse`, `alFallarConexion(motivo)`,
  `alPerderConexion(motivo)`, `alPedirEntrada(jugador, texto)` und
  `alEscenaListaEnTodos(escena)`. Jede gibt eine id für `quitarOyente` zurück.
  Die Listener gehören dem Skript und werden entfernt, wenn es stoppt oder neu
  geladen wird.
- Die Partie läuft über Szenenwechsel und Pausen hinweg weiter (Nachrichten,
  die in der Pause ankommen, warten, bis das Spiel weiterläuft). Sie wird
  geschlossen, wenn das Spiel stoppt.
- `miId()`, `jugadores()`, `ping(jugador)`, `perdida(jugador)` und
  `ultimoMotivo()` liefern den Zustand der Partie.
- Die bisherigen Netzwerkfunktionen der Tabelle `servicios`
  (`redIniciarHost`, `redConectar`, `redEnviar`, `redRecibir`...)
  funktionieren weiterhin.
- Java und Kotlin benutzen die Klasse `Red`: `Red.iniciarServidor(7777)`,
  `Red.alRecibir("disparo", (jugador, m) -> { float x = m.real(); })`.
  Rust: `ctx.red()` mit `Escritor` und `Lector`.
- Übertragen werden Nachrichten: Jedes Skript entscheidet, welche Objekte es
  damit aktualisiert. Objekte werden nicht automatisch von einem Rechner auf
  einen anderen kopiert.

### Szenen und Spieldaten

Ein Projekt kann mehrere Szenen haben. Aus Skripten:

```cpp
escenas().cargar("Nivel 2");      // nach Name oder id, am Ende des Frames
escenas().cargarIndice(1);        // nach Position in der Projektliste
escenas().recargar();             // dieselbe Szene von vorn

escenas().alCargarEscena([this](const std::string& escena, const std::string& anterior) {
    // die neue Szene ist offen und alle ihre Skripte liefen durch onStart
});
escenas().alDescargarEscena([this](const std::string& escena, const std::string& siguiente) {
    partida().fijar("vidas", vidas);  // bevor die Skripte stoppen
});
```

- Nur die erste Wechselanfrage pro Frame zählt. `actual()`, `actualId()`,
  `actualIndice()`, `cantidad()`, `nombre(i)` und `existe(nombre)` liefern die
  Szenenliste. Beim Start von Play kommt `alCargarEscena` mit leerem
  `anterior`.
- Die Hintergrundmusik läuft beim Szenenwechsel weiter, wenn die neue Szene
  keine eigene mitbringt. Hat sie eine eigene Musik-Komponente, spielt diese.
- **Spieldaten:** `partida()` speichert benannte Werte (Zahl, Text, Ja/Nein
  oder JSON), die von einer Szene zur nächsten mitgehen und das Neuladen von
  Skripten überstehen. Sie werden gelöscht, wenn das Spiel stoppt.

```cpp
partida().fijar("vidas", 3);
partida().fijarJson("inventario", R"({"llaves":2})");
int vidas = static_cast<int>(partida().numero("vidas", 3));
partida().guardar("partidas/ranura1.json");   // relativ zum Spielordner
partida().cargar("partidas/ranura1.json");    // bei Fehler ändert sich nichts
```

- **Im Netzwerk:** Der Server ruft `red().cambiarEscenaParaTodos("Nivel 2")`
  auf. Alle laden die Szene, und wenn alle bereit sind, erhält der Server
  `alEscenaListaEnTodos`. Während eine Szene lädt, warten eingehende
  Nachrichten auf die Skripte der neuen Szene und gehen so nicht verloren.
  Wer spät beitritt, landet direkt in der Szene der Partie.
- Java: Klassen `Escena` und `Partida` (`Escena.alCargar((escena, anterior) -> { })`,
  `Partida.fijar("vidas", 3)`). Kotlin: `Escenas.alCargarEscena { escena, anterior -> }`
  und `Partida`. Rust: `ctx.escenas().al_cargar_escena(...)` und `ctx.partida()`.

---

## 14. C++-Skripte: vollständige Referenz

### 13.1 Vorlage (identisch mit der, die der Editor erzeugt)

```cpp
#include "Behaviour/IScriptBehaviour.h"

// El archivo debe llamarse <ClassName>.cpp. La macro FUNSHI_NOMBRE_CLASE
// se define en compilacion con el nombre real de tu clase.
class FUNSHI_NOMBRE_CLASE : public IScriptBehaviour {
public:
    // Campos SerializeField editables en el inspector:
    float velocidad = 5.0f;

    REFLECT_INICIO(FUNSHI_NOMBRE_CLASE)
        REFLECT_CAMPO(velocidad)
    REFLECT_FIN

    void onStart(GameObject* owner) override {
        (void)owner;
    }

    void onUpdate(GameObject* owner, float deltaTime) override {
        (void)owner; (void)deltaTime;
    }

    void onStop(GameObject* owner) override {
        (void)owner;
    }

    std::vector<::ReflejoScripts::DefCampo>
    camposReflejados() const override { return reflexion(); }
};

// Export requerida por el backend del motor; NO renombrar. Va FUERA de la
// clase, al final del archivo.
// En Windows/MSVC la fabrica tiene que viajar marcada con
// FUNSHI_COMPORTAMIENTO_EXPORT: sin ese atributo la .dll compila pero no
// exporta el simbolo y el motor no la encuentra (GetProcAddress). En
// MinGW/Linux/macOS el macro queda vacio (ahi se exporta todo solo).
extern "C" FUNSHI_COMPORTAMIENTO_EXPORT IScriptBehaviour* FUNSHI_CREAR_COMPORTAMIENTO(
    const MotorScript::ApiScriptGameObject* api) {
    (void)api;
    return new FUNSHI_NOMBRE_CLASE();
}
```

### 13.2 SerializeField-Felder (REFLECT_*-Makros)

Sie werden zwischen `REFLECT_INICIO(<Klasse>)` und `REFLECT_FIN` deklariert
(sie können im Bereich `public` oder `private` stehen; das Makro öffnet
`public`). Unterstützte Typen:

| Makro | Feldtyp | Beispiel |
|---|---|---|
| `REFLECT_CAMPO(nombre)` | `int`, `float`, `double`, `bool`, `std::string`, `vec3` | `int vidas = 3;` |
| `REFLECT_CAMPO(objetivo)` | `GameObject*` | Referenz, die durch Ziehen eines Objekts aus der Hierarchie zugewiesen wird |
| `REFLECT_COMPONENTE(hud, "InterfaceComponent")` | `T*` einer Komponente | Referenz auf eine Komponente eines anderen Objekts; wird durch Ziehen der Komponente aus ihrem Inspektor zugewiesen. Der Typ wird als Text geschrieben (`"InterfaceComponent"` für die Weboberfläche oder `"Canvas"` für die native) |
| `REFLECT_ARRAY(puntos)` | `std::vector<T>` aus Primitiven / `vec3` / `std::vector<GameObject*>` | `std::vector<float> ratios;` |
| `REFLECT_GRUPO(misil)` | verschachtelte Struktur mit eigenem `REFLECT_*`-Block | `Misil misil;` |
| `REFLECT_GRUPOS(oleadas)` | `std::vector<S>` reflektierter Strukturen | `std::vector<Oleada> oleadas;` |

Beispiel mit allen Fällen:

```cpp
struct Oleada {
    int conteo = 1;
    float espaciado = 0.5f;

    REFLECT_INICIO(Oleada)
        REFLECT_CAMPO(conteo)
        REFLECT_CAMPO(espaciado)
    REFLECT_FIN
};

class FUNSHI_NOMBRE_CLASE : public IScriptBehaviour {
public:
    int vidas = 3;
    float velocidad = 5.0f;
    bool activo = true;
    std::string nombre = "jugador";
    vec3 direccion = { 0.0f, 1.0f, 0.0f };  // Float x3 en el inspector
    std::vector<float> puntos;
    std::vector<std::string> tags;
    Oleada primera;
    std::vector<Oleada> oleadas;
    GameObject* objetivo = nullptr;             // dropdown de objetos
    std::vector<GameObject*> enemigos;          // multi-seleccion

    REFLECT_INICIO(FUNSHI_NOMBRE_CLASE)
        REFLECT_CAMPO(vidas)
        REFLECT_CAMPO(velocidad)
        REFLECT_CAMPO(activo)
        REFLECT_CAMPO(nombre)
        REFLECT_CAMPO(direccion)
        REFLECT_ARRAY(puntos)
        REFLECT_ARRAY(tags)
        REFLECT_GRUPO(primera)
        REFLECT_GRUPOS(oleadas)
        REFLECT_CAMPO(objetivo)
        REFLECT_CAMPO(enemigos)
    REFLECT_FIN

    void onStart(GameObject* owner) override { (void)owner; }
    void onUpdate(GameObject* owner, float d) override { (void)owner; (void)d; }
    void onStop(GameObject* owner) override { (void)owner; }

    std::vector<::ReflejoScripts::DefCampo>
    camposReflejados() const override { return reflexion(); }
};
```

Hinweise:
- `GameObject*`-Referenzen werden zugewiesen, indem ein Objekt aus der
  Hierarchie auf das Feld im Inspektor gezogen wird. Sie werden über den
  **Namen** des Objekts serialisiert (nicht über den Zeiger), überleben das Hot
  Reload und lassen sich mit `x` leeren.
- Um eine Kamera zuzuweisen, ziehen Sie das Objekt mit ihrer
  `CameraComponent`; das Feld erhält den `GameObject*` dieses Objekts.
- Der Editor zeigt jedes Feld mit seinem Widget an (InputFloat, Checkbox,
  InputText, ColorEdit für `vec3`, wo es passt, und ein Drag-and-drop-Ziel für
  Referenzen).
- Zeigt der Inspektor „Keine SerializeField-Felder“, prüfen Sie, ob der
  `REFLECT_*`-Block innerhalb der Klasse steht und ob `camposReflejados()`
  `reflexion()` zurückgibt.

### 13.3 Zugriff auf das GameObject: die Tabelle `api`

Die Engine injiziert in jede Instanz die Tabelle
`MotorScript::ApiScriptGameObject` (über `conectarApi`, das das Backend beim
Erzeugen des Verhaltens aufruft). Skripte verwenden sie als `this->api->...`
und **müssen `if (api)` prüfen**, bevor sie sie benutzen.

**APPEND-ONLY-Versionierung:** Neue Mitglieder werden immer am Ende der
Struktur angefügt, ohne Umordnen oder Typänderungen. Das Feld `version` (am
Ende) erlaubt Abfragen:
`if (api->version >= 2) { float y = api->rotacionEjeY(owner); }`.
Binärkompatibilität zwischen Engine-Versionen wird nicht zugesagt: Ändern sich
API oder Laufzeit, verwirft der Cache die Artefakte und kompiliert die Skripte
gegen die aktuelle Version neu.

| Funktion | Version | Signatur | Beschreibung |
|---|---|---|---|
| `api->nombre(owner)` | 1 | `const char* (const void*)` | Name des Objekts |
| `api->posicionX/Y/Z(owner)` | 1 | `float (const void*)` | lokale Position je Achse |
| `api->fijarPosicion(owner,x,y,z)` | 1 | `void (void*, float, float, float)` | setzt die lokale Position |
| `api->fijarEscala(owner,x,y,z)` | 1 | `void (void*, float, float, float)` | setzt die Skalierung |
| `api->fijarRotacionEjes(owner,ang,x,y,z)` | 1 | `void (void*, float, float, float, float)` | dreht um `ang` rad um die Achse `(x,y,z)` |
| `api->imprimirConsola("texto")` | 1 | `void (const char*)` | Ausgabe in der Konsole des Editors |
| `api->rotacionAngulo(owner)` | 2 | `float (const void*)` | Drehwinkel (Bogenmaß) |
| `api->rotacionEjeX/Y/Z(owner)` | 2 | `float (const void*)` | Drehachse je Komponente |
| `api->escalaX/Y/Z(owner)` | 2 | `float (const void*)` | Skalierung je Achse |
| `api->fijarVelocidadHorizontal(owner,x,z)` | 3 | `bool (void*, float, float)` | setzt die horizontale Weltgeschwindigkeit des `RigidBody`; `false`, wenn es keinen Körper gibt |
| `api->saltar(owner,velocidad)` | 3 | `bool (void*, float)` | springt mit dem `RigidBody`, wenn er auf dem Boden steht; `false`, wenn er in der Luft ist oder es keinen Körper gibt |
| `api->etiqueta(owner)` | 4 | `const char* (const void*)` | gibt das Tag des Objekts zurück |
| `api->tieneEtiqueta(owner,tag)` | 4 | `bool (const void*, const char*)` | vergleicht das Tag des Objekts |
| `api->objetoDeCollider(collider)` | 4 | `void* (const void*)` | gibt das GameObject zurück, dem der Collider gehört; `nullptr`, wenn er keinen Besitzer hat |
| `api->masa(owner)` | 5 | `float (const void*)` | Masse des `RigidBody`; `0`, wenn es keinen Körper gibt |
| `api->fijarMasa(owner,masa)` | 5 | `bool (void*, float)` | setzt die Masse (`0` = statisch); `false`, wenn es keinen Körper gibt |
| `api->usaGravedad(owner)` | 5 | `bool (const void*)` | ob der Körper auf die Schwerkraft reagiert |
| `api->fijarUsoGravedad(owner,usar)` | 5 | `bool (void*, bool)` | schaltet die Schwerkraft pro Körper ein oder aus; `false`, wenn es keinen Körper gibt |
| `api->escalaGravedad(owner)` | 5 | `float (const void*)` | Faktor auf die globale Schwerkraft; `0`, wenn es keinen Körper gibt |
| `api->fijarEscalaGravedad(owner,escala)` | 5 | `bool (void*, float)` | setzt den Faktor (`1` = gleich, `0` = schwebt); `false`, wenn es keinen Körper gibt oder der Wert nicht endlich ist |
| `api->friccion(owner)` | 5 | `float (const void*)` | Kontaktreibung; `0`, wenn es keinen Körper gibt |
| `api->fijarFriccion(owner,friccion)` | 5 | `bool (void*, float)` | setzt die Reibung (`0` = gleitet); `false`, wenn es keinen Körper gibt oder der Wert negativ ist |
| `api->posicionCongelada(owner,eje)` | 5 | `bool (const void*, int)` | Positionssperre auf der Achse (`0` = X, `1` = Y, `2` = Z) |
| `api->fijarFreezePosicion(owner,x,y,z)` | 5 | `bool (void*, bool, bool, bool)` | sperrt die Position je Achse; `false`, wenn es keinen Körper gibt |
| `api->rotacionCongelada(owner,eje)` | 5 | `bool (const void*, int)` | Rotationssperre auf der Achse |
| `api->fijarFreezeRotacion(owner,x,y,z)` | 5 | `bool (void*, bool, bool, bool)` | sperrt die Rotation je Achse; `false`, wenn es keinen Körper gibt |

Tags sind dynamische Zeichenketten, kein `enum`: Sie lassen sich im Inspektor
zuweisen, und die Engine merkt sich die verwendeten Werte, um sie bei anderen
Objekten anzubieten. Objekte gespeicherter Szenen behalten ihr Tag; Szenen, die
älter als dieses Feld sind, werden als `Untagged` geladen.

Skripte erhalten Kontaktänderungen in `onCollisionEnter`, `onCollisionStay` und
`onCollisionExit`, mit dem eigenen `GameObject`, dem eigenen Collider und dem
gegnerischen Collider. Über den gegnerischen Collider erhält man mit
`api->objetoDeCollider(otro)` dessen Besitzer und kann sein Tag prüfen. Java
hat die entsprechenden Callbacks `colisionInicio`, `colisionPersistencia` und
`colisionFin`; die Collider kommen dort als `long`-Handles an.

```cpp
void onCollisionEnter(GameObject*, Collider*, Collider* otro) override {
    if (!api || api->version < 4) return;
    void* objetoSuelo = api->objetoDeCollider(otro);
    if (api->tieneEtiqueta(objetoSuelo, "suelo"))
        sobreSuelo = true;
}
```

Die interne Schwerkraftebene von Bullet ist kein GameObject und hat weder
`Collider` noch Tag. Um `"suelo"` aus Skripten zu erkennen, muss der Boden ein
Szenenobjekt mit Collider und statischem RigidBody (Masse `0`) sein, das als
`"suelo"` getaggt ist. Zum Springen muss außerdem der RigidBody des Spielers auf
dem Boden stehen.

Beispiel für den kombinierten Einsatz:

```cpp
void onUpdate(GameObject* owner, float deltaTime) override {
    if (!api) return;
    float x = api->posicionX(owner);
    api->fijarPosicion(owner, x + velocidad * deltaTime,
                       api->posicionY(owner), api->posicionZ(owner));
    if (api->version >= 2) {
        // Leer la rotacion actual y girar un poco mas cada frame:
        float ang = api->rotacionAngulo(owner);
        api->fijarRotacionEjes(owner, ang + 0.5f * deltaTime,
                               0.0f, 1.0f, 0.0f);
    }
    if (x > 10.0f) api->imprimirConsola("llego al limite");
}
```

### 13.4 Szenendienste: die Tabelle `servicios` (v9)

Neben `api` stellt `IScriptBehaviour` `this->servicios` bereit: Zugriff auf
Dienste der Engine, die **nicht zum Objekt**, sondern zur Szene gehören (Audio,
Objektsuche und Tastatur). GameScene injiziert sie beim Start der Simulation,
vor dem ersten `onStart`. Endet die Simulation, bleiben die Dienste während
`onStop` verfügbar; danach werden die von Skripten gestarteten Sounds und die
`AudioSource` der Komponenten gestoppt, und die Tabelle wird getrennt.
Außerhalb einer Simulation sind die Funktionen tolerante No-Ops: Sie geben
`false`/`nullptr`/`-1` zurück, ohne zu blockieren.
Dieselbe APPEND-ONLY-Konvention mit `servicios->version` am Ende.

| Funktion | Signatur | Beschreibung |
|---|---|---|
| `servicios->reproducirSonido(ruta, vol, loop)` | `int (const char*, float, bool)` | spielt die Audiodatei am **Pfad** ab (relativ zu `src<Projekt>/` oder absolut); gibt ein Handle >= 0 zurück oder -1, wenn die Datei nicht existiert |
| `servicios->detenerSonido(handle)` | `void (int)` | stoppt die Wiedergabe des Handles |
| `servicios->objetoPorNombre("Enemigo")` | `void* (const char*)` | sucht ein GameObject in der Szene nach Namen; `nullptr`, wenn es nicht existiert. Der Zeiger ist gültig, solange das Objekt lebt |
| `servicios->objetoPorId(7)` (v3) | `void* (int)` | sucht ein GameObject nach seiner Szenen-ID; `nullptr`, wenn es nicht existiert |
| `servicios->objetoPorEtiqueta("suelo")` (v3) | `void* (const char*)` | sucht das erste GameObject mit diesem Tag; `nullptr`, wenn keines es hat. Nützlich für optionale Referenzen (z. B. die Kamera eines Controllers) |
| `servicios->teclaSostiene("W")` | `bool (const char*)` | Taste wird gehalten |
| `servicios->teclaPresionada("SPACE")` | `bool (const char*)` | Taste in diesem Frame gedrückt (Flanke beim Drücken) |
| `servicios->teclaSoltada("F")` | `bool (const char*)` | Taste in diesem Frame losgelassen (Flanke beim Loslassen) |
| `servicios->deltaMouseX()` | `float ()` | horizontale Mausbewegung in Pixeln im aktuellen Frame |
| `servicios->deltaMouseY()` | `float ()` | vertikale Mausbewegung in Pixeln im aktuellen Frame |
| `servicios->fijarGravedadGlobal(x,y,z)` (v4) | `void (float, float, float)` | setzt die Schwerkraft der Physikwelt; jeder Körper erhält sie mit seinem Faktor skaliert |
| `servicios->gravedadGlobalX/Y/Z()` (v4) | `float ()` | globale Schwerkraft je Achse |
| `servicios->crearObjeto("Enemigo",padre)` (v4) | `void* (const char*, void*)` | erzeugt ein leeres Objekt als Kind von `padre` (`nullptr` = Wurzel). Der Zeiger wird sofort zurückgegeben, damit es konfiguriert werden kann, aber es kommt erst am Ende des Frames in die Szene; gültig, solange das Objekt lebt |
| `servicios->destruirObjeto(obj)` (v4) | `bool (void*)` | markiert es zum Löschen am Ende des Frames (sicher, auch auf sich selbst); `false`, wenn es nicht existiert |
| `servicios->clonarObjeto(orig,padre)` (v4) | `void* (const void*, void*)` | tiefe Kopie (mit Komponenten) als Kind von `padre`; dieselbe verzögerte Gültigkeit wie beim Erzeugen. Kopierte Skripte werden bei Bedarf kompiliert |
| `servicios->agregarColliderEsfera(obj,radio)` (v4) | `bool (void*, float)` | fügt einen Kugel-Collider hinzu; `false`, wenn es schon einen hat oder der Radius ungültig ist |
| `servicios->agregarColliderCubo(obj,radio)` (v4) | `bool (void*, float)` | fügt einen Würfel-Collider hinzu; dieselben Bedingungen |
| `servicios->agregarRigidBody(obj,masa)` (v4) | `bool (void*, float)` | fügt einen Körper mit Masse hinzu; `false`, wenn kein Collider vorhanden ist oder es schon einen Körper hat |
| `servicios->instanciarPrefab("Enemigo",padre)` (v5) | `void* (const char*, void*)` | instanziiert ein Prefab nach Namen als Kind von `padre` (`nullptr` = Wurzel). Gibt die Wurzel der Instanz zurück (gültig am Ende des Frames). |
| `servicios->listarPrefabs()` (v5) | `const char** ()` | listet die Namen der verfügbaren Prefabs auf; mit `nullptr` abgeschlossenes Array. |
| `servicios->interfazDeObjeto("HUD")` (v6) | `void* (const char*)` | Handle der Weboberfläche (HUD) des Objekts mit diesem Namen oder `nullptr`, wenn es nicht existiert oder keine `InterfaceComponent` hat. Das Handle ist opak: Es identifiziert die Komponente |
| `servicios->interfazActiva(iface)` (v6) | `bool (const void*)` | Sichtbarkeitszustand der Oberfläche |
| `servicios->interfazEstablecerActiva(iface,activa)` (v6) | `void (void*, bool)` | zeigt/verbirgt die Oberfläche |
| `servicios->interfazEstablecerEstado(iface,json)` (v6) | `bool (void*, const char*)` | ersetzt den Zustandsbaum, den die Engine der Oberfläche übergibt; `false`, wenn der Text kein gültiges JSON-Objekt ist |
| `servicios->interfazEstablecerValor(iface,ruta,valorJson)` (v6) | `bool (void*, const char*, const char*)` | setzt einen Wert am Pfad (JSON Pointer, z. B. `"/jugador/vida"`; ohne führenden Schrägstrich wird er akzeptiert) und erzeugt dabei die Zwischenobjekte; `valorJson` ist ein JSON-Literal beliebigen Typs |
| `servicios->interfazValor(iface,ruta)` (v6) | `const char* (void*, const char*)` | Wert, den die Oberfläche an diesem Pfad an die Engine zurückgegeben hat, als JSON-Text, oder `nullptr`, wenn er nicht existiert |
| `servicios->reproducirMusica(ruta,vol,fundido)` (v8) | `bool (const char*, float, float)` | spielt einen Musiktitel über seinen **Pfad** ab (relativ zu `src<Projekt>/` oder absolut); `false`, wenn die Datei nicht existiert. Steht der Titel nicht in der Liste der Komponente `Musica`, läuft er für sich allein |
| `servicios->detenerMusica(fundido)` (v8) | `void (float)` | stoppt die Musik (mit optionalem Ausblenden) |
| `servicios->volumenMusica(vol)` (v8) | `void (float)` | Lautstärke des Musikbusses (alle Titel zusammen, 0 bis 1) |
| `servicios->interfazNativaDeObjeto(nombre)` (v9) | `void* (const char*)` | Handle der **nativen** Oberfläche (von der Engine gezeichnetes HUD) des Objekts mit diesem Namen oder `nullptr`, wenn es nicht existiert oder nicht in einem `Canvas` liegt. Das Handle ist opak: Es identifiziert das Canvas-Objekt |
| `servicios->interfazNativaVisible(iface)` (v9) | `bool (const void*)` | ob die native Oberfläche aktiv (sichtbar) ist |
| `servicios->interfazNativaEstablecerVisible(iface,visible)` (v9) | `void (void*, bool)` | zeigt oder verbirgt die native Oberfläche |
| `servicios->interfazNativaEstablecerTexto(iface,id,texto)` (v9) | `bool (void*, const char*, const char*)` | ändert den Text des Widgets mit dieser Kennung; `false`, wenn kein Widget diese Kennung hat |
| `servicios->interfazNativaEstablecerVisibleWidget(iface,id,visible)` (v9) | `bool (void*, const char*, bool)` | zeigt oder verbirgt ein Widget; `false`, wenn kein Widget diese Kennung hat |
| `servicios->interfazNativaBotonPulsado(iface,id)` (v9) | `bool (void*, const char*)` | ob dieser Button im aktuellen Frame angeklickt wurde (Flanke beim Drücken) |
| `servicios->fijarEfectoPantalla(ruta,intensidad,segundos)` (v28) | `bool (const char*, float, float)` | Pfad einer `.frag`/`.glsl` des Projekts, Intensität 0..1 und Sekunden bis dahin (0 = sofort); `false`, wenn keine Simulation läuft oder der Pfad kein Shader ist (Abschnitt 22) |
| `servicios->efectoPantalla(ruta)` (v28) | `float (const char*)` | aktuelle Intensität des Effekts (0, wenn er aus ist) |
| `servicios->fijarParametroEfectoPantalla(ruta,indice,valor)` (v28) | `bool (const char*, int, float)` | setzt `uParametros[indice]` (0 bis 3) des Effekts; der Wert bleibt erhalten, auch wenn der Effekt noch nicht an ist |
| `servicios->quitarEfectosPantalla()` (v28) | `void ()` | schaltet alle Skript-Effekte aus |
| `servicios->raycastCapas(ox,oy,oz,dx,dy,dz,alcance,mascara,...)` (v29) | `bool (float×7, unsigned, float*×7, void**)` | wie `raycast`, aber nur gegen die Ebenen der Maske (Bit 0 = Ebene 0) |
| `servicios->mascaraDeCapa(nombre)` (v29) | `unsigned (const char*)` | Bit der Ebene mit diesem Namen (0, wenn es sie nicht gibt) |
| `servicios->cuerpoDormido(objeto)` / `despertarCuerpo(objeto)` (v29) | `bool (const void*)` / `bool (void*)` | ob der RigidBody ruht / weckt ihn (`false` ohne RigidBody) |
| `servicios->calidadPerfil()` / `calidadFijarPerfil(perfil)` (v29) | `const char* ()` / `bool (const char*)` | aktuelles Qualitätsprofil (`"bajo"`, `"medio"`, `"alto"`, `"personalizado"`) / wendet eines nur im Speicher an |

Die Mausbewegungen werden während des Frames aufsummiert und beim Übergang zum
nächsten zurückgesetzt. Sie werden im Spielmodus erfasst und wenn der Cursor im
Debug-Modus gesperrt ist; die erste Position nach dem Start der Simulation legt
nur den Ursprung fest und erzeugt keinen Sprung.

Tasten verwenden die GLFW-Tastennamen ohne das Präfix `GLFW_KEY_`:
`"A"`..`"Z"`, `"D0"`..`"D9"`, `"F1"`..`"F12"`, `"SPACE"`, `"ENTER"`, `"TAB"`,
`"ESCAPE"`, `"LEFT_SHIFT"`, `"RIGHT_SHIFT"`, `"LEFT_CONTROL"`, `"UP"`,
`"DOWN"`, `"LEFT"`, `"RIGHT"` und weitere. Buchstaben werden großgeschrieben.

Beispiel: Tastatursteuerung + Sound + Objektsuche:

```cpp
void onUpdate(GameObject* owner, float deltaTime) override {
    if (!api || !servicios) return;

    // Movimiento con teclado (A/D + flechas):
    float dx = 0;
    if (servicios->teclaSostiene("A") || servicios->teclaSostiene("LEFT"))
        dx -= velocidad * deltaTime;
    if (servicios->teclaSostiene("D") || servicios->teclaSostiene("RIGHT"))
        dx += velocidad * deltaTime;
    api->fijarPosicion(owner, api->posicionX(owner) + dx,
                       api->posicionY(owner), api->posicionZ(owner));

    // Efecto de sonido al disparar (una sola vez por pulsacion):
    if (servicios->teclaPresionada("SPACE"))
        servicios->reproducirSonido("sonidos/disparo.wav", 0.8f, false);

    // Alcanzar otro objeto por nombre (o usar el campo GameObject*
    // expuesto en el inspector, que es lo recomendado):
    void* meta = servicios->objetoPorNombre("Meta");
    if (meta) api->imprimirConsola("meta encontrada");
}
```

> **Hinweise zur Modularität:** Die Tabelle `servicios` ist bewusst von `api`
> getrennt: Audio, Suche und Tastatur sind Dienste der Szene, nicht des Objekts,
> und werden als opake Zeiger injiziert (`AudioEngine*`, `SceneRegistry*`,
> `InputScripts*`), die das Skriptmodul kapselt, ohne ihre Header zu kennen. In
> Java gibt es die entsprechenden statischen Funktionen von `Nativo`, beschrieben
> in Abschnitt 15.

### 13.5 Hinweise zum C++-Backend

- Die Quelle wird zu `.so` (Linux), `.dll` (Windows) oder `.dylib` (macOS)
  kompiliert. Welche Flags verwendet werden, entscheidet die
  **Compilerfamilie**, nicht das Betriebssystem: MSVC (`cl.exe`) erhält
  `/nologo /LD /std:c++17 /O2 /MD /EHsc`, GCC/Clang (`g++`, `c++`, `clang++`,
  einschließlich MinGW unter Windows) erhält `-std=c++17 -shared -fPIC -O2`; in
  beiden Fällen wird `-DFUNSHI_NOMBRE_CLASE=<ClassName>` ergänzt.
- **Gemeinsame C++-Laufzeit (Windows/MSVC):** Die `.dll` des Skripts wird mit
  **derselben dynamischen CRT wie die Engine** (`/MD` in Release, `/MDd` in
  Debug) und mit `/EHsc` kompiliert. Das ist keine Stilfrage: Die
  `SerializeField`-Felder überqueren die Grenze der `.dll` mit `std::string`,
  `std::vector` und `std::function`, sodass Speicher in einem Modul reserviert
  und im anderen freigegeben wird. Wird das Skript mit der statischen CRT
  (`/MT`) kompiliert, hat die `.dll` einen eigenen Heap, und das Freigeben auf
  der anderen Seite beschädigt den Heap: Die Engine stürzt beim Zuweisen des
  Skripts ab, ohne Log und ohne Backtrace. Die Laufzeit der Engine wird in
  `CMakeLists.txt` (`CMAKE_MSVC_RUNTIME_LIBRARY`) festgelegt und erreicht das
  Skript als `FUNSHI_CXX_RUNTIME_FLAG`; der Artefakt-Cache berücksichtigt diesen
  Vertrag und die Version der Skript-Laufzeit, sodass eine Änderung der Flags
  oder der API die Binärdateien von selbst neu kompiliert (`%TEMP%/funshi_scripts`
  muss nicht von Hand gelöscht werden).
- Die `.so` des Skripts **wird nicht gegen die Engine gelinkt**: Jeder Zugriff
  läuft über die Tabelle `api` aus Funktionszeigern. Binden Sie außer
  `IScriptBehaviour.h` keine Header der Engine ein; vermeiden Sie insbesondere
  Abhängigkeiten zu Bullet/Assimp (optional: `<cmath>`, `<string>`, `<vector>`
  und der Rest der STL).
- Die kompilierte Klasse heißt `FUNSHI_<ClassName>`: Dieselbe Vorlage
  (`FUNSHI_NOMBRE_CLASE`) kompiliert für jede `<ClassName>.cpp`.
- Der Cache der kompilierten Artefakte und der Compilerpfad werden im Tab
  „Protokoll“ der Konsole angezeigt.
- **Windows:** Die Engine ruft `cl.exe` über `vcvars64.bat` desselben
  MSVC-Toolsets auf, weil `cl.exe` die Header der CRT (einschließlich
  `<cstddef>`) und die Bibliotheken über `INCLUDE`/`LIB` auflöst. Dadurch
  funktioniert der Editor gleich, ob er aus dem Explorer oder aus Visual Studio
  gestartet wird. Das Toolset wird in dieser Reihenfolge gesucht: das aus dem
  Compilerpfad abgeleitete (ein Entwicklungsbuild, bei dem dieser Pfad zu
  dieser Maschine gehört) und, falls es keines gibt, das, das der Benutzer in
  seinen Visual-Studio-Ordnern installiert hat, sodass das installierte Paket
  C++-Skripte ohne weitere Einstellungen kompiliert. Ist Visual Studio
  vorhanden, wird einfach `cl` verwendet (die Umgebung selbst löst den Namen
  auf), sodass die Engine nicht an die installierte Version gebunden ist. Ist
  der konfigurierte Compiler MinGW/g++ (`FUNSHI_CXX` oder der beim Build
  eingebaute), werden die GCC-Flags ausgegeben: Dieser Weg funktioniert ebenfalls
  und braucht kein `cl.exe` in der Umgebung. Java-Skripte haben diese
  Anforderung nicht (javac wird über seinen absoluten Pfad aufgerufen).
- **Welcher Compiler verwendet wird:** zuerst die Umgebungsvariable
  `FUNSHI_CXX`, falls gesetzt, die immer Vorrang hat; dann der Compiler, mit dem
  diese Engine gebaut wurde, aber nur, wenn dieser Pfad auf dieser Maschine
  existiert (im installierten Paket nicht, weil es der Pfad der Maschine ist,
  die es veröffentlicht hat); andernfalls `cl` unter Windows mit installiertem
  Visual Studio oder `g++` unter Linux, macOS und Windows mit MinGW. Der
  endgültige Pfad wird im Tab „Protokoll“ der Konsole angezeigt. Zeigt `FUNSHI_CXX` auf
  etwas, das nicht existiert, meldet die Engine das im Log und verwendet den
  Wert unverändert.
- **Export der Factory unter Windows/MSVC:** Die Funktion
  `FUNSHI_CREAR_COMPORTAMIENTO` muss mit `FUNSHI_COMPORTAMIENTO_EXPORT`
  deklariert werden (so erzeugt sie der Editor). In MSVC **wird ein nacktes
  `extern "C"` nicht von selbst exportiert**: Die `.dll` kompiliert, aber
  `GetProcAddress` findet die Funktion nicht. Für Skripte mit der alten Vorlage
  (ohne das Makro) fordert die Engine den Export zusätzlich beim Linken an
  (`/EXPORT:`), sodass sie weiter funktionieren; vor dieser Änderung kompilierte
  `.dll`-Dateien werden einfach von selbst neu kompiliert. Unter
  MinGW/Linux/macOS ist das Makro leer, weil Symbole dort standardmäßig
  exportiert werden.

---

## 15. Java-Skripte (JNI)

Voraussetzung ist, dass die Engine mit verfügbarem JDK gebaut wurde
(`FUNSHI_JAVA=ON`); der Tab „Protokoll“ der Konsole zeigt `javac`, `libjvm` und ob die
Unterstützung aktiv ist.

Zur Laufzeit wird ein **JDK** (kein JRE) benötigt, weil die Engine die
`.java`-Dateien des Projekts mit `javac` kompiliert, bevor sie sie in die JVM
lädt. Die Engine sucht es selbst, in dieser Reihenfolge:

1. `FUNSHI_LIBJVM` (expliziter Pfad zur JVM-Bibliothek).
2. Ein `jre/` neben der ausführbaren Datei (reserviert für eine mitgelieferte
   Laufzeit).
3. `JAVA_HOME` (`<JAVA_HOME>/bin/server/jvm.dll` unter Windows,
   `<JAVA_HOME>/lib/server/libjvm.so` unter Linux und macOS).
4. Der Pfad, mit dem die Binärdatei gebaut wurde; er existiert nur, wenn das
   Spiel auf derselben Maschine läuft, auf der es gebaut wurde.
5. Die üblichen Installationen: die Windows-Registry (`JavaSoft\JDK`,
   `JavaSoft\Java Development Kit`, `Eclipse Adoptium\JDK`) und die Ordner
   `Program Files\{Java,Eclipse Adoptium,Microsoft,Amazon Corretto,Zulu}` oder
   `/usr/lib/jvm` unter Linux.

`javac` wird im **selben** Stammverzeichnis wie die JVM gesucht, sodass die
`.java` immer mit demselben JDK kompiliert wird, das sie danach ausführt; das
ist wichtig, weil ein `javac` einer anderen Version eine `.class` erzeugt, die
seine JVM ablehnt. Enthält dieses Stammverzeichnis kein `javac` (es ist ein
JRE), sucht die Engine **kein** anderes: Bereits kompilierte `.class`-Dateien
werden weiter geladen, und beim Kompilieren weist sie darauf hin, dass ein JDK
und kein JRE nötig ist. Der Compiler lässt sich mit der Variablen `JAVAC`
erzwingen (und die JVM-Bibliothek mit `FUNSHI_LIBJVM`; sind beide gesetzt,
bestimmt das Stammverzeichnis von `FUNSHI_LIBJVM` die Zuordnung).

Lädt eine Klasse nicht, sagt die Meldung **warum**: die Ausnahme, die die JVM
geworfen hat (`motivo:`), den Cache-Ordner, wo die Klassen gesucht wurden und
mit welchen `javac` und `libjvm`. Damit unterscheidet man auf einen Blick
zwischen „die `.java` wurde nicht kompiliert“, „die Klasse existiert nicht“ und
„die `.class` stammt von einer anderen Java-Version“.

Der Windows-Installer (`FunshiEngineGL_setup.iss`) prüft vor der Installation,
ob ein JDK vorhanden ist —er verlangt `bin\server\jvm.dll` **und**
`bin\javac.exe`, beide, also genau das, was die Engine braucht— und bietet,
falls er keines findet, an, Temurin JDK 17 herunterzuladen und zu installieren.
Das Linux-Paket (Qt IFW) kann keine Installer verketten und nennt die
Anforderung deshalb in seiner Beschreibung: In den meisten Distributionen ist
das JDK bereits installiert.

### 15.1 Vom Editor erzeugte Vorlage

```java
// El nombre de la clase debe coincidir con el del archivo (MiScript.java).
public class MiScript implements Comportamiento {
    // Campos publicos = SerializeField editables en el inspector:
    public float velocidad = 5.0f;

    @Override
    public void iniciar(long objeto) {}

    @Override
    public void actualizar(long objeto, double deltaTime) {}

    @Override
    public void detener(long objeto) {}
}
```

### 15.2 Engine-API und Dienste in Java

Java hat Zugriff auf dieselben Objektoperationen und Szenendienste wie C++. Das
als `long` empfangene Objekt ist ein opakes Handle: Es wird an die Methoden
übergeben, die auf einem GameObject arbeiten, und vom Skript weder
interpretiert noch verändert. Die Positionen, die `Nativo.posicionX/Y/Z` und
`Nativo.fijarPosicion` lesen oder setzen, sind **lokal** zum Transform des
Objekts.

| Operation | Java-Methoden |
|---|---|
| Name und lokaler Transform | `Nativo.nombre`, `posicionX/Y/Z`, `fijarPosicion`, `fijarEscala`, `fijarRotacion` |
| Getter für Rotation und Skalierung | `Nativo.rotacionAngulo`, `rotacionEjeX/Y/Z`, `escalaX/Y/Z` |
| Bewegung mit Physik | `Nativo.fijarVelocidadHorizontal`, `Nativo.saltar` |
| Physikalische Eigenschaften | `Nativo.masa`, `fijarMasa`, `usaGravedad`, `fijarUsoGravedad`, `escalaGravedad`, `fijarEscalaGravedad`, `friccion`, `fijarFriccion`, `posicionCongelada`, `fijarFreezePosicion`, `rotacionCongelada`, `fijarFreezeRotacion` |
| Tags und Collider | `Nativo.etiqueta`, `tieneEtiqueta`, `objetoDeCollider` |
| Kontakte | `colisionInicio`, `colisionPersistencia`, `colisionFin` |
| Konsole | `Nativo.imprimir` |
| Skript-Audio | `Nativo.reproducirSonido(ruta, volumen, bucle)`, `Nativo.detenerSonido(handle)` |
| Musik | `Nativo.reproducirMusica(ruta, volumen, fundido)`, `Nativo.detenerMusica(fundido)`, `Nativo.volumenMusica(volumen)` |
| Objektsuche | `Nativo.objetoPorNombre(nombre)`, `Nativo.objetoPorId(id)`, `Nativo.objetoPorEtiqueta(etiqueta)`; sie geben `0` zurück, wenn es nicht existiert |
| Globale Schwerkraft | `Nativo.fijarGravedadGlobal(x, y, z)`, `Nativo.gravedadGlobalX/Y/Z` |
| Objektverwaltung | `Nativo.crearObjeto(nombre, padre)`, `Nativo.destruirObjeto(objeto)`, `Nativo.clonarObjeto(original, padre)`, `Nativo.agregarColliderEsfera/cubo(objeto, radio)`, `Nativo.agregarRigidBody(objeto, masa)` |
| Prefabs | `Nativo.instanciarPrefab(nombre, padre)`, `Nativo.listarPrefabs()` (gibt `String[]` zurück) |
| Weboberflächen (HUD) | `Nativo.interfazDeObjeto(nombre)` (opakes Handle, `0`, wenn es nicht existiert), `Nativo.interfazActiva(iface)`, `Nativo.interfazEstablecerActiva(iface, activa)`, `Nativo.interfazEstablecerEstado(iface, json)`, `Nativo.interfazEstablecerValor(iface, ruta, valorJson)`, `Nativo.interfazValor(iface, ruta)` (JSON-Text oder `null`) |
| Native Oberfläche (HUD der Engine) | `Nativo.interfazNativaDeObjeto(nombre)` (opakes Handle, `0`, wenn es nicht existiert), `Nativo.interfazNativaVisible(iface)`, `Nativo.interfazNativaEstablecerVisible(iface, visible)`, `Nativo.interfazNativaEstablecerTexto(iface, id, texto)`, `Nativo.interfazNativaEstablecerVisibleWidget(iface, id, visible)`, `Nativo.interfazNativaBotonPulsado(iface, id)` (`true`, wenn dieser Button in diesem Frame angeklickt wurde) |
| Bildschirmeffekte (v28) | `Nativo.fijarEfectoPantalla(ruta, intensidad, segundos)` (Shader-Pfad, Intensität und Sekunden; siehe Abschnitt 22), `Nativo.efectoPantalla(ruta)`, `Nativo.fijarParametroEfectoPantalla(ruta, indice, valor)`, `Nativo.quitarEfectosPantalla()` |
| Ebenen, Ruhe und Qualität (v29) | `Nativo.raycastCapas(ox, oy, oz, dx, dy, dz, alcance, mascara)` (Distanz oder `-1`), `Nativo.mascaraDeCapa(nombre)`, `Nativo.cuerpoDormido(objeto)`, `Nativo.despertarCuerpo(objeto)`, `Nativo.calidadPerfil()`, `Nativo.calidadFijarPerfil(perfil)`; fester Schritt mit `Eventos.alPasoFijo(s -> ...)` |
| Tastatur | `Nativo.teclaSostiene`, `teclaPresionada`, `teclaSoltada` |
| Maus | `Nativo.deltaMouseX`, `Nativo.deltaMouseY` (Pixel pro Frame) |

Das von `objetoPorNombre`, `objetoPorId` oder `objetoPorEtiqueta`
zurückgegebene Handle kann an die Getter und Setter von `Nativo` übergeben
werden. Ein Feld `public long` des Verhaltens ist eine GameObject-Referenz: Im
Inspektor wird es per Drag & Drop zugewiesen und auf der Festplatte über den
Namen gespeichert, genau wie `GameObject*` in C++. Die Tastennamen verwenden
dieselben GLFW-Zeichenketten wie in C++, einschließlich der Ziffern
`D0`..`D9`. Die Dienste vertragen es, nicht verbunden zu sein; während
`detener` sind sie noch verbunden, und von Skripten gestartete Sounds werden am
Ende der Simulation gestoppt, ohne die eigenen Sounds der Komponenten vor dem
Ausführen von `detener` zu stoppen.

```java
@Override
public void actualizar(long objeto, double deltaTime) {
    if (Nativo.teclaPresionada("SPACE")) {
        int sonido = Nativo.reproducirSonido("sonidos/disparo.wav", 0.8f, false);
        Nativo.detenerSonido(sonido);
    }
    long meta = Nativo.objetoPorNombre("Meta");
    if (meta != 0) {
        float x = Nativo.posicionX(meta);
        Nativo.fijarPosicion(objeto, x, Nativo.posicionY(objeto),
                             Nativo.posicionZ(objeto));
    }
}
```

### 15.3 Unterschiede zu C++

- Der Zyklus ist `iniciar` / `actualizar` / `detener`, und sie erhalten das
  Objekt als `long` (natives Handle), nicht als `GameObject*`.
- Die Kontakt-Callbacks erhalten die Handles des Objekts und beider Collider;
  `Nativo.objetoDeCollider` ermittelt den Besitzer des gegnerischen Colliders.
- Die `public`-Felder des Verhaltens sind automatisch SerializeField; Makros
  werden nicht verwendet.
- Operationen der Engine werden als statische Methoden von `Nativo`
  aufgerufen; in C++ erfolgt der Zugriff über die Tabellen `api` und
  `servicios`.
- Jedes Laden verwendet einen neuen Classloader (child-first: An den
  übergeordneten delegiert er nur `Nativo`, `Comportamiento` und JDK-Klassen),
  was Hot Reload ohne Neustart der JVM ermöglicht.
- Praktisch für schnelles Prototyping; für Leistung ist C++ vorzuziehen.

---

## 16. Hot Reload und Debugging

- **C++:** Das Speichern der `.cpp` während der Simulation kompiliert neu; der
  Editor vergleicht die mtime der Quelle mit der des geladenen Artefakts.
  SerializeField-Werte werden vor dem Entladen ausgelesen und danach über den
  Feldnamen neu injiziert, sodass das Umordnen von Feldern in der Quelle keine
  Werte verliert.
- **Mehrere Objekte mit demselben Skript:** Verweisen zwei Objekte auf dieselbe
  `.cpp` (oder dieselbe `.java`), wird sie nur einmal kompiliert: Die zweite
  Komponente verwendet das bereits aktuelle Artefakt, statt es erneut zu
  kompilieren, was unter Windows bedeuten würde, eine geladene `.dll` zu
  überschreiben (und das lehnt das System ab).
- **Java:** genauso, mit dem Child-first-Classloader; die JVM wird
  wiederverwendet.
- **Tab „Protokoll“ der Konsole:** zeigt für jedes Skript Name, ok/Fehler und Meldung
  (einschließlich Kompilierfehlern) sowie die erkannte Toolchain.
- **Lade- und Kompilierfehler von C++ und Java** erscheinen im Tab „Protokoll“ der Konsole
  und werden im gemeinsamen strukturierten Log veröffentlicht. Die
  kontextbezogene Meldung der Komponente behält den Fehler ihrer Quelle;
  beheben Sie ihn und laden Sie das Skript erneut.
- Wirft ein Callback des Skripts zur Laufzeit eine Ausnahme, bewahrt die Engine
  die Details im Zustand der Komponente auf, veröffentlicht sie als
  `SCRIPT_CALLBACK_FAILED` und ruft dieses Verhalten nicht mehr auf, bis es neu
  geladen wird. Der Rest der Szene läuft weiter.
- Beim Schließen der Anwendung werden die Verhalten entladen, ohne `onStop`
  auszulösen; die Backends (einschließlich der JVM) werden danach
  heruntergefahren.

### Text- und Skripteditor

Ein Doppelklick auf eine Text- oder Skriptdatei im Browser (`.txt`, `.md`,
`.json`, `.cpp`, `.h`, `.java`, `.html`, `.css`, `.js`, `.glsl`, `.vert`,
`.frag`, `.xml`, `.csv`, `.ini`, `.yml`, `.lua`...) öffnet sie im Fenster
**Texteditor** (auch über **Fenster → Texteditor**). Alle anderen Dateien
werden weiterhin mit der Systemanwendung geöffnet.

- Ein Tab pro Datei, mit Syntaxhervorhebung für C/C++/Java/JS, GLSL und Lua.
- **Strg+S** speichert bei fokussiertem Fenster den aktiven Tab (zusätzlich zum
  üblichen Speichern des Projekts). Das Speichern ist atomar: Eine
  Unterbrechung mittendrin schneidet die Datei nicht ab.
- Ein Tab mit ungespeicherten Änderungen wird markiert; beim Schließen fragt er
  **Speichern / Verwerfen / Abbrechen**.
- Ändert ein anderes Programm die Datei, lädt der Tab sie von selbst neu; hatten
  Sie ungespeicherte Änderungen, warnt er und bietet **Neu laden** oder
  **Ignorieren** an.
- Strg+Z / Strg+Y im Editor machen Textänderungen rückgängig bzw. stellen sie
  wieder her (nicht die Szene).

---

## 17. Integriertes Terminal

Der Tab **Terminal** des Fensters **Konsole** öffnet eine System-Shell im Editor.
Standardmäßig ist die Konsole im unteren Bereich angedockt und lässt sich auch über
**Fenster → Konsole** ein- und ausblenden; ihr anderer Tab, **Protokoll**, enthält die
externen Werkzeuge, die Skripte der Szene und das Diagnoseprotokoll. Das
Arbeitsverzeichnis des Terminals ist das Stammverzeichnis des
aktiven Projekts; beim Wechsel des Projekts wird die vorherige Sitzung
geschlossen.
Das Ausblenden des Panels lässt die Sitzung weiterlaufen.

Wählen Sie im Menü des Panels eine Shell und drücken Sie **Starten**. Klicken
Sie in den Terminalbereich und tippen Sie direkt; **Enter** führt den Befehl
aus, **Strg+C** sendet das Unterbrechungssignal, und die Pfeiltasten, **Tab**,
**Backspace**, **Delete**, **Home**, **End** und **Escape** werden als
Terminaltasten gesendet.
Der Button **Unterbrechen** sendet ebenfalls Strg+C; **Sitzung beenden**
beendet die Shell und die zugehörigen Prozesse; Ausgaben, die die Shell beim
Schließen noch erzeugt, werden trotzdem im Panel angezeigt, und die Sitzung
startet mit einem Raster in der tatsächlichen Größe des Panels.

Unter Windows stehen `cmd.exe`, Windows PowerShell (`powershell.exe`) oder
PowerShell (`pwsh.exe`, falls installiert) zur Wahl. Unter Linux stehen Bash,
`sh` oder Zsh (falls installiert) zur Wahl. Windows benötigt ConPTY, verfügbar
ab Windows 10 Version 1809 ([offizielle Anforderung von CreatePseudoConsole](https://learn.microsoft.com/en-us/windows/console/createpseudoconsole)).

Das Panel führt ein Raster aus Zellen und verarbeitet UTF-8, Cursorbewegung,
Löschen und Scrollen des Bildschirms, ANSI-Farben mit 16 Einträgen,
Cursorsichtbarkeit und den alternativen Bildschirm. Das Terminal beantwortet
Abfragen zu Status und Cursorposition. Die Emulation deckt gängige
VT-Sequenzen ab; Erweiterungen wie True-Color/256 Farben, Maus,
Zwischenablage oder sämtliche Konventionen jedes Emulators sind nicht
implementiert. Manche TUI-Anwendungen benötigen eventuell Funktionen, die das
Panel noch nicht bietet.

---

## 18. Editor-Mods (.fmod)

Ein **Mod** ist ein Paket, das den Editor erweitert: Es fügt Panels und
Werkzeuge hinzu, die die Engine nicht von Haus aus mitbringt. Mods gelten **nur
für den Editor**; exportierte Spiele enthalten keine Mods.

### 18.1 Mod-Ordner

Die Engine liest zwei Ordner, und beide sind optional:

- `<Datenstamm>/Mods/` — **globale** Mods, für jedes Projekt verfügbar. Der
  Ordner wird beim Start des Editors angelegt.
- `<Projekt>/Mods/` — Mods des **aktiven Projekts**; sie werden nur gelesen,
  solange dieses Projekt geöffnet ist. Der Ordner wird beim Anlegen des
  Projekts erstellt.

Beide werden beim Start des Editors durchsucht. Das Ergebnis wird im
Status-/Log-Panel gemeldet: eine Zusammenfassung pro Bereich (`mods de motor
encontrados: N` und `mods de proyecto encontrados: M`, jeweils nur, wenn
mindestens einer vorhanden ist) und für jedes abgelehnte Paket der Name des
Mods und der Grund.

Danach werden die gültigen Pakete **geladen**: Ihre Binärdatei wird in den
Cache extrahiert (`<Datenstamm>/cache/mods/<Mod-ID>/`) und geöffnet, und der
Mod erhält seine Initialisierung. Das Laden wird getrennt gemeldet, weil ein
Paket gültig sein kann, seine Binärdatei aber nicht: `mods nativos cargados: N`
gibt an, wie viele im Speicher geblieben sind, und jeder Mod, der nicht geladen
werden konnte, erscheint mit seinem Grund (`mod no cargado: ...`). Beim
Beenden des Editors werden die Mods in umgekehrter Ladereihenfolge
heruntergefahren und ihre Binärdateien geschlossen.

### 18.2 Installation

Die Installation erfolgt **manuell**: Kopieren oder ziehen Sie die
`.fmod`-Datei in den passenden Mod-Ordner. Die Engine lädt nichts aus dem Netz
herunter.

### 18.3 Paketformat

Eine `.fmod` ist eine **ZIP**-Datei mit eigener Endung (sie lässt sich mit
jedem ZIP-Werkzeug öffnen). Der Dateiname ist frei; die einzige maßgebliche
Quelle ist das Manifest. Das Paket enthält:

```
autor.mimod_1.0.0.fmod
├── ManifiestoMod.json       ← obligatorio, en la raíz del ZIP
├── icono.png                ← opcional
└── bin/                     ← el binario del mod (.dll en Windows, .so en Linux)
```

Die Extraktion lehnt Pfade ab, die aus dem Zielordner ausbrechen (`..` oder
absolute Pfade): Ein Paket kann nicht außerhalb seines Caches schreiben.

### 18.4 Manifest

`ManifiestoMod.json` legt die Identität des Mods fest und womit er koexistieren
kann:

```json
{
  "esquemaVersion": 1,
  "id": "Autor.Nombre",
  "nombre": "Nombre visible",
  "descripcion": "Qué hace el mod",
  "autor": "Autor",
  "version": "1.0.0",
  "licencia": "MIT",
  "icono": "icono.png",
  "tipo": "nativo",
  "versionMotor": ">=1.0.0 <2.0.0",
  "puntoEntrada": "bin/mod.dll",
  "dependencias": [
    { "id": "Autor.Otro", "versionMin": "1.2.0", "requerida": true, "orden": "antes" }
  ],
  "conflictos": ["Autor.Incompatible"]
}
```

- `id` ist stabil, im Format `Autor.Name`. Dieselbe `id` **zweimal** (im selben
  Ordner oder zwischen dem globalen und dem Projektordner) ist ein Fehler: Alle
  Instanzen mit dieser ID werden abgelehnt.
- `version` und `versionMin` verwenden `X.Y.Z`. `versionMotor` ist ein Bereich
  gegenüber der Engine-Version (`>=1.0.0 <2.0.0`), damit keine inkompatiblen
  Binärdateien geladen werden.
- `tipo` erlaubt in v1 nur `"nativo"`. `"contenido"` ist für die Zukunft
  reserviert.
- Die `orden` einer Abhängigkeit ist `antes`, `despues` oder `ninguno`: Mods
  werden in topologischer Reihenfolge geladen, und ein Zyklus zwischen
  Abhängigkeiten wird abgelehnt.
- `icono`, `dependencias` und `conflictos` sind optional.
- `puntoEntrada` ist der Pfad der Binärdatei **innerhalb des Pakets**. Es ist
  eine einzige Zeichenkette: Das Paket enthält eine Binärdatei pro Plattform,
  daher wird eine `.fmod` für das System gebaut, auf dem sie installiert wird.

### 18.5 Die Mod-API

Ein nativer Mod ist eine gemeinsam genutzte Bibliothek (`.dll` unter Windows,
`.so` unter Linux), die eine Einstiegsfunktion exportiert:

```cpp
extern "C" FUNSHI_MOD_EXPORT int funshi_mod_api(FunshiMods::IMod** salida);
```

Sie gibt die API-Version zurück, mit der sie kompiliert wurde, oder `0`, wenn
sie nicht mit der Engine arbeiten kann; die Engine lehnt Mods ab, die eine
neuere API-Version angeben als die, die sie anbietet. Die Mod-Schnittstelle ist
eine Tabelle von Funktionszeigern (`init`, `update`, `dibujar`, `shutdown`,
`nombre`, `versionStr`), alle optional. Die Engine gibt keine Objekte heraus:
Sie übergibt eine Tabelle von Diensten und bei jedem Zeichnen einen Kontext mit
dem ImGui-Kontext und der Größe des Bereichs. Ein Mod, der zeichnet, ruft vor
dem Zeichnen `ImGui::SetCurrentContext(ctxImgui)` auf.

Die Diensttabelle ist *append-only*: Neue Felder kommen ans Ende. Der einzige
Unterschied zu den API-Tabellen der Skripte ist, dass **die Version zuerst
steht**, damit ein gegen eine ältere Version kompilierter Mod seine Version
immer am selben Offset liest. Angebotene Dienste:

| Dienst | Was er tut |
|---|---|
| `version` | Version der Mod-API, die die Engine anbietet (zuerst, fester Offset). |
| `registrarPanel(id, titulo, dibujar, datos)` | Registriert ein GUI-Panel des Mods. Gibt zurück, ob es registriert wurde. |
| `contarObjetos()` | Anzahl der Objekte in der geöffneten Szene. |
| `obtenerObjeto(indice, salida)` | Daten eines Objekts (Name, ID, ob es einen Collider hat, wie viele Komponenten es hat). |
| `contarComponentes(indiceObjeto)` | Anzahl der Komponenten eines Objekts der Szene. |
| `obtenerComponente(indiceObjeto, indiceComponente, salida)` | Daten einer Komponente (ihr Typ). |
| `nombreProyecto()` | Name des geöffneten Projekts (leere Zeichenkette, wenn keines geöffnet ist). |
| `contextoImGui()` | ImGui-Kontext der Engine, opak: Der Mod übergibt ihn an `ImGui::SetCurrentContext()`, um damit zu zeichnen. |

### 18.6 Panels der Mods

Ein Mod kann eigene Fenster im Editor öffnen. Sie werden mit `registrarPanel()`
aus `init()` registriert (oder aus `update()`, zur Laufzeit): Jedes Panel
erhält eine Kennung (eindeutig innerhalb des Mods), einen sichtbaren Titel und
den Callback, der seinen Inhalt zeichnet.

Die Engine öffnet das Fenster des Panels, übergibt ihm den Zeichenkontext (den
ImGui-Kontext, die Größe des verfügbaren Bereichs und das Frame-Delta) und
speichert den Zustand geöffnet/geschlossen zusammen mit den übrigen Fenstern
des Editors. Deshalb erscheinen die Fenster der Mods auch im Menü **Fenster**
der Hauptleiste, mit ihrem Kontrollkästchen, und ihr Zustand wird mit dem
Projekt gespeichert.

Ein Mod, der `dibujar()` implementiert, muss nichts registrieren: Die Engine
öffnet ihm ein eigenes Fenster mit dem sichtbaren Namen des Mods als Titel und
ruft darin in jedem Frame `dibujar()` auf.

Wird der Mod entladen, werden seine Panels entfernt: Der Editor zeichnet nie ein
Fenster, dessen Binärdatei bereits geschlossen ist.

### 18.7 Einen Mod erstellen

Ein Mod ist ein **eigenes Projekt**: Er wird nicht mit der Engine gebaut und
kommt weder in ihr Repository noch in den Installer. Er wird separat gebaut, und
das Ergebnis ist eine `.fmod`, die in den Mod-Ordner der Engine kopiert wird.

**1. Das Projekt.** Der Mod verwendet nur die öffentliche API der Engine
(`src/Mods/ApiMod.h`, ein Header mit POD-Tabellen) und **seine eigene Kopie
von ImGui**: Er kann nicht gegen die Engine linken (sie ist eine ausführbare
Datei, keine Bibliothek), und der ImGui-Kontext, den er verwendet, ist der der
Engine, der ihm opak übergeben wird. Deshalb muss er **dieselben
ImGui-Quellen kompilieren, die die Engine verwendet**, damit die Strukturen des
Kontexts im Speicher übereinstimmen; aktualisiert die Engine ImGui, wird der
Mod neu kompiliert.

**2. Der Code.** Die Binärdatei exportiert ein einziges Symbol, mit der
Mod-Schnittstelle in einer Tabelle von Funktionszeigern:

```cpp
extern "C" FUNSHI_MOD_EXPORT int funshi_mod_api(FunshiMods::IMod** salida);
```

Sie gibt die API-Version zurück, mit der sie kompiliert wurde (`0`, wenn sie
nicht mit dieser Engine arbeiten kann). Die Schnittstelle hat `init`, `update`,
`dibujar`, `shutdown`, `nombre` und `versionStr`, alle optional. In `init()`
registriert der Mod seine Panels mit `registrarPanel()` und zeichnet sie mit
ImGui-Widgets, nachdem er den Kontext gesetzt hat, den ihm die Engine übergibt:

```cpp
ImGui::SetCurrentContext(static_cast<ImGuiContext*>(contexto->ctxImgui));
```

**3. Das Manifest.** Das Paket enthält im Stammverzeichnis ein
`ManifiestoMod.json` mit den Feldern aus § 18.4. Das Feld `puntoEntrada` ist der
Pfad der Binärdatei **innerhalb des Pakets** (zum Beispiel
`bin/MiPrimerMod.dll`), mit `/` als Trennzeichen.

**4. Das Packen.** Die `.fmod` ist ein ZIP (lässt sich mit jedem ZIP-Werkzeug
untersuchen) mit dieser Struktur:

```
MiPrimerMod.fmod
├── ManifiestoMod.json
└── bin/
    └── MiPrimerMod.dll
```

**5. Die Installation.** Die `.fmod` in den Mod-Ordner der Engine kopieren
(neben der ausführbaren Datei) und den Editor neu starten: Mods werden beim
Start geladen.

Eine `.fmod` ist für ein System: Das Paket enthält eine Binärdatei pro
Plattform, daher muss sie auf der Zielplattform gebaut werden.

### 18.8 Vertrauen

Mods werden mit **vollem Vertrauen** geladen: Es gibt weder Signatur noch
Sandbox, wie bei anderen Engines mit Mods. Ein Mod ist Code, der im Editor mit
denselben Rechten läuft. Installieren Sie nur Pakete von Autoren, denen Sie
vertrauen; die Engine kann einen harmlosen Mod nicht von einem bösartigen
unterscheiden.

### 18.9 Aktivzustand

Der Aktivzustand jedes Mods wird pro Bereich gespeichert: Engine-Mods in der
allgemeinen Konfiguration des Editors (`Configuracion.json`) und Projekt-Mods in
der des Projekts (`ConfiguracionProyecto.json`). Ein Mod, der nicht in der
Zuordnung steht, gilt standardmäßig als aktiv.

### 18.10 Aktualisierung und Umfang dieser Version

Es gibt kein Hot Reload: Mods werden beim Start geladen und beim Beenden
entladen. Einen Mod zu aktualisieren heißt, seine `.fmod` zu ersetzen und den
Editor neu zu starten. Diese Version umfasst **Verpackung, Laden und Panels**:
Sie findet, prüft und ordnet die Pakete, extrahiert die Binärdatei jedes Pakets
in den Cache, öffnet und initialisiert sie; der Mod erhält die Diensttabelle,
wird einmal pro Frame aktualisiert und kann eigene GUI-Panels registrieren.

---

---

## 19. API zur Szeneninspektion

Die Engine veröffentlicht einen Vertrag, damit ein externes Werkzeug eine Szene
lesen und ändern kann, ohne den Editor zu öffnen. Das Werkzeug, das ihn heute
nutzt, ist die **CLI** (`FunshiEngineCLI`), ein **eigenes Projekt**: Die Engine
veröffentlicht die API und die CLI verwendet sie; in diesem Repository gibt es
kein Kommandozeilenprogramm.

Der Vertrag liegt in `FunshiEngineGL/src/Inspeccion/`:

| Datei | Was sie beiträgt |
|---|---|
| `ApiEscena.h` | Der Vertrag `IApiEscena`, die Ansichten und `versionApiEscena` |
| `PropiedadesComponentes.h/.cpp` | Die Variablen jedes Komponententyps |
| `TextoValor.h/.cpp` | Die Umwandlungen zwischen Text und Wert |
| `InspeccionEscena.h/.cpp` | Die Implementierung auf Basis von Szene und Editor |

### 19.1 Version des Vertrags

`versionApiEscena` versioniert den Inspektionsvertrag. Sie ist **unabhängig**
von der Version der Skripte (`versionRuntimeScript`): Das Erhöhen der einen
kompiliert die Skripte der Projekte nicht neu und verwirft ihren Cache nicht.
Ein Werkzeug prüft die Nummer beim Start und warnt, wenn sie nicht der
erwarteten entspricht.

### 19.2 Die Szene abfragen

`listarObjetos(filtro)` gibt die Objekte der Szene zurück, die dem Filter
entsprechen. Filter summieren sich (sie werden miteinander kombiniert):

| Filter | Was er auswählt |
|---|---|
| `componente` | Objekte mit dieser Komponente (akzeptiert werden der kanonische Name und die Aliasse, etwa `Camera` für `CameraComponent`) |
| `etiqueta` | Objekte mit genau diesem Tag |
| `nombre` | Nach exaktem Namen oder nach Teilnamen, wenn `nombreParcial` aktiv ist (ohne Beachtung der Groß-/Kleinschreibung) |
| `id` | Ein bestimmtes Objekt |
| `tipoObjeto` | Nach Typ: `SimpleObject`, `Modelos3D`, `GameObject`... |
| `limite` | Höchstzahl zurückgegebener Objekte (0 = unbegrenzt) |

Für jedes Objekt werden ID, Name, Tag, Typ, ID des Elternobjekts, lokale
Position, globale Position (mit der der Eltern zusammengesetzt), Anzahl der
Komponenten und die Zahl seiner Komponenten zurückgegeben.

`componentesDe(id)` gibt die Komponenten des Objekts mit ihren Variablen und
dem aktuellen Wert jeder Variablen zurück. `objetoPorId(id)` gibt das Objekt
zurück oder nichts, wenn es nicht existiert.

### 19.3 Die Szene ändern

Jede Änderung läuft über den Befehlsmanager des Editors und lässt sich daher
genauso rückgängig machen wie im Editor. Fehlgeschlagene Operationen lassen die
Szene nicht halb verändert zurück: Sie geben `false` und den Grund zurück.

| Operation | Was sie tut |
|---|---|
| `crearObjeto(nombre, idPadre)` | Erstellt ein einfaches Objekt. Ist der Name schon vergeben, erhält es ein numerisches Suffix (`Enemigo 2`) |
| `establecerEtiqueta(id, etiqueta)` | Setzt das Tag |
| `crearComponente(id, tipo)` | Fügt eine Komponente hinzu. Beachtet die Voraussetzungen des Katalogs (ein `RigidBody` braucht einen `Collider`) und erlaubt keine zwei Komponenten desselben Typs |
| `quitarComponente(id, tipo)` | Entfernt eine Komponente |
| `asignarVariable(id, tipoComponente, variable, valor)` | Schreibt eine Variable einer Komponente |
| `guardarEscena(prefijo)` / `cargarEscena(prefijo)` | Speichert und lädt die Szene |

Die Szene wird mit einem Pfad-**Präfix** gespeichert, genau wie beim Speichern
eines Projekts durch die Engine: Der Index landet in `<Präfix>BBDDObjetos.txt`
und die Binärdateien jedes Objekts im Ordner `<Präfix>/`.

### 19.4 Variablen und ihr Format

Der Wert einer Variablen ist Text, den die Engine je nach Typ der Variablen
interpretiert:

| Typ | Schreibweise | Beispiel |
|---|---|---|
| `Entero` | Eine ganze Zahl | `12` |
| `Flotante` | Eine Zahl (`nan` und Unendlich werden abgelehnt) | `1.5` |
| `Booleano` | `true`/`false` (oder `1`/`0`) | `true` |
| `Texto` | Der Text, wie er ist | `assets/sonido.ogg` |
| `Vec2`, `Vec3`, `Vec4` | Die Zahlen, durch Leerzeichen oder Kommas getrennt | `1 2 3` |
| `Enumeracion` | Einer der zulässigen Werte | `Puntual` |

Die je Komponententyp verfügbaren Variablen (in Klammern die zulässigen Werte oder der Bereich; ein Wert außerhalb des Bereichs wird mit Begründung abgelehnt, und die Szene bleibt unverändert):

| Komponente | Variablen |
|---|---|
| `Transform` | `position`, `scale`, `rotationAngle`, `rotationAxis` |
| `RigidBody` | `mass`, `active`, `useGravity`, `gravityScale`, `friction`, `sensor`, `layer`, `ccd`, `canSleep`, `freezePositionX/Y/Z`, `freezeRotationX/Y/Z` |
| `Light` | `type` (`Direccional`, `Puntual`, `Spot`), `ambient`, `diffuse`, `specular`, `attenuationConstant`, `attenuationLinear`, `attenuationQuadratic`, `spotCutOff` |
| `CameraComponent` | `fov` (1 bis 179), `projection` (`Perspectiva`, `Ortografica`), `orthoSize` (> 0), `nearPlane` (> 0), `farPlane` (> 0), `speed` (>= 0), `pintar` (Live-Vorschau) |
| `Material` | `ambient`, `diffuse`, `specular`, `emission`, `shininess`, `diffuseMap`, `specularMap`, `normalMap`, `emissionMap` |
| `Materiales` | `selectedRegion` |
| `Color` | `color` |
| `Grid` | `visible`, `color`, `size`, `separation` |
| `SpriteRenderer` | `texturePath`, `tint`, `size`, `uvRect` |
| `AudioSource` | `clipPath`, `volume`, `loop`, `autoplay` |
| `Musica` | `volume`, `fadeDuration`, `autoplay`, `repeatList` |
| `InterfaceComponent` | `htmlPath`, `active`, `anchor`, `offset`, `autoSize`, `size`, `z` |
| `Canvas` | `orden`, `renderMode` (`Pantalla`, `Camara`, `Mundo`), `camera` (Name des Objekts mit der Kamera; leer: die aktive Kamera des Spiels), `planeDistance` (> 0), `pixelsPerUnit` (> 0) |
| `EsfereCollider`, `CubeCollider` | `radius`, `visibleInScene` |
| `CapsuleCollider` | `radius`, `height`, `axis` (`X`/`Y`/`Z`), `visibleInScene` |
| `MallaCollider`, `TilemapCollider`, `TerrenoCollider` | `visibleInScene` |
| `Skybox` | `visible`, `facePositiveX/NegativeX/PositiveY/NegativeY/PositiveZ/NegativeZ` |
| `Animador2D` | `columns`, `rows`, `firstFrame`, `lastFrame`, `fps`, `loop`, `playing` |
| `Model` | `path` |
| `Script` | `sourcePath`, `componentName`, `deferredLoad` |
| `Tilemap` | `tilesetPath` |
| `Terreno` | `dataPath`, `size`, `detailDistance`, `resolution` (Eckpunkte pro Seite, 2^n + 1), `layerCount`, `layers` (die Liste als JSON: `[{"name", "color": [r, g, b], "texture", "textureSize"}]`) und für die ersten vier Ebenen `layer0Color`…`layer3Color`, `layer0Texture`…`layer3Texture`, `layer0TextureSize`…`layer3TextureSize` |

Hinweise:

- Die Rotation der Engine ist ein globaler Winkel plus eine Achse: Deshalb wird
  sie als zwei Variablen (`rotationAngle` in Grad und `rotationAxis`) statt als
  eine bereitgestellt.
- Materialfarben sind RGB: Die Engine setzt den Alphakanal fest auf 1.
- Das Ändern der Variablen `sourcePath` eines `Script` verwirft das geladene
  Verhalten, sodass die Engine es neu kompiliert.
- Werte werden **vor** dem Anwenden **geprüft**: Ein Text, der nicht zum Typ
  passt (zum Beispiel `abc` in einer numerischen Variablen), wird mit Grund
  abgelehnt, und die Szene ändert sich nicht.

---

---

## 20. Partikel und Effekte

Ein **Partikelemitter** ist eine Komponente: Er wird jedem Objekt über den
Inspektor hinzugefügt (Tab „Komponente hinzufügen“) und gibt Partikel an der
Position des Objekts ab. Ohne weitere Einstellungen ist jedes Partikel ein
einfarbiges Quad, das in Richtung des Emitters davonschießt und am Ende seiner
Lebensdauer erlischt.

### 20.1 Was sich bearbeiten lässt

Das Panel des Emitters enthält:

| Feld | Was es tut |
|---|---|
| Aktiv | Schaltet die Emission aus oder ein, ohne die Komponente zu entfernen |
| Partikel pro Sekunde | Wie viele Partikel pro Sekunde abgegeben werden |
| Minimale Lebensdauer / Maximale Lebensdauer | Wie lange sie leben (in Sekunden) |
| Minimale Geschwindigkeit / Maximale Geschwindigkeit | Wie schnell sie austreten (Welteinheiten pro Sekunde) |
| Minimale Größe / Maximale Größe | Wie groß sie entstehen (Welteinheiten) |
| Farbe | Die Farbe, mit der sie entstehen |
| Richtung | Die Achse des Emissionskegels |
| Streuung | Wie weit sich der Kegel öffnet (0 = alle in Richtung, 1 = 90-Grad-Kegel) |
| Schwerkraft | Die konstante Beschleunigung, die auf sie wirkt |
| Luftwiderstand | Der Anteil der Geschwindigkeit, den sie pro Sekunde verlieren |
| Rotation / Rotationsgeschwindigkeit | Die Drehung des Quads |
| Pfad (Effektprofil) | Das JSON des Effekts (optional): von Hand eingegeben oder durch Ziehen der `.json` aus dem Inhaltsbrowser zugewiesen; **Entfernen** leert es |
| Partikeltextur | Bild, das beim Zeichnen die Textur des Profils ersetzt (wird durch Ziehen aus dem Browser zugewiesen; optional) |

Partikel werden nach den Sprites gezeichnet, mit additivem Blending, und
schreiben keine Tiefe: Die Zeichenreihenfolge entscheidet über die Überlappung.

### 20.2 Das Effektprofil

Ein Profil ist eine JSON-Datei, die einen vollständigen Effekt beschreibt: die
Textur, die Lebensdauer, die Geschwindigkeit, die Schwerkraft und die **Größen-
und Farbkurven** über die Lebensdauer. Mit Profil haben dessen Werte Vorrang
vor denen des Emitters (außer der Rate, die weiterhin dem Emitter gehört).

Das Format:

```json
{
  "version": 1,
  "nombre": "Humo",
  "textura": "particulas/humo.png",
  "vida": [0.6, 1.2],
  "velocidad": [1.0, 2.0],
  "aceleracion": [0.0, -1.0, 0.0],
  "rozamiento": 0.2,
  "tamanos": [0.4, 1.0, 1.2],
  "colores": [[1, 1, 1, 0.6], [0.5, 0.5, 0.5, 0.0]]
}
```

- `vida` und `velocidad` sind Paare `[Minimum, Maximum]`.
- `aceleracion` ist ein Tripel (x, y, z).
- `tamanos` sind die Größenfaktoren je Kurvenpunkt: Der erste ist die Geburt,
  der letzte der Tod; dazwischen wird linear interpoliert. Eine Größe von 0.4,
  die auf 1.2 ansteigt, lässt das Partikel wachsen.
- `colores` sind die RGBA-Farben je Kurvenpunkt, nach derselben Konvention.
  Eine Farbe, die zu Alpha 0 geht, lässt das Partikel erlöschen.

Alle Felder sind optional. Ist das JSON fehlerhaft (ein umgekehrter Bereich,
eine Farbe mit weniger als vier Komponenten), bleibt der Emitter ohne Profil
und das Panel zeigt den Grund.

Der Pfad des Profils wird **relativ zum Assets-Ordner** des Projekts
gespeichert, genau wie die Texturen der Materialien.

### 20.3 Das Fenster „Animationen und Partikel“

Das Fenster **Animationen und Partikel** (Menü **Fenster**) ist die Werkstatt
für Effekte: Es konfiguriert das Profil, ohne dass ein Objekt vorhanden sein
muss, und erzeugt die Datei, die anschließend auf einen Emitter gezogen wird.

- **Tab „Partikel“**: bearbeitet das aktuelle Profil (Name, Lebensdauer,
  Geschwindigkeit, Beschleunigung, Luftwiderstand, Textur und die Größen- und
  Farbkurven, ein Punkt pro Zeile). Der Button **Profil erzeugen** schreibt es
  als `Particulas/<Name>.json` in die Assets des Projekts: Es erscheint im
  Inhaltsbrowser und wird von dort auf das Profilfeld eines
  `EmisorParticulas` gezogen. Das Erzeugen verlangt einen gültigen Namen und
  überschreibt keinen vorhandenen Effekt.
- Wird eine Profil-`.json` auf den Ladebereich des Tabs gezogen, kommt sie zum
  Nachbearbeiten und erneuten Erzeugen zurück in den Editor.
- **Prefabs** werden über die **Hierarchie** verwaltet: Sie werden durch
  Ziehen ihrer `.prefab` auf das Panel instanziiert und per Rechtsklick auf das
  Objekt gespeichert (**Prefab erstellen**). Der vollständige Ablauf steht in
  Kapitel 4, „Prefabs: ganze Hierarchien wiederverwenden“.
- **Tab „Animationen“**: verweist darauf, wo eine 2D-Animation konfiguriert
  wird (der Inspektor der Komponente `Animador2D`); eine eigene Werkstatt für
  Animationen kommt zusammen mit einem Asset-Format dafür.

### 20.4 Wie es ausgeführt wird

Die Simulation läuft im Editor und im Spiel: Ein Effekt ist schon beim
Bearbeiten sichtbar. Die Zahl lebender Partikel ist begrenzt (standardmäßig
4000), sodass ein Effekt mit vielen Emittern den Frame nicht einbrechen lassen
kann: Ist das Limit erreicht, wird das älteste Partikel verworfen.

Partikel sind **kinematisch**: Sie kollidieren nicht mit der Physik. Soll ein
Effekt abprallen, müsste das gegen die Welt geprüft werden.

### 20.5 Über die Konsole

Der Emitter ist eine Komponente wie jede andere, daher ändert ihn die
Inspektions-API (Abschnitt 19) wie jede andere: `scene.component.create` mit
dem Typ `EmisorParticulas` und `scene.component.set` mit seinen Variablen
(`rate`, `lifeMin`, `lifeMax`, `speedMin`, `speedMax`, `sizeMin`, `sizeMax`,
`color`, `direction`, `dispersion`, `gravity`, `drag`, `rotation`,
`rotationSpeed`, `profilePath` und `active`).

---

## 21. Native Spieloberfläche (Canvas)

Abschnitt 9 beschreibt die **Web**-Oberfläche (eine `.html`-Seite, die im Spiel
angezeigt wird). Dieser beschreibt die **native** Oberfläche: Panels, Bilder,
Texte und Schaltflächen, die die Engine zeichnet, ohne Browser und ohne dass
man HTML kennen muss.

Beide bestehen nebeneinander: Eine Szene kann eine Weboberfläche und ein oder
mehrere Canvas haben.

### 21.1 Die Oberfläche anlegen

- Rechtsklick in der Hierarchie oder in der Szenenansicht, Menü **UI**:
  **Canvas**, **Panel**, **Bild**, **Text** oder **Schaltfläche**.
- Liegt das ausgewählte Objekt in einem Canvas, wird das neue Element als sein
  Kind angelegt. Sonst wird ein neuer Canvas angelegt und das Element kommt
  hinein.
- Die **Schaltfläche** bringt ein Text-Kind mit der Beschriftung mit, über die
  ganze Schaltfläche gestreckt.
- Jedes Element ist ein Objekt der Hierarchie: Es wird umbenannt, umsortiert,
  aktiviert oder deaktiviert und rückgängig gemacht wie jedes andere Objekt.
  Ein deaktiviertes Objekt wird mitsamt seinen Kindern ausgeblendet.
- Die Oberflächenkomponenten (`RectTransformUI`, `ImagenUI`, `PanelUI`,
  `TextoUI` und `BotonUI`) lassen sich nur einem Objekt hinzufügen, das einen
  `Canvas` hat oder unter einem hängt.
- **In der Szenenansicht**: Ist ein Canvas oder eines seiner Elemente
  ausgewählt, zeigt die Ansicht den Bildschirm des Canvas in einem Rahmen in
  der Größe seiner Referenzauflösung (mit dem Telefonsimulator den Bildschirm
  des Telefons). Bei diesen Objekten erscheint das 3D-Gizmo nicht, und der
  Inspektor blendet den Abschnitt Transformation aus, weil das Rechteck die
  Position bestimmt.
  - Ein Klick auf ein Element wählt es aus, Ziehen verschiebt es. Gewählt wird
    das Element auf derselben Ebene wie die Auswahl; ein Doppelklick geht in
    das Kind darunter (zum Beispiel die Beschriftung einer Schaltfläche). Ein
    Klick auf eine leere Stelle des Rahmens wählt den Canvas.
  - Die Griffe des ausgewählten Elements ändern seine Größe bei fester
    Gegenkante. Der Punkt ist der Pivot: Ziehen verschiebt das Element nicht.
    Die Rauten markieren die Anker. Jede Änderung lässt sich mit Strg+Z
    rückgängig machen.

### 21.2 Komponenten

- **Canvas**: die Wurzel einer Oberfläche.
  - **Modus**: **Bildschirm** (über dem ganzen Spiel), **Kamera** (auf einer
    Ebene vor einer Kamera) oder **Welt** (ein Schild in der Szene). Die
    letzten beiden erklärt Abschnitt 21.6.
  - **Zeichenreihenfolge**: Bei mehreren Canvas liegt der mit der höchsten
    Reihenfolge oben.
  - **Skalierung**: **Konstante Pixel** mit einem festen
    **Skalierungsfaktor** oder **Mit Bildschirm skalieren** mit einer
    **Referenzauflösung** und einem Wert **Breite oder Höhe**, der von „folgt
    der Breite“ (0) bis „folgt der Höhe“ (1) reicht.
- **RectTransformUI**: das Rechteck des Elements relativ zu dem seines
  Elternteils.
  - **Anker min** und **Anker max**: Anteile von 0 bis 1 ab der oberen linken
    Ecke des Elternteils. Stimmen sie überein, bleibt das Element an diesem
    Punkt; unterscheiden sie sich, streckt es sich mit dem Elternteil und die
    Größe wird zur Spanne addiert. Die Voreinstellungen bieten die neun
    Positionen und **Strecken**.
  - **Pivot**: der Punkt des Elements, der auf den Anker gesetzt wird.
  - **Position** und **Größe**: in Pixeln der Referenzauflösung.
- **PanelUI**: ein farbiges Rechteck. **Blockiert den Zeiger** entscheidet, ob
  es Klicks auf das Darunterliegende abfängt.
- **ImagenUI**: eine von einer Farbe getönte Textur. Der Pfad wird relativ zum
  Assets-Ordner gespeichert.
- **TextoUI**: Text, Schriftgröße, Farbe, Ausrichtung (links, mittig oder
  rechts) und **Zeilen umbrechen**. Die Größe skaliert mit dem Canvas.
- **BotonUI**: Farben für normal, Zeiger darüber und gedrückt, sowie
  **Interaktiv**. Hat das Objekt eine `ImagenUI`, nutzt die Schaltfläche deren
  Textur und nimmt deren Farbe als Tönung. Eine nicht interaktive Schaltfläche
  wirkt abgedunkelt und bekommt keine Klicks.

Ein Objekt ohne `RectTransformUI` zeichnet nichts, und seine Kinder werden
relativ zum Rechteck seines Elternteils platziert.

### 21.3 Reihenfolge und Maus

In einem Canvas wird in der Reihenfolge der Hierarchie gezeichnet: das
Elternteil vor seinen Kindern und unter Geschwistern liegt das unterste oben.
Die Platzierung wird von selbst neu berechnet, wenn sich die Fenstergröße
ändert.

Die Schaltfläche ist das einzige interaktive Element. Das oberste Element unter
dem Zeiger bekommt die Maus: Eine Schaltfläche erhält den Klick, und ein Panel
oder Bild, das den Zeiger blockiert, verdeckt das Darunterliegende. Solange der
Zeiger über der Oberfläche ist, **dreht das Spiel die Kamera nicht mehr mit der
Maus**.

Der Klick wird **per Abfrage** geliefert, nicht per Callback: Ein Skript fragt
in seinem Update, ob die Schaltfläche in diesem Frame gedrückt wurde. Der
Zustand wird am Ende des Frames gelöscht, ein Klick wiederholt sich also nicht.

### 21.4 Aus Skripten

Das Handle der Oberfläche ist das Objekt mit dem `Canvas`, und jedes Widget ist
ein Kindelement, das über seinen **Namen** gesucht wird, in beliebiger Tiefe.
In C++ kann man das Feld deklarieren und den Canvas aus seinem Inspektor
ziehen (Schaltfläche **Oberfläche einem Skript zuweisen**):

```cpp
// El campo apunta al objeto del Canvas arrastrado.
REFLECT_COMPONENTE(hud, "Canvas")
```

Man kann sie auch über den Namen des Objekts holen:

```cpp
// C++
void* hud = servicios->interfazNativaDeObjeto("HUD");
servicios->interfazNativaEstablecerTexto(hud, "vida", "80");
if (servicios->interfazNativaBotonPulsado(hud, "botonStart")) {
    servicios->interfazNativaEstablecerVisible(hud, false);
}
```

```java
// Java
long hud = Nativo.interfazNativaDeObjeto("HUD");
Nativo.interfazNativaEstablecerTexto(hud, "vida", "80");
if (Nativo.interfazNativaBotonPulsado(hud, "botonStart")) {
    Nativo.interfazNativaEstablecerVisible(hud, false);
}
```

`interfazNativaDeObjeto` nimmt den Namen des Canvas-Objekts oder eines
beliebigen Objekts, das darunter hängt. `interfazNativaEstablecerVisible`
aktiviert oder deaktiviert das Canvas-Objekt, und
`interfazNativaEstablecerTexto` ändert die `TextoUI` des Elements oder, wenn es
keine hat, den ersten Text darin (etwa die Beschriftung einer Schaltfläche).

Die Funktionen stehen in der Diensttabelle von Abschnitt 13.4 (C++) und in der
Tabelle von Abschnitt 15.2 (Java). Alle vertragen ein Null-Handle (sie tun
nichts) und geben `false` zurück, wenn kein Element diesen Namen hat.

### 21.5 Unterschiede zur Weboberfläche

- Die native braucht keine Browser-Engine: Die Engine zeichnet die Elemente
  mit ihrer eigenen Bildschirmzeichnung.
- Die Schrift ist die mitgelieferte Schriftart der Engine, pro Element
  skaliert. Eine eigene TTF gibt es noch nicht.
- Die Platzierung bezieht sich auf das **Fenster**, nicht auf den 3D-Viewport:
  Im Editor wird der Canvas bei sichtbaren Panels über ihnen gezeichnet.
- Elemente werden über den Namen gesucht; es gibt keinen JSON-Zustandsbaum wie
  bei der Weboberfläche.
- Szenen, die mit der früheren nativen Oberflächenkomponente (`UIComponent`)
  gespeichert wurden, laden ohne sie: Die Engine warnt, und die Oberfläche wird
  mit einem Canvas neu aufgebaut.

### 21.6 Canvas im Raum: Modi Kamera und Welt

Die Modi **Kamera** und **Welt** zeichnen den Canvas auf einer Ebene der
3D-Szene statt über dem Fenster. Elemente, Skalierung und Skripte funktionieren
wie im Bildschirmmodus.

- **Kamera**: Der Canvas füllt eine Ebene vor einer Kamera im gewählten
  **Abstand** (in Welteinheiten) und deckt genau das ab, was diese Kamera
  sieht. Das eignet sich für ein HUD, das hinter Objekten liegt, die näher als
  die Ebene sind, oder für eine Oberfläche mit Perspektive.
  - **Kamera**: das Objekt mit der Kamera. **Aktive Kamera des Spiels** folgt
    der jeweils aktiven Kamera. Gibt es den Namen nicht, warnt der Inspektor und
    die aktive Kamera wird verwendet.
  - Nur seine Kamera sieht ihn. Der Editor zeigt ihn auch in seiner Ansicht vor
    dieser Kamera, damit er sich aufbauen lässt.
- **Welt**: Der Canvas ist ein Schild in der Szene, auf der XY-Ebene seines
  Transforms und nach +Z gerichtet. Er wird mit dem Gizmo wie jedes Objekt
  verschoben, gedreht und skaliert, und seine Elemente folgen ihm.
  - **Pixel pro Einheit**: wie viele Pixel der Referenzauflösung in eine
    Welteinheit passen. Bei 100 misst ein Canvas mit 400 × 200 genau 4 × 2
    Einheiten.
  - Die Größe des Canvas ist seine Referenzauflösung und ändert sich nicht mit
    dem Fenster.
- **Tiefe und Text**: Nähere Objekte verdecken den Canvas. Text wird mit der
  mitgelieferten Schriftart Noto Sans gezeichnet und bleibt aus der Nähe wie aus
  der Ferne scharf. Beim Export nimmt das Spiel die Schrift im Ordner `Fuentes`
  mit.
- **Maus**: Der Klick wird mit einem Strahl von der aktiven Kamera berechnet,
  und ein Collider (`CubeCollider` oder `EsfereCollider`), der näher als der
  Canvas liegt, blockiert ihn. Canvas im Bildschirmmodus bekommen die Maus vor
  allen anderen. Liegen danach mehrere Canvas unter dem Zeiger, kommen zuerst
  die im Kameramodus und dann die übrigen vom nächsten zum fernsten. Ein
  Element, das die Maus blockiert, hält sie für die dahinter auf; eine leere
  Fläche lässt sie durch.
- **Mehrspieler**: Das Netzwerk der Engine repliziert keine Objekte; jeder
  Spieler lädt dieselbe Szene und zeichnet seine eigenen Canvas. Ein Schild im
  Weltmodus sehen alle, jeder aus seiner Kamera, und ein HUD im Kameramodus
  gehört nur dem lokalen Spieler. Eine Änderung per Skript (ein Text, den
  Canvas ausblenden) bleibt auf diesem Rechner: Damit die anderen sie sehen,
  schickt das Skript sie mit `redEnviar`, und jeder wendet sie beim Empfang
  an. Klicks sind immer lokal. Für ein HUD lässt man die Kamera am besten auf
  **Aktive Kamera des Spiels**: Tragen die Avatare anderer Spieler eine Kamera
  mit demselben Namen, könnte der Name eine davon wählen.
- **Im Editor**: Der Canvas ist in der Szenenansicht sichtbar. Ein Klick auf ein
  Element wählt es aus, Ziehen verschiebt es auf der Ebene des Canvas; Strg+Z
  macht es rückgängig. Ein Klick auf eine leere Fläche wählt den Canvas. Die
  Ansicht umrandet den Canvas und das ausgewählte Element.

---

## 22. Bildschirmeffekte

Ein Bildschirmeffekt ist ein Fragment-Shader des Projekts (`.frag` oder
`.glsl`), der auf das bereits gezeichnete Bild der Szene angewendet wird:
Vignette, Tönung, Zeitlupe, Rauschen, Unschärfe – was immer der Shader tut.
Die Engine bringt keine eigenen Effekte mit; sie bringt die Kette, die sie
anwendet, die Komponente, die sie in die Szene setzt, und den Arbeitsbereich,
um sie zu schreiben.

### 22.1 Die Komponente EfectoPantalla

Sie wird wie jede Komponente hinzugefügt (**Komponente hinzufügen** →
**EfectoPantalla**), und ein Objekt kann mehrere haben.

- **Shader**: das Fragment des Projekts (aus dem Explorer ziehen).
- **Modus Kamera**: Der Effekt ist immer in der gewählten **Kamera** zu sehen
  (oder in der aktiven Spielkamera).
- **Modus Zone**: Der Effekt ist zu sehen, wenn die Kamera innerhalb einer
  **Box** oder **Kugel** der angegebenen **Größe** ist, die um das Objekt
  zentriert ist und sich mit seinem Transform dreht und skaliert.
  **Überblendabstand**: Einheiten außerhalb der Zone, in denen der Effekt
  allmählich erscheint.
- **Intensität** (0 bis 1), **Einblenden** und **Ausblenden** in Sekunden.
- **Reihenfolge**: Die Effekte werden vom kleinsten zum größten Wert
  angewendet. **Priorität**: Wenn zwei Zonen denselben Shader verwenden,
  gewinnt die mit der höheren Priorität.
- **Im Editor anzeigen**: Der Effekt ist auch in der Szenenansicht zu sehen.
- **Parameter**: Der Inspector liest die `uniform`s, die der Shader deklariert,
  und zeigt sie zum Bearbeiten an (float, vec2, vec3, vec4, Farbe und Textur).
  Ein `vec4` mit dem Wort `color` im Kommentar wird als Farbe bearbeitet. Wenn
  sich der Shader ändert, aktualisiert sich die Liste von selbst.

Effekte aus Skripten werden nach denen der Komponenten angewendet.

### 22.2 Einen Effekt schreiben

Das Fragment bindet `efecto_comun` ein, das das Bild und die Hilfsfunktionen
bereitstellt. `uIntensidad` reicht von 0 bis 1: Der Effekt sollte mit diesem
Wert mit dem Originalbild mischen, damit die Überblendungen funktionieren.

```glsl
#version 330 core
#include "efecto_comun"

uniform vec4 uTinte;  // color del tinte
uniform float uVineta;

void main() {
    vec3 original = muestra(vUv);
    vec3 conEfecto = original * uTinte.rgb * vineta(vUv, uVineta);
    FragColor = vec4(mix(original, conEfecto, uIntensidad), 1.0);
}
```

- Eingaben: `vUv` (Koordinate von 0 bis 1), `uEscena` (das Bild),
  `uResolucion` (Pixel), `uTiempo` (Spielsekunden), `uTiempoEfecto` (Sekunden,
  seit der Effekt sichtbar ist), `uIntensidad` und `uParametros` (vec4, den die
  Skripte setzen).
- Hilfsfunktionen: `muestra(uv)`, `luminancia(color)`, `azar(p)`, `ruido(p)`,
  `ruidoFractal(p)`, `desenfoque(uv, radio)`, `distanciaCentro(uv)`,
  `vineta(uv, fuerza)` und `cuadroCine()`.
- Beim Speichern der Datei lädt das Spiel im Play-Modus sie selbst neu. Wenn
  sie nicht kompiliert, wird der Effekt übersprungen und der Fehler landet in
  der Konsole; der Arbeitsbereich Efectos zeigt ihn schon beim Tippen.

### 22.3 Der Arbeitsbereich Efectos

Der Reiter **Efectos** (`Ctrl+4`) ist die Shader-Werkstatt:

- Links die `.frag`- und `.glsl`-Dateien des Projekts und **Neuer Effekt**,
  der `Efectos/<Name>.frag` aus einer Vorlage erstellt.
- In der Mitte das Fragment mit GLSL-Hervorhebung. **Speichern** oder
  `Ctrl+S`. Kompilierfehler erscheinen unter dem Code.
- Rechts die Live-Vorschau: der Effekt auf einem Testmuster oder einem
  **Testbild** des Projekts, mit Intensität, `uParametros`, der Zeit (lässt
  sich anhalten) und den Shader-Parametern. Er wird beim Tippen neu kompiliert,
  ohne zu speichern.
- **Zum ausgewählten Objekt hinzufügen** setzt eine `EfectoPantalla` mit diesem
  Shader und den getesteten Werten auf das in der Szene ausgewählte Objekt
  (`Ctrl+Z` macht es rückgängig).

### 22.4 Aus Skripten

Ein Skript schaltet Effekte ohne Komponente ein, aus und passt sie an. Der
Pfad ist relativ zum Projektordner. Sie sind nur im Spiel zu sehen und werden
beim Anhalten der Simulation entfernt.

```cpp
// C++: blendet in 0,2 s ein und in 0,5 s aus
fijarEfectoPantalla("Efectos/lento.frag", 1.0f, 0.2f);
fijarParametroEfectoPantalla("Efectos/lento.frag", 0, 0.8f);  // uParametros.x
fijarEfectoPantalla("Efectos/lento.frag", 0.0f, 0.5f);
```

```java
// Java
Nativo.fijarEfectoPantalla("Efectos/lento.frag", 1.0f, 0.2f);
float ahora = Nativo.efectoPantalla("Efectos/lento.frag");
Nativo.quitarEfectosPantalla();
```

Die Funktionen stehen in der Dienste-Tabelle von Abschnitt 13.4 (C++) und in
der von Abschnitt 15.2 (Java). Kotlin und Rust haben dieselben
(`fijarEfectoPantalla`, `fijar_efecto_pantalla`).

---
