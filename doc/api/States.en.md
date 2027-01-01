# API Reference — States

[Español](States.md) · **English** · [Português](States.pt.md) · [Русский](States.ru.md) · [Deutsch](States.de.md) · [日本語](States.ja.md)

Global application state and transition rules between the start menu, the editor and the simulation. `ApplicationStateMachine` stores the current state and `OrquestadorEstadoGUI` applies the rules for the Escape, F5, F6 and F7 keys and the simulation buttons, without depending on ImGui or OpenGL.

Each file of `FunshiEngineGL/src/` is listed with its classes, structs, unions and enums; under each type, a table lists all of its member functions. Functions that do not belong to a type (free, namespace-level or file-internal) are listed at the end of each file.

## [`States/ApplicationStateMachine.h`](../../FunshiEngineGL/src/States/ApplicationStateMachine.h)

### `enum ApplicationState`

Application state: `MainMenu` (start menu), `Editing` (editor), `Debugging` (editable simulation), `Playing` (simulation in game mode) and `Exiting` (shutdown).

### `class ApplicationStateMachine`

Minimal application state machine: stores the current `ApplicationState`, which starts at `MainMenu`, and allows querying and changing it without validating transitions. The transition rules are applied by `OrquestadorEstadoGUI`.

| Function | Description |
|---|---|
| `ApplicationState getState() const` | Returns the current state. |
| `bool is(ApplicationState value) const` | Returns `true` if the current state is `value`. |
| `void transitionTo(ApplicationState value)` | Changes the current state to `value` without validating the transition. |

## [`States/OrquestadorEstadoGUI.h`](../../FunshiEngineGL/src/States/OrquestadorEstadoGUI.h)

### `class OrquestadorEstadoGUI`

GUI state orchestrator: applies on a non-owned `ApplicationStateMachine` the rules that decide whether the start menu or the editor is shown and how the simulation is started, paused, restarted and stopped. Exposes per-frame queries and consume-once requests (reset, hide and show the editor) that the main loop reads; it does not depend on ImGui or OpenGL.

| Function | Description |
|---|---|
| `explicit OrquestadorEstadoGUI(ApplicationStateMachine * maquina)` | Stores the non-owning pointer to the state machine, which must not be null (checked with `assert`); all requests and the pause start off. |
| `void manejarTeclaEscape()` | Applies the Escape key: in `Editing` it returns to `MainMenu` and cancels the request to show the editor; during the simulation and in the menu it does nothing. |
| `bool iniciarEstudio()` | Moves from `MainMenu` to `Editing`. Returns `true` if there was a transition and `false` if the current state was not the start menu. |
| `void manejarTeclaSimulacion(TeclaSimulacion tecla)` | Applies the action `tecla` according to the state: `Depuracion` and `Juego` from `Editing` switch to `Debugging` or `Playing`, remove the pause and request hiding the editor; `Pausa` toggles the pause and `Reset` marks a restart request only during the simulation; `Stop` returns to `Editing` and requests showing the editor. |
| `void alternarSimulacion()` | Stops the simulation if it is running or, otherwise, starts the simulation in debug mode. |
| `void iniciarJuego()` | Starts the simulation in game mode (`Playing`) if the current state is `Editing`. |
| `void solicitarReset()` | Flags a scene reset request if a simulation is running. |
| `bool consumirSolicitudReset()` | Returns whether there was an unconsumed restart request and clears it. |
| `bool consumirSolicitudOcultarEditor()` | Returns whether there was an unconsumed request to hide the editor panels (when starting the simulation) and clears it. |
| `bool consumirSolicitudMostrarEditor()` | Returns whether there was an unconsumed request to show the editor interface (when stopping the simulation) and clears it. |
| `bool menuDebeEstarVisible() const` | Returns `true` if the current state is `MainMenu`. |
| `bool escenaDebeCorrer() const` | Returns `true` in any state other than `MainMenu`. |
| `bool cerrarMenuPendiente() const` | Always returns `false`: the `iniciarEstudio` transition is immediate and leaves no pending menu close requests. |
| `bool enSimulacion() const` | Returns `true` if the state is `Debugging` or `Playing`. |
| `bool enDepuracion() const` | Returns `true` if the state is `Debugging`. |
| `bool enModoJuego() const` | Returns `true` if the state is `Playing`. |
| `bool simulacionPausada() const` | Returns whether the simulation is paused. |
| `bool dentroDelEditor() const` | Returns `true` if the state is `Editing`, `Debugging` or `Playing`, that is, any state except the start menu and shutdown. |
| `ApplicationState getEstado() const` | Returns the current state of the state machine. |

### `enum OrquestadorEstadoGUI::TeclaSimulacion`

Requested simulation action: `Ninguna`, `Depuracion` (F5, editable simulation; `Play` is an alias), `Juego` (simulation without editing), `Pausa` (F6), `Reset` (restore the scene to the start of the simulation) and `Stop` (F7, return to the editor).
