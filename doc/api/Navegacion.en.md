# API Reference — Navegacion

[Español](Navegacion.md) · **English** · [Português](Navegacion.pt.md) · [Русский](Navegacion.ru.md) · [Deutsch](Navegacion.de.md) · [日本語](Navegacion.ja.md)

Agent navigation over a 2.5D grid. Bakes the grid by querying the physics engine with rays, marks cells as free, blocked or door with their ground height, and computes paths with eight-direction A* with line-of-sight smoothing.

Each file of `FunshiEngineGL/src/` is listed with its classes, structs, unions and enums; under each type, a table lists all of its member functions. Functions that do not belong to a type (free, namespace-level or file-internal) are listed at the end of each file.

## [`Navegacion/NavGrid2D.h`](../../FunshiEngineGL/src/Navegacion/NavGrid2D.h)

### `class NavGrid2D`

2.5D navigation grid on the XZ plane: each cell stores its state (blocked, free or door), the floor height and an extra cost that penalizes doors and edges next to walls. It is baked from `PhysicsEngine` rays or configured manually, and computes paths with A* and line-of-sight smoothing.

| Function | Description |
|---|---|
| `void limpiar()` | Empties the grid, leaving width and height at 0 and releasing cells, heights and costs. |
| `bool valida() const` | Returns `true` if the grid has positive dimensions and loaded cells. |
| `bool hornear(PhysicsEngine & fisica,float minX,float minZ,float maxX,float maxZ,float tamCelda=0.65f,float radioAgente=0.40f,float alturaReferencia=0.0f)` | Builds the grid over the given rectangle (cell size limited to [0,25, 4] and up to 256x256 cells): for each cell it casts a vertical ray to find the ground height and horizontal rays in a cross at two heights, separated by `radioAgente`, to mark it as blocked or door, ignoring dynamic agents. Returns `false` if the bounds are not finite or do not form a valid rectangle. |
| `void configurarManual(float minX,float minZ,float tamCelda,int ancho,int alto,const std::vector<std::uint8_t> & estados,float altura=0.0f)` | Builds the grid with the given cell states, all at the same height, and computes the edge costs. Leaves the grid empty if the dimensions or the cell size are not valid or states are missing. |
| `int buscarCamino(float ax,float ay,float az,float bx,float by,float bz,std::vector<std::array<float,3>> & outPuntos,int maxPuntos=64) const` | Computes a path between two world points with eight-direction A*, without cutting corners or climbing height differences greater than 1.15 m per cell; if it does not reach the goal it uses the cell closest to it. Smooths the route by line of sight and writes up to `maxPuntos` points into `outPuntos` excluding the starting one; returns the number written, 0 if there is no path. It reuses the instance's working vectors between queries. |
| `int ancho() const` | Returns the number of cells in X. |
| `int alto() const` | Returns the number of cells in Z. |
| `float tamCelda() const` | Returns the cell size in world units. |
| `std::uint8_t estadoCelda(int gx,int gz) const` | Returns the state of cell `(gx, gz)`, or `Bloqueada` if it is outside the grid. |
| `bool enRango(int gx,int gz) const` | Returns `true` if the cell coordinates are inside the grid. |
| `int idx(int gx,int gz) const` | Returns the linear index of the cell in the internal vectors, `gz * ancho + gx`. |
| `bool esTransitable(int gx,int gz) const` | Returns `true` if the cell is inside the grid and is not blocked. |
| `void mundoAGrid(float wx,float wz,int & gx,int & gz) const` | Converts a world position into cell coordinates, limited to the grid's edges. |
| `void gridAMundo(int gx,int gz,float & wx,float & wy,float & wz) const` | Returns the center of the cell in world coordinates, with the ground height recorded for that cell (0 out of range). |
| `bool celdaLibreMasCercana(int & gx,int & gz,int radioMax=6) const` | If the cell is not walkable, searches in growing rings up to `radioMax` for the nearest walkable cell and updates `gx` and `gz`. Returns `false` if none is found. |
| `bool lineaLibreEnGrid(int x0,int z0,int x1,int z1) const` | Walks the line between two cells with Bresenham's algorithm and returns `true` if all of them are walkable, rejecting diagonal steps that graze blocked cells. |
| `void calcularCostesBorde()` | Computes the extra cost of each walkable cell: 1.55 for doors and an additional factor of 1.25 if any of its eight neighbors is not walkable. |

### `enum NavGrid2D::EstadoCelda`

State of a grid cell: `Bloqueada`, `Libre` or `Puerta` (walkable with extra cost).

### `struct NavGrid2D::NodoAbierto`

Node of the A* open list in `buscarCamino`: total estimated cost `f` and cell index. The list is a vector of the instance kept as a heap with `std::greater`.

| Function | Description |
|---|---|
| `bool operator >(const NodoAbierto & o) const` | Compares two nodes by their cost `f`; used so that the heap delivers the one with the lowest cost first. |

## [`Navegacion/NavGrid2D.cpp`](../../FunshiEngineGL/src/Navegacion/NavGrid2D.cpp)

### Free and internal functions

| Function | Description |
|---|---|
| `bool esObjetoDinamicoIgnorable(const Collider * col)` | Returns `true` if the collider belongs to an object whose tag corresponds to a dynamic agent (`Enemigo`, `EnemigoMuerto`, `Jugador`, `Player`, `Fauna` or `ZonaComunicacion`), which baking ignores as an obstacle. |
| `bool esObjetoPuerta(const Collider * col)` | Returns `true` if the collider belongs to an object with the `Puerta` tag. |
