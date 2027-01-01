# API Reference — Behaviour

[Español](Behaviour.md) · **English** · [Português](Behaviour.pt.md) · [Русский](Behaviour.ru.md) · [Deutsch](Behaviour.de.md) · [日本語](Behaviour.ja.md)

The engine's scripting system: defines the `IScriptBehaviour` interface and the C function tables (`ApiScriptGameObject` and `ScriptServices`) that C++, Rust, Java and Kotlin scripts use to operate on objects and services without linking against the engine. `ScriptRuntime` chooses the backend for each language, compiles, loads and dispatches the behaviours' lifecycle, and the folder also includes the event and scene notice buses, the persistent save data, the network, scene and save data wrappers, and the precompiled scripts manifest.

Each file of `FunshiEngineGL/src/` is listed with its classes, structs, unions and enums; under each type, a table lists all of its member functions. Functions that do not belong to a type (free, namespace-level or file-internal) are listed at the end of each file.

## Files at the root of `Behaviour/`

### [`Behaviour/AvisosEscenaScript.h`](../../FunshiEngineGL/src/Behaviour/AvisosEscenaScript.h)

#### `class AvisosEscenaScript`

Registry of listeners for scene change notifications for scripts: `CargarEscena` is emitted when the new scene is open and its scripts have gone through `onStart`, and `DescargarEscena` is sent to the scripts of the scene being left, before their `onStop`. Each listener belongs to the script that registered it and is used only from the main thread; there is a global instance accessible through `global()`.

| Function | Description |
|---|---|
| `int suscribir(Dueno dueno,Aviso aviso,Oyente oyente,Funcion liberar={})` | Registers a listener for the given `aviso` associated with `dueno`, with an optional `liberar` function invoked once when the listener is removed. Returns an id greater than 0, or 0 if the listener is empty (in that case it calls `liberar` immediately). |
| `bool desuscribir(int id)` | Removes the subscription with the given id and releases it (invokes its `liberar`, or defers it if the listener is running). Returns `false` if the id does not exist. |
| `void quitarDe(Dueno dueno)` | Removes and releases all subscriptions of the given `dueno`; with `nullptr` it removes all of them. |
| `std::size_t oyentes(Dueno dueno=nullptr) const` | Returns the number of subscriptions of the given `dueno`, or the total if `dueno` is `nullptr`. |
| `void emitir(const Datos & datos)` | Invokes, on a copy of the list, each active listener subscribed to the notice of `datos`, marking its owner as the current owner of `TareasScript`. Catches and logs listener exceptions on `std::cerr`, and when finished releases those removed during their own call. |
| `static AvisosEscenaScript & global()` | Returns the process's single instance of `AvisosEscenaScript`, created on the first call. |
| `void soltar(const std::shared_ptr<Suscripcion> & s)` | Marks the subscription as inactive and, if there is no call in progress, deletes the listener and invokes its `liberar`; if the listener is running, the release is deferred until it finishes. Does nothing if it was already inactive. |

#### `enum AvisosEscenaScript::Aviso`

Type of scene notification a listener subscribes to: `CargarEscena` (1) or `DescargarEscena` (2).

#### `struct AvisosEscenaScript::Datos`

Data received by a scene listener: the emitted `aviso`, the `escena` that was opened or is being left, and `otra`, which is the previous scene in `CargarEscena` or the next one in `DescargarEscena`.

#### `struct AvisosEscenaScript::Suscripcion`

Internal state of a subscription: id, owner, notification, listener, release function, `activa` flag and `enUso` counter of in-progress calls, used to defer the release while the listener is running.

### [`Behaviour/ComportamientoCargado.h`](../../FunshiEngineGL/src/Behaviour/ComportamientoCargado.h)

#### `struct ComportamientoCargado`

Script behaviour compiled or loaded by a backend: stores the source path, the language (`cpp` or `java`), the artifact, the opaque pointers `manejador`, `instancia` and `datos` whose meaning is defined by each backend, the reflection of its fields, the source timestamp for hot reloading, and the runtime failure state.

| Function | Description |
|---|---|
| `bool valido() const` | Returns `true` if the behaviour is loaded and has a non-null instance. |

#### Free and internal functions

| Function | Description |
|---|---|
| `inline void inyectarCampos(const ComportamientoCargado & c,const std::vector<ReflejoScripts::ValorCampo> & valores)` | Writes into the behavior's instance the values of the serialized fields, matching each reflected field with the value of the same name; fields without a value receive their default value. Does nothing if the behavior is not valid. |
| `inline std::vector<ReflejoScripts::ValorCampo> extraerCampos(const ComportamientoCargado & c)` | Reads from the instance the current value of each reflected field and returns them in reflection order; returns an empty vector if the behaviour is not valid. |

### [`Behaviour/DatosPartida.h`](../../FunshiEngineGL/src/Behaviour/DatosPartida.h)

#### `class DatosPartida`

Save-game data store for scripts: key/value pairs of number, text, boolean or JSON type that survive scene changes and script reloads, with size limits, atomic saving and loading to a JSON file, and change subscriptions by exact key or prefix. It is used from the main thread through the `global()` instance.

| Function | Description |
|---|---|
| `bool fijarNumero(const std::string & clave,double valor)` | Stores a number under the key and notifies the listeners of the change. Returns `false` if the key is invalid or the maximum number of keys has been reached. |
| `bool fijarTexto(const std::string & clave,const std::string & valor)` | Stores a text under the key and notifies the change. Returns `false` if the text exceeds `kMaxTexto`, if the key is invalid or if the maximum number of keys has been reached. |
| `bool fijarLogico(const std::string & clave,bool valor)` | Stores a boolean value under the key and notifies the change. Returns `false` if the key is invalid or the maximum number of keys has been reached. |
| `bool fijarJson(const std::string & clave,const std::string & valorJson)` | Parses `valorJson` and stores the resulting value under the key. Returns `false` if the text exceeds `kMaxTexto`, is not valid JSON, the key is invalid or the maximum number of keys has been reached. |
| `Tipo tipo(const std::string & clave) const` | Returns the type of the value stored in the key, or `Tipo::Ninguno` if the key does not exist. |
| `bool existe(const std::string & clave) const` | Returns `true` if the key is stored. |
| `double numero(const std::string & clave,double porDefecto=0.0) const` | Returns the number stored in the key, or `porDefecto` if the key does not exist or its value is not numeric. |
| `std::string texto(const std::string & clave,const std::string & porDefecto={}) const` | Returns the text stored in the key, or `porDefecto` if the key does not exist or its value is not text. |
| `bool logico(const std::string & clave,bool porDefecto=false) const` | Returns the boolean value stored in the key, or `porDefecto` if the key does not exist or its value is not boolean. |
| `std::string json(const std::string & clave) const` | Returns the key's value serialized as compact JSON, whatever its type, or an empty string if the key does not exist. |
| `bool borrar(const std::string & clave)` | Removes the key and notifies the change. Returns `false` if the key did not exist. |
| `void limpiar()` | Removes all keys without notifying the listeners. |
| `std::size_t cantidad() const` | Returns the number of stored keys. |
| `std::vector<std::string> claves() const` | Returns all stored keys in alphabetical order. |
| `std::string serializarJson() const` | Returns all data as an indented JSON object. |
| `std::string serializarJsonPorPrefijo(const std::string & prefijo) const` | Returns as an indented JSON object only the keys that start with `prefijo`, or all of them if the prefix is empty. |
| `static bool escribirTextoAtomico(const std::string & ruta,const std::string & texto,std::string * error=nullptr)` | Writes `texto` to a `.tmp` file next to `ruta`, creating the necessary directories, and renames it over the target (deleting the target first if the rename fails). Returns `false` and fills in `error` if the path is empty or the write or replacement fails. |
| `bool guardar(const std::string & ruta,std::string * error=nullptr) const` | Writes all the data as a JSON object to `ruta` atomically. Returns `false` and fills `error` if the path is empty or the write fails. |
| `bool cargar(const std::string & ruta,std::string * error=nullptr)` | Replaces all data with that of the JSON file at `ruta`; equivalent to `cargar(ruta, false, error)`. If it fails it modifies nothing and returns `false`. |
| `bool cargar(const std::string & ruta,bool mezclar,std::string * error=nullptr)` | Reads a JSON object from the file at `ruta` and replaces the data or, with `mezclar`, merges it while keeping the keys the file does not contain; then notifies each modified key. Returns `false` without changing anything if the file does not exist, exceeds `kMaxArchivo`, is not a valid object, has invalid keys, or exceeds `kMaxClaves`. |
| `std::uint64_t suscribirCambio(const void * dueno,const std::string & patron,bool esPrefijo,CallbackCambio cb,std::function<void ()> liberar={})` | Registers a callback associated with `dueno` that is invoked when key `patron` changes or, with `esPrefijo`, any key that starts with it; `liberar` is called once when it is removed. Returns the subscription id, or 0 if the callback is empty or the pattern is invalid (in that case it calls `liberar`). |
| `bool desuscribirCambio(std::uint64_t id)` | Deactivates the subscription with that id and releases it, or defers the release if its callback is running. Returns `false` if the id is 0 or does not correspond to an active subscription. |
| `void quitarOyentesDe(const void * dueno)` | Deactivates and releases the subscriptions of `dueno` (all if it is `nullptr`); those that are running are released when their call finishes. |
| `static DatosPartida & global()` | Returns the process's single instance of `DatosPartida`, created on the first call. |
| `bool fijar(const std::string & clave,nlohmann::json valor)` | Stores the JSON value under the key and notifies the change only if the value differs from the existing one. Returns `false` if the key is empty or exceeds `kMaxClave`, or if it is new and there are already `kMaxClaves` keys. |
| `void notificarCambio(const std::string & clave)` | Invokes, over a copy of the list, the active callbacks whose pattern matches the key (exactly or by prefix), catching and logging their exceptions. Limits reentrancy to 16 levels and, when returning to the outer level, removes inactive subscriptions. |
| `static bool claveValida(const std::string & clave)` | Returns `true` if the key is not empty and has at most `kMaxClave` characters. |
| `static Tipo tipoDe(const nlohmann::json & valor)` | Returns the `Tipo` corresponding to a JSON value: `Numero`, `Texto`, `Logico`, or `Json` for any other. |

#### `enum DatosPartida::Tipo`

Type of the value stored in a key: `Ninguno` (does not exist), `Numero`, `Texto`, `Logico` or `Json`.

#### `struct DatosPartida::SuscripcionCambio`

Internal state of a change subscription: id, owner, pattern, whether it is a prefix, callback, release function, and the `activa`, `enUso` and `liberada` flags that control deferred release.

| Function | Description |
|---|---|
| `void liberarSeguro()` | Releases the subscription only once: clears the callback and invokes the `liberar` function if it exists. |

### [`Behaviour/DatosPartida.cpp`](../../FunshiEngineGL/src/Behaviour/DatosPartida.cpp)

#### Free and internal functions

| Function | Description |
|---|---|
| `void fallo(std::string * error,const std::string & motivo)` | Copies the failure reason into `error` if it is not null and writes it on `std::cerr` with the `[partida]` prefix. |

### [`Behaviour/EscenaScript.h`](../../FunshiEngineGL/src/Behaviour/EscenaScript.h)

#### `class MotorScript::Escenas`

C++ wrapper for scripts over the scene services of `ScriptServices` (requires version 18 or higher; some operations require 22, 23, 26 or 27). Allows requesting scene changes and reloads, carrying or keeping objects across scenes, querying the current scene and subscribing to load and unload notifications; it is obtained from `IScriptBehaviour::escenas()`.

| Function | Description |
|---|---|
| `explicit Escenas(const ScriptServices * s)` | Constructs the wrapper over the services table; if it is null or of a version lower than 18 it stores `nullptr` and all operations have no effect. |
| `bool cargar(const std::string & nombre) const` | Requests switching, at the end of the frame, to the scene specified by name (case-insensitive) or id. Returns `false` if it does not exist, if another change was already requested this frame, or if there are no services. |
| `bool cargar(const std::string & nombre,void * objeto) const` | Flags the instance `objeto` (and its children) to be carried and requests the change to the given scene. Returns `false` if the object is null, could not be flagged, or the change was not accepted. |
| `bool cargarIndice(int indice) const` | Requests a switch to the scene with the given index at the end of the frame (requires v22 services). Returns `false` if the request was not accepted. |
| `bool cargarIndice(int indice,void * objeto) const` | Marks the `objeto` instance to be carried over and requests a switch to the scene with the given index. Returns `false` if the object is null, could not be marked or the switch was not accepted. |
| `bool llevar(void * objeto) const` | Marks an instance and its children to be moved on the next scene change (requires services v23). Returns `false` if the object is null or the operation is not available. |
| `bool mantenerEntreEscenas(void * objeto,bool mantener=true) const` | Marks or unmarks an instance so that it persists across all scene changes (requires services v23). Returns `false` if the object is null or the operation is not available. |
| `bool mantenerUnico(void * objeto,const std::string & clave,bool reemplazarCopiasPorNombre=false) const` | Marks an instance as persistent with a unique key; if there is already another live one with the same key, the duplicate is deactivated and destroyed and returns `false`. With `reemplazarCopiasPorNombre` (requires v27) it also discards copies with the same name in the destination scene; without v27 that option makes it return `false`. |
| `bool esPersistente(const void * objeto) const` | Returns `true` if the instance is marked to persist across scenes (requires v23 services). |
| `bool recargar() const` | Requests restarting the open scene (requires services v22). Returns `false` if it was not accepted. |
| `std::string actual() const` | Returns the name of the open scene, or an empty string if there are no services. |
| `std::string actualId() const` | Returns the id of the open scene, or an empty string if there are no v22 services. |
| `int actualIndice() const` | Returns the index of the open scene, or -1 if there are no v22 services. |
| `int cantidad() const` | Returns the number of scenes in the project, or 0 if there are no services. |
| `std::string nombre(int indice) const` | Returns the name of the scene with the given index, or an empty string if it does not exist or there are no services. |
| `bool existe(const std::string & nombre) const` | Returns `true` if a scene with that name or id exists (requires v22 services). |
| `int alCargarEscena(std::function<void (const std::string & escena,const std::string & anterior)> f) const` | Registers a function that receives the opened scene and the previous one when the new scene is already open and its scripts have gone through `onStart` (on entering Play, `anterior` arrives empty). Returns an id for `quitarOyente`, or 0 if it could not be registered. |
| `int alDescargarEscena(std::function<void (const std::string & escena,const std::string & siguiente)> f) const` | Registers a function that receives the scene being left and the next one, invoked before `onStop` when the scene changes. Returns an id for `quitarOyente`, or 0 if it could not be registered. |
| `bool quitarOyente(int id) const` | Removes the scene listener with that id (requires services v22). Returns `false` if it did not exist. |
| `bool v22() const` | Returns `true` if there are services of version 22 or higher. |
| `bool v23() const` | Returns `true` if there are services of version 23 or higher. |
| `bool v26() const` | Returns `true` if there are services of version 26 or higher. |
| `bool v27() const` | Returns `true` if there are services of version 27 or higher. |
| `static std::string texto(const char * t)` | Converts a C string into `std::string`, returning an empty string if the pointer is null. |
| `int suscribir(int aviso,std::function<void (const std::string &,const std::string &)> f) const` | Creates an `Oyente` on the heap and registers it for the given notice (1 load, 2 unload) through `escenaSuscribir`, which takes over its release. Returns the id, or 0 if the function is empty or there are no v22 services. |

#### `struct MotorScript::Escenas::Oyente`

Adapter that stores a scene listener's `std::function` on the heap and exposes the static functions `llamar` and `liberar` that the engine invokes through the C services interface.

| Function | Description |
|---|---|
| `static void llamar(void * d,const AvisoEscenaScript * a)` | Invokes the function of the listener pointed to by `d` with the notice's scene names converted to `std::string`. |
| `static void liberar(void * d)` | Destroys the `Oyente` pointed to by `d`. |

#### `class MotorScript::Partida`

C++ wrapper for scripts over the save-game data exposed by `ScriptServices` (requires version 22; saving to the user folder v26, and subscriptions and prefixes v27). Reads and writes key/value pairs that survive scene changes, saves and loads them to files and notifies changes; it is obtained from `IScriptBehaviour::partida()`.

| Function | Description |
|---|---|
| `explicit Partida(const ScriptServices * s)` | Constructs the wrapper over the services table; if it is null or of a version lower than 22 it stores `nullptr` and the operations return default values. |
| `bool disponible() const` | Returns `true` if game session services are available. |
| `bool fijar(const std::string & clave,double valor) const` | Stores a number under the key. Returns `false` if there are no services or the engine rejects the key. |
| `bool fijar(const std::string & clave,int valor) const` | Stores an integer under the key as a `double` number. Returns `false` if it could not be stored. |
| `bool fijar(const std::string & clave,bool valor) const` | Stores a boolean value under the key. Returns `false` if it could not be stored. |
| `bool fijar(const std::string & clave,const std::string & valor) const` | Stores a text under the key. Returns `false` if it could not be stored. |
| `bool fijar(const std::string & clave,const char * valor) const` | Stores a C string as text under the key (a null pointer is stored as empty text). Returns `false` if it could not be stored. |
| `bool fijarJson(const std::string & clave,const std::string & valorJson) const` | Stores under the key the JSON value described by `valorJson`. Returns `false` if the JSON is invalid or there are no services. |
| `Tipo tipo(const std::string & clave) const` | Returns the type of the key's value, or `Tipo::Ninguno` if it does not exist or there are no services. |
| `bool existe(const std::string & clave) const` | Returns `true` if the key has a stored value. |
| `double numero(const std::string & clave,double porDefecto=0.0) const` | Returns the key's number, or `porDefecto` if it does not exist, is of another type or there are no services. |
| `std::string texto(const std::string & clave,const std::string & porDefecto="") const` | Returns the key's text, or `porDefecto` if it does not exist, is of another type or there are no services. |
| `bool logico(const std::string & clave,bool porDefecto=false) const` | Returns the key's boolean value, or `porDefecto` if it does not exist, is of another type or there are no services. |
| `std::string json(const std::string & clave) const` | Returns the key's value serialized as JSON, or an empty string if it does not exist. |
| `bool borrar(const std::string & clave) const` | Removes the key. Returns `false` if it did not exist or there are no services. |
| `void limpiar() const` | Removes all the match data. |
| `std::vector<std::string> claves() const` | Returns all keys in alphabetical order, querying them one by one by index; empty if there are no services. |
| `bool guardar(const std::string & ruta) const` | Saves all the data to a JSON file with a path relative to the game folder. Returns `false` if it fails. |
| `bool cargar(const std::string & ruta) const` | Replaces all data with that of the given JSON file; if it fails it changes nothing and returns `false`. |
| `std::string directorioGuardado() const` | Returns the game's portable save directory, or an empty string if the services do not offer it (requires v26). |
| `bool guardarEnUsuario(const std::string & nombreArchivoRelativo) const` | Saves all the data to a file with a relative path (without `..`) inside the user's save folder (requires v26). Returns `false` if it fails or is not available. |
| `bool guardarEnUsuarioPorPrefijo(const std::string & nombreArchivoRelativo,const std::string & prefijo) const` | Saves to the user's folder only the keys that start with `prefijo` (requires v27). Returns `false` if it fails or is not available. |
| `bool cargarDeUsuario(const std::string & nombreArchivoRelativo,bool mezclar=false) const` | Loads the data from a file in the user folder; with `mezclar` it keeps the keys the file does not contain (requires v27; without `mezclar`, v26 is enough). Returns `false` if it fails or the requested variant is not available. |
| `int guardarEnUsuarioAsincrono(const std::string & nombreArchivoRelativo,std::function<void (bool)> alTerminar={}) const` | Serializes the data on the main thread, writes it in the background to the user's folder and delivers the result to `alTerminar` on the main thread (requires v26). Returns the save id, or 0 if it is not available or the path is invalid. |
| `int guardarEnUsuarioPorPrefijoAsincrono(const std::string & nombreArchivoRelativo,const std::string & prefijo,std::function<void (bool)> alTerminar={}) const` | Same as `guardarEnUsuarioAsincrono` but only with the keys that start with `prefijo` (requires v27). Returns the save id, or 0 if it is not available or the path is invalid. |
| `std::uint64_t alCambiar(const std::string & clave,std::function<void (const std::string &)> cb) const` | Registers a function that receives the key when exactly that key changes (requires v27). Returns the subscription id, or 0 if it could not be registered. |
| `std::uint64_t alCambiarPrefijo(const std::string & prefijo,std::function<void (const std::string &)> cb) const` | Registers a function that receives the key when any key starting with `prefijo` changes (requires v27). Returns the subscription id, or 0 if it could not be registered. |
| `bool desuscribirCambio(std::uint64_t id) const` | Removes the change subscription with that id (requires v27). Returns `false` if it did not exist or is not available. |
| `std::uint64_t suscribirCambio(const std::string & patron,bool esPrefijo,std::function<void (const std::string &)> cb) const` | Creates a `CallbackCambio` on the heap and registers it with `partidaSuscribirCambio` for the exact key or the prefix. Returns the id, or 0 if the function is empty or there are no v27 services. |

#### `enum MotorScript::Partida::Tipo`

Type of the value of a save-game key: `Ninguno`, `Numero`, `Texto`, `Logico` or `Json`; matches `DatosPartida::Tipo`.

#### `struct MotorScript::Partida::CallbackGuardado`

Adapter that stores the completion function of an asynchronous save on the heap and exposes `llamar` and `liberar` for the C services interface.

| Function | Description |
|---|---|
| `static void llamar(void * d,bool ok)` | Invokes the function stored in `d` with the save's `ok` result. |
| `static void liberar(void * d)` | Destroys the `CallbackGuardado` pointed to by `d`. |

#### `struct MotorScript::Partida::CallbackCambio`

Adapter that stores the function of a save-game change subscription on the heap and exposes `llamar` and `liberar` for the C services interface.

| Function | Description |
|---|---|
| `static void llamar(void * d,const char * clave)` | Invokes the function stored in `d` with the modified key converted to `std::string` (empty if null). |
| `static void liberar(void * d)` | Destroys the `CallbackCambio` pointed to by `d`. |

### [`Behaviour/EventosScript.h`](../../FunshiEngineGL/src/Behaviour/EventosScript.h)

#### `class EventosScript`

Global event bus for C++, Java and Kotlin scripts: dispatches internal engine events (collisions, scene lifecycle and physics fixed step) and custom events published by scripts, filterable by name, object and tags. Each subscription belongs to the script instance that created it, dispatch follows the order of the ids, and recursive emission is limited to 16 levels; it is accessed through `global()`.

| Function | Description |
|---|---|
| `static bool esEventoDelMotor(const std::string & nombre)` | Returns `true` if the name corresponds to a reserved engine event: `ColisionInicio`, `ColisionPersistencia`, `ColisionFin`, `EscenaCargada`, `EscenaDescargada` or `PasoFijo`. |
| `static const char * nombreColision(int tipoContacto)` | Returns the name of the collision event for the contact type (1 `ColisionInicio`, 2 `ColisionPersistencia`, 3 `ColisionFin`), or an empty string for other values. |
| `std::int64_t suscribir(Dueno dueno,const Filtro & filtro,Oyente oyente,Funcion liberar={})` | Registers a listener with the given filter associated with `dueno`; if the filter carries `claveUnica` and the owner already has an active subscription with the same event and key, it releases it before creating the new one. Returns an id greater than 0, or 0 if the listener is empty or the event name is missing (in that case it calls `liberar`). |
| `bool desuscribir(std::int64_t id)` | Removes the subscription with that id and releases it, deferring the release if its listener is running. Returns `false` if the id is not positive or does not exist. |
| `void quitarDe(Dueno dueno)` | Removes and releases all subscriptions of `dueno`; with `nullptr` it removes all of them. |
| `std::size_t oyentes(Dueno dueno=nullptr) const` | Returns the number of subscriptions of `dueno`, or the total if it is `nullptr`. |
| `std::size_t oyentesDeEvento(const std::string & nombreEvento) const` | Returns the number of subscriptions to the given event, or the total if the name is empty. It reads it from the per-event-name count, without walking the subscriptions. |
| `bool hayOyentesDeColision() const` | Returns `true` if any subscription listens to `ColisionInicio`, `ColisionPersistencia` or `ColisionFin`. The scene checks it before building the data of each collision. |
| `bool publicarPersonalizado(const std::string & nombre,const std::string & datos,void * emisor=nullptr)` | Synchronously emits a custom event with the payload `datos` and the optional emitter. Returns `false` if the name is empty or is a reserved engine event. |
| `void emitirMotor(const Datos & datos)` | Emits a copy of the event with origin `Motor`; does nothing if the name is empty. Reserved for engine subsystems. |
| `void emitirColision(int tipoContacto,const DatosColision & colision)` | Builds and emits the collision event corresponding to the contact type (1 to 3) with the given data; ignores unknown types. |
| `void emitirPasoFijo(float segundos)` | Emits the `PasoFijo` event with the physics substep duration in seconds as text, only if at least one listener is subscribed to that event. |
| `static EventosScript & global()` | Returns the process's single instance of the event bus, created on the first call. |
| `static bool coincide(const Filtro & filtro,const Datos & datos)` | Returns `true` if the event matches the filter: same name, the filtered object (if any) is the emitter or one of the collision objects, and the filtered tags match those of the collision in any order. With tags in the filter, an event that is not a collision does not match. |
| `void emitirInterno(const Datos & datos)` | Takes, in id order, the active subscriptions that match the event and calls each listener with the current `TareasScript` owner set, catching and logging their exceptions and releasing those removed during their call. Discards the emission with a message on `std::cerr` if the maximum depth of 16 has been reached. |
| `void soltar(const std::shared_ptr<Suscripcion> & s)` | Marks the subscription as inactive and, if its listener is not running, deletes it and invokes its `liberar`; otherwise the release happens when the current call finishes. |
| `void sumarAlConteo(const std::string & nombreEvento)` | Adds one subscription to the per-event-name count used by `oyentesDeEvento` and `hayOyentesDeColision`. |
| `void restarDelConteo(const std::string & nombreEvento)` | Subtracts one subscription from the event's count and removes the entry when it reaches zero. |

#### `enum EventosScript::Origen`

Origin of an event: `Motor` (1) for those emitted by internal subsystems or `Personalizado` (2) for those published by scripts.

#### `struct EventosScript::DatosColision`

Data of a collision event: contact type (1 begin, 2 persist, 3 end), objects and colliders involved with their ids, names and tags, contact point and normal, impulse, and whether it is a sensor.

#### `struct EventosScript::Datos`

Event received by a listener: name, origin, text payload `datos`, optional emitter object and, if `esColision` is true, the collision data.

#### `struct EventosScript::Filtro`

Criterion of a subscription: event name (required), optional object that must be the emitter or take part in the collision, optional tags of the collision objects, and a `claveUnica` that prevents duplicate subscriptions from the same owner.

#### `struct EventosScript::Suscripcion`

Internal state of a subscription: id, owner, filter, listener, release function, `activa` flag and `enUso` counter of in-progress calls.

### [`Behaviour/IScriptBehaviour.h`](../../FunshiEngineGL/src/Behaviour/IScriptBehaviour.h)

#### `class IScriptBehaviour`

Base interface of the C++ script behaviours that the engine loads from dynamic libraries through the `FUNSHI_CREAR_COMPORTAMIENTO` factory. Defines the lifecycle (`onStart`, `onUpdate`, collisions, `onEnable`, `onDisable`, `onStop`), receives injected the `api` table for accessing the `GameObject` and the `servicios` table, and provides helpers that check the version of those tables before using tasks, screen effects, layers, networking, scenes, save-game data, time and materials.

| Function | Description |
|---|---|
| `virtual ~IScriptBehaviour()` | Empty virtual destructor that allows destroying derived behaviours through a pointer to the interface. |
| `virtual void onStart(GameObject * owner) = 0` | Pure virtual method that the engine invokes once when starting the behavior on its owning `GameObject`. |
| `virtual void onUpdate(GameObject * owner,float deltaTime) = 0` | Pure virtual method that the engine invokes every frame with the owner and the elapsed time `deltaTime` in seconds. |
| `virtual void onCollisionEnter(GameObject * owner,Collider * propio,Collider * otro)` | Virtual hook invoked when its own collider starts touching another; the base implementation does nothing. |
| `virtual void onCollisionStay(GameObject * owner,Collider * propio,Collider * otro)` | Virtual hook invoked while its own collider remains in contact with another; the base implementation does nothing. |
| `virtual void onCollisionExit(GameObject * owner,Collider * propio,Collider * otro)` | Virtual hook invoked when its own collider stops touching another; the base implementation does nothing. |
| `virtual void conectarApi(const MotorScript::ApiScriptGameObject * tabla)` | Receives the table of `GameObject` access functions implemented in the engine executable and stores it in `api`, so that the script library does not link engine symbols. |
| `virtual void onEnable(GameObject * owner)` | Virtual hook invoked in Play when the `GameObject` becomes active, even due to changes in its ancestors; the base implementation does nothing. |
| `virtual void onDisable(GameObject * owner)` | Virtual hook invoked in Play when the `GameObject` becomes inactive, even due to changes in its ancestors; the base implementation does nothing. |
| `virtual void onStop(GameObject * owner)` | Virtual hook invoked when leaving Play mode so that the script releases its resources; the base implementation does nothing. |
| `int enSegundoPlano(std::function<void ()> trabajo,std::function<void ()> alTerminar={})` | Queues `trabajo` on a worker thread and, when finished, runs `alTerminar` on the main thread; the task belongs to the script and is cancelled when it is stopped, reloaded or the scene changes (requires v20 services). Returns the task id, or 0 if it could not be queued. |
| `int enHiloPrincipal(std::function<void ()> funcion)` | Queues the function to run on the main thread before the next `onUpdate`; it can be called from a background job (requires v20 services). Returns the task id, or 0 if it could not be queued. |
| `int despues(float segundos,std::function<void ()> funcion)` | Schedules the function to run on the main thread after `segundos` of game time, not counting the pause (requires v20 services). Returns the task id, or 0 if it could not be scheduled. |
| `bool cancelarTarea(int id)` | Cancels the task with that id. Returns `false` if it does not exist or there are no v20 services. |
| `bool tareaCancelada() const` | Inside a background job, returns `true` if the current task was cancelled, so that it can finish early. |
| `bool esHiloPrincipal() const` | Returns `true` if running on the main thread; without v20 services it always returns `true`. |
| `bool fijarEfectoPantalla(const char * nombre,float intensidad,float segundos=0.0f)` | Enables or adjusts the screen effect defined by the project's fragment shader `nombre`, bringing its intensity (0 to 1) to the given value over `segundos` (0 applies immediately); it is only visible in the game (requires v28 services). Returns `false` if it was not applied. |
| `float efectoPantalla(const char * nombre) const` | Returns the current intensity of the given screen effect, or 0 if it does not exist or there are no v28 services. |
| `bool fijarParametroEfectoPantalla(const char * nombre,int indice,float valor)` | Sets the numeric parameter at index `indice` of the given screen effect (requires v28 services). Returns `false` if it was not applied. |
| `void quitarEfectosPantalla()` | Removes all active screen effects (requires services v28). |
| `bool raycastCapas(float ox,float oy,float oz,float dx,float dy,float dz,float alcance,unsigned int mascaraCapas,float * distancia=nullptr,void ** collider=nullptr)` | Casts a ray from the origin in the given direction up to `alcance` that only hits colliders of the layers included in `mascaraCapas`; if it hits, writes the distance and the collider into the optional pointers (requires services v29). Returns `true` if there was a hit. |
| `bool raycastIgnorando(float ox,float oy,float oz,float dx,float dy,float dz,float alcance,const GameObject * ignorarObjeto,unsigned int mascaraCapas=0xFFFFFFFFu,float * distancia=nullptr,void ** collider=nullptr)` | Casts a layer-filtered ray that ignores the colliders of `ignorarObjeto`, and writes the distance and the hit collider into the optional pointers (requires services v30). Returns `true` if there was a hit. |
| `unsigned int mascaraDeCapa(const char * nombre) const` | Returns the mask bit of the layer with that name, combinable with `\|`, or 0 if it does not exist or there are no v29 services. |
| `bool cuerpoDormido(const GameObject * objeto) const` | Returns `true` if the object's physics body is asleep (requires v29 services). |
| `bool despertarCuerpo(GameObject * objeto)` | Wakes up the object's physics body. Returns `false` if it has no body or there are no v29 services. |
| `const char * calidadPerfil() const` | Returns the current graphics quality profile (`bajo`, `medio`, `alto` or `personalizado`); without v29 services it returns `personalizado`. |
| `bool calidadFijarPerfil(const char * perfil)` | Applies the given graphics quality profile. Returns `false` if the profile is not valid or there are no v29 services. |
| `template<class T,void (T::* Metodo)(float)> std::int64_t alPasoFijo(T * propio)` | Subscribes the method `Metodo` of `propio` to the `PasoFijo` event, so that it is invoked at the start of each physics fixed substep with its duration in seconds; the subscription is released when the script is stopped or unloaded (requires v29 services). Returns the subscription id, or 0 if it could not. |
| `MotorScript::Red red() const` | Returns a `MotorScript::Red` wrapper over this script's network services. |
| `MotorScript::Escenas escenas() const` | Returns a `MotorScript::Escenas` wrapper over this script's scene services. |
| `MotorScript::Partida partida() const` | Returns a `MotorScript::Partida` wrapper over this script's match data. |
| `void cerrarJuego() const` | Requests closing the game if the v32 services offer the operation. |
| `void fijarEscalaTiempo(float escala) const` | Sets the game's global time scale if the v32 services offer the operation. |
| `float escalaTiempo() const` | Returns the game's global time scale, or 1 if the v32 services do not offer it. |
| `float deltaTimeSinEscala() const` | Returns the duration of the last frame in seconds without applying the time scale, or 0 if the v32 services do not offer it. |
| `std::vector<GameObject * > objetosConEtiqueta(const char * etiqueta) const` | Returns all the `GameObject` with the given tag, first querying the total and then filling a vector of the exact size; empty if there are no v15 services or the tag is null. |
| `std::vector<GameObject * > objetosConNombre(const char * nombre) const` | Returns all the `GameObject` with the given name, first querying the total and then filling a vector of the exact size; empty if there are no v15 services or the name is null. |
| `bool materialFijarOpacidad(GameObject * objeto,float opacidad) const` | Sets the opacity of the object's material through `api` v19. Returns `false` if it was not applied or the operation is not available. |
| `bool materialFijarModoTransparencia(GameObject * objeto,int modo,float umbralRecorte=0.5f) const` | Sets the transparency mode of the object's material and the cutoff threshold used in cutout mode, through `api` v19. Returns `false` if it was not applied. |
| `bool materialFijarUvOffset(GameObject * objeto,float u,float v) const` | Sets the UV coordinate offset of the object's material through `api` v19. Returns `false` if it was not applied. |
| `bool materialFijarUvScale(GameObject * objeto,float u,float v) const` | Sets the UV coordinate scale of the object's material through `api` v19. Returns `false` if it was not applied. |
| `bool materialFijarShader(GameObject * objeto,const char * rutaFragment,const char * rutaVertex=nullptr) const` | Assigns to the object's material the fragment shader `rutaFragment` and, optionally, the vertex shader `rutaVertex` through `api` v19; a null or empty path restores the standard shader. Returns `false` if it was not applied. |
| `int modeloCantidadVertices(const GameObject * objeto) const` | Returns the number of vertices of the object's model, or 0 if it has no model or `api` v19 is not available. |
| `int modeloLeerVertices(const GameObject * objeto,float * outXyz,int maxVertices) const` | Copies up to `maxVertices` XYZ positions of the object's model into `outXyz` and returns the number copied, or 0 if it could not. |
| `bool modeloActualizarVertices(GameObject * objeto,const float * xyz,int cantidadVertices,bool recalcularNormales=true) const` | Replaces the local positions of the vertices of the object's model with those of `xyz` (cloning the shared mesh if needed) and, if `recalcularNormales` is true, recomputes the normals. Returns `false` if it was not applied. |
| `virtual std::vector<ReflejoScripts::DefCampo> camposReflejados() const` | Returns the definitions of the script's editable fields; scripts that use the `REFLECT_*` macros implement it, and the base version returns an empty vector. |

