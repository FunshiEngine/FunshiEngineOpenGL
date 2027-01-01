# API-Referenz — Toolchains

[Español](Toolchains.md) · [English](Toolchains.en.md) · [Português](Toolchains.pt.md) · [Русский](Toolchains.ru.md) · **Deutsch** · [日本語](Toolchains.ja.md)

Verwaltung der externen Werkzeuge, die die Engine zum Exportieren, Kompilieren von Skripten und Testen unter Android verwendet. Erkennt auf der Festplatte und im `PATH` das JDK, das Android-SDK und -NDK, Gradle, Kotlin, Rust, den Emulator und scrcpy, lädt sie herunter und installiert sie im Ordner `Toolchains` der Engine-Daten in Hintergrund-Threads mit Log und Speicherplatzprüfung und startet den Emulator, scrcpy oder die APK-Bereitstellung.

Jede Datei von `FunshiEngineGL/src/` wird mit ihren Klassen, Structs, Unions und Enums aufgeführt; unter jedem Typ listet eine Tabelle alle seine Memberfunktionen. Funktionen, die zu keinem Typ gehören (frei, auf Namespace-Ebene oder dateiintern), stehen am Ende jeder Datei.

## [`Toolchains/CatalogoToolchains.h`](../../FunshiEngineGL/src/Toolchains/CatalogoToolchains.h)

### `enum IdToolchain`

Kennung jeder verwaltbaren Toolchain: `AndroidExport`, `EscritorioNativo`, `ScriptingJava`, `ScriptingKotlin`, `ScriptingRust`, `AndroidEmulator` und `Scrcpy`; `Total` gibt die Anzahl an.

### `enum CategoriaToolchain`

Kategorie einer Toolchain in der Oberfläche: `Exportacion`, `Scripting` oder `PruebasYEntorno`.

### `enum EstadoToolchain`

Installationszustand einer Toolchain: `NoInstalado`, `Incompleto` oder `Listo`.

### `struct SubDependenciaToolchain`

Einzelne Komponente, die eine Toolchain benötigt: Name, ob sie installiert ist, ob sie erforderlich ist, gefundener Pfad und eine kurze Beschreibung.

### `struct EstadoSistemaToolchain`

Ergebnis der Prüfung einer Toolchain: Kennung, Schlüssel, Titel, Beschreibung, Lizenz, Kategorie, Zustand, Zusammenfassung, Basispfad, Pfad des Logs, benötigter Speicherplatz in MB, ob sie von der Engine aus installiert oder aktualisiert werden kann, und die Liste der Unterabhängigkeiten.

### `struct ResultadoEspacioDisco`

Ergebnis der Prüfung des Festplattenspeichers: ob abgefragt werden konnte, ob er ausreicht, verfügbare und benötigte MB, abgefragter Pfad und Meldung für den Benutzer.

### `struct DispositivoAndroid`

Von `adb` aufgelistetes Android-Gerät: Seriennummer, Zustand (`device`, `offline`, `unauthorized`), Modell und ob es ein Emulator ist.

### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `inline const char * claveDeToolchain(IdToolchain id)` | Gibt den Textschlüssel der Toolchain zurück (`android`, `desktop`, `java`, `kotlin`, `rust`, `emulator` oder `scrcpy`) oder `desconocido`. |
| `inline bool toolchainDesdeClave(const std::string & clave,IdToolchain & out)` | Interpretiert einen Toolchain-Schlüssel mit Aliasen wie `android_export`, `jdk`, `kotlinc`, `rustc` oder `avd` und schreibt ihn in `out`. Gibt `false` zurück, wenn er nicht erkannt wird. |
| `inline const char * textoEstadoToolchain(EstadoToolchain e)` | Gibt den lesbaren Text des Zustands zurück: `No instalado`, `Incompleto` oder `Listo`. |
| `inline std::uint64_t espacioRequeridoMBDeToolchain(IdToolchain id)` | Gibt den empfohlenen minimalen freien Speicherplatz in MB zum Herunterladen und Entpacken der Toolchain zurück (0 für die Desktop-Toolchain). |
| `inline std::string formatearTamanoMB(std::uint64_t mb)` | Formatiert eine Anzahl von MB als Text: ab 1024 MB in GB mit einer Nachkommastelle, darunter in MB. |

