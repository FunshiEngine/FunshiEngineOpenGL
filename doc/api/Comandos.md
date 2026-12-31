# Referencia de API — Comandos

**Español** · [English](Comandos.en.md) · [Português](Comandos.pt.md) · [Русский](Comandos.ru.md) · [Deutsch](Comandos.de.md) · [日本語](Comandos.ja.md)

Sistema de deshacer y rehacer del editor basado en el patrón Command. `IComando` define la operación, `GestorComandos` mantiene los historiales y `ComandoAgrupado` combina varios comandos; las implementaciones cubren objetos, componentes, transformaciones, terreno, tilemaps y propiedades de escena, y referencian los objetos por id.

Cada archivo de `FunshiEngineGL/src/` aparece con sus clases, structs, uniones y enums; debajo de cada tipo, una tabla con todas sus funciones miembro. Las funciones que no pertenecen a un tipo (libres, de un namespace o internas del archivo) se listan al final de cada archivo.

## [`Comandos/ComandoAgrupado.h`](../../FunshiEngineGL/src/Comandos/ComandoAgrupado.h)

### `class ComandoAgrupado`

Comando compuesto que agrupa varios `IComando` y los trata como una sola operación del historial: `ejecutar` los aplica en orden y `deshacer` los revierte en orden inverso.

| Función | Descripción |
|---|---|
| `explicit ComandoAgrupado(std::string descripcion)` | Crea un grupo vacío con la descripción indicada. |
| `void agregar(std::unique_ptr<IComando> comando)` | Añade el comando al final del grupo tomando su posesión; ignora punteros nulos. |
| `bool vacio() const` | Devuelve `true` si el grupo no contiene comandos. |
| `std::size_t cantidad() const` | Devuelve la cantidad de comandos del grupo. |
| `void ejecutar() override` | Ejecuta todos los comandos del grupo en el orden en que se agregaron. |
| `void deshacer() override` | Deshace todos los comandos del grupo en orden inverso. |
| `std::string descripcion() const override` | Devuelve la descripción dada al construir el grupo. |

## [`Comandos/Componentes/AgregarComponenteComando.h`](../../FunshiEngineGL/src/Comandos/Componentes/AgregarComponenteComando.h)

### `class AgregarComponenteComando`

Comando deshacible que agrega un componente a un objeto de la escena a través de `EditorController`. Conserva el componente mientras no está agregado y lo recupera al deshacer; identifica el objeto por id.

| Función | Descripción |
|---|---|
| `AgregarComponenteComando(EditorController * ec,GameObject * obj,std::unique_ptr<Component> comp,SceneRegistry * sr)` | Toma posesión del componente y guarda el id y el nombre del objeto destino y el nombre simple del tipo del componente; no lo agrega todavía. |
| `~AgregarComponenteComando() override = default` | Destructor por defecto; libera el componente si el comando todavía lo posee. |
| `void ejecutar() override` | Busca el objeto por id y le agrega el componente mediante `EditorController::addComponent` (que también lo registra en física si corresponde), recordando si se agregó y su puntero. No hace nada si faltan el editor, el registro, el objeto o el componente. |
| `void deshacer() override` | Si el componente se agregó, lo localiza en el objeto (por puntero o, si no lo encuentra así, por nombre de tipo) y lo extrae con `EditorController::extraerComponente`, recuperando su posesión. |
| `std::string descripcion() const override` | Devuelve el texto "Agregar componente: <componente> a <objeto>". |

## [`Comandos/Componentes/AjustarPropiedadesEscenaComando.h`](../../FunshiEngineGL/src/Comandos/Componentes/AjustarPropiedadesEscenaComando.h)

### `class AjustarPropiedadesEscenaComando`

Comando deshacible que cambia las propiedades de la escena (luz ambiente, niebla, gravedad y fondo 2D) editadas desde el inspector. Guarda el estado completo anterior y posterior y busca el componente raíz en cada aplicación.

