# API Reference — Inspeccion

[Español](Inspeccion.md) · **English** · [Português](Inspeccion.pt.md) · [Русский](Inspeccion.ru.md) · [Deutsch](Inspeccion.de.md) · [日本語](Inspeccion.ja.md)

Headless scene inspection and editing API, used by the CLI and by windowless tests. Defines the `IApiEscena` contract with views of objects, components and variables, its implementation over the scene registry and the editor's command manager (so that every change can be undone), the catalog of readable and writable properties of each component type and the conversion between values and text.

Each file of `FunshiEngineGL/src/` is listed with its classes, structs, unions and enums; under each type, a table lists all of its member functions. Functions that do not belong to a type (free, namespace-level or file-internal) are listed at the end of each file.

## [`Inspeccion/ApiEscena.h`](../../FunshiEngineGL/src/Inspeccion/ApiEscena.h)

### `struct MotorInspeccion::FiltroObjetos`

Combinable filter for listing scene objects: component type (canonical name or alias), exact tag, exact or partial name, exact id, object type and result limit (0 for no limit). Empty fields do not filter.

### `struct MotorInspeccion::VistaObjeto`

Summary of a scene object: id, name, tag, object type, parent id (0 at the root), global and local positions, and number of components.

### `struct MotorInspeccion::VistaVariable`

Component variable exposed by the API: name, name of the value type, and current value as text.

### `struct MotorInspeccion::VistaComponente`

Object component exposed by the API: canonical type, readable label and list of variables with their values.

### `class MotorInspeccion::IApiEscena`

Public interface for inspecting and modifying a scene without a GUI: listing and querying objects, reading components and variables, creating objects, changing tags, adding and removing components, assigning variables from text, querying positions, and saving or loading the scene. It is implemented by `InspeccionEscena`; the modifying methods return `false` with the reason in `error` without leaving partial changes.

| Function | Description |
|---|---|
| `virtual ~IApiEscena() = default` | Default virtual destructor. |
| `virtual std::vector<VistaObjeto> listarObjetos(const FiltroObjetos & filtro) = 0` | Pure virtual method: returns the views of the scene objects that satisfy `filtro`. |
| `virtual std::optional<VistaObjeto> objetoPorId(int id) = 0` | Pure virtual method: returns the view of the object with the given id, or `std::nullopt` if it does not exist. |
| `virtual std::vector<VistaComponente> componentesDe(int idObjeto) = 0` | Pure virtual method: returns an object's components with their variables and values; with id 0 it returns the scene properties and, if the object does not exist, an empty list. |
| `virtual std::vector<std::string> tiposDeComponente() = 0` | Pure virtual method: returns the canonical names of the component types that can be added. |
| `virtual bool crearObjeto(const std::string & nombre,int idPadre,int & idCreado,std::string & error) = 0` | Pure virtual method: creates a simple object with `nombre` under `idPadre` (0 for the root) and stores its id in `idCreado`. |
| `virtual bool establecerEtiqueta(int idObjeto,const std::string & etiqueta,std::string & error) = 0` | Pure virtual method: sets an object's tag. |
| `virtual bool crearComponente(int idObjeto,const std::string & tipo,std::string & error) = 0` | Pure virtual method: adds a component of the given type to an object, respecting the prerequisites of the component catalog. |
| `virtual bool quitarComponente(int idObjeto,const std::string & tipo,std::string & error) = 0` | Pure virtual method: removes the component of the given type from an object. |
| `virtual bool asignarVariable(int idObjeto,const std::string & tipoComponente,const std::string & variable,const std::string & valor,std::string & error) = 0` | Pure virtual method: writes a component variable from its value as text; with id 0 it writes a scene property. |
| `virtual bool posicionGlobal(int idObjeto,std::array<float,3> & xyz) = 0` | Pure virtual method: gets into `xyz` the global position of an object. |
| `virtual bool guardarEscena(const std::string & prefijo,std::string & error) = 0` | Pure virtual method: saves the scene with the given path prefix (index `<prefijo>BBDDObjetos.txt` and binaries in the `<prefijo>/` folder). |
| `virtual bool cargarEscena(const std::string & prefijo,std::string & error) = 0` | Pure virtual method: loads the scene saved with the given path prefix. |
| `virtual int version() const = 0` | Pure virtual method: returns the version of the API contract. |

