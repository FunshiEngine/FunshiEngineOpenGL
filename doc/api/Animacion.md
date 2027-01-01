# Referencia de API — Animacion

**Español** · [English](Animacion.en.md) · [Português](Animacion.pt.md) · [Русский](Animacion.ru.md) · [Deutsch](Animacion.de.md) · [日本語](Animacion.ja.md)

Lógica de animación del motor sin dependencias de OpenGL ni ImGui: clips de keyframes de `Transform` con carga y guardado en JSON, datos y evaluación en CPU de esqueletos con skinning, y grafos de estados de animación con su máquina de estados de ejecución. Incluye además la geometría 2D que usa el editor visual del grafo para dibujar nodos, arcos de transición y resolver el hit-testing del puntero.

Cada archivo de `FunshiEngineGL/src/` aparece con sus clases, structs, uniones y enums; debajo de cada tipo, una tabla con todas sus funciones miembro. Las funciones que no pertenecen a un tipo (libres, de un namespace o internas del archivo) se listan al final de cada archivo.

## [`Animacion/ClipAnimacion.h`](../../FunshiEngineGL/src/Animacion/ClipAnimacion.h)

### `enum EasingAnimacion`

Curva de interpolación aplicada entre un keyframe y el siguiente: `Lineal` o `Suave` (smoothstep).

### `struct KeyframeTransform`

Fotograma clave de un `Transform` 2D o 3D con su tiempo en segundos y canales opcionales de posición, rotación (`[ánguloEnGrados, ejeX, ejeY, ejeZ]`, misma convención que `Transform::setRotatef`) y escala, más el easing hacia el siguiente keyframe. Cada canal tiene su bandera `tiene*`, de modo que un clip puede animar solo algunos.

### `struct PoseAnimacion`

Pose resultante de evaluar un `ClipAnimacion` en un instante: posición, rotación y escala, cada una con una bandera que indica si el clip definió ese canal.

### `struct ClipAnimacion`

Clip declarativo de animación de `Transform` formado por un nombre, una bandera de bucle y una lista de `KeyframeTransform`. Evalúa poses interpoladas por canal sin depender de OpenGL ni ImGui; lo usan `AnimadorTransform`, el editor y las pruebas sin ventana.

| Función | Descripción |
|---|---|
| `float duracion() const` | Devuelve la duración del clip, que es el mayor tiempo entre sus keyframes, o 0 si no tiene keyframes. |
| `void ordenarKeyframes()` | Ordena los keyframes por tiempo ascendente con un ordenamiento estable, de modo que los keyframes con el mismo tiempo conservan su orden relativo. |
| `PoseAnimacion evaluar(float tiempo) const` | Evalúa la pose en el instante `tiempo` (segundos) interpolando cada canal solo entre los keyframes que lo definen: posición y escala de forma lineal y rotación con slerp de cuaterniones, aplicando el easing del keyframe anterior. Fuera del rango usa el keyframe extremo; los canales sin keyframes quedan sin marcar en la `PoseAnimacion` devuelta. Si los keyframes están ordenados por tiempo (sin NaN) y `tiempo` no es NaN, ubica el instante por búsqueda binaria y toma por canal el último keyframe con ese canal antes del corte y el primero desde el corte; si no, recorre todos los keyframes. Ambos caminos eligen el mismo par. |

### Funciones libres e internas

| Función | Descripción |
|---|---|
| `bool cargarClipDesdeJson(const std::string & rutaAbsoluta,ClipAnimacion & out,std::string & error)` | Carga un `ClipAnimacion` desde un archivo JSON con `nombre`, `bucle` y la lista `keyframes`, validando tipos, tamaños y que los tiempos sean finitos y no negativos. Devuelve `true` y escribe `out`, o `false` con el motivo en `error` si el archivo no abre, el JSON no es un objeto válido o algún campo es incorrecto. |
| `bool guardarClipAJson(const std::string & rutaAbsoluta,const ClipAnimacion & clip,std::string & error)` | Guarda el clip en JSON con indentación (versión, nombre, bucle y keyframes ordenados por tiempo con sus canales y easing), creando las carpetas padre si faltan. Devuelve `false` con el motivo en `error` si algún tiempo es negativo o no finito, o si no puede crear la carpeta o escribir el archivo. |

## [`Animacion/ClipAnimacion.cpp`](../../FunshiEngineGL/src/Animacion/ClipAnimacion.cpp)

### Funciones libres e internas

