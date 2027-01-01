# Referência da API — Animacion

[Español](Animacion.md) · [English](Animacion.en.md) · **Português** · [Русский](Animacion.ru.md) · [Deutsch](Animacion.de.md) · [日本語](Animacion.ja.md)

Lógica de animação do motor sem dependências do OpenGL nem do ImGui: clipes de keyframes de `Transform` com carga e salvamento em JSON, dados e avaliação em CPU de esqueletos com skinning, e grafos de estados de animação com sua máquina de estados de execução. Inclui também a geometria 2D usada pelo editor visual do grafo para desenhar nós, arcos de transição e resolver o hit-testing do ponteiro.

Cada arquivo de `FunshiEngineGL/src/` aparece com suas classes, structs, uniões e enums; abaixo de cada tipo, uma tabela com todas as suas funções membro. As funções que não pertencem a um tipo (livres, de um namespace ou internas do arquivo) são listadas no final de cada arquivo.

## [`Animacion/ClipAnimacion.h`](../../FunshiEngineGL/src/Animacion/ClipAnimacion.h)

### `enum EasingAnimacion`

Curva de interpolação aplicada entre um keyframe e o seguinte: `Lineal` ou `Suave` (smoothstep).

### `struct KeyframeTransform`

Quadro-chave de um `Transform` 2D ou 3D com seu tempo em segundos e canais opcionais de posição, rotação (`[ánguloEnGrados, ejeX, ejeY, ejeZ]`, mesma convenção de `Transform::setRotatef`) e escala, além do easing até o keyframe seguinte. Cada canal tem sua flag `tiene*`, de modo que um clip pode animar apenas alguns.

### `struct PoseAnimacion`

Pose resultante da avaliação de um `ClipAnimacion` em um instante: posição, rotação e escala, cada uma com uma flag que indica se o clip definiu esse canal.

### `struct ClipAnimacion`

Clip declarativo de animação de `Transform` formado por um nome, uma flag de loop e uma lista de `KeyframeTransform`. Avalia poses interpoladas por canal sem depender de OpenGL nem de ImGui; é usado por `AnimadorTransform`, pelo editor e pelos testes sem janela.

| Função | Descrição |
|---|---|
| `float duracion() const` | Retorna a duração do clipe, que é o maior tempo entre seus keyframes, ou 0 se não tiver keyframes. |
| `void ordenarKeyframes()` | Ordena os keyframes por tempo crescente com uma ordenação estável, de modo que os keyframes com o mesmo tempo preservam sua ordem relativa. |
| `PoseAnimacion evaluar(float tiempo) const` | Avalia a pose no instante `tiempo` (segundos) interpolando cada canal apenas entre os keyframes que o definem: posição e escala de forma linear e rotação com slerp de quatérnios, aplicando o easing do keyframe anterior. Fora do intervalo usa o keyframe extremo; os canais sem keyframes ficam sem marcar na `PoseAnimacion` retornada. Se os keyframes estão ordenados por tempo (sem NaN) e `tiempo` não é NaN, localiza o instante por busca binária e toma, por canal, o último keyframe com esse canal antes do corte e o primeiro a partir do corte; caso contrário, percorre todos os keyframes. Os dois caminhos escolhem o mesmo par. |

### Funções livres e internas

| Função | Descrição |
|---|---|
| `bool cargarClipDesdeJson(const std::string & rutaAbsoluta,ClipAnimacion & out,std::string & error)` | Carrega um `ClipAnimacion` a partir de um arquivo JSON com `nombre`, `bucle` e a lista `keyframes`, validando tipos, tamanhos e que os tempos sejam finitos e não negativos. Retorna `true` e escreve `out`, ou `false` com o motivo em `error` se o arquivo não abrir, se o JSON não for um objeto válido ou se algum campo for incorreto. |
| `bool guardarClipAJson(const std::string & rutaAbsoluta,const ClipAnimacion & clip,std::string & error)` | Salva o clipe em JSON com indentação (versão, nome, loop e keyframes ordenados por tempo com seus canais e easing), criando as pastas pai se faltarem. Retorna `false` com o motivo em `error` se algum tempo for negativo ou não finito, ou se não conseguir criar a pasta ou escrever o arquivo. |

## [`Animacion/ClipAnimacion.cpp`](../../FunshiEngineGL/src/Animacion/ClipAnimacion.cpp)

### Funções livres e internas

