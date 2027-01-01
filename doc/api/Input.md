# Referencia de API — Input

**Español** · [English](Input.en.md) · [Português](Input.pt.md) · [Русский](Input.ru.md) · [Deutsch](Input.de.md) · [日本語](Input.ja.md)

Entrada del motor: el gestor de entrada del editor sobre GLFW (atajos, navegación y órbita de la cámara, captura del cursor) y el módulo de entrada para scripts, independiente de GLFW, que registra teclado, mouse, gamepad y controles táctiles. Incluye el mapa de acciones semánticas de juego (Input Actions) con bindings combinables, presets y persistencia en JSON.

Cada archivo de `FunshiEngineGL/src/` aparece con sus clases, structs, uniones y enums; debajo de cada tipo, una tabla con todas sus funciones miembro. Las funciones que no pertenecen a un tipo (libres, de un namespace o internas del archivo) se listan al final de cada archivo.

## [`Input/Acciones/MapaAccionesJuego.h`](../../FunshiEngineGL/src/Input/Acciones/MapaAccionesJuego.h)

### `enum TipoAccionJuego`

Tipo de valor que produce una acción de juego: `Digital` (activa o inactiva), `Eje1D` (valor en [-1, 1]) o `Eje2D` (vector de dos componentes).

### `enum DispositivoEntrada`

Origen físico de un binding de entrada: `Teclado`, `MouseBoton`, `MouseEje`, `GamepadBoton`, `GamepadEje` o `TactilVirtual`.

### `struct BindingEntrada`

Asociación entre una acción y una entrada física: dispositivo, código de la entrada (por ejemplo `SPACE`, `MOUSE_LEFT`, `LEFT_X`), escala con signo, componente (0 = X, 1 = Y en ejes 2D) y zona muerta.

| Función | Descripción |
|---|---|
| `bool operator ==(const BindingEntrada & otro) const` | Compara dos bindings: son iguales si coinciden dispositivo, código y componente, y escala y zona muerta difieren en menos de 1e-4. |

### `struct AccionJuego`

Acción semántica de juego: nombre, tipo (`TipoAccionJuego`) y lista de bindings que la activan.

### `struct ValorAccionEvaluada`

Resultado de evaluar una acción en un cuadro: indicador `activa` y valores `x` e `y`.

### `class MapaAccionesJuego`

Mapa de acciones de juego independiente de GLFW y OpenGL: guarda las acciones con sus bindings, una copia base para restablecer, presets predefinidos (`fps`, `platformer2d`, `topdown`) y persistencia en JSON por proyecto (`InputActions.json`) y en perfiles de usuario. Evalúa cada acción combinando los valores de sus bindings a partir de una fuente de entrada genérica; lo usa `InputScripts`.

