# DocuTecnicoBugs — Technisches Protokoll von Fehlern durch Grenzen von Werkzeugen

[Español](DocuTecnicoBugs.md) · [English](DocuTecnicoBugs.en.md) · [Português](DocuTecnicoBugs.pt.md) · [Русский](DocuTecnicoBugs.ru.md) · **Deutsch** · [日本語](DocuTecnicoBugs.ja.md)

> **Zweck**: Fehler dokumentieren, deren Ursache kein logischer Fehler im Code ist, sondern eine **Einschränkung, ein nicht offensichtliches Verhalten oder eine Latenz eines externen Werkzeugs** (Dateisystem, Compiler, Grafik-API, Abhängigkeit, Betriebssystem usw.). Es hilft Agenten (und Menschen), das Muster zu erkennen, die bekannte Abhilfe anzuwenden und Gelöstes nicht erneut zu untersuchen.

---

## 1. Erstes Konzept: **Verzögerte Cache-Invalidierung durch `mtime`-Latenz im Dateisystem**

### 1.1 Problembeschreibung
Beim Löschen einer Datei oder eines Ordners mit `std::filesystem::remove/remove_all` wird die **`mtime` (Änderungszeit) des übergeordneten Verzeichnisses** auf manchen Dateisystemen / Betriebssystemen / Konfigurationen **nicht sofort aktualisiert**. Das bricht die Invalidierung von Caches, die durch den Vergleich der `mtime` entscheiden, ob das Verzeichnis neu gelesen wird.

### 1.2 Symptome
- Die UI **aktualisiert sich nach dem ersten Löschen nicht** (das „Geister“-Element bleibt sichtbar).
- Das Element verschwindet **beim Fensterwechsel**, **beim Anlegen einer anderen Datei** oder **beim Erzwingen eines manuellen Neuscans** (Aktionen, die die `mtime` aktualisieren oder den Cache auf anderem Weg invalidieren).
- Es gibt keinen Fehler in der Konsole; das Löschen **war auf der Festplatte erfolgreich**.

### 1.3 Grundursache
```cpp
// Lógica de cache típica (vulnerable):
const auto mtime = FileManager::mtimeDirectorio(path);
if (path != cacheCarpeta || mtime != cacheMtime) {
    // Re-lee directorio
} else {
    // Usa cache ANTIGUO → muestra entrada borrada
}
```
`std::filesystem::last_write_time(dir)` kann für ein unbestimmtes Zeitfenster (ms bis Sekunden je nach FS/OS) den Wert **von vor dem Löschen** zurückgeben.

### 1.4 Kanonische Lösung (Muster R7 — Explizite Invalidierung)
**Die Cache-Invalidierung unmittelbar nach der verändernden Operation erzwingen**, bevor erneut gelesen wird:

```cpp
// En contentGUI() / equivalente, ANTES de recorrer()/re-leer:
if (!archivoAEliminarConfirmado.empty()) {
    fileManager->eliminarArchivo(archivoAEliminarConfirmado);
    // >>> INVALIDACIÓN EXPLÍCITA <<<
    cacheCarpeta.clear();
    cacheMtime = std::filesystem::file_time_type{}; // epoch = "nunca visto"
    archivoAEliminarConfirmado.clear();
}
if (!carpetaAEliminarGridConfirmada.empty()) {
    if (fileManager->eliminarCarpeta(carpetaAEliminarGridConfirmada)) {
        sel->contadorCambios++; // rescanea árbol
    }
    // >>> INVALIDACIÓN EXPLÍCITA <<<
    cacheCarpeta.clear();
    cacheMtime = std::filesystem::file_time_type{};
    carpetaAEliminarGridConfirmada.clear();
}

recorrer(destFolder); // Ahora SÍ re-lee porque cache inválido
```

**Kern**: Die Invalidierung ist **synchron, deterministisch und hängt nicht vom FS ab**.

---

## 2. Protokoll bekannter Fälle des ersten Konzepts

| # | Ort | Operation | Werkzeug/FS | Angewandte Korrektur | Commit |
|---|-----------|-----------|----------------|--------------|--------|
| 1 | `ContentFolderInterface::contentGUI()` | Datei löschen (Raster) | `std::filesystem` / NTFS / MSYS2 | Manuelle Invalidierung `cacheCarpeta.clear()` + `cacheMtime = {}` | `feat(gui): eliminar archivos y carpetas desde el grid del explorador` |
| 2 | `ContentFolderInterface::contentGUI()` | Ordner löschen (Raster) | Ebenso | Ebenso + `contadorCambios++` für den Baum | Ebenso |
| 3 | `TreeFilesInterface::contentGUI()` | Ordner löschen (Baum) | Ebenso | Verwendete bereits Muster R7: verzögertes `carpetaAEliminar` + Neuscan über `contadorCambios` | Bereits vorhanden |
| 4 | `SoltarEnCarpeta.h` + `ContentFolderInterface` | **Ablegen zwischen Panels** (Raster → Baum / Raster → Raster in anderem Ordner) | `std::filesystem` / NTFS / MSYS2 | Immer `contadorCambios++` (Datei oder Ordner) + explizite Invalidierung des Raster-Caches von Quelle **und** Ziel (`cacheCarpeta.clear(); cacheMtime = {}`) | `fix(explorador): invalidar cache grid al mover entre paneles` |
| 5 | `ContentFolderInterface::initGUI()` (Menü „Copy Exist File“) | Eine Systemdatei in den sichtbaren Ordner kopieren | `std::filesystem` / NTFS / MSYS2 | Explizite Invalidierung des Raster-Caches (`invalidarCache()`) nach dem Kopieren | `feat(explorador): arrastrar y pegar archivos del sistema` |
| 6 | `ContentFolderInterface::contentGUI()` | Systemdateien importieren (auf das Fenster gezogen oder mit Strg+V eingefügt) | Ebenso | `ImportarArchivos::pegar` + explizites `invalidarCache()`; `contadorCambios++` nur, wenn Ordner kopiert wurden (Dateien erscheinen nicht im Baum) | Ebenso |

> **Hinweis**: `TreeFilesInterface` **hatte diesen Fehler nicht**, weil sein Muster R7 bereits `contadorCambios++` → `refrescarArbol()` → einen vollständigen Neuaufbau des Baums erzwang (der die `mtime` des Verzeichnisses nicht verwendet). Der Fehler trat auf, als die Logik in `ContentFolderInterface` nachgebaut wurde, **ohne die explizite Invalidierung des Raster-Caches zu übernehmen**.

---

## 3. Leitfaden für Agenten: Wie man einen neuen Fehler dieser Klasse dokumentiert

### 3.1 Wann diese Vorlage gilt
Verwenden Sie sie, wenn der Fehler **ALLE** diese Bedingungen erfüllt:
- [ ] Die Operation **funktioniert** (Datei gelöscht, Kompilierung OK, Draw Call gesendet usw.).
- [ ] Der Fehler ist **sichtbar/latent**: UI, Test oder Log zeigen einen veralteten Zustand.
- [ ] Der Zustand korrigiert sich **nur**, wenn eine externe Aktualisierung erzwungen wird (Fokuswechsel, Größenänderung, neue Operation, Timer).
- [ ] Die Ursache ist **Latenz oder spätere Konsistenz einer externen API** (FS, GPU-Treiber, Compiler, JNI usw.), nicht die eigene Logik.

### 3.2 Format des Eintrags (am Ende der Tabelle in §2 anfügen)

```markdown
| N | <Archivo::Método> | <Operación> | <Herramienta/FS/SO> | <Fix> | <Commit/PR> |
```

### 3.3 Checkliste zur Abhilfe (vor dem Abschließen anwenden)
- [ ] **Den Cache/Zwischenzustand finden**, der die veralteten Daten festhält.
- [ ] Diesen Cache **unmittelbar nach der verändernden Operation explizit invalidieren**, im selben Frame / Ausführungskontext.
- [ ] **Sich für die kritische Invalidierung nicht auf `mtime`, Zeitstempel, Callbacks, Ereignisse oder Abfragen** des externen Werkzeugs verlassen.
- [ ] **Testen**: Operation → visuelle Prüfung/Assert im selben Frame → ohne zusätzliche Aktion des Benutzers.
- [ ] In dieser Datei **dokumentieren** (§2), mit Muster, Ort und Korrektur.

---

## 4. Verwandte Muster (zum Querverweis)

| Muster | Beschreibung | Wo es liegt |
|--------|-------------|------------|
| **R7 — Verzögertes Löschen mit Bestätigung** | Pfad einreihen → ein Modal bestätigt → außerhalb des Durchlaufs / in der nächsten sicheren Phase löschen | `TreeFilesInterface`, `ContentFolderInterface` |
| **Cache über die `mtime` des Verzeichnisses (R5)** | Liest nur neu, wenn sich Pfad oder `mtime` geändert haben; anfällig für FS-Latenz | `ContentFolderInterface::recorrer()` |
| **Explizite Invalidierung nach der Änderung** | `cache.clear(); timestamp = {};` nach `remove/remove_all/write` | **Dieses Dokument** |
| **Änderungszähler (`contadorCambios`)** | Einfaches Signal, um einen Neuscan komplexer Strukturen (Bäume) zu erzwingen | `FileSelection`, `TreeFilesInterface` |
| **R8 — Pfad ermitteln und das Schreiben testen** | Nicht annehmen, dass das Ziel beschreibbar ist: durch Anlegen und Löschen einer Datei testen; bei Fehlschlag den Datenordner des Benutzers verwenden und warnen | `ProjectPaths::directorioBase()` (siehe §6.4) |
| **R9 — Strukturierter Text mit Positionieren im Binärmodus** | Wenn der Leser `seekg(tellg())` zum erneuten Lesen ausführt (Vorausschau/Peek), **binär** öffnen und die Zeilen normalisieren (`\r` abschneiden): Im Textmodus übersetzt die Windows-CRT CRLF, und die Offsets sind keine exakten Bytes mehr | `SceneSerializer::load()` + `getlineLimpio()` (siehe §7.4) |
| **R10 — Das Kodierungsflag reist mit den Daten** | Akzeptiert eine API einen Block/String, dessen Kodierung von einem Flag abhängt (`CREATE_UNICODE_ENVIRONMENT`), wird das Flag **innerhalb** der Funktion entschieden, die die Daten erhält, nie beim Aufrufer | `Proceso::lanzar()` (siehe §8.4) |
| **R11 — Es zählt die Aktualität des Artefakts, nicht der Zustand des Anfragenden** | Vor dem Überschreiben einer Ausgabe anhand der **Datei**zeiten entscheiden (existiert und ist nicht älter als ihre Quelle); eine im Prozess geladene `.dll` kann unter Windows nicht überschrieben werden | `BackendCpp::compilarYCargar()` (siehe §9.4) |
| **R12 — Wer zeichnet, besitzt sein VAO** | In einem Core-Kontext braucht jedes `glDraw*` ein gebundenes VAO, auch wenn der Durchgang keine Attribute liest (`gl_VertexID`); das VAO erzeugt und bindet das Backend, nicht der Aufrufer | `OpenGL3Backend::drawFullscreenTriangle()` (siehe §10.4) |
| **R13 — Jeder Engine-Ordner in der Datenwurzel ist ein reservierter Name** | Eine Kompatibilitätsmigration, die „alles in der Wurzel“ verschiebt, nimmt auch die Ordner der Engine mit; sie müssen beim Anlegen des Ordners als reserviert deklariert werden, nicht danach | `ProjectPaths::esReservado()` (siehe §11.4) |
| **R14 — Ein eingebauter Wert ist ein Hinweis, keine Wahrheit** | Was CMake einbaut (Pfade zu Compiler, Headern, Toolchain), gehört zur bauenden Maschine: vor der Verwendung prüfen, ob es existiert, eine Umgebungsüberschreibung mit Vorrang anbieten, das Werkzeug auf der Maschine suchen und auf einen Namen zurückfallen, den der PATH auflöst | `BackendCpp::compilador()`, `vcvars64EnRaices()` (siehe §12.4) |
| **R15 — Beim Pfadvergleich zählt das native Trennzeichen** | Wer einen Pfad mit `std::filesystem` (oder mit `PATH_SEP`) baut, erzeugt das Trennzeichen seiner Plattform: Unter Windows ist `base / "logs"` `\logs`, nicht `/logs`. Ein Test, der mit einem Literal mit `/` vergleicht, besteht nur unter Linux; gegen `(fs::path(base) / ...).string()` vergleichen oder die Berechnung mit demselben Werkzeug wie der getestete Code wiederholen | `tests/EditorConfigTests.cpp` (Block `RutasLog::candidatas` und `relativizarRuta`) |
| **R16 — Die Auflösung der `mtime` hängt von der Toolchain ab, nicht vom FS** | NTFS speichert die mtime mit 100 ns, aber das Lesen von `std::filesystem::last_write_time` in der MinGW-CRT stammt aus `stat` (1 Sekunde), und sein Setter wirkt nicht auf Verzeichnisse: Ein Anlegen in derselben Sekunde wie der gespeicherte Stempel ist dort nicht beobachtbar, mit MSVC (FILETIME) schon. Wer mtimes vergleicht, um zu entscheiden (Abfrage, Cache-Invalidierung, Hot Reload), darf nicht von Sekundenbruchteilen abhängen, und ein Test dieses Vergleichs muss die Änderung in beiden Auflösungen sichtbar machen oder die Einschränkung feststellen | `FileSystemWatcher` (Ausweich-Abfrage), `tests/FileManagerTests.cpp` (Abfrage-Block) |
| **R17 — Ihre Binärdatei ist auch der Unterprozess** | Eine Mehrprozess-Engine (CEF) startet **dieselbe ausführbare Datei** mit `--type=...` neu: `CefExecuteProcess` muss am Anfang von `main` laufen, vor Log/Fenster/GL; es gibt -1 zurück, wenn der Prozess kein Unterprozess ist, und die Engine läuft weiter. Wird dort nicht abgebrochen, startet der Unterprozess die vollständige Initialisierung der Engine parallel zum Hauptprozess | `WebUIRuntime::ejecutarSubproceso` in `main.cpp` und `main_juego.cpp` (siehe §13.4) |
| **R18 — Was von der Konfiguration abhängt, pro Konfiguration erzeugen** | Ein Multi-Config-Generator (Visual Studio, Ninja Multi-Config) wertet Erzeugtes einmal pro Konfiguration aus: Was von der Konfiguration abhängt (der Pfad einer Binärdatei, `$<TARGET_FILE:...>`), kann nicht in einer einzigen gemeinsamen Datei liegen, sonst bricht CMake mit `Evaluation file to be written multiple times with different content` ab. Die Datei kommt nach `.../$<CONFIG>/...` und das Include des Verbrauchers in den Ordner seiner Konfiguration | `FunshiEngineGL/CMakeLists.txt` (erzeugter Header der Test-Plugins; siehe §14.4) |
| **R19 — Jeden Typ in Definition und Vorwärtsdeklaration mit demselben Class-Key deklarieren** | MSVC nimmt den Class-Key (`class`/`struct`) in den Symbolnamen auf: Deklariert ein Header den Typ vorab mit dem einen Key und ein anderer definiert ihn mit dem anderen, heißen Definition und Referenz unterschiedlich, und das Linken scheitert mit LNK2019, obwohl der Code identisch ist (GCC und Clang ignorieren es). Die Vorwärtsdeklaration übernimmt den Key der Definition, und die Warnung, die das vorwegnimmt (C4099 in MSVC, `-Wmismatched-tags` in GCC und Clang), wird zum Fehler | `FunshiEngineGL/src/Rendering/MeshRenderer.h`, `FunshiEngineGL/src/Rendering/DibujoModelo.h` (siehe §15.4) |
| **R21 — Über den eigenen Typ der Bibliothek erkennen, nicht über RTTI** | Eine ohne Typinformationen kompilierte Bibliothek (`/GR-` in MSVC) erzeugt ihre Tabellen virtueller Methoden ohne Zeiger auf typeinfo: `dynamic_cast` liest diesen Zeiger, und der Prozess bricht mit einer *Access Violation* in `__RTDynamicCast` ab. Das Bullet-Paket von vcpkg wird absichtlich so gebaut (die Feature `rtti` ist invertiert). Um eine Klasse zu erkennen, muss man die eigene API der Bibliothek verwenden (bei Bullet den „Shape Type“, den `getShapeType()` liefert) und nach der Prüfung einen `static_cast` | `FunshiEngineGL/src/Objetos/Componentes/Colliders/TiposShapeBullet.h` (siehe §17.4) |
| **R22 — Jede von der Festplatte gelesene Länge begrenzen** | Die Länge eines Blocks bestimmt die Datei: Sie unverändert als Reservierungsgröße zu verwenden, wirft `std::length_error` oder erschöpft den Speicher, und beides endet in `std::terminate`. Jede Länge wird durch ein Maximum pro Typ begrenzt **und** mit dem im Stream verbleibenden Inhalt abgeglichen; ungültige Daten beenden das Lesen mit einem Fehler, nie mit einem Abbruch | `FunshiEngineGL/src/Herramientas/LimitesSerializacion.h` (siehe §18.4) |
| **R23 — Das Etikett hat Vorrang vor den gespeicherten Daten** | Ein `std::variant` erlaubt nur eine aktive Alternative: Hat sich der Typ des Felds seit dem Speichern geändert, lässt sich der gespeicherte Wert nicht mehr uminterpretieren, und das Lesen wirft `std::bad_variant_access`. Beim Abgleich über den Namen wird, wenn das Etikett nicht mit dem des Felds übereinstimmt, der Standardwert des Felds verwendet | `FunshiEngineGL/src/Behaviour/Reflection/BehaviourReflection.cpp` (siehe §19.4) |
| **R24 — Das Weiterrücken des Iterators gehört in die Inkrement-Klausel** | In einer Schleife über eine verkettete Liste überspringt ein `continue` das Weiterrücken am Ende des Rumpfs, und die Schleife dreht sich ewig auf demselben Element. Steht das Weiterrücken in der Inkrement-Klausel des `for`, kann keine Anweisung im Rumpf es überspringen | `FunshiEngineGL/src/Rendering/SceneRenderer.cpp` (siehe §20.4) |
| **R25 — Die Verfügbarkeitsabfrage ist das Ergebnis des Ladens** | Prüft das Laden von Funktionszeigern dreißig Funktionen und die Verfügbarkeitsabfrage nur eine, gibt es einen Zustand, in dem das Laden fehlschlug und die Abfrage sagt, alles sei in Ordnung: Die Engine ruft einen Nullzeiger auf. Die Abfrage gibt das Ergebnis des Ladens zurück | `FunshiEngineGL/src/Rendering/Backend/GLFuncs.h` (siehe §21.4) |
| **R26 — Der Frame beginnt sauber** | Auf den Framebuffer zu zeichnen, ohne Farbe und Tiefe zu löschen, setzt voraus, dass der Treiber den Tiefenpuffer auf 1.0 gelassen hat: Nicht alle tun das. Der Tiefentest verwirft dann alles Gezeichnete, und das Fenster bleibt schwarz, ohne Fehler oder Warnung. Jeder Frame löscht Farbe und Tiefe mit der Farbe des Erscheinungsprofils, und Editor und exportiertes Spiel verwenden denselben Helfer | `FunshiEngineGL/src/Rendering/FondoEscena.h` (siehe §22.4) |
| **R27 — Was nur ein anderes Werkzeug kompiliert, auch in der Engine kompilieren** | Eine Übersetzungseinheit, die der Build der Engine ausschließt, weil ein anderes Werkzeug sie kompiliert (der Exporter erzeugt sein eigenes Projekt), bleibt in Suite und CI unkompiliert: Ihre Fehler zeigen sich erst, wenn der Benutzer exportiert, und nur auf der exportierenden Plattform. Die Engine kompiliert sie in einem eigenen Target, und das erzeugte Werkzeug deklariert die Flags, die es braucht, statt die des Arbeits-Builds zu erben | `FunshiEngineGL/CMakeLists.txt` (Target `runtime-compile-check`) und `FunshiEngineGL/src/Exportador/GameExporter.cpp` (siehe §23.4) |
| **R28 — Das Ergebnis einer Operation wird behalten und angezeigt** | Entscheidet die Oberfläche anhand des Flags „läuft“, was gezeichnet wird, erscheint die Schlussmeldung (Erfolg oder Fehler) nur, solange die Operation läuft: Am Ende erlischt das Flag, das Formular erscheint wieder, und der Benutzer sieht weder den Fehler noch die Bestätigung. Der Zustand der Operation hat explizite Phasen (Konfiguration → läuft → Ergebnis), und die Oberfläche zeichnet, was die Phase sagt; der Grund einer früheren Ablehnung bleibt im Zustand, und die Daten, die die Operation braucht, kommen über **alle** Wege, die sie öffnen können | `FunshiEngineGL/src/Exportador/EstadoExportacion.h` (siehe §24.4) |
| **R29 — Die Abhängigkeitshülle ist transitiv** | Importiert die ausführbare Datei eine Bibliothek und diese eine weitere, müssen beide neben der ausführbaren Datei liegen: Nur die direkten Abhängigkeiten zu packen, lässt den Prozess beim System nach Bibliotheken fragen, die nicht da sind | `FunshiEngineGL/src/Exportador/ImportacionesPE.h` (siehe §25.4) |
| **R30 — Jede kompilierende Operation mit ihrem eigenen Verzeichnis** | Ein Arbeitsverzeichnis mit festem Namen wird von der zweiten kompilierenden Operation geleert, während die erste noch läuft, und die erste scheitert mit Fehlern, die nicht aus ihrem Code stammen. Das Verzeichnis wird atomar reserviert und nur einmal verwendet | `FunshiEngineGL/src/Exportador/GameExporter.cpp` (siehe §26.4) |
| **R31 — Ein Leser pro Plattform hinter einem Vertrag** | Die Datei-Zwischenablage des Systems ist kein Text: Windows veröffentlicht einen binären `CF_HDROP`-Block und Linux eine `text/uri-list`. Die Domäne fragt einen Vertrag nach den Pfaden, und jede Plattform übersetzt ihr Format, wobei die Übersetzung in reinen Funktionen liegt, die ohne Zwischenablage getestet werden | `FunshiEngineGL/src/FileManager/PortapapelesParsers.h` (siehe §27.4) |
| **R32 — Das System reiht ein, die Ansicht arbeitet ab** | Abgelegte Dateien liefert die Fensterbibliothek in ihrer Ereignisschleife, außerhalb des Frames: Dort weiß die Ansicht noch nicht, welchen Ordner sie zeigt. Der Dienst reiht die Pfade ein, und die Ansicht arbeitet sie in ihrem Frame ab, wenn sie das Ziel kennt | `FunshiEngineGL/src/FileManager/ReceptorDropGlfw.h` (siehe §28.4) |

