# Referencia de API — UI

**Español** · [English](UI.en.md) · [Português](UI.pt.md) · [Русский](UI.ru.md) · [Deutsch](UI.de.md) · [日本語](UI.ja.md)

Interfaz de juego nativa (HUD) en lógica pura, sin dependencias gráficas: tipos de widgets, lienzo con layout por anclas, layout y edición de elementos de Canvas, y sistema de interacción con varios punteros. Incluye además el runtime que construye lienzos desde interfaces escritas en Kotlin.

Cada archivo de `FunshiEngineGL/src/` aparece con sus clases, structs, uniones y enums; debajo de cada tipo, una tabla con todas sus funciones miembro. Las funciones que no pertenecen a un tipo (libres, de un namespace o internas del archivo) se listan al final de cada archivo.

## [`UI/EdicionRectUI.h`](../../FunshiEngineGL/src/UI/EdicionRectUI.h)

### `struct MarcoPantallaUI`

Marco donde se muestra una pantalla de juego dentro de una vista del editor: esquina superior izquierda (`x`, `y`) y escala de píxeles de pantalla a píxeles de vista.

### `struct LadosAsaUI`

Bordes que arrastra un asa de redimensionado en cada eje: -1 el borde de inicio (izquierdo o superior), 1 el de fin y 0 ninguno.

### Funciones libres e internas

| Función | Descripción |
|---|---|
| `MarcoPantallaUI encuadrarPantalla(const RectUI & vista,float anchoPantalla,float altoPantalla,float margen)` | Devuelve el marco más grande que muestra una pantalla de `anchoPantalla` por `altoPantalla` dentro de la vista, conservando la proporción, centrado y con `margen` píxeles alrededor; con dimensiones no positivas devuelve la esquina de la vista con escala 1. |
| `GeometriaUI moverRectUI(const GeometriaUI & inicial,float dx,float dy,float escala)` | Devuelve la geometría inicial con la posición desplazada `dx`, `dy` píxeles de pantalla convertidos a píxeles de referencia mediante la escala; ignora deltas no finitos. |
| `GeometriaUI redimensionarRectUI(const GeometriaUI & inicial,const RectUI & rectInicial,LadosAsaUI lados,float dx,float dy,float escala,float minimo=1.0f)` | Devuelve la geometría resultante de arrastrar los bordes del asa `dx`, `dy` píxeles desde el estado inicial, manteniendo quieto el borde opuesto y sin que el lado baje de `minimo` píxeles. |
| `GeometriaUI moverPivoteUI(const GeometriaUI & inicial,const RectUI & rectInicial,const RectUI & padre,float px,float py,float escala)` | Devuelve la geometría con el pivote llevado al punto de pantalla (`px`, `py`), acotado dentro del rectángulo, y la posición ajustada para que el rectángulo no se mueva. |

## [`UI/EdicionRectUI.cpp`](../../FunshiEngineGL/src/UI/EdicionRectUI.cpp)

### Funciones libres e internas

| Función | Descripción |
|---|---|
| `float valida(float escala)` | Devuelve la escala recibida si es finita y positiva, o 1 en otro caso. |
| `float fraccion(float v)` | Devuelve el valor acotado a [0, 1], o 0 si no es finito. |
| `void redimensionarEje(float largoInicial,int lado,float delta,float escala,float minimo,float pivote,float * tamano,float * posicion)` | Aplica en un eje el arrastre del borde indicado por `lado` (-1 inicio, 1 fin): suma al tamaño el crecimiento en píxeles de referencia sin bajar del mínimo y desplaza la posición según el pivote para que el borde opuesto quede quieto; no hace nada si `lado` es 0 o el delta no es finito. |
| `void pivoteEje(float inicio,float largo,float padreInicio,float padreLargo,float anclaMin,float anclaMax,float punto,float escala,float * pivote,float * posicion)` | Calcula en un eje el pivote (fracción acotada del punto dentro del rectángulo) y la posición que mantiene el inicio del rectángulo en su lugar con ese pivote y las anclas del padre; no hace nada si el largo es 0 o el punto no es finito. |

## [`UI/EntradaUI.h`](../../FunshiEngineGL/src/UI/EntradaUI.h)

### `struct PunteroUI`

Puntero individual (ratón o dedo) en píxeles de pantalla: id, posición, si está pulsado y si se pulsó en este cuadro.

### `struct EntradaUI`

Entrada de punteros de un cuadro que consume `SistemaUI`: posición, botón izquierdo mantenido y flanco de clic de un puntero único, más una lista opcional de punteros simultáneos; si la lista no está vacía, solo se evalúa la lista.

