# API Reference — Assets

[Español](Assets.md) · **English** · [Português](Assets.pt.md) · [Русский](Assets.ru.md) · [Deutsch](Assets.de.md) · [日本語](Assets.ja.md)

Loads, caches and describes the project's resources on the CPU, without depending on OpenGL: meshes (`Mesh`, `AssetManager`, `AssimpMeshLoader`), images (`Image`, `TextureManager`, `StbImageLoader`), tilesets, geometric primitives and the editable sprite canvas. Includes path utilities (`AssetPath`), file classification by type (`TiposArchivo`) and the exceptions thrown when a resource is missing or cannot be loaded.

Each file of `FunshiEngineGL/src/` is listed with its classes, structs, unions and enums; under each type, a table lists all of its member functions. Functions that do not belong to a type (free, namespace-level or file-internal) are listed at the end of each file.

## [`Assets/AssetException.h`](../../FunshiEngineGL/src/Assets/AssetException.h)

### `class AssetNotFoundException`

Exception derived from `RuntimeException` thrown when an asset is requested that does not exist or cannot be located (for example, `AssetManager::getMesh` with no registered loader).

| Function | Description |
|---|---|
| `explicit AssetNotFoundException(const std::string & assetPath)` | Constructs the exception with the message "Asset no encontrado: " followed by `assetPath` and the type name `AssetNotFoundException`. |

### `class AssetLoadException`

Exception derived from `RuntimeException` indicating that an asset was located but its loading failed (corrupt file, unsupported format or empty geometry).

| Function | Description |
|---|---|
| `explicit AssetLoadException(const std::string & assetPath,const std::string & detail="")` | Constructs the exception with the message "No se pudo cargar el asset '<ruta>'", to which it appends ": " and `detail` when the latter is not empty. |

## [`Assets/AssetPath.h`](../../FunshiEngineGL/src/Assets/AssetPath.h)

### Free and internal functions

| Function | Description |
|---|---|
| `inline std::string normalize(std::string path)` | Normalizes a path: converts `\` into `/`, collapses repeated slashes and removes the trailing slash, preserving the UNC prefix `//` and the drive root `C:/`. Paths with the `\\?\` or `\\.\` prefix are returned unchanged. |
| `inline std::string lowercase(std::string s)` | Returns a copy of the string with all its characters converted to lowercase with `std::tolower`. |
| `inline std::string extension(const std::string & path)` | Returns the extension of the normalized path, without the dot and in lowercase (for example `obj`), or an empty string if the last component has no dot. |
| `inline bool hasExtension(const std::string & path,const std::string & ext)` | Returns `true` if the extension of `path` matches `ext` case-insensitively. |
| `inline std::string join(const std::string & base,const std::string & rel)` | Joins a base path with a relative one by inserting `/` and normalizes the result; if either of the two is empty it returns the other one normalized. |
| `inline bool isAbsolute(const std::string & path)` | Returns `true` if the normalized path is absolute according to `std::filesystem::path::is_absolute`. |
| `inline std::string basename(const std::string & path)` | Returns the name of the last path component without its extension (for example, `models/cubo.obj` gives `cubo`). |

## [`Assets/Imagenes/Image.h`](../../FunshiEngineGL/src/Assets/Imagenes/Image.h)

### `struct Image`

Image decoded on the CPU, independent of OpenGL, with width, height, channels (always 4, RGBA8) and the pixel vector. It is produced by the `ITextureLoader` implementations, shared by `TextureManager` among materials, and uploaded to the GPU by the renderer as `TextureGL`; each instance has a unique `idInstancia`.

| Function | Description |
|---|---|
| `static std::uint64_t generarIdInstancia()` | Returns a unique, increasing identifier for a new `Image` instance, taken from a static atomic counter that starts at 1. |
| `bool isEmpty() const` | Returns `true` if the image has no pixels. |

## [`Assets/Imagenes/LienzoSprite.h`](../../FunshiEngineGL/src/Assets/Imagenes/LienzoSprite.h)

### `struct ColorPixel`

RGBA color with 8 bits per channel used by `LienzoSprite`; it defaults to opaque white (255, 255, 255, 255).

