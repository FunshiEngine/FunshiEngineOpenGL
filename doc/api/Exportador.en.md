# API Reference — Exportador

[Español](Exportador.md) · **English** · [Português](Exportador.pt.md) · [Русский](Exportador.ru.md) · [Deutsch](Exportador.de.md) · [日本語](Exportador.ja.md)

Export of editor projects as standalone games for Linux, Windows (native or cross-compiled with MinGW) and Android. Generates and compiles a CMake or Gradle project with the engine runtime, discovers and precompiles the project's scripts, copies scenes, assets and dependencies, applies icon and digital signature and writes the `JuegoExportado.json` manifest with which the game starts.

Each file of `FunshiEngineGL/src/` is listed with its classes, structs, unions and enums; under each type, a table lists all of its member functions. Functions that do not belong to a type (free, namespace-level or file-internal) are listed at the end of each file.

## [`Exportador/ConfigJuegoExportado.h`](../../FunshiEngineGL/src/Exportador/ConfigJuegoExportado.h)

### `struct ConfigJuegoExportado::Datos`

Contents of the `JuegoExportado.json` manifest that accompanies the exported executable: project name, whether it starts in game mode, project dimension (2D or 3D), identifier of the initial active camera (-1 for automatic selection) and optional icon path relative to the executable.

### Free and internal functions

| Function | Description |
|---|---|
| `inline std::string rutaPorDefecto(const std::string & dirEjecutable)` | Returns the path of `JuegoExportado.json` within the given executable folder, appending the trailing separator if missing. |
| `inline bool leer(const std::string & ruta,Datos & datos)` | Reads the manifest from `ruta` into `datos`; if `modoJuego`, `dimension` or `camaraActivaId` are missing it uses `true`, 3D and -1. Returns `false` if the file does not exist, is not a valid JSON object or does not contain a non-empty project name. |
| `inline bool leer(const std::string & ruta,std::string & proyecto,bool & modoJuego)` | Reads the manifest and returns only the project name and the game mode in the output parameters. Returns `false` in the same cases as the version that receives `Datos`. |
| `inline bool escribir(const std::string & ruta,const Datos & datos)` | Writes the manifest to `ruta` as indented JSON (project, game mode, dimension, active camera and icon if any). Returns `false` if the project is empty or the file cannot be written. |
| `inline bool escribir(const std::string & ruta,const std::string & proyecto,bool modoJuego)` | Writes a manifest with the given project and game mode and the remaining fields at their defaults. Returns `false` if the project is empty or it cannot be written. |

## [`Exportador/DescubrimientoScripts.h`](../../FunshiEngineGL/src/Exportador/DescubrimientoScripts.h)

### `struct ScriptDescubierto`

Project script discovered for export: absolute and relative path of the source, class, language (`cpp`, `java`, `kotlin` or `rust`) and name of the CMake target it is compiled with.

### Free and internal functions

| Function | Description |
|---|---|
| `std::string nombreTargetSeguro(const std::string & rutaRelativa,const std::string & clase)` | Generates a valid and deterministic CMake target name for the pair (relative path, class): `funshi_script_` followed by the hexadecimal FNV-1a hash of the normalized path and the class, and by the sanitized file name. |
| `void extraerReferenciasBinarias(const std::string & rutaArchivo,std::vector<std::pair<std::string,std::string>> & salida)` | Reads a binary scene file (`.db`) or prefab and adds to `salida` the (relative path, class) pairs of each Script component it finds by looking for the binary script marker and validating version, lengths, printable characters and supported extension. It is read-only and does nothing if the file does not open or is too small. |
| `std::vector<ScriptDescubierto> descubrirEnProyecto(const std::string & dirSrcProyecto,const std::string & dirBinariosEscenas)` | Discovers the project's scripts by combining the references from binary scenes and prefabs with the sources under `Scripts/` (and those referenced in other `src` folders). Returns one deterministic entry per (path, class) pair, using the file name as the class if no component references it; returns an empty list if the project folder does not exist. |
| `std::string generarBloqueCMakeScriptsCpp(const std::vector<ScriptDescubierto> & scripts,const std::string & engineSrcNorm,const std::string & dirSrcProyectoNorm,bool objetivoWindows)` | Generates the CMake block that compiles each discovered C++ script as a `MODULE` library in `scripts_bin_cpp/` with C++17, the engine and project include paths, the `FUNSHI_NOMBRE_CLASE` definition and an aggregate `funshi_scripts_export` target. Returns an empty string if there are no C++ scripts. |

