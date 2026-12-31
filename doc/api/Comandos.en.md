# API Reference — Comandos

[Español](Comandos.md) · **English** · [Português](Comandos.pt.md) · [Русский](Comandos.ru.md) · [Deutsch](Comandos.de.md) · [日本語](Comandos.ja.md)

The editor's undo and redo system based on the Command pattern. `IComando` defines the operation, `GestorComandos` maintains the histories and `ComandoAgrupado` combines several commands; the implementations cover objects, components, transforms, terrain, tilemaps and scene properties, and reference objects by id.

Each file of `FunshiEngineGL/src/` is listed with its classes, structs, unions and enums; under each type, a table lists all of its member functions. Functions that do not belong to a type (free, namespace-level or file-internal) are listed at the end of each file.

## [`Comandos/ComandoAgrupado.h`](../../FunshiEngineGL/src/Comandos/ComandoAgrupado.h)

### `class ComandoAgrupado`

Composite command that groups several `IComando` and treats them as a single history operation: `ejecutar` applies them in order and `deshacer` reverts them in reverse order.

| Function | Description |
|---|---|
| `explicit ComandoAgrupado(std::string descripcion)` | Creates an empty group with the given description. |
| `void agregar(std::unique_ptr<IComando> comando)` | Appends the command to the end of the group taking ownership of it; ignores null pointers. |
| `bool vacio() const` | Returns `true` if the group contains no commands. |
| `std::size_t cantidad() const` | Returns the number of commands in the group. |
| `void ejecutar() override` | Executes all the group's commands in the order in which they were added. |
| `void deshacer() override` | Undoes all the group's commands in reverse order. |
| `std::string descripcion() const override` | Returns the description given when constructing the group. |

## [`Comandos/Componentes/AgregarComponenteComando.h`](../../FunshiEngineGL/src/Comandos/Componentes/AgregarComponenteComando.h)

### `class AgregarComponenteComando`

Undoable command that adds a component to a scene object through `EditorController`. Keeps the component while it is not added and recovers it on undo; identifies the object by id.

| Function | Description |
|---|---|
| `AgregarComponenteComando(EditorController * ec,GameObject * obj,std::unique_ptr<Component> comp,SceneRegistry * sr)` | Takes ownership of the component and stores the id and name of the target object and the simple name of the component's type; it does not add it yet. |
| `~AgregarComponenteComando() override = default` | Default destructor; releases the component if the command still owns it. |
| `void ejecutar() override` | Looks up the object by id and adds the component to it through `EditorController::addComponent` (which also registers it with physics if applicable), remembering whether it was added and its pointer. Does nothing if the editor, the registry, the object or the component is missing. |
| `void deshacer() override` | If the component was added, locates it in the object (by pointer or, if not found that way, by type name) and extracts it with `EditorController::extraerComponente`, recovering its ownership. |
| `std::string descripcion() const override` | Returns the text "Agregar componente: <componente> a <objeto>". |

## [`Comandos/Componentes/AjustarPropiedadesEscenaComando.h`](../../FunshiEngineGL/src/Comandos/Componentes/AjustarPropiedadesEscenaComando.h)

### `class AjustarPropiedadesEscenaComando`

Undoable command that changes the scene properties (ambient light, fog, gravity and 2D background) edited from the inspector. Stores the full previous and next state and looks up the root component on each application.

| Function | Description |
|---|---|
| `AjustarPropiedadesEscenaComando(EditorController * editor,const funshi::escena::PropiedadesEscena & antes,const funshi::escena::PropiedadesEscena & despues)` | Stores the editor and copies of the scene properties before and after the change. |
| `void ejecutar() override` | Applies the properties from after the change. |
| `void deshacer() override` | Applies the properties from before the change. |
| `std::string descripcion() const override` | Returns the localized text of the scene properties component. |
| `void aplicar(const funshi::escena::PropiedadesEscena & datos)` | Gets the `PropiedadesEscena` component of the editor's current scene root and sets the given data on it; does nothing if there is no editor or component. |

## [`Comandos/Componentes/AjustarRectUIComando.h`](../../FunshiEngineGL/src/Comandos/Componentes/AjustarRectUIComando.h)

### `class AjustarRectUIComando`

Undoable command that changes the `RectTransformUI` of a Canvas element adjusted with the mouse in the scene view. Stores the full before and after values, and executing restores the new value.

