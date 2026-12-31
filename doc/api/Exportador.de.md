# API-Referenz — Exportador

[Español](Exportador.md) · [English](Exportador.en.md) · [Português](Exportador.pt.md) · [Русский](Exportador.ru.md) · **Deutsch** · [日本語](Exportador.ja.md)

Export von Editorprojekten als eigenständige Spiele für Linux, Windows (nativ oder per Cross-Kompilierung mit MinGW) und Android. Erzeugt und kompiliert ein CMake- oder Gradle-Projekt mit der Runtime der Engine, ermittelt und vorkompiliert die Skripte des Projekts, kopiert Szenen, Assets und Abhängigkeiten, wendet Symbol und digitale Signatur an und schreibt das Manifest `JuegoExportado.json`, mit dem das Spiel startet.

Jede Datei von `FunshiEngineGL/src/` wird mit ihren Klassen, Structs, Unions und Enums aufgeführt; unter jedem Typ listet eine Tabelle alle seine Memberfunktionen. Funktionen, die zu keinem Typ gehören (frei, auf Namespace-Ebene oder dateiintern), stehen am Ende jeder Datei.

## [`Exportador/ConfigJuegoExportado.h`](../../FunshiEngineGL/src/Exportador/ConfigJuegoExportado.h)

### `struct ConfigJuegoExportado::Datos`

Inhalt des Manifests `JuegoExportado.json`, das die exportierte ausführbare Datei begleitet: Name des Projekts, ob es im Spielmodus startet, Dimension des Projekts (2D oder 3D), Kennung der anfänglich aktiven Kamera (-1 für automatische Auswahl) und optionaler Pfad des Symbols relativ zur ausführbaren Datei.

### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `inline std::string rutaPorDefecto(const std::string & dirEjecutable)` | Gibt den Pfad von `JuegoExportado.json` im angegebenen Ordner der ausführbaren Datei zurück, wobei das abschließende Trennzeichen ergänzt wird, falls es fehlt. |
| `inline bool leer(const std::string & ruta,Datos & datos)` | Liest das Manifest aus `ruta` in `datos`; fehlen `modoJuego`, `dimension` oder `camaraActivaId`, werden `true`, 3D und -1 verwendet. Gibt `false` zurück, wenn die Datei nicht existiert, kein gültiges JSON-Objekt ist oder keinen nicht leeren Projektnamen enthält. |
| `inline bool leer(const std::string & ruta,std::string & proyecto,bool & modoJuego)` | Liest das Manifest und gibt nur den Projektnamen und den Spielmodus in den Ausgabeparametern zurück. Gibt `false` in denselben Fällen zurück wie die Version, die `Datos` erhält. |
| `inline bool escribir(const std::string & ruta,const Datos & datos)` | Schreibt das Manifest als eingerücktes JSON nach `ruta` (Projekt, Spielmodus, Dimension, aktive Kamera und Symbol, falls vorhanden). Gibt `false` zurück, wenn das Projekt leer ist oder die Datei nicht geschrieben werden kann. |
| `inline bool escribir(const std::string & ruta,const std::string & proyecto,bool modoJuego)` | Schreibt ein Manifest mit dem angegebenen Projekt und Spielmodus und den übrigen Feldern auf Standardwerten. Gibt `false` zurück, wenn das Projekt leer ist oder nicht geschrieben werden kann. |

## [`Exportador/DescubrimientoScripts.h`](../../FunshiEngineGL/src/Exportador/DescubrimientoScripts.h)

### `struct ScriptDescubierto`

Für den Export entdecktes Projektskript: absoluter und relativer Pfad des Quelltexts, Klasse, Sprache (`cpp`, `java`, `kotlin` oder `rust`) und Name des CMake-Targets, mit dem es kompiliert wird.

### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `std::string nombreTargetSeguro(const std::string & rutaRelativa,const std::string & clase)` | Erzeugt einen gültigen und deterministischen CMake-Target-Namen für das Paar (relativer Pfad, Klasse): `funshi_script_`, gefolgt vom hexadezimalen FNV-1a-Hash des normalisierten Pfads und der Klasse sowie vom bereinigten Dateinamen. |
| `void extraerReferenciasBinarias(const std::string & rutaArchivo,std::vector<std::pair<std::string,std::string>> & salida)` | Liest eine binäre Szenendatei (`.db`) oder ein Prefab und fügt `salida` die Paare (relativer Pfad, Klasse) jeder gefundenen Script-Komponente hinzu, indem die binäre Skriptmarkierung gesucht und Version, Längen, druckbare Zeichen und unterstützte Erweiterung geprüft werden. Ist schreibgeschützt und tut nichts, wenn sich die Datei nicht öffnen lässt oder zu klein ist. |
| `std::vector<ScriptDescubierto> descubrirEnProyecto(const std::string & dirSrcProyecto,const std::string & dirBinariosEscenas)` | Ermittelt die Skripte des Projekts, indem die Referenzen der binären Szenen und Prefabs mit den Quelltexten unter `Scripts/` (und den in anderen Ordnern von `src` referenzierten) kombiniert werden. Gibt einen deterministischen Eintrag pro Paar (Pfad, Klasse) zurück, wobei der Dateiname als Klasse verwendet wird, wenn keine Komponente darauf verweist; gibt eine leere Liste zurück, wenn der Projektordner nicht existiert. |
| `std::string generarBloqueCMakeScriptsCpp(const std::vector<ScriptDescubierto> & scripts,const std::string & engineSrcNorm,const std::string & dirSrcProyectoNorm,bool objetivoWindows)` | Erzeugt den CMake-Block, der jedes gefundene C++-Skript als `MODULE`-Bibliothek in `scripts_bin_cpp/` kompiliert, mit C++17, den Include-Pfaden der Engine und des Projekts, der Definition `FUNSHI_NOMBRE_CLASE` und einem Sammel-Target `funshi_scripts_export`. Gibt eine leere Zeichenkette zurück, wenn keine C++-Skripte vorhanden sind. |

