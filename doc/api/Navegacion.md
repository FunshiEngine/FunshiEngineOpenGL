# Referencia de API — Navegacion

**Español** · [English](Navegacion.en.md) · [Português](Navegacion.pt.md) · [Русский](Navegacion.ru.md) · [Deutsch](Navegacion.de.md) · [日本語](Navegacion.ja.md)

Navegación de agentes sobre una rejilla 2.5D. Hornea la rejilla consultando el motor de física con rayos, marca celdas libres, bloqueadas o de puerta con su altura de suelo, y calcula caminos con A* en ocho direcciones con suavizado por línea de vista.

Cada archivo de `FunshiEngineGL/src/` aparece con sus clases, structs, uniones y enums; debajo de cada tipo, una tabla con todas sus funciones miembro. Las funciones que no pertenecen a un tipo (libres, de un namespace o internas del archivo) se listan al final de cada archivo.

## [`Navegacion/NavGrid2D.h`](../../FunshiEngineGL/src/Navegacion/NavGrid2D.h)

### `class NavGrid2D`

Rejilla de navegación 2.5D sobre el plano XZ: cada celda guarda su estado (bloqueada, libre o puerta), la altura del suelo y un coste extra que penaliza puertas y bordes junto a paredes. Se hornea a partir de rayos del `PhysicsEngine` o se configura manualmente, y calcula caminos con A* y suavizado por línea de vista.

| Función | Descripción |
|---|---|
| `void limpiar()` | Vacía la rejilla dejando ancho y alto en 0 y liberando celdas, alturas y costes. |
| `bool valida() const` | Devuelve `true` si la rejilla tiene dimensiones positivas y celdas cargadas. |
| `bool hornear(PhysicsEngine & fisica,float minX,float minZ,float maxX,float maxZ,float tamCelda=0.65f,float radioAgente=0.40f,float alturaReferencia=0.0f)` | Construye la rejilla sobre el rectángulo indicado (tamaño de celda limitado a [0,25, 4] y hasta 256x256 celdas): por cada celda lanza un rayo vertical para hallar la altura del suelo y rayos horizontales en cruz a dos alturas, separados por `radioAgente`, para marcarla bloqueada o puerta, ignorando agentes dinámicos. Devuelve `false` si los límites no son finitos o no forman un rectángulo válido. |
| `void configurarManual(float minX,float minZ,float tamCelda,int ancho,int alto,const std::vector<std::uint8_t> & estados,float altura=0.0f)` | Construye la rejilla con los estados de celda dados, todos a la misma altura, y calcula los costes de borde. Deja la rejilla vacía si las dimensiones o el tamaño de celda no son válidos o faltan estados. |
| `int buscarCamino(float ax,float ay,float az,float bx,float by,float bz,std::vector<std::array<float,3>> & outPuntos,int maxPuntos=64) const` | Calcula un camino entre dos puntos del mundo con A* en ocho direcciones, sin cortar esquinas ni subir desniveles mayores a 1,15 m por celda; si no alcanza la meta usa la celda más cercana a ella. Suaviza la ruta por línea de vista y escribe hasta `maxPuntos` puntos en `outPuntos` sin incluir el de partida; devuelve la cantidad escrita, 0 si no hay camino. Reutiliza entre consultas los vectores de trabajo de la instancia. |
| `int ancho() const` | Devuelve la cantidad de celdas en X. |
| `int alto() const` | Devuelve la cantidad de celdas en Z. |
| `float tamCelda() const` | Devuelve el tamaño de la celda en unidades del mundo. |
| `std::uint8_t estadoCelda(int gx,int gz) const` | Devuelve el estado de la celda `(gx, gz)`, o `Bloqueada` si está fuera de la rejilla. |
| `bool enRango(int gx,int gz) const` | Devuelve `true` si las coordenadas de celda están dentro de la rejilla. |
| `int idx(int gx,int gz) const` | Devuelve el índice lineal de la celda en los vectores internos, `gz * ancho + gx`. |
| `bool esTransitable(int gx,int gz) const` | Devuelve `true` si la celda está dentro de la rejilla y no está bloqueada. |
| `void mundoAGrid(float wx,float wz,int & gx,int & gz) const` | Convierte una posición del mundo en coordenadas de celda, limitadas a los bordes de la rejilla. |
| `void gridAMundo(int gx,int gz,float & wx,float & wy,float & wz) const` | Devuelve el centro de la celda en coordenadas del mundo, con la altura del suelo registrada para esa celda (0 fuera de rango). |
| `bool celdaLibreMasCercana(int & gx,int & gz,int radioMax=6) const` | Si la celda no es transitable, busca en anillos crecientes hasta `radioMax` la celda transitable más cercana y actualiza `gx` y `gz`. Devuelve `false` si no encuentra ninguna. |
| `bool lineaLibreEnGrid(int x0,int z0,int x1,int z1) const` | Recorre con el algoritmo de Bresenham la línea entre dos celdas y devuelve `true` si todas son transitables, rechazando pasos diagonales que rozan celdas bloqueadas. |
| `void calcularCostesBorde()` | Calcula el coste extra de cada celda transitable: 1,55 para puertas y un factor adicional de 1,25 si alguna de sus ocho vecinas no es transitable. |

### `enum NavGrid2D::EstadoCelda`

Estado de una celda de la rejilla: `Bloqueada`, `Libre` o `Puerta` (transitable con coste extra).

### `struct NavGrid2D::NodoAbierto`

Nodo de la lista abierta de A* en `buscarCamino`: coste estimado total `f` e índice de celda. La lista es un vector de la instancia ordenado como montículo con `std::greater`.

| Función | Descripción |
|---|---|
| `bool operator >(const NodoAbierto & o) const` | Compara dos nodos por su coste `f`; se usa para que el montículo entregue primero el de menor coste. |

## [`Navegacion/NavGrid2D.cpp`](../../FunshiEngineGL/src/Navegacion/NavGrid2D.cpp)

### Funciones libres e internas

| Función | Descripción |
|---|---|
| `bool esObjetoDinamicoIgnorable(const Collider * col)` | Devuelve `true` si el collider pertenece a un objeto cuya etiqueta corresponde a un agente dinámico (`Enemigo`, `EnemigoMuerto`, `Jugador`, `Player`, `Fauna` o `ZonaComunicacion`), que el horneado ignora como obstáculo. |
| `bool esObjetoPuerta(const Collider * col)` | Devuelve `true` si el collider pertenece a un objeto con etiqueta `Puerta`. |
