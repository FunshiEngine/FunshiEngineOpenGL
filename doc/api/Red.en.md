# API Reference — Red

[Español](Red.md) · **English** · [Português](Red.pt.md) · [Русский](Red.ru.md) · [Deutsch](Red.de.md) · [日本語](Red.ja.md)

The engine's multiplayer subsystem over UDP. Defines the binary packet format and the `SesionRed` session (authoritative server or client with challenge handshake, reliable and unreliable channels, ACK, retransmission, ping and timeout), and on top of it the `RedScripts` scripting network API, with typed messages, ordered channels, split messages, listener notices and synchronized scene changes.

Each file of `FunshiEngineGL/src/` is listed with its classes, structs, unions and enums; under each type, a table lists all of its member functions. Functions that do not belong to a type (free, namespace-level or file-internal) are listed at the end of each file.

## [`Red/ProtocoloRed.h`](../../FunshiEngineGL/src/Red/ProtocoloRed.h)

### `enum FunshiRed::TipoPaquete`

Packet type of the UDP protocol: handshake (`HandshakeReq`, `Desafio`, `Respuesta`, `HandshakeAck`, `Rechazo`), data (`DatosUnreliable`, `DatosReliable`), acknowledgment (`Ack`), heartbeat (`Ping`, `Pong`) and `Desconexion`.

### `enum FunshiRed::MotivoRed`

Reason why a connection was closed or could not be opened, such as closure by the other side or locally, no response, server full, different version or game, wrong password, lost reliable send, rejection or kick by the server, unresolved name, or incomplete join. It travels in the `ack` field of a `Rechazo` or `Desconexion` packet and remains available to scripts.

### `struct FunshiRed::CabeceraPaquete`

14-byte header of each packet: magic number `FNSH`, type, channel byte (bit 0 reliable, bit 1 scripts API message), sequence number, `ack` field, peer id and payload size.

### Free and internal functions

| Function | Description |
|---|---|
| `int codificarPaquete(const CabeceraPaquete & cab,const void * payload,std::uint8_t * outBuf,int maxOut)` | Serializes the header in little-endian and copies the payload into `outBuf`. Returns the bytes written, or 0 if the buffer is null, the payload exceeds the maximum or it does not fit in `maxOut`. |
| `bool decodificarPaquete(const std::uint8_t * buf,int tam,CabeceraPaquete & outCab,const std::uint8_t * & outPayload)` | Reads the header from `buf`, validates the magic number and that the declared payload size fits in the maximum and in `tam`, and points `outPayload` to the payload (or `nullptr` if it is empty). Returns `false` if the packet is not valid. |
| `inline void escribirU16(std::uint8_t * p,std::uint16_t v)` | Writes a 16-bit little-endian integer to `p`. |
| `inline void escribirU32(std::uint8_t * p,std::uint32_t v)` | Writes a 32-bit little-endian integer to `p`. |
| `inline void escribirU64(std::uint8_t * p,std::uint64_t v)` | Writes a 64-bit little-endian integer to `p`. |
| `inline std::uint16_t leerU16(const std::uint8_t * p)` | Reads and returns a little-endian 16-bit integer from `p`. |
| `inline std::uint32_t leerU32(const std::uint8_t * p)` | Reads and returns a little-endian 32-bit integer from `p`. |
| `inline std::uint64_t leerU64(const std::uint8_t * p)` | Reads and returns a little-endian 64-bit integer from `p`. |
| `std::uint64_t sipHash24(const std::uint8_t clave[16],const void * datos,std::size_t tam)` | Computes the 64-bit SipHash-2-4 digest of `tam` bytes of `datos` with the 16-byte key. Used for the handshake challenges and the password proof; it does not encrypt. |
| `inline bool seqEsMasReciente(std::uint16_t a,std::uint16_t b)` | Returns `true` if sequence `a` is later than `b`, taking 16-bit circular wraparound into account. |

## [`Red/ProtocoloRed.cpp`](../../FunshiEngineGL/src/Red/ProtocoloRed.cpp)

### Free and internal functions

| Function | Description |
|---|---|
| `inline std::uint64_t rotl(std::uint64_t x,int b)` | Returns `x` rotated left by `b` bits. |
| `inline void ronda(std::uint64_t & v0,std::uint64_t & v1,std::uint64_t & v2,std::uint64_t & v3)` | Applies one SipHash SipRound over the four states `v0` to `v3`, modifying them in place. |