## [`Exportador/DescubrimientoScripts.cpp`](../../FunshiEngineGL/src/Exportador/DescubrimientoScripts.cpp)

### Free and internal functions

| Function | Description |
|---|---|
| `std::string aMinusculas(std::string s)` | Returns a copy of `s` with each ASCII character converted to lowercase. |
| `std::string lenguajePorExtension(const std::string & ext)` | Returns the script's language according to its extension, case-insensitively: `"cpp"` for `.cpp`, `.cc` and `.cxx`, `"java"`, `"kotlin"` for `.kt`, `"rust"` for `.rs`, or an empty string if it is not a supported script. |
| `std::string sanitizarIdentificador(const std::string & texto)` | Converts a text into a valid identifier by replacing with `_` every character that is neither alphanumeric nor `_`, and prepends `_` if it ends up empty or starts with a digit. |
| `std::string escaparCMake(std::string ruta)` | Prepares a path to be written in quotes in CMake: converts backslashes to forward slashes and escapes `"` and `$` with a backslash. |
| `std::uint32_t fnv1a32(const std::string & texto)` | Computes the 32-bit FNV-1a hash of the text. |
| `bool esCadenaImprimible(const char * datos,std::size_t len)` | Indicates whether the `len` bytes of `datos` are printable characters (no control characters or DEL). |
| `template<typename T> bool leerValor(const std::vector<char> & buf,std::size_t & pos,T & out)` | Copies `sizeof(T)` bytes from the buffer at `pos` into `out` and advances `pos`. Returns `false` if not enough bytes remain. |
| `void escanearArbolBinarios(const fs::path & raiz,const std::string & extensionEsperada,std::vector<std::pair<std::string,std::string>> & refs)` | Recursively walks `raiz` and, for each regular file with the expected extension, adds to `refs` the script (path, class) references found with `extraerReferenciasBinarias`; does nothing if `raiz` is not a directory. |

## [`Exportador/EstadoExportacion.h`](../../FunshiEngineGL/src/Exportador/EstadoExportacion.h)

### `class EstadoExportacion`

State of the export dialog, which goes through the configuration, export in progress and result phases. Stores the progress, the current stage, the last log line or the final message, and the result (no result yet, success or error) so the interface can display them.

| Function | Description |
|---|---|
| `void iniciar()` | Starts an export: moves to the `Exportando` phase, resets the result to the initial no-result value, sets the progress to 0, the stage to "Iniciando..." and clears the message. |
| `void registrarProgreso(float progreso,const std::string & etapa)` | Records the progress (0 to 1) and, if it is not empty, the current stage. |
| `void registrarLog(const std::string & mensaje)` | Stores the exporter log line as the visible message, replacing the previous one. |
| `void finalizar(bool exito,const std::string & mensaje)` | Switches to the `Resultado` phase with success or error: on success it sets progress to 1 and the stage to "Completado", on error the stage to "Error", and stores the message if it is not empty. |
| `void reiniciar()` | Returns to the configuration phase and discards progress, stage, message and result. |
| `Fase fase() const` | Returns the current phase. |
| `Resultado resultado() const` | Returns the export result. |
| `bool exportando() const` | Indicates whether the export is in progress. |
| `bool terminado() const` | Indicates whether the export finished and is in the result phase. |
| `bool hayMensaje() const` | Indicates whether there is a message to show. |
| `const std::string & mensaje() const` | Returns the current message: the last line of the log or the final message. |
| `float progreso() const` | Returns the export progress between 0 and 1. |
| `const std::string & etapa() const` | Returns the text of the current stage. |

### `enum EstadoExportacion::Fase`

Phase of the export dialog: `Configuracion` (form), `Exportando` (in progress) and `Resultado` (finished, with its final message).

### `enum EstadoExportacion::Resultado`

Result of an export: `Exito`, `Error` or the initial value, which indicates that there is no result yet.

## [`Exportador/ExportadorAndroid.h`](../../FunshiEngineGL/src/Exportador/ExportadorAndroid.h)

### `struct ConfigAndroidExportacion`

Android export options: package name, version code and name, minimum and target SDK, ABIs, orientation, debug or release build, APK or AAB, optional deployment to a device via adb, generation of the Gradle project only, launcher icon, and keystore signing.