| Function | Description |
|---|---|
| `bool operator ==(const ColorPixel & o) const` | Returns `true` if the four channels (r, g, b, a) are equal to those of `o`. |
| `bool operator !=(const ColorPixel & o) const` | Returns `true` if any channel differs from `o`; it is the negation of `operator==`. |

### `class LienzoSprite`

CPU RGBA pixel canvas for the sprite editor, up to 2048 px per side. Provides brush, line, rectangle, ellipse, bucket fill, flip, rotation and resize tools, an undo/redo history of up to 50 steps, image loading with stb_image and PNG saving with miniz; it keeps a version counter and a modified flag.

| Function | Description |
|---|---|
| `LienzoSprite() = default` | Default constructor: leaves an empty canvas (0x0, with no pixels or history), which `valido()` reports as invalid. |
| `bool crearNuevo(int ancho,int alto,ColorPixel relleno={0, 0, 0, 0})` | Creates an `ancho` x `alto` canvas filled with `relleno` (transparent by default), clears the history, increments the version and marks it as modified. Returns `false` without changes if any dimension is less than 1 or greater than 2048. |
| `bool cargarDesdeArchivo(const std::string & rutaAbsoluta,std::string & error)` | Decodes the image at `rutaAbsoluta` to RGBA with stb_image, replaces the canvas contents, empties the history and leaves it as unmodified. Returns `false` and describes the reason in `error` if it cannot be decoded or exceeds 2048 px per side. |
| `bool guardarPng(const std::string & rutaAbsoluta,std::string & error) const` | Encodes the canvas as PNG in memory with miniz, creates the missing destination folders and writes the file to `rutaAbsoluta`. Returns `false` with the reason in `error` if the canvas is empty or the encoding, folder creation or write fails. |
| `int ancho() const` | Returns the canvas width in pixels. |
| `int alto() const` | Returns the canvas height in pixels. |
| `bool valido() const` | Returns `true` if the canvas has positive width and height and a non-empty pixel buffer. |
| `const std::vector<std::uint8_t> & pixeles() const` | Returns a const reference to the RGBA pixel buffer, row by row from the top. |
| `std::uint64_t version() const` | Returns the version counter, which is incremented with every modification of the contents; used to detect when to re-upload the texture. |
| `bool modificado() const` | Returns `true` if the canvas has changes after the last save or load. |
| `void marcarGuardado()` | Clears the modified mark, indicating that the current content is already saved. |
| `ColorPixel obtenerPixel(int x,int y) const` | Returns the color of pixel (`x`, `y`), or transparent (0, 0, 0, 0) if the canvas is not valid or the coordinate is out of range. |
| `void pintarPixel(int x,int y,ColorPixel color)` | Paints a single pixel with `color` if it is inside the canvas and its current color is different; in that case it increments the version and marks the canvas as modified. |
| `void pintarPincel(int cx,int cy,int radioPx,ColorPixel color,bool simetriaH=false,bool simetriaV=false)` | Paints a square block of side `radioPx` (clamped between 1 and 32) centered at (`cx`, `cy`) and mirrors it horizontally, vertically or both according to `simetriaH` and `simetriaV`. Increments the version and marks the canvas as modified. |
| `void dibujarLinea(int x0,int y0,int x1,int y1,int radioPx,ColorPixel color,bool simetriaH=false,bool simetriaV=false)` | Walks the line between (`x0`, `y0`) and (`x1`, `y1`) with Bresenham's algorithm and applies `pintarPincel` at each point with the given size and symmetries. |
| `void dibujarRectangulo(int x0,int y0,int x1,int y1,bool relleno,int grosor,ColorPixel color)` | Draws the rectangle delimited by the two corners, clipped to the canvas, filled or only with a border of `grosor` pixels (minimum 1). Increments the version and marks the canvas as modified. |
| `void dibujarElipse(int x0,int y0,int x1,int y1,bool relleno,ColorPixel color)` | Draws the ellipse inscribed in the rectangle of the two corners, filled or as an outline of approximately one pixel, evaluating the normalized ellipse equation at each pixel. Increments the version and marks the canvas as modified. |
| `int rellenarCubeta(int x,int y,ColorPixel nuevoColor)` | Flood-fills (BFS with 4-neighbourhood) the contiguous region of the color of pixel (`x`, `y`) with `nuevoColor`. Returns the number of pixels painted, or 0 if the coordinate is invalid or the color already matches. |
| `void voltearHorizontal()` | Saves a snapshot in the history and mirrors the canvas from left to right; increments the version and marks it as modified. |
| `void voltearVertical()` | Saves a snapshot in the history and mirrors the canvas from top to bottom; increments the version and marks it as modified. |
| `void rotar90Horario()` | Saves a snapshot and rotates the canvas 90° clockwise, swapping width and height; increments the version and marks it as modified. |
| `void limpiarRectangulo(int x0,int y0,int x1,int y1)` | Saves a snapshot and paints the filled rectangle bounded by the two corners transparent (0, 0, 0, 0). |
| `bool redimensionar(int nuevoAncho,int nuevoAlto,bool reescalarVecino=false)` | Changes the canvas size, first saving a snapshot: crops or extends with transparency from the top-left corner, or rescales by nearest neighbor if `reescalarVecino` is `true`. Returns `false` if the canvas is not valid or the size is outside 1..2048, and `true` without changes if the size is the same. |
| `void guardarSnapshot()` | Pushes the current state (dimensions and pixels) onto the undo stack, discards the oldest one if 50 entries are exceeded and empties the redo stack. Does nothing if the canvas is not valid. |
| `bool puedeDeshacer() const` | Returns `true` if there is at least one snapshot on the undo stack. |
| `bool puedeRehacer() const` | Returns `true` if there is at least one snapshot on the redo stack. |
| `bool deshacer()` | Moves the current state to the redo stack and restores the last undo snapshot; increments the version and marks the canvas as modified. Returns `false` if there is nothing to undo. |
| `bool rehacer()` | Moves the current state to the undo stack and restores the last redo snapshot; increments the version and marks the canvas as modified. Returns `false` if there is nothing to redo. |
| `void escribirCrudo(int x,int y,ColorPixel c)` | Writes the color to pixel (`x`, `y`) without touching the version or the modified flag; ignores coordinates outside the canvas. |

