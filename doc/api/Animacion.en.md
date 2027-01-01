# API Reference — Animacion

[Español](Animacion.md) · **English** · [Português](Animacion.pt.md) · [Русский](Animacion.ru.md) · [Deutsch](Animacion.de.md) · [日本語](Animacion.ja.md)

The engine's animation logic without OpenGL or ImGui dependencies: `Transform` keyframe clips with JSON loading and saving, data and CPU evaluation of skeletons with skinning, and animation state graphs with their runtime state machine. Also includes the 2D geometry used by the visual graph editor to draw nodes and transition arcs and to resolve pointer hit-testing.

Each file of `FunshiEngineGL/src/` is listed with its classes, structs, unions and enums; under each type, a table lists all of its member functions. Functions that do not belong to a type (free, namespace-level or file-internal) are listed at the end of each file.

## [`Animacion/ClipAnimacion.h`](../../FunshiEngineGL/src/Animacion/ClipAnimacion.h)

### `enum EasingAnimacion`

Interpolation curve applied between one keyframe and the next: `Lineal` or `Suave` (smoothstep).

### `struct KeyframeTransform`

Keyframe of a 2D or 3D `Transform` with its time in seconds and optional position, rotation (`[ánguloEnGrados, ejeX, ejeY, ejeZ]`, same convention as `Transform::setRotatef`) and scale channels, plus the easing toward the next keyframe. Each channel has its own `tiene*` flag, so a clip can animate only some of them.

### `struct PoseAnimacion`

Pose resulting from evaluating a `ClipAnimacion` at a given instant: position, rotation and scale, each with a flag indicating whether the clip defined that channel.

### `struct ClipAnimacion`

Declarative `Transform` animation clip made up of a name, a loop flag and a list of `KeyframeTransform`. Evaluates per-channel interpolated poses without depending on OpenGL or ImGui; it is used by `AnimadorTransform`, the editor and the windowless tests.

| Function | Description |
|---|---|
| `float duracion() const` | Returns the clip's duration, which is the largest time among its keyframes, or 0 if it has no keyframes. |
| `void ordenarKeyframes()` | Sorts the keyframes by ascending time with a stable sort, so that keyframes with the same time keep their relative order. |
| `PoseAnimacion evaluar(float tiempo) const` | Evaluates the pose at instant `tiempo` (seconds) by interpolating each channel only between the keyframes that define it: position and scale linearly and rotation with quaternion slerp, applying the previous keyframe's easing. Outside the range it uses the end keyframe; channels without keyframes are left unmarked in the returned `PoseAnimacion`. If the keyframes are sorted by time (without NaN) and `tiempo` is not NaN, it locates the instant by binary search and takes, per channel, the last keyframe with that channel before the cut and the first one from the cut; otherwise it walks all keyframes. Both paths choose the same pair. |

### Free and internal functions

| Function | Description |
|---|---|
| `bool cargarClipDesdeJson(const std::string & rutaAbsoluta,ClipAnimacion & out,std::string & error)` | Loads a `ClipAnimacion` from a JSON file with `nombre`, `bucle` and the `keyframes` list, validating types, sizes, and that the times are finite and non-negative. Returns `true` and writes `out`, or `false` with the reason in `error` if the file does not open, the JSON is not a valid object, or any field is incorrect. |
| `bool guardarClipAJson(const std::string & rutaAbsoluta,const ClipAnimacion & clip,std::string & error)` | Saves the clip as indented JSON (version, name, loop and keyframes sorted by time with their channels and easing), creating the parent folders if missing. Returns `false` with the reason in `error` if any time is negative or non-finite, or if it cannot create the folder or write the file. |

## [`Animacion/ClipAnimacion.cpp`](../../FunshiEngineGL/src/Animacion/ClipAnimacion.cpp)

### Free and internal functions

