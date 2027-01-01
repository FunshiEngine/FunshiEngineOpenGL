# Referencia de API — Audio

**Español** · [English](Audio.en.md) · [Português](Audio.pt.md) · [Русский](Audio.ru.md) · [Deutsch](Audio.de.md) · [日本語](Audio.ja.md)

Subsistema de audio del motor. `AudioEngine` encola en un hilo propio los comandos de efectos, listener y música y los ejecuta sobre un `IAudioBackend` (miniaudio o nulo); `GestorMusica` gestiona la lista de pistas, los fundidos cruzados y el bus de música sobre un `IMusicaBackend`.

Cada archivo de `FunshiEngineGL/src/` aparece con sus clases, structs, uniones y enums; debajo de cada tipo, una tabla con todas sus funciones miembro. Las funciones que no pertenecen a un tipo (libres, de un namespace o internas del archivo) se listan al final de cada archivo.

## [`Audio/AudioEngine.h`](../../FunshiEngineGL/src/Audio/AudioEngine.h)

### `class AudioEngine`

Fachada del subsistema de audio. Encola sin bloquear, en un hilo de trabajo propio, los comandos de efectos (reproducción, volumen, atenuación y posición 3D), del listener y de música, y los ejecuta sobre un `IAudioBackend`; sin backend usa `NullAudioBackend`. Los archivos se referencian por ruta y la música la reproduce un `GestorMusica` que vive en el hilo de audio.

