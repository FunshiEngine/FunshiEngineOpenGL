# Referencia de API — Control

**Español** · [English](Control.en.md) · [Português](Control.pt.md) · [Русский](Control.ru.md) · [Deutsch](Control.de.md) · [日本語](Control.ja.md)

Canal de control local del editor para herramientas externas como la CLI. Recibe pedidos JSON autenticados con token por un socket UDP en loopback, los interpreta según el protocolo versionado y los ejecuta en el hilo principal sobre el orquestador de estados y el input de los scripts (Play, Depuración, pausa, avance de cuadros, teclas, ratón, consola, estadísticas y capturas de pantalla).

Cada archivo de `FunshiEngineGL/src/` aparece con sus clases, structs, uniones y enums; debajo de cada tipo, una tabla con todas sus funciones miembro. Las funciones que no pertenecen a un tipo (libres, de un namespace o internas del archivo) se listan al final de cada archivo.

## [`Control/AccionesControlEditor.h`](../../FunshiEngineGL/src/Control/AccionesControlEditor.h)

### `class ControlEditor::AccionesControlEditor`

Ejecutor de los comandos del canal de control sobre el editor: estado, Play, Depuración, pausa, reanudación, detención, reinicio, avance de N cuadros, inyección de teclas y ratón en el `InputScripts` de la escena, lectura de la consola de diagnósticos y estadísticas. Usa el `OrquestadorEstadoGUI` con las mismas transiciones que los atajos del editor y corre en el hilo principal; lo usa `PuenteControlEditor`.