---

## 5. Leitprinzip

> **„Warten Sie nicht, bis das Werkzeug Sie warnt; invalidieren Sie den Zustand, den Sie kontrollieren, selbst.“**

Wenn Ihr Code in eine externe Ressource **schreibt** (FS, GPU, Kindprozess, Netzwerk), sind **Sie** die Quelle der Wahrheit dafür, wann sich diese Ressource geändert hat. Invalidieren Sie Ihre Caches **an derselben Stelle, an der Sie schreiben**, nicht im nächsten Frame, nicht in einem Callback, nicht in einem Timer.

Das zweite Konzept (§6) folgt demselben Geist von der anderen Seite: **Nehmen Sie
über die externe Ressource nichts an**. Wenn das Schreiben ohne Warnung
fehlschlagen kann, prüfen Sie es; wenn der Pfad möglicherweise nicht
beschreibbar ist, testen Sie ihn, bevor Sie die ganze Arbeit darauf aufbauen.

---

## 6. Zweites Konzept: **Schreiben im Installationsverzeichnis abgelehnt**

Anders als beim Konzept in §1 funktioniert die Operation hier **nicht**, und der
Grund ist, dass der Prozess keine Schreibberechtigung für den Zielpfad hat. Es
wird gesondert dokumentiert, weil die Ursache keine Latenz ist, sondern das
Berechtigungsmodell von Windows in Kombination mit einem Installer, der mit
erhöhten Rechten läuft, und einer ausführbaren Datei, die das nicht tut.

### 6.1 Problembeschreibung

Die Engine speicherte **alle** Benutzerdaten (Projekte, Szenen,
Konfigurationen, `imgui.ini`) in `<directorioEjecutable>/FunshiEngine-DATA`.
Mit dem Windows-Installer ergibt das
`C:\Program Files\FunshiEngineGL\FunshiEngine-DATA`, wo der Prozess **nicht
schreiben kann**.

### 6.2 Symptome

- Öffnen, Navigieren und Lesen in der Engine funktionieren normal (Lesezugriffe
  schlagen nicht fehl).
- Ein Projekt anlegen, die Konfiguration oder die Szene speichern **erzeugt
  keinen sichtbaren Fehler**: Der Zustand im Speicher ändert sich, und beim
  erneuten Öffnen ist nichts geblieben.
- Das sichtbare Symptom kommt später und auf anderem Weg: Beim Öffnen des
  Inspektors eines Skripts brach die Engine mit `std::bad_variant_access` ab
  (`std::get: wrong index for variant`). Ursache war die Abweichung zwischen
  dem, was die Engine **geschrieben zu haben glaubte**, und dem, was wirklich auf
  der Festplatte lag, was den `SerializeField`-Baum durcheinanderbrachte.
- Der Entwicklungsbuild in einem Benutzerordner **reproduzierte nichts**, weil
  man dort schreiben kann.

### 6.3 Grundursache

Drei Tatsachen, die einzeln harmlos wirkten und zusammen die Tür schlossen:

| # | Tatsache | Folge |
|---|-------|--------------|
| 1 | `PrivilegesRequired=admin` in der `.iss` | Der Installer läuft als Administrator und installiert nach `Program Files`. |
| 2 | Die `.iss` legt `{app}\FunshiEngine-DATA` **ohne `Permissions:`-Direktive** an | Der Ordner erbt die ACLs von `Program Files`: `Users` hat Lesen und Ausführen, **nicht** Schreiben. |
| 3 | Die `.exe` hat kein Manifest `requestedExecutionLevel` | Die Engine läuft als normaler Benutzer, ohne erhöhte Rechte, und daher ohne diese Berechtigungen. |

Erschwerend kam hinzu: **Kein Aufrufer prüfte den Rückgabewert der
Schreibvorgänge** (`crearArchivo`, `guardarGeneral`, `saveScene`, … gaben `bool`
zurück, und es wurde ignoriert). Deshalb blieb der Fehler stumm, statt als
Fehler gemeldet zu werden.

Heute installiert der Installer **pro Benutzer** (`PrivilegesRequired=lowest`,
womit Inno Setup `{autopf}` auf `%LOCALAPPDATA%\Programs` abbildet), daher liegt
der Ordner der ausführbaren Datei im Profil, und das Problem tritt bei einer
neuen Installation nicht mehr auf. Die drei Tatsachen sind auf anderen Wegen
weiterhin möglich (eine Kopie der Engine in `Program Files`, ein schreibgeschützt
eingehängter Datenordner, ein Prozess mit erhöhten Rechten), daher bleibt das
Muster des nächsten Abschnitts als Sicherheitsnetz und nicht als normaler Weg.
Außerdem wird eine Änderung des Ziels von selbst erkannt, weil die Engine die
Wurzel durch einen echten Schreibtest ermittelt: Nimmt `{app}` keine
Schreibvorgänge mehr an, landen die Daten im Benutzerordner, ohne dass etwas
angefasst werden muss.

### 6.4 Kanonische Lösung (Muster R8 — Pfad ermitteln, Schreiben testen)

**Nicht annehmen, dass das Zielverzeichnis beschreibbar ist: es testen und einen
Plan B haben.** Die Prüfung muss ein echtes Schreiben sein, keine Prüfung auf
Existenz oder Lesbarkeit, denn in `Program Files` existiert der Ordner und ist
lesbar, und trotzdem kann darin nichts angelegt werden.

```cpp
// NO alcanza: la carpeta existe y es legible, pero escribir falla.
if (fs::exists(dir)) return dir;

// Sí alcanza: se abre y se cierra un archivo; se borra acto seguido.
std::error_code ec;
fs::create_directories(fs::path(dir), ec);
if (ec) return fallback;
const fs::path prueba = fs::path(dir) / ".funshi_prueba_escritura";
{
    std::ofstream salida(prueba, std::ios::binary | std::ios::trunc);
    if (!salida.is_open()) return fallback;
}
fs::remove(prueba, ec);
return dir;
```

Ergänzende Regeln:

- **Einmal pro Prozess entscheiden**, nicht pro Aufruf: Der Test berührt die
  Festplatte, und die Antwort ist für die ganze Lebensdauer des Prozesses
  dieselbe.
- **Die Entscheidung zwischenspeichern**, mit einem `static` im
  Funktionsbereich.
- **Offenlegen, ob Plan B gegriffen hat** (`datosEnRutaDeUsuario()`), damit es
  in der Konsole oder der Statusleiste gemeldet werden kann, statt den Benutzer
  die Ortsänderung blind entdecken zu lassen.
- **Ohne Überschreiben migrieren**: Liegen Daten im vorherigen Pfad, sie **nur
  kopieren, wenn das Ziel leer ist**, nie über Vorhandenes.
- **Die Rückgabewerte der Schreibvorgänge prüfen**, wenn der Zielpfad nicht
  verlässlich ist. Regel R7 gilt weiterhin, deckt aber den Fall „ich habe
  geschrieben, und nichts ist passiert“ nicht ab.
- **Lieber einen beschreibbaren Pfad haben, als sich auf Plan B zu verlassen**:
  Eine Installation pro Benutzer (`PrivilegesRequired=lowest`) macht das Ziel
  zum Eigentum des Benutzers und beseitigt nebenbei UAC. Das Muster bleibt
  verpflichtend, weil sich das Ziel ändern kann, ohne dass es jemand
  entscheidet (schreibgeschützt eingehängter Ordner, Kopie an einen anderen
  Ort, Prozess mit erhöhten Rechten).
- **Die Entscheidung ohne die ausführbare Datei testen können**: Die Wahl
  zwischen den beiden Kandidaten wurde in
  `ProjectPathsDetalle::elegirRaizDeDatos` isoliert, ohne Cache und mit den
  Pfaden als Parameter, damit Tests sie mit falschen Pfaden prüfen können.
  „Nicht beschreibbar“ wird mit einem Pfad unter einer regulären Datei
  simuliert: Das schlägt unter Linux und Windows gleich fehl und hängt nicht
  von Berechtigungen ab.

### 6.5 Protokoll der Fälle

| # | Ort | Operation | Werkzeug/OS | Angewandte Korrektur | Commit |
|---|-----------|-----------|----------------|--------------|--------|
| 1 | `ProjectPaths::directorioBase()` | Projekt, Szene, Konfiguration und `imgui.ini` speichern | Windows / `Program Files` / ACLs des Installers | Muster R8: Schreibtest + Ausweichen auf `%APPDATA%` / `$XDG_DATA_HOME`, zwischengespeicherte Entscheidung, Migration ohne Überschreiben | `fix(configuracion): resolver la raiz de datos cuando no se puede escribir` |
| 2 | `SettingsScript.cpp` (Lesen von `SerializeField`) | Ein Feld im Inspektor bearbeiten | `std::variant` (Wirkung, nicht Ursache) | Index auf die kleinere der beiden Kardinalitäten begrenzt | Ebenso |
| 3 | `Script::cargarSiNecesario()` | Die gespeicherten Werte eines Skripts laden | `std::variant` (Wirkung, nicht Ursache) | `ReflejoScripts::alinearValores()` gleicht beim Kompilieren über den Namen ab | Ebenso |
| 4 | `redirigirSalidaALog()` in `main.cpp` | Das Start-Log schreiben | Windows / `Program Files` / ACLs des Installers | Muster R8 auf das Log angewandt: eine geordnete Liste von Kandidaten (`RutasLog::candidatas()`) —Datenwurzel, Ordner der ausführbaren Datei und temporärer Ordner des Systems—, und der **erste, der Schreiben akzeptiert**, wird verwendet; nur mit dem Ordner der ausführbaren Datei gab es kein Log, und alle Ausgaben gingen in die Konsole | `fix(ventana): escribir el log de arranque en una carpeta escribible` |
| 5 | Windows-Installer (`.iss`) | Ohne UAC installieren | UAC / ACLs von `Program Files` | `PrivilegesRequired=lowest`: Installation pro Benutzer, mit `{autopf}` auf `%LOCALAPPDATA%\Programs` abgebildet. Mit der echten ausführbaren Datei in einem schreibgeschützten Ordner geprüft: Sie schreibt dort nichts, und alles landet im Datenordner des Benutzers. Die Wahl der Wurzel wurde in `ProjectPathsDetalle::elegirRaizDeDatos` isoliert, damit sie getestet werden kann | `fix(paquete): instalar por usuario sin pedir privilegios de administrador` |

> **Hinweis**: Die Fälle #2 und #3 sind nicht die Ursache des Absturzes, sondern
> die Stelle, an der er sichtbar wird. Die Ursache ist Fall #1: Ohne ihn gäbe es
> keine Abweichung zwischen dem gespeicherten Wertebaum und den Feldern, die das
> Skript bereitstellt. Alle drei wurden behoben, weil ein Zugriff außerhalb des
> Bereichs an sich ein echter Defekt ist: Gespeicherte Szene und aktuelle
> Reflexion können immer voneinander abweichen, nicht nur, wenn das Schreiben
> fehlschlägt.
>
> Fall #4 hat außerdem eine Pointe, die nichts mit Berechtigungen zu tun hat:
> Beim Schreiben des Logs in die Datenwurzel stellte sich der Ordner `logs/` als
> ein weiterer Ordner der Wurzel heraus, und `migrarProyectosAntiguos()` zog ihn
> nach `Proyects/`. Das ist gesondert in §11 dokumentiert (Muster R13).

---

## 7. Drittes Konzept: **Irreführende Offsets in Textströmen (`tellg`/`seekg` mit CRLF)**

Anders als §1 (`mtime`-Latenz) und §6 (Schreibrechte): Hier **funktioniert**
das Lesen Byte für Byte, bis der Code in der Datei zurückspringt, um eine Zeile
erneut zu lesen, und der Stream nicht an dieselbe Stelle zurückkehrt. Die
Ursache ist, dass die Windows-CRT im Textmodus `CRLF`↔`LF` übersetzt und
`tellg()` bei dieser Übersetzung keinen physischen Offset mehr liefert, der zu
dem passt, was `seekg()` danach interpretiert.

### 7.1 Problembeschreibung

`SceneSerializer::load()` öffnete `SceneBBDDObjetos.txt` im **Textmodus**. Die
Vorausschau (`look-ahead`) von `loadPreOrder` macht mit jeder Zeile Folgendes:

```cpp
const std::streampos markerPosition = file.tellg();  // ¿posición exacta?
std::getline(file, marker);
if (marker no es "=>" ni "<=")
    file.seekg(markerPosition);                      // volver a leerla como línea
```

Im Textmodus ist dieses `seekg(tellg())` unter MinGW/libstdc++ auf Windows
**nicht idempotent**: Das erneute Lesen beginnt an einem falschen Offset.

### 7.2 Symptome

- Die Zeile des **nächsten Geschwisters** im Kinderblock wird links
  **abgeschnitten** erneut gelesen (`"ObjectN2.db"` → `"ectN2.db"`, `"basura"` →
  `"sura"`). Mit Sonden gemessen: Die Abweichung liegt zwischen **+2 und +6
  Bytes** und hängt vom Puffer ab; sie ist weder konstant noch vorhersehbar
  kumulativ.
- **Nur bei ≥2 Geschwistern auf derselben Ebene**: Mit einem Kind pro Ebene
  sieht die Vorausschau immer `"=>"` oder `"<="`, und das `seekg` wird nie
  ausgeführt (deshalb reproduzierten Roundtrips mit treppenförmiger Hierarchie
  es nicht).
- Auswirkung bei H-17 (Fehler der Geisterobjekte „Scene“, siehe
  `PLAN GENERAL DE FIX.md` §20): Mit dem bisherigen Code enthielt die
  abgeschnittene Zeile kein `"ObjectN"` → die ID blieb auf ihrem Standardwert
  `0` → `loadEntity` las `ObjectN0.db` (die Binärdatei der **Wurzel**) → es
  entstand ein Kind `Modelos3D` namens „Scene“, das sich beim Speichern mit
  eigener ID **selbst fortpflanzte**. Kein Fehler im Log: Der Code warnte nicht
  einmal.
- Der Index auf der Festplatte **sieht sauber aus** (das Speichern schreibt
  sequenziell, ohne `seekg`), daher verrät das Untersuchen der Datei nichts.

### 7.3 Grundursache

Die Übersetzung `CRLF`↔`LF` der CRT im Textmodus führt dazu, dass die Position,
die `tellg()` liefert, und die, die `seekg()` interpretiert, nicht dasselbe
messen. Die einzige Garantie für einen exakten Roundtrip ist der
**Binärmodus**, in dem Offsets wörtliche Bytes sind. (Die übrigen
`tellg`/`seekg` der Engine —`Script`, `Model`, `Material`, `Transform`,
`Modelos3D`— lesen über `Binario`, das bereits mit `std::ios::binary` öffnet:
Das Problem betraf ausschließlich den Szenenindex.)

### 7.4 Kanonische Lösung (Muster R9 — strukturierter Text mit Positionieren im Binärmodus)

**Wenn der Leser zurückspringt (`seekg(tellg())`, Peek, erneutes Lesen), binär
öffnen und die Zeilen beim Lesen normalisieren:**

```cpp
// load(): apertura en binario — offsets de bytes exactos.
std::ifstream file(pathTxt, std::ios::binary);

// helper: getline + recorte del '\r' que en binario ya no traduce nadie.
bool getlineLimpio(std::ifstream& file, std::string& line) {
    if (!std::getline(file, line)) return false;
    if (!line.empty() && line.back() == '\r') line.pop_back();
    return true;
}
```

Ergänzende Regeln:

- Das Abschneiden von `\r` muss in **allen** Lesevorgängen dieser Datei stehen
  (Hauptschleife, Vorausschau, Blocksprünge): Ein einziger nicht normalisierter
  Lesevorgang bricht `line == "<="`.
- **Mit ≥2 aufeinanderfolgenden Geschwistern testen**: Nur dieser Fall nutzt
  das `seekg` zum erneuten Lesen; ein treppenförmiger Roundtrip (1 Kind pro
  Ebene) berührt es nicht.
