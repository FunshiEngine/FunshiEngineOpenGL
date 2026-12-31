# API Reference — Audio

[Español](Audio.md) · **English** · [Português](Audio.pt.md) · [Русский](Audio.ru.md) · [Deutsch](Audio.de.md) · [日本語](Audio.ja.md)

The engine's audio subsystem. `AudioEngine` queues on its own thread the effect, listener and music commands and executes them on an `IAudioBackend` (miniaudio or null); `GestorMusica` manages the track list, the crossfades and the music bus on an `IMusicaBackend`.

Each file of `FunshiEngineGL/src/` is listed with its classes, structs, unions and enums; under each type, a table lists all of its member functions. Functions that do not belong to a type (free, namespace-level or file-internal) are listed at the end of each file.

## [`Audio/AudioEngine.h`](../../FunshiEngineGL/src/Audio/AudioEngine.h)

### `class AudioEngine`

Facade of the audio subsystem. Enqueues without blocking, on its own worker thread, the effect commands (playback, volume, attenuation and 3D position), the listener commands and the music commands, and executes them on an `IAudioBackend`; without a backend it uses `NullAudioBackend`. Files are referenced by path, and music is played by a `GestorMusica` that lives on the audio thread.

| Function | Description |
|---|---|
| `explicit AudioEngine(std::unique_ptr<IAudioBackend> backend)` | Creates the internal state with the received backend (or a `NullAudioBackend` if it is `nullptr`), enqueues the `Iniciar` command, and launches the audio thread. |
| `AudioEngine()` | Default constructor: delegates to the backend constructor passing `nullptr`, so it uses `NullAudioBackend`. |
| `~AudioEngine()` | Marks the engine as closed, queues the `Cierre` command (which destroys the music player and closes the backend) and waits with `join` for the audio thread to finish draining the queue. |
| `AudioEngine(const AudioEngine &) = delete` | Deleted copy constructor: `AudioEngine` cannot be copied. |
| `AudioEngine & operator =(const AudioEngine &) = delete` | Deleted copy assignment operator: `AudioEngine` cannot be copied. |
| `int reproducir(const std::string & ruta,float volumen=1.0f,bool bucle=false,const float * posicion=nullptr)` | Queues playback of the file at `ruta` with the given volume and loop, without its own attenuation; if it receives `posicion`, the sound is spatial (3D). Delegates to `reproducirConAtenuacion` and returns a handle greater than or equal to 0, or -1 if the path is empty or the file does not exist. |
| `int reproducirConAtenuacion(const std::string & ruta,float volumen,bool bucle,const float * posicion,float distMin,float rolloff,float distMax=150.0f)` | Resolves the relative path against the assets root, checks that the file exists (caching already validated paths) and queues playback with a new handle; if `distMin > 0` and `rolloff >= 0` it applies that 3D attenuation. Returns the handle, or -1 if the path is empty or the file does not exist (reporting it in the log). |
| `void detener(int handle)` | Queues stopping the sound identified by `handle`; the audio thread stops it in the backend and forgets the handle. |
| `void detenerTodo()` | Queues stopping all active effects; the audio thread also discards all registered handles. |
| `void limpiarCacheEfectos()` | Empties the cache of validated paths and queues a command that stops the active effects, releases the backend's decoded buffers and discards the registered handles. |
| `void setVolumenMaestro(float volumen)` | Queues the change of the backend's master volume. |
| `void setVolumenEfectos(float volumen)` | Clamps the volume to a minimum of 0, stores it as the current effects volume and queues its application to the effects bus, which affects all playing effects without touching the music. |
| `float volumenEfectos() const` | Returns, under the mutex, the last requested effects bus volume. |
| `void setVolumenSonido(int handle,float volumen)` | Queues the volume change (clamped to a minimum of 0) of a playing sound; does nothing if `handle` is negative. |
| `void setAtenuacionSonido(int handle,float distMin,float rolloff,float distMax=150.0f)` | Queues the configuration of the 3D attenuation of a playing sound, clamping the minimum distance to 0.01, the `rolloff` to 0 or more and the maximum distance to a value greater than the minimum; does nothing if `handle` is negative. |
| `void setPosicionSonido(int handle,float x,float y,float z)` | Queues the world repositioning of an active sound, so that it follows its object. |
| `void setListenerPosition(float x,float y,float z)` | Queues the new listener position for 3D spatialization; if it differs by less than 1e-4 per axis from the last one sent, it queues nothing. |
| `void setListenerOrientacion(const float frente[3],const float arriba[3])` | Normalizes the listener's forward and up vectors and queues the orientation; does nothing if either is null or of almost zero length, or if it matches (with a tolerance of 1e-4) the last one sent. |
| `void establecerMusicas(const std::vector<std::string> & rutas,bool repetir=true)` | Stores the ordered list of tracks and whether it repeats, and queues sending it to the audio thread's `GestorMusica`. |
| `std::vector<std::string> musicas() const` | Returns a copy of the current music track list, read under the mutex. |
| `bool reproducirMusica(const std::string & ruta,float volumen=1.0f,float duracionFundido=-1.0f,bool bucle=false)` | Resolves the path, checks that the file exists and queues playback of the track with volume, fade and loop, immediately marking the music as playing with that path. A negative `duracionFundido` uses the player's own and 0 switches instantly. Returns `false` if the path is empty or the file does not exist. |
| `void detenerMusica(float duracionFundido=0.0f)` | Queues stopping the music with the given fade-out; if the duration is 0 or less, immediately marks that no music is playing and there is no current track. |
| `bool musicaSonando() const` | Returns `true` if a track is playing according to the last observable state (or the last requested playback); `false` if there is no internal state. |
| `std::string musicaActual() const` | Returns the path of the active track, or of the incoming one during a fade; an empty string if there is none. |
| `void setVolumenMusica(float volumen)` | Queues the volume change of the music bus. |
| `void silenciarMusica(bool silenciado)` | Queues muting or unmuting of the music bus, without losing the requested volume. |
| `void actualizarMusica(float deltaTime)` | Enqueues a music player advance (ongoing fade and automatic move to the next track) with `deltaTime`; it enqueues nothing if the delta is negative or there is no music playing or pending. |
| `void esperarPilaVacia()` | Blocks the calling thread until the queue is empty and no command is running, or until the engine is closed. |
| `std::size_t pendientes() const` | Returns the number of queued commands plus one if a command is running. |