| Función | Descripción |
|---|---|
| `explicit AccionesControlEditor(Destinos destinos)` | Guarda las dependencias recibidas y registra la hora actual como inicio de la sesión, usada para filtrar la consola. |
| `Resultado ejecutar(const Pedido & pedido,nlohmann::json & resultado,std::string & codigo,std::string & mensaje)` | Despacha el comando del pedido a la acción correspondiente y llena `resultado`, o `codigo` y `mensaje` en caso de error. Devuelve `Error` con `unavailable` si no hay orquestador, `busy` si hay un avance en curso (salvo para `console`), `unknown_command` si el comando no existe, y `Diferido` para `step`. |
| `void alComenzarCuadro()` | Al inicio de un cuadro posterior a uno en que la simulación corrió, suelta la tecla de pulsación breve activa o pulsa la siguiente de la cola, y libera las teclas y botones de ratón pendientes de soltar que no estén mantenidos. |
| `bool alTerminarCuadro(bool & ok,nlohmann::json & resultado,std::string & codigo,std::string & mensaje)` | Incrementa el contador de cuadros, actualiza las marcas de tiempo de inicio de simulación y descarta el input inyectado si no se simula. Si hay un avance en curso, descuenta un cuadro cuando la simulación corrió y, al completarse o detenerse la simulación, vuelve a pausar si correspondía, llena la respuesta y devuelve `true`; en otro caso devuelve `false`. |
| `bool avanceEnCurso() const` | Indica si quedan cuadros por avanzar de un comando `step`. |
| `std::uint64_t cuadro() const` | Devuelve el número de cuadros transcurridos desde la creación. |
| `std::string estado() const` | Devuelve el estado del editor como texto: `"menu"` sin orquestador o con el menú visible, `"playing"` en modo juego, `"debugging"` en depuración y `"editing"` en el resto de los casos. |
| `nlohmann::json resumenEstado() const` | Devuelve un objeto JSON con el estado, si la simulación está pausada, el proyecto, la escena, el número de cuadro, si hay un avance en curso y los nombres de las teclas mantenidas. |
| `bool enSimulacion() const` | Indica si el orquestador existe y hay una simulación en curso. |
| `std::string ahora() const` | Devuelve la hora UTC actual en formato ISO 8601 con milisegundos (`AAAA-MM-DDTHH:MM:SS.mmmZ`), o la que entrega `Destinos::ahoraUtc` si está definida. Devuelve una cadena vacía si la conversión a UTC falla. |
| `bool pausada() const` | Indica si el orquestador existe y la simulación está pausada. |
| `InputScripts * input() const` | Devuelve el `InputScripts` de la escena actual, o `nullptr` si no hay función de acceso o la escena no lo tiene. |
| `void olvidarInput()` | Vacía el estado completo de input inyectado: teclas mantenidas, teclas y botones por soltar, cola de pulsaciones breves y tecla breve activa. |
| `Resultado iniciar(bool juego,nlohmann::json & resultado,std::string & codigo,std::string & mensaje)` | Inicia el modo Juego (`juego` verdadero) o Depuración a través del orquestador si no hay una simulación en curso, descartando el input inyectado. Devuelve `Error` con `not_in_editor` si el menú está visible; si no, el resumen de estado con `changed`. |
| `Resultado fijarPausa(bool pausar,nlohmann::json & resultado,std::string & codigo,std::string & mensaje)` | Pausa o reanuda la simulación según `pausar`, alternando la pausa del orquestador solo si el estado actual difiere. Devuelve `Error` con `not_simulating` si no hay simulación; si no, el resumen de estado con `changed`. |
| `Resultado detener(nlohmann::json & resultado)` | Detiene la simulación si está en curso, descarta el input inyectado y devuelve el resumen de estado con `changed`. |
| `Resultado reiniciar(nlohmann::json & resultado,std::string & codigo,std::string & mensaje)` | Reinicia la simulación en curso a través del orquestador y descarta el input inyectado. Devuelve `Error` con `not_simulating` si no hay simulación. |
| `Resultado avanzar(const nlohmann::json & args,std::string & codigo,std::string & mensaje)` | Programa el avance de `frames` cuadros (1 por defecto, máximo 10000); si la simulación estaba pausada la reanuda y marca que debe volver a pausarse al terminar. Devuelve `Diferido`, o `Error` con `not_simulating` o `invalid_args`. |
| `Resultado teclas(const nlohmann::json & args,nlohmann::json & resultado,std::string & codigo,std::string & mensaje)` | Inyecta teclas en el `InputScripts` de la escena: suelta todas (`releaseAll`), suelta las de `release`, pulsa y mantiene las de `hold` y encola las de `tap` para pulsarlas y soltarlas en cuadros sucesivos. Valida todos los nombres antes de aplicar cambios y devuelve el resumen de estado con `queuedTaps`, o `Error` (`not_simulating`, `unavailable`, `invalid_args`, `invalid_key`). |
| `Resultado mouse(const nlohmann::json & args,nlohmann::json & resultado,std::string & codigo,std::string & mensaje)` | Inyecta movimiento y botones de ratón en el `InputScripts`: posición absoluta (`x`, `y`) o el centro de un widget de Canvas (`widget`), desplazamiento relativo (`dx`, `dy`) y botón con acción `press`, `release`, `click` o `hover`. Los clics se sueltan en el cuadro siguiente; devuelve el resumen de estado o `Error` (`not_simulating`, `unavailable`, `invalid_args`, `widget_not_found`). |
| `Resultado consola(const nlohmann::json & args,nlohmann::json & resultado,std::string & codigo,std::string & mensaje)` | Devuelve hasta `limit` líneas (50 por defecto, máximo 500) del registro de diagnósticos en orden cronológico, filtradas por instante de inicio (`since`: `play`, `session` o `all`), módulo (`Script` por defecto, vacío para todos) y texto contenido. Devuelve `Error` con `invalid_args` si `limit` o `since` no son válidos. |

### `struct ControlEditor::AccionesControlEditor::Destinos`

Conjunto de dependencias que recibe `AccionesControlEditor`: puntero al orquestador de estados y funciones para obtener el input de scripts, el proyecto y la escena actuales, los últimos eventos de diagnóstico, la hora UTC, mover el cursor de la ventana, emitir botones de ratón en la ventana y resolver el centro de un widget de los Canvas por nombre.

### `enum ControlEditor::AccionesControlEditor::Resultado`

Resultado de ejecutar un pedido: `Listo` (respuesta inmediata), `Error` (con código y mensaje) o `Diferido` (la respuesta llega al terminar un avance de cuadros).

## [`Control/AccionesControlEditor.cpp`](../../FunshiEngineGL/src/Control/AccionesControlEditor.cpp)

### Funciones libres e internas

