# API Reference — Events

[Español](Events.md) · **English** · [Português](Events.pt.md) · [Русский](Events.ru.md) · [Deutsch](Events.de.md) · [日本語](Events.ja.md)

The engine's publish/subscribe event buses. `EventBus` broadcasts scene events (object creation, deletion, reparenting and selection, component changes) identified by runtime handles, and `EditorEventBus` broadcasts events between editor GUI windows without them knowing each other. Both deliver each event synchronously to a copy of the active subscribers and limit reentrancy to a maximum depth.

Each file of `FunshiEngineGL/src/` is listed with its classes, structs, unions and enums; under each type, a table lists all of its member functions. Functions that do not belong to a type (free, namespace-level or file-internal) are listed at the end of each file.

## [`Events/EditorEventBus.h`](../../FunshiEngineGL/src/Events/EditorEventBus.h)

### `enum EditorEventType`

Type of an `EditorEvent`: indicates what changed in the editor GUI, for example window visibility (`VentanaEstadoCambio`), appearance, active camera, language, mouse and movement sensitivity, volume, interface scale, keyboard shortcuts, moved or renamed files (`ArchivosReubicados`), configuration reset, and opening files in the text, animation or sprite editor.

### `struct EditorEvent`

Message that travels through `EditorEventBus`. Carries the `EditorEventType` and a set of payload fields (window name and visibility, language, scale, path, sensitivities, volume, camera and object handles, `Apariencia` profile, shortcut map and profiles, previous and new paths); each type uses only the fields that correspond to it and the rest keep their default value.

### `class EditorEventBus`

Publish/subscribe bus of the editor GUI for `EditorEvent`. Windows subscribe with a callback and receive a token to unsubscribe; `publish` delivers the event synchronously to the active subscribers and discards nested emissions beyond `kMaxProfundidadEmision` (16). Its owner is `GUIManager`.

| Function | Description |
|---|---|
| `EditorEventBus() = default` | Default constructor: bus without subscribers and with the next token at 1. |
| `~EditorEventBus() = default` | Default destructor. |
| `EditorEventBus(const EditorEventBus &) = delete` | Deleted copy constructor: `EditorEventBus` cannot be copied. |
| `EditorEventBus & operator =(const EditorEventBus &) = delete` | Deleted copy assignment operator: `EditorEventBus` cannot be copied. |
| `std::size_t subscribe(Callback callback)` | Registers `callback` as an active subscriber and returns a unique, increasing token to use with `unsubscribe`. |
| `void unsubscribe(std::size_t token)` | Marks the subscription of `token` as inactive and removes it from the registry; if the token does not exist it does nothing. A subscription removed during an emission does not receive the event being emitted. |
| `void publish(const EditorEvent & event)` | Delivers `event` synchronously to all active subscribers, traversing a copy of the list to tolerate subscriptions and unsubscriptions from the callbacks. If the depth of nested emissions reaches `kMaxProfundidadEmision`, discards the event. |

### `struct EditorEventBus::Entrada`

Internal record of an `EditorEventBus` subscription: the callback and an `activa` flag that is turned off on unsubscribing.

## [`Events/EditorEventBus.cpp`](../../FunshiEngineGL/src/Events/EditorEventBus.cpp)

### `struct (anonymous)::GuardProfundidadEditor`

Internal RAII guard of `EditorEventBus::publish` that increments the emission depth counter when constructed and decrements it when destroyed.

| Function | Description |
|---|---|
| `explicit GuardProfundidadEditor(int & c)` | Stores the reference to the depth counter and increments its value. |
| `~GuardProfundidadEditor()` | Decrements the referenced depth counter. |

## [`Events/EventBus.h`](../../FunshiEngineGL/src/Events/EventBus.h)

### `enum SceneEventType`

Type of a `SceneEvent`: `ObjectCreated`, `ObjectDeleted`, `ObjectReparented`, `ComponentChanged`, `SceneCleared`, `ObjectSelected` and `ComponentStructureChanged`.

### `struct SceneEvent`

Scene event published on `EventBus`. Identifies the affected object and a related object through runtime `ObjetoHandle` values, without raw pointers, and includes a copy of the object's persistent ID (`objectId`, -1 if not applicable).

### `class EventBus`

Publish/subscribe bus for scene events (`SceneEvent`). Subscribers register with a callback and receive a token to unsubscribe; `publish` delivers the event synchronously to the active subscribers and discards nested emissions beyond `kMaxProfundidadEmision` (16).

| Function | Description |
|---|---|
| `EventBus() = default` | Default constructor: bus without subscribers and with the next token at 1. |
| `~EventBus() = default` | Default destructor. |
| `EventBus(const EventBus &) = delete` | Deleted copy constructor: `EventBus` cannot be copied. |
| `EventBus & operator =(const EventBus &) = delete` | Deleted copy assignment operator: `EventBus` cannot be copied. |
| `std::size_t subscribe(Callback callback)` | Registers `callback` as an active subscriber and returns a unique, increasing token to use with `unsubscribe`. |
| `void unsubscribe(std::size_t token)` | Marks the subscription of `token` as inactive and removes it from the registry; if the token does not exist it does nothing. A subscription removed during an emission does not receive the event being emitted. |
| `void publish(const SceneEvent & event)` | Delivers `event` synchronously to all active subscribers, traversing a copy of the list to tolerate subscriptions and unsubscriptions from the callbacks. If the depth of nested emissions reaches `kMaxProfundidadEmision`, discards the event. |

### `struct EventBus::Entrada`

Internal record of an `EventBus` subscription: the callback and an `activa` flag that is turned off on unsubscribing.

## [`Events/EventBus.cpp`](../../FunshiEngineGL/src/Events/EventBus.cpp)

### `struct (anonymous)::GuardProfundidad`

Internal RAII guard of `EventBus::publish` that increments the emission depth counter when constructed and decrements it when destroyed.

| Function | Description |
|---|---|
| `explicit GuardProfundidad(int & c)` | Stores the reference to the depth counter and increments its value. |
| `~GuardProfundidad()` | Decrements the referenced depth counter. |
