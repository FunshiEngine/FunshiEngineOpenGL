# Referencia de API — Red

**Español** · [English](Red.en.md) · [Português](Red.pt.md) · [Русский](Red.ru.md) · [Deutsch](Red.de.md) · [日本語](Red.ja.md)

Subsistema multijugador del motor sobre UDP. Define el formato binario de los paquetes y la sesión `SesionRed` (servidor autoritativo o cliente con saludo por desafío, canales confiable y no confiable, ACK, retransmisión, ping y tiempo de espera), y sobre ella la API de red para scripts `RedScripts`, con mensajes tipados, canales en orden, mensajes partidos, avisos a oyentes y cambio de escena sincronizado.

Cada archivo de `FunshiEngineGL/src/` aparece con sus clases, structs, uniones y enums; debajo de cada tipo, una tabla con todas sus funciones miembro. Las funciones que no pertenecen a un tipo (libres, de un namespace o internas del archivo) se listan al final de cada archivo.

## [`Red/ProtocoloRed.h`](../../FunshiEngineGL/src/Red/ProtocoloRed.h)

### `enum FunshiRed::TipoPaquete`

Tipo de paquete del protocolo UDP: saludo (`HandshakeReq`, `Desafio`, `Respuesta`, `HandshakeAck`, `Rechazo`), datos (`DatosUnreliable`, `DatosReliable`), confirmación (`Ack`), latido (`Ping`, `Pong`) y `Desconexion`.

### `enum FunshiRed::MotivoRed`

Motivo por el que se cerró o no se pudo abrir una conexión, como cierre del otro lado o local, falta de respuesta, servidor lleno, versión o juego distinto, clave incorrecta, envío confiable perdido, rechazo o expulsión por el servidor, nombre no resuelto o entrada no completada. Viaja en el campo `ack` de un paquete `Rechazo` o `Desconexion` y queda disponible para los scripts.

### `struct FunshiRed::CabeceraPaquete`

Cabecera de 14 bytes de cada paquete: número mágico `FNSH`, tipo, byte de canal (bit 0 confiable, bit 1 mensaje de la API de scripts), número de secuencia, campo `ack`, id del peer y tamaño de la carga útil.

### Funciones libres e internas

| Función | Descripción |
|---|---|
| `int codificarPaquete(const CabeceraPaquete & cab,const void * payload,std::uint8_t * outBuf,int maxOut)` | Serializa en little-endian la cabecera y copia la carga útil en `outBuf`. Devuelve los bytes escritos, o 0 si el buffer es nulo, la carga supera el máximo o no entra en `maxOut`. |
| `bool decodificarPaquete(const std::uint8_t * buf,int tam,CabeceraPaquete & outCab,const std::uint8_t * & outPayload)` | Lee la cabecera de `buf`, valida el número mágico y que el tamaño declarado de la carga entre en el máximo y en `tam`, y apunta `outPayload` a la carga (o `nullptr` si está vacía). Devuelve `false` si el paquete no es válido. |
| `inline void escribirU16(std::uint8_t * p,std::uint16_t v)` | Escribe un entero de 16 bits en little-endian en `p`. |
| `inline void escribirU32(std::uint8_t * p,std::uint32_t v)` | Escribe un entero de 32 bits en little-endian en `p`. |
| `inline void escribirU64(std::uint8_t * p,std::uint64_t v)` | Escribe un entero de 64 bits en little-endian en `p`. |
| `inline std::uint16_t leerU16(const std::uint8_t * p)` | Lee y devuelve un entero de 16 bits little-endian desde `p`. |
| `inline std::uint32_t leerU32(const std::uint8_t * p)` | Lee y devuelve un entero de 32 bits little-endian desde `p`. |
| `inline std::uint64_t leerU64(const std::uint8_t * p)` | Lee y devuelve un entero de 64 bits little-endian desde `p`. |
| `std::uint64_t sipHash24(const std::uint8_t clave[16],const void * datos,std::size_t tam)` | Calcula el resumen SipHash-2-4 de 64 bits de `tam` bytes de `datos` con la clave de 16 bytes. Se usa para los desafíos del saludo y la prueba de clave; no cifra. |
| `inline bool seqEsMasReciente(std::uint16_t a,std::uint16_t b)` | Devuelve `true` si la secuencia `a` es posterior a `b` considerando el desborde circular de 16 bits. |

## [`Red/ProtocoloRed.cpp`](../../FunshiEngineGL/src/Red/ProtocoloRed.cpp)

### Funciones libres e internas

| Función | Descripción |
|---|---|
| `inline std::uint64_t rotl(std::uint64_t x,int b)` | Devuelve `x` rotado `b` bits a la izquierda. |
| `inline void ronda(std::uint64_t & v0,std::uint64_t & v1,std::uint64_t & v2,std::uint64_t & v3)` | Aplica una ronda SipRound de SipHash sobre los cuatro estados `v0` a `v3`, modificándolos en el lugar. |

## [`Red/RedScripts.h`](../../FunshiEngineGL/src/Red/RedScripts.h)