| Function | Description |
|---|---|
| `float aplicarEasing(float t,EasingAnimacion easing)` | Applies the easing curve to the normalized factor `t`, which is clipped to [0, 1]: with `EasingAnimacion::Suave` it returns the smoothstep interpolation `t²(3 − 2t)` and with `Lineal` it returns `t` unchanged. |
| `glm::quat rotacionACuaternion(const float r[4])` | Converts a rotation in `[ánguloEnGrados, ejeX, ejeY, ejeZ]` format to a quaternion, normalizing the axis; if the axis has almost zero length it uses the Y axis. |
| `void cuaternionARotacion(const glm::quat & qIn,float out[4])` | Converts a quaternion to the `[ánguloEnGrados, ejeX, ejeY, ejeZ]` format, writing it to `out`: normalizes, forces a non-negative `w` and, if the angle is almost zero, uses the Y axis. |
| `bool leerVectorFloat(const nlohmann::json & arr,int n,float * out)` | Reads exactly `n` numbers from a JSON list into `out`. Returns `false` if the value is not a JSON list of size `n` or if any element is not numeric or not finite. |
| `const char * nombreEasing(EasingAnimacion e)` | Returns the textual name of the easing for serialization: `"suave"` for `EasingAnimacion::Suave` and `"lineal"` in any other case. |
| `bool keyframesOrdenados(const std::vector<KeyframeTransform> & keyframes)` | Returns `true` if the keyframe times do not decrease and none is NaN. |

## [`Animacion/Esqueleto.h`](../../FunshiEngineGL/src/Animacion/Esqueleto.h)

### `struct Hueso`

Bone of a skinned skeleton: its name and the inverse bind-pose matrix (`offsetMatrix` imported by Assimp).

### `struct NodoEsqueleto`

Node of the skeleton hierarchy with its name, local transformation, index of the associated bone and index of the parent. Nodes are stored in preorder, so the parent always has a lower index than its children; `-1` means no bone or no parent.

### `struct ClaveVec3`

Animation key of a `glm::vec3` (position or scale) with its time in ticks.

### `struct ClaveQuat`

Rotation animation key (`glm::quat`) with its time in ticks.

### `struct CanalHueso`

Animation track of a skeleton node within a clip: node name and lists of position, rotation and scale keys.

### `struct ClipEsqueletico`

