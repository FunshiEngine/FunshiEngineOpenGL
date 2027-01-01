# Referencia de API — Fisicas

**Español** · [English](Fisicas.en.md) · [Português](Fisicas.pt.md) · [Русский](Fisicas.ru.md) · [Deutsch](Fisicas.de.md) · [日本語](Fisicas.ja.md)

Subsistema de simulación física del motor sobre Bullet. Expone la fachada `PhysicsEngine`, que delega en un backend `IPhysicsBackend` (implementado por `BulletPhysicsAdapter`) para el paso de simulación, los rayos, la gravedad y los eventos de contacto, y agrega utilidades de formas de colisión (cascos convexos, terrenos por bloques) y la detección de superposición para colliders sin `RigidBody`.

Cada archivo de `FunshiEngineGL/src/` aparece con sus clases, structs, uniones y enums; debajo de cada tipo, una tabla con todas sus funciones miembro. Las funciones que no pertenecen a un tipo (libres, de un namespace o internas del archivo) se listan al final de cada archivo.

## [`Fisicas/BulletPhysicsAdapter.h`](../../FunshiEngineGL/src/Fisicas/BulletPhysicsAdapter.h)

### `struct FiltroCapasFisica`

Filtro de la fase ancha de Bullet (`btOverlapFilterCallback`) que instala `BulletPhysicsAdapter`. Solo acepta pares cuyos grupos y máscaras de capa de colisión coinciden en ambos sentidos y descarta los pares de dos cuerpos estáticos o cinemáticos.

| Función | Descripción |
|---|---|
| `bool needBroadphaseCollision(btBroadphaseProxy * a,btBroadphaseProxy * b) const override` | Devuelve `true` si el grupo de cada proxy está en la máscara del otro y no son ambos objetos estáticos o cinemáticos; en otro caso, `false`. |

### `class BulletPhysicsAdapter`

Implementación de `IPhysicsBackend` sobre un `btDiscreteDynamicsWorld` de Bullet. Mantiene el registro de `RigidBody` y cuáles están insertados en el mundo, aplica la configuración de física del proyecto (frecuencia, subpasos, reposo, piso invisible, matriz de capas), avanza la simulación a paso fijo y traduce los manifolds de contacto en `EventoContacto` de inicio, persistencia y fin.

