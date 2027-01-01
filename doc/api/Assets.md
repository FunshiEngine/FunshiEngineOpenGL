# Referencia de API — Assets

**Español** · [English](Assets.en.md) · [Português](Assets.pt.md) · [Русский](Assets.ru.md) · [Deutsch](Assets.de.md) · [日本語](Assets.ja.md)

Carga, cachea y describe los recursos del proyecto en CPU, sin depender de OpenGL: mallas (`Mesh`, `AssetManager`, `AssimpMeshLoader`), imágenes (`Image`, `TextureManager`, `StbImageLoader`), tilesets, primitivas geométricas y el lienzo editable de sprites. Incluye utilidades de rutas (`AssetPath`), la clasificación de archivos por tipo (`TiposArchivo`) y las excepciones que se lanzan cuando un recurso falta o no se puede cargar.

Cada archivo de `FunshiEngineGL/src/` aparece con sus clases, structs, uniones y enums; debajo de cada tipo, una tabla con todas sus funciones miembro. Las funciones que no pertenecen a un tipo (libres, de un namespace o internas del archivo) se listan al final de cada archivo.

## [`Assets/AssetException.h`](../../FunshiEngineGL/src/Assets/AssetException.h)

### `class AssetNotFoundException`

Excepción derivada de `RuntimeException` que se lanza cuando se pide un asset que no existe o que no puede localizarse (por ejemplo, `AssetManager::getMesh` sin loader registrado).

| Función | Descripción |
|---|---|
| `explicit AssetNotFoundException(const std::string & assetPath)` | Construye la excepción con el mensaje "Asset no encontrado: " seguido de `assetPath` y el nombre de tipo `AssetNotFoundException`. |

### `class AssetLoadException`

Excepción derivada de `RuntimeException` que indica que un asset se localizó pero su carga falló (archivo corrupto, formato no soportado o geometría vacía).

| Función | Descripción |
|---|---|
| `explicit AssetLoadException(const std::string & assetPath,const std::string & detail="")` | Construye la excepción con el mensaje "No se pudo cargar el asset '<ruta>'", al que agrega ": " y `detail` cuando este no está vacío. |

## [`Assets/AssetPath.h`](../../FunshiEngineGL/src/Assets/AssetPath.h)

### Funciones libres e internas

| Función | Descripción |
|---|---|
| `inline std::string normalize(std::string path)` | Normaliza una ruta: convierte `\` en `/`, colapsa barras repetidas y quita la barra final, conservando el prefijo UNC `//` y la raíz de unidad `C:/`. Las rutas con prefijo `\\?\` o `\\.\` se devuelven sin cambios. |
| `inline std::string lowercase(std::string s)` | Devuelve una copia de la cadena con todos sus caracteres convertidos a minúsculas con `std::tolower`. |
| `inline std::string extension(const std::string & path)` | Devuelve la extensión de la ruta normalizada, sin el punto y en minúsculas (por ejemplo `obj`), o una cadena vacía si el último componente no tiene punto. |
| `inline bool hasExtension(const std::string & path,const std::string & ext)` | Devuelve `true` si la extensión de `path` coincide con `ext` sin distinguir mayúsculas de minúsculas. |
| `inline std::string join(const std::string & base,const std::string & rel)` | Une una ruta base con una relativa insertando `/` y normaliza el resultado; si alguna de las dos está vacía devuelve la otra normalizada. |
| `inline bool isAbsolute(const std::string & path)` | Devuelve `true` si la ruta normalizada es absoluta según `std::filesystem::path::is_absolute`. |
| `inline std::string basename(const std::string & path)` | Devuelve el nombre del último componente de la ruta sin su extensión (por ejemplo, `models/cubo.obj` da `cubo`). |

## [`Assets/Imagenes/Image.h`](../../FunshiEngineGL/src/Assets/Imagenes/Image.h)

### `struct Image`

Imagen decodificada en CPU, independiente de OpenGL, con ancho, alto, canales (siempre 4, RGBA8) y el vector de píxeles. La generan los `ITextureLoader`, la comparte `TextureManager` entre materiales y el renderer la sube a GPU como `TextureGL`; cada instancia tiene un `idInstancia` único.

| Función | Descripción |
|---|---|
| `static std::uint64_t generarIdInstancia()` | Devuelve un identificador único y creciente para una nueva instancia de `Image`, tomado de un contador atómico estático que empieza en 1. |
| `bool isEmpty() const` | Devuelve `true` si la imagen no tiene píxeles. |

## [`Assets/Imagenes/LienzoSprite.h`](../../FunshiEngineGL/src/Assets/Imagenes/LienzoSprite.h)

### `struct ColorPixel`

Color RGBA de 8 bits por canal usado por `LienzoSprite`; por defecto es blanco opaco (255, 255, 255, 255).