## [`Audio/AudioEngine.cpp`](../../FunshiEngineGL/src/Audio/AudioEngine.cpp)

### `enum (anonymous)::TipoComando`

Internal enumeration that identifies the type of each command in the audio queue: backend startup and shutdown (`Iniciar`, `Cierre`), effects (`Reproducir`, `Detener`, `DetenerTodo`, `LimpiarCacheEfectos`), volumes (`Volumen`, `VolumenEfectos`, `VolumenSonido`), spatialization (`AtenuacionSonido`, `PosicionSonido`, `PosicionListener`, `OrientacionListener`) and music (`EstablecerMusicas`, `ReproducirMusica`, `DetenerMusica`, `VolumenMusica`, `SilenciarMusica`, `TickMusica`).

### `struct (anonymous)::Comando`

Message that the game thread enqueues for the audio thread. Groups the `TipoComando` with every possible argument: handle, path or list of paths, volume, fade duration, time delta, loop, position and up vector, attenuation parameters, mute, playlist repeat and music sequence number.

### `struct AudioEngine::Impl`

Internal state (pimpl) of `AudioEngine`: mutex and condition variable, command queue, worker thread, backend and `GestorMusica`, map from engine handles to backend ids, observable music state with sequence counters, last listener values sent, and cache of paths already validated on disk. The backend is declared before the music manager so that the latter is destroyed first.

| Function | Description |
|---|---|
| `explicit Impl(std::unique_ptr<IAudioBackend> b)` | Constructs the internal state taking ownership of the received backend; the remaining members keep their default values. |

### Free and internal functions

| Function | Description |
|---|---|
| `void ejecutarComando(struct AudioEngine::Impl * imp,const Comando & c)` | Executes a `Comando` on the audio thread against the backend: translates engine handles to backend ids, creates the `GestorMusica` on start and destroys it before closing. After a music command, under the mutex it updates the observable state (playing, active, current track) only if there are no newer unprocessed music commands left. |
| `void bucleAudio(AudioEngine::Impl * imp)` | Body of the audio thread: waits up to 200 ms for a new command or shutdown, executes the extracted command with `ejecutarComando`, calls the backend's `despachar(0.2f)` on each iteration to collect finished sounds, and notifies those waiting on the queue. It ends when the engine is shut down and the queue is empty. |

## [`Audio/ExtensionesAudio.h`](../../FunshiEngineGL/src/Audio/ExtensionesAudio.h)

### Free and internal functions