## [`Red/RedScripts.h`](../../FunshiEngineGL/src/Red/RedScripts.h)

### `enum FunshiRed::CanalRed`

Channel of a typed message: `NoConfiable` (may be lost and only the newest from each player is delivered), `Confiable` (always arrives, in any order) or `EnOrden` (always arrives, in the order it was sent).

### `enum FunshiRed::AvisoRed`

Notification received by `RedScripts` listeners: players joining and leaving on the server (`ConectarJugador`, `DesconectarJugador`, `PedirEntrada`), connection, failure or loss on the client (`Conectarse`, `FallarConexion`, `PerderConexion`), arrival of a message (`Recibir`) and scene loaded on everyone (`EscenaListaEnTodos`).

### `enum FunshiRed::EstadoRed`

State of the scripts networking API: `Desconectado`, `Servidor`, `Conectando` (resolving the name, handshaking or waiting for approval) or `Conectado`.

### `struct FunshiRed::DatosAvisoRed`

Data received by a network listener: the notification, the player, the reason, the type, bytes and channel of a message, the text sent when requesting to join or the scene name, and `aceptar`, which the `PedirEntrada` listener sets to `false` to reject. The pointers are only valid during the call.

### `struct FunshiRed::OpcionesServidorRed`

Options when starting a server: game password (empty = no password), game identifier, listen IP, and whether the server has a local player (id 0).

### `struct FunshiRed::OpcionesConexionRed`

