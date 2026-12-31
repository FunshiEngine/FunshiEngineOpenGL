# Referencia de API — Herramientas

**Español** · [English](Herramientas.en.md) · [Português](Herramientas.pt.md) · [Русский](Herramientas.ru.md) · [Deutsch](Herramientas.de.md) · [日本語](Herramientas.ja.md)

Utilidades transversales del motor: carga y caché de iconos de la interfaz, resolución de carpetas de recursos relativas al ejecutable, validación de longitudes leídas de binarios, comparación de rutas según la plataforma, nombres portables de tipos RTTI, presets de materiales y el recorrido genérico de árboles para dibujar jerarquías con ImGui.

Cada archivo de `FunshiEngineGL/src/` aparece con sus clases, structs, uniones y enums; debajo de cada tipo, una tabla con todas sus funciones miembro. Las funciones que no pertenecen a un tipo (libres, de un namespace o internas del archivo) se listan al final de cada archivo.

## [`Herramientas/IconosGUI/CatalogoIconos.h`](../../FunshiEngineGL/src/Herramientas/IconosGUI/CatalogoIconos.h)

### `class CatalogoIconos`

Implementación de `IResolutorIconos` que combina una `IReglaIcono` (qué archivo corresponde a cada tipo de componente) con `IconosGUI` (que carga ese archivo como textura a demanda). Es el resolvedor de iconos de componente que consume la GUI.

| Función | Descripción |
|---|---|
| `CatalogoIconos(IconosGUI & iconos,const IReglaIcono & regla)` | Construye el catálogo guardando punteros no propietarios al gestor de iconos y a la regla. |
| `ImTextureID iconoPara(const std::string & tipo) const override` | Obtiene de la regla la ruta del icono del tipo de componente y la carga mediante `IconosGUI::getIconoComponente`. Devuelve `ImTextureID_Invalid` si falta la regla o el gestor, si el tipo no tiene icono o si la imagen no se pudo cargar. |

## [`Herramientas/IconosGUI/IReglaIcono.h`](../../FunshiEngineGL/src/Herramientas/IconosGUI/IReglaIcono.h)

### `class IReglaIcono`

Interfaz que decide qué archivo de icono corresponde a cada tipo de componente, devolviendo una ruta relativa a la carpeta de imágenes. Es lógica de CPU sin dependencias gráficas; `ReglaIconoCatalogo` la implementa consultando `CatalogoComponentes`.

| Función | Descripción |
|---|---|
| `virtual ~IReglaIcono() = default` | Destructor virtual por defecto. |
| `virtual std::string rutaIconoPara(const std::string & tipo) const = 0` | Método virtual puro que devuelve la ruta del icono del tipo de componente, relativa a la carpeta de imágenes del motor, o una cadena vacía si el tipo no tiene icono. |

## [`Herramientas/IconosGUI/IResolutorIconos.h`](../../FunshiEngineGL/src/Herramientas/IconosGUI/IResolutorIconos.h)

### `class IResolutorIconos`

Interfaz que resuelve el icono de un tipo de componente a la textura `ImTextureID` que dibuja la GUI, aislando al inspector del backend gráfico y del gestor de iconos. La implementa `CatalogoIconos`.

| Función | Descripción |
|---|---|
| `virtual ~IResolutorIconos() = default` | Destructor virtual por defecto. |
| `virtual ImTextureID iconoPara(const std::string & tipo) const = 0` | Método virtual puro que devuelve la textura del icono del tipo de componente, o `ImTextureID_Invalid` si no tiene icono o la imagen no se pudo cargar. |

## [`Herramientas/IconosGUI/IconosGUI.h`](../../FunshiEngineGL/src/Herramientas/IconosGUI/IconosGUI.h)

### `class IconosGUI`

Gestor de las texturas de iconos del editor. Carga el logo al inicializarse y el resto de los iconos (explorador, barra de menú, extensiones de archivo y componentes) bajo demanda, guardándolos en caché como texturas del backend gráfico activo y entregándolos a ImGui como `ImTextureID`.

