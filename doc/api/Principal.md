# Referencia de API — Principal

**Español** · [English](Principal.en.md) · [Português](Principal.pt.md) · [Русский](Principal.ru.md) · [Deutsch](Principal.de.md) · [日本語](Principal.ja.md)

Archivos de la raíz del código fuente: el punto de entrada del ejecutable y las fases de arranque, configuración de la interfaz, bucle principal y cierre del editor, junto con la ventana GLFW con su contexto OpenGL y el reloj global de frames. Orquestan la creación y destrucción ordenada de ventana, GUI, escena, scripts y mods.

Cada archivo de `FunshiEngineGL/src/` aparece con sus clases, structs, uniones y enums; debajo de cada tipo, una tabla con todas sus funciones miembro. Las funciones que no pertenecen a un tipo (libres, de un namespace o internas del archivo) se listan al final de cada archivo.

## [`EngineTime.h`](../../FunshiEngineGL/src/EngineTime.h)

### `struct RelojCuadros`

Cálculo del reloj por cuadro a partir de instantes en segundos, separado del reloj del sistema para poder probarlo con instantes elegidos. Guarda en `double` el instante del último cuadro y el comienzo de la ventana de FPS, para que el delta conserve la resolución en sesiones largas, y entrega el delta y los FPS en `float`.

| Función | Descripción |
|---|---|
| `void iniciar(double ahora)` | Toma `ahora` como último cuadro y comienzo de la ventana de FPS, y pone a cero el contador de cuadros y los FPS. |
| `void avanzar(double ahora)` | Avanza un cuadro: el delta es `ahora` menos el último cuadro y, cuando la ventana de FPS dura al menos un segundo, recalcula los FPS como cuadros divididos por su duración y la reinicia. |
| `double restante(int fpsObjetivo,double ahora) const` | Devuelve los segundos que faltan en `ahora` para completar un cuadro de duración `1/fpsObjetivo` contado desde el último cuadro; es negativo si ya pasó. |

### `class Time`

Reloj global del motor con estado estático: mide el tiempo entre frames, calcula los FPS promediados por segundo y limita la tasa de frames durmiendo el hilo. Lo usa el bucle principal del editor y del juego exportado. El estado vive en un `RelojCuadros` estático.

| Función | Descripción |
|---|---|
| `static void start()` | Inicializa el reloj tomando el tiempo actual como referencia del último frame y de la medición de FPS, y pone a cero el contador de frames y los FPS. |
| `static void update()` | Avanza el reloj un frame con el tiempo actual mediante `RelojCuadros::avanzar`: el delta es el tiempo transcurrido desde el frame anterior y, cuando la ventana de FPS dura al menos un segundo, recalcula los FPS como frames divididos por su duración. |
| `static float getDeltaTime()` | Devuelve el tiempo del último frame en segundos, con un mínimo de 0.0001 para evitar divisiones por cero. |
| `static float getFPS()` | Devuelve los FPS calculados en la última ventana de un segundo. |
| `static void limitFPS(int targetFPS)` | Si `targetFPS` es positivo, duerme el hilo actual el tiempo que falta para completar la duración de frame objetivo (con medio milisegundo de margen) y luego llama a `update`; con `targetFPS` no positivo no hace nada. |

## [`EngineTime.cpp`](../../FunshiEngineGL/src/EngineTime.cpp)

### Funciones libres e internas

| Función | Descripción |
|---|---|
| `double tiempoActualSegundos()` | Devuelve el tiempo actual en segundos: en Android lo mide con `std::chrono::steady_clock` desde la primera llamada y en el resto de plataformas devuelve `glfwGetTime()`. |

## [`MainArranque.cpp`](../../FunshiEngineGL/src/MainArranque.cpp)

### Funciones libres e internas

