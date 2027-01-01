# API Reference — Rendering

[Español](Rendering.md) · **English** · [Português](Rendering.pt.md) · [Русский](Rendering.ru.md) · [Deutsch](Rendering.de.md) · [日本語](Rendering.ja.md)

Each file of `FunshiEngineGL/src/` is listed with its classes, structs, unions and enums; under each type, a table lists all of its member functions. Functions that do not belong to a type (free, namespace-level or file-internal) are listed at the end of each file.

## Rendering/Backend

The engine's graphics abstraction layer. `IRenderBackend` defines the contract through opaque handles for meshes, line and particle batches, 2D textures, arrays and cubemaps, shader programs and uniforms, render targets, shadow maps, pixel readback and pipeline state; `OpenGL3Backend` implements it on OpenGL 3.3 core or OpenGL ES 3 with functions loaded by pointer, `CapacidadesGrafico` describes the optional features of the actual context, and `CacheEstadoGL` records the GL state that changes on every draw to avoid repeated calls.

### [`Rendering/Backend/CacheEstadoGL.h`](../../FunshiEngineGL/src/Rendering/Backend/CacheEstadoGL.h)

#### `class Rendering::Backend::CacheEstadoGL`

Copy of the OpenGL state that the backend changes on every draw: program in use, blending and its function, depth test and mask, polygon offset, active texture unit and the texture bound to each (unit, target) of the first 32 units. It does not call GL: each method receives the value to set, records it and returns `true` only if it differs from the recorded one or that one is unknown, i.e. when the GL call is needed. It is only valid if every change of that state goes through it; it is invalidated after code that touches GL on its own or on a new context.

| Function | Description |
|---|---|
| `CacheEstadoGL()` | Builds the copy with all state unknown. |
| `void invalidar()` | Forgets all recorded state, including the active unit and the textures: the next call for each state returns `true`. |
| `bool programa(std::uint32_t nombre)` | Records the program in use (`glUseProgram`); returns `true` if it changed. |
| `void programaBorrado(std::uint32_t nombre)` | If `nombre` is the recorded program, makes it unknown (GL may reuse the name). |
| `bool mezcla(bool activa)` | Records whether `GL_BLEND` is enabled; returns `true` if it changed. |
| `bool funcionMezcla(int modo)` | Records the blend function, identified by the backend blend mode; returns `true` if it changed. |
| `bool pruebaProfundidad(bool activa)` | Records whether `GL_DEPTH_TEST` is enabled; returns `true` if it changed. |
| `bool mascaraProfundidad(bool escribe)` | Records the `glDepthMask` value; returns `true` if it changed. |
| `bool desplazamiento(bool activo)` | Records whether `GL_POLYGON_OFFSET_FILL` is enabled; returns `true` if it changed. |
| `bool valoresDesplazamiento(float factor,float unidades)` | Records the `glPolygonOffset` factor and units; returns `true` if either changed. |
| `bool unidadActiva(int unidad)` | Records the active texture unit (`glActiveTexture`); returns `true` if it changed. |
| `bool textura(ObjetivoTextura objetivo,std::uint32_t nombre)` | Records the texture bound to the target of the active unit (`glBindTexture`), also for the creations and uploads that bind on it; returns `true` if it changed. With the active unit unknown or outside the recorded ones it returns `true` without recording. |
| `void texturaBorrada(std::uint32_t nombre)` | Makes unknown the units and targets that had texture `nombre` bound. |
| `static bool cambiarBool(int & anotado,bool valor)` | Records a boolean state and returns `true` if it differed from the recorded one. |

#### `enum Rendering::Backend::CacheEstadoGL::ObjetivoTextura`

Binding target of a texture inside a unit: `Textura2D`, `Cubo` or `Arreglo2D`; each one is recorded separately.

### [`Rendering/Backend/CapacidadesGrafico.h`](../../FunshiEngineGL/src/Rendering/Backend/CapacidadesGrafico.h)

#### `struct Rendering::CapacidadesGrafico`

Actual capabilities of the graphics context: major and minor version, whether it is OpenGL ES, and whether there are compute shaders, indirect drawing, multi-range drawing, and asynchronous readback with fences and PBOs. Without a context all fields stay at `false`/0; it is used to choose optional render paths and in the statistics.

### [`Rendering/Backend/GLFuncs.h`](../../FunshiEngineGL/src/Rendering/Backend/GLFuncs.h)

#### Free and internal functions

| Function | Description |
|---|---|
| `template<typename T> inline void cargarFuncion(const char * nombre,T & destino)` | If the `destino` pointer is null, resolves it by name with `eglGetProcAddress` on OpenGL ES or `glfwGetProcAddress` on desktop. |
| `inline bool init()` | Resolves the pointers of the OpenGL functions the backend uses (direct assignment on OpenGL ES, load by name on desktop) and returns `true` only if all the mandatory ones were resolved; the result is stored in `inicializado`. |
| `inline bool available()` | Indicates whether the last loading of OpenGL functions resolved all the mandatory ones. |
| `inline bool instanciadoDisponible()` | Indicates whether the instanced drawing functions are available (attribute divisor, instanced drawing and disabling attributes). |
| `inline bool lecturaAsincronaDisponible()` | Indicates whether the asynchronous readback functions are available (fences and buffer mapping). |

### [`Rendering/Backend/IRenderBackend.h`](../../FunshiEngineGL/src/Rendering/Backend/IRenderBackend.h)

#### `struct Rendering::Backend::MeshData`

CPU geometry to upload to the GPU: pointers and counts of vertices, normals, UVs, tangents, bitangents, indices and, optionally, bone identifiers and weights (4 floats per vertex) for skinning.

#### `enum Rendering::Backend::TextureFilter`

2D texture sampling filter: `Linear` (smoothed, default) or `Nearest` (sharp edges for pixel art).

#### `enum Rendering::Backend::TextureFormat`

Pixel format of a 2D image: `RGBA8` (4 bytes, color), `R8` (1 byte, masks) or `R16` (one `uint16_t`, heights that the shader reads in [0, 1]).

#### `struct Rendering::Backend::Image2D`

CPU image for creating or updating 2D textures: width, height, pointer to the pixels, format, whether mipmaps are generated, filter, and whether it clamps to the edge.

#### `enum Rendering::Backend::DepthFunc`

Depth comparison function exposed by the interface: `Less` (the pipeline base) or `LessEqual` (accepts fragments on the far plane, used for the Skybox background).

#### `enum Rendering::Backend::BlendMode`

Blend mode of a batch: `Alpha` (normal blending with what is underneath) or `Additive` (adds the color).

#### `class Rendering::Backend::IRenderBackend`

Graphics backend contract: creates and destroys GPU resources through opaque handles (meshes, line and particle batches, 2D textures, arrays, cubemaps, programs, render targets and depth targets), draws with the programmable pipeline and controls the framebuffer state. It is implemented by `OpenGL3Backend`; engine consumers do not use the graphics API directly.

| Function | Description |
|---|---|
| `virtual ~IRenderBackend() = default` | Default virtual destructor. |
| `virtual bool init() = 0` | Pure virtual method: loads the graphics API functions and returns `false` if the modern pipeline is not available. |
| `virtual bool available() const = 0` | Pure virtual method: indicates whether the backend ended up initialized and usable. |
| `virtual void shutdown()` | Releases the backend's internal resources while the graphics context is still alive; the default implementation does nothing. |
| `virtual Handle createMesh(const MeshData & data) = 0` | Pure virtual method: uploads the geometry from `data` to the GPU and returns the mesh handle. |
| `virtual void destroyMesh(Handle mesh) = 0` | Pure virtual method: releases the mesh of the given handle. |
| `virtual void drawMesh(Handle mesh,unsigned int firstIndex,unsigned int indexCount) = 0` | Pure virtual method: draws `indexCount` indices of the mesh starting at `firstIndex`. |
| `virtual void drawMeshRangos(Handle mesh,const unsigned int * inicios,const unsigned int * cantidades,unsigned int rangos)` | Draws several index ranges of the same mesh; the default implementation calls `drawMesh` once per range. |
| `virtual bool soportaInstanciado() const` | Indicates whether the backend supports instanced drawing; returns `false` by default. |
| `virtual CapacidadesGrafico capacidades() const` | Returns the actual capabilities of the graphics context; by default all off. |
| `virtual void drawMeshInstanced(Handle,const float *,unsigned int,unsigned int,unsigned int)` | Draws `cantidad` instances of a mesh range with the given model matrices (16 floats per instance); the default implementation does nothing. |
| `virtual Handle createLineBatch(const float * vertices,std::size_t vertexCount) = 0` | Pure virtual method: creates a line batch with the vertices expanded by `LineBuilder` (12 floats per vertex) and returns its handle. |
| `virtual void destroyLineBatch(Handle batch) = 0` | Pure virtual method: releases the line batch. |
| `virtual void updateLineBatch(Handle batch,const float * vertices,std::size_t vertexCount) = 0` | Pure virtual method: re-uploads the vertices of the existing line batch. |
| `virtual void drawLineBatch(Handle batch,unsigned int vertexCount) = 0` | Pure virtual method: draws `vertexCount` vertices of the line batch as triangles. |
| `virtual Handle createParticulasBatch(const float * vertices,std::size_t vertexCount) = 0` | Pure virtual method: creates a particle batch with the vertices from `ParticulasBuilder` (9 floats per vertex: position, UV and RGBA) and returns its handle. |
| `virtual void destroyParticulasBatch(Handle batch) = 0` | Pure virtual method: releases the particle batch. |
| `virtual void updateParticulasBatch(Handle batch,const float * vertices,std::size_t vertexCount) = 0` | Pure virtual method: re-uploads the vertices of the existing particle batch. |
| `virtual void drawParticulasBatch(Handle batch,unsigned int vertexCount) = 0` | Pure virtual method: draws `vertexCount` vertices of the particle batch as triangles. |
| `virtual Handle createTexture2D(const Image2D & image) = 0` | Pure virtual method: creates a 2D texture from the image and returns its handle. |
| `virtual void destroyTexture2D(Handle texture) = 0` | Pure virtual method: releases the 2D texture. |
| `virtual void bindTexture2D(Handle texture,int unit) = 0` | Pure virtual method: binds the 2D texture to texture unit `unit`. |
| `virtual void updateTexture2D(Handle texture,const Image2D & image) = 0` | Pure virtual method: rewrites the contents of a 2D texture; if the dimensions match it uploads the pixels without reallocating storage, and if they change it reallocates it. |
| `virtual void updateTexture2DRegion(Handle texture,int x,int y,const Image2D & image) = 0` | Pure virtual method: rewrites a rectangle of a 2D texture starting at (`x`, `y`) with the image's pixels in the texture's format. |
| `virtual Handle createTexture2DArray(const DescArregloTexturas2D &)` | Creates an empty 2D texture array according to the descriptor; the default implementation returns `kInvalidHandle`. |
| `virtual void destroyTexture2DArray(Handle)` | Releases a 2D texture array; the default implementation does nothing. |
| `virtual void bindTexture2DArray(Handle,int)` | Binds a 2D texture array to a texture unit; the default implementation does nothing. |
| `virtual void updateTexture2DArray(Handle,int,int,int,const Image2D &)` | Writes a rectangle of one array layer with the image's pixels; the default implementation does nothing. |
| `virtual void generateMipmaps2DArray(Handle)` | Regenerates the mipmap chain of an array created with mipmaps; the default implementation does nothing. |
| `virtual Handle createTextureCube(const ImageCube & image) = 0` | Pure virtual method: creates a cubemap texture from the six faces and returns its handle. |
| `virtual void destroyTextureCube(Handle texture) = 0` | Pure virtual method: releases the cubemap texture. |
| `virtual void bindTextureCube(Handle texture,int unit) = 0` | Pure virtual method: binds the cubemap texture to texture unit `unit`. |
| `virtual Handle createProgram(const char * vertexSource,const char * fragmentSource) = 0` | Pure virtual method: compiles and links a shader program from the vertex and fragment sources and returns its handle; may throw a backend-specific exception on failure. |
| `virtual void destroyProgram(Handle program) = 0` | Pure virtual method: releases the shader program. |
| `virtual void useProgram(Handle program) = 0` | Pure virtual method: activates the shader program. |
| `virtual int uniformLocation(Handle program,const char * name) = 0` | Pure virtual method: returns the location of uniform `name` in the program. |
| `virtual void setUniformMat4(int location,const glm::mat4 & value) = 0` | Pure virtual method: uploads a 4x4 matrix to the uniform at the given location. |
| `virtual void setUniformMat4Array(int location,const glm::mat4 * values,int count)` | Uploads an array of `count` 4x4 matrices; the default implementation uploads only the first one. |
| `virtual void setUniformMat3(int location,const glm::mat3 & value) = 0` | Pure virtual method: uploads a 3x3 matrix to the uniform. |
| `virtual void setUniformVec2(int,float,float)` | Uploads a `vec2` to the uniform; the default implementation does nothing. |
| `virtual void setUniformVec3(int location,const glm::vec3 & value) = 0` | Pure virtual method: uploads a `vec3` to the uniform. |
| `virtual void setUniformVec4(int location,const float * value) = 0` | Pure virtual method: uploads a `vec4` (four floats) to the uniform. |
| `virtual void setUniformFloat(int location,float value) = 0` | Pure virtual method: uploads a float to the uniform. |
| `virtual void setUniformInt(int location,int value) = 0` | Pure virtual method: uploads an integer to the uniform. |
| `virtual Handle createRenderTarget(int width,int height) = 0` | Pure virtual method: creates a render target with a color texture of `width` by `height` and returns its handle. |
| `virtual void destroyRenderTarget(Handle target) = 0` | Pure virtual method: releases the render target. |
| `virtual void bindRenderTarget(Handle target) = 0` | Pure virtual method: binds the render target as the destination framebuffer. |
| `virtual void bindDefaultFramebuffer() = 0` | Pure virtual method: binds the window's default framebuffer. |
| `virtual Handle renderTargetColorTexture(Handle target) const = 0` | Pure virtual method: returns the handle of the render target's color texture. |
| `virtual Handle renderTargetDepthTexture(Handle) const` | Returns the handle of the render target's depth texture; `kInvalidHandle` by default. |
| `virtual std::uint64_t iniciarLecturaColor(Handle,int,int)` | Starts the asynchronous copy of a render target's color to memory without waiting for the GPU and returns an increasing copy number, or 0 if it is not possible; the default implementation returns 0. |
| `virtual bool tomarLecturaColor(std::vector<std::uint8_t> &,int &,int &,std::uint64_t &)` | If any asynchronous copy finished, leaves the most recent one in `rgba` with its size and copy number and returns `true` without waiting; the default implementation returns `false`. |
| `virtual Handle createDepthTarget(int size) = 0` | Pure virtual method: creates a square depth target of side `size` (shadow map) and returns its handle. |
| `virtual Handle createDepthTargetCubo(int size) = 0` | Pure virtual method: creates a cubemap depth target of side `size` with one framebuffer per face for point lights. |
| `virtual void bindDepthTargetCuboFace(Handle fbo,int cara) = 0` | Pure virtual method: binds the framebuffer of the depth cubemap and attaches face `cara` (0 to 5) as the destination. |
| `virtual void destroyDepthTarget(Handle target) = 0` | Pure virtual method: releases the depth target. |
| `virtual void bindDepthTarget(Handle target) = 0` | Pure virtual method: binds the depth target as the destination and adjusts the viewport to its side length. |
| `virtual Handle depthTargetTexture(Handle target) const = 0` | Pure virtual method: returns the handle of the target's depth texture. |
| `virtual bool soportaCopiaProfundidad() const` | Indicates whether the backend can copy depth buffers between targets; `false` by default. |
| `virtual bool copyDepthTarget(Handle,Handle,int=-1)` | Copies the depth between two targets of the same size (negative face for 2D or 0 to 5 for a cubemap) and leaves the target bound; the default implementation returns `false`. |
| `virtual void * imguiTextureId(Handle texture) const = 0` | Pure virtual method: returns the texture handle as an opaque descriptor for `ImGui::Image`. |
| `virtual void setViewport(int x,int y,int width,int height) = 0` | Pure virtual method: sets the viewport of the current framebuffer. |
| `virtual void clearScreen(const float color[3]) = 0` | Pure virtual method: clears the color and depth of the current framebuffer with the given color. |
| `virtual void clearScreenRgba(const float color[4])` | Clears the framebuffer with an RGBA color; the default implementation delegates to `clearScreen`. |
| `virtual void clearDepth()` | Clears only the depth buffer; the default implementation does nothing. |
| `virtual void applyBaseState() = 0` | Pure virtual method: applies the base state of the newly created context (depth testing and multisampling). |
| `virtual void invalidarEstadoCacheado()` | Forgets the state the backend has recorded to avoid repeated calls (program, blending, depth, textures per unit); called after code that changes the state without going through the backend, such as ImGui drawing. The default implementation does nothing. |
| `virtual void setClearColor(const float color[3]) = 0` | Pure virtual method: sets the framebuffer clear color. |
| `virtual const char * diagnosticoGPU() const = 0` | Pure virtual method: returns a text with the GPU and context information for the startup logs. |
| `virtual void setBlendEnabled(bool enabled) = 0` | Pure virtual method: enables or disables framebuffer blending. |
| `virtual void setBlendMode(BlendMode mode) = 0` | Pure virtual method: sets the blend mode, which is kept when blending is re-enabled. |
| `virtual void setDepthTestEnabled(bool enabled) = 0` | Pure virtual method: enables or disables the depth test. |
| `virtual void setDepthMask(bool enabled) = 0` | Pure virtual method: enables or disables writing to the depth buffer. |
| `virtual void setPolygonOffset(bool,float=0.0f,float=0.0f)` | Enables or disables per-polygon depth bias with the given factor and units; the default implementation does nothing. |
| `virtual void setDepthFunc(DepthFunc func) = 0` | Pure virtual method: sets the depth comparison function. |
| `virtual bool supportsWireframe() const` | Indicates whether the backend supports wireframe drawing; `false` by default. |
| `virtual void setWireframeEnabled(bool)` | Enables or disables wireframe drawing; the default implementation does nothing. |
| `virtual void setDescarteCarasTraseras(bool)` | Enables or disables back-face culling; the default implementation does nothing. |
| `virtual void setFrenteHorario(bool)` | Sets the triangle front-face winding (clockwise if `horario` is true); the default implementation does nothing. |
| `virtual bool readWindowPixels(int,int,std::vector<unsigned char> &)` | Reads the default framebuffer in RGBA8 with row 0 at the bottom; the default implementation returns `false`. |
| `virtual void drawFullscreenTriangle() = 0` | Pure virtual method: draws a triangle covering the viewport with the program in use, without vertex attributes. |

#### `struct Rendering::Backend::IRenderBackend::DescArregloTexturas2D`

Descriptor of a 2D texture array: width, height, layer count, format, filter, whether it generates mipmaps, and whether it clamps to the edge.

#### `struct Rendering::Backend::IRenderBackend::ImageCube`

RGBA8 images of the six faces of a cubemap (+X, -X, +Y, -Y, +Z, -Z) with common dimensions and an option to generate mipmaps.

#### Free and internal functions

| Function | Description |
|---|---|
| `int bytesPorPixel(TextureFormat formato)` | Returns the bytes per pixel of the format: 4 for `RGBA8`, 2 for `R16` and 1 for `R8`. |
| `IRenderBackend & activeBackend()` | Returns the process's active graphics backend: a static `OpenGL3Backend` instance created on first use. |
| `void registrarCapacidadesGrafico()` | Queries the capabilities of the active backend, stores them in the global statistics and prints a summary to standard output; requires a created graphics context. |

### [`Rendering/Backend/OpenGL3Backend.h`](../../FunshiEngineGL/src/Rendering/Backend/OpenGL3Backend.h)

#### `class Rendering::Backend::OpenGL3Backend`

`IRenderBackend` implementation on top of OpenGL 3.3 core or OpenGL ES 3. Translates handles into the actual GL names, keeps tables of meshes, batches, render targets, depth targets, textures and arrays with their sizes, records in a `CacheEstadoGL` the program, blending, depth, polygon offset and textures per unit (in addition to the face state) so that it calls GL only when they change, and manages the instance VBO, the fullscreen VAO and the asynchronous color readbacks.

