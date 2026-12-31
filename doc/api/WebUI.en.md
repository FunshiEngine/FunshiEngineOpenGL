# API Reference — WebUI

[Español](WebUI.md) · **English** · [Português](WebUI.pt.md) · [Русский](WebUI.ru.md) · [Deutsch](WebUI.de.md) · [日本語](WebUI.ja.md)

Subsystem of HTML interfaces embedded in the game. `WebUIRuntime` dispatches to an `IWebUIBackend` (CEF, Android WebView or null), `VistasWebUI` manages the lifecycle of the scene's views and `EstadoInterfaces` exchanges JSON state and output with the pages.

Each file of `FunshiEngineGL/src/` is listed with its classes, structs, unions and enums; under each type, a table lists all of its member functions. Functions that do not belong to a type (free, namespace-level or file-internal) are listed at the end of each file.

## [`WebUI/BackendAndroidWebView.h`](../../FunshiEngineGL/src/WebUI/BackendAndroidWebView.h)

### `class BackendAndroidWebView`

`IWebUIBackend` implementation for Android on top of the system's `android.webkit.WebView`, through a JNI bridge with the activity; the WebView is shown as a native overlay, without an OpenGL texture. Stores per view the path, the last delivered state, the output received from JavaScript and the size; it also compiles on desktop with the simulated bridge.

| Function | Description |
|---|---|
| `const char * nombre() const override` | Returns the backend's name: `android_webview`. |
| `int ejecutarSubproceso(int argc,char ** argv) override` | Returns -1: the Android WebView does not relaunch subprocesses. |
| `bool inicializar(int argc,char ** argv) override` | Marks the backend as initialized and returns `true`. |
| `void bombear() override` | Does nothing: WebView messages are processed by the Android main loop. |
| `bool cargar(VistaWebUI & vista,const std::string & rutaHtml,int ancho,int alto,std::string & error) override` | Registers a new view with an internal handle, the HTML path and the size, and leaves the `VistaWebUI` loaded. Returns `false` with the reason in `error` if the path is empty or the size is not positive. |
| `void redimensionar(VistaWebUI & vista,int ancho,int alto) override` | Updates the stored size of the view and that of the `VistaWebUI`; ignores non-positive sizes or unknown views. |
| `void actualizar(VistaWebUI & vista,float deltaTime) override` | Does nothing. |
| `void establecerEstado(VistaWebUI & vista,const std::string & jsonEstado) override` | Stores the state JSON as the last state delivered to the view. |
| `std::string leerSalida(VistaWebUI & vista) override` | Returns and clears the output received from JavaScript for the view, or an empty string if there is none or the view does not exist. |
| `std::uint64_t render(VistaWebUI & vista) override` | Returns the texture handle the view already has, without uploading anything: the WebView is drawn as a native overlay. |
| `void ratonMover(VistaWebUI & vista,int x,int y) override` | Does nothing: input is received by the native WebView. |
| `void ratonBoton(VistaWebUI & vista,BotonRatonWebUI boton,bool abajo) override` | Does nothing: input is received by the native WebView. |
| `void ratonRueda(VistaWebUI & vista,float delta) override` | Does nothing: input is received by the native WebView. |
| `void tecla(VistaWebUI & vista,int codigo,bool abajo,bool repetir) override` | Does nothing: input is received by the native WebView. |
| `void foco(VistaWebUI & vista,bool activo) override` | Does nothing. |
| `void descargar(VistaWebUI & vista) override` | Removes the view's internal state and resets it to an empty `VistaWebUI`. |
| `void apagar() override` | Removes all registered views and marks the backend as not initialized. |
| `void registrarSalidaDesdeJni(void * handleInterno,const std::string & json)` | Stores the `FunshiUI.salida` JSON received via JNI as the output of the view with that internal handle, if it exists. |

### `struct BackendAndroidWebView::EstadoVista`

Internal state of an Android WebView view: HTML path, last delivered JSON state, received JSON output and size.