| Function | Description |
|---|---|
| `inline bool esArchivoAudio(const std::filesystem::path & archivo)` | Returns `true` if the file's extension, lowercased, is `.wav`, `.ogg`, `.mp3` or `.flac`. |

## [`Audio/GestorMusica.h`](../../FunshiEngineGL/src/Audio/GestorMusica.h)

### `class GestorMusica`

Music player: keeps the ordered list of tracks (by path), the current and incoming track, the crossfades between tracks, the automatic advance to the next one, and the bus volume and mute. It knows nothing about threads: it operates on an `IMusicaBackend` and advances with the scene time delta; in the engine it is created and used by the audio thread of `AudioEngine`.

| Function | Description |
|---|---|
| `explicit GestorMusica(IMusicaBackend & backend)` | Constructs the player on the given music backend, with no tracks, no playback, the bus at volume 1, a default fade of 2 seconds, and playlist repeat enabled. |
| `~GestorMusica()` | Stops and closes in the backend all tracks the player has open (current, next and those of the fade in progress). |
| `GestorMusica(const GestorMusica &) = delete` | Deleted copy constructor: `GestorMusica` cannot be copied. |
| `GestorMusica & operator =(const GestorMusica &) = delete` | Deleted copy assignment operator: `GestorMusica` cannot be copied. |
| `void establecerPistas(const std::vector<std::string> & rutas)` | Replaces the track list with the received paths, in the same order, discarding empty ones. |
| `void anadirPista(const std::string & ruta)` | Appends the path to the end of the track list; ignores empty paths. |
| `void limpiarPistas()` | Empties the track list. |
| `std::vector<std::string> pistas() const` | Returns a copy of the track list in playback order. |
| `bool tienePista(const std::string & ruta) const` | Returns `true` if the path is in the track list. |
| `int indiceDe(const std::string & ruta) const` | Returns the position of the path in the track list, or -1 if it is not there. |
| `void establecerRepetirLista(bool repetir)` | Defines whether, when the last track ends, playback returns to the first one (`true`) or the music stops (`false`). |
| `bool repetirLista() const` | Returns whether the track list repeats when it finishes. |
| `bool reproducir(const std::string & ruta,float volumen=1.0f,float duracionFundido=-1.0f,bool bucle=false)` | Plays the track at `ruta` with volume clamped to [0, 1]. If that track is already fading in or playing, it only adjusts volume and loop without restarting it; otherwise it starts a crossfade (default duration if negative, immediate if 0). Returns `false` if the path is empty or the backend could not open it. |
| `bool reproducirSiguiente(float volumen=1.0f,float duracionFundido=-1.0f)` | Starts a crossfade to the next track in the list. Returns `false` if there is no next track (empty list, current track not in the list, or end without repeat) or if it could not be opened. |
| `void detener(float duracionFundido=0.0f)` | Cancels any track that was fading in and, if there is a current track, stops it: with `duracionFundido > 0` it starts a fade-out to volume 0; otherwise, stops and closes it immediately and clears the current state. |
| `void volumenBus(float volumen)` | Sets the music bus volume, clamped to [0, 1], and applies it in the backend. |
| `float volumenBusActual() const` | Returns the music bus volume. |
| `void silenciarBus(bool silenciado)` | Stores and applies the music bus mute in the backend. |
| `bool busSilenciado() const` | Returns whether the music bus is muted. |
| `void duracionFundido(float segundos)` | Sets the default fade duration in seconds (minimum 0). |
| `float duracionFundidoActual() const` | Returns the default fade duration in seconds. |
| `void actualizar(float deltaTime)` | Advances the player: progresses the ongoing fade or, if the current track finished, restarts it if it loops or moves to the next one in the list (or stops if there is none). Without a loop, it starts the crossfade toward the next track when the current one has at most the fade duration left. |
| `const std::string & pistaActual() const` | Returns the path of the playing track; empty if there is none. |
| `const std::string & pistaSiguiente() const` | Returns the path of the track fading in during the current fade; empty if there is none. |
| `bool sonando() const` | Returns `true` if there is a current track or a track fading in. |
| `bool enFundido() const` | Returns `true` if a fade is in progress. |
| `float progresoFundido() const` | Returns the progress of the current fade between 0 and 1 (0 if there is no fade). |
| `bool iniciarCambio(const std::string & ruta,float volumen,float duracionFundido,bool bucle=false)` | Cancels any entry in progress, opens the new track, starts it at volume 0 and configures a fade from the current track to it; with duration 0 it completes the change instantly. Returns `false` if the path is empty or the backend could not open or play it. |
| `void avanzarFundido(float deltaTime)` | Adds `deltaTime` to the fade, computes the progress in [0, 1], linearly lowers the outgoing track's volume and raises the incoming one's toward the target; on reaching 1 it completes the fade. |
| `void completarFundido()` | Ends the fade: stops and closes the outgoing track, leaves the incoming one at the target volume and makes it the current track, and resets the next-track and fade state. |
| `void cancelarEntrada()` | If there is an active fade, stops and closes the incoming track and resets the fade and the next-track state, leaving the current track as it was. |
| `std::string rutaSiguienteDeLista() const` | Returns the path that follows the current track: the first one if nothing is playing, empty if the current one is not in the list or the end was reached without repeat, and the first one at the end with repeat. |

