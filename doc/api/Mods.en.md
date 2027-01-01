# API Reference — Mods

[Español](Mods.md) · **English** · [Português](Mods.pt.md) · [Русский](Mods.ru.md) · [Deutsch](Mods.de.md) · [日本語](Mods.ja.md)

The editor's native mod system. Defines the POD API (function pointer tables) between the engine and the mods' `.dll`/`.so` binaries, discovers and validates `.fmod` packages (ZIP with a JSON manifest and semantic versioning), extracts them to a cache, loads their binaries dynamically, sorts by dependencies and manages their lifecycle, the GUI panels they register and the scene data they query.

Each file of `FunshiEngineGL/src/` is listed with its classes, structs, unions and enums; under each type, a table lists all of its member functions. Functions that do not belong to a type (free, namespace-level or file-internal) are listed at the end of each file.

## [`Mods/Api/ApiMod.h`](../../FunshiEngineGL/src/Mods/Api/ApiMod.h)

### `struct FunshiMods::ContextoMod`

POD context that the engine passes to the mod on each draw: opaque pointer to the engine's ImGui context (which the mod must activate with `ImGui::SetCurrentContext`), width and height of the available area, and time delta in seconds.

### `struct FunshiMods::ApiModComponente`

POD data with the type name of a `GameObject` component in a fixed 64-character buffer.

### `struct FunshiMods::ApiModGameObject`

POD copy of a `GameObject`'s data at the time of the query: id, name, tag, global position, scale and rotation (angle in degrees plus axis), number of components, and whether it has any collider. The mod never receives pointers to engine objects.

### `struct FunshiMods::ApiModServicios`

POD table of services that the engine offers to mods, with `version` as the first field and the others appended at the end: GUI panel registration, querying scene objects and components, project name, and the engine's ImGui context.

### `struct FunshiMods::IMod`

Interface that a mod implements as a table of optional function pointers: `init` (receives the services), `update`, `dibujar`, `shutdown`, `nombre` and `versionStr`. The binary's `funshi_mod_api` entry function hands it to the engine.

## [`Mods/Api/DatosEscenaMods.h`](../../FunshiEngineGL/src/Mods/Api/DatosEscenaMods.h)

### Free and internal functions

| Function | Description |
|---|---|
| `void inyectarEscenaMods(GameScene * escena)` | Connects the engine's scene with the mods' data source; with `nullptr` it disconnects it. |
| `const FuenteDatosEscena * fuenteDatosEscenaMods()` | Returns the static `FuenteDatosEscena` that implements the object and component queries on the injected scene. |

## [`Mods/Api/DatosEscenaMods.cpp`](../../FunshiEngineGL/src/Mods/Api/DatosEscenaMods.cpp)

### Free and internal functions

| Function | Description |
|---|---|
| `void copiarTexto(char * destino,size_t capacidad,const char * origen)` | Copies `origen` into the fixed-size buffer `destino`, truncating what does not fit and guaranteeing the null terminator; with a null `origen` it leaves an empty string. |
| `ListaDE<GameObject * > * listaObjetos()` | Returns the list of `GameObject` of the injected scene, or `nullptr` if there is no scene. |
| `template<typename Lista,typename E> Position<E> * avanzar(Lista * lista,Position<E> * nodo)` | Returns the position following `nodo` in the list, or `nullptr` if `nodo` is the last one. |
| `GameObject * objetoEnIndice(int indice)` | Returns the `GameObject` at position `indice` of the scene's list, or `nullptr` if it does not exist. |
| `Component * componenteEnIndice(GameObject * objeto,int indice)` | Returns the component at position `indice` of the object, or `nullptr` if the object is null or the index does not exist. |
| `bool objetoTieneCollider(GameObject * objeto)` | Returns `true` if any of the object's components derives from `Collider`. |
| `int contarObjetos(void *)` | Returns the number of objects in the injected scene, or 0 if there is no scene; ignores the context. |
| `bool obtenerObjeto(void *,int indice,ApiModGameObject * salida)` | Copies into `salida` the id, name, tag, global transform, component count and collider presence of the object at `indice`. Returns `false` if `salida` is null or the object does not exist. |
| `int contarComponentes(void *,int indice)` | Returns the number of components of the object at `indice`, or 0 if it does not exist. |
| `bool obtenerComponente(void *,int indiceObjeto,int indiceComponente,ApiModComponente * salida)` | Writes into `salida` the demangled type name of the given component. Returns `false` if `salida` is null or any of the indices does not exist. |