#### `struct IScriptBehaviour::ParTareas`

Pair of functions (`primera` and `segunda`) stored on the heap to pass capturing lambdas to the C tasks interface, with static functions to run and release them.

| Function | Description |
|---|---|
| `static void correrPrimera(void * d)` | Runs the `primera` function of the `ParTareas` pointed to by `d`. |
| `static void correrSegunda(void * d)` | Runs the `segunda` function of the `ParTareas` pointed to by `d`. |
| `static void liberar(void * d)` | Destroys the `ParTareas` pointed to by `d`. |

### [`Behaviour/ManifiestoScriptsPrecompilados.h`](../../FunshiEngineGL/src/Behaviour/ManifiestoScriptsPrecompilados.h)

#### `struct EntradaScriptPrecompilado`

Entry of a precompiled scripts manifest: relative path of the source, class, language and relative path of the compiled artifact.

#### `struct ManifiestoScriptsPrecompilados`

Manifest that associates the script sources of an exported project with their compiled artifacts in `scripts_bin`, together with the format version, the scripting runtime and API versions, and the platform. Provides static functions to write and read it as JSON and to locate the artifact of a script with a mutex-protected cache.

| Function | Description |
|---|---|
| `static std::string normalizarRutaRelativa(const std::string & ruta)` | Converts `\` into `/`, removes `./` prefixes and leading slashes and collapses repeated slashes; returns the resulting path. |
| `static std::string extraerClaveRelativa(const std::string & dirBase,const std::string & fuente)` | Computes the relative key of a source: its canonical path relative to `dirBase` if it lies inside it; otherwise, the part from the last `scripts/` folder with the `Scripts/` prefix; and as a last resort the normalized path. Returns an empty string if `fuente` is empty. |
| `static std::string rutaPorDefecto(const std::string & dirBase)` | Returns the path `scripts_bin/manifiesto.json` within `dirBase`, or an empty string if `dirBase` is empty. |
| `static std::string directorioBaseRuntime()` | Returns the base directory of precompiled scripts: the value of the `FUNSHI_PRECOMPILED_DIR` environment variable if it is set and non-empty, or the executable's directory. |
| `static bool escribir(const std::string & rutaArchivo,const ManifiestoScriptsPrecompilados & manifiesto)` | Writes the manifest as indented JSON to `rutaArchivo`, creating the necessary directories, normalizing the entries' paths and deriving `apiVersion` from `runtimeVersion` if it is empty; invalidates the cache of that file. Returns `false` if the path is empty or the write fails. |
| `static bool leer(const std::string & rutaArchivo,ManifiestoScriptsPrecompilados & salida)` | Reads the JSON manifest from `rutaArchivo` into `salida`, normalizing paths, deriving `apiVersion` if missing and discarding entries without an artifact or without a language. Returns `false` if the file cannot be opened or parsed, is not an object or its `version` is less than 1. |
| `static bool buscarArtefacto(const std::string & dirBase,const std::string & fuente,const std::string & clase,const std::string & lenguaje,int runtimeEsperado,std::string & rutaArtefactoOut,std::string & errorOut)` | Looks up in the manifest of `dirBase` (cached under a mutex and reloaded if it changed) the source's artifact by language, path and class, then by language and path, and finally by file name if it is unique. Returns `true` and its path in `rutaArtefactoOut` if it exists on disk; returns `false`, with a message in `errorOut`, if the runtime version does not match `runtimeEsperado`. |

### [`Behaviour/ManifiestoScriptsPrecompilados.cpp`](../../FunshiEngineGL/src/Behaviour/ManifiestoScriptsPrecompilados.cpp)

#### `struct (anonymous)::CacheManifiesto`

In-memory cache of a precompiled scripts manifest read from disk, invalidated by the file's modification date and size, with indices by language and path plus class, by language and path, and by language and file name (with a match count).

#### Free and internal functions

| Function | Description |
|---|---|
| `std::string aMinusculas(std::string s)` | Returns a copy of the string with its ASCII characters converted to lowercase. |
| `bool mismaRutaRelativa(const std::string & a,const std::string & b)` | Compares two relative paths: on Windows case-insensitively; on other systems it requires exact equality, unless both start with `scripts/` in any case combination and the rest matches. |
| `std::string nombreArchivo(const std::string & ruta)` | Returns the last component of a path, splitting by `/` or `\`. |
| `std::string claveRutaNorm(const std::string & rutaRel)` | Normalizes a relative path for use as a lookup key: on Windows it converts it to lowercase; on other systems it only rewrites a `scripts/` prefix in lowercase. |
| `std::mutex & mutexCacheManifiesto()` | Returns the static mutex that protects the map of manifest caches. |
| `std::unordered_map<std::string,CacheManifiesto> & mapaCacheManifiesto()` | Returns the static map of manifest caches indexed by the manifest file's path. |

### [`Behaviour/RedScript.h`](../../FunshiEngineGL/src/Behaviour/RedScript.h)

#### `enum MotorScript::CanalRed`

Send channel of a network message: `NoConfiable` (may be lost), `Confiable` (always arrives, in any order) or `EnOrden` (always arrives, in the order it was sent).

#### `enum MotorScript::MotivoRed`

Reason why a connection was dropped or failed, for example `CerradaPorOtro`, `SinRespuesta`, `ServidorLleno`, `VersionDistinta`, `JuegoDistinto`, `ClaveIncorrecta`, `EnvioPerdido`, `CerradaLocal`, `RechazadoPorServidor`, `Expulsado`, `NombreNoResuelto` or `SinEntrada`; `Ninguno` indicates that there is no reason.

#### `class MotorScript::EscritorMensaje`

Binary network message builder for scripts: appends 32-bit little-endian integers and floats, booleans as one byte, strings prefixed by their 16-bit length, and raw bytes, with a chainable interface.

| Function | Description |
|---|---|
| `EscritorMensaje & entero(std::int32_t v)` | Appends a 32-bit little-endian integer and returns the writer itself. |
| `EscritorMensaje & real(float v)` | Appends a little-endian 32-bit `float` and returns the writer itself. |
| `EscritorMensaje & logico(bool v)` | Appends a byte 1 or 0 according to the boolean value and returns the writer itself. |
| `EscritorMensaje & texto(const std::string & v)` | Appends the text length as a 16-bit little-endian integer followed by its bytes, truncating to 65535 bytes, and returns the writer itself. |
| `EscritorMensaje & bytes(const void * datos,int tam)` | Appends `tam` raw bytes from `datos` (nothing if the pointer is null or `tam` is not positive) and returns the writer itself. |
| `const void * datos() const` | Returns a pointer to the assembled content of the message. |
| `int tam() const` | Returns the size in bytes of the built message. |
| `void vaciar()` | Clears the message contents to reuse the writer. |
| `EscritorMensaje & poner(const void * v,int n)` | Copies a 4-byte value, reverses its order if the machine is not little-endian and appends the first `n` bytes to the message; returns the writer itself. |
| `static bool esLittleEndian()` | Returns `true` if the machine stores integers in little-endian. |

#### `class MotorScript::LectorMensaje`

Sequential reader of a network message built with `EscritorMensaje`, which reads the values in the same order; if data is missing it returns 0, `false` or an empty string and `ok()` becomes `false`. It does not copy the buffer.

| Function | Description |
|---|---|
| `LectorMensaje(const void * datos,int tam)` | Constructs a reader over the given buffer, without copying it; with a null pointer the size stays at 0. |
| `std::int32_t entero()` | Reads a 32-bit little-endian integer, or returns 0 and marks the failure if fewer than 4 bytes remain. |
| `float real()` | Reads a little-endian 32-bit `float`, or returns 0 and marks the failure if 4 bytes do not remain. |
| `bool logico()` | Reads a byte and returns `true` if it is non-zero, or `false` and marks the failure if no data remains. |
| `std::string texto()` | Reads a text preceded by its 16-bit length, or returns an empty string and flags the failure if the message does not contain the full length or bytes. |
| `const void * datos() const` | Returns the pointer to the complete message buffer. |
| `int tam() const` | Returns the total size of the message in bytes. |
| `int quedan() const` | Returns the number of bytes remaining to be read. |
| `bool ok() const` | Returns `false` if any read found that data was missing. |
| `bool falta()` | Marks the read as failed, moves the position to the end of the buffer and returns `false`. |
| `void sacar(void * v)` | Copies 4 bytes from the current position into `v`, reversing the order if the machine is not little-endian, and advances; if fewer than 4 bytes remain it flags the failure without writing. |

#### `class MotorScript::Red`

C++ wrapper for scripts over the networking services of `ScriptServices` (requires version 21; the shared scene change requires 22). Allows starting a server or connecting as a client, querying the state and the players, sending and receiving messages by type and channel, and subscribing to connection, disconnection, join and scene-ready notifications; it is obtained from `IScriptBehaviour::red()` and used from the main thread.

| Function | Description |
|---|---|
| `explicit Red(const ScriptServices * s)` | Constructs the wrapper over the services table; if it is null or of a version lower than 21 it stores `nullptr` and all operations have no effect. |
| `bool disponible() const` | Returns `true` if the engine offers the network services. |
| `bool iniciarServidor(int puerto,int maxJugadores=8,const std::string & clave="",unsigned idJuego=0,bool dedicado=false,const std::string & ipEscucha="") const` | Opens a match as a server on the given port, with a maximum number of players, an optional password (empty admits anyone), an `idJuego` that rejects other games if it is not 0, the optional listening IP and, with `dedicado`, without local player 0. Returns `false` if it could not start. |
| `bool conectar(const std::string & direccion,int puerto,const std::string & clave="",const std::string & datosEntrada="",unsigned idJuego=0) const` | Starts the client connection to the given address (IP or name) and port with the key, the `datosEntrada` text that the server receives in `alPedirEntrada` and the `idJuego`. Returns `false` if it could not be started. |
| `void desconectar() const` | Closes the current match or connection. |
| `bool expulsar(int jugador) const` | From the server, kicks the player with that id. Returns `false` if it could not. |
| `bool esServidor() const` | Returns `true` if this engine is running a game session as the server. |
| `bool conectando() const` | Returns `true` if a client connection is in progress that has not yet completed the join. |
| `bool estaConectado() const` | Returns `true` if it is connected as a client within a game session. |
| `bool enPartida() const` | Returns `true` if it is a server or a connected client. |
| `int miId() const` | Returns the own player id: 0 for the server, 1 or more for the clients, or -1 without a match. |
| `std::vector<int> jugadores() const` | Returns the ids of the players in the match, first querying the total and then filling the vector. |
| `float ping(int jugador=0) const` | Returns the round-trip time in milliseconds with the given player (on the client, with the server), or -1 if it is not known or there are no services. |
| `float perdida(int jugador=0) const` | Returns the fraction of packets lost (0 to 1) with the given player, or 0 if there are no services. |
| `MotivoRed ultimoMotivo() const` | Returns the reason for the last connection drop or failure, or `MotivoRed::Ninguno`. |
| `bool enviar(int jugador,const std::string & tipo,const EscritorMensaje & m,CanalRed canal=CanalRed::EnOrden) const` | Sends the given player the message built with the given type and channel. Returns `false` if it could not be sent. |
| `bool enviar(int jugador,const std::string & tipo,const void * datos,int tam,CanalRed canal=CanalRed::EnOrden) const` | Sends the given player `tam` bytes of `datos` with the given type and channel; player -1 sends to everyone from the server or to the server from a client. Returns `false` if it could not be sent. |
| `bool enviarATodos(const std::string & tipo,const EscritorMensaje & m,CanalRed canal=CanalRed::EnOrden) const` | Sends the message to all players if it is the server, or to the server if it is a client. Returns `false` if it could not be sent. |
| `bool recibir(int & jugador,std::string & tipo,std::vector<std::uint8_t> & datos) const` | Takes the next message that no listener took and writes the player, the type and the bytes into the output parameters, first querying its size. Returns `false` if there are no messages. |
| `int alRecibir(const std::string & tipo,std::function<void (int jugador,LectorMensaje & mensaje)> f) const` | Registers a function that receives the sending player and a `LectorMensaje` for each message of the given type. Returns an id for `quitarOyente`, or 0 if it could not. |
| `int alConectarJugador(std::function<void (int jugador)> f) const` | On the server, registers a function invoked with the id of each player who joins. Returns the listener id, or 0 if it could not. |
| `int alDesconectarJugador(std::function<void (int jugador,MotivoRed motivo)> f) const` | On the server, registers a function invoked with the id and the reason when a player leaves. Returns the listener id, or 0 if it could not. |
| `int alConectarse(std::function<void ()> f) const` | On the client, registers a function invoked when joining the game completes. Returns the listener id, or 0 if it could not. |
| `int alFallarConexion(std::function<void (MotivoRed motivo)> f) const` | On the client, registers a function invoked with the reason when joining the game failed. Returns the listener id, or 0 if it could not. |
| `int alPerderConexion(std::function<void (MotivoRed motivo)> f) const` | On the client, registers a function invoked with the reason when an already established connection drops. Returns the listener id, or 0 if it could not. |
| `int alPedirEntrada(std::function<bool (int jugador,const std::string & texto)> f) const` | On the server, registers a function that receives the player and the join text of whoever wants to join; if it returns `false`, the join is rejected. Returns the listener id, or 0 if it could not. |
| `bool quitarOyente(int id) const` | Removes the network listener with that id. Returns `false` if it did not exist. |
| `bool cambiarEscenaParaTodos(const std::string & escena) const` | From the server, switches to the given scene together with all players; those who join later go directly to it, and messages wait for the new scene's scripts while it loads (requires v22). Returns `false` if it was not accepted. |
| `int alEscenaListaEnTodos(std::function<void (const std::string & escena)> f) const` | On the server, registers a function invoked with the scene name when all players have finished loading it (requires v22). Returns the listener id, or 0 if it could not. |
| `int suscribir(int aviso,const std::string & tipo,std::function<void (AvisoRedScript &)> f) const` | Creates an `Oyente` on the heap and registers it with `redSuscribir` for the given notice and message type; the engine takes over its release. Returns the id, or 0 if the function is empty or there are no services. |

#### `struct MotorScript::Red::Oyente`

Adapter that stores a network listener's `std::function` on the heap and exposes `llamar` and `liberar` for the C services interface.

| Function | Description |
|---|---|
| `static void llamar(void * d,AvisoRedScript * a)` | Invokes the function of the listener pointed to by `d` with the received network notice. |
| `static void liberar(void * d)` | Destroys the `Oyente` pointed to by `d`. |

### [`Behaviour/ScriptAudioHandles.h`](../../FunshiEngineGL/src/Behaviour/ScriptAudioHandles.h)

#### `class ScriptAudioHandles`

List of sound handles started by scripts, which allows removing them individually and stopping them all at once with a stop function provided by the caller.

| Function | Description |
|---|---|
| `void registrar(int handle)` | Adds the handle to the list if it is greater than or equal to 0. |
| `void retirar(int handle)` | Removes all occurrences of the handle from the list. |
| `template<typename Detener> void detenerTodos(Detener && detener)` | Invokes `detener` with each registered handle and empties the list. |

### [`Behaviour/ScriptGameObject.h`](../../FunshiEngineGL/src/Behaviour/ScriptGameObject.h)

#### `struct MotorScript::ApiScriptGameObject`

Table of function pointers that the engine hands to each script to operate on a `GameObject` (name, local and global transformation, `RigidBody` physics, tags, particles, animators, sprites, cameras, materials, terrain, bones and mesh vertices) without the script library linking against the engine. Its fields are only ever appended at the end, and the final `version` field lets scripts check which functions exist.

#### `struct MotorScript::AvisoRedScript`

Data received by a network listener: notification code (1 to 8), player involved, disconnection reason and, depending on the notification, the message type, bytes, size and channel, the join text or the scene, and the `aceptar` flag that the `PedirEntrada` listener sets to `false` to reject. The pointers are only valid during the call.

#### `struct MotorScript::AvisoEscenaScript`

Data received by a scene listener through the C interface: notification (1 `CargarEscena`, 2 `DescargarEscena`), the scene that was opened or is being left, and the other scene involved. The strings are only valid during the call.

#### `struct MotorScript::FiltroEventoScriptC`

Subscription filter for the global event bus in the C interface: event name (required), optional object, optional tags of the participants in a collision, and an optional key that prevents duplicates per script instance.

#### `struct MotorScript::EventoScriptC`

Event delivered to a global bus listener in the C interface: name, origin (1 engine, 2 custom), text payload, emitter and, for collisions, contact type, objects, colliders, ids, names, tags, point, normal, impulse and whether it is a sensor. The strings are only valid during the call.

#### `struct MotorScript::ScriptServices`

Table of function pointers with the scene services for scripts: audio and music, object lookup and creation, keyboard, mouse and action input, physics and raycast, prefabs, web and native interfaces, networking, scenes, save-game data, background tasks, events, screen effects, navigation, window and loading screen. It only grows by appending fields at the end, and its `version` field lets scripts check the availability of each group.

#### `struct MotorScript::ServiciosEscenasScript`

Set of callbacks with an opaque `contexto` that `GameScene` provides when entering Play so that the script services can request scene changes, query the current scene and the list of scenes, and carry or keep objects across scenes. The returned strings are valid until the next scene change.

#### `struct MotorScript::EstadoPantallaCarga`

Loading screen state shared between scripts, `GameScene` and the main loop: whether it is enabled and visible, the image path, the text (by default `Cargando...`) and the RGBA background color.

#### Free and internal functions

| Function | Description |
|---|---|
| `const ApiScriptGameObject * tablaApi()` | Returns the static `ApiScriptGameObject` table (version 19) that the engine injects into scripts, with each function wrapped by `GuardiaHiloScript` so that it only acts from the main thread, except `imprimirConsola`, which can be called from any thread. |
| `const ScriptServices * tablaServicios()` | Returns the static `ScriptServices` table (version 32) that the engine injects into scripts; almost all its functions are wrapped by `GuardiaHiloScript` and only act from the main thread, while the task functions can be called from any thread. |
| `void inyectarServiciosScript(AudioEngine * audio,SceneRegistry * escena,InputScripts * input,PhysicsEngine * fisica=nullptr,EditorController * editor=nullptr,EstadoInterfaces * interfaces=nullptr,SistemaParticulas * particulas=nullptr,bool (* fijarCamara)(void * contexto,GameObject * camara)=nullptr,void * contextoCamara=nullptr)` | Connects the script services with the scene's subsystems (audio, registry, input, physics, editor, interfaces, particles and camera callback). When disconnecting with null audio, scene and input it stops the script sounds and removes the screen effects; without a scene it discards the object requests and the navigation grid. |
| `void inyectarEscenasScript(const ServiciosEscenasScript * servicios)` | Copies the scene callbacks that the script services will use; with `nullptr` it disconnects them. |
| `void procesarPeticionesObjetos()` | Applies at the end of the frame the requests accumulated by the scripts: inserts the new objects (registering their `RigidBody` in physics), adds the pending components ensuring that there is a single collider and that the body requires a collider, and destroys the marked objects. Without an editor or scene it discards all requests. New objects are inserted in batch mode: the scene's flat view is rebuilt only once, before components and removals are applied. Parents, target objects and objects to destroy are resolved by their `ObjetoHandle`: a request whose object was deleted earlier is not applied, even if another object occupies its address. |
| `void esperarGuardadosUsuarioPendientes()` | Blocks the calling thread until the counter of asynchronous saves in progress reaches 0; used when stopping Play and before shutting down the shared pool. |
| `bool cierreJuegoSolicitado()` | Returns whether a script requested closing the game, without consuming the request. |
| `bool consumirSolicitudCierreJuego()` | Returns whether there was a request to close the game and clears it in the same atomic operation. |
| `void fijarDeltaTimeSinEscala(float dt)` | Atomically stores the duration of the last unscaled frame, so that scripts can read it. |
| `float obtenerEscalaTiempo()` | Returns the global time scale, read atomically. |
| `void fijarEscalaTiempoMotor(float escala)` | Stores the global time scale clamped between 0 and 10; a non-finite value leaves it at 1. |
| `const EstadoPantallaCarga & estadoPantallaCarga()` | Returns a reference to the shared state of the loading screen. |
| `void fijarPantallaCargaVisibleMotor(bool visible)` | Marks the loading screen as visible or hidden; the engine uses it while loading a scene. |
| `void reiniciarEstadoRuntimeV32()` | Resets the shared script execution state: clears the quit request, sets the time scale back to 1 and the unscaled delta to 0, restores the default loading screen and clears the window-modified flag. |
| `void capturarEstadoVentanaEditor()` | On entering Play, saves a copy of the window's size, fullscreen and vertical sync (and of the in-memory values without a window) and clears the window modified flag. |
| `void restaurarEstadoVentanaEditorSiModificada()` | If any script changed the window during Play, restores the window state captured on entry and the in-memory values; if there were no changes it does nothing. |

### [`Behaviour/ScriptGameObject.cpp`](../../FunshiEngineGL/src/Behaviour/ScriptGameObject.cpp)

#### Free and internal functions

| Function | Description |
|---|---|
| `float posicionEje(const void * objeto,int eje)` | Returns the component `eje` (0 X, 1 Y, 2 Z) of the local position of the object's `Transform`, or 0 if the object is null or has no `Transform`. |
| `Transform * transformDe(void * objeto)` | Returns the `Transform` component of the pointed-to `GameObject`, or `nullptr` if the pointer is null or it does not have one. |
| `void sincronizarFisicaSubarbol(Entity * raiz)` | Recursively traverses the entity and its children and, for each `RigidBody`, copies the object's transform to the physics body with `syncGameObjectToPhysics`. |
| `void fijarPosicion(void * objeto,float x,float y,float z)` | Sets the object's local position if it differs from the current one by more than 1e-6 and synchronizes with physics the bodies of the object and its descendants. |
| `void fijarEscala(void * objeto,float x,float y,float z)` | Sets the object's local scale if it differs from the current one by more than 1e-6 and synchronizes with physics the bodies of the object and its descendants. |
| `void fijarRotacionEjes(void * objeto,float angulo,float x,float y,float z)` | Sets the object's local rotation as an angle in radians (converted to degrees) around the axis (x, y, z) if it changes, and synchronizes the object's subtree with physics. |
| `void fijarRotacionCuaternionObjeto(void * objeto,float x,float y,float z,float w)` | Normalizes the quaternion (x, y, z, w), converts it to angle and axis and applies it with `fijarRotacionEjes`; ignores non-finite components and uses the identity rotation if the norm or the angle is almost zero. |
| `void fijarRotacionEulerObjeto(void * objeto,float pitchRad,float yawRad,float rollRad)` | Converts Euler angles in radians (pitch, yaw, roll) to a quaternion in intrinsic Y-X-Z order and applies it to the object; ignores non-finite values. |
| `bool fijarVelocidadHorizontal(void * objeto,float x,float z)` | Sets the world velocity of the object's `RigidBody` on the X and Z axes. Returns `false` if the object has no body or the body rejects the operation. |
| `bool saltar(void * objeto,float velocidad)` | Applies a jump with the given vertical velocity to the object's `RigidBody`, only if the body is grounded. Returns `false` if it has no body or cannot jump. |
| `RigidBody * cuerpoDe(const void * objeto)` | Returns the `RigidBody` of the pointed object, or `nullptr` if the pointer is null or it has no physics body. |
| `float masaObjeto(const void * objeto)` | Returns the mass of the object's `RigidBody`, or 0 if it has no body. |
| `bool fijarMasaObjeto(void * objeto,float masa)` | Sets the mass of the object's `RigidBody`. Returns `false` if it has no body or the value is rejected. |
| `bool usaGravedadObjeto(const void * objeto)` | Returns `true` if the object's `RigidBody` uses gravity; `false` if it has no body. |
| `bool fijarUsoGravedadObjeto(void * objeto,bool usar)` | Enables or disables gravity on the object's `RigidBody`. Returns `false` if it has no body. |
| `float escalaGravedadObjeto(const void * objeto)` | Returns the gravity scale factor of the object's `RigidBody`, or 0 if it has no body. |
| `bool fijarEscalaGravedadObjeto(void * objeto,float escala)` | Sets the gravity scale factor of the object's `RigidBody`. Returns `false` if it has no body or the value is rejected. |
| `float friccionObjeto(const void * objeto)` | Returns the friction of the object's `RigidBody`, or 0 if it has no body. |
| `bool fijarFriccionObjeto(void * objeto,float friccion)` | Sets the friction of the object's `RigidBody`. Returns `false` if it has no body or the value is rejected. |
| `bool freezeEje(const void * objeto,int eje,bool rotacion)` | Returns whether the given axis of the `RigidBody` has its rotation (with `rotacion` true) or its position frozen; `false` if there is no body. |
| `bool fijarFreeze(void * objeto,bool x,bool y,bool z,bool rotacion)` | Freezes or releases, per axis, the rotation (with `rotacion` true) or the position of the object's `RigidBody`. Returns `false` if it has no body. |
| `const char * etiquetaObjeto(const void * objeto)` | Returns the object's tag as a C string valid while the object exists, or an empty string if the pointer is null. |
| `bool tieneEtiqueta(const void * objeto,const char * etiqueta)` | Returns `true` if the object exists and its tag is equal to the given one; `false` if the tag is null or empty. |
| `void * objetoDeCollider(const void * collider)` | Returns the `GameObject` that owns the pointed-to `Collider`, or `nullptr` if the collider is null. |
| `float rotacionEje(void * objeto,int indice)` | Returns component `indice` of the `Transform`'s axis-angle rotation: index 0 is the angle converted to radians and 1 to 3 are the axis components; 0 if there is no `Transform`. |
| `float escalaEje(void * objeto,int indice)` | Returns component `indice` of the `Transform` local scale, or 1 if the object has no `Transform`. |
| `void imprimirConsola(const char * texto)` | Writes the text to `std::cout` with the `[script]` prefix and a line break, without flushing the buffer, and records it as an info-level diagnostic event of the `Script` module; ignores null texts. |
| `EmisorParticulas * emisorDe(const void * objeto)` | Returns the object's `EmisorParticulas` component, or `nullptr` if it does not have one. |
| `bool emisorActivoObjeto(const void * objeto)` | Returns `true` if the object's particle emitter is active; `false` if it has no emitter. |
| `bool emisorEstablecerActivoObjeto(void * objeto,bool activo)` | Enables or disables the object's particle emitter. Returns `false` if it has no emitter. |
| `bool emisorFijarTasaObjeto(void * objeto,int cantidadPorSegundo)` | Sets the number of particles emitted per second, clamping negative values to 0. Returns `false` if the object has no emitter. |
| `bool emisorEmitirRafagaObjeto(void * objeto,int cantidad)` | Immediately emits `cantidad` particles in the injected particle system, from the object's global position and rotation. Returns `true` if at least one was emitted; `false` if the emitter, the system or the global transformation is missing, or the count is not positive. |
| `Animador2D * animador2DDe(void * objeto)` | Returns the object's `Animador2D` component, or `nullptr` if it does not have one. |
| `bool animador2DFijarRangoObjeto(void * objeto,int primerFrame,int ultimoFrame,float fps,bool bucle)` | Configures the object's `Animador2D` with the frame range (first frame clamped to a minimum of 0), the fps and the loop, and applies the current frame to the object. Returns `false` if there is no animator or `fps` is not finite and positive. |
| `bool animador2DReproducirObjeto(void * objeto,bool reproduciendo)` | Plays or pauses the object's `Animador2D` and applies the current frame. Returns `false` if there is no animator. |
| `bool animador2DReiniciarObjeto(void * objeto)` | Resets the object's `Animador2D` to the first frame and applies it. Returns `false` if there is no animator. |
| `bool spriteFijarTinteObjeto(void * objeto,float r,float g,float b,float a)` | Sets the RGBA tint of the object's `SpriteRenderer`. Returns `false` if it has no sprite or any component is not finite. |
| `bool spriteFijarFlipXObjeto(void * objeto,bool flip)` | Enables or disables horizontal mirroring of the object's `SpriteRenderer`. Returns `false` if it has no sprite. |
| `bool spriteFijarTexturaObjeto(void * objeto,const char * ruta)` | Assigns to the `SpriteRenderer` the texture at the given path converted to absolute with respect to the project, or removes the texture if the path is empty. Returns `false` if there is no sprite or the path is null. |
| `bool estaActivoObjeto(const void * objeto)` | Returns `true` if the object is active in the hierarchy (itself and all its ancestors); `false` if it is null. |
| `void propagarDuenoActivoRigidBodies(GameObject * nodo)` | Recursively traverses the object and its children and tells each `RigidBody` whether its owner is active in the hierarchy. |
| `void fijarActivoObjeto(void * objeto,bool activo)` | Activates or deactivates the object and propagates the new activity state to the `RigidBody` components of its subtree. |
| `bool materialFijarDifusoObjeto(void * objeto,float r,float g,float b)` | Sets the RGB diffuse color of the object's `Material`. Returns `false` if it has no material or any component is not finite. |
| `bool materialFijarEmisionObjeto(void * objeto,float r,float g,float b)` | Sets the RGB emission color of the object's `Material`. Returns `false` if it has no material or any component is not finite. |
| `AnimadorTransform * animadorTransformDe(void * objeto)` | Returns the object's `AnimadorTransform` component, or `nullptr` if it does not have one. |
| `bool animadorClipObjeto(void * objeto,const char * rutaClip)` | Assigns the clip at the given path to the `AnimadorTransform`. Returns `true` if the clip was loaded or the path is empty; `false` if there is no animator, the path is null or the clip could not be loaded. |
| `bool animadorReproducirObjeto(void * objeto)` | Starts playback of the object's `AnimadorTransform`. Returns `false` if there is no animator. |
| `bool animadorPausarObjeto(void * objeto)` | Pauses the object's `AnimadorTransform`. Returns `false` if there is no animator. |
| `bool animadorReiniciarObjeto(void * objeto)` | Resets the object's `AnimadorTransform` and applies the current pose. Returns `false` if there is no animator. |
| `AnimadorEsqueletico * animadorEsqueleticoDe(void * objeto)` | Returns the object's `AnimadorEsqueletico` component, or `nullptr` if it does not have one. |
| `bool esqueletoReproducirClipObjeto(void * objeto,const char * nombreClip,float duracionBlend,bool bucle)` | Plays on the `AnimadorEsqueletico` the clip with that name, with a blend of `duracionBlend` seconds and optional looping. Returns `false` if there is no animator or the name is null. |
| `bool esqueletoFijarVelocidadObjeto(void * objeto,float velocidad)` | Sets the playback speed of the `AnimadorEsqueletico`. Returns `false` if there is no animator or the speed is negative or not finite. |
| `bool esqueletoPausarObjeto(void * objeto)` | Pauses the object's `AnimadorEsqueletico`. Returns `false` if there is no animator. |
| `bool esqueletoReanudarObjeto(void * objeto)` | Resumes the object's `AnimadorEsqueletico`. Returns `false` if there is no animator. |
| `bool camaraFijarFovObjeto(void * objeto,float fovGrados)` | Sets the field of view in degrees of the object's `CameraComponent`, clamped between 5 and 140. Returns `false` if there is no camera or the value is not finite. |
| `float camaraObtenerFovObjeto(const void * objeto)` | Returns the field of view in degrees of the object's camera, or 45 if it has no camera. |
| `bool camaraFijarNearPlaneObjeto(void * objeto,float nearPlane)` | Sets the near plane of the object's camera, clamped between 0.001 and 50. Returns `false` if there is no camera or the value is not finite. |
| `float camaraObtenerNearPlaneObjeto(const void * objeto)` | Returns the near plane of the object's camera, or 0.1 if it has no camera. |
| `bool modeloFijarCapaDibujoObjeto(void * objeto,int capa)` | Sets the draw layer of the object's `Model` (0 world, 1 foreground, 2 3D overlay), clamping the value between 0 and 2. Returns `false` if it has no model. |
| `int modeloObtenerCapaDibujoObjeto(const void * objeto)` | Returns the draw layer of the object's `Model`, or 0 if it has no model. |
| `bool camaraFijarNearPrimerPlanoObjeto(void * objeto,float nearPlane)` | Sets the near plane used for the foreground layer of the object's camera. Returns `false` if there is no camera or the value is not finite. |
| `float camaraObtenerNearPrimerPlanoObjeto(const void * objeto)` | Returns the foreground near plane of the object's camera, or 0.005 if it has no camera. |
| `bool camaraFijarFovPrimerPlanoObjeto(void * objeto,float fovGrados)` | Sets the field of view in degrees used for the foreground layer of the object's camera. Returns `false` if there is no camera or the value is not finite. |
| `float camaraObtenerFovPrimerPlanoObjeto(const void * objeto)` | Returns the foreground field of view of the object's camera, or 60 if it has no camera. |
| `void fijarEtiquetaObjeto(void * objeto,const char * etiqueta)` | Assigns the tag to the object; a null pointer assigns an empty tag. |
| `bool rigidBodyFijarActivoObjeto(void * objeto,bool activo)` | Enables or disables the object's `RigidBody`. Returns `false` if it has no body. |
| `bool rigidBodyEstaActivoObjeto(const void * objeto)` | Returns `true` if the object's `RigidBody` is active; `false` if it has no body. |
| `bool materialRegionFijarDifusoObjeto(void * objeto,const char * region,float r,float g,float b)` | Sets the diffuse color of the material of the given region of the `Materiales` component. Returns `false` if the component is missing, the region is null or does not exist. |
| `bool materialRegionFijarEmisionObjeto(void * objeto,const char * region,float r,float g,float b)` | Sets the emission color of the material of the given region of the `Materiales` component. Returns `false` if the component is missing, the region is null or does not exist. |
| `bool terrenoYMundoALocal(const void * objeto,float wx,float wz,const Terreno * & terrenoOut,glm::mat4 & modeloOut,glm::vec3 & localOut)` | Obtains the object's `Terreno`, its global model matrix and world point (wx, 0, wz) transformed to local coordinates, writing them into the output parameters. Returns `false` if the object has no terrain with data, the coordinates are not finite or the matrix is not invertible. |
| `float terrenoObtenerAlturaObjeto(const void * objeto,float x,float z)` | Returns the height in world coordinates of the object's terrain at world point (x, z), or 0 if it cannot be computed. |
| `bool terrenoObtenerNormalObjeto(const void * objeto,float x,float z,float * outNx,float * outNy,float * outNz)` | Writes into the output pointers the normalized world normal of the object's terrain at world point (x, z), using (0, 1, 0) if it is degenerate. Returns `false` if it cannot be computed. |
| `bool terrenoEsHuecoObjeto(const void * objeto,float x,float z)` | Returns `true` if the object's terrain has a hole at world point (x, z); `false` if it does not or it cannot be computed. |
| `int terrenoObtenerCapaDominanteObjeto(const void * objeto,float x,float z)` | Returns the index of the dominant texture layer of the object's terrain at world point (x, z), or -1 if it cannot be computed. |
| `bool animSetBoolObjeto(void * objeto,const char * parametro,bool valor)` | Sets the given boolean parameter on each animator present on the object (`Animador2D`, `AnimadorTransform`, `AnimadorEsqueletico`). Returns `true` if at least one received it. |
| `bool animSetIntObjeto(void * objeto,const char * parametro,int valor)` | Sets the given integer parameter on each animator present on the object. Returns `true` if at least one received it; `false` if the name is empty or there are no animators. |
| `bool animSetFloatObjeto(void * objeto,const char * parametro,float valor)` | Sets the given float parameter on each animator present on the object. Returns `true` if at least one received it; `false` if the name is empty, the value is not finite or there are no animators. |
| `bool animTriggerObjeto(void * objeto,const char * parametro)` | Fires the given trigger on each animator present on the object. Returns `true` if at least one received it. |
| `const char * animEstadoActualObjeto(const void * objeto)` | Returns the name of the current animation graph state of the first animator with a graph (`Animador2D`, `AnimadorTransform` or `AnimadorEsqueletico`), stored in a thread-local buffer; empty string if there is none. |
| `auto tablaApi_PosicionX(const void * o)` | API table entry that returns the X coordinate of the object's local position. |
| `auto tablaApi_PosicionY(const void * o)` | API table entry that returns the Y coordinate of the object's local position. |
| `auto tablaApi_PosicionZ(const void * o)` | API table entry that returns the Z coordinate of the object's local position. |
| `auto tablaApi_RotacionAngulo(const void * o)` | API table entry that returns the angle of the object's local rotation in radians. |
| `auto tablaApi_RotacionEjeX(const void * o)` | API table entry that returns the X component of the object's local rotation axis. |
| `auto tablaApi_RotacionEjeY(const void * o)` | API table entry that returns the Y component of the object's local rotation axis. |
| `auto tablaApi_RotacionEjeZ(const void * o)` | API table entry that returns the Z component of the object's local rotation axis. |
| `float posicionGlobalEje(const void * objeto,int eje)` | Returns the component `eje` of the object's global position, or 0 if it is null or has no global transform. |
| `float tablaApi_PosicionGlobalX(const void * o)` | API table entry that returns the X coordinate of the object's global position. |
| `float tablaApi_PosicionGlobalY(const void * o)` | API table entry that returns the Y coordinate of the object's global position. |
| `float tablaApi_PosicionGlobalZ(const void * o)` | API table entry that returns the Z coordinate of the object's global position. |
| `void adelanteGlobalObjeto(const void * objeto,float * outX,float * outY,float * outZ)` | Writes to the output pointers the object's forward direction (local -Z) in world coordinates, normalized; if there is no object or transformation it writes (0, 0, -1). |
| `bool emisorFijarDireccionObjeto(void * objeto,float x,float y,float z)` | Sets the emission direction of the object's particle emitter. Returns `false` if it has no emitter. |
| `bool socketFijarHuesoObjeto(void * objeto,const char * nombreHueso)` | Assigns to the object's `SocketHueso` component the name of the bone it attaches to (empty if null). Returns `false` if it does not have the component. |
| `bool esqueletoPosicionHuesoObjeto(const void * objeto,const char * nombreHueso,float * outX,float * outY,float * outZ)` | Writes to the output pointers the world position of the given bone of the object's `AnimadorEsqueletico`. Returns `false` if the name is empty, there is no animator or the bone does not exist. |
| `bool esqueletoTransformHuesoObjeto(const void * objeto,const char * nombreHueso,float * outPos3,float * outQuat4)` | Writes the world position (3 values) and the rotation as a normalized quaternion x, y, z, w (4 values) of the given bone, removing the scale from the matrix. Returns `false` if the name is empty, there is no skeletal animator or the bone does not exist. |
| `bool animadorFijarIgnorarRootMotionObjeto(void * objeto,bool ignorar)` | Tells the object's `AnimadorEsqueletico` whether it should ignore the root motion of the animations. Returns `false` if there is no animator. |
| `bool animadorIgnoraRootMotionObjeto(const void * objeto)` | Returns `true` if the object's `AnimadorEsqueletico` ignores root motion; `false` if it does not ignore it or there is no animator. |
| `bool animadorFijarHuesosOcultosObjeto(void * objeto,const char * listaComas)` | Assigns to the `AnimadorEsqueletico` the comma-separated list of hidden bones (empty if null). Returns `false` if there is no animator. |
| `bool animadorFijarOcultarHuesosEnSombrasObjeto(void * objeto,bool ocultar)` | Tells the `AnimadorEsqueletico` whether hidden bones are also hidden when drawing shadows. Returns `false` if there is no animator. |
| `auto tablaApi_EscalaX(const void * o)` | API table entry that returns the object's local scale on X. |
| `auto tablaApi_EscalaY(const void * o)` | API table entry that returns the object's local scale on Y. |
| `auto tablaApi_EscalaZ(const void * o)` | API table entry that returns the object's local scale on Z. |
| `auto tablaApi_PosicionCongelada(const void * o,int eje)` | API table entry that returns whether the `RigidBody`'s position is frozen on the given axis. |
| `auto tablaApi_FijarFreezePosicion(void * o,bool x,bool y,bool z)` | API table entry that freezes or releases per axis the position of the object's `RigidBody`. Returns `false` if it has no body. |
| `auto tablaApi_RotacionCongelada(const void * o,int eje)` | API table entry that returns whether the `RigidBody`'s rotation is frozen on the given axis. |
| `auto tablaApi_FijarFreezeRotacion(void * o,bool x,bool y,bool z)` | API table entry that freezes or releases per axis the rotation of the object's `RigidBody`. Returns `false` if it has no body. |
| `bool modeloBoundsLocalObjeto(const void * objeto,float * minX,float * minY,float * minZ,float * maxX,float * maxY,float * maxZ)` | Writes into the output pointers the minimum and maximum extremes of the local bounding box of the object's `Model`. Returns `false` if it has no model or the box is not available. |
| `bool rigidBodyAplicarImpulsoObjeto(void * objeto,float x,float y,float z)` | Applies a linear impulse to the center of the object's `RigidBody`. Returns `false` if it has no body or the body rejects it. |
| `bool rigidBodyAplicarImpulsoEnPuntoObjeto(void * objeto,float ix,float iy,float iz,float px,float py,float pz)` | Applies the impulse (ix, iy, iz) at the point (px, py, pz) in world coordinates to the object's `RigidBody`. Returns `false` if it has no body or the body rejects it. |
| `bool rigidBodyAplicarTorqueObjeto(void * objeto,float x,float y,float z)` | Applies a torque to the object's `RigidBody`. Returns `false` if it has no body or the body rejects it. |
| `bool rigidBodyFijarVelocidadLinealObjeto(void * objeto,float x,float y,float z)` | Sets the linear velocity of the object's `RigidBody`. Returns `false` if it has no body or the body rejects it. |
| `bool rigidBodyObtenerVelocidadLinealObjeto(const void * objeto,float * outX,float * outY,float * outZ)` | Writes the linear velocity of the object's `RigidBody` into the output pointers. Returns `false` if it has no body or it could not be read. |
| `bool rigidBodyFijarVelocidadAngularObjeto(void * objeto,float x,float y,float z)` | Sets the angular velocity of the object's `RigidBody`. Returns `false` if it has no body or the body rejects it. |
| `bool rigidBodyObtenerVelocidadAngularObjeto(const void * objeto,float * outX,float * outY,float * outZ)` | Writes the angular velocity of the object's `RigidBody` into the output pointers. Returns `false` if it has no body or it could not be read. |
| `bool materialFijarOpacidadObjeto(void * objeto,float opacidad)` | Sets the opacity of the object's `Material`. Returns `false` if it has no material or the value is not finite. |
| `bool materialFijarModoTransparenciaObjeto(void * objeto,int modo,float umbralRecorte)` | Sets the transparency mode of the `Material` (0 opaque, 1 alpha cutout, 2 transparent) and the alpha cutoff threshold. Returns `false` if there is no material, the mode is outside 0 to 2 or the threshold is not finite. |
| `bool materialFijarUvOffsetObjeto(void * objeto,float u,float v)` | Sets the UV offset of the object's `Material`. Returns `false` if it has no material or any value is not finite. |
| `bool materialFijarUvScaleObjeto(void * objeto,float u,float v)` | Sets the UV scale of the object's `Material`. Returns `false` if it has no material or any value is not finite. |
| `bool materialFijarShaderObjeto(void * objeto,const char * rutaFragment,const char * rutaVertex)` | Assigns to the `Material` the fragment and vertex shader paths converted to absolute relative to the project; a null or empty path restores the engine's standard shader for that stage. Returns `false` if it has no material. |
| `bool materialRegionFijarOpacidadObjeto(void * objeto,const char * region,float opacidad)` | Sets the opacity of the material of the given region of the `Materiales` component. Returns `false` if the region does not exist, is null or the value is not finite. |
| `bool materialRegionFijarUvOffsetObjeto(void * objeto,const char * region,float u,float v)` | Sets the UV offset of the material of the given region of the `Materiales` component. Returns `false` if the region does not exist, is null or any value is not finite. |
| `bool materialRegionFijarUvScaleObjeto(void * objeto,const char * region,float u,float v)` | Sets the UV scale of the material of the given region of the `Materiales` component. Returns `false` if the region does not exist, is null or any value is not finite. |
| `int modeloCantidadVerticesObjeto(const void * objeto)` | Returns the number of vertices of the object's `Model`, or 0 if it has no model. |
| `int modeloLeerVerticesObjeto(const void * objeto,float * outXyz,int maxVertices)` | Copies up to `maxVertices` XYZ positions of the object's `Model` into `outXyz` and returns the number copied; 0 if the model is missing, the buffer is null or `maxVertices` is not positive. |
| `bool modeloActualizarVerticesObjeto(void * objeto,const float * xyz,int cantidadVertices,bool recalcularNormales)` | Replaces the local positions of the vertices of the object's `Model` with those of `xyz`, cloning the shared mesh if needed, recomputing normals if requested and uploading it to the GPU again. Returns `false` if the model is missing, the buffer is null, the count is not positive or the model rejects the update. |

### [`Behaviour/ScriptGameObjectDetalle.h`](../../FunshiEngineGL/src/Behaviour/ScriptGameObjectDetalle.h)

#### `struct MotorScript::ScriptGameObjectDetalle::AltaPendiente`

Object created by a script that waits to enter the scene at the end of the frame: owns the new `GameObject` and stores the `ObjetoHandle` of the parent it will be inserted under, a scene object or an earlier entry of the same queue; if the handle does not resolve when processed, it goes to the root.

#### `struct MotorScript::ScriptGameObjectDetalle::ComponentePendiente`

Component added by a script that waits to be applied at the end of the frame: the target `GameObject`, its `ObjetoHandle` and the component it owns until then. When processed it is applied only if the handle still resolves to the same object.

#### `struct MotorScript::ScriptGameObjectDetalle::BajaPendiente`

Object that a script marked for destruction at the end of the frame: its address and its `ObjetoHandle`. When processed, the object the handle resolves to is deleted, if it is still in the scene.

#### `struct MotorScript::GuardiaHiloScript`

Template wrapper for a function of the script tables: its `llamar` invokes it only from the main thread and, on another thread, returns the neutral value of the return type. The `SOLO_HILO_PRINCIPAL` macro obtains the pointer to that wrapper.

| Function | Description |
|---|---|
| `static R llamar(A...args)` | Invokes the wrapped function with the given arguments if it runs on the main thread; on another thread it does not call it and returns the neutral value (0, `false`, `nullptr` or an empty string). |

#### Free and internal functions

| Function | Description |
|---|---|
| `const char * nombreDelObjeto(const void * objeto)` | Returns the name (`inputName`) of the pointed-to `GameObject`, or an empty string if the pointer is null. |
| `inline ObjetoHandle handleDe(const GameObject * objeto)` | Returns the object's `ObjetoHandle`, or an invalid handle if it is null. |
| `inline bool mismoObjeto(GameObject * guardado,ObjetoHandle handle,const GameObject * objeto)` | Indicates whether the live object `objeto` matches what a request stores: same address and same handle. |
| `int serviciosReproducirSonido(const char * ruta,float volumen,bool bucle)` | Plays the audio file at `ruta`, resolved against the project's assets root if relative, with the given volume and loop, and registers the handle among the script sounds. Returns the handle, or -1 if there is no audio engine, the path is null or it could not be played. |
| `int serviciosReproducirSonidoEn(const char * ruta,float x,float y,float z,float volumen,bool bucle)` | Plays the audio file as a spatial sound at world position (x, y, z) and registers its handle. Returns the handle, or -1 if there is no audio engine, the path is null or it could not be played. |
| `int serviciosReproducirSonidoEnConAtenuacion(const char * ruta,float x,float y,float z,float volumen,bool bucle,float distMin,float rolloff,float distMax)` | Plays the audio file as a spatial sound at (x, y, z) with attenuation configured by minimum distance, rolloff factor and maximum distance, and registers its handle. Returns the handle, or -1 if there is no audio engine or the path is null. |
| `void serviciosDetenerSonido(int handle)` | Stops the handle's sound in the audio engine, if it exists, and removes it from the list of script sounds. |
| `void serviciosVolumenEfectos(float volumen)` | Sets the volume of the sound effects bus if there is an audio engine. |
| `void serviciosFijarVolumenSonido(int handle,float volumen)` | Sets the volume of the handle's sound if there is an audio engine and the handle is not negative. |
| `void serviciosFijarPosicionSonido(int handle,float x,float y,float z)` | Moves the handle's spatial sound to position (x, y, z) if there is an audio engine and the handle is not negative. |
| `void serviciosFijarAtenuacionSonido(int handle,float distMin,float rolloff,float distMax)` | Changes the minimum distance, the rolloff factor and the maximum attenuation distance of the handle's sound if there is an audio engine and the handle is not negative. |
| `void serviciosCerrarJuego()` | Atomically flags the game quit request, which the main loop queries with `cierreJuegoSolicitado`. |
| `int serviciosVentanaAncho()` | Returns the window width, or the width stored in memory when there is no window (1280 by default). |
| `int serviciosVentanaAlto()` | Returns the window height, or the height stored in memory when there is no window (720 by default). |
| `bool serviciosVentanaFijarResolucion(int ancho,int alto)` | Changes the window resolution (or the in-memory value if there is no window) and marks the window as modified in Play. Returns `false` if the size is smaller than 320x240 or the window rejects the change. |
| `bool serviciosVentanaPantallaCompleta()` | Returns whether the window is in fullscreen, or the in-memory value if there is no window. |
| `bool serviciosVentanaFijarPantallaCompleta(bool activo)` | Enables or disables fullscreen (or the in-memory value if there is no window) and marks the window as modified in Play. Returns the window's result, or `true` if there is no window. |
| `bool serviciosVentanaVsync()` | Returns whether vertical sync is enabled, or the in-memory value if there is no window. |
| `bool serviciosVentanaFijarVsync(bool activo)` | Enables or disables vertical sync (or the in-memory value if there is no window) and marks the window as modified in Play. Returns the window's result, or `true` if there is no window. |
| `void serviciosFijarEscalaTiempo(float escala)` | Sets the global time scale through `fijarEscalaTiempoMotor`, which clamps it between 0 and 10. |
| `float serviciosEscalaTiempo()` | Returns the current global time scale. |
| `float serviciosDeltaTimeSinEscala()` | Returns the duration of the last frame in seconds without time scale, read atomically. |
| `int serviciosCantidadObjetosPorEtiqueta(const char * etiqueta)` | Returns the number of objects with that tag not marked for destruction. |
| `int serviciosCantidadObjetosPorNombre(const char * nombre)` | Returns the number of objects with that name not marked for destruction. |
| `bool serviciosInterfazNativaEstablecerAlfaGrupo(void * interfaz,const char * idWidget,float alfa)` | Sets, clamped between 0 and 1, the group transparency of the given element or, if the id is empty or matches the Canvas name, of the Canvas itself, adding a `GrupoUI` if it lacks one. Returns `false` if the value is not finite or the target does not exist. |
| `float serviciosInterfazNativaAlfaGrupo(const void * interfaz,const char * idWidget)` | Returns the group transparency of the given element (or of the Canvas if the id is empty), clamped between 0 and 1, or 1 if it does not exist or has no `GrupoUI`. |
| `float serviciosInterfazNativaValor(const void * interfaz,const char * idWidget)` | Returns the value of the given control: the slider value, 1 or 0 for a checked or unchecked checkbox, or the selected index of a dropdown; 0 if it does not exist or is not a control. |
| `bool serviciosInterfazNativaFijarValor(void * interfaz,const char * idWidget,float valor)` | Sets the value of the given control: in a slider clamped to its range, in a checkbox checked if it is 0.5 or more, and in a dropdown as a rounded and clamped index. Returns `false` if the value is not finite or the element is not a control. |
| `bool serviciosInterfazNativaMarcado(const void * interfaz,const char * idWidget)` | Returns whether the given element's `CasillaUI` is checked; `false` if it does not exist. |
| `bool serviciosInterfazNativaFijarMarcado(void * interfaz,const char * idWidget,bool marcado)` | Checks or unchecks the `CasillaUI` of the given element. Returns `false` if it does not exist. |
| `int serviciosInterfazNativaIndiceSeleccionado(const void * interfaz,const char * idWidget)` | Returns the selected index of the given element's `DesplegableUI`, or -1 if it does not exist. |
| `bool serviciosInterfazNativaFijarIndiceSeleccionado(void * interfaz,const char * idWidget,int indice)` | Sets the selected index of the `DesplegableUI`, clamped to the range of options. Returns `false` if the element has no dropdown. |
| `bool serviciosInterfazNativaFijarOpciones(void * interfaz,const char * idWidget,const char * opcionesSaltoLinea)` | Replaces the options of the `DesplegableUI` with the non-empty lines of the text (separated by line breaks, removing trailing `\r`) and re-clamps the selected index. Returns `false` if there is no dropdown or the text is null. |
| `bool serviciosInterfazNativaValorCambio(const void * interfaz,const char * idWidget)` | Returns whether the value of the given Canvas control changed in the current frame; `false` if there is no Canvas or the id is null. |
| `void serviciosPantallaCargaFijarActiva(bool activa)` | Enables or disables the loading screen in the shared state. |
| `void serviciosPantallaCargaFijarImagen(const char * rutaImagen)` | Stores in the loading screen state the absolute path of the image, truncated to 511 characters; a null or empty path removes it. |
| `void serviciosPantallaCargaFijarTexto(const char * texto)` | Stores the loading screen text, truncated to 255 characters; a null pointer leaves the text empty. |
| `void serviciosPantallaCargaFijarColorFondo(float r,float g,float b,float a)` | Sets the loading screen's RGBA background color with each channel clamped between 0 and 1; ignores the call if any value is not finite. |
| `bool serviciosPantallaCargaVisible()` | Returns whether the loading screen is being shown. |
| `bool serviciosReproducirMusica(const char * ruta,float volumen,float fundido)` | Plays the music track at the path (relative to the assets root or absolute) with the given volume and fade-in. Returns `false` if there is no audio engine, the path is null or it could not be played. |
| `bool serviciosReproducirMusicaBucle(const char * ruta,float volumen,float fundido,bool bucle)` | Plays the given music track with volume, fade and optional loop. Returns `false` if there is no audio engine, the path is null or it could not be played. |
| `const char * serviciosMusicaActual()` | Returns the path of the current music track copied into a thread-local buffer, or an empty string if there is no audio engine or no music is playing. |
| `bool serviciosMusicaSonando()` | Returns `true` if music is playing; `false` if there is no audio engine. |
| `bool serviciosFijarEfectoPantalla(const char * nombre,float intensidad,float segundos)` | Enables, fades or turns off in `EfectosPantalla::global()` the effect defined by fragment `nombre`, resolved against the assets root, bringing it to the given intensity over `segundos`. Returns `false` if the name is null or is not a valid fragment file. |
| `float serviciosEfectoPantalla(const char * nombre)` | Returns the current intensity of the given screen effect, or 0 if the name is null or the effect is off. |
| `bool serviciosFijarParametroEfectoPantalla(const char * nombre,int indice,float valor)` | Sets one of the four parameters (index 0 to 3, components of `uParametros` in the shader) of the given screen effect. Returns `false` if the name is null or the renderer rejects the change. |
| `void serviciosQuitarEfectosPantalla()` | Turns off all screen effects of `EfectosPantalla::global()`. |
| `void serviciosDetenerMusica(float fundido)` | Stops the music with the given fade-out if there is an audio engine. |
| `void serviciosVolumenMusica(float volumen)` | Sets the volume of the music bus (0 to 1) if there is an audio engine. |
| `void * serviciosObjetoPorNombre(const char * nombre)` | Traverses in preorder the scene registry's object list and returns the first one with that name not marked for destruction, or `nullptr` if there is no scene, the name is null or it does not exist. |
| `void * serviciosObjetoActivoPorNombre(const char * nombre)` | Returns the first object, in preorder, with that name that is active in the hierarchy and not marked for destruction, or `nullptr` if it does not exist. |
| `void * serviciosObjetoPorId(int id)` | Returns the first object in the scene's linear view with that id that is not marked for destruction, or `nullptr` if it does not exist or there is no scene. When `SceneRegistry::indicePorIdCoincideConVista()` holds it resolves it with `getObjectByID`, excluding the root and marked objects; otherwise it walks the linear view. |
| `void * serviciosObjetoPorEtiqueta(const char * etiqueta)` | Returns the first object with that tag according to the registry's tag index, skipping those marked for destruction, or `nullptr` if there is none. |
| `bool serviciosTeclaSostiene(const char * tecla)` | Returns whether the key (GLFW name) is held down; `false` if there is no injected input. |
| `bool serviciosTeclaPresionada(const char * tecla)` | Returns whether the key was pressed in the current frame; `false` if there is no injected input. |
| `bool serviciosTeclaSoltada(const char * tecla)` | Returns whether the key was released in the current frame; `false` if there is no injected input. |
| `float serviciosDeltaMouseX()` | Returns the accumulated horizontal mouse displacement in pixels during the frame, or 0 without injected input. |
| `float serviciosDeltaMouseY()` | Returns the accumulated vertical mouse displacement in pixels during the frame, or 0 without injected input. |
| `void serviciosFijarGravedadGlobal(float x,float y,float z)` | Sets the physics world gravity and also stores it in the open scene's properties, if they exist. |
| `float serviciosGravedadGlobalEje(int eje)` | Returns the component of the physics world's gravity on the given axis (0 X, 2 Z, any other Y); without a physics engine it returns (0, -1, 0). |
| `void * serviciosCrearObjeto(const char * nombre,void * padre)` | Creates an empty `GameObject`, with the requested name made unique if it is neither null nor empty, and queues it to be inserted at the end of the frame under `padre` (or the root if it is null or not in the scene). Returns the pointer immediately, or `nullptr` if there is no editor or scene. |
| `bool serviciosDestruirObjeto(void * objeto)` | Marks the object to be destroyed at the end of the frame, without duplicating marks. Returns `false` if there is no editor or scene or the object does not belong to the scene. |
| `void * serviciosClonarObjeto(const void * original,void * padre)` | Makes a deep copy of the object, with its components and its subtree, with unique names, and queues it to be inserted at the end of the frame under `padre`. Returns the root of the copy, or `nullptr` if the original is not in the scene, is the scene root or the copy fails. |
| `bool serviciosAgregarColliderEsfera(void * objeto,float radio)` | Queues an `EsfereCollider` with the given radius to be added at the end of the frame. Returns `false` if the radius is not finite and positive, the object is not in the scene, has no `Transform` or already has (or has queued) a collider. |
| `bool serviciosAgregarColliderCubo(void * objeto,float radio)` | Queues a uniform `CubeCollider` with the given size to be added at the end of the frame. Returns `false` if the size is not finite and positive, the object is not in the scene, has no `Transform` or already has a collider. |
| `bool serviciosAgregarColliderCaja(void * objeto,float hx,float hy,float hz)` | Queues a `CubeCollider` with half-extents (hx, hy, hz) to be added at the end of the frame. Returns `false` if any half-extent is not finite and positive, the object is not in the scene, has no `Transform` or already has a collider. |
| `bool serviciosAgregarRigidBody(void * objeto,float masa)` | Queues a `RigidBody` on the object's existing collider with the given mass (negative values are clamped to 0, static body). Returns `false` if the mass is not finite, the object is not in the scene, has no collider or already has a body. |
| `void * serviciosObjetoDeCollider(const void * collider)` | Returns the `GameObject` that owns the pointed-to collider, or `nullptr` if it is null. |
| `bool serviciosRaycast(float ox,float oy,float oz,float dx,float dy,float dz,float alcance,float * distancia,float * px,float * py,float * pz,float * nx,float * ny,float * nz,void ** collider)` | Casts a ray in the physics engine from the origin in the given direction up to `alcance`, stores the result as the last hit and, if it hits, writes distance, point, normal and collider into the non-null pointers. Returns `true` if there was a hit. |
| `bool serviciosRaycastCapas(float ox,float oy,float oz,float dx,float dy,float dz,float alcance,unsigned int mascaraCapas,float * distancia,float * px,float * py,float * pz,float * nx,float * ny,float * nz,void ** collider)` | Same as `serviciosRaycast`, but the ray only hits bodies in the layers included in `mascaraCapas`. Returns `true` if there was a hit. |
| `bool serviciosRaycastIgnorando(float ox,float oy,float oz,float dx,float dy,float dz,float alcance,unsigned int mascaraCapas,const void * ignorarObjeto,float * distancia,float * px,float * py,float * pz,float * nx,float * ny,float * nz,void ** collider)` | Casts a layer-filtered ray that ignores hits on `ignorarObjeto`, stores the result as the last hit and writes its data into the non-null pointers. Returns `true` if there was a hit. |
| `bool serviciosNavHornear(float minX,float minZ,float maxX,float maxZ,float tamCelda)` | Generates the 2.5D navigation grid over the given XZ rectangle with the given cell size, querying the physics engine. Returns `false` if there is no physics or baking fails. |
| `int serviciosNavBuscarCamino(float ax,float ay,float az,float bx,float by,float bz,float * outPuntosXYZ,int maxPuntos)` | Searches with A* over the navigation grid for a path from point A to B and writes up to `maxPuntos` consecutive XYZ points into `outPuntosXYZ`. Returns the number of points, or 0 if there is no valid grid, the buffer is null or there is no path. |
| `void limpiarNavGridServicios()` | Empties the 2.5D navigation grid used by the script services. |
| `unsigned int serviciosMascaraDeCapa(const char * nombre)` | Looks up the name among the physics layers configured in `ConfigRendimiento` and returns its bit (`1 << índice`), or 0 if the name is null or does not exist. |
| `bool serviciosCuerpoDormido(const void * objeto)` | Returns `true` if the Bullet body of the object's `RigidBody` is in the `ISLAND_SLEEPING` state; `false` if it has no body. |
| `bool serviciosDespertarCuerpo(void * objeto)` | Forces activation of the Bullet body of the object's `RigidBody`. Returns `false` if it has no body. |
| `const char * serviciosCalidadPerfil()` | Returns the name of the quality profile in effect in `ConfigRendimiento` (`bajo`, `medio`, `alto` or `personalizado`). |
| `bool serviciosCalidadFijarPerfil(const char * perfil)` | Applies the quality profile with that name to the current performance configuration, without saving it in the project. Returns `false` if the name is null or does not correspond to a profile. |
| `float serviciosPuntoImpactoX()` | Returns the X coordinate of the last raycast's point. |
| `float serviciosPuntoImpactoY()` | Returns the Y coordinate of the last raycast's point. |
| `float serviciosPuntoImpactoZ()` | Returns the Z coordinate of the last raycast's point. |
| `float serviciosNormalImpactoX()` | Returns the X component of the last raycast's normal. |
| `float serviciosNormalImpactoY()` | Returns the Y component of the last raycast's normal. |
| `float serviciosNormalImpactoZ()` | Returns the Z component of the last raycast's normal. |
| `float serviciosDistanciaImpacto()` | Returns the distance of the last raycast. |
| `void * serviciosInstanciarPrefab(const char * nombre,void * padre)` | Deserializes in memory the prefab with that name from the editor's library and queues its nodes to be inserted at the end of the frame under `padre`. Returns the root of the instance, or `nullptr` if the editor, scene, library or prefab is missing, or the name is empty. |
| `const char ** serviciosListarPrefabs()` | Returns a `nullptr`-terminated list of pointers with the names of the library's prefabs, stored in static storage valid until the next call; `nullptr` if there is no editor or library. |
| `void * serviciosInterfazDeObjeto(const char * nombreObjeto)` | Returns the `InterfaceComponent` (web interface) of the object with that name, prioritizing active objects, or `nullptr` if it does not exist. |
| `bool serviciosInterfazActiva(const void * interfaz)` | Returns whether the handle's web interface is active; `false` with a null handle. |
| `void serviciosInterfazEstablecerActiva(void * interfaz,bool activa)` | Enables or disables the handle's web interface; does nothing with a null handle. |
| `bool serviciosInterfazEstablecerEstado(void * interfaz,const char * jsonEstado)` | Replaces the JSON state tree that the engine delivers to the web interface. Returns `false` if no interface state is injected, the text is null or is not a valid JSON object. |
| `bool serviciosInterfazEstablecerValor(void * interfaz,const char * clave,const char * valorJson)` | Sets at the path (JSON Pointer) of the web interface state the given JSON literal, creating the intermediate objects. Returns `false` if the interface state, the key or the value is missing, or the value is not valid. |
| `const char * serviciosInterfazValor(void * interfaz,const char * rutaJson)` | Returns as JSON text the value that the web interface returned to the engine at the given path, valid until the next read of that interface, or `nullptr` if it does not exist. |
| `void * serviciosInterfazNativaDeObjeto(const char * nombreObjeto)` | Returns the object with a `Canvas` that contains the object with that name (or the object itself), prioritizing active objects, or `nullptr` if it does not exist or is not in a Canvas. |
| `bool serviciosInterfazNativaVisible(const void * interfaz)` | Returns whether the Canvas object is active in the hierarchy; `false` with a null handle. |
| `void serviciosInterfazNativaEstablecerVisible(void * interfaz,bool visible)` | Enables or disables the handle's object and propagates the state to the `RigidBody` components of its subtree; if the object has no `Canvas`, it emits a single warning to `std::cerr`. |
| `bool serviciosInterfazNativaEstablecerTexto(void * interfaz,const char * idWidget,const char * texto)` | Changes the text of the given element (its own or that of a descendant with text, as in a button). Returns `false` if the element does not exist, has no text or the text is null. |
| `bool serviciosInterfazNativaEstablecerVisibleWidget(void * interfaz,const char * idWidget,bool visible)` | Enables or disables the object of the given Canvas element. Returns `false` if it does not exist. |
| `bool serviciosInterfazNativaBotonPulsado(void * interfaz,const char * idWidget)` | Returns whether the given Canvas button was pressed in the current frame; `false` if there is no Canvas or the id is null. |
| `bool serviciosBotonMouseSostiene(int boton)` | Returns whether the mouse button (GLFW code: 0 left, 1 right, 2 middle) is held down; `false` without injected input. |
| `bool serviciosBotonMousePresionado(int boton)` | Returns whether the mouse button was pressed in the current frame; `false` without injected input. |
| `bool serviciosBotonMouseSoltado(int boton)` | Returns whether the mouse button was released in the current frame; `false` without injected input. |
| `void serviciosFijarCursorBloqueado(bool bloqueado)` | Captures or releases the mouse cursor in play mode if there is injected input. |
| `bool serviciosCursorBloqueado()` | Returns whether the cursor is captured; `false` without injected input. |
| `bool serviciosInterfazNativaEstablecerTamanoWidget(void * interfaz,const char * idWidget,float w,float h)` | Sets the size of the given element's `RectTransformUI`. Returns `false` if it does not exist, has no `RectTransformUI` or any value is not finite. |
| `bool serviciosInterfazNativaEstablecerColorWidget(void * interfaz,const char * idWidget,float r,float g,float b,float a)` | Sets the visible RGBA color of the element: that of the panel, the image, the button's normal color or the text's, in that order of priority. Returns `false` if it does not exist, has none of those components or any value is not finite. |
| `bool serviciosInterfazNativaEstablecerPosicionWidget(void * interfaz,const char * idWidget,float x,float y)` | Sets the position of the given element's `RectTransformUI`. Returns `false` if it does not exist, has no `RectTransformUI` or any value is not finite. |
| `bool serviciosInterfazNativaBotonSobre(const void * interfaz,const char * idWidget)` | Returns whether the pointer is over the given Canvas button; `false` if there is no Canvas or the id is null. |
| `bool serviciosInterfazNativaEstablecerTexturaWidget(void * interfaz,const char * idWidget,const char * ruta)` | Assigns to the element's `ImagenUI` the texture at the path converted to absolute, or removes it if the path is empty. Returns `false` if the element has no image or the path is null. |
| `bool serviciosFijarCamaraActiva(void * objetoCamara)` | Asks the scene, through the injected callback, to make the given object with `CameraComponent` the active camera. Returns `false` if there is no callback, the object is null or the scene rejects it. |
| `template<typename R> inline R valorNeutroScript()` | Returns the neutral value of type `R` (its default-constructed value); the specializations return an empty string for `const char*` and nothing for `void`. Used by `GuardiaHiloScript` outside the main thread. |
| `int serviciosObjetosPorEtiqueta(const char * etiqueta,void ** salida,int maxCantidad)` | Writes into `salida`, up to `maxCantidad`, the objects with that tag not marked for destruction and returns the total found even if it exceeds the maximum; 0 if there is no scene or the tag is null. |
| `int serviciosObjetosPorNombre(const char * nombre,void ** salida,int maxCantidad)` | Writes into `salida`, up to `maxCantidad`, the objects with that name not marked for destruction, traversing the scene in preorder, and returns the total found even if it exceeds the maximum. |
| `float serviciosDistanciaEntreObjetos(const void * a,const void * b)` | Returns the 3D Euclidean distance between the global positions of two objects, or 0 if either is null or has no global transform. |
| `const char * serviciosInterfazNativaListarWidgets(const void * interfaz)` | Returns the names of the Canvas elements separated by line breaks, in a thread-local buffer valid until the next call; empty string with a null handle. |
| `bool serviciosAccionActiva(const char * nombre)` | Returns whether the given input action is active; `false` without injected input or with a null name. |
| `bool serviciosAccionPresionada(const char * nombre)` | Returns whether the input action was activated in the current frame. |
| `bool serviciosAccionSoltada(const char * nombre)` | Returns whether the input action was deactivated in the current frame. |
| `float serviciosAccionValor(const char * nombre)` | Returns the analog value of the input action, or 0 without injected input or with a null name. |
| `void serviciosAccionEje2D(const char * nombre,float * outX,float * outY)` | Writes into the output pointers the X and Y values of the given 2D axis action, or 0 if there is no injected input. |
| `bool serviciosAccionDefinir(const char * nombre,int tipo)` | Defines in the action map an action with the given name and type (0 digital, 1 1D axis, 2 2D axis; any other value is treated as digital). Returns `false` if there is no input, the name is empty or the map rejects it. |
| `bool serviciosAccionAgregarBinding(const char * nombre,const char * dispositivo,const char * codigo,float escala,int componente)` | Adds to the action a binding with the device given by name (keyboard if empty), the code, the scale and the axis component. Returns `false` if input, name or code is missing, the device is not recognized or the map rejects it. |
| `bool serviciosAccionReemplazarBindings(const char * nombre,const char * dispositivo,const char * codigo)` | Replaces the action's bindings with a single one with the given device (keyboard if empty) and code. Returns `false` if input, name or code is missing, the device is not recognized or the map rejects it. |
| `const char * serviciosAccionUltimaTeclaPresionada()` | Returns the name of the last key or button pressed in the frame, copied into a static buffer valid until the next call; empty string if there was none or there is no input. |
| `const char * serviciosAccionListarJson()` | Returns the action map serialized as JSON in a static buffer valid until the next call; without injected input it returns an empty map. |
| `bool serviciosAccionGuardarPerfil(const char * rutaOpcional)` | Saves the player's custom bindings to disk at the given path or, if it is null or empty, at the default profile path. Returns `false` if there is no input or the write fails. |
| `bool serviciosAccionRestablecer()` | Resets the bindings to the project's default values. Returns `false` if there is no input or it could not be done. |
| `void * serviciosInterfazGraficaDeObjeto(const char * nombreObjeto)` | Returns the `InterfazGrafica` component of the object with that name, prioritizing active objects, or `nullptr` if it does not exist. |
| `bool serviciosInterfazCapaActiva(const void * interfazGrafica,const char * idCapa)` | Returns whether the layer with that id of the `InterfazGrafica` is active; `false` if the handle or the id is null or the layer does not exist. |
| `bool serviciosInterfazCapaEstablecerActiva(void * interfazGrafica,const char * idCapa,bool activa)` | Enables or disables the layer with that id of the `InterfazGrafica`. Returns `false` if the handle or the id is null or the layer does not exist. |
| `bool serviciosInterfazEstadoFijar(void * interfazGrafica,const char * clave,const char * valorJson)` | Sets in the shared state of the `InterfazGrafica` the given key with the given JSON literal. Returns `false` if any parameter is null or the state rejects the value. |
| `const char * serviciosInterfazEstadoLeer(const void * interfazGrafica,const char * clave)` | Returns the value of the key in the `InterfazGrafica` state, copied into a thread-local buffer valid until the next call; empty string if the handle or the key is null. |
| `bool serviciosInterfazCapaBotonPulsado(const void * interfazGrafica,const char * idCapa,const char * idWidget)` | Returns whether the given button of the native layer of the `InterfazGrafica` was pressed in the current frame; `false` if any parameter is missing or the layer does not exist. |
| `bool serviciosInterfazNativaBotonSostiene(const void * interfaz,const char * idWidget)` | Returns whether any pointer (mouse or touch) is holding down the given Canvas button; `false` if there is no Canvas or the id is null. |
| `bool serviciosInterfazCapaBotonSostiene(const void * interfazGrafica,const char * idCapa,const char * idWidget)` | Returns whether the given button of the native layer of the `InterfazGrafica` is held down; `false` if any parameter is missing or the layer does not exist. |
| `bool serviciosInterfazCapaBotonSobre(const void * interfazGrafica,const char * idCapa,const char * idWidget)` | Returns whether the pointer is over the given button of the native layer of the `InterfazGrafica`; `false` if any parameter is missing or the layer does not exist. |
| `bool serviciosInterfazNativaAlgunBotonSostenido(const void * interfaz)` | Returns whether any button of the Canvas is held down; `false` if there is no Canvas. |
| `bool serviciosInterfazCapaAlgunBotonSostenido(const void * interfazGrafica,const char * idCapa)` | Returns whether any button of the given native layer of the `InterfazGrafica` is held down; `false` if the handle or the layer is missing. |

### [`Behaviour/ScriptGameObjectServicios.cpp`](../../FunshiEngineGL/src/Behaviour/ScriptGameObjectServicios.cpp)

#### `struct MotorScript::procesarPeticionesObjetos::LoteAltas`

Local guard of `MotorScript::procesarPeticionesObjetos` that keeps the scene registry in batch loading while object additions are applied, so the flat view is rebuilt only once when the batch closes.

| Function | Description |
|---|---|
| `explicit LoteAltas(SceneRegistry * e)` | Stores the registry and starts batch loading on it (`iniciarCargaLote`). |
| `~LoteAltas()` | Closes the registry batch loading (`finalizarCargaLote`). |
| `LoteAltas(const LoteAltas &) = delete` | Deleted copy constructor: `LoteAltas` cannot be copied. |
| `LoteAltas & operator =(const LoteAltas &) = delete` | Deleted copy assignment operator: `LoteAltas` cannot be copied. |

#### Free and internal functions

| Function | Description |
|---|---|
| `void detenerSonidosScript()` | Stops in the audio engine all sounds started by scripts and empties their handle list. |
| `PropiedadesEscena * propiedadesAbiertas()` | Returns the `PropiedadesEscena` component of the open scene, or `nullptr` if there is no scene registry. |
| `float canal(const float * color,int indice)` | Returns channel `indice` (0 red, 1 green, 2 blue) of the given RGB color, or 0 if the pointer is null or the index is outside 0 to 2. |
| `float serviciosLuzAmbiente(int indice)` | Returns the given channel of the open scene's ambient light, or 0 if there is no scene. |
| `void serviciosFijarLuzAmbiente(float r,float g,float b)` | Sets the ambient light color of the open scene; does nothing without a scene. |
| `bool serviciosNieblaActiva()` | Returns whether the open scene's fog is enabled; `false` without a scene. |
| `void serviciosFijarNieblaActiva(bool activa)` | Enables or disables the fog of the open scene; does nothing without a scene. |
| `float serviciosColorNiebla(int indice)` | Returns the given channel of the open scene's fog color, or 0 without a scene. |
| `void serviciosFijarColorNiebla(float r,float g,float b)` | Sets the fog color of the open scene; does nothing without a scene. |
| `float serviciosNieblaInicio()` | Returns the distance from the camera at which the fog starts, or 0 without a scene. |
| `float serviciosNieblaFin()` | Returns the distance from the camera at which the fog fully covers, or 0 without a scene. |
| `void serviciosFijarDistanciaNiebla(float inicio,float fin)` | Sets the fog start and end distances of the open scene; does nothing without a scene. |
| `bool serviciosCargarEscena(const char * nombre)` | Asks the injected scene services to switch to the scene with that name or id. Returns `false` if the name is null, there is no service or the request is rejected. |
| `const char * serviciosEscenaActual()` | Returns the name of the open scene according to the scene services, or an empty string if there is none. |
| `int serviciosCantidadEscenas()` | Returns the number of scenes in the project, or 0 if there are no scene services. |
| `const char * serviciosNombreEscena(int indice)` | Returns the name of the scene at that position, or an empty string if it is out of range or there are no services. |
| `bool serviciosCargarEscenaIndice(int indice)` | Requests switching to the scene with that index. Returns `false` if there is no service or the request is rejected. |
| `bool serviciosRecargarEscena()` | Requests reloading the open scene from the beginning. Returns `false` if there is no service or it is rejected. |
| `const char * serviciosEscenaActualId()` | Returns the id of the open scene, or an empty string if there is none. |
| `int serviciosEscenaActualIndice()` | Returns the position of the open scene in the project's list, or -1 if there are no services. |
| `bool serviciosExisteEscena(const char * nombre)` | Returns `true` if a scene with that name or id exists according to the scene services. |
| `bool serviciosLlevarObjetoAEscena(void * objeto)` | Marks the object and its children to be carried over on the next scene change. Returns `false` if the object is null, there is no service or it is rejected. |
| `bool serviciosMantenerObjetoEntreEscenas(void * objeto,bool mantener)` | Marks or unmarks the object as persistent across scenes. Returns `false` if the object is null, there is no service or it is rejected. |
| `bool serviciosEsObjetoPersistente(const void * objeto)` | Returns `true` if the object is marked as persistent across scenes. |
| `bool serviciosMantenerObjetoUnicoEntreEscenas(void * objeto,const char * clave)` | Marks the object as persistent with a unique key, using the variant with options if available (without replacement by name). Returns `false` if the object or the key is null or empty, there is no service, or another instance with that key already existed. |
| `bool serviciosMantenerObjetoUnicoEntreEscenasOpciones(void * objeto,const char * clave,bool reemplazarCopiasPorNombre)` | Marks the object as persistent with a unique key and, with `reemplazarCopiasPorNombre`, discards copies with the same name in the destination scene. If only the simple variant exists, it uses it when no replacement is requested; returns `false` in the other unsupported cases. |
| `bool serviciosObjetoValido(const void * objeto)` | Returns `true` if the pointer corresponds to a `GameObject` present in the current scene's registry. |
| `void descartarPeticionesObjetos()` | Discards without applying all pending object additions, added components and removals from scripts. |
| `auto tablaServ_GravedadGlobalX()` | Services table entry that returns the X component of the world gravity. |
| `auto tablaServ_GravedadGlobalY()` | Services table entry that returns the Y component of the world gravity. |
| `auto tablaServ_GravedadGlobalZ()` | Services table entry that returns the Z component of the world gravity. |

### [`Behaviour/ScriptGameObjectServiciosEntorno.cpp`](../../FunshiEngineGL/src/Behaviour/ScriptGameObjectServiciosEntorno.cpp)

#### Free and internal functions

| Function | Description |
|---|---|
| `bool estaEnBajasPendientes(const GameObject * objeto)` | Returns `true` if the object is in the list of objects marked for destruction at the end of the frame. Compares address and handle. |

### [`Behaviour/ScriptGameObjectServiciosEscenas.cpp`](../../FunshiEngineGL/src/Behaviour/ScriptGameObjectServiciosEscenas.cpp)

#### `struct MotorScript::(anonymous)::EstadoGuardadoUsuario`

Shared state of an asynchronous save to the user folder: owning script, completion callback, release function and its data, result, and the atomic flags for cancelled callback and released data.

| Function | Description |
|---|---|
| `void liberarDatosSeguro()` | Invokes, only once and protected by an atomic flag, the release function with its data and clears both. |
| `~EstadoGuardadoUsuario()` | Releases the callback data if it has not been released yet. |

#### Free and internal functions

| Function | Description |
|---|---|
| `AvisosEscenaScript & avisos()` | Returns the global registry of scene notifications and, on the first call, registers in `ScriptRuntime::alSoltarScript` a hook that removes the listeners of each script instance that is released. |
| `std::string texto(const char * s)` | Converts a C string into `std::string`, returning an empty string if it is null. |
| `const char * devolver(std::string valor)` | Stores the text in a shared static buffer and returns its pointer, valid until the next call that returns text. |
| `std::mutex & mutexGuardadoUsuario()` | Returns the static mutex that serializes file reads and writes in the user's save folder. |
| `bool resolverRutaGuardadoUsuario(const char * nombreArchivoRelativo,std::string & rutaOut)` | Validates a relative file name (non-empty, without `:`, without a root, without `..` segments and with at least one real segment) and writes into `rutaOut` its normalized path within the game's save directory. Returns `false` if the name is invalid or there is no save directory. |
| `std::mutex & mutexGuardadosEnVuelo()` | Returns the static mutex that protects the counter of saves in progress and the list of active callbacks. |
| `std::condition_variable & cvGuardadosEnVuelo()` | Returns the static condition variable that is notified when an asynchronous save finishes. |
| `std::size_t & contadorGuardadosEnVuelo()` | Returns a reference to the static counter of asynchronous saves in progress. |
| `std::vector<std::weak_ptr<EstadoGuardadoUsuario>> & callbacksGuardadoActivos()` | Returns the static list of weak references to the save states with a pending callback or release. |
| `std::atomic<int> & proximoIdGuardadoUsuario()` | Returns the static atomic counter that assigns ids to asynchronous saves, starting at 1. |
| `void invalidarCallbacksGuardadoDe(const void * dueno)` | Under the mutex, marks as cancelled and removes from the list the saves of the given owner (all if it is `nullptr`) and then releases their data without invoking the callback; also discards expired references. |
| `void asegurarHookSoltarGuardado()` | Registers only once in `ScriptRuntime::alSoltarScript` a hook that invalidates the save callbacks of each script that is released. |
| `int despacharGuardadoUsuarioAsincrono(const char * nombreArchivoRelativo,std::string json,void (* alTerminar)(void * datos,bool ok),void (* liberar)(void * datos),void * datos)` | Queues on the `MotorHilos::compartido()` pool the atomic write of the JSON in the user folder (or runs it immediately if the pool does not accept work) and, when finished, schedules `alTerminar` on the main thread on behalf of the script, unless it has been cancelled. Returns the save id, or 0 if the path is invalid, after calling `alTerminar` with `false`. |

### [`Behaviour/ScriptGameObjectServiciosEventos.cpp`](../../FunshiEngineGL/src/Behaviour/ScriptGameObjectServiciosEventos.cpp)

#### Free and internal functions

| Function | Description |
|---|---|
| `EventosScript & busEventos()` | Returns the global `EventosScript` bus and, on the first call, registers in `ScriptRuntime::alSoltarScript` a hook that removes the subscriptions of each script instance that is released. |

### [`Behaviour/ScriptGameObjectServiciosInterfaz.cpp`](../../FunshiEngineGL/src/Behaviour/ScriptGameObjectServiciosInterfaz.cpp)

#### Free and internal functions

| Function | Description |
|---|---|
| `InterfaceComponent * componenteInterfaz(const void * interfaz)` | Reinterprets the opaque web interface handle as a pointer to `InterfaceComponent`. |
| `bool estaEnBajasPendientesInterfaz(const GameObject * objeto)` | Returns `true` if the object is marked for destruction at the end of the frame. Compares address and handle. |
| `template<typename Extractor> decltype(extraer (* static_cast<GameObject * > (nullptr))) buscarInterfazPriorizandoActivo(const char * nombreObjeto,Extractor && extraer)` | Traverses the scene in preorder looking for objects with that name not marked for destruction and applies `extraer` to each one; returns the first non-null result from an object active in the hierarchy or, if there is none, the first from an inactive one. Returns `nullptr` if there is no scene or no matches. |
| `void sincronizarRigidBodiesSubarbol(GameObject * nodo)` | Recursively traverses the object and its children, telling each `RigidBody` whether its owner is active in the hierarchy. |
| `GameObject * objetoCanvas(const void * interfaz)` | Reinterprets the opaque native interface handle as the `GameObject` that has the `Canvas`. |
| `Canvas * canvasDe(const void * interfaz)` | Returns the `Canvas` component of the handle's object, or `nullptr` if the handle is null or the object does not have one. |
| `GameObject * elementoDe(const void * interfaz,const char * idWidget)` | Returns the Canvas element whose object has the name `idWidget`, or `nullptr` if the handle or the id is null or it does not exist. |
| `TextoUI * textoDe(GameObject & elemento,int profundidad=0)` | Returns the element's `TextoUI` or, if it has none, that of the first descendant that has one, searching up to 8 levels deep; `nullptr` if there is none. |
| `bool finitos(std::initializer_list<float> valores)` | Returns `true` if all values in the list are finite. |

### [`Behaviour/ScriptGameObjectServiciosObjetos.cpp`](../../FunshiEngineGL/src/Behaviour/ScriptGameObjectServiciosObjetos.cpp)

#### Free and internal functions

| Function | Description |
|---|---|
| `std::string nombreLibrePara(const std::string & base)` | Returns `base` if no object in the scene or in the scripts' pending additions uses it and, otherwise, `base N` with the first free N ≥ 1 (the same result as `ClonadorObjetos::nombreLibre`), recording the suffixes in use without copying the names. |
| `std::vector<std::string> nombresTomados()` | Returns the names in use in the scene plus those of the objects created by scripts that are still waiting to enter the scene. |
| `bool encolarComponente(GameObject * o,std::unique_ptr<Component> componente)` | Queues a component to be added to the object at the end of the frame. Returns `false` if there is no editor or scene, the object does not belong to the scene or the component is null. |
| `bool componentePendiente(GameObject * o,bool collider)` | Returns `true` if a collider (with `collider` true) or a `RigidBody` (with `collider` false) is already queued for the object. |

### [`Behaviour/ScriptGameObjectServiciosRed.cpp`](../../FunshiEngineGL/src/Behaviour/ScriptGameObjectServiciosRed.cpp)

#### Free and internal functions

| Function | Description |
|---|---|
| `RedScripts & red()` | Returns the global `RedScripts` instance and, on the first call, registers in `ScriptRuntime::alSoltarScript` a hook that removes the network listeners of each script instance that is released. |
| `bool puertoValido(int puerto)` | Returns `true` if the port is between 0 and 65535. |

### [`Behaviour/ScriptGameObjectServiciosTareas.cpp`](../../FunshiEngineGL/src/Behaviour/ScriptGameObjectServiciosTareas.cpp)

#### Free and internal functions

| Function | Description |
|---|---|
| `TareasScript::Funcion envolver(FuncionC funcion,void * datos)` | Converts a C function pointer and its data into a `TareasScript::Funcion` that invokes it; returns an empty function if the pointer is null. |

### [`Behaviour/ScriptRuntime.h`](../../FunshiEngineGL/src/Behaviour/ScriptRuntime.h)

#### `class ScriptRuntime`

Static facade of the scripting system, independent of the language: chooses the backend according to the source extension (`.cpp`, `.rs`, `.java`, `.kt`), compiles and loads behaviours, dispatches their lifecycle and serialized fields, detects source changes for hot reloading, and manages the scripts' tasks and the release of whatever they leave registered. It is used by `GameScene`, the script components and the editor interface.

| Function | Description |
|---|---|
| `static const char * lenguajeDeFuente(const std::string & fuente)` | Returns the language according to the source's extension: `cpp`, `java`, `rust` or `kotlin`, or an empty string if the extension is not recognized. |
| `static BackendScript * backendPara(const std::string & lenguaje)` | Returns the backend registered for the language, or `nullptr` if there is none. |
| `static bool compilarYCargar(const std::string & fuente,const std::string & nombreClase,ComportamientoCargado & salida,std::string & error)` | Compiles and loads the source with default compilation options. Returns `false` and fills in `error` on failure. |
| `static bool compilarYCargar(const std::string & fuente,const std::string & nombreClase,ComportamientoCargado & salida,std::string & error,const OpcionesCompilacionScript & opciones,std::string * warningsOut=nullptr)` | Determines the source's language and delegates to its backend the compilation and loading of the class with the given options, returning the warnings in `warningsOut` if it is not null. Returns `false` and fills in `error` if the extension is not recognized, there is no backend for the language or compilation fails. |
| `static bool tieneArtefactoVigente(const std::string & fuente,const std::string & nombreClase)` | Returns `true` if the backend for the source's language has a current compiled artifact for that class. |
| `static void descargar(ComportamientoCargado & c)` | Releases the instance's tasks and registrations and then unloads it with its backend; if there is no backend, resets the behaviour to its empty state. |
| `static void descargar(ComportamientoCargado & c,GameObject * owner)` | Releases the instance's tasks and registrations and unloads it with its backend, indicating the owner `GameObject`; if there is no backend, resets the behaviour to its empty state. |
| `static void llamarInicio(ComportamientoCargado & c,GameObject * owner)` | Invokes the behavior's `onStart` through its backend, with the instance set as the current owner of the tasks. |
| `static void llamarActivar(ComportamientoCargado & c,GameObject * owner)` | Invokes the behavior's `onEnable` through its backend, with the instance set as the current owner. |
| `static void llamarDesactivar(ComportamientoCargado & c,GameObject * owner)` | Invokes the behavior's `onDisable` through its backend, with the instance set as the current owner. |
| `static void llamarActualizar(ComportamientoCargado & c,GameObject * owner,float deltaTime)` | Invokes the behavior's `onUpdate` with `deltaTime` through its backend, with the instance set as the current owner. |
| `static void llamarDetener(ComportamientoCargado & c,GameObject * owner)` | Invokes the behavior's `onStop` through its backend and then cancels its tasks and releases what it left registered (listeners, subscriptions and saves). |
| `static void llamarContacto(ComportamientoCargado & c,GameObject * owner,Collider * propio,Collider * otro,TipoContacto tipo)` | Invokes the collision callback corresponding to the contact type (enter, stay or exit) through the backend, with the instance set as the current owner. |
| `static void inyectar(ComportamientoCargado & c,const std::vector<ReflejoScripts::ValorCampo> & valores)` | Writes into the instance the values of the serialized fields through the language backend. |
| `static std::vector<ReflejoScripts::ValorCampo> extraer(ComportamientoCargado & c)` | Reads the values of the serialized fields from the instance through the backend; empty if there is no backend. |
| `static bool cambioElFuente(const ComportamientoCargado & c)` | Returns `true` if the source's modification date on disk differs from the one recorded at compile time; always `false` on Android, with hot reloading disabled, or for behaviours that are not loaded, precompiled or without a source. |
| `static void setHotReloadHabilitado(bool habilitado)` | Atomically enables or disables source change detection for hot reload. |
| `static bool hotReloadHabilitado()` | Returns whether hot reload is enabled. |
| `static void apagarScripts()` | Cancels all script tasks, releases all registrations and, if the JVM is started, shuts it down; it must be called after unloading all behaviours. |
| `static TareasScript & tareas()` | Returns the single `TareasScript` instance that manages the tasks of all scripts. |
| `static void alSoltarScript(std::function<void (const void * instancia)> funcion)` | Registers a function invoked with the script instance when it is stopped or unloaded, and with `nullptr` when the scripting system shuts down; ignores empty functions. |
| `static EstadoHerramientas estadoHerramientas()` | Queries the backends and returns an `EstadoHerramientas` with the paths and availability of the C++ and Rust compilers and, if the engine has JVM support, Java and Kotlin, plus the cache folder. |

#### `struct ScriptRuntime::ResultadoCarga`

Result of compiling a script for the editor status bar: name, whether it succeeded, and message.

#### `struct ScriptRuntime::EstadoHerramientas`

State of the external build tools for the editor status bar: paths of the C++ compiler, `javac`, `libjvm`, `rustc`, `cargo`, `kotlinc` and the Kotlin standard library, support and availability flags for each language, whether the JVM is started, and the cache folder. An empty field indicates that it was not detected.

### [`Behaviour/ScriptRuntime.cpp`](../../FunshiEngineGL/src/Behaviour/ScriptRuntime.cpp)

#### Free and internal functions

| Function | Description |
|---|---|
| `std::map<std::string,std::unique_ptr<BackendScript>> & backendRegistro()` | Returns the static registry of script backends indexed by language; on the first call it creates those for `cpp` and `rust` and, if the engine was compiled with `FUNSHI_JAVA`, also those for `java` and `kotlin`. |
| `std::string mtimeDe(const std::string & ruta)` | Returns the last modification date of `ruta` as text (file system clock count), or an empty string if it cannot be read. |
| `std::vector<std::function<void (const void *)>> & funcionesAlSoltar()` | Returns the static list of functions registered with `alSoltarScript`. |
| `void soltarScript(TareasScript & tareas,const void * instancia)` | Cancels and waits for the tasks of the given script instance (all if `nullptr`) and then invokes each function registered with `alSoltarScript` to release what the script left registered. |

### [`Behaviour/ScriptServiciosEscenas.h`](../../FunshiEngineGL/src/Behaviour/ScriptServiciosEscenas.h)

#### Free and internal functions

| Function | Description |
|---|---|
| `int serviciosEscenaSuscribir(int aviso,void (* oyente)(void * datos,const AvisoEscenaScript * aviso),void (* liberar)(void * datos),void * datos)` | Registers, on behalf of the current script, a C listener for scene notice 1 (load) or 2 (unload) that receives an `AvisoEscenaScript` built with the scene names. Returns the id, or 0 if the listener is null or the notice is invalid, in which case it calls `liberar`. |
| `bool serviciosEscenaDesuscribir(int id)` | Removes the scene listener with that id. Returns `false` if it did not exist. |
| `bool serviciosRedCambiarEscenaParaTodos(const char * nombre)` | Asks `RedScripts` for the server to switch to the given scene together with all players. Returns `false` if it is not the server, the scene does not exist or a previous change is in progress. |
| `bool serviciosPartidaFijarNumero(const char * clave,double valor)` | Stores a number in the key of the global save data. Returns `false` if the key is invalid. |
| `bool serviciosPartidaFijarTexto(const char * clave,const char * valor)` | Stores a text in the key of the global save data (a null value is stored as empty text). Returns `false` if it is rejected. |
| `bool serviciosPartidaFijarLogico(const char * clave,bool valor)` | Stores a boolean value in the key of the global save data. Returns `false` if it is rejected. |
| `bool serviciosPartidaFijarJson(const char * clave,const char * valorJson)` | Stores in the key the value described by the JSON text. Returns `false` if the text is null or not valid JSON, or the key is rejected. |
| `int serviciosPartidaTipo(const char * clave)` | Returns the type of the key's value as an integer: 0 does not exist, 1 number, 2 text, 3 boolean, 4 JSON. |
| `double serviciosPartidaNumero(const char * clave,double porDefecto)` | Returns the number of the key, or `porDefecto` if it does not exist or is of another type. |
| `const char * serviciosPartidaTexto(const char * clave)` | Returns the key's text in a buffer valid until the next call that returns text, or `nullptr` if the key does not exist or is not text. |
| `bool serviciosPartidaLogico(const char * clave,bool porDefecto)` | Returns the boolean value of the key, or `porDefecto` if it does not exist or is of another type. |
| `const char * serviciosPartidaJson(const char * clave)` | Returns the key's value serialized as JSON in a temporary buffer, or `nullptr` if the key does not exist. |
| `bool serviciosPartidaBorrar(const char * clave)` | Removes the key from the save data. Returns `false` if it did not exist. |
| `void serviciosPartidaLimpiar()` | Removes all save data. |
| `int serviciosPartidaCantidad()` | Returns the number of keys in the save data. |
| `const char * serviciosPartidaClave(int indice)` | Returns the key at the given position in alphabetical order in a temporary buffer, or `nullptr` if the index is out of range; each call recomputes the key list. |
| `bool serviciosPartidaGuardar(const char * ruta)` | Atomically saves all save data as JSON at the given path. Returns `false` if it fails. |
| `bool serviciosPartidaCargar(const char * ruta)` | Replaces the save data with that of the given JSON file; if it fails it changes nothing and returns `false`. |
| `const char * serviciosDirectorioGuardado()` | Returns the game's portable save directory in a temporary buffer valid until the next call that returns text. |
| `bool serviciosPartidaGuardarEnUsuario(const char * nombreArchivoRelativo)` | Serializes all save data and atomically writes it to the given relative file in the save folder, under the save mutex. Returns `false` if the path is invalid or the write fails. |
| `bool serviciosPartidaCargarDeUsuario(const char * nombreArchivoRelativo)` | Replaces the save data with that of the given relative file in the save folder, under the save mutex. Returns `false` if the path is invalid or the load fails. |
| `int serviciosPartidaGuardarEnUsuarioAsincrono(const char * nombreArchivoRelativo,void (* alTerminar)(void * datos,bool ok),void (* liberar)(void * datos),void * datos)` | Serializes all save data on the calling thread and dispatches its asynchronous write to the user folder. Returns the save id, or 0 if the path is invalid. |
| `bool serviciosPartidaGuardarEnUsuarioPorPrefijo(const char * nombreArchivoRelativo,const char * prefijo)` | Atomically writes to the user folder only the keys that start with `prefijo` (all if it is null or empty). Returns `false` if the path is invalid or the write fails. |
| `int serviciosPartidaGuardarEnUsuarioPorPrefijoAsincrono(const char * nombreArchivoRelativo,const char * prefijo,void (* alTerminar)(void * datos,bool ok),void (* liberar)(void * datos),void * datos)` | Serializes the keys that start with `prefijo` and dispatches their asynchronous write to the user folder. Returns the save id, or 0 if the path is invalid. |
| `bool serviciosPartidaCargarDeUsuarioOpciones(const char * nombreArchivoRelativo,bool mezclar)` | Loads the save data from the relative file in the user folder, replacing it or, with `mezclar`, merging it. Returns `false` if the path is invalid or the load fails. |
| `std::uint64_t serviciosPartidaSuscribirCambio(const char * claveOPrefijo,bool esPrefijo,void (* cb)(void * datos,const char * clave),void (* liberar)(void * datos),void * datos)` | Registers on behalf of the current script a C callback invoked with the key when the exact key or one with the given prefix changes; the first call installs the hook that removes the listeners when a script is unloaded. Returns the id, or 0 if the key or the callback is null (calling `liberar`). |
| `bool serviciosPartidaDesuscribirCambio(std::uint64_t id)` | Removes the save data change subscription with that id. Returns `false` if it did not exist. |

### [`Behaviour/ScriptServiciosEventos.h`](../../FunshiEngineGL/src/Behaviour/ScriptServiciosEventos.h)

#### Free and internal functions

| Function | Description |
|---|---|
| `std::int64_t serviciosEventoSuscribir(const FiltroEventoScriptC * filtro,void (* oyente)(void * datos,const EventoScriptC * evento),void (* liberar)(void * datos),void * datos)` | Converts the C filter into `EventosScript::Filtro` and registers on behalf of the current script a C listener that receives each event translated to `EventoScriptC`. Returns the subscription id, or 0 if the listener or the filter is null or the event name is missing (calling `liberar`). |
| `bool serviciosEventoDesuscribir(std::int64_t id)` | Removes the event subscription with that id. Returns `false` if it did not exist. |
| `bool serviciosEventoPublicar(const char * nombre,const char * datos,void * emisor)` | Synchronously publishes a custom event with the given text payload and sender. Returns `false` if the name is empty or is an engine-reserved event. |
| `bool serviciosEventoEsDelMotor(const char * nombre)` | Returns `true` if the name corresponds to an engine-reserved event. |
| `int serviciosEventoCantidadSuscriptores(const char * nombre)` | Returns the number of subscriptions to the given event, or the total if the name is null or empty. |

### [`Behaviour/ScriptServiciosRed.h`](../../FunshiEngineGL/src/Behaviour/ScriptServiciosRed.h)

#### Free and internal functions

| Function | Description |
|---|---|
| `bool serviciosRedIniciarHost(int puerto,int maxClientes)` | Starts a server without a password on the given port with the given maximum of clients. Returns `false` if the port is outside 0 to 65535 or it could not be started. |
| `bool serviciosRedConectar(const char * ip,int puerto)` | Starts a connection as a client to the given IP and port, without a password. Returns `false` if the IP is empty, the port is not between 1 and 65535 or it could not be started. |
| `void serviciosRedCerrar()` | Closes the current network session, whether server or client. |
| `int serviciosRedEstado()` | Returns the network state: 0 disconnected, 1 server, 2 connecting, 3 connected. |
| `int serviciosRedMiPeerId()` | Returns the own player id: 0 the server, 1 or more a client, -1 without a connection. |
| `int serviciosRedCantidadPeers()` | Returns the number of connected peers. |
| `bool serviciosRedEnviar(int peerDestino,const void * datos,int tam,bool confiable)` | Sends raw bytes to the given peer (-1: to everyone from the server or to the server from a client), over a reliable channel or not. Returns `false` if it could not be sent. |
| `int serviciosRedRecibir(int * outPeerId,void * buffer,int maxTam)` | Pops the next raw-bytes message, writes the sending peer and copies the data into `buffer`. Returns the bytes read, 0 if there are no messages, or the required size as a negative number if the buffer is null or too small (the message stays in the queue). |
| `bool serviciosRedIniciarServidor(int puerto,int maxJugadores,const char * clave,unsigned idJuego,const char * ipEscucha,bool jugadorLocal)` | Starts a match server with port, maximum players, password, `idJuego`, listening IP and whether there is a local player. Returns `false` if the port is outside 0 to 65535 or it could not be started. |
| `bool serviciosRedConectarA(const char * direccion,int puerto,const char * clave,const char * datosEntrada,unsigned idJuego)` | Starts a match connection as a client to the address (IP or name) with password, join text and `idJuego`; the result arrives through the connection notices. Returns `false` if the address is empty or it could not be started. |
| `bool serviciosRedExpulsar(int jugador)` | From the server, kicks the given player. Returns `false` if it could not. |
| `int serviciosRedJugadores(int * salida,int maxCantidad)` | Copies into `salida`, up to `maxCantidad`, the ids of the match's players and returns the total even if it exceeds it. |
| `float serviciosRedPing(int jugador)` | Returns the round-trip time in milliseconds with the given player, or -1 if it is not known. |
| `float serviciosRedPerdida(int jugador)` | Returns the fraction of lost packets (0 to 1) with the given player. |
| `int serviciosRedUltimoMotivo()` | Returns as an integer the reason for the last disconnection or failure (0 none). |
| `bool serviciosRedEnviarMensaje(int destino,const char * tipo,const void * datos,int tam,int canal)` | Sends a typed message to the given destination over channel 0 (unreliable), 1 (reliable) or 2 (ordered). Returns `false` if the type is null, the channel or the size is invalid, the data is missing or the send fails. |
| `int serviciosRedRecibirMensaje(int * outJugador,char * outTipo,int maxTipo,int * outCanal,void * buffer,int maxTam,int * outTam)` | Queries the next message that no listener took, writes player, type (truncated to `maxTipo`), channel and size, and copies the data into `buffer`. Returns 1 if it popped a message, 0 if there is none, or -1 if the buffer is null or too small, in which case the message stays in the queue. |
| `int serviciosRedSuscribir(int aviso,const char * tipo,void (* oyente)(void * datos,AvisoRedScript * aviso),void (* liberar)(void * datos),void * datos)` | Registers on behalf of the current script a C listener for network notice 1 to 8 (with a type filter for messages) that receives an `AvisoRedScript`; the value of `aceptar` left by the listener is returned to the network. Returns the id, or 0 if the listener is null or the notice is invalid (calling `liberar`). |
| `bool serviciosRedDesuscribir(int id)` | Removes the network listener with that id. Returns `false` if it did not exist. |

### [`Behaviour/ScriptServiciosTareas.h`](../../FunshiEngineGL/src/Behaviour/ScriptServiciosTareas.h)

#### Free and internal functions

| Function | Description |
|---|---|
| `int serviciosTareaEnSegundoPlano(void (* trabajo)(void *),void (* alTerminar)(void *),void (* liberar)(void *),void * datos)` | Queues in `ScriptRuntime::tareas()`, on behalf of the current script, a C job for a worker thread with its optional `alTerminar` on the main thread and its `liberar`. Returns the task id, or 0 if it could not. |
| `int serviciosTareaEnHiloPrincipal(void (* funcion)(void *),void (* liberar)(void *),void * datos)` | Queues, on behalf of the current script, a C function to run on the main thread before the next `onUpdate`; it can be called from any thread. Returns the task id, or 0 if it could not. |
| `int serviciosTareaDespues(float segundos,void (* funcion)(void *),void (* liberar)(void *),void * datos)` | Schedules, on behalf of the current script, a C function to run on the main thread after the given game seconds. Returns the task id, or 0 if it could not. |
| `bool serviciosTareaCancelar(int id)` | Cancels the task with that id. Returns `true` if it had not completed yet; a job already running finishes and its `alTerminar` is not invoked. |
| `bool serviciosTareaCancelada()` | Returns whether the task running on the current thread was cancelled. |
| `bool serviciosEsHiloPrincipal()` | Returns `true` if it is running on the main thread or if the main thread has not been set yet. |
| `bool enHiloPrincipalScript(const char * servicio)` | Returns `true` if running on the main thread or the main thread has not been set yet; on another thread returns `false` and writes a single warning on `std::cerr` per service name, protected by a mutex. |

## Behaviour/Backends

The engine's scripting language backends. Each backend implements `BackendScript` for C++, Java, Kotlin or Rust: it compiles the script source with the corresponding tool, maintains an artifact cache, loads the result (dynamic library or class in an embedded JVM) and invokes the behaviour's callbacks. Also includes toolchain detection (JDK, Kotlin, Rust, Visual Studio), building of compilation commands and the JNI native functions that expose the engine API to JVM scripts.

### [`Behaviour/Backends/BackendCpp.h`](../../FunshiEngineGL/src/Behaviour/Backends/BackendCpp.h)

#### `class BackendCpp`

C++ script backend: compiles the `.cpp` into a shared library with the engine's compiler, stores it in a cache keyed by the hash of the source and its headers, loads it with `dlopen`/`LoadLibrary` and instantiates the `IScriptBehaviour` through the exported factory. It also uses precompiled artifacts from the manifest and, on Android, the libraries packaged in the APK.

| Function | Description |
|---|---|
| `const char * lenguaje() const override` | Returns `cpp`. |
| `bool compilarYCargar(const std::string & fuente,const std::string & nombreClase,ComportamientoCargado & salida,std::string & error) override` | Calls `compilarYCargarConOpciones` with default options and without warning output. |
| `bool compilarYCargarConOpciones(const std::string & fuente,const std::string & nombreClase,ComportamientoCargado & salida,std::string & error,const OpcionesCompilacionScript & opciones,std::string * warningsOut=nullptr) override` | Obtains the script's library (precompiled, cached, or by compiling it in a temporary folder under a per-artifact mutex), loads it, instantiates the behaviour with the exported factory, connects the API and services table to it and fills in `salida`. Returns `false` with the message in `error` if the source or headers are missing, if compilation fails or if the library or its factory cannot be loaded. |
| `bool tieneArtefactoVigente(const std::string & fuente,const std::string & nombreClase) const override` | Returns `true` if there is a precompiled artifact in the manifest or a non-empty cached library for the source's current version; on Android it always returns `true`. |
| `void descargar(ComportamientoCargado & comportamiento) override` | Unloads the behaviour without an owner object, that is, without invoking `onStop`. |
| `void descargar(ComportamientoCargado & comportamiento,GameObject * owner) override` | If there is an owner, invokes `onStop`, destroys the instance, resets `comportamiento` before closing the library and, if it is not precompiled, closes it and records the unload in the artifact cache. |
| `void llamarInicio(ComportamientoCargado & comportamiento,GameObject * owner) override` | Invokes the instance's `onStart`, protected against exceptions. |
| `void llamarActivar(ComportamientoCargado & comportamiento,GameObject * owner) override` | Invokes the instance's `onEnable`, protected against exceptions. |
| `void llamarDesactivar(ComportamientoCargado & comportamiento,GameObject * owner) override` | Invokes the instance's `onDisable`, protected against exceptions. |
| `void llamarActualizar(ComportamientoCargado & comportamiento,GameObject * owner,float deltaTime) override` | Invokes the instance's `onUpdate` with `deltaTime`, protected against exceptions. |
| `void llamarDetener(ComportamientoCargado & comportamiento,GameObject * owner) override` | Invokes the instance's `onStop`, protected against exceptions. |
| `void llamarContacto(ComportamientoCargado & comportamiento,GameObject * owner,Collider * propio,Collider * otro,TipoContacto tipo) override` | Invokes `onCollisionEnter`, `onCollisionStay` or `onCollisionExit` according to `tipo`, protected against exceptions; does nothing if the behavior is not valid or has already failed. |
| `static std::string hashBaseArtefacto(const std::string & fuente)` | Returns in hexadecimal the 64-bit FNV-1a hash of the canonical path of the source, the compiler, its flags and the version of the scripts runtime. |
| `static std::string artefacto(const std::string & fuente,const std::string & hashBase)` | Returns the path of the artifact in the cache folder, formed by `hashBase` and the version fingerprint of the source and its engine includes (computed with `huellaVersionFuenteMemo`), with the platform's library extension. |
| `static std::string compiladorRuta()` | Returns the C++ compiler used for scripts, to show it in the editor's status bar. |
| `static std::string cacheDir()` | Returns the script artifact cache folder. |

### [`Behaviour/Backends/BackendCpp.cpp`](../../FunshiEngineGL/src/Behaviour/Backends/BackendCpp.cpp)

#### `struct BackendCpp::compilarYCargarConOpciones::ModuloPrecompilado`

Entry of the static cache of already loaded precompiled libraries within `compilarYCargarConOpciones`: the library handle and its factory function.

#### Free and internal functions

| Function | Description |
|---|---|
| `const char * nombreFabrica()` | Returns the name of the factory symbol exported by the compiled library of a C++ script (`FUNSHI_SYM_CREAR`). |
| `void registrarFalloCallback(ComportamientoCargado & comportamiento,const char * callback,const std::string & detalle)` | Marks the behaviour as having a runtime failure, stores the callback name and the detail, and records an error-level diagnostic event `SCRIPT_CALLBACK_FAILED`. Only records the first failure and does not throw exceptions. |
| `template<typename Funcion> void invocarCallback(ComportamientoCargado & comportamiento,const char * callback,Funcion && funcion)` | Runs `funcion` if the behavior is valid and has no previous failure; catches any exception and records it with `registrarFalloCallback`, so that the behavior stops receiving callbacks. |
| `std::string compilador()` | Returns the C++ compiler for scripts: the one in the `FUNSHI_CXX` environment variable if it is set (with a warning on `std::cerr` if the path does not exist) or the one chosen by `CompilacionCpp::elegirCompilador` based on the engine's compiler and the presence of Visual Studio. |
| `std::string directorioSrcMotor()` | Returns the engine headers folder for compiling scripts, resolved with `RutaCabecerasScript::resolver` from `FUNSHI_SRC_DIR` (environment or build-time value) and the executable's directory; may return an empty string if it is not found. |
| `std::string directorioCache()` | Returns the script artifacts cache folder: `funshi_scripts` inside `TEMP` on Windows or inside `TMPDIR` (or `/tmp`) elsewhere. |
| `std::string mtimeDe(const std::string & ruta)` | Returns as text the file's last modification date, or an empty string if it cannot be read. |
| `bool artefactoDisponible(const std::string & artefactoPath)` | Returns `true` if the path is a regular file with a size greater than zero. |

### [`Behaviour/Backends/BackendJava.h`](../../FunshiEngineGL/src/Behaviour/Backends/BackendJava.h)

#### `class BackendJava`

Java script backend: compiles the `.java` with `javac` together with the embedded SDK into a cached classes folder and runs the behaviour on a dynamically loaded (`libjvm`/`jvm.dll`) or adopted (ART on Android) JVM, through JNI. Each behaviour is loaded with its own class loader, and serializable fields are read and written through JNI reflection.

| Function | Description |
|---|---|
| `const char * lenguaje() const override` | Returns `java`. |
| `bool compilarYCargar(const std::string & fuente,const std::string & nombreClase,ComportamientoCargado & salida,std::string & error) override` | Uses the manifest's precompiled class if it exists; otherwise, ensures the SDK is compiled, recompiles the source with `javac` when the compiled class is missing or older than the source, and loads the class into `salida`. Returns `false` with the message in `error` if the source or `javac` is missing, if compilation fails or if loading into the JVM fails. |
| `void descargar(ComportamientoCargado & comportamiento) override` | Unloads the behaviour without an owner object, that is, without invoking `detener`. |
| `void descargar(ComportamientoCargado & comportamiento,GameObject * owner) override` | If there is an owner, invokes `detener` on the Java instance, releases the global references of the instance, the class and the loader, destroys the `DatosJava` and resets `comportamiento`. |
| `void llamarInicio(ComportamientoCargado & comportamiento,GameObject * owner) override` | Invokes `iniciar(long)` on the Java instance with the owner's handle and records any Java exception as a runtime failure. |
| `void llamarActivar(ComportamientoCargado & comportamiento,GameObject * owner) override` | Invokes `alActivar(long)` on the Java instance if the class defines it; records any exception as a runtime failure. |
| `void llamarDesactivar(ComportamientoCargado & comportamiento,GameObject * owner) override` | Invokes `alDesactivar(long)` on the Java instance if the class defines it; records any exception as a runtime failure. |
| `void llamarActualizar(ComportamientoCargado & comportamiento,GameObject * owner,float deltaTime) override` | Invokes `actualizar(long, double)` on the Java instance with the owner's handle and `deltaTime`; records any exception as a runtime failure. |
| `void llamarDetener(ComportamientoCargado & comportamiento,GameObject * owner) override` | Invokes `detener(long)` on the Java instance; records any exception as a runtime failure. |
| `void llamarContacto(ComportamientoCargado & comportamiento,GameObject * owner,Collider * propio,Collider * otro,TipoContacto tipo) override` | Invokes `colisionInicio`, `colisionPersistencia` or `colisionFin` according to `tipo`, with the handles of the owner and of both colliders; records any exception as a runtime failure. |
| `void inyectar(ComportamientoCargado & comportamiento,const std::vector<ReflejoScripts::ValorCampo> & valores) override` | Writes through JNI into the Java instance's fields the values matched by name according to their type; object-type fields are resolved by name to a `GameObject` handle. Fields without a value are not modified. |
| `std::vector<ReflejoScripts::ValorCampo> extraer(ComportamientoCargado & comportamiento) override` | Reads through JNI the serializable fields of the Java instance and returns their values; object-type fields are returned as the name of the referenced `GameObject`. |
| `static std::string javacRuta()` | Returns the `javac` path used by the backend. |
| `static std::string libjvmRuta()` | Returns the path of the JVM library resolved at runtime. |
| `static bool jvmArrancada()` | Returns whether the JVM is already started or adopted. |
| `static std::string cacheDir()` | Returns the Java scripts cache folder. |
| `static bool adoptarJvmExterna(void * javaVm)` | Adopts an already initialized `JavaVM*` (for example ART on Android), attaching the current thread if needed, without loading `libjvm`. Returns `false` if the pointer is null or the JNI environment cannot be obtained. |
| `static void apagarJvm()` | Frees the class cache and, if the JVM is owned, destroys it with `DestroyJavaVM`; if it is external it only forgets it. It must be called from the thread that created the JVM and after unloading all scripts. |

### [`Behaviour/Backends/BackendJavaCiclo.cpp`](../../FunshiEngineGL/src/Behaviour/Backends/BackendJavaCiclo.cpp)

#### Free and internal functions

| Function | Description |
|---|---|
| `void informarExcepcion(ComportamientoCargado & comportamiento,JNIEnv * env,const char * operacion)` | If there is an unhandled Java exception, clears it and, if it is the behavior's first failure, marks it with a runtime failure, stores the operation and the detail and records a `SCRIPT_CALLBACK_FAILED` diagnostic event. |

### [`Behaviour/Backends/BackendJavaCompilacion.cpp`](../../FunshiEngineGL/src/Behaviour/Backends/BackendJavaCompilacion.cpp)

#### `struct (anonymous)::CacheClaseJvm`

Entry of the cache of loaded Java classes: global references to the loader and the class, and the `jmethodID` values of the constructor and of the lifecycle and collision callbacks.

#### Free and internal functions

| Function | Description |
|---|---|
| `std::vector<std::string> rutasSdkRed(const std::string & sdkDir)` | Returns the paths, within `sdkDir`, of the Java SDK sources for networking, scenes, match data and events (`Red.java`, `Escena.java`, `Partida.java`, `Eventos.java`, among others). |
| `std::string firmarCaracter(const std::string & tipo)` | Returns the JNI type descriptor for a supported Java type name (`int`, `long`, `float`, `double`, `boolean`, `java.lang.String`), or an empty string if it is not supported. |
| `ReflejoScripts::TagTipo etiquetaDeTipo(const std::string & tipo)` | Returns the serializable field type tag for a Java type: `long` is interpreted as a `GameObject` reference (`Objeto`) and any non-numeric, non-boolean type as `Texto`. |
| `std::string leerArchivo(const std::string & ruta)` | Returns the whole content of the file, or an empty string if it cannot be opened. |
| `void escribirSiCambia(const std::string & ruta,const std::string & contenido)` | Writes `contenido` to `ruta`, creating the necessary folders, only if the file does not exist or its content differs. |
| `std::unordered_map<std::string,CacheClaseJvm> & mapaCacheClasesJvm()` | Returns the static map of loaded Java classes, indexed by classes folder, class name and source date. |

### [`Behaviour/Backends/BackendJavaDetalle.h`](../../FunshiEngineGL/src/Behaviour/Backends/BackendJavaDetalle.h)

#### `struct BackendJavaDetalle::Jvm`

Global state of the JVM used by `BackendJava`: the loaded `libjvm` library, the `JavaVM` and the `JNIEnv` of the thread that created or adopted it, whether the JVM is external (for example ART on Android), and the last error message.

#### `struct (anonymous)::raicesRegistroWindows::Origen`

Pair of registry key and value name that `raicesRegistroWindows` queries to obtain the root of each JDK.

#### `class BackendJavaDetalle::MarcoLocalJNI`

RAII guard for a JNI local reference frame: `abrir` pushes it and the destructor pops it if it was opened.

| Function | Description |
|---|---|
| `explicit MarcoLocalJNI(JNIEnv * entorno)` | Stores the JNI environment without opening any frame. |
| `~MarcoLocalJNI()` | Releases the local reference frame if it was opened. |
| `bool abrir(jint capacidad)` | Pushes a local reference frame with the given capacity; returns `true` if it was opened. |

#### `struct BackendJavaDetalle::DatosJava`

Private state of `BackendJava` for a loaded behaviour (stored in `ComportamientoCargado::datos`): global references to the class and its loader, the `jmethodID` values of the lifecycle and collision callbacks, and the `jfieldID` values of the serializable fields by name.

#### Free and internal functions

| Function | Description |
|---|---|
| `Jvm & jvm()` | Returns the single (static) instance of the `Jvm` state. |
| `std::string directorioCache()` | Returns the Java scripts cache folder: `funshi_scripts/java` inside `TEMP` on Windows or inside `TMPDIR` (or `/tmp`) elsewhere. |
| `void limpiarCacheClasesJvm(JNIEnv * env)` | Releases the JNI global references of classes and loaders stored in the Java class cache and empties the cache; without `env` it only empties the map. |
| `fs::path libjvmEnRaiz(const fs::path & raiz)` | Returns the path of the JVM library (`bin/server/jvm.dll` on Windows, `lib/server/libjvm.so` or `.dylib` elsewhere) inside the given JDK root, or an empty path if it does not exist. On Windows it also accepts the path of a `jvm.lib` as the root. |
| `fs::path javacEnRaiz(const fs::path & raiz)` | Returns the path of `bin/javac` (or `bin/javac.exe`) inside the given JDK root, or an empty path if it does not exist. |
| `fs::path raizJreEmbebido()` | Returns the `jre` folder next to the executable, or an empty path if the executable's directory is not known. |
| `std::vector<fs::path> raicesRegistroWindows()` | Windows only: returns the JDK roots registered in the Windows registry under the JavaSoft and Eclipse Adoptium keys. |
| `std::vector<fs::path> raicesComunesWindows()` | Windows only: returns the subfolders of the usual JDK installation locations in `Program Files` (Java, Eclipse Adoptium, Microsoft, Amazon Corretto, Zulu) and in `LOCALAPPDATA`. |
| `std::vector<fs::path> raicesJdk()` | Returns, without duplicates and in order of priority, the candidate JDK roots: the embedded JRE, the JDK in the engine's toolchains folder, `JAVA_HOME` and the registry and usual installation locations of the platform. |
| `const std::vector<fs::path> & raicesJdkCache()` | Returns the list from `raicesJdk`, computed only once on the first call. |
| `const ResolucionJdk::Herramientas & herramientasJdk()` | Returns, computed only once, the JDK tools to use: the JVM library (from `FUNSHI_LIBJVM` or from the first root with a JVM), its root and the `javac` of that same root; as a last resort it uses the JVM path set at compile time, and the `JAVAC` variable replaces the deduced compiler. |
| `std::string rutaLibjvm()` | Returns the path of the JVM library resolved by `herramientasJdk`. |
| `bool arrancarJvm(const std::string & classesDir,std::string & error)` | Loads the JVM library and creates the virtual machine with the classpath `classesDir` plus the Kotlin standard library if available. Returns `true` if the JVM was already started or was created; returns `false` with the message in `error` if there is no library, it does not export `JNI_CreateJavaVM`, or creation fails. |
| `JNIEnv * entorno()` | Returns the JVM's `JNIEnv`, or `nullptr` if it is not started. |
| `std::string javacExe()` | Returns the `javac` path resolved by `herramientasJdk` or, if there is none, the value set at compile time (`javac` by default). |
| `inline std::string nuevoNombreUTF8(const std::string & estrecho)` | Converts a string in the system's native encoding to UTF-8 to pass it to JNI; on POSIX it returns it unchanged. |
| `std::string detalleExcepcion(JNIEnv * env)` | If there is an unhandled Java exception, returns its message or, if it has none, the simple name of its class, and clears it; returns an empty string if there is no exception. |
| `std::string leerCadena(JNIEnv * env,jstring valor)` | Returns the UTF-8 content of the Java string, or an empty string if `env` or `valor` are null or it cannot be read. |
| `std::string contextoHerramientas(const std::string & classesDir)` | Returns a multi-line text block with the cache folder, the classes folder and the resolved paths of `javac`, the JVM and the JDK, to append to error messages. |
| `void * comoObjeto(jlong objeto)` | Converts the `long` handle received from Java into the opaque pointer to the engine object. |
| `jstring nativoNombre(JNIEnv * env,jclass,jlong objeto)` | JNI implementation of `Nativo.nombre`: returns the object's name as a Java string (empty if it has none). |
| `jfloat nativoPosicionX(JNIEnv *,jclass,jlong o)` | JNI implementation of `Nativo.posicionX`: returns the X coordinate of the object's position. |
| `jfloat nativoPosicionY(JNIEnv *,jclass,jlong o)` | JNI implementation of `Nativo.posicionY`: returns the Y coordinate of the object's position. |
| `jfloat nativoPosicionZ(JNIEnv *,jclass,jlong o)` | JNI implementation of `Nativo.posicionZ`: returns the Z coordinate of the object's position. |
| `void nativoFijarPosicion(JNIEnv *,jclass,jlong o,jfloat x,jfloat y,jfloat z)` | JNI implementation of `Nativo.fijarPosicion`: assigns the object's position. |
| `jboolean nativoFijarVelocidadHorizontal(JNIEnv *,jclass,jlong o,jfloat x,jfloat z)` | JNI implementation of `Nativo.fijarVelocidadHorizontal`: assigns the world horizontal velocity (X, Z) of the object's rigid body; returns `false` if it has no `RigidBody`. |
| `jboolean nativoSaltar(JNIEnv *,jclass,jlong o,jfloat velocidad)` | JNI implementation of `Nativo.saltar`: applies a jump with the given velocity if the body is grounded; returns whether it jumped. |
| `jstring nativoEtiqueta(JNIEnv * env,jclass,jlong objeto)` | JNI implementation of `Nativo.etiqueta`: returns the object's tag as a Java string (empty if it has none). |
| `jboolean nativoTieneEtiqueta(JNIEnv * env,jclass,jlong objeto,jstring etiqueta)` | JNI implementation of `Nativo.tieneEtiqueta`: returns whether the object has the given tag; `false` if the tag is null. |
| `jlong nativoObjetoDeCollider(JNIEnv *,jclass,jlong collider)` | JNI implementation of `Nativo.objetoDeCollider`: returns the handle of the object that owns the collider, or 0. |
| `void nativoFijarEscala(JNIEnv *,jclass,jlong o,jfloat x,jfloat y,jfloat z)` | JNI implementation of `Nativo.fijarEscala`: assigns the object's scale. |
| `void nativoFijarRotacion(JNIEnv *,jclass,jlong o,jfloat a,jfloat x,jfloat y,jfloat z)` | JNI implementation of `Nativo.fijarRotacion`: assigns the object's rotation as angle and axis. |
| `jfloat nativoRotacion(JNIEnv *,jclass,jlong objeto,int eje)` | Returns a component of the object's rotation according to `eje`: 0 the angle in radians, 1, 2 and 3 the X, Y and Z components of the unit axis. |
| `jfloat nativoEscala(JNIEnv *,jclass,jlong objeto,int eje)` | Returns the component of the object's scale according to `eje` (0 = X, 1 = Y, other = Z). |
| `jfloat nativoRotacionAngulo(JNIEnv * e,jclass c,jlong o)` | JNI implementation of `Nativo.rotacionAngulo`: returns the object's rotation angle in radians. |
| `jfloat nativoRotacionEjeX(JNIEnv * e,jclass c,jlong o)` | JNI implementation of `Nativo.rotacionEjeX`: returns the X component of the rotation axis. |
| `jfloat nativoRotacionEjeY(JNIEnv * e,jclass c,jlong o)` | JNI implementation of `Nativo.rotacionEjeY`: returns the Y component of the rotation axis. |
| `jfloat nativoRotacionEjeZ(JNIEnv * e,jclass c,jlong o)` | JNI implementation of `Nativo.rotacionEjeZ`: returns the Z component of the rotation axis. |
| `jfloat nativoEscalaX(JNIEnv * e,jclass c,jlong o)` | JNI implementation of `Nativo.escalaX`: returns the object's X scale. |
| `jfloat nativoEscalaY(JNIEnv * e,jclass c,jlong o)` | JNI implementation of `Nativo.escalaY`: returns the object's Y scale. |
| `jfloat nativoEscalaZ(JNIEnv * e,jclass c,jlong o)` | JNI implementation of `Nativo.escalaZ`: returns the object's Z scale. |
| `void nativoImprimir(JNIEnv * env,jclass,jstring texto)` | JNI implementation of `Nativo.imprimir`: writes the text to the engine's console; ignores null strings. |
| `jint nativoReproducirSonido(JNIEnv * env,jclass,jstring ruta,jfloat volumen,jboolean bucle)` | JNI implementation of `Nativo.reproducirSonido`: plays the sound file with the given volume and loop; returns a handle greater than or equal to 0, or -1 if the path is null or it could not be played. |
| `void nativoDetenerSonido(JNIEnv *,jclass,jint handle)` | JNI implementation of `Nativo.detenerSonido`: stops the sound with the given handle. |
| `jboolean nativoReproducirMusica(JNIEnv * env,jclass,jstring ruta,jfloat volumen,jfloat fundido)` | JNI implementation of `Nativo.reproducirMusica`: plays the music track with the given volume and fade; returns `false` if the path is null or it could not be played. |
| `void nativoDetenerMusica(JNIEnv *,jclass,jfloat fundido)` | JNI implementation of `Nativo.detenerMusica`: stops the music with a fade-out of the given duration. |
| `void nativoVolumenMusica(JNIEnv *,jclass,jfloat volumen)` | JNI implementation of `Nativo.volumenMusica`: assigns the music volume. |
| `jlong nativoObjetoPorNombre(JNIEnv * env,jclass,jstring nombre)` | JNI implementation of `Nativo.objetoPorNombre`: returns the handle of the object with that name, or 0 if it does not exist or the name is null. |
| `jlong nativoObjetoPorId(JNIEnv *,jclass,jint id)` | JNI implementation of `Nativo.objetoPorId`: returns the handle of the object with that persistent ID, or 0. |
| `jlong nativoObjetoPorEtiqueta(JNIEnv * env,jclass,jstring etiqueta)` | JNI implementation of `Nativo.objetoPorEtiqueta`: returns the handle of the first object with that tag, or 0 if there is none or the tag is null. |
| `jboolean nativoTecla(JNIEnv * env,jstring tecla,int consulta)` | Queries the state of the named key according to `consulta`: 0 held down, 1 pressed in this frame, any other value released in this frame. Returns `false` if the name is null. |
| `jboolean nativoTeclaSostiene(JNIEnv * env,jclass,jstring tecla)` | JNI implementation of `Nativo.teclaSostiene`: returns whether the named key is held down. |
| `jboolean nativoTeclaPresionada(JNIEnv * env,jclass,jstring tecla)` | JNI implementation of `Nativo.teclaPresionada`: returns whether the named key was pressed in this frame. |
| `jboolean nativoTeclaSoltada(JNIEnv * env,jclass,jstring tecla)` | JNI implementation of `Nativo.teclaSoltada`: returns whether the named key was released in this frame. |
| `jfloat nativoDeltaMouseX(JNIEnv *,jclass)` | JNI implementation of `Nativo.deltaMouseX`: returns the horizontal mouse displacement in the frame. |
| `jfloat nativoDeltaMouseY(JNIEnv *,jclass)` | JNI implementation of `Nativo.deltaMouseY`: returns the vertical mouse displacement in the frame. |
| `jfloat nativoMasa(JNIEnv *,jclass,jlong o)` | JNI implementation of `Nativo.masa`: returns the rigid body's mass (0 = static or no body). |
| `jboolean nativoFijarMasa(JNIEnv *,jclass,jlong o,jfloat masa)` | JNI implementation of `Nativo.fijarMasa`: assigns the rigid body's mass; returns `false` if the object does not have the required component. |
| `jboolean nativoUsaGravedad(JNIEnv *,jclass,jlong o)` | JNI implementation of `Nativo.usaGravedad`: returns whether the rigid body uses gravity. |
| `jboolean nativoFijarUsoGravedad(JNIEnv *,jclass,jlong o,jboolean usar)` | JNI implementation of `Nativo.fijarUsoGravedad`: enables or disables the rigid body's gravity; returns `false` if the object does not have the required component. |
| `jfloat nativoEscalaGravedad(JNIEnv *,jclass,jlong o)` | JNI implementation of `Nativo.escalaGravedad`: returns the rigid body's gravity scale factor. |
| `jboolean nativoFijarEscalaGravedad(JNIEnv *,jclass,jlong o,jfloat escala)` | JNI implementation of `Nativo.fijarEscalaGravedad`: assigns the rigid body's gravity scale factor; returns `false` if the object does not have the required component. |
| `jfloat nativoFriccion(JNIEnv *,jclass,jlong o)` | JNI implementation of `Nativo.friccion`: returns the rigid body's friction. |
| `jboolean nativoFijarFriccion(JNIEnv *,jclass,jlong o,jfloat friccion)` | JNI implementation of `Nativo.fijarFriccion`: assigns the rigid body's friction; returns `false` if the object does not have the required component. |
| `jboolean nativoFreezeEje(JNIEnv *,jclass,jlong o,jint eje,bool rotacion)` | Returns whether the given axis (0 = X, 1 = Y, 2 = Z) of the rigid body has its rotation (`rotacion` true) or its position frozen. |
| `jboolean nativoPosicionCongelada(JNIEnv * e,jclass c,jlong o,jint eje)` | JNI implementation of `Nativo.posicionCongelada`: returns whether the body's position is frozen on the given axis. |
| `jboolean nativoRotacionCongelada(JNIEnv * e,jclass c,jlong o,jint eje)` | JNI implementation of `Nativo.rotacionCongelada`: returns whether the body's rotation is frozen on the given axis. |
| `jboolean nativoFijarFreeze(JNIEnv *,jclass,jlong o,jboolean x,jboolean y,jboolean z,bool rotacion)` | Freezes or releases per axis the rotation (`rotacion` true) or the position of the rigid body; returns `false` if the object has no body. |
| `jboolean nativoFijarFreezePosicion(JNIEnv * e,jclass c,jlong o,jboolean x,jboolean y,jboolean z)` | JNI implementation of `Nativo.fijarFreezePosicion`: freezes or releases the body's position on X, Y and Z; returns `false` if the object does not have the required component. |
| `jboolean nativoFijarFreezeRotacion(JNIEnv * e,jclass c,jlong o,jboolean x,jboolean y,jboolean z)` | JNI implementation of `Nativo.fijarFreezeRotacion`: freezes or releases the body's rotation on X, Y and Z; returns `false` if the object does not have the required component. |
| `void nativoFijarGravedadGlobal(JNIEnv *,jclass,jfloat x,jfloat y,jfloat z)` | JNI implementation of `Nativo.fijarGravedadGlobal`: assigns the physics world's global gravity vector. |
| `jfloat nativoGravedadGlobalEje(JNIEnv *,jclass,int eje)` | Returns the component of the global gravity according to `eje` (0 = X, 2 = Z, other = Y). |
| `jfloat nativoGravedadGlobalX(JNIEnv * e,jclass c)` | JNI implementation of `Nativo.gravedadGlobalX`: returns the X component of the global gravity. |
| `jfloat nativoGravedadGlobalY(JNIEnv * e,jclass c)` | JNI implementation of `Nativo.gravedadGlobalY`: returns the Y component of the global gravity. |
| `jfloat nativoGravedadGlobalZ(JNIEnv * e,jclass c)` | JNI implementation of `Nativo.gravedadGlobalZ`: returns the Z component of the global gravity. |
| `jlong nativoCrearObjeto(JNIEnv * env,jclass,jstring nombre,jlong padre)` | JNI implementation of `Nativo.crearObjeto`: creates an object with the given name (or unnamed if it is null) as a child of `padre`; returns its handle, which enters the scene at the end of the frame. |
| `jboolean nativoDestruirObjeto(JNIEnv *,jclass,jlong o)` | JNI implementation of `Nativo.destruirObjeto`: marks the object to be deleted at the end of the frame; returns whether it was marked. |
| `jlong nativoClonarObjeto(JNIEnv *,jclass,jlong original,jlong padre)` | JNI implementation of `Nativo.clonarObjeto`: creates a deep copy of the object, with its components, as a child of `padre` (root if it is 0); returns its handle. |
| `jboolean nativoAgregarColliderEsfera(JNIEnv *,jclass,jlong o,jfloat radio)` | JNI implementation of `Nativo.agregarColliderEsfera`: adds a sphere collider with the given radius; returns `false` if the object already has a collider. |
| `jboolean nativoAgregarColliderCubo(JNIEnv *,jclass,jlong o,jfloat radio)` | JNI implementation of `Nativo.agregarColliderCubo`: adds a cube collider with the given half-side; returns `false` if the object already has a collider. |
| `jboolean nativoAgregarRigidBody(JNIEnv *,jclass,jlong o,jfloat masa)` | JNI implementation of `Nativo.agregarRigidBody`: adds a rigid body with the given mass; returns `false` if there is no collider or it already has a body. |
| `jlong nativoInstanciarPrefab(JNIEnv * env,jclass,jstring nombre,jlong padre)` | JNI implementation of `Nativo.instanciarPrefab`: instantiates the named prefab as a child of `padre`; returns the handle of the instance's root, or 0 if the name is null or does not exist. |
| `jobjectArray nativoListarPrefabs(JNIEnv * env,jclass)` | JNI implementation of `Nativo.listarPrefabs`: returns a Java array with the names of the available prefabs, or `null` if there is no list. |
| `jlong nativoInterfazDeObjeto(JNIEnv * env,jclass,jstring nombreObjeto)` | JNI implementation of `Nativo.interfazDeObjeto`: returns the handle of the interface (`InterfaceComponent`) of the named object, or 0 if it does not exist. |
| `jboolean nativoInterfazActiva(JNIEnv *,jclass,jlong interfaz)` | JNI implementation of `Nativo.interfazActiva`: returns whether the interface is active. |
| `void nativoInterfazEstablecerActiva(JNIEnv *,jclass,jlong interfaz,jboolean activa)` | JNI implementation of `Nativo.interfazEstablecerActiva`: enables or disables the interface. |
| `jboolean nativoInterfazEstablecerEstado(JNIEnv * env,jclass,jlong interfaz,jstring jsonEstado)` | JNI implementation of `Nativo.interfazEstablecerEstado`: replaces the interface's state tree with the given JSON object; returns `false` if the text is null or is not valid JSON. |
| `jboolean nativoInterfazEstablecerValor(JNIEnv * env,jclass,jlong interfaz,jstring clave,jstring valorJson)` | JNI implementation of `Nativo.interfazEstablecerValor`: sets the JSON literal `valorJson` at the JSON Pointer path `clave` of the interface's state; returns `false` if any argument is null or the operation fails. |
| `jstring nativoInterfazValor(JNIEnv * env,jclass,jlong interfaz,jstring rutaJson)` | JNI implementation of `Nativo.interfazValor`: returns as JSON text the value that the interface exposes at the given path, or `null` if it does not exist. |
| `jlong nativoInterfazNativaDeObjeto(JNIEnv * env,jclass,jstring nombreObjeto)` | JNI implementation of `Nativo.interfazNativaDeObjeto`: returns the handle of the `Canvas` of the named object or of the one containing it, or 0 if it does not exist. |
| `jboolean nativoInterfazNativaVisible(JNIEnv *,jclass,jlong interfaz)` | JNI implementation of `Nativo.interfazNativaVisible`: returns whether the `Canvas` is visible. |
| `void nativoInterfazNativaEstablecerVisible(JNIEnv *,jclass,jlong interfaz,jboolean visible)` | JNI implementation of `Nativo.interfazNativaEstablecerVisible`: shows or hides the `Canvas`. |
| `jboolean nativoInterfazNativaEstablecerTexto(JNIEnv * env,jclass,jlong interfaz,jstring idWidget,jstring texto)` | JNI implementation of `Nativo.interfazNativaEstablecerTexto`: changes the text of the element `idWidget` of the `Canvas`; returns `false` if any argument is null or the element does not exist. |
| `jboolean nativoInterfazNativaEstablecerVisibleWidget(JNIEnv * env,jclass,jlong interfaz,jstring idWidget,jboolean visible)` | JNI implementation of `Nativo.interfazNativaEstablecerVisibleWidget`: shows or hides the element `idWidget` of the `Canvas`; returns `false` if the id is null or the element does not exist. |
| `jboolean nativoInterfazNativaBotonPulsado(JNIEnv * env,jclass,jlong interfaz,jstring idWidget)` | JNI implementation of `Nativo.interfazNativaBotonPulsado`: returns whether the button `idWidget` of the `Canvas` was pressed in this frame. |
| `jboolean nativoInterfazNativaBotonSostiene(JNIEnv * env,jclass,jlong interfaz,jstring idWidget)` | JNI implementation of `Nativo.interfazNativaBotonSostiene`: returns whether the button `idWidget` of the `Canvas` is held down. |
| `jboolean nativoInterfazNativaBotonSobre(JNIEnv * env,jclass,jlong interfaz,jstring idWidget)` | JNI implementation of `Nativo.interfazNativaBotonSobre`: returns whether the pointer is over the button `idWidget` of the `Canvas`. |
| `jboolean nativoInterfazNativaEstablecerTamanoWidget(JNIEnv * env,jclass,jlong interfaz,jstring idWidget,jfloat w,jfloat h)` | JNI implementation of `Nativo.interfazNativaEstablecerTamanoWidget`: changes the width and height of the element `idWidget`; returns `false` if the id is null or the element does not exist. |
| `jboolean nativoInterfazNativaEstablecerColorWidget(JNIEnv * env,jclass,jlong interfaz,jstring idWidget,jfloat r,jfloat g,jfloat b,jfloat a)` | JNI implementation of `Nativo.interfazNativaEstablecerColorWidget`: changes the RGBA color of the element `idWidget`; returns `false` if the id is null or the element does not exist. |
| `jboolean nativoInterfazNativaEstablecerPosicionWidget(JNIEnv * env,jclass,jlong interfaz,jstring idWidget,jfloat x,jfloat y)` | changes the position of the element `idWidget`; returns `false` if the id is null or the element does not exist. |
| `jboolean nativoEmisorActivo(JNIEnv *,jclass,jlong o)` | JNI implementation of `Nativo.emisorActivo`: returns whether the object's particle emitter is active. |
| `jboolean nativoEmisorEstablecerActivo(JNIEnv *,jclass,jlong o,jboolean activo)` | JNI implementation of `Nativo.emisorEstablecerActivo`: enables or disables the particle emitter; returns `false` if the object has no emitter. |
| `jboolean nativoEmisorFijarTasa(JNIEnv *,jclass,jlong o,jint cantidadPorSegundo)` | JNI implementation of `Nativo.emisorFijarTasa`: assigns the number of particles emitted per second; returns `false` if the object has no emitter. |
| `jboolean nativoEmisorEmitirRafaga(JNIEnv *,jclass,jlong o,jint cantidad)` | JNI implementation of `Nativo.emisorEmitirRafaga`: immediately emits `cantidad` particles at the object's global position; returns `false` if it has no emitter. |
| `jboolean nativoAnimador2DFijarRango(JNIEnv *,jclass,jlong o,jint primerFrame,jint ultimoFrame,jfloat fps,jboolean bucle)` | JNI implementation of `Nativo.animador2DFijarRango`: assigns to the `Animador2D` the frame range, the frames per second and the loop; returns `false` if the object does not have the required component. |
| `jboolean nativoAnimador2DReproducir(JNIEnv *,jclass,jlong o,jboolean reproduciendo)` | JNI implementation of `Nativo.animador2DReproducir`: plays or pauses the `Animador2D`; returns `false` if the object does not have the required component. |
| `jboolean nativoAnimador2DReiniciar(JNIEnv *,jclass,jlong o)` | JNI implementation of `Nativo.animador2DReiniciar`: resets the `Animador2D` to the first frame; returns `false` if the object does not have the required component. |
| `jboolean nativoSpriteFijarTinte(JNIEnv *,jclass,jlong o,jfloat r,jfloat g,jfloat b,jfloat a)` | JNI implementation of `Nativo.spriteFijarTinte`: assigns the RGBA tint of the `SpriteRenderer`; returns `false` if the object does not have the required component. |
| `jboolean nativoSpriteFijarFlipX(JNIEnv *,jclass,jlong o,jboolean flip)` | JNI implementation of `Nativo.spriteFijarFlipX`: mirrors the `SpriteRenderer` horizontally; returns `false` if the object does not have the required component. |
| `jboolean nativoEstaActivo(JNIEnv *,jclass,jlong o)` | JNI implementation of `Nativo.estaActivo`: returns whether the object is active. |
| `void nativoFijarActivo(JNIEnv *,jclass,jlong o,jboolean activo)` | JNI implementation of `Nativo.fijarActivo`: activates or deactivates the object. |
| `jboolean nativoMaterialFijarDifuso(JNIEnv *,jclass,jlong o,jfloat r,jfloat g,jfloat b)` | JNI implementation of `Nativo.materialFijarDifuso`: assigns the diffuse color of the object's material; returns `false` if the object does not have the required component. |
| `jboolean nativoMaterialFijarEmision(JNIEnv *,jclass,jlong o,jfloat r,jfloat g,jfloat b)` | JNI implementation of `Nativo.materialFijarEmision`: assigns the emission color of the object's material; returns `false` if the object does not have the required component. |
| `jboolean nativoAnimadorClip(JNIEnv * env,jclass,jlong o,jstring rutaClip)` | JNI implementation of `Nativo.animadorClip`: assigns the `AnimadorTransform` clip at the given path; returns `false` if the path is null or the component is missing. |
| `jboolean nativoAnimadorReproducir(JNIEnv *,jclass,jlong o)` | JNI implementation of `Nativo.animadorReproducir`: plays the object's `AnimadorTransform`; returns `false` if the object does not have the required component. |
| `jboolean nativoAnimadorPausar(JNIEnv *,jclass,jlong o)` | JNI implementation of `Nativo.animadorPausar`: pauses the object's `AnimadorTransform`; returns `false` if the object does not have the required component. |
| `jboolean nativoAnimadorReiniciar(JNIEnv *,jclass,jlong o)` | JNI implementation of `Nativo.animadorReiniciar`: resets the object's `AnimadorTransform`; returns `false` if the object does not have the required component. |
| `jboolean nativoEsqueletoReproducirClip(JNIEnv * env,jclass,jlong o,jstring nombreClip,jfloat duracionBlend,jboolean bucle)` | JNI implementation of `Nativo.esqueletoReproducirClip`: plays the named clip on the `AnimadorEsqueletico` with the given blend duration and loop; returns `false` if the name is null or the component is missing. |
| `jboolean nativoEsqueletoFijarVelocidad(JNIEnv *,jclass,jlong o,jfloat velocidad)` | JNI implementation of `Nativo.esqueletoFijarVelocidad`: assigns the playback speed of the `AnimadorEsqueletico`; returns `false` if the object does not have the required component. |
| `jboolean nativoEsqueletoPausar(JNIEnv *,jclass,jlong o)` | JNI implementation of `Nativo.esqueletoPausar`: pauses the `AnimadorEsqueletico`; returns `false` if the object does not have the required component. |
| `jboolean nativoEsqueletoReanudar(JNIEnv *,jclass,jlong o)` | JNI implementation of `Nativo.esqueletoReanudar`: resumes the `AnimadorEsqueletico`; returns `false` if the object does not have the required component. |
| `jfloat nativoTerrenoObtenerAltura(JNIEnv *,jclass,jlong o,jfloat x,jfloat z)` | JNI implementation of `Nativo.terrenoObtenerAltura`: returns the height of the terrain surface at the world position (x, z), or 0 if the object has no `Terreno`. |
| `jfloat nativoTerrenoNormalX(JNIEnv *,jclass,jlong o,jfloat x,jfloat z)` | JNI implementation of `Nativo.terrenoNormalX`: returns the X component of the terrain normal at (x, z), or 0 if there is no data. |
| `jfloat nativoTerrenoNormalY(JNIEnv *,jclass,jlong o,jfloat x,jfloat z)` | JNI implementation of `Nativo.terrenoNormalY`: returns the Y component of the terrain normal at (x, z), or 1 if there is no data. |
| `jfloat nativoTerrenoNormalZ(JNIEnv *,jclass,jlong o,jfloat x,jfloat z)` | JNI implementation of `Nativo.terrenoNormalZ`: returns the Z component of the terrain normal at (x, z), or 0 if there is no data. |
| `jboolean nativoTerrenoEsHueco(JNIEnv *,jclass,jlong o,jfloat x,jfloat z)` | JNI implementation of `Nativo.terrenoEsHueco`: returns whether the world position (x, z) falls in a hole cell of the terrain. |
| `jint nativoTerrenoObtenerCapaDominante(JNIEnv *,jclass,jlong o,jfloat x,jfloat z)` | JNI implementation of `Nativo.terrenoObtenerCapaDominante`: returns the index of the terrain's dominant texture layer at (x, z), or -1 if there is no data. |
| `jboolean nativoSpriteFijarTextura(JNIEnv * env,jclass,jlong o,jstring ruta)` | JNI implementation of `Nativo.spriteFijarTextura`: changes the texture of the `SpriteRenderer` to the given path; returns `false` if the path is null or the component is missing. |
| `jlongArray nativoObjetosPorEtiqueta(JNIEnv * env,jclass,jstring etiqueta)` | JNI implementation of `Nativo.objetosPorEtiqueta`: returns a `long[]` array with the handles of all the objects with that tag (empty if there are none or it is null). |
| `jlongArray nativoObjetosPorNombre(JNIEnv * env,jclass,jstring nombre)` | JNI implementation of `Nativo.objetosPorNombre`: returns a `long[]` array with the handles of all the objects with that name (empty if there are none or it is null). |
| `jfloat nativoDistanciaEntreObjetos(JNIEnv *,jclass,jlong a,jlong b)` | JNI implementation of `Nativo.distanciaEntreObjetos`: returns the 3D Euclidean distance between the global positions of two objects. |
| `jstring nativoInterfazNativaListarWidgets(JNIEnv * env,jclass,jlong interfaz)` | JNI implementation of `Nativo.interfazNativaListarWidgets`: returns the names of the `Canvas` elements separated by line breaks (empty if there are none). |
| `jboolean nativoBotonMouseSostiene(JNIEnv *,jclass,jint boton)` | JNI implementation of `Nativo.botonMouseSostiene`: returns whether the mouse button (0 left, 1 right, 2 middle) is held down. |
| `jboolean nativoBotonMousePresionado(JNIEnv *,jclass,jint boton)` | JNI implementation of `Nativo.botonMousePresionado`: returns whether the mouse button was pressed in this frame. |
| `jboolean nativoBotonMouseSoltado(JNIEnv *,jclass,jint boton)` | JNI implementation of `Nativo.botonMouseSoltado`: returns whether the mouse button was released in this frame. |
| `void nativoFijarCursorBloqueado(JNIEnv *,jclass,jboolean bloqueado)` | JNI implementation of `Nativo.fijarCursorBloqueado`: locks or hides the cursor for first-person control, or releases it. |
| `jboolean nativoCursorBloqueado(JNIEnv *,jclass)` | JNI implementation of `Nativo.cursorBloqueado`: returns whether the cursor is locked. |
| `jboolean nativoFijarCamaraActiva(JNIEnv *,jclass,jlong objetoCamara)` | JNI implementation of `Nativo.fijarCamaraActiva`: changes the scene's active camera to the given object with `CameraComponent`; returns whether it succeeded. |
| `jboolean nativoAccionActiva(JNIEnv * env,jclass,jstring nombre)` | JNI implementation of `Nativo.accionActiva`: returns whether the named input action is active; `false` if the name is null. |
| `jboolean nativoAccionPresionada(JNIEnv * env,jclass,jstring nombre)` | JNI implementation of `Nativo.accionPresionada`: returns whether the named input action was triggered in this frame. |
| `jboolean nativoAccionSoltada(JNIEnv * env,jclass,jstring nombre)` | JNI implementation of `Nativo.accionSoltada`: returns whether the named input action was released in this frame. |
| `jfloat nativoAccionValor(JNIEnv * env,jclass,jstring nombre)` | JNI implementation of `Nativo.accionValor`: returns the analog value of the named input action, or 0 if the name is null. |
| `jfloatArray nativoAccionEje2D(JNIEnv * env,jclass,jstring nombre)` | JNI implementation of `Nativo.accionEje2D`: returns a `float[2]` array with the X and Y values of the named action's 2D axis (0, 0 if the name is null). |
| `jboolean nativoAccionDefinir(JNIEnv * env,jclass,jstring nombre,jint tipo)` | JNI implementation of `Nativo.accionDefinir`: defines the named input action with the given type (0 digital, 1 1D axis, 2 2D axis); returns `false` if the name is null or the operation fails. |
| `jboolean nativoAccionAgregarBinding(JNIEnv * env,jclass,jstring nombre,jstring dispositivo,jstring codigo,jfloat escala,jint componente)` | JNI implementation of `Nativo.accionAgregarBinding`: adds to the action a binding with device, code, scale and component; returns `false` if the name or the code is null or the operation fails. |
| `jboolean nativoAccionReemplazarBindings(JNIEnv * env,jclass,jstring nombre,jstring dispositivo,jstring codigo)` | JNI implementation of `Nativo.accionReemplazarBindings`: replaces the action's bindings with one with the given device and code; returns `false` if the name or the code is null or the operation fails. |
| `jstring nativoAccionUltimaTeclaPresionada(JNIEnv * env,jclass)` | JNI implementation of `Nativo.accionUltimaTeclaPresionada`: returns the name of the last key or button pressed in the frame, or an empty string. |
| `jstring nativoAccionListarJson(JNIEnv * env,jclass)` | JNI implementation of `Nativo.accionListarJson`: returns the current input action map as JSON (`{}` if there is none). |
| `jboolean nativoAccionGuardarPerfil(JNIEnv * env,jclass,jstring rutaOpcional)` | JNI implementation of `Nativo.accionGuardarPerfil`: saves the player's custom bindings to disk at the given path or, if it is null or empty, at the default profile path; returns whether it was saved. |
| `jboolean nativoAccionRestablecer(JNIEnv *,jclass)` | JNI implementation of `Nativo.accionRestablecer`: restores the bindings to the project's default values; returns whether it succeeded. |
| `jlong nativoInterfazGraficaDeObjeto(JNIEnv * env,jclass,jstring nombreObjeto)` | JNI implementation of `Nativo.interfazGraficaDeObjeto`: returns the handle of the `InterfazGrafica` component of the named object, or 0. |
| `jboolean nativoInterfazCapaActiva(JNIEnv * env,jclass,jlong ig,jstring idCapa)` | JNI implementation of `Nativo.interfazCapaActiva`: returns whether the layer `idCapa` of the `InterfazGrafica` is active; `false` if the id is null. |
| `jboolean nativoInterfazCapaEstablecerActiva(JNIEnv * env,jclass,jlong ig,jstring idCapa,jboolean activa)` | JNI implementation of `Nativo.interfazCapaEstablecerActiva`: enables or disables the layer `idCapa` of the `InterfazGrafica`; returns `false` if the id is null or the layer does not exist. |
| `jboolean nativoInterfazEstadoFijar(JNIEnv * env,jclass,jlong ig,jstring clave,jstring valorJson)` | JNI implementation of `Nativo.interfazEstadoFijar`: sets the JSON literal `valorJson` at the key `clave` of the `InterfazGrafica` state; returns `false` if any argument is null or the operation fails. |
| `jstring nativoInterfazEstadoLeer(JNIEnv * env,jclass,jlong ig,jstring clave)` | JNI implementation of `Nativo.interfazEstadoLeer`: returns as JSON text the value of the key in the `InterfazGrafica` state, or an empty string. |
| `jboolean nativoInterfazCapaBotonPulsado(JNIEnv * env,jclass,jlong ig,jstring idCapa,jstring idWidget)` | JNI implementation of `Nativo.interfazCapaBotonPulsado`: returns whether the button `idWidget` of the layer `idCapa` was pressed in this frame. |
| `jboolean nativoInterfazCapaBotonSostiene(JNIEnv * env,jclass,jlong ig,jstring idCapa,jstring idWidget)` | JNI implementation of `Nativo.interfazCapaBotonSostiene`: returns whether the button `idWidget` of the layer `idCapa` is held down. |
| `jboolean nativoInterfazCapaBotonSobre(JNIEnv * env,jclass,jlong ig,jstring idCapa,jstring idWidget)` | JNI implementation of `Nativo.interfazCapaBotonSobre`: returns whether the pointer is over the button `idWidget` of the layer `idCapa`. |
| `jboolean nativoCargarEscena(JNIEnv * env,jclass,jstring nombre)` | JNI implementation of `Nativo.cargarEscena`: requests switching to the scene with that name or id at the end of the frame; returns `false` if it is null or does not exist. |
| `jstring nativoEscenaActual(JNIEnv * env,jclass)` | JNI implementation of `Nativo.escenaActual`: returns the name of the open scene, or an empty string. |
| `jint nativoCantidadEscenas(JNIEnv *,jclass)` | JNI implementation of `Nativo.cantidadEscenas`: returns the number of scenes in the project. |
| `jstring nativoNombreEscena(JNIEnv * env,jclass,jint indice)` | JNI implementation of `Nativo.nombreEscena`: returns the name of the scene at the given position, or an empty string if it is out of range. |
| `jfloat nativoLuzAmbiente(JNIEnv *,jclass,jint canal)` | JNI implementation of `Nativo.luzAmbiente`: returns the channel (0 R, 1 G, 2 B) of the ambient light color. |
| `void nativoFijarLuzAmbiente(JNIEnv *,jclass,jfloat r,jfloat g,jfloat b)` | JNI implementation of `Nativo.fijarLuzAmbiente`: assigns the scene's ambient light color. |
| `jboolean nativoNieblaActiva(JNIEnv *,jclass)` | JNI implementation of `Nativo.nieblaActiva`: returns whether the fog is active. |
| `void nativoFijarNieblaActiva(JNIEnv *,jclass,jboolean activa)` | JNI implementation of `Nativo.fijarNieblaActiva`: enables or disables the fog. |
| `jfloat nativoColorNiebla(JNIEnv *,jclass,jint canal)` | JNI implementation of `Nativo.colorNiebla`: returns the channel (0 R, 1 G, 2 B) of the fog color. |
| `void nativoFijarColorNiebla(JNIEnv *,jclass,jfloat r,jfloat g,jfloat b)` | JNI implementation of `Nativo.fijarColorNiebla`: assigns the fog color. |
| `jfloat nativoNieblaInicio(JNIEnv *,jclass)` | JNI implementation of `Nativo.nieblaInicio`: returns the distance from the camera at which the fog starts. |
| `jfloat nativoNieblaFin(JNIEnv *,jclass)` | JNI implementation of `Nativo.nieblaFin`: returns the distance from the camera at which the fog covers the scene completely. |
| `void nativoFijarDistanciaNiebla(JNIEnv *,jclass,jfloat inicio,jfloat fin)` | JNI implementation of `Nativo.fijarDistanciaNiebla`: assigns the fog's start and end distances. |
| `jint nativoTareaEnSegundoPlano(JNIEnv *,jclass,jobject trabajo,jobject alTerminar)` | JNI implementation of `Nativo.tareaEnSegundoPlano`: queues the `Runnable` `trabajo` on a background thread and, if given, `alTerminar` on the main thread when it finishes; the Java references are retained until the task ends. Returns the task id, or 0 if `trabajo` is null. |
| `jint nativoTareaEnHiloPrincipal(JNIEnv *,jclass,jobject funcion)` | JNI implementation of `Nativo.tareaEnHiloPrincipal`: queues the `Runnable` to run on the main thread; returns the task id, or 0 if it is null. |
| `jint nativoTareaDespues(JNIEnv *,jclass,jfloat segundos,jobject funcion)` | JNI implementation of `Nativo.tareaDespues`: schedules the `Runnable` to run on the main thread after `segundos`; returns the task id, or 0 if it is null. |
| `jboolean nativoTareaCancelar(JNIEnv *,jclass,jint id)` | JNI implementation of `Nativo.tareaCancelar`: cancels the task with that id; returns whether it existed. |
| `jboolean nativoTareaCancelada(JNIEnv *,jclass)` | JNI implementation of `Nativo.tareaCancelada`: returns whether the task running on the current thread was cancelled. |
| `jboolean nativoEsHiloPrincipal(JNIEnv *,jclass)` | JNI implementation of `Nativo.esHiloPrincipal`: returns whether the current thread is the main one (or `true` if the main thread has not been registered yet). |
| `jboolean nativoRedIniciarServidor(JNIEnv *,jclass,jint puerto,jint maxJugadores,jstring clave,jint idJuego,jstring ipEscucha,jboolean jugadorLocal)` | JNI implementation of `Nativo.redIniciarServidor`: starts a network server with port, maximum players, password, game id, listening IP and optional local player; returns `false` if there are no services or it fails. |
| `jboolean nativoRedConectar(JNIEnv *,jclass,jstring direccion,jint puerto,jstring clave,jstring datosEntrada,jint idJuego)` | JNI implementation of `Nativo.redConectar`: starts the connection to a server with address, port, password, join data and game id; the result arrives through notices. Returns `false` if the address is null or it could not start. |
| `void nativoRedDesconectar(JNIEnv *,jclass)` | JNI implementation of `Nativo.redDesconectar`: closes the network connection or server. |
| `jboolean nativoRedExpulsar(JNIEnv *,jclass,jint jugador)` | JNI implementation of `Nativo.redExpulsar`: kicks the given player (only on the server); returns whether it succeeded. |
| `jint nativoRedEstado(JNIEnv *,jclass)` | JNI implementation of `Nativo.redEstado`: returns the network state: 0 disconnected, 1 server, 2 connecting, 3 connected. |
| `jint nativoRedMiId(JNIEnv *,jclass)` | JNI implementation of `Nativo.redMiId`: returns the own player id (0 server, 1 to 16 client), or -1 if disconnected. |
| `jintArray nativoRedJugadores(JNIEnv *,jclass)` | JNI implementation of `Nativo.redJugadores`: returns an `int[]` array with the ids of the connected players. |
| `jfloat nativoRedPing(JNIEnv *,jclass,jint jugador)` | JNI implementation of `Nativo.redPing`: returns the round-trip time in milliseconds with the player, or -1 if it is not known. |
| `jfloat nativoRedPerdida(JNIEnv *,jclass,jint jugador)` | JNI implementation of `Nativo.redPerdida`: returns the fraction of packets lost with the player (0 to 1). |
| `jint nativoRedUltimoMotivo(JNIEnv *,jclass)` | JNI implementation of `Nativo.redUltimoMotivo`: returns the reason code of the last disconnection or failure (0 none). |
| `jboolean nativoRedEnviar(JNIEnv *,jclass,jint destino,jstring tipo,jbyteArray datos,jint canal)` | JNI implementation of `Nativo.redEnviar`: sends to the destination a message of the given type with the bytes of `datos` over the given channel (0 unreliable, 1 reliable, 2 ordered); returns `false` if the type is null or it fails. |
| `jint nativoRedSuscribir(JNIEnv *,jclass,jint aviso,jstring tipo,jobject oyente)` | JNI implementation of `Nativo.redSuscribir`: registers the Java listener for the given network notice and message type, retaining it with a global reference until it is unsubscribed; returns the subscription id, or 0 if it fails. |
| `jboolean nativoRedDesuscribir(JNIEnv *,jclass,jint id)` | JNI implementation of `Nativo.redDesuscribir`: cancels the network subscription with that id; returns whether it existed. |
| `jboolean nativoCargarEscenaIndice(JNIEnv *,jclass,jint indice)` | JNI implementation of `Nativo.cargarEscenaIndice`: requests switching to the scene at the given position in the project's list; returns `false` if it does not exist or there was already a request in the frame. |
| `jboolean nativoRecargarEscena(JNIEnv *,jclass)` | JNI implementation of `Nativo.recargarEscena`: reloads the open scene from the beginning; returns whether it could be requested. |
| `jstring nativoEscenaActualId(JNIEnv *,jclass)` | JNI implementation of `Nativo.escenaActualId`: returns the id of the open scene, or an empty string. |
| `jint nativoEscenaActualIndice(JNIEnv *,jclass)` | JNI implementation of `Nativo.escenaActualIndice`: returns the position of the open scene in the project's list, or -1. |
| `jboolean nativoExisteEscena(JNIEnv *,jclass,jstring nombreOId)` | JNI implementation of `Nativo.existeEscena`: returns whether a scene with that name or id exists. |
| `jint nativoEscenaSuscribir(JNIEnv *,jclass,jint aviso,jobject oyente)` | JNI implementation of `Nativo.escenaSuscribir`: registers the Java listener for the given scene change notice, retaining it with a global reference; returns the subscription id, or 0 if it fails. |
| `jboolean nativoEscenaDesuscribir(JNIEnv *,jclass,jint id)` | JNI implementation of `Nativo.escenaDesuscribir`: cancels the scene subscription with that id; returns whether it existed. |
| `jboolean nativoRedCambiarEscenaParaTodos(JNIEnv *,jclass,jstring nombre)` | JNI implementation of `Nativo.redCambiarEscenaParaTodos`: from the server, changes the scene of all players; returns `false` if it is not the server, the scene does not exist or there is a change in progress. |
| `jboolean nativoPartidaFijarNumero(JNIEnv *,jclass,jstring clave,jdouble valor)` | JNI implementation of `Nativo.partidaFijarNumero`: stores a number in the match data under the key; returns `false` if the key is null or it fails. |
| `jboolean nativoPartidaFijarTexto(JNIEnv *,jclass,jstring clave,jstring valor)` | JNI implementation of `Nativo.partidaFijarTexto`: stores a text in the match data under the key; returns `false` if any argument is null or it fails. |
| `jboolean nativoPartidaFijarLogico(JNIEnv *,jclass,jstring clave,jboolean valor)` | JNI implementation of `Nativo.partidaFijarLogico`: stores a boolean value in the match data under the key; returns `false` if the key is null or it fails. |
| `jboolean nativoPartidaFijarJson(JNIEnv *,jclass,jstring clave,jstring json)` | JNI implementation of `Nativo.partidaFijarJson`: stores a JSON value (list or object) in the match data under the key; returns `false` if any argument is null or the JSON is not valid. |
| `jint nativoPartidaTipo(JNIEnv *,jclass,jstring clave)` | JNI implementation of `Nativo.partidaTipo`: returns the type of the match datum: 0 does not exist, 1 number, 2 text, 3 boolean, 4 JSON. |
| `jdouble nativoPartidaNumero(JNIEnv *,jclass,jstring clave,jdouble porDefecto)` | JNI implementation of `Nativo.partidaNumero`: returns the number stored under the key, or `porDefecto` if it does not exist or is of another type. |
| `jstring nativoPartidaTexto(JNIEnv *,jclass,jstring clave)` | JNI implementation of `Nativo.partidaTexto`: returns the text stored under the key, or `null` if it does not exist or is of another type. |
| `jboolean nativoPartidaLogico(JNIEnv *,jclass,jstring clave,jboolean porDefecto)` | JNI implementation of `Nativo.partidaLogico`: returns the boolean value stored under the key, or `porDefecto` if it does not exist or is of another type. |
| `jstring nativoPartidaJson(JNIEnv *,jclass,jstring clave)` | JNI implementation of `Nativo.partidaJson`: returns as text the JSON stored under the key, or `null` if it does not exist or is of another type. |
| `jboolean nativoPartidaBorrar(JNIEnv *,jclass,jstring clave)` | JNI implementation of `Nativo.partidaBorrar`: deletes the key from the match data; returns whether it existed. |
| `void nativoPartidaLimpiar(JNIEnv *,jclass)` | JNI implementation of `Nativo.partidaLimpiar`: deletes all the match data. |
| `jint nativoPartidaCantidad(JNIEnv *,jclass)` | JNI implementation of `Nativo.partidaCantidad`: returns the number of keys in the match data. |
| `jstring nativoPartidaClave(JNIEnv *,jclass,jint indice)` | JNI implementation of `Nativo.partidaClave`: returns the key at the given position in alphabetical order, or `null` if it is out of range. |
| `jboolean nativoPartidaGuardar(JNIEnv *,jclass,jstring ruta)` | JNI implementation of `Nativo.partidaGuardar`: writes all the match data to a JSON file relative to the game's working folder; returns whether it was saved. |
| `jboolean nativoPartidaCargar(JNIEnv *,jclass,jstring ruta)` | JNI implementation of `Nativo.partidaCargar`: replaces the match data with that of the given JSON file; if it fails it changes nothing and returns `false`. |
| `jboolean nativoLlevarObjetoAEscena(JNIEnv *,jclass,jlong objeto)` | JNI implementation of `Nativo.llevarObjetoAEscena`: marks the object and its children to be moved to the destination scene on the next scene change; returns `false` if the handle is 0 or the services table does not offer the function. |
| `jboolean nativoMantenerObjetoEntreEscenas(JNIEnv *,jclass,jlong objeto,jboolean mantener)` | JNI implementation of `Nativo.mantenerObjetoEntreEscenas`: marks or unmarks the object as persistent across scene changes; returns `false` if the handle is 0 or the services table does not offer the function. |
| `jboolean nativoEsObjetoPersistente(JNIEnv *,jclass,jlong objeto)` | JNI implementation of `Nativo.esObjetoPersistente`: returns whether the object is marked as persistent across scenes. |
| `jlong nativoEventoSuscribir(JNIEnv * env,jclass,jstring nombreEvento,jlong filtroObjeto,jstring etiquetaA,jstring etiquetaB,jstring claveUnica,jobject oyente)` | JNI implementation of `Nativo.eventoSuscribir`: registers the Java listener for the named event with optional filters by object, two tags and unique key, retaining it with a global reference; returns the subscription id, or 0 if the name or the listener is null or it fails. |
| `jboolean nativoEventoDesuscribir(JNIEnv *,jclass,jlong id)` | JNI implementation of `Nativo.eventoDesuscribir`: cancels the event subscription with that id; returns whether it existed. |
| `jboolean nativoEventoPublicar(JNIEnv * env,jclass,jstring nombre,jstring datos,jlong emisor)` | JNI implementation of `Nativo.eventoPublicar`: publishes the named event with its data text and the emitting object; returns `false` if the name is null or it fails. |
| `jboolean nativoEventoEsDelMotor(JNIEnv * env,jclass,jstring nombre)` | JNI implementation of `Nativo.eventoEsDelMotor`: returns whether the name corresponds to one of the engine's own events. |
| `jint nativoEventoCantidadSuscriptores(JNIEnv * env,jclass,jstring nombre)` | JNI implementation of `Nativo.eventoCantidadSuscriptores`: returns the number of subscribers of the named event. |
| `jboolean nativoObjetoValido(JNIEnv *,jclass,jlong objeto)` | JNI implementation of `Nativo.objetoValido`: returns whether the handle corresponds to a live object in the current scene. |
| `jboolean nativoReproducirMusicaBucle(JNIEnv * env,jclass,jstring ruta,jfloat volumen,jfloat fundido,jboolean bucle)` | JNI implementation of `Nativo.reproducirMusicaBucle`: plays the track with volume, fade and loop; returns `false` if any required argument is null or the services table does not offer the function. |
| `jstring nativoMusicaActual(JNIEnv * env,jclass)` | JNI implementation of `Nativo.musicaActual`: returns the path of the current music track, or an empty string. |
| `jboolean nativoMusicaSonando(JNIEnv *,jclass)` | JNI implementation of `Nativo.musicaSonando`: returns whether music is playing. |
| `jboolean nativoFijarEfectoPantalla(JNIEnv *,jclass,jstring,jfloat,jfloat)` | JNI implementation of `Nativo.fijarEfectoPantalla`: turns on, fades or turns off the screen effect (path of a project fragment shader) up to the given intensity in `segundos`; returns `false` if any required argument is null or the services table does not offer the function. |
| `jfloat nativoEfectoPantalla(JNIEnv *,jclass,jstring)` | JNI implementation of `Nativo.efectoPantalla`: returns the current intensity of the screen effect (0 if it is off or not available). |
| `jfloat nativoRaycastCapas(JNIEnv *,jclass,jfloat,jfloat,jfloat,jfloat,jfloat,jfloat,jfloat,jint)` | JNI implementation of `Nativo.raycastCapas`: casts a ray from the origin in the given direction and range against the bodies of the layers in `mascara`; returns the distance to the hit, or -1 if it hits nothing or the function is not available. |
| `jint nativoMascaraDeCapa(JNIEnv *,jclass,jstring)` | JNI implementation of `Nativo.mascaraDeCapa`: returns the mask bit of the named physics layer, or 0 if it does not exist. |
| `jboolean nativoCuerpoDormido(JNIEnv *,jclass,jlong)` | JNI implementation of `Nativo.cuerpoDormido`: returns whether the object's rigid body is asleep. |
| `jboolean nativoDespertarCuerpo(JNIEnv *,jclass,jlong)` | JNI implementation of `Nativo.despertarCuerpo`: wakes up the object's rigid body; returns `false` if any required argument is null or the services table does not offer the function. |
| `jstring nativoCalidadPerfil(JNIEnv *,jclass)` | JNI implementation of `Nativo.calidadPerfil`: returns the current quality profile (`bajo`, `medio`, `alto` or `personalizado`). |
| `jboolean nativoCalidadFijarPerfil(JNIEnv *,jclass,jstring)` | JNI implementation of `Nativo.calidadFijarPerfil`: applies a quality profile during the match, without saving it to the project; returns `false` if any required argument is null or the services table does not offer the function. |
| `jboolean nativoFijarParametroEfectoPantalla(JNIEnv *,jclass,jstring,jint,jfloat)` | JNI implementation of `Nativo.fijarParametroEfectoPantalla`: assigns one of the four parameters (index 0 to 3) of the screen effect; returns `false` if any required argument is null or the services table does not offer the function. |
| `void nativoQuitarEfectosPantalla(JNIEnv *,jclass)` | JNI implementation of `Nativo.quitarEfectosPantalla`: turns off all screen effects. |
| `jlong nativoObjetoActivoPorNombre(JNIEnv * env,jclass,jstring nombre)` | JNI implementation of `Nativo.objetoActivoPorNombre`: returns the handle of the first active object with that name, or 0. |
| `jboolean nativoMantenerObjetoUnicoEntreEscenas(JNIEnv * env,jclass,jlong objeto,jstring clave)` | JNI implementation of `Nativo.mantenerObjetoUnicoEntreEscenas`: keeps the object across scenes as a unique instance identified by `clave`; returns `false` if any required argument is null or the services table does not offer the function. |
| `jstring nativoDirectorioGuardado(JNIEnv * env,jclass)` | JNI implementation of `Nativo.directorioGuardado`: returns the user's save folder, or an empty string. |
| `jboolean nativoPartidaGuardarEnUsuario(JNIEnv * env,jclass,jstring nombreArchivoRelativo)` | JNI implementation of `Nativo.partidaGuardarEnUsuario`: saves the match data to a file relative to the user's save folder; returns `false` if any required argument is null or the services table does not offer the function. |
| `jboolean nativoPartidaCargarDeUsuario(JNIEnv * env,jclass,jstring nombreArchivoRelativo)` | JNI implementation of `Nativo.partidaCargarDeUsuario`: loads the match data from a file in the user's save folder; returns `false` if any required argument is null or the services table does not offer the function. |
| `jint nativoPartidaGuardarEnUsuarioAsincrono(JNIEnv * env,jclass,jstring nombreArchivoRelativo,jobject alTerminar)` | JNI implementation of `Nativo.partidaGuardarEnUsuarioAsincrono`: saves the match data to the user's folder in the background and, if given, invokes the Java listener when finished; returns the operation id, or 0 if it could not start. |
| `jboolean nativoInterfazNativaAlgunBotonSostenido(JNIEnv *,jclass,jlong interfaz)` | JNI implementation of `Nativo.interfazNativaAlgunBotonSostenido`: returns whether any button of the `Canvas` is held down. |
| `jboolean nativoInterfazCapaAlgunBotonSostenido(JNIEnv * env,jclass,jlong ig,jstring idCapa)` | JNI implementation of `Nativo.interfazCapaAlgunBotonSostenido`: returns whether any button of the layer `idCapa` of the `InterfazGrafica` is held down. |
| `jboolean nativoMantenerObjetoUnicoEntreEscenasOpciones(JNIEnv * env,jclass,jlong objeto,jstring clave,jboolean reemplazarCopiasPorNombre)` | JNI implementation of `Nativo.mantenerObjetoUnicoEntreEscenasOpciones`: same as `mantenerObjetoUnicoEntreEscenas`, with the option of replacing copies with the same name; without support for that option in the services table, it only works with `false`. |
| `jboolean nativoPartidaGuardarEnUsuarioPorPrefijo(JNIEnv * env,jclass,jstring nombreArchivoRelativo,jstring prefijo)` | JNI implementation of `Nativo.partidaGuardarEnUsuarioPorPrefijo`: saves to the user's folder only the match data whose keys start with `prefijo`; returns `false` if any required argument is null or the services table does not offer the function. |
| `jint nativoPartidaGuardarEnUsuarioPorPrefijoAsincrono(JNIEnv * env,jclass,jstring nombreArchivoRelativo,jstring prefijo,jobject alTerminar)` | JNI implementation of `Nativo.partidaGuardarEnUsuarioPorPrefijoAsincrono`: like `partidaGuardarEnUsuarioPorPrefijo`, in the background and with an optional Java listener when finished; returns the operation id, or 0 if it could not start. |
| `jboolean nativoPartidaCargarDeUsuarioOpciones(JNIEnv * env,jclass,jstring nombreArchivoRelativo,jboolean mezclar)` | JNI implementation of `Nativo.partidaCargarDeUsuarioOpciones`: loads the match data from the user's folder, replacing it or, with `mezclar`, combining it with the current data; returns `false` if any required argument is null or the services table does not offer the function. |
| `jlong nativoPartidaSuscribirCambio(JNIEnv * env,jclass,jstring claveOPrefijo,jboolean esPrefijo,jobject oyente)` | JNI implementation of `Nativo.partidaSuscribirCambio`: registers a Java listener that is invoked when the given key or any key with that prefix changes; returns the subscription id, or 0 if it fails. |
| `jboolean nativoPartidaDesuscribirCambio(JNIEnv *,jclass,jlong id)` | JNI implementation of `Nativo.partidaDesuscribirCambio`: cancels the subscription to match data changes; returns `false` if the id is not positive or did not exist. |
| `bool registrarNativos(const std::string & clasesDir,std::string & error)` | Registers with `RegisterNatives` all native functions of the Java class `Nativo`. Returns `false` with the message in `error` if the class is not on the classpath or registration fails. |
| `bool asegurarSdkJavaCompilado(std::string & clasesDirOut,std::string & sdkDirOut,std::string & error)` | Writes the embedded Java SDK sources to the cache of the current runtime version (emptying the classes if the version changed) and compiles them with `javac` if any class is missing. Returns the classes and sources folders; returns `false` with the message in `error` if there is no `javac` or the compilation fails. |
| `bool cargarClaseJvmEnComportamiento(const std::string & clasesDir,const std::string & nombreClase,const std::string & fuente,const std::string & mtimeFuente,const char * lenguaje,bool incluirPrivadosKotlin,ComportamientoCargado & salida,std::string & error)` | Starts the JVM if needed, registers the natives, loads the class with its own loader (cached by folder, class and source date), resolves its callbacks, instantiates it and reflects its serializable fields into `salida`. Returns `false` with the message in `error` if any step fails or the mandatory methods are missing. |

### [`Behaviour/Backends/BackendJavaNativosEscenas.cpp`](../../FunshiEngineGL/src/Behaviour/Backends/BackendJavaNativosEscenas.cpp)

#### Free and internal functions

| Function | Description |
|---|---|
| `const MotorScript::ScriptServices * srv()` | Returns the script services table if it offers at least version 22, or `nullptr`. |
| `JNIEnv * envPrincipal()` | Returns the current thread's `JNIEnv` if it is already attached to the JVM, or `nullptr`. |
| `std::u16string aUtf16(const char * s)` | Converts a UTF-8 string to UTF-16, replacing invalid sequences with U+FFFD. |
| `jstring nuevaCadena(JNIEnv * env,const char * s)` | Creates a Java string from UTF-8 text converted to UTF-16, supporting characters outside the basic plane. |
| `std::string leerTexto(JNIEnv * env,jstring s)` | Returns the content of the Java string as UTF-8, combining surrogate pairs and replacing unpaired ones with U+FFFD; returns empty if `env` or `s` are null. |
| `jstring textoONulo(JNIEnv * env,const char * s)` | Returns a Java string with `s`, or `null` if `s` is null. |
| `void llamarOyenteEscena(void * datos,const MotorScript::AvisoEscenaScript * a)` | Invokes `aviso(String, String)` on the Java listener with the scene and the other scene of the notice; if the listener throws an exception it describes it in `std::cerr` and clears it. |
| `void soltarOyenteEscena(void * datos)` | Releases the JNI global reference of the scene listener. |
| `jboolean jb(bool v)` | Converts a `bool` into `JNI_TRUE` or `JNI_FALSE`. |
| `void llamarAlGuardarJava(void * datos,bool ok)` | Invokes `listo(boolean)` on the Java callback with the save's result; if it throws an exception it describes it in `std::cerr` and clears it. |
| `void soltarAlGuardarJava(void * datos)` | Releases the JNI global reference of the Java save or data-change callback. |
| `void llamarAlCambiarDatoJava(void * datos,const char * clave)` | Invokes `cambio(String)` on the Java listener with the match data key that changed; if it throws an exception it describes it in `std::cerr` and clears it. |

### [`Behaviour/Backends/BackendJavaNativosEventos.cpp`](../../FunshiEngineGL/src/Behaviour/Backends/BackendJavaNativosEventos.cpp)

#### Free and internal functions

| Function | Description |
|---|---|
| `const MotorScript::ScriptServices * srv()` | Returns the engine's `ScriptServices` table if it exists and its version is 24 or higher; otherwise, `nullptr`. |
| `JNIEnv * envPrincipal()` | Returns the current thread's `JNIEnv` if the JVM has been created and the thread is attached to it; otherwise, returns `nullptr`. |
| `std::u16string aUtf16(const char * s)` | Converts a null-terminated UTF-8 string to UTF-16, with surrogate pairs for code points outside the basic plane; invalid sequences are replaced with U+FFFD. With `nullptr` it returns an empty string. |
| `jstring nuevaCadena(JNIEnv * env,const char * s)` | Creates a Java `jstring` from a UTF-8 string, first converting it to UTF-16 with `aUtf16`. |
| `std::string leerTexto(JNIEnv * env,jstring s)` | Converts a Java `jstring` (UTF-16) to a UTF-8 `std::string`, joining surrogate pairs and replacing lone surrogates with U+FFFD. Returns an empty string if `env` or `s` is null. |
| `jlong aHandle(const void * ptr)` | Converts an engine pointer into the `long` handle that Java receives. |
| `void llamarOyenteEvento(void * datos,const MotorScript::EventoScriptC * ev)` | Invokes `aviso` on the Java listener with all the event data: name, source, data, emitter and, for collisions, objects, colliders, IDs, names, tags, point, normal, impulse and whether it is a sensor. Uses a JNI local frame and describes and clears any exception. |
| `void soltarOyenteEvento(void * datos)` | Releases the JNI global reference of the event listener. |
| `jboolean jb(bool v)` | Converts a C++ `bool` to `jboolean` (`JNI_TRUE` or `JNI_FALSE`). |

### [`Behaviour/Backends/BackendJavaNativosRed.cpp`](../../FunshiEngineGL/src/Behaviour/Backends/BackendJavaNativosRed.cpp)

#### Free and internal functions

| Function | Description |
|---|---|
| `const MotorScript::ScriptServices * srv()` | Returns the engine's `ScriptServices` table if it exists and its version is 21 or higher; otherwise, `nullptr`. |
| `JNIEnv * envPrincipal()` | Returns the current thread's `JNIEnv` if the JVM has been created and the thread is attached to it; otherwise, returns `nullptr`. |
| `std::string cadena(JNIEnv * env,jstring s)` | Returns the UTF-8 contents of the Java string, or empty if it is null. |
| `void llamarOyente(void * datos,MotorScript::AvisoRedScript * a)` | Invokes `aviso(int, int, byte[], String)` on the Java listener with the player, the reason, the message bytes (only in message notices) and the text; in the join request notice it stores in the notice whether the listener accepts it. Describes and clears any exception. |
| `void soltarOyente(void * datos)` | Releases the JNI global reference of the network listener. |

### [`Behaviour/Backends/BackendJavaNativosTareas.cpp`](../../FunshiEngineGL/src/Behaviour/Backends/BackendJavaNativosTareas.cpp)

#### `struct (anonymous)::RunnablesTarea`

Pair of JNI global references to the `Runnable` objects of a task: the main work and the one that runs on completion.

#### Free and internal functions

| Function | Description |
|---|---|
| `JNIEnv * envDeEsteHilo()` | Returns the current thread's `JNIEnv`, attaching it to the JVM as a daemon thread if it was not attached; returns `nullptr` if there is no JVM or it fails. |
| `void correr(jobject runnable)` | Invokes `run()` of the Java `Runnable` on the current thread; if it throws an exception, describes it on `std::cerr` and clears it. |
| `std::shared_ptr<RunnablesTarea> guardar(JNIEnv * env,jobject a,jobject b)` | Creates a shared `RunnablesTarea` with global references to the non-null `Runnable` objects. |
| `TareasScript::Funcion liberador(std::shared_ptr<RunnablesTarea> r)` | Returns a function that releases the global references of the `RunnablesTarea` from the thread on which it runs. |

### [`Behaviour/Backends/BackendKotlin.h`](../../FunshiEngineGL/src/Behaviour/Backends/BackendKotlin.h)

#### `class BackendKotlin`

Kotlin script backend: compiles the `.kt` with `kotlinc` against the embedded Java SDK and Kotlin SDK and delegates to an internal `BackendJava` the loading into the JVM, the callbacks and the field reflection (including Kotlin private fields).

| Function | Description |
|---|---|
| `const char * lenguaje() const override` | Returns `kotlin`. |
| `bool compilarYCargar(const std::string & fuente,const std::string & nombreClase,ComportamientoCargado & salida,std::string & error) override` | Uses the manifest's precompiled class if it exists; otherwise, ensures the SDKs are compiled, recompiles the source with `kotlinc` when the compiled class is missing or older than the source, and loads the class into the JVM. Returns `false` with the message in `error` if the source or `kotlinc` is missing, if compilation fails or if loading fails. |
| `void descargar(ComportamientoCargado & comportamiento) override` | Delegates to `BackendJava::descargar` without an owner object. |
| `void descargar(ComportamientoCargado & comportamiento,GameObject * owner) override` | Delegates to `BackendJava::descargar`, which invokes `detener` if there is an owner and releases the instance. |
| `void llamarInicio(ComportamientoCargado & comportamiento,GameObject * owner) override` | Delegates to `BackendJava::llamarInicio`. |
| `void llamarActivar(ComportamientoCargado & comportamiento,GameObject * owner) override` | Delegates to `BackendJava::llamarActivar`. |
| `void llamarDesactivar(ComportamientoCargado & comportamiento,GameObject * owner) override` | Delegates to `BackendJava::llamarDesactivar`. |
| `void llamarActualizar(ComportamientoCargado & comportamiento,GameObject * owner,float deltaTime) override` | Delegates to `BackendJava::llamarActualizar`. |
| `void llamarDetener(ComportamientoCargado & comportamiento,GameObject * owner) override` | Delegates to `BackendJava::llamarDetener`. |
| `void llamarContacto(ComportamientoCargado & comportamiento,GameObject * owner,Collider * propio,Collider * otro,TipoContacto tipo) override` | Delegates to `BackendJava::llamarContacto`. |
| `void inyectar(ComportamientoCargado & comportamiento,const std::vector<ReflejoScripts::ValorCampo> & valores) override` | Delegates to `BackendJava::inyectar`. |
| `std::vector<ReflejoScripts::ValorCampo> extraer(ComportamientoCargado & comportamiento) override` | Delegates to `BackendJava::extraer`. |
| `static std::string kotlincRuta()` | Returns the `kotlinc` path detected by `ResolucionKotlin` from the executable's directory. |
| `static std::string kotlinStdlibRuta()` | Returns the path of `kotlin-stdlib.jar` detected by `ResolucionKotlin`. |
| `static bool disponible()` | Returns whether the detected `kotlinc` path corresponds to an executable compiler. |
| `static bool asegurarSdkKotlinCompilado(std::string & clasesDirOut,std::string & error)` | Ensures the compiled Java SDK, writes `FunshiSdk.kt` into the SDK folder and compiles it with `kotlinc` if its classes are missing or outdated. Returns the classes folder in `clasesDirOut`, or `false` with the message in `error`. |

### [`Behaviour/Backends/BackendKotlin.cpp`](../../FunshiEngineGL/src/Behaviour/Backends/BackendKotlin.cpp)

#### Free and internal functions

| Function | Description |
|---|---|
| `std::string leerTextoArchivo(const std::string & ruta)` | Returns the whole content of the file, or an empty string if it cannot be opened. |
| `void escribirArchivoSiCambia(const std::string & ruta,const std::string & contenido)` | Writes `contenido` to `ruta`, creating the necessary folders, only if the file does not exist or its content differs. |
| `std::string mtimeArchivo(const std::string & ruta)` | Returns as text the file's last modification date, or an empty string if it cannot be read. |

### [`Behaviour/Backends/BackendRust.h`](../../FunshiEngineGL/src/Behaviour/Backends/BackendRust.h)

#### `class BackendRust`

Rust script backend: compiles the `.rs` with `rustc` into a `cdylib` dynamic library linked against the embedded `funshi_sdk` SDK, loads it and uses the exported `funshi_rs_*` functions to create the instance, invoke its callbacks, and read and inject serializable fields through JSON.

| Function | Description |
|---|---|
| `const char * lenguaje() const override` | Returns `rust`. |
| `bool compilarYCargar(const std::string & fuente,const std::string & nombreClase,ComportamientoCargado & salida,std::string & error) override` | Uses the manifest's precompiled library or compiles the SDK and the script with `rustc` in the per-runtime-version cache, loads it, verifies the mandatory symbols and the ABI version, creates the instance with the API and services tables and reflects its fields from JSON. Returns `false` with the message in `error` if any step fails. |
| `void descargar(ComportamientoCargado & comportamiento) override` | Unloads the behaviour without an owner object, that is, without invoking `detener`. |
| `void descargar(ComportamientoCargado & comportamiento,GameObject * owner) override` | If there is an owner, invokes `funshi_rs_detener`, destroys the instance with `funshi_rs_destruir`, closes the library and resets `comportamiento`. |
| `void llamarInicio(ComportamientoCargado & comportamiento,GameObject * owner) override` | Invokes the instance's `funshi_rs_iniciar` if the behavior is valid and has not failed. |
| `void llamarActivar(ComportamientoCargado & comportamiento,GameObject * owner) override` | Invokes `funshi_rs_activar` if the library exports it. |
| `void llamarDesactivar(ComportamientoCargado & comportamiento,GameObject * owner) override` | Invokes `funshi_rs_desactivar` if the library exports it. |
| `void llamarActualizar(ComportamientoCargado & comportamiento,GameObject * owner,float deltaTime) override` | Invokes `funshi_rs_actualizar` with `deltaTime`. |
| `void llamarDetener(ComportamientoCargado & comportamiento,GameObject * owner) override` | Invokes `funshi_rs_detener` if the library exports it. |
| `void llamarContacto(ComportamientoCargado & comportamiento,GameObject * owner,Collider * propio,Collider * otro,TipoContacto tipo) override` | Invokes `funshi_rs_contacto` with both colliders and the contact type as an integer, if the library exports it. |
| `void inyectar(ComportamientoCargado & comportamiento,const std::vector<ReflejoScripts::ValorCampo> & valores) override` | Serializes the values as `nombre=valor` lines and passes them to the instance's `funshi_rs_inyectar_json`; does nothing if the library does not export that function. |
| `std::vector<ReflejoScripts::ValorCampo> extraer(ComportamientoCargado & comportamiento) override` | Obtains from `funshi_rs_campos_json` the JSON array of fields (name, type and value) and returns their values; returns an empty list if there is no function or the JSON is not valid. |
| `static std::string rustcRuta()` | Returns the `rustc` path detected by `ResolucionRust`. |
| `static std::string cargoRuta()` | Returns the `cargo` path detected by `ResolucionRust`. |
| `static std::string cacheDir()` | Returns the Rust scripts cache folder: `funshi_scripts/rust` inside `TEMP` on Windows or inside `TMPDIR` (or `/tmp`) elsewhere. |
| `static bool disponible()` | Returns whether the detected `rustc` path corresponds to an executable compiler. |

### [`Behaviour/Backends/BackendRust.cpp`](../../FunshiEngineGL/src/Behaviour/Backends/BackendRust.cpp)

#### `struct (anonymous)::DatosRust`

Private state of `BackendRust` for a loaded behaviour: pointers to the library's `funshi_rs_*` functions for destruction, lifecycle, contact and JSON fields.

#### Free and internal functions

| Function | Description |
|---|---|
| `std::string leerTexto(const std::string & ruta)` | Returns the whole content of the file, or an empty string if it cannot be opened. |
| `void escribirSiCambia(const std::string & ruta,const std::string & contenido)` | Writes `contenido` to `ruta`, creating the necessary folders, unless the file already exists with that same content; this way its modification date does not change unnecessarily. |
| `std::string mtimeDe(const std::string & ruta)` | Returns the last modification date of `ruta` as text (file system clock count), or an empty string if it cannot be read. |
| `std::string extensionBiblioteca()` | Returns the platform's dynamic library extension: `.dll`, `.dylib` or `.so`. |
| `std::string sanitizarNombreCrate(const std::string & nombre)` | Returns a valid crate name by replacing non-alphanumeric characters with `_` and prepending `script_` if it ends up empty or starts with a digit. |
| `ReflejoScripts::TagTipo tagDesdeTexto(const std::string & tipo)` | Returns the field type tag for the JSON type name (`int`, `float`, `double`, `bool`); any other is treated as `Texto`. |

### [`Behaviour/Backends/BackendScript.h`](../../FunshiEngineGL/src/Behaviour/Backends/BackendScript.h)

#### `struct OpcionesCompilacionScript`

Options of a script compilation: `estricto` (warnings as errors), `capturarWarnings` (return the compiler warnings), `forzar` (ignore the cached artifact) and `reusadoCacheOut`, an optional pointer where the backend reports whether it reused an existing artifact.

#### `class BackendScript`

Interface of a scripting language backend: compiles a source into an artifact, loads it, instantiates the behaviour in a `ComportamientoCargado`, runs its lifecycle and contact callbacks, and injects or extracts the serializable fields. It is implemented by `BackendCpp` (shared library), `BackendJava` (embedded JVM via JNI), `BackendKotlin` and `BackendRust`.

| Function | Description |
|---|---|
| `virtual ~BackendScript() = default` | Default virtual destructor. |
| `virtual const char * lenguaje() const = 0` | Pure virtual method: returns the identifier of the backend's language (for example `cpp` or `java`). |
| `virtual bool compilarYCargar(const std::string & fuente,const std::string & nombreClase,ComportamientoCargado & salida,std::string & error) = 0` | Pure virtual method: compiles `fuente`, loads the artifact and instantiates the `nombreClase` class into `salida`. Returns `false` and leaves the message in `error` if any step fails. |
| `virtual bool compilarYCargarConOpciones(const std::string & fuente,const std::string & nombreClase,ComportamientoCargado & salida,std::string & error,const OpcionesCompilacionScript & opciones,std::string * warningsOut=nullptr)` | Variant with `OpcionesCompilacionScript` and optional warning output; the default implementation ignores the options, clears `warningsOut` and delegates to `compilarYCargar`. |
| `virtual bool tieneArtefactoVigente(const std::string & fuente,const std::string & nombreClase) const` | Indicates, without invoking the compiler, whether a current precompiled or cached artifact exists for the source; the default implementation returns `false`. |
| `virtual void descargar(ComportamientoCargado & comportamiento) = 0` | Pure virtual method: releases the behaviour's instance and artifact and leaves it invalid. |
| `virtual void descargar(ComportamientoCargado & comportamiento,GameObject * owner) = 0` | Pure virtual method: same as `descargar`, but with the owner object so that the implementation can first invoke the stop callback. |
| `virtual void llamarInicio(ComportamientoCargado & comportamiento,GameObject * owner) = 0` | Pure virtual method: invokes the behavior's start callback on `owner`. |
| `virtual void llamarActivar(ComportamientoCargado & comportamiento,GameObject * owner)` | Invokes the behavior's enable callback; the default implementation does nothing. |
| `virtual void llamarDesactivar(ComportamientoCargado & comportamiento,GameObject * owner)` | Invokes the behavior's disable callback; the default implementation does nothing. |
| `virtual void llamarActualizar(ComportamientoCargado & comportamiento,GameObject * owner,float deltaTime) = 0` | Pure virtual method: invokes the per-frame update callback with `deltaTime` in seconds. |
| `virtual void llamarDetener(ComportamientoCargado & comportamiento,GameObject * owner) = 0` | Pure virtual method: invokes the behavior's stop callback. |
| `virtual void llamarContacto(ComportamientoCargado &,GameObject *,Collider *,Collider *,TipoContacto)` | Invokes the physical contact callback (start, persistence or end) between its own collider and the other; the default implementation does nothing. |
| `virtual void inyectar(ComportamientoCargado & comportamiento,const std::vector<ReflejoScripts::ValorCampo> & valores)` | Writes into the instance the values of the serializable fields, matching them by name; the default implementation uses `inyectarCampos`, valid for instances with contiguous C++ memory. |
| `virtual std::vector<ReflejoScripts::ValorCampo> extraer(ComportamientoCargado & comportamiento)` | Returns the current values of the instance's serializable fields; the default implementation uses `extraerCampos`. |

### [`Behaviour/Backends/CacheArtefactosCpp.h`](../../FunshiEngineGL/src/Behaviour/Backends/CacheArtefactosCpp.h)

#### `struct CacheArtefactosCpp::EstadoRegistro`

Global state of the C++ artifact cache protected by a mutex: one compilation mutex per artifact path, the number of active loads per artifact, the last artifact of each base hash, and the base hash of each artifact.

#### `struct CacheArtefactosCpp::MemoHuellas`

Memo of version fingerprints per loading session, protected by a mutex: the number of open sessions, a generation that changes when the first session opens and when the last one closes, and the fingerprints already computed per source and include directories.

#### `class CacheArtefactosCpp::SesionHuellas`

RAII guard that opens a session of the fingerprint memo when constructed and closes it when destroyed; sessions can be nested.

| Function | Description |
|---|---|
| `SesionHuellas()` | Constructor: opens a session with `abrirSesionHuellas`. |
| `~SesionHuellas()` | Destructor: closes the session with `cerrarSesionHuellas`. |
| `SesionHuellas(const SesionHuellas &) = delete` | Deleted copy constructor: `SesionHuellas` cannot be copied. |
| `SesionHuellas & operator =(const SesionHuellas &) = delete` | Deleted copy assignment operator: `SesionHuellas` cannot be copied. |

#### Free and internal functions

| Function | Description |
|---|---|
| `inline std::uint64_t fnv1a64(const void * datos,std::size_t bytes,std::uint64_t semilla=14695981039346656037ULL)` | Returns the 64-bit FNV-1a hash of `bytes` bytes of `datos`, starting from `semilla` to chain hashes. |
| `inline std::uint64_t fnv1a64Texto(const std::string & texto,std::uint64_t semilla=14695981039346656037ULL)` | Returns the 64-bit FNV-1a hash of the content of `texto`, starting from `semilla`. |
| `inline std::string hex64(std::uint64_t valor)` | Returns `valor` as 16 hexadecimal digits with leading zeros. |
| `inline bool extraerIncludeDeLinea(const std::string & linea,std::string & rutaOut,bool & esComillasOut)` | If the line is an `#include` directive with quotes or angle brackets, writes the included path to `rutaOut`, indicates in `esComillasOut` whether it uses quotes and returns `true`; otherwise returns `false`. |
| `inline void acumularHuellaArchivoRec(const std::filesystem::path & archivo,const std::vector<std::string> & dirsInclude,std::unordered_set<std::string> & visitados,std::uint64_t & h,int profundidad)` | Accumulates into `h` the size and contents of the file and, recursively, those of each include resolved in its folder (quotes only) or in `dirsInclude`. Visits each file once and is limited to 32 levels and 256 files. |
| `inline std::string huellaVersionFuente(const std::string & fuente,const std::vector<std::string> & dirsInclude={})` | Returns in hexadecimal a fingerprint of the source and of all the includes that can be resolved from it, so that it changes if any of those files changes. |
| `inline MemoHuellas & memoHuellas()` | Returns the single (static) instance of the `MemoHuellas`. |
| `inline void abrirSesionHuellas()` | Opens a memo session; opening the first one empties the memo and changes the generation. |
| `inline void cerrarSesionHuellas()` | Closes a memo session; closing the last one empties the memo and changes the generation, so the next load reads the files again. |
| `inline std::string huellaVersionFuenteMemo(const std::string & fuente,const std::vector<std::string> & dirsInclude={})` | Same as `huellaVersionFuente`, but with a session open it computes the fingerprint of each source and include directories only once and reuses it until the last session closes; without a session it always computes it. The computation is done without holding the mutex. |
| `inline EstadoRegistro & registro()` | Returns the single (static) instance of `EstadoRegistro`. |
| `inline std::shared_ptr<std::mutex> lockCompilacion(const std::string & artefactoPath)` | Returns the shared mutex associated with the artifact's path, creating it if it does not exist, to serialize the compilation of the same artifact across threads. |
| `inline void registrarCarga(const std::string & hashBase,const std::string & artefactoPath,const std::string & dirCache)` | Counts one active load of the artifact, records it as the latest for its base hash and deletes from the cache folder the other artifacts with that base hash that are not loaded. |
| `inline void registrarDescarga(const std::string & artefactoPath)` | Decrements one active load of the artifact and, if none remain and a newer artifact exists for the same base hash, deletes the artifact and its `.strict_ok` and `.warnings` files from disk. |
| `inline std::uint64_t siguienteIdTemporal()` | Returns an increasing, thread-safe identifier for naming temporary build folders. |