| Función | Descripción |
|---|---|
| `float aplicarEasing(float t,EasingAnimacion easing)` | Aplica la curva de easing al factor normalizado `t`, que se recorta a [0, 1]: con `EasingAnimacion::Suave` devuelve la interpolación smoothstep `t²(3 − 2t)` y con `Lineal` devuelve `t` sin cambios. |
| `glm::quat rotacionACuaternion(const float r[4])` | Convierte una rotación en formato `[ánguloEnGrados, ejeX, ejeY, ejeZ]` a cuaternión normalizando el eje; si el eje tiene longitud casi nula usa el eje Y. |
| `void cuaternionARotacion(const glm::quat & qIn,float out[4])` | Convierte un cuaternión al formato `[ánguloEnGrados, ejeX, ejeY, ejeZ]` escribiéndolo en `out`: normaliza, fuerza `w` no negativo y, si el ángulo es casi nulo, usa el eje Y. |
| `bool leerVectorFloat(const nlohmann::json & arr,int n,float * out)` | Lee en `out` exactamente `n` números de una lista JSON. Devuelve `false` si el valor no es una lista JSON de tamaño `n` o si algún elemento no es numérico o no es finito. |
| `const char * nombreEasing(EasingAnimacion e)` | Devuelve el nombre textual del easing para serializar: `"suave"` para `EasingAnimacion::Suave` y `"lineal"` en cualquier otro caso. |
| `bool keyframesOrdenados(const std::vector<KeyframeTransform> & keyframes)` | Devuelve `true` si los tiempos de los keyframes no decrecen y ninguno es NaN. |

## [`Animacion/Esqueleto.h`](../../FunshiEngineGL/src/Animacion/Esqueleto.h)

### `struct Hueso`

Hueso de un esqueleto con skinning: su nombre y la matriz inversa de la pose de enlace (`offsetMatrix` importada por Assimp).

### `struct NodoEsqueleto`

Nodo de la jerarquía del esqueleto con su nombre, transformación local, índice del hueso asociado y índice del padre. Los nodos se almacenan en preorden, de modo que el padre siempre tiene índice menor que sus hijos; `-1` indica sin hueso o sin padre.

### `struct ClaveVec3`

Clave de animación de un `glm::vec3` (posición o escala) con su tiempo en ticks.

### `struct ClaveQuat`

Clave de animación de rotación (`glm::quat`) con su tiempo en ticks.

### `struct CanalHueso`

Pista de animación de un nodo del esqueleto dentro de un clip: nombre del nodo y listas de claves de posición, rotación y escala.

### `struct ClipEsqueletico`

Clip de animación esquelética importado (equivalente a `aiAnimation` de Assimp): nombre, duración en ticks, ticks por segundo y un `CanalHueso` por nodo animado.

| Función | Descripción |
|---|---|
| `float duracionSegundos() const` | Devuelve la duración del clip en segundos dividiendo los ticks por `ticksPorSegundo`, que vale 25 si no es positivo; devuelve 0 si la duración en ticks no es positiva. |

### `struct DatosEsqueleto`

Esqueleto completo asociado a una malla con skinning: matriz inversa de la transformación global de la raíz, tabla de huesos con su mapa nombre→índice, jerarquía de nodos en preorden y clips importados. Es la entrada de `EvaluadorEsqueleto`.

| Función | Descripción |
|---|---|
| `int buscarClip(const std::string & nombre) const` | Busca un clip por nombre y devuelve su índice en `clips`, o -1 si no existe. |

## [`Animacion/EvaluadorEsqueleto.h`](../../FunshiEngineGL/src/Animacion/EvaluadorEsqueleto.h)

### `class EvaluadorEsqueleto`

Evaluador de pose esquelética en CPU con métodos estáticos. Calcula las matrices finales de skinning de cada hueso (`inversaRaizGlobal × global del nodo × offsetMatrix`) para un clip o para la mezcla de dos clips, sin depender de OpenGL.