| Función | Descripción |
|---|---|
| `AjustarPropiedadesEscenaComando(EditorController * editor,const funshi::escena::PropiedadesEscena & antes,const funshi::escena::PropiedadesEscena & despues)` | Guarda el editor y copias de las propiedades de la escena antes y después del cambio. |
| `void ejecutar() override` | Aplica las propiedades posteriores al cambio. |
| `void deshacer() override` | Aplica las propiedades anteriores al cambio. |
| `std::string descripcion() const override` | Devuelve el texto localizado del componente de propiedades de la escena. |
| `void aplicar(const funshi::escena::PropiedadesEscena & datos)` | Obtiene el componente `PropiedadesEscena` de la raíz de la escena actual del editor y le fija los datos indicados; no hace nada si no hay editor o componente. |

## [`Comandos/Componentes/AjustarRectUIComando.h`](../../FunshiEngineGL/src/Comandos/Componentes/AjustarRectUIComando.h)

### `class AjustarRectUIComando`

Comando deshacible que cambia el `RectTransformUI` de un elemento de Canvas ajustado con el ratón en la vista de escena. Guarda los valores completos de antes y de después y ejecutar repone el valor nuevo.

| Función | Descripción |
|---|---|
| `AjustarRectUIComando(SceneRegistry * registro,int idObjeto,const funshi::escena::RectTransformUI & antes,const funshi::escena::RectTransformUI & despues)` | Guarda el registro, el id del objeto y los rectángulos anterior y posterior. |
| `void ejecutar() override` | Aplica el rectángulo posterior al cambio. |
| `void deshacer() override` | Aplica el rectángulo anterior al cambio. |
| `std::string descripcion() const override` | Devuelve "Ajustar el rectangulo de interfaz del objeto <id>". |
| `void poner(const funshi::escena::RectTransformUI & valor)` | Busca el objeto por id y, si tiene `RectTransformUI`, le fija los datos indicados; no hace nada si falta el registro, el objeto o el componente. |

## [`Comandos/Componentes/AjustarVariableComando.h`](../../FunshiEngineGL/src/Comandos/Componentes/AjustarVariableComando.h)

### `class AjustarVariableComando`

Comando deshacible que ajusta una variable de un componente de un objeto mediante un lector y un escritor inyectados que trabajan con texto. Captura el valor anterior al construirse y registra el error de la última escritura.

| Función | Descripción |
|---|---|
| `AjustarVariableComando(EditorController * ec,SceneRegistry * sr,int idObjeto,std::string nombreComponente,std::string nombreVariable,Lector lector,Escritor escritor,std::string valorNuevo)` | Guarda las referencias, nombres, funciones de acceso y el valor nuevo, y lee con el lector el valor actual de la variable como valor anterior si el objeto (id 0 es la raíz de la escena) y el componente existen. |
| `~AjustarVariableComando() override = default` | Destructor por defecto. |
| `void ejecutar() override` | Escribe el valor nuevo en la variable. |
| `void deshacer() override` | Escribe el valor anterior capturado al construir el comando. |
| `std::string descripcion() const override` | Devuelve "Ajustar <variable> de <componente> en el objeto <id>". |
| `const std::string & valorAnterior() const` | Devuelve el valor que tenía la variable antes del ajuste, en texto. |
| `const std::string & ultimoError() const` | Devuelve el mensaje de error de la última escritura; vacío si fue aceptada. |
| `void escribir(const std::string & valor)` | Limpia el último error, busca el objeto y el componente por nombre y escribe el valor con el escritor; si este lo rechaza, guarda el motivo en el último error. |

## [`Comandos/Componentes/QuitarComponenteComando.h`](../../FunshiEngineGL/src/Comandos/Componentes/QuitarComponenteComando.h)

### `class QuitarComponenteComando`

Comando deshacible que quita un componente (por nombre) de un objeto a través de `EditorController`, conservando el componente extraído para reinsertarlo al deshacer.

| Función | Descripción |
|---|---|
| `QuitarComponenteComando(EditorController * ec,GameObject * obj,const std::string & nombreComp,SceneRegistry * sr)` | Guarda el editor, el registro, el nombre del componente y el id y nombre del objeto; no quita nada todavía. |
| `~QuitarComponenteComando() override = default` | Destructor por defecto; libera el componente extraído si el comando lo posee. |
| `void ejecutar() override` | Busca el componente por nombre en el objeto y lo extrae con `EditorController::extraerComponente`, que también lo desregistra de física; no hace nada si ya tiene un componente extraído o faltan datos. |
| `void deshacer() override` | Reinserta en el objeto el componente extraído mediante `EditorController::addComponent`. |
| `std::string descripcion() const override` | Devuelve "Quitar componente: <componente> de <objeto>". |