| Función | Descripción |
|---|---|
| `static std::string redirigirSalidaALog(char * argv0)` | Redirige `stdout` y `stderr` a un archivo `FunshiEngineGL_<fechaUTC>.log` abierto en modo de anexado, probando en orden las carpetas candidatas de `RutasLog` (raíz de datos, carpeta del ejecutable y carpeta temporal) y creándolas si faltan. Escribe una cabecera de arranque y devuelve la ruta del log, o una cadena vacía si no pudo crearlo en ninguna. |
| `static void registrarExcepcionNoCapturada()` | Manejador de `std::terminate`: obtiene la excepción en curso (tipo, mensaje y traza si es `RuntimeException`), la registra una sola vez como evento crítico en `RegistroDiagnosticos`, vacía `std::cout` y `stdout` para no perder las últimas líneas del log, la imprime en `stderr` y aborta el proceso con `std::abort`. |

## [`MainDetalle.h`](../../FunshiEngineGL/src/MainDetalle.h)

### `struct ArgumentosEditor`

Argumentos y resultado de la fase previa a crear la ventana: proyecto pedido por línea de comandos, ruta del `.fnep` abierto, error al resolverlo, ruta del archivo de log y si el proceso arranca como juego exportado.

### `struct ContextoEditor`

Contexto compartido entre las fases del editor (`configurarGUI`, `ejecutarBucle` y `cerrarEditor`): punteros a la ventana, el `GUIManager`, la escena, el menú, los paneles de archivos, la entrada, la configuración, el gestor de proyectos, el proyecto actual, los mods cargados y los argumentos de arranque, más el límite de FPS y si el backend OpenGL de ImGui se inicializó.

### Funciones libres e internas

| Función | Descripción |
|---|---|
| `int prepararArranque(int argc,char * argv[],ArgumentosEditor & a)` | Primera fase del arranque: con CEF ejecuta el rol de subproceso o inicializa el motor web, instala el manejador de excepciones no capturadas, registra el hilo principal, interpreta `--proyecto`, `--juego` o una ruta `.fnep`, detecta el manifiesto `JuegoExportado.json` y redirige la salida al log. Devuelve un código de salida mayor o igual a 0 si el proceso debe terminar ahí, o -1 si el arranque continúa. |
| `void configurarGUI(ContextoEditor & c)` | Fase de configuración de la interfaz: crea el contexto de ImGui, carga las fuentes y la escala, suscribe al bus de eventos del editor los manejadores de apariencia, idioma, escala, ventanas, sensibilidad, volumen, atajos, reinicio de configuración y archivos reubicados, inicializa los backends GLFW y OpenGL de ImGui, conecta el panel de escenas al gestor de proyectos y carga la escena del proyecto abierto. |
| `void ejecutarBucle(ContextoEditor & c)` | Bucle principal del editor hasta que se cierra la ventana: procesa eventos y el canal de control local, limita los FPS, aplica el movimiento de cámara, refleja el estado del orquestador en la escena, actualiza la escena y los mods, gestiona la transición entre el menú de inicio y el editor, dibuja los paneles y espacios de trabajo con ImGui, renderiza y presenta el frame. |
| `int cerrarEditor(ContextoEditor & c)` | Fase de cierre: guarda el proyecto, descarga los scripts y apaga la JVM, descarga los mods, espera los guardados asíncronos y apaga el pool de hilos, destruye entrada, escena y GUI en orden inverso a su creación, apaga CEF, ImGui y el backend gráfico, termina GLFW y finaliza el proceso con `std::_Exit(0)`. |

## [`Ventana.h`](../../FunshiEngineGL/src/Ventana.h)

### `class Ventana`

Ventana principal del motor implementada sobre GLFW (en Android delega en el backend gráfico). Crea el contexto OpenGL, gestiona resolución, pantalla completa y vsync, y captura o restaura su estado; se accede como instancia única registrada en el constructor.