### `struct GestorMusica::Fundido`

State of an ongoing fade: whether it is active, ids of the outgoing and incoming tracks (0 if none), duration, elapsed time and progress, outgoing, incoming and target volumes, playlist indices of both tracks, and whether the incoming track plays in a loop.

## [`Audio/GestorMusica.cpp`](../../FunshiEngineGL/src/Audio/GestorMusica.cpp)

### Free and internal functions

| Function | Description |
|---|---|
| `float limitar(float valor,float minimo,float maximo)` | Returns `valor` clamped to the interval [`minimo`, `maximo`]. |

## [`Audio/IAudioBackend.h`](../../FunshiEngineGL/src/Audio/IAudioBackend.h)

### `class IAudioBackend`

Sound effects backend interface to which `AudioEngine` delegates all playback: opening and closing the device, playing 2D or 3D files, volumes, attenuation, sound and listener position, and collection of finished sounds. It may also provide an `IMusicaBackend`; it is implemented by `MiniAudioBackend` (miniaudio) and `NullAudioBackend` (no device).

| Function | Description |
|---|---|
| `virtual ~IAudioBackend() = default` | Default virtual destructor. |
| `virtual bool iniciar() = 0` | Opens the audio device. Returns `false` if no hardware is available or the driver could not be initialized. |
| `virtual void cerrar() = 0` | Closes the audio device and releases its resources. |
| `virtual int reproducirArchivo(const std::string & ruta,float volumen,bool bucle,const float * posicion=nullptr) = 0` | Plays an audio file with volume and loop; if it receives `posicion`, the sound is spatial (3D) and placed at that coordinate, and if it is `nullptr` it is global (2D). Returns an id greater than 0 if it started, or 0 if it could not be played. |
| `virtual void detener(int id) = 0` | Stops the sound with the given id. |
| `virtual void detenerTodo() = 0` | Stops all active effect sounds. |
| `virtual void limpiarCacheEfectos()` | Releases the cache of decoded effects; the default implementation does nothing. |
| `virtual void setVolumenMaestro(float volumen) = 0` | Sets the device's master volume. |
| `virtual void setVolumenEfectos(float)` | Sets the effects bus volume, which affects all active effects live without touching the music; the default implementation does nothing. |
| `virtual void setVolumenSonido(int,float)` | Changes the volume of a playing sound; the default implementation does nothing. |
| `virtual void setAtenuacionSonido(int,float,float,float)` | Configures a sound's 3D attenuation (minimum distance, `rolloff` factor and maximum distance); the default implementation does nothing. |
| `virtual void setPosicionSonido(int id,float x,float y,float z) = 0` | Repositions an active sound in the world. |
| `virtual void setListenerPosition(float x,float y,float z) = 0` | Positions the listener (camera) for 3D spatialization. |
| `virtual void setListenerOrientacion(float,float,float,float,float,float)` | Orients the listener with the world forward (`fx`, `fy`, `fz`) and up (`ux`, `uy`, `uz`) vectors; the default implementation does nothing. |
| `virtual void despachar(float deltaTime) = 0` | Collects and releases the sounds that finished on their own; `deltaTime` is the seconds since the previous call. |
| `virtual IMusicaBackend * backendMusica()` | Returns this backend's music contract; the default implementation returns `nullptr` (no music). |

## [`Audio/IMusicaBackend.h`](../../FunshiEngineGL/src/Audio/IMusicaBackend.h)

### `enum EstadoPista`

State of a music track: `Detenida` (not playing), `Reproduciendo` (playing) or `Terminada` (reached the end and is not looping).

### `class IMusicaBackend`

Minimal interface that `GestorMusica` needs to play tracks: opening and closing tracks, playing and stopping them, changing their volume and loop, controlling bus volume and mute, and querying state, position and duration. It is implemented by `MiniAudioBackend` and `NullAudioBackend`.

