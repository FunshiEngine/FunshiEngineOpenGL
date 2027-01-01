# API Reference — Particulas

[Español](Particulas.md) · **English** · [Português](Particulas.pt.md) · [Русский](Particulas.ru.md) · [Deutsch](Particulas.de.md) · [日本語](Particulas.ja.md)

CPU particle system, without OpenGL dependencies: emission parameters, per-particle state, simulation with a bounded budget and generation of quad geometry for the renderer. Includes effect profiles, with size and color curves, frame atlases and their JSON reading and writing.

Each file of `FunshiEngineGL/src/` is listed with its classes, structs, unions and enums; under each type, a table lists all of its member functions. Functions that do not belong to a type (free, namespace-level or file-internal) are listed at the end of each file.

## [`Particulas/ParametrosEmisor.h`](../../FunshiEngineGL/src/Particulas/ParametrosEmisor.h)

### `struct ParametrosEmisor`

Editable parameters of a particle emitter: amount per second, lifetime, speed and size ranges, initial color, direction and aperture of the emission cone, gravity, drag, and initial rotation with its speed. `SistemaParticulas` reads them when emitting and copies to each particle the ones it needs.

## [`Particulas/Particula.h`](../../FunshiEngineGL/src/Particulas/Particula.h)

### `struct Particula`

State of a live particle: position, velocity, gravity, color, remaining and total lifetime, base and effective size, drag, rotation and its speed, index of its effect profile in the `SistemaParticulas` table (`indicePerfil`), id of the optional texture path that replaces the profile's (`idTexturaOverride`), and initial atlas frame; `kSinIndice` means no profile or path. It is simulated by `SistemaParticulas` and drawn by the renderer.

| Function | Description |
|---|---|
| `bool viva() const` | Returns `true` if the particle has life left. |
| `float fraccionVida() const` | Returns the elapsed lifetime fraction, from 0 at birth to 1 at death; returns 1 if the maximum lifetime is not positive. |

## [`Particulas/ParticulasBuilder.h`](../../FunshiEngineGL/src/Particulas/ParticulasBuilder.h)

### `class ParticulasBuilder`

CPU generator of particle geometry: expands each particle into a two-triangle quad (6 vertices without indices) with size and rotation applied, each vertex with position, UV and RGBA color in 9 floats. Exposes the stride and attribute offsets for configuring the VAO.

| Function | Description |
|---|---|
| `static std::size_t stride()` | Returns the size in bytes of a vertex (9 floats). |
| `static std::size_t offsetPosicion()` | Returns the byte offset of the position within the vertex (0). |
| `static std::size_t offsetUv()` | Returns the byte offset of the UV coordinates within the vertex (3 floats). |
| `static std::size_t offsetColor()` | Returns the byte offset of the color within the vertex (5 floats). |
| `void limpiar()` | Discards the accumulated vertices while keeping the reserved capacity and sets the particle count to 0. |
| `void agregarParticula(const Particula & particula,const float uv[4])` | Adds the particle's quad expanded in the XY plane with the texture region `uv` (u0, v0, u1, v1). |
| `void agregarParticula(const Particula & particula,const float uv[4],const float cameraRight[3],const float cameraUp[3])` | Adds the camera-facing particle quad: expands and rotates each corner along the `cameraRight` and `cameraUp` axes (XY if they are null), assigns the UVs within the `uv` region, and the particle's color. |
| `bool vacio() const` | Returns `true` if there are no accumulated vertices. |
| `std::size_t cantidadVertices() const` | Returns the number of accumulated vertices. |
| `std::size_t cantidadParticulas() const` | Returns the number of particles added. |
| `const float * vertices() const` | Returns a pointer to the accumulated vertices, or `nullptr` if there are none. |
| `std::size_t bytes() const` | Returns the size in bytes of the accumulated vertices. |

## [`Particulas/Perfil/EscritorPerfil.h`](../../FunshiEngineGL/src/Particulas/Perfil/EscritorPerfil.h)

### Free and internal functions