## [`Inspeccion/InspeccionEscena.h`](../../FunshiEngineGL/src/Inspeccion/InspeccionEscena.h)

### `class MotorInspeccion::InspeccionEscena`

`IApiEscena` implementation on top of an injected `SceneRegistry`, `EditorController` and `SceneSerializer`, which it neither creates nor destroys. Modifications are executed as commands in the editor manager, and it does not depend on the GUI or the graphics stack.

| Function | Description |
|---|---|
| `InspeccionEscena(SceneRegistry * escena,EditorController * editor,SceneSerializer * serializador=nullptr)` | Stores the pointers to the scene, the editor controller and the serializer (the latter optional). |
| `~InspeccionEscena() override = default` | Default destructor: does not release the injected dependencies. |
| `std::vector<VistaObjeto> listarObjetos(const FiltroObjetos & filtro) override` | Traverses the scene's objects after refreshing their view and returns those that satisfy the filter by id, tag, name, object type and component, up to the given limit. Returns an empty list if there is no scene or the component type does not exist. |
| `std::optional<VistaObjeto> objetoPorId(int id) override` | Returns the view of the object with the given id, or `std::nullopt` if it does not exist. |
| `std::vector<VistaComponente> componentesDe(int idObjeto) override` | Returns each component of the object (or of the root with id 0, only those marked as root-exclusive) with its catalog label and its variables read as text according to `CatalogoPropiedades`. Returns an empty list if the object does not exist or has no components. |
| `std::vector<std::string> tiposDeComponente() override` | Returns the canonical names of all descriptors in `CatalogoComponentes`. |
| `bool crearObjeto(const std::string & nombre,int idPadre,int & idCreado,std::string & error) override` | Creates a simple object with `GameObjectFactory` and adds it to the scene under the given parent through a `CrearObjetoComando`; stores the id in `idCreado`. Returns `false` if there is no scene or editor, the parent does not exist or creation did not produce a valid id. |
| `bool establecerEtiqueta(int idObjeto,const std::string & etiqueta,std::string & error) override` | Sets the object's tag through an `EstablecerTagComando`. Returns `false` if the object or the editor does not exist. |
| `bool crearComponente(int idObjeto,const std::string & tipo,std::string & error) override` | Creates the component of the given type and adds it with an `AgregarComponenteComando`. Returns `false` if the object or the type does not exist, the component is root-exclusive, the object already has that component or a collider, the prerequisite is not met or creation fails. |
| `bool quitarComponente(int idObjeto,const std::string & tipo,std::string & error) override` | Removes the component of the given type with a `QuitarComponenteComando`. Returns `false` if the object or the type does not exist, the object does not have that component or the component is exclusive to the root. |
| `bool asignarVariable(int idObjeto,const std::string & tipoComponente,const std::string & variable,const std::string & valor,std::string & error) override` | Validates the text with the catalog property and applies the value with an `AjustarVariableComando`. Returns `false` if the object, the component or the variable do not exist, if with id 0 the component does not belong to the scene, if the text is not valid, or if the component rejects the value. |
| `bool posicionGlobal(int idObjeto,std::array<float,3> & xyz) override` | Copies into `xyz` the translation of the object's global transform. Returns `false` if the object does not exist or has no global transform. |
| `bool guardarEscena(const std::string & prefijo,std::string & error) override` | Creates the `prefijo` folder, saves the scene with the serializer and checks that the index was written. Returns `false` if there is no serializer or the folder creation or the save fails. |
| `bool cargarEscena(const std::string & prefijo,std::string & error) override` | Loads the scene from `<prefijo>BBDDObjetos.txt` and the `prefijo` folder with the serializer. Returns `false` if there is no serializer, the index does not exist, or loading fails. |
| `int version() const override` | Returns `versionApiEscena`. |
| `GameObject * objetoPorIdInterno(int id) const` | Returns the scene object with the given id, or `nullptr` if there is no scene or the id is not positive. |
| `GameObject * raizSiEsEscena(int id) const` | Returns the scene's root if `id` is 0 and there is a scene; otherwise `nullptr`. |
| `VistaObjeto vistaDe(GameObject * objeto) const` | Builds the `VistaObjeto` of an object: id, name, tag, object type, parent id, local and global positions and number of components. |
| `std::string canonicalizarTipo(const std::string & tipo) const` | Returns the canonical name of a component type resolving the `CatalogoComponentes` aliases, or an empty string if the type does not exist. |

