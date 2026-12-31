# API-Referenz — Runtime

[Español](Runtime.md) · [English](Runtime.en.md) · [Português](Runtime.pt.md) · [Русский](Runtime.ru.md) · **Deutsch** · [日本語](Runtime.ja.md)

Einstiegspunkte und Ausführungskern des exportierten Spiels, ohne Editorcode. Enthält `NucleoRuntimeJuego` (Laden der Szene, Eingabeaktionen, Aktualisierungs- und Renderzyklus, Pause und Touch-Eingabe), die Desktop-`main` mit GLFW und ImGui und den Start unter Android mit GameActivity und EGL, einschließlich der Extraktion der APK-Assets auf die Festplatte.

Jede Datei von `FunshiEngineGL/src/` wird mit ihren Klassen, Structs, Unions und Enums aufgeführt; unter jedem Typ listet eine Tabelle alle seine Memberfunktionen. Funktionen, die zu keinem Typ gehören (frei, auf Namespace-Ebene oder dateiintern), stehen am Ende jeder Datei.

## [`Runtime/Android/GestorAssetsAndroid.h`](../../FunshiEngineGL/src/Runtime/Android/GestorAssetsAndroid.h)

### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `bool sincronizarAssetsADisco(AAssetManager * manager,const std::string & internalDataPath,const std::string & versionBuild,std::string & directorioDatosOut)` | Extrahiert `assets/Data/` aus der APK nach `internalDataPath/Data/`, wenn sich der Versionsschlüssel (Build-Version plus `funshi_build_id.txt`) vom in `.funshi_version` gespeicherten unterscheidet; kopiert gemäß dem Manifest oder, falls es nicht existiert, eine feste Ordnerliste und schreibt den neuen Schlüssel. Gibt das Datenverzeichnis in `directorioDatosOut` zurück und `false`, wenn Manager oder Pfad fehlen. |

## [`Runtime/Android/GestorAssetsAndroid.cpp`](../../FunshiEngineGL/src/Runtime/Android/GestorAssetsAndroid.cpp)

### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `bool copiarArchivoAsset(AAssetManager * manager,const std::string & rutaAsset,const fs::path & destino)` | Kopiert ein Asset aus dem APK in 64-KiB-Blöcken in die Datei `destino`, wobei die Elternordner erstellt und die Datei gekürzt wird. Gibt `false` zurück, wenn das Asset nicht existiert oder die Datei nicht geöffnet oder geschrieben werden kann. |
| `void copiarDirectorioAsset(AAssetManager * manager,const std::string & dirAsset,const fs::path & dirDestino)` | Kopiert alle vom `AAssetManager` im angegebenen Asset-Verzeichnis aufgeführten Dateien nach `dirDestino`, ohne in Unterverzeichnisse abzusteigen. |
| `bool copiarDesdeManifiesto(AAssetManager * manager,const fs::path & destino,int & copiadosOut)` | Liest `Data/funshi_manifest.txt` aus dem APK und kopiert jeden aufgeführten Pfad (relativ zu `Data/`) nach `destino`, wobei absolute Pfade oder Pfade mit `..` übersprungen werden; legt die kopierte Anzahl in `copiadosOut` ab. Gibt `false` zurück, wenn das Manifest nicht existiert. |

## [`Runtime/Android/MainAndroid.cpp`](../../FunshiEngineGL/src/Runtime/Android/MainAndroid.cpp)

### `struct (anonym)::EstadoAndroid`

Zustand der Android-Anwendung: EGL-Display, -Oberfläche und -Kontext, Größe der Oberfläche, Aktivitäts- und ImGui-Flags, primärer Touch-Zeiger von ImGui, der `NucleoRuntimeJuego` und das entpackte Datenverzeichnis.

### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `bool iniciarEgl(EstadoAndroid & st,ANativeWindow * ventana)` | Initialisiert EGL über dem nativen Fenster mit einer RGBA8-Konfiguration und 24 Bit Tiefe, erstellt die Oberfläche und einen OpenGL-ES-3-Kontext, macht ihn aktuell und liest die Größe der Oberfläche. Gibt `false` zurück, wenn ein Schritt fehlschlägt. |
| `void iniciarImGuiAndroid(EstadoAndroid & st)` | Erstellt den ImGui-Kontext ohne ini- und Log-Dateien, mit der Größe der Oberfläche und dunklem Stil, und initialisiert das OpenGL3-Backend mit `#version 300 es`. Bewirkt nichts, wenn er bereits aktiv war. |
| `void apagarImGuiAndroid(EstadoAndroid & st)` | Fährt das OpenGL3-Backend von ImGui herunter und zerstört dessen Kontext, falls er aktiv war. |
| `void apagarEgl(EstadoAndroid & st)` | Fährt ImGui herunter, gibt den aktuellen Kontext frei, zerstört Kontext und Oberfläche von EGL, beendet das Display und setzt die Handles auf ihre Nullwerte. |
| `void actualizarMargenesSeguros(android_app * app,EstadoAndroid & st)` | Liest die Insets für Bildschirmaussparungen und Systemleisten der `GameActivity` und übergibt dem Kern sichere UI-Ränder, wobei der größte horizontale Rand auf beiden Seiten verwendet wird. |
| `void manejarComando(android_app * app,int32_t cmd)` | Verarbeitet die Befehle des App-Lebenszyklus: beim Erstellen des Fensters werden EGL, das Render-Backend, ImGui und der Kern initialisiert; beim Zerstören wird EGL heruntergefahren; bei Pause und Fortsetzung werden `pausar` und `reanudar` des Kerns aufgerufen. |
| `void procesarEntradaTactil(android_app * app,EstadoAndroid & st)` | Leert die Bewegungsereignisse der `GameActivity`, übersetzt jeden Zeiger in eine `AccionToque` und injiziert ihn in den Kern; der erste gedrückte Zeiger speist zusätzlich die ImGui-Maus, bis er losgelassen oder abgebrochen wird. |
| `JNIEXPORT jint JNICALL JNI_OnLoad(JavaVM * vm,void *)` | JNI-Ladepunkt der Bibliothek: übergibt mit `FUNSHI_JAVA` die JVM der App an `BackendJava`. Gibt `JNI_VERSION_1_6` zurück. |
| `void android_main(android_app * app)` | Einstiegspunkt der Android-App: setzt `FUNSHI_SAVE_DIR`, synchronisiert die Assets auf die Festplatte und führt die Schleife aus, die Looper-Ereignisse, Touch-Eingabe, sichere Ränder, den Frame des Kerns mit ImGui und den Austausch der EGL-buffer verarbeitet, bis das Zerstören der App angefordert wird; beim Verlassen fährt sie den Kern und EGL herunter. |

## [`Runtime/NucleoRuntimeJuego.h`](../../FunshiEngineGL/src/Runtime/NucleoRuntimeJuego.h)

### `class NucleoRuntimeJuego`

Plattformunabhängiger Ausführungskern des exportierten Spiels. Besitzt die `GameScene`, das Laden aus dem Datenverzeichnis mit seinen Eingabeaktionen und seiner Leistungskonfiguration, schreitet jeden Frame voran und zeichnet ihn, verwaltet die Pause im mobilen Lebenszyklus und speist Tastatur und Berührungen in die Szene ein; verwendet vom Android-Start.

