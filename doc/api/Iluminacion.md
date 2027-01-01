# Referencia de API — Iluminacion

**Español** · [English](Iluminacion.en.md) · [Português](Iluminacion.pt.md) · [Русский](Iluminacion.ru.md) · [Deutsch](Iluminacion.de.md) · [日本語](Iluminacion.ja.md)

Cálculo de iluminación en CPU. `LightSystem` extrae los datos de las luces de la escena, `SeleccionLuces` elige las que afectan a cada dibujo y `MatrizLuz` construye las matrices de vista y proyección de los mapas de sombras direccionales, spot y de cubo.

Cada archivo de `FunshiEngineGL/src/` aparece con sus clases, structs, uniones y enums; debajo de cada tipo, una tabla con todas sus funciones miembro. Las funciones que no pertenecen a un tipo (libres, de un namespace o internas del archivo) se listan al final de cada archivo.

## [`Iluminacion/LightSystem.h`](../../FunshiEngineGL/src/Iluminacion/LightSystem.h)

### `struct LightData`

Descripción en CPU de una luz de la escena lista para subirse como uniforms del shader: tipo (0 direccional, 1 puntual, 2 spot), posición en el mundo (dirección en las direccionales), dirección, colores ambiente, difuso y especular, coeficientes de atenuación constante, lineal y cuadrático, y ángulo de corte del spot en grados.

### `class LightSystem`

Subsistema de iluminación en CPU, sin estado de OpenGL: recorre los objetos de la escena, toma sus componentes `Light` activos y exporta un `LightData` por luz para el renderer. Guarda la luz ambiente global y define `kMaxLights` (16), el máximo de luces por dibujo.

| Función | Descripción |
|---|---|
| `LightSystem()` | Constructor por defecto: ambiente global gris tenue (0.15, 0.15, 0.15, 1). |
| `~LightSystem() = default` | Destructor por defecto. |
| `void setGlobalAmbient(float r,float g,float b)` | Fija el color de la luz ambiente global con alfa 1. |
| `const float * getGlobalAmbient() const` | Devuelve un puntero a los cuatro componentes RGBA de la luz ambiente global. |
| `void collectLights(ListaDE<GameObject * > * objects,std::vector<LightData> & luces,std::vector<GameObject * > * duenos=nullptr) const` | Vacía `luces` y la llena, en el orden de la lista, con los datos de cada objeto activo en la jerarquía que tenga `Light`, sin límite de cantidad. Si recibe `duenos`, lo llena en paralelo con el objeto de cada luz. |
| `void collectLights(SceneRegistry & registro,std::vector<LightData> & luces,std::vector<GameObject * > * duenos=nullptr) const` | Igual que la versión con lista, sobre los objetos de la escena del registro: recorre su vista de `Light` (solo los objetos con luz, en el orden de la vista lineal) en lugar de todos los objetos. |

## [`Iluminacion/LightSystem.cpp`](../../FunshiEngineGL/src/Iluminacion/LightSystem.cpp)

### Funciones libres e internas

| Función | Descripción |
|---|---|
| `void rotarAdelante(float anguloGrados,const float * eje,float out[3])` | Rota el vector adelante (0, 0, -1) por el ángulo en grados alrededor del eje dado (fórmula de Rodrigues) y escribe el resultado en `out`; si el ángulo es 0 o el eje es casi nulo deja (0, 0, -1). |
| `void extraerDatosLuz(Light * light,Transform * transform,LightData & out)` | Llena un `LightData` con el tipo, los colores ambiente, difuso y especular, la atenuación y el ángulo de corte del componente `Light`, la posición del transform global y, salvo en luces puntuales, la dirección adelante rotada; en las direccionales la posición guarda la dirección. |
| `void recogerLuces(ListaDE<GameObject * > * objetos,SceneRegistry * registro,std::vector<LightData> & luces,std::vector<GameObject * > * duenos)` | Vacía `luces` (y `duenos`) y recoge las luces de los objetos activos con `Light` en el orden de `objetos`, por la vista de luces si `registro` es su dueño; la comparten las dos sobrecargas de `collectLights`. |

## [`Iluminacion/MatrizLuz.h`](../../FunshiEngineGL/src/Iluminacion/MatrizLuz.h)

### `struct FocoLuz`

Parámetros del frustum ortográfico desde el que una luz proyecta el mapa de sombras: posición, dirección unitaria, semilado (`radio`) y planos cercano y lejano.

### Funciones libres e internas