### `enum FunshiRed::CanalRed`

Canal de un mensaje tipado: `NoConfiable` (puede perderse y solo se entrega el más nuevo de cada jugador), `Confiable` (llega siempre, en cualquier orden) o `EnOrden` (llega siempre y en el orden de envío).

### `enum FunshiRed::AvisoRed`

Aviso que reciben los oyentes de `RedScripts`: entrada y salida de jugadores en el servidor (`ConectarJugador`, `DesconectarJugador`, `PedirEntrada`), conexión, fallo o pérdida en el cliente (`Conectarse`, `FallarConexion`, `PerderConexion`), llegada de un mensaje (`Recibir`) y escena cargada en todos (`EscenaListaEnTodos`).

### `enum FunshiRed::EstadoRed`

Estado de la API de red de scripts: `Desconectado`, `Servidor`, `Conectando` (resolviendo el nombre, saludando o esperando la aprobación) o `Conectado`.

### `struct FunshiRed::DatosAvisoRed`

Datos que recibe un oyente de red: el aviso, el jugador, el motivo, el tipo, los bytes y el canal de un mensaje, el texto enviado al pedir entrada o el nombre de la escena, y `aceptar`, que el oyente de `PedirEntrada` pone en `false` para rechazar. Los punteros valen solo durante la llamada.

### `struct FunshiRed::OpcionesServidorRed`

Opciones al iniciar un servidor: clave de partida (vacía = sin clave), identificador de juego, IP de escucha y si el servidor tiene jugador local (id 0).

### `struct FunshiRed::OpcionesConexionRed`

Opciones al conectarse como cliente: clave de partida, texto de entrada para el servidor (por ejemplo el nombre del jugador) e identificador de juego.

### `class FunshiRed::RedScripts`

API de red para scripts construida sobre una `SesionRed`. Agrega una entrada en dos pasos con prueba de clave y aprobación manual, mensajes con tipo en tres canales, mensajes confiables de hasta 64 KB partidos en trozos, avisos que invocan a los oyentes registrados por cada script en el hilo principal, resolución de nombres en segundo plano y cambio de escena sincronizado entre servidor y clientes.

