# API Reference — Entity

[Español](Entity.md) · **English** · [Português](Entity.pt.md) · [Русский](Entity.ru.md) · [Deutsch](Entity.de.md) · [日本語](Entity.ja.md)

Common base of scene objects. `Entity` manages component ownership, the parent-child hierarchy, the computation of the global transform and the common part of the object binary format.

Each file of `FunshiEngineGL/src/` is listed with its classes, structs, unions and enums; under each type, a table lists all of its member functions. Functions that do not belong to a type (free, namespace-level or file-internal) are listed at the end of each file.

## [`Entity/Entity.h`](../../FunshiEngineGL/src/Entity/Entity.h)

### `class Entity`

Abstract base class of scene objects: owns its components (it always creates its own `Transform`), maintains its place in the hierarchy (parent, children and origin transform) and computes the global transform with a cache. Implements the common part of binary serialization (header, origin transform and components with block size) and delegates to the derived class, such as `GameObject`, its own attributes and the file names.

| Function | Description |
|---|---|
| `void clearComponents()` | Empties the component list and the type index of `getComponent`, then destroys all components owned by the entity. |
| `void invalidarConsultasPorTipo()` | Empties the type index of `getComponent`. It is called by `addComponent`, `deleteComponent` and `extractComponent` after changing the list (before destroying the removed component) and by `clearComponents`. It also reports a hierarchy change with `avisarCambioJerarquia`. |
| `void avisarCambioComponentes()` | Increments the scene registry's component change counter, if the entity has one. Called by `addComponent` (when it adds), `deleteComponent`, `extractComponent` and `clearComponents`. |
| `template<typename T> T * buscarComponente() const` | Resolves `getComponent<T>` from the type index; if the type is not there yet, it walks the list with `dynamic_cast` up to the first component that is a `T` or derives from `T` and records the result, also when it is `nullptr`. |
| `virtual std::uint32_t serializeFlags() const` | Returns the flags written in the header of the entity's binary; the base implementation returns 0. |
| `virtual void serializeLocalAtributes() = 0` | Writes to the binary the attributes specific to the concrete entity (id, name, state, tag); each derived class implements it. |
| `virtual void deserializeLocalAtributes() = 0` | Reads from binary the attributes specific to the concrete entity; each derived class implements it. |
| `void serializeGlobalAtributes()` | Writes the binary header (`FOB2` marker, version 2 and the derived class's flags), then the origin transform and finally the derived class's local attributes. |
| `void serializeExternalAtributes()` | Writes the attributes that do not belong to the entity itself; currently, the origin transform. |
| `void serializeTransformOrigin()` | Writes a byte indicating whether there is an origin transform and, if there is, the type name `TransformOrigin`, a block size and the `Transform` data, seeking back at the end to fill in the actual size written. |
| `void deserializeGlobalAtributes()` | Detects the `FOB2` header and, if valid, stores the version and the read flags; otherwise, rewinds and assumes the version 1 format. Then reads the origin transform and the derived class's local attributes. |
| `void deserializeExternalAtributes()` | Reads the attributes that are not specific to the entity; currently, the origin transform. |
| `void deserializeTransformOrigin()` | Reads the origin transform according to the binary version: if present and the name is `TransformOrigin`, creates its own `Transform` when there is none and loads its data; with version 2 the read does not go past the block size (`AdaptadorFlujo::LimitePayload`) and then it skips to the end of the block. On missing or invalid data it leaves the origin transform at `nullptr`. On exit it reports a hierarchy change with `avisarCambioJerarquia`. |
| `void serializeEntityComponents()` | Writes the number of components and each one as type name, block size and data, in two passes: first all except `PropiedadesEscena` and `RigidBody`, and then those two, so that when reading the `RigidBody` it finds its collider. |
| `void deserializeEntityComponents(GameObject & owner)` | Empties the components and reads from binary the count and each component, creating it with `ComponentFactory` for `owner`, loading its data and adding it; in version 2 the read of each component does not go past the size of its block (`AdaptadorFlujo::LimitePayload`), it skips unknown types by size and stops on invalid values. At the end it calls `onLoaded(owner)` on each component that `addComponent` accepted. |
| `virtual void serializeEntity()` | Write extension point; the base implementation writes the global attributes with `serializeGlobalAtributes`. |
| `virtual void deserializeEntity()` | Extension point for reading; the base implementation reads the global attributes with `deserializeGlobalAtributes`. |
| `Entity()` | Creates an entity without a parent with a component list that contains its own `Transform`. |
| `Entity(Entity * origin)` | Creates an entity with its own `Transform`, takes `origin` as parent and its `Transform` as the origin transform, and registers itself as a child of `origin` if it is not null. |
| `virtual ~Entity()` | Removes itself from its parent's child list, unlinks its children (parent and origin transform set to `nullptr`) and destroys its components. It also reports a hierarchy change with `avisarCambioJerarquia`. |
| `Binario * getMyBinario()` | Returns the `Binario` used to read and write the entity, or `nullptr` if there is none. |
| `void setOriginTransform(Transform * newOriginTransform)` | Releases the own origin transform, if there was one, and uses the given transform as the origin without taking ownership of it. It also reports a hierarchy change with `avisarCambioJerarquia`. |
| `Transform * getOriginTransform() const` | Returns the origin transform (the parent's or one read from the binary), or `nullptr` if there is none. |
| `void setParentEntity(Entity * parent)` | Changes the parent: removes itself from the previous parent's children, adds itself to the new parent's children and uses its `Transform` as the origin transform (or none if the parent is `nullptr`); does nothing if the parent does not change. |
| `Entity * getParentEntity() const` | Returns the parent entity, or `nullptr` if it has none. |
| `const std::vector<Entity * > & getChildEntities() const` | Returns the list of direct child entities. |
| `bool addComponent(Component * component)` | If the pointer is already a component of the entity it returns `false` without touching it; otherwise it takes ownership of it and adds it with the overload that receives a `std::unique_ptr`, whose result it returns. |
| `bool addComponent(std::unique_ptr<Component> component)` | Adds the component taking ownership of it, unless it is null. Allows only one collider per object and only one component per type, except for the types that the `CatalogoComponentes` marks as multiple; if it is rejected, the component is destroyed. Returns `true` if it was added and `false` if it was rejected. |
| `void deleteComponent(Component * component)` | Removes the component from the list and destroys it; does nothing if it is null or does not belong to the entity. |
| `std::unique_ptr<Component> extractComponent(Component * component)` | Removes the component from the entity without destroying it and returns its ownership, or `nullptr` if it is null or does not belong to the entity. |
| `Component * getComponentByName(const std::string & typeName)` | Returns the first component whose simple type name matches `typeName`, or `nullptr` if there is none. |
| `void fijarContadorCambiosComponentes(std::uint64_t * contador)` | Sets the component change counter of the scene registry the entity is in; the registry passes it when registering the entity and passes `nullptr` when removing it. Outside a scene, component additions and removals notify no one. |
| `const Component * getComponentByName(const std::string & typeName) const` | Constant version: walks the components and returns the first one whose simple type name, taken from the `nombreSimpleTipo` cache, matches `typeName`, or `nullptr` if there is none. |
| `bool hasComponent(const std::string & typeName) const` | Returns `true` if the entity has a component with that simple type name. |
| `ListaDE<Component * > * getComponents()` | Returns the (non-owning) list of the entity's components. It is for queries only: additions and removals go through `addComponent`, `deleteComponent` and `extractComponent`, which keep the type index of `getComponent` up to date. |
| `const ListaDE<Component * > * getComponents() const` | Returns the (non-owning) list of the entity's components, constant version. |
| `template<typename T> T * getComponent()` | Template that returns the first component, in insertion order, that is a `T` or derives from `T` (`getComponent<Collider>()` finds any collider), or `nullptr` if there is none. The answer comes from the entity's type index: a repeated query, with the type present or absent, does not walk the list again. |
| `template<typename T> const T * getComponent() const` | Read-only template with the same result as the mutable version, as `const T *`; it shares the type index. |
| `virtual bool saveEntity(std::string filename) = 0` | Saves the entity to its binary file (the final name is decided by the derived class). Returns `false` if the file could not be opened. |
| `virtual bool loadEntity(std::string filename) = 0` | Loads the entity from its binary file (the final name is decided by the derived class). Returns `false` if the file could not be opened. |
| `virtual Transform * getGlobalTransform()` | Returns the global `Transform`: the local one composed with the parent's global one (or the origin transform) and, if there is an active `SocketHueso`, with the bone matrix of the parent's `AnimadorEsqueletico`. The `SocketHueso` query at each level comes from the type index of `getComponent`, without walking the list when there is none. Returns the local one if there is no parent or it is the identity, reuses the computation if nothing changed and always points to the same internal member; `nullptr` if there is no `Transform`. The computation is reused while the local `Transform` and the parent global used are the same objects with the same revision (`Transform::getRevision()`); with an active `SocketHueso` it is recomputed on every query. If a pass of `SceneRegistry::actualizarTransformsGlobales` pinned the entity's global and no `Transform` revision or hierarchy has changed since, it returns the pinned result without walking up the parents; entities with a `SocketHueso` on themselves or on an ancestor are not pinned. |
| `static void avisarCambioJerarquia()` | Increments the global counter of the changes that can change a global transform without writing any `Transform`: an entity's parent, origin transform or components. |
| `static std::uint64_t empezarPasadaTransforms()` | Starts a pass of global transforms: voids the results pinned by the previous pass and returns the number of the new pass. |
| `void actualizarGlobalEnPasada(std::uint64_t pasada)` | Computes the entity's global from its parent's global pinned in the same pass (or queried with `getGlobalTransform` if the parent did not go through it) and pins it with the pass number. Records whether the global can follow a bone: the entity has a `SocketHueso`, its parent follows one, or the parent did not go through the pass. |
| `static void terminarPasadaTransforms(std::uint64_t pasada)` | Records the `Transform` revision counter and the hierarchy change counter and makes the pass current. |
| `static bool pasadaTransformsVigente(std::uint64_t pasada)` | Returns `true` if the pass is the last one that finished and no `Transform` revision or hierarchy has changed since. |
| `Transform * calcularGlobal(Transform * local,Transform * parentGlobal)` | Composes the local `Transform` with the parent's global (or the origin transform): without a parent it returns the local one; with an active `SocketHueso` and an `AnimadorEsqueletico` on the parent it goes through the bone matrix and always recomputes; with an identity parent it returns the local one; otherwise it reuses `globalTransformCache` when the `Transform`s used and their revisions did not change, and if they changed it recomputes and decomposes it. |

### `struct Entity::CacheTransformGlobal`

Inputs of the last computed global transform: indicates whether it is valid, the local `Transform` and the parent global (or the origin transform) used, and their revisions in that computation.

### `struct Entity::ConsultaPorTipo`

Entry of the type index of `getComponent`: the address of the `std::type_info` of the requested type and the component found as `void *` (`nullptr` if there is none).

## [`Entity/EntitySerializacion.cpp`](../../FunshiEngineGL/src/Entity/EntitySerializacion.cpp)

### `struct Entity::deserializeTransformOrigin::AvisoAlSalir`

Local guard of `Entity::deserializeTransformOrigin` that reports the hierarchy change when the function exits by any path.

| Function | Description |
|---|---|
| `~AvisoAlSalir()` | Calls `Entity::avisarCambioJerarquia`. |

### Free and internal functions

| Function | Description |
|---|---|
| `void saltarInterfazNativaAnterior(std::ifstream * file)` | Skips in the stream the binary block of a `UIComponent` component (marker, version, active, z, size and data) to keep the object read aligned; sets `failbit` if the marker does not match or the size exceeds 4 MiB. |
| `bool esTransformIdentidad(const Transform * t)` | Returns `true` if the transform has a null translation, a null rotation angle and scale 1 on all three axes (tolerance 1e-6). |