## [`Exportador/DescubrimientoScripts.cpp`](../../FunshiEngineGL/src/Exportador/DescubrimientoScripts.cpp)

### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `std::string aMinusculas(std::string s)` | Gibt eine Kopie von `s` zurück, in der jedes ASCII-Zeichen in Kleinbuchstaben umgewandelt ist. |
| `std::string lenguajePorExtension(const std::string & ext)` | Gibt die Sprache des Skripts gemäß seiner Erweiterung ohne Berücksichtigung der Groß-/Kleinschreibung zurück: `"cpp"` für `.cpp`, `.cc` und `.cxx`, `"java"`, `"kotlin"` für `.kt`, `"rust"` für `.rs` oder eine leere Zeichenkette, wenn es kein unterstütztes Skript ist. |
| `std::string sanitizarIdentificador(const std::string & texto)` | Wandelt einen Text in einen gültigen Bezeichner um, indem jedes nicht alphanumerische Zeichen außer `_` durch `_` ersetzt wird, und stellt `_` voran, wenn er leer bleibt oder mit einer Ziffer beginnt. |
| `std::string escaparCMake(std::string ruta)` | Bereitet einen Pfad für die Ausgabe in Anführungszeichen in CMake vor: wandelt Backslashes in normale Schrägstriche um und maskiert `"` und `$` mit einem Backslash. |
| `std::uint32_t fnv1a32(const std::string & texto)` | Berechnet den 32-Bit-FNV-1a-Hash des Texts. |
| `bool esCadenaImprimible(const char * datos,std::size_t len)` | Gibt an, ob die `len` Bytes von `datos` druckbare Zeichen sind (ohne Steuerzeichen und ohne DEL). |
| `template<typename T> bool leerValor(const std::vector<char> & buf,std::size_t & pos,T & out)` | Kopiert `sizeof(T)` Bytes des Buffers ab `pos` nach `out` und erhöht `pos`. Gibt `false` zurück, wenn nicht genügend Bytes übrig sind. |
| `void escanearArbolBinarios(const fs::path & raiz,const std::string & extensionEsperada,std::vector<std::pair<std::string,std::string>> & refs)` | Durchläuft `raiz` rekursiv und fügt für jede reguläre Datei mit der erwarteten Erweiterung die mit `extraerReferenciasBinarias` gefundenen Skriptreferenzen (Pfad, Klasse) zu `refs` hinzu; tut nichts, wenn `raiz` kein Verzeichnis ist. |

## [`Exportador/EstadoExportacion.h`](../../FunshiEngineGL/src/Exportador/EstadoExportacion.h)

### `class EstadoExportacion`

Zustand des Exportdialogs, der die Phasen Konfiguration, laufender Export und Ergebnis durchläuft. Speichert den Fortschritt, die aktuelle Etappe, die letzte Zeile des Protokolls oder die abschließende Meldung und das Ergebnis (noch kein Ergebnis, Erfolg oder Fehler), damit die Oberfläche sie anzeigt.

| Funktion | Beschreibung |
|---|---|
| `void iniciar()` | Startet einen Export: wechselt in die Phase `Exportando`, setzt das Ergebnis auf den Anfangswert ohne Ergebnis zurück, setzt den Fortschritt auf 0, die Etappe auf "Iniciando..." und löscht die Meldung. |
| `void registrarProgreso(float progreso,const std::string & etapa)` | Registriert den Fortschritt (0 bis 1) und, falls nicht leer, die laufende Phase. |
| `void registrarLog(const std::string & mensaje)` | Speichert die Logzeile des Exporters als sichtbare Meldung und ersetzt die vorherige. |
| `void finalizar(bool exito,const std::string & mensaje)` | Wechselt mit Erfolg oder Fehler in die Phase `Resultado`: bei Erfolg wird der Fortschritt auf 1 und die Etappe auf „Completado“ gesetzt, bei Fehler die Etappe auf „Error“, und die Meldung wird gespeichert, wenn sie nicht leer ist. |
| `void reiniciar()` | Kehrt zur Konfigurationsphase zurück und verwirft Fortschritt, Phase, Meldung und Ergebnis. |
| `Fase fase() const` | Gibt die aktuelle Phase zurück. |
| `Resultado resultado() const` | Gibt das Ergebnis des Exports zurück. |
| `bool exportando() const` | Gibt an, ob der Export läuft. |
| `bool terminado() const` | Gibt an, ob der Export abgeschlossen ist und sich in der Ergebnisphase befindet. |
| `bool hayMensaje() const` | Gibt an, ob eine Meldung zur Anzeige vorhanden ist. |
| `const std::string & mensaje() const` | Gibt die aktuelle Meldung zurück: die letzte Zeile des Protokolls oder die abschließende Meldung. |
| `float progreso() const` | Gibt den Fortschritt des Exports zwischen 0 und 1 zurück. |
| `const std::string & etapa() const` | Gibt den Text der laufenden Etappe zurück. |

### `enum EstadoExportacion::Fase`

Phase des Exportdialogs: `Configuracion` (Formular), `Exportando` (läuft) und `Resultado` (abgeschlossen, mit ihrer abschließenden Meldung).

### `enum EstadoExportacion::Resultado`

Ergebnis eines Exports: `Exito`, `Error` oder der Anfangswert, der angibt, dass noch kein Ergebnis vorliegt.

## [`Exportador/ExportadorAndroid.h`](../../FunshiEngineGL/src/Exportador/ExportadorAndroid.h)

### `struct ConfigAndroidExportacion`

Optionen für den Export nach Android: Paketname, Versionscode und -name, minimales und Ziel-SDK, ABIs, Ausrichtung, Debug- oder Release-Build, APK oder AAB, optionale Bereitstellung auf einem Gerät per adb, Erzeugung nur des Gradle-Projekts, Launcher-Symbol und Signierung mit Keystore.