### `struct EntornoAndroid`

Detected paths of the Android build environment: SDK root, NDK root and Gradle executable.

| Function | Description |
|---|---|
| `bool tieneSdk() const` | Indicates whether an Android SDK was detected. |
| `bool tieneNdk() const` | Indicates whether an Android NDK was detected. |
| `bool tieneGradle() const` | Indicates whether a Gradle executable was detected. |
| `bool listoParaCompilarApk() const` | Indicates whether the SDK, NDK and Gradle, required to build the APK locally, are available. |

### Free and internal functions

| Function | Description |
|---|---|
| `EntornoAndroid detectarEntorno()` | Detects the Android environment by looking for the SDK in the engine's `Toolchains/android`, in `ANDROID_SDK_ROOT` or `ANDROID_HOME` and in the user's `Android/Sdk` folder; the NDK inside the SDK or in `ANDROID_NDK_HOME` or `ANDROID_NDK_ROOT`; and Gradle in `Toolchains/gradle` or in the `PATH`. Returns the paths found, empty if missing. |
| `bool validarPackageName(const std::string & pkg)` | Validates that the package name has at least two dot-separated segments and that each one is a valid Java identifier (starts with a letter or `_` and only contains alphanumerics or `_`). |
| `std::string buscarApkGenerado(const std::string & directorioSalida,bool preferirDebug=true)` | Looks for the generated `.apk` in `app/build/outputs/apk` of the Gradle project, trying first the debug or release paths according to `preferirDebug` and then any `.apk` in the folder. Returns its path or an empty string. |
| `bool generarProyectoGradle(const std::string & nombreProyecto,const std::string & nombreApp,const std::string & directorioSalida,const std::string & raizEngine,const ConfigAndroidExportacion & cfg,const std::function<void (const std::string &)> & logFn,std::string & errorOut)` | Generates in `directorioSalida` a complete Android project: Gradle files, properties, optional signing and icon, `AndroidManifest.xml`, `MainActivity.kt` with `GameActivity` and a WebView bridge, the NDK `CMakeLists.txt`, and copies scenes, input and performance configuration, assets, scripts, the game manifest and an assets index. Returns `false` with the reason in `errorOut` if the package is not valid or the files cannot be created. |
| `bool exportar(const std::string & nombreProyecto,const std::string & nombreApp,const std::string & directorioSalida,const std::string & raizEngine,const ConfigAndroidExportacion & cfg,const std::string & rutaLog,const std::function<void (const std::string &)> & logFn,const std::function<void (float,const std::string &)> & progresoFn,std::string & errorOut)` | Exports to Android: generates the Gradle project and, if not only the project was requested and the environment has SDK, NDK and Gradle, runs the corresponding Gradle task (`assembleDebug`, `assembleRelease` or `bundleRelease`) and optionally installs and opens the APK on a device. Reports progress through the callbacks and returns `false` with the reason in `errorOut` if any step fails. |

## [`Exportador/ExportadorAndroid.cpp`](../../FunshiEngineGL/src/Exportador/ExportadorAndroid.cpp)

### Free and internal functions

| Function | Description |
|---|---|
| `std::string escaparRutaCMake(const std::string & ruta)` | Returns the path with backslashes replaced by forward slashes for use in CMake. |
| `bool escribirArchivo(const fs::path & ruta,const std::string & contenido)` | Writes `contenido` to `ruta` in binary mode, creating the parent folders. Returns `true` if the write was correct. |
| `std::string rutaPaqueteJava(const std::string & pkg)` | Converts a Java package name (`com.ejemplo.juego`) into its folder path by replacing the dots with `/`. |
| `std::string buscarNdkEnSdk(const fs::path & sdk)` | Looks within `<sdk>/ndk` for the installed NDK versions and returns the path of the last one in alphabetical order, or an empty string if there is none. |
| `std::string buscarGradleEnPath()` | Looks for the Gradle executable in the folders of the `PATH` variable (`gradle.bat`, `gradle.cmd` or `gradle.exe` on Windows and `gradle` on other systems) and returns its path, or an empty string. |
| `std::string buscarGradleEnDir(const fs::path & raiz)` | Looks for the Gradle executable in `<raiz>/bin` or, if it is not there, in the `bin` of the most recent subfolder in alphabetical order. Returns its path or an empty string. |
| `std::string buscarJdkEnDir(const fs::path & raiz)` | Returns the folder of a JDK (the one containing `bin/javac`) that is `raiz` or one of its direct subfolders, or an empty string if it does not find it. |
| `std::string buscarJdkCompatibleGradle()` | Looks for a Gradle-compatible JDK: first the one managed by the engine in `Toolchains/jdk` and, outside Windows, the usual system paths for JDK 17 and 21. Returns the JDK folder or an empty string. |
| `std::string orientacionManifest(const std::string & orientacion)` | Translates the configured orientation to the Android manifest's `screenOrientation` value: `"portrait"`, `"fullSensor"` for `"sensor"` and `"sensorLandscape"` in any other case. |