| Función | Descripción |
|---|---|
| `explicit AudioEngine(std::unique_ptr<IAudioBackend> backend)` | Crea el estado interno con el backend recibido (o un `NullAudioBackend` si es `nullptr`), encola el comando `Iniciar` y lanza el hilo de audio. |
| `AudioEngine()` | Constructor por defecto: delega en el constructor con backend pasando `nullptr`, por lo que usa `NullAudioBackend`. |
| `~AudioEngine()` | Marca el motor como cerrado, encola el comando `Cierre` (que destruye el reproductor de música y cierra el backend) y espera con `join` a que el hilo de audio termine de vaciar la cola. |
| `AudioEngine(const AudioEngine &) = delete` | Constructor de copia eliminado: `AudioEngine` no se puede copiar. |
| `AudioEngine & operator =(const AudioEngine &) = delete` | Operador de asignación por copia eliminado: `AudioEngine` no se puede copiar. |
| `int reproducir(const std::string & ruta,float volumen=1.0f,bool bucle=false,const float * posicion=nullptr)` | Encola la reproducción del archivo de `ruta` con el volumen y el bucle indicados, sin atenuación propia; si recibe `posicion`, el sonido es espacial (3D). Delega en `reproducirConAtenuacion` y devuelve un handle mayor o igual a 0, o -1 si la ruta está vacía o el archivo no existe. |
| `int reproducirConAtenuacion(const std::string & ruta,float volumen,bool bucle,const float * posicion,float distMin,float rolloff,float distMax=150.0f)` | Resuelve la ruta relativa contra la raíz de assets, comprueba que el archivo exista (cacheando las rutas ya validadas) y encola la reproducción con un handle nuevo; si `distMin > 0` y `rolloff >= 0` aplica esa atenuación 3D. Devuelve el handle, o -1 si la ruta está vacía o el archivo no existe (lo informa en el log). |
| `void detener(int handle)` | Encola la detención del sonido identificado por `handle`; el hilo de audio lo detiene en el backend y olvida el handle. |
| `void detenerTodo()` | Encola la detención de todos los efectos activos; el hilo de audio además descarta todos los handles registrados. |
| `void limpiarCacheEfectos()` | Vacía la caché de rutas validadas y encola un comando que detiene los efectos activos, libera los buffers decodificados del backend y descarta los handles registrados. |
| `void setVolumenMaestro(float volumen)` | Encola el cambio del volumen maestro del backend. |
| `void setVolumenEfectos(float volumen)` | Acota el volumen a un mínimo de 0, lo guarda como volumen de efectos actual y encola su aplicación al bus de efectos, que afecta a todos los efectos en curso sin tocar la música. |
| `float volumenEfectos() const` | Devuelve, bajo el mutex, el último volumen del bus de efectos solicitado. |
| `void setVolumenSonido(int handle,float volumen)` | Encola el cambio de volumen (acotado a un mínimo de 0) de un sonido en curso; no hace nada si `handle` es negativo. |
| `void setAtenuacionSonido(int handle,float distMin,float rolloff,float distMax=150.0f)` | Encola la configuración de la atenuación 3D de un sonido en curso, acotando la distancia mínima a 0.01, el `rolloff` a 0 o más y la distancia máxima a un valor mayor que la mínima; no hace nada si `handle` es negativo. |
| `void setPosicionSonido(int handle,float x,float y,float z)` | Encola el reposicionamiento en el mundo de un sonido activo, para que siga a su objeto. |
| `void setListenerPosition(float x,float y,float z)` | Encola la nueva posición del listener para la espacialización 3D; si difiere en menos de 1e-4 por eje de la última enviada, no encola nada. |
| `void setListenerOrientacion(const float frente[3],const float arriba[3])` | Normaliza los vectores frente y arriba del listener y encola la orientación; no hace nada si alguno es nulo o de longitud casi cero, ni si coincide (con tolerancia 1e-4) con la última enviada. |
| `void establecerMusicas(const std::vector<std::string> & rutas,bool repetir=true)` | Guarda la lista ordenada de pistas y si se repite, y encola su envío al `GestorMusica` del hilo de audio. |
| `std::vector<std::string> musicas() const` | Devuelve una copia de la lista de pistas de música actual, leída bajo el mutex. |
| `bool reproducirMusica(const std::string & ruta,float volumen=1.0f,float duracionFundido=-1.0f,bool bucle=false)` | Resuelve la ruta, comprueba que el archivo exista y encola la reproducción de la pista con volumen, fundido y bucle, marcando de inmediato la música como sonando con esa ruta. `duracionFundido` negativa usa la del reproductor y 0 cambia al instante. Devuelve `false` si la ruta está vacía o el archivo no existe. |
| `void detenerMusica(float duracionFundido=0.0f)` | Encola la detención de la música con el fundido de salida indicado; si la duración es 0 o menor, marca de inmediato que no hay música sonando ni pista actual. |
| `bool musicaSonando() const` | Devuelve `true` si hay una pista sonando según el último estado observable (o la última reproducción pedida); `false` si no hay estado interno. |
| `std::string musicaActual() const` | Devuelve la ruta de la pista activa, o de la entrante durante un fundido; cadena vacía si no hay ninguna. |
| `void setVolumenMusica(float volumen)` | Encola el cambio de volumen del bus de música. |
| `void silenciarMusica(bool silenciado)` | Encola el silencio o la reactivación del bus de música, sin perder el volumen pedido. |
| `void actualizarMusica(float deltaTime)` | Encola un avance del reproductor de música (fundido en curso y paso automático a la siguiente pista) con `deltaTime`; no encola nada si el delta es negativo o no hay música sonando ni en espera. |
| `void esperarPilaVacia()` | Bloquea el hilo llamador hasta que la cola esté vacía y no haya comando en ejecución, o hasta que el motor esté cerrado. |
| `std::size_t pendientes() const` | Devuelve la cantidad de comandos encolados más uno si hay un comando en ejecución. |

## [`Audio/AudioEngine.cpp`](../../FunshiEngineGL/src/Audio/AudioEngine.cpp)

### `enum (anónimo)::TipoComando`

