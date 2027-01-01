# API Reference — Objetos

[Español](Objetos.md) · **English** · [Português](Objetos.pt.md) · [Русский](Objetos.ru.md) · [Deutsch](Objetos.de.md) · [日本語](Objetos.ja.md)

The engine's scene objects: `GameObject` and its variants, its runtime identifier, unique names and the tag registry. Includes deep copying of objects and components through their binary serialization, the component clipboard, and prefabs with their library, which save and reinstantiate object subtrees.

Each file of `FunshiEngineGL/src/` is listed with its classes, structs, unions and enums; under each type, a table lists all of its member functions. Functions that do not belong to a type (free, namespace-level or file-internal) are listed at the end of each file.

## Files at the root of `Objetos/`

### [`Objetos/ClonadorObjetos.h`](../../FunshiEngineGL/src/Objetos/ClonadorObjetos.h)

#### `class ClonadorObjetos`

Static utility for deep-copying objects and components through the binary serialization and deserialization cycle of each component. It does not insert anything into the scene: it returns the copies with their destination parent for the caller to insert.

| Function | Description |
|---|---|
| `static std::vector<std::pair<std::unique_ptr<GameObject>,GameObject * >> clonar(GameObject * original,GameObject * padre,std::vector<std::string> tomados)` | Clones `original` and its entire subtree, and returns in preorder pairs (copy, target parent), where the root hangs from `padre`. `tomados` are the taken names, to which the assigned ones are added so that each copy has a unique name; returns an empty vector if `original` is null. |
| `static std::unique_ptr<Component> clonarComponente(Component * origen,GameObject & destino)` | Clones a single component for `destino` without adding it to the object. Returns `nullptr` if the component is a `Transform`, if its type has no factory or if deserialization fails. |
| `static std::string nombreLibre(const std::string & base,std::vector<std::string> & tomados)` | Returns `base` if it is not in `tomados`, or the first free variant `base 1`, `base 2`, etc., and adds it to `tomados`. Returns an empty string if `base` is empty. |

### [`Objetos/ClonadorObjetos.cpp`](../../FunshiEngineGL/src/Objetos/ClonadorObjetos.cpp)

#### Free and internal functions

| Function | Description |
|---|---|
| `std::unique_ptr<Component> clonarComponenteInterno(Component * origen,GameObject & destino,bool permitirTransform)` | Clones a component by writing its binary serialization to memory and reading it into a new component created with `ComponentFactory` for `destino`. A `Transform` is skipped unless `permitirTransform` is `true`, in which case the data is loaded onto the existing `Transform` and `nullptr` is returned; also returns `nullptr` if the type has no factory or reading fails. |
| `bool copiarComponente(GameObject * destino,Component * origen)` | Copies a component to the target object: for `Transform` it overwrites the existing one and for the rest it adds the clone to the object. Returns `false` if any pointer is null or it could not be cloned. |
| `void clonarNodo(GameObject * original,GameObject * padre,std::vector<std::string> & tomados,std::vector<std::pair<std::unique_ptr<GameObject>,GameObject * >> & salida)` | Creates a copy of `original` with its tag, state, a free name and copies of its components, adds it to `salida` along with `padre` and repeats recursively for each child `GameObject`, with the copy as parent. |

### [`Objetos/GameObject.h`](../../FunshiEngineGL/src/Objetos/GameObject.h)

#### `class GameObject`

Scene game object: an `Entity` with components and a hierarchy of children to which it adds an identifier, a name of up to 255 bytes, active state, size, tag, unsaved changes flag and a unique runtime `ObjetoHandle`. Serializes its own attributes in the scene binary, updates its scripts and components every frame, and compares itself with other objects by the distance of its position.

| Function | Description |
|---|---|
| `explicit GameObject(Entity * origin)` | Creates the object as a child of the entity `origin`, assigns it a new runtime handle and registers its `Untagged` tag. |
| `GameObject()` | Creates the object without a parent, assigns it a new runtime handle and registers its `Untagged` tag. |
| `const char * getName() const` | Returns the object's name as a null-terminated string. |
| `bool setName(std::string_view nuevoNombre)` | Copies `nuevoNombre` into the name buffer; if it does not fit in 255 bytes it truncates it, reports it on the error output and returns `false`. |
| `int compareTo(GameObject * other) override` | Compares the objects by the distance of their positions from the origin: returns -1 if this one is closer, 1 if it is farther and 0 if they are equal or either has no `Transform`. |
| `float distanciaA(GameObject * other)` | Returns the Euclidean distance between the positions of both objects, or `FLT_MAX` if either has no `Transform`. |
| `void setId(int id)` | Assigns the object's identifier. |
| `void setState(bool state)` | Enables or disables the object. |
| `void setTam(int tam)` | Assigns the object's size value. |
| `void setColor(color cor)` | Assigns the color to the object's `Color` component, if it has one. |
| `const float * getColor(float * & arr,int tam)` | Returns the color vector of the `Color` component; the parameters are not used and the object must have that component. |
| `~GameObject() = default` | Default destructor. |
| `Color * getColor()` | Returns the object's `Color` component, or `nullptr` if it does not have one. |
| `int getId()` | Returns the object's identifier. |
| `bool getState()` | Returns the object's own active state. |
| `bool estaActivoEnJerarquia() const` | Returns `true` if the object and all its `GameObject` ancestors are active, walking up to 256 levels. |
| `int getTam()` | Returns the object's size value. |
| `const std::string & getTag() const` | Returns the object's tag. |
| `void setTag(std::string tag)` | Assigns the tag (`Untagged` if empty), increments the global revision counter if it changed and registers it in `TagRegistry`. |
| `static std::uint64_t revisionEtiquetas()` | Returns the global counter that increases every time the tag of any `GameObject` changes. |
| `ObjetoHandle getHandle() const` | Returns the object's runtime handle. |
| `bool isDirty() const` | Returns `true` if the object has unsaved changes. |
| `void setDirty(bool sucio)` | Marks or unmarks the object as modified since the last save. |
| `std::uint32_t serializeFlags() const override` | Returns the extended-name flag if the name exceeds 24 bytes, or 0 otherwise. |
| `void serializeLocalAtributes() override` | Writes to the binary the state, the identifier, the size and the name truncated to 24 bytes, then the components, the `TAG1` tag block and, if the name is longer, the `NAM1` block with the full name. |
| `void deserializeLocalAtributes() override` | Reads from binary the state, the identifier, the size, the short name and the components; then reads the `TAG1` tag if it exists (setting a failure on the stream if it is invalid) and, in format 2 or higher, the full name from the `NAM1` block. |
| `virtual void update(float deltaTime)` | If the object is active in the hierarchy, synchronizes the `RigidBody` from physics and iterates over the components, calling `actualizar` on the scripts and `onUpdate` on all of them. |
| `bool saveEntity(std::string filename) override` | Serializes the object to the file `ObjectN<id>.db` within the `filename` folder. Returns `false` if it could not be opened or written. |
| `bool loadEntity(std::string filename) override` | Reads the object from the file `ObjectN<id>.db` in the `filename` folder. Returns `false` if the file could not be opened. |
| `bool saveEntity(std::ostream & salida)` | Writes to `salida` the same bytes that `saveEntity(filename)` leaves in `ObjectN<id>.db`. Returns `false` if the stream is not in a good state at the start or ends up failed. |
| `bool loadEntity(std::istream & entrada)` | Reads the object from `entrada` just like `loadEntity(filename)` from its file. Returns `false` if the stream is not in a good state at the start. |

### [`Objetos/GameObject.cpp`](../../FunshiEngineGL/src/Objetos/GameObject.cpp)

#### Free and internal functions

| Function | Description |
|---|---|
| `std::size_t longitudSeguraNombre(const char * buf,std::size_t capacidad)` | Returns the length of the name stored in a fixed-size buffer up to the first null character, or `capacidad - 1` if it does not find it. |
| `ObjetoHandle asignarHandleRuntime()` | Returns a new `ObjetoHandle` taken from a global atomic counter that starts at 1. |
| `std::uint64_t & contadorRevisionEtiquetas()` | Returns a reference to the static tag revision counter, which starts at 1. |

### [`Objetos/GameObjectFactory.h`](../../FunshiEngineGL/src/Objetos/GameObjectFactory.h)

#### `class GameObjectFactory`

Static factory of scene objects that creates `SimpleObject` instances with a name that is not repeated in the given scene tree.

| Function | Description |
|---|---|
| `static std::unique_ptr<GameObject> createSimpleObject(const GameObject * raiz=nullptr)` | Creates a `SimpleObject` with the default name `Objeto N`, choosing the first free number in the tree of `raiz`. |
| `static std::unique_ptr<GameObject> createSimpleObject(const GameObject * raiz,const std::string & nombre)` | Creates a `SimpleObject` with `nombre`; if it is in use in the tree of `raiz` it appends a numeric suffix starting at 2, and if it is empty it uses the default name `Objeto N`. |
| `static std::unique_ptr<GameObject> createSimpleObjectSinNombre(const GameObject * raiz)` | Creates an unnamed `SimpleObject`, for callers that name it right away, and advances the `Objeto N` counter just like `createSimpleObject(raiz)`, so later default names do not change. |

### [`Objetos/NombreUnico.h`](../../FunshiEngineGL/src/Objetos/NombreUnico.h)

#### `struct NombresUnicos::SufijosEnUso`

Which names of the form `base` and `base N` are taken: whether the bare base is in use and the numbers N in use.

| Function | Description |
|---|---|
| `void anotar(const char * nombre,const std::string & baseBuscada)` | Marks the base as taken if `nombre` equals `baseBuscada`, or adds its number if `nombre` is `baseBuscada N`; ignores empty names. |
| `int primerLibreDesde(int desde)` | Sorts the numbers in use and returns the first N greater than or equal to `desde` whose `base N` is free. |

#### Free and internal functions

| Function | Description |
|---|---|
| `inline void recolectar(const GameObject * nodo,std::vector<std::string> & nombres)` | Adds to `nombres` the non-empty names of `nodo` and its entire subtree. |
| `inline std::vector<std::string> enUso(const GameObject * raiz)` | Returns all non-empty names in the tree of `raiz`, which may be null. |
| `inline std::string porDefecto(const std::string & base,int & contador,const GameObject * raiz)` | Returns the first name `base N` that is not in use in the tree of `raiz`, starting to try from `contador`, and updates `contador` with the chosen number. |
| `inline bool sufijoNumerico(const char * nombre,const std::string & base,int & sufijo)` | Returns `true` if `nombre` is exactly `base`, a space and a number greater than or equal to 1 written as `std::to_string` writes it (without sign or leading zeros), and stores that number in `sufijo`. |
| `inline void anotarSubarbol(const GameObject * nodo,const std::string & base,SufijosEnUso & uso)` | Records in `uso` the names of `nodo` and its whole subtree that are `base` or `base N`, without copying them. |
| `inline void avanzarContador(const std::string & base,int & contador,const GameObject * raiz)` | Leaves `contador` at the same value as `porDefecto(base, contador, raiz)`, the first free `base N` from `contador`, without building the name or copying the tree's names. |

### [`Objetos/ObjetoEscena.h`](../../FunshiEngineGL/src/Objetos/ObjetoEscena.h)

#### `class ObjetoEscena`

Structural root object of each scene: a `SimpleObject` named `Scene` from which all the scene's entities hang and which is created with a `PropiedadesEscena` component.

| Function | Description |
|---|---|
| `void init()` | Assigns the name `Scene` and adds a `PropiedadesEscena` component. |
| `explicit ObjetoEscena(Entity * origin)` | Creates the root object as a child of `origin` and initializes it with `init`. |
| `ObjetoEscena()` | Creates the root object without a parent and initializes it with `init`. |

### [`Objetos/ObjetoHandle.h`](../../FunshiEngineGL/src/Objetos/ObjetoHandle.h)

#### `struct ObjetoHandle`

Immutable, increasing runtime identifier of a `GameObject`; it is neither serialized nor reused. The value 0 represents an invalid handle.

| Function | Description |
|---|---|
| `bool valido() const` | Returns `true` if the handle value is nonzero. |
| `explicit operator bool() const` | Explicit conversion to `bool`: `true` if the handle is valid. |
| `bool operator ==(const ObjetoHandle & otro) const` | Returns `true` if both handles have the same value. |
| `bool operator !=(const ObjetoHandle & otro) const` | Returns `true` if the handles have different values. |

### [`Objetos/PortapapelesComponente.h`](../../FunshiEngineGL/src/Objetos/PortapapelesComponente.h)

#### `class PortapapelesComponente`

Global in-memory clipboard for copying and pasting components between objects or scenes: stores the canonical type and a serialized binary copy, without retaining pointers to the source component. Allows pasting as a new component following the catalog rules or overwriting the values of an existing one of the same type.

| Function | Description |
|---|---|
| `static PortapapelesComponente & instancia()` | Returns the single instance of the clipboard. |
| `bool copiar(Component & componente)` | Stores the canonical type and the binary serialization of the component. Returns `false` if the type is root-only or the serialization fails or is empty. |
| `bool tieneDatos() const` | Returns `true` if there is a copied type and data. |
| `const std::string & tipo() const` | Returns the canonical type of the copied component. |
| `const std::vector<char> & bytes() const` | Returns the bytes of the copied serialization. |
| `void limpiar()` | Empties the clipboard's type and data. |
| `static bool capturarBytes(Component & componente,std::vector<char> & salida)` | Serializes the component into `salida`; returns `false` if it fails or the result is empty. |
| `static bool aplicarBytes(Component & componente,GameObject & destino,const std::vector<char> & datos)` | Loads `datos` into the component and calls `onLoaded` with `destino`; if it is a collider it preserves the target object's `Transform`. Returns `false` if the data is empty or the read fails. |
| `bool puedePegarComoNuevo(const GameObject & destino) const` | Returns `true` if there is data and the catalog allows adding that type to `destino` (it is not root-only, has a factory, respects uniqueness and meets the prerequisite). |
| `bool coincideTipo(const Component & destinoComp) const` | Returns `true` if there is data and `destinoComp` has the same canonical type as the copied one. |
| `std::unique_ptr<Component> crearCopiaPara(GameObject & destino) const` | Creates a new component of the copied type for `destino` and loads the data into it; returns `nullptr` if it cannot be pasted as new or creation or loading fails. |
| `bool pegarValoresEn(Component & destinoComp,GameObject & destinoObj) const` | Overwrites the values of `destinoComp` with the copied data if it is of the same type; returns `false` otherwise or if the load fails. |

### [`Objetos/PortapapelesComponente.cpp`](../../FunshiEngineGL/src/Objetos/PortapapelesComponente.cpp)

#### `struct (anonymous)::EstadoTransform`

Copy of the position, rotation, scale and flags of a `Transform` used to preserve it when pasting values into a collider.

#### Free and internal functions

| Function | Description |
|---|---|
| `EstadoTransform guardarTransform(const Transform * t)` | Saves the position, rotation, scale and flags of a `Transform` into an `EstadoTransform`; if the pointer is null it returns it marked as not valid. |
| `void restaurarTransform(Transform * t,const EstadoTransform & s)` | Restores the saved values into the `Transform`, if both are valid. |
| `std::string tipoCanonico(const std::string & tipoCrudo)` | Returns the canonical name of the component type according to `CatalogoComponentes`, or the simple type name if it is not cataloged. |

### [`Objetos/Prefab.h`](../../FunshiEngineGL/src/Objetos/Prefab.h)

#### `class Prefab`

Prefab: subtree of `GameObject` instances saved in a binary `.prefab` file (`PREB` header and version) that can be instantiated several times. Stores the properties, components and children of each object and, on reinstantiation, creates new objects that keep names and tags with identifiers reassigned by the scene.

| Function | Description |
|---|---|
| `explicit Prefab(const std::string & nombre)` | Creates the prefab with that name and sets its path to `Prefabs/<nombre>.prefab` under the assets root, creating the folder if it does not exist. |
| `static std::unique_ptr<Prefab> desdeArchivo(const std::string & ruta)` | Creates a prefab associated with a specific file; its name is the file name without extension. |
| `~Prefab() = default` | Default destructor. |
| `bool guardarDesdeObjeto(GameObject * raiz,EditorController * editor)` | Writes the header and the subtree of `raiz` to the prefab file; `editor` is not used. Returns `false` if the file does not open or the write fails. |
| `GameObject * instanciar(EditorController * editor,GameObject * padre=nullptr)` | Deserializes the subtree and inserts it into the scene with `EditorController::createGameObject` under `padre`, refreshing the rigid bodies; returns the root of the instance or `nullptr` if there is no editor or the file could not be read. |
| `std::vector<std::pair<std::unique_ptr<GameObject>,GameObject * >> deserializarNodos(GameObject * padre=nullptr,AssetManager * assets=nullptr) const` | Reads the prefab file and returns the subtree's objects in preorder as (object, parent) pairs, without inserting them into the scene; returns an empty vector if the file does not exist, the header is not valid or the data is corrupted. |
| `const std::string & getNombre() const` | Returns the prefab's name. |
| `const std::string & getRutaArchivo() const` | Returns the path of the prefab file. |
| `bool existeArchivo() const` | Returns `true` if the prefab file exists on disk. |
| `static bool validarArchivo(const std::string & ruta)` | Checks the header of a prefab file (magic number and version between 1 and the current one) and reads the next 32-bit integer, requiring it not to be 0. Returns `false` if the file does not open or does not meet those conditions. |
| `std::string rutaParaNombre(const std::string & nombre) const` | Returns the path `Prefabs/<nombre>.prefab` within the assets root, creating the `Prefabs` folder if it does not exist. |

### [`Objetos/Prefab.cpp`](../../FunshiEngineGL/src/Objetos/Prefab.cpp)

#### `struct (anonymous)::GameObjectProps`

Properties of a `GameObject` read from a prefab file: state, identifier, size, name and tag.

#### Free and internal functions

| Function | Description |
|---|---|
| `void escribirGameObjectProps(GameObject * obj,std::ofstream & out)` | Writes to the stream the state, the identifier, the size, the name truncated to 24 bytes, the `TAG1` tag block and the `NAM1` block with the full name. |
| `GameObjectProps leerGameObjectProps(std::ifstream & in,std::uint32_t versionPrefab)` | Reads the properties of an object written by `escribirGameObjectProps`; if the tag block is not valid it uses `Untagged` and rewinds the stream, and only in version 3 or higher reads the full name from `NAM1`. |
| `std::string obtenerNombreComponente(const Component * comp)` | Returns the simple name of the component's dynamic type, without namespace or class prefix. |
| `void escribirArbol(GameObject * obj,std::ofstream & out)` | Recursively writes an object to the stream: its properties, the component count, each component with its type name, its size in bytes and its data, and then the count of child `GameObject` instances and each of them. |
| `bool leerArbolDiferido(std::ifstream & in,GameObject * padre,std::uint32_t versionPrefab,AssetManager * assets,std::vector<std::pair<std::unique_ptr<GameObject>,GameObject * >> & salida)` | Recursively reads an object from the stream and creates it as a `SimpleObject` with identifier 0 without inserting it into the scene; creates the components with `ComponentFactory` (skips those of unknown type since version 2) and adds the (object, parent) pair to `salida` in preorder. Returns `false` if the data is invalid or truncated. |

### [`Objetos/PrefabLibrary.h`](../../FunshiEngineGL/src/Objetos/PrefabLibrary.h)

#### `class PrefabLibrary`

Library of the prefabs in the `Prefabs` folder of the assets root: keeps a cache by name and another by canonical path, and allows reloading, creating, getting, listing, deleting and renaming prefabs.

| Function | Description |
|---|---|
| `explicit PrefabLibrary() = default` | Default constructor: creates the library with empty caches. |
| `~PrefabLibrary() = default` | Default destructor: releases the cached prefabs. |
| `void recargar()` | Empties the caches and registers a prefab for each `.prefab` file in the prefabs folder; if the folder does not exist it does not create it. |
| `void limpiar()` | Releases all entries of the by-name and by-path caches. |
| `Prefab * crearPrefab(const std::string & nombre,GameObject * raiz,EditorController * editor)` | Saves a new prefab from `raiz` and adds it to the cache, appending a numeric suffix to the name if it already exists. Returns `nullptr` if `raiz` is null or is the scene root, or if saving fails. |
| `Prefab * obtener(const std::string & nombre)` | Returns the prefab with that name from the cache or, if its file exists and is valid, registers it and returns it; returns `nullptr` if it does not exist or the file is not valid. |
| `Prefab * obtenerPorRuta(const std::string & ruta)` | Returns the prefab of a specific file using the canonical path as the cache key; if it is not cached it validates the file and registers it. Returns `nullptr` if the file does not exist or is not valid. |
| `std::vector<std::string> listarNombres() const` | Returns the names of the prefabs in the by-name cache. |
| `bool borrar(const std::string & nombre)` | Deletes the `.prefab` file if it exists and removes the prefab from the cache; always returns `true`. |
| `bool renombrar(const std::string & viejoNombre,const std::string & nuevoNombre)` | Renames the prefab file and moves its cache entry to the new name. Returns `false` if the new name is already cached or the original file does not exist. |
| `std::string directorioPrefabs() const` | Returns the path of the `Prefabs` folder inside the assets root. |

### [`Objetos/SimpleObject.h`](../../FunshiEngineGL/src/Objetos/SimpleObject.h)

#### `class SimpleObject`

`GameObject` without geometry of its own that only contains components (for example `Transform`, lights or grids); it is the class of the objects created by `GameObjectFactory` and the base of `ObjetoEscena`.

| Function | Description |
|---|---|
| `explicit SimpleObject(Entity * origin)` | Creates the object as a child of the entity `origin`. |
| `SimpleObject()` | Creates the object without a parent. |

### [`Objetos/TagRegistry.h`](../../FunshiEngineGL/src/Objetos/TagRegistry.h)

#### `class TagRegistry`

Static registry of the set of known tags, sorted alphabetically, which starts from a default set (`Untagged`, `gameObject`, `camara`, etc.).

| Function | Description |
|---|---|
| `static void registrar(const std::string & tag)` | Adds the tag to the set if it is not empty. |
| `static std::vector<std::string> registrados()` | Returns the registered tags in alphabetical order. |
| `static void reiniciarPorDefecto()` | Resets the tag set to the default values. |
| `static std::set<std::string> & tags()` | Returns the static set of tags, initialized with the default values the first time. |

## Objetos/Componentes/Audio

Audio components attached to a `GameObject`. `AudioSource` plays a global or spatial sound effect and `Musica` maintains an ordered list of tracks that the engine plays with crossfading; both store file paths and delegate playback to the `AudioEngine` that the scene injects into them in play mode.

### [`Objetos/Componentes/Audio/AudioSource.h`](../../FunshiEngineGL/src/Objetos/Componentes/Audio/AudioSource.h)

#### `class AudioSource`

Sound source component: stores the clip path, the volume, the loop, autoplay on entering play, and whether the sound is global (2D) or spatial (3D). Plays and stops the clip through the injected `AudioEngine` and, if it is spatial, updates the sound position with that of the object every frame.

| Function | Description |
|---|---|
| `void serializeComponent(std::ostream * file) override` | Writes the component in binary: `AUD1` header with version and payload length, the clip path relative to the project's assets root, the volume and the loop, autoplay and spatial flags. Does nothing if the stream is not valid. |
| `void deserializeComponent(std::istream * file) override` | Reads the component from binary, accepting the format with the `AUD1` header and the headerless format, and converts the path to absolute. Sets `failbit` if the header or the path length is invalid; in the headerless format, if the spatial flag is missing, it leaves it at `false`. |
| `AudioSource() = default` | Default constructor: no clip, volume 1, no loop, no autoplay, global sound, and no engine. |
| `void setMotor(AudioEngine * m)` | Assigns the non-owning `AudioEngine` that the component uses for playback. |
| `AudioEngine * getMotor() const` | Returns the assigned `AudioEngine`, or `nullptr` if there is none. |
| `const std::string & getRutaClip() const` | Returns the absolute path of the audio file. |
| `void setRutaClip(std::string ruta)` | Assigns the audio file path. |
| `float getVolume() const` | Returns the clip's volume. |
| `void setVolume(float v)` | Assigns the clip's volume, which is applied on the next playback. |
| `bool isLoop() const` | Returns whether the clip plays in a loop. |
| `void setLoop(bool b)` | Indicates whether the clip is played in a loop. |
| `bool isReproduccionAutomatica() const` | Returns whether the clip plays automatically when entering play. |
| `void setReproduccionAutomatica(bool b)` | Indicates whether the clip plays automatically when entering play. |
| `bool isEspacial() const` | Returns `true` if the sound is spatial (3D) and `false` if it is global (2D). |
| `void setEspacial(bool b)` | Chooses between spatial sound (3D, `true`) and global sound (2D, `false`). |
| `void onUpdate(GameObject & owner,float deltaTime) override` | If the sound is spatial and is playing, sends to the engine the current global position of `owner` for the current handle; otherwise it does nothing. It only queues the position if it changed since the last one sent for the same handle and engine; after each `reproducir` or `detener` the next one is always sent. |
| `void reproducir()` | Stops the previous playback and queues in the engine the playback of the clip with the configured volume and loop, storing the returned handle. If no engine is assigned it writes a warning to `std::cerr` and does not play. |
| `void detener()` | Stops in the engine the sound of the current handle, if any, and marks the component as not playing. |
| `bool isReproduciendo() const` | Returns `true` if the last playback obtained a valid handle and has not been stopped from the component. |

