# API Reference — Control

[Español](Control.md) · **English** · [Português](Control.pt.md) · [Русский](Control.ru.md) · [Deutsch](Control.de.md) · [日本語](Control.ja.md)

The editor's local control channel for external tools such as the CLI. Receives token-authenticated JSON requests over a loopback UDP socket, interprets them according to the versioned protocol and executes them on the main thread over the state orchestrator and the script input (Play, Debug, pause, frame stepping, keys, mouse, console, statistics and screenshots).

Each file of `FunshiEngineGL/src/` is listed with its classes, structs, unions and enums; under each type, a table lists all of its member functions. Functions that do not belong to a type (free, namespace-level or file-internal) are listed at the end of each file.

## [`Control/AccionesControlEditor.h`](../../FunshiEngineGL/src/Control/AccionesControlEditor.h)

### `class ControlEditor::AccionesControlEditor`

Executor of the control channel commands on the editor: state, Play, Debug, pause, resume, stop, restart, advance N frames, injection of keys and mouse into the scene's `InputScripts`, reading the diagnostics console, and statistics. Uses the `OrquestadorEstadoGUI` with the same transitions as the editor shortcuts and runs on the main thread; it is used by `PuenteControlEditor`.

| Function | Description |
|---|---|
| `explicit AccionesControlEditor(Destinos destinos)` | Stores the received dependencies and records the current time as the start of the session, used to filter the console. |
| `Resultado ejecutar(const Pedido & pedido,nlohmann::json & resultado,std::string & codigo,std::string & mensaje)` | Dispatches the request's command to the corresponding action and fills in `resultado`, or `codigo` and `mensaje` on error. Returns `Error` with `unavailable` if there is no orchestrator, `busy` if a step is in progress (except for `console`), `unknown_command` if the command does not exist, and `Diferido` for `step`. |
| `void alComenzarCuadro()` | At the start of a frame following one in which the simulation ran, releases the active short-press key or presses the next one in the queue, and releases the pending keys and mouse buttons that are not held. |
| `bool alTerminarCuadro(bool & ok,nlohmann::json & resultado,std::string & codigo,std::string & mensaje)` | Increments the frame counter, updates the simulation start timestamps and discards the injected input if not simulating. If there is an advance in progress, it decrements one frame when the simulation ran and, when it completes or the simulation stops, pauses again if appropriate, fills in the response and returns `true`; otherwise it returns `false`. |
| `bool avanceEnCurso() const` | Indicates whether there are frames left to advance from a `step` command. |
| `std::uint64_t cuadro() const` | Returns the number of frames elapsed since creation. |
| `std::string estado() const` | Returns the editor's state as text: `"menu"` without an orchestrator or with the menu visible, `"playing"` in game mode, `"debugging"` in debug mode and `"editing"` in all other cases. |
| `nlohmann::json resumenEstado() const` | Returns a JSON object with the state, whether the simulation is paused, the project, the scene, the frame number, whether a step is in progress and the names of the held keys. |
| `bool enSimulacion() const` | Indicates whether the orchestrator exists and a simulation is in progress. |
| `std::string ahora() const` | Returns the current UTC time in ISO 8601 format with milliseconds (`AAAA-MM-DDTHH:MM:SS.mmmZ`), or the one provided by `Destinos::ahoraUtc` if it is defined. Returns an empty string if the conversion to UTC fails. |
| `bool pausada() const` | Indicates whether the orchestrator exists and the simulation is paused. |
| `InputScripts * input() const` | Returns the `InputScripts` of the current scene, or `nullptr` if there is no access function or the scene does not have it. |
| `void olvidarInput()` | Empties the whole injected input state: held keys, keys and buttons to be released, queue of brief presses and active brief key. |
| `Resultado iniciar(bool juego,nlohmann::json & resultado,std::string & codigo,std::string & mensaje)` | Starts Game mode (`juego` true) or Debug mode through the orchestrator if no simulation is in progress, discarding the injected input. Returns `Error` with `not_in_editor` if the menu is visible; otherwise, the state summary with `changed`. |
| `Resultado fijarPausa(bool pausar,nlohmann::json & resultado,std::string & codigo,std::string & mensaje)` | Pauses or resumes the simulation according to `pausar`, toggling the orchestrator's pause only if the current state differs. Returns `Error` with `not_simulating` if there is no simulation; otherwise, the status summary with `changed`. |
| `Resultado detener(nlohmann::json & resultado)` | Stops the simulation if it is running, discards the injected input and returns the status summary with `changed`. |
| `Resultado reiniciar(nlohmann::json & resultado,std::string & codigo,std::string & mensaje)` | Restarts the current simulation through the orchestrator and discards the injected input. Returns `Error` with `not_simulating` if there is no simulation. |
| `Resultado avanzar(const nlohmann::json & args,std::string & codigo,std::string & mensaje)` | Schedules the advance of `frames` frames (1 by default, maximum 10000); if the simulation was paused it resumes it and flags that it must be paused again when finished. Returns `Diferido`, or `Error` with `not_simulating` or `invalid_args`. |
| `Resultado teclas(const nlohmann::json & args,nlohmann::json & resultado,std::string & codigo,std::string & mensaje)` | Injects keys into the scene's `InputScripts`: releases all of them (`releaseAll`), releases those in `release`, presses and holds those in `hold` and queues those in `tap` to press and release them on successive frames. Validates all names before applying changes and returns the state summary with `queuedTaps`, or `Error` (`not_simulating`, `unavailable`, `invalid_args`, `invalid_key`). |
| `Resultado mouse(const nlohmann::json & args,nlohmann::json & resultado,std::string & codigo,std::string & mensaje)` | Injects mouse movement and buttons into the `InputScripts`: absolute position (`x`, `y`) or the center of a Canvas widget (`widget`), relative offset (`dx`, `dy`) and button with action `press`, `release`, `click` or `hover`. Clicks are released in the following frame; returns the state summary or `Error` (`not_simulating`, `unavailable`, `invalid_args`, `widget_not_found`). |
| `Resultado consola(const nlohmann::json & args,nlohmann::json & resultado,std::string & codigo,std::string & mensaje)` | Returns up to `limit` lines (50 by default, maximum 500) of the diagnostics log in chronological order, filtered by start instant (`since`: `play`, `session` or `all`), module (`Script` by default, empty for all) and contained text. Returns `Error` with `invalid_args` if `limit` or `since` are not valid. |