## [`Mods/Api/RegistroPanelesMods.h`](../../FunshiEngineGL/src/Mods/Api/RegistroPanelesMods.h)

### `struct FunshiMods::PanelMod`

GUI panel registered by a mod: id of the owning mod, panel id, visible title, unique and persistent window key, draw callback, opaque data pointer, and open or closed state (open when registered).

### `class FunshiMods::RegistroPanelesMods`

Global registry, without ImGui dependencies, of the GUI panels contributed by mods and their state. Attributes each registration to the "running mod", which the engine sets before invoking the mod; it is queried by the services table and the GUI layer.

| Function | Description |
|---|---|
| `static RegistroPanelesMods & global()` | Returns the single instance of the mod panel registry. |
| `bool registrar(const std::string & modId,const std::string & id,const std::string & titulo,CallbackPanelMod dibujar,void * datos)` | Registers a panel of mod `modId` with its window key `Mod:<modId>:<id>`. Returns `false` if the mod id, the id, the title or the callback is missing, or if the mod already has a panel with that id. |
| `bool registrarDelModEnEjecucion(const char * id,const char * titulo,CallbackPanelMod dibujar,void * datos)` | Registers a panel attributed to the running mod. Returns `false` if there is no running mod, if `id` or `titulo` are null, or if registration fails. |
| `void quitarMod(const std::string & modId)` | Removes all panels of the given mod and, if it was the running mod, clears it. |
| `void limpiar()` | Removes all panels and clears the running mod. |
| `const std::vector<PanelMod> & paneles() const` | Returns the list of registered panels. |
| `const PanelMod * buscarPorVentana(const std::string & nombreVentana) const` | Returns the panel with that window key, or `nullptr` if it does not exist. |
| `bool establecerEstado(const std::string & nombreVentana,bool abierta)` | Opens or closes the panel with that window key. Returns `false` if it does not exist. |
| `void fijarModEnEjecucion(const std::string & modId)` | Sets the id of the mod to which panels registered from the mod's calls into the engine are attributed. |
| `void limpiarModEnEjecucion()` | Leaves no mod running. |
| `const std::string & modEnEjecucion() const` | Returns the id of the running mod, or an empty string if there is none. |
| `static std::string nombreVentanaDe(const std::string & modId,const std::string & id)` | Returns the window key of a panel, `Mod:<modId>:<id>`, unique per mod and panel and stable across launches. |
| `RegistroPanelesMods() = default` | Private default constructor: the registry is only obtained through `global`. |

## [`Mods/Api/ServiciosMods.h`](../../FunshiEngineGL/src/Mods/Api/ServiciosMods.h)

### `struct FunshiMods::FuenteDatosEscena`

Table of function pointers, with an opaque context, that the engine injects so that the services table can query scene objects and components without knowing the engine classes.

### Free and internal functions

| Function | Description |
|---|---|
| `void inyectarDatosEscena(const FuenteDatosEscena * fuente)` | Connects the scene data source used by the mod services; with `nullptr` it disconnects it. |
| `void fijarNombreProyecto(const char * nombre)` | Stores the name of the open project shown to mods; `nullptr` leaves it empty. |
| `const char * nombreProyectoActual()` | Returns the project name set for the mods. |
| `void fijarContextoImGui(void * contexto)` | Stores the opaque pointer to the engine's ImGui context that is handed to mods. |
| `void * contextoImGuiActual()` | Returns the ImGui context set for mods, or `nullptr` if it has not been set yet. |
| `const ApiModServicios * tablaServicios()` | Returns the static `ApiModServicios` table, common to all mods, with the API version and the pointers to the service implementations. |