Enumeración interna que identifica el tipo de cada comando de la cola de audio: inicio y cierre del backend (`Iniciar`, `Cierre`), efectos (`Reproducir`, `Detener`, `DetenerTodo`, `LimpiarCacheEfectos`), volúmenes (`Volumen`, `VolumenEfectos`, `VolumenSonido`), espacialización (`AtenuacionSonido`, `PosicionSonido`, `PosicionListener`, `OrientacionListener`) y música (`EstablecerMusicas`, `ReproducirMusica`, `DetenerMusica`, `VolumenMusica`, `SilenciarMusica`, `TickMusica`).

### `struct (anónimo)::Comando`

Mensaje que el hilo del juego encola para el hilo de audio. Agrupa el `TipoComando` con todos los argumentos posibles: handle, ruta o lista de rutas, volumen, duración de fundido, delta de tiempo, bucle, posición y vector arriba, parámetros de atenuación, silencio, repetición de lista y número de secuencia de música.

### `struct AudioEngine::Impl`

Estado interno (pimpl) de `AudioEngine`: mutex y variable de condición, cola de comandos, hilo de trabajo, backend y `GestorMusica`, mapa de handles del motor a ids del backend, estado observable de música con contadores de secuencia, últimos valores de listener enviados y caché de rutas ya validadas en disco. El backend se declara antes que el gestor de música para que este se destruya primero.

| Función | Descripción |
|---|---|
| `explicit Impl(std::unique_ptr<IAudioBackend> b)` | Construye el estado interno tomando posesión del backend recibido; el resto de los miembros queda con sus valores por defecto. |

### Funciones libres e internas

| Función | Descripción |
|---|---|
| `void ejecutarComando(struct AudioEngine::Impl * imp,const Comando & c)` | Ejecuta un `Comando` en el hilo de audio sobre el backend: traduce handles del motor a ids del backend, crea el `GestorMusica` al iniciar y lo destruye antes de cerrar. Tras un comando de música, bajo el mutex actualiza el estado observable (sonando, con actividad, pista actual) solo si no quedan comandos de música más nuevos sin procesar. |
| `void bucleAudio(AudioEngine::Impl * imp)` | Cuerpo del hilo de audio: espera hasta 200 ms un comando nuevo o el cierre, ejecuta el comando extraído con `ejecutarComando`, llama a `despachar(0.2f)` del backend en cada vuelta para recolectar sonidos terminados y notifica a quienes esperan la cola. Termina cuando el motor está cerrado y la cola vacía. |

## [`Audio/ExtensionesAudio.h`](../../FunshiEngineGL/src/Audio/ExtensionesAudio.h)

### Funciones libres e internas

| Función | Descripción |
|---|---|
| `inline bool esArchivoAudio(const std::filesystem::path & archivo)` | Devuelve `true` si la extensión del archivo, pasada a minúsculas, es `.wav`, `.ogg`, `.mp3` o `.flac`. |

## [`Audio/GestorMusica.h`](../../FunshiEngineGL/src/Audio/GestorMusica.h)

### `class GestorMusica`

Reproductor de música: mantiene la lista ordenada de pistas (por ruta), la pista actual y la entrante, los fundidos cruzados entre pistas, el paso automático a la siguiente y el volumen y silencio del bus. No conoce hilos: opera sobre un `IMusicaBackend` y avanza con el delta de tiempo de la escena; en el motor lo crea y usa el hilo de audio de `AudioEngine`.