- Zusätzlich das Muster jeder Zeile prüfen (`ObjectN<ganzzahl>.db`) und sie mit
  Warnung überspringen, wenn sie nicht passt: Das ist das Sicherheitsnetz für
  Indizes, die mit dem alten Format **bereits** beschädigt wurden.

### 7.5 Protokoll der Fälle

| # | Ort | Operation | Werkzeug/OS | Angewandte Korrektur | Commit |
|---|-----------|-----------|----------------|--------------|--------|
| 1 | `SceneSerializer::load()` / `loadPreOrder` (Vorausschau, Zeile ≈518/563) | Die Szene des Projekts laden | MinGW/libstdc++ auf Windows, CRT im Textmodus mit CRLF | R9: binär öffnen + `getlineLimpio()`; strikte Zeilenprüfung mit Warnung | `fix(escena): impedir los objetos fantasma Scene y leer el indice en binario` |

---

## 8. Viertes Konzept: **UTF-16-Umgebungsblöcke werden ohne `CREATE_UNICODE_ENVIRONMENT` abgelehnt**

Anders als §1 (veralteter Cache), §6 (Schreibrechte) und §7 (Text-Offsets):
Hier **schlägt der Aufruf sofort fehl**, mit einem allgemeinen Fehlercode, und
irreführend ist, dass *jeder* Block ungültig erscheint —selbst der, den das
System selbst geliefert hat. Der Verdacht fällt auf den Inhalt des Blocks („mein
Parser beschädigt das UTF-16“), obwohl das Problem in einem nicht übergebenen
Flag liegt.

### 8.1 Problembeschreibung

`CreateProcessW(..., lpEnvironment, ...)` interpretiert `lpEnvironment` als
**ANSI, sofern nicht `CREATE_UNICODE_ENVIRONMENT` (0x400)** in
`dwCreationFlags` übergeben wird. Der Vertrag ist in MSDN dokumentiert, aber in
der Signatur der Funktion unsichtbar: Es gibt keinen Kodierungsparameter, nur
das Flag. Ohne es wird ein perfekt gebildeter UTF-16-Block Byte für Byte
gelesen:

```text
bloque UTF-16:   'P' 00 'A' 00 'T' 00 'H' 00 ...
leído como ANSI: "P"      ← termina en el primer NUL
```

Übrig bleibt ein „Schlüssel“ ohne `=` (oder einfach ein leerer String), und das
System antwortet mit `ERROR_INVALID_PARAMETER` (87).

### 8.2 Symptome

- `CreateProcessW` gibt **87** für **jeden** Block zurück, der Variablen
  enthält, einschließlich einer **wörtlichen Kopie** des Blocks des
  Elternprozesses und des **offiziellen** Blocks aus `CreateEnvironmentBlock`
  (userenv): Der Inhalt spielt keine Rolle, „den Parser prüfen“ ist also eine
  Sackgasse.
- Ein **leerer** Block (zwei NULs) **funktioniert** —es wirkt wie ein
  sporadischer Fehler oder einer, der von einer bestimmten Variablen abhängt.
- Derselbe Block über `CreateProcessA` (ANSI ist dort Standard)
  **funktioniert**, und auch .NET (`ProcessStartInfo.Environment`, das das Flag
  setzt): Nur die Kombination *W + UTF-16 + ohne Flag* scheitert.
- Da `lpEnvironment=NULL` (Umgebung erben) nie fehlschlägt, bleibt der Fehler
  latent, bis ein einziger Code auftaucht, der einen Block übergibt (zusätzliche
  Umgebung, Einsammeln der vcvars-Umgebung).

### 8.3 Grundursache

Im Aufruf fehlt das Flag. Diagnose durch Eingrenzen (Sonde
`FunshiEngineGL/sondas/sonda_bloque.cpp`): leerer Block ✓ / `A` mit Block ✓ /
ohne Block ✓ / `.NET` ✓ / wörtliche Kopie ✗ / userenv ✗ / beliebige Map ✗ → der
einzige Unterschied war `dwCreationFlags=0`.

### 8.4 Kanonische Lösung (Muster R10 — das Kodierungsflag reist mit den Daten)

```cpp
const DWORD flags = bloque ? CREATE_UNICODE_ENVIRONMENT : 0;
CreateProcessW(nullptr, linea, nullptr, nullptr, heredar, flags,
               bloque, cwd, &si, &pi);
```

Ergänzende Regeln:

- Das Flag wird **innerhalb** der Funktion entschieden, die den Block erhält:
  Eine API, die Blöcke akzeptiert, kann die Kodierung nicht an den Aufrufer
  delegieren —wenn der Aufrufer sich irren kann, ist dieser Fehler in der
  aufrufenden Schicht nicht testbar.
- `CreateProcessA` mit ANSI-Block braucht kein Flag; beim Umstieg von `A` auf
  `W` muss man daran denken, es hinzuzufügen (der Compiler warnt nicht).
- **Mit einem Kindprozess testen, der die Variable empfängt und meldet** (nicht
  nur `rc==0`): Ein akzeptierter, aber ignorierter Block ergäbe `rc=0` mit der
  geerbten Umgebung und bliebe unbemerkt.

### 8.5 Protokoll der Fälle

| # | Ort | Operation | Werkzeug/OS | Angewandte Korrektur | Commit |
|---|-----------|-----------|----------------|--------------|--------|
| 1 | `Proceso::lanzar()` (`src/FileManager/Proceso.cpp`) | Start mit eigener Umgebung (zusätzliche Variable und vcvars-Block) | Win32 `CreateProcessW` | R10: `CREATE_UNICODE_ENVIRONMENT`, sofern ein Block übergeben wird | `fix(scripts): invocar el compilador y los sondajes sin cmd.exe` |

---

## 9. Fünftes Konzept: **Ein geladenes Image sperrt seine Datei (Windows)**

Anders als §1 (Cache mit veralteter `mtime`), §6 (Ordnerrechte) und §8
(Umgebungskodierung): Hier ist die Datei beschreibbar, der Prozess hat die
Berechtigung, und die Operation gelingt sonst. Der Unterschied ist, dass **ein
anderer Teil des Prozesses das Image bereits geladen hat** und das System die
Datei hält, solange diese Ladung besteht. Der Fehler —Zugriff verweigert— zeigt
genau auf das, was nicht fehlt, und man verliert einen Nachmittag mit dem Prüfen
von Berechtigungen, Virenscanner und dem Löschen temporärer Dateien.

### 9.1 Problembeschreibung

`dlopen`/`LoadLibrary` bildet die `.dll` in den Prozess ab, und das System
sperrt die Datei für Schreibzugriffe, solange das Image geladen bleibt (unter
POSIX gibt es keine Sperre: Eine abgebildete Datei darf überschrieben werden).
Ruft der Prozess den Linker erneut mit **demselben Ausgabepfad** auf —kompiliert
dasselbe Artefakt neu—, kann `ld` seine Ausgabedatei nicht öffnen und bricht ab:

```text
ld.exe: cannot open output file C:\...\script_<hash>.dll: Permission denied
collect2.exe: error: ld returned 1 exit status
```

Der Artefaktschlüssel wird aus Quellpfad + Compiler + Flags berechnet, daher
teilen sich alle Komponenten, die auf dieselbe Quelle zeigen, dieselbe Ausgabe:
Für die zweite Komponente neu zu kompilieren heißt zwangsläufig, das
überschreiben zu wollen, was die erste bereits geladen hat. Nur
`FreeLibrary`/`dlclose` gibt die Datei frei.

### 9.2 Symptome

- Der Fehler **ist kein Kompilier-, sondern ein Linkfehler** und tritt dort auf,
  wo `ld` seine Ausgabe öffnet: Der aus der Quelle übersetzte Code ist in
  Ordnung.
- Er tritt nur auf, wenn **zwei Komponenten dieselbe Quelle teilen** und die
  erste das Artefakt bereits geladen hat; mit einer einzigen Komponente pro
  Quelle lässt er sich nicht reproduzieren.
- Dieselbe Datei mit denselben Berechtigungen wird Sekunden davor und danach
  problemlos geschrieben (außerhalb des Fensters, in dem das Image geladen ist):
  Es sieht nach einem Rechte- oder Virenscannerproblem aus und ist keines.
- Unter POSIX tritt er nicht auf, was ein Dateisystemproblem nahelegt, obwohl es
  eines des Betriebssystems ist.

### 9.3 Grundursache

1. Über das Neukompilieren entschied die **in der Komponente gespeicherte**
   `mtime` (`salida.mtimeFuente`), die bei einer frisch aus der Szene geladenen
   Komponente leer ist: Es wird immer neu kompiliert, auch wenn das Artefakt vor
   Millisekunden geschrieben wurde.
2. Die Kompilierwarteschlange reiht **pro Komponente** ein, ohne nach Quelle zu
   gruppieren, daher kommen beide im selben Durchgang und nacheinander an.
3. Die erste linkt, führt `dlopen` aus und lässt die Datei gesperrt; die zweite
   linkt erneut auf denselben Pfad: verweigert.

### 9.4 Kanonische Lösung (Muster R11 — nach der Aktualität des Artefakts entscheiden, nicht nach dem Zustand dessen, der das Kompilieren anfordert)

- Neu kompiliert wird nur, wenn **das Artefakt fehlt oder älter als seine Quelle
  ist** (`last_write_time(artefakt) < last_write_time(quelle)`). Das ist eine
  Eigenschaft der **Datei**, nicht der Komponente, die das Laden anfordert: Ein
  aktuelles Artefakt wird unverändert verwendet, und die zweite Komponente
  öffnet es nur erneut (die Bibliothek wird referenziert, nicht dupliziert),
  ohne den Linker zu durchlaufen.
- Der Artefaktschlüssel trägt weiterhin den Kompiliervertrag (Compiler +
  Flags): Eine Änderung der Flags ändert den Schlüssel, die „neue“ Ausgabe
  existiert nicht und wird von selbst neu kompiliert, ohne temporäre Dateien von
  Hand zu löschen.
- Muss tatsächlich neu kompiliert werden (die Quelle wurde bearbeitet), entlädt
  wer sie geladen hat, sie **vor** dem erneuten Kompilieren
  (`Script::recargar` → `ScriptRuntime::descargar` → `FreeLibrary`): So ist die
  Datei für den Linker frei.

Checkliste zur Abhilfe:

- [ ] Den Linker nicht auf ein Artefakt anwenden, das **dieser Prozess** geladen
      hat: vor dem Kompilieren über die Aktualität der Datei prüfen.
- [ ] Muss es überschrieben werden, **zuerst** alle Instanzen entladen, die es
      laden, und erst danach kompilieren und erneut laden.
- [ ] Beide Seiten betrachten: wer das Kompilieren anfordert und wer die Datei in
      diesem Prozess geöffnet hat.
- [ ] Test: zwei Komponenten auf derselben Quelle, die zweite mit leerer
      Ladestruktur, und prüfen, dass sie **ohne** Überschreiben des Artefakts
      lädt.

### 9.5 Protokoll der Fälle

| # | Ort | Operation | Werkzeug/OS | Angewandte Korrektur | Commit |
|---|-----------|-----------|----------------|--------------|--------|
| 1 | `BackendCpp::compilarYCargar()` (`src/Behaviour/Backends/BackendCpp.cpp`) | Das Skript beim Wechsel in Play mit zwei Objekten auf derselben `.cpp` kompilieren | MinGW `ld` auf Windows (`LoadLibrary`) | R11: `artefactoVigente()` (existiert und ist nicht älter als die Quelle) entscheidet über das Neukompilieren; dasselbe Kriterium in `BackendJava` für die `.class` | `fix(scripts): no recompilar un artefacto que ya esta al dia` |

---

## 10. Sechstes Konzept: **Ein Core-Profile-Kontext lehnt jedes Zeichnen ohne gebundenes VAO ab**

### 10.1 Problembeschreibung

In einem OpenGL-**Core**-Profil ist das *Vertex Array Object* 0 kein nutzbares
Objekt: Die API hat es entfernt, um die moderne Pipeline zu erzwingen. Jeder
Zeichenaufruf (`glDrawArrays`, `glDrawElements`, instanziert oder nicht) **ohne
gebundenes VAO** wird mit `GL_INVALID_OPERATION` abgelehnt und **zeichnet
nichts**. Da der Fehler standardmäßig nichts unterbricht und nichts ausgibt
(Mesa protokolliert `glGetError` nicht), wirkt das Symptom wie „der Durchgang
tut nichts“ und nicht wie ein Kompilier- oder Shaderfehler.

Der typische Fall ist der Durchgang **ohne Attribute**: ein Shader, der seine
Eckpunkte mit `gl_VertexID` bildet (Vollbilddreieck, Nachbearbeitung,
Schablone) und deshalb keinen VBO hat. Man glaubt leicht, „es gibt keine
Geometrie, also braucht es kein VAO“: Mit dieser Überlegung funktioniert der
Durchgang in einem Kompatibilitätskontext, nicht aber im Core-Kontext, den die
Engine anfordert.

### 10.2 Symptome

- Ein ganzer Durchgang (Hintergrund, Himmel, Nachbearbeitung) **erscheint nie**,
  während der Rest der Szene korrekt gezeichnet wird.
- Der betroffene Bereich zeigt die **Löschfarbe** des Framebuffers (oder was von
  einem vorherigen Durchgang übrig ist), weder Schwarz noch Müll.
- Keine Meldungen: kein Shader-Kompilierfehler, keine Ausnahme, keine Logzeile.
  Der Shader linkt, die Uniforms werden gefunden und erfolgreich hochgeladen.
- Die Werte, die der Durchgang verwenden soll, kommen korrekt an (sie lassen
  sich im Log bis zu `setUniform` verfolgen): Das Problem liegt nicht in den
  Daten.
- Reproduzierbar mit Treibern, die striktes Core erzwingen (Mesa mit
  `GLFW_OPENGL_CORE_PROFILE`, macOS, moderne GPUs); in einem
  Kompatibilitätskontext kann derselbe Code funktionieren und den Fehler
  verbergen.

### 10.3 Grundursache

```cpp
// Pasada sin atributos (fallaba): el shader usa gl_VertexID, asi que "no
// necesita VAO"... en un contexto de compatibilidad.
backend.useProgram(skyProgram_);
backend.setUniformVec3(locTop, colorSup);
glDrawArrays(GL_TRIANGLES, 0, 3);   // <-- sin VAO ligado: GL_INVALID_OPERATION
```

Die Engine löst das VAO am Ende jedes Zeichnens (`glBindVertexArray(0)`), und
das ImGui-Backend stellt beim Schließen seines Frames das vorherige VAO wieder
her, nämlich 0. Deshalb war der Zustand beim Eintritt in den Durchgang „kein
VAO“: Im Core-Profil wird das Zeichnen verworfen.

Direkte Prüfung (`glGetError` nach dem Draw): `0x0502` = `GL_INVALID_OPERATION`,
und die Pixel bleiben in der Löschfarbe; bindet man ein leeres VAO, gibt
derselbe Draw `GL_NO_ERROR` zurück und malt den erwarteten Verlauf.

### 10.4 Kanonische Lösung (Muster R12 — wer zeichnet, besitzt sein VAO)

**Jeder Durchgang ohne Attribute braucht ein gebundenes VAO, auch wenn es leer
ist**, und dieses VAO muss dem gehören, der das Zeichnen ausführt, nicht dem
Aufrufer:

```cpp
void OpenGL3Backend::drawFullscreenTriangle() {
    if (vaoPantallaCompleta_ == 0) GLFuncs::pfnGenVertexArrays(1, &vaoPantallaCompleta_);
    GLFuncs::pfnBindVertexArray(vaoPantallaCompleta_);
    glDrawArrays(GL_TRIANGLES, 0, 3);
    GLFuncs::pfnBindVertexArray(0);
}
```

Kernpunkte:

- Das leere VAO wird **nur einmal** erzeugt und wiederverwendet; es müssen
  weder Geometrie noch Attribute hochgeladen werden.
- Das Zeichnen läuft über das **Backend** (`IRenderBackend`), nicht über ein
  loses `glDrawArrays` in der Szenenschicht: So bleibt der Grafikzustand in der
  einzigen Schicht, die ihn besitzt, und jeder künftige Durchgang nutzt
  denselben Weg.
- Außerhalb des Backends gilt allgemein: **Gibt es ein `glDraw*`, steht davor
  ein `glBindVertexArray`** (Meshes und Linien-Batches taten das bereits).

Checkliste zur Abhilfe:

- [ ] Jedes `glDrawArrays`/`glDrawElements` der Engine prüfen und bestätigen,
      dass ein VAO gebunden ist (eigenes, des Backends oder des zeichnenden
      Objekts).
- [ ] In einem neuen Durchgang ohne Attribute den Vollbilddurchgang des Backends
      verwenden, statt `glDrawArrays` direkt aufzurufen.
- [ ] Beim Debuggen von „ein Durchgang malt nichts“: `glGetError` unmittelbar
      nach dem Draw (`0x0502` = VAO fehlt) und Pixel des Framebuffers lesen, um
      „zeichnet nicht“ von „zeichnet in anderer Farbe“ zu unterscheiden.
- [ ] Nicht auf „keine Geometrie, kein VAO nötig“ vertrauen: Im Core-Profil ist
      das VAO immer Pflicht.
- [ ] Test: eine Sonde, die denselben Durchgang mit und ohne gebundenes VAO
      ausführt und die Pixel vergleicht (die Sonde liegt außerhalb des
      Repositorys; die Korrektur wird mit der Prüfung in der Anwendung
      abgeschlossen).

### 10.5 Protokoll der Fälle

| # | Ort | Operation | Werkzeug/OS | Angewandte Korrektur | Commit |
|---|-----------|-----------|----------------|--------------|--------|
| 1 | `SceneRenderer::dibujarCielo()` (`src/Rendering/SceneRenderer.cpp`) | Verlaufshimmel (Vollbilddreieck mit `gl_VertexID`) ohne gebundenes VAO im Core-Kontext | OpenGL Core (`GLFW_OPENGL_CORE_PROFILE`, Mesa 4.6) | R12: `IRenderBackend::drawFullscreenTriangle()` besitzt ein leeres VAO und bindet es intern | `fix(rendering): ligar VAO en el pase a pantalla completa del cielo` |

---


## 11. Siebtes Konzept: **Eine Kompatibilitätsmigration nimmt die Ordner der Engine mit**

Anders als bei §6 **funktioniert** hier das Schreiben. Den Schaden richtet einige
Sekunden später Code der Engine selbst an, der den Datenordner umorganisiert.

### 11.1 Problembeschreibung

Die Datenwurzel (`FunshiEngine-DATA/`) beherbergt zwei Dinge zugleich: die
Projekte des Benutzers und die Ordner der Engine (`Proyects`,
`Configuraciones`, `Exportaciones`, `logs`). Um Projekte aus einer alten
Struktur zu migrieren, durchläuft `migrarProyectosAntiguos()` **alles** in der
Wurzel und verschiebt jeden Ordner, dessen Name als Projektname gültig ist, nach
`Proyects/`:

```cpp
for (const auto& entry : std::filesystem::directory_iterator(base, ec)) {
    if (!entry.is_directory(ec)) continue;
    const std::string nombre = entry.path().filename().string();
    if (ProjectPaths::esNombreValido(nombre) && !existeDir(proyectsDir + "/" + nombre)) {
        std::filesystem::rename(entry.path(), proyectsDir + "/" + nombre, ec);
    }
}
```

