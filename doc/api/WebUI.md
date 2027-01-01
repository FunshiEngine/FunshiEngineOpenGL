# Referencia de API — WebUI

**Español** · [English](WebUI.en.md) · [Português](WebUI.pt.md) · [Русский](WebUI.ru.md) · [Deutsch](WebUI.de.md) · [日本語](WebUI.ja.md)

Subsistema de interfaces HTML embebidas en el juego. `WebUIRuntime` despacha a un `IWebUIBackend` (CEF, WebView de Android o nulo), `VistasWebUI` gestiona el ciclo de vida de las vistas de la escena y `EstadoInterfaces` intercambia estado y salida JSON con las páginas.

Cada archivo de `FunshiEngineGL/src/` aparece con sus clases, structs, uniones y enums; debajo de cada tipo, una tabla con todas sus funciones miembro. Las funciones que no pertenecen a un tipo (libres, de un namespace o internas del archivo) se listan al final de cada archivo.

## [`WebUI/BackendAndroidWebView.h`](../../FunshiEngineGL/src/WebUI/BackendAndroidWebView.h)

### `class BackendAndroidWebView`

Implementación de `IWebUIBackend` para Android sobre el `android.webkit.WebView` del sistema, mediante un puente JNI con la actividad; el WebView se muestra como superposición nativa, sin textura de OpenGL. Guarda por vista la ruta, el último estado entregado, la salida recibida de JavaScript y el tamaño; también compila en escritorio con el puente simulado.

| Función | Descripción |
|---|---|
| `const char * nombre() const override` | Devuelve el nombre del backend: `android_webview`. |
| `int ejecutarSubproceso(int argc,char ** argv) override` | Devuelve -1: el WebView de Android no relanza subprocesos. |
| `bool inicializar(int argc,char ** argv) override` | Marca el backend como inicializado y devuelve `true`. |
| `void bombear() override` | No hace nada: los mensajes del WebView los procesa el bucle principal de Android. |
| `bool cargar(VistaWebUI & vista,const std::string & rutaHtml,int ancho,int alto,std::string & error) override` | Registra una vista nueva con un handle interno, la ruta del HTML y el tamaño, y deja la `VistaWebUI` cargada. Devuelve `false` con el motivo en `error` si la ruta está vacía o el tamaño no es positivo. |
| `void redimensionar(VistaWebUI & vista,int ancho,int alto) override` | Actualiza el tamaño guardado de la vista y el de la `VistaWebUI`; ignora tamaños no positivos o vistas desconocidas. |
| `void actualizar(VistaWebUI & vista,float deltaTime) override` | No hace nada. |
| `void establecerEstado(VistaWebUI & vista,const std::string & jsonEstado) override` | Guarda el JSON de estado como último estado entregado a la vista. |
| `std::string leerSalida(VistaWebUI & vista) override` | Devuelve y vacía la salida recibida desde JavaScript para la vista, o cadena vacía si no hay o la vista no existe. |
| `std::uint64_t render(VistaWebUI & vista) override` | Devuelve el handle de textura que ya tenga la vista, sin subir nada: el WebView se dibuja como superposición nativa. |
| `void ratonMover(VistaWebUI & vista,int x,int y) override` | No hace nada: la entrada la recibe el WebView nativo. |
| `void ratonBoton(VistaWebUI & vista,BotonRatonWebUI boton,bool abajo) override` | No hace nada: la entrada la recibe el WebView nativo. |
| `void ratonRueda(VistaWebUI & vista,float delta) override` | No hace nada: la entrada la recibe el WebView nativo. |
| `void tecla(VistaWebUI & vista,int codigo,bool abajo,bool repetir) override` | No hace nada: la entrada la recibe el WebView nativo. |
| `void foco(VistaWebUI & vista,bool activo) override` | No hace nada. |
| `void descargar(VistaWebUI & vista) override` | Elimina el estado interno de la vista y la reinicia a una `VistaWebUI` vacía. |
| `void apagar() override` | Elimina todas las vistas registradas y marca el backend como no inicializado. |
| `void registrarSalidaDesdeJni(void * handleInterno,const std::string & json)` | Guarda el JSON de `FunshiUI.salida` recibido por JNI como salida de la vista con ese handle interno, si existe. |

