# Referencia de API — Rendering

**Español** · [English](Rendering.en.md) · [Português](Rendering.pt.md) · [Русский](Rendering.ru.md) · [Deutsch](Rendering.de.md) · [日本語](Rendering.ja.md)

Cada archivo de `FunshiEngineGL/src/` aparece con sus clases, structs, uniones y enums; debajo de cada tipo, una tabla con todas sus funciones miembro. Las funciones que no pertenecen a un tipo (libres, de un namespace o internas del archivo) se listan al final de cada archivo.

## Rendering/Backend

Capa de abstracción gráfica del motor. `IRenderBackend` define el contrato por handles opacos para mallas, lotes de líneas y partículas, texturas 2D, arreglos y cubemaps, programas de shaders y uniforms, render targets, mapas de sombras, lectura de píxeles y estado del pipeline; `OpenGL3Backend` lo implementa sobre OpenGL 3.3 core u OpenGL ES 3 con funciones cargadas por puntero, `CapacidadesGrafico` describe las funciones opcionales del contexto real y `CacheEstadoGL` anota el estado de GL que cambia en cada dibujo para no repetir llamadas.

### [`Rendering/Backend/CacheEstadoGL.h`](../../FunshiEngineGL/src/Rendering/Backend/CacheEstadoGL.h)

#### `class Rendering::Backend::CacheEstadoGL`

Copia del estado de OpenGL que el backend cambia en cada dibujo: programa en uso, mezcla y su función, prueba y máscara de profundidad, desplazamiento de polígonos, unidad de textura activa y textura enlazada en cada (unidad, objetivo) de las primeras 32 unidades. No llama a GL: cada método recibe el valor que se quiere fijar, lo anota y devuelve `true` solo si difiere del anotado o este es desconocido, es decir, cuando la llamada a GL hace falta. Solo es válida si todo cambio de ese estado pasa por ella; tras código que toca GL por su cuenta o un contexto nuevo se invalida.

| Función | Descripción |
|---|---|
| `CacheEstadoGL()` | Construye la copia con todo el estado desconocido. |
| `void invalidar()` | Olvida todo el estado anotado, incluidas la unidad activa y las texturas: la próxima llamada de cada estado devuelve `true`. |
| `bool programa(std::uint32_t nombre)` | Anota el programa en uso (`glUseProgram`); devuelve `true` si cambió. |
| `void programaBorrado(std::uint32_t nombre)` | Si `nombre` es el programa anotado, lo vuelve desconocido (GL puede reutilizar el nombre). |
| `bool mezcla(bool activa)` | Anota si `GL_BLEND` está activa; devuelve `true` si cambió. |
| `bool funcionMezcla(int modo)` | Anota la función de mezcla, identificada por el modo de mezcla del backend; devuelve `true` si cambió. |
| `bool pruebaProfundidad(bool activa)` | Anota si `GL_DEPTH_TEST` está activa; devuelve `true` si cambió. |
| `bool mascaraProfundidad(bool escribe)` | Anota el valor de `glDepthMask`; devuelve `true` si cambió. |
| `bool desplazamiento(bool activo)` | Anota si `GL_POLYGON_OFFSET_FILL` está activo; devuelve `true` si cambió. |
| `bool valoresDesplazamiento(float factor,float unidades)` | Anota el factor y las unidades de `glPolygonOffset`; devuelve `true` si alguno cambió. |
| `bool unidadActiva(int unidad)` | Anota la unidad de textura activa (`glActiveTexture`); devuelve `true` si cambió. |
| `bool textura(ObjetivoTextura objetivo,std::uint32_t nombre)` | Anota la textura enlazada en el objetivo de la unidad activa (`glBindTexture`), también para las creaciones y subidas que enlazan en ella; devuelve `true` si cambió. Con la unidad activa desconocida o fuera de las anotadas devuelve `true` sin anotar. |
| `void texturaBorrada(std::uint32_t nombre)` | Vuelve desconocidas las unidades y objetivos que tenían enlazada la textura `nombre`. |
| `static bool cambiarBool(int & anotado,bool valor)` | Anota un estado booleano y devuelve `true` si difería del anotado. |

#### `enum Rendering::Backend::CacheEstadoGL::ObjetivoTextura`

Objetivo de enlace de una textura dentro de una unidad: `Textura2D`, `Cubo` o `Arreglo2D`; cada uno se anota por separado.

### [`Rendering/Backend/CapacidadesGrafico.h`](../../FunshiEngineGL/src/Rendering/Backend/CapacidadesGrafico.h)

#### `struct Rendering::CapacidadesGrafico`

Capacidades reales del contexto gráfico: versión mayor y menor, si es OpenGL ES y si hay shaders de cómputo, dibujo indirecto, dibujo múltiple de rangos y lectura asíncrona con fences y PBO. Sin contexto todos los campos quedan en `false`/0; se usa para elegir caminos opcionales del render y en las estadísticas.

### [`Rendering/Backend/GLFuncs.h`](../../FunshiEngineGL/src/Rendering/Backend/GLFuncs.h)

#### Funciones libres e internas

| Función | Descripción |
|---|---|
| `template<typename T> inline void cargarFuncion(const char * nombre,T & destino)` | Si el puntero `destino` es nulo, lo resuelve por nombre con `eglGetProcAddress` en OpenGL ES o `glfwGetProcAddress` en escritorio. |
| `inline bool init()` | Resuelve los punteros de las funciones de OpenGL que usa el backend (asignación directa en OpenGL ES, carga por nombre en escritorio) y devuelve `true` solo si se resolvieron todas las obligatorias; el resultado queda en `inicializado`. |
| `inline bool available()` | Indica si la última carga de funciones de OpenGL resolvió todas las obligatorias. |
| `inline bool instanciadoDisponible()` | Indica si están disponibles las funciones de dibujo instanciado (divisor de atributos, dibujo instanciado y deshabilitar atributos). |
| `inline bool lecturaAsincronaDisponible()` | Indica si están disponibles las funciones de lectura asíncrona (fences y mapeo de buffers). |

### [`Rendering/Backend/IRenderBackend.h`](../../FunshiEngineGL/src/Rendering/Backend/IRenderBackend.h)

#### `struct Rendering::Backend::MeshData`

Geometría en CPU para subir a la GPU: punteros y cantidades de vértices, normales, UV, tangentes, bitangentes, índices y, opcionalmente, identificadores y pesos de huesos (4 flotantes por vértice) para skinning.

#### `enum Rendering::Backend::TextureFilter`

Filtro de muestreo de texturas 2D: `Linear` (suavizado, por defecto) o `Nearest` (bordes nítidos para pixel art).

#### `enum Rendering::Backend::TextureFormat`

Formato de píxel de una imagen 2D: `RGBA8` (4 bytes, color), `R8` (1 byte, máscaras) o `R16` (un `uint16_t`, alturas que el shader lee en [0, 1]).

#### `struct Rendering::Backend::Image2D`

Imagen en CPU para crear o actualizar texturas 2D: ancho, alto, puntero a los píxeles, formato, si se generan mipmaps, filtro y si se ajusta al borde.

#### `enum Rendering::Backend::DepthFunc`

Función de comparación de profundidad expuesta por la interfaz: `Less` (la base del pipeline) o `LessEqual` (acepta fragmentos en el plano lejano, usada para el fondo del Skybox).

#### `enum Rendering::Backend::BlendMode`

Modo de mezcla de un lote: `Alpha` (mezcla normal con lo que hay debajo) o `Additive` (suma el color).

#### `class Rendering::Backend::IRenderBackend`

Contrato del backend gráfico: crea y destruye recursos de GPU por handles opacos (mallas, lotes de líneas y partículas, texturas 2D, arreglos, cubemaps, programas, render targets y objetivos de profundidad), dibuja con el pipeline programable y controla el estado del framebuffer. La implementa `OpenGL3Backend`; los consumidores del motor no usan la API gráfica directamente.

| Función | Descripción |
|---|---|
| `virtual ~IRenderBackend() = default` | Destructor virtual por defecto. |
| `virtual bool init() = 0` | Método virtual puro: carga las funciones de la API gráfica y devuelve `false` si el pipeline moderno no está disponible. |
| `virtual bool available() const = 0` | Método virtual puro: indica si el backend quedó inicializado y utilizable. |
| `virtual void shutdown()` | Libera los recursos internos del backend mientras el contexto gráfico sigue vivo; la implementación por defecto no hace nada. |
| `virtual Handle createMesh(const MeshData & data) = 0` | Método virtual puro: sube la geometría de `data` a la GPU y devuelve el handle de la malla. |
| `virtual void destroyMesh(Handle mesh) = 0` | Método virtual puro: libera la malla del handle dado. |
| `virtual void drawMesh(Handle mesh,unsigned int firstIndex,unsigned int indexCount) = 0` | Método virtual puro: dibuja `indexCount` índices de la malla a partir de `firstIndex`. |
| `virtual void drawMeshRangos(Handle mesh,const unsigned int * inicios,const unsigned int * cantidades,unsigned int rangos)` | Dibuja varios rangos de índices de la misma malla; la implementación por defecto llama a `drawMesh` una vez por rango. |
| `virtual bool soportaInstanciado() const` | Indica si el backend admite dibujo instanciado; por defecto devuelve `false`. |
| `virtual CapacidadesGrafico capacidades() const` | Devuelve las capacidades reales del contexto gráfico; por defecto todas apagadas. |
| `virtual void drawMeshInstanced(Handle,const float *,unsigned int,unsigned int,unsigned int)` | Dibuja `cantidad` instancias de un rango de la malla con las matrices de modelo dadas (16 flotantes por instancia); la implementación por defecto no hace nada. |
| `virtual Handle createLineBatch(const float * vertices,std::size_t vertexCount) = 0` | Método virtual puro: crea un lote de líneas con los vértices expandidos por `LineBuilder` (12 flotantes por vértice) y devuelve su handle. |
| `virtual void destroyLineBatch(Handle batch) = 0` | Método virtual puro: libera el lote de líneas. |
| `virtual void updateLineBatch(Handle batch,const float * vertices,std::size_t vertexCount) = 0` | Método virtual puro: vuelve a subir los vértices del lote de líneas existente. |
| `virtual void drawLineBatch(Handle batch,unsigned int vertexCount) = 0` | Método virtual puro: dibuja `vertexCount` vértices del lote de líneas como triángulos. |
| `virtual Handle createParticulasBatch(const float * vertices,std::size_t vertexCount) = 0` | Método virtual puro: crea un lote de partículas con los vértices de `ParticulasBuilder` (9 flotantes por vértice: posición, UV y RGBA) y devuelve su handle. |
| `virtual void destroyParticulasBatch(Handle batch) = 0` | Método virtual puro: libera el lote de partículas. |
| `virtual void updateParticulasBatch(Handle batch,const float * vertices,std::size_t vertexCount) = 0` | Método virtual puro: vuelve a subir los vértices del lote de partículas existente. |
| `virtual void drawParticulasBatch(Handle batch,unsigned int vertexCount) = 0` | Método virtual puro: dibuja `vertexCount` vértices del lote de partículas como triángulos. |
| `virtual Handle createTexture2D(const Image2D & image) = 0` | Método virtual puro: crea una textura 2D a partir de la imagen y devuelve su handle. |
| `virtual void destroyTexture2D(Handle texture) = 0` | Método virtual puro: libera la textura 2D. |
| `virtual void bindTexture2D(Handle texture,int unit) = 0` | Método virtual puro: liga la textura 2D en la unidad de textura `unit`. |
| `virtual void updateTexture2D(Handle texture,const Image2D & image) = 0` | Método virtual puro: reescribe el contenido de una textura 2D; si las dimensiones coinciden sube los píxeles sin reasignar el almacenamiento y si cambian lo reasigna. |
| `virtual void updateTexture2DRegion(Handle texture,int x,int y,const Image2D & image) = 0` | Método virtual puro: reescribe un rectángulo de una textura 2D a partir de (`x`, `y`) con los píxeles de la imagen en el formato de la textura. |
| `virtual Handle createTexture2DArray(const DescArregloTexturas2D &)` | Crea un array de texturas 2D vacío según el descriptor; la implementación por defecto devuelve `kInvalidHandle`. |
| `virtual void destroyTexture2DArray(Handle)` | Libera un array de texturas 2D; la implementación por defecto no hace nada. |
| `virtual void bindTexture2DArray(Handle,int)` | Liga un array de texturas 2D en una unidad de textura; la implementación por defecto no hace nada. |
| `virtual void updateTexture2DArray(Handle,int,int,int,const Image2D &)` | Escribe un rectángulo de una capa del array con los píxeles de la imagen; la implementación por defecto no hace nada. |
| `virtual void generateMipmaps2DArray(Handle)` | Regenera la cadena de mipmaps de un array creado con mipmaps; la implementación por defecto no hace nada. |
| `virtual Handle createTextureCube(const ImageCube & image) = 0` | Método virtual puro: crea una textura cubemap a partir de las seis caras y devuelve su handle. |
| `virtual void destroyTextureCube(Handle texture) = 0` | Método virtual puro: libera la textura cubemap. |
| `virtual void bindTextureCube(Handle texture,int unit) = 0` | Método virtual puro: liga la textura cubemap en la unidad de textura `unit`. |
| `virtual Handle createProgram(const char * vertexSource,const char * fragmentSource) = 0` | Método virtual puro: compila y enlaza un programa de shaders a partir de los fuentes de vértice y fragmento y devuelve su handle; puede lanzar una excepción propia del backend si falla. |
| `virtual void destroyProgram(Handle program) = 0` | Método virtual puro: libera el programa de shaders. |
| `virtual void useProgram(Handle program) = 0` | Método virtual puro: activa el programa de shaders. |
| `virtual int uniformLocation(Handle program,const char * name) = 0` | Método virtual puro: devuelve la ubicación del uniform `name` en el programa. |
| `virtual void setUniformMat4(int location,const glm::mat4 & value) = 0` | Método virtual puro: sube una matriz 4x4 al uniform de la ubicación dada. |
| `virtual void setUniformMat4Array(int location,const glm::mat4 * values,int count)` | Sube un array de `count` matrices 4x4; la implementación por defecto sube solo la primera. |
| `virtual void setUniformMat3(int location,const glm::mat3 & value) = 0` | Método virtual puro: sube una matriz 3x3 al uniform. |
| `virtual void setUniformVec2(int,float,float)` | Sube un `vec2` al uniform; la implementación por defecto no hace nada. |
| `virtual void setUniformVec3(int location,const glm::vec3 & value) = 0` | Método virtual puro: sube un `vec3` al uniform. |
| `virtual void setUniformVec4(int location,const float * value) = 0` | Método virtual puro: sube un `vec4` (cuatro flotantes) al uniform. |
| `virtual void setUniformFloat(int location,float value) = 0` | Método virtual puro: sube un flotante al uniform. |
| `virtual void setUniformInt(int location,int value) = 0` | Método virtual puro: sube un entero al uniform. |
| `virtual Handle createRenderTarget(int width,int height) = 0` | Método virtual puro: crea un render target con textura de color de `width` por `height` y devuelve su handle. |
| `virtual void destroyRenderTarget(Handle target) = 0` | Método virtual puro: libera el render target. |
| `virtual void bindRenderTarget(Handle target) = 0` | Método virtual puro: liga el render target como framebuffer de destino. |
| `virtual void bindDefaultFramebuffer() = 0` | Método virtual puro: liga el framebuffer por defecto de la ventana. |
| `virtual Handle renderTargetColorTexture(Handle target) const = 0` | Método virtual puro: devuelve el handle de la textura de color del render target. |
| `virtual Handle renderTargetDepthTexture(Handle) const` | Devuelve el handle de la textura de profundidad del render target; por defecto `kInvalidHandle`. |
| `virtual std::uint64_t iniciarLecturaColor(Handle,int,int)` | Inicia la copia asíncrona del color de un render target a memoria sin esperar a la GPU y devuelve un número de copia creciente, o 0 si no es posible; la implementación por defecto devuelve 0. |
| `virtual bool tomarLecturaColor(std::vector<std::uint8_t> &,int &,int &,std::uint64_t &)` | Si alguna copia asíncrona terminó, deja la más reciente en `rgba` con su tamaño y número de copia y devuelve `true` sin esperar; la implementación por defecto devuelve `false`. |
| `virtual Handle createDepthTarget(int size) = 0` | Método virtual puro: crea un objetivo de profundidad cuadrado de lado `size` (mapa de sombras) y devuelve su handle. |
| `virtual Handle createDepthTargetCubo(int size) = 0` | Método virtual puro: crea un objetivo de profundidad de cubemap de lado `size` con un framebuffer por cara para luces puntuales. |
| `virtual void bindDepthTargetCuboFace(Handle fbo,int cara) = 0` | Método virtual puro: liga el framebuffer del cubemap de profundidad y adjunta la cara `cara` (0 a 5) como destino. |
| `virtual void destroyDepthTarget(Handle target) = 0` | Método virtual puro: libera el objetivo de profundidad. |
| `virtual void bindDepthTarget(Handle target) = 0` | Método virtual puro: liga el objetivo de profundidad como destino y ajusta el viewport a su lado. |
| `virtual Handle depthTargetTexture(Handle target) const = 0` | Método virtual puro: devuelve el handle de la textura de profundidad del objetivo. |
| `virtual bool soportaCopiaProfundidad() const` | Indica si el backend puede copiar buffers de profundidad entre objetivos; por defecto `false`. |
| `virtual bool copyDepthTarget(Handle,Handle,int=-1)` | Copia la profundidad entre dos objetivos del mismo tamaño (cara negativa para 2D o 0 a 5 para un cubemap) y deja ligado el destino; la implementación por defecto devuelve `false`. |
| `virtual void * imguiTextureId(Handle texture) const = 0` | Método virtual puro: devuelve el handle de textura como descriptor opaco para `ImGui::Image`. |
| `virtual void setViewport(int x,int y,int width,int height) = 0` | Método virtual puro: fija el viewport del framebuffer actual. |
| `virtual void clearScreen(const float color[3]) = 0` | Método virtual puro: limpia el color y la profundidad del framebuffer actual con el color dado. |
| `virtual void clearScreenRgba(const float color[4])` | Limpia el framebuffer con un color RGBA; la implementación por defecto delega en `clearScreen`. |
| `virtual void clearDepth()` | Limpia solo el buffer de profundidad; la implementación por defecto no hace nada. |
| `virtual void applyBaseState() = 0` | Método virtual puro: aplica el estado base del contexto recién creado (test de profundidad y multisample). |
| `virtual void invalidarEstadoCacheado()` | Olvida el estado que el backend tiene anotado para no repetir llamadas (programa, mezcla, profundidad, texturas por unidad); se llama después de código que cambia el estado sin pasar por el backend, como el dibujo de ImGui. La implementación por defecto no hace nada. |
| `virtual void setClearColor(const float color[3]) = 0` | Método virtual puro: fija el color de limpieza del framebuffer. |
| `virtual const char * diagnosticoGPU() const = 0` | Método virtual puro: devuelve un texto con la información del GPU y del contexto para los registros de arranque. |
| `virtual void setBlendEnabled(bool enabled) = 0` | Método virtual puro: activa o desactiva la mezcla del framebuffer. |
| `virtual void setBlendMode(BlendMode mode) = 0` | Método virtual puro: fija el modo de mezcla, que se conserva al volver a activarla. |
| `virtual void setDepthTestEnabled(bool enabled) = 0` | Método virtual puro: activa o desactiva el test de profundidad. |
| `virtual void setDepthMask(bool enabled) = 0` | Método virtual puro: activa o desactiva la escritura en el buffer de profundidad. |
| `virtual void setPolygonOffset(bool,float=0.0f,float=0.0f)` | Activa o desactiva el sesgo de profundidad por polígono con el factor y las unidades dados; la implementación por defecto no hace nada. |
| `virtual void setDepthFunc(DepthFunc func) = 0` | Método virtual puro: fija la función de comparación de profundidad. |
| `virtual bool supportsWireframe() const` | Indica si el backend admite dibujo en modo aristas; por defecto `false`. |
| `virtual void setWireframeEnabled(bool)` | Activa o desactiva el dibujo en modo aristas; la implementación por defecto no hace nada. |
| `virtual void setDescarteCarasTraseras(bool)` | Activa o desactiva el descarte de caras traseras; la implementación por defecto no hace nada. |
| `virtual void setFrenteHorario(bool)` | Fija el sentido del frente de los triángulos (horario si `horario` es verdadero); la implementación por defecto no hace nada. |
| `virtual bool readWindowPixels(int,int,std::vector<unsigned char> &)` | Lee el framebuffer por defecto en RGBA8 con la fila 0 abajo; la implementación por defecto devuelve `false`. |
| `virtual void drawFullscreenTriangle() = 0` | Método virtual puro: dibuja un triángulo que cubre el viewport con el programa en uso, sin atributos de vértice. |

#### `struct Rendering::Backend::IRenderBackend::DescArregloTexturas2D`

Descriptor de un array de texturas 2D: ancho, alto, cantidad de capas, formato, filtro, si genera mipmaps y si se ajusta al borde.

#### `struct Rendering::Backend::IRenderBackend::ImageCube`

Imágenes RGBA8 de las seis caras de un cubemap (+X, -X, +Y, -Y, +Z, -Z) con dimensiones comunes y opción de generar mipmaps.

#### Funciones libres e internas

| Función | Descripción |
|---|---|
| `int bytesPorPixel(TextureFormat formato)` | Devuelve los bytes por píxel del formato: 4 para `RGBA8`, 2 para `R16` y 1 para `R8`. |
| `IRenderBackend & activeBackend()` | Devuelve el backend gráfico activo del proceso: una instancia estática de `OpenGL3Backend` creada en el primer uso. |
| `void registrarCapacidadesGrafico()` | Consulta las capacidades del backend activo, las guarda en las estadísticas globales e imprime un resumen por la salida estándar; requiere un contexto gráfico creado. |

### [`Rendering/Backend/OpenGL3Backend.h`](../../FunshiEngineGL/src/Rendering/Backend/OpenGL3Backend.h)

#### `class Rendering::Backend::OpenGL3Backend`

Implementación de `IRenderBackend` sobre OpenGL 3.3 core u OpenGL ES 3. Traduce los handles a los nombres GL reales, mantiene tablas de mallas, lotes, render targets, objetivos de profundidad, texturas y arreglos con sus tamaños, anota en una `CacheEstadoGL` el programa, la mezcla, la profundidad, el desplazamiento de polígonos y las texturas por unidad (además del estado de caras) para llamar a GL solo cuando cambian, y gestiona el VBO de instancias, el VAO de pantalla completa y las copias asíncronas de color.

| Función | Descripción |
|---|---|
| `bool init() override` | Invalida el estado anotado, carga las funciones de OpenGL con `GLFuncs::init` y, si tuvo éxito, también las de framebuffer; devuelve el resultado de la carga principal. |
| `bool available() const override` | Devuelve `GLFuncs::available()`. |
| `void shutdown() override` | Libera el VBO de instancias y el VAO de pantalla completa si existen. |
| `Handle createMesh(const MeshData & data) override` | Crea un VAO con hasta ocho buffers: posiciones (atributo 0, obligatorio), normales (1), UV (2), tangentes y bitangentes (3 y 4), identificadores y pesos de huesos (5 y 6) e índices. Los atributos opcionales se suben solo si hay uno por vértice; devuelve el VAO como handle, o `kInvalidHandle` si faltan datos o falla la subida. |
| `void destroyMesh(Handle mesh) override` | Borra el VAO y los ocho buffers de la malla y la quita de la tabla; ignora handles inválidos o desconocidos. |
| `void drawMesh(Handle mesh,unsigned int firstIndex,unsigned int indexCount) override` | Liga el VAO y el buffer de índices de la malla y dibuja `indexCount` índices como triángulos a partir de `firstIndex`, registrando el dibujo en las estadísticas. En compilación de depuración avisa si no hay programa activo o si GL reporta error. |
| `bool soportaInstanciado() const override` | Devuelve `GLFuncs::instanciadoDisponible()`. |
| `CapacidadesGrafico capacidades() const override` | Consulta la versión del contexto y deduce las capacidades: en OpenGL ES, cómputo y dibujo indirecto desde 3.1 y sin dibujo múltiple; en escritorio, cómputo desde 4.3, dibujo indirecto desde 4.0 y dibujo múltiple si se cargó `glMultiDrawElements`. Sin contexto devuelve todas las capacidades apagadas. |
| `std::uint64_t iniciarLecturaColor(Handle target,int ancho,int alto) override` | Lee el color del render target en un PBO libre (de tres) sin esperar a la GPU, coloca un fence y devuelve el número de copia, o 0 si los parámetros no son válidos, no hay lectura asíncrona o las tres copias están ocupadas. Restaura el framebuffer de lectura previo. |
| `bool tomarLecturaColor(std::vector<std::uint8_t> & rgba,int & ancho,int & alto,std::uint64_t & copia) override` | Busca sin bloquear la copia terminada más reciente, libera las anteriores, mapea su PBO y copia los píxeles a `rgba` con su tamaño y número de copia. Devuelve `false` si no hay ninguna terminada o falla el mapeo. |
| `void drawMeshRangos(Handle mesh,const unsigned int * inicios,const unsigned int * cantidades,unsigned int rangos) override` | Dibuja varios rangos de índices de la malla con una sola llamada a `glMultiDrawElements`; si hay un solo rango, no está disponible esa función o la malla no existe, delega en la implementación por defecto. |
| `void drawMeshInstanced(Handle mesh,const float * modelos,unsigned int cantidad,unsigned int firstIndex,unsigned int indexCount) override` | Sube las matrices de modelo al VBO de instancias, las configura como atributos 7 a 10 con divisor 1 y dibuja `cantidad` instancias del rango con `glDrawElementsInstanced`; al terminar deja el VAO sin atributos de instancia. No hace nada si falta soporte, datos o la malla. |
| `Handle createLineBatch(const float * vertices,std::size_t vertexCount) override` | Crea un VAO con un único VBO intercalado según el formato de `LineBuilder` (inicio, fin, lado, avance y color en los atributos 0 a 4) y devuelve el VAO como handle, o `kInvalidHandle` si no hay vértices. |
| `void destroyLineBatch(Handle batch) override` | Borra el VAO y el VBO del lote de líneas y lo quita de la tabla. |
| `void updateLineBatch(Handle batch,const float * vertices,std::size_t vertexCount) override` | Vuelve a subir los vértices del lote de líneas con `glBufferData` en modo dinámico; ignora handles desconocidos o datos vacíos. |
| `void drawLineBatch(Handle batch,unsigned int vertexCount) override` | Dibuja `vertexCount` vértices del lote de líneas como triángulos y registra el dibujo en las estadísticas. |
| `Handle createParticulasBatch(const float * vertices,std::size_t vertexCount) override` | Crea un VAO con un único VBO intercalado según el formato de `ParticulasBuilder` (posición, UV y color en los atributos 0 a 2) y devuelve el VAO como handle, o `kInvalidHandle` si no hay vértices. |
| `void destroyParticulasBatch(Handle batch) override` | Borra el VAO y el VBO del lote de partículas y lo quita de la tabla. |
| `void updateParticulasBatch(Handle batch,const float * vertices,std::size_t vertexCount) override` | Vuelve a subir los vértices del lote de partículas con `glBufferData` en modo dinámico; ignora handles desconocidos o datos vacíos. |
| `void drawParticulasBatch(Handle batch,unsigned int vertexCount) override` | Dibuja `vertexCount` vértices del lote de partículas como triángulos y registra el dibujo en las estadísticas. |
| `Handle createTexture2D(const Image2D & image) override` | Crea una textura 2D con el formato, filtro y ajuste de borde de la imagen (el filtro cercano fuerza ajuste al borde), genera mipmaps si se piden y están disponibles, y registra su tamaño (en OpenGL ES convierte `R16` a flotantes). Devuelve el nombre de textura como handle, o `kInvalidHandle` si la imagen no es válida. |
| `void destroyTexture2D(Handle texture) override` | Borra la textura 2D y su registro de tamaño; las unidades que la tenían enlazada quedan desconocidas en la caché de estado. |
| `void bindTexture2D(Handle texture,int unit) override` | Activa la unidad `unit` y liga la textura 2D (o la desliga si el handle es inválido); cada llamada a GL se hace solo si cambian la unidad activa o la textura anotada en esa unidad. |
| `void updateTexture2D(Handle texture,const Image2D & image) override` | Reescribe la textura completa con `glTexSubImage2D` si coinciden tamaño y formato registrados; si no, reasigna el almacenamiento con `glTexImage2D` y actualiza el registro. Ignora handles o imágenes inválidos. |
| `Handle createTexture2DArray(const DescArregloTexturas2D & desc) override` | Crea un `GL_TEXTURE_2D_ARRAY` vacío con las dimensiones, capas, formato, filtro y ajuste del descriptor y registra sus datos. Devuelve `kInvalidHandle` si el descriptor no es válido, faltan funciones 3D o GL reporta error. |
| `void destroyTexture2DArray(Handle texture) override` | Borra el array de texturas y su registro; las unidades que lo tenían enlazado quedan desconocidas en la caché de estado. |
| `void bindTexture2DArray(Handle texture,int unit) override` | Activa la unidad `unit` y liga el array de texturas (o lo desliga si el handle es inválido); cada llamada a GL se hace solo si cambian la unidad activa o el array anotado en esa unidad. |
| `void updateTexture2DArray(Handle texture,int capa,int x,int y,const Image2D & image) override` | Escribe un rectángulo de la capa `capa` del array con `glTexSubImage3D`; no hace nada si la región o la capa quedan fuera del array, el formato no coincide o faltan funciones. |
| `void generateMipmaps2DArray(Handle texture) override` | Regenera los mipmaps del array si se creó con mipmaps y la función está disponible. |
| `void updateTexture2DRegion(Handle texture,int x,int y,const Image2D & image) override` | Escribe un rectángulo de la textura 2D con `glTexSubImage2D`; no hace nada si la región no cabe en la textura registrada o el formato no coincide. |
| `Handle createTextureCube(const ImageCube & image) override` | Crea una textura cubemap RGBA8 con las seis caras, filtro lineal, ajuste al borde y mipmaps opcionales. Devuelve `kInvalidHandle` si las dimensiones no son válidas o falta alguna cara. |
| `void destroyTextureCube(Handle texture) override` | Borra la textura cubemap; las unidades que la tenían enlazada quedan desconocidas en la caché de estado. |
| `void bindTextureCube(Handle texture,int unit) override` | Activa la unidad `unit` y liga la textura cubemap (o la desliga si el handle es inválido); cada llamada a GL se hace solo si cambian la unidad activa o el cubemap anotado en esa unidad. |
| `Handle createProgram(const char * vertexSource,const char * fragmentSource) override` | Compila las etapas de vértice y fragmento, las enlaza en un programa y devuelve su handle. Lanza `ShaderUnavailableException` si GL no está disponible, `ShaderCompileException` si falla una compilación y `ShaderLinkException` con el registro si falla el enlace. |
| `void destroyProgram(Handle program) override` | Borra el programa de shaders si el handle es válido; si era el programa anotado como en uso, pasa a desconocido. |
| `void useProgram(Handle program) override` | Activa el programa con `glUseProgram` solo si no es el que está anotado como en uso. |
| `int uniformLocation(Handle program,const char * name) override` | Devuelve la ubicación del uniform en el programa, o -1 si el handle no es válido o falta la función. |
| `void setUniformMat4(int location,const glm::mat4 & value) override` | Sube una matriz 4x4 al uniform; ignora ubicaciones negativas. |
| `void setUniformMat4Array(int location,const glm::mat4 * values,int count) override` | Sube `count` matrices 4x4 contiguas al uniform; ignora ubicaciones negativas, punteros nulos o cantidades no positivas. |
| `void setUniformMat3(int location,const glm::mat3 & value) override` | Sube una matriz 3x3 al uniform; ignora ubicaciones negativas. |
| `void setUniformVec2(int location,float x,float y) override` | Sube un `vec2` al uniform; ignora ubicaciones negativas. |
| `void setUniformVec3(int location,const glm::vec3 & value) override` | Sube un `vec3` al uniform; ignora ubicaciones negativas. |
| `void setUniformVec4(int location,const float * value) override` | Sube un `vec4` al uniform; ignora ubicaciones negativas o punteros nulos. |
| `void setUniformFloat(int location,float value) override` | Sube un flotante al uniform; ignora ubicaciones negativas. |
| `void setUniformInt(int location,int value) override` | Sube un entero al uniform; ignora ubicaciones negativas. |
| `Handle createRenderTarget(int width,int height) override` | Crea un framebuffer con una textura de color RGBA8 y una textura de profundidad de 24 bits legible desde shaders, y devuelve el FBO como handle. Devuelve `kInvalidHandle` si las dimensiones no son válidas o no hay funciones de framebuffer; informa por `std::cerr` si queda incompleto. |
| `void destroyRenderTarget(Handle target) override` | Quita el render target de la tabla y borra su framebuffer y sus texturas de color y profundidad. |
| `void bindRenderTarget(Handle target) override` | Liga el framebuffer del render target y fija su adjunto de color 0 como buffer de dibujo y de lectura; ignora handles desconocidos. |
| `void bindDefaultFramebuffer() override` | Liga el framebuffer por defecto (0). |
| `Handle renderTargetColorTexture(Handle target) const override` | Devuelve el handle de la textura de color del render target, o `kInvalidHandle` si no existe. |
| `Handle renderTargetDepthTexture(Handle target) const override` | Devuelve el handle de la textura de profundidad del render target, o `kInvalidHandle` si no existe. |
| `void * imguiTextureId(Handle texture) const override` | Devuelve el nombre de la textura convertido a puntero para usarlo como `ImTextureID`, o `nullptr` si el handle es inválido. |
| `Handle createDepthTarget(int size) override` | Crea un framebuffer sin color con una textura de profundidad cuadrada en modo de comparación (para `sampler2DShadow`), filtro lineal y borde blanco, y devuelve el FBO como handle. Devuelve `kInvalidHandle` si el tamaño no es válido, faltan funciones de framebuffer o queda incompleto. |
| `Handle createDepthTargetCubo(int size) override` | Crea un framebuffer sin color y una textura cubemap de profundidad de 24 bits por cara sin modo de comparación, con la cara +X adjunta, y devuelve el FBO como handle. Devuelve `kInvalidHandle` si el tamaño no es válido, faltan funciones de framebuffer o queda incompleto. |
| `void bindDepthTargetCuboFace(Handle fbo,int cara) override` | Liga el framebuffer del cubemap de profundidad, adjunta la cara `cara` de su textura y ajusta el viewport al lado del mapa. |
| `void destroyDepthTarget(Handle target) override` | Borra el framebuffer y la textura del objetivo de profundidad, sea 2D o cubemap, y lo quita de su tabla. |
| `void bindDepthTarget(Handle target) override` | Liga el framebuffer del objetivo de profundidad 2D y ajusta el viewport a su lado; ignora handles desconocidos. |
| `Handle depthTargetTexture(Handle target) const override` | Devuelve el handle de la textura de profundidad del objetivo 2D o cubemap, o `kInvalidHandle` si no existe. |
| `bool soportaCopiaProfundidad() const override` | Indica si las funciones de framebuffer están cargadas y existe `glBlitFramebuffer`. |
| `bool copyDepthTarget(Handle origen,Handle destino,int cara=-1) override` | Copia la profundidad entre dos objetivos del mismo tamaño con `glBlitFramebuffer`, 2D si `cara` es negativa o la cara indicada de dos cubemaps, y deja ligado el destino con su viewport. Devuelve `false` si algún objetivo no existe, los tamaños difieren, la cara no es válida o faltan funciones. |
| `void setViewport(int x,int y,int width,int height) override` | Fija el viewport con `glViewport`; ignora anchos o altos no positivos. |
| `void clearScreen(const float color[3]) override` | Si `color` no es nulo fija el color de limpieza con alfa 1 y limpia los buffers de color y profundidad. |
| `void clearScreenRgba(const float color[4]) override` | Si `color` no es nulo fija el color de limpieza RGBA y limpia los buffers de color y profundidad. |
| `void clearDepth() override` | Limpia solo el buffer de profundidad. |
| `void applyBaseState() override` | Invalida el estado anotado, activa el test de profundidad con comparación `Less`, desactiva el descarte de caras con frente antihorario reiniciando su caché y, en escritorio, activa el multisample. |
| `void invalidarEstadoCacheado() override` | Invalida la `CacheEstadoGL` y el estado de caras anotado: la próxima llamada de cada estado va a GL. |
| `void setClearColor(const float color[3]) override` | Fija el color de limpieza con alfa 1, o negro si `color` es nulo. |
| `const char * diagnosticoGPU() const override` | Devuelve un texto en un búfer estático por hilo con el renderizador, la versión de GL, la versión de GLSL y el perfil del contexto. |
| `void setBlendEnabled(bool enabled) override` | Activa la mezcla aplicando el modo vigente, o la desactiva; `glEnable`/`glDisable` solo se llaman si cambia el valor anotado. |
| `void setDescarteCarasTraseras(bool activo) override` | Activa o desactiva `GL_CULL_FACE` solo si cambia el valor cacheado. |
| `void setFrenteHorario(bool horario) override` | Fija el frente de los triángulos como horario (`GL_CW`) o antihorario (`GL_CCW`) solo si cambia el valor cacheado. |
| `void setBlendMode(BlendMode mode) override` | Guarda el modo de mezcla y fija su función en GL si no es la vigente. |
| `void setDepthTestEnabled(bool enabled) override` | Activa o desactiva `GL_DEPTH_TEST` solo si cambia el valor anotado. |
| `void setDepthMask(bool enabled) override` | Activa o desactiva la escritura en el buffer de profundidad con `glDepthMask` solo si cambia el valor anotado. |
| `void setPolygonOffset(bool enabled,float factor=0.0f,float units=0.0f) override` | Activa `GL_POLYGON_OFFSET_FILL` con el factor y las unidades dados, o lo desactiva; la activación y los valores van a GL solo si cambian respecto de lo anotado. |
| `bool supportsWireframe() const override` | Devuelve `true` en OpenGL de escritorio y `false` en OpenGL ES. |
| `void setWireframeEnabled(bool enabled) override` | En escritorio dibuja los polígonos en modo líneas o relleno con `glPolygonMode`; en OpenGL ES no hace nada. |
| `bool readWindowPixels(int width,int height,std::vector<unsigned char> & rgba) override` | Lee el back buffer del framebuffer por defecto en RGBA8 con alineación de 1 byte y la restaura después. Devuelve `false` si las dimensiones no son válidas o GL reporta error. |
| `void setDepthFunc(DepthFunc func) override` | Fija `glDepthFunc` en `GL_LEQUAL` o `GL_LESS` según `func`. |
| `void drawFullscreenTriangle() override` | Liga un VAO vacío propio (creado en el primer uso) y dibuja tres vértices como un triángulo que cubre el viewport, registrando el dibujo en las estadísticas. |
| `bool fboFuncionesCargadas()` | Carga una sola vez las funciones de framebuffer (y en OpenGL ES también las de mipmaps y texturas 3D) y devuelve si quedaron disponibles las obligatorias. |
| `void aplicarBlend()` | Si la función del modo de mezcla vigente ya está fijada no hace nada; si no, la traduce a GL: aditivo (`SRC_ALPHA`, `ONE`) o alfa (`SRC_ALPHA`, `ONE_MINUS_SRC_ALPHA`), usando `glBlendFuncSeparate` cuando está disponible para conservar el alfa del destino. |
| `void enlazarEnActiva(CacheEstadoGL::ObjetivoTextura objetivo,unsigned int nombre)` | Liga la textura en el objetivo de la unidad activa con `glBindTexture` si difiere de la anotada. La usan los enlaces por unidad y las creaciones y subidas de texturas, render targets, mapas de profundidad y arrays. |
| `void enlazarEnUnidad(CacheEstadoGL::ObjetivoTextura objetivo,Handle textura,int unidad)` | Activa la unidad si no es la activa y liga en ella la textura (0 si el handle es inválido) pasando por la caché; no hace nada si falta `glActiveTexture`. |
| `void borrarTextura(unsigned int nombre)` | Borra la textura con `glDeleteTextures` y vuelve desconocidas en la caché las unidades que la tenían enlazada; ignora el nombre 0. |

