# API-Referenz — Mods

[Español](Mods.md) · [English](Mods.en.md) · [Português](Mods.pt.md) · [Русский](Mods.ru.md) · **Deutsch** · [日本語](Mods.ja.md)

System nativer Mods des Editors. Definiert die POD-API (Tabellen von Funktionszeigern) zwischen der Engine und den `.dll`/`.so`-Binärdateien der Mods, ermittelt und validiert `.fmod`-Pakete (ZIP mit JSON-Manifest und semantischer Versionierung), extrahiert sie in einen Cache, lädt ihre Binärdateien dynamisch, sortiert nach Abhängigkeiten und verwaltet ihren Lebenszyklus, die von ihnen registrierten GUI-Panels und die von ihnen abgefragten Szenendaten.

Jede Datei von `FunshiEngineGL/src/` wird mit ihren Klassen, Structs, Unions und Enums aufgeführt; unter jedem Typ listet eine Tabelle alle seine Memberfunktionen. Funktionen, die zu keinem Typ gehören (frei, auf Namespace-Ebene oder dateiintern), stehen am Ende jeder Datei.

## [`Mods/Api/ApiMod.h`](../../FunshiEngineGL/src/Mods/Api/ApiMod.h)

### `struct FunshiMods::ContextoMod`

POD-Kontext, den die Engine dem Mod bei jedem Zeichenvorgang übergibt: opaker Zeiger auf den ImGui-Kontext der Engine (den der Mod mit `ImGui::SetCurrentContext` aktivieren muss), Breite und Höhe des verfügbaren Bereichs und Zeitdelta in Sekunden.

### `struct FunshiMods::ApiModComponente`

POD-Datum mit dem Typnamen einer Komponente eines `GameObject` in einem festen Puffer von 64 Zeichen.

### `struct FunshiMods::ApiModGameObject`

POD-Kopie der Daten eines `GameObject` zum Zeitpunkt der Abfrage: ID, Name, Tag, globale Position, Skalierung und Rotation (Winkel in Grad plus Achse), Anzahl der Komponenten und ob es einen Collider hat. Der Mod erhält niemals Zeiger auf Objekte der Engine.

### `struct FunshiMods::ApiModServicios`

POD-Tabelle der Dienste, die die Engine den Mods anbietet, mit `version` als erstem Feld und den übrigen am Ende hinzugefügt: Registrierung von GUI-Panels, Abfrage von Objekten und Komponenten der Szene, Name des Projekts und ImGui-Kontext der Engine.

### `struct FunshiMods::IMod`

Schnittstelle, die ein Mod als Tabelle optionaler Funktionszeiger implementiert: `init` (erhält die Dienste), `update`, `dibujar`, `shutdown`, `nombre` und `versionStr`. Die Einstiegsfunktion `funshi_mod_api` der Binärdatei übergibt sie an die Engine.

## [`Mods/Api/DatosEscenaMods.h`](../../FunshiEngineGL/src/Mods/Api/DatosEscenaMods.h)

### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `void inyectarEscenaMods(GameScene * escena)` | Verbindet die Szene der Engine mit der Datenquelle der Mods; mit `nullptr` wird sie getrennt. |
| `const FuenteDatosEscena * fuenteDatosEscenaMods()` | Gibt die statische `FuenteDatosEscena` zurück, die die Abfragen von Objekten und Komponenten über die injizierte Szene implementiert. |

## [`Mods/Api/DatosEscenaMods.cpp`](../../FunshiEngineGL/src/Mods/Api/DatosEscenaMods.cpp)

### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `void copiarTexto(char * destino,size_t capacidad,const char * origen)` | Kopiert `origen` in den Puffer `destino` fester Größe, schneidet ab, was nicht hineinpasst, und garantiert den Nullterminator; ist `origen` null, bleibt eine leere Zeichenkette. |
| `ListaDE<GameObject * > * listaObjetos()` | Gibt die Liste der `GameObject` der injizierten Szene zurück oder `nullptr`, wenn keine Szene vorhanden ist. |
| `template<typename Lista,typename E> Position<E> * avanzar(Lista * lista,Position<E> * nodo)` | Gibt die Position nach `nodo` in der Liste zurück oder `nullptr`, wenn `nodo` die letzte ist. |
| `GameObject * objetoEnIndice(int indice)` | Gibt das `GameObject` an der Position `indice` der Szenenliste zurück oder `nullptr`, wenn es nicht existiert. |
| `Component * componenteEnIndice(GameObject * objeto,int indice)` | Gibt die Komponente an der Position `indice` des Objekts zurück oder `nullptr`, wenn das Objekt null ist oder der Index nicht existiert. |
| `bool objetoTieneCollider(GameObject * objeto)` | Gibt `true` zurück, wenn eine der Komponenten des Objekts von `Collider` abgeleitet ist. |
| `int contarObjetos(void *)` | Gibt die Anzahl der Objekte der injizierten Szene zurück oder 0, wenn keine Szene vorhanden ist; ignoriert den Kontext. |
| `bool obtenerObjeto(void *,int indice,ApiModGameObject * salida)` | Kopiert in `salida` id, Name, Tag, globale Transformation, Anzahl der Komponenten und das Vorhandensein eines Colliders des Objekts bei `indice`. Gibt `false` zurück, wenn `salida` null ist oder das Objekt nicht existiert. |
| `int contarComponentes(void *,int indice)` | Gibt die Anzahl der Komponenten des Objekts an `indice` zurück oder 0, wenn es nicht existiert. |
| `bool obtenerComponente(void *,int indiceObjeto,int indiceComponente,ApiModComponente * salida)` | Schreibt in `salida` den entwirrten Typnamen der angegebenen Komponente. Gibt `false` zurück, wenn `salida` null ist oder einer der Indizes nicht existiert. |

## [`Mods/Api/RegistroPanelesMods.h`](../../FunshiEngineGL/src/Mods/Api/RegistroPanelesMods.h)

### `struct FunshiMods::PanelMod`

Von einem Mod registriertes GUI-Panel: ID des besitzenden Mods, ID des Panels, sichtbarer Titel, eindeutiger und persistenter Fensterschlüssel, Zeichen-Callback, opaker Datenzeiger und Zustand geöffnet oder geschlossen (bei der Registrierung geöffnet).

### `class FunshiMods::RegistroPanelesMods`

Globales Register ohne Abhängigkeiten von ImGui für die von den Mods bereitgestellten GUI-Panels und deren Zustand. Ordnet jede Registrierung dem „laufenden Mod“ zu, den die Engine vor dem Aufruf des Mods setzt; abgefragt von der Diensttabelle und der GUI-Schicht.

| Funktion | Beschreibung |
|---|---|
| `static RegistroPanelesMods & global()` | Gibt die einzige Instanz des Registers der Mod-Panels zurück. |
| `bool registrar(const std::string & modId,const std::string & id,const std::string & titulo,CallbackPanelMod dibujar,void * datos)` | Registriert ein Panel des Mods `modId` mit seinem Fensterschlüssel `Mod:<modId>:<id>`. Gibt `false` zurück, wenn die Mod-ID, die ID, der Titel oder der Callback fehlt oder der Mod bereits ein Panel mit dieser ID hat. |
| `bool registrarDelModEnEjecucion(const char * id,const char * titulo,CallbackPanelMod dibujar,void * datos)` | Registriert ein Panel, das dem laufenden Mod zugeordnet wird. Gibt `false` zurück, wenn kein Mod läuft, `id` oder `titulo` null sind oder die Registrierung fehlschlägt. |
| `void quitarMod(const std::string & modId)` | Entfernt alle Panels des angegebenen Mods und setzt ihn zurück, wenn es der laufende Mod war. |
| `void limpiar()` | Entfernt alle Panels und setzt den laufenden Mod zurück. |
| `const std::vector<PanelMod> & paneles() const` | Gibt die Liste der registrierten Panels zurück. |
| `const PanelMod * buscarPorVentana(const std::string & nombreVentana) const` | Gibt das Panel mit diesem Fensterschlüssel zurück oder `nullptr`, wenn es nicht existiert. |
| `bool establecerEstado(const std::string & nombreVentana,bool abierta)` | Öffnet oder schließt das Panel mit diesem Fensterschlüssel. Gibt `false` zurück, wenn es nicht existiert. |
| `void fijarModEnEjecucion(const std::string & modId)` | Legt die ID des Mods fest, dem die aus Aufrufen des Mods an die Engine registrierten Panels zugeordnet werden. |
| `void limpiarModEnEjecucion()` | Setzt den laufenden Mod zurück. |
| `const std::string & modEnEjecucion() const` | Gibt die id des laufenden Mods zurück oder eine leere Zeichenkette, wenn keiner läuft. |
| `static std::string nombreVentanaDe(const std::string & modId,const std::string & id)` | Gibt den Fensterschlüssel eines Panels zurück, `Mod:<modId>:<id>`, eindeutig pro Mod und Panel und stabil zwischen Programmstarts. |
| `RegistroPanelesMods() = default` | Privater Standardkonstruktor: das Register ist nur über `global` erhältlich. |