### [`Behaviour/Backends/ComandoCompilacionCpp.h`](../../FunshiEngineGL/src/Behaviour/Backends/ComandoCompilacionCpp.h)

#### `enum CompilacionCpp::Familia`

C++ compiler family that determines the flag syntax: `Msvc` (`cl`, `clang-cl`) or `Gcc` (`g++`, `gcc`, `clang++`, `clang` and versioned variants).

#### `struct CompilacionCpp::DatosComando`

Data for building the compilation command line of a C++ script: compiler, class name, source, engine headers folder, objects folder (MSVC only), output artifact, and whether warnings are enabled or treated as errors.

#### Free and internal functions

| Function | Description |
|---|---|
| `inline std::string sinComillas(const std::string & valor)` | Returns `valor` without the surrounding double quotes, if it has them. |
| `inline std::string runtimeFlag()` | Returns the MSVC runtime flag set at compile time (`FUNSHI_CXX_RUNTIME_FLAG`), without quotes. |
| `inline std::string nombreEjecutable(const std::string & ruta)` | Returns the name of the executable from the path, without folder or extension and in lowercase. |
| `inline Familia familiaDe(const std::string & compiladorRuta)` | Returns the compiler family according to the executable's name; if it does not recognize it, uses `Msvc` on Windows and `Gcc` elsewhere. |
| `inline Familia familiaCompilador()` | Returns the family of the compiler set at build time (`FUNSHI_CXX_COMPILER`). |
| `inline std::string flagsFamilia(Familia familia,const std::string & nombreClase)` | Returns the flags to compile a script as a C++17 shared library with optimization and the `FUNSHI_NOMBRE_CLASE` macro: on MSVC it includes the runtime and exports `FUNSHI_CREAR_COMPORTAMIENTO`; on GCC it uses `-shared -fPIC` and, on Linux, `-fno-gnu-unique`. |
| `inline std::string flagsCompilador(const std::string & nombreClase)` | Returns the flags from `flagsFamilia` for the family of the compiler set at build time. |
| `inline std::vector<std::string> argumentosCompilacion(const DatosComando & datos)` | Returns the arguments of the compilation process, without a shell or quotes: compiler, family flags, include of the engine headers, warning flags (`/W4`/`/WX` or `-Wall -Wextra`/`-Werror`), the source and the output (`/Fo` and `/Fe` on MSVC, `-o` on GCC). |

