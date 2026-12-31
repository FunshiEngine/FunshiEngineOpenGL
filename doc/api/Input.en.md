# API Reference — Input

[Español](Input.md) · **English** · [Português](Input.pt.md) · [Русский](Input.ru.md) · [Deutsch](Input.de.md) · [日本語](Input.ja.md)

Engine input: the editor's input manager on top of GLFW (shortcuts, camera navigation and orbit, cursor capture) and the GLFW-independent input module for scripts, which records keyboard, mouse, gamepad and touch controls. Includes the semantic game action map (Input Actions) with combinable bindings, presets and JSON persistence.

Each file of `FunshiEngineGL/src/` is listed with its classes, structs, unions and enums; under each type, a table lists all of its member functions. Functions that do not belong to a type (free, namespace-level or file-internal) are listed at the end of each file.

## [`Input/Acciones/MapaAccionesJuego.h`](../../FunshiEngineGL/src/Input/Acciones/MapaAccionesJuego.h)

### `enum TipoAccionJuego`

Type of value produced by a game action: `Digital` (active or inactive), `Eje1D` (value in [-1, 1]) or `Eje2D` (two-component vector).

### `enum DispositivoEntrada`

Physical source of an input binding: `Teclado`, `MouseBoton`, `MouseEje`, `GamepadBoton`, `GamepadEje` or `TactilVirtual`.

### `struct BindingEntrada`

Association between an action and a physical input: device, input code (for example `SPACE`, `MOUSE_LEFT`, `LEFT_X`), signed scale, component (0 = X, 1 = Y for 2D axes) and dead zone.

| Function | Description |
|---|---|
| `bool operator ==(const BindingEntrada & otro) const` | Compares two bindings: they are equal if device, code and component match, and scale and dead zone differ by less than 1e-4. |

### `struct AccionJuego`

Semantic game action: name, type (`TipoAccionJuego`) and list of bindings that activate it.

### `struct ValorAccionEvaluada`

Result of evaluating an action in a frame: `activa` flag and `x` and `y` values.

### `class MapaAccionesJuego`

Game action map independent of GLFW and OpenGL: stores the actions with their bindings, a base copy for resetting, predefined presets (`fps`, `platformer2d`, `topdown`), and JSON persistence per project (`InputActions.json`) and in user profiles. Evaluates each action by combining the values of its bindings from a generic input source; it is used by `InputScripts`.