## [`Exportador/ExportarEscenas.h`](../../FunshiEngineGL/src/Exportador/ExportarEscenas.h)

### `struct ExportarEscenas::Resultado`

Result of copying the scenes to an export: number of scenes copied and active camera of the initial scene (-1 if unknown).

### Free and internal functions

| Function | Description |
|---|---|
| `bool copiar(const std::string & nombreProyecto,const std::string & carpetaScenes,const std::function<void (const std::string &)> & log,Resultado & out,std::string & error)` | Copies each saved scene of the project to `<carpetaScenes>/<id>/` (`Scene.db` and the `SceneDir` folder) and writes the exported scene index with their active cameras. Skips unsaved scenes with a warning; returns `false` with the reason in `error` if the initial scene has no files or any copy or write fails. |

## [`Exportador/ExportarEscenas.cpp`](../../FunshiEngineGL/src/Exportador/ExportarEscenas.cpp)

### Free and internal functions

| Function | Description |
|---|---|
| `std::map<std::string,int> camarasDelProyecto(const std::string & nombreProyecto)` | Returns, from the project's saved configuration, the active camera of each scene by identifier, using the open scene's fields for that scene. |

## [`Exportador/GameExporter.h`](../../FunshiEngineGL/src/Exportador/GameExporter.h)

### `class GameExporter`

Standalone game exporter: depending on the platform it generates a CMake project (with a persistent cache), compiles the engine runtime, the game and its C++ scripts, and packages the executable, assets, scenes, dependencies, icon, signature and manifest into the output folder; for Android it delegates to `ExportadorAndroid`. It runs on the engine thread pool or on its own thread and reports through callbacks.