| Función | Descripción |
|---|---|
| `explicit RedScripts(SesionRed & sesion)` | Crea la API sobre la sesión indicada, en estado `Desconectado`. |
| `~RedScripts()` | Cierra la conexión y quita todos los oyentes, llamando a sus funciones de liberación. |
| `RedScripts(const RedScripts &) = delete` | Constructor de copia eliminado: `RedScripts` no se puede copiar. |
| `RedScripts & operator =(const RedScripts &) = delete` | Operador de asignación por copia eliminado: `RedScripts` no se puede copiar. |
| `bool iniciarServidor(int puerto,int maxJugadores,const OpcionesServidorRed & opciones={})` | Cierra cualquier conexión, fija el id de juego e inicia la sesión como servidor en `puerto` (0 = elegido por el sistema) con el máximo de jugadores y las opciones dadas. Devuelve `false` si el puerto es inválido o no se pudo abrir. |
| `bool conectar(const std::string & direccion,int puerto,const OpcionesConexionRed & opciones={})` | Cierra cualquier conexión y empieza a conectarse como cliente: con una IP inicia el saludo de inmediato; con un nombre lanza un hilo desacoplado que lo resuelve y devuelve `true`, y si no existe llega el aviso `FallarConexion`. Devuelve `false` con dirección vacía o puerto inválido. |
| `void desconectar()` | Cierra la sesión sin emitir avisos, reinicia el estado y descarta los avisos y mensajes retenidos; los oyentes siguen registrados. |
| `bool expulsar(int jugador)` | En el servidor, expulsa al jugador con motivo `Expulsado`. Devuelve `false` si no es servidor o el jugador no existe. |
| `EstadoRed estado() const` | Devuelve el estado actual de la API de red. |
| `bool esServidor() const` | Devuelve `true` si actúa como servidor. |
| `bool estaConectado() const` | Devuelve `true` si es un cliente conectado y aprobado. |
| `int miId() const` | Devuelve 0 en el servidor, el id asignado en un cliente conectado y -1 en otro caso. |
| `std::vector<int> jugadores() const` | Devuelve los ids de los jugadores de la partida: en el servidor, el 0 si tiene jugador local y los clientes aprobados; en el cliente, el servidor (0) y el id propio. |
| `int cantidadConectados() const` | Devuelve cuántos otros equipos aprobados hay conectados: los clientes aprobados en el servidor, 1 en un cliente conectado y 0 si no hay conexión. |
| `float ping(int jugador) const` | Devuelve el tiempo de ida y vuelta en milisegundos con el jugador, o -1 si no está aprobado o no corresponde (en el cliente solo vale el jugador 0). |
| `float perdida(int jugador) const` | Devuelve la fracción reciente de paquetes perdidos con el jugador (0 a 1), o -1 si no está aprobado o no corresponde. |
| `MotivoRed ultimoMotivo() const` | Devuelve el motivo del último cierre o fallo de conexión. |
| `bool enviar(int destino,const std::string & tipo,const void * datos,int tam,CanalRed canal)` | Envía un mensaje con tipo por el canal indicado a un jugador aprobado, a todos (-1, desde el servidor) o al servidor (desde el cliente). Devuelve `false` si el tipo o el tamaño son inválidos, el destino no corresponde o algún envío no se pudo encolar. |
| `int recibir(int * jugador,std::string * tipo,CanalRed * canal,void * buffer,int maxTam)` | Extrae el próximo mensaje tipado que ningún oyente tomó, escribiendo jugador, tipo y canal. Devuelve su tamaño, 0 si no hay (o el mensaje está vacío) o un valor negativo con el tamaño necesario si el buffer no alcanza, dejando el mensaje en la cola. |
| `bool enviarCrudo(int destino,const void * datos,int tam,bool confiable)` | Envía bytes sin tipo, fuera de la capa de mensajes tipados, solo entre equipos ya aprobados: desde el cliente al servidor, desde el servidor a un jugador o a todos. Devuelve `false` si no hay destino válido o falló algún envío. |
| `int recibirCrudo(int * jugador,void * buffer,int maxTam)` | Extrae el próximo mensaje sin tipo y escribe el jugador de origen. Devuelve su tamaño, 0 si no hay o un valor negativo con el tamaño necesario si el buffer no alcanza. |
| `int suscribir(Dueno dueno,AvisoRed aviso,const std::string & tipo,Oyente oyente,Funcion liberar={})` | Registra un oyente del dueño para el aviso dado (para `Recibir`, filtrado por `tipo`, vacío = cualquiera) y devuelve su id (> 0). Devuelve 0 y llama a `liberar` si el oyente está vacío o el tipo supera el largo máximo. |
| `bool desuscribir(int id)` | Quita el oyente con ese id y llama a su `liberar` (al terminar la llamada en curso si se está ejecutando). Devuelve `false` si no existe. |
| `void quitarDe(Dueno dueno)` | Quita todos los oyentes del dueño, o todos si es `nullptr`. |
| `std::size_t oyentes(Dueno dueno=nullptr) const` | Devuelve la cantidad de oyentes del dueño, o el total si es `nullptr`. |
| `void actualizar(float dt)` | Llamada una vez por cuadro: entrega los avisos retenidos, completa una resolución de nombre en curso, avanza la sesión, procesa sus eventos y mensajes invocando a los oyentes y expulsa a los clientes (o falla la propia conexión) que no completaron la entrada en `kTiempoEntrada` segundos. |
| `void retenerAvisos(bool retener)` | Activa o desactiva la retención de avisos: mientras está activa (por ejemplo con el juego en pausa) los avisos se encolan, salvo `PedirEntrada`, y se entregan en orden al desactivarla. |
| `std::size_t avisosRetenidos() const` | Devuelve cuántos avisos están retenidos esperando entrega. |
| `void fijarPedirEscena(PedirEscena pedir)` | Fija la función con la que la API pide al juego cargar una escena por nombre; debe devolver `false` si la escena no existe o ya hay un cambio pedido. |
| `bool cambiarEscenaParaTodos(const std::string & nombre)` | En el servidor, pide cargar la escena localmente y envía a cada cliente aprobado el pedido de cambiar a ella; cuando todos terminan se emite `EscenaListaEnTodos`. Devuelve `false` si no es servidor, el nombre es inválido, hay otro cambio en curso o la escena no se pudo pedir. |
| `bool cambiandoEscenaParaTodos() const` | Devuelve `true` mientras el servidor espera que todos terminen de cargar la escena pedida. |
| `const std::string & escenaDeLaPartida() const` | Devuelve la última escena que el servidor pidió para todos, o una cadena vacía si no pidió ninguna. |
| `void empezarCargaEscena()` | Marca el inicio de la carga de una escena: desde ese momento los mensajes y avisos que llegan se retienen para la escena nueva. |
| `void terminarCargaEscena()` | Marca el fin de la carga de escena: en un cliente avisa al servidor que cargó la escena que pidió, entrega lo retenido durante la carga y, en el servidor sincronizando, se marca listo y comprueba si ya cargaron todos. |
| `bool cargandoEscena() const` | Devuelve `true` mientras hay una carga de escena en curso. |
| `std::size_t retenidosPorEscena() const` | Devuelve cuántos mensajes y avisos esperan a que termine la carga de escena. |
| `SesionRed & sesion()` | Devuelve la `SesionRed` subyacente. |
| `static RedScripts & global()` | Devuelve la instancia global de `RedScripts`, construida sobre `sesionRedGlobal()`. |
| `void reiniciarEstado()` | Vuelve a `Desconectado` y limpia la resolución de nombre, los equipos, las colas de mensajes y el estado de sincronización de escenas. |
| `void procesarEventosSesion()` | Consume los eventos de la sesión: en el servidor crea el equipo de un jugador nuevo y le envía la bienvenida, quita al que se fue y avisa `DesconectarJugador` si estaba aprobado; en el cliente prepara el equipo del servidor al conectar y avisa `FallarConexion` o `PerderConexion` ante un corte. |
| `void procesarMensajes()` | Toma los mensajes de la sesión y los dirige a la capa de scripts o a la cola de mensajes sin tipo; mientras el cliente espera la aprobación solo procesa los mensajes en orden y retiene el resto. |
| `void procesarCapa(Equipo & equipo,int jugador,MensajeRecibido & msg)` | Procesa un mensaje de la capa de scripts: si lleva secuencia (y es confiable) lo pasa por el orden de llegada; si no, lo desempaqueta directamente. |
| `void procesarEnOrden(Equipo & equipo,int jugador,MensajeRecibido msg)` | Si la secuencia es la esperada, desempaqueta el mensaje y los que esperaban detrás en orden; si es posterior, lo guarda fuera de orden (hasta un tope) y si es anterior lo descarta. |
| `void procesarDesempaquetado(Equipo & equipo,int jugador,const std::uint8_t * p,int tam,std::uint8_t marca)` | Interpreta el cuerpo de un mensaje según su marca: lo pasa a `procesarControl` si es de control, acumula trozos y entrega el mensaje armado al recibir el último, o entrega un mensaje tipado simple. Descarta los datos de clientes no aprobados y los trozos inconsistentes. |
| `void procesarControl(Equipo & equipo,int jugador,const std::uint8_t * p,int tam)` | Procesa un mensaje de control: en el servidor valida la entrada del cliente con la prueba de clave (expulsando con `ClaveIncorrecta` si no coincide) o registra que cargó la escena; en el cliente responde a la bienvenida con la prueba y su texto, entra al ser aceptado y atiende los pedidos de escena. |
| `void entregar(int jugador,std::string tipo,CanalRed canal,const std::uint8_t * datos,int tam)` | Entrega un mensaje tipado: lo retiene si hay una escena cargando, avisa `Recibir` si algún oyente acepta ese tipo o lo encola para `recibir`, descartando el más viejo si la cola está llena. |
| `void entregarCrudo(MensajeRecibido msg)` | Encola un mensaje sin tipo para `recibirCrudo`, descartando el más viejo si la cola está llena. |
| `void avisar(DatosAvisoRed & datos)` | Emite un aviso: lo retiene si hay una carga de escena o si los avisos están retenidos (salvo `PedirEntrada`) y, si no, invoca a los oyentes. |
| `void llamarOyentes(DatosAvisoRed & datos)` | Invoca, con el dueño fijado en el hilo, a cada oyente activo suscrito al aviso (y al tipo para `Recibir`), capturando y registrando sus excepciones; libera los oyentes que se quitaron durante su propia llamada. |
| `void entregarRetenidos()` | Si la retención de avisos está desactivada, entrega en orden los avisos retenidos. |
| `void retenerPorEscena(bool mensaje,const DatosAvisoRed & datos)` | Guarda una copia del mensaje o aviso, con sus bytes, para entregarlo al terminar la carga de escena; descarta el más viejo al superar el tope. |
| `void entregarRetenidosEscena()` | Mientras no haya carga de escena, reentrega en orden lo retenido durante ella como mensaje o como aviso. |
| `bool mandarEscena(int jugador,const std::string & nombre)` | Envía al jugador el mensaje de control que pide cambiar a la escena indicada. Devuelve si se pudo encolar. |
| `void recibirPedidoEscena(const std::string & nombre)` | En el cliente, empieza a retener lo que llega y pide al juego cargar la escena que solicitó el servidor; si no se puede, termina la carga y sigue en la actual. |
| `void marcarListo(int jugador)` | Quita al jugador de los que faltan cargar la escena y comprueba si ya están todos. |
| `void comprobarEscenaLista()` | Si el servidor está sincronizando, ya cargó localmente y no falta ningún jugador, termina la sincronización y emite `EscenaListaEnTodos` con el nombre de la escena. |
| `void soltar(const std::shared_ptr<Suscripcion> & s)` | Desactiva la suscripción y la quita del registro; si no está en uso llama a su `liberar` y suelta sus funciones, y si lo está, eso ocurre al terminar la llamada en curso. |
| `bool enviarCapa(int jugador,Equipo & equipo,std::uint8_t marcaBase,const std::vector<std::uint8_t> & cuerpo,bool confiable)` | Arma el paquete de la capa de scripts con la marca, la secuencia del equipo si corresponde y el cuerpo, y lo envía por la sesión. Devuelve `false` si no se pudo encolar; solo avanza la secuencia si se envió. |
| `bool enviarControl(int jugador,std::uint8_t codigo,const std::vector<std::uint8_t> & datos)` | Envía al jugador un mensaje de control confiable y en orden con el código y los datos dados. Devuelve `false` si el equipo no existe o no se pudo encolar. |
| `bool enviarA(int jugador,Equipo & equipo,const std::string & tipo,const void * datos,int tam,CanalRed canal)` | Envía un mensaje tipado a un equipo: en un solo paquete si entra, o partido en trozos confiables en orden si hay lugar para todos en la cola de confiables. Devuelve `false` si no entra por un canal no confiable o falta espacio. |
| `void empezarConexion(const DireccionUdp & direccion)` | Inicia la conexión de la sesión a la dirección resuelta; si falla guarda el motivo y vuelve a `Desconectado`. |
| `void fallar(MotivoRed motivo)` | Cierra la sesión, reinicia el estado, guarda el motivo y emite el aviso `FallarConexion`. |
| `void aprobar(int jugador,Equipo & equipo,const std::string & texto)` | Emite `PedirEntrada` con el texto del cliente; si el oyente lo rechaza lo expulsa con `RechazadoPorServidor`, y si no lo marca aprobado, le confirma la entrada, avisa `ConectarJugador` y, si hay escena de partida, le pide que la cargue. |
| `void entrarCliente()` | Pasa el cliente a `Conectado`, emite `Conectarse` y procesa los mensajes que había retenido antes de la aprobación. |
| `std::uint64_t pruebaClave(const std::string & clave,std::uint64_t numero) const` | Devuelve la prueba de clave: deriva una llave de 16 bytes de la clave con SipHash y firma con ella el número de la bienvenida, de modo que la clave no viaja por la red. |