### `struct BackendAndroidWebView::EstadoVista`

Estado interno de una vista del WebView de Android: ruta del HTML, último estado JSON entregado, salida JSON recibida y tamaño.

## [`WebUI/BackendCef.h`](../../FunshiEngineGL/src/WebUI/BackendCef.h)

### `class BackendCefWebUI`

Implementación de `IWebUIBackend` sobre CEF (Chromium Embedded Framework) con navegadores fuera de pantalla: cada vista recibe su cuadro BGRA, que se convierte a RGBA y se sube a una textura del backend gráfico. El bucle de mensajes de CEF se bombea desde el hilo principal, el estado y la salida se intercambian con `window.FunshiUI` mediante JavaScript, y los encabezados de CEF quedan ocultos tras un pimpl.

| Función | Descripción |
|---|---|
| `BackendCefWebUI()` | Crea el backend sin estado interno. |
| `int ejecutarSubproceso(int argc,char ** argv) override` | Ejecuta `CefExecuteProcess` con los argumentos del proceso. Devuelve el código de salida si este proceso es un subproceso de CEF, o -1 si es el proceso principal. |
| `bool inicializar(int argc,char ** argv) override` | Inicializa CEF una vez por proceso con renderizado fuera de pantalla, bomba de mensajes externa, sin sandbox y registro solo de errores. Devuelve `true` si ya estaba o quedó inicializado y `false` si `CefInitialize` no pudo. |
| `void bombear() override` | Procesa el trabajo en cola del bucle de mensajes de CEF con `CefDoMessageLoopWork` si CEF está inicializado. |
| `const char * nombre() const override` | Devuelve el nombre del backend: `cef`. |
| `bool cargar(VistaWebUI & vista,const std::string & rutaHtml,int ancho,int alto,std::string & error) override` | Crea el estado interno y el cliente de la vista y abre un navegador fuera de pantalla a 60 cuadros por segundo con la URL `file://` del HTML, dejando la vista cargada sin textura. Devuelve `false` con el motivo en `error` si CEF no está inicializado, la ruta está vacía o no se pudo crear el navegador. |
| `void redimensionar(VistaWebUI & vista,int ancho,int alto) override` | Actualiza el tamaño interno (mínimo 1) y el de la vista y notifica al navegador que cambió de tamaño. |
| `void actualizar(VistaWebUI & vista,float deltaTime) override` | Ejecuta en el marco principal un JavaScript que escribe en consola, con un prefijo centinela, `FunshiUI.salida` serializado, para que el cliente lo capture como salida de la vista. |
| `void establecerEstado(VistaWebUI & vista,const std::string & jsonEstado) override` | Ejecuta en la página `FunshiUI.actualizar(estado)` con el JSON recibido, si la función existe; ignora estados vacíos o vistas sin navegador. |
| `std::string leerSalida(VistaWebUI & vista) override` | Devuelve la última salida capturada de la página, o cadena vacía si la vista no es de este backend. |
| `std::uint64_t render(VistaWebUI & vista) override` | Si hay un cuadro pintado, lo convierte de BGRA a RGBA y crea o actualiza la textura 2D en el backend gráfico activo, actualizando la textura y el descriptor de ImGui de la vista. Devuelve el handle de la textura, o 0 si todavía no hay. |
| `void ratonMover(VistaWebUI & vista,int x,int y) override` | Guarda la posición del ratón y envía al navegador un evento de movimiento. |
| `void ratonBoton(VistaWebUI & vista,BotonRatonWebUI boton,bool abajo) override` | Envía al navegador la pulsación o liberación del botón indicado en la última posición del ratón. |
| `void ratonRueda(VistaWebUI & vista,float delta) override` | Envía al navegador un desplazamiento vertical de rueda de unos 53 píxeles por unidad de `delta` en la última posición del ratón. |
| `void tecla(VistaWebUI & vista,int codigo,bool abajo,bool repetir) override` | Traduce la tecla GLFW y envía al navegador `KEYDOWN` (más `CHAR` para caracteres imprimibles) al pulsar o `KEYUP` al soltar, sin modificadores; ignora teclas sin traducción. |
| `void foco(VistaWebUI & vista,bool activo) override` | Da o quita el foco al navegador de la vista. |
| `void descargar(VistaWebUI & vista) override` | Desvincula el cliente, cierra el navegador, destruye la textura en el backend gráfico, libera el estado interno y reinicia la vista. |
| `void apagar() override` | Apaga CEF con `CefShutdown` si estaba inicializado. |
| `BackendCefImpl * vistaDe(const VistaWebUI & vista) const` | Devuelve el estado interno de la vista si fue creada por este backend (`cef`), o `nullptr` en otro caso. |
| `~BackendCefWebUI()` | Libera el estado interno del backend. |

