# Referencia de API — Objetos

**Español** · [English](Objetos.en.md) · [Português](Objetos.pt.md) · [Русский](Objetos.ru.md) · [Deutsch](Objetos.de.md) · [日本語](Objetos.ja.md)

Objetos de escena del motor: `GameObject` y sus variantes, su identificador de runtime, nombres únicos y registro de etiquetas. Incluye la copia profunda de objetos y componentes mediante su serialización binaria, el portapapeles de componentes, y los prefabs con su biblioteca, que guardan y reinstancian subárboles de objetos.

Cada archivo de `FunshiEngineGL/src/` aparece con sus clases, structs, uniones y enums; debajo de cada tipo, una tabla con todas sus funciones miembro. Las funciones que no pertenecen a un tipo (libres, de un namespace o internas del archivo) se listan al final de cada archivo.

## Archivos de la raíz de `Objetos/`

### [`Objetos/ClonadorObjetos.h`](../../FunshiEngineGL/src/Objetos/ClonadorObjetos.h)

#### `class ClonadorObjetos`

Utilidad estática de copia profunda de objetos y componentes mediante el ciclo de serialización y deserialización binaria de cada componente. No inserta nada en la escena: devuelve las copias con su padre de destino para que el llamador las inserte.

| Función | Descripción |
|---|---|
| `static std::vector<std::pair<std::unique_ptr<GameObject>,GameObject * >> clonar(GameObject * original,GameObject * padre,std::vector<std::string> tomados)` | Clona `original` y su subárbol completo, y devuelve en preorden pares (copia, padre de destino), donde la raíz cuelga de `padre`. `tomados` son los nombres ocupados, a los que se agregan los asignados para que cada copia tenga un nombre único; devuelve un vector vacío si `original` es nulo. |
| `static std::unique_ptr<Component> clonarComponente(Component * origen,GameObject & destino)` | Clona un único componente para `destino` sin agregarlo al objeto. Devuelve `nullptr` si el componente es un `Transform`, si su tipo no tiene fábrica o si falla la deserialización. |
| `static std::string nombreLibre(const std::string & base,std::vector<std::string> & tomados)` | Devuelve `base` si no figura en `tomados`, o la primera variante libre `base 1`, `base 2`, etc., y la agrega a `tomados`. Devuelve una cadena vacía si `base` está vacía. |

### [`Objetos/ClonadorObjetos.cpp`](../../FunshiEngineGL/src/Objetos/ClonadorObjetos.cpp)

#### Funciones libres e internas

| Función | Descripción |
|---|---|
| `std::unique_ptr<Component> clonarComponenteInterno(Component * origen,GameObject & destino,bool permitirTransform)` | Clona un componente escribiendo su serialización binaria en memoria y leyéndola en un componente nuevo creado con `ComponentFactory` para `destino`. Un `Transform` se omite salvo que `permitirTransform` sea `true`, en cuyo caso los datos se cargan sobre el `Transform` existente y se devuelve `nullptr`; también devuelve `nullptr` si el tipo no tiene fábrica o falla la lectura. |
| `bool copiarComponente(GameObject * destino,Component * origen)` | Copia un componente al objeto destino: para `Transform` sobrescribe el existente y para el resto agrega el clon al objeto. Devuelve `false` si algún puntero es nulo o no se pudo clonar. |
| `void clonarNodo(GameObject * original,GameObject * padre,std::vector<std::string> & tomados,std::vector<std::pair<std::unique_ptr<GameObject>,GameObject * >> & salida)` | Crea una copia de `original` con su etiqueta, estado, un nombre libre y copias de sus componentes, la agrega a `salida` junto con `padre` y repite recursivamente para cada hijo `GameObject`, con la copia como padre. |

### [`Objetos/GameObject.h`](../../FunshiEngineGL/src/Objetos/GameObject.h)

#### `class GameObject`

Objeto de juego de la escena: una `Entity` con componentes y jerarquía de hijos a la que agrega identificador, nombre de hasta 255 bytes, estado activo, tamaño, etiqueta, indicador de cambios sin guardar y un `ObjetoHandle` de runtime único. Serializa sus atributos propios en el binario de escena, actualiza por cuadro sus scripts y componentes, y se compara con otros objetos por la distancia de su posición.

| Función | Descripción |
|---|---|
| `explicit GameObject(Entity * origin)` | Crea el objeto como hijo de la entidad `origin`, le asigna un handle de runtime nuevo y registra su etiqueta `Untagged`. |
| `GameObject()` | Crea el objeto sin padre, le asigna un handle de runtime nuevo y registra su etiqueta `Untagged`. |
| `const char * getName() const` | Devuelve el nombre del objeto como cadena terminada en nulo. |
| `bool setName(std::string_view nuevoNombre)` | Copia `nuevoNombre` en el búfer de nombre; si no entra en 255 bytes lo trunca, informa por la salida de error y devuelve `false`. |
| `int compareTo(GameObject * other) override` | Compara los objetos por la distancia al origen de sus posiciones: devuelve -1 si este está más cerca, 1 si está más lejos y 0 si son iguales o alguno no tiene `Transform`. |
| `float distanciaA(GameObject * other)` | Devuelve la distancia euclídea entre las posiciones de ambos objetos, o `FLT_MAX` si alguno no tiene `Transform`. |
| `void setId(int id)` | Asigna el identificador del objeto. |
| `void setState(bool state)` | Activa o desactiva el objeto. |
| `void setTam(int tam)` | Asigna el valor de tamaño del objeto. |
| `void setColor(color cor)` | Asigna el color al componente `Color` del objeto, si lo tiene. |
| `const float * getColor(float * & arr,int tam)` | Devuelve el vector de color del componente `Color`; los parámetros no se usan y el objeto debe tener ese componente. |
| `~GameObject() = default` | Destructor por defecto. |
| `Color * getColor()` | Devuelve el componente `Color` del objeto, o `nullptr` si no lo tiene. |
| `int getId()` | Devuelve el identificador del objeto. |
| `bool getState()` | Devuelve el estado activo propio del objeto. |
| `bool estaActivoEnJerarquia() const` | Devuelve `true` si el objeto y todos sus ancestros `GameObject` están activos, recorriendo hasta 256 niveles. |
| `int getTam()` | Devuelve el valor de tamaño del objeto. |
| `const std::string & getTag() const` | Devuelve la etiqueta del objeto. |
| `void setTag(std::string tag)` | Asigna la etiqueta (`Untagged` si está vacía), incrementa el contador global de revisión si cambió y la registra en `TagRegistry`. |
| `static std::uint64_t revisionEtiquetas()` | Devuelve el contador global que aumenta cada vez que cambia la etiqueta de cualquier `GameObject`. |
| `ObjetoHandle getHandle() const` | Devuelve el handle de runtime del objeto. |
| `bool isDirty() const` | Devuelve `true` si el objeto tiene cambios sin guardar. |
| `void setDirty(bool sucio)` | Marca o desmarca el objeto como modificado desde el último guardado. |
| `std::uint32_t serializeFlags() const override` | Devuelve la bandera de nombre extendido si el nombre supera los 24 bytes, o 0 en otro caso. |
| `void serializeLocalAtributes() override` | Escribe en el binario el estado, el identificador, el tamaño y el nombre recortado a 24 bytes, luego los componentes, el bloque de etiqueta `TAG1` y, si el nombre es más largo, el bloque `NAM1` con el nombre completo. |
| `void deserializeLocalAtributes() override` | Lee del binario el estado, el identificador, el tamaño, el nombre corto y los componentes; después lee la etiqueta `TAG1` si existe (marca fallo en el flujo si es inválida) y, en formato 2 o superior, el nombre completo del bloque `NAM1`. |
| `virtual void update(float deltaTime)` | Si el objeto está activo en la jerarquía, sincroniza el `RigidBody` desde la física y recorre los componentes llamando a `actualizar` en los scripts y a `onUpdate` en todos. |
| `bool saveEntity(std::string filename) override` | Serializa el objeto en el archivo `ObjectN<id>.db` dentro de la carpeta `filename`. Devuelve `false` si no se pudo abrir o escribir. |
| `bool loadEntity(std::string filename) override` | Lee el objeto desde el archivo `ObjectN<id>.db` de la carpeta `filename`. Devuelve `false` si el archivo no se pudo abrir. |
| `bool saveEntity(std::ostream & salida)` | Escribe en `salida` los mismos bytes que `saveEntity(filename)` deja en `ObjectN<id>.db`. Devuelve `false` si el flujo no está en buen estado al empezar o queda en fallo. |
| `bool loadEntity(std::istream & entrada)` | Lee el objeto desde `entrada` igual que `loadEntity(filename)` desde su archivo. Devuelve `false` si el flujo no está en buen estado al empezar. |

### [`Objetos/GameObject.cpp`](../../FunshiEngineGL/src/Objetos/GameObject.cpp)

#### Funciones libres e internas

| Función | Descripción |
|---|---|
| `std::size_t longitudSeguraNombre(const char * buf,std::size_t capacidad)` | Devuelve la longitud del nombre almacenado en un búfer de tamaño fijo hasta el primer carácter nulo, o `capacidad - 1` si no lo encuentra. |
| `ObjetoHandle asignarHandleRuntime()` | Devuelve un `ObjetoHandle` nuevo tomado de un contador atómico global que empieza en 1. |
| `std::uint64_t & contadorRevisionEtiquetas()` | Devuelve una referencia al contador estático de revisión de etiquetas, que empieza en 1. |

### [`Objetos/GameObjectFactory.h`](../../FunshiEngineGL/src/Objetos/GameObjectFactory.h)

#### `class GameObjectFactory`

Fábrica estática de objetos de escena que crea `SimpleObject` con un nombre que no se repite en el árbol de escena indicado.

| Función | Descripción |
|---|---|
| `static std::unique_ptr<GameObject> createSimpleObject(const GameObject * raiz=nullptr)` | Crea un `SimpleObject` con el nombre por defecto `Objeto N`, eligiendo el primer número libre en el árbol de `raiz`. |
| `static std::unique_ptr<GameObject> createSimpleObject(const GameObject * raiz,const std::string & nombre)` | Crea un `SimpleObject` con `nombre`; si está en uso en el árbol de `raiz` agrega un sufijo numérico desde 2, y si está vacío usa el nombre por defecto `Objeto N`. |
| `static std::unique_ptr<GameObject> createSimpleObjectSinNombre(const GameObject * raiz)` | Crea un `SimpleObject` sin nombre, para quien lo nombra enseguida, y avanza el contador de `Objeto N` igual que `createSimpleObject(raiz)`, así los nombres por defecto posteriores no cambian. |

### [`Objetos/NombreUnico.h`](../../FunshiEngineGL/src/Objetos/NombreUnico.h)

#### `struct NombresUnicos::SufijosEnUso`

Qué nombres de la forma `base` y `base N` están tomados: si la base sola está en uso y los números N en uso.

| Función | Descripción |
|---|---|
| `void anotar(const char * nombre,const std::string & baseBuscada)` | Marca la base como tomada si `nombre` es igual a `baseBuscada`, o agrega su número si `nombre` es `baseBuscada N`; ignora los nombres vacíos. |
| `int primerLibreDesde(int desde)` | Ordena los números en uso y devuelve el primer N mayor o igual a `desde` cuyo `base N` está libre. |

#### Funciones libres e internas

| Función | Descripción |
|---|---|
| `inline void recolectar(const GameObject * nodo,std::vector<std::string> & nombres)` | Agrega a `nombres` los nombres no vacíos de `nodo` y de su subárbol completo. |
| `inline std::vector<std::string> enUso(const GameObject * raiz)` | Devuelve todos los nombres no vacíos del árbol de `raiz`, que puede ser nula. |
| `inline std::string porDefecto(const std::string & base,int & contador,const GameObject * raiz)` | Devuelve el primer nombre `base N` que no esté en uso en el árbol de `raiz`, empezando a probar desde `contador`, y actualiza `contador` con el número elegido. |
| `inline bool sufijoNumerico(const char * nombre,const std::string & base,int & sufijo)` | Devuelve `true` si `nombre` es exactamente `base`, un espacio y un número mayor o igual a 1 escrito como lo escribe `std::to_string` (sin signo ni ceros a la izquierda), y deja ese número en `sufijo`. |
| `inline void anotarSubarbol(const GameObject * nodo,const std::string & base,SufijosEnUso & uso)` | Anota en `uso` los nombres de `nodo` y de todo su subárbol que son `base` o `base N`, sin copiarlos. |
| `inline void avanzarContador(const std::string & base,int & contador,const GameObject * raiz)` | Deja `contador` en el mismo valor que `porDefecto(base, contador, raiz)`, el primer `base N` libre desde `contador`, sin armar el nombre ni copiar los del árbol. |

### [`Objetos/ObjetoEscena.h`](../../FunshiEngineGL/src/Objetos/ObjetoEscena.h)

#### `class ObjetoEscena`

Objeto raíz estructural de cada escena: un `SimpleObject` llamado `Scene` del que cuelgan todas las entidades de la escena y que nace con un componente `PropiedadesEscena`.

| Función | Descripción |
|---|---|
| `void init()` | Asigna el nombre `Scene` y agrega un componente `PropiedadesEscena`. |
| `explicit ObjetoEscena(Entity * origin)` | Crea el objeto raíz como hijo de `origin` y lo inicializa con `init`. |
| `ObjetoEscena()` | Crea el objeto raíz sin padre y lo inicializa con `init`. |

### [`Objetos/ObjetoHandle.h`](../../FunshiEngineGL/src/Objetos/ObjetoHandle.h)

#### `struct ObjetoHandle`

Identificador de runtime inmutable y creciente de un `GameObject`; no se serializa ni se reutiliza. El valor 0 representa un handle inválido.

| Función | Descripción |
|---|---|
| `bool valido() const` | Devuelve `true` si el valor del handle es distinto de 0. |
| `explicit operator bool() const` | Conversión explícita a `bool`: `true` si el handle es válido. |
| `bool operator ==(const ObjetoHandle & otro) const` | Devuelve `true` si ambos handles tienen el mismo valor. |
| `bool operator !=(const ObjetoHandle & otro) const` | Devuelve `true` si los handles tienen valores distintos. |

### [`Objetos/PortapapelesComponente.h`](../../FunshiEngineGL/src/Objetos/PortapapelesComponente.h)

#### `class PortapapelesComponente`

Portapapeles global en memoria para copiar y pegar componentes entre objetos o escenas: guarda el tipo canónico y una copia binaria serializada, sin retener punteros al componente de origen. Permite pegar como componente nuevo respetando las reglas del catálogo o sobrescribir los valores de uno existente del mismo tipo.

| Función | Descripción |
|---|---|
| `static PortapapelesComponente & instancia()` | Devuelve la instancia única del portapapeles. |
| `bool copiar(Component & componente)` | Guarda el tipo canónico y la serialización binaria del componente. Devuelve `false` si el tipo es solo de raíz o la serialización falla o queda vacía. |
| `bool tieneDatos() const` | Devuelve `true` si hay un tipo y datos copiados. |
| `const std::string & tipo() const` | Devuelve el tipo canónico del componente copiado. |
| `const std::vector<char> & bytes() const` | Devuelve los bytes de la serialización copiada. |
| `void limpiar()` | Vacía el tipo y los datos del portapapeles. |
| `static bool capturarBytes(Component & componente,std::vector<char> & salida)` | Serializa el componente en `salida`; devuelve `false` si falla o el resultado queda vacío. |
| `static bool aplicarBytes(Component & componente,GameObject & destino,const std::vector<char> & datos)` | Carga `datos` en el componente y llama a `onLoaded` con `destino`; si es un collider preserva el `Transform` del objeto destino. Devuelve `false` si los datos están vacíos o la lectura falla. |
| `bool puedePegarComoNuevo(const GameObject & destino) const` | Devuelve `true` si hay datos y el catálogo permite agregar ese tipo a `destino` (no es solo de raíz, tiene fábrica, respeta la unicidad y cumple el prerrequisito). |
| `bool coincideTipo(const Component & destinoComp) const` | Devuelve `true` si hay datos y `destinoComp` es del mismo tipo canónico que el copiado. |
| `std::unique_ptr<Component> crearCopiaPara(GameObject & destino) const` | Crea un componente nuevo del tipo copiado para `destino` y le carga los datos; devuelve `nullptr` si no se puede pegar como nuevo o falla la creación o la carga. |
| `bool pegarValoresEn(Component & destinoComp,GameObject & destinoObj) const` | Sobrescribe los valores de `destinoComp` con los datos copiados si es del mismo tipo; devuelve `false` en otro caso o si falla la carga. |

### [`Objetos/PortapapelesComponente.cpp`](../../FunshiEngineGL/src/Objetos/PortapapelesComponente.cpp)

#### `struct (anónimo)::EstadoTransform`

Copia de la posición, rotación, escala y banderas de un `Transform` usada para preservarlo al pegar valores en un collider.

#### Funciones libres e internas

| Función | Descripción |
|---|---|
| `EstadoTransform guardarTransform(const Transform * t)` | Guarda la posición, rotación, escala y banderas de un `Transform` en un `EstadoTransform`; si el puntero es nulo lo devuelve marcado como no válido. |
| `void restaurarTransform(Transform * t,const EstadoTransform & s)` | Restaura en el `Transform` los valores guardados, si ambos son válidos. |
| `std::string tipoCanonico(const std::string & tipoCrudo)` | Devuelve el nombre canónico del tipo de componente según `CatalogoComponentes`, o el nombre simple del tipo si no está catalogado. |

### [`Objetos/Prefab.h`](../../FunshiEngineGL/src/Objetos/Prefab.h)

#### `class Prefab`

Prefab: subárbol de `GameObject` guardado en un archivo `.prefab` binario (cabecera `PREB` y versión) que puede instanciarse varias veces. Guarda propiedades, componentes e hijos de cada objeto y, al reinstanciar, crea objetos nuevos que conservan nombres y etiquetas con identificadores reasignados por la escena.

| Función | Descripción |
|---|---|
| `explicit Prefab(const std::string & nombre)` | Crea el prefab con ese nombre y fija su ruta en `Prefabs/<nombre>.prefab` de la raíz de assets, creando la carpeta si no existe. |
| `static std::unique_ptr<Prefab> desdeArchivo(const std::string & ruta)` | Crea un prefab asociado a un archivo concreto; su nombre es el nombre del archivo sin extensión. |
| `~Prefab() = default` | Destructor por defecto. |
| `bool guardarDesdeObjeto(GameObject * raiz,EditorController * editor)` | Escribe en el archivo del prefab la cabecera y el subárbol de `raiz`; `editor` no se usa. Devuelve `false` si el archivo no se abre o falla la escritura. |
| `GameObject * instanciar(EditorController * editor,GameObject * padre=nullptr)` | Deserializa el subárbol y lo inserta en la escena con `EditorController::createGameObject` bajo `padre`, refrescando los cuerpos rígidos; devuelve la raíz de la instancia o `nullptr` si no hay editor o no se pudo leer el archivo. |
| `std::vector<std::pair<std::unique_ptr<GameObject>,GameObject * >> deserializarNodos(GameObject * padre=nullptr,AssetManager * assets=nullptr) const` | Lee el archivo del prefab y devuelve los objetos del subárbol en preorden como pares (objeto, padre), sin insertarlos en la escena; devuelve un vector vacío si el archivo no existe, la cabecera no es válida o los datos están corruptos. |
| `const std::string & getNombre() const` | Devuelve el nombre del prefab. |
| `const std::string & getRutaArchivo() const` | Devuelve la ruta del archivo del prefab. |
| `bool existeArchivo() const` | Devuelve `true` si el archivo del prefab existe en disco. |
| `static bool validarArchivo(const std::string & ruta)` | Comprueba la cabecera de un archivo de prefab (número mágico y versión entre 1 y la actual) y lee el siguiente entero de 32 bits exigiendo que no sea 0. Devuelve `false` si el archivo no se abre o no cumple esas condiciones. |
| `std::string rutaParaNombre(const std::string & nombre) const` | Devuelve la ruta `Prefabs/<nombre>.prefab` dentro de la raíz de assets, creando la carpeta `Prefabs` si no existe. |

### [`Objetos/Prefab.cpp`](../../FunshiEngineGL/src/Objetos/Prefab.cpp)

#### `struct (anónimo)::GameObjectProps`

Propiedades de un `GameObject` leídas de un archivo de prefab: estado, identificador, tamaño, nombre y etiqueta.

#### Funciones libres e internas

| Función | Descripción |
|---|---|
| `void escribirGameObjectProps(GameObject * obj,std::ofstream & out)` | Escribe en el flujo el estado, el identificador, el tamaño, el nombre recortado a 24 bytes, el bloque de etiqueta `TAG1` y el bloque `NAM1` con el nombre completo. |
| `GameObjectProps leerGameObjectProps(std::ifstream & in,std::uint32_t versionPrefab)` | Lee las propiedades de un objeto escritas por `escribirGameObjectProps`; si el bloque de etiqueta no es válido usa `Untagged` y retrocede el flujo, y solo en versión 3 o superior lee el nombre completo de `NAM1`. |
| `std::string obtenerNombreComponente(const Component * comp)` | Devuelve el nombre simple del tipo dinámico del componente, sin espacio de nombres ni prefijo de clase. |
| `void escribirArbol(GameObject * obj,std::ofstream & out)` | Escribe recursivamente un objeto en el flujo: sus propiedades, la cantidad de componentes, cada componente con su nombre de tipo, su tamaño en bytes y sus datos, y después la cantidad de hijos `GameObject` y cada uno de ellos. |
| `bool leerArbolDiferido(std::ifstream & in,GameObject * padre,std::uint32_t versionPrefab,AssetManager * assets,std::vector<std::pair<std::unique_ptr<GameObject>,GameObject * >> & salida)` | Lee recursivamente un objeto del flujo y lo crea como `SimpleObject` con identificador 0 sin insertarlo en la escena; crea los componentes con `ComponentFactory` (salta los de tipo desconocido desde la versión 2) y agrega a `salida` el par (objeto, padre) en preorden. Devuelve `false` si los datos son inválidos o están truncados. |

### [`Objetos/PrefabLibrary.h`](../../FunshiEngineGL/src/Objetos/PrefabLibrary.h)

#### `class PrefabLibrary`

Biblioteca de prefabs de la carpeta `Prefabs` de la raíz de assets: mantiene una caché por nombre y otra por ruta canónica, y permite recargar, crear, obtener, listar, borrar y renombrar prefabs.

| Función | Descripción |
|---|---|
| `explicit PrefabLibrary() = default` | Constructor por defecto: crea la biblioteca con las cachés vacías. |
| `~PrefabLibrary() = default` | Destructor por defecto: libera los prefabs en caché. |
| `void recargar()` | Vacía las cachés y registra un prefab por cada archivo `.prefab` de la carpeta de prefabs; si la carpeta no existe no la crea. |
| `void limpiar()` | Libera todas las entradas de las cachés por nombre y por ruta. |
| `Prefab * crearPrefab(const std::string & nombre,GameObject * raiz,EditorController * editor)` | Guarda un prefab nuevo a partir de `raiz` y lo agrega a la caché, agregando un sufijo numérico al nombre si ya existe. Devuelve `nullptr` si `raiz` es nula o es la raíz de la escena, o si falla el guardado. |
| `Prefab * obtener(const std::string & nombre)` | Devuelve el prefab con ese nombre desde la caché o, si existe su archivo y es válido, lo registra y lo devuelve; devuelve `nullptr` si no existe o el archivo no es válido. |
| `Prefab * obtenerPorRuta(const std::string & ruta)` | Devuelve el prefab de un archivo concreto usando la ruta canónica como clave de caché; si no está en caché valida el archivo y lo registra. Devuelve `nullptr` si el archivo no existe o no es válido. |
| `std::vector<std::string> listarNombres() const` | Devuelve los nombres de los prefabs en la caché por nombre. |
| `bool borrar(const std::string & nombre)` | Borra el archivo `.prefab` si existe y quita el prefab de la caché; siempre devuelve `true`. |
| `bool renombrar(const std::string & viejoNombre,const std::string & nuevoNombre)` | Renombra el archivo del prefab y mueve su entrada de caché al nuevo nombre. Devuelve `false` si el nuevo nombre ya está en caché o el archivo original no existe. |
| `std::string directorioPrefabs() const` | Devuelve la ruta de la carpeta `Prefabs` dentro de la raíz de assets. |

### [`Objetos/SimpleObject.h`](../../FunshiEngineGL/src/Objetos/SimpleObject.h)

#### `class SimpleObject`

`GameObject` sin geometría propia que solo contiene componentes (por ejemplo `Transform`, luces o rejillas); es la clase de los objetos creados por `GameObjectFactory` y la base de `ObjetoEscena`.

| Función | Descripción |
|---|---|
| `explicit SimpleObject(Entity * origin)` | Crea el objeto como hijo de la entidad `origin`. |
| `SimpleObject()` | Crea el objeto sin padre. |

### [`Objetos/TagRegistry.h`](../../FunshiEngineGL/src/Objetos/TagRegistry.h)

#### `class TagRegistry`

Registro estático del conjunto de etiquetas conocidas, ordenado alfabéticamente, que parte de un conjunto por defecto (`Untagged`, `gameObject`, `camara`, etc.).

| Función | Descripción |
|---|---|
| `static void registrar(const std::string & tag)` | Agrega la etiqueta al conjunto si no está vacía. |
| `static std::vector<std::string> registrados()` | Devuelve las etiquetas registradas en orden alfabético. |
| `static void reiniciarPorDefecto()` | Restablece el conjunto de etiquetas a los valores por defecto. |
| `static std::set<std::string> & tags()` | Devuelve el conjunto estático de etiquetas, inicializado con los valores por defecto la primera vez. |

## Objetos/Componentes/Audio

Componentes de audio que se adjuntan a un `GameObject`. `AudioSource` reproduce un efecto de sonido global o espacial y `Musica` mantiene una lista ordenada de pistas que el motor reproduce con fundido cruzado; ambos guardan rutas de archivo y delegan la reproducción en el `AudioEngine` que la escena les inyecta en modo play.

### [`Objetos/Componentes/Audio/AudioSource.h`](../../FunshiEngineGL/src/Objetos/Componentes/Audio/AudioSource.h)

#### `class AudioSource`

Componente de fuente de sonido: guarda la ruta del clip, el volumen, el bucle, la reproducción automática al entrar en play y si el sonido es global (2D) o espacial (3D). Reproduce y detiene el clip a través del `AudioEngine` inyectado y, si es espacial, actualiza cada frame la posición del sonido con la del objeto.

| Función | Descripción |
|---|---|
| `void serializeComponent(std::ostream * file) override` | Escribe el componente en binario: cabecera `AUD1` con versión y longitud de carga, la ruta del clip relativa a la raíz de assets del proyecto, el volumen y las banderas de bucle, reproducción automática y espacial. No hace nada si el flujo no es válido. |
| `void deserializeComponent(std::istream * file) override` | Lee el componente desde binario aceptando el formato con cabecera `AUD1` y el formato sin cabecera, y convierte la ruta a absoluta. Marca `failbit` si la cabecera o la longitud de ruta son inválidas; en el formato sin cabecera, si la bandera espacial falta, la deja en `false`. |
| `AudioSource() = default` | Constructor por defecto: sin clip, volumen 1, sin bucle, sin reproducción automática, sonido global y sin motor. |
| `void setMotor(AudioEngine * m)` | Asigna el `AudioEngine` no propietario que usa el componente para reproducir. |
| `AudioEngine * getMotor() const` | Devuelve el `AudioEngine` asignado, o `nullptr` si no hay. |
| `const std::string & getRutaClip() const` | Devuelve la ruta absoluta del archivo de audio. |
| `void setRutaClip(std::string ruta)` | Asigna la ruta del archivo de audio. |
| `float getVolume() const` | Devuelve el volumen del clip. |
| `void setVolume(float v)` | Asigna el volumen del clip, que se aplica en la siguiente reproducción. |
| `bool isLoop() const` | Devuelve si el clip se reproduce en bucle. |
| `void setLoop(bool b)` | Indica si el clip se reproduce en bucle. |
| `bool isReproduccionAutomatica() const` | Devuelve si el clip se reproduce automáticamente al entrar en play. |
| `void setReproduccionAutomatica(bool b)` | Indica si el clip se reproduce automáticamente al entrar en play. |
| `bool isEspacial() const` | Devuelve `true` si el sonido es espacial (3D) y `false` si es global (2D). |
| `void setEspacial(bool b)` | Elige entre sonido espacial (3D, `true`) y global (2D, `false`). |
| `void onUpdate(GameObject & owner,float deltaTime) override` | Si el sonido es espacial y está sonando, envía al motor la posición global actual de `owner` para el handle en curso; en otro caso no hace nada. Solo encola la posición si cambió desde la última enviada para el mismo handle y motor; tras cada `reproducir` o `detener` la siguiente siempre se envía. |
| `void reproducir()` | Detiene la reproducción anterior y encola en el motor la reproducción del clip con el volumen y el bucle configurados, guardando el handle devuelto. Si no hay motor asignado escribe un aviso en `std::cerr` y no reproduce. |
| `void detener()` | Detiene en el motor el sonido del handle actual, si hay, y marca el componente como no sonando. |
| `bool isReproduciendo() const` | Devuelve `true` si la última reproducción obtuvo un handle válido y no se detuvo desde el componente. |