| Function | Description |
|---|---|
| `const std::vector<AccionJuego> & acciones() const` | Returns the list of defined actions. |
| `bool vacio() const` | Returns `true` if there are no defined actions. |
| `void limpiar()` | Removes all current actions and the base copy. |
| `AccionJuego * buscar(const std::string & nombre)` | Returns a modifiable pointer to the action with that name, or `nullptr` if it does not exist. |
| `const AccionJuego * buscar(const std::string & nombre) const` | Returns a constant pointer to the action with that name, or `nullptr` if it does not exist. |
| `bool definirAccion(const std::string & nombre,TipoAccionJuego tipo)` | Creates the action with the given name and type, or changes the type if it already exists. Returns `false` if the name is empty. |
| `bool eliminarAccion(const std::string & nombre)` | Removes the action with that name; returns `false` if it did not exist. |
| `bool agregarBinding(const std::string & nombre,const BindingEntrada & binding)` | Adds the binding to the action, creating it as `Digital` if it does not exist; if it already has an identical binding it does not duplicate it. Returns `false` if the name or the code are empty. |
| `bool eliminarBinding(const std::string & nombre,std::size_t indice)` | Removes the binding at position `indice` of the action; returns `false` if the action does not exist or the index is out of range. |
| `bool eliminarBindingPorCodigo(const std::string & nombre,DispositivoEntrada disp,const std::string & codigo)` | Removes from the action all bindings with the given device and code; returns `false` if the action does not exist or there were none. |
| `bool reemplazarBindings(const std::string & nombre,const BindingEntrada & binding)` | Replaces all of the action's bindings with the given binding, creating the action as `Digital` if it does not exist. Returns `false` if the name or the code is empty. |
| `void fijarComoBase()` | Copies the current actions as the base configuration for `restablecer`. |
| `bool restablecer()` | Restores the actions from the base copy; returns `false` if there is no saved base. |
| `void fijarRutaArchivoBase(const std::string & ruta)` | Stores the path of the project's base actions file. |
| `const std::string & rutaArchivoBase() const` | Returns the path of the base actions file. |
| `void fijarRutaPerfil(const std::string & ruta)` | Stores the path of the user profile file. |
| `const std::string & rutaPerfil() const` | Returns the path of the user profile file. |
| `bool aplicarPreset(const std::string & preset)` | Replaces the actions with a predefined set according to `preset` (`fps`, `platformer2d`/`plataformas2d`/`2d` or `topdown`/`top_down`), with keyboard, mouse, gamepad and touch bindings, and sets it as the base. Returns `false` if the preset is not recognized. |
| `nlohmann::json aJson() const` | Serializes the actions into a JSON object with `version` and an `acciones` list that includes the name, type and bindings of each one. |
| `bool desdeJson(const nlohmann::json & j,bool actualizarBase=false)` | Loads the actions from a JSON object, skipping entries without a name or bindings without a code and using default values for missing fields; if `actualizarBase` is `true` it also updates the base. Returns `false` if the `acciones` list is missing. |
| `std::string serializarJson() const` | Returns the actions serialized as JSON text with 2-space indentation. |
| `bool deserializarJson(const std::string & texto,bool actualizarBase=false)` | Parses `texto` as JSON and loads the actions with `desdeJson`; returns `false` if the text is not valid JSON or does not have the expected format. |
| `bool cargarDesdeArchivo(const std::string & ruta,bool esBase=true)` | Reads and loads the actions from the file `ruta`; if `esBase` is `true` it sets them as the base and remembers the path. Returns `false` if the file does not open or the contents are not valid. |
| `bool guardarEnArchivo(const std::string & ruta) const` | Writes the actions as JSON to a temporary `.tmp` file next to `ruta` and renames it to the destination (or copies it if the rename fails), creating the necessary folders. Returns `false` if the path is empty or the write fails. |
| `bool guardarPerfil(const std::string & rutaOpcional="") const` | Saves the actions to `rutaOpcional`, or if it is empty to the profile path, or to that of the base file. Returns `false` if no path is available or the write fails. |
| `template<typename Fuente> ValorAccionEvaluada evaluar(const AccionJuego & accion,const Fuente & fuente) const` | Evaluates an action by querying `fuente` for the state of each binding, applies dead zones (normalizing gamepad axes) and scales, and accumulates per component. For `Digital` it returns active if any digital binding is; `Eje1D` is clamped to [-1, 1] and `Eje2D` is normalized if its magnitude exceeds 1. |

### Free and internal functions

| Function | Description |
|---|---|
| `inline std::string aMinusculas(const std::string & texto)` | Returns a copy of `texto` with all characters converted to lowercase. |
| `inline std::string aMayusculas(const std::string & texto)` | Returns a copy of `texto` with all characters converted to uppercase. |
| `inline const char * nombreTipoAccion(TipoAccionJuego tipo)` | Returns the textual name of the action type: `digital`, `eje1d` or `eje2d`. |
| `inline bool tipoAccionDesdeNombre(const std::string & texto,TipoAccionJuego & out)` | Interprets an action type name case-insensitively (accepts aliases such as `button`, `axis1d` or `2d`) and writes it into `out`. Returns `false` if the name is not recognized. |
| `inline const char * nombreDispositivoEntrada(DispositivoEntrada disp)` | Returns the textual name of the device: `teclado`, `mouse_boton`, `mouse_eje`, `gamepad_boton`, `gamepad_eje` or `tactil_virtual`. |
| `inline bool dispositivoEntradaDesdeNombre(const std::string & texto,DispositivoEntrada & out)` | Interprets a device name case-insensitively (accepts English aliases such as `keyboard`, `mouse`, `gamepad` or `touch`) and writes it to `out`. Returns `false` if it is not recognized. |

## [`Input/AtajosEditor.h`](../../FunshiEngineGL/src/Input/AtajosEditor.h)

### Free and internal functions

| Function | Description |
|---|---|
| `inline bool debeGuardar(bool campoDeTextoActivo)` | Indicates whether the editor's save shortcut should run; always returns `true`, whether or not a text field is active. |
| `inline bool cedeAlCampoDeTexto(bool campoDeTextoActivo)` | Indicates whether the undo and redo shortcuts should be yielded to the text field; returns `true` when a text field is active. |

## [`Input/EditorInput.h`](../../FunshiEngineGL/src/Input/EditorInput.h)

### `class EditorInput`

