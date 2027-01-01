# Referencia de API — Particulas

**Español** · [English](Particulas.en.md) · [Português](Particulas.pt.md) · [Русский](Particulas.ru.md) · [Deutsch](Particulas.de.md) · [日本語](Particulas.ja.md)

Sistema de partículas en CPU, sin dependencias de OpenGL: parámetros de emisión, estado de cada partícula, simulación con presupuesto acotado y generación de la geometría de cuadriláteros para el renderer. Incluye los perfiles de efecto, con curvas de tamaño y color, atlas de cuadros y su lectura y escritura en JSON.

Cada archivo de `FunshiEngineGL/src/` aparece con sus clases, structs, uniones y enums; debajo de cada tipo, una tabla con todas sus funciones miembro. Las funciones que no pertenecen a un tipo (libres, de un namespace o internas del archivo) se listan al final de cada archivo.

## [`Particulas/ParametrosEmisor.h`](../../FunshiEngineGL/src/Particulas/ParametrosEmisor.h)

### `struct ParametrosEmisor`

Parámetros editables de un emisor de partículas: cantidad por segundo, rangos de vida, velocidad y tamaño, color inicial, dirección y apertura del cono de emisión, gravedad, rozamiento y rotación inicial con su velocidad. `SistemaParticulas` los lee al emitir y copia a cada partícula los que necesita.

## [`Particulas/Particula.h`](../../FunshiEngineGL/src/Particulas/Particula.h)

### `struct Particula`

Estado de una partícula viva: posición, velocidad, gravedad, color, vida restante y total, tamaño base y efectivo, rozamiento, rotación y su velocidad, índice de su perfil de efecto en la tabla del `SistemaParticulas` (`indicePerfil`), id de la ruta de textura opcional que reemplaza la del perfil (`idTexturaOverride`) y cuadro inicial del atlas; `kSinIndice` indica que no tiene perfil o ruta. La simula `SistemaParticulas` y la dibuja el renderer.

| Función | Descripción |
|---|---|
| `bool viva() const` | Devuelve `true` si a la partícula le queda vida. |
| `float fraccionVida() const` | Devuelve la fracción de vida transcurrida, de 0 al nacer a 1 al morir; devuelve 1 si la vida máxima no es positiva. |

## [`Particulas/ParticulasBuilder.h`](../../FunshiEngineGL/src/Particulas/ParticulasBuilder.h)

### `class ParticulasBuilder`

Generador en CPU de la geometría de las partículas: expande cada partícula en un cuadrilátero de dos triángulos (6 vértices sin índices) con tamaño y rotación aplicados, cada vértice con posición, UV y color RGBA en 9 floats. Expone el stride y los desplazamientos de atributos para configurar el VAO.

| Función | Descripción |
|---|---|
| `static std::size_t stride()` | Devuelve el tamaño en bytes de un vértice (9 floats). |
| `static std::size_t offsetPosicion()` | Devuelve el desplazamiento en bytes de la posición dentro del vértice (0). |
| `static std::size_t offsetUv()` | Devuelve el desplazamiento en bytes de las coordenadas UV dentro del vértice (3 floats). |
| `static std::size_t offsetColor()` | Devuelve el desplazamiento en bytes del color dentro del vértice (5 floats). |
| `void limpiar()` | Descarta los vértices acumulados conservando la capacidad reservada y pone en 0 la cuenta de partículas. |
| `void agregarParticula(const Particula & particula,const float uv[4])` | Agrega el cuadrilátero de la partícula expandido en el plano XY con la región de textura `uv` (u0, v0, u1, v1). |
| `void agregarParticula(const Particula & particula,const float uv[4],const float cameraRight[3],const float cameraUp[3])` | Agrega el cuadrilátero de la partícula orientado hacia la cámara: expande y rota cada esquina sobre los ejes `cameraRight` y `cameraUp` (XY si son nulos), asigna las UV dentro de la región `uv` y el color de la partícula. |
| `bool vacio() const` | Devuelve `true` si no hay vértices acumulados. |
| `std::size_t cantidadVertices() const` | Devuelve la cantidad de vértices acumulados. |
| `std::size_t cantidadParticulas() const` | Devuelve la cantidad de partículas agregadas. |
| `const float * vertices() const` | Devuelve un puntero a los vértices acumulados, o `nullptr` si no hay ninguno. |
| `std::size_t bytes() const` | Devuelve el tamaño en bytes de los vértices acumulados. |

## [`Particulas/Perfil/EscritorPerfil.h`](../../FunshiEngineGL/src/Particulas/Perfil/EscritorPerfil.h)

### Funciones libres e internas