| Function | Description |
|---|---|
| `bool init() override` | Invalidates the recorded state, loads the OpenGL functions with `GLFuncs::init` and, if it succeeded, the framebuffer ones too; returns the result of the main load. |
| `bool available() const override` | Returns `GLFuncs::available()`. |
| `void shutdown() override` | Releases the instance VBO and the fullscreen VAO if they exist. |
| `Handle createMesh(const MeshData & data) override` | Creates a VAO with up to eight buffers: positions (attribute 0, mandatory), normals (1), UV (2), tangents and bitangents (3 and 4), bone identifiers and weights (5 and 6) and indices. Optional attributes are uploaded only if there is one per vertex; returns the VAO as a handle, or `kInvalidHandle` if data is missing or the upload fails. |
| `void destroyMesh(Handle mesh) override` | Deletes the VAO and the eight buffers of the mesh and removes it from the table; ignores invalid or unknown handles. |
| `void drawMesh(Handle mesh,unsigned int firstIndex,unsigned int indexCount) override` | Binds the mesh's VAO and index buffer and draws `indexCount` indices as triangles starting at `firstIndex`, recording the draw in the statistics. In debug builds it warns if there is no active program or if GL reports an error. |
| `bool soportaInstanciado() const override` | Returns `GLFuncs::instanciadoDisponible()`. |
| `CapacidadesGrafico capacidades() const override` | Queries the context version and deduces the capabilities: on OpenGL ES, compute and indirect drawing from 3.1 and no multi-draw; on desktop, compute from 4.3, indirect drawing from 4.0, and multi-draw if `glMultiDrawElements` was loaded. Without a context it returns all capabilities off. |
| `std::uint64_t iniciarLecturaColor(Handle target,int ancho,int alto) override` | Reads the render target's color into a free PBO (out of three) without waiting for the GPU, places a fence and returns the copy number, or 0 if the parameters are not valid, there is no asynchronous readback or all three copies are busy. Restores the previous read framebuffer. |
| `bool tomarLecturaColor(std::vector<std::uint8_t> & rgba,int & ancho,int & alto,std::uint64_t & copia) override` | Looks without blocking for the most recent finished copy, releases the older ones, maps its PBO and copies the pixels into `rgba` with its size and copy number. Returns `false` if none has finished or mapping fails. |
| `void drawMeshRangos(Handle mesh,const unsigned int * inicios,const unsigned int * cantidades,unsigned int rangos) override` | Draws several index ranges of the mesh with a single call to `glMultiDrawElements`; if there is a single range, that function is not available or the mesh does not exist, it delegates to the default implementation. |
| `void drawMeshInstanced(Handle mesh,const float * modelos,unsigned int cantidad,unsigned int firstIndex,unsigned int indexCount) override` | Uploads the model matrices to the instance VBO, configures them as attributes 7 to 10 with divisor 1 and draws `cantidad` instances of the range with `glDrawElementsInstanced`; when finished it leaves the VAO without instance attributes. Does nothing if support, data or the mesh is missing. |
| `Handle createLineBatch(const float * vertices,std::size_t vertexCount) override` | Creates a VAO with a single interleaved VBO in the `LineBuilder` format (start, end, side, advance and color in attributes 0 to 4) and returns the VAO as a handle, or `kInvalidHandle` if there are no vertices. |
| `void destroyLineBatch(Handle batch) override` | Deletes the VAO and VBO of the line batch and removes it from the table. |
| `void updateLineBatch(Handle batch,const float * vertices,std::size_t vertexCount) override` | Re-uploads the line batch vertices with `glBufferData` in dynamic mode; ignores unknown handles or empty data. |
| `void drawLineBatch(Handle batch,unsigned int vertexCount) override` | Draws `vertexCount` vertices of the line batch as triangles and records the draw in the statistics. |
| `Handle createParticulasBatch(const float * vertices,std::size_t vertexCount) override` | Creates a VAO with a single interleaved VBO in the `ParticulasBuilder` format (position, UV and color in attributes 0 to 2) and returns the VAO as a handle, or `kInvalidHandle` if there are no vertices. |
| `void destroyParticulasBatch(Handle batch) override` | Deletes the VAO and VBO of the particle batch and removes it from the table. |
| `void updateParticulasBatch(Handle batch,const float * vertices,std::size_t vertexCount) override` | Re-uploads the particle batch vertices with `glBufferData` in dynamic mode; ignores unknown handles or empty data. |
| `void drawParticulasBatch(Handle batch,unsigned int vertexCount) override` | Draws `vertexCount` vertices of the particle batch as triangles and records the draw in the statistics. |
| `Handle createTexture2D(const Image2D & image) override` | Creates a 2D texture with the image's format, filter and wrap mode (nearest filtering forces clamp to edge), generates mipmaps if requested and available, and records its size (on OpenGL ES it converts `R16` to floats). Returns the texture name as a handle, or `kInvalidHandle` if the image is not valid. |
| `void destroyTexture2D(Handle texture) override` | Deletes the 2D texture and its size record; the units that had it bound become unknown in the state cache. |
| `void bindTexture2D(Handle texture,int unit) override` | Activates unit `unit` and binds the 2D texture (or unbinds it if the handle is invalid); each GL call is made only if the active unit or the texture recorded on that unit changes. |
| `void updateTexture2D(Handle texture,const Image2D & image) override` | Rewrites the whole texture with `glTexSubImage2D` if the registered size and format match; otherwise, reallocates the storage with `glTexImage2D` and updates the record. Ignores invalid handles or images. |
| `Handle createTexture2DArray(const DescArregloTexturas2D & desc) override` | Creates an empty `GL_TEXTURE_2D_ARRAY` with the descriptor's dimensions, layers, format, filter and wrap mode and records its data. Returns `kInvalidHandle` if the descriptor is not valid, 3D functions are missing or GL reports an error. |
| `void destroyTexture2DArray(Handle texture) override` | Deletes the texture array and its record; the units that had it bound become unknown in the state cache. |
| `void bindTexture2DArray(Handle texture,int unit) override` | Activates unit `unit` and binds the texture array (or unbinds it if the handle is invalid); each GL call is made only if the active unit or the array recorded on that unit changes. |
| `void updateTexture2DArray(Handle texture,int capa,int x,int y,const Image2D & image) override` | Writes a rectangle of layer `capa` of the array with `glTexSubImage3D`; does nothing if the region or the layer falls outside the array, the format does not match or functions are missing. |
| `void generateMipmaps2DArray(Handle texture) override` | Regenerates the array's mipmaps if it was created with mipmaps and the function is available. |
| `void updateTexture2DRegion(Handle texture,int x,int y,const Image2D & image) override` | Writes a rectangle of the 2D texture with `glTexSubImage2D`; does nothing if the region does not fit in the registered texture or the format does not match. |
| `Handle createTextureCube(const ImageCube & image) override` | Creates an RGBA8 cubemap texture with the six faces, linear filtering, clamp to edge and optional mipmaps. Returns `kInvalidHandle` if the dimensions are not valid or any face is missing. |
| `void destroyTextureCube(Handle texture) override` | Deletes the cubemap texture; the units that had it bound become unknown in the state cache. |
| `void bindTextureCube(Handle texture,int unit) override` | Activates unit `unit` and binds the cubemap texture (or unbinds it if the handle is invalid); each GL call is made only if the active unit or the cubemap recorded on that unit changes. |
| `Handle createProgram(const char * vertexSource,const char * fragmentSource) override` | Compiles the vertex and fragment stages, links them into a program and returns its handle. Throws `ShaderUnavailableException` if GL is not available, `ShaderCompileException` if a compilation fails and `ShaderLinkException` with the log if linking fails. |
| `void destroyProgram(Handle program) override` | Deletes the shader program if the handle is valid; if it was the program recorded as in use, it becomes unknown. |
| `void useProgram(Handle program) override` | Activates the program with `glUseProgram` only if it is not the one recorded as in use. |
| `int uniformLocation(Handle program,const char * name) override` | Returns the location of the uniform in the program, or -1 if the handle is not valid or the function is missing. |
| `void setUniformMat4(int location,const glm::mat4 & value) override` | Uploads a 4x4 matrix to the uniform; ignores negative locations. |
| `void setUniformMat4Array(int location,const glm::mat4 * values,int count) override` | Uploads `count` contiguous 4x4 matrices to the uniform; ignores negative locations, null pointers or non-positive counts. |
| `void setUniformMat3(int location,const glm::mat3 & value) override` | Uploads a 3x3 matrix to the uniform; ignores negative locations. |
| `void setUniformVec2(int location,float x,float y) override` | Uploads a `vec2` to the uniform; ignores negative locations. |
| `void setUniformVec3(int location,const glm::vec3 & value) override` | Uploads a `vec3` to the uniform; ignores negative locations. |
| `void setUniformVec4(int location,const float * value) override` | Uploads a `vec4` to the uniform; ignores negative locations or null pointers. |
| `void setUniformFloat(int location,float value) override` | Uploads a float to the uniform; ignores negative locations. |
| `void setUniformInt(int location,int value) override` | Uploads an integer to the uniform; ignores negative locations. |
| `Handle createRenderTarget(int width,int height) override` | Creates a framebuffer with an RGBA8 color texture and a 24-bit depth texture readable from shaders, and returns the FBO as a handle. Returns `kInvalidHandle` if the dimensions are not valid or there are no framebuffer functions; reports on `std::cerr` if it is incomplete. |
| `void destroyRenderTarget(Handle target) override` | Removes the render target from the table and deletes its framebuffer and its color and depth textures. |
| `void bindRenderTarget(Handle target) override` | Binds the render target's framebuffer and sets its color attachment 0 as the draw and read buffer; ignores unknown handles. |
| `void bindDefaultFramebuffer() override` | Binds the default framebuffer (0). |
| `Handle renderTargetColorTexture(Handle target) const override` | Returns the handle of the render target's color texture, or `kInvalidHandle` if it does not exist. |
| `Handle renderTargetDepthTexture(Handle target) const override` | Returns the handle of the render target's depth texture, or `kInvalidHandle` if it does not exist. |
| `void * imguiTextureId(Handle texture) const override` | Returns the texture name converted to a pointer for use as `ImTextureID`, or `nullptr` if the handle is invalid. |
| `Handle createDepthTarget(int size) override` | Creates a framebuffer without color with a square depth texture in comparison mode (for `sampler2DShadow`), linear filtering and a white border, and returns the FBO as a handle. Returns `kInvalidHandle` if the size is not valid, framebuffer functions are missing or it is incomplete. |
| `Handle createDepthTargetCubo(int size) override` | Creates a framebuffer without color and a cubemap depth texture of 24 bits per face without comparison mode, with the +X face attached, and returns the FBO as a handle. Returns `kInvalidHandle` if the size is not valid, framebuffer functions are missing or it is incomplete. |
| `void bindDepthTargetCuboFace(Handle fbo,int cara) override` | Binds the framebuffer of the depth cubemap, attaches face `cara` of its texture, and adjusts the viewport to the map's side length. |
| `void destroyDepthTarget(Handle target) override` | Deletes the framebuffer and texture of the depth target, whether 2D or cubemap, and removes it from its table. |
| `void bindDepthTarget(Handle target) override` | Binds the framebuffer of the 2D depth target and adjusts the viewport to its side length; ignores unknown handles. |
| `Handle depthTargetTexture(Handle target) const override` | Returns the handle of the depth texture of the 2D or cubemap target, or `kInvalidHandle` if it does not exist. |
| `bool soportaCopiaProfundidad() const override` | Indicates whether the framebuffer functions are loaded and `glBlitFramebuffer` exists. |
| `bool copyDepthTarget(Handle origen,Handle destino,int cara=-1) override` | Copies the depth between two targets of the same size with `glBlitFramebuffer`, 2D if `cara` is negative or the given face of two cubemaps, and leaves the target bound with its viewport. Returns `false` if either target does not exist, the sizes differ, the face is not valid or functions are missing. |
| `void setViewport(int x,int y,int width,int height) override` | Sets the viewport with `glViewport`; ignores non-positive widths or heights. |
| `void clearScreen(const float color[3]) override` | If `color` is not null, sets the clear color with alpha 1 and clears the color and depth buffers. |
| `void clearScreenRgba(const float color[4]) override` | If `color` is not null, sets the RGBA clear color and clears the color and depth buffers. |
| `void clearDepth() override` | Clears only the depth buffer. |
| `void applyBaseState() override` | Invalidates the recorded state, enables depth testing with the `Less` comparison, disables face culling with counter-clockwise front faces resetting its cache and, on desktop, enables multisampling. |
| `void invalidarEstadoCacheado() override` | Invalidates the `CacheEstadoGL` and the recorded face state: the next call for each state goes to GL. |
| `void setClearColor(const float color[3]) override` | Sets the clear color with alpha 1, or black if `color` is null. |
| `const char * diagnosticoGPU() const override` | Returns a text in a per-thread static buffer with the renderer, the GL version, the GLSL version and the context profile. |
| `void setBlendEnabled(bool enabled) override` | Enables blending applying the current mode, or disables it; `glEnable`/`glDisable` are only called if the recorded value changes. |
| `void setDescarteCarasTraseras(bool activo) override` | Enables or disables `GL_CULL_FACE` only if the cached value changes. |
| `void setFrenteHorario(bool horario) override` | Sets the triangle front face as clockwise (`GL_CW`) or counterclockwise (`GL_CCW`) only if the cached value changes. |
| `void setBlendMode(BlendMode mode) override` | Stores the blend mode and sets its function in GL if it is not the current one. |
| `void setDepthTestEnabled(bool enabled) override` | Enables or disables `GL_DEPTH_TEST` only if the recorded value changes. |
| `void setDepthMask(bool enabled) override` | Enables or disables writing to the depth buffer with `glDepthMask` only if the recorded value changes. |
| `void setPolygonOffset(bool enabled,float factor=0.0f,float units=0.0f) override` | Enables `GL_POLYGON_OFFSET_FILL` with the given factor and units, or disables it; the enable state and the values go to GL only if they differ from the recorded ones. |
| `bool supportsWireframe() const override` | Returns `true` on desktop OpenGL and `false` on OpenGL ES. |
| `void setWireframeEnabled(bool enabled) override` | On desktop it draws polygons in line or fill mode with `glPolygonMode`; on OpenGL ES it does nothing. |
| `bool readWindowPixels(int width,int height,std::vector<unsigned char> & rgba) override` | Reads the back buffer of the default framebuffer in RGBA8 with 1-byte alignment and restores it afterwards. Returns `false` if the dimensions are not valid or GL reports an error. |
| `void setDepthFunc(DepthFunc func) override` | Sets `glDepthFunc` to `GL_LEQUAL` or `GL_LESS` according to `func`. |
| `void drawFullscreenTriangle() override` | Binds its own empty VAO (created on first use) and draws three vertices as a triangle covering the viewport, recording the draw in the statistics. |
| `bool fboFuncionesCargadas()` | Loads the framebuffer functions only once (and on OpenGL ES also the mipmap and 3D texture functions) and returns whether the mandatory ones are available. |
| `void aplicarBlend()` | If the function of the current blend mode is already set it does nothing; otherwise it translates it to GL: additive (`SRC_ALPHA`, `ONE`) or alpha (`SRC_ALPHA`, `ONE_MINUS_SRC_ALPHA`), using `glBlendFuncSeparate` when available to preserve the destination alpha. |
| `void enlazarEnActiva(CacheEstadoGL::ObjetivoTextura objetivo,unsigned int nombre)` | Binds the texture to the target of the active unit with `glBindTexture` if it differs from the recorded one. Used by the per-unit binds and by the creations and uploads of textures, render targets, depth maps and arrays. |
| `void enlazarEnUnidad(CacheEstadoGL::ObjetivoTextura objetivo,Handle textura,int unidad)` | Activates the unit if it is not the active one and binds the texture on it (0 if the handle is invalid) through the cache; does nothing if `glActiveTexture` is missing. |
| `void borrarTextura(unsigned int nombre)` | Deletes the texture with `glDeleteTextures` and makes unknown in the cache the units that had it bound; ignores name 0. |

#### `struct Rendering::Backend::OpenGL3Backend::GpuMesh`

GL resources of a mesh: the VAO and eight buffers (positions, normals, tangents, bitangents, UVs, indices, bone identifiers and weights).

#### `struct Rendering::Backend::OpenGL3Backend::GpuLineBatch`

GL resources of a line batch: VAO and interleaved VBO.

#### `struct Rendering::Backend::OpenGL3Backend::GpuParticulasBatch`

GL resources of a particle batch: VAO and interleaved VBO.

#### `struct Rendering::Backend::OpenGL3Backend::GpuTarget`

GL resources of a render target: framebuffer, depth texture and color texture.

#### `struct Rendering::Backend::OpenGL3Backend::GpuDepthTarget`

GL resources of a 2D shadow map: framebuffer, depth texture and side length in pixels.

#### `struct Rendering::Backend::OpenGL3Backend::GpuDepthCuboTarget`

GL resources of a cubemap shadow map: framebuffer shared by the six faces, depth cubemap texture and side length in pixels.

#### `struct Rendering::Backend::OpenGL3Backend::InfoTextura2D`

Registered size and format of a 2D texture, used to decide between a partial rewrite and a reallocation.

#### `struct Rendering::Backend::OpenGL3Backend::InfoArreglo2D`

Registered data of a 2D texture array: width, height, layers, format, and whether it has mipmaps.

#### `struct Rendering::Backend::OpenGL3Backend::LecturaColor`

Asynchronous color readback in progress: PBO, fence, size read, reserved capacity and sequence number.

### [`Rendering/Backend/OpenGL3BackendArreglos.cpp`](../../FunshiEngineGL/src/Rendering/Backend/OpenGL3BackendArreglos.cpp)

#### `struct Rendering::Backend::(anonymous)::FormatoArregloGL`

GL internal format, format and pixel type for a texture array.

#### Free and internal functions

| Function | Description |
|---|---|
| `FormatoArregloGL formatoArregloGL(TextureFormat formato)` | Returns the GL format of an array according to the `TextureFormat`: `GL_R8`, `GL_R16` or `GL_RGBA8`. |
| `bool funcionesArreglo()` | Loads `glTexImage3D` and `glTexSubImage3D` if needed and returns whether both are available. |

### [`Rendering/Backend/OpenGL3BackendDetalle.h`](../../FunshiEngineGL/src/Rendering/Backend/OpenGL3BackendDetalle.h)

#### Free and internal functions

| Function | Description |
|---|---|
| `template<typename T> void cargar(const char * nombre,T & destino)` | If the `destino` pointer is null, resolves the function by name with `eglGetProcAddress` on OpenGL ES or `glfwGetProcAddress` on desktop. |
| `void drenarErroresPrevios(const char * contexto)` | Consumes the accumulated GL errors (up to 16) and reports the first one on `std::cerr` with the given `contexto`. |
| `bool subirBuffer(GLenum target,GLuint buffer,const float * data,std::size_t count)` | Binds the buffer and uploads `count` floats in static mode. Returns `false` if there is no data or GL reports an error, which it reports via `std::cerr`. |
| `std::string infoLog(GLuint object,void (* getiv)(GLuint,GLenum,GLint *),void (* getInfoLog)(GLuint,GLsizei,GLsizei *,GLchar *))` | Returns the info log of a shader or program using the given query functions, or an empty string if there is no log. |
| `GLuint compilarEtapa(GLenum stage,const char * source)` | Creates and compiles a shader of the given stage with the given source and returns its name. Throws `ShaderUnavailableException` if it could not be created and `ShaderCompileException` with the log if compilation fails. |

### [`Rendering/Backend/OpenGL3BackendTexturas.cpp`](../../FunshiEngineGL/src/Rendering/Backend/OpenGL3BackendTexturas.cpp)

#### `struct Rendering::Backend::(anonymous)::FormatoGL`

GL internal format, format and pixel type for a 2D texture.

#### Free and internal functions

| Function | Description |
|---|---|
| `FormatoGL formatoGL(TextureFormat formato)` | Returns the GL format of a 2D texture according to the `TextureFormat`: `GL_R8`, `GL_RGBA8` and, for `R16`, `GL_R16` on desktop or `GL_R32F` on OpenGL ES. |
| `std::vector<float> convertirR16AFloat(const void * pixels,int w,int h)` | Converts `w` by `h` `uint16_t` pixels to normalized floats in [0, 1]; only compiled for OpenGL ES. |

## Rendering/Cielo

CPU computations for the scene background and sky, without OpenGL dependencies. Resolves the gradient sky's colors and parameters according to the appearance profile, the framebuffer clear color, the radial fading of the editor floor and the cubemap cache key of a skybox.

### [`Rendering/Cielo/CacheCubemap.h`](../../FunshiEngineGL/src/Rendering/Cielo/CacheCubemap.h)

#### Free and internal functions

| Function | Description |
|---|---|
| `inline std::string claveDeCaras(const std::string rutas[6],const std::int64_t mtimes[6])` | Builds the identity key of a skybox cubemap by concatenating, in face order (+X, -X, +Y, -Y, +Z, -Z), the length, path and modification date of each file; if the key changes, the cubemap must be uploaded to the GPU again. |

### [`Rendering/Cielo/Cielo.h`](../../FunshiEngineGL/src/Rendering/Cielo/Cielo.h)

#### `struct Cielo::ParametrosCielo`

Resolved parameters of the procedural sky: preset mode (0 custom, 1 clear day, 2 sunset, 3 starry night, 4 overcast, 5 studio), top, bottom and horizon colors, sun direction and color, and transition width.

#### Free and internal functions

| Function | Description |
|---|---|
| `inline void coloresEfectivos(const Apariencia & ap,float sup[3],float inf[3])` | Writes to `sup` and `inf` the top and bottom colors of the sky gradient according to the appearance profile, resolving the black-and-white mode and the theme. |
| `inline void normalizarVec3(float v[3])` | Normalizes the vector in place; if its length is nearly zero it replaces it with (0, 1, 0). |
| `inline ParametrosCielo parametrosEfectivos(const Apariencia & ap,float transicionBase=0.35f)` | Returns the `ParametrosCielo` of the profile's effective skybox preset: takes the gradient colors and assigns the horizon, direction and sun color specific to each preset (in custom mode the horizon is the average of the two colors), with the sun direction normalized. |

### [`Rendering/Cielo/Difuminado.h`](../../FunshiEngineGL/src/Rendering/Cielo/Difuminado.h)

#### `struct Difuminado`

Radial fade curve of the editor floor shared by the grid and the axis guide: full opacity up to `inicio` and quadratic falloff to 0 at `fin`, which is also the drawing cutoff radius; `subdivisiones` indicates into how many segments each line is split.

| Function | Description |
|---|---|
| `static Difuminado desdeRadio(float radio,int subdivisiones)` | Creates a `Difuminado` for the given radius: replaces it with the default value if it is not finite, clamps it to the allowed range, derives `inicio` with the `kProporcionInicio` ratio and forces at least one subdivision. |
| `float opacidad(float distancia) const` | Returns the opacity in [0, 1] at the given distance: 1 up to `inicio`, `1 - t²` in the transition and 0 from `fin`; a non-finite distance returns 1. |

### [`Rendering/Cielo/FondoEscena.h`](../../FunshiEngineGL/src/Rendering/Cielo/FondoEscena.h)

#### Free and internal functions

| Function | Description |
|---|---|
| `inline void color(const Apariencia & apariencia,float out[3])` | Writes to `out` the 3D viewport background color according to the appearance profile. |
| `inline void limpiar(Rendering::Backend::IRenderBackend & backend,const Apariencia & apariencia)` | Sets the appearance profile's background as the clear color and clears the color and depth of the window's framebuffer through the backend. |
| `inline void limpiar(Rendering::Backend::IRenderBackend & backend,const float fondo[3])` | Sets the already resolved color as the clear color and clears the color and depth of the window's framebuffer through the backend. |

## Rendering/Efectos

The engine's screen effects (post-processing). Tracks the state of the effects turned on by scripts, resolves which component effects are visible each frame according to camera or zone, applies the fragment chain over the scene image with two alternating targets, and provides the uniform reflection, the template and the preview used by the editor's effects workshop.

### [`Rendering/Efectos/EfectosPantalla.h`](../../FunshiEngineGL/src/Rendering/Efectos/EfectosPantalla.h)

#### `class Rendering::EfectosPantalla`

Global state, without GL dependencies, of the screen effects that scripts turn on: each effect is a `.frag` or `.glsl` fragment shader with intensity 0 to 1, optional fade, four parameters and its own time, applied in the order in which it was turned on. `PasadaEfectos` reads it every frame to draw.

| Function | Description |
|---|---|
| `static EfectosPantalla & global()` | Returns the single instance of the engine's screen effects state. |
| `bool fijar(const std::string & nombre,float intensidad,float segundos,const std::string & archivo=std::string ())` | Brings the effect to `intensidad` (clamped to 0..1) over `segundos` (0 or non-finite: immediately), creating it if it does not exist and applying the pending parameters to it; if it ends up off, removes it. `archivo` is the resolved path of the fragment. Returns `false` if the name does not end in `.frag` or `.glsl`. |
| `float intensidad(const std::string & nombre) const` | Returns the current intensity of the effect, or 0 if it is not turned on. |
| `bool fijarParametro(const std::string & nombre,int indice,float valor)` | Sets parameter `indice` (0 to 3) of the effect; if the effect is not on, stores the value pending until it is turned on. Returns `false` if the index is out of range or the name is not a fragment. |
| `float parametro(const std::string & nombre,int indice) const` | Returns the parameter `indice` of the turned-on effect or, if it is not on, the value stored while waiting; returns 0 if there is no value or the index is out of range. |
| `void quitarTodos()` | Removes all pending effects and parameters and resets the global time and the order counter. |
| `void avanzar(float dt)` | Advances by `dt` seconds (clamped to 0.25 s; ignores non-positive or non-finite values) the global time and that of each effect, moves the intensities toward their target according to their fade speed, and removes the effects that ended up off. |
| `float tiempo() const` | Returns the seconds accumulated by `avanzar` since the last `quitarTodos`. |
| `std::vector<const Efecto * > activos() const` | Returns pointers to the effects visible this frame (intensity greater than the off threshold and without a compilation failure), sorted by their turn-on order. |
| `bool hayActivos() const` | Returns `true` if at least one effect has visible intensity and is not marked as failed. |
| `void marcarFallo(const std::string & nombre)` | Marks the effect with that name as failed so that it stops being drawn and is not retried every frame. |
| `void quitarFallo(const std::string & archivo)` | Removes the failure mark from all effects whose fragment shader is `archivo`, so that they are retried. |
| `static bool esArchivo(const std::string & nombre)` | Indicates whether the name ends in `.frag` or `.glsl`, case-insensitively. |
| `Efecto * buscar(const std::string & nombre)` | Returns a modifiable pointer to the effect with that name, or `nullptr` if it does not exist. |
| `const Efecto * buscar(const std::string & nombre) const` | Returns a constant pointer to the effect with that name, or `nullptr` if it does not exist. |

#### `struct Rendering::EfectosPantalla::Efecto`

Screen effect turned on: name given by the script, absolute path of the fragment shader, current and target intensity, fade speed, four parameters, seconds since it was turned on, order in the chain, and compilation failure flag.

### [`Rendering/Efectos/EfectosPantalla.cpp`](../../FunshiEngineGL/src/Rendering/Efectos/EfectosPantalla.cpp)

#### Free and internal functions

| Function | Description |
|---|---|
| `bool terminaEn(const std::string & texto,const char * fin)` | Indicates whether `texto` ends with the suffix `fin`, comparing the tail in lowercase. |
| `float acotar01(float v)` | Clamps the value to the range `[0, 1]`; a NaN returns 0. |

### [`Rendering/Efectos/PasadaEfectos.h`](../../FunshiEngineGL/src/Rendering/Efectos/PasadaEfectos.h)

#### `class Rendering::PasadaEfectos`

Post-processing pass: draws the scene into its own `RenderTarget` and runs it through the fragment shaders of the component effects and then of those turned on from scripts, alternating two intermediate images; the last step writes to the actual destination. Loads the fragment shaders from disk, reloads them when they change, and keeps the compilation error of each one.

| Function | Description |
|---|---|
| `explicit PasadaEfectos(Backend::IRenderBackend & backend)` | Constructs the pass on the given graphics backend, with no shader manager, no texture manager and no targets created. |
| `~PasadaEfectos()` | Default destructor; releases the targets and textures it still owns. |
| `void setGestorShaders(GestorShaders * gestor)` | Assigns the shader manager where effect fragments are registered and compiled (non-owning pointer). |
| `void setTextureManager(TextureManager * texturas)` | Assigns the texture manager used to load texture-type parameters (non-owning pointer). |
| `void revisarArchivos(EfectosPantalla & estado)` | At most every 500 ms, checks the modification date and existence of each fragment already read; if it changed, reloads it and clears the failure flag of its effects in `estado`. |
| `static bool hayQueDibujar(const EfectosPantalla & estado,const std::vector<EfectoResuelto> & componentes)` | Returns `true` if there are resolved component effects or active effects turned on from scripts. |
| `bool preparar(int ancho,int alto)` | Creates or resizes the scene image with depth, binds it as the draw target and sets the viewport. Returns `false` if the size is not valid, there is no shader manager, the backend is not available or the color texture could not be created. |
| `void aplicar(EfectosPantalla & estado,const std::vector<EfectoResuelto> & componentes,RenderTarget * destino,int ancho,int alto)` | Builds the chain with the component effects and the active ones from `estado` (marking as failed those that do not compile) and draws each step with a fullscreen triangle and the engine uniforms (`uEscena`, `uResolucion`, `uTiempo`, `uIntensidad`, `uTiempoEfecto`, `uParametros`) and the named ones. The last step writes to `destino` or to the window; without effects it copies the scene with `efecto_paso`. Disables and restores depth and blending. |
| `std::string errorDe(const std::string & archivo) const` | Returns the message of the last load or compilation failure of the fragment at that path, or an empty string if it compiles or was not attempted. |
| `void destruir()` | Releases the scene image, the intermediate ones and the parameter textures, and makes the shader manager forget the programs of the loaded fragments. Must be called with the graphics context alive. |
| `RenderTarget * imagenEscena() const` | Returns the `RenderTarget` where the scene was drawn after `preparar`, or `nullptr` if it does not exist yet. |
| `Archivo * archivo(const std::string & ruta)` | Returns the record of the fragment shader at that path; if it does not exist, it creates it with the program `efecto_archivo:<ruta>` and loads it. Returns `nullptr` if there is no shader manager or the path is empty. |
| `TextureGL * textura(const std::string & ruta)` | Returns the GPU texture of a texture-type parameter, loading it from the texture manager the first time; clears the cache if the manager's version changed. Returns `nullptr` if the path is empty, there is no manager or loading failed (failures are remembered). |
| `bool cargar(Archivo & archivo)` | Updates the fragment shader's date and existence, forgets its previous program and, if the file can be read, registers it in the shader manager together with the effects vertex shader. Returns `false` and stores the error if the file does not exist. |

#### `struct Rendering::PasadaEfectos::Archivo`

Effect fragment shader known by the pass: path on disk, name of the program registered in the shader manager, modification date, whether it exists, whether compilation failed, and the error message.

### [`Rendering/Efectos/PasadaEfectos.cpp`](../../FunshiEngineGL/src/Rendering/Efectos/PasadaEfectos.cpp)

#### `struct Rendering::PasadaEfectos::Paso`

Step of the effects chain ready to draw: shader program, intensity, effect time, pointer to the four parameters and, for component effects, the list of named uniforms.

### [`Rendering/Efectos/PlantillaEfecto.h`](../../FunshiEngineGL/src/Rendering/Efectos/PlantillaEfecto.h)

#### Free and internal functions

| Function | Description |
|---|---|
| `std::string plantillaEfecto()` | Returns the GLSL code of a new effect: includes `efecto_comun`, declares a color uniform `uTinte` and a vignette one, and blends the original image with the processed one according to `uIntensidad`. |
| `std::string nombreArchivoEfecto(const std::string & nombre)` | Converts a name into a valid effect file name: trims spaces, removes a `.frag` or `.glsl` extension, keeps only letters, digits, `_` and `-` (spaces become `_`) and appends `.frag`. Returns an empty string if no significant character remains. |
| `std::vector<std::uint8_t> patronPruebaEfecto(int ancho,int alto)` | Generates the RGBA pixels of a test image of `ancho` by `alto`: horizontal gradient with a 32-pixel checkerboard and three red, green and blue circles. |

### [`Rendering/Efectos/PlantillaEfecto.cpp`](../../FunshiEngineGL/src/Rendering/Efectos/PlantillaEfecto.cpp)

#### `struct Rendering::patronPruebaEfecto::Circulo`

Local structure of `patronPruebaEfecto` that describes a circle of the test pattern: center and radius in normalized coordinates, and RGB color.

### [`Rendering/Efectos/ReflexionUniforms.h`](../../FunshiEngineGL/src/Rendering/Efectos/ReflexionUniforms.h)

#### `struct Rendering::UniformEfecto`

Custom uniform of an effect fragment shader read from the source code: name and `ParametroEfecto` type (float, vec2, vec3, vec4, color or texture).

#### Free and internal functions

| Function | Description |
|---|---|
| `std::vector<UniformEfecto> reflejarUniforms(const std::string & fuente)` | Parses the GLSL source line by line, ignoring comments, and returns the `float`, `vec2`, `vec3`, `vec4` and `sampler2D` uniforms declared one per line, without repetition and excluding those set by the engine; a `vec4` with `color` in its comment is marked as a color. |
| `bool sincronizarParametros(const std::vector<UniformEfecto> & uniforms,std::vector<funshi::escena::ParametroEfecto> & parametros)` | Rebuilds `parametros` in the order of `uniforms`, keeping the values of those that match in name and type and initializing the new ones to 0 (colors to white). Returns `true` if the list changed. |

### [`Rendering/Efectos/ReflexionUniforms.cpp`](../../FunshiEngineGL/src/Rendering/Efectos/ReflexionUniforms.cpp)

#### Free and internal functions

| Function | Description |
|---|---|
| `bool esIdentificador(const std::string & s)` | Indicates whether the string is a valid GLSL identifier: non-empty, starts with a letter or `_` and contains only letters, digits or `_`. |

### [`Rendering/Efectos/ResolucionEfectos.h`](../../FunshiEngineGL/src/Rendering/Efectos/ResolucionEfectos.h)

#### `struct Rendering::FuenteEfecto`

Input of the component effects resolution: data of the `EfectoPantalla` component, world matrix of the object, and pointers to its game state (weight, whether the weight has been initialized, and visible time), which are read and updated.

#### `struct Rendering::EfectoResuelto`

Component effect drawn in the frame: fragment shader path, final intensity, visible time, pointer to its named uniforms, order and priority.

#### `struct Rendering::VistaEfectos`

View data for resolving effects: camera position, name of the camera object that draws, whether it is the editor view (which only shows effects with preview enabled), and time delta.

#### Free and internal functions