| Función | Descripción |
|---|---|
| `const std::vector<AccionJuego> & acciones() const` | Devuelve la lista de acciones definidas. |
| `bool vacio() const` | Devuelve `true` si no hay acciones definidas. |
| `void limpiar()` | Elimina todas las acciones actuales y la copia base. |
| `AccionJuego * buscar(const std::string & nombre)` | Devuelve un puntero modificable a la acción con ese nombre, o `nullptr` si no existe. |
| `const AccionJuego * buscar(const std::string & nombre) const` | Devuelve un puntero constante a la acción con ese nombre, o `nullptr` si no existe. |
| `bool definirAccion(const std::string & nombre,TipoAccionJuego tipo)` | Crea la acción con el nombre y tipo indicados, o cambia el tipo si ya existe. Devuelve `false` si el nombre está vacío. |
| `bool eliminarAccion(const std::string & nombre)` | Elimina la acción con ese nombre; devuelve `false` si no existía. |
| `bool agregarBinding(const std::string & nombre,const BindingEntrada & binding)` | Agrega el binding a la acción, creándola como `Digital` si no existe; si ya tiene un binding igual no lo duplica. Devuelve `false` si el nombre o el código están vacíos. |
| `bool eliminarBinding(const std::string & nombre,std::size_t indice)` | Elimina el binding en la posición `indice` de la acción; devuelve `false` si la acción no existe o el índice está fuera de rango. |
| `bool eliminarBindingPorCodigo(const std::string & nombre,DispositivoEntrada disp,const std::string & codigo)` | Elimina de la acción todos los bindings con el dispositivo y el código indicados; devuelve `false` si la acción no existe o no había ninguno. |
| `bool reemplazarBindings(const std::string & nombre,const BindingEntrada & binding)` | Sustituye todos los bindings de la acción por el binding indicado, creando la acción como `Digital` si no existe. Devuelve `false` si el nombre o el código están vacíos. |
| `void fijarComoBase()` | Copia las acciones actuales como configuración base para `restablecer`. |
| `bool restablecer()` | Restaura las acciones desde la copia base; devuelve `false` si no hay base guardada. |
| `void fijarRutaArchivoBase(const std::string & ruta)` | Guarda la ruta del archivo base de acciones del proyecto. |
| `const std::string & rutaArchivoBase() const` | Devuelve la ruta del archivo base de acciones. |
| `void fijarRutaPerfil(const std::string & ruta)` | Guarda la ruta del archivo de perfil de usuario. |
| `const std::string & rutaPerfil() const` | Devuelve la ruta del archivo de perfil de usuario. |
| `bool aplicarPreset(const std::string & preset)` | Reemplaza las acciones por un conjunto predefinido según `preset` (`fps`, `platformer2d`/`plataformas2d`/`2d` o `topdown`/`top_down`), con bindings de teclado, mouse, gamepad y táctil, y lo fija como base. Devuelve `false` si el preset no se reconoce. |
| `nlohmann::json aJson() const` | Serializa las acciones a un objeto JSON con `version` y una lista `acciones` que incluye nombre, tipo y bindings de cada una. |
| `bool desdeJson(const nlohmann::json & j,bool actualizarBase=false)` | Carga las acciones desde un objeto JSON, omitiendo entradas sin nombre o bindings sin código y usando valores por defecto para campos ausentes; si `actualizarBase` es `true` también actualiza la base. Devuelve `false` si falta la lista `acciones`. |
| `std::string serializarJson() const` | Devuelve las acciones serializadas como texto JSON con sangría de 2 espacios. |
| `bool deserializarJson(const std::string & texto,bool actualizarBase=false)` | Interpreta `texto` como JSON y carga las acciones con `desdeJson`; devuelve `false` si el texto no es JSON válido o no tiene el formato esperado. |
| `bool cargarDesdeArchivo(const std::string & ruta,bool esBase=true)` | Lee y carga las acciones desde el archivo `ruta`; si `esBase` es `true` las fija como base y recuerda la ruta. Devuelve `false` si el archivo no se abre o el contenido no es válido. |
| `bool guardarEnArchivo(const std::string & ruta) const` | Escribe las acciones en JSON a un archivo temporal `.tmp` junto a `ruta` y lo renombra al destino (o lo copia si el renombrado falla), creando las carpetas necesarias. Devuelve `false` si la ruta está vacía o falla la escritura. |
| `bool guardarPerfil(const std::string & rutaOpcional="") const` | Guarda las acciones en `rutaOpcional`, o si está vacía en la ruta de perfil, o en la del archivo base. Devuelve `false` si no hay ninguna ruta disponible o falla la escritura. |
| `template<typename Fuente> ValorAccionEvaluada evaluar(const AccionJuego & accion,const Fuente & fuente) const` | Evalúa una acción consultando a `fuente` el estado de cada binding, aplica zonas muertas (normalizando los ejes de gamepad) y escalas, y acumula por componente. Para `Digital` devuelve activa si algún binding digital lo está; `Eje1D` se limita a [-1, 1] y `Eje2D` se normaliza si su magnitud supera 1. |