### `struct LienzoSprite::Snapshot`

Saved canvas state for the undo/redo history: width, height and a full copy of the RGBA pixels.

## [`Assets/Imagenes/StbImageLoader.h`](../../FunshiEngineGL/src/Assets/Imagenes/StbImageLoader.h)

### `class StbImageLoader`

`ITextureLoader` implementation based on stb_image: decodes images to 4-channel RGBA and flips them vertically so that the first row ends up at the bottom, as OpenGL expects.

| Function | Description |
|---|---|
| `static void voltearVertical(Image & imagen)` | Reverses the order of the image rows on a copy of its pixels, without using stb_image's global option. Does nothing if the dimensions are not positive or the buffer is smaller than width x height x 4. |
| `std::shared_ptr<Image> load(const std::string & path) override` | Decodes the file at `path` to RGBA with `stbi_load`, copies it into a new vertically flipped `Image` and returns it. Throws `TextureLoadException` with stb_image's reason if the file does not exist or cannot be decoded. |
| `static bool dimensiones(const std::string & path,int & ancho,int & alto)` | Reads only the file header with `stbi_info` and writes its width and height in pixels. Returns `false`, without modifying the outputs, if the file does not exist or its format cannot be probed; does not throw exceptions. |

## [`Assets/Imagenes/TextureException.h`](../../FunshiEngineGL/src/Assets/Imagenes/TextureException.h)

### `class TextureNotFoundException`

Exception derived from `RuntimeException` thrown by `TextureManager` when a texture is requested that is not in the cache and there is no loader to load it.

| Function | Description |
|---|---|
| `explicit TextureNotFoundException(const std::string & texturePath)` | Constructs the exception with the message "Textura no encontrada: " followed by `texturePath` and the type name `TextureNotFoundException`. |

### `class TextureLoadException`

Exception derived from `RuntimeException` indicating that an image was located but could not be decoded or turned out empty.