#### `struct Rendering::Backend::OpenGL3Backend::GpuMesh`

Recursos GL de una malla: el VAO y ocho buffers (posiciones, normales, tangentes, bitangentes, UV, índices, identificadores y pesos de huesos).

#### `struct Rendering::Backend::OpenGL3Backend::GpuLineBatch`

Recursos GL de un lote de líneas: VAO y VBO intercalado.

#### `struct Rendering::Backend::OpenGL3Backend::GpuParticulasBatch`

Recursos GL de un lote de partículas: VAO y VBO intercalado.

#### `struct Rendering::Backend::OpenGL3Backend::GpuTarget`

Recursos GL de un render target: framebuffer, textura de profundidad y textura de color.

#### `struct Rendering::Backend::OpenGL3Backend::GpuDepthTarget`

Recursos GL de un mapa de sombras 2D: framebuffer, textura de profundidad y lado en píxeles.

#### `struct Rendering::Backend::OpenGL3Backend::GpuDepthCuboTarget`

Recursos GL de un mapa de sombras de cubemap: framebuffer compartido por las seis caras, textura cubemap de profundidad y lado en píxeles.

#### `struct Rendering::Backend::OpenGL3Backend::InfoTextura2D`

Tamaño y formato registrados de una textura 2D, usados para decidir entre reescritura parcial y reasignación.

#### `struct Rendering::Backend::OpenGL3Backend::InfoArreglo2D`

Datos registrados de un array de texturas 2D: ancho, alto, capas, formato y si tiene mipmaps.

#### `struct Rendering::Backend::OpenGL3Backend::LecturaColor`

Copia asíncrona de color en curso: PBO, fence, tamaño leído, capacidad reservada y número de orden.

### [`Rendering/Backend/OpenGL3BackendArreglos.cpp`](../../FunshiEngineGL/src/Rendering/Backend/OpenGL3BackendArreglos.cpp)

#### `struct Rendering::Backend::(anónimo)::FormatoArregloGL`

Formato interno, formato y tipo de píxel de GL para un array de texturas.

#### Funciones libres e internas

| Función | Descripción |
|---|---|
| `FormatoArregloGL formatoArregloGL(TextureFormat formato)` | Devuelve el formato GL de un array según el `TextureFormat`: `GL_R8`, `GL_R16` o `GL_RGBA8`. |
| `bool funcionesArreglo()` | Carga `glTexImage3D` y `glTexSubImage3D` si hace falta y devuelve si ambas están disponibles. |

### [`Rendering/Backend/OpenGL3BackendDetalle.h`](../../FunshiEngineGL/src/Rendering/Backend/OpenGL3BackendDetalle.h)

#### Funciones libres e internas

| Función | Descripción |
|---|---|
| `template<typename T> void cargar(const char * nombre,T & destino)` | Si el puntero `destino` es nulo, resuelve la función por nombre con `eglGetProcAddress` en OpenGL ES o `glfwGetProcAddress` en escritorio. |
| `void drenarErroresPrevios(const char * contexto)` | Consume los errores GL acumulados (hasta 16) e informa por `std::cerr` el primero con el `contexto` dado. |
| `bool subirBuffer(GLenum target,GLuint buffer,const float * data,std::size_t count)` | Liga el buffer y sube `count` flotantes en modo estático. Devuelve `false` si no hay datos o GL reporta error, que informa por `std::cerr`. |
| `std::string infoLog(GLuint object,void (* getiv)(GLuint,GLenum,GLint *),void (* getInfoLog)(GLuint,GLsizei,GLsizei *,GLchar *))` | Devuelve el registro de información de un shader o programa usando las funciones de consulta dadas, o una cadena vacía si no hay registro. |
| `GLuint compilarEtapa(GLenum stage,const char * source)` | Crea y compila un shader de la etapa indicada con el fuente dado y devuelve su nombre. Lanza `ShaderUnavailableException` si no se pudo crear y `ShaderCompileException` con el registro si la compilación falla. |

### [`Rendering/Backend/OpenGL3BackendTexturas.cpp`](../../FunshiEngineGL/src/Rendering/Backend/OpenGL3BackendTexturas.cpp)

#### `struct Rendering::Backend::(anónimo)::FormatoGL`

Formato interno, formato y tipo de píxel de GL para una textura 2D.

#### Funciones libres e internas

| Función | Descripción |
|---|---|
| `FormatoGL formatoGL(TextureFormat formato)` | Devuelve el formato GL de una textura 2D según el `TextureFormat`: `GL_R8`, `GL_RGBA8` y, para `R16`, `GL_R16` en escritorio o `GL_R32F` en OpenGL ES. |
| `std::vector<float> convertirR16AFloat(const void * pixels,int w,int h)` | Convierte píxeles `uint16_t` de `w` por `h` a flotantes normalizados en [0, 1]; solo se compila para OpenGL ES. |

## Rendering/Cielo

Cálculos de CPU para el fondo y el cielo de la escena, sin dependencias de OpenGL. Resuelve los colores y parámetros del cielo degradado según el perfil de apariencia, el color de limpieza del framebuffer, el difuminado radial del piso del editor y la clave de caché del cubemap de un skybox.

### [`Rendering/Cielo/CacheCubemap.h`](../../FunshiEngineGL/src/Rendering/Cielo/CacheCubemap.h)

#### Funciones libres e internas

| Función | Descripción |
|---|---|
| `inline std::string claveDeCaras(const std::string rutas[6],const std::int64_t mtimes[6])` | Arma la clave de identidad del cubemap de un skybox concatenando, en el orden de las caras (+X, -X, +Y, -Y, +Z, -Z), la longitud, la ruta y la fecha de modificación de cada archivo; si la clave cambia, el cubemap debe volver a subirse a GPU. |

### [`Rendering/Cielo/Cielo.h`](../../FunshiEngineGL/src/Rendering/Cielo/Cielo.h)

#### `struct Cielo::ParametrosCielo`

Parámetros resueltos del cielo procedural: modo del preset (0 personalizado, 1 día despejado, 2 atardecer, 3 noche estrellada, 4 nublado, 5 estudio), colores superior, inferior y de horizonte, dirección y color del sol y ancho de la transición.

#### Funciones libres e internas

| Función | Descripción |
|---|---|
| `inline void coloresEfectivos(const Apariencia & ap,float sup[3],float inf[3])` | Escribe en `sup` e `inf` los colores superior e inferior del degradado del cielo según el perfil de apariencia, resolviendo el modo blanco y negro y el tema. |
| `inline void normalizarVec3(float v[3])` | Normaliza el vector en el lugar; si su longitud es casi cero lo reemplaza por (0, 1, 0). |
| `inline ParametrosCielo parametrosEfectivos(const Apariencia & ap,float transicionBase=0.35f)` | Devuelve los `ParametrosCielo` del preset de skybox efectivo del perfil: toma los colores del degradado y asigna horizonte, dirección y color del sol propios de cada preset (en modo personalizado el horizonte es el promedio de los dos colores), con la dirección del sol normalizada. |

### [`Rendering/Cielo/Difuminado.h`](../../FunshiEngineGL/src/Rendering/Cielo/Difuminado.h)

#### `struct Difuminado`

Curva de difuminado radial del piso del editor compartida por la grilla y la guía de eje: opacidad plena hasta `inicio` y caída cuadrática hasta 0 en `fin`, que es también el radio límite de dibujado; `subdivisiones` indica en cuántos tramos se parte cada línea.

| Función | Descripción |
|---|---|
| `static Difuminado desdeRadio(float radio,int subdivisiones)` | Crea un `Difuminado` para el radio dado: lo reemplaza por el valor por defecto si no es finito, lo acota al rango permitido, deriva `inicio` con la proporción `kProporcionInicio` y fuerza al menos una subdivisión. |
| `float opacidad(float distancia) const` | Devuelve la opacidad en [0, 1] a la distancia dada: 1 hasta `inicio`, `1 - t²` en la transición y 0 desde `fin`; una distancia no finita devuelve 1. |

### [`Rendering/Cielo/FondoEscena.h`](../../FunshiEngineGL/src/Rendering/Cielo/FondoEscena.h)

#### Funciones libres e internas

| Función | Descripción |
|---|---|
| `inline void color(const Apariencia & apariencia,float out[3])` | Escribe en `out` el color de fondo del viewport 3D según el perfil de apariencia. |
| `inline void limpiar(Rendering::Backend::IRenderBackend & backend,const Apariencia & apariencia)` | Fija como color de limpieza el fondo del perfil de apariencia y limpia el color y la profundidad del framebuffer de la ventana a través del backend. |
| `inline void limpiar(Rendering::Backend::IRenderBackend & backend,const float fondo[3])` | Fija el color ya resuelto como color de limpieza y limpia el color y la profundidad del framebuffer de la ventana a través del backend. |

## Rendering/Efectos

Efectos de pantalla (postproceso) del motor. Lleva el estado de los efectos que encienden los scripts, resuelve qué efectos de componente se ven en cada frame según cámara o zona, aplica la cadena de fragments sobre la imagen de la escena con dos targets alternados, y ofrece la reflexión de uniforms, la plantilla y la vista previa que usa el taller de efectos del editor.

### [`Rendering/Efectos/EfectosPantalla.h`](../../FunshiEngineGL/src/Rendering/Efectos/EfectosPantalla.h)

#### `class Rendering::EfectosPantalla`

Estado global, sin dependencias de GL, de los efectos de pantalla que encienden los scripts: cada efecto es un fragment `.frag` o `.glsl` con intensidad 0 a 1, fundido opcional, cuatro parámetros y tiempo propio, aplicado en el orden en que se encendió. `PasadaEfectos` lo lee cada frame para dibujar.

| Función | Descripción |
|---|---|
| `static EfectosPantalla & global()` | Devuelve la instancia única del estado de efectos de pantalla del motor. |
| `bool fijar(const std::string & nombre,float intensidad,float segundos,const std::string & archivo=std::string ())` | Lleva el efecto a `intensidad` (acotada a 0..1) en `segundos` (0 o no finito: de inmediato), creándolo si no existe y aplicándole los parámetros pendientes; si queda apagado lo elimina. `archivo` es la ruta resuelta del fragment. Devuelve `false` si el nombre no termina en `.frag` o `.glsl`. |
| `float intensidad(const std::string & nombre) const` | Devuelve la intensidad actual del efecto, o 0 si no está encendido. |
| `bool fijarParametro(const std::string & nombre,int indice,float valor)` | Fija el parámetro `indice` (0 a 3) del efecto; si el efecto no está encendido, guarda el valor en espera para cuando se encienda. Devuelve `false` si el índice está fuera de rango o el nombre no es un fragment. |
| `float parametro(const std::string & nombre,int indice) const` | Devuelve el parámetro `indice` del efecto encendido o, si no lo está, el valor guardado en espera; devuelve 0 si no hay valor o el índice está fuera de rango. |
| `void quitarTodos()` | Elimina todos los efectos y parámetros pendientes y reinicia el tiempo global y el contador de orden. |
| `void avanzar(float dt)` | Avanza `dt` segundos (acotado a 0,25 s; ignora valores no positivos o no finitos) el tiempo global y el de cada efecto, mueve las intensidades hacia su objetivo según su velocidad de fundido y elimina los efectos que quedaron apagados. |
| `float tiempo() const` | Devuelve los segundos acumulados por `avanzar` desde el último `quitarTodos`. |
| `std::vector<const Efecto * > activos() const` | Devuelve punteros a los efectos visibles este frame (intensidad mayor que el umbral de apagado y sin fallo de compilación), ordenados por su orden de encendido. |
| `bool hayActivos() const` | Devuelve `true` si al menos un efecto tiene intensidad visible y no está marcado con fallo. |
| `void marcarFallo(const std::string & nombre)` | Marca el efecto con ese nombre como fallido para que deje de dibujarse y no se reintente cada frame. |
| `void quitarFallo(const std::string & archivo)` | Quita la marca de fallo de todos los efectos cuyo fragment es `archivo`, para que se vuelvan a intentar. |
| `static bool esArchivo(const std::string & nombre)` | Indica si el nombre termina en `.frag` o `.glsl` sin distinguir mayúsculas. |
| `Efecto * buscar(const std::string & nombre)` | Devuelve un puntero modificable al efecto con ese nombre, o `nullptr` si no existe. |
| `const Efecto * buscar(const std::string & nombre) const` | Devuelve un puntero constante al efecto con ese nombre, o `nullptr` si no existe. |

#### `struct Rendering::EfectosPantalla::Efecto`

Efecto de pantalla encendido: nombre dado por el script, ruta absoluta del fragment, intensidad actual y objetivo, velocidad de fundido, cuatro parámetros, segundos desde que se encendió, orden en la cadena y marca de fallo de compilación.

### [`Rendering/Efectos/EfectosPantalla.cpp`](../../FunshiEngineGL/src/Rendering/Efectos/EfectosPantalla.cpp)

#### Funciones libres e internas

| Función | Descripción |
|---|---|
| `bool terminaEn(const std::string & texto,const char * fin)` | Indica si `texto` termina con el sufijo `fin`, comparando la cola en minúsculas. |
| `float acotar01(float v)` | Acota el valor al rango `[0, 1]`; un NaN devuelve 0. |

### [`Rendering/Efectos/PasadaEfectos.h`](../../FunshiEngineGL/src/Rendering/Efectos/PasadaEfectos.h)

#### `class Rendering::PasadaEfectos`

Pasada de postproceso: dibuja la escena en un `RenderTarget` propio y la pasa por los fragments de los efectos de componente y luego por los encendidos desde scripts, alternando dos imágenes intermedias; el último paso escribe en el destino real. Carga los fragments desde disco, los recarga al cambiar y lleva el error de compilación de cada uno.

| Función | Descripción |
|---|---|
| `explicit PasadaEfectos(Backend::IRenderBackend & backend)` | Construye la pasada sobre el backend gráfico dado, sin gestor de shaders, sin gestor de texturas y sin targets creados. |
| `~PasadaEfectos()` | Destructor por defecto; libera los targets y texturas que aún posea. |
| `void setGestorShaders(GestorShaders * gestor)` | Asigna el gestor de shaders donde se registran y compilan los fragments de efecto (puntero no propietario). |
| `void setTextureManager(TextureManager * texturas)` | Asigna el gestor de texturas usado para cargar los parámetros de tipo textura (puntero no propietario). |
| `void revisarArchivos(EfectosPantalla & estado)` | Como máximo cada 500 ms, revisa la fecha de modificación y existencia de cada fragment ya leído; si cambió, lo vuelve a cargar y quita la marca de fallo de sus efectos en `estado`. |
| `static bool hayQueDibujar(const EfectosPantalla & estado,const std::vector<EfectoResuelto> & componentes)` | Devuelve `true` si hay efectos de componente resueltos o efectos activos encendidos desde scripts. |
| `bool preparar(int ancho,int alto)` | Crea o redimensiona la imagen de escena con profundidad, la liga como destino de dibujo y fija el viewport. Devuelve `false` si el tamaño no es válido, no hay gestor de shaders, el backend no está disponible o no se pudo crear la textura de color. |
| `void aplicar(EfectosPantalla & estado,const std::vector<EfectoResuelto> & componentes,RenderTarget * destino,int ancho,int alto)` | Arma la cadena con los efectos de componente y los activos de `estado` (marcando como fallidos los que no compilan) y dibuja cada paso con un triángulo a pantalla completa y los uniforms del motor (`uEscena`, `uResolucion`, `uTiempo`, `uIntensidad`, `uTiempoEfecto`, `uParametros`) y con nombre. El último paso escribe en `destino` o en la ventana; sin efectos copia la escena con `efecto_paso`. Desactiva y restaura profundidad y mezcla. |
| `std::string errorDe(const std::string & archivo) const` | Devuelve el mensaje del último fallo de carga o compilación del fragment de esa ruta, o una cadena vacía si compila o no se intentó. |
| `void destruir()` | Libera la imagen de escena, las intermedias y las texturas de parámetros, y hace que el gestor de shaders olvide los programas de los fragments cargados. Debe llamarse con el contexto gráfico vivo. |
| `RenderTarget * imagenEscena() const` | Devuelve el `RenderTarget` donde se dibujó la escena tras `preparar`, o `nullptr` si todavía no existe. |
| `Archivo * archivo(const std::string & ruta)` | Devuelve el registro del fragment de esa ruta; si no existe, lo crea con el programa `efecto_archivo:<ruta>` y lo carga. Devuelve `nullptr` si no hay gestor de shaders o la ruta está vacía. |
| `TextureGL * textura(const std::string & ruta)` | Devuelve la textura GPU de un parámetro de tipo textura, cargándola desde el gestor de texturas la primera vez; vacía la caché si cambió la versión del gestor. Devuelve `nullptr` si la ruta está vacía, no hay gestor o la carga falló (los fallos se recuerdan). |
| `bool cargar(Archivo & archivo)` | Actualiza la fecha y existencia del fragment, olvida su programa anterior y, si el archivo se puede leer, lo registra en el gestor de shaders junto al vertex shader de efectos. Devuelve `false` y guarda el error si el archivo no existe. |

#### `struct Rendering::PasadaEfectos::Archivo`

Fragment de efecto conocido por la pasada: ruta en disco, nombre del programa registrado en el gestor de shaders, fecha de modificación, si existe, si falló la compilación y el mensaje de error.

### [`Rendering/Efectos/PasadaEfectos.cpp`](../../FunshiEngineGL/src/Rendering/Efectos/PasadaEfectos.cpp)

#### `struct Rendering::PasadaEfectos::Paso`

Paso de la cadena de efectos listo para dibujar: programa de shader, intensidad, tiempo del efecto, puntero a los cuatro parámetros y, para efectos de componente, la lista de uniforms con nombre.

### [`Rendering/Efectos/PlantillaEfecto.h`](../../FunshiEngineGL/src/Rendering/Efectos/PlantillaEfecto.h)

#### Funciones libres e internas

| Función | Descripción |
|---|---|
| `std::string plantillaEfecto()` | Devuelve el código GLSL de un efecto nuevo: incluye `efecto_comun`, declara un uniform de color `uTinte` y uno de viñeta, y mezcla la imagen original con la procesada según `uIntensidad`. |
| `std::string nombreArchivoEfecto(const std::string & nombre)` | Convierte un nombre en un nombre de archivo de efecto válido: recorta espacios, quita una extensión `.frag` o `.glsl`, conserva solo letras, números, `_` y `-` (los espacios pasan a `_`) y agrega `.frag`. Devuelve una cadena vacía si no queda ningún carácter significativo. |
| `std::vector<std::uint8_t> patronPruebaEfecto(int ancho,int alto)` | Genera los píxeles RGBA de una imagen de prueba de `ancho` por `alto`: degradé horizontal con damero de 32 píxeles y tres círculos rojo, verde y azul. |

### [`Rendering/Efectos/PlantillaEfecto.cpp`](../../FunshiEngineGL/src/Rendering/Efectos/PlantillaEfecto.cpp)

#### `struct Rendering::patronPruebaEfecto::Circulo`

Estructura local de `patronPruebaEfecto` que describe un círculo del patrón de prueba: centro y radio en coordenadas normalizadas y color RGB.

### [`Rendering/Efectos/ReflexionUniforms.h`](../../FunshiEngineGL/src/Rendering/Efectos/ReflexionUniforms.h)

#### `struct Rendering::UniformEfecto`

Uniform propio de un fragment de efecto leído del código fuente: nombre y tipo de `ParametroEfecto` (flotante, vec2, vec3, vec4, color o textura).

#### Funciones libres e internas

| Función | Descripción |
|---|---|
| `std::vector<UniformEfecto> reflejarUniforms(const std::string & fuente)` | Analiza el fuente GLSL línea por línea, ignorando comentarios, y devuelve los uniforms `float`, `vec2`, `vec3`, `vec4` y `sampler2D` declarados de a uno, sin repetir y excluyendo los que fija el motor; un `vec4` con `color` en su comentario se marca como color. |
| `bool sincronizarParametros(const std::vector<UniformEfecto> & uniforms,std::vector<funshi::escena::ParametroEfecto> & parametros)` | Rehace `parametros` en el orden de `uniforms`, conservando los valores de los que coinciden en nombre y tipo e iniciando los nuevos en 0 (los colores en blanco). Devuelve `true` si la lista cambió. |

### [`Rendering/Efectos/ReflexionUniforms.cpp`](../../FunshiEngineGL/src/Rendering/Efectos/ReflexionUniforms.cpp)

#### Funciones libres e internas

| Función | Descripción |
|---|---|
| `bool esIdentificador(const std::string & s)` | Indica si la cadena es un identificador válido de GLSL: no vacía, empieza con letra o `_` y solo contiene letras, dígitos o `_`. |

### [`Rendering/Efectos/ResolucionEfectos.h`](../../FunshiEngineGL/src/Rendering/Efectos/ResolucionEfectos.h)

#### `struct Rendering::FuenteEfecto`

Entrada de la resolución de efectos de componente: datos del componente `EfectoPantalla`, matriz de mundo del objeto y punteros a su estado de juego (peso, si el peso está iniciado y tiempo visible), que se leen y actualizan.

#### `struct Rendering::EfectoResuelto`

Efecto de componente que se dibuja en el frame: ruta del fragment, intensidad final, tiempo visible, puntero a sus uniforms con nombre, orden y prioridad.

#### `struct Rendering::VistaEfectos`

Datos de la vista para resolver efectos: posición de la cámara, nombre del objeto cámara que dibuja, si es la vista del editor (que solo muestra efectos con previsualización) y delta de tiempo.

#### Funciones libres e internas

| Función | Descripción |
|---|---|
| `float distanciaZona(const funshi::escena::EfectoPantalla & datos,const glm::mat4 & mundo,const glm::vec3 & punto)` | Calcula la distancia en unidades de mundo desde `punto` a la zona del efecto (caja o esfera de `tamano` transformada por `mundo`); devuelve 0 si el punto está dentro y `1e30` si la matriz no es invertible. |
| `float pesoObjetivo(const funshi::escena::EfectoPantalla & datos,const glm::mat4 & mundo,const VistaEfectos & vista)` | Devuelve el peso objetivo (0 a 1) del efecto para la vista antes de fundidos: en modo zona, 1 dentro y decreciente según `distanciaMezcla` fuera; en modo cámara, 1 si no nombra cámara o nombra la que dibuja. |
| `std::vector<EfectoResuelto> resolverEfectos(std::vector<FuenteEfecto> & fuentes,const VistaEfectos & vista)` | Actualiza el peso de cada fuente hacia su objetivo según los tiempos de fundido de entrada y salida y su tiempo visible, y devuelve la cadena de efectos visibles: un efecto por shader (gana la mayor prioridad y luego la mayor intensidad), ordenados por `orden`, prioridad descendente y aparición. |

### [`Rendering/Efectos/ResolucionEfectos.cpp`](../../FunshiEngineGL/src/Rendering/Efectos/ResolucionEfectos.cpp)

#### `struct Rendering::resolverEfectos::Candidato`

Estructura local de `resolverEfectos` que guarda un efecto resuelto y el índice de su fuente, usado para desempatar el orden.

#### Funciones libres e internas

