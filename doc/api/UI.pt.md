# Referência da API — UI

[Español](UI.md) · [English](UI.en.md) · **Português** · [Русский](UI.ru.md) · [Deutsch](UI.de.md) · [日本語](UI.ja.md)

Interface de jogo nativa (HUD) em lógica pura, sem dependências gráficas: tipos de widgets, tela com layout por âncoras, layout e edição de elementos de Canvas, e sistema de interação com vários ponteiros. Inclui também o runtime que constrói telas a partir de interfaces escritas em Kotlin.

Cada arquivo de `FunshiEngineGL/src/` aparece com suas classes, structs, uniões e enums; abaixo de cada tipo, uma tabela com todas as suas funções membro. As funções que não pertencem a um tipo (livres, de um namespace ou internas do arquivo) são listadas no final de cada arquivo.

## [`UI/EdicionRectUI.h`](../../FunshiEngineGL/src/UI/EdicionRectUI.h)

### `struct MarcoPantallaUI`

Quadro onde uma tela de jogo é exibida dentro de uma vista do editor: canto superior esquerdo (`x`, `y`) e escala de pixels de tela para pixels de vista.

### `struct LadosAsaUI`

Bordas que uma alça de redimensionamento arrasta em cada eixo: -1 a borda inicial (esquerda ou superior), 1 a final e 0 nenhuma.

### Funções livres e internas

| Função | Descrição |
|---|---|
| `MarcoPantallaUI encuadrarPantalla(const RectUI & vista,float anchoPantalla,float altoPantalla,float margen)` | Retorna o maior quadro que mostra uma tela de `anchoPantalla` por `altoPantalla` dentro da vista, conservando a proporção, centralizado e com `margen` pixels ao redor; com dimensões não positivas retorna o canto da vista com escala 1. |
| `GeometriaUI moverRectUI(const GeometriaUI & inicial,float dx,float dy,float escala)` | Retorna a geometria inicial com a posição deslocada em `dx`, `dy` pixels de tela convertidos em pixels de referência por meio da escala; ignora deltas não finitos. |
| `GeometriaUI redimensionarRectUI(const GeometriaUI & inicial,const RectUI & rectInicial,LadosAsaUI lados,float dx,float dy,float escala,float minimo=1.0f)` | Retorna a geometria resultante de arrastar as bordas da alça em `dx`, `dy` pixels a partir do estado inicial, mantendo parada a borda oposta e sem que o lado desça abaixo de `minimo` pixels. |
| `GeometriaUI moverPivoteUI(const GeometriaUI & inicial,const RectUI & rectInicial,const RectUI & padre,float px,float py,float escala)` | Retorna a geometria com o pivô levado ao ponto de tela (`px`, `py`), limitado dentro do retângulo, e a posição ajustada para que o retângulo não se mova. |

## [`UI/EdicionRectUI.cpp`](../../FunshiEngineGL/src/UI/EdicionRectUI.cpp)

### Funções livres e internas

| Função | Descrição |
|---|---|
| `float valida(float escala)` | Retorna a escala recebida se for finita e positiva, ou 1 caso contrário. |
| `float fraccion(float v)` | Retorna o valor limitado a [0, 1], ou 0 se não for finito. |
| `void redimensionarEje(float largoInicial,int lado,float delta,float escala,float minimo,float pivote,float * tamano,float * posicion)` | Aplica em um eixo o arraste da borda indicada por `lado` (-1 início, 1 fim): soma ao tamanho o crescimento em pixels de referência sem descer abaixo do mínimo e desloca a posição de acordo com o pivô para que a borda oposta fique parada; não faz nada se `lado` for 0 ou se o delta não for finito. |
| `void pivoteEje(float inicio,float largo,float padreInicio,float padreLargo,float anclaMin,float anclaMax,float punto,float escala,float * pivote,float * posicion)` | Calcula em um eixo o pivô (fração limitada do ponto dentro do retângulo) e a posição que mantém o início do retângulo em seu lugar com esse pivô e as âncoras do pai; não faz nada se o comprimento for 0 ou se o ponto não for finito. |