## [`Mods/Api/ServiciosMods.cpp`](../../FunshiEngineGL/src/Mods/Api/ServiciosMods.cpp)

### Free and internal functions

| Function | Description |
|---|---|
| `bool servicioRegistrarPanel(const char * id,const char * titulo,CallbackPanelMod dibujar,void * datos)` | Implementation of the `registrarPanel` service: registers the panel on behalf of the running mod in `RegistroPanelesMods`. |
| `int servicioContarObjetos()` | Implementation of the `contarObjetos` service: delegates to the injected data source; returns 0 if there is no source. |
| `bool servicioObtenerObjeto(int indice,ApiModGameObject * salida)` | Implementation of the `obtenerObjeto` service: zeroes `salida` with scale 1 and delegates to the data source. Returns `false` if there is no source or `salida` is null. |
| `int servicioContarComponentes(int indice)` | Implementation of the `contarComponentes` service: delegates to the injected data source; returns 0 if there is no source. |
| `bool servicioObtenerComponente(int indiceObjeto,int indiceComponente,ApiModComponente * salida)` | Implementation of the `obtenerComponente` service: zeroes `salida` and delegates to the data source. Returns `false` if there is no source or `salida` is null. |
| `const char * servicioNombreProyecto()` | Implementation of the `nombreProyecto` service: returns the set project name, or an empty string. |
| `void * servicioContextoImGui()` | Implementation of the `contextoImGui` service: returns the set ImGui context, or `nullptr`. |

## [`Mods/Carga/CargadorMods.h`](../../FunshiEngineGL/src/Mods/Carga/CargadorMods.h)

### `struct ModCargado`

Mod with its binary loaded: id, display name and version, path of the `.fmod` package, cache folder where it was extracted, binary path, dynamic library handle, pointer to its `IMod`, and source scope.

### `class CargadorMods`

Static loader of native mods: extracts each package validated by `GestorMods` to a cache folder, loads its binary with `dlopen`/`LoadLibrary`, obtains its `IMod` through the `funshi_mod_api` function, initializes it, updates it every frame, and unloads it in the reverse order of loading.

| Function | Description |
|---|---|
| `static ResultadoCarga cargar(const GestorMods::Resultado & descubrimiento)` | Loads the valid mods from discovery using the engine's default cache folder (`directorioCacheMods`). |
| `static ResultadoCarga cargar(const GestorMods::Resultado & descubrimiento,const std::filesystem::path & directorioCache)` | For each valid mod it extracts the package to its cache folder (reusing it if the size, date and entry point stamp matches), loads the binary, checks the declared API version, calls `init` with the services table as the running mod, and registers its own panel if it implements `dibujar`. Does not throw: failures are accumulated in the result. |
| `static void descargar(std::vector<ModCargado> & modsCargados)` | Unloads all mods in reverse load order: removes their panels from the registry, calls `shutdown` if it exists, closes the binary and empties the list. |
| `static void descargarPorAmbito(std::vector<ModCargado> & modsCargados,AmbitoMod ambito)` | Unloads in reverse order only the mods of the given scope (panels, `shutdown` and closing the binary) and removes them from the list, keeping those of the other scope. |
| `static void actualizar(std::vector<ModCargado> & modsCargados,float deltaTime)` | Calls `update(deltaTime)` on each mod that implements it, setting it as the running mod during the call. |
| `static void reportar(const ResultadoCarga & resultado,RegistroDiagnosticos & registro)` | Records an error event for each mod that could not be loaded and, if there are loaded mods, an informational summary with their count. |
| `static void reportar(const ResultadoCarga & resultado)` | Same as the overload with a registry, using the global diagnostics registry. |
| `static std::filesystem::path directorioCacheMods()` | Returns the mods cache folder, `<directorioBase>/cache/mods`. |
| `static std::string sanitizarId(const std::string & id)` | Converts a mod id into a safe folder name by replacing with `_` every character that is not an ASCII letter, digit, dot, hyphen or underscore; an empty id returns `mod`. |
| `static std::filesystem::path carpetaCacheDelMod(const PaqueteMod & mod,const std::filesystem::path & directorioCache)` | Returns the mod's cache folder, `<directorioCache>/<id saneado>`. |