| Función | Descripción |
|---|---|
| `bool operator ==(const ColorPixel & o) const` | Devuelve `true` si los cuatro canales (r, g, b, a) son iguales a los de `o`. |
| `bool operator !=(const ColorPixel & o) const` | Devuelve `true` si algún canal difiere de `o`; es la negación de `operator==`. |

### `class LienzoSprite`

Lienzo de píxeles RGBA en CPU para el editor de sprites, de hasta 2048 px por lado. Ofrece herramientas de pincel, línea, rectángulo, elipse, cubeta, volteo, rotación y redimensionado, un historial de deshacer/rehacer de hasta 50 pasos, carga de imágenes con stb_image y guardado PNG con miniz; lleva un contador de versión y una marca de modificado.

| Función | Descripción |
|---|---|
| `LienzoSprite() = default` | Constructor por defecto: deja un lienzo vacío (0x0, sin píxeles ni historial), que `valido()` reporta como no válido. |
| `bool crearNuevo(int ancho,int alto,ColorPixel relleno={0, 0, 0, 0})` | Crea un lienzo de `ancho` x `alto` relleno con `relleno` (transparente por defecto), vacía el historial, incrementa la versión y lo marca como modificado. Devuelve `false` sin cambios si alguna dimensión es menor que 1 o mayor que 2048. |
| `bool cargarDesdeArchivo(const std::string & rutaAbsoluta,std::string & error)` | Decodifica la imagen de `rutaAbsoluta` a RGBA con stb_image, reemplaza el contenido del lienzo, vacía el historial y lo deja como no modificado. Devuelve `false` y describe el motivo en `error` si no se puede decodificar o supera 2048 px por lado. |
| `bool guardarPng(const std::string & rutaAbsoluta,std::string & error) const` | Codifica el lienzo como PNG en memoria con miniz, crea las carpetas de destino que falten y escribe el archivo en `rutaAbsoluta`. Devuelve `false` con el motivo en `error` si el lienzo está vacío o falla la codificación, la creación de carpetas o la escritura. |
| `int ancho() const` | Devuelve el ancho del lienzo en píxeles. |
| `int alto() const` | Devuelve el alto del lienzo en píxeles. |
| `bool valido() const` | Devuelve `true` si el lienzo tiene ancho y alto positivos y un búfer de píxeles no vacío. |
| `const std::vector<std::uint8_t> & pixeles() const` | Devuelve una referencia constante al búfer de píxeles RGBA, fila por fila desde la superior. |
| `std::uint64_t version() const` | Devuelve el contador de versión, que se incrementa con cada modificación del contenido; sirve para detectar cuándo volver a subir la textura. |
| `bool modificado() const` | Devuelve `true` si el lienzo tiene cambios posteriores al último guardado o carga. |
| `void marcarGuardado()` | Limpia la marca de modificado, indicando que el contenido actual ya está guardado. |
| `ColorPixel obtenerPixel(int x,int y) const` | Devuelve el color del píxel (`x`, `y`), o transparente (0, 0, 0, 0) si el lienzo no es válido o la coordenada está fuera de rango. |
| `void pintarPixel(int x,int y,ColorPixel color)` | Pinta un único píxel con `color` si está dentro del lienzo y su color actual es distinto; en ese caso incrementa la versión y marca el lienzo como modificado. |
| `void pintarPincel(int cx,int cy,int radioPx,ColorPixel color,bool simetriaH=false,bool simetriaV=false)` | Pinta un bloque cuadrado de lado `radioPx` (acotado entre 1 y 32) centrado en (`cx`, `cy`) y lo replica en espejo horizontal, vertical o ambos según `simetriaH` y `simetriaV`. Incrementa la versión y marca el lienzo como modificado. |
| `void dibujarLinea(int x0,int y0,int x1,int y1,int radioPx,ColorPixel color,bool simetriaH=false,bool simetriaV=false)` | Recorre la línea entre (`x0`, `y0`) y (`x1`, `y1`) con el algoritmo de Bresenham y aplica `pintarPincel` en cada punto con el tamaño y las simetrías indicadas. |
| `void dibujarRectangulo(int x0,int y0,int x1,int y1,bool relleno,int grosor,ColorPixel color)` | Dibuja el rectángulo delimitado por las dos esquinas, recortado al lienzo, relleno o solo con un borde de `grosor` píxeles (mínimo 1). Incrementa la versión y marca el lienzo como modificado. |
| `void dibujarElipse(int x0,int y0,int x1,int y1,bool relleno,ColorPixel color)` | Dibuja la elipse inscrita en el rectángulo de las dos esquinas, rellena o como contorno de aproximadamente un píxel, evaluando la ecuación normalizada de la elipse en cada píxel. Incrementa la versión y marca el lienzo como modificado. |
| `int rellenarCubeta(int x,int y,ColorPixel nuevoColor)` | Rellena por inundación (BFS con vecindad de 4) la región contigua del color del píxel (`x`, `y`) con `nuevoColor`. Devuelve la cantidad de píxeles pintados, o 0 si la coordenada es inválida o el color ya coincide. |
| `void voltearHorizontal()` | Guarda un snapshot en el historial y refleja el lienzo de izquierda a derecha; incrementa la versión y lo marca como modificado. |
| `void voltearVertical()` | Guarda un snapshot en el historial y refleja el lienzo de arriba abajo; incrementa la versión y lo marca como modificado. |
| `void rotar90Horario()` | Guarda un snapshot y rota el lienzo 90° en sentido horario, intercambiando ancho y alto; incrementa la versión y lo marca como modificado. |
| `void limpiarRectangulo(int x0,int y0,int x1,int y1)` | Guarda un snapshot y pinta de transparente (0, 0, 0, 0) el rectángulo relleno delimitado por las dos esquinas. |
| `bool redimensionar(int nuevoAncho,int nuevoAlto,bool reescalarVecino=false)` | Cambia el tamaño del lienzo guardando antes un snapshot: recorta o amplía con transparente desde la esquina superior izquierda, o reescala por vecino más cercano si `reescalarVecino` es `true`. Devuelve `false` si el lienzo no es válido o el tamaño está fuera de 1..2048, y `true` sin cambios si el tamaño es el mismo. |
| `void guardarSnapshot()` | Apila el estado actual (dimensiones y píxeles) en la pila de deshacer, descarta el más antiguo si se superan 50 entradas y vacía la pila de rehacer. No hace nada si el lienzo no es válido. |
| `bool puedeDeshacer() const` | Devuelve `true` si hay al menos un snapshot en la pila de deshacer. |
| `bool puedeRehacer() const` | Devuelve `true` si hay al menos un snapshot en la pila de rehacer. |
| `bool deshacer()` | Mueve el estado actual a la pila de rehacer y restaura el último snapshot de deshacer; incrementa la versión y marca el lienzo como modificado. Devuelve `false` si no hay nada que deshacer. |
| `bool rehacer()` | Mueve el estado actual a la pila de deshacer y restaura el último snapshot de rehacer; incrementa la versión y marca el lienzo como modificado. Devuelve `false` si no hay nada que rehacer. |
| `void escribirCrudo(int x,int y,ColorPixel c)` | Escribe el color en el píxel (`x`, `y`) sin tocar la versión ni la marca de modificado; ignora coordenadas fuera del lienzo. |