| Function | Description |
|---|---|
| `float distanciaZona(const funshi::escena::EfectoPantalla & datos,const glm::mat4 & mundo,const glm::vec3 & punto)` | Computes the distance in world units from `punto` to the effect's zone (box or sphere of `tamano` transformed by `mundo`); returns 0 if the point is inside and `1e30` if the matrix is not invertible. |
| `float pesoObjetivo(const funshi::escena::EfectoPantalla & datos,const glm::mat4 & mundo,const VistaEfectos & vista)` | Returns the effect's target weight (0 to 1) for the view before fades: in zone mode, 1 inside and decreasing according to `distanciaMezcla` outside; in camera mode, 1 if it names no camera or names the one that draws. |
| `std::vector<EfectoResuelto> resolverEfectos(std::vector<FuenteEfecto> & fuentes,const VistaEfectos & vista)` | Updates each source's weight toward its target according to the fade-in and fade-out times and its visible time, and returns the chain of visible effects: one effect per shader (highest priority wins, then highest intensity), sorted by `orden`, descending priority and order of appearance. |

### [`Rendering/Efectos/ResolucionEfectos.cpp`](../../FunshiEngineGL/src/Rendering/Efectos/ResolucionEfectos.cpp)

#### `struct Rendering::resolverEfectos::Candidato`

Local structure of `resolverEfectos` that stores a resolved effect and the index of its source, used to break ties in the ordering.

#### Free and internal functions

| Function | Description |
|---|---|
| `float positivo(float v)` | Returns the value if it is finite and positive, or 0 otherwise. |

### [`Rendering/Efectos/VistaPreviaEfecto.h`](../../FunshiEngineGL/src/Rendering/Efectos/VistaPreviaEfecto.h)

#### `class Rendering::VistaPreviaEfecto`

Effects workshop preview: compiles a fragment shader with its own shader manager and applies it over a test pattern or a project image in its own `RenderTarget`, whose texture the interface displays.

| Function | Description |
|---|---|
| `explicit VistaPreviaEfecto(Backend::IRenderBackend & backend)` | Constructs the preview on the given backend and creates its own `GestorShaders`. |
| `~VistaPreviaEfecto()` | Default destructor; releases the shader manager, the target and the textures it owns. |
| `std::string compilar(const std::string & fuente)` | Registers the source with the effects vertex shader under the `taller:vista` program and compiles it. Returns an empty string if it compiles or the error message otherwise. |
| `bool compilado() const` | Returns `true` if the last compilation succeeded. |
| `bool fijarImagen(const std::string & ruta,TextureManager * texturas)` | Sets the source image by loading `ruta` from the texture manager and uploading it to the GPU; with an empty path it returns to the test pattern. Returns `false` if loading fails or the manager is missing with a non-empty path. |
| `void * dibujar(int ancho,int alto,const Valores & valores,TextureManager * texturas)` | Draws the compiled effect into a target of the requested size over the source image, setting the engine uniforms and the named ones (loading the parameter textures once per path), and restores the graphics state. Returns the ImGui texture identifier, or `nullptr` if there is no valid shader, the size is invalid or the target could not be created. |
| `void destruir()` | Releases its own test pattern, the image, the parameter textures and the target, invalidates the shader manager and marks it as not compiled. Must be called with the graphics context alive. |
| `void asegurarPatron()` | Creates the 256x256 test pattern texture if there is no source texture yet and the backend is available. |

#### `struct Rendering::VistaPreviaEfecto::Valores`

Values with which the preview is drawn: intensity, time, four parameters and an optional pointer to the named uniforms.

## Rendering/Escena

Rendering of the editor's and the game's 3D and 2D scene. `SceneRenderer` orchestrates each frame (sky, grid, shadows, objects, sprites, tilemaps, terrains, particles, 3D canvases, markers, selection highlight and camera previews), supported by CPU modules for frustum, distance and size culling, Hi-Z occlusion, draw ordering and grouping, combined static batches and render-to-texture targets.

### [`Rendering/Escena/DescarteObjetos.h`](../../FunshiEngineGL/src/Rendering/Escena/DescarteObjetos.h)

#### `struct Rendering::Frustum`

Six normalized camera planes (left, right, bottom, top, near and far) extracted from projection times view, with the normal pointing inward.

| Function | Description |
|---|---|
| `static Frustum desdeMatriz(const glm::mat4 & proyeccionPorVista)` | Extracts the six frustum planes from the projection-times-view matrix (Gribb and Hartmann method) and normalizes them. |
| `bool cajaVisible(const glm::vec3 & minimo,const glm::vec3 & maximo) const` | Indicates whether the world box touches the camera volume by testing the innermost corner against each plane; it is conservative and may report as visible a large box near a corner. |

#### `struct Rendering::ReglasDescarte`

Culling rules of a pass: whether to cull by frustum and by distance, the maximum distance (0 or less for no limit), and the minimum on-screen size in pixels (0 for no minimum, perspective only).

#### `class Rendering::DescarteObjetos`

Object culling for a pass based on their world boxes, without GPU access: culls them for being outside the frustum, farther than the maximum distance, or for covering fewer pixels than the minimum, and computes the screen fraction for choosing the level of detail.

| Function | Description |
|---|---|
| `DescarteObjetos(const glm::mat4 & vista,const glm::mat4 & proyeccion,int altoPx,const ReglasDescarte & reglas)` | Constructs the culler: extracts the frustum from projection times view, the camera position from the inverse of the view, whether the projection is perspective, and the scales for converting sizes to pixels and to screen fraction with the height `altoPx`. |
| `bool descartar(const glm::vec3 & minimo,const glm::vec3 & maximo,MotivoDescarte & motivo) const` | Returns `true` if the object with that box is not drawn and stores the reason in `motivo`: outside the frustum, distance to the nearest point greater than or equal to the maximum, or projected diameter less than the minimum in pixels. |
| `const glm::vec3 & camara() const` | Returns the camera position in the world. |
| `float fraccionPantalla(const glm::vec3 & minimo,const glm::vec3 & maximo) const` | Returns the fraction of the screen height occupied by the diameter of the sphere enclosing the box; in orthographic it does not depend on distance. |

#### Free and internal functions