Editor input manager on top of GLFW: translates keyboard, mouse and wheel events into editor actions (configurable shortcuts, gizmo, undo, selection, simulation), keeps the state of the camera movement keys and the right-click, orbit and pan navigation, and forwards input to the scripts. Queries an `IEstadoInterfaz` to know whether the keyboard or mouse belongs to a widget; there is a single instance, to which the static callbacks redirect.

| Function | Description |
|---|---|
| `EditorInput(GameScene * escena,ApplicationStateMachine * maquina,OrquestadorEstadoGUI * orquestador,IEstadoInterfaz * estadoInterfaz=nullptr)` | Stores the scene, the state machine, the orchestrator and the optional interface, and registers the instance as the target of the static callbacks. |
| `~EditorInput()` | Clears the global instance pointer if it points to this object. |
| `void registrarCallbacks(GLFWwindow * window)` | Registers the static keyboard, cursor position, mouse button and scroll wheel callbacks on the GLFW window. Must be called before initializing the ImGui GLFW backend so that it chains them. |
| `void aplicarMovimiento(float deltaTime)` | Logs the keyboard capture state and, if in the editor outside game mode, without keyboard capture, without orbiting and with the interface hidden or the right click held, moves the viewport camera according to the active keys. Combines the directions into a normalized vector (in 2D, forward and back move along Y) and scales it by `deltaTime` and the movement sensitivity. |
| `void aplicarModoCursor(GLFWwindow * window)` | Computes whether the cursor should be hidden (scripts that lock it in game, right-click navigation, or free cursor with the interface hidden) and applies `GLFW_CURSOR_DISABLED` or `GLFW_CURSOR_NORMAL`; when the mode changes it discards the accumulated deltas. In game it also reads gamepad 1 and forwards it to the scripts. |
| `void descartarDeltaLook()` | Marks the next mouse event as initial so that it does not produce look displacement. |
| `void setAccionGuardar(std::function<void ()> accion)` | Stores the function executed with the save-project shortcut. |
| `void setEnEspacioEscena(std::function<bool ()> consulta)` | Stores the function that indicates whether the editor is in the Scene workspace; without it, this is assumed to be the case. |
| `void setModoSoloJuego(bool activo)` | Enables or disables play-only mode, in which all editor shortcuts are ignored and keys are only forwarded to scripts. |
| `bool esModoSoloJuego() const` | Returns `true` if game-only mode is active. |
| `void setMapaAtajos(const MapaAtajosEditor & mapa)` | Replaces the editor's shortcut map and releases all camera movement keys. |
| `const MapaAtajosEditor & getMapaAtajos() const` | Returns the editor shortcut map in use. |
| `void deshacer()` | Undoes the last editor command and shows in the status bar what was undone or that there was nothing to undo; does nothing in game mode. |
| `void rehacer()` | Redoes the last undone command and shows in the status bar what was redone or that there was nothing to redo; does nothing in play mode. |
| `void eliminarSeleccion()` | Deletes the selection through undoable commands: with the tilemap brush active and cells selected it erases those tiles; otherwise, removes the selected objects without their descendants (grouped in a `ComandoAgrupado` if there are several) and notifies in the status bar. Does nothing in game mode. |
| `void seleccionarAnterior()` | Selects the visible object preceding the selected one in the hierarchy tree; does nothing in play mode. |
| `void seleccionarTodo()` | Selects all visible objects in the hierarchy tree except the root; does nothing in play mode. |
| `EstadoOrbita estadoOrbita() const` | Returns an `EstadoOrbita` with the active orbit, the current radius and the minimum and maximum radii of `CameraComponent`. |
| `static void teclado_callback(GLFWwindow * window,int key,int scancode,int action,int mods)` | Static GLFW keyboard callback: forwards the event to `onKey` of the active instance, if it exists. |
| `static void mouse_callback(GLFWwindow * window,double xpos,double ypos)` | Static GLFW cursor position callback: forwards the event to `onMouse` of the active instance. |
| `static void mouse_button_callback(GLFWwindow * window,int button,int action,int mods)` | Static GLFW mouse button callback: forwards the event to `onMouseButton` of the active instance. |
| `static void scroll_callback(GLFWwindow * window,double xoffset,double yoffset)` | Static GLFW mouse wheel callback: forwards the event to `onScroll` of the active instance. |
| `void onKey(GLFWwindow * window,int key,int scancode,int action,int mods)` | Processes a key: forwards it to the scripts and, outside game-only mode, resolves according to the shortcut map Escape, free cursor, save, undo, redo, delete, select, simulation keys, axis guides, toggle interface and gizmo operation or space. It also records the camera movement keys and adjusts the orbit radius with forward and backward. |
| `void onMouseButton(GLFWwindow * window,int button,int action,int mods)` | Processes a mouse button: in game, Ctrl plus right click releases the cursor; forwards the button to the scripts if it is not over the native interface; with the left button in pan mode it starts panning or, if there was no drag, requests click selection; with the right one it starts orbit or navigation, and when released without dragging it opens the viewport's context menu. |
| `void onMouse(GLFWwindow * window,double xpos,double ypos)` | Processes the cursor movement: forwards it to the scripts in game or with the cursor captured, computes the delta relative to the previous position and, according to the state, pans the view plane, orbits the camera or updates its yaw and pitch; in 2D projects it does not rotate the camera. |
| `void onScroll(GLFWwindow * window,double xoffset,double yoffset)` | Processes the mouse wheel in the Scene space outside game mode: in 2D it applies orthographic zoom with `Zoom2D` and, during orbit, changes the radius by 1 % per step and moves the camera along the radius line. |
| `bool dentroDelEditor() const` | Returns `true` if the editor keys should act, according to the orchestrator; without an orchestrator, if the state machine is in editing. |
| `bool modoJuegoActivo() const` | Returns `true` if the orchestrator indicates that game mode is active. |
| `bool enEspacioEscena() const` | Returns the result of the Scene workspace query, or `true` if none was configured. |
| `void limpiarMovimientoCamara()` | Marks the six camera movement keys as released. |
| `void limpiarNavegacionTransitoria()` | Cancels the navigation in progress: free cursor, right click, orbit and left pan, releases the movement keys and discards the look delta. |
| `bool capturaTeclado() const` | Returns `true` if the injected interface has the keyboard; without an interface it returns `false`. |
| `bool capturaMouse() const` | Returns `true` if the injected interface has the mouse; without an interface it returns `false`. |
| `std::string motivoCaptura() const` | Returns the keyboard capture reason reported by the interface, or `sin captura` if there is no interface. |
| `void trazarCapturaDeTeclado() const` | Writes to standard output the keyboard capture state, its reason and the application state when they change; reason changes without a capture change are logged at most every 0.25 s. |