### `struct LienzoSprite::Snapshot`

Estado guardado del lienzo para el historial de deshacer/rehacer: ancho, alto y copia completa de los píxeles RGBA.

## [`Assets/Imagenes/StbImageLoader.h`](../../FunshiEngineGL/src/Assets/Imagenes/StbImageLoader.h)

### `class StbImageLoader`

Implementación de `ITextureLoader` basada en stb_image: decodifica imágenes a RGBA de 4 canales y las voltea verticalmente para que la primera fila quede abajo, como espera OpenGL.

| Función | Descripción |
|---|---|
| `static void voltearVertical(Image & imagen)` | Invierte el orden de las filas de la imagen sobre una copia de sus píxeles, sin usar la opción global de stb_image. No hace nada si las dimensiones no son positivas o el búfer es más chico que ancho x alto x 4. |
| `std::shared_ptr<Image> load(const std::string & path) override` | Decodifica el archivo de `path` a RGBA con `stbi_load`, lo copia en una nueva `Image` volteada verticalmente y la devuelve. Lanza `TextureLoadException` con el motivo de stb_image si el archivo no existe o no se puede decodificar. |
| `static bool dimensiones(const std::string & path,int & ancho,int & alto)` | Lee solo la cabecera del archivo con `stbi_info` y escribe su ancho y alto en píxeles. Devuelve `false`, sin modificar las salidas, si el archivo no existe o su formato no se puede sondear; no lanza excepciones. |

## [`Assets/Imagenes/TextureException.h`](../../FunshiEngineGL/src/Assets/Imagenes/TextureException.h)

### `class TextureNotFoundException`

Excepción derivada de `RuntimeException` que lanza `TextureManager` cuando se pide una textura que no está en caché y no hay loader para cargarla.

| Función | Descripción |
|---|---|
| `explicit TextureNotFoundException(const std::string & texturePath)` | Construye la excepción con el mensaje "Textura no encontrada: " seguido de `texturePath` y el nombre de tipo `TextureNotFoundException`. |

### `class TextureLoadException`