| Function | Description |
|---|---|
| `static std::vector<Plataforma> plataformasDisponibles()` | Returns the platforms that can be exported to from the current system: Windows and Android on Windows; Linux, Windows (cross-compiled with MinGW) and Android elsewhere. |
| `static const char * etiquetaPlataforma(Plataforma plataforma)` | Returns the platform label for the dialog's menu, localized for Linux and Windows according to the host system. |
| `explicit GameExporter(const Config & cfg)` | Constructor: copies the configuration and fills in the project name from its path, or the path from the name, if one of the two is missing. |
| `~GameExporter()` | Destructor: waits for the current export to finish, either by joining its own thread or by waiting on the condition variable if it runs in the thread pool. |
| `void iniciar()` | Launches the export in the background without blocking the editor: waits for a previous export to finish, resets the state and queues `runExportacion` in the thread pool if configured (finishing with an error if it does not accept it) or runs it on its own thread. |
| `bool haTerminado() const` | Indicates whether the export has finished; used to query the state from the editor. |
| `std::string mensajeFinal() const` | Returns the export's final message, empty until it finishes; takes the state mutex. |
| `void setMotorHilos(MotorHilos * motor)` | Assigns the engine's thread pool on which the export runs; without a pool its own thread is used. |
| `static std::vector<std::string> directoriosDeDependencias(const std::string & buildDir,bool windows)` | Returns the folders in which to look for the game's DLLs: that of the compiler the engine was built with, those in the `PATH`, those in the build directory and the usual Linux library folders. |
| `static bool esDllDelSistema(const std::string & dll)` | Indicates whether the DLL is part of Windows (list of system libraries, `opengl32.dll`, `dbghelp.dll` and `api-ms-win-*` sets) and is therefore not copied; compares case-insensitively. |
| `static std::string buscarDependencia(const std::vector<std::string> & directorios,const std::string & dll)` | Returns the first path among the given folders where the DLL exists, or an empty string if it does not find it. |
| `static std::vector<std::pair<std::string,std::string>> cierreDeDependencias(const std::string & rutaEjecutable,const BuscadorDll & buscador)` | Computes the executable's dependency closure: reads its PE imports and, recursively, those of each DLL found, skipping system and repeated ones. Returns pairs (DLL name, source path), with an empty path if it was not found. |
| `static std::string rutaLogExportacion()` | Reserves and returns the path of this export's trace file (`Exportacion_<fechaUTC>.log`, with a numeric suffix if it already exists) in the engine's logs folder, creating it empty. Returns an empty string if it cannot create any folder. |
| `static std::string directorioBuildTemporal()` | Creates and returns a unique build directory `funshi_export_<fechaUTC>_<n>` in the system's temporary folder, reserving it with an atomic creation. |
| `void runExportacion()` | Runs `runExportacionInterna` catching any exception and, if one occurs, finishes the export with an error message. |
| `void runExportacionInterna()` | Performs the export: creates the trace, validates icon and signature, and for Android delegates to `ExportadorAndroid::exportar`; for desktop it discovers the scripts, prepares the build cache, generates the CMake project, compiles the runtime and the game, copies assets and dependencies and packages the distribution, reporting progress and calling `finalizar` with the result. |
| `bool generarProyectoCMake(const std::string & buildDir)` | Writes to `buildDir` the game's `CMakeLists.txt` (only if it changed) from a template with the engine runtime in Release, the Java, web interface and CEF options, the executable with its icon and the C++ scripts, and the MinGW toolchain file if cross-compiling to Windows. Returns `false` if it cannot find the engine root or cannot write. |
| `bool compilarEngineRuntime(const std::string & buildDir)` | Configures the project with CMake (with Ninja and ccache if available and the cache is new, and the MinGW toolchain when cross-compiling) and builds the `funshi_engine` target, sending the output to the trace. Returns `true` if both processes finish successfully. |
| `bool compilarJuego(const std::string & buildDir)` | Builds the game executable target and, if there are C++ scripts, the `funshi_scripts_export` target, in parallel and with the output in the trace. Returns `false` if the build fails. |
| `bool copiarAssetsYDependencias(const std::string & buildDir)` | Copies to the output folder what the game needs: scenes, `InputActions.json`, `Rendimiento.json`, the project's assets incrementally, the Canvas text font with its license, the runtime dependencies and, if Kotlin scripts are used, the Kotlin standard library. Returns `false` if copying scenes or assets fails. |
| `bool copiarDependenciasRuntime(const std::string & buildDir)` | Copies the libraries the game needs: on Windows the dependency closure of the executable and the C++ scripts next to the `.exe`, and on Linux a fixed set of `.so` files in `lib/`. Reports in the trace those it cannot find or copy and returns `true`. |
| `bool empaquetarScriptsPrecompilados(const std::string & buildDir)` | Copies the binaries of the precompiled C++ scripts to `scripts_bin/cpp/` in the output and writes the precompiled scripts manifest with their runtime version and platform. Returns `false` if any binary is missing or a copy or write fails. |
| `bool empaquetarDistribucion(const std::string & buildDir)` | Copies the executable to the output folder (stripping symbols with `strip` on Linux), packages the precompiled scripts, copies the icon and generates the `.desktop` launcher on Linux, signs the executable if enabled and writes `JuegoExportado.json` with the dimension and camera of the initial scene. Returns `false` if any mandatory step fails. |
| `std::string obtenerExtensionEjecutable() const` | Returns the file name of the game executable, with `.exe` if the platform is Windows. |
| `void log(const std::string & msg)` | Logs an export message: sends it to the `onLog` callback, prints it to standard output and appends it to the trace file if it exists. |
| `void progreso(float p,const std::string & etapa)` | Reports the progress and the current stage to the `onProgreso` callback, if it exists. |
| `void finalizar(bool ok,const std::string & msg)` | Ends the export: stores the success and the final message (with the trace path), marks the export as finished, invokes `onFinalizado`, marks the export as not in progress and notifies those waiting on the condition variable. |

### `enum GameExporter::Plataforma`

Target platform of the export: `Linux`, `Windows` or `Android`.

### `struct GameExporter::Config`

Configuration of an export: project path and name, name of the executable and of the exported folder, platform, output directory, icon, signature, Android options, and the log, progress and completion callbacks.

## [`Exportador/GameExporter.cpp`](../../FunshiEngineGL/src/Exportador/GameExporter.cpp)