| Função | Descrição |
|---|---|
| `float aplicarEasing(float t,EasingAnimacion easing)` | Aplica a curva de easing ao fator normalizado `t`, que é recortado para [0, 1]: com `EasingAnimacion::Suave` retorna a interpolação smoothstep `t²(3 − 2t)` e com `Lineal` retorna `t` sem alterações. |
| `glm::quat rotacionACuaternion(const float r[4])` | Converte uma rotação no formato `[ánguloEnGrados, ejeX, ejeY, ejeZ]` em quatérnio normalizando o eixo; se o eixo tiver comprimento quase nulo, usa o eixo Y. |
| `void cuaternionARotacion(const glm::quat & qIn,float out[4])` | Converte um quatérnio para o formato `[ánguloEnGrados, ejeX, ejeY, ejeZ]` escrevendo-o em `out`: normaliza, força `w` não negativo e, se o ângulo for quase nulo, usa o eixo Y. |
| `bool leerVectorFloat(const nlohmann::json & arr,int n,float * out)` | Lê em `out` exatamente `n` números de uma lista JSON. Retorna `false` se o valor não for uma lista JSON de tamanho `n` ou se algum elemento não for numérico ou não for finito. |
| `const char * nombreEasing(EasingAnimacion e)` | Retorna o nome textual do easing para serializar: `"suave"` para `EasingAnimacion::Suave` e `"lineal"` em qualquer outro caso. |
| `bool keyframesOrdenados(const std::vector<KeyframeTransform> & keyframes)` | Retorna `true` se os tempos dos keyframes não decrescem e nenhum é NaN. |

## [`Animacion/Esqueleto.h`](../../FunshiEngineGL/src/Animacion/Esqueleto.h)

### `struct Hueso`

Osso de um esqueleto com skinning: seu nome e a matriz inversa da pose de ligação (`offsetMatrix` importada pelo Assimp).

### `struct NodoEsqueleto`

Nó da hierarquia do esqueleto com seu nome, transformação local, índice do osso associado e índice do pai. Os nós são armazenados em pré-ordem, de modo que o pai sempre tem índice menor que seus filhos; `-1` indica sem osso ou sem pai.

### `struct ClaveVec3`

Chave de animação de um `glm::vec3` (posição ou escala) com seu tempo em ticks.

### `struct ClaveQuat`

Chave de animação de rotação (`glm::quat`) com seu tempo em ticks.

### `struct CanalHueso`

Trilha de animação de um nó do esqueleto dentro de um clip: nome do nó e listas de chaves de posição, rotação e escala.

### `struct ClipEsqueletico`

Clip de animação esquelética importado (equivalente a `aiAnimation` do Assimp): nome, duração em ticks, ticks por segundo e um `CanalHueso` por nó animado.

| Função | Descrição |
|---|---|
| `float duracionSegundos() const` | Retorna a duração do clipe em segundos dividindo os ticks por `ticksPorSegundo`, que vale 25 se não for positivo; retorna 0 se a duração em ticks não for positiva. |

### `struct DatosEsqueleto`

Esqueleto completo associado a uma malha com skinning: matriz inversa da transformação global da raiz, tabela de ossos com seu mapa nome→índice, hierarquia de nós em pré-ordem e clips importados. É a entrada de `EvaluadorEsqueleto`.

| Função | Descrição |
|---|---|
| `int buscarClip(const std::string & nombre) const` | Busca um clip por nome e retorna seu índice em `clips`, ou -1 se não existir. |

## [`Animacion/EvaluadorEsqueleto.h`](../../FunshiEngineGL/src/Animacion/EvaluadorEsqueleto.h)

### `class EvaluadorEsqueleto`

Avaliador de pose esquelética na CPU com métodos estáticos. Calcula as matrizes finais de skinning de cada osso (`inversaRaizGlobal × global del nodo × offsetMatrix`) para um clip ou para a mescla de dois clips, sem depender de OpenGL.