### Funciones libres e internas

| Función | Descripción |
|---|---|
| `inline std::string aMinusculas(const std::string & texto)` | Devuelve una copia de `texto` con todos los caracteres convertidos a minúsculas. |
| `inline std::string aMayusculas(const std::string & texto)` | Devuelve una copia de `texto` con todos los caracteres convertidos a mayúsculas. |
| `inline const char * nombreTipoAccion(TipoAccionJuego tipo)` | Devuelve el nombre textual del tipo de acción: `digital`, `eje1d` o `eje2d`. |
| `inline bool tipoAccionDesdeNombre(const std::string & texto,TipoAccionJuego & out)` | Interpreta un nombre de tipo de acción sin distinguir mayúsculas (acepta alias como `button`, `axis1d` o `2d`) y lo escribe en `out`. Devuelve `false` si el nombre no se reconoce. |
| `inline const char * nombreDispositivoEntrada(DispositivoEntrada disp)` | Devuelve el nombre textual del dispositivo: `teclado`, `mouse_boton`, `mouse_eje`, `gamepad_boton`, `gamepad_eje` o `tactil_virtual`. |
| `inline bool dispositivoEntradaDesdeNombre(const std::string & texto,DispositivoEntrada & out)` | Interpreta un nombre de dispositivo sin distinguir mayúsculas (acepta alias en inglés como `keyboard`, `mouse`, `gamepad` o `touch`) y lo escribe en `out`. Devuelve `false` si no se reconoce. |

## [`Input/AtajosEditor.h`](../../FunshiEngineGL/src/Input/AtajosEditor.h)

### Funciones libres e internas

| Función | Descripción |
|---|---|
| `inline bool debeGuardar(bool campoDeTextoActivo)` | Indica si el atajo de guardar del editor debe ejecutarse; devuelve siempre `true`, haya o no un campo de texto activo. |
| `inline bool cedeAlCampoDeTexto(bool campoDeTextoActivo)` | Indica si los atajos de deshacer y rehacer deben cederse al campo de texto; devuelve `true` cuando hay un campo de texto activo. |

## [`Input/EditorInput.h`](../../FunshiEngineGL/src/Input/EditorInput.h)

### `class EditorInput`

Gestor de la entrada del editor sobre GLFW: traduce eventos de teclado, mouse y rueda en acciones del editor (atajos configurables, gizmo, deshacer, selección, simulación), mantiene el estado de las teclas de movimiento de la cámara y la navegación con clic derecho, órbita y paneo, y reenvía la entrada a los scripts. Consulta a un `IEstadoInterfaz` para saber si el teclado o el mouse pertenecen a un widget; existe una única instancia, a la que redirigen los callbacks estáticos.