### Free and internal functions

| Function | Description |
|---|---|
| `bool hostEsWindows()` | Indicates whether the engine was compiled for Windows, which is the host system where it runs. |
| `std::string raizDelEngine()` | Returns the engine's source root for the export project: the one defined at build time (`FUNSHI_ENGINE_SOURCE_DIR`) if it contains `CMakeLists.txt` or, otherwise, the one found by `RaizEngine::buscar` going up from the executable's folder, with forward slashes. |
| `bool proyectoUsaInterfazHtml(const std::string & nombreProyecto)` | Indicates whether the project's `src` folder contains any `.html` or `.htm` file, that is, whether the game uses HTML interfaces. |
| `void copiarRuntimeCef(const std::string & salida)` | Copies to the output folder the CEF runtime files present next to the editor executable (libraries, data and resource packs) and the `locales` folder. |
| `bool copiarArchivoIncremental(const fs::path & src,const fs::path & dst,std::error_code & ec)` | Copies `src` to `dst` only if the target does not exist or differs in size or modification date, creating the folders and preserving the original date. Returns `false` if the copy fails. |
| `bool esNombreExcluidoExport(const std::string & nombre,bool omitirScriptsDir)` | Indicates whether a file or folder must be excluded from the export: empty names, `.git`, `.svn`, `.DS_Store`, simulation folders, `.tmp` and `.bak` files, and `Scripts` if `omitirScriptsDir` is `true`. |
| `bool copiarArbolIncremental(const fs::path & raizSrc,const fs::path & raizDst,bool omitirScriptsDir,std::string & errorOut)` | Incrementally copies the `raizSrc` tree to `raizDst`, skipping excluded names (the `Scripts` folder only at the first level if requested). Returns `true` if there is no source or all files were copied, and `false` with the reason in `errorOut` if a copy fails. |
| `bool escribirSiCambio(const fs::path & ruta,const std::string & contenido)` | Writes `contenido` to `ruta` only if the file does not exist or its content differs, so as not to alter its modification date. Returns `false` if it cannot write. |
| `bool existeHerramientaEnPath(const char * nombre)` | Indicates whether an executable with that name (or with `.exe` on Windows) exists in any folder of the `PATH`. |
| `std::string flagParalelismoBuild()` | Returns the `-j<n>` option to build in parallel with as many jobs as hardware threads (at least 1). |
| `std::string directorioBuildPersistente(GameExporter::Plataforma plataforma,bool usaHtml,bool habilitarCef,bool usaJava)` | Returns the persistent build cache folder inside `CacheExportacion`, whose name combines the platform and whether web interfaces, CEF and Java are used. |
| `void reemplazarTodo(std::string & texto,const std::string & busqueda,const std::string & reemplazo)` | Replaces in `texto` all occurrences of `busqueda` with `reemplazo`; does nothing if `busqueda` is empty. |

## [`Exportador/IconoYFirmaExportacion.h`](../../FunshiEngineGL/src/Exportador/IconoYFirmaExportacion.h)

### `struct ConfigIconoExportacion`

Icon configuration of the exported game: path to a `.png`, `.ico`, `.jpg` or `.bmp` image (empty for no icon). On Windows it is embedded in the `.exe`, on Linux it is copied next to the binary with a `.desktop` launcher, and on Android it is installed in the `mipmap` resources.

### `struct ConfigFirmaExportacion`

Digital signature configuration of the exported game: on Windows a password-protected PKCS#12 certificate and a timestamp server for Authenticode, on Linux a GPG key for the detached signature, and on Android a keystore with passwords and alias for release signing.

### Free and internal functions

