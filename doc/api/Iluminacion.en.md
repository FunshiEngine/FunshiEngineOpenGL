# API Reference — Iluminacion

[Español](Iluminacion.md) · **English** · [Português](Iluminacion.pt.md) · [Русский](Iluminacion.ru.md) · [Deutsch](Iluminacion.de.md) · [日本語](Iluminacion.ja.md)

CPU lighting computation. `LightSystem` extracts the light data of the scene, `SeleccionLuces` chooses those that affect each draw and `MatrizLuz` builds the view and projection matrices of the directional, spot and cube shadow maps.

Each file of `FunshiEngineGL/src/` is listed with its classes, structs, unions and enums; under each type, a table lists all of its member functions. Functions that do not belong to a type (free, namespace-level or file-internal) are listed at the end of each file.

## [`Iluminacion/LightSystem.h`](../../FunshiEngineGL/src/Iluminacion/LightSystem.h)

### `struct LightData`

CPU description of a scene light ready to be uploaded as shader uniforms: type (0 directional, 1 point, 2 spot), world position (direction for directional lights), direction, ambient, diffuse and specular colors, constant, linear and quadratic attenuation coefficients, and spot cutoff angle in degrees.

### `class LightSystem`

CPU lighting subsystem, without OpenGL state: traverses the scene objects, takes their active `Light` components and exports one `LightData` per light for the renderer. Stores the global ambient light and defines `kMaxLights` (16), the maximum number of lights per draw.

| Function | Description |
|---|---|
| `LightSystem()` | Default constructor: dim gray global ambient (0.15, 0.15, 0.15, 1). |
| `~LightSystem() = default` | Default destructor. |
| `void setGlobalAmbient(float r,float g,float b)` | Sets the global ambient light color with alpha 1. |
| `const float * getGlobalAmbient() const` | Returns a pointer to the four RGBA components of the global ambient light. |
| `void collectLights(ListaDE<GameObject * > * objects,std::vector<LightData> & luces,std::vector<GameObject * > * duenos=nullptr) const` | Clears `luces` and fills it, in list order, with the data of each object active in the hierarchy that has a `Light`, with no limit on count. If it receives `duenos`, fills it in parallel with the object of each light. |
| `void collectLights(SceneRegistry & registro,std::vector<LightData> & luces,std::vector<GameObject * > * duenos=nullptr) const` | Same as the list version, over the objects of the registry's scene: it traverses its `Light` view (only the objects with a light, in the order of the linear view) instead of all objects. |

## [`Iluminacion/LightSystem.cpp`](../../FunshiEngineGL/src/Iluminacion/LightSystem.cpp)

### Free and internal functions