Options when connecting as a client: game password, join text for the server (for example the player's name) and game identifier.

### `class FunshiRed::RedScripts`

Networking API for scripts built on top of a `SesionRed`. Adds a two-step join with password check and manual approval, typed messages on three channels, reliable messages of up to 64 KB split into chunks, notifications that invoke the listeners registered by each script on the main thread, background name resolution, and scene changes synchronized between server and clients.

| Function | Description |
|---|---|
| `explicit RedScripts(SesionRed & sesion)` | Creates the API on the given session, in the `Desconectado` state. |
| `~RedScripts()` | Closes the connection and removes all listeners, calling their release functions. |
| `RedScripts(const RedScripts &) = delete` | Deleted copy constructor: `RedScripts` cannot be copied. |
| `RedScripts & operator =(const RedScripts &) = delete` | Deleted copy assignment operator: `RedScripts` cannot be copied. |
| `bool iniciarServidor(int puerto,int maxJugadores,const OpcionesServidorRed & opciones={})` | Closes any connection, sets the game id and starts the session as a server on `puerto` (0 = chosen by the system) with the maximum number of players and the given options. Returns `false` if the port is invalid or could not be opened. |
| `bool conectar(const std::string & direccion,int puerto,const OpcionesConexionRed & opciones={})` | Closes any connection and starts connecting as a client: with an IP it starts the handshake immediately; with a name it launches a detached thread that resolves it and returns `true`, and if the name does not exist the `FallarConexion` notice arrives. Returns `false` with an empty address or an invalid port. |
| `void desconectar()` | Closes the session without emitting notices, resets the state and discards the retained notices and messages; listeners remain registered. |
| `bool expulsar(int jugador)` | On the server, kicks the player with reason `Expulsado`. Returns `false` if it is not the server or the player does not exist. |
| `EstadoRed estado() const` | Returns the current state of the network API. |
| `bool esServidor() const` | Returns `true` if it acts as a server. |
| `bool estaConectado() const` | Returns `true` if it is a connected and approved client. |
| `int miId() const` | Returns 0 on the server, the assigned id on a connected client and -1 otherwise. |
| `std::vector<int> jugadores() const` | Returns the ids of the players in the match: on the server, 0 if it has a local player and the approved clients; on the client, the server (0) and its own id. |
| `int cantidadConectados() const` | Returns how many other approved peers are connected: the approved clients on the server, 1 on a connected client, and 0 if there is no connection. |
| `float ping(int jugador) const` | Returns the round-trip time in milliseconds with the player, or -1 if it is not approved or does not apply (on the client only player 0 is valid). |
| `float perdida(int jugador) const` | Returns the recent fraction of packets lost with the player (0 to 1), or -1 if it is not approved or does not apply. |
| `MotivoRed ultimoMotivo() const` | Returns the reason for the last connection close or failure. |
| `bool enviar(int destino,const std::string & tipo,const void * datos,int tam,CanalRed canal)` | Sends a typed message over the given channel to an approved player, to everyone (-1, from the server) or to the server (from the client). Returns `false` if the type or size is invalid, the target does not apply or any send could not be queued. |
| `int recibir(int * jugador,std::string * tipo,CanalRed * canal,void * buffer,int maxTam)` | Extracts the next typed message that no listener took, writing player, type and channel. Returns its size, 0 if there is none (or the message is empty) or a negative value with the required size if the buffer is not large enough, leaving the message in the queue. |
| `bool enviarCrudo(int destino,const void * datos,int tam,bool confiable)` | Sends untyped bytes, outside the typed message layer, only between already-approved peers: from the client to the server, from the server to a player or to everyone. Returns `false` if there is no valid target or any send failed. |
| `int recibirCrudo(int * jugador,void * buffer,int maxTam)` | Extracts the next untyped message and writes the source player. Returns its size, 0 if there is none or a negative value with the required size if the buffer is not large enough. |
| `int suscribir(Dueno dueno,AvisoRed aviso,const std::string & tipo,Oyente oyente,Funcion liberar={})` | Registers a listener of the owner for the given notice (for `Recibir`, filtered by `tipo`, empty = any) and returns its id (> 0). Returns 0 and calls `liberar` if the listener is empty or the type exceeds the maximum length. |
| `bool desuscribir(int id)` | Removes the listener with that id and calls its `liberar` (when the current call finishes if it is running). Returns `false` if it does not exist. |
| `void quitarDe(Dueno dueno)` | Removes all listeners of the owner, or all of them if it is `nullptr`. |
| `std::size_t oyentes(Dueno dueno=nullptr) const` | Returns the number of listeners of the owner, or the total if it is `nullptr`. |
| `void actualizar(float dt)` | Called once per frame: delivers the held notifications, completes a name resolution in progress, advances the session, processes its events and messages by invoking the listeners, and kicks the clients (or fails its own connection) that did not complete the join within `kTiempoEntrada` seconds. |
| `void retenerAvisos(bool retener)` | Enables or disables notice retention: while enabled (for example with the game paused) notices are queued, except `PedirEntrada`, and they are delivered in order when it is disabled. |
| `std::size_t avisosRetenidos() const` | Returns how many notifications are held waiting for delivery. |
| `void fijarPedirEscena(PedirEscena pedir)` | Sets the function with which the API asks the game to load a scene by name; it must return `false` if the scene does not exist or a change has already been requested. |
| `bool cambiarEscenaParaTodos(const std::string & nombre)` | On the server, requests loading the scene locally and sends each approved client the request to switch to it; when everyone finishes, `EscenaListaEnTodos` is emitted. Returns `false` if it is not the server, the name is invalid, another change is in progress, or the scene could not be requested. |
| `bool cambiandoEscenaParaTodos() const` | Returns `true` while the server is waiting for everyone to finish loading the requested scene. |
| `const std::string & escenaDeLaPartida() const` | Returns the last scene the server requested for everyone, or an empty string if it requested none. |
| `void empezarCargaEscena()` | Marks the start of a scene load: from that moment, incoming messages and notices are retained for the new scene. |
| `void terminarCargaEscena()` | Marks the end of the scene load: on a client it notifies the server that it loaded the requested scene, delivers what was retained during the load and, on the synchronizing server, marks itself as ready and checks whether everyone has loaded. |
| `bool cargandoEscena() const` | Returns `true` while a scene load is in progress. |
| `std::size_t retenidosPorEscena() const` | Returns how many messages and notices are waiting for the scene load to finish. |
| `SesionRed & sesion()` | Returns the underlying `SesionRed`. |
| `static RedScripts & global()` | Returns the global instance of `RedScripts`, built over `sesionRedGlobal()`. |
| `void reiniciarEstado()` | Returns to `Desconectado` and clears the name resolution, the teams, the message queues and the scene synchronization state. |
| `void procesarEventosSesion()` | Consumes the session's events: on the server it creates a new player's equipment and sends them the welcome, removes the one who left and notifies `DesconectarJugador` if they were approved; on the client it prepares the server's equipment on connection and notifies `FallarConexion` or `PerderConexion` on a drop. |
| `void procesarMensajes()` | Takes the session's messages and routes them to the scripts layer or to the untyped message queue; while the client waits for approval it only processes ordered messages and holds back the rest. |
| `void procesarCapa(Equipo & equipo,int jugador,MensajeRecibido & msg)` | Processes a message from the scripts layer: if it carries a sequence (and is reliable) it passes it through arrival ordering; otherwise, it unpacks it directly. |
| `void procesarEnOrden(Equipo & equipo,int jugador,MensajeRecibido msg)` | If the sequence is the expected one, unpacks the message and those waiting behind it in order; if it is later, stores it out of order (up to a cap) and if it is earlier it discards it. |
| `void procesarDesempaquetado(Equipo & equipo,int jugador,const std::uint8_t * p,int tam,std::uint8_t marca)` | Interprets a message's body according to its mark: passes it to `procesarControl` if it is a control message, accumulates chunks and delivers the assembled message when receiving the last one, or delivers a simple typed message. Discards data from non-approved clients and inconsistent chunks. |
| `void procesarControl(Equipo & equipo,int jugador,const std::uint8_t * p,int tam)` | Processes a control message: on the server it validates the client's join with the password proof (kicking with `ClaveIncorrecta` if it does not match) or records that it loaded the scene; on the client it responds to the welcome with the proof and its text, joins when accepted and handles the scene requests. |
| `void entregar(int jugador,std::string tipo,CanalRed canal,const std::uint8_t * datos,int tam)` | Delivers a typed message: retains it if a scene is loading, notifies `Recibir` if any listener accepts that type, or queues it for `recibir`, discarding the oldest if the queue is full. |
| `void entregarCrudo(MensajeRecibido msg)` | Queues an untyped message for `recibirCrudo`, discarding the oldest if the queue is full. |
| `void avisar(DatosAvisoRed & datos)` | Emits a notification: holds it if there is a scene load or if notifications are held (except `PedirEntrada`) and, otherwise, invokes the listeners. |
| `void llamarOyentes(DatosAvisoRed & datos)` | Invokes, with the owner set on the thread, each active listener subscribed to the notice (and to the type for `Recibir`), catching and logging their exceptions; releases the listeners that were removed during their own call. |
| `void entregarRetenidos()` | If notice retention is disabled, delivers the retained notices in order. |
| `void retenerPorEscena(bool mensaje,const DatosAvisoRed & datos)` | Stores a copy of the message or notice, with its bytes, to deliver it when the scene load finishes; discards the oldest when the cap is exceeded. |
| `void entregarRetenidosEscena()` | While no scene is loading, redelivers in order what was retained during the load, as a message or as a notice. |
| `bool mandarEscena(int jugador,const std::string & nombre)` | Sends the player the control message that requests switching to the given scene. Returns whether it could be queued. |
| `void recibirPedidoEscena(const std::string & nombre)` | On the client, starts holding back what arrives and asks the game to load the scene requested by the server; if it cannot, finishes the load and stays in the current one. |
| `void marcarListo(int jugador)` | Removes the player from those still loading the scene and checks whether all of them are done. |
| `void comprobarEscenaLista()` | If the server is synchronizing, has already loaded locally and no player is missing, ends synchronization and emits `EscenaListaEnTodos` with the scene name. |
| `void soltar(const std::shared_ptr<Suscripcion> & s)` | Deactivates the subscription and removes it from the registry; if it is not in use it calls its `liberar` and releases its functions, and if it is, that happens when the current call finishes. |
| `bool enviarCapa(int jugador,Equipo & equipo,std::uint8_t marcaBase,const std::vector<std::uint8_t> & cuerpo,bool confiable)` | Builds the scripts layer packet with the marker, the peer's sequence if applicable and the body, and sends it through the session. Returns `false` if it could not be queued; the sequence only advances if it was sent. |
| `bool enviarControl(int jugador,std::uint8_t codigo,const std::vector<std::uint8_t> & datos)` | Sends the player a reliable, ordered control message with the given code and data. Returns `false` if the peer does not exist or it could not be queued. |
| `bool enviarA(int jugador,Equipo & equipo,const std::string & tipo,const void * datos,int tam,CanalRed canal)` | Sends a typed message to a peer: in a single packet if it fits, or split into ordered reliable chunks if there is room for all of them in the reliable queue. Returns `false` if it does not fit over an unreliable channel or there is not enough room. |
| `void empezarConexion(const DireccionUdp & direccion)` | Starts the session's connection to the resolved address; on failure it stores the reason and returns to `Desconectado`. |
| `void fallar(MotivoRed motivo)` | Closes the session, resets the state, stores the reason and emits the `FallarConexion` notice. |
| `void aprobar(int jugador,Equipo & equipo,const std::string & texto)` | Emits `PedirEntrada` with the client's text; if the listener rejects it, it kicks the client with `RechazadoPorServidor`, and otherwise it marks it approved, confirms the join, notifies `ConectarJugador` and, if there is a game scene, asks it to load it. |
| `void entrarCliente()` | Switches the client to `Conectado`, emits `Conectarse` and processes the messages it had retained before approval. |
| `std::uint64_t pruebaClave(const std::string & clave,std::uint64_t numero) const` | Returns the password proof: derives a 16-byte key from the password with SipHash and signs the welcome number with it, so that the password does not travel over the network. |

### `struct FunshiRed::RedScripts::MensajeTipado`

Typed message waiting for a script to read it with `recibir`: source player, type, channel and bytes.

### `struct FunshiRed::RedScripts::Armado`

Assembly state of a message split into chunks: whether it is active, the type, the channel, the total expected size, and the bytes received so far.

### `struct FunshiRed::RedScripts::Equipo`

Per-remote-peer state: whether it was approved, the welcome number, the join timeout, the in-order send and receive sequences, the messages that arrived out of order, the chunk assembly and, on the client, the messages received before approval.

### `struct FunshiRed::RedScripts::Suscripcion`

Record of a listener: id, owner, filtered notification and type, the listener function, the release function, whether it is still active, and how many in-progress calls are using it.

### `struct FunshiRed::RedScripts::AvisoRetenido`

Notification held while notifications are paused, with its own copy of the message bytes.

### `struct FunshiRed::RedScripts::RetenidoEscena`

Message or notification held during a scene load, with a copy of its bytes; `mensaje` indicates whether it is redelivered as a message or as a notification.

## [`Red/RedScripts.cpp`](../../FunshiEngineGL/src/Red/RedScripts.cpp)

### `struct FunshiRed::RedScripts::Resolucion`

Shared state of resolving a host name on a separate thread: mutex, whether it finished, whether it succeeded, and the address found.

### Free and internal functions

| Function | Description |
|---|---|
| `bool usaOrden(std::uint8_t marca)` | Returns `true` if the flag of a scripting-layer message indicates an ordered channel, a control message or a fragment, that is, whether it carries a sequence number. |
| `std::uint64_t numeroAlAzar()` | Returns a non-zero 64-bit random number from an `mt19937_64` generator seeded once with `std::random_device`. |
| `void agregar(std::vector<std::uint8_t> & v,const void * p,std::size_t n)` | Appends `n` bytes from `p` to the end of the vector. |

## [`Red/SesionRed.h`](../../FunshiEngineGL/src/Red/SesionRed.h)

### `enum FunshiRed::EstadoSesion`

State of a `SesionRed`: `Desconectado`, `Host` (server), `Conectando` (client in the handshake) or `Conectado`.

### `struct FunshiRed::MensajeRecibido`

Message received by the session: id of the source peer, whether it arrived on the reliable channel, whether it belongs to the scripts layer (`capa`), and its bytes.

### `enum FunshiRed::TipoEventoRed`

Session event: on the server `JugadorConectado` and `JugadorDesconectado`; on the client `Conectado`, `ConexionFallida` and `ConexionPerdida`.

### `struct FunshiRed::EventoRed`

Session event with its type, the affected peer (0 = the server as seen from a client) and the reason.

### `class FunshiRed::SesionRed`

UDP multiplayer session as an authoritative server (up to 16 clients) or as a client. Implements the challenge handshake, the sequenced unreliable channel and the reliable one with ACK, retransmission and duplicate detection, heartbeats with ping and loss measurement, timeouts, kicking, and message and event queues. It is not thread-safe: it is used from the main thread.

| Function | Description |
|---|---|
| `SesionRed() = default` | Default constructor: disconnected session with no open socket. |
| `~SesionRed()` | Calls `cerrar`, notifying the peers of the disconnection and closing the socket. |
| `SesionRed(const SesionRed &) = delete` | Deleted copy constructor: `SesionRed` cannot be copied. |
| `SesionRed & operator =(const SesionRed &) = delete` | Deleted copy assignment operator: `SesionRed` cannot be copied. |
| `bool iniciarHost(std::uint16_t puerto,int maxClientes=10,const std::string & ipEscucha=std::string ())` | Closes the previous session, opens the socket as a server on `puerto` over `ipEscucha` (empty = all interfaces), generates the challenge secret and switches to `Host` with up to `maxClientes` clients (between 1 and 16). Returns `false` if the IP is invalid or the socket could not be opened. |
| `bool conectarCliente(const std::string & ip,std::uint16_t puerto)` | Resolves `ip` (which can be a name and block during the lookup) and connects as a client. Returns `false` with reason `NombreNoResuelto` if it could not be resolved. |
| `bool conectarCliente(const DireccionUdp & direccion)` | Closes the previous session, opens a client socket, registers the server as peer 0, switches to `Conectando` and sends the first handshake. Returns `false` if the address is invalid or the socket could not be opened. |
| `void cerrar()` | If the socket is open, sends `Desconexion` with its token to each client (as a server) or to the server (as a connected client) and sets the reason to `CerradaLocal`; then resets the session. |
| `bool expulsar(int peerId,MotivoRed motivo)` | On the server, sends the client a `Desconexion` with the reason twice and drops it. Returns `false` if it is not the server or the peer is not active. |
| `void actualizar(float dt)` | Advances the clock (with `dt` clamped to 0.25 s) and processes incoming packets; on a handshaking client it resends the handshake and fails on timeout, and with a connection it sends pings, retransmits unacknowledged reliable packets, and drops or closes with `SinRespuesta` or `EnvioPerdido`. |
| `bool enviar(int peerDestino,const void * datos,int tam,bool confiable,bool capa=false)` | Sends data to a client (`peerDestino` > 0), to everyone (-1 from the server) or to the server (from the client), over the reliable channel or not, and with `capa` marks the message as belonging to the scripts API. Returns `false` if there is no connection, the size is invalid or any target failed. |
| `int recibir(int * outPeerId,void * buffer,int maxTam)` | Processes the incoming packets and copies the next message into `buffer`. Returns its size, 0 if there are no messages or the required size as a negative value if the buffer is not large enough or is null, leaving the message in the queue. |
| `bool tomarMensaje(MensajeRecibido & out)` | Processes the incoming packets and moves the next complete message into `out`. Returns `false` if there is none. |
| `bool tomarEvento(EventoRed & out)` | Pops the next event from the queue into `out`. Returns `false` if there is none. |
| `void fijarIdJuego(std::uint32_t id)` | Sets the game identifier sent in the handshake; 0 accepts any. |
| `std::uint32_t idJuego() const` | Returns the configured game identifier. |
| `MotivoRed ultimoMotivo() const` | Returns the reason for the last close or rejection. |
| `EstadoSesion estado() const` | Returns the current state of the session. |
| `int miPeerId() const` | Returns the own id: 0 on the server, the assigned one on a connected client and -1 if it has none. |
| `int cantidadPeers() const` | Returns the number of active clients on the server, 1 on a connected client, and 0 otherwise. |
| `std::vector<int> peersActivos() const` | Returns the ids of the active clients on the server, or `{0}` on a connected client. |
| `float ping(int peerId) const` | Returns the smoothed round-trip time with the peer in milliseconds, or -1 if there is no measurement or the peer is not present. |
| `float perdida(int peerId) const` | Returns the moving average of packet loss with the peer (0 to 1), or -1 if the peer is not present. |
| `std::uint16_t puertoLocal() const` | Returns the socket's local port. |
| `int espacioConfiable(int peerId) const` | Returns how many more reliable messages can be queued for the peer before the `kMaxPendientes` cap, or -1 if the peer is not present. |
| `int pendientesAck() const` | Returns the total number of reliable packets waiting for acknowledgment across all peers. |
| `void simularPerdida(int porcentaje)` | Configures the percentage of outgoing packets that are discarded without being sent, for testing; 0 disables the simulation. |
| `void procesarEntrantes()` | Reads up to 256 datagrams from the socket, discards those that do not decode and dispatches them to the server or client handler according to the state. |
| `void procesarPaqueteHost(const DireccionUdp & origen,const CabeceraPaquete & cab,const std::uint8_t * payload)` | On the server, responds to the greeting with a challenge bound to the address, validates the response (version, game and challenge from the current or previous window) to assign a slot or reject due to a full server, and for known peers processes ACK, ping, pong, disconnection with token and data. |
| `void procesarPaqueteCliente(const DireccionUdp & origen,const CabeceraPaquete & cab,const std::uint8_t * payload)` | On the client, accepts only packets from the server: responds to the challenge, closes on a rejection, switches to `Conectado` with the id and token from the `HandshakeAck`, and processes ACK, ping, pong, disconnection with token and data. |
| `void manejarDatosRecibidos(PeerRemoto & peer,const CabeceraPaquete & cab,const std::uint8_t * payload)` | Acknowledges reliable data with ACK and discards duplicates, discards unreliable data older than the last received and queues the non-empty message, discarding the oldest one if the queue is full. |
| `bool enviarAPeer(PeerRemoto & peer,const void * datos,int tam,bool confiable,bool capa)` | Encodes and sends a data packet to the peer with the channel's next sequence; if it is reliable it stores it for retransmission. Returns `false` if the peer is not active, the size is invalid or the reliable queue is full. |
| `void enviarPaquete(const DireccionUdp & dest,TipoPaquete tipo,std::uint16_t peerId,std::uint16_t ack=0,const void * payload=nullptr,int tamPayload=0)` | Encodes and sends a small control packet with the given type, peer id, `ack` field and payload. |
| `bool enviarCrudo(const DireccionUdp & dest,const void * datos,int tam)` | Sends the bytes through the socket, unless the loss simulation decides to drop them (in which case it returns `true` without sending). Returns whether the send was complete. |
| `void enviarSaludoCliente()` | Sends the server the handshake with the protocol version and the game id: as `Respuesta` with the challenge if it has already been received, or as `HandshakeReq` otherwise. |
| `PeerRemoto * buscarPeerPorDireccion(const DireccionUdp & dir)` | Returns the active client with that address, or `nullptr` if there is none. |
| `PeerRemoto * asignarNuevoPeer(const DireccionUdp & dir)` | Returns the existing peer with that address or assigns the next free slot starting from the last one used, with a random token. Returns `nullptr` if the server is full. |
| `void confirmarAck(PeerRemoto & peer,std::uint16_t seqAck)` | Removes the reliable message with that sequence from the peer's pending list and, if it had not been resent, counts it as delivered without loss. |
| `bool yaRecibidoConfiable(PeerRemoto & peer,std::uint16_t seq)` | Records the sequence in the peer's window of 1024 received reliable messages, advancing it if it is more recent. Returns `true` if it had already been received or is so old that it falls outside the window. |
| `std::uint64_t desafioPara(const DireccionUdp & dir,std::uint64_t franja) const` | Computes the challenge for the given address and time slot as a SipHash with the session secret. |
| `MotivoRed validarSaludo(const CabeceraPaquete & cab,const std::uint8_t * payload,int tamMinimo) const` | Validates the size, protocol version and game id of a handshake. Returns `Ninguno` if it is acceptable, or `VersionDistinta` or `JuegoDistinto`. |
| `void soltarPeerHost(PeerRemoto & peer,MotivoRed motivo)` | Frees the client's slot (notifying it of the disconnection if the reason is `EnvioPerdido`), discards its unread messages and queues the `JugadorDesconectado` event with the reason. |
| `const PeerRemoto * peerPorId(int peerId) const` | Returns the active peer with that id according to the state (client 1 to 16 on the server, 0 on a connected client), or `nullptr`. |
| `void recibirPong(PeerRemoto & peer,std::uint16_t seq)` | Resets the peer's inactivity and, if the pong corresponds to the pending ping, updates the smoothed RTT and the loss. |
| `static void anotarPerdida(PeerRemoto & peer,bool perdido)` | Updates the peer's moving average of loss, where each packet weighs 10%. |
| `void cerrarPorMotivo(MotivoRed motivo)` | Closes the session for an unrequested reason: queues `ConexionFallida` or `ConexionPerdida` if it was a client, notifies the server if a send was lost, stores the reason and resets. |
| `void reiniciar()` | Closes the socket, returns to `Desconectado` and clears the peers, the message queue, the received challenge and its own token. |

### `struct FunshiRed::SesionRed::EnvioConfiable`

Reliable packet sent and not yet acknowledged: its sequence, the already encoded packet for retransmission, the time since the last send, the total time, and whether it has already been resent.

### `struct FunshiRed::SesionRed::PeerRemoto`

State of a remote peer: address, disconnection token, idle and ping times, RTT and loss measurement, send sequences, last unreliable sequence received, window of received reliable packets, and queue of pending reliable packets.

### Free and internal functions

| Function | Description |
|---|---|
| `SesionRed & sesionRedGlobal()` | Returns the global `SesionRed` instance used by the scripting API. |

## [`Red/SesionRed.cpp`](../../FunshiEngineGL/src/Red/SesionRed.cpp)

### Free and internal functions

| Function | Description |
|---|---|
| `std::uint64_t aleatorio64()` | Returns a nonzero 64-bit random number from an `mt19937_64` generator seeded once with `std::random_device`. |

## [`Red/SocketUdp.h`](../../FunshiEngineGL/src/Red/SocketUdp.h)

### `struct FunshiRed::DireccionUdp`

IPv4 address and UDP port (IP in network order, port in host order), with conversion from and to text.

| Function | Description |
|---|---|
| `bool operator ==(const DireccionUdp & o) const` | Returns `true` if the IP and the port match. |
| `bool operator !=(const DireccionUdp & o) const` | Returns `true` if the IP or the port differ. |
| `bool valida() const` | Returns `true` if the IP and the port are nonzero. |
| `static bool desdeTexto(const std::string & host,std::uint16_t puertoHost,DireccionUdp & out)` | Converts a literal IP or a host name into an address with the given port; with a name it queries `getaddrinfo` and may block. Returns `false` with an empty host, port 0 or an unresolved name. |
| `static bool esIpLiteral(const std::string & host)` | Returns `true` if the text is an IPv4 address written in numbers. |
| `std::string aTexto() const` | Returns the address as `ip:puerto` text. |

### `class FunshiRed::SocketUdp`

Cross-platform (POSIX and Winsock2) non-blocking IPv4 UDP socket used by `SesionRed`: opens in server or client mode, sends and receives datagrams, and closes the descriptor.

| Function | Description |
|---|---|
| `SocketUdp() = default` | Default constructor: closed socket. |
| `~SocketUdp()` | Calls `cerrar` to release the descriptor and, on Windows, Winsock. |
| `SocketUdp(const SocketUdp &) = delete` | Deleted copy constructor: `SocketUdp` cannot be copied. |
| `SocketUdp & operator =(const SocketUdp &) = delete` | Deleted copy assignment operator: `SocketUdp` cannot be copied. |
| `bool abrirServidor(std::uint16_t puerto,std::uint32_t ipRed=0)` | Creates a non-blocking socket and binds it to the given port and interface (0 = all); on Windows it makes it exclusive-use and ignores port unreachable notices. Stores the effective local port and returns `false` if it fails. |
| `bool abrirCliente()` | Opens the socket on a system-chosen port on all interfaces. Returns `false` if it fails. |
| `void cerrar()` | Closes the descriptor if it is open, sets the local port to 0 and, on Windows, releases Winsock. |
| `bool abierto() const` | Returns `true` if the socket has a valid descriptor. |
| `std::uint16_t puertoLocal() const` | Returns the bound local port, or 0 if it is closed. |
| `bool enviar(const DireccionUdp & destino,const void * datos,int tam) const` | Sends the datagram to `destino`. Returns `true` if all bytes were sent and `false` if the socket is closed, the data or the target is invalid or the send failed. |
| `int recibir(DireccionUdp & origen,void * buffer,int maxTam) const` | Reads an available datagram and writes its source. Returns the bytes read, 0 if there were no packets (or on Windows on a port unreachable notice) and -1 on an error. |
| `bool crearNoBloqueante()` | Closes the previous socket, initializes Winsock on Windows and creates a UDP socket in non-blocking mode. Returns `false` on failure. |

## [`Red/SocketUdp.cpp`](../../FunshiEngineGL/src/Red/SocketUdp.cpp)

### `struct FunshiRed::DireccionUdp::desdeTexto::LimpiarWsa`

Local Windows guard in `DireccionUdp::desdeTexto` that calls `WSACleanup` on leaving the function.

| Function | Description |
|---|---|
| `~LimpiarWsa()` | Calls `WSACleanup` to release the Winsock initialization. |
