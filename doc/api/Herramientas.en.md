# API Reference — Herramientas

[Español](Herramientas.md) · **English** · [Português](Herramientas.pt.md) · [Русский](Herramientas.ru.md) · [Deutsch](Herramientas.de.md) · [日本語](Herramientas.ja.md)

Cross-cutting engine utilities: loading and caching of interface icons, resolution of resource folders relative to the executable, validation of lengths read from binaries, platform-dependent path comparison, portable RTTI type names, material presets and the generic tree traversal for drawing hierarchies with ImGui.

Each file of `FunshiEngineGL/src/` is listed with its classes, structs, unions and enums; under each type, a table lists all of its member functions. Functions that do not belong to a type (free, namespace-level or file-internal) are listed at the end of each file.

## [`Herramientas/IconosGUI/CatalogoIconos.h`](../../FunshiEngineGL/src/Herramientas/IconosGUI/CatalogoIconos.h)

### `class CatalogoIconos`

`IResolutorIconos` implementation that combines an `IReglaIcono` (which file corresponds to each component type) with `IconosGUI` (which loads that file as a texture on demand). It is the component icon resolver consumed by the GUI.

| Function | Description |
|---|---|
| `CatalogoIconos(IconosGUI & iconos,const IReglaIcono & regla)` | Constructs the catalog storing non-owning pointers to the icon manager and the rule. |
| `ImTextureID iconoPara(const std::string & tipo) const override` | Gets from the rule the path of the component type's icon and loads it through `IconosGUI::getIconoComponente`. Returns `ImTextureID_Invalid` if the rule or the manager is missing, if the type has no icon or if the image could not be loaded. |

## [`Herramientas/IconosGUI/IReglaIcono.h`](../../FunshiEngineGL/src/Herramientas/IconosGUI/IReglaIcono.h)

### `class IReglaIcono`

Interface that decides which icon file corresponds to each component type, returning a path relative to the images folder. It is CPU logic without graphics dependencies; `ReglaIconoCatalogo` implements it by querying `CatalogoComponentes`.

| Function | Description |
|---|---|
| `virtual ~IReglaIcono() = default` | Default virtual destructor. |
| `virtual std::string rutaIconoPara(const std::string & tipo) const = 0` | Pure virtual method that returns the path of the component type's icon, relative to the engine's images folder, or an empty string if the type has no icon. |

## [`Herramientas/IconosGUI/IResolutorIconos.h`](../../FunshiEngineGL/src/Herramientas/IconosGUI/IResolutorIconos.h)

### `class IResolutorIconos`

Interface that resolves the icon of a component type to the `ImTextureID` texture that the GUI draws, isolating the inspector from the graphics backend and the icon manager. It is implemented by `CatalogoIconos`.

| Function | Description |
|---|---|
| `virtual ~IResolutorIconos() = default` | Default virtual destructor. |
| `virtual ImTextureID iconoPara(const std::string & tipo) const = 0` | Pure virtual method that returns the texture of the component type's icon, or `ImTextureID_Invalid` if it has no icon or the image could not be loaded. |

## [`Herramientas/IconosGUI/IconosGUI.h`](../../FunshiEngineGL/src/Herramientas/IconosGUI/IconosGUI.h)

### `class IconosGUI`

Manager of the editor's icon textures. Loads the logo on initialization and the rest of the icons (explorer, menu bar, file extensions and components) on demand, caching them as textures of the active graphics backend and handing them to ImGui as `ImTextureID`.