| Função | Descrição |
|---|---|
| `static void evaluarPose(const DatosEsqueleto & esqueleto,int indiceClip,float tiempoSegundos,bool bucle,std::vector<glm::mat4> & outMatrices,std::vector<glm::mat4> * outGlobalesHuesos=nullptr,bool ignorarRootMotion=false,Memoria * memoria=nullptr,CacheEsqueleto * cache=nullptr)` | Avalia um clipe em `tiempoSegundos` percorrendo a hierarquia em pré-ordem e escreve em `outMatrices` uma matriz de skinning por osso (até `kMaxHuesos`); se `outGlobalesHuesos` for passado, também salva a pose global de cada osso. Com um índice de clipe inválido avalia a pose de repouso e com `ignorarRootMotion` conserva a translação de repouso do osso raiz. Com `memoria`, reutiliza seus vetores de trabalho em vez de criar novos. Com `cache`, toma dela o canal de cada nó, se as chaves de cada canal estão ordenadas e o nó raiz dos ossos, e a completa com o que faltar; com chaves ordenadas busca o trecho por busca binária. |
| `static void evaluarPoseConBlend(const DatosEsqueleto & esqueleto,int indiceClipA,float tiempoA,bool bucleA,int indiceClipB,float tiempoB,bool bucleB,float factorBlend,std::vector<glm::mat4> & outMatrices,std::vector<glm::mat4> * outGlobalesHuesos=nullptr,bool ignorarRootMotion=false,Memoria * memoria=nullptr,CacheEsqueleto * cache=nullptr)` | Avalia dois clipes e mistura seus canais locais por TRS (interpolação linear de posição e escala, slerp de rotação) de acordo com `factorBlend` recortado a [0, 1], onde 0 equivale apenas a A e 1 apenas a B. Nos extremos ou com um índice negativo delega para `evaluarPose`; os nós sem canal em um clipe usam sua transformação de repouso. Com `memoria`, reutiliza seus vetores de trabalho em vez de criar novos. Com `cache`, toma dela o canal de cada nó, se as chaves de cada canal estão ordenadas e o nó raiz dos ossos, e a completa com o que faltar; com chaves ordenadas busca o trecho por busca binária. |

### `struct EvaluadorEsqueleto::Memoria`

Memória de trabalho opcional das avaliações: transformações globais dos nós e canais dos clipes A e B ordenados por nome de nó (e pela posição no clipe entre nomes iguais). Um chamador frequente, como `AnimadorEsqueletico`, a conserva para reutilizar a capacidade de seus vetores; não guarda resultados entre chamadas.

### `struct EvaluadorEsqueleto::CacheEsqueleto`

Dados derivados de um esqueleto que não mudam entre avaliações: por clip, o canal de cada nó e se as chaves de posição, rotação e escala de cada canal estão ordenadas por tempo; além disso, o nó raiz dos ossos. São calculados na primeira vez que uma avaliação precisa deles. Quem a passa garante que corresponde ao esqueleto avaliado e que este não mudou desde que foi preenchida.

| Função | Descrição |
|---|---|
| `void reiniciar()` | Esvazia o cache para usá-lo com outro esqueleto: descarta os dados de todos os clips e o nó raiz. |

### `struct EvaluadorEsqueleto::CacheEsqueleto::Clip`

Dados de um clip no cache: se já foram calculados, o índice do canal de cada nó em `ClipEsqueletico::canales` (o último se o clip traz vários para o mesmo nó, -1 se não tem) e, por canal, os bits de chaves ordenadas (1 posição, 2 rotação, 4 escala).

## [`Animacion/EvaluadorEsqueleto.cpp`](../../FunshiEngineGL/src/Animacion/EvaluadorEsqueleto.cpp)

### `struct (anônimo)::TrsLocal`

Decomposição local em translação, rotação (quatérnio) e escala usada ao amostrar e mesclar canais esqueléticos.

### `struct (anônimo)::CanalesDeClip`

Busca do canal de cada nó para um clip: usa a tabela por nó e os bits de chaves ordenadas do cache ou, sem cache, o índice de canais ordenado por nome.

| Função | Descrição |
|---|---|
| `const CanalHueso * canalDe(std::size_t nodo,const std::string & nombre) const` | Retorna o canal do nó `nodo` (de nome `nombre`) segundo a tabela do cache ou, sem cache, buscando por nome no índice; `nullptr` se não tem canal. |
| `std::uint8_t ordenDe(const CanalHueso & canal) const` | Retorna os bits de chaves ordenadas do canal segundo o cache, ou 0 sem cache (busca linear). |

### Funções livres e internas