| Función | Descripción |
|---|---|
| `EditorInput(GameScene * escena,ApplicationStateMachine * maquina,OrquestadorEstadoGUI * orquestador,IEstadoInterfaz * estadoInterfaz=nullptr)` | Guarda la escena, la máquina de estados, el orquestador y la interfaz opcional, y registra la instancia como destino de los callbacks estáticos. |
| `~EditorInput()` | Anula el puntero a la instancia global si apunta a este objeto. |
| `void registrarCallbacks(GLFWwindow * window)` | Registra en la ventana GLFW los callbacks estáticos de teclado, posición del cursor, botones del mouse y rueda. Debe llamarse antes de inicializar el backend GLFW de ImGui para que este los encadene. |
| `void aplicarMovimiento(float deltaTime)` | Traza el estado de captura de teclado y, si se está en el editor fuera del modo juego, sin captura de teclado, sin órbita y con la interfaz oculta o el clic derecho sostenido, mueve la cámara del viewport según las teclas activas. Combina las direcciones en un vector normalizado (en 2D, adelante y atrás mueven en Y) y lo escala por `deltaTime` y la sensibilidad de movimiento. |
| `void aplicarModoCursor(GLFWwindow * window)` | Calcula si el cursor debe ocultarse (scripts que lo bloquean en juego, navegación con clic derecho o cursor libre con la interfaz oculta) y aplica `GLFW_CURSOR_DISABLED` o `GLFW_CURSOR_NORMAL`; al cambiar de modo descarta los deltas acumulados. En juego también lee el gamepad 1 y lo reenvía a los scripts. |
| `void descartarDeltaLook()` | Marca el próximo evento de mouse como inicial para que no genere desplazamiento de la mirada. |
| `void setAccionGuardar(std::function<void ()> accion)` | Guarda la función que se ejecuta con el atajo de guardar el proyecto. |
| `void setEnEspacioEscena(std::function<bool ()> consulta)` | Guarda la función que indica si el editor está en el espacio de trabajo Escena; sin ella se asume que sí. |
| `void setModoSoloJuego(bool activo)` | Activa o desactiva el modo solo juego, en el que se ignoran todos los atajos del editor y las teclas solo se reenvían a los scripts. |
| `bool esModoSoloJuego() const` | Devuelve `true` si el modo solo juego está activo. |
| `void setMapaAtajos(const MapaAtajosEditor & mapa)` | Reemplaza el mapa de atajos del editor y suelta todas las teclas de movimiento de la cámara. |
| `const MapaAtajosEditor & getMapaAtajos() const` | Devuelve el mapa de atajos del editor en uso. |
| `void deshacer()` | Deshace el último comando del editor y muestra en la barra de estado qué se deshizo o que no había nada que deshacer; no hace nada en modo juego. |
| `void rehacer()` | Rehace el último comando deshecho y muestra en la barra de estado qué se rehízo o que no había nada que rehacer; no hace nada en modo juego. |
| `void eliminarSeleccion()` | Borra la selección mediante comandos deshacibles: con el pincel de tilemap activo y celdas seleccionadas borra esos tiles; si no, elimina los objetos seleccionados sin sus descendientes (agrupados en un `ComandoAgrupado` si son varios) y avisa en la barra de estado. No hace nada en modo juego. |
| `void seleccionarAnterior()` | Selecciona el objeto visible anterior al seleccionado en el árbol de jerarquía; no hace nada en modo juego. |
| `void seleccionarTodo()` | Selecciona todos los objetos visibles del árbol de jerarquía excepto la raíz; no hace nada en modo juego. |
| `EstadoOrbita estadoOrbita() const` | Devuelve un `EstadoOrbita` con la órbita activa, el radio actual y los radios mínimo y máximo de `CameraComponent`. |
| `static void teclado_callback(GLFWwindow * window,int key,int scancode,int action,int mods)` | Callback estático de teclado de GLFW: reenvía el evento a `onKey` de la instancia activa, si existe. |
| `static void mouse_callback(GLFWwindow * window,double xpos,double ypos)` | Callback estático de posición del cursor de GLFW: reenvía el evento a `onMouse` de la instancia activa. |
| `static void mouse_button_callback(GLFWwindow * window,int button,int action,int mods)` | Callback estático de botones del mouse de GLFW: reenvía el evento a `onMouseButton` de la instancia activa. |
| `static void scroll_callback(GLFWwindow * window,double xoffset,double yoffset)` | Callback estático de la rueda del mouse de GLFW: reenvía el evento a `onScroll` de la instancia activa. |
| `void onKey(GLFWwindow * window,int key,int scancode,int action,int mods)` | Procesa una tecla: la reenvía a los scripts y, fuera del modo solo juego, resuelve según el mapa de atajos Escape, cursor libre, guardar, deshacer, rehacer, eliminar, seleccionar, teclas de simulación, guías de eje, alternar interfaz y operación o espacio del gizmo. Además registra las teclas de movimiento de la cámara y ajusta el radio de órbita con adelante y atrás. |
| `void onMouseButton(GLFWwindow * window,int button,int action,int mods)` | Procesa un botón del mouse: en juego, Ctrl más clic derecho libera el cursor; reenvía el botón a los scripts si no está sobre la interfaz nativa; con el botón izquierdo en modo paneo inicia el paneo o, si no hubo arrastre, solicita selección por clic; con el derecho inicia órbita o navegación, y al soltar sin arrastre abre el menú contextual del viewport. |
| `void onMouse(GLFWwindow * window,double xpos,double ypos)` | Procesa el movimiento del cursor: lo reenvía a los scripts en juego o con el cursor capturado, calcula el delta respecto de la posición anterior y, según el estado, panea el plano de vista, orbita la cámara o actualiza su yaw y pitch; en proyectos 2D no rota la cámara. |
| `void onScroll(GLFWwindow * window,double xoffset,double yoffset)` | Procesa la rueda del mouse en el espacio Escena fuera del modo juego: en 2D aplica zoom ortográfico con `Zoom2D` y, durante la órbita, cambia el radio un 1 % por paso y desplaza la cámara sobre la recta del radio. |
| `bool dentroDelEditor() const` | Devuelve `true` si las teclas del editor deben actuar, según el orquestador; sin orquestador, si la máquina de estados está en edición. |
| `bool modoJuegoActivo() const` | Devuelve `true` si el orquestador indica que está activo el modo juego. |
| `bool enEspacioEscena() const` | Devuelve el resultado de la consulta de espacio Escena, o `true` si no se configuró ninguna. |
| `void limpiarMovimientoCamara()` | Marca como sueltas las seis teclas de movimiento de la cámara. |
| `void limpiarNavegacionTransitoria()` | Cancela la navegación en curso: cursor libre, clic derecho, órbita y paneo izquierdo, suelta las teclas de movimiento y descarta el delta de mirada. |
| `bool capturaTeclado() const` | Devuelve `true` si la interfaz inyectada tiene el teclado; sin interfaz devuelve `false`. |
| `bool capturaMouse() const` | Devuelve `true` si la interfaz inyectada tiene el mouse; sin interfaz devuelve `false`. |
| `std::string motivoCaptura() const` | Devuelve el motivo de la captura de teclado informado por la interfaz, o `sin captura` si no hay interfaz. |
| `void trazarCapturaDeTeclado() const` | Escribe en la salida estándar el estado de captura de teclado, su motivo y el estado de la aplicación cuando cambian; los cambios de motivo sin cambio de captura se registran como máximo cada 0,25 s. |