| Function | Description |
|---|---|
| `TextureLoadException(const std::string & texturePath,const std::string & detail="")` | Constructs the exception with the message "No se pudo cargar la textura '<ruta>'", to which it appends ": " and `detail` when it is not empty. |

## [`Assets/Imagenes/TextureManager.h`](../../FunshiEngineGL/src/Assets/Imagenes/TextureManager.h)

### `class ITextureLoader`

Interface for loading images from disk that `TextureManager` receives through injection. `StbImageLoader` implements it with stb_image; tests without a graphics context can use their own implementations.

| Function | Description |
|---|---|
| `virtual ~ITextureLoader() = default` | Default virtual destructor. |
| `virtual std::shared_ptr<Image> load(const std::string & path) = 0` | Pure virtual function: must return the RGBA-decoded image of the file at `path` or throw `TextureLoadException` if it fails. |

### `class TextureManager`

Central registry of CPU images indexed by normalized path: requesting the same path returns the same shared `Image`, so each file is decoded only once. Uses an injected `ITextureLoader`, keeps a version counter that changes with every addition, removal or invalidation and does not expose OpenGL; it is not copyable but it is movable.

| Function | Description |
|---|---|
| `explicit TextureManager(std::unique_ptr<ITextureLoader> loader=nullptr)` | Constructs the empty registry taking ownership of `loader`, which may be `nullptr`. |
| `~TextureManager() = default` | Default destructor: releases the references to the cached images and the loader. |
| `TextureManager(const TextureManager &) = delete` | Deleted copy constructor: `TextureManager` cannot be copied. |
| `TextureManager & operator =(const TextureManager &) = delete` | Deleted copy assignment operator: `TextureManager` cannot be copied. |
| `TextureManager(TextureManager &&) = default` | Defaulted move constructor (`noexcept`): transfers the cache, the loader and the version. |
| `TextureManager & operator =(TextureManager &&) = default` | Default move assignment operator (`noexcept`). |
| `std::shared_ptr<const Image> getTexture(const std::string & path)` | Returns the cached image for the normalized path or, if it is not present, loads it with the loader and stores it in the cache. Throws `TextureNotFoundException` if there is no loader and `TextureLoadException` if the loader fails or returns an empty image. |
| `void putTexture(const std::string & path,std::shared_ptr<Image> image)` | Inserts or replaces the image associated with the normalized path and increments the version. Throws `TextureLoadException` if the image is null or empty. |
| `bool containsTexture(const std::string & path) const` | Returns `true` if there is a cached image for the normalized path. |
| `size_t textureCount() const` | Returns the number of cached images. |
| `void removeTexture(const std::string & path)` | Removes the image for the normalized path from the cache, if it exists, and increments the version. |
| `void invalidarTextura(const std::string & path)` | Removes the image from the cache and increments the version so that the next request reads it again from disk and the renderers reload their GPU texture; used after editing and saving an image. |
| `std::uint64_t version() const` | Returns the monotonic counter of cache changes (insertions, removals and invalidations). |
| `void clearUnusedTextures()` | Removes from the cache the images referenced only by the registry itself (`use_count() == 1`) and increments the version if it removed any. |
| `void conservarSolo(const std::unordered_set<std::string> & rutasActivas)` | Removes the images without external users whose normalized path is not in `rutasActivas`, keeping those still in use or in the set; increments the version if it removed any. |
| `void setLoader(std::unique_ptr<ITextureLoader> loader)` | Replaces the loader used to load images that are not cached. |
| `const ITextureLoader * loader() const` | Returns a non-owning pointer to the current loader, or `nullptr` if there is none. |

## [`Assets/Mallas/AssetManager.h`](../../FunshiEngineGL/src/Assets/Mallas/AssetManager.h)

### `class IMeshLoader`

Interface for loading meshes from disk that `AssetManager` receives through injection. `AssimpMeshLoader` implements it with Assimp; tests without a graphics context can use their own implementations.

| Function | Description |
|---|---|
| `virtual ~IMeshLoader() = default` | Default virtual destructor. |
| `virtual std::shared_ptr<Mesh> load(const std::string & path) = 0` | Pure virtual function: must return the mesh loaded from `path` or throw `AssetLoadException` if it fails. |

### `class AssetManager`