## [`Comandos/GestorComandos.h`](../../FunshiEngineGL/src/Comandos/GestorComandos.h)

### `class GestorComandos`

Historial de deshacer y rehacer del editor basado en `IComando`. Mantiene dos pilas con un límite de 50 comandos por defecto, ejecuta o registra comandos, y permite extraer el último o descartar los apilados desde una marca.

| Función | Descripción |
|---|---|
| `GestorComandos() = default` | Constructor por defecto: historiales vacíos y límite de 50 comandos. |
| `~GestorComandos() = default` | Destructor por defecto; libera los comandos de ambas pilas. |
| `void ejecutar(std::unique_ptr<IComando> comando)` | Ejecuta el comando, lo apila en el historial de deshacer (descartando el más antiguo si se supera el límite) y vacía el historial de rehacer. |
| `std::string deshacer()` | Deshace el último comando y lo pasa a la pila de rehacer. Devuelve su descripción, o cadena vacía si no había nada que deshacer. |
| `std::string rehacer()` | Vuelve a ejecutar el último comando deshecho y lo pasa a la pila de deshacer. Devuelve su descripción, o cadena vacía si no había nada que rehacer. |
| `void registrar(std::unique_ptr<IComando> comando)` | Apila un comando cuyo efecto ya está aplicado, sin ejecutarlo, respetando el límite y vaciando el historial de rehacer; ignora punteros nulos. |
| `const IComando * ultimo() const` | Devuelve el último comando de la pila de deshacer, o `nullptr` si está vacía. |
| `std::unique_ptr<IComando> extraerUltimo()` | Saca y devuelve el último comando de la pila de deshacer sin deshacerlo, o `nullptr` si está vacía. |
| `bool puedeDeshacer() const` | Devuelve `true` si hay comandos para deshacer. |
| `bool puedeRehacer() const` | Devuelve `true` si hay comandos para rehacer. |
| `size_t cantidadDeshacer() const` | Devuelve la cantidad de comandos en la pila de deshacer. |
| `void limpiar()` | Vacía ambas pilas del historial. |
| `void descartarHastaMarca(size_t cantidadPrevia,const IComando * ultimoPrevio)` | Recorta la pila de deshacer al tamaño `cantidadPrevia` (y vacía la de rehacer) si el comando en esa posición sigue siendo `ultimoPrevio`; si la marca es 0 o no coincide, vacía ambas pilas. |
| `size_t getMaxHistorial() const` | Devuelve el límite de comandos del historial de deshacer. |
| `void setMaxHistorial(size_t max)` | Fija el límite de comandos del historial de deshacer; se aplica en las próximas inserciones. |

## [`Comandos/IComando.h`](../../FunshiEngineGL/src/Comandos/IComando.h)

### `class IComando`

Interfaz de las operaciones deshacibles del editor (patrón Command): cada implementación sabe ejecutarse, deshacerse y describirse. La usan `GestorComandos` y `ComandoAgrupado`.

| Función | Descripción |
|---|---|
| `virtual ~IComando() = default` | Destructor virtual por defecto. |
| `virtual void ejecutar() = 0` | Aplica el efecto del comando. |
| `virtual void deshacer() = 0` | Revierte el efecto del comando. |
| `virtual std::string descripcion() const = 0` | Devuelve un texto legible que describe el comando. |

## [`Comandos/Objetos/BorrarObjetoComando.h`](../../FunshiEngineGL/src/Comandos/Objetos/BorrarObjetoComando.h)

### `class BorrarObjetoComando`

Comando deshacible que borra un objeto y su subárbol a través de `EditorController`. En lugar de destruirlos, conserva los objetos extraídos para restaurarlos bajo el padre original al deshacer.

| Función | Descripción |
|---|---|
| `BorrarObjetoComando(EditorController * ec,GameObject * obj,SceneRegistry * sr)` | Guarda el editor, el registro y el id, nombre e id del padre del objeto a borrar. |
| `~BorrarObjetoComando() override = default` | Destructor por defecto; libera los objetos extraídos que el comando conserve. |
| `void ejecutar() override` | Busca el objeto por id, actualiza el id de su padre y extrae su subárbol con `EditorController::extraerSubarbol` (que desregistra cuerpos físicos y limpia la selección), guardándolo para deshacer. |
| `void deshacer() override` | Restaura el subárbol extraído bajo el padre original (buscado por id) mediante `EditorController::restaurarSubarbol`. |
| `std::string descripcion() const override` | Devuelve "Borrar objeto: <nombre>". |