| Función | Descripción |
|---|---|
| `glm::mat4 vistaLuz(const glm::vec3 & posicion,const glm::vec3 & direccion)` | Devuelve la matriz de vista que mira desde `posicion` en la `direccion` normalizada (hacia abajo si es nula), con un vector arriba que evita la degeneración en direcciones verticales. |
| `glm::mat4 proyeccionLuz(float radio,float cerca,float lejos)` | Devuelve la proyección ortográfica de una caja de lado `2*radio` entre los planos cercano y lejano, forzando un radio mínimo de 0.001 y un plano lejano por delante del cercano. |
| `glm::mat4 matrizLuz(const FocoLuz & foco)` | Devuelve la matriz completa del foco: proyección ortográfica por vista de la luz. |
| `FocoLuz focoPosicional(const glm::vec3 & posicion,const glm::vec3 & direccion,float radio,float alcance)` | Devuelve un `FocoLuz` situado en la posición de la luz con la dirección y el radio dados, plano cercano 0.05 y plano lejano igual a `alcance`. |
| `FocoLuz focoDireccional(const glm::vec3 & centro,const glm::vec3 & direccion,float radio,float alcance)` | Devuelve un `FocoLuz` para una luz direccional: normaliza la dirección, coloca la posición `alcance` unidades detrás del centro y usa planos de 0.05 a `2*alcance`. |
| `glm::mat4 matrizDireccionalEstable(const glm::vec3 & centro,const glm::vec3 & direccion,float radio,float alcance,int resolucion)` | Devuelve la matriz de una luz direccional cuyo centro se redondea, en el espacio de la luz, a la grilla de texeles del mapa de `resolucion`, para que la sombra solo se desplace de a texeles enteros; con resolución no positiva no redondea. |
| `glm::mat4 matrizDireccionalEnvolvente(const glm::vec3 & centro,const glm::vec3 & direccion,float radio,int resolucion,float profMin,float profMax)` | Devuelve la matriz de una luz direccional que abarca una caja de lado `2*radio` alrededor del centro alineado a la grilla de texeles y una profundidad de `profMin` a `profMax` a lo largo de la dirección, con un margen; si el rango no es válido usa ±`radio`. |
| `bool cajaFueraDelVolumen(const glm::mat4 & matriz,const glm::vec3 & minimo,const glm::vec3 & maximo)` | Devuelve `true` si las ocho esquinas de la caja del mundo quedan, en coordenadas de recorte de la matriz, del lado exterior de un mismo plano del volumen. Puede considerar dentro una caja que no toca el volumen, pero nunca al revés. |
| `glm::vec3 centroSombraDireccional(const glm::vec3 & posicionCamara,const glm::vec3 & frenteCamara,float alturaPlano,float radio)` | Devuelve el centro de la sombra direccional: el punto donde la mirada de la cámara corta el plano horizontal a `alturaPlano` si mira hacia abajo y está a no más de 20 radios, o el punto a medio radio delante de la cámara en otro caso. |
| `float campoSpotGrados(float anguloCorteGrados)` | Devuelve el campo de visión en grados de la perspectiva de un spot: el doble del ángulo de corte más 4 grados, acotado entre 2 y 170. |
| `glm::mat4 matrizLuzSpot(const glm::vec3 & posicion,const glm::vec3 & direccion,float anguloCorteGrados,float alcance)` | Devuelve la matriz de una luz spot: perspectiva cuadrada con el campo de `campoSpotGrados` y planos de `planoCercanoLuz(alcance)` a `alcance`, por la vista de la luz. |
| `float planoCercanoLuz(float alcance)` | Devuelve el plano cercano de las proyecciones en perspectiva de las luces: el 0.2 % del alcance, con un mínimo de 0.05. |
| `void matricesCaraCubo(const glm::vec3 & posicion,float alcance,glm::mat4 salida[kCarasCuboLuz])` | Escribe en `salida` las seis matrices (perspectiva de 90 grados por vista) de una luz puntual, una por cara del cubemap en el orden y con los vectores arriba de la convención de OpenGL (+X, -X, +Y, -Y, +Z, -Z). |

## [`Iluminacion/MatrizLuz.cpp`](../../FunshiEngineGL/src/Iluminacion/MatrizLuz.cpp)

### Funciones libres e internas

| Función | Descripción |
|---|---|
| `glm::vec3 auxiliarVista(const glm::vec3 & direccion)` | Devuelve el vector arriba auxiliar para la vista de la luz: (0, 0, 1) si la dirección es casi vertical y (0, 1, 0) en otro caso. |
| `glm::vec3 direccionUnitaria(const glm::vec3 & direccion)` | Devuelve la dirección normalizada, o (0, -1, 0) si su longitud es casi cero. |

## [`Iluminacion/SeleccionLuces.h`](../../FunshiEngineGL/src/Iluminacion/SeleccionLuces.h)

### Funciones libres e internas

| Función | Descripción |
|---|---|
| `float intensidadA(const LightData & luz,float distancia)` | Devuelve la intensidad (el mayor componente difuso o especular) que aporta la luz a la distancia dada, dividida por la atenuación constante, lineal y cuadrática; en las direccionales no depende de la distancia. |
| `int seleccionar(const LightData * luces,int cantidad,const float centro[3],float radio,int salida[LightSystem::kMaxLights])` | Elige hasta `LightSystem::kMaxLights` luces para un dibujo con esfera (centro, radio): primero las direccionales con intensidad suficiente y luego las puntuales y spot que aportan al menos `kUmbralLuz` en el borde de la esfera (y la tocan con su cono), las más intensas primero. Escribe los índices ordenados en `salida` y devuelve la cantidad. |

## [`Iluminacion/SeleccionLuces.cpp`](../../FunshiEngineGL/src/Iluminacion/SeleccionLuces.cpp)

### `struct SeleccionLuces::seleccionar::Candidata`

Luz puntual o spot candidata para un dibujo: su intensidad en el punto más cercano de la esfera y su índice en el array de luces.

### Funciones libres e internas

| Función | Descripción |
|---|---|
| `float maximo3(const float v[3])` | Devuelve el mayor de los tres componentes del vector. |
| `bool fueraDelCono(const LightData & luz,const float centro[3],float radio)` | Devuelve `true` si la esfera (centro, radio) queda entera fuera del cono del spot, es decir, si el ángulo entre el eje y el centro supera la apertura más el ángulo que ocupa la esfera; con apertura de 90 grados o más, o si la luz está dentro de la esfera, devuelve `false`. |