`esNombreValido()` ist die **einzige** Schranke: Ein Ordner der Engine, dessen
Name nicht in der Liste der reservierten Namen steht, verhält sich wie ein
Altprojekt.

### 11.2 Symptome

- Der Ordner wird angelegt und die Datei **korrekt** hineingeschrieben.
- Beim selben Start verschwindet der Ordner von seinem Platz und taucht samt
  Inhalt verschachtelt in `Proyects/` auf.
- Die Engine meldet einen Pfad, der nicht mehr stimmt: Das Log sagt
  `Log en: <raiz>/logs/…`, und die Datei liegt in `<raiz>/Proyects/logs/…`.
- Beim nächsten Start wird ein neuer, leerer Ordner angelegt, sodass sich das
  Symptom von selbst erneuert und sporadisch wirkt.
- Es gibt keinerlei Fehler: `rename()` innerhalb desselben Laufwerks
  funktioniert.

### 11.3 Grundursache

Die Liste der reservierten Namen und die Migration wurden zu verschiedenen
Zeiten geschrieben, und die Liste wurde beim Hinzufügen eines neuen Ordners zur
Wurzel nicht überprüft. Der Defekt liegt nicht in der Migration (die für das,
was sie kennt, das Richtige tut), sondern darin, dass **das Wissen „das gehört
mir“ keine einzige Quelle hat**: Es lebt in einer Liste von Zeichenketten, deren
Aktualisierung man vergisst.

### 11.4 Kanonische Lösung (Muster R13 — die Reservierung beim Anlegen des Ordners erklären)

**Jeder Ordner, den die Engine in der Datenwurzel anlegt, wird in derselben
Änderung, die ihn anlegt, als reserviert erklärt.** Ist der Name reserviert,
ignoriert die Migration ihn, und auch der Benutzer kann ihn nicht als
Projektnamen wählen, was genau so sein soll.

```cpp
// La lista es la frontera entre "carpeta del motor" y "proyecto del usuario".
// Si añades una carpeta aquí abajo, añádela también a esReservado().
static const char* reservados[] = {
    "Proyects", "Configuraciones", "Exportaciones",
    "Binarios", "Memory", "Interfaces", "Sonidos",
    "Configuracion.json", "imgui.ini", "logs"
};
```

Arbeitsregel: **Der Beweis, dass ein Ordner der Engine nicht verschoben wird,
ist, dass sein Name als Projektname ungültig ist.** Eine parallele Liste dort,
wo der Ordner angelegt wird, ist nicht nötig.

Checkliste vor dem Abschließen einer Änderung, die einen Ordner in der
Datenwurzel anlegt:

- [ ] Der Name steht in `esReservado()` (oder erfüllt das Muster `src*`).
- [ ] Es gibt einen Test, der `!esNombreValido(<name>)` für diesen Namen
      festschreibt.
- [ ] Ein vollständiger Start der Engine lässt den Ordner dort, wo er angelegt
      wurde: Das wird **nach** der Initialisierung auf der Festplatte geprüft,
      nicht gleich nach dem Anlegen.
- [ ] Kann der Ordner neben Projekten liegen, nennen ihn der Name auf dem
      Bildschirm und die Dokumentation im Baum der Wurzel.

### 11.5 Protokoll der Fälle

| # | Ort | Operation | Werkzeug/OS | Angewandte Korrektur | Commit |
|---|-----------|-----------|----------------|--------------|--------|
| 1 | `ProjectPaths::esReservado()` | `logs/` beim Schreiben des Start-Logs in der Datenwurzel anlegen | `std::filesystem` / jedes OS | Muster R13: `logs` wird zum reservierten Namen, daher verschiebt `migrarProyectosAntiguos()` ihn nicht nach `Proyects/`, und kein Projekt kann diesen Namen verwenden | `fix(ventana): escribir el log de arranque en una carpeta escribible` |

---

## 12. Achtes Konzept: **Ein beim Build eingebauter Wert gilt auf seiner Maschine und sonst nirgends**

Anders als §6: Hier ist der Pfad auf dem bauenden Rechner korrekt und existiert
auf dem des Benutzers nicht. Weder Berechtigungen noch Latenz spielen hinein;
der Wert reist mit der Binärdatei und zeigt auf einen Ort, den es nur auf der
Ursprungsmaschine gibt.

### 12.1 Problembeschreibung

CMake baut Werte seiner eigenen Maschine in die Binärdatei ein: den
Compilerpfad (`FUNSHI_CXX_COMPILER = ${CMAKE_CXX_COMPILER}`), den Header-Ordner
(`FUNSHI_SRC_DIR`), das Laufzeit-Flag der CRT. Der Entwicklungsbuild hat alle
zur Hand, daher fällt es im Editor nie auf.

Beim Veröffentlichen enthält die verteilte `.exe`/`setup.exe` Pfade wie

    C:\Program Files\Microsoft Visual Studio\2022\Enterprise\VC\Tools\MSVC\…\cl.exe

die es auf dem Rechner des Benutzers nicht gibt. Die Engine rief diesen Pfad
unverändert auf.

### 12.2 Symptome

- Das C++-Skript kompiliert im installierten Paket nicht. Der Fehler lautet
  „Datei nicht gefunden“ mit einem Visual-Studio-Pfad, den der Benutzer nie
  geschrieben hat: Er sagt nichts über das Warum oder was zu tun ist.
- Mit installiertem und funktionierendem Visual Studio bleibt der Fehler: Der
  eingebaute Pfad existiert nicht, also wurde auch seine `vcvars64.bat` nicht
  abgeleitet, und der Compiler hätte diese Umgebung ebenfalls gebraucht.
- Mit installiertem MinGW/g++ auch nicht: Der eingebaute Pfad (der von MSVC)
  hat Vorrang vor dem, was der PATH tatsächlich auflösen kann.
- Im Entwicklungsbuild funktioniert alles, weil die Pfade dort existieren.

### 12.3 Grundursache

Der eingebaute Wert wurde ohne jede Prüfung verwendet. Man nahm als gegeben an,
dass die Maschine, die die Binärdatei ausführt, die ist, die sie gebaut hat,
und keiner der drei Bausteine hatte einen Plan B: Der Pfad wurde aufgerufen,
ohne zu fragen, ob er existiert, der Header-Ordner ebenso, und die
vcvars-Umgebung wurde durch Aufsteigen von einem fremden Pfad abgeleitet (der
deshalb nie auftauchte).

### 12.4 Kanonische Lösung (Muster R14 — zur Laufzeit auflösen, mit dem eingebauten Wert als letztem Mittel)

**Ein eingebauter Wert ist ein Hinweis, keine Wahrheit.** Bei seiner
Verwendung:

1. **Zuerst die Umgebungsüberschreibung**, und sie hat immer Vorrang: Sie ist
   eine ausdrückliche Anforderung.
2. **Prüfen, ob der eingebaute Wert existiert**, bevor er verwendet wird.
   Existiert er nicht, wird er nicht aufgerufen: weiter zum nächsten Schritt.
3. **Das Werkzeug auf der Maschine suchen**, wie es bereits mit dem JDK
   (`ResolucionJdk`) und den Headern (`RutaCabecerasScript`) geschieht.
4. **Auf einen Namen ohne Pfad zurückfallen** (`cl`, `g++`, `javac`): Ihn löst
   der PATH auf, das Einzige, was sich ohne Kenntnis der Maschine behaupten
   lässt. Mit der vcvars-Umgebung im PATH funktioniert einfach `cl` und
   vermeidet zudem, die Engine an eine installierte Version zu binden.
5. **Warnen, wenn eine Umgebungsüberschreibung nicht existiert**, statt weiter
   unten stillschweigend mit einer Meldung zu scheitern, die nicht auf die
   Ursache zeigt.

Und damit die Entscheidung auch ohne Windows prüfbar ist, liegt sie in **reinen
Funktionen mit den Daten als Parameter** (`elegirCompilador`,
`vcvars64EnRaices`, `RutaCabecerasScript::resolver`, `ResolucionJdk`), die der
Test mit falschen Pfaden prüft. „Existiert nicht“ wird mit einem Pfad **unter
einer regulären Datei** simuliert: Das schlägt unter Linux und Windows gleich
fehl und hängt nicht von Berechtigungen ab.

### 12.5 Checkliste

- [ ] Existiert der von CMake eingebaute Wert auf der Maschine des Benutzers?
      Wenn nicht, gibt es einen Plan B, und ist er aufgeschrieben?
- [ ] Gibt es eine Umgebungsüberschreibung, und hat sie Vorrang vor dem
      eingebauten Wert?
- [ ] Ist der letzte Rückfall ein Name, den der PATH auflöst?
- [ ] Ist die Entscheidung in einer testbaren Funktion isoliert, mit dem Fall
      „existiert nicht“ simuliert, ohne von OS oder Berechtigungen abzuhängen?
- [ ] Sagt der Fehler, den der Benutzer sieht, welcher Pfad verwendet wurde und
      warum?
- [ ] Gibt es eine Stelle, an der der eingebaute Pfad **ohne** Prüfung
      auftaucht? `grep FUNSHI_ CMakeLists.txt` listet sie auf.
- [ ] Ist der eingebaute Wert der Pfad einer **Datei** und erwartet der
      Resolver einen **Ordner**, wird er als das erkannt, was er ist? Ihn dort zu
      übergeben, wo Wurzeln erwartet werden, verwirft ihn stillschweigend, auch
      auf der Maschine, auf der gebaut wurde.
- [ ] Welche **Art** von Ding baut die CMake-Variable ein (Datei oder Ordner),
      und weiß das, wer sie verwendet?

### 12.6 Protokoll der Fälle

| # | Ort | Operation | Werkzeug/OS | Angewandte Korrektur | Commit |
|---|-----------|-----------|----------------|--------------|--------|
| 1 | `BackendCpp::compilador()` | Ein C++-Skript im installierten Paket kompilieren | CMake `CMAKE_CXX_COMPILER` / Visual Studio | Muster R14: `FUNSHI_CXX` hat Vorrang; der eingebaute Wert nur, wenn er existiert; sonst `cl` aus dem PATH mit dem Toolset der Maschine oder `g++`; Warnung, wenn die Überschreibung nicht existiert | `fix(scripts): resolver el compilador en la maquina y no solo en el build` |
| 2 | `vcvars64Ruta()` | Die MSVC-Umgebung des Skripts ableiten | Visual Studio | Muster R14: `vcvars64EnRaices` sucht `vcvars64.bat` zwei Ebenen tief in den VS-Wurzeln (deckt die Build Tools ab), mit den Wurzeln als Parameter | Ebenso |
| 3 | `RutaCabecerasScript::resolver` | `include` im installierten Paket finden | Eingebautes relatives `include` | Früherer Fall desselben Musters (eingebauter Wert als Hinweis, zur Laufzeit aufgelöst) | `fix(scripts): resolver las cabeceras del script en la maquina del usuario` |
| 4 | `ResolucionJdk::conBibliotecaHorneada` | Die JVM finden, wenn keine Systemwurzel `libjvm` enthält | Eingebautes `JAVA_JVM_LIBRARY` | Der eingebaute Wert ist der Pfad der **Datei**, keine Wurzel: In der Liste der Wurzeln wurde er immer verworfen. Er wird separat aufgelöst und nur, wenn die Datei auf dieser Maschine existiert | `fix(scripts): usar la biblioteca horneada cuando existe en la maquina` |

---

## 13. Neuntes Konzept: **Die Mehrprozess-Web-Engine startet Ihre Binärdatei neu**

### 13.1 Muster

CEF ist von Haus aus mehrprozessig: Der Hauptprozess startet **dieselbe
ausführbare Datei** (oder unter Windows `cef_subprocess.exe`, falls vorhanden)
mit `--type=renderer|gpu-process|utility|zygote` für jede Rolle. Der
Einstiegspunkt muss `CefExecuteProcess` **als Allererstes in `main`** ausführen
und den Prozess beenden, wenn diese Rolle nicht die der Engine ist: Nur der
Hauptprozess macht mit Fenster, Log, GL und CEF-Initialisierung
(`CefInitialize`) weiter.

### 13.2 Symptome

- Der „Haupt“-Prozess öffnet mehr als ein Fenster oder eines mit doppeltem Log:
  Der Unterprozess hat die vollständige Initialisierung der Engine ausgeführt.
- `ps` zeigt Prozesse mit `--type=...`, die das Fenster überleben oder beim
  Schließen mit Fehler sterben (Herunterfahren zweimal oder im falschen Prozess
  ausgeführt).
- Ohne `CefInitialize` mit `external_message_pump` werden die Callbacks von CEF
  nicht gepumpt, und die Ansichten bleiben ungezeichnet, obwohl
  `CefInitialize` true zurückgab.

### 13.3 Ursache

Der Vertrag von CEF verlangt, dass die Verzweigung nach Rolle **vor** jeder
Initialisierung der Engine geschieht (siehe CEF-Dokumentation:
`CefExecuteProcess` „should be called first in main“). Es gibt den Exit-Code der
Rolle zurück, wenn der Prozess ein Unterprozess ist, oder -1, wenn er
weitermachen soll. Steht der Aufruf nach dem Öffnen von Fenster/Log/GL, startet
die Unterprozess-Rolle die ganze Engine gleichzeitig mit dem Hauptprozess.

### 13.4 Kanonische Korrektur

```cpp
// Al comienzo de main, antes de registrar señales/log/ventana/GL:
const int codigo = WebUIRuntime::ejecutarSubproceso(argc, argv);
if (codigo >= 0) return codigo;   // rol de subproceso: no se arranca el motor
// -1: proceso principal, sigue el arranque normal.
```

`WebUIRuntime::ejecutarSubproceso` delegiert an das aktive Backend
(`IWebUIBackend::ejecutarSubproceso`; das Null-Backend gibt -1 zurück). Die
Initialisierung kommt **nach** dem Erzeugen des GL-Kontexts
(`WebUIRuntime::inicializar`), das Pumpen einmal pro Frame
(`WebUIRuntime::bombear`, `CefDoMessageLoopWork` mit `external_message_pump`)
und das Herunterfahren (`WebUIRuntime::apagar` → `CefShutdown`) nach dem
Entladen aller Ansichten und vor dem Abbau von ImGui/GL. Dieselben vier Punkte
stehen in `main.cpp` (Editor) und `main_juego.cpp` (exportiertes Spiel), unter
`FUNSHI_CEF`.

### 13.5 Checkliste zur Abhilfe

- [ ] `ejecutarSubproceso` ist der **erste** Aufruf des Einstiegspunkts, ohne Log
      oder Fenster davor.
- [ ] Der Prozess, der kein Unterprozess ist, erhält -1, und der Start läuft
      normal weiter (ohne einkompiliertes CEF gibt das Null-Backend immer -1
      zurück).
- [ ] `inicializar` wird einmal aufgerufen, mit erzeugtem GL-Kontext; schlägt es
      fehl, fällt die Laufzeit auf das Null-Backend zurück, und die Engine läuft
      weiter (sie bricht nie ab).
- [ ] `bombear` in jedem Frame im Hauptthread; `apagar` nach dem Entladen der
      Ansichten und vor dem Zerstören von ImGui/GL.
- [ ] Das exportierte Spiel wiederholt dieselben vier Punkte: Mit
      einkompiliertem CEF ist seine Binärdatei **ebenfalls** der Unterprozess.
- [ ] Die CEF-Laufzeit (`.so`/`.dll` + `resources.pak` + `icudtl.dat` +
      `locales/`) liegt neben der ausführbaren Datei; fehlt sie, gibt
      `inicializar` false zurück, und die GUI zeigt den Grund in der Ansicht,
      ohne den Start zu brechen.

### 13.6 Protokoll der Fälle

| # | Ort | Operation | Werkzeug | Angewandte Korrektur | Commit |
|---|-----------|-----------|-------------|--------------|--------|
| 1 | `main.cpp::EjecutarMotor`, `main_juego.cpp::EjecutarJuego` | Start des Editors und des exportierten Spiels mit CEF-Backend | Mehrprozess-CEF 154 | Die vier Punkte aus §13.4 unter `FUNSHI_CEF`, mit Rückfall auf das Null-Backend | `feat(webui): backend CEF off-screen, recarga en caliente y preview de interfaz` |

Belege der früheren Sonde (`FunshiEngineGL/sondas/cef_probe/`, lokal): Mit
`CefExecuteProcess` am Anfang von `main` wurden die Rollen
`--type=gpu-process`, `--type=renderer`, `--type=utility` und `--type=zygote` auf
derselben Binärdatei neu gestartet, und die Hauptanwendung lief weiter;
`OnPaint` zeichnete das DOM mit externem CSS/JS, und die Bitmap wurde Byte für
Byte in eine Textur hochgeladen.

---

## 14. Zehntes Konzept: **Eine zur Konfigurationszeit erzeugte Datei gilt für eine Konfiguration und keine andere**

### 14.1 Muster

Ein **Multi-Config**-Generator (Visual Studio, Ninja Multi-Config) baut jede
Konfiguration in ihrem eigenen Ordner (`build/Debug/`, `build/Release/`) und
wertet erzeugten Inhalt **einmal pro Konfiguration** aus. Was von der
Konfiguration abhängt —der Pfad einer Binärdatei oder einer Bibliothek—, kann
nicht in eine einzige gemeinsame Datei geschrieben werden: Jede Auswertung würde
am selben Ziel einen anderen Inhalt erzeugen.

CMake sagt es so: `file(GENERATE)` bricht ab mit

```
CMake Error in CMakeLists.txt:
  Evaluation file to be written multiple times with different content.
```

wenn der Inhalt zwischen Konfigurationen variiert und die Ausgabe dieselbe ist.

### 14.2 Symptome

- Die **Konfiguration** scheitert mit `Evaluation file to be written multiple
  times with different content`, und der Fehler nennt die erzeugte Datei (zum
  Beispiel `generated/RutasPluginsMods.h`). Der Fehler liegt in der
  Erzeugungsphase: Es wird nichts kompiliert.
- Derselbe Code **funktioniert** mit Ninja oder Makefiles (eine einzige
  Konfiguration) und **scheitert** mit Visual Studio. Eine grüne CI sagt nichts
  über den Visual-Studio-Build, der den Windows-Installer erzeugt.
- Mit `Ninja Multi-Config` lässt sich der Fehler auf jedem Betriebssystem
  reproduzieren: Es ist kein Windows-Problem.

### 14.3 Ursache

`file(GENERATE)` wird einmal pro Konfiguration ausgewertet. Verwendet der
Inhalt etwas, das sich mit der Konfiguration ändert —`$<TARGET_FILE:tgt>`, das
auf `build/<CONFIG>/tgt` zeigt—, und ist die Ausgabedatei für alle dieselbe,
will jede Konfiguration einen anderen Inhalt an dieselbe Stelle schreiben.

### 14.4 Kanonische Korrektur (Muster R18 — was von der Konfiguration abhängt, pro Konfiguration erzeugen)

1. Die erzeugte **Datei** trägt die Konfiguration in ihrem Pfad, sodass CMake
   eine pro Konfiguration schreibt und sich nicht mehr beschwert:

   ```cmake
   file(GENERATE OUTPUT ${CMAKE_CURRENT_BINARY_DIR}/generated/$<CONFIG>/RutasPluginsMods.h
       CONTENT "... $<TARGET_FILE:mods-test-plugin-a> ...")
   ```