| Función | Descripción |
|---|---|
| `explicit GestorMusica(IMusicaBackend & backend)` | Construye el reproductor sobre el backend de música indicado, sin pistas, sin reproducción, con bus a volumen 1, fundido por defecto de 2 segundos y repetición de lista activada. |
| `~GestorMusica()` | Detiene y cierra en el backend todas las pistas que el reproductor tenga abiertas (actual, siguiente y las del fundido en curso). |
| `GestorMusica(const GestorMusica &) = delete` | Constructor de copia eliminado: `GestorMusica` no se puede copiar. |
| `GestorMusica & operator =(const GestorMusica &) = delete` | Operador de asignación por copia eliminado: `GestorMusica` no se puede copiar. |
| `void establecerPistas(const std::vector<std::string> & rutas)` | Reemplaza la lista de pistas por las rutas recibidas, en el mismo orden, descartando las vacías. |
| `void anadirPista(const std::string & ruta)` | Añade la ruta al final de la lista de pistas; ignora rutas vacías. |
| `void limpiarPistas()` | Vacía la lista de pistas. |
| `std::vector<std::string> pistas() const` | Devuelve una copia de la lista de pistas en orden de reproducción. |
| `bool tienePista(const std::string & ruta) const` | Devuelve `true` si la ruta está en la lista de pistas. |
| `int indiceDe(const std::string & ruta) const` | Devuelve la posición de la ruta en la lista de pistas, o -1 si no está. |
| `void establecerRepetirLista(bool repetir)` | Define si al terminar la última pista se vuelve a la primera (`true`) o la música se detiene (`false`). |
| `bool repetirLista() const` | Devuelve si la lista de pistas se repite al terminar. |
| `bool reproducir(const std::string & ruta,float volumen=1.0f,float duracionFundido=-1.0f,bool bucle=false)` | Hace sonar la pista de `ruta` con volumen acotado a [0, 1]. Si esa pista ya está entrando o sonando, solo ajusta volumen y bucle sin reiniciarla; si no, inicia un cambio con fundido (duración por defecto si es negativa, inmediato si es 0). Devuelve `false` si la ruta está vacía o el backend no pudo abrirla. |
| `bool reproducirSiguiente(float volumen=1.0f,float duracionFundido=-1.0f)` | Inicia un cambio con fundido hacia la pista siguiente de la lista. Devuelve `false` si no hay siguiente (lista vacía, pista actual fuera de la lista o final sin repetición) o si no pudo abrirse. |
| `void detener(float duracionFundido=0.0f)` | Cancela la pista que estuviera entrando y, si hay pista actual, la detiene: con `duracionFundido > 0` inicia un fundido de salida hasta volumen 0; si no, la detiene y cierra de inmediato y limpia el estado actual. |
| `void volumenBus(float volumen)` | Fija el volumen del bus de música, acotado a [0, 1], y lo aplica en el backend. |
| `float volumenBusActual() const` | Devuelve el volumen del bus de música. |
| `void silenciarBus(bool silenciado)` | Guarda y aplica en el backend el silencio del bus de música. |
| `bool busSilenciado() const` | Devuelve si el bus de música está silenciado. |
| `void duracionFundido(float segundos)` | Fija la duración por defecto de los fundidos en segundos (mínimo 0). |
| `float duracionFundidoActual() const` | Devuelve la duración por defecto de los fundidos en segundos. |
| `void actualizar(float deltaTime)` | Avanza el reproductor: progresa el fundido en curso o, si la pista actual terminó, la relanza si tiene bucle o pasa a la siguiente de la lista (o se detiene si no hay). Sin bucle, inicia el cruce hacia la siguiente cuando a la pista actual le queda como máximo la duración del fundido. |
| `const std::string & pistaActual() const` | Devuelve la ruta de la pista que suena; vacía si no hay ninguna. |
| `const std::string & pistaSiguiente() const` | Devuelve la ruta de la pista que está entrando en el fundido en curso; vacía si no hay. |
| `bool sonando() const` | Devuelve `true` si hay pista actual o una pista entrando en un fundido. |
| `bool enFundido() const` | Devuelve `true` si hay un fundido en curso. |
| `float progresoFundido() const` | Devuelve el progreso del fundido en curso entre 0 y 1 (0 si no hay fundido). |
| `bool iniciarCambio(const std::string & ruta,float volumen,float duracionFundido,bool bucle=false)` | Cancela cualquier entrada en curso, abre la nueva pista, la arranca a volumen 0 y configura un fundido desde la pista actual hacia ella; con duración 0 completa el cambio al instante. Devuelve `false` si la ruta está vacía o el backend no pudo abrirla o reproducirla. |
| `void avanzarFundido(float deltaTime)` | Suma `deltaTime` al fundido, calcula el progreso en [0, 1], baja linealmente el volumen de la pista saliente y sube el de la entrante hacia el objetivo; al llegar a 1 completa el fundido. |
| `void completarFundido()` | Termina el fundido: detiene y cierra la pista saliente, deja la entrante con el volumen objetivo y la convierte en la pista actual, y reinicia el estado de pista siguiente y de fundido. |
| `void cancelarEntrada()` | Si hay un fundido activo, detiene y cierra la pista entrante y reinicia el fundido y el estado de pista siguiente, dejando la pista actual como estaba. |
| `std::string rutaSiguienteDeLista() const` | Devuelve la ruta que sigue a la pista actual: la primera si no suena nada, vacía si la actual no está en la lista o si se llegó al final sin repetición, y la primera al final con repetición. |