## [`WebUI/BackendCef.cpp`](../../FunshiEngineGL/src/WebUI/BackendCef.cpp)

### Funciones libres e internas

| Función | Descripción |
|---|---|
| `bool teclaDeGlfw(int codigo,int & windowsKey)` | Traduce un código de tecla GLFW al `windows_key_code` de CEF (ASCII imprimible con letras en mayúscula, Enter, Tab, Retroceso, Escape, Supr, flechas, Inicio, Fin, página arriba y abajo, F1 a F12 y modificadores). Devuelve `false` si la tecla no tiene traducción. |
| `std::string urlDeArchivo(const std::string & ruta)` | Convierte la ruta en absoluta con barras normales y devuelve la URL `file://` correspondiente, válida para rutas POSIX y de Windows. |

## [`WebUI/BackendCefDetalle.h`](../../FunshiEngineGL/src/WebUI/BackendCefDetalle.h)

### `struct BackendCefImpl`

Estado interno de una vista CEF: navegador y cliente, tamaño, ruta, si terminó de cargar, buffers del último cuadro BGRA y de su conversión a RGBA con sus dimensiones y banderas de cuadro nuevo, textura del backend gráfico, última salida de la página y última posición del ratón.

### `class ClienteCef`

Cliente de CEF de una vista que implementa los manejadores de render fuera de pantalla, display, carga y ciclo de vida: copia cada cuadro pintado al `BackendCefImpl`, captura la salida de la página desde la consola y registra el navegador creado y el fin de la carga.

| Función | Descripción |
|---|---|
| `explicit ClienteCef(BackendCefImpl * dueno)` | Crea el cliente asociado al estado interno de la vista que lo posee. |
| `CefRefPtr<CefRenderHandler> GetRenderHandler() override` | Devuelve este cliente como manejador de render. |
| `CefRefPtr<CefDisplayHandler> GetDisplayHandler() override` | Devuelve este cliente como manejador de display. |
| `CefRefPtr<CefLoadHandler> GetLoadHandler() override` | Devuelve este cliente como manejador de carga. |
| `CefRefPtr<CefLifeSpanHandler> GetLifeSpanHandler() override` | Devuelve este cliente como manejador de ciclo de vida. |
| `void OnAfterCreated(CefRefPtr<CefBrowser> browser) override` | Guarda en el estado de la vista el navegador recién creado. |
| `void GetViewRect(CefRefPtr<CefBrowser>,CefRect & rect) override` | Informa a CEF el rectángulo de la vista con el tamaño guardado (mínimo 1x1). |
| `bool GetScreenInfo(CefRefPtr<CefBrowser>,CefScreenInfo & info) override` | Informa a CEF una pantalla con factor de escala 1 y el tamaño de la vista; devuelve `true`. |
| `void OnPaint(CefRefPtr<CefBrowser>,PaintElementType type,const RectList &,const void * buffer,int width,int height) override` | Copia el buffer BGRA de la vista principal al cuadro del estado interno con sus dimensiones y lo marca como nuevo y pintado; ignora otros elementos o buffers inválidos. |
| `bool OnConsoleMessage(CefRefPtr<CefBrowser>,cef_log_severity_t,const CefString & message,const CefString &,int) override` | Si el mensaje de consola empieza con el prefijo centinela, guarda el resto como salida de la vista; devuelve `true` para suprimir el mensaje (o `false` si el cliente no tiene vista). |
| `void OnLoadingStateChange(CefRefPtr<CefBrowser>,bool isLoading,bool,bool) override` | Marca la vista como cargada cuando el navegador deja de cargar. |

