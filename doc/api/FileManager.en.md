# API Reference — FileManager

[Español](FileManager.md) · **English** · [Português](FileManager.pt.md) · [Русский](FileManager.ru.md) · [Deutsch](FileManager.de.md) · [日本語](FileManager.ja.md)

Facade of the editor's file browser and associated system services. Groups `FileManager` (owner of the project file tree and the selection state), watching for external changes on disk, the system file clipboard, receiving files dropped onto the window and launching external processes without a shell.

Each file of `FunshiEngineGL/src/` is listed with its classes, structs, unions and enums; under each type, a table lists all of its member functions. Functions that do not belong to a type (free, namespace-level or file-internal) are listed at the end of each file.

## [`FileManager/Drop/IServicioDrop.h`](../../FunshiEngineGL/src/FileManager/Drop/IServicioDrop.h)

### `class IServicioDrop`

Interface of the service that receives files dropped onto the editor window. Receives the window as an opaque handle, accumulates the dropped paths in a queue and allows draining them from the GUI frame; `ReceptorDropGlfw` implements it with GLFW.

| Function | Description |
|---|---|
| `virtual ~IServicioDrop() = default` | Default virtual destructor. |
| `virtual void registrar(void * ventana) = 0` | Pure virtual method: starts listening for files dropped onto the system window given as an opaque handle. |
| `virtual std::vector<std::string> drenar() = 0` | Pure virtual method: returns the paths dropped since the last call and empties the queue. |
| `virtual void desregistrar() = 0` | Pure virtual method: stops listening for files dropped onto the window. |

## [`FileManager/Drop/ReceptorDropGlfw.h`](../../FunshiEngineGL/src/FileManager/Drop/ReceptorDropGlfw.h)

### `class ReceptorDropGlfw`

`IServicioDrop` implementation with GLFW. Installs a static drop callback on the window, stores the active instance in a file-scope variable and enqueues the received paths in a mutex-protected vector so the GUI drains them in its frame.

| Function | Description |
|---|---|
| `~ReceptorDropGlfw()` | Destructor: calls `desregistrar()` to remove the GLFW callback and stop being the active receiver. |
| `ReceptorDropGlfw()` | Default constructor: leaves the queue empty and with no registered window. |
| `ReceptorDropGlfw(const ReceptorDropGlfw &) = delete` | Deleted copy constructor: `ReceptorDropGlfw` cannot be copied. |
| `ReceptorDropGlfw & operator =(const ReceptorDropGlfw &) = delete` | Deleted copy assignment operator: `ReceptorDropGlfw` cannot be copied. |
| `void registrar(void * ventana) override` | Stores the window, marks itself as the file's active receiver and installs `alSoltar` as the GLFW drop callback on that window (on Android it does not install a callback). |
| `std::vector<std::string> drenar() override` | Takes the mutex, swaps the queue of pending paths with an empty vector and returns the accumulated paths. |
| `void desregistrar() override` | Removes the drop callback from the registered window (outside Android), forgets the window and stops being the active receiver if it was. |
| `static void alSoltar(GLFWwindow * ventana,int conteo,const char ** rutas)` | Static GLFW drop callback: copies the received non-null paths and enqueues them in the active receiver. Does nothing if there is no active receiver, if the count is zero, or if the list is empty. |
| `void encolar(const std::vector<std::string> & rutas)` | Appends the paths to the end of the pending queue under the mutex. |

## [`FileManager/FileManager.h`](../../FunshiEngineGL/src/FileManager/FileManager.h)

### `class FileManager`

Facade of the editor's file explorer. Owns the `GestorDeArchivos` model, the project's `FileSystemWatcher` and the `FileSelection` navigation state; exposes the file operations (create, copy, move, delete), the clipboard and drop services injected by the editor, and static native operations (selection dialogs, open with another application, directory listing and script templates).

