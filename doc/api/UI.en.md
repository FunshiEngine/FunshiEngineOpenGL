# API Reference — UI

[Español](UI.md) · **English** · [Português](UI.pt.md) · [Русский](UI.ru.md) · [Deutsch](UI.de.md) · [日本語](UI.ja.md)

Native game interface (HUD) in pure logic, without graphics dependencies: widget types, canvas with anchor-based layout, layout and editing of Canvas elements, and an interaction system with multiple pointers. Also includes the runtime that builds canvases from interfaces written in Kotlin.

Each file of `FunshiEngineGL/src/` is listed with its classes, structs, unions and enums; under each type, a table lists all of its member functions. Functions that do not belong to a type (free, namespace-level or file-internal) are listed at the end of each file.

## [`UI/EdicionRectUI.h`](../../FunshiEngineGL/src/UI/EdicionRectUI.h)

### `struct MarcoPantallaUI`

Frame where a game screen is shown inside an editor view: top-left corner (`x`, `y`) and scale from screen pixels to view pixels.

### `struct LadosAsaUI`

Edges that a resize handle drags on each axis: -1 the start edge (left or top), 1 the end edge, and 0 none.

### Free and internal functions

| Function | Description |
|---|---|
| `MarcoPantallaUI encuadrarPantalla(const RectUI & vista,float anchoPantalla,float altoPantalla,float margen)` | Returns the largest frame that shows a screen of `anchoPantalla` by `altoPantalla` within the view, preserving the aspect ratio, centered and with `margen` pixels around it; with non-positive dimensions it returns the view's corner with scale 1. |
| `GeometriaUI moverRectUI(const GeometriaUI & inicial,float dx,float dy,float escala)` | Returns the initial geometry with the position shifted by `dx`, `dy` screen pixels converted to reference pixels through the scale; ignores non-finite deltas. |
| `GeometriaUI redimensionarRectUI(const GeometriaUI & inicial,const RectUI & rectInicial,LadosAsaUI lados,float dx,float dy,float escala,float minimo=1.0f)` | Returns the geometry resulting from dragging the handle's edges by `dx`, `dy` pixels from the initial state, keeping the opposite edge still and without the side going below `minimo` pixels. |
| `GeometriaUI moverPivoteUI(const GeometriaUI & inicial,const RectUI & rectInicial,const RectUI & padre,float px,float py,float escala)` | Returns the geometry with the pivot moved to the screen point (`px`, `py`), clamped inside the rectangle, and the position adjusted so that the rectangle does not move. |

## [`UI/EdicionRectUI.cpp`](../../FunshiEngineGL/src/UI/EdicionRectUI.cpp)

### Free and internal functions

| Function | Description |
|---|---|
| `float valida(float escala)` | Returns the received scale if it is finite and positive, or 1 otherwise. |
| `float fraccion(float v)` | Returns the value clamped to [0, 1], or 0 if it is not finite. |
| `void redimensionarEje(float largoInicial,int lado,float delta,float escala,float minimo,float pivote,float * tamano,float * posicion)` | Applies on one axis the drag of the edge indicated by `lado` (-1 start, 1 end): adds to the size the growth in reference pixels without going below the minimum and shifts the position according to the pivot so that the opposite edge stays still; does nothing if `lado` is 0 or the delta is not finite. |
| `void pivoteEje(float inicio,float largo,float padreInicio,float padreLargo,float anclaMin,float anclaMax,float punto,float escala,float * pivote,float * posicion)` | Computes on one axis the pivot (clamped fraction of the point within the rectangle) and the position that keeps the start of the rectangle in place with that pivot and the parent's anchors; does nothing if the length is 0 or the point is not finite. |

## [`UI/EntradaUI.h`](../../FunshiEngineGL/src/UI/EntradaUI.h)

### `struct PunteroUI`

Individual pointer (mouse or finger) in screen pixels: id, position, whether it is pressed, and whether it was pressed this frame.

### `struct EntradaUI`

Pointer input of a frame consumed by `SistemaUI`: position, held left button and click edge of a single pointer, plus an optional list of simultaneous pointers; if the list is not empty, only the list is evaluated.

