# API Reference — Matematicas

[Español](Matematicas.md) · **English** · [Português](Matematicas.pt.md) · [Русский](Matematicas.ru.md) · [Deutsch](Matematicas.de.md) · [日本語](Matematicas.ja.md)

The engine's basic math types. `vec3` and `vec2` are `float` vectors defined entirely in the header so that C++ scripts compiled as separate libraries can use them without depending on engine symbols.

Each file of `FunshiEngineGL/src/` is listed with its classes, structs, unions and enums; under each type, a table lists all of its member functions. Functions that do not belong to a type (free, namespace-level or file-internal) are listed at the end of each file.

## [`Matematicas/StructVec3.h`](../../FunshiEngineGL/src/Matematicas/StructVec3.h)

### `struct vec3`

Three-component `float` vector (`x`, `y`, `z`) with addition, subtraction, scaling, magnitude, normalization, distance, cross product and dot product. It is fully defined in the header so that dynamically loaded C++ scripts can use it; it is used by `Mesh` and other geometry types.

| Function | Description |
|---|---|
| `vec3()` | Constructs the zero vector (0, 0, 0). |
| `vec3(float x_,float y_,float z_)` | Constructs the vector with the given components. |
| `vec3 operator +(const vec3 & v) const` | Returns the component-wise sum with `v`. |
| `vec3 operator -(const vec3 & v) const` | Returns the component-wise subtraction of `v`. |
| `vec3 operator *(float k) const` | Returns the vector multiplied by the scalar `k`. |
| `float mag()` | Returns the Euclidean length of the vector. |
| `void normaliza()` | Divides each component by the vector's length, making it unit length; with a zero vector the components end up as NaN. |
| `float magnitude() const` | Returns the Euclidean length of the vector (`const` version of `mag`). |
| `float distance(const vec3 & v) const` | Returns the Euclidean distance between this point and `v`. |
| `vec3 prodVetorial(vec3 v)` | Returns the vector (cross) product of this vector and `v`. |
| `float dot(const vec3 & v) const` | Returns the dot product with `v`. |
| `void print()` | Writes the vector to `std::cout` with the format `(x,y,z)`. |

### `struct vec2`

Two-component `float` vector (`x`, `y`), used mainly for UV coordinates.

| Function | Description |
|---|---|
| `vec2()` | Constructs the zero vector (0, 0). |
| `vec2(float x_,float y_)` | Constructs the vector with the given components. |