| Función | Descripción |
|---|---|
| `float positivo(float v)` | Devuelve el valor si es finito y positivo, o 0 en caso contrario. |

### [`Rendering/Efectos/VistaPreviaEfecto.h`](../../FunshiEngineGL/src/Rendering/Efectos/VistaPreviaEfecto.h)

#### `class Rendering::VistaPreviaEfecto`

Vista previa del taller de efectos: compila un fragment con un gestor de shaders propio y lo aplica sobre un patrón de prueba o una imagen del proyecto en un `RenderTarget` propio, cuya textura muestra la interfaz.

| Función | Descripción |
|---|---|
| `explicit VistaPreviaEfecto(Backend::IRenderBackend & backend)` | Construye la vista previa sobre el backend dado y crea su `GestorShaders` propio. |
| `~VistaPreviaEfecto()` | Destructor por defecto; libera el gestor de shaders, el target y las texturas que posea. |
| `std::string compilar(const std::string & fuente)` | Registra el fuente con el vertex shader de efectos bajo el programa `taller:vista` y lo compila. Devuelve una cadena vacía si compila o el mensaje de error en caso contrario. |
| `bool compilado() const` | Devuelve `true` si la última compilación fue exitosa. |
| `bool fijarImagen(const std::string & ruta,TextureManager * texturas)` | Fija la imagen de origen cargando `ruta` desde el gestor de texturas y subiéndola a GPU; con ruta vacía vuelve al patrón de prueba. Devuelve `false` si la carga falla o falta el gestor con una ruta no vacía. |
| `void * dibujar(int ancho,int alto,const Valores & valores,TextureManager * texturas)` | Dibuja el efecto compilado en un target del tamaño pedido sobre la imagen de origen, fijando los uniforms del motor y los con nombre (cargando una vez por ruta las texturas de parámetros), y restaura el estado gráfico. Devuelve el identificador de textura para ImGui, o `nullptr` si no hay shader válido, el tamaño es inválido o el target no se pudo crear. |
| `void destruir()` | Libera el patrón de prueba propio, la imagen, las texturas de parámetros y el target, invalida el gestor de shaders y marca como no compilado. Debe llamarse con el contexto gráfico vivo. |
| `void asegurarPatron()` | Crea la textura del patrón de prueba de 256x256 si todavía no existe una textura de origen y el backend está disponible. |

#### `struct Rendering::VistaPreviaEfecto::Valores`

Valores con los que se dibuja la vista previa: intensidad, tiempo, cuatro parámetros y puntero opcional a los uniforms con nombre.

## Rendering/Escena

Render de la escena 3D y 2D del editor y del juego. `SceneRenderer` orquesta cada frame (cielo, grilla, sombras, objetos, sprites, tilemaps, terrenos, partículas, canvas 3D, marcadores, resaltado de selección y vistas previas de cámara), apoyado en módulos de CPU para el descarte por frustum, distancia y tamaño, la oclusión Hi-Z, el orden y agrupamiento de dibujos, los lotes estáticos combinados y los destinos de render a textura.

### [`Rendering/Escena/DescarteObjetos.h`](../../FunshiEngineGL/src/Rendering/Escena/DescarteObjetos.h)

#### `struct Rendering::Frustum`

Seis planos normalizados de la cámara (izquierda, derecha, abajo, arriba, cerca y lejos) extraídos de proyección por vista, con la normal hacia adentro.

| Función | Descripción |
|---|---|
| `static Frustum desdeMatriz(const glm::mat4 & proyeccionPorVista)` | Extrae los seis planos del frustum de la matriz proyección por vista (método de Gribb y Hartmann) y los normaliza. |
| `bool cajaVisible(const glm::vec3 & minimo,const glm::vec3 & maximo) const` | Indica si la caja en el mundo toca el volumen de la cámara probando la esquina más interior contra cada plano; es conservadora y puede dar visible una caja grande cerca de una esquina. |

#### `struct Rendering::ReglasDescarte`

Reglas de descarte de una pasada: si se descarta por frustum y por distancia, la distancia máxima (0 o menos sin límite) y el tamaño mínimo en píxeles en pantalla (0 sin mínimo, solo en perspectiva).

#### `class Rendering::DescarteObjetos`

Descarte de objetos de una pasada a partir de sus cajas en el mundo, sin acceso a GPU: los descarta por estar fuera del frustum, más lejos que la distancia máxima o por ocupar menos píxeles que el mínimo, y calcula la fracción de pantalla para elegir el nivel de detalle.

| Función | Descripción |
|---|---|
| `DescarteObjetos(const glm::mat4 & vista,const glm::mat4 & proyeccion,int altoPx,const ReglasDescarte & reglas)` | Construye el descartador: extrae el frustum de proyección por vista, la posición de la cámara de la inversa de la vista, si la proyección es perspectiva y las escalas para convertir tamaños a píxeles y a fracción de pantalla con el alto `altoPx`. |
| `bool descartar(const glm::vec3 & minimo,const glm::vec3 & maximo,MotivoDescarte & motivo) const` | Devuelve `true` si el objeto con esa caja no se dibuja y deja el motivo en `motivo`: fuera del frustum, distancia al punto más cercano mayor o igual a la máxima, o diámetro proyectado menor al mínimo en píxeles. |
| `const glm::vec3 & camara() const` | Devuelve la posición de la cámara en el mundo. |
| `float fraccionPantalla(const glm::vec3 & minimo,const glm::vec3 & maximo) const` | Devuelve la fracción del alto de pantalla que ocupa el diámetro de la esfera que envuelve la caja; en ortográfica no depende de la distancia. |

#### Funciones libres e internas

| Función | Descripción |
|---|---|
| `void cajaEnMundo(const glm::mat4 & modelo,const glm::vec3 & minimoLocal,const glm::vec3 & maximoLocal,glm::vec3 & minimo,glm::vec3 & maximo)` | Calcula la caja alineada en el mundo de una caja local transformada por `modelo`, transformando el centro y extendiendo la mitad con el valor absoluto de la matriz (método de Arvo). |
| `float distanciaMasLejana(const glm::vec3 & punto,const glm::vec3 & minimo,const glm::vec3 & maximo)` | Devuelve la distancia de `punto` a la esquina más lejana de la caja. |

### [`Rendering/Escena/LoteEstatico.h`](../../FunshiEngineGL/src/Rendering/Escena/LoteEstatico.h)

#### `struct Rendering::PiezaLoteEstatico`

Submalla estática candidata a combinarse en un lote, independiente de OpenGL: índice de origen del llamador, objeto, malla y rango de índices, material y su firma, matriz de modelo, centro en el mundo, distancia lejana y prioridad de render.

#### `struct Rendering::ClaveLoteEstatico`

Clave de agrupamiento de un lote estático: celda XZ, firma de material, prioridad de render, banderas de atributos de vértice y número de partición dentro del grupo.

| Función | Descripción |
|---|---|
| `bool operator ==(const ClaveLoteEstatico & o) const` | Compara dos claves campo a campo. |

#### `struct Rendering::HashClaveLoteEstatico`

Functor de hash de `ClaveLoteEstatico` para contenedores no ordenados.

| Función | Descripción |
|---|---|
| `std::size_t operator ()(const ClaveLoteEstatico & k) const` | Devuelve el hash FNV-1a de todos los campos de la clave. |

#### `struct Rendering::LoteEstaticoHorneado`

Lote estático listo para dibujar: malla combinada en espacio mundo, índice de la pieza representante, cantidad de objetos distintos y distancia lejana (-1 si alguna pieza no la define).

#### `class Rendering::CacheLotesEstaticos`

Caché de lotes estáticos horneados por escena. Agrupa las piezas por celda, material, prioridad y atributos, parte los grupos que superan `kMaxVerticesLote`, reutiliza las mallas mientras no cambie su huella y avisa al llamador cuando descarta una malla para que libere su copia en GPU.

| Función | Descripción |
|---|---|
| `Resultado construir(const std::vector<PiezaLoteEstatico> & piezas,const std::function<void (std::uint64_t)> & alDescartarMalla=nullptr)` | Agrupa las piezas, parte cada grupo en bloques que respeten el máximo de vértices, reutiliza o vuelve a hornear la malla de cada bloque de dos o más piezas y desaloja las entradas sin usar por más de 120 cuadros, llamando a `alDescartarMalla` con el id de cada malla descartada. Devuelve los lotes y las piezas no agrupadas. |
| `void limpiar(const std::function<void (std::uint64_t)> & alDescartarMalla=nullptr)` | Vacía la caché llamando a `alDescartarMalla`, si se pasó, con el id de cada malla almacenada. |
| `std::size_t cantidadEnCache() const` | Devuelve la cantidad de lotes guardados en la caché. |
| `std::size_t bytesEnCache() const` | Devuelve los bytes de geometría de los lotes en caché tal como se suben a la GPU: posiciones, normales, UV, segundo juego de UV, tangentes, bitangentes e índices. |

#### `struct Rendering::CacheLotesEstaticos::Resultado`

Resultado de `construir`: lotes a dibujar, índices de origen de las piezas que se dibujan solas y cantidades de lotes reconstruidos y reutilizados.

#### `struct Rendering::CacheLotesEstaticos::Entrada`

Entrada de la caché: huella de las piezas, malla horneada y último cuadro de uso.

#### `class Rendering::CacheLotesPorVista`

Cachés de lotes estáticos por vista: la pasada principal y la vista previa de cada cámara tienen la suya, porque cada vista descarta con su cámara y ve otro conjunto de piezas, así dos vistas de la misma celda y material no vuelven a hornear el lote en cada cuadro. La memoria extra es la geometría horneada de cada vista previa viva.

| Función | Descripción |
|---|---|
| `CacheLotesEstaticos & vista(IdVista id)` | Devuelve la caché de la vista (`nullptr` es la pasada principal; una vista previa se identifica con el objeto de su cámara) y la crea la primera vez. La referencia sigue válida mientras la vista no se desaloje. |
| `void conservarVistas(const std::vector<IdVista> & vivas,const std::function<void (std::uint64_t)> & alDescartarMalla=nullptr)` | Desaloja las cachés de las vistas previas que no están en `vivas` (la cámara se borró, dejó de pintar o no hay interfaz del editor), llamando a `alDescartarMalla` con el id de cada malla descartada. La caché de la pasada principal no se desaloja. |
| `void limpiar(const std::function<void (std::uint64_t)> & alDescartarMalla=nullptr)` | Vacía todas las cachés, la de la pasada principal incluida, avisando de cada malla descartada. |
| `std::size_t cantidadVistasPrevias() const` | Devuelve la cantidad de vistas previas con caché, sin contar la principal. |
| `std::size_t cantidadEnCache() const` | Devuelve la cantidad de lotes guardados entre todas las vistas. |
| `std::size_t bytesEnCache() const` | Devuelve los bytes de geometría en caché entre todas las vistas. |

#### Funciones libres e internas

| Función | Descripción |
|---|---|
| `std::shared_ptr<Mesh> hornearLoteEstatico(const std::vector<PiezaLoteEstatico> & piezas,const std::string & nombreSubMalla)` | Construye una malla combinada en espacio mundo con las piezas: transforma vértices, normales y tangentes con la matriz de cada pieza, invierte el orden de los triángulos si el determinante es negativo, omite piezas sin normales o con índices inválidos y crea una submalla con `nombreSubMalla`. |
| `std::uint64_t huellaPiezasLote(const std::vector<PiezaLoteEstatico> & piezas)` | Devuelve una huella FNV-1a de la composición del grupo: cantidad, objetos, mallas, rangos de índices, firmas de material y matrices (con -0 normalizado a 0). |

### [`Rendering/Escena/LoteEstatico.cpp`](../../FunshiEngineGL/src/Rendering/Escena/LoteEstatico.cpp)

#### Funciones libres e internas

| Función | Descripción |
|---|---|
| `void mezclarBytes(std::uint64_t & h,const void * data,std::size_t len)` | Mezcla `len` bytes en el hash FNV-1a de 64 bits `h`. |
| `template<typename T> void mezclarPod(std::uint64_t & h,const T & v)` | Mezcla los bytes de un valor trivial en el hash FNV-1a `h`. |
| `bool mat3Finita(const glm::mat3 & m)` | Indica si los nueve elementos de la matriz son finitos. |
| `std::uint8_t flagsDeMalla(const Mesh * m)` | Devuelve las banderas de atributos de la malla: bit 0 UVs, bit 1 tangentes y bit 2 segundo juego de UVs completo; 0 si la malla es nula. |
| `int celdaCoord(float v)` | Devuelve el índice de celda de la coordenada dividiendo por `kTamCelda` (24 unidades) y redondeando hacia abajo. |

### [`Rendering/Escena/OclusionHiZ.h`](../../FunshiEngineGL/src/Rendering/Escena/OclusionHiZ.h)

#### `class Rendering::OclusionHiZ`

Oclusión Hi-Z de la pasada principal. Tras los opacos reduce la profundidad de la escena a una imagen pequeña y pide su lectura asíncrona a la GPU; cuando llega arma una `PiramideProfundidad` y descarta los objetos tapados mientras la cámara siga parecida a la de la captura.

| Función | Descripción |
|---|---|
| `explicit OclusionHiZ(Backend::IRenderBackend & backend)` | Construye la oclusión sobre el backend dado, sin capturas ni pirámide. |
| `~OclusionHiZ()` | Destructor por defecto: libera el destino reducido y el shader de reducción. |
| `OclusionHiZ(const OclusionHiZ &) = delete` | Constructor de copia eliminado: `OclusionHiZ` no se puede copiar. |
| `OclusionHiZ & operator =(const OclusionHiZ &) = delete` | Operador de asignación por copia eliminado: `OclusionHiZ` no se puede copiar. |
| `void empezarPasada(const glm::mat4 & vista,const glm::mat4 & proyeccion)` | Guarda la cámara actual, recoge la lectura terminada del backend si corresponde a una captura en curso y reconstruye la pirámide con ella, y activa el descarte solo si la pirámide es válida y la cámara es parecida a la de la captura. |
| `void capturar(GestorShaders & shaders,RenderTarget & destino,int ancho,int alto)` | Reduce la profundidad del destino a una imagen de hasta 256 px de ancho con el shader `hiz_reducir`, inicia su lectura asíncrona y vuelve a enlazar el destino con su viewport y prueba de profundidad. No hace nada si no hay lectura asíncrona, profundidad legible o shader, o si ya hay tres lecturas en curso. |
| `bool tapada(const glm::vec3 & minimo,const glm::vec3 & maximo) const` | Indica si la caja está tapada según la pirámide; solo devuelve `true` mientras el descarte está activo. |
| `bool activa() const` | Indica si el descarte por oclusión está activo en la pasada actual. |
| `void terminarPasada()` | Desactiva el descarte por oclusión al terminar la pasada. |
| `void invalidar()` | Descarta la pirámide y las lecturas en curso y desactiva el descarte, por ejemplo ante una escena nueva o un corte de cámara. |
| `static bool camaraParecida(const glm::mat4 & vistaA,const glm::mat4 & proyA,const glm::mat4 & vistaB,const glm::mat4 & proyB)` | Indica si dos cámaras tienen la misma proyección, posiciones a menos de 1 unidad y direcciones a menos de 10 grados. |

#### `struct Rendering::OclusionHiZ::Captura`

Lectura de profundidad en curso: identificador de la copia en el backend y la vista y proyección con que se capturó.

### [`Rendering/Escena/OrdenDibujo.h`](../../FunshiEngineGL/src/Rendering/Escena/OrdenDibujo.h)

#### `struct Rendering::ClaveDibujo`

Datos de una malla visible para ordenarla: si es transparente, distancia de la cámara al centro de su caja, identidad del material de la primera región e índice en la jerarquía para desempatar.

#### `struct Rendering::ClaveInstancia`

Datos de una malla visible para el instanciado: si puede agruparse, la malla, la firma de material, si su matriz está espejada y el nivel de detalle.

#### `struct Rendering::TramoDibujo`

Tramo de dibujos consecutivos de una secuencia: posición de inicio y cantidad.

#### `struct Rendering::ClaveSprite`

Datos de un sprite ya ordenado que comparten los sprites de un mismo dibujo instanciado: ruta de textura (nula o vacía para color plano), filtro por vecino más cercano, región UV y tinte.

#### Funciones libres e internas

| Función | Descripción |
|---|---|
| `void ordenarDibujos(std::vector<ClaveDibujo> & claves)` | Ordena los dibujos del cuadro: primero los opacos por tramo de distancia, material y de adelante hacia atrás; al final los transparentes de atrás hacia adelante, desempatando por índice. |
| `void mezclarFirmaMaterial(std::size_t & firma,const IMaterial & material)` | Mezcla en `firma` los valores con que se dibuja un material: colores, brillo, escala y desplazamiento de UV, rutas de mapas y shaders, doble cara, modo de transparencia y umbral de recorte alfa. |
| `void mezclarFirma(std::size_t & firma,std::size_t valor)` | Combina `valor` en `firma` con la mezcla de hash de estilo `hash_combine`. |
| `void mezclarFirma(std::size_t & firma,const float * valores,int cantidad)` | Combina en `firma` los bits de cada uno de los `cantidad` floats. |
| `std::vector<std::vector<std::size_t>> agruparInstancias(const std::vector<ClaveInstancia> & claves)` | Agrupa las mallas candidatas con la misma malla, firma, espejado y nivel de detalle. Devuelve los grupos como posiciones en `claves`, en el orden de su primer miembro; las no candidatas quedan en grupos propios. |
| `std::vector<TramoDibujo> agruparSpritesContiguos(const std::vector<ClaveSprite> & claves)` | Parte la secuencia de sprites en tramos de sprites consecutivos con la misma ruta de textura, filtro, región y tinte, sin reordenar: los tramos cubren la secuencia en orden, así que dibujar cada tramo en una llamada rasteriza lo mismo en el mismo orden. |
| `std::vector<TramoDibujo> agruparTramosIguales(const std::vector<int> & clases)` | Parte una secuencia de clases en tramos consecutivos de la misma clase, sin reordenar; el terreno lo usa con el rango de índices de cada nodo. |

### [`Rendering/Escena/OrdenDibujo.cpp`](../../FunshiEngineGL/src/Rendering/Escena/OrdenDibujo.cpp)

#### Funciones libres e internas

| Función | Descripción |
|---|---|
| `int tramo(float distancia)` | Devuelve el tramo de distancia: 0 hasta 1 unidad y luego uno por cada potencia de 2. |
| `bool mismaRuta(const char * a,const char * b)` | Indica si dos rutas de textura son la misma; una nula y una vacía cuentan como la misma (color plano). |
| `bool spritesCompatibles(const ClaveSprite & a,const ClaveSprite & b)` | Indica si dos sprites pueden ir en el mismo dibujo: misma ruta, filtro, región y tinte, con los valores exactos. |

### [`Rendering/Escena/PiramideProfundidad.h`](../../FunshiEngineGL/src/Rendering/Escena/PiramideProfundidad.h)

#### `class Rendering::PiramideProfundidad`

Pirámide de profundidad en CPU para oclusión Hi-Z: niveles de mitad de tamaño donde cada píxel guarda la profundidad más lejana de su bloque. Una caja está tapada si su punto más cercano queda detrás del máximo de los píxeles que cubre.

| Función | Descripción |
|---|---|
| `void fijar(std::vector<float> nivel0,int ancho,int alto,const glm::mat4 & vistaProyeccion)` | Toma el nivel 0 de profundidades de ventana y la vista-proyección de su pasada y construye los niveles reduciendo bloques de 2x2 al máximo hasta 1x1. Deja la pirámide inválida si las dimensiones no coinciden con los datos. |
| `void invalidar()` | Borra todos los niveles; la pirámide queda inválida. |
| `bool valida() const` | Indica si la pirámide tiene niveles. |
| `const glm::mat4 & vistaProyeccion() const` | Devuelve la matriz vista-proyección de la pasada que produjo la profundidad. |
| `int ancho() const` | Devuelve el ancho del nivel 0, o 0 si no es válida. |
| `int alto() const` | Devuelve el alto del nivel 0, o 0 si no es válida. |
| `bool tapada(const glm::vec3 & minimo,const glm::vec3 & maximo) const` | Proyecta las ocho esquinas de la caja, elige el nivel donde cubre a lo sumo 4x4 píxeles y devuelve `true` si su profundidad más cercana es mayor que la máxima de esos píxeles. Devuelve `false` si no es válida, si la caja cruza el plano de la cámara o queda fuera de la pantalla. |
| `static void empacar(float profundidad,std::uint8_t rgba[4])` | Codifica una profundidad en [0, 1] en 24 bits RGB redondeando hacia arriba, con alfa 255. |
| `static float desempacar(const std::uint8_t rgba[4])` | Decodifica la profundidad de 24 bits guardada en los canales RGB. |
| `float maximoEn(int nivel,int x0,int y0,int x1,int y1) const` | Devuelve la profundidad máxima del rectángulo de píxeles del nivel dado, recortado a sus límites. |

### [`Rendering/Escena/ProyeccionCamara.h`](../../FunshiEngineGL/src/Rendering/Escena/ProyeccionCamara.h)

#### Funciones libres e internas

| Función | Descripción |
|---|---|
| `inline bool esOrtografica(const float p[16])` | Indica si la matriz de proyección en orden de columnas es ortográfica (elemento 11 igual a 0). |
| `inline float nearDesdeProyeccion(const float p[16])` | Devuelve la distancia al plano cercano de una proyección perspectiva calculada con los elementos 10 y 14; devuelve 0 en ortográfica y 0.01 si la matriz no permite obtener un valor positivo finito. |

### [`Rendering/Escena/RenderTarget.h`](../../FunshiEngineGL/src/Rendering/Escena/RenderTarget.h)

#### `class RenderTarget`

Envoltorio RAII de un destino de render a textura del backend (un FBO en OpenGL) con texturas de color y profundidad. Lo usan las vistas previas de cámara, el resaltado y la oclusión Hi-Z. El tamaño en uso coincide con el de las texturas salvo con `resizeReservando`, que deja las texturas más grandes y dibuja en el subrectángulo (0, 0, ancho, alto); lo usa el panel de escena durante la transición de viewport.

| Función | Descripción |
|---|---|
| `void destroy()` | Destruye el destino en el backend si existe y deja los handles inválidos y en 0 el tamaño en uso y el de las texturas. |
| `void crear(int anchoTexturas,int altoTexturas)` | Destruye el destino actual, crea uno con texturas de `anchoTexturas` por `altoTexturas` y toma sus texturas de color y profundidad; si la creación falla queda vacío. |
| `explicit RenderTarget(Rendering::Backend::IRenderBackend & backend)` | Construye un destino vacío asociado al backend con el que creará sus recursos. |
| `~RenderTarget()` | Destructor: destruye el destino en el backend. |
| `RenderTarget(const RenderTarget &) = delete` | Constructor de copia eliminado: `RenderTarget` no se puede copiar. |
| `RenderTarget & operator =(const RenderTarget &) = delete` | Operador de asignación por copia eliminado: `RenderTarget` no se puede copiar. |
| `void resize(int w,int h)` | Deja el destino con texturas del tamaño exacto dado y obtiene sus texturas de color y profundidad: lo recrea si el tamaño en uso o el de las texturas es otro. No hace nada si el tamaño no es positivo o si ya tiene ese tamaño exacto; si la creación falla queda vacío. |
| `void resizeReservando(int w,int h,int reservaAncho,int reservaAlto)` | Fija el tamaño en uso en `w` por `h` sin recrear el destino mientras sus texturas alcancen; si no alcanzan, las recrea con `max(w, reservaAncho)` por `max(h, reservaAlto)`. Se dibuja en el rectángulo (0, 0, `w`, `h`) y se muestra con las UV de `getUvMaxU` y `getUvMaxV`. No hace nada si el tamaño no es positivo; si la creación falla queda vacío. |
| `void bind()` | Enlaza el destino como framebuffer de dibujo si existe. |
| `void unbind()` | Vuelve a enlazar el framebuffer por defecto de la ventana. |
| `Rendering::Backend::Handle getTargetHandle() const` | Devuelve el handle del destino en el backend. |
| `Rendering::Backend::Handle getColorTexture() const` | Devuelve el handle de la textura de color. |
| `Rendering::Backend::Handle getDepthTexture() const` | Devuelve el handle de la textura de profundidad, o `kInvalidHandle` si el backend no la expone. |
| `int getWidth() const` | Devuelve el ancho en uso en píxeles. |
| `int getHeight() const` | Devuelve el alto en uso en píxeles. |
| `int getAllocatedWidth() const` | Devuelve el ancho de las texturas en píxeles; coincide con el ancho en uso salvo con `resizeReservando`. |
| `int getAllocatedHeight() const` | Devuelve el alto de las texturas en píxeles; coincide con el alto en uso salvo con `resizeReservando`. |
| `float getUvMaxU() const` | Devuelve la coordenada U donde termina el ancho en uso (el ancho en uso dividido por el de las texturas), o 1 si no hay texturas. |
| `float getUvMaxV() const` | Devuelve la coordenada V donde termina el alto en uso (el alto en uso dividido por el de las texturas), o 1 si no hay texturas. |

### [`Rendering/Escena/ResaltadoSeleccion.h`](../../FunshiEngineGL/src/Rendering/Escena/ResaltadoSeleccion.h)

#### `struct ResaltadoSeleccion::Parametros`

Parámetros resueltos del borde de selección: color, anchos del núcleo y de la caída, grosor, período y alfa de la línea de la parte tapada y radio en píxeles que recorren los shaders de distancia.

#### Funciones libres e internas

| Función | Descripción |
|---|---|
| `Parametros resolver(const Apariencia * apariencia,float escalaInterfaz)` | Devuelve los parámetros del resaltado: color de resaltado efectivo del perfil (o el por defecto si es nulo) y anchos escalados por la escala de interfaz acotada a [0.5, 4] (1 si no es finita), con el radio acotado a [1, 20]. |
| `float alfaHalo(float distancia,const Parametros & p)` | Devuelve el alfa del borde a la distancia dada en píxeles: 1 dentro del núcleo y cayendo con `smoothstep` hasta 0 al final de la caída; 0 para distancias negativas o no finitas. |
| `float alfaOculto(float distancia,float x,float y,const Parametros & p)` | Devuelve el alfa de la línea punteada de la parte tapada en el píxel (`x`, `y`): `alfaOculto` en la mitad de cada período diagonal dentro del grosor, y 0 en otro caso. |
| `float distanciaVista(float profundidad,float p10,float p14,bool ortografica)` | Convierte una profundidad del z-buffer en [0, 1] a distancia de vista positiva usando los elementos 10 y 14 de la proyección, en perspectiva u ortográfica; devuelve 0 si el denominador es nulo. |
| `float margen(float distancia)` | Devuelve el margen de profundidad para considerar visible un fragmento: 0.2 % de la distancia con un mínimo de 0.01. |
| `bool esVisible(float distanciaObjeto,float distanciaEscena)` | Indica si el fragmento del objeto está delante de lo visible en la escena, con el margen de profundidad de esa distancia. |

### [`Rendering/Escena/ResaltadoSeleccion.cpp`](../../FunshiEngineGL/src/Rendering/Escena/ResaltadoSeleccion.cpp)

#### Funciones libres e internas

| Función | Descripción |
|---|---|
| `float acotar(float v,float minimo,float maximo)` | Devuelve el valor acotado a [`minimo`, `maximo`]. |
| `float smoothstep(float a,float b,float x)` | Devuelve la interpolación suave cúbica de `x` entre `a` y `b`; si `b <= a` devuelve un escalón en `a`. |

### [`Rendering/Escena/SceneRenderer.h`](../../FunshiEngineGL/src/Rendering/Escena/SceneRenderer.h)

#### `class SceneRenderer`

Pasada de render de la escena que consume los `GameObject` solo como datos a través de un `FrameContext`. Es dueño del `MeshRenderer` y de los renderers de grilla, sombras, sprites, tilemaps, terrenos, partículas, canvas 3D e impostores, de la caché de lotes estáticos, la oclusión Hi-Z, los efectos de pantalla y los destinos de vistas previas y resaltado y accede a la GPU solo a través de `IRenderBackend`.