| Function | Description |
|---|---|
| `void cajaEnMundo(const glm::mat4 & modelo,const glm::vec3 & minimoLocal,const glm::vec3 & maximoLocal,glm::vec3 & minimo,glm::vec3 & maximo)` | Computes the world-aligned box of a local box transformed by `modelo`, transforming the center and extending the half-extents with the absolute value of the matrix (Arvo's method). |
| `float distanciaMasLejana(const glm::vec3 & punto,const glm::vec3 & minimo,const glm::vec3 & maximo)` | Returns the distance from `punto` to the farthest corner of the box. |

### [`Rendering/Escena/LoteEstatico.h`](../../FunshiEngineGL/src/Rendering/Escena/LoteEstatico.h)

#### `struct Rendering::PiezaLoteEstatico`

Static submesh candidate for merging into a batch, independent of OpenGL: caller's source index, object, mesh and index range, material and its signature, model matrix, world center, far distance and render priority.

#### `struct Rendering::ClaveLoteEstatico`

Grouping key of a static batch: XZ cell, material signature, render priority, vertex attribute flags and partition number within the group.

| Function | Description |
|---|---|
| `bool operator ==(const ClaveLoteEstatico & o) const` | Compares two keys field by field. |

#### `struct Rendering::HashClaveLoteEstatico`

Hash functor of `ClaveLoteEstatico` for unordered containers.

| Function | Description |
|---|---|
| `std::size_t operator ()(const ClaveLoteEstatico & k) const` | Returns the FNV-1a hash of all the key's fields. |

#### `struct Rendering::LoteEstaticoHorneado`

Static batch ready to draw: merged mesh in world space, index of the representative piece, number of distinct objects, and far distance (-1 if any piece does not define it).

#### `class Rendering::CacheLotesEstaticos`

Per-scene cache of baked static batches. Groups the pieces by cell, material, priority and attributes, splits the groups that exceed `kMaxVerticesLote`, reuses the meshes as long as their fingerprint does not change, and notifies the caller when it discards a mesh so that it frees its GPU copy.

| Function | Description |
|---|---|
| `Resultado construir(const std::vector<PiezaLoteEstatico> & piezas,const std::function<void (std::uint64_t)> & alDescartarMalla=nullptr)` | Groups the pieces, splits each group into chunks that respect the vertex maximum, reuses or rebakes the mesh of each chunk of two or more pieces and evicts entries unused for more than 120 frames, calling `alDescartarMalla` with the id of each discarded mesh. Returns the batches and the ungrouped pieces. |
| `void limpiar(const std::function<void (std::uint64_t)> & alDescartarMalla=nullptr)` | Empties the cache by calling `alDescartarMalla`, if it was passed, with the id of each stored mesh. |
| `std::size_t cantidadEnCache() const` | Returns the number of batches stored in the cache. |
| `std::size_t bytesEnCache() const` | Returns the bytes of geometry of the cached batches as uploaded to the GPU: positions, normals, UVs, second UV set, tangents, bitangents and indices. |

#### `struct Rendering::CacheLotesEstaticos::Resultado`

Result of `construir`: batches to draw, source indices of the pieces drawn on their own, and counts of rebuilt and reused batches.

#### `struct Rendering::CacheLotesEstaticos::Entrada`

Cache entry: fingerprint of the pieces, baked mesh and last frame of use.

#### `class Rendering::CacheLotesPorVista`

Static batch caches per view: the main pass and the preview of each camera have their own, because each view culls with its camera and sees a different set of pieces, so two views of the same cell and material do not re-bake the batch every frame. The extra memory is the baked geometry of each live preview.

| Function | Description |
|---|---|
| `CacheLotesEstaticos & vista(IdVista id)` | Returns the cache of the view (`nullptr` is the main pass; a preview is identified by its camera object) and creates it the first time. The reference stays valid while the view is not evicted. |
| `void conservarVistas(const std::vector<IdVista> & vivas,const std::function<void (std::uint64_t)> & alDescartarMalla=nullptr)` | Evicts the caches of the previews that are not in `vivas` (the camera was deleted, stopped painting or there is no editor interface), calling `alDescartarMalla` with the id of each discarded mesh. The main pass cache is never evicted. |
| `void limpiar(const std::function<void (std::uint64_t)> & alDescartarMalla=nullptr)` | Empties all caches, including the main pass one, reporting each discarded mesh. |
| `std::size_t cantidadVistasPrevias() const` | Returns the number of previews with a cache, not counting the main pass. |
| `std::size_t cantidadEnCache() const` | Returns the number of batches stored across all views. |
| `std::size_t bytesEnCache() const` | Returns the bytes of cached geometry across all views. |

#### Free and internal functions

| Function | Description |
|---|---|
| `std::shared_ptr<Mesh> hornearLoteEstatico(const std::vector<PiezaLoteEstatico> & piezas,const std::string & nombreSubMalla)` | Builds a combined mesh in world space with the pieces: transforms vertices, normals and tangents with each piece's matrix, reverses the triangle order if the determinant is negative, skips pieces without normals or with invalid indices and creates a submesh with `nombreSubMalla`. |
| `std::uint64_t huellaPiezasLote(const std::vector<PiezaLoteEstatico> & piezas)` | Returns an FNV-1a fingerprint of the group's composition: count, objects, meshes, index ranges, material signatures and matrices (with -0 normalized to 0). |

### [`Rendering/Escena/LoteEstatico.cpp`](../../FunshiEngineGL/src/Rendering/Escena/LoteEstatico.cpp)

#### Free and internal functions

| Function | Description |
|---|---|
| `void mezclarBytes(std::uint64_t & h,const void * data,std::size_t len)` | Mixes `len` bytes into the 64-bit FNV-1a hash `h`. |
| `template<typename T> void mezclarPod(std::uint64_t & h,const T & v)` | Mixes the bytes of a trivial value into the FNV-1a hash `h`. |
| `bool mat3Finita(const glm::mat3 & m)` | Indicates whether the nine elements of the matrix are finite. |
| `std::uint8_t flagsDeMalla(const Mesh * m)` | Returns the mesh's attribute flags: bit 0 UVs, bit 1 tangents and bit 2 complete second UV set; 0 if the mesh is null. |
| `int celdaCoord(float v)` | Returns the cell index of the coordinate by dividing by `kTamCelda` (24 units) and rounding down. |

### [`Rendering/Escena/OclusionHiZ.h`](../../FunshiEngineGL/src/Rendering/Escena/OclusionHiZ.h)

#### `class Rendering::OclusionHiZ`

Hi-Z occlusion of the main pass. After the opaque objects it reduces the scene depth to a small image and requests its asynchronous readback from the GPU; when it arrives it builds a `PiramideProfundidad` and culls occluded objects as long as the camera remains similar to the one at capture time.

| Function | Description |
|---|---|
| `explicit OclusionHiZ(Backend::IRenderBackend & backend)` | Constructs the occlusion on the given backend, without captures or pyramid. |
| `~OclusionHiZ()` | Default destructor: releases the reduced target and the reduction shader. |
| `OclusionHiZ(const OclusionHiZ &) = delete` | Deleted copy constructor: `OclusionHiZ` cannot be copied. |
| `OclusionHiZ & operator =(const OclusionHiZ &) = delete` | Deleted copy assignment operator: `OclusionHiZ` cannot be copied. |
| `void empezarPasada(const glm::mat4 & vista,const glm::mat4 & proyeccion)` | Stores the current camera, collects the backend's finished readback if it corresponds to a capture in progress and rebuilds the pyramid with it, and enables culling only if the pyramid is valid and the camera is similar to that of the capture. |
| `void capturar(GestorShaders & shaders,RenderTarget & destino,int ancho,int alto)` | Reduces the target's depth to an image of up to 256 px wide with the `hiz_reducir` shader, starts its asynchronous readback, and rebinds the target with its viewport and depth testing. Does nothing if there is no asynchronous readback, readable depth or shader, or if there are already three readbacks in progress. |
| `bool tapada(const glm::vec3 & minimo,const glm::vec3 & maximo) const` | Indicates whether the box is occluded according to the pyramid; only returns `true` while culling is active. |
| `bool activa() const` | Indicates whether occlusion culling is active in the current pass. |
| `void terminarPasada()` | Disables occlusion culling when the pass finishes. |
| `void invalidar()` | Discards the pyramid and the readbacks in progress and disables culling, for example on a new scene or a camera cut. |
| `static bool camaraParecida(const glm::mat4 & vistaA,const glm::mat4 & proyA,const glm::mat4 & vistaB,const glm::mat4 & proyB)` | Indicates whether two cameras have the same projection, positions less than 1 unit apart and directions less than 10 degrees apart. |

#### `struct Rendering::OclusionHiZ::Captura`

Depth readback in progress: identifier of the copy in the backend, and the view and projection with which it was captured.

### [`Rendering/Escena/OrdenDibujo.h`](../../FunshiEngineGL/src/Rendering/Escena/OrdenDibujo.h)

#### `struct Rendering::ClaveDibujo`

Data of a visible mesh for sorting: whether it is transparent, distance from the camera to the center of its box, identity of the first region's material, and hierarchy index for breaking ties.

#### `struct Rendering::ClaveInstancia`

Data of a visible mesh for instancing: whether it can be grouped, the mesh, the material signature, whether its matrix is mirrored, and the level of detail.

#### `struct Rendering::TramoDibujo`

Run of consecutive draws in a sequence: start position and count.

#### `struct Rendering::ClaveSprite`

Data of an already sorted sprite that the sprites of one instanced draw share: texture path (null or empty for flat color), nearest-neighbor filter, UV region and tint.

#### Free and internal functions

| Function | Description |
|---|---|
| `void ordenarDibujos(std::vector<ClaveDibujo> & claves)` | Sorts the frame's draws: first the opaque ones by distance band, material and front to back; at the end the transparent ones back to front, breaking ties by index. |
| `void mezclarFirmaMaterial(std::size_t & firma,const IMaterial & material)` | Mixes into `firma` the values with which a material is drawn: colors, shininess, UV scale and offset, map and shader paths, double-sided, transparency mode and alpha cutoff threshold. |
| `void mezclarFirma(std::size_t & firma,std::size_t valor)` | Combines `valor` into `firma` with the `hash_combine`-style hash mix. |
| `void mezclarFirma(std::size_t & firma,const float * valores,int cantidad)` | Combines into `firma` the bits of each of the `cantidad` floats. |
| `std::vector<std::vector<std::size_t>> agruparInstancias(const std::vector<ClaveInstancia> & claves)` | Groups the candidate meshes with the same mesh, signature, mirroring and level of detail. Returns the groups as positions in `claves`, in the order of their first member; non-candidates are placed in groups of their own. |
| `std::vector<TramoDibujo> agruparSpritesContiguos(const std::vector<ClaveSprite> & claves)` | Splits the sprite sequence into runs of consecutive sprites with the same texture path, filter, region and tint, without reordering: the runs cover the sequence in order, so drawing each run in one call rasterizes the same thing in the same order. |
| `std::vector<TramoDibujo> agruparTramosIguales(const std::vector<int> & clases)` | Splits a sequence of classes into consecutive runs of the same class, without reordering; the terrain uses it with the index range of each node. |

### [`Rendering/Escena/OrdenDibujo.cpp`](../../FunshiEngineGL/src/Rendering/Escena/OrdenDibujo.cpp)

#### Free and internal functions

| Function | Description |
|---|---|
| `int tramo(float distancia)` | Returns the distance bracket: 0 up to 1 unit and then one per power of 2. |
| `bool mismaRuta(const char * a,const char * b)` | Tells whether two texture paths are the same; a null and an empty one count as the same (flat color). |
| `bool spritesCompatibles(const ClaveSprite & a,const ClaveSprite & b)` | Tells whether two sprites can go in the same draw: same path, filter, region and tint, with exact values. |

### [`Rendering/Escena/PiramideProfundidad.h`](../../FunshiEngineGL/src/Rendering/Escena/PiramideProfundidad.h)

#### `class Rendering::PiramideProfundidad`

CPU depth pyramid for Hi-Z occlusion: half-size levels where each pixel stores the farthest depth of its block. A box is occluded if its nearest point lies behind the maximum of the pixels it covers.

| Function | Description |
|---|---|
| `void fijar(std::vector<float> nivel0,int ancho,int alto,const glm::mat4 & vistaProyeccion)` | Takes level 0 of window depths and the view-projection of its pass and builds the levels by reducing 2x2 blocks with the maximum down to 1x1. Leaves the pyramid invalid if the dimensions do not match the data. |
| `void invalidar()` | Clears all levels; the pyramid becomes invalid. |
| `bool valida() const` | Indicates whether the pyramid has levels. |
| `const glm::mat4 & vistaProyeccion() const` | Returns the view-projection matrix of the pass that produced the depth. |
| `int ancho() const` | Returns the width of level 0, or 0 if it is not valid. |
| `int alto() const` | Returns the height of level 0, or 0 if it is not valid. |
| `bool tapada(const glm::vec3 & minimo,const glm::vec3 & maximo) const` | Projects the box's eight corners, chooses the level at which it covers at most 4x4 pixels and returns `true` if its nearest depth is greater than the maximum of those pixels. Returns `false` if it is not valid, if the box crosses the camera plane or lies outside the screen. |
| `static void empacar(float profundidad,std::uint8_t rgba[4])` | Encodes a depth in [0, 1] as 24-bit RGB rounding up, with alpha 255. |
| `static float desempacar(const std::uint8_t rgba[4])` | Decodes the 24-bit depth stored in the RGB channels. |
| `float maximoEn(int nivel,int x0,int y0,int x1,int y1) const` | Returns the maximum depth of the pixel rectangle of the given level, clipped to its bounds. |

### [`Rendering/Escena/ProyeccionCamara.h`](../../FunshiEngineGL/src/Rendering/Escena/ProyeccionCamara.h)

#### Free and internal functions

| Function | Description |
|---|---|
| `inline bool esOrtografica(const float p[16])` | Indicates whether the column-major projection matrix is orthographic (element 11 equal to 0). |
| `inline float nearDesdeProyeccion(const float p[16])` | Returns the distance to the near plane of a perspective projection computed with elements 10 and 14; returns 0 in orthographic and 0.01 if the matrix does not allow obtaining a finite positive value. |

### [`Rendering/Escena/RenderTarget.h`](../../FunshiEngineGL/src/Rendering/Escena/RenderTarget.h)

#### `class RenderTarget`

RAII wrapper of a backend render-to-texture target (an FBO in OpenGL) with color and depth textures. It is used by the camera previews, the highlight and the Hi-Z occlusion. The size in use matches the texture size except with `resizeReservando`, which leaves the textures larger and draws into the sub-rectangle (0, 0, width, height); the scene panel uses it during the viewport transition.

| Function | Description |
|---|---|
| `void destroy()` | Destroys the target in the backend if it exists and leaves the handles invalid and both the size in use and the texture size at 0. |
| `void crear(int anchoTexturas,int altoTexturas)` | Destroys the current target, creates one with textures of `anchoTexturas` by `altoTexturas` and takes its color and depth textures; if creation fails it stays empty. |
| `explicit RenderTarget(Rendering::Backend::IRenderBackend & backend)` | Constructs an empty target associated with the backend with which it will create its resources. |
| `~RenderTarget()` | Destructor: destroys the target in the backend. |
| `RenderTarget(const RenderTarget &) = delete` | Deleted copy constructor: `RenderTarget` cannot be copied. |
| `RenderTarget & operator =(const RenderTarget &) = delete` | Deleted copy assignment operator: `RenderTarget` cannot be copied. |
| `void resize(int w,int h)` | Leaves the target with textures of exactly the given size and gets its color and depth textures: it recreates it if the size in use or the texture size differs. Does nothing if the size is not positive or already exactly that; if creation fails it stays empty. |
| `void resizeReservando(int w,int h,int reservaAncho,int reservaAlto)` | Sets the size in use to `w` by `h` without recreating the target while its textures are large enough; otherwise it recreates them with `max(w, reservaAncho)` by `max(h, reservaAlto)`. Drawing goes to the rectangle (0, 0, `w`, `h`) and it is shown with the UVs from `getUvMaxU` and `getUvMaxV`. Does nothing if the size is not positive; if creation fails it stays empty. |
| `void bind()` | Binds the target as the draw framebuffer if it exists. |
| `void unbind()` | Binds the window's default framebuffer again. |
| `Rendering::Backend::Handle getTargetHandle() const` | Returns the handle of the target in the backend. |
| `Rendering::Backend::Handle getColorTexture() const` | Returns the color texture handle. |
| `Rendering::Backend::Handle getDepthTexture() const` | Returns the depth texture handle, or `kInvalidHandle` if the backend does not expose it. |
| `int getWidth() const` | Returns the width in use in pixels. |
| `int getHeight() const` | Returns the height in use in pixels. |
| `int getAllocatedWidth() const` | Returns the texture width in pixels; it matches the width in use except with `resizeReservando`. |
| `int getAllocatedHeight() const` | Returns the texture height in pixels; it matches the height in use except with `resizeReservando`. |
| `float getUvMaxU() const` | Returns the U coordinate where the width in use ends (the width in use divided by the texture width), or 1 if there are no textures. |
| `float getUvMaxV() const` | Returns the V coordinate where the height in use ends (the height in use divided by the texture height), or 1 if there are no textures. |

### [`Rendering/Escena/ResaltadoSeleccion.h`](../../FunshiEngineGL/src/Rendering/Escena/ResaltadoSeleccion.h)

#### `struct ResaltadoSeleccion::Parametros`

Resolved parameters of the selection outline: color, core and falloff widths, thickness, period and alpha of the line for the occluded part, and radius in pixels traversed by the distance shaders.

#### Free and internal functions

| Function | Description |
|---|---|
| `Parametros resolver(const Apariencia * apariencia,float escalaInterfaz)` | Returns the highlight parameters: the profile's effective highlight color (or the default if null) and widths scaled by the interface scale clamped to [0.5, 4] (1 if not finite), with the radius clamped to [1, 20]. |
| `float alfaHalo(float distancia,const Parametros & p)` | Returns the outline alpha at the given distance in pixels: 1 inside the core and falling off with `smoothstep` to 0 at the end of the falloff; 0 for negative or non-finite distances. |
| `float alfaOculto(float distancia,float x,float y,const Parametros & p)` | Returns the alpha of the dotted line of the occluded part at pixel (`x`, `y`): `alfaOculto` in half of each diagonal period within the thickness, and 0 otherwise. |
| `float distanciaVista(float profundidad,float p10,float p14,bool ortografica)` | Converts a z-buffer depth in [0, 1] to a positive view distance using elements 10 and 14 of the projection, in perspective or orthographic; returns 0 if the denominator is null. |
| `float margen(float distancia)` | Returns the depth margin for considering a fragment visible: 0.2 % of the distance with a minimum of 0.01. |
| `bool esVisible(float distanciaObjeto,float distanciaEscena)` | Indicates whether the object's fragment is in front of what is visible in the scene, with the depth margin for that distance. |

### [`Rendering/Escena/ResaltadoSeleccion.cpp`](../../FunshiEngineGL/src/Rendering/Escena/ResaltadoSeleccion.cpp)

#### Free and internal functions

| Function | Description |
|---|---|
| `float acotar(float v,float minimo,float maximo)` | Returns the value clamped to [`minimo`, `maximo`]. |
| `float smoothstep(float a,float b,float x)` | Returns the cubic smooth interpolation of `x` between `a` and `b`; if `b <= a` it returns a step at `a`. |

### [`Rendering/Escena/SceneRenderer.h`](../../FunshiEngineGL/src/Rendering/Escena/SceneRenderer.h)

#### `class SceneRenderer`

Scene render pass that consumes the `GameObject` instances only as data through a `FrameContext`. Owns the `MeshRenderer` and the grid, shadow, sprite, tilemap, terrain, particle, 3D canvas and impostor renderers, the static batch cache, the Hi-Z occlusion, the screen effects, and the preview and highlight targets, and accesses the GPU only through `IRenderBackend`.

| Function | Description |
|---|---|
| `explicit SceneRenderer(Rendering::Backend::IRenderBackend & backend)` | Constructs the renderer on the injected backend: creates the `MeshRenderer` and the effects pass and assigns the backend to all internal renderers. |
| `~SceneRenderer()` | Default destructor: releases the renderers and targets it owns. |
| `void setTextureManager(TextureManager * textureManager)` | Injects the shared texture manager into the `MeshRenderer`, the sprite, tilemap, terrain, particle and 3D canvas renderers, and the effects pass. |
| `void setResolvedorMateriales(IResolutorMateriales * resolvedor)` | Injects into the `MeshRenderer` the resolver that decides the material of each region of a mesh. |
| `void setGestorShaders(Rendering::GestorShaders * gestorShaders)` | Stores the shader manager and distributes it to the effects pass, the `MeshRenderer`, the impostors, the global line renderer and the sprite, tilemap, terrain, particle and 3D canvas renderers. |
| `Rendering::TerrenoRenderer & getTerrenoRenderer()` | Returns the internal `TerrenoRenderer`, which the brush tool uses to upload the modified area and draw the brush ring. |
| `void render(const FrameContext & ctx,GameObject * activeCameraObject,CameraComponent * camara)` | Renders the frame from the active camera: prepares the shadows, draws the previews, gathers the highlight and resolves the screen effects, and then draws the main pass to the panel target or to the window, going through its own target when there are effects, highlight or occlusion. If the context carries a reservation for the panel target, it reserves it with `resizeReservando` and draws into the sub-rectangle of the requested size. |
| `const std::vector<std::unique_ptr<RenderTarget>> & viewportTargets() const` | Returns the render targets of the camera previews generated in the last frame; empty when the frame has no editor interface. |
| `const std::vector<GameObject * > & viewportObjects() const` | Returns the camera objects that generated each preview, in the same order as `viewportTargets()`. |
| `const Rendering::CacheLotesPorVista & lotesEstaticos() const` | Returns the static batch caches of the main pass and of each preview. |
| `void limpiarCachesEscena()` | Releases the GPU caches tied to the current scene (static batches, impostors, tilemap and `MeshRenderer` meshes, particles, canvases and terrains) without discarding shared shaders or textures. |
| `void purgarTexturasExpiradas()` | Asks the `MeshRenderer` to release the expired shared textures. |
| `void destruir()` | Releases, with the graphics context active, all of the renderer's GPU resources: batches, impostors, grid, effects, skybox cubemap and cube, sprites, particles, canvases, tilemaps, terrains, the line renderer's shader and the highlight targets and programs. |
| `static void colorFondo(const FrameContext & ctx,float out[3])` | Writes to `out` the frame's clear color: the context's color if it provides one, or the effective background of the appearance profile (black if there is no profile either). |
| `void dibujarViewportsPrevios(const FrameContext & ctx)` | For each camera with an active preview, draws the scene into a 400x250 target, reusing the previous frame's target for the same object, and replaces the lists of targets and objects. Does nothing if the backend is not available. Without an editor interface (`hayInterfazEditor` false) it links each preview camera to its object, but draws nothing, creates no targets and leaves the lists empty. At the end it evicts the static batch caches of the previews that were not drawn in the frame. |
| `void dibujarEscena(const FrameContext & ctx,const float view[16],const float projection[16],GameObject * camaraOjo,int viewportAncho,int viewportAlto,bool esPasadaPrincipal)` | Draws the scene with the given view and projection: configures the line renderer and the horizon, draws the sky (outside 2D) and the grid, sets the fog and the lights, and draws objects, terrains, tilemaps, sprites (in mesh mode if applicable), particles, 3D canvases and, in the main pass, the axis guide. The objects use the static batch cache of the view: the main one or that of the preview camera. |
| `void prepararLucesFrame(const FrameContext & ctx)` | Passes the frame's lights and the global ambient light to the `MeshRenderer`. |
| `void prepararSombras(const FrameContext & ctx,CameraComponent * camara)` | Builds the `PasadaSombras` input with the lights and their owners, the objects, the terrains (outside 2D), the framebuffer size and the camera's position and forward direction, and runs the pass that generates the frame's depth maps. |
| `void dibujarGameObjectsConOjo(const FrameContext & ctx,GameObject * camaraOjo,const float view[16],const float projection[16],int anchoPx,int altoPx)` | Draws the objects' meshes applying the culling rules of `ConfigRendimiento`, cluster culling, Hi-Z occlusion, draw order, instancing, static batches and impostors according to the configuration; then draws the debug markers and finally the foreground and overlay layers with the foreground projection after clearing the depth. With sorting, instancing or batching enabled it resolves the material of each region of each visible mesh only once and uses it for sorting, instancing, batching and drawing. |
| `void dibujarObjectConOjo(const FrameContext & ctx,GameObject * object,GameObject * camaraOjo,const float view[16],const float projection[16],bool mallas=true,bool marcadores=true)` | Processes an active object: if `mallas` is true it resolves its mesh, culls it or sends it to the impostor list, to its layer's pending list or draws it directly with the chosen level of detail; if `marcadores` is true it draws the light and camera markers and the visible collider. |
| `bool cajaMalla(const Mesh * malla,const float modelo[16],glm::vec3 & minimo,glm::vec3 & maximo)` | Computes the world box of the mesh with the given matrix, caching the local box per mesh according to its vertex count and geometry revision. Returns `false` if the mesh is null, has bones, or its bounds cannot be computed. |
| `bool descartarMalla(const FrameContext & ctx,GameObject * object,const glm::vec3 & minimo,const glm::vec3 & maximo)` | Indicates whether the object with that box is not drawn due to frustum, distance, size or occlusion, recording the reason in the statistics. The selected object is never culled. |
| `void dibujarCanvas3D(const FrameContext & ctx,const float view[16],const float projection[16],GameObject * camaraOjo,int viewportAncho,int viewportAlto,bool esPasadaPrincipal)` | Draws the canvases in camera mode (only from their camera or in the editor view) and in world mode, sorted from farthest to nearest; in the editor's main pass it adds the outline of the selected canvas and of the selected element. |
| `void dibujarParticulas(const FrameContext & ctx,const float view[16],const float projection[16])` | Draws the particles of the scene's system if it exists and has particles. |
| `void dibujarSprites(const FrameContext & ctx,const float view[16],const float projection[16])` | Collects the active objects with a `SpriteRenderer`, stably sorts them by the Z of their world matrix (back to front) and draws each sprite with its texture, tint, size, UV rectangle (flipped if it has horizontal flipping) and filter. It draws them in runs of consecutive sprites with the same texture, filter, region and tint (`agruparSpritesContiguos`), each run with `SpriteRenderer::dibujarLote`, without changing the order. |
| `void dibujarTilemaps(const FrameContext & ctx,const float view[16],const float projection[16])` | Collects the active objects with a `Tilemap` and a baked mesh, stably sorts them by the Z of their world matrix and draws each mesh with its tileset image. |
| `void dibujarTerrenos(const FrameContext & ctx,const float view[16],const float projection[16])` | Starts the `TerrenoRenderer` frame and draws each active `Terreno` component with data using its object's world matrix and the `MeshRenderer` light environment. |
| `bool recogerResaltado(const FrameContext & ctx)` | Gathers the meshes (with their bones if there is a pose), sprites and tilemaps of the selected object and its active descendants. Returns `true` if there is something to highlight; `false` if there is no selection, debug visuals are not shown or the shaders failed. |
| `std::vector<Rendering::EfectoResuelto> resolverEfectosComponentes(const FrameContext & ctx,GameObject * camaraObjeto,CameraComponent * camara)` | Collects the `EfectoPantalla` components of active objects with their world matrix and resolves them for the rendering camera, updating their weights and fades. Returns the list of resolved effects, empty if there is no camera or no effects. |
| `void dibujarResaltado(const FrameContext & ctx,const float view[16],const float projection[16],RenderTarget & destino,int ancho,int alto)` | Draws the selection outline over `destino` in three steps: silhouette in a mask compared with the scene depth (visible and occluded), distance to the mask in a separate pass and composition of the outline with alpha. Marks the highlight as failed if its shaders cannot be obtained. |
| `bool dibujarVentanaConResaltado(const FrameContext & ctx,GameObject * activeCameraObject,CameraComponent * camara)` | Draws the main pass into its own target of the window's size, applies the highlight and copies the result to the window with the `copia_pantalla` shader. Returns `false` if there is no shader manager, valid size, copy shader or target. |
| `void dibujarMarcadorLuz(GameObject * object,const Apariencia * apariencia)` | Draws a wireframe octahedron of radius 0.5 at the object's position, with the profile's light marker color or the default yellow. |
| `void dibujarMarcadorCamara(const FrameContext & ctx,GameObject * object)` | Draws in wireframe the frustum of the object's camera (truncated pyramid in perspective or box in orthographic) with the aspect of the target or of ImGui and the profile's camera marker color or the default cyan. |
| `void dibujarCielo(const FrameContext & ctx,const float view[16],const float projection[16],const float camaraMundo[3])` | Draws the scene background without writing depth: the cubemap of the first visible `Skybox` if it has the six faces and can be drawn, or otherwise the procedural gradient sky with a full-screen triangle and the profile's effective parameters. Does nothing without an appearance profile. |
| `bool dibujarSkyboxCubemap(const Skybox * skybox,const float view[16],const float projection[16])` | Draws the `Skybox` cubemap on a cube centered on the camera (view without translation, less-or-equal depth comparison and no depth writes), reloading it when the paths-and-dates key changes, checked at most once per second. Returns `false` if any face is missing, the cubemap could not be loaded or the shader or mesh is missing. |
| `bool cargarCubemap(const std::string rutas[6])` | Decodes the six faces as RGBA with stb_image and creates the cubemap texture with mipmaps. Returns `false` and reports on `stderr` if any face cannot be read, they are not square or do not have the same size, or if the backend does not create the texture. |
| `void dibujarGuiaEje(const FrameContext & ctx,const float camaraMundo[3])` | Draws the guide line of the active axis over the selected object, in global or local coordinates, up to the horizon with the grid's fade and the axis color adjusted for contrast with the grid or the background. |
| `void dibujarGrillaEditor(const FrameContext & ctx,const float camaraMundo[3],const float projection[16])` | If the grid is enabled, draws the 2D grid in 2D mode or that of the first object with a `Grid` component. |
| `void dibujarGrilla2D(const FrameContext & ctx,const float camaraMundo[3],const float projection[16])` | Draws a grid on the XY plane covering the orthographic view, with a step that grows by factors of 5 to limit density, major lines every 5 and the X and Y axes colored, with gray colors according to the background's lightness. |
| `void dibujarGrilla(const FrameContext & ctx,GameObject * object,const float camaraMundo[3])` | Draws the infinite grid of the object's `Grid` component with its world matrix, the profile's effective color and the fade of the current radius. Does nothing if the grid is not visible or the profile is missing. |
| `static float radioDifuminado(const FrameContext & ctx)` | Returns the floor blur radius of the appearance profile (or the default value without a profile), bounded by `Difuminado::desdeRadio`. |
| `bool colorReferenciaGuia(const FrameContext & ctx,float out[3]) const` | Writes to `out` the color against which the axis guide contrast is measured: the effective color of the first grid if it is visible, or the background color. Returns `false` if there is no appearance profile or `out` is null. |
| `bool oclusionPedida() const` | Indicates whether occlusion is enabled in the performance configuration and the backend supports asynchronous readback. |

#### `struct SceneRenderer::FrameContext`

Scene data for a render frame, valid only during `render`: object list, appearance profile, `AssetManager`, time delta, selection, lights and their owners, framebuffer size and optional panel target, axis guide, 2D mode, particle system, scene properties, background color, game camera, editor view flags, grid and wireframe mode, interface scale, and whether there is an editor interface that shows the camera previews. Optionally it carries the registry that owns the list: with it, the terrain, tilemap, sprite and 3D canvas passes traverse its per-type views instead of the whole list.

#### `struct SceneRenderer::MallaPendiente`

Visible mesh accumulated for drawing later: object, mesh, model matrix, far and center distance, world center and level of detail.

#### `struct SceneRenderer::CajaCacheMalla`

Cached local box of a mesh together with the vertex count and the geometry revision with which it was computed.

#### `struct SceneRenderer::MallaResaltada`

Mesh to highlight: mesh, model matrix, and optional bone matrices with their count.

#### `struct SceneRenderer::SpriteResaltado`

Sprite to highlight with its model matrix.

#### `struct SceneRenderer::TilemapResaltado`

Tilemap to highlight with its model matrix and the path of its tileset.

### [`Rendering/Escena/SceneRenderer.cpp`](../../FunshiEngineGL/src/Rendering/Escena/SceneRenderer.cpp)

#### `struct SceneRenderer::render::PasadaEscena`

Local guard of `render` that opens a scene pass in the global statistics and measures the drawing time while it lasts, closing the pass when leaving through any path.

| Function | Description |
|---|---|
| `PasadaEscena()` | Opens a scene pass in `Estadisticas::global()` and starts the drawing timer. |
| `~PasadaEscena()` | Closes the scene pass in the global statistics; the timer adds the elapsed draw time. |

#### `struct SceneRenderer::render::FinFrameCanvas`

Local guard of `render` that, on exit, calls `finFrame()` of the 3D canvas renderer to free the batches of the canvases not drawn in the frame.

| Function | Description |
|---|---|
| `~FinFrameCanvas()` | Calls `finFrame()` of the referenced `CanvasRenderer3D`. |

### [`Rendering/Escena/SceneRendererCanvas.cpp`](../../FunshiEngineGL/src/Rendering/Escena/SceneRendererCanvas.cpp)

#### `struct SceneRenderer::dibujarCanvas3D::Visible`

Canvas visible in the pass: object, plane where it is drawn, and distance from its center to the eye.

#### Free and internal functions

| Function | Description |
|---|---|
| `void agregarRect(LineBuilder & builder,const PlanoCanvas & plano,float x,float y,float w,float h,const glm::vec3 & ojo,const float color[4])` | Adds to the line builder the closed outline of the given rectangle on the canvas plane, with the corners slightly offset toward the eye. |

### [`Rendering/Escena/SceneRendererDetalle.h`](../../FunshiEngineGL/src/Rendering/Escena/SceneRendererDetalle.h)

#### Free and internal functions

| Function | Description |
|---|---|
| `static std::int64_t mtimeSegundos(const std::string & ruta)` | Returns the file's last modification date as a count of the file system clock since its epoch, or 0 if it does not exist or cannot be queried. |

### [`Rendering/Escena/SceneRendererObjetos.cpp`](../../FunshiEngineGL/src/Rendering/Escena/SceneRendererObjetos.cpp)

#### `struct SceneRenderer::dibujarSprites::Entrada`

Sprite to draw with its sorting Z and its world matrix.

#### `struct SceneRenderer::dibujarTilemaps::Entrada`

Tilemap to draw with its world matrix, its sorting Z and the path of its tileset.

#### Free and internal functions

| Function | Description |
|---|---|
| `bool objetoEstaticoElegibleParaLote(GameObject * obj,const Mesh * malla)` | Indicates whether the object can be combined into a static batch: non-empty mesh with normals, without bones or modified geometry and with up to `kMaxTriangulosPieza` triangles, without animators, without a rigid body with mass and without scripts on it or its ancestors. |

### [`Rendering/Escena/SceneRendererResaltado.cpp`](../../FunshiEngineGL/src/Rendering/Escena/SceneRendererResaltado.cpp)

#### Free and internal functions

| Function | Description |
|---|---|
| `bool esParteDeLaSeleccion(GameObject * objeto,GameObject * seleccionado)` | Indicates whether the object is the selected one or descends from it, walking up to 1024 parent levels. |

## Rendering/Estadisticas

The engine's per-frame performance counters. `Estadisticas` accumulates draw calls, triangles, objects culled by reason, batches, impostors, clusters, shadow maps and draw and physics times, closes each frame and maintains a moving average read by the viewport overlay and the control channel's `stats` command.

### [`Rendering/Estadisticas/EstadisticasCuadro.h`](../../FunshiEngineGL/src/Rendering/Estadisticas/EstadisticasCuadro.h)

#### `enum Rendering::MotivoDescarte`

Reason why an object was not drawn: `Frustum`, `Distancia`, `Tamano` or `Oclusion`; `Cantidad` is the number of reasons.

#### `struct Rendering::EstadisticasFisica`

State of the physics simulation in a frame: active and sleeping bodies, broadphase pairs, and whether the substep cap was reached.

#### `struct Rendering::EstadisticasCuadro`

Counters of a frame: draw calls and triangles of the scene and of other views, objects drawn and culled by reason, instances, static batches, impostors, clusters, shadow passes (drawn and reused), CPU drawing, physics and frame times in milliseconds, and the physics state.

| Function | Description |
|---|---|
| `std::uint32_t totalDescartados() const` | Returns the sum of objects culled for all reasons. |

#### `class Rendering::Estadisticas`

Global render statistics accumulator. Adds up the counters of the current frame from the main thread, on closing it stores it as the last frame and in a circular history of `kVentana` (60) frames for computing averages, and keeps the capabilities of the graphics context.

| Function | Description |
|---|---|
| `static Estadisticas & global()` | Returns the single instance of `Estadisticas`, created on first use. |
| `void cerrarCuadro(float msCuadro)` | Closes the current frame with its duration `msCuadro`: stores it as the last frame and in the history, increments the total and starts an empty frame that keeps the physics state; also closes any open scene pass. |
| `void registrarDibujo(std::uint64_t triangulos)` | Counts one draw call with its triangles: inside a scene pass it adds to the scene counters, and outside it to those of other views. |
| `void abrirPasadaEscena()` | Opens a scene pass (nestable): the recorded draws count toward the scene. |
| `void cerrarPasadaEscena()` | Closes an open scene pass; does not go below zero. |
| `bool enPasadaEscena() const` | Indicates whether at least one scene pass is open. |
| `void registrarObjetoDibujado(std::uint32_t n=1)` | Adds `n` drawn objects to the current frame. |
| `void registrarDescarte(MotivoDescarte motivo)` | Counts one object culled for the given reason; ignores out-of-range values. |
| `void registrarInstancias(std::uint32_t n)` | Adds `n` drawn instances to the current frame. |
| `void registrarLoteEstatico(std::uint32_t objetosAgrupados)` | Counts one drawn static batch and adds the objects grouped in it. |
| `void registrarImpostores(std::uint32_t dibujados,std::uint32_t horneados=0)` | Adds the impostors drawn and baked in the current frame. |
| `void registrarClusteres(std::uint32_t dibujados,std::uint32_t descartados)` | Adds the large-mesh clusters drawn and culled in the current frame. |
| `void registrarMapaSombra()` | Counts one drawn depth pass (a shadow map or one face of a cubemap). |
| `void registrarMapaSombraReutilizado(std::uint32_t pasadas=1)` | Adds shadow passes that were not drawn because the previous frame's map was reused. |
| `void registrarMapaSombraEstaticoReutilizado(std::uint32_t pasadas=1)` | Adds shadow passes in which the static map was copied and only the dynamic objects were redrawn. |
| `void sumarMallasEnSombra(std::uint32_t n)` | Adds `n` meshes drawn in shadow passes. |
| `void sumarMsDibujo(float ms)` | Adds CPU milliseconds to the draw time of the current frame. |
| `void sumarMsFisica(float ms)` | Adds CPU milliseconds to the physics time of the current frame. |
| `void fijarFisica(const EstadisticasFisica & f)` | Replaces the physics state of the current frame. |
| `void fijarCapacidades(const CapacidadesGrafico & c)` | Stores the graphics context's capabilities; `reiniciar` does not clear them. |
| `const CapacidadesGrafico & capacidades() const` | Returns the stored capabilities of the graphics context. |
| `const EstadisticasCuadro & ultimo() const` | Returns the counters of the last closed frame. |
| `EstadisticasCuadro promedio() const` | Returns the average of the frames in the history (up to 60), with the counters rounded to the nearest integer and the physics state of the last frame; if there are no frames it returns zeroed counters. |
| `int cuadrosEnPromedio() const` | Returns how many frames are included in the current average. |
| `std::uint64_t cuadrosTotales() const` | Returns the total number of frames closed since the last reset. |
| `void reiniciar()` | Resets all counters, the history and the totals to zero, keeping the graphics context capabilities. |

#### `class Rendering::CronometroEstadisticas`

Scoped timer: measures the time between its construction and its destruction and adds it to the drawing or physics time of `Estadisticas::global()`.

| Function | Description |
|---|---|
| `explicit CronometroEstadisticas(Destino destino)` | Stores the destination and the start instant of the measurement. |
| `~CronometroEstadisticas()` | Computes the milliseconds elapsed since construction and adds them to the draw or physics time of the global statistics. |
| `CronometroEstadisticas(const CronometroEstadisticas &) = delete` | Deleted copy constructor: `CronometroEstadisticas` cannot be copied. |
| `CronometroEstadisticas & operator =(const CronometroEstadisticas &) = delete` | Deleted copy assignment operator: `CronometroEstadisticas` cannot be copied. |

#### `enum Rendering::CronometroEstadisticas::Destino`

Counter to which the measured time is added: `Dibujo` or `Fisica`.

### [`Rendering/Estadisticas/EstadisticasCuadro.cpp`](../../FunshiEngineGL/src/Rendering/Estadisticas/EstadisticasCuadro.cpp)

#### Free and internal functions

| Function | Description |
|---|---|
| `std::int64_t ahoraNs()` | Returns the current instant of the monotonic clock (`steady_clock`) in nanoseconds. |

## Rendering/Lineas

Drawing of thick editor lines with the modern OpenGL pipeline: each segment is expanded into a two-triangle quad whose pixel width is resolved by the shader. Includes the CPU geometry builder, the GPU batch, the line renderer with its shader, the infinite grid with radial fading and the objects' axis guides.

### [`Rendering/Lineas/GrillaRenderer.h`](../../FunshiEngineGL/src/Rendering/Lineas/GrillaRenderer.h)

#### `class GrillaRenderer`

Editor grid renderer: an infinite plane with fixed spacing (minor lines every unit and major ones every 5) clipped to a horizon circle centered on the camera, with per-vertex radial fading and colored X, Y and Z axes. Keeps one `LineBuilder` and one `LineBatch` per line width (1, 2 and 3 px) and only rebuilds the geometry when the local camera, the radius or the color changes.

| Function | Description |
|---|---|
| `explicit GrillaRenderer(Rendering::Backend::IRenderBackend & backend)` | Constructor: stores the injected render backend and creates with it the three line batches (minor, major and axes). |
| `~GrillaRenderer()` | Destructor: discards the CPU geometry by calling `destruir`; the batches release their GPU resources in their own destructors. |
| `void dibujar(const float model[16],const float colorGrilla[3],const float camaraMundo[3],const Difuminado & dif)` | Draws the grid with the `model` matrix of the "Grilla" object: transforms the camera to local space, clamps the fade, rebuilds and re-uploads the geometry only if the key changed (camera, radius, subdivisions or color) and draws the three batches with widths of 1, 2 and 3 px with blending enabled. Does nothing if any pointer is missing or the backend is not available. |
| `void destruir()` | Empties the CPU geometry of the three widths and invalidates the cache key, so that the next call to `dibujar` rebuilds the grid. |
| `void reconstruir(const float color[3],float camX,float camZ,const Difuminado & dif)` | Rebuilds the whole geometry for the given color, local camera and blur: secondary and main lines within the radius on X and Z, X and Z axes on the plane and a vertical segment of the Y axis with the alpha corresponding to the distance from the camera to the origin. |

### [`Rendering/Lineas/GrillaRenderer.cpp`](../../FunshiEngineGL/src/Rendering/Lineas/GrillaRenderer.cpp)

#### Free and internal functions

| Function | Description |
|---|---|
| `void agregarSegmentoRGBA(LineBuilder & out,const float color[3],float ax,float az,float alphaA,float bx,float bz,float alphaB)` | Adds to the `LineBuilder` a grid segment on the Y = 0 plane between (`ax`, `az`) and (`bx`, `bz`) with the given color and a different alpha at each end, which the batch interpolates along the segment. |
| `void emitirLineaPlano(LineBuilder & out,const float color[3],float fija,float camX,float camZ,bool variaZ,const Difuminado & dif)` | Emits a grid line parallel to Z (if `variaZ`) or to X, located at coordinate `fija`, clipped to the circle of radius `dif.fin` centered on the camera and subdivided into `kSubdivisiones` segments with each vertex's alpha according to its radial distance. Emits nothing if the line is outside the circle. |
| `void colorEjeConContraste(int eje,const float colorGrilla[3],float out[3])` | Writes to `out` the RGB color of the given axis (X red, Y green, Z blue) adjusted for contrast against the effective grid color, using `GuiaEje::colorEfectivo`. |

### [`Rendering/Lineas/GuiaEje.h`](../../FunshiEngineGL/src/Rendering/Lineas/GuiaEje.h)

#### `struct GuiaEje::Eje`

Line of an axis guide: origin (world position of the object) and unit direction.

#### Free and internal functions

| Function | Description |
|---|---|
| `bool calcularEje(const float matrizGlobal[16],int eje,bool coordenadasGlobales,Eje * out)` | Computes into `out` the line of the guide for axis `eje` from the column-major global matrix: the origin is the translation and the direction is the world axis in global mode or the normalized axis column in local mode. Returns `false` without modifying `out` if the axis is not valid, the matrix has non-finite values, or the column is degenerate. |
| `void emitir(LineBuilder & out,const Eje & eje,const float camaraMundo[3],const float color[3],const Difuminado & dif)` | Adds to `out` the axis guide analytically clipped to the horizon sphere centered on the camera and to the ground plane (Y = −0.5), subdivided into `dif.subdivisiones` segments with each vertex's alpha according to its 3D distance to the camera. Emits nothing if the data is not valid or the line is outside the horizon or below the ground. |
| `void colorEje(int eje,float rgba[4])` | Writes to `rgba` the opaque base color of the axis: X red, Y green, Z blue, and white for an invalid axis; does nothing if `rgba` is `nullptr`. |
| `void colorEfectivo(int eje,const float referencia[3],float rgba[4])` | Writes to `rgba` the axis base color adjusted for contrast against the `referencia` color with `AparienciaUtil::ejeContraste`; with a null `referencia` it leaves the base color and with a null `rgba` it does nothing. |

### [`Rendering/Lineas/LineBatch.h`](../../FunshiEngineGL/src/Rendering/Lineas/LineBatch.h)

#### `class LineBatch`

GPU side of a `LineBuilder`: owns through RAII an opaque handle to the backend's line batch (VAO and VBO in OpenGL 3) and its vertex count. It is reused by the grid, the markers and the colliders frame after frame, uploading the geometry the first time and updating it afterwards, with a single draw call per pass.

| Function | Description |
|---|---|
| `void destroy()` | Destroys the batch in the backend if it exists, invalidates the handle and sets the vertex count to zero. |
| `explicit LineBatch(Rendering::Backend::IRenderBackend & backend)` | Constructor: stores the backend with which resources are created and destroyed, without creating any yet. |
| `~LineBatch()` | Destructor: releases the batch's GPU resource if it exists. |
| `LineBatch(const LineBatch &) = delete` | Deleted copy constructor: `LineBatch` cannot be copied. |
| `LineBatch & operator =(const LineBatch &) = delete` | Deleted copy assignment operator: `LineBatch` cannot be copied. |
| `LineBatch(LineBatch && other)` | Move constructor: takes the backend, handle and vertex count from `other` and leaves `other` without the resource. |
| `LineBatch & operator =(LineBatch && other)` | Move assignment: releases its own resource and takes the backend, the handle and the vertex count from `other`, which is left without a resource. Returns `*this`. |
| `void upload(const LineBuilder & builder)` | Creates a new resource in the backend with the builder's vertices, first releasing the previous one; if the builder is empty it does nothing. |
| `void update(const LineBuilder & builder)` | Re-uploads the builder's geometry onto the existing resource, or creates it with `upload` if it does not exist yet. With an empty builder it sets the vertex count to 0 and keeps the resource. |
| `bool isUploaded() const` | Indicates whether the batch has a resource created in the backend. |
| `std::size_t getVertexCount() const` | Returns the number of uploaded vertices. |
| `void draw() const` | Draws the batch as triangles through the backend; does nothing if there is no resource or vertices. |

### [`Rendering/Lineas/LineBuilder.h`](../../FunshiEngineGL/src/Rendering/Lineas/LineBuilder.h)

#### `class LineBuilder`

CPU builder of thick line geometry (grid, light and camera markers, collider wireframes): each segment is converted into six vertices of 12 floats with the start and end points, the side, the advance and the RGBA color, which the shader expands into a quad. It does not depend on OpenGL or glm, so it can be tested without a window.

| Function | Description |
|---|---|
| `static std::size_t stride()` | Returns the size in bytes of a vertex (12 floats), used as the VAO stride. |
| `static std::size_t offsetInicio()` | Returns the byte offset of the start point within the vertex (0). |
| `static std::size_t offsetFin()` | Returns the byte offset of the end point within the vertex (3 floats). |
| `static std::size_t offsetLado()` | Returns the byte offset of the side attribute within the vertex (6 floats). |
| `static std::size_t offsetAvance()` | Returns the byte offset of the advance attribute within the vertex (7 floats). |
| `static std::size_t offsetColor()` | Returns the byte offset of the RGBA color within the vertex (8 floats). |
| `void limpiar()` | Discards the accumulated geometry while keeping the reserved capacity. |
| `void agregarSegmento(const float inicio[3],const float fin[3],const float rgba[4])` | Adds a segment with the same RGBA color at both ends. |
| `void agregarSegmento(const float inicio[3],const float fin[3],const float rgbaInicio[4],const float rgbaFin[4])` | Adds a segment with an RGBA color at each end, which the quad interpolates along the segment; ignores the call if any pointer is null. |
| `void agregarPolilinea(const float * puntos,std::size_t cantidad,bool cerrada,const float rgba[4])` | Adds a polyline of `cantidad` contiguous XYZ points with a single color, joining the last with the first if `cerrada`; adds nothing if there are fewer than two points or any pointer is null. |
| `void agregarPolilineaVertices(const float * puntosRGBA,std::size_t cantidad,bool cerrada)` | Adds a polyline with per-vertex color from 7-float points (XYZ and RGBA), closing it if `cerrada`; adds nothing if there are fewer than two points or the pointer is null. |
| `void agregarAristas(const float * vertices,std::size_t cantidad,const int * aristas,std::size_t pares,const float rgba[4])` | Adds one segment for each pair of indices in `aristas` over the list of XYZ vertices, with a single color; ignores negative or out-of-range indices. |
| `void agregarAristasColoreadas(const float * verticesRGBA,std::size_t cantidad,const int * aristas,std::size_t pares)` | Adds one segment for each pair of indices in `aristas` over 7-float vertices (XYZ and RGBA), with each vertex's color at its end; ignores negative or out-of-range indices. |
| `void agregarCaja(const float centro[3],const float semilado[3],const float rgba[4])` | Adds the 12 wireframe edges of an axis-aligned box defined by `centro` and `semilado`, with a single color; ignores the call if any pointer is null. |
| `bool vacio() const` | Indicates whether there is no accumulated geometry. |
| `std::size_t cantidadVertices() const` | Returns the number of accumulated vertices (floats divided by 12). |
| `std::size_t cantidadSegmentos() const` | Returns the number of accumulated segments (vertices divided by 6). |
| `const float * vertices() const` | Returns a pointer to the vertex floats, or `nullptr` if there is no geometry. |
| `std::size_t bytes() const` | Returns the size in bytes of the accumulated vertices. |
| `void agregarQuad(const float a[3],const float b[3],const float rgbaA[4],const float rgbaB[4])` | Adds the six vertices of the two triangles that cover the segment `a`–`b`, with each vertex's side and advance and the color of the corresponding end (`rgbaA` at advance 0 and `rgbaB` at advance 1). |
| `void copiarEndpoint(std::size_t base,const float punto[3])` | Copies the three components of an XYZ point into the vertex floats starting at `base`. |

### [`Rendering/Lineas/LineRenderer.h`](../../FunshiEngineGL/src/Rendering/Lineas/LineRenderer.h)

#### `class LineRenderer`

Engine line renderer with the modern pipeline (VBO/VAO and the `linea` shader): uploads the pass matrices, the viewport, the width in pixels and the fade horizon, and draws batches with blending. Consumers own their own `LineBuilder` and `LineBatch`; the active instance is accessed with `lineRenderer()`.

| Function | Description |
|---|---|
| `LineRenderer()` | Default constructor. |
| `~LineRenderer()` | Default destructor. |
| `bool available() const` | Indicates whether the line shader is loaded and the renderer can draw. |
| `void setGestorShaders(Rendering::GestorShaders * gestorShaders)` | Assigns the engine's shader manager from which the line program is obtained; without a manager the renderer does not draw. |
| `void setVista(const float view[16],const float projection[16])` | Stores the pass's view and projection matrices and computes the camera position from the inverse of the view; if either is null it marks the view as invalid and nothing is drawn. |
| `void setViewport(int width,int height)` | Stores the pixel size of the target framebuffer, used to convert the line width to NDC; non-positive values are stored as 0. |
| `void setHorizonteVisual(float inicio,float fin)` | Sets the start and end distances of the distance fade; if the values are not finite or `fin` is not positive it uses 0 and 150, and otherwise clamps `inicio` to [0, `fin`]. |
| `void dibujar(const LineBatch & batch,const float model[16],float anchoPx)` | Draws an already-uploaded batch with width `anchoPx`, using `model` as the object matrix or the identity if it is null, with blending enabled during drawing. Does nothing if the batch is empty or `preparar` fails. |
| `void dibujar(LineBuilder & builder,LineBatch & batch,const float model[16],float anchoPx)` | Initializes the renderer, uploads the builder to the batch reusing its resource and draws it with `model` and `anchoPx`; does nothing if the builder is empty or initialization fails. |
| `void reset()` | Releases the line shader, for example when resetting the graphics context. |
| `bool inicializar()` | Gets the `linea` shader from the shader manager the first time, after initializing the backend. Does not throw exceptions: if it fails it logs the error in diagnostics and returns `false`; returns `true` if the shader is available. |
| `bool preparar(const float model[16],float anchoPx)` | Activates the shader and uploads the common uniforms (matrices, viewport, width, near plane, camera position and horizon). Returns `false` if there is no shader, the view is not valid or the viewport has no size. |

#### Free and internal functions

| Function | Description |
|---|---|
| `LineRenderer & lineRenderer()` | Returns the engine's active `LineRenderer`, a single static instance used, for example, by the collision components to draw their gizmos from the GUI. |

## Rendering/LuzHorneada

Mesh preparation for baked lighting. Generates with xatlas a second set of non-overlapping UV coordinates for lightmaps, computes a signature of the source mesh and saves or loads the result in a binary cache file validated by that signature.

### [`Rendering/LuzHorneada/UvLightmap.h`](../../FunshiEngineGL/src/Rendering/LuzHorneada/UvLightmap.h)

#### `struct Rendering::OpcionesUv2`

Options for generating the second UV set for lightmaps: texel density per world unit (`texelesPorUnidad`, 16 by default) and texels of padding between islands (`relleno`, 2 by default).

#### `struct Rendering::ResultadoUv2`

Result of generating or loading the UV2 of a mesh: `ok` flag, the rebuilt mesh with `uvs2` normalized to [0, 1], the suggested lightmap size (`ancho`, `alto`) and the `firma` of the source mesh.

#### Free and internal functions

| Function | Description |
|---|---|
| `std::uint64_t firmaMalla(const Mesh & malla)` | Computes a 64-bit FNV-1a signature of the mesh from vertices, normals, UVs, indices and each submesh's ranges. Used to validate that a cached UV2 file corresponds to the current mesh. |
| `ResultadoUv2 generarUv2(const Mesh & malla,const OpcionesUv2 & opciones={})` | Unwraps the mesh with xatlas and returns a reindexed copy with normalized `uvs2`, the atlas size and the source signature. Returns a result with `ok = false` if the mesh is empty, is not triangular, has out-of-range indices, has skinning or xatlas fails. |
| `bool guardarUv2(const std::string & ruta,const ResultadoUv2 & r)` | Writes to `ruta` a binary file with the "FUV2" header, version, signature, atlas size, the mesh vectors and its submeshes. Returns `false` if `r.ok` is false or the write fails. |
| `bool cargarUv2(const std::string & ruta,std::uint64_t firmaEsperada,ResultadoUv2 & r)` | Reads a UV2 file saved with `guardarUv2` and stores it in `r` only if the header, version and signature match `firmaEsperada` and the data is consistent; in any other case returns `false` without modifying `r`. |

### [`Rendering/LuzHorneada/UvLightmap.cpp`](../../FunshiEngineGL/src/Rendering/LuzHorneada/UvLightmap.cpp)

#### Free and internal functions

| Function | Description |
|---|---|
| `void mezclar(std::uint64_t & h,const void * datos,std::size_t bytes)` | Applies the 64-bit FNV-1a hash over `bytes` bytes of `datos`, updating the accumulator `h`. |
| `template<class T> void mezclarVector(std::uint64_t & h,const std::vector<T> & v)` | Mixes into the hash `h` the size of the vector and, if it is not empty, the binary content of its elements. |
| `template<class T> void escribirVector(std::ofstream & out,const std::vector<T> & v)` | Writes to the binary stream the vector's size as a 64-bit integer followed by the raw content of its elements. |
| `template<class T> bool leerVector(std::ifstream & in,std::vector<T> & v)` | Reads from the binary stream a 64-bit size and that number of elements into `v`. Returns `false` if the read fails or if the size exceeds 2^28 elements. |

## Rendering/Mallas

Drawing of 3D meshes on top of the render backend. `MeshRenderer` uploads meshes to the GPU (`MeshGPU`), applies materials, textures, lights, fog and shadows, and draws with instancing, levels of detail and cluster culling; it also includes the per-material custom shader cache, the generation of levels of detail and clusters with meshoptimizer, and the atlas-baked impostors that replace distant meshes.

### [`Rendering/Mallas/CacheShadersMaterial.h`](../../FunshiEngineGL/src/Rendering/Mallas/CacheShadersMaterial.h)

#### `class Rendering::CacheShadersMaterial`

Cache of per-material custom GLSL programs, indexed by the pair of vertex and fragment paths. Reads the project sources, registers and compiles them in `GestorShaders`, checks for changes on disk at most every 500 ms to hot-recompile, and remembers errors so as not to retry every frame; on any failure it returns `nullptr` so that the standard shader is used.

| Function | Description |
|---|---|
| `void setGestorShaders(GestorShaders * gestor)` | Assigns the shader manager; if it changes, it clears the cache entries. |
| `std::shared_ptr<ShaderProgram> obtener(const std::string & rutaVertex,const std::string & rutaFragment)` | Returns the program for the pair of paths, compiling it the first time (an empty path uses the corresponding default shader) and recompiling it if the files changed on disk. Returns `nullptr` if there is no manager, both paths are empty or the compilation failed. |
| `std::string ultimoError(const std::string & rutaVertex,const std::string & rutaFragment) const` | Returns the last error message for the pair of paths, or an empty string if it compiled or was never attempted. |
| `void limpiar()` | Removes from the shader manager the programs registered by the cache and empties the entries. |
| `static std::string claveDe(const std::string & rutaVertex,const std::string & rutaFragment)` | Returns the cache key formed by the two paths separated by a newline. |
| `bool archivoCambio(const std::string & ruta,bool & existia,std::filesystem::file_time_type & mtime) const` | Checks whether the file at `ruta` appeared, disappeared or changed its modification date relative to `existia` and `mtime`, updating them. Returns `true` if there was a change; `false` with an empty path. |
| `void compilar(const std::string & rutaVertex,const std::string & rutaFragment,Entrada & entrada)` | Reads the given sources (or the default ones if the path is empty), replaces the program in the manager and obtains it compiled. If there is no manager, reading fails or compilation throws an exception, marks the entry as failed with the message and reports it in diagnostics and `std::cerr`. |

#### `struct Rendering::CacheShadersMaterial::Entrada`

Cache entry: name of the registered program, modification date and existence of each file, whether it failed, the error message and the compiled program.

### [`Rendering/Mallas/CacheShadersMaterial.cpp`](../../FunshiEngineGL/src/Rendering/Mallas/CacheShadersMaterial.cpp)

#### Free and internal functions

| Function | Description |
|---|---|
| `std::uint64_t hashFnv1a(const std::string & texto)` | Returns the 64-bit FNV-1a hash of the text. |
| `bool leerArchivoTexto(const std::string & ruta,std::string & salida)` | Reads the file at `ruta` in binary into `salida`. Returns `false` if it cannot be opened or is empty. |

### [`Rendering/Mallas/Clusteres.h`](../../FunshiEngineGL/src/Rendering/Mallas/Clusteres.h)

#### `struct Rendering::Cluster`

Chunk of a large mesh, of up to 124 triangles with contiguous indices in the EBO, with its bounding sphere and a normal cone (axis and cutoff) in model space for culling it by frustum or for facing away; a cutoff of 1 indicates that the cone does not allow culling.

#### `struct Rendering::ClusteresMalla`

Clusters of a mesh grouped by region, in the order of `Mesh::subMallas`, together with the indices reordered by cluster that replace those of the mesh in the EBO.

| Function | Description |
|---|---|
| `bool vacio() const` | Returns `true` if no region has clusters. |

#### Free and internal functions

| Function | Description |
|---|---|
| `ClusteresMalla armarClusteres(const Mesh & malla,std::size_t minimoTriangulos=kTriangulosMinimosClusteres)` | Splits each region of the mesh into clusters with meshoptimizer (64 vertices and 124 triangles, or 32 and 32 in medium regions when `minimoTriangulos` is lowered) and computes their bounds. Returns an empty result if the mesh has bones, fewer triangles than the minimum, or out-of-range indices; a region that is too small or incomplete is left without clusters. |
| `std::vector<RangoIndices> juntarRangos(const std::vector<Cluster> & clusteres,const std::vector<bool> & visibles)` | Groups the clusters marked as visible into index ranges, merging those that are contiguous in the EBO. |
| `std::vector<RangoIndices> juntarRangosAcotados(const std::vector<Cluster> & clusteres,const std::vector<bool> & visibles,std::size_t maxRangos=kMaxRangosClusteres)` | Same as `juntarRangos`, but while there are more than `maxRangos` ranges it merges the two neighbors with the smallest gap, including the intermediate indices. |
| `bool clusterVisibleEnFrustumConMargen(const float planos[6][4],const float centro[3],float radio,const float camara[3],float margenFrustum,float radioCercano,bool * enZonaCercanaOut=nullptr)` | Returns `true` if the cluster's sphere is closer than `radioCercano` to the camera or is not outside any frustum plane, enlarging the radius by a margin proportional to the size and distance. Reports in `enZonaCercanaOut` whether it fell in the near zone. |
| `bool clusterDeEspaldas(const float centro[3],float radio,const float eje[3],float corte,const float camara[3])` | Returns `true` if, with perspective projection, the cluster faces away from the camera according to its normal cone; never culls if the cutoff is greater than or equal to 1. |
| `bool clusterDeEspaldasOrto(const float eje[3],float corte,const float direccionVista[3])` | Returns `true` if, with orthographic projection, the cluster's normal cone points in the view direction; never culls if the cutoff is greater than or equal to 1. |

### [`Rendering/Mallas/DibujoModelo.h`](../../FunshiEngineGL/src/Rendering/Mallas/DibujoModelo.h)

#### `struct DibujoModelo`

Result of resolving the drawing of an object with `Model`: the mesh to draw (borrowed, retained by the `AssetManager` or the component), the world matrix derived from the global `Transform`, and whether the result is valid.

#### Free and internal functions

| Function | Description |
|---|---|
| `DibujoModelo resolverDibujoModelo(GameObject * objeto,AssetManager & assets)` | Obtains the mesh from the object's `Model` component or, if it is not loaded, requests it from the `AssetManager` by its path, and computes the world matrix with the global `Transform`. Returns `valido = false` if the model, the transform or the mesh is missing; load errors are recorded in diagnostics and `std::cerr`. |

### [`Rendering/Mallas/Impostor.h`](../../FunshiEngineGL/src/Rendering/Mallas/Impostor.h)

#### `struct Rendering::AtlasImpostor`

Layout of an impostor's orthographic views in an atlas texture: number of views, columns, rows, cell size, total dimensions, and half a texel of UV margin to prevent bleeding between cells.

#### `struct Rendering::EncuadreImpostor`

Orthographic framing of a mesh in its local space: whether it is valid, the center, the horizontal half-width (radius in XZ), the half-height and the depth of the baking camera.

#### `struct Rendering::CamaraHorneadoImpostor`

Orthographic baking camera for an azimuthal view around the Y axis: view and projection matrices, direction toward the camera, and angle in radians.

#### `struct Rendering::ClaveImpostor`

Cache key of a baked impostor: mesh identifier, vertex and index counts, materials signature, resolution and number of views.

| Function | Description |
|---|---|
| `bool operator ==(const ClaveImpostor & o) const` | Returns `true` if all the fields of both keys match. |

#### `struct Rendering::HashClaveImpostor`

Hash functor of `ClaveImpostor` for unordered containers.

| Function | Description |
|---|---|
| `std::size_t operator ()(const ClaveImpostor & k) const` | Combines all the key's fields with FNV-1a and returns the hash. |

#### `struct Rendering::MatrizBillboardImpostor`

Packed matrix of an impostor billboard instance, compatible with instance attributes 7 to 10: right and up columns scaled to the world size (with the view index in the first one), unit front and world center. It also includes the view index, the center and the world radius.

#### `enum Rendering::ModoImpostorRegla`

Impostor mode evaluated by `debeUsarImpostor`: `Automatico`, `Siempre` or `Nunca`.

#### `struct Rendering::ContextoDecisionImpostor`

Data used to decide whether an object is drawn as an impostor: global switch, screen fraction threshold, object mode, whether it has bones, whether it is transparent, whether it is outside the world layer, whether it is selected, triangle count, and screen fraction it covers.

#### Free and internal functions

| Function | Description |
|---|---|
| `AtlasImpostor calcularAtlasImpostor(int resolucionCelda,int vistas)` | Normalizes the cell resolution (power of two between 64 and 512) and the number of views (1, 4, 8 or 16) and returns the atlas with its grid (1x1, 2x2, 4x2 or 4x4), dimensions and UV margin. |
| `void rectanguloCeldaImpostor(const AtlasImpostor & atlas,int indiceVista,int & x,int & y,int & ancho,int & alto)` | Writes into `x`, `y`, `ancho` and `alto` the rectangle in pixels of the cell of view `indiceVista`, taken modulo the number of views. |
| `EncuadreImpostor calcularEncuadreImpostor(const glm::vec3 & minLocal,const glm::vec3 & maxLocal)` | Computes the framing from the local box with a 4% margin. Returns an invalid framing if the bounds are not finite, are inverted, or the box is degenerate. |
| `EncuadreImpostor calcularEncuadreImpostor(const Mesh & malla)` | Computes the framing from the mesh's local bounding box; returns an invalid one if the mesh is empty or has no bounds. |
| `CamaraHorneadoImpostor calcularCamaraHorneado(const EncuadreImpostor & encuadre,int indiceVista,int totalVistas)` | Builds the orthographic camera for view `indiceVista` of `totalVistas`, placed around the center at the corresponding azimuthal angle and looking toward it, with a projection that covers the framing. |
| `int elegirVistaImpostor(const glm::vec3 & direccionHaciaCamaraMundo,const glm::vec3 & ejeXMundo,const glm::vec3 & ejeZMundo,int totalVistas)` | Projects the direction toward the camera onto the object's X and Z axes and returns the index of the nearest azimuthal view; returns 0 with a single view or if the direction is degenerate. |
| `MatrizBillboardImpostor calcularBillboardImpostor(const EncuadreImpostor & encuadre,const float modeloMundo[16],const glm::vec3 & camaraMundo,int totalVistas)` | Builds the matrix of a cylindrical billboard around the object's Y axis facing the camera, scaled according to the world matrix, and selects the corresponding atlas view. Uses fallback axes if the camera looks exactly from above or below. |
| `bool debeUsarImpostor(const ContextoDecisionImpostor & ctx)` | Returns `false` if the object is outside the world, has bones, is transparent, has no triangles or its mode is `Nunca`, and `true` if it is `Siempre`. In automatic mode it requires the global switch, that it is not selected, at least 64 triangles and a finite screen fraction less than or equal to the threshold. |
| `Mesh construirQuadImpostor()` | Returns a unit quad mesh in [-1, 1] x [-1, 1] on Z = 0, with UVs from 0 to 1 and normal +Z. |

### [`Rendering/Mallas/Impostor.cpp`](../../FunshiEngineGL/src/Rendering/Mallas/Impostor.cpp)

#### Free and internal functions

| Function | Description |
|---|---|
| `int normalizarResolucion(int r)` | Clamps the resolution to [64, 512] and rounds it down to the nearest power of two. |
| `int normalizarVistas(int v)` | Rounds the number of views down to 16, 8, 4 or 1. |
| `void mezclarHash(std::size_t & h,std::uint64_t v)` | Mixes `v` into the hash `h` with an FNV-1a step (XOR and multiplication by the FNV prime). |
| `glm::vec3 normalizarSeguroVec(const glm::vec3 & v,const glm::vec3 & respaldo)` | Returns `v` normalized, or `respaldo` if its length is not finite or is nearly zero. |

### [`Rendering/Mallas/ImpostorRenderer.h`](../../FunshiEngineGL/src/Rendering/Mallas/ImpostorRenderer.h)

#### `class Rendering::ImpostorRenderer`

GPU service for 3D impostors: bakes each mesh with its material into two atlas `RenderTarget` objects (albedo with a transparent background, and normal map) using the backend itself, caches up to 64 atlases by `ClaveImpostor` evicting the least used one, and draws the instances as two-triangle billboards, instanced when there are two or more copies, with the lighting, shadows, fog and horizon fade of the `MeshRenderer`.

| Function | Description |
|---|---|
| `explicit ImpostorRenderer(Backend::IRenderBackend & backend)` | Creates the service on the given backend, with no shaders, quad or cache. |
| `~ImpostorRenderer()` | Default destructor: releases the atlas cache, the GPU quad and the shaders. |
| `void setGestorShaders(GestorShaders * gestorShaders)` | Assigns the shader manager; if it changes, it discards the obtained shaders and the failure flag so that they are obtained again. |
| `bool disponible() const` | Returns `true` if the backend is available, there is a shader manager and the impostor shaders did not fail. |
| `ResultadoDibujo dibujarLote(const std::vector<InstanciaPendiente> & instancias,const ContextoPasada & ctx,MeshRenderer & meshRenderer,std::vector<std::size_t> * fallidos=nullptr)` | Groups the instances by key, bakes the missing atlases (restoring the target and viewport afterwards), and draws each group with its atlas, lights and fade, instanced or one by one. Modifies the GL depth, blending, face and texture state. Adds to `fallidos` the indices that could not be drawn. |
| `void limpiarEscena()` | Empties the cache of baked atlases. |
| `void destruir()` | Releases the cache, the GPU quad and the shaders and resets the failure flag. |
| `std::size_t cantidadEnCache() const` | Returns the number of baked atlases in the cache. |
| `bool asegurarRecursos()` | Obtains the albedo baking, normal baking and drawing shaders, and uploads the impostor quad to the GPU if they are missing. If obtaining the shaders throws an exception, it logs it and marks the shaders as failed. Returns `true` if the shaders and the quad are ready. |
| `EntradaCache * hornear(const ClaveImpostor & clave,const InstanciaPendiente & representante,MeshRenderer & meshRenderer,bool wireframeActivo)` | Creates the two render targets of the atlas and draws the representative's mesh in each cell with its orthographic camera, first the albedo and then the normals, temporarily disabling wireframe mode; evicts the oldest entry if the cache is full and stores the new one. Returns `nullptr` if the mesh has no normals, the framing or the targets are invalid or a draw fails. |
| `void desalojarMasAntiguo()` | Evicts from the cache the entry with the oldest last use. |

#### `struct Rendering::ImpostorRenderer::InstanciaPendiente`

Object to draw as an impostor in the batch: the `GameObject`, its mesh, the materials signature, the model matrix and the far distance of its box (-1 if unknown).

#### `struct Rendering::ImpostorRenderer::ContextoPasada`

Pass data for drawing impostors: view and projection matrices, camera position, render target and viewport to restore after baking, whether instancing is allowed, whether wireframe mode is active, and the atlas resolution and number of views.

#### `struct Rendering::ImpostorRenderer::ResultadoDibujo`

Counters of an impostor batch: how many instances were drawn and how many atlases were baked.

#### `struct Rendering::ImpostorRenderer::EntradaCache`

Cached baked atlas: framing, atlas layout, albedo and normal render targets, material lighting properties (ambient, specular and shininess), and the frame number of last use.

### [`Rendering/Mallas/ImpostorRenderer.cpp`](../../FunshiEngineGL/src/Rendering/Mallas/ImpostorRenderer.cpp)

#### `struct Rendering::(anonymous)::PausaPasadaEscena`

RAII guard that, if the frame statistics are counting the scene pass, closes it when constructed and reopens it when destroyed, so that offscreen impostor baking is not counted as scene drawing.

| Function | Description |
|---|---|
| `PausaPasadaEscena()` | Closes the scene pass of the global statistics if it was open and remembers that it must reopen it. |
| `~PausaPasadaEscena()` | Reopens the scene pass of the global statistics if it was closed when the object was constructed. |

#### `struct Rendering::ImpostorRenderer::dibujarLote::Grupo`

Local group of `dibujarLote`: one `ClaveImpostor` and the indices of the instances that share it, in stable order.

### [`Rendering/Mallas/MeshGPU.h`](../../FunshiEngineGL/src/Rendering/Mallas/MeshGPU.h)

#### `class MeshGPU`

GPU representation of a mesh, independent of the graphics API: owns through RAII an opaque `IRenderBackend` handle with the position, normal, UV, tangent, bitangent and bone buffers, the number of uploaded indices, and how many belong to the original mesh (the rest are from levels of detail). `MeshRenderer` caches it per mesh.

| Function | Description |
|---|---|
| `void destroy()` | Destroys the mesh resource in the backend if it exists and resets the index counters to zero. |
| `explicit MeshGPU(Rendering::Backend::IRenderBackend & backend)` | Creates the object associated with the given backend, without GPU resources. |
| `~MeshGPU()` | Destroys the mesh resource in the backend. |
| `MeshGPU(const MeshGPU &) = delete` | Deleted copy constructor: `MeshGPU` cannot be copied. |
| `MeshGPU & operator =(const MeshGPU &) = delete` | Deleted copy assignment operator: `MeshGPU` cannot be copied. |
| `MeshGPU(MeshGPU && other)` | Move constructor: takes the backend, handle and counters from `other` and leaves it without the resource. |
| `MeshGPU & operator =(MeshGPU && other)` | Move assignment: destroys its own resource, takes that of `other` and leaves it without a resource. |
| `void upload(const float * vertices,std::size_t vertexCount,const float * normals,std::size_t normalCount,const float * uvs,std::size_t uvCount,const float * tangents,std::size_t tangentCount,const float * bitangents,std::size_t bitangentCount,const unsigned int * indices,std::size_t indexCount,const float * boneIds=nullptr,std::size_t boneIdCount=0,const float * boneWeights=nullptr,std::size_t boneWeightCount=0)` | Destroys the previous resource and creates in the backend the buffers with the vertex, normal, UV, tangent, bitangent, index and bone id and weight data. Does nothing if there are no indices or vertices. All indices remain as base until `fijarIndicesBase` is called. |
| `bool isUploaded() const` | Returns `true` if there is a mesh resource created in the backend. |
| `void fijarIndicesBase(std::size_t cantidad)` | Indicates how many of the uploaded indices belong to the original mesh, clamped to the total; the rest correspond to levels of detail. |
| `unsigned int getIndexCount() const` | Returns the total number of uploaded indices. |
| `void draw() const` | Draws the indices of the original mesh; does nothing if there is no resource or indices. |
| `void draw(unsigned int firstIndex,unsigned int indexCount) const` | Draws the given index range; ignores it if it is empty or exceeds the uploaded indices. |
| `void drawRangos(const unsigned int * inicios,const unsigned int * cantidades,unsigned int rangos) const` | Draws several index ranges in one backend call; if any exceeds the uploaded indices it draws nothing. |
| `void drawInstanciado(const float * modelos,unsigned int cantidad) const` | Draws the original mesh once for each world matrix in `modelos` (16 `float` each) in a single instanced call. |
| `void drawInstanciado(const float * modelos,unsigned int cantidad,unsigned int firstIndex,unsigned int indexCount) const` | Draws the given index range instanced for each matrix in `modelos`; ignores it if the range is empty or exceeds the uploaded indices. |

### [`Rendering/Mallas/MeshRenderer.h`](../../FunshiEngineGL/src/Rendering/Mallas/MeshRenderer.h)

#### `class MeshRenderer`

Mesh renderer on top of the shader-based graphics backend: caches the `MeshGPU` by mesh identity (with levels of detail and clusters according to the performance configuration) and the GPU textures by image, resolves the material of each region, uploads lights, fog, horizon and shadow maps, and draws regular, instanced, material preview, shadow depth, silhouette and impostor baking meshes. Uses the per-material custom shader cache.

| Function | Description |
|---|---|
| `MeshRenderer()` | Default constructor: no backend, shader manager, textures or resolver, with ambient 0.15, horizon from 40 to 150, and fog disabled. |
| `~MeshRenderer()` | Default destructor: releases the GPU meshes and textures, the programs and the caches. |
| `bool available() const` | Returns `true` if the standard mesh program is available. |
| `void setBackend(Rendering::Backend::IRenderBackend & backend)` | Assigns the backend with which GPU resources are created and destroyed; without a backend nothing is drawn. |
| `void setGestorShaders(Rendering::GestorShaders * gestorShaders)` | Assigns the engine's shader manager and propagates it to the material shader cache. |
| `void avanzarTiempo(float deltaTime)` | Adds `deltaTime` to the accumulated clock uploaded as `uTime`, if it is positive and finite. |
| `float tiempoAcumulado() const` | Returns the renderer's accumulated time in seconds. |
| `void setTextureManager(TextureManager * textureManager)` | Assigns the shared image manager; without it, materials are drawn without textures. It renews the texture generation of the per-material cache. |
| `void setResolvedorMateriales(IResolutorMateriales * resolvedor)` | Assigns the resolver that decides the material of each region; without it, the regions are drawn without material. |
| `void setLuces(const LightData * luces,int lucesCount,const float * globalAmbient)` | Stores the pass lights and the global ambient (0.15 if `nullptr`), adds each light's ambient to the total ambient and, if the program exists, uploads the lights. |
| `void setHorizonteVisual(float inicio,float fin)` | Assigns the start and end distances of the horizon fade, beyond which pixels are discarded. |
| `float horizonteInicio() const` | Returns the start distance of the horizon fade. |
| `float horizonteFin() const` | Returns the end distance of the horizon fade. |
| `void setNiebla(bool activa,const float color[3],float inicio,float fin)` | Configures the fog: enabled flag, color (if not `nullptr`) and start and end distances. |
| `void fijarVistaClusteres(const Rendering::VistaClusteres * vista)` | Assigns the main pass's camera view for culling large meshes by clusters, or `nullptr` outside it; the view must remain alive while it is assigned. |
| `bool intentarRenderMesh(GameObject * contexto,const Mesh * mesh,const float modelo[16],const float view[16],const float projection[16],float deltaTime,float distanciaLejana=-1.0f,int nivelDetalle=0,const IMaterial * const * materiales=nullptr)` | Draws the object's mesh with the given world matrix and each region's material resolved with the object as context, using the given level of detail. `deltaTime` is not used. Returns `false` if `contexto` is null or the mesh cannot be drawn. With `materiales` it uses the material of each region already resolved with `resolverMateriales`. |
| `void resolverMateriales(GameObject * contexto,const Mesh * mesh,std::vector<const IMaterial * > & salida) const` | Appends to `salida` the material of each region resolved with the object as context: one per submesh, or a single one if the mesh has no regions. The object pass calls it once per object and passes the list to `materialPrincipal`, `esTransparente`, `firmaMateriales` and to the draw; the pointers are valid within the pass. |
| `const IMaterial * materialPrincipal(GameObject * contexto,const Mesh * mesh,const IMaterial * const * materiales=nullptr) const` | Returns the material of the mesh's first region, or that of the whole mesh if it has no regions. With `materiales` it uses the material of each region already resolved with `resolverMateriales`. |
| `bool esTransparente(GameObject * contexto,const Mesh * mesh,const IMaterial * const * materiales=nullptr) const` | Returns `true` if any non-empty region of the mesh is drawn with transparency, due to the `Transparente` mode or to a diffuse alpha less than 1 without cutout mode. With `materiales` it uses the material of each region already resolved with `resolverMateriales`. |
| `bool puedeInstanciar(const Mesh * mesh) const` | Returns `true` if the backend supports instancing and the mesh exists, has no bones and is not dynamic. |
| `bool renderMeshInstanciada(GameObject * contexto,const Mesh * mesh,const float * modelos,unsigned int cantidad,const float view[16],const float projection[16],float distanciaLejana,int nivelDetalle=0,const IMaterial * const * materiales=nullptr)` | Draws the mesh once for each of the `cantidad` matrices in `modelos` with one call per region, using the materials of the `contexto` object. Returns `false` if it cannot be instanced or there are no matrices. With `materiales` it uses the material of each region already resolved with `resolverMateriales`. |
| `std::size_t firmaMateriales(GameObject * contexto,const Mesh * mesh,const IMaterial * const * materiales=nullptr) const` | Returns a hash of the values with which each non-empty region is drawn (material, object color or default values) and of the model's render priority; objects with the same signature can be drawn together. With `materiales` it uses the material of each region already resolved with `resolverMateriales`. |
| `std::size_t firmaMaterialRegion(GameObject * contexto,const std::string & nombreRegion) const` | Returns the hash of the drawing values of a single region and of the model's render priority. |
| `std::size_t firmaMaterialResuelto(GameObject * contexto,const IMaterial * material) const` | Returns the same signature as `firmaMaterialRegion` for a region whose material is already resolved. |
| `bool renderMeshConMaterial(const Mesh * mesh,const IMaterial * material,const float modelo[16],const float view[16],const float projection[16])` | Draws the whole mesh with a single given material, without a context object or regions; used in the material preview. |
| `bool intentarRenderSombra(const Mesh * mesh,const float modelo[16],const ParametrosProfundidad & pase,int nivelDetalle=0)` | Draws the mesh in the depth pass with the directional or cubemap shadow program, with bones if any and with the given level of detail when it has no bones, merging contiguous ranges. Disables blending. Returns `false` if there is no program, the matrix is not finite or the mesh is not drawable. |
| `bool intentarRenderSombraInstanciada(const Mesh * mesh,const float * modelos,unsigned int cantidad,const ParametrosProfundidad & pase,int nivelDetalle=0)` | Draws in an instanced way several boneless copies of the mesh in the depth pass, passing the light's matrix and using the given level of detail. Returns `false` if it cannot be instanced, there is no program or the mesh is not drawable. |
| `bool intentarRenderSilueta(const Mesh * mesh,const float modelo[16],const glm::mat4 & vistaProyeccion,ShaderProgram & programa,const glm::mat4 * huesos,int cantidadHuesos)` | Draws the whole mesh with the given silhouette program, uploading the view-projection matrix per model and the bones if applicable. Returns `false` if the mesh is not drawable or the matrix is not finite. |
| `bool intentarRenderHornearImpostor(GameObject * contexto,const Mesh * mesh,const float view[16],const float projection[16],ShaderProgram & programa,bool incluirEmision,bool incluirNormalMap)` | Draws the mesh with an impostor baking program and the given matrices, configuring per region the UV transform, the diffuse texture and, according to the flags, color, emission and normal map, as well as face culling. Returns `false` if the mesh has no normals or is not drawable. |
| `void propiedadesIluminacionImpostor(GameObject * contexto,const Mesh * mesh,float ambientOut[3],float specularOut[3],float & shininessOut) const` | Writes the ambient (doubled and clamped to [0, 1]), the specular and the shininess (clamped to [0, 128]) of the main material to light the impostor; with only `Color` it uses ambient 0.4 without specular, and with nothing the default values of `Material`. |
| `bool lucesPorDibujo() const` | Returns `true` if the scene has more lights than `LightSystem::kMaxLights`, so that each draw uploads its own selection. |
| `void aplicarLucesPara(ShaderProgram & programa,const float centro[3],float radio,LucesSubidas & subidas) const` | With per-draw selection, chooses the lights that most reach the given sphere and uploads them to the program only if they differ from those recorded in `subidas`. Without per-draw selection it does nothing. |
| `void setSombras(const Rendering::ProyectorSombra * proyectores,int cantidad)` | Stores the pass's shadow projectors, skipping those without a valid texture, and uploads them to the program if it exists. |
| `void aplicarEntorno(ShaderProgram & programa)` | Activates the program and uploads to it the lights, the shadow samplers and uniforms and the fog, and binds the shadow map textures; leaves it in use. |
| `void clearCache()` | Releases all meshes and textures on the GPU, the levels of detail, clusters, local boxes and failure records, and clears the material shader cache. It also forgets the per-material textures and renews the texture generation. |
| `void limpiarMallas()` | Releases the GPU meshes with their levels of detail, clusters and local boxes, keeping the GPU textures. It also forgets the per-material textures. |
| `void descartarMallaGpu(std::uint64_t idInstancia)` | Releases the GPU mesh and the associated data of the mesh with identifier `idInstancia`. |
| `void purgarTexturasExpiradas()` | Deletes the GPU textures whose image was released, forgets the paths that failed and synchronizes the version of the texture manager. It renews the texture generation, so the per-material textures are resolved again. |
| `bool inicializar()` | Gets the `malla` program from the manager and, optionally, the depth ones, and configures samplers, lights and shadows. If the main program fails it logs the error and does not try again. Returns `true` if the program is available. |
| `bool renderMesh(GameObject * contexto,const Mesh * mesh,const float modelo[16],const float view[16],const float projection[16],const ProveedorMaterial & proveedor,float distanciaLejana=-1.0f,const float * modelosInstancias=nullptr,unsigned int cantidadInstancias=0,int nivelDetalle=0,const IMaterial * const * materialesRegion=nullptr)` | Draws the mesh region by region with the provider's material: chooses the standard or custom program, uploads matrices, camera, time, bones and lights, and configures blending, depth, faces and polygon offset; uses level of detail, instancing or cluster culling as appropriate. Restores the GL state when done. Returns `false` if the mesh has no normals or cannot be uploaded. With `materialesRegion` it takes the material of each region from that list instead of the provider. |
| `const IMaterial * materialDeRegion(GameObject * contexto,const std::string & nombreRegion) const` | Returns the region's material resolved by the resolver with the object as context, or `nullptr` if there is no resolver. |
| `void configurarSamplers(ShaderProgram * programa=nullptr)` | Activates the given program (or the standard one) and assigns the texture units of the diffuse, specular, emission, normal and shadow map samplers. |
| `void aplicarLuces()` | Activates the standard program, uploads the lights to it and flags that the per-draw selection must be uploaded again. |
| `void subirLuces(ShaderProgram & programa) const` | Uploads the total ambient and, if all lights fit, uploads them to their slots; with per-draw selection it sets the light count to 0. |
| `void subirSlotsLuces(ShaderProgram & programa,const int * indices,int cantidad) const` | Uploads to the program the lights at the given indices (type, position, direction, diffuse, specular, attenuation and cone cosine, without ambient) in the first slots, and assigns to each shadow map the slot of its light or -1. It uses the program per-slot location tables, without building the names on every upload. |
| `bool esferaDibujo(const Mesh * mesh,const float * modelos,unsigned int cantidad,float centro[3],float & radio)` | Computes the world sphere enclosing all copies of the mesh according to their matrices, using the cached local box enlarged by 25 % if the mesh has bones. Returns `false` if data is missing or the mesh has no bounds. |
| `void aplicarMaterial(GameObject * objeto,const IMaterial * material,ShaderProgram * programa=nullptr)` | Uploads the material uniforms: colors, shininess, UV transformation, use of texture alpha and cutoff threshold. Without a material it uses the object's `Color` with dim ambient and no specular, or the default values of `Material`. |
| `void aplicarSombras()` | Uploads the shadow map uniforms to the standard program and flags that the light selection must be uploaded again. |
| `void enlazarTexturasSombra()` | Binds the shadow map textures to their reserved units, if there is a program and a backend. |
| `const MeshGPU * obtenerGpu(const Mesh * mesh)` | Returns the cached `MeshGPU` of the mesh or creates it: builds clusters and levels of detail according to the configuration (except for dynamic meshes), converts the bone identifiers and uploads all the buffers. Uploads it again if the revision changed, the levels were enabled or the cluster threshold changed. Returns `nullptr` without a mesh or without a backend. |
| `const std::vector<Rendering::Cluster> * clusteresDeRegion(const Mesh * mesh,std::size_t region) const` | Returns the region's clusters if a cluster view is assigned, culling is enabled in the configuration and the mesh has them; otherwise, `nullptr`. |
| `void dibujarRecortado(const MeshGPU & gpu,const std::vector<Rendering::Cluster> & clusteres,const GameObject * contexto,const float modelo[16],const IMaterial * material,unsigned int inicio,unsigned int cantidad)` | Determines which clusters of the region are visible by frustum with margin, normal cone (with uniform scale and back faces culled) and Hi-Z occlusion outside the near zone, records the statistics and draws only their ranges. Draws the entire region if all are visible or the ranges cover 95 %. |
| `void aplicarTexturas(const IMaterial * material,const Mesh * mesh,ShaderProgram * programa=nullptr)` | Uploads the use flag of each of the four texture slots once per draw, with its final value: if there is a manager and a material and the mesh has UVs, binds the diffuse, specular and emission textures, and the normal map if the mesh has tangents, enabling each use according to the result; otherwise leaves them disabled. If the material has a revision, it stores per material the GPU texture of each slot resolved the first time and reuses it while neither the revision nor the texture generation changes; before that it purges if the manager version changed. |
| `bool enlazarSlotTextura(const std::string & path,int unit,const char * samplerUniform,ShaderProgram * programa=nullptr)` | Obtains the image at `path` from the manager, uploads it to the GPU if it is not cached, binds it to `unit` and assigns the sampler. If loading throws an exception, records the path as failed so it is not retried. Returns `true` if it ended up bound. The texture comes from `texturaGpu`. |
| `TextureGL * texturaGpu(const std::string & path)` | Returns the GPU texture of the image at `path`, uploading it the first time and purging first if the manager version changed; if loading throws an exception it records the path as failed so it is not retried. Returns `nullptr` if the path is empty, there is no manager or backend, or loading fails. |

#### `struct MeshRenderer::TexturasMaterial`

GPU textures of the four slots of a material (diffuse, specular, emission and normal), resolved the first time they are drawn, with the material revision and the texture generation for which they are valid. The map key is the material address and is only compared: a new material at the same address has another revision.

#### `struct MeshRenderer::ParametrosProfundidad`

Parameters of the depth pass of a shadow map: matrix of the light or of the cubemap face, whether it is a cubemap, light position and range, and optional bone matrices.

#### `struct MeshRenderer::LucesSubidas`

Record of which lights were uploaded to a program when the scene has more lights than the per-draw maximum: indices and count, with -1 to indicate that none was uploaded.

#### `struct MeshRenderer::TexturaCache`

Cached GPU texture together with a weak reference to the source image, which allows detecting when it has expired.

#### `struct MeshRenderer::CajaLocal`

Cached local bounding box of a mesh, with the vertex count and the geometry revision with which it was computed; it is used to select lights per draw.

### [`Rendering/Mallas/MeshRendererDibujo.cpp`](../../FunshiEngineGL/src/Rendering/Mallas/MeshRendererDibujo.cpp)

#### Free and internal functions

| Function | Description |
|---|---|
| `float alfaDifuso(GameObject * objeto,const IMaterial * material)` | Returns the diffuse alpha with which a region is drawn: the material's or, without a material, that of the object's `Color` or of the default `Material`. |
| `bool regionEsTransparente(GameObject * objeto,const IMaterial * material)` | Returns `true` if the region is drawn with blending: `Transparente` mode, or diffuse alpha below 0.999 when the material is not in cutout mode. |
| `bool matrizFinita(const glm::mat3 & m)` | Returns `true` if the nine elements of the matrix are finite. |

### [`Rendering/Mallas/NivelesDetalle.h`](../../FunshiEngineGL/src/Rendering/Mallas/NivelesDetalle.h)

#### `struct Rendering::RangoIndices`

Index range of a mesh's EBO: start and count.

#### `struct Rendering::NivelDetalle`

Level of detail of a mesh: one index range per region and the total triangle count.

#### `struct Rendering::NivelesDetalle`

Levels of detail of a mesh: level 0 is the original and the following ones are increasingly simple, all over the same vertices. Includes the additional indices of the simplified levels, which are placed in the EBO after those of the mesh.

#### Free and internal functions

| Function | Description |
|---|---|
| `NivelesDetalle generarNivelesDetalle(const Mesh & malla)` | Generates up to three simplified levels (50 %, 25 % and 12.5 % of the triangles) per region with `meshopt_simplify` and locked borders, and stops when a level reduces less than 10 %. A mesh with bones, with fewer than 512 triangles or with out-of-range regions returns only level 0. |
| `int elegirNivelDetalle(float fraccionPantalla,float sesgo,int cantidadNiveles)` | Chooses the level of detail according to the fraction of the screen height occupied by the object divided by `sesgo` (thresholds 0.25, 0.12 and 0.06) and clamps it to the number of available levels. |

### [`Rendering/Mallas/NivelesDetalle.cpp`](../../FunshiEngineGL/src/Rendering/Mallas/NivelesDetalle.cpp)

#### `struct Rendering::(anonymous)::ObjetivoNivel`

Target of a simplified level of detail: ratio of triangles to keep and allowed relative error.

### [`Rendering/Mallas/VistaClusteres.h`](../../FunshiEngineGL/src/Rendering/Mallas/VistaClusteres.h)

#### `struct Rendering::VistaClusteres`

Main pass camera data for clipping large meshes by cluster: frustum, position, projection type, view direction, whether back faces are culled, frustum preload margin, near radius, whether Hi-Z occlusion is active, and selected object (which is not clipped by occlusion).

## Rendering/Preview

Material previews for the editor. Draws a sample sphere with the edited material into its own render target, with a fixed camera and lights independent of the scene, and exposes the resulting texture as an opaque descriptor to display it with `ImGui::Image`.

### [`Rendering/Preview/IPreviewMaterial.h`](../../FunshiEngineGL/src/Rendering/Preview/IPreviewMaterial.h)

#### `class IPreviewMaterial`

Interface of the material preview service that the GUI uses without depending on OpenGL. Manages views identified by a key: allows querying availability and size, getting the texture descriptor of a view, drawing it with an `IMaterial`, and marking it as dirty. `PreviewMaterial` is the implementation on top of the render backend.

| Function | Description |
|---|---|
| `virtual ~IPreviewMaterial() = default` | Default virtual destructor. |
| `virtual bool disponible() const = 0` | Returns `true` if the service can draw previews. |
| `virtual int lado() const = 0` | Returns the side in pixels of each view's square texture, so that the GUI draws it without distorting it. |
| `virtual const void * descriptorTextura(const std::string & clave) const = 0` | Returns the opaque descriptor of the texture of view `clave` to pass to `ImGui::Image`, or `nullptr` if that view does not exist yet. |
| `virtual bool renderizar(const std::string & clave,const IMaterial & material) = 0` | Draws the sample sphere with `material` in view `clave`. Returns `false` if it could not be drawn. |
| `virtual bool sucia(const std::string & clave) const = 0` | Returns `true` if view `clave` must be redrawn. |
| `virtual void invalidar(const std::string & clave) = 0` | Marks the view `clave` as dirty so that it is redrawn. |

### [`Rendering/Preview/PreviewMaterial.h`](../../FunshiEngineGL/src/Rendering/Preview/PreviewMaterial.h)

#### `class PreviewMaterial`

`IPreviewMaterial` implementation on top of an `IRenderBackend`. Keeps up to `kMaxVistas` (16) views by key, each with a `RenderTarget` of `kLado` (128) pixels, and draws a UV sphere with its own `MeshRenderer` that has two fixed directional lights and a product camera, without depending on or altering the scene lights.

| Function | Description |
|---|---|
| `~PreviewMaterial() = default` | Default destructor: releases the views with their render targets, its own renderer and the sample sphere. |
| `PreviewMaterial(Rendering::Backend::IRenderBackend & backend,Rendering::GestorShaders * gestorShaders,TextureManager * texturas)` | Creates the sample UV sphere, configures its own `MeshRenderer` with the backend, the shader manager and the texture manager (both may be `nullptr`), sets the lights, and prepares the view and the 35-degree perspective projection that frame the sphere from the front and slightly above. |
| `bool disponible() const override` | Returns `true` if a render backend is assigned. |
| `int lado() const override` | Returns `kLado` (128), the side in pixels of each view's texture. |
| `const void * descriptorTextura(const std::string & clave) const override` | Returns the ImGui texture identifier that the backend associates with the color texture of the render target of view `clave`, or `nullptr` if there is no backend, the view does not exist or its texture is not valid. |
| `bool renderizar(const std::string & clave,const IMaterial & material) override` | Gets or creates view `clave`, resizes and binds its render target, clears with a dark background and draws the sphere with `material`; then binds the default framebuffer again. Changes the GL viewport and framebuffer. Marks the view as clean only if drawing succeeded and returns that result. |
| `bool sucia(const std::string & clave) const override` | Returns `true` if view `clave` is marked as dirty or does not exist yet. |
| `void invalidar(const std::string & clave) override` | Gets or creates the view `clave` and marks it as dirty. |
| `Vista * obtenerVista(const std::string & clave)` | Returns the view associated with `clave`, creating it with a new `RenderTarget` if it does not exist. If there are already `kMaxVistas` views, discards all of them before creating the new one. |
| `void configurarLuces()` | Configures two fixed directional lights in its own renderer, a warm main light from the upper left and a cool fill light from the right, together with a dim ambient light. |

#### `struct PreviewMaterial::Vista`

Preview of a material: its `RenderTarget` with the color texture and the flag indicating that it must be redrawn, true when created and after each invalidation.

## Rendering/Render2D

2D and interface render passes. Draws sprites, tilemaps and particles on the `IRenderBackend` with mesh and texture caches, and the native game HUD through ImGui's draw list.

### [`Rendering/Render2D/ParticulasRenderer.h`](../../FunshiEngineGL/src/Rendering/Render2D/ParticulasRenderer.h)

#### `class Rendering::ParticulasRenderer`

Particle render pass: receives a `SistemaParticulas`, groups the live particles by profile and texture, builds camera-facing billboards and draws them as batches with their own VBO that are kept across frames. Draws the alpha-blended groups first (sorted back to front) and then the additive ones, without writing depth.

| Function | Description |
|---|---|
| `bool inicializar()` | Gets the `particulas` shader from the shader manager if it does not have it yet. Returns `false` if the backend or the manager is missing, or if getting the shader throws an exception (which is reported in the log). |
| `bool enlazarTextura(const PerfilParticula * perfil,const std::string & texturaOverride=std::string ())` | Resolves the replacement texture or the profile's texture against the assets folder, uploads it to the GPU with mipmaps the first time (cached per image) and binds it to unit 0. Returns `false` if there is no texture, no texture manager or loading fails; paths that fail are not retried. |
| `ParticulasRenderer()` | Default constructor: no backend, managers, shader, batches or textures. |
| `~ParticulasRenderer()` | Releases batches, textures and shader by calling `destruir()`. |
| `void setBackend(Backend::IRenderBackend * backend)` | Assigns the render backend with which the batches are created and drawn. |
| `void setGestorShaders(GestorShaders * gestor)` | Assigns the shader manager from which the particle program is obtained. |
| `void setTextureManager(TextureManager * manager)` | Assigns the image manager used to load the profiles' textures. |
| `void dibujar(const SistemaParticulas & sistema,const float view[16],const float projection[16])` | Draws the live particles: groups them by profile and texture, sorts the alpha-blended ones by depth, generates the camera-facing quads (with the atlas region if the profile has several frames), creates or updates the profile's batch and draws it with alpha or additive blending, depth test and no depth writes; then restores the blending state. The groups are built with the (profile index, path id) key of each particle, without copying the path, and are drawn in `grupoAntes` order. |
| `static bool grupoAntes(const PerfilParticula * perfilA,const std::string & rutaA,const PerfilParticula * perfilB,const std::string & rutaB)` | Tells whether group A is drawn before group B within a pass: by profile address (null first) and then by own texture path (empty first). It is the order in which groups blend with each other. |
| `void limpiarEscena()` | Destroys the particle batches in the backend and empties the caches of batches, textures and failed paths, keeping the shader. It also empties the frame groups. |
| `void destruir()` | Releases batches and textures with `limpiarEscena()` and releases the shader. |

#### `struct Rendering::ParticulasRenderer::Lote`

Geometry batch of a particle profile: the buffer handle in the backend and the number of vertices uploaded.

#### `struct Rendering::ParticulasRenderer::Grupo`

Group of particles of the frame with the same profile and the same own texture: the profile, the path and the particles. Groups are reused between frames.

### [`Rendering/Render2D/SpriteRenderer.h`](../../FunshiEngineGL/src/Rendering/Render2D/SpriteRenderer.h)

#### `struct Rendering::SpriteDraw`

Plain data of a sprite to draw: pointers to the model, view and projection matrices, texture path (may be null for a flat color), RGBA tint, size in world units, UV region, and whether nearest-neighbor filtering is used.

#### `class Rendering::SpriteRenderer`

2D sprite pass: draws a textured, unlit unit quad with the `sprite` shader, scaled by the sprite size, on the `IRenderBackend`. Creates the mesh and the shader once and caches the GPU textures by image and filter; draws with alpha blending, depth testing and without writing depth.

| Function | Description |
|---|---|
| `SpriteRenderer()` | Default constructor: no backend, shader, mesh or textures. |
| `~SpriteRenderer()` | Default destructor; GPU resources are released explicitly with `destruir()`. |
| `SpriteRenderer(const SpriteRenderer &) = delete` | Deleted copy constructor: `SpriteRenderer` cannot be copied. |
| `SpriteRenderer & operator =(const SpriteRenderer &) = delete` | Deleted copy assignment operator: `SpriteRenderer` cannot be copied. |
| `void setTextureManager(TextureManager * textureManager)` | Assigns the shared image manager; without it, sprites are drawn as a flat color. |
| `void setBackend(Rendering::Backend::IRenderBackend & backend)` | Assigns the render backend with which GPU resources are created, drawn and destroyed. |
| `void setGestorShaders(Rendering::GestorShaders * gestorShaders)` | Assigns the shader manager; without it, the renderer obtains no program and does not draw. |
| `bool dibujar(const SpriteDraw & sprite)` | Draws the sprite: initializes the pipeline if needed, binds its texture (or uses a flat color if there is none or it does not load), scales the model by the size and sets matrices, UV region and tint; draws the quad with alpha blending and without writing depth. Returns `false` if matrices are missing or the pipeline is not available. |
| `bool dibujarLote(const SpriteDraw * sprites,std::size_t cantidad)` | Draws `cantidad` consecutive sprites that share texture path, filter, region and tint, and the same view and projection. With instancing in the backend they go in a single draw, with the matrix of each sprite (with its size) as an instance attribute and `uInstanciado` set to 1; the copies are rasterized in array order. Without instancing, or with a single sprite, it draws them one by one with `dibujar`. It leaves `uInstanciado` at 0 and returns `false` if it drew none. |
| `bool dibujarSilueta(const SpriteDraw & sprite,ShaderProgram & programa)` | Draws the same sprite quad with its region, tint and texture on unit 0, but with the received program, for the selection highlight. Returns `false` if matrices are missing or the pipeline is not available. |
| `void destruir()` | Destroys the quad mesh in the backend, releases the cached textures and releases the shader. |
| `bool inicializar()` | Initializes the backend, gets the `sprite` shader and creates the 2D quad mesh, only once. Returns `false` if the backend or the manager is missing, if the shader is not available (it is not retried) or if the mesh could not be created. |
| `bool enlazarTextura(const std::string & path,bool filtroCercano)` | Obtains the GPU texture for the path and binds it to unit 0 of the shader. Returns `false` if it could not be loaded. |
| `TextureGL * texturaGpu(const std::string & path,bool filtroCercano)` | Returns the GPU texture of the image at the path (resolved against the assets) with the requested filter, uploading it the first time; clears the cache if the image manager's version changed. Returns `nullptr` if there is no path, manager or backend, or if loading fails (the path is not retried). |

### [`Rendering/Render2D/TilemapRenderer.h`](../../FunshiEngineGL/src/Rendering/Render2D/TilemapRenderer.h)

#### `struct Rendering::TilemapDraw`

Plain data of a tilemap to draw: instance id, revision that changes when editing, CPU-baked mesh, atlas path, model, view and projection matrices, and RGBA tint.

#### `class Rendering::TilemapRenderer`

2D tilemap pass: uploads each tilemap's baked mesh to the GPU and reuses it as long as its revision does not change, and draws it in a single call with the sprite shader and the atlas cached by image. Uses alpha blending, depth testing and no depth writing.

| Function | Description |
|---|---|
| `TilemapRenderer()` | Default constructor: no backend, shader, meshes or textures. |
| `~TilemapRenderer()` | Default destructor; GPU resources are released explicitly with `destruir()`. |
| `TilemapRenderer(const TilemapRenderer &) = delete` | Deleted copy constructor: `TilemapRenderer` cannot be copied. |
| `TilemapRenderer & operator =(const TilemapRenderer &) = delete` | Deleted copy assignment operator: `TilemapRenderer` cannot be copied. |
| `void setTextureManager(TextureManager * textureManager)` | Assigns the shared image manager used to load the atlases. |
| `void setBackend(Rendering::Backend::IRenderBackend & backend)` | Assigns the render backend with which GPU resources are created, drawn and destroyed. |
| `void setGestorShaders(Rendering::GestorShaders * gestorShaders)` | Assigns the shader manager; without it, the renderer obtains no program and does not draw. |
| `bool dibujar(const TilemapDraw & draw)` | Ensures the mesh is on the GPU, binds the atlas (or uses a flat color if it does not load), sets matrices, full UV region and tint, and draws the mesh with depth test, alpha blending and without writing depth. Returns `false` if data is missing, the mesh is empty or the pipeline is not available. |
| `void limpiarMallas()` | Destroys all cached meshes in the backend and empties the cache. |
| `bool dibujarSilueta(const TilemapDraw & draw,ShaderProgram & programa)` | Draws the same baked mesh and atlas of the tilemap with the received program, for the selection highlight. Returns `false` if data is missing or the mesh is not available. |
| `void destruir()` | Releases the cached meshes, the textures and the shader. |
| `bool inicializar()` | Initializes the backend and gets the `sprite` shader, only once. Returns `false` if the backend or the manager is missing, or if the shader is not available (it is not retried). |
| `bool enlazarTextura(const std::string & path)` | Obtains the atlas GPU texture and binds it to unit 0 of the shader. Returns `false` if it could not be loaded. |
| `TextureGL * texturaGpu(const std::string & path)` | Returns the GPU texture of the atlas (resolved against the assets) with nearest-neighbour filtering, uploading it the first time; clears the cache if the image manager's version changed. Returns `nullptr` if there is no path, manager or backend, or if loading fails (the path is not retried). |
| `bool asegurarMalla(std::uint64_t id,const Mesh & malla,std::uint64_t revision,Backend::Handle & outMalla,int & outIndices)` | Returns in `outMalla` and `outIndices` the tilemap's cached mesh if the revision and index count match; otherwise it destroys the previous one and uploads the new one. Returns `false` if the mesh is empty or could not be created (in that case it is not cached). |

#### `struct Rendering::TilemapRenderer::MallaCacheada`

Entry of the tilemap mesh cache: mesh handle in the backend, revision with which it was uploaded, and index count.

### [`Rendering/Render2D/UIRenderer.h`](../../FunshiEngineGL/src/Rendering/Render2D/UIRenderer.h)

#### `class UIRenderer`

Draws the native game interface (HUD) with the ImGui draw list: translates each already laid out widget of the `LienzoUI` (panels, images, labels, buttons, sliders, checkboxes and drop-downs) into primitives, using the interaction state of the `SistemaUI`. Uploads the images to the GPU once per path and caches them.

| Function | Description |
|---|---|
| `explicit UIRenderer(Rendering::Backend::IRenderBackend & backend)` | Stores the reference to the render backend used to upload and destroy textures. |
| `~UIRenderer()` | Destroys the GPU-cached textures with `limpiarTexturas()`. |
| `UIRenderer(const UIRenderer &) = delete` | Deleted copy constructor: `UIRenderer` cannot be copied. |
| `UIRenderer & operator =(const UIRenderer &) = delete` | Deleted copy assignment operator: `UIRenderer` cannot be copied. |
| `void setTextureManager(TextureManager * manager)` | Assigns the scene's image manager; with `nullptr`, image widgets are not drawn. |
| `void limpiarTexturas()` | Destroys all cached 2D textures in the backend and empties the cache. |
| `void dibujar(const LienzoUI & lienzo,const SistemaUI & sistema,ImDrawList * dibujo,float origenX=0.0f,float origenY=0.0f,float escala=1.0f)` | Draws in the `ImDrawList` the visible widgets of the canvas, translated by the origin and scaled, with their appearance according to the system's interaction state (hover, pressed, value, checked, selection); in a second pass it draws the lists of open dropdowns on top. Does nothing if the list is null or the canvas has no computed layout. |
| `ImTextureID texturaDe(const std::string & ruta)` | Returns the ImGui texture identifier of the image at the path, uploading it to the GPU with mipmaps the first time. Returns `ImTextureID_Invalid` if there is no path or manager, or if the image does not load or cannot be uploaded (the failed result is cached). |

### [`Rendering/Render2D/UIRenderer.cpp`](../../FunshiEngineGL/src/Rendering/Render2D/UIRenderer.cpp)

#### Free and internal functions

| Function | Description |
|---|---|
| `ImU32 colorU32(const ColorUI & color)` | Converts a `ColorUI` with components from 0 to 1 (clamped) to ImGui's packed 32-bit color. |
| `float tamanoTextoEfectivo(const WidgetUI & widget)` | Returns the widget's text size, or the size of the active ImGui font if it is 0 or less. |

## Rendering/Shaders

Management of the engine's GLSL shader programs. `GestorShaders` registers the sources embedded in the binary and compiles on demand a program shared by name, `PreprocesadorShaders` resolves `#include "nombre"` directives on the CPU against registered fragments, `AdaptadorGlslEs3` converts GLSL 3.30 to GLSL ES 3.00 in OpenGL ES builds and `ShaderProgram` wraps the program handle with a uniform cache. Errors are reported with the exception hierarchy of `ShaderException.h`.

### [`Rendering/Shaders/AdaptadorGlslEs3.h`](../../FunshiEngineGL/src/Rendering/Shaders/AdaptadorGlslEs3.h)

#### `class Rendering::AdaptadorGlslEs3`

Static utility that adapts GLSL 330 core sources to the OpenGL ES 3.00 profile used on Android and in builds with `FUNSHI_GLES3`: replaces the `#version` directive and inserts the mandatory `precision highp` qualifiers.

| Function | Description |
|---|---|
| `static std::string adaptar(const std::string & glsl330)` | Returns the source with the first `#version` line replaced by `#version 300 es` followed by the `precision highp` declarations for `float`, `int` and the sampler types used; removes trailing `\r` from each line. If the source has no `#version`, it prepends both to the original text. |
| `static bool esValidoEs3(const std::string & fuente)` | Returns `true` if `fuente` contains `#version 300 es` and `precision highp float;` and does not contain `#version 330`. |

### [`Rendering/Shaders/GestorShaders.h`](../../FunshiEngineGL/src/Rendering/Shaders/GestorShaders.h)

#### `class Rendering::GestorShaders`

Owner of the engine's shader programs. Stores by name the vertex and fragment sources and the includable snippets, and compiles each program the first time it is requested, sharing it afterwards through `std::shared_ptr`; it receives the `IRenderBackend` through injection.

| Function | Description |
|---|---|
| `explicit GestorShaders(Backend::IRenderBackend & backend)` | Stores the reference to the render backend and registers the engine's built-in shaders and snippets, without compiling any. |
| `void registrarFragmento(const std::string & nombre,std::string fuente)` | Registers, or replaces, the GLSL fragment `nombre` so that shaders include it with `#include "nombre"`. |
| `void registrarShader(const std::string & nombre,std::string vertex,std::string fragment)` | Registers, or replaces, the vertex and fragment sources of shader `nombre`; does not compile or invalidate a program already compiled with that name. |
| `std::shared_ptr<ShaderProgram> obtener(const std::string & nombre)` | Returns the program `nombre`, compiling and storing it the first time after preprocessing its includes. Throws `ShaderIncludeException` if the name is not registered or an include fails, and propagates the compilation or link exceptions without leaving an entry in the cache. |
| `bool tiene(const std::string & nombre) const` | Returns `true` if there is a shader registered with that name, whether compiled or not. |
| `void invalidar()` | Discards all compiled programs from the cache; subsequent `obtener` calls compile them again. Whoever keeps a `shared_ptr` keeps its program alive. |
| `void olvidar(const std::string & nombre)` | Discards from the cache only the compiled program `nombre`, which is recompiled on the next `obtener`. |
| `std::size_t cantidadProgramas() const` | Returns the number of compiled programs in the cache. |
| `void registrarIncorporados()` | Registers the engine's fragments (`iluminacion`, `resaltado_mascara`, `efecto_comun`) and embedded shaders: mesh, terrain, line, sprite, particles, 3D UI, sky, cubemap, shadow depth, selection highlight, copy to screen, Hi-Z reduction, impostors and the passthrough screen effect. |

### [`Rendering/Shaders/PreprocesadorShaders.h`](../../FunshiEngineGL/src/Rendering/Shaders/PreprocesadorShaders.h)

#### `class Rendering::PreprocesadorShaders`

Static GLSL preprocessor that resolves on the CPU the `#include "nombre"` directives against a map of embedded snippets, inserts `#line` directives numbered per source, and detects cycles and excessive nesting. `#include <...>` directives are left untouched.

| Function | Description |
|---|---|
| `static std::string preprocesar(const std::string & fuente,const Fragmentos & fragmentos)` | Returns the composite source with all includes resolved (the shader is source 0 and each fragment receives a number starting at 1); in builds for OpenGL ES it also adapts it with `AdaptadorGlslEs3`. Throws `ShaderIncludeException` on a nonexistent include, a cycle or nesting deeper than 16. |

### [`Rendering/Shaders/PreprocesadorShaders.cpp`](../../FunshiEngineGL/src/Rendering/Shaders/PreprocesadorShaders.cpp)

#### Free and internal functions

| Function | Description |
|---|---|
| `std::string recortar(const std::string & texto)` | Returns `texto` without spaces, tabs or line breaks at the beginning and end; returns an empty string if it only contains those characters. |
| `std::string nombreDeInclude(const std::string & linea)` | If `linea` starts with `#include` followed by a name in double quotes, returns that name; otherwise, including `#include <...>`, returns an empty string. |
| `std::size_t contarLineas(const std::string & texto)` | Returns the number of `\n` characters in `texto`. |
| `std::string preprocesarInterno(const std::string & fuente,const PreprocesadorShaders::Fragmentos & fragmentos,std::unordered_set<std::string> & enCurso,NumerosFuente & numeros,int profundidad,const std::string & nombreOrigen)` | Recursively replaces each `#include "nombre"` of `fuente` with the corresponding fragment, surrounded by a comment with its source number and `#line` directives that preserve the original numbering. Throws `ShaderIncludeException` if the fragment does not exist, if there is an include cycle or if the maximum depth of 16 is exceeded. |

### [`Rendering/Shaders/ShaderException.h`](../../FunshiEngineGL/src/Rendering/Shaders/ShaderException.h)

#### `class ShaderUnavailableException`

Exception derived from `RuntimeException` indicating that the modern OpenGL functions for shaders and VAOs are not available.

| Function | Description |
|---|---|
| `ShaderUnavailableException()` | Constructs the exception with a fixed message indicating that the OpenGL shader and VAO functions could not be loaded. |

#### `class ShaderCompileException`

Exception derived from `RuntimeException` indicating that a shader stage did not compile; the message includes the stage and the driver log.

| Function | Description |
|---|---|
| `ShaderCompileException(const std::string & stage,const std::string & infoLog)` | Constructs the exception with a message that names the stage `stage` and attaches the compilation log `infoLog`. |

#### `class ShaderLinkException`

Exception derived from `RuntimeException` indicating that the shader program could not be linked; the message includes the driver log.

| Function | Description |
|---|---|
| `ShaderLinkException(const std::string & infoLog)` | Constructs the exception with a link error message that attaches the log `infoLog`. |

#### `class ShaderIncludeException`

Exception derived from `RuntimeException` for errors while assembling a shader's source: unregistered shader name, nonexistent include, cyclic include, or excessive nesting.

| Function | Description |
|---|---|
| `explicit ShaderIncludeException(const std::string & mensaje)` | Constructs the exception with the given message. |

### [`Rendering/Shaders/ShaderProgram.h`](../../FunshiEngineGL/src/Rendering/Shaders/ShaderProgram.h)

#### `class ShaderProgram`

RAII shader program: it is created with `fromSource` through an injected `IRenderBackend` and releases the handle in the destructor. It is move-only; its uniform setters cache the locations (looked up with the name as given, without building strings), resolve indexed uniforms into per-program tables and skip the backend call when the value is already loaded in the active program.

| Function | Description |
|---|---|
| `bool yaSubido(int loc,std::uint8_t tipo,const void * datos,std::size_t bytes)` | Returns `true` if this program is the active one and location `loc` already has the same type and bytes; otherwise, records the new value and returns `false`. With another program active or with `loc` greater than or equal to 1024 it returns `false` without recording. |
| `int findUniform(const char * name) const` | Returns the location of uniform `name`, looking it up in the cache with the name as given (without building a `std::string`) and querying the backend only the first time; returns -1 if the name is null, the uniform does not exist or the program is not valid. |
| `Rendering::Backend::IRenderBackend & backend() const` | Returns the render backend with which the program was created. |
| `ShaderProgram() = default` | Private default constructor: program with an invalid handle and no backend; it is only used by `fromSource`. |
| `~ShaderProgram()` | Destroys the program in the backend if it is valid and, if it was the active one, stops recording it as such. |
| `ShaderProgram(const ShaderProgram &) = delete` | Deleted copy constructor: `ShaderProgram` cannot be copied. |
| `ShaderProgram & operator =(const ShaderProgram &) = delete` | Deleted copy assignment operator: `ShaderProgram` cannot be copied. |
| `ShaderProgram(ShaderProgram && other)` | Move constructor: takes the handle, the backend and the caches of `other` (locations, indexed tables and values), which is left with an invalid handle, no backend and empty caches. |
| `ShaderProgram & operator =(ShaderProgram && other)` | Move assignment: destroys its own program if valid, takes the handle and the backend of `other`, which is left invalid, and clears the location, indexed-table and value caches of both. Returns `*this`. |
| `static ShaderProgram fromSource(Rendering::Backend::IRenderBackend & backend,const char * vertexSource,const char * fragmentSource)` | Compiles and links a program with the vertex and fragment sources through `backend.createProgram` and returns it; resets the active program record. Propagates the compilation, link or missing-support exceptions thrown by the backend. |
| `Rendering::Backend::Handle getProgramId() const` | Returns the program's handle in the backend. |
| `bool isValid() const` | Returns `true` if the program handle is valid. |
| `void use() const` | Activates the program in the backend and records it as the active program; does nothing if the handle is invalid. |
| `static void unbind(Rendering::Backend::IRenderBackend & backend)` | Leaves the backend's pipeline without an active program and clears the active program record. |
| `const int * ubicacionesIndexadas(const char * formato,int cantidad) const` | Returns the locations of the uniforms that `formato` (a `printf` format with one `%d`) builds with indices 0 to `cantidad`-1, for example `uLightTypes[%d]` or `uShadowMap%d`. They are resolved once per program and format with the same lookup by name; those the program lacks are -1. The pointer stays valid until the same format is requested with more indices or another program is assigned to this one. |
| `void setMat4En(int location,const glm::mat4 & value)` | Loads a 4x4 matrix into an already resolved location; does nothing if it is -1 or already has that value. |
| `void setVec3En(int location,const glm::vec3 & value)` | Loads a three-component vector into an already resolved location; does nothing if it is -1 or already has that value. |
| `void setFloatEn(int location,float value)` | Loads a float into an already resolved location; does nothing if it is -1 or already has that value. |
| `void setIntEn(int location,int value)` | Loads an integer into an already resolved location; does nothing if it is -1 or already has that value. |
| `void setMat4(const char * name,const glm::mat4 & value)` | Uploads a 4x4 matrix to uniform `name`; does nothing if the uniform does not exist or already has that value. |
| `void setMat4Array(const char * name,const glm::mat4 * values,int count)` | Uploads `count` 4x4 matrices to array uniform `name`, without value caching; does nothing if `values` is null, `count` is not positive or the uniform does not exist. |
| `void setMat3(const char * name,const glm::mat3 & value)` | Uploads a 3x3 matrix to uniform `name`; does nothing if the uniform does not exist or already has that value. |
| `void setVec2(const char * name,float x,float y)` | Uploads a two-component vector to uniform `name`; does nothing if the uniform does not exist or already has that value. |
| `void setVec3(const char * name,const glm::vec3 & value)` | Uploads a three-component vector to uniform `name`; does nothing if the uniform does not exist or already has that value. |
| `void setVec4(const char * name,const float * value)` | Uploads the four floats pointed to by `value` to uniform `name`; does nothing if `value` is null, the uniform does not exist or already has that value. |
| `void setFloat(const char * name,float value)` | Uploads a float to uniform `name`; does nothing if the uniform does not exist or already has that value. |
| `void setInt(const char * name,int value)` | Uploads an integer to uniform `name`; does nothing if the uniform does not exist or already has that value. |

#### `struct ShaderProgram::ValorUniform`

Last value uploaded to a uniform location: a type code (0 if there is no known value) and up to 16 floats of data.

## Rendering/Sombras

The renderer's shadow pass: chooses up to four lights with an active `Sombras` component, computes their light matrices, creates the 2D or cubemap depth maps in the backend and draws into them the geometry and terrains that touch each light's volume. Reuses maps whose signature has not changed, separates cached static geometry from dynamic geometry and uploads the projectors and their textures to the mesh shader.

### [`Rendering/Sombras/CacheSombras.h`](../../FunshiEngineGL/src/Rendering/Sombras/CacheSombras.h)

#### `class Rendering::FirmaSombra`

Cumulative 64-bit signature of the content that goes into a shadow map (light matrices, meshes, terrains, resolution and texture); two equal signatures produce the same depth. It can be marked as invalid when the content changes on its own.

| Function | Description |
|---|---|
| `void agregar(std::uint64_t valor)` | Mixes a 64-bit value into the signature with a splitmix-style hash function, so that the order of the values matters. |
| `void agregar(const float * valores,int cantidad)` | Mixes into the signature the bits of each of the `cantidad` floats of the vector. |
| `void agregar(const void * puntero)` | Mixes the pointer's address into the signature. |
| `void invalidar()` | Marks the signature as invalid so that the corresponding map is not cached. |
| `bool valida() const` | Returns `true` if the signature was not invalidated. |
| `std::uint64_t valor() const` | Returns the accumulated value of the signature. |

#### `class Rendering::CacheSombras`

Content cache of each shadow map slot: stores per slot the signature with which it was drawn, to know whether it can be reused without drawing it again.

| Function | Description |
|---|---|
| `bool vigente(int slot,const FirmaSombra & firma) const` | Returns `true` if the slot is valid and already drawn with exactly that signature; an invalid signature is never current. |
| `void recordar(int slot,const FirmaSombra & firma)` | Records that the slot was drawn with the signature, enlarging the cache if needed; an invalid signature leaves the slot not current. |
| `void olvidar(int slot)` | Marks the slot as not current. |
| `void olvidarDesde(int slot)` | Removes the entries from the given slot onward. |
| `void olvidarTodo()` | Removes all entries from the cache. |

#### `struct Rendering::CacheSombras::Slot`

Shadow cache entry: whether it is valid, and the signature with which the slot was drawn.

### [`Rendering/Sombras/MapaSombras.h`](../../FunshiEngineGL/src/Rendering/Sombras/MapaSombras.h)

#### `enum Rendering::TipoLuzProyector`

Type of light that can cast shadows: `Direccional`, `Spot` or `Puntual`.

#### `struct Rendering::CandidatoProyector`

Light candidate for casting shadows with the settings of its `Sombras` component: position, direction, type, index of the light in the uniforms, resolution, radius of the directional frustum, range, bias, strength and spot cutoff angle.

#### `struct Rendering::ProyectorSombra`

Chosen shadow caster: light matrix (or one per cubemap face for point lights), light index, resolution, bias, strength, light position and range, texel size in the world, tangent of the half field of view, and map texture. Its position in the chosen list is its slot in the mesh shader.

#### `struct Rendering::ResultadoSeleccion`

Result of choosing casters: how many were chosen and how many were left out because of the limit.

#### `class Rendering::AvisoLimiteProyectores`

Decides when to warn about shadow-casting lights left out by the map limit: it warns when the number left out changes and is not 0, and after going back to 0 it warns again the next time the limit is exceeded.

| Function | Description |
|---|---|
| `bool debeAvisar(int porLimite)` | Receives the number of lights left out in the frame and returns `true` if it differs from the previous one and is greater than 0. Remembers the number for the next frame. |

#### `class Rendering::MapaSombras`

Owner of the shadow map depth targets in the backend: creates per slot a 2D or cubemap map when it is missing or its resolution or type changes, and frees those that are no longer used.

| Function | Description |
|---|---|
| `explicit MapaSombras(Backend::IRenderBackend & backend)` | Creates the manager without maps, associated with the render backend. |
| `~MapaSombras()` | Destroys in the backend all created depth targets. |
| `MapaSombras(const MapaSombras &) = delete` | Deleted copy constructor: `MapaSombras` cannot be copied. |
| `MapaSombras & operator =(const MapaSombras &) = delete` | Deleted copy assignment operator: `MapaSombras` cannot be copied. |
| `bool preparar(int indice,int resolucion,bool esCubemap=false)` | Ensures that the slot has a map with that resolution and type, recreating it if it changed. Returns `false` if the index is negative, the resolution is not positive or the backend cannot create the target. |
| `const Mapa & mapa(int indice) const` | Returns the slot's map, or an empty map if the index is not prepared. |
| `void liberarDesde(int indice)` | Destroys the maps from the given slot onward and shrinks the list. |
| `int activos() const` | Returns the number of map slots in the list. |
| `void liberar(Mapa & entrada)` | Destroys the entry's depth target in the backend and leaves it empty. |

#### `struct Rendering::MapaSombras::Mapa`

Shadow map on the GPU: depth target handle, handle of its texture, whether it is a cubemap, and its resolution.

#### Free and internal functions

| Function | Description |
|---|---|
| `ResultadoSeleccion seleccionarProyectores(const CandidatoProyector * candidatos,int cantidad,int limite,const glm::vec3 & centroEscena,ProyectorSombra * salida,const glm::vec3 * limiteMin=nullptr,const glm::vec3 * limiteMax=nullptr)` | Iterates over the candidates in order and, up to `limite`, computes each projector into `salida`: six cubemap matrices for point lights, an orthographic matrix centered on `centroEscena` for directional lights (covering the scene box if given) and a perspective matrix for spots, together with the texel size. Returns the chosen ones and those discarded by the limit. |
| `void aplicarTopesProyecto(CandidatoProyector & candidato,const ConfigRendimiento::Sombras & tope)` | Limits the candidate's resolution to the project's maximum and, if a shadow distance is configured, clamps its range and radius to that value. |

### [`Rendering/Sombras/MapaSombras.cpp`](../../FunshiEngineGL/src/Rendering/Sombras/MapaSombras.cpp)

#### Free and internal functions

| Function | Description |
|---|---|
| `float texelPerspectiva(float campoGrados,float alcance,int resolucion)` | Returns the approximate size of a texel in world units for a perspective projection with that field of view and resolution, measured at half the range. |
| `void profundidadesCaja(const glm::vec3 & centro,const glm::vec3 & direccion,const glm::vec3 & minimo,const glm::vec3 & maximo,float & profMin,float & profMax)` | Computes the minimum and maximum depth of the box's corners (and center) along the light's direction, rounded outward in steps of 8 units. |

### [`Rendering/Sombras/PasadaSombras.h`](../../FunshiEngineGL/src/Rendering/Sombras/PasadaSombras.h)

#### `class Rendering::PasadaSombras`

Shadow pass of a frame: collects the lights with an active `Sombras`, prioritizes directional lights and those closest to the camera focus, prepares the maps, draws from each light the geometry with `Model` and the terrains that touch its volume, and hands the casters to the `MeshRenderer`. Reuses unchanged maps according to their signature and, if it can copy depth, combines a cached static map with the drawing of the dynamic objects.

| Function | Description |
|---|---|
| `explicit PasadaSombras(Backend::IRenderBackend & backend)` | Creates the pass associated with the backend, with the regular and static map managers. |
| `void ejecutar(const Entrada & entrada,MeshRenderer & meshRenderer)` | Executes the pass: collects candidates and geometry, frames the directional light in front of the camera, chooses up to 4 projectors, prepares and draws or reuses each map, releases the leftover slots, restores the window's framebuffer and viewport and passes the projectors to the `MeshRenderer`. Reports on the error output the lights discarded by the limit, only when their count changes, and the maps that could not be created. |
| `const std::vector<ProyectorSombra> & proyectores() const` | Returns the projectors with a map from the last frame. |
| `int mallasDibujadas() const` | Returns the number of meshes drawn in the maps of the last frame, adding up faces and lights. |
| `void recogerCandidatos(const Entrada & entrada)` | Builds the candidate list with the lights whose owning object has the `Sombras` component active, applying the project's performance caps. |
| `bool recogerGeometria(const Entrada & entrada)` | Traverses the active objects and gathers the terrains with data and the `Model` meshes of the main layer, with their matrix and their world box (local box cached per mesh), and accumulates the scene's box using the bounding sphere for dynamic ones. Returns `false` if there is no geometry. |
| `void dibujarGeometria(MeshRenderer & meshRenderer,const glm::mat4 & matriz,const ProyectorSombra & proyector,FiltroGeometria filtro=FiltroGeometria::Todas)` | Draws into the active map the depth of the filtered geometry that touches the light's volume, with distance-based LOD and instancing according to the configuration, marks animators as drawn and draws the terrains. If any draw fails, the map is marked as incomplete. |
| `FirmaSombra firmaDe(const ProyectorSombra & proyector,const MapaSombras::Mapa & mapa,FiltroGeometria filtro=FiltroGeometria::Todas) const` | Computes the map's signature from its texture, resolution, type, the light's position and range, its matrices and each filtered mesh or terrain that touches the volume; a mesh with bones invalidates the signature. |

#### `struct Rendering::PasadaSombras::Entrada`

Input data of the shadow pass: lights with their owning objects, list of scene objects, asset manager, terrain renderer, camera position and forward vector, and size of the window framebuffer to restore it.

#### `struct Rendering::PasadaSombras::Geometria`

Mesh of a shadow-casting object already in world space: model matrix, bounding box, bone matrices and animator if it has them, and whether it is static.

#### `enum Rendering::PasadaSombras::FiltroGeometria`

Selection of geometry to draw or sign: `Todas`, `SoloEstaticas` or `SoloDinamicas`.

#### `struct Rendering::PasadaSombras::GeometriaTerreno`

Shadow-casting terrain, with its model matrix and its world box.

#### `struct Rendering::PasadaSombras::CajaCacheMalla`

Cached local box of a mesh, together with the vertex count and the geometry revision used to invalidate it.

### [`Rendering/Sombras/PasadaSombras.cpp`](../../FunshiEngineGL/src/Rendering/Sombras/PasadaSombras.cpp)

#### Free and internal functions

| Function | Description |
|---|---|
| `TipoLuzProyector tipoDe(int tipoLuz)` | Converts the light type of `LightData` (0 directional, 2 spot, other point) into `TipoLuzProyector`. |
| `bool objetoEstaticoParaSombra(GameObject * obj,const Mesh * malla,bool tieneHuesos)` | Returns `true` if the object can be treated as static for shadows: it has a mesh without bones or modified geometry, has no animators, its `RigidBody` has no positive mass and neither it nor its ancestors have scripts. |

### [`Rendering/Sombras/UniformsSombras.h`](../../FunshiEngineGL/src/Rendering/Sombras/UniformsSombras.h)

#### Free and internal functions

| Function | Description |
|---|---|
| `void configurarSamplers(ShaderProgram & shader)` | Activates the program and assigns units 4 to 7 to the `uShadowMap<s>` samplers and units 8 to 11 to `uShadowCube<s>`. The per-slot locations are resolved once per program. |
| `void subir(ShaderProgram & shader,const std::vector<ProyectorSombra> & proyectores)` | Activates the program and uploads `uShadowCount` and, for each slot, the matrix, whether it is a cubemap, the light index, the bias, the strength, the texel size, the world-space texel, the field tangent, the light position and the range. The per-slot locations are resolved once per program. |
| `void enlazarTexturas(Backend::IRenderBackend & backend,const std::vector<ProyectorSombra> & proyectores)` | Binds each projector's texture to its unit: cubemap on unit 8 plus the slot and 2D on unit 4 plus the slot; skips those without a texture. |

### [`Rendering/Sombras/UniformsSombras.cpp`](../../FunshiEngineGL/src/Rendering/Sombras/UniformsSombras.cpp)

#### Free and internal functions

| Function | Description |
|---|---|
| `int cantidadSlots(const std::vector<ProyectorSombra> & proyectores)` | Returns the number of casters limited to `kMaxProyectoresSombra`. |
| `void nombre(char * destino,std::size_t tam,const char * formato,int indice)` | Writes into `destino` the name of a uniform formatted with the index. |

## Rendering/Terreno

Rendering of `Terreno` components with continuous distance-based level of detail (CDLOD). `QuadtreeTerreno` selects on the CPU the heightmap nodes to draw with their geomorphing, and `TerrenoRenderer` keeps each terrain's heightmap, splatmap, hole mask and layer textures on the GPU, updates them by revision or by region, and draws the color and shadow geometry.

### [`Rendering/Terreno/QuadtreeTerreno.h`](../../FunshiEngineGL/src/Rendering/Terreno/QuadtreeTerreno.h)

#### `struct Rendering::Cdlod::NodoSeleccionado`

Quadtree node chosen for drawing: corner and side in heightmap cells, level of detail (0 is the finest) and quadrant to draw (-1 the whole node, 0 to 3 a quarter).

#### `struct Rendering::Cdlod::ParametrosSeleccion`

Node selection parameters: camera position in the terrain's local space, whether nodes are culled by frustum, the six frustum planes, and the base range of the first level (0 uses the safe minimum).

#### `class Rendering::Cdlod::QuadtreeTerreno`

CDLOD quadtree of a heightmap with a resolution of 2^n + 1, without GPU access. Stores the height bounds of each node per level, computes the range and the geomorphing span of each level, and selects the nodes (whole or per quadrant) to draw according to the distance to the camera and the frustum.

| Function | Description |
|---|---|
| `bool construir(int resolucion,const std::vector<std::uint16_t> & alturas,float escalaAltura,float pasoX,float pasoZ)` | Builds the quadtree from the 16-bit heights: computes the number of levels and the height bounds of the leaves and combines them toward the upper levels. Returns `false` if the resolution is not 2^n + 1 with at least `kCeldasGrilla` cells or if the number of heights does not match. |
| `void actualizarRegion(int x0,int z0,int x1,int z1,const std::vector<std::uint16_t> & alturas)` | Recomputes the height bounds of the leaves that touch the given vertex rectangle and of their ancestors at all levels. Does nothing if the quadtree is not valid or the heights do not have the expected size. |
| `bool valido() const` | Indicates whether the quadtree was built with at least one level. |
| `int niveles() const` | Returns the number of levels of detail. |
| `int resolucion() const` | Returns the heightmap resolution it was built with. |
| `float rangoBaseMinimo() const` | Returns the smallest base range with which the levels connect: the 3D diagonal of a level 1 node (including the terrain's total height) with a 5 % margin. Returns 1 if the quadtree is not valid. |
| `float rango(int nivel,float rangoBase) const` | Returns the level's range: the larger of `rangoBase` and the minimum base range, multiplied by 2^nivel. |
| `void morph(int nivel,float rangoBase,float & inicio,float & fin) const` | Computes in `inicio` and `fin` the distances of the level's geomorphing span: it ends at its range and starts at 66 % between the previous level's range and its own; the highest level receives unreachable distances. |
| `void seleccionar(const ParametrosSeleccion & parametros,std::vector<NodoSeleccionado> & salida) const` | Clears `salida` and fills it by traversing from the root nodes with the nodes or quadrants to draw according to the parameters. Adds nothing if the quadtree is not valid. |
| `void cajaNodo(int nivel,int x0,int z0,glm::vec3 & minimo,glm::vec3 & maximo) const` | Computes the box aligned in local space of the node at the given level that starts at cell (`x0`, `z0`), with the node's minimum and maximum height. |
| `static void extraerPlanos(const glm::mat4 & clipDesdeLocal,glm::vec4 planos[6])` | Extracts the six normalized frustum planes in local space from the projection-times-view-times-model matrix; a point is inside if `ax + by + cz + d >= 0`. |
| `int nodosPorLado(int nivel) const` | Returns the number of nodes per side of the level. |
| `int tamanoNodo(int nivel) const` | Returns the side length in cells of a node at the level: `kCeldasGrilla` times 2^level. |
| `void calcularHoja(int ix,int iz,const std::vector<std::uint16_t> & alturas)` | Traverses the heights of leaf (`ix`, `iz`) including its edges and stores its minimum and maximum height scaled to world units. |
| `void combinar(int nivel,int ix,int iz)` | Computes the height bounds of the node at the given level as the minimum and maximum of its four children. |
| `void seleccionarNodo(const ParametrosSeleccion & p,float rangoBase,int nivel,int ix,int iz,std::vector<NodoSeleccionado> & salida) const` | Recursively selects a node: discards it if it is outside the frustum, adds it whole if it is a leaf or the camera does not reach the lower level's range, and otherwise descends into the reached children and adds, as quadrants of the parent, the visible children outside that range. |
| `bool enFrustum(const ParametrosSeleccion & p,int nivel,int x0,int z0) const` | Indicates whether the node's box is at least partially inside the frustum by testing the innermost vertex against each plane; returns `true` if no frustum is used. |
| `bool tocaEsfera(int nivel,int x0,int z0,const glm::vec3 & centro,float radio) const` | Indicates whether the node's box intersects the sphere with `centro` and `radio`. |

#### `struct Rendering::Cdlod::QuadtreeTerreno::Limites`

Minimum and maximum height, in world units, of a quadtree node.

#### Free and internal functions

| Function | Description |
|---|---|
| `void construirGrilla(std::vector<float> & posiciones,std::vector<unsigned int> & indices)` | Generates the grid shared by all nodes: (`kCeldasGrilla` + 1)² vertices (x, 0, z) in [0, 1] and their triangles with a diagonal from (x, z) to (x + 1, z + 1), with the indices grouped by quadrant. |
| `void rangoCuadrante(int cuadrante,unsigned int & inicio,unsigned int & cantidad)` | Returns in `inicio` and `cantidad` the grid's index range for quadrant 0 to 3, or the whole grid for any other value. |

### [`Rendering/Terreno/QuadtreeTerreno.cpp`](../../FunshiEngineGL/src/Rendering/Terreno/QuadtreeTerreno.cpp)

#### Free and internal functions

| Function | Description |
|---|---|
| `bool esPotenciaDeDos(int n)` | Indicates whether `n` is a positive power of two. |

### [`Rendering/Terreno/TerrenoRenderer.h`](../../FunshiEngineGL/src/Rendering/Terreno/TerrenoRenderer.h)

#### `class Rendering::TerrenoRenderer`

Draws the `Terreno` components with CDLOD. For each terrain it keeps on the GPU the R16 heightmap, the RGBA8 splatmap layered texture, the hole mask, the layer texture and normal arrays and a layer data table, together with its CPU quadtree; it updates them only when the corresponding revision changes and uses the lighting, shadows and fog of `MeshRenderer`.

| Function | Description |
|---|---|
| `TerrenoRenderer()` | Default constructor: no backend, no shaders and no loaded terrains. |
| `~TerrenoRenderer()` | Destructor: calls `clearCache()` to release the GPU resources of the terrains and the grid mesh. |
| `TerrenoRenderer(const TerrenoRenderer &) = delete` | Deleted copy constructor: `TerrenoRenderer` cannot be copied. |
| `TerrenoRenderer & operator =(const TerrenoRenderer &) = delete` | Deleted copy assignment operator: `TerrenoRenderer` cannot be copied. |
| `void setBackend(Backend::IRenderBackend & backend)` | Sets the render backend with which textures and meshes are created and drawing is performed. |
| `void setGestorShaders(GestorShaders * gestor)` | Sets the manager from which the `terreno` and `terreno_profundidad` shaders are obtained. |
| `void setTextureManager(TextureManager * manager)` | Sets the texture manager with which the layer images are loaded. |
| `void iniciarFrame()` | Increments the frame counter and releases the GPU resources of terrains that have not been drawn for more than 120 frames. Must be called once per frame before drawing. |
| `bool dibujar(const Terreno & terreno,const float modelo[16],const float view[16],const float projection[16],MeshRenderer & entorno)` | Synchronizes the GPU with the terrain, selects the CDLOD nodes visible from the camera, applies the `MeshRenderer` environment (per-node lights if applicable), the textures and the brush, and draws each node or quadrant with the shared grid. Returns `false` if there is no data, shader or GPU resources. With instancing in the backend and no per-node lights, consecutive nodes with the same index range go in one instanced draw (`dibujarNodosInstanciados`); otherwise one by one. |
| `bool dibujarProfundidad(const Terreno & terreno,const float modelo[16],const glm::mat4 & matrizLuz,const glm::vec3 & camaraMundo,bool esCubo,const glm::vec3 & posicionLuz,float alcance)` | Draws the terrain's depth into the bound shadow map with the `terreno_profundidad` shader, selecting the nodes with the view's camera and the frustum of `matrizLuz`; in point light cubes it writes distance over range. Returns `false` if the shader or the data is missing. With instancing in the backend it groups the nodes like `dibujar`. |
| `void setPincel(const Terreno * terreno,const glm::vec3 & centroLocal,float radio,const glm::vec3 & color)` | Sets the editor brush ring drawn over the given terrain, with center in local space, radius (0 hides it) and color. |
| `std::size_t nodosDibujados() const` | Returns the number of nodes selected in the last call to `dibujar`. |
| `void clearCache()` | Releases the GPU resources of all terrains, the cached layer images, the list of failed textures and the grid mesh. |
| `bool inicializar()` | Gets the `terreno` shader and creates the CDLOD grid mesh if they do not exist yet. Returns `false` if the backend or the shader manager is missing or if the shader could not be obtained, a case that is logged and not retried. |
| `GpuTerreno * sincronizar(const Terreno & terreno)` | Updates the terrain's GPU copy according to its height, paint, layer and hole revisions, uploading only the modified region when possible and rebuilding the quadtree if the full heights change. Returns the GPU entry, or `nullptr` if there is no heightmap or the quadtree could not be built. |
| `void subirRegion(GpuTerreno & gpu,const Terreno & terreno,MapaTerreno mapa,const RegionTerreno & region)` | Uploads to the GPU only the modified rectangle of the given map: heights (and updates the quadtree), paint (converted to the splatmap resolution with a one-texel margin) or holes (the cells with a vertex in the region). |
| `void subirPintura(GpuTerreno & gpu,const Terreno & terreno)` | Uploads the full splatmap to a layered RGBA8 2D texture with one layer per group of four channels, recreating it if the resolution or the number of groups changed. Does nothing if the data size is inconsistent. |
| `void subirPinturaRegion(GpuTerreno & gpu,const Terreno & terreno,int x0,int z0,int x1,int z1)` | Uploads to each layer of the splatmap texture the texel rectangle [`x0`, `x1`] x [`z0`, `z1`]. |
| `void subirCapas(GpuTerreno & gpu,const Terreno & terreno)` | Recreates the layers' diffuse and normal texture arrays (without repeating paths, resampled to the side of the largest up to 2048 and with mipmaps) and the 3-row RGBA8 layer table with color, texture index, size, normal index and strength, and anti-tiling. |
| `std::shared_ptr<const Image> imagenCapa(const std::string & ruta)` | Returns the image of the layer texture at that path, cached by path. Returns `nullptr` if the path is empty, there is no texture manager or the load failed (the path is marked as failed and the error is logged). |
| `void dibujarNodosInstanciados(ShaderProgram & s,const Cdlod::QuadtreeTerreno & quadtree,const std::vector<Cdlod::NodoSeleccionado> & nodos,float rangoBase)` | Draws the nodes with the program in use: splits the sequence by index range with `agruparTramosIguales` and draws each run of two or more nodes in one instanced draw, with `uNodo` in column 0 and `uMorph` in column 1 of the matrix of each copy; a single node goes with the uniforms. The copies are rasterized in `nodos` order and `uInstanciado` is left at 0. |

### [`Rendering/Terreno/TerrenoRendererCapas.cpp`](../../FunshiEngineGL/src/Rendering/Terreno/TerrenoRendererCapas.cpp)

#### Free and internal functions

| Function | Description |
|---|---|
| `std::vector<std::uint8_t> grupo(const funshi::assets::DatosTerrenoAsset & datos,int g,int x0,int z0,int x1,int z1)` | Extracts from the splatmap channels 4g to 4g+3 of the rectangle [`x0`, `x1`] x [`z0`, `z1`] as contiguous RGBA pixels. |
| `std::vector<std::uint8_t> remuestrear(const Image & img,int lado)` | Resamples an RGBA image to `lado` x `lado` with bilinear interpolation, wrapping the edges as a tile; if it already has that size it copies it as is. |

### [`Rendering/Terreno/TerrenoRendererDetalle.h`](../../FunshiEngineGL/src/Rendering/Terreno/TerrenoRendererDetalle.h)

#### `struct Rendering::TerrenoRenderer::GpuTerreno`

GPU resources of a terrain: heights, holes and layer table textures, splatmap, layer texture and normal arrays, resolutions, uploaded revisions of each map, last frame drawn, and the CDLOD quadtree.

| Function | Description |
|---|---|
| `~GpuTerreno()` | Destructor: destroys in the backend the terrain's valid 2D textures and texture arrays. |
| `void subir(Backend::Handle & textura,const Backend::Image2D & img)` | Creates the 2D texture with the image if the handle is invalid, or updates its contents if it already exists. |

#### Free and internal functions

| Function | Description |
|---|---|
| `inline Image2D imagen(int ancho,int alto,const void * pixels,TextureFormat formato,TextureFilter filtro)` | Builds an `Image2D` description with the given size, pixels, format and filter and clamped edges (`clampToEdge`). |
| `template<typename T> std::vector<T> recorte(const std::vector<T> & origen,int lado,int componentes,int x0,int z0,int ancho,int alto)` | Copies to a new vector the rectangle of `ancho` x `alto` pixels starting at (`x0`, `z0`) of an image of `lado` pixels per row and `componentes` values per pixel. |

## Rendering/Texturas

GPU counterpart of the engine's images. `TextureGL` uploads a CPU `Image` as a 2D texture through the injected render backend and releases it on destruction; the renderer caches it by image identity.

### [`Rendering/Texturas/TextureGL.h`](../../FunshiEngineGL/src/Rendering/Texturas/TextureGL.h)

#### `class TextureGL`

GPU 2D texture that owns through RAII an opaque `Rendering::Backend::IRenderBackend` handle, created from an RGBA8 `Image` with configurable filter, wrap mode and mipmaps. It is not copyable but it is movable; the renderer caches it by image identity.

| Function | Description |
|---|---|
| `void destroy()` | Destroys the texture in the backend if it exists, invalidates the handle and sets width and height to 0. |
| `explicit TextureGL(Rendering::Backend::IRenderBackend & backend)` | Constructs an empty texture (not uploaded) associated with the given backend. |
| `~TextureGL()` | Destroys the GPU texture if it was uploaded. |
| `TextureGL(const TextureGL &) = delete` | Deleted copy constructor: `TextureGL` cannot be copied. |
| `TextureGL & operator =(const TextureGL &) = delete` | Deleted copy assignment operator: `TextureGL` cannot be copied. |
| `TextureGL(TextureGL && other)` | Move constructor: takes the backend, handle and dimensions from `other` and leaves it without a texture. |
| `TextureGL & operator =(TextureGL && other)` | Move assignment: destroys its own texture, takes the backend, the handle and the dimensions from `other` and leaves it without a texture. |
| `void upload(const Image & image,Rendering::Backend::TextureFilter filter=Rendering::Backend::TextureFilter::Linear,bool clampToEdge=false,bool generateMipmaps=false)` | Replaces the current texture by creating a new one in the backend with the pixels of `image`, the given filter, wrap mode (`clampToEdge`) and mipmap generation. Does nothing if the image is empty; if the backend fails the texture is left not uploaded. |
| `bool isUploaded() const` | Returns `true` if there is a valid texture on the GPU. |
| `int getWidth() const` | Returns the width of the uploaded texture, or 0. |
| `int getHeight() const` | Returns the height of the uploaded texture, or 0. |
| `void bindUnit(int unit) const` | Binds the texture to texture unit `unit` through the backend; does nothing if it is not uploaded. |

## Rendering/UI

Rendering of interface Canvases in Camera and World mode within the 3D scene. Converts already positioned widgets into textured triangles on a plane on the CPU, generates an SDF glyph atlas from a TTF font and draws the geometry in GPU batches that are only re-uploaded when it changes.

### [`Rendering/UI/AtlasFuente.h`](../../FunshiEngineGL/src/Rendering/UI/AtlasFuente.h)

#### `class AtlasFuente`

Glyph atlas of a TTF font with a signed distance field (SDF), generated on the CPU with one byte per pixel and the metrics of each glyph. It is used by Canvas text in Camera and World mode, which looks sharp at any distance; whoever draws uploads the image to the GPU only once.

| Function | Description |
|---|---|
| `bool cargar(const std::string & rutaTtf,float tamanoBase=48.0f,int margen=8)` | Reads the TTF file at `rutaTtf` and builds the atlas with `cargarDesdeMemoria`. Returns `false` if the file cannot be read or is not a valid font. |
| `bool cargarDesdeMemoria(const std::vector<unsigned char> & ttf,float tamanoBase=48.0f,int margen=8)` | Builds the atlas from the bytes of a TTF font: generates the SDF of each code point of `codigosDelAtlas` present in the font with the base size (minimum 8) and the margin (minimum 1), packs them in rows onto an image of fixed width and power-of-two height, and computes the texture coordinates. Returns `false` if the data is empty or is not a font. |
| `bool valido() const` | Indicates whether the atlas has generated pixels. |
| `const Glifo * glifo(std::uint32_t codigo) const` | Returns the glyph for the given Unicode code point or, if the font does not have it, the one for `'?'`; returns `nullptr` if that does not exist either. |
| `float tamanoBase() const` | Returns the line height in pixels with which the atlas was generated. |
| `float ascenso() const` | Returns the distance in pixels from the top of the line to the baseline. |
| `int ancho() const` | Returns the width in pixels of the atlas image. |
| `int alto() const` | Returns the height in pixels of the atlas image. |
| `const std::vector<unsigned char> & pixeles() const` | Returns the pixels of the atlas image, one distance byte per pixel. |
| `std::vector<std::uint32_t> codigos() const` | Returns the Unicode code points present in the atlas, sorted in ascending order. |
| `float anchoTexto(const std::string & textoUtf8,float tamano) const` | Returns the width in pixels of the first line of the UTF-8 text drawn at size `tamano`, adding up the advances of its scaled glyphs. |
| `static std::uint32_t siguienteCodigo(const std::string & texto,std::size_t & i)` | Decodes the next Unicode code point of the UTF-8 text starting at position `i` and advances `i`; returns U+FFFD on an invalid lead byte, a truncated sequence or an incorrect continuation byte. |

#### `struct AtlasFuente::Glifo`

Metrics of a glyph in pixels at the base size: pen advance, box relative to the baseline with Y pointing down (including the SDF margin), texture coordinates in the atlas, and whether it is visible (spaces have no pixels).

### [`Rendering/UI/AtlasFuente.cpp`](../../FunshiEngineGL/src/Rendering/UI/AtlasFuente.cpp)

#### `struct AtlasFuente::cargarDesdeMemoria::Mapa`

Local structure of `cargarDesdeMemoria` with the generated SDF of a glyph: Unicode code point, size, offsets, and pointer to the pixels returned by stb_truetype.

#### `struct AtlasFuente::cargarDesdeMemoria::Lugar`

Local structure of `cargarDesdeMemoria` with the (x, y) position in pixels of a glyph within the atlas image.

#### Free and internal functions

| Function | Description |
|---|---|
| `std::vector<std::uint32_t> codigosDelAtlas()` | Returns the list of Unicode code points included in the atlas: printable ASCII (0x20–0x7E), Latin-1 (0xA0–0xFF) and some typographic signs (quotes, dashes, ellipsis, bullet and euro). |

### [`Rendering/UI/CanvasRenderer3D.h`](../../FunshiEngineGL/src/Rendering/UI/CanvasRenderer3D.h)

#### `class Rendering::CanvasRenderer3D`

Renderer of Canvases in Camera and World mode within the 3D scene. Uploads the `GeometriaCanvas` geometry to backend batches with the particle format, one per span, keeps each Canvas's batches across frames and only updates them when they change; draws with alpha blending and depth testing without writing depth, using the `ui3d` shader.

| Function | Description |
|---|---|
| `CanvasRenderer3D()` | Default constructor. |
| `~CanvasRenderer3D()` | Destructor: releases all GPU resources by calling `destruir`. |
| `CanvasRenderer3D(const CanvasRenderer3D &) = delete` | Deleted copy constructor: `CanvasRenderer3D` cannot be copied. |
| `CanvasRenderer3D & operator =(const CanvasRenderer3D &) = delete` | Deleted copy assignment operator: `CanvasRenderer3D` cannot be copied. |
| `void setBackend(Backend::IRenderBackend & backend)` | Assigns the render backend with which the batches and textures are created, updated and drawn. |
| `void setGestorShaders(GestorShaders * gestor)` | Assigns the shader manager from which the `ui3d` shader is obtained. |
| `void setTextureManager(TextureManager * manager)` | Assigns the texture manager from which the widget images are loaded. |
| `const AtlasFuente * atlas()` | Returns the text atlas, which it builds the first time with the engine's Noto Sans font; returns `nullptr` if it did not find the font or could not generate it. |
| `void dibujar(const void * clave,const void * vista,const std::vector<GeometriaCanvas::Tramo> & tramos,const float view[16],const float projection[16])` | Draws the spans of a Canvas identified by the (`clave`, `vista`) pair: reuses or creates one batch per span, re-uploads only those that changed, releases the leftover ones and draws each span with the color, image or text mode, binding the corresponding texture. Modifies the blending and depth write state and restores it when finished. |
| `void finFrame()` | Closes the frame: releases the batches of Canvases that have gone more than `kFramesSinUso` frames without being drawn and increments the frame counter. |
| `void limpiarEscena()` | Releases the batches of all Canvases and empties the image cache and the list of failed images, keeping the shader and the font atlas. |
| `void destruir()` | Releases all batches, the image cache, the atlas texture and the shader. |
| `bool inicializar()` | Gets the `ui3d` shader from the shader manager the first time. Returns `true` if the shader is available and `false` if the backend or the manager is missing, or if obtaining it failed, in which case it does not try again. |
| `bool enlazarImagen(const std::string & ruta)` | Loads the image at `ruta` with the texture manager, uploads it to the GPU the first time (cached per image instance) and binds it to unit 0. Returns `false` if the path is empty, dependencies are missing or loading fails; a failed image is not retried. |
| `bool enlazarAtlas()` | Creates the text atlas R8 texture in the backend the first time and binds it to unit 0. Returns `false` if there is no atlas, no backend or the texture could not be created. |
| `void liberar(Entrada & entrada)` | Destroys the batches of the given entry in the backend and empties its list. |

#### `struct Rendering::CanvasRenderer3D::Lote`

GPU batch of a span: backend handle, vertex count and copy of the uploaded data, used to detect changes.

#### `struct Rendering::CanvasRenderer3D::Entrada`

Batches of a Canvas together with the number of the last frame in which it was drawn.

### [`Rendering/UI/GeometriaCanvas.h`](../../FunshiEngineGL/src/Rendering/UI/GeometriaCanvas.h)

#### `enum GeometriaCanvas::TipoTramo`

Draw state of a Canvas geometry span: `Color` (flat color), `Imagen` (texture from a file) or `Texto` (glyph atlas).

#### `struct GeometriaCanvas::Tramo`

Sequence of triangles of a Canvas drawn consecutively with the same state: span type, image path (only for `Imagen`) and 9-float vertices (position, texture coordinates and RGBA color).

| Function | Description |
|---|---|
| `std::size_t cantidadVertices() const` | Returns the number of vertices in the span (floats divided by 9). |

#### Free and internal functions

| Function | Description |
|---|---|
| `std::vector<Tramo> construir(const LienzoUI & lienzo,const SistemaUI * sistema,const PlanoCanvas & plano,const AtlasFuente * atlas)` | Builds the geometry spans of the canvas, whose layout is already computed, on the given plane: panels as rectangles, images, labels and buttons with the color according to the mouse state provided by `sistema` (may be null). Without a valid atlas it generates no text; returns an empty list if the plane is not valid. |
| `std::vector<std::string> lineas(const std::string & texto,float tamano,float anchoMaximo,const AtlasFuente & atlas)` | Splits the text into lines at the line breaks and, if `anchoMaximo` is positive, wraps each paragraph word by word so as not to exceed that width; a word longer than the width stays alone on its line. |

### [`Rendering/UI/GeometriaCanvas.cpp`](../../FunshiEngineGL/src/Rendering/UI/GeometriaCanvas.cpp)

#### `class GeometriaCanvas::(anonymous)::Constructor`

Internal accumulator of geometry spans: appends quads to the last span if it has the same type and texture, or opens a new one, projecting the Canvas pixel coordinates onto its plane.

| Function | Description |
|---|---|
| `explicit Constructor(const PlanoCanvas & plano)` | Constructor: stores a reference to the Canvas plane onto which the quads are projected. |
| `void tramo(TipoTramo tipo,const std::string & ruta=std::string ())` | Opens a new span with the given type and texture path, unless the last span already has the same type and the same path. |
| `void quad(float x0,float y0,float x1,float y1,float u0,float v0,float u1,float v1,const ColorUI & c)` | Adds to the current span the two triangles of the rectangle (`x0`, `y0`)–(`x1`, `y1`) in Canvas pixels, projected onto the plane, with the given texture coordinates and color `c`. Ignores empty rectangles or fully transparent colors. |
| `std::vector<Tramo> tomar()` | Removes spans without vertices and returns the accumulated span list, moving it out of the builder. |
| `void vertice(const glm::vec3 & p,float u,float v,const ColorUI & c)` | Adds to the current span a 9-float vertex: position, texture coordinates and RGBA color. |

#### Free and internal functions

| Function | Description |
|---|---|
| `ColorUI multiplicarAlfa(ColorUI c)` | Returns a copy of the color with its four RGBA components clamped to [0, 1]. |
| `void texto(Constructor & c,const AtlasFuente & atlas,const WidgetUI & w,const RectUI & r,bool esBoton)` | Generates a widget's text quads over the atlas: splits the text into lines with optional width wrapping, aligns the block within the rectangle according to the type (button or label), the horizontal alignment and the vertical centering, and adds one quad per visible glyph in a text span. |
| `void imagen(Constructor & c,const std::string & ruta,const RectUI & r,const ColorUI & color)` | Adds, in an image span with the given path, a quad that covers the rectangle with vertically flipped texture coordinates and the given color. |
| `void rectangulo(Constructor & c,const RectUI & r,const ColorUI & color)` | Adds, in a flat color span, a quad that covers the rectangle with the given color. |