### [`Objetos/Componentes/Audio/AudioSource.cpp`](../../FunshiEngineGL/src/Objetos/Componentes/Audio/AudioSource.cpp)

#### Funciones libres e internas

| Función | Descripción |
|---|---|
| `bool siguenBytesDeOtroBloqueLegacy(std::istream & file)` | Al leer un `AudioSource` en el formato binario sin cabecera, inspecciona sin consumirlos los bytes siguientes y devuelve `true` si pertenecen a otro bloque (el marcador de tag `TAG1` o una longitud de 3 a 64 seguida de una mayúscula, como el nombre de otro componente). Restaura siempre la posición del flujo. |

### [`Objetos/Componentes/Audio/Musica.h`](../../FunshiEngineGL/src/Objetos/Componentes/Audio/Musica.h)

#### `class Musica`

Componente reproductor de música: guarda la lista ordenada de rutas de pistas, el volumen, la duración del fundido cruzado, la reproducción automática al entrar en play y si la lista se repite. Entrega la lista al `AudioEngine` inyectado, que pasa de pista en pista con fundido cruzado.

| Función | Descripción |
|---|---|
| `void serializeComponent(std::ostream * file) override` | Escribe el componente en binario: cabecera `MUS1` con versión y longitud de carga, la cantidad de pistas y cada ruta relativa a la raíz de assets del proyecto, el volumen, la duración del fundido y las banderas de reproducción automática y repetición. No hace nada si el flujo no es válido. |
| `void deserializeComponent(std::istream * file) override` | Vacía la lista y lee el componente desde binario, aceptando el formato con cabecera y el formato sin cabecera, y convierte cada ruta a absoluta. Marca `failbit` si la cabecera, la cantidad de pistas o alguna longitud de ruta superan los límites de serialización. |
| `Musica() = default` | Constructor por defecto: lista vacía, volumen 1, fundido de 2 segundos, reproducción automática y repetición activadas, sin motor. |
| `void setMotor(AudioEngine * m)` | Asigna el `AudioEngine` no propietario que usa el componente para reproducir. |
| `AudioEngine * getMotor() const` | Devuelve el `AudioEngine` asignado, o `nullptr` si no hay. |
| `const std::vector<std::string> & getRutas() const` | Devuelve la lista de rutas de pistas en orden de reproducción. |
| `void setRutas(std::vector<std::string> nuevas)` | Reemplaza la lista de rutas de pistas. |
| `void anadirRuta(std::string ruta)` | Agrega `ruta` al final de la lista; ignora rutas vacías. |
| `void quitarRuta(std::size_t indice)` | Quita la pista en `indice`; no hace nada si el índice está fuera de rango. |
| `void moverRuta(std::size_t desde,std::size_t hasta)` | Mueve la pista de la posición `desde` a la posición `hasta`; no hace nada si son iguales o alguno está fuera de rango. |
| `float getVolume() const` | Devuelve el volumen de la música. |
| `void setVolume(float v)` | Asigna el volumen de la música. |
| `float getDuracionFundido() const` | Devuelve la duración en segundos del fundido entre pistas. |
| `void setDuracionFundido(float d)` | Asigna la duración en segundos del fundido entre pistas. |
| `bool isReproduccionAutomatica() const` | Devuelve si la música empieza automáticamente al entrar en play. |
| `void setReproduccionAutomatica(bool b)` | Indica si la música empieza automáticamente al entrar en play. |
| `bool isRepetirLista() const` | Devuelve si al terminar la última pista se vuelve a la primera. |
| `void setRepetirLista(bool b)` | Indica si al terminar la última pista se vuelve a la primera. |
| `void reproducir()` | Entrega al motor la lista completa de pistas con la opción de repetición e inicia la primera con el volumen y el fundido configurados; no hace nada sin motor o con la lista vacía. |
| `void detener()` | Pide al motor detener la música con un fundido de salida de la duración configurada; no hace nada sin motor. |

## Objetos/Componentes/Colliders

Componentes de colisión que se adjuntan a un `GameObject`. La base abstracta `Collider` mantiene el radio, un transform local de desplazamiento, el color del wireframe, los contactos y la forma de Bullet construida bajo demanda; cada derivado (esfera, caja, cápsula, malla, terreno y tilemap) crea su `btCollisionShape` concreta y dibuja su wireframe. `TiposShapeBullet` identifica formas de Bullet sin RTTI.

### [`Objetos/Componentes/Colliders/CapsuleCollider.h`](../../FunshiEngineGL/src/Objetos/Componentes/Colliders/CapsuleCollider.h)

#### `class CapsuleCollider`

Collider con forma de cápsula: un cilindro de `altura` con una semiesfera de `radio` en cada punta, orientado según un eje local X, Y o Z. Crea la forma `btCapsuleShape` correspondiente al eje y serializa altura y eje en un bloque propio tras los datos de `Collider`.

| Función | Descripción |
|---|---|
| `CapsuleCollider(float radio,float altura,Transform * transformOfDadObject,GameObject * owner=nullptr)` | Crea la cápsula con el radio indicado, la altura del cilindro acotada a un mínimo de 0, el transform del padre y el dueño; el eje inicial es Y. |
| `float getAltura() const` | Devuelve la altura del tramo cilíndrico, sin contar las semiesferas. |
| `void setAltura(float altura)` | Asigna la altura del cilindro, acotada a un mínimo de 0, e invalida la forma de colisión si cambió; ignora valores no finitos. |
| `int getEje() const` | Devuelve el eje local de la cápsula (0 = X, 1 = Y, 2 = Z). |
| `void setEje(int eje)` | Asigna el eje local acotado al rango 0 a 2 e invalida la forma de colisión si cambió. |
| `void mediaCaja(float salida[3]) const` | Escribe en `salida` las semidimensiones de la caja local que contiene la cápsula: el radio en los ejes transversales y radio más media altura en el eje de la cápsula. |
| `std::unique_ptr<btCollisionShape> createCollisionShape() override` | Crea una `btCapsuleShapeX`, `btCapsuleShape` o `btCapsuleShapeZ` según el eje, con el radio y la altura actuales. |
| `void dibujarCollider(const float color[4]) override` | Dibuja el wireframe de la cápsula en su transform global con el color dado, o verde si es nulo: los círculos de los extremos del cilindro, el contorno en los dos planos que contienen el eje y las líneas laterales, en un único lote de líneas. |
| `void serializeComponent(std::ostream * fileNamePathContentObject) override` | Escribe los datos de `Collider` y después un bloque propio con marca, versión, altura y eje. |
| `void deserializeComponent(std::istream * fileNamePathContentObject) override` | Lee los datos de `Collider` y luego el bloque propio de la cápsula, aplicando altura y eje con sus setters. Marca `failbit` si la marca o la versión del bloque no son válidas. |

#### `enum CapsuleCollider::Eje`

Eje local de la cápsula: `EjeX` (0), `EjeY` (1) o `EjeZ` (2).

### [`Objetos/Componentes/Colliders/Collider.h`](../../FunshiEngineGL/src/Objetos/Componentes/Colliders/Collider.h)

#### `class Collider`

Componente base abstracto de colisión. Es dueño de su forma de Bullet, creada una sola vez bajo demanda por `createCollisionShape`, de un transform local de desplazamiento respecto del dueño y de un lote de líneas para el wireframe; además guarda el radio, la visibilidad en escena, un color opcional y la lista de colliders en contacto. Los derivados implementan `createCollisionShape` y `dibujarCollider`.

| Función | Descripción |
|---|---|
| `LineBatch & obtenerWireBatch()` | Devuelve el lote de líneas del wireframe, creándolo la primera vez con el backend de render activo; requiere un contexto gráfico vivo. |
| `void serializeComponent(std::ostream * fileNamePathContentObject) override` | Escribe marca y versión (2 si hay color personalizado, 1 si no), la visibilidad en escena, el radio, el transform del padre y el transform local y, en la versión 2, la bandera y los cuatro canales del color. |
| `void deserializeComponent(std::istream * fileNamePathContentObject) override` | Restablece el color y lee los datos escritos por `serializeComponent`, aceptando también el formato sin marca (en ese caso la visibilidad queda en `false`). Marca `failbit` si la versión no es válida y deja deshabilitado el gizmo del transform local. |
| `virtual std::unique_ptr<btCollisionShape> createCollisionShape() = 0` | Método virtual puro: cada derivado construye y devuelve su forma de Bullet concreta. |
| `Collider(float radio,Transform * transformOfDadObject,GameObject * owner=nullptr)` | Guarda el radio, el transform del padre y el dueño, crea un transform local identidad con el gizmo deshabilitado y deja el color por defecto verde. |
| `virtual void setRadio(float radio)` | Asigna el radio e invalida la forma de colisión si es positivo y distinto del actual; en otro caso no hace nada. |
| `virtual float getRadio()` | Devuelve el radio del collider. |
| `Transform * getDadTransform()` | Devuelve el transform del objeto padre recibido en la construcción (no propietario). |
| `Transform * getTransform()` | Devuelve el transform local de desplazamiento del collider, del que es dueño. |
| `GameObject * getOwner() const` | Devuelve el `GameObject` dueño (no propietario), o `nullptr` si no tiene. |
| `bool estaVisibleEnEscena() const` | Devuelve si el wireframe del collider se muestra en la escena. |
| `void setVisibleEnEscena(bool visible)` | Indica si el wireframe del collider se muestra en la escena. |
| `bool tieneColorPersonalizado() const` | Devuelve si el collider usa un color de wireframe personalizado. |
| `void setColorPersonalizado(bool activo)` | Activa o desactiva el uso del color de wireframe personalizado. |
| `const float * getColor() const` | Devuelve un puntero de solo lectura a los cuatro canales RGBA del color del wireframe. |
| `float * getColor()` | Devuelve un puntero modificable a los cuatro canales RGBA del color del wireframe. |
| `void setColor(float r,float g,float b,float a=1.0f)` | Asigna el color RGBA del wireframe con cada canal acotado a 0 a 1; un canal no finito conserva su valor anterior. |
| `void restablecerColor()` | Desactiva el color personalizado y vuelve al verde opaco por defecto. |
| `void registrarContacto(Collider * otro)` | Agrega `otro` a la lista de contactos si no es nulo, no es este mismo collider y no estaba ya registrado. |
| `void limpiarContactos()` | Vacía la lista de contactos. |
| `void olvidarContacto(const Collider * otro)` | Quita `otro` de la lista de contactos, por ejemplo cuando sale del mundo de física. |
| `std::size_t cantidadContactos() const` | Devuelve la cantidad de colliders en contacto. |
| `Collider * contactoEnIndice(std::size_t indice) const` | Devuelve el collider en contacto de la posición `indice`, o `nullptr` si está fuera de rango. |
| `Transform getGlobalTransform() const` | Devuelve por valor el transform global del collider: la matriz global del dueño multiplicada por el transform local; sin dueño usa el transform del padre y, sin ninguno de los dos, devuelve una copia del transform local. El global del dueño se pide en cada consulta; la composición pasa por `componerConPadre`, que reutiliza el resultado si nada cambió. |
| `Transform componerConPadre(int camino,Transform * padre) const` | Compone `padre` con el transform local y descompone la matriz sobre un `Transform` nuevo (si no es finita queda el valor por defecto). Si el camino y los 10 valores del padre y del local son, bit a bit, los de la consulta anterior, devuelve la copia guardada sin recalcular. |
| `btCollisionShape * getCollisionShape()` | Devuelve la forma de Bullet (no propietario), creándola con `createCollisionShape` la primera vez; si el derivado devuelve `nullptr`, usa una `btSphereShape` del radio actual. La forma vive mientras exista el collider o hasta que se invalide. |
| `void invalidateCollisionShape()` | Destruye la forma de Bullet en caché para que se reconstruya en el siguiente `getCollisionShape`; quien tenga un cuerpo rígido con esa forma debe reconstruirlo. |
| `virtual void dibujarCollider(const float color[4]) = 0` | Método virtual puro: cada derivado dibuja su wireframe con el color RGBA dado, o el verde por defecto si es nulo. |
| `virtual bool soloEstatico() const` | Devuelve si la forma solo admite un cuerpo estático (el `RigidBody` la simula con masa 0); en la base devuelve `false`. |
| `virtual bool isCollision(Collider * other)` | Devuelve `true` si la distancia entre las posiciones globales de ambos colliders es menor que la suma de sus radios; devuelve `false` si `other` es nulo. |
| `~Collider() = default` | Destructor virtual por defecto, definido en el `.cpp` para destruir el lote de líneas del wireframe, la forma de Bullet y el transform local. |

#### `struct Collider::MemoTransformGlobal`

Último transform global compuesto por el collider: si es válido, el camino usado (dueño o transform del padre), los 10 valores del padre y del transform local en ese cálculo y el resultado.

### [`Objetos/Componentes/Colliders/Collider.cpp`](../../FunshiEngineGL/src/Objetos/Componentes/Colliders/Collider.cpp)

#### Funciones libres e internas

| Función | Descripción |
|---|---|
| `float acotarCanalColor(float v,float defecto)` | Devuelve `v` acotado al rango 0 a 1, o `defecto` si `v` no es finito. |
| `void capturarTransform10(Transform * t,float out[10])` | Copia en `out` los 10 valores que lee `buildMatrixFromTransform`: traslación (3), rotación como ángulo y eje (4) y escala (3). |

### [`Objetos/Componentes/Colliders/CubeCollider.h`](../../FunshiEngineGL/src/Objetos/Componentes/Colliders/CubeCollider.h)

#### `class CubeCollider`

Collider con forma de caja orientada, definida por tres semidimensiones; el radio de la base se mantiene igual a la mayor de ellas. Crea una `btBoxShape`.

| Función | Descripción |
|---|---|
| `void serializeComponent(std::ostream * file) override` | Escribe una marca de cuatro bytes, los datos de `Collider` y las tres semidimensiones; no hace nada si el flujo no es válido. |
| `void deserializeComponent(std::istream * file) override` | Lee los datos de `Collider` y, si el bloque empieza con la marca de la caja, las tres semidimensiones; sin marca, usa el radio como semidimensión en los tres ejes. |
| `CubeCollider(float radio,Transform * transformOfDadObject,GameObject * owner=nullptr)` | Crea un cubo cuyas tres semidimensiones son iguales a `radio`. |
| `CubeCollider(float hx,float hy,float hz,Transform * transformOfDadObject,GameObject * owner=nullptr)` | Crea una caja con las semidimensiones dadas (0,5 para las no positivas) y un radio igual a la mayor de ellas, con un mínimo de 0,01. |
| `void setRadio(float radio) override` | Si `r` es positivo, lo asigna como radio y como semidimensión en los tres ejes e invalida la forma de colisión. |
| `void setHalfExtents(float hx,float hy,float hz)` | Asigna las semidimensiones positivas (ignora las no positivas), actualiza el radio a la mayor de ellas e invalida la forma de colisión. |
| `const float * getHalfExtents() const` | Devuelve un puntero a las tres semidimensiones de la caja. |
| `std::unique_ptr<btCollisionShape> createCollisionShape() override` | Crea una `btBoxShape` con las semidimensiones actuales. |
| `void dibujarCollider(const float color[4]) override` | Dibuja las aristas de la caja en su transform global con el color dado, o verde si es nulo, en un único lote de líneas. |

### [`Objetos/Componentes/Colliders/EsfereCollider.h`](../../FunshiEngineGL/src/Objetos/Componentes/Colliders/EsfereCollider.h)

#### `class EsfereCollider`

Collider esférico definido solo por el radio. Crea una `btSphereShape`.

| Función | Descripción |
|---|---|
| `EsfereCollider(float radio,Transform * transformOfDadObject,GameObject * owner=nullptr)` | Crea la esfera con el radio, el transform del padre y el dueño indicados. |
| `std::unique_ptr<btCollisionShape> createCollisionShape() override` | Crea una `btSphereShape` con el radio actual. |
| `void dibujarCollider(const float color[4]) override` | Dibuja el wireframe de la esfera en su transform global con el color dado, o verde si es nulo: 8 meridianos y 4 paralelos en un único lote de líneas. |

### [`Objetos/Componentes/Colliders/MallaCollider.h`](../../FunshiEngineGL/src/Objetos/Componentes/Colliders/MallaCollider.h)

#### `class MallaCollider`

Collider derivado de la malla del componente `Model` del dueño. En modo convexo crea un casco convexo de los vértices; en modo cóncavo crea una `btBvhTriangleMeshShape` sobre una malla de triángulos propia, que solo admite cuerpos estáticos.

| Función | Descripción |
|---|---|
| `void serializeComponent(std::ostream * file) override` | Si la malla es cóncava escribe una marca de cuatro bytes y la bandera cóncava; después escribe los datos de `Collider`. No hace nada si el flujo no es válido. |
| `void deserializeComponent(std::istream * file) override` | Lee la bandera cóncava si el bloque empieza con la marca (si no, queda convexa), luego los datos de `Collider`, y descarta la forma y la malla de triángulos para que se reconstruyan. |
| `MallaCollider(float radio,Transform * transformOfDadObject,GameObject * owner=nullptr)` | Crea el collider de malla en modo convexo con el radio, el transform del padre y el dueño indicados. |
| `bool esConcava() const` | Devuelve `true` si la forma se construye como malla de triángulos cóncava. |
| `void setConcava(bool concava)` | Cambia entre modo cóncavo y convexo y, si cambió, descarta la forma y la malla de triángulos. |
| `bool soloEstatico() const override` | Devuelve `true` en modo cóncavo, porque Bullet no simula mallas de triángulos en cuerpos dinámicos. |
| `std::unique_ptr<btCollisionShape> createCollisionShape() override` | Construye la forma a partir del `Model` del dueño: en modo cóncavo, una `btBvhTriangleMeshShape` con los triángulos no degenerados de la malla; en modo convexo, un casco convexo de los vértices, simplificado según la configuración de rendimiento. Devuelve `nullptr` sin dueño, sin modelo o sin triángulos válidos. |
| `~MallaCollider()` | Libera la forma de colisión antes que la malla de triángulos que esa forma referencia. |
| `void dibujarCollider(const float color[4]) override` | Dibuja en su transform global, con el color dado o verde, la polilínea cerrada de los puntos del casco convexo; si la forma no es un casco, dibuja la caja envolvente del modelo o, sin ella, una caja del tamaño del radio. Las líneas del casco se conservan entre dibujos y se arman de nuevo solo cuando se rehace la forma o cambia el color; la caja se arma en cada dibujo. |
| `const LineBuilder * lineasDepuracion() const` | Devuelve las líneas del wireframe armadas en el último `dibujarCollider`, o `nullptr` si todavía no se dibujó. |

### [`Objetos/Componentes/Colliders/TerrenoCollider.h`](../../FunshiEngineGL/src/Objetos/Componentes/Colliders/TerrenoCollider.h)

#### `class TerrenoCollider`

Collider del componente `Terreno` del mismo objeto: construye con `FormaFisicaTerreno` una forma compuesta dividida en bloques simplificados, sin colisión en las celdas con huecos, y la mantiene al día con las revisiones de alturas y huecos. Solo admite cuerpos estáticos.

| Función | Descripción |
|---|---|
| `TerrenoCollider(float radio,Transform * transformOfDadObject,GameObject * owner=nullptr)` | Crea el collider con el radio, el transform del padre y el dueño indicados y un `FormaFisicaTerreno` vacío. |
| `std::unique_ptr<btCollisionShape> createCollisionShape() override` | Construye la forma compuesta por bloques a partir de los datos del terreno, con celdas simplificadas, y guarda las revisiones de alturas y huecos usadas; sin terreno o sin datos devuelve una `btCompoundShape` vacía. |
| `void dibujarCollider(const float color[4]) override` | Dibuja en su transform global una caja por bloque de colisión, con la altura mínima y máxima del bloque, con el color dado o verde. Las cajas se recalculan solo cuando cambia la revisión de alturas. |
| `bool soloEstatico() const override` | Devuelve siempre `true`: el terreno solo puede ser un cuerpo estático. |
| `~TerrenoCollider() = default` | Destructor por defecto, definido en el `.cpp` donde `FormaFisicaTerreno` es un tipo completo. |
| `Sincronizacion sincronizar()` | Compara las revisiones de alturas y huecos del terreno con las usadas y, si cambiaron, reconstruye solo los bloques de la región modificada. Devuelve `AlDia` si no hay cambios o no hay forma, `Region` si reconstruyó bloques y `Completa` si la región no se puede determinar y hay que recrear la forma. |
| `const FormaFisicaTerreno * forma() const` | Devuelve el `FormaFisicaTerreno` que construye los bloques de la forma. |

#### `enum TerrenoCollider::Sincronizacion`

Resultado de `TerrenoCollider::sincronizar`: `AlDia` (sin cambios), `Region` (se rehicieron los bloques afectados en la misma forma y el cuerpo debe volver a entrar al mundo) o `Completa` (hay que recrear la forma).

#### `struct TerrenoCollider::CajaBloque`

Caja en caché de un bloque de colisión del terreno para el wireframe: centro y semidimensiones.

### [`Objetos/Componentes/Colliders/TerrenoCollider.cpp`](../../FunshiEngineGL/src/Objetos/Componentes/Colliders/TerrenoCollider.cpp)

#### Funciones libres e internas

| Función | Descripción |
|---|---|
| `const Terreno * terrenoDe(GameObject * owner)` | Devuelve el componente `Terreno` de `owner`, o `nullptr` si `owner` es nulo o no lo tiene. |

### [`Objetos/Componentes/Colliders/TilemapCollider.h`](../../FunshiEngineGL/src/Objetos/Componentes/Colliders/TilemapCollider.h)

#### `class TilemapCollider`

Collider del componente `Tilemap` del dueño: arma una forma compuesta con cajas finas para los tiles de caja completa y rectángulo y con cascos convexos extruidos para los polígonos. `sincronizar` invalida la forma cuando cambia la revisión del tilemap.

| Función | Descripción |
|---|---|
| `TilemapCollider(float radio,Transform * transformOfDadObject,GameObject * owner=nullptr)` | Crea el collider con el radio, el transform del padre y el dueño indicados. Suma la instancia a los `TilemapCollider` vivos. |
| `~TilemapCollider() override` | Descuenta la instancia de los `TilemapCollider` vivos. |
| `static int instanciasVivas()` | Devuelve la cantidad de `TilemapCollider` vivos en el proceso; con 0, `EditorController::sincronizarTilemaps` no recorre la escena. |
| `std::unique_ptr<btCollisionShape> createCollisionShape() override` | Crea una forma compuesta con una `btBoxShape` de media profundidad 0,5 por cada caja y un `btConvexHullShape` extruido por cada polígono del tilemap, y guarda la revisión usada; sin tilemap devuelve el compuesto vacío. |
| `void dibujarCollider(const float color[4]) override` | Dibuja en su transform global, con el color dado o verde, las aristas de cada caja y de cada polígono extruido del tilemap; no hace nada sin dueño o sin tilemap. Las líneas se conservan entre dibujos y se arman de nuevo solo cuando cambian el tilemap, su revisión o el color. |
| `const LineBuilder * lineasDepuracion() const` | Devuelve las líneas del wireframe armadas en el último `dibujarCollider`, o `nullptr` si todavía no se dibujó. |
| `bool sincronizar()` | Si la revisión del tilemap cambió desde la última construcción, invalida la forma de colisión y devuelve `true`; si no, devuelve `false`. |

### [`Objetos/Componentes/Colliders/TilemapCollider.cpp`](../../FunshiEngineGL/src/Objetos/Componentes/Colliders/TilemapCollider.cpp)

#### `struct (anónimo)::Tramo`

Caja de colisión en el espacio local del tilemap: un tramo horizontal de tiles completos fusionados o el rectángulo de un tile, con centro, semidimensiones en X e Y y rotación sobre Z.

#### `struct (anónimo)::PoligonoLocal`

Polígono de colisión de un tile transformado al espacio local del tilemap: sus vértices 2D y la coordenada Z de la capa, para extruirlo en profundidad.

#### `struct (anónimo)::FormasTilemap`

Conjunto de formas recolectadas de un tilemap: las cajas (`Tramo`) y los polígonos (`PoligonoLocal`).

#### `class (anónimo)::CompoundTilemapShape`

`btCompoundShape` que es dueña de sus formas hijas (cajas y cascos convexos) y las libera al destruirse.

| Función | Descripción |
|---|---|
| `void agregarForma(const btTransform & transformada,std::unique_ptr<btCollisionShape> hija)` | Agrega `hija` como forma hija con la transformación indicada y toma su propiedad; ignora punteros nulos. |
| `~CompoundTilemapShape() override` | Quita todas las formas hijas del compuesto y luego las libera. |

#### Funciones libres e internas

| Función | Descripción |
|---|---|
| `FormasTilemap recolectarFormas(const Tilemap & tilemap)` | Recorre las capas con colisión del tilemap aplicando su posición, rotación y escala, y devuelve las cajas (fusionando en tramos los tiles de caja completa contiguos de cada fila y agregando los rectángulos) y los polígonos de los tiles. Devuelve un conjunto vacío si el tileset no es válido. |
| `void armarLineasFormas(const Tilemap & tilemap,const float trazo[4],LineBuilder & builder)` | Vacía `builder` y le agrega, con el color `trazo`, las aristas de las formas de colisión del tilemap en su espacio local: cada caja como prisma de 12 aristas rotado en Z y cada polígono extruido en Z con sus aristas superiores, inferiores y verticales. |

### [`Objetos/Componentes/Colliders/TiposShapeBullet.h`](../../FunshiEngineGL/src/Objetos/Componentes/Colliders/TiposShapeBullet.h)

#### Funciones libres e internas

| Función | Descripción |
|---|---|
| `inline btCompoundShape * comoCompuesta(btCollisionShape * shape)` | Devuelve `shape` convertida a `btCompoundShape` si su tipo de Bullet es compuesto, o `nullptr` si es nula o de otro tipo; no usa RTTI. |
| `inline btBoxShape * comoCaja(btCollisionShape * shape)` | Devuelve `shape` convertida a `btBoxShape` si su tipo de Bullet es caja, o `nullptr` si es nula o de otro tipo; no usa RTTI. |
| `inline btConvexHullShape * comoCascoConvexo(btCollisionShape * shape)` | Devuelve `shape` convertida a `btConvexHullShape` si su tipo de Bullet es casco convexo, o `nullptr` si es nula o de otro tipo; no usa RTTI. |

## Objetos/Componentes/Efectos

Componentes de efectos visuales y de animación que se agregan a un `GameObject`: animación esquelética con skinning (`AnimadorEsqueletico`), animación de `Transform` por clips (`AnimadorTransform`), emisión de partículas (`EmisorParticulas`), postproceso de pantalla (`EfectoPantalla`) y anclaje de objetos a huesos (`SocketHueso`). Cada componente se serializa en binario dentro de la escena y guarda sus rutas relativas a la raíz de assets.

### [`Objetos/Componentes/Efectos/AnimadorEsqueletico.h`](../../FunshiEngineGL/src/Objetos/Componentes/Efectos/AnimadorEsqueletico.h)

#### `class RitmoFueraDeCamara`

Acumula el tiempo transcurrido de un animador y decide cuándo evaluarlo según si fue dibujado y el modo `ConfigRendimiento::AnimacionFueraDeCamara`: siempre si es visible o el modo es `Normal`, cada 4 cuadros en `Reducir` y nunca en `Pausar` mientras no se vea.

| Función | Descripción |
|---|---|
| `float paso(bool visto,float deltaTime,ConfigRendimiento::AnimacionFueraDeCamara modo)` | Suma `deltaTime` al tiempo acumulado y lo devuelve completo si corresponde evaluar en este cuadro (visible, modo `Normal` o cada 4 cuadros en `Reducir`); si no, devuelve -1. |
| `float tomar()` | Devuelve el tiempo acumulado y reinicia a cero el acumulador y el contador de cuadros sin ver. |