## [`Comandos/Objetos/CrearObjetoComando.h`](../../FunshiEngineGL/src/Comandos/Objetos/CrearObjetoComando.h)

### `class CrearObjetoComando`

Comando deshacible que inserta en la escena un objeto ya construido por una fábrica. Guarda el padre por id y lo resuelve en cada ejecución; al deshacer extrae el subárbol creado y lo conserva para rehacer.

| Función | Descripción |
|---|---|
| `GameObject * resolverPadre() const` | Devuelve el objeto padre buscado por id, o la raíz de la escena si no existe; `nullptr` si no hay registro. |
| `CrearObjetoComando(EditorController * ec,SceneRegistry * sr,std::unique_ptr<GameObject> o,GameObject * p=nullptr)` | Toma posesión del objeto, guarda el id del padre (0, la raíz, si no se indica) y el nombre del objeto, o el nombre de su tipo si no tiene. |
| `~CrearObjetoComando() override = default` | Destructor por defecto; libera el objeto o el subárbol que el comando conserve. |
| `void ejecutar() override` | La primera vez inserta el objeto con `EditorController::createGameObject` bajo el padre resuelto; en rehacer restaura el subárbol guardado. En ambos casos registra el id del objeto creado. |
| `void deshacer() override` | Extrae de la escena el subárbol del objeto creado, lo guarda para rehacer y deja el id creado en -1. |
| `std::string descripcion() const override` | Devuelve "Crear objeto: <nombre>". |
| `int idCreado() const` | Devuelve el id del objeto creado en la última ejecución, o -1 si todavía no se ejecutó o se deshizo. |

## [`Comandos/Objetos/DuplicarObjetoComando.h`](../../FunshiEngineGL/src/Comandos/Objetos/DuplicarObjetoComando.h)

### `class DuplicarObjetoComando`

Comando deshacible que duplica un objeto con su subárbol a través de `EditorController`, que registra los cuerpos clonados y publica los eventos. Guarda solo ids: deshacer borra las copias y rehacer vuelve a duplicar el original.

| Función | Descripción |
|---|---|
| `DuplicarObjetoComando(EditorController * ec,GameObject * obj,GameObject * padre,SceneRegistry * sr)` | Guarda el editor, el registro, el id y nombre del objeto original y el id del padre de la copia. |
| `~DuplicarObjetoComando() override = default` | Destructor por defecto. |
| `void ejecutar() override` | Duplica el original bajo el padre indicado con `EditorController::duplicarObjeto` y recorre recursivamente la copia para registrar los ids de todos los objetos creados. |
| `void deshacer() override` | Borra con `EditorController::deleteGameObject`, en orden inverso, los objetos creados que sigan existiendo y vacía la lista de ids. |
| `std::string descripcion() const override` | Devuelve "Duplicar objeto: <nombre>". |

## [`Comandos/Objetos/EstablecerTagComando.h`](../../FunshiEngineGL/src/Comandos/Objetos/EstablecerTagComando.h)

### `class EstablecerTagComando`

Comando deshacible que fija la etiqueta (tag) de un objeto y restaura la anterior al deshacer.

| Función | Descripción |
|---|---|
| `EstablecerTagComando(EditorController * ec,SceneRegistry * sr,GameObject * obj,std::string nuevaEtiqueta)` | Guarda la etiqueta nueva y, del objeto, su id, nombre y etiqueta actual. |
| `~EstablecerTagComando() override = default` | Destructor por defecto. |
| `void ejecutar() override` | Busca el objeto por id y le asigna la etiqueta nueva. |
| `void deshacer() override` | Busca el objeto por id y le restaura la etiqueta anterior. |
| `std::string descripcion() const override` | Devuelve "Etiquetar <objeto> como <etiqueta>". |

## [`Comandos/Objetos/LimpiarEscenaComando.h`](../../FunshiEngineGL/src/Comandos/Objetos/LimpiarEscenaComando.h)

### `class LimpiarEscenaComando`