## [`WebUI/BackendCef.h`](../../FunshiEngineGL/src/WebUI/BackendCef.h)

### `class BackendCefWebUI`

`IWebUIBackend` implementation on top of CEF (Chromium Embedded Framework) with offscreen browsers: each view receives its BGRA frame, which is converted to RGBA and uploaded to a texture of the graphics backend. The CEF message loop is pumped from the main thread, state and output are exchanged with `window.FunshiUI` through JavaScript, and the CEF headers are hidden behind a pimpl.

| Function | Description |
|---|---|
| `BackendCefWebUI()` | Creates the backend without internal state. |
| `int ejecutarSubproceso(int argc,char ** argv) override` | Runs `CefExecuteProcess` with the process arguments. Returns the exit code if this process is a CEF subprocess, or -1 if it is the main process. |
| `bool inicializar(int argc,char ** argv) override` | Initializes CEF once per process with off-screen rendering, external message pump, no sandbox and error-only logging. Returns `true` if it was already initialized or became initialized and `false` if `CefInitialize` failed. |
| `void bombear() override` | Processes the queued work of the CEF message loop with `CefDoMessageLoopWork` if CEF is initialized. |
| `const char * nombre() const override` | Returns the backend's name: `cef`. |
| `bool cargar(VistaWebUI & vista,const std::string & rutaHtml,int ancho,int alto,std::string & error) override` | Creates the view's internal state and client and opens an offscreen browser at 60 frames per second with the HTML's `file://` URL, leaving the view loaded without a texture. Returns `false` with the reason in `error` if CEF is not initialized, the path is empty, or the browser could not be created. |
| `void redimensionar(VistaWebUI & vista,int ancho,int alto) override` | Updates the internal size (minimum 1) and that of the view and notifies the browser that it changed size. |
| `void actualizar(VistaWebUI & vista,float deltaTime) override` | Runs on the main frame a JavaScript that writes the serialized `FunshiUI.salida` to the console with a sentinel prefix, so that the client captures it as the view's output. |
| `void establecerEstado(VistaWebUI & vista,const std::string & jsonEstado) override` | Runs `FunshiUI.actualizar(estado)` in the page with the received JSON, if the function exists; ignores empty states or views without a browser. |
| `std::string leerSalida(VistaWebUI & vista) override` | Returns the last captured output of the page, or an empty string if the view does not belong to this backend. |
| `std::uint64_t render(VistaWebUI & vista) override` | If there is a painted frame, converts it from BGRA to RGBA and creates or updates the 2D texture in the active graphics backend, updating the view's texture and ImGui descriptor. Returns the texture handle, or 0 if there is none yet. |
| `void ratonMover(VistaWebUI & vista,int x,int y) override` | Stores the mouse position and sends a motion event to the browser. |
| `void ratonBoton(VistaWebUI & vista,BotonRatonWebUI boton,bool abajo) override` | Sends to the browser the press or release of the given button at the last mouse position. |
| `void ratonRueda(VistaWebUI & vista,float delta) override` | Sends to the browser a vertical wheel scroll of about 53 pixels per unit of `delta` at the last mouse position. |
| `void tecla(VistaWebUI & vista,int codigo,bool abajo,bool repetir) override` | Translates the GLFW key and sends `KEYDOWN` (plus `CHAR` for printable characters) to the browser on press or `KEYUP` on release, without modifiers; ignores keys without a translation. |
| `void foco(VistaWebUI & vista,bool activo) override` | Gives or removes focus from the view's browser. |
| `void descargar(VistaWebUI & vista) override` | Unbinds the client, closes the browser, destroys the texture in the graphics backend, releases the internal state and resets the view. |
| `void apagar() override` | Shuts down CEF with `CefShutdown` if it was initialized. |
| `BackendCefImpl * vistaDe(const VistaWebUI & vista) const` | Returns the view's internal state if it was created by this backend (`cef`), or `nullptr` otherwise. |
| `~BackendCefWebUI()` | Releases the backend's internal state. |