### `struct ControlEditor::AccionesControlEditor::Destinos`

Set of dependencies received by `AccionesControlEditor`: pointer to the state orchestrator and functions for obtaining the scripts input, the current project and scene, the latest diagnostic events, the UTC time, moving the window cursor, emitting mouse buttons in the window, and resolving the center of a Canvas widget by name.

### `enum ControlEditor::AccionesControlEditor::Resultado`

Result of executing a request: `Listo` (immediate response), `Error` (with code and message) or `Diferido` (the response arrives when a frame advance finishes).

## [`Control/AccionesControlEditor.cpp`](../../FunshiEngineGL/src/Control/AccionesControlEditor.cpp)

### Free and internal functions

| Function | Description |
|---|---|
| `std::string enMayusculas(std::string texto)` | Returns a copy of `texto` with all its characters converted to uppercase. |
| `std::string nombreNivel(NivelDiagnostico nivel)` | Returns the English name of the diagnostic level (`"debug"`, `"info"`, `"warning"`, `"error"` or `"critical"`), or `"info"` if the value is not recognized. |
| `bool leerNombres(const nlohmann::json & args,const char * campo,std::vector<std::string> & salida)` | Fills `salida` with the key names of the `campo` argument of `args`, which can be a text or an array of texts. Returns `true` if the field is missing or null, and `false` if any element is not text. |
| `int botonDe(const nlohmann::json & valor)` | Converts a JSON value into the mouse button index: an integer from 0 to 7 or a name (`left`/`izquierdo` = 0, `right`/`derecho` = 1, `middle`/`medio` = 2, case-insensitive). Returns -1 if the value is not valid. |

## [`Control/EstadisticasControl.h`](../../FunshiEngineGL/src/Control/EstadisticasControl.h)

### Free and internal functions

| Function | Description |
|---|---|
| `nlohmann::json cuadroJson(const Rendering::EstadisticasCuadro & c)` | Converts a frame's statistics into a JSON object with English keys: draw calls, triangles, drawn objects, culls by reason, instances, static batches, impostors, clusters, shadow passes, times in milliseconds and physics counters. |
| `nlohmann::json estadisticasJson(const Rendering::Estadisticas & e)` | Builds the result of the `stats` command: graphics capabilities (GL version, GLES, compute, draw indirect, multi-draw, asynchronous readback), the last frame, the average, the number of averaged frames and the total frame count. |

## [`Control/ProtocoloControl.h`](../../FunshiEngineGL/src/Control/ProtocoloControl.h)

### `struct ControlEditor::Pedido`

Already parsed control request: identifier, command name and JSON object of arguments.

### Free and internal functions

| Function | Description |
|---|---|
| `bool interpretarPedido(const std::string & texto,const std::string & tokenEsperado,Pedido & pedido,std::string & codigo,std::string & mensaje)` | Parses the received text as a JSON request and fills `pedido`. Returns `false` with the code `invalid_request` (size exceeded, `cmd` missing or `args` is not an object), `invalid_json`, `unauthorized` (token missing or different) or `unsupported_version`; the `id` remains loaded even if it fails. |
| `std::string respuestaOk(const std::string & id,const nlohmann::json & resultado)` | Serializes a successful response with `version`, `id`, `ok` set to true and `result` (an empty object if `resultado` is null). |
| `std::string respuestaError(const std::string & id,const std::string & codigo,const std::string & mensaje)` | Serializes an error response with `version`, `id`, `ok` set to false and the `error` object with `code` and `message`. |
| `std::string generarToken()` | Generates a random 128-bit token with `std::random_device` and returns it as 32 hexadecimal characters. |
| `bool tokensIguales(const std::string & a,const std::string & b)` | Compares two tokens in constant time with respect to their content, traversing all bytes; returns `false` if the lengths differ. |