## [`UI/EstiloWidgetUI.h`](../../FunshiEngineGL/src/UI/EstiloWidgetUI.h)

### Funciones libres e internas

| Función | Descripción |
|---|---|
| `inline ColorUI fondoBoton(const WidgetUI & widget,bool sobre,bool pulsado)` | Devuelve el color de fondo de un botón según su estado: atenuado al 60 % si no es interactivo, `colorPulsado` o `colorSobre` si usa colores de estado, o el color aclarado 0.25 cuando tiene el ratón encima. |

## [`UI/KotlinUI/MotorInterfazKotlin.h`](../../FunshiEngineGL/src/UI/KotlinUI/MotorInterfazKotlin.h)

### Funciones libres e internas

| Función | Descripción |
|---|---|
| `bool sincronizarCapa(CapaInterfaz & capa,EstadoInterfazCompartido & estadoCompartido,float anchoPantalla,float altoPantalla)` | Para una capa de tipo Kotlin, carga o recarga la instancia si no existe o cambió la fuente, llama a `sincronizarSiSucio` con el tamaño de pantalla y el estado compartido en JSON, aplica los widgets devueltos al lienzo nativo de la capa y recoge los cambios de estado. Devuelve `false` si la capa no es Kotlin, no carga, lanza una excepción o el motor no tiene soporte JVM. |
| `bool despacharEvento(CapaInterfaz & capa,EstadoInterfazCompartido & estadoCompartido,const std::string & idWidget,const std::string & tipoEvento)` | Entrega a la instancia Kotlin de la capa el evento `tipoEvento` del widget `idWidget` y recoge los cambios de estado. Devuelve `true` si la interfaz lo manejó, y `false` si no hay instancia, el id está vacío, se lanzó una excepción o no hay soporte JVM. |
| `void destruirInstancia(std::uint64_t handle)` | Libera las referencias JNI de la instancia con ese handle y la quita del registro; no hace nada con handle 0, desconocido o sin soporte JVM. |
| `void limpiarTodas()` | Libera todas las instancias Kotlin UI registradas y vacía el registro. |

## [`UI/KotlinUI/MotorInterfazKotlin.cpp`](../../FunshiEngineGL/src/UI/KotlinUI/MotorInterfazKotlin.cpp)

### `struct MotorInterfazKotlin::(anónimo)::InstanciaKotlinUI`

Instancia cargada de una interfaz Kotlin en la JVM: referencias globales al objeto, su cargador y su clase, los ids de los métodos `sincronizarSiSucio`, `despacharEvento` y `extraerCambiosEstadoJson`, y la ruta, fecha de modificación y nombre de clase de la fuente.

### Funciones libres e internas

| Función | Descripción |
|---|---|
| `bool aplicarJsonWidgetsALienzo(const std::string & jsonWidgets,LienzoUI & lienzo)` | Interpreta un array JSON de widgets (id, tipo de 0 a 3, ancla, posición, tamaño, colores, texto, textura resuelta contra los assets, tamaño de texto, visibilidad, alineación y ajuste de línea) y reemplaza el lienzo con ellos. Devuelve `false` si el JSON no es un array o no se puede interpretar. |
| `std::unordered_map<std::uint64_t,InstanciaKotlinUI> & instancias()` | Devuelve el mapa estático de instancias Kotlin UI indexadas por handle. |
| `std::atomic<std::uint64_t> & siguienteHandle()` | Devuelve el contador atómico estático de handles de instancia, que empieza en 1. |
| `std::string mtimeDe(const std::string & ruta)` | Devuelve como texto la fecha de última modificación del archivo, o cadena vacía si no se puede leer. |
| `std::string leerLog(const std::string & ruta)` | Devuelve el contenido completo del archivo de texto indicado. |
| `void liberarInstanciaInterna(InstanciaKotlinUI & inst)` | Elimina las referencias globales de JNI del objeto, el cargador y la clase de la instancia, si hay entorno JNI, y la deja vacía. |
| `bool compilarYCargarInterfaz(CapaInterfaz & capa)` | Compila con `kotlinc` el archivo Kotlin de la capa si su `.class` falta o es más antiguo que la fuente, arranca la JVM, carga la clase con el `Cargador`, verifica que herede de `InterfazKotlin`, la instancia y la registra con un handle nuevo (destruyendo la instancia previa de la capa). Devuelve `false` y deja el motivo en `errorKotlinRuntime` ante cualquier problema. |
| `void drenarCambiosEstado(JNIEnv * env,const InstanciaKotlinUI & inst,EstadoInterfazCompartido & estado)` | Llama a `extraerCambiosEstadoJson` de la instancia y, si devuelve texto, lo aplica al estado compartido; descarta las excepciones de Java. |