| Función | Descripción |
|---|---|
| `static void evaluarPose(const DatosEsqueleto & esqueleto,int indiceClip,float tiempoSegundos,bool bucle,std::vector<glm::mat4> & outMatrices,std::vector<glm::mat4> * outGlobalesHuesos=nullptr,bool ignorarRootMotion=false,Memoria * memoria=nullptr,CacheEsqueleto * cache=nullptr)` | Evalúa un clip en `tiempoSegundos` recorriendo la jerarquía en preorden y escribe en `outMatrices` una matriz de skinning por hueso (hasta `kMaxHuesos`); si se pasa `outGlobalesHuesos`, también guarda la pose global de cada hueso. Con un índice de clip inválido evalúa la pose de reposo y con `ignorarRootMotion` conserva la traslación de reposo del hueso raíz. Con `memoria`, reutiliza sus vectores de trabajo en lugar de crear unos nuevos. Con `cache`, toma de ella el canal de cada nodo, si las claves de cada canal están ordenadas y el nodo raíz de los huesos, y la completa con lo que falte; con claves ordenadas busca el tramo por búsqueda binaria. |
| `static void evaluarPoseConBlend(const DatosEsqueleto & esqueleto,int indiceClipA,float tiempoA,bool bucleA,int indiceClipB,float tiempoB,bool bucleB,float factorBlend,std::vector<glm::mat4> & outMatrices,std::vector<glm::mat4> * outGlobalesHuesos=nullptr,bool ignorarRootMotion=false,Memoria * memoria=nullptr,CacheEsqueleto * cache=nullptr)` | Evalúa dos clips y mezcla sus canales locales por TRS (interpolación lineal de posición y escala, slerp de rotación) según `factorBlend` recortado a [0, 1], donde 0 equivale solo a A y 1 solo a B. En los extremos o con un índice negativo delega en `evaluarPose`; los nodos sin canal en un clip usan su transformación de reposo. Con `memoria`, reutiliza sus vectores de trabajo en lugar de crear unos nuevos. Con `cache`, toma de ella el canal de cada nodo, si las claves de cada canal están ordenadas y el nodo raíz de los huesos, y la completa con lo que falte; con claves ordenadas busca el tramo por búsqueda binaria. |

### `struct EvaluadorEsqueleto::Memoria`

Memoria de trabajo opcional de las evaluaciones: transformaciones globales de los nodos y canales de los clips A y B ordenados por nombre de nodo (y por posición en el clip entre nombres iguales). Un llamador frecuente, como `AnimadorEsqueletico`, la conserva para reutilizar la capacidad de sus vectores; no guarda resultados entre llamadas.

### `struct EvaluadorEsqueleto::CacheEsqueleto`

Datos derivados de un esqueleto que no cambian entre evaluaciones: por clip, el canal de cada nodo y si las claves de posición, rotación y escala de cada canal están ordenadas por tiempo; además, el nodo raíz de los huesos. Se calculan la primera vez que una evaluación los necesita. Quien la pasa garantiza que corresponde al esqueleto evaluado y que este no cambió desde que se llenó.

| Función | Descripción |
|---|---|
| `void reiniciar()` | Vacía la cache para usarla con otro esqueleto: descarta los datos de todos los clips y el nodo raíz. |

### `struct EvaluadorEsqueleto::CacheEsqueleto::Clip`

Datos de un clip en la cache: si ya se calcularon, el índice del canal de cada nodo en `ClipEsqueletico::canales` (el último si el clip trae varios para el mismo nodo, -1 si no tiene) y, por canal, los bits de claves ordenadas (1 posición, 2 rotación, 4 escala).

## [`Animacion/EvaluadorEsqueleto.cpp`](../../FunshiEngineGL/src/Animacion/EvaluadorEsqueleto.cpp)

### `struct (anónimo)::TrsLocal`

Descomposición local en traslación, rotación (cuaternión) y escala usada al muestrear y mezclar canales esqueléticos.

### `struct (anónimo)::CanalesDeClip`

Búsqueda del canal de cada nodo para un clip: usa la tabla por nodo y los bits de claves ordenadas de la cache, o sin cache el índice de canales ordenado por nombre.

| Función | Descripción |
|---|---|
| `const CanalHueso * canalDe(std::size_t nodo,const std::string & nombre) const` | Devuelve el canal del nodo `nodo` (de nombre `nombre`) según la tabla de la cache o, sin cache, buscando por nombre en el índice; `nullptr` si no tiene canal. |
| `std::uint8_t ordenDe(const CanalHueso & canal) const` | Devuelve los bits de claves ordenadas del canal según la cache, o 0 sin cache (búsqueda lineal). |

### Funciones libres e internas