## [`Mods/Api/ServiciosMods.h`](../../FunshiEngineGL/src/Mods/Api/ServiciosMods.h)

### `struct FunshiMods::FuenteDatosEscena`

Tabelle von Funktionszeigern mit einem opaken Kontext, die die Engine injiziert, damit die Diensttabelle Objekte und Komponenten der Szene abfragen kann, ohne die Klassen der Engine zu kennen.

### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `void inyectarDatosEscena(const FuenteDatosEscena * fuente)` | Verbindet die Szenendatenquelle, die die Dienste der Mods verwenden; mit `nullptr` wird sie getrennt. |
| `void fijarNombreProyecto(const char * nombre)` | Speichert den Namen des geöffneten Projekts, der den Mods angezeigt wird; `nullptr` lässt ihn leer. |
| `const char * nombreProyectoActual()` | Gibt den für die Mods festgelegten Projektnamen zurück. |
| `void fijarContextoImGui(void * contexto)` | Speichert den opaken Zeiger auf den ImGui-Kontext der Engine, der an die Mods übergeben wird. |
| `void * contextoImGuiActual()` | Gibt den für die Mods festgelegten ImGui-Kontext zurück oder `nullptr`, wenn er noch nicht festgelegt wurde. |
| `const ApiModServicios * tablaServicios()` | Gibt die statische Tabelle `ApiModServicios` zurück, die allen Mods gemeinsam ist, mit der API-Version und den Zeigern auf die Implementierungen der Dienste. |

## [`Mods/Api/ServiciosMods.cpp`](../../FunshiEngineGL/src/Mods/Api/ServiciosMods.cpp)

### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `bool servicioRegistrarPanel(const char * id,const char * titulo,CallbackPanelMod dibujar,void * datos)` | Implementierung des Dienstes `registrarPanel`: registriert das Panel im Namen des laufenden Mods in `RegistroPanelesMods`. |
| `int servicioContarObjetos()` | Implementierung des Dienstes `contarObjetos`: delegiert an die injizierte Datenquelle; gibt 0 zurück, wenn keine Quelle vorhanden ist. |
| `bool servicioObtenerObjeto(int indice,ApiModGameObject * salida)` | Implementierung des Dienstes `obtenerObjeto`: setzt `salida` mit Skalierung 1 auf null und delegiert an die Datenquelle. Gibt `false` zurück, wenn keine Quelle vorhanden ist oder `salida` null ist. |
| `int servicioContarComponentes(int indice)` | Implementierung des Dienstes `contarComponentes`: delegiert an die injizierte Datenquelle; gibt 0 zurück, wenn keine Quelle vorhanden ist. |
| `bool servicioObtenerComponente(int indiceObjeto,int indiceComponente,ApiModComponente * salida)` | Implementierung des Dienstes `obtenerComponente`: setzt `salida` auf null und delegiert an die Datenquelle. Gibt `false` zurück, wenn keine Quelle vorhanden ist oder `salida` null ist. |
| `const char * servicioNombreProyecto()` | Implementierung des Dienstes `nombreProyecto`: gibt den gesetzten Projektnamen zurück oder eine leere Zeichenkette. |
| `void * servicioContextoImGui()` | Implementierung des Dienstes `contextoImGui`: gibt den gesetzten ImGui-Kontext zurück oder `nullptr`. |