#### `class AnimadorEsqueletico`

Componente de animación esquelética: reproduce los clips del `DatosEsqueleto` de la `Mesh` del `Model` hermano y calcula cada cuadro las matrices de huesos que usan `MeshRenderer` y la pasada de sombras. Soporta velocidad, bucle, mezcla entre clips, máquina de estados desde un `.animgraph.json`, ignorar el movimiento del hueso raíz, ocultar huesos en cámara y reducir la evaluación fuera de cámara.

| Función | Descripción |
|---|---|
| `AnimadorEsqueletico()` | Constructor por defecto: velocidad 1, bucle activo, reproduciendo, mezcla de 0.2 s y sin clip ni grafo. |
| `const std::string & clipActivo() const` | Devuelve el nombre del clip activo (vacío significa el primer clip del esqueleto). |
| `void setClipActivo(const std::string & nombre)` | Cambia el clip activo sin mezcla y reinicia el tiempo; no hace nada si el nombre es el mismo. |
| `void reproducirClip(const std::string & nombre,float duracionBlend=-1.0f,bool bucle=true)` | Cambia al clip `nombre` con el bucle indicado, reinicia el tiempo y activa la reproducción. Si hay una pose previa y el clip cambia, inicia una mezcla de `duracionBlend` segundos (la duración por defecto si es negativa, máximo 10). |
| `float velocidad() const` | Devuelve el multiplicador de velocidad de reproducción. |
| `void setVelocidad(float velocidad)` | Asigna la velocidad de reproducción acotada a [0, 100]; ignora valores no finitos. |
| `bool bucle() const` | Devuelve `true` si el clip activo se repite en bucle. |
| `void setBucle(bool bucle)` | Activa o desactiva la repetición en bucle del clip activo. |
| `bool reproduciendo() const` | Devuelve `true` si el animador avanza el tiempo. |
| `void setReproduciendo(bool reproduciendo)` | Inicia o detiene el avance del tiempo de animación. |
| `float duracionBlend() const` | Devuelve la duración por defecto, en segundos, de la mezcla entre clips. |
| `void setDuracionBlend(float segundos)` | Asigna la duración por defecto de la mezcla acotada a [0, 10] segundos; ignora valores no finitos. |
| `bool ignorarRootMotion() const` | Devuelve `true` si se descarta la traslación del hueso raíz al evaluar la pose. |
| `void setIgnorarRootMotion(bool ignorar)` | Activa o desactiva el descarte de la traslación del hueso raíz y fuerza la evaluación en el siguiente cuadro. |
| `const std::vector<std::string> & huesosOcultos() const` | Devuelve la lista de nombres de huesos que se ocultan, junto con sus descendientes, en la pasada de cámara. |
| `std::string huesosOcultosTexto() const` | Devuelve los huesos ocultos unidos con comas. |
| `void setHuesosOcultos(const std::string & listaComas)` | Reemplaza la lista de huesos ocultos a partir de un texto separado por comas o punto y coma, recortando espacios y omitiendo vacíos y repetidos; fuerza la evaluación en el siguiente cuadro. |
| `void setHuesosOcultos(std::vector<std::string> lista)` | Reemplaza la lista de huesos ocultos con los nombres dados, recortando espacios y omitiendo vacíos y repetidos; fuerza la evaluación en el siguiente cuadro. |
| `bool ocultarHuesosEnSombras() const` | Devuelve `true` si los huesos ocultos también se ocultan en la pasada de sombras. |
| `void setOcultarHuesosEnSombras(bool ocultar)` | Indica si los huesos ocultos se ocultan también en las sombras y fuerza la evaluación en el siguiente cuadro. |
| `float tiempoActual() const` | Devuelve el tiempo de reproducción del clip activo en segundos. |
| `void reiniciar()` | Pone el tiempo en 0, cancela la mezcla en curso y borra la marca de clip finalizado. |
| `const std::string & rutaGrafoEstado() const` | Devuelve la ruta del grafo de estados de animación (`.animgraph.json`), vacía si no se usa. |
| `void setRutaGrafoEstado(const std::string & ruta)` | Asigna la ruta del grafo de estados y lo recarga desde disco con `recargarGrafoEstado`. |
| `void setGrafoEnMemoria(std::shared_ptr<const GrafoAnimacion> grafo)` | Usa el grafo dado sin leer disco: reinicia la máquina de estados con él y aplica su estado inicial sin mezcla. |
| `const std::shared_ptr<const GrafoAnimacion> & grafo() const` | Devuelve el grafo de estados cargado, o un puntero nulo si no hay. |
| `const std::string & errorGrafo() const` | Devuelve el motivo del último fallo al cargar el grafo, o una cadena vacía. |
| `void recargarGrafoEstado()` | Descarta el grafo actual y, si hay ruta, lo carga desde el JSON absolutizado; en éxito reinicia la máquina y aplica el estado inicial, y en error guarda el motivo en `errorGrafo` y deja la máquina sin grafo. |
| `MaquinaEstadosAnimacion & maquinaEstados()` | Devuelve una referencia modificable a la máquina de estados de animación. |
| `const MaquinaEstadosAnimacion & maquinaEstados() const` | Devuelve una referencia constante a la máquina de estados de animación. |
| `void setParamBool(const std::string & nombre,bool valor)` | Asigna un parámetro booleano de la máquina de estados. |
| `void setParamInt(const std::string & nombre,int valor)` | Asigna un parámetro entero de la máquina de estados. |
| `void setParamFloat(const std::string & nombre,float valor)` | Asigna un parámetro de punto flotante de la máquina de estados. |
| `void dispararTrigger(const std::string & nombre)` | Dispara un trigger de la máquina de estados. |
| `std::string nombreEstadoActual() const` | Devuelve el nombre del estado actual de la máquina de estados. |
| `const std::vector<glm::mat4> & matricesHuesos() const` | Devuelve las matrices finales de skinning del cuadro para la pasada de cámara, con los huesos ocultos colapsados a escala cero. |
| `const std::vector<glm::mat4> & matricesHuesosSombras() const` | Devuelve las matrices de skinning para la pasada de sombras: las completas (sin ocultar huesos) salvo que `ocultarHuesosEnSombras` esté activo o no existan. |
| `bool tienePoseValida() const` | Devuelve `true` si ya hay matrices de huesos evaluadas. |
| `bool obtenerMatrizHueso(const std::string & nombreHueso,glm::mat4 & outMatrizModelo) const` | Escribe en `outMatrizModelo` la transformación global (espacio del modelo, sin matriz de offset) del hueso indicado en la última evaluación. Devuelve `false` si el nombre está vacío, no existe o aún no hay pose. |
| `void marcarDibujado() const` | Marca que la malla animada se dibujó en este cuadro, para que la siguiente actualización la considere visible. |
| `void evaluar(const DatosEsqueleto & esqueleto,float deltaTime)` | Avanza la máquina de estados y el tiempo del clip (con bucle o fin de clip), evalúa la pose con `EvaluadorEsqueleto`, mezclando con el clip anterior si hay transición, y genera las matrices completas y las de cámara con los huesos ocultos y sus descendientes colapsados en su pivote. No conserva datos derivados del esqueleto entre llamadas. |
| `void evaluar(const std::shared_ptr<const DatosEsqueleto> & esqueleto,float deltaTime)` | Igual que la versión con referencia, pero conserva entre llamadas los datos derivados del esqueleto (canal de cada nodo por clip, orden de las claves, nodo raíz, índice del clip, mapa de huesos y máscara de huesos ocultos) mientras se evalúe el mismo objeto, que no debe modificarse mientras tanto. Con otro esqueleto, o si el anterior se destruyó, los vuelve a calcular; con un puntero nulo no hace nada. |
| `void onLoaded(GameObject & owner) override` | Al cargar la escena recarga el grafo de estados si hay una ruta configurada. |
| `void onUpdate(GameObject & owner,float deltaTime) override` | Obtiene la malla del `Model` del dueño y, si tiene skinning, pide a `RitmoFueraDeCamara` el tiempo a evaluar según si se dibujó y la configuración de calidad; si corresponde, llama a `evaluar`. Le pasa el esqueleto compartido de la malla, de modo que los datos derivados se conservan entre cuadros. |
| `void serializeComponent(std::ostream * file) override` | Escribe en binario el marcador del componente, velocidad, duración de mezcla, bucle, reproducción, clip activo, ruta relativa del grafo, las opciones de root motion y de sombras y la lista de huesos ocultos. |
| `void deserializeComponent(std::istream * file) override` | Lee los datos del componente si reconoce alguno de sus marcadores de formato (`V1`, `V2` o `V3`); si no, rebobina el flujo y deja los valores por defecto. Acota cadenas demasiado largas, saltándolas, y al terminar reinicia el tiempo. |
| `int resolverIndiceClip(const DatosEsqueleto & esqueleto,const std::string & nombre) const` | Devuelve el índice del clip con ese nombre en el esqueleto, 0 si el nombre está vacío o no se encuentra, y -1 si el esqueleto no tiene clips. |
| `void aplicarEstadoActual(float blendOverride=-1.0f)` | Aplica el estado actual de la máquina: asigna su velocidad y reproduce su clip con su bucle, usando `blendOverride` como duración de mezcla si no es negativo o la del estado en otro caso. |
| `int indiceClipCacheado(const DatosEsqueleto & esqueleto,const std::string & nombre,IndiceClipCacheado & cache) const` | Devuelve el índice del clip con ese nombre usando `cache` si guarda el mismo nombre; si no, lo resuelve con `resolverIndiceClip` y lo guarda. |
| `void evaluarEsqueleto(const DatosEsqueleto & esqueleto,float deltaTime,bool conservar)` | Avanza la máquina de estados y el tiempo del clip, evalúa la pose y aplica la máscara de huesos ocultos. Con `conservar` usa y completa los datos derivados del esqueleto conservado; sin él los calcula en cada llamada. |
| `void calcularMascaraOcultos(const DatosEsqueleto & esqueleto)` | Marca en la máscara de nodos ocultos los nodos cuyo nombre está en la lista de huesos ocultos y sus descendientes. |
| `void olvidarEsqueleto()` | Descarta el esqueleto conservado y sus datos derivados: cache del evaluador, índices de clip, mapa de huesos y máscara. |

#### `struct AnimadorEsqueletico::IndiceClipCacheado`

Índice de clip resuelto para un nombre sobre el esqueleto conservado, con el nombre y si es válido.

### [`Objetos/Componentes/Efectos/AnimadorEsqueletico.cpp`](../../FunshiEngineGL/src/Objetos/Componentes/Efectos/AnimadorEsqueletico.cpp)

#### Funciones libres e internas

| Función | Descripción |
|---|---|
| `std::string recortarEspacios(const std::string & s)` | Devuelve una copia de la cadena sin los espacios en blanco iniciales ni finales. |

### [`Objetos/Componentes/Efectos/AnimadorTransform.h`](../../FunshiEngineGL/src/Objetos/Componentes/Efectos/AnimadorTransform.h)

#### `class AnimadorTransform`

Componente que reproduce un `ClipAnimacion` (`.anim.json`) interpolando posición, rotación y escala sobre el `Transform` del objeto en cada cuadro de juego, con velocidad, bucle y una máquina de estados opcional (`.animgraph.json`). El clip cargado y el tiempo no se serializan; el clip se vuelve a leer al cargar la escena.

| Función | Descripción |
|---|---|
| `AnimadorTransform()` | Constructor por defecto: velocidad 1, bucle activo, reproduciendo y sin clip ni grafo. |
| `const std::string & rutaClip() const` | Devuelve la ruta del clip JSON. |
| `void setRutaClip(const std::string & ruta)` | Asigna la ruta del clip, reinicia el tiempo y recarga el clip desde disco; si falla, el motivo queda en `errorClip`. |
| `void setClipEnMemoria(std::shared_ptr<const ClipAnimacion> clip)` | Usa el clip dado sin leer disco, reinicia el tiempo, borra el error y toma el bucle del clip. |
| `const std::shared_ptr<const ClipAnimacion> & clip() const` | Devuelve el clip cargado, o un puntero nulo si no hay. |
| `const std::string & errorClip() const` | Devuelve el motivo del último fallo al cargar el clip, o una cadena vacía. |
| `float velocidad() const` | Devuelve el multiplicador de velocidad de reproducción. |
| `void setVelocidad(float velocidad)` | Asigna la velocidad de reproducción acotada a [0, 100]; ignora valores no finitos. |
| `bool bucle() const` | Devuelve `true` si el clip se repite en bucle. |
| `void setBucle(bool bucle)` | Activa o desactiva la repetición en bucle. |
| `bool reproduciendo() const` | Devuelve `true` si el animador avanza el tiempo. |
| `void setReproduciendo(bool reproduciendo)` | Inicia o detiene el avance del tiempo. |
| `float tiempoActual() const` | Devuelve el tiempo de reproducción en segundos. |
| `void setTiempoActual(float tiempo)` | Asigna el tiempo de reproducción acotado entre 0 y la duración del clip; los valores no finitos o negativos se toman como 0. |
| `float duracion() const` | Devuelve la duración del clip en segundos, o 0 si no hay clip. |
| `void reiniciar()` | Pone el tiempo en 0 y borra la marca de clip finalizado. |
| `const std::string & rutaGrafoEstado() const` | Devuelve la ruta del grafo de estados, vacía si no se usa. |
| `void setRutaGrafoEstado(const std::string & ruta)` | Asigna la ruta del grafo de estados y lo recarga desde disco. |
| `void setGrafoEnMemoria(std::shared_ptr<const GrafoAnimacion> grafo)` | Usa el grafo dado sin leer disco: reinicia la máquina de estados con él y aplica su estado inicial. |
| `const std::shared_ptr<const GrafoAnimacion> & grafo() const` | Devuelve el grafo de estados cargado, o un puntero nulo si no hay. |
| `const std::string & errorGrafo() const` | Devuelve el motivo del último fallo al cargar el grafo, o una cadena vacía. |
| `void recargarGrafoEstado()` | Descarta el grafo actual y, si hay ruta, lo carga desde el JSON absolutizado; en éxito reinicia la máquina y aplica el estado inicial, y en error guarda el motivo y deja la máquina sin grafo. |
| `MaquinaEstadosAnimacion & maquinaEstados()` | Devuelve una referencia modificable a la máquina de estados de animación. |
| `const MaquinaEstadosAnimacion & maquinaEstados() const` | Devuelve una referencia constante a la máquina de estados de animación. |
| `void setParamBool(const std::string & nombre,bool valor)` | Asigna un parámetro booleano de la máquina de estados. |
| `void setParamInt(const std::string & nombre,int valor)` | Asigna un parámetro entero de la máquina de estados. |
| `void setParamFloat(const std::string & nombre,float valor)` | Asigna un parámetro de punto flotante de la máquina de estados. |
| `void dispararTrigger(const std::string & nombre)` | Dispara un trigger de la máquina de estados. |
| `std::string nombreEstadoActual() const` | Devuelve el nombre del estado actual de la máquina de estados. |
| `void aplicarPoseActual(GameObject & owner) const` | Evalúa el clip en el tiempo actual y aplica al `Transform` del objeto la posición, rotación y escala que defina la pose, sin avanzar el tiempo; si cambió posición o rotación, sincroniza el `RigidBody` con la física. |
| `void onUpdate(GameObject & owner,float deltaTime) override` | Evalúa las transiciones de la máquina de estados, avanza el tiempo según la velocidad (en bucle o hasta el final, marcando el clip como finalizado) y aplica la pose al `Transform`. |
| `void serializeComponent(std::ostream * file) override` | Escribe en binario el marcador del componente, la velocidad, el bucle, la reproducción y las rutas relativas del clip y del grafo. |
| `void deserializeComponent(std::istream * file) override` | Lee velocidad, bucle, reproducción, ruta del clip y, con el marcador `V2`, la ruta del grafo; si no reconoce el marcador rebobina el flujo y deja los valores por defecto. Reinicia el tiempo sin cargar el clip. |
| `void onLoaded(GameObject & owner) override` | Al cargar la escena recarga el grafo de estados si hay ruta; si no, recarga el clip. |
| `void recargarClip()` | Descarta el clip y, si hay ruta, lo carga desde el JSON absolutizado; si falla guarda el motivo en `errorClip`. |
| `void aplicarEstadoActual()` | Aplica el estado actual de la máquina: toma su velocidad y bucle, reinicia el tiempo y la reproducción y, si el estado indica otro clip o aún no hay clip cargado, lo carga. |

### [`Objetos/Componentes/Efectos/AnimadorTransform.cpp`](../../FunshiEngineGL/src/Objetos/Componentes/Efectos/AnimadorTransform.cpp)

#### Funciones libres e internas

| Función | Descripción |
|---|---|
| `void escribirPath(std::ostream * file,const std::string & path)` | Escribe la longitud de la cadena como `uint32` seguida de sus bytes. |
| `void leerPath(std::istream * file,std::string & path)` | Lee una cadena con prefijo de longitud `uint32`; si supera 4096 bytes la salta y deja `path` vacío. |

### [`Objetos/Componentes/Efectos/EfectoPantalla.h`](../../FunshiEngineGL/src/Objetos/Componentes/Efectos/EfectoPantalla.h)

#### `class EfectoPantalla`

Componente de postproceso con un shader del proyecto, fijo en una cámara o limitado a una zona (caja o esfera) del mundo. Sus datos son un `funshi::escena::EfectoPantalla`, serializado por la biblioteca de escena, y guarda en tiempo de juego el peso de mezcla y el tiempo visible.

| Función | Descripción |
|---|---|
| `const funshi::escena::EfectoPantalla & datos() const` | Devuelve una referencia constante a los datos del efecto. |
| `funshi::escena::EfectoPantalla & datos()` | Devuelve una referencia modificable a los datos del efecto. |
| `void fijarDatos(const funshi::escena::EfectoPantalla & datos)` | Reemplaza los datos del efecto. |
| `void serializeComponent(std::ostream * file) override` | Escribe una copia de los datos con rutas relativas usando el formato de `funshi::escena` y `AdaptadorFlujo`. |
| `void deserializeComponent(std::istream * file) override` | Lee los datos con `AdaptadorFlujo`, absolutiza sus rutas y reinicia el peso y el tiempo visible; si el bloque es ilegible lo informa por `std::cerr` y usa valores por defecto. |

### [`Objetos/Componentes/Efectos/EfectoPantalla.cpp`](../../FunshiEngineGL/src/Objetos/Componentes/Efectos/EfectoPantalla.cpp)

#### Funciones libres e internas

| Función | Descripción |
|---|---|
| `void rutasParaGuardar(Datos & d)` | Convierte a rutas relativas a la raíz de assets la ruta del shader y las de los parámetros de tipo textura. |
| `void rutasAlCargar(Datos & d)` | Convierte a rutas absolutas la ruta del shader y las de los parámetros de tipo textura que no estén vacías. |

### [`Objetos/Componentes/Efectos/EmisorParticulas.h`](../../FunshiEngineGL/src/Objetos/Componentes/Efectos/EmisorParticulas.h)

#### `class EmisorParticulas`

Componente que emite partículas en un `SistemaParticulas` con los `ParametrosEmisor` editados en el inspector; un perfil de efecto opcional (JSON) reemplaza vida, velocidad, gravedad y rozamiento. Puede seguir la rotación del objeto y usar una textura propia; el acumulador de emisión no se serializa.

| Función | Descripción |
|---|---|
| `EmisorParticulas()` | Constructor por defecto: emisor activo, sin seguir rotación, sin perfil ni textura propia. |
| `ParametrosEmisor & parametros()` | Devuelve una referencia modificable a los parámetros del emisor. |
| `const ParametrosEmisor & parametros() const` | Devuelve una referencia constante a los parámetros del emisor. |
| `bool activa() const` | Devuelve `true` si la emisión continua está activa. |
| `void setActiva(bool activa)` | Activa o desactiva la emisión continua. |
| `bool seguirRotacion() const` | Devuelve `true` si la dirección de emisión rota con el objeto. |
| `void setSeguirRotacion(bool seguir)` | Indica si la dirección de emisión rota con el objeto. |
| `void setDireccion(float x,float y,float z)` | Asigna la dirección de emisión normalizada; si el vector es casi nulo usa (0, 1, 0) e ignora componentes no finitas. |
| `const std::string & rutaPerfil() const` | Devuelve la ruta del perfil de efecto, vacía si no tiene. |
| `void setRutaPerfil(const std::string & ruta)` | Asigna la ruta del perfil y lo vuelve a leer; si falla queda sin perfil y el motivo en `errorPerfil`. |
| `const std::string & texturaParticula() const` | Devuelve la ruta de la textura propia de partícula, vacía si se usa la del perfil. |
| `void setTexturaParticula(const std::string & ruta)` | Asigna la ruta de la textura que reemplaza a la del perfil al renderizar. |
| `const std::shared_ptr<const PerfilParticula> & perfil() const` | Devuelve el perfil cargado, o un puntero nulo si no tiene o no se pudo leer. |
| `const std::string & errorPerfil() const` | Devuelve el motivo del último fallo al leer el perfil, o una cadena vacía. |
| `std::size_t emitir(SistemaParticulas & sistema,const float origen[3],float deltaTime,float fraccionTasa=1.0f,const float * rotacionGlobalAxisAngle=nullptr)` | Acumula `deltaTime` por la tasa por segundo escalada por `fraccionTasa` (acotando lo acumulado a 10) y emite una partícula por cada unidad completa con los parámetros efectivos y la rotación opcional. Devuelve la cantidad emitida, o 0 si el emisor está inactivo o la tasa es nula. |
| `std::size_t emitirRafaga(SistemaParticulas & sistema,const float origen[3],int cantidad,const float * rotacionGlobalAxisAngle=nullptr)` | Emite de inmediato hasta 1000 partículas en `origen` aunque la emisión continua esté apagada, aplicando el perfil y la rotación opcional. Devuelve la cantidad emitida, o 0 si `origen` es nulo o `cantidad` no es positiva. |
| `void serializeComponent(std::ostream * file) override` | Escribe en binario el marcador del componente, todos los parámetros del emisor, el estado activo, las rutas relativas del perfil y la textura y, si sigue la rotación, esa opción. |
| `void deserializeComponent(std::istream * file) override` | Lee parámetros, estado activo y rutas de perfil y textura, y con el marcador `V2` la opción de seguir rotación; si no reconoce el marcador rebobina el flujo y deja los valores por defecto. No carga el perfil. |
| `void onLoaded(GameObject & owner) override` | Al cargar la escena vuelve a leer el perfil de efecto desde su ruta. |
| `void recargarPerfil()` | Descarta el perfil y, si hay ruta, lo carga desde el JSON absolutizado; si falla guarda el motivo en `errorPerfil`. |

#### Funciones libres e internas

| Función | Descripción |
|---|---|
| `float fraccionEmisionPorDistancia(float distancia,float sesgo)` | Devuelve la fracción de la tasa de emisión para un emisor a `distancia` de la cámara: 1 hasta 15 / `sesgo` unidades y luego inversamente proporcional a la distancia, con un mínimo de 0.1. Un `sesgo` no positivo se toma como 1. |

### [`Objetos/Componentes/Efectos/EmisorParticulas.cpp`](../../FunshiEngineGL/src/Objetos/Componentes/Efectos/EmisorParticulas.cpp)

#### Funciones libres e internas

| Función | Descripción |
|---|---|
| `void rotarVectorPorAxisAngle(float v[3],const float rot[4])` | Rota el vector `v` según la fórmula de Rodrigues con la rotación eje-ángulo `rot` (ángulo en grados seguido del eje); no hace nada si `rot` es nulo, el ángulo es casi cero o no finito, o el eje es nulo. |
| `void escribirPath(std::ostream * file,const std::string & path)` | Escribe `path` en el flujo binario como un largo `uint32_t` seguido de sus bytes. |
| `void leerPath(std::istream * file,std::string & path)` | Lee del flujo binario una ruta escrita como largo `uint32_t` más bytes. Si el largo supera `kMaxRutaPerfil`, salta el bloque y deja `path` vacío para no desalinear la lectura. |

### [`Objetos/Componentes/Efectos/SocketHueso.h`](../../FunshiEngineGL/src/Objetos/Componentes/Efectos/SocketHueso.h)

#### `class SocketHueso`

Componente que ancla la transformación global del objeto a un hueso del `AnimadorEsqueletico` de su padre; el `Transform` local actúa como desplazamiento respecto del hueso.

| Función | Descripción |
|---|---|
| `SocketHueso() = default` | Constructor por defecto: activo y sin nombre de hueso. |
| `const std::string & nombreHueso() const` | Devuelve el nombre del hueso al que se ancla el objeto. |
| `void setNombreHueso(const std::string & nombre)` | Asigna el nombre del hueso al que se ancla el objeto. |
| `bool activo() const` | Devuelve `true` si el anclaje está activo. |
| `void setActivo(bool activo)` | Activa o desactiva el anclaje. |
| `void serializeComponent(std::ostream * file) override` | Escribe en binario el marcador del componente, el estado activo y el nombre del hueso con prefijo de longitud. |
| `void deserializeComponent(std::istream * file) override` | Lee el estado activo y el nombre del hueso; si el marcador no coincide rebobina lo leído, y si el nombre supera 512 bytes lo salta y lo deja vacío. |

## Objetos/Componentes/Escena

Componentes de escena que se adjuntan a los `GameObject`: `Transform` (posición, rotación eje-ángulo y escala), `CameraComponent`, `Light`, `Grid` y `PropiedadesEscena` (luz ambiente, niebla, gravedad y fondo 2D de la raíz). Cada uno define su serialización binaria y expone los datos que leen el render, la física y el editor.

### [`Objetos/Componentes/Escena/CameraComponent.h`](../../FunshiEngineGL/src/Objetos/Componentes/Escena/CameraComponent.h)

#### `class CameraComponent`

Componente de cámara adjunto a un `GameObject`. Deriva la posición y orientación de la vista del `Transform` global del dueño, implementa la navegación FPS, el desplazamiento en el plano de vista y la órbita escribiendo el resultado de vuelta al `Transform`, y genera las matrices de vista y de proyección perspectiva, ortográfica y de primer plano.