| Função | Descrição |
|---|---|
| `float tiempoEnTicks(const ClipEsqueletico & clip,float tiempoSegundos,bool bucle)` | Converte um tempo em segundos em ticks do clipe (25 ticks por segundo se o clipe não definir um valor positivo). Com `bucle`, envolve o resultado dentro da duração; sem loop, limita-o a [0, duração]. Retorna 0 se o clipe não tiver duração. |
| `glm::vec3 muestrearVec3(const std::vector<ClaveVec3> & claves,float ticks,const glm::vec3 & porDefecto,bool ordenadas)` | Amostra uma lista de chaves `ClaveVec3` em `ticks` interpolando linearmente entre as duas chaves que o cercam; fora do intervalo retorna a chave extrema e, se a lista está vazia, retorna `porDefecto`. Com `ordenadas` busca o trecho por busca binária (mesmo trecho que a busca linear). |
| `glm::quat muestrearQuat(const std::vector<ClaveQuat> & claves,float ticks,bool ordenadas)` | Amostra uma lista de chaves de rotação em `ticks` com slerp entre as chaves vizinhas e retorna o quatérnion normalizado; fora do intervalo retorna a chave extrema e, se a lista está vazia, a identidade. Com `ordenadas` busca o trecho por busca binária. |
| `TrsLocal descomponerMat4(const glm::mat4 & m)` | Decompõe uma matriz 4×4 em translação, escala (comprimento de cada coluna) e rotação (quatérnio normalizado das colunas sem escala). |
| `glm::mat4 componerMat4(const TrsLocal & trs)` | Compõe uma matriz 4×4 a partir de um `TrsLocal` na ordem translação × rotação × escala. |
| `TrsLocal muestrearCanal(const CanalHueso & canal,float ticks,std::uint8_t ordenadas)` | Amostra as chaves de posição, rotação e escala de um `CanalHueso` em `ticks` e retorna o `TrsLocal` resultante, com posição 0 e escala 1 por padrão. `ordenadas` indica com bits (1 posição, 2 rotação, 4 escala) quais listas de chaves estão ordenadas por tempo. |
| `void indexarCanales(const ClipEsqueletico * clip,std::vector<std::pair<const std::string *,const CanalHueso * >> & indice)` | Preenche `indice` (reutilizando sua capacidade) com os canais do clipe ordenados por nome de nó e, entre nomes iguais, por sua posição no clipe; deixa-o vazio se `clip` for `nullptr`. |
| `const CanalHueso * buscarCanal(const std::vector<std::pair<const std::string *,const CanalHueso * >> & indice,const std::string & nombre)` | Procura por busca binária em `indice` o canal do nó `nombre`; se o clipe traz vários para esse nó, devolve o último. Devolve `nullptr` se não houver nenhum. |
| `int encontrarIndiceNodoRaizHueso(const DatosEsqueleto & esqueleto)` | Retorna o índice do primeiro nó com osso que não tem nenhum ancestral com osso (a raiz da hierarquia de ossos), ou -1 se não houver nenhum. |
| `template<class Clave> bool clavesOrdenadas(const std::vector<Clave> & claves)` | Retorna `true` se os tempos das chaves não decrescem e nenhum é NaN. |
| `template<class Clave> std::size_t buscarTramo(const std::vector<Clave> & claves,float ticks,bool ordenadas)` | Retorna o primeiro índice `i` com `ticks < claves[i + 1].tiempo`, ou `claves.size() - 1` se não há nenhum. Com `ordenadas` e pelo menos 8 chaves o busca por busca binária, com o mesmo resultado que o percurso linear. |
| `CanalesDeClip prepararCanales(const DatosEsqueleto & esqueleto,int indiceClip,const ClipEsqueletico * clip,IndiceCanales & indice,EvaluadorEsqueleto::CacheEsqueleto * cache)` | Prepara a busca de canais do clip `indiceClip` (`clip` é `nullptr` se o índice não é válido). Com `cache` calcula uma única vez por clip o canal de cada nó e os bits de chaves ordenadas, usando `indice` como memória de trabalho; sem cache deixa em `indice` os canais ordenados por nome. |
| `int indiceNodoRaiz(const DatosEsqueleto & esqueleto,EvaluadorEsqueleto::CacheEsqueleto * cache)` | Retorna o nó raiz dos ossos (`encontrarIndiceNodoRaizHueso`), tomado do cache e guardado nele se um for passado. |

## [`Animacion/GeometriaGrafoAnimacion.h`](../../FunshiEngineGL/src/Animacion/GeometriaGrafoAnimacion.h)

### `struct GeometriaGrafoAnimacion::Vec2Anim`

Vetor 2D de `float` usado pela geometria do editor do grafo de animação.

### `struct GeometriaGrafoAnimacion::RectNodoAnim`

Retângulo alinhado aos eixos de um nó do grafo de animação, com o identificador do nó e seus limites mínimos e máximos.

| Função | Descrição |
|---|---|
| `Vec2Anim centro() const` | Retorna o ponto central do retângulo. |

### `struct GeometriaGrafoAnimacion::GeometriaArcoAnim`