## [`Mods/Carga/CargadorMods.h`](../../FunshiEngineGL/src/Mods/Carga/CargadorMods.h)

### `struct ModCargado`

Mod mit geladener Binärdatei: ID, sichtbarer Name und Version, Pfad des Pakets `.fmod`, Cache-Ordner, in den es entpackt wurde, Pfad der Binärdatei, Handle der dynamischen Bibliothek, Zeiger auf sein `IMod` und Herkunftsbereich.

### `class CargadorMods`

Statischer Loader für native Mods: entpackt jedes von `GestorMods` validierte Paket in einen Cache-Ordner, lädt seine Binärdatei mit `dlopen`/`LoadLibrary`, ermittelt sein `IMod` über die Funktion `funshi_mod_api`, initialisiert es, aktualisiert es in jedem Frame und entlädt es in umgekehrter Ladereihenfolge.

| Funktion | Beschreibung |
|---|---|
| `static ResultadoCarga cargar(const GestorMods::Resultado & descubrimiento)` | Lädt die gültigen Mods der Erkennung unter Verwendung des Standard-Cache-Ordners der Engine (`directorioCacheMods`). |
| `static ResultadoCarga cargar(const GestorMods::Resultado & descubrimiento,const std::filesystem::path & directorioCache)` | Entpackt für jeden gültigen Mod das Paket in seinen Cache-Ordner (und verwendet ihn wieder, wenn der Stempel aus Größe, Datum und Einstiegspunkt übereinstimmt), lädt die Binärdatei, prüft die deklarierte API-Version, ruft `init` mit der Diensttabelle als laufender Mod auf und registriert sein eigenes Panel, falls er `dibujar` implementiert. Löst keine Ausnahmen aus: Fehlschläge werden im Ergebnis gesammelt. |
| `static void descargar(std::vector<ModCargado> & modsCargados)` | Entlädt alle Mods in umgekehrter Ladereihenfolge: entfernt ihre Panels aus der Registry, ruft `shutdown` auf, falls vorhanden, schließt die Binärdatei und leert die Liste. |
| `static void descargarPorAmbito(std::vector<ModCargado> & modsCargados,AmbitoMod ambito)` | Entlädt in umgekehrter Reihenfolge nur die Mods des angegebenen Bereichs (Panels, `shutdown` und Schließen der Binärdatei) und entfernt sie aus der Liste, wobei die des anderen Bereichs erhalten bleiben. |
| `static void actualizar(std::vector<ModCargado> & modsCargados,float deltaTime)` | Ruft `update(deltaTime)` jedes Mods auf, der es implementiert, und setzt ihn während des Aufrufs als laufenden Mod. |
| `static void reportar(const ResultadoCarga & resultado,RegistroDiagnosticos & registro)` | Registriert ein Fehlerereignis für jeden Mod, der nicht geladen werden konnte, und, falls Mods geladen wurden, eine informative Zusammenfassung mit ihrer Anzahl. |
| `static void reportar(const ResultadoCarga & resultado)` | Wie die Überladung mit Register, verwendet jedoch das globale Diagnoseregister. |
| `static std::filesystem::path directorioCacheMods()` | Gibt den Cache-Ordner der Mods zurück, `<directorioBase>/cache/mods`. |
| `static std::string sanitizarId(const std::string & id)` | Wandelt die ID eines Mods in einen sicheren Ordnernamen um, indem jedes Zeichen, das kein ASCII-Buchstabe, keine Ziffer, kein Punkt, kein Bindestrich und kein Unterstrich ist, durch `_` ersetzt wird; eine leere ID ergibt `mod`. |
| `static std::filesystem::path carpetaCacheDelMod(const PaqueteMod & mod,const std::filesystem::path & directorioCache)` | Gibt den Cache-Ordner des Mods zurück, `<directorioCache>/<id saneado>`. |