| Function | Description |
|---|---|
| `explicit FileManager(const std::string & pathProyect,const std::string & rootName="FunshiEngine-DATA")` | Constructs the facade for the project path and the root name (by default `FunshiEngine-DATA` if empty), creates the `GestorDeArchivos` and, if the path is not empty, a `FileSystemWatcher` on it. The explorer watcher does not report content writes: the tree and the grid only show paths. |
| `~FileManager()` | Default destructor: releases the owned `GestorDeArchivos` and `FileSystemWatcher`. |
| `FileManager(const FileManager &) = delete` | Deleted copy constructor: `FileManager` cannot be copied. |
| `FileManager & operator =(const FileManager &) = delete` | Deleted copy assignment operator: `FileManager` cannot be copied. |
| `FileSelection * getSelection()` | Returns a pointer to the `FileSelection` navigation state shared by the explorer panels. |
| `ArbolEnlazado<File * > * getArbol()` | Returns the current file tree from `GestorDeArchivos`. |
| `const std::string & getPathProyect() const` | Returns the path of the project it browses and watches. |
| `const std::string & getRootName() const` | Returns the name of the project's root folder. |
| `const std::string & getDisplayRootName() const` | Returns the root's visible name, or the root name if there is no visible name. |
| `void setProyecto(const std::string & nuevoPath,const std::string & nuevoRootName,const std::string & nuevoNombreVisible="")` | Changes the explored project root. If only the display name changes, it updates it; if the path or the root changes, it creates the folder on disk, recreates the `FileSystemWatcher`, rebuilds the tree, selects the root folder, clears the deferred navigation and increments `contadorCambios`. |
| `void refrescar()` | Rescans the disk, rebuilding the tree if it changed, and resolves the visible folder again from `rutaVisible`; if it does not exist in the new tree, selects the project's root. |
| `bool huboCambiosExternos()` | Asks the `FileSystemWatcher` whether there were changes on disk made outside the editor and consumes the mark. Returns `false` if there is no watcher. |
| `bool crearCarpeta(const std::string & ruta)` | Creates the folder at `ruta` by delegating to `GestorDeArchivos`. Returns `true` on success. |
| `bool eliminarCarpeta(const std::string & ruta)` | Deletes the folder at `ruta` by delegating to `GestorDeArchivos`. Returns `true` on success. |
| `bool eliminarArchivo(const std::string & ruta)` | Deletes the file at `ruta` by delegating to `GestorDeArchivos`. Returns `true` on success. |
| `bool crearArchivo(const std::string & ruta,const std::string & contenido)` | Creates the file at `ruta` with the given `contenido` by delegating to `GestorDeArchivos`. Returns `true` on success. |
| `bool copiarCarpeta(const std::string & origen,const std::string & destino)` | Copies the folder `origen` to `destino` by delegating to `GestorDeArchivos`. Returns `true` on success. |
| `bool copiarArchivo(const std::string & origen,const std::string & destino)` | Copies the file `origen` to `destino` by delegating to `GestorDeArchivos`. Returns `true` on success. |
| `bool renombrar(const std::string & ruta,const std::string & nuevoNombre)` | Renames the file or folder at `ruta` to `nuevoNombre` by delegating to `GestorDeArchivos`. Returns `true` if it succeeded. |
| `bool mover(const std::string & origen,const std::string & destino)` | Moves a file or folder to the full path `destino` by delegating to `GestorDeArchivos`, which refuses to overwrite an existing destination or move a folder into itself. Returns `true` if it succeeded. |
| `void setPortapapeles(IServicioPortapapeles * servicio)` | Injects the system clipboard service (without taking ownership); `nullptr` indicates there is none. |
| `IServicioPortapapeles * getPortapapeles() const` | Returns the injected clipboard service, or `nullptr` if there is none. |
| `void setReceptorDrop(IServicioDrop * servicio)` | Injects the service that receives files dropped onto the window (without taking ownership); `nullptr` indicates there is none. |
| `IServicioDrop * getReceptorDrop() const` | Returns the injected drop service, or `nullptr` if there is none. |
| `static std::string nombreUnico(const std::string & carpetaDestino,const std::string & nombre)` | Returns a free name in `carpetaDestino` for `nombre`: the same one if it does not exist, or `cuerpo (N)extensión` with the first free N between 1 and 9999. Returns the original name if it is empty or if it does not find any free one. |
| `Carpeta * buscarCarpetaPorRuta(const std::string & ruta)` | Searches in preorder, in the current tree, for the folder with that full path. Returns `nullptr` if the tree is empty or the path does not exist in it. |
| `static std::string seleccionarCarpetaSistema()` | Opens the native folder selection dialog (`SHBrowseForFolderA` on Windows, `zenity` on Linux) and blocks until it is closed. Returns the chosen path or an empty string if cancelled. |
| `static std::string seleccionarArchivoSistema()` | Opens the native file selection dialog (`GetOpenFileNameA` on Windows, `zenity` on Linux) and blocks until it is closed. Returns the chosen path or an empty string if cancelled. |
| `static bool abrirConAppPredeterminada(const std::string & ruta)` | Opens the path with the system's default application: `ShellExecuteA` on Windows, or double `fork` and `execl` of `xdg-open` without a shell on Linux. Returns `false` if launching fails. |
| `static bool abrirConAppExterna(const std::string & app,const std::string & ruta)` | Launches the executable `app` passing `ruta` as an argument (`ShellExecuteA` on Windows, double `fork` and `execvp` without a shell on Linux, closing the inherited descriptors). Returns `false` if any argument is empty, if `app` is a non-executable path, or if launching fails. |
| `static bool listarDirectorio(const std::string & path,std::vector<EntradaDirectorio> & salida)` | Empties `salida` and fills it with an `EntradaDirectorio` for each item in the folder, skipping symbolic links and entries with errors. Returns `false` if the folder cannot be opened. |
| `static std::filesystem::file_time_type mtimeDirectorio(const std::string & path)` | Returns the directory's last write date, or the default value (epoch) if it cannot be read. |
| `static bool esDirectorio(const std::string & path)` | Indicates whether the path is an existing directory on disk. |
| `static std::string plantillaScript(const std::string & clase,bool esJava)` | Returns the Java script template if `esJava` is true or the C++ one otherwise, delegating to `plantillaScriptLenguaje`. |
| `static std::string plantillaScriptLenguaje(const std::string & clase,const std::string & lenguaje)` | Returns the initial source code of a script for the given language (`rust`/`rs`, `kotlin`/`kt`, `java`, or C++ by default) using `clase` as the class name; the C++ template uses the macros `FUNSHI_NOMBRE_CLASE` and `FUNSHI_CREAR_COMPORTAMIENTO`. |