Comando deshacible que vacía la escena extrayendo cada subárbol hijo directo de la raíz, excepto el que contiene la primera cámara del juego. Guarda los subárboles en orden y la posición de la cámara para restaurar la jerarquía igual al deshacer.

| Función | Descripción |
|---|---|
| `LimpiarEscenaComando(EditorController * ec,SceneRegistry * sr)` | Guarda el editor y el registro; no extrae nada todavía. |
| `~LimpiarEscenaComando() override = default` | Destructor por defecto; libera los subárboles extraídos que el comando conserve. |
| `void ejecutar() override` | Localiza el hijo directo de la raíz que contiene el primer objeto con `CameraComponent` y lo conserva, anotando su posición; extrae con `EditorController::extraerSubarbol` todos los demás hijos directos de la raíz y guarda sus subárboles en orden. |
| `void deshacer() override` | Extrae momentáneamente el subárbol conservado de la cámara y restaura bajo la raíz todos los subárboles guardados, reinsertando el de la cámara en su posición original. |
| `std::string descripcion() const override` | Devuelve el texto localizado de la acción de vaciar la escena. |

## [`Comandos/Objetos/ReparentarComando.h`](../../FunshiEngineGL/src/Comandos/Objetos/ReparentarComando.h)

### `class ReparentarComando`

Comando deshacible que cambia el padre de un objeto en la jerarquía mediante `EditorController::reparentGameObject`, guardando los ids del padre anterior y del nuevo.

| Función | Descripción |
|---|---|
| `ReparentarComando(EditorController * ec,GameObject * obj,GameObject * nuevoPadre,SceneRegistry * sr)` | Guarda el id y nombre del objeto, el id de su padre actual y el id del nuevo padre. |
| `~ReparentarComando() override = default` | Destructor por defecto. |
| `void ejecutar() override` | Busca el objeto y el nuevo padre por id y mueve el objeto bajo él con `EditorController::reparentGameObject`, que actualiza el cuerpo físico conservando la pose; no hace nada si alguno no existe. |
| `void deshacer() override` | Busca el objeto y el padre anterior por id y vuelve a colocarlo bajo ese padre; no hace nada si alguno no existe. |
| `std::string descripcion() const override` | Devuelve "Reparentar: <nombre>". |

## [`Comandos/Terreno/CapasTerrenoComando.h`](../../FunshiEngineGL/src/Comandos/Terreno/CapasTerrenoComando.h)

### `class CapasTerrenoComando`

Comando deshacible que registra en el historial el agregado o la eliminación de una capa de pintura de un `Terreno`. Guarda el `EstadoCapasTerreno` anterior y posterior; se crea con el cambio ya aplicado, por lo que su primera ejecución no hace nada.

| Función | Descripción |
|---|---|
| `CapasTerrenoComando(SceneRegistry * escena,int idObjeto,EstadoCapasTerreno antes,EstadoCapasTerreno despues,std::string descripcion)` | Guarda el registro, el id del objeto, los estados de capas anterior y posterior y la descripción, marcando el cambio como ya aplicado. |
| `void ejecutar() override` | La primera vez solo quita la marca de cambio ya aplicado; en las siguientes (rehacer) restaura en el `Terreno` el estado de capas posterior. |
| `void deshacer() override` | Restaura en el `Terreno` el estado de capas anterior. |
| `std::string descripcion() const override` | Devuelve la descripción recibida al construir el comando. |
| `Terreno * terreno() const` | Devuelve el componente `Terreno` del objeto buscado por id, o `nullptr` si el objeto o el componente no existen. |

## [`Comandos/Terreno/PincelTerrenoComando.h`](../../FunshiEngineGL/src/Comandos/Terreno/PincelTerrenoComando.h)

### `class PincelTerrenoComando`

Comando deshacible que representa un trazo completo de pincel sobre un `Terreno` como un `ParcheTerreno`. El trazo ya se aplicó al pintar: la primera ejecución no hace nada, rehacer escribe el estado posterior y deshacer el anterior.