| Función | Descripción |
|---|---|
| `float tiempoEnTicks(const ClipEsqueletico & clip,float tiempoSegundos,bool bucle)` | Convierte un tiempo en segundos a ticks del clip (25 ticks por segundo si el clip no define un valor positivo). Con `bucle` envuelve el resultado dentro de la duración; sin bucle lo recorta a [0, duración]. Devuelve 0 si el clip no tiene duración. |
| `glm::vec3 muestrearVec3(const std::vector<ClaveVec3> & claves,float ticks,const glm::vec3 & porDefecto,bool ordenadas)` | Muestrea una lista de claves `ClaveVec3` en `ticks` interpolando linealmente entre las dos claves que lo rodean; fuera del rango devuelve la clave extrema y, si la lista está vacía, devuelve `porDefecto`. Con `ordenadas` busca el tramo por búsqueda binaria (mismo tramo que la búsqueda lineal). |
| `glm::quat muestrearQuat(const std::vector<ClaveQuat> & claves,float ticks,bool ordenadas)` | Muestrea una lista de claves de rotación en `ticks` con slerp entre las claves vecinas y devuelve el cuaternión normalizado; fuera del rango devuelve la clave extrema y, si la lista está vacía, la identidad. Con `ordenadas` busca el tramo por búsqueda binaria. |
| `TrsLocal descomponerMat4(const glm::mat4 & m)` | Descompone una matriz 4×4 en traslación, escala (longitud de cada columna) y rotación (cuaternión normalizado de las columnas sin escala). |
| `glm::mat4 componerMat4(const TrsLocal & trs)` | Compone una matriz 4×4 a partir de un `TrsLocal` en el orden traslación × rotación × escala. |
| `TrsLocal muestrearCanal(const CanalHueso & canal,float ticks,std::uint8_t ordenadas)` | Muestrea las claves de posición, rotación y escala de un `CanalHueso` en `ticks` y devuelve el `TrsLocal` resultante, con posición 0 y escala 1 por defecto. `ordenadas` indica con bits (1 posición, 2 rotación, 4 escala) qué listas de claves están ordenadas por tiempo. |
| `void indexarCanales(const ClipEsqueletico * clip,std::vector<std::pair<const std::string *,const CanalHueso * >> & indice)` | Llena `indice` (reutilizando su capacidad) con los canales del clip ordenados por nombre de nodo y, entre nombres iguales, por su posición en el clip; lo deja vacío si `clip` es `nullptr`. |
| `const CanalHueso * buscarCanal(const std::vector<std::pair<const std::string *,const CanalHueso * >> & indice,const std::string & nombre)` | Busca por búsqueda binaria en `indice` el canal del nodo `nombre`; si el clip trae varios para ese nodo devuelve el último. Devuelve `nullptr` si no hay ninguno. |
| `int encontrarIndiceNodoRaizHueso(const DatosEsqueleto & esqueleto)` | Devuelve el índice del primer nodo con hueso que no tiene ningún ancestro con hueso (la raíz de la jerarquía de huesos), o -1 si no hay ninguno. |
| `template<class Clave> bool clavesOrdenadas(const std::vector<Clave> & claves)` | Devuelve `true` si los tiempos de las claves no decrecen y ninguno es NaN. |
| `template<class Clave> std::size_t buscarTramo(const std::vector<Clave> & claves,float ticks,bool ordenadas)` | Devuelve el primer índice `i` con `ticks < claves[i + 1].tiempo`, o `claves.size() - 1` si no hay ninguno. Con `ordenadas` y al menos 8 claves lo busca por búsqueda binaria, con el mismo resultado que el recorrido lineal. |
| `CanalesDeClip prepararCanales(const DatosEsqueleto & esqueleto,int indiceClip,const ClipEsqueletico * clip,IndiceCanales & indice,EvaluadorEsqueleto::CacheEsqueleto * cache)` | Prepara la búsqueda de canales del clip `indiceClip` (`clip` es `nullptr` si el índice no es válido). Con `cache` calcula una sola vez por clip el canal de cada nodo y los bits de claves ordenadas, usando `indice` como memoria de trabajo; sin cache deja en `indice` los canales ordenados por nombre. |
| `int indiceNodoRaiz(const DatosEsqueleto & esqueleto,EvaluadorEsqueleto::CacheEsqueleto * cache)` | Devuelve el nodo raíz de los huesos (`encontrarIndiceNodoRaizHueso`), tomado de la cache y guardado en ella si se pasa una. |

## [`Animacion/GeometriaGrafoAnimacion.h`](../../FunshiEngineGL/src/Animacion/GeometriaGrafoAnimacion.h)

### `struct GeometriaGrafoAnimacion::Vec2Anim`

Vector 2D de `float` usado por la geometría del editor del grafo de animación.

### `struct GeometriaGrafoAnimacion::RectNodoAnim`

Rectángulo alineado a los ejes de un nodo del grafo de animación, con el identificador del nodo y sus límites mínimos y máximos.

| Función | Descripción |
|---|---|
| `Vec2Anim centro() const` | Devuelve el punto central del rectángulo. |