### [`Behaviour/Backends/ComandoCompilacionVcvars.h`](../../FunshiEngineGL/src/Behaviour/Backends/ComandoCompilacionVcvars.h)

#### Free and internal functions

| Function | Description |
|---|---|
| `inline std::string vcvars64Ruta(const std::string & compiladorRuta)` | If the compiler belongs to the MSVC family, searches for `Auxiliary/Build/vcvars64.bat` going up from the compiler's folder and returns its path; returns an empty string if it is not found or the compiler is not MSVC. |
| `inline std::string elegirCompilador(const std::string & overrideEntorno,const std::string & horneado,bool hayToolsetEnMaquina)` | Chooses the script compiler: the one in the environment variable if set, the one set at build time if it exists on the machine, `cl` if there is a Visual Studio toolset or, as a last resort, `g++`. |
| `inline std::vector<std::string> raicesVisualStudio()` | Returns the folders where to look for Visual Studio: `VSINSTALLDIR` and `VCToolsInstallDir` if they are defined and, on Windows, the usual installation folders in `Program Files`. |
| `inline std::string vcvars64EnRaices(const std::vector<std::string> & raices)` | Searches for `VC/Auxiliary/Build/vcvars64.bat` in the year and edition subfolders of each root and returns the first path found, or an empty string. |
| `inline std::string comandoEntornoVcvars(const std::string & vcvarsRuta)` | Returns the `cmd` arguments that run `vcvarsRuta` and then `set`, with Unicode output, to capture the resulting environment. |
| `inline std::wstring bloqueDesdeSet(const std::wstring & salida)` | Converts the output of `set` into a Windows environment block (`NOMBRE=valor` separated by `\0` and terminated with a double `\0`), ignoring lines without a valid name; returns empty if there are fewer than three variables. |
| `inline std::wstring entornoVcvars(const std::string & vcvarsRuta)` | Runs `vcvarsRuta` in `cmd`, reads the UTF-16 output of `set` from a temporary file and returns the resulting environment block. Caches, protected by a mutex, the result of the last path; returns empty if the path is empty or it fails. |
| `inline bool tieneFlag(const std::string & flags,const std::string & flag)` | Returns whether `flag` appears in `flags` as a whole space-separated word. |