## [`Input/EditorInput.cpp`](../../FunshiEngineGL/src/Input/EditorInput.cpp)

### Funciones libres e internas

| Función | Descripción |
|---|---|
| `std::string nombreDeEstado(const ApplicationStateMachine * appState)` | Devuelve un nombre legible del estado de la máquina de aplicación (`menu`, `edicion`, `depuracion`, `juego` o `salida`), o `desconocido` si el puntero es nulo; se usa en las trazas de captura de teclado. |

## [`Input/EditorInputDetalle.h`](../../FunshiEngineGL/src/Input/EditorInputDetalle.h)

### Funciones libres e internas

| Función | Descripción |
|---|---|
| `void trazarTeclaDescartada(const char * tecla,const std::string & motivo)` | Escribe en la salida estándar que la tecla indicada se descartó y el motivo. |

## [`Input/EstadoOrbita.h`](../../FunshiEngineGL/src/Input/EstadoOrbita.h)

### `struct EstadoOrbita`

Datos de la órbita de la cámara del editor que el input entrega a la GUI: si está activa, el radio actual y los radios mínimo y máximo admitidos.

## [`Input/IEstadoInterfaz.h`](../../FunshiEngineGL/src/Input/IEstadoInterfaz.h)

### `class IEstadoInterfaz`