Geometria calculada de uma transição do grafo como curva de Bézier quadrática: identificadores da transição e de seus estados, pontos inicial, de controle e final, ponto médio da curva, ponto médio entre centros, tangentes no meio e no final, e se o controle é manual.

### Funções livres e internas

| Função | Descrição |
|---|---|
| `Vec2Anim anclajeBordeRect(const RectNodoAnim & rect,Vec2Anim objetivo)` | Intersecta o raio que vai do centro do retângulo em direção a `objetivo` com a borda do retângulo e retorna esse ponto de ancoragem. Se o retângulo for degenerado, retorna o centro e, se o alvo coincidir com o centro, retorna o ponto médio da borda direita. |
| `Vec2Anim evaluarCuadratica(Vec2Anim p0,Vec2Anim q,Vec2Anim p2,float t)` | Avalia a curva de Bézier quadrática de pontos `p0`, `q` e `p2` no parâmetro `t` e retorna o ponto resultante. |
| `float distanciaPuntoSegmento(Vec2Anim p,Vec2Anim a,Vec2Anim b)` | Retorna a distância euclidiana mínima do ponto `p` ao segmento `a`–`b`; se o segmento for degenerado, a distância até `a`. |
| `int hitPuertoSalida(const std::vector<RectNodoAnim> & nodosPantalla,float mouseX,float mouseY,float zoom)` | Detecta qual nó tem sua porta de saída (borda direita) sob o ponteiro em coordenadas de tela, usando um raio e uma faixa lateral tolerantes que crescem com `zoom` e percorrendo os nós em ordem z inversa. Retorna o identificador do nó ou 0 se não houver nenhum. |
| `int buscarDestinoTransicion(const std::vector<RectNodoAnim> & nodosPantalla,int desdeId,float mouseX,float mouseY,float zoom,bool permitirAutoTransicion=false)` | Busca o nó de destino ao soltar uma transição: primeiro o nó cujo interior contém o ponteiro e, se não houver, o mais próximo dentro de uma margem em torno do nó ou de um raio em torno da porta de entrada esquerda, ambos escalados por `zoom`. Exclui "Qualquer Estado" e, a menos que `permitirAutoTransicion` seja `true`, o nó de origem; retorna 0 se não encontrar destino. |
| `std::vector<GeometriaArcoAnim> calcularGeometriasTransiciones(const GrafoAnimacion & grafo,float anchoNodo,float altoNodo,float anchoAny,float altoAny)` | Calcula em coordenadas de mundo a `GeometriaArcoAnim` de cada transição do grafo. Separa automaticamente com deslocamentos perpendiculares as transições bidirecionais ou paralelas, desenha as autotransições como laço sobre a borda superior e respeita o deslocamento manual salvo; omite as transições cujos estados não existem. |
| `void calcularOffsetDesdePuntoMedio(const RectNodoAnim & rectA,const RectNodoAnim & rectB,Vec2Anim puntoMedioObjetivoMundo,float & outOffsetX,float & outOffsetY)` | Calcula em `outOffsetX` e `outOffsetY` o deslocamento do ponto de controle em relação ao ponto médio entre centros para que a curva passe por `puntoMedioObjetivoMundo` em `t = 0.5`. Para autotransições, resolve-o diretamente e, nos demais casos, itera quatro vezes reancorando as extremidades à borda de cada nó. |
| `int hitTransicionPantalla(const std::vector<GeometriaArcoAnim> & arcosMundo,float origenX,float origenY,float zoom,float mouseX,float mouseY,float umbralPx=10.0f)` | Converte cada arco para coordenadas de tela com `origenX`, `origenY` e `zoom`, aproxima-o com 20 segmentos e retorna o identificador da transição mais próxima do ponteiro abaixo de `umbralPx`, ou 0 se nenhuma ficar dentro do limiar. |

## [`Animacion/GeometriaGrafoAnimacion.cpp`](../../FunshiEngineGL/src/Animacion/GeometriaGrafoAnimacion.cpp)

### `struct GeometriaGrafoAnimacion::(anônimo)::ClavePar`

Chave formada pelo par de identificadores de origem e destino de uma transição, usada para agrupar transições entre os mesmos estados.

| Função | Descrição |
|---|---|
| `bool operator ==(const ClavePar & o) const` | Compara dois `ClavePar`: retorna `true` se tanto a origem quanto o destino coincidem. |

### `struct GeometriaGrafoAnimacion::(anônimo)::HashClavePar`

Functor de hash para `ClavePar` que combina os dois identificadores em um `std::size_t`.