| Function | Description |
|---|---|
| `bool guardarPerfilAJson(const std::string & rutaAbsoluta,const PerfilParticula & perfil,std::string & error)` | Validates the profile (positive minimum lifetime, minimums not greater than maximums, non-negative friction) and writes it as JSON to `rutaAbsoluta`, creating the folder if needed; it only writes the optional fields that have content and converts the rotations to degrees. Returns `false` and describes the reason in `error` if the validation or the write fails. |

## [`Particulas/Perfil/LectorPerfil.h`](../../FunshiEngineGL/src/Particulas/Perfil/LectorPerfil.h)

### Free and internal functions

| Function | Description |
|---|---|
| `bool cargarPerfilDesdeJson(const std::string & rutaAbsoluta,PerfilParticula & out,std::string & error)` | Loads an effect profile from a JSON file, validating the types and ranges of each field (lifetime, velocity, acceleration, drag, size and color curves, blending, rotations in degrees, atlas of 1 to 64 frames per side, atlas mode and frames per second). Writes to `out` only if the whole file is valid; otherwise returns `false` with the reason in `error`. |

## [`Particulas/Perfil/LectorPerfil.cpp`](../../FunshiEngineGL/src/Particulas/Perfil/LectorPerfil.cpp)

### Free and internal functions

| Function | Description |
|---|---|
| `bool leerNumeros(const nlohmann::json & objeto,const char * campo,std::size_t cantidad,std::vector<float> & salida,std::string & error)` | Reads from the JSON object the field `campo` as a JSON array of exactly `cantidad` numbers into `salida`. Returns `true` if the field does not exist, and `false` with the reason in `error` if it does not have the expected shape. |

## [`Particulas/Perfil/PerfilParticula.h`](../../FunshiEngineGL/src/Particulas/Perfil/PerfilParticula.h)

### `struct PerfilParticula`

Particle effect profile: texture, lifetime and speed ranges, acceleration, drag, size multiplier and RGBA color curves by lifetime fraction, additive or alpha blending, random spin ranges, and frame atlas with its selection mode. It is shared between the emitter and its particles.

| Function | Description |
|---|---|
| `int cuadros() const` | Returns the number of frames in the atlas (columns times rows). |
| `int cuadroEn(float fraccion,float edad,int cuadroInicial) const` | Returns the atlas frame for a particle according to the mode: proportional to `fraccion` in `Vida`, `cuadroInicial` in `Azar`, or `cuadroInicial` plus `edad` times `cuadrosPorSegundo` modulo the frame count in `Bucle`. Returns 0 if the atlas has a single frame. |
| `void regionCuadro(int cuadro,float uv[4]) const` | Writes into `uv` the region (u0, v0, u1, v1) of the frame within the texture, traversing the atlas by rows from the top left and with v increasing upward. |
| `bool tieneCurvas() const` | Returns `true` if the profile has a size or color curve. |
| `float multiplicadorTamano(float f) const` | Returns the size multiplier at the lifetime fraction `f`, linearly interpolated between the curve's points; returns 1 if there is no curve. |
| `void colorEn(float f,float salida[4]) const` | Writes to `salida` the RGBA color at lifetime fraction `f`, linearly interpolated between the curve's points; without a curve it writes opaque white. |

### `enum PerfilParticula::ModoAtlas`

How each particle chooses its atlas frame: `Vida` (steps through all frames over its lifetime), `Azar` (a fixed one chosen at birth) or `Bucle` (starts at a random one and advances at `cuadrosPorSegundo`).

## [`Particulas/SistemaParticulas.h`](../../FunshiEngineGL/src/Particulas/SistemaParticulas.h)

### `class SistemaParticulas`

CPU particle simulation with a bounded budget of live particles: emits particles from a point with emitter parameters and an optional profile, integrates drag, gravity and rotation, applies the profile curves and removes dead ones. When the budget is full it discards the oldest one; it uses a `std::mt19937` with a configurable seed for reproducible results. It keeps a table of profiles and another of own texture paths, with one entry per distinct profile or path with live particles and the count of particles that use it: the entry keeps the profile while one of its particles remains, even if the emitter disappears, and releases it when the last one dies.