## [`UI/EstiloWidgetUI.h`](../../FunshiEngineGL/src/UI/EstiloWidgetUI.h)

### Free and internal functions

| Function | Description |
|---|---|
| `inline ColorUI fondoBoton(const WidgetUI & widget,bool sobre,bool pulsado)` | Returns a button's background color according to its state: dimmed to 60 % if it is not interactive, `colorPulsado` or `colorSobre` if it uses state colors, or the color lightened by 0.25 when hovered. |

## [`UI/KotlinUI/MotorInterfazKotlin.h`](../../FunshiEngineGL/src/UI/KotlinUI/MotorInterfazKotlin.h)

### Free and internal functions

| Function | Description |
|---|---|
| `bool sincronizarCapa(CapaInterfaz & capa,EstadoInterfazCompartido & estadoCompartido,float anchoPantalla,float altoPantalla)` | For a Kotlin layer, loads or reloads the instance if it does not exist or the source changed, calls `sincronizarSiSucio` with the screen size and the shared state in JSON, applies the returned widgets to the layer's native canvas and collects the state changes. Returns `false` if the layer is not Kotlin, does not load, throws an exception or the engine has no JVM support. |
| `bool despacharEvento(CapaInterfaz & capa,EstadoInterfazCompartido & estadoCompartido,const std::string & idWidget,const std::string & tipoEvento)` | Delivers the `tipoEvento` event of widget `idWidget` to the layer's Kotlin instance and collects the state changes. Returns `true` if the interface handled it, and `false` if there is no instance, the id is empty, an exception was thrown or there is no JVM support. |
| `void destruirInstancia(std::uint64_t handle)` | Releases the JNI references of the instance with that handle and removes it from the registry; does nothing with handle 0, an unknown handle or without JVM support. |
| `void limpiarTodas()` | Releases all registered Kotlin UI instances and empties the registry. |

## [`UI/KotlinUI/MotorInterfazKotlin.cpp`](../../FunshiEngineGL/src/UI/KotlinUI/MotorInterfazKotlin.cpp)

### `struct MotorInterfazKotlin::(anonymous)::InstanciaKotlinUI`

Loaded instance of a Kotlin interface in the JVM: global references to the object, its loader and its class, the ids of the `sincronizarSiSucio`, `despacharEvento` and `extraerCambiosEstadoJson` methods, and the path, modification date and class name of the source.

### Free and internal functions

| Function | Description |
|---|---|
| `bool aplicarJsonWidgetsALienzo(const std::string & jsonWidgets,LienzoUI & lienzo)` | Parses a JSON array of widgets (id, type from 0 to 3, anchor, position, size, colors, text, texture resolved against the assets, text size, visibility, alignment and line wrapping) and replaces the canvas with them. Returns `false` if the JSON is not an array or cannot be parsed. |
| `std::unordered_map<std::uint64_t,InstanciaKotlinUI> & instancias()` | Returns the static map of Kotlin UI instances indexed by handle. |
| `std::atomic<std::uint64_t> & siguienteHandle()` | Returns the static atomic counter of instance handles, which starts at 1. |
| `std::string mtimeDe(const std::string & ruta)` | Returns as text the file's last modification date, or an empty string if it cannot be read. |
| `std::string leerLog(const std::string & ruta)` | Returns the whole content of the given text file. |
| `void liberarInstanciaInterna(InstanciaKotlinUI & inst)` | Deletes the JNI global references of the instance's object, loader and class, if there is a JNI environment, and leaves it empty. |
| `bool compilarYCargarInterfaz(CapaInterfaz & capa)` | Compiles the layer's Kotlin file with `kotlinc` if its `.class` is missing or older than the source, starts the JVM, loads the class with the `Cargador`, verifies that it inherits from `InterfazKotlin`, instantiates it and registers it with a new handle (destroying the layer's previous instance). Returns `false` and leaves the reason in `errorKotlinRuntime` on any problem. |
| `void drenarCambiosEstado(JNIEnv * env,const InstanciaKotlinUI & inst,EstadoInterfazCompartido & estado)` | Calls the instance's `extraerCambiosEstadoJson` and, if it returns text, applies it to the shared state; discards Java exceptions. |

