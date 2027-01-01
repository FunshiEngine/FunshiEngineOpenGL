# API Reference — Diagnosticos

[Español](Diagnosticos.md) · **English** · [Português](Diagnosticos.pt.md) · [Русский](Diagnosticos.ru.md) · [Deutsch](Diagnosticos.de.md) · [日本語](Diagnosticos.ja.md)

Structured diagnostics registry of the engine. Stores events with level, module, message, exception type and stack trace in memory and in per-project or global JSON Lines files, and provides helper functions to record exceptions and failures without propagating errors.

Each file of `FunshiEngineGL/src/` is listed with its classes, structs, unions and enums; under each type, a table lists all of its member functions. Functions that do not belong to a type (free, namespace-level or file-internal) are listed at the end of each file.

## [`Diagnosticos/EscritorDiagnosticos.h`](../../FunshiEngineGL/src/Diagnosticos/EscritorDiagnosticos.h)

### `class EscritorDiagnosticos`

Writes the JSON lines of the diagnostics log to its file. Each write reaches the operating system before returning and reports whether it succeeded. In persistent mode (POSIX only, `kPersistenteDisponible`) it keeps the file open between writes with `O_APPEND` and reopens it when the path changes or when the path no longer names the same file (same device and inode); on Windows it opens, writes and closes on every write, so the file is not left open and the project folder can be deleted or renamed.

| Function | Description |
|---|---|
| `explicit EscritorDiagnosticos(bool persistente=kPersistenteDisponible)` | Creates the writer; persistent mode is only enabled if requested and the platform supports it. |
| `~EscritorDiagnosticos()` | Destructor: closes the file if it was left open. |
| `EscritorDiagnosticos(const EscritorDiagnosticos &) = delete` | Deleted copy constructor: `EscritorDiagnosticos` cannot be copied. |
| `EscritorDiagnosticos & operator =(const EscritorDiagnosticos &) = delete` | Deleted copy assignment operator: `EscritorDiagnosticos` cannot be copied. |
| `bool agregar(const std::filesystem::path & archivo,const std::string & texto)` | Appends `texto` to the end of `archivo`, creating its folder if needed. In persistent mode it reuses the open file if the path is the same and still names the same file; otherwise it reopens it. Returns `false` if the folder could not be created, or the file could not be opened or written. |
| `bool reemplazar(const std::filesystem::path & archivo,const std::string & contenido)` | Releases the open file and leaves exactly `contenido` in `archivo` (truncates and writes), creating its folder if needed; in persistent mode the file stays open for the following writes. Returns `false` on failure. |
| `void cerrar()` | Closes the open file, if any; the next write reopens it. |
| `bool persistente() const` | Indicates whether the writer keeps the file open between writes. |
| `bool abierto() const` | Indicates whether a file is open. |
| `std::size_t aperturas() const` | Returns how many times a file has been opened since the writer was created. |
| `bool abrir(const std::filesystem::path & archivo,bool truncar)` | On POSIX, creates the folder of `archivo`, opens it with `O_WRONLY`, `O_CREAT`, `O_APPEND`, `O_CLOEXEC` (plus `O_TRUNC` if `truncar`), stores its device and inode and counts the opening. Returns `false` on failure. |
| `bool sigueSiendoElMismo() const` | On POSIX, returns `true` if the open path still names the same file (same device and inode according to `stat`); `false` if it was deleted, renamed or replaced. |

## [`Diagnosticos/EscritorDiagnosticos.cpp`](../../FunshiEngineGL/src/Diagnosticos/EscritorDiagnosticos.cpp)

### Free and internal functions

| Function | Description |
|---|---|
| `bool crearCarpetaDe(const std::filesystem::path & archivo)` | Creates the parent folder of `archivo` if it has one; returns `false` if it could not be created. |
| `bool escribirDeUnaVez(const std::filesystem::path & archivo,const std::string & texto,bool truncar)` | Opens `archivo` with a `std::ofstream` (appending or truncating according to `truncar`), writes `texto`, flushes and closes. Returns `false` if opening or writing fails. |
| `bool escribirTodo(int descriptor,const std::string & texto)` | Writes the whole `texto` to the descriptor with `write`, retrying on `EINTR` and partial writes. POSIX only. |

## [`Diagnosticos/RegistroDiagnosticos.h`](../../FunshiEngineGL/src/Diagnosticos/RegistroDiagnosticos.h)

### `enum NivelDiagnostico`

Severity level of a diagnostic event: `Depuracion`, `Informacion`, `Advertencia`, `Error` and `Critico`.

### `struct EventoDiagnostico`

Individual diagnostic event: UTC date, level, source module, message, project, exception type and stack trace. It is the unit that `RegistroDiagnosticos` stores and persists.

### `class RegistroDiagnosticos`

Mutex-protected store of structured diagnostics that keeps the latest events in memory and appends them to a JSON Lines file. Each project writes to its own file under its `Memory/Diagnosticos` folder, and with no project a global file in the engine's `logs` folder is used; it exposes a global instance and a revision counter for detecting changes. Lines are written with an `EscritorDiagnosticos` under the mutex.