| Función | Descripción |
|---|---|
| `explicit SceneRenderer(Rendering::Backend::IRenderBackend & backend)` | Construye el renderer sobre el backend inyectado: crea el `MeshRenderer` y la pasada de efectos y asigna el backend a todos los renderers internos. |
| `~SceneRenderer()` | Destructor por defecto: libera los renderers y destinos que posee. |
| `void setTextureManager(TextureManager * textureManager)` | Inyecta el gestor de texturas compartidas en el `MeshRenderer`, los renderers de sprites, tilemaps, terrenos, partículas y canvas 3D y la pasada de efectos. |
| `void setResolvedorMateriales(IResolutorMateriales * resolvedor)` | Inyecta en el `MeshRenderer` el resolvedor que decide el material de cada región de una malla. |
| `void setGestorShaders(Rendering::GestorShaders * gestorShaders)` | Guarda el gestor de shaders y lo reparte a la pasada de efectos, el `MeshRenderer`, los impostores, el renderer de líneas global y los renderers de sprites, tilemaps, terrenos, partículas y canvas 3D. |
| `Rendering::TerrenoRenderer & getTerrenoRenderer()` | Devuelve el `TerrenoRenderer` interno, que usa la herramienta de pinceles para subir la zona modificada y dibujar el anillo del pincel. |
| `void render(const FrameContext & ctx,GameObject * activeCameraObject,CameraComponent * camara)` | Renderiza el frame desde la cámara activa: prepara las sombras, dibuja las vistas previas, recoge el resaltado y resuelve los efectos de pantalla, y luego dibuja la pasada principal al destino del panel o a la ventana, pasando por un destino propio cuando hay efectos, resaltado u oclusión. Si el contexto trae reserva para el destino del panel, lo reserva con `resizeReservando` y dibuja en el subrectángulo del tamaño pedido. |
| `const std::vector<std::unique_ptr<RenderTarget>> & viewportTargets() const` | Devuelve los destinos de render de las vistas previas de cámara generadas en el último frame; queda vacío cuando el frame no tiene interfaz del editor. |
| `const std::vector<GameObject * > & viewportObjects() const` | Devuelve los objetos de cámara que generaron cada vista previa, en el mismo orden que `viewportTargets()`. |
| `const Rendering::CacheLotesPorVista & lotesEstaticos() const` | Devuelve las cachés del lote estático de la pasada principal y de cada vista previa. |
| `void limpiarCachesEscena()` | Libera las cachés de GPU ligadas a la escena actual (lotes estáticos, impostores, mallas de tilemaps y del `MeshRenderer`, partículas, canvas y terrenos) sin descartar shaders ni texturas compartidas. |
| `void purgarTexturasExpiradas()` | Pide al `MeshRenderer` que libere las texturas compartidas expiradas. |
| `void destruir()` | Libera con el contexto gráfico activo todos los recursos de GPU del renderer: lotes, impostores, grilla, efectos, cubemap y cubo del skybox, sprites, partículas, canvas, tilemaps, terrenos, el shader del renderer de líneas y los destinos y programas del resaltado. |
| `static void colorFondo(const FrameContext & ctx,float out[3])` | Escribe en `out` el color de limpieza del frame: el del contexto si lo trae, o el fondo efectivo del perfil de apariencia (negro si tampoco hay perfil). |
| `void dibujarViewportsPrevios(const FrameContext & ctx)` | Por cada cámara con vista previa activa dibuja la escena en un destino de 400x250, reutilizando el del frame anterior para el mismo objeto, y reemplaza las listas de destinos y objetos. No hace nada si el backend no está disponible. Sin interfaz del editor (`hayInterfazEditor` falso) vincula cada cámara con vista previa a su objeto, pero no dibuja ni crea destinos y deja las listas vacías. Al terminar desaloja las cachés de lote estático de las vistas previas que no se dibujaron en el cuadro. |
| `void dibujarEscena(const FrameContext & ctx,const float view[16],const float projection[16],GameObject * camaraOjo,int viewportAncho,int viewportAlto,bool esPasadaPrincipal)` | Dibuja la escena con la vista y proyección dadas: configura el renderer de líneas y el horizonte, dibuja el cielo (fuera de 2D) y la grilla, fija la niebla y las luces, y dibuja objetos, terrenos, tilemaps, sprites (en modo malla si corresponde), partículas, canvas 3D y, en la pasada principal, la guía de eje. Los objetos usan la caché de lote estático de la vista: la principal o la de la cámara de la vista previa. |
| `void prepararLucesFrame(const FrameContext & ctx)` | Pasa al `MeshRenderer` las luces del frame y la luz ambiente global. |
| `void prepararSombras(const FrameContext & ctx,CameraComponent * camara)` | Arma la entrada de `PasadaSombras` con las luces y sus dueños, los objetos, los terrenos (fuera de 2D), el tamaño del framebuffer y la posición y frente de la cámara, y ejecuta la pasada que genera los mapas de profundidad del frame. |
| `void dibujarGameObjectsConOjo(const FrameContext & ctx,GameObject * camaraOjo,const float view[16],const float projection[16],int anchoPx,int altoPx)` | Dibuja las mallas de los objetos aplicando las reglas de descarte de `ConfigRendimiento`, recorte por clústeres, oclusión Hi-Z, orden de dibujo, instanciado, lotes estáticos e impostores según la configuración; luego dibuja los marcadores de depuración y por último las capas de primer plano y overlay con la proyección de primer plano tras limpiar la profundidad. Con el orden, el instanciado o el lote activos resuelve una sola vez el material de cada región de cada malla visible y lo usa para el orden, el instanciado, el lote y el dibujo. |
| `void dibujarObjectConOjo(const FrameContext & ctx,GameObject * object,GameObject * camaraOjo,const float view[16],const float projection[16],bool mallas=true,bool marcadores=true)` | Procesa un objeto activo: si `mallas` es verdadero resuelve su malla, la descarta o la envía a impostor, a la lista de pendientes de su capa o la dibuja directamente con el nivel de detalle elegido; si `marcadores` es verdadero dibuja los marcadores de luz y cámara y el collider visible. |
| `bool cajaMalla(const Mesh * malla,const float modelo[16],glm::vec3 & minimo,glm::vec3 & maximo)` | Calcula la caja en el mundo de la malla con la matriz dada, cacheando la caja local por malla según su cantidad de vértices y revisión de geometría. Devuelve `false` si la malla es nula, tiene huesos o no se pueden calcular sus límites. |
| `bool descartarMalla(const FrameContext & ctx,GameObject * object,const glm::vec3 & minimo,const glm::vec3 & maximo)` | Indica si el objeto con esa caja no se dibuja por frustum, distancia, tamaño u oclusión, registrando el motivo en las estadísticas. El objeto seleccionado nunca se descarta. |
| `void dibujarCanvas3D(const FrameContext & ctx,const float view[16],const float projection[16],GameObject * camaraOjo,int viewportAncho,int viewportAlto,bool esPasadaPrincipal)` | Dibuja los canvas en modo cámara (solo desde su cámara o en la vista del editor) y en modo mundo, ordenados del más lejano al más cercano; en la pasada principal del editor agrega el contorno del canvas seleccionado y del elemento seleccionado. |
| `void dibujarParticulas(const FrameContext & ctx,const float view[16],const float projection[16])` | Dibuja las partículas del sistema de la escena si existe y tiene partículas. |
| `void dibujarSprites(const FrameContext & ctx,const float view[16],const float projection[16])` | Recoge los objetos activos con `SpriteRenderer`, los ordena de forma estable por la Z de su matriz de mundo (de atrás hacia adelante) y dibuja cada sprite con su textura, tinte, tamaño, rectángulo UV (invertido si tiene volteo horizontal) y filtro. Los dibuja por tramos de sprites consecutivos con la misma textura, filtro, región y tinte (`agruparSpritesContiguos`), cada tramo con `SpriteRenderer::dibujarLote`, sin cambiar el orden. |
| `void dibujarTilemaps(const FrameContext & ctx,const float view[16],const float projection[16])` | Recoge los objetos activos con `Tilemap` y malla horneada, los ordena de forma estable por la Z de su matriz de mundo y dibuja cada malla con la imagen de su tileset. |
| `void dibujarTerrenos(const FrameContext & ctx,const float view[16],const float projection[16])` | Inicia el frame del `TerrenoRenderer` y dibuja cada componente `Terreno` activo con datos usando la matriz de mundo de su objeto y el entorno de luces del `MeshRenderer`. |
| `bool recogerResaltado(const FrameContext & ctx)` | Junta las mallas (con sus huesos si hay pose), sprites y tilemaps del objeto seleccionado y de sus descendientes activos. Devuelve `true` si hay algo que resaltar; `false` si no hay selección, no se muestran visuales de depuración o los shaders fallaron. |
| `std::vector<Rendering::EfectoResuelto> resolverEfectosComponentes(const FrameContext & ctx,GameObject * camaraObjeto,CameraComponent * camara)` | Recoge los componentes `EfectoPantalla` de los objetos activos con su matriz de mundo y los resuelve para la cámara que dibuja, actualizando sus pesos y fundidos. Devuelve la lista de efectos resueltos, vacía si no hay cámara o efectos. |
| `void dibujarResaltado(const FrameContext & ctx,const float view[16],const float projection[16],RenderTarget & destino,int ancho,int alto)` | Dibuja el borde de selección sobre `destino` en tres pasos: silueta en una máscara comparada con la profundidad de la escena (visible y tapada), distancia a la máscara en una pasada separada y composición del borde con alfa. Marca el resaltado como fallido si sus shaders no se pueden obtener. |
| `bool dibujarVentanaConResaltado(const FrameContext & ctx,GameObject * activeCameraObject,CameraComponent * camara)` | Dibuja la pasada principal en un destino propio del tamaño de la ventana, aplica el resaltado y copia el resultado a la ventana con el shader `copia_pantalla`. Devuelve `false` si no hay gestor de shaders, tamaño válido, shader de copia o destino. |
| `void dibujarMarcadorLuz(GameObject * object,const Apariencia * apariencia)` | Dibuja un octaedro de alambre de radio 0.5 en la posición del objeto, con el color de marcador de luz del perfil o el amarillo por defecto. |
| `void dibujarMarcadorCamara(const FrameContext & ctx,GameObject * object)` | Dibuja en alambre el frustum de la cámara del objeto (pirámide truncada en perspectiva o caja en ortográfica) con el aspecto del destino o de ImGui y el color de marcador de cámara del perfil o el cian por defecto. |
| `void dibujarCielo(const FrameContext & ctx,const float view[16],const float projection[16],const float camaraMundo[3])` | Dibuja el fondo de la escena sin escribir profundidad: el cubemap del primer `Skybox` visible si tiene las seis caras y se puede dibujar, o en su defecto el cielo degradado procedural con un triángulo a pantalla completa y los parámetros efectivos del perfil. No hace nada sin perfil de apariencia. |
| `bool dibujarSkyboxCubemap(const Skybox * skybox,const float view[16],const float projection[16])` | Dibuja el cubemap del `Skybox` en un cubo centrado en la cámara (vista sin traslación, comparación de profundidad menor o igual y sin escribir profundidad), recargándolo cuando cambia la clave de rutas y fechas, verificada como mucho una vez por segundo. Devuelve `false` si falta alguna cara, el cubemap no se pudo cargar o falta el shader o la malla. |
| `bool cargarCubemap(const std::string rutas[6])` | Decodifica las seis caras como RGBA con stb_image y crea la textura cubemap con mipmaps. Devuelve `false` e informa por `stderr` si alguna cara no se puede leer, no son cuadradas o no tienen el mismo tamaño, o si el backend no crea la textura. |
| `void dibujarGuiaEje(const FrameContext & ctx,const float camaraMundo[3])` | Dibuja la recta guía del eje activo sobre el objeto seleccionado, en coordenadas globales o locales, hasta el horizonte con el difuminado de la grilla y el color del eje ajustado al contraste con la grilla o el fondo. |
| `void dibujarGrillaEditor(const FrameContext & ctx,const float camaraMundo[3],const float projection[16])` | Si la grilla está activada, dibuja la grilla 2D en modo 2D o la del primer objeto con componente `Grid`. |
| `void dibujarGrilla2D(const FrameContext & ctx,const float camaraMundo[3],const float projection[16])` | Dibuja una grilla en el plano XY que cubre la vista ortográfica, con un paso que crece en factores de 5 para limitar la densidad, líneas mayores cada 5 y los ejes X e Y coloreados, con colores grises según la luminosidad del fondo. |
| `void dibujarGrilla(const FrameContext & ctx,GameObject * object,const float camaraMundo[3])` | Dibuja la grilla infinita del componente `Grid` del objeto con su matriz de mundo, el color efectivo del perfil y el difuminado del radio actual. No hace nada si la grilla no es visible o falta el perfil. |
| `static float radioDifuminado(const FrameContext & ctx)` | Devuelve el radio del difuminado del piso del perfil de apariencia (o el valor por defecto sin perfil), acotado por `Difuminado::desdeRadio`. |
| `bool colorReferenciaGuia(const FrameContext & ctx,float out[3]) const` | Escribe en `out` el color contra el que se mide el contraste de la guía de eje: el color efectivo de la primera grilla si es visible, o el color de fondo. Devuelve `false` si no hay perfil de apariencia o `out` es nulo. |
| `bool oclusionPedida() const` | Indica si la oclusión está activada en la configuración de rendimiento y el backend admite lectura asíncrona. |

#### `struct SceneRenderer::FrameContext`

Datos de la escena para un frame de render, válidos solo durante `render`: lista de objetos, perfil de apariencia, `AssetManager`, delta de tiempo, selección, luces y sus dueños, tamaño del framebuffer y destino opcional del panel, guía de eje, modo 2D, sistema de partículas, propiedades de escena, color de fondo, cámara del juego, banderas de vista del editor, grilla y modo malla, escala de interfaz y si hay interfaz del editor que muestre las vistas previas de cámara. Opcionalmente trae el registro dueño de la lista: con él, las pasadas de terrenos, tilemaps, sprites y canvas 3D recorren sus vistas por tipo en lugar de la lista entera.

#### `struct SceneRenderer::MallaPendiente`

Malla visible acumulada para dibujarla después: objeto, malla, matriz de modelo, distancia lejana y al centro, centro en el mundo y nivel de detalle.

#### `struct SceneRenderer::CajaCacheMalla`

Caja local cacheada de una malla junto con la cantidad de vértices y la revisión de geometría con que se calculó.

#### `struct SceneRenderer::MallaResaltada`

Malla a resaltar: malla, matriz de modelo y matrices de huesos opcionales con su cantidad.

#### `struct SceneRenderer::SpriteResaltado`

Sprite a resaltar con su matriz de modelo.

#### `struct SceneRenderer::TilemapResaltado`

Tilemap a resaltar con su matriz de modelo y la ruta de su tileset.

### [`Rendering/Escena/SceneRenderer.cpp`](../../FunshiEngineGL/src/Rendering/Escena/SceneRenderer.cpp)

#### `struct SceneRenderer::render::PasadaEscena`

Guardia local de `render` que abre una pasada de escena en las estadísticas globales y mide el tiempo de dibujo mientras dura, cerrando la pasada al salir por cualquier camino.

| Función | Descripción |
|---|---|
| `PasadaEscena()` | Abre una pasada de escena en `Estadisticas::global()` e inicia el cronómetro de dibujo. |
| `~PasadaEscena()` | Cierra la pasada de escena en las estadísticas globales; el cronómetro suma el tiempo de dibujo transcurrido. |

#### `struct SceneRenderer::render::FinFrameCanvas`

Guardia local de `render` que, al salir, llama a `finFrame()` del renderer de canvas 3D para liberar los lotes de los canvas no dibujados en el frame.

| Función | Descripción |
|---|---|
| `~FinFrameCanvas()` | Llama a `finFrame()` del `CanvasRenderer3D` referenciado. |

### [`Rendering/Escena/SceneRendererCanvas.cpp`](../../FunshiEngineGL/src/Rendering/Escena/SceneRendererCanvas.cpp)

#### `struct SceneRenderer::dibujarCanvas3D::Visible`

Canvas visible en la pasada: objeto, plano donde se dibuja y distancia de su centro al ojo.

#### Funciones libres e internas

| Función | Descripción |
|---|---|
| `void agregarRect(LineBuilder & builder,const PlanoCanvas & plano,float x,float y,float w,float h,const glm::vec3 & ojo,const float color[4])` | Agrega al constructor de líneas el contorno cerrado del rectángulo dado en el plano del canvas, con las esquinas apenas desplazadas hacia el ojo. |

### [`Rendering/Escena/SceneRendererDetalle.h`](../../FunshiEngineGL/src/Rendering/Escena/SceneRendererDetalle.h)

#### Funciones libres e internas

| Función | Descripción |
|---|---|
| `static std::int64_t mtimeSegundos(const std::string & ruta)` | Devuelve la fecha de última modificación del archivo como cuenta del reloj del sistema de archivos desde su época, o 0 si no existe o no se puede consultar. |

### [`Rendering/Escena/SceneRendererObjetos.cpp`](../../FunshiEngineGL/src/Rendering/Escena/SceneRendererObjetos.cpp)

#### `struct SceneRenderer::dibujarSprites::Entrada`

Sprite a dibujar con su Z de orden y su matriz de mundo.

#### `struct SceneRenderer::dibujarTilemaps::Entrada`

Tilemap a dibujar con su matriz de mundo, su Z de orden y la ruta de su tileset.

#### Funciones libres e internas

| Función | Descripción |
|---|---|
| `bool objetoEstaticoElegibleParaLote(GameObject * obj,const Mesh * malla)` | Indica si el objeto puede combinarse en un lote estático: malla no vacía con normales, sin huesos ni geometría modificada y con hasta `kMaxTriangulosPieza` triángulos, sin animadores, sin cuerpo rígido con masa y sin scripts en él ni en sus ancestros. |

### [`Rendering/Escena/SceneRendererResaltado.cpp`](../../FunshiEngineGL/src/Rendering/Escena/SceneRendererResaltado.cpp)

#### Funciones libres e internas

| Función | Descripción |
|---|---|
| `bool esParteDeLaSeleccion(GameObject * objeto,GameObject * seleccionado)` | Indica si el objeto es el seleccionado o desciende de él, recorriendo hasta 1024 niveles de padres. |

## Rendering/Estadisticas

Contadores de rendimiento por cuadro del motor. `Estadisticas` acumula llamadas de dibujo, triángulos, objetos descartados por motivo, lotes, impostores, clústeres, mapas de sombra y tiempos de dibujo y física, cierra cada cuadro y mantiene un promedio móvil que leen el overlay del viewport y el comando `stats` del canal de control.

### [`Rendering/Estadisticas/EstadisticasCuadro.h`](../../FunshiEngineGL/src/Rendering/Estadisticas/EstadisticasCuadro.h)

#### `enum Rendering::MotivoDescarte`

Motivo por el que un objeto no se dibujó: `Frustum`, `Distancia`, `Tamano` u `Oclusion`; `Cantidad` es el número de motivos.

#### `struct Rendering::EstadisticasFisica`

Estado de la simulación física en un cuadro: cuerpos activos y dormidos, pares de la fase ancha y si se alcanzó el tope de subpasos.

#### `struct Rendering::EstadisticasCuadro`

Contadores de un cuadro: llamadas de dibujo y triángulos de la escena y de otras vistas, objetos dibujados y descartados por motivo, instancias, lotes estáticos, impostores, clústeres, pasadas de sombra (dibujadas y reutilizadas), tiempos de CPU de dibujo, física y cuadro en milisegundos y el estado de la física.

| Función | Descripción |
|---|---|
| `std::uint32_t totalDescartados() const` | Devuelve la suma de los objetos descartados por todos los motivos. |

#### `class Rendering::Estadisticas`

Acumulador global de estadísticas de render. Suma los contadores del cuadro en curso desde el hilo principal, al cerrarlo lo guarda como último cuadro y en un historial circular de `kVentana` (60) cuadros para calcular promedios, y conserva las capacidades del contexto gráfico.

| Función | Descripción |
|---|---|
| `static Estadisticas & global()` | Devuelve la instancia única de `Estadisticas`, creada en el primer uso. |
| `void cerrarCuadro(float msCuadro)` | Cierra el cuadro en curso con su duración `msCuadro`: lo guarda como último cuadro y en el historial, incrementa el total y empieza un cuadro vacío que conserva el estado de la física; también cierra cualquier pasada de escena abierta. |
| `void registrarDibujo(std::uint64_t triangulos)` | Cuenta una llamada de dibujo con sus triángulos: dentro de una pasada de escena suma a los contadores de la escena y fuera de ella a los de otras vistas. |
| `void abrirPasadaEscena()` | Abre una pasada de escena (anidable): los dibujos registrados cuentan para la escena. |
| `void cerrarPasadaEscena()` | Cierra una pasada de escena abierta; no baja de cero. |
| `bool enPasadaEscena() const` | Indica si hay al menos una pasada de escena abierta. |
| `void registrarObjetoDibujado(std::uint32_t n=1)` | Suma `n` objetos dibujados al cuadro en curso. |
| `void registrarDescarte(MotivoDescarte motivo)` | Suma un objeto descartado por el motivo indicado; ignora valores fuera de rango. |
| `void registrarInstancias(std::uint32_t n)` | Suma `n` instancias dibujadas al cuadro en curso. |
| `void registrarLoteEstatico(std::uint32_t objetosAgrupados)` | Cuenta un lote estático dibujado y suma los objetos agrupados en él. |
| `void registrarImpostores(std::uint32_t dibujados,std::uint32_t horneados=0)` | Suma los impostores dibujados y horneados en el cuadro en curso. |
| `void registrarClusteres(std::uint32_t dibujados,std::uint32_t descartados)` | Suma los clústeres de mallas grandes dibujados y descartados en el cuadro en curso. |
| `void registrarMapaSombra()` | Cuenta una pasada de profundidad dibujada (un mapa de sombra o una cara de un cubemap). |
| `void registrarMapaSombraReutilizado(std::uint32_t pasadas=1)` | Suma pasadas de sombra que no se dibujaron porque se reutilizó el mapa del cuadro anterior. |
| `void registrarMapaSombraEstaticoReutilizado(std::uint32_t pasadas=1)` | Suma pasadas de sombra en las que el mapa estático se copió y solo se redibujaron los objetos dinámicos. |
| `void sumarMallasEnSombra(std::uint32_t n)` | Suma `n` mallas dibujadas en pasadas de sombra. |
| `void sumarMsDibujo(float ms)` | Suma milisegundos de CPU al tiempo de dibujo del cuadro en curso. |
| `void sumarMsFisica(float ms)` | Suma milisegundos de CPU al tiempo de física del cuadro en curso. |
| `void fijarFisica(const EstadisticasFisica & f)` | Reemplaza el estado de la física del cuadro en curso. |
| `void fijarCapacidades(const CapacidadesGrafico & c)` | Guarda las capacidades del contexto gráfico; `reiniciar` no las borra. |
| `const CapacidadesGrafico & capacidades() const` | Devuelve las capacidades del contexto gráfico guardadas. |
| `const EstadisticasCuadro & ultimo() const` | Devuelve los contadores del último cuadro cerrado. |
| `EstadisticasCuadro promedio() const` | Devuelve el promedio de los cuadros del historial (hasta 60), con los contadores redondeados al entero más cercano y el estado de física del último cuadro; si no hay cuadros devuelve contadores en cero. |
| `int cuadrosEnPromedio() const` | Devuelve cuántos cuadros entran en el promedio actual. |
| `std::uint64_t cuadrosTotales() const` | Devuelve la cantidad total de cuadros cerrados desde el último reinicio. |
| `void reiniciar()` | Vuelve todos los contadores, el historial y los totales a cero, conservando las capacidades del contexto gráfico. |

#### `class Rendering::CronometroEstadisticas`

Cronómetro de ámbito: mide el tiempo entre su construcción y su destrucción y lo suma al tiempo de dibujo o de física de `Estadisticas::global()`.

| Función | Descripción |
|---|---|
| `explicit CronometroEstadisticas(Destino destino)` | Guarda el destino y el instante de inicio de la medición. |
| `~CronometroEstadisticas()` | Calcula los milisegundos transcurridos desde la construcción y los suma al tiempo de dibujo o de física de las estadísticas globales. |
| `CronometroEstadisticas(const CronometroEstadisticas &) = delete` | Constructor de copia eliminado: `CronometroEstadisticas` no se puede copiar. |
| `CronometroEstadisticas & operator =(const CronometroEstadisticas &) = delete` | Operador de asignación por copia eliminado: `CronometroEstadisticas` no se puede copiar. |

#### `enum Rendering::CronometroEstadisticas::Destino`

Contador al que se suma el tiempo medido: `Dibujo` o `Fisica`.

### [`Rendering/Estadisticas/EstadisticasCuadro.cpp`](../../FunshiEngineGL/src/Rendering/Estadisticas/EstadisticasCuadro.cpp)

#### Funciones libres e internas

| Función | Descripción |
|---|---|
| `std::int64_t ahoraNs()` | Devuelve el instante actual del reloj monótono (`steady_clock`) en nanosegundos. |

## Rendering/Lineas

Dibujo de líneas gruesas del editor con el pipeline moderno de OpenGL: cada segmento se expande en un quad de dos triángulos cuyo ancho en píxeles resuelve el shader. Incluye el constructor de geometría en CPU, el batch en GPU, el renderer de líneas con su shader, la grilla infinita con difuminado radial y las guías de eje de los objetos.

### [`Rendering/Lineas/GrillaRenderer.h`](../../FunshiEngineGL/src/Rendering/Lineas/GrillaRenderer.h)

#### `class GrillaRenderer`

Renderer de la grilla del editor: un plano infinito con separación fija (líneas secundarias cada unidad y principales cada 5) recortado a un círculo horizonte centrado en la cámara, con difuminado radial por vértice y ejes X, Y y Z coloreados. Mantiene un `LineBuilder` y un `LineBatch` por ancho de línea (1, 2 y 3 px) y solo reconstruye la geometría cuando cambian la cámara local, el radio o el color.

| Función | Descripción |
|---|---|
| `explicit GrillaRenderer(Rendering::Backend::IRenderBackend & backend)` | Constructor: guarda el backend de render inyectado y crea con él los tres batches de líneas (secundarias, principales y ejes). |
| `~GrillaRenderer()` | Destructor: descarta la geometría en CPU llamando a `destruir`; los batches liberan sus recursos de GPU en sus propios destructores. |
| `void dibujar(const float model[16],const float colorGrilla[3],const float camaraMundo[3],const Difuminado & dif)` | Dibuja la grilla con la matriz `model` del objeto "Grilla": transforma la cámara al espacio local, acota el difuminado, reconstruye y vuelve a subir la geometría solo si cambió la clave (cámara, radio, subdivisiones o color) y dibuja los tres batches con anchos de 1, 2 y 3 px habilitando el blending. No hace nada si falta algún puntero o el backend no está disponible. |
| `void destruir()` | Vacía la geometría en CPU de los tres anchos e invalida la clave de caché, de modo que la siguiente llamada a `dibujar` reconstruye la grilla. |
| `void reconstruir(const float color[3],float camX,float camZ,const Difuminado & dif)` | Reconstruye la geometría completa para el color, la cámara local y el difuminado dados: líneas secundarias y principales dentro del radio en X y en Z, ejes X y Z sobre el plano y un segmento vertical del eje Y con el alfa correspondiente a la distancia de la cámara al origen. |

### [`Rendering/Lineas/GrillaRenderer.cpp`](../../FunshiEngineGL/src/Rendering/Lineas/GrillaRenderer.cpp)

#### Funciones libres e internas

| Función | Descripción |
|---|---|
| `void agregarSegmentoRGBA(LineBuilder & out,const float color[3],float ax,float az,float alphaA,float bx,float bz,float alphaB)` | Agrega al `LineBuilder` un segmento de la grilla sobre el plano Y = 0 entre (`ax`, `az`) y (`bx`, `bz`) con el color dado y un alfa distinto en cada extremo, que el batch interpola a lo largo del segmento. |
| `void emitirLineaPlano(LineBuilder & out,const float color[3],float fija,float camX,float camZ,bool variaZ,const Difuminado & dif)` | Emite una línea de la grilla paralela a Z (si `variaZ`) o a X, situada en la coordenada `fija`, recortada al círculo de radio `dif.fin` centrado en la cámara y subdividida en `kSubdivisiones` tramos con el alfa de cada vértice según su distancia radial. No emite nada si la línea queda fuera del círculo. |
| `void colorEjeConContraste(int eje,const float colorGrilla[3],float out[3])` | Escribe en `out` el color RGB del eje indicado (X rojo, Y verde, Z azul) ajustado por contraste contra el color efectivo de la grilla, usando `GuiaEje::colorEfectivo`. |

### [`Rendering/Lineas/GuiaEje.h`](../../FunshiEngineGL/src/Rendering/Lineas/GuiaEje.h)

#### `struct GuiaEje::Eje`

Recta de una guía de eje: origen (posición del objeto en el mundo) y dirección unitaria.

#### Funciones libres e internas

| Función | Descripción |
|---|---|
| `bool calcularEje(const float matrizGlobal[16],int eje,bool coordenadasGlobales,Eje * out)` | Calcula en `out` la recta de la guía del eje `eje` a partir de la matriz global en column-major: el origen es la traslación y la dirección es el eje del mundo en modo global o la columna del eje normalizada en modo local. Devuelve `false` sin modificar `out` si el eje no es válido, la matriz tiene valores no finitos o la columna es degenerada. |
| `void emitir(LineBuilder & out,const Eje & eje,const float camaraMundo[3],const float color[3],const Difuminado & dif)` | Agrega a `out` la guía de eje recortada analíticamente a la esfera del horizonte centrada en la cámara y al plano del suelo (Y = −0.5), subdividida en `dif.subdivisiones` tramos con el alfa de cada vértice según su distancia 3D a la cámara. No emite nada si los datos no son válidos o la recta queda fuera del horizonte o bajo el suelo. |
| `void colorEje(int eje,float rgba[4])` | Escribe en `rgba` el color base opaco del eje: X rojo, Y verde, Z azul, y blanco para un eje no válido; no hace nada si `rgba` es `nullptr`. |
| `void colorEfectivo(int eje,const float referencia[3],float rgba[4])` | Escribe en `rgba` el color base del eje ajustado por contraste contra el color `referencia` con `AparienciaUtil::ejeContraste`; con `referencia` nula deja el color base y con `rgba` nulo no hace nada. |

### [`Rendering/Lineas/LineBatch.h`](../../FunshiEngineGL/src/Rendering/Lineas/LineBatch.h)

#### `class LineBatch`

Lado GPU de un `LineBuilder`: posee con RAII un handle opaco al batch de líneas del backend (VAO y VBO en OpenGL 3) y su cantidad de vértices. Lo reutilizan la grilla, los marcadores y los colliders frame a frame, subiendo la geometría la primera vez y actualizándola después, con un único draw call por pase.

| Función | Descripción |
|---|---|
| `void destroy()` | Destruye el batch en el backend si existe, invalida el handle y pone a cero la cantidad de vértices. |
| `explicit LineBatch(Rendering::Backend::IRenderBackend & backend)` | Constructor: guarda el backend con el que se crean y destruyen los recursos, sin crear ninguno todavía. |
| `~LineBatch()` | Destructor: libera el recurso de GPU del batch si existe. |
| `LineBatch(const LineBatch &) = delete` | Constructor de copia eliminado: `LineBatch` no se puede copiar. |
| `LineBatch & operator =(const LineBatch &) = delete` | Operador de asignación por copia eliminado: `LineBatch` no se puede copiar. |
| `LineBatch(LineBatch && other)` | Constructor de movimiento: toma el backend, el handle y la cantidad de vértices de `other` y deja a `other` sin recurso. |
| `LineBatch & operator =(LineBatch && other)` | Asignación por movimiento: libera el recurso propio y toma el backend, el handle y la cantidad de vértices de `other`, que queda sin recurso. Devuelve `*this`. |
| `void upload(const LineBuilder & builder)` | Crea un recurso nuevo en el backend con los vértices del builder, liberando antes el anterior; si el builder está vacío no hace nada. |
| `void update(const LineBuilder & builder)` | Vuelve a subir la geometría del builder sobre el recurso existente, o lo crea con `upload` si aún no existe. Con un builder vacío deja la cantidad de vértices en 0 y conserva el recurso. |
| `bool isUploaded() const` | Indica si el batch tiene un recurso creado en el backend. |
| `std::size_t getVertexCount() const` | Devuelve la cantidad de vértices subidos. |
| `void draw() const` | Dibuja el batch como triángulos a través del backend; no hace nada si no hay recurso o vértices. |

### [`Rendering/Lineas/LineBuilder.h`](../../FunshiEngineGL/src/Rendering/Lineas/LineBuilder.h)

#### `class LineBuilder`

Constructor en CPU de la geometría de líneas gruesas (grilla, marcadores de luz y cámara, wireframes de colliders): cada segmento se convierte en seis vértices de 12 floats con los extremos inicial y final, el lado, el avance y el color RGBA, que el shader expande en un quad. No depende de OpenGL ni de glm, de modo que puede probarse sin ventana.

| Función | Descripción |
|---|---|
| `static std::size_t stride()` | Devuelve el tamaño en bytes de un vértice (12 floats), usado como stride del VAO. |
| `static std::size_t offsetInicio()` | Devuelve el desplazamiento en bytes del extremo inicial dentro del vértice (0). |
| `static std::size_t offsetFin()` | Devuelve el desplazamiento en bytes del extremo final dentro del vértice (3 floats). |
| `static std::size_t offsetLado()` | Devuelve el desplazamiento en bytes del atributo de lado dentro del vértice (6 floats). |
| `static std::size_t offsetAvance()` | Devuelve el desplazamiento en bytes del atributo de avance dentro del vértice (7 floats). |
| `static std::size_t offsetColor()` | Devuelve el desplazamiento en bytes del color RGBA dentro del vértice (8 floats). |
| `void limpiar()` | Descarta la geometría acumulada conservando la capacidad reservada. |
| `void agregarSegmento(const float inicio[3],const float fin[3],const float rgba[4])` | Agrega un segmento con el mismo color RGBA en ambos extremos. |
| `void agregarSegmento(const float inicio[3],const float fin[3],const float rgbaInicio[4],const float rgbaFin[4])` | Agrega un segmento con un color RGBA en cada extremo, que el quad interpola a lo largo del segmento; ignora la llamada si algún puntero es nulo. |
| `void agregarPolilinea(const float * puntos,std::size_t cantidad,bool cerrada,const float rgba[4])` | Agrega una polilínea de `cantidad` puntos XYZ contiguos con un color único, uniendo el último con el primero si `cerrada`; no agrega nada si hay menos de dos puntos o algún puntero es nulo. |
| `void agregarPolilineaVertices(const float * puntosRGBA,std::size_t cantidad,bool cerrada)` | Agrega una polilínea con color por vértice a partir de puntos de 7 floats (XYZ y RGBA), cerrándola si `cerrada`; no agrega nada si hay menos de dos puntos o el puntero es nulo. |
| `void agregarAristas(const float * vertices,std::size_t cantidad,const int * aristas,std::size_t pares,const float rgba[4])` | Agrega un segmento por cada par de índices de `aristas` sobre la lista de vértices XYZ, con un color único; ignora los índices negativos o fuera de rango. |
| `void agregarAristasColoreadas(const float * verticesRGBA,std::size_t cantidad,const int * aristas,std::size_t pares)` | Agrega un segmento por cada par de índices de `aristas` sobre vértices de 7 floats (XYZ y RGBA), con el color de cada vértice en su extremo; ignora los índices negativos o fuera de rango. |
| `void agregarCaja(const float centro[3],const float semilado[3],const float rgba[4])` | Agrega las 12 aristas del wireframe de una caja alineada a los ejes definida por `centro` y `semilado`, con un color único; ignora la llamada si algún puntero es nulo. |
| `bool vacio() const` | Indica si no hay geometría acumulada. |
| `std::size_t cantidadVertices() const` | Devuelve la cantidad de vértices acumulados (floats divididos por 12). |
| `std::size_t cantidadSegmentos() const` | Devuelve la cantidad de segmentos acumulados (vértices divididos por 6). |
| `const float * vertices() const` | Devuelve un puntero a los floats de los vértices, o `nullptr` si no hay geometría. |
| `std::size_t bytes() const` | Devuelve el tamaño en bytes de los vértices acumulados. |
| `void agregarQuad(const float a[3],const float b[3],const float rgbaA[4],const float rgbaB[4])` | Agrega los seis vértices de los dos triángulos que cubren el segmento `a`–`b`, con el lado y el avance de cada vértice y el color del extremo correspondiente (`rgbaA` en avance 0 y `rgbaB` en avance 1). |
| `void copiarEndpoint(std::size_t base,const float punto[3])` | Copia los tres componentes de un punto XYZ en los floats de los vértices a partir de `base`. |