### `struct GeometriaGrafoAnimacion::GeometriaArcoAnim`

Geometría calculada de una transición del grafo como curva Bézier cuadrática: identificadores de la transición y sus estados, puntos inicial, de control y final, punto medio de la curva, punto medio entre centros, tangentes en el medio y en el final, y si el control es manual.

### Funciones libres e internas

| Función | Descripción |
|---|---|
| `Vec2Anim anclajeBordeRect(const RectNodoAnim & rect,Vec2Anim objetivo)` | Intersecta el rayo que va del centro del rectángulo hacia `objetivo` con el borde del rectángulo y devuelve ese punto de anclaje. Si el rectángulo es degenerado devuelve el centro y si el objetivo coincide con el centro devuelve el punto medio del borde derecho. |
| `Vec2Anim evaluarCuadratica(Vec2Anim p0,Vec2Anim q,Vec2Anim p2,float t)` | Evalúa la curva Bézier cuadrática de puntos `p0`, `q` y `p2` en el parámetro `t` y devuelve el punto resultante. |
| `float distanciaPuntoSegmento(Vec2Anim p,Vec2Anim a,Vec2Anim b)` | Devuelve la distancia euclidiana mínima del punto `p` al segmento `a`–`b`; si el segmento es degenerado, la distancia a `a`. |
| `int hitPuertoSalida(const std::vector<RectNodoAnim> & nodosPantalla,float mouseX,float mouseY,float zoom)` | Detecta qué nodo tiene su puerto de salida (borde derecho) bajo el puntero en coordenadas de pantalla, usando un radio y una franja lateral tolerantes que crecen con `zoom` y recorriendo los nodos en orden z inverso. Devuelve el identificador del nodo o 0 si no hay ninguno. |
| `int buscarDestinoTransicion(const std::vector<RectNodoAnim> & nodosPantalla,int desdeId,float mouseX,float mouseY,float zoom,bool permitirAutoTransicion=false)` | Busca el nodo destino al soltar una transición: primero el nodo cuyo interior contiene el puntero y, si no hay, el más cercano dentro de un margen alrededor del nodo o de un radio alrededor del puerto de entrada izquierdo, ambos escalados por `zoom`. Excluye "Cualquier Estado" y, salvo que `permitirAutoTransicion` sea `true`, el nodo origen; devuelve 0 si no encuentra destino. |
| `std::vector<GeometriaArcoAnim> calcularGeometriasTransiciones(const GrafoAnimacion & grafo,float anchoNodo,float altoNodo,float anchoAny,float altoAny)` | Calcula en coordenadas de mundo la `GeometriaArcoAnim` de cada transición del grafo. Separa automáticamente con desplazamientos perpendiculares las transiciones bidireccionales o paralelas, dibuja las auto-transiciones como lazo sobre el borde superior y respeta el desplazamiento manual guardado; omite las transiciones cuyos estados no existen. |
| `void calcularOffsetDesdePuntoMedio(const RectNodoAnim & rectA,const RectNodoAnim & rectB,Vec2Anim puntoMedioObjetivoMundo,float & outOffsetX,float & outOffsetY)` | Calcula en `outOffsetX` y `outOffsetY` el desplazamiento del punto de control respecto al punto medio entre centros para que la curva pase por `puntoMedioObjetivoMundo` en `t = 0.5`. Para auto-transiciones lo resuelve directamente y en otro caso itera cuatro veces reanclando los extremos al borde de cada nodo. |
| `int hitTransicionPantalla(const std::vector<GeometriaArcoAnim> & arcosMundo,float origenX,float origenY,float zoom,float mouseX,float mouseY,float umbralPx=10.0f)` | Convierte cada arco a coordenadas de pantalla con `origenX`, `origenY` y `zoom`, lo aproxima con 20 segmentos y devuelve el identificador de la transición más cercana al puntero por debajo de `umbralPx`, o 0 si ninguna queda dentro del umbral. |

## [`Animacion/GeometriaGrafoAnimacion.cpp`](../../FunshiEngineGL/src/Animacion/GeometriaGrafoAnimacion.cpp)

### `struct GeometriaGrafoAnimacion::(anónimo)::ClavePar`

Clave formada por el par de identificadores origen y destino de una transición, usada para agrupar transiciones entre los mismos estados.

| Función | Descripción |
|---|---|
| `bool operator ==(const ClavePar & o) const` | Compara dos `ClavePar`: devuelve `true` si coinciden tanto el origen como el destino. |