### [`Objetos/Componentes/Audio/AudioSource.cpp`](../../FunshiEngineGL/src/Objetos/Componentes/Audio/AudioSource.cpp)

#### Free and internal functions

| Function | Description |
|---|---|
| `bool siguenBytesDeOtroBloqueLegacy(std::istream & file)` | When reading an `AudioSource` in the headerless binary format, inspects the following bytes without consuming them and returns `true` if they belong to another block (the `TAG1` tag marker or a length of 3 to 64 followed by an uppercase letter, like the name of another component). Always restores the stream position. |

### [`Objetos/Componentes/Audio/Musica.h`](../../FunshiEngineGL/src/Objetos/Componentes/Audio/Musica.h)

#### `class Musica`

Music player component: stores the ordered list of track paths, the volume, the crossfade duration, autoplay on entering play, and whether the playlist repeats. Hands the list to the injected `AudioEngine`, which moves from track to track with a crossfade.

| Function | Description |
|---|---|
| `void serializeComponent(std::ostream * file) override` | Writes the component in binary: `MUS1` header with version and payload length, the number of tracks and each path relative to the project's assets root, the volume, the fade duration and the autoplay and repeat flags. Does nothing if the stream is not valid. |
| `void deserializeComponent(std::istream * file) override` | Empties the list and reads the component from binary, accepting the format with a header and the headerless format, and converts each path to absolute. Sets `failbit` if the header, the track count or any path length exceeds the serialization limits. |
| `Musica() = default` | Default constructor: empty list, volume 1, 2-second fade, autoplay and repeat enabled, no engine. |
| `void setMotor(AudioEngine * m)` | Assigns the non-owning `AudioEngine` that the component uses for playback. |
| `AudioEngine * getMotor() const` | Returns the assigned `AudioEngine`, or `nullptr` if there is none. |
| `const std::vector<std::string> & getRutas() const` | Returns the list of track paths in playback order. |
| `void setRutas(std::vector<std::string> nuevas)` | Replaces the list of track paths. |
| `void anadirRuta(std::string ruta)` | Appends `ruta` to the end of the list; ignores empty paths. |
| `void quitarRuta(std::size_t indice)` | Removes the track at `indice`; does nothing if the index is out of range. |
| `void moverRuta(std::size_t desde,std::size_t hasta)` | Moves the track from position `desde` to position `hasta`; does nothing if they are equal or either is out of range. |
| `float getVolume() const` | Returns the music volume. |
| `void setVolume(float v)` | Assigns the music volume. |
| `float getDuracionFundido() const` | Returns the duration in seconds of the crossfade between tracks. |
| `void setDuracionFundido(float d)` | Assigns the duration in seconds of the crossfade between tracks. |
| `bool isReproduccionAutomatica() const` | Returns whether the music starts automatically when entering play. |
| `void setReproduccionAutomatica(bool b)` | Indicates whether the music starts automatically when entering play. |
| `bool isRepetirLista() const` | Returns whether playback goes back to the first track when the last one ends. |
| `void setRepetirLista(bool b)` | Indicates whether, after the last track finishes, playback returns to the first. |
| `void reproducir()` | Hands the engine the full track list with the repeat option and starts the first one with the configured volume and fade; does nothing without an engine or with an empty list. |
| `void detener()` | Asks the engine to stop the music with a fade-out of the configured duration; does nothing without an engine. |

## Objetos/Componentes/Colliders

Collision components attached to a `GameObject`. The abstract base `Collider` maintains the radius, a local offset transform, the wireframe color, the contacts and the Bullet shape built on demand; each derived class (sphere, box, capsule, mesh, terrain and tilemap) creates its concrete `btCollisionShape` and draws its wireframe. `TiposShapeBullet` identifies Bullet shapes without RTTI.

### [`Objetos/Componentes/Colliders/CapsuleCollider.h`](../../FunshiEngineGL/src/Objetos/Componentes/Colliders/CapsuleCollider.h)

#### `class CapsuleCollider`

Capsule-shaped collider: a cylinder of `altura` with a hemisphere of `radio` at each end, oriented along a local X, Y or Z axis. Creates the `btCapsuleShape` corresponding to the axis and serializes height and axis in its own block after the `Collider` data.

| Function | Description |
|---|---|
| `CapsuleCollider(float radio,float altura,Transform * transformOfDadObject,GameObject * owner=nullptr)` | Creates the capsule with the given radius, the cylinder height clamped to a minimum of 0, the parent transform and the owner; the initial axis is Y. |
| `float getAltura() const` | Returns the height of the cylindrical section, not counting the hemispheres. |
| `void setAltura(float altura)` | Assigns the cylinder height, clamped to a minimum of 0, and invalidates the collision shape if it changed; ignores non-finite values. |
| `int getEje() const` | Returns the capsule's local axis (0 = X, 1 = Y, 2 = Z). |
| `void setEje(int eje)` | Assigns the local axis clamped to the range 0 to 2 and invalidates the collision shape if it changed. |
| `void mediaCaja(float salida[3]) const` | Writes into `salida` the half-extents of the local box containing the capsule: the radius on the transverse axes and radius plus half height on the capsule's axis. |
| `std::unique_ptr<btCollisionShape> createCollisionShape() override` | Creates a `btCapsuleShapeX`, `btCapsuleShape` or `btCapsuleShapeZ` according to the axis, with the current radius and height. |
| `void dibujarCollider(const float color[4]) override` | Draws the capsule's wireframe at its global transform with the given color, or green if null: the circles at the ends of the cylinder, the outline in the two planes containing the axis and the side lines, in a single line batch. |
| `void serializeComponent(std::ostream * fileNamePathContentObject) override` | Writes the `Collider` data and then its own block with marker, version, height and axis. |
| `void deserializeComponent(std::istream * fileNamePathContentObject) override` | Reads the `Collider` data and then the capsule's own block, applying height and axis with their setters. Sets `failbit` if the block's marker or version is not valid. |

#### `enum CapsuleCollider::Eje`

Local axis of the capsule: `EjeX` (0), `EjeY` (1) or `EjeZ` (2).

### [`Objetos/Componentes/Colliders/Collider.h`](../../FunshiEngineGL/src/Objetos/Componentes/Colliders/Collider.h)

#### `class Collider`

Abstract base collision component. Owns its Bullet shape, created only once on demand by `createCollisionShape`, a local offset transform relative to the owner, and a line batch for the wireframe; it also stores the radius, the visibility in the scene, an optional color and the list of colliders in contact. Derived classes implement `createCollisionShape` and `dibujarCollider`.

| Function | Description |
|---|---|
| `LineBatch & obtenerWireBatch()` | Returns the wireframe line batch, creating it the first time with the active render backend; requires a live graphics context. |
| `void serializeComponent(std::ostream * fileNamePathContentObject) override` | Writes marker and version (2 if there is a custom color, 1 otherwise), the visibility in the scene, the radius, the parent transform and the local transform and, in version 2, the flag and the four color channels. |
| `void deserializeComponent(std::istream * fileNamePathContentObject) override` | Resets the color and reads the data written by `serializeComponent`, also accepting the unmarked format (in that case visibility is left at `false`). Sets `failbit` if the version is not valid and leaves the local transform gizmo disabled. |
| `virtual std::unique_ptr<btCollisionShape> createCollisionShape() = 0` | Pure virtual method: each derived class builds and returns its concrete Bullet shape. |
| `Collider(float radio,Transform * transformOfDadObject,GameObject * owner=nullptr)` | Stores the radius, the parent transform and the owner, creates an identity local transform with the gizmo disabled, and leaves the default color green. |
| `virtual void setRadio(float radio)` | Assigns the radius and invalidates the collision shape if it is positive and different from the current one; otherwise does nothing. |
| `virtual float getRadio()` | Returns the collider's radius. |
| `Transform * getDadTransform()` | Returns the parent object's transform received at construction (non-owning). |
| `Transform * getTransform()` | Returns the collider's local offset transform, which it owns. |
| `GameObject * getOwner() const` | Returns the owner `GameObject` (non-owning), or `nullptr` if it has none. |
| `bool estaVisibleEnEscena() const` | Returns whether the collider's wireframe is shown in the scene. |
| `void setVisibleEnEscena(bool visible)` | Indicates whether the collider's wireframe is shown in the scene. |
| `bool tieneColorPersonalizado() const` | Returns whether the collider uses a custom wireframe color. |
| `void setColorPersonalizado(bool activo)` | Enables or disables the use of the custom wireframe color. |
| `const float * getColor() const` | Returns a read-only pointer to the four RGBA channels of the wireframe color. |
| `float * getColor()` | Returns a mutable pointer to the four RGBA channels of the wireframe color. |
| `void setColor(float r,float g,float b,float a=1.0f)` | Assigns the wireframe's RGBA color with each channel clamped to 0 to 1; a non-finite channel keeps its previous value. |
| `void restablecerColor()` | Disables the custom color and returns to the default opaque green. |
| `void registrarContacto(Collider * otro)` | Adds `otro` to the contact list if it is not null, is not this same collider and was not already registered. |
| `void limpiarContactos()` | Empties the contact list. |
| `void olvidarContacto(const Collider * otro)` | Removes `otro` from the contact list, for example when it leaves the physics world. |
| `std::size_t cantidadContactos() const` | Returns the number of colliders in contact. |
| `Collider * contactoEnIndice(std::size_t indice) const` | Returns the contacting collider at position `indice`, or `nullptr` if it is out of range. |
| `Transform getGlobalTransform() const` | Returns by value the collider's global transform: the owner's global matrix multiplied by the local transform; without an owner it uses the parent's transform and, with neither, returns a copy of the local transform. The owner's global transform is requested on every query; the composition goes through `componerConPadre`, which reuses the result if nothing changed. |
| `Transform componerConPadre(int camino,Transform * padre) const` | Composes `padre` with the local transform and decomposes the matrix onto a new `Transform` (if it is not finite, the default value remains). If the path and the 10 values of the parent and of the local transform are, bit for bit, those of the previous query, it returns the stored copy without recomputing. |
| `btCollisionShape * getCollisionShape()` | Returns the Bullet shape (non-owning), creating it with `createCollisionShape` the first time; if the derived class returns `nullptr`, it uses a `btSphereShape` of the current radius. The shape lives as long as the collider exists or until it is invalidated. |
| `void invalidateCollisionShape()` | Destroys the cached Bullet shape so that it is rebuilt on the next `getCollisionShape`; whoever has a rigid body with that shape must rebuild it. |
| `virtual void dibujarCollider(const float color[4]) = 0` | Pure virtual method: each derived class draws its wireframe with the given RGBA color, or the default green if null. |
| `virtual bool soloEstatico() const` | Returns whether the shape only supports a static body (the `RigidBody` simulates it with mass 0); in the base class it returns `false`. |
| `virtual bool isCollision(Collider * other)` | Returns `true` if the distance between the global positions of both colliders is less than the sum of their radii; returns `false` if `other` is null. |
| `~Collider() = default` | Default virtual destructor, defined in the `.cpp` to destroy the wireframe line batch, the Bullet shape and the local transform. |

#### `struct Collider::MemoTransformGlobal`

Last global transform composed by the collider: whether it is valid, the path used (owner or parent transform), the 10 values of the parent and of the local transform in that computation, and the result.

### [`Objetos/Componentes/Colliders/Collider.cpp`](../../FunshiEngineGL/src/Objetos/Componentes/Colliders/Collider.cpp)

#### Free and internal functions

| Function | Description |
|---|---|
| `float acotarCanalColor(float v,float defecto)` | Returns `v` clamped to the range 0 to 1, or `defecto` if `v` is not finite. |
| `void capturarTransform10(Transform * t,float out[10])` | Copies into `out` the 10 values read by `buildMatrixFromTransform`: translation (3), rotation as angle and axis (4) and scale (3). |

### [`Objetos/Componentes/Colliders/CubeCollider.h`](../../FunshiEngineGL/src/Objetos/Componentes/Colliders/CubeCollider.h)

#### `class CubeCollider`

Collider with an oriented box shape, defined by three half-extents; the base radius is kept equal to the largest of them. Creates a `btBoxShape`.

| Function | Description |
|---|---|
| `void serializeComponent(std::ostream * file) override` | Writes a four-byte marker, the `Collider` data and the three half-extents; does nothing if the stream is not valid. |
| `void deserializeComponent(std::istream * file) override` | Reads the `Collider` data and, if the block starts with the box marker, the three half-extents; without the marker, uses the radius as the half-extent on all three axes. |
| `CubeCollider(float radio,Transform * transformOfDadObject,GameObject * owner=nullptr)` | Creates a cube whose three half-extents are equal to `radio`. |
| `CubeCollider(float hx,float hy,float hz,Transform * transformOfDadObject,GameObject * owner=nullptr)` | Creates a box with the given half-extents (0.5 for non-positive ones) and a radius equal to the largest of them, with a minimum of 0.01. |
| `void setRadio(float radio) override` | If `r` is positive, assigns it as the radius and as the half-extent on all three axes and invalidates the collision shape. |
| `void setHalfExtents(float hx,float hy,float hz)` | Assigns the positive half-extents (ignoring non-positive ones), updates the radius to the largest of them and invalidates the collision shape. |
| `const float * getHalfExtents() const` | Returns a pointer to the box's three half-extents. |
| `std::unique_ptr<btCollisionShape> createCollisionShape() override` | Creates a `btBoxShape` with the current half-extents. |
| `void dibujarCollider(const float color[4]) override` | Draws the box's edges at its global transform with the given color, or green if null, in a single line batch. |

### [`Objetos/Componentes/Colliders/EsfereCollider.h`](../../FunshiEngineGL/src/Objetos/Componentes/Colliders/EsfereCollider.h)

#### `class EsfereCollider`

Spherical collider defined only by its radius. Creates a `btSphereShape`.

| Function | Description |
|---|---|
| `EsfereCollider(float radio,Transform * transformOfDadObject,GameObject * owner=nullptr)` | Creates the sphere with the given radius, parent transform and owner. |
| `std::unique_ptr<btCollisionShape> createCollisionShape() override` | Creates a `btSphereShape` with the current radius. |
| `void dibujarCollider(const float color[4]) override` | Draws the sphere's wireframe at its global transform with the given color, or green if null: 8 meridians and 4 parallels in a single line batch. |

### [`Objetos/Componentes/Colliders/MallaCollider.h`](../../FunshiEngineGL/src/Objetos/Componentes/Colliders/MallaCollider.h)

#### `class MallaCollider`

Collider derived from the mesh of the owner's `Model` component. In convex mode it creates a convex hull of the vertices; in concave mode it creates a `btBvhTriangleMeshShape` over its own triangle mesh, which only supports static bodies.

| Function | Description |
|---|---|
| `void serializeComponent(std::ostream * file) override` | If the mesh is concave it writes a four-byte marker and the concave flag; then it writes the `Collider` data. Does nothing if the stream is not valid. |
| `void deserializeComponent(std::istream * file) override` | Reads the concave flag if the block starts with the marker (otherwise it remains convex), then the `Collider` data, and discards the shape and the triangle mesh so they are rebuilt. |
| `MallaCollider(float radio,Transform * transformOfDadObject,GameObject * owner=nullptr)` | Creates the mesh collider in convex mode with the given radius, parent transform and owner. |
| `bool esConcava() const` | Returns `true` if the shape is built as a concave triangle mesh. |
| `void setConcava(bool concava)` | Switches between concave and convex mode and, if it changed, discards the shape and the triangle mesh. |
| `bool soloEstatico() const override` | Returns `true` in concave mode, because Bullet does not simulate triangle meshes on dynamic bodies. |
| `std::unique_ptr<btCollisionShape> createCollisionShape() override` | Builds the shape from the owner's `Model`: in concave mode, a `btBvhTriangleMeshShape` with the mesh's non-degenerate triangles; in convex mode, a convex hull of the vertices, simplified according to the performance configuration. Returns `nullptr` without an owner, without a model or without valid triangles. |
| `~MallaCollider()` | Frees the collision shape before the triangle mesh that the shape references. |
| `void dibujarCollider(const float color[4]) override` | Draws at its global transform, with the given color or green, the closed polyline of the convex hull's points; if the shape is not a hull, draws the model's bounding box or, without it, a box the size of the radius. The hull lines are kept between draws and rebuilt only when the shape is rebuilt or the color changes; the box is built on every draw. |
| `const LineBuilder * lineasDepuracion() const` | Returns the wireframe lines built in the last `dibujarCollider`, or `nullptr` if it has not been drawn yet. |

### [`Objetos/Componentes/Colliders/TerrenoCollider.h`](../../FunshiEngineGL/src/Objetos/Componentes/Colliders/TerrenoCollider.h)

#### `class TerrenoCollider`

Collider of the `Terreno` component of the same object: builds with `FormaFisicaTerreno` a compound shape split into simplified blocks, without collision in the cells with holes, and keeps it up to date with the height and hole revisions. Only supports static bodies.

| Function | Description |
|---|---|
| `TerrenoCollider(float radio,Transform * transformOfDadObject,GameObject * owner=nullptr)` | Creates the collider with the given radius, parent transform and owner, and an empty `FormaFisicaTerreno`. |
| `std::unique_ptr<btCollisionShape> createCollisionShape() override` | Builds the chunked compound shape from the terrain data, with simplified cells, and stores the height and hole revisions used; without a terrain or data it returns an empty `btCompoundShape`. |
| `void dibujarCollider(const float color[4]) override` | Draws at its global transform one box per collision chunk, with the chunk's minimum and maximum height, with the given color or green. The boxes are recomputed only when the height revision changes. |
| `bool soloEstatico() const override` | Always returns `true`: the terrain can only be a static body. |
| `~TerrenoCollider() = default` | Default destructor, defined in the `.cpp` where `FormaFisicaTerreno` is a complete type. |
| `Sincronizacion sincronizar()` | Compares the terrain's height and hole revisions with the ones used and, if they changed, rebuilds only the blocks of the modified region. Returns `AlDia` if there are no changes or no shape, `Region` if it rebuilt blocks and `Completa` if the region cannot be determined and the shape must be recreated. |
| `const FormaFisicaTerreno * forma() const` | Returns the `FormaFisicaTerreno` that builds the shape's chunks. |

#### `enum TerrenoCollider::Sincronizacion`

Result of `TerrenoCollider::sincronizar`: `AlDia` (no changes), `Region` (the affected blocks were rebuilt in the same shape and the body must re-enter the world) or `Completa` (the shape must be recreated).

#### `struct TerrenoCollider::CajaBloque`

Cached box of a terrain collision block for the wireframe: center and half-extents.

### [`Objetos/Componentes/Colliders/TerrenoCollider.cpp`](../../FunshiEngineGL/src/Objetos/Componentes/Colliders/TerrenoCollider.cpp)

#### Free and internal functions

| Function | Description |
|---|---|
| `const Terreno * terrenoDe(GameObject * owner)` | Returns the `Terreno` component of `owner`, or `nullptr` if `owner` is null or does not have one. |

### [`Objetos/Componentes/Colliders/TilemapCollider.h`](../../FunshiEngineGL/src/Objetos/Componentes/Colliders/TilemapCollider.h)

#### `class TilemapCollider`

Collider of the owner's `Tilemap` component: builds a compound shape with thin boxes for full-box and rectangle tiles and with extruded convex hulls for polygons. `sincronizar` invalidates the shape when the tilemap revision changes.

| Function | Description |
|---|---|
| `TilemapCollider(float radio,Transform * transformOfDadObject,GameObject * owner=nullptr)` | Creates the collider with the given radius, parent transform and owner. Adds the instance to the count of live `TilemapCollider` objects. |
| `~TilemapCollider() override` | Removes the instance from the count of live `TilemapCollider` objects. |
| `static int instanciasVivas()` | Returns the number of live `TilemapCollider` objects in the process; with 0, `EditorController::sincronizarTilemaps` does not walk the scene. |
| `std::unique_ptr<btCollisionShape> createCollisionShape() override` | Creates a compound shape with a `btBoxShape` of half-depth 0.5 for each box and an extruded `btConvexHullShape` for each polygon of the tilemap, and stores the revision used; without a tilemap it returns the empty compound. |
| `void dibujarCollider(const float color[4]) override` | Draws at its global transform, with the given color or green, the edges of each box and of each extruded polygon of the tilemap; does nothing without an owner or without a tilemap. The lines are kept between draws and rebuilt only when the tilemap, its revision or the color change. |
| `const LineBuilder * lineasDepuracion() const` | Returns the wireframe lines built in the last `dibujarCollider`, or `nullptr` if it has not been drawn yet. |
| `bool sincronizar()` | If the tilemap revision changed since the last build, invalidates the collision shape and returns `true`; otherwise, returns `false`. |

### [`Objetos/Componentes/Colliders/TilemapCollider.cpp`](../../FunshiEngineGL/src/Objetos/Componentes/Colliders/TilemapCollider.cpp)

#### `struct (anonymous)::Tramo`

Collision box in the tilemap's local space: a horizontal run of merged full tiles or the rectangle of a tile, with center, half-extents in X and Y, and rotation about Z.

#### `struct (anonymous)::PoligonoLocal`

Collision polygon of a tile transformed to the tilemap's local space: its 2D vertices and the layer's Z coordinate, for extruding it in depth.

#### `struct (anonymous)::FormasTilemap`

Set of shapes collected from a tilemap: the boxes (`Tramo`) and the polygons (`PoligonoLocal`).

#### `class (anonymous)::CompoundTilemapShape`

`btCompoundShape` that owns its child shapes (boxes and convex hulls) and frees them when destroyed.

| Function | Description |
|---|---|
| `void agregarForma(const btTransform & transformada,std::unique_ptr<btCollisionShape> hija)` | Adds `hija` as a child shape with the given transformation and takes ownership of it; ignores null pointers. |
| `~CompoundTilemapShape() override` | Removes all child shapes from the compound and then frees them. |

#### Free and internal functions

| Function | Description |
|---|---|
| `FormasTilemap recolectarFormas(const Tilemap & tilemap)` | Traverses the tilemap's layers with collision applying their position, rotation and scale, and returns the boxes (merging into spans the contiguous full-box tiles of each row and adding the rectangles) and the polygons of the tiles. Returns an empty set if the tileset is not valid. |
| `void armarLineasFormas(const Tilemap & tilemap,const float trazo[4],LineBuilder & builder)` | Clears `builder` and adds to it, with color `trazo`, the edges of the tilemap collision shapes in its local space: each box as a 12-edge prism rotated in Z and each polygon extruded in Z with its top, bottom and vertical edges. |

### [`Objetos/Componentes/Colliders/TiposShapeBullet.h`](../../FunshiEngineGL/src/Objetos/Componentes/Colliders/TiposShapeBullet.h)

#### Free and internal functions

| Function | Description |
|---|---|
| `inline btCompoundShape * comoCompuesta(btCollisionShape * shape)` | Returns `shape` cast to `btCompoundShape` if its Bullet type is compound, or `nullptr` if it is null or of another type; does not use RTTI. |
| `inline btBoxShape * comoCaja(btCollisionShape * shape)` | Returns `shape` cast to `btBoxShape` if its Bullet type is box, or `nullptr` if it is null or of another type; does not use RTTI. |
| `inline btConvexHullShape * comoCascoConvexo(btCollisionShape * shape)` | Returns `shape` cast to `btConvexHullShape` if its Bullet type is convex hull, or `nullptr` if it is null or of another type; does not use RTTI. |

## Objetos/Componentes/Efectos

Visual effect and animation components added to a `GameObject`: skeletal animation with skinning (`AnimadorEsqueletico`), clip-based `Transform` animation (`AnimadorTransform`), particle emission (`EmisorParticulas`), screen post-processing (`EfectoPantalla`) and attachment of objects to bones (`SocketHueso`). Each component is serialized in binary within the scene and stores its paths relative to the assets root.

### [`Objetos/Componentes/Efectos/AnimadorEsqueletico.h`](../../FunshiEngineGL/src/Objetos/Componentes/Efectos/AnimadorEsqueletico.h)

#### `class RitmoFueraDeCamara`

Accumulates an animator's elapsed time and decides when to evaluate it based on whether it was drawn and on the `ConfigRendimiento::AnimacionFueraDeCamara` mode: always if it is visible or the mode is `Normal`, every 4 frames in `Reducir`, and never in `Pausar` while it is not visible.

