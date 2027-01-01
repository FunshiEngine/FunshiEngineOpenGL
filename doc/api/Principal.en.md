# API Reference — Principal

[Español](Principal.md) · **English** · [Português](Principal.pt.md) · [Русский](Principal.ru.md) · [Deutsch](Principal.de.md) · [日本語](Principal.ja.md)

Files at the root of the source code: the executable's entry point and the startup, interface configuration, main loop and shutdown phases of the editor, together with the GLFW window with its OpenGL context and the global frame clock. They orchestrate the orderly creation and destruction of the window, GUI, scene, scripts and mods.

Each file of `FunshiEngineGL/src/` is listed with its classes, structs, unions and enums; under each type, a table lists all of its member functions. Functions that do not belong to a type (free, namespace-level or file-internal) are listed at the end of each file.

## [`EngineTime.h`](../../FunshiEngineGL/src/EngineTime.h)

### `struct RelojCuadros`

Per-frame clock computation from instants in seconds, separate from the system clock so it can be tested with chosen instants. It stores in `double` the instant of the last frame and the start of the FPS window, so that the delta keeps its resolution in long sessions, and provides the delta and the FPS as `float`.

| Function | Description |
|---|---|
| `void iniciar(double ahora)` | Takes `ahora` as the last frame and the start of the FPS window, and resets the frame counter and the FPS to zero. |
| `void avanzar(double ahora)` | Advances one frame: the delta is `ahora` minus the last frame and, when the FPS window lasts at least one second, it recomputes the FPS as frames divided by its duration and restarts it. |
| `double restante(int fpsObjetivo,double ahora) const` | Returns the seconds left at `ahora` to complete a frame lasting `1/fpsObjetivo` counted from the last frame; it is negative if it has already passed. |

### `class Time`

Global engine clock with static state: measures the time between frames, computes the FPS averaged per second, and limits the frame rate by sleeping the thread. It is used by the main loop of the editor and of the exported game. The state lives in a static `RelojCuadros`.

| Function | Description |
|---|---|
| `static void start()` | Initializes the clock, taking the current time as the reference for the last frame and for the FPS measurement, and resets the frame counter and the FPS to zero. |
| `static void update()` | Advances the clock one frame with the current time through `RelojCuadros::avanzar`: the delta is the time elapsed since the previous frame and, when the FPS window lasts at least one second, the FPS are recomputed as frames divided by its duration. |
| `static float getDeltaTime()` | Returns the time of the last frame in seconds, with a minimum of 0.0001 to avoid divisions by zero. |
| `static float getFPS()` | Returns the FPS computed in the last one-second window. |
| `static void limitFPS(int targetFPS)` | If `targetFPS` is positive, sleeps the current thread for the time remaining to complete the target frame duration (with half a millisecond of margin) and then calls `update`; with a non-positive `targetFPS` it does nothing. |

## [`EngineTime.cpp`](../../FunshiEngineGL/src/EngineTime.cpp)

### Free and internal functions

| Function | Description |
|---|---|
| `double tiempoActualSegundos()` | Returns the current time in seconds: on Android it measures it with `std::chrono::steady_clock` from the first call, and on other platforms it returns `glfwGetTime()`. |

## [`MainArranque.cpp`](../../FunshiEngineGL/src/MainArranque.cpp)

### Free and internal functions

| Function | Description |
|---|---|
| `static std::string redirigirSalidaALog(char * argv0)` | Redirects `stdout` and `stderr` to a file `FunshiEngineGL_<fechaUTC>.log` opened in append mode, trying in order the candidate folders of `RutasLog` (data root, executable folder and temporary folder) and creating them if missing. Writes a startup header and returns the log's path, or an empty string if it could not create it in any of them. |
| `static void registrarExcepcionNoCapturada()` | `std::terminate` handler: obtains the current exception (type, message and stack trace if it is a `RuntimeException`), records it only once as a critical event in `RegistroDiagnosticos`, flushes `std::cout` and `stdout` so the last lines of the log are not lost, prints it to `stderr` and aborts the process with `std::abort`. |

## [`MainDetalle.h`](../../FunshiEngineGL/src/MainDetalle.h)

### `struct ArgumentosEditor`

Arguments and result of the phase before creating the window: project requested on the command line, path of the opened `.fnep`, error resolving it, path of the log file, and whether the process starts as an exported game.

### `struct ContextoEditor`

Context shared between the editor phases (`configurarGUI`, `ejecutarBucle` and `cerrarEditor`): pointers to the window, the `GUIManager`, the scene, the menu, the file panels, the input, the configuration, the project manager, the current project, the loaded mods and the startup arguments, plus the FPS limit and whether the ImGui OpenGL backend was initialized.

### Free and internal functions