### [`Rendering/Lineas/LineRenderer.h`](../../FunshiEngineGL/src/Rendering/Lineas/LineRenderer.h)

#### `class LineRenderer`

Renderer de líneas del motor con el pipeline moderno (VBO/VAO y el shader `linea`): sube las matrices de la pasada, el viewport, el ancho en píxeles y el horizonte de desvanecimiento, y dibuja batches con blending. Los consumidores poseen su propio `LineBuilder` y `LineBatch`; se accede a la instancia activa con `lineRenderer()`.

| Función | Descripción |
|---|---|
| `LineRenderer()` | Constructor por defecto. |
| `~LineRenderer()` | Destructor por defecto. |
| `bool available() const` | Indica si el shader de líneas está cargado y el renderer puede dibujar. |
| `void setGestorShaders(Rendering::GestorShaders * gestorShaders)` | Asigna el gestor de shaders del motor del que se obtiene el programa de líneas; sin gestor el renderer no dibuja. |
| `void setVista(const float view[16],const float projection[16])` | Guarda las matrices de vista y proyección de la pasada y calcula la posición de la cámara a partir de la inversa de la vista; si alguna es nula marca la vista como no válida y no se dibuja. |
| `void setViewport(int width,int height)` | Guarda el tamaño en píxeles del framebuffer de destino, usado para convertir el ancho de línea a NDC; los valores no positivos se guardan como 0. |
| `void setHorizonteVisual(float inicio,float fin)` | Fija las distancias de inicio y fin del desvanecimiento por distancia; si los valores no son finitos o `fin` no es positivo usa 0 y 150, y en otro caso recorta `inicio` a [0, `fin`]. |
| `void dibujar(const LineBatch & batch,const float model[16],float anchoPx)` | Dibuja un batch ya subido con el ancho `anchoPx`, usando `model` como matriz del objeto o la identidad si es nula, con blending activado durante el dibujo. No hace nada si el batch está vacío o `preparar` falla. |
| `void dibujar(LineBuilder & builder,LineBatch & batch,const float model[16],float anchoPx)` | Inicializa el renderer, sube el builder al batch reutilizando su recurso y lo dibuja con `model` y `anchoPx`; no hace nada si el builder está vacío o la inicialización falla. |
| `void reset()` | Libera el shader de líneas, por ejemplo al reiniciar el contexto gráfico. |
| `bool inicializar()` | Obtiene el shader `linea` del gestor de shaders la primera vez, tras inicializar el backend. No lanza excepciones: si falla registra el error en diagnósticos y devuelve `false`; devuelve `true` si el shader está disponible. |
| `bool preparar(const float model[16],float anchoPx)` | Activa el shader y sube los uniforms comunes (matrices, viewport, ancho, plano cercano, posición de cámara y horizonte). Devuelve `false` si no hay shader, la vista no es válida o el viewport no tiene tamaño. |

#### Funciones libres e internas

| Función | Descripción |
|---|---|
| `LineRenderer & lineRenderer()` | Devuelve el `LineRenderer` activo del motor, una instancia estática única que usan, por ejemplo, los componentes de colisión para dibujar sus gizmos desde la GUI. |

## Rendering/LuzHorneada

Preparación de mallas para iluminación horneada. Genera con xatlas un segundo juego de coordenadas UV sin solapamientos para lightmaps, calcula una firma de la malla de origen y guarda o carga el resultado en un archivo binario de caché validado por esa firma.

### [`Rendering/LuzHorneada/UvLightmap.h`](../../FunshiEngineGL/src/Rendering/LuzHorneada/UvLightmap.h)

#### `struct Rendering::OpcionesUv2`

Opciones de generación del segundo juego de coordenadas UV para lightmaps: densidad de texels por unidad de mundo (`texelesPorUnidad`, 16 por defecto) y texels de separación entre islas (`relleno`, 2 por defecto).

#### `struct Rendering::ResultadoUv2`

Resultado de generar o cargar las UV2 de una malla: indicador `ok`, la malla reconstruida con `uvs2` normalizadas en [0, 1], el tamaño sugerido del lightmap (`ancho`, `alto`) y la `firma` de la malla de origen.

#### Funciones libres e internas

| Función | Descripción |
|---|---|
| `std::uint64_t firmaMalla(const Mesh & malla)` | Calcula una firma FNV-1a de 64 bits de la malla a partir de vértices, normales, UV, índices y rangos de cada submalla. Se usa para validar que un archivo de UV2 en caché corresponde a la malla actual. |
| `ResultadoUv2 generarUv2(const Mesh & malla,const OpcionesUv2 & opciones={})` | Desenvuelve la malla con xatlas y devuelve una copia reindexada con `uvs2` normalizadas, el tamaño del atlas y la firma de origen. Devuelve un resultado con `ok = false` si la malla está vacía, no es triangular, tiene índices fuera de rango, tiene skinning o xatlas falla. |
| `bool guardarUv2(const std::string & ruta,const ResultadoUv2 & r)` | Escribe en `ruta` un archivo binario con cabecera "FUV2", versión, firma, tamaño del atlas, los vectores de la malla y sus submallas. Devuelve `false` si `r.ok` es falso o la escritura falla. |
| `bool cargarUv2(const std::string & ruta,std::uint64_t firmaEsperada,ResultadoUv2 & r)` | Lee un archivo de UV2 guardado con `guardarUv2` y lo deja en `r` solo si la cabecera, la versión y la firma coinciden con `firmaEsperada` y los datos son consistentes; en cualquier otro caso devuelve `false` sin modificar `r`. |

### [`Rendering/LuzHorneada/UvLightmap.cpp`](../../FunshiEngineGL/src/Rendering/LuzHorneada/UvLightmap.cpp)

#### Funciones libres e internas

| Función | Descripción |
|---|---|
| `void mezclar(std::uint64_t & h,const void * datos,std::size_t bytes)` | Aplica el hash FNV-1a de 64 bits sobre `bytes` bytes de `datos`, actualizando el acumulador `h`. |
| `template<class T> void mezclarVector(std::uint64_t & h,const std::vector<T> & v)` | Mezcla en el hash `h` el tamaño del vector y, si no está vacío, el contenido binario de sus elementos. |
| `template<class T> void escribirVector(std::ofstream & out,const std::vector<T> & v)` | Escribe en el flujo binario el tamaño del vector como entero de 64 bits seguido del contenido crudo de sus elementos. |
| `template<class T> bool leerVector(std::ifstream & in,std::vector<T> & v)` | Lee del flujo binario un tamaño de 64 bits y esa cantidad de elementos en `v`. Devuelve `false` si la lectura falla o si el tamaño supera 2^28 elementos. |

## Rendering/Mallas

Dibujo de mallas 3D sobre el backend de render. `MeshRenderer` sube las mallas a la GPU (`MeshGPU`), aplica materiales, texturas, luces, niebla y sombras, y dibuja con instanciado, niveles de detalle y recorte por clusters; además incluye la caché de shaders personalizados por material, la generación de niveles de detalle y clusters con meshoptimizer, y los impostores horneados en atlas que reemplazan mallas lejanas.

### [`Rendering/Mallas/CacheShadersMaterial.h`](../../FunshiEngineGL/src/Rendering/Mallas/CacheShadersMaterial.h)

#### `class Rendering::CacheShadersMaterial`

Caché de programas GLSL personalizados por material, indexada por el par de rutas de vértices y fragmentos. Lee las fuentes del proyecto, las registra y compila en `GestorShaders`, revisa cambios en disco como máximo cada 500 ms para recompilar en caliente y recuerda los errores para no reintentar cada frame; ante cualquier fallo devuelve `nullptr` para que se use el shader estándar.

| Función | Descripción |
|---|---|
| `void setGestorShaders(GestorShaders * gestor)` | Asigna el gestor de shaders; si cambia, vacía las entradas de la caché. |
| `std::shared_ptr<ShaderProgram> obtener(const std::string & rutaVertex,const std::string & rutaFragment)` | Devuelve el programa para el par de rutas, compilándolo la primera vez (la ruta vacía usa el shader por defecto correspondiente) y recompilándolo si los archivos cambiaron en disco. Devuelve `nullptr` si no hay gestor, ambas rutas están vacías o la compilación falló. |
| `std::string ultimoError(const std::string & rutaVertex,const std::string & rutaFragment) const` | Devuelve el último mensaje de error del par de rutas, o una cadena vacía si compiló o nunca se intentó. |
| `void limpiar()` | Elimina del gestor de shaders los programas registrados por la caché y vacía las entradas. |
| `static std::string claveDe(const std::string & rutaVertex,const std::string & rutaFragment)` | Devuelve la clave de caché formada por las dos rutas separadas por un salto de línea. |
| `bool archivoCambio(const std::string & ruta,bool & existia,std::filesystem::file_time_type & mtime) const` | Comprueba si el archivo de `ruta` apareció, desapareció o cambió de fecha de modificación respecto a `existia` y `mtime`, actualizándolos. Devuelve `true` si hubo cambio; `false` con ruta vacía. |
| `void compilar(const std::string & rutaVertex,const std::string & rutaFragment,Entrada & entrada)` | Lee las fuentes indicadas (o las por defecto si la ruta está vacía), reemplaza el programa en el gestor y lo obtiene compilado. Si no hay gestor, falla la lectura o la compilación lanza una excepción, marca la entrada como fallida con el mensaje y lo informa en diagnósticos y `std::cerr`. |

#### `struct Rendering::CacheShadersMaterial::Entrada`

Entrada de la caché: nombre del programa registrado, fecha de modificación y existencia de cada archivo, si falló, el mensaje de error y el programa compilado.

### [`Rendering/Mallas/CacheShadersMaterial.cpp`](../../FunshiEngineGL/src/Rendering/Mallas/CacheShadersMaterial.cpp)

#### Funciones libres e internas

| Función | Descripción |
|---|---|
| `std::uint64_t hashFnv1a(const std::string & texto)` | Devuelve el hash FNV-1a de 64 bits del texto. |
| `bool leerArchivoTexto(const std::string & ruta,std::string & salida)` | Lee en binario el archivo de `ruta` en `salida`. Devuelve `false` si no se puede abrir o está vacío. |

### [`Rendering/Mallas/Clusteres.h`](../../FunshiEngineGL/src/Rendering/Mallas/Clusteres.h)

#### `struct Rendering::Cluster`

Fragmento de una malla grande, de hasta 124 triángulos con índices contiguos en el EBO, con su esfera envolvente y un cono de normales (eje y corte) en espacio del modelo para descartarlo por frustum o por estar de espaldas; un corte de 1 indica que el cono no permite descarte.

#### `struct Rendering::ClusteresMalla`

Clusters de una malla agrupados por región, en el orden de `Mesh::subMallas`, junto con los índices reordenados según los clusters que reemplazan a los de la malla en el EBO.

| Función | Descripción |
|---|---|
| `bool vacio() const` | Devuelve `true` si ninguna región tiene clusters. |

#### Funciones libres e internas

| Función | Descripción |
|---|---|
| `ClusteresMalla armarClusteres(const Mesh & malla,std::size_t minimoTriangulos=kTriangulosMinimosClusteres)` | Divide cada región de la malla en clusters con meshoptimizer (64 vértices y 124 triángulos, o 32 y 32 en regiones medianas cuando se baja `minimoTriangulos`) y calcula sus límites. Devuelve un resultado vacío si la malla tiene huesos, menos triángulos que el mínimo o índices fuera de rango; una región demasiado chica o incompleta se deja sin clusters. |
| `std::vector<RangoIndices> juntarRangos(const std::vector<Cluster> & clusteres,const std::vector<bool> & visibles)` | Agrupa en rangos de índices los clusters marcados como visibles, fusionando los que quedan contiguos en el EBO. |
| `std::vector<RangoIndices> juntarRangosAcotados(const std::vector<Cluster> & clusteres,const std::vector<bool> & visibles,std::size_t maxRangos=kMaxRangosClusteres)` | Igual que `juntarRangos`, pero mientras haya más de `maxRangos` rangos fusiona los dos vecinos con la menor separación, incluyendo los índices intermedios. |
| `bool clusterVisibleEnFrustumConMargen(const float planos[6][4],const float centro[3],float radio,const float camara[3],float margenFrustum,float radioCercano,bool * enZonaCercanaOut=nullptr)` | Devuelve `true` si la esfera del cluster está a menos de `radioCercano` de la cámara o no queda fuera de ningún plano del frustum, ampliando el radio con un margen proporcional al tamaño y a la distancia. Indica en `enZonaCercanaOut` si cayó en la zona cercana. |
| `bool clusterDeEspaldas(const float centro[3],float radio,const float eje[3],float corte,const float camara[3])` | Devuelve `true` si, con proyección en perspectiva, el cluster mira en dirección opuesta a la cámara según su cono de normales; nunca descarta si el corte es mayor o igual a 1. |
| `bool clusterDeEspaldasOrto(const float eje[3],float corte,const float direccionVista[3])` | Devuelve `true` si, con proyección ortográfica, el cono de normales del cluster apunta en el sentido de la vista; nunca descarta si el corte es mayor o igual a 1. |

### [`Rendering/Mallas/DibujoModelo.h`](../../FunshiEngineGL/src/Rendering/Mallas/DibujoModelo.h)

#### `struct DibujoModelo`

Resultado de resolver el dibujo de un objeto con `Model`: la malla a dibujar (prestada, la retiene el `AssetManager` o el componente), la matriz de mundo derivada del `Transform` global y si el resultado es válido.

#### Funciones libres e internas

| Función | Descripción |
|---|---|
| `DibujoModelo resolverDibujoModelo(GameObject * objeto,AssetManager & assets)` | Obtiene la malla del componente `Model` del objeto o, si no está cargada, la pide al `AssetManager` por su ruta, y calcula la matriz de mundo con el `Transform` global. Devuelve `valido = false` si falta el modelo, el transform o la malla; los errores de carga se registran en diagnósticos y `std::cerr`. |

### [`Rendering/Mallas/Impostor.h`](../../FunshiEngineGL/src/Rendering/Mallas/Impostor.h)

#### `struct Rendering::AtlasImpostor`

Distribución de las vistas ortográficas de un impostor en una textura atlas: cantidad de vistas, columnas, filas, tamaño de celda, dimensiones totales y medio texel de margen UV para evitar sangrado entre celdas.

#### `struct Rendering::EncuadreImpostor`

Encuadre ortográfico de una malla en su espacio local: si es válido, el centro, el semiancho horizontal (radio en XZ), el semialto y la profundidad de la cámara de horneado.

#### `struct Rendering::CamaraHorneadoImpostor`

Cámara ortográfica de horneado de una vista azimutal alrededor del eje Y: matrices de vista y proyección, dirección hacia la cámara y ángulo en radianes.

#### `struct Rendering::ClaveImpostor`

Clave de caché de un impostor horneado: identificador de malla, cantidades de vértices e índices, firma de materiales, resolución y cantidad de vistas.

| Función | Descripción |
|---|---|
| `bool operator ==(const ClaveImpostor & o) const` | Devuelve `true` si todos los campos de ambas claves coinciden. |

#### `struct Rendering::HashClaveImpostor`

Funtor de hash de `ClaveImpostor` para contenedores no ordenados.

| Función | Descripción |
|---|---|
| `std::size_t operator ()(const ClaveImpostor & k) const` | Combina todos los campos de la clave con FNV-1a y devuelve el hash. |

#### `struct Rendering::MatrizBillboardImpostor`

Matriz empaquetada de una instancia de cartel impostor, compatible con los atributos de instancia 7 a 10: columnas derecha y arriba escaladas al tamaño en mundo (con el índice de vista en la primera), frente unitario y centro en mundo. Incluye además el índice de vista, el centro y el radio en mundo.

#### `enum Rendering::ModoImpostorRegla`

Modo de impostor que evalúa `debeUsarImpostor`: `Automatico`, `Siempre` o `Nunca`.

#### `struct Rendering::ContextoDecisionImpostor`

Datos con los que se decide si un objeto se dibuja como impostor: interruptor global, umbral de fracción de pantalla, modo del objeto, si tiene huesos, si es transparente, si está fuera de la capa de mundo, si está seleccionado, cantidad de triángulos y fracción de pantalla que ocupa.

#### Funciones libres e internas

| Función | Descripción |
|---|---|
| `AtlasImpostor calcularAtlasImpostor(int resolucionCelda,int vistas)` | Normaliza la resolución de celda (potencia de dos entre 64 y 512) y la cantidad de vistas (1, 4, 8 o 16) y devuelve el atlas con su grilla (1x1, 2x2, 4x2 o 4x4), dimensiones y margen UV. |
| `void rectanguloCeldaImpostor(const AtlasImpostor & atlas,int indiceVista,int & x,int & y,int & ancho,int & alto)` | Escribe en `x`, `y`, `ancho` y `alto` el rectángulo en píxeles de la celda de la vista `indiceVista`, tomada módulo la cantidad de vistas. |
| `EncuadreImpostor calcularEncuadreImpostor(const glm::vec3 & minLocal,const glm::vec3 & maxLocal)` | Calcula el encuadre a partir de la caja local con un margen del 4 %. Devuelve un encuadre inválido si los límites no son finitos, están invertidos o la caja es degenerada. |
| `EncuadreImpostor calcularEncuadreImpostor(const Mesh & malla)` | Calcula el encuadre a partir de la caja delimitadora local de la malla; devuelve uno inválido si la malla está vacía o no tiene límites. |
| `CamaraHorneadoImpostor calcularCamaraHorneado(const EncuadreImpostor & encuadre,int indiceVista,int totalVistas)` | Construye la cámara ortográfica de la vista `indiceVista` de `totalVistas`, ubicada alrededor del centro en el ángulo azimutal correspondiente y mirando hacia él, con una proyección que cubre el encuadre. |
| `int elegirVistaImpostor(const glm::vec3 & direccionHaciaCamaraMundo,const glm::vec3 & ejeXMundo,const glm::vec3 & ejeZMundo,int totalVistas)` | Proyecta la dirección hacia la cámara sobre los ejes X y Z del objeto y devuelve el índice de la vista azimutal más cercana; devuelve 0 con una sola vista o si la dirección es degenerada. |
| `MatrizBillboardImpostor calcularBillboardImpostor(const EncuadreImpostor & encuadre,const float modeloMundo[16],const glm::vec3 & camaraMundo,int totalVistas)` | Construye la matriz de un cartel cilíndrico alrededor del eje Y del objeto orientado hacia la cámara, escalado según la matriz de mundo, y selecciona la vista del atlas correspondiente. Usa ejes de respaldo si la cámara mira exactamente desde arriba o abajo. |
| `bool debeUsarImpostor(const ContextoDecisionImpostor & ctx)` | Devuelve `false` si el objeto está fuera del mundo, tiene huesos, es transparente, no tiene triángulos o su modo es `Nunca`, y `true` si es `Siempre`. En modo automático exige el interruptor global, que no esté seleccionado, al menos 64 triángulos y una fracción de pantalla finita menor o igual al umbral. |
| `Mesh construirQuadImpostor()` | Devuelve una malla de quad unitario en [-1, 1] x [-1, 1] sobre Z = 0, con UV de 0 a 1 y normal +Z. |

### [`Rendering/Mallas/Impostor.cpp`](../../FunshiEngineGL/src/Rendering/Mallas/Impostor.cpp)

#### Funciones libres e internas

| Función | Descripción |
|---|---|
| `int normalizarResolucion(int r)` | Acota la resolución a [64, 512] y la redondea hacia abajo a la potencia de dos más cercana. |
| `int normalizarVistas(int v)` | Redondea la cantidad de vistas hacia abajo a 16, 8, 4 o 1. |
| `void mezclarHash(std::size_t & h,std::uint64_t v)` | Mezcla `v` en el hash `h` con un paso FNV-1a (XOR y multiplicación por el primo FNV). |
| `glm::vec3 normalizarSeguroVec(const glm::vec3 & v,const glm::vec3 & respaldo)` | Devuelve `v` normalizado, o `respaldo` si su longitud no es finita o es casi nula. |

### [`Rendering/Mallas/ImpostorRenderer.h`](../../FunshiEngineGL/src/Rendering/Mallas/ImpostorRenderer.h)

#### `class Rendering::ImpostorRenderer`

Servicio GPU de impostores 3D: hornea cada malla con su material en dos `RenderTarget` atlas (albedo con fondo transparente y mapa de normales) usando el propio backend, guarda hasta 64 atlas en caché por `ClaveImpostor` desalojando el menos usado, y dibuja las instancias como carteles de dos triángulos, instanciados cuando hay dos o más copias, con la iluminación, sombras, niebla y fundido de horizonte del `MeshRenderer`.

| Función | Descripción |
|---|---|
| `explicit ImpostorRenderer(Backend::IRenderBackend & backend)` | Crea el servicio sobre el backend indicado, sin shaders, quad ni caché. |
| `~ImpostorRenderer()` | Destructor por defecto: libera la caché de atlas, el quad en GPU y los shaders. |
| `void setGestorShaders(GestorShaders * gestorShaders)` | Asigna el gestor de shaders; si cambia, descarta los shaders obtenidos y el indicador de fallo para volver a obtenerlos. |
| `bool disponible() const` | Devuelve `true` si el backend está disponible, hay gestor de shaders y los shaders de impostor no fallaron. |
| `ResultadoDibujo dibujarLote(const std::vector<InstanciaPendiente> & instancias,const ContextoPasada & ctx,MeshRenderer & meshRenderer,std::vector<std::size_t> * fallidos=nullptr)` | Agrupa las instancias por clave, hornea los atlas que faltan restaurando después el destino y el viewport, y dibuja cada grupo con su atlas, luces y fundido, instanciado o uno por uno. Modifica el estado de profundidad, mezcla, caras y texturas de GL. Agrega a `fallidos` los índices que no pudieron dibujarse. |
| `void limpiarEscena()` | Vacía la caché de atlas horneados. |
| `void destruir()` | Libera la caché, el quad en GPU y los shaders y reinicia el indicador de fallo. |
| `std::size_t cantidadEnCache() const` | Devuelve la cantidad de atlas horneados en caché. |
| `bool asegurarRecursos()` | Obtiene los shaders de horneado de albedo, de normales y de dibujo, y sube a la GPU el quad del impostor si faltan. Si obtener los shaders lanza una excepción, la registra y marca los shaders como fallidos. Devuelve `true` si los shaders y el quad están listos. |
| `EntradaCache * hornear(const ClaveImpostor & clave,const InstanciaPendiente & representante,MeshRenderer & meshRenderer,bool wireframeActivo)` | Crea los dos render targets del atlas y dibuja la malla del representante en cada celda con su cámara ortográfica, primero el albedo y luego las normales, desactivando temporalmente el modo alambre; desaloja la entrada más antigua si la caché está llena y guarda la nueva. Devuelve `nullptr` si la malla no tiene normales, el encuadre o los targets son inválidos o falla un dibujo. |
| `void desalojarMasAntiguo()` | Elimina de la caché la entrada con el último uso más antiguo. |

#### `struct Rendering::ImpostorRenderer::InstanciaPendiente`

Objeto a dibujar como impostor en el lote: el `GameObject`, su malla, la firma de materiales, la matriz de modelo y la distancia lejana de su caja (-1 si se desconoce).

#### `struct Rendering::ImpostorRenderer::ContextoPasada`

Datos de la pasada para dibujar impostores: matrices de vista y proyección, posición de la cámara, render target y viewport a restaurar tras hornear, si se permite instanciar, si el modo alambre está activo, y la resolución y cantidad de vistas del atlas.

#### `struct Rendering::ImpostorRenderer::ResultadoDibujo`

Contadores de un lote de impostores: cuántas instancias se dibujaron y cuántos atlas se hornearon.

#### `struct Rendering::ImpostorRenderer::EntradaCache`

Atlas horneado en caché: encuadre, distribución del atlas, render targets de albedo y normales, propiedades de iluminación del material (ambiente, especular y brillo) y el número de frame de último uso.

### [`Rendering/Mallas/ImpostorRenderer.cpp`](../../FunshiEngineGL/src/Rendering/Mallas/ImpostorRenderer.cpp)

#### `struct Rendering::(anónimo)::PausaPasadaEscena`

Guarda RAII que, si las estadísticas del frame están contando la pasada de escena, la cierra al construirse y la reabre al destruirse, para que el horneado fuera de pantalla de impostores no se cuente como dibujo de la escena.

| Función | Descripción |
|---|---|
| `PausaPasadaEscena()` | Cierra la pasada de escena de las estadísticas globales si estaba abierta y recuerda que debe reabrirla. |
| `~PausaPasadaEscena()` | Reabre la pasada de escena de las estadísticas globales si se cerró al construir el objeto. |

#### `struct Rendering::ImpostorRenderer::dibujarLote::Grupo`

Grupo local de `dibujarLote`: una `ClaveImpostor` y los índices de las instancias que la comparten, en orden estable.

### [`Rendering/Mallas/MeshGPU.h`](../../FunshiEngineGL/src/Rendering/Mallas/MeshGPU.h)

#### `class MeshGPU`

Representación en GPU de una malla, independiente de la API gráfica: posee con RAII un handle opaco del `IRenderBackend` con los buffers de posición, normal, UV, tangente, bitangente y huesos, la cantidad de índices subidos y cuántos pertenecen a la malla original (los demás son de niveles de detalle). `MeshRenderer` la guarda en caché por malla.

| Función | Descripción |
|---|---|
| `void destroy()` | Destruye en el backend el recurso de malla si existe y pone a cero los contadores de índices. |
| `explicit MeshGPU(Rendering::Backend::IRenderBackend & backend)` | Crea el objeto asociado al backend indicado, sin recursos en GPU. |
| `~MeshGPU()` | Destruye el recurso de malla en el backend. |
| `MeshGPU(const MeshGPU &) = delete` | Constructor de copia eliminado: `MeshGPU` no se puede copiar. |
| `MeshGPU & operator =(const MeshGPU &) = delete` | Operador de asignación por copia eliminado: `MeshGPU` no se puede copiar. |
| `MeshGPU(MeshGPU && other)` | Constructor de movimiento: toma el backend, el handle y los contadores de `other` y lo deja sin recurso. |
| `MeshGPU & operator =(MeshGPU && other)` | Asignación por movimiento: destruye el recurso propio, toma el de `other` y lo deja sin recurso. |
| `void upload(const float * vertices,std::size_t vertexCount,const float * normals,std::size_t normalCount,const float * uvs,std::size_t uvCount,const float * tangents,std::size_t tangentCount,const float * bitangents,std::size_t bitangentCount,const unsigned int * indices,std::size_t indexCount,const float * boneIds=nullptr,std::size_t boneIdCount=0,const float * boneWeights=nullptr,std::size_t boneWeightCount=0)` | Destruye el recurso anterior y crea en el backend los buffers con los datos de vértices, normales, UV, tangentes, bitangentes, índices e identificadores y pesos de huesos. No hace nada si no hay índices o vértices. Todos los índices quedan como base hasta llamar a `fijarIndicesBase`. |
| `bool isUploaded() const` | Devuelve `true` si hay un recurso de malla creado en el backend. |
| `void fijarIndicesBase(std::size_t cantidad)` | Indica cuántos de los índices subidos pertenecen a la malla original, acotado al total; el resto corresponde a niveles de detalle. |
| `unsigned int getIndexCount() const` | Devuelve la cantidad total de índices subidos. |
| `void draw() const` | Dibuja los índices de la malla original; no hace nada si no hay recurso o índices. |
| `void draw(unsigned int firstIndex,unsigned int indexCount) const` | Dibuja el rango de índices indicado; lo ignora si está vacío o excede los índices subidos. |
| `void drawRangos(const unsigned int * inicios,const unsigned int * cantidades,unsigned int rangos) const` | Dibuja varios rangos de índices en una llamada del backend; si alguno excede los índices subidos no dibuja nada. |
| `void drawInstanciado(const float * modelos,unsigned int cantidad) const` | Dibuja la malla original una vez por cada matriz de mundo de `modelos` (16 `float` cada una) en una sola llamada instanciada. |
| `void drawInstanciado(const float * modelos,unsigned int cantidad,unsigned int firstIndex,unsigned int indexCount) const` | Dibuja de forma instanciada el rango de índices indicado para cada matriz de `modelos`; lo ignora si el rango está vacío o excede los índices subidos. |

### [`Rendering/Mallas/MeshRenderer.h`](../../FunshiEngineGL/src/Rendering/Mallas/MeshRenderer.h)

#### `class MeshRenderer`

Renderer de mallas sobre el backend gráfico con shaders: guarda en caché por identidad de malla la `MeshGPU` (con niveles de detalle y clusters según la configuración de rendimiento) y por imagen las texturas en GPU, resuelve el material de cada región, sube luces, niebla, horizonte y mapas de sombra, y dibuja mallas normales, instanciadas, de vista previa de material, de profundidad para sombras, siluetas y horneado de impostores. Usa la caché de shaders personalizados por material.