### `class AppCef`

Aplicación CEF mínima, sin manejadores propios, que se pasa a `CefExecuteProcess` y `CefInitialize`.

| Función | Descripción |
|---|---|
| `AppCef() = default` | Constructor por defecto. |

### Funciones libres e internas

| Función | Descripción |
|---|---|
| `std::string directorioEjecutable(char ** argv)` | Devuelve el directorio absoluto y normalizado del ejecutable a partir de `argv[0]`, o cadena vacía si no está disponible o se produce una excepción. |

## [`WebUI/BackendNull.h`](../../FunshiEngineGL/src/WebUI/BackendNull.h)

### `class BackendNullWebUI`

Backend de interfaz web sin motor web, con operaciones vacías: `cargar` deja la vista cargada pero sin textura y `render` devuelve 0, por lo que el ciclo de vistas funciona sin CEF ni GPU.

| Función | Descripción |
|---|---|
| `const char * nombre() const override` | Devuelve el nombre del backend: `null`. |
| `int ejecutarSubproceso(int,char **) override` | Devuelve -1: no hay subprocesos. |
| `bool inicializar(int,char **) override` | No arranca nada y devuelve `true`. |
| `void bombear() override` | No hace nada. |
| `void apagar() override` | No hace nada. |
| `bool cargar(VistaWebUI & vista,const std::string & rutaHtml,int ancho,int alto,std::string & error) override` | Rellena la vista con la ruta, el nombre `null`, el tamaño y sin textura ni manejador, la marca como cargada, limpia los errores y devuelve `true`. |
| `void redimensionar(VistaWebUI & vista,int ancho,int alto) override` | Actualiza el ancho y el alto de la vista. |
| `void actualizar(VistaWebUI &,float) override` | No hace nada. |
| `void establecerEstado(VistaWebUI &,const std::string &) override` | No hace nada. |
| `std::string leerSalida(VistaWebUI &) override` | Devuelve siempre una cadena vacía. |
| `std::uint64_t render(VistaWebUI &) override` | Devuelve siempre 0 (sin textura). |
| `void ratonMover(VistaWebUI &,int,int) override` | No hace nada. |
| `void ratonBoton(VistaWebUI &,BotonRatonWebUI,bool) override` | No hace nada. |
| `void ratonRueda(VistaWebUI &,float) override` | No hace nada. |
| `void tecla(VistaWebUI &,int,bool,bool) override` | No hace nada. |
| `void foco(VistaWebUI &,bool) override` | No hace nada. |
| `void descargar(VistaWebUI & vista) override` | Reinicia la vista a una `VistaWebUI` vacía. |

## [`WebUI/ColocacionInterfaz.h`](../../FunshiEngineGL/src/WebUI/ColocacionInterfaz.h)

### `struct RectInterfaz`

Rectángulo en píxeles donde se dibuja una interfaz web dentro de su contenedor: esquina superior izquierda, ancho y alto.

| Función | Descripción |
|---|---|
| `bool contiene(float px,float py) const` | Devuelve `true` si el punto está dentro del rectángulo, incluido el borde izquierdo y superior y excluido el derecho e inferior. |

### Funciones libres e internas