| Función | Descripción |
|---|---|
| `Transform * getLocalTransform() const` | Devuelve el `Transform` local del dueño, o `nullptr` si no hay dueño. |
| `void leerDesdeTransform()` | Lee la posición del `Transform` global del dueño, rota los vectores adelante y arriba con su rotación, reconstruye yaw y pitch en grados (pitch acotado a ±89°) y recalcula el vector izquierdo; sin `Transform` restablece la orientación por defecto en el origen. |
| `void calculardireccion()` | Recalcula el vector de dirección normalizado a partir de yaw y pitch y el vector izquierdo como producto vectorial con el vector arriba. |
| `void escribirATransform()` | Construye la matriz de mundo traslación por yaw por pitch por la escala local, la convierte a espacio local con la inversa del `Transform` global del padre (si es finita y no es identidad) y la descompone en el `Transform` local del dueño. |
| `void sincronizarConTransform()` | Actualiza el estado interno de la vista desde el `Transform` global del dueño. |
| `void serializeComponent(std::ostream * file) override` | Escribe la marca `CAM2`, la versión y los campos FOV, planos cercano y lejano, velocidad, vista previa, proyección y tamaño ortográfico; agrega el plano cercano y el FOV de primer plano (versión 3) solo si difieren de los valores por defecto. |
| `void deserializeComponent(std::istream * file) override` | Lee el bloque de la cámara: con la marca `CAM2` lee los campos de proyección y, desde la versión 3, los de primer plano; sin la marca retrocede y lee FOV, planos, velocidad y vista previa, dejando perspectiva y tamaño ortográfico 5. |
| `CameraComponent()` | Construye la cámara mirando hacia -Z con arriba +Y, en perspectiva con FOV de 45°, planos 0.1 y 1000 y velocidad 5. |
| `void setUp(GameObject * objeto)` | Fija el `GameObject` dueño de la cámara. |
| `void onLoaded(GameObject & owner) override` | Al terminar la carga vincula el dueño y deriva el estado de la vista desde su `Transform` global. |
| `void refreshFromTransform()` | Fuerza la lectura de la posición y la dirección desde el `Transform` global del dueño. |
| `void getViewMatrix(float * outMatrix) const` | Relee el `Transform` del dueño y escribe en `outMatrix` la matriz de vista `lookAt` de 16 floats. |
| `void getProjectionMatrix(float * outMatrix,float aspect) const` | Escribe en `outMatrix` la matriz de proyección para el `aspect` dado usando el plano lejano de la cámara. |
| `void getProjectionMatrix(float * outMatrix,float aspect,float limiteFarPlane) const` | Escribe en `outMatrix` la proyección: ortográfica con media altura `orthoSize` y media anchura `orthoSize * aspect`, o perspectiva con el FOV y el plano lejano limitado por `limiteFarPlane` (sin bajar del cercano más 0.01). |
| `void getViewmodelProjectionMatrix(float * outMatrix,float aspect) const` | Escribe en `outMatrix` la proyección de la capa de primer plano: perspectiva con el FOV de primer plano (o el de la cámara si es menor o igual a 1), plano cercano de primer plano acotado a [0.0005, 0.5] y lejano de al menos 30; en ortográfica usa la proyección normal. |
| `void moverDireccion(const float direccion[3],float dt)` | Mueve la cámara según el vector [derecha, arriba, adelante] en sus ejes locales, escalado por `speed * dt`, y escribe el resultado en el `Transform`. |
| `void desplazarPlanoVista(float deltaDerecha,float deltaArriba)` | Desplaza la cámara en unidades de mundo sobre sus ejes derecha y arriba, sin aplicar velocidad ni tiempo, y escribe el resultado en el `Transform`. |
| `void updateYaw(float dYawX,float dYawY)` | Suma los deltas de yaw y pitch en grados (pitch acotado a ±89°), recalcula la dirección y escribe la orientación en el `Transform`. |
| `float orbitAround(const float * origen,float radio,float dYawX,float dYawY)` | Gira la cámara horizontalmente alrededor de `origen` sumando `dYawX` y la ubica sobre el círculo XZ del radio dado, manteniendo su altura y mirando al origen; `dYawY` no se aplica. Devuelve el radio usado, acotado a [`radioMin`, `radioMax`]. |
| `const float * getPosition() const` | Devuelve un puntero a la posición interna de la cámara (3 floats). |
| `void setPosition(const float pos[3])` | Copia la posición interna de la cámara sin escribirla en el `Transform`. |
| `const float * getDirection() const` | Devuelve un puntero al vector de dirección interno (3 floats). |
| `float getYawX() const` | Devuelve el yaw horizontal en grados. |
| `float getFov() const` | Devuelve el campo de visión vertical en grados. |
| `void setFov(float v)` | Fija el campo de visión vertical en grados. |
| `Projection getProjection() const` | Devuelve el tipo de proyección. |
| `void setProjection(Projection v)` | Fija el tipo de proyección. |
| `float getOrthoSize() const` | Devuelve la media altura del volumen ortográfico en unidades de mundo. |
| `void setOrthoSize(float v)` | Fija la media altura del volumen ortográfico en unidades de mundo. |
| `float getNearPlane() const` | Devuelve la distancia del plano cercano. |
| `void setNearPlane(float v)` | Fija la distancia del plano cercano. |
| `float getFarPlane() const` | Devuelve la distancia del plano lejano. |
| `void setFarPlane(float v)` | Fija la distancia del plano lejano. |
| `float getNearPrimerPlano() const` | Devuelve el plano cercano de la proyección de primer plano. |
| `void setNearPrimerPlano(float v)` | Fija el plano cercano de primer plano con un mínimo de 0.0005. |
| `float getFovPrimerPlano() const` | Devuelve el FOV de la proyección de primer plano en grados (0 usa el FOV de la cámara). |
| `void setFovPrimerPlano(float v)` | Fija el FOV de primer plano: 0 si el valor es menor o igual a cero; en otro caso lo acota a [15, 120] grados. |
| `float getSpeed() const` | Devuelve la velocidad de navegación en unidades por segundo. |
| `void setSpeed(float v)` | Fija la velocidad de navegación en unidades por segundo. |
| `bool getPintar() const` | Indica si la escena se renderiza desde esta cámara a una textura para mostrarla como vista previa. |
| `void setPintar(bool v)` | Activa o desactiva la vista previa de esta cámara. |

#### `enum CameraComponent::Projection`

Tipo de proyección de la cámara: `Perspective` (0) u `Orthographic` (1); el valor entero es el que se serializa.

### [`Objetos/Componentes/Escena/CameraComponent.cpp`](../../FunshiEngineGL/src/Objetos/Componentes/Escena/CameraComponent.cpp)

#### Funciones libres e internas

| Función | Descripción |
|---|---|
| `void rotarVector(const float * vec,float anguloGrados,const float * eje,float out[3])` | Rota `vec` el ángulo en grados alrededor de `eje` con la fórmula de Rodrigues y escribe el resultado en `out`; si el ángulo es cero o el eje es casi nulo copia el vector sin rotar. |

### [`Objetos/Componentes/Escena/Grid.h`](../../FunshiEngineGL/src/Objetos/Componentes/Escena/Grid.h)

#### `class Grid`

Componente de grilla del suelo de la escena: guarda visibilidad y color RGB, que lee el renderer de la grilla; se ubica con el `Transform` de su objeto. Los campos `tam` y `separacion` se serializan pero no intervienen en el dibujo, que usa una grilla infinita de densidad fija.

| Función | Descripción |
|---|---|
| `void serializeComponent(std::ostream * file) override` | Escribe la marca `GRD1`, la versión, el tamaño de la carga y los campos visibilidad, color, tamaño y separación. |
| `void deserializeComponent(std::istream * file) override` | Lee el bloque de la grilla: con la marca `GRD1` valida versión y tamaño (marca error en el flujo si no alcanzan), lee los campos y salta los datos adicionales; sin la marca vuelve al inicio y lee los campos sin cabecera. |
| `Grid() = default` | Constructor por defecto: grilla visible con el color por defecto, tamaño 70 y separación 1. |
| `bool getVisible() const` | Indica si la grilla es visible. |
| `void setVisible(bool value)` | Muestra u oculta la grilla. |
| `const float * getColor() const` | Devuelve un puntero al color RGB interno de la grilla. |
| `void setColor(float r,float g,float b)` | Fija el color RGB de la grilla. |
| `float getTam() const` | Devuelve el valor serializado `tam`. |
| `void setTam(float value)` | Fija el valor serializado `tam`. |
| `float getSeparacion() const` | Devuelve el valor serializado `separacion`. |
| `void setSeparacion(float value)` | Fija el valor serializado `separacion`. |

### [`Objetos/Componentes/Escena/Light.h`](../../FunshiEngineGL/src/Objetos/Componentes/Escena/Light.h)

#### `enum LightType`

Tipo de luz: `DIRECTIONAL`, `POINT` o `SPOT`.

#### `class Light`

Componente de luz adjunto a un `GameObject`, cuya posición y dirección se derivan del `Transform` del dueño. Guarda el tipo, los colores ambiente, difuso y especular, los coeficientes de atenuación constante, lineal y cuadrática y el ángulo de corte del foco.

| Función | Descripción |
|---|---|
| `void serializeComponent(std::ostream * file) override` | Escribe la marca `LGT1`, la versión, el tamaño de la carga, el tipo como entero de 32 bits, los tres colores, la atenuación y el ángulo de corte. |
| `void deserializeComponent(std::istream * file) override` | Lee el bloque de la luz: con la marca `LGT1` valida versión y tamaño (marca error en el flujo si no alcanzan), lee los campos y salta los datos adicionales; sin la marca vuelve al inicio y lee los campos sin cabecera. |
| `Light()` | Constructor por defecto: luz direccional blanca con ambiente 0.1, atenuación (1, 0.09, 0.032) y corte de 45°. |
| `LightType getType() const` | Devuelve el tipo de luz. |
| `void setType(LightType value)` | Fija el tipo de luz. |
| `const float * getAmbient() const` | Devuelve un puntero al color ambiente RGB. |
| `const float * getDiffuse() const` | Devuelve un puntero al color difuso RGB. |
| `const float * getSpecular() const` | Devuelve un puntero al color especular RGB. |
| `void setAmbient(float r,float g,float b)` | Fija el color ambiente RGB. |
| `void setDiffuse(float r,float g,float b)` | Fija el color difuso RGB. |
| `void setSpecular(float r,float g,float b)` | Fija el color especular RGB. |
| `float getConstant() const` | Devuelve el coeficiente de atenuación constante. |
| `float getLinear() const` | Devuelve el coeficiente de atenuación lineal. |
| `float getQuadratic() const` | Devuelve el coeficiente de atenuación cuadrática. |
| `void setAttenuation(float c,float l,float q)` | Fija los coeficientes de atenuación constante, lineal y cuadrática. |
| `float getSpotCutOff() const` | Devuelve el ángulo de corte del foco en grados. |
| `void setSpotCutOff(float angle)` | Fija el ángulo de corte del foco en grados. |

### [`Objetos/Componentes/Escena/PropiedadesEscena.h`](../../FunshiEngineGL/src/Objetos/Componentes/Escena/PropiedadesEscena.h)

#### `class PropiedadesEscena`

Componente de la raíz de la escena con la luz ambiente, la niebla (activación, color y distancias), la gravedad y el fondo 2D propio. Envuelve `funshi::escena::PropiedadesEscena`, valida los valores al fijarlos y se serializa con el formato de `FunshiEngineSceneSerialization`.

| Función | Descripción |
|---|---|
| `void serializeComponent(std::ostream * file) override` | Codifica los datos con el escritor de `funshi::escena` y los escribe en el flujo. |
| `void deserializeComponent(std::istream * file) override` | Lee los datos con el lector de `funshi::escena`; si el bloque no se puede leer informa por `stderr` y restablece los valores por defecto. |
| `PropiedadesEscena() = default` | Constructor por defecto: valores por defecto de `funshi::escena::PropiedadesEscena`. |
| `const funshi::escena::PropiedadesEscena & datos() const` | Devuelve los datos completos de las propiedades de escena. |
| `void fijarDatos(const funshi::escena::PropiedadesEscena & datos)` | Reemplaza todos los datos sin validarlos. |
| `const float * luzAmbiente() const` | Devuelve un puntero al color RGB de la luz ambiente. |
| `void fijarLuzAmbiente(float r,float g,float b)` | Fija la luz ambiente con cada canal acotado a [0, 1]. |
| `bool nieblaActiva() const` | Indica si la niebla está activa. |
| `void fijarNieblaActiva(bool activa)` | Activa o desactiva la niebla. |
| `const float * nieblaColor() const` | Devuelve un puntero al color RGB de la niebla. |
| `void fijarNieblaColor(float r,float g,float b)` | Fija el color de la niebla con cada canal acotado a [0, 1]. |
| `float nieblaInicio() const` | Devuelve la distancia donde empieza la niebla. |
| `float nieblaFin() const` | Devuelve la distancia donde la niebla es total. |
| `void fijarNieblaDistancias(float inicio,float fin)` | Fija las distancias de la niebla: conserva el valor previo si alguno no es finito, el inicio no baja de 0 y el fin queda al menos 0.01 por detrás del inicio. |
| `const float * gravedad() const` | Devuelve un puntero al vector de gravedad de la escena. |
| `void fijarGravedad(float x,float y,float z)` | Fija el vector de gravedad, reemplazando por 0 las componentes no finitas. |
| `bool fondo2DPropio() const` | Indica si la escena 2D usa un color de fondo propio. |
| `void fijarFondo2DPropio(bool propio)` | Activa o desactiva el color de fondo propio de la escena 2D. |
| `const float * fondo2D() const` | Devuelve un puntero al color RGB del fondo 2D. |
| `void fijarFondo2D(float r,float g,float b)` | Fija el color del fondo 2D con cada canal acotado a [0, 1]. |
| `void tomarNieblaDe(const Skybox & skybox)` | Copia la activación, el color y las distancias de niebla de un `Skybox`, validándolos igual que los setters; se usa cuando la escena no trae este componente. |

### [`Objetos/Componentes/Escena/PropiedadesEscena.cpp`](../../FunshiEngineGL/src/Objetos/Componentes/Escena/PropiedadesEscena.cpp)

#### Funciones libres e internas

| Función | Descripción |
|---|---|
| `float finito(float v,float porDefecto)` | Devuelve `v` si es finito, o `porDefecto` en caso contrario. |
| `float color01(float v)` | Devuelve el valor acotado a [0, 1], tratando los no finitos como 0. |

### [`Objetos/Componentes/Escena/Transform.h`](../../FunshiEngineGL/src/Objetos/Componentes/Escena/Transform.h)

#### `class Transform`

Componente de transformación local de un objeto: traslación, rotación como ángulo en grados más eje y escala, la bandera `childsFreeze` (se serializa) y `gizmoHabilitado` (solo editor, no se serializa). Los valores solo se escriben con los setters o con la lectura del binario; los getters devuelven arreglos de solo lectura y cada cambio toma una revisión nueva.

| Función | Descripción |
|---|---|
| `void serializeComponent(std::ostream * fileNamePathContentObject) override` | Convierte el transform a `funshi::escena::Transform` y lo escribe con el codec de `FunshiEngineSceneSerialization`. |
| `void deserializeComponent(std::istream * fileNamePathContentObject) override` | Lee un `funshi::escena::Transform` con el codec de `FunshiEngineSceneSerialization` (con marca `TRF2` o sin ella) y lo aplica. |
| `funshi::escena::Transform aDatosEscena() const` | Devuelve los datos del transform como `funshi::escena::Transform`: posición, rotación, escala y congelamiento de hijos. |
| `void desdeDatosEscena(const funshi::escena::Transform & datos)` | Copia posición, rotación, escala y congelamiento de hijos desde un `funshi::escena::Transform`, actualiza las copias que devuelven los getters y toma una revisión nueva si cambió la posición, la rotación o la escala. |
| `void marcarCambio()` | Toma una revisión nueva del contador global (atómico). |
| `Transform()` | Construye un transform identidad: traslación 0, escala 1 y rotación nula. |
| `void setTranslatef(float x,float y,float z)` | Fija la traslación y actualiza la copia que devuelve `getTranslatef`; toma una revisión nueva si algún valor cambió (comparado bit a bit). |
| `void setRotatef(float angle,float x,float y,float z)` | Fija la rotación como ángulo en grados y eje (x, y, z) y actualiza la copia que devuelve `getRotatef`; toma una revisión nueva si algún valor cambió (comparado bit a bit). |
| `void setScalef(float x,float y,float z)` | Fija la escala y actualiza la copia que devuelve `getScalef`; toma una revisión nueva si algún valor cambió (comparado bit a bit). |
| `const float * getTranslatef() const` | Devuelve la traslación (3 floats) de solo lectura. |
| `const float * getScalef() const` | Devuelve la escala (3 floats) de solo lectura. |
| `const float * getRotatef() const` | Devuelve la rotación (ángulo y eje, 4 floats) de solo lectura. |
| `std::uint64_t getRevision() const` | Devuelve la revisión de la posición, la rotación y la escala: un número de un contador global del proceso que se toma cada vez que un setter o la lectura del binario cambian algún valor, así que dos `Transform` con la misma revisión tienen los mismos valores (la copia de un `Transform` copia su revisión). 0 es un `Transform` con los valores por defecto que nunca cambió. |
| `static std::uint64_t revisionGlobal()` | Devuelve la última revisión entregada por el contador global: cambia cada vez que cambia cualquier `Transform` del proceso. |

#### Funciones libres e internas

| Función | Descripción |
|---|---|
| `void buildMatrixFromTransform(const class Transform * t,float outMatrix[16])` | Escribe en `outMatrix` la matriz traslación por rotación eje-ángulo (si el eje no es casi nulo) por escala del `Transform`, en orden de columnas de 16 floats. |
| `void decomposeMatrixToTransform(float inMatrix[16],class Transform * t)` | Descompone la matriz en traslación, rotación eje-ángulo y escala y las escribe en el `Transform`. No modifica nada si la matriz o el resultado tienen valores no finitos; si una columna tiene escala casi nula fija traslación, rotación nula y esa escala en 0. |

### [`Objetos/Componentes/Escena/Transform.cpp`](../../FunshiEngineGL/src/Objetos/Componentes/Escena/Transform.cpp)

#### Funciones libres e internas

| Función | Descripción |
|---|---|
| `bool difieren(const float * a,const float * b,std::size_t n)` | Devuelve `true` si los `n` floats de `a` y `b` difieren en algún bit (comparación con `memcmp`). |

## Objetos/Componentes/Interfaz

Componentes de interfaz de usuario del juego que se adjuntan a objetos de la escena. Incluye los componentes del Canvas nativo (lienzo, transformaciones rectangulares, imágenes, paneles, textos, botones, grupos y controles), el componente de interfaz HTML anclada al área de juego y el componente unificado `InterfazGrafica`, que combina capas nativas, web y Kotlin con estado compartido.

### [`Objetos/Componentes/Interfaz/CanvasUI.h`](../../FunshiEngineGL/src/Objetos/Componentes/Interfaz/CanvasUI.h)

#### `class ComponenteUI`

Plantilla base de los componentes del Canvas que guardan una struct de datos de la biblioteca de serialización de escenas (`funshi::escena`). Serializa y deserializa esos datos con los codecs de la biblioteca, ajusta las rutas de archivo entre relativas y absolutas, y expone acceso de lectura y escritura a los datos.

| Función | Descripción |
|---|---|
| `void serializeComponent(std::ostream * file) override` | Copia los datos, convierte sus rutas a relativas y los escribe en el flujo con el codec de la biblioteca de escenas mediante `AdaptadorFlujo`. |
| `void deserializeComponent(std::istream * file) override` | Lee los datos del flujo con el codec de la biblioteca de escenas y convierte sus rutas a absolutas. Si el bloque es ilegible escribe un aviso en `std::cerr` y deja los valores por defecto. |
| `const Datos & datos() const` | Devuelve una referencia constante a los datos del componente. |
| `Datos & datos()` | Devuelve una referencia modificable a los datos del componente. |
| `void fijarDatos(const Datos & datos)` | Reemplaza los datos del componente por una copia de `datos`. |

#### `class Canvas`

Componente raíz de un Canvas: el objeto que lo tiene y sus descendientes con `RectTransformUI` y un componente visual forman la interfaz, dibujada en el orden de la jerarquía. Además de sus datos serializables, mantiene el estado de juego no persistido: el `LienzoUI` con los widgets generados en el último frame y el `SistemaUI` con la interacción del ratón.

| Función | Descripción |
|---|---|
| `LienzoUI & lienzo()` | Devuelve el lienzo con los widgets generados a partir de los elementos del Canvas. |
| `const LienzoUI & lienzo() const` | Devuelve el lienzo con los widgets generados, en modo de solo lectura. |
| `SistemaUI & sistema()` | Devuelve el sistema de interacción que registra qué widget tiene el ratón. |
| `const SistemaUI & sistema() const` | Devuelve el sistema de interacción del Canvas, en modo de solo lectura. |

#### `class RectTransformUI`

Componente de elemento de Canvas con la transformación rectangular del elemento (anclaje, posición y tamaño) definida por `funshi::escena::RectTransformUI`.

#### `class ImagenUI`

Componente visual de Canvas que dibuja una imagen con los datos de `funshi::escena::ImagenUI`, incluida una ruta de textura que se guarda relativa a los assets del proyecto.

#### `class PanelUI`

Componente visual de Canvas que dibuja un panel rectangular con los datos de `funshi::escena::PanelUI`.

#### `class TextoUI`

Componente visual de Canvas que dibuja un texto con los datos de `funshi::escena::TextoUI`.

#### `class BotonUI`

Componente visual de Canvas que representa un botón interactivo con los datos de `funshi::escena::BotonUI`.

#### `struct DatosGrupoUI`

Datos de `GrupoUI`: opacidad `alfa` (1 por defecto), si los descendientes son interactivos y si el grupo bloquea el ratón.

#### `class GrupoUI`

Componente de Canvas que aplica a todos los descendientes de su elemento una opacidad y una interactividad heredadas, sin modificar sus colores propios. Se serializa en un formato binario con firma `FUG1`.

| Función | Descripción |
|---|---|
| `const DatosGrupoUI & datos() const` | Devuelve una referencia constante a los datos del grupo. |
| `DatosGrupoUI & datos()` | Devuelve una referencia modificable a los datos del grupo. |
| `void fijarDatos(const DatosGrupoUI & d)` | Reemplaza los datos del grupo. |
| `void serializeComponent(std::ostream * file) override` | Escribe la firma `FUG1`, la versión del formato, el alfa y los indicadores de interactividad y bloqueo de ratón como bytes. |
| `void deserializeComponent(std::istream * file) override` | Restablece los valores por defecto y, si la firma y la versión son válidas, lee el alfa (acotado a [0, 1]) y los indicadores de interactividad y bloqueo de ratón. |

#### `struct DatosDeslizadorUI`

Datos de `DeslizadorUI`: valores mínimo, máximo y actual, paso de ajuste (0 para continuo), si es interactivo y los colores de fondo, relleno y perilla.

#### `class DeslizadorUI`

Control nativo de Canvas que representa un deslizador horizontal. Se serializa en un formato binario con firma `FUD1`.

| Función | Descripción |
|---|---|
| `const DatosDeslizadorUI & datos() const` | Devuelve una referencia constante a los datos del deslizador. |
| `DatosDeslizadorUI & datos()` | Devuelve una referencia modificable a los datos del deslizador. |
| `void fijarDatos(const DatosDeslizadorUI & d)` | Reemplaza los datos del deslizador. |
| `void serializeComponent(std::ostream * file) override` | Escribe la firma `FUD1`, la versión, el rango, el valor, el paso, el indicador de interactividad y los tres colores del deslizador. |
| `void deserializeComponent(std::istream * file) override` | Restablece los valores por defecto y, si la firma y la versión son válidas, lee el rango, el valor, el paso, la interactividad y los colores del deslizador. |

#### `struct DatosCasillaUI`

Datos de `CasillaUI`: si está marcada, si es interactiva, el texto de la etiqueta, el tamaño de fuente y los colores de fondo, marca y texto.

#### `class CasillaUI`

Control nativo de Canvas que representa una casilla de verificación con etiqueta. Se serializa en un formato binario con firma `FUC1`.

| Función | Descripción |
|---|---|
| `const DatosCasillaUI & datos() const` | Devuelve una referencia constante a los datos de la casilla. |
| `DatosCasillaUI & datos()` | Devuelve una referencia modificable a los datos de la casilla. |
| `void fijarDatos(const DatosCasillaUI & d)` | Reemplaza los datos de la casilla. |
| `void serializeComponent(std::ostream * file) override` | Escribe la firma `FUC1`, la versión, los indicadores de marcada e interactiva, el texto, el tamaño de fuente y los colores de la casilla. |
| `void deserializeComponent(std::istream * file) override` | Restablece los valores por defecto y, si la firma y la versión son válidas, lee los indicadores, el texto, el tamaño de fuente y los colores; se detiene si el texto no puede leerse. |

#### `struct DatosDesplegableUI`

Datos de `DesplegableUI`: lista de opciones, índice seleccionado, si es interactivo, tamaño de fuente y colores de fondo, lista, resaltado y texto.

#### `class DesplegableUI`

Control nativo de Canvas que representa una lista desplegable de opciones. Se serializa en un formato binario con firma `FUL1`.

| Función | Descripción |
|---|---|
| `const DatosDesplegableUI & datos() const` | Devuelve una referencia constante a los datos de la lista desplegable. |
| `DatosDesplegableUI & datos()` | Devuelve una referencia modificable a los datos de la lista desplegable. |
| `void fijarDatos(const DatosDesplegableUI & d)` | Reemplaza los datos de la lista desplegable. |
| `void serializeComponent(std::ostream * file) override` | Escribe la firma `FUL1`, la versión, la cantidad y el texto de cada opción, el índice seleccionado, la interactividad, el tamaño de fuente y los cuatro colores. |
| `void deserializeComponent(std::istream * file) override` | Restablece los valores por defecto y, si la firma y la versión son válidas, lee hasta 1024 opciones, el índice seleccionado, la interactividad, el tamaño de fuente y los colores; se detiene si alguna opción no puede leerse. |

#### Funciones libres e internas

| Función | Descripción |
|---|---|
| `template<typename Datos> void rutasParaGuardar(Datos &)` | Plantilla genérica que no modifica los datos: los tipos de datos de Canvas sin rutas de archivo no requieren conversión al guardar. |
| `template<typename Datos> void rutasAlCargar(Datos &)` | Plantilla genérica que no modifica los datos: los tipos de datos de Canvas sin rutas de archivo no requieren conversión al cargar. |
| `void rutasParaGuardar(funshi::escena::ImagenUI & datos)` | Convierte la ruta de textura de los datos de `ImagenUI` en una ruta relativa a la raíz de assets del proyecto para guardarla en la escena. |
| `void rutasAlCargar(funshi::escena::ImagenUI & datos)` | Si la ruta de textura de los datos de `ImagenUI` no está vacía, la convierte en ruta absoluta tras cargarla de la escena. |
| `GameObject * canvasQueContiene(GameObject & objeto)` | Recorre `objeto` y sus ancestros y devuelve el primero que tiene un componente `Canvas`, o `nullptr` si ninguno lo tiene. |

### [`Objetos/Componentes/Interfaz/CanvasUI.cpp`](../../FunshiEngineGL/src/Objetos/Componentes/Interfaz/CanvasUI.cpp)

#### Funciones libres e internas

| Función | Descripción |
|---|---|
| `void escribirStr(std::ostream * f,const std::string & s)` | Escribe en el flujo la longitud de la cadena como entero sin signo de 32 bits seguida de sus bytes. |
| `bool leerStr(std::istream * f,std::string & out,std::uint32_t limite=65536u)` | Lee del flujo una cadena precedida por su longitud de 32 bits y la guarda en `out`. Devuelve `false` si la lectura falla o la longitud supera `limite` (65536 por defecto). |

### [`Objetos/Componentes/Interfaz/InterfaceComponent.h`](../../FunshiEngineGL/src/Objetos/Componentes/Interfaz/InterfaceComponent.h)

#### `enum AnclaInterfaz`

Posición de anclaje de una interfaz respecto al área de juego, en una cuadrícula de tres por tres: `ArribaIzquierda`, `ArribaCentro`, `ArribaDerecha`, `MedioIzquierda`, `Centro`, `MedioDerecha`, `AbajoIzquierda`, `AbajoCentro` y `AbajoDerecha`. Su valor numérico se serializa.

#### `class InterfaceComponent`

Componente que asocia a un objeto una interfaz de jugador definida en un archivo `.html` del proyecto, mostrada como HUD delante de la cámara principal en modo de juego. Guarda la ruta, si está activa, el ancla, el desplazamiento, el tamaño automático o fijo y el orden de apilado `z` entre interfaces.

| Función | Descripción |
|---|---|
| `void serializeComponent(std::ostream * file) override` | Escribe una marca de formato, la ruta del HTML relativa a los assets del proyecto, el indicador de activa, el ancla, el desplazamiento, el modo de tamaño, el tamaño y `z`. |
| `void deserializeComponent(std::istream * file) override` | Lee la marca de formato y, si está presente, la ruta (convertida a absoluta, máximo 4096 bytes), la activación, el ancla (Centro si es inválida), el desplazamiento, el tamaño y `z`. Sin la marca, interpreta la cabecera como la longitud de un nombre de asset de hasta 256 bytes y lo carga como ruta, dejando el resto por defecto. |
| `InterfaceComponent() = default` | Constructor por defecto: sin ruta, activa, anclada al centro, sin desplazamiento, con tamaño automático y `z` igual a 0. |
| `const std::string & getRutaHtml() const` | Devuelve la ruta del archivo `.html` de la interfaz; vacía si no hay ninguna. |
| `void setRutaHtml(const std::string & ruta)` | Asigna la ruta del archivo `.html` de la interfaz. |
| `bool estaActiva() const` | Devuelve `true` si la interfaz está activa y debe mostrarse. |
| `void setActivo(bool valor)` | Activa o desactiva la interfaz. |
| `AnclaInterfaz getAncla() const` | Devuelve el ancla de la interfaz respecto al área de juego. |
| `void setAncla(AnclaInterfaz valor)` | Asigna el ancla de la interfaz. |
| `const glm::vec2 & getDesplazamiento() const` | Devuelve el desplazamiento de la interfaz medido desde su ancla. |
| `void setDesplazamiento(const glm::vec2 & valor)` | Asigna el desplazamiento de la interfaz desde su ancla. |
| `bool usaTamanoAuto() const` | Devuelve `true` si el tamaño lo determina el CSS del HTML. |
| `void setTamanoAuto(bool valor)` | Elige entre tamaño automático, determinado por el CSS, o tamaño fijo. |
| `const glm::vec2 & getTamano() const` | Devuelve el tamaño fijo de la interfaz, usado cuando el tamaño automático está desactivado. |
| `void setTamano(const glm::vec2 & valor)` | Asigna el tamaño fijo de la interfaz. |
| `float getZ() const` | Devuelve el orden de apilado de la interfaz respecto a las demás. |
| `void setZ(float valor)` | Asigna el orden de apilado de la interfaz. |