Excepción derivada de `RuntimeException` que indica que una imagen se localizó pero no pudo decodificarse o resultó vacía.

| Función | Descripción |
|---|---|
| `TextureLoadException(const std::string & texturePath,const std::string & detail="")` | Construye la excepción con el mensaje "No se pudo cargar la textura '<ruta>'", al que agrega ": " y `detail` cuando no está vacío. |

## [`Assets/Imagenes/TextureManager.h`](../../FunshiEngineGL/src/Assets/Imagenes/TextureManager.h)

### `class ITextureLoader`

Interfaz de carga de imágenes desde disco que `TextureManager` recibe por inyección. `StbImageLoader` la implementa con stb_image; las pruebas sin contexto gráfico pueden usar implementaciones propias.

| Función | Descripción |
|---|---|
| `virtual ~ITextureLoader() = default` | Destructor virtual por defecto. |
| `virtual std::shared_ptr<Image> load(const std::string & path) = 0` | Función virtual pura: debe devolver la imagen decodificada en RGBA del archivo de `path` o lanzar `TextureLoadException` si falla. |

### `class TextureManager`

Registro central de imágenes en CPU indexado por ruta normalizada: pedir la misma ruta devuelve la misma `Image` compartida, de modo que cada archivo se decodifica una sola vez. Usa un `ITextureLoader` inyectado, mantiene un contador de versión que cambia con cada alta, baja o invalidación y no expone OpenGL; no es copiable pero sí movible.

| Función | Descripción |
|---|---|
| `explicit TextureManager(std::unique_ptr<ITextureLoader> loader=nullptr)` | Construye el registro vacío tomando posesión de `loader`, que puede ser `nullptr`. |
| `~TextureManager() = default` | Destructor por defecto: libera las referencias a las imágenes cacheadas y el loader. |
| `TextureManager(const TextureManager &) = delete` | Constructor de copia eliminado: `TextureManager` no se puede copiar. |
| `TextureManager & operator =(const TextureManager &) = delete` | Operador de asignación por copia eliminado: `TextureManager` no se puede copiar. |
| `TextureManager(TextureManager &&) = default` | Constructor de movimiento por defecto (`noexcept`): transfiere la caché, el loader y la versión. |
| `TextureManager & operator =(TextureManager &&) = default` | Operador de asignación por movimiento por defecto (`noexcept`). |
| `std::shared_ptr<const Image> getTexture(const std::string & path)` | Devuelve la imagen cacheada para la ruta normalizada o, si no está, la carga con el loader y la guarda en caché. Lanza `TextureNotFoundException` si no hay loader y `TextureLoadException` si el loader falla o devuelve una imagen vacía. |
| `void putTexture(const std::string & path,std::shared_ptr<Image> image)` | Inserta o reemplaza la imagen asociada a la ruta normalizada e incrementa la versión. Lanza `TextureLoadException` si la imagen es nula o vacía. |
| `bool containsTexture(const std::string & path) const` | Devuelve `true` si hay una imagen cacheada para la ruta normalizada. |
| `size_t textureCount() const` | Devuelve la cantidad de imágenes en caché. |
| `void removeTexture(const std::string & path)` | Quita de la caché la imagen de la ruta normalizada, si existe, e incrementa la versión. |
| `void invalidarTextura(const std::string & path)` | Quita la imagen de la caché e incrementa la versión para que la próxima petición la vuelva a leer de disco y los renderers recarguen su textura GPU; se usa tras editar y guardar una imagen. |
| `std::uint64_t version() const` | Devuelve el contador monótono de cambios de la caché (inserciones, eliminaciones e invalidaciones). |
| `void clearUnusedTextures()` | Elimina de la caché las imágenes que solo referencia el propio registro (`use_count() == 1`) e incrementa la versión si borró alguna. |
| `void conservarSolo(const std::unordered_set<std::string> & rutasActivas)` | Elimina las imágenes sin usuarios externos cuya ruta normalizada no figura en `rutasActivas`, conservando las que siguen en uso o están en el conjunto; incrementa la versión si borró alguna. |
| `void setLoader(std::unique_ptr<ITextureLoader> loader)` | Reemplaza el loader usado para cargar imágenes que no están en caché. |
| `const ITextureLoader * loader() const` | Devuelve un puntero no propietario al loader actual, o `nullptr` si no hay ninguno. |

## [`Assets/Mallas/AssetManager.h`](../../FunshiEngineGL/src/Assets/Mallas/AssetManager.h)

### `class IMeshLoader`

Interfaz de carga de mallas desde disco que `AssetManager` recibe por inyección. `AssimpMeshLoader` la implementa con Assimp; las pruebas sin contexto gráfico pueden usar implementaciones propias.