### `struct FunshiRed::RedScripts::MensajeTipado`

Mensaje tipado en espera de que un script lo lea con `recibir`: jugador de origen, tipo, canal y bytes.

### `struct FunshiRed::RedScripts::Armado`

Estado del armado de un mensaje partido en trozos: si está activo, el tipo, el canal, el tamaño total esperado y los bytes recibidos hasta el momento.

### `struct FunshiRed::RedScripts::Equipo`

Estado por equipo remoto: si fue aprobado, el número de la bienvenida, el tiempo de espera de la entrada, las secuencias de envío y recepción en orden, los mensajes llegados fuera de orden, el armado de trozos y, en el cliente, los mensajes recibidos antes de la aprobación.

### `struct FunshiRed::RedScripts::Suscripcion`

Registro de un oyente: id, dueño, aviso y tipo filtrados, la función oyente, la función de liberación, si sigue activa y cuántas llamadas en curso la usan.

### `struct FunshiRed::RedScripts::AvisoRetenido`

Aviso retenido mientras los avisos están en pausa, con una copia propia de los bytes del mensaje.

### `struct FunshiRed::RedScripts::RetenidoEscena`

Mensaje o aviso retenido durante una carga de escena, con una copia de sus bytes; `mensaje` indica si se reentrega como mensaje o como aviso.