Interfaz que expone a los módulos de entrada si la interfaz gráfica tiene el teclado o el mouse (campo de texto en edición, popup modal o widget con foco) y el motivo de la captura. Permite a `EditorInput` decidir sin depender de la biblioteca de GUI.

| Función | Descripción |
|---|---|
| `virtual ~IEstadoInterfaz() = default` | Destructor virtual por defecto. |
| `virtual bool capturaTeclado() const = 0` | Método virtual puro que devuelve `true` si la tecla pertenece a un widget de la interfaz y no al editor. |
| `virtual bool capturaMouse() const = 0` | Método virtual puro que devuelve `true` si el clic o la rueda pertenecen a un widget de la interfaz. |
| `virtual std::string motivoCapturaTeclado() const = 0` | Método virtual puro que devuelve un motivo legible de la captura de teclado para el log, o `sin captura` si no la hay. |

## [`Input/InputScripts.h`](../../FunshiEngineGL/src/Input/InputScripts.h)

### `class InputScripts`

Estado de entrada consultable desde los scripts del juego, sin dependencia de GLFW en su interfaz: teclas, botones del mouse y su delta de movimiento, gamepad estándar de 15 botones y 6 ejes, controles táctiles virtuales y toques físicos. Detecta flancos de presión y liberación por cuadro, admite acciones simuladas y evalúa las acciones semánticas de su `MapaAccionesJuego`.