## [`UI/LayoutCanvas.h`](../../FunshiEngineGL/src/UI/LayoutCanvas.h)

### `struct GeometriaUI`

Geometría de un elemento de Canvas respecto al rectángulo de su padre: anclas mínima y máxima (fracciones 0 a 1), pivote, posición del pivote y tamaño en píxeles de la resolución de referencia; con anclas distintas en un eje el elemento se estira y el tamaño se suma al tramo.

### `enum ModoEscaladoUI`

Modo en que un Canvas adapta su resolución de referencia a la pantalla: `PixelesConstantes` (factor fijo) o `EscalarConPantalla` (sigue al tamaño de la pantalla).

### `struct EscaladoCanvas`

Parámetros de escalado de un Canvas: modo, resolución de referencia (1920x1080 por defecto), mezcla entre seguir el ancho o el alto y factor fijo.

| Función | Descripción |
|---|---|
| `float factor(float anchoPantalla,float altoPantalla) const` | Devuelve el factor que convierte píxeles de referencia a píxeles de pantalla: el factor fijo en modo constante, o la interpolación logarítmica según `mezcla` entre las razones de ancho y alto respecto a la referencia. Devuelve 1 ante valores no válidos. |

### Funciones libres e internas

| Función | Descripción |
|---|---|
| `RectUI resolverRectUI(const GeometriaUI & geometria,const RectUI & padre,float escala)` | Devuelve el rectángulo en pantalla del elemento dentro de `padre`, convirtiendo píxeles de referencia con `escala` (1 si no es positiva o finita); ancho y alto nunca quedan negativos. |

## [`UI/LayoutCanvas.cpp`](../../FunshiEngineGL/src/UI/LayoutCanvas.cpp)

### Funciones libres e internas

| Función | Descripción |
|---|---|
| `float finito(float v,float porDefecto)` | Devuelve `v` si es un número finito; si es NaN o infinito, devuelve `porDefecto`. |
| `float fraccion(float v)` | Devuelve `v` acotado al intervalo [0, 1]; los valores no finitos se toman como 0. |
| `void resolverEje(float padreInicio,float padreLargo,float anclaMin,float anclaMax,float pivote,float posicion,float tamano,float escala,float * inicio,float * largo)` | Calcula en un eje el inicio y el largo de un elemento: el largo es el tramo entre anclas más el tamaño escalado (nunca negativo) y el inicio es el punto de referencia del pivote sobre ese tramo más la posición escalada menos la fracción de pivote del largo. |

## [`UI/LienzoUI.h`](../../FunshiEngineGL/src/UI/LienzoUI.h)

### `class LienzoUI`

Lienzo de la interfaz de juego nativa: la lista ordenada de `WidgetUI` (el último se dibuja encima) y los rectángulos de pantalla calculados para cada uno. Recalcula el layout solo cuando cambia el tamaño de pantalla o la lista, que lleva un número de revisión.

| Función | Descripción |
|---|---|
| `static RectUI colocar(AnclaUI ancla,const Vec2UI & desplazamiento,const Vec2UI & tamano,float anchoPantalla,float altoPantalla)` | Devuelve el rectángulo de un widget: el punto de anclaje es la fracción de la pantalla correspondiente al ancla, se suma el desplazamiento y se alinea el widget restando la misma fracción de su tamaño. |
| `std::vector<WidgetUI> & widgets()` | Devuelve la lista de widgets con acceso de escritura; las modificaciones por esta vía no incrementan la revisión. |
| `const std::vector<WidgetUI> & widgets() const` | Devuelve la lista de widgets en solo lectura. |
| `std::size_t agregar(WidgetUI widget)` | Agrega el widget al final de la lista, incrementa la revisión y devuelve su índice. |
| `bool quitar(std::size_t indice)` | Quita el widget del índice e incrementa la revisión. Devuelve `false` si el índice no existe. |
| `bool mover(std::size_t desde,std::size_t hasta)` | Mueve el widget de `desde` a la posición `hasta` en el orden de apilado e incrementa la revisión. Devuelve `false` si algún índice no existe y `true` sin cambios si son iguales. |
| `bool actualizar(std::size_t indice,const WidgetUI & widget)` | Reemplaza el widget del índice e incrementa la revisión. Devuelve `false` si el índice no existe. |
| `std::size_t indiceDe(const std::string & id) const` | Devuelve el índice del primer widget con ese id, o `kNoEncontrado` si el id está vacío o no existe. |
| `bool existe(const std::string & id) const` | Devuelve `true` si hay un widget con ese id. |
| `std::string textoDe(const std::string & id) const` | Devuelve una copia del texto del widget con ese id, o cadena vacía si no existe. |
| `bool visibleDe(const std::string & id) const` | Devuelve `true` si el widget con ese id existe y está visible. |
| `const std::vector<RectUI> & layout(float anchoPantalla,float altoPantalla)` | Calcula con `colocar` el rectángulo de cada widget para la pantalla dada y los devuelve en el orden de la lista; reutiliza el resultado anterior si ni el tamaño ni la revisión cambiaron. |
| `const std::vector<RectUI> & rectangulos() const` | Devuelve los rectángulos del último layout calculado, sin recalcular. |
| `std::size_t revision() const` | Devuelve el número de revisión de la lista, que cambia con cada modificación hecha por los métodos del lienzo. |