## [`Inspeccion/InspeccionEscena.cpp`](../../FunshiEngineGL/src/Inspeccion/InspeccionEscena.cpp)

### Free and internal functions

| Function | Description |
|---|---|
| `std::string minusculas(const std::string & texto)` | Returns a copy of `texto` converted to lowercase with `std::tolower`. |
| `bool coincideNombre(const std::string & texto,const std::string & patron,bool parcial)` | Compares a name with a pattern case-insensitively: exact equality or, if `parcial` is true, that the text contains the pattern. |

## [`Inspeccion/PropiedadesComponentes.h`](../../FunshiEngineGL/src/Inspeccion/PropiedadesComponentes.h)

### `struct MotorInspeccion::DefPropiedad`

Component variable accessible through the API: stable name, label, `TipoValor`, allowed values for enumerations, functions for reading to text, validating text and writing through the component's public getters and setters, optional range, and default value as text.

### `class MotorInspeccion::CatalogoPropiedades`

Singleton catalog of the variables exposed by each component type, indexed by canonical name. It is the source queried by `InspeccionEscena` and the CLI to read and write variables.

| Function | Description |
|---|---|
| `static const CatalogoPropiedades & instancia()` | Returns the single instance of the catalog, built on first use. |
| `const std::vector<DefPropiedad> * de(const std::string & tipo) const` | Returns the properties of the given component type, or `nullptr` if that type exposes no variables. |
| `const DefPropiedad * buscar(const std::string & tipo,const std::string & variable) const` | Searches within a component type for the property whose name matches `variable` case-insensitively. Returns `nullptr` if the type or the variable do not exist. |
| `const std::vector<std::string> & tipos() const` | Returns the component types that expose variables, in alphabetical order. |
| `CatalogoPropiedades()` | Registers the properties of all component families (scene, physics, rendering, interface and effects) and sorts the list of types alphabetically. |
| `void registrar(const std::string & tipo,std::vector<DefPropiedad> propiedades)` | Associates the property list with the component type; if the list is empty it registers nothing. |
| `void registrarEscena()` | Registers the properties of the scene components: `Transform`, `Light`, `CameraComponent`, `Color`, `Grid`, `Skybox` and `PropiedadesEscena`. |
| `void registrarFisica()` | Registers the properties of `RigidBody` and of the colliders (`EsfereCollider`, `CubeCollider`, `CapsuleCollider`, `MallaCollider`, `TilemapCollider` and `TerrenoCollider`), the latter with their common visual properties. |
| `void registrarRender()` | Registers the properties of the render and animation components: `Material`, `SocketHueso`, `EmisorParticulas`, `Materiales`, `SpriteRenderer`, `Animador2D`, `Model`, `Tilemap`, `Terreno`, `AnimadorTransform` and `AnimadorEsqueletico`. |
| `void registrarInterfaz()` | Registers the properties of `AudioSource`, `Musica`, `InterfaceComponent`, `Canvas` and `Script`. |
| `void registrarEfectos()` | Registers the scalar properties of `EfectoPantalla`, such as the project shader and the pinning mode. |

### Free and internal functions

| Function | Description |
|---|---|
| `DefPropiedad conMinimo(DefPropiedad propiedad,float minimo)` | Returns the property with an allowed minimum; lower values are rejected when validating and writing. |
| `DefPropiedad conRango(DefPropiedad propiedad,float minimo,float maximo)` | Returns the property with an allowed `[minimo, maximo]` range; values outside it or non-finite values are rejected when validating and writing. |
| `DefPropiedad conDefecto(DefPropiedad propiedad,std::string texto)` | Returns the property with `porDefecto` equal to `texto`. |