| Function | Description |
|---|---|
| `virtual ~IMusicaBackend() = default` | Default virtual destructor. |
| `virtual int abrirPista(const std::string & ruta) = 0` | Prepares a track by opening the file. Returns an identifier greater than 0, or 0 if it could not be opened. |
| `virtual void cerrarPista(int id) = 0` | Releases the track: stops playback and frees its resources. |
| `virtual bool reproducirPista(int id,float volumen) = 0` | Starts the track with the given volume (0 to 1). Returns `false` if the track does not exist in the backend. |
| `virtual void detenerPista(int id) = 0` | Stops the track. |
| `virtual void volumenPista(int id,float volumen) = 0` | Sets the volume of a track (0 to 1), even while it is playing. |
| `virtual void fijarBuclePista(int id,bool bucle)` | Enables or disables a track's native looping; the default implementation does nothing. |
| `virtual void volumenBus(float volumen) = 0` | Sets the combined volume of all music tracks (0 to 1). |
| `virtual void silenciarBus(bool silenciado) = 0` | Mutes or unmutes the music bus without losing the requested volume. |
| `virtual EstadoPista estadoPista(int id) = 0` | Returns the track's `EstadoPista`. |
| `virtual float posicionPista(int id) = 0` | Returns the track's playback position in seconds (0 if it is not known). |
| `virtual float duracionPista(int id) = 0` | Returns the total duration of the track in seconds (0 if it is not yet known, as in a streaming track). |

## [`Audio/MiniAudioBackend.h`](../../FunshiEngineGL/src/Audio/MiniAudioBackend.h)

### `class MiniAudioBackend`

Concrete audio backend based on miniaudio that implements `IAudioBackend` and `IMusicaBackend`. Effects are decoded into memory once per path and cloned per playback on an effects bus, with inverse attenuation for 3D sounds; music tracks are opened in streaming mode on a music bus with its own volume.

| Function | Description |
|---|---|
| `MiniAudioBackend()` | Creates the internal state without initializing the miniaudio engine. |
| `bool iniciar() override` | Initializes `ma_engine` in stereo with 10 ms periods (on Android, with its own low-latency AAudio device at 48 kHz), creates the music bus and the effects bus and applies their volumes. Returns `true` if it was already started or was started, and `false` if the engine, the device or the music bus could not be created. |
| `void cerrar() override` | If initialized, releases the effects cache, stops and closes all tracks, destroys the effects and music buses, stops its own device and uninitializes the engine. |
| `int reproducirArchivo(const std::string & ruta,float volumen,bool bucle,const float * posicion=nullptr) override` | Starts the backend if needed, obtains or decodes and caches the file's prototype and clones it into a new sound on the effects bus with volume and loop; with `posicion` it places it in 3D with default inverse attenuation, and without it disables spatialization. Returns the sound id, or 0 if it could not be initialized, decoded or started. |
| `void detener(int id) override` | Stops and releases the active sound with that id; does nothing if it does not exist. |
| `void detenerTodo() override` | Stops and releases all active effect sounds. |
| `void limpiarCacheEfectos() override` | Stops all active effects and releases the decoded prototypes from the cache; if the engine is not started, it only empties the cache. |
| `void setVolumenMaestro(float volumen) override` | Sets the volume of the `ma_engine` if it is initialized. |
| `void setVolumenEfectos(float volumen) override` | Stores the effects volume clamped to a minimum of 0 and applies it to the effects bus if it exists. |
| `void setVolumenSonido(int id,float volumen) override` | Sets the volume (minimum 0) of the active sound with that id; does nothing if it does not exist. |
| `void setAtenuacionSonido(int id,float distMin,float rolloff,float distMax) override` | Applies to the active sound the inverse attenuation model with minimum distance (at least 0.01), `rolloff` (at least 0) and maximum distance (greater than the minimum); does nothing if the id does not exist. |
| `void despachar(float deltaTime) override` | Walks the active sounds and releases and removes those that reached the end. |
| `void setPosicionSonido(int id,float x,float y,float z) override` | Stores and applies the new position of the active sound with that id; does nothing if it does not exist. |
| `void setListenerPosition(float x,float y,float z) override` | Positions the engine's listener 0 if it is initialized. |
| `void setListenerOrientacion(float fx,float fy,float fz,float ux,float uy,float uz) override` | Sets the direction and up vector of the engine's listener 0 if it is initialized. |
| `IMusicaBackend * backendMusica() override` | Returns this same object as an `IMusicaBackend`. |
| `int abrirPista(const std::string & ruta) override` | Opens the file as a streaming track attached to the music bus. Returns the track id, or 0 if the engine or the bus are not initialized, the path is empty, or it could not be opened. |
| `void cerrarPista(int id) override` | Stops, releases and removes the track with that id; does nothing if it does not exist. |
| `bool reproducirPista(int id,float volumen) override` | Sets the track's volume and starts it. Returns `false` if the track does not exist or could not start. |
| `void detenerPista(int id) override` | Stops the track without releasing it; does nothing if it does not exist. |
| `void volumenPista(int id,float volumen) override` | Sets the track's volume; does nothing if it does not exist. |
| `void fijarBuclePista(int id,bool bucle) override` | Enables or disables the track's looping; does nothing if it does not exist. |
| `void volumenBus(float volumen) override` | Stores the music bus volume and applies it taking the mute into account. |
| `void silenciarBus(bool silenciado) override` | Stores the music bus mute state and reapplies its effective volume. |
| `EstadoPista estadoPista(int id) override` | Returns `Terminada` if the track reached the end, `Reproduciendo` if it is playing and `Detenida` otherwise or if it does not exist. |
| `float posicionPista(int id) override` | Returns the track's position in seconds (cursor in frames divided by the engine's sample rate), or 0 if it does not exist or cannot be obtained. |
| `float duracionPista(int id) override` | Returns the track's duration in seconds, or 0 if it does not exist or its length is not yet known. |
| `~MiniAudioBackend()` | Closes the backend with `cerrar()` and releases the internal state. |
| `void aplicarVolumenBus()` | Applies the effective volume to the music bus group: 0 if it is muted or the stored volume otherwise; does nothing if the bus does not exist. |