| Function | Description |
|---|---|
| `AjustarRectUIComando(SceneRegistry * registro,int idObjeto,const funshi::escena::RectTransformUI & antes,const funshi::escena::RectTransformUI & despues)` | Stores the registry, the object id and the previous and next rectangles. |
| `void ejecutar() override` | Applies the rectangle from after the change. |
| `void deshacer() override` | Applies the rectangle from before the change. |
| `std::string descripcion() const override` | Returns "Ajustar el rectangulo de interfaz del objeto <id>". |
| `void poner(const funshi::escena::RectTransformUI & valor)` | Looks up the object by id and, if it has `RectTransformUI`, sets the given data on it; does nothing if the registry, the object or the component is missing. |

## [`Comandos/Componentes/AjustarVariableComando.h`](../../FunshiEngineGL/src/Comandos/Componentes/AjustarVariableComando.h)

### `class AjustarVariableComando`

Undoable command that sets a variable of an object's component through an injected reader and writer that work with text. Captures the previous value when constructed and records the error of the last write.

| Function | Description |
|---|---|
| `AjustarVariableComando(EditorController * ec,SceneRegistry * sr,int idObjeto,std::string nombreComponente,std::string nombreVariable,Lector lector,Escritor escritor,std::string valorNuevo)` | Stores the references, names, accessor functions and the new value, and uses the reader to read the variable's current value as the previous value if the object (id 0 is the scene root) and the component exist. |
| `~AjustarVariableComando() override = default` | Default destructor. |
| `void ejecutar() override` | Writes the new value to the variable. |
| `void deshacer() override` | Writes the previous value captured when constructing the command. |
| `std::string descripcion() const override` | Returns "Ajustar <variable> de <componente> en el objeto <id>". |
| `const std::string & valorAnterior() const` | Returns the value the variable had before the adjustment, as text. |
| `const std::string & ultimoError() const` | Returns the error message of the last write; empty if it was accepted. |
| `void escribir(const std::string & valor)` | Clears the last error, looks up the object and the component by name and writes the value with the writer; if the writer rejects it, stores the reason in the last error. |

## [`Comandos/Componentes/QuitarComponenteComando.h`](../../FunshiEngineGL/src/Comandos/Componentes/QuitarComponenteComando.h)

### `class QuitarComponenteComando`

Undoable command that removes a component (by name) from an object through `EditorController`, keeping the extracted component to reinsert it on undo.

| Function | Description |
|---|---|
| `QuitarComponenteComando(EditorController * ec,GameObject * obj,const std::string & nombreComp,SceneRegistry * sr)` | Stores the editor, the registry, the component name, and the object's id and name; it does not remove anything yet. |
| `~QuitarComponenteComando() override = default` | Default destructor; releases the extracted component if the command owns it. |
| `void ejecutar() override` | Looks up the component by name in the object and extracts it with `EditorController::extraerComponente`, which also unregisters it from physics; does nothing if it already holds an extracted component or data is missing. |
| `void deshacer() override` | Reinserts the extracted component into the object through `EditorController::addComponent`. |
| `std::string descripcion() const override` | Returns "Quitar componente: <componente> de <objeto>". |

## [`Comandos/GestorComandos.h`](../../FunshiEngineGL/src/Comandos/GestorComandos.h)

### `class GestorComandos`

Editor undo and redo history based on `IComando`. Keeps two stacks with a default limit of 50 commands, executes or records commands, and allows extracting the last one or discarding those stacked since a mark.

| Function | Description |
|---|---|
| `GestorComandos() = default` | Default constructor: empty histories and a limit of 50 commands. |
| `~GestorComandos() = default` | Default destructor; releases the commands of both stacks. |
| `void ejecutar(std::unique_ptr<IComando> comando)` | Executes the command, pushes it onto the undo history (discarding the oldest if the limit is exceeded) and empties the redo history. |
| `std::string deshacer()` | Undoes the last command and moves it to the redo stack. Returns its description, or an empty string if there was nothing to undo. |
| `std::string rehacer()` | Re-executes the last undone command and moves it to the undo stack. Returns its description, or an empty string if there was nothing to redo. |
| `void registrar(std::unique_ptr<IComando> comando)` | Pushes a command whose effect is already applied, without executing it, respecting the limit and clearing the redo history; ignores null pointers. |
| `const IComando * ultimo() const` | Returns the last command on the undo stack, or `nullptr` if it is empty. |
| `std::unique_ptr<IComando> extraerUltimo()` | Pops and returns the last command of the undo stack without undoing it, or `nullptr` if it is empty. |
| `bool puedeDeshacer() const` | Returns `true` if there are commands to undo. |
| `bool puedeRehacer() const` | Returns `true` if there are commands to redo. |
| `size_t cantidadDeshacer() const` | Returns the number of commands in the undo stack. |
| `void limpiar()` | Empties both history stacks. |
| `void descartarHastaMarca(size_t cantidadPrevia,const IComando * ultimoPrevio)` | Trims the undo stack to size `cantidadPrevia` (and empties the redo stack) if the command at that position is still `ultimoPrevio`; if the mark is 0 or does not match, empties both stacks. |
| `size_t getMaxHistorial() const` | Returns the command limit of the undo history. |
| `void setMaxHistorial(size_t max)` | Sets the command limit of the undo history; it applies on subsequent insertions. |