## [`Red/RedScripts.cpp`](../../FunshiEngineGL/src/Red/RedScripts.cpp)

### `struct FunshiRed::RedScripts::Resolucion`

Estado compartido de la resolución de un nombre de host en un hilo aparte: mutex, si terminó, si tuvo éxito y la dirección encontrada.

### Funciones libres e internas

| Función | Descripción |
|---|---|
| `bool usaOrden(std::uint8_t marca)` | Devuelve `true` si la marca de un mensaje de la capa de scripts indica canal en orden, mensaje de control o trozo, es decir, si lleva número de secuencia. |
| `std::uint64_t numeroAlAzar()` | Devuelve un número aleatorio de 64 bits distinto de cero de un generador `mt19937_64` sembrado una vez con `std::random_device`. |
| `void agregar(std::vector<std::uint8_t> & v,const void * p,std::size_t n)` | Añade al final del vector `n` bytes desde `p`. |

## [`Red/SesionRed.h`](../../FunshiEngineGL/src/Red/SesionRed.h)

### `enum FunshiRed::EstadoSesion`

Estado de una `SesionRed`: `Desconectado`, `Host` (servidor), `Conectando` (cliente en el saludo) o `Conectado`.

### `struct FunshiRed::MensajeRecibido`

Mensaje recibido por la sesión: id del peer de origen, si llegó por el canal confiable, si pertenece a la capa de scripts (`capa`) y sus bytes.

### `enum FunshiRed::TipoEventoRed`

Evento de la sesión: en el servidor `JugadorConectado` y `JugadorDesconectado`; en el cliente `Conectado`, `ConexionFallida` y `ConexionPerdida`.

### `struct FunshiRed::EventoRed`

Evento de la sesión con su tipo, el peer afectado (0 = el servidor visto desde un cliente) y el motivo.

### `class FunshiRed::SesionRed`

Sesión multijugador UDP como servidor autoritativo (hasta 16 clientes) o como cliente. Implementa el saludo con desafío, el canal no confiable secuenciado y el confiable con ACK, retransmisión y detección de duplicados, latidos con medición de ping y pérdida, tiempos de espera, expulsión y colas de mensajes y eventos. No es segura entre hilos: se usa desde el hilo principal.