### `struct EntornoAndroid`

Erkannte Pfade der Android-Build-Umgebung: Stammverzeichnis des SDK, Stammverzeichnis des NDK und ausführbare Gradle-Datei.

| Funktion | Beschreibung |
|---|---|
| `bool tieneSdk() const` | Gibt an, ob ein Android-SDK erkannt wurde. |
| `bool tieneNdk() const` | Gibt an, ob ein Android-NDK erkannt wurde. |
| `bool tieneGradle() const` | Gibt an, ob eine ausführbare Gradle-Datei erkannt wurde. |
| `bool listoParaCompilarApk() const` | Gibt an, ob SDK, NDK und Gradle verfügbar sind, die zum lokalen Kompilieren der APK erforderlich sind. |

### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `EntornoAndroid detectarEntorno()` | Ermittelt die Android-Umgebung, indem das SDK in `Toolchains/android` der Engine, in `ANDROID_SDK_ROOT` oder `ANDROID_HOME` und im Benutzerordner `Android/Sdk` gesucht wird; das NDK innerhalb des SDK oder in `ANDROID_NDK_HOME` oder `ANDROID_NDK_ROOT`; und Gradle in `Toolchains/gradle` oder im `PATH`. Gibt die gefundenen Pfade zurück, leer, wenn sie fehlen. |
| `bool validarPackageName(const std::string & pkg)` | Validiert, dass der Paketname mindestens zwei durch Punkte getrennte Segmente hat und jedes ein gültiger Java-Bezeichner ist (beginnt mit einem Buchstaben oder `_` und enthält nur alphanumerische Zeichen oder `_`). |
| `std::string buscarApkGenerado(const std::string & directorioSalida,bool preferirDebug=true)` | Sucht die erzeugte `.apk` in `app/build/outputs/apk` des Gradle-Projekts, wobei zuerst je nach `preferirDebug` die Debug- oder Release-Pfade und anschließend jede `.apk` im Ordner geprüft werden. Gibt ihren Pfad zurück oder eine leere Zeichenkette. |
| `bool generarProyectoGradle(const std::string & nombreProyecto,const std::string & nombreApp,const std::string & directorioSalida,const std::string & raizEngine,const ConfigAndroidExportacion & cfg,const std::function<void (const std::string &)> & logFn,std::string & errorOut)` | Erzeugt in `directorioSalida` ein vollständiges Android-Projekt: Gradle-Dateien, Eigenschaften, optionale Signatur und Symbol, `AndroidManifest.xml`, `MainActivity.kt` mit `GameActivity` und WebView-Brücke, die `CMakeLists.txt` des NDK, und kopiert Szenen, Eingabe- und Leistungskonfiguration, Assets, Skripte, das Manifest des Spiels und einen Asset-Index. Gibt `false` mit dem Grund in `errorOut` zurück, wenn das Paket ungültig ist oder die Dateien nicht erstellt werden können. |
| `bool exportar(const std::string & nombreProyecto,const std::string & nombreApp,const std::string & directorioSalida,const std::string & raizEngine,const ConfigAndroidExportacion & cfg,const std::string & rutaLog,const std::function<void (const std::string &)> & logFn,const std::function<void (float,const std::string &)> & progresoFn,std::string & errorOut)` | Exportiert für Android: erzeugt das Gradle-Projekt und führt, wenn nicht nur das Projekt angefordert wurde und die Umgebung SDK, NDK und Gradle hat, den entsprechenden Gradle-Task aus (`assembleDebug`, `assembleRelease` oder `bundleRelease`) und installiert und öffnet optional das APK auf einem Gerät. Meldet den Fortschritt über die Callbacks und gibt `false` mit dem Grund in `errorOut` zurück, wenn ein Schritt fehlschlägt. |

## [`Exportador/ExportadorAndroid.cpp`](../../FunshiEngineGL/src/Exportador/ExportadorAndroid.cpp)

### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `std::string escaparRutaCMake(const std::string & ruta)` | Gibt den Pfad mit durch normale Schrägstriche ersetzten Backslashes zur Verwendung in CMake zurück. |
| `bool escribirArchivo(const fs::path & ruta,const std::string & contenido)` | Schreibt `contenido` im Binärmodus nach `ruta` und erstellt die Elternordner. Gibt `true` zurück, wenn das Schreiben erfolgreich war. |
| `std::string rutaPaqueteJava(const std::string & pkg)` | Wandelt einen Java-Paketnamen (`com.ejemplo.juego`) in seinen Ordnerpfad um, indem die Punkte durch `/` ersetzt werden. |
| `std::string buscarNdkEnSdk(const fs::path & sdk)` | Sucht innerhalb von `<sdk>/ndk` die installierten NDK-Versionen und gibt den Pfad der in alphabetischer Reihenfolge letzten zurück oder eine leere Zeichenkette, wenn keine vorhanden ist. |
| `std::string buscarGradleEnPath()` | Sucht die ausführbare Gradle-Datei in den Ordnern der Variable `PATH` (`gradle.bat`, `gradle.cmd` oder `gradle.exe` unter Windows und `gradle` auf anderen Systemen) und gibt ihren Pfad zurück oder eine leere Zeichenkette. |
| `std::string buscarGradleEnDir(const fs::path & raiz)` | Sucht die ausführbare Gradle-Datei in `<raiz>/bin` oder, falls sie dort nicht ist, im `bin` des in alphabetischer Reihenfolge neuesten Unterordners. Gibt ihren Pfad oder eine leere Zeichenkette zurück. |
| `std::string buscarJdkEnDir(const fs::path & raiz)` | Gibt den Ordner eines JDK zurück (den, der `bin/javac` enthält), der `raiz` oder einer ihrer direkten Unterordner ist, oder eine leere Zeichenkette, wenn er nicht gefunden wird. |
| `std::string buscarJdkCompatibleGradle()` | Sucht ein mit Gradle kompatibles JDK: zuerst das von der Engine in `Toolchains/jdk` verwaltete und außerhalb von Windows die üblichen Systempfade von JDK 17 und 21. Gibt den Ordner des JDK oder eine leere Zeichenkette zurück. |
| `std::string orientacionManifest(const std::string & orientacion)` | Übersetzt die konfigurierte Ausrichtung in den Wert von `screenOrientation` des Android-Manifests: `"portrait"`, `"fullSensor"` für `"sensor"` und `"sensorLandscape"` in allen anderen Fällen. |