### `struct CargadorMods::ResultadoCarga`

Ergebnis des Ladens der Mods: die bereiten `ModCargado` in Ladereihenfolge und die `FalloMod` derjenigen, die nicht geladen werden konnten, jeweils mit ihrer Ursache.

## [`Mods/Carga/CargadorMods.cpp`](../../FunshiEngineGL/src/Mods/Carga/CargadorMods.cpp)

### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `bool existeArchivo(const std::filesystem::path & ruta)` | Gibt `true` zurück, wenn der Pfad eine reguläre Datei ist, ohne Ausnahmen auszulösen. |
| `bool estaDentro(const std::filesystem::path & hijo,const std::filesystem::path & padre)` | Gibt `true` zurück, wenn `hijo` innerhalb von `padre` liegt, das heißt, wenn sein relativer Pfad nicht leer ist und keine Bestandteile `..` enthält. |
| `std::filesystem::path localizarBinario(const std::filesystem::path & carpetaExtraida,const std::string & puntoEntrada)` | Sucht die Binärdatei des Mods im entpackten Ordner: zuerst den in `puntoEntrada` deklarierten Pfad und, falls er nicht existiert, denselben Namen mit der Erweiterung `dll`, `so` oder `dylib`, wobei nur Pfade innerhalb des Ordners akzeptiert werden. Gibt einen leeren Pfad zurück, wenn sie nicht gefunden wird. |
| `void dibujarPanelPropio(const FunshiMods::ContextoMod * contexto,void * datos)` | Panel-Callback, der `IMod::dibujar` der als opake Daten empfangenen Schnittstelle aufruft, sofern der Mod ihn implementiert. |

## [`Mods/Carga/GestorMods.h`](../../FunshiEngineGL/src/Mods/Carga/GestorMods.h)

### `enum AmbitoMod`

Herkunft eines Mod-Pakets: `Motor` (globaler Ordner der Engine) oder `Proyecto` (Ordner `Mods` des geöffneten Projekts).

### `struct CarpetaMods`

Ordner, den die Erkennung ohne Rekursion nach `.fmod`-Dateien durchsucht, zusammen mit seinem Bereich.

### `struct PaqueteMod`

Gültiges, ladebereites Mod-Paket: Pfad der Datei `.fmod`, Herkunftsbereich und bereits geparstes Manifest.

### `struct FalloMod`

Abgelehntes Mod-Paket: Name des Pakets und lesbare Ursache der Ablehnung.

### `class GestorMods`

Erkennung, Validierung und Ladereihenfolge der Mods, ohne ihren Code auszuführen: liest das Manifest jeder `.fmod`, lehnt doppelte IDs, Engine-Versionen außerhalb des Bereichs, Konflikte, fehlende oder unzureichende Abhängigkeiten und Zyklen ab und gibt die ladbaren Mods in deterministischer topologischer Reihenfolge zurück.

| Funktion | Beschreibung |
|---|---|
| `static Resultado descubrir(const std::vector<CarpetaMods> & carpetas)` | Durchläuft die Ordner (ignoriert nicht vorhandene), liest und prüft das Manifest jeder `.fmod`, wendet die Regeln für eindeutige ID, Engine-Versionsbereich, Konflikte und Abhängigkeiten (mit Weitergabe von Ablehnungen) an und sortiert topologisch mit Gleichstandsauflösung nach ID, wobei Mods in Zyklen abgelehnt werden. Löst keine Ausnahmen aus. |
| `static void reportar(const Resultado & resultado,RegistroDiagnosticos & registro)` | Registriert einen Fehler für jeden abgelehnten Mod und informative Zusammenfassungen mit der Anzahl der gefundenen Engine- und Projekt-Mods; wurde keiner gefunden, wird "mods encontrados: 0" registriert (als Warnung, falls es Ablehnungen gab). |
| `static void reportar(const Resultado & resultado)` | Wie die Überladung mit Register, verwendet jedoch das globale Diagnoseregister. |