| Función | Descripción |
|---|---|
| `PincelTerrenoComando(SceneRegistry * escena,int idObjeto,ParcheTerreno parche)` | Guarda el registro, el id del objeto y el `ParcheTerreno` del trazo, marcando el trazo como ya aplicado. |
| `void ejecutar() override` | La primera vez solo quita la marca de trazo ya aplicado; en las siguientes aplica el `ParcheTerreno` con el estado posterior al trazo. |
| `void deshacer() override` | Aplica el `ParcheTerreno` con el estado anterior al trazo. |
| `std::string descripcion() const override` | Devuelve "Pincel de terreno (<n> KB)" con el tamaño del `ParcheTerreno` en kilobytes. |
| `class:Terreno * terreno() const` | Devuelve el componente `Terreno` del objeto buscado por id, o `nullptr` si no existe. |

## [`Comandos/Terreno/ResolucionTerrenoComando.h`](../../FunshiEngineGL/src/Comandos/Terreno/ResolucionTerrenoComando.h)

### `class ResolucionTerrenoComando`

Comando deshacible que registra el cambio de la cantidad de vértices de un `Terreno`, guardando los datos completos del terreno antes y después del remuestreo. Se crea con el cambio ya aplicado, por lo que su primera ejecución no hace nada.

| Función | Descripción |
|---|---|
| `ResolucionTerrenoComando(SceneRegistry * escena,int idObjeto,Datos antes,Datos despues,std::string descripcion)` | Guarda el registro, el id del objeto, los datos de terreno anteriores y posteriores (compartidos) y la descripción, marcando el cambio como ya aplicado. |
| `void ejecutar() override` | La primera vez solo quita la marca de cambio ya aplicado; en las siguientes restaura en el `Terreno` los datos posteriores. |
| `void deshacer() override` | Restaura en el `Terreno` los datos anteriores al cambio de resolución. |
| `std::string descripcion() const override` | Devuelve la descripción recibida al construir el comando. |
| `Terreno * terreno() const` | Devuelve el componente `Terreno` del objeto buscado por id, o `nullptr` si no existe. |

## [`Comandos/Tilemap/PintarTilesComando.h`](../../FunshiEngineGL/src/Comandos/Tilemap/PintarTilesComando.h)

### `class PintarTilesComando`

Comando deshacible que representa un trazo de pintado de tiles como la lista de celdas cambiadas (`CambioTile`) de un `Tilemap`. Ejecutar reaplica los valores nuevos y deshacer devuelve cada celda a su valor anterior.

| Función | Descripción |
|---|---|
| `PintarTilesComando(SceneRegistry * escena,int idObjeto,std::vector<CambioTile> cambios)` | Guarda el registro, el id del objeto y la lista de cambios de celdas. |
| `void ejecutar() override` | Reaplica al `Tilemap` los valores nuevos de cada celda con `PincelTilemap::rehacer`. |
| `void deshacer() override` | Devuelve cada celda del `Tilemap` a su valor anterior con `PincelTilemap::deshacer`. |
| `std::string descripcion() const override` | Devuelve "Pintar tiles (<n> celdas)" con la cantidad de cambios. |
| `class:Tilemap * tilemap() const` | Devuelve el componente `Tilemap` del objeto buscado por id, o `nullptr` si no existe. |

## [`Comandos/Transform/TransformComando.h`](../../FunshiEngineGL/src/Comandos/Transform/TransformComando.h)

### `class TransformComando`

Comando deshacible que cambia posición, rotación (ángulo y eje) y escala del `Transform` de un objeto. Captura el estado anterior al construirse y recibe el nuevo con `setNuevoEstado`.

| Función | Descripción |
|---|---|
| `TransformComando(EditorController * ec,GameObject * obj,SceneRegistry * sr)` | Guarda el id y nombre del objeto y copia la traslación, la rotación y la escala actuales de su `Transform` como estado anterior. |
| `~TransformComando() override = default` | Destructor por defecto. |
| `void setNuevoEstado(float px,float py,float pz,float angle,float rx,float ry,float rz,float sx,float sy,float sz)` | Guarda la posición, el ángulo y eje de rotación y la escala nuevos, y marca el estado nuevo como disponible. |
| `void ejecutar() override` | Aplica al `Transform` del objeto la posición, rotación y escala nuevas; no hace nada si no se llamó a `setNuevoEstado` o el objeto no existe. |
| `void deshacer() override` | Restaura en el `Transform` del objeto la posición, rotación y escala anteriores. |
| `std::string descripcion() const override` | Devuelve "Transformar: <nombre>". |
