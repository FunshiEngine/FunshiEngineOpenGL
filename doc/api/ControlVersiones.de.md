# API-Referenz — ControlVersiones

[Español](ControlVersiones.md) · [English](ControlVersiones.en.md) · [Português](ControlVersiones.pt.md) · [Русский](ControlVersiones.ru.md) · **Deutsch** · [日本語](ControlVersiones.ja.md)

Integration des Editors mit der Versionsverwaltung des Projekts über das `git` des Systems und die GitHub-CLI `gh`. `GitProyecto` führt die Operationen synchron und ohne Terminalinteraktion aus, und `ServicioGit` führt sie in einem Worker-Thread aus und stellt dem Editor Kopien des Zustands von Repository, Remote und Verlauf bereit.

Jede Datei von `FunshiEngineGL/src/` wird mit ihren Klassen, Structs, Unions und Enums aufgeführt; unter jedem Typ listet eine Tabelle alle seine Memberfunktionen. Funktionen, die zu keinem Typ gehören (frei, auf Namespace-Ebene oder dateiintern), stehen am Ende jeder Datei.

## [`ControlVersiones/GitProyecto.h`](../../FunshiEngineGL/src/ControlVersiones/GitProyecto.h)

### `struct ControlVersiones::EstadoGit`

Aus `git status` ermittelter Repository-Zustand des Projektordners: ob es ein Repository ist, ob es keine gespeicherten Versionen hat, der lokale Branch und der verfolgte Remote-Branch, um wie viele Versionen er dem Remote voraus und hinterher ist, und die Liste der geänderten, neuen oder gelöschten, nicht gespeicherten Dateien.

| Funktion | Beschreibung |
|---|---|
| `int cambios() const` | Gibt die Anzahl der Dateien mit ungespeicherten Änderungen in git zurück (Größe von `archivos`). |

### `enum ControlVersiones::TipoUrl`

Klassifizierung einer Remote-URL: `Invalida`, `Https` (http oder https ohne Anmeldedaten), `Ssh` (`ssh://` oder die Kurzform `usuario@anfitrion:ruta`) und `ConCredenciales` (http/https mit eingebettetem Benutzer und Passwort).

### `struct ControlVersiones::EntradaHistorial`

Ein Eintrag des git-Verlaufs: abgekürzter Hash, Name des Autors, Datum im Format ISO 8601 und Nachricht (Betreff).

### `struct ControlVersiones::ResultadoGit`

Ergebnis der Ausführung eines `git`- oder `gh`-Befehls: Exit-Code (-1, falls er nicht ausgeführt wurde) und die kombinierte Ausgabe des Prozesses.

| Funktion | Beschreibung |
|---|---|
| `bool ok() const` | Gibt `true` zurück, wenn der Exit-Code 0 ist. |

### `class ControlVersiones::GitProyecto`

Führt die Versionskontrolloperationen auf dem Ordner eines Projekts synchron aus und verwendet dabei die ausführbaren Dateien `git` und `gh` des Systems, ohne Anmeldedaten über das Terminal abzufragen. Ermöglicht das Abfragen von Zustand, Autor und Verlauf, das Initialisieren des Repositorys, das Speichern von Versionen, das Konfigurieren des Remotes `origin`, das Hochladen, das Holen per Fast-Forward und das Erstellen des Repositorys auf GitHub.