| Function | Description |
|---|---|
| `explicit RegistroDiagnosticos(std::filesystem::path archivo,std::size_t maximoEnMemoria=2000)` | Creates the registry associated with the given file and loads into memory up to `maximoEnMemoria` existing events from that file (minimum 1). |
| `bool registrar(EventoDiagnostico evento)` | Acquires the mutex, adds the event in memory and appends it to the file. Returns `false` if the folder could not be created or the line could not be written. |
| `bool registrarUnaVez(EventoDiagnostico evento,const std::string & clave,std::chrono::milliseconds intervaloMinimo=std::chrono::seconds (3))` | Records the event only if no other event with the same `clave` was recorded within `intervaloMinimo`; if it is discarded as a repeat it returns `true` without writing. Otherwise it behaves like `registrar`. |
| `std::vector<EventoDiagnostico> ultimos(std::size_t limite=100) const` | Returns a copy of the last `limite` in-memory events, in chronological order. |
| `std::vector<EventoDiagnostico> todos() const` | Returns a copy of all in-memory events. |
| `Resumen resumen() const` | Iterates over the in-memory events under the mutex and returns a `Resumen` with the error and warning counts and the last event. |
| `std::filesystem::path archivo() const` | Returns the path of the JSON Lines file in use. |
| `bool limpiarTodo()` | Empties the in-memory events, increments the revision and truncates the file on disk. Returns `false` if it could not create the folder or open the file. |
| `bool insertarAntes(std::vector<EventoDiagnostico> eventos)` | Prepends the received events to those already in memory, trims to the configured maximum and rewrites the whole file. Returns `false` if the write fails. |
| `std::uint64_t revision() const` | Returns the revision counter, which increases on every change of events or file. |
| `void cambiarArchivo(std::filesystem::path archivo,std::string proyecto=std::string ())` | Loads the events of the new file, releases the open file and switches to the new one for reading and writing; stores `proyecto` as the default value for events without a project, forgets the deduplication keys and increments the revision. |
| `void usarProyecto(const std::string & nombre)` | Switches to the diagnostics file of project `nombre`, or to the global one if `nombre` is empty. |
| `std::string proyecto() const` | Returns the name of the active project, read under the mutex. |
| `static RegistroDiagnosticos & global()` | Returns the global instance of the registry, created the first time over `archivoPorDefecto()`. |
| `static std::filesystem::path archivoPorDefecto()` | Returns the path of the global file: `logs/FunshiEngineGL_diagnosticos.jsonl` inside the engine's base directory. |
| `static std::filesystem::path archivoDeProyecto(const std::string & nombre)` | Returns the path `Diagnosticos/diagnosticos.jsonl` inside the `Memory` folder of project `nombre`, or the global file if the name is empty. |
| `static std::vector<EventoDiagnostico> leerArchivo(const std::filesystem::path & archivo,std::size_t limite=100)` | Reads a JSON Lines file and returns at most the last `limite` events; ignores empty lines or lines that are not valid JSON and returns an empty vector if the file cannot be opened. |
| `static std::string nombreNivel(NivelDiagnostico nivel)` | Returns the textual name of the level used in the file: `debug`, `info`, `warning`, `error` or `critical`. |
| `bool guardarBajoBloqueo(EventoDiagnostico evento)` | Fills in date and project if missing, adds the event in memory trimming to the maximum, increments the revision and appends the JSON line to the file, creating the folder if needed. Must be called with the mutex held; returns `false` if the write fails. |

### `struct RegistroDiagnosticos::Resumen`

Summary of the registry contents: number of errors (including critical ones), number of warnings and a copy of the last event, with `hayUltimo` indicating whether it exists.

### Free and internal functions

| Function | Description |
|---|---|
| `void registrarExcepcionDiagnostica(RegistroDiagnosticos & registro,const std::string & modulo,const std::exception & excepcion,NivelDiagnostico nivel=NivelDiagnostico::Error,const std::string & clave=std::string ())` | Records an exception in `registro` with the message from `what()` and the dynamic type; if it is a `RuntimeException` it uses its type and stack trace. Deduplicates by `clave` or by the message and never throws exceptions. |
| `void registrarExcepcionDiagnostica(const std::string & modulo,const std::exception & excepcion,NivelDiagnostico nivel=NivelDiagnostico::Error,const std::string & clave=std::string ())` | Same as the previous overload, but records the exception in `RegistroDiagnosticos::global()`. |
| `void registrarFalloDiagnostico(RegistroDiagnosticos & registro,const std::string & modulo,const std::string & codigo,const std::string & mensaje,NivelDiagnostico nivel=NivelDiagnostico::Error)` | Records in `registro` a failure with a code (stored as the exception type) and a message, deduplicated by module, code and message; never throws exceptions. |
| `void registrarFalloDiagnostico(const std::string & modulo,const std::string & codigo,const std::string & mensaje,NivelDiagnostico nivel=NivelDiagnostico::Error)` | Same as the previous overload, but records the failure in `RegistroDiagnosticos::global()`. |

## [`Diagnosticos/RegistroDiagnosticos.cpp`](../../FunshiEngineGL/src/Diagnosticos/RegistroDiagnosticos.cpp)

### Free and internal functions

| Function | Description |
|---|---|
| `std::string fechaUtcAhora()` | Returns the current UTC date and time in ISO 8601 format with milliseconds (`AAAA-MM-DDTHH:MM:SS.mmmZ`); returns an empty string if it cannot convert the time to UTC. |
| `json serializar(const EventoDiagnostico & evento)` | Converts an `EventoDiagnostico` into a JSON object with the keys `timestamp`, `level`, `module`, `message`, `project`, `exception` and `stack`. |
| `std::deque<EventoDiagnostico> aCola(std::vector<EventoDiagnostico> eventos)` | Moves the events from the vector into a `std::deque` in the same order and returns it. |
| `EventoDiagnostico deserializar(const json & valor)` | Builds an `EventoDiagnostico` from a JSON object with the keys of `serializar`; missing keys are left empty and an unknown level is interpreted as `Informacion`. |
