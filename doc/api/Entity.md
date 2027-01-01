# Referencia de API — Entity

**Español** · [English](Entity.en.md) · [Português](Entity.pt.md) · [Русский](Entity.ru.md) · [Deutsch](Entity.de.md) · [日本語](Entity.ja.md)

Base común de los objetos de escena. `Entity` gestiona la propiedad de los componentes, la jerarquía padre-hijo, el cálculo del transform global y la parte común del formato binario de objetos.

Cada archivo de `FunshiEngineGL/src/` aparece con sus clases, structs, uniones y enums; debajo de cada tipo, una tabla con todas sus funciones miembro. Las funciones que no pertenecen a un tipo (libres, de un namespace o internas del archivo) se listan al final de cada archivo.

## [`Entity/Entity.h`](../../FunshiEngineGL/src/Entity/Entity.h)

### `class Entity`

Clase base abstracta de los objetos de escena: posee sus componentes (siempre crea un `Transform` propio), mantiene su lugar en la jerarquía (padre, hijos y transform de origen) y calcula el transform global con caché. Implementa la parte común de la serialización binaria (cabecera, transform de origen y componentes con tamaño de bloque) y delega en el derivado, como `GameObject`, los atributos propios y los nombres de archivo.

| Función | Descripción |
|---|---|
| `void clearComponents()` | Vacía la lista de componentes y el índice por tipo de `getComponent` y después destruye todos los componentes que posee la entidad. |
| `void invalidarConsultasPorTipo()` | Vacía el índice por tipo de `getComponent`. Lo llaman `addComponent`, `deleteComponent` y `extractComponent` después de cambiar la lista (antes de destruir el componente quitado) y `clearComponents`. También avisa un cambio de jerarquía con `avisarCambioJerarquia`. |
| `void avisarCambioComponentes()` | Incrementa el contador de cambios de componentes del registro de escena, si la entidad tiene uno. Lo llaman `addComponent` (al agregar), `deleteComponent`, `extractComponent` y `clearComponents`. |
| `template<typename T> T * buscarComponente() const` | Resuelve `getComponent<T>` desde el índice por tipo; si el tipo todavía no está, recorre la lista con `dynamic_cast` hasta el primer componente que es un `T` o deriva de `T` y anota el resultado, también cuando es `nullptr`. |
| `virtual std::uint32_t serializeFlags() const` | Devuelve los flags que se escriben en la cabecera del binario de la entidad; la implementación base devuelve 0. |
| `virtual void serializeLocalAtributes() = 0` | Escribe en el binario los atributos propios de la entidad concreta (id, nombre, estado, tag); la implementa cada derivado. |
| `virtual void deserializeLocalAtributes() = 0` | Lee del binario los atributos propios de la entidad concreta; la implementa cada derivado. |
| `void serializeGlobalAtributes()` | Escribe la cabecera del binario (marca `FOB2`, versión 2 y flags del derivado), luego el transform de origen y por último los atributos locales del derivado. |
| `void serializeExternalAtributes()` | Escribe los atributos que no son propios de la entidad; actualmente, el transform de origen. |
| `void serializeTransformOrigin()` | Escribe un byte que indica si hay transform de origen y, si lo hay, el nombre de tipo `TransformOrigin`, un tamaño de bloque y los datos del `Transform`, retrocediendo al final para completar el tamaño real escrito. |
| `void deserializeGlobalAtributes()` | Detecta la cabecera `FOB2` y, si es válida, guarda la versión y los flags de lectura; si no, rebobina y asume el formato de versión 1. Luego lee el transform de origen y los atributos locales del derivado. |
| `void deserializeExternalAtributes()` | Lee los atributos que no son propios de la entidad; actualmente, el transform de origen. |
| `void deserializeTransformOrigin()` | Lee el transform de origen según la versión del binario: si está presente y el nombre es `TransformOrigin`, crea un `Transform` propio cuando no hay uno y carga sus datos; con versión 2 la lectura no pasa del tamaño del bloque (`AdaptadorFlujo::LimitePayload`) y después salta a su final. Ante datos ausentes o inválidos deja el transform de origen en `nullptr`. Al salir avisa un cambio de jerarquía con `avisarCambioJerarquia`. |
| `void serializeEntityComponents()` | Escribe la cantidad de componentes y cada uno como nombre de tipo, tamaño de bloque y datos, en dos pasadas: primero todos salvo `PropiedadesEscena` y `RigidBody`, y después esos dos, para que al leer el `RigidBody` encuentre su collider. |
| `void deserializeEntityComponents(GameObject & owner)` | Vacía los componentes y lee del binario la cantidad y cada componente, creándolo con `ComponentFactory` para `owner`, cargando sus datos y agregándolo; en versión 2 la lectura de cada componente no pasa del tamaño de su bloque (`AdaptadorFlujo::LimitePayload`), salta tipos desconocidos por tamaño y corta ante valores inválidos. Al final llama a `onLoaded(owner)` en cada componente que `addComponent` aceptó. |
| `virtual void serializeEntity()` | Punto de extensión de la escritura; la implementación base escribe los atributos globales con `serializeGlobalAtributes`. |
| `virtual void deserializeEntity()` | Punto de extensión de la lectura; la implementación base lee los atributos globales con `deserializeGlobalAtributes`. |
| `Entity()` | Crea una entidad sin padre con una lista de componentes que contiene un `Transform` propio. |
| `Entity(Entity * origin)` | Crea una entidad con un `Transform` propio, toma `origin` como padre y su `Transform` como transform de origen, y se registra como hija de `origin` si no es nulo. |
| `virtual ~Entity()` | Se quita de la lista de hijos de su padre, desvincula a sus hijos (padre y transform de origen en `nullptr`) y destruye sus componentes. También avisa un cambio de jerarquía con `avisarCambioJerarquia`. |
| `Binario * getMyBinario()` | Devuelve el `Binario` usado para leer y escribir la entidad, o `nullptr` si no hay uno. |
| `void setOriginTransform(Transform * newOriginTransform)` | Libera el transform de origen propio, si lo había, y usa el transform indicado como origen sin tomar su posesión. También avisa un cambio de jerarquía con `avisarCambioJerarquia`. |
| `Transform * getOriginTransform() const` | Devuelve el transform de origen (el del padre o uno leído del binario), o `nullptr` si no hay. |
| `void setParentEntity(Entity * parent)` | Cambia el padre: se quita de los hijos del padre anterior, se agrega a los del nuevo y usa su `Transform` como transform de origen (o ninguno si el padre es `nullptr`); no hace nada si el padre no cambia. |
| `Entity * getParentEntity() const` | Devuelve la entidad padre, o `nullptr` si no tiene. |
| `const std::vector<Entity * > & getChildEntities() const` | Devuelve la lista de entidades hijas directas. |
| `bool addComponent(Component * component)` | Si el puntero ya es un componente de la entidad devuelve `false` sin tocarlo; si no, toma su posesión y lo agrega con la sobrecarga que recibe `std::unique_ptr`, cuyo resultado devuelve. |
| `bool addComponent(std::unique_ptr<Component> component)` | Agrega el componente tomando su posesión, salvo que sea nulo. Admite un solo collider por objeto y un solo componente por tipo, excepto los tipos que el `CatalogoComponentes` marca como múltiples; si se rechaza, el componente se destruye. Devuelve `true` si quedó agregado y `false` si se rechazó. |
| `void deleteComponent(Component * component)` | Quita el componente de la lista y lo destruye; no hace nada si es nulo o no pertenece a la entidad. |
| `std::unique_ptr<Component> extractComponent(Component * component)` | Quita el componente de la entidad sin destruirlo y devuelve su posesión, o `nullptr` si es nulo o no pertenece a la entidad. |
| `Component * getComponentByName(const std::string & typeName)` | Devuelve el primer componente cuyo nombre simple de tipo coincide con `typeName`, o `nullptr` si no hay. |
| `void fijarContadorCambiosComponentes(std::uint64_t * contador)` | Fija el contador de cambios de componentes del registro de escena en el que está la entidad; el registro lo pasa al registrarla y pasa `nullptr` al sacarla. Fuera de una escena las altas y bajas de componentes no avisan a nadie. |
| `const Component * getComponentByName(const std::string & typeName) const` | Versión constante: recorre los componentes y devuelve el primero cuyo nombre simple de tipo, tomado de la caché de `nombreSimpleTipo`, coincide con `typeName`, o `nullptr` si no hay. |
| `bool hasComponent(const std::string & typeName) const` | Devuelve `true` si la entidad tiene un componente con ese nombre simple de tipo. |
| `ListaDE<Component * > * getComponents()` | Devuelve la lista (no propietaria) de componentes de la entidad. Es de solo consulta: las altas y bajas pasan por `addComponent`, `deleteComponent` y `extractComponent`, que mantienen el índice por tipo de `getComponent`. |
| `const ListaDE<Component * > * getComponents() const` | Devuelve la lista (no propietaria) de componentes de la entidad, en versión constante. |
| `template<typename T> T * getComponent()` | Plantilla que devuelve el primer componente, en orden de inserción, que es un `T` o deriva de `T` (`getComponent<Collider>()` encuentra cualquier collider), o `nullptr` si no hay. La respuesta sale del índice por tipo de la entidad: una consulta repetida, con el tipo presente o ausente, no vuelve a recorrer la lista. |
| `template<typename T> const T * getComponent() const` | Plantilla de solo lectura con el mismo resultado que la versión mutable, como `const T *`; comparte el índice por tipo. |
| `virtual bool saveEntity(std::string filename) = 0` | Guarda la entidad en su archivo binario (el nombre final lo decide el derivado). Devuelve `false` si el archivo no se pudo abrir. |
| `virtual bool loadEntity(std::string filename) = 0` | Carga la entidad desde su archivo binario (el nombre final lo decide el derivado). Devuelve `false` si el archivo no se pudo abrir. |
| `virtual Transform * getGlobalTransform()` | Devuelve el `Transform` global: el local compuesto con el global del padre (o el transform de origen) y, si hay un `SocketHueso` activo, con la matriz del hueso del `AnimadorEsqueletico` del padre. La consulta del `SocketHueso` en cada nivel sale del índice por tipo de `getComponent`, sin recorrer la lista cuando no hay ninguno. Devuelve el local si no hay padre o este es identidad, reutiliza el cálculo si nada cambió y apunta siempre al mismo miembro interno; `nullptr` si no hay `Transform`. El cálculo se reutiliza mientras el `Transform` local y el global del padre usados sean los mismos y tengan la misma revisión (`Transform::getRevision()`); con un `SocketHueso` activo se recalcula en cada consulta. Si una pasada de `SceneRegistry::actualizarTransformsGlobales` fijó el global de la entidad y desde entonces no cambió ninguna revisión de `Transform` ni ninguna jerarquía, devuelve el resultado fijado sin subir por los padres; las entidades con un `SocketHueso` en ellas o en un ancestro no se fijan. |
| `static void avisarCambioJerarquia()` | Incrementa el contador global de los cambios que pueden cambiar un transform global sin escribir ningún `Transform`: el padre, el transform de origen o los componentes de una entidad. |
| `static std::uint64_t empezarPasadaTransforms()` | Empieza una pasada de transforms globales: deja sin efecto los resultados fijados por la pasada anterior y devuelve el número de la pasada nueva. |
| `void actualizarGlobalEnPasada(std::uint64_t pasada)` | Calcula el global de la entidad con el global de su padre fijado en la misma pasada (o consultado con `getGlobalTransform` si el padre no pasó por ella) y lo fija con el número de la pasada. Anota si el global puede seguir a un hueso: la entidad tiene un `SocketHueso`, lo sigue su padre o el padre no pasó por la pasada. |
| `static void terminarPasadaTransforms(std::uint64_t pasada)` | Anota el contador de revisiones de `Transform` y el de cambios de jerarquía y deja vigente la pasada. |
| `static bool pasadaTransformsVigente(std::uint64_t pasada)` | Devuelve `true` si la pasada es la última que terminó y desde entonces no cambió ninguna revisión de `Transform` ni ninguna jerarquía. |
| `Transform * calcularGlobal(Transform * local,Transform * parentGlobal)` | Compone el `Transform` local con el global del padre (o el transform de origen): sin padre devuelve el local; con un `SocketHueso` activo y un `AnimadorEsqueletico` en el padre pasa por la matriz del hueso y recalcula siempre; con un padre identidad devuelve el local; si no, reutiliza `globalTransformCache` cuando los `Transform` usados y sus revisiones no cambiaron, y si cambiaron lo recalcula y lo descompone. |