### [`Objetos/Componentes/Interfaz/InterfazGrafica.h`](../../FunshiEngineGL/src/Objetos/Componentes/Interfaz/InterfazGrafica.h)

#### `enum TipoCapaInterfaz`

Tipo de motor que impulsa una capa de `InterfazGrafica`: `Nativa` (widgets de `LienzoUI`), `Web` (HTML/CSS/JS) o `Kotlin` (interfaz declarativa en Kotlin).

#### `struct ConfigCapaWeb`

Configuración de una capa web: ruta del HTML, ancla, desplazamiento, tamaño automático o fijo y tamaño.

#### `struct ConfigCapaKotlin`

Configuración de una capa Kotlin: ruta del script `.kt`, nombre de la clase de interfaz y parámetros en JSON.

#### `class EstadoInterfazCompartido`

Almacén clave-valor de valores JSON compartido por todas las capas de una `InterfazGrafica`. Lleva un contador de revisión que aumenta con cada cambio, se serializa como objeto JSON y resuelve marcadores `{{clave}}` en textos.

| Función | Descripción |
|---|---|
| `bool establecer(const std::string & clave,const std::string & valorJson)` | Guarda `valorJson` bajo `clave` e incrementa la revisión si el valor cambió. Devuelve `false` si la clave está vacía. |
| `std::string leer(const std::string & clave) const` | Devuelve el JSON guardado bajo `clave`, o una cadena vacía si no existe. |
| `bool existe(const std::string & clave) const` | Devuelve `true` si hay un valor guardado bajo `clave`. |
| `void limpiar()` | Borra todos los valores e incrementa la revisión si había alguno. |
| `const std::map<std::string,std::string> & entradas() const` | Devuelve el mapa completo de claves y valores JSON. |
| `std::size_t revision() const` | Devuelve el contador de revisión, que cambia con cada modificación del estado. |
| `std::string serializarJson() const` | Devuelve el estado como un objeto JSON; los valores que no son JSON válido se guardan como cadenas. |
| `bool deserializarJson(const std::string & jsonObjeto)` | Interpreta `jsonObjeto` y agrega o reemplaza cada una de sus claves con el valor volcado como JSON, incrementando la revisión. Devuelve `false` si el texto no es un objeto JSON válido. |
| `std::string resolverPlaceholders(const std::string & texto) const` | Devuelve `texto` con cada marcador `{{clave}}` reemplazado por el valor legible guardado; los marcadores de claves inexistentes o sin cierre quedan sin cambios. |

#### `struct CapaInterfaz`

Capa ordenable dentro de una `InterfazGrafica`, con identificador, tipo, activación y orden local `zLocal`. Contiene los datos de cada tipo (lienzo nativo, configuración web y Kotlin) y el estado de ejecución no serializado: el sistema de interacción, el `InterfaceComponent` adaptador para la capa web y el handle y el error de la instancia Kotlin.

| Función | Descripción |
|---|---|
| `CapaInterfaz() = default` | Constructor por defecto: capa nativa activa con `zLocal` 0 y sin estado de ejecución. |
| `CapaInterfaz(const CapaInterfaz & otra)` | Copia el identificador, tipo, activación, `zLocal`, lienzo nativo y configuraciones web y Kotlin; el estado de ejecución (sistema de interacción, adaptador web e instancia Kotlin) no se copia. |
| `CapaInterfaz & operator =(const CapaInterfaz & otra)` | Destruye la instancia Kotlin propia si existe, copia los datos configurables de `otra` y reinicia el sistema de interacción, el adaptador web y el error Kotlin. |
| `CapaInterfaz(CapaInterfaz &&) = default` | Constructor de movimiento por defecto. |
| `CapaInterfaz & operator =(CapaInterfaz &&) = default` | Operador de asignación por movimiento por defecto. |
| `InterfaceComponent * sincronizarAdaptadorWeb(bool componenteActivo,float zComponente)` | En una capa web, crea si hace falta el `InterfaceComponent` adaptador y le copia la ruta, el ancla, el desplazamiento y el tamaño, con activación combinada y `z` igual a `zComponente + zLocal * 0.001`. Devuelve el adaptador, o `nullptr` si la capa no es web. |

#### `class InterfazGrafica`

Componente unificado de interfaces gráficas del juego que agrupa capas nativas, web y Kotlin con orden de apilado por `z` y `zLocal`, despacho de entrada de la capa superior a la inferior y un `EstadoInterfazCompartido`. Se serializa en un bloque binario con marca `IGU1`.

| Función | Descripción |
|---|---|
| `InterfazGrafica() = default` | Constructor por defecto: activa, con `z` 0, sin capas y con estado compartido vacío. |
| `bool estaActiva() const` | Devuelve `true` si el componente está activo. |
| `void setActiva(bool valor)` | Activa o desactiva el componente. |
| `float getZ() const` | Devuelve el orden de apilado del componente. |
| `void setZ(float valor)` | Asigna el orden de apilado del componente. |
| `EstadoInterfazCompartido & estado()` | Devuelve el estado compartido entre capas, modificable. |
| `const EstadoInterfazCompartido & estado() const` | Devuelve el estado compartido entre capas, en modo de solo lectura. |
| `std::vector<CapaInterfaz> & capas()` | Devuelve la lista modificable de capas. |
| `const std::vector<CapaInterfaz> & capas() const` | Devuelve la lista de capas en modo de solo lectura. |
| `CapaInterfaz * buscarCapa(const std::string & id)` | Devuelve la capa con identificador `id`, o `nullptr` si no existe. |
| `const CapaInterfaz * buscarCapa(const std::string & id) const` | Devuelve la capa constante con identificador `id`, o `nullptr` si no existe. |
| `CapaInterfaz & agregarCapaNativa(const std::string & id,float zLocal=0.0f)` | Agrega al final una capa nativa con `zLocal` y la devuelve; si `id` está vacío genera `capa_nativa_<n>`. |
| `CapaInterfaz & agregarCapaWeb(const std::string & id,const std::string & rutaHtml="",float zLocal=0.0f)` | Agrega al final una capa web con la ruta HTML y `zLocal` dados y la devuelve; si `id` está vacío genera `capa_web_<n>`. |
| `CapaInterfaz & agregarCapaKotlin(const std::string & id,const std::string & rutaScriptKt="",const std::string & nombreClase="",float zLocal=0.0f)` | Agrega al final una capa Kotlin con el script, la clase y `zLocal` dados y la devuelve; si `id` está vacío genera `capa_kotlin_<n>`. |
| `bool quitarCapa(const std::string & id)` | Quita la primera capa con identificador `id`. Devuelve `false` si no existe. |
| `bool quitarCapaIndice(std::size_t indice)` | Destruye la instancia Kotlin de la capa en `indice` si existe y la quita de la lista. Devuelve `false` si el índice está fuera de rango. |
| `bool moverCapa(std::size_t desde,std::size_t hasta)` | Mueve la capa de la posición `desde` a la posición `hasta`. Devuelve `false` si algún índice está fuera de rango o son iguales. |
| `std::vector<CapaInterfaz * > capasActivasOrdenadas()` | Devuelve punteros a las capas activas ordenadas de forma estable por `zLocal` ascendente (de atrás hacia adelante); vacío si el componente está inactivo. |
| `bool actualizarInteraccion(const EntradaUI & entrada,float anchoPantalla,float altoPantalla)` | Actualiza la interacción de las capas con `actualizarInteraccionFiltrando` y devuelve `true` si alguna capa interactiva capturó el puntero. |
| `EntradaUI actualizarInteraccionFiltrando(const EntradaUI & entrada,float anchoPantalla,float altoPantalla,bool * outCapturoAlgo=nullptr)` | Sincroniza las capas Kotlin con su script y recorre las capas nativas y Kotlin de adelante hacia atrás: calcula su layout, actualiza la interacción y quita de la entrada los punteros tapados; en capas Kotlin despacha los clics a su instancia y resincroniza si cambió el estado. Devuelve la entrada restante e indica en `outCapturoAlgo` si hubo captura. |
| `bool hayInteractivoSobre() const` | Devuelve `true` si el componente está activo y alguna capa nativa o Kotlin activa tiene un widget interactivo bajo el puntero. |
| `static std::unique_ptr<InterfazGrafica> desdeInterfaceComponent(const InterfaceComponent & web,const std::string & idCapa="capa_web")` | Crea una `InterfazGrafica` con la activación y `z` de `web` y una única capa web `idCapa` que copia su ruta, ancla, desplazamiento y tamaño. |
| `void serializeComponent(std::ostream * file) override` | Escribe la marca `IGU1`, la versión y un bloque con tamaño que contiene la activación, `z`, el estado compartido en JSON y cada capa con sus datos según el tipo: widgets nativos, configuración web o configuración Kotlin, con rutas relativas al proyecto. |
| `void deserializeComponent(std::istream * file) override` | Valida la marca y el tamaño del bloque (marca fallo en el flujo si supera 8 MiB) y lee la activación, `z`, el estado compartido y hasta 256 capas con sus datos y rutas absolutas. Destruye las instancias Kotlin de las capas existentes y las reemplaza por las leídas; una capa ilegible detiene la lectura. |
| `~InterfazGrafica()` | Destruye en `MotorInterfazKotlin` las instancias Kotlin asociadas a las capas. |

#### Funciones libres e internas

| Función | Descripción |
|---|---|
| `inline const char * nombreTipoCapaInterfaz(TipoCapaInterfaz tipo)` | Devuelve el nombre textual del tipo de capa: `nativa`, `web` o `kotlin`. |
| `inline bool tipoCapaInterfazDesdeNombre(const std::string & nombre,TipoCapaInterfaz & out)` | Convierte un nombre en `TipoCapaInterfaz` aceptando sinónimos (`native`/`ui`, `html`, `kt`) y lo escribe en `out`. Devuelve `false` si el nombre no corresponde a ningún tipo. |

### [`Objetos/Componentes/Interfaz/InterfazGrafica.cpp`](../../FunshiEngineGL/src/Objetos/Componentes/Interfaz/InterfazGrafica.cpp)

#### Funciones libres e internas

| Función | Descripción |
|---|---|
| `void escribirStr(std::ostream & out,const std::string & s)` | Escribe `s` en el flujo binario como un largo `std::size_t` seguido de sus bytes. |
| `bool leerStr(std::istream & in,std::string & s,std::size_t cota)` | Lee una cadena precedida por su longitud en `std::size_t`. Devuelve `false` si la lectura falla o la longitud supera `cota`. |
| `void escribirWidgetBin(std::ostream & out,const WidgetUI & w)` | Escribe en binario un `WidgetUI` de una capa nativa: identificador, tipo, ancla, desplazamiento, tamaño, colores de fondo y texto, texto, ruta de textura relativa, tamaño de texto, visibilidad, alineación y ajuste de línea. |
| `bool leerWidgetBin(std::istream & in,WidgetUI & w)` | Lee un `WidgetUI` escrito por `escribirWidgetBin`, convierte la ruta de textura a absoluta y sustituye tipo, ancla o alineación fuera de rango por valores por defecto. Devuelve `false` si el flujo falla o una cadena supera su límite. |
| `std::string valorLegibleDeJson(const std::string & rawJson)` | Interpreta `rawJson`: devuelve el contenido sin comillas si es una cadena JSON, su volcado compacto si es otro valor, o el texto original si no es JSON válido. |

## Objetos/Componentes/Juego2D

Componentes específicos de juegos 2D. Incluye `Animador2D`, que anima planillas de sprites por grilla con máquina de estados opcional, y `Tilemap`, una grilla de baldosas en capas con su atlas, mapa de colisión y caché de dibujo, junto con las herramientas de pincel del editor que lo modifican y registran los cambios para deshacer.

### [`Objetos/Componentes/Juego2D/Animador2D.h`](../../FunshiEngineGL/src/Objetos/Componentes/Juego2D/Animador2D.h)

#### `class Animador2D`

Componente que anima una planilla de sprites: divide la textura del `SpriteRenderer` hermano en una grilla de columnas por filas y recorre un rango de fotogramas a fps fijos, escribiendo en el sprite la región UV de cada fotograma. Puede delegar textura, grilla, rango, fps y bucle a un grafo de estados de animación (`.animgraph.json`) evaluado por una `MaquinaEstadosAnimacion`. El fotograma actual y el tiempo acumulado no se serializan.

| Función | Descripción |
|---|---|
| `Animador2D()` | Constructor por defecto: grilla de 1x1, rango completo, 8 fps, en bucle, reproduciendo y sin grafo de estados. |
| `int getColumnas() const` | Devuelve la cantidad de columnas de la grilla de la planilla. |
| `void setColumnas(int columnas)` | Asigna la cantidad de columnas de la grilla. |
| `int getFilas() const` | Devuelve la cantidad de filas de la grilla de la planilla. |
| `void setFilas(int filas)` | Asigna la cantidad de filas de la grilla. |
| `int getPrimerFrame() const` | Devuelve el índice del primer fotograma del rango animado. |
| `void setPrimerFrame(int frame)` | Asigna el índice del primer fotograma del rango animado. |
| `int getUltimoFrame() const` | Devuelve el índice del último fotograma del rango; un valor negativo indica el último de la grilla. |
| `void setUltimoFrame(int frame)` | Asigna el último fotograma del rango; un valor negativo indica el último de la grilla. |
| `float getFps() const` | Devuelve la velocidad de la animación en fotogramas por segundo. |
| `void setFps(float fps)` | Asigna la velocidad de la animación en fotogramas por segundo. |
| `bool getBucle() const` | Devuelve `true` si la animación vuelve al primer fotograma al terminar. |
| `void setBucle(bool bucle)` | Activa o desactiva la repetición en bucle. |
| `bool getReproduciendo() const` | Devuelve `true` si la animación avanza con el tiempo. |
| `void setReproduciendo(bool reproduciendo)` | Reproduce o pausa la animación. |
| `int getFrameActual() const` | Devuelve el índice del fotograma que se muestra actualmente. |
| `int getTotalFrames() const` | Devuelve la cantidad total de fotogramas de la grilla (columnas por filas). |
| `void reiniciar()` | Vuelve al primer fotograma del rango (0 si es negativo), pone a cero el tiempo acumulado y borra la marca de clip finalizado. |
| `const std::string & rutaGrafoEstado() const` | Devuelve la ruta del grafo de estados de animación asignado; vacía si no hay. |
| `void setRutaGrafoEstado(const std::string & ruta)` | Asigna la ruta del grafo de estados y lo recarga desde disco. |
| `void setGrafoEnMemoria(std::shared_ptr<const GrafoAnimacion> grafo)` | Usa un grafo ya cargado en memoria, limpia el error, reinicia la máquina de estados con él y aplica los parámetros del estado inicial sin tocar la textura del sprite. |
| `const std::shared_ptr<const GrafoAnimacion> & grafo() const` | Devuelve el grafo de estados cargado, o un puntero vacío si no hay. |
| `const std::string & errorGrafo() const` | Devuelve el mensaje del último error de carga del grafo; vacío si cargó bien. |
| `void recargarGrafoEstado()` | Carga el grafo desde la ruta asignada (convertida a absoluta) y reinicia la máquina de estados con él, aplicando el estado inicial. Sin ruta o si la carga falla deja la máquina sin grafo; en el segundo caso guarda el mensaje de error. |
| `MaquinaEstadosAnimacion & maquinaEstados()` | Devuelve la máquina de estados de animación, modificable. |
| `const MaquinaEstadosAnimacion & maquinaEstados() const` | Devuelve la máquina de estados de animación, en modo de solo lectura. |
| `void setParamBool(const std::string & nombre,bool valor)` | Asigna un parámetro booleano de la máquina de estados. |
| `void setParamInt(const std::string & nombre,int valor)` | Asigna un parámetro entero de la máquina de estados. |
| `void setParamFloat(const std::string & nombre,float valor)` | Asigna un parámetro real de la máquina de estados. |
| `void dispararTrigger(const std::string & nombre)` | Activa un disparador de la máquina de estados. |
| `std::string nombreEstadoActual() const` | Devuelve el nombre del estado actual de la máquina de estados. |
| `void aplicarFrameActual(GameObject & owner)` | Escribe en el `SpriteRenderer` de `owner` la región UV del fotograma actual sin avanzar el tiempo, corrigiendo antes el fotograma si está fuera del rango. No hace nada si la grilla es inválida o no hay sprite. |
| `void onLoaded(GameObject & owner) override` | Al cargarse el objeto, recarga el grafo de estados si tiene ruta y aplica su estado (incluida la textura del sprite), y luego aplica la región UV del fotograma actual. |
| `void onUpdate(GameObject & owner,float deltaTime) override` | Con grafo, aplica el estado si cambió o si se dispara una transición. Si está reproduciendo, avanza los fotogramas según `deltaTime` con un máximo de 200 pasos por llamada, volviendo al inicio en bucle o deteniéndose y marcando el clip como finalizado. Siempre actualiza la región UV del sprite. |
| `void serializeComponent(std::ostream * file) override` | Escribe la firma `FA22`, columnas, filas, primer y último fotograma, fps, los indicadores de bucle y reproducción y la ruta del grafo relativa al proyecto. |
| `void deserializeComponent(std::istream * file) override` | Lee los datos con firma `FA21` o `FA22`, acotando grilla, rango y fps (8 si es inválido), y la ruta del grafo solo con `FA22`; reinicia el estado de ejecución al primer fotograma. Con otra firma retrocede el flujo y no modifica nada. |
| `int finEfectivo() const` | Devuelve el índice del último fotograma efectivo: el último de la grilla si `ultimoFrame` es negativo, o `ultimoFrame` acotado a la grilla. |
| `void aplicarEstadoActual(GameObject * owner)` | Copia al animador la grilla, el rango, los fps (8 si son inválidos) y el bucle del estado actual de la máquina, reinicia la reproducción al primer fotograma y, si `owner` no es nulo y el estado define textura, la asigna al `SpriteRenderer` cuando difiere. No hace nada sin estado actual. |

### [`Objetos/Componentes/Juego2D/Animador2D.cpp`](../../FunshiEngineGL/src/Objetos/Componentes/Juego2D/Animador2D.cpp)

#### Funciones libres e internas

| Función | Descripción |
|---|---|
| `int acotar(int valor,int minimo,int maximo)` | Devuelve `valor` limitado al intervalo [`minimo`, `maximo`]. |
| `void escribirRuta(std::ostream * file,const std::string & ruta)` | Escribe la longitud de la ruta como entero de 32 bits seguida de sus bytes. |
| `void leerRuta(std::istream * file,std::string & ruta)` | Lee una ruta precedida por su longitud de 32 bits; si la longitud supera 4096 bytes salta esos bytes en el flujo y deja la ruta vacía. |

### [`Objetos/Componentes/Juego2D/PincelTilemap.h`](../../FunshiEngineGL/src/Objetos/Componentes/Juego2D/PincelTilemap.h)

#### `struct CeldaTilemap`

Coordenadas enteras (`x`, `y`) de una celda de una capa de tilemap; la fila 0 es la superior.

#### `struct CambioTile`

Registro de un cambio de celda de tilemap para deshacer y rehacer: capa, coordenadas, id anterior e id nuevo.

#### Funciones libres e internas

| Función | Descripción |
|---|---|
| `std::optional<CeldaTilemap> celdaDesdeLocal(const Tilemap & tilemap,int capa,float lx,float ly)` | Convierte el punto en coordenadas locales del objeto (`lx`, `ly`) a la celda de la capa indicada, donde la celda (x, y) ocupa [x, x+1] en X y [-(y+1), -y] en Y. Devuelve vacío si la capa no existe, el punto no es finito o cae fuera de la grilla. |
| `std::vector<CambioTile> pintar(Tilemap & tilemap,int capa,CeldaTilemap celda,std::uint32_t id)` | Pinta una celda de la capa con `id` (0 borra) y devuelve la lista de cambios efectivos, vacía si la celda está fuera de la capa o ya tenía ese valor. |
| `std::vector<CambioTile> rellenar(Tilemap & tilemap,int capa,CeldaTilemap celda,std::uint32_t id)` | Rellena con `id` la región contigua (cuatro vecinos) de celdas con el mismo valor que la celda inicial, mediante una pila explícita, y devuelve los cambios aplicados. No hace nada si la celda está fuera o ya tiene ese valor. |
| `std::vector<CambioTile> rectangulo(Tilemap & tilemap,int capa,CeldaTilemap a,CeldaTilemap b,std::uint32_t id)` | Pinta con `id` todas las celdas del rectángulo entre las esquinas `a` y `b`, incluidas y en cualquier orden, recortado a la capa. Devuelve los cambios efectivos. |
| `void deshacer(Tilemap & tilemap,const std::vector<CambioTile> & cambios)` | Recorre los cambios en orden inverso y restaura en cada celda su valor anterior. |
| `void rehacer(Tilemap & tilemap,const std::vector<CambioTile> & cambios)` | Recorre los cambios en orden y vuelve a aplicar en cada celda su valor nuevo. |

### [`Objetos/Componentes/Juego2D/PincelTilemap.cpp`](../../FunshiEngineGL/src/Objetos/Componentes/Juego2D/PincelTilemap.cpp)

#### Funciones libres e internas

| Función | Descripción |
|---|---|
| `bool dentro(const CapaTilemap & c,int x,int y)` | Devuelve `true` si la celda (`x`, `y`) está dentro de las dimensiones de la capa. |
| `void aplicarUna(Tilemap & tilemap,int capa,int x,int y,std::uint32_t id,std::vector<CambioTile> & cambios)` | Pinta la celda con `id` si su valor actual es distinto y agrega a `cambios` el registro con el valor anterior y el nuevo. |

### [`Objetos/Componentes/Juego2D/Tilemap.h`](../../FunshiEngineGL/src/Objetos/Componentes/Juego2D/Tilemap.h)

#### `struct CapaTilemap`

Capa de un `Tilemap`: nombre, visibilidad, si genera colisión, dimensiones y grilla de ids de tile (0 es celda vacía y el resto indexa el tileset), más una transformación local (posición, rotación en Z y escala en X e Y) respecto al objeto. Su `Transform` editable con gizmo no se serializa.

#### `class Tilemap`

Componente de mapa de baldosas 2D: guarda la ruta de un tileset externo en JSON con su atlas y colisiones por tile, y una lista de capas editables por celda. Hornea las capas visibles en una única malla en caché por revisión que consume el renderer, y su contador de revisión permite a render y física detectar cambios. No depende de OpenGL ni del motor de física.

| Función | Descripción |
|---|---|
| `Tilemap()` | Crea un tilemap sin tileset ni capas y le asigna un identificador de instancia único tomado de un contador atómico global. |
| `const std::string & getRutaTileset() const` | Devuelve la ruta del tileset asignado. |
| `void setRutaTileset(const std::string & ruta)` | Asigna la ruta del tileset, absoluta o relativa a los assets, y recarga sus metadatos. |
| `const Tileset & getTileset() const` | Devuelve el tileset cargado. |
| `bool tilesetValido() const` | Devuelve `true` si el tileset se cargó correctamente. |
| `const std::string & getUltimoErrorTileset() const` | Devuelve el mensaje del último error al cargar o guardar el tileset. |
| `void recargarTileset()` | Vuelve a leer desde disco el JSON del tileset de la ruta asignada, guarda el error si falla e incrementa la revisión. |
| `std::string rutaImagenTileset() const` | Devuelve la ruta absoluta de la imagen del atlas del tileset, o una cadena vacía si no hay ruta de tileset. |
| `int cantidadCapas() const` | Devuelve la cantidad de capas. |
| `const CapaTilemap * capa(int indice) const` | Devuelve la capa en `indice`, o `nullptr` si está fuera de rango. |
| `CapaTilemap * capa(int indice)` | Devuelve la capa modificable en `indice`, o `nullptr` si está fuera de rango. |
| `int agregarCapa(const std::string & nombre,int ancho,int alto,bool colision)` | Agrega una capa visible con todas sus celdas vacías y el `Transform` local inicializado, e incrementa la revisión. Devuelve su índice, o -1 si las dimensiones no están entre 1 y 4096 o ya hay 256 capas. |
| `bool eliminarCapa(int indice)` | Elimina la capa en `indice` e incrementa la revisión. Devuelve `false` si el índice es inválido. |
| `bool moverCapa(int indice,int nuevoIndice)` | Mueve la capa de `indice` a `nuevoIndice` e incrementa la revisión. Devuelve `false` si algún índice es inválido o son iguales. |
| `std::string generarNombreCapaUnico(const std::string & base="Capa") const` | Devuelve el primer nombre de la forma `<base> <n>` que no usa ninguna capa; con `base` vacía usa `Capa`. |
| `void setCapaVisible(int indice,bool visible)` | Cambia la visibilidad de la capa e incrementa la revisión si el valor cambió. |
| `void setCapaColision(int indice,bool colision)` | Indica si la capa genera colisión e incrementa la revisión si el valor cambió. |
| `void setCapaNombre(int indice,const std::string & nombre)` | Renombra la capa; un nombre vacío se reemplaza por `Capa`. |
| `void setCapaPosicion(int indice,float x,float y,float z)` | Asigna la posición local de la capa, actualiza su `Transform` e incrementa la revisión si cambió. |
| `void setCapaRotacionZ(int indice,float grados)` | Asigna la rotación en grados sobre Z de la capa, actualiza su `Transform` e incrementa la revisión si cambió. |
| `void setCapaEscala(int indice,float sx,float sy)` | Asigna la escala X e Y de la capa, forzando un valor absoluto mínimo de 0.0001 que conserva el signo; actualiza su `Transform` e incrementa la revisión si cambió. |
| `Transform * transformDeCapa(int indice)` | Devuelve el `Transform` local de la capa, creándolo y sincronizándolo si no existe, o `nullptr` si el índice es inválido. |
| `void sincronizarDesdeTransformCapa(int indice)` | Lee posición, rotación y escala del `Transform` de la capa (por ejemplo, tras manipularlo con el gizmo), toma solo el giro sobre Z, descarta valores no finitos y los aplica a la capa; luego normaliza la rotación y la escala del `Transform`. |
| `int capaConGizmoActivo() const` | Devuelve el índice de la capa con el gizmo habilitado, o -1 si ninguna. |
| `void setGizmoCapa(int indice,bool activo)` | Activa o desactiva el gizmo de la capa; al activarlo lo desactiva en las demás capas, de modo que solo una lo tiene. |
| `void matrizLocalCapa(int indice,float out[16]) const` | Escribe en `out` la matriz 4x4 en orden de columnas T(posición)·Rz(rotación)·S(escalaX, escalaY, 1) de la capa; si el índice es inválido deja la identidad. |
| `void pintar(int indice,int x,int y,std::uint32_t id)` | Asigna `id` a la celda (`x`, `y`) de la capa (0 la vacía) e incrementa la revisión si cambió; ignora celdas o capas inválidas. |
| `std::uint32_t tileEn(int indice,int x,int y) const` | Devuelve el id de la celda (`x`, `y`) de la capa, o 0 si la capa o la celda son inválidas. |
| `ColisionTile colisionDeTile(std::uint32_t id) const` | Devuelve la forma de colisión definida en el tileset para el tile `id`. |
| `bool fijarColisionTile(std::uint32_t id,const ColisionTile & colision,bool guardarEnDisco=true)` | Asigna la forma de colisión del tile `id` en el tileset, incrementa la revisión y, si `guardarEnDisco`, escribe el JSON del tileset. Devuelve `false` si el tileset es inválido, el id está fuera de rango o falla la escritura. |
| `std::uint64_t idInstancia() const` | Devuelve el identificador único de esta instancia en ejecución. |
| `std::uint64_t revision() const` | Devuelve el contador de revisión, que cambia con cada edición de tiles, capas o tileset. |
| `bool construirGeometria(Mesh & out) const` | Genera en `out` un quad por celda no vacía de cada capa visible, con la transformación de la capa, las UV del atlas y normal +Z, en espacio local (1 tile = 1 unidad, fila 0 arriba). Devuelve `false` si el tileset es inválido o no hay celdas pintadas. |
| `const Mesh & mallaHorneada() const` | Devuelve la malla horneada en caché, reconstruyéndola con `construirGeometria` solo si cambió la revisión; un mapa sin celdas devuelve una malla vacía. |
| `void onLoaded(GameObject & dueno) override` | Recarga el tileset desde disco al cargarse el objeto. |
| `void serializeComponent(std::ostream * file) override` | Escribe la firma `FTM1`, la versión 2, la ruta del tileset relativa al proyecto y, por capa, nombre, flags de visibilidad y colisión, dimensiones, transformación local y la grilla de ids. |
| `void deserializeComponent(std::istream * file) override` | Lee el formato con firma `FTM1` en versión 1 o 2, con ruta absoluta y hasta 256 capas de lado acotado a 4096; la versión 2 incluye la transformación de cada capa. Reinicia el tileset e incrementa la revisión. Con otra firma retrocede el flujo sin modificar nada. |