### `struct FileManager::EntradaDirectorio`

Entry of a directory listing drawn by the explorer grid: name, full path, whether it is a folder, and extension (with the dot, empty for folders).

## [`FileManager/FileManager.cpp`](../../FunshiEngineGL/src/FileManager/FileManager.cpp)

### Free and internal functions

| Function | Description |
|---|---|
| `Carpeta * buscarPreOrden(ArbolEnlazado<File * > * arbol,Position<File * > * current,const std::string & ruta)` | Traverses the file tree in preorder from `current` and returns the first `Carpeta` whose full path (root + name) is equal to `ruta`, comparing as `std::filesystem::path`. Returns `nullptr` if it does not find it or if the matching node is not a folder. |
| `std::unique_ptr<FileSystemWatcher> crearVigilanteArbol(const std::string & raiz)` | Creates the explorer `FileSystemWatcher` on `raiz`, with the default interval and without watching writes to file contents. |

## [`FileManager/FileSelection.h`](../../FunshiEngineGL/src/FileManager/FileSelection.h)

### `struct FileSelection`

Navigation state shared between the tree and content panels of the explorer: visible folder and its path, deferred navigation path applied on the next frame, change counter that forces a rescan of the tree, and flag requesting the creation of a new script.

## [`FileManager/FileSystemWatcher.h`](../../FunshiEngineGL/src/FileManager/FileSystemWatcher.h)

### `class FileSystemWatcher`

Watches the project directory to detect changes made outside the editor. On Linux it uses a single non-blocking `inotify` descriptor with one watch per folder, drained from the GUI thread; on other platforms it compares the root's `mtime` every `intervalo` (3 s by default). With `vigilarContenido` set to `false`, writing the contents of a file (`IN_MODIFY`) does not count as a change; polling does not depend on that option.

| Function | Description |
|---|---|
| `explicit FileSystemWatcher(const std::string & raiz,std::chrono::milliseconds intervalo=INTERVALO_POLLING_DEFECTO,bool vigilarContenido=true)` | Constructs the watcher for `raiz`. On Linux it opens `inotify` in non-blocking mode and adds watches to the whole branch (it remains inactive with `fd_ == -1` if that fails); on other platforms it stores the interval and the root's current `mtime`. With `vigilarContenido` set to `false` the `inotify` mask leaves out `IN_MODIFY`. |
| `~FileSystemWatcher()` | Destructor: closes the `inotify` descriptor if it is open. |
| `FileSystemWatcher(const FileSystemWatcher &) = delete` | Deleted copy constructor: `FileSystemWatcher` cannot be copied. |
| `FileSystemWatcher & operator =(const FileSystemWatcher &) = delete` | Deleted copy assignment operator: `FileSystemWatcher` cannot be copied. |
| `bool huboCambiosYConsumir()` | On Linux, drains the `inotify` events and returns `true` if there were changes, clearing the mark. On other platforms, when the interval has elapsed, compares the root's `mtime` with the previous one and returns `true` if it changed. |
| `bool tieneVigilanciaNativa() const` | Indicates whether there is an active `inotify` descriptor. |
| `bool vigilaContenido() const` | Indicates whether writing the contents of a file counts as a change. |
| `void aplicarVigilanciaRecursiva()` | Adds watches to the root folder and all its subfolders. |
| `void agregarWatch(const std::string & rutaCarpeta)` | On Linux, adds an `inotify` watch on the folder with the create, delete and move mask, plus the content modify mask if `vigilarContenido` is enabled, and records the watch descriptor associated with the path. |
| `void agregarWatchRama(const std::string & raizRama)` | Adds a watch to the folder and recursively traverses its subdirectories adding one to each. Does nothing if the path is empty or there is no active descriptor. |
| `void leerEventos()` | Reads all the available events from the `inotify` descriptor: marks that there were changes, removes the watches that the kernel discarded and adds watches to newly created folders; a queue overflow also counts as a change. |