2. Das **Include** des Verbrauchers zeigt auf den Ordner seiner Konfiguration:

   ```cmake
   target_include_directories(mods-tests PRIVATE
       ${CMAKE_CURRENT_BINARY_DIR}/generated/$<CONFIG>)
   ```

   Mit einem Generator für eine einzige Konfiguration ist `$<CONFIG>` der
   Build-Typ (`Release`), daher löst das Include wie bisher auf.

Alternativen, wenn der Verbraucher den Pfad auf anderem Weg erhalten kann:
`target_compile_definitions` mit `$<TARGET_FILE:...>` (der Wert wird ebenfalls
pro Konfiguration ausgewertet) oder das Artefakt zur Laufzeit ausgehend vom Pfad
der ausführbaren Datei selbst finden.

### 14.5 Checkliste zur Abhilfe

- [ ] Kein `file(GENERATE)` schreibt in einen gemeinsamen Pfad, wenn sein Inhalt
      von der Konfiguration abhängt.
- [ ] Jedes Include einer pro Konfiguration erzeugten Datei zeigt auf den
      passenden `$<CONFIG>`-Ordner.
- [ ] Die CI baut und testet **mit einem Multi-Config-Generator** (Visual Studio
      unter Windows), nicht nur mit Ninja: Diesen Generator verwendet der Job,
      der den Installer veröffentlicht.
- [ ] Der Fehler lässt sich ohne Visual Studio reproduzieren: `Ninja
      Multi-Config` bildet dieselbe Semantik auf jedem System nach.

### 14.6 Protokoll der Fälle

| # | Ort | Operation | Werkzeug | Angewandte Korrektur | Commit |
|---|-----------|-----------|-------------|--------------|--------|
| 1 | `FunshiEngineGL/CMakeLists.txt` (`file(GENERATE)` von `RutasPluginsMods.h`) | Den Pfad der Testbibliotheken des Mod-Systems erzeugen | CMake `file(GENERATE)` mit Multi-Config-Generator | Der Header wird in `generated/$<CONFIG>/` erzeugt, und das Include des Tests zeigt auf diesen Ordner (Muster R18) | `fix(cmake): generar por configuracion las rutas de los plugins de prueba` |

---

## 15. Elftes Konzept: **Ein Typ, der mit einem anderen Class-Key als in seiner Definition deklariert wird, erzeugt zwei verschiedene Symbole**

### 15.1 Muster

In MSVC ist der *Class-Key* (`class` oder `struct`), mit dem ein Typ deklariert
wird, Teil des Symbolnamens, den der Compiler erzeugt: `struct Mesh` wird als
`PEBUMesh` dekoriert und `class Mesh` als `PEBVMesh`, auch wenn der Typ derselbe
ist und die Member identisch sind.

Deklariert ein Header den Typ **vorab** mit dem einen Key und **definiert** ihn
ein anderer Header mit dem anderen, sieht jede Übersetzungseinheit eine andere
Deklaration und erzeugt für dieselbe Funktion ein anderes Symbol. Definition und
Referenz stimmen nicht mehr überein, und das Linken scheitert.

GCC und Clang unterscheiden den Class-Key nicht: Der Symbolname ist in beiden
Einheiten gleich, und das Linken funktioniert. Deshalb betrifft der Fehler nur
Visual Studio, und eine grüne CI unter Linux sagt nichts über den Windows-Build.

### 15.2 Symptome

- Das **Linken** scheitert mit `LNK2019`, mit dem Symbol in dekorierter und
  entschlüsselter Form, und der Unterschied zeigt sich im Key:

  ```
  funshi_engine.lib(SceneRenderer.obj) : error LNK2019: unresolved external symbol
    "public: bool __cdecl MeshRenderer::intentarRenderMesh(class GameObject *,
     struct Mesh const *, ...)"
    (?intentarRenderMesh@MeshRenderer@@QEAA_NPEAVGameObject@@PEBUMesh@@...@Z)
  ```

  Die echte Definition derselben Methode wird als `PEBVMesh` dekoriert:
  dieselbe Methode, zwei Namen.
- Alles **kompiliert**: Es gibt keinen Kompilierfehler, die Abweichung zeigt sich
  erst beim Linken.
- Der Build mit **GCC oder Clang** linkt mit demselben Code problemlos.
- Bei MSVC ist die Warnung, die es ankündigt, **C4099** („Typname zuerst mit
  'class' gesehen, jetzt mit 'struct'“), und sie erscheint auf **Warnstufe 4**:
  Auf der Standardstufe erscheint sie nicht.

### 15.3 Ursache

Eine Vorwärtsdeklaration, die mit einem anderen Class-Key als die Definition
geschrieben ist. Standard-C++ verlangt, einen Typ mit demselben Class-Key neu zu
deklarieren; GCC und Clang akzeptieren es ohne Warnung als Erweiterung, MSVC
diagnostiziert es (C4099), aber nur mit `/W4`, und selbst dann ist das Symbol
schon mit dem falschen Key erzeugt.

Die Wirkung hängt davon ab, **welche Einheit welche Deklaration sieht**: Die
Einheit, in der die Vorwärtsdeklaration zuerst gelesen wird, erzeugt das Symbol
mit deren Key, und die, die zuerst die echte Definition sieht, mit dem Key der
Definition. Daher erscheint dieselbe Methode unter zwei Namen.

### 15.4 Kanonische Korrektur (Muster R19 — jeden Typ in Definition und Vorwärtsdeklaration mit demselben Class-Key deklarieren)

1. Die **Vorwärtsdeklaration** verwendet denselben Class-Key wie die
   Definition:

   ```cpp
   // Assets/Mallas/Mesh.h
   struct Mesh { ... };

   // Rendering/Mallas/MeshRenderer.h
   struct Mesh;   // igual que en la definición, no "class Mesh;"
   ```

2. **Der Compiler warnt, und die Warnung ist ein Fehler**, damit die Abweichung
   nicht durchrutschen kann:

   ```cmake
   if(MSVC)
     # C4099: el tipo se vio antes como "class" y ahora como "struct".
     check_cxx_compiler_flag("/we4099" FUNSHI_AVISO_CLASS_KEY)
     if(FUNSHI_AVISO_CLASS_KEY)
       add_compile_options($<$<COMPILE_LANGUAGE:CXX>:/we4099>)
     endif()
   else()
     # Mismo desajuste, visto por GCC y Clang.
     check_cxx_compiler_flag("-Werror=mismatched-tags" FUNSHI_AVISO_CLASS_KEY)
     if(FUNSHI_AVISO_CLASS_KEY)
       add_compile_options($<$<COMPILE_LANGUAGE:CXX>:-Werror=mismatched-tags>)
     endif()
   endif()
   ```

   Mit der Warnung als Fehler zeigt sich die Inkonsistenz **beim Kompilieren**
   und nicht als LNK2019 beim Veröffentlichen des Installers.

3. Tritt der Fehler bei einem bestimmten Symbol auf, vergleicht man den
   entschlüsselten Namen der Referenz mit dem der Definition: Unterscheiden sie
   sich nur im Class-Key (`struct` gegenüber `class`), liegt die Abweichung in
   einer Vorwärtsdeklaration.

### 15.5 Checkliste zur Abhilfe

- [ ] Jede Vorwärtsdeklaration (`class X;` / `struct X;`) verwendet denselben
      Class-Key wie die Definition des Typs.
- [ ] Der Windows-Build mit MSVC ist Teil der CI, oder die Warnung C4099 ist als
      Fehler aktiv: Einen Linkfehler, der nur mit Visual Studio auftritt,
      erkennt eine CI nicht, die nur mit Ninja baut.
- [ ] Die CI baut die **vollständige Engine** (nicht nur die Headless-Suiten) mit
      mindestens einem Compiler, der linkt: Ein `LNK2019` zeigt sich nur beim
      Linken.
- [ ] Beim Vergleich zweier Symbolnamen auf den **Class-Key** achten: Zwei Namen,
      die sich nur in `struct`/`class` unterscheiden, sind derselbe Typ mit zwei
      verschiedenen Deklarationen.

### 15.6 Protokoll der Fälle

| # | Ort | Operation | Werkzeug | Angewandte Korrektur | Commit |
|---|-----------|-----------|-------------|--------------|--------|
| 1 | `FunshiEngineGL/src/Rendering/MeshRenderer.h` (`Mesh`, `Image`) und `FunshiEngineGL/src/Rendering/DibujoModelo.h` (`Mesh`) | Zeichnen von Meshes mit der modernen Pipeline | MSVC (Visual Studio) beim Linken von `funshi_engine` | Die Vorwärtsdeklarationen verwenden `struct`, wie die Definition, und C4099 wird zum Kompilierfehler (Muster R19) | `fix(render): declarar Mesh e Image con el mismo class-key que su definicion` |
| 2 | `FunshiEngineGL/src/Objetos/Componentes/RigidBody/RigidBody.h` (`btDefaultMotionState`) | Physikkörper von Bullet | Compilerwarnung beim Aktivieren von `-Werror=mismatched-tags` (GCC) und `/we4099` (MSVC) | Die Vorwärtsdeklaration verwendet `struct`, den Class-Key, mit dem Bullet den Typ definiert (Muster R19) | `fix(fisicas): declarar btDefaultMotionState con el class-key de bullet` |

---

## 16. Zwölftes Konzept: **Der Name eines gespeicherten Typs hängt vom Compiler ab**

### 16.1 Muster

`typeid(x).name()` liefert nicht den Namen des Typs, sondern eine **opake,
compilerspezifische Zeichenkette**. In MSVC ist es der lesbare Name mit dem
Class-Key-Präfix (`"class Transform"`, `"struct Color"`); in GCC und Clang ist es
das *Mangling* (`"9Transform"`, `"N6Objetos10Componentes6ColorE"`), das sich nur
nach dem Entschlüsseln mit `__cxa_demangle` lesen lässt.

Wird dieser Name **gespeichert** (in einem Prefab, einer Szene, einem Katalog),
ist das Artefakt an den Compiler gebunden, der es geschrieben hat. Und wird er
mit einem Literal **verglichen** (`"Transform"`), hängt das Ergebnis von der
Plattform ab: Unter Linux stimmt es, unter Windows nicht.

Der lesbare Name eines Typs ist, unabhängig vom Compiler, die letzte Komponente
seines vollständig qualifizierten Namens: `Objetos::Componentes::Transform` →
`Transform`.

### 16.2 Symptome

- Unter Windows **behält** ein geladenes Prefab die Position seines `Transform`
  **nicht**: Der `Transform` des Objekts ist nicht der geladene, es wird ein
  **anderer** erzeugt, und die gespeicherte Position bleibt im ursprünglichen
  (0, 0, 0).
- Mit derselben Szene **bestehen die Tests unter Linux und scheitern unter
  Windows**.
- Eine Komponente, deren Name ein `E` enthält oder mit `E` beginnt, verschwindet
  beim Speichern: Das manuelle Abschneiden des GCC-*Manglings* („bis zum letzten
  `E`“) kürzt sie (`"SpriteRenderer"` → `"SpriteRender"`) oder lässt sie leer
  (`"EsfereCollider"` → `""`), und mit dem leeren Namen geht das **ganze** Prefab
  verloren.
- Ein auf einer Plattform geschriebenes Artefakt lässt sich auf der anderen nicht
  lesen.

### 16.3 Ursache

Der Code behandelte `typeid(...).name()` wie einen lesbaren und stabilen
Typnamen und verglich ihn mit Literalen oder mit einem **von Hand** aus dem
*Mangling* geparsten Namen. Drei verkettete Fehler:

1. **Class-Key-Präfix**: MSVC schreibt `"class Transform"`; der Vergleich mit
   `"Transform"` schlägt fehl, und der Sonderfall für `Transform` wird nie
   erreicht.
2. **Namespace**: Der vollständig qualifizierte Name ist nicht der Schlüssel,
   unter dem eine Komponente im Katalog registriert ist.
3. **Manuelles Parsen des *Manglings***: Abschneiden am Buchstaben `E` (dem
   Abschlusszeichen des GCC-*Manglings*) kürzt die Namen, die ihn enthalten.

### 16.4 Kanonische Korrektur (Muster R20 — ein einziger Helfer erzeugt den gespeicherten Namen)

Ein Helfer `nombreSimpleTipo()` in `Herramientas/TypeUtils` bündelt die
Normalisierung:

1. Entschlüsseln (in GCC und Clang) oder unverändert (in MSVC);
2. er entfernt das Class-Key-Präfix (`class `, `struct `, `union `, `enum `),
   auch wenn der Name aus einer Datei stammt, die eine andere Plattform
   geschrieben hat;
3. er behält die letzte Namespace-Komponente (`rfind("::")`).

Dieser Helfer wird **sowohl beim Schreiben als auch beim Lesen** und **sowohl
beim Vergleichen als auch beim Anzeigen** verwendet. Ein rohes
`typeid().name()` wird nie gespeichert, und es wird nie mit einem Literal
verglichen, ohne den Helfer zu durchlaufen.

Ein Detail, das den Helfer stillschweigend scheitern lässt:
`find_last_of("::")` sucht ein **Zeichen**, keine Teilzeichenkette → für das
Namespace-Trennzeichen muss `rfind("::")` verwendet werden.

### 16.5 Checkliste zur Abhilfe

- [ ] Kein `typeid(...).name()` wird gespeichert oder verglichen, ohne
      `nombreSimpleTipo()` zu durchlaufen.
- [ ] Der Helfer ist der **einzige** Ort, an dem der Name festgelegt wird:
      Schreiben und Lesen verwenden dieselbe Funktion.
- [ ] Der Katalog erkennt eine Komponente an ihrem einfachen Namen; akzeptiert er
      andere Formen, dann über Normalisierung, nicht über literalen Vergleich.
- [ ] Die CI führt die Headless-Suiten auch unter **Windows** aus, nicht nur
      unter Linux: Diese Art Fehler ist in einer reinen Linux-CI nicht sichtbar.
- [ ] Es gibt einen Test, der prüft, dass der geschriebene Name auf der anderen
      Plattform gelesen werden kann.

### 16.6 Protokoll der Fälle

| # | Ort | Operation | Werkzeug | Angewandte Korrektur | Commit |
|---|-----------|-----------|-------------|--------------|--------|
| 1 | `FunshiEngineGL/src/Objetos/Prefab.cpp` (Schreiber und Leser von Prefabs) | Ein Prefab mit Komponenten speichern und laden | MSVC (Visual Studio) beim Ausführen von `prefab-tests` | Der Komponentenname wird beim Schreiben und Lesen mit `nombreSimpleTipo()` normalisiert (Muster R20) | `fix(prefabs): persistir el nombre de tipo con un helper portable` |
| 2 | `FunshiEngineGL/src/Objetos/Componentes/CatalogoComponentes.cpp` | Eine Komponente über ihren Namen suchen | MSVC (Visual Studio) | Die Suche normalisiert den erhaltenen Namen vor dem Vergleich (Muster R20) | `fix(prefabs): persistir el nombre de tipo con un helper portable` |
| 3 | `FunshiEngineGL/src/Objetos/GameObject.cpp` (`serializeEntityComponents`, `getComponentByName`) | Eine Szene serialisieren und eine Komponente über den Namen suchen | MSVC (Visual Studio) | Beide Wege verwenden den einfachen Typnamen (Muster R20) | `fix(prefabs): persistir el nombre de tipo con un helper portable` |
| 4 | `FunshiEngineGL/src/Objetos/ClonadorObjetos.cpp` | Ein Objekt mit seinen Komponenten klonen | MSVC (Visual Studio) | Der Kloner erkennt die Komponenten an ihrem einfachen Namen (Muster R20) | `fix(prefabs): persistir el nombre de tipo con un helper portable` |
| 5 | `FunshiEngineGL/src/Comandos/AgregarComponenteComando.cpp` | Die aus dem Katalog hinzugefügte Komponente benennen | MSVC (Visual Studio) | Der Komponentenname wird mit dem Helfer ermittelt (Muster R20) | `fix(prefabs): persistir el nombre de tipo con un helper portable` |

---

## 17. Dreizehntes Konzept: **Eine ohne RTTI gebaute Drittanbieterbibliothek macht `dynamic_cast` unbrauchbar**

### 17.1 Muster

Eine **ohne Typinformationen** kompilierte Bibliothek (`/GR-` in MSVC,
`-fno-rtti` in GCC und Clang) erzeugt ihre Tabellen virtueller Methoden **ohne
Zeiger auf typeinfo**. Das `dynamic_cast` der Laufzeit liest diesen Zeiger aus
der Tabelle: Ist er null, bricht der Prozess mit einer *Access Violation* in der
Routine ab, die den Cast implementiert (`__RTDynamicCast` in VCRUNTIME140.dll).

Das Bullet-Paket, das vcpkg installiert, wird absichtlich so gebaut: Die Feature
`rtti` ist **invertiert**, und ohne sie übergibt der Port
`-DUSE_MSVC_DISABLE_RTTI=ON`. Unter Linux verwenden sowohl das Systempaket als
auch das von vcpkg RTTI, daher funktioniert derselbe Code dort, und der Fehler
tritt nur unter Windows auf.

### 17.2 Symptome

- Ein Test, der unter Linux besteht, bricht unter Windows mit `0xC0000409`
  (Fast-Fail) ab, ausgelöst durch eine vorherige *Access Violation*
  `0xC0000005` in VCRUNTIME140.dll.
- Die Laufzeit gibt „Access violation - no RTTI data!“ aus.
- Der Absturz geschieht **genau** beim ersten `dynamic_cast` auf ein Objekt der
  Bibliothek: Die vorherige Prüfung besteht, die nächste wird nicht mehr
  ausgeführt.
- Dasselbe `dynamic_cast` in der Engine (nicht im Test) lässt die echte
  Anwendung unter Windows abstürzen.

### 17.3 Ursache

Die Engine erkannte die Kollisionsformen von Bullet per `dynamic_cast`
(`btCompoundShape`, `btBoxShape`, `btConvexHullShape`). Mit ohne RTTI gebautem
Bullet liest dieser Cast ein null-typeinfo.

### 17.4 Kanonische Korrektur (Muster R21 — über den eigenen Typ der Bibliothek erkennen, nicht über RTTI)

Bullet bietet dafür den **Shape Type**: eine Ganzzahl, die jede Klasse in ihrem
Konstruktor setzt und die `getShapeType()` zurückgibt (`BOX_SHAPE_PROXYTYPE`,
`COMPOUND_SHAPE_PROXYTYPE`, `CONVEX_HULL_SHAPE_PROXYTYPE`; die Aufzählung trägt
diese Namen ohne Präfix seit Bullet 3.09, frühere Versionen verwendeten Makros
`BT_SHAPE_*`).

Der Helfer `TiposShapeBullet` (in `Objetos/Componentes/Colliders`) erkennt jede
Klasse an ihrem Proxy-Typ und gibt `nullptr` zurück, wenn er nicht passt, sodass
der folgende `static_cast` sicher ist. Es bleibt kein `dynamic_cast` auf einen
Bullet-Typ.

Wird das RTTI von Bullet dennoch gebraucht, stellt vcpkg es mit der invertierten
Feature `bullet3[rtti]` bereit.

### 17.5 Checkliste zur Abhilfe