## [`WebUI/BackendCef.cpp`](../../FunshiEngineGL/src/WebUI/BackendCef.cpp)

### Free and internal functions

| Function | Description |
|---|---|
| `bool teclaDeGlfw(int codigo,int & windowsKey)` | Translates a GLFW key code to CEF's `windows_key_code` (printable ASCII with uppercase letters, Enter, Tab, Backspace, Escape, Delete, arrows, Home, End, Page Up and Page Down, F1 to F12 and modifiers). Returns `false` if the key has no translation. |
| `std::string urlDeArchivo(const std::string & ruta)` | Converts the path to absolute with forward slashes and returns the corresponding `file://` URL, valid for POSIX and Windows paths. |

## [`WebUI/BackendCefDetalle.h`](../../FunshiEngineGL/src/WebUI/BackendCefDetalle.h)

### `struct BackendCefImpl`

Internal state of a CEF view: browser and client, size, path, whether it finished loading, buffers of the last BGRA frame and of its RGBA conversion with their dimensions and new-frame flags, graphics backend texture, last page output, and last mouse position.

### `class ClienteCef`

CEF client of a view that implements the offscreen render, display, load and lifespan handlers: copies each painted frame to the `BackendCefImpl`, captures the page output from the console, and records the created browser and the end of loading.

| Function | Description |
|---|---|
| `explicit ClienteCef(BackendCefImpl * dueno)` | Creates the client associated with the internal state of the view that owns it. |
| `CefRefPtr<CefRenderHandler> GetRenderHandler() override` | Returns this client as the render handler. |
| `CefRefPtr<CefDisplayHandler> GetDisplayHandler() override` | Returns this client as the display handler. |
| `CefRefPtr<CefLoadHandler> GetLoadHandler() override` | Returns this client as the load handler. |
| `CefRefPtr<CefLifeSpanHandler> GetLifeSpanHandler() override` | Returns this client as the lifespan handler. |
| `void OnAfterCreated(CefRefPtr<CefBrowser> browser) override` | Stores the newly created browser in the view state. |
| `void GetViewRect(CefRefPtr<CefBrowser>,CefRect & rect) override` | Reports to CEF the view rectangle with the stored size (minimum 1x1). |
| `bool GetScreenInfo(CefRefPtr<CefBrowser>,CefScreenInfo & info) override` | Reports to CEF a screen with a scale factor of 1 and the view size; returns `true`. |
| `void OnPaint(CefRefPtr<CefBrowser>,PaintElementType type,const RectList &,const void * buffer,int width,int height) override` | Copies the main view's BGRA buffer to the internal state's frame with its dimensions and marks it as new and painted; ignores other elements or invalid buffers. |
| `bool OnConsoleMessage(CefRefPtr<CefBrowser>,cef_log_severity_t,const CefString & message,const CefString &,int) override` | If the console message starts with the sentinel prefix, stores the rest as the view's output; returns `true` to suppress the message (or `false` if the client has no view). |
| `void OnLoadingStateChange(CefRefPtr<CefBrowser>,bool isLoading,bool,bool) override` | Marks the view as loaded when the browser stops loading. |

### `class AppCef`

Minimal CEF application, without handlers of its own, passed to `CefExecuteProcess` and `CefInitialize`.

| Function | Description |
|---|---|
| `AppCef() = default` | Default constructor. |

### Free and internal functions

| Function | Description |
|---|---|
| `std::string directorioEjecutable(char ** argv)` | Returns the absolute, normalized directory of the executable from `argv[0]`, or an empty string if it is not available or an exception occurs. |

## [`WebUI/BackendNull.h`](../../FunshiEngineGL/src/WebUI/BackendNull.h)

### `class BackendNullWebUI`

Web interface backend without a web engine, with empty operations: `cargar` leaves the view loaded but without a texture and `render` returns 0, so the view cycle works without CEF or a GPU.

