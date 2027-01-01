# API Reference — Toolchains

[Español](Toolchains.md) · **English** · [Português](Toolchains.pt.md) · [Русский](Toolchains.ru.md) · [Deutsch](Toolchains.de.md) · [日本語](Toolchains.ja.md)

Management of the external tools the engine uses to export, compile scripts and test on Android. Detects on disk and in the `PATH` the JDK, the Android SDK and NDK, Gradle, Kotlin, Rust, the emulator and scrcpy, downloads and installs them into the `Toolchains` folder of the engine data on background threads with logging and space verification, and launches the emulator, scrcpy or APK deployment.

Each file of `FunshiEngineGL/src/` is listed with its classes, structs, unions and enums; under each type, a table lists all of its member functions. Functions that do not belong to a type (free, namespace-level or file-internal) are listed at the end of each file.

## [`Toolchains/CatalogoToolchains.h`](../../FunshiEngineGL/src/Toolchains/CatalogoToolchains.h)

### `enum IdToolchain`

Identifier of each manageable toolchain: `AndroidExport`, `EscritorioNativo`, `ScriptingJava`, `ScriptingKotlin`, `ScriptingRust`, `AndroidEmulator` and `Scrcpy`; `Total` indicates the count.

### `enum CategoriaToolchain`

Category of a toolchain in the interface: `Exportacion`, `Scripting` or `PruebasYEntorno`.

### `enum EstadoToolchain`

Installation state of a toolchain: `NoInstalado`, `Incompleto` or `Listo`.

### `struct SubDependenciaToolchain`

Individual component required by a toolchain: name, whether it is installed, whether it is mandatory, path found, and a brief description.

### `struct EstadoSistemaToolchain`

Result of scanning a toolchain: identifier, key, title, description, license, category, state, summary, base path, log path, required space in MB, whether it can be installed or updated from the engine, and the list of subdependencies.

### `struct ResultadoEspacioDisco`

Result of checking the disk space: whether it could be queried, whether it is enough, available and required MB, path queried, and message for the user.

### `struct DispositivoAndroid`

Android device listed by `adb`: serial number, state (`device`, `offline`, `unauthorized`), model, and whether it is an emulator.

### Free and internal functions

| Function | Description |
|---|---|
| `inline const char * claveDeToolchain(IdToolchain id)` | Returns the textual key of the toolchain (`android`, `desktop`, `java`, `kotlin`, `rust`, `emulator` or `scrcpy`), or `desconocido`. |
| `inline bool toolchainDesdeClave(const std::string & clave,IdToolchain & out)` | Interprets a toolchain key, with aliases such as `android_export`, `jdk`, `kotlinc`, `rustc` or `avd`, and writes it into `out`. Returns `false` if it is not recognized. |
| `inline const char * textoEstadoToolchain(EstadoToolchain e)` | Returns the readable text of the status: `No instalado`, `Incompleto` or `Listo`. |
| `inline std::uint64_t espacioRequeridoMBDeToolchain(IdToolchain id)` | Returns the minimum recommended free space in MB to download and extract the toolchain (0 for the desktop one). |
| `inline std::string formatearTamanoMB(std::uint64_t mb)` | Formats an amount of MB as text: in GB with one decimal from 1024 MB, or in MB below that. |

## [`Toolchains/ConsultaDispositivosAdb.h`](../../FunshiEngineGL/src/Toolchains/ConsultaDispositivosAdb.h)

### `class ConsultaDispositivosAdb`

Runs the device query (`adb devices`) on `MotorHilos` and leaves the result for the window to collect in a later frame. A request made while another query is running does not launch a second one in parallel: the running one is repeated when it finishes, so the last collected result is later than the last request. If the pool does not accept the task, the query runs on the requesting thread.