## [`UI/EntradaUI.h`](../../FunshiEngineGL/src/UI/EntradaUI.h)

### `struct PunteroUI`

Ponteiro individual (mouse ou dedo) em pixels de tela: id, posição, se permanece pressionado e se foi pressionado neste quadro.

### `struct EntradaUI`

Entrada de ponteiros de um quadro consumida por `SistemaUI`: posição, botão esquerdo mantido e borda de clique de um ponteiro único, além de uma lista opcional de ponteiros simultâneos; se a lista não for vazia, apenas a lista é avaliada.

## [`UI/EstiloWidgetUI.h`](../../FunshiEngineGL/src/UI/EstiloWidgetUI.h)

### Funções livres e internas

| Função | Descrição |
|---|---|
| `inline ColorUI fondoBoton(const WidgetUI & widget,bool sobre,bool pulsado)` | Retorna a cor de fundo de um botão de acordo com seu estado: esmaecida a 60 % se não for interativo, `colorPulsado` ou `colorSobre` se usar cores de estado, ou a cor clareada em 0.25 quando o mouse estiver por cima. |

## [`UI/KotlinUI/MotorInterfazKotlin.h`](../../FunshiEngineGL/src/UI/KotlinUI/MotorInterfazKotlin.h)

### Funções livres e internas

| Função | Descrição |
|---|---|
| `bool sincronizarCapa(CapaInterfaz & capa,EstadoInterfazCompartido & estadoCompartido,float anchoPantalla,float altoPantalla)` | Para uma camada do tipo Kotlin, carrega ou recarrega a instância se ela não existir ou se o código-fonte mudou, chama `sincronizarSiSucio` com o tamanho da tela e o estado compartilhado em JSON, aplica os widgets retornados à tela nativa da camada e coleta as alterações de estado. Retorna `false` se a camada não for Kotlin, não carregar, lançar uma exceção ou se o motor não tiver suporte a JVM. |
| `bool despacharEvento(CapaInterfaz & capa,EstadoInterfazCompartido & estadoCompartido,const std::string & idWidget,const std::string & tipoEvento)` | Entrega à instância Kotlin da camada o evento `tipoEvento` do widget `idWidget` e coleta as mudanças de estado. Retorna `true` se a interface o tratou, e `false` se não houver instância, o id estiver vazio, uma exceção tiver sido lançada ou não houver suporte à JVM. |
| `void destruirInstancia(std::uint64_t handle)` | Libera as referências JNI da instância com esse handle e a remove do registro; não faz nada com handle 0, desconhecido ou sem suporte à JVM. |
| `void limpiarTodas()` | Libera todas as instâncias Kotlin UI registradas e esvazia o registro. |

## [`UI/KotlinUI/MotorInterfazKotlin.cpp`](../../FunshiEngineGL/src/UI/KotlinUI/MotorInterfazKotlin.cpp)

### `struct MotorInterfazKotlin::(anônimo)::InstanciaKotlinUI`

Instância carregada de uma interface Kotlin na JVM: referências globais ao objeto, a seu carregador e a sua classe, os ids dos métodos `sincronizarSiSucio`, `despacharEvento` e `extraerCambiosEstadoJson`, e o caminho, a data de modificação e o nome da classe do fonte.

### Funções livres e internas