| Función | Descripción |
|---|---|
| `Ventana()` | Constructor: registra esta instancia como la instancia global de `Ventana`. |
| `~Ventana()` | Destructor: destruye la ventana GLFW si existe (fuera de Android) y anula la instancia global si apunta a este objeto. |
| `static Ventana & getInstance()` | Devuelve una referencia a la instancia global de `Ventana`; la instancia debe haberse creado antes. |
| `static Ventana * getInstanceOrNull()` | Devuelve un puntero a la instancia global de `Ventana`, o `nullptr` si no existe. |
| `GLFWwindow * getWindow()` | Devuelve el puntero a la ventana GLFW, o `nullptr` si aún no se creó. |
| `int getWidth() const` | Devuelve el ancho actual del framebuffer de la ventana en píxeles. |
| `int getHeight() const` | Devuelve el alto actual del framebuffer de la ventana en píxeles. |
| `bool setResolucion(int ancho,int alto)` | Cambia la resolución a `ancho` × `alto`: en pantalla completa reconfigura el monitor primario con esa resolución y en modo ventana redimensiona la ventana. Devuelve `false` si la resolución es menor que 320 × 240. |
| `bool setPantallaCompleta(bool activo)` | Activa o desactiva la pantalla completa en el monitor primario: al activarla guarda la posición y el tamaño de la ventana y usa el modo de video del monitor; al desactivarla los restaura. Devuelve `true`. |
| `bool esPantallaCompleta() const` | Indica si la ventana está en pantalla completa. |
| `bool setVsync(bool activo)` | Guarda la preferencia de sincronización vertical y la aplica con `glfwSwapInterval` si la ventana existe. Devuelve `true`. |
| `bool esVsync() const` | Indica si la sincronización vertical está activada. |
| `EstadoVentana capturarEstado() const` | Devuelve un `EstadoVentana` válido con la resolución, el modo, el vsync y, si la ventana existe, si está maximizada y su posición y tamaño reales en modo ventana. |
| `void restaurarEstado(const EstadoVentana & estado)` | Aplica un `EstadoVentana` válido: restaura posición y tamaño de la ventana (o la maximiza), cambia el modo de pantalla completa y la resolución si difieren y aplica el vsync. Ignora estados no válidos. |
| `int initVentana(const std::string & titulo="FunshiEngineGL",bool cargarIconoEditor=true)` | Inicializa GLFW y crea la ventana con contexto OpenGL core, intentando 4.3, luego 3.3 y por último 3.3 sin MSAA; activa el contexto, aplica el vsync y opcionalmente el icono del editor, carga las funciones de OpenGL y registra las capacidades gráficas. Devuelve 0 si tuvo éxito o -1 si falla; en Android solo inicializa el backend gráfico. |
| `void redimension(int ventanaWidthEjeX,int ventanaHeightEjeY)` | Actualiza el ancho y el alto almacenados (también el tamaño en modo ventana si no está en pantalla completa) y fija el viewport del backend gráfico al tamaño completo. |

### `struct Ventana::EstadoVentana`

Instantánea serializable del estado de la ventana: resolución, posición y tamaño en modo ventana, pantalla completa, maximizada, vsync y una bandera de validez.

## [`Ventana.cpp`](../../FunshiEngineGL/src/Ventana.cpp)

### Funciones libres e internas

| Función | Descripción |
|---|---|
| `std::string directorioEjecutable()` | Devuelve la carpeta del ejecutable con el separador final (vía `GetModuleFileNameA` en Windows o `/proc/self/exe` en Linux), o una cadena vacía si no se puede determinar. |
| `std::string ubicarLogoVentana()` | Busca el archivo del logo del motor en las carpetas `Imagenes/` junto al ejecutable, en niveles superiores y relativas al directorio de trabajo. Devuelve la primera ruta existente o una cadena vacía. |
| `void aplicarIconoVentana(GLFWwindow * window)` | Carga el logo del motor con stb_image y lo asigna como icono de la ventana GLFW; no hace nada en macOS ni si el logo no se encuentra o no se puede decodificar. |

## [`main.cpp`](../../FunshiEngineGL/src/main.cpp)

### Funciones libres e internas

| Función | Descripción |
|---|---|
| `static int EjecutarMotor(int argc,char * argv[])` | Punto de entrada del motor: ejecuta `prepararArranque`, crea la `Ventana`, el `GUIManager`, la `GameScene`, la entrada del editor y el gestor de proyectos, carga la configuración, resuelve el proyecto inicial, descubre y carga los mods y aplica las preferencias guardadas. Luego encadena `configurarGUI`, `ejecutarBucle` y `cerrarEditor`; devuelve -1 si no se puede crear la ventana. |