Imported skeletal animation clip (equivalent to Assimp's `aiAnimation`): name, duration in ticks, ticks per second and one `CanalHueso` per animated node.

| Function | Description |
|---|---|
| `float duracionSegundos() const` | Returns the clip's duration in seconds by dividing the ticks by `ticksPorSegundo`, which is 25 if not positive; returns 0 if the duration in ticks is not positive. |

### `struct DatosEsqueleto`

Complete skeleton associated with a skinned mesh: inverse of the root's global transformation, bone table with its name→index map, node hierarchy in preorder and imported clips. It is the input of `EvaluadorEsqueleto`.

| Function | Description |
|---|---|
| `int buscarClip(const std::string & nombre) const` | Looks up a clip by name and returns its index in `clips`, or -1 if it does not exist. |

## [`Animacion/EvaluadorEsqueleto.h`](../../FunshiEngineGL/src/Animacion/EvaluadorEsqueleto.h)

### `class EvaluadorEsqueleto`

CPU skeletal pose evaluator with static methods. Computes the final skinning matrices of each bone (`inversaRaizGlobal × global del nodo × offsetMatrix`) for a clip or for the blend of two clips, without depending on OpenGL.

| Function | Description |
|---|---|
| `static void evaluarPose(const DatosEsqueleto & esqueleto,int indiceClip,float tiempoSegundos,bool bucle,std::vector<glm::mat4> & outMatrices,std::vector<glm::mat4> * outGlobalesHuesos=nullptr,bool ignorarRootMotion=false,Memoria * memoria=nullptr,CacheEsqueleto * cache=nullptr)` | Evaluates a clip at `tiempoSegundos` by walking the hierarchy in preorder and writes to `outMatrices` one skinning matrix per bone (up to `kMaxHuesos`); if `outGlobalesHuesos` is given, it also stores each bone's global pose. With an invalid clip index it evaluates the rest pose and with `ignorarRootMotion` it keeps the root bone's rest translation. With `memoria`, it reuses its working vectors instead of creating new ones. With `cache`, it takes from it the channel of each node, whether the keys of each channel are sorted and the root node of the bones, and fills in whatever is missing; with sorted keys it finds the segment by binary search. |
| `static void evaluarPoseConBlend(const DatosEsqueleto & esqueleto,int indiceClipA,float tiempoA,bool bucleA,int indiceClipB,float tiempoB,bool bucleB,float factorBlend,std::vector<glm::mat4> & outMatrices,std::vector<glm::mat4> * outGlobalesHuesos=nullptr,bool ignorarRootMotion=false,Memoria * memoria=nullptr,CacheEsqueleto * cache=nullptr)` | Evaluates two clips and blends their local channels by TRS (linear interpolation of position and scale, slerp of rotation) according to `factorBlend` clamped to [0, 1], where 0 is A only and 1 is B only. At the extremes or with a negative index it delegates to `evaluarPose`; nodes without a channel in a clip use their rest transformation. With `memoria`, it reuses its working vectors instead of creating new ones. With `cache`, it takes from it the channel of each node, whether the keys of each channel are sorted and the root node of the bones, and fills in whatever is missing; with sorted keys it finds the segment by binary search. |

### `struct EvaluadorEsqueleto::Memoria`

Optional working memory for evaluations: global transforms of the nodes and the channels of clips A and B sorted by node name (and by position in the clip among equal names). A frequent caller such as `AnimadorEsqueletico` keeps it to reuse the capacity of its vectors; it does not keep results between calls.

### `struct EvaluadorEsqueleto::CacheEsqueleto`

Data derived from a skeleton that does not change between evaluations: per clip, the channel of each node and whether the position, rotation and scale keys of each channel are sorted by time; also the root node of the bones. They are computed the first time an evaluation needs them. Whoever passes it guarantees that it belongs to the evaluated skeleton and that the skeleton has not changed since it was filled.

| Function | Description |
|---|---|
| `void reiniciar()` | Empties the cache to use it with another skeleton: discards the data of all clips and the root node. |

### `struct EvaluadorEsqueleto::CacheEsqueleto::Clip`

Data of a clip in the cache: whether it was already computed, the index of each node's channel in `ClipEsqueletico::canales` (the last one if the clip has several for the same node, -1 if it has none) and, per channel, the sorted-key bits (1 position, 2 rotation, 4 scale).

## [`Animacion/EvaluadorEsqueleto.cpp`](../../FunshiEngineGL/src/Animacion/EvaluadorEsqueleto.cpp)

### `struct (anonymous)::TrsLocal`

Local decomposition into translation, rotation (quaternion) and scale used when sampling and blending skeletal channels.

### `struct (anonymous)::CanalesDeClip`

Lookup of each node's channel for a clip: uses the per-node table and the sorted-key bits of the cache or, without a cache, the channel index sorted by name.

| Function | Description |
|---|---|
| `const CanalHueso * canalDe(std::size_t nodo,const std::string & nombre) const` | Returns the channel of node `nodo` (named `nombre`) from the cache table or, without a cache, by searching the index by name; `nullptr` if it has no channel. |
| `std::uint8_t ordenDe(const CanalHueso & canal) const` | Returns the sorted-key bits of the channel from the cache, or 0 without a cache (linear search). |

### Free and internal functions

| Function | Description |
|---|---|
| `float tiempoEnTicks(const ClipEsqueletico & clip,float tiempoSegundos,bool bucle)` | Converts a time in seconds to clip ticks (25 ticks per second if the clip does not define a positive value). With `bucle` it wraps the result within the duration; without looping it clamps it to [0, duration]. Returns 0 if the clip has no duration. |
| `glm::vec3 muestrearVec3(const std::vector<ClaveVec3> & claves,float ticks,const glm::vec3 & porDefecto,bool ordenadas)` | Samples a list of `ClaveVec3` keys at `ticks` by linearly interpolating between the two keys surrounding it; outside the range it returns the extreme key and, if the list is empty, returns `porDefecto`. With `ordenadas` it finds the segment by binary search (same segment as the linear search). |
| `glm::quat muestrearQuat(const std::vector<ClaveQuat> & claves,float ticks,bool ordenadas)` | Samples a list of rotation keys at `ticks` with slerp between the neighboring keys and returns the normalized quaternion; outside the range it returns the extreme key and, if the list is empty, the identity. With `ordenadas` it finds the segment by binary search. |
| `TrsLocal descomponerMat4(const glm::mat4 & m)` | Decomposes a 4×4 matrix into translation, scale (length of each column) and rotation (normalized quaternion of the unscaled columns). |
| `glm::mat4 componerMat4(const TrsLocal & trs)` | Composes a 4×4 matrix from a `TrsLocal` in the order translation × rotation × scale. |
| `TrsLocal muestrearCanal(const CanalHueso & canal,float ticks,std::uint8_t ordenadas)` | Samples the position, rotation and scale keys of a `CanalHueso` at `ticks` and returns the resulting `TrsLocal`, with position 0 and scale 1 by default. `ordenadas` tells with bits (1 position, 2 rotation, 4 scale) which key lists are sorted by time. |
| `void indexarCanales(const ClipEsqueletico * clip,std::vector<std::pair<const std::string *,const CanalHueso * >> & indice)` | Fills `indice` (reusing its capacity) with the clip's channels sorted by node name and, among equal names, by their position in the clip; leaves it empty if `clip` is `nullptr`. |
| `const CanalHueso * buscarCanal(const std::vector<std::pair<const std::string *,const CanalHueso * >> & indice,const std::string & nombre)` | Uses binary search in `indice` to find the channel of node `nombre`; if the clip has several for that node it returns the last one. Returns `nullptr` if there is none. |
| `int encontrarIndiceNodoRaizHueso(const DatosEsqueleto & esqueleto)` | Returns the index of the first node with a bone that has no ancestor with a bone (the root of the bone hierarchy), or -1 if there is none. |
| `template<class Clave> bool clavesOrdenadas(const std::vector<Clave> & claves)` | Returns `true` if the key times do not decrease and none is NaN. |
| `template<class Clave> std::size_t buscarTramo(const std::vector<Clave> & claves,float ticks,bool ordenadas)` | Returns the first index `i` with `ticks < claves[i + 1].tiempo`, or `claves.size() - 1` if there is none. With `ordenadas` and at least 8 keys it finds it by binary search, with the same result as the linear walk. |
| `CanalesDeClip prepararCanales(const DatosEsqueleto & esqueleto,int indiceClip,const ClipEsqueletico * clip,IndiceCanales & indice,EvaluadorEsqueleto::CacheEsqueleto * cache)` | Prepares the channel lookup of clip `indiceClip` (`clip` is `nullptr` if the index is not valid). With `cache` it computes once per clip the channel of each node and the sorted-key bits, using `indice` as working memory; without a cache it leaves in `indice` the channels sorted by name. |
| `int indiceNodoRaiz(const DatosEsqueleto & esqueleto,EvaluadorEsqueleto::CacheEsqueleto * cache)` | Returns the root node of the bones (`encontrarIndiceNodoRaizHueso`), taken from the cache and stored in it if one is passed. |

## [`Animacion/GeometriaGrafoAnimacion.h`](../../FunshiEngineGL/src/Animacion/GeometriaGrafoAnimacion.h)

### `struct GeometriaGrafoAnimacion::Vec2Anim`

2D `float` vector used by the animation graph editor geometry.

### `struct GeometriaGrafoAnimacion::RectNodoAnim`

Axis-aligned rectangle of an animation graph node, with the node identifier and its minimum and maximum bounds.

| Function | Description |
|---|---|
| `Vec2Anim centro() const` | Returns the center point of the rectangle. |

### `struct GeometriaGrafoAnimacion::GeometriaArcoAnim`

Computed geometry of a graph transition as a quadratic Bézier curve: identifiers of the transition and its states, start, control and end points, midpoint of the curve, midpoint between centers, tangents at the middle and at the end, and whether the control point is manual.

### Free and internal functions

| Function | Description |
|---|---|
| `Vec2Anim anclajeBordeRect(const RectNodoAnim & rect,Vec2Anim objetivo)` | Intersects the ray that goes from the center of the rectangle toward `objetivo` with the rectangle's edge and returns that anchor point. If the rectangle is degenerate it returns the center, and if the target coincides with the center it returns the midpoint of the right edge. |
| `Vec2Anim evaluarCuadratica(Vec2Anim p0,Vec2Anim q,Vec2Anim p2,float t)` | Evaluates the quadratic Bézier curve with points `p0`, `q` and `p2` at parameter `t` and returns the resulting point. |
| `float distanciaPuntoSegmento(Vec2Anim p,Vec2Anim a,Vec2Anim b)` | Returns the minimum Euclidean distance from point `p` to segment `a`–`b`; if the segment is degenerate, the distance to `a`. |
| `int hitPuertoSalida(const std::vector<RectNodoAnim> & nodosPantalla,float mouseX,float mouseY,float zoom)` | Detects which node has its output port (right edge) under the pointer in screen coordinates, using a tolerant radius and side strip that grow with `zoom` and traversing the nodes in reverse z order. Returns the node's identifier or 0 if there is none. |
| `int buscarDestinoTransicion(const std::vector<RectNodoAnim> & nodosPantalla,int desdeId,float mouseX,float mouseY,float zoom,bool permitirAutoTransicion=false)` | Looks for the target node when dropping a transition: first the node whose interior contains the pointer and, if there is none, the closest one within a margin around the node or a radius around the left input port, both scaled by `zoom`. Excludes "Any State" and, unless `permitirAutoTransicion` is `true`, the source node; returns 0 if it finds no target. |
| `std::vector<GeometriaArcoAnim> calcularGeometriasTransiciones(const GrafoAnimacion & grafo,float anchoNodo,float altoNodo,float anchoAny,float altoAny)` | Computes in world coordinates the `GeometriaArcoAnim` of each transition of the graph. Automatically separates bidirectional or parallel transitions with perpendicular offsets, draws self-transitions as a loop over the top edge, and respects the saved manual offset; omits transitions whose states do not exist. |
| `void calcularOffsetDesdePuntoMedio(const RectNodoAnim & rectA,const RectNodoAnim & rectB,Vec2Anim puntoMedioObjetivoMundo,float & outOffsetX,float & outOffsetY)` | Computes into `outOffsetX` and `outOffsetY` the offset of the control point relative to the midpoint between centers so that the curve passes through `puntoMedioObjetivoMundo` at `t = 0.5`. For self-transitions it solves it directly and otherwise it iterates four times, re-anchoring the endpoints to the edge of each node. |
| `int hitTransicionPantalla(const std::vector<GeometriaArcoAnim> & arcosMundo,float origenX,float origenY,float zoom,float mouseX,float mouseY,float umbralPx=10.0f)` | Converts each arc to screen coordinates with `origenX`, `origenY` and `zoom`, approximates it with 20 segments and returns the identifier of the transition closest to the pointer below `umbralPx`, or 0 if none falls within the threshold. |

## [`Animacion/GeometriaGrafoAnimacion.cpp`](../../FunshiEngineGL/src/Animacion/GeometriaGrafoAnimacion.cpp)

### `struct GeometriaGrafoAnimacion::(anonymous)::ClavePar`

Key made up of the pair of source and destination identifiers of a transition, used to group transitions between the same states.

| Function | Description |
|---|---|
| `bool operator ==(const ClavePar & o) const` | Compares two `ClavePar`: returns `true` if both the source and the destination match. |

### `struct GeometriaGrafoAnimacion::(anonymous)::HashClavePar`

Hash functor for `ClavePar` that combines the two identifiers into a `std::size_t`.

| Function | Description |
|---|---|
| `std::size_t operator ()(const ClavePar & k) const` | Computes the key's hash by shifting the source identifier 32 bits and combining it by XOR with the destination one. |

### Free and internal functions

| Function | Description |
|---|---|
| `Vec2Anim normalizar(Vec2Anim v,Vec2Anim respaldo)` | Normalizes the vector `v`; if its length is nearly zero it returns `respaldo`. |
| `float distanciaPuntoRect(float px,float py,const RectNodoAnim & r)` | Returns the Euclidean distance from point (`px`, `py`) to rectangle `r`, which is 0 if the point is inside. |
| `bool obtenerRectMundo(const GrafoAnimacion & grafo,int id,float anchoNodo,float altoNodo,float anchoAny,float altoAny,RectNodoAnim & out)` | Gets into `out` the rectangle in world coordinates of node `id`: for `kIdCualquierEstado` it uses the position of the "Any State" node and its own size, and for a state it uses its position and the node size. Returns `false` if the state does not exist. |

## [`Animacion/GrafoAnimacion.h`](../../FunshiEngineGL/src/Animacion/GrafoAnimacion.h)

### `enum TipoParametroAnimacion`

Type of an animation graph parameter: `Bool`, `Int`, `Float` or `Trigger` (boolean that is consumed when a transition fires).

### `struct ParametroAnimacion`

Parameter declared in a `GrafoAnimacion` with its name, type and initial boolean, integer and float values.

### `enum TipoEstadoAnimacion`

Type of animation played by a graph state: `Sprite2D` (sprite sheet with `Animador2D`), `Transform` (`.anim.json` clip) or `Esqueletico` (clip of a skeleton).

### `struct EstadoAnimacion`

State of a `GrafoAnimacion`: identifier, name, position in the editor, whether it is the initial state, and its type. Stores the sprite sheet configuration (texture, columns, rows, frame range and fps) and the clip configuration (path or name, speed, blend duration and loop).

### `enum OperadorCondicionAnim`

Comparison operator of a transition condition: `EsTrue`, `EsFalse`, `Igual`, `Distinto`, `Mayor`, `MayorIgual`, `Menor`, `MenorIgual` or `Disparado` (for triggers).

### `struct CondicionTransicionAnim`

Transition condition that compares a parameter by name using an operator and an integer or float threshold.

### `struct TransicionAnimacion`

Transition between two graph states (`desdeId` equal to `kIdCualquierEstado` means it starts from "Any State"). Defines whether it waits for the end of the clip, the blend duration, the list of conditions that must all be met, and an optional manual offset of the arc in the editor.

### `struct GrafoAnimacion`

Serializable animation state graph: name, position of the "Any State" node, parameters, states and transitions. Provides lookups by identifier or name and identifier generation; it is evaluated by `MaquinaEstadosAnimacion` and edited by the visual graph editor.

| Function | Description |
|---|---|
| `int siguienteIdEstado() const` | Returns a free state identifier: the largest state identifier plus one. |
| `int siguienteIdTransicion() const` | Returns a free transition identifier: the largest transition identifier plus one. |
| `const EstadoAnimacion * buscarEstado(int id) const` | Looks up a state by identifier and returns a constant pointer to it, or `nullptr` if it does not exist. |
| `EstadoAnimacion * buscarEstado(int id)` | Looks up a state by identifier and returns a modifiable pointer to it, or `nullptr` if it does not exist. |
| `const EstadoAnimacion * buscarEstadoPorNombre(const std::string & nombre) const` | Looks up the first state with the given name and returns a pointer to it, or `nullptr` if it does not exist. |
| `const EstadoAnimacion * estadoInicial() const` | Returns the first state marked as initial; if none is, the first state, or `nullptr` if the graph has no states. |
| `const ParametroAnimacion * buscarParametro(const std::string & nombre) const` | Looks up a parameter by name and returns a constant pointer to it, or `nullptr` if it does not exist. |
| `ParametroAnimacion * buscarParametro(const std::string & nombre)` | Looks up a parameter by name and returns a modifiable pointer to it, or `nullptr` if it does not exist. |
| `static GrafoAnimacion crearPorDefecto(const std::string & nombre="Controlador")` | Creates a graph with the given name (`"Controlador"` if empty) and a single initial `Sprite2D` state named "Idle" with identifier 1. |

### `class MaquinaEstadosAnimacion`

Runtime evaluator of a `GrafoAnimacion` that does not own the graph, it only references it. Keeps the live values of the boolean, integer, float and trigger parameters and the active state, and evaluates the transitions every frame. The transition conditions are resolved to value and parameter indices, and the transitions are grouped by source state, the first time they are evaluated.

| Function | Description |
|---|---|
| `void reiniciarConGrafo(const GrafoAnimacion * grafo)` | Associates the machine with the given graph and resets its state: loads the initial values of each parameter according to its type, sets the triggers to `false` and activates the graph's initial state (0 if there is no graph or it has no states). Invalidates the resolved indices. |
| `void actualizarReferenciaGrafo(const GrafoAnimacion * grafo)` | Changes the referenced graph without resetting the parameters; if the active state does not exist in the new graph it moves to the initial state, and with `nullptr` it leaves the active state at 0. Invalidates the resolved indices. |
| `void setBool(const std::string & nombre,bool valor)` | Assigns the value of boolean parameter `nombre`. |
| `void setInt(const std::string & nombre,int valor)` | Assigns the value of integer parameter `nombre`. |
| `void setFloat(const std::string & nombre,float valor)` | Assigns the value of float parameter `nombre`; ignores non-finite values. |
| `void dispararTrigger(const std::string & nombre)` | Activates trigger `nombre`, which stays active until a transition consumes it or `limpiarTriggers` is called. |
| `void limpiarTriggers()` | Sets all triggers to `false`. |
| `bool getBool(const std::string & nombre,bool defecto=false) const` | Returns the live value of the boolean parameter `nombre`, or `defecto` if it is not registered. |
| `int getInt(const std::string & nombre,int defecto=0) const` | Returns the live value of the integer parameter `nombre`, or `defecto` if it is not registered. |
| `float getFloat(const std::string & nombre,float defecto=0.0f) const` | Returns the live value of the float parameter `nombre`, or `defecto` if it is not registered. |
| `int estadoActualId() const` | Returns the identifier of the active state (0 if there is none). |
| `const EstadoAnimacion * estadoActual() const` | Returns the active state of the referenced graph, or `nullptr` if there is no graph or active state. |
| `std::string nombreEstadoActual() const` | Returns the name of the active state, or an empty string if there is none. |
| `bool forzarEstadoPorId(int id)` | Directly activates the state with identifier `id` without evaluating transitions. Returns `false` if there is no graph or the state does not exist. |
| `bool forzarEstadoPorNombre(const std::string & nombre)` | Directly activates the first state with the given name. Returns `false` if there is no graph or the state does not exist. |
| `bool evaluarTransiciones(bool clipFinalizado,float * blendOut=nullptr)` | Evaluates first the transitions leaving the active state and then those of "Any State", and applies the first one whose conditions are all met (respecting `esperarFinClip` with `clipFinalizado`; a transition without conditions only fires when the clip ends). When applying it, consumes its triggers, changes the state, writes the blend duration to `blendOut` if it is not null and returns `true`. Beforehand it resolves the indices if they are not valid or if the number of parameters or transitions changed, and walks the transitions grouped by source state in graph order. |
| `void invalidarIndices()` | Makes the next evaluation resolve the parameter and transition indices again. It is called when the referenced graph was modified in place. |
| `bool cumpleCondicion(const CondicionTransicionAnim & cond,const CondicionResuelta & resuelta) const` | Evaluates an already resolved condition against the live parameter values, using the declared parameter's initial value if there is no live value. Compares according to the parameter's type (integer, boolean or float with a 1e-4 tolerance for equality) and returns `true` if it holds. |
| `void consumirTriggersDe(std::size_t transicion)` | Sets to `false` the triggers used by the `Disparado` conditions of the transition with that index. |
| `int indiceValores(const std::string & nombre)` | Returns the index of the live values of the name, creating them (all absent) if they do not exist yet. |
| `const ValoresParametro * buscarValores(const std::string & nombre) const` | Returns the live values of the name, or `nullptr` if they do not exist. |
| `int indiceParametro(const std::string & nombre) const` | Returns the index of the first declared parameter with that name, or -1. |
| `CondicionResuelta resolverCondicion(const CondicionTransicionAnim & cond) const` | Resolves a condition by name without creating values; it is used with a transition whose number of conditions changed since the indices were resolved. |
| `void asegurarIndices()` | Resolves the conditions of all transitions and groups them by source state if the indices are not valid or if the graph's number of parameters or transitions changed. |
| `bool condicionesResueltas(std::size_t transicion) const` | Returns `true` if the resolved conditions of the transition still match the number of conditions it has now. |

### `struct MaquinaEstadosAnimacion::ValoresParametro`

Live values of a parameter name: one per type (boolean, integer, float and trigger), each present or absent; absent means that reads use the default value.

### `struct MaquinaEstadosAnimacion::CondicionResuelta`

Resolved condition: index of the live values of its parameter and of the first declared parameter with that name (-1 if there is none).

### Free and internal functions

| Function | Description |
|---|---|
| `bool cargarGrafoAnimacionDesdeJson(const std::string & rutaAbsoluta,GrafoAnimacion & out,std::string & error)` | Loads a `GrafoAnimacion` from JSON, applying default values and minimum limits to the fields (columns and rows at least 1, fps at least 0.1, non-negative speeds and blends). Discards unnamed parameters, conditions without a parameter and transitions without a target; returns `false` with the reason in `error` if the file does not open or is not a JSON object. |
| `bool guardarGrafoAnimacionAJson(const std::string & rutaAbsoluta,const GrafoAnimacion & grafo,std::string & error)` | Serializes the graph to indented JSON (version, name, position of "Any State", parameters, states and transitions with their conditions) and writes it to `rutaAbsoluta`, creating the parent folders. Returns `false` with the reason in `error` if it cannot create the folder or write the file. |

## [`Animacion/GrafoAnimacion.cpp`](../../FunshiEngineGL/src/Animacion/GrafoAnimacion.cpp)

### Free and internal functions

| Function | Description |
|---|---|
| `const char * tipoParamATexto(TipoParametroAnimacion t)` | Returns the textual name of a `TipoParametroAnimacion` (`"bool"`, `"int"`, `"float"` or `"trigger"`) for serialization. |
| `TipoParametroAnimacion tipoParamDesdeTexto(const std::string & s)` | Converts a text into `TipoParametroAnimacion`; any unrecognized value returns `Bool`. |
| `const char * tipoEstadoATexto(TipoEstadoAnimacion t)` | Returns the textual name of a `TipoEstadoAnimacion` (`"sprite2d"`, `"transform"` or `"esqueletico"`) for serialization. |
| `TipoEstadoAnimacion tipoEstadoDesdeTexto(const std::string & s)` | Converts a text into `TipoEstadoAnimacion`; any unrecognized value returns `Sprite2D`. |
| `const char * operadorATexto(OperadorCondicionAnim op)` | Returns the text of an `OperadorCondicionAnim` for serialization (`"es_true"`, `"es_false"`, `"=="`, `"!="`, `">"`, `">="`, `"<"`, `"<="` or `"disparado"`). |
| `OperadorCondicionAnim operadorDesdeTexto(const std::string & s)` | Converts a text into `OperadorCondicionAnim`; any unrecognized value returns `EsTrue`. |