### `struct GestorMusica::Fundido`

Estado de un fundido en curso: si está activo, ids de la pista saliente y entrante (0 si no hay), duración, tiempo transcurrido y progreso, volúmenes saliente, entrante y objetivo, índices de lista de ambas pistas y si la entrante se reproduce en bucle.

## [`Audio/GestorMusica.cpp`](../../FunshiEngineGL/src/Audio/GestorMusica.cpp)

### Funciones libres e internas

| Función | Descripción |
|---|---|
| `float limitar(float valor,float minimo,float maximo)` | Devuelve `valor` acotado al intervalo [`minimo`, `maximo`]. |

## [`Audio/IAudioBackend.h`](../../FunshiEngineGL/src/Audio/IAudioBackend.h)

### `class IAudioBackend`

Interfaz del backend de efectos de sonido sobre la que `AudioEngine` delega toda la reproducción: apertura y cierre del dispositivo, reproducción de archivos 2D o 3D, volúmenes, atenuación, posición de sonidos y listener, y recolección de sonidos terminados. Puede ofrecer además un `IMusicaBackend`; la implementan `MiniAudioBackend` (miniaudio) y `NullAudioBackend` (sin dispositivo).

| Función | Descripción |
|---|---|
| `virtual ~IAudioBackend() = default` | Destructor virtual por defecto. |
| `virtual bool iniciar() = 0` | Abre el dispositivo de audio. Devuelve `false` si no hay hardware disponible o el driver no pudo inicializarse. |
| `virtual void cerrar() = 0` | Cierra el dispositivo de audio y libera sus recursos. |
| `virtual int reproducirArchivo(const std::string & ruta,float volumen,bool bucle,const float * posicion=nullptr) = 0` | Reproduce un archivo de audio con volumen y bucle; si recibe `posicion`, el sonido es espacial (3D) y se sitúa en esa coordenada, y si es `nullptr` es global (2D). Devuelve un id mayor que 0 si arrancó, o 0 si no se pudo reproducir. |
| `virtual void detener(int id) = 0` | Detiene el sonido con el id indicado. |
| `virtual void detenerTodo() = 0` | Detiene todos los sonidos de efectos activos. |
| `virtual void limpiarCacheEfectos()` | Libera la caché de efectos decodificados; la implementación por defecto no hace nada. |
| `virtual void setVolumenMaestro(float volumen) = 0` | Fija el volumen maestro del dispositivo. |
| `virtual void setVolumenEfectos(float)` | Fija el volumen del bus de efectos, que afecta en vivo a todos los efectos activos sin tocar la música; la implementación por defecto no hace nada. |
| `virtual void setVolumenSonido(int,float)` | Cambia el volumen de un sonido en curso; la implementación por defecto no hace nada. |
| `virtual void setAtenuacionSonido(int,float,float,float)` | Configura la atenuación 3D de un sonido (distancia mínima, factor de `rolloff` y distancia máxima); la implementación por defecto no hace nada. |
| `virtual void setPosicionSonido(int id,float x,float y,float z) = 0` | Reposiciona en el mundo un sonido activo. |
| `virtual void setListenerPosition(float x,float y,float z) = 0` | Posiciona el listener (cámara) para la espacialización 3D. |
| `virtual void setListenerOrientacion(float,float,float,float,float,float)` | Orienta el listener con los vectores de mundo frente (`fx`, `fy`, `fz`) y arriba (`ux`, `uy`, `uz`); la implementación por defecto no hace nada. |
| `virtual void despachar(float deltaTime) = 0` | Recolecta y libera los sonidos que terminaron solos; `deltaTime` son los segundos desde la llamada anterior. |
| `virtual IMusicaBackend * backendMusica()` | Devuelve el contrato de música de este backend; la implementación por defecto devuelve `nullptr` (sin música). |

