# Referencia de API — Matematicas

**Español** · [English](Matematicas.en.md) · [Português](Matematicas.pt.md) · [Русский](Matematicas.ru.md) · [Deutsch](Matematicas.de.md) · [日本語](Matematicas.ja.md)

Tipos matemáticos básicos del motor. `vec3` y `vec2` son vectores de `float` definidos íntegramente en el encabezado para que los scripts C++ compilados como bibliotecas aparte puedan usarlos sin depender de símbolos del motor.

Cada archivo de `FunshiEngineGL/src/` aparece con sus clases, structs, uniones y enums; debajo de cada tipo, una tabla con todas sus funciones miembro. Las funciones que no pertenecen a un tipo (libres, de un namespace o internas del archivo) se listan al final de cada archivo.

## [`Matematicas/StructVec3.h`](../../FunshiEngineGL/src/Matematicas/StructVec3.h)

### `struct vec3`

Vector de tres componentes `float` (`x`, `y`, `z`) con suma, resta, escalado, magnitud, normalización, distancia, producto vectorial y producto escalar. Se define completo en el encabezado para que lo usen los scripts C++ cargados dinámicamente; lo emplean `Mesh` y otros tipos de geometría.

| Función | Descripción |
|---|---|
| `vec3()` | Construye el vector nulo (0, 0, 0). |
| `vec3(float x_,float y_,float z_)` | Construye el vector con las componentes indicadas. |
| `vec3 operator +(const vec3 & v) const` | Devuelve la suma componente a componente con `v`. |
| `vec3 operator -(const vec3 & v) const` | Devuelve la resta componente a componente de `v`. |
| `vec3 operator *(float k) const` | Devuelve el vector multiplicado por el escalar `k`. |
| `float mag()` | Devuelve la longitud euclidiana del vector. |
| `void normaliza()` | Divide cada componente por la longitud del vector, dejándolo unitario; con un vector nulo las componentes quedan en NaN. |
| `float magnitude() const` | Devuelve la longitud euclidiana del vector (versión `const` de `mag`). |
| `float distance(const vec3 & v) const` | Devuelve la distancia euclidiana entre este punto y `v`. |
| `vec3 prodVetorial(vec3 v)` | Devuelve el producto vectorial (cruz) de este vector por `v`. |
| `float dot(const vec3 & v) const` | Devuelve el producto escalar con `v`. |
| `void print()` | Escribe el vector en `std::cout` con el formato `(x,y,z)`. |

### `struct vec2`

Vector de dos componentes `float` (`x`, `y`), usado principalmente para coordenadas UV.

| Función | Descripción |
|---|---|
| `vec2()` | Construye el vector nulo (0, 0). |
| `vec2(float x_,float y_)` | Construye el vector con las componentes indicadas. |