| Función | Descripción |
|---|---|
| `bool guardarPerfilAJson(const std::string & rutaAbsoluta,const PerfilParticula & perfil,std::string & error)` | Valida el perfil (vida mínima positiva, mínimos no mayores que los máximos, rozamiento no negativo) y lo escribe como JSON en `rutaAbsoluta`, creando la carpeta si hace falta; solo escribe los campos opcionales con contenido y convierte los giros a grados. Devuelve `false` y describe el motivo en `error` si falla la validación o la escritura. |

## [`Particulas/Perfil/LectorPerfil.h`](../../FunshiEngineGL/src/Particulas/Perfil/LectorPerfil.h)

### Funciones libres e internas

| Función | Descripción |
|---|---|
| `bool cargarPerfilDesdeJson(const std::string & rutaAbsoluta,PerfilParticula & out,std::string & error)` | Carga un perfil de efecto desde un archivo JSON, validando tipos y rangos de cada campo (vida, velocidad, aceleración, rozamiento, curvas de tamaño y color, mezcla, giros en grados, atlas de 1 a 64 cuadros por lado, modo de atlas y cuadros por segundo). Solo escribe en `out` si el archivo completo es válido; si no, devuelve `false` con el motivo en `error`. |

## [`Particulas/Perfil/LectorPerfil.cpp`](../../FunshiEngineGL/src/Particulas/Perfil/LectorPerfil.cpp)

### Funciones libres e internas

| Función | Descripción |
|---|---|
| `bool leerNumeros(const nlohmann::json & objeto,const char * campo,std::size_t cantidad,std::vector<float> & salida,std::string & error)` | Lee del objeto JSON el campo `campo` como un array JSON de exactamente `cantidad` números en `salida`. Devuelve `true` si el campo no existe, y `false` con el motivo en `error` si no tiene la forma esperada. |

## [`Particulas/Perfil/PerfilParticula.h`](../../FunshiEngineGL/src/Particulas/Perfil/PerfilParticula.h)

### `struct PerfilParticula`

Perfil de efecto de partícula: textura, rangos de vida y velocidad, aceleración, rozamiento, curvas de multiplicador de tamaño y de color RGBA por fracción de vida, mezcla aditiva o alfa, rangos de giro aleatorio y atlas de cuadros con su modo de selección. Se comparte entre el emisor y sus partículas.

| Función | Descripción |
|---|---|
| `int cuadros() const` | Devuelve la cantidad de cuadros del atlas (columnas por filas). |
| `int cuadroEn(float fraccion,float edad,int cuadroInicial) const` | Devuelve el cuadro del atlas para una partícula según el modo: proporcional a `fraccion` en `Vida`, `cuadroInicial` en `Azar`, o `cuadroInicial` más `edad` por `cuadrosPorSegundo` con módulo en `Bucle`. Devuelve 0 si el atlas tiene un solo cuadro. |
| `void regionCuadro(int cuadro,float uv[4]) const` | Escribe en `uv` la región (u0, v0, u1, v1) del cuadro dentro de la textura, recorriendo el atlas por filas desde arriba a la izquierda y con v creciente hacia arriba. |
| `bool tieneCurvas() const` | Devuelve `true` si el perfil tiene curva de tamaños o de colores. |
| `float multiplicadorTamano(float f) const` | Devuelve el multiplicador de tamaño en la fracción de vida `f`, interpolado linealmente entre los puntos de la curva; devuelve 1 si no hay curva. |
| `void colorEn(float f,float salida[4]) const` | Escribe en `salida` el color RGBA en la fracción de vida `f`, interpolado linealmente entre los puntos de la curva; sin curva escribe blanco opaco. |

### `enum PerfilParticula::ModoAtlas`

Forma en que cada partícula elige el cuadro del atlas: `Vida` (recorre todos los cuadros a lo largo de la vida), `Azar` (uno fijo elegido al nacer) o `Bucle` (empieza en uno al azar y avanza a `cuadrosPorSegundo`).

## [`Particulas/SistemaParticulas.h`](../../FunshiEngineGL/src/Particulas/SistemaParticulas.h)

### `class SistemaParticulas`

Simulación de partículas en CPU con presupuesto acotado de partículas vivas: emite partículas desde un punto con parámetros de emisor y perfil opcional, integra rozamiento, gravedad y rotación, aplica las curvas del perfil y retira las muertas. Al llenarse el presupuesto descarta la más vieja; usa un `std::mt19937` con semilla configurable para resultados reproducibles. Guarda una tabla de perfiles y otra de rutas de textura propias, con una entrada por perfil o ruta distintos con partículas vivas y la cuenta de partículas que la usan: la entrada conserva el perfil mientras quede una partícula suya, aunque el emisor desaparezca, y lo suelta al morir la última.