| Function | Description |
|---|---|
| `IconosGUI()` | Default constructor: leaves the manager uninitialized, without a logo and with an empty cache. |
| `~IconosGUI()` | Destroys in the active graphics backend the logo texture and all cached textures, and clears the cache and the failed-icon record. |
| `void init()` | Loads the engine logo (`Logo/FunshiEngineGL_Isotipo_Blanco.png`) and records its dimensions, guaranteeing a minimum height of 1, and marks the manager as initialized. Subsequent calls do nothing. |
| `bool estaInicializado() const` | Returns `true` if `init` has already been called. |
| `ImTextureID getIconoCarpeta() const` | Returns the folder icon texture (`File-Image/folder.png`), loading it on demand. |
| `ImTextureID getIconoArchivo() const` | Returns the generic file icon texture (`File-Image/file.png`), loading it on demand. |
| `ImTextureID getIconoCpp() const` | Returns the C++ source icon texture (`File-Image/cpp.png`), loading it on demand. |
| `ImTextureID getIconoHpp() const` | Returns the C++ header icon texture (`File-Image/hpp.png`), loading it on demand. |
| `ImTextureID getIconoJava() const` | Returns the Java source icon texture (`File-Image/java.png`), loading it on demand. |
| `ImTextureID getIconoGameObject() const` | Returns the inspector's `GameObject` icon texture (`GUI-Image/Inspector/cubo.png`), loading it on demand. |
| `ImTextureID getIconoEscena() const` | Returns the inspector's scene icon texture, loading it on demand. |
| `ImTextureID getIconoLogo() const` | Returns the engine logo texture loaded in `init`, or `ImTextureID_Invalid` if it was not loaded. |
| `ImTextureID getIconoDepuracion() const` | Returns the menu bar's debug button texture, loading it on demand. |
| `ImTextureID getIconoPlay() const` | Returns the menu bar's play button texture, loading it on demand. |
| `ImTextureID getIconoPausa() const` | Returns the menu bar's pause button texture, loading it on demand. |
| `ImTextureID getIconoReset() const` | Returns the menu bar's restart button texture, loading it on demand. |
| `ImTextureID getIconoStop() const` | Returns the menu bar's stop button texture, loading it on demand. |
| `float aspectoLogo() const` | Returns the width/height ratio of the logo, or 1 if it was not loaded. |
| `ImTextureID getIconoPorExtension(const std::string & extension) const` | Returns the icon texture corresponding to the file extension (compared in lowercase): C/C++/Java sources, models, images, audio, fonts, data and archives; `.fnep` uses the logo and an unknown extension uses the generic file icon. |
| `ImTextureID getIconoComponente(const std::string & rutaRelativa)` | Returns the texture of the component icon given by its path relative to the images folder, loading and caching it the first time. |
| `static ImTextureID aImTexture(Rendering::Backend::Handle handle)` | Converts a backend texture handle into the `ImTextureID` used by ImGui, requesting the descriptor from the active backend. Returns `ImTextureID_Invalid` if the handle is invalid or the backend provides no descriptor. |
| `static Rendering::Backend::Handle cargarPNG(const char * nombrePNG)` | Loads a PNG from the images folder as a backend texture, discarding its dimensions; delegates to the overload with width and height. |
| `static Rendering::Backend::Handle cargarPNG(const char * nombrePNG,int * ancho,int * alto)` | Resolves the PNG path with `RutasIconos`, decodes it to RGBA with stb_image, creates a 2D texture with mipmaps in the active backend and writes the width and height. Returns the handle, or `kInvalidHandle` (with a message on `stderr`) if the file does not exist, cannot be decoded or the texture cannot be created. |
| `ImTextureID obtenerIcono(const std::string & rutaRelativa) const` | Returns the texture of the icon at that relative path from the cache; if it is not present, loads and stores it. Paths that fail are remembered so as not to retry them and return `ImTextureID_Invalid`, as does an empty path. |

## [`Herramientas/IconosGUI/ReglaIconoCatalogo.h`](../../FunshiEngineGL/src/Herramientas/IconosGUI/ReglaIconoCatalogo.h)

### `class ReglaIconoCatalogo`

`IReglaIcono` implementation that takes the icon path declared by each component in `CatalogoComponentes`, also accepting the name aliases that the catalog recognizes.

| Function | Description |
|---|---|
| `std::string rutaIconoPara(const std::string & tipo) const override` | Looks up the type in `CatalogoComponentes` and returns the `icono` field of its descriptor, or an empty string if the type is not registered. |

## [`Herramientas/IconosGUI/RutasIconos.h`](../../FunshiEngineGL/src/Herramientas/IconosGUI/RutasIconos.h)

### Free and internal functions