## [`Exportador/ExportarEscenas.h`](../../FunshiEngineGL/src/Exportador/ExportarEscenas.h)

### `struct ExportarEscenas::Resultado`

Ergebnis des Kopierens der Szenen in einen Export: Anzahl der kopierten Szenen und aktive Kamera der Anfangsszene (-1, falls nicht bekannt).

### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `bool copiar(const std::string & nombreProyecto,const std::string & carpetaScenes,const std::function<void (const std::string &)> & log,Resultado & out,std::string & error)` | Kopiert jede gespeicherte Szene des Projekts nach `<carpetaScenes>/<id>/` (`Scene.db` und den Ordner `SceneDir`) und schreibt den exportierten Szenenindex mit ihren aktiven Kameras. Überspringt ungespeicherte Szenen mit einer Warnung; gibt `false` mit dem Grund in `error` zurück, wenn die Startszene keine Dateien hat oder ein Kopier- oder Schreibvorgang fehlschlägt. |

## [`Exportador/ExportarEscenas.cpp`](../../FunshiEngineGL/src/Exportador/ExportarEscenas.cpp)

### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `std::map<std::string,int> camarasDelProyecto(const std::string & nombreProyecto)` | Gibt anhand der gespeicherten Projektkonfiguration die aktive Kamera jeder Szene nach Kennung zurück, wobei für die geöffnete Szene deren Felder verwendet werden. |

## [`Exportador/GameExporter.h`](../../FunshiEngineGL/src/Exportador/GameExporter.h)

### `class GameExporter`

Exporter für eigenständige Spiele: erzeugt je nach Plattform ein CMake-Projekt (mit persistentem Cache), kompiliert die Engine-Runtime, das Spiel und seine C++-Skripte und packt ausführbare Datei, Assets, Szenen, Abhängigkeiten, Symbol, Signatur und Manifest in den Ausgabeordner; für Android delegiert er an `ExportadorAndroid`. Wird im Thread-Pool der Engine oder in einem eigenen Thread ausgeführt und meldet sich über Callbacks.