| Función | Descripción |
|---|---|
| `void fraccionAncla(AnclaInterfaz ancla,float & fx,float & fy)` | Escribe en `fx` y `fy` las fracciones del ancla (0 izquierda o arriba, 0.5 centro, 1 derecha o abajo) según su columna y fila; un valor fuera de rango se trata como centro. |
| `RectInterfaz calcular(AnclaInterfaz ancla,float desplazamientoX,float desplazamientoY,float anchoVista,float altoVista,float anchoContenedor,float altoContenedor)` | Devuelve el rectángulo de una vista dentro del contenedor: el espacio libre multiplicado por las fracciones del ancla, más el desplazamiento en píxeles. |

## [`WebUI/EstadoInterfaces.h`](../../FunshiEngineGL/src/WebUI/EstadoInterfaces.h)

### `class EstadoInterfaces`

Estado en tiempo de ejecución de las interfaces web de una escena. Por cada `InterfaceComponent` guarda el árbol JSON que el motor entrega a la página (`FunshiUI.actualizar`) y el que la página devuelve (`FunshiUI.salida`), accesibles por rutas estilo JSON Pointer; lo crea `GameScene` y lo usan la escena y `VistasWebUI`.

| Función | Descripción |
|---|---|
| `EstadoInterfaces()` | Crea el estado interno sin interfaces registradas. |
| `~EstadoInterfaces()` | Destructor por defecto; libera el estado de todas las interfaces. |
| `EstadoInterfaces(const EstadoInterfaces &) = delete` | Constructor de copia eliminado: `EstadoInterfaces` no se puede copiar. |
| `EstadoInterfaces & operator =(const EstadoInterfaces &) = delete` | Operador de asignación por copia eliminado: `EstadoInterfaces` no se puede copiar. |
| `bool establecerEstado(InterfaceComponent * interfaz,const std::string & json)` | Reemplaza el árbol de estado de la interfaz por el JSON recibido y lo marca para enviar. Devuelve `false` si la interfaz es nula o el texto no es JSON válido. |
| `bool establecerValor(InterfaceComponent * interfaz,const std::string & ruta,const std::string & valorJson)` | Asigna el literal JSON en la ruta normalizada del estado de la interfaz, creando objetos intermedios, y lo marca para enviar. Devuelve `false` si la interfaz es nula, el literal no es válido o la ruta no se puede resolver. |
| `const std::string * estadoPendiente(const InterfaceComponent * interfaz)` | Si el estado de la interfaz cambió desde el último envío, lo serializa y devuelve un puntero al texto, válido hasta la siguiente modificación; devuelve `nullptr` si no hay cambios o la interfaz no está registrada. |
| `void marcarEnviado(const InterfaceComponent * interfaz)` | Marca el estado de la interfaz como ya enviado a la página. |
| `void definirSalida(InterfaceComponent * interfaz,const std::string & json)` | Reemplaza el árbol de salida de la interfaz por el JSON recibido; ignora interfaces nulas y texto no válido. |
| `const char * valor(InterfaceComponent * interfaz,const std::string & ruta)` | Devuelve el valor de la ruta en la salida de la interfaz serializado como JSON, válido hasta la siguiente lectura o modificación, o `nullptr` si la interfaz o la ruta no existen. |
| `void olvidar(const InterfaceComponent * interfaz)` | Descarta el estado y la salida de la interfaz. |
| `void vaciar()` | Descarta el estado y la salida de todas las interfaces. |
| `static std::string normalizarRuta(const std::string & ruta)` | Devuelve la ruta con barra inicial agregada si falta; una ruta vacía se mantiene vacía (la raíz). |

## [`WebUI/EstadoInterfaces.cpp`](../../FunshiEngineGL/src/WebUI/EstadoInterfaces.cpp)

### `struct EstadoInterfaces::Impl`

Estado interno de `EstadoInterfaces`: un mapa de cada `InterfaceComponent` a su entrada de estado y salida.

### `struct EstadoInterfaces::Impl::Entrada`