## [`UI/LayoutCanvas.h`](../../FunshiEngineGL/src/UI/LayoutCanvas.h)

### `struct GeometriaUI`

Geometry of a Canvas element relative to its parent's rectangle: minimum and maximum anchors (fractions 0 to 1), pivot, pivot position, and size in pixels of the reference resolution; with different anchors on an axis the element stretches and the size is added to the span.

### `enum ModoEscaladoUI`

How a Canvas adapts its reference resolution to the screen: `PixelesConstantes` (fixed factor) or `EscalarConPantalla` (follows the screen size).

### `struct EscaladoCanvas`

Scaling parameters of a Canvas: mode, reference resolution (1920x1080 by default), blend between following the width or the height, and fixed factor.

| Function | Description |
|---|---|
| `float factor(float anchoPantalla,float altoPantalla) const` | Returns the factor that converts reference pixels to screen pixels: the fixed factor in constant mode, or the logarithmic interpolation according to `mezcla` between the width and height ratios relative to the reference. Returns 1 on invalid values. |

### Free and internal functions

| Function | Description |
|---|---|
| `RectUI resolverRectUI(const GeometriaUI & geometria,const RectUI & padre,float escala)` | Returns the element's on-screen rectangle within `padre`, converting reference pixels with `escala` (1 if not positive or finite); width and height are never negative. |

## [`UI/LayoutCanvas.cpp`](../../FunshiEngineGL/src/UI/LayoutCanvas.cpp)

### Free and internal functions

| Function | Description |
|---|---|
| `float finito(float v,float porDefecto)` | Returns `v` if it is a finite number; if it is NaN or infinite, returns `porDefecto`. |
| `float fraccion(float v)` | Returns `v` clamped to the interval [0, 1]; non-finite values are treated as 0. |
| `void resolverEje(float padreInicio,float padreLargo,float anclaMin,float anclaMax,float pivote,float posicion,float tamano,float escala,float * inicio,float * largo)` | Computes an element's start and length on one axis: the length is the span between anchors plus the scaled size (never negative), and the start is the pivot's reference point on that span plus the scaled position minus the pivot fraction of the length. |

## [`UI/LienzoUI.h`](../../FunshiEngineGL/src/UI/LienzoUI.h)

### `class LienzoUI`

Native game interface canvas: the ordered list of `WidgetUI` (the last one is drawn on top) and the screen rectangles computed for each one. Recomputes the layout only when the screen size or the list changes, which carries a revision number.

| Function | Description |
|---|---|
| `static RectUI colocar(AnclaUI ancla,const Vec2UI & desplazamiento,const Vec2UI & tamano,float anchoPantalla,float altoPantalla)` | Returns the rectangle of a widget: the anchor point is the fraction of the screen corresponding to the anchor, the offset is added, and the widget is aligned by subtracting the same fraction of its size. |
| `std::vector<WidgetUI> & widgets()` | Returns the widget list with write access; modifications made this way do not increment the revision. |
| `const std::vector<WidgetUI> & widgets() const` | Returns the widget list in read-only mode. |
| `std::size_t agregar(WidgetUI widget)` | Appends the widget to the end of the list, increments the revision and returns its index. |
| `bool quitar(std::size_t indice)` | Removes the widget at the index and increments the revision. Returns `false` if the index does not exist. |
| `bool mover(std::size_t desde,std::size_t hasta)` | Moves the widget from `desde` to position `hasta` in the stacking order and increments the revision. Returns `false` if any index does not exist and `true` without changes if they are equal. |
| `bool actualizar(std::size_t indice,const WidgetUI & widget)` | Replaces the widget at the index and increments the revision. Returns `false` if the index does not exist. |
| `std::size_t indiceDe(const std::string & id) const` | Returns the index of the first widget with that id, or `kNoEncontrado` if the id is empty or does not exist. |
| `bool existe(const std::string & id) const` | Returns `true` if there is a widget with that id. |
| `std::string textoDe(const std::string & id) const` | Returns a copy of the text of the widget with that id, or an empty string if it does not exist. |
| `bool visibleDe(const std::string & id) const` | Returns `true` if the widget with that id exists and is visible. |
| `const std::vector<RectUI> & layout(float anchoPantalla,float altoPantalla)` | Computes with `colocar` the rectangle of each widget for the given screen and returns them in list order; reuses the previous result if neither the size nor the revision changed. |
| `const std::vector<RectUI> & rectangulos() const` | Returns the rectangles of the last computed layout, without recomputing. |
| `std::size_t revision() const` | Returns the list's revision number, which changes with every modification made by the canvas methods. |