## [`Audio/IMusicaBackend.h`](../../FunshiEngineGL/src/Audio/IMusicaBackend.h)

### `enum EstadoPista`

Estado de una pista de música: `Detenida` (no suena), `Reproduciendo` (suena) o `Terminada` (llegó al final y no está en bucle).

### `class IMusicaBackend`

Interfaz mínima que necesita `GestorMusica` para reproducir pistas: abrir y cerrar pistas, reproducirlas y detenerlas, cambiar su volumen y bucle, controlar volumen y silencio del bus, y consultar estado, posición y duración. La implementan `MiniAudioBackend` y `NullAudioBackend`.

| Función | Descripción |
|---|---|
| `virtual ~IMusicaBackend() = default` | Destructor virtual por defecto. |
| `virtual int abrirPista(const std::string & ruta) = 0` | Prepara una pista abriendo el archivo. Devuelve un identificador mayor que 0, o 0 si no se pudo abrir. |
| `virtual void cerrarPista(int id) = 0` | Libera la pista: deja de sonar y suelta sus recursos. |
| `virtual bool reproducirPista(int id,float volumen) = 0` | Inicia la pista con el volumen indicado (0 a 1). Devuelve `false` si la pista no existe en el backend. |
| `virtual void detenerPista(int id) = 0` | Detiene la pista. |
| `virtual void volumenPista(int id,float volumen) = 0` | Fija el volumen de una pista (0 a 1), incluso mientras suena. |
| `virtual void fijarBuclePista(int id,bool bucle)` | Activa o desactiva el bucle nativo de una pista; la implementación por defecto no hace nada. |
| `virtual void volumenBus(float volumen) = 0` | Fija el volumen conjunto de todas las pistas de música (0 a 1). |
| `virtual void silenciarBus(bool silenciado) = 0` | Silencia o reactiva el bus de música sin perder el volumen pedido. |
| `virtual EstadoPista estadoPista(int id) = 0` | Devuelve el `EstadoPista` de la pista. |
| `virtual float posicionPista(int id) = 0` | Devuelve la posición de reproducción de la pista en segundos (0 si no se conoce). |
| `virtual float duracionPista(int id) = 0` | Devuelve la duración total de la pista en segundos (0 si todavía no se conoce, como en una pista en streaming). |

## [`Audio/MiniAudioBackend.h`](../../FunshiEngineGL/src/Audio/MiniAudioBackend.h)

### `class MiniAudioBackend`

Backend de audio concreto basado en miniaudio que implementa `IAudioBackend` e `IMusicaBackend`. Los efectos se decodifican a memoria una vez por ruta y se clonan por reproducción sobre un bus de efectos, con atenuación inversa para sonidos 3D; las pistas de música se abren en streaming sobre un bus de música con volumen propio.