## [`Input/EditorInput.cpp`](../../FunshiEngineGL/src/Input/EditorInput.cpp)

### Free and internal functions

| Function | Description |
|---|---|
| `std::string nombreDeEstado(const ApplicationStateMachine * appState)` | Returns a readable name of the application state machine's state (`menu`, `edicion`, `depuracion`, `juego` or `salida`), or `desconocido` if the pointer is null; used in the keyboard capture traces. |

## [`Input/EditorInputDetalle.h`](../../FunshiEngineGL/src/Input/EditorInputDetalle.h)

### Free and internal functions

| Function | Description |
|---|---|
| `void trazarTeclaDescartada(const char * tecla,const std::string & motivo)` | Writes to standard output that the given key was discarded and the reason. |

## [`Input/EstadoOrbita.h`](../../FunshiEngineGL/src/Input/EstadoOrbita.h)

### `struct EstadoOrbita`

Editor camera orbit data that the input hands to the GUI: whether it is active, the current radius, and the minimum and maximum allowed radii.

## [`Input/IEstadoInterfaz.h`](../../FunshiEngineGL/src/Input/IEstadoInterfaz.h)

### `class IEstadoInterfaz`

Interface that exposes to the input modules whether the graphical interface has the keyboard or the mouse (text field being edited, modal popup or focused widget) and the reason for the capture. Allows `EditorInput` to decide without depending on the GUI library.

| Function | Description |
|---|---|
| `virtual ~IEstadoInterfaz() = default` | Default virtual destructor. |
| `virtual bool capturaTeclado() const = 0` | Pure virtual method that returns `true` if the key belongs to an interface widget and not to the editor. |
| `virtual bool capturaMouse() const = 0` | Pure virtual method that returns `true` if the click or the wheel belong to an interface widget. |
| `virtual std::string motivoCapturaTeclado() const = 0` | Pure virtual method that returns a readable reason for the keyboard capture for the log, or `sin captura` if there is none. |

## [`Input/InputScripts.h`](../../FunshiEngineGL/src/Input/InputScripts.h)

### `class InputScripts`

Input state queryable from the game scripts, with no GLFW dependency in its interface: keys, mouse buttons and their movement delta, standard gamepad with 15 buttons and 6 axes, virtual touch controls and physical touches. Detects press and release edges per frame, supports simulated actions and evaluates the semantic actions of its `MapaAccionesJuego`.