| Función | Descripción |
|---|---|
| `virtual ~IMeshLoader() = default` | Destructor virtual por defecto. |
| `virtual std::shared_ptr<Mesh> load(const std::string & path) = 0` | Función virtual pura: debe devolver la malla cargada desde `path` o lanzar `AssetLoadException` si falla. |

### `class AssetManager`

Registro central de mallas en CPU indexado por ruta normalizada: pedir la misma ruta devuelve el mismo `Mesh` compartido, así el archivo se parsea una sola vez. Usa un `IMeshLoader` inyectado, recuerda las rutas cuya carga falló para no repetir la E/S y permite recargar una malla sin invalidar a quienes conservan la anterior; no es copiable pero sí movible.

| Función | Descripción |
|---|---|
| `explicit AssetManager(std::unique_ptr<IMeshLoader> loader=nullptr)` | Construye el registro vacío tomando posesión de `loader`, que puede ser `nullptr`. |
| `~AssetManager() = default` | Destructor por defecto: libera las referencias a las mallas, el registro de fallos y el loader. |
| `AssetManager(const AssetManager &) = delete` | Constructor de copia eliminado: `AssetManager` no se puede copiar. |
| `AssetManager & operator =(const AssetManager &) = delete` | Operador de asignación por copia eliminado: `AssetManager` no se puede copiar. |
| `AssetManager(AssetManager &&) = default` | Constructor de movimiento por defecto (`noexcept`): transfiere la caché, los fallos registrados y el loader. |
| `AssetManager & operator =(AssetManager &&) = default` | Operador de asignación por movimiento por defecto (`noexcept`). |
| `std::shared_ptr<const Mesh> getMesh(const std::string & path)` | Devuelve la malla cacheada para la ruta normalizada o la carga con el loader y la guarda. Si la ruta ya había fallado relanza `AssetLoadException` sin tocar el disco; lanza `AssetNotFoundException` sin loader, y registra el motivo y relanza si la carga falla o la malla resulta vacía. |
| `void putMesh(const std::string & path,std::shared_ptr<Mesh> mesh)` | Inserta o reemplaza la malla de la ruta normalizada y borra el fallo registrado para esa ruta. Lanza `AssetLoadException` si la malla es nula o vacía. |
| `bool containsMesh(const std::string & path) const` | Devuelve `true` si hay una malla cacheada para la ruta normalizada. |
| `size_t meshCount() const` | Devuelve la cantidad de mallas en caché. |
| `void removeMesh(const std::string & path)` | Quita de la caché la malla de la ruta normalizada y olvida su fallo registrado, si lo había. |
| `void clearUnusedMeshes()` | Elimina de la caché las mallas que solo referencia el propio registro (`use_count() == 1`). |
| `void clearFailedMeshes()` | Olvida todos los fallos de carga registrados, de modo que esas rutas vuelven a intentarse en el próximo `getMesh`. |
| `bool hasFailedMesh(const std::string & path) const` | Devuelve `true` si la ruta normalizada tiene un fallo de carga registrado. |
| `size_t failedMeshCount() const` | Devuelve la cantidad de rutas con fallo de carga registrado. |
| `void reloadMesh(const std::string & path)` | Olvida el fallo de la ruta y vuelve a cargar la malla con el loader, reemplazando la entrada de caché por un `Mesh` nuevo; quienes conservan el anterior siguen con datos válidos. Si la ruta no estaba en caché hace la carga inicial con `getMesh`; lanza `AssetLoadException` si no hay loader. |
| `void setLoader(std::unique_ptr<IMeshLoader> loader)` | Reemplaza el loader y olvida todos los fallos registrados para que las rutas puedan reintentarse. |
| `const IMeshLoader * loader() const` | Devuelve un puntero no propietario al loader actual, o `nullptr` si no hay ninguno. |

## [`Assets/Mallas/AssimpMeshLoader.h`](../../FunshiEngineGL/src/Assets/Mallas/AssimpMeshLoader.h)

### `class AssimpMeshLoader`

Implementación de `IMeshLoader` con Assimp: lee vértices, normales, tangentes, UVs, índices, sub-mallas por material y, si hay huesos, el esqueleto con sus animaciones. Sin `FUNSHI_USE_ASSIMP` la carga siempre lanza `AssetLoadException`.

| Función | Descripción |
|---|---|
| `std::shared_ptr<Mesh> load(const std::string & path) override` | Importa el archivo con Assimp (triangulado, normales suaves y tangentes; pretransforma los vértices si no hay huesos) y construye un `Mesh` con sub-mallas por material, influencias de huesos normalizadas, esqueleto y clips. Recalcula normales nulas y registra un diagnóstico si más de la mitad de las caras están invertidas; lanza `AssetLoadException` si falla la lectura o no hay geometría. |
| `bool puedeLeerFormato(const std::string &)` | Variante compilada cuando `FUNSHI_USE_ASSIMP` no está definido: devuelve siempre `false`, porque sin Assimp no hay formatos 3D importables. |
| `static bool puedeLeerFormato(const std::string & path)` | Devuelve `true` si Assimp tiene un importador registrado para la extensión del archivo (consulta `aiIsExtensionSupported`); devuelve `false` si la ruta no tiene extensión. |