### [`Behaviour/Backends/ResolucionJdk.h`](../../FunshiEngineGL/src/Behaviour/Backends/ResolucionJdk.h)

#### `struct ResolucionJdk::Herramientas`

Resolved JDK tools: path of the JVM library, path of `javac` and the JDK root they come from; each field is left empty if it was not found.

#### Free and internal functions

| Function | Description |
|---|---|
| `template<typename ResLibjvm,typename ResJavac> inline Herramientas desdeRaices(const std::vector<std::string> & raices,ResLibjvm libjvmEn,ResJavac javacEn)` | Returns the tools of the first root in which `libjvmEn` finds a JVM, with the `javac` of that same root; if none has a JVM, returns empty tools. |
| `inline std::string raizDesdeLibjvm(const std::string & libjvm)` | Deduces the JDK root by going up from the JVM library's path through the `server` and `lib` or `bin` folders; if the name does not contain `jvm`, returns the path as is. |
| `template<typename ResJavac> inline Herramientas conBibliotecaHorneada(Herramientas actual,const std::string & biblioteca,bool existe,ResJavac javacEn)` | If `actual` has no JVM and the library set at build time exists, uses it with the root deduced from it and that root's `javac`; otherwise returns `actual` unchanged. |
| `inline bool compiladorEjecutable(const std::string & javac)` | Returns `true` if `javac` is a name without a folder (looked up in the `PATH`) or a path to an existing regular file. |