| Function | Description |
|---|---|
| `void rotarAdelante(float anguloGrados,const float * eje,float out[3])` | Rotates the forward vector (0, 0, -1) by the angle in degrees around the given axis (Rodrigues' formula) and writes the result into `out`; if the angle is 0 or the axis is almost zero it leaves (0, 0, -1). |
| `void extraerDatosLuz(Light * light,Transform * transform,LightData & out)` | Fills a `LightData` with the type, the ambient, diffuse and specular colors, the attenuation and the cutoff angle of the `Light` component, the position of the global transform and, except for point lights, the rotated forward direction; in directional lights the position stores the direction. |
| `void recogerLuces(ListaDE<GameObject * > * objetos,SceneRegistry * registro,std::vector<LightData> & luces,std::vector<GameObject * > * duenos)` | Clears `luces` (and `duenos`) and collects the lights of the active objects with `Light` in the order of `objetos`, through the light view if `registro` owns it; shared by both `collectLights` overloads. |

## [`Iluminacion/MatrizLuz.h`](../../FunshiEngineGL/src/Iluminacion/MatrizLuz.h)

### `struct FocoLuz`

Parameters of the orthographic frustum from which a light projects the shadow map: position, unit direction, half-side (`radio`), and near and far planes.

### Free and internal functions

| Function | Description |
|---|---|
| `glm::mat4 vistaLuz(const glm::vec3 & posicion,const glm::vec3 & direccion)` | Returns the view matrix looking from `posicion` in the normalized `direccion` (downward if it is null), with an up vector that avoids degeneracy for vertical directions. |
| `glm::mat4 proyeccionLuz(float radio,float cerca,float lejos)` | Returns the orthographic projection of a box of side `2*radio` between the near and far planes, forcing a minimum radius of 0.001 and a far plane in front of the near one. |
| `glm::mat4 matrizLuz(const FocoLuz & foco)` | Returns the spotlight's full matrix: orthographic projection times the light's view. |
| `FocoLuz focoPosicional(const glm::vec3 & posicion,const glm::vec3 & direccion,float radio,float alcance)` | Returns a `FocoLuz` located at the light's position with the given direction and radius, near plane 0.05 and far plane equal to `alcance`. |
| `FocoLuz focoDireccional(const glm::vec3 & centro,const glm::vec3 & direccion,float radio,float alcance)` | Returns a `FocoLuz` for a directional light: normalizes the direction, places the position `alcance` units behind the center and uses planes from 0.05 to `2*alcance`. |
| `glm::mat4 matrizDireccionalEstable(const glm::vec3 & centro,const glm::vec3 & direccion,float radio,float alcance,int resolucion)` | Returns the matrix of a directional light whose center is rounded, in light space, to the texel grid of the `resolucion` map, so that the shadow only moves by whole texels; with a non-positive resolution it does not round. |
| `glm::mat4 matrizDireccionalEnvolvente(const glm::vec3 & centro,const glm::vec3 & direccion,float radio,int resolucion,float profMin,float profMax)` | Returns the matrix of a directional light that covers a box of side `2*radio` around the center aligned to the texel grid and a depth from `profMin` to `profMax` along the direction, with a margin; if the range is not valid it uses ±`radio`. |
| `bool cajaFueraDelVolumen(const glm::mat4 & matriz,const glm::vec3 & minimo,const glm::vec3 & maximo)` | Returns `true` if the eight corners of the world box lie, in the matrix's clip coordinates, on the outer side of the same plane of the volume. It may consider inside a box that does not touch the volume, but never the other way around. |
| `glm::vec3 centroSombraDireccional(const glm::vec3 & posicionCamara,const glm::vec3 & frenteCamara,float alturaPlano,float radio)` | Returns the center of the directional shadow: the point where the camera's view direction intersects the horizontal plane at `alturaPlano` if it looks downward and is no more than 20 radii away, or the point half a radius in front of the camera otherwise. |
| `float campoSpotGrados(float anguloCorteGrados)` | Returns the field of view in degrees of a spot light's perspective: twice the cutoff angle plus 4 degrees, clamped between 2 and 170. |
| `glm::mat4 matrizLuzSpot(const glm::vec3 & posicion,const glm::vec3 & direccion,float anguloCorteGrados,float alcance)` | Returns the matrix of a spot light: square perspective with the field of `campoSpotGrados` and planes from `planoCercanoLuz(alcance)` to `alcance`, times the light's view. |
| `float planoCercanoLuz(float alcance)` | Returns the near plane of the lights' perspective projections: 0.2 % of the range, with a minimum of 0.05. |
| `void matricesCaraCubo(const glm::vec3 & posicion,float alcance,glm::mat4 salida[kCarasCuboLuz])` | Writes into `salida` the six matrices (90-degree perspective per view) of a point light, one per cubemap face in the order and with the up vectors of the OpenGL convention (+X, -X, +Y, -Y, +Z, -Z). |

## [`Iluminacion/MatrizLuz.cpp`](../../FunshiEngineGL/src/Iluminacion/MatrizLuz.cpp)

### Free and internal functions

| Function | Description |
|---|---|
| `glm::vec3 auxiliarVista(const glm::vec3 & direccion)` | Returns the auxiliary up vector for the light's view: (0, 0, 1) if the direction is almost vertical and (0, 1, 0) otherwise. |
| `glm::vec3 direccionUnitaria(const glm::vec3 & direccion)` | Returns the normalized direction, or (0, -1, 0) if its length is almost zero. |

## [`Iluminacion/SeleccionLuces.h`](../../FunshiEngineGL/src/Iluminacion/SeleccionLuces.h)

### Free and internal functions

| Function | Description |
|---|---|
| `float intensidadA(const LightData & luz,float distancia)` | Returns the intensity (the largest diffuse or specular component) that the light contributes at the given distance, divided by the constant, linear and quadratic attenuation; for directional lights it does not depend on distance. |
| `int seleccionar(const LightData * luces,int cantidad,const float centro[3],float radio,int salida[LightSystem::kMaxLights])` | Chooses up to `LightSystem::kMaxLights` lights for a draw with a sphere (center, radius): first the directional lights with sufficient intensity and then the point and spot lights that contribute at least `kUmbralLuz` at the sphere's edge (and touch it with their cone), the most intense first. Writes the sorted indices into `salida` and returns the count. |

## [`Iluminacion/SeleccionLuces.cpp`](../../FunshiEngineGL/src/Iluminacion/SeleccionLuces.cpp)

### `struct SeleccionLuces::seleccionar::Candidata`

Point or spot light candidate for a draw: its intensity at the closest point of the sphere and its index in the light array.

### Free and internal functions

| Function | Description |
|---|---|
| `float maximo3(const float v[3])` | Returns the largest of the vector's three components. |
| `bool fueraDelCono(const LightData & luz,const float centro[3],float radio)` | Returns `true` if the sphere (center, radius) lies entirely outside the spot's cone, that is, if the angle between the axis and the center exceeds the aperture plus the angle subtended by the sphere; with an aperture of 90 degrees or more, or if the light is inside the sphere, returns `false`. |