## [`Assets/Mallas/AssimpMeshLoader.cpp`](../../FunshiEngineGL/src/Assets/Mallas/AssimpMeshLoader.cpp)

### Funciones libres e internas

| Función | Descripción |
|---|---|
| `std::string nombreMaterial(const aiScene * scene,unsigned int indice)` | Devuelve el nombre del material de índice `indice` en la escena de Assimp, o una cadena vacía si la escena es nula, el índice está fuera de rango o el material no tiene nombre. |
| `glm::mat4 aGlmMat4(const aiMatrix4x4 & m)` | Convierte una `aiMatrix4x4` (por filas) en una `glm::mat4` (por columnas) transponiendo sus elementos. |
| `void agregarInfluencia(std::array<int,kMaxInfluenciasVertice> & ids,std::array<float,kMaxInfluenciasVertice> & pesos,int boneId,float peso)` | Agrega la influencia de un hueso a un vértice: la guarda en el primer hueco con peso 0 o, si no hay, reemplaza la de menor peso cuando el nuevo peso es mayor. Ignora pesos menores o iguales a 0. |
| `void construirJerarquiaNodos(const aiNode * nodo,int indicePadre,DatosEsqueleto & esqueleto)` | Recorre recursivamente el árbol de nodos de Assimp y agrega a `esqueleto.nodos` cada nodo con su nombre, transformación local, índice del padre e índice de hueso si su nombre figura en `mapaHuesos`. |
| `void cargarAnimaciones(const aiScene * scene,DatosEsqueleto & esqueleto)` | Convierte cada animación de la escena en un `ClipEsqueletico` con nombre (o `Animacion_<n>` si no tiene), duración y ticks por segundo (25 por defecto), copiando por canal las claves de posición, rotación y escala. |

## [`Assets/Mallas/Mesh.h`](../../FunshiEngineGL/src/Assets/Mallas/Mesh.h)

### `struct SubMalla`

Región de una `Mesh` con material propio: el nombre del material declarado en el archivo y el rango contiguo de índices (`indiceInicio`, `indiceCantidad`) que la dibuja.

### `struct Mesh`

Geometría de una malla en CPU, independiente de OpenGL: vértices, normales, tangentes, bitangentes, dos juegos de UV, índices, sub-mallas por material y datos opcionales de skinning (huesos por vértice y `DatosEsqueleto`). La generan los loaders o el código procedural, la comparte `AssetManager` y el renderer la sube a GPU; lleva un `idInstancia` único y una revisión de geometría para mallas editables.

| Función | Descripción |
|---|---|
| `static std::uint64_t generarIdInstancia()` | Devuelve un identificador único y creciente para una nueva instancia de `Mesh`, tomado de un contador atómico estático que empieza en 1. |
| `bool isEmpty() const` | Devuelve `true` si la malla no tiene vértices. |
| `bool hasNormals() const` | Devuelve `true` si hay exactamente una normal por vértice, sin comprobar que sean no nulas. |
| `bool hasValidNormals() const` | Devuelve `true` si hay una normal por vértice y al menos una tiene magnitud mayor que 1e-6. |
| `bool hasTangents() const` | Devuelve `true` si hay una tangente y una bitangente por vértice. |
| `bool hasUvs() const` | Devuelve `true` si hay exactamente una coordenada UV por vértice. |
| `bool hasSkinning() const` | Devuelve `true` si la malla tiene un esqueleto con huesos y listas de identificadores y pesos de hueso alineadas con los vértices. |
| `bool computeNormals(bool soloFaltantes=false)` | Calcula normales por vértice acumulando el producto cruz de cada triángulo (ponderado por área) y normalizando; los vértices sin caras quedan con normal nula. Con `soloFaltantes` solo rellena las normales nulas. Devuelve `false` si no hay índices triangulados. |
| `bool computeTangents()` | Calcula tangentes y bitangentes por vértice a partir de posiciones y UVs de cada triángulo, omitiendo caras con área UV degenerada, y las normaliza. Devuelve `false` si faltan UVs, normales o índices triangulados. |
| `bool computeBounds(vec3 & outMin,vec3 & outMax) const` | Calcula la caja alineada a los ejes (AABB) en espacio local y la escribe en `outMin` y `outMax`. Devuelve `false` si la malla no tiene vértices. |
| `float proporcionCarasInvertidas() const` | Devuelve la proporción (0..1) de triángulos cuyo frente, según el orden antihorario, apunta en sentido contrario a la suma de sus normales; ignora triángulos degenerados o con normales nulas y devuelve 0 si no hay ninguno medible. |
| `const SubMalla * regionDeIndice(unsigned int indice) const` | Devuelve la sub-malla cuyo rango contiene `indice`, o `nullptr` si ninguna lo contiene (incluido el caso de una malla sin sub-mallas). |