### [`Behaviour/Backends/ResolucionKotlin.h`](../../FunshiEngineGL/src/Behaviour/Backends/ResolucionKotlin.h)

#### `struct ResolucionKotlin::Herramientas`

Resolved Kotlin tools: path of `kotlinc`, path of `kotlin-stdlib.jar` and root of the installation.

#### Free and internal functions

| Function | Description |
|---|---|
| `inline std::filesystem::path kotlincEnRaiz(const std::filesystem::path & raiz)` | Returns the path of `bin/kotlinc` (on Windows `kotlinc.bat`, `.exe` or `.cmd`) inside the root, or an empty path if it does not exist. |
| `inline std::filesystem::path stdlibEnRaiz(const std::filesystem::path & raiz)` | Returns the path of `kotlin-stdlib.jar` in `lib` or `libexec/lib` of the root, or an empty path if it does not exist. |
| `inline std::filesystem::path raizDesdeKotlinc(const std::filesystem::path & exe)` | Returns the installation root from the `kotlinc` executable, resolving symbolic links and going up from `bin`. |
| `inline std::vector<std::filesystem::path> raicesCandidatas(const std::string & exeDir=std::string ())` | Returns, without duplicates, the roots where to look for Kotlin: next to the executable, the engine's toolchains folder, `FUNSHI_DATA_DIR`, `KOTLIN_HOME` and the usual installation locations of each platform. |
| `inline Herramientas detectar(const std::string & exeDir=std::string ())` | Detects `kotlinc` and the standard library: first `FUNSHI_KOTLINC`, then the candidate roots and finally the `PATH`; `FUNSHI_KOTLIN_STDLIB` replaces the found `.jar` if it exists. The fields remain empty if nothing is found. |
| `inline bool compiladorEjecutable(const std::string & kotlinc)` | Returns `true` if `kotlinc` is a name without a folder (looked up in the `PATH`) or a path to an existing regular file. |