### `struct GeometriaGrafoAnimacion::(anónimo)::HashClavePar`

Functor de hash para `ClavePar` que combina los dos identificadores en un `std::size_t`.

| Función | Descripción |
|---|---|
| `std::size_t operator ()(const ClavePar & k) const` | Calcula el hash de la clave desplazando el identificador de origen 32 bits y combinándolo por XOR con el de destino. |

### Funciones libres e internas

| Función | Descripción |
|---|---|
| `Vec2Anim normalizar(Vec2Anim v,Vec2Anim respaldo)` | Normaliza el vector `v`; si su longitud es casi nula devuelve `respaldo`. |
| `float distanciaPuntoRect(float px,float py,const RectNodoAnim & r)` | Devuelve la distancia euclidiana del punto (`px`, `py`) al rectángulo `r`, que es 0 si el punto está dentro. |
| `bool obtenerRectMundo(const GrafoAnimacion & grafo,int id,float anchoNodo,float altoNodo,float anchoAny,float altoAny,RectNodoAnim & out)` | Obtiene en `out` el rectángulo en coordenadas de mundo del nodo `id`: para `kIdCualquierEstado` usa la posición del nodo "Cualquier Estado" y su tamaño propio, y para un estado usa su posición y el tamaño de nodo. Devuelve `false` si el estado no existe. |

## [`Animacion/GrafoAnimacion.h`](../../FunshiEngineGL/src/Animacion/GrafoAnimacion.h)

### `enum TipoParametroAnimacion`

Tipo de un parámetro del grafo de animación: `Bool`, `Int`, `Float` o `Trigger` (booleano que se consume al disparar una transición).

### `struct ParametroAnimacion`

Parámetro declarado en un `GrafoAnimacion` con su nombre, tipo y valores iniciales booleano, entero y flotante.

### `enum TipoEstadoAnimacion`

Tipo de animación que reproduce un estado del grafo: `Sprite2D` (hoja de sprites con `Animador2D`), `Transform` (clip `.anim.json`) o `Esqueletico` (clip de un esqueleto).

### `struct EstadoAnimacion`

Estado de un `GrafoAnimacion`: identificador, nombre, posición en el editor, si es el inicial y su tipo. Guarda la configuración de hoja de sprites (textura, columnas, filas, rango de frames y fps) y la de clip (ruta o nombre, velocidad, duración del blend y bucle).

### `enum OperadorCondicionAnim`

Operador de comparación de una condición de transición: `EsTrue`, `EsFalse`, `Igual`, `Distinto`, `Mayor`, `MayorIgual`, `Menor`, `MenorIgual` o `Disparado` (para triggers).

### `struct CondicionTransicionAnim`

Condición de una transición que compara un parámetro por nombre con un operador y un umbral entero o flotante.

### `struct TransicionAnimacion`

Transición entre dos estados del grafo (`desdeId` igual a `kIdCualquierEstado` indica que parte de "Cualquier Estado"). Define si espera el fin del clip, la duración del blend, la lista de condiciones que deben cumplirse todas y un desplazamiento manual opcional del arco en el editor.

### `struct GrafoAnimacion`

Grafo de estados de animación serializable: nombre, posición del nodo "Cualquier Estado", parámetros, estados y transiciones. Ofrece búsquedas por identificador o nombre y generación de identificadores; lo evalúa `MaquinaEstadosAnimacion` y lo edita el editor visual del grafo.

| Función | Descripción |
|---|---|
| `int siguienteIdEstado() const` | Devuelve un identificador de estado libre: el mayor identificador de los estados más uno. |
| `int siguienteIdTransicion() const` | Devuelve un identificador de transición libre: el mayor identificador de las transiciones más uno. |
| `const EstadoAnimacion * buscarEstado(int id) const` | Busca un estado por identificador y devuelve un puntero constante a él, o `nullptr` si no existe. |
| `EstadoAnimacion * buscarEstado(int id)` | Busca un estado por identificador y devuelve un puntero modificable a él, o `nullptr` si no existe. |
| `const EstadoAnimacion * buscarEstadoPorNombre(const std::string & nombre) const` | Busca el primer estado con el nombre indicado y devuelve un puntero a él, o `nullptr` si no existe. |
| `const EstadoAnimacion * estadoInicial() const` | Devuelve el primer estado marcado como inicial; si ninguno lo está, el primer estado, o `nullptr` si el grafo no tiene estados. |
| `const ParametroAnimacion * buscarParametro(const std::string & nombre) const` | Busca un parámetro por nombre y devuelve un puntero constante a él, o `nullptr` si no existe. |
| `ParametroAnimacion * buscarParametro(const std::string & nombre)` | Busca un parámetro por nombre y devuelve un puntero modificable a él, o `nullptr` si no existe. |
| `static GrafoAnimacion crearPorDefecto(const std::string & nombre="Controlador")` | Crea un grafo con el nombre indicado (`"Controlador"` si está vacío) y un único estado inicial `Sprite2D` llamado "Idle" con identificador 1. |