## [`Assets/Mallas/Primitivas2D.h`](../../FunshiEngineGL/src/Assets/Mallas/Primitivas2D.h)

### Funciones libres e internas

| Función | Descripción |
|---|---|
| `inline Mesh quad()` | Devuelve un `Mesh` llamado `quad2D`: un cuadrado de 1x1 centrado en el origen en el plano XY (Z = 0), con UVs de (0,0) a (1,1) y dos triángulos; es la malla base del renderer de sprites. |

## [`Assets/Mallas/Primitivas3D.h`](../../FunshiEngineGL/src/Assets/Mallas/Primitivas3D.h)

### Funciones libres e internas

| Función | Descripción |
|---|---|
| `inline Mesh esferaUV(int filas=16,int columnas=24,float radio=1.0f)` | Genera una esfera UV de `radio` con `filas` anillos y `columnas` segmentos: vértices de polo y anillos con normales hacia afuera, UVs en [0,1] e índices triangulados. Devuelve una malla vacía si `filas` < 2, `columnas` < 3 o `radio` <= 0. |

## [`Assets/Tiles/Tileset.h`](../../FunshiEngineGL/src/Assets/Tiles/Tileset.h)

### `enum TipoColisionTile`

Forma de colisión de un tipo de tile: `Ninguna`, `CajaCompleta`, `Rectangulo` o `Poligono`, con coordenadas normalizadas en [0,1] y origen arriba a la izquierda.

### `struct PuntoColisionTile`

Vértice de un polígono de colisión de tile, en coordenadas normalizadas [0,1] dentro del tile.

### `struct ColisionTile`

Forma de colisión de un tile: el tipo, los límites del rectángulo (`minX`, `minY`, `maxX`, `maxY`) y los vértices del polígono, con coordenadas normalizadas al tile.

| Función | Descripción |
|---|---|
| `bool tieneColision() const` | Devuelve `true` si la forma colisiona: `false` para `Ninguna`, un rectángulo con ancho y alto mayores que 1e-4, un polígono con al menos 3 vértices y siempre `true` para `CajaCompleta`. |

### `struct Tileset`

Metadatos de un tileset para el componente `Tilemap`: ruta de la imagen atlas, medidas de imagen y tile, margen, separación, filas, columnas, cantidad de tiles y colisión por tile. Se carga y guarda en un subconjunto del JSON de Tiled y no depende de OpenGL; los identificadores de tile son base 1 (0 es celda vacía).

| Función | Descripción |
|---|---|
| `bool esValido() const` | Devuelve `true` si las medidas de imagen y tile y la cantidad de filas y columnas son positivas. |
| `bool esSolido(std::uint32_t id) const` | Devuelve `true` si el tile `id` (base 1) tiene una forma de colisión válida o está marcado como sólido; el id 0 nunca es sólido. |
| `ColisionTile colisionDe(std::uint32_t id) const` | Devuelve la forma de colisión del tile `id` (base 1): la definida explícitamente, una caja completa si solo está marcado como sólido, o una colisión `Ninguna` en otro caso o si `id` es 0. |
| `void fijarColision(std::uint32_t id,const ColisionTile & col)` | Asigna la forma de colisión del tile `id` (base 1), redimensiona los vectores internos a `tileCount` si hace falta y actualiza su marca de sólido. Ignora el id 0 y los ids fuera de rango. |
| `void uvDeTile(std::uint32_t id,float out[4]) const` | Escribe en `out` la región UV `[u0, v0, u1, v1]` del tile `id` (base 1) según margen y separación, con V invertida para la textura volteada al cargar y un margen interior de medio texel. Deja (0, 0, 1, 1) si el tileset no es válido o el id está fuera de rango. |
| `std::string rutaImagenAbsoluta(const std::string & rutaTilesetAbs) const` | Devuelve la ruta absoluta de la imagen combinando la carpeta de `rutaTilesetAbs` con la ruta relativa `rutaImagen`, o una cadena vacía si no hay imagen. |

### Funciones libres e internas