| Function | Description |
|---|---|
| `const char * nombre() const override` | Returns the backend's name: `null`. |
| `int ejecutarSubproceso(int,char **) override` | Returns -1: there are no subprocesses. |
| `bool inicializar(int,char **) override` | Starts nothing and returns `true`. |
| `void bombear() override` | Does nothing. |
| `void apagar() override` | Does nothing. |
| `bool cargar(VistaWebUI & vista,const std::string & rutaHtml,int ancho,int alto,std::string & error) override` | Fills in the view with the path, the name `null`, the size and no texture or handle, marks it as loaded, clears the errors and returns `true`. |
| `void redimensionar(VistaWebUI & vista,int ancho,int alto) override` | Updates the width and height of the view. |
| `void actualizar(VistaWebUI &,float) override` | Does nothing. |
| `void establecerEstado(VistaWebUI &,const std::string &) override` | Does nothing. |
| `std::string leerSalida(VistaWebUI &) override` | Always returns an empty string. |
| `std::uint64_t render(VistaWebUI &) override` | Always returns 0 (no texture). |
| `void ratonMover(VistaWebUI &,int,int) override` | Does nothing. |
| `void ratonBoton(VistaWebUI &,BotonRatonWebUI,bool) override` | Does nothing. |
| `void ratonRueda(VistaWebUI &,float) override` | Does nothing. |
| `void tecla(VistaWebUI &,int,bool,bool) override` | Does nothing. |
| `void foco(VistaWebUI &,bool) override` | Does nothing. |
| `void descargar(VistaWebUI & vista) override` | Resets the view to an empty `VistaWebUI`. |

## [`WebUI/ColocacionInterfaz.h`](../../FunshiEngineGL/src/WebUI/ColocacionInterfaz.h)

### `struct RectInterfaz`

Rectangle in pixels where a web interface is drawn within its container: top-left corner, width and height.

| Function | Description |
|---|---|
| `bool contiene(float px,float py) const` | Returns `true` if the point is inside the rectangle, including the left and top edges and excluding the right and bottom ones. |

### Free and internal functions

| Function | Description |
|---|---|
| `void fraccionAncla(AnclaInterfaz ancla,float & fx,float & fy)` | Writes to `fx` and `fy` the anchor fractions (0 left or top, 0.5 center, 1 right or bottom) according to its column and row; an out-of-range value is treated as center. |
| `RectInterfaz calcular(AnclaInterfaz ancla,float desplazamientoX,float desplazamientoY,float anchoVista,float altoVista,float anchoContenedor,float altoContenedor)` | Returns the rectangle of a view within the container: the free space multiplied by the anchor fractions, plus the offset in pixels. |

## [`WebUI/EstadoInterfaces.h`](../../FunshiEngineGL/src/WebUI/EstadoInterfaces.h)

### `class EstadoInterfaces`

Runtime state of a scene's web interfaces. For each `InterfaceComponent` it stores the JSON tree that the engine delivers to the page (`FunshiUI.actualizar`) and the one the page returns (`FunshiUI.salida`), accessible through JSON Pointer-style paths; it is created by `GameScene` and used by the scene and `VistasWebUI`.