| Function | Description |
|---|---|
| `bool validarIcono(const ConfigIconoExportacion & icono,bool esAndroid,std::string & errorOut)` | Validates the icon: an empty path is valid; otherwise the file must exist and be a readable PNG on Android, or a valid `.ico` or a readable image on desktop. Returns `false` with the reason in `errorOut` if it does not comply. |
| `bool validarFirma(bool esWindows,bool esAndroid,const ConfigFirmaExportacion & firma,std::string & errorOut)` | Validates the signing configuration if enabled: on Android it requires an existing keystore and an alias, on Windows an existing certificate and on Linux nothing. Returns `false` with the reason in `errorOut` if something is missing. |
| `bool esArchivoIcoValido(const std::string & ruta)` | Indicates whether the file starts with a valid Windows icon header (reserved 0, type 1 and at least one image). |
| `bool generarArchivoIco(const std::string & rutaOrigen,const std::string & rutaDestinoIco,std::string & errorOut)` | Generates a 32-bit BGRA Windows `.ico` from an image, scaling it so it does not exceed 256 × 256, or copies the file if it is already a valid `.ico`. Returns `false` with the reason in `errorOut` if the image does not exist, cannot be loaded or the result cannot be written. |
| `bool generarArchivoRcIcono(const std::string & nombreArchivoIco,const std::string & rutaRcDestino,std::string & errorOut)` | Writes the Windows resource script (`.rc`) that links the given icon to the executable. Returns `false` with the reason in `errorOut` if it cannot create the file. |
| `bool escribirLanzadorLinuxDesktop(const std::string & directorioSalida,const std::string & nombreApp,const std::string & nombreEjecutable,const std::string & nombreArchivoIcono,std::string & errorOut)` | Writes to the output folder a `<ejecutable>.desktop` launcher with the application name, the absolute paths of the binary, the working folder and the icon, and gives it execute permissions. Returns `false` with the reason in `errorOut` if it cannot write it. |
| `bool instalarIconoAndroid(const std::string & rutaIconoPng,const std::string & directorioRes,std::string & errorOut)` | Copies the PNG icon as `ic_launcher.png` and `ic_launcher_round.png` into each density `mipmap-*` folder inside `directorioRes`. Returns `false` with the reason in `errorOut` if the icon does not exist or any copy fails. |
| `bool firmarEjecutableWindows(const std::string & rutaExe,const ConfigFirmaExportacion & firma,const std::string & rutaLog,std::string & errorOut)` | Signs a Windows executable with Authenticode, using `signtool` on Windows or `osslsigncode` on other systems (on a temporary file that then replaces the original), with the configured certificate, password and timestamp. Returns `false` with the reason in `errorOut` if the signature is not valid, the tool is missing or the process fails. |
| `bool firmarEjecutableLinux(const std::string & rutaExe,const ConfigFirmaExportacion & firma,const std::string & rutaLog,std::string & errorOut)` | Signs a Linux executable by writing `<exe>.sha256` with its SHA-256 digest and `<exe>.asc` with a detached GPG signature, using the configured key or the default one. Returns `false` with the reason in `errorOut` if the executable or `gpg` is missing, or if any step fails. |
| `bool calcularSha256Archivo(const std::string & rutaArchivo,std::string & hexOut,std::string & errorOut)` | Computes the SHA-256 of the file by reading it in 8 KiB blocks and returns it in `hexOut` in lowercase hexadecimal. Returns `false` with the reason in `errorOut` if it cannot open the file. |

## [`Exportador/IconoYFirmaExportacion.cpp`](../../FunshiEngineGL/src/Exportador/IconoYFirmaExportacion.cpp)

### `class IconoYFirmaExportacion::(anonymous)::Sha256`

SHA-256 implementation (FIPS 180-4) that processes data in 64-byte blocks and produces the digest in hexadecimal; it is used to generate `.sha256` files without external tools.

| Function | Description |
|---|---|
| `void actualizar(const std::uint8_t * datos,std::size_t largo)` | Appends bytes to the current block and compresses each complete 64-byte block, updating the total number of bits processed. |
| `std::string finalizarHex()` | Applies the final padding with the total length in bits, compresses the last blocks and returns the 256-bit digest as 64 lowercase hexadecimal characters. |
| `static std::uint32_t rotr(std::uint32_t x,std::uint32_t n)` | Returns `x` rotated right by `n` bits. |
| `void comprimir(const std::uint8_t * b)` | Applies the SHA-256 compression function to a 64-byte block: expands the block to 64 words, runs the 64 rounds and adds the result to the state. |

### Free and internal functions

| Function | Description |
|---|---|
| `std::string extensionMinusculas(const std::string & ruta)` | Returns the path's extension in lowercase, including the dot. |
| `void escribirU16LE(std::vector<std::uint8_t> & out,std::uint16_t v)` | Appends a 16-bit little-endian integer to the vector. |
| `void escribirU32LE(std::vector<std::uint8_t> & out,std::uint32_t v)` | Appends a 32-bit little-endian integer to the vector. |
| `std::string buscarEnPath(const std::vector<std::string> & nombres)` | Searches the `PATH` folders for the first file that matches any of the given names and returns its path, or an empty string. |