| Function | Description |
|---|---|
| `int prepararArranque(int argc,char * argv[],ArgumentosEditor & a)` | First startup phase: with CEF it runs the subprocess role or initializes the web engine, installs the uncaught exception handler, registers the main thread, interprets `--proyecto`, `--juego` or a `.fnep` path, detects the `JuegoExportado.json` manifest and redirects the output to the log. Returns an exit code greater than or equal to 0 if the process must end there, or -1 if startup continues. |
| `void configurarGUI(ContextoEditor & c)` | Interface setup phase: creates the ImGui context, loads the fonts and the scale, subscribes the appearance, language, scale, window, sensitivity, volume, shortcut, configuration reset and relocated file handlers to the editor event bus, initializes the ImGui GLFW and OpenGL backends, connects the scenes panel to the project manager and loads the scene of the open project. |
| `void ejecutarBucle(ContextoEditor & c)` | Main editor loop until the window closes: processes events and the local control channel, limits the FPS, applies the camera movement, reflects the orchestrator's state in the scene, updates the scene and the mods, manages the transition between the start menu and the editor, draws the panels and workspaces with ImGui, renders and presents the frame. |
| `int cerrarEditor(ContextoEditor & c)` | Shutdown phase: saves the project, unloads the scripts and shuts down the JVM, unloads the mods, waits for asynchronous saves and shuts down the thread pool, destroys input, scene and GUI in reverse order of creation, shuts down CEF, ImGui and the graphics backend, terminates GLFW and ends the process with `std::_Exit(0)`. |

## [`Ventana.h`](../../FunshiEngineGL/src/Ventana.h)

### `class Ventana`

Main engine window implemented on top of GLFW (on Android it delegates to the graphics backend). Creates the OpenGL context, manages resolution, fullscreen and vsync, and captures or restores its state; it is accessed as a single instance registered in the constructor.

| Function | Description |
|---|---|
| `Ventana()` | Constructor: registers this instance as the global `Ventana` instance. |
| `~Ventana()` | Destructor: destroys the GLFW window if it exists (outside Android) and clears the global instance if it points to this object. |
| `static Ventana & getInstance()` | Returns a reference to the global `Ventana` instance; the instance must have been created beforehand. |
| `static Ventana * getInstanceOrNull()` | Returns a pointer to the global `Ventana` instance, or `nullptr` if it does not exist. |
| `GLFWwindow * getWindow()` | Returns the pointer to the GLFW window, or `nullptr` if it has not been created yet. |
| `int getWidth() const` | Returns the current width of the window's framebuffer in pixels. |
| `int getHeight() const` | Returns the current height of the window's framebuffer in pixels. |
| `bool setResolucion(int ancho,int alto)` | Changes the resolution to `ancho` × `alto`: in fullscreen it reconfigures the primary monitor with that resolution and in windowed mode it resizes the window. Returns `false` if the resolution is smaller than 320 × 240. |
| `bool setPantallaCompleta(bool activo)` | Enables or disables fullscreen on the primary monitor: when enabling it, stores the window position and size and uses the monitor's video mode; when disabling it, restores them. Returns `true`. |
| `bool esPantallaCompleta() const` | Indicates whether the window is in full screen. |
| `bool setVsync(bool activo)` | Stores the vertical sync preference and applies it with `glfwSwapInterval` if the window exists. Returns `true`. |
| `bool esVsync() const` | Indicates whether vertical synchronization is enabled. |
| `EstadoVentana capturarEstado() const` | Returns a valid `EstadoVentana` with the resolution, the mode, the vsync and, if the window exists, whether it is maximized and its actual position and size in windowed mode. |
| `void restaurarEstado(const EstadoVentana & estado)` | Applies a valid `EstadoVentana`: restores the window position and size (or maximizes it), changes the fullscreen mode and resolution if they differ and applies vsync. Ignores invalid states. |
| `int initVentana(const std::string & titulo="FunshiEngineGL",bool cargarIconoEditor=true)` | Initializes GLFW and creates the window with an OpenGL core context, trying 4.3, then 3.3 and finally 3.3 without MSAA; activates the context, applies vsync and optionally the editor icon, loads the OpenGL functions and records the graphics capabilities. Returns 0 on success or -1 on failure; on Android it only initializes the graphics backend. |
| `void redimension(int ventanaWidthEjeX,int ventanaHeightEjeY)` | Updates the stored width and height (also the windowed-mode size if it is not in full screen) and sets the graphics backend's viewport to the full size. |

### `struct Ventana::EstadoVentana`

Serializable snapshot of the window state: resolution, position and size in windowed mode, fullscreen, maximized, vsync and a validity flag.

## [`Ventana.cpp`](../../FunshiEngineGL/src/Ventana.cpp)

### Free and internal functions

| Function | Description |
|---|---|
| `std::string directorioEjecutable()` | Returns the executable's folder with the trailing separator (via `GetModuleFileNameA` on Windows or `/proc/self/exe` on Linux), or an empty string if it cannot be determined. |
| `std::string ubicarLogoVentana()` | Searches for the engine logo file in the `Imagenes/` folders next to the executable, in parent levels and relative to the working directory. Returns the first existing path or an empty string. |
| `void aplicarIconoVentana(GLFWwindow * window)` | Loads the engine logo with stb_image and assigns it as the GLFW window icon; does nothing on macOS or if the logo is not found or cannot be decoded. |

## [`main.cpp`](../../FunshiEngineGL/src/main.cpp)

### Free and internal functions

| Function | Description |
|---|---|
| `static int EjecutarMotor(int argc,char * argv[])` | Engine entry point: runs `prepararArranque`, creates the `Ventana`, the `GUIManager`, the `GameScene`, the editor input and the project manager, loads the configuration, resolves the initial project, discovers and loads the mods, and applies the saved preferences. Then chains `configurarGUI`, `ejecutarBucle` and `cerrarEditor`; returns -1 if the window cannot be created. |