| Función | Descripción |
|---|---|
| `SesionRed() = default` | Constructor por defecto: sesión desconectada y sin socket abierto. |
| `~SesionRed()` | Llama a `cerrar`, avisando la desconexión a los peers y cerrando el socket. |
| `SesionRed(const SesionRed &) = delete` | Constructor de copia eliminado: `SesionRed` no se puede copiar. |
| `SesionRed & operator =(const SesionRed &) = delete` | Operador de asignación por copia eliminado: `SesionRed` no se puede copiar. |
| `bool iniciarHost(std::uint16_t puerto,int maxClientes=10,const std::string & ipEscucha=std::string ())` | Cierra la sesión anterior, abre el socket como servidor en `puerto` sobre `ipEscucha` (vacía = todas las interfaces), genera el secreto de los desafíos y pasa a `Host` con hasta `maxClientes` clientes (entre 1 y 16). Devuelve `false` si la IP es inválida o el socket no se pudo abrir. |
| `bool conectarCliente(const std::string & ip,std::uint16_t puerto)` | Resuelve `ip` (que puede ser un nombre y bloquear durante la consulta) y se conecta como cliente. Devuelve `false` con motivo `NombreNoResuelto` si no se pudo resolver. |
| `bool conectarCliente(const DireccionUdp & direccion)` | Cierra la sesión anterior, abre un socket cliente, registra al servidor como peer 0, pasa a `Conectando` y envía el primer saludo. Devuelve `false` si la dirección es inválida o el socket no se pudo abrir. |
| `void cerrar()` | Si el socket está abierto envía `Desconexion` con su token a cada cliente (como servidor) o al servidor (como cliente conectado) y marca el motivo `CerradaLocal`; luego reinicia la sesión. |
| `bool expulsar(int peerId,MotivoRed motivo)` | En el servidor, envía dos veces al cliente un `Desconexion` con el motivo y lo suelta. Devuelve `false` si no es servidor o el peer no está activo. |
| `void actualizar(float dt)` | Avanza el reloj (con `dt` acotado a 0,25 s) y procesa los paquetes entrantes; en el cliente que saluda reenvía el saludo y falla por tiempo, y con conexión envía pings, retransmite confiables sin confirmar y suelta o cierra por `SinRespuesta` o `EnvioPerdido`. |
| `bool enviar(int peerDestino,const void * datos,int tam,bool confiable,bool capa=false)` | Envía datos a un cliente (`peerDestino` > 0), a todos (-1 desde el servidor) o al servidor (desde el cliente), por el canal confiable o no, y con `capa` marca el mensaje como de la API de scripts. Devuelve `false` si no hay conexión, el tamaño es inválido o falló algún destino. |
| `int recibir(int * outPeerId,void * buffer,int maxTam)` | Procesa los paquetes entrantes y copia el próximo mensaje en `buffer`. Devuelve su tamaño, 0 si no hay mensajes o el tamaño necesario en negativo si el buffer no alcanza o es nulo, dejando el mensaje en la cola. |
| `bool tomarMensaje(MensajeRecibido & out)` | Procesa los paquetes entrantes y mueve a `out` el próximo mensaje completo. Devuelve `false` si no hay. |
| `bool tomarEvento(EventoRed & out)` | Saca el próximo evento de la cola a `out`. Devuelve `false` si no hay. |
| `void fijarIdJuego(std::uint32_t id)` | Fija el identificador de juego que viaja en el saludo; 0 acepta cualquiera. |
| `std::uint32_t idJuego() const` | Devuelve el identificador de juego configurado. |
| `MotivoRed ultimoMotivo() const` | Devuelve el motivo del último cierre o rechazo. |
| `EstadoSesion estado() const` | Devuelve el estado actual de la sesión. |
| `int miPeerId() const` | Devuelve el id propio: 0 en el servidor, el asignado en un cliente conectado y -1 si no tiene. |
| `int cantidadPeers() const` | Devuelve la cantidad de clientes activos en el servidor, 1 en un cliente conectado y 0 en otro caso. |
| `std::vector<int> peersActivos() const` | Devuelve los ids de los clientes activos en el servidor, o `{0}` en un cliente conectado. |
| `float ping(int peerId) const` | Devuelve el tiempo de ida y vuelta suavizado con el peer en milisegundos, o -1 si no hay medida o el peer no está. |
| `float perdida(int peerId) const` | Devuelve el promedio móvil de pérdida de paquetes con el peer (0 a 1), o -1 si el peer no está. |
| `std::uint16_t puertoLocal() const` | Devuelve el puerto local del socket. |
| `int espacioConfiable(int peerId) const` | Devuelve cuántos mensajes confiables más se pueden encolar para el peer antes del tope `kMaxPendientes`, o -1 si el peer no está. |
| `int pendientesAck() const` | Devuelve el total de paquetes confiables que esperan confirmación en todos los peers. |
| `void simularPerdida(int porcentaje)` | Configura el porcentaje de paquetes salientes que se descartan sin enviar, para pruebas; 0 desactiva la simulación. |
| `void procesarEntrantes()` | Lee hasta 256 datagramas del socket, descarta los que no decodifican y los despacha al manejador de servidor o de cliente según el estado. |
| `void procesarPaqueteHost(const DireccionUdp & origen,const CabeceraPaquete & cab,const std::uint8_t * payload)` | En el servidor, responde al saludo con un desafío ligado a la dirección, valida la respuesta (versión, juego y desafío de la franja actual o anterior) para asignar un lugar o rechazar por servidor lleno, y para peers conocidos procesa ACK, ping, pong, desconexión con token y datos. |
| `void procesarPaqueteCliente(const DireccionUdp & origen,const CabeceraPaquete & cab,const std::uint8_t * payload)` | En el cliente, acepta solo paquetes del servidor: responde al desafío, cierra ante un rechazo, pasa a `Conectado` con el id y el token del `HandshakeAck`, y procesa ACK, ping, pong, desconexión con token y datos. |
| `void manejarDatosRecibidos(PeerRemoto & peer,const CabeceraPaquete & cab,const std::uint8_t * payload)` | Confirma con ACK los datos confiables y descarta duplicados, descarta los no confiables más viejos que el último recibido y encola el mensaje no vacío, descartando el más viejo si la cola está llena. |
| `bool enviarAPeer(PeerRemoto & peer,const void * datos,int tam,bool confiable,bool capa)` | Codifica y envía un paquete de datos al peer con la próxima secuencia del canal; si es confiable lo guarda para retransmitir. Devuelve `false` si el peer no está activo, el tamaño es inválido o la cola de confiables está llena. |
| `void enviarPaquete(const DireccionUdp & dest,TipoPaquete tipo,std::uint16_t peerId,std::uint16_t ack=0,const void * payload=nullptr,int tamPayload=0)` | Codifica y envía un paquete de control pequeño con el tipo, id de peer, campo `ack` y carga útil indicados. |
| `bool enviarCrudo(const DireccionUdp & dest,const void * datos,int tam)` | Envía los bytes por el socket, salvo que la simulación de pérdida decida descartarlos (en cuyo caso devuelve `true` sin enviar). Devuelve si el envío fue completo. |
| `void enviarSaludoCliente()` | Envía al servidor el saludo con la versión del protocolo y el id de juego: como `Respuesta` con el desafío si ya lo recibió, o como `HandshakeReq` si no. |
| `PeerRemoto * buscarPeerPorDireccion(const DireccionUdp & dir)` | Devuelve el cliente activo con esa dirección, o `nullptr` si no hay. |
| `PeerRemoto * asignarNuevoPeer(const DireccionUdp & dir)` | Devuelve el peer existente con esa dirección o asigna el siguiente lugar libre a partir del último usado, con un token aleatorio. Devuelve `nullptr` si el servidor está lleno. |
| `void confirmarAck(PeerRemoto & peer,std::uint16_t seqAck)` | Quita de los pendientes del peer el confiable con esa secuencia y, si no se había reenviado, lo cuenta como entregado sin pérdida. |
| `bool yaRecibidoConfiable(PeerRemoto & peer,std::uint16_t seq)` | Registra la secuencia en la ventana de 1024 confiables recibidos del peer, avanzándola si es más reciente. Devuelve `true` si ya se había recibido o es tan vieja que queda fuera de la ventana. |
| `std::uint64_t desafioPara(const DireccionUdp & dir,std::uint64_t franja) const` | Calcula el desafío para la dirección y la franja de tiempo dadas como SipHash con el secreto de la sesión. |
| `MotivoRed validarSaludo(const CabeceraPaquete & cab,const std::uint8_t * payload,int tamMinimo) const` | Valida tamaño, versión de protocolo e id de juego de un saludo. Devuelve `Ninguno` si es aceptable, o `VersionDistinta` o `JuegoDistinto`. |
| `void soltarPeerHost(PeerRemoto & peer,MotivoRed motivo)` | Libera el lugar del cliente (avisándole la desconexión si el motivo es `EnvioPerdido`), descarta sus mensajes sin leer y encola el evento `JugadorDesconectado` con el motivo. |
| `const PeerRemoto * peerPorId(int peerId) const` | Devuelve el peer activo con ese id según el estado (cliente 1 a 16 en el servidor, 0 en un cliente conectado), o `nullptr`. |
| `void recibirPong(PeerRemoto & peer,std::uint16_t seq)` | Reinicia la inactividad del peer y, si el pong corresponde al ping en espera, actualiza el RTT suavizado y la pérdida. |
| `static void anotarPerdida(PeerRemoto & peer,bool perdido)` | Actualiza el promedio móvil de pérdida del peer, donde cada paquete pesa un 10 %. |
| `void cerrarPorMotivo(MotivoRed motivo)` | Cierra la sesión por un motivo no pedido: encola `ConexionFallida` o `ConexionPerdida` si era cliente, avisa al servidor si se perdió un envío, guarda el motivo y reinicia. |
| `void reiniciar()` | Cierra el socket, vuelve a `Desconectado` y limpia los peers, la cola de mensajes, el desafío recibido y el token propio. |