## [`UI/LienzoUI.cpp`](../../FunshiEngineGL/src/UI/LienzoUI.cpp)

### `struct (anonymous)::AnclajeUI`

Horizontal and vertical screen fractions corresponding to an `AnclaUI`, also used as the point of the widget that is aligned with the anchor.

### Free and internal functions

| Function | Description |
|---|---|
| `AnclajeUI anclajeDe(AnclaUI ancla)` | Returns the fractions (0, 0.5 or 1 per axis) corresponding to each of the nine `AnclaUI` positions; for an unknown value it returns (0, 0). |

## [`UI/SistemaUI.h`](../../FunshiEngineGL/src/UI/SistemaUI.h)

### `class SistemaUI`

Interaction state of the widgets of a `LienzoUI` in each frame: which widget has a pointer over it, which one is pressed or received the click, and the values of sliders, checkboxes and drop-downs. Supports several simultaneous pointers, indicates which pointers it covered so the rest pass to lower layers, and does not depend on OpenGL or ImGui.

| Function | Description |
|---|---|
| `void actualizar(const LienzoUI & lienzo,const EntradaUI & entrada)` | Resets the per-widget state from the canvas values and evaluates each pointer (or the single pointer): keeps the capture of the slider being dragged, gives priority to the list of the open drop-down, and hit-tests from top to bottom, updating highlight, press, click, slider value, checkbox, and drop-down opening. The canvas must have its layout computed. |
| `bool valorCambio(const std::string & id) const` | Returns `true` if the value of the control with that id changed through interaction in this frame. |
| `float valorActual(const std::string & id,float porDefecto=0.0f) const` | Returns the current value of the control with that id, or `porDefecto` if it does not exist. |
| `bool marcadoActual(const std::string & id,bool porDefecto=false) const` | Returns whether the checkbox with that id is checked, or `porDefecto` if it does not exist. |
| `int indiceSeleccionadoActual(const std::string & id,int porDefecto=0) const` | Returns the selected index of the dropdown with that id, or `porDefecto` if it does not exist. |
| `bool desplegableAbierto(const std::string & id) const` | Returns `true` if the dropdown with that id is open. |
| `bool desplegableAbiertoIndice(std::size_t indice) const` | Returns `true` if the dropdown at the index is open; `false` if the index does not exist. |
| `int opcionSobreIndice(std::size_t indice) const` | Returns the index of the option under the pointer in the dropdown at the index, or -1 if there is none or the index does not exist. |
| `float valorDeslizadorIndice(std::size_t indice,float respaldo) const` | Returns the value of the slider at the index, or `respaldo` if the index does not exist. |
| `bool marcadoCasillaIndice(std::size_t indice,bool respaldo) const` | Returns whether the checkbox at the index is checked, or `respaldo` if the index does not exist. |
| `int seleccionDesplegableIndice(std::size_t indice,int respaldo) const` | Returns the selected index of the dropdown at the index, or `respaldo` if the index does not exist. |
| `bool estaSobre(const std::string & id) const` | Returns `true` if a pointer is over the widget with that id. |
| `bool sobreIndice(std::size_t indice) const` | Returns `true` if a pointer is over the widget at the index; `false` if the index does not exist. |
| `bool estaPulsado(const std::string & id) const` | Returns `true` if the widget with that id is being held down. |
| `bool pulsadoIndice(std::size_t indice) const` | Returns `true` if the widget at the index is held pressed; `false` if the index does not exist. |
| `bool hayAlgunPulsado() const` | Returns `true` if any widget of the canvas is being held by a pointer. |
| `bool fuePulsado(const std::string & id) const` | Returns `true` if the widget with that id received the click in the current frame. |
| `bool hayInteractivoSobre() const` | Returns `true` if any pointer is over an interactive widget. |
| `bool ratonTapado() const` | Returns `true` if any pointer is over an interactive widget or one that blocks the mouse, so that the game must not use that click. |
| `const std::string & interactivoSobre() const` | Returns the id of the first interactive widget with a pointer over it, or an empty string if there is none. |
| `std::string idPulsado() const` | Returns the id of the first widget that received the click in the current frame, or an empty string if none. |
| `std::vector<std::string> idsPulsados() const` | Returns the ids of all the widgets that received the click in the current frame. |
| `EntradaUI filtrarNoTapados(const EntradaUI & entrada) const` | Returns a copy of the input without the pointers this system covered in the last `actualizar`; with a single pointer, returns an off-screen input without a press if it was covered, or the unchanged input otherwise. |
| `void limpiarClics()` | Clears, in all widgets, the click and value change edges of the current frame. |
| `std::size_t indiceDeEstado(const std::string & id) const` | Returns the position of the widget with that id according to the ids of the last `actualizar`, or `LienzoUI::kNoEncontrado` if the id is empty or does not exist. |