### `struct CargadorMods::ResultadoCarga`

Result of loading mods: the `ModCargado` entries ready in load order and the `FalloMod` entries for those that could not be loaded, each with its cause.

## [`Mods/Carga/CargadorMods.cpp`](../../FunshiEngineGL/src/Mods/Carga/CargadorMods.cpp)

### Free and internal functions

| Function | Description |
|---|---|
| `bool existeArchivo(const std::filesystem::path & ruta)` | Returns `true` if the path is a regular file, without throwing exceptions. |
| `bool estaDentro(const std::filesystem::path & hijo,const std::filesystem::path & padre)` | Returns `true` if `hijo` lies inside `padre`, that is, if its relative path is not empty and contains no `..` components. |
| `std::filesystem::path localizarBinario(const std::filesystem::path & carpetaExtraida,const std::string & puntoEntrada)` | Looks for the mod's binary inside the extracted folder: first the path declared in `puntoEntrada` and, if it does not exist, the same name with the `dll`, `so` or `dylib` extension, accepting only paths inside the folder. Returns an empty path if it does not find it. |
| `void dibujarPanelPropio(const FunshiMods::ContextoMod * contexto,void * datos)` | Panel callback that invokes `IMod::dibujar` of the interface received as opaque data, if the mod implements it. |

## [`Mods/Carga/GestorMods.h`](../../FunshiEngineGL/src/Mods/Carga/GestorMods.h)

### `enum AmbitoMod`