Datos de una interfaz: árbol JSON de estado y de salida, si hay estado sin enviar, y las cadenas donde se serializan el estado y el último valor leído.

### Funciones libres e internas

| Función | Descripción |
|---|---|
| `bool esIndice(const std::string & token)` | Devuelve `true` si el token no está vacío y solo contiene dígitos. |
| `std::vector<std::string> separarRuta(const std::string & ruta)` | Divide una ruta estilo JSON Pointer en tokens separados por `/`, ignorando la barra inicial y conservando los tokens vacíos intermedios; una ruta vacía produce un único token vacío. |
| `bool fijarEnRuta(json & raiz,const std::string & ruta,json valor)` | Asigna `valor` en la ruta dentro de `raiz`, creando objetos intermedios que falten (una ruta vacía reemplaza la raíz). Devuelve `false` si la ruta atraviesa un escalar o un índice de array fuera de rango. |
| `const json * leerEnRuta(const json & raiz,const std::string & ruta)` | Devuelve un puntero al nodo JSON de la ruta (la raíz para `""` o `/`), recorriendo claves de objeto e índices de array, o `nullptr` si la ruta no existe. |

## [`WebUI/IWebUIBackend.h`](../../FunshiEngineGL/src/WebUI/IWebUIBackend.h)

### `enum BotonRatonWebUI`

Botón del ratón en términos del motor, que cada backend traduce al de su motor web: `Izquierdo`, `Derecho` o `Medio`.

### `class IWebUIBackend`

Interfaz del motor web embebido que ejecuta interfaces HTML, CSS y JavaScript: subproceso, arranque, bombeo de mensajes y cierre globales, y por vista carga, tamaño, avance, intercambio de estado y salida JSON, render a textura, entrada y descarga. El estado de cada vista viaja en `VistaWebUI`; la implementan `BackendCefWebUI`, `BackendAndroidWebView` y `BackendNullWebUI`.

| Función | Descripción |
|---|---|
| `virtual ~IWebUIBackend() = default` | Destructor virtual por defecto. |
| `virtual const char * nombre() const = 0` | Devuelve el nombre corto y estable del backend (por ejemplo `null` o `cef`). |
| `virtual int ejecutarSubproceso(int argc,char ** argv) = 0` | Ejecuta el rol de subproceso del motor web si el proceso fue relanzado como tal. Devuelve el código de salida (0 o más) si lo es, o -1 si el motor debe seguir arrancando; se llama al comienzo de `main`. |
| `virtual bool inicializar(int argc,char ** argv) = 0` | Arranca el motor web global, una vez por proceso y con el contexto gráfico listo. Devuelve `false` si no pudo arrancar. |
| `virtual void bombear() = 0` | Procesa el bucle de mensajes del motor web; se llama una vez por cuadro en el hilo principal. |
| `virtual bool cargar(VistaWebUI & vista,const std::string & rutaHtml,int ancho,int alto,std::string & error) = 0` | Crea la vista, carga el HTML y reserva el área de dibujo; con éxito deja la vista cargada. Devuelve `false` con el motivo en `error` si no pudo. |
| `virtual void redimensionar(VistaWebUI & vista,int ancho,int alto) = 0` | Cambia el área de la vista. |
| `virtual void actualizar(VistaWebUI & vista,float deltaTime) = 0` | Avanza la vista un cuadro; `deltaTime` en segundos. |
| `virtual void establecerEstado(VistaWebUI & vista,const std::string & jsonEstado) = 0` | Entrega a la página el estado JSON preparado por el motor (`FunshiUI.actualizar(estado)`). |
| `virtual std::string leerSalida(VistaWebUI & vista) = 0` | Devuelve la salida actual de la página (`FunshiUI.salida`) como texto JSON, o cadena vacía si no hay. |
| `virtual std::uint64_t render(VistaWebUI & vista) = 0` | Sube el cuadro actual a la textura de la vista, actualiza `textura` y `handleImGui` y devuelve el handle (0 si todavía no hay cuadro). |
| `virtual void ratonMover(VistaWebUI & vista,int x,int y) = 0` | Envía a la vista el movimiento del ratón en coordenadas locales. |
| `virtual void ratonBoton(VistaWebUI & vista,BotonRatonWebUI boton,bool abajo) = 0` | Envía a la vista la pulsación (`abajo`) o liberación de un botón del ratón. |
| `virtual void ratonRueda(VistaWebUI & vista,float delta) = 0` | Envía a la vista un desplazamiento de la rueda del ratón. |
| `virtual void tecla(VistaWebUI & vista,int codigo,bool abajo,bool repetir) = 0` | Envía a la vista una tecla por código GLFW, pulsada o soltada y con indicación de autorrepetición. |
| `virtual void foco(VistaWebUI & vista,bool activo) = 0` | Notifica a la vista que gana o pierde el foco. |
| `virtual void descargar(VistaWebUI & vista) = 0` | Libera la vista y su estado en el backend, invalidando la `VistaWebUI`. |
| `virtual void apagar() = 0` | Apaga el motor web global; debe llamarse después de descargar todas las vistas. |