### `struct SistemaUI::Estado`

Interaction state of a widget, at the same position as in the canvas list: highlight, press, click and value change in the frame, value, checked state, selected index, whether the drop-down is open, and the option under the pointer.

## [`UI/SistemaUI.cpp`](../../FunshiEngineGL/src/UI/SistemaUI.cpp)

### Free and internal functions

| Function | Description |
|---|---|
| `float cuantizarValor(float valor,float vmin,float vmax,float paso)` | Clamps the value to the range [`vmin`, `vmax`] (swapping them if inverted) and, if `paso` is positive, rounds it to the nearest multiple of the step from the minimum. |
| `float altoItemDesplegable(const RectUI & rect)` | Returns the height of each option of a drop-down: the widget height with a minimum of 24 pixels. |
| `RectUI rectOpcionDesplegable(const RectUI & rect,std::size_t idx)` | Returns the rectangle of option `idx` of a dropdown's list, stacked below the widget. |

## [`UI/TiposUI.h`](../../FunshiEngineGL/src/UI/TiposUI.h)

### `enum TipoWidgetUI`

Native HUD widget type, with a serialized numeric value: `Panel`, `Etiqueta`, `Imagen`, `Boton`, `Deslizador`, `Casilla` and `Desplegable`.

### `enum AnclaUI`

Screen point to which a widget is anchored, among nine positions (three rows by three columns, from `ArribaIzquierda` to `AbajoDerecha`), with a serialized numeric value.

### `enum AlineacionTextoUI`

Horizontal alignment of text within a widget: `Izquierda`, `Centro` or `Derecha`.

### `struct Vec2UI`

Two-component vector in pixels used by the native interface module.

### `struct ColorUI`

RGBA color with components from 0 to 1 (opaque white by default).

### `struct RectUI`

Rectangle in screen pixels defined by its top-left corner, width and height.

| Function | Description |
|---|---|
| `bool contiene(float px,float py) const` | Returns `true` if the point is inside the rectangle, edges included. |

### Free and internal functions

| Function | Description |
|---|---|
| `inline bool widgetEsInteractivo(TipoWidgetUI tipo)` | Returns `true` for the types that receive clicks or drags: `Boton`, `Deslizador`, `Casilla` and `Desplegable`. |

## [`UI/WidgetUI.h`](../../FunshiEngineGL/src/UI/WidgetUI.h)

### `struct WidgetUI`

Plain data of a HUD widget that is serialized and drawn: id for scripts, type, anchor, offset and size, colors, text and its format, texture, visibility, mouse blocking and interactivity, state colors, and the fields specific to sliders, checkboxes and drop-downs.