| Função | Descrição |
|---|---|
| `std::size_t operator ()(const ClavePar & k) const` | Calcula o hash da chave deslocando o identificador de origem em 32 bits e combinando-o por XOR com o de destino. |

### Funções livres e internas

| Função | Descrição |
|---|---|
| `Vec2Anim normalizar(Vec2Anim v,Vec2Anim respaldo)` | Normaliza o vetor `v`; se seu comprimento for quase nulo, retorna `respaldo`. |
| `float distanciaPuntoRect(float px,float py,const RectNodoAnim & r)` | Retorna a distância euclidiana do ponto (`px`, `py`) ao retângulo `r`, que é 0 se o ponto estiver dentro. |
| `bool obtenerRectMundo(const GrafoAnimacion & grafo,int id,float anchoNodo,float altoNodo,float anchoAny,float altoAny,RectNodoAnim & out)` | Obtém em `out` o retângulo em coordenadas do mundo do nó `id`: para `kIdCualquierEstado` usa a posição do nó "Cualquier Estado" e seu tamanho próprio, e para um estado usa sua posição e o tamanho de nó. Retorna `false` se o estado não existir. |

## [`Animacion/GrafoAnimacion.h`](../../FunshiEngineGL/src/Animacion/GrafoAnimacion.h)

### `enum TipoParametroAnimacion`

Tipo de um parâmetro do grafo de animação: `Bool`, `Int`, `Float` ou `Trigger` (booleano consumido ao disparar uma transição).

### `struct ParametroAnimacion`

Parâmetro declarado em um `GrafoAnimacion` com seu nome, tipo e valores iniciais booleano, inteiro e de ponto flutuante.

### `enum TipoEstadoAnimacion`

Tipo de animação que um estado do grafo reproduz: `Sprite2D` (folha de sprites com `Animador2D`), `Transform` (clip `.anim.json`) ou `Esqueletico` (clip de um esqueleto).

### `struct EstadoAnimacion`

Estado de um `GrafoAnimacion`: identificador, nome, posição no editor, se é o inicial e seu tipo. Guarda a configuração da folha de sprites (textura, colunas, linhas, intervalo de frames e fps) e a do clip (caminho ou nome, velocidade, duração do blend e loop).

### `enum OperadorCondicionAnim`

Operador de comparação de uma condição de transição: `EsTrue`, `EsFalse`, `Igual`, `Distinto`, `Mayor`, `MayorIgual`, `Menor`, `MenorIgual` ou `Disparado` (para triggers).

### `struct CondicionTransicionAnim`

Condição de uma transição que compara um parâmetro por nome com um operador e um limiar inteiro ou de ponto flutuante.

### `struct TransicionAnimacion`

Transição entre dois estados do grafo (`desdeId` igual a `kIdCualquierEstado` indica que parte de "Qualquer Estado"). Define se espera o fim do clip, a duração do blend, a lista de condições que devem ser todas satisfeitas e um deslocamento manual opcional do arco no editor.

### `struct GrafoAnimacion`

Grafo de estados de animação serializável: nome, posição do nó "Qualquer Estado", parâmetros, estados e transições. Oferece buscas por identificador ou nome e geração de identificadores; é avaliado por `MaquinaEstadosAnimacion` e editado pelo editor visual do grafo.

| Função | Descrição |
|---|---|
| `int siguienteIdEstado() const` | Retorna um identificador de estado livre: o maior identificador dos estados mais um. |
| `int siguienteIdTransicion() const` | Retorna um identificador de transição livre: o maior identificador das transições mais um. |
| `const EstadoAnimacion * buscarEstado(int id) const` | Busca um estado por identificador e retorna um ponteiro constante para ele, ou `nullptr` se não existir. |
| `EstadoAnimacion * buscarEstado(int id)` | Busca um estado por identificador e retorna um ponteiro modificável para ele, ou `nullptr` se não existir. |
| `const EstadoAnimacion * buscarEstadoPorNombre(const std::string & nombre) const` | Busca o primeiro estado com o nome indicado e retorna um ponteiro para ele, ou `nullptr` se não existir. |
| `const EstadoAnimacion * estadoInicial() const` | Retorna o primeiro estado marcado como inicial; se nenhum o for, o primeiro estado, ou `nullptr` se o grafo não tiver estados. |
| `const ParametroAnimacion * buscarParametro(const std::string & nombre) const` | Busca um parâmetro por nome e retorna um ponteiro constante para ele, ou `nullptr` se não existir. |
| `ParametroAnimacion * buscarParametro(const std::string & nombre)` | Busca um parâmetro por nome e retorna um ponteiro modificável para ele, ou `nullptr` se não existir. |
| `static GrafoAnimacion crearPorDefecto(const std::string & nombre="Controlador")` | Cria um grafo com o nome indicado (`"Controlador"` se estiver vazio) e um único estado inicial `Sprite2D` chamado "Idle" com identificador 1. |