| Función | Descripción |
|---|---|
| `IconosGUI()` | Constructor por defecto: deja el gestor sin inicializar, sin logo y con la caché vacía. |
| `~IconosGUI()` | Destruye en el backend gráfico activo la textura del logo y todas las texturas en caché, y vacía la caché y el registro de iconos fallidos. |
| `void init()` | Carga el logo del motor (`Logo/FunshiEngineGL_Isotipo_Blanco.png`) y registra sus dimensiones, garantizando un alto mínimo de 1, y marca el gestor como inicializado. Llamadas posteriores no hacen nada. |
| `bool estaInicializado() const` | Devuelve `true` si ya se llamó a `init`. |
| `ImTextureID getIconoCarpeta() const` | Devuelve la textura del icono de carpeta (`File-Image/folder.png`), cargándola a demanda. |
| `ImTextureID getIconoArchivo() const` | Devuelve la textura del icono de archivo genérico (`File-Image/file.png`), cargándola a demanda. |
| `ImTextureID getIconoCpp() const` | Devuelve la textura del icono de fuente C++ (`File-Image/cpp.png`), cargándola a demanda. |
| `ImTextureID getIconoHpp() const` | Devuelve la textura del icono de cabecera C++ (`File-Image/hpp.png`), cargándola a demanda. |
| `ImTextureID getIconoJava() const` | Devuelve la textura del icono de fuente Java (`File-Image/java.png`), cargándola a demanda. |
| `ImTextureID getIconoGameObject() const` | Devuelve la textura del icono de `GameObject` del inspector (`GUI-Image/Inspector/cubo.png`), cargándola a demanda. |
| `ImTextureID getIconoEscena() const` | Devuelve la textura del icono de escena del inspector, cargándola a demanda. |
| `ImTextureID getIconoLogo() const` | Devuelve la textura del logo del motor cargada en `init`, o `ImTextureID_Invalid` si no se cargó. |
| `ImTextureID getIconoDepuracion() const` | Devuelve la textura del botón de depuración de la barra de menú, cargándola a demanda. |
| `ImTextureID getIconoPlay() const` | Devuelve la textura del botón de reproducir de la barra de menú, cargándola a demanda. |
| `ImTextureID getIconoPausa() const` | Devuelve la textura del botón de pausa de la barra de menú, cargándola a demanda. |
| `ImTextureID getIconoReset() const` | Devuelve la textura del botón de reiniciar de la barra de menú, cargándola a demanda. |
| `ImTextureID getIconoStop() const` | Devuelve la textura del botón de detener de la barra de menú, cargándola a demanda. |
| `float aspectoLogo() const` | Devuelve la proporción ancho/alto del logo, o 1 si no se cargó. |
| `ImTextureID getIconoPorExtension(const std::string & extension) const` | Devuelve la textura del icono que corresponde a la extensión de archivo (comparada en minúsculas): fuentes C/C++/Java, modelos, imágenes, audio, fuentes tipográficas, datos y comprimidos; `.fnep` usa el logo y una extensión desconocida usa el icono de archivo genérico. |
| `ImTextureID getIconoComponente(const std::string & rutaRelativa)` | Devuelve la textura del icono de componente indicado por su ruta relativa a la carpeta de imágenes, cargándola y guardándola en caché la primera vez. |
| `static ImTextureID aImTexture(Rendering::Backend::Handle handle)` | Convierte un handle de textura del backend en el `ImTextureID` que usa ImGui, pidiendo el descriptor al backend activo. Devuelve `ImTextureID_Invalid` si el handle es inválido o el backend no da descriptor. |
| `static Rendering::Backend::Handle cargarPNG(const char * nombrePNG)` | Carga un PNG de la carpeta de imágenes como textura del backend descartando sus dimensiones; delega en la sobrecarga con ancho y alto. |
| `static Rendering::Backend::Handle cargarPNG(const char * nombrePNG,int * ancho,int * alto)` | Resuelve la ruta del PNG con `RutasIconos`, lo decodifica en RGBA con stb_image, crea una textura 2D con mipmaps en el backend activo y escribe ancho y alto. Devuelve el handle, o `kInvalidHandle` (con mensaje en `stderr`) si el archivo no existe, no se decodifica o la textura no se crea. |
| `ImTextureID obtenerIcono(const std::string & rutaRelativa) const` | Devuelve la textura del icono de esa ruta relativa desde la caché; si no está, la carga y la guarda. Las rutas que fallan se recuerdan para no reintentarlas y devuelven `ImTextureID_Invalid`, igual que una ruta vacía. |

## [`Herramientas/IconosGUI/ReglaIconoCatalogo.h`](../../FunshiEngineGL/src/Herramientas/IconosGUI/ReglaIconoCatalogo.h)

### `class ReglaIconoCatalogo`

Implementación de `IReglaIcono` que toma la ruta del icono declarada por cada componente en `CatalogoComponentes`, aceptando también los alias de nombre que el catálogo reconoce.

| Función | Descripción |
|---|---|
| `std::string rutaIconoPara(const std::string & tipo) const override` | Busca el tipo en `CatalogoComponentes` y devuelve el campo `icono` de su descriptor, o una cadena vacía si el tipo no está registrado. |

## [`Herramientas/IconosGUI/RutasIconos.h`](../../FunshiEngineGL/src/Herramientas/IconosGUI/RutasIconos.h)