### `class MaquinaEstadosAnimacion`

Evaluador en tiempo de ejecución de un `GrafoAnimacion` que no posee el grafo, solo lo referencia. Mantiene los valores vivos de los parámetros booleanos, enteros, flotantes y triggers, el estado activo, y evalúa las transiciones en cada frame. Las condiciones de las transiciones se resuelven a índices de valores y de parámetros, y las transiciones se agrupan por estado de origen, la primera vez que se evalúan.

| Función | Descripción |
|---|---|
| `void reiniciarConGrafo(const GrafoAnimacion * grafo)` | Asocia la máquina al grafo indicado y reinicia su estado: carga los valores iniciales de cada parámetro según su tipo, pone los triggers en `false` y activa el estado inicial del grafo (0 si no hay grafo o no tiene estados). Invalida los índices resueltos. |
| `void actualizarReferenciaGrafo(const GrafoAnimacion * grafo)` | Cambia el grafo referenciado sin reiniciar los parámetros; si el estado activo no existe en el nuevo grafo pasa al estado inicial, y con `nullptr` deja el estado activo en 0. Invalida los índices resueltos. |
| `void setBool(const std::string & nombre,bool valor)` | Asigna el valor del parámetro booleano `nombre`. |
| `void setInt(const std::string & nombre,int valor)` | Asigna el valor del parámetro entero `nombre`. |
| `void setFloat(const std::string & nombre,float valor)` | Asigna el valor del parámetro flotante `nombre`; ignora valores no finitos. |
| `void dispararTrigger(const std::string & nombre)` | Activa el trigger `nombre`, que queda activo hasta que una transición lo consume o se llama a `limpiarTriggers`. |
| `void limpiarTriggers()` | Pone en `false` todos los triggers. |
| `bool getBool(const std::string & nombre,bool defecto=false) const` | Devuelve el valor vivo del parámetro booleano `nombre`, o `defecto` si no está registrado. |
| `int getInt(const std::string & nombre,int defecto=0) const` | Devuelve el valor vivo del parámetro entero `nombre`, o `defecto` si no está registrado. |
| `float getFloat(const std::string & nombre,float defecto=0.0f) const` | Devuelve el valor vivo del parámetro flotante `nombre`, o `defecto` si no está registrado. |
| `int estadoActualId() const` | Devuelve el identificador del estado activo (0 si no hay ninguno). |
| `const EstadoAnimacion * estadoActual() const` | Devuelve el estado activo del grafo referenciado, o `nullptr` si no hay grafo o estado activo. |
| `std::string nombreEstadoActual() const` | Devuelve el nombre del estado activo, o una cadena vacía si no hay ninguno. |
| `bool forzarEstadoPorId(int id)` | Activa directamente el estado con identificador `id` sin evaluar transiciones. Devuelve `false` si no hay grafo o el estado no existe. |
| `bool forzarEstadoPorNombre(const std::string & nombre)` | Activa directamente el primer estado con el nombre indicado. Devuelve `false` si no hay grafo o el estado no existe. |
| `bool evaluarTransiciones(bool clipFinalizado,float * blendOut=nullptr)` | Evalúa primero las transiciones que salen del estado activo y luego las de "Cualquier Estado", y aplica la primera cuyas condiciones se cumplen todas (respetando `esperarFinClip` con `clipFinalizado`; una transición sin condiciones solo dispara al terminar el clip). Al aplicarla consume sus triggers, cambia el estado, escribe la duración del blend en `blendOut` si no es nulo y devuelve `true`. Antes resuelve los índices si no son válidos o si cambió la cantidad de parámetros o transiciones, y recorre las transiciones agrupadas por estado de origen en el orden del grafo. |
| `void invalidarIndices()` | Hace que la próxima evaluación vuelva a resolver los índices de parámetros y transiciones. Se llama cuando el grafo referenciado se modificó en el lugar. |
| `bool cumpleCondicion(const CondicionTransicionAnim & cond,const CondicionResuelta & resuelta) const` | Evalúa una condición ya resuelta contra los valores vivos de los parámetros, usando el valor inicial del parámetro declarado si no hay valor vivo. Compara según el tipo del parámetro (entero, booleano o flotante con tolerancia 1e-4 para la igualdad) y devuelve `true` si se cumple. |
| `void consumirTriggersDe(std::size_t transicion)` | Pone en `false` los triggers usados por las condiciones `Disparado` de la transición con ese índice. |
| `int indiceValores(const std::string & nombre)` | Devuelve el índice de los valores vivos del nombre, creándolos (todos ausentes) si todavía no existen. |
| `const ValoresParametro * buscarValores(const std::string & nombre) const` | Devuelve los valores vivos del nombre, o `nullptr` si no existen. |
| `int indiceParametro(const std::string & nombre) const` | Devuelve el índice del primer parámetro declarado con ese nombre, o -1. |
| `CondicionResuelta resolverCondicion(const CondicionTransicionAnim & cond) const` | Resuelve una condición por nombre sin crear valores; se usa con una transición cuya cantidad de condiciones cambió desde que se resolvieron los índices. |
| `void asegurarIndices()` | Resuelve las condiciones de todas las transiciones y las agrupa por estado de origen si los índices no son válidos o si cambió la cantidad de parámetros o transiciones del grafo. |
| `bool condicionesResueltas(std::size_t transicion) const` | Devuelve `true` si las condiciones resueltas de la transición siguen correspondiendo a la cantidad de condiciones que tiene ahora. |