| Função | Descrição |
|---|---|
| `bool aplicarJsonWidgetsALienzo(const std::string & jsonWidgets,LienzoUI & lienzo)` | Interpreta um array JSON de widgets (id, tipo de 0 a 3, âncora, posição, tamanho, cores, texto, textura resolvida contra os assets, tamanho do texto, visibilidade, alinhamento e quebra de linha) e substitui a tela por eles. Retorna `false` se o JSON não for um array ou não puder ser interpretado. |
| `std::unordered_map<std::uint64_t,InstanciaKotlinUI> & instancias()` | Retorna o mapa estático de instâncias Kotlin UI indexadas por handle. |
| `std::atomic<std::uint64_t> & siguienteHandle()` | Retorna o contador atômico estático de handles de instância, que começa em 1. |
| `std::string mtimeDe(const std::string & ruta)` | Retorna como texto a data da última modificação do arquivo, ou string vazia se não for possível lê-la. |
| `std::string leerLog(const std::string & ruta)` | Retorna o conteúdo completo do arquivo de texto indicado. |
| `void liberarInstanciaInterna(InstanciaKotlinUI & inst)` | Remove as referências globais JNI do objeto, do carregador e da classe da instância, se houver ambiente JNI, e a deixa vazia. |
| `bool compilarYCargarInterfaz(CapaInterfaz & capa)` | Compila com `kotlinc` o arquivo Kotlin da camada se seu `.class` faltar ou for mais antigo que o código-fonte, inicia a JVM, carrega a classe com o `Cargador`, verifica se ela herda de `InterfazKotlin`, instancia-a e a registra com um novo handle (destruindo a instância anterior da camada). Retorna `false` e deixa o motivo em `errorKotlinRuntime` diante de qualquer problema. |
| `void drenarCambiosEstado(JNIEnv * env,const InstanciaKotlinUI & inst,EstadoInterfazCompartido & estado)` | Chama `extraerCambiosEstadoJson` da instância e, se retornar texto, aplica-o ao estado compartilhado; descarta as exceções do Java. |

## [`UI/LayoutCanvas.h`](../../FunshiEngineGL/src/UI/LayoutCanvas.h)

### `struct GeometriaUI`

Geometria de um elemento de Canvas em relação ao retângulo de seu pai: âncoras mínima e máxima (frações de 0 a 1), pivô, posição do pivô e tamanho em pixels da resolução de referência; com âncoras diferentes em um eixo, o elemento se estica e o tamanho é somado ao trecho.

### `enum ModoEscaladoUI`

Modo como um Canvas adapta sua resolução de referência à tela: `PixelesConstantes` (fator fixo) ou `EscalarConPantalla` (acompanha o tamanho da tela).

### `struct EscaladoCanvas`

Parâmetros de escala de um Canvas: modo, resolução de referência (1920x1080 por padrão), mescla entre acompanhar a largura ou a altura e fator fixo.

| Função | Descrição |
|---|---|
| `float factor(float anchoPantalla,float altoPantalla) const` | Retorna o fator que converte pixels de referência em pixels de tela: o fator fixo no modo constante, ou a interpolação logarítmica segundo `mezcla` entre as razões de largura e altura em relação à referência. Retorna 1 diante de valores inválidos. |

### Funções livres e internas

| Função | Descrição |
|---|---|
| `RectUI resolverRectUI(const GeometriaUI & geometria,const RectUI & padre,float escala)` | Retorna o retângulo na tela do elemento dentro de `padre`, convertendo pixels de referência com `escala` (1 se não for positiva ou finita); largura e altura nunca ficam negativas. |

## [`UI/LayoutCanvas.cpp`](../../FunshiEngineGL/src/UI/LayoutCanvas.cpp)

### Funções livres e internas

| Função | Descrição |
|---|---|
| `float finito(float v,float porDefecto)` | Retorna `v` se for um número finito; se for NaN ou infinito, retorna `porDefecto`. |
| `float fraccion(float v)` | Retorna `v` limitado ao intervalo [0, 1]; os valores não finitos são tratados como 0. |
| `void resolverEje(float padreInicio,float padreLargo,float anclaMin,float anclaMax,float pivote,float posicion,float tamano,float escala,float * inicio,float * largo)` | Calcula em um eixo o início e o comprimento de um elemento: o comprimento é o trecho entre âncoras mais o tamanho escalado (nunca negativo) e o início é o ponto de referência do pivô sobre esse trecho mais a posição escalada menos a fração de pivô do comprimento. |