## [`Toolchains/ConsultaDispositivosAdb.h`](../../FunshiEngineGL/src/Toolchains/ConsultaDispositivosAdb.h)

### `class ConsultaDispositivosAdb`

Führt die Geräteabfrage (`adb devices`) im `MotorHilos` aus und hinterlegt das Ergebnis, damit das Fenster es in einem späteren Frame abholt. Eine Anfrage während einer laufenden Abfrage startet keine zweite parallel: Die laufende wird nach ihrem Ende wiederholt, sodass das zuletzt abgeholte Ergebnis jünger ist als die letzte Anfrage. Nimmt der Pool die Aufgabe nicht an, läuft die Abfrage im anfragenden Thread.

| Funktion | Beschreibung |
|---|---|
| `explicit ConsultaDispositivosAdb(Consulta consulta,MotorHilos * hilos=nullptr)` | Speichert die Funktion, die die Geräte auflistet, und den Pool, in dem sie läuft; bei `hilos` gleich null wird `MotorHilos::compartido()` verwendet. |
| `ConsultaDispositivosAdb(const ConsultaDispositivosAdb &) = delete` | Gelöschter Kopierkonstruktor: `ConsultaDispositivosAdb` kann nicht kopiert werden. |
| `ConsultaDispositivosAdb & operator =(const ConsultaDispositivosAdb &) = delete` | Gelöschter Kopierzuweisungsoperator: `ConsultaDispositivosAdb` kann nicht kopiert werden. |
| `void solicitar()` | Fordert eine neue Abfrage an: Läuft bereits eine, wird sie zur Wiederholung nach ihrem Ende markiert; sonst wird sie in den Pool eingereiht oder, falls das nicht möglich ist, sofort ausgeführt. |
| `bool recoger(std::vector<DispositivoAndroid> & destino)` | Ist ein noch nicht abgeholtes Ergebnis eingetroffen, verschiebt sie es nach `destino` und gibt `true` zurück; andernfalls bleibt `destino` unverändert und sie gibt `false` zurück. |
| `bool enCurso() const` | Gibt an, ob eine angeforderte Abfrage noch nicht beendet ist. |
| `bool huboResultado() const` | Gibt an, ob bereits mindestens ein Ergebnis abgeholt wurde. |
| `static void correr(const std::shared_ptr<Estado> & estado,const Consulta & consulta)` | Führt die Abfrage aus und veröffentlicht das Ergebnis unter dem mutex des Zustands; ist inzwischen eine weitere Anfrage eingetroffen, führt sie sie erneut aus, bevor die Laufmarkierung gelöscht wird. |

### `struct ConsultaDispositivosAdb::Estado`

Zwischen `ConsultaDispositivosAdb` und der Pool-Aufgabe geteilter Zustand: mutex, Markierungen für laufende Abfrage, ausstehende Wiederholung, neues und bereits abgeholtes Ergebnis sowie die Geräte des letzten Ergebnisses.

## [`Toolchains/GestorToolchains.h`](../../FunshiEngineGL/src/Toolchains/GestorToolchains.h)

### `class GestorToolchains`

Toolchain-Verwaltung: erkennt den Zustand jeder Toolchain, ermittelt die Pfade von `adb`, dem Emulator, scrcpy, `sdkmanager` und `avdmanager`, prüft den Festplattenspeicher und installiert oder aktualisiert jede Toolchain in einem eigenen Thread, wobei mehrere gleichzeitige Installationen mit Fortschritt, Abbruch und Log pro Toolchain möglich sind. Serialisiert mit einem mutex den Zugriff auf die gemeinsam genutzten Ordner des JDK und des Android-SDK und stellt eine globale Instanz bereit.