| Funktion | Beschreibung |
|---|---|
| `static std::vector<Plataforma> plataformasDisponibles()` | Gibt die Plattformen zurück, für die vom aktuellen System aus exportiert werden kann: Windows und Android unter Windows; Linux, Windows (Cross-Kompilierung mit MinGW) und Android auf den übrigen Systemen. |
| `static const char * etiquetaPlataforma(Plataforma plataforma)` | Gibt die Plattformbezeichnung für das Dialogmenü zurück, lokalisiert für Linux und Windows je nach Hostsystem. |
| `explicit GameExporter(const Config & cfg)` | Konstruktor: kopiert die Konfiguration und ergänzt den Projektnamen anhand seines Pfads oder den Pfad anhand des Namens, falls eines von beiden fehlt. |
| `~GameExporter()` | Destruktor: wartet auf das Ende des laufenden Exports, entweder durch Verbinden seines eigenen Threads oder durch Warten mit der Bedingungsvariablen, wenn er im Thread-Pool läuft. |
| `void iniciar()` | Startet den Export im Hintergrund, ohne den Editor zu blockieren: wartet auf das Ende eines vorherigen Exports, setzt den Zustand zurück und stellt `runExportacion` in den Thread-Pool, sofern konfiguriert (und beendet mit einem Fehler, wenn er sie nicht annimmt), oder führt ihn in einem eigenen Thread aus. |
| `bool haTerminado() const` | Gibt an, ob der Export abgeschlossen ist; wird verwendet, um den Status aus dem Editor abzufragen. |
| `std::string mensajeFinal() const` | Gibt die abschließende Meldung des Exports zurück, leer, solange er nicht beendet ist; sperrt den Zustands-mutex. |
| `void setMotorHilos(MotorHilos * motor)` | Weist den Thread-Pool der Engine zu, in dem der Export ausgeführt wird; ohne Pool wird ein eigener Thread verwendet. |
| `static std::vector<std::string> directoriosDeDependencias(const std::string & buildDir,bool windows)` | Gibt die Ordner zurück, in denen die DLLs des Spiels gesucht werden: den des Compilers, mit dem die Engine kompiliert wurde, die des `PATH`, die des Build-Verzeichnisses und übliche Linux-Bibliotheken. |
| `static bool esDllDelSistema(const std::string & dll)` | Gibt an, ob die DLL zu Windows gehört (Liste der Systembibliotheken, `opengl32.dll`, `dbghelp.dll` und `api-ms-win-*`-Sätze) und daher nicht kopiert wird; vergleicht ohne Unterscheidung der Groß- und Kleinschreibung. |
| `static std::string buscarDependencia(const std::vector<std::string> & directorios,const std::string & dll)` | Gibt den ersten Pfad der angegebenen Ordner zurück, in dem die DLL existiert, oder eine leere Zeichenkette, wenn sie nicht gefunden wird. |
| `static std::vector<std::pair<std::string,std::string>> cierreDeDependencias(const std::string & rutaEjecutable,const BuscadorDll & buscador)` | Berechnet die Abhängigkeitshülle der ausführbaren Datei: liest ihre PE-Importe und rekursiv die jeder gefundenen DLL, wobei System-DLLs und Wiederholungen ausgelassen werden. Gibt Paare (Name der DLL, Quellpfad) zurück, mit leerem Pfad, wenn sie nicht gefunden wurde. |
| `static std::string rutaLogExportacion()` | Reserviert den Pfad der Trace-Datei dieses Exports (`Exportacion_<fechaUTC>.log`, mit numerischem Suffix, falls bereits vorhanden) im Log-Ordner der Engine, erstellt sie leer und gibt den Pfad zurück. Gibt eine leere Zeichenkette zurück, wenn kein Ordner erstellt werden kann. |
| `static std::string directorioBuildTemporal()` | Erstellt ein eindeutiges Kompilierungsverzeichnis `funshi_export_<fechaUTC>_<n>` im temporären Ordner des Systems und gibt es zurück, wobei es durch eine atomare Erstellung reserviert wird. |
| `void runExportacion()` | Führt `runExportacionInterna` aus, fängt dabei jede Ausnahme ab und schließt, falls eine auftritt, den Export mit einer Fehlermeldung ab. |
| `void runExportacionInterna()` | Führt den Export durch: Erstellt den Trace, validiert Symbol und Signatur und delegiert für Android an `ExportadorAndroid::exportar`; für den Desktop werden die Skripte ermittelt, der Build-Cache vorbereitet, das CMake-Projekt generiert, Runtime und Spiel kompiliert, Assets und Abhängigkeiten kopiert und die Distribution gepackt, wobei der Fortschritt gemeldet und `finalizar` mit dem Ergebnis aufgerufen wird. |
| `bool generarProyectoCMake(const std::string & buildDir)` | Schreibt in `buildDir` die `CMakeLists.txt` des Spiels (nur wenn sie sich geändert hat) aus einer Vorlage mit der Engine-Runtime in Release, den Optionen für Java, Weboberfläche und CEF, der ausführbaren Datei mit ihrem Symbol und den C++-Skripten sowie die MinGW-Toolchain-Datei beim Cross-Kompilieren für Windows. Gibt `false` zurück, wenn das Engine-Stammverzeichnis nicht gefunden wird oder nicht geschrieben werden kann. |
| `bool compilarEngineRuntime(const std::string & buildDir)` | Konfiguriert das Projekt mit CMake (mit Ninja und ccache, falls verfügbar und der Cache neu ist, sowie mit der MinGW-Toolchain beim Cross-Kompilieren) und kompiliert das Target `funshi_engine`, wobei die Ausgabe an das Trace gesendet wird. Gibt `true` zurück, wenn beide Prozesse erfolgreich enden. |
| `bool compilarJuego(const std::string & buildDir)` | Kompiliert das Target der ausführbaren Spieldatei und, falls C++-Skripte vorhanden sind, das Target `funshi_scripts_export`, parallel und mit der Ausgabe im Trace. Gibt `false` zurück, wenn die Kompilierung fehlschlägt. |
| `bool copiarAssetsYDependencias(const std::string & buildDir)` | Kopiert das für das Spiel Notwendige in den Ausgabeordner: Szenen, `InputActions.json`, `Rendimiento.json`, die Projekt-Assets inkrementell, die Schriftart für den Canvas-Text mit ihrer Lizenz, die Laufzeitabhängigkeiten und, falls Kotlin-Skripte verwendet werden, die Kotlin-Standardbibliothek. Gibt `false` zurück, wenn das Kopieren der Szenen oder Assets fehlschlägt. |
| `bool copiarDependenciasRuntime(const std::string & buildDir)` | Kopiert die vom Spiel benötigten Bibliotheken: unter Windows die Abhängigkeitshülle der ausführbaren Datei und der C++-Skripte neben die `.exe`, unter Linux einen festen Satz von `.so` nach `lib/`. Meldet im Trace diejenigen, die nicht gefunden oder nicht kopiert werden können, und gibt `true` zurück. |
| `bool empaquetarScriptsPrecompilados(const std::string & buildDir)` | Kopiert die Binärdateien der vorkompilierten C++-Skripte nach `scripts_bin/cpp/` der Ausgabe und schreibt das Manifest der vorkompilierten Skripte mit ihrer Runtime-Version und Plattform. Gibt `false` zurück, wenn eine Binärdatei fehlt oder ein Kopier- oder Schreibvorgang fehlschlägt. |
| `bool empaquetarDistribucion(const std::string & buildDir)` | Kopiert die ausführbare Datei in den Ausgabeordner (unter Linux mit `strip` von Symbolen befreit), packt die vorkompilierten Skripte, kopiert das Symbol und erzeugt unter Linux den Starter `.desktop`, signiert die ausführbare Datei, falls aktiviert, und schreibt `JuegoExportado.json` mit der Dimension und der Kamera der Startszene. Gibt `false` zurück, wenn ein Pflichtschritt fehlschlägt. |
| `std::string obtenerExtensionEjecutable() const` | Gibt den Dateinamen der ausführbaren Spieldatei zurück, mit `.exe`, wenn die Plattform Windows ist. |
| `void log(const std::string & msg)` | Protokolliert eine Meldung des Exports: sendet sie an den Callback `onLog`, gibt sie auf der Standardausgabe aus und fügt sie der Trace-Datei hinzu, falls vorhanden. |
| `void progreso(float p,const std::string & etapa)` | Meldet den Fortschritt und die aktuelle Etappe an den Callback `onProgreso`, sofern vorhanden. |
| `void finalizar(bool ok,const std::string & msg)` | Beendet den Export: speichert den Erfolg und die Abschlussmeldung (mit dem Pfad des Traces), markiert den Export als beendet, ruft `onFinalizado` auf, markiert den Export als nicht laufend und benachrichtigt die an der Bedingungsvariable Wartenden. |

### `enum GameExporter::Plataforma`

Zielplattform des Exports: `Linux`, `Windows` oder `Android`.

### `struct GameExporter::Config`