- [ ] Kein `dynamic_cast` (und kein `typeid`) auf einen Typ einer
      Drittanbieterbibliothek, die ohne RTTI gebaut sein kann.
- [ ] Die Typerkennung verwendet die eigene API der Bibliothek.
- [ ] Die CI baut und **linkt** die Engine mit MSVC und führt die Suiten aus:
      Dieser Fehler ist in einer reinen Linux-CI nicht sichtbar.
- [ ] Es gibt einen Test, der prüft, dass die Erkennung jede Klasse erkennt und
      die übrigen ablehnt.

### 17.6 Protokoll der Fälle

| # | Ort | Operation | Werkzeug | Angewandte Korrektur | Commit |
|---|-----------|-----------|-------------|--------------|--------|
| 1 | `FunshiEngineGL/src/Objetos/Componentes/Colliders/MallaCollider.cpp` | Die Hülle eines Mesh-Colliders zeichnen | MSVC (Visual Studio) | Die Hülle wird mit `TiposShapeBullet::comoCascoConvexo()` erkannt (Muster R21) | `fix(fisicas): identificar las shapes de Bullet sin RTTI` |
| 2 | `tests/TilemapTests.cpp` | Die zusammengesetzte Shape des Tilemap-Colliders prüfen | MSVC (Visual Studio) | Die Shapes werden mit `TiposShapeBullet` erkannt (Muster R21) | `fix(fisicas): identificar las shapes de Bullet sin RTTI` |

---

## 18. Vierzehntes Konzept: **Eine aus der Binärdatei gelesene Länge als Reservierungsgröße verwendet**

### 18.1 Muster

Die Engine serialisiert jeden Datenblock mit vorangestellter Länge: den Pfad
eines Skripts, den Namen eines Clips, die Anzahl der Werte eines reflektierten
Felds. Diese Länge **bestimmt die Datei**: Ist die Datei beschädigt oder
verschoben, kann der Wert riesig sein.

Sie unverändert als Reservierungsgröße zu verwenden, lässt
`std::string::resize` `std::length_error` werfen (über dem Maximum von
`size_t`) oder `bad_alloc` den Speicher erschöpfen (darunter). Beide Ausnahmen
enden in `std::terminate`: Die Engine **bricht ab**, statt die Datei
abzulehnen.

### 18.2 Symptome

- Die Engine stirbt beim Laden einer Szene, eines Projekts oder eines Skripts:
  `terminate called after throwing an instance of 'std::length_error'`, ohne
  hilfreichen Trace.
- Es passiert nur mit beschädigten Dateien; mit gültigen Dateien nie.
- Der Fehler wirkt zufällig: Er hängt davon ab, welches Byte der Datei
  verschoben ist.

### 18.3 Ursache

Die Länge wurde aus der Datei gelesen und direkt an `resize` oder den
Konstruktor von `std::vector` übergeben, ohne Grenze und ohne Abgleich mit dem
im Stream verbleibenden Inhalt.

### 18.4 Kanonische Korrektur (Muster R22 — die Länge begrenzen und mit dem verbleibenden Inhalt abgleichen)

Jede von der Festplatte gelesene Länge oder Anzahl wird mit **zwei** Filtern
geprüft:

1. **Eine Grenze pro Datentyp** (Pfad, Name, Text, Anzahl der Elemente), an
   einer einzigen gemeinsamen Stelle: `Herramientas/LimitesSerializacion.h`.
2. **Der verbleibende Inhalt**: Die Länge darf nicht mehr Bytes ankündigen, als
   in der Datei übrig sind.

Ungültige Daten **beenden das Lesen des Objekts mit einem klaren Fehler** (der
Stream wird als fehlgeschlagen markiert, und der Aufrufer gibt auf), und der
Prozess lebt weiter.

Der Helfer `leerLongitud` bündelt den Vorgang:

```cpp
LimitesSerializacion::leerLongitud(archivo, longitud,
                                    LimitesSerializacion::kRuta, 1, 0);
```

Der letzte Parameter ist das zulässige Minimum: `1` für einen Text (er darf
nicht leer sein) und `0` für eine Anzahl (eine Sammlung darf leer sein).

### 18.5 Checkliste zur Abhilfe

- [ ] Jede von der Festplatte gelesene Länge oder Anzahl läuft über
      `leerLongitud`.
- [ ] Die Grenze hängt vom **Typ** der Daten ab; es ist keine einzelne Zahl.
- [ ] Ungültige Daten beenden das Lesen mit einem Fehler; sie brechen nie ab.
- [ ] Es gibt einen Headless-Test, der eine Datei mit absurden Längen schreibt
      und prüft, dass das Lesen abbricht und der Prozess weiterlebt.

### 18.6 Protokoll der Fälle

| # | Ort | Operation | Werkzeug | Angewandte Korrektur | Commit |
|---|-----------|-----------|-------------|--------------|--------|
| 1 | `FunshiEngineGL/src/Objetos/Componentes/Script.cpp` | Den Quellpfad und den Klassennamen eines serialisierten Skripts lesen | GCC/Clang und MSVC | Die drei Längen werden mit `leerLongitud` gelesen (Muster R22) | `fix(serializacion): acotar las longitudes leidas del binario` |
| 2 | `FunshiEngineGL/src/Objetos/Componentes/AudioSource.cpp` | Den Clipnamen einer Audioquelle lesen | GCC/Clang und MSVC | Die Länge wird mit `leerLongitud` gelesen (Muster R22) | `fix(serializacion): acotar las longitudes leidas del binario` |
| 3 | `FunshiEngineGL/src/Behaviour/Reflection/BehaviourReflection.cpp` | Den Wertebaum eines Verhaltens lesen (Namen, Anzahlen, Gruppen) | GCC/Clang und MSVC | Begrenzte Längen, begrenzte Elementanzahl und eine Verschachtelungsgrenze (Muster R22) | `fix(serializacion): acotar las longitudes leidas del binario` |

---

## 19. Fünfzehntes Konzept: **Das Etikett eines gespeicherten Werts passt nicht mehr zu seinem Feld**

### 19.1 Muster

Ein serialisierter Wert speichert **seinen Typ** neben den Daten. Ändert sich
der Typ des Felds im Code (ein Text wird zur Ganzzahl, eine Liste zur Gruppe),
behält die Datei das alte Etikett: Der gespeicherte Wert und das Etikett, das
der Code erwartet, stimmen nicht mehr überein.

Die `std::variant`, die die Daten umhüllt, erlaubt nur **eine** aktive
Alternative. Sie mit dem vom Code erwarteten Typ zu lesen, wirft
`std::bad_variant_access`.

### 19.2 Symptome

- Die Engine bricht **innerhalb des Renderns der Oberfläche** ab (das
  `std::get` läuft beim Zeichnen des Inspector-Panels): `terminate called after
  throwing an instance of 'std::bad_variant_access'`.
- Der Fehler tritt beim Öffnen einer Szene auf, die vor einer Typänderung in
  einem Skript gespeichert wurde, nicht beim Speichern.
- Der Prozess stirbt, statt die nicht mehr gültigen Daten zu verwerfen.

### 19.3 Ursache

Beim Zuordnen der gespeicherten Werte zu den Feldern des Skripts behielt die
Engine den Wert unverändert, samt Etikett. Die Zuordnung erfolgt über den Namen
(absichtlich, um Umsortierungen zu überstehen), prüfte aber nicht, ob der Typ des
gespeicherten Werts der vom Feld deklarierte war.

### 19.4 Kanonische Korrektur (Muster R23 — ist der gespeicherte Typ nicht der des Felds, wird der Standardwert verwendet)

Stimmt beim Zuordnen das Etikett des gespeicherten Werts **nicht** mit dem des
aktuellen Felds überein, wird der gespeicherte Wert verworfen und der
Standardwert des Felds verwendet: Daten, die sich nicht mehr umdeuten lassen,
werden nicht mitgeschleppt.

Die allgemeine Regel: **Das Etikett hat Vorrang vor den Daten**. Der
gespeicherte Wert bleibt nur erhalten, solange sein Typ gültig ist.

Als zweite Barriere darf der Inspector die `variant` nicht blind per
`std::get` lesen: Der Zugriff erfolgt über den Typ, den das Etikett deklariert.

### 19.5 Checkliste zur Abhilfe

- [ ] Die Zuordnung über den Namen prüft auch den Typ.
- [ ] Ein Wert, dessen Typ nicht mehr gültig ist, wird durch den Standardwert des
      Felds ersetzt.
- [ ] Kein `std::get` auf eine `variant`, deren aktive Alternative nicht vorher
      geprüft wurde.
- [ ] Es gibt einen Headless-Test, der einen gespeicherten Wert mit einem anderen
      Typ als dem des Felds zuordnet und prüft, dass der Zugriff nicht wirft.

### 19.6 Protokoll der Fälle

| # | Ort | Operation | Werkzeug | Angewandte Korrektur | Commit |
|---|-----------|-----------|-------------|--------------|--------|
| 1 | `FunshiEngineGL/src/Behaviour/Reflection/BehaviourReflection.cpp` | Den Wertebaum der Szene den Feldern des Skripts zuordnen | GCC/Clang und MSVC | Stimmt das Etikett nicht überein, wird der Standardwert des Felds verwendet (Muster R23) | `fix(reflexion): el valor guardado con otro tipo no se arrastra` |

---

## 20. Sechzehntes Konzept: **Ein `continue` überspringt das Weiterschalten des Iterators, und die Schleife endet nie**

### 20.1 Muster

In einer Schleife über eine verkettete Liste steht das Weiterschalten zum
nächsten Element meist **am Ende des Rumpfs**. Ein `continue` im Rumpf
überspringt dieses Weiterschalten: Die Schleife kehrt mit **demselben** Element
zur Bedingung zurück und kommt nie voran.

### 20.2 Symptome

- Die Anwendung hängt (endet nicht) bei einer bestimmten Operation.
- Die Schleife wiederholt dieselbe Arbeit: Man sieht dieselbe Ressource immer
  wieder erzeugt und zerstört werden.
- Das Hängen hängt vom Zustand ab (ob die Bedingung erfüllt ist, die das
  `continue` auslöst), daher tritt es nicht immer auf.

### 20.3 Ursache

Das Weiterschalten des Iterators stand am Ende des `while`-Rumpfs, und eine
innere Prüfung nutzte `continue`, um es zu überspringen.

### 20.4 Kanonische Korrektur (Muster R24 — das Weiterschalten gehört in den Inkrementteil)

Das Weiterschalten des Iterators steht im **Inkrementteil** der
`for`-Schleife. So kann keine Anweisung im Rumpf es überspringen: `continue`
geht zum nächsten Durchlauf, der den Iterator konstruktionsbedingt
weiterschaltet.

```cpp
for (auto* pos = lista->first(); pos && pos->getElement();
     pos = (pos != lista->last()) ? lista->next(pos) : nullptr) {
    ...
}
```

Außerdem wird die Prüfung, die „kein Backend“ bedeutet, **vor** dem Erzeugen
oder Binden von Ressourcen ausgewertet: Die Schleife mitten in einer Operation zu
verlassen, hinterlässt den Grafikzustand halb fertig.

### 20.5 Checkliste zur Abhilfe

- [ ] Schleifen über Listen der Engine schalten im Inkrementteil weiter.
- [ ] Kein `continue` in einer Schleife mit manuellem Weiterschalten am Ende des
      Rumpfs.
- [ ] Prüfungen, die die Schleife verlassen, werden vor dem Zugriff auf
      Ressourcen ausgewertet.
- [ ] Hängt der Fehler vom Zustand ab, gibt es einen Headless-Test oder eine
      Sonde, die ihn deterministisch reproduziert.

### 20.6 Protokoll der Fälle

| # | Ort | Operation | Werkzeug | Angewandte Korrektur | Commit |
|---|-----------|-----------|-------------|--------------|--------|
| 1 | `FunshiEngineGL/src/Rendering/SceneRenderer.cpp` | Die Kameravorschauen im Editor zeichnen | GCC/Clang und MSVC | Das Weiterschalten steht im Inkrementteil der `for`-Schleife, und die Prüfung wird vor dem Erzeugen des Render-Ziels ausgewertet (Muster R24) | `fix(render): el avance del iterador no puede quedar detras de un continue` |

---

## 21. Siebzehntes Konzept: **Eine Verfügbarkeitsprüfung, die schwächer ist als die Initialisierung dahinter**

### 21.1 Muster

Ein Subsystem lädt Funktionen über Zeiger (OpenGL, Vulkan, ein Treiber) und
stellt zwei Dinge bereit: das Ergebnis des Ladens (welche Funktionen aufgelöst
wurden) und eine Verfügbarkeitsabfrage. Prüft die Abfrage **weniger** als das
Laden, gibt es einen Zustand, in dem das Laden fehlgeschlagen ist und die Abfrage
sagt, alles sei in Ordnung.

### 21.2 Symptome

- Ein Fehler, der nur auf Rechnern mit einem bestimmten Treiber auftritt: Die
  Engine folgt dem Zeichenpfad und ruft einen **Null**-Funktionszeiger auf.
- Das Symptom zeigt nicht auf das Subsystem: Der Absturz geschieht im
  Null-Aufruf, weit weg von der Ursache.

### 21.3 Ursache

Das Laden prüfte die dreißig Zeiger, die die Engine verwendet, die
Verfügbarkeitsabfrage aber nur **einen einzigen**.

### 21.4 Kanonische Korrektur (Muster R25 — die Verfügbarkeitsabfrage ist das Ergebnis des Ladens)

Das Laden speichert sein Ergebnis in einer Variable, und die Abfrage gibt es
unverändert zurück. Die beiden Antworten können sich nicht widersprechen.

```cpp
inline bool inicializado = false;

inline bool init() {
    // ... carga de las funciones ...
    inicializado = pfnA && pfnB && /* todas las que se usan */;
    return inicializado;
}

inline bool available() { return inicializado; }
```

### 21.5 Checkliste zur Abhilfe

- [ ] Die Verfügbarkeitsabfrage gibt das Ergebnis des Ladens zurück, keine eigene
      Teilprüfung.
- [ ] Jede über einen Zeiger geladene Funktion wird vor der Verwendung geprüft.
- [ ] Ein Zustand „nicht verfügbar“ wird **vor** dem Erzeugen oder Binden von
      Ressourcen geprüft.

### 21.6 Protokoll der Fälle

| # | Ort | Operation | Werkzeug | Angewandte Korrektur | Commit |
|---|-----------|-----------|-------------|--------------|--------|
| 1 | `FunshiEngineGL/src/Rendering/Backend/GLFuncs.h` | Entscheiden, ob das OpenGL-Backend zeichnen kann | GCC/Clang und MSVC | `available()` gibt das Ergebnis von `init()` zurück, das alle dreißig Funktionen verlangt (Muster R25) | `fix(render): la disponibilidad del backend comprueba todas las funciones` |

---

## 22. Achtzehntes Konzept: **Ein Framebuffer, der nicht geleert wird, verwirft, was gezeichnet wird**

### 22.1 Muster

Ein Renderer zeichnet in den Framebuffer des Fensters und verlässt sich auf
dessen Anfangsinhalt: Er leert weder Farbe noch Tiefe und erwartet, dass der
Treiber den Tiefenpuffer auf 1.0 lässt (den Wert, bei dem der Tiefentest alles
Gezeichnete durchlässt).

Nicht jeder Treiber garantiert das. Ist der Anfangswert nicht 1.0, verwirft der
Tiefentest (`LESS`) **alle** Fragmente: Weder Himmel noch Geometrie sind zu
sehen, und das Fenster bleibt schwarz.

### 22.2 Symptome

- Das Fenster des exportierten Spiels öffnet sich komplett schwarz; dieselbe
  Szene sieht im Editor gut aus.
- Das Log sagt nichts: kein Fehler, keine Ausnahme, nur schwarze Pixel.
- Der Fehler hängt vom Rechner ab: Bei einem Treiber beginnt der Puffer bei 1.0,
  und die Szene erscheint; bei einem anderen nicht.

### 22.3 Ursache

Die Schleife des exportierten Spiels leerte den Framebuffer nicht. Der Editor
tat es (`clearScreen` am Anfang des Frames), sodass dieselbe Engine mit zwei
Einstiegspunkten einen hatte, der den Frame leerte, und einen, der es nicht tat.

### 22.4 Kanonische Korrektur (Muster R26 — der Frame beginnt sauber)

Jeder Frame beginnt mit dem Leeren von Farbe und Tiefe, mit der Farbe aus dem
Erscheinungsprofil. Das Leeren liegt in einem gemeinsamen Helfer
(`FondoEscena::limpiar`), damit Editor und exportiertes Spiel den Frame gleich
beginnen:

```cpp
inline void limpiar(Rendering::Backend::IRenderBackend& backend,
                    const Apariencia& apariencia) {
    float fondo[3];
    color(apariencia, fondo);
    backend.setClearColor(fondo);
    backend.clearScreen(nullptr);
}
```

### 22.5 Checkliste zur Abhilfe

- [ ] Jeder Frame beginnt mit dem Leeren von Farbe **und** Tiefe.
- [ ] Die Leerfarbe stammt aus dem Erscheinungsprofil (eine einzige Quelle),
      nicht aus einem losen Wert, der in zwei Einstiegspunkten wiederholt wird.
- [ ] Editor und exportiertes Spiel verwenden denselben Helfer zum Leeren.

### 22.6 Protokoll der Fälle

| # | Ort | Operation | Werkzeug | Angewandte Korrektur | Commit |
|---|-----------|-----------|-------------|--------------|--------|
| 1 | `FunshiEngineGL/src/Runtime/main_juego.cpp` | Den Framebuffer am Anfang des Frames des exportierten Spiels leeren | Bildschirmfoto + Auslesen der Pixel (`glReadPixels`) | Der Frame leert Farbe und Tiefe mit `FondoEscena::limpiar` vor `scene->gameScene()` (Muster R26) | `fix(export): el juego exportado limpia el frame antes de dibujar` |

---

## 23. Neunzehntes Konzept: **Was nur ein anderes Werkzeug kompiliert, kompiliert niemand**

### 23.1 Muster

Eine Übersetzungseinheit, die der Build der Engine auslässt (weil sie der
Einstiegspunkt eines anderen Werkzeugs ist, das sein eigenes Projekt erzeugt),
wird nirgends kompiliert: weder in der Suite noch in der CI noch im
Arbeits-Build. Ihre Fehler zeigen sich erst, wenn der Benutzer exportiert, mit
der Toolchain der Zielplattform.

Übernimmt das erzeugte Projekt zudem die Flags des Engine-Builds (zum Beispiel
die Sanitizer, die die Export-Toolchain nicht mitbringt), wird aus „kompiliert
nicht“ „linkt nicht“.

### 23.2 Symptome

- Suite grün, CI grün, und das exportierte Spiel kompiliert nicht.
- Die Fehler liegen im Block der exportierenden Plattform (`#ifdef _WIN32`),
  daher sind sie unter Linux nicht einmal sichtbar.
- Das Linken scheitert mit `cannot find -lasan`: Das erzeugte Projekt hat die
  Sanitizer aktiviert, die die Engine standardmäßig aktiviert.

### 23.3 Ursache

`src/Runtime/main_juego.cpp` war aus der Engine-Bibliothek ausgenommen
(`list(REMOVE_ITEM SOURCES ...)`), und nur das vom Exporter erzeugte Projekt
kompilierte es. Niemand kompilierte diese Einheit in der CI, daher häuften sich
ihre Fehler still an; und das erzeugte Projekt übernahm `ENABLE_ASAN=ON`, das
die MinGW-Toolchain nicht unterstützt.