### `class MaquinaEstadosAnimacion`

Avaliador em tempo de execução de um `GrafoAnimacion` que não possui o grafo, apenas o referencia. Mantém os valores vivos dos parâmetros booleanos, inteiros, de ponto flutuante e triggers, o estado ativo, e avalia as transições a cada frame. As condições das transições são resolvidas a índices de valores e de parâmetros, e as transições são agrupadas por estado de origem, na primeira vez que são avaliadas.

| Função | Descrição |
|---|---|
| `void reiniciarConGrafo(const GrafoAnimacion * grafo)` | Associa a máquina ao grafo indicado e reinicia seu estado: carrega os valores iniciais de cada parâmetro conforme seu tipo, define os triggers como `false` e ativa o estado inicial do grafo (0 se não houver grafo ou se ele não tiver estados). Invalida os índices resolvidos. |
| `void actualizarReferenciaGrafo(const GrafoAnimacion * grafo)` | Altera o grafo referenciado sem reiniciar os parâmetros; se o estado ativo não existir no novo grafo, passa para o estado inicial e, com `nullptr`, deixa o estado ativo em 0. Invalida os índices resolvidos. |
| `void setBool(const std::string & nombre,bool valor)` | Atribui o valor do parâmetro booleano `nombre`. |
| `void setInt(const std::string & nombre,int valor)` | Atribui o valor do parâmetro inteiro `nombre`. |
| `void setFloat(const std::string & nombre,float valor)` | Atribui o valor do parâmetro float `nombre`; ignora valores não finitos. |
| `void dispararTrigger(const std::string & nombre)` | Ativa o trigger `nombre`, que permanece ativo até que uma transição o consuma ou `limpiarTriggers` seja chamado. |
| `void limpiarTriggers()` | Coloca todos os triggers em `false`. |
| `bool getBool(const std::string & nombre,bool defecto=false) const` | Retorna o valor vivo do parâmetro booleano `nombre`, ou `defecto` se não estiver registrado. |
| `int getInt(const std::string & nombre,int defecto=0) const` | Retorna o valor vivo do parâmetro inteiro `nombre`, ou `defecto` se não estiver registrado. |
| `float getFloat(const std::string & nombre,float defecto=0.0f) const` | Retorna o valor vivo do parâmetro float `nombre`, ou `defecto` se não estiver registrado. |
| `int estadoActualId() const` | Retorna o identificador do estado ativo (0 se não houver nenhum). |
| `const EstadoAnimacion * estadoActual() const` | Retorna o estado ativo do grafo referenciado, ou `nullptr` se não houver grafo ou estado ativo. |
| `std::string nombreEstadoActual() const` | Retorna o nome do estado ativo, ou uma string vazia se não houver nenhum. |
| `bool forzarEstadoPorId(int id)` | Ativa diretamente o estado com identificador `id` sem avaliar transições. Retorna `false` se não houver grafo ou o estado não existir. |
| `bool forzarEstadoPorNombre(const std::string & nombre)` | Ativa diretamente o primeiro estado com o nome indicado. Retorna `false` se não houver grafo ou o estado não existir. |
| `bool evaluarTransiciones(bool clipFinalizado,float * blendOut=nullptr)` | Avalia primeiro as transições que saem do estado ativo e depois as de "Cualquier Estado", e aplica a primeira cujas condições são todas atendidas (respeitando `esperarFinClip` com `clipFinalizado`; uma transição sem condições só dispara ao terminar o clipe). Ao aplicá-la consome seus triggers, muda o estado, escreve a duração do blend em `blendOut` se não for nulo e retorna `true`. Antes resolve os índices se não são válidos ou se mudou a quantidade de parâmetros ou transições, e percorre as transições agrupadas por estado de origem na ordem do grafo. |
| `void invalidarIndices()` | Faz com que a próxima avaliação volte a resolver os índices de parâmetros e transições. É chamada quando o grafo referenciado foi modificado no lugar. |
| `bool cumpleCondicion(const CondicionTransicionAnim & cond,const CondicionResuelta & resuelta) const` | Avalia uma condição já resolvida contra os valores vivos dos parâmetros, usando o valor inicial do parâmetro declarado se não há valor vivo. Compara segundo o tipo do parâmetro (inteiro, booleano ou ponto flutuante com tolerância 1e-4 para a igualdade) e retorna `true` se se cumpre. |
| `void consumirTriggersDe(std::size_t transicion)` | Coloca em `false` os triggers usados pelas condições `Disparado` da transição com esse índice. |
| `int indiceValores(const std::string & nombre)` | Retorna o índice dos valores vivos do nome, criando-os (todos ausentes) se ainda não existem. |
| `const ValoresParametro * buscarValores(const std::string & nombre) const` | Retorna os valores vivos do nome, ou `nullptr` se não existem. |
| `int indiceParametro(const std::string & nombre) const` | Retorna o índice do primeiro parâmetro declarado com esse nome, ou -1. |
| `CondicionResuelta resolverCondicion(const CondicionTransicionAnim & cond) const` | Resolve uma condição por nome sem criar valores; é usada com uma transição cuja quantidade de condições mudou desde que os índices foram resolvidos. |
| `void asegurarIndices()` | Resolve as condições de todas as transições e as agrupa por estado de origem se os índices não são válidos ou se mudou a quantidade de parâmetros ou transições do grafo. |
| `bool condicionesResueltas(std::size_t transicion) const` | Retorna `true` se as condições resolvidas da transição continuam correspondendo à quantidade de condições que ela tem agora. |