### Funciones libres e internas

| Función | Descripción |
|---|---|
| `inline std::string directorioEjecutable()` | Devuelve el directorio del ejecutable con separador final, obtenido con `GetModuleFileNameA` en Windows o `/proc/self/exe` en Linux y calculado una sola vez. Devuelve una cadena vacía si no se puede determinar. |
| `inline std::vector<std::string> carpetasRecurso(const std::string & sub)` | Devuelve las carpetas candidatas para la subcarpeta de recursos `sub` (por ejemplo `Imagenes` o `Fuentes`) en orden de prioridad: primero relativas al directorio del ejecutable y después al directorio de trabajo, con varios prefijos `../` y `FunshiEngineGL/`. |
| `inline std::vector<std::string> carpetasImagenes()` | Devuelve las carpetas candidatas de la subcarpeta `Imagenes`. |
| `inline std::string resolverRecurso(const std::string & sub,const std::string & nombreRelativo)` | Devuelve la ruta real del archivo `nombreRelativo` dentro de la primera carpeta candidata de `sub` donde existe, probando primero la última carpeta encontrada para esa subcarpeta (caché protegida por mutex). Devuelve una cadena vacía si no existe en ninguna. |
| `inline std::string resolverRuta(const std::string & nombreRelativo)` | Devuelve la ruta real de un archivo relativo a la carpeta `Imagenes`, o una cadena vacía si no existe. |
| `inline bool existe(const std::string & nombreRelativo)` | Devuelve `true` si el archivo relativo a la carpeta `Imagenes` existe en alguna de las carpetas candidatas. |

## [`Herramientas/LimitesSerializacion.h`](../../FunshiEngineGL/src/Herramientas/LimitesSerializacion.h)

### Funciones libres e internas

| Función | Descripción |
|---|---|
| `inline bool hayContenidoSuficiente(std::istream & in,std::size_t bytes)` | Indica si quedan al menos `bytes` por leer en el stream, midiendo la distancia hasta el final con `seekg` y restaurando la posición. Si el stream no permite saberlo devuelve `true`. |
| `template<class T> bool leerLongitud(std::istream & in,T & longitud,std::size_t cota,std::size_t bytesPorElemento,std::size_t minimo=1)` | Lee del binario una longitud de tipo `T` y la valida: debe estar entre `minimo` y `cota`, y el stream debe contener al menos `longitud * bytesPorElemento` bytes. Devuelve `false` si la lectura falla o el valor es inválido, dejando la longitud en 0 si la lectura no se completó. |
| `inline bool longitudValida(std::istream & in,std::size_t longitud,std::size_t cota,std::size_t bytesPorElemento)` | Valida una longitud ya leída: devuelve `false` si es 0 o supera `cota`, y si no, si el stream contiene suficientes bytes para `longitud * bytesPorElemento`. |

## [`Herramientas/MaterialPresets.h`](../../FunshiEngineGL/src/Herramientas/MaterialPresets.h)

### Funciones libres e internas

| Función | Descripción |
|---|---|
| `static inline void bronze(Material & m)` | Configura el `Material` con los coeficientes ambiente, difuso, especular y brillo del bronce. |
| `static inline void copper(Material & m)` | Configura el `Material` con los coeficientes ambiente, difuso, especular y brillo del cobre. |
| `static inline void chrome(Material & m)` | Configura el `Material` con los coeficientes ambiente, difuso, especular y brillo del cromo. |
| `static inline void brass(Material & m)` | Configura el `Material` con los coeficientes ambiente, difuso, especular y brillo del latón. |
| `static inline void jade(Material & m)` | Configura el `Material` con los coeficientes ambiente, difuso, especular y brillo del jade. |
| `static inline void luz(Material & m)` | Configura el `Material` como fuente de luz visible: ambiente, difuso, especular y brillo en cero y emisión amarilla `(1, 1, 0)`. |

## [`Herramientas/PathUtils.h`](../../FunshiEngineGL/src/Herramientas/PathUtils.h)

### Funciones libres e internas

