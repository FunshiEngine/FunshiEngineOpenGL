# Windows-Paket: Beta / Alpha / Demo

[Español](README_PAQUETE_WINDOWS.md) · [English](README_PAQUETE_WINDOWS.en.md) · [Português](README_PAQUETE_WINDOWS.pt.md) · [Русский](README_PAQUETE_WINDOWS.ru.md) · **Deutsch** · [日本語](README_PAQUETE_WINDOWS.ja.md)

Dieses Verzeichnis enthält ALLES, was zum Erzeugen des Windows-Installers von
FunshiEngineGL nötig ist (auch die GitHub-Actions-Pipeline verwendet es).

## Was erzeugt wird

```
packaging/
├── FunshiEngineGL_setup.iss      Script Inno Setup 6 (el instalador)
├── HacerInstalador.bat           UN CLIC: dependencias + build + dist + setup.exe
├── stage_dist_win.ps1            Monta packaging\dist\ (exe + dlls + Imagenes)
├── README_PAQUETE_WINDOWS.md     (este archivo)
└── dist\                         Montaje de lo que se instala (autogenerado)
└── instalador\                   Setup final: FunshiEngineGL-<version>-<canal>-setup.exe
```

## Voraussetzungen (nur einmal, auf Ihrem Windows-PC)