## [`Inspeccion/PropiedadesComponentes.cpp`](../../FunshiEngineGL/src/Inspeccion/PropiedadesComponentes.cpp)

### Free and internal functions

| Function | Description |
|---|---|
| `DefPropiedad aplicarRango(DefPropiedad p)` | Wraps the property's `validar` and `escribir` with a range check: the text must be a finite float within the defined minimum and maximum; otherwise the operation fails with the reason in `error`. |

## [`Inspeccion/PropiedadesComponentesDetalle.h`](../../FunshiEngineGL/src/Inspeccion/PropiedadesComponentesDetalle.h)

### Free and internal functions

| Function | Description |
|---|---|
| `template<typename T> DefPropiedad propiedadFlotante(std::string nombre,std::string etiqueta,std::function<float (T *)> getter,std::function<void (T *,float)> setter)` | Creates a float property for the component `T` from a getter and a setter: reads with `textoFlotante` and validates and writes with `leerFlotante`. |
| `template<typename T> DefPropiedad propiedadFlotanteValidado(std::string nombre,std::string etiqueta,std::function<float (T *)> getter,std::function<bool (T *,float)> setter)` | Creates a float property whose setter returns `bool`; if the component rejects the value, `escribir` fails with the message "el motor rechazo el valor". |
| `template<typename T> DefPropiedad propiedadBooleana(std::string nombre,std::string etiqueta,std::function<bool (T *)> getter,std::function<void (T *,bool)> setter)` | Creates a boolean property for the component `T` that is read and written as `true`/`false` (also accepts `1`/`0`). |
| `template<typename T> DefPropiedad propiedadEntera(std::string nombre,std::string etiqueta,std::function<int (T *)> getter,std::function<void (T *,int)> setter)` | Creates an integer property for the component `T` that is read with `textoEntero` and validated and written with `leerEntero`. |
| `template<typename T> DefPropiedad propiedadTexto(std::string nombre,std::string etiqueta,std::function<std::string (T *)> getter,std::function<void (T *,const std::string &)> setter)` | Creates a text property for the component `T`; any text is valid and is passed as is to the setter. |
| `template<typename T> DefPropiedad propiedadEnumeracion(std::string nombre,std::string etiqueta,std::vector<std::string> admitidos,std::function<int (T *)> getter,std::function<void (T *,int)> setter)` | Creates an enumeration property that is read and written by the name of its value in `admitidos`; if the integer read is out of range its number is shown, and unaccepted texts fail with the list of valid values. |
| `template<typename T> DefPropiedad propiedadVec2(std::string nombre,std::string etiqueta,std::function<std::array<float,2> (T *)> getter,std::function<void (T *,float,float)> setter)` | Creates a `Vec2` property for the component `T` that is read as two space-separated numbers and written with `leerVec2`. |
| `template<typename T> DefPropiedad propiedadVec3(std::string nombre,std::string etiqueta,std::function<std::array<float,3> (T *)> getter,std::function<void (T *,float,float,float)> setter)` | Creates a `Vec3` property for the component `T` that is read as three space-separated numbers and written with `leerVec3`. |
| `template<typename T> DefPropiedad propiedadVec4(std::string nombre,std::string etiqueta,std::function<std::array<float,4> (T *)> getter,std::function<void (T *,float,float,float,float)> setter)` | Creates a `Vec4` property for the component `T` that is read as four space-separated numbers and written with `leerVec4`. |
| `std::vector<DefPropiedad> propiedadesCapasTerreno()` | Returns the layer properties of the `Terreno`: `layerCount`, `blendContrast` and `layers`, the latter with the full list of layers as JSON which, when written, adjusts the count and the data of each layer. |

## [`Inspeccion/PropiedadesComponentesFisica.cpp`](../../FunshiEngineGL/src/Inspeccion/PropiedadesComponentesFisica.cpp)