### [`Objetos/Componentes/Juego2D/Tilemap.cpp`](../../FunshiEngineGL/src/Objetos/Componentes/Juego2D/Tilemap.cpp)

#### Funciones libres e internas

| Función | Descripción |
|---|---|
| `vec3 transformarPuntoCapa(const CapaTilemap & c,float lx,float ly)` | Aplica al punto local (`lx`, `ly`) la escala, la rotación sobre Z y la traslación de la capa y devuelve el punto resultante en el espacio local del objeto. |
| `void escribirCadena(std::ostream * file,const std::string & texto)` | Escribe la longitud del texto como entero de 32 bits seguida de sus bytes. |
| `void leerCadena(std::istream * file,std::string & texto,std::size_t cota)` | Lee un texto precedido por su longitud de 32 bits; si la longitud supera `cota`, salta esos bytes y deja el texto vacío para no desalinear el flujo. |
| `void sincronizarTransformDesdeCapa(CapaTilemap & c)` | Crea el `Transform` local de la capa si no existe, con el gizmo desactivado, y le copia la posición, la rotación sobre Z y la escala de la capa. |

## Objetos/Componentes/Nucleo

Núcleo del sistema de componentes. Define la base `Component` con su serialización y ganchos, el `CatalogoComponentes` que describe cada tipo con sus creadores y paneles, y la `ComponentFactory` que crea componentes por nombre.

### [`Objetos/Componentes/Nucleo/CatalogoComponentes.h`](../../FunshiEngineGL/src/Objetos/Componentes/Nucleo/CatalogoComponentes.h)

#### `enum DimensionesComponente`

Dimensión de proyecto en la que un componente tiene sentido y se ofrece en el menú de agregar componente: `DosD`, `TresD` o `Ambas`.

#### `struct ContextoPanel`

Datos que reciben los creadores de paneles del inspector: el objeto inspeccionado y los servicios que inyecta la escena (`EditorController`, `AudioEngine`, dimensión del proyecto y vista previa de material, que puede ser `nullptr`).

#### `struct DescriptorComponente`

Metadatos de un tipo de componente en el catálogo: nombre de tipo (clave y nombre persistido), texto localizable y etiqueta en español, alias alternativo, dimensiones, submenú, icono, prerrequisito y su explicación, banderas `soloRaiz`, `permiteMultiples` y `esCollider`, y las funciones que crean el componente y su panel del inspector.

#### `class CatalogoComponentes`

Singleton con la tabla de todos los tipos de componente del motor, cada uno descrito por un `DescriptorComponente`. Lo consultan `ComponentFactory`, `Entity::addComponent` y el inspector para crear componentes y paneles, buscar tipos por nombre y aplicar la política de unicidad.

| Función | Descripción |
|---|---|
| `static const CatalogoComponentes & instancia()` | Devuelve la instancia única del catálogo, construida en el primer acceso. |
| `const std::vector<DescriptorComponente> & descriptores() const` | Devuelve la lista de descriptores de componentes en el orden en que se registraron. |
| `const DescriptorComponente * buscar(const std::string & nombre) const` | Normaliza el nombre al nombre simple de tipo (sin espacio de nombres ni prefijo `class`/`struct`) y devuelve el descriptor cuyo nombre o alias coincide, o `nullptr` si el tipo no está en el catálogo. |
| `bool puedeAgregar(const GameObject & objeto,const std::string & tipo) const` | Devuelve si el objeto admite una instancia nueva del tipo: siempre si el tipo permite múltiples, solo si no tiene ningún `Collider` cuando es un collider, y si no tiene ya un componente de ese tipo en los demás casos (incluidos los tipos fuera del catálogo). |
| `CatalogoComponentes()` | Registra los descriptores de todos los componentes del motor (transform, cámara, render 3D y 2D, terreno, sombras, colliders, cuerpo rígido, scripts, audio, efectos, animación e interfaz web y nativa) con su creador, panel, icono, dimensiones, submenú, prerrequisitos y banderas. |

#### Funciones libres e internas

| Función | Descripción |
|---|---|
| `inline bool dimensionesIncluyen(DimensionesComponente d,DimensionProyecto p)` | Devuelve `true` si las dimensiones del componente incluyen la dimensión del proyecto: siempre para `Ambas` y solo con coincidencia exacta para `DosD` o `TresD`. |

### [`Objetos/Componentes/Nucleo/Component.h`](../../FunshiEngineGL/src/Objetos/Componentes/Nucleo/Component.h)

#### `class Component`

Clase base abstracta de todos los componentes de un `GameObject`. Cada derivado implementa su serialización a un flujo binario (archivo o memoria) y puede reaccionar tras la carga (`onLoaded`) y en cada cuadro (`onUpdate`).

| Función | Descripción |
|---|---|
| `virtual void serializeComponent(std::ostream * fileNamePathContentObject) = 0` | Escribe el estado del componente en el flujo de salida; la implementa cada derivado. |
| `virtual void deserializeComponent(std::istream * fileNamePathContentObject) = 0` | Lee el estado del componente desde el flujo de entrada; la implementa cada derivado. |
| `virtual ~Component()` | Destructor virtual vacío. |
| `void saveComponent(std::ostream * fileNamePathContentObject)` | Punto de entrada del motor para guardar el componente: reenvía a `serializeComponent`. |
| `void loadComponent(std::istream * fileNamePathContentObject)` | Punto de entrada del motor para cargar el componente: reenvía a `deserializeComponent`. |
| `virtual void onLoaded(GameObject &)` | Gancho para aplicar el estado al dueño: al cargar una escena se invoca tras cargar y agregar todos los componentes del objeto, en el orden de lectura; al instanciar un prefab, justo después de cargar el componente y antes de agregarlo; la implementación base no hace nada. |
| `virtual void onUpdate(GameObject &,float)` | Gancho por cuadro que invoca `GameObject::update` con el dueño y el delta de tiempo; la implementación base no hace nada. |

#### Funciones libres e internas

| Función | Descripción |
|---|---|
| `inline bool flujoSalidaValido(const std::ostream * flujo)` | Devuelve `true` si el flujo de salida no es nulo ni está en estado `bad` y, si es un `std::ofstream`, está abierto; para otros flujos, si está en buen estado. |
| `inline bool flujoEntradaValido(const std::istream * flujo)` | Devuelve `true` si el flujo de entrada no es nulo ni está en estado `bad` y, si es un `std::ifstream`, está abierto; para otros flujos, si está en buen estado. |

### [`Objetos/Componentes/Nucleo/ComponentFactory.h`](../../FunshiEngineGL/src/Objetos/Componentes/Nucleo/ComponentFactory.h)

#### `class ComponentFactory`

Fábrica de componentes por nombre de tipo, usada al deserializar objetos; delega la creación en el `CatalogoComponentes`.

| Función | Descripción |
|---|---|
| `static std::unique_ptr<Component> create(const std::string & typeName,GameObject & owner)` | Busca el tipo en el catálogo y crea el componente para `owner` con su creador. Devuelve `nullptr` si el tipo no está registrado, no tiene creador o su prerrequisito no se cumple. |

## Objetos/Componentes/Render

Componentes de datos de apariencia que consume la capa de render: color plano, material con iluminación y texturas, materiales por región de malla, modelo 3D con capa de dibujo, modo de impostor y malla deformable, sprite 2D y skybox con niebla. Incluye las interfaces `IMaterial` e `IResolutorMateriales`, con las que el renderer obtiene el material de cada región sin depender de los componentes concretos.

### [`Objetos/Componentes/Render/Color.h`](../../FunshiEngineGL/src/Objetos/Componentes/Render/Color.h)

#### `class Color`

Componente que guarda un color RGB plano del objeto, expuesto como array RGBA con alfa 1. Se serializa con la firma `CLR1` y al cargarse copia el color al buffer `auxColor` del objeto dueño, que usa el inspector.

| Función | Descripción |
|---|---|
| `void serializeComponent(std::ostream * file) override` | Escribe la firma `CLR1`, la versión 1, el tamaño del bloque y los tres componentes RGB como `float`. |
| `void deserializeComponent(std::istream * file) override` | Lee el formato con firma `CLR1`, validando versión y tamaño (marca fallo en el flujo si no son válidos) y saltando bytes adicionales del bloque. Sin la firma, rebobina y lee el color con el codec de la biblioteca de escenas mediante `AdaptadorFlujo`. Informa en `std::cerr` si el flujo no es válido. |
| `Color()` | Crea el componente con color negro y alfa 1. |
| `void setColor(const color cor)` | Asigna los tres primeros componentes de `cor` como color RGB y fija el alfa en 1. |
| `void setColor(float r,float g,float b)` | Asigna el color RGB y fija el alfa en 1. |
| `void onLoaded(GameObject & owner) override` | Copia el color RGBA al array `auxColor` del objeto dueño tras la carga. |
| `const float * getColor() const` | Devuelve un puntero al array interno RGBA de cuatro `float`. |

### [`Objetos/Componentes/Render/IMaterial.h`](../../FunshiEngineGL/src/Objetos/Componentes/Render/IMaterial.h)

#### `class IMaterial`

Interfaz de solo lectura de un material para la capa de render: colores ambiente, difuso, especular y de emisión, brillo, rutas de las texturas difusa, especular, normal y de emisión, escala y desplazamiento UV, doble cara, modo de transparencia con umbral de recorte y shaders personalizados opcionales. La implementa `Material`; las propiedades opcionales tienen implementación por defecto.

| Función | Descripción |
|---|---|
| `virtual ~IMaterial() = default` | Destructor virtual por defecto. |
| `virtual const float * getAmbient() const = 0` | Devuelve el color ambiente RGBA del material. |
| `virtual const float * getDiffuse() const = 0` | Devuelve el color difuso RGBA del material; el canal alfa es la opacidad. |
| `virtual const float * getSpecular() const = 0` | Devuelve el color especular RGBA del material. |
| `virtual const float * getEmission() const = 0` | Devuelve el color de emisión RGBA del material. |
| `virtual float getShininess() const = 0` | Devuelve el exponente de brillo especular. |
| `virtual const std::string & getDiffuseMapPath() const = 0` | Devuelve la ruta de la textura difusa; vacía si no hay. |
| `virtual const std::string & getSpecularMapPath() const = 0` | Devuelve la ruta de la textura especular; vacía si no hay. |
| `virtual const std::string & getNormalMapPath() const = 0` | Devuelve la ruta del mapa de normales; vacía si no hay. |
| `virtual const std::string & getEmissionMapPath() const = 0` | Devuelve la ruta de la textura de emisión; vacía si no hay. |
| `virtual bool hasDiffuseMap() const = 0` | Devuelve `true` si el material tiene textura difusa. |
| `virtual bool hasSpecularMap() const = 0` | Devuelve `true` si el material tiene textura especular. |
| `virtual bool hasNormalMap() const = 0` | Devuelve `true` si el material tiene mapa de normales. |
| `virtual bool hasEmissionMap() const = 0` | Devuelve `true` si el material tiene textura de emisión. |
| `virtual const float * getUvScale() const` | Devuelve la escala de las coordenadas UV; por defecto (1, 1). |
| `virtual const float * getUvOffset() const` | Devuelve el desplazamiento de las coordenadas UV; por defecto (0, 0). |
| `virtual bool esDobleCara() const` | Devuelve `true` si las caras traseras deben dibujarse aunque el proyecto descarte caras traseras; por defecto `false`. |
| `virtual ModoTransparencia modoTransparencia() const` | Devuelve el modo de transparencia del material; por defecto `Opaco`. |
| `virtual float umbralRecorteAlfa() const` | Devuelve el umbral de alfa usado en el modo de recorte; por defecto 0.5. |
| `virtual const std::string & getShaderFragmentPath() const` | Devuelve la ruta del shader de fragmentos personalizado; por defecto vacía, lo que indica el shader estándar de mallas. |
| `virtual const std::string & getShaderVertexPath() const` | Devuelve la ruta del shader de vértices personalizado; por defecto vacía. |
| `virtual bool hasCustomShader() const` | Devuelve `true` si el material define alguna ruta de shader personalizado, de fragmentos o de vértices. |
| `virtual std::uint64_t revision() const` | Devuelve la revisión del contenido del material: cambia con cada cambio de valor y no se repite entre materiales ni entre cambios, así que identifica un contenido. 0 indica que el material no lleva revisión y el renderer no guarda nada calculado a partir de él. Por defecto 0. |

#### `enum IMaterial::ModoTransparencia`

Modo de transparencia de la superficie: `Opaco` ignora el alfa, `RecorteAlfa` descarta fragmentos con alfa bajo el umbral en la pasada opaca y `Transparente` mezcla por alfa, ordenado de atrás hacia adelante y sin escribir profundidad.

### [`Objetos/Componentes/Render/IResolutorMateriales.h`](../../FunshiEngineGL/src/Objetos/Componentes/Render/IResolutorMateriales.h)

#### `class IResolutorMateriales`

Interfaz que decide qué `IMaterial` corresponde a cada región de la malla de un objeto. El renderer la consulta por región sin saber si el objeto tiene un material único, materiales por región o ninguno; `ResolvedorMateriales` es la implementación.

| Función | Descripción |
|---|---|
| `virtual ~IResolutorMateriales() = default` | Destructor virtual por defecto. |
| `virtual const IMaterial * materialDeRegion(const GameObject * objeto,const std::string & nombreRegion) const = 0` | Devuelve el material de la región `nombreRegion` del objeto, o `nullptr` si no hay ninguno; en ese caso el renderer usa el color del objeto o valores por defecto. |

### [`Objetos/Componentes/Render/Material.h`](../../FunshiEngineGL/src/Objetos/Componentes/Render/Material.h)

#### `class Material`

Componente de material de un objeto que implementa `IMaterial`: colores del modelo de iluminación, brillo, rutas de las cuatro texturas, escala y desplazamiento UV, doble cara, modo de transparencia con umbral y rutas de shaders personalizados. Solo contiene datos; se serializa con firmas `FMtC`, `FMtD` o `FMtE` según los campos usados y lee también los formatos `FMtA`, `FMtB` y sin firma. Cada setter, la lectura de disco y el constructor le dan una revisión nueva de un contador global.

| Función | Descripción |
|---|---|
| `void leerPathTextura(std::istream * file,std::string & out)` | Lee una ruta precedida por su longitud de 32 bits y la convierte a absoluta. Si la longitud supera 4096 bytes salta esos bytes y deja la ruta vacía. |
| `void tocar()` | Asigna a la revisión un valor nuevo de un contador global atómico; lo llaman el constructor, cada setter y `deserializeComponent`. |
| `void serializeComponent(std::ostream * file) override` | Escribe la firma (`FMtE` si usa transparencia, umbral distinto de 0.5 o shaders propios; `FMtD` si es de doble cara; si no `FMtC`), los colores, el brillo, las cuatro rutas de textura relativas, la escala y el desplazamiento UV y, según la firma, el byte de banderas y los datos de transparencia y shaders. |
| `void deserializeComponent(std::istream * file) override` | Detecta la firma y lee colores y brillo; según el formato lee las cuatro texturas, la escala y el desplazamiento UV (una escala nula pasa a 1), la doble cara, la transparencia y los shaders, o solo la textura difusa con `FMtA`. Sin firma rebobina y lee solo colores y brillo. Los campos ausentes quedan por defecto. |
| `Material()` | Crea el material con ambiente 0.25, difuso blanco opaco, especular 0.5, sin emisión, brillo 32, escala UV 1 y desplazamiento 0. |
| `void setAmbient(float r,float g,float b)` | Asigna el color ambiente RGB con alfa 1. |
| `void setDiffuse(float r,float g,float b)` | Asigna el color difuso RGB sin modificar la opacidad. |
| `void setDiffuseRgba(float r,float g,float b,float a)` | Asigna el color difuso RGB y la opacidad mediante `setOpacidad`. |
| `void setOpacidad(float a)` | Asigna el alfa del color difuso acotado a [0, 1]; un valor no finito se convierte en 1. |
| `float getOpacidad() const` | Devuelve la opacidad, el canal alfa del color difuso. |
| `void setSpecular(float r,float g,float b)` | Asigna el color especular RGB con alfa 1. |
| `void setEmission(float r,float g,float b)` | Asigna el color de emisión RGB con alfa 1. |
| `void setShininess(float value)` | Asigna el exponente de brillo especular. |
| `void setUvScale(float u,float v)` | Asigna la escala UV; un componente igual a 0 se reemplaza por 1. |
| `void setUvOffset(float u,float v)` | Asigna el desplazamiento UV. |
| `const float * getAmbient() const override` | Devuelve el color ambiente RGBA. |
| `const float * getDiffuse() const override` | Devuelve el color difuso RGBA. |
| `const float * getSpecular() const override` | Devuelve el color especular RGBA. |
| `const float * getEmission() const override` | Devuelve el color de emisión RGBA. |
| `float getShininess() const override` | Devuelve el exponente de brillo. |
| `const float * getUvScale() const override` | Devuelve la escala UV del material. |
| `const float * getUvOffset() const override` | Devuelve el desplazamiento UV del material. |
| `void setDiffuseMapPath(const std::string & path)` | Asigna la ruta de la textura difusa; vacía la quita. |
| `void setSpecularMapPath(const std::string & path)` | Asigna la ruta de la textura especular; vacía la quita. |
| `void setNormalMapPath(const std::string & path)` | Asigna la ruta del mapa de normales; vacía lo quita. |
| `void setEmissionMapPath(const std::string & path)` | Asigna la ruta de la textura de emisión; vacía la quita. |
| `const std::string & getDiffuseMapPath() const override` | Devuelve la ruta de la textura difusa. |
| `const std::string & getSpecularMapPath() const override` | Devuelve la ruta de la textura especular. |
| `const std::string & getNormalMapPath() const override` | Devuelve la ruta del mapa de normales. |
| `const std::string & getEmissionMapPath() const override` | Devuelve la ruta de la textura de emisión. |
| `bool hasDiffuseMap() const override` | Devuelve `true` si hay ruta de textura difusa. |
| `bool hasSpecularMap() const override` | Devuelve `true` si hay ruta de textura especular. |
| `bool hasNormalMap() const override` | Devuelve `true` si hay ruta de mapa de normales. |
| `bool hasEmissionMap() const override` | Devuelve `true` si hay ruta de textura de emisión. |
| `bool esDobleCara() const override` | Devuelve `true` si el material es de doble cara. |
| `void setDobleCara(bool valor)` | Indica si el material dibuja sus caras traseras. |
| `ModoTransparencia modoTransparencia() const override` | Devuelve el modo de transparencia del material. |
| `void setModoTransparencia(ModoTransparencia modo)` | Asigna el modo de transparencia. |
| `void setModoTransparencia(std::uint8_t modo)` | Asigna el modo de transparencia a partir de su valor numérico; valores mayores que 2 se convierten en `Opaco`. |
| `float umbralRecorteAlfa() const override` | Devuelve el umbral de recorte alfa. |
| `void setUmbralRecorteAlfa(float umbral)` | Asigna el umbral de recorte alfa acotado a [0.01, 0.99]; un valor no finito se convierte en 0.5. |
| `void setShaderFragmentPath(const std::string & path)` | Asigna la ruta del shader de fragmentos personalizado. |
| `void setShaderVertexPath(const std::string & path)` | Asigna la ruta del shader de vértices personalizado. |
| `const std::string & getShaderFragmentPath() const override` | Devuelve la ruta del shader de fragmentos personalizado. |
| `const std::string & getShaderVertexPath() const override` | Devuelve la ruta del shader de vértices personalizado. |
| `std::uint64_t revision() const override` | Devuelve la revisión actual del contenido del material (nunca 0). |

### [`Objetos/Componentes/Render/Material.cpp`](../../FunshiEngineGL/src/Objetos/Componentes/Render/Material.cpp)

#### Funciones libres e internas

| Función | Descripción |
|---|---|
| `void escribirPath(std::ostream * file,const std::string & path)` | Escribe `path` en el flujo binario como un largo `uint32_t` seguido de sus bytes. |

### [`Objetos/Componentes/Render/Materiales.h`](../../FunshiEngineGL/src/Objetos/Componentes/Render/Materiales.h)

#### `class Materiales`

Componente de materiales por región: asocia a cada región de la malla, identificada por el nombre que declara el archivo del modelo, un `Material` propio. Guarda también la región seleccionada en el editor y se serializa con la firma `FMtR`.

| Función | Descripción |
|---|---|
| `void leerRegion(std::istream * file,Region & region)` | Lee el nombre de una región (si supera 256 bytes salta esos bytes y la deja sin nombre) y carga su material con `loadComponent`. |
| `void escribirRegion(std::ostream * file,const Region & region)` | Escribe la longitud y el nombre de la región seguidos de su material; si la región no tiene material escribe uno por defecto para mantener el formato. |
| `void serializeComponent(std::ostream * file) override` | Escribe la firma `FMtR`, la cantidad de regiones y cada región con su material. |
| `void deserializeComponent(std::istream * file) override` | Vacía las regiones y, si la firma es `FMtR`, lee hasta 1024 regiones descartando las que quedan sin nombre. Con firma desconocida rebobina el flujo y deja el componente vacío; informa los problemas en `std::cerr`. |
| `Materiales()` | Crea el componente sin regiones y sin región seleccionada. |
| `const std::vector<Region> & regiones() const` | Devuelve las regiones en el orden en que se agregaron. |
| `std::size_t cantidadRegiones() const` | Devuelve la cantidad de regiones. |
| `bool agregarRegion(const std::string & nombre)` | Agrega una región con un material por defecto. Devuelve `false` si el nombre está vacío o ya existe. |
| `bool quitarRegion(const std::string & nombre)` | Quita la región con ese nombre y ajusta la selección si queda fuera de rango. Devuelve `false` si no existe. |
| `const Region * region(const std::string & nombre) const` | Devuelve la región con ese nombre, o `nullptr` si no existe. |
| `Region * region(const std::string & nombre)` | Devuelve la región modificable con ese nombre, o `nullptr` si no existe. |
| `const Material * materialDe(const std::string & nombre) const` | Devuelve el material de la región con ese nombre, o `nullptr` si no existe. |
| `Material * materialDe(const std::string & nombre)` | Devuelve el material modificable de la región con ese nombre, o `nullptr` si no existe. |
| `int sincronizarCon(const std::vector<std::string> & nombres)` | Agrega con material por defecto las regiones de `nombres` que faltan, sin quitar las existentes, y devuelve cuántas agregó. |
| `void setRegionSeleccionada(int indice)` | Asigna el índice de la región que se edita en el panel. |
| `int regionSeleccionada() const` | Devuelve el índice de la región seleccionada, o -1 si no hay. |

#### `struct Materiales::Region`

Región de malla con su nombre y el `Material` que posee.

### [`Objetos/Componentes/Render/Model.h`](../../FunshiEngineGL/src/Objetos/Componentes/Render/Model.h)

#### `class Model`

Componente de modelo 3D: guarda la ruta del asset y la malla cargada, compartida mediante el `AssetManager` cuando está inyectado o cargada con Assimp en otro caso. Define la capa de dibujo, una prioridad de profundidad de -8 a 8 y el modo de impostor, y permite una copia dinámica de la malla para deformarla en ejecución. Se serializa con la firma `MDL1`.

| Función | Descripción |
|---|---|
| `void cargarMalla()` | Descarta la malla actual y la dinámica y carga la de la ruta, desde el `AssetManager` si está inyectado o con `AssimpMeshLoader` si no. Si la carga lanza una excepción, la registra en diagnósticos y en `std::cerr` y deja el modelo sin malla. |
| `void setPath(std::string path)` | Copia la ruta del asset, truncada a 4095 caracteres, y carga la malla inmediatamente. |
| `std::string getPath()` | Devuelve la ruta del asset del modelo. |
| `std::uint8_t capaDibujo() const` | Devuelve la capa de dibujo como entero: 0 mundo, 1 primer plano, 2 overlay 3D. |
| `void setCapaDibujo(std::uint8_t capa)` | Asigna la capa de dibujo; valores mayores que 2 se convierten en 2. |
| `std::int8_t prioridadRender() const` | Devuelve la prioridad de render, de -8 a 8; mayor se dibuja delante en caso de solapamiento. |
| `void setPrioridadRender(int prioridad)` | Asigna la prioridad de render acotada a [-8, 8]. |
| `bool esPrimerPlano() const` | Devuelve `true` si el modelo está en la capa de primer plano. |
| `void setPrimerPlano(bool primerPlano)` | Coloca el modelo en la capa de primer plano o en la de mundo. |
| `ModoImpostor modoImpostor() const` | Devuelve el modo de impostor del modelo. |
| `void setModoImpostor(ModoImpostor modo)` | Asigna el modo de impostor. |
| `void setModoImpostor(std::uint8_t modo)` | Asigna el modo de impostor a partir de su valor numérico; valores mayores que 2 se convierten en `Automatico`. |
| `void setAssetManager(AssetManager * assets)` | Inyecta el gestor de assets con el que las próximas cargas comparten mallas en caché. |
| `void setRegistroDiagnosticos(RegistroDiagnosticos * registro)` | Inyecta el registro donde se informan los errores de carga de malla. |
| `const Mesh * getMesh() const` | Devuelve la malla activa: la dinámica si existe y si no la compartida, o `nullptr` si no hay malla cargada. |
| `bool esMallaDinamica() const` | Devuelve `true` si el modelo usa una copia dinámica de la malla. |
| `bool habilitarMallaDinamica()` | Crea una copia modificable de la malla compartida con un identificador de instancia nuevo y revisión de geometría 1. Devuelve `true` si ya existía o se creó, y `false` si no hay malla cargada. |
| `void asignarMallaDinamica(std::shared_ptr<Mesh> malla)` | Usa `malla` como malla dinámica, fijando su revisión de geometría en al menos 1; con `nullptr` descarta la malla dinámica. |
| `std::size_t cantidadVertices() const` | Devuelve la cantidad de vértices de la malla activa, o 0 si no hay malla. |
| `std::size_t leerVertices(float * salidaXyz,std::size_t maxVertices,std::size_t * cantidadTotal=nullptr) const` | Copia en `salidaXyz` las coordenadas XYZ de hasta `maxVertices` vértices de la malla activa y devuelve cuántos copió; si se pasa `cantidadTotal`, escribe ahí el total de vértices. |
| `bool actualizarVerticesDinamicos(const float * xyz,std::size_t cantidadVertices,bool recalcularNormales=true)` | Reemplaza las posiciones de la malla dinámica, creándola si hace falta, con los valores XYZ dados; opcionalmente recalcula normales y tangentes e incrementa la revisión de geometría. Devuelve `false` si la cantidad no coincide, hay valores no finitos o no hay malla. |
| `const std::vector<vec3> & getVertices() const` | Devuelve los vértices en espacio local de la malla activa, o una referencia a un vector vacío estático si no hay malla. |
| `bool getBoundingBox(vec3 & outMin,vec3 & outMax) const` | Calcula la caja delimitadora local de la malla activa en `outMin` y `outMax`. Devuelve `false` si no hay malla o no pudo calcularse. |
| `void serializeComponent(std::ostream * fileNamePathContentObject) override` | Escribe la firma `MDL1`, la versión mínima necesaria (1 a 4), el tamaño del bloque y la ruta relativa al proyecto, seguida de los bytes de capa, prioridad e impostor solo cuando difieren de sus valores por defecto. |
| `void deserializeComponent(std::istream * fileNamePathContentObject) override` | Con la firma `MDL1` valida versión y tamaño (marca fallo en el flujo si son inválidos o la ruta supera 4096 bytes), lee la ruta como absoluta y los campos opcionales según la versión, y salta al final del bloque. Sin firma rebobina y lee una ruta precedida por un `size_t`. |
| `void onLoaded(GameObject & owner) override` | Carga la malla de la ruta tras deserializar el componente. |