### `struct MaquinaEstadosAnimacion::ValoresParametro`

Valores vivos de um nome de parâmetro: um por tipo (booleano, inteiro, ponto flutuante e trigger), cada um presente ou ausente; ausente significa que as leituras usam o valor padrão.

### `struct MaquinaEstadosAnimacion::CondicionResuelta`

Condição resolvida: índice dos valores vivos do seu parâmetro e do primeiro parâmetro declarado com esse nome (-1 se não há).

### Funções livres e internas

| Função | Descrição |
|---|---|
| `bool cargarGrafoAnimacionDesdeJson(const std::string & rutaAbsoluta,GrafoAnimacion & out,std::string & error)` | Carrega um `GrafoAnimacion` a partir de JSON aplicando valores padrão e limites mínimos aos campos (colunas e linhas no mínimo 1, fps no mínimo 0.1, velocidades e blends não negativos). Descarta parâmetros sem nome, condições sem parâmetro e transições sem destino; retorna `false` com o motivo em `error` se o arquivo não abrir ou não for um objeto JSON. |
| `bool guardarGrafoAnimacionAJson(const std::string & rutaAbsoluta,const GrafoAnimacion & grafo,std::string & error)` | Serializa o grafo em JSON com indentação (versão, nome, posição de "Cualquier Estado", parâmetros, estados e transições com suas condições) e o escreve em `rutaAbsoluta` criando as pastas pai. Retorna `false` com o motivo em `error` se não conseguir criar a pasta ou escrever o arquivo. |

## [`Animacion/GrafoAnimacion.cpp`](../../FunshiEngineGL/src/Animacion/GrafoAnimacion.cpp)

### Funções livres e internas

| Função | Descrição |
|---|---|
| `const char * tipoParamATexto(TipoParametroAnimacion t)` | Retorna o nome textual de um `TipoParametroAnimacion` (`"bool"`, `"int"`, `"float"` ou `"trigger"`) para serializar. |
| `TipoParametroAnimacion tipoParamDesdeTexto(const std::string & s)` | Converte um texto em `TipoParametroAnimacion`; qualquer valor não reconhecido retorna `Bool`. |
| `const char * tipoEstadoATexto(TipoEstadoAnimacion t)` | Retorna o nome textual de um `TipoEstadoAnimacion` (`"sprite2d"`, `"transform"` ou `"esqueletico"`) para serializar. |
| `TipoEstadoAnimacion tipoEstadoDesdeTexto(const std::string & s)` | Converte um texto em `TipoEstadoAnimacion`; qualquer valor não reconhecido retorna `Sprite2D`. |
| `const char * operadorATexto(OperadorCondicionAnim op)` | Retorna o texto de um `OperadorCondicionAnim` para serializar (`"es_true"`, `"es_false"`, `"=="`, `"!="`, `">"`, `">="`, `"<"`, `"<="` ou `"disparado"`). |
| `OperadorCondicionAnim operadorDesdeTexto(const std::string & s)` | Converte um texto em `OperadorCondicionAnim`; qualquer valor não reconhecido retorna `EsTrue`. |