### `struct GestorMods::Resultado`

Ergebnis der Erkennung: die gültigen `PaqueteMod` in Ladereihenfolge und die abgelehnten `FalloMod` mit ihrer Ursache.

## [`Mods/Carga/GestorMods.cpp`](../../FunshiEngineGL/src/Mods/Carga/GestorMods.cpp)

### `struct (anonym)::Candidato`

Mod-Paket in Validierung innerhalb von `GestorMods::descubrir`: das `PaqueteMod`, die Ablehnungsursache und die Markierung `vivo`, die bei der Ablehnung auf `false` wechselt.

### `struct GestorMods::descubrir::Encontrado`

Lokale Struktur von `GestorMods::descubrir` mit dem Pfad einer gefundenen `.fmod`-Datei und dem Bereich des Ordners, aus dem sie stammt.

### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `bool extensionEsFmod(const std::filesystem::path & ruta)` | Gibt `true` zurück, wenn die Erweiterung des Pfads ohne Unterscheidung der Groß- und Kleinschreibung `.fmod` ist. |
| `bool versionDelMotor(ModVersion & salida)` | Parst die kompilierte Version der Engine (`FUNSHI_VERSION_STR`) in `salida`. Gibt `false` zurück, wenn sie nicht das Format `X.Y.Z` hat. |

## [`Mods/Formato/LectorZip.h`](../../FunshiEngineGL/src/Mods/Formato/LectorZip.h)

### `class LectorZip`

Statischer, schreibgeschützter Zugriff auf Mod-Pakete `.fmod` (ZIP): liest einen Eintrag in den Speicher oder entpackt das gesamte Paket in einen Ordner, wobei jedes Paket mit absoluten Pfaden, mit `..` oder mit Pfaden, die außerhalb des Ziels aufgelöst werden, vollständig abgelehnt wird. Löst keine Ausnahmen aus.

| Funktion | Beschreibung |
|---|---|
| `static bool leerEntrada(const std::string & rutaZip,const std::string & nombreEntrada,std::string & contenido,std::string & error)` | Liest den Eintrag `nombreEntrada` des ZIP nach `contenido`. Gibt `false` mit `error` zurück, wenn die Datei kein lesbares ZIP ist, der Eintrag nicht existiert oder nicht extrahiert werden kann. |
| `static bool extraerTodo(const std::string & rutaZip,const std::string & directorioDestino,std::string & error)` | Prüft zuerst alle Eintragspfade und entpackt dann das ZIP unter `directorioDestino` (das erstellt wird), wobei geprüft wird, dass jedes aufgelöste Ziel innerhalb des Ordners liegt. Gibt `false` mit `error` zurück bei einem Eintrag ohne Namen oder einem unsicheren Eintrag (ohne etwas zu schreiben) oder wenn das Erstellen oder Entpacken fehlschlägt. |
| `static bool esRutaSegura(const std::string & nombreEntrada)` | Gibt `true` zurück, wenn der Eintragsname ein nicht leerer relativer Pfad ist, ohne führendes Trennzeichen, ohne `:` und ohne Bestandteile `..`. |

## [`Mods/Formato/LectorZip.cpp`](../../FunshiEngineGL/src/Mods/Formato/LectorZip.cpp)

### `class (anonym)::LectorZipRAII`

Nicht kopierbarer RAII-Guard, der einen ZIP-Leser von miniz beim Verlassen seines Gültigkeitsbereichs mit `mz_zip_reader_end` schließt.