| Función | Descripción |
|---|---|
| `void onKey(int key,int action)` | Registra un evento de tecla con código GLFW: con `action` 1 marca la tecla como sostenida y, si no lo estaba, el flanco de presión y la última tecla pulsada; con 0 la suelta y marca el flanco de liberación. Ignora códigos negativos. |
| `void onMouseMove(double x,double y)` | Acumula el delta del mouse respecto de la posición anterior. La primera posición tras inicializar, o mientras quedan cuadros por ignorar, solo se guarda como referencia. |
| `void inyectarDeltaMouse(float dx,float dy)` | Suma `dx` y `dy` al delta acumulado del mouse sin pasar por la posición del cursor. |
| `void onMouseButton(int button,int action)` | Registra un evento de botón del mouse (0 izquierdo, 1 derecho, 2 medio): actualiza el estado sostenido y los flancos y guarda el nombre como última tecla pulsada. Ignora botones fuera de rango. |
| `void actualizarGamepad(const unsigned char * botones,int numBotones,const float * ejes,int numEjes)` | Actualiza el estado del gamepad a partir de una instantánea de hasta 15 botones y 6 ejes, calculando los flancos de los botones y guardando como última tecla el botón recién pulsado con prefijo `GP_`. |
| `void inyectarTactilVirtual(const std::string & id,float valor)` | Fija el valor de un control táctil virtual; un valor 0 lo elimina. Si pasa de 0 a otro valor, registra el identificador como última tecla pulsada. |
| `void limpiarTactilVirtual()` | Elimina todos los valores de controles táctiles virtuales. |
| `void onToque(int pointerId,int accion,float x,float y)` | Registra un evento de puntero táctil (0 presionar, 1 mover, 2 soltar, 3 cancelar) en la lista de toques activos; un toque presionado y soltado en el mismo cuadro se conserva hasta `avanzarFrame`. |
| `const std::vector<ToqueUI> & toquesActivos() const` | Devuelve la lista de toques físicos activos. |
| `void inyectarAccionSimulada(const std::string & nombre,bool activa,float valorX=1.0f,float valorY=0.0f)` | Inyecta el valor de una acción semántica que tiene prioridad sobre los bindings mientras está activa; si `activa` es `false` y ambos valores son 0, la elimina. |
| `void limpiarAccionesSimuladas()` | Elimina todas las acciones simuladas. |
| `void descartarDeltaMouse()` | Anula el delta acumulado del mouse y hace que la próxima posición se tome solo como referencia. |
| `void avanzarFrame()` | Cierra el cuadro: guarda el estado activo de cada acción para detectar flancos en el siguiente, borra los flancos de teclas, mouse y gamepad, elimina los toques soltados, anula el delta del mouse y la última tecla pulsada. Debe llamarse una vez por cuadro de juego. |
| `bool sostiene(const std::string & tecla) const` | Devuelve `true` si la tecla con ese nombre está sostenida; `false` si el nombre no existe. |
| `bool presionada(const std::string & tecla) const` | Devuelve `true` si la tecla con ese nombre se presionó en este cuadro. |
| `bool soltada(const std::string & tecla) const` | Devuelve `true` si la tecla con ese nombre se soltó en este cuadro. |
| `bool botonMouseSostiene(int boton) const` | Devuelve `true` si el botón del mouse está sostenido; `false` si el índice está fuera de rango. |
| `bool botonMousePresionado(int boton) const` | Devuelve `true` si el botón del mouse se presionó en este cuadro. |
| `bool botonMouseSoltado(int boton) const` | Devuelve `true` si el botón del mouse se soltó en este cuadro. |
| `float deltaMouseX() const` | Devuelve el desplazamiento horizontal del mouse acumulado en el cuadro. |
| `float deltaMouseY() const` | Devuelve el desplazamiento vertical del mouse acumulado en el cuadro. |
| `bool gamepadBotonSostiene(const std::string & nombre) const` | Devuelve `true` si el botón del gamepad con ese nombre (acepta prefijo `GP_` y alias como `RB`, `LB`, `L3`, `R3`) está sostenido. |
| `float gamepadEje(const std::string & nombre) const` | Devuelve el valor del eje del gamepad con ese nombre (acepta prefijo `GP_` y alias como `LX`, `RY`, `LT`, `RT`), o 0 si no se reconoce. |
| `float tactilVirtual(const std::string & id) const` | Devuelve el valor del control táctil virtual, o 0 si no tiene valor. |
| `const std::string & ultimaTeclaPresionada() const` | Devuelve el nombre de la última tecla, botón o control pulsado en el cuadro actual, o una cadena vacía. |
| `MapaAccionesJuego & mapaAcciones()` | Devuelve el mapa de acciones del proyecto para modificarlo. |
| `const MapaAccionesJuego & mapaAcciones() const` | Devuelve el mapa de acciones del proyecto en modo de solo lectura. |
| `bool accionActiva(const std::string & nombre) const` | Devuelve `true` si la acción está activa en este cuadro. |
| `bool accionPresionada(const std::string & nombre) const` | Devuelve `true` si la acción pasó a estar activa en este cuadro respecto del anterior. |
| `bool accionSoltada(const std::string & nombre) const` | Devuelve `true` si la acción dejó de estar activa en este cuadro respecto del anterior. |
| `float accionValor(const std::string & nombre) const` | Devuelve el valor X de la acción (1 o 0 para digitales, valor del eje para `Eje1D`). |
| `void accionEje2D(const std::string & nombre,float & outX,float & outY) const` | Escribe en `outX` y `outY` los componentes del valor de la acción. |
| `void fijarCursorBloqueado(bool bloqueado)` | Registra si los scripts piden capturar el cursor; al activarlo descarta el delta acumulado e ignora el movimiento de los 3 cuadros siguientes. |
| `bool cursorBloqueado() const` | Devuelve `true` si los scripts pidieron capturar el cursor. |
| `static int codigoDe(const std::string & tecla)` | Devuelve el código de tecla GLFW para un nombre de tecla (un dígito suelto también se acepta), o -1 si el nombre no existe. |
| `static std::string nombreDe(int codigo)` | Devuelve el nombre de tecla correspondiente a un código GLFW, o una cadena vacía si no está en la tabla. |
| `void reset()` | Restablece el estado transitorio completo (teclas, botones, ejes, táctiles, toques, acciones simuladas, flancos, cursor y deltas), conservando el mapa de acciones. |
| `ValorAccionEvaluada evaluarAccionInterna(const std::string & nombre) const` | Evalúa una acción por nombre: si hay una acción simulada activa devuelve su valor; si no, la busca en el mapa y la evalúa con un adaptador sobre el estado actual. Devuelve un valor inactivo si la acción no existe. |
| `static int indiceMouseBoton(const std::string & codigo)` | Convierte un código de botón del mouse (`MOUSE_LEFT`, `LEFT`, `0`, `MOUSE_<n>`, etc.) en su índice, o -1 si no es válido. |
| `static int indiceGamepadBoton(const std::string & codigo)` | Convierte un nombre de botón de gamepad, con prefijo `GP_` y alias opcionales, en su índice de 0 a 14, o -1 si no se reconoce. |
| `static int indiceGamepadEje(const std::string & codigo)` | Convierte un nombre de eje de gamepad, con prefijo `GP_` y alias opcionales, en su índice de 0 a 5, o -1 si no se reconoce. |