1. Visual Studio 2022 (Desktop C++).
2. CMake im PATH.
3. Geklontes vcpkg (http://vcpkg.io + `bootstrap-vcpkg.bat`). Es wird über
   `VCPKG_ROOT`, `C:\Users\gianf\vcpkg` oder `C:\vcpkg` erkannt.
4. Inno Setup 6 (https://jrsoftware.org/isinfo.php) — **optional**: Ohne es
   wird nur `dist\` gebaut, nicht der Installer.

## Den Installer bauen

```bat
cd FunshiEngineGL\packaging
HacerInstalador.bat            REM build + dist + setup.exe
```

Ausgeführte Schritte:

1. `vcpkg install glfw3 assimp bullet3 glm --triplet x64-windows`
   (lädt die Abhängigkeiten herunter; beim ersten Mal dauert es mehrere
   Minuten).
2. `cmake` konfiguriert `build-win` mit der vcpkg-Toolchain in **Release**.
3. Baut `FunshiEngineGL.exe` und führt `ctest` aus (schlagen die Tests fehl,
   wird **kein** Installer erzeugt: Rotes wird nicht veröffentlicht).
4. `stage_dist_win.ps1` stellt `dist\` zusammen:
   - `FunshiEngineGL.exe`
   - DLLs aus vcpkg (`glfw3.dll`, `assimp-*.dll`, `Bullet*.dll`, `zlib1.dll`, ...)
   - VC++-Laufzeit (`msvcp140.dll`, `vcruntime140*.dll`), falls das Redist
     vorhanden ist
   - `Imagenes\` (Symbole des Editors, erforderlich)
5. Ist Inno Setup vorhanden, wird
   `dist\instalador\FunshiEngineGL-<version>-<kanal>-setup.exe` kompiliert (den
   Ausgabeordner bestimmt die `.iss`: `OutputDir` ist relativ zu `SourceDir`,
   also `dist`). Es ist derselbe Pfad, den die CI veröffentlicht, daher wird ein
   von Hand gebauter Installer als Artefakt hochgeladen, ohne etwas zu
   verschieben.

## Was setup.exe installiert

- Programm, DLLs und Ordner in `%LOCALAPPDATA%\Programs\FunshiEngineGL\` (der
  Programmordner des Benutzers).
- Verknüpfungen im Startmenü und auf dem Desktop, die im Ordner der Anwendung
  starten, damit `IconosGUI` seine Bilder und die C++-Skripte ihre Header
  finden.
- Legt die leere Wurzel `{app}\FunshiEngine-DATA\` an: Dort liegen die Projekte,
  die der Benutzer erstellt (`<name>\Memory\Binarios\Scene`,
  `<name>\src<name>`), und die Konfiguration (`Configuracion.json`,
  `imgui.ini`). Feste Ordner `Modelos\Texturas\Imagenes` werden nicht
  installiert.
- Optional, über die Kontrollkästchen auf der Komponentenseite:
  **FunshiEngineCLI** und **FunshiEngineAI**. Sie sind nicht im Installer
  enthalten: Wenn sie angehakt sind, werden sie aus dem neuesten Release des
  jeweiligen Repositorys heruntergeladen und automatisch in
  `{app}\FunshiEngineCLI\` (wird zum `PATH` des Benutzers hinzugefügt) und
  `{app}\FunshiEngineAI\` (mit Verknüpfung im Startmenü) installiert. Ohne
  Internet wird die Engine trotzdem installiert und am Ende erscheint ein
  Hinweis. Beim Deinstallieren werden sie ebenfalls entfernt.

Die Installation erfolgt **pro Benutzer und ohne UAC**
(`PrivilegesRequired=lowest`). Sie fragt kein Administratorpasswort ab und
schreibt nichts nach `Program Files`.

> Einzige Ausnahme: Wenn Sie den vom Installer angebotenen JDK-Download
> annehmen, wird das Temurin-MSI maschinenweit installiert, und dieser Schritt
> kann eine Rechteerhöhung verlangen, weil er `JAVA_HOME` in der Umgebung des
> Rechners setzt.

### Aktualisieren von einer mit Administratorrechten installierten Version

Alte Installationen mit `PrivilegesRequired=admin` liegen in
`C:\Program Files\FunshiEngineGL` und sind in HKLM registriert. Die neue wird
pro Benutzer (HKCU) registriert, daher sieht Inno sie nicht als dieselbe
Anwendung: **Deinstallieren Sie die vorherige Version, bevor Sie die neue
installieren**, sonst existieren zwei Kopien nebeneinander. Ihre Projekte gehen
nicht verloren: Sie liegen im Ordner `FunshiEngine-DATA` der alten Installation,
und die Engine kopiert nur das Fehlende, wenn sie den ursprünglichen Ordner
schreibgeschützt vorfindet (Migration von `ProjectPaths`).

### Wo die Engine die Benutzerdaten speichert

Jeder Schreibvorgang hängt an einer einzigen Wurzel, der, die
`ProjectPaths::directorioBase()` ermittelt: `{app}\FunshiEngine-DATA` (neben
der ausführbaren Datei), wenn dort geschrieben werden kann, andernfalls der
Datenordner des Benutzers (`%APPDATA%\FunshiEngineGL\FunshiEngine-DATA`). Die
Engine wählt die Wurzel, indem sie tatsächlich prüft, ob sie schreiben kann,
statt anzunehmen, wo sie liegt.

Bei der Installation pro Benutzer ist der erste Fall der übliche, weil `{app}`
in Ihrem Profil liegt. Der zweite tritt auf, wenn die Engine mit erhöhten
Rechten auf einer Installation in `Program Files` läuft oder wenn der Ordner
der ausführbaren Datei schreibgeschützt ist.

Das Log landet in `logs\` innerhalb derselben Wurzel und wird daher immer
geschrieben (`FunshiEngineGL_<AAAAMMDD_HHMMSS>.log`, UTC-Zeit).

Mit der echten ausführbaren Datei geprüft: Ist ihr Ordner schreibgeschützt,
schreibt sie dort nichts, und der ganze Baum (`Configuraciones`, `Proyects`,
`Exportaciones`, `logs`) erscheint im Datenordner des Benutzers. Das ist nicht
hypothetisch: Ohne den Ausweichpfad schlugen Schreibvorgänge stillschweigend
fehl —kein Aufrufer prüfte den Rückgabewert— und die Engine las korrekt, konnte
aber weder die Konfiguration noch die Szenen speichern.

## Versionierung für Demo/Alpha/Beta

Die Produktversion hat eine einzige Quelle: `FUNSHI_VERSION` in
`FunshiEngineGL/CMakeLists.txt`. Daraus ergeben sich die Projektversion und die
Ressource `VERSIONINFO` der `.exe`. Sie lässt sich ändern, ohne die Datei
anzufassen:

```bash
cmake -B build -S FunshiEngineGL -DFUNSHI_VERSION=0.6.0
```

Die `.iss` hat ihr eigenes `MiVersion` für den Namen des Installers und den
Kanal:

```iss
#define MiVersion "0.5.6"
#define MiCanal "alpha"   ; demo | alpha | beta | rc
```

Es muss mit der Version der gepackten `.exe` übereinstimmen; sonst kündigt der
Installer eine Version an und enthält eine andere. Beim Veröffentlichen über
GitHub Actions muss das nicht kontrolliert werden: Der Workflow übergibt die
Tag-Nummer an `-DFUNSHI_VERSION` und schreibt `MiVersion` in der `.iss` mit
demselben Wert um (der Linux-Installer mit Qt IFW wird genauso versioniert: Der
Workflow schreibt `Version` in `packaging/ifw/config/config.xml` sowie
`Version` und `ReleaseDate` in
`packaging/ifw/packages/com.funshi.engine/meta/package.xml` um). Beim Bauen von
Hand beide Stellen ändern.

Jede Kombination erzeugt ihre eigene Ausgabedatei, sodass sich Builds nicht
vermischen (zum Beispiel `FunshiEngineGL-0.5.6-beta-setup.exe`).

## Erster Start und Demo-Szene

- Beim ersten Mal startet die Szene leer (der Editor legt beim Laden
  `SceneBBDDObjetos.txt` an).
- Beim Anlegen eines Projekts werden die Ordner automatisch in
  `{app}\FunshiEngine-DATA\<name>\` erzeugt (`Memory\Binarios\Scene` +
  `src<name>`). Ziehen Sie Meshes aus dem Dateibaum (Wurzel `src<name>`) in den
  Viewport, um Ihre Demo-Szene aufzubauen.
- Asset-Pfade werden **relativ zur Projektwurzel** (`src<name>`) gespeichert und
  überstehen daher das Verschieben des Projektordners.

## GitHub Actions (automatischer Installer)

Der Workflow `.github/workflows/windows-release.yml` baut den Installer auf
einem Windows-Runner und veröffentlicht ihn als Artefakt, ohne Ihren PC
anzufassen:

- Manuell: `Actions` -> `Windows (instalador)` -> `Run workflow`.
- Automatisch: durch Erstellen eines Tags `v*` (zum Beispiel
  `git tag v0.5.0-alpha`).

Der erste Lauf dauert ~10-15 Min. (er baut Assimp und Bullet aus vcpkg);
danach ist er gecacht und viel schneller.

## Bekannte Einschränkungen (auf dem Weg zu 1.0 zu beheben)

1. **Absolute Projektpfade**: Asset-Pfade werden relativ zur Wurzel des offenen
   Projekts (`src<name>`) gespeichert, nicht zum Ordner der ausführbaren Datei.
   Der Projektordner kann verschoben werden, und sie bleiben gültig. Noch nicht
   gelöst ist ein gespeicherter Pfad, der von einem anderen Rechner stammt.
2. **Szenen mit Linux-Pfaden**: Die `.db`-Dateien speichern die absoluten Pfade,
   die geladen wurden. Eine unter Linux erstellte Szene
   (`/home/.../FunshiEngine-DATA/...`) findet ihre Assets unter Windows nicht
   ohne Weiteres; die Modelle müssen aus dem Baum neu importiert oder die Szene
   unter Windows neu erzeugt werden.