## [`Audio/MiniAudioBackend.cpp`](../../FunshiEngineGL/src/Audio/MiniAudioBackend.cpp)

### `struct MiniAudioBackend::Impl`

Internal state of `MiniAudioBackend`: `ma_engine` engine and, on Android, its own device; cache of decoded effect prototypes by path; map of active sounds by id; miniaudio groups for the effects bus and the music bus with their volumes and mute; and map of streaming music tracks by id.

### `struct MiniAudioBackend::Impl::SonidoActivo`

Effect being played: the `ma_sound` cloned from the prototype and, if it is spatial, its last position in the world.

### Free and internal functions

| Function | Description |
|---|---|
| `void callbackAudioAndroid(ma_device * dev,void * salida,const void *,ma_uint32 frames)` | Device data callback on Android: reads the requested PCM frames from the associated `ma_engine` and writes them to the output buffer. It is only compiled on Android. |

## [`Audio/NullAudioBackend.h`](../../FunshiEngineGL/src/Audio/NullAudioBackend.h)

### `class NullAudioBackend`

Audio and music backend without a device, with empty operations. Allows building `AudioEngine` without audio hardware: playbacks return 0, tracks are not opened and the track state is always `Detenida`.

| Function | Description |
|---|---|
| `bool iniciar() override` | Opens no device and returns `false`. |
| `void cerrar() override` | Does nothing. |
| `int reproducirArchivo(const std::string &,float,bool,const float * =nullptr) override` | Plays nothing and returns 0. |
| `void detener(int) override` | Does nothing. |
| `void detenerTodo() override` | Does nothing. |
| `void setVolumenMaestro(float) override` | Does nothing. |
| `void despachar(float) override` | Does nothing. |
| `void setPosicionSonido(int,float,float,float) override` | Does nothing. |
| `void setListenerPosition(float,float,float) override` | Does nothing. |
| `IMusicaBackend * backendMusica() override` | Returns this same object as an `IMusicaBackend`. |
| `int abrirPista(const std::string &) override` | Opens nothing and returns 0. |
| `void cerrarPista(int) override` | Does nothing. |
| `bool reproducirPista(int,float) override` | Plays nothing and returns `false`. |
| `void detenerPista(int) override` | Does nothing. |
| `void volumenPista(int,float) override` | Does nothing. |
| `void volumenBus(float) override` | Does nothing. |
| `void silenciarBus(bool) override` | Does nothing. |
| `EstadoPista estadoPista(int) override` | Always returns `EstadoPista::Detenida`. |
| `float posicionPista(int) override` | Always returns 0. |
| `float duracionPista(int) override` | Always returns 0. |