| Function | Description |
|---|---|
| `EstadoInterfaces()` | Creates the internal state without registered interfaces. |
| `~EstadoInterfaces()` | Default destructor; releases the state of all interfaces. |
| `EstadoInterfaces(const EstadoInterfaces &) = delete` | Deleted copy constructor: `EstadoInterfaces` cannot be copied. |
| `EstadoInterfaces & operator =(const EstadoInterfaces &) = delete` | Deleted copy assignment operator: `EstadoInterfaces` cannot be copied. |
| `bool establecerEstado(InterfaceComponent * interfaz,const std::string & json)` | Replaces the interface's state tree with the received JSON and marks it to be sent. Returns `false` if the interface is null or the text is not valid JSON. |
| `bool establecerValor(InterfaceComponent * interfaz,const std::string & ruta,const std::string & valorJson)` | Assigns the JSON literal at the normalized path of the interface state, creating intermediate objects, and marks it to be sent. Returns `false` if the interface is null, the literal is not valid or the path cannot be resolved. |
| `const std::string * estadoPendiente(const InterfaceComponent * interfaz)` | If the interface's state changed since the last send, serializes it and returns a pointer to the text, valid until the next modification; returns `nullptr` if there are no changes or the interface is not registered. |
| `void marcarEnviado(const InterfaceComponent * interfaz)` | Marks the interface state as already sent to the page. |
| `void definirSalida(InterfaceComponent * interfaz,const std::string & json)` | Replaces the interface's output tree with the received JSON; ignores null interfaces and invalid text. |
| `const char * valor(InterfaceComponent * interfaz,const std::string & ruta)` | Returns the value at the path in the interface's output serialized as JSON, valid until the next read or modification, or `nullptr` if the interface or the path does not exist. |
| `void olvidar(const InterfaceComponent * interfaz)` | Discards the interface's state and output. |
| `void vaciar()` | Discards the state and output of all interfaces. |
| `static std::string normalizarRuta(const std::string & ruta)` | Returns the path with a leading slash added if missing; an empty path stays empty (the root). |

## [`WebUI/EstadoInterfaces.cpp`](../../FunshiEngineGL/src/WebUI/EstadoInterfaces.cpp)

### `struct EstadoInterfaces::Impl`

Internal state of `EstadoInterfaces`: a map from each `InterfaceComponent` to its state and output entry.

### `struct EstadoInterfaces::Impl::Entrada`

Data of an interface: JSON state and output trees, whether there is unsent state, and the strings in which the state and the last value read are serialized.

### Free and internal functions

| Function | Description |
|---|---|
| `bool esIndice(const std::string & token)` | Returns `true` if the token is not empty and contains only digits. |
| `std::vector<std::string> separarRuta(const std::string & ruta)` | Splits a JSON Pointer-style path into tokens separated by `/`, ignoring the leading slash and keeping intermediate empty tokens; an empty path produces a single empty token. |
| `bool fijarEnRuta(json & raiz,const std::string & ruta,json valor)` | Assigns `valor` at the path within `raiz`, creating missing intermediate objects (an empty path replaces the root). Returns `false` if the path goes through a scalar or an out-of-range array index. |
| `const json * leerEnRuta(const json & raiz,const std::string & ruta)` | Returns a pointer to the JSON node at the path (the root for `""` or `/`), traversing object keys and array indices, or `nullptr` if the path does not exist. |

## [`WebUI/IWebUIBackend.h`](../../FunshiEngineGL/src/WebUI/IWebUIBackend.h)

### `enum BotonRatonWebUI`

Mouse button in engine terms, which each backend translates to that of its web engine: `Izquierdo`, `Derecho` or `Medio`.

### `class IWebUIBackend`

Interface of the embedded web engine that runs HTML, CSS and JavaScript interfaces: global subprocess, startup, message pumping and shutdown, and per view loading, size, advance, JSON state and output exchange, render to texture, input and unloading. The state of each view travels in `VistaWebUI`; it is implemented by `BackendCefWebUI`, `BackendAndroidWebView` and `BackendNullWebUI`.