## [`UI/LienzoUI.h`](../../FunshiEngineGL/src/UI/LienzoUI.h)

### `class LienzoUI`

Tela da interface de jogo nativa: a lista ordenada de `WidgetUI` (o último é desenhado por cima) e os retângulos de tela calculados para cada um. Recalcula o layout apenas quando o tamanho da tela ou a lista mudam; a lista possui um número de revisão.

| Função | Descrição |
|---|---|
| `static RectUI colocar(AnclaUI ancla,const Vec2UI & desplazamiento,const Vec2UI & tamano,float anchoPantalla,float altoPantalla)` | Retorna o retângulo de um widget: o ponto de ancoragem é a fração da tela correspondente à âncora, soma-se o deslocamento e o widget é alinhado subtraindo a mesma fração de seu tamanho. |
| `std::vector<WidgetUI> & widgets()` | Retorna a lista de widgets com acesso de escrita; as modificações por esta via não incrementam a revisão. |
| `const std::vector<WidgetUI> & widgets() const` | Retorna a lista de widgets em modo somente leitura. |
| `std::size_t agregar(WidgetUI widget)` | Adiciona o widget ao final da lista, incrementa a revisão e retorna seu índice. |
| `bool quitar(std::size_t indice)` | Remove o widget do índice e incrementa a revisão. Retorna `false` se o índice não existir. |
| `bool mover(std::size_t desde,std::size_t hasta)` | Move o widget de `desde` para a posição `hasta` na ordem de empilhamento e incrementa a revisão. Retorna `false` se algum índice não existir e `true` sem alterações se forem iguais. |
| `bool actualizar(std::size_t indice,const WidgetUI & widget)` | Substitui o widget do índice e incrementa a revisão. Retorna `false` se o índice não existir. |
| `std::size_t indiceDe(const std::string & id) const` | Retorna o índice do primeiro widget com esse id, ou `kNoEncontrado` se o id for vazio ou não existir. |
| `bool existe(const std::string & id) const` | Retorna `true` se houver um widget com esse id. |
| `std::string textoDe(const std::string & id) const` | Retorna uma cópia do texto do widget com esse id, ou string vazia se não existir. |
| `bool visibleDe(const std::string & id) const` | Retorna `true` se o widget com esse id existir e estiver visível. |
| `const std::vector<RectUI> & layout(float anchoPantalla,float altoPantalla)` | Calcula com `colocar` o retângulo de cada widget para a tela fornecida e os retorna na ordem da lista; reutiliza o resultado anterior se nem o tamanho nem a revisão mudaram. |
| `const std::vector<RectUI> & rectangulos() const` | Retorna os retângulos do último layout calculado, sem recalcular. |
| `std::size_t revision() const` | Retorna o número de revisão da lista, que muda a cada modificação feita pelos métodos da tela. |

## [`UI/LienzoUI.cpp`](../../FunshiEngineGL/src/UI/LienzoUI.cpp)

### `struct (anônimo)::AnclajeUI`

Frações horizontal e vertical da tela que correspondem a um `AnclaUI`, usadas também como o ponto do widget que se alinha à âncora.

### Funções livres e internas

| Função | Descrição |
|---|---|
| `AnclajeUI anclajeDe(AnclaUI ancla)` | Retorna as frações (0, 0.5 ou 1 por eixo) que correspondem a cada uma das nove posições de `AnclaUI`; diante de um valor desconhecido, retorna (0, 0). |

## [`UI/SistemaUI.h`](../../FunshiEngineGL/src/UI/SistemaUI.h)

### `class SistemaUI`