| Función | Descripción |
|---|---|
| `MeshRenderer()` | Constructor por defecto: sin backend, gestor de shaders, texturas ni resolvedor, con ambiente 0.15, horizonte de 40 a 150 y niebla desactivada. |
| `~MeshRenderer()` | Destructor por defecto: libera las mallas y texturas en GPU, los programas y las cachés. |
| `bool available() const` | Devuelve `true` si el programa estándar de mallas está disponible. |
| `void setBackend(Rendering::Backend::IRenderBackend & backend)` | Asigna el backend con el que se crean y destruyen los recursos en GPU; sin backend no se dibuja. |
| `void setGestorShaders(Rendering::GestorShaders * gestorShaders)` | Asigna el gestor de shaders del motor y lo propaga a la caché de shaders de material. |
| `void avanzarTiempo(float deltaTime)` | Suma `deltaTime` al reloj acumulado que se sube como `uTime`, si es positivo y finito. |
| `float tiempoAcumulado() const` | Devuelve el tiempo acumulado del renderer en segundos. |
| `void setTextureManager(TextureManager * textureManager)` | Asigna el gestor de imágenes compartidas; sin él, los materiales se dibujan sin texturas. Renueva la generación de texturas de la caché por material. |
| `void setResolvedorMateriales(IResolutorMateriales * resolvedor)` | Asigna el resolvedor que decide el material de cada región; sin él, las regiones se dibujan sin material. |
| `void setLuces(const LightData * luces,int lucesCount,const float * globalAmbient)` | Guarda las luces de la pasada y el ambiente global (0.15 si es `nullptr`), suma al ambiente total el ambiente de cada luz y, si el programa existe, sube las luces. |
| `void setHorizonteVisual(float inicio,float fin)` | Asigna las distancias de inicio y fin del fundido de horizonte, más allá del cual se descartan los píxeles. |
| `float horizonteInicio() const` | Devuelve la distancia de inicio del fundido de horizonte. |
| `float horizonteFin() const` | Devuelve la distancia de fin del fundido de horizonte. |
| `void setNiebla(bool activa,const float color[3],float inicio,float fin)` | Configura la niebla: activación, color (si no es `nullptr`) y distancias de inicio y fin. |
| `void fijarVistaClusteres(const Rendering::VistaClusteres * vista)` | Asigna la vista de cámara de la pasada principal para recortar mallas grandes por clusters, o `nullptr` fuera de ella; la vista debe seguir viva mientras esté asignada. |
| `bool intentarRenderMesh(GameObject * contexto,const Mesh * mesh,const float modelo[16],const float view[16],const float projection[16],float deltaTime,float distanciaLejana=-1.0f,int nivelDetalle=0,const IMaterial * const * materiales=nullptr)` | Dibuja la malla del objeto con la matriz de mundo dada y el material de cada región resuelto con el objeto como contexto, usando el nivel de detalle indicado. `deltaTime` no se usa. Devuelve `false` si `contexto` es nulo o la malla no se puede dibujar. Con `materiales` usa el material de cada región ya resuelto con `resolverMateriales`. |
| `void resolverMateriales(GameObject * contexto,const Mesh * mesh,std::vector<const IMaterial * > & salida) const` | Agrega a `salida` el material de cada región resuelto con el objeto como contexto: uno por submalla, o uno solo si la malla no tiene regiones. La pasada de objetos lo llama una vez por objeto y pasa la lista a `materialPrincipal`, `esTransparente`, `firmaMateriales` y al dibujo; los punteros valen dentro de la pasada. |
| `const IMaterial * materialPrincipal(GameObject * contexto,const Mesh * mesh,const IMaterial * const * materiales=nullptr) const` | Devuelve el material de la primera región de la malla, o el de la malla entera si no tiene regiones. Con `materiales` usa el material de cada región ya resuelto con `resolverMateriales`. |
| `bool esTransparente(GameObject * contexto,const Mesh * mesh,const IMaterial * const * materiales=nullptr) const` | Devuelve `true` si alguna región no vacía de la malla se dibuja con transparencia, por modo `Transparente` o por alfa difuso menor que 1 sin modo de recorte. Con `materiales` usa el material de cada región ya resuelto con `resolverMateriales`. |
| `bool puedeInstanciar(const Mesh * mesh) const` | Devuelve `true` si el backend soporta instanciado y la malla existe, no tiene huesos y no es dinámica. |
| `bool renderMeshInstanciada(GameObject * contexto,const Mesh * mesh,const float * modelos,unsigned int cantidad,const float view[16],const float projection[16],float distanciaLejana,int nivelDetalle=0,const IMaterial * const * materiales=nullptr)` | Dibuja la malla una vez por cada una de las `cantidad` matrices de `modelos` con una llamada por región, usando los materiales del objeto `contexto`. Devuelve `false` si no se puede instanciar o no hay matrices. Con `materiales` usa el material de cada región ya resuelto con `resolverMateriales`. |
| `std::size_t firmaMateriales(GameObject * contexto,const Mesh * mesh,const IMaterial * const * materiales=nullptr) const` | Devuelve un hash de los valores con que se dibuja cada región no vacía (material, color del objeto o valores por defecto) y de la prioridad de render del modelo; objetos con la misma firma pueden dibujarse juntos. Con `materiales` usa el material de cada región ya resuelto con `resolverMateriales`. |
| `std::size_t firmaMaterialRegion(GameObject * contexto,const std::string & nombreRegion) const` | Devuelve el hash de los valores de dibujo de una sola región y de la prioridad de render del modelo. |
| `std::size_t firmaMaterialResuelto(GameObject * contexto,const IMaterial * material) const` | Devuelve la misma firma que `firmaMaterialRegion` para una región cuyo material ya está resuelto. |
| `bool renderMeshConMaterial(const Mesh * mesh,const IMaterial * material,const float modelo[16],const float view[16],const float projection[16])` | Dibuja toda la malla con un único material dado, sin objeto de contexto ni regiones; se usa en la vista previa de materiales. |
| `bool intentarRenderSombra(const Mesh * mesh,const float modelo[16],const ParametrosProfundidad & pase,int nivelDetalle=0)` | Dibuja la malla en el pase de profundidad con el programa de sombras direccional o de cubemap, con huesos si los hay y con el nivel de detalle indicado cuando no tiene huesos, uniendo rangos contiguos. Desactiva la mezcla. Devuelve `false` si no hay programa, la matriz no es finita o la malla no es dibujable. |
| `bool intentarRenderSombraInstanciada(const Mesh * mesh,const float * modelos,unsigned int cantidad,const ParametrosProfundidad & pase,int nivelDetalle=0)` | Dibuja de forma instanciada varias copias sin huesos de la malla en el pase de profundidad, pasando la matriz de la luz y usando el nivel de detalle indicado. Devuelve `false` si no se puede instanciar, no hay programa o la malla no es dibujable. |
| `bool intentarRenderSilueta(const Mesh * mesh,const float modelo[16],const glm::mat4 & vistaProyeccion,ShaderProgram & programa,const glm::mat4 * huesos,int cantidadHuesos)` | Dibuja la malla completa con el programa de silueta dado, subiendo la matriz vista-proyección por modelo y los huesos si corresponde. Devuelve `false` si la malla no es dibujable o la matriz no es finita. |
| `bool intentarRenderHornearImpostor(GameObject * contexto,const Mesh * mesh,const float view[16],const float projection[16],ShaderProgram & programa,bool incluirEmision,bool incluirNormalMap)` | Dibuja la malla con un programa de horneado de impostor y las matrices dadas, configurando por región la transformación UV, la textura difusa y, según los indicadores, color, emisión y mapa de normales, además del descarte de caras. Devuelve `false` si la malla no tiene normales o no es dibujable. |
| `void propiedadesIluminacionImpostor(GameObject * contexto,const Mesh * mesh,float ambientOut[3],float specularOut[3],float & shininessOut) const` | Escribe el ambiente (duplicado y acotado a [0, 1]), el especular y el brillo (acotado a [0, 128]) del material principal para iluminar el impostor; con solo `Color` usa ambiente 0.4 sin especular, y sin nada los valores por defecto de `Material`. |
| `bool lucesPorDibujo() const` | Devuelve `true` si la escena tiene más luces que `LightSystem::kMaxLights`, de modo que cada dibujo sube su propia selección. |
| `void aplicarLucesPara(ShaderProgram & programa,const float centro[3],float radio,LucesSubidas & subidas) const` | Con selección por dibujo, elige las luces que más alcanzan a la esfera dada y las sube al programa solo si difieren de las registradas en `subidas`. Sin selección por dibujo no hace nada. |
| `void setSombras(const Rendering::ProyectorSombra * proyectores,int cantidad)` | Guarda los proyectores de sombra de la pasada, omitiendo los que no tienen textura válida, y los sube al programa si existe. |
| `void aplicarEntorno(ShaderProgram & programa)` | Activa el programa y le sube las luces, los samplers y uniforms de sombras y la niebla, y enlaza las texturas de los mapas de sombra; lo deja en uso. |
| `void clearCache()` | Libera todas las mallas y texturas en GPU, los niveles de detalle, clusters, cajas locales y registros de fallos, y limpia la caché de shaders de material. También olvida las texturas por material y renueva la generación de texturas. |
| `void limpiarMallas()` | Libera las mallas en GPU con sus niveles de detalle, clusters y cajas locales, conservando las texturas en GPU. También olvida las texturas por material. |
| `void descartarMallaGpu(std::uint64_t idInstancia)` | Libera la malla en GPU y los datos asociados de la malla con identificador `idInstancia`. |
| `void purgarTexturasExpiradas()` | Elimina las texturas en GPU cuya imagen fue liberada, olvida las rutas que fallaron y sincroniza la versión del gestor de texturas. Renueva la generación de texturas, así que las texturas por material se vuelven a resolver. |
| `bool inicializar()` | Obtiene del gestor el programa `malla` y, opcionalmente, los de profundidad, y configura samplers, luces y sombras. Si el programa principal falla registra el error y no vuelve a intentarlo. Devuelve `true` si el programa está disponible. |
| `bool renderMesh(GameObject * contexto,const Mesh * mesh,const float modelo[16],const float view[16],const float projection[16],const ProveedorMaterial & proveedor,float distanciaLejana=-1.0f,const float * modelosInstancias=nullptr,unsigned int cantidadInstancias=0,int nivelDetalle=0,const IMaterial * const * materialesRegion=nullptr)` | Dibuja la malla región por región con el material del proveedor: elige el programa estándar o el personalizado, sube matrices, cámara, tiempo, huesos y luces, y configura mezcla, profundidad, caras y desplazamiento de polígonos; usa nivel de detalle, instanciado o recorte por clusters según el caso. Restaura el estado de GL al terminar. Devuelve `false` si la malla no tiene normales o no puede subirse. Con `materialesRegion` toma el material de cada región de esa lista en lugar del proveedor. |
| `const IMaterial * materialDeRegion(GameObject * contexto,const std::string & nombreRegion) const` | Devuelve el material de la región resuelto por el resolvedor con el objeto como contexto, o `nullptr` si no hay resolvedor. |
| `void configurarSamplers(ShaderProgram * programa=nullptr)` | Activa el programa indicado (o el estándar) y asigna las unidades de textura de los samplers difuso, especular, de emisión, de normales y de los mapas de sombra. |
| `void aplicarLuces()` | Activa el programa estándar, le sube las luces y marca que debe volver a subirse la selección por dibujo. |
| `void subirLuces(ShaderProgram & programa) const` | Sube el ambiente total y, si todas las luces caben, las sube a sus posiciones; con selección por dibujo fija la cantidad de luces en 0. |
| `void subirSlotsLuces(ShaderProgram & programa,const int * indices,int cantidad) const` | Sube al programa las luces de los índices dados (tipo, posición, dirección, difuso, especular, atenuación y coseno del cono, sin ambiente) en las primeras posiciones, y asigna a cada mapa de sombra la posición de su luz o -1. Usa las tablas de locations por slot del programa, sin armar los nombres en cada subida. |
| `bool esferaDibujo(const Mesh * mesh,const float * modelos,unsigned int cantidad,float centro[3],float & radio)` | Calcula la esfera en mundo que envuelve todas las copias de la malla según sus matrices, usando la caja local en caché ampliada un 25 % si la malla tiene huesos. Devuelve `false` si faltan datos o la malla no tiene límites. |
| `void aplicarMaterial(GameObject * objeto,const IMaterial * material,ShaderProgram * programa=nullptr)` | Sube los uniforms del material: colores, brillo, transformación UV, uso de alfa de textura y umbral de recorte. Sin material usa el `Color` del objeto con ambiente tenue y sin especular, o los valores por defecto de `Material`. |
| `void aplicarSombras()` | Sube al programa estándar los uniforms de los mapas de sombra y marca que debe volver a subirse la selección de luces. |
| `void enlazarTexturasSombra()` | Enlaza las texturas de los mapas de sombra en sus unidades reservadas, si hay programa y backend. |
| `const MeshGPU * obtenerGpu(const Mesh * mesh)` | Devuelve la `MeshGPU` en caché de la malla o la crea: arma clusters y niveles de detalle según la configuración (salvo en mallas dinámicas), convierte los identificadores de huesos y sube todos los buffers. La vuelve a subir si cambió la revisión, se activaron los niveles o cambió el umbral de clusters. Devuelve `nullptr` sin malla o sin backend. |
| `const std::vector<Rendering::Cluster> * clusteresDeRegion(const Mesh * mesh,std::size_t region) const` | Devuelve los clusters de la región si hay vista de clusters asignada, el recorte está activo en la configuración y la malla los tiene; si no, `nullptr`. |
| `void dibujarRecortado(const MeshGPU & gpu,const std::vector<Rendering::Cluster> & clusteres,const GameObject * contexto,const float modelo[16],const IMaterial * material,unsigned int inicio,unsigned int cantidad)` | Determina qué clusters de la región son visibles por frustum con margen, cono de normales (con escala uniforme y caras traseras descartadas) y oclusión Hi-Z fuera de la zona cercana, registra las estadísticas y dibuja solo sus rangos. Dibuja la región entera si todos son visibles o los rangos cubren el 95 %. |
| `void aplicarTexturas(const IMaterial * material,const Mesh * mesh,ShaderProgram * programa=nullptr)` | Sube una sola vez por dibujo el uso de cada uno de los cuatro slots de textura, con su valor final: si hay gestor y material y la malla tiene UV, enlaza las texturas difusa, especular y de emisión, y el mapa de normales si la malla tiene tangentes, activando cada uso según el resultado; si no, los deja desactivados. Si el material lleva revisión, guarda por material la textura en GPU de cada slot resuelta la primera vez y la reutiliza mientras no cambien la revisión ni la generación de texturas; antes purga si cambió la versión del gestor. |
| `bool enlazarSlotTextura(const std::string & path,int unit,const char * samplerUniform,ShaderProgram * programa=nullptr)` | Obtiene la imagen de `path` del gestor, la sube a la GPU si no está en caché, la enlaza en `unit` y asigna el sampler. Si la carga lanza una excepción, registra la ruta como fallida para no reintentarla. Devuelve `true` si quedó enlazada. La textura sale de `texturaGpu`. |
| `TextureGL * texturaGpu(const std::string & path)` | Devuelve la textura en GPU de la imagen de `path`, subiéndola la primera vez y purgando antes si cambió la versión del gestor; si la carga lanza una excepción registra la ruta como fallida para no reintentarla. Devuelve `nullptr` si la ruta está vacía, no hay gestor o backend, o la carga falla. |

#### `struct MeshRenderer::TexturasMaterial`

Texturas en GPU de los cuatro slots de un material (difusa, especular, emisión y normal), resueltas la primera vez que se dibujan, con la revisión del material y la generación de texturas con que valen. La clave del mapa es la dirección del material y solo se compara: un material nuevo en la misma dirección tiene otra revisión.

#### `struct MeshRenderer::ParametrosProfundidad`

Parámetros del pase de profundidad de un mapa de sombras: matriz de la luz o de la cara del cubemap, si es cubemap, posición y alcance de la luz, y matrices de huesos opcionales.

#### `struct MeshRenderer::LucesSubidas`

Registro de qué luces se subieron a un programa cuando la escena tiene más luces que el máximo por dibujo: índices y cantidad, con -1 para indicar que no se subió ninguna.

#### `struct MeshRenderer::TexturaCache`

Textura en GPU en caché junto con una referencia débil a la imagen de origen, que permite detectar cuándo expiró.

#### `struct MeshRenderer::CajaLocal`

Caja delimitadora local de una malla en caché, con la cantidad de vértices y la revisión de geometría con que se calculó; se usa para seleccionar luces por dibujo.

### [`Rendering/Mallas/MeshRendererDibujo.cpp`](../../FunshiEngineGL/src/Rendering/Mallas/MeshRendererDibujo.cpp)

#### Funciones libres e internas

| Función | Descripción |
|---|---|
| `float alfaDifuso(GameObject * objeto,const IMaterial * material)` | Devuelve el alfa difuso con que se dibuja una región: el del material, o sin material el del `Color` del objeto o el del `Material` por defecto. |
| `bool regionEsTransparente(GameObject * objeto,const IMaterial * material)` | Devuelve `true` si la región se dibuja con mezcla: modo `Transparente`, o alfa difuso menor que 0.999 cuando el material no está en modo de recorte. |
| `bool matrizFinita(const glm::mat3 & m)` | Devuelve `true` si los nueve elementos de la matriz son finitos. |

### [`Rendering/Mallas/NivelesDetalle.h`](../../FunshiEngineGL/src/Rendering/Mallas/NivelesDetalle.h)

#### `struct Rendering::RangoIndices`

Rango de índices del EBO de una malla: inicio y cantidad.

#### `struct Rendering::NivelDetalle`

Nivel de detalle de una malla: un rango de índices por región y la cantidad total de triángulos.

#### `struct Rendering::NivelesDetalle`

Niveles de detalle de una malla: el nivel 0 es la original y los siguientes son cada vez más simples, todos sobre los mismos vértices. Incluye los índices adicionales de los niveles simplificados, que se ubican en el EBO después de los de la malla.

#### Funciones libres e internas

| Función | Descripción |
|---|---|
| `NivelesDetalle generarNivelesDetalle(const Mesh & malla)` | Genera hasta tres niveles simplificados (50 %, 25 % y 12,5 % de los triángulos) por región con `meshopt_simplify` y bordes bloqueados, y se detiene cuando un nivel reduce menos del 10 %. Una malla con huesos, con menos de 512 triángulos o con regiones fuera de rango devuelve solo el nivel 0. |
| `int elegirNivelDetalle(float fraccionPantalla,float sesgo,int cantidadNiveles)` | Elige el nivel de detalle según la fracción de la altura de pantalla que ocupa el objeto dividida por `sesgo` (umbrales 0.25, 0.12 y 0.06) y lo acota a la cantidad de niveles disponibles. |

### [`Rendering/Mallas/NivelesDetalle.cpp`](../../FunshiEngineGL/src/Rendering/Mallas/NivelesDetalle.cpp)

#### `struct Rendering::(anónimo)::ObjetivoNivel`

Meta de un nivel de detalle simplificado: proporción de triángulos a conservar y error relativo permitido.

### [`Rendering/Mallas/VistaClusteres.h`](../../FunshiEngineGL/src/Rendering/Mallas/VistaClusteres.h)

#### `struct Rendering::VistaClusteres`

Datos de la cámara de la pasada principal para recortar mallas grandes por clusters: frustum, posición, tipo de proyección, dirección de vista, si se descartan caras traseras, margen de precarga del frustum, radio cercano, oclusión Hi-Z activa y objeto seleccionado (que no se recorta por oclusión).

## Rendering/Preview

Vistas previas de materiales para el editor. Dibuja una esfera de muestra con el material editado en un render target propio, con cámara y luces fijas independientes de la escena, y expone la textura resultante como descriptor opaco para mostrarla con `ImGui::Image`.

### [`Rendering/Preview/IPreviewMaterial.h`](../../FunshiEngineGL/src/Rendering/Preview/IPreviewMaterial.h)

#### `class IPreviewMaterial`

Interfaz del servicio de vista previa de materiales que usa la GUI sin depender de OpenGL. Gestiona vistas identificadas por una clave: permite consultar disponibilidad y tamaño, obtener el descriptor de textura de una vista, dibujarla con un `IMaterial` y marcarla como sucia. `PreviewMaterial` es la implementación sobre el backend de render.

| Función | Descripción |
|---|---|
| `virtual ~IPreviewMaterial() = default` | Destructor virtual por defecto. |
| `virtual bool disponible() const = 0` | Devuelve `true` si el servicio puede dibujar vistas previas. |
| `virtual int lado() const = 0` | Devuelve el lado en píxeles de la textura cuadrada de cada vista, para que la GUI la dibuje sin deformarla. |
| `virtual const void * descriptorTextura(const std::string & clave) const = 0` | Devuelve el descriptor opaco de la textura de la vista `clave` para pasarlo a `ImGui::Image`, o `nullptr` si esa vista todavía no existe. |
| `virtual bool renderizar(const std::string & clave,const IMaterial & material) = 0` | Dibuja la esfera de muestra con `material` en la vista `clave`. Devuelve `false` si no se pudo dibujar. |
| `virtual bool sucia(const std::string & clave) const = 0` | Devuelve `true` si la vista `clave` debe redibujarse. |
| `virtual void invalidar(const std::string & clave) = 0` | Marca la vista `clave` como sucia para que se redibuje. |

### [`Rendering/Preview/PreviewMaterial.h`](../../FunshiEngineGL/src/Rendering/Preview/PreviewMaterial.h)

#### `class PreviewMaterial`

Implementación de `IPreviewMaterial` sobre un `IRenderBackend`. Mantiene hasta `kMaxVistas` (16) vistas por clave, cada una con un `RenderTarget` de `kLado` (128) píxeles, y dibuja una esfera UV con un `MeshRenderer` propio que tiene dos luces direccionales fijas y una cámara de producto, sin depender de las luces de la escena ni alterarlas.

| Función | Descripción |
|---|---|
| `~PreviewMaterial() = default` | Destructor por defecto: libera las vistas con sus render targets, el renderer propio y la esfera de muestra. |
| `PreviewMaterial(Rendering::Backend::IRenderBackend & backend,Rendering::GestorShaders * gestorShaders,TextureManager * texturas)` | Crea la esfera UV de muestra, configura el `MeshRenderer` propio con el backend, el gestor de shaders y el gestor de texturas (ambos pueden ser `nullptr`), fija las luces y prepara la vista y la proyección en perspectiva de 35 grados que encuadran la esfera de frente y algo por encima. |
| `bool disponible() const override` | Devuelve `true` si hay un backend de render asignado. |
| `int lado() const override` | Devuelve `kLado` (128), el lado en píxeles de la textura de cada vista. |
| `const void * descriptorTextura(const std::string & clave) const override` | Devuelve el identificador de textura para ImGui que el backend asocia a la textura de color del render target de la vista `clave`, o `nullptr` si no hay backend, la vista no existe o su textura no es válida. |
| `bool renderizar(const std::string & clave,const IMaterial & material) override` | Obtiene o crea la vista `clave`, ajusta y enlaza su render target, limpia con un fondo oscuro y dibuja la esfera con `material`; luego vuelve a enlazar el framebuffer por defecto. Cambia el viewport y el framebuffer de GL. Marca la vista como limpia solo si el dibujo tuvo éxito y devuelve ese resultado. |
| `bool sucia(const std::string & clave) const override` | Devuelve `true` si la vista `clave` está marcada como sucia o todavía no existe. |
| `void invalidar(const std::string & clave) override` | Obtiene o crea la vista `clave` y la marca como sucia. |
| `Vista * obtenerVista(const std::string & clave)` | Devuelve la vista asociada a `clave`, creándola con un nuevo `RenderTarget` si no existe. Si ya hay `kMaxVistas` vistas, las descarta todas antes de crear la nueva. |
| `void configurarLuces()` | Configura en el renderer propio dos luces direccionales fijas, una principal cálida desde arriba a la izquierda y otra de relleno fría desde la derecha, junto con una luz ambiente tenue. |

#### `struct PreviewMaterial::Vista`

Vista previa de un material: su `RenderTarget` con la textura de color y el indicador de que debe redibujarse, verdadero al crearla y tras cada invalidación.

## Rendering/Render2D

Pasadas de render 2D y de interfaz. Dibuja sprites, tilemaps y partículas sobre el `IRenderBackend` con cachés de mallas y texturas, y el HUD nativo de juego mediante la lista de dibujo de ImGui.

### [`Rendering/Render2D/ParticulasRenderer.h`](../../FunshiEngineGL/src/Rendering/Render2D/ParticulasRenderer.h)

#### `class Rendering::ParticulasRenderer`

Pasada de render de partículas: recibe un `SistemaParticulas`, agrupa las partículas vivas por perfil y textura, arma billboards orientados a la cámara y los dibuja como lotes con VBO propio que se conservan entre cuadros. Dibuja primero los grupos con mezcla alfa (ordenados de atrás hacia adelante) y luego los aditivos, sin escribir profundidad.

| Función | Descripción |
|---|---|
| `bool inicializar()` | Obtiene el shader `particulas` del gestor de shaders si todavía no lo tiene. Devuelve `false` si falta el backend o el gestor, o si obtener el shader lanza una excepción (que se informa en el log). |
| `bool enlazarTextura(const PerfilParticula * perfil,const std::string & texturaOverride=std::string ())` | Resuelve contra la carpeta de assets la textura de reemplazo o la del perfil, la sube a GPU con mipmaps la primera vez (cacheada por imagen) y la enlaza en la unidad 0. Devuelve `false` si no hay textura, no hay gestor de texturas o la carga falla; las rutas que fallan no se reintentan. |
| `ParticulasRenderer()` | Constructor por defecto: sin backend, gestores, shader, lotes ni texturas. |
| `~ParticulasRenderer()` | Libera lotes, texturas y shader llamando a `destruir()`. |
| `void setBackend(Backend::IRenderBackend * backend)` | Asigna el backend de render con el que se crean y dibujan los lotes. |
| `void setGestorShaders(GestorShaders * gestor)` | Asigna el gestor de shaders del que se obtiene el programa de partículas. |
| `void setTextureManager(TextureManager * manager)` | Asigna el gestor de imágenes usado para cargar las texturas de los perfiles. |
| `void dibujar(const SistemaParticulas & sistema,const float view[16],const float projection[16])` | Dibuja las partículas vivas: las agrupa por perfil y textura, ordena por profundidad las de mezcla alfa, genera los quads orientados a la cámara (con la región del atlas si el perfil tiene varios cuadros), crea o actualiza el lote del perfil y lo dibuja con mezcla alfa o aditiva, test de profundidad y sin escritura de profundidad; luego restaura el estado de mezcla. Los grupos se arman con la clave (índice de perfil, id de ruta) de cada partícula, sin copiar la ruta, y se dibujan en el orden de `grupoAntes`. |
| `static bool grupoAntes(const PerfilParticula * perfilA,const std::string & rutaA,const PerfilParticula * perfilB,const std::string & rutaB)` | Indica si el grupo A se dibuja antes que el B dentro de una pasada: por la dirección del perfil (el nulo primero) y luego por la ruta de textura propia (la vacía primero). Es el orden en que se mezclan los grupos entre sí. |
| `void limpiarEscena()` | Destruye en el backend los lotes de partículas y vacía las cachés de lotes, texturas y rutas fallidas, conservando el shader. También vacía los grupos del cuadro. |
| `void destruir()` | Libera lotes y texturas con `limpiarEscena()` y suelta el shader. |

#### `struct Rendering::ParticulasRenderer::Lote`

Lote de geometría de un perfil de partículas: el handle del buffer en el backend y la cantidad de vértices subidos.

#### `struct Rendering::ParticulasRenderer::Grupo`

Grupo de partículas del cuadro con el mismo perfil y la misma textura propia: el perfil, la ruta y las partículas. Los grupos se reutilizan entre cuadros.

### [`Rendering/Render2D/SpriteRenderer.h`](../../FunshiEngineGL/src/Rendering/Render2D/SpriteRenderer.h)

#### `struct Rendering::SpriteDraw`

Datos planos de un sprite a dibujar: punteros a las matrices de modelo, vista y proyección, ruta de textura (puede ser nula para color plano), tinte RGBA, tamaño en unidades de mundo, región UV y si se usa filtrado por vecino más cercano.

#### `class Rendering::SpriteRenderer`

Pasada de sprites 2D: dibuja un quad unitario texturizado y sin iluminación con el shader `sprite`, escalado por el tamaño del sprite, sobre el `IRenderBackend`. Crea la malla y el shader una vez y cachea las texturas en GPU por imagen y filtro; dibuja con mezcla alfa, test de profundidad y sin escribir profundidad.

| Función | Descripción |
|---|---|
| `SpriteRenderer()` | Constructor por defecto: sin backend, shader, malla ni texturas. |
| `~SpriteRenderer()` | Destructor por defecto; los recursos de GPU se liberan explícitamente con `destruir()`. |
| `SpriteRenderer(const SpriteRenderer &) = delete` | Constructor de copia eliminado: `SpriteRenderer` no se puede copiar. |
| `SpriteRenderer & operator =(const SpriteRenderer &) = delete` | Operador de asignación por copia eliminado: `SpriteRenderer` no se puede copiar. |
| `void setTextureManager(TextureManager * textureManager)` | Asigna el gestor de imágenes compartidas; sin él, los sprites se dibujan como color plano. |
| `void setBackend(Rendering::Backend::IRenderBackend & backend)` | Asigna el backend de render con el que se crean, dibujan y destruyen los recursos de GPU. |
| `void setGestorShaders(Rendering::GestorShaders * gestorShaders)` | Asigna el gestor de shaders; sin él, el renderer no obtiene programa y no dibuja. |
| `bool dibujar(const SpriteDraw & sprite)` | Dibuja el sprite: inicializa el pipeline si hace falta, enlaza su textura (o usa color plano si no hay o no carga), escala el modelo por el tamaño y fija matrices, región UV y tinte; dibuja el quad con mezcla alfa y sin escribir profundidad. Devuelve `false` si faltan matrices o el pipeline no está disponible. |
| `bool dibujarLote(const SpriteDraw * sprites,std::size_t cantidad)` | Dibuja `cantidad` sprites consecutivos que comparten ruta de textura, filtro, región y tinte, y la misma vista y proyección. Con instanciado en el backend van en un solo dibujo, con la matriz de cada sprite (con su tamaño) como atributo de instancia y `uInstanciado` en 1; las copias se rasterizan en el orden del arreglo. Sin instanciado, o con un solo sprite, los dibuja uno por uno con `dibujar`. Deja `uInstanciado` en 0 y devuelve `false` si no dibujó ninguno. |
| `bool dibujarSilueta(const SpriteDraw & sprite,ShaderProgram & programa)` | Dibuja el mismo quad del sprite con su región, tinte y textura en la unidad 0, pero con el programa recibido, para el resaltado de selección. Devuelve `false` si faltan matrices o el pipeline no está disponible. |
| `void destruir()` | Destruye la malla del quad en el backend, libera las texturas cacheadas y suelta el shader. |
| `bool inicializar()` | Inicializa el backend, obtiene el shader `sprite` y crea la malla del quad 2D, una sola vez. Devuelve `false` si falta el backend o el gestor, si el shader no está disponible (no se reintenta) o si no se pudo crear la malla. |
| `bool enlazarTextura(const std::string & path,bool filtroCercano)` | Obtiene la textura de GPU de la ruta y la enlaza en la unidad 0 del shader. Devuelve `false` si no se pudo cargar. |
| `TextureGL * texturaGpu(const std::string & path,bool filtroCercano)` | Devuelve la textura de GPU de la imagen de la ruta (resuelta contra los assets) con el filtro pedido, subiéndola la primera vez; vacía la caché si cambió la versión del gestor de imágenes. Devuelve `nullptr` si no hay ruta, gestor o backend, o si la carga falla (la ruta no se reintenta). |

### [`Rendering/Render2D/TilemapRenderer.h`](../../FunshiEngineGL/src/Rendering/Render2D/TilemapRenderer.h)

#### `struct Rendering::TilemapDraw`

Datos planos de un tilemap a dibujar: id de instancia, revisión que cambia al editar, malla horneada en CPU, ruta del atlas, matrices de modelo, vista y proyección, y tinte RGBA.

#### `class Rendering::TilemapRenderer`

Pasada de tilemaps 2D: sube a GPU la malla horneada de cada tilemap y la reutiliza mientras su revisión no cambie, y la dibuja en una sola llamada con el shader de sprites y el atlas cacheado por imagen. Usa mezcla alfa, test de profundidad y sin escribir profundidad.