### [`Behaviour/Backends/ResolucionRust.h`](../../FunshiEngineGL/src/Behaviour/Backends/ResolucionRust.h)

#### `struct ResolucionRust::Herramientas`

Resolved Rust tools: paths of `rustc` and `cargo`, empty if they were not found.

#### Free and internal functions

| Function | Description |
|---|---|
| `inline std::string nombreExe(const char * base)` | Returns the name of the executable with the `.exe` extension on Windows and unchanged elsewhere. |
| `inline std::vector<std::filesystem::path> directoriosCandidatos()` | Returns, without duplicates, the folders in which to look for `rustc` and `cargo`: `CARGO_HOME/bin`, the user's `.cargo/bin`, `/usr/bin` and `/usr/local/bin` outside Windows, and the `PATH` entries. |
| `inline Herramientas detectar()` | Detects `rustc` and `cargo`: if `FUNSHI_RUSTC` is set it uses that compiler and the `cargo` in its folder; otherwise, looks for both in the candidate folders. |
| `inline bool compiladorEjecutable(const std::string & rustc)` | Returns `true` if `rustc` is a name without a folder (looked up in the `PATH`) or a path to an existing regular file. |

### [`Behaviour/Backends/RutaCabecerasScript.h`](../../FunshiEngineGL/src/Behaviour/Backends/RutaCabecerasScript.h)