| Funktion | Beschreibung |
|---|---|
| `explicit GitProyecto(std::string carpeta,std::string git="git",std::string gh="gh")` | Erzeugt das Objekt für den angegebenen Projektordner und die zu verwendenden ausführbaren Dateien `git` und `gh` (standardmäßig `git` und `gh` aus dem `PATH`). |
| `bool gitDisponible() const` | Führt `git --version` aus und gibt `true` zurück, wenn es mit Code 0 endet. |
| `bool ghDisponible() const` | Führt `gh auth status` aus und gibt `true` zurück, wenn `gh` installiert ist und eine angemeldete Sitzung hat. |
| `const std::string & carpeta() const` | Gibt den Projektordner zurück, auf dem gearbeitet wird. |
| `ResultadoGit git(const std::vector<std::string> & args) const` | Führt `git -C <carpeta>` mit den angegebenen Argumenten aus und gibt den Code und die Ausgabe zurück. Blockiert, bis der Prozess beendet ist. |
| `EstadoGit estado() const` | Führt `git status --porcelain=v1 -b` aus und gibt den interpretierten `EstadoGit` zurück; schlägt der Befehl fehl, wird ein leerer Zustand (kein Repository) zurückgegeben. |
| `std::string raizRepositorio() const` | Gibt die Wurzel des Repositorys, das den Ordner enthält, gemäß `git rev-parse --show-toplevel` zurück oder eine leere Zeichenkette, wenn sich der Ordner nicht in einem Repository befindet. |
| `bool tieneAutor() const` | Gibt `true` zurück, wenn `user.name` und `user.email` für das Repository konfiguriert und nicht leer sind. |
| `ResultadoGit fijarAutor(const std::string & nombre,const std::string & correo) const` | Konfiguriert `user.name` und danach `user.email` im Repository. Gibt das Ergebnis des ersten fehlschlagenden Befehls oder das des letzten zurück. |
| `ResultadoGit iniciar(const std::string & mensaje) const` | Initialisiert das Repository, falls es nicht existiert, legt `main` als Anfangszweig fest, erstellt `.gitignore` und `.gitattributes`, falls sie fehlen, und speichert die erste Version mit `mensaje`. Gibt Code 2 zurück, wenn sich der Ordner in einem anderen Repository befindet, und 3, wenn die Dateien nicht geschrieben werden können. |
| `ResultadoGit guardarVersion(const std::string & mensaje) const` | Fügt alle Änderungen dem Index hinzu und erstellt, wenn Dateien geändert wurden, eine Version mit `mensaje` (oder einer Standardnachricht, wenn diese leer ist). Ohne Änderungen wird Code 0 mit leerer Ausgabe zurückgegeben. |
| `ResultadoGit conectarRemoto(const std::string & url) const` | Konfiguriert `origin` mit `url` und ersetzt es, falls es bereits existiert. Gibt Code 2 mit einer Meldung zurück, wenn die URL ungültig ist oder Anmeldedaten enthält. |
| `ResultadoGit subir() const` | Führt `git push -u origin <rama>` mit dem aktuellen Branch aus. Gibt Code 2 zurück, wenn kein Branch vorhanden ist oder HEAD losgelöst ist. |
| `ResultadoGit traer() const` | Führt `git pull --ff-only` aus: Integriert Änderungen nur per Fast-Forward und schlägt fehl, wenn die Branches divergiert sind. |
| `std::vector<EntradaHistorial> historial(int cantidad) const` | Gibt die letzten `cantidad` Einträge des Verlaufs zurück (20, wenn `cantidad` nicht positiv ist) oder eine leere Liste, wenn `git log` fehlschlägt. |
| `ResultadoGit crearEnGitHub(const std::string & nombre,bool privado) const` | Führt `gh repo create` aus, um das Repository `nombre` auf GitHub privat oder öffentlich zu erstellen, wobei der Ordner als Quelle verwendet, als `origin` registriert und der Inhalt hochgeladen wird. |
| `ResultadoGit correr(const std::string & programa,const std::vector<std::string> & args) const` | Führt `programa` mit `args` im Projektordner über `Proceso::ejecutar` aus, mit `GIT_TERMINAL_PROMPT=0` und `GH_PROMPT_DISABLED=1`, schreibt die Ausgabe in eine temporäre Datei, liest sie und löscht die Datei. Gibt den Exit-Code und die Ausgabe zurück. Blockiert bis zum Ende. |

### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `EstadoGit parsearEstado(const std::string & salida)` | Erstellt einen `EstadoGit` aus der Ausgabe von `git status --porcelain=v1 -b`: interpretiert die Zweig-Kopfzeile und fügt jeden Pfad mit gültigen Statuscodes hinzu, wobei bei Umbenennungen das Ziel verwendet und ignorierte Dateien ausgelassen werden. Zeilen mit anderem Format werden verworfen. |
| `TipoUrl clasificarUrl(const std::string & url)` | Klassifiziert `url` als `TipoUrl`. Gibt `Invalida` zurück, wenn sie leer ist, Leerzeichen enthält oder Host oder Pfad fehlen, und `ConCredenciales`, wenn eine http/https-URL ein `@` im Host enthält. |
| `std::vector<EntradaHistorial> parsearHistorial(const std::string & salida)` | Wandelt die Ausgabe von `git log --format=%h%x1f%an%x1f%aI%x1f%s` in eine Liste von `EntradaHistorial` um, wobei die Felder am Zeichen 0x1F getrennt und Zeilen verworfen werden, die nicht genau vier Felder haben. |
| `const char * contenidoGitignore()` | Gibt den Anfangsinhalt der `.gitignore` eines Projekts zurück, die die Diagnosen, den Papierkorb, `imgui.ini`, den Rückgängig-Verlauf und die Bilder von `Memory/` sowie die Dateien `*.tmp` ausschließt. |
| `const char * contenidoGitattributes()` | Gibt den Anfangsinhalt der `.gitattributes` eines Projekts zurück, die Szenendatenbanken, Bilder, Audio, Modelle und Schriftarten als binär markiert und für `.fnep`-Dateien das Zeilenende LF festlegt. |

## [`ControlVersiones/GitProyecto.cpp`](../../FunshiEngineGL/src/ControlVersiones/GitProyecto.cpp)

### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `std::string sinFinDeLinea(std::string s)` | Gibt die empfangene Zeichenkette ohne abschließende Zeilenumbrüche, Wagenrückläufe und Leerzeichen zurück. |
| `bool empiezaCon(const std::string & s,const char * prefijo)` | Gibt `true` zurück, wenn `s` mit dem angegebenen Präfix beginnt. |
| `int numeroTras(const std::string & s,const char * clave)` | Sucht `clave` innerhalb von `s` und gibt die aus den nachfolgenden Ziffern gebildete dezimale Ganzzahl zurück; gibt 0 zurück, wenn der Schlüssel nicht vorkommt oder ihm keine Ziffer folgt. |
| `void leerCabecera(const std::string & linea,EstadoGit & e)` | Interpretiert die Kopfzeile `## ...` von `git status --porcelain=v1 -b` und füllt in `e` den lokalen Zweig, den verfolgten Remote-Zweig, die Anzahl der Versionen voraus und zurück, den Indikator für ein Repository ohne Versionen und den Fall eines abgetrennten HEAD (Zweig `HEAD`). |
| `std::string archivoTemporal()` | Erzeugt einen eindeutigen Pfad im temporären Verzeichnis des Systems (oder im aktuellen Verzeichnis, falls dieses nicht ermittelt werden kann), um die Ausgabe eines Prozesses abzulegen, unter Verwendung eines statischen atomaren Zählers. |
| `std::string leerArchivo(const std::string & ruta)` | Liest die Datei aus `ruta` im Binärmodus und gibt ihren vollständigen Inhalt zurück; gibt eine leere Zeichenkette zurück, wenn sie nicht geöffnet werden kann. |
| `bool escribirSiFalta(const fs::path & ruta,const char * contenido)` | Erstellt die Datei unter `ruta` mit `contenido` nur, wenn sie noch nicht existiert. Gibt `true` zurück, wenn die Datei bereits existierte oder erfolgreich geschrieben wurde, und `false`, wenn das Schreiben fehlschlug. |

## [`ControlVersiones/ServicioGit.h`](../../FunshiEngineGL/src/ControlVersiones/ServicioGit.h)

### `struct ControlVersiones::InfoGit`

Momentaufnahme des Repositorys, die der Editor verwendet: Verfügbarkeit von `git` und `gh`, ob ein Autor konfiguriert ist, die URL von `origin`, der `EstadoGit` und die letzten Einträge des Verlaufs.

### `class ControlVersiones::ServicioGit`

Führt `GitProyecto`-Operationen nacheinander in einem Worker-Thread aus und stellt dem Editor-Thread durch einen mutex geschützte Kopien der letzten `InfoGit` und des letzten `ResultadoGit` bereit. Ein Zähler abgeschlossener Operationen ermöglicht das Erkennen neuer Ergebnisse.

| Funktion | Beschreibung |
|---|---|
| `ServicioGit() = default` | Standardkonstruktor: ohne Ordner, ohne Thread und ohne laufende Operation. |
| `~ServicioGit()` | Wartet auf das Ende des laufenden Worker-Threads, bevor der Dienst zerstört wird. |
| `ServicioGit(const ServicioGit &) = delete` | Gelöschter Kopierkonstruktor: `ServicioGit` kann nicht kopiert werden. |
| `ServicioGit & operator =(const ServicioGit &) = delete` | Gelöschter Kopierzuweisungsoperator: `ServicioGit` kann nicht kopiert werden. |
| `void fijarCarpeta(const std::string & carpeta)` | Wartet auf das Ende der laufenden Operation, ändert den Projektordner und setzt unter dem mutex die Informationen und das letzte Ergebnis zurück. |
| `const std::string & carpeta() const` | Gibt den konfigurierten Projektordner zurück. |
| `bool ocupado() const` | Gibt `true` zurück, solange im Worker-Thread eine Operation ausgeführt wird. |
| `bool pedir(std::function<ResultadoGit (const GitProyecto &)> operacion)` | Startet einen Thread, der `operacion` auf einem `GitProyecto` des Ordners ausführt (sofern sie nicht null ist), die `InfoGit` erneut liest und beides unter dem mutex veröffentlicht, wobei der Zähler der abgeschlossenen Operationen erhöht wird. Gibt `false` zurück, ohne etwas zu tun, wenn kein Ordner vorhanden ist oder bereits eine Operation läuft. |
| `bool refrescar()` | Fordert eine leere Operation an, die nur die Repository-Informationen erneut liest. Gibt `false` zurück, wenn kein Ordner vorhanden ist oder der Dienst beschäftigt ist. |
| `InfoGit info() const` | Gibt eine Kopie der zuletzt gelesenen `InfoGit` zurück, wobei der mutex gesperrt wird. |
| `ResultadoGit ultimoResultado() const` | Gibt eine Kopie des Ergebnisses des letzten Vorgangs zurück (Code -1 und leere Ausgabe, wenn keiner stattfand), wobei der Mutex gesperrt wird. |
| `unsigned terminadas() const` | Gibt die Anzahl der abgeschlossenen Vorgänge zurück; ihre Änderung zeigt an, dass neue Informationen vorliegen. |
| `void esperar()` | Führt `join` auf dem Worker-Thread aus, wenn er joinable ist, und blockiert bis zu dessen Ende. |
| `static InfoGit leerInfo(const GitProyecto & git)` | Erstellt eine `InfoGit` durch Abfrage der Verfügbarkeit von `git` und `gh`, des Status, des Autors, der URL von `origin` und der letzten 20 Verlaufseinträge; bricht vorher ab, wenn `git` nicht verfügbar oder der Ordner kein Repository ist, und lässt den Verlauf aus, wenn keine Versionen vorhanden sind. |