| Función | Descripción |
|---|---|
| `inline bool esSeparadorPath(char c)` | Indica si el carácter es separador de ruta para comparar rutas: `/` y `\` en Windows, solo `/` en el resto de las plataformas. |
| `inline bool bytesRutaEquivalentes(char a,char b)` | Indica si dos bytes de ruta son equivalentes: iguales, ambos separadores según `esSeparadorPath` o, solo en Windows, iguales sin distinguir mayúsculas. |
| `inline std::string::size_type indiceSeparadorFinal(const std::string & ruta)` | Devuelve el índice del último separador de ruta según `esSeparadorPath`, o `std::string::npos` si la ruta no tiene ninguno. |
| `inline bool rutaBajo(const std::string & ruta,const std::string & prefijo)` | Indica si `ruta` es igual a `prefijo` o está debajo de él (el prefijo coincide byte a byte con `bytesRutaEquivalentes` y va seguido de un separador), de modo que `srcA` no cubre `srcAb`. |

## [`Herramientas/TreeGUI/TreeGUI.h`](../../FunshiEngineGL/src/Herramientas/TreeGUI/TreeGUI.h)

### `struct TreeIG::RowResult`

Resultado que devuelve el renderizador de una fila del árbol: `open` indica si el nodo quedó abierto (y deben recorrerse sus hijos) y `toggled` si el usuario alternó la flecha en este frame.

### Funciones libres e internas

| Función | Descripción |
|---|---|
| `template<typename T,typename Fn> void forEachChild(TNodo<T> * node,Fn && fn)` | Invoca `fn` sobre cada hijo del nodo recorriendo directamente su lista interna de hijos; no hace nada si el nodo no tiene hijos. |
| `template<typename T,typename Row,typename OpenSet,typename KeyOf> void drawTreeKeyed(ArbolEnlazado<T> * tree,Position<T> * pos,OpenSet & openState,Row && drawRow,KeyOf && keyOf,bool drawRoot=false)` | Recorre en preorden el árbol desde `pos` y llama a `drawRow(elemento, estabaAbierto)` por nodo, con `PushID` por clave entera o puntero, actualizando `openState` con la clave `keyOf(elemento)` cuando la fila se alterna y llamando a `TreePop` en los nodos abiertos. La raíz se trata como contenedor salvo con `drawRoot`; omite elementos nulos. |
| `template<typename T,typename Row> void drawTree(ArbolEnlazado<T> * tree,Position<T> * pos,OpenState & openNodes,Row && drawRow)` | Dibuja el árbol con `drawTreeKeyed` usando como clave de colapso el puntero de cada elemento. |

## [`Herramientas/TypeUtils.h`](../../FunshiEngineGL/src/Herramientas/TypeUtils.h)

### Funciones libres e internas

| Función | Descripción |
|---|---|
| `std::string demangle(const char * name)` | Devuelve el nombre legible de un nombre de tipo RTTI: en GCC/Clang usa `abi::__cxa_demangle` (o el nombre original si falla) y en MSVC quita el prefijo de class-key. |
| `std::string nombreSimpleTipo(const std::string & nombre)` | Devuelve el nombre simple y portable de un tipo: lo desenreda con `demangle`, quita el prefijo de class-key y se queda con el último componente tras `::`. Acepta nombres crudos de `typeid` o ya persistidos. |
| `const std::string & nombreSimpleTipo(const std::type_info & tipo)` | Devuelve el nombre simple del tipo descrito por `type_info`, igual al que da `nombreSimpleTipo` sobre su `name()`. Lo calcula una sola vez por tipo y lo guarda en una caché global segura entre hilos; las consultas siguientes devuelven una referencia al nombre guardado, válida durante toda la ejecución, sin desenredar ni copiar. |

## [`Herramientas/TypeUtils.cpp`](../../FunshiEngineGL/src/Herramientas/TypeUtils.cpp)

### `struct (anónimo)::CacheNombresTipo`

Caché global de nombres simples de tipo: un `std::shared_mutex` y un mapa del nombre crudo de `typeid()` al nombre simple. No se destruye nunca, así que puede consultarse durante el cierre del programa.

### `struct (anónimo)::EntradaAtajoNombre`

Entrada del atajo por hilo de `nombreSimpleTipo`: la dirección del `type_info`, el nombre crudo guardado en la caché global y el nombre simple. El atajo es un arreglo `thread_local` de 64 entradas indexado por la dirección del `type_info`; cada acierto se confirma comparando el nombre crudo.

### Funciones libres e internas

| Función | Descripción |
|---|---|
| `void quitarPrefijoClassKey(std::string & nombre)` | Quita del inicio del nombre el primer prefijo de class-key que encuentre (`class `, `struct `, `union ` o `enum `), modificando la cadena recibida. |
| `CacheNombresTipo & cacheNombresTipo()` | Devuelve la caché global de nombres de tipo, creada en el primer uso y nunca destruida. |
| `const std::pair<const std::string,std::string> & buscarOCalcularNombre(const std::type_info & tipo)` | Busca el tipo en la caché global por su nombre crudo con un bloqueo de lectura; si no está, calcula su nombre simple y lo inserta con un bloqueo de escritura. Devuelve la entrada (nombre crudo, nombre simple), cuyas referencias son estables. |