| Function | Description |
|---|---|
| `inline std::string directorioEjecutable()` | Returns the executable's directory with a trailing separator, obtained with `GetModuleFileNameA` on Windows or `/proc/self/exe` on Linux and computed only once. Returns an empty string if it cannot be determined. |
| `inline std::vector<std::string> carpetasRecurso(const std::string & sub)` | Returns the candidate folders for the resource subfolder `sub` (for example `Imagenes` or `Fuentes`) in priority order: first relative to the executable's directory and then to the working directory, with several `../` and `FunshiEngineGL/` prefixes. |
| `inline std::vector<std::string> carpetasImagenes()` | Returns the candidate folders for the `Imagenes` subfolder. |
| `inline std::string resolverRecurso(const std::string & sub,const std::string & nombreRelativo)` | Returns the real path of file `nombreRelativo` within the first candidate folder of `sub` where it exists, trying first the last folder found for that subfolder (mutex-protected cache). Returns an empty string if it exists in none. |
| `inline std::string resolverRuta(const std::string & nombreRelativo)` | Returns the real path of a file relative to the `Imagenes` folder, or an empty string if it does not exist. |
| `inline bool existe(const std::string & nombreRelativo)` | Returns `true` if the file relative to the `Imagenes` folder exists in any of the candidate folders. |

## [`Herramientas/LimitesSerializacion.h`](../../FunshiEngineGL/src/Herramientas/LimitesSerializacion.h)

### Free and internal functions

| Function | Description |
|---|---|
| `inline bool hayContenidoSuficiente(std::istream & in,std::size_t bytes)` | Indicates whether at least `bytes` remain to be read in the stream, measuring the distance to the end with `seekg` and restoring the position. If the stream does not allow knowing it, returns `true`. |
| `template<class T> bool leerLongitud(std::istream & in,T & longitud,std::size_t cota,std::size_t bytesPorElemento,std::size_t minimo=1)` | Reads a length of type `T` from the binary and validates it: it must be between `minimo` and `cota`, and the stream must contain at least `longitud * bytesPorElemento` bytes. Returns `false` if the read fails or the value is invalid, leaving the length at 0 if the read was not completed. |
| `inline bool longitudValida(std::istream & in,std::size_t longitud,std::size_t cota,std::size_t bytesPorElemento)` | Validates an already read length: returns `false` if it is 0 or exceeds `cota`, and otherwise, whether the stream contains enough bytes for `longitud * bytesPorElemento`. |

## [`Herramientas/MaterialPresets.h`](../../FunshiEngineGL/src/Herramientas/MaterialPresets.h)

### Free and internal functions

| Function | Description |
|---|---|
| `static inline void bronze(Material & m)` | Configures the `Material` with the ambient, diffuse, specular and shininess coefficients of bronze. |
| `static inline void copper(Material & m)` | Configures the `Material` with the ambient, diffuse, specular and shininess coefficients of copper. |
| `static inline void chrome(Material & m)` | Configures the `Material` with the ambient, diffuse, specular and shininess coefficients of chrome. |
| `static inline void brass(Material & m)` | Configures the `Material` with the ambient, diffuse, specular and shininess coefficients of brass. |
| `static inline void jade(Material & m)` | Configures the `Material` with the ambient, diffuse, specular and shininess coefficients of jade. |
| `static inline void luz(Material & m)` | Configures the `Material` as a visible light source: ambient, diffuse, specular and shininess at zero and yellow emission `(1, 1, 0)`. |

## [`Herramientas/PathUtils.h`](../../FunshiEngineGL/src/Herramientas/PathUtils.h)

### Free and internal functions