### `struct Entity::CacheTransformGlobal`

Entradas del último transform global calculado: indica si es válido, el `Transform` local y el global del padre (o el transform de origen) usados y sus revisiones en ese cálculo.

### `struct Entity::ConsultaPorTipo`

Entrada del índice por tipo de `getComponent`: la dirección del `std::type_info` del tipo pedido y el componente encontrado como `void *` (`nullptr` si no hay).

## [`Entity/EntitySerializacion.cpp`](../../FunshiEngineGL/src/Entity/EntitySerializacion.cpp)

### `struct Entity::deserializeTransformOrigin::AvisoAlSalir`

Guarda local de `Entity::deserializeTransformOrigin` que, al salir de la función por cualquier camino, avisa del cambio de jerarquía.

| Función | Descripción |
|---|---|
| `~AvisoAlSalir()` | Llama a `Entity::avisarCambioJerarquia`. |

### Funciones libres e internas

| Función | Descripción |
|---|---|
| `void saltarInterfazNativaAnterior(std::ifstream * file)` | Salta en el flujo el bloque binario de un componente `UIComponent` (marca, versión, activo, z, tamaño y datos) para mantener alineada la lectura del objeto; activa `failbit` si la marca no coincide o el tamaño supera 4 MiB. |
| `bool esTransformIdentidad(const Transform * t)` | Devuelve `true` si el transform tiene traslación nula, ángulo de rotación nulo y escala 1 en los tres ejes (tolerancia 1e-6). |