Konfiguration eines Exports: Pfad und Name des Projekts, Name der ausführbaren Datei und des exportierten Ordners, Plattform, Ausgabeverzeichnis, Symbol, Signatur, Android-Optionen und die Callbacks für Protokoll, Fortschritt und Abschluss.

## [`Exportador/GameExporter.cpp`](../../FunshiEngineGL/src/Exportador/GameExporter.cpp)

### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `bool hostEsWindows()` | Gibt an, ob die Engine für Windows kompiliert wurde, das Hostsystem, auf dem sie ausgeführt wird. |
| `std::string raizDelEngine()` | Gibt die Wurzel der Engine-Quellen für das Exportprojekt zurück: die beim Kompilieren definierte (`FUNSHI_ENGINE_SOURCE_DIR`), wenn sie `CMakeLists.txt` enthält, oder andernfalls die, die `RaizEngine::buscar` beim Aufsteigen vom Ordner der ausführbaren Datei findet, mit normalen Schrägstrichen. |
| `bool proyectoUsaInterfazHtml(const std::string & nombreProyecto)` | Gibt an, ob der Ordner `src` des Projekts eine `.html`- oder `.htm`-Datei enthält, also ob das Spiel HTML-Oberflächen verwendet. |
| `void copiarRuntimeCef(const std::string & salida)` | Kopiert die neben der ausführbaren Editor-Datei vorhandenen CEF-Laufzeitdateien (Bibliotheken, Daten und Ressourcenpakete) sowie den Ordner `locales` in den Ausgabeordner. |
| `bool copiarArchivoIncremental(const fs::path & src,const fs::path & dst,std::error_code & ec)` | Kopiert `src` nur dann nach `dst`, wenn das Ziel nicht existiert oder sich in Größe oder Änderungsdatum unterscheidet, wobei die Ordner erstellt und das ursprüngliche Datum beibehalten werden. Gibt `false` zurück, wenn das Kopieren fehlschlägt. |
| `bool esNombreExcluidoExport(const std::string & nombre,bool omitirScriptsDir)` | Gibt an, ob eine Datei oder ein Ordner vom Export ausgeschlossen werden soll: leere Namen, `.git`, `.svn`, `.DS_Store`, Simulationsordner, `.tmp`- und `.bak`-Dateien sowie `Scripts`, wenn `omitirScriptsDir` `true` ist. |
| `bool copiarArbolIncremental(const fs::path & raizSrc,const fs::path & raizDst,bool omitirScriptsDir,std::string & errorOut)` | Kopiert den Baum `raizSrc` inkrementell nach `raizDst` und lässt die ausgeschlossenen Namen aus (den Ordner `Scripts` nur auf der ersten Ebene, falls angefordert). Gibt `true` zurück, wenn keine Quelle vorhanden ist oder alle Dateien kopiert wurden, und `false` mit dem Grund in `errorOut`, wenn ein Kopiervorgang fehlschlägt. |
| `bool escribirSiCambio(const fs::path & ruta,const std::string & contenido)` | Schreibt `contenido` nur dann nach `ruta`, wenn die Datei nicht existiert oder ihr Inhalt abweicht, um ihr Änderungsdatum nicht zu verändern. Gibt `false` zurück, wenn nicht geschrieben werden kann. |
| `bool existeHerramientaEnPath(const char * nombre)` | Gibt an, ob eine ausführbare Datei mit diesem Namen (oder unter Windows mit `.exe`) in einem Ordner des `PATH` existiert. |
| `std::string flagParalelismoBuild()` | Gibt die Option `-j<n>` zurück, um parallel mit so vielen Jobs wie Hardware-Threads zu kompilieren (mindestens 1). |
| `std::string directorioBuildPersistente(GameExporter::Plataforma plataforma,bool usaHtml,bool habilitarCef,bool usaJava)` | Gibt den persistenten Kompilierungs-Cache-Ordner innerhalb von `CacheExportacion` zurück, dessen Name die Plattform und die Verwendung von Weboberflächen, CEF und Java kombiniert. |
| `void reemplazarTodo(std::string & texto,const std::string & busqueda,const std::string & reemplazo)` | Ersetzt in `texto` alle Vorkommen von `busqueda` durch `reemplazo`; bewirkt nichts, wenn `busqueda` leer ist. |

## [`Exportador/IconoYFirmaExportacion.h`](../../FunshiEngineGL/src/Exportador/IconoYFirmaExportacion.h)

### `struct ConfigIconoExportacion`

Konfiguration des Symbols des exportierten Spiels: Pfad zu einem Bild `.png`, `.ico`, `.jpg` oder `.bmp` (leer, um kein Symbol zu verwenden). Unter Windows wird es in die `.exe` eingebettet, unter Linux mit einem Starter `.desktop` neben die Binärdatei kopiert und unter Android in den Ressourcen `mipmap` installiert.

### `struct ConfigFirmaExportacion`

Konfiguration der digitalen Signatur des exportierten Spiels: unter Windows PKCS#12-Zertifikat mit Passwort und Zeitstempelserver für Authenticode, unter Linux GPG-Schlüssel für die separate Signatur und unter Android Keystore mit Passwörtern und Alias für die Release-Signatur.

### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `bool validarIcono(const ConfigIconoExportacion & icono,bool esAndroid,std::string & errorOut)` | Validiert das Symbol: Ein leerer Pfad ist gültig; andernfalls muss die Datei existieren und unter Android eine lesbare PNG oder auf dem Desktop eine gültige `.ico` oder ein lesbares Bild sein. Gibt `false` mit dem Grund in `errorOut` zurück, wenn dies nicht erfüllt ist. |
| `bool validarFirma(bool esWindows,bool esAndroid,const ConfigFirmaExportacion & firma,std::string & errorOut)` | Validiert die Signaturkonfiguration, falls aktiviert: Unter Android werden ein existierender Keystore und ein Alias verlangt, unter Windows ein existierendes Zertifikat und unter Linux nichts. Gibt `false` mit dem Grund in `errorOut` zurück, wenn etwas fehlt. |
| `bool esArchivoIcoValido(const std::string & ruta)` | Gibt an, ob die Datei mit einem gültigen Windows-Icon-Header beginnt (reserviert 0, Typ 1 und mindestens ein Bild). |
| `bool generarArchivoIco(const std::string & rutaOrigen,const std::string & rutaDestinoIco,std::string & errorOut)` | Erzeugt aus einem Bild eine 32-Bit-BGRA-`.ico` für Windows, wobei es so skaliert wird, dass es 256 × 256 nicht überschreitet, oder kopiert die Datei, wenn sie bereits eine gültige `.ico` ist. Gibt `false` mit dem Grund in `errorOut` zurück, wenn das Bild nicht existiert, nicht geladen werden kann oder das Ergebnis nicht geschrieben werden kann. |
| `bool generarArchivoRcIcono(const std::string & nombreArchivoIco,const std::string & rutaRcDestino,std::string & errorOut)` | Schreibt das Windows-Ressourcenskript (`.rc`), das das angegebene Symbol mit der ausführbaren Datei verknüpft. Gibt `false` mit dem Grund in `errorOut` zurück, wenn die Datei nicht erstellt werden kann. |
| `bool escribirLanzadorLinuxDesktop(const std::string & directorioSalida,const std::string & nombreApp,const std::string & nombreEjecutable,const std::string & nombreArchivoIcono,std::string & errorOut)` | Schreibt in den Ausgabeordner einen Starter `<ejecutable>.desktop` mit dem Anwendungsnamen, den absoluten Pfaden der Binärdatei, dem Arbeitsordner und dem Symbol und setzt Ausführungsrechte. Gibt `false` mit dem Grund in `errorOut` zurück, wenn er nicht geschrieben werden kann. |
| `bool instalarIconoAndroid(const std::string & rutaIconoPng,const std::string & directorioRes,std::string & errorOut)` | Kopiert das PNG-Symbol als `ic_launcher.png` und `ic_launcher_round.png` in jeden Dichteordner `mipmap-*` innerhalb von `directorioRes`. Gibt `false` mit dem Grund in `errorOut` zurück, wenn das Symbol nicht existiert oder ein Kopiervorgang fehlschlägt. |
| `bool firmarEjecutableWindows(const std::string & rutaExe,const ConfigFirmaExportacion & firma,const std::string & rutaLog,std::string & errorOut)` | Signiert eine ausführbare Windows-Datei mit Authenticode, unter Verwendung von `signtool` unter Windows oder `osslsigncode` auf anderen Systemen (über eine temporäre Datei, die anschließend das Original ersetzt), mit dem konfigurierten Zertifikat, Passwort und Zeitstempel. Gibt `false` mit dem Grund in `errorOut` zurück, wenn die Signatur ungültig ist, das Werkzeug fehlt oder der Prozess fehlschlägt. |
| `bool firmarEjecutableLinux(const std::string & rutaExe,const ConfigFirmaExportacion & firma,const std::string & rutaLog,std::string & errorOut)` | Signiert eine ausführbare Linux-Datei, indem `<exe>.sha256` mit ihrem SHA-256-Digest und `<exe>.asc` mit einer separaten GPG-Signatur geschrieben wird, unter Verwendung des konfigurierten oder des Standardschlüssels. Gibt `false` mit dem Grund in `errorOut` zurück, wenn die ausführbare Datei oder `gpg` fehlt oder ein Schritt fehlschlägt. |
| `bool calcularSha256Archivo(const std::string & rutaArchivo,std::string & hexOut,std::string & errorOut)` | Berechnet den SHA-256 der Datei, indem sie in Blöcken von 8 KiB gelesen wird, und gibt ihn in `hexOut` hexadezimal in Kleinbuchstaben zurück. Gibt `false` mit dem Grund in `errorOut` zurück, wenn die Datei nicht geöffnet werden kann. |

## [`Exportador/IconoYFirmaExportacion.cpp`](../../FunshiEngineGL/src/Exportador/IconoYFirmaExportacion.cpp)

### `class IconoYFirmaExportacion::(anonym)::Sha256`

Implementierung von SHA-256 (FIPS 180-4), die Daten in Blöcken von 64 Bytes verarbeitet und den Digest hexadezimal erzeugt; wird verwendet, um `.sha256`-Dateien ohne externe Werkzeuge zu erzeugen.

| Funktion | Beschreibung |
|---|---|
| `void actualizar(const std::uint8_t * datos,std::size_t largo)` | Fügt dem laufenden Block Bytes hinzu und komprimiert jeden vollständigen Block von 64 Bytes, wobei die Gesamtzahl der verarbeiteten Bits aktualisiert wird. |
| `std::string finalizarHex()` | Wendet das abschließende Padding mit der Gesamtlänge in Bits an, komprimiert die letzten Blöcke und gibt den 256-Bit-Digest als 64 Hexadezimalzeichen in Kleinbuchstaben zurück. |
| `static std::uint32_t rotr(std::uint32_t x,std::uint32_t n)` | Gibt `x` um `n` Bits nach rechts rotiert zurück. |
| `void comprimir(const std::uint8_t * b)` | Wendet die Kompressionsfunktion von SHA-256 auf einen 64-Byte-Block an: erweitert den Block auf 64 Wörter, führt die 64 Runden aus und addiert das Ergebnis zum Zustand. |

### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `std::string extensionMinusculas(const std::string & ruta)` | Gibt die Erweiterung des Pfads in Kleinbuchstaben einschließlich des Punkts zurück. |
| `void escribirU16LE(std::vector<std::uint8_t> & out,std::uint16_t v)` | Hängt eine 16-Bit-Ganzzahl in Little-Endian an den Vektor an. |
| `void escribirU32LE(std::vector<std::uint8_t> & out,std::uint32_t v)` | Hängt eine 32-Bit-Ganzzahl in Little-Endian an den Vektor an. |
| `std::string buscarEnPath(const std::vector<std::string> & nombres)` | Sucht in den Ordnern des `PATH` die erste Datei, die mit einem der angegebenen Namen übereinstimmt, und gibt ihren Pfad zurück oder eine leere Zeichenkette. |

## [`Exportador/ImportacionesPE.h`](../../FunshiEngineGL/src/Exportador/ImportacionesPE.h)

### `class ImportacionesPE`

Leser der Importtabelle einer ausführbaren Windows-PE-Datei, der die Namen der DLLs ermittelt, von denen sie abhängt, damit der Exporter sie neben das Spiel kopiert. Liest nur die Datei und ist plattformunabhängig.

| Funktion | Beschreibung |
|---|---|
| `static std::vector<std::string> leer(const std::string & rutaEjecutable)` | Liest die gesamte Datei und gibt die Namen der importierten DLLs ohne Wiederholungen in der Reihenfolge der Datei zurück; gibt eine leere Liste zurück, wenn sie nicht gelesen werden kann. |
| `static std::vector<std::string> leer(const std::vector<unsigned char> & datos)` | Interpretiert die Bytes einer ausführbaren PE32- oder PE32+-Datei (DOS-, PE- und optionale Header, Sektionen und Import-Deskriptoren) und gibt die Namen der importierten DLLs ohne Wiederholungen zurück. Gibt eine leere Liste zurück, wenn es keine gültige PE-Datei ist oder sie keine Importtabelle hat. |

## [`Exportador/ImportacionesPE.cpp`](../../FunshiEngineGL/src/Exportador/ImportacionesPE.cpp)

### `struct (anonym)::Seccion`

Abschnitt einer PE-Datei mit seiner virtuellen Adresse und Größe sowie seiner Position und Größe in der Datei, der verwendet wird, um virtuelle Adressen in Offsets umzurechnen.

### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `std::uint16_t leerU16(const std::vector<unsigned char> & datos,std::size_t offset,bool & ok)` | Liest eine 16-Bit-Little-Endian-Ganzzahl bei `offset`; liegt sie außerhalb des Buffers, wird `ok` auf `false` gesetzt und 0 zurückgegeben. |
| `std::uint32_t leerU32(const std::vector<unsigned char> & datos,std::size_t offset,bool & ok)` | Liest eine 32-Bit-Little-Endian-Ganzzahl bei `offset`; liegt sie außerhalb des Buffers, wird `ok` auf `false` gesetzt und 0 zurückgegeben. |
| `bool rvaAOficio(const std::vector<Seccion> & secciones,std::uint32_t rva,std::size_t & offset)` | Wandelt eine relative virtuelle Adresse (RVA) mithilfe des Abschnitts, der sie enthält, in einen Dateioffset um. Gibt `false` zurück, wenn die RVA in keinen Abschnitt fällt oder außerhalb der Daten auf der Festplatte liegt. |
| `std::string leerCadena(const std::vector<unsigned char> & datos,std::size_t offset)` | Gibt die nullterminierte ASCII-Zeichenkette zurück, die bei `offset` beginnt, oder bis zum Ende der Daten. |

## [`Exportador/PrecondicionesExportacion.h`](../../FunshiEngineGL/src/Exportador/PrecondicionesExportacion.h)

### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `bool comprobar(const std::string & nombreProyecto,const std::string & rutaProyecto,std::string & error)` | Prüft, ob ein Export gestartet werden kann: es muss ein Projektname vorhanden sein und sein Ordner muss existieren. Gibt `false` mit dem Grund in `error` zurück, wenn dies nicht erfüllt ist. |

## [`Exportador/RaizEngine.h`](../../FunshiEngineGL/src/Exportador/RaizEngine.h)

### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `inline bool esRaiz(const std::string & dir,const std::function<bool (const std::string &)> & existe)` | Gibt an, ob das Verzeichnis das Stammverzeichnis der Engine-Quelltexte ist, das heißt, ob es laut der übergebenen Funktion `existe` `CMakeLists.txt` und `src/main.cpp` enthält. |
| `inline std::string buscar(const std::string & dirInicial,const std::function<bool (const std::string &)> & existe)` | Steigt ab `dirInicial` durch die übergeordneten Verzeichnisse auf, höchstens 32 Ebenen, bis das Stammverzeichnis der Engine gefunden ist. Gibt dessen Pfad zurück oder eine leere Zeichenkette, wenn es nicht gefunden wird. |

## [`Exportador/RutasExportacion.h`](../../FunshiEngineGL/src/Exportador/RutasExportacion.h)

### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `inline bool esSoloEditor(const std::string & rutaRelativa)` | Gibt an, ob der relative Pfad nur zum Editor gehört und nicht exportiert werden soll: `Memory/Interfaces/`, `Memory/ConfiguracionProyecto.json` und `Memory/imgui.ini`. |
| `inline std::vector<std::pair<std::string,std::string>> rutasDatosProyecto(const std::string & nombreProyecto,const std::string & directorioSalida)` | Gibt die Paare (Quelle, Ziel) der Projektdaten zurück, die in den Export kopiert werden: den Projektordner nach `<salida>/FunshiEngine-DATA/Proyects/<nombre>`. |
| `inline std::string directorioScriptsProyecto(const std::string & nombreProyecto)` | Gibt den Ordner der Skriptquelltexte des Projekts zurück, indem an `EditorConfig::directorioScripts` delegiert wird. |
| `inline std::string nombreProyectoDesdeRuta(const std::string & rutaProyecto)` | Gibt den Projektnamen auf Basis seines Pfads zurück, also die letzte Komponente nach dem abschließenden Trennzeichen, oder den vollständigen Pfad, wenn er kein Trennzeichen enthält. |