## [`Comandos/IComando.h`](../../FunshiEngineGL/src/Comandos/IComando.h)

### `class IComando`

Interface of the editor's undoable operations (Command pattern): each implementation knows how to execute, undo and describe itself. It is used by `GestorComandos` and `ComandoAgrupado`.

| Function | Description |
|---|---|
| `virtual ~IComando() = default` | Default virtual destructor. |
| `virtual void ejecutar() = 0` | Applies the command's effect. |
| `virtual void deshacer() = 0` | Reverts the command's effect. |
| `virtual std::string descripcion() const = 0` | Returns a readable text describing the command. |

## [`Comandos/Objetos/BorrarObjetoComando.h`](../../FunshiEngineGL/src/Comandos/Objetos/BorrarObjetoComando.h)

### `class BorrarObjetoComando`

Undoable command that deletes an object and its subtree through `EditorController`. Instead of destroying them, it keeps the extracted objects to restore them under the original parent on undo.

| Function | Description |
|---|---|
| `BorrarObjetoComando(EditorController * ec,GameObject * obj,SceneRegistry * sr)` | Stores the editor, the registry, and the id, name and parent id of the object to delete. |
| `~BorrarObjetoComando() override = default` | Default destructor; releases the extracted objects that the command keeps. |
| `void ejecutar() override` | Looks up the object by id, updates its parent's id and extracts its subtree with `EditorController::extraerSubarbol` (which unregisters physics bodies and clears the selection), storing it for undo. |
| `void deshacer() override` | Restores the extracted subtree under the original parent (looked up by id) through `EditorController::restaurarSubarbol`. |
| `std::string descripcion() const override` | Returns "Borrar objeto: <nombre>". |

## [`Comandos/Objetos/CrearObjetoComando.h`](../../FunshiEngineGL/src/Comandos/Objetos/CrearObjetoComando.h)

### `class CrearObjetoComando`

Undoable command that inserts into the scene an object already built by a factory. Stores the parent by id and resolves it on each execution; on undo it extracts the created subtree and keeps it for redo.

| Function | Description |
|---|---|
| `GameObject * resolverPadre() const` | Returns the parent object looked up by id, or the scene root if it does not exist; `nullptr` if there is no registry. |
| `CrearObjetoComando(EditorController * ec,SceneRegistry * sr,std::unique_ptr<GameObject> o,GameObject * p=nullptr)` | Takes ownership of the object, stores the parent id (0, the root, if not given) and the object's name, or the name of its type if it has none. |
| `~CrearObjetoComando() override = default` | Default destructor; releases the object or subtree that the command keeps. |
| `void ejecutar() override` | The first time it inserts the object with `EditorController::createGameObject` under the resolved parent; on redo it restores the saved subtree. In both cases it records the id of the created object. |
| `void deshacer() override` | Extracts the created object's subtree from the scene, stores it for redo and sets the created id to -1. |
| `std::string descripcion() const override` | Returns "Crear objeto: <nombre>". |
| `int idCreado() const` | Returns the id of the object created in the last execution, or -1 if it has not been executed yet or was undone. |

## [`Comandos/Objetos/DuplicarObjetoComando.h`](../../FunshiEngineGL/src/Comandos/Objetos/DuplicarObjetoComando.h)

### `class DuplicarObjetoComando`

Undoable command that duplicates an object with its subtree through `EditorController`, which registers the cloned bodies and publishes the events. Stores only ids: undo deletes the copies and redo duplicates the original again.