Central registry of CPU meshes indexed by normalized path: requesting the same path returns the same shared `Mesh`, so the file is parsed only once. Uses an injected `IMeshLoader`, remembers the paths whose loading failed so as not to repeat the I/O, and allows reloading a mesh without invalidating those that keep the previous one; it is not copyable but it is movable.

| Function | Description |
|---|---|
| `explicit AssetManager(std::unique_ptr<IMeshLoader> loader=nullptr)` | Constructs the empty registry taking ownership of `loader`, which may be `nullptr`. |
| `~AssetManager() = default` | Default destructor: releases the references to the meshes, the failure record and the loader. |
| `AssetManager(const AssetManager &) = delete` | Deleted copy constructor: `AssetManager` cannot be copied. |
| `AssetManager & operator =(const AssetManager &) = delete` | Deleted copy assignment operator: `AssetManager` cannot be copied. |
| `AssetManager(AssetManager &&) = default` | Defaulted move constructor (`noexcept`): transfers the cache, the recorded failures and the loader. |
| `AssetManager & operator =(AssetManager &&) = default` | Default move assignment operator (`noexcept`). |
| `std::shared_ptr<const Mesh> getMesh(const std::string & path)` | Returns the cached mesh for the normalized path or loads it with the loader and stores it. If the path had already failed it rethrows `AssetLoadException` without touching the disk; throws `AssetNotFoundException` without a loader, and records the reason and rethrows if loading fails or the mesh turns out empty. |
| `void putMesh(const std::string & path,std::shared_ptr<Mesh> mesh)` | Inserts or replaces the mesh of the normalized path and clears the failure recorded for that path. Throws `AssetLoadException` if the mesh is null or empty. |
| `bool containsMesh(const std::string & path) const` | Returns `true` if there is a cached mesh for the normalized path. |
| `size_t meshCount() const` | Returns the number of cached meshes. |
| `void removeMesh(const std::string & path)` | Removes the mesh for the normalized path from the cache and forgets its recorded failure, if any. |
| `void clearUnusedMeshes()` | Removes from the cache the meshes referenced only by the registry itself (`use_count() == 1`). |
| `void clearFailedMeshes()` | Forgets all recorded load failures, so those paths are retried on the next `getMesh`. |
| `bool hasFailedMesh(const std::string & path) const` | Returns `true` if the normalized path has a recorded load failure. |
| `size_t failedMeshCount() const` | Returns the number of paths with a recorded load failure. |
| `void reloadMesh(const std::string & path)` | Forgets the path's failure and reloads the mesh with the loader, replacing the cache entry with a new `Mesh`; those holding the previous one keep valid data. If the path was not cached it performs the initial load with `getMesh`; throws `AssetLoadException` if there is no loader. |
| `void setLoader(std::unique_ptr<IMeshLoader> loader)` | Replaces the loader and forgets all recorded failures so that the paths can be retried. |
| `const IMeshLoader * loader() const` | Returns a non-owning pointer to the current loader, or `nullptr` if there is none. |

## [`Assets/Mallas/AssimpMeshLoader.h`](../../FunshiEngineGL/src/Assets/Mallas/AssimpMeshLoader.h)

### `class AssimpMeshLoader`

`IMeshLoader` implementation with Assimp: reads vertices, normals, tangents, UVs, indices, per-material submeshes and, if there are bones, the skeleton with its animations. Without `FUNSHI_USE_ASSIMP` loading always throws `AssetLoadException`.

| Function | Description |
|---|---|
| `std::shared_ptr<Mesh> load(const std::string & path) override` | Imports the file with Assimp (triangulated, smooth normals and tangents; pretransforms the vertices if there are no bones) and builds a `Mesh` with submeshes per material, normalized bone influences, skeleton and clips. Recomputes zero normals and records a diagnostic if more than half of the faces are inverted; throws `AssetLoadException` if the read fails or there is no geometry. |
| `bool puedeLeerFormato(const std::string &)` | Variant compiled when `FUNSHI_USE_ASSIMP` is not defined: always returns `false`, because without Assimp there are no importable 3D formats. |
| `static bool puedeLeerFormato(const std::string & path)` | Returns `true` if Assimp has an importer registered for the file's extension (queries `aiIsExtensionSupported`); returns `false` if the path has no extension. |