| Función | Descripción |
|---|---|
| `void sincronizarCuerpoEnMundo(RigidBody * body)` | Inserta o saca un cuerpo del mundo según tenga cuerpo de Bullet, collider y simulación activa: al entrar le asigna grupo y máscara de capa, reposo y gravedad vigente; si ya estaba, actualiza subformas compuestas y su AABB si quedó sucia; al salir lo quita, limpia su estado de suelo y olvida sus contactos. |
| `void sincronizarTodosEnMundo()` | Aplica `sincronizarCuerpoEnMundo` a cada cuerpo registrado. |
| `void olvidarContactosDe(Collider * quitado)` | Limpia los contactos del collider indicado, lo quita de la lista de contactos de los demás colliders registrados y elimina los pares del paso anterior y los eventos pendientes que lo incluyen. |
| `void aplicarConfiguracion()` | Lee la configuración de física de `ConfigRendimiento`: si cambió la firma de capas reinserta los cuerpos con su grupo y máscara nuevos, agrega o quita el piso invisible según `pisoInvisible` y, si cambió `dormir`, reaplica el reposo a los cuerpos del mundo. |
| `void aplicarReposo(RigidBody * body) const` | Fuerza `DISABLE_DEACTIVATION` en el cuerpo de Bullet si el reposo está deshabilitado en el proyecto o el cuerpo no puede dormir; si no, devuelve a `ACTIVE_TAG` un cuerpo que estaba con desactivación deshabilitada. |
| `static int grupoCapa(int capa)` | Devuelve el grupo de colisión de Bullet de una capa del proyecto: el bit `1 << (capa & 31)`. |
| `static int mascaraCapa(int capa)` | Devuelve la máscara de colisión de Bullet de una capa según la matriz de capas de la configuración de física del proyecto. |
| `RigidBody * cuerpoRegistrado(const btCollisionObject * objeto) const` | Devuelve el `RigidBody` guardado en el `userPointer` del objeto de Bullet si está insertado en el mundo y con simulación activa; `nullptr` para el piso, un cuerpo inactivo o uno no registrado. |
| `BulletPhysicsAdapter()` | Crea la configuración de colisión, el dispatcher, la fase ancha DBVT, el solver de impulsos secuenciales y el mundo dinámico con gravedad `kGravedadPorDefectoY`; instala el filtro de capas y el callback de inicio de subpaso, crea el piso plano estático en y = -1 y aplica la configuración del proyecto. |
| `void stepSimulation(float deltaTime) override` | Aplica la configuración, sincroniza los cuerpos y avanza el mundo `deltaTime` segundos a paso fijo `1/hz` con un tope de subpasos, marcando si se superó. Luego recorre los manifolds: actualiza el estado de suelo y los contactos de cada collider y genera un `EventoContacto` por par (inicio o persistencia, con el punto de mayor impulso) y eventos de fin para los pares que dejaron de tocarse. |
| `void addRigidBody(RigidBody * body) override` | Registra el cuerpo (si tiene cuerpo de Bullet), lo inserta en el mundo si corresponde, fuerza `DISABLE_SIMULATION` si su simulación no está activa y le aplica la gravedad vigente del mundo. |
| `void removeRigidBody(RigidBody * body) override` | Quita el cuerpo del registro y, si estaba insertado, del mundo de Bullet, y olvida todos los contactos de su collider. |
| `std::vector<EventoContacto> tomarEventosContacto() override` | Devuelve los eventos de contacto acumulados en el último paso y vacía la lista interna. |
| `void tomarEventosContacto(std::vector<EventoContacto> & salida) override` | Deja en `salida` los eventos de contacto acumulados en el último paso intercambiando su almacenamiento con la lista interna, que queda vacía; ninguno de los dos vectores pierde su capacidad. |
| `void fijarGravedad(float x,float y,float z) override` | Fija la gravedad del mundo de Bullet y la propaga a cada cuerpo registrado mediante `aplicarGravedadMundo`. |
| `void gravedad(float & x,float & y,float & z) const override` | Escribe en `x`, `y`, `z` la gravedad actual del mundo; sin mundo devuelve (0, `kGravedadPorDefectoY`, 0). |
| `ResultadoRaycast raycast(float ox,float oy,float oz,float dx,float dy,float dz,float alcance,std::uint32_t mascaraCapas) override` | Aplica la configuración, sincroniza los cuerpos y lanza un rayo desde el origen en la dirección dada hasta `alcance`, limitado a las capas de `mascaraCapas`. Devuelve el impacto más cercano con distancia, punto, normal y el collider golpeado (el sub-collider exacto si el cuerpo es compuesto); sin impacto, `impacto` queda en `false`. |
| `ResultadoRaycast raycastIgnorando(float ox,float oy,float oz,float dx,float dy,float dz,float alcance,std::uint32_t mascaraCapas,const void * ignorarObjeto) override` | Como `raycast`, pero recoge todos los impactos y devuelve el más cercano cuyo collider (o collider raíz) no pertenezca al objeto `ignorarObjeto`. Si `ignorarObjeto` es `nullptr`, delega en `raycast`. |
| `EstadisticasMundoFisico estadisticas() const override` | Devuelve la cantidad de cuerpos no estáticos activos y dormidos del mundo, los pares superpuestos de la fase ancha y si el último paso superó el tope de subpasos. |
| `void fijarAvisoPasoFijo(std::function<void (float)> aviso) override` | Guarda la función que se invoca al comenzar cada subpaso fijo de Bullet con su duración; una función vacía desactiva el aviso. |
| `static ParColliders ordenarPar(Collider * a,Collider * b)` | Devuelve el par de colliders ordenado por dirección de memoria, para que `(a, b)` y `(b, a)` identifiquen el mismo contacto. |
| `static void alEmpezarSubpaso(btDynamicsWorld * mundo,btScalar paso)` | Callback de pre-tick de Bullet: recupera el adaptador desde la información de usuario del mundo e invoca el aviso de paso fijo con la duración del subpaso, si hay uno. |
| `~BulletPhysicsAdapter()` | Saca el piso invisible del mundo si estaba insertado y libera el cuerpo y la forma del piso, el mundo dinámico, el solver, la fase ancha, el dispatcher y la configuración de colisión de Bullet. |

### `struct BulletPhysicsAdapter::PuntoPaso`

Punto de contacto de un paso de simulación: par ordenado de colliders, posición en mundo, normal desde el primer collider del par, impulso aplicado y si alguno de los cuerpos es sensor. El vector que los contiene se reutiliza entre cuadros.

## [`Fisicas/BulletPhysicsAdapter.cpp`](../../FunshiEngineGL/src/Fisicas/BulletPhysicsAdapter.cpp)