## [`FileManager/Portapapeles/IServicioPortapapeles.h`](../../FunshiEngineGL/src/FileManager/Portapapeles/IServicioPortapapeles.h)

### `class IServicioPortapapeles`

Interface of the operating system's file clipboard: reports which files and folders are copied outside the editor and whether the clipboard can be queried. `PortapapelesSistema` implements it for the host platform.

| Function | Description |
|---|---|
| `virtual ~IServicioPortapapeles() = default` | Default virtual destructor. |
| `virtual std::vector<std::string> archivosEnPortapapeles() const = 0` | Pure virtual method: returns the absolute paths of the files and folders in the system clipboard, or an empty vector if there are none. |
| `virtual bool disponible(std::string * motivo=nullptr) const = 0` | Pure virtual method: indicates whether the system clipboard can be queried; if not, it may write the explanation to `motivo` when it is not null. |

## [`FileManager/Portapapeles/PortapapelesParsers.h`](../../FunshiEngineGL/src/FileManager/Portapapeles/PortapapelesParsers.h)

### Free and internal functions

| Function | Description |
|---|---|
| `inline std::string decodificarPorcentajes(const std::string & texto)` | Decodes the `%XX` sequences of a URI to bytes; a `%` not followed by two hexadecimal digits is copied as is. |
| `inline std::string utf16aUtf8(const std::u16string & entrada)` | Converts a UTF-16 string to UTF-8, combining surrogate pairs and replacing lone surrogates with U+FFFD. |
| `inline std::string recortar(const std::string & texto)` | Returns the text without spaces or tabs at the beginning and end. |
| `inline std::string rutaDesdeUri(const std::string & uri)` | Converts a `file://` URI into a system path, decoding percent escapes and removing the slash before a drive letter. Returns an empty string if it is not a file URI or if it points to a host other than `localhost`. |
| `inline std::vector<std::string> parsearUriList(const std::string & texto)` | Parses a `text/uri-list` (one URI per line) and returns the paths of the lines that are valid `file://` URIs, discarding the rest. |
| `inline bool esRutaAbsoluta(const std::string & ruta)` | Indicates whether the path is absolute: it starts with `/` or `\`, or has the form of a Windows drive `X:\` or `X:/`. |
| `inline std::vector<std::string> parsearRutasSeparadas(const std::string & texto)` | Parses a text with one path per line and returns only the absolute paths, trimmed and without carriage returns. |
| `inline std::vector<std::string> parsearDropFiles(const unsigned char * datos,std::size_t tam)` | Parses a Windows `DROPFILES` block (content of `CF_HDROP`): reads the list offset and the wide text flag from the 20-byte header and returns the ANSI or UTF-16 paths (converted to UTF-8) up to the double null. Returns an empty vector if the data is null or too short. |

## [`FileManager/Portapapeles/PortapapelesSistema.h`](../../FunshiEngineGL/src/FileManager/Portapapeles/PortapapelesSistema.h)

### `class PortapapelesSistema`

`IServicioPortapapeles` implementation for the host platform. On Windows it reads the `CF_HDROP` format; on Linux it reads the GLFW clipboard text through the window and interprets URIs or plain paths; on Android it reports no files.

| Function | Description |
|---|---|
| `explicit PortapapelesSistema(void * ventana=nullptr)` | Constructs the service storing the window (`GLFWwindow*` as an opaque handle) through which the clipboard is queried on Linux. |
| `PortapapelesSistema(const PortapapelesSistema &) = delete` | Deleted copy constructor: `PortapapelesSistema` cannot be copied. |
| `PortapapelesSistema & operator =(const PortapapelesSistema &) = delete` | Deleted copy assignment operator: `PortapapelesSistema` cannot be copied. |
| `std::vector<std::string> archivosEnPortapapeles() const override` | Returns the clipboard file paths: on Windows from `CF_HDROP`; on Linux it interprets the text as `text/uri-list` and, if there are no URIs, as absolute paths separated by lines; on Android it returns an empty vector. |
| `bool disponible(std::string * motivo=nullptr) const override` | Indicates whether the clipboard can be queried: on Windows if the `CF_HDROP` format is present; on Linux if there is an associated window (otherwise, writes the reason); on Android always `false`. |
| `~PortapapelesSistema() = default` | Default destructor. |

## [`FileManager/Portapapeles/PortapapelesSistema.cpp`](../../FunshiEngineGL/src/FileManager/Portapapeles/PortapapelesSistema.cpp)

### Free and internal functions

| Function | Description |
|---|---|
| `std::vector<std::string> leerPortapapelesWindows(std::string * motivo)` | On Windows, opens the clipboard, reads the `CF_HDROP` block and parses it with `parsearDropFiles`. Returns an empty vector if there are no files or if the clipboard is busy, in which case it writes the explanation into `motivo`. |
| `bool hayPortapapelesWindows(std::string * motivo)` | On Windows, indicates whether the clipboard has the `CF_HDROP` format available. |

## [`FileManager/Procesos/Proceso.h`](../../FunshiEngineGL/src/FileManager/Procesos/Proceso.h)

### Free and internal functions

| Function | Description |
|---|---|
| `inline std::string citar(const std::string & ruta)` | Wraps an argument in quotes for the Windows command line: escapes inner quotes as `\"` and doubles only the trailing backslashes. |
| `inline std::string lineaDeArgumentos(const std::vector<std::string> & argv)` | Returns the Windows command line formed by each argument quoted with `citar` and separated by a space. |
| `inline bool esScriptBatchWindows(const std::string & ejecutable)` | Indicates whether the executable ends in `.bat` or `.cmd`, case-insensitively. |
| `inline std::string lineaParaEjecutableWindows(const std::vector<std::string> & argv)` | Builds the command line for `CreateProcessW`; if the executable is a batch script it wraps it in `cmd.exe /d /s /c "..."`. |
| `int ejecutar(const std::vector<std::string> & argv,const std::string & log=std::string (),const std::string & cwd=std::string (),const std::vector<std::pair<std::string,std::string>> & entornoExtra={},bool truncarLog=true,const std::string & stdinArchivo=std::string ())` | Launches `argv[0]` with its arguments without a shell (`CreateProcessW` or `fork`+`execvp`) and blocks until it finishes, with optional stdout/stderr logging, working directory, extra environment variables and stdin from a file. Returns the exit code, or -1 (127 if `exec` fails on POSIX) if it did not start. |
| `int ejecutarConBloque(const std::vector<std::string> & argv,const std::wstring & bloqueEntorno,const std::string & log=std::string (),const std::string & cwd=std::string ())` | Windows only: like `ejecutar` but with a complete, already-built UTF-16 environment block. Returns the exit code, or -1 if `argv` is empty or it did not start. |
| `int ejecutarCmdCrudo(const std::string & receta,const std::string & log)` | Windows only: launches `cmd.exe` with the recipe as is, without quoting it, redirects the output to the log and waits for it to finish. Returns the exit code or -1 if it did not start. |

## [`FileManager/Procesos/Proceso.cpp`](../../FunshiEngineGL/src/FileManager/Procesos/Proceso.cpp)

### Free and internal functions

| Function | Description |
|---|---|
| `std::wstring ancho(const std::string & texto)` | On Windows, converts a byte string to `std::wstring` with the active code page (`CP_ACP`). Returns an empty string if the input is empty or the conversion fails. |
| `std::wstring bloqueConExtra(const std::vector<std::pair<std::string,std::string>> & entornoExtra)` | On Windows, builds a UTF-16 environment block with the current process's variables plus those of `entornoExtra` (which override them), sorted alphabetically and terminated with a double null, ready for `CreateProcessW`. |
| `int lanzar(const std::wstring & linea,const std::string & log,const std::string & cwd,const wchar_t * bloque,bool truncarLog,const std::string & stdinArchivo=std::string ())` | On Windows, launches the command line with `CreateProcessW` without a window, redirecting stdin from `stdinArchivo` (or `NUL`) and stdout/stderr to the log file (truncated or in append mode), and blocks until it finishes. Returns the exit code, or -1 if it could not open the files or start the process. |