| Función | Descripción |
|---|---|
| `MiniAudioBackend()` | Crea el estado interno sin inicializar el motor de miniaudio. |
| `bool iniciar() override` | Inicializa `ma_engine` en estéreo con períodos de 10 ms (en Android, con un dispositivo AAudio propio de baja latencia a 48 kHz), crea el bus de música y el de efectos y aplica sus volúmenes. Devuelve `true` si ya estaba iniciado o se inició, y `false` si no se pudo crear el motor, el dispositivo o el bus de música. |
| `void cerrar() override` | Si está iniciado, libera la caché de efectos, detiene y cierra todas las pistas, destruye los buses de efectos y de música, detiene el dispositivo propio y desinicializa el motor. |
| `int reproducirArchivo(const std::string & ruta,float volumen,bool bucle,const float * posicion=nullptr) override` | Inicia el backend si hace falta, obtiene o decodifica y cachea el prototipo del archivo y lo clona en un sonido nuevo sobre el bus de efectos con volumen y bucle; con `posicion` lo ubica en 3D con atenuación inversa por defecto, y sin ella desactiva la espacialización. Devuelve el id del sonido, o 0 si no se pudo iniciar, decodificar o arrancar. |
| `void detener(int id) override` | Detiene y libera el sonido activo con ese id; no hace nada si no existe. |
| `void detenerTodo() override` | Detiene y libera todos los sonidos activos de efectos. |
| `void limpiarCacheEfectos() override` | Detiene todos los efectos activos y libera los prototipos decodificados de la caché; si el motor no está iniciado, solo vacía la caché. |
| `void setVolumenMaestro(float volumen) override` | Fija el volumen del `ma_engine` si está iniciado. |
| `void setVolumenEfectos(float volumen) override` | Guarda el volumen de efectos acotado a un mínimo de 0 y lo aplica al bus de efectos si existe. |
| `void setVolumenSonido(int id,float volumen) override` | Fija el volumen (mínimo 0) del sonido activo con ese id; no hace nada si no existe. |
| `void setAtenuacionSonido(int id,float distMin,float rolloff,float distMax) override` | Aplica al sonido activo el modelo de atenuación inversa con distancia mínima (al menos 0.01), `rolloff` (al menos 0) y distancia máxima (mayor que la mínima); no hace nada si el id no existe. |
| `void despachar(float deltaTime) override` | Recorre los sonidos activos y libera y elimina los que llegaron al final. |
| `void setPosicionSonido(int id,float x,float y,float z) override` | Guarda y aplica la nueva posición del sonido activo con ese id; no hace nada si no existe. |
| `void setListenerPosition(float x,float y,float z) override` | Posiciona el listener 0 del motor si está iniciado. |
| `void setListenerOrientacion(float fx,float fy,float fz,float ux,float uy,float uz) override` | Fija la dirección y el vector arriba del listener 0 del motor si está iniciado. |
| `IMusicaBackend * backendMusica() override` | Devuelve este mismo objeto como `IMusicaBackend`. |
| `int abrirPista(const std::string & ruta) override` | Abre el archivo como pista en streaming colgada del bus de música. Devuelve el id de la pista, o 0 si el motor o el bus no están iniciados, la ruta está vacía o no se pudo abrir. |
| `void cerrarPista(int id) override` | Detiene, libera y elimina la pista con ese id; no hace nada si no existe. |
| `bool reproducirPista(int id,float volumen) override` | Fija el volumen de la pista y la arranca. Devuelve `false` si la pista no existe o no pudo arrancar. |
| `void detenerPista(int id) override` | Detiene la pista sin liberarla; no hace nada si no existe. |
| `void volumenPista(int id,float volumen) override` | Fija el volumen de la pista; no hace nada si no existe. |
| `void fijarBuclePista(int id,bool bucle) override` | Activa o desactiva el bucle de la pista; no hace nada si no existe. |
| `void volumenBus(float volumen) override` | Guarda el volumen del bus de música y lo aplica teniendo en cuenta el silencio. |
| `void silenciarBus(bool silenciado) override` | Guarda el estado de silencio del bus de música y reaplica su volumen efectivo. |
| `EstadoPista estadoPista(int id) override` | Devuelve `Terminada` si la pista llegó al final, `Reproduciendo` si está sonando y `Detenida` en otro caso o si no existe. |
| `float posicionPista(int id) override` | Devuelve la posición de la pista en segundos (cursor en frames dividido por la frecuencia de muestreo del motor), o 0 si no existe o no se puede obtener. |
| `float duracionPista(int id) override` | Devuelve la duración de la pista en segundos, o 0 si no existe o su longitud todavía no se conoce. |
| `~MiniAudioBackend()` | Cierra el backend con `cerrar()` y libera el estado interno. |
| `void aplicarVolumenBus()` | Aplica al grupo del bus de música el volumen efectivo: 0 si está silenciado o el volumen guardado en otro caso; no hace nada si el bus no existe. |