Estado de interação dos widgets de um `LienzoUI` a cada quadro: qual widget tem um ponteiro em cima, qual permanece pressionado ou recebeu o clique, e os valores de controles deslizantes, caixas de seleção e listas suspensas. Suporta vários ponteiros simultâneos, indica quais ponteiros cobriu para passar o restante às camadas inferiores e não depende de OpenGL nem de ImGui.

| Função | Descrição |
|---|---|
| `void actualizar(const LienzoUI & lienzo,const EntradaUI & entrada)` | Reinicia o estado por widget a partir dos valores da tela e avalia cada ponteiro (ou o ponteiro único): mantém a captura do controle deslizante em arraste, dá prioridade à lista da lista suspensa aberta e faz o hit-test de cima para baixo, atualizando destaque, pressionamento, clique, valor do controle deslizante, caixa de seleção e abertura de listas suspensas. A tela deve ter o layout calculado. |
| `bool valorCambio(const std::string & id) const` | Retorna `true` se o valor do controle com esse id mudou por interação neste quadro. |
| `float valorActual(const std::string & id,float porDefecto=0.0f) const` | Retorna o valor atual do controle com esse id, ou `porDefecto` se não existir. |
| `bool marcadoActual(const std::string & id,bool porDefecto=false) const` | Retorna se a caixa de seleção com esse id fica marcada, ou `porDefecto` se não existir. |
| `int indiceSeleccionadoActual(const std::string & id,int porDefecto=0) const` | Retorna o índice selecionado da lista suspensa com esse id, ou `porDefecto` se não existir. |
| `bool desplegableAbierto(const std::string & id) const` | Retorna `true` se o menu suspenso com esse id estiver aberto. |
| `bool desplegableAbiertoIndice(std::size_t indice) const` | Retorna `true` se o menu suspenso do índice estiver aberto; `false` se o índice não existir. |
| `int opcionSobreIndice(std::size_t indice) const` | Retorna o índice da opção com o ponteiro em cima na lista suspensa do índice, ou -1 se não houver nenhuma ou se o índice não existir. |
| `float valorDeslizadorIndice(std::size_t indice,float respaldo) const` | Retorna o valor do controle deslizante do índice, ou `respaldo` se o índice não existir. |
| `bool marcadoCasillaIndice(std::size_t indice,bool respaldo) const` | Retorna se a caixa de seleção do índice fica marcada, ou `respaldo` se o índice não existir. |
| `int seleccionDesplegableIndice(std::size_t indice,int respaldo) const` | Retorna o índice selecionado do menu suspenso do índice, ou `respaldo` se o índice não existir. |
| `bool estaSobre(const std::string & id) const` | Retorna `true` se um ponteiro estiver sobre o widget com esse id. |
| `bool sobreIndice(std::size_t indice) const` | Retorna `true` se um ponteiro se encontrar sobre o widget do índice; `false` se o índice não existir. |
| `bool estaPulsado(const std::string & id) const` | Retorna `true` se o widget com esse id estiver sendo mantido pressionado. |
| `bool pulsadoIndice(std::size_t indice) const` | Retorna `true` se o widget do índice se mantém pressionado; `false` se o índice não existir. |
| `bool hayAlgunPulsado() const` | Retorna `true` se algum widget da tela é mantido pressionado por um ponteiro. |
| `bool fuePulsado(const std::string & id) const` | Retorna `true` se o widget com esse id recebeu o clique no quadro atual. |
| `bool hayInteractivoSobre() const` | Retorna `true` se algum ponteiro se encontra sobre um widget interativo. |
| `bool ratonTapado() const` | Retorna `true` se algum ponteiro se encontra sobre um widget interativo ou sobre um que bloqueia o mouse, de modo que o jogo não deve usar esse clique. |
| `const std::string & interactivoSobre() const` | Retorna o id do primeiro widget interativo com um ponteiro em cima, ou string vazia se não houver. |
| `std::string idPulsado() const` | Retorna o id do primeiro widget que recebeu o clique no quadro atual, ou string vazia se nenhum. |
| `std::vector<std::string> idsPulsados() const` | Retorna os ids de todos os widgets que receberam o clique no quadro atual. |
| `EntradaUI filtrarNoTapados(const EntradaUI & entrada) const` | Retorna uma cópia da entrada sem os ponteiros que este sistema cobriu na última `actualizar`; com ponteiro único, retorna uma entrada fora da tela e sem pressionamento se estava coberto, ou a entrada sem alterações caso contrário. |
| `void limpiarClics()` | Apaga em todos os widgets as bordas de clique e de mudança de valor do quadro atual. |
| `std::size_t indiceDeEstado(const std::string & id) const` | Retorna a posição do widget com esse id de acordo com os ids do último `actualizar`, ou `LienzoUI::kNoEncontrado` se o id for vazio ou não existir. |