### `struct FunshiRed::SesionRed::EnvioConfiable`

Paquete confiable enviado y aún sin confirmar: su secuencia, el paquete ya codificado para retransmitir, el tiempo desde el último envío, el tiempo total y si ya se reenvió.

### `struct FunshiRed::SesionRed::PeerRemoto`

Estado de un peer remoto: dirección, token de desconexión, tiempos de inactividad y de ping, medición de RTT y pérdida, secuencias de envío, última secuencia no confiable recibida, ventana de confiables recibidos y cola de confiables pendientes.

### Funciones libres e internas

| Función | Descripción |
|---|---|
| `SesionRed & sesionRedGlobal()` | Devuelve la instancia global de `SesionRed` que usa la API de scripts. |

## [`Red/SesionRed.cpp`](../../FunshiEngineGL/src/Red/SesionRed.cpp)

### Funciones libres e internas

| Función | Descripción |
|---|---|
| `std::uint64_t aleatorio64()` | Devuelve un número aleatorio de 64 bits distinto de cero de un generador `mt19937_64` sembrado una vez con `std::random_device`. |

## [`Red/SocketUdp.h`](../../FunshiEngineGL/src/Red/SocketUdp.h)

### `struct FunshiRed::DireccionUdp`

Dirección IPv4 y puerto UDP (IP en orden de red, puerto en orden de host), con conversión desde y hacia texto.