## [`UI/LienzoUI.cpp`](../../FunshiEngineGL/src/UI/LienzoUI.cpp)

### `struct (anónimo)::AnclajeUI`

Fracciones horizontal y vertical de la pantalla que corresponden a un `AnclaUI`, usadas también como punto del widget que se alinea con el ancla.

### Funciones libres e internas

| Función | Descripción |
|---|---|
| `AnclajeUI anclajeDe(AnclaUI ancla)` | Devuelve las fracciones (0, 0.5 o 1 por eje) que corresponden a cada una de las nueve posiciones de `AnclaUI`; ante un valor desconocido devuelve (0, 0). |

## [`UI/SistemaUI.h`](../../FunshiEngineGL/src/UI/SistemaUI.h)

### `class SistemaUI`

Estado de interacción de los widgets de un `LienzoUI` en cada cuadro: qué widget tiene un puntero encima, cuál está pulsado o recibió el clic, y los valores de deslizadores, casillas y desplegables. Admite varios punteros simultáneos, indica qué punteros tapó para pasar el resto a capas inferiores y no depende de OpenGL ni de ImGui.

| Función | Descripción |
|---|---|
| `void actualizar(const LienzoUI & lienzo,const EntradaUI & entrada)` | Reinicia el estado por widget desde los valores del lienzo y evalúa cada puntero (o el puntero único): mantiene la captura del deslizador en arrastre, da prioridad a la lista del desplegable abierto y hace el hit-test de arriba hacia abajo, actualizando resalte, pulsación, clic, valor del deslizador, casilla y apertura de desplegables. El lienzo debe tener el layout calculado. |
| `bool valorCambio(const std::string & id) const` | Devuelve `true` si el valor del control con ese id cambió por interacción en este cuadro. |
| `float valorActual(const std::string & id,float porDefecto=0.0f) const` | Devuelve el valor actual del control con ese id, o `porDefecto` si no existe. |
| `bool marcadoActual(const std::string & id,bool porDefecto=false) const` | Devuelve si la casilla con ese id está marcada, o `porDefecto` si no existe. |
| `int indiceSeleccionadoActual(const std::string & id,int porDefecto=0) const` | Devuelve el índice seleccionado del desplegable con ese id, o `porDefecto` si no existe. |
| `bool desplegableAbierto(const std::string & id) const` | Devuelve `true` si el desplegable con ese id está abierto. |
| `bool desplegableAbiertoIndice(std::size_t indice) const` | Devuelve `true` si el desplegable del índice está abierto; `false` si el índice no existe. |
| `int opcionSobreIndice(std::size_t indice) const` | Devuelve el índice de la opción con el puntero encima en el desplegable del índice, o -1 si no hay ninguna o el índice no existe. |
| `float valorDeslizadorIndice(std::size_t indice,float respaldo) const` | Devuelve el valor del deslizador del índice, o `respaldo` si el índice no existe. |
| `bool marcadoCasillaIndice(std::size_t indice,bool respaldo) const` | Devuelve si la casilla del índice está marcada, o `respaldo` si el índice no existe. |
| `int seleccionDesplegableIndice(std::size_t indice,int respaldo) const` | Devuelve el índice seleccionado del desplegable del índice, o `respaldo` si el índice no existe. |
| `bool estaSobre(const std::string & id) const` | Devuelve `true` si un puntero está encima del widget con ese id. |
| `bool sobreIndice(std::size_t indice) const` | Devuelve `true` si un puntero está encima del widget del índice; `false` si el índice no existe. |
| `bool estaPulsado(const std::string & id) const` | Devuelve `true` si el widget con ese id se mantiene pulsado. |
| `bool pulsadoIndice(std::size_t indice) const` | Devuelve `true` si el widget del índice se mantiene pulsado; `false` si el índice no existe. |
| `bool hayAlgunPulsado() const` | Devuelve `true` si algún widget del lienzo está siendo sostenido por un puntero. |
| `bool fuePulsado(const std::string & id) const` | Devuelve `true` si el widget con ese id recibió el clic en el cuadro actual. |
| `bool hayInteractivoSobre() const` | Devuelve `true` si algún puntero está encima de un widget interactivo. |
| `bool ratonTapado() const` | Devuelve `true` si algún puntero está encima de un widget interactivo o de uno que bloquea el ratón, de modo que el juego no debe usar ese clic. |
| `const std::string & interactivoSobre() const` | Devuelve el id del primer widget interactivo con un puntero encima, o cadena vacía si no hay. |
| `std::string idPulsado() const` | Devuelve el id del primer widget que recibió el clic en el cuadro actual, o cadena vacía si ninguno. |
| `std::vector<std::string> idsPulsados() const` | Devuelve los ids de todos los widgets que recibieron el clic en el cuadro actual. |
| `EntradaUI filtrarNoTapados(const EntradaUI & entrada) const` | Devuelve una copia de la entrada sin los punteros que este sistema tapó en el último `actualizar`; con puntero único, devuelve una entrada fuera de pantalla y sin pulsación si estaba tapado, o la entrada sin cambios si no. |
| `void limpiarClics()` | Borra en todos los widgets los flancos de clic y de cambio de valor del cuadro actual. |
| `std::size_t indiceDeEstado(const std::string & id) const` | Devuelve la posición del widget con ese id según los ids del último `actualizar`, o `LienzoUI::kNoEncontrado` si el id está vacío o no existe. |