| Function | Description |
|---|---|
| `virtual ~IWebUIBackend() = default` | Default virtual destructor. |
| `virtual const char * nombre() const = 0` | Returns the short and stable name of the backend (for example `null` or `cef`). |
| `virtual int ejecutarSubproceso(int argc,char ** argv) = 0` | Runs the web engine's subprocess role if the process was relaunched as such. Returns the exit code (0 or more) if it is, or -1 if the engine must continue starting up; it is called at the beginning of `main`. |
| `virtual bool inicializar(int argc,char ** argv) = 0` | Starts the global web engine, once per process and with the graphics context ready. Returns `false` if it could not start. |
| `virtual void bombear() = 0` | Processes the web engine's message loop; it is called once per frame on the main thread. |
| `virtual bool cargar(VistaWebUI & vista,const std::string & rutaHtml,int ancho,int alto,std::string & error) = 0` | Creates the view, loads the HTML and reserves the drawing area; on success it leaves the view loaded. Returns `false` with the reason in `error` if it could not. |
| `virtual void redimensionar(VistaWebUI & vista,int ancho,int alto) = 0` | Changes the view's area. |
| `virtual void actualizar(VistaWebUI & vista,float deltaTime) = 0` | Advances the view by one frame; `deltaTime` in seconds. |
| `virtual void establecerEstado(VistaWebUI & vista,const std::string & jsonEstado) = 0` | Delivers to the page the JSON state prepared by the engine (`FunshiUI.actualizar(estado)`). |
| `virtual std::string leerSalida(VistaWebUI & vista) = 0` | Returns the current output of the page (`FunshiUI.salida`) as JSON text, or an empty string if there is none. |
| `virtual std::uint64_t render(VistaWebUI & vista) = 0` | Uploads the current frame to the view's texture, updates `textura` and `handleImGui` and returns the handle (0 if there is no frame yet). |
| `virtual void ratonMover(VistaWebUI & vista,int x,int y) = 0` | Sends the mouse motion in local coordinates to the view. |
| `virtual void ratonBoton(VistaWebUI & vista,BotonRatonWebUI boton,bool abajo) = 0` | Sends to the view the press (`abajo`) or release of a mouse button. |
| `virtual void ratonRueda(VistaWebUI & vista,float delta) = 0` | Sends a mouse wheel scroll to the view. |
| `virtual void tecla(VistaWebUI & vista,int codigo,bool abajo,bool repetir) = 0` | Sends a key to the view by GLFW code, pressed or released and with an auto-repeat indication. |
| `virtual void foco(VistaWebUI & vista,bool activo) = 0` | Notifies the view that it gains or loses focus. |
| `virtual void descargar(VistaWebUI & vista) = 0` | Releases the view and its state in the backend, invalidating the `VistaWebUI`. |
| `virtual void apagar() = 0` | Shuts down the global web engine; it must be called after unloading all views. |

## [`WebUI/VistaWebUI.h`](../../FunshiEngineGL/src/WebUI/VistaWebUI.h)

### `struct VistaWebUI`

Web interface mounted by a backend, which the engine keeps and hands back to the backend on each call: HTML path, backend name, opaque handle, texture handle and descriptor for ImGui, area size, whether it is loaded, last error, and modification stamp of the HTML for hot reloading.

| Function | Description |
|---|---|
| `bool valida() const` | Returns `true` if the view finished loading. |

## [`WebUI/VistasWebUI.h`](../../FunshiEngineGL/src/WebUI/VistasWebUI.h)

### `class VistasWebUI`

Set of live web views of a scene, one per active `InterfaceComponent`. Manages their lifecycle through `WebUIRuntime`: loading, reloading when the path or the file on disk changes, resizing, per-frame advance and render, state exchange with `EstadoInterfaces`, and unloading of the interfaces that disappear.

| Function | Description |
|---|---|
| `void sincronizar(const std::vector<InterfaceComponent * > & interfaces,int anchoContenedor,int altoContenedor,float deltaTime,EstadoInterfaces * estado=nullptr)` | For each active interface it loads its view, reloads it if the HTML path or date changed, or resizes it; then it advances it, delivers the unsent state to it, stores its output in `estado` (if not null) and renders it. Finally it unloads the views of interfaces not in the list and forgets their state. |
| `const VistaWebUI * buscar(const InterfaceComponent * interfaz) const` | Returns the interface's live view, or `nullptr` if it has none. |
| `VistaWebUI * buscar(const InterfaceComponent * interfaz)` | Returns the interface's live view with write access, or `nullptr` if it has none; it does not create views. |
| `void vaciar()` | Unloads all views and clears the set. |

## [`WebUI/VistasWebUI.cpp`](../../FunshiEngineGL/src/WebUI/VistasWebUI.cpp)

### Free and internal functions