## [`WebUI/VistaWebUI.h`](../../FunshiEngineGL/src/WebUI/VistaWebUI.h)

### `struct VistaWebUI`

Interfaz web montada por un backend, que el motor conserva y devuelve al backend en cada llamada: ruta del HTML, nombre del backend, manejador opaco, handle de textura y descriptor para ImGui, tamaño del área, si está cargada, último error y sello de modificación del HTML para la recarga en caliente.

| Función | Descripción |
|---|---|
| `bool valida() const` | Devuelve `true` si la vista terminó de cargarse. |

## [`WebUI/VistasWebUI.h`](../../FunshiEngineGL/src/WebUI/VistasWebUI.h)

### `class VistasWebUI`

Conjunto de vistas web vivas de una escena, una por `InterfaceComponent` activo. Gestiona su ciclo de vida a través de `WebUIRuntime`: carga, recarga al cambiar la ruta o el archivo en disco, ajuste de tamaño, avance y render por cuadro, intercambio de estado con `EstadoInterfaces` y descarga de las interfaces que desaparecen.

| Función | Descripción |
|---|---|
| `void sincronizar(const std::vector<InterfaceComponent * > & interfaces,int anchoContenedor,int altoContenedor,float deltaTime,EstadoInterfaces * estado=nullptr)` | Para cada interfaz activa carga su vista, la recarga si cambió la ruta o la fecha del HTML, o la redimensiona; luego la avanza, le entrega el estado sin enviar, guarda su salida en `estado` (si no es nulo) y la renderiza. Al final descarga las vistas de interfaces que no figuran en la lista y olvida su estado. |
| `const VistaWebUI * buscar(const InterfaceComponent * interfaz) const` | Devuelve la vista viva de la interfaz, o `nullptr` si no tiene. |
| `VistaWebUI * buscar(const InterfaceComponent * interfaz)` | Devuelve la vista viva de la interfaz con acceso de escritura, o `nullptr` si no tiene; no crea vistas. |
| `void vaciar()` | Descarga todas las vistas y vacía el conjunto. |

## [`WebUI/VistasWebUI.cpp`](../../FunshiEngineGL/src/WebUI/VistasWebUI.cpp)

### Funciones libres e internas

| Función | Descripción |
|---|---|
| `void medidasDe(const InterfaceComponent * interfaz,int anchoContenedor,int altoContenedor,int & ancho,int & alto)` | Calcula el área de la vista de una interfaz: el contenedor completo si usa tamaño automático, o el tamaño fijo del componente. |
| `SelloEscrituraWebUI selloDe(const std::string & rutaHtml)` | Devuelve la fecha de última modificación del HTML en nanosegundos, o `std::nullopt` si la ruta está vacía o el archivo no se puede leer. |
| `void sellar(VistaWebUI & vista)` | Guarda en la vista el sello de modificación actual de su HTML. |