| Function | Description |
|---|---|
| `DuplicarObjetoComando(EditorController * ec,GameObject * obj,GameObject * padre,SceneRegistry * sr)` | Stores the editor, the registry, the id and name of the original object, and the parent id of the copy. |
| `~DuplicarObjetoComando() override = default` | Default destructor. |
| `void ejecutar() override` | Duplicates the original under the given parent with `EditorController::duplicarObjeto` and recursively walks the copy to record the ids of all created objects. |
| `void deshacer() override` | Deletes with `EditorController::deleteGameObject`, in reverse order, the created objects that still exist and empties the id list. |
| `std::string descripcion() const override` | Returns "Duplicar objeto: <nombre>". |

## [`Comandos/Objetos/EstablecerTagComando.h`](../../FunshiEngineGL/src/Comandos/Objetos/EstablecerTagComando.h)

### `class EstablecerTagComando`

Undoable command that sets the tag of an object and restores the previous one on undo.

| Function | Description |
|---|---|
| `EstablecerTagComando(EditorController * ec,SceneRegistry * sr,GameObject * obj,std::string nuevaEtiqueta)` | Stores the new tag and, from the object, its id, name and current tag. |
| `~EstablecerTagComando() override = default` | Default destructor. |
| `void ejecutar() override` | Looks up the object by id and assigns it the new tag. |
| `void deshacer() override` | Looks up the object by id and restores its previous tag. |
| `std::string descripcion() const override` | Returns "Etiquetar <objeto> como <etiqueta>". |

## [`Comandos/Objetos/LimpiarEscenaComando.h`](../../FunshiEngineGL/src/Comandos/Objetos/LimpiarEscenaComando.h)

### `class LimpiarEscenaComando`

Undoable command that empties the scene by extracting each direct child subtree of the root, except the one containing the first game camera. Stores the subtrees in order and the position of the camera so the hierarchy is restored exactly on undo.

| Function | Description |
|---|---|
| `LimpiarEscenaComando(EditorController * ec,SceneRegistry * sr)` | Stores the editor and the registry; it does not extract anything yet. |
| `~LimpiarEscenaComando() override = default` | Default destructor; releases the extracted subtrees that the command keeps. |
| `void ejecutar() override` | Locates the direct child of the root that contains the first object with a `CameraComponent` and keeps it, noting its position; extracts with `EditorController::extraerSubarbol` all other direct children of the root and stores their subtrees in order. |
| `void deshacer() override` | Momentarily extracts the camera's preserved subtree and restores all saved subtrees under the root, reinserting the camera's one at its original position. |
| `std::string descripcion() const override` | Returns the localized text of the clear-scene action. |

## [`Comandos/Objetos/ReparentarComando.h`](../../FunshiEngineGL/src/Comandos/Objetos/ReparentarComando.h)

### `class ReparentarComando`

Undoable command that changes an object's parent in the hierarchy through `EditorController::reparentGameObject`, storing the ids of the previous and new parent.

| Function | Description |
|---|---|
| `ReparentarComando(EditorController * ec,GameObject * obj,GameObject * nuevoPadre,SceneRegistry * sr)` | Stores the object's id and name, the id of its current parent and the id of the new parent. |
| `~ReparentarComando() override = default` | Default destructor. |
| `void ejecutar() override` | Looks up the object and the new parent by id and moves the object under it with `EditorController::reparentGameObject`, which updates the physics body while keeping the pose; does nothing if either does not exist. |
| `void deshacer() override` | Looks up the object and the previous parent by id and places it back under that parent; does nothing if either does not exist. |
| `std::string descripcion() const override` | Returns "Reparentar: <nombre>". |

## [`Comandos/Terreno/CapasTerrenoComando.h`](../../FunshiEngineGL/src/Comandos/Terreno/CapasTerrenoComando.h)

### `class CapasTerrenoComando`

Undoable command that records in the history the addition or removal of a paint layer of a `Terreno`. Stores the previous and next `EstadoCapasTerreno`; it is created with the change already applied, so its first execution does nothing.

| Function | Description |
|---|---|
| `CapasTerrenoComando(SceneRegistry * escena,int idObjeto,EstadoCapasTerreno antes,EstadoCapasTerreno despues,std::string descripcion)` | Stores the registry, the object id, the previous and next layer states and the description, marking the change as already applied. |
| `void ejecutar() override` | The first time it only clears the already-applied change flag; on subsequent calls (redo) it restores the subsequent layer state in the `Terreno`. |
| `void deshacer() override` | Restores the previous layer state in the `Terreno`. |
| `std::string descripcion() const override` | Returns the description received when constructing the command. |
| `Terreno * terreno() const` | Returns the `Terreno` component of the object looked up by id, or `nullptr` if the object or the component does not exist. |

