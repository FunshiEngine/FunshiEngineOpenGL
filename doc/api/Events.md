# Referencia de API — Events

**Español** · [English](Events.en.md) · [Português](Events.pt.md) · [Русский](Events.ru.md) · [Deutsch](Events.de.md) · [日本語](Events.ja.md)

Buses de eventos publicación/suscripción del motor. `EventBus` difunde eventos de escena (creación, borrado, reparentado y selección de objetos, cambios de componentes) identificados por handles de runtime, y `EditorEventBus` difunde eventos entre ventanas de la GUI del editor sin que se conozcan entre sí. Ambos entregan cada evento de forma síncrona a una copia de los suscriptores activos y limitan la reentrada a una profundidad máxima.

Cada archivo de `FunshiEngineGL/src/` aparece con sus clases, structs, uniones y enums; debajo de cada tipo, una tabla con todas sus funciones miembro. Las funciones que no pertenecen a un tipo (libres, de un namespace o internas del archivo) se listan al final de cada archivo.

## [`Events/EditorEventBus.h`](../../FunshiEngineGL/src/Events/EditorEventBus.h)

### `enum EditorEventType`

Tipo de un `EditorEvent`: indica qué cambió en la GUI del editor, por ejemplo visibilidad de ventanas (`VentanaEstadoCambio`), apariencia, cámara activa, idioma, sensibilidad del mouse y de movimiento, volumen, escala de interfaz, atajos de teclado, archivos movidos o renombrados (`ArchivosReubicados`), restablecimiento de configuración y apertura de archivos en el editor de texto, de animaciones o de sprites.

### `struct EditorEvent`

Mensaje que circula por `EditorEventBus`. Lleva el `EditorEventType` y un conjunto de campos de carga útil (nombre y visibilidad de ventana, idioma, escala, ruta, sensibilidades, volumen, handles de cámara y objeto, perfil de `Apariencia`, mapa y perfiles de atajos, rutas anterior y nueva); cada tipo usa solo los campos que le corresponden y el resto queda con su valor por defecto.

### `class EditorEventBus`

Bus publicación/suscripción de la GUI del editor para `EditorEvent`. Las ventanas se suscriben con un callback y reciben un token para darse de baja; `publish` entrega el evento de forma síncrona a los suscriptores activos y descarta emisiones anidadas más allá de `kMaxProfundidadEmision` (16). Su dueño es `GUIManager`.

| Función | Descripción |
|---|---|
| `EditorEventBus() = default` | Constructor por defecto: bus sin suscriptores y con el siguiente token en 1. |
| `~EditorEventBus() = default` | Destructor por defecto. |
| `EditorEventBus(const EditorEventBus &) = delete` | Constructor de copia eliminado: `EditorEventBus` no se puede copiar. |
| `EditorEventBus & operator =(const EditorEventBus &) = delete` | Operador de asignación por copia eliminado: `EditorEventBus` no se puede copiar. |
| `std::size_t subscribe(Callback callback)` | Registra `callback` como suscriptor activo y devuelve un token único y creciente para usar con `unsubscribe`. |
| `void unsubscribe(std::size_t token)` | Marca como inactiva la suscripción del `token` y la quita del registro; si el token no existe no hace nada. Una suscripción dada de baja durante una emisión no recibe el evento que se está emitiendo. |
| `void publish(const EditorEvent & event)` | Entrega `event` de forma síncrona a todos los suscriptores activos, recorriendo una copia de la lista para tolerar altas y bajas desde los callbacks. Si la profundidad de emisiones anidadas alcanza `kMaxProfundidadEmision`, descarta el evento. |

### `struct EditorEventBus::Entrada`

Registro interno de una suscripción de `EditorEventBus`: el callback y una bandera `activa` que se apaga al darse de baja.

## [`Events/EditorEventBus.cpp`](../../FunshiEngineGL/src/Events/EditorEventBus.cpp)

### `struct (anónimo)::GuardProfundidadEditor`

Guarda RAII interna de `EditorEventBus::publish` que incrementa el contador de profundidad de emisión al construirse y lo decrementa al destruirse.

| Función | Descripción |
|---|---|
| `explicit GuardProfundidadEditor(int & c)` | Guarda la referencia al contador de profundidad e incrementa su valor. |
| `~GuardProfundidadEditor()` | Decrementa el contador de profundidad referenciado. |

## [`Events/EventBus.h`](../../FunshiEngineGL/src/Events/EventBus.h)

### `enum SceneEventType`

Tipo de un `SceneEvent`: `ObjectCreated`, `ObjectDeleted`, `ObjectReparented`, `ComponentChanged`, `SceneCleared`, `ObjectSelected` y `ComponentStructureChanged`.

### `struct SceneEvent`

Evento de escena publicado en `EventBus`. Identifica el objeto afectado y un objeto relacionado mediante `ObjetoHandle` de runtime, sin punteros crudos, e incluye una copia del ID persistente del objeto (`objectId`, -1 si no aplica).

### `class EventBus`

Bus publicación/suscripción de eventos de escena (`SceneEvent`). Los suscriptores se registran con un callback y reciben un token para darse de baja; `publish` entrega el evento de forma síncrona a los suscriptores activos y descarta emisiones anidadas más allá de `kMaxProfundidadEmision` (16).

| Función | Descripción |
|---|---|
| `EventBus() = default` | Constructor por defecto: bus sin suscriptores y con el siguiente token en 1. |
| `~EventBus() = default` | Destructor por defecto. |
| `EventBus(const EventBus &) = delete` | Constructor de copia eliminado: `EventBus` no se puede copiar. |
| `EventBus & operator =(const EventBus &) = delete` | Operador de asignación por copia eliminado: `EventBus` no se puede copiar. |
| `std::size_t subscribe(Callback callback)` | Registra `callback` como suscriptor activo y devuelve un token único y creciente para usar con `unsubscribe`. |
| `void unsubscribe(std::size_t token)` | Marca como inactiva la suscripción del `token` y la quita del registro; si el token no existe no hace nada. Una suscripción dada de baja durante una emisión no recibe el evento que se está emitiendo. |
| `void publish(const SceneEvent & event)` | Entrega `event` de forma síncrona a todos los suscriptores activos, recorriendo una copia de la lista para tolerar altas y bajas desde los callbacks. Si la profundidad de emisiones anidadas alcanza `kMaxProfundidadEmision`, descarta el evento. |

### `struct EventBus::Entrada`

Registro interno de una suscripción de `EventBus`: el callback y una bandera `activa` que se apaga al darse de baja.

## [`Events/EventBus.cpp`](../../FunshiEngineGL/src/Events/EventBus.cpp)

### `struct (anónimo)::GuardProfundidad`

Guarda RAII interna de `EventBus::publish` que incrementa el contador de profundidad de emisión al construirse y lo decrementa al destruirse.

| Función | Descripción |
|---|---|
| `explicit GuardProfundidad(int & c)` | Guarda la referencia al contador de profundidad e incrementa su valor. |
| `~GuardProfundidad()` | Decrementa el contador de profundidad referenciado. |