## [`Audio/MiniAudioBackend.cpp`](../../FunshiEngineGL/src/Audio/MiniAudioBackend.cpp)

### `struct MiniAudioBackend::Impl`

Estado interno de `MiniAudioBackend`: motor `ma_engine` y, en Android, dispositivo propio; caché de prototipos de efectos decodificados por ruta; mapa de sonidos activos por id; grupos de miniaudio para el bus de efectos y el bus de música con sus volúmenes y silencio; y mapa de pistas de música en streaming por id.

### `struct MiniAudioBackend::Impl::SonidoActivo`

Efecto en reproducción: el `ma_sound` clonado del prototipo y, si es espacial, su última posición en el mundo.

### Funciones libres e internas

| Función | Descripción |
|---|---|
| `void callbackAudioAndroid(ma_device * dev,void * salida,const void *,ma_uint32 frames)` | Callback de datos del dispositivo en Android: lee del `ma_engine` asociado los frames PCM pedidos y los escribe en el buffer de salida. Solo se compila en Android. |

## [`Audio/NullAudioBackend.h`](../../FunshiEngineGL/src/Audio/NullAudioBackend.h)

### `class NullAudioBackend`

Backend de audio y de música sin dispositivo, con operaciones vacías. Permite construir `AudioEngine` sin hardware de audio: las reproducciones devuelven 0, las pistas no se abren y el estado de pista es siempre `Detenida`.

| Función | Descripción |
|---|---|
| `bool iniciar() override` | No abre ningún dispositivo y devuelve `false`. |
| `void cerrar() override` | No hace nada. |
| `int reproducirArchivo(const std::string &,float,bool,const float * =nullptr) override` | No reproduce nada y devuelve 0. |
| `void detener(int) override` | No hace nada. |
| `void detenerTodo() override` | No hace nada. |
| `void setVolumenMaestro(float) override` | No hace nada. |
| `void despachar(float) override` | No hace nada. |
| `void setPosicionSonido(int,float,float,float) override` | No hace nada. |
| `void setListenerPosition(float,float,float) override` | No hace nada. |
| `IMusicaBackend * backendMusica() override` | Devuelve este mismo objeto como `IMusicaBackend`. |
| `int abrirPista(const std::string &) override` | No abre nada y devuelve 0. |
| `void cerrarPista(int) override` | No hace nada. |
| `bool reproducirPista(int,float) override` | No reproduce nada y devuelve `false`. |
| `void detenerPista(int) override` | No hace nada. |
| `void volumenPista(int,float) override` | No hace nada. |
| `void volumenBus(float) override` | No hace nada. |
| `void silenciarBus(bool) override` | No hace nada. |
| `EstadoPista estadoPista(int) override` | Devuelve siempre `EstadoPista::Detenida`. |
| `float posicionPista(int) override` | Devuelve siempre 0. |
| `float duracionPista(int) override` | Devuelve siempre 0. |