| Function | Description |
|---|---|
| `explicit ConsultaDispositivosAdb(Consulta consulta,MotorHilos * hilos=nullptr)` | Stores the function that lists the devices and the pool to run it on; with a null `hilos` it uses `MotorHilos::compartido()`. |
| `ConsultaDispositivosAdb(const ConsultaDispositivosAdb &) = delete` | Deleted copy constructor: `ConsultaDispositivosAdb` cannot be copied. |
| `ConsultaDispositivosAdb & operator =(const ConsultaDispositivosAdb &) = delete` | Deleted copy assignment operator: `ConsultaDispositivosAdb` cannot be copied. |
| `void solicitar()` | Requests a new query: if one is running, marks it to be repeated when it finishes; otherwise it enqueues it on the pool or, if it cannot be enqueued, runs it right away. |
| `bool recoger(std::vector<DispositivoAndroid> & destino)` | If a result arrived that has not been collected yet, moves it into `destino` and returns `true`; otherwise leaves `destino` unchanged and returns `false`. |
| `bool enCurso() const` | Indicates whether there is a requested query that has not finished yet. |
| `bool huboResultado() const` | Indicates whether at least one result has already been collected. |
| `static void correr(const std::shared_ptr<Estado> & estado,const Consulta & consulta)` | Runs the query and publishes the result under the state mutex; if another request arrived meanwhile, runs it again before clearing the running mark. |

### `struct ConsultaDispositivosAdb::Estado`

State shared between `ConsultaDispositivosAdb` and the pool task: mutex, flags for query running, pending repetition, new result and result already collected, and the devices of the last result.

## [`Toolchains/GestorToolchains.h`](../../FunshiEngineGL/src/Toolchains/GestorToolchains.h)

### `class GestorToolchains`

Toolchain manager: detects the state of each toolchain, resolves the paths of `adb`, the emulator, scrcpy, `sdkmanager` and `avdmanager`, checks the disk space, and installs or updates each toolchain on its own thread, allowing several simultaneous installations with per-toolchain progress, cancellation and log. Serializes with a mutex the access to the shared JDK and Android SDK folders and exposes a global instance.