| Función | Descripción |
|---|---|
| `std::string enMayusculas(std::string texto)` | Devuelve una copia de `texto` con todos sus caracteres convertidos a mayúsculas. |
| `std::string nombreNivel(NivelDiagnostico nivel)` | Devuelve el nombre en inglés del nivel de diagnóstico (`"debug"`, `"info"`, `"warning"`, `"error"` o `"critical"`), o `"info"` si el valor no es reconocido. |
| `bool leerNombres(const nlohmann::json & args,const char * campo,std::vector<std::string> & salida)` | Llena `salida` con los nombres de tecla del argumento `campo` de `args`, que puede ser un texto o un array de textos. Devuelve `true` si el campo falta o es nulo, y `false` si algún elemento no es texto. |
| `int botonDe(const nlohmann::json & valor)` | Convierte un valor JSON en el índice de botón del ratón: un entero de 0 a 7 o un nombre (`left`/`izquierdo` = 0, `right`/`derecho` = 1, `middle`/`medio` = 2, sin distinguir mayúsculas). Devuelve -1 si el valor no es válido. |

## [`Control/EstadisticasControl.h`](../../FunshiEngineGL/src/Control/EstadisticasControl.h)

### Funciones libres e internas

| Función | Descripción |
|---|---|
| `nlohmann::json cuadroJson(const Rendering::EstadisticasCuadro & c)` | Convierte las estadísticas de un cuadro en un objeto JSON con claves en inglés: llamadas de dibujo, triángulos, objetos dibujados, descartes por motivo, instancias, lotes estáticos, impostores, clústeres, pasadas de sombra, tiempos en milisegundos y contadores de física. |
| `nlohmann::json estadisticasJson(const Rendering::Estadisticas & e)` | Construye el resultado del comando `stats`: capacidades gráficas (versión de GL, GLES, compute, draw indirect, multi-draw, lectura asíncrona), el último cuadro, el promedio, la cantidad de cuadros promediados y el total de cuadros. |

## [`Control/ProtocoloControl.h`](../../FunshiEngineGL/src/Control/ProtocoloControl.h)

### `struct ControlEditor::Pedido`

Pedido de control ya interpretado: identificador, nombre del comando y objeto JSON de argumentos.

### Funciones libres e internas

| Función | Descripción |
|---|---|
| `bool interpretarPedido(const std::string & texto,const std::string & tokenEsperado,Pedido & pedido,std::string & codigo,std::string & mensaje)` | Interpreta el texto recibido como pedido JSON y llena `pedido`. Devuelve `false` con el código `invalid_request` (tamaño excedido, falta `cmd` o `args` no es objeto), `invalid_json`, `unauthorized` (token ausente o distinto) o `unsupported_version`; el `id` queda cargado aunque falle. |
| `std::string respuestaOk(const std::string & id,const nlohmann::json & resultado)` | Serializa una respuesta exitosa con `version`, `id`, `ok` verdadero y `result` (un objeto vacío si `resultado` es nulo). |
| `std::string respuestaError(const std::string & id,const std::string & codigo,const std::string & mensaje)` | Serializa una respuesta de error con `version`, `id`, `ok` falso y el objeto `error` con `code` y `message`. |
| `std::string generarToken()` | Genera un token aleatorio de 128 bits con `std::random_device` y lo devuelve como 32 caracteres hexadecimales. |
| `bool tokensIguales(const std::string & a,const std::string & b)` | Compara dos tokens en tiempo constante respecto del contenido, recorriendo todos los bytes; devuelve `false` si las longitudes difieren. |

## [`Control/ProtocoloControl.cpp`](../../FunshiEngineGL/src/Control/ProtocoloControl.cpp)

### Funciones libres e internas

| Función | Descripción |
|---|---|
| `std::string idDe(const nlohmann::json & j)` | Devuelve el campo `id` de un pedido JSON como texto, convirtiendo los enteros a cadena; devuelve una cadena vacía si no es un objeto o el campo falta o tiene otro tipo. |
| `nlohmann::json base(const std::string & id)` | Crea el objeto JSON base de una respuesta con `version` igual a `kVersionProtocolo` y el `id` dado. |

## [`Control/PuenteControlEditor.h`](../../FunshiEngineGL/src/Control/PuenteControlEditor.h)

### `class ControlEditor::PuenteControlEditor`

Puente del canal de control: abre un socket UDP en 127.0.0.1 con puerto asignado por el sistema y token aleatorio, publica ambos en un archivo de registro y atiende por cuadro los pedidos recibidos delegándolos en `AccionesControlEditor`. Además resuelve el comando `screenshot`, que guarda la ventana como PNG al final del cuadro; corre en el hilo principal.