| Función | Descripción |
|---|---|
| `bool operator ==(const DireccionUdp & o) const` | Devuelve `true` si la IP y el puerto coinciden. |
| `bool operator !=(const DireccionUdp & o) const` | Devuelve `true` si la IP o el puerto difieren. |
| `bool valida() const` | Devuelve `true` si la IP y el puerto son distintos de cero. |
| `static bool desdeTexto(const std::string & host,std::uint16_t puertoHost,DireccionUdp & out)` | Convierte una IP literal o un nombre de host en una dirección con el puerto dado; con un nombre consulta `getaddrinfo` y puede bloquear. Devuelve `false` con host vacío, puerto 0 o nombre no resuelto. |
| `static bool esIpLiteral(const std::string & host)` | Devuelve `true` si el texto es una IPv4 escrita con números. |
| `std::string aTexto() const` | Devuelve la dirección como texto `ip:puerto`. |

### `class FunshiRed::SocketUdp`

Socket UDP IPv4 no bloqueante multiplataforma (POSIX y Winsock2) que usa `SesionRed`: abre en modo servidor o cliente, envía y recibe datagramas y cierra el descriptor.

| Función | Descripción |
|---|---|
| `SocketUdp() = default` | Constructor por defecto: socket cerrado. |
| `~SocketUdp()` | Llama a `cerrar` para liberar el descriptor y, en Windows, Winsock. |
| `SocketUdp(const SocketUdp &) = delete` | Constructor de copia eliminado: `SocketUdp` no se puede copiar. |
| `SocketUdp & operator =(const SocketUdp &) = delete` | Operador de asignación por copia eliminado: `SocketUdp` no se puede copiar. |
| `bool abrirServidor(std::uint16_t puerto,std::uint32_t ipRed=0)` | Crea un socket no bloqueante y lo enlaza al puerto y la interfaz dados (0 = todas); en Windows lo hace de uso exclusivo e ignora los avisos de puerto inalcanzable. Guarda el puerto local efectivo y devuelve `false` si falla. |
| `bool abrirCliente()` | Abre el socket en un puerto elegido por el sistema en todas las interfaces. Devuelve `false` si falla. |
| `void cerrar()` | Cierra el descriptor si está abierto, pone el puerto local en 0 y, en Windows, libera Winsock. |
| `bool abierto() const` | Devuelve `true` si el socket tiene un descriptor válido. |
| `std::uint16_t puertoLocal() const` | Devuelve el puerto local enlazado, o 0 si está cerrado. |
| `bool enviar(const DireccionUdp & destino,const void * datos,int tam) const` | Envía el datagrama a `destino`. Devuelve `true` si se enviaron todos los bytes y `false` si el socket está cerrado, los datos o el destino son inválidos o el envío falló. |
| `int recibir(DireccionUdp & origen,void * buffer,int maxTam) const` | Lee un datagrama disponible y escribe su origen. Devuelve los bytes leídos, 0 si no había paquetes (o en Windows ante un aviso de puerto inalcanzable) y -1 ante un error. |
| `bool crearNoBloqueante()` | Cierra el socket anterior, inicializa Winsock en Windows y crea un socket UDP en modo no bloqueante. Devuelve `false` si falla. |

## [`Red/SocketUdp.cpp`](../../FunshiEngineGL/src/Red/SocketUdp.cpp)

### `struct FunshiRed::DireccionUdp::desdeTexto::LimpiarWsa`

Guardia local de Windows en `DireccionUdp::desdeTexto` que llama a `WSACleanup` al salir de la función.

| Función | Descripción |
|---|---|
| `~LimpiarWsa()` | Llama a `WSACleanup` para liberar la inicialización de Winsock. |