### 23.4 Kanonische Korrektur (Muster R27 — was nur ein anderes Werkzeug kompiliert, auch in der Engine kompilieren)

- Die Engine kompiliert die Einheit in einem eigenen Target (ohne Linken), bei
  jedem Build: `runtime-compile-check` kompiliert `src/Runtime/main_juego.cpp`
  mit denselben Headern und Definitionen wie die Binärdatei des Spiels.
- Das Werkzeug, das das Projekt erzeugt, deklariert die Flags, die es braucht:
  Das exportierte Projekt erzwingt `ENABLE_ASAN=OFF`, weil die Sanitizer zum
  Arbeits-Build der Engine gehören, nicht zum Export.

```cmake
if(NOT BUILD_RUNTIME)
    add_library(runtime-compile-check OBJECT ${SRC_DIR}/Runtime/main_juego.cpp)
    target_link_libraries(runtime-compile-check PRIVATE funshi_engine glfw)
endif()
```

### 23.5 Checkliste zur Abhilfe

- [ ] Jede Einheit, die ein externes Target kompiliert, hat im Engine-Build ein
      Target, das sie kompiliert (das Kompilieren findet die Fehler; das Linken
      fügt nur die Symbolfehler hinzu).
- [ ] Das erzeugte Projekt deklariert seine Flags (Sanitizer, Build-Typ), statt
      die des Arbeits-Builds versehentlich zu übernehmen.
- [ ] Dieses Target ist Teil der CI auf beiden Plattformen: Der Fehler der
      exportierenden Plattform ist nur dort sichtbar.

### 23.6 Protokoll der Fälle

| # | Ort | Operation | Werkzeug | Angewandte Korrektur | Commit |
|---|-----------|-----------|-------------|--------------|--------|
| 1 | `FunshiEngineGL/src/Runtime/main_juego.cpp` | Den Einstiegspunkt des exportierten Spiels unter Windows kompilieren | GCC (MinGW) | Die Laufzeit wird im Engine-Target `runtime-compile-check` kompiliert, das die CI unter Linux und Windows baut (Muster R27) | `ci: el runtime del juego exportado se compila en el build del motor` |
| 2 | `FunshiEngineGL/src/Exportador/GameExporter.cpp` | Die Binärdatei des exportierten Spiels mit der MinGW-Toolchain linken | CMake + GCC (MinGW) | Das erzeugte Projekt erzwingt `ENABLE_ASAN=OFF`: Das Linken verlangte `libasan`, das die Toolchain nicht mitbringt (Muster R27) | `fix(export): el juego exportado enlaza con el toolchain de la plataforma` |

---

## 24. Zwanzigstes Konzept: **Das Ergebnis einer Operation wird nur gezeichnet, solange die Operation läuft**

### 24.1 Muster

Ein Panel der Oberfläche startet eine lange Operation (kompilieren, exportieren,
packen) und zeichnet, solange sie dauert, ihren Fortschritt und ihr Log. Am Ende
schreibt die Operation ihr Ergebnis (Erfolg oder Fehler) in ein Feld und
**schaltet das „läuft“-Flag ab**. Das Panel zeichnet, was dieses Flag entscheidet:
Mit abgeschaltetem Flag zeichnet es wieder das Formular, und die Meldung —die
einzige Spur dessen, was passiert ist— bleibt in einem Feld, das niemand mehr
liest.

Das Ergebnis: Ein Fehler sieht genauso aus wie ein Klick, der nichts bewirkt hat.
Und wenn die Operation gar nicht erst begann (weil ihr Daten fehlten), hat der
Benutzer keine Möglichkeit, es zu erfahren: Auch das Log sagt nichts, weil sich
die Operation nie angekündigt hat.

### 24.2 Symptome

- Beim Klick auf die Schaltfläche „tut die Oberfläche nichts“: Das Formular ist
  noch da, ohne Fortschritt und ohne Fehler.
- Das Log der Engine zeigt keine Spur der Operation (sie begann nie) oder zeigt,
  dass sie begann, sagt aber nicht, wie sie endete.
- Derselbe Fehler lässt sich immer über denselben Weg reproduzieren (zum
  Beispiel nur, wenn der Editor mit einem bestimmten Parameter gestartet wurde).

### 24.3 Ursache

Zwei Dinge zusammen:

1. Das Panel entscheidet über das „läuft“-Flag, was es zeichnet, statt über den
   Zustand der Operation: Das Endergebnis hat keine eigene Phase und geht
   verloren, sobald die Operation endet.
2. Die Daten, die die Operation braucht (das zu exportierende Projekt), kamen nur
   über den interaktiven Weg (Projekt im Menü wählen). Auf den anderen Wegen
   —zum Beispiel beim Start des Editors mit bereits angegebenem Projekt—
   erhielt das Panel sie leer, also wurde die Operation vor dem Start abgelehnt,
   und der Grund ging mit ihr verloren.

### 24.4 Kanonische Korrektur (Muster R28 — das Ergebnis wird aufbewahrt und angezeigt)

Der Zustand der Operation liegt in einer Domänenklasse ohne Oberfläche, mit
expliziten Phasen; das Panel zeichnet, was die Phase sagt:

```cpp
enum class Fase { Configuracion, Exportando, Resultado };
enum class Resultado { Pendiente, Exito, Error };
```

- `finalizar(exito, mensaje)` setzt die Phase auf `Resultado` und **bewahrt**
  die Meldung: Das Panel hat eine Ansicht für diesen Zustand und zeichnet den
  Grund (grün oder rot), bis der Benutzer sie schließt.
- Die Vorbedingungen werden **vor** dem Start geprüft, und ihr Scheitern hinterlässt
  den Grund im Zustand (nicht in einem `return`, das den Text mitnimmt).
- Die Daten, die die Operation braucht, werden über alle Wege weitergegeben, die
  sie öffnen können: Die Projektverwaltung spiegelt sie in der Menüleiste auch
  dann, wenn das Projekt beim Start aufgelöst wird, nicht nur, wenn der Benutzer
  es von Hand wählt.
- Die Operation kündigt sich beim Start im Log (stdout) an: So beantwortet das
  Log die Frage „hat sie begonnen?“ und nicht der Eindruck, den die Oberfläche
  macht.

### 24.5 Checkliste zur Abhilfe

- [ ] Der Zustand der Operation hat eine Phase „beendet“, die das Ende überdauert,
      mit dem Ergebnis (Erfolg/Fehler) und dem Grund.
- [ ] Die Meldung wird in **allen** Phasen gezeichnet, in denen sie existiert,
      nicht nur, solange die Operation läuft.
- [ ] Die Vorbedingungen werden vor dem Start geprüft, und ihr Grund bleibt im
      Zustand sichtbar.
- [ ] Die Daten, die die Operation braucht, kommen über alle Wege an, die sie
      öffnen können (Start mit Parametern, Projektwechsel usw.).
- [ ] Die Operation hinterlässt beim Start und beim Ende eine Spur im Log.

### 24.6 Protokoll der Fälle

| # | Ort | Operation | Werkzeug | Angewandte Korrektur | Commit |
|---|-----------|-----------|-------------|--------------|--------|
| 1 | `FunshiEngineGL/src/GUI/Export/ExportDialog.cpp` und `FunshiEngineGL/src/Proyectos/GestorDeProyectos.cpp` | Das eigenständige Spiel aus dem Exportdialog exportieren | Sitzungslog des Editors (ohne `[Exporter]`-Spur) + lokale Sonde, die den Ablauf des Dialogs nachbildet | Der Zustand wandert nach `EstadoExportacion` mit Ergebnisphase und stets sichtbarem Grund; die Verwaltung spiegelt das Projekt in der Menüleiste auch beim Start mit `--proyecto` (Muster R28) | `fix(exportacion): el proyecto llega al dialogo y el resultado no se pierde` |
| 2 | `FunshiEngineGL/src/Exportador/GameExporter.cpp` und `FunshiEngineGL/src/FileManager/Proceso.cpp` | Das eigenständige Spiel exportieren: Die Build-Ausgabe ging verloren (sie erschien nur im Terminal des Editors) | Im Terminal beobachteter Build während des Exports (der Benutzer konnte ihn danach nicht prüfen) | Der Export hinterlässt seine Spur in einer eigenen Datei (`logs/Exportacion_*.log`), und die Abschlussmeldung nennt den Pfad; die Build-Phasen werden an dieselbe Datei angehängt, statt sich zu überschreiben (Muster R28) | `feat(exportacion): la traza de la exportación queda en un archivo` |

---

## 25. Einundzwanzigstes Konzept: **Die Abhängigkeiten einer Bibliothek sind Abhängigkeiten dessen, der sie nutzt**

### 25.1 Muster

Eine Binärdatei, die ihre Bibliotheken mitbringt, muss nicht nur die mitbringen,
die sie selbst importiert, sondern **alle, die von den importierten importiert
werden**. Die Hülle ist transitiv: Importiert A B und B C, braucht das Paket A, B
und C.

Nur die erste Ebene zu kopieren (die Importtabelle der ausführbaren Datei),
lässt das Paket unvollständig: Das Spiel startet und scheitert beim Anfordern der
zweiten Abhängigkeit.

### 25.2 Symptome

- Das exportierte Spiel startet, und das System verlangt eine Bibliothek, die
  nicht im Ordner liegt (typischerweise `zlib1.dll` oder `libminizip-1.dll`, die
  die Modellbibliothek anfordert).
- Die Bibliotheken, die die ausführbare Datei direkt importiert, **sind** im
  Ordner: Der Fehler kommt nicht vom Kopieren, sondern von dem, was fehlte.
- Der Fehler lässt sich auf jedem Rechner reproduzieren; er hängt nicht von der
  Umgebung ab.

### 25.3 Ursache

Der Abhängigkeitskopierer kopierte, was die ausführbare Datei importierte, ohne
zu prüfen, was diese DLLs importieren. Unter Windows werden
Drittanbieterbibliotheken (assimp) gegen Systembibliotheken (zlib, minizip)
gelinkt: Der Linker hinterlegt diese Abhängigkeiten in der DLL, die sie nutzt,
nicht in der ausführbaren Datei, daher erscheinen sie nicht in deren
Importtabelle.

### 25.4 Kanonische Korrektur (Muster R29 — die Abhängigkeitshülle ist transitiv)

- Die ausführbare Datei wird als das gelesen, was sie ist: ein PE mit seiner
  Importtabelle, aus der die genauen Namen (mit Version) der angeforderten DLLs
  stammen.
- Die Hülle wird **rekursiv** berechnet: Für jede kopierte DLL werden ihre
  Importe gelesen und ebenfalls kopiert, mit einer Menge besuchter Einträge, um
  nichts zu wiederholen und keine Zyklen zu durchlaufen.
- Die DLLs, die das System mitbringt, werden nicht kopiert (das Betriebssystem
  hat sie), und nicht gefundene werden im Log gemeldet: Das Spiel wird sie beim
  Start anfordern.

### 25.5 Checkliste zur Abhilfe

- [ ] Die Abhängigkeiten werden aus der Binärdatei gelesen (nicht aus einer von
      Hand geschriebenen Liste, die mit jeder Bibliotheksversion veraltet).
- [ ] Die Hülle ist transitiv: Auch die Importe jeder kopierten DLL werden
      durchlaufen.
- [ ] Es gibt eine Menge besuchter Einträge (sie vermeidet Zyklen und doppelte
      Arbeit).
- [ ] System-DLLs werden nicht kopiert, ebenso wenig solche, die die
      Systemversion verdecken würden (zum Beispiel eine Software-`opengl32.dll`
      statt der des Treibers).
- [ ] Was nicht gefunden wird, wird im Log gemeldet.

### 25.6 Protokoll der Fälle

| # | Ort | Operation | Werkzeug | Angewandte Korrektur | Commit |
|---|-----------|-----------|-------------|--------------|--------|
| 1 | `FunshiEngineGL/src/Exportador/GameExporter.cpp` | Das exportierte Spiel mit den benötigten DLLs packen | Ausführen der exportierten `.exe` (sie verlangt `zlib1.dll` und `libminizip-1.dll`) + `objdump -p` der ausführbaren Datei und der kopierten DLLs | `ImportacionesPE` (liest die Importtabelle) + transitive Abhängigkeitshülle (Muster R29) | `fix(export): el juego exportado lleva sus dependencias` |

---

## 26. Zweiundzwanzigstes Konzept: **Zwei kompilierende Operationen brauchen ihr eigenes Arbeitsverzeichnis**

### 26.1 Muster

Wenn eine Operation kompiliert, schreibt sie in ein Arbeitsverzeichnis. Hat
dieses Verzeichnis einen festen Namen (zum Beispiel `<salida>_build`), teilen
sich zwei überlappende Operationen denselben Ort: Die zweite leert das
Verzeichnis, während die erste kompiliert, und die erste scheitert mit
Build-Fehlern, die nichts mit dem kompilierten Code zu tun haben.

Das typische Symptom: `fatal error: opening dependency file ... No such file or
directory` bei Dateien, die existieren, und Fehler in Dateien, die die laufende
Änderung **nicht** berührt hat.

### 26.2 Symptome

- Ein Export scheitert mitten im Build mit „dependency file“-Fehlern bei
  Dateien, die existieren und die niemand angefasst hat.
- Der Export funktioniert, wenn man wartet, bis der andere fertig ist, und
  scheitert, wenn beide gleichzeitig gestartet werden.
- Die Fehler zeigen auf Dateien ohne Bezug zur Änderung: Der Fehler scheint vom
  kompilierten Code zu kommen, tut es aber nicht.

### 26.3 Ursache

Das Build-Verzeichnis wurde aus dem Namen der Ausgabe mit einem festen Suffix
abgeleitet, und der Export leerte es (`remove_all`) beim Start. Bei zwei
gleichzeitigen Exporten (etwa dem des Editors und einer Sonde) löscht der zweite
das Verzeichnis des ersten, während dieser kompiliert.

### 26.4 Kanonische Korrektur (Muster R30 — jede kompilierende Operation mit eigenem Verzeichnis)

- Das Build-Verzeichnis **gehört jeder Operation selbst** und wird **atomar**
  angelegt (`create_directory`, das fehlschlägt, wenn es schon existiert), sodass
  zwei gleichzeitig exportierende Prozesse nicht denselben Namen erhalten.
- Es liegt im **temporären Ordner des Systems**: Es ist ein Wegwerfverzeichnis,
  und Reste fehlgeschlagener Exporte sammeln sich dort nicht an.
- Der Export löscht es bei erfolgreichem Ende; schlägt er fehl, bleibt das
  Verzeichnis im temporären Ordner (den das System selbst aufräumt).

### 26.5 Checkliste zur Abhilfe

- [ ] Keine kompilierende Operation verwendet ein Arbeitsverzeichnis mit festem
      Namen.
- [ ] Das Verzeichnis wird atomar reserviert (das Anlegen des Verzeichnisses
      entscheidet, wer es nutzt).
- [ ] Das Verzeichnis ist ein Wegwerfverzeichnis (temporär) und hinterlässt keine
      Reste im Ordner des Benutzers.
- [ ] Bevor ein Arbeitsverzeichnis gelöscht wird, wird geprüft, dass keine andere
      Operation es nutzt.

### 26.6 Protokoll der Fälle

| # | Ort | Operation | Werkzeug | Angewandte Korrektur | Commit |
|---|-----------|-----------|-------------|--------------|--------|
| 1 | `FunshiEngineGL/src/Exportador/GameExporter.cpp` | Das eigenständige Spiel exportieren (zwei Exporte gleichzeitig) | Exportlog (`logs/Exportacion_*.log`): Fehler `opening dependency file ... No such file or directory` bei mehreren Dateien | `GameExporter::directorioBuildTemporal()`: eigenes, atomar reserviertes Verzeichnis im temporären Ordner des Systems (Muster R30) | `fix(exportacion): cada exportacion compila en su propio directorio` |

---

## 27. Dreiundzwanzigstes Konzept: **Die Datei-Zwischenablage des Systems ist kein Text**

### 27.1 Muster

Die Zwischenablage des Betriebssystems enthält **Dateien**, keinen Text, und jede
Plattform speichert sie in einem anderen Format:

- **Windows**: ein `CF_HDROP`, also ein `DROPFILES`-Block mit einem Header (der
  Versatz der Liste und zwei Flags) und der Liste der Pfade in ANSI oder UTF-16,
  abgeschlossen durch doppeltes Null. Es ist ein **Binärformat mit eigener
  Struktur**, keine Zeichenkette.
- **Linux**: eine `text/uri-list`, also Text mit einer `file://`-URI pro Zeile
  (mit prozentkodierten Zeichen im Namen).

Das Lesen des „Zwischenablagetexts“, das die meisten Fensterbibliotheken
anbieten, erreicht die Datei-Zwischenablage nicht: Unter Windows liefert es leer
oder null, wenn Dateien kopiert sind, und unter Linux liefert es die URI, nicht
den Pfad.

### 27.2 Symptome

- Einfügen mit `Strg+V` bewirkt nichts, obwohl die Dateien im Dateimanager des
  Systems kopiert sind.
- Die Zwischenablage liefert Text, der keine Pfade sind (`file:///home/...`),
  und das Kopieren scheitert mit „Datei nicht gefunden“.
- Unter Windows kommt ein Pfad mit Akzenten oder mit Zeichen außerhalb der
  Basisebene beschädigt an: Die Zwischenablage liefert sie in UTF-16, und die
  Engine arbeitet in UTF-8.

### 27.3 Ursache

Es wurde angenommen, die Datei-Zwischenablage sei reiner Text wie die
Zwischenablage eines Editors. Das ist sie nicht: Jedes Betriebssystem
veröffentlicht ein eigenes Format, und das der Windows-Shell ist binär.

### 27.4 Kanonische Korrektur (Muster R31 — ein Leser pro Plattform hinter einem Vertrag)

- Die Domäne **spricht nicht mit der System-API**: Sie fordert die Pfade über
  einen Vertrag (`IServicioPortapapeles`) an, dessen Implementierung zur
  Plattform gehört.
- Jede Implementierung **übersetzt das Format des Systems in eine Liste von
  Pfaden**: den `DROPFILES`-Block unter Windows, die `text/uri-list` (und, als
  Rückfall, die Liste einfacher Pfade) unter Linux.
- Die Übersetzung steckt in **reinen Funktionen** (ein Byteblock oder eine
  Zeichenkette geht hinein, eine Liste von Pfaden kommt heraus), sodass sie
  headless und auf beiden Plattformen ohne echte Zwischenablage getestet werden.
- UTF-16-Pfade werden beim Lesen **nach UTF-8 umgewandelt**: Die Engine arbeitet
  in UTF-8, und byteweise Pfadvergleiche würden scheitern, wenn jeder Pfad in
  seiner eigenen Kodierung gemessen würde.

### 27.5 Checkliste zur Abhilfe

- [ ] Niemand ruft „den Zwischenablagetext“ ab und erwartet Dateien.
- [ ] Das Format jeder Plattform steckt in einer reinen, getesteten Funktion,
      nicht verteilt über den Code, der sie nutzt.
- [ ] Die Umwandlung der Kodierung geschieht beim **Lesen**, nicht beim
      Vergleichen.