| Function | Description |
|---|---|
| `GestorToolchains()` | Creates the manager using the toolchains directory of `ProjectPaths` as root. |
| `explicit GestorToolchains(std::string raizToolchains)` | Creates the manager with the given toolchains root and initializes each task slot with its toolchain. |
| `~GestorToolchains()` | Requests cancellation of all tasks and waits for their threads to finish. |
| `GestorToolchains(const GestorToolchains &) = delete` | Deleted copy constructor: `GestorToolchains` cannot be copied. |
| `GestorToolchains & operator =(const GestorToolchains &) = delete` | Deleted copy assignment operator: `GestorToolchains` cannot be copied. |
| `static GestorToolchains & global()` | Returns the global instance of the manager, created the first time. |
| `const std::string & raizToolchains() const` | Returns the root folder where the toolchains are installed. |
| `std::vector<EstadoSistemaToolchain> escanearTodo() const` | Scans the seven toolchains and returns their status. |
| `EstadoSistemaToolchain escanear(IdToolchain id) const` | Synchronously detects on disk and in the `PATH` the toolchain's subdependencies, fills in title, description, license, category, paths and summary, and computes the status and the space required to install or update it. |
| `std::string rutaAdb() const` | Returns the path of `adb` in the SDK's `platform-tools` or in the `PATH`, or an empty string. |
| `std::string rutaEmulator() const` | Returns the path of the emulator executable in the SDK or in the `PATH`, or an empty string. |
| `std::string rutaScrcpy() const` | Returns the path of scrcpy in the managed `scrcpy` folder or in the `PATH`, or an empty string. |
| `std::string rutaSdkManager() const` | Returns the path of `sdkmanager` within the SDK's `cmdline-tools` or in the `PATH`, or an empty string. |
| `std::string rutaAvdManager() const` | Returns the path of `avdmanager` within the SDK's `cmdline-tools` or in the `PATH`, or an empty string. |
| `std::string rutaAvdHome() const` | Returns the virtual devices folder `android/avd` within the toolchains root. |
| `std::string rutaLogDe(IdToolchain id) const` | Returns the path of the toolchain's download log file: `logs/descarga_<clave>.log` within the root. |
| `std::string leerLogDe(IdToolchain id,std::size_t maxBytes=65536) const` | Returns at most the last `maxBytes` of the toolchain's log, or an empty string if it does not exist. |
| `bool limpiarLogDe(IdToolchain id) const` | Empties the toolchain's log file if it exists; returns `false` if it could not be truncated. |
| `static std::uint64_t espacioRequeridoMB(IdToolchain id)` | Returns the recommended space in MB for the toolchain according to the catalog. |
| `std::uint64_t espacioRequeridoParaInstalacionMB(IdToolchain id,bool actualizar=false) const` | Estimates the space in MB required to install or update the toolchain according to what is already present (JDK, tools, platform 34, NDK, Gradle or system image). |
| `std::uint64_t espacioLibreMB() const` | Returns the free MB on the disk of the toolchains root, or 0 if it could not be queried. |
| `static ResultadoEspacioDisco verificarEspacioEnRuta(const std::string & ruta,std::uint64_t requeridoMB)` | Queries the available space on the disk of `ruta` (or of the first existing ancestor) and compares it with `requeridoMB`, building the corresponding message; if it cannot be queried, returns the result as unverified and sufficient. |
| `ResultadoEspacioDisco verificarEspacioPara(IdToolchain id,bool actualizar=false) const` | Verifies that there is space to install the toolchain, adding the space reserved by the other active installations. |
| `static std::vector<DispositivoAndroid> parsearSalidaAdbDevices(const std::string & salida)` | Parses the output of `adb devices -l` and returns the devices with serial, state, model and whether they are emulators, ignoring headers and service lines. |
| `std::vector<DispositivoAndroid> listarDispositivosAdb() const` | Runs `adb devices -l` dumping the output to a temporary file of its own inside `logs` (named with the process id and a sequence number), deletes it after reading it and returns the devices found; returns an empty list if there is no `adb` or the command fails. |
| `bool iniciarInstalacion(IdToolchain id,bool actualizar=false)` | Starts, on a new thread, the installation or update of the toolchain, reserving the estimated space and recording the result in its log and its state. Returns `false` if the identifier is not valid or there is already an active task for it. |
| `bool instalarSincronico(IdToolchain id,bool actualizar,std::string & mensajeOut,std::vector<std::string> * logOut=nullptr)` | Starts the installation, waits for it to finish and returns whether it succeeded, with the final message in `mensajeOut` and optionally the log lines in `logOut`. |
| `void cancelarTarea()` | Flags all tasks to be cancelled. |
| `void cancelarTarea(IdToolchain id)` | Flags the task of the given toolchain to be cancelled. |
| `EstadoTarea estadoTarea(IdToolchain id) const` | Returns a copy of the toolchain task's state, read under the mutex. |
| `std::vector<EstadoTarea> estadosTareas() const` | Returns the state of the active or finished tasks. |
| `bool tieneTareaActiva(IdToolchain id) const` | Returns `true` if there is an active task for the toolchain. |
| `bool tieneAlgunaTareaActiva() const` | Returns `true` if there is any active task. |
| `std::size_t cantidadTareasActivas() const` | Returns the number of active tasks. |
| `std::uint64_t espacioReservadoActivoMB() const` | Returns the sum of the space in MB reserved by the active tasks. |
| `bool lanzarEmulador(const std::string & avd=kNombreAvdPorDefecto,std::string * errorOut=nullptr)` | Launches the emulator in the background with the given virtual device, first adjusting its `config.ini` (2048 MB data partition and GPU enabled) and redirecting the output to a log. Returns `false` with the reason in `errorOut` if the emulator is not installed. |
| `bool lanzarScrcpy(const std::string & serial=std::string (),std::string * errorOut=nullptr)` | Launches scrcpy in the background, optionally for the `serial` device and with the `adb` path in the environment. Returns `false` with the reason in `errorOut` if it is not installed. |
| `bool desplegarApkEnDispositivo(const std::string & rutaApk,const std::string & packageName,const std::string & serial,std::string & mensajeOut)` | Installs the APK with `adb install -r` on the given device and, if there is a package name, launches its `MainActivity`. Returns `false` with the reason in `mensajeOut` if there is no `adb`, the APK does not exist or the installation fails. |
| `static std::string urlAndroidCmdlineTools()` | Returns the download URL of the Android Command-Line Tools for the current platform. |
| `static std::string urlGradlePortable()` | Returns the download URL of Gradle 8.7. |
| `static std::string urlJdk17Portable()` | Returns the download URL of Adoptium's JDK 17 for the current platform. |
| `static std::string urlKotlinPortable()` | Returns the download URL of the Kotlin 2.0.21 compiler. |
| `static std::string urlScrcpyPortable()` | Returns the download URL of scrcpy 5.0.1 for the current platform. |
| `static std::size_t indiceDe(IdToolchain id)` | Returns the toolchain slot index, or 0 if it is out of range. |
| `void unirHilo(IdToolchain id)` | Waits for the toolchain's thread to finish, if it exists, without holding the mutex during the wait. |
| `void unirTodosLosHilos()` | Waits for all installation threads to finish, without holding the mutex during the wait. |
| `bool cancelado(IdToolchain id) const` | Returns `true` if cancellation of the toolchain task was requested. |
| `void registrarLog(IdToolchain id,const std::string & linea)` | Adds a line to the task's in-memory log, keeping the last 200. |
| `void registrarLogArchivo(IdToolchain id,const std::string & logPath,const std::string & linea)` | Adds the line to the in-memory log and appends it to the log file, creating its folder if needed. |
| `void iniciarArchivoLog(const std::string & logPath,IdToolchain id,bool actualizar)` | Appends to the log file a header with the local date and time, the operation type and the toolchain key. |
| `void actualizarProgreso(IdToolchain id,float p,const std::string & etapa)` | Updates under the mutex the task's progress, clamped to [0, 1], and its stage. |
| `bool ejecutarReceta(IdToolchain id,bool actualizar,std::string & errorOut)` | Checks the disk space and runs the installation corresponding to the toolchain. Returns `false` with the reason in `errorOut` for the desktop toolchain, an unknown one or if there is not enough space. |
| `bool instalarJdk17(IdToolchain origen,std::string & errorOut)` | Downloads and extracts JDK 17 into the `jdk` folder, waiting if another JDK installation holds the mutex; if it is requested as a prerequisite and the JDK is already available, does nothing. Returns `false` with the reason if it is cancelled or the download or extraction fails. |
| `bool instalarAndroidExport(IdToolchain origen,bool actualizar,std::string & errorOut)` | Installs the Android toolchain: ensures JDK 17 and, with the SDK mutex, downloads the Command-Line Tools if missing or when updating and runs `sdkmanager` with platform 34, build-tools, NDK, CMake and platform-tools (or `--update`); then installs Gradle 8.7. Returns `false` with the reason if any step fails. |
| `bool instalarKotlin(std::string & errorOut)` | Downloads and extracts the Kotlin compiler into the `kotlin` folder. Returns `false` with the reason if the download or extraction fails. |
| `bool instalarRust(bool actualizar,std::string & errorOut)` | When updating, runs `rustup update`; if that does not apply or fails, downloads the official rustup installer and runs it with the stable toolchain. Returns `false` with the reason if the installation fails. |
| `bool instalarAndroidEmulator(bool actualizar,std::string & errorOut)` | Installs the SDK base if missing, runs `sdkmanager` with platform-tools, the emulator and the Android 34 system image under the SDK mutex and creates the default virtual device with `avdmanager` if it does not exist. Returns `false` with the reason if any step fails. |
| `bool instalarScrcpy(std::string & errorOut)` | Downloads and extracts scrcpy into the `scrcpy` folder. Returns `false` with the reason if the download or extraction fails. |
| `bool descargarArchivo(IdToolchain id,const std::string & url,const std::string & destino,const std::string & logPath,std::string & errorOut)` | Downloads `url` to `destino` with `curl`, logging the progress; on failure deletes the partial file. Returns `false` with the reason and the end of the log if it was cancelled or the download failed. |
| `bool extraerArchivo(IdToolchain id,const std::string & archivo,const std::string & dirDestino,const std::string & logPath,std::string & errorOut)` | Extracts the file into `dirDestino` with `unzip` or `tar` according to the platform and the extension. Returns `false` with the reason if it was cancelled or the extraction failed. |
| `bool ejecutarSdkManager(IdToolchain id,const std::vector<std::string> & paquetes,const std::string & logPath,std::string & errorOut)` | Accepts the SDK licenses and runs `sdkmanager` with the given packages on the managed `android` folder, with `ANDROID_HOME` and `JAVA_HOME` configured. Returns `false` with the reason if it was cancelled, there is no `sdkmanager` or the command fails. |