#### `enum Model::CapaDibujo`

Capa de dibujo 3D del modelo: `Mundo` (profundidad y proyección principales), `PrimerPlano` (limpia profundidad y usa la proyección de primer plano) y `Overlay3D` (limpia profundidad después del primer plano).

#### `enum Model::ModoImpostor`

Uso del impostor (cartel con mapa de normales horneado) en lugar de la malla: `Automatico` según la configuración de rendimiento del proyecto, `Siempre` a cualquier distancia, o `Nunca`.

### [`Objetos/Componentes/Render/ResolvedorMateriales.h`](../../FunshiEngineGL/src/Objetos/Componentes/Render/ResolvedorMateriales.h)

#### `class ResolvedorMateriales`

Implementación de `IResolutorMateriales`: para cada región devuelve primero el material de esa región en el componente `Materiales`, luego el `Material` único del objeto y, si no hay ninguno, `nullptr`.

| Función | Descripción |
|---|---|
| `const IMaterial * materialDeRegion(const GameObject * objeto,const std::string & nombreRegion) const override` | Devuelve el material de la región en el componente `Materiales` del objeto, o el `Material` único del objeto si la región no tiene, o `nullptr` si el objeto es nulo o no tiene material. |

### [`Objetos/Componentes/Render/Skybox.h`](../../FunshiEngineGL/src/Objetos/Componentes/Render/Skybox.h)

#### `class Skybox`

Componente de cielo: rutas de las seis caras de un cubemap (+X, -X, +Y, -Y, +Z, -Z) que, si es visible, reemplaza el degradado del cielo, y una niebla atmosférica opcional con color y distancias de inicio y fin aplicada a las mallas 3D. El primer skybox visible de la escena es el que se usa.

| Función | Descripción |
|---|---|
| `void serializeComponent(std::ostream * file) override` | Escribe las seis rutas de las caras relativas al proyecto y la visibilidad, seguidas de un bloque con firma `FSk2` con la niebla: activación, color, inicio y fin. |
| `void deserializeComponent(std::istream * file) override` | Acepta la firma `FSk2` al inicio o al final: lee las seis rutas como absolutas y la visibilidad, restablece la niebla por defecto y lee sus datos si encuentra la firma. |
| `Skybox() = default` | Constructor por defecto: sin caras asignadas, visible y con la niebla desactivada (color arena, inicio 22 y fin 95). |
| `const std::string & getCaraMasX() const` | Devuelve la ruta de la cara +X (derecha) del cubemap. |
| `void setCaraMasX(const std::string & s)` | Asigna la ruta de la cara +X (derecha). |
| `const std::string & getCaraMenosX() const` | Devuelve la ruta de la cara -X (izquierda) del cubemap. |
| `void setCaraMenosX(const std::string & s)` | Asigna la ruta de la cara -X (izquierda). |
| `const std::string & getCaraMasY() const` | Devuelve la ruta de la cara +Y (superior) del cubemap. |
| `void setCaraMasY(const std::string & s)` | Asigna la ruta de la cara +Y (superior). |
| `const std::string & getCaraMenosY() const` | Devuelve la ruta de la cara -Y (inferior) del cubemap. |
| `void setCaraMenosY(const std::string & s)` | Asigna la ruta de la cara -Y (inferior). |
| `const std::string & getCaraMasZ() const` | Devuelve la ruta de la cara +Z (frontal) del cubemap. |
| `void setCaraMasZ(const std::string & s)` | Asigna la ruta de la cara +Z (frontal). |
| `const std::string & getCaraMenosZ() const` | Devuelve la ruta de la cara -Z (trasera) del cubemap. |
| `void setCaraMenosZ(const std::string & s)` | Asigna la ruta de la cara -Z (trasera). |
| `bool getVisible() const` | Devuelve `true` si el cubemap debe dibujarse. |
| `void setVisible(bool v)` | Muestra u oculta el cubemap. |
| `bool getFogEnabled() const` | Devuelve `true` si la niebla está activa. |
| `void setFogEnabled(bool v)` | Activa o desactiva la niebla. |
| `const float * getFogColor() const` | Devuelve el color RGB de la niebla. |
| `void setFogColor(float r,float g,float b)` | Asigna el color RGB de la niebla. |
| `float getFogStart() const` | Devuelve la distancia a la que empieza la niebla. |
| `void setFogStart(float v)` | Asigna la distancia a la que empieza la niebla. |
| `float getFogEnd() const` | Devuelve la distancia a la que la niebla es completa. |
| `void setFogEnd(float v)` | Asigna la distancia a la que la niebla es completa. |

### [`Objetos/Componentes/Render/SpriteRenderer.h`](../../FunshiEngineGL/src/Objetos/Componentes/Render/SpriteRenderer.h)

#### `class SpriteRenderer`

Componente de sprite 2D: estado editable de un quad texturizado centrado en el objeto (ruta de textura, tinte RGBA, tamaño en unidades de mundo, región UV, espejado horizontal y filtrado cercano). Lo dibuja la pasada de sprites del renderer de escena, con la transformación del objeto; se serializa con firma `FSp2`.

| Función | Descripción |
|---|---|
| `SpriteRenderer()` | Constructor por defecto: sin textura, tinte blanco opaco, tamaño 1x1, región UV completa, sin espejado y con filtrado lineal. |
| `void setRutaTextura(const std::string & ruta)` | Asigna la ruta de la textura del sprite. |
| `const std::string & getRutaTextura() const` | Devuelve la ruta de la textura del sprite. |
| `const float * getTint() const` | Devuelve el tinte RGBA; su alfa multiplica el de la textura. |
| `void setTint(float r,float g,float b,float a)` | Asigna el tinte RGBA del sprite. |
| `const float * getTamano() const` | Devuelve el ancho y el alto del sprite en unidades de mundo. |
| `void setTamano(float ancho,float alto)` | Asigna el ancho y el alto del sprite en unidades de mundo. |
| `const float * getUvRect() const` | Devuelve la región de la textura (u0, v0, u1, v1) que muestra el sprite. |
| `void setUvRect(float u0,float v0,float u1,float v1)` | Asigna la región de la textura que muestra el sprite, por ejemplo un fotograma de una planilla. |
| `bool getFlipX() const` | Devuelve `true` si el sprite se espeja horizontalmente. |
| `void setFlipX(bool flip)` | Activa o desactiva el espejado horizontal del sprite. |
| `bool getFiltroCercano() const` | Devuelve `true` si la textura se muestrea con filtrado cercano (`GL_NEAREST`). |
| `void setFiltroCercano(bool cercano)` | Elige entre filtrado cercano y lineal para la textura. |
| `void serializeComponent(std::ostream * file) override` | Escribe la firma `FSp2`, el tinte, el tamaño, la región UV, la ruta de textura relativa al proyecto y un byte de banderas con el filtrado cercano. |
| `void deserializeComponent(std::istream * file) override` | Lee el tinte, el tamaño y la región UV; con firma `FSp1` o `FSp2` lee además la ruta (convertida a absoluta y descartada si supera 4096 bytes), y con `FSp2` el filtrado cercano. Sin firma rebobina y no lee ruta. |

### [`Objetos/Componentes/Render/SpriteRenderer.cpp`](../../FunshiEngineGL/src/Objetos/Componentes/Render/SpriteRenderer.cpp)

#### Funciones libres e internas

| Función | Descripción |
|---|---|
| `void escribirPath(std::ostream * file,const std::string & path)` | Escribe `path` en el flujo binario como un largo `uint32_t` seguido de sus bytes. |
| `void leerPath(std::istream * file,std::string & path)` | Lee del flujo binario una ruta escrita como largo `uint32_t` más bytes y la convierte en absoluta con `EditorConfig::absolutizarRuta`. Si el largo supera `kMaxSpritePathLength`, salta el bloque y deja `path` vacío. |

## Objetos/Componentes/RigidBody

Componente `RigidBody` que conecta un `GameObject` con la simulación física de Bullet: posee el `btRigidBody` construido sobre la forma del `Collider` (y de los colliders hijos sin cuerpo propio, como forma compuesta), sincroniza la pose entre la física y el `Transform` y expone masa, gravedad, fricción, bloqueos por eje, sensor, capas, CCD e impulsos. Incluye la serialización binaria de su estado.

### [`Objetos/Componentes/RigidBody/RigidBody.h`](../../FunshiEngineGL/src/Objetos/Componentes/RigidBody/RigidBody.h)

#### `class RigidBody`

Componente de cuerpo físico que posee su `btRigidBody`, su `btDefaultMotionState` y, si hay colliders hijos sin cuerpo, una `btCompoundShape`; la forma base la presta el `Collider` asociado. Sincroniza la pose en ambos sentidos con el `Transform`, aplica masa, gravedad por cuerpo, fricción, bloqueos por eje, sensor, capa de colisión, CCD y reposo, y ofrece impulsos y velocidades para scripts.

| Función | Descripción |
|---|---|
| `void serializeComponent(std::ostream * fileNamePathContentObject) override` | Escribe el marcador del componente, la revisión de formato (4 si capa, CCD o reposo difieren de sus valores por defecto, 3 en otro caso), estado activo, masa, posición, rotación, gravedad, fricción, bloqueos por eje, sensor y, en la revisión 4, capa, CCD y reposo. |
| `void deserializeComponent(std::istream * fileNamePathContentObject) override` | Lee el estado con `leerEstado` y después recrea el cuerpo físico con `createRigidBody`. |
| `void leerEstado(std::istream * fileNamePathContentObject)` | Lee el estado guardado: con el marcador del componente interpreta los campos según la revisión de formato (1 a 4), aplicando valores por defecto a los ausentes y acotando capa y CCD; sin marcador rebobina y lee solo masa, posición y rotación. Marca `failbit` si la revisión es desconocida. |
| `void aplicarPropiedades()` | Aplica al `btRigidBody` la fricción, los factores lineal y angular según los bloqueos, el indicador de sin respuesta de contacto si es sensor, los parámetros de CCD, el modo de reposo (según el cuerpo y la configuración del proyecto) y la gravedad escalada o nula. |
| `RigidBody(Collider * collider,float mass)` | Guarda el collider y la masa, inicializa la pose en el origen con rotación identidad y crea el cuerpo físico con `createRigidBody`. |
| `~RigidBody()` | Destructor por defecto: libera el `btRigidBody`, el motion state y la forma compuesta propios. |
| `void createRigidBody()` | Descarta el cuerpo anterior y, si hay collider con forma, crea un `btRigidBody` en la pose global del collider con su escala, agrupando en una `btCompoundShape` los colliders hijos sin cuerpo propio. Calcula la inercia con la masa efectiva, se registra como puntero de usuario, desactiva la simulación si no está activo y aplica sus propiedades. |
| `void detachCollider()` | Desasocia el collider y destruye el cuerpo físico, dejando el componente inerte. Debe llamarse con el cuerpo ya retirado del mundo de física. |
| `void setCollider(Collider * nuevoCollider)` | Reemplaza el collider asociado, invalida la última sincronización y recrea el cuerpo físico. Debe llamarse con el cuerpo fuera del mundo de física. |
| `void syncPhysicsToGameObject()` | Copia la pose simulada al objeto: sin padre escribe la posición en el collider; con padre reconstruye la pose global del dueño a partir del cuerpo y del desplazamiento local del collider y escribe solo posición y rotación. Omite el cálculo si nada cambió y conserva el `Transform` si el resultado no es finito. |
| `void syncGameObjectToPhysics(bool restablecerVelocidades=true)` | Lleva al cuerpo físico la pose y la escala globales actuales del collider, solo si cambiaron o se pide `restablecerVelocidades` (que además pone en cero las velocidades). Actualiza las formas compuestas, activa o suspende el cuerpo según su estado y marca la AABB como desactualizada. |
| `bool estaActivo() const` | Devuelve el indicador de activo propio del componente. |
| `void setActivo(bool activo)` | Cambia el indicador de activo; si la simulación queda activa reactiva el cuerpo y lo sincroniza desde el objeto, y si no la suspende y pone en cero las velocidades. |
| `void setDuenoActivo(bool activo)` | Registra si el `GameObject` dueño está activo en la jerarquía; reactiva y sincroniza el cuerpo o suspende la simulación y anula velocidades según el estado resultante. |
| `bool estaSimulacionActiva() const` | Devuelve `true` si el componente y su dueño están activos. |
| `bool fijarVelocidadHorizontal(float x,float z)` | Asigna las componentes X y Z de la velocidad lineal conservando la Y y activa el cuerpo. Devuelve `false` solo si no hay cuerpo; si la simulación está inactiva o los valores no son finitos no cambia nada y devuelve `true`. |
| `bool saltar(float velocidad)` | Si el cuerpo está apoyado en el suelo, asigna la velocidad vertical, lo activa y marca que dejó el suelo. Devuelve `false` si no hay cuerpo, la simulación está inactiva, no está en el suelo o el valor no es finito. |
| `bool aplicarImpulso(float x,float y,float z)` | Aplica un impulso en el centro de masa y activa el cuerpo. Devuelve `false` si no hay cuerpo, la simulación está inactiva, la masa efectiva no es positiva o algún valor no es finito. |
| `bool aplicarImpulsoEnPunto(float ix,float iy,float iz,float px,float py,float pz)` | Aplica el impulso (`ix`, `iy`, `iz`) en el punto de mundo (`px`, `py`, `pz`), generando también rotación, y activa el cuerpo. Devuelve `false` en las mismas condiciones que `aplicarImpulso`. |
| `bool aplicarTorque(float x,float y,float z)` | Aplica un impulso de torque y activa el cuerpo. Devuelve `false` si no hay cuerpo, la simulación está inactiva, la masa efectiva no es positiva o algún valor no es finito. |
| `bool fijarVelocidadLineal(float x,float y,float z)` | Asigna la velocidad lineal y activa el cuerpo. Devuelve `false` si no hay cuerpo dinámico activo o algún valor no es finito. |
| `bool obtenerVelocidadLineal(float * outX,float * outY,float * outZ) const` | Escribe la velocidad lineal en los punteros no nulos. Devuelve `false` si no hay cuerpo. |
| `bool fijarVelocidadAngular(float x,float y,float z)` | Asigna la velocidad angular y activa el cuerpo. Devuelve `false` si no hay cuerpo dinámico activo o algún valor no es finito. |
| `bool obtenerVelocidadAngular(float * outX,float * outY,float * outZ) const` | Escribe la velocidad angular en los punteros no nulos. Devuelve `false` si no hay cuerpo. |
| `void actualizarEstadoSuelo(bool apoyado)` | Registra si el cuerpo está apoyado en el suelo, condición que usa `saltar`. |
| `float masa() const` | Devuelve la masa configurada (0 significa estático). |
| `float masaEfectiva() const` | Devuelve la masa con la que se simula: 0 si el collider solo admite ser estático (por ejemplo, un terreno) y la masa configurada en otro caso. |
| `bool fijarMasa(float masa)` | Asigna la masa (negativa se toma como 0), recalcula la inercia y el indicador de objeto estático del cuerpo y lo activa. Devuelve `false` si el valor no es finito. |
| `bool usaGravedad() const` | Devuelve `true` si el cuerpo es acelerado por la gravedad del mundo. |
| `void fijarUsoGravedad(bool usar)` | Activa o desactiva la gravedad para este cuerpo y aplica las propiedades. |
| `float escalaGravedad() const` | Devuelve el factor que multiplica la gravedad del mundo para este cuerpo. |
| `bool fijarEscalaGravedad(float escala)` | Asigna el factor de gravedad y aplica las propiedades. Devuelve `false` si el valor no es finito. |
| `float friccion() const` | Devuelve la fricción de contacto (0 desliza). |
| `bool fijarFriccion(float friccion)` | Asigna la fricción de contacto (negativa se toma como 0) y aplica las propiedades. Devuelve `false` si el valor no es finito. |
| `bool posicionCongelada(int eje) const` | Devuelve `true` si la traslación en el eje indicado (0 = X, 1 = Y, 2 = Z) está bloqueada; `false` para ejes fuera de rango. |
| `void fijarFreezePosicion(bool x,bool y,bool z)` | Bloquea o libera la traslación en cada eje y aplica las propiedades. |
| `bool rotacionCongelada(int eje) const` | Devuelve `true` si la rotación alrededor del eje indicado está bloqueada; `false` para ejes fuera de rango. |
| `void fijarFreezeRotacion(bool x,bool y,bool z)` | Bloquea o libera la rotación alrededor de cada eje y aplica las propiedades. |
| `void fijarRestricciones2D()` | Restringe el cuerpo al plano XY bloqueando la traslación en Z y la rotación en X e Y, sin quitar los demás bloqueos, y aplica las propiedades. |
| `bool esSensor() const` | Devuelve `true` si el cuerpo es un sensor que detecta contactos sin respuesta física. |
| `void fijarSensor(bool esSensor)` | Convierte el cuerpo en sensor o en sólido y aplica las propiedades. |
| `int capaColision() const` | Devuelve la capa de colisión del cuerpo (0 a 31). |
| `void fijarCapaColision(int nuevaCapa)` | Asigna la capa de colisión acotada a 0..31 y, si cambió, incrementa el contador global de revisión de capas para que el mundo vuelva a filtrar pares. |
| `int modoCcd() const` | Devuelve el modo de detección continua de colisiones (0, 1 o 2). |
| `void fijarModoCcd(int modo)` | Asigna el modo de CCD acotado a 0..2 y aplica las propiedades. |
| `bool puedeDormirCuerpo() const` | Devuelve `true` si el cuerpo puede pasar a reposo cuando queda quieto. |
| `void fijarPuedeDormir(bool puede)` | Permite o impide que el cuerpo pase a reposo y aplica las propiedades. |
| `static std::uint64_t revisionCapas()` | Devuelve el contador global que se incrementa cada vez que algún cuerpo cambia de capa de colisión. |
| `void aplicarGravedadMundo(float x,float y,float z)` | Guarda las componentes finitas de la gravedad del mundo recibida del backend y aplica las propiedades del cuerpo. |
| `btRigidBody * getRigidBody()` | Devuelve el `btRigidBody` propio, o `nullptr` si no hay cuerpo. |
| `Collider * getCollider() const` | Devuelve el collider asociado, o `nullptr`. |
| `bool esCompuesto() const` | Devuelve `true` si el cuerpo usa una forma compuesta con más de un collider. |
| `Collider * colliderDeSubShape(int indice) const` | Devuelve el collider de la subforma de índice `indice` de la forma compuesta, o el collider principal si el índice no es válido. |
| `void actualizarSubShapesCompuestas()` | Recalcula escala y transformación relativa de cada collider hijo de la forma compuesta respecto del cuerpo y actualiza los que cambiaron; si alguno cambió recalcula la AABB local y la marca como desactualizada. |
| `bool consumirAabbSucia()` | Devuelve si la AABB del cuerpo quedó desactualizada en el broadphase y limpia la marca. |

#### `struct RigidBody::UltimaSincronizacion`

Datos de la última escritura de `syncPhysicsToGameObject`: matriz del cuerpo, desplazamiento del collider y pose escrita en el dueño, usados para omitir el recálculo cuando nada cambió.

#### `enum RigidBody::ModoCcd`

Modo de detección continua de colisiones: `CcdApagado`, `CcdSiempre` o `CcdAutomatico` (solo cuando el desplazamiento por paso supera medio radio).

### [`Objetos/Componentes/RigidBody/RigidBody.cpp`](../../FunshiEngineGL/src/Objetos/Componentes/RigidBody/RigidBody.cpp)

#### Funciones libres e internas

| Función | Descripción |
|---|---|
| `btTransform transformGlobalABullet(Transform & gt)` | Convierte la traslación y la rotación eje-ángulo (en grados) de un `Transform` global en un `btTransform`; usa el eje Y si el eje de rotación es casi nulo. |
| `void recolectarCollidersHijosSinCuerpo(Entity * nodo,Collider * excluir,std::vector<Collider * > & salida)` | Recorre recursivamente los hijos de `nodo` y agrega a `salida` los `Collider` con forma de colisión de los hijos que no tienen `RigidBody` propio, excluyendo `excluir`. |
| `std::uint64_t & contadorCapas()` | Devuelve una referencia al contador estático de cambios de capa de colisión. |

### [`Objetos/Componentes/RigidBody/RigidBodyDetalle.h`](../../FunshiEngineGL/src/Objetos/Componentes/RigidBody/RigidBodyDetalle.h)

#### Funciones libres e internas

| Función | Descripción |
|---|---|
| `static void bulletWorldToMatrices(const btTransform & t,glm::vec3 & pos,glm::quat & rot)` | Extrae de un `btTransform` la posición como `glm::vec3` y la rotación como `glm::quat`. |

## Objetos/Componentes/Scripting

Componente `Script`, que asocia a un `GameObject` un comportamiento de usuario escrito en C++, Java, Rust o Kotlin. Coordina con `ScriptRuntime` la compilación, la carga en caliente y el ciclo de vida del comportamiento (inicio, activación, actualización, contactos, detención) y serializa la ruta del fuente junto con los valores y metadatos de sus campos `SerializeField`.

### [`Objetos/Componentes/Scripting/Script.h`](../../FunshiEngineGL/src/Objetos/Componentes/Scripting/Script.h)

#### `class Script`

Componente de comportamiento de usuario. Apunta a un archivo fuente (`.cpp`, `.java`, `.rs` o `.kt`) que el backend correspondiente compila y carga en caliente, ejecuta el ciclo `onStart`/`onEnable`/`onUpdate`/`onDisable`/`onStop` y los avisos de contacto, recarga al cambiar el fuente y guarda los campos reflejados (`SerializeField`) que edita el Inspector.

| Función | Descripción |
|---|---|
| `~Script()` | Llama a `liberarComportamiento`: descarga el comportamiento cargado sin invocar `onStop`. |
| `void extraerValores()` | Si el comportamiento es válido, reemplaza los valores guardados por los que tiene la instancia viva. |
| `bool cargarActual(std::string & error)` | Compila y carga el fuente asignado mediante `ScriptRuntime::compilarYCargar`. Devuelve `false` y escribe el motivo en `error` si no hay fuente asignado o la carga falla. |
| `bool cambioFuenteConThrottle() const` | Devuelve `true` si el fuente cambió desde la última carga, consultando a `ScriptRuntime` como máximo cada 500 ms; siempre `false` si no está cargado, es precompilado o la recarga en caliente está deshabilitada. |
| `void serializeComponent(std::ostream * fileNamePathContentObject) override` | Escribe el número mágico y la versión, la ruta del fuente relativa a la raíz de assets, el nombre de clase, los valores de `SerializeField` (extraídos de la instancia si está en juego), el nombre del componente y los metadatos de los campos. |
| `void deserializeComponent(std::istream * fileNamePathContentObject) override` | Lee el componente validando longitudes: con número mágico, la ruta absolutizada, la clase, los valores, el nombre y los metadatos según la versión; sin él, solo ruta y clase vía `setDllPath`. Ante datos inválidos marca el flujo con `failbit` y, al terminar, descarga el comportamiento para que se vuelva a cargar. |
| `Script() = default` | Constructor por defecto: sin fuente asignado y sin comportamiento cargado. |
| `Script(const Script &) = delete` | Constructor de copia eliminado: `Script` no se puede copiar. |
| `Script & operator =(const Script &) = delete` | Operador de asignación por copia eliminado: `Script` no se puede copiar. |
| `void setDllPath(std::string dllPath)` | Asigna la ruta del fuente, deduce el nombre de clase del nombre de archivo (o guarda un mensaje de formato si la extensión no es válida), libera el comportamiento anterior y reinicia el estado de carga, arranque y error. |
| `void setRegistroDiagnosticos(RegistroDiagnosticos * registro)` | Fija el registro de diagnóstico donde se reportan los fallos de carga; `nullptr` usa el global. |
| `std::string getPath() const` | Devuelve una copia de la ruta del fuente asignado. |
| `const std::string & getNameClass() const` | Devuelve el nombre de clase deducido del fuente. |
| `const std::string & getNombreComponente() const` | Devuelve el nombre personalizado del componente (vacío si no tiene). |
| `void setNombreComponente(std::string nombre)` | Fija el nombre personalizado del componente. |
| `std::string nombreParaMostrar() const` | Devuelve el nombre personalizado, o el nombre de clase si no hay, o `"Script"` si ambos están vacíos. |
| `void iniciarSiNecesario(GameObject * owner)` | Si hay fuente, la carga no está aplazada y aún no arrancó, carga el comportamiento si falta, inyecta los valores guardados, invoca `onStart` y, si el objeto está activo en la jerarquía, `onEnable`; guarda el error de ejecución si lo hubo. |
| `void sincronizarEstadoActivo(GameObject * owner)` | Durante el juego, si cambió el estado activo del objeto en la jerarquía, invoca `onEnable` u `onDisable` según corresponda. |
| `void actualizar(GameObject * owner,float deltaTime)` | Ciclo por cuadro: carga el comportamiento si falta (salvo carga aplazada), lo recarga si el fuente cambió, lo arranca la primera vez (inyección de valores, `onStart` y `onEnable`) e invoca `onUpdate` con `deltaTime`. No hace nada sin fuente o si el comportamiento falló. |
| `void detener(GameObject * owner)` | Si estaba arrancado, invoca `onDisable` (si estaba activo) y `onStop`, marca el script como detenido y conserva los últimos valores de la instancia para el Inspector. |
| `void notificarContacto(GameObject * owner,Collider * propio,Collider * otro,TipoContacto tipo)` | Si el script está arrancado y cargado, reenvía al comportamiento el contacto entre el collider propio y el otro con su fase. |
| `void recargar(GameObject * owner)` | Fuerza la recompilación: si estaba en juego conserva los valores e invoca `onDisable` y `onStop`, descarga el comportamiento y lo vuelve a cargar sin arrancarlo. |
| `void cargarSiNecesario()` | Compila y carga el fuente una sola vez sin invocar `onStart`: registra `SCRIPT_LOAD_FAILED` en diagnósticos si falla, conecta la tabla de servicios a una instancia C++, alinea por nombre los valores guardados con los campos del script y los inyecta en la instancia. |
| `void liberarComportamiento()` | Si hay un comportamiento cargado, guarda los metadatos de sus campos, lo descarga sin invocar `onStop` (liberando backend y referencias globales) y reinicia los indicadores de carga, arranque, actividad y aplazamiento. |
| `bool necesitaCompilar() const` | Devuelve `true` si hay fuente asignado y todavía no se cargó o el fuente cambió. |
| `bool listoEnCache() const` | Devuelve `true` si existe un artefacto compilado vigente para el fuente y la clase actuales. |
| `bool aplicarCarga(GameObject * owner)` | Ejecuta la carga que falta o, si el fuente cambió, la recarga; la usa la cola de compilación de la escena de juego. Devuelve si el comportamiento quedó válido. |
| `void setAplazarCarga(bool aplazar)` | Indica si la carga está aplazada a la cola de compilación de la escena; mientras lo está, `actualizar` e `iniciarSiNecesario` no compilan. |
| `bool getAplazarCarga() const` | Devuelve si la carga está aplazada a la cola de compilación. |
| `const std::string & rutaFuente() const` | Devuelve una referencia a la ruta del fuente asignado. |
| `const std::vector<ReflejoScripts::DefCampo> & obtenerCampos() const` | Devuelve las definiciones de los campos reflejados que muestra el Inspector. |
| `std::vector<ReflejoScripts::ValorCampo> & obtenerValores()` | Devuelve una referencia modificable a los valores de los campos reflejados. |
| `const std::vector<ReflejoScripts::ValorCampo> & obtenerValores() const` | Devuelve una referencia constante a los valores de los campos reflejados. |
| `void escribirCampo(int indice,const ReflejoScripts::ValorCampo & valor)` | Reemplaza el valor del campo `indice` (ignora índices fuera de rango) y, si hay instancia válida, reinyecta todos los valores en ella. |
| `bool estaCargado() const` | Devuelve `true` si el comportamiento está cargado y es válido. |
| `bool estaEnPlay() const` | Devuelve `true` si `onStart` ya se invocó y el script no se detuvo. |
| `std::string ultimoError() const` | Devuelve el último mensaje de error de carga o ejecución. |

### [`Objetos/Componentes/Scripting/ScriptDetalle.h`](../../FunshiEngineGL/src/Objetos/Componentes/Scripting/ScriptDetalle.h)