### `struct MaquinaEstadosAnimacion::ValoresParametro`

Valores vivos de un nombre de parámetro: uno por tipo (booleano, entero, flotante y trigger), cada uno presente o ausente; ausente significa que las lecturas usan el valor por defecto.

### `struct MaquinaEstadosAnimacion::CondicionResuelta`

Condición resuelta: índice de los valores vivos de su parámetro y del primer parámetro declarado con ese nombre (-1 si no hay).

### Funciones libres e internas

| Función | Descripción |
|---|---|
| `bool cargarGrafoAnimacionDesdeJson(const std::string & rutaAbsoluta,GrafoAnimacion & out,std::string & error)` | Carga un `GrafoAnimacion` desde JSON aplicando valores por defecto y límites mínimos a los campos (columnas y filas al menos 1, fps al menos 0.1, velocidades y blends no negativos). Descarta parámetros sin nombre, condiciones sin parámetro y transiciones sin destino; devuelve `false` con el motivo en `error` si el archivo no abre o no es un objeto JSON. |
| `bool guardarGrafoAnimacionAJson(const std::string & rutaAbsoluta,const GrafoAnimacion & grafo,std::string & error)` | Serializa el grafo a JSON con indentación (versión, nombre, posición de "Cualquier Estado", parámetros, estados y transiciones con sus condiciones) y lo escribe en `rutaAbsoluta` creando las carpetas padre. Devuelve `false` con el motivo en `error` si no puede crear la carpeta o escribir el archivo. |

## [`Animacion/GrafoAnimacion.cpp`](../../FunshiEngineGL/src/Animacion/GrafoAnimacion.cpp)

### Funciones libres e internas

| Función | Descripción |
|---|---|
| `const char * tipoParamATexto(TipoParametroAnimacion t)` | Devuelve el nombre textual de un `TipoParametroAnimacion` (`"bool"`, `"int"`, `"float"` o `"trigger"`) para serializar. |
| `TipoParametroAnimacion tipoParamDesdeTexto(const std::string & s)` | Convierte un texto en `TipoParametroAnimacion`; cualquier valor no reconocido devuelve `Bool`. |
| `const char * tipoEstadoATexto(TipoEstadoAnimacion t)` | Devuelve el nombre textual de un `TipoEstadoAnimacion` (`"sprite2d"`, `"transform"` o `"esqueletico"`) para serializar. |
| `TipoEstadoAnimacion tipoEstadoDesdeTexto(const std::string & s)` | Convierte un texto en `TipoEstadoAnimacion`; cualquier valor no reconocido devuelve `Sprite2D`. |
| `const char * operadorATexto(OperadorCondicionAnim op)` | Devuelve el texto de un `OperadorCondicionAnim` para serializar (`"es_true"`, `"es_false"`, `"=="`, `"!="`, `">"`, `">="`, `"<"`, `"<="` o `"disparado"`). |
| `OperadorCondicionAnim operadorDesdeTexto(const std::string & s)` | Convierte un texto en `OperadorCondicionAnim`; cualquier valor no reconocido devuelve `EsTrue`. |