| Function | Description |
|---|---|
| `inline bool esSeparadorPath(char c)` | Indicates whether the character is a path separator for comparing paths: `/` and `\` on Windows, only `/` on the other platforms. |
| `inline bool bytesRutaEquivalentes(char a,char b)` | Indicates whether two path bytes are equivalent: equal, both separators according to `esSeparadorPath` or, on Windows only, equal ignoring case. |
| `inline std::string::size_type indiceSeparadorFinal(const std::string & ruta)` | Returns the index of the last path separator according to `esSeparadorPath`, or `std::string::npos` if the path has none. |
| `inline bool rutaBajo(const std::string & ruta,const std::string & prefijo)` | Indicates whether `ruta` is equal to `prefijo` or lies under it (the prefix matches byte by byte with `bytesRutaEquivalentes` and is followed by a separator), so that `srcA` does not cover `srcAb`. |

## [`Herramientas/TreeGUI/TreeGUI.h`](../../FunshiEngineGL/src/Herramientas/TreeGUI/TreeGUI.h)

### `struct TreeIG::RowResult`

Result returned by the renderer of a tree row: `open` indicates whether the node remained open (and its children must be traversed) and `toggled` whether the user toggled the arrow this frame.

### Free and internal functions

| Function | Description |
|---|---|
| `template<typename T,typename Fn> void forEachChild(TNodo<T> * node,Fn && fn)` | Invokes `fn` on each child of the node by directly walking its internal child list; does nothing if the node has no children. |
| `template<typename T,typename Row,typename OpenSet,typename KeyOf> void drawTreeKeyed(ArbolEnlazado<T> * tree,Position<T> * pos,OpenSet & openState,Row && drawRow,KeyOf && keyOf,bool drawRoot=false)` | Walks the tree in preorder from `pos` and calls `drawRow(elemento, estabaAbierto)` per node, with `PushID` by integer key or pointer, updating `openState` with the key `keyOf(elemento)` when the row is toggled and calling `TreePop` on open nodes. The root is treated as a container except with `drawRoot`; skips null elements. |
| `template<typename T,typename Row> void drawTree(ArbolEnlazado<T> * tree,Position<T> * pos,OpenState & openNodes,Row && drawRow)` | Draws the tree with `drawTreeKeyed` using each element's pointer as the collapse key. |

## [`Herramientas/TypeUtils.h`](../../FunshiEngineGL/src/Herramientas/TypeUtils.h)

### Free and internal functions

| Function | Description |
|---|---|
| `std::string demangle(const char * name)` | Returns the readable name of an RTTI type name: on GCC/Clang it uses `abi::__cxa_demangle` (or the original name if it fails) and on MSVC it removes the class-key prefix. |
| `std::string nombreSimpleTipo(const std::string & nombre)` | Returns the simple, portable name of a type: demangles it with `demangle`, removes the class-key prefix and keeps the last component after `::`. Accepts raw `typeid` names or already persisted ones. |
| `const std::string & nombreSimpleTipo(const std::type_info & tipo)` | Returns the simple name of the type described by `type_info`, the same one `nombreSimpleTipo` gives for its `name()`. It computes it only once per type and stores it in a thread-safe global cache; later queries return a reference to the stored name, valid for the whole execution, without demangling or copying. |

## [`Herramientas/TypeUtils.cpp`](../../FunshiEngineGL/src/Herramientas/TypeUtils.cpp)

### `struct (anonymous)::CacheNombresTipo`

Global cache of simple type names: a `std::shared_mutex` and a map from the raw `typeid()` name to the simple name. It is never destroyed, so it can be queried while the program shuts down.

### `struct (anonymous)::EntradaAtajoNombre`

Entry of the per-thread shortcut of `nombreSimpleTipo`: the address of the `type_info`, the raw name stored in the global cache and the simple name. The shortcut is a 64-entry `thread_local` array indexed by the address of the `type_info`; each hit is confirmed by comparing the raw name.

### Free and internal functions

| Function | Description |
|---|---|
| `void quitarPrefijoClassKey(std::string & nombre)` | Removes from the start of the name the first class-key prefix it finds (`class `, `struct `, `union ` or `enum `), modifying the received string. |
| `CacheNombresTipo & cacheNombresTipo()` | Returns the global type-name cache, created on first use and never destroyed. |
| `const std::pair<const std::string,std::string> & buscarOCalcularNombre(const std::type_info & tipo)` | Looks the type up in the global cache by its raw name under a read lock; if it is not there, computes its simple name and inserts it under a write lock. Returns the (raw name, simple name) entry, whose references are stable. |