## [`Assets/Mallas/AssimpMeshLoader.cpp`](../../FunshiEngineGL/src/Assets/Mallas/AssimpMeshLoader.cpp)

### Free and internal functions

| Function | Description |
|---|---|
| `std::string nombreMaterial(const aiScene * scene,unsigned int indice)` | Returns the name of the material with index `indice` in the Assimp scene, or an empty string if the scene is null, the index is out of range or the material has no name. |
| `glm::mat4 aGlmMat4(const aiMatrix4x4 & m)` | Converts an `aiMatrix4x4` (row-major) into a `glm::mat4` (column-major) by transposing its elements. |
| `void agregarInfluencia(std::array<int,kMaxInfluenciasVertice> & ids,std::array<float,kMaxInfluenciasVertice> & pesos,int boneId,float peso)` | Adds a bone's influence to a vertex: stores it in the first slot with weight 0 or, if there is none, replaces the one with the lowest weight when the new weight is greater. Ignores weights less than or equal to 0. |
| `void construirJerarquiaNodos(const aiNode * nodo,int indicePadre,DatosEsqueleto & esqueleto)` | Recursively walks the Assimp node tree and adds to `esqueleto.nodos` each node with its name, local transformation, parent index and bone index if its name is in `mapaHuesos`. |
| `void cargarAnimaciones(const aiScene * scene,DatosEsqueleto & esqueleto)` | Converts each animation of the scene into a `ClipEsqueletico` with a name (or `Animacion_<n>` if it has none), duration and ticks per second (25 by default), copying per channel the position, rotation and scale keys. |

## [`Assets/Mallas/Mesh.h`](../../FunshiEngineGL/src/Assets/Mallas/Mesh.h)

### `struct SubMalla`

Region of a `Mesh` with its own material: the material name declared in the file and the contiguous index range (`indiceInicio`, `indiceCantidad`) that draws it.

### `struct Mesh`

CPU mesh geometry, independent of OpenGL: vertices, normals, tangents, bitangents, two UV sets, indices, per-material submeshes and optional skinning data (per-vertex bones and `DatosEsqueleto`). It is produced by the loaders or by procedural code, shared by `AssetManager` and uploaded to the GPU by the renderer; it carries a unique `idInstancia` and a geometry revision for editable meshes.

| Function | Description |
|---|---|
| `static std::uint64_t generarIdInstancia()` | Returns a unique, increasing identifier for a new `Mesh` instance, taken from a static atomic counter that starts at 1. |
| `bool isEmpty() const` | Returns `true` if the mesh has no vertices. |
| `bool hasNormals() const` | Returns `true` if there is exactly one normal per vertex, without checking that they are non-zero. |
| `bool hasValidNormals() const` | Returns `true` if there is one normal per vertex and at least one has a magnitude greater than 1e-6. |
| `bool hasTangents() const` | Returns `true` if there is a tangent and a bitangent per vertex. |
| `bool hasUvs() const` | Returns `true` if there is exactly one UV coordinate per vertex. |
| `bool hasSkinning() const` | Returns `true` if the mesh has a skeleton with bones and lists of bone identifiers and weights aligned with the vertices. |
| `bool computeNormals(bool soloFaltantes=false)` | Computes per-vertex normals by accumulating the cross product of each triangle (area-weighted) and normalizing; vertices without faces are left with a null normal. With `soloFaltantes` it only fills in null normals. Returns `false` if there are no triangulated indices. |
| `bool computeTangents()` | Computes per-vertex tangents and bitangents from the positions and UVs of each triangle, skipping faces with degenerate UV area, and normalizes them. Returns `false` if UVs, normals or triangulated indices are missing. |
| `bool computeBounds(vec3 & outMin,vec3 & outMax) const` | Computes the axis-aligned bounding box (AABB) in local space and writes it to `outMin` and `outMax`. Returns `false` if the mesh has no vertices. |
| `float proporcionCarasInvertidas() const` | Returns the proportion (0..1) of triangles whose front face, according to counterclockwise order, points opposite to the sum of their normals; ignores degenerate triangles or those with zero normals and returns 0 if there is no measurable one. |
| `const SubMalla * regionDeIndice(unsigned int indice) const` | Returns the submesh whose range contains `indice`, or `nullptr` if none contains it (including the case of a mesh without submeshes). |