### `struct GestorToolchains::EstadoTarea`

State of a toolchain's installation task: whether it is active or finished, whether it succeeded, the toolchain, the progress between 0 and 1, the current stage, the final message and the last log lines.

### `struct GestorToolchains::SlotTarea`

Per-toolchain task slot: its state, the atomic cancellation flag, the installation thread and the reserved space.

## [`Toolchains/GestorToolchains.cpp`](../../FunshiEngineGL/src/Toolchains/GestorToolchains.cpp)

### Free and internal functions

| Function | Description |
|---|---|
| `long pidActualToolchains()` | Returns the current process id (`_getpid` on Windows, `getpid` on other systems). |
| `std::string buscarEjecutableEnPath(const std::vector<const char * > & nombres)` | Searches each directory of the `PATH` variable for the first file with any of the given names and returns its path, or an empty string if it does not find it. |
| `std::string buscarBinarioRecursivo(const fs::path & raiz,const std::vector<const char * > & nombres,int maxProfundidad=3)` | Looks for a file with any of the names in `raiz` or in its `bin` folder, and otherwise recursively in its subfolders up to `maxProfundidad` levels; returns the path or an empty string. |
| `std::string leerTextoArchivo(const fs::path & p)` | Returns the whole content of a text file, or an empty string if it cannot be opened. |
| `EstadoToolchain resumirEstado(const std::vector<SubDependenciaToolchain> & subs)` | Summarizes the status from the required sub-dependencies: `Listo` if they are all present (or there are none), `NoInstalado` if none is installed and `Incompleto` otherwise. |
| `bool tieneImagenSistemaAndroid34(const std::string & sdk)` | Returns `true` if the SDK contains the Android 34 `google_apis` x86_64 system image. |
| `std::string buscarAndroidSdk(const fs::path & tcRoot)` | Returns the managed `android` folder inside `tcRoot` if it contains SDK platforms or tools; otherwise, the SDK root detected by `ExportadorAndroid`. |
| `std::string buscarNdkEn(const fs::path & sdk)` | Returns the folder of the highest version, in alphabetical order, within the SDK's `ndk` folder, or an empty string if there is none. |
| `std::string buscarJdk(const fs::path & tcRoot)` | Looks for `javac` in the managed `jdk` folder, then in `JAVA_HOME` and finally in the `PATH`; returns its path or an empty string. |
| `std::string buscarGradle(const fs::path & tcRoot)` | Looks for the Gradle executable in the managed `gradle` folder and then in the `PATH`; returns its path or an empty string. |

## [`Toolchains/InstaladorToolchains.cpp`](../../FunshiEngineGL/src/Toolchains/InstaladorToolchains.cpp)

### Free and internal functions

| Function | Description |
|---|---|
| `std::string leerLogFinal(const fs::path & p)` | Returns the last 1200 characters of a log file, or an empty string if it cannot be opened. |
| `std::string detectarJdkGestionado(const fs::path & tcRoot)` | Returns the managed JDK folder inside `jdk` (or its first subfolder) that contains `bin/javac`, or an empty string if it does not exist. |