## [`WebUI/WebUIRuntime.h`](../../FunshiEngineGL/src/WebUI/WebUIRuntime.h)

### `class WebUIRuntime`

Punto único de acceso estático al subsistema de interfaces web: mantiene el registro de backends, elige el activo y despacha a él todas las operaciones de las vistas. Si no hay backend real, o el elegido no arranca, usa `BackendNullWebUI`.

| Función | Descripción |
|---|---|
| `static bool soporteBackendReal()` | Devuelve `true` si hay registrado algún backend distinto del nulo. |
| `static const char * nombreBackendActivo()` | Devuelve el nombre del backend activo. |
| `static bool seleccionarBackend(const std::string & nombre)` | Selecciona como activo el backend con ese nombre. Devuelve `false` y mantiene el actual si no está registrado. |
| `static IWebUIBackend & backendActivo()` | Devuelve el backend activo, o el nulo si el seleccionado no está registrado. |
| `static int ejecutarSubproceso(int argc,char ** argv)` | Pregunta a cada backend registrado si este proceso es un subproceso suyo y devuelve el código de salida del primero que lo ejecute, o -1 si ninguno. |
| `static bool inicializar(int argc,char ** argv)` | Inicializa el backend activo; si no arranca y no es el nulo, selecciona el nulo y lo inicializa. Devuelve si quedó un backend inicializado. |
| `static void bombear()` | Bombea el bucle de mensajes del backend activo. |
| `static VistaWebUI cargar(const std::string & rutaHtml,int ancho,int alto,std::string & error)` | Crea una `VistaWebUI`, pide al backend activo que cargue el HTML con el tamaño dado y la devuelve; si falla, la vista queda sin cargar y el motivo en `error`. |
| `static void redimensionar(VistaWebUI & vista,int ancho,int alto)` | Reenvía el cambio de tamaño de la vista al backend activo. |
| `static void actualizar(VistaWebUI & vista,float deltaTime)` | Reenvía el avance de la vista al backend activo. |
| `static void establecerEstado(VistaWebUI & vista,const std::string & jsonEstado)` | Reenvía al backend activo el estado JSON para la vista. |
| `static std::string leerSalida(VistaWebUI & vista)` | Devuelve la salida JSON de la vista leída por el backend activo. |
| `static std::uint64_t render(VistaWebUI & vista)` | Reenvía el render de la vista al backend activo y devuelve el handle de su textura. |
| `static void ratonMover(VistaWebUI & vista,int x,int y)` | Reenvía el movimiento del ratón al backend activo. |
| `static void ratonBoton(VistaWebUI & vista,int boton,bool abajo)` | Convierte el índice de botón (1 derecho, 2 medio, cualquier otro izquierdo) a `BotonRatonWebUI` y lo reenvía al backend activo. |
| `static void ratonRueda(VistaWebUI & vista,float delta)` | Reenvía el desplazamiento de rueda al backend activo. |
| `static void tecla(VistaWebUI & vista,int codigo,bool abajo,bool repetir)` | Reenvía la tecla al backend activo. |
| `static void foco(VistaWebUI & vista,bool activo)` | Reenvía el cambio de foco al backend activo. |
| `static void descargar(VistaWebUI & vista)` | Reenvía la descarga de la vista al backend activo. |
| `static void apagar()` | Apaga todos los backends registrados. |

## [`WebUI/WebUIRuntime.cpp`](../../FunshiEngineGL/src/WebUI/WebUIRuntime.cpp)

### Funciones libres e internas

| Función | Descripción |
|---|---|
| `std::map<std::string,std::unique_ptr<IWebUIBackend>> & registro()` | Devuelve el registro estático de backends por nombre; en el primer acceso inserta el backend `null` y, si se compiló con CEF, el backend `cef`. |
| `std::string & backendSeleccionado()` | Devuelve una referencia al nombre del backend activo, inicializado una vez con el primer backend registrado distinto de `null`, o `null` si no hay otro. |