| Function | Description |
|---|---|
| `void onKey(int key,int action)` | Records a key event with a GLFW code: with `action` 1 it marks the key as held and, if it was not, the press edge and the last pressed key; with 0 it releases it and marks the release edge. Ignores negative codes. |
| `void onMouseMove(double x,double y)` | Accumulates the mouse delta relative to the previous position. The first position after initializing, or while there are frames left to ignore, is only stored as a reference. |
| `void inyectarDeltaMouse(float dx,float dy)` | Adds `dx` and `dy` to the accumulated mouse delta without going through the cursor position. |
| `void onMouseButton(int button,int action)` | Records a mouse button event (0 left, 1 right, 2 middle): updates the held state and the edges and stores the name as the last pressed key. Ignores out-of-range buttons. |
| `void actualizarGamepad(const unsigned char * botones,int numBotones,const float * ejes,int numEjes)` | Updates the gamepad state from a snapshot of up to 15 buttons and 6 axes, computing the button edges and storing the newly pressed button with the `GP_` prefix as the last key. |
| `void inyectarTactilVirtual(const std::string & id,float valor)` | Sets the value of a virtual touch control; a value of 0 removes it. If it goes from 0 to another value, records the identifier as the last pressed key. |
| `void limpiarTactilVirtual()` | Removes all virtual touch control values. |
| `void onToque(int pointerId,int accion,float x,float y)` | Records a touch pointer event (0 press, 1 move, 2 release, 3 cancel) in the list of active touches; a touch pressed and released in the same frame is kept until `avanzarFrame`. |
| `const std::vector<ToqueUI> & toquesActivos() const` | Returns the list of active physical touches. |
| `void inyectarAccionSimulada(const std::string & nombre,bool activa,float valorX=1.0f,float valorY=0.0f)` | Injects the value of a semantic action that takes priority over the bindings while it is active; if `activa` is `false` and both values are 0, removes it. |
| `void limpiarAccionesSimuladas()` | Removes all simulated actions. |
| `void descartarDeltaMouse()` | Cancels the accumulated mouse delta and makes the next position be taken only as a reference. |
| `void avanzarFrame()` | Closes the frame: stores the active state of each action to detect edges in the next one, clears the key, mouse and gamepad edges, removes released touches, and zeroes the mouse delta and the last pressed key. It must be called once per game frame. |
| `bool sostiene(const std::string & tecla) const` | Returns `true` if the key with that name is held down; `false` if the name does not exist. |
| `bool presionada(const std::string & tecla) const` | Returns `true` if the key with that name was pressed in this frame. |
| `bool soltada(const std::string & tecla) const` | Returns `true` if the key with that name was released in this frame. |
| `bool botonMouseSostiene(int boton) const` | Returns `true` if the mouse button is held; `false` if the index is out of range. |
| `bool botonMousePresionado(int boton) const` | Returns `true` if the mouse button was pressed this frame. |
| `bool botonMouseSoltado(int boton) const` | Returns `true` if the mouse button was released this frame. |
| `float deltaMouseX() const` | Returns the horizontal mouse displacement accumulated in the frame. |
| `float deltaMouseY() const` | Returns the vertical mouse displacement accumulated in the frame. |
| `bool gamepadBotonSostiene(const std::string & nombre) const` | Returns `true` if the gamepad button with that name (accepts the `GP_` prefix and aliases such as `RB`, `LB`, `L3`, `R3`) is held. |
| `float gamepadEje(const std::string & nombre) const` | Returns the value of the gamepad axis with that name (accepts the `GP_` prefix and aliases such as `LX`, `RY`, `LT`, `RT`), or 0 if it is not recognized. |
| `float tactilVirtual(const std::string & id) const` | Returns the value of the virtual touch control, or 0 if it has no value. |
| `const std::string & ultimaTeclaPresionada() const` | Returns the name of the last key, button or control pressed in the current frame, or an empty string. |
| `MapaAccionesJuego & mapaAcciones()` | Returns the project's action map for modification. |
| `const MapaAccionesJuego & mapaAcciones() const` | Returns the project's action map in read-only mode. |
| `bool accionActiva(const std::string & nombre) const` | Returns `true` if the action is active in this frame. |
| `bool accionPresionada(const std::string & nombre) const` | Returns `true` if the action became active in this frame compared with the previous one. |
| `bool accionSoltada(const std::string & nombre) const` | Returns `true` if the action stopped being active in this frame compared with the previous one. |
| `float accionValor(const std::string & nombre) const` | Returns the X value of the action (1 or 0 for digital actions, the axis value for `Eje1D`). |
| `void accionEje2D(const std::string & nombre,float & outX,float & outY) const` | Writes the components of the action's value into `outX` and `outY`. |
| `void fijarCursorBloqueado(bool bloqueado)` | Records whether scripts request capturing the cursor; when enabled it discards the accumulated delta and ignores the movement of the next 3 frames. |
| `bool cursorBloqueado() const` | Returns `true` if scripts requested capturing the cursor. |
| `static int codigoDe(const std::string & tecla)` | Returns the GLFW key code for a key name (a single digit is also accepted), or -1 if the name does not exist. |
| `static std::string nombreDe(int codigo)` | Returns the key name corresponding to a GLFW code, or an empty string if it is not in the table. |
| `void reset()` | Resets the entire transient state (keys, buttons, axes, touches, taps, simulated actions, edges, cursor and deltas), keeping the action map. |
| `ValorAccionEvaluada evaluarAccionInterna(const std::string & nombre) const` | Evaluates an action by name: if there is an active simulated action it returns its value; otherwise, looks it up in the map and evaluates it with an adapter over the current state. Returns an inactive value if the action does not exist. |
| `static int indiceMouseBoton(const std::string & codigo)` | Converts a mouse button code (`MOUSE_LEFT`, `LEFT`, `0`, `MOUSE_<n>`, etc.) into its index, or -1 if it is not valid. |
| `static int indiceGamepadBoton(const std::string & codigo)` | Converts a gamepad button name, with the `GP_` prefix and optional aliases, into its index from 0 to 14, or -1 if it is not recognized. |
| `static int indiceGamepadEje(const std::string & codigo)` | Converts a gamepad axis name, with the `GP_` prefix and optional aliases, into its index from 0 to 5, or -1 if it is not recognized. |