### `struct SistemaUI::Estado`

Estado de interacción de un widget, en la misma posición que en la lista del lienzo: resalte, pulsación, clic y cambio de valor en el cuadro, valor, marcado, índice seleccionado, si el desplegable está abierto y la opción con el puntero encima.

## [`UI/SistemaUI.cpp`](../../FunshiEngineGL/src/UI/SistemaUI.cpp)

### Funciones libres e internas

| Función | Descripción |
|---|---|
| `float cuantizarValor(float valor,float vmin,float vmax,float paso)` | Acota el valor al rango [`vmin`, `vmax`] (intercambiándolos si están invertidos) y, si `paso` es positivo, lo redondea al múltiplo de paso más cercano desde el mínimo. |
| `float altoItemDesplegable(const RectUI & rect)` | Devuelve el alto de cada opción de un desplegable: el alto del widget con un mínimo de 24 píxeles. |
| `RectUI rectOpcionDesplegable(const RectUI & rect,std::size_t idx)` | Devuelve el rectángulo de la opción `idx` de la lista de un desplegable, apilada debajo del widget. |

## [`UI/TiposUI.h`](../../FunshiEngineGL/src/UI/TiposUI.h)

### `enum TipoWidgetUI`

Tipo de widget del HUD nativo, con valor numérico serializado: `Panel`, `Etiqueta`, `Imagen`, `Boton`, `Deslizador`, `Casilla` y `Desplegable`.

### `enum AnclaUI`

Punto de la pantalla al que se ancla un widget, entre nueve posiciones (tres filas por tres columnas, de `ArribaIzquierda` a `AbajoDerecha`), con valor numérico serializado.

### `enum AlineacionTextoUI`

Alineación horizontal del texto dentro de un widget: `Izquierda`, `Centro` o `Derecha`.

### `struct Vec2UI`

Vector de dos componentes en píxeles usado por el módulo de interfaz nativa.

### `struct ColorUI`

Color RGBA con componentes de 0 a 1 (blanco opaco por defecto).

### `struct RectUI`

Rectángulo en píxeles de pantalla definido por su esquina superior izquierda, ancho y alto.

| Función | Descripción |
|---|---|
| `bool contiene(float px,float py) const` | Devuelve `true` si el punto está dentro del rectángulo, bordes incluidos. |

### Funciones libres e internas

| Función | Descripción |
|---|---|
| `inline bool widgetEsInteractivo(TipoWidgetUI tipo)` | Devuelve `true` para los tipos que reciben clic o arrastre: `Boton`, `Deslizador`, `Casilla` y `Desplegable`. |

## [`UI/WidgetUI.h`](../../FunshiEngineGL/src/UI/WidgetUI.h)

### `struct WidgetUI`

Datos planos de un widget del HUD que se serializan y dibujan: id para scripts, tipo, ancla, desplazamiento y tamaño, colores, texto y su formato, textura, visibilidad, bloqueo del ratón e interactividad, colores de estado y los campos propios de deslizador, casilla y desplegable.