| Función | Descripción |
|---|---|
| `bool cargarTilesetDesdeJson(const std::string & rutaAbsoluta,Tileset & out,std::string & error)` | Lee el JSON de `rutaAbsoluta`, valida imagen y medidas, calcula columnas, filas y cantidad de tiles y carga la colisión de cada tile (objeto `collision` o propiedad `solid`) en `out`. Devuelve `false` con el motivo en `error` si el archivo no abre, no es JSON válido (lo registra como diagnóstico) o faltan campos. |
| `bool guardarTilesetAJson(const std::string & rutaAbsoluta,const Tileset & tileset,std::string & error)` | Escribe el tileset en `rutaAbsoluta` como JSON indentado, conservando los campos existentes del archivo, actualizando medidas y reemplazando `tiles` por las entradas con colisión (propiedad `solid` y objeto `collision`). Devuelve `false` con el motivo en `error` si la ruta o el tileset no son válidos o no se puede escribir. |

## [`Assets/Tiles/Tileset.cpp`](../../FunshiEngineGL/src/Assets/Tiles/Tileset.cpp)

### Funciones libres e internas

| Función | Descripción |
|---|---|
| `int leerEntero(const nlohmann::json & objeto,const char * campo,int porDefecto)` | Devuelve el valor entero del campo `campo` del objeto JSON, o `porDefecto` si el campo no existe o no es un entero. |
| `float acotarUnitario(float v)` | Acota el valor al intervalo [0, 1]. |
| `ColisionTile leerColisionJson(const nlohmann::json & colObj)` | Convierte el objeto JSON `collision` de un tile en una `ColisionTile`: `full` da caja completa, `rect` un rectángulo con coordenadas acotadas a [0,1] y `polygon` un polígono de hasta 8 puntos (válido con 3 o más). Cualquier otro contenido da colisión `Ninguna`. |

## [`Assets/Tiles/TilesetDesdeImagen.h`](../../FunshiEngineGL/src/Assets/Tiles/TilesetDesdeImagen.h)

### Funciones libres e internas

| Función | Descripción |
|---|---|
| `std::string rutaTilesetDeImagen(const std::string & rutaImagen)` | Devuelve la ruta del tileset asociado a una imagen: la misma ruta con la extensión reemplazada por `.tileset.json`. |
| `bool escribirTilesetDesdeImagen(const std::string & rutaImagen,int anchoImagen,int altoImagen,int anchoTile,int altoTile,std::string & rutaTileset,std::string & error)` | Escribe junto a la imagen un tileset JSON con una grilla regular de tiles del tamaño indicado (sin margen ni separación) y devuelve su ruta en `rutaTileset`. Devuelve `false` con el motivo en `error` si el tile es inválido o mayor que la imagen, o si no se puede escribir el archivo. |

## [`Assets/Tipos/TiposArchivo.h`](../../FunshiEngineGL/src/Assets/Tipos/TiposArchivo.h)

### `enum TipoArchivo`

Clasificación de un archivo del proyecto para decidir qué objeto o componente crear al soltarlo en la escena o el inspector: `Desconocido`, `Prefab`, `Modelo3D`, `Imagen`, `Audio`, `Tileset`, `PerfilParticulas`, `ClipAnimacion`, `GrafoAnimacion`, `InterfazHtml`, scripts C++/Java/Rust/Kotlin y `Proyecto`.

### Funciones libres e internas

| Función | Descripción |
|---|---|
| `std::string extension(const std::string & ruta)` | Devuelve la extensión del archivo en minúsculas e incluyendo el punto (por ejemplo `.png`), o una cadena vacía si no tiene. |
| `TipoArchivo clasificar(const std::string & ruta)` | Clasifica el archivo por su extensión en un `TipoArchivo`; para `.json` lee hasta 4 MiB del archivo y decide por su contenido con `clasificarJson`, devolviendo `Desconocido` si no abre o supera ese tamaño. |
| `TipoArchivo clasificarJson(const std::string & texto)` | Clasifica un texto JSON por sus claves: `Tileset` si tiene `tilewidth`, `tileheight` e `image`; `PerfilParticulas` si tiene `vida` y `velocidad`; `GrafoAnimacion` con listas `estados` y `transiciones`; `ClipAnimacion` con la lista `keyframes`; si no, o si no parsea, `Desconocido`. |
| `const char * nombre(TipoArchivo tipo)` | Devuelve el nombre legible del tipo para tooltips y mensajes (por ejemplo "Modelo 3D" o "Perfil de particulas"), o "Desconocido". |

## [`Assets/Tipos/TiposArchivo.cpp`](../../FunshiEngineGL/src/Assets/Tipos/TiposArchivo.cpp)

### Funciones libres e internas

| Función | Descripción |
|---|---|
| `bool esUna(const std::string & ext,std::initializer_list<const char * > lista)` | Devuelve `true` si `ext` es igual a alguna de las extensiones de `lista`. |