| Funktion | Beschreibung |
|---|---|
| `GestorToolchains()` | Erzeugt die Verwaltung mit dem Toolchain-Verzeichnis von `ProjectPaths` als Stammverzeichnis. |
| `explicit GestorToolchains(std::string raizToolchains)` | Erzeugt die Verwaltung mit dem angegebenen Toolchain-Stammverzeichnis und initialisiert jeden Aufgabenslot mit seiner Toolchain. |
| `~GestorToolchains()` | Fordert den Abbruch aller Aufgaben an und wartet, bis ihre Threads enden. |
| `GestorToolchains(const GestorToolchains &) = delete` | Gelöschter Kopierkonstruktor: `GestorToolchains` kann nicht kopiert werden. |
| `GestorToolchains & operator =(const GestorToolchains &) = delete` | Gelöschter Kopierzuweisungsoperator: `GestorToolchains` kann nicht kopiert werden. |
| `static GestorToolchains & global()` | Gibt die globale Instanz des Managers zurück, die beim ersten Mal erstellt wird. |
| `const std::string & raizToolchains() const` | Gibt den Wurzelordner zurück, in dem die Toolchains installiert werden. |
| `std::vector<EstadoSistemaToolchain> escanearTodo() const` | Scannt die sieben Toolchains und gibt ihren Zustand zurück. |
| `EstadoSistemaToolchain escanear(IdToolchain id) const` | Ermittelt synchron auf der Festplatte und im `PATH` die Teilabhängigkeiten der Toolchain, füllt Titel, Beschreibung, Lizenz, Kategorie, Pfade und Zusammenfassung und berechnet den Zustand sowie den für Installation oder Aktualisierung benötigten Speicherplatz. |
| `std::string rutaAdb() const` | Gibt den Pfad von `adb` in `platform-tools` des SDK oder im `PATH` zurück oder eine leere Zeichenkette. |
| `std::string rutaEmulator() const` | Gibt den Pfad der ausführbaren Datei des Emulators im SDK oder im `PATH` zurück oder eine leere Zeichenkette. |
| `std::string rutaScrcpy() const` | Gibt den Pfad von scrcpy im verwalteten Ordner `scrcpy` oder im `PATH` zurück oder eine leere Zeichenkette. |
| `std::string rutaSdkManager() const` | Gibt den Pfad von `sdkmanager` in `cmdline-tools` des SDK oder im `PATH` zurück oder eine leere Zeichenkette. |
| `std::string rutaAvdManager() const` | Gibt den Pfad von `avdmanager` in `cmdline-tools` des SDK oder im `PATH` zurück oder eine leere Zeichenkette. |
| `std::string rutaAvdHome() const` | Gibt den Ordner der virtuellen Geräte `android/avd` innerhalb der Toolchain-Wurzel zurück. |
| `std::string rutaLogDe(IdToolchain id) const` | Gibt den Pfad der Download-Logdatei der Toolchain zurück: `logs/descarga_<clave>.log` innerhalb der Wurzel. |
| `std::string leerLogDe(IdToolchain id,std::size_t maxBytes=65536) const` | Gibt höchstens die letzten `maxBytes` des Toolchain-Logs zurück oder eine leere Zeichenkette, wenn es nicht existiert. |
| `bool limpiarLogDe(IdToolchain id) const` | Leert die Logdatei der Toolchain, falls sie existiert; gibt `false` zurück, wenn sie nicht gekürzt werden konnte. |
| `static std::uint64_t espacioRequeridoMB(IdToolchain id)` | Gibt den laut Katalog empfohlenen Speicherplatz in MB für die Toolchain zurück. |
| `std::uint64_t espacioRequeridoParaInstalacionMB(IdToolchain id,bool actualizar=false) const` | Schätzt den Speicherplatz in MB, den Installation oder Aktualisierung der Toolchain benötigen, je nachdem, was bereits vorhanden ist (JDK, Werkzeuge, Plattform 34, NDK, Gradle oder Systemabbild). |
| `std::uint64_t espacioLibreMB() const` | Gibt die freien MB auf dem Datenträger des Toolchain-Stammverzeichnisses zurück oder 0, wenn dies nicht abgefragt werden konnte. |
| `static ResultadoEspacioDisco verificarEspacioEnRuta(const std::string & ruta,std::uint64_t requeridoMB)` | Fragt den verfügbaren Speicherplatz auf dem Datenträger von `ruta` (oder des ersten existierenden Vorfahren) ab und vergleicht ihn mit `requeridoMB`, wobei die entsprechende Meldung erstellt wird; kann er nicht abgefragt werden, wird das Ergebnis als nicht geprüft und ausreichend zurückgegeben. |
| `ResultadoEspacioDisco verificarEspacioPara(IdToolchain id,bool actualizar=false) const` | Prüft, ob Platz für die Installation der Toolchain vorhanden ist, wobei der von den anderen aktiven Installationen reservierte Platz addiert wird. |
| `static std::vector<DispositivoAndroid> parsearSalidaAdbDevices(const std::string & salida)` | Interpretiert die Ausgabe von `adb devices -l` und gibt die Geräte mit Seriennummer, Status, Modell und der Angabe, ob es Emulatoren sind, zurück, wobei Kopfzeilen und Dienstzeilen ignoriert werden. |
| `std::vector<DispositivoAndroid> listarDispositivosAdb() const` | Führt `adb devices -l` aus, schreibt die Ausgabe in eine eigene temporäre Datei des Aufrufs in `logs` (mit Prozess-ID und Laufnummer), löscht sie nach dem Lesen und gibt die gefundenen Geräte zurück; gibt eine leere Liste zurück, wenn kein `adb` vorhanden ist oder der Befehl fehlschlägt. |
| `bool iniciarInstalacion(IdToolchain id,bool actualizar=false)` | Startet in einem neuen Thread die Installation oder Aktualisierung der Toolchain, reserviert den geschätzten Speicherplatz und protokolliert das Ergebnis in ihrem Log und ihrem Zustand. Gibt `false` zurück, wenn die Kennung ungültig ist oder für sie bereits eine aktive Aufgabe läuft. |
| `bool instalarSincronico(IdToolchain id,bool actualizar,std::string & mensajeOut,std::vector<std::string> * logOut=nullptr)` | Startet die Installation, wartet auf ihr Ende und gibt zurück, ob sie erfolgreich war, mit der abschließenden Meldung in `mensajeOut` und optional den Logzeilen in `logOut`. |
| `void cancelarTarea()` | Markiert alle Aufgaben zum Abbruch. |
| `void cancelarTarea(IdToolchain id)` | Markiert die Aufgabe der angegebenen Toolchain zum Abbruch. |
| `EstadoTarea estadoTarea(IdToolchain id) const` | Gibt eine unter dem mutex gelesene Kopie des Zustands der Toolchain-Aufgabe zurück. |
| `std::vector<EstadoTarea> estadosTareas() const` | Gibt den Zustand der aktiven oder abgeschlossenen Aufgaben zurück. |
| `bool tieneTareaActiva(IdToolchain id) const` | Gibt `true` zurück, wenn für die Toolchain eine aktive Aufgabe vorhanden ist. |
| `bool tieneAlgunaTareaActiva() const` | Gibt `true` zurück, wenn eine Aufgabe aktiv ist. |
| `std::size_t cantidadTareasActivas() const` | Gibt die Anzahl der aktiven Aufgaben zurück. |
| `std::uint64_t espacioReservadoActivoMB() const` | Gibt die Summe des von den aktiven Aufgaben reservierten Speicherplatzes in MB zurück. |
| `bool lanzarEmulador(const std::string & avd=kNombreAvdPorDefecto,std::string * errorOut=nullptr)` | Startet den Emulator mit dem angegebenen virtuellen Gerät im Hintergrund, passt zuvor dessen `config.ini` an (Datenpartition von 2048 MB und aktivierte GPU) und leitet die Ausgabe in ein Log um. Gibt `false` mit dem Grund in `errorOut` zurück, wenn der Emulator nicht installiert ist. |
| `bool lanzarScrcpy(const std::string & serial=std::string (),std::string * errorOut=nullptr)` | Startet scrcpy im Hintergrund, optional für das Gerät `serial` und mit dem Pfad von `adb` in der Umgebung. Gibt `false` mit dem Grund in `errorOut` zurück, wenn es nicht installiert ist. |
| `bool desplegarApkEnDispositivo(const std::string & rutaApk,const std::string & packageName,const std::string & serial,std::string & mensajeOut)` | Installiert das APK mit `adb install -r` auf dem angegebenen Gerät und startet, falls ein Paketname vorhanden ist, dessen `MainActivity`. Gibt `false` mit dem Grund in `mensajeOut` zurück, wenn kein `adb` vorhanden ist, das APK nicht existiert oder die Installation fehlschlägt. |
| `static std::string urlAndroidCmdlineTools()` | Gibt die Download-URL der Android Command-Line Tools für die aktuelle Plattform zurück. |
| `static std::string urlGradlePortable()` | Gibt die Download-URL von Gradle 8.7 zurück. |
| `static std::string urlJdk17Portable()` | Gibt die Download-URL des JDK 17 von Adoptium für die aktuelle Plattform zurück. |
| `static std::string urlKotlinPortable()` | Gibt die Download-URL des Kotlin-Compilers 2.0.21 zurück. |
| `static std::string urlScrcpyPortable()` | Gibt die Download-URL von scrcpy 5.0.1 für die aktuelle Plattform zurück. |
| `static std::size_t indiceDe(IdToolchain id)` | Gibt den Index des Toolchain-Slots zurück oder 0, wenn er außerhalb des Bereichs liegt. |
| `void unirHilo(IdToolchain id)` | Wartet auf das Ende des Toolchain-Threads, falls vorhanden, ohne den Mutex während des Wartens zu halten. |
| `void unirTodosLosHilos()` | Wartet auf das Ende aller Installations-Threads, ohne den Mutex während des Wartens zu halten. |
| `bool cancelado(IdToolchain id) const` | Gibt `true` zurück, wenn der Abbruch der Toolchain-Aufgabe angefordert wurde. |
| `void registrarLog(IdToolchain id,const std::string & linea)` | Fügt dem speicherinternen Log der Aufgabe eine Zeile hinzu und behält die letzten 200. |
| `void registrarLogArchivo(IdToolchain id,const std::string & logPath,const std::string & linea)` | Fügt die Zeile dem speicherinternen Log hinzu und hängt sie an die Logdatei an, wobei deren Ordner bei Bedarf erstellt wird. |
| `void iniciarArchivoLog(const std::string & logPath,IdToolchain id,bool actualizar)` | Hängt an die Logdatei einen Kopf mit lokalem Datum und Uhrzeit, dem Operationstyp und dem Schlüssel der Toolchain an. |
| `void actualizarProgreso(IdToolchain id,float p,const std::string & etapa)` | Aktualisiert unter dem mutex den auf [0, 1] begrenzten Fortschritt und die Etappe der Aufgabe. |
| `bool ejecutarReceta(IdToolchain id,bool actualizar,std::string & errorOut)` | Prüft den Speicherplatz und führt die der Toolchain entsprechende Installation aus. Gibt `false` mit dem Grund in `errorOut` für die Desktop-Toolchain, eine unbekannte Toolchain oder bei unzureichendem Speicherplatz zurück. |
| `bool instalarJdk17(IdToolchain origen,std::string & errorOut)` | Lädt JDK 17 herunter und entpackt es in den Ordner `jdk`, wobei gewartet wird, wenn eine andere JDK-Installation den mutex hält; wird es als Voraussetzung angefordert und ist das JDK bereits verfügbar, geschieht nichts. Gibt `false` mit dem Grund zurück, wenn abgebrochen wird oder der Download oder das Entpacken fehlschlägt. |
| `bool instalarAndroidExport(IdToolchain origen,bool actualizar,std::string & errorOut)` | Installiert die Android-Toolchain: stellt JDK 17 sicher und lädt mit dem SDK-mutex die Command-Line Tools herunter, falls sie fehlen oder aktualisiert werden, und führt `sdkmanager` mit Plattform 34, build-tools, NDK, CMake und platform-tools (oder `--update`) aus; anschließend wird Gradle 8.7 installiert. Gibt `false` mit dem Grund zurück, wenn ein Schritt fehlschlägt. |
| `bool instalarKotlin(std::string & errorOut)` | Lädt den Kotlin-Compiler herunter und entpackt ihn in den Ordner `kotlin`. Gibt `false` mit dem Grund zurück, wenn der Download oder das Entpacken fehlschlägt. |
| `bool instalarRust(bool actualizar,std::string & errorOut)` | Führt beim Aktualisieren `rustup update` aus; ist dies nicht zutreffend oder schlägt es fehl, wird der offizielle rustup-Installer heruntergeladen und mit der stabilen Toolchain ausgeführt. Gibt `false` mit dem Grund zurück, wenn die Installation fehlschlägt. |
| `bool instalarAndroidEmulator(bool actualizar,std::string & errorOut)` | Installiert die SDK-Basis, falls sie fehlt, führt `sdkmanager` mit platform-tools, dem Emulator und dem Systemabbild Android 34 unter dem SDK-mutex aus und erstellt mit `avdmanager` das virtuelle Standardgerät, falls es nicht existiert. Gibt `false` mit dem Grund zurück, wenn ein Schritt fehlschlägt. |
| `bool instalarScrcpy(std::string & errorOut)` | Lädt scrcpy herunter und entpackt es in den Ordner `scrcpy`. Gibt `false` mit dem Grund zurück, wenn der Download oder das Entpacken fehlschlägt. |
| `bool descargarArchivo(IdToolchain id,const std::string & url,const std::string & destino,const std::string & logPath,std::string & errorOut)` | Lädt `url` mit `curl` nach `destino` herunter und protokolliert den Fortschritt im Log; bei einem Fehlschlag wird die Teildatei gelöscht. Gibt `false` mit dem Grund und dem Ende des Logs zurück, wenn abgebrochen wurde oder der Download fehlschlug. |
| `bool extraerArchivo(IdToolchain id,const std::string & archivo,const std::string & dirDestino,const std::string & logPath,std::string & errorOut)` | Entpackt das Archiv je nach Plattform und Erweiterung mit `unzip` oder `tar` nach `dirDestino`. Gibt `false` mit dem Grund zurück, wenn abgebrochen wurde oder das Entpacken fehlschlug. |
| `bool ejecutarSdkManager(IdToolchain id,const std::vector<std::string> & paquetes,const std::string & logPath,std::string & errorOut)` | Akzeptiert die SDK-Lizenzen und führt `sdkmanager` mit den angegebenen Paketen im verwalteten Ordner `android` aus, mit konfiguriertem `ANDROID_HOME` und `JAVA_HOME`. Gibt `false` mit dem Grund zurück, wenn abgebrochen wurde, kein `sdkmanager` vorhanden ist oder der Befehl fehlschlägt. |