## [`Assets/Mallas/Primitivas2D.h`](../../FunshiEngineGL/src/Assets/Mallas/Primitivas2D.h)

### Free and internal functions

| Function | Description |
|---|---|
| `inline Mesh quad()` | Returns a `Mesh` named `quad2D`: a 1x1 square centered at the origin on the XY plane (Z = 0), with UVs from (0,0) to (1,1) and two triangles; it is the base mesh of the sprite renderer. |

## [`Assets/Mallas/Primitivas3D.h`](../../FunshiEngineGL/src/Assets/Mallas/Primitivas3D.h)

### Free and internal functions

| Function | Description |
|---|---|
| `inline Mesh esferaUV(int filas=16,int columnas=24,float radio=1.0f)` | Generates a UV sphere of `radio` with `filas` rings and `columnas` segments: pole vertices and rings with outward normals, UVs in [0,1] and triangulated indices. Returns an empty mesh if `filas` < 2, `columnas` < 3 or `radio` <= 0. |

## [`Assets/Tiles/Tileset.h`](../../FunshiEngineGL/src/Assets/Tiles/Tileset.h)

### `enum TipoColisionTile`

Collision shape of a tile type: `Ninguna`, `CajaCompleta`, `Rectangulo` or `Poligono`, with coordinates normalized to [0,1] and the origin at the top left.

### `struct PuntoColisionTile`

Vertex of a tile collision polygon, in normalized [0,1] coordinates within the tile.

### `struct ColisionTile`

Collision shape of a tile: the type, the rectangle bounds (`minX`, `minY`, `maxX`, `maxY`) and the polygon vertices, with coordinates normalized to the tile.

| Function | Description |
|---|---|
| `bool tieneColision() const` | Returns `true` if the shape collides: `false` for `Ninguna`, a rectangle with width and height greater than 1e-4, a polygon with at least 3 vertices and always `true` for `CajaCompleta`. |

### `struct Tileset`

Metadata of a tileset for the `Tilemap` component: path of the atlas image, image and tile dimensions, margin, spacing, rows, columns, tile count and per-tile collision. It is loaded and saved in a subset of Tiled's JSON and does not depend on OpenGL; tile identifiers are 1-based (0 is an empty cell).

| Function | Description |
|---|---|
| `bool esValido() const` | Returns `true` if the image and tile dimensions and the row and column counts are positive. |
| `bool esSolido(std::uint32_t id) const` | Returns `true` if tile `id` (1-based) has a valid collision shape or is marked as solid; id 0 is never solid. |
| `ColisionTile colisionDe(std::uint32_t id) const` | Returns the collision shape of tile `id` (1-based): the explicitly defined one, a full box if it is only marked as solid, or a `Ninguna` collision otherwise or if `id` is 0. |
| `void fijarColision(std::uint32_t id,const ColisionTile & col)` | Assigns the collision shape of tile `id` (1-based), resizes the internal vectors to `tileCount` if needed and updates its solid flag. Ignores id 0 and out-of-range ids. |
| `void uvDeTile(std::uint32_t id,float out[4]) const` | Writes into `out` the UV region `[u0, v0, u1, v1]` of tile `id` (1-based) according to margin and spacing, with V inverted for the texture flipped on load and an inner margin of half a texel. Leaves (0, 0, 1, 1) if the tileset is not valid or the id is out of range. |
| `std::string rutaImagenAbsoluta(const std::string & rutaTilesetAbs) const` | Returns the absolute path of the image by combining the folder of `rutaTilesetAbs` with the relative path `rutaImagen`, or an empty string if there is no image. |

### Free and internal functions