| Funktion | Beschreibung |
|---|---|
| `~LectorZipRAII()` | Schließt den zugeordneten ZIP-Reader mit `mz_zip_reader_end`. |
| `LectorZipRAII(const LectorZipRAII &) = delete` | Gelöschter Kopierkonstruktor: `LectorZipRAII` kann nicht kopiert werden. |
| `LectorZipRAII & operator =(const LectorZipRAII &) = delete` | Gelöschter Kopierzuweisungsoperator: `LectorZipRAII` kann nicht kopiert werden. |

### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `std::string nombreEntrada(mz_zip_archive & zip,mz_uint indice)` | Gibt den Namen des Eintrags `indice` des ZIP so zurück, wie er gespeichert ist (mit Trennzeichen `/`), oder eine leere Zeichenkette, wenn er nicht ermittelt werden kann. |
| `std::vector<std::string> componentes(const std::string & ruta)` | Zerlegt einen Eingabepfad mit `/` und `\` als Trennzeichen in seine Bestandteile, einschließlich leerer Bestandteile. |

## [`Mods/Formato/ManifiestoMod.h`](../../FunshiEngineGL/src/Mods/Formato/ManifiestoMod.h)

### `struct DependenciaMod`

Abhängigkeit, die ein Mod von einem anderen deklariert: ID des Mods, minimale Semver-Version (leer, wenn keine Anforderung besteht), ob sie erforderlich ist, und die relative Ladereihenfolge.

### `enum DependenciaMod::Orden`

Ladereihenfolge relativ zu einer Abhängigkeit: `Ninguno`, `Antes` (die Abhängigkeit wird zuerst geladen) oder `Despues` (der Mod wird zuerst geladen).

### `struct ManifiestoMod`

Inhalt der `ManifiestoMod.json`, die im Stammverzeichnis eines `.fmod`-Pakets mitgeführt wird: Schemaversion, ID `Autor.Nombre`, Name, Beschreibung, Autor, Semver-Version, Lizenz, Symbol, Typ, Versionsbereich der Engine, Einstiegspunkt der Binärdatei, Abhängigkeiten und Konflikte. Ihr Parsen validiert das Schema, ohne Ausnahmen auszulösen.

| Funktion | Beschreibung |
|---|---|
| `static bool parsear(const std::string & json,ManifiestoMod & salida,std::string & error)` | Parst und validiert das JSON des Manifests: verlangt `esquemaVersion` gleich der aktuellen, die Pflichtfelder `id`, `nombre`, `version`, `tipo` (nur `nativo`) und `puntoEntrada` und validiert die optionalen Felder, den Bereich `versionMotor`, die Abhängigkeiten und die Konflikte. Gibt `true` zurück und füllt `salida` oder gibt `false` mit `error` zurück. |
| `static bool leerDeArchivo(const std::string & ruta,ManifiestoMod & salida,std::string & error)` | Liest die Datei und parst sie mit `parsear`. Gibt `false` mit `error` zurück, wenn sie nicht geöffnet werden kann oder das Manifest ungültig ist. |

## [`Mods/Formato/ManifiestoMod.cpp`](../../FunshiEngineGL/src/Mods/Formato/ManifiestoMod.cpp)

### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `bool leerCadenaObligatoria(const Json & objeto,const char * clave,std::string & destino,std::string & error)` | Liest das Feld `clave` des JSON-Objekts als nicht leere Zeichenkette in `destino`. Gibt `false` mit einer Meldung in `error` zurück, wenn es fehlt, keine Zeichenkette ist oder leer ist. |
| `bool leerCadenaOpcional(const Json & objeto,const char * clave,std::string & destino,std::string & error)` | Existiert das Feld `clave`, wird es nach `destino` kopiert (leer ist zulässig); gibt `false` mit `error` zurück, wenn es keine Zeichenkette ist. Ein fehlendes Feld liefert `true`. |
| `bool idConFormatoValido(const std::string & id)` | Gibt `true` zurück, wenn die id das Format `Autor.Nombre` hat: ein einziger Punkt mit zwei nicht leeren Teilen. |
| `bool parsearOrden(const std::string & texto,DependenciaMod::Orden & salida,std::string & error)` | Übersetzt `ninguno`, `antes` oder `despues` in den Wert von `DependenciaMod::Orden`. Gibt für jeden anderen Text `false` mit `error` zurück. |
| `bool parsearDependencia(const Json & objeto,std::size_t indice,DependenciaMod & salida,std::string & error)` | Übersetzt und validiert eine Abhängigkeit des Manifests: `id` verpflichtend im Format `Autor.Nombre` sowie `versionMin` (semver), `requerida` (boolesch) und `orden` optional. Gibt `false` mit einem `error` zurück, der den Index und das fehlerhafte Feld angibt. |

## [`Mods/Formato/ModVersion.h`](../../FunshiEngineGL/src/Mods/Formato/ModVersion.h)

### `class ModVersion`

Minimale Semver-Version aus drei numerischen Segmenten `X.Y.Z` ohne Prerelease oder Metadaten, mit einer Markierung `valida`, die nur `parsear` setzt. Wird zum Vergleichen von Mod- und Engine-Versionen verwendet.

| Funktion | Beschreibung |
|---|---|
| `static bool parsear(const std::string & texto,ModVersion & salida)` | Parst einen Text `X.Y.Z` mit genau drei numerischen Segmenten und markiert ihn in `salida` als gültig. Gibt `false` zurück, ohne `salida` zu verändern, wenn das Format nicht übereinstimmt. |
| `int comparar(const ModVersion & otra) const` | Vergleicht Segment für Segment, vom höchstwertigen zum niedrigstwertigen: gibt -1 zurück, wenn diese Version kleiner ist, 0, wenn sie gleich sind, und 1, wenn sie größer ist. |
| `bool satisfaceMinimo(const ModVersion & minimo) const` | Gibt `true` zurück, wenn diese Version größer oder gleich `minimo` ist; `false`, wenn eine der beiden ungültig ist. |
| `std::string aTexto() const` | Gibt die Version im Format `X.Y.Z` zurück. |

### `class RangoVersion`

Versionsbereich mit inklusiver unterer Grenze und optionaler exklusiver oberer Grenze, geschrieben als `>=X.Y.Z` oder `>=X.Y.Z <X.Y.Z`.

| Funktion | Beschreibung |
|---|---|
| `static bool parsear(const std::string & texto,RangoVersion & salida)` | Parst einen Bereich aus einem oder zwei durch Leerzeichen getrennten Tokens, `>=X.Y.Z` und optional `<X.Y.Z`. Gibt `false` zurück, ohne `salida` zu verändern, wenn das Format nicht eingehalten wird. |
| `bool contiene(const ModVersion & version) const` | Gibt `true` zurück, wenn die Version größer oder gleich dem Minimum und, falls ein Maximum vorhanden ist, strikt kleiner als dieses ist; ein ungültiger Bereich oder eine ungültige Version ergibt `false`. |
| `std::string aTexto() const` | Gibt die kanonische Darstellung des Bereichs zurück, `>=X.Y.Z` gefolgt von ` <X.Y.Z`, falls er ein Maximum hat. |

## [`Mods/Formato/ModVersion.cpp`](../../FunshiEngineGL/src/Mods/Formato/ModVersion.cpp)

### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `bool parsearSegmento(const std::string & texto,int & salida)` | Parst ein vorzeichenloses dezimales Segment einer Version. Gibt `false` zurück, wenn es leer ist, etwas anderes als Ziffern enthält oder das Maximum von `int` überschreitet. |
| `std::vector<std::string> separarPorEspacios(const std::string & texto)` | Teilt den Text an einem oder mehreren Leerzeichen und gibt die nicht leeren Tokens der Reihe nach zurück. |
| `bool quitarPrefijo(const std::string & token,const std::string & prefijo,std::string & resto)` | Beginnt das Token mit `prefijo` und folgt danach etwas, wird der Rest in `resto` geschrieben und `true` zurückgegeben; andernfalls `false`. |