## [`Comandos/Terreno/PincelTerrenoComando.h`](../../FunshiEngineGL/src/Comandos/Terreno/PincelTerrenoComando.h)

### `class PincelTerrenoComando`

Undoable command that represents a complete brush stroke on a `Terreno` as a `ParcheTerreno`. The stroke was already applied while painting: the first execution does nothing, redo writes the next state and undo writes the previous one.

| Function | Description |
|---|---|
| `PincelTerrenoComando(SceneRegistry * escena,int idObjeto,ParcheTerreno parche)` | Stores the registry, the object id and the stroke's `ParcheTerreno`, marking the stroke as already applied. |
| `void ejecutar() override` | The first time it only clears the already-applied stroke flag; on subsequent calls it applies the `ParcheTerreno` with the state after the stroke. |
| `void deshacer() override` | Applies the `ParcheTerreno` with the state from before the stroke. |
| `std::string descripcion() const override` | Returns "Pincel de terreno (<n> KB)" with the size of the `ParcheTerreno` in kilobytes. |
| `class:Terreno * terreno() const` | Returns the `Terreno` component of the object looked up by id, or `nullptr` if it does not exist. |

## [`Comandos/Terreno/ResolucionTerrenoComando.h`](../../FunshiEngineGL/src/Comandos/Terreno/ResolucionTerrenoComando.h)

### `class ResolucionTerrenoComando`

Undoable command that records the change in the vertex count of a `Terreno`, storing the full terrain data before and after resampling. It is created with the change already applied, so its first execution does nothing.

| Function | Description |
|---|---|
| `ResolucionTerrenoComando(SceneRegistry * escena,int idObjeto,Datos antes,Datos despues,std::string descripcion)` | Stores the registry, the object id, the previous and next terrain data (shared) and the description, marking the change as already applied. |
| `void ejecutar() override` | The first time it only clears the already-applied change flag; on subsequent calls it restores the subsequent data in the `Terreno`. |
| `void deshacer() override` | Restores in the `Terreno` the data from before the resolution change. |
| `std::string descripcion() const override` | Returns the description received when constructing the command. |
| `Terreno * terreno() const` | Returns the `Terreno` component of the object looked up by id, or `nullptr` if it does not exist. |

## [`Comandos/Tilemap/PintarTilesComando.h`](../../FunshiEngineGL/src/Comandos/Tilemap/PintarTilesComando.h)

### `class PintarTilesComando`

Undoable command that represents a tile painting stroke as the list of changed cells (`CambioTile`) of a `Tilemap`. Executing reapplies the new values and undo returns each cell to its previous value.

| Function | Description |
|---|---|
| `PintarTilesComando(SceneRegistry * escena,int idObjeto,std::vector<CambioTile> cambios)` | Stores the registry, the object id and the list of cell changes. |
| `void ejecutar() override` | Reapplies the new value of each cell to the `Tilemap` with `PincelTilemap::rehacer`. |
| `void deshacer() override` | Returns each cell of the `Tilemap` to its previous value with `PincelTilemap::deshacer`. |
| `std::string descripcion() const override` | Returns "Pintar tiles (<n> celdas)" with the number of changes. |
| `class:Tilemap * tilemap() const` | Returns the `Tilemap` component of the object looked up by id, or `nullptr` if it does not exist. |

## [`Comandos/Transform/TransformComando.h`](../../FunshiEngineGL/src/Comandos/Transform/TransformComando.h)

### `class TransformComando`

Undoable command that changes the position, rotation (angle and axis) and scale of an object's `Transform`. Captures the previous state when constructed and receives the new one with `setNuevoEstado`.

| Function | Description |
|---|---|
| `TransformComando(EditorController * ec,GameObject * obj,SceneRegistry * sr)` | Stores the object's id and name and copies the current translation, rotation and scale of its `Transform` as the previous state. |
| `~TransformComando() override = default` | Default destructor. |
| `void setNuevoEstado(float px,float py,float pz,float angle,float rx,float ry,float rz,float sx,float sy,float sz)` | Stores the new position, rotation angle and axis, and scale, and marks the new state as available. |
| `void ejecutar() override` | Applies the new position, rotation and scale to the object's `Transform`; does nothing if `setNuevoEstado` was not called or the object does not exist. |
| `void deshacer() override` | Restores the previous position, rotation and scale in the object's `Transform`. |
| `std::string descripcion() const override` | Returns "Transformar: <nombre>". |