| Function | Description |
|---|---|
| `explicit SistemaParticulas(std::size_t presupuesto=kPresupuestoPorDefecto)` | Creates the empty system with the given budget (4000 by default) and the random generator with seed 12345. |
| `void emitir(const ParametrosEmisor & parametros,const float origen[3],const std::shared_ptr<const PerfilParticula> & perfil=nullptr,const std::string & texturaOverride=std::string ())` | Creates a particle at `origen` with random lifetime, size, speed and direction within the emitter's ranges and cone; if there is a profile, applies the first point of its curves and adds random spin and atlas frame. If the budget is full it discards the oldest; does nothing if the budget is 0. The profile and the path are registered once in the tables and the particle stores their indices. |
| `void actualizar(float deltaTime)` | Advances the simulation by `deltaTime` seconds: decrements lifetime, applies drag and gravity, integrates position and rotation, updates size and color according to the profile, and removes dead particles. Does nothing if `deltaTime` is not positive. Those that die release their profile and path. |
| `void limpiar()` | Removes all particles. It also empties the profile and path tables. |
| `const std::deque<Particula> & particulas() const` | Returns the collection of live particles, from oldest to newest. |
| `std::size_t cantidad() const` | Returns the number of live particles. |
| `const PerfilParticula * perfil(std::uint32_t indice) const` | Returns the profile of a particle from its `indicePerfil`, or `nullptr` if it has none. |
| `const std::string & texturaOverride(std::uint32_t id) const` | Returns the own texture path of a particle from its `idTexturaOverride`, or an empty string if it has none. |
| `std::size_t perfilesEnUso() const` | Returns the number of distinct profiles with live particles. |
| `std::size_t rutasEnUso() const` | Returns the number of distinct own texture paths with live particles. |
| `std::size_t presupuesto() const` | Returns the maximum budget of live particles. |
| `void fijarPresupuesto(std::size_t nuevo)` | Changes the budget and discards the oldest particles until it is no longer exceeded. The discarded ones release their profile and path. |
| `void fijarSemilla(std::uint32_t semilla)` | Reseeds the random generator with the given seed. |
| `float uniforme(float minimo,float maximo)` | Returns a random number in [`minimo`, `maximo`) by dividing the generator's output by its maximum plus one; returns `minimo` without consuming the generator if the range is empty. |
| `void direccionAleatoria(const float direccion[3],float dispersion,float salida[3])` | Writes to `salida` a random direction within the cone around `direccion`, with a maximum aperture of 90 degrees times `dispersion` and an area-uniform distribution; if `direccion` is null, chooses a random point on the unit sphere. |
| `std::uint32_t registrarPerfil(const std::shared_ptr<const PerfilParticula> & perfil)` | Returns the entry of the profile in the table and adds one use to it: that of the last registered profile, that of an entry in use with that profile, or a free or new one. Returns `kSinIndice` without a profile. |
| `std::uint32_t registrarRuta(const std::string & ruta)` | Same as `registrarPerfil` for an own texture path; returns `kSinIndice` with an empty path. |
| `void soltar(const Particula & particula)` | Subtracts the use of the profile and path of a particle that leaves; the entry left without uses releases the profile or clears the path and becomes free. |

### `struct SistemaParticulas::EntradaPerfil`

Entry of the profile table: the shared profile and the number of live particles that use it.

### `struct SistemaParticulas::EntradaRuta`

Entry of the own texture path table: the path and the number of live particles that use it.

## [`Particulas/SistemaParticulas.cpp`](../../FunshiEngineGL/src/Particulas/SistemaParticulas.cpp)

### Free and internal functions

| Function | Description |
|---|---|
| `void productoVectorial(const float a[3],const float b[3],float salida[3])` | Computes the cross product of `a` and `b` and writes it into `salida`. |
| `float norma(const float v[3])` | Returns the Euclidean norm of the three-component vector. |
| `void normalizar(float v[3])` | Normalizes the vector in place; if its norm is nearly zero it leaves it unchanged. |