| Función | Descripción |
|---|---|
| `TilemapRenderer()` | Constructor por defecto: sin backend, shader, mallas ni texturas. |
| `~TilemapRenderer()` | Destructor por defecto; los recursos de GPU se liberan explícitamente con `destruir()`. |
| `TilemapRenderer(const TilemapRenderer &) = delete` | Constructor de copia eliminado: `TilemapRenderer` no se puede copiar. |
| `TilemapRenderer & operator =(const TilemapRenderer &) = delete` | Operador de asignación por copia eliminado: `TilemapRenderer` no se puede copiar. |
| `void setTextureManager(TextureManager * textureManager)` | Asigna el gestor de imágenes compartidas usado para cargar los atlas. |
| `void setBackend(Rendering::Backend::IRenderBackend & backend)` | Asigna el backend de render con el que se crean, dibujan y destruyen los recursos de GPU. |
| `void setGestorShaders(Rendering::GestorShaders * gestorShaders)` | Asigna el gestor de shaders; sin él, el renderer no obtiene programa y no dibuja. |
| `bool dibujar(const TilemapDraw & draw)` | Asegura la malla en GPU, enlaza el atlas (o usa color plano si no carga), fija matrices, región UV completa y tinte, y dibuja la malla con test de profundidad, mezcla alfa y sin escribir profundidad. Devuelve `false` si faltan datos, la malla está vacía o el pipeline no está disponible. |
| `void limpiarMallas()` | Destruye en el backend todas las mallas cacheadas y vacía la caché. |
| `bool dibujarSilueta(const TilemapDraw & draw,ShaderProgram & programa)` | Dibuja la misma malla horneada y atlas del tilemap con el programa recibido, para el resaltado de selección. Devuelve `false` si faltan datos o la malla no está disponible. |
| `void destruir()` | Libera las mallas cacheadas, las texturas y el shader. |
| `bool inicializar()` | Inicializa el backend y obtiene el shader `sprite`, una sola vez. Devuelve `false` si falta el backend o el gestor, o si el shader no está disponible (no se reintenta). |
| `bool enlazarTextura(const std::string & path)` | Obtiene la textura de GPU del atlas y la enlaza en la unidad 0 del shader. Devuelve `false` si no se pudo cargar. |
| `TextureGL * texturaGpu(const std::string & path)` | Devuelve la textura de GPU del atlas (resuelta contra los assets) con filtro por vecino más cercano, subiéndola la primera vez; vacía la caché si cambió la versión del gestor de imágenes. Devuelve `nullptr` si no hay ruta, gestor o backend, o si la carga falla (la ruta no se reintenta). |
| `bool asegurarMalla(std::uint64_t id,const Mesh & malla,std::uint64_t revision,Backend::Handle & outMalla,int & outIndices)` | Devuelve en `outMalla` y `outIndices` la malla cacheada del tilemap si coinciden revisión y cantidad de índices; si no, destruye la anterior y sube la nueva. Devuelve `false` si la malla está vacía o no se pudo crear (en ese caso no se cachea). |

#### `struct Rendering::TilemapRenderer::MallaCacheada`

Entrada de la caché de mallas de tilemap: handle de la malla en el backend, revisión con la que se subió y cantidad de índices.

### [`Rendering/Render2D/UIRenderer.h`](../../FunshiEngineGL/src/Rendering/Render2D/UIRenderer.h)

#### `class UIRenderer`

Dibuja la interfaz de juego nativa (HUD) con la lista de dibujo de ImGui: traduce cada widget del `LienzoUI` ya colocado (paneles, imágenes, etiquetas, botones, deslizadores, casillas y desplegables) a primitivas, usando el estado de interacción del `SistemaUI`. Sube las imágenes a GPU una vez por ruta y las cachea.

| Función | Descripción |
|---|---|
| `explicit UIRenderer(Rendering::Backend::IRenderBackend & backend)` | Guarda la referencia al backend de render usado para subir y destruir texturas. |
| `~UIRenderer()` | Destruye las texturas cacheadas en GPU con `limpiarTexturas()`. |
| `UIRenderer(const UIRenderer &) = delete` | Constructor de copia eliminado: `UIRenderer` no se puede copiar. |
| `UIRenderer & operator =(const UIRenderer &) = delete` | Operador de asignación por copia eliminado: `UIRenderer` no se puede copiar. |
| `void setTextureManager(TextureManager * manager)` | Asigna el gestor de imágenes de la escena; con `nullptr`, los widgets de imagen no se dibujan. |
| `void limpiarTexturas()` | Destruye en el backend todas las texturas 2D cacheadas y vacía la caché. |
| `void dibujar(const LienzoUI & lienzo,const SistemaUI & sistema,ImDrawList * dibujo,float origenX=0.0f,float origenY=0.0f,float escala=1.0f)` | Dibuja en la `ImDrawList` los widgets visibles del lienzo, trasladados por el origen y escalados, con su aspecto según el estado de interacción del sistema (resalte, pulsado, valor, marcado, selección); en una segunda pasada dibuja encima las listas de los desplegables abiertos. No hace nada si la lista es nula o el lienzo no tiene layout calculado. |
| `ImTextureID texturaDe(const std::string & ruta)` | Devuelve el identificador de textura de ImGui de la imagen de la ruta, subiéndola a GPU con mipmaps la primera vez. Devuelve `ImTextureID_Invalid` si no hay ruta o gestor, o si la imagen no carga o no se puede subir (el resultado fallido queda cacheado). |

### [`Rendering/Render2D/UIRenderer.cpp`](../../FunshiEngineGL/src/Rendering/Render2D/UIRenderer.cpp)

#### Funciones libres e internas

| Función | Descripción |
|---|---|
| `ImU32 colorU32(const ColorUI & color)` | Convierte un `ColorUI` con componentes de 0 a 1 (acotados) al color empaquetado de 32 bits de ImGui. |
| `float tamanoTextoEfectivo(const WidgetUI & widget)` | Devuelve el tamaño de texto del widget, o el tamaño de la fuente activa de ImGui si es 0 o menor. |

## Rendering/Shaders

Gestión de programas de shader GLSL del motor. `GestorShaders` registra los fuentes embebidos en el binario y compila bajo demanda un programa compartido por nombre, `PreprocesadorShaders` resuelve en CPU las directivas `#include "nombre"` contra fragmentos registrados, `AdaptadorGlslEs3` convierte el GLSL 3.30 a GLSL ES 3.00 en las compilaciones para OpenGL ES y `ShaderProgram` envuelve el handle del programa con caché de uniforms. Los errores se informan con la jerarquía de excepciones de `ShaderException.h`.

### [`Rendering/Shaders/AdaptadorGlslEs3.h`](../../FunshiEngineGL/src/Rendering/Shaders/AdaptadorGlslEs3.h)

#### `class Rendering::AdaptadorGlslEs3`

Utilidad estática que adapta fuentes GLSL 330 core al perfil OpenGL ES 3.00 usado en Android y en compilaciones con `FUNSHI_GLES3`: reemplaza la directiva `#version` e inserta los calificadores `precision highp` obligatorios.

| Función | Descripción |
|---|---|
| `static std::string adaptar(const std::string & glsl330)` | Devuelve el fuente con la primera línea `#version` reemplazada por `#version 300 es` seguida de las declaraciones `precision highp` para `float`, `int` y los tipos de sampler usados; quita los `\r` finales de cada línea. Si el fuente no tiene `#version`, antepone ambas cosas al texto original. |
| `static bool esValidoEs3(const std::string & fuente)` | Devuelve `true` si `fuente` contiene `#version 300 es` y `precision highp float;` y no contiene `#version 330`. |

### [`Rendering/Shaders/GestorShaders.h`](../../FunshiEngineGL/src/Rendering/Shaders/GestorShaders.h)

#### `class Rendering::GestorShaders`

Dueño de los programas de shader del motor. Guarda por nombre los fuentes de vertex y fragment y los fragmentos incluibles, y compila cada programa la primera vez que se pide, compartiéndolo después mediante `std::shared_ptr`; recibe el `IRenderBackend` por inyección.

| Función | Descripción |
|---|---|
| `explicit GestorShaders(Backend::IRenderBackend & backend)` | Guarda la referencia al backend de render y registra los shaders y fragmentos incorporados del motor, sin compilar ninguno. |
| `void registrarFragmento(const std::string & nombre,std::string fuente)` | Registra, o reemplaza, el fragmento GLSL `nombre` para que los shaders lo incluyan con `#include "nombre"`. |
| `void registrarShader(const std::string & nombre,std::string vertex,std::string fragment)` | Registra, o reemplaza, los fuentes de vertex y fragment del shader `nombre`; no compila ni invalida un programa ya compilado con ese nombre. |
| `std::shared_ptr<ShaderProgram> obtener(const std::string & nombre)` | Devuelve el programa `nombre`, compilándolo y guardándolo la primera vez tras preprocesar sus includes. Lanza `ShaderIncludeException` si el nombre no está registrado o un include falla, y propaga las excepciones de compilación o enlace sin dejar entrada en la caché. |
| `bool tiene(const std::string & nombre) const` | Devuelve `true` si hay un shader registrado con ese nombre, esté compilado o no. |
| `void invalidar()` | Descarta todos los programas compilados de la caché; los siguientes `obtener` los vuelven a compilar. Quien conserve un `shared_ptr` mantiene vivo su programa. |
| `void olvidar(const std::string & nombre)` | Descarta de la caché solo el programa compilado `nombre`, que se recompila en el siguiente `obtener`. |
| `std::size_t cantidadProgramas() const` | Devuelve la cantidad de programas compilados en la caché. |
| `void registrarIncorporados()` | Registra los fragmentos (`iluminacion`, `resaltado_mascara`, `efecto_comun`) y los shaders embebidos del motor: malla, terreno, línea, sprite, partículas, UI 3D, cielo, cubemap, profundidad para sombras, resaltado de selección, copia a pantalla, reducción Hi-Z, impostores y el efecto de pantalla de paso. |

### [`Rendering/Shaders/PreprocesadorShaders.h`](../../FunshiEngineGL/src/Rendering/Shaders/PreprocesadorShaders.h)

#### `class Rendering::PreprocesadorShaders`

Preprocesador GLSL estático que resuelve en CPU los `#include "nombre"` contra un mapa de fragmentos embebidos, inserta directivas `#line` numeradas por fuente y detecta ciclos y anidamiento excesivo. Los `#include <...>` se dejan intactos.

| Función | Descripción |
|---|---|
| `static std::string preprocesar(const std::string & fuente,const Fragmentos & fragmentos)` | Devuelve el fuente compuesto con todos los includes resueltos (el shader es la fuente 0 y cada fragmento recibe un número a partir de 1); en compilaciones para OpenGL ES lo adapta además con `AdaptadorGlslEs3`. Lanza `ShaderIncludeException` ante un include inexistente, un ciclo o un anidamiento mayor a 16. |

### [`Rendering/Shaders/PreprocesadorShaders.cpp`](../../FunshiEngineGL/src/Rendering/Shaders/PreprocesadorShaders.cpp)

#### Funciones libres e internas

| Función | Descripción |
|---|---|
| `std::string recortar(const std::string & texto)` | Devuelve `texto` sin espacios, tabulaciones ni saltos de línea al principio y al final; devuelve una cadena vacía si solo contiene esos caracteres. |
| `std::string nombreDeInclude(const std::string & linea)` | Si `linea` empieza con `#include` seguido de un nombre entre comillas dobles, devuelve ese nombre; en otro caso, incluidos los `#include <...>`, devuelve una cadena vacía. |
| `std::size_t contarLineas(const std::string & texto)` | Devuelve la cantidad de caracteres `\n` de `texto`. |
| `std::string preprocesarInterno(const std::string & fuente,const PreprocesadorShaders::Fragmentos & fragmentos,std::unordered_set<std::string> & enCurso,NumerosFuente & numeros,int profundidad,const std::string & nombreOrigen)` | Reemplaza recursivamente cada `#include "nombre"` de `fuente` por el fragmento correspondiente, rodeado de un comentario con su número de fuente y directivas `#line` que conservan la numeración original. Lanza `ShaderIncludeException` si el fragmento no existe, si hay un ciclo de includes o si se supera la profundidad máxima de 16. |

### [`Rendering/Shaders/ShaderException.h`](../../FunshiEngineGL/src/Rendering/Shaders/ShaderException.h)

#### `class ShaderUnavailableException`

Excepción derivada de `RuntimeException` que indica que las funciones de OpenGL moderno para shaders y VAO no están disponibles.

| Función | Descripción |
|---|---|
| `ShaderUnavailableException()` | Construye la excepción con un mensaje fijo que indica que no se pudieron cargar las funciones de shaders y VAO de OpenGL. |

#### `class ShaderCompileException`

Excepción derivada de `RuntimeException` que indica que una etapa de shader no compiló; el mensaje incluye la etapa y el log del driver.

| Función | Descripción |
|---|---|
| `ShaderCompileException(const std::string & stage,const std::string & infoLog)` | Construye la excepción con un mensaje que nombra la etapa `stage` y adjunta el log de compilación `infoLog`. |

#### `class ShaderLinkException`

Excepción derivada de `RuntimeException` que indica que el programa de shaders no se pudo enlazar; el mensaje incluye el log del driver.

| Función | Descripción |
|---|---|
| `ShaderLinkException(const std::string & infoLog)` | Construye la excepción con un mensaje de error de enlace que adjunta el log `infoLog`. |

#### `class ShaderIncludeException`

Excepción derivada de `RuntimeException` para errores al armar el fuente de un shader: nombre de shader no registrado, include inexistente, include cíclico o anidamiento excesivo.

| Función | Descripción |
|---|---|
| `explicit ShaderIncludeException(const std::string & mensaje)` | Construye la excepción con el mensaje indicado. |

### [`Rendering/Shaders/ShaderProgram.h`](../../FunshiEngineGL/src/Rendering/Shaders/ShaderProgram.h)

#### `class ShaderProgram`

Programa de shaders RAII: se crea con `fromSource` a través de un `IRenderBackend` inyectado y libera el handle en el destructor. Es solo movible; sus setters de uniforms cachean las locations (buscadas con el nombre tal como llega, sin crear cadenas), resuelven los uniforms indexados en tablas por programa y omiten la llamada al backend cuando el valor ya está cargado en el programa activo.

| Función | Descripción |
|---|---|
| `bool yaSubido(int loc,std::uint8_t tipo,const void * datos,std::size_t bytes)` | Devuelve `true` si este programa es el activo y la location `loc` ya tiene el mismo tipo y bytes; si no, anota el nuevo valor y devuelve `false`. Con otro programa activo o con `loc` mayor o igual a 1024 devuelve `false` sin anotar. |
| `int findUniform(const char * name) const` | Devuelve la location del uniform `name`, buscándola en la caché con el nombre tal como llega (sin crear un `std::string`) y consultándola al backend solo la primera vez; devuelve -1 si el nombre es nulo, el uniform no existe o el programa no es válido. |
| `Rendering::Backend::IRenderBackend & backend() const` | Devuelve el backend de render con el que se creó el programa. |
| `ShaderProgram() = default` | Constructor por defecto privado: programa con handle inválido y sin backend; solo lo usa `fromSource`. |
| `~ShaderProgram()` | Destruye el programa en el backend si es válido y, si era el activo, deja de registrarlo como tal. |
| `ShaderProgram(const ShaderProgram &) = delete` | Constructor de copia eliminado: `ShaderProgram` no se puede copiar. |
| `ShaderProgram & operator =(const ShaderProgram &) = delete` | Operador de asignación por copia eliminado: `ShaderProgram` no se puede copiar. |
| `ShaderProgram(ShaderProgram && other)` | Constructor de movimiento: toma el handle, el backend y las cachés de `other` (locations, tablas indexadas y valores), que queda con handle inválido, sin backend y con las cachés vacías. |
| `ShaderProgram & operator =(ShaderProgram && other)` | Asignación por movimiento: destruye el programa propio si es válido, toma el handle y el backend de `other`, que queda inválido, y vacía las cachés de locations, tablas indexadas y valores de ambos. Devuelve `*this`. |
| `static ShaderProgram fromSource(Rendering::Backend::IRenderBackend & backend,const char * vertexSource,const char * fragmentSource)` | Compila y enlaza un programa con los fuentes de vertex y fragment mediante `backend.createProgram` y lo devuelve; reinicia el registro de programa activo. Propaga las excepciones de compilación, enlace o falta de soporte que lance el backend. |
| `Rendering::Backend::Handle getProgramId() const` | Devuelve el handle del programa en el backend. |
| `bool isValid() const` | Devuelve `true` si el handle del programa es válido. |
| `void use() const` | Activa el programa en el backend y lo registra como programa activo; no hace nada si el handle es inválido. |
| `static void unbind(Rendering::Backend::IRenderBackend & backend)` | Deja el pipeline del backend sin programa activo y limpia el registro de programa activo. |
| `const int * ubicacionesIndexadas(const char * formato,int cantidad) const` | Devuelve las locations de los uniforms que arma `formato` (de `printf`, con un `%d`) con los índices 0 a `cantidad`-1, por ejemplo `uLightTypes[%d]` o `uShadowMap%d`. Se resuelven una vez por programa y formato con la misma búsqueda por nombre; los que el programa no tiene valen -1. El puntero vale mientras no se pida el mismo formato con más índices ni se asigne otro programa a este. |
| `void setMat4En(int location,const glm::mat4 & value)` | Carga una matriz 4x4 en una location ya resuelta; no hace nada si es -1 o ya tiene ese valor. |
| `void setVec3En(int location,const glm::vec3 & value)` | Carga un vector de tres componentes en una location ya resuelta; no hace nada si es -1 o ya tiene ese valor. |
| `void setFloatEn(int location,float value)` | Carga un float en una location ya resuelta; no hace nada si es -1 o ya tiene ese valor. |
| `void setIntEn(int location,int value)` | Carga un entero en una location ya resuelta; no hace nada si es -1 o ya tiene ese valor. |
| `void setMat4(const char * name,const glm::mat4 & value)` | Carga una matriz 4x4 en el uniform `name`; no hace nada si el uniform no existe o ya tiene ese valor. |
| `void setMat4Array(const char * name,const glm::mat4 * values,int count)` | Carga `count` matrices 4x4 en el uniform de tipo array `name`, sin caché de valor; no hace nada si `values` es nulo, `count` no es positivo o el uniform no existe. |
| `void setMat3(const char * name,const glm::mat3 & value)` | Carga una matriz 3x3 en el uniform `name`; no hace nada si el uniform no existe o ya tiene ese valor. |
| `void setVec2(const char * name,float x,float y)` | Carga un vector de dos componentes en el uniform `name`; no hace nada si el uniform no existe o ya tiene ese valor. |
| `void setVec3(const char * name,const glm::vec3 & value)` | Carga un vector de tres componentes en el uniform `name`; no hace nada si el uniform no existe o ya tiene ese valor. |
| `void setVec4(const char * name,const float * value)` | Carga los cuatro floats apuntados por `value` en el uniform `name`; no hace nada si `value` es nulo, el uniform no existe o ya tiene ese valor. |
| `void setFloat(const char * name,float value)` | Carga un float en el uniform `name`; no hace nada si el uniform no existe o ya tiene ese valor. |
| `void setInt(const char * name,int value)` | Carga un entero en el uniform `name`; no hace nada si el uniform no existe o ya tiene ese valor. |

#### `struct ShaderProgram::ValorUniform`

Último valor subido a una location de uniform: un código de tipo (0 si no hay valor conocido) y hasta 16 floats de datos.

## Rendering/Sombras

Pasada de sombras del renderer: elige hasta cuatro luces con el componente `Sombras` activo, calcula sus matrices de luz, crea los mapas de profundidad 2D o cubemap en el backend y dibuja en ellos la geometría y los terrenos que tocan el volumen de cada luz. Reutiliza mapas cuya firma no cambió, separa la geometría estática cacheada de la dinámica y sube los proyectores y sus texturas al shader de mallas.

### [`Rendering/Sombras/CacheSombras.h`](../../FunshiEngineGL/src/Rendering/Sombras/CacheSombras.h)

#### `class Rendering::FirmaSombra`

Firma acumulativa de 64 bits del contenido que entra en un mapa de sombra (matrices de la luz, mallas, terrenos, resolución y textura); dos firmas iguales producen la misma profundidad. Puede marcarse como inválida cuando el contenido cambia por sí solo.

| Función | Descripción |
|---|---|
| `void agregar(std::uint64_t valor)` | Mezcla un valor de 64 bits en la firma con una función de dispersión tipo splitmix, de modo que el orden de los valores importa. |
| `void agregar(const float * valores,int cantidad)` | Mezcla en la firma los bits de cada uno de los `cantidad` floats del vector. |
| `void agregar(const void * puntero)` | Mezcla en la firma la dirección del puntero. |
| `void invalidar()` | Marca la firma como inválida para que el mapa correspondiente no se guarde en caché. |
| `bool valida() const` | Devuelve `true` si la firma no fue invalidada. |
| `std::uint64_t valor() const` | Devuelve el valor acumulado de la firma. |

#### `class Rendering::CacheSombras`

Caché del contenido de cada slot de mapa de sombra: guarda por slot la firma con la que se dibujó para saber si puede reutilizarse sin volver a dibujarlo.

| Función | Descripción |
|---|---|
| `bool vigente(int slot,const FirmaSombra & firma) const` | Devuelve `true` si el slot es válido y ya está dibujado con exactamente esa firma; una firma inválida nunca está vigente. |
| `void recordar(int slot,const FirmaSombra & firma)` | Registra que el slot quedó dibujado con la firma, ampliando la caché si hace falta; una firma inválida deja el slot sin vigencia. |
| `void olvidar(int slot)` | Marca el slot como no vigente. |
| `void olvidarDesde(int slot)` | Elimina las entradas desde el slot indicado en adelante. |
| `void olvidarTodo()` | Elimina todas las entradas de la caché. |

#### `struct Rendering::CacheSombras::Slot`

Entrada de la caché de sombras: si es válida y la firma con la que se dibujó el slot.

### [`Rendering/Sombras/MapaSombras.h`](../../FunshiEngineGL/src/Rendering/Sombras/MapaSombras.h)

#### `enum Rendering::TipoLuzProyector`

Tipo de luz que puede proyectar sombra: `Direccional`, `Spot` o `Puntual`.

#### `struct Rendering::CandidatoProyector`

Luz candidata a proyectar sombra con los ajustes de su componente `Sombras`: posición, dirección, tipo, índice de la luz en los uniforms, resolución, radio del frustum direccional, alcance, sesgo, fuerza y ángulo de corte del spot.

#### `struct Rendering::ProyectorSombra`

Proyector de sombra elegido: matriz de luz (o una por cara del cubemap para luces puntuales), índice de luz, resolución, sesgo, fuerza, posición y alcance de la luz, tamaño del texel en el mundo, tangente del semicampo y textura del mapa. Su posición en la lista elegida es su slot en el shader de mallas.

#### `struct Rendering::ResultadoSeleccion`

Resultado de elegir proyectores: cuántos se eligieron y cuántos quedaron fuera por el límite.

#### `class Rendering::AvisoLimiteProyectores`

Decide cuándo avisar de las luces con sombra que quedan fuera por el límite de mapas: se avisa cuando la cantidad que queda fuera cambia y no es 0, y después de volver a 0 se avisa otra vez la próxima vez que se pasa el límite.

| Función | Descripción |
|---|---|
| `bool debeAvisar(int porLimite)` | Recibe la cantidad de luces que quedaron fuera en el cuadro y devuelve `true` si es distinta de la anterior y mayor que 0. Recuerda la cantidad para el cuadro siguiente. |

#### `class Rendering::MapaSombras`

Dueño de los objetivos de profundidad de los mapas de sombra en el backend: crea por slot un mapa 2D o cubemap cuando falta o cambia su resolución o tipo, y libera los que dejan de usarse.

| Función | Descripción |
|---|---|
| `explicit MapaSombras(Backend::IRenderBackend & backend)` | Crea el gestor sin mapas, asociado al backend de render. |
| `~MapaSombras()` | Destruye en el backend todos los objetivos de profundidad creados. |
| `MapaSombras(const MapaSombras &) = delete` | Constructor de copia eliminado: `MapaSombras` no se puede copiar. |
| `MapaSombras & operator =(const MapaSombras &) = delete` | Operador de asignación por copia eliminado: `MapaSombras` no se puede copiar. |
| `bool preparar(int indice,int resolucion,bool esCubemap=false)` | Asegura que el slot tenga un mapa con esa resolución y tipo, recreándolo si cambió. Devuelve `false` si el índice es negativo, la resolución no es positiva o el backend no puede crear el objetivo. |
| `const Mapa & mapa(int indice) const` | Devuelve el mapa del slot, o un mapa vacío si el índice no está preparado. |
| `void liberarDesde(int indice)` | Destruye los mapas desde el slot indicado en adelante y reduce la lista. |
| `int activos() const` | Devuelve la cantidad de slots de mapa en la lista. |
| `void liberar(Mapa & entrada)` | Destruye en el backend el objetivo de profundidad de la entrada y la deja vacía. |

#### `struct Rendering::MapaSombras::Mapa`

Mapa de sombra en la GPU: handle del objetivo de profundidad, handle de su textura, si es cubemap y su resolución.

#### Funciones libres e internas

| Función | Descripción |
|---|---|
| `ResultadoSeleccion seleccionarProyectores(const CandidatoProyector * candidatos,int cantidad,int limite,const glm::vec3 & centroEscena,ProyectorSombra * salida,const glm::vec3 * limiteMin=nullptr,const glm::vec3 * limiteMax=nullptr)` | Recorre los candidatos en orden y, hasta `limite`, calcula en `salida` cada proyector: seis matrices de cubemap para luces puntuales, matriz ortográfica centrada en `centroEscena` para direccionales (que abarca la caja de la escena si se indica) y matriz en perspectiva para spots, junto con el tamaño de texel. Devuelve los elegidos y los descartados por límite. |
| `void aplicarTopesProyecto(CandidatoProyector & candidato,const ConfigRendimiento::Sombras & tope)` | Limita la resolución del candidato a la máxima del proyecto y, si hay distancia de sombras configurada, acota su alcance y su radio a ese valor. |

### [`Rendering/Sombras/MapaSombras.cpp`](../../FunshiEngineGL/src/Rendering/Sombras/MapaSombras.cpp)

#### Funciones libres e internas

| Función | Descripción |
|---|---|
| `float texelPerspectiva(float campoGrados,float alcance,int resolucion)` | Devuelve el tamaño aproximado de un texel en unidades del mundo para una proyección en perspectiva con ese campo de visión y resolución, medido a la mitad del alcance. |
| `void profundidadesCaja(const glm::vec3 & centro,const glm::vec3 & direccion,const glm::vec3 & minimo,const glm::vec3 & maximo,float & profMin,float & profMax)` | Calcula la profundidad mínima y máxima de las esquinas de la caja (y del centro) a lo largo de la dirección de la luz, redondeadas hacia afuera en pasos de 8 unidades. |

### [`Rendering/Sombras/PasadaSombras.h`](../../FunshiEngineGL/src/Rendering/Sombras/PasadaSombras.h)

#### `class Rendering::PasadaSombras`

Pasada de sombras de un cuadro: recoge las luces con `Sombras` activo, prioriza direccionales y las más cercanas al foco de la cámara, prepara los mapas, dibuja desde cada luz la geometría con `Model` y los terrenos que tocan su volumen, y entrega los proyectores al `MeshRenderer`. Reutiliza mapas sin cambios según su firma y, si puede copiar profundidad, combina un mapa estático cacheado con el dibujo de los objetos dinámicos.

| Función | Descripción |
|---|---|
| `explicit PasadaSombras(Backend::IRenderBackend & backend)` | Crea la pasada asociada al backend, con los gestores de mapas normales y estáticos. |
| `void ejecutar(const Entrada & entrada,MeshRenderer & meshRenderer)` | Ejecuta la pasada: recoge candidatos y geometría, encuadra la direccional delante de la cámara, elige hasta 4 proyectores, prepara y dibuja o reutiliza cada mapa, libera los slots sobrantes, restaura el framebuffer y el viewport de la ventana y pasa los proyectores al `MeshRenderer`. Informa por la salida de error las luces descartadas por el límite, solo cuando cambia su cantidad, y los mapas que no se pudieron crear. |
| `const std::vector<ProyectorSombra> & proyectores() const` | Devuelve los proyectores con mapa del último cuadro. |
| `int mallasDibujadas() const` | Devuelve la cantidad de mallas dibujadas en los mapas del último cuadro, sumando caras y luces. |
| `void recogerCandidatos(const Entrada & entrada)` | Construye la lista de candidatos con las luces cuyo objeto dueño tiene el componente `Sombras` activo, aplicando los topes de rendimiento del proyecto. |
| `bool recogerGeometria(const Entrada & entrada)` | Recorre los objetos activos y junta los terrenos con datos y las mallas de `Model` de la capa principal, con su matriz y su caja en el mundo (caja local cacheada por malla), y acumula la caja de la escena usando la esfera envolvente para los dinámicos. Devuelve `false` si no hay geometría. |
| `void dibujarGeometria(MeshRenderer & meshRenderer,const glm::mat4 & matriz,const ProyectorSombra & proyector,FiltroGeometria filtro=FiltroGeometria::Todas)` | Dibuja en el mapa activo la profundidad de la geometría filtrada que toca el volumen de la luz, con LOD por distancia e instanciado según la configuración, marca animadores como dibujados y dibuja los terrenos. Si algún dibujo falla, el mapa queda marcado como incompleto. |
| `FirmaSombra firmaDe(const ProyectorSombra & proyector,const MapaSombras::Mapa & mapa,FiltroGeometria filtro=FiltroGeometria::Todas) const` | Calcula la firma del mapa a partir de su textura, resolución, tipo, posición y alcance de la luz, sus matrices y cada malla o terreno filtrado que toca el volumen; una malla con huesos invalida la firma. |

#### `struct Rendering::PasadaSombras::Entrada`

Datos de entrada de la pasada de sombras: luces con sus objetos dueños, lista de objetos de la escena, gestor de assets, renderer de terrenos, posición y frente de la cámara y tamaño del framebuffer de la ventana para restaurarlo.

#### `struct Rendering::PasadaSombras::Geometria`

Malla de un objeto que proyecta sombra ya en el mundo: matriz de modelo, caja envolvente, matrices de huesos y animador si los tiene, y si es estática.

#### `enum Rendering::PasadaSombras::FiltroGeometria`

Selección de geometría a dibujar o firmar: `Todas`, `SoloEstaticas` o `SoloDinamicas`.

#### `struct Rendering::PasadaSombras::GeometriaTerreno`

Terreno que proyecta sombra, con su matriz de modelo y su caja en el mundo.

#### `struct Rendering::PasadaSombras::CajaCacheMalla`

Caja local en caché de una malla, junto con la cantidad de vértices y la revisión de geometría usadas para invalidarla.

### [`Rendering/Sombras/PasadaSombras.cpp`](../../FunshiEngineGL/src/Rendering/Sombras/PasadaSombras.cpp)

#### Funciones libres e internas

| Función | Descripción |
|---|---|
| `TipoLuzProyector tipoDe(int tipoLuz)` | Convierte el tipo de luz de `LightData` (0 direccional, 2 spot, otro puntual) en `TipoLuzProyector`. |
| `bool objetoEstaticoParaSombra(GameObject * obj,const Mesh * malla,bool tieneHuesos)` | Devuelve `true` si el objeto puede tratarse como estático para la sombra: tiene malla sin huesos ni geometría modificada, no tiene animadores, su `RigidBody` no tiene masa positiva y ni él ni sus ancestros tienen scripts. |

### [`Rendering/Sombras/UniformsSombras.h`](../../FunshiEngineGL/src/Rendering/Sombras/UniformsSombras.h)

#### Funciones libres e internas