| Function | Description |
|---|---|
| `float paso(bool visto,float deltaTime,ConfigRendimiento::AnimacionFueraDeCamara modo)` | Adds `deltaTime` to the accumulated time and returns it in full if evaluation is due in this frame (visible, `Normal` mode or every 4 frames in `Reducir`); otherwise, returns -1. |
| `float tomar()` | Returns the accumulated time and resets the accumulator and the unseen frame counter to zero. |

#### `class AnimadorEsqueletico`

Skeletal animation component: plays the clips of the `DatosEsqueleto` of the sibling `Model`'s `Mesh` and computes every frame the bone matrices used by `MeshRenderer` and the shadow pass. Supports speed, loop, blending between clips, a state machine from a `.animgraph.json`, ignoring the root bone's motion, hiding bones on camera, and reducing evaluation off camera.

| Function | Description |
|---|---|
| `AnimadorEsqueletico()` | Default constructor: speed 1, loop enabled, playing, 0.2 s blend, and without clip or graph. |
| `const std::string & clipActivo() const` | Returns the name of the active clip (empty means the skeleton's first clip). |
| `void setClipActivo(const std::string & nombre)` | Changes the active clip without blending and resets the time; does nothing if the name is the same. |
| `void reproducirClip(const std::string & nombre,float duracionBlend=-1.0f,bool bucle=true)` | Switches to clip `nombre` with the given loop, resets the time and enables playback. If there is a previous pose and the clip changes, it starts a blend of `duracionBlend` seconds (the default duration if negative, at most 10). |
| `float velocidad() const` | Returns the playback speed multiplier. |
| `void setVelocidad(float velocidad)` | Assigns the playback speed clamped to [0, 100]; ignores non-finite values. |
| `bool bucle() const` | Returns `true` if the active clip loops. |
| `void setBucle(bool bucle)` | Enables or disables looping of the active clip. |
| `bool reproduciendo() const` | Returns `true` if the animator advances time. |
| `void setReproduciendo(bool reproduciendo)` | Starts or stops the advance of the animation time. |
| `float duracionBlend() const` | Returns the default duration, in seconds, of the blend between clips. |
| `void setDuracionBlend(float segundos)` | Assigns the default blend duration clamped to [0, 10] seconds; ignores non-finite values. |
| `bool ignorarRootMotion() const` | Returns `true` if the root bone's translation is discarded when evaluating the pose. |
| `void setIgnorarRootMotion(bool ignorar)` | Enables or disables discarding the root bone's translation and forces evaluation on the next frame. |
| `const std::vector<std::string> & huesosOcultos() const` | Returns the list of names of bones that are hidden, along with their descendants, in the camera pass. |
| `std::string huesosOcultosTexto() const` | Returns the hidden bones joined with commas. |
| `void setHuesosOcultos(const std::string & listaComas)` | Replaces the list of hidden bones from a comma- or semicolon-separated text, trimming spaces and skipping empty and repeated entries; forces evaluation on the next frame. |
| `void setHuesosOcultos(std::vector<std::string> lista)` | Replaces the list of hidden bones with the given names, trimming spaces and skipping empty and repeated entries; forces evaluation on the next frame. |
| `bool ocultarHuesosEnSombras() const` | Returns `true` if hidden bones are also hidden in the shadow pass. |
| `void setOcultarHuesosEnSombras(bool ocultar)` | Indicates whether hidden bones are also hidden in shadows and forces evaluation on the next frame. |
| `float tiempoActual() const` | Returns the playback time of the active clip in seconds. |
| `void reiniciar()` | Sets the time to 0, cancels the current blend and clears the clip-finished flag. |
| `const std::string & rutaGrafoEstado() const` | Returns the path of the animation state graph (`.animgraph.json`), empty if not used. |
| `void setRutaGrafoEstado(const std::string & ruta)` | Assigns the state graph path and reloads it from disk with `recargarGrafoEstado`. |
| `void setGrafoEnMemoria(std::shared_ptr<const GrafoAnimacion> grafo)` | Uses the given graph without reading from disk: resets the state machine with it and applies its initial state without blending. |
| `const std::shared_ptr<const GrafoAnimacion> & grafo() const` | Returns the loaded state graph, or a null pointer if there is none. |
| `const std::string & errorGrafo() const` | Returns the reason for the last failure when loading the graph, or an empty string. |
| `void recargarGrafoEstado()` | Discards the current graph and, if there is a path, loads it from the absolutized JSON; on success it resets the machine and applies the initial state, and on error it stores the reason in `errorGrafo` and leaves the machine without a graph. |
| `MaquinaEstadosAnimacion & maquinaEstados()` | Returns a mutable reference to the animation state machine. |
| `const MaquinaEstadosAnimacion & maquinaEstados() const` | Returns a const reference to the animation state machine. |
| `void setParamBool(const std::string & nombre,bool valor)` | Assigns a boolean parameter of the state machine. |
| `void setParamInt(const std::string & nombre,int valor)` | Assigns an integer parameter of the state machine. |
| `void setParamFloat(const std::string & nombre,float valor)` | Assigns a floating-point parameter of the state machine. |
| `void dispararTrigger(const std::string & nombre)` | Fires a state machine trigger. |
| `std::string nombreEstadoActual() const` | Returns the name of the current state of the state machine. |
| `const std::vector<glm::mat4> & matricesHuesos() const` | Returns the frame's final skinning matrices for the camera pass, with the hidden bones collapsed to zero scale. |
| `const std::vector<glm::mat4> & matricesHuesosSombras() const` | Returns the skinning matrices for the shadow pass: the complete ones (without hiding bones) unless `ocultarHuesosEnSombras` is active or they do not exist. |
| `bool tienePoseValida() const` | Returns `true` if there are already evaluated bone matrices. |
| `bool obtenerMatrizHueso(const std::string & nombreHueso,glm::mat4 & outMatrizModelo) const` | Writes into `outMatrizModelo` the global transform (model space, without offset matrix) of the given bone in the last evaluation. Returns `false` if the name is empty, does not exist or there is no pose yet. |
| `void marcarDibujado() const` | Marks that the animated mesh was drawn in this frame, so that the next update considers it visible. |
| `void evaluar(const DatosEsqueleto & esqueleto,float deltaTime)` | Advances the state machine and the clip time (with looping or clip end), evaluates the pose with `EvaluadorEsqueleto`, blending with the previous clip if there is a transition, and generates the full matrices and the camera matrices with the hidden bones and their descendants collapsed onto their pivot. It does not keep data derived from the skeleton between calls. |
| `void evaluar(const std::shared_ptr<const DatosEsqueleto> & esqueleto,float deltaTime)` | Same as the reference version, but keeps between calls the data derived from the skeleton (channel of each node per clip, key order, root node, clip index, bone map and hidden bone mask) while the same object is evaluated, which must not be modified meanwhile. With another skeleton, or if the previous one was destroyed, it computes them again; with a null pointer it does nothing. |
| `void onLoaded(GameObject & owner) override` | When the scene loads, reloads the state graph if a path is configured. |
| `void onUpdate(GameObject & owner,float deltaTime) override` | Gets the mesh of the owner's `Model` and, if it has skinning, asks `RitmoFueraDeCamara` for the time to evaluate according to whether it was drawn and the quality configuration; if applicable, calls `evaluar`. It passes it the mesh's shared skeleton, so the derived data is kept between frames. |
| `void serializeComponent(std::ostream * file) override` | Writes in binary the component marker, speed, blend duration, loop, playback, active clip, relative graph path, the root motion and shadow options and the list of hidden bones. |
| `void deserializeComponent(std::istream * file) override` | Reads the component data if it recognizes any of its format markers (`V1`, `V2` or `V3`); otherwise, rewinds the stream and leaves the default values. Limits overly long strings by skipping them, and when finished resets the time. |
| `int resolverIndiceClip(const DatosEsqueleto & esqueleto,const std::string & nombre) const` | Returns the index of the clip with that name in the skeleton, 0 if the name is empty or not found, and -1 if the skeleton has no clips. |
| `void aplicarEstadoActual(float blendOverride=-1.0f)` | Applies the machine's current state: assigns its speed and plays its clip with its loop, using `blendOverride` as the blend duration if it is not negative or the state's otherwise. |
| `int indiceClipCacheado(const DatosEsqueleto & esqueleto,const std::string & nombre,IndiceClipCacheado & cache) const` | Returns the index of the clip with that name using `cache` if it holds the same name; otherwise it resolves it with `resolverIndiceClip` and stores it. |
| `void evaluarEsqueleto(const DatosEsqueleto & esqueleto,float deltaTime,bool conservar)` | Advances the state machine and the clip time, evaluates the pose and applies the hidden bone mask. With `conservar` it uses and completes the data derived from the kept skeleton; without it, it computes them on every call. |
| `void calcularMascaraOcultos(const DatosEsqueleto & esqueleto)` | Marks in the hidden node mask the nodes whose name is in the hidden bone list and their descendants. |
| `void olvidarEsqueleto()` | Discards the kept skeleton and its derived data: evaluator cache, clip indices, bone map and mask. |

#### `struct AnimadorEsqueletico::IndiceClipCacheado`

Clip index resolved for a name on the kept skeleton, with the name and whether it is valid.

### [`Objetos/Componentes/Efectos/AnimadorEsqueletico.cpp`](../../FunshiEngineGL/src/Objetos/Componentes/Efectos/AnimadorEsqueletico.cpp)

#### Free and internal functions

| Function | Description |
|---|---|
| `std::string recortarEspacios(const std::string & s)` | Returns a copy of the string without leading or trailing whitespace. |

### [`Objetos/Componentes/Efectos/AnimadorTransform.h`](../../FunshiEngineGL/src/Objetos/Componentes/Efectos/AnimadorTransform.h)

#### `class AnimadorTransform`

Component that plays a `ClipAnimacion` (`.anim.json`) by interpolating position, rotation and scale on the object's `Transform` every game frame, with speed, loop and an optional state machine (`.animgraph.json`). The loaded clip and the time are not serialized; the clip is read again when the scene is loaded.

| Function | Description |
|---|---|
| `AnimadorTransform()` | Default constructor: speed 1, loop enabled, playing, and without clip or graph. |
| `const std::string & rutaClip() const` | Returns the path of the JSON clip. |
| `void setRutaClip(const std::string & ruta)` | Assigns the clip path, resets the time and reloads the clip from disk; if it fails, the reason is stored in `errorClip`. |
| `void setClipEnMemoria(std::shared_ptr<const ClipAnimacion> clip)` | Uses the given clip without reading from disk, resets the time, clears the error and takes the loop setting from the clip. |
| `const std::shared_ptr<const ClipAnimacion> & clip() const` | Returns the loaded clip, or a null pointer if there is none. |
| `const std::string & errorClip() const` | Returns the reason for the last failure when loading the clip, or an empty string. |
| `float velocidad() const` | Returns the playback speed multiplier. |
| `void setVelocidad(float velocidad)` | Assigns the playback speed clamped to [0, 100]; ignores non-finite values. |
| `bool bucle() const` | Returns `true` if the clip loops. |
| `void setBucle(bool bucle)` | Enables or disables looping. |
| `bool reproduciendo() const` | Returns `true` if the animator advances time. |
| `void setReproduciendo(bool reproduciendo)` | Starts or stops the advance of time. |
| `float tiempoActual() const` | Returns the playback time in seconds. |
| `void setTiempoActual(float tiempo)` | Assigns the playback time clamped between 0 and the clip duration; non-finite or negative values are treated as 0. |
| `float duracion() const` | Returns the clip's duration in seconds, or 0 if there is no clip. |
| `void reiniciar()` | Sets the time to 0 and clears the clip-finished flag. |
| `const std::string & rutaGrafoEstado() const` | Returns the path of the state graph, empty if not used. |
| `void setRutaGrafoEstado(const std::string & ruta)` | Assigns the state graph path and reloads it from disk. |
| `void setGrafoEnMemoria(std::shared_ptr<const GrafoAnimacion> grafo)` | Uses the given graph without reading from disk: resets the state machine with it and applies its initial state. |
| `const std::shared_ptr<const GrafoAnimacion> & grafo() const` | Returns the loaded state graph, or a null pointer if there is none. |
| `const std::string & errorGrafo() const` | Returns the reason for the last failure when loading the graph, or an empty string. |
| `void recargarGrafoEstado()` | Discards the current graph and, if there is a path, loads it from the absolutized JSON; on success it resets the machine and applies the initial state, and on error it stores the reason and leaves the machine without a graph. |
| `MaquinaEstadosAnimacion & maquinaEstados()` | Returns a mutable reference to the animation state machine. |
| `const MaquinaEstadosAnimacion & maquinaEstados() const` | Returns a const reference to the animation state machine. |
| `void setParamBool(const std::string & nombre,bool valor)` | Assigns a boolean parameter of the state machine. |
| `void setParamInt(const std::string & nombre,int valor)` | Assigns an integer parameter of the state machine. |
| `void setParamFloat(const std::string & nombre,float valor)` | Assigns a floating-point parameter of the state machine. |
| `void dispararTrigger(const std::string & nombre)` | Fires a state machine trigger. |
| `std::string nombreEstadoActual() const` | Returns the name of the current state of the state machine. |
| `void aplicarPoseActual(GameObject & owner) const` | Evaluates the clip at the current time and applies to the object's `Transform` the position, rotation and scale defined by the pose, without advancing time; if position or rotation changed, it synchronizes the `RigidBody` with physics. |
| `void onUpdate(GameObject & owner,float deltaTime) override` | Evaluates the state machine's transitions, advances the time according to the speed (in a loop or until the end, marking the clip as finished) and applies the pose to the `Transform`. |
| `void serializeComponent(std::ostream * file) override` | Writes in binary the component marker, the speed, the loop, the playback and the relative paths of the clip and the graph. |
| `void deserializeComponent(std::istream * file) override` | Reads speed, loop, playback, clip path and, with the `V2` marker, the graph path; if it does not recognize the marker it rewinds the stream and leaves the default values. Resets the time without loading the clip. |
| `void onLoaded(GameObject & owner) override` | When the scene loads, reloads the state graph if there is a path; otherwise, reloads the clip. |
| `void recargarClip()` | Discards the clip and, if there is a path, loads it from the absolutized JSON; if it fails it stores the reason in `errorClip`. |
| `void aplicarEstadoActual()` | Applies the machine's current state: takes its speed and loop, resets the time and playback and, if the state indicates another clip or no clip is loaded yet, loads it. |

### [`Objetos/Componentes/Efectos/AnimadorTransform.cpp`](../../FunshiEngineGL/src/Objetos/Componentes/Efectos/AnimadorTransform.cpp)

#### Free and internal functions

| Function | Description |
|---|---|
| `void escribirPath(std::ostream * file,const std::string & path)` | Writes the string's length as a `uint32` followed by its bytes. |
| `void leerPath(std::istream * file,std::string & path)` | Reads a string with a `uint32` length prefix; if it exceeds 4096 bytes it skips it and leaves `path` empty. |

### [`Objetos/Componentes/Efectos/EfectoPantalla.h`](../../FunshiEngineGL/src/Objetos/Componentes/Efectos/EfectoPantalla.h)

#### `class EfectoPantalla`

Post-processing component with a project shader, fixed to a camera or limited to a zone (box or sphere) of the world. Its data is a `funshi::escena::EfectoPantalla`, serialized by the scene library, and at game time it stores the blend weight and the visible time.

| Function | Description |
|---|---|
| `const funshi::escena::EfectoPantalla & datos() const` | Returns a constant reference to the effect data. |
| `funshi::escena::EfectoPantalla & datos()` | Returns a mutable reference to the effect data. |
| `void fijarDatos(const funshi::escena::EfectoPantalla & datos)` | Replaces the effect data. |
| `void serializeComponent(std::ostream * file) override` | Writes a copy of the data with relative paths using the `funshi::escena` format and `AdaptadorFlujo`. |
| `void deserializeComponent(std::istream * file) override` | Reads the data with `AdaptadorFlujo`, makes its paths absolute and resets the weight and the visible time; if the block is unreadable it reports it on `std::cerr` and uses default values. |

### [`Objetos/Componentes/Efectos/EfectoPantalla.cpp`](../../FunshiEngineGL/src/Objetos/Componentes/Efectos/EfectoPantalla.cpp)

#### Free and internal functions

| Function | Description |
|---|---|
| `void rutasParaGuardar(Datos & d)` | Converts to paths relative to the assets root the shader path and those of the texture-type parameters. |
| `void rutasAlCargar(Datos & d)` | Converts to absolute paths the shader path and those of the non-empty texture-type parameters. |

### [`Objetos/Componentes/Efectos/EmisorParticulas.h`](../../FunshiEngineGL/src/Objetos/Componentes/Efectos/EmisorParticulas.h)

#### `class EmisorParticulas`

Component that emits particles into a `SistemaParticulas` with the `ParametrosEmisor` edited in the inspector; an optional effect profile (JSON) replaces lifetime, speed, gravity and drag. It can follow the object's rotation and use its own texture; the emission accumulator is not serialized.

| Function | Description |
|---|---|
| `EmisorParticulas()` | Default constructor: active emitter, not following rotation, with no profile or texture of its own. |
| `ParametrosEmisor & parametros()` | Returns a mutable reference to the emitter's parameters. |
| `const ParametrosEmisor & parametros() const` | Returns a const reference to the emitter's parameters. |
| `bool activa() const` | Returns `true` if continuous emission is active. |
| `void setActiva(bool activa)` | Enables or disables continuous emission. |
| `bool seguirRotacion() const` | Returns `true` if the emission direction rotates with the object. |
| `void setSeguirRotacion(bool seguir)` | Indicates whether the emission direction rotates with the object. |
| `void setDireccion(float x,float y,float z)` | Assigns the normalized emission direction; if the vector is almost zero it uses (0, 1, 0) and ignores non-finite components. |
| `const std::string & rutaPerfil() const` | Returns the path of the effect profile, empty if it has none. |
| `void setRutaPerfil(const std::string & ruta)` | Assigns the profile path and rereads it; if it fails it is left without a profile and the reason in `errorPerfil`. |
| `const std::string & texturaParticula() const` | Returns the path of the custom particle texture, empty if the profile's texture is used. |
| `void setTexturaParticula(const std::string & ruta)` | Assigns the path of the texture that replaces the profile's texture when rendering. |
| `const std::shared_ptr<const PerfilParticula> & perfil() const` | Returns the loaded profile, or a null pointer if it has none or it could not be read. |
| `const std::string & errorPerfil() const` | Returns the reason for the last failure when reading the profile, or an empty string. |
| `std::size_t emitir(SistemaParticulas & sistema,const float origen[3],float deltaTime,float fraccionTasa=1.0f,const float * rotacionGlobalAxisAngle=nullptr)` | Accumulates `deltaTime` times the per-second rate scaled by `fraccionTasa` (clamping the accumulated value to 10) and emits one particle per complete unit with the effective parameters and the optional rotation. Returns the number emitted, or 0 if the emitter is inactive or the rate is zero. |
| `std::size_t emitirRafaga(SistemaParticulas & sistema,const float origen[3],int cantidad,const float * rotacionGlobalAxisAngle=nullptr)` | Immediately emits up to 1000 particles at `origen` even if continuous emission is off, applying the profile and the optional rotation. Returns the number emitted, or 0 if `origen` is null or `cantidad` is not positive. |
| `void serializeComponent(std::ostream * file) override` | Writes in binary the component marker, all emitter parameters, the active state, the relative paths of the profile and the texture and, if it follows rotation, that option. |
| `void deserializeComponent(std::istream * file) override` | Reads parameters, active state and profile and texture paths, and with the `V2` marker the follow-rotation option; if it does not recognize the marker it rewinds the stream and leaves the default values. Does not load the profile. |
| `void onLoaded(GameObject & owner) override` | When the scene loads, reads the effect profile again from its path. |
| `void recargarPerfil()` | Discards the profile and, if there is a path, loads it from the absolutized JSON; if it fails it stores the reason in `errorPerfil`. |

#### Free and internal functions

| Function | Description |
|---|---|
| `float fraccionEmisionPorDistancia(float distancia,float sesgo)` | Returns the emission rate fraction for an emitter at `distancia` from the camera: 1 up to 15 / `sesgo` units and then inversely proportional to the distance, with a minimum of 0.1. A non-positive `sesgo` is taken as 1. |

### [`Objetos/Componentes/Efectos/EmisorParticulas.cpp`](../../FunshiEngineGL/src/Objetos/Componentes/Efectos/EmisorParticulas.cpp)

#### Free and internal functions

| Function | Description |
|---|---|
| `void rotarVectorPorAxisAngle(float v[3],const float rot[4])` | Rotates vector `v` using Rodrigues' formula with the axis-angle rotation `rot` (angle in degrees followed by the axis); does nothing if `rot` is null, the angle is almost zero or not finite, or the axis is zero. |
| `void escribirPath(std::ostream * file,const std::string & path)` | Writes `path` to the binary stream as a `uint32_t` length followed by its bytes. |
| `void leerPath(std::istream * file,std::string & path)` | Reads from the binary stream a path written as a `uint32_t` length plus bytes. If the length exceeds `kMaxRutaPerfil`, skips the block and leaves `path` empty so as not to misalign the read. |

### [`Objetos/Componentes/Efectos/SocketHueso.h`](../../FunshiEngineGL/src/Objetos/Componentes/Efectos/SocketHueso.h)

#### `class SocketHueso`

Component that attaches the object's global transformation to a bone of its parent's `AnimadorEsqueletico`; the local `Transform` acts as an offset relative to the bone.

| Function | Description |
|---|---|
| `SocketHueso() = default` | Default constructor: active and without a bone name. |
| `const std::string & nombreHueso() const` | Returns the name of the bone to which the object is anchored. |
| `void setNombreHueso(const std::string & nombre)` | Assigns the name of the bone to which the object is attached. |
| `bool activo() const` | Returns `true` if the attachment is active. |
| `void setActivo(bool activo)` | Enables or disables the attachment. |
| `void serializeComponent(std::ostream * file) override` | Writes in binary the component marker, the active state and the length-prefixed bone name. |
| `void deserializeComponent(std::istream * file) override` | Reads the active state and the bone name; if the marker does not match it rewinds what was read, and if the name exceeds 512 bytes it skips it and leaves it empty. |

## Objetos/Componentes/Escena

Scene components attached to `GameObject` instances: `Transform` (position, axis-angle rotation and scale), `CameraComponent`, `Light`, `Grid` and `PropiedadesEscena` (ambient light, fog, gravity and 2D background of the root). Each one defines its binary serialization and exposes the data read by rendering, physics and the editor.

### [`Objetos/Componentes/Escena/CameraComponent.h`](../../FunshiEngineGL/src/Objetos/Componentes/Escena/CameraComponent.h)

#### `class CameraComponent`

Camera component attached to a `GameObject`. Derives the view position and orientation from the owner's global `Transform`, implements FPS navigation, panning in the view plane and orbiting by writing the result back to the `Transform`, and generates the view matrices and the perspective, orthographic and foreground projection matrices.

| Function | Description |
|---|---|
| `Transform * getLocalTransform() const` | Returns the owner's local `Transform`, or `nullptr` if there is no owner. |
| `void leerDesdeTransform()` | Reads the position of the owner's global `Transform`, rotates the forward and up vectors with its rotation, reconstructs yaw and pitch in degrees (pitch clamped to ±89°) and recomputes the left vector; without a `Transform` it restores the default orientation at the origin. |
| `void calculardireccion()` | Recomputes the normalized direction vector from yaw and pitch, and the left vector as the cross product with the up vector. |
| `void escribirATransform()` | Builds the world matrix as translation times yaw times pitch times the local scale, converts it to local space with the inverse of the parent's global `Transform` (if it is finite and not the identity) and decomposes it into the owner's local `Transform`. |
| `void sincronizarConTransform()` | Updates the view's internal state from the owner's global `Transform`. |
| `void serializeComponent(std::ostream * file) override` | Writes the `CAM2` marker, the version and the FOV, near and far plane, speed, preview, projection and orthographic size fields; appends the foreground near plane and FOV (version 3) only if they differ from the default values. |
| `void deserializeComponent(std::istream * file) override` | Reads the camera block: with the `CAM2` marker it reads the projection fields and, since version 3, the foreground fields; without the marker it goes back and reads FOV, planes, speed and preview, leaving perspective and orthographic size 5. |
| `CameraComponent()` | Constructs the camera looking toward -Z with +Y up, in perspective with a 45° FOV, planes 0.1 and 1000, and speed 5. |
| `void setUp(GameObject * objeto)` | Sets the `GameObject` that owns the camera. |
| `void onLoaded(GameObject & owner) override` | When loading finishes, links the owner and derives the view state from its global `Transform`. |
| `void refreshFromTransform()` | Forces reading the position and direction from the owner's global `Transform`. |
| `void getViewMatrix(float * outMatrix) const` | Rereads the owner's `Transform` and writes the 16-float `lookAt` view matrix into `outMatrix`. |
| `void getProjectionMatrix(float * outMatrix,float aspect) const` | Writes to `outMatrix` the projection matrix for the given `aspect` using the camera's far plane. |
| `void getProjectionMatrix(float * outMatrix,float aspect,float limiteFarPlane) const` | Writes to `outMatrix` the projection: orthographic with half-height `orthoSize` and half-width `orthoSize * aspect`, or perspective with the FOV and the far plane limited by `limiteFarPlane` (not going below the near plane plus 0.01). |
| `void getViewmodelProjectionMatrix(float * outMatrix,float aspect) const` | Writes the foreground layer projection into `outMatrix`: perspective with the foreground FOV (or the camera's if it is less than or equal to 1), foreground near plane clamped to [0.0005, 0.5] and far plane of at least 30; in orthographic mode it uses the normal projection. |
| `void moverDireccion(const float direccion[3],float dt)` | Moves the camera according to the vector [right, up, forward] in its local axes, scaled by `speed * dt`, and writes the result into the `Transform`. |
| `void desplazarPlanoVista(float deltaDerecha,float deltaArriba)` | Moves the camera in world units along its right and up axes, without applying speed or time, and writes the result to the `Transform`. |
| `void updateYaw(float dYawX,float dYawY)` | Adds the yaw and pitch deltas in degrees (pitch clamped to ±89°), recomputes the direction and writes the orientation to the `Transform`. |
| `float orbitAround(const float * origen,float radio,float dYawX,float dYawY)` | Rotates the camera horizontally around `origen` by adding `dYawX` and places it on the XZ circle of the given radius, keeping its height and looking at the origin; `dYawY` is not applied. Returns the radius used, clamped to [`radioMin`, `radioMax`]. |
| `const float * getPosition() const` | Returns a pointer to the camera's internal position (3 floats). |
| `void setPosition(const float pos[3])` | Copies the camera's internal position without writing it to the `Transform`. |
| `const float * getDirection() const` | Returns a pointer to the internal direction vector (3 floats). |
| `float getYawX() const` | Returns the horizontal yaw in degrees. |
| `float getFov() const` | Returns the vertical field of view in degrees. |
| `void setFov(float v)` | Sets the vertical field of view in degrees. |
| `Projection getProjection() const` | Returns the projection type. |
| `void setProjection(Projection v)` | Sets the projection type. |
| `float getOrthoSize() const` | Returns the half-height of the orthographic volume in world units. |
| `void setOrthoSize(float v)` | Sets the half-height of the orthographic volume in world units. |
| `float getNearPlane() const` | Returns the near plane distance. |
| `void setNearPlane(float v)` | Sets the near plane distance. |
| `float getFarPlane() const` | Returns the far plane distance. |
| `void setFarPlane(float v)` | Sets the far plane distance. |
| `float getNearPrimerPlano() const` | Returns the near plane of the foreground projection. |
| `void setNearPrimerPlano(float v)` | Sets the foreground near plane with a minimum of 0.0005. |
| `float getFovPrimerPlano() const` | Returns the FOV of the foreground projection in degrees (0 uses the camera's FOV). |
| `void setFovPrimerPlano(float v)` | Sets the foreground FOV: 0 if the value is less than or equal to zero; otherwise clamps it to [15, 120] degrees. |
| `float getSpeed() const` | Returns the navigation speed in units per second. |
| `void setSpeed(float v)` | Sets the navigation speed in units per second. |
| `bool getPintar() const` | Indicates whether the scene is rendered from this camera to a texture to show it as a preview. |
| `void setPintar(bool v)` | Enables or disables this camera's preview. |

#### `enum CameraComponent::Projection`

Camera projection type: `Perspective` (0) or `Orthographic` (1); the integer value is what is serialized.

### [`Objetos/Componentes/Escena/CameraComponent.cpp`](../../FunshiEngineGL/src/Objetos/Componentes/Escena/CameraComponent.cpp)

#### Free and internal functions

| Function | Description |
|---|---|
| `void rotarVector(const float * vec,float anguloGrados,const float * eje,float out[3])` | Rotates `vec` by the angle in degrees around `eje` with Rodrigues' formula and writes the result into `out`; if the angle is zero or the axis is almost zero it copies the vector unrotated. |

### [`Objetos/Componentes/Escena/Grid.h`](../../FunshiEngineGL/src/Objetos/Componentes/Escena/Grid.h)

#### `class Grid`

Scene floor grid component: stores the visibility and the RGB color, which the grid renderer reads; it is positioned with its object's `Transform`. The `tam` and `separacion` fields are serialized but do not take part in drawing, which uses an infinite grid of fixed density.

| Function | Description |
|---|---|
| `void serializeComponent(std::ostream * file) override` | Writes the `GRD1` marker, the version, the payload size and the visibility, color, size and spacing fields. |
| `void deserializeComponent(std::istream * file) override` | Reads the grid block: with the `GRD1` marker it validates version and size (setting an error on the stream if they fall short), reads the fields and skips the additional data; without the marker it goes back to the start and reads the fields without a header. |
| `Grid() = default` | Default constructor: visible grid with the default color, size 70 and spacing 1. |
| `bool getVisible() const` | Indicates whether the grid is visible. |
| `void setVisible(bool value)` | Shows or hides the grid. |
| `const float * getColor() const` | Returns a pointer to the grid's internal RGB color. |
| `void setColor(float r,float g,float b)` | Sets the grid's RGB color. |
| `float getTam() const` | Returns the serialized value `tam`. |
| `void setTam(float value)` | Sets the serialized value `tam`. |
| `float getSeparacion() const` | Returns the serialized value `separacion`. |
| `void setSeparacion(float value)` | Sets the serialized value `separacion`. |

### [`Objetos/Componentes/Escena/Light.h`](../../FunshiEngineGL/src/Objetos/Componentes/Escena/Light.h)

#### `enum LightType`

Light type: `DIRECTIONAL`, `POINT` or `SPOT`.

#### `class Light`

Light component attached to a `GameObject`, whose position and direction are derived from the owner's `Transform`. Stores the type, the ambient, diffuse and specular colors, the constant, linear and quadratic attenuation coefficients, and the spotlight cutoff angle.

| Function | Description |
|---|---|
| `void serializeComponent(std::ostream * file) override` | Writes the `LGT1` marker, the version, the payload size, the type as a 32-bit integer, the three colors, the attenuation and the cutoff angle. |
| `void deserializeComponent(std::istream * file) override` | Reads the light block: with the `LGT1` marker it validates version and size (setting an error on the stream if they fall short), reads the fields and skips the additional data; without the marker it goes back to the start and reads the fields without a header. |
| `Light()` | Default constructor: white directional light with ambient 0.1, attenuation (1, 0.09, 0.032) and a 45° cutoff. |
| `LightType getType() const` | Returns the light type. |
| `void setType(LightType value)` | Sets the light type. |
| `const float * getAmbient() const` | Returns a pointer to the ambient RGB color. |
| `const float * getDiffuse() const` | Returns a pointer to the diffuse RGB color. |
| `const float * getSpecular() const` | Returns a pointer to the RGB specular color. |
| `void setAmbient(float r,float g,float b)` | Sets the RGB ambient color. |
| `void setDiffuse(float r,float g,float b)` | Sets the RGB diffuse color. |
| `void setSpecular(float r,float g,float b)` | Sets the RGB specular color. |
| `float getConstant() const` | Returns the constant attenuation coefficient. |
| `float getLinear() const` | Returns the linear attenuation coefficient. |
| `float getQuadratic() const` | Returns the quadratic attenuation coefficient. |
| `void setAttenuation(float c,float l,float q)` | Sets the constant, linear and quadratic attenuation coefficients. |
| `float getSpotCutOff() const` | Returns the spotlight cutoff angle in degrees. |
| `void setSpotCutOff(float angle)` | Sets the spotlight cutoff angle in degrees. |

### [`Objetos/Componentes/Escena/PropiedadesEscena.h`](../../FunshiEngineGL/src/Objetos/Componentes/Escena/PropiedadesEscena.h)

#### `class PropiedadesEscena`

Component of the scene root with the ambient light, the fog (enablement, color and distances), the gravity and its own 2D background. Wraps `funshi::escena::PropiedadesEscena`, validates the values when setting them and is serialized with the `FunshiEngineSceneSerialization` format.

| Function | Description |
|---|---|
| `void serializeComponent(std::ostream * file) override` | Encodes the data with the `funshi::escena` writer and writes it to the stream. |
| `void deserializeComponent(std::istream * file) override` | Reads the data with the `funshi::escena` reader; if the block cannot be read it reports on `stderr` and restores the default values. |
| `PropiedadesEscena() = default` | Default constructor: default values of `funshi::escena::PropiedadesEscena`. |
| `const funshi::escena::PropiedadesEscena & datos() const` | Returns the complete scene properties data. |
| `void fijarDatos(const funshi::escena::PropiedadesEscena & datos)` | Replaces all the data without validating it. |
| `const float * luzAmbiente() const` | Returns a pointer to the RGB color of the ambient light. |
| `void fijarLuzAmbiente(float r,float g,float b)` | Sets the ambient light with each channel clamped to [0, 1]. |
| `bool nieblaActiva() const` | Indicates whether the fog is active. |
| `void fijarNieblaActiva(bool activa)` | Enables or disables the fog. |
| `const float * nieblaColor() const` | Returns a pointer to the RGB color of the fog. |
| `void fijarNieblaColor(float r,float g,float b)` | Sets the fog color with each channel clamped to [0, 1]. |
| `float nieblaInicio() const` | Returns the distance at which the fog starts. |
| `float nieblaFin() const` | Returns the distance at which the fog is total. |
| `void fijarNieblaDistancias(float inicio,float fin)` | Sets the fog distances: keeps the previous value if either is not finite, the start does not go below 0 and the end stays at least 0.01 beyond the start. |
| `const float * gravedad() const` | Returns a pointer to the scene's gravity vector. |
| `void fijarGravedad(float x,float y,float z)` | Sets the gravity vector, replacing non-finite components with 0. |
| `bool fondo2DPropio() const` | Indicates whether the 2D scene uses its own background color. |
| `void fijarFondo2DPropio(bool propio)` | Enables or disables the 2D scene's own background color. |
| `const float * fondo2D() const` | Returns a pointer to the 2D background RGB color. |
| `void fijarFondo2D(float r,float g,float b)` | Sets the 2D background color with each channel clamped to [0, 1]. |
| `void tomarNieblaDe(const Skybox & skybox)` | Copies the fog enabled flag, color and distances from a `Skybox`, validating them the same way as the setters; used when the scene does not include this component. |

### [`Objetos/Componentes/Escena/PropiedadesEscena.cpp`](../../FunshiEngineGL/src/Objetos/Componentes/Escena/PropiedadesEscena.cpp)

#### Free and internal functions

| Function | Description |
|---|---|
| `float finito(float v,float porDefecto)` | Returns `v` if it is finite, or `porDefecto` otherwise. |
| `float color01(float v)` | Returns the value clamped to [0, 1], treating non-finite values as 0. |

### [`Objetos/Componentes/Escena/Transform.h`](../../FunshiEngineGL/src/Objetos/Componentes/Escena/Transform.h)

#### `class Transform`

Local transformation component of an object: translation, rotation as an angle in degrees plus an axis, and scale, the `childsFreeze` flag (serialized) and `gizmoHabilitado` (editor only, not serialized). The values are written only through the setters or by reading the binary; the getters return read-only arrays and every change takes a new revision.

| Function | Description |
|---|---|
| `void serializeComponent(std::ostream * fileNamePathContentObject) override` | Converts the transform to `funshi::escena::Transform` and writes it with the `FunshiEngineSceneSerialization` codec. |
| `void deserializeComponent(std::istream * fileNamePathContentObject) override` | Reads a `funshi::escena::Transform` with the `FunshiEngineSceneSerialization` codec (with or without the `TRF2` marker) and applies it. |
| `funshi::escena::Transform aDatosEscena() const` | Returns the transform data as `funshi::escena::Transform`: position, rotation, scale and children freeze. |
| `void desdeDatosEscena(const funshi::escena::Transform & datos)` | Copies position, rotation, scale and child freezing from a `funshi::escena::Transform`, updates the copies returned by the getters and takes a new revision if the position, rotation or scale changed. |
| `void marcarCambio()` | Takes a new revision from the (atomic) global counter. |
| `Transform()` | Constructs an identity transform: translation 0, scale 1 and null rotation. |
| `void setTranslatef(float x,float y,float z)` | Sets the translation and updates the copy returned by `getTranslatef`; takes a new revision if any value changed (compared bit by bit). |
| `void setRotatef(float angle,float x,float y,float z)` | Sets the rotation as an angle in degrees and an axis (x, y, z) and updates the copy returned by `getRotatef`; takes a new revision if any value changed (compared bit by bit). |
| `void setScalef(float x,float y,float z)` | Sets the scale and updates the copy returned by `getScalef`; takes a new revision if any value changed (compared bit by bit). |
| `const float * getTranslatef() const` | Returns the translation (3 floats), read-only. |
| `const float * getScalef() const` | Returns the scale (3 floats), read-only. |
| `const float * getRotatef() const` | Returns the rotation (angle and axis, 4 floats), read-only. |
| `std::uint64_t getRevision() const` | Returns the revision of the position, rotation and scale: a number from a process-wide counter taken every time a setter or reading the binary changes a value, so two `Transform`s with the same revision have the same values (copying a `Transform` copies its revision). 0 is a `Transform` with the default values that never changed. |
| `static std::uint64_t revisionGlobal()` | Returns the last revision handed out by the global counter: it changes every time any `Transform` in the process changes. |

#### Free and internal functions

| Function | Description |
|---|---|
| `void buildMatrixFromTransform(const class Transform * t,float outMatrix[16])` | Writes into `outMatrix` the matrix translation times axis-angle rotation (if the axis is not nearly zero) times scale of the `Transform`, in column order as 16 floats. |
| `void decomposeMatrixToTransform(float inMatrix[16],class Transform * t)` | Decomposes the matrix into translation, axis-angle rotation and scale and writes them to the `Transform`. Modifies nothing if the matrix or the result have non-finite values; if a column has an almost-zero scale it sets the translation, a null rotation and that scale to 0. |

### [`Objetos/Componentes/Escena/Transform.cpp`](../../FunshiEngineGL/src/Objetos/Componentes/Escena/Transform.cpp)

#### Free and internal functions

| Function | Description |
|---|---|
| `bool difieren(const float * a,const float * b,std::size_t n)` | Returns `true` if the `n` floats of `a` and `b` differ in any bit (compared with `memcmp`). |

## Objetos/Componentes/Interfaz

Game user interface components attached to scene objects. Includes the native Canvas components (canvas, rect transforms, images, panels, texts, buttons, groups and controls), the HTML interface component anchored to the game area and the unified `InterfazGrafica` component, which combines native, web and Kotlin layers with shared state.

### [`Objetos/Componentes/Interfaz/CanvasUI.h`](../../FunshiEngineGL/src/Objetos/Componentes/Interfaz/CanvasUI.h)

#### `class ComponenteUI`

Base template of the Canvas components that store a data struct from the scene serialization library (`funshi::escena`). Serializes and deserializes that data with the library's codecs, converts file paths between relative and absolute, and exposes read and write access to the data.

| Function | Description |
|---|---|
| `void serializeComponent(std::ostream * file) override` | Copies the data, converts its paths to relative ones and writes them to the stream with the scene library codec through `AdaptadorFlujo`. |
| `void deserializeComponent(std::istream * file) override` | Reads the data from the stream with the scene library codec and converts its paths to absolute. If the block is unreadable it writes a warning on `std::cerr` and leaves the default values. |
| `const Datos & datos() const` | Returns a constant reference to the component data. |
| `Datos & datos()` | Returns a mutable reference to the component data. |
| `void fijarDatos(const Datos & datos)` | Replaces the component's data with a copy of `datos`. |

#### `class Canvas`

Root component of a Canvas: the object that has it and its descendants with `RectTransformUI` and a visual component form the interface, drawn in hierarchy order. Besides its serializable data, it keeps the non-persisted game state: the `LienzoUI` with the widgets generated in the last frame and the `SistemaUI` with the mouse interaction.

| Function | Description |
|---|---|
| `LienzoUI & lienzo()` | Returns the canvas with the widgets generated from the Canvas elements. |
| `const LienzoUI & lienzo() const` | Returns the canvas with the generated widgets, in read-only mode. |
| `SistemaUI & sistema()` | Returns the interaction system that tracks which widget has the mouse. |
| `const SistemaUI & sistema() const` | Returns the Canvas's interaction system, in read-only mode. |

#### `class RectTransformUI`

Canvas element component with the element's rectangular transformation (anchoring, position and size) defined by `funshi::escena::RectTransformUI`.

#### `class ImagenUI`

Canvas visual component that draws an image with the data of `funshi::escena::ImagenUI`, including a texture path that is stored relative to the project assets.

#### `class PanelUI`

Canvas visual component that draws a rectangular panel with the data of `funshi::escena::PanelUI`.

#### `class TextoUI`

Canvas visual component that draws text with the data of `funshi::escena::TextoUI`.

#### `class BotonUI`

Canvas visual component that represents an interactive button with the data of `funshi::escena::BotonUI`.

#### `struct DatosGrupoUI`

Data of `GrupoUI`: opacity `alfa` (1 by default), whether the descendants are interactive, and whether the group blocks the mouse.

#### `class GrupoUI`

Canvas component that applies an inherited opacity and interactivity to all descendants of its element, without modifying their own colors. It is serialized in a binary format with the `FUG1` signature.

| Function | Description |
|---|---|
| `const DatosGrupoUI & datos() const` | Returns a constant reference to the group data. |
| `DatosGrupoUI & datos()` | Returns a mutable reference to the group data. |
| `void fijarDatos(const DatosGrupoUI & d)` | Replaces the group data. |
| `void serializeComponent(std::ostream * file) override` | Writes the `FUG1` signature, the format version, the alpha and the interactivity and mouse-blocking flags as bytes. |
| `void deserializeComponent(std::istream * file) override` | Restores the default values and, if the signature and version are valid, reads the alpha (clamped to [0, 1]) and the interactivity and mouse-blocking flags. |

#### `struct DatosDeslizadorUI`

Data of `DeslizadorUI`: minimum, maximum and current values, adjustment step (0 for continuous), whether it is interactive, and the background, fill and knob colors.

#### `class DeslizadorUI`

Native Canvas control that represents a horizontal slider. It is serialized in a binary format with the `FUD1` signature.

| Function | Description |
|---|---|
| `const DatosDeslizadorUI & datos() const` | Returns a constant reference to the slider data. |
| `DatosDeslizadorUI & datos()` | Returns a mutable reference to the slider data. |
| `void fijarDatos(const DatosDeslizadorUI & d)` | Replaces the slider data. |
| `void serializeComponent(std::ostream * file) override` | Writes the `FUD1` signature, the version, the range, the value, the step, the interactivity flag and the three slider colors. |
| `void deserializeComponent(std::istream * file) override` | Restores the default values and, if the signature and version are valid, reads the slider's range, value, step, interactivity and colors. |

#### `struct DatosCasillaUI`

Data of `CasillaUI`: whether it is checked, whether it is interactive, the label text, the font size, and the background, check mark and text colors.

#### `class CasillaUI`

Native Canvas control that represents a labeled checkbox. It is serialized in a binary format with the `FUC1` signature.

| Function | Description |
|---|---|
| `const DatosCasillaUI & datos() const` | Returns a constant reference to the checkbox data. |
| `DatosCasillaUI & datos()` | Returns a mutable reference to the checkbox data. |
| `void fijarDatos(const DatosCasillaUI & d)` | Replaces the checkbox data. |
| `void serializeComponent(std::ostream * file) override` | Writes the `FUC1` signature, the version, the checked and interactive flags, the text, the font size and the checkbox colors. |
| `void deserializeComponent(std::istream * file) override` | Restores the default values and, if the signature and version are valid, reads the flags, the text, the font size and the colors; stops if the text cannot be read. |

#### `struct DatosDesplegableUI`

Data of `DesplegableUI`: list of options, selected index, whether it is interactive, font size, and background, list, highlight and text colors.

#### `class DesplegableUI`

Native Canvas control that represents a drop-down list of options. It is serialized in a binary format with the `FUL1` signature.

| Function | Description |
|---|---|
| `const DatosDesplegableUI & datos() const` | Returns a constant reference to the dropdown list data. |
| `DatosDesplegableUI & datos()` | Returns a mutable reference to the dropdown list data. |
| `void fijarDatos(const DatosDesplegableUI & d)` | Replaces the dropdown list data. |
| `void serializeComponent(std::ostream * file) override` | Writes the `FUL1` signature, the version, the count and text of each option, the selected index, the interactivity, the font size and the four colors. |
| `void deserializeComponent(std::istream * file) override` | Restores the default values and, if the signature and version are valid, reads up to 1024 options, the selected index, the interactivity, the font size and the colors; stops if any option cannot be read. |

#### Free and internal functions

| Function | Description |
|---|---|
| `template<typename Datos> void rutasParaGuardar(Datos &)` | Generic template that does not modify the data: Canvas data types without file paths require no conversion on save. |
| `template<typename Datos> void rutasAlCargar(Datos &)` | Generic template that does not modify the data: Canvas data types without file paths require no conversion on load. |
| `void rutasParaGuardar(funshi::escena::ImagenUI & datos)` | Converts the texture path of the `ImagenUI` data into a path relative to the project's assets root to save it in the scene. |
| `void rutasAlCargar(funshi::escena::ImagenUI & datos)` | If the texture path of the `ImagenUI` data is not empty, converts it to an absolute path after loading it from the scene. |
| `GameObject * canvasQueContiene(GameObject & objeto)` | Traverses `objeto` and its ancestors and returns the first one that has a `Canvas` component, or `nullptr` if none has one. |

### [`Objetos/Componentes/Interfaz/CanvasUI.cpp`](../../FunshiEngineGL/src/Objetos/Componentes/Interfaz/CanvasUI.cpp)

#### Free and internal functions

| Function | Description |
|---|---|
| `void escribirStr(std::ostream * f,const std::string & s)` | Writes to the stream the string's length as a 32-bit unsigned integer followed by its bytes. |
| `bool leerStr(std::istream * f,std::string & out,std::uint32_t limite=65536u)` | Reads from the stream a string preceded by its 32-bit length and stores it in `out`. Returns `false` if the read fails or the length exceeds `limite` (65536 by default). |

### [`Objetos/Componentes/Interfaz/InterfaceComponent.h`](../../FunshiEngineGL/src/Objetos/Componentes/Interfaz/InterfaceComponent.h)

#### `enum AnclaInterfaz`

Anchor position of an interface relative to the game area, on a three-by-three grid: `ArribaIzquierda`, `ArribaCentro`, `ArribaDerecha`, `MedioIzquierda`, `Centro`, `MedioDerecha`, `AbajoIzquierda`, `AbajoCentro` and `AbajoDerecha`. Its numeric value is serialized.

#### `class InterfaceComponent`

Component that associates with an object a player interface defined in a project `.html` file, displayed as a HUD in front of the main camera in game mode. Stores the path, whether it is active, the anchor, the offset, the automatic or fixed size, and the stacking order `z` among interfaces.

| Function | Description |
|---|---|
| `void serializeComponent(std::ostream * file) override` | Writes a format marker, the HTML path relative to the project's assets, the active flag, the anchor, the offset, the size mode, the size and `z`. |
| `void deserializeComponent(std::istream * file) override` | Reads the format marker and, if present, the path (converted to absolute, maximum 4096 bytes), the activation, the anchor (Center if invalid), the offset, the size and `z`. Without the marker, interprets the header as the length of an asset name of up to 256 bytes and loads it as the path, leaving the rest at their defaults. |
| `InterfaceComponent() = default` | Default constructor: no path, active, anchored to the center, no offset, with automatic size and `z` equal to 0. |
| `const std::string & getRutaHtml() const` | Returns the path of the interface's `.html` file; empty if there is none. |
| `void setRutaHtml(const std::string & ruta)` | Assigns the path of the interface's `.html` file. |
| `bool estaActiva() const` | Returns `true` if the interface is active and must be shown. |
| `void setActivo(bool valor)` | Enables or disables the interface. |
| `AnclaInterfaz getAncla() const` | Returns the interface's anchor relative to the game area. |
| `void setAncla(AnclaInterfaz valor)` | Assigns the interface anchor. |
| `const glm::vec2 & getDesplazamiento() const` | Returns the interface's offset measured from its anchor. |
| `void setDesplazamiento(const glm::vec2 & valor)` | Assigns the interface's offset from its anchor. |
| `bool usaTamanoAuto() const` | Returns `true` if the size is determined by the HTML's CSS. |
| `void setTamanoAuto(bool valor)` | Chooses between automatic size, determined by the CSS, or fixed size. |
| `const glm::vec2 & getTamano() const` | Returns the fixed size of the interface, used when automatic sizing is disabled. |
| `void setTamano(const glm::vec2 & valor)` | Assigns the interface's fixed size. |
| `float getZ() const` | Returns the stacking order of the interface relative to the others. |
| `void setZ(float valor)` | Assigns the interface's stacking order. |

### [`Objetos/Componentes/Interfaz/InterfazGrafica.h`](../../FunshiEngineGL/src/Objetos/Componentes/Interfaz/InterfazGrafica.h)

#### `enum TipoCapaInterfaz`

Type of engine that drives an `InterfazGrafica` layer: `Nativa` (`LienzoUI` widgets), `Web` (HTML/CSS/JS) or `Kotlin` (declarative interface in Kotlin).

#### `struct ConfigCapaWeb`

Configuration of a web layer: HTML path, anchor, offset, automatic or fixed size, and size.

#### `struct ConfigCapaKotlin`

Configuration of a Kotlin layer: path of the `.kt` script, name of the interface class and parameters in JSON.

#### `class EstadoInterfazCompartido`

Key-value store of JSON values shared by all layers of an `InterfazGrafica`. Keeps a revision counter that increases with each change, is serialized as a JSON object and resolves `{{clave}}` placeholders in texts.

| Function | Description |
|---|---|
| `bool establecer(const std::string & clave,const std::string & valorJson)` | Stores `valorJson` under `clave` and increments the revision if the value changed. Returns `false` if the key is empty. |
| `std::string leer(const std::string & clave) const` | Returns the JSON stored under `clave`, or an empty string if it does not exist. |
| `bool existe(const std::string & clave) const` | Returns `true` if there is a value stored under `clave`. |
| `void limpiar()` | Clears all values and increments the revision if there were any. |
| `const std::map<std::string,std::string> & entradas() const` | Returns the complete map of JSON keys and values. |
| `std::size_t revision() const` | Returns the revision counter, which changes with every modification of the state. |
| `std::string serializarJson() const` | Returns the state as a JSON object; values that are not valid JSON are stored as strings. |
| `bool deserializarJson(const std::string & jsonObjeto)` | Parses `jsonObjeto` and adds or replaces each of its keys with the value dumped as JSON, incrementing the revision. Returns `false` if the text is not a valid JSON object. |
| `std::string resolverPlaceholders(const std::string & texto) const` | Returns `texto` with each `{{clave}}` placeholder replaced by the stored readable value; placeholders for nonexistent keys or without a closing marker are left unchanged. |

#### `struct CapaInterfaz`

Sortable layer within an `InterfazGrafica`, with identifier, type, enablement and local order `zLocal`. Contains the data for each type (native canvas, web and Kotlin configuration) and the non-serialized runtime state: the interaction system, the adapter `InterfaceComponent` for the web layer, and the handle and error of the Kotlin instance.

| Function | Description |
|---|---|
| `CapaInterfaz() = default` | Default constructor: active native layer with `zLocal` 0 and no runtime state. |
| `CapaInterfaz(const CapaInterfaz & otra)` | Copies the identifier, type, enablement, `zLocal`, native canvas, and web and Kotlin configurations; the runtime state (interaction system, web adapter and Kotlin instance) is not copied. |
| `CapaInterfaz & operator =(const CapaInterfaz & otra)` | Destroys its own Kotlin instance if it exists, copies the configurable data from `otra` and resets the interaction system, the web adapter and the Kotlin error. |
| `CapaInterfaz(CapaInterfaz &&) = default` | Defaulted move constructor. |
| `CapaInterfaz & operator =(CapaInterfaz &&) = default` | Default move assignment operator. |
| `InterfaceComponent * sincronizarAdaptadorWeb(bool componenteActivo,float zComponente)` | In a web layer, creates the adapter `InterfaceComponent` if needed and copies the path, anchor, offset and size to it, with combined activation and `z` equal to `zComponente + zLocal * 0.001`. Returns the adapter, or `nullptr` if the layer is not web. |

#### `class InterfazGrafica`

Unified component for the game's graphical interfaces that groups native, web and Kotlin layers with stacking order by `z` and `zLocal`, input dispatch from the top layer to the bottom one, and an `EstadoInterfazCompartido`. It is serialized in a binary block with the `IGU1` marker.

| Function | Description |
|---|---|
| `InterfazGrafica() = default` | Default constructor: active, with `z` 0, no layers and an empty shared state. |
| `bool estaActiva() const` | Returns `true` if the component is active. |
| `void setActiva(bool valor)` | Enables or disables the component. |
| `float getZ() const` | Returns the component's stacking order. |
| `void setZ(float valor)` | Assigns the component's stacking order. |
| `EstadoInterfazCompartido & estado()` | Returns the state shared between layers, mutable. |
| `const EstadoInterfazCompartido & estado() const` | Returns the state shared between layers, read-only. |
| `std::vector<CapaInterfaz> & capas()` | Returns the modifiable list of layers. |
| `const std::vector<CapaInterfaz> & capas() const` | Returns the list of layers in read-only mode. |
| `CapaInterfaz * buscarCapa(const std::string & id)` | Returns the layer with identifier `id`, or `nullptr` if it does not exist. |
| `const CapaInterfaz * buscarCapa(const std::string & id) const` | Returns the constant layer with identifier `id`, or `nullptr` if it does not exist. |
| `CapaInterfaz & agregarCapaNativa(const std::string & id,float zLocal=0.0f)` | Appends a native layer with `zLocal` and returns it; if `id` is empty it generates `capa_nativa_<n>`. |
| `CapaInterfaz & agregarCapaWeb(const std::string & id,const std::string & rutaHtml="",float zLocal=0.0f)` | Appends a web layer with the given HTML path and `zLocal` and returns it; if `id` is empty it generates `capa_web_<n>`. |
| `CapaInterfaz & agregarCapaKotlin(const std::string & id,const std::string & rutaScriptKt="",const std::string & nombreClase="",float zLocal=0.0f)` | Appends a Kotlin layer with the given script, class and `zLocal` and returns it; if `id` is empty it generates `capa_kotlin_<n>`. |
| `bool quitarCapa(const std::string & id)` | Removes the first layer with identifier `id`. Returns `false` if it does not exist. |
| `bool quitarCapaIndice(std::size_t indice)` | Destroys the Kotlin instance of the layer at `indice` if it exists and removes it from the list. Returns `false` if the index is out of range. |
| `bool moverCapa(std::size_t desde,std::size_t hasta)` | Moves the layer from position `desde` to position `hasta`. Returns `false` if any index is out of range or they are equal. |
| `std::vector<CapaInterfaz * > capasActivasOrdenadas()` | Returns pointers to the active layers stably sorted by ascending `zLocal` (back to front); empty if the component is inactive. |
| `bool actualizarInteraccion(const EntradaUI & entrada,float anchoPantalla,float altoPantalla)` | Updates the interaction of the layers with `actualizarInteraccionFiltrando` and returns `true` if any interactive layer captured the pointer. |
| `EntradaUI actualizarInteraccionFiltrando(const EntradaUI & entrada,float anchoPantalla,float altoPantalla,bool * outCapturoAlgo=nullptr)` | Synchronizes the Kotlin layers with their script and traverses the native and Kotlin layers from front to back: computes their layout, updates the interaction, and removes the covered pointers from the input; in Kotlin layers it dispatches the clicks to its instance and resynchronizes if the state changed. Returns the remaining input and indicates in `outCapturoAlgo` whether there was a capture. |
| `bool hayInteractivoSobre() const` | Returns `true` if the component is active and any active native or Kotlin layer has an interactive widget under the pointer. |
| `static std::unique_ptr<InterfazGrafica> desdeInterfaceComponent(const InterfaceComponent & web,const std::string & idCapa="capa_web")` | Creates an `InterfazGrafica` with the activation and `z` of `web` and a single web layer `idCapa` that copies its path, anchor, offset and size. |
| `void serializeComponent(std::ostream * file) override` | Writes the `IGU1` marker, the version and a sized block containing the activation, `z`, the shared state in JSON and each layer with its data according to its type: native widgets, web configuration or Kotlin configuration, with paths relative to the project. |
| `void deserializeComponent(std::istream * file) override` | Validates the block's marker and size (setting a failure on the stream if it exceeds 8 MiB) and reads the activation, `z`, the shared state and up to 256 layers with their data and absolute paths. Destroys the Kotlin instances of the existing layers and replaces them with the ones read; an unreadable layer stops reading. |
| `~InterfazGrafica()` | Destroys in `MotorInterfazKotlin` the Kotlin instances associated with the layers. |

#### Free and internal functions

| Function | Description |
|---|---|
| `inline const char * nombreTipoCapaInterfaz(TipoCapaInterfaz tipo)` | Returns the textual name of the layer type: `nativa`, `web` or `kotlin`. |
| `inline bool tipoCapaInterfazDesdeNombre(const std::string & nombre,TipoCapaInterfaz & out)` | Converts a name into `TipoCapaInterfaz`, accepting synonyms (`native`/`ui`, `html`, `kt`), and writes it into `out`. Returns `false` if the name does not correspond to any type. |

### [`Objetos/Componentes/Interfaz/InterfazGrafica.cpp`](../../FunshiEngineGL/src/Objetos/Componentes/Interfaz/InterfazGrafica.cpp)

#### Free and internal functions

| Function | Description |
|---|---|
| `void escribirStr(std::ostream & out,const std::string & s)` | Writes `s` to the binary stream as a `std::size_t` length followed by its bytes. |
| `bool leerStr(std::istream & in,std::string & s,std::size_t cota)` | Reads a string preceded by its length as `std::size_t`. Returns `false` if the read fails or the length exceeds `cota`. |
| `void escribirWidgetBin(std::ostream & out,const WidgetUI & w)` | Writes in binary a `WidgetUI` of a native layer: identifier, type, anchor, offset, size, background and text colors, text, relative texture path, text size, visibility, alignment and line wrapping. |
| `bool leerWidgetBin(std::istream & in,WidgetUI & w)` | Reads a `WidgetUI` written by `escribirWidgetBin`, converts the texture path to absolute and replaces an out-of-range type, anchor or alignment with default values. Returns `false` if the stream fails or a string exceeds its limit. |
| `std::string valorLegibleDeJson(const std::string & rawJson)` | Interprets `rawJson`: returns the content without quotes if it is a JSON string, its compact dump if it is another value, or the original text if it is not valid JSON. |

## Objetos/Componentes/Juego2D

Components specific to 2D games. Includes `Animador2D`, which animates grid-based sprite sheets with an optional state machine, and `Tilemap`, a layered tile grid with its atlas, collision map and draw cache, together with the editor brush tools that modify it and record the changes for undo.

### [`Objetos/Componentes/Juego2D/Animador2D.h`](../../FunshiEngineGL/src/Objetos/Componentes/Juego2D/Animador2D.h)

#### `class Animador2D`

Component that animates a sprite sheet: splits the texture of the sibling `SpriteRenderer` into a grid of columns by rows and steps through a range of frames at a fixed fps, writing the UV region of each frame into the sprite. It can delegate texture, grid, range, fps and loop to an animation state graph (`.animgraph.json`) evaluated by a `MaquinaEstadosAnimacion`. The current frame and the accumulated time are not serialized.

| Function | Description |
|---|---|
| `Animador2D()` | Default constructor: 1x1 grid, full range, 8 fps, looping, playing, and without a state graph. |
| `int getColumnas() const` | Returns the number of columns in the sprite sheet grid. |
| `void setColumnas(int columnas)` | Assigns the number of columns of the grid. |
| `int getFilas() const` | Returns the number of rows in the sprite sheet grid. |
| `void setFilas(int filas)` | Assigns the number of rows of the grid. |
| `int getPrimerFrame() const` | Returns the index of the first frame of the animated range. |
| `void setPrimerFrame(int frame)` | Assigns the index of the first frame of the animated range. |
| `int getUltimoFrame() const` | Returns the index of the last frame in the range; a negative value indicates the last frame of the grid. |
| `void setUltimoFrame(int frame)` | Assigns the last frame of the range; a negative value indicates the last one in the grid. |
| `float getFps() const` | Returns the animation speed in frames per second. |
| `void setFps(float fps)` | Assigns the animation speed in frames per second. |
| `bool getBucle() const` | Returns `true` if the animation returns to the first frame when it ends. |
| `void setBucle(bool bucle)` | Enables or disables looping. |
| `bool getReproduciendo() const` | Returns `true` if the animation advances over time. |
| `void setReproduciendo(bool reproduciendo)` | Plays or pauses the animation. |
| `int getFrameActual() const` | Returns the index of the frame currently shown. |
| `int getTotalFrames() const` | Returns the total number of frames in the grid (columns by rows). |
| `void reiniciar()` | Returns to the first frame of the range (0 if negative), resets the accumulated time to zero and clears the clip-finished flag. |
| `const std::string & rutaGrafoEstado() const` | Returns the path of the assigned animation state graph; empty if there is none. |
| `void setRutaGrafoEstado(const std::string & ruta)` | Assigns the state graph path and reloads it from disk. |
| `void setGrafoEnMemoria(std::shared_ptr<const GrafoAnimacion> grafo)` | Uses a graph already loaded in memory, clears the error, resets the state machine with it and applies the initial state's parameters without touching the sprite's texture. |
| `const std::shared_ptr<const GrafoAnimacion> & grafo() const` | Returns the loaded state graph, or an empty pointer if there is none. |
| `const std::string & errorGrafo() const` | Returns the message of the last graph load error; empty if it loaded correctly. |
| `void recargarGrafoEstado()` | Loads the graph from the assigned path (converted to absolute) and resets the state machine with it, applying the initial state. Without a path or if the load fails it leaves the machine without a graph; in the second case it stores the error message. |
| `MaquinaEstadosAnimacion & maquinaEstados()` | Returns the animation state machine, mutable. |
| `const MaquinaEstadosAnimacion & maquinaEstados() const` | Returns the animation state machine, in read-only mode. |
| `void setParamBool(const std::string & nombre,bool valor)` | Assigns a boolean parameter of the state machine. |
| `void setParamInt(const std::string & nombre,int valor)` | Assigns an integer parameter of the state machine. |
| `void setParamFloat(const std::string & nombre,float valor)` | Assigns a real-valued parameter of the state machine. |
| `void dispararTrigger(const std::string & nombre)` | Activates a state machine trigger. |
| `std::string nombreEstadoActual() const` | Returns the name of the current state of the state machine. |
| `void aplicarFrameActual(GameObject & owner)` | Writes the UV region of the current frame into `owner`'s `SpriteRenderer` without advancing time, first correcting the frame if it is out of range. Does nothing if the grid is invalid or there is no sprite. |
| `void onLoaded(GameObject & owner) override` | When the object loads, reloads the state graph if it has a path and applies its state (including the sprite texture), and then applies the UV region of the current frame. |
| `void onUpdate(GameObject & owner,float deltaTime) override` | With a graph, applies the state if it changed or if a transition fires. If it is playing, advances the frames according to `deltaTime` with a maximum of 200 steps per call, returning to the start in a loop or stopping and marking the clip as finished. Always updates the sprite's UV region. |
| `void serializeComponent(std::ostream * file) override` | Writes the `FA22` signature, columns, rows, first and last frame, fps, the loop and playback flags and the graph path relative to the project. |
| `void deserializeComponent(std::istream * file) override` | Reads the data with signature `FA21` or `FA22`, clamping grid, range and fps (8 if invalid), and the graph path only with `FA22`; resets the playback state to the first frame. With another signature it rewinds the stream and modifies nothing. |
| `int finEfectivo() const` | Returns the index of the effective last frame: the last of the grid if `ultimoFrame` is negative, or `ultimoFrame` clamped to the grid. |
| `void aplicarEstadoActual(GameObject * owner)` | Copies to the animator the grid, range, fps (8 if invalid) and loop of the machine's current state, restarts playback at the first frame and, if `owner` is not null and the state defines a texture, assigns it to the `SpriteRenderer` when it differs. Does nothing without a current state. |

### [`Objetos/Componentes/Juego2D/Animador2D.cpp`](../../FunshiEngineGL/src/Objetos/Componentes/Juego2D/Animador2D.cpp)

#### Free and internal functions

| Function | Description |
|---|---|
| `int acotar(int valor,int minimo,int maximo)` | Returns `valor` clamped to the interval [`minimo`, `maximo`]. |
| `void escribirRuta(std::ostream * file,const std::string & ruta)` | Writes the path's length as a 32-bit integer followed by its bytes. |
| `void leerRuta(std::istream * file,std::string & ruta)` | Reads a path preceded by its 32-bit length; if the length exceeds 4096 bytes it skips those bytes in the stream and leaves the path empty. |

### [`Objetos/Componentes/Juego2D/PincelTilemap.h`](../../FunshiEngineGL/src/Objetos/Componentes/Juego2D/PincelTilemap.h)

#### `struct CeldaTilemap`

Integer coordinates (`x`, `y`) of a cell in a tilemap layer; row 0 is the top one.

#### `struct CambioTile`

Record of a tilemap cell change for undo and redo: layer, coordinates, previous id and new id.

#### Free and internal functions

| Function | Description |
|---|---|
| `std::optional<CeldaTilemap> celdaDesdeLocal(const Tilemap & tilemap,int capa,float lx,float ly)` | Converts the point in the object's local coordinates (`lx`, `ly`) to the cell of the given layer, where cell (x, y) spans [x, x+1] in X and [-(y+1), -y] in Y. Returns empty if the layer does not exist, the point is not finite or it falls outside the grid. |
| `std::vector<CambioTile> pintar(Tilemap & tilemap,int capa,CeldaTilemap celda,std::uint32_t id)` | Paints a cell of the layer with `id` (0 erases) and returns the list of effective changes, empty if the cell is outside the layer or already had that value. |
| `std::vector<CambioTile> rellenar(Tilemap & tilemap,int capa,CeldaTilemap celda,std::uint32_t id)` | Fills with `id` the contiguous region (four neighbours) of cells with the same value as the starting cell, using an explicit stack, and returns the applied changes. Does nothing if the cell is out of bounds or already has that value. |
| `std::vector<CambioTile> rectangulo(Tilemap & tilemap,int capa,CeldaTilemap a,CeldaTilemap b,std::uint32_t id)` | Paints with `id` all the cells of the rectangle between corners `a` and `b`, inclusive and in any order, clipped to the layer. Returns the effective changes. |
| `void deshacer(Tilemap & tilemap,const std::vector<CambioTile> & cambios)` | Walks the changes in reverse order and restores each cell's previous value. |
| `void rehacer(Tilemap & tilemap,const std::vector<CambioTile> & cambios)` | Iterates over the changes in order and reapplies the new value to each cell. |

### [`Objetos/Componentes/Juego2D/PincelTilemap.cpp`](../../FunshiEngineGL/src/Objetos/Componentes/Juego2D/PincelTilemap.cpp)

#### Free and internal functions

| Function | Description |
|---|---|
| `bool dentro(const CapaTilemap & c,int x,int y)` | Returns `true` if cell (`x`, `y`) is within the layer's dimensions. |
| `void aplicarUna(Tilemap & tilemap,int capa,int x,int y,std::uint32_t id,std::vector<CambioTile> & cambios)` | Paints the cell with `id` if its current value is different and appends to `cambios` the record with the previous and new value. |

### [`Objetos/Componentes/Juego2D/Tilemap.h`](../../FunshiEngineGL/src/Objetos/Componentes/Juego2D/Tilemap.h)

#### `struct CapaTilemap`

Layer of a `Tilemap`: name, visibility, whether it generates collision, dimensions and grid of tile ids (0 is an empty cell and the rest index the tileset), plus a local transformation (position, rotation in Z, and scale in X and Y) relative to the object. Its gizmo-editable `Transform` is not serialized.

#### `class Tilemap`

2D tile map component: stores the path of an external JSON tileset with its atlas and per-tile collisions, and a list of per-cell editable layers. Bakes the visible layers into a single mesh, cached by revision, that the renderer consumes, and its revision counter lets rendering and physics detect changes. It does not depend on OpenGL or on the physics engine.

| Function | Description |
|---|---|
| `Tilemap()` | Creates a tilemap with no tileset or layers and assigns it a unique instance identifier taken from a global atomic counter. |
| `const std::string & getRutaTileset() const` | Returns the path of the assigned tileset. |
| `void setRutaTileset(const std::string & ruta)` | Assigns the tileset path, absolute or relative to the assets, and reloads its metadata. |
| `const Tileset & getTileset() const` | Returns the loaded tileset. |
| `bool tilesetValido() const` | Returns `true` if the tileset was loaded correctly. |
| `const std::string & getUltimoErrorTileset() const` | Returns the message of the last error when loading or saving the tileset. |
| `void recargarTileset()` | Rereads from disk the tileset JSON at the assigned path, stores the error if it fails and increments the revision. |
| `std::string rutaImagenTileset() const` | Returns the absolute path of the tileset's atlas image, or an empty string if there is no tileset path. |
| `int cantidadCapas() const` | Returns the number of layers. |
| `const CapaTilemap * capa(int indice) const` | Returns the layer at `indice`, or `nullptr` if it is out of range. |
| `CapaTilemap * capa(int indice)` | Returns the modifiable layer at `indice`, or `nullptr` if it is out of range. |
| `int agregarCapa(const std::string & nombre,int ancho,int alto,bool colision)` | Adds a visible layer with all its cells empty and the local `Transform` initialized, and increments the revision. Returns its index, or -1 if the dimensions are not between 1 and 4096 or there are already 256 layers. |
| `bool eliminarCapa(int indice)` | Removes the layer at `indice` and increments the revision. Returns `false` if the index is invalid. |
| `bool moverCapa(int indice,int nuevoIndice)` | Moves the layer from `indice` to `nuevoIndice` and increments the revision. Returns `false` if any index is invalid or they are equal. |
| `std::string generarNombreCapaUnico(const std::string & base="Capa") const` | Returns the first name of the form `<base> <n>` not used by any layer; with an empty `base` it uses `Capa`. |
| `void setCapaVisible(int indice,bool visible)` | Changes the layer's visibility and increments the revision if the value changed. |
| `void setCapaColision(int indice,bool colision)` | Indicates whether the layer generates collision and increments the revision if the value changed. |
| `void setCapaNombre(int indice,const std::string & nombre)` | Renames the layer; an empty name is replaced by `Capa`. |
| `void setCapaPosicion(int indice,float x,float y,float z)` | Assigns the layer's local position, updates its `Transform` and increments the revision if it changed. |
| `void setCapaRotacionZ(int indice,float grados)` | Assigns the layer's rotation in degrees around Z, updates its `Transform` and increments the revision if it changed. |
| `void setCapaEscala(int indice,float sx,float sy)` | Assigns the layer's X and Y scale, enforcing a minimum absolute value of 0.0001 that keeps the sign; updates its `Transform` and increments the revision if it changed. |
| `Transform * transformDeCapa(int indice)` | Returns the layer's local `Transform`, creating and synchronizing it if it does not exist, or `nullptr` if the index is invalid. |
| `void sincronizarDesdeTransformCapa(int indice)` | Reads position, rotation and scale from the layer's `Transform` (for example, after manipulating it with the gizmo), takes only the rotation around Z, discards non-finite values and applies them to the layer; then normalizes the `Transform`'s rotation and scale. |
| `int capaConGizmoActivo() const` | Returns the index of the layer with the gizmo enabled, or -1 if none. |
| `void setGizmoCapa(int indice,bool activo)` | Enables or disables the layer's gizmo; enabling it disables it on the other layers, so that only one has it. |
| `void matrizLocalCapa(int indice,float out[16]) const` | Writes into `out` the layer's 4x4 matrix in column order T(position)·Rz(rotation)·S(scaleX, scaleY, 1); if the index is invalid it leaves the identity. |
| `void pintar(int indice,int x,int y,std::uint32_t id)` | Assigns `id` to cell (`x`, `y`) of the layer (0 empties it) and increments the revision if it changed; ignores invalid cells or layers. |
| `std::uint32_t tileEn(int indice,int x,int y) const` | Returns the id of cell (`x`, `y`) of the layer, or 0 if the layer or the cell is invalid. |
| `ColisionTile colisionDeTile(std::uint32_t id) const` | Returns the collision shape defined in the tileset for tile `id`. |
| `bool fijarColisionTile(std::uint32_t id,const ColisionTile & colision,bool guardarEnDisco=true)` | Assigns the collision shape of tile `id` in the tileset, increments the revision and, if `guardarEnDisco`, writes the tileset JSON. Returns `false` if the tileset is invalid, the id is out of range or the write fails. |
| `std::uint64_t idInstancia() const` | Returns the unique identifier of this running instance. |
| `std::uint64_t revision() const` | Returns the revision counter, which changes with every edit of tiles, layers or tileset. |
| `bool construirGeometria(Mesh & out) const` | Generates in `out` one quad per non-empty cell of each visible layer, with the layer's transformation, the atlas UVs and normal +Z, in local space (1 tile = 1 unit, row 0 at the top). Returns `false` if the tileset is invalid or there are no painted cells. |
| `const Mesh & mallaHorneada() const` | Returns the cached baked mesh, rebuilding it with `construirGeometria` only if the revision changed; a map without cells returns an empty mesh. |
| `void onLoaded(GameObject & dueno) override` | Reloads the tileset from disk when the object loads. |
| `void serializeComponent(std::ostream * file) override` | Writes the `FTM1` signature, version 2, the tileset path relative to the project and, per layer, name, visibility and collision flags, dimensions, local transform and the id grid. |
| `void deserializeComponent(std::istream * file) override` | Reads the format with signature `FTM1` in version 1 or 2, with an absolute path and up to 256 layers with a side clamped to 4096; version 2 includes each layer's transformation. Resets the tileset and increments the revision. With another signature it rewinds the stream without modifying anything. |

### [`Objetos/Componentes/Juego2D/Tilemap.cpp`](../../FunshiEngineGL/src/Objetos/Componentes/Juego2D/Tilemap.cpp)

#### Free and internal functions

| Function | Description |
|---|---|
| `vec3 transformarPuntoCapa(const CapaTilemap & c,float lx,float ly)` | Applies the layer's scale, rotation around Z and translation to local point (`lx`, `ly`) and returns the resulting point in the object's local space. |
| `void escribirCadena(std::ostream * file,const std::string & texto)` | Writes the text's length as a 32-bit integer followed by its bytes. |
| `void leerCadena(std::istream * file,std::string & texto,std::size_t cota)` | Reads a text preceded by its 32-bit length; if the length exceeds `cota`, skips those bytes and leaves the text empty so as not to misalign the stream. |
| `void sincronizarTransformDesdeCapa(CapaTilemap & c)` | Creates the layer's local `Transform` if it does not exist, with the gizmo disabled, and copies the layer's position, rotation around Z and scale to it. |

## Objetos/Componentes/Nucleo

Core of the component system. Defines the `Component` base with its serialization and hooks, the `CatalogoComponentes` that describes each type with its creators and panels, and the `ComponentFactory` that creates components by name.

### [`Objetos/Componentes/Nucleo/CatalogoComponentes.h`](../../FunshiEngineGL/src/Objetos/Componentes/Nucleo/CatalogoComponentes.h)

#### `enum DimensionesComponente`

Project dimension in which a component makes sense and is offered in the add component menu: `DosD`, `TresD` or `Ambas`.

#### `struct ContextoPanel`

Data received by the inspector panel creators: the inspected object and the services injected by the scene (`EditorController`, `AudioEngine`, project dimension and material preview, which may be `nullptr`).

#### `struct DescriptorComponente`

Metadata of a component type in the catalog: type name (key and persisted name), localizable text and Spanish label, alternative alias, dimensions, submenu, icon, prerequisite and its explanation, `soloRaiz`, `permiteMultiples` and `esCollider` flags, and the functions that create the component and its inspector panel.

#### `class CatalogoComponentes`

Singleton with the table of all the engine's component types, each described by a `DescriptorComponente`. It is queried by `ComponentFactory`, `Entity::addComponent` and the inspector to create components and panels, look up types by name, and apply the uniqueness policy.

| Function | Description |
|---|---|
| `static const CatalogoComponentes & instancia()` | Returns the single instance of the catalog, built on first access. |
| `const std::vector<DescriptorComponente> & descriptores() const` | Returns the list of component descriptors in the order in which they were registered. |
| `const DescriptorComponente * buscar(const std::string & nombre) const` | Normalizes the name to the simple type name (without namespace or `class`/`struct` prefix) and returns the descriptor whose name or alias matches, or `nullptr` if the type is not in the catalog. |
| `bool puedeAgregar(const GameObject & objeto,const std::string & tipo) const` | Returns whether the object accepts a new instance of the type: always if the type allows multiple, only if it has no `Collider` when it is a collider, and if it does not already have a component of that type in the other cases (including types outside the catalog). |
| `CatalogoComponentes()` | Registers the descriptors of all the engine's components (transform, camera, 3D and 2D rendering, terrain, shadows, colliders, rigid body, scripts, audio, effects, animation, and web and native interface) with their creator, panel, icon, dimensions, submenu, prerequisites and flags. |

#### Free and internal functions

| Function | Description |
|---|---|
| `inline bool dimensionesIncluyen(DimensionesComponente d,DimensionProyecto p)` | Returns `true` if the component's dimensions include the project's dimension: always for `Ambas` and only with an exact match for `DosD` or `TresD`. |

### [`Objetos/Componentes/Nucleo/Component.h`](../../FunshiEngineGL/src/Objetos/Componentes/Nucleo/Component.h)

#### `class Component`

Abstract base class of all components of a `GameObject`. Each derived class implements its serialization to a binary stream (file or memory) and can react after loading (`onLoaded`) and every frame (`onUpdate`).

| Function | Description |
|---|---|
| `virtual void serializeComponent(std::ostream * fileNamePathContentObject) = 0` | Writes the component's state to the output stream; each derived class implements it. |
| `virtual void deserializeComponent(std::istream * fileNamePathContentObject) = 0` | Reads the component's state from the input stream; each derived class implements it. |
| `virtual ~Component()` | Empty virtual destructor. |
| `void saveComponent(std::ostream * fileNamePathContentObject)` | Engine entry point for saving the component: forwards to `serializeComponent`. |
| `void loadComponent(std::istream * fileNamePathContentObject)` | Engine entry point for loading the component: forwards to `deserializeComponent`. |
| `virtual void onLoaded(GameObject &)` | Hook to apply the state to the owner: when a scene is loaded it is invoked after loading and adding all the object's components, in reading order; when a prefab is instantiated, right after loading the component and before adding it; the base implementation does nothing. |
| `virtual void onUpdate(GameObject &,float)` | Per-frame hook that `GameObject::update` invokes with the owner and the time delta; the base implementation does nothing. |

#### Free and internal functions

| Function | Description |
|---|---|
| `inline bool flujoSalidaValido(const std::ostream * flujo)` | Returns `true` if the output stream is not null and not in the `bad` state and, if it is a `std::ofstream`, it is open; for other streams, if it is in a good state. |
| `inline bool flujoEntradaValido(const std::istream * flujo)` | Returns `true` if the input stream is not null and not in the `bad` state and, if it is a `std::ifstream`, it is open; for other streams, if it is in a good state. |

### [`Objetos/Componentes/Nucleo/ComponentFactory.h`](../../FunshiEngineGL/src/Objetos/Componentes/Nucleo/ComponentFactory.h)

#### `class ComponentFactory`

Factory of components by type name, used when deserializing objects; delegates creation to the `CatalogoComponentes`.

| Function | Description |
|---|---|
| `static std::unique_ptr<Component> create(const std::string & typeName,GameObject & owner)` | Looks up the type in the catalog and creates the component for `owner` with its creator. Returns `nullptr` if the type is not registered, has no creator or its prerequisite is not met. |

## Objetos/Componentes/Render

Appearance data components consumed by the render layer: flat color, material with lighting and textures, per-mesh-region materials, 3D model with draw layer, impostor mode and deformable mesh, 2D sprite and skybox with fog. Includes the `IMaterial` and `IResolutorMateriales` interfaces, through which the renderer obtains each region's material without depending on the concrete components.

### [`Objetos/Componentes/Render/Color.h`](../../FunshiEngineGL/src/Objetos/Componentes/Render/Color.h)

#### `class Color`

Component that stores a flat RGB color of the object, exposed as an RGBA array with alpha 1. It is serialized with the `CLR1` signature and, when loaded, copies the color to the owning object's `auxColor` buffer, which the inspector uses.

| Function | Description |
|---|---|
| `void serializeComponent(std::ostream * file) override` | Writes the `CLR1` signature, version 1, the block size and the three RGB components as `float`. |
| `void deserializeComponent(std::istream * file) override` | Reads the format with signature `CLR1`, validating version and size (setting a failure on the stream if they are not valid) and skipping additional bytes of the block. Without the signature, rewinds and reads the color with the scene library codec through `AdaptadorFlujo`. Reports on `std::cerr` if the stream is not valid. |
| `Color()` | Creates the component with black color and alpha 1. |
| `void setColor(const color cor)` | Assigns the first three components of `cor` as the RGB color and sets alpha to 1. |
| `void setColor(float r,float g,float b)` | Assigns the RGB color and sets alpha to 1. |
| `void onLoaded(GameObject & owner) override` | Copies the RGBA color to the owning object's `auxColor` array after loading. |
| `const float * getColor() const` | Returns a pointer to the internal RGBA array of four `float`. |

### [`Objetos/Componentes/Render/IMaterial.h`](../../FunshiEngineGL/src/Objetos/Componentes/Render/IMaterial.h)

#### `class IMaterial`

Read-only interface of a material for the render layer: ambient, diffuse, specular and emission colors, shininess, paths of the diffuse, specular, normal and emission textures, UV scale and offset, double-sided, transparency mode with cutoff threshold, and optional custom shaders. It is implemented by `Material`; the optional properties have a default implementation.

| Function | Description |
|---|---|
| `virtual ~IMaterial() = default` | Default virtual destructor. |
| `virtual const float * getAmbient() const = 0` | Returns the material's ambient RGBA color. |
| `virtual const float * getDiffuse() const = 0` | Returns the material's diffuse RGBA color; the alpha channel is the opacity. |
| `virtual const float * getSpecular() const = 0` | Returns the material's RGBA specular color. |
| `virtual const float * getEmission() const = 0` | Returns the material's emission RGBA color. |
| `virtual float getShininess() const = 0` | Returns the specular shininess exponent. |
| `virtual const std::string & getDiffuseMapPath() const = 0` | Returns the path of the diffuse texture; empty if there is none. |
| `virtual const std::string & getSpecularMapPath() const = 0` | Returns the path of the specular texture; empty if there is none. |
| `virtual const std::string & getNormalMapPath() const = 0` | Returns the path of the normal map; empty if there is none. |
| `virtual const std::string & getEmissionMapPath() const = 0` | Returns the path of the emission texture; empty if there is none. |
| `virtual bool hasDiffuseMap() const = 0` | Returns `true` if the material has a diffuse texture. |
| `virtual bool hasSpecularMap() const = 0` | Returns `true` if the material has a specular texture. |
| `virtual bool hasNormalMap() const = 0` | Returns `true` if the material has a normal map. |
| `virtual bool hasEmissionMap() const = 0` | Returns `true` if the material has an emission texture. |
| `virtual const float * getUvScale() const` | Returns the UV coordinate scale; (1, 1) by default. |
| `virtual const float * getUvOffset() const` | Returns the UV coordinate offset; (0, 0) by default. |
| `virtual bool esDobleCara() const` | Returns `true` if back faces must be drawn even if the project culls back faces; `false` by default. |
| `virtual ModoTransparencia modoTransparencia() const` | Returns the material's transparency mode; `Opaco` by default. |
| `virtual float umbralRecorteAlfa() const` | Returns the alpha threshold used in cutout mode; 0.5 by default. |
| `virtual const std::string & getShaderFragmentPath() const` | Returns the path of the custom fragment shader; empty by default, which indicates the standard mesh shader. |
| `virtual const std::string & getShaderVertexPath() const` | Returns the path of the custom vertex shader; empty by default. |
| `virtual bool hasCustomShader() const` | Returns `true` if the material defines any custom shader path, fragment or vertex. |
| `virtual std::uint64_t revision() const` | Returns the revision of the material content: it changes with every value change and is never repeated across materials or changes, so it identifies a content. 0 means the material has no revision and the renderer keeps nothing computed from it. 0 by default. |

#### `enum IMaterial::ModoTransparencia`

Surface transparency mode: `Opaco` ignores alpha, `RecorteAlfa` discards fragments with alpha below the threshold in the opaque pass, and `Transparente` blends by alpha, sorted back to front and without writing depth.

### [`Objetos/Componentes/Render/IResolutorMateriales.h`](../../FunshiEngineGL/src/Objetos/Componentes/Render/IResolutorMateriales.h)

#### `class IResolutorMateriales`

Interface that decides which `IMaterial` corresponds to each region of an object's mesh. The renderer queries it per region without knowing whether the object has a single material, per-region materials or none; `ResolvedorMateriales` is the implementation.

| Function | Description |
|---|---|
| `virtual ~IResolutorMateriales() = default` | Default virtual destructor. |
| `virtual const IMaterial * materialDeRegion(const GameObject * objeto,const std::string & nombreRegion) const = 0` | Returns the material of the object's region `nombreRegion`, or `nullptr` if there is none; in that case the renderer uses the object's color or default values. |

### [`Objetos/Componentes/Render/Material.h`](../../FunshiEngineGL/src/Objetos/Componentes/Render/Material.h)

#### `class Material`

Material component of an object that implements `IMaterial`: lighting model colors, shininess, paths of the four textures, UV scale and offset, double-sided, transparency mode with threshold, and custom shader paths. It only contains data; it is serialized with the `FMtC`, `FMtD` or `FMtE` signatures depending on the fields used, and also reads the `FMtA`, `FMtB` and unsigned formats. Each setter, reading from disk and the constructor give it a new revision from a global counter.

| Function | Description |
|---|---|
| `void leerPathTextura(std::istream * file,std::string & out)` | Reads a path preceded by its 32-bit length and converts it to absolute. If the length exceeds 4096 bytes it skips those bytes and leaves the path empty. |
| `void tocar()` | Assigns the revision a new value from a global atomic counter; it is called by the constructor, each setter and `deserializeComponent`. |
| `void serializeComponent(std::ostream * file) override` | Writes the signature (`FMtE` if it uses transparency, a threshold other than 0.5 or custom shaders; `FMtD` if it is double-sided; otherwise `FMtC`), the colors, the shininess, the four relative texture paths, the UV scale and offset and, depending on the signature, the flags byte and the transparency and shader data. |
| `void deserializeComponent(std::istream * file) override` | Detects the signature and reads colors and shininess; depending on the format it reads the four textures, the UV scale and offset (a null scale becomes 1), double-sidedness, transparency and shaders, or only the diffuse texture with `FMtA`. Without a signature it rewinds and reads only colors and shininess. Missing fields are left at their defaults. |
| `Material()` | Creates the material with ambient 0.25, opaque white diffuse, specular 0.5, no emission, shininess 32, UV scale 1 and offset 0. |
| `void setAmbient(float r,float g,float b)` | Assigns the RGB ambient color with alpha 1. |
| `void setDiffuse(float r,float g,float b)` | Assigns the RGB diffuse color without modifying the opacity. |
| `void setDiffuseRgba(float r,float g,float b,float a)` | Assigns the RGB diffuse color and the opacity through `setOpacidad`. |
| `void setOpacidad(float a)` | Assigns the alpha of the diffuse color clamped to [0, 1]; a non-finite value is converted to 1. |
| `float getOpacidad() const` | Returns the opacity, the alpha channel of the diffuse color. |
| `void setSpecular(float r,float g,float b)` | Assigns the RGB specular color with alpha 1. |
| `void setEmission(float r,float g,float b)` | Assigns the RGB emission color with alpha 1. |
| `void setShininess(float value)` | Assigns the specular shininess exponent. |
| `void setUvScale(float u,float v)` | Assigns the UV scale; a component equal to 0 is replaced by 1. |
| `void setUvOffset(float u,float v)` | Assigns the UV offset. |
| `const float * getAmbient() const override` | Returns the ambient RGBA color. |
| `const float * getDiffuse() const override` | Returns the diffuse RGBA color. |
| `const float * getSpecular() const override` | Returns the RGBA specular color. |
| `const float * getEmission() const override` | Returns the emission RGBA color. |
| `float getShininess() const override` | Returns the shininess exponent. |
| `const float * getUvScale() const override` | Returns the material's UV scale. |
| `const float * getUvOffset() const override` | Returns the material's UV offset. |
| `void setDiffuseMapPath(const std::string & path)` | Assigns the diffuse texture path; an empty one removes it. |
| `void setSpecularMapPath(const std::string & path)` | Assigns the specular texture path; an empty one removes it. |
| `void setNormalMapPath(const std::string & path)` | Assigns the normal map path; an empty one removes it. |
| `void setEmissionMapPath(const std::string & path)` | Assigns the emission texture path; an empty one removes it. |
| `const std::string & getDiffuseMapPath() const override` | Returns the path of the diffuse texture. |
| `const std::string & getSpecularMapPath() const override` | Returns the path of the specular texture. |
| `const std::string & getNormalMapPath() const override` | Returns the path of the normal map. |
| `const std::string & getEmissionMapPath() const override` | Returns the path of the emission texture. |
| `bool hasDiffuseMap() const override` | Returns `true` if there is a diffuse texture path. |
| `bool hasSpecularMap() const override` | Returns `true` if there is a specular texture path. |
| `bool hasNormalMap() const override` | Returns `true` if there is a normal map path. |
| `bool hasEmissionMap() const override` | Returns `true` if there is an emission texture path. |
| `bool esDobleCara() const override` | Returns `true` if the material is double-sided. |
| `void setDobleCara(bool valor)` | Indicates whether the material draws its back faces. |
| `ModoTransparencia modoTransparencia() const override` | Returns the material's transparency mode. |
| `void setModoTransparencia(ModoTransparencia modo)` | Assigns the transparency mode. |
| `void setModoTransparencia(std::uint8_t modo)` | Assigns the transparency mode from its numeric value; values greater than 2 are converted to `Opaco`. |
| `float umbralRecorteAlfa() const override` | Returns the alpha cutout threshold. |
| `void setUmbralRecorteAlfa(float umbral)` | Assigns the alpha cutout threshold clamped to [0.01, 0.99]; a non-finite value is converted to 0.5. |
| `void setShaderFragmentPath(const std::string & path)` | Assigns the path of the custom fragment shader. |
| `void setShaderVertexPath(const std::string & path)` | Assigns the path of the custom vertex shader. |
| `const std::string & getShaderFragmentPath() const override` | Returns the path of the custom fragment shader. |
| `const std::string & getShaderVertexPath() const override` | Returns the path of the custom vertex shader. |
| `std::uint64_t revision() const override` | Returns the current revision of the material content (never 0). |

### [`Objetos/Componentes/Render/Material.cpp`](../../FunshiEngineGL/src/Objetos/Componentes/Render/Material.cpp)

#### Free and internal functions

| Function | Description |
|---|---|
| `void escribirPath(std::ostream * file,const std::string & path)` | Writes `path` to the binary stream as a `uint32_t` length followed by its bytes. |

### [`Objetos/Componentes/Render/Materiales.h`](../../FunshiEngineGL/src/Objetos/Componentes/Render/Materiales.h)

#### `class Materiales`

Per-region materials component: associates with each region of the mesh, identified by the name declared by the model file, its own `Material`. It also stores the region selected in the editor and is serialized with the `FMtR` signature.

| Function | Description |
|---|---|
| `void leerRegion(std::istream * file,Region & region)` | Reads the name of a region (if it exceeds 256 bytes it skips those bytes and leaves it unnamed) and loads its material with `loadComponent`. |
| `void escribirRegion(std::ostream * file,const Region & region)` | Writes the region's length and name followed by its material; if the region has no material it writes a default one to keep the format. |
| `void serializeComponent(std::ostream * file) override` | Writes the `FMtR` signature, the number of regions and each region with its material. |
| `void deserializeComponent(std::istream * file) override` | Empties the regions and, if the signature is `FMtR`, reads up to 1024 regions, discarding those left without a name. With an unknown signature it rewinds the stream and leaves the component empty; reports problems on `std::cerr`. |
| `Materiales()` | Creates the component with no regions and no selected region. |
| `const std::vector<Region> & regiones() const` | Returns the regions in the order in which they were added. |
| `std::size_t cantidadRegiones() const` | Returns the number of regions. |
| `bool agregarRegion(const std::string & nombre)` | Adds a region with a default material. Returns `false` if the name is empty or already exists. |
| `bool quitarRegion(const std::string & nombre)` | Removes the region with that name and adjusts the selection if it goes out of range. Returns `false` if it does not exist. |
| `const Region * region(const std::string & nombre) const` | Returns the region with that name, or `nullptr` if it does not exist. |
| `Region * region(const std::string & nombre)` | Returns the mutable region with that name, or `nullptr` if it does not exist. |
| `const Material * materialDe(const std::string & nombre) const` | Returns the material of the region with that name, or `nullptr` if it does not exist. |
| `Material * materialDe(const std::string & nombre)` | Returns the mutable material of the region with that name, or `nullptr` if it does not exist. |
| `int sincronizarCon(const std::vector<std::string> & nombres)` | Adds with the default material the regions of `nombres` that are missing, without removing existing ones, and returns how many it added. |
| `void setRegionSeleccionada(int indice)` | Assigns the index of the region being edited in the panel. |
| `int regionSeleccionada() const` | Returns the index of the selected region, or -1 if there is none. |

#### `struct Materiales::Region`

Mesh region with its name and the `Material` it owns.

### [`Objetos/Componentes/Render/Model.h`](../../FunshiEngineGL/src/Objetos/Componentes/Render/Model.h)

#### `class Model`

3D model component: stores the asset path and the loaded mesh, shared through the `AssetManager` when it is injected or loaded with Assimp otherwise. Defines the draw layer, a depth priority from -8 to 8 and the impostor mode, and allows a dynamic copy of the mesh for deforming it at runtime. It is serialized with the `MDL1` signature.

| Function | Description |
|---|---|
| `void cargarMalla()` | Discards the current mesh and the dynamic mesh and loads the one at the path, from the `AssetManager` if it is injected or with `AssimpMeshLoader` otherwise. If loading throws an exception, logs it in diagnostics and in `std::cerr` and leaves the model without a mesh. |
| `void setPath(std::string path)` | Copies the asset path, truncated to 4095 characters, and loads the mesh immediately. |
| `std::string getPath()` | Returns the path of the model's asset. |
| `std::uint8_t capaDibujo() const` | Returns the draw layer as an integer: 0 world, 1 foreground, 2 3D overlay. |
| `void setCapaDibujo(std::uint8_t capa)` | Assigns the draw layer; values greater than 2 are converted to 2. |
| `std::int8_t prioridadRender() const` | Returns the render priority, from -8 to 8; higher is drawn in front in case of overlap. |
| `void setPrioridadRender(int prioridad)` | Assigns the render priority clamped to [-8, 8]. |
| `bool esPrimerPlano() const` | Returns `true` if the model is in the foreground layer. |
| `void setPrimerPlano(bool primerPlano)` | Places the model in the foreground layer or in the world layer. |
| `ModoImpostor modoImpostor() const` | Returns the model's impostor mode. |
| `void setModoImpostor(ModoImpostor modo)` | Assigns the impostor mode. |
| `void setModoImpostor(std::uint8_t modo)` | Assigns the impostor mode from its numeric value; values greater than 2 are converted to `Automatico`. |
| `void setAssetManager(AssetManager * assets)` | Injects the asset manager with which subsequent loads share cached meshes. |
| `void setRegistroDiagnosticos(RegistroDiagnosticos * registro)` | Injects the registry where mesh load errors are reported. |
| `const Mesh * getMesh() const` | Returns the active mesh: the dynamic one if it exists and otherwise the shared one, or `nullptr` if no mesh is loaded. |
| `bool esMallaDinamica() const` | Returns `true` if the model uses a dynamic copy of the mesh. |
| `bool habilitarMallaDinamica()` | Creates a mutable copy of the shared mesh with a new instance identifier and geometry revision 1. Returns `true` if it already existed or was created, and `false` if there is no mesh loaded. |
| `void asignarMallaDinamica(std::shared_ptr<Mesh> malla)` | Uses `malla` as the dynamic mesh, setting its geometry revision to at least 1; with `nullptr` it discards the dynamic mesh. |
| `std::size_t cantidadVertices() const` | Returns the vertex count of the active mesh, or 0 if there is no mesh. |
| `std::size_t leerVertices(float * salidaXyz,std::size_t maxVertices,std::size_t * cantidadTotal=nullptr) const` | Copies into `salidaXyz` the XYZ coordinates of up to `maxVertices` vertices of the active mesh and returns how many it copied; if `cantidadTotal` is passed, writes the total number of vertices there. |
| `bool actualizarVerticesDinamicos(const float * xyz,std::size_t cantidadVertices,bool recalcularNormales=true)` | Replaces the positions of the dynamic mesh, creating it if needed, with the given XYZ values; optionally recomputes normals and tangents and increments the geometry revision. Returns `false` if the count does not match, there are non-finite values, or there is no mesh. |
| `const std::vector<vec3> & getVertices() const` | Returns the vertices in local space of the active mesh, or a reference to a static empty vector if there is no mesh. |
| `bool getBoundingBox(vec3 & outMin,vec3 & outMax) const` | Computes the local bounding box of the active mesh in `outMin` and `outMax`. Returns `false` if there is no mesh or it could not be computed. |
| `void serializeComponent(std::ostream * fileNamePathContentObject) override` | Writes the `MDL1` signature, the minimum required version (1 to 4), the block size and the path relative to the project, followed by the layer, priority and impostor bytes only when they differ from their default values. |
| `void deserializeComponent(std::istream * fileNamePathContentObject) override` | With the `MDL1` signature it validates version and size (setting a failure on the stream if they are invalid or the path exceeds 4096 bytes), reads the path as absolute and the optional fields according to the version, and skips to the end of the block. Without a signature it rewinds and reads a path preceded by a `size_t`. |
| `void onLoaded(GameObject & owner) override` | Loads the mesh from the path after deserializing the component. |

#### `enum Model::CapaDibujo`

3D draw layer of the model: `Mundo` (main depth and projection), `PrimerPlano` (clears depth and uses the foreground projection) and `Overlay3D` (clears depth after the foreground).

#### `enum Model::ModoImpostor`

Use of the impostor (billboard with a baked normal map) instead of the mesh: `Automatico` according to the project's performance configuration, `Siempre` at any distance, or `Nunca`.

### [`Objetos/Componentes/Render/ResolvedorMateriales.h`](../../FunshiEngineGL/src/Objetos/Componentes/Render/ResolvedorMateriales.h)

#### `class ResolvedorMateriales`

`IResolutorMateriales` implementation: for each region it first returns the material of that region in the `Materiales` component, then the object's single `Material` and, if there is none, `nullptr`.

| Function | Description |
|---|---|
| `const IMaterial * materialDeRegion(const GameObject * objeto,const std::string & nombreRegion) const override` | Returns the region's material in the object's `Materiales` component, or the object's single `Material` if the region has none, or `nullptr` if the object is null or has no material. |

### [`Objetos/Componentes/Render/Skybox.h`](../../FunshiEngineGL/src/Objetos/Componentes/Render/Skybox.h)

#### `class Skybox`

Sky component: paths of the six faces of a cubemap (+X, -X, +Y, -Y, +Z, -Z) which, if visible, replaces the sky gradient, and an optional atmospheric fog with color and start and end distances applied to 3D meshes. The first visible skybox in the scene is the one used.

| Function | Description |
|---|---|
| `void serializeComponent(std::ostream * file) override` | Writes the six face paths relative to the project and the visibility, followed by a block with the `FSk2` signature containing the fog: enabled flag, color, start and end. |
| `void deserializeComponent(std::istream * file) override` | Accepts the `FSk2` signature at the start or at the end: reads the six paths as absolute and the visibility, restores the default fog and reads its data if it finds the signature. |
| `Skybox() = default` | Default constructor: no assigned faces, visible, and fog disabled (sand color, start 22 and end 95). |
| `const std::string & getCaraMasX() const` | Returns the path of the cubemap's +X (right) face. |
| `void setCaraMasX(const std::string & s)` | Assigns the path of the +X (right) face. |
| `const std::string & getCaraMenosX() const` | Returns the path of the cubemap's -X (left) face. |
| `void setCaraMenosX(const std::string & s)` | Assigns the path of the -X (left) face. |
| `const std::string & getCaraMasY() const` | Returns the path of the cubemap's +Y (top) face. |
| `void setCaraMasY(const std::string & s)` | Assigns the path of the +Y (top) face. |
| `const std::string & getCaraMenosY() const` | Returns the path of the cubemap's -Y (bottom) face. |
| `void setCaraMenosY(const std::string & s)` | Assigns the path of the -Y (bottom) face. |
| `const std::string & getCaraMasZ() const` | Returns the path of the cubemap's +Z (front) face. |
| `void setCaraMasZ(const std::string & s)` | Assigns the path of the +Z (front) face. |
| `const std::string & getCaraMenosZ() const` | Returns the path of the cubemap's -Z (back) face. |
| `void setCaraMenosZ(const std::string & s)` | Assigns the path of the -Z (back) face. |
| `bool getVisible() const` | Returns `true` if the cubemap must be drawn. |
| `void setVisible(bool v)` | Shows or hides the cubemap. |
| `bool getFogEnabled() const` | Returns `true` if fog is active. |
| `void setFogEnabled(bool v)` | Enables or disables the fog. |
| `const float * getFogColor() const` | Returns the fog's RGB color. |
| `void setFogColor(float r,float g,float b)` | Assigns the RGB fog color. |
| `float getFogStart() const` | Returns the distance at which the fog starts. |
| `void setFogStart(float v)` | Assigns the distance at which the fog starts. |
| `float getFogEnd() const` | Returns the distance at which the fog is complete. |
| `void setFogEnd(float v)` | Assigns the distance at which the fog is complete. |

### [`Objetos/Componentes/Render/SpriteRenderer.h`](../../FunshiEngineGL/src/Objetos/Componentes/Render/SpriteRenderer.h)

#### `class SpriteRenderer`

2D sprite component: editable state of a textured quad centered on the object (texture path, RGBA tint, size in world units, UV region, horizontal flip and nearest filtering). It is drawn by the scene renderer's sprite pass, with the object's transformation; it is serialized with the `FSp2` signature.

| Function | Description |
|---|---|
| `SpriteRenderer()` | Default constructor: no texture, opaque white tint, 1x1 size, full UV region, no flip, and linear filtering. |
| `void setRutaTextura(const std::string & ruta)` | Assigns the sprite's texture path. |
| `const std::string & getRutaTextura() const` | Returns the path of the sprite's texture. |
| `const float * getTint() const` | Returns the RGBA tint; its alpha multiplies the texture's alpha. |
| `void setTint(float r,float g,float b,float a)` | Assigns the sprite's RGBA tint. |
| `const float * getTamano() const` | Returns the width and height of the sprite in world units. |
| `void setTamano(float ancho,float alto)` | Assigns the sprite's width and height in world units. |
| `const float * getUvRect() const` | Returns the texture region (u0, v0, u1, v1) that the sprite displays. |
| `void setUvRect(float u0,float v0,float u1,float v1)` | Assigns the texture region shown by the sprite, for example one frame of a sheet. |
| `bool getFlipX() const` | Returns `true` if the sprite is mirrored horizontally. |
| `void setFlipX(bool flip)` | Enables or disables horizontal mirroring of the sprite. |
| `bool getFiltroCercano() const` | Returns `true` if the texture is sampled with nearest filtering (`GL_NEAREST`). |
| `void setFiltroCercano(bool cercano)` | Chooses between nearest and linear filtering for the texture. |
| `void serializeComponent(std::ostream * file) override` | Writes the `FSp2` signature, the tint, the size, the UV region, the texture path relative to the project and a flags byte with nearest filtering. |
| `void deserializeComponent(std::istream * file) override` | Reads the tint, the size and the UV region; with signature `FSp1` or `FSp2` it also reads the path (converted to absolute and discarded if it exceeds 4096 bytes), and with `FSp2` the nearest filtering. Without a signature it rewinds and reads no path. |

### [`Objetos/Componentes/Render/SpriteRenderer.cpp`](../../FunshiEngineGL/src/Objetos/Componentes/Render/SpriteRenderer.cpp)

#### Free and internal functions

| Function | Description |
|---|---|
| `void escribirPath(std::ostream * file,const std::string & path)` | Writes `path` to the binary stream as a `uint32_t` length followed by its bytes. |
| `void leerPath(std::istream * file,std::string & path)` | Reads from the binary stream a path written as a `uint32_t` length plus bytes and converts it to absolute with `EditorConfig::absolutizarRuta`. If the length exceeds `kMaxSpritePathLength`, skips the block and leaves `path` empty. |

## Objetos/Componentes/RigidBody

The `RigidBody` component that connects a `GameObject` with Bullet's physics simulation: it owns the `btRigidBody` built on the `Collider`'s shape (and on that of child colliders without their own body, as a compound shape), synchronizes the pose between physics and the `Transform` and exposes mass, gravity, friction, per-axis locks, sensor, layers, CCD and impulses. Includes the binary serialization of its state.

### [`Objetos/Componentes/RigidBody/RigidBody.h`](../../FunshiEngineGL/src/Objetos/Componentes/RigidBody/RigidBody.h)

#### `class RigidBody`

Physics body component that owns its `btRigidBody`, its `btDefaultMotionState` and, if there are child colliders without a body, a `btCompoundShape`; the base shape is lent by the associated `Collider`. Synchronizes the pose in both directions with the `Transform`, applies mass, per-body gravity, friction, per-axis locks, sensor, collision layer, CCD and sleeping, and provides impulses and velocities for scripts.

| Function | Description |
|---|---|
| `void serializeComponent(std::ostream * fileNamePathContentObject) override` | Writes the component marker, the format revision (4 if layer, CCD or sleeping differ from their default values, 3 otherwise), active state, mass, position, rotation, gravity, friction, per-axis locks, sensor and, in revision 4, layer, CCD and sleeping. |
| `void deserializeComponent(std::istream * fileNamePathContentObject) override` | Reads the state with `leerEstado` and then recreates the physics body with `createRigidBody`. |
| `void leerEstado(std::istream * fileNamePathContentObject)` | Reads the saved state: with the component's marker it interprets the fields according to the format revision (1 to 4), applying default values to the missing ones and clamping layer and CCD; without a marker it rewinds and reads only mass, position and rotation. Sets `failbit` if the revision is unknown. |
| `void aplicarPropiedades()` | Applies to the `btRigidBody` the friction, the linear and angular factors according to the locks, the no-contact-response flag if it is a sensor, the CCD parameters, the sleeping mode (according to the body and the project configuration) and the scaled or zero gravity. |
| `RigidBody(Collider * collider,float mass)` | Stores the collider and the mass, initializes the pose at the origin with identity rotation, and creates the physics body with `createRigidBody`. |
| `~RigidBody()` | Default destructor: releases its own `btRigidBody`, motion state and compound shape. |
| `void createRigidBody()` | Discards the previous body and, if there is a collider with a shape, creates a `btRigidBody` at the collider's global pose with its scale, grouping into a `btCompoundShape` the child colliders without their own body. Computes the inertia with the effective mass, registers itself as the user pointer, disables simulation if it is not active and applies its properties. |
| `void detachCollider()` | Detaches the collider and destroys the physics body, leaving the component inert. Must be called with the body already removed from the physics world. |
| `void setCollider(Collider * nuevoCollider)` | Replaces the associated collider, invalidates the last synchronization and recreates the physics body. Must be called with the body outside the physics world. |
| `void syncPhysicsToGameObject()` | Copies the simulated pose to the object: without a parent it writes the position to the collider; with a parent it rebuilds the owner's global pose from the body and the collider's local offset and writes only position and rotation. Skips the computation if nothing changed and keeps the `Transform` if the result is not finite. |
| `void syncGameObjectToPhysics(bool restablecerVelocidades=true)` | Transfers to the physics body the collider's current global pose and scale, only if they changed or `restablecerVelocidades` is requested (which also zeroes the velocities). Updates the compound shapes, activates or suspends the body according to its state and marks the AABB as out of date. |
| `bool estaActivo() const` | Returns the component's own active flag. |
| `void setActivo(bool activo)` | Changes the active flag; if the simulation becomes active it reactivates the body and synchronizes it from the object, and otherwise suspends it and zeroes the velocities. |
| `void setDuenoActivo(bool activo)` | Records whether the owning `GameObject` is active in the hierarchy; reactivates and synchronizes the body, or suspends the simulation and clears velocities, according to the resulting state. |
| `bool estaSimulacionActiva() const` | Returns `true` if the component and its owner are active. |
| `bool fijarVelocidadHorizontal(float x,float z)` | Assigns the X and Z components of the linear velocity keeping Y and activates the body. Returns `false` only if there is no body; if the simulation is inactive or the values are not finite it changes nothing and returns `true`. |
| `bool saltar(float velocidad)` | If the body is resting on the ground, assigns the vertical velocity, activates it and marks that it left the ground. Returns `false` if there is no body, the simulation is inactive, it is not on the ground or the value is not finite. |
| `bool aplicarImpulso(float x,float y,float z)` | Applies an impulse at the center of mass and activates the body. Returns `false` if there is no body, the simulation is inactive, the effective mass is not positive or any value is not finite. |
| `bool aplicarImpulsoEnPunto(float ix,float iy,float iz,float px,float py,float pz)` | Applies the impulse (`ix`, `iy`, `iz`) at the world point (`px`, `py`, `pz`), also generating rotation, and activates the body. Returns `false` under the same conditions as `aplicarImpulso`. |
| `bool aplicarTorque(float x,float y,float z)` | Applies a torque impulse and activates the body. Returns `false` if there is no body, the simulation is inactive, the effective mass is not positive or any value is not finite. |
| `bool fijarVelocidadLineal(float x,float y,float z)` | Assigns the linear velocity and activates the body. Returns `false` if there is no active dynamic body or any value is not finite. |
| `bool obtenerVelocidadLineal(float * outX,float * outY,float * outZ) const` | Writes the linear velocity into the non-null pointers. Returns `false` if there is no body. |
| `bool fijarVelocidadAngular(float x,float y,float z)` | Assigns the angular velocity and activates the body. Returns `false` if there is no active dynamic body or any value is not finite. |
| `bool obtenerVelocidadAngular(float * outX,float * outY,float * outZ) const` | Writes the angular velocity into the non-null pointers. Returns `false` if there is no body. |
| `void actualizarEstadoSuelo(bool apoyado)` | Records whether the body is resting on the ground, a condition used by `saltar`. |
| `float masa() const` | Returns the configured mass (0 means static). |
| `float masaEfectiva() const` | Returns the mass used for simulation: 0 if the collider only allows being static (for example, a terrain) and the configured mass otherwise. |
| `bool fijarMasa(float masa)` | Assigns the mass (a negative value is taken as 0), recomputes the inertia and the body's static object flag and activates it. Returns `false` if the value is not finite. |
| `bool usaGravedad() const` | Returns `true` if the body is accelerated by the world's gravity. |
| `void fijarUsoGravedad(bool usar)` | Enables or disables gravity for this body and applies the properties. |
| `float escalaGravedad() const` | Returns the factor that multiplies the world gravity for this body. |
| `bool fijarEscalaGravedad(float escala)` | Assigns the gravity factor and applies the properties. Returns `false` if the value is not finite. |
| `float friccion() const` | Returns the contact friction (0 slides). |
| `bool fijarFriccion(float friccion)` | Assigns the contact friction (a negative value is taken as 0) and applies the properties. Returns `false` if the value is not finite. |
| `bool posicionCongelada(int eje) const` | Returns `true` if the translation on the given axis (0 = X, 1 = Y, 2 = Z) is locked; `false` for out-of-range axes. |
| `void fijarFreezePosicion(bool x,bool y,bool z)` | Locks or unlocks the translation on each axis and applies the properties. |
| `bool rotacionCongelada(int eje) const` | Returns `true` if rotation around the given axis is locked; `false` for out-of-range axes. |
| `void fijarFreezeRotacion(bool x,bool y,bool z)` | Locks or unlocks the rotation around each axis and applies the properties. |
| `void fijarRestricciones2D()` | Constrains the body to the XY plane by locking translation on Z and rotation on X and Y, without removing the other locks, and applies the properties. |
| `bool esSensor() const` | Returns `true` if the body is a sensor that detects contacts without a physical response. |
| `void fijarSensor(bool esSensor)` | Turns the body into a sensor or a solid and applies the properties. |
| `int capaColision() const` | Returns the body's collision layer (0 to 31). |
| `void fijarCapaColision(int nuevaCapa)` | Assigns the collision layer clamped to 0..31 and, if it changed, increments the global layer revision counter so that the world filters pairs again. |
| `int modoCcd() const` | Returns the continuous collision detection mode (0, 1 or 2). |
| `void fijarModoCcd(int modo)` | Assigns the CCD mode clamped to 0..2 and applies the properties. |
| `bool puedeDormirCuerpo() const` | Returns `true` if the body can go to rest when it stays still. |
| `void fijarPuedeDormir(bool puede)` | Allows or prevents the body from going to sleep and applies the properties. |
| `static std::uint64_t revisionCapas()` | Returns the global counter that is incremented every time any body changes collision layer. |
| `void aplicarGravedadMundo(float x,float y,float z)` | Stores the finite components of the world gravity received from the backend and applies the body properties. |
| `btRigidBody * getRigidBody()` | Returns the owned `btRigidBody`, or `nullptr` if there is no body. |
| `Collider * getCollider() const` | Returns the associated collider, or `nullptr`. |
| `bool esCompuesto() const` | Returns `true` if the body uses a compound shape with more than one collider. |
| `Collider * colliderDeSubShape(int indice) const` | Returns the collider of the subshape at index `indice` of the compound shape, or the main collider if the index is not valid. |
| `void actualizarSubShapesCompuestas()` | Recomputes the scale and relative transformation of each child collider of the compound shape with respect to the body and updates those that changed; if any changed, it recomputes the local AABB and marks it as outdated. |
| `bool consumirAabbSucia()` | Returns whether the body's AABB became stale in the broadphase and clears the flag. |

#### `struct RigidBody::UltimaSincronizacion`

Data of the last write of `syncPhysicsToGameObject`: body matrix, collider offset and pose written to the owner, used to skip the recomputation when nothing changed.

#### `enum RigidBody::ModoCcd`

Continuous collision detection mode: `CcdApagado`, `CcdSiempre` or `CcdAutomatico` (only when the per-step displacement exceeds half the radius).

### [`Objetos/Componentes/RigidBody/RigidBody.cpp`](../../FunshiEngineGL/src/Objetos/Componentes/RigidBody/RigidBody.cpp)

#### Free and internal functions

| Function | Description |
|---|---|
| `btTransform transformGlobalABullet(Transform & gt)` | Converts the translation and the axis-angle rotation (in degrees) of a global `Transform` into a `btTransform`; uses the Y axis if the rotation axis is almost zero. |
| `void recolectarCollidersHijosSinCuerpo(Entity * nodo,Collider * excluir,std::vector<Collider * > & salida)` | Recursively traverses the children of `nodo` and adds to `salida` the `Collider` components with a collision shape of the children that do not have their own `RigidBody`, excluding `excluir`. |
| `std::uint64_t & contadorCapas()` | Returns a reference to the static counter of collision layer changes. |

### [`Objetos/Componentes/RigidBody/RigidBodyDetalle.h`](../../FunshiEngineGL/src/Objetos/Componentes/RigidBody/RigidBodyDetalle.h)

#### Free and internal functions

| Function | Description |
|---|---|
| `static void bulletWorldToMatrices(const btTransform & t,glm::vec3 & pos,glm::quat & rot)` | Extracts from a `btTransform` the position as a `glm::vec3` and the rotation as a `glm::quat`. |

## Objetos/Componentes/Scripting

The `Script` component, which associates with a `GameObject` a user behaviour written in C++, Java, Rust or Kotlin. Coordinates with `ScriptRuntime` the compilation, hot loading and lifecycle of the behaviour (start, activation, update, contacts, stop) and serializes the source path together with the values and metadata of its `SerializeField` fields.

### [`Objetos/Componentes/Scripting/Script.h`](../../FunshiEngineGL/src/Objetos/Componentes/Scripting/Script.h)

#### `class Script`

User behaviour component. Points to a source file (`.cpp`, `.java`, `.rs` or `.kt`) that the corresponding backend compiles and hot-loads, runs the `onStart`/`onEnable`/`onUpdate`/`onDisable`/`onStop` cycle and the contact notifications, reloads when the source changes, and stores the reflected fields (`SerializeField`) edited by the Inspector.

| Function | Description |
|---|---|
| `~Script()` | Calls `liberarComportamiento`: unloads the loaded behaviour without invoking `onStop`. |
| `void extraerValores()` | If the behaviour is valid, replaces the stored values with those of the live instance. |
| `bool cargarActual(std::string & error)` | Compiles and loads the assigned source through `ScriptRuntime::compilarYCargar`. Returns `false` and writes the reason to `error` if there is no assigned source or loading fails. |
| `bool cambioFuenteConThrottle() const` | Returns `true` if the source changed since the last load, querying `ScriptRuntime` at most every 500 ms; always `false` if it is not loaded, is precompiled, or hot reloading is disabled. |
| `void serializeComponent(std::ostream * fileNamePathContentObject) override` | Writes the magic number and the version, the source path relative to the assets root, the class name, the `SerializeField` values (extracted from the instance if in play), the component name and the field metadata. |
| `void deserializeComponent(std::istream * fileNamePathContentObject) override` | Reads the component validating lengths: with the magic number, the absolutized path, the class, the values, the name and the metadata according to the version; without it, only path and class via `setDllPath`. On invalid data it sets `failbit` on the stream and, when finished, unloads the behaviour so that it is reloaded. |
| `Script() = default` | Default constructor: no assigned source and no loaded behaviour. |
| `Script(const Script &) = delete` | Deleted copy constructor: `Script` cannot be copied. |
| `Script & operator =(const Script &) = delete` | Deleted copy assignment operator: `Script` cannot be copied. |
| `void setDllPath(std::string dllPath)` | Assigns the source path, deduces the class name from the file name (or stores a format message if the extension is not valid), releases the previous behaviour and resets the load, startup and error state. |
| `void setRegistroDiagnosticos(RegistroDiagnosticos * registro)` | Sets the diagnostics registry where load failures are reported; `nullptr` uses the global one. |
| `std::string getPath() const` | Returns a copy of the path of the assigned source. |
| `const std::string & getNameClass() const` | Returns the class name deduced from the source. |
| `const std::string & getNombreComponente() const` | Returns the component's custom name (empty if it has none). |
| `void setNombreComponente(std::string nombre)` | Sets the component's custom name. |
| `std::string nombreParaMostrar() const` | Returns the custom name, or the class name if there is none, or `"Script"` if both are empty. |
| `void iniciarSiNecesario(GameObject * owner)` | If there is a source, the load is not deferred and it has not started yet, loads the behavior if missing, injects the saved values, invokes `onStart` and, if the object is active in the hierarchy, `onEnable`; stores the execution error if there was one. |
| `void sincronizarEstadoActivo(GameObject * owner)` | During play, if the object's active state in the hierarchy changed, invokes `onEnable` or `onDisable` as appropriate. |
| `void actualizar(GameObject * owner,float deltaTime)` | Per-frame cycle: loads the behaviour if missing (unless loading is deferred), reloads it if the source changed, starts it the first time (value injection, `onStart` and `onEnable`), and invokes `onUpdate` with `deltaTime`. Does nothing without a source or if the behaviour failed. |
| `void detener(GameObject * owner)` | If it was started, invokes `onDisable` (if it was active) and `onStop`, marks the script as stopped and keeps the instance's last values for the Inspector. |
| `void notificarContacto(GameObject * owner,Collider * propio,Collider * otro,TipoContacto tipo)` | If the script is started and loaded, forwards to the behavior the contact between its own collider and the other one with its phase. |
| `void recargar(GameObject * owner)` | Forces recompilation: if it was in game it keeps the values and invokes `onDisable` and `onStop`, unloads the behavior and loads it again without starting it. |
| `void cargarSiNecesario()` | Compiles and loads the source only once without invoking `onStart`: logs `SCRIPT_LOAD_FAILED` in diagnostics on failure, connects the services table to a C++ instance, matches the saved values to the script fields by name and injects them into the instance. |
| `void liberarComportamiento()` | If there is a loaded behavior, saves the metadata of its fields, unloads it without invoking `onStop` (releasing the backend and global references) and resets the load, start, activity and deferral flags. |
| `bool necesitaCompilar() const` | Returns `true` if a source is assigned and it has not been loaded yet or the source changed. |
| `bool listoEnCache() const` | Returns `true` if there is an up-to-date compiled artifact for the current source and class. |
| `bool aplicarCarga(GameObject * owner)` | Performs the missing load or, if the source changed, the reload; it is used by the game scene's compilation queue. Returns whether the behaviour ended up valid. |
| `void setAplazarCarga(bool aplazar)` | Indicates whether loading is deferred to the scene's compilation queue; while it is, `actualizar` and `iniciarSiNecesario` do not compile. |
| `bool getAplazarCarga() const` | Returns whether loading is deferred to the compilation queue. |
| `const std::string & rutaFuente() const` | Returns a reference to the path of the assigned source. |
| `const std::vector<ReflejoScripts::DefCampo> & obtenerCampos() const` | Returns the definitions of the reflected fields that the Inspector shows. |
| `std::vector<ReflejoScripts::ValorCampo> & obtenerValores()` | Returns a mutable reference to the values of the reflected fields. |
| `const std::vector<ReflejoScripts::ValorCampo> & obtenerValores() const` | Returns a const reference to the values of the reflected fields. |
| `void escribirCampo(int indice,const ReflejoScripts::ValorCampo & valor)` | Replaces the value of field `indice` (ignores out-of-range indices) and, if there is a valid instance, reinjects all values into it. |
| `bool estaCargado() const` | Returns `true` if the behaviour is loaded and valid. |
| `bool estaEnPlay() const` | Returns `true` if `onStart` has already been invoked and the script has not been stopped. |
| `std::string ultimoError() const` | Returns the last load or execution error message. |

### [`Objetos/Componentes/Scripting/ScriptDetalle.h`](../../FunshiEngineGL/src/Objetos/Componentes/Scripting/ScriptDetalle.h)

#### Free and internal functions

| Function | Description |
|---|---|
| `ReflejoScripts::DefCampo metadatosCampo(const ReflejoScripts::DefCampo & campo)` | Returns a copy of the field definition with only name, type tag, component type and subfields, copied recursively. |
| `std::vector<ReflejoScripts::DefCampo> metadatosCampos(const std::vector<ReflejoScripts::DefCampo> & campos)` | Applies `metadatosCampo` to each definition and returns the resulting vector. |

### [`Objetos/Componentes/Scripting/ScriptSerializacion.cpp`](../../FunshiEngineGL/src/Objetos/Componentes/Scripting/ScriptSerializacion.cpp)

#### Free and internal functions

| Function | Description |
|---|---|
| `std::vector<ReflejoScripts::DefCampo> metadatosDesdeValores(const std::vector<ReflejoScripts::ValorCampo> & valores)` | Rebuilds the field definitions (name, tag and subfields) from a value tree; for repeated groups it takes the structure of the first element. |
| `void guardarMetadatos(std::ostream & archivo,const std::vector<ReflejoScripts::DefCampo> & campos)` | Writes in binary the number of fields and, for each one, the name, the type tag and its subfields recursively. |
| `std::vector<ReflejoScripts::DefCampo> cargarMetadatos(std::istream & archivo,unsigned profundidad=0)` | Recursively reads the definitions written by `guardarMetadatos`, validating counts, lengths, tags and maximum depth; on invalid data sets `failbit` and returns an empty vector. |

## Objetos/Componentes/Sombras

The `Sombras` component, which stores the settings of the shadow cast by a light. It is attached to the same object as the light and the renderer queries it to configure the shadow pass; it clamps each setting to a valid range and is serialized with its own format marker.

### [`Objetos/Componentes/Sombras/Sombras.h`](../../FunshiEngineGL/src/Objetos/Componentes/Sombras/Sombras.h)

#### `class Sombras`

Component that stores the shadow settings of the light on the same object: whether it is enabled, the shadow map resolution (power of two), the bias in world units, the darkening strength, the radius of the orthographic frustum, and the maximum distance of the casters. The renderer looks up this component on the owner of each light to read those values.

| Function | Description |
|---|---|
| `void serializeComponent(std::ostream * file) override` | Writes to the stream a format marker, the format version number (2) and the six shadow settings in binary. Does nothing if the stream is not valid. |
| `void deserializeComponent(std::istream * file) override` | Reads the shadow settings from the stream; if the format marker does not appear or the version read is lower than 2, the bias takes `kSesgoPorDefecto`. Clamps all values with the setters and, if the stream is not valid, reports on `std::cerr` and does not modify the component. |
| `Sombras()` | Default constructor: shadow enabled, resolution 1024, bias `kSesgoPorDefecto`, strength 1, radius 20 and distance 60. |
| `bool estaActivado() const` | Indicates whether the light casts shadows. |
| `void setActivado(bool valor)` | Enables or disables shadow casting without altering the other settings. |
| `int getResolucion() const` | Returns the side of the shadow map in pixels. |
| `void setResolucion(int valor)` | Sets the shadow map resolution, clamping it between 256 and 4096 and rounding it down to the nearest power of two. |
| `float getSesgo() const` | Returns the depth bias in world units. |
| `void setSesgo(float valor)` | Sets the bias clamped between 0 and `kSesgoMaximo` (2). |
| `float getFuerza() const` | Returns the shadow strength, between 0 (no effect) and 1 (full shadow). |
| `void setFuerza(float valor)` | Sets the shadow strength clamped between 0 and 1. |
| `float getRadio() const` | Returns the half-side of the light's orthographic frustum. |
| `void setRadio(float valor)` | Sets the half-side of the orthographic frustum clamped between 0.5 and 1000. |
| `float getDistancia() const` | Returns the maximum distance from the light up to which shadow casters are drawn. |
| `void setDistancia(float valor)` | Sets the maximum shadow distance clamped between 1 and 5000. |

## Objetos/Componentes/Terreno

Heightmap-based terrain component and editing tools. `Terreno` maintains the `.ftern` file data (heights, per-layer paint and holes), the texture layers and a per-map record of modified regions; `PincelTerreno` and `TrazoTerreno` sculpt, paint and punch holes in the terrain and generate patches for undo and redo.

### [`Objetos/Componentes/Terreno/PincelTerreno.h`](../../FunshiEngineGL/src/Objetos/Componentes/Terreno/PincelTerreno.h)

#### `enum ModoPincelTerreno`

Terrain brush mode: `Subir`, `Bajar`, `Fijar` (brings to a height), `Suavizar`, `Pintar` (increases a layer's weight), `Hueco` (punches a hole) and `Tapar` (closes holes).

#### `struct OpcionesPincelTerreno`

Terrain brush options: mode, radius in local units, strength (0–1), hardness (0 soft edge, 1 uniform disc), target height for `Fijar`, and layer to paint.

#### `struct ToquePincelTerreno`

Regions modified by a brush pass in each map: heights, paint and holes.

| Function | Description |
|---|---|
| `bool vacio() const` | Returns `true` if the touch did not modify any map. |

#### `struct ParcheMapa`

Copy of the modified region of a terrain map for undo and redo: affected rectangle, row width of the map, channels per cell, and the contents of that region before and after the change.

| Function | Description |
|---|---|
| `bool vacio() const` | Returns `true` if the stored rectangle is empty. |

#### `struct ParcheTerreno`

Complete record of a brush stroke: terrain resolution it applies to and one `ParcheMapa` each for heights, paint and holes. It is used to undo and redo strokes.

| Function | Description |
|---|---|
| `bool vacio() const` | Returns `true` if all three patches are empty. |
| `std::size_t bytes() const` | Returns the bytes occupied by the before and after data of its three `ParcheMapa`. |

#### `class TrazoTerreno`

Brush stroke on a terrain, from the press until the release. Copies each map the first time the stroke modifies it, accumulates the touched regions and, when finished, produces a `ParcheTerreno` for undo.

| Function | Description |
|---|---|
| `bool activo() const` | Returns `true` if there is a stroke in progress. |
| `void empezar(const Terreno & terreno)` | Starts a stroke discarding the previous one; it stays active only if the terrain has data, and records its resolution. |
| `ToquePincelTerreno aplicar(Terreno & terreno,const OpcionesPincelTerreno & opciones,float x,float z,float dt)` | Applies a brush pass within the stroke, first copying the affected map if it is the first time and accumulating the touched regions. Cancels the stroke and returns an empty touch if the terrain data changed resolution or channels during the stroke. |
| `ParcheTerreno terminar(const Terreno & terreno)` | Finishes the stroke and returns a `ParcheTerreno` with the before and after state of the touched regions in each copied map; returns it empty if the stroke was not active or the terrain changed resolution. Always leaves the stroke cancelled. |
| `void cancelar()` | Cancels the stroke and frees the map copies and the accumulated regions. |
| `const std::vector<std::uint16_t> * alturasIniciales() const` | Returns the terrain heights at the start of the stroke, or `nullptr` if the stroke is not active or has not modified heights yet. |

#### Free and internal functions

| Function | Description |
|---|---|
| `float peso(float t,float dureza)` | Returns the brush weight at the normalized distance `t`: 1 inside the core defined by the hardness, a smooth falloff (smoothstep) up to the edge and 0 from `t = 1` onward. |
| `ToquePincelTerreno aplicar(Terreno & terreno,const OpcionesPincelTerreno & opciones,float x,float z,float dt)` | Applies a brush pass at the local position (`x`, `z`) on the map corresponding to the mode and marks the modified region on the terrain. Returns the touch, empty if the terrain has no data or the radius or `dt` are not positive. |
| `bool cortarRayo(const Terreno & terreno,const glm::vec3 & origen,const glm::vec3 & direccion,glm::vec3 & punto,const std::vector<std::uint16_t> * alturas=nullptr)` | Computes the intersection of a ray in local space with the terrain surface, using the current heights or the alternative heightmap `alturas` if it has the right size: clips the ray with the terrain's box, steps half a cell at a time and refines by bisection. Returns `true` and the point if there is an intersection. |
| `bool aplicarParche(Terreno & terreno,const ParcheTerreno & parche,bool antes)` | Applies to the terrain the previous or next state of a `ParcheTerreno` (paint only if the splatmap channels match) and marks the modified region. Returns `false` if the resolution does not match or nothing was applied. |

### [`Objetos/Componentes/Terreno/PincelTerreno.cpp`](../../FunshiEngineGL/src/Objetos/Componentes/Terreno/PincelTerreno.cpp)

#### `enum (anonymous)::MapaPincel`

Terrain map a brush mode acts on: `Alturas`, `Splat` (layer painting) or `Huecos`.

#### Free and internal functions

| Function | Description |
|---|---|
| `MapaPincel mapaDe(ModoPincelTerreno modo)` | Returns the map that each brush mode modifies: `Pintar` acts on the splatmap, `Hueco` and `Tapar` on the hole map and the rest on the heights. |
| `void agregar(RectMapa & rect,int x,int z)` | Expands the rectangle so that it includes the cell (`x`, `z`). |
| `void rango(float centro,float radio,float paso,int maximo,int & i0,int & i1)` | Computes the index range `[i0, i1]` of a grid with spacing `paso` that covers `centro ± radio`, clamped to `[0, maximo]`. |
| `RegionTerreno regionVertices(const fa::DatosTerrenoAsset & d,const ToquePincelTerreno & t)` | Converts the regions touched by a brush into a heightmap vertex region: merges the height region, the paint region scaled from the splatmap resolution with a one-vertex margin, and the hole region extended by one vertex. |
| `void marcar(Terreno & terreno,const ToquePincelTerreno & t)` | Notifies the terrain of the vertex region affected by the stroke, indicating which maps changed; does nothing if the stroke is empty. |
| `std::uint16_t aAltura(float valor)` | Rounds a value and clamps it to the unsigned 16-bit range to store it as a height. |
| `ToquePincelTerreno pincelAlturas(fa::DatosTerrenoAsset & d,const OpcionesPincelTerreno & o,float cx,float cz,float dt)` | Applies a pass of the height brush at (`cx`, `cz`): according to the mode it raises, lowers, moves toward the target height or smooths with the average of the 3 × 3 neighbors (read from a prior copy), weighting by the brush's radial weight and by `dt`. Returns the modified cells. |
| `ToquePincelTerreno pincelPintura(fa::DatosTerrenoAsset & d,const OpcionesPincelTerreno & o,float cx,float cz,float dt)` | Applies a pass of the paint brush: increases the weight of the chosen layer in each splatmap texel within the radius and proportionally reduces the other channels so that the sum remains 255. Returns an empty stroke if the splatmap or the layer is not valid. |
| `ToquePincelTerreno pincelHuecos(fa::DatosTerrenoAsset & d,const OpcionesPincelTerreno & o,float cx,float cz)` | Marks as a hole (`Hueco`) or as solid (`Tapar`) each cell of the hole map whose center falls within the radius, without applying hardness. Returns the modified cells. |
| `template<typename T> void copiarRect(const std::vector<T> & origen,int lado,int canales,const RectMapa & r,std::vector<T> & destino)` | Copies into `destino` the rectangle `r` of a map with side `lado` and `canales` values per cell. |
| `template<typename T> void pegarRect(std::vector<T> & destino,int lado,int canales,const RectMapa & r,const std::vector<T> & origen)` | Writes the content of `origen` into the rectangle `r` of a map of side `lado` with `canales` values per cell. |
| `template<typename T> ParcheMapa<T> armarParche(const std::vector<T> & antes,const std::vector<T> & despues,int lado,int canales,const RectMapa & rect)` | Builds a `ParcheMapa` with the contents of the rectangle before and after a change; returns it empty if the rectangle is empty. |
| `template<typename T> bool pegarParche(std::vector<T> & mapa,const ParcheMapa<T> & parche,bool antes)` | Writes into the map the previous state (`antes` true) or the subsequent state stored in the `ParcheMapa`. Returns `false` if it is empty or the map is smaller than it requires. |

### [`Objetos/Componentes/Terreno/Terreno.h`](../../FunshiEngineGL/src/Objetos/Componentes/Terreno/Terreno.h)

#### `enum MapaTerreno`

Terrain maps that have their own revision: `Alturas`, `Pintura` and `Huecos`.

#### `struct RegionTerreno`

Rectangular region of heightmap vertices, with inclusive bounds; it is empty when the end bound is less than the start bound.

| Function | Description |
|---|---|
| `bool vacia() const` | Returns `true` if the region contains no vertex. |
| `void unir(const RegionTerreno & otra)` | Expands the region so that it also contains `otra`; if the region is empty it takes the other one. |

#### `struct CapaTerreno`

Terrain paint layer: name, color, texture and world size of each repetition, optional normal map with its intensity (0–2), and anti-tiling stochastic sampling.

#### `struct EstadoCapasTerreno`

Snapshot of the terrain layers and, optionally, of the splatmap with its channel count; it is used to undo changes to the layers.

#### `class Terreno`

Terrain component based on a heightmap saved in a `.ftern` file. Keeps the data (heights, layer splatmap and hole map), the list of paint layers and drawing parameters, and keeps revisions and a per-map log of changed regions so that the renderer and the collider rebuild only what was modified; the brushes edit it through `PincelTerreno`.

| Function | Description |
|---|---|
| `~Terreno() = default` | Default destructor; releases the terrain data. |
| `static int canalesPara(int capas)` | Returns the number of splatmap channels needed for a number of layers: at least 4, rounded up to the next multiple of 4. |
| `Terreno()` | Constructor: creates the four initial layers with the default name, color and texture size, with no loaded data. |
| `const std::string & getRutaDatos() const` | Returns the path of the terrain's `.ftern` file. |
| `void setRutaDatos(const std::string & ruta)` | Changes the `.ftern` path without rereading it; if the terrain had no data yet, it loads it from that path. |
| `bool cargarDatos(const std::string & ruta)` | Loads the data from the `.ftern` at `ruta` and stores it as the terrain's path. If the path is empty or reading fails, it leaves the terrain without data and the reason in the last error. Returns `true` if it loaded. |
| `bool guardarDatos()` | Writes the data to its current `.ftern`; equivalent to `guardarDatosComo` with the terrain's path. |
| `bool guardarDatosComo(const std::string & ruta)` | Writes the data to the `.ftern` at `ruta`, which becomes the terrain's path, and clears the unsaved changes mark. Returns `false` with the reason in the last error if there is no data, the path is empty or the write fails. |
| `bool generar(const funshi::assets::ParametrosGeneracionTerreno & parametros,const std::string & rutaDestino)` | Generates a procedural terrain with the given parameters, saves it to `rutaDestino` and assigns it as the terrain data. Returns `false` with the reason in the last error if generation or saving fails. |
| `bool crearPlano(int resolucion,float ancho,float alto,float largo,float alturaNormalizada,const std::string & rutaDestino)` | Creates a flat terrain of the given resolution (2^n + 1 within the supported range) at the given normalized height, with the first layer painted and no holes, saves it to `rutaDestino` and assigns it. Returns `false` with the reason if the resolution is invalid or saving fails. |
| `bool cambiarResolucion(int resolucion)` | Changes the number of vertices per side by resampling heights and holes, without changing the paint, and marks all maps as modified. Returns `false` with the reason if there is no data or the resolution is not valid. |
| `std::shared_ptr<const funshi::assets::DatosTerrenoAsset> copiaDatos() const` | Returns a shared immutable copy of the current data for undoing changes that replace the whole map, or `nullptr` if there is no data. |
| `void restaurarDatos(const funshi::assets::DatosTerrenoAsset & datos)` | Replaces the data with a copy of `datos` without changing the path, adjusts the splatmap channels to the current layers and marks all maps as modified. |
| `bool tieneDatos() const` | Returns `true` if there is data with a resolution of at least 2 and a non-empty heightmap. |
| `const funshi::assets::DatosTerrenoAsset * datos() const` | Returns a read-only pointer to the terrain data, or `nullptr` if there is none. |
| `funshi::assets::DatosTerrenoAsset * datosEditables()` | Returns a mutable pointer to the data for the brushes; after modifying it, it must be notified with `marcarModificado` or `marcarRegion`. |
| `void marcarModificado(bool alturas,bool pintura,bool huecos)` | Marks the given maps as completely changed (new revision and log emptied) and the terrain as modified and unsaved. |
| `void marcarRegion(const RegionTerreno & region,bool alturas,bool pintura,bool huecos)` | Records a change in a vertex region for each given map, with a new revision; keeps the last 256 changes per map and, when discarding one, advances the base revision. Marks the terrain as modified and unsaved. |
| `bool regionDesde(MapaTerreno mapa,std::uint64_t vista,RegionTerreno & region) const` | Computes in `region` the union of the map's changes after revision `vista`. Returns `false` if that revision is older than the registry's base, in which case the whole map must be rebuilt. |
| `bool tieneCambiosSinGuardar() const` | Returns `true` if the data has changes that were not written to the `.ftern`. |
| `const std::string & getUltimoError() const` | Returns the reason for the last load, save or edit error. |
| `float ancho() const` | Returns the terrain width in local space (X axis), or 0 without data. |
| `float alto() const` | Returns the maximum terrain height in local space (Y axis), or 0 without data. |
| `float largo() const` | Returns the length of the terrain in local space (Z axis), or 0 without data. |
| `int resolucion() const` | Returns the number of vertices per side of the heightmap, or 0 without data. |
| `void setTamano(float ancho,float alto,float largo)` | Changes the terrain's size in the world (minimum 0.01 per axis) without modifying the normalized heights and marks the heights as modified. |
| `float alturaEn(float x,float z) const` | Returns the bilinearly interpolated height at the local position (`x`, `z`); outside the terrain it takes that of the nearest edge, and without data it returns 0. |
| `std::array<float,3> normalEn(float x,float z) const` | Returns the normalized surface normal at (`x`, `z`) computed by central differences of height; without data it returns (0, 1, 0). |
| `bool esHuecoEn(float x,float z) const` | Returns `true` if the local position (`x`, `z`) falls on a cell marked as a hole. |
| `int capaDominanteEn(float x,float z) const` | Returns the index of the layer with the highest weight in the splatmap at the local position (`x`, `z`), or -1 if there is no data or splatmap. |
| `int cantidadCapas() const` | Returns the number of paint layers. |
| `const std::vector<CapaTerreno> & capas() const` | Returns the list of paint layers. |
| `const CapaTerreno & capa(int indice) const` | Returns the layer at the given index, clamped to the list's range. |
| `int agregarCapa(const CapaTerreno & capa)` | Adds a layer at the end with no weight in the splatmap, clamping its color and texture size, and expands the splatmap channels if needed. Returns its index or -1 if there are already 256 layers. |
| `CapaTerreno capaNueva() const` | Returns a new layer with the first free `"Capa N"` name and a color taken from the palette according to the number of layers. |
| `bool quitarCapa(int indice)` | Removes the layer at the index: shifts the following channels, distributes its weight among the remaining layers in proportion to what they already had (or assigns it to the first) and reduces the channels if there are spare ones. Returns `false` if the index is not valid or it is the only layer. |
| `void setCantidadCapas(int cantidad)` | Adjusts the number of layers (between 1 and 256) by adding new layers or removing those at the end. |
| `void setCapaNombre(int indice,const std::string & nombre)` | Changes the name of the given layer and increments the layer revision; ignores out-of-range indices. |
| `void setCapaColor(int indice,float r,float g,float b)` | Changes the color of the given layer, clamping each component to [0, 1], and increments the layer revision. |
| `void setCapaTextura(int indice,const std::string & ruta)` | Changes the texture path of the given layer and increments the layer revision. |
| `void setCapaTamanoTextura(int indice,float tamano)` | Changes the world size of each repetition of the layer's texture (minimum 0.01) and increments the layer revision; ignores non-finite values. |
| `void setCapaNormal(int indice,const std::string & ruta)` | Changes the normal map path of the given layer and increments the layer revision. |
| `void setCapaFuerzaNormal(int indice,float fuerza)` | Changes the intensity of the layer's normal map, clamped to [0, 2], and increments the layer revision; ignores non-finite values. |
| `void setCapaAntiTiling(int indice,bool activar)` | Enables or disables anti-tiling sampling for the given layer and increments the layer revision. |
| `EstadoCapasTerreno estadoCapas(bool conPintura) const` | Returns a snapshot of the layers and, if `conPintura` is true and there is data, of the splatmap with its channel count. |
| `void restaurarCapas(const EstadoCapasTerreno & estado)` | Restores the layers from a snapshot and, if it includes the splatmap and its size matches, replaces the whole splatmap marking the paint as modified; then adjusts the channels and increments the layer revision. |
| `float getDistanciaDetalle() const` | Returns the distance up to which full terrain detail is drawn (0 = automatic). |
| `void setDistanciaDetalle(float distancia)` | Sets the full-detail distance, non-negative; ignores non-finite values. |
| `float getContrasteMezcla() const` | Returns the contrast of the height-based blend between layers (0 = linear blend). |
| `void setContrasteMezcla(float contraste)` | Sets the height-based blend contrast, clamped to [0, 8]; ignores non-finite values. |
| `std::uint64_t revisionAlturas() const` | Returns the current revision of the height map. |
| `std::uint64_t revisionPintura() const` | Returns the current revision of the splatmap. |
| `std::uint64_t revisionHuecos() const` | Returns the current revision of the hole map. |
| `std::uint64_t revisionCapas() const` | Returns the current revision of the layer list. |
| `void onLoaded(GameObject & dueno) override` | When the object finishes loading in the scene, reads the data from the `.ftern` if there is a path and there is no data yet. |
| `void serializeComponent(std::ostream * file) override` | Serializes the component in binary: if there are unsaved changes it first writes the `.ftern`, and then writes the `FTE1` header, the version, the relative data path, the detail distance, the blend contrast and each layer with its relative paths. |
| `void deserializeComponent(std::istream * file) override` | Reads the component from binary: validates the header (if it does not match it rewinds the stream), accepts versions 1 to the current one filling missing fields with default values, adjusts the layer count and converts the paths to absolute. The `.ftern` data is loaded later in `onLoaded`. |
| `std::uint64_t & revision(MapaTerreno mapa)` | Returns a modifiable reference to the revision counter of the given map. |
| `std::uint64_t revision(MapaTerreno mapa) const` | Returns the revision value of the given map. |
| `void cambioCompleto(MapaTerreno mapa)` | Marks a map as completely changed: increments its revision, sets it as the base and empties its change log. |
| `void asignarDatos(std::unique_ptr<funshi::assets::DatosTerrenoAsset> datos,const std::string & ruta)` | Takes ownership of the new data and its path, clears the error and the unsaved changes flag, adjusts the channels to the layers, and marks the three maps as completely changed. |
| `bool ajustarCanales()` | Expands the splatmap channels if the number of layers requires it and marks the paint as changed. Returns `true` if it rearranged the channels. |
| `void reacomodarCanales(int canales)` | Reorganizes the splatmap to `canales` channels per texel (multiple of 4, minimum 4), copying the existing values and filling with zeros. |
| `bool celdaEn(float x,float z,float & fx,float & fz) const` | Converts the local position (`x`, `z`) into fractional cell coordinates, clamped to the terrain. Returns `false` if there is no data or the dimensions are not positive. |

#### `struct Terreno::RegistroCambios`

Log of the latest per-region changes of a map: base revision from which they can be reconstructed, and queue of revision and region pairs.

### [`Objetos/Componentes/Terreno/TerrenoCapas.cpp`](../../FunshiEngineGL/src/Objetos/Componentes/Terreno/TerrenoCapas.cpp)

#### `struct (anonymous)::CapaPorDefecto`

Default values of an initial terrain layer: name, color and texture size.

### [`Objetos/Componentes/Terreno/TerrenoSerializacion.cpp`](../../FunshiEngineGL/src/Objetos/Componentes/Terreno/TerrenoSerializacion.cpp)

#### Free and internal functions

| Function | Description |
|---|---|
| `void escribirCadena(std::ostream * file,const std::string & texto)` | Writes `texto` to the binary stream as a `uint32_t` length followed by its bytes. |
| `void leerCadena(std::istream * file,std::string & texto)` | Reads from the stream a string prefixed with its 32-bit length; if the length exceeds 4096 it skips it and leaves the string empty. |
| `void escribirFloat(std::ostream * file,float valor)` | Writes a `float` in binary to the stream. |
| `float leerFloat(std::istream * file,float porDefecto)` | Reads a binary `float` from the stream; returns `porDefecto` if the value read is not finite. |
| `std::string relativa(const std::string & ruta)` | Converts an absolute path into one relative to the assets root; empty paths are returned unchanged. |
| `std::string absoluta(const std::string & ruta)` | Converts a saved relative path into an absolute one relative to the assets root; empty paths are returned unchanged. |