### `struct InputScripts::ToqueUI`

Active physical touch for the interface: pointer identifier, position, and whether it is held, was pressed this frame or was released this frame.

### `struct InputScripts::EstadoBoton`

State of a button or key: whether it is held and whether it had a press or release edge this frame.

### `struct InputScripts::AccionSimulada`

Injected value of a simulated action: whether it is active, and its X and Y components.

## [`Input/InputScripts.cpp`](../../FunshiEngineGL/src/Input/InputScripts.cpp)

### `struct InputScripts::evaluarAccionInterna::FuenteInput`

Local adapter of `evaluarAccionInterna` that exposes the state of an `InputScripts` through the source interface expected by `MapaAccionesJuego::evaluar`: keys, mouse and gamepad buttons and axes, and virtual touch controls.

| Function | Description |
|---|---|
| `bool teclaActiva(const std::string & codigo) const` | Returns whether the key with that name is held down. |
| `bool mouseBotonActivo(const std::string & codigo) const` | Returns whether the mouse button indicated by the code is held down. |
| `float mouseEjeValor(const std::string & codigo) const` | Returns the horizontal mouse delta for `MOUSE_X`, `DELTA_X` or `X`, the vertical one for `MOUSE_Y`, `DELTA_Y` or `Y`, and 0 for any other code. |
| `bool gamepadBotonActivo(const std::string & codigo) const` | Returns whether the gamepad button with that name is held. |
| `float gamepadEjeValor(const std::string & codigo) const` | Returns the value of the gamepad axis with that name. |
| `float tactilVirtualValor(const std::string & codigo) const` | Returns the value of the virtual touch control with that identifier. |

### Free and internal functions

| Function | Description |
|---|---|
| `const std::unordered_map<std::string,int> & tablaTeclas()` | Returns the static table that maps key names (letters, `SPACE`, arrows, function keys, numeric keypad, modifiers and digits `D0` to `D9`) to their GLFW key codes. |
| `const std::unordered_map<int,std::string> & tablaCodigosATecla()` | Returns the static inverse table of `tablaTeclas`, from key code to name, built the first time it is used. |
| `std::string normalizarCodigo(const std::string & codigo)` | Returns a copy of the code with all characters in uppercase. |
| `std::string nombreBotonMouse(int button)` | Returns the name of a mouse button: `MOUSE_LEFT`, `MOUSE_RIGHT`, `MOUSE_MIDDLE` or `MOUSE_<n>` for the others. |