| Funktion | Beschreibung |
|---|---|
| `NucleoRuntimeJuego()` | Standardkonstruktor: lässt den Kern ohne Szene, nicht gestartet und ohne Pause. |
| `~NucleoRuntimeJuego()` | Destruktor: ruft `apagar()` auf, um die Simulation zu stoppen, die Skripte zu entladen und die Szene freizugeben. |
| `bool iniciar(const std::string & directorioDatos)` | Deaktiviert das Hot-Reloading der Skripte, erstellt die `GameScene`, liest `JuegoExportado.json`, legt die Asset-Wurzel und die Dimension fest, lädt die Startszene des exportierten Katalogs, die Eingabeaktionen und deren Profil sowie die Leistungskonfiguration und lässt die Szene im gestarteten Spielmodus. Gibt `true` zurück (auch wenn sie bereits gestartet war). |
| `void pasoFrame(float deltaTime,int ancho,int alto)` | Rückt die Simulation der Szene um `deltaTime` vor, löscht den Framebuffer mit der Hintergrundfarbe der Szene und zeichnet sie. Bewirkt nichts, wenn nicht gestartet, pausiert oder die Größe nicht positiv ist. |
| `void pausar()` | Pausiert die Simulation der Szene und setzt die Master- und Musiklautstärke des Audios auf 0. Bewirkt nichts, wenn nicht gestartet oder bereits pausiert. |
| `void reanudar()` | Setzt die Simulation der Szene fort und stellt die Master- und Musiklautstärke auf 1 zurück. Bewirkt nichts, wenn nicht gestartet oder nicht pausiert. |
| `bool pausado() const` | Gibt an, ob der Kern pausiert ist. |
| `void fijarMargenesSegurosUI(float izquierda,float derecha,float arriba,float abajo)` | Übergibt der Szene die sicheren Bildschirmränder in Pixeln für die grafische Oberfläche. |
| `void inyectarTecla(int codigoGlfw,int accion)` | Registriert in der Szene ein Tastaturereignis mit GLFW-Code und -Aktion für die Skripte. |
| `void inyectarToque(int pointerId,AccionToque accion,float x,float y)` | Injiziert ein Touch-Ereignis: Zeiger 0 bewegt zusätzlich die Maus und drückt oder löst die linke Maustaste der Skripte; alle Zeiger werden als virtuelle Eingabe `TOUCH_POINTER_<id>` (1 beim Drücken oder Bewegen, 0 beim Loslassen) und als Ereignis `onToque` bereitgestellt. |
| `void inyectarTactilVirtual(const std::string & id,float valor)` | Setzt den Wert eines durch `id` identifizierten virtuellen Touch-Steuerelements in der Skripteingabe der Szene. |
| `void apagar()` | Löscht den Simulationszustand, entlädt die Skripte und gibt die Szene frei und fährt danach die Skript-Runtime herunter. Tut nichts, wenn sie nicht gestartet war. |
| `bool cierreSolicitado() const` | Gibt an, ob ein Skript das Beenden des Spiels angefordert hat. |
| `GameScene * escena()` | Gibt die Spielszene zurück oder `nullptr`, wenn das Spiel nicht gestartet ist. |
| `const GameScene * escena() const` | Gibt die Spielszene als konstanten Zeiger zurück oder `nullptr`, wenn das Spiel nicht gestartet ist. |

### `enum NucleoRuntimeJuego::AccionToque`

Ereignistyp eines Touch-Zeigers: `Presionar`, `Mover`, `Soltar` oder `Cancelar`.

## [`Runtime/main_juego.cpp`](../../FunshiEngineGL/src/Runtime/main_juego.cpp)

### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `static std::string redirigirSalidaALog(char * argv0)` | Leitet `stdout` und `stderr` des exportierten Spiels in eine Datei `JuegoExportado_<fecha UTC>.log` im ersten beschreibbaren Ordner von `RutasLog::candidatas` um und gibt den Pfad der gewählten Datei zurück. |
| `static int EjecutarJuego(int argc,char * argv[])` | Führt das exportierte Desktop-Spiel aus: leitet die Ausgabe in ein Log um, liest `JuegoExportado.json`, erzeugt das GLFW-Fenster mit OpenGL 3.3 und ImGui, wendet das Symbol an, lädt die Anfangsszene, die Eingabeaktionen und die Leistungseinstellungen, wechselt in den Zustand `Playing` und führt die Aktualisierungs- und Render-Schleife aus, bis das Fenster geschlossen wird; beim Schließen gibt es alle Ressourcen frei. Gibt 0 zurück oder -1, wenn das Fenster nicht erzeugt werden konnte. |
| `int WINAPI WinMain(HINSTANCE,HINSTANCE,LPSTR,int)` | Windows-Einstiegspunkt ohne Konsole: wandelt die UTF-16-Befehlszeile in Argumente in der aktiven Codepage um, ruft `EjecutarJuego` auf und gibt die Kopien frei. Gibt den Code von `EjecutarJuego` zurück. |
| `int main(int argc,char * argv[])` | Einstiegspunkt außerhalb von Windows: delegiert an `EjecutarJuego` und gibt dessen Ergebnis zurück. |