## [`Exportador/ImportacionesPE.h`](../../FunshiEngineGL/src/Exportador/ImportacionesPE.h)

### `class ImportacionesPE`

Reader of the import table of a Windows PE executable that obtains the names of the DLLs it depends on, so that the exporter copies them next to the game. It only reads the file and does not depend on the platform.

| Function | Description |
|---|---|
| `static std::vector<std::string> leer(const std::string & rutaEjecutable)` | Reads the whole file and returns the names of the DLLs it imports, without repetition and in file order; returns an empty list if it cannot be read. |
| `static std::vector<std::string> leer(const std::vector<unsigned char> & datos)` | Parses the bytes of a PE32 or PE32+ executable (DOS, PE and optional headers, sections and import descriptors) and returns the names of the imported DLLs without repetition. Returns an empty list if it is not a valid PE or has no import table. |

## [`Exportador/ImportacionesPE.cpp`](../../FunshiEngineGL/src/Exportador/ImportacionesPE.cpp)

### `struct (anonymous)::Seccion`

Section of a PE executable with its virtual address and size and its position and size in the file, used to convert virtual addresses into offsets.

### Free and internal functions

| Function | Description |
|---|---|
| `std::uint16_t leerU16(const std::vector<unsigned char> & datos,std::size_t offset,bool & ok)` | Reads a little-endian 16-bit integer at `offset`; if it goes out of the buffer it sets `ok` to `false` and returns 0. |
| `std::uint32_t leerU32(const std::vector<unsigned char> & datos,std::size_t offset,bool & ok)` | Reads a little-endian 32-bit integer at `offset`; if it goes out of the buffer it sets `ok` to `false` and returns 0. |
| `bool rvaAOficio(const std::vector<Seccion> & secciones,std::uint32_t rva,std::size_t & offset)` | Converts a relative virtual address (RVA) into a file offset using the section that contains it. Returns `false` if the RVA does not fall in any section or lies outside the on-disk data. |
| `std::string leerCadena(const std::vector<unsigned char> & datos,std::size_t offset)` | Returns the null-terminated ASCII string that starts at `offset`, or up to the end of the data. |

## [`Exportador/PrecondicionesExportacion.h`](../../FunshiEngineGL/src/Exportador/PrecondicionesExportacion.h)

### Free and internal functions

| Function | Description |
|---|---|
| `bool comprobar(const std::string & nombreProyecto,const std::string & rutaProyecto,std::string & error)` | Checks that an export can be launched: there must be a project name and its folder must exist. Returns `false` with the reason in `error` otherwise. |

## [`Exportador/RaizEngine.h`](../../FunshiEngineGL/src/Exportador/RaizEngine.h)

### Free and internal functions

| Function | Description |
|---|---|
| `inline bool esRaiz(const std::string & dir,const std::function<bool (const std::string &)> & existe)` | Indicates whether the directory is the root of the engine sources, that is, whether it contains `CMakeLists.txt` and `src/main.cpp` according to the received `existe` function. |
| `inline std::string buscar(const std::string & dirInicial,const std::function<bool (const std::string &)> & existe)` | Climbs from `dirInicial` through the parent directories, at most 32 levels, until it finds the engine root. Returns its path or an empty string if it does not find it. |

## [`Exportador/RutasExportacion.h`](../../FunshiEngineGL/src/Exportador/RutasExportacion.h)

### Free and internal functions

| Function | Description |
|---|---|
| `inline bool esSoloEditor(const std::string & rutaRelativa)` | Indicates whether the relative path belongs only to the editor and must not be exported: `Memory/Interfaces/`, `Memory/ConfiguracionProyecto.json` and `Memory/imgui.ini`. |
| `inline std::vector<std::pair<std::string,std::string>> rutasDatosProyecto(const std::string & nombreProyecto,const std::string & directorioSalida)` | Returns the (source, destination) pairs of the project data copied to the export: the project folder to `<salida>/FunshiEngine-DATA/Proyects/<nombre>`. |
| `inline std::string directorioScriptsProyecto(const std::string & nombreProyecto)` | Returns the project's script sources folder, delegating to `EditorConfig::directorioScripts`. |
| `inline std::string nombreProyectoDesdeRuta(const std::string & rutaProyecto)` | Returns the project name from its path, which is the last component after the final separator, or the full path if it has no separator. |