### Free and internal functions

| Function | Description |
|---|---|
| `template<typename T> void agregarVisualesCollider(std::vector<DefPropiedad> & props)` | Adds to `props` the common visual properties of a collider `T`: local offset, visibility in the scene, whether it uses a custom color, and RGBA color. |

## [`Inspeccion/PropiedadesTerreno.cpp`](../../FunshiEngineGL/src/Inspeccion/PropiedadesTerreno.cpp)

### Free and internal functions

| Function | Description |
|---|---|
| `json capasAJson(const Terreno & t)` | Converts the terrain's paint layers into a JSON array with the name, color, texture, texture size, normal map, normal strength and anti-tiling of each layer. |
| `bool capasDesdeJson(const std::string & texto,const Terreno & t,std::vector<CapaTerreno> & capas,std::string & error)` | Parses a JSON array of 1 to `Terreno::kCapasMax` layers; each omitted field takes the value of the existing layer at that position or of a new layer. Returns `false` with the reason in `error` if the JSON is not a valid list, a layer is not an object, or a color does not have three numbers. |

## [`Inspeccion/TextoValor.h`](../../FunshiEngineGL/src/Inspeccion/TextoValor.h)

### `enum MotorInspeccion::TipoValor`

Data types that the inspection API reads and writes as text: `Entero`, `Flotante`, `Booleano`, `Texto`, `Vec2`, `Vec3`, `Vec4` and `Enumeracion`.

### Free and internal functions

| Function | Description |
|---|---|
| `const char * nombreDeTipoValor(TipoValor tipo)` | Returns the readable name of a `TipoValor`, or `"Desconocido"` if it is not recognized. |
| `std::string textoEntero(int valor)` | Returns the integer as decimal text. |
| `std::string textoFlotante(float valor)` | Returns the shortest representation (between 6 and 9 significant digits) that reads back as the same `float`; non-finite values are written as `nan`, `inf` or `-inf`. |
| `std::string textoBooleano(bool valor)` | Returns `"true"` or `"false"`. |
| `std::string textoVec2(float x,float y)` | Returns the two floats separated by a space. |
| `std::string textoVec3(float x,float y,float z)` | Returns the three floats separated by spaces. |
| `std::string textoVec4(float x,float y,float z,float w)` | Returns the four floats separated by spaces. |
| `bool leerEntero(const std::string & texto,int & valor,std::string & error)` | Parses the trimmed text as a decimal integer. Returns `false` with the reason in `error`, without touching `valor`, if it is empty, has trailing characters or exceeds the range of `int`. |
| `bool leerFlotante(const std::string & texto,float & valor,std::string & error)` | Parses the trimmed text as a floating-point number. Returns `false` with the reason in `error`, without touching `valor`, if it is empty, is not numeric or is not finite. |
| `bool leerBooleano(const std::string & texto,bool & valor,std::string & error)` | Parses `true`/`1` or `false`/`0` case-insensitively. Returns `false` with the reason in `error` for any other text. |
| `bool leerVec2(const std::string & texto,float & x,float & y,std::string & error)` | Parses exactly two floats separated by spaces, commas or semicolons. Returns `false` with the reason if the count or any number is not valid. |
| `bool leerVec3(const std::string & texto,float & x,float & y,float & z,std::string & error)` | Parses exactly three floats separated by spaces, commas or semicolons. Returns `false` with the reason if the count or any number is not valid. |
| `bool leerVec4(const std::string & texto,float & x,float & y,float & z,float & w,std::string & error)` | Parses exactly four floats separated by spaces, commas or semicolons. Returns `false` with the reason if the count or any number is not valid. |

## [`Inspeccion/TextoValor.cpp`](../../FunshiEngineGL/src/Inspeccion/TextoValor.cpp)

### Free and internal functions

| Function | Description |
|---|---|
| `std::string recortar(const std::string & texto)` | Returns `texto` without leading and trailing whitespace. |
| `std::vector<std::string> separarNumeros(const std::string & texto)` | Splits `texto` into parts separated by spaces, commas or semicolons, discarding repeated separators. |