| Función | Descripción |
|---|---|
| `explicit PuenteControlEditor(AccionesControlEditor & acciones)` | Guarda la referencia a las acciones y reserva el búfer de recepción con capacidad para un mensaje de tamaño máximo. |
| `~PuenteControlEditor()` | Cierra el canal mediante `cerrar`. |
| `PuenteControlEditor(const PuenteControlEditor &) = delete` | Constructor de copia eliminado: `PuenteControlEditor` no se puede copiar. |
| `PuenteControlEditor & operator =(const PuenteControlEditor &) = delete` | Operador de asignación por copia eliminado: `PuenteControlEditor` no se puede copiar. |
| `bool abrir(const std::string & archivoRegistro,const std::string & versionMotor,std::string & error)` | Cierra cualquier canal previo, abre el socket en loopback, genera el token y publica en `archivoRegistro` un JSON con herramienta, protocolo, host, puerto, token, PID y `versionMotor`. Devuelve `false` con el motivo en `error` si la ruta está vacía o falla el socket o la escritura. |
| `void cerrar()` | Responde con `editor_closing` a las capturas y al avance pendientes, borra el archivo de registro si sigue siendo el de este proceso, cierra el socket y limpia el token. No hace nada si ya está cerrado. |
| `bool abierto() const` | Indica si el socket del canal está abierto. |
| `std::uint16_t puerto() const` | Devuelve el puerto local UDP asignado al socket. |
| `const std::string & token() const` | Devuelve el token de autenticación del canal. |
| `const std::string & archivoRegistro() const` | Devuelve la ruta del archivo de registro publicado. |
| `void alComenzarCuadro()` | Notifica el inicio de cuadro a las acciones y, si el socket está abierto, lee sin bloquear hasta 64 datagramas y atiende cada uno. |
| `void alTerminarCuadro(const LectorVentana & leerVentana)` | Lee la ventana con `leerVentana` y guarda las capturas pendientes como PNG, respondiendo a cada pedido con el resultado o con `capture_failed`. Luego notifica el fin de cuadro a las acciones y, si terminó un avance en curso, envía su respuesta. |
| `static bool guardarPng(const std::string & ruta,int ancho,int alto,const std::vector<unsigned char> & rgba,std::string & error)` | Codifica los píxeles RGBA8 (fila 0 abajo) como PNG invertido verticalmente con miniz, crea la carpeta de destino y escribe el archivo en `ruta`. Devuelve `false` con el motivo en `error` si la imagen está vacía o falla la codificación o la escritura. |
| `void atender(const std::string & texto,const FunshiRed::DireccionUdp & origen)` | Interpreta un datagrama y lo atiende: ignora en silencio los pedidos no autorizados, responde a los inválidos con error, encola los `screenshot` con ruta absoluta y delega el resto en `AccionesControlEditor`, guardando el destino si la respuesta es diferida. |
| `void enviar(const FunshiRed::DireccionUdp & destino,const std::string & texto) const` | Envía `texto` al destino si el socket está abierto; si supera el tamaño máximo de mensaje envía en su lugar un error `response_too_large`. |
| `void borrarRegistro()` | Borra el archivo de registro solo si su token coincide con el de este proceso y olvida la ruta. |

### `struct ControlEditor::PuenteControlEditor::Destino`

Dirección UDP e `id` de pedido a los que se envía una respuesta en espera.

### `struct ControlEditor::PuenteControlEditor::Captura`

Pedido de captura de pantalla en espera: destino de la respuesta y ruta absoluta del PNG.

## [`Control/PuenteControlEditor.cpp`](../../FunshiEngineGL/src/Control/PuenteControlEditor.cpp)

### Funciones libres e internas

| Función | Descripción |
|---|---|
| `long idProceso()` | Devuelve el identificador del proceso actual (`_getpid` en Windows, `getpid` en el resto). |
| `bool escribirRegistro(const std::string & archivo,const nlohmann::json & j,std::string & error)` | Escribe `j` en `archivo` de forma atómica: crea la carpeta, escribe un temporal `.tmp` con permisos de lectura y escritura solo para el dueño y lo renombra sobre el destino. Devuelve `false` con el motivo en `error` si falla algún paso. |