Origin of a mod package: `Motor` (the engine's global folder) or `Proyecto` (the `Mods` folder of the open project).

### `struct CarpetaMods`

Folder that discovery traverses, without recursion, looking for `.fmod` files, together with its scope.

### `struct PaqueteMod`

Valid mod package ready to be loaded: path of the `.fmod` file, source scope and already parsed manifest.

### `struct FalloMod`

Rejected mod package: package name and readable rejection cause.

### `class GestorMods`

Discovery, validation and load ordering of mods without running their code: reads the manifest of each `.fmod`, rejects duplicate ids, engine versions out of range, conflicts, missing or insufficient dependencies and cycles, and returns the loadable mods in deterministic topological order.

| Function | Description |
|---|---|
| `static Resultado descubrir(const std::vector<CarpetaMods> & carpetas)` | Walks the folders (ignoring non-existent ones), reads and validates the manifest of each `.fmod`, applies the rules of unique id, engine version range, conflicts and dependencies (with rejection propagation) and sorts topologically with ties broken by id, rejecting mods in cycles. Does not throw. |
| `static void reportar(const Resultado & resultado,RegistroDiagnosticos & registro)` | Records an error for each rejected mod and informational summaries with the number of engine and project mods found; if there are none, it records "mods encontrados: 0" (as a warning if there were rejections). |
| `static void reportar(const Resultado & resultado)` | Same as the overload with a registry, using the global diagnostics registry. |

### `struct GestorMods::Resultado`

Result of discovery: the valid `PaqueteMod` entries in load order and the rejected `FalloMod` entries with their cause.

## [`Mods/Carga/GestorMods.cpp`](../../FunshiEngineGL/src/Mods/Carga/GestorMods.cpp)

### `struct (anonymous)::Candidato`

Mod package under validation within `GestorMods::descubrir`: the `PaqueteMod`, the rejection cause and the `vivo` flag, which becomes `false` when it is rejected.

### `struct GestorMods::descubrir::Encontrado`

Local structure of `GestorMods::descubrir` with the path of a found `.fmod` file and the scope of the folder it comes from.

### Free and internal functions

| Function | Description |
|---|---|
| `bool extensionEsFmod(const std::filesystem::path & ruta)` | Returns `true` if the path's extension is `.fmod`, case-insensitively. |
| `bool versionDelMotor(ModVersion & salida)` | Parses into `salida` the engine's compiled version (`FUNSHI_VERSION_STR`). Returns `false` if it does not have the `X.Y.Z` format. |

## [`Mods/Formato/LectorZip.h`](../../FunshiEngineGL/src/Mods/Formato/LectorZip.h)

### `class LectorZip`

Static read-only access to `.fmod` (ZIP) mod packages: reads an entry into memory or extracts the whole package to a folder, rejecting outright any package with absolute paths, with `..`, or that resolve outside the destination. Does not throw.

| Function | Description |
|---|---|
| `static bool leerEntrada(const std::string & rutaZip,const std::string & nombreEntrada,std::string & contenido,std::string & error)` | Reads the ZIP entry `nombreEntrada` into `contenido`. Returns `false` with `error` if the file is not a readable ZIP, the entry does not exist or it cannot be extracted. |
| `static bool extraerTodo(const std::string & rutaZip,const std::string & directorioDestino,std::string & error)` | First validates all entry paths and then extracts the ZIP under `directorioDestino` (creating it), checking that each resolved target stays inside the folder. Returns `false` with `error` on an unnamed or unsafe entry (without writing anything) or if creation or extraction fails. |
| `static bool esRutaSegura(const std::string & nombreEntrada)` | Returns `true` if the entry name is a non-empty relative path, without a leading separator, without `:` and without `..` components. |

## [`Mods/Formato/LectorZip.cpp`](../../FunshiEngineGL/src/Mods/Formato/LectorZip.cpp)

### `class (anonymous)::LectorZipRAII`

Non-copyable RAII guard that closes a miniz ZIP reader with `mz_zip_reader_end` when it goes out of scope.

| Function | Description |
|---|---|
| `~LectorZipRAII()` | Closes the associated ZIP reader with `mz_zip_reader_end`. |
| `LectorZipRAII(const LectorZipRAII &) = delete` | Deleted copy constructor: `LectorZipRAII` cannot be copied. |
| `LectorZipRAII & operator =(const LectorZipRAII &) = delete` | Deleted copy assignment operator: `LectorZipRAII` cannot be copied. |

### Free and internal functions

| Function | Description |
|---|---|
| `std::string nombreEntrada(mz_zip_archive & zip,mz_uint indice)` | Returns the name of the ZIP entry `indice` as stored (with the `/` separator), or an empty string if it cannot be obtained. |
| `std::vector<std::string> componentes(const std::string & ruta)` | Splits an input path into its components using `/` and `\` as separators, including empty components. |

## [`Mods/Formato/ManifiestoMod.h`](../../FunshiEngineGL/src/Mods/Formato/ManifiestoMod.h)

### `struct DependenciaMod`

Dependency that a mod declares on another: mod id, minimum semver version (empty if there is no requirement), whether it is required, and the relative load order.

### `enum DependenciaMod::Orden`

Load order relative to a dependency: `Ninguno`, `Antes` (the dependency loads first) or `Despues` (the mod loads first).

### `struct ManifiestoMod`

Contents of the `ManifiestoMod.json` that travels at the root of a `.fmod` package: schema version, `Autor.Nombre` id, name, description, author, semver version, license, icon, type, engine version range, binary entry point, dependencies and conflicts. Its parsing validates the schema without throwing.

| Function | Description |
|---|---|
| `static bool parsear(const std::string & json,ManifiestoMod & salida,std::string & error)` | Parses and validates the manifest JSON: requires `esquemaVersion` equal to the current one, the mandatory fields `id`, `nombre`, `version`, `tipo` (only `nativo`) and `puntoEntrada`, and validates the optional ones, the `versionMotor` range, the dependencies and the conflicts. Returns `true` and fills `salida`, or `false` with `error`. |
| `static bool leerDeArchivo(const std::string & ruta,ManifiestoMod & salida,std::string & error)` | Reads the file and parses it with `parsear`. Returns `false` with `error` if it cannot be opened or the manifest is invalid. |

## [`Mods/Formato/ManifiestoMod.cpp`](../../FunshiEngineGL/src/Mods/Formato/ManifiestoMod.cpp)

### Free and internal functions

| Function | Description |
|---|---|
| `bool leerCadenaObligatoria(const Json & objeto,const char * clave,std::string & destino,std::string & error)` | Reads the `clave` field of the JSON object as a non-empty string into `destino`. Returns `false` with a message in `error` if it is missing, is not a string or is empty. |
| `bool leerCadenaOpcional(const Json & objeto,const char * clave,std::string & destino,std::string & error)` | If the `clave` field exists, copies it into `destino` (empty is allowed); returns `false` with `error` if it is not a string. A missing field returns `true`. |
| `bool idConFormatoValido(const std::string & id)` | Returns `true` if the id has the format `Autor.Nombre`: a single dot with both parts non-empty. |
| `bool parsearOrden(const std::string & texto,DependenciaMod::Orden & salida,std::string & error)` | Translates `ninguno`, `antes` or `despues` into the value of `DependenciaMod::Orden`. Returns `false` with `error` for any other text. |
| `bool parsearDependencia(const Json & objeto,std::size_t indice,DependenciaMod & salida,std::string & error)` | Translates and validates a manifest dependency: mandatory `id` with the `Autor.Nombre` format and optional `versionMin` (semver), `requerida` (boolean) and `orden`. Returns `false` with an `error` that indicates the index and the failing field. |

## [`Mods/Formato/ModVersion.h`](../../FunshiEngineGL/src/Mods/Formato/ModVersion.h)

### `class ModVersion`

Minimal semver version with three numeric segments `X.Y.Z`, without prerelease or metadata, with a `valida` flag that only `parsear` sets. It is used to compare mod and engine versions.

| Function | Description |
|---|---|
| `static bool parsear(const std::string & texto,ModVersion & salida)` | Parses an `X.Y.Z` text with exactly three numeric segments and marks it as valid in `salida`. Returns `false` without modifying `salida` if the format does not match. |
| `int comparar(const ModVersion & otra) const` | Compares segment by segment, from most to least significant: returns -1 if this version is lower, 0 if they are equal and 1 if it is higher. |
| `bool satisfaceMinimo(const ModVersion & minimo) const` | Returns `true` if this version is greater than or equal to `minimo`; `false` if either of the two is not valid. |
| `std::string aTexto() const` | Returns the version formatted as `X.Y.Z`. |

### `class RangoVersion`

Version range with an inclusive lower bound and an optional exclusive upper bound, written as `>=X.Y.Z` or `>=X.Y.Z <X.Y.Z`.

| Function | Description |
|---|---|
| `static bool parsear(const std::string & texto,RangoVersion & salida)` | Parses a range of one or two space-separated tokens, `>=X.Y.Z` and optionally `<X.Y.Z`. Returns `false` without modifying `salida` if it does not follow the format. |
| `bool contiene(const ModVersion & version) const` | Returns `true` if the version is greater than or equal to the minimum and, if there is a maximum, strictly lower than it; an invalid range or version returns `false`. |
| `std::string aTexto() const` | Returns the canonical representation of the range, `>=X.Y.Z` followed by ` <X.Y.Z` if it has a maximum. |

## [`Mods/Formato/ModVersion.cpp`](../../FunshiEngineGL/src/Mods/Formato/ModVersion.cpp)

### Free and internal functions

| Function | Description |
|---|---|
| `bool parsearSegmento(const std::string & texto,int & salida)` | Parses an unsigned decimal segment of a version. Returns `false` if it is empty, contains anything that is not a digit or exceeds the maximum of `int`. |
| `std::vector<std::string> separarPorEspacios(const std::string & texto)` | Splits the text by one or more whitespace characters and returns the non-empty tokens in order. |
| `bool quitarPrefijo(const std::string & token,const std::string & prefijo,std::string & resto)` | If the token starts with `prefijo` and has something after it, writes the rest into `resto` and returns `true`; otherwise, returns `false`. |