| Function | Description |
|---|---|
| `bool cargarTilesetDesdeJson(const std::string & rutaAbsoluta,Tileset & out,std::string & error)` | Reads the JSON at `rutaAbsoluta`, validates the image and dimensions, computes the columns, rows and tile count, and loads the collision of each tile (`collision` object or `solid` property) into `out`. Returns `false` with the reason in `error` if the file does not open, is not valid JSON (logged as a diagnostic) or fields are missing. |
| `bool guardarTilesetAJson(const std::string & rutaAbsoluta,const Tileset & tileset,std::string & error)` | Writes the tileset to `rutaAbsoluta` as indented JSON, preserving the file's existing fields, updating dimensions and replacing `tiles` with the entries that have collision (property `solid` and object `collision`). Returns `false` with the reason in `error` if the path or the tileset is not valid or it cannot be written. |

## [`Assets/Tiles/Tileset.cpp`](../../FunshiEngineGL/src/Assets/Tiles/Tileset.cpp)

### Free and internal functions

| Function | Description |
|---|---|
| `int leerEntero(const nlohmann::json & objeto,const char * campo,int porDefecto)` | Returns the integer value of the field `campo` of the JSON object, or `porDefecto` if the field does not exist or is not an integer. |
| `float acotarUnitario(float v)` | Clamps the value to the interval [0, 1]. |
| `ColisionTile leerColisionJson(const nlohmann::json & colObj)` | Converts a tile's `collision` JSON object into a `ColisionTile`: `full` gives a full box, `rect` a rectangle with coordinates clamped to [0,1] and `polygon` a polygon of up to 8 points (valid with 3 or more). Any other content gives `Ninguna` collision. |

## [`Assets/Tiles/TilesetDesdeImagen.h`](../../FunshiEngineGL/src/Assets/Tiles/TilesetDesdeImagen.h)

### Free and internal functions

| Function | Description |
|---|---|
| `std::string rutaTilesetDeImagen(const std::string & rutaImagen)` | Returns the path of the tileset associated with an image: the same path with the extension replaced by `.tileset.json`. |
| `bool escribirTilesetDesdeImagen(const std::string & rutaImagen,int anchoImagen,int altoImagen,int anchoTile,int altoTile,std::string & rutaTileset,std::string & error)` | Writes next to the image a tileset JSON with a regular grid of tiles of the given size (no margin or spacing) and returns its path in `rutaTileset`. Returns `false` with the reason in `error` if the tile is invalid or larger than the image, or if the file cannot be written. |

## [`Assets/Tipos/TiposArchivo.h`](../../FunshiEngineGL/src/Assets/Tipos/TiposArchivo.h)

### `enum TipoArchivo`

Classification of a project file used to decide which object or component to create when it is dropped into the scene or the inspector: `Desconocido`, `Prefab`, `Modelo3D`, `Imagen`, `Audio`, `Tileset`, `PerfilParticulas`, `ClipAnimacion`, `GrafoAnimacion`, `InterfazHtml`, C++/Java/Rust/Kotlin scripts and `Proyecto`.

### Free and internal functions

| Function | Description |
|---|---|
| `std::string extension(const std::string & ruta)` | Returns the file's extension in lowercase and including the dot (for example `.png`), or an empty string if it has none. |
| `TipoArchivo clasificar(const std::string & ruta)` | Classifies the file by its extension into a `TipoArchivo`; for `.json` reads up to 4 MiB of the file and decides by its content with `clasificarJson`, returning `Desconocido` if it does not open or exceeds that size. |
| `TipoArchivo clasificarJson(const std::string & texto)` | Classifies a JSON text by its keys: `Tileset` if it has `tilewidth`, `tileheight` and `image`; `PerfilParticulas` if it has `vida` and `velocidad`; `GrafoAnimacion` with `estados` and `transiciones` lists; `ClipAnimacion` with the `keyframes` list; otherwise, or if it does not parse, `Desconocido`. |
| `const char * nombre(TipoArchivo tipo)` | Returns the readable name of the type for tooltips and messages (for example "Modelo 3D" or "Perfil de particulas"), or "Desconocido". |

## [`Assets/Tipos/TiposArchivo.cpp`](../../FunshiEngineGL/src/Assets/Tipos/TiposArchivo.cpp)

### Free and internal functions

| Function | Description |
|---|---|
| `bool esUna(const std::string & ext,std::initializer_list<const char * > lista)` | Returns `true` if `ext` equals any of the extensions in `lista`. |