### `struct InputScripts::ToqueUI`

Toque físico activo para la interfaz: identificador del puntero, posición y si está mantenido, se presionó en este cuadro o se soltó en este cuadro.

### `struct InputScripts::EstadoBoton`

Estado de un botón o tecla: si está sostenido y si en este cuadro tuvo flanco de presión o de liberación.

### `struct InputScripts::AccionSimulada`

Valor inyectado de una acción simulada: si está activa y sus componentes X e Y.

## [`Input/InputScripts.cpp`](../../FunshiEngineGL/src/Input/InputScripts.cpp)

### `struct InputScripts::evaluarAccionInterna::FuenteInput`

Adaptador local de `evaluarAccionInterna` que expone el estado de un `InputScripts` con la interfaz de fuente que espera `MapaAccionesJuego::evaluar`: teclas, botones y ejes de mouse y gamepad y controles táctiles virtuales.

| Función | Descripción |
|---|---|
| `bool teclaActiva(const std::string & codigo) const` | Devuelve si la tecla con ese nombre está sostenida. |
| `bool mouseBotonActivo(const std::string & codigo) const` | Devuelve si el botón del mouse indicado por el código está sostenido. |
| `float mouseEjeValor(const std::string & codigo) const` | Devuelve el delta horizontal del mouse para `MOUSE_X`, `DELTA_X` o `X`, el vertical para `MOUSE_Y`, `DELTA_Y` o `Y`, y 0 para cualquier otro código. |
| `bool gamepadBotonActivo(const std::string & codigo) const` | Devuelve si el botón del gamepad con ese nombre está sostenido. |
| `float gamepadEjeValor(const std::string & codigo) const` | Devuelve el valor del eje del gamepad con ese nombre. |
| `float tactilVirtualValor(const std::string & codigo) const` | Devuelve el valor del control táctil virtual con ese identificador. |

### Funciones libres e internas

| Función | Descripción |
|---|---|
| `const std::unordered_map<std::string,int> & tablaTeclas()` | Devuelve la tabla estática que asocia nombres de teclas (letras, `SPACE`, flechas, teclas de función, teclado numérico, modificadores y dígitos `D0` a `D9`) con sus códigos de tecla de GLFW. |
| `const std::unordered_map<int,std::string> & tablaCodigosATecla()` | Devuelve la tabla estática inversa de `tablaTeclas`, de código de tecla a nombre, construida la primera vez que se usa. |
| `std::string normalizarCodigo(const std::string & codigo)` | Devuelve una copia del código con todos los caracteres en mayúsculas. |
| `std::string nombreBotonMouse(int button)` | Devuelve el nombre de un botón del mouse: `MOUSE_LEFT`, `MOUSE_RIGHT`, `MOUSE_MIDDLE` o `MOUSE_<n>` para los demás. |