### `struct SistemaUI::Estado`

Estado de interação de um widget, na mesma posição que na lista da tela: destaque, pressionamento, clique e alteração de valor no quadro, valor, marcado, índice selecionado, se a lista suspensa se encontra aberta e a opção com o ponteiro em cima.

## [`UI/SistemaUI.cpp`](../../FunshiEngineGL/src/UI/SistemaUI.cpp)

### Funções livres e internas

| Função | Descrição |
|---|---|
| `float cuantizarValor(float valor,float vmin,float vmax,float paso)` | Limita o valor ao intervalo [`vmin`, `vmax`] (trocando-os se estiverem invertidos) e, se `paso` for positivo, arredonda-o para o múltiplo do passo mais próximo a partir do mínimo. |
| `float altoItemDesplegable(const RectUI & rect)` | Retorna a altura de cada opção de uma lista suspensa: a altura do widget com um mínimo de 24 pixels. |
| `RectUI rectOpcionDesplegable(const RectUI & rect,std::size_t idx)` | Retorna o retângulo da opção `idx` da lista de uma lista suspensa, empilhada abaixo do widget. |

## [`UI/TiposUI.h`](../../FunshiEngineGL/src/UI/TiposUI.h)

### `enum TipoWidgetUI`

Tipo de widget do HUD nativo, com valor numérico serializado: `Panel`, `Etiqueta`, `Imagen`, `Boton`, `Deslizador`, `Casilla` e `Desplegable`.

### `enum AnclaUI`

Ponto da tela ao qual um widget é ancorado, entre nove posições (três linhas por três colunas, de `ArribaIzquierda` a `AbajoDerecha`), com valor numérico serializado.

### `enum AlineacionTextoUI`

Alinhamento horizontal do texto dentro de um widget: `Izquierda`, `Centro` ou `Derecha`.

### `struct Vec2UI`

Vetor de dois componentes em pixels usado pelo módulo de interface nativa.

### `struct ColorUI`

Cor RGBA com componentes de 0 a 1 (branco opaco por padrão).

### `struct RectUI`

Retângulo em pixels de tela definido por seu canto superior esquerdo, largura e altura.

| Função | Descrição |
|---|---|
| `bool contiene(float px,float py) const` | Retorna `true` se o ponto estiver dentro do retângulo, bordas incluídas. |

### Funções livres e internas

| Função | Descrição |
|---|---|
| `inline bool widgetEsInteractivo(TipoWidgetUI tipo)` | Retorna `true` para os tipos que recebem clique ou arrasto: `Boton`, `Deslizador`, `Casilla` e `Desplegable`. |

## [`UI/WidgetUI.h`](../../FunshiEngineGL/src/UI/WidgetUI.h)

### `struct WidgetUI`

Dados simples de um widget do HUD que são serializados e desenhados: id para scripts, tipo, âncora, deslocamento e tamanho, cores, texto e seu formato, textura, visibilidade, bloqueio do mouse e interatividade, cores de estado e os campos próprios de controle deslizante, caixa de seleção e lista suspensa.