### `struct GestorToolchains::EstadoTarea`

Zustand der Installationsaufgabe einer Toolchain: ob sie aktiv oder abgeschlossen ist, ob sie erfolgreich war, die Toolchain, der Fortschritt zwischen 0 und 1, die aktuelle Etappe, die abschließende Meldung und die letzten Log-Zeilen.

### `struct GestorToolchains::SlotTarea`

Aufgabenbereich pro Toolchain: ihr Zustand, das atomare Abbruch-Flag, der Installations-Thread und der reservierte Speicherplatz.

## [`Toolchains/GestorToolchains.cpp`](../../FunshiEngineGL/src/Toolchains/GestorToolchains.cpp)

### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `long pidActualToolchains()` | Gibt die Kennung des aktuellen Prozesses zurück (`_getpid` unter Windows, `getpid` auf den übrigen Systemen). |
| `std::string buscarEjecutableEnPath(const std::vector<const char * > & nombres)` | Sucht in jedem Verzeichnis der Variable `PATH` die erste Datei mit einem der gegebenen Namen und gibt ihren Pfad zurück oder eine leere Zeichenkette, wenn sie nicht gefunden wird. |
| `std::string buscarBinarioRecursivo(const fs::path & raiz,const std::vector<const char * > & nombres,int maxProfundidad=3)` | Sucht eine Datei mit einem der Namen in `raiz` oder in ihrem Ordner `bin` und andernfalls rekursiv in ihren Unterordnern bis zu `maxProfundidad` Ebenen; gibt den Pfad oder eine leere Zeichenkette zurück. |
| `std::string leerTextoArchivo(const fs::path & p)` | Gibt den vollständigen Inhalt einer Textdatei zurück oder eine leere Zeichenkette, wenn sie nicht geöffnet werden kann. |
| `EstadoToolchain resumirEstado(const std::vector<SubDependenciaToolchain> & subs)` | Fasst den Zustand anhand der obligatorischen Unterabhängigkeiten zusammen: `Listo`, wenn alle vorhanden sind (oder es keine gibt), `NoInstalado`, wenn keine installiert ist, und `Incompleto` in allen anderen Fällen. |
| `bool tieneImagenSistemaAndroid34(const std::string & sdk)` | Gibt `true` zurück, wenn das SDK das Systemabbild Android 34 `google_apis` x86_64 enthält. |
| `std::string buscarAndroidSdk(const fs::path & tcRoot)` | Gibt den verwalteten Ordner `android` innerhalb von `tcRoot` zurück, wenn er SDK-Plattformen oder -Werkzeuge enthält; andernfalls das von `ExportadorAndroid` erkannte SDK-Stammverzeichnis. |
| `std::string buscarNdkEn(const fs::path & sdk)` | Gibt den Ordner der in alphabetischer Reihenfolge höchsten Version innerhalb des Ordners `ndk` des SDK zurück oder eine leere Zeichenkette, wenn keiner vorhanden ist. |
| `std::string buscarJdk(const fs::path & tcRoot)` | Sucht `javac` im verwalteten Ordner `jdk`, anschließend in `JAVA_HOME` und zuletzt im `PATH`; gibt seinen Pfad oder eine leere Zeichenkette zurück. |
| `std::string buscarGradle(const fs::path & tcRoot)` | Sucht die ausführbare Gradle-Datei im verwalteten Ordner `gradle` und anschließend im `PATH`; gibt ihren Pfad oder eine leere Zeichenkette zurück. |

## [`Toolchains/InstaladorToolchains.cpp`](../../FunshiEngineGL/src/Toolchains/InstaladorToolchains.cpp)

### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `std::string leerLogFinal(const fs::path & p)` | Gibt die letzten 1200 Zeichen einer Logdatei zurück oder eine leere Zeichenkette, wenn sie nicht geöffnet werden kann. |
| `std::string detectarJdkGestionado(const fs::path & tcRoot)` | Gibt den Ordner des verwalteten JDK innerhalb von `jdk` (oder seines ersten Unterordners) zurück, der `bin/javac` enthält, oder eine leere Zeichenkette, wenn er nicht existiert. |