### `struct BulletPhysicsAdapter::raycast::ClosestSubShapeCallback`

Callback local de `BulletPhysicsAdapter::raycast` derivado de `btCollisionWorld::ClosestRayResultCallback`. Además del impacto más cercano, guarda en `subShapeIdx` el índice de la subforma (o del triángulo) golpeada, para resolver el sub-collider de un cuerpo compuesto.

| Función | Descripción |
|---|---|
| `ClosestSubShapeCallback(const btVector3 & from,const btVector3 & to)` | Construye el callback para el rayo entre `from` y `to`, con `subShapeIdx` en -1. |
| `btScalar addSingleResult(btCollisionWorld::LocalRayResult & rayResult,bool normalInWorldSpace) override` | Registra el índice de subforma del resultado (`m_shapePart` o, si es negativo, `m_triangleIndex`; -1 sin información local) y delega en la implementación base, cuyo valor de retorno devuelve. |

### `struct BulletPhysicsAdapter::raycastIgnorando::AllHitsSubShapeCallback`

Callback local de `BulletPhysicsAdapter::raycastIgnorando` derivado de `btCollisionWorld::AllHitsRayResultCallback`. Junto a cada impacto del rayo guarda en `subShapeIndices` el índice de subforma o triángulo golpeado, en el mismo orden que los objetos de colisión.

| Función | Descripción |
|---|---|
| `AllHitsSubShapeCallback(const btVector3 & from,const btVector3 & to)` | Construye el callback que acumula todos los impactos del rayo entre `from` y `to`. |
| `btScalar addSingleResult(btCollisionWorld::LocalRayResult & rayResult,bool normalInWorldSpace) override` | Agrega a `subShapeIndices` el índice de subforma o triángulo del impacto (-1 sin información local) y delega en la implementación base, cuyo valor devuelve. |

## [`Fisicas/CascoConvexo.h`](../../FunshiEngineGL/src/Fisicas/CascoConvexo.h)

### Funciones libres e internas

| Función | Descripción |
|---|---|
| `std::unique_ptr<btConvexHullShape> crearCascoConvexo(const std::vector<vec3> & vertices,bool simplificar)` | Crea un `btConvexHullShape` con los vértices dados y lo optimiza para conservar solo los puntos del casco; si se degenera usa los vértices tal cual y, con `simplificar` y más de `kMaxPuntosCasco` puntos, lo reemplaza por un casco aproximado de `btShapeHull`. Devuelve `nullptr` con menos de 4 vértices. |

## [`Fisicas/ContactoFisico.h`](../../FunshiEngineGL/src/Fisicas/ContactoFisico.h)

### `enum TipoContacto`

Fase de un contacto entre dos colliders: `Inicio` (primer paso en que se tocan), `Persistencia` (siguen en contacto) o `Fin` (dejaron de tocarse).

### `struct EventoContacto`

Evento de contacto entre dos colliders que emiten el backend físico y `DetectorColisionesSinCuerpo`: los dos colliders, la fase (`TipoContacto`), el punto y la normal de contacto, el impulso aplicado y si el contacto es de sensor (sin respuesta física).

## [`Fisicas/DetectorColisionesSinCuerpo.h`](../../FunshiEngineGL/src/Fisicas/DetectorColisionesSinCuerpo.h)

### `class DetectorColisionesSinCuerpo`

Detector geométrico de superposición para colliders sin `RigidBody`. Usa un `btCollisionWorld` propio para evaluar los pares en que al menos un objeto carece de cuerpo, sin aplicar respuesta física, y emite eventos de contacto de inicio, persistencia y fin marcados como sensor.

| Función | Descripción |
|---|---|
| `DetectorColisionesSinCuerpo()` | Crea la configuración de colisión, el dispatcher, la fase ancha DBVT y el `btCollisionWorld` que usa para las pruebas de pares. |
| `~DetectorColisionesSinCuerpo()` | Destructor por defecto: libera el mundo de colisión y sus componentes de Bullet. |
| `DetectorColisionesSinCuerpo(const DetectorColisionesSinCuerpo &) = delete` | Constructor de copia eliminado: `DetectorColisionesSinCuerpo` no se puede copiar. |
| `DetectorColisionesSinCuerpo & operator =(const DetectorColisionesSinCuerpo &) = delete` | Operador de asignación por copia eliminado: `DetectorColisionesSinCuerpo` no se puede copiar. |
| `std::vector<EventoContacto> detectar(ListaDE<GameObject * > * objetos)` | Recorre los objetos activos con collider, filtra con un barrido por X y la matriz de capas los pares con al menos un collider sin `RigidBody` cuyas AABB se tocan y los prueba con `contactPairTest`. Registra los contactos en los colliders y devuelve los eventos de inicio, persistencia y fin del cuadro; con lista nula o vacía limpia el historial y devuelve un vector vacío. |
| `void limpiar()` | Descarta el historial de pares en contacto del cuadro anterior. |
| `static ParColliders ordenarPar(Collider * a,Collider * b)` | Devuelve el par de colliders ordenado por dirección de memoria, para identificar un contacto sin importar el orden. |