#### Free and internal functions

| Function | Description |
|---|---|
| `inline std::string resolver(const std::string & configurado,const std::string & directorioEjecutable,const std::function<bool (const std::string &)> & existe)` | Resolves the engine's headers folder: an absolute path is returned if it exists; a relative one is tried as is and then next to the executable's directory. Returns an empty string if it does not exist or `configurado` is empty. |

### [`Behaviour/Backends/SondeoToolchain.h`](../../FunshiEngineGL/src/Behaviour/Backends/SondeoToolchain.h)

#### Free and internal functions

| Function | Description |
|---|---|
| `inline const char * dispositivoNulo()` | Returns the platform's null device: `NUL` on Windows and `/dev/null` elsewhere. |
| `inline bool sondear(const std::string & herramienta,const std::string & flagVersion)` | Runs the tool with `flagVersion`, discarding the output, and returns `true` if it exits with code 0; returns `false` if the tool is empty. Blocks until the process finishes. |

## Behaviour/Reflection

Field reflection system for script behaviours (`IScriptBehaviour`). The `REFLECT_*` macros generate `DefCampo` descriptors with accessor lambdas for each member, and generic code uses them to read and write fields on the instance, resolve references to objects and components by name and serialize the `ValorCampo` value tree in a self-describing binary format within `.escena` files.

### [`Behaviour/Reflection/BehaviourReflection.h`](../../FunshiEngineGL/src/Behaviour/Reflection/BehaviourReflection.h)

#### `enum ReflejoScripts::TagTipo`

Enumerates the field types supported by reflection: primitives (`Entero`, `Flotante`, `Doble`, `Booleano`, `Texto`, `Vec3`), their vectors (`Enteros`, `Flotantes`, `Dobles`, `Booleanos`, `Textos`, `Vec3s`), nested structs (`Grupo`, `Grupos`), references to a `GameObject` (`Objeto`, `Objetos`) and references to a component of another object (`Componente`). Its numeric value is written as one byte in serialization.

#### `struct ReflejoScripts::ValorCampo`

Reflected value of a field: stores the field name, its `TagTipo` and a `std::variant` with the content (primitive, vector of primitives, vector of `ValorCampo` for a `Grupo`, or vector of vectors for `Grupos`). References to objects and components are stored as names; it is the representation that is serialized, edited in the inspector and injected into the instance.

| Function | Description |
|---|---|
| `template<class T> const T & como() const` | Returns a constant reference to the content as type `T` via `std::get`; throws `std::bad_variant_access` if the active alternative is not `T`. |
| `template<class T> T & como()` | Returns a mutable reference to the content as type `T` via `std::get`; throws `std::bad_variant_access` if the active alternative is not `T`. |

#### `struct ReflejoScripts::DefCampo`

Descriptor of a reflected field: name, `TagTipo`, referenced component type (only for `Componente`), `acceder` lambda that returns a pointer to the data within the instance, subfields of a group, `contar`/`elemento`/`redimensionar` lambdas for vectors of structs, and an optional range for displaying a slider. It is generated by the `crear*` functions invoked by the `REFLECT_*` macros.

#### `struct ReflejoScripts::ResolverComponentes`

Pair of functions for resolving component references: `resolver` obtains the pointer to the component from the name of the owning object and the component type, and `dueno` obtains the name of the owning object from the pointer and the type. The scene registers it with `fijarResolverComponentes`.

#### Free and internal functions

| Function | Description |
|---|---|
| `const char * nombreDeTag(TagTipo tag)` | Returns the readable name of the tag `tag` (for example `"Entero"` or `"Grupos"`), or `"Desconocido"` if it does not correspond to any value of the enum. |
| `ValorCampo leerCampo(const DefCampo & def,void * instancia)` | Reads the current value of the `def` field inside `instancia` and returns its `ValorCampo`, recursively traversing groups and group vectors. `GameObject*` values are converted into their `inputName` and components into the owning object's name through the registered component resolver (empty string if there is no resolver or the pointer is null). |
| `void escribirCampo(const DefCampo & def,void * instancia,const ValorCampo & valor)` | Writes the content of `valor` onto field `def` of `instancia`: groups are matched by subfield name, vectors of structs are resized to the saved size and object or component names are resolved to pointers with the registered resolvers (`nullptr` if the name is empty or there is no resolver). Throws `std::bad_variant_access` if the content does not match the field's tag. |
| `ValorCampo valorPorDefecto(const DefCampo & def)` | Returns the null value of field `def` with its name; for a `Grupo` it recursively includes the default value of each subfield. |
| `std::vector<ValorCampo> valoresPorDefecto(const std::vector<DefCampo> & defs)` | Returns a vector with the default value of each descriptor in `defs`, in the same order. |
| `std::vector<ValorCampo> alinearValores(std::vector<ValorCampo> leidos,const std::vector<DefCampo> & defs)` | Matches `leidos` with `defs` by name without initial values: equivalent to the three-parameter variant with an empty list, so missing or incompatible fields take the type's null value. |
| `std::vector<ValorCampo> alinearValores(std::vector<ValorCampo> leidos,const std::vector<DefCampo> & defs,const std::vector<ValorCampo> & valoresIniciales)` | Matches by name the `leidos` values with the current `defs` descriptors and returns exactly one value per descriptor, in their order. Converts between scalar numeric types and from `Texto` to `Objeto`; missing fields or fields of incompatible type take the value from `valoresIniciales` with the same name and tag, or the type's null value if there is none. |
| `void guardarValoresCampos(std::ostream & out,const std::vector<ValorCampo> & valores)` | Writes the value tree in binary to `out`: the number of values and, for each one, its name, its one-byte tag and its content. |
| `std::vector<ValorCampo> cargarValoresCampos(std::istream & in,const std::vector<DefCampo> & defs)` | Reads the binary value tree from `in` and matches it with `defs` through `alinearValores`, so that it returns one value per descriptor in the current order. |
| `std::vector<ValorCampo> cargarValoresCampos(std::istream & in)` | Reads the binary value tree from `in` as written, without matching it with descriptors. Returns an empty vector if the stream fails or the data exceeds the serialization limits. |
| `void fijarResolverObjetos(ResolverObjeto resolver)` | Registers the global function that converts a `GameObject` name into its live pointer; used by `escribirCampo` and `resolverObjetoPorNombre`. |
| `GameObject * resolverObjetoPorNombre(const std::string & nombre)` | Resolves the name of a `GameObject` with the registered resolver. Returns `nullptr` if the name is empty, there is no resolver or the object does not exist. |
| `void fijarResolverComponentes(ResolverComponentes resolvers)` | Globally registers the component resolvers used by `leerCampo` and `escribirCampo` for `TagTipo::Componente` fields. |
| `template<class T> TagTipo tagDeSingular()` | `constexpr` template that returns the `TagTipo` of a supported scalar type; it has specializations for `int`, `float`, `double`, `bool`, `std::string`, `vec3` and `GameObject*`. |
| `template<class T> TagTipo tagDeLista()` | `constexpr` template that returns the `TagTipo` of a `std::vector` according to the element type; it has specializations for `int`, `float`, `double`, `bool`, `std::string`, `vec3` and `GameObject*`. |
| `template<class C,class T,std::enable_if_t<!EsVector<T>,int>=0> DefCampo crearCampo(const char * nombre,T C::* miembro)` | Creates the `DefCampo` of a scalar member (primitive or `GameObject*`) with its tag deduced by `tagDeSingular` and a lambda that returns the member's address within the instance. |
| `template<class C,class T> DefCampo crearCampo(const char * nombre,std::vector<T> C::* miembro)` | Creates the `DefCampo` of a `std::vector<T>` member of primitives or `GameObject*`, with the tag deduced by `tagDeLista` and an accessor lambda for the vector. |
| `template<class C,class T> DefCampo crearCampoRango(const char * nombre,T C::* miembro,double minV,double maxV)` | Creates the `DefCampo` of a scalar member with a range for the inspector slider; if `maxV` does not exceed `minV`, the maximum becomes `minV + 1`. |
| `template<class C,class T> DefCampo crearComponente(const char * nombre,T * C::* miembro,const char * tipoComponente)` | Creates the `DefCampo` of a component pointer member with the `Componente` tag and the name of the component type `tipoComponente` (empty string if null). |
| `template<class C,class S,std::enable_if_t<!EsVector<S>,int>=0> DefCampo crearGrupo(const char * nombre,S C::* miembro,std::vector<DefCampo> subcampos)` | Creates the `DefCampo` of a reflected nested struct (`Grupo`) with its subfields and a lambda that returns the struct's address within the instance. |
| `template<class C,class V,std::enable_if_t<EsVector<V>,int>=0> DefCampo crearGrupos(const char * nombre,V C::* miembro,std::vector<DefCampo> subcampos)` | Creates the `DefCampo` of a vector of reflected structs (`Grupos`) with its subfields and lambdas to access the vector, count elements, get element `i` and resize it. |

### [`Behaviour/Reflection/BehaviourReflection.cpp`](../../FunshiEngineGL/src/Behaviour/Reflection/BehaviourReflection.cpp)

#### Free and internal functions

| Function | Description |
|---|---|
| `const ValorCampo * valorDeSubcampo(const std::vector<ValorCampo> & valores,const DefCampo & sub,size_t indice)` | Searches `valores` for the `ValorCampo` whose name matches that of subfield `sub`; if it does not find it, it uses the one at position `indice`. Returns `nullptr` if that position does not exist either. |
| `ValorCampo valorPorDefecto(TagTipo tag)` | Creates an unnamed `ValorCampo` with tag `tag` and the null content of the corresponding type (0, `false`, empty string, zero `vec3` or empty vector). |

### [`Behaviour/Reflection/BehaviourReflectionDetalle.h`](../../FunshiEngineGL/src/Behaviour/Reflection/BehaviourReflectionDetalle.h)

#### Free and internal functions

| Function | Description |
|---|---|
| `void escribirTag(std::ostream & out,TagTipo tag)` | Writes the tag `tag` to `out` as a single byte. |

### [`Behaviour/Reflection/BehaviourReflectionValores.cpp`](../../FunshiEngineGL/src/Behaviour/Reflection/BehaviourReflectionValores.cpp)

#### Free and internal functions

| Function | Description |
|---|---|
| `void escribirCadena(std::ostream & out,const std::string & texto)` | Writes to `out` the length of `texto` as a `uint32_t` followed by its bytes. |
| `std::string leerCadena(std::istream & in)` | Reads a string with a `uint32_t` length prefix. If the length exceeds the text serialization limit, sets `failbit` on the stream and returns an empty string. |
| `TagTipo leerTag(std::istream & in)` | Reads a one-byte tag. If the read fails or the value exceeds `TagTipo::Componente`, sets `failbit` and returns `TagTipo::Entero`. |
| `template<class T> void escribirContenedor(std::ostream & out,std::function<void (std::ostream &,const T &)> escribirUno,const std::vector<T> & lista)` | Writes the number of elements in `lista` as a `uint32_t` and then each element with the `escribirUno` function. |
| `void escribirValor(std::ostream & out,const ValorCampo & valor)` | Writes to `out` the content of `valor` according to its tag, without its own name or tag; in groups and vectors of groups it writes each subvalue with name, tag and content recursively. |
| `void leerValor(std::istream & in,ValorCampo & valor,unsigned profundidad=0)` | Reads from `in` the content of `valor` according to its already assigned tag, recursively rebuilding groups and group vectors. Sets `failbit` if `profundidad` exceeds the nesting limit or any length exceeds the serialization limits. |
| `std::vector<ValorCampo> leerValoresCrudos(std::istream & in)` | Reads the number of values and each value (name, tag and content) from `in`. Returns an empty vector if the count exceeds the limit or if the stream fails on any value. |