| Función | Descripción |
|---|---|
| `explicit SistemaParticulas(std::size_t presupuesto=kPresupuestoPorDefecto)` | Crea el sistema vacío con el presupuesto indicado (4000 por defecto) y el generador aleatorio con semilla 12345. |
| `void emitir(const ParametrosEmisor & parametros,const float origen[3],const std::shared_ptr<const PerfilParticula> & perfil=nullptr,const std::string & texturaOverride=std::string ())` | Crea una partícula en `origen` con vida, tamaño, velocidad y dirección aleatorias dentro de los rangos y el cono del emisor; si hay perfil, aplica el primer punto de sus curvas y suma giro y cuadro de atlas aleatorios. Si el presupuesto está lleno descarta la más vieja; no hace nada si el presupuesto es 0. El perfil y la ruta se registran una vez en las tablas y la partícula guarda sus índices. |
| `void actualizar(float deltaTime)` | Avanza la simulación `deltaTime` segundos: descuenta vida, aplica rozamiento y gravedad, integra posición y rotación, actualiza tamaño y color según el perfil y elimina las partículas muertas. No hace nada si `deltaTime` no es positivo. Las que mueren sueltan su perfil y su ruta. |
| `void limpiar()` | Elimina todas las partículas. También vacía las tablas de perfiles y rutas. |
| `const std::deque<Particula> & particulas() const` | Devuelve la colección de partículas vivas, de la más vieja a la más nueva. |
| `std::size_t cantidad() const` | Devuelve la cantidad de partículas vivas. |
| `const PerfilParticula * perfil(std::uint32_t indice) const` | Devuelve el perfil de una partícula a partir de su `indicePerfil`, o `nullptr` si no tiene. |
| `const std::string & texturaOverride(std::uint32_t id) const` | Devuelve la ruta de textura propia de una partícula a partir de su `idTexturaOverride`, o una cadena vacía si no tiene. |
| `std::size_t perfilesEnUso() const` | Devuelve la cantidad de perfiles distintos con partículas vivas. |
| `std::size_t rutasEnUso() const` | Devuelve la cantidad de rutas de textura propias distintas con partículas vivas. |
| `std::size_t presupuesto() const` | Devuelve el presupuesto máximo de partículas vivas. |
| `void fijarPresupuesto(std::size_t nuevo)` | Cambia el presupuesto y descarta las partículas más viejas hasta no superarlo. Las descartadas sueltan su perfil y su ruta. |
| `void fijarSemilla(std::uint32_t semilla)` | Reinicia el generador aleatorio con la semilla indicada. |
| `float uniforme(float minimo,float maximo)` | Devuelve un número aleatorio en [`minimo`, `maximo`) dividiendo la salida del generador por su máximo más uno; devuelve `minimo` sin consumir el generador si el rango está vacío. |
| `void direccionAleatoria(const float direccion[3],float dispersion,float salida[3])` | Escribe en `salida` una dirección aleatoria dentro del cono alrededor de `direccion`, con apertura máxima de 90 grados por `dispersion` y distribución uniforme en área; si `direccion` es nula, elige un punto aleatorio de la esfera unitaria. |
| `std::uint32_t registrarPerfil(const std::shared_ptr<const PerfilParticula> & perfil)` | Devuelve la entrada del perfil en la tabla y le suma un uso: la del último perfil registrado, la de una entrada en uso con ese perfil o una libre o nueva. Devuelve `kSinIndice` sin perfil. |
| `std::uint32_t registrarRuta(const std::string & ruta)` | Igual que `registrarPerfil` para una ruta de textura propia; devuelve `kSinIndice` con una ruta vacía. |
| `void soltar(const Particula & particula)` | Descuenta el uso del perfil y de la ruta de una partícula que se va; la entrada que queda sin usos suelta el perfil o vacía la ruta y queda libre. |

### `struct SistemaParticulas::EntradaPerfil`

Entrada de la tabla de perfiles: el perfil compartido y la cantidad de partículas vivas que lo usan.

### `struct SistemaParticulas::EntradaRuta`

Entrada de la tabla de rutas de textura propias: la ruta y la cantidad de partículas vivas que la usan.

## [`Particulas/SistemaParticulas.cpp`](../../FunshiEngineGL/src/Particulas/SistemaParticulas.cpp)

### Funciones libres e internas

| Función | Descripción |
|---|---|
| `void productoVectorial(const float a[3],const float b[3],float salida[3])` | Calcula el producto vectorial de `a` y `b` y lo escribe en `salida`. |
| `float norma(const float v[3])` | Devuelve la norma euclídea del vector de tres componentes. |
| `void normalizar(float v[3])` | Normaliza el vector en el lugar; si su norma es casi cero lo deja sin cambios. |