#### Funciones libres e internas

| Función | Descripción |
|---|---|
| `ReflejoScripts::DefCampo metadatosCampo(const ReflejoScripts::DefCampo & campo)` | Devuelve una copia de la definición de campo con solo nombre, etiqueta de tipo, tipo de componente y subcampos, copiados de forma recursiva. |
| `std::vector<ReflejoScripts::DefCampo> metadatosCampos(const std::vector<ReflejoScripts::DefCampo> & campos)` | Aplica `metadatosCampo` a cada definición y devuelve el vector resultante. |

### [`Objetos/Componentes/Scripting/ScriptSerializacion.cpp`](../../FunshiEngineGL/src/Objetos/Componentes/Scripting/ScriptSerializacion.cpp)

#### Funciones libres e internas

| Función | Descripción |
|---|---|
| `std::vector<ReflejoScripts::DefCampo> metadatosDesdeValores(const std::vector<ReflejoScripts::ValorCampo> & valores)` | Reconstruye las definiciones de campo (nombre, etiqueta y subcampos) a partir de un árbol de valores; para los grupos repetidos toma la estructura del primer elemento. |
| `void guardarMetadatos(std::ostream & archivo,const std::vector<ReflejoScripts::DefCampo> & campos)` | Escribe en binario la cantidad de campos y, por cada uno, el nombre, la etiqueta de tipo y sus subcampos de forma recursiva. |
| `std::vector<ReflejoScripts::DefCampo> cargarMetadatos(std::istream & archivo,unsigned profundidad=0)` | Lee de forma recursiva las definiciones escritas por `guardarMetadatos`, validando cantidades, longitudes, etiquetas y profundidad máxima; ante datos inválidos marca `failbit` y devuelve un vector vacío. |

## Objetos/Componentes/Sombras

Componente `Sombras`, que guarda los ajustes de la sombra proyectada por una luz. Se adjunta al mismo objeto que la luz y el renderizador lo consulta para configurar la pasada de sombras; acota cada ajuste a un rango válido y se serializa con una marca de formato propia.

### [`Objetos/Componentes/Sombras/Sombras.h`](../../FunshiEngineGL/src/Objetos/Componentes/Sombras/Sombras.h)

#### `class Sombras`

Componente que almacena los ajustes de la sombra de la luz del mismo objeto: si está activada, la resolución del mapa de sombras (potencia de dos), el sesgo en unidades del mundo, la fuerza del oscurecimiento, el radio del frustum ortográfico y la distancia máxima de los proyectores. El renderizador busca este componente en el dueño de cada luz para leer esos valores.

| Función | Descripción |
|---|---|
| `void serializeComponent(std::ostream * file) override` | Escribe en el flujo una marca de formato, el número de versión del formato (2) y los seis ajustes de la sombra en binario. No hace nada si el flujo no es válido. |
| `void deserializeComponent(std::istream * file) override` | Lee los ajustes de la sombra desde el flujo; si no aparece la marca de formato o la versión leída es menor que 2, el sesgo toma `kSesgoPorDefecto`. Acota todos los valores con los setters y, si el flujo no es válido, informa por `std::cerr` y no modifica el componente. |
| `Sombras()` | Constructor por defecto: sombra activada, resolución 1024, sesgo `kSesgoPorDefecto`, fuerza 1, radio 20 y distancia 60. |
| `bool estaActivado() const` | Indica si la luz proyecta sombra. |
| `void setActivado(bool valor)` | Activa o desactiva la proyección de sombra sin alterar los demás ajustes. |
| `int getResolucion() const` | Devuelve el lado del mapa de sombras en píxeles. |
| `void setResolucion(int valor)` | Fija la resolución del mapa de sombras acotándola entre 256 y 4096 y redondeándola hacia abajo a la potencia de dos más cercana. |
| `float getSesgo() const` | Devuelve el sesgo de profundidad en unidades del mundo. |
| `void setSesgo(float valor)` | Fija el sesgo acotado entre 0 y `kSesgoMaximo` (2). |
| `float getFuerza() const` | Devuelve la fuerza de la sombra, entre 0 (sin efecto) y 1 (sombra completa). |
| `void setFuerza(float valor)` | Fija la fuerza de la sombra acotada entre 0 y 1. |
| `float getRadio() const` | Devuelve el semilado del frustum ortográfico de la luz. |
| `void setRadio(float valor)` | Fija el semilado del frustum ortográfico acotado entre 0,5 y 1000. |
| `float getDistancia() const` | Devuelve la distancia máxima desde la luz hasta la que se dibujan los proyectores de sombra. |
| `void setDistancia(float valor)` | Fija la distancia máxima de sombra acotada entre 1 y 5000. |

## Objetos/Componentes/Terreno

Componente de terreno por heightmap y herramientas de edición. `Terreno` mantiene los datos del archivo `.ftern` (alturas, pintura por capas y huecos), las capas de textura y un registro de regiones modificadas por mapa; `PincelTerreno` y `TrazoTerreno` esculpen, pintan y perforan el terreno y generan parches para deshacer y rehacer.

### [`Objetos/Componentes/Terreno/PincelTerreno.h`](../../FunshiEngineGL/src/Objetos/Componentes/Terreno/PincelTerreno.h)

#### `enum ModoPincelTerreno`

Modo del pincel de terreno: `Subir`, `Bajar`, `Fijar` (lleva a una altura), `Suavizar`, `Pintar` (aumenta el peso de una capa), `Hueco` (perfora) y `Tapar` (cierra huecos).

#### `struct OpcionesPincelTerreno`

Opciones del pincel de terreno: modo, radio en unidades locales, fuerza (0–1), dureza (0 borde suave, 1 disco uniforme), altura destino de `Fijar` y capa a pintar.

#### `struct ToquePincelTerreno`

Regiones modificadas por una pasada de pincel en cada mapa: alturas, pintura y huecos.

| Función | Descripción |
|---|---|
| `bool vacio() const` | Devuelve `true` si el toque no modificó ningún mapa. |

#### `struct ParcheMapa`

Copia de la región modificada de un mapa del terreno para deshacer y rehacer: rectángulo afectado, ancho de fila del mapa, canales por celda y el contenido de esa región antes y después del cambio.

| Función | Descripción |
|---|---|
| `bool vacio() const` | Devuelve `true` si el rectángulo guardado está vacío. |

#### `struct ParcheTerreno`

Registro completo de un trazo de pincel: resolución del terreno para la que vale y un `ParcheMapa` de alturas, otro de pintura y otro de huecos. Se usa para deshacer y rehacer trazos.

| Función | Descripción |
|---|---|
| `bool vacio() const` | Devuelve `true` si los tres parches están vacíos. |
| `std::size_t bytes() const` | Devuelve los bytes ocupados por los datos antes y después de sus tres `ParcheMapa`. |

#### `class TrazoTerreno`

Trazo de pincel sobre un terreno, desde que se presiona hasta que se suelta. Copia cada mapa la primera vez que el trazo lo modifica, acumula las regiones tocadas y al terminar produce un `ParcheTerreno` para deshacer.

| Función | Descripción |
|---|---|
| `bool activo() const` | Devuelve `true` si hay un trazo en curso. |
| `void empezar(const Terreno & terreno)` | Inicia un trazo descartando el anterior; queda activo solo si el terreno tiene datos y registra su resolución. |
| `ToquePincelTerreno aplicar(Terreno & terreno,const OpcionesPincelTerreno & opciones,float x,float z,float dt)` | Aplica una pasada del pincel dentro del trazo, copiando antes el mapa afectado si es la primera vez y acumulando las regiones tocadas. Cancela el trazo y devuelve un toque vacío si los datos del terreno cambiaron de resolución o de canales durante el trazo. |
| `ParcheTerreno terminar(const Terreno & terreno)` | Termina el trazo y devuelve un `ParcheTerreno` con el estado antes y después de las regiones tocadas en cada mapa copiado; lo devuelve vacío si el trazo no estaba activo o el terreno cambió de resolución. Siempre deja el trazo cancelado. |
| `void cancelar()` | Cancela el trazo y libera las copias de los mapas y las regiones acumuladas. |
| `const std::vector<std::uint16_t> * alturasIniciales() const` | Devuelve las alturas del terreno al comenzar el trazo, o `nullptr` si el trazo no está activo o todavía no modificó alturas. |

#### Funciones libres e internas

| Función | Descripción |
|---|---|
| `float peso(float t,float dureza)` | Devuelve el peso del pincel a la distancia normalizada `t`: 1 dentro del núcleo definido por la dureza, una caída suave (smoothstep) hasta el borde y 0 a partir de `t = 1`. |
| `ToquePincelTerreno aplicar(Terreno & terreno,const OpcionesPincelTerreno & opciones,float x,float z,float dt)` | Aplica una pasada del pincel en la posición local (`x`, `z`) sobre el mapa que corresponde al modo y marca en el terreno la región modificada. Devuelve el toque, vacío si el terreno no tiene datos o el radio o `dt` no son positivos. |
| `bool cortarRayo(const Terreno & terreno,const glm::vec3 & origen,const glm::vec3 & direccion,glm::vec3 & punto,const std::vector<std::uint16_t> * alturas=nullptr)` | Calcula la intersección de un rayo en espacio local con la superficie del terreno, usando las alturas actuales o el heightmap alternativo `alturas` si tiene el tamaño correcto: recorta el rayo con la caja del terreno, avanza de a media celda y refina por bisección. Devuelve `true` y el punto si hay corte. |
| `bool aplicarParche(Terreno & terreno,const ParcheTerreno & parche,bool antes)` | Aplica al terreno el estado anterior o posterior de un `ParcheTerreno` (la pintura solo si los canales del splatmap coinciden) y marca la región modificada. Devuelve `false` si la resolución no coincide o no se aplicó nada. |

### [`Objetos/Componentes/Terreno/PincelTerreno.cpp`](../../FunshiEngineGL/src/Objetos/Componentes/Terreno/PincelTerreno.cpp)

#### `enum (anónimo)::MapaPincel`

Mapa del terreno sobre el que actúa un modo de pincel: `Alturas`, `Splat` (pintura de capas) o `Huecos`.

#### Funciones libres e internas

| Función | Descripción |
|---|---|
| `MapaPincel mapaDe(ModoPincelTerreno modo)` | Devuelve el mapa que modifica cada modo de pincel: `Pintar` actúa sobre el splatmap, `Hueco` y `Tapar` sobre el mapa de huecos y el resto sobre las alturas. |
| `void agregar(RectMapa & rect,int x,int z)` | Amplía el rectángulo para que incluya la celda (`x`, `z`). |
| `void rango(float centro,float radio,float paso,int maximo,int & i0,int & i1)` | Calcula el rango de índices `[i0, i1]` de una grilla con separación `paso` que cubre `centro ± radio`, acotado a `[0, maximo]`. |
| `RegionTerreno regionVertices(const fa::DatosTerrenoAsset & d,const ToquePincelTerreno & t)` | Convierte las regiones tocadas por un pincel en una región de vértices del heightmap: une la región de alturas, la de pintura escalada desde la resolución del splatmap con un margen de un vértice y la de huecos extendida un vértice. |
| `void marcar(Terreno & terreno,const ToquePincelTerreno & t)` | Notifica al terreno la región de vértices afectada por el toque, indicando qué mapas cambiaron; no hace nada si el toque está vacío. |
| `std::uint16_t aAltura(float valor)` | Redondea un valor y lo acota al rango de 16 bits sin signo para guardarlo como altura. |
| `ToquePincelTerreno pincelAlturas(fa::DatosTerrenoAsset & d,const OpcionesPincelTerreno & o,float cx,float cz,float dt)` | Aplica una pasada del pincel de alturas en (`cx`, `cz`): según el modo sube, baja, lleva hacia la altura destino o suaviza con el promedio de los 3 × 3 vecinos (leídos de una copia previa), ponderando por el peso radial del pincel y por `dt`. Devuelve las celdas modificadas. |
| `ToquePincelTerreno pincelPintura(fa::DatosTerrenoAsset & d,const OpcionesPincelTerreno & o,float cx,float cz,float dt)` | Aplica una pasada del pincel de pintura: aumenta el peso de la capa elegida en cada texel del splatmap dentro del radio y reduce proporcionalmente los demás canales para que la suma siga siendo 255. Devuelve un toque vacío si el splatmap o la capa no son válidos. |
| `ToquePincelTerreno pincelHuecos(fa::DatosTerrenoAsset & d,const OpcionesPincelTerreno & o,float cx,float cz)` | Marca como hueco (`Hueco`) o como sólido (`Tapar`) cada celda del mapa de huecos cuyo centro cae dentro del radio, sin aplicar dureza. Devuelve las celdas modificadas. |
| `template<typename T> void copiarRect(const std::vector<T> & origen,int lado,int canales,const RectMapa & r,std::vector<T> & destino)` | Copia en `destino` el rectángulo `r` de un mapa de lado `lado` con `canales` valores por celda. |
| `template<typename T> void pegarRect(std::vector<T> & destino,int lado,int canales,const RectMapa & r,const std::vector<T> & origen)` | Escribe el contenido de `origen` en el rectángulo `r` de un mapa de lado `lado` con `canales` valores por celda. |
| `template<typename T> ParcheMapa<T> armarParche(const std::vector<T> & antes,const std::vector<T> & despues,int lado,int canales,const RectMapa & rect)` | Construye un `ParcheMapa` con el contenido del rectángulo antes y después de un cambio; lo devuelve vacío si el rectángulo está vacío. |
| `template<typename T> bool pegarParche(std::vector<T> & mapa,const ParcheMapa<T> & parche,bool antes)` | Escribe en el mapa el estado anterior (`antes` verdadero) o posterior guardado en el `ParcheMapa`. Devuelve `false` si está vacío o el mapa es más chico que lo que requiere. |

### [`Objetos/Componentes/Terreno/Terreno.h`](../../FunshiEngineGL/src/Objetos/Componentes/Terreno/Terreno.h)

#### `enum MapaTerreno`

Mapas del terreno que llevan revisión propia: `Alturas`, `Pintura` y `Huecos`.

#### `struct RegionTerreno`

Región rectangular de vértices del heightmap, con límites inclusivos; está vacía cuando el límite final es menor que el inicial.

| Función | Descripción |
|---|---|
| `bool vacia() const` | Devuelve `true` si la región no contiene ningún vértice. |
| `void unir(const RegionTerreno & otra)` | Amplía la región para que contenga también a `otra`; si la región está vacía toma la otra. |

#### `struct CapaTerreno`

Capa de pintura del terreno: nombre, color, textura y tamaño en mundo de cada repetición, mapa de normales opcional con su intensidad (0–2) y muestreo estocástico anti-repetición.

#### `struct EstadoCapasTerreno`

Captura de las capas del terreno y, opcionalmente, del splatmap con su cantidad de canales; se usa para deshacer cambios en las capas.

#### `class Terreno`

Componente de terreno basado en un heightmap guardado en un archivo `.ftern`. Mantiene los datos (alturas, splatmap de capas y mapa de huecos), la lista de capas de pintura y parámetros de dibujo, y lleva revisiones y un registro de regiones cambiadas por mapa para que el renderer y el collider rehagan solo lo modificado; los pinceles lo editan a través de `PincelTerreno`.

| Función | Descripción |
|---|---|
| `~Terreno() = default` | Destructor por defecto; libera los datos del terreno. |
| `static int canalesPara(int capas)` | Devuelve la cantidad de canales del splatmap necesaria para una cantidad de capas: 4 como mínimo, redondeada al múltiplo de 4 superior. |
| `Terreno()` | Constructor: crea las cuatro capas iniciales con el nombre, el color y el tamaño de textura por defecto, sin datos cargados. |
| `const std::string & getRutaDatos() const` | Devuelve la ruta del archivo `.ftern` del terreno. |
| `void setRutaDatos(const std::string & ruta)` | Cambia la ruta del `.ftern` sin releerlo; si el terreno todavía no tenía datos, los carga desde esa ruta. |
| `bool cargarDatos(const std::string & ruta)` | Carga los datos desde el `.ftern` de `ruta` y la guarda como ruta del terreno. Si la ruta está vacía o la lectura falla, deja el terreno sin datos y el motivo en el último error. Devuelve `true` si cargó. |
| `bool guardarDatos()` | Escribe los datos en su `.ftern` actual; equivale a `guardarDatosComo` con la ruta del terreno. |
| `bool guardarDatosComo(const std::string & ruta)` | Escribe los datos en el `.ftern` de `ruta`, que pasa a ser la ruta del terreno, y limpia la marca de cambios sin guardar. Devuelve `false` con el motivo en el último error si no hay datos, la ruta está vacía o la escritura falla. |
| `bool generar(const funshi::assets::ParametrosGeneracionTerreno & parametros,const std::string & rutaDestino)` | Genera un terreno procedural con los parámetros indicados, lo guarda en `rutaDestino` y lo asigna como datos del terreno. Devuelve `false` con el motivo en el último error si la generación o el guardado fallan. |
| `bool crearPlano(int resolucion,float ancho,float alto,float largo,float alturaNormalizada,const std::string & rutaDestino)` | Crea un terreno plano de la resolución dada (2^n + 1 dentro del rango admitido) a la altura normalizada indicada, con la primera capa pintada, sin huecos, lo guarda en `rutaDestino` y lo asigna. Devuelve `false` con el motivo si la resolución es inválida o el guardado falla. |
| `bool cambiarResolucion(int resolucion)` | Cambia la cantidad de vértices por lado remuestreando alturas y huecos, sin cambiar la pintura, y marca todos los mapas como modificados. Devuelve `false` con el motivo si no hay datos o la resolución no es válida. |
| `std::shared_ptr<const funshi::assets::DatosTerrenoAsset> copiaDatos() const` | Devuelve una copia inmutable compartida de los datos actuales para deshacer cambios que reemplazan el mapa entero, o `nullptr` si no hay datos. |
| `void restaurarDatos(const funshi::assets::DatosTerrenoAsset & datos)` | Reemplaza los datos por una copia de `datos` sin cambiar la ruta, ajusta los canales del splatmap a las capas actuales y marca todos los mapas como modificados. |
| `bool tieneDatos() const` | Devuelve `true` si hay datos con resolución de al menos 2 y heightmap no vacío. |
| `const funshi::assets::DatosTerrenoAsset * datos() const` | Devuelve un puntero de solo lectura a los datos del terreno, o `nullptr` si no hay. |
| `funshi::assets::DatosTerrenoAsset * datosEditables()` | Devuelve un puntero modificable a los datos para los pinceles; después de modificarlos hay que notificar con `marcarModificado` o `marcarRegion`. |
| `void marcarModificado(bool alturas,bool pintura,bool huecos)` | Marca como cambiados por completo los mapas indicados (nueva revisión y registro vaciado) y el terreno como modificado sin guardar. |
| `void marcarRegion(const RegionTerreno & region,bool alturas,bool pintura,bool huecos)` | Registra un cambio en una región de vértices para cada mapa indicado, con una nueva revisión; conserva los últimos 256 cambios por mapa y, al descartar uno, adelanta la revisión base. Marca el terreno como modificado sin guardar. |
| `bool regionDesde(MapaTerreno mapa,std::uint64_t vista,RegionTerreno & region) const` | Calcula en `region` la unión de los cambios del mapa posteriores a la revisión `vista`. Devuelve `false` si esa revisión es anterior a la base del registro, en cuyo caso hay que reconstruir el mapa completo. |
| `bool tieneCambiosSinGuardar() const` | Devuelve `true` si los datos tienen cambios que no se escribieron en el `.ftern`. |
| `const std::string & getUltimoError() const` | Devuelve el motivo del último error de carga, guardado o edición. |
| `float ancho() const` | Devuelve el ancho del terreno en espacio local (eje X), o 0 sin datos. |
| `float alto() const` | Devuelve la altura máxima del terreno en espacio local (eje Y), o 0 sin datos. |
| `float largo() const` | Devuelve el largo del terreno en espacio local (eje Z), o 0 sin datos. |
| `int resolucion() const` | Devuelve la cantidad de vértices por lado del heightmap, o 0 sin datos. |
| `void setTamano(float ancho,float alto,float largo)` | Cambia el tamaño del terreno en el mundo (mínimo 0.01 por eje) sin modificar las alturas normalizadas y marca las alturas como modificadas. |
| `float alturaEn(float x,float z) const` | Devuelve la altura interpolada bilinealmente en la posición local (`x`, `z`); fuera del terreno toma la del borde más cercano y sin datos devuelve 0. |
| `std::array<float,3> normalEn(float x,float z) const` | Devuelve la normal normalizada de la superficie en (`x`, `z`) calculada por diferencias centrales de altura; sin datos devuelve (0, 1, 0). |
| `bool esHuecoEn(float x,float z) const` | Devuelve `true` si la posición local (`x`, `z`) cae en una celda marcada como hueco. |
| `int capaDominanteEn(float x,float z) const` | Devuelve el índice de la capa con mayor peso en el splatmap en la posición local (`x`, `z`), o -1 si no hay datos o splatmap. |
| `int cantidadCapas() const` | Devuelve la cantidad de capas de pintura. |
| `const std::vector<CapaTerreno> & capas() const` | Devuelve la lista de capas de pintura. |
| `const CapaTerreno & capa(int indice) const` | Devuelve la capa del índice indicado, acotado al rango de la lista. |
| `int agregarCapa(const CapaTerreno & capa)` | Agrega una capa al final sin peso en el splatmap, acotando su color y tamaño de textura, y amplía los canales del splatmap si hace falta. Devuelve su índice o -1 si ya hay 256 capas. |
| `CapaTerreno capaNueva() const` | Devuelve una capa nueva con el primer nombre `"Capa N"` libre y un color tomado de la paleta según la cantidad de capas. |
| `bool quitarCapa(int indice)` | Quita la capa del índice: desplaza los canales siguientes, reparte su peso entre las capas restantes en proporción al que ya tenían (o lo asigna a la primera) y reduce los canales si sobran. Devuelve `false` si el índice no es válido o es la única capa. |
| `void setCantidadCapas(int cantidad)` | Ajusta la cantidad de capas (entre 1 y 256) agregando capas nuevas o quitando las del final. |
| `void setCapaNombre(int indice,const std::string & nombre)` | Cambia el nombre de la capa indicada e incrementa la revisión de capas; ignora índices fuera de rango. |
| `void setCapaColor(int indice,float r,float g,float b)` | Cambia el color de la capa indicada, acotando cada componente a [0, 1], e incrementa la revisión de capas. |
| `void setCapaTextura(int indice,const std::string & ruta)` | Cambia la ruta de la textura de la capa indicada e incrementa la revisión de capas. |
| `void setCapaTamanoTextura(int indice,float tamano)` | Cambia el tamaño en mundo de cada repetición de la textura de la capa (mínimo 0.01) e incrementa la revisión de capas; ignora valores no finitos. |
| `void setCapaNormal(int indice,const std::string & ruta)` | Cambia la ruta del mapa de normales de la capa indicada e incrementa la revisión de capas. |
| `void setCapaFuerzaNormal(int indice,float fuerza)` | Cambia la intensidad del mapa de normales de la capa, acotada a [0, 2], e incrementa la revisión de capas; ignora valores no finitos. |
| `void setCapaAntiTiling(int indice,bool activar)` | Activa o desactiva el muestreo anti-repetición de la capa indicada e incrementa la revisión de capas. |
| `EstadoCapasTerreno estadoCapas(bool conPintura) const` | Devuelve una captura de las capas y, si `conPintura` es verdadero y hay datos, del splatmap con su cantidad de canales. |
| `void restaurarCapas(const EstadoCapasTerreno & estado)` | Restaura las capas de una captura y, si la incluye y su tamaño coincide, reemplaza el splatmap entero marcando la pintura como modificada; luego ajusta los canales e incrementa la revisión de capas. |
| `float getDistanciaDetalle() const` | Devuelve la distancia hasta la que se dibuja el detalle completo del terreno (0 = automática). |
| `void setDistanciaDetalle(float distancia)` | Fija la distancia de detalle completo, no negativa; ignora valores no finitos. |
| `float getContrasteMezcla() const` | Devuelve el contraste de la mezcla por altura entre capas (0 = mezcla lineal). |
| `void setContrasteMezcla(float contraste)` | Fija el contraste de mezcla por altura, acotado a [0, 8]; ignora valores no finitos. |
| `std::uint64_t revisionAlturas() const` | Devuelve la revisión actual del mapa de alturas. |
| `std::uint64_t revisionPintura() const` | Devuelve la revisión actual del splatmap. |
| `std::uint64_t revisionHuecos() const` | Devuelve la revisión actual del mapa de huecos. |
| `std::uint64_t revisionCapas() const` | Devuelve la revisión actual de la lista de capas. |
| `void onLoaded(GameObject & dueno) override` | Al terminar de cargarse el objeto en la escena, lee los datos del `.ftern` si hay ruta y aún no hay datos. |
| `void serializeComponent(std::ostream * file) override` | Serializa el componente en binario: si hay cambios sin guardar escribe antes el `.ftern`, y luego escribe la cabecera `FTE1`, la versión, la ruta relativa de los datos, la distancia de detalle, el contraste de mezcla y cada capa con sus rutas relativas. |
| `void deserializeComponent(std::istream * file) override` | Lee el componente desde binario: valida la cabecera (si no coincide retrocede el flujo), acepta versiones 1 a la actual completando los campos ausentes con valores por defecto, ajusta la cantidad de capas y convierte las rutas a absolutas. Los datos del `.ftern` se cargan después en `onLoaded`. |
| `std::uint64_t & revision(MapaTerreno mapa)` | Devuelve una referencia modificable al contador de revisión del mapa indicado. |
| `std::uint64_t revision(MapaTerreno mapa) const` | Devuelve el valor de la revisión del mapa indicado. |
| `void cambioCompleto(MapaTerreno mapa)` | Marca un mapa como cambiado por completo: incrementa su revisión, la fija como base y vacía su registro de cambios. |
| `void asignarDatos(std::unique_ptr<funshi::assets::DatosTerrenoAsset> datos,const std::string & ruta)` | Toma posesión de los datos nuevos y su ruta, limpia el error y la marca de cambios sin guardar, ajusta los canales a las capas y marca los tres mapas como cambiados por completo. |
| `bool ajustarCanales()` | Amplía los canales del splatmap si la cantidad de capas lo requiere y marca la pintura como cambiada. Devuelve `true` si reacomodó los canales. |
| `void reacomodarCanales(int canales)` | Reorganiza el splatmap a `canales` canales por texel (múltiplo de 4, mínimo 4), copiando los valores existentes y rellenando con ceros. |
| `bool celdaEn(float x,float z,float & fx,float & fz) const` | Convierte la posición local (`x`, `z`) en coordenadas fraccionarias de celda, acotadas al terreno. Devuelve `false` si no hay datos o las dimensiones no son positivas. |

#### `struct Terreno::RegistroCambios`

Registro de los últimos cambios por región de un mapa: revisión base desde la que se pueden reconstruir y cola de pares revisión y región.

### [`Objetos/Componentes/Terreno/TerrenoCapas.cpp`](../../FunshiEngineGL/src/Objetos/Componentes/Terreno/TerrenoCapas.cpp)

#### `struct (anónimo)::CapaPorDefecto`

Valores por defecto de una capa inicial del terreno: nombre, color y tamaño de textura.

### [`Objetos/Componentes/Terreno/TerrenoSerializacion.cpp`](../../FunshiEngineGL/src/Objetos/Componentes/Terreno/TerrenoSerializacion.cpp)

#### Funciones libres e internas

| Función | Descripción |
|---|---|
| `void escribirCadena(std::ostream * file,const std::string & texto)` | Escribe `texto` en el flujo binario como un largo `uint32_t` seguido de sus bytes. |
| `void leerCadena(std::istream * file,std::string & texto)` | Lee del flujo una cadena prefijada con su longitud de 32 bits; si la longitud supera 4096 la salta y deja la cadena vacía. |
| `void escribirFloat(std::ostream * file,float valor)` | Escribe un `float` en binario en el flujo. |
| `float leerFloat(std::istream * file,float porDefecto)` | Lee un `float` binario del flujo; devuelve `porDefecto` si el valor leído no es finito. |
| `std::string relativa(const std::string & ruta)` | Convierte una ruta absoluta en relativa a la raíz de assets; las rutas vacías se devuelven sin cambios. |
| `std::string absoluta(const std::string & ruta)` | Convierte una ruta guardada relativa en absoluta respecto de la raíz de assets; las rutas vacías se devuelven sin cambios. |