| Function | Description |
|---|---|
| `void medidasDe(const InterfaceComponent * interfaz,int anchoContenedor,int altoContenedor,int & ancho,int & alto)` | Computes the view area of an interface: the whole container if it uses automatic sizing, or the component's fixed size. |
| `SelloEscrituraWebUI selloDe(const std::string & rutaHtml)` | Returns the HTML's last modification date in nanoseconds, or `std::nullopt` if the path is empty or the file cannot be read. |
| `void sellar(VistaWebUI & vista)` | Stores in the view the current modification stamp of its HTML. |

## [`WebUI/WebUIRuntime.h`](../../FunshiEngineGL/src/WebUI/WebUIRuntime.h)

### `class WebUIRuntime`

Single static access point to the web interface subsystem: keeps the backend registry, chooses the active one and dispatches all view operations to it. If there is no real backend, or the chosen one does not start, it uses `BackendNullWebUI`.

| Function | Description |
|---|---|
| `static bool soporteBackendReal()` | Returns `true` if any backend other than the null one is registered. |
| `static const char * nombreBackendActivo()` | Returns the name of the active backend. |
| `static bool seleccionarBackend(const std::string & nombre)` | Selects the backend with that name as active. Returns `false` and keeps the current one if it is not registered. |
| `static IWebUIBackend & backendActivo()` | Returns the active backend, or the null one if the selected one is not registered. |
| `static int ejecutarSubproceso(int argc,char ** argv)` | Asks each registered backend whether this process is one of its subprocesses and returns the exit code of the first one that runs it, or -1 if none. |
| `static bool inicializar(int argc,char ** argv)` | Initializes the active backend; if it does not start and is not the null one, selects the null one and initializes it. Returns whether a backend ended up initialized. |
| `static void bombear()` | Pumps the active backend's message loop. |
| `static VistaWebUI cargar(const std::string & rutaHtml,int ancho,int alto,std::string & error)` | Creates a `VistaWebUI`, asks the active backend to load the HTML with the given size, and returns it; if it fails, the view is left unloaded and the reason in `error`. |
| `static void redimensionar(VistaWebUI & vista,int ancho,int alto)` | Forwards the view's size change to the active backend. |
| `static void actualizar(VistaWebUI & vista,float deltaTime)` | Forwards the view's advance to the active backend. |
| `static void establecerEstado(VistaWebUI & vista,const std::string & jsonEstado)` | Forwards the JSON state for the view to the active backend. |
| `static std::string leerSalida(VistaWebUI & vista)` | Returns the JSON output of the view read by the active backend. |
| `static std::uint64_t render(VistaWebUI & vista)` | Forwards the view's render to the active backend and returns the handle of its texture. |
| `static void ratonMover(VistaWebUI & vista,int x,int y)` | Forwards the mouse motion to the active backend. |
| `static void ratonBoton(VistaWebUI & vista,int boton,bool abajo)` | Converts the button index (1 right, 2 middle, any other left) into `BotonRatonWebUI` and forwards it to the active backend. |
| `static void ratonRueda(VistaWebUI & vista,float delta)` | Forwards the wheel scroll to the active backend. |
| `static void tecla(VistaWebUI & vista,int codigo,bool abajo,bool repetir)` | Forwards the key to the active backend. |
| `static void foco(VistaWebUI & vista,bool activo)` | Forwards the focus change to the active backend. |
| `static void descargar(VistaWebUI & vista)` | Forwards the view unload to the active backend. |
| `static void apagar()` | Shuts down all registered backends. |

## [`WebUI/WebUIRuntime.cpp`](../../FunshiEngineGL/src/WebUI/WebUIRuntime.cpp)

### Free and internal functions

| Function | Description |
|---|---|
| `std::map<std::string,std::unique_ptr<IWebUIBackend>> & registro()` | Returns the static registry of backends by name; on first access it inserts the `null` backend and, if built with CEF, the `cef` backend. |
| `std::string & backendSeleccionado()` | Returns a reference to the name of the active backend, initialized once with the first registered backend other than `null`, or `null` if there is no other. |