- [ ] Der Fall „keine Zwischenablage“ (Server ohne Desktop) wird zu einer Warnung
      herabgestuft, nicht zu einem Fehler.

### 27.6 Protokoll der Fälle

| # | Ort | Operation | Werkzeug/BS | Angewandte Korrektur | Commit |
|---|-----------|-----------|---------------|--------------|--------|
| 1 | `FunshiEngineGL/src/FileManager/PortapapelesSistema.cpp` | Dateien des Systems mit `Strg+V` einfügen | Windows (`CF_HDROP`) / Linux (`text/uri-list`) | Vertrag `IServicioPortapapeles` + ein Leser pro Plattform + reine Parser in `PortapapelesParsers.h` (Muster R31) | `feat(explorador): arrastrar y pegar archivos del sistema` |

---

## 28. Vierundzwanzigstes Konzept: **Der Drop des Systems kommt außerhalb des GUI-Frames an**

### 28.1 Muster

Die Fensterbibliothek liefert das Ablegen von Dateien in ihrer
**Ereignisschleife**, nicht im Zeichenframe. In diesem Moment weiß die Ansicht
noch nicht, welchen Ordner sie zeigt, denn der sichtbare Ordner ist ein Datum des
Frames (der Benutzer hat ihn beim Navigieren gewählt).

### 28.2 Symptome

- Die abgelegten Dateien landen in einem festen Ordner oder in dem, der beim
  Öffnen des Fensters offen war, und nicht in dem, den der Benutzer vor sich
  hatte.
- Die Ansicht wird aus dem System-Callback verändert, und das Durchlaufen des
  Ordners wird mittendrin ungültig (Geistereinträge, hängende Zeiger).
- Das Ziel wird an der Stelle des Drops entschieden, und der Benutzer kann es
  nicht korrigieren.

### 28.3 Ursache

Der Drop-Callback wurde behandelt, als wäre er ein GUI-Frame: Darin wurde der
Zustand der Ansicht abgefragt und in sie geschrieben. Im Callback gehört dieser
Zustand aber zum vorherigen Frame (oder zu keinem).

### 28.4 Kanonische Korrektur (Muster R32 — das System reiht ein, die Ansicht arbeitet ab)

- Der Systemdienst **reiht die Pfade ein** und fasst die Ansicht nicht an.
- Die Ansicht **arbeitet die Warteschlange in ihrem Frame ab**, und dann kennt
  sie den sichtbaren Ordner: Das Ziel wird dort berechnet, mit frischen Daten.
- Die Warteschlange ist die Grenze zwischen dem Ereignis-Thread des Systems und
  dem GUI-Frame, daher ist sie geschützt (das System kann den Drop aus seinem
  eigenen Thread liefern).

### 28.5 Checkliste zur Abhilfe

- [ ] Der System-Callback liest und schreibt den Zustand der Ansicht nicht.
- [ ] Das Ziel einer Operation wird im Frame berechnet, nicht im Callback.
- [ ] Die Warteschlange zwischen System und GUI ist geschützt, wenn die Threads
      verschieden sind.
- [ ] Das System, das die Ereignisse liefert (Fenster), und das, das sie
      verarbeitet (Ansicht), sind getrennte Teile mit einem Vertrag dazwischen.

### 28.6 Protokoll der Fälle

| # | Ort | Operation | Werkzeug/BS | Angewandte Korrektur | Commit |
|---|-----------|-----------|---------------|--------------|--------|
| 1 | `FunshiEngineGL/src/FileManager/ReceptorDropGlfw.cpp` + `ContentFolderInterface::contentGUI()` | Dateien aus dem Dateimanager des Systems auf das Editorfenster ziehen | GLFW (Drop aufs Fenster) | Vertrag `IServicioDrop`: Der Dienst reiht ein, und die Ansicht arbeitet in ihrem Frame ab, wo sie den sichtbaren Ordner kennt (Muster R32) | `feat(explorador): arrastrar y pegar archivos del sistema` |

---

## 29. Änderungsverlauf

| Datum | Autor | Änderung |
|-------|-------|--------|
| 2026-09-27 | Gianfranco Ivan Enrique | Dokument erstellt; Protokoll der Fälle #1–3; Vorlage und Checkliste für Agenten festgelegt. |
| 2026-10-04 | Gianfranco Ivan Enrique | Fall #4: Die beim Build eingebackene JVM-Bibliothek wurde dort übergeben, wo JDK-Wurzeln erwartet wurden, und immer verworfen. Checkliste um den Typ der eingebackenen Daten erweitert. |
| 2026-09-27 | Gianfranco Ivan Enrique | Zweites Konzept hinzugefügt (Muster R8, abgelehnter Schreibzugriff im Installationsverzeichnis) mit seinem Protokoll der Fälle, nach dem Absturz beim Zuweisen eines Skripts in der installierten Binärdatei. |
| 2026-09-27 | Gianfranco Ivan Enrique | Drittes Konzept hinzugefügt (Muster R9, irreführende `tellg`/`seekg`-Offsets in Textstreams mit CRLF) mit seinem Fall #1, nach dem Fehler mit den Geisterobjekten „Scene“ (H-17). |
| 2026-09-27 | Gianfranco Ivan Enrique | Viertes Konzept hinzugefügt (Muster R10, `CREATE_UNICODE_ENVIRONMENT` bei UTF-16-Blöcken in `CreateProcessW` erforderlich) mit seinem Fall #1, nach Fehler 87 beim Übergeben der vcvars-Umgebung/zusätzlichen Variable (H-3 Stufe 2). |
| 2026-09-28 | Gianfranco Ivan Enrique | Fünftes Konzept hinzugefügt (Muster R11, ein geladenes Bild sperrt seine Datei unter Windows) mit seinem Fall #1, nach dem `Permission denied` von `ld`, als zwei Objekte dasselbe Skript nutzten (H-20). |
| 2026-09-28 | Gianfranco Ivan Enrique | Fall #4 zum ersten Konzept hinzugefügt: Drop zwischen Panels (ShowFolder → BrowseFile und ShowFolder → ShowFolder, anderer Ordner) mit expliziter Invalidierung des Grid-Caches an Quelle und Ziel. |
| 2026-09-29 | Gianfranco Ivan Enrique | Sechstes Konzept hinzugefügt (Muster R12, ein Core-Profile-Kontext lehnt jedes Zeichnen ohne gebundenes VAO ab) mit seinem Fall #1, nach dem Verlaufshimmel, der in einem 4.6-Core-Kontext nicht gezeichnet wurde. |
| 2026-10-04 | Gianfranco Ivan Enrique | Achtes Konzept hinzugefügt (Muster R14, ein beim Build eingebackener Wert gilt auf seinem Rechner und auf keinem anderen) mit seinen Fällen #1–#2, nach den C++-Skripten, die im installierten Paket nicht kompilierten; Fall #5 des zweiten Konzepts erfasst (Installation pro Benutzer, ohne UAC). |
| 2026-10-03 | Gianfranco Ivan Enrique | Siebtes Konzept hinzugefügt (Muster R13, eine Kompatibilitätsmigration nimmt die Ordner der Engine mit) mit seinem Fall #1, und Fall #4 des zweiten Konzepts erfasst (Muster R8, abgelehnter Schreibzugriff im Installationsverzeichnis), nach dem Startlog, das bei Installation in `Program Files` nicht geschrieben wurde. |
| 2026-10-11 | Gianfranco Ivan Enrique | Muster R15 (beim Vergleich von Pfaden entscheidet das native Trennzeichen) zur Mustertabelle hinzugefügt: `std::filesystem` baut unter Windows `\logs`, und die Tests verglichen mit Literalen mit `/`, was 6 rote Prüfungen nur auf windows-latest hinterließ. |
| 2026-10-11 | Gianfranco Ivan Enrique | Muster R16 hinzugefügt (die Auflösung von `mtime` hängt von der Toolchain ab, nicht vom FS): Das Lesen über die MinGW-CRT kommt aus `stat` (1 Sekunde), und ihr Setter greift nicht bei Verzeichnissen, sodass der Polling-Rückfall des `FileSystemWatcher` dort keine Änderungen unter einer Sekunde sieht. Der Konstruktor des Watchers setzt nun die echte mtime der Wurzel statt der Epoche (vermeidet einen nutzlosen Neuscan beim Start), und das Intervall wurde injizierbar, damit sich der Vertrag testen lässt. |
| 2026-10-16 | Gianfranco Ivan Enrique | Neuntes Konzept hinzugefügt (Muster R17, die Mehrprozess-Web-Engine startet Ihre Binärdatei neu): `CefExecuteProcess` am Anfang von `main` in Editor und exportiertem Spiel, mit Initialisierung nach GL, Pumpen pro Frame und Herunterfahren vor dem Abbau von ImGui/GL. |
| 2026-10-20 | Gianfranco Ivan Enrique | Zehntes Konzept hinzugefügt (Muster R18, eine zur Konfigurationszeit erzeugte Datei gilt für eine Konfiguration und keine andere) mit seinem Fall #1, nach dem Konfigurationsfehler des Windows-Builds mit Visual Studio: Der Header mit den Pfaden der Test-Plugins wurde in eine gemeinsame Datei erzeugt, und CMake brach ab, als es sie einmal pro Konfiguration schrieb. |
| 2026-10-20 | Gianfranco Ivan Enrique | Elftes Konzept hinzugefügt (Muster R19, ein Typ, der mit einem anderen Class-Key als in seiner Definition deklariert wird, erzeugt zwei verschiedene Symbole) mit seinen Fällen #1–#2, nach dem LNK2019 beim Linken der Engine mit Visual Studio: `Mesh` und `Image` wurden als `class` vorwärtsdeklariert und sind als `struct` definiert, und MSVC unterscheidet die beiden Symbolnamen. |
| 2026-10-20 | Gianfranco Ivan Enrique | Zwölftes Konzept hinzugefügt (Muster R20, der Name eines gespeicherten Typs hängt vom Compiler ab) mit seinen Fällen #1–#5, nach dem Scheitern von `prefab-tests` unter Windows: MSVC schreibt `"class Transform"` in `typeid().name()`, und das manuelle Abschneiden des GCC-Manglings kürzte Namen mit `E`. |
| 2026-10-20 | Gianfranco Ivan Enrique | Dreizehntes Konzept hinzugefügt (Muster R21, eine ohne RTTI gebaute Drittanbieterbibliothek macht `dynamic_cast` unbrauchbar) mit seinen Fällen #1–#2, nach dem Abbruch von `tilemap-tests` unter Windows: Das Bullet-Paket von vcpkg wird mit `USE_MSVC_DISABLE_RTTI=ON` gebaut, und das `dynamic_cast` auf eine Shape las ein null-typeinfo. |
| 2026-10-20 | Gianfranco Ivan Enrique | Vierzehntes Konzept hinzugefügt (Muster R22, eine aus der Binärdatei gelesene Länge als Reservierungsgröße verwendet) mit seinen Fällen #1–#3: Die Längen von Skriptpfad, Clipname und Wertebaum werden nun begrenzt und mit dem verbleibenden Inhalt abgeglichen; ohne Grenze brach eine beschädigte Datei die Engine mit `std::length_error` ab. |
| 2026-10-20 | Gianfranco Ivan Enrique | Fünfzehntes Konzept hinzugefügt (Muster R23, das Etikett eines gespeicherten Werts passt nicht mehr zu seinem Feld) mit seinem Fall #1: Ein Skript, das den Typ eines Felds ändert, ließ die `std::variant` des Inspectors mit der alten Alternative zurück, und das ImGui-Rendern brach mit `std::bad_variant_access` ab. |
| 2026-10-20 | Gianfranco Ivan Enrique | Sechzehntes Konzept hinzugefügt (Muster R24, ein `continue` überspringt das Weiterschalten des Iterators, und die Schleife endet nie) mit seinem Fall #1: Der Vorschau-Durchlauf des Editors drehte sich um dasselbe Element, wenn das Backend nicht verfügbar war. |
| 2026-10-20 | Gianfranco Ivan Enrique | Siebzehntes Konzept hinzugefügt (Muster R25, eine Verfügbarkeitsprüfung, die schwächer ist als die Initialisierung dahinter) mit seinem Fall #1: `available()` des OpenGL-Backends prüfte nur eine der dreißig Funktionen, die das Laden verlangt. |
| 2026-10-21 | Gianfranco Ivan Enrique | Achtzehntes Konzept hinzugefügt (Muster R26, der Frame beginnt sauber) mit seinem Fall #1: Das exportierte Spiel leerte den Framebuffer nicht, der Tiefenpuffer begann beim Treiber des Rechners nicht bei 1.0, und das Fenster blieb schwarz. |
| 2026-10-21 | Gianfranco Ivan Enrique | Neunzehntes Konzept hinzugefügt (Muster R27, was nur ein anderes Werkzeug kompiliert, kompiliert niemand) mit seinen Fällen #1–#2: Der Einstiegspunkt des exportierten Spiels lag außerhalb jedes Builds (nur der Exporter kompilierte ihn), und das erzeugte Projekt übernahm die Sanitizer der Engine, die die Export-Toolchain nicht mitbringt. |
| 2026-10-21 | Gianfranco Ivan Enrique | Zwanzigstes Konzept hinzugefügt (Muster R28, das Ergebnis einer Operation wird aufbewahrt und angezeigt) mit seinem Fall #1: Der Exportdialog zeichnete den Grund nur, solange der Export lief, und bei mit `--proyecto` gestartetem Editor erhielt der Dialog ein leeres Projekt: Der Export wurde abgelehnt, und der Fehler ging verloren. |
| 2026-10-21 | Gianfranco Ivan Enrique | Einundzwanzigstes Konzept hinzugefügt (Muster R29, die Abhängigkeiten einer Bibliothek sind Abhängigkeiten dessen, der sie nutzt) mit seinem Fall #1: Das exportierte Spiel brachte nur die DLLs mit, die es selbst importierte, und die von diesen importierten (zlib und minizip aus der Modellbibliothek) blieben draußen: Beim Start verlangte das System sie. |
| 2026-10-21 | Gianfranco Ivan Enrique | Zweiundzwanzigstes Konzept hinzugefügt (Muster R30, zwei kompilierende Operationen brauchen ihr eigenes Arbeitsverzeichnis) mit seinem Fall #1: Der Export kompilierte in `<salida>_build`, einem festen Namen, der beim Start geleert wurde; zwei gleichzeitige Exporte kamen sich in die Quere, und der erste scheiterte mit „dependency file“-Fehlern ohne Bezug zum Code. |
| 2026-10-21 | Gianfranco Ivan Enrique | Zweiten Fall von Muster R28 hinzugefügt (das Ergebnis einer Operation wird aufbewahrt und angezeigt): Die Build-Ausgabe des Exports erschien nur im Terminal des Editors und ließ sich daher nicht prüfen; jetzt bleibt sie in einer eigenen Trace-Datei, deren Pfad die Abschlussmeldung nennt. |
| 2026-10-21 | Gianfranco Ivan Enrique | Dreiundzwanzigstes und vierundzwanzigstes Konzept hinzugefügt (Muster R31, die Datei-Zwischenablage des Systems ist kein Text; Muster R32, der Drop des Systems kommt außerhalb des GUI-Frames an) mit je einem Fall #1: Die Datei-Zwischenablage wird unter Windows als `CF_HDROP`-Block und unter Linux als `text/uri-list` veröffentlicht, und den Drop liefert die Fensterbibliothek in ihrer Ereignisschleife, wenn die Ansicht noch nicht weiß, welchen Ordner sie zeigt. |
| 2026-10-21 | Gianfranco Ivan Enrique | Fälle #5–#6 von Muster R7 hinzugefügt (explizite Cache-Invalidierung): Das Menü „Copy Exist File“ kopierte die Datei, ohne den Grid-Cache zu invalidieren, und der Import aus dem System tat es ebenfalls nicht. |

---

*Dieses Dokument lebt: Jeder neue Fehler dieser Klasse muss in der Tabelle seines Konzepts erfasst werden (§2 für das erste, §6.5 für das zweite, §7.5 für das dritte, §8.5 für das vierte, §9.5 für das fünfte, §10.5 für das sechste, §11.5 für das siebte, §12.6 für das achte, §13.6 für das neunte, §14.6 für das zehnte, §15.6 für das elfte, §16.6 für das zwölfte, §17.6 für das dreizehnte, §18.6 für das vierzehnte, §19.6 für das fünfzehnte, §20.6 für das sechzehnte, §21.6 für das siebzehnte, §22.6 für das achtzehnte, §23.6 für das neunzehnte, §24.6 für das zwanzigste, §25.6 für das einundzwanzigste, §26.6 für das zweiundzwanzigste, §27.6 für das dreiundzwanzigste und §28.6 für das vierundzwanzigste); deckt er ein neues Muster auf, ist es in §4 aufzunehmen.*

## CEF: „Invalid file descriptor to ICU data received“ in InitializeICU

- **Symptom**: Beim Start der Engine mit `FUNSHI_CEF=ON` bricht `CefInitialize` in
  `base::i18n::InitializeICU()` mit `Invalid file descriptor to ICU data received`
  ab (SIGTRAP). Build und Tests bestehen; nur der echte Start scheitert.
- **Belege**: Der `gdb`-Backtrace zeigt den Fehler in `CefInitialize` →
  `content::ContentMainRunnerImpl::Initialize` → `base::i18n::InitializeICU`.
  `icudtl.dat` liegt neben der Binärdatei und ist gültig (Magic `90 00 da 27`).
- **Vermutete Ursache**: ein Unterschied zwischen der funktionierenden Sonde (`sondas/cef_probe/`) und
  der Engine beim Start von CEF (argv[0]/cwd, Hilfsdateien wie
  `v8_context_snapshot.bin`, `chrome_*.pak` oder die Konfiguration von `CefSettings`).
  Die Sonde startet; die Engine nicht, obwohl sie dieselben Ressourcen hat.
- **Tatsächliche Ursache (gelöst am 2026-10-17)**: CEF sucht `icudtl.dat` (und die übrigen
  Ressourcen) **im Verzeichnis von `libcef.so`**, nicht neben der ausführbaren Datei. Im
  Build liegt `libcef.so` in `build-cef/cef/.../Release/`, während die
  Ressourcen nach `build-cef/` (neben die Binärdatei) kopiert wurden. Deshalb
  erhielt `InitializeICU` einen ungültigen fd.
- **Korrektur**: `icudtl.dat` (und `v8_context_snapshot.bin`, `resources.pak`,
  `chrome_*.pak`, `locales/`) in das Verzeichnis von `libcef.so` kopieren. Danach
  startete die Engine mit `[webui] Backend activo: cef`.
- **Stand**: für den Entwicklungs-Build gelöst; das POST_BUILD von CMake muss
  die Ressourcen neben `libcef.so` kopieren (nicht nur neben die ausführbare Datei), damit
  Export und CI funktionieren. Die Warnung zu `resources.pak` (im
  cwd nicht gefunden) ist nebensächlich und wird gelöst, indem auch diese Datei kopiert wird.
- **Checkliste**: prüfen, dass alle Dateien der Sonde kopiert sind
  (`v8_context_snapshot.bin`, `chrome_100/200_percent.pak`, `resources.pak`,
  `icudtl.dat`, `locales/`, `libcef.so`), dass `CefExecuteProcess` als
  Erstes in `main` aufgerufen wird und dass `argv[0]` auf die echte Binärdatei zeigt.