## [`Control/ProtocoloControl.cpp`](../../FunshiEngineGL/src/Control/ProtocoloControl.cpp)

### Free and internal functions

| Function | Description |
|---|---|
| `std::string idDe(const nlohmann::json & j)` | Returns the `id` field of a JSON request as text, converting integers to strings; returns an empty string if it is not an object or the field is missing or has another type. |
| `nlohmann::json base(const std::string & id)` | Creates the base JSON object of a response with `version` equal to `kVersionProtocolo` and the given `id`. |

## [`Control/PuenteControlEditor.h`](../../FunshiEngineGL/src/Control/PuenteControlEditor.h)

### `class ControlEditor::PuenteControlEditor`

Control channel bridge: opens a UDP socket on 127.0.0.1 with a system-assigned port and a random token, publishes both in a registry file, and handles the received requests each frame by delegating them to `AccionesControlEditor`. It also resolves the `screenshot` command, which saves the window as a PNG at the end of the frame; it runs on the main thread.

| Function | Description |
|---|---|
| `explicit PuenteControlEditor(AccionesControlEditor & acciones)` | Stores the reference to the actions and reserves the receive buffer with capacity for a maximum-size message. |
| `~PuenteControlEditor()` | Closes the channel through `cerrar`. |
| `PuenteControlEditor(const PuenteControlEditor &) = delete` | Deleted copy constructor: `PuenteControlEditor` cannot be copied. |
| `PuenteControlEditor & operator =(const PuenteControlEditor &) = delete` | Deleted copy assignment operator: `PuenteControlEditor` cannot be copied. |
| `bool abrir(const std::string & archivoRegistro,const std::string & versionMotor,std::string & error)` | Closes any previous channel, opens the socket on loopback, generates the token and publishes in `archivoRegistro` a JSON with tool, protocol, host, port, token, PID and `versionMotor`. Returns `false` with the reason in `error` if the path is empty or the socket or the write fails. |
| `void cerrar()` | Replies with `editor_closing` to pending captures and step, deletes the registration file if it still belongs to this process, closes the socket and clears the token. Does nothing if it is already closed. |
| `bool abierto() const` | Indicates whether the channel's socket is open. |
| `std::uint16_t puerto() const` | Returns the local UDP port assigned to the socket. |
| `const std::string & token() const` | Returns the channel's authentication token. |
| `const std::string & archivoRegistro() const` | Returns the path of the published registry file. |
| `void alComenzarCuadro()` | Notifies the start of the frame to the actions and, if the socket is open, reads up to 64 datagrams without blocking and handles each one. |
| `void alTerminarCuadro(const LectorVentana & leerVentana)` | Reads the window with `leerVentana` and saves the pending captures as PNG, responding to each request with the result or with `capture_failed`. Then it notifies the end of the frame to the actions and, if an advance in progress finished, sends its response. |
| `static bool guardarPng(const std::string & ruta,int ancho,int alto,const std::vector<unsigned char> & rgba,std::string & error)` | Encodes the RGBA8 pixels (row 0 at the bottom) as a vertically flipped PNG with miniz, creates the destination folder and writes the file to `ruta`. Returns `false` with the reason in `error` if the image is empty or the encoding or write fails. |
| `void atender(const std::string & texto,const FunshiRed::DireccionUdp & origen)` | Parses a datagram and handles it: silently ignores unauthorized requests, responds to invalid ones with an error, enqueues `screenshot` requests with an absolute path, and delegates the rest to `AccionesControlEditor`, storing the destination if the response is deferred. |
| `void enviar(const FunshiRed::DireccionUdp & destino,const std::string & texto) const` | Sends `texto` to the target if the socket is open; if it exceeds the maximum message size it sends a `response_too_large` error instead. |
| `void borrarRegistro()` | Deletes the registry file only if its token matches this process's and forgets the path. |

### `struct ControlEditor::PuenteControlEditor::Destino`

UDP address and request `id` to which a pending response is sent.

### `struct ControlEditor::PuenteControlEditor::Captura`

Pending screenshot request: response destination and absolute path of the PNG.

## [`Control/PuenteControlEditor.cpp`](../../FunshiEngineGL/src/Control/PuenteControlEditor.cpp)

### Free and internal functions

| Function | Description |
|---|---|
| `long idProceso()` | Returns the identifier of the current process (`_getpid` on Windows, `getpid` elsewhere). |
| `bool escribirRegistro(const std::string & archivo,const nlohmann::json & j,std::string & error)` | Writes `j` to `archivo` atomically: creates the folder, writes a temporary `.tmp` file with read and write permissions for the owner only and renames it over the target. Returns `false` with the reason in `error` if any step fails. |