## [`Fisicas/DetectorColisionesSinCuerpo.cpp`](../../FunshiEngineGL/src/Fisicas/DetectorColisionesSinCuerpo.cpp)

### `struct (anónimo)::EntradaCollider`

Datos de un collider activo para una pasada de `DetectorColisionesSinCuerpo::detectar`: el collider, su forma de Bullet, transformación global, AABB, si tiene `RigidBody`, su capa de colisión y la máscara de capas con las que choca.

### `struct (anónimo)::CallbackPar`

Callback de `contactPairTest` de Bullet que guarda si hubo contacto dentro de la tolerancia y el punto y la normal del punto de menor distancia.

| Función | Descripción |
|---|---|
| `btScalar addSingleResult(btManifoldPoint & cp,const btCollisionObjectWrapper *,int,int,const btCollisionObjectWrapper *,int,int) override` | Si la distancia del punto es menor o igual a la tolerancia de contacto y a la mejor registrada, marca el contacto y guarda el punto medio y la normal. Devuelve 0. |

### Funciones libres e internas

| Función | Descripción |
|---|---|
| `btTransform construirTransformBullet(const Transform & globalTransform)` | Convierte un `Transform` global del motor (traslación y rotación eje-ángulo en grados) en un `btTransform`; usa el eje Y si el eje de rotación es nulo. |
| `bool aabbSeSolapan(const btVector3 & minA,const btVector3 & maxA,const btVector3 & minB,const btVector3 & maxB)` | Devuelve `true` si las dos cajas alineadas a los ejes se superponen en los tres ejes, con la tolerancia de contacto como margen. |

## [`Fisicas/FormaFisicaTerreno.h`](../../FunshiEngineGL/src/Fisicas/FormaFisicaTerreno.h)

### `class FormaFisicaTerreno`

Forma de colisión de Bullet para un terreno, dividida en bloques dentro de una `btCompoundShape` en el espacio local del terreno. Cada bloque sin huecos es un `btHeightfieldTerrainShape` con su propio buffer de alturas, cada bloque con huecos es una malla `btBvhTriangleMeshShape` sin las celdas perforadas y un bloque completamente hueco se omite; conserva vivas las formas hijas y sus buffers y permite rehacer solo los bloques de una región.

| Función | Descripción |
|---|---|
| `FormaFisicaTerreno()` | Constructor por defecto: sin bloques, con paso 1 y bloques de 64 celdas. |
| `~FormaFisicaTerreno()` | Destructor por defecto: libera las formas de los bloques, sus mallas y sus buffers de alturas. |
| `FormaFisicaTerreno(const FormaFisicaTerreno &) = delete` | Constructor de copia eliminado: `FormaFisicaTerreno` no se puede copiar. |
| `FormaFisicaTerreno & operator =(const FormaFisicaTerreno &) = delete` | Operador de asignación por copia eliminado: `FormaFisicaTerreno` no se puede copiar. |
| `std::unique_ptr<btCompoundShape> construir(const funshi::assets::DatosTerrenoAsset & datos,int tamanoChunk=0,int paso=1)` | Arma todos los bloques a partir de los datos del terreno con el tamaño de bloque (0 = el del asset o 64) y el paso de muestreo indicados, y devuelve la forma compuesta que los contiene, cuya propiedad pasa a quien llama. Si el heightmap no coincide con la resolución devuelve una compuesta vacía. |
| `static int pasoSimplificado(const funshi::assets::DatosTerrenoAsset & datos,float celdaMaxima=0.5f)` | Devuelve la mayor potencia de 2 (hasta 16) que deja las celdas de colisión en `celdaMaxima` o menos y divide a las celdas del terreno; 1 si las celdas ya miden eso o más. |
| `void reconstruirRegion(btCompoundShape & compuesta,const funshi::assets::DatosTerrenoAsset & datos,int x0,int z0,int x1,int z1)` | Rehace los bloques que tocan el rectángulo de celdas [`x0`, `x1`] × [`z0`, `z1`] (más una celda de borde): quita sus formas de la compuesta, las vuelve a armar con la escala actual de la compuesta y recalcula su AABB. |
| `int bloquesPorLado() const` | Devuelve la cantidad de bloques por lado de la grilla. |
| `int paso() const` | Devuelve el paso de muestreo de alturas usado (1 = todos los vértices). |
| `int tamanoChunk() const` | Devuelve el tamaño de cada bloque en celdas de colisión. |
| `int bloquesHeightfield() const` | Devuelve cuántos bloques son heightfield (con forma y sin malla de triángulos). |
| `int bloquesMalla() const` | Devuelve cuántos bloques son mallas de triángulos por tener huecos. |
| `int bloquesVacios() const` | Devuelve cuántos bloques no tienen forma por ser completamente hueco. |
| `void armarBloque(Bloque & bloque,const funshi::assets::DatosTerrenoAsset & datos,int bx,int bz,float origen[3]) const` | Libera la forma anterior del bloque (`bx`, `bz`) y la vuelve a construir: heightfield centrado si no tiene huecos, malla de triángulos sin las celdas hueco si tiene algunos, o nada si es completamente hueco. Escribe en `origen` la posición local del hijo dentro de la compuesta. |