| Función | Descripción |
|---|---|
| `void configurarSamplers(ShaderProgram & shader)` | Activa el programa y asigna a los samplers `uShadowMap<s>` las unidades 4 a 7 y a `uShadowCube<s>` las unidades 8 a 11. Las locations por slot se resuelven una vez por programa. |
| `void subir(ShaderProgram & shader,const std::vector<ProyectorSombra> & proyectores)` | Activa el programa y sube `uShadowCount` y, por cada slot, la matriz, si es cubemap, el índice de luz, el sesgo, la fuerza, el tamaño de texel, el texel en el mundo, la tangente del campo, la posición de la luz y el alcance. Las locations por slot se resuelven una vez por programa. |
| `void enlazarTexturas(Backend::IRenderBackend & backend,const std::vector<ProyectorSombra> & proyectores)` | Enlaza la textura de cada proyector en su unidad: cubemap en la unidad 8 más el slot y 2D en la unidad 4 más el slot; omite los que no tienen textura. |

### [`Rendering/Sombras/UniformsSombras.cpp`](../../FunshiEngineGL/src/Rendering/Sombras/UniformsSombras.cpp)

#### Funciones libres e internas

| Función | Descripción |
|---|---|
| `int cantidadSlots(const std::vector<ProyectorSombra> & proyectores)` | Devuelve la cantidad de proyectores limitada a `kMaxProyectoresSombra`. |
| `void nombre(char * destino,std::size_t tam,const char * formato,int indice)` | Escribe en `destino` el nombre de un uniform formateado con el índice. |

## Rendering/Terreno

Render de los componentes `Terreno` con nivel de detalle continuo por distancia (CDLOD). `QuadtreeTerreno` selecciona en CPU los nodos del heightmap a dibujar con su geomorphing, y `TerrenoRenderer` mantiene en GPU el heightmap, el splatmap, la máscara de huecos y las texturas de las capas de cada terreno, los actualiza por revisión o por región y dibuja la geometría de color y de sombra.

### [`Rendering/Terreno/QuadtreeTerreno.h`](../../FunshiEngineGL/src/Rendering/Terreno/QuadtreeTerreno.h)

#### `struct Rendering::Cdlod::NodoSeleccionado`

Nodo del quadtree elegido para dibujar: esquina y lado en celdas del heightmap, nivel de detalle (0 es el más fino) y cuadrante a dibujar (-1 el nodo entero, 0 a 3 un cuarto).

#### `struct Rendering::Cdlod::ParametrosSeleccion`

Parámetros de la selección de nodos: posición de la cámara en espacio local del terreno, si se descartan nodos por frustum, los seis planos del frustum y el rango base del primer nivel (0 usa el mínimo seguro).

#### `class Rendering::Cdlod::QuadtreeTerreno`

Quadtree CDLOD de un heightmap de resolución 2^n + 1, sin acceso a GPU. Guarda los límites de altura de cada nodo por nivel, calcula el alcance y el tramo de geomorphing de cada nivel y selecciona los nodos (enteros o por cuadrante) a dibujar según la distancia a la cámara y el frustum.

| Función | Descripción |
|---|---|
| `bool construir(int resolucion,const std::vector<std::uint16_t> & alturas,float escalaAltura,float pasoX,float pasoZ)` | Construye el quadtree a partir de las alturas de 16 bits: calcula la cantidad de niveles, los límites de altura de las hojas y los combina hacia los niveles superiores. Devuelve `false` si la resolución no es 2^n + 1 con al menos `kCeldasGrilla` celdas o si la cantidad de alturas no coincide. |
| `void actualizarRegion(int x0,int z0,int x1,int z1,const std::vector<std::uint16_t> & alturas)` | Recalcula los límites de altura de las hojas que tocan el rectángulo de vértices dado y de sus ancestros en todos los niveles. No hace nada si el quadtree no es válido o las alturas no tienen el tamaño esperado. |
| `bool valido() const` | Indica si el quadtree se construyó con al menos un nivel. |
| `int niveles() const` | Devuelve la cantidad de niveles de detalle. |
| `int resolucion() const` | Devuelve la resolución del heightmap con la que se construyó. |
| `float rangoBaseMinimo() const` | Devuelve el menor rango base con el que los niveles empalman: la diagonal 3D de un nodo del nivel 1 (incluida la altura total del terreno) con un margen del 5 %. Devuelve 1 si el quadtree no es válido. |
| `float rango(int nivel,float rangoBase) const` | Devuelve el alcance del nivel: el mayor entre `rangoBase` y el rango base mínimo, multiplicado por 2^nivel. |
| `void morph(int nivel,float rangoBase,float & inicio,float & fin) const` | Calcula en `inicio` y `fin` las distancias del tramo de geomorphing del nivel: termina en su alcance y empieza al 66 % entre el alcance del nivel anterior y el propio; el nivel más alto recibe distancias inalcanzables. |
| `void seleccionar(const ParametrosSeleccion & parametros,std::vector<NodoSeleccionado> & salida) const` | Vacía `salida` y la llena recorriendo desde los nodos raíz con los nodos o cuadrantes a dibujar según los parámetros. No agrega nada si el quadtree no es válido. |
| `void cajaNodo(int nivel,int x0,int z0,glm::vec3 & minimo,glm::vec3 & maximo) const` | Calcula la caja alineada en espacio local del nodo del nivel dado que empieza en la celda (`x0`, `z0`), con la altura mínima y máxima del nodo. |
| `static void extraerPlanos(const glm::mat4 & clipDesdeLocal,glm::vec4 planos[6])` | Extrae los seis planos normalizados del frustum en espacio local a partir de la matriz proyección por vista por modelo; un punto está dentro si `ax + by + cz + d >= 0`. |
| `int nodosPorLado(int nivel) const` | Devuelve la cantidad de nodos por lado del nivel. |
| `int tamanoNodo(int nivel) const` | Devuelve el lado en celdas de un nodo del nivel: `kCeldasGrilla` por 2^nivel. |
| `void calcularHoja(int ix,int iz,const std::vector<std::uint16_t> & alturas)` | Recorre las alturas de la hoja (`ix`, `iz`) incluyendo sus bordes y guarda su altura mínima y máxima escaladas a unidades del mundo. |
| `void combinar(int nivel,int ix,int iz)` | Calcula los límites de altura del nodo del nivel dado como el mínimo y el máximo de sus cuatro hijos. |
| `void seleccionarNodo(const ParametrosSeleccion & p,float rangoBase,int nivel,int ix,int iz,std::vector<NodoSeleccionado> & salida) const` | Selecciona recursivamente un nodo: lo descarta si está fuera del frustum, lo agrega entero si es hoja o la cámara no alcanza el rango del nivel inferior, y si no desciende a los hijos alcanzados y agrega como cuadrantes del padre los hijos visibles fuera de ese rango. |
| `bool enFrustum(const ParametrosSeleccion & p,int nivel,int x0,int z0) const` | Indica si la caja del nodo está al menos en parte dentro del frustum probando el vértice más interior contra cada plano; devuelve `true` si no se usa frustum. |
| `bool tocaEsfera(int nivel,int x0,int z0,const glm::vec3 & centro,float radio) const` | Indica si la caja del nodo se interseca con la esfera de `centro` y `radio`. |

#### `struct Rendering::Cdlod::QuadtreeTerreno::Limites`

Altura mínima y máxima, en unidades del mundo, de un nodo del quadtree.

#### Funciones libres e internas

| Función | Descripción |
|---|---|
| `void construirGrilla(std::vector<float> & posiciones,std::vector<unsigned int> & indices)` | Genera la grilla común a todos los nodos: (`kCeldasGrilla` + 1)² vértices (x, 0, z) en [0, 1] y sus triángulos con diagonal de (x, z) a (x + 1, z + 1), con los índices agrupados por cuadrante. |
| `void rangoCuadrante(int cuadrante,unsigned int & inicio,unsigned int & cantidad)` | Devuelve en `inicio` y `cantidad` el rango de índices de la grilla para el cuadrante 0 a 3, o la grilla completa para cualquier otro valor. |

### [`Rendering/Terreno/QuadtreeTerreno.cpp`](../../FunshiEngineGL/src/Rendering/Terreno/QuadtreeTerreno.cpp)

#### Funciones libres e internas

| Función | Descripción |
|---|---|
| `bool esPotenciaDeDos(int n)` | Indica si `n` es una potencia de dos positiva. |

### [`Rendering/Terreno/TerrenoRenderer.h`](../../FunshiEngineGL/src/Rendering/Terreno/TerrenoRenderer.h)

#### `class Rendering::TerrenoRenderer`

Dibuja los componentes `Terreno` con CDLOD. Por terreno mantiene en GPU el heightmap R16, la textura en capas de splatmap RGBA8, la máscara de huecos, los arreglos de texturas y normales de las capas y una tabla de datos de capa, junto con su quadtree en CPU; los actualiza solo cuando cambia la revisión correspondiente y usa la iluminación, sombras y niebla de `MeshRenderer`.

| Función | Descripción |
|---|---|
| `TerrenoRenderer()` | Constructor por defecto: sin backend, sin shaders ni terrenos cargados. |
| `~TerrenoRenderer()` | Destructor: llama a `clearCache()` para liberar los recursos de GPU de los terrenos y la malla de la grilla. |
| `TerrenoRenderer(const TerrenoRenderer &) = delete` | Constructor de copia eliminado: `TerrenoRenderer` no se puede copiar. |
| `TerrenoRenderer & operator =(const TerrenoRenderer &) = delete` | Operador de asignación por copia eliminado: `TerrenoRenderer` no se puede copiar. |
| `void setBackend(Backend::IRenderBackend & backend)` | Fija el backend de render con el que se crean las texturas y mallas y se dibuja. |
| `void setGestorShaders(GestorShaders * gestor)` | Fija el gestor del que se obtienen los shaders `terreno` y `terreno_profundidad`. |
| `void setTextureManager(TextureManager * manager)` | Fija el gestor de texturas con el que se cargan las imágenes de las capas. |
| `void iniciarFrame()` | Incrementa el contador de frames y libera los recursos de GPU de los terrenos que llevan más de 120 frames sin dibujarse. Debe llamarse una vez por frame antes de dibujar. |
| `bool dibujar(const Terreno & terreno,const float modelo[16],const float view[16],const float projection[16],MeshRenderer & entorno)` | Sincroniza la GPU con el terreno, selecciona los nodos CDLOD visibles desde la cámara, aplica el entorno de `MeshRenderer` (luces por nodo si corresponde), las texturas y el pincel, y dibuja cada nodo o cuadrante con la grilla compartida. Devuelve `false` si no hay datos, shader o recursos de GPU. Con instanciado en el backend y sin luces por nodo, los nodos consecutivos con el mismo rango de índices van en un dibujo instanciado (`dibujarNodosInstanciados`); si no, uno por uno. |
| `bool dibujarProfundidad(const Terreno & terreno,const float modelo[16],const glm::mat4 & matrizLuz,const glm::vec3 & camaraMundo,bool esCubo,const glm::vec3 & posicionLuz,float alcance)` | Dibuja la profundidad del terreno en el mapa de sombra enlazado con el shader `terreno_profundidad`, seleccionando los nodos con la cámara de la vista y el frustum de `matrizLuz`; en cubos de luz puntual escribe distancia sobre alcance. Devuelve `false` si falta el shader o los datos. Con instanciado en el backend agrupa los nodos igual que `dibujar`. |
| `void setPincel(const Terreno * terreno,const glm::vec3 & centroLocal,float radio,const glm::vec3 & color)` | Fija el anillo del pincel del editor que se dibuja sobre el terreno indicado, con centro en espacio local, radio (0 lo oculta) y color. |
| `std::size_t nodosDibujados() const` | Devuelve la cantidad de nodos seleccionados en la última llamada a `dibujar`. |
| `void clearCache()` | Libera los recursos de GPU de todos los terrenos, las imágenes de capa cacheadas, la lista de texturas fallidas y la malla de la grilla. |
| `bool inicializar()` | Obtiene el shader `terreno` y crea la malla de la grilla CDLOD si todavía no existen. Devuelve `false` si falta el backend o el gestor de shaders o si el shader no se pudo obtener, caso que queda registrado y no se reintenta. |
| `GpuTerreno * sincronizar(const Terreno & terreno)` | Actualiza la copia en GPU del terreno según sus revisiones de alturas, pintura, capas y huecos, subiendo solo la región modificada cuando es posible y reconstruyendo el quadtree si cambian las alturas completas. Devuelve la entrada de GPU, o `nullptr` si no hay heightmap o el quadtree no se pudo construir. |
| `void subirRegion(GpuTerreno & gpu,const Terreno & terreno,MapaTerreno mapa,const RegionTerreno & region)` | Sube a GPU solo el rectángulo modificado del mapa indicado: alturas (y actualiza el quadtree), pintura (convertido a la resolución del splatmap con un texel de margen) o huecos (las celdas con un vértice en la región). |
| `void subirPintura(GpuTerreno & gpu,const Terreno & terreno)` | Sube el splatmap completo a una textura 2D en capas RGBA8 con una capa por cada grupo de cuatro canales, recreándolo si cambió la resolución o la cantidad de grupos. No hace nada si el tamaño de los datos no es consistente. |
| `void subirPinturaRegion(GpuTerreno & gpu,const Terreno & terreno,int x0,int z0,int x1,int z1)` | Sube a cada capa de la textura de splatmap el rectángulo de texels [`x0`, `x1`] x [`z0`, `z1`]. |
| `void subirCapas(GpuTerreno & gpu,const Terreno & terreno)` | Recrea los arreglos de texturas difusas y normales de las capas (sin repetir rutas, remuestreados al lado de la mayor hasta 2048 y con mipmaps) y la tabla de capas de 3 filas RGBA8 con color, índice de textura, tamaño, índice y fuerza de normal y anti-tiling. |
| `std::shared_ptr<const Image> imagenCapa(const std::string & ruta)` | Devuelve la imagen de la textura de capa de esa ruta, cacheada por ruta. Devuelve `nullptr` si la ruta está vacía, no hay gestor de texturas o la carga falló (la ruta se marca como fallida y se registra el error). |
| `void dibujarNodosInstanciados(ShaderProgram & s,const Cdlod::QuadtreeTerreno & quadtree,const std::vector<Cdlod::NodoSeleccionado> & nodos,float rangoBase)` | Dibuja los nodos con el programa en uso: parte la secuencia por rango de índices con `agruparTramosIguales` y dibuja cada tramo de dos o más nodos en un dibujo instanciado, con `uNodo` en la columna 0 y `uMorph` en la columna 1 de la matriz de cada copia; un nodo suelto va con los uniforms. Las copias se rasterizan en el orden de `nodos` y `uInstanciado` queda en 0. |

### [`Rendering/Terreno/TerrenoRendererCapas.cpp`](../../FunshiEngineGL/src/Rendering/Terreno/TerrenoRendererCapas.cpp)

#### Funciones libres e internas

| Función | Descripción |
|---|---|
| `std::vector<std::uint8_t> grupo(const funshi::assets::DatosTerrenoAsset & datos,int g,int x0,int z0,int x1,int z1)` | Extrae del splatmap los canales 4g a 4g+3 del rectángulo [`x0`, `x1`] x [`z0`, `z1`] como píxeles RGBA contiguos. |
| `std::vector<std::uint8_t> remuestrear(const Image & img,int lado)` | Remuestrea con interpolación bilineal una imagen RGBA a `lado` x `lado`, repitiendo los bordes en mosaico; si ya tiene ese tamaño la copia tal cual. |

### [`Rendering/Terreno/TerrenoRendererDetalle.h`](../../FunshiEngineGL/src/Rendering/Terreno/TerrenoRendererDetalle.h)

#### `struct Rendering::TerrenoRenderer::GpuTerreno`

Recursos de GPU de un terreno: texturas de alturas, huecos y tabla de capas, arreglos de splatmap, texturas y normales de capas, resoluciones, revisiones subidas de cada mapa, último frame dibujado y el quadtree CDLOD.

| Función | Descripción |
|---|---|
| `~GpuTerreno()` | Destructor: destruye en el backend las texturas 2D y los arreglos de texturas válidos del terreno. |
| `void subir(Backend::Handle & textura,const Backend::Image2D & img)` | Crea la textura 2D con la imagen si el handle es inválido, o actualiza su contenido si ya existe. |

#### Funciones libres e internas

| Función | Descripción |
|---|---|
| `inline Image2D imagen(int ancho,int alto,const void * pixels,TextureFormat formato,TextureFilter filtro)` | Arma una descripción `Image2D` con el tamaño, los píxeles, el formato y el filtro dados y bordes recortados (`clampToEdge`). |
| `template<typename T> std::vector<T> recorte(const std::vector<T> & origen,int lado,int componentes,int x0,int z0,int ancho,int alto)` | Copia a un vector nuevo el rectángulo de `ancho` x `alto` píxeles que empieza en (`x0`, `z0`) de una imagen de `lado` píxeles por fila y `componentes` valores por píxel. |

## Rendering/Texturas

Contraparte en GPU de las imágenes del motor. `TextureGL` sube una `Image` de CPU como textura 2D a través del backend de render inyectado y la libera al destruirse; el renderer la cachea por identidad de la imagen.

### [`Rendering/Texturas/TextureGL.h`](../../FunshiEngineGL/src/Rendering/Texturas/TextureGL.h)

#### `class TextureGL`

Textura 2D en GPU que posee con RAII un handle opaco de `Rendering::Backend::IRenderBackend`, creado a partir de una `Image` RGBA8 con filtro, modo de borde y mipmaps configurables. No es copiable pero sí movible; el renderer la cachea por identidad de la imagen.

| Función | Descripción |
|---|---|
| `void destroy()` | Destruye la textura en el backend si existe, invalida el handle y pone ancho y alto en 0. |
| `explicit TextureGL(Rendering::Backend::IRenderBackend & backend)` | Construye una textura vacía (sin subir) asociada al backend indicado. |
| `~TextureGL()` | Destruye la textura de GPU si estaba subida. |
| `TextureGL(const TextureGL &) = delete` | Constructor de copia eliminado: `TextureGL` no se puede copiar. |
| `TextureGL & operator =(const TextureGL &) = delete` | Operador de asignación por copia eliminado: `TextureGL` no se puede copiar. |
| `TextureGL(TextureGL && other)` | Constructor de movimiento: toma el backend, el handle y las dimensiones de `other` y lo deja sin textura. |
| `TextureGL & operator =(TextureGL && other)` | Asignación por movimiento: destruye la textura propia, toma el backend, el handle y las dimensiones de `other` y lo deja sin textura. |
| `void upload(const Image & image,Rendering::Backend::TextureFilter filter=Rendering::Backend::TextureFilter::Linear,bool clampToEdge=false,bool generateMipmaps=false)` | Reemplaza la textura actual creando una nueva en el backend con los píxeles de `image`, el filtro, el modo de borde (`clampToEdge`) y la generación de mipmaps indicados. No hace nada si la imagen está vacía; si el backend falla la textura queda sin subir. |
| `bool isUploaded() const` | Devuelve `true` si hay una textura válida en GPU. |
| `int getWidth() const` | Devuelve el ancho de la textura subida, o 0. |
| `int getHeight() const` | Devuelve el alto de la textura subida, o 0. |
| `void bindUnit(int unit) const` | Enlaza la textura en la unidad de textura `unit` a través del backend; no hace nada si no está subida. |

## Rendering/UI

Renderizado de los Canvas de interfaz en modo Cámara y Mundo dentro de la escena 3D. Convierte en CPU los widgets ya posicionados en triángulos texturizados sobre un plano, genera un atlas de glifos SDF a partir de una fuente TTF y dibuja la geometría en lotes de GPU que solo se vuelven a subir cuando cambia.

### [`Rendering/UI/AtlasFuente.h`](../../FunshiEngineGL/src/Rendering/UI/AtlasFuente.h)

#### `class AtlasFuente`

Atlas de glifos de una fuente TTF con campo de distancia con signo (SDF), generado en CPU con un byte por píxel y las medidas de cada glifo. Lo usa el texto de los Canvas en modo Cámara y Mundo, que se ve nítido a cualquier distancia; quien dibuja sube la imagen a la GPU una sola vez.

| Función | Descripción |
|---|---|
| `bool cargar(const std::string & rutaTtf,float tamanoBase=48.0f,int margen=8)` | Lee el archivo TTF de `rutaTtf` y construye el atlas con `cargarDesdeMemoria`. Devuelve `false` si el archivo no se puede leer o no es una fuente válida. |
| `bool cargarDesdeMemoria(const std::vector<unsigned char> & ttf,float tamanoBase=48.0f,int margen=8)` | Construye el atlas a partir de los bytes de una fuente TTF: genera el SDF de cada código de `codigosDelAtlas` presente en la fuente con el tamaño base (mínimo 8) y el margen (mínimo 1), los acomoda en filas sobre una imagen de ancho fijo y alto potencia de dos y calcula las coordenadas de textura. Devuelve `false` si los datos están vacíos o no son una fuente. |
| `bool valido() const` | Indica si el atlas tiene píxeles generados. |
| `const Glifo * glifo(std::uint32_t codigo) const` | Devuelve el glifo del código Unicode indicado o, si la fuente no lo tiene, el de `'?'`; devuelve `nullptr` si tampoco existe. |
| `float tamanoBase() const` | Devuelve la altura de línea en píxeles con la que se generó el atlas. |
| `float ascenso() const` | Devuelve la distancia en píxeles desde la parte superior de la línea hasta la línea base. |
| `int ancho() const` | Devuelve el ancho en píxeles de la imagen del atlas. |
| `int alto() const` | Devuelve el alto en píxeles de la imagen del atlas. |
| `const std::vector<unsigned char> & pixeles() const` | Devuelve los píxeles de la imagen del atlas, un byte de distancia por píxel. |
| `std::vector<std::uint32_t> codigos() const` | Devuelve los códigos Unicode presentes en el atlas, ordenados de menor a mayor. |
| `float anchoTexto(const std::string & textoUtf8,float tamano) const` | Devuelve el ancho en píxeles de la primera línea del texto UTF-8 dibujado con el tamaño `tamano`, sumando los avances de sus glifos escalados. |
| `static std::uint32_t siguienteCodigo(const std::string & texto,std::size_t & i)` | Decodifica el siguiente código Unicode del texto UTF-8 a partir de la posición `i` y avanza `i`; devuelve U+FFFD ante un byte inicial inválido, una secuencia truncada o un byte de continuación incorrecto. |

#### `struct AtlasFuente::Glifo`

Medidas de un glifo en píxeles del tamaño base: avance de la pluma, caja relativa a la línea base con la Y hacia abajo (incluido el margen del SDF), coordenadas de textura en el atlas y si es visible (los espacios no tienen píxeles).

### [`Rendering/UI/AtlasFuente.cpp`](../../FunshiEngineGL/src/Rendering/UI/AtlasFuente.cpp)

#### `struct AtlasFuente::cargarDesdeMemoria::Mapa`

Estructura local de `cargarDesdeMemoria` con el SDF generado de un glifo: código Unicode, tamaño, desplazamientos y puntero a los píxeles devueltos por stb_truetype.

#### `struct AtlasFuente::cargarDesdeMemoria::Lugar`

Estructura local de `cargarDesdeMemoria` con la posición (x, y) en píxeles de un glifo dentro de la imagen del atlas.

#### Funciones libres e internas

| Función | Descripción |
|---|---|
| `std::vector<std::uint32_t> codigosDelAtlas()` | Devuelve la lista de códigos Unicode que se incluyen en el atlas: ASCII imprimible (0x20–0x7E), Latin-1 (0xA0–0xFF) y algunos signos tipográficos (comillas, guiones, puntos suspensivos, viñeta y euro). |

### [`Rendering/UI/CanvasRenderer3D.h`](../../FunshiEngineGL/src/Rendering/UI/CanvasRenderer3D.h)

#### `class Rendering::CanvasRenderer3D`

Renderer de los Canvas en modo Cámara y Mundo dentro de la escena 3D. Sube la geometría de `GeometriaCanvas` a lotes del backend con el formato de partículas, uno por tramo, conserva los lotes de cada Canvas entre frames y solo los actualiza cuando cambian; dibuja con mezcla alfa y prueba de profundidad sin escribir profundidad, usando el shader `ui3d`.

| Función | Descripción |
|---|---|
| `CanvasRenderer3D()` | Constructor por defecto. |
| `~CanvasRenderer3D()` | Destructor: libera todos los recursos de GPU llamando a `destruir`. |
| `CanvasRenderer3D(const CanvasRenderer3D &) = delete` | Constructor de copia eliminado: `CanvasRenderer3D` no se puede copiar. |
| `CanvasRenderer3D & operator =(const CanvasRenderer3D &) = delete` | Operador de asignación por copia eliminado: `CanvasRenderer3D` no se puede copiar. |
| `void setBackend(Backend::IRenderBackend & backend)` | Asigna el backend de render con el que se crean, actualizan y dibujan los lotes y texturas. |
| `void setGestorShaders(GestorShaders * gestor)` | Asigna el gestor de shaders del que se obtiene el shader `ui3d`. |
| `void setTextureManager(TextureManager * manager)` | Asigna el gestor de texturas del que se cargan las imágenes de los widgets. |
| `const AtlasFuente * atlas()` | Devuelve el atlas de texto, que construye la primera vez con la fuente Noto Sans del motor; devuelve `nullptr` si no encontró la fuente o no pudo generarlo. |
| `void dibujar(const void * clave,const void * vista,const std::vector<GeometriaCanvas::Tramo> & tramos,const float view[16],const float projection[16])` | Dibuja los tramos de un Canvas identificado por el par (`clave`, `vista`): reutiliza o crea un lote por tramo, vuelve a subir solo los que cambiaron, libera los sobrantes y dibuja cada tramo con el modo de color, imagen o texto, enlazando la textura correspondiente. Modifica el estado de mezcla y de escritura de profundidad y lo restaura al terminar. |
| `void finFrame()` | Cierra el frame: libera los lotes de los Canvas que llevan más de `kFramesSinUso` frames sin dibujarse e incrementa el contador de frames. |
| `void limpiarEscena()` | Libera los lotes de todos los Canvas y vacía la caché de imágenes y la lista de imágenes fallidas, conservando el shader y el atlas de la fuente. |
| `void destruir()` | Libera todos los lotes, la caché de imágenes, la textura del atlas y el shader. |
| `bool inicializar()` | Obtiene el shader `ui3d` del gestor de shaders la primera vez. Devuelve `true` si el shader está disponible y `false` si falta el backend o el gestor, o si la obtención falló, en cuyo caso no vuelve a intentarlo. |
| `bool enlazarImagen(const std::string & ruta)` | Carga la imagen de `ruta` con el gestor de texturas, la sube a GPU la primera vez (en caché por instancia de imagen) y la enlaza en la unidad 0. Devuelve `false` si la ruta está vacía, faltan dependencias o la carga falla; una imagen fallida no se vuelve a intentar. |
| `bool enlazarAtlas()` | Crea la primera vez la textura R8 del atlas de texto en el backend y la enlaza en la unidad 0. Devuelve `false` si no hay atlas, no hay backend o no se pudo crear la textura. |
| `void liberar(Entrada & entrada)` | Destruye en el backend los lotes de la entrada indicada y vacía su lista. |

#### `struct Rendering::CanvasRenderer3D::Lote`

Lote de GPU de un tramo: handle del backend, cantidad de vértices y copia de los datos subidos, usada para detectar cambios.

#### `struct Rendering::CanvasRenderer3D::Entrada`

Lotes de un Canvas junto con el número del último frame en que se dibujó.

### [`Rendering/UI/GeometriaCanvas.h`](../../FunshiEngineGL/src/Rendering/UI/GeometriaCanvas.h)

#### `enum GeometriaCanvas::TipoTramo`

Estado de dibujo de un tramo de geometría del Canvas: `Color` (color plano), `Imagen` (textura de un archivo) o `Texto` (atlas de glifos).

#### `struct GeometriaCanvas::Tramo`

Secuencia de triángulos de un Canvas que se dibujan seguidos con el mismo estado: tipo de tramo, ruta de la imagen (solo para `Imagen`) y vértices de 9 floats (posición, coordenadas de textura y color RGBA).

| Función | Descripción |
|---|---|
| `std::size_t cantidadVertices() const` | Devuelve la cantidad de vértices del tramo (floats divididos por 9). |

#### Funciones libres e internas

| Función | Descripción |
|---|---|
| `std::vector<Tramo> construir(const LienzoUI & lienzo,const SistemaUI * sistema,const PlanoCanvas & plano,const AtlasFuente * atlas)` | Construye los tramos de geometría del lienzo, que ya tiene su layout calculado, sobre el plano dado: paneles como rectángulos, imágenes, etiquetas y botones con el color según el estado del ratón que aporta `sistema` (puede ser nulo). Sin atlas válido no genera texto; devuelve una lista vacía si el plano no es válido. |
| `std::vector<std::string> lineas(const std::string & texto,float tamano,float anchoMaximo,const AtlasFuente & atlas)` | Divide el texto en líneas por los saltos de línea y, si `anchoMaximo` es positivo, ajusta cada párrafo palabra por palabra para no superar ese ancho; una palabra más larga que el ancho queda sola en su línea. |

### [`Rendering/UI/GeometriaCanvas.cpp`](../../FunshiEngineGL/src/Rendering/UI/GeometriaCanvas.cpp)

#### `class GeometriaCanvas::(anónimo)::Constructor`

Acumulador interno de tramos de geometría: agrega quads al último tramo si tiene el mismo tipo y textura, o abre uno nuevo, proyectando las coordenadas en píxeles del Canvas sobre su plano.

| Función | Descripción |
|---|---|
| `explicit Constructor(const PlanoCanvas & plano)` | Constructor: guarda una referencia al plano del Canvas sobre el que se proyectan los quads. |
| `void tramo(TipoTramo tipo,const std::string & ruta=std::string ())` | Abre un tramo nuevo con el tipo y la ruta de textura indicados, salvo que el último tramo ya tenga el mismo tipo y la misma ruta. |
| `void quad(float x0,float y0,float x1,float y1,float u0,float v0,float u1,float v1,const ColorUI & c)` | Agrega al tramo actual los dos triángulos del rectángulo (`x0`, `y0`)–(`x1`, `y1`) en píxeles del Canvas, proyectado sobre el plano, con las coordenadas de textura dadas y el color `c`. Ignora rectángulos vacíos o colores totalmente transparentes. |
| `std::vector<Tramo> tomar()` | Elimina los tramos sin vértices y devuelve la lista de tramos acumulada, moviéndola fuera del constructor. |
| `void vertice(const glm::vec3 & p,float u,float v,const ColorUI & c)` | Agrega al tramo actual un vértice de 9 floats: posición, coordenadas de textura y color RGBA. |

#### Funciones libres e internas

| Función | Descripción |
|---|---|
| `ColorUI multiplicarAlfa(ColorUI c)` | Devuelve una copia del color con sus cuatro componentes RGBA recortadas a [0, 1]. |
| `void texto(Constructor & c,const AtlasFuente & atlas,const WidgetUI & w,const RectUI & r,bool esBoton)` | Genera los quads de texto de un widget sobre el atlas: divide el texto en líneas con ajuste opcional al ancho, alinea el bloque en el rectángulo según el tipo (botón o etiqueta), la alineación horizontal y el centrado vertical, y agrega un quad por glifo visible en un tramo de texto. |
| `void imagen(Constructor & c,const std::string & ruta,const RectUI & r,const ColorUI & color)` | Agrega en un tramo de imagen con la ruta indicada un quad que cubre el rectángulo con las coordenadas de textura invertidas en vertical y el color dado. |
| `void rectangulo(Constructor & c,const RectUI & r,const ColorUI & color)` | Agrega en un tramo de color plano un quad que cubre el rectángulo con el color dado. |
