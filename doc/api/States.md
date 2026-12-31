# Referencia de API — States

**Español** · [English](States.en.md) · [Português](States.pt.md) · [Русский](States.ru.md) · [Deutsch](States.de.md) · [日本語](States.ja.md)

Estado global de la aplicación y reglas de transición entre el menú de inicio, el editor y la simulación. `ApplicationStateMachine` guarda el estado actual y `OrquestadorEstadoGUI` aplica las reglas de las teclas Escape, F5, F6 y F7 y de los botones de simulación, sin depender de ImGui ni de OpenGL.

Cada archivo de `FunshiEngineGL/src/` aparece con sus clases, structs, uniones y enums; debajo de cada tipo, una tabla con todas sus funciones miembro. Las funciones que no pertenecen a un tipo (libres, de un namespace o internas del archivo) se listan al final de cada archivo.

## [`States/ApplicationStateMachine.h`](../../FunshiEngineGL/src/States/ApplicationStateMachine.h)

### `enum ApplicationState`

Estado de la aplicación: `MainMenu` (menú de inicio), `Editing` (editor), `Debugging` (simulación editable), `Playing` (simulación en modo juego) y `Exiting` (cierre).

### `class ApplicationStateMachine`

Máquina de estados mínima de la aplicación: guarda el `ApplicationState` actual, que comienza en `MainMenu`, y permite consultarlo y cambiarlo sin validar transiciones. Las reglas de transición las aplica `OrquestadorEstadoGUI`.

| Función | Descripción |
|---|---|
| `ApplicationState getState() const` | Devuelve el estado actual. |
| `bool is(ApplicationState value) const` | Devuelve `true` si el estado actual es `value`. |
| `void transitionTo(ApplicationState value)` | Cambia el estado actual a `value` sin validar la transición. |

## [`States/OrquestadorEstadoGUI.h`](../../FunshiEngineGL/src/States/OrquestadorEstadoGUI.h)

### `class OrquestadorEstadoGUI`

Orquestador de estado de la GUI: aplica sobre una `ApplicationStateMachine` no propietaria las reglas que deciden si se muestra el menú de inicio o el editor y cómo se inicia, pausa, reinicia y detiene la simulación. Expone consultas por frame y solicitudes de consumo único (reset, ocultar y mostrar el editor) que el bucle principal lee; no depende de ImGui ni de OpenGL.

| Función | Descripción |
|---|---|
| `explicit OrquestadorEstadoGUI(ApplicationStateMachine * maquina)` | Guarda el puntero no propietario a la máquina de estados, que no debe ser nulo (se verifica con `assert`); todas las solicitudes y la pausa comienzan apagadas. |
| `void manejarTeclaEscape()` | Aplica la tecla Escape: en `Editing` vuelve a `MainMenu` y cancela la solicitud de mostrar el editor; durante la simulación y en el menú no hace nada. |
| `bool iniciarEstudio()` | Pasa de `MainMenu` a `Editing`. Devuelve `true` si hubo transición y `false` si el estado actual no era el menú de inicio. |
| `void manejarTeclaSimulacion(TeclaSimulacion tecla)` | Aplica la acción `tecla` según el estado: `Depuracion` y `Juego` desde `Editing` pasan a `Debugging` o `Playing`, quitan la pausa y solicitan ocultar el editor; `Pausa` alterna la pausa y `Reset` marca una solicitud de reinicio solo durante la simulación; `Stop` vuelve a `Editing` y solicita mostrar el editor. |
| `void alternarSimulacion()` | Detiene la simulación si está en curso o, si no, inicia la simulación en modo depuración. |
| `void iniciarJuego()` | Inicia la simulación en modo juego (`Playing`) si el estado actual es `Editing`. |
| `void solicitarReset()` | Marca una solicitud de reinicio de la escena si hay una simulación en curso. |
| `bool consumirSolicitudReset()` | Devuelve si había una solicitud de reinicio sin consumir y la limpia. |
| `bool consumirSolicitudOcultarEditor()` | Devuelve si había una solicitud sin consumir de ocultar los paneles del editor (al iniciar la simulación) y la limpia. |
| `bool consumirSolicitudMostrarEditor()` | Devuelve si había una solicitud sin consumir de mostrar la interfaz del editor (al detener la simulación) y la limpia. |
| `bool menuDebeEstarVisible() const` | Devuelve `true` si el estado actual es `MainMenu`. |
| `bool escenaDebeCorrer() const` | Devuelve `true` en cualquier estado distinto de `MainMenu`. |
| `bool cerrarMenuPendiente() const` | Devuelve siempre `false`: la transición de `iniciarEstudio` es inmediata y no deja solicitudes de cierre del menú sin aplicar. |
| `bool enSimulacion() const` | Devuelve `true` si el estado es `Debugging` o `Playing`. |
| `bool enDepuracion() const` | Devuelve `true` si el estado es `Debugging`. |
| `bool enModoJuego() const` | Devuelve `true` si el estado es `Playing`. |
| `bool simulacionPausada() const` | Devuelve si la simulación está pausada. |
| `bool dentroDelEditor() const` | Devuelve `true` si el estado es `Editing`, `Debugging` o `Playing`, es decir, cualquiera salvo el menú de inicio y el cierre. |
| `ApplicationState getEstado() const` | Devuelve el estado actual de la máquina de estados. |

### `enum OrquestadorEstadoGUI::TeclaSimulacion`

Acción de simulación solicitada: `Ninguna`, `Depuracion` (F5, simulación editable; `Play` es un alias), `Juego` (simulación sin edición), `Pausa` (F6), `Reset` (restaurar la escena al inicio de la simulación) y `Stop` (F7, volver al editor).