### `struct FormaFisicaTerreno::Bloque`

Bloque de la forma de terreno: el buffer de alturas del heightfield, la malla de triángulos si el bloque tiene huecos y la forma de colisión resultante (nula si es completamente hueco).

## [`Fisicas/FormaFisicaTerreno.cpp`](../../FunshiEngineGL/src/Fisicas/FormaFisicaTerreno.cpp)

### Funciones libres e internas

| Función | Descripción |
|---|---|
| `bool esHuecoFino(const fa::DatosTerrenoAsset & datos,int cx,int cz)` | Devuelve `true` si la celda fina (`cx`, `cz`) del terreno está marcada como hueco en el `holemap` (valor menor a 128). |
| `bool esHueco(const fa::DatosTerrenoAsset & datos,int paso,int cx,int cz)` | Devuelve `true` si la celda de colisión (`cx`, `cz`), que abarca `paso` × `paso` celdas finas, es hueco porque la mayoría de sus celdas finas lo son; `false` si el terreno no tiene `holemap`. |
| `int pasoValido(int celdas,int paso)` | Devuelve la mayor potencia de 2, hasta el mínimo entre `paso` y 16, que divide exactamente a `celdas`. |

## [`Fisicas/IPhysicsBackend.h`](../../FunshiEngineGL/src/Fisicas/IPhysicsBackend.h)

### `struct ResultadoRaycast`

Resultado de un raycast del mundo físico: si hubo impacto, la distancia, el punto y la normal del impacto y el `Collider` golpeado.

### `struct EstadisticasMundoFisico`

Contadores de diagnóstico del mundo físico: cuerpos activos y dormidos, pares de la fase ancha y si el último paso necesitó más subpasos que el tope.

### `class IPhysicsBackend`

Interfaz del backend de simulación física que usa `PhysicsEngine`: paso de simulación, alta y baja de `RigidBody`, eventos de contacto, gravedad global, raycasts, estadísticas y aviso de subpaso fijo. `BulletPhysicsAdapter` la implementa sobre Bullet.

| Función | Descripción |
|---|---|
| `virtual ~IPhysicsBackend() = default` | Destructor virtual por defecto. |
| `virtual void stepSimulation(float deltaTime) = 0` | Avanza la simulación `deltaTime` segundos. Virtual pura. |
| `virtual void addRigidBody(RigidBody * body) = 0` | Registra un `RigidBody` en el mundo físico. Virtual pura. |
| `virtual void removeRigidBody(RigidBody * body) = 0` | Quita un `RigidBody` del mundo físico. Virtual pura. |
| `virtual std::vector<EventoContacto> tomarEventosContacto() = 0` | Devuelve y consume los eventos de contacto generados por el último paso. Virtual pura. |
| `virtual void tomarEventosContacto(std::vector<EventoContacto> & salida)` | Reemplaza el contenido de `salida` con los eventos de contacto del último paso y los consume, para que quien llama en cada cuadro conserve la capacidad del vector. La implementación por defecto copia el resultado de `tomarEventosContacto()`. |
| `virtual void fijarGravedad(float x,float y,float z) = 0` | Fija la gravedad global del mundo. Virtual pura. |
| `virtual void gravedad(float & x,float & y,float & z) const = 0` | Escribe la gravedad global actual en los tres parámetros de salida. Virtual pura. |
| `virtual ResultadoRaycast raycast(float ox,float oy,float oz,float dx,float dy,float dz,float alcance,std::uint32_t mascaraCapas) = 0` | Lanza un rayo desde el origen en la dirección dada hasta `alcance`, contra las capas de `mascaraCapas` (bit 0 = capa 0), y devuelve el impacto. Virtual pura. |
| `virtual ResultadoRaycast raycastIgnorando(float ox,float oy,float oz,float dx,float dy,float dz,float alcance,std::uint32_t mascaraCapas,const void * ignorarObjeto)` | Raycast que excluye al objeto `ignorarObjeto`. La implementación por defecto ignora ese parámetro y delega en `raycast`. |
| `virtual EstadisticasMundoFisico estadisticas() const` | Devuelve las estadísticas del mundo; la implementación por defecto devuelve todos los contadores en cero. |
| `virtual void fijarAvisoPasoFijo(std::function<void (float)> aviso) = 0` | Fija la función que el backend invoca al comenzar cada subpaso fijo con su duración; vacía no avisa. Virtual pura. |

## [`Fisicas/PhysicsEngine.h`](../../FunshiEngineGL/src/Fisicas/PhysicsEngine.h)

### `class PhysicsEngine`

Fachada del mundo físico que usa el resto del motor sin exponer Bullet. Posee un `IPhysicsBackend` inyectado por constructor (por defecto `BulletPhysicsAdapter`) y le delega todas las operaciones; sin backend responde con valores neutros.

| Función | Descripción |
|---|---|
| `PhysicsEngine()` | Crea la fachada con un `BulletPhysicsAdapter` como backend. |
| `explicit PhysicsEngine(std::unique_ptr<IPhysicsBackend> backend)` | Crea la fachada con el backend recibido, del que toma la propiedad; puede ser `nullptr` para operar sin mundo físico. |
| `~PhysicsEngine()` | Destructor por defecto: destruye el backend. |
| `PhysicsEngine(const PhysicsEngine &) = delete` | Constructor de copia eliminado: `PhysicsEngine` no se puede copiar. |
| `PhysicsEngine & operator =(const PhysicsEngine &) = delete` | Operador de asignación por copia eliminado: `PhysicsEngine` no se puede copiar. |
| `void stepSimulation(float deltaTime)` | Avanza la simulación del backend `deltaTime` segundos; sin backend no hace nada. |
| `EstadisticasMundoFisico estadisticas() const` | Devuelve las estadísticas del backend, o contadores en cero si no hay backend. |
| `void addRigidBody(RigidBody * body)` | Registra el cuerpo en el backend, si existe. |
| `void removeRigidBody(RigidBody * body)` | Quita el cuerpo del backend, si existe. |
| `std::vector<EventoContacto> tomarEventosContacto()` | Devuelve y consume los eventos de contacto del backend; sin backend devuelve un vector vacío. |
| `void tomarEventosContacto(std::vector<EventoContacto> & salida)` | Reemplaza el contenido de `salida` con los eventos de contacto del backend y los consume; sin backend deja `salida` vacía. |
| `void fijarGravedad(float x,float y,float z)` | Fija la gravedad global en el backend, si existe. |
| `void gravedad(float & x,float & y,float & z) const` | Escribe la gravedad del backend en los parámetros de salida; sin backend devuelve (0, `kGravedadPorDefectoY`, 0). |
| `ResultadoRaycast raycast(float ox,float oy,float oz,float dx,float dy,float dz,float alcance,std::uint32_t mascaraCapas=0xFFFFFFFFu)` | Delega el raycast en el backend contra las capas de `mascaraCapas` (todas por defecto); sin backend devuelve un resultado sin impacto. |
| `ResultadoRaycast raycastIgnorando(float ox,float oy,float oz,float dx,float dy,float dz,float alcance,std::uint32_t mascaraCapas,const void * ignorarObjeto)` | Delega en el backend un raycast que excluye al objeto `ignorarObjeto`; sin backend devuelve un resultado sin impacto. |
| `void fijarAvisoPasoFijo(std::function<void (float)> aviso)` | Pasa al backend la función que se invoca al comenzar cada subpaso fijo, si hay backend. |
