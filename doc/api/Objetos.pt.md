# Referência da API — Objetos

[Español](Objetos.md) · [English](Objetos.en.md) · **Português** · [Русский](Objetos.ru.md) · [Deutsch](Objetos.de.md) · [日本語](Objetos.ja.md)

Objetos de cena do motor: `GameObject` e suas variantes, seu identificador de runtime, nomes únicos e registro de tags. Inclui a cópia profunda de objetos e componentes por meio de sua serialização binária, a área de transferência de componentes, e os prefabs com sua biblioteca, que salvam e reinstanciam subárvores de objetos.

Cada arquivo de `FunshiEngineGL/src/` aparece com suas classes, structs, uniões e enums; abaixo de cada tipo, uma tabela com todas as suas funções membro. As funções que não pertencem a um tipo (livres, de um namespace ou internas do arquivo) são listadas no final de cada arquivo.

## Arquivos da raiz de `Objetos/`

### [`Objetos/ClonadorObjetos.h`](../../FunshiEngineGL/src/Objetos/ClonadorObjetos.h)

#### `class ClonadorObjetos`

Utilitário estático de cópia profunda de objetos e componentes por meio do ciclo de serialização e desserialização binária de cada componente. Não insere nada na cena: retorna as cópias com seu pai de destino para que o chamador as insira.

| Função | Descrição |
|---|---|
| `static std::vector<std::pair<std::unique_ptr<GameObject>,GameObject * >> clonar(GameObject * original,GameObject * padre,std::vector<std::string> tomados)` | Clona `original` e toda a sua subárvore, e retorna em pré-ordem pares (cópia, pai de destino), onde a raiz fica pendurada em `padre`. `tomados` são os nomes ocupados, aos quais se somam os atribuídos para que cada cópia tenha um nome único; retorna um vetor vazio se `original` for nulo. |
| `static std::unique_ptr<Component> clonarComponente(Component * origen,GameObject & destino)` | Clona um único componente para `destino` sem adicioná-lo ao objeto. Retorna `nullptr` se o componente for um `Transform`, se seu tipo não tiver fábrica ou se a desserialização falhar. |
| `static std::string nombreLibre(const std::string & base,std::vector<std::string> & tomados)` | Retorna `base` se não constar em `tomados`, ou a primeira variante livre `base 1`, `base 2` etc., e a adiciona a `tomados`. Retorna uma string vazia se `base` for vazio. |

### [`Objetos/ClonadorObjetos.cpp`](../../FunshiEngineGL/src/Objetos/ClonadorObjetos.cpp)

#### Funções livres e internas

| Função | Descrição |
|---|---|
| `std::unique_ptr<Component> clonarComponenteInterno(Component * origen,GameObject & destino,bool permitirTransform)` | Clona um componente escrevendo sua serialização binária em memória e lendo-a em um novo componente criado com `ComponentFactory` para `destino`. Um `Transform` é omitido, a menos que `permitirTransform` seja `true`, caso em que os dados são carregados sobre o `Transform` existente e é retornado `nullptr`; também retorna `nullptr` se o tipo não tiver fábrica ou a leitura falhar. |
| `bool copiarComponente(GameObject * destino,Component * origen)` | Copia um componente para o objeto de destino: para `Transform` sobrescreve o existente e para os demais adiciona o clone ao objeto. Retorna `false` se algum ponteiro for nulo ou se não foi possível cloná-lo. |
| `void clonarNodo(GameObject * original,GameObject * padre,std::vector<std::string> & tomados,std::vector<std::pair<std::unique_ptr<GameObject>,GameObject * >> & salida)` | Cria uma cópia de `original` com seu rótulo, estado, um nome livre e cópias de seus componentes, adiciona-a a `salida` junto com `padre` e repete recursivamente para cada filho `GameObject`, com a cópia como pai. |

### [`Objetos/GameObject.h`](../../FunshiEngineGL/src/Objetos/GameObject.h)

#### `class GameObject`

Objeto de jogo da cena: uma `Entity` com componentes e hierarquia de filhos à qual acrescenta identificador, nome de até 255 bytes, estado ativo, tamanho, tag, indicador de alterações não salvas e um `ObjetoHandle` de runtime único. Serializa seus atributos próprios no binário da cena, atualiza a cada quadro seus scripts e componentes, e é comparado com outros objetos pela distância de sua posição.

| Função | Descrição |
|---|---|
| `explicit GameObject(Entity * origin)` | Cria o objeto como filho da entidade `origin`, atribui a ele um novo handle de runtime e registra sua tag `Untagged`. |
| `GameObject()` | Cria o objeto sem pai, atribui a ele um novo handle de runtime e registra sua tag `Untagged`. |
| `const char * getName() const` | Retorna o nome do objeto como string terminada em nulo. |
| `bool setName(std::string_view nuevoNombre)` | Copia `nuevoNombre` no buffer de nome; se não couber em 255 bytes, trunca-o, informa pela saída de erro e retorna `false`. |
| `int compareTo(GameObject * other) override` | Compara os objetos pela distância de suas posições à origem: retorna -1 se este estiver mais perto, 1 se estiver mais longe e 0 se forem iguais ou se algum não tiver `Transform`. |
| `float distanciaA(GameObject * other)` | Retorna a distância euclidiana entre as posições de ambos os objetos, ou `FLT_MAX` se algum não tiver `Transform`. |
| `void setId(int id)` | Atribui o identificador do objeto. |
| `void setState(bool state)` | Ativa ou desativa o objeto. |
| `void setTam(int tam)` | Atribui o valor de tamanho do objeto. |
| `void setColor(color cor)` | Atribui a cor ao componente `Color` do objeto, se ele o tiver. |
| `const float * getColor(float * & arr,int tam)` | Retorna o vetor de cor do componente `Color`; os parâmetros não são usados e o objeto deve ter esse componente. |
| `~GameObject() = default` | Destrutor padrão. |
| `Color * getColor()` | Retorna o componente `Color` do objeto, ou `nullptr` se não o tiver. |
| `int getId()` | Retorna o identificador do objeto. |
| `bool getState()` | Retorna o estado ativo próprio do objeto. |
| `bool estaActivoEnJerarquia() const` | Retorna `true` se o objeto e todos os seus ancestrais `GameObject` estiverem ativos, percorrendo até 256 níveis. |
| `int getTam()` | Retorna o valor de tamanho do objeto. |
| `const std::string & getTag() const` | Retorna a tag do objeto. |
| `void setTag(std::string tag)` | Atribui a tag (`Untagged` se estiver vazia), incrementa o contador global de revisão se ela mudou e a registra em `TagRegistry`. |
| `static std::uint64_t revisionEtiquetas()` | Retorna o contador global que aumenta cada vez que a tag de qualquer `GameObject` muda. |
| `ObjetoHandle getHandle() const` | Retorna o handle de runtime do objeto. |
| `bool isDirty() const` | Retorna `true` se o objeto tem alterações não salvas. |
| `void setDirty(bool sucio)` | Marca ou desmarca o objeto como modificado desde o último salvamento. |
| `std::uint32_t serializeFlags() const override` | Retorna a flag de nome estendido se o nome ultrapassar 24 bytes, ou 0 caso contrário. |
| `void serializeLocalAtributes() override` | Escreve no binário o estado, o identificador, o tamanho e o nome truncado em 24 bytes, em seguida os componentes, o bloco de tag `TAG1` e, se o nome for mais longo, o bloco `NAM1` com o nome completo. |
| `void deserializeLocalAtributes() override` | Lê do binário o estado, o identificador, o tamanho, o nome curto e os componentes; depois lê o rótulo `TAG1`, se existir (marca falha no fluxo se for inválido), e, no formato 2 ou superior, o nome completo do bloco `NAM1`. |
| `virtual void update(float deltaTime)` | Se o objeto estiver ativo na hierarquia, sincroniza o `RigidBody` a partir da física e percorre os componentes chamando `actualizar` nos scripts e `onUpdate` em todos. |
| `bool saveEntity(std::string filename) override` | Serializa o objeto no arquivo `ObjectN<id>.db` dentro da pasta `filename`. Retorna `false` se não foi possível abrir ou escrever. |
| `bool loadEntity(std::string filename) override` | Lê o objeto a partir do arquivo `ObjectN<id>.db` da pasta `filename`. Retorna `false` se o arquivo não pôde ser aberto. |
| `bool saveEntity(std::ostream & salida)` | Escreve em `salida` os mesmos bytes que `saveEntity(filename)` deixa em `ObjectN<id>.db`. Retorna `false` se o fluxo não estiver em bom estado no início ou terminar em falha. |
| `bool loadEntity(std::istream & entrada)` | Lê o objeto de `entrada` da mesma forma que `loadEntity(filename)` de seu arquivo. Retorna `false` se o fluxo não estiver em bom estado no início. |

### [`Objetos/GameObject.cpp`](../../FunshiEngineGL/src/Objetos/GameObject.cpp)

#### Funções livres e internas

| Função | Descrição |
|---|---|
| `std::size_t longitudSeguraNombre(const char * buf,std::size_t capacidad)` | Retorna o comprimento do nome armazenado em um buffer de tamanho fixo até o primeiro caractere nulo, ou `capacidad - 1` se não o encontrar. |
| `ObjetoHandle asignarHandleRuntime()` | Retorna um novo `ObjetoHandle` obtido de um contador atômico global que começa em 1. |
| `std::uint64_t & contadorRevisionEtiquetas()` | Retorna uma referência ao contador estático de revisão de rótulos, que começa em 1. |

### [`Objetos/GameObjectFactory.h`](../../FunshiEngineGL/src/Objetos/GameObjectFactory.h)

#### `class GameObjectFactory`

Fábrica estática de objetos de cena que cria `SimpleObject` com um nome que não se repete na árvore de cena indicada.

| Função | Descrição |
|---|---|
| `static std::unique_ptr<GameObject> createSimpleObject(const GameObject * raiz=nullptr)` | Cria um `SimpleObject` com o nome padrão `Objeto N`, escolhendo o primeiro número livre na árvore de `raiz`. |
| `static std::unique_ptr<GameObject> createSimpleObject(const GameObject * raiz,const std::string & nombre)` | Cria um `SimpleObject` com `nombre`; se estiver em uso na árvore de `raiz`, acrescenta um sufixo numérico a partir de 2, e se estiver vazio usa o nome padrão `Objeto N`. |
| `static std::unique_ptr<GameObject> createSimpleObjectSinNombre(const GameObject * raiz)` | Cria um `SimpleObject` sem nome, para quem o nomeia em seguida, e avança o contador de `Objeto N` igual a `createSimpleObject(raiz)`, assim os nomes padrão posteriores não mudam. |

### [`Objetos/NombreUnico.h`](../../FunshiEngineGL/src/Objetos/NombreUnico.h)

#### `struct NombresUnicos::SufijosEnUso`

Quais nomes da forma `base` e `base N` estão tomados: se a base sozinha está em uso e os números N em uso.

| Função | Descrição |
|---|---|
| `void anotar(const char * nombre,const std::string & baseBuscada)` | Marca a base como tomada se `nombre` é igual a `baseBuscada`, ou acrescenta seu número se `nombre` é `baseBuscada N`; ignora nomes vazios. |
| `int primerLibreDesde(int desde)` | Ordena os números em uso e devolve o primeiro N maior ou igual a `desde` cujo `base N` está livre. |

#### Funções livres e internas

| Função | Descrição |
|---|---|
| `inline void recolectar(const GameObject * nodo,std::vector<std::string> & nombres)` | Adiciona a `nombres` os nomes não vazios de `nodo` e de sua subárvore completa. |
| `inline std::vector<std::string> enUso(const GameObject * raiz)` | Retorna todos os nomes não vazios da árvore de `raiz`, que pode ser nula. |
| `inline std::string porDefecto(const std::string & base,int & contador,const GameObject * raiz)` | Retorna o primeiro nome `base N` que não esteja em uso na árvore de `raiz`, começando a testar a partir de `contador`, e atualiza `contador` com o número escolhido. |
| `inline bool sufijoNumerico(const char * nombre,const std::string & base,int & sufijo)` | Devolve `true` se `nombre` é exatamente `base`, um espaço e um número maior ou igual a 1 escrito como `std::to_string` o escreve (sem sinal nem zeros à esquerda), e deixa esse número em `sufijo`. |
| `inline void anotarSubarbol(const GameObject * nodo,const std::string & base,SufijosEnUso & uso)` | Anota em `uso` os nomes de `nodo` e de toda a sua subárvore que são `base` ou `base N`, sem copiá-los. |
| `inline void avanzarContador(const std::string & base,int & contador,const GameObject * raiz)` | Deixa `contador` no mesmo valor que `porDefecto(base, contador, raiz)`, o primeiro `base N` livre a partir de `contador`, sem montar o nome nem copiar os da árvore. |

### [`Objetos/ObjetoEscena.h`](../../FunshiEngineGL/src/Objetos/ObjetoEscena.h)

#### `class ObjetoEscena`

Objeto raiz estrutural de cada cena: um `SimpleObject` chamado `Scene` do qual pendem todas as entidades da cena e que nasce com um componente `PropiedadesEscena`.

| Função | Descrição |
|---|---|
| `void init()` | Atribui o nome `Scene` e adiciona um componente `PropiedadesEscena`. |
| `explicit ObjetoEscena(Entity * origin)` | Cria o objeto raiz como filho de `origin` e o inicializa com `init`. |
| `ObjetoEscena()` | Cria o objeto raiz sem pai e o inicializa com `init`. |

### [`Objetos/ObjetoHandle.h`](../../FunshiEngineGL/src/Objetos/ObjetoHandle.h)

#### `struct ObjetoHandle`

Identificador de runtime imutável e crescente de um `GameObject`; não é serializado nem reutilizado. O valor 0 representa um handle inválido.

| Função | Descrição |
|---|---|
| `bool valido() const` | Retorna `true` se o valor do handle for diferente de 0. |
| `explicit operator bool() const` | Conversão explícita para `bool`: `true` se o handle for válido. |
| `bool operator ==(const ObjetoHandle & otro) const` | Retorna `true` se ambos os handles têm o mesmo valor. |
| `bool operator !=(const ObjetoHandle & otro) const` | Retorna `true` se os handles têm valores diferentes. |

### [`Objetos/PortapapelesComponente.h`](../../FunshiEngineGL/src/Objetos/PortapapelesComponente.h)

#### `class PortapapelesComponente`

Área de transferência global em memória para copiar e colar componentes entre objetos ou cenas: guarda o tipo canônico e uma cópia binária serializada, sem reter ponteiros para o componente de origem. Permite colar como novo componente respeitando as regras do catálogo ou sobrescrever os valores de um existente do mesmo tipo.

| Função | Descrição |
|---|---|
| `static PortapapelesComponente & instancia()` | Retorna a instância única da área de transferência. |
| `bool copiar(Component & componente)` | Salva o tipo canônico e a serialização binária do componente. Retorna `false` se o tipo for exclusivo da raiz ou se a serialização falhar ou ficar vazia. |
| `bool tieneDatos() const` | Retorna `true` se houver um tipo e dados copiados. |
| `const std::string & tipo() const` | Retorna o tipo canônico do componente copiado. |
| `const std::vector<char> & bytes() const` | Retorna os bytes da serialização copiada. |
| `void limpiar()` | Esvazia o tipo e os dados da área de transferência. |
| `static bool capturarBytes(Component & componente,std::vector<char> & salida)` | Serializa o componente em `salida`; retorna `false` se falhar ou se o resultado ficar vazio. |
| `static bool aplicarBytes(Component & componente,GameObject & destino,const std::vector<char> & datos)` | Carrega `datos` no componente e chama `onLoaded` com `destino`; se for um collider, preserva o `Transform` do objeto de destino. Retorna `false` se os dados forem vazios ou se a leitura falhar. |
| `bool puedePegarComoNuevo(const GameObject & destino) const` | Retorna `true` se há dados e o catálogo permite adicionar esse tipo a `destino` (não é exclusivo da raiz, tem fábrica, respeita a unicidade e cumpre o pré-requisito). |
| `bool coincideTipo(const Component & destinoComp) const` | Retorna `true` se houver dados e `destinoComp` for do mesmo tipo canônico que o copiado. |
| `std::unique_ptr<Component> crearCopiaPara(GameObject & destino) const` | Cria um novo componente do tipo copiado para `destino` e carrega os dados nele; retorna `nullptr` se não for possível colá-lo como novo ou se a criação ou o carregamento falharem. |
| `bool pegarValoresEn(Component & destinoComp,GameObject & destinoObj) const` | Sobrescreve os valores de `destinoComp` com os dados copiados se for do mesmo tipo; retorna `false` caso contrário ou se o carregamento falhar. |

### [`Objetos/PortapapelesComponente.cpp`](../../FunshiEngineGL/src/Objetos/PortapapelesComponente.cpp)

#### `struct (anônimo)::EstadoTransform`

Cópia da posição, rotação, escala e flags de um `Transform` usada para preservá-lo ao colar valores em um collider.

#### Funções livres e internas

| Função | Descrição |
|---|---|
| `EstadoTransform guardarTransform(const Transform * t)` | Salva a posição, rotação, escala e flags de um `Transform` em um `EstadoTransform`; se o ponteiro for nulo, retorna-o marcado como inválido. |
| `void restaurarTransform(Transform * t,const EstadoTransform & s)` | Restaura no `Transform` os valores salvos, se ambos forem válidos. |
| `std::string tipoCanonico(const std::string & tipoCrudo)` | Retorna o nome canônico do tipo de componente segundo `CatalogoComponentes`, ou o nome simples do tipo se ele não estiver catalogado. |

### [`Objetos/Prefab.h`](../../FunshiEngineGL/src/Objetos/Prefab.h)

#### `class Prefab`

Prefab: subárvore de `GameObject` salva em um arquivo `.prefab` binário (cabeçalho `PREB` e versão) que pode ser instanciada várias vezes. Guarda propriedades, componentes e filhos de cada objeto e, ao reinstanciar, cria novos objetos que conservam nomes e tags com identificadores reatribuídos pela cena.

| Função | Descrição |
|---|---|
| `explicit Prefab(const std::string & nombre)` | Cria o prefab com esse nome e define seu caminho em `Prefabs/<nombre>.prefab` da raiz de assets, criando a pasta se não existir. |
| `static std::unique_ptr<Prefab> desdeArchivo(const std::string & ruta)` | Cria um prefab associado a um arquivo concreto; seu nome é o nome do arquivo sem extensão. |
| `~Prefab() = default` | Destrutor padrão. |
| `bool guardarDesdeObjeto(GameObject * raiz,EditorController * editor)` | Escreve no arquivo do prefab o cabeçalho e a subárvore de `raiz`; `editor` não é usado. Retorna `false` se o arquivo não abrir ou a escrita falhar. |
| `GameObject * instanciar(EditorController * editor,GameObject * padre=nullptr)` | Desserializa a subárvore e a insere na cena com `EditorController::createGameObject` sob `padre`, atualizando os corpos rígidos; retorna a raiz da instância ou `nullptr` se não houver editor ou se não foi possível ler o arquivo. |
| `std::vector<std::pair<std::unique_ptr<GameObject>,GameObject * >> deserializarNodos(GameObject * padre=nullptr,AssetManager * assets=nullptr) const` | Lê o arquivo do prefab e retorna os objetos da subárvore em pré-ordem como pares (objeto, pai), sem inseri-los na cena; retorna um vetor vazio se o arquivo não existir, o cabeçalho não for válido ou os dados estiverem corrompidos. |
| `const std::string & getNombre() const` | Retorna o nome do prefab. |
| `const std::string & getRutaArchivo() const` | Retorna o caminho do arquivo do prefab. |
| `bool existeArchivo() const` | Retorna `true` se o arquivo do prefab existir em disco. |
| `static bool validarArchivo(const std::string & ruta)` | Verifica o cabeçalho de um arquivo de prefab (número mágico e versão entre 1 e a atual) e lê o próximo inteiro de 32 bits exigindo que não seja 0. Retorna `false` se o arquivo não abrir ou não cumprir essas condições. |
| `std::string rutaParaNombre(const std::string & nombre) const` | Retorna o caminho `Prefabs/<nombre>.prefab` dentro da raiz de assets, criando a pasta `Prefabs` se não existir. |

### [`Objetos/Prefab.cpp`](../../FunshiEngineGL/src/Objetos/Prefab.cpp)

#### `struct (anônimo)::GameObjectProps`

Propriedades de um `GameObject` lidas de um arquivo de prefab: estado, identificador, tamanho, nome e tag.

#### Funções livres e internas

| Função | Descrição |
|---|---|
| `void escribirGameObjectProps(GameObject * obj,std::ofstream & out)` | Escreve no fluxo o estado, o identificador, o tamanho, o nome recortado a 24 bytes, o bloco de rótulo `TAG1` e o bloco `NAM1` com o nome completo. |
| `GameObjectProps leerGameObjectProps(std::ifstream & in,std::uint32_t versionPrefab)` | Lê as propriedades de um objeto escritas por `escribirGameObjectProps`; se o bloco de tag não for válido, usa `Untagged` e retrocede o fluxo, e somente na versão 3 ou superior lê o nome completo de `NAM1`. |
| `std::string obtenerNombreComponente(const Component * comp)` | Retorna o nome simples do tipo dinâmico do componente, sem namespace nem prefixo de classe. |
| `void escribirArbol(GameObject * obj,std::ofstream & out)` | Escreve recursivamente um objeto no fluxo: suas propriedades, a quantidade de componentes, cada componente com seu nome de tipo, seu tamanho em bytes e seus dados, e depois a quantidade de filhos `GameObject` e cada um deles. |
| `bool leerArbolDiferido(std::ifstream & in,GameObject * padre,std::uint32_t versionPrefab,AssetManager * assets,std::vector<std::pair<std::unique_ptr<GameObject>,GameObject * >> & salida)` | Lê recursivamente um objeto do fluxo e o cria como `SimpleObject` com identificador 0 sem inseri-lo na cena; cria os componentes com `ComponentFactory` (pula os de tipo desconhecido a partir da versão 2) e adiciona a `salida` o par (objeto, pai) em pré-ordem. Retorna `false` se os dados forem inválidos ou truncados. |

### [`Objetos/PrefabLibrary.h`](../../FunshiEngineGL/src/Objetos/PrefabLibrary.h)

#### `class PrefabLibrary`

Biblioteca de prefabs da pasta `Prefabs` da raiz de assets: mantém um cache por nome e outro por caminho canônico, e permite recarregar, criar, obter, listar, apagar e renomear prefabs.

| Função | Descrição |
|---|---|
| `explicit PrefabLibrary() = default` | Construtor padrão: cria a biblioteca com os caches vazios. |
| `~PrefabLibrary() = default` | Destrutor padrão: libera os prefabs em cache. |
| `void recargar()` | Esvazia os caches e registra um prefab para cada arquivo `.prefab` da pasta de prefabs; se a pasta não existir, não a cria. |
| `void limpiar()` | Libera todas as entradas dos caches por nome e por caminho. |
| `Prefab * crearPrefab(const std::string & nombre,GameObject * raiz,EditorController * editor)` | Salva um novo prefab a partir de `raiz` e o adiciona ao cache, acrescentando um sufixo numérico ao nome se ele já existir. Retorna `nullptr` se `raiz` for nula ou for a raiz da cena, ou se o salvamento falhar. |
| `Prefab * obtener(const std::string & nombre)` | Retorna o prefab com esse nome a partir do cache ou, se seu arquivo existir e for válido, registra-o e o retorna; retorna `nullptr` se não existir ou se o arquivo não for válido. |
| `Prefab * obtenerPorRuta(const std::string & ruta)` | Retorna o prefab de um arquivo específico usando o caminho canônico como chave de cache; se não constar no cache, valida o arquivo e o registra. Retorna `nullptr` se o arquivo não existir ou não for válido. |
| `std::vector<std::string> listarNombres() const` | Retorna os nomes dos prefabs no cache por nome. |
| `bool borrar(const std::string & nombre)` | Apaga o arquivo `.prefab` se existir e remove o prefab do cache; sempre retorna `true`. |
| `bool renombrar(const std::string & viejoNombre,const std::string & nuevoNombre)` | Renomeia o arquivo do prefab e move sua entrada de cache para o novo nome. Retorna `false` se o novo nome já estiver em cache ou se o arquivo original não existir. |
| `std::string directorioPrefabs() const` | Retorna o caminho da pasta `Prefabs` dentro da raiz de assets. |

### [`Objetos/SimpleObject.h`](../../FunshiEngineGL/src/Objetos/SimpleObject.h)

#### `class SimpleObject`

`GameObject` sem geometria própria que contém apenas componentes (por exemplo, `Transform`, luzes ou grades); é a classe dos objetos criados por `GameObjectFactory` e a base de `ObjetoEscena`.

| Função | Descrição |
|---|---|
| `explicit SimpleObject(Entity * origin)` | Cria o objeto como filho da entidade `origin`. |
| `SimpleObject()` | Cria o objeto sem pai. |

### [`Objetos/TagRegistry.h`](../../FunshiEngineGL/src/Objetos/TagRegistry.h)

#### `class TagRegistry`

Registro estático do conjunto de tags conhecidas, ordenado alfabeticamente, que parte de um conjunto padrão (`Untagged`, `gameObject`, `camara` etc.).

| Função | Descrição |
|---|---|
| `static void registrar(const std::string & tag)` | Adiciona a tag ao conjunto se não estiver vazia. |
| `static std::vector<std::string> registrados()` | Retorna as tags registradas em ordem alfabética. |
| `static void reiniciarPorDefecto()` | Restaura o conjunto de tags para os valores padrão. |
| `static std::set<std::string> & tags()` | Retorna o conjunto estático de tags, inicializado com os valores padrão na primeira vez. |

## Objetos/Componentes/Audio

Componentes de áudio que são anexados a um `GameObject`. `AudioSource` reproduz um efeito sonoro global ou espacial e `Musica` mantém uma lista ordenada de faixas que o motor reproduz com crossfade; ambos armazenam caminhos de arquivo e delegam a reprodução ao `AudioEngine` que a cena lhes injeta no modo play.

### [`Objetos/Componentes/Audio/AudioSource.h`](../../FunshiEngineGL/src/Objetos/Componentes/Audio/AudioSource.h)

#### `class AudioSource`

Componente de fonte sonora: guarda o caminho do clip, o volume, o loop, a reprodução automática ao entrar em play e se o som é global (2D) ou espacial (3D). Reproduz e para o clip por meio do `AudioEngine` injetado e, se for espacial, atualiza a cada frame a posição do som com a do objeto.

| Função | Descrição |
|---|---|
| `void serializeComponent(std::ostream * file) override` | Escreve o componente em binário: cabeçalho `AUD1` com versão e comprimento da carga, o caminho do clipe relativo à raiz de assets do projeto, o volume e as flags de loop, reprodução automática e espacial. Não faz nada se o fluxo não for válido. |
| `void deserializeComponent(std::istream * file) override` | Lê o componente a partir de binário aceitando o formato com cabeçalho `AUD1` e o formato sem cabeçalho, e converte o caminho em absoluto. Marca `failbit` se o cabeçalho ou o comprimento do caminho forem inválidos; no formato sem cabeçalho, se a flag espacial faltar, deixa-a em `false`. |
| `AudioSource() = default` | Construtor padrão: sem clip, volume 1, sem loop, sem reprodução automática, som global e sem motor. |
| `void setMotor(AudioEngine * m)` | Atribui o `AudioEngine` não proprietário que o componente usa para reproduzir. |
| `AudioEngine * getMotor() const` | Retorna o `AudioEngine` atribuído, ou `nullptr` se não houver. |
| `const std::string & getRutaClip() const` | Retorna o caminho absoluto do arquivo de áudio. |
| `void setRutaClip(std::string ruta)` | Atribui o caminho do arquivo de áudio. |
| `float getVolume() const` | Retorna o volume do clipe. |
| `void setVolume(float v)` | Atribui o volume do clipe, que é aplicado na próxima reprodução. |
| `bool isLoop() const` | Retorna se o clipe é reproduzido em loop. |
| `void setLoop(bool b)` | Indica se o clipe é reproduzido em loop. |
| `bool isReproduccionAutomatica() const` | Retorna se o clipe é reproduzido automaticamente ao entrar em play. |
| `void setReproduccionAutomatica(bool b)` | Indica se o clipe é reproduzido automaticamente ao entrar em play. |
| `bool isEspacial() const` | Retorna `true` se o som for espacial (3D) e `false` se for global (2D). |
| `void setEspacial(bool b)` | Escolhe entre som espacial (3D, `true`) e global (2D, `false`). |
| `void onUpdate(GameObject & owner,float deltaTime) override` | Se o som for espacial e estiver tocando, envia ao motor a posição global atual de `owner` para o handle em uso; caso contrário, não faz nada. Só enfileira a posição se ela mudou desde a última enviada para o mesmo handle e motor; após cada `reproducir` ou `detener` a seguinte sempre é enviada. |
| `void reproducir()` | Interrompe a reprodução anterior e enfileira no motor a reprodução do clipe com o volume e o loop configurados, armazenando o handle retornado. Se não houver motor atribuído, escreve um aviso em `std::cerr` e não reproduz. |
| `void detener()` | Para no motor o som do handle atual, se houver, e marca o componente como não tocando. |
| `bool isReproduciendo() const` | Retorna `true` se a última reprodução obteve um handle válido e não foi parada a partir do componente. |

### [`Objetos/Componentes/Audio/AudioSource.cpp`](../../FunshiEngineGL/src/Objetos/Componentes/Audio/AudioSource.cpp)

#### Funções livres e internas

| Função | Descrição |
|---|---|
| `bool siguenBytesDeOtroBloqueLegacy(std::istream & file)` | Ao ler um `AudioSource` no formato binário sem cabeçalho, inspeciona sem consumi-los os bytes seguintes e retorna `true` se pertencerem a outro bloco (o marcador de tag `TAG1` ou um comprimento de 3 a 64 seguido de uma maiúscula, como o nome de outro componente). Restaura sempre a posição do fluxo. |

### [`Objetos/Componentes/Audio/Musica.h`](../../FunshiEngineGL/src/Objetos/Componentes/Audio/Musica.h)

#### `class Musica`

Componente reprodutor de música: guarda a lista ordenada de caminhos de faixas, o volume, a duração do crossfade, a reprodução automática ao entrar em play e se a lista se repete. Entrega a lista ao `AudioEngine` injetado, que passa de faixa em faixa com crossfade.

| Função | Descrição |
|---|---|
| `void serializeComponent(std::ostream * file) override` | Escreve o componente em binário: cabeçalho `MUS1` com versão e comprimento da carga, a quantidade de faixas e cada caminho relativo à raiz de assets do projeto, o volume, a duração do fade e as flags de reprodução automática e repetição. Não faz nada se o fluxo não for válido. |
| `void deserializeComponent(std::istream * file) override` | Esvazia a lista e lê o componente a partir de binário, aceitando o formato com cabeçalho e o formato sem cabeçalho, e converte cada caminho em absoluto. Marca `failbit` se o cabeçalho, a quantidade de faixas ou algum comprimento de caminho excederem os limites de serialização. |
| `Musica() = default` | Construtor padrão: lista vazia, volume 1, fade de 2 segundos, reprodução automática e repetição ativadas, sem motor. |
| `void setMotor(AudioEngine * m)` | Atribui o `AudioEngine` não proprietário que o componente usa para reproduzir. |
| `AudioEngine * getMotor() const` | Retorna o `AudioEngine` atribuído, ou `nullptr` se não houver. |
| `const std::vector<std::string> & getRutas() const` | Retorna a lista de caminhos das faixas em ordem de reprodução. |
| `void setRutas(std::vector<std::string> nuevas)` | Substitui a lista de caminhos de faixas. |
| `void anadirRuta(std::string ruta)` | Adiciona `ruta` ao final da lista; ignora caminhos vazios. |
| `void quitarRuta(std::size_t indice)` | Remove a faixa em `indice`; não faz nada se o índice ficar fora do intervalo. |
| `void moverRuta(std::size_t desde,std::size_t hasta)` | Move a faixa da posição `desde` para a posição `hasta`; não faz nada se forem iguais ou se alguma ficar fora do intervalo. |
| `float getVolume() const` | Retorna o volume da música. |
| `void setVolume(float v)` | Atribui o volume da música. |
| `float getDuracionFundido() const` | Retorna a duração em segundos do fade entre faixas. |
| `void setDuracionFundido(float d)` | Atribui a duração em segundos do fade entre faixas. |
| `bool isReproduccionAutomatica() const` | Retorna se a música começa automaticamente ao entrar em play. |
| `void setReproduccionAutomatica(bool b)` | Indica se a música começa automaticamente ao entrar em play. |
| `bool isRepetirLista() const` | Retorna se, ao terminar a última faixa, volta-se à primeira. |
| `void setRepetirLista(bool b)` | Indica se, ao terminar a última faixa, volta-se à primeira. |
| `void reproducir()` | Entrega ao motor a lista completa de faixas com a opção de repetição e inicia a primeira com o volume e o fade configurados; não faz nada sem motor ou com a lista vazia. |
| `void detener()` | Solicita ao motor que pare a música com um fade-out da duração configurada; não faz nada sem motor. |

## Objetos/Componentes/Colliders

Componentes de colisão que são anexados a um `GameObject`. A base abstrata `Collider` mantém o raio, um transform local de deslocamento, a cor do wireframe, os contatos e a forma do Bullet construída sob demanda; cada derivado (esfera, caixa, cápsula, malha, terreno e tilemap) cria sua `btCollisionShape` concreta e desenha seu wireframe. `TiposShapeBullet` identifica formas do Bullet sem RTTI.

### [`Objetos/Componentes/Colliders/CapsuleCollider.h`](../../FunshiEngineGL/src/Objetos/Componentes/Colliders/CapsuleCollider.h)

#### `class CapsuleCollider`

Collider em forma de cápsula: um cilindro de `altura` com uma semiesfera de `radio` em cada extremidade, orientado segundo um eixo local X, Y ou Z. Cria a forma `btCapsuleShape` correspondente ao eixo e serializa altura e eixo em um bloco próprio após os dados de `Collider`.

| Função | Descrição |
|---|---|
| `CapsuleCollider(float radio,float altura,Transform * transformOfDadObject,GameObject * owner=nullptr)` | Cria a cápsula com o raio indicado, a altura do cilindro limitada a um mínimo de 0, o transform do pai e o dono; o eixo inicial é Y. |
| `float getAltura() const` | Retorna a altura do trecho cilíndrico, sem contar as semiesferas. |
| `void setAltura(float altura)` | Atribui a altura do cilindro, limitada a um mínimo de 0, e invalida a forma de colisão se mudou; ignora valores não finitos. |
| `int getEje() const` | Retorna o eixo local da cápsula (0 = X, 1 = Y, 2 = Z). |
| `void setEje(int eje)` | Atribui o eixo local limitado ao intervalo 0 a 2 e invalida a forma de colisão se mudou. |
| `void mediaCaja(float salida[3]) const` | Escreve em `salida` as semidimensões da caixa local que contém a cápsula: o raio nos eixos transversais e o raio mais a meia altura no eixo da cápsula. |
| `std::unique_ptr<btCollisionShape> createCollisionShape() override` | Cria uma `btCapsuleShapeX`, `btCapsuleShape` ou `btCapsuleShapeZ` de acordo com o eixo, com o raio e a altura atuais. |
| `void dibujarCollider(const float color[4]) override` | Desenha o wireframe da cápsula em seu transform global com a cor informada, ou verde se for nula: os círculos das extremidades do cilindro, o contorno nos dois planos que contêm o eixo e as linhas laterais, em um único lote de linhas. |
| `void serializeComponent(std::ostream * fileNamePathContentObject) override` | Escreve os dados de `Collider` e depois um bloco próprio com marca, versão, altura e eixo. |
| `void deserializeComponent(std::istream * fileNamePathContentObject) override` | Lê os dados de `Collider` e depois o bloco próprio da cápsula, aplicando altura e eixo com seus setters. Marca `failbit` se a marca ou a versão do bloco não forem válidas. |

#### `enum CapsuleCollider::Eje`

Eixo local da cápsula: `EjeX` (0), `EjeY` (1) ou `EjeZ` (2).

### [`Objetos/Componentes/Colliders/Collider.h`](../../FunshiEngineGL/src/Objetos/Componentes/Colliders/Collider.h)

#### `class Collider`

Componente base abstrato de colisão. É dono de sua forma do Bullet, criada uma única vez sob demanda por `createCollisionShape`, de um transform local de deslocamento em relação ao dono e de um lote de linhas para o wireframe; além disso, guarda o raio, a visibilidade na cena, uma cor opcional e a lista de colliders em contato. Os derivados implementam `createCollisionShape` e `dibujarCollider`.

| Função | Descrição |
|---|---|
| `LineBatch & obtenerWireBatch()` | Retorna o lote de linhas do wireframe, criando-o na primeira vez com o backend de renderização ativo; requer um contexto gráfico vivo. |
| `void serializeComponent(std::ostream * fileNamePathContentObject) override` | Escreve marca e versão (2 se houver cor personalizada, 1 caso contrário), a visibilidade na cena, o raio, o transform do pai e o transform local e, na versão 2, a flag e os quatro canais da cor. |
| `void deserializeComponent(std::istream * fileNamePathContentObject) override` | Restabelece a cor e lê os dados escritos por `serializeComponent`, aceitando também o formato sem marca (nesse caso a visibilidade fica em `false`). Marca `failbit` se a versão não for válida e deixa desabilitado o gizmo do transform local. |
| `virtual std::unique_ptr<btCollisionShape> createCollisionShape() = 0` | Método virtual puro: cada derivada constrói e retorna sua forma concreta do Bullet. |
| `Collider(float radio,Transform * transformOfDadObject,GameObject * owner=nullptr)` | Guarda o raio, o transform do pai e o dono, cria um transform local identidade com o gizmo desabilitado e deixa a cor padrão verde. |
| `virtual void setRadio(float radio)` | Atribui o raio e invalida a forma de colisão se for positivo e diferente do atual; caso contrário, não faz nada. |
| `virtual float getRadio()` | Retorna o raio do collider. |
| `Transform * getDadTransform()` | Retorna o transform do objeto pai recebido na construção (não proprietário). |
| `Transform * getTransform()` | Retorna o transform local de deslocamento do collider, do qual ele é dono. |
| `GameObject * getOwner() const` | Retorna o `GameObject` dono (não proprietário), ou `nullptr` se não tiver. |
| `bool estaVisibleEnEscena() const` | Retorna se o wireframe do collider é mostrado na cena. |
| `void setVisibleEnEscena(bool visible)` | Indica se o wireframe do collider é mostrado na cena. |
| `bool tieneColorPersonalizado() const` | Retorna se o collider usa uma cor de wireframe personalizada. |
| `void setColorPersonalizado(bool activo)` | Ativa ou desativa o uso da cor de wireframe personalizada. |
| `const float * getColor() const` | Retorna um ponteiro somente leitura para os quatro canais RGBA da cor do wireframe. |
| `float * getColor()` | Retorna um ponteiro modificável para os quatro canais RGBA da cor do wireframe. |
| `void setColor(float r,float g,float b,float a=1.0f)` | Atribui a cor RGBA do wireframe com cada canal limitado de 0 a 1; um canal não finito preserva seu valor anterior. |
| `void restablecerColor()` | Desativa a cor personalizada e volta ao verde opaco padrão. |
| `void registrarContacto(Collider * otro)` | Adiciona `otro` à lista de contatos se não for nulo, não for este mesmo collider e ainda não estiver registrado. |
| `void limpiarContactos()` | Esvazia a lista de contatos. |
| `void olvidarContacto(const Collider * otro)` | Remove `otro` da lista de contatos, por exemplo quando ele sai do mundo de física. |
| `std::size_t cantidadContactos() const` | Retorna a quantidade de colliders em contato. |
| `Collider * contactoEnIndice(std::size_t indice) const` | Retorna o collider em contato da posição `indice`, ou `nullptr` se estiver fora do intervalo. |
| `Transform getGlobalTransform() const` | Retorna por valor o transform global do collider: a matriz global do dono multiplicada pelo transform local; sem dono usa o transform do pai e, sem nenhum dos dois, retorna uma cópia do transform local. O global do dono é pedido em cada consulta; a composição passa por `componerConPadre`, que reutiliza o resultado se nada mudou. |
| `Transform componerConPadre(int camino,Transform * padre) const` | Compõe `padre` com o transform local e decompõe a matriz sobre um `Transform` novo (se não for finita, fica o valor padrão). Se o caminho e os 10 valores do pai e do local forem, bit a bit, os da consulta anterior, retorna a cópia guardada sem recalcular. |
| `btCollisionShape * getCollisionShape()` | Retorna a forma do Bullet (não proprietária), criando-a com `createCollisionShape` na primeira vez; se a derivada retornar `nullptr`, usa uma `btSphereShape` do raio atual. A forma vive enquanto o collider existir ou até ser invalidada. |
| `void invalidateCollisionShape()` | Destrói a forma do Bullet em cache para que seja reconstruída no próximo `getCollisionShape`; quem tiver um corpo rígido com essa forma deve reconstruí-lo. |
| `virtual void dibujarCollider(const float color[4]) = 0` | Método virtual puro: cada derivada desenha seu wireframe com a cor RGBA informada, ou o verde padrão se for nula. |
| `virtual bool soloEstatico() const` | Retorna se a forma admite apenas um corpo estático (o `RigidBody` a simula com massa 0); na base retorna `false`. |
| `virtual bool isCollision(Collider * other)` | Retorna `true` se a distância entre as posições globais de ambos os colliders for menor que a soma de seus raios; retorna `false` se `other` for nulo. |
| `~Collider() = default` | Destrutor virtual padrão, definido no `.cpp` para destruir o lote de linhas do wireframe, a forma do Bullet e o transform local. |

#### `struct Collider::MemoTransformGlobal`

Último transform global composto pelo collider: se é válido, o caminho usado (dono ou transform do pai), os 10 valores do pai e do transform local nesse cálculo e o resultado.

### [`Objetos/Componentes/Colliders/Collider.cpp`](../../FunshiEngineGL/src/Objetos/Componentes/Colliders/Collider.cpp)

#### Funções livres e internas

| Função | Descrição |
|---|---|
| `float acotarCanalColor(float v,float defecto)` | Retorna `v` limitado ao intervalo de 0 a 1, ou `defecto` se `v` não for finito. |
| `void capturarTransform10(Transform * t,float out[10])` | Copia em `out` os 10 valores lidos por `buildMatrixFromTransform`: translação (3), rotação como ângulo e eixo (4) e escala (3). |

### [`Objetos/Componentes/Colliders/CubeCollider.h`](../../FunshiEngineGL/src/Objetos/Componentes/Colliders/CubeCollider.h)

#### `class CubeCollider`

Collider em forma de caixa orientada, definida por três semidimensões; o raio da base é mantido igual à maior delas. Cria uma `btBoxShape`.

| Função | Descrição |
|---|---|
| `void serializeComponent(std::ostream * file) override` | Escreve uma marca de quatro bytes, os dados de `Collider` e as três semidimensões; não faz nada se o fluxo não for válido. |
| `void deserializeComponent(std::istream * file) override` | Lê os dados de `Collider` e, se o bloco começar com a marca da caixa, as três semidimensões; sem marca, usa o raio como semidimensão nos três eixos. |
| `CubeCollider(float radio,Transform * transformOfDadObject,GameObject * owner=nullptr)` | Cria um cubo cujas três semidimensões são iguais a `radio`. |
| `CubeCollider(float hx,float hy,float hz,Transform * transformOfDadObject,GameObject * owner=nullptr)` | Cria uma caixa com as semidimensões dadas (0,5 para as não positivas) e um raio igual à maior delas, com um mínimo de 0,01. |
| `void setRadio(float radio) override` | Se `r` for positivo, atribui-o como raio e como semidimensão nos três eixos e invalida a forma de colisão. |
| `void setHalfExtents(float hx,float hy,float hz)` | Atribui as semidimensões positivas (ignora as não positivas), atualiza o raio para a maior delas e invalida a forma de colisão. |
| `const float * getHalfExtents() const` | Retorna um ponteiro para as três semidimensões da caixa. |
| `std::unique_ptr<btCollisionShape> createCollisionShape() override` | Cria uma `btBoxShape` com as semidimensões atuais. |
| `void dibujarCollider(const float color[4]) override` | Desenha as arestas da caixa em seu transform global com a cor informada, ou verde se for nula, em um único lote de linhas. |

### [`Objetos/Componentes/Colliders/EsfereCollider.h`](../../FunshiEngineGL/src/Objetos/Componentes/Colliders/EsfereCollider.h)

#### `class EsfereCollider`

Collider esférico definido apenas pelo raio. Cria uma `btSphereShape`.

| Função | Descrição |
|---|---|
| `EsfereCollider(float radio,Transform * transformOfDadObject,GameObject * owner=nullptr)` | Cria a esfera com o raio, o transform do pai e o dono indicados. |
| `std::unique_ptr<btCollisionShape> createCollisionShape() override` | Cria uma `btSphereShape` com o raio atual. |
| `void dibujarCollider(const float color[4]) override` | Desenha o wireframe da esfera em seu transform global com a cor informada, ou verde se for nula: 8 meridianos e 4 paralelos em um único lote de linhas. |

### [`Objetos/Componentes/Colliders/MallaCollider.h`](../../FunshiEngineGL/src/Objetos/Componentes/Colliders/MallaCollider.h)

#### `class MallaCollider`

Collider derivado da malha do componente `Model` do dono. No modo convexo, cria um casco convexo dos vértices; no modo côncavo, cria uma `btBvhTriangleMeshShape` sobre uma malha de triângulos própria, que só suporta corpos estáticos.

| Função | Descrição |
|---|---|
| `void serializeComponent(std::ostream * file) override` | Se a malha for côncava, escreve uma marca de quatro bytes e a flag côncava; depois escreve os dados de `Collider`. Não faz nada se o fluxo não for válido. |
| `void deserializeComponent(std::istream * file) override` | Lê a flag côncava se o bloco começar com a marca (caso contrário, fica convexa), depois os dados de `Collider`, e descarta a forma e a malha de triângulos para que sejam reconstruídas. |
| `MallaCollider(float radio,Transform * transformOfDadObject,GameObject * owner=nullptr)` | Cria o collider de malha no modo convexo com o raio, o transform do pai e o dono indicados. |
| `bool esConcava() const` | Retorna `true` se a forma for construída como malha de triângulos côncava. |
| `void setConcava(bool concava)` | Alterna entre modo côncavo e convexo e, se mudou, descarta a forma e a malha de triângulos. |
| `bool soloEstatico() const override` | Retorna `true` no modo côncavo, porque o Bullet não simula malhas de triângulos em corpos dinâmicos. |
| `std::unique_ptr<btCollisionShape> createCollisionShape() override` | Constrói a forma a partir do `Model` do dono: no modo côncavo, uma `btBvhTriangleMeshShape` com os triângulos não degenerados da malha; no modo convexo, um casco convexo dos vértices, simplificado de acordo com a configuração de desempenho. Retorna `nullptr` sem dono, sem modelo ou sem triângulos válidos. |
| `~MallaCollider()` | Libera a forma de colisão antes da malha de triângulos que essa forma referencia. |
| `void dibujarCollider(const float color[4]) override` | Desenha em seu transform global, com a cor informada ou verde, a polilinha fechada dos pontos do casco convexo; se a forma não for um casco, desenha a caixa envolvente do modelo ou, sem ela, uma caixa do tamanho do raio. As linhas do casco são mantidas entre desenhos e refeitas apenas quando a forma é refeita ou a cor muda; a caixa é montada a cada desenho. |
| `const LineBuilder * lineasDepuracion() const` | Retorna as linhas do wireframe montadas no último `dibujarCollider`, ou `nullptr` se ainda não foi desenhado. |

### [`Objetos/Componentes/Colliders/TerrenoCollider.h`](../../FunshiEngineGL/src/Objetos/Componentes/Colliders/TerrenoCollider.h)

#### `class TerrenoCollider`

Collider do componente `Terreno` do mesmo objeto: constrói com `FormaFisicaTerreno` uma forma composta dividida em blocos simplificados, sem colisão nas células com buracos, e a mantém atualizada com as revisões de alturas e buracos. Só suporta corpos estáticos.

| Função | Descrição |
|---|---|
| `TerrenoCollider(float radio,Transform * transformOfDadObject,GameObject * owner=nullptr)` | Cria o collider com o raio, o transform do pai e o dono indicados e uma `FormaFisicaTerreno` vazia. |
| `std::unique_ptr<btCollisionShape> createCollisionShape() override` | Constrói a forma composta por blocos a partir dos dados do terreno, com células simplificadas, e salva as revisões de alturas e buracos usadas; sem terreno ou sem dados retorna uma `btCompoundShape` vazia. |
| `void dibujarCollider(const float color[4]) override` | Desenha em seu transform global uma caixa por bloco de colisão, com a altura mínima e máxima do bloco, com a cor informada ou verde. As caixas são recalculadas apenas quando a revisão de alturas muda. |
| `bool soloEstatico() const override` | Retorna sempre `true`: o terreno só pode ser um corpo estático. |
| `~TerrenoCollider() = default` | Destrutor padrão, definido no `.cpp` onde `FormaFisicaTerreno` é um tipo completo. |
| `Sincronizacion sincronizar()` | Compara as revisões de alturas e buracos do terreno com as usadas e, se mudaram, reconstrói apenas os blocos da região modificada. Retorna `AlDia` se não houver alterações ou forma, `Region` se reconstruiu blocos e `Completa` se a região não puder ser determinada e for preciso recriar a forma. |
| `const FormaFisicaTerreno * forma() const` | Retorna o `FormaFisicaTerreno` que constrói os blocos da forma. |

#### `enum TerrenoCollider::Sincronizacion`

Resultado de `TerrenoCollider::sincronizar`: `AlDia` (sem alterações), `Region` (os blocos afetados foram refeitos na mesma forma e o corpo deve voltar a entrar no mundo) ou `Completa` (é preciso recriar a forma).

#### `struct TerrenoCollider::CajaBloque`

Caixa em cache de um bloco de colisão do terreno para o wireframe: centro e semidimensões.

### [`Objetos/Componentes/Colliders/TerrenoCollider.cpp`](../../FunshiEngineGL/src/Objetos/Componentes/Colliders/TerrenoCollider.cpp)

#### Funções livres e internas

| Função | Descrição |
|---|---|
| `const Terreno * terrenoDe(GameObject * owner)` | Retorna o componente `Terreno` de `owner`, ou `nullptr` se `owner` for nulo ou não o tiver. |

### [`Objetos/Componentes/Colliders/TilemapCollider.h`](../../FunshiEngineGL/src/Objetos/Componentes/Colliders/TilemapCollider.h)

#### `class TilemapCollider`

Collider do componente `Tilemap` do dono: monta uma forma composta com caixas finas para os tiles de caixa completa e retângulo e com cascos convexos extrudados para os polígonos. `sincronizar` invalida a forma quando a revisão do tilemap muda.

| Função | Descrição |
|---|---|
| `TilemapCollider(float radio,Transform * transformOfDadObject,GameObject * owner=nullptr)` | Cria o collider com o raio, o transform do pai e o dono indicados. Soma a instância aos `TilemapCollider` vivos. |
| `~TilemapCollider() override` | Desconta a instância dos `TilemapCollider` vivos. |
| `static int instanciasVivas()` | Devolve a quantidade de `TilemapCollider` vivos no processo; com 0, `EditorController::sincronizarTilemaps` não percorre a cena. |
| `std::unique_ptr<btCollisionShape> createCollisionShape() override` | Cria uma forma composta com uma `btBoxShape` de meia profundidade 0,5 para cada caixa e um `btConvexHullShape` extrudado para cada polígono do tilemap, e salva a revisão usada; sem tilemap retorna o composto vazio. |
| `void dibujarCollider(const float color[4]) override` | Desenha em seu transform global, com a cor informada ou verde, as arestas de cada caixa e de cada polígono extrudado do tilemap; não faz nada sem dono ou sem tilemap. As linhas são mantidas entre desenhos e refeitas apenas quando o tilemap, sua revisão ou a cor mudam. |
| `const LineBuilder * lineasDepuracion() const` | Retorna as linhas do wireframe montadas no último `dibujarCollider`, ou `nullptr` se ainda não foi desenhado. |
| `bool sincronizar()` | Se a revisão do tilemap mudou desde a última construção, invalida a forma de colisão e retorna `true`; caso contrário, retorna `false`. |

### [`Objetos/Componentes/Colliders/TilemapCollider.cpp`](../../FunshiEngineGL/src/Objetos/Componentes/Colliders/TilemapCollider.cpp)

#### `struct (anônimo)::Tramo`

Caixa de colisão no espaço local do tilemap: um trecho horizontal de tiles completos fundidos ou o retângulo de um tile, com centro, semidimensões em X e Y e rotação sobre Z.

#### `struct (anônimo)::PoligonoLocal`

Polígono de colisão de um tile transformado para o espaço local do tilemap: seus vértices 2D e a coordenada Z da camada, para extrudá-lo em profundidade.

#### `struct (anônimo)::FormasTilemap`

Conjunto de formas coletadas de um tilemap: as caixas (`Tramo`) e os polígonos (`PoligonoLocal`).

#### `class (anônimo)::CompoundTilemapShape`

`btCompoundShape` que é dona de suas formas filhas (caixas e cascos convexos) e as libera ao ser destruída.

| Função | Descrição |
|---|---|
| `void agregarForma(const btTransform & transformada,std::unique_ptr<btCollisionShape> hija)` | Adiciona `hija` como forma filha com a transformação indicada e assume sua propriedade; ignora ponteiros nulos. |
| `~CompoundTilemapShape() override` | Remove todas as formas filhas do composto e em seguida as libera. |

#### Funções livres e internas

| Função | Descrição |
|---|---|
| `FormasTilemap recolectarFormas(const Tilemap & tilemap)` | Percorre as camadas com colisão do tilemap aplicando sua posição, rotação e escala, e retorna as caixas (mesclando em trechos os tiles de caixa completa contíguos de cada linha e adicionando os retângulos) e os polígonos dos tiles. Retorna um conjunto vazio se o tileset não for válido. |
| `void armarLineasFormas(const Tilemap & tilemap,const float trazo[4],LineBuilder & builder)` | Esvazia `builder` e adiciona, com a cor `trazo`, as arestas das formas de colisão do tilemap em seu espaço local: cada caixa como prisma de 12 arestas rotacionado em Z e cada polígono extrudado em Z com suas arestas superiores, inferiores e verticais. |

### [`Objetos/Componentes/Colliders/TiposShapeBullet.h`](../../FunshiEngineGL/src/Objetos/Componentes/Colliders/TiposShapeBullet.h)

#### Funções livres e internas

| Função | Descrição |
|---|---|
| `inline btCompoundShape * comoCompuesta(btCollisionShape * shape)` | Retorna `shape` convertida em `btCompoundShape` se seu tipo no Bullet for composto, ou `nullptr` se for nula ou de outro tipo; não usa RTTI. |
| `inline btBoxShape * comoCaja(btCollisionShape * shape)` | Retorna `shape` convertida em `btBoxShape` se seu tipo no Bullet for caixa, ou `nullptr` se for nula ou de outro tipo; não usa RTTI. |
| `inline btConvexHullShape * comoCascoConvexo(btCollisionShape * shape)` | Retorna `shape` convertida em `btConvexHullShape` se seu tipo no Bullet for casco convexo, ou `nullptr` se for nula ou de outro tipo; não usa RTTI. |

## Objetos/Componentes/Efectos

Componentes de efeitos visuais e de animação que são adicionados a um `GameObject`: animação esquelética com skinning (`AnimadorEsqueletico`), animação de `Transform` por clipes (`AnimadorTransform`), emissão de partículas (`EmisorParticulas`), pós-processamento de tela (`EfectoPantalla`) e ancoragem de objetos a ossos (`SocketHueso`). Cada componente é serializado em binário dentro da cena e armazena seus caminhos relativos à raiz de assets.

### [`Objetos/Componentes/Efectos/AnimadorEsqueletico.h`](../../FunshiEngineGL/src/Objetos/Componentes/Efectos/AnimadorEsqueletico.h)

#### `class RitmoFueraDeCamara`

Acumula o tempo decorrido de um animador e decide quando avaliá-lo conforme ele tenha sido desenhado e o modo `ConfigRendimiento::AnimacionFueraDeCamara`: sempre se for visível ou se o modo for `Normal`, a cada 4 quadros em `Reducir` e nunca em `Pausar` enquanto não for visto.

| Função | Descrição |
|---|---|
| `float paso(bool visto,float deltaTime,ConfigRendimiento::AnimacionFueraDeCamara modo)` | Soma `deltaTime` ao tempo acumulado e o retorna completo se for o caso de avaliar neste quadro (visível, modo `Normal` ou a cada 4 quadros em `Reducir`); caso contrário, retorna -1. |
| `float tomar()` | Retorna o tempo acumulado e zera o acumulador e o contador de quadros não vistos. |

#### `class AnimadorEsqueletico`

Componente de animação esquelética: reproduz os clips do `DatosEsqueleto` da `Mesh` do `Model` irmão e calcula a cada quadro as matrizes de ossos usadas por `MeshRenderer` e pela passada de sombras. Suporta velocidade, loop, mescla entre clips, máquina de estados a partir de um `.animgraph.json`, ignorar o movimento do osso raiz, ocultar ossos na câmera e reduzir a avaliação fora da câmera.

| Função | Descrição |
|---|---|
| `AnimadorEsqueletico()` | Construtor padrão: velocidade 1, loop ativo, reproduzindo, mescla de 0.2 s e sem clip nem grafo. |
| `const std::string & clipActivo() const` | Retorna o nome do clipe ativo (vazio significa o primeiro clipe do esqueleto). |
| `void setClipActivo(const std::string & nombre)` | Altera o clipe ativo sem mesclagem e reinicia o tempo; não faz nada se o nome for o mesmo. |
| `void reproducirClip(const std::string & nombre,float duracionBlend=-1.0f,bool bucle=true)` | Muda para o clipe `nombre` com o loop indicado, reinicia o tempo e ativa a reprodução. Se houver uma pose anterior e o clipe mudar, inicia uma mesclagem de `duracionBlend` segundos (a duração padrão se for negativa, máximo 10). |
| `float velocidad() const` | Retorna o multiplicador de velocidade de reprodução. |
| `void setVelocidad(float velocidad)` | Atribui a velocidade de reprodução limitada a [0, 100]; ignora valores não finitos. |
| `bool bucle() const` | Retorna `true` se o clip ativo se repete em loop. |
| `void setBucle(bool bucle)` | Ativa ou desativa a repetição em loop do clipe ativo. |
| `bool reproduciendo() const` | Retorna `true` se o animador avança o tempo. |
| `void setReproduciendo(bool reproduciendo)` | Inicia ou interrompe o avanço do tempo de animação. |
| `float duracionBlend() const` | Retorna a duração padrão, em segundos, da mistura entre clipes. |
| `void setDuracionBlend(float segundos)` | Atribui a duração padrão da mesclagem limitada a [0, 10] segundos; ignora valores não finitos. |
| `bool ignorarRootMotion() const` | Retorna `true` se a translação do osso raiz é descartada ao avaliar a pose. |
| `void setIgnorarRootMotion(bool ignorar)` | Ativa ou desativa o descarte da translação do osso raiz e força a avaliação no próximo quadro. |
| `const std::vector<std::string> & huesosOcultos() const` | Retorna a lista de nomes de ossos que são ocultados, junto com seus descendentes, na passada da câmera. |
| `std::string huesosOcultosTexto() const` | Retorna os ossos ocultos unidos por vírgulas. |
| `void setHuesosOcultos(const std::string & listaComas)` | Substitui a lista de ossos ocultos a partir de um texto separado por vírgulas ou ponto e vírgula, removendo espaços e omitindo vazios e repetidos; força a avaliação no próximo quadro. |
| `void setHuesosOcultos(std::vector<std::string> lista)` | Substitui a lista de ossos ocultos pelos nomes dados, removendo espaços e omitindo vazios e repetidos; força a avaliação no próximo quadro. |
| `bool ocultarHuesosEnSombras() const` | Retorna `true` se os ossos ocultos também são ocultados na passada de sombras. |
| `void setOcultarHuesosEnSombras(bool ocultar)` | Indica se os ossos ocultos também são ocultados nas sombras e força a avaliação no próximo quadro. |
| `float tiempoActual() const` | Retorna o tempo de reprodução do clipe ativo em segundos. |
| `void reiniciar()` | Define o tempo como 0, cancela a mesclagem em andamento e apaga a marca de clipe finalizado. |
| `const std::string & rutaGrafoEstado() const` | Retorna o caminho do grafo de estados de animação (`.animgraph.json`), vazio se não for usado. |
| `void setRutaGrafoEstado(const std::string & ruta)` | Atribui o caminho do grafo de estados e o recarrega a partir do disco com `recargarGrafoEstado`. |
| `void setGrafoEnMemoria(std::shared_ptr<const GrafoAnimacion> grafo)` | Usa o grafo dado sem ler o disco: reinicia a máquina de estados com ele e aplica seu estado inicial sem mesclagem. |
| `const std::shared_ptr<const GrafoAnimacion> & grafo() const` | Retorna o grafo de estados carregado, ou um ponteiro nulo se não houver. |
| `const std::string & errorGrafo() const` | Retorna o motivo da última falha ao carregar o grafo, ou uma string vazia. |
| `void recargarGrafoEstado()` | Descarta o grafo atual e, se houver caminho, carrega-o a partir do JSON convertido em absoluto; em caso de sucesso, reinicia a máquina e aplica o estado inicial e, em caso de erro, guarda o motivo em `errorGrafo` e deixa a máquina sem grafo. |
| `MaquinaEstadosAnimacion & maquinaEstados()` | Retorna uma referência modificável à máquina de estados de animação. |
| `const MaquinaEstadosAnimacion & maquinaEstados() const` | Retorna uma referência constante à máquina de estados de animação. |
| `void setParamBool(const std::string & nombre,bool valor)` | Atribui um parâmetro booleano da máquina de estados. |
| `void setParamInt(const std::string & nombre,int valor)` | Atribui um parâmetro inteiro da máquina de estados. |
| `void setParamFloat(const std::string & nombre,float valor)` | Atribui um parâmetro de ponto flutuante da máquina de estados. |
| `void dispararTrigger(const std::string & nombre)` | Dispara um trigger da máquina de estados. |
| `std::string nombreEstadoActual() const` | Retorna o nome do estado atual da máquina de estados. |
| `const std::vector<glm::mat4> & matricesHuesos() const` | Retorna as matrizes finais de skinning do quadro para a passada da câmera, com os ossos ocultos colapsados para escala zero. |
| `const std::vector<glm::mat4> & matricesHuesosSombras() const` | Retorna as matrizes de skinning para a passada de sombras: as completas (sem ocultar ossos), a menos que `ocultarHuesosEnSombras` esteja ativo ou que elas não existam. |
| `bool tienePoseValida() const` | Retorna `true` se já houver matrizes de ossos avaliadas. |
| `bool obtenerMatrizHueso(const std::string & nombreHueso,glm::mat4 & outMatrizModelo) const` | Escreve em `outMatrizModelo` a transformação global (espaço do modelo, sem matriz de offset) do osso indicado na última avaliação. Retorna `false` se o nome for vazio, se não existir ou se ainda não houver pose. |
| `void marcarDibujado() const` | Marca que a malha animada foi desenhada neste quadro, para que a próxima atualização a considere visível. |
| `void evaluar(const DatosEsqueleto & esqueleto,float deltaTime)` | Avança a máquina de estados e o tempo do clipe (com loop ou fim de clipe), avalia a pose com `EvaluadorEsqueleto`, misturando com o clipe anterior se houver transição, e gera as matrizes completas e as de câmera com os ossos ocultos e seus descendentes colapsados em seu pivô. Não conserva dados derivados do esqueleto entre chamadas. |
| `void evaluar(const std::shared_ptr<const DatosEsqueleto> & esqueleto,float deltaTime)` | Igual à versão com referência, mas conserva entre chamadas os dados derivados do esqueleto (canal de cada nó por clip, ordem das chaves, nó raiz, índice do clip, mapa de ossos e máscara de ossos ocultos) enquanto o mesmo objeto for avaliado, que não deve ser modificado nesse meio tempo. Com outro esqueleto, ou se o anterior foi destruído, volta a calculá-los; com um ponteiro nulo não faz nada. |
| `void onLoaded(GameObject & owner) override` | Ao carregar a cena, recarrega o grafo de estados se houver um caminho configurado. |
| `void onUpdate(GameObject & owner,float deltaTime) override` | Obtém a malha do `Model` do dono e, se ela tiver skinning, solicita a `RitmoFueraDeCamara` o tempo a avaliar de acordo com se ela foi desenhada e com a configuração de qualidade; se for o caso, chama `evaluar`. Passa a ele o esqueleto compartilhado da malha, de modo que os dados derivados são conservados entre quadros. |
| `void serializeComponent(std::ostream * file) override` | Escreve em binário o marcador do componente, velocidade, duração da mesclagem, loop, reprodução, clipe ativo, caminho relativo do grafo, as opções de root motion e de sombras e a lista de ossos ocultos. |
| `void deserializeComponent(std::istream * file) override` | Lê os dados do componente se reconhecer algum de seus marcadores de formato (`V1`, `V2` ou `V3`); caso contrário, rebobina o fluxo e deixa os valores padrão. Limita strings longas demais, pulando-as, e ao terminar reinicia o tempo. |
| `int resolverIndiceClip(const DatosEsqueleto & esqueleto,const std::string & nombre) const` | Retorna o índice do clipe com esse nome no esqueleto, 0 se o nome estiver vazio ou não for encontrado, e -1 se o esqueleto não tiver clipes. |
| `void aplicarEstadoActual(float blendOverride=-1.0f)` | Aplica o estado atual da máquina: atribui sua velocidade e reproduz seu clip com seu loop, usando `blendOverride` como duração da mescla se não for negativo ou a do estado nos demais casos. |
| `int indiceClipCacheado(const DatosEsqueleto & esqueleto,const std::string & nombre,IndiceClipCacheado & cache) const` | Retorna o índice do clip com esse nome usando `cache` se ele guarda o mesmo nome; caso contrário, o resolve com `resolverIndiceClip` e o guarda. |
| `void evaluarEsqueleto(const DatosEsqueleto & esqueleto,float deltaTime,bool conservar)` | Avança a máquina de estados e o tempo do clip, avalia a pose e aplica a máscara de ossos ocultos. Com `conservar` usa e completa os dados derivados do esqueleto conservado; sem ele os calcula a cada chamada. |
| `void calcularMascaraOcultos(const DatosEsqueleto & esqueleto)` | Marca na máscara de nós ocultos os nós cujo nome está na lista de ossos ocultos e seus descendentes. |
| `void olvidarEsqueleto()` | Descarta o esqueleto conservado e seus dados derivados: cache do avaliador, índices de clip, mapa de ossos e máscara. |

#### `struct AnimadorEsqueletico::IndiceClipCacheado`

Índice de clip resolvido para um nome sobre o esqueleto conservado, com o nome e se é válido.

### [`Objetos/Componentes/Efectos/AnimadorEsqueletico.cpp`](../../FunshiEngineGL/src/Objetos/Componentes/Efectos/AnimadorEsqueletico.cpp)

#### Funções livres e internas

| Função | Descrição |
|---|---|
| `std::string recortarEspacios(const std::string & s)` | Retorna uma cópia da string sem os espaços em branco iniciais nem finais. |

### [`Objetos/Componentes/Efectos/AnimadorTransform.h`](../../FunshiEngineGL/src/Objetos/Componentes/Efectos/AnimadorTransform.h)

#### `class AnimadorTransform`

Componente que reproduz um `ClipAnimacion` (`.anim.json`) interpolando posição, rotação e escala sobre o `Transform` do objeto a cada quadro de jogo, com velocidade, loop e uma máquina de estados opcional (`.animgraph.json`). O clip carregado e o tempo não são serializados; o clip é lido novamente ao carregar a cena.

| Função | Descrição |
|---|---|
| `AnimadorTransform()` | Construtor padrão: velocidade 1, loop ativo, reproduzindo e sem clip nem grafo. |
| `const std::string & rutaClip() const` | Retorna o caminho do clipe JSON. |
| `void setRutaClip(const std::string & ruta)` | Atribui o caminho do clipe, reinicia o tempo e recarrega o clipe a partir do disco; se falhar, o motivo fica em `errorClip`. |
| `void setClipEnMemoria(std::shared_ptr<const ClipAnimacion> clip)` | Usa o clipe dado sem ler o disco, reinicia o tempo, apaga o erro e adota o loop do clipe. |
| `const std::shared_ptr<const ClipAnimacion> & clip() const` | Retorna o clipe carregado, ou um ponteiro nulo se não houver. |
| `const std::string & errorClip() const` | Retorna o motivo da última falha ao carregar o clipe, ou uma string vazia. |
| `float velocidad() const` | Retorna o multiplicador de velocidade de reprodução. |
| `void setVelocidad(float velocidad)` | Atribui a velocidade de reprodução limitada a [0, 100]; ignora valores não finitos. |
| `bool bucle() const` | Retorna `true` se o clip se repete em loop. |
| `void setBucle(bool bucle)` | Ativa ou desativa a repetição em loop. |
| `bool reproduciendo() const` | Retorna `true` se o animador avança o tempo. |
| `void setReproduciendo(bool reproduciendo)` | Inicia ou interrompe o avanço do tempo. |
| `float tiempoActual() const` | Retorna o tempo de reprodução em segundos. |
| `void setTiempoActual(float tiempo)` | Atribui o tempo de reprodução limitado entre 0 e a duração do clipe; os valores não finitos ou negativos são tratados como 0. |
| `float duracion() const` | Retorna a duração do clipe em segundos, ou 0 se não houver clipe. |
| `void reiniciar()` | Define o tempo como 0 e apaga a marca de clipe finalizado. |
| `const std::string & rutaGrafoEstado() const` | Retorna o caminho do grafo de estados, vazio se não for usado. |
| `void setRutaGrafoEstado(const std::string & ruta)` | Atribui o caminho do grafo de estados e o recarrega a partir do disco. |
| `void setGrafoEnMemoria(std::shared_ptr<const GrafoAnimacion> grafo)` | Usa o grafo dado sem ler o disco: reinicia a máquina de estados com ele e aplica seu estado inicial. |
| `const std::shared_ptr<const GrafoAnimacion> & grafo() const` | Retorna o grafo de estados carregado, ou um ponteiro nulo se não houver. |
| `const std::string & errorGrafo() const` | Retorna o motivo da última falha ao carregar o grafo, ou uma string vazia. |
| `void recargarGrafoEstado()` | Descarta o grafo atual e, se houver caminho, carrega-o a partir do JSON convertido em absoluto; em caso de sucesso, reinicia a máquina e aplica o estado inicial e, em caso de erro, guarda o motivo e deixa a máquina sem grafo. |
| `MaquinaEstadosAnimacion & maquinaEstados()` | Retorna uma referência modificável à máquina de estados de animação. |
| `const MaquinaEstadosAnimacion & maquinaEstados() const` | Retorna uma referência constante à máquina de estados de animação. |
| `void setParamBool(const std::string & nombre,bool valor)` | Atribui um parâmetro booleano da máquina de estados. |
| `void setParamInt(const std::string & nombre,int valor)` | Atribui um parâmetro inteiro da máquina de estados. |
| `void setParamFloat(const std::string & nombre,float valor)` | Atribui um parâmetro de ponto flutuante da máquina de estados. |
| `void dispararTrigger(const std::string & nombre)` | Dispara um trigger da máquina de estados. |
| `std::string nombreEstadoActual() const` | Retorna o nome do estado atual da máquina de estados. |
| `void aplicarPoseActual(GameObject & owner) const` | Avalia o clip no tempo atual e aplica ao `Transform` do objeto a posição, a rotação e a escala definidas pela pose, sem avançar o tempo; se a posição ou a rotação mudaram, sincroniza o `RigidBody` com a física. |
| `void onUpdate(GameObject & owner,float deltaTime) override` | Avalia as transições da máquina de estados, avança o tempo de acordo com a velocidade (em loop ou até o final, marcando o clipe como finalizado) e aplica a pose ao `Transform`. |
| `void serializeComponent(std::ostream * file) override` | Escreve em binário o marcador do componente, a velocidade, o loop, a reprodução e os caminhos relativos do clipe e do grafo. |
| `void deserializeComponent(std::istream * file) override` | Lê velocidade, loop, reprodução, caminho do clipe e, com o marcador `V2`, o caminho do grafo; se não reconhecer o marcador, rebobina o fluxo e deixa os valores padrão. Reinicia o tempo sem carregar o clipe. |
| `void onLoaded(GameObject & owner) override` | Ao carregar a cena, recarrega o grafo de estados se houver caminho; caso contrário, recarrega o clipe. |
| `void recargarClip()` | Descarta o clipe e, se houver caminho, carrega-o a partir do JSON convertido em absoluto; se falhar, guarda o motivo em `errorClip`. |
| `void aplicarEstadoActual()` | Aplica o estado atual da máquina: obtém sua velocidade e loop, reinicia o tempo e a reprodução e, se o estado indicar outro clip ou ainda não houver clip carregado, carrega-o. |

### [`Objetos/Componentes/Efectos/AnimadorTransform.cpp`](../../FunshiEngineGL/src/Objetos/Componentes/Efectos/AnimadorTransform.cpp)

#### Funções livres e internas

| Função | Descrição |
|---|---|
| `void escribirPath(std::ostream * file,const std::string & path)` | Escreve o comprimento da string como `uint32` seguido de seus bytes. |
| `void leerPath(std::istream * file,std::string & path)` | Lê uma string com prefixo de comprimento `uint32`; se ultrapassar 4096 bytes, pula-a e deixa `path` vazio. |

### [`Objetos/Componentes/Efectos/EfectoPantalla.h`](../../FunshiEngineGL/src/Objetos/Componentes/Efectos/EfectoPantalla.h)

#### `class EfectoPantalla`

Componente de pós-processamento com um shader do projeto, fixo em uma câmera ou limitado a uma zona (caixa ou esfera) do mundo. Seus dados são um `funshi::escena::EfectoPantalla`, serializado pela biblioteca de cena, e guarda em tempo de jogo o peso de mescla e o tempo visível.

| Função | Descrição |
|---|---|
| `const funshi::escena::EfectoPantalla & datos() const` | Retorna uma referência constante aos dados do efeito. |
| `funshi::escena::EfectoPantalla & datos()` | Retorna uma referência modificável aos dados do efeito. |
| `void fijarDatos(const funshi::escena::EfectoPantalla & datos)` | Substitui os dados do efeito. |
| `void serializeComponent(std::ostream * file) override` | Escreve uma cópia dos dados com caminhos relativos usando o formato de `funshi::escena` e `AdaptadorFlujo`. |
| `void deserializeComponent(std::istream * file) override` | Lê os dados com `AdaptadorFlujo`, torna seus caminhos absolutos e reinicia o peso e o tempo visível; se o bloco for ilegível, informa por `std::cerr` e usa valores padrão. |

### [`Objetos/Componentes/Efectos/EfectoPantalla.cpp`](../../FunshiEngineGL/src/Objetos/Componentes/Efectos/EfectoPantalla.cpp)

#### Funções livres e internas

| Função | Descrição |
|---|---|
| `void rutasParaGuardar(Datos & d)` | Converte em caminhos relativos à raiz de assets o caminho do shader e os dos parâmetros do tipo textura. |
| `void rutasAlCargar(Datos & d)` | Converte em caminhos absolutos o caminho do shader e os dos parâmetros do tipo textura que não estejam vazios. |

### [`Objetos/Componentes/Efectos/EmisorParticulas.h`](../../FunshiEngineGL/src/Objetos/Componentes/Efectos/EmisorParticulas.h)

#### `class EmisorParticulas`

Componente que emite partículas em um `SistemaParticulas` com os `ParametrosEmisor` editados no inspetor; um perfil de efeito opcional (JSON) substitui vida, velocidade, gravidade e atrito. Pode seguir a rotação do objeto e usar uma textura própria; o acumulador de emissão não é serializado.

| Função | Descrição |
|---|---|
| `EmisorParticulas()` | Construtor padrão: emissor ativo, sem seguir a rotação, sem perfil nem textura própria. |
| `ParametrosEmisor & parametros()` | Retorna uma referência modificável aos parâmetros do emissor. |
| `const ParametrosEmisor & parametros() const` | Retorna uma referência constante aos parâmetros do emissor. |
| `bool activa() const` | Retorna `true` se a emissão contínua estiver ativa. |
| `void setActiva(bool activa)` | Ativa ou desativa a emissão contínua. |
| `bool seguirRotacion() const` | Retorna `true` se a direção de emissão gira com o objeto. |
| `void setSeguirRotacion(bool seguir)` | Indica se a direção de emissão gira com o objeto. |
| `void setDireccion(float x,float y,float z)` | Atribui a direção de emissão normalizada; se o vetor for quase nulo, usa (0, 1, 0) e ignora componentes não finitas. |
| `const std::string & rutaPerfil() const` | Retorna o caminho do perfil de efeito, vazio se não tiver. |
| `void setRutaPerfil(const std::string & ruta)` | Atribui o caminho do perfil e volta a lê-lo; se falhar, fica sem perfil e com o motivo em `errorPerfil`. |
| `const std::string & texturaParticula() const` | Retorna o caminho da textura própria de partícula, vazio se for usada a do perfil. |
| `void setTexturaParticula(const std::string & ruta)` | Atribui o caminho da textura que substitui a do perfil ao renderizar. |
| `const std::shared_ptr<const PerfilParticula> & perfil() const` | Retorna o perfil carregado, ou um ponteiro nulo se não houver ou se não foi possível lê-lo. |
| `const std::string & errorPerfil() const` | Retorna o motivo da última falha ao ler o perfil, ou uma string vazia. |
| `std::size_t emitir(SistemaParticulas & sistema,const float origen[3],float deltaTime,float fraccionTasa=1.0f,const float * rotacionGlobalAxisAngle=nullptr)` | Acumula `deltaTime` vezes a taxa por segundo escalada por `fraccionTasa` (limitando o acumulado a 10) e emite uma partícula para cada unidade completa com os parâmetros efetivos e a rotação opcional. Retorna a quantidade emitida, ou 0 se o emissor estiver inativo ou a taxa for nula. |
| `std::size_t emitirRafaga(SistemaParticulas & sistema,const float origen[3],int cantidad,const float * rotacionGlobalAxisAngle=nullptr)` | Emite imediatamente até 1000 partículas em `origen` mesmo que a emissão contínua esteja desligada, aplicando o perfil e a rotação opcional. Retorna a quantidade emitida, ou 0 se `origen` for nulo ou `cantidad` não for positiva. |
| `void serializeComponent(std::ostream * file) override` | Escreve em binário o marcador do componente, todos os parâmetros do emissor, o estado ativo, os caminhos relativos do perfil e da textura e, se segue a rotação, essa opção. |
| `void deserializeComponent(std::istream * file) override` | Lê parâmetros, estado ativo e caminhos de perfil e textura, e com o marcador `V2` a opção de seguir a rotação; se não reconhecer o marcador, rebobina o fluxo e deixa os valores padrão. Não carrega o perfil. |
| `void onLoaded(GameObject & owner) override` | Ao carregar a cena, volta a ler o perfil de efeito a partir de seu caminho. |
| `void recargarPerfil()` | Descarta o perfil e, se houver caminho, carrega-o a partir do JSON convertido em absoluto; se falhar, guarda o motivo em `errorPerfil`. |

#### Funções livres e internas

| Função | Descrição |
|---|---|
| `float fraccionEmisionPorDistancia(float distancia,float sesgo)` | Retorna a fração da taxa de emissão para um emissor a `distancia` da câmera: 1 até 15 / `sesgo` unidades e depois inversamente proporcional à distância, com um mínimo de 0.1. Um `sesgo` não positivo é tomado como 1. |

### [`Objetos/Componentes/Efectos/EmisorParticulas.cpp`](../../FunshiEngineGL/src/Objetos/Componentes/Efectos/EmisorParticulas.cpp)

#### Funções livres e internas

| Função | Descrição |
|---|---|
| `void rotarVectorPorAxisAngle(float v[3],const float rot[4])` | Gira o vetor `v` segundo a fórmula de Rodrigues com a rotação eixo-ângulo `rot` (ângulo em graus seguido do eixo); não faz nada se `rot` for nulo, se o ângulo for quase zero ou não finito, ou se o eixo for nulo. |
| `void escribirPath(std::ostream * file,const std::string & path)` | Escreve `path` no fluxo binário como um comprimento `uint32_t` seguido de seus bytes. |
| `void leerPath(std::istream * file,std::string & path)` | Lê do fluxo binário um caminho escrito como comprimento `uint32_t` mais bytes. Se o comprimento ultrapassar `kMaxRutaPerfil`, pula o bloco e deixa `path` vazio para não desalinhar a leitura. |

### [`Objetos/Componentes/Efectos/SocketHueso.h`](../../FunshiEngineGL/src/Objetos/Componentes/Efectos/SocketHueso.h)

#### `class SocketHueso`

Componente que ancora a transformação global do objeto a um osso do `AnimadorEsqueletico` de seu pai; o `Transform` local atua como deslocamento em relação ao osso.

| Função | Descrição |
|---|---|
| `SocketHueso() = default` | Construtor padrão: ativo e sem nome de osso. |
| `const std::string & nombreHueso() const` | Retorna o nome do osso ao qual o objeto fica ancorado. |
| `void setNombreHueso(const std::string & nombre)` | Atribui o nome do osso ao qual o objeto é ancorado. |
| `bool activo() const` | Retorna `true` se a ancoragem estiver ativa. |
| `void setActivo(bool activo)` | Ativa ou desativa a ancoragem. |
| `void serializeComponent(std::ostream * file) override` | Escreve em binário o marcador do componente, o estado ativo e o nome do osso com prefixo de comprimento. |
| `void deserializeComponent(std::istream * file) override` | Lê o estado ativo e o nome do osso; se o marcador não coincidir, rebobina o que foi lido, e se o nome exceder 512 bytes, pula-o e o deixa vazio. |

## Objetos/Componentes/Escena

Componentes de cena que são anexados aos `GameObject`: `Transform` (posição, rotação eixo-ângulo e escala), `CameraComponent`, `Light`, `Grid` e `PropiedadesEscena` (luz ambiente, névoa, gravidade e fundo 2D da raiz). Cada um define sua serialização binária e expõe os dados lidos pela renderização, pela física e pelo editor.

### [`Objetos/Componentes/Escena/CameraComponent.h`](../../FunshiEngineGL/src/Objetos/Componentes/Escena/CameraComponent.h)

#### `class CameraComponent`

Componente de câmera anexado a um `GameObject`. Deriva a posição e a orientação da vista do `Transform` global do dono, implementa a navegação FPS, o deslocamento no plano da vista e a órbita escrevendo o resultado de volta no `Transform`, e gera as matrizes de vista e de projeção perspectiva, ortográfica e de primeiro plano.

| Função | Descrição |
|---|---|
| `Transform * getLocalTransform() const` | Retorna o `Transform` local do dono, ou `nullptr` se não houver dono. |
| `void leerDesdeTransform()` | Lê a posição do `Transform` global do dono, rotaciona os vetores para frente e para cima com sua rotação, reconstrói yaw e pitch em graus (pitch limitado a ±89°) e recalcula o vetor esquerdo; sem `Transform`, restabelece a orientação padrão na origem. |
| `void calculardireccion()` | Recalcula o vetor de direção normalizado a partir de yaw e pitch e o vetor esquerdo como produto vetorial com o vetor para cima. |
| `void escribirATransform()` | Constrói a matriz de mundo translação vezes yaw vezes pitch vezes a escala local, converte-a para espaço local com a inversa do `Transform` global do pai (se for finita e não for identidade) e a decompõe no `Transform` local do dono. |
| `void sincronizarConTransform()` | Atualiza o estado interno da vista a partir do `Transform` global do dono. |
| `void serializeComponent(std::ostream * file) override` | Escreve a marca `CAM2`, a versão e os campos FOV, planos próximo e distante, velocidade, pré-visualização, projeção e tamanho ortográfico; adiciona o plano próximo e o FOV de primeiro plano (versão 3) apenas se forem diferentes dos valores padrão. |
| `void deserializeComponent(std::istream * file) override` | Lê o bloco da câmera: com a marca `CAM2` lê os campos de projeção e, a partir da versão 3, os de primeiro plano; sem a marca retrocede e lê FOV, planos, velocidade e pré-visualização, deixando perspectiva e tamanho ortográfico 5. |
| `CameraComponent()` | Constrói a câmera olhando para -Z com +Y para cima, em perspectiva com FOV de 45°, planos 0.1 e 1000 e velocidade 5. |
| `void setUp(GameObject * objeto)` | Define o `GameObject` dono da câmera. |
| `void onLoaded(GameObject & owner) override` | Ao terminar o carregamento, vincula o dono e deriva o estado da visão a partir de seu `Transform` global. |
| `void refreshFromTransform()` | Força a leitura da posição e da direção a partir do `Transform` global do dono. |
| `void getViewMatrix(float * outMatrix) const` | Relê o `Transform` do dono e escreve em `outMatrix` a matriz de visão `lookAt` de 16 floats. |
| `void getProjectionMatrix(float * outMatrix,float aspect) const` | Escreve em `outMatrix` a matriz de projeção para o `aspect` informado usando o plano distante da câmera. |
| `void getProjectionMatrix(float * outMatrix,float aspect,float limiteFarPlane) const` | Escreve em `outMatrix` a projeção: ortográfica com meia altura `orthoSize` e meia largura `orthoSize * aspect`, ou perspectiva com o FOV e o plano distante limitado por `limiteFarPlane` (sem descer abaixo do próximo mais 0.01). |
| `void getViewmodelProjectionMatrix(float * outMatrix,float aspect) const` | Escreve em `outMatrix` a projeção da camada de primeiro plano: perspectiva com o FOV de primeiro plano (ou o da câmera se for menor ou igual a 1), plano próximo de primeiro plano limitado a [0.0005, 0.5] e distante de pelo menos 30; em ortográfica usa a projeção normal. |
| `void moverDireccion(const float direccion[3],float dt)` | Move a câmera de acordo com o vetor [direita, cima, frente] em seus eixos locais, escalado por `speed * dt`, e escreve o resultado no `Transform`. |
| `void desplazarPlanoVista(float deltaDerecha,float deltaArriba)` | Desloca a câmera em unidades de mundo sobre seus eixos direita e cima, sem aplicar velocidade nem tempo, e escreve o resultado no `Transform`. |
| `void updateYaw(float dYawX,float dYawY)` | Soma os deltas de yaw e pitch em graus (pitch limitado a ±89°), recalcula a direção e escreve a orientação no `Transform`. |
| `float orbitAround(const float * origen,float radio,float dYawX,float dYawY)` | Gira a câmera horizontalmente ao redor de `origen` somando `dYawX` e a posiciona sobre o círculo XZ do raio fornecido, mantendo sua altura e olhando para a origem; `dYawY` não é aplicado. Retorna o raio usado, limitado a [`radioMin`, `radioMax`]. |
| `const float * getPosition() const` | Retorna um ponteiro para a posição interna da câmera (3 floats). |
| `void setPosition(const float pos[3])` | Copia a posição interna da câmera sem escrevê-la no `Transform`. |
| `const float * getDirection() const` | Retorna um ponteiro para o vetor de direção interno (3 floats). |
| `float getYawX() const` | Retorna o yaw horizontal em graus. |
| `float getFov() const` | Retorna o campo de visão vertical em graus. |
| `void setFov(float v)` | Define o campo de visão vertical em graus. |
| `Projection getProjection() const` | Retorna o tipo de projeção. |
| `void setProjection(Projection v)` | Define o tipo de projeção. |
| `float getOrthoSize() const` | Retorna a meia altura do volume ortográfico em unidades de mundo. |
| `void setOrthoSize(float v)` | Define a meia altura do volume ortográfico em unidades de mundo. |
| `float getNearPlane() const` | Retorna a distância do plano próximo. |
| `void setNearPlane(float v)` | Define a distância do plano próximo. |
| `float getFarPlane() const` | Retorna a distância do plano distante. |
| `void setFarPlane(float v)` | Define a distância do plano distante. |
| `float getNearPrimerPlano() const` | Retorna o plano próximo da projeção de primeiro plano. |
| `void setNearPrimerPlano(float v)` | Define o plano próximo de primeiro plano com um mínimo de 0.0005. |
| `float getFovPrimerPlano() const` | Retorna o FOV da projeção de primeiro plano em graus (0 usa o FOV da câmera). |
| `void setFovPrimerPlano(float v)` | Define o FOV de primeiro plano: 0 se o valor for menor ou igual a zero; caso contrário, limita-o a [15, 120] graus. |
| `float getSpeed() const` | Retorna a velocidade de navegação em unidades por segundo. |
| `void setSpeed(float v)` | Define a velocidade de navegação em unidades por segundo. |
| `bool getPintar() const` | Indica se a cena é renderizada a partir desta câmera em uma textura para ser mostrada como pré-visualização. |
| `void setPintar(bool v)` | Ativa ou desativa a pré-visualização desta câmera. |

#### `enum CameraComponent::Projection`

Tipo de projeção da câmera: `Perspective` (0) ou `Orthographic` (1); o valor inteiro é o que é serializado.

### [`Objetos/Componentes/Escena/CameraComponent.cpp`](../../FunshiEngineGL/src/Objetos/Componentes/Escena/CameraComponent.cpp)

#### Funções livres e internas

| Função | Descrição |
|---|---|
| `void rotarVector(const float * vec,float anguloGrados,const float * eje,float out[3])` | Gira `vec` pelo ângulo em graus em torno de `eje` com a fórmula de Rodrigues e escreve o resultado em `out`; se o ângulo for zero ou o eixo for quase nulo, copia o vetor sem girar. |

### [`Objetos/Componentes/Escena/Grid.h`](../../FunshiEngineGL/src/Objetos/Componentes/Escena/Grid.h)

#### `class Grid`

Componente de grade do chão da cena: guarda visibilidade e cor RGB, lidas pelo renderer da grade; é posicionado com o `Transform` de seu objeto. Os campos `tam` e `separacion` são serializados, mas não intervêm no desenho, que usa uma grade infinita de densidade fixa.

| Função | Descrição |
|---|---|
| `void serializeComponent(std::ostream * file) override` | Escreve a marca `GRD1`, a versão, o tamanho da carga e os campos visibilidade, cor, tamanho e espaçamento. |
| `void deserializeComponent(std::istream * file) override` | Lê o bloco da grade: com a marca `GRD1` valida versão e tamanho (marca erro no fluxo se forem insuficientes), lê os campos e pula os dados adicionais; sem a marca volta ao início e lê os campos sem cabeçalho. |
| `Grid() = default` | Construtor padrão: grade visível com a cor padrão, tamanho 70 e espaçamento 1. |
| `bool getVisible() const` | Indica se a grade é visível. |
| `void setVisible(bool value)` | Mostra ou oculta a grade. |
| `const float * getColor() const` | Retorna um ponteiro para a cor RGB interna da grade. |
| `void setColor(float r,float g,float b)` | Define a cor RGB da grade. |
| `float getTam() const` | Retorna o valor serializado `tam`. |
| `void setTam(float value)` | Define o valor serializado `tam`. |
| `float getSeparacion() const` | Retorna o valor serializado `separacion`. |
| `void setSeparacion(float value)` | Define o valor serializado `separacion`. |

### [`Objetos/Componentes/Escena/Light.h`](../../FunshiEngineGL/src/Objetos/Componentes/Escena/Light.h)

#### `enum LightType`

Tipo de luz: `DIRECTIONAL`, `POINT` ou `SPOT`.

#### `class Light`

Componente de luz anexado a um `GameObject`, cuja posição e direção são derivadas do `Transform` do dono. Guarda o tipo, as cores ambiente, difusa e especular, os coeficientes de atenuação constante, linear e quadrática e o ângulo de corte do foco.

| Função | Descrição |
|---|---|
| `void serializeComponent(std::ostream * file) override` | Escreve a marca `LGT1`, a versão, o tamanho da carga, o tipo como inteiro de 32 bits, as três cores, a atenuação e o ângulo de corte. |
| `void deserializeComponent(std::istream * file) override` | Lê o bloco da luz: com a marca `LGT1` valida versão e tamanho (marca erro no fluxo se forem insuficientes), lê os campos e pula os dados adicionais; sem a marca volta ao início e lê os campos sem cabeçalho. |
| `Light()` | Construtor padrão: luz direcional branca com ambiente 0.1, atenuação (1, 0.09, 0.032) e corte de 45°. |
| `LightType getType() const` | Retorna o tipo de luz. |
| `void setType(LightType value)` | Define o tipo de luz. |
| `const float * getAmbient() const` | Retorna um ponteiro para a cor ambiente RGB. |
| `const float * getDiffuse() const` | Retorna um ponteiro para a cor difusa RGB. |
| `const float * getSpecular() const` | Retorna um ponteiro para a cor especular RGB. |
| `void setAmbient(float r,float g,float b)` | Define a cor ambiente RGB. |
| `void setDiffuse(float r,float g,float b)` | Define a cor difusa RGB. |
| `void setSpecular(float r,float g,float b)` | Define a cor especular RGB. |
| `float getConstant() const` | Retorna o coeficiente de atenuação constante. |
| `float getLinear() const` | Retorna o coeficiente de atenuação linear. |
| `float getQuadratic() const` | Retorna o coeficiente de atenuação quadrática. |
| `void setAttenuation(float c,float l,float q)` | Define os coeficientes de atenuação constante, linear e quadrática. |
| `float getSpotCutOff() const` | Retorna o ângulo de corte do holofote em graus. |
| `void setSpotCutOff(float angle)` | Define o ângulo de corte do spot em graus. |

### [`Objetos/Componentes/Escena/PropiedadesEscena.h`](../../FunshiEngineGL/src/Objetos/Componentes/Escena/PropiedadesEscena.h)

#### `class PropiedadesEscena`

Componente da raiz da cena com a luz ambiente, a neblina (ativação, cor e distâncias), a gravidade e o fundo 2D próprio. Envolve `funshi::escena::PropiedadesEscena`, valida os valores ao defini-los e é serializado com o formato de `FunshiEngineSceneSerialization`.

| Função | Descrição |
|---|---|
| `void serializeComponent(std::ostream * file) override` | Codifica os dados com o escritor de `funshi::escena` e os escreve no fluxo. |
| `void deserializeComponent(std::istream * file) override` | Lê os dados com o leitor de `funshi::escena`; se o bloco não puder ser lido, informa por `stderr` e restabelece os valores padrão. |
| `PropiedadesEscena() = default` | Construtor padrão: valores padrão de `funshi::escena::PropiedadesEscena`. |
| `const funshi::escena::PropiedadesEscena & datos() const` | Retorna os dados completos das propriedades de cena. |
| `void fijarDatos(const funshi::escena::PropiedadesEscena & datos)` | Substitui todos os dados sem validá-los. |
| `const float * luzAmbiente() const` | Retorna um ponteiro para a cor RGB da luz ambiente. |
| `void fijarLuzAmbiente(float r,float g,float b)` | Define a luz ambiente com cada canal limitado a [0, 1]. |
| `bool nieblaActiva() const` | Indica se a neblina fica ativa. |
| `void fijarNieblaActiva(bool activa)` | Ativa ou desativa a névoa. |
| `const float * nieblaColor() const` | Retorna um ponteiro para a cor RGB da neblina. |
| `void fijarNieblaColor(float r,float g,float b)` | Define a cor da névoa com cada canal limitado a [0, 1]. |
| `float nieblaInicio() const` | Retorna a distância em que a neblina começa. |
| `float nieblaFin() const` | Retorna a distância em que a neblina é total. |
| `void fijarNieblaDistancias(float inicio,float fin)` | Define as distâncias da névoa: conserva o valor anterior se algum não for finito, o início não desce abaixo de 0 e o fim fica pelo menos 0.01 depois do início. |
| `const float * gravedad() const` | Retorna um ponteiro para o vetor de gravidade da cena. |
| `void fijarGravedad(float x,float y,float z)` | Define o vetor de gravidade, substituindo por 0 os componentes não finitos. |
| `bool fondo2DPropio() const` | Indica se a cena 2D usa uma cor de fundo própria. |
| `void fijarFondo2DPropio(bool propio)` | Ativa ou desativa a cor de fundo própria da cena 2D. |
| `const float * fondo2D() const` | Retorna um ponteiro para a cor RGB do fundo 2D. |
| `void fijarFondo2D(float r,float g,float b)` | Define a cor do fundo 2D com cada canal limitado a [0, 1]. |
| `void tomarNieblaDe(const Skybox & skybox)` | Copia a ativação, a cor e as distâncias de névoa de um `Skybox`, validando-as da mesma forma que os setters; é usado quando a cena não traz esse componente. |

### [`Objetos/Componentes/Escena/PropiedadesEscena.cpp`](../../FunshiEngineGL/src/Objetos/Componentes/Escena/PropiedadesEscena.cpp)

#### Funções livres e internas

| Função | Descrição |
|---|---|
| `float finito(float v,float porDefecto)` | Retorna `v` se for finito, ou `porDefecto` caso contrário. |
| `float color01(float v)` | Retorna o valor limitado a [0, 1], tratando os não finitos como 0. |

### [`Objetos/Componentes/Escena/Transform.h`](../../FunshiEngineGL/src/Objetos/Componentes/Escena/Transform.h)

#### `class Transform`

Componente de transformação local de um objeto: translação, rotação como ângulo em graus mais eixo e escala, a flag `childsFreeze` (é serializada) e `gizmoHabilitado` (somente editor, não é serializada). Os valores só são escritos com os setters ou pela leitura do binário; os getters retornam arrays somente leitura e cada mudança toma uma revisão nova.

| Função | Descrição |
|---|---|
| `void serializeComponent(std::ostream * fileNamePathContentObject) override` | Converte o transform em `funshi::escena::Transform` e o escreve com o codec de `FunshiEngineSceneSerialization`. |
| `void deserializeComponent(std::istream * fileNamePathContentObject) override` | Lê um `funshi::escena::Transform` com o codec de `FunshiEngineSceneSerialization` (com a marca `TRF2` ou sem ela) e o aplica. |
| `funshi::escena::Transform aDatosEscena() const` | Retorna os dados do transform como `funshi::escena::Transform`: posição, rotação, escala e congelamento dos filhos. |
| `void desdeDatosEscena(const funshi::escena::Transform & datos)` | Copia posição, rotação, escala e congelamento de filhos a partir de um `funshi::escena::Transform`, atualiza as cópias retornadas pelos getters e toma uma revisão nova se a posição, a rotação ou a escala mudou. |
| `void marcarCambio()` | Toma uma revisão nova do contador global (atômico). |
| `Transform()` | Constrói um transform identidade: translação 0, escala 1 e rotação nula. |
| `void setTranslatef(float x,float y,float z)` | Define a translação e atualiza a cópia retornada por `getTranslatef`; toma uma revisão nova se algum valor mudou (comparado bit a bit). |
| `void setRotatef(float angle,float x,float y,float z)` | Define a rotação como ângulo em graus e eixo (x, y, z) e atualiza a cópia retornada por `getRotatef`; toma uma revisão nova se algum valor mudou (comparado bit a bit). |
| `void setScalef(float x,float y,float z)` | Define a escala e atualiza a cópia retornada por `getScalef`; toma uma revisão nova se algum valor mudou (comparado bit a bit). |
| `const float * getTranslatef() const` | Retorna a translação (3 floats), somente leitura. |
| `const float * getScalef() const` | Retorna a escala (3 floats), somente leitura. |
| `const float * getRotatef() const` | Retorna a rotação (ângulo e eixo, 4 floats), somente leitura. |
| `std::uint64_t getRevision() const` | Retorna a revisão da posição, da rotação e da escala: um número de um contador global do processo tomado cada vez que um setter ou a leitura do binário mudam algum valor, de modo que dois `Transform` com a mesma revisão têm os mesmos valores (a cópia de um `Transform` copia sua revisão). 0 é um `Transform` com os valores padrão que nunca mudou. |
| `static std::uint64_t revisionGlobal()` | Retorna a última revisão entregue pelo contador global: muda cada vez que muda qualquer `Transform` do processo. |

#### Funções livres e internas

| Função | Descrição |
|---|---|
| `void buildMatrixFromTransform(const class Transform * t,float outMatrix[16])` | Escreve em `outMatrix` a matriz translação vezes rotação eixo-ângulo (se o eixo não for quase nulo) vezes escala do `Transform`, em ordem de colunas de 16 floats. |
| `void decomposeMatrixToTransform(float inMatrix[16],class Transform * t)` | Decompõe a matriz em translação, rotação eixo-ângulo e escala e as escreve no `Transform`. Não modifica nada se a matriz ou o resultado tiverem valores não finitos; se uma coluna tiver escala quase nula, define translação, rotação nula e essa escala em 0. |

### [`Objetos/Componentes/Escena/Transform.cpp`](../../FunshiEngineGL/src/Objetos/Componentes/Escena/Transform.cpp)

#### Funções livres e internas

| Função | Descrição |
|---|---|
| `bool difieren(const float * a,const float * b,std::size_t n)` | Devolve `true` se os `n` floats de `a` e `b` diferem em algum bit (comparação com `memcmp`). |

## Objetos/Componentes/Interfaz

Componentes de interface de usuário do jogo que são anexados a objetos da cena. Inclui os componentes do Canvas nativo (tela, transformações retangulares, imagens, painéis, textos, botões, grupos e controles), o componente de interface HTML ancorada à área de jogo e o componente unificado `InterfazGrafica`, que combina camadas nativas, web e Kotlin com estado compartilhado.

### [`Objetos/Componentes/Interfaz/CanvasUI.h`](../../FunshiEngineGL/src/Objetos/Componentes/Interfaz/CanvasUI.h)

#### `class ComponenteUI`

Template base dos componentes do Canvas que guardam uma struct de dados da biblioteca de serialização de cenas (`funshi::escena`). Serializa e desserializa esses dados com os codecs da biblioteca, ajusta os caminhos de arquivo entre relativos e absolutos e expõe acesso de leitura e escrita aos dados.

| Função | Descrição |
|---|---|
| `void serializeComponent(std::ostream * file) override` | Copia os dados, converte seus caminhos em relativos e os escreve no fluxo com o codec da biblioteca de cenas por meio de `AdaptadorFlujo`. |
| `void deserializeComponent(std::istream * file) override` | Lê os dados do fluxo com o codec da biblioteca de cenas e converte seus caminhos em absolutos. Se o bloco for ilegível, escreve um aviso em `std::cerr` e deixa os valores padrão. |
| `const Datos & datos() const` | Retorna uma referência constante aos dados do componente. |
| `Datos & datos()` | Retorna uma referência modificável aos dados do componente. |
| `void fijarDatos(const Datos & datos)` | Substitui os dados do componente por uma cópia de `datos`. |

#### `class Canvas`

Componente raiz de um Canvas: o objeto que o possui e seus descendentes com `RectTransformUI` e um componente visual formam a interface, desenhada na ordem da hierarquia. Além de seus dados serializáveis, mantém o estado de jogo não persistido: o `LienzoUI` com os widgets gerados no último frame e o `SistemaUI` com a interação do mouse.

| Função | Descrição |
|---|---|
| `LienzoUI & lienzo()` | Retorna a tela com os widgets gerados a partir dos elementos do Canvas. |
| `const LienzoUI & lienzo() const` | Retorna a tela com os widgets gerados, em modo somente leitura. |
| `SistemaUI & sistema()` | Retorna o sistema de interação que registra qual widget tem o mouse. |
| `const SistemaUI & sistema() const` | Retorna o sistema de interação do Canvas, em modo somente leitura. |

#### `class RectTransformUI`

Componente de elemento de Canvas com a transformação retangular do elemento (ancoragem, posição e tamanho) definida por `funshi::escena::RectTransformUI`.

#### `class ImagenUI`

Componente visual de Canvas que desenha uma imagem com os dados de `funshi::escena::ImagenUI`, incluindo um caminho de textura salvo como relativo aos assets do projeto.

#### `class PanelUI`

Componente visual de Canvas que desenha um painel retangular com os dados de `funshi::escena::PanelUI`.

#### `class TextoUI`

Componente visual de Canvas que desenha um texto com os dados de `funshi::escena::TextoUI`.

#### `class BotonUI`

Componente visual de Canvas que representa um botão interativo com os dados de `funshi::escena::BotonUI`.

#### `struct DatosGrupoUI`

Dados de `GrupoUI`: opacidade `alfa` (1 por padrão), se os descendentes são interativos e se o grupo bloqueia o mouse.

#### `class GrupoUI`

Componente de Canvas que aplica a todos os descendentes de seu elemento uma opacidade e uma interatividade herdadas, sem modificar suas cores próprias. É serializado em um formato binário com assinatura `FUG1`.

| Função | Descrição |
|---|---|
| `const DatosGrupoUI & datos() const` | Retorna uma referência constante aos dados do grupo. |
| `DatosGrupoUI & datos()` | Retorna uma referência modificável aos dados do grupo. |
| `void fijarDatos(const DatosGrupoUI & d)` | Substitui os dados do grupo. |
| `void serializeComponent(std::ostream * file) override` | Escreve a assinatura `FUG1`, a versão do formato, o alfa e os indicadores de interatividade e de bloqueio do mouse como bytes. |
| `void deserializeComponent(std::istream * file) override` | Restabelece os valores padrão e, se a assinatura e a versão forem válidas, lê o alfa (limitado a [0, 1]) e os indicadores de interatividade e bloqueio de mouse. |

#### `struct DatosDeslizadorUI`

Dados de `DeslizadorUI`: valores mínimo, máximo e atual, passo de ajuste (0 para contínuo), se é interativo e as cores de fundo, preenchimento e alça.

#### `class DeslizadorUI`

Controle nativo de Canvas que representa um controle deslizante horizontal. É serializado em um formato binário com assinatura `FUD1`.

| Função | Descrição |
|---|---|
| `const DatosDeslizadorUI & datos() const` | Retorna uma referência constante aos dados do controle deslizante. |
| `DatosDeslizadorUI & datos()` | Retorna uma referência modificável aos dados do controle deslizante. |
| `void fijarDatos(const DatosDeslizadorUI & d)` | Substitui os dados do controle deslizante. |
| `void serializeComponent(std::ostream * file) override` | Escreve a assinatura `FUD1`, a versão, o intervalo, o valor, o passo, o indicador de interatividade e as três cores do controle deslizante. |
| `void deserializeComponent(std::istream * file) override` | Restabelece os valores padrão e, se a assinatura e a versão forem válidas, lê o intervalo, o valor, o passo, a interatividade e as cores do controle deslizante. |

#### `struct DatosCasillaUI`

Dados de `CasillaUI`: se é marcada, se é interativa, o texto do rótulo, o tamanho da fonte e as cores de fundo, marca e texto.

#### `class CasillaUI`

Controle nativo de Canvas que representa uma caixa de seleção com rótulo. É serializado em um formato binário com assinatura `FUC1`.

| Função | Descrição |
|---|---|
| `const DatosCasillaUI & datos() const` | Retorna uma referência constante aos dados da caixa de seleção. |
| `DatosCasillaUI & datos()` | Retorna uma referência modificável aos dados da caixa de seleção. |
| `void fijarDatos(const DatosCasillaUI & d)` | Substitui os dados da caixa de seleção. |
| `void serializeComponent(std::ostream * file) override` | Escreve a assinatura `FUC1`, a versão, os indicadores de marcada e interativa, o texto, o tamanho da fonte e as cores da caixa de seleção. |
| `void deserializeComponent(std::istream * file) override` | Restabelece os valores padrão e, se a assinatura e a versão forem válidas, lê os indicadores, o texto, o tamanho de fonte e as cores; interrompe se o texto não puder ser lido. |

#### `struct DatosDesplegableUI`

Dados de `DesplegableUI`: lista de opções, índice selecionado, se é interativo, tamanho da fonte e cores de fundo, lista, destaque e texto.

#### `class DesplegableUI`

Controle nativo de Canvas que representa uma lista suspensa de opções. É serializado em um formato binário com assinatura `FUL1`.

| Função | Descrição |
|---|---|
| `const DatosDesplegableUI & datos() const` | Retorna uma referência constante aos dados da lista suspensa. |
| `DatosDesplegableUI & datos()` | Retorna uma referência modificável aos dados da lista suspensa. |
| `void fijarDatos(const DatosDesplegableUI & d)` | Substitui os dados da lista suspensa. |
| `void serializeComponent(std::ostream * file) override` | Escreve a assinatura `FUL1`, a versão, a quantidade e o texto de cada opção, o índice selecionado, a interatividade, o tamanho da fonte e as quatro cores. |
| `void deserializeComponent(std::istream * file) override` | Restabelece os valores padrão e, se a assinatura e a versão forem válidas, lê até 1024 opções, o índice selecionado, a interatividade, o tamanho de fonte e as cores; interrompe se alguma opção não puder ser lida. |

#### Funções livres e internas

| Função | Descrição |
|---|---|
| `template<typename Datos> void rutasParaGuardar(Datos &)` | Template genérico que não modifica os dados: os tipos de dados de Canvas sem caminhos de arquivo não exigem conversão ao salvar. |
| `template<typename Datos> void rutasAlCargar(Datos &)` | Template genérico que não modifica os dados: os tipos de dados de Canvas sem caminhos de arquivo não exigem conversão ao carregar. |
| `void rutasParaGuardar(funshi::escena::ImagenUI & datos)` | Converte o caminho de textura dos dados de `ImagenUI` em um caminho relativo à raiz de assets do projeto para salvá-lo na cena. |
| `void rutasAlCargar(funshi::escena::ImagenUI & datos)` | Se o caminho de textura dos dados de `ImagenUI` não estiver vazio, converte-o em caminho absoluto após carregá-lo da cena. |
| `GameObject * canvasQueContiene(GameObject & objeto)` | Percorre `objeto` e seus ancestrais e retorna o primeiro que tem um componente `Canvas`, ou `nullptr` se nenhum o tiver. |

### [`Objetos/Componentes/Interfaz/CanvasUI.cpp`](../../FunshiEngineGL/src/Objetos/Componentes/Interfaz/CanvasUI.cpp)

#### Funções livres e internas

| Função | Descrição |
|---|---|
| `void escribirStr(std::ostream * f,const std::string & s)` | Escreve no fluxo o comprimento da string como inteiro sem sinal de 32 bits seguido de seus bytes. |
| `bool leerStr(std::istream * f,std::string & out,std::uint32_t limite=65536u)` | Lê do fluxo uma string precedida por seu comprimento de 32 bits e a guarda em `out`. Retorna `false` se a leitura falhar ou se o comprimento ultrapassar `limite` (65536 por padrão). |

### [`Objetos/Componentes/Interfaz/InterfaceComponent.h`](../../FunshiEngineGL/src/Objetos/Componentes/Interfaz/InterfaceComponent.h)

#### `enum AnclaInterfaz`

Posição de ancoragem de uma interface em relação à área de jogo, em uma grade de três por três: `ArribaIzquierda`, `ArribaCentro`, `ArribaDerecha`, `MedioIzquierda`, `Centro`, `MedioDerecha`, `AbajoIzquierda`, `AbajoCentro` e `AbajoDerecha`. Seu valor numérico é serializado.

#### `class InterfaceComponent`

Componente que associa a um objeto uma interface de jogador definida em um arquivo `.html` do projeto, exibida como HUD diante da câmera principal no modo de jogo. Guarda o caminho, se ela se encontra ativa, a âncora, o deslocamento, o tamanho automático ou fixo e a ordem de empilhamento `z` entre interfaces.

| Função | Descrição |
|---|---|
| `void serializeComponent(std::ostream * file) override` | Escreve uma marca de formato, o caminho do HTML relativo aos assets do projeto, o indicador de ativa, a âncora, o deslocamento, o modo de tamanho, o tamanho e `z`. |
| `void deserializeComponent(std::istream * file) override` | Lê a marca de formato e, se presente, o caminho (convertido em absoluto, máximo 4096 bytes), a ativação, a âncora (Centro se for inválida), o deslocamento, o tamanho e `z`. Sem a marca, interpreta o cabeçalho como o comprimento de um nome de asset de até 256 bytes e o carrega como caminho, deixando o restante com o padrão. |
| `InterfaceComponent() = default` | Construtor padrão: sem caminho, ativa, ancorada ao centro, sem deslocamento, com tamanho automático e `z` igual a 0. |
| `const std::string & getRutaHtml() const` | Retorna o caminho do arquivo `.html` da interface; vazio se não houver nenhum. |
| `void setRutaHtml(const std::string & ruta)` | Atribui o caminho do arquivo `.html` da interface. |
| `bool estaActiva() const` | Retorna `true` se a interface estiver ativa e deva ser mostrada. |
| `void setActivo(bool valor)` | Ativa ou desativa a interface. |
| `AnclaInterfaz getAncla() const` | Retorna a âncora da interface em relação à área de jogo. |
| `void setAncla(AnclaInterfaz valor)` | Atribui a âncora da interface. |
| `const glm::vec2 & getDesplazamiento() const` | Retorna o deslocamento da interface medido a partir de sua âncora. |
| `void setDesplazamiento(const glm::vec2 & valor)` | Atribui o deslocamento da interface a partir de sua âncora. |
| `bool usaTamanoAuto() const` | Retorna `true` se o tamanho for determinado pelo CSS do HTML. |
| `void setTamanoAuto(bool valor)` | Escolhe entre tamanho automático, determinado pelo CSS, ou tamanho fixo. |
| `const glm::vec2 & getTamano() const` | Retorna o tamanho fixo da interface, usado quando o tamanho automático fica desativado. |
| `void setTamano(const glm::vec2 & valor)` | Atribui o tamanho fixo da interface. |
| `float getZ() const` | Retorna a ordem de empilhamento da interface em relação às demais. |
| `void setZ(float valor)` | Atribui a ordem de empilhamento da interface. |

### [`Objetos/Componentes/Interfaz/InterfazGrafica.h`](../../FunshiEngineGL/src/Objetos/Componentes/Interfaz/InterfazGrafica.h)

#### `enum TipoCapaInterfaz`

Tipo de mecanismo que impulsiona uma camada de `InterfazGrafica`: `Nativa` (widgets de `LienzoUI`), `Web` (HTML/CSS/JS) ou `Kotlin` (interface declarativa em Kotlin).

#### `struct ConfigCapaWeb`

Configuração de uma camada web: caminho do HTML, âncora, deslocamento, tamanho automático ou fixo e tamanho.

#### `struct ConfigCapaKotlin`

Configuração de uma camada Kotlin: caminho do script `.kt`, nome da classe de interface e parâmetros em JSON.

#### `class EstadoInterfazCompartido`

Armazenamento chave-valor de valores JSON compartilhado por todas as camadas de uma `InterfazGrafica`. Mantém um contador de revisão que aumenta a cada alteração, é serializado como objeto JSON e resolve marcadores `{{clave}}` em textos.

| Função | Descrição |
|---|---|
| `bool establecer(const std::string & clave,const std::string & valorJson)` | Salva `valorJson` sob `clave` e incrementa a revisão se o valor mudou. Retorna `false` se a chave estiver vazia. |
| `std::string leer(const std::string & clave) const` | Retorna o JSON guardado sob `clave`, ou uma string vazia se não existir. |
| `bool existe(const std::string & clave) const` | Retorna `true` se houver um valor salvo sob `clave`. |
| `void limpiar()` | Apaga todos os valores e incrementa a revisão se havia algum. |
| `const std::map<std::string,std::string> & entradas() const` | Retorna o mapa completo de chaves e valores JSON. |
| `std::size_t revision() const` | Retorna o contador de revisão, que muda a cada modificação do estado. |
| `std::string serializarJson() const` | Retorna o estado como um objeto JSON; os valores que não são JSON válido são armazenados como strings. |
| `bool deserializarJson(const std::string & jsonObjeto)` | Interpreta `jsonObjeto` e adiciona ou substitui cada uma de suas chaves com o valor serializado como JSON, incrementando a revisão. Retorna `false` se o texto não for um objeto JSON válido. |
| `std::string resolverPlaceholders(const std::string & texto) const` | Retorna `texto` com cada marcador `{{clave}}` substituído pelo valor legível armazenado; os marcadores de chaves inexistentes ou sem fechamento ficam sem alterações. |

#### `struct CapaInterfaz`

Camada ordenável dentro de uma `InterfazGrafica`, com identificador, tipo, ativação e ordem local `zLocal`. Contém os dados de cada tipo (tela nativa, configuração web e Kotlin) e o estado de execução não serializado: o sistema de interação, o `InterfaceComponent` adaptador para a camada web e o handle e o erro da instância Kotlin.

| Função | Descrição |
|---|---|
| `CapaInterfaz() = default` | Construtor padrão: camada nativa ativa com `zLocal` 0 e sem estado de execução. |
| `CapaInterfaz(const CapaInterfaz & otra)` | Copia o identificador, o tipo, a ativação, `zLocal`, a tela nativa e as configurações web e Kotlin; o estado de execução (sistema de interação, adaptador web e instância Kotlin) não é copiado. |
| `CapaInterfaz & operator =(const CapaInterfaz & otra)` | Destrói a instância Kotlin própria, se existir, copia os dados configuráveis de `otra` e reinicia o sistema de interação, o adaptador web e o erro Kotlin. |
| `CapaInterfaz(CapaInterfaz &&) = default` | Construtor de movimento padrão. |
| `CapaInterfaz & operator =(CapaInterfaz &&) = default` | Operador de atribuição por movimento padrão. |
| `InterfaceComponent * sincronizarAdaptadorWeb(bool componenteActivo,float zComponente)` | Em uma camada web, cria se necessário o `InterfaceComponent` adaptador e copia para ele o caminho, a âncora, o deslocamento e o tamanho, com ativação combinada e `z` igual a `zComponente + zLocal * 0.001`. Retorna o adaptador, ou `nullptr` se a camada não for web. |

#### `class InterfazGrafica`

Componente unificado de interfaces gráficas do jogo que agrupa camadas nativas, web e Kotlin com ordem de empilhamento por `z` e `zLocal`, despacho de entrada da camada superior para a inferior e um `EstadoInterfazCompartido`. É serializado em um bloco binário com marca `IGU1`.

| Função | Descrição |
|---|---|
| `InterfazGrafica() = default` | Construtor padrão: ativa, com `z` 0, sem camadas e com estado compartilhado vazio. |
| `bool estaActiva() const` | Retorna `true` se o componente estiver ativo. |
| `void setActiva(bool valor)` | Ativa ou desativa o componente. |
| `float getZ() const` | Retorna a ordem de empilhamento do componente. |
| `void setZ(float valor)` | Atribui a ordem de empilhamento do componente. |
| `EstadoInterfazCompartido & estado()` | Retorna o estado compartilhado entre camadas, modificável. |
| `const EstadoInterfazCompartido & estado() const` | Retorna o estado compartilhado entre camadas, em modo somente leitura. |
| `std::vector<CapaInterfaz> & capas()` | Retorna a lista modificável de camadas. |
| `const std::vector<CapaInterfaz> & capas() const` | Retorna a lista de camadas em modo somente leitura. |
| `CapaInterfaz * buscarCapa(const std::string & id)` | Retorna a camada com identificador `id`, ou `nullptr` se não existir. |
| `const CapaInterfaz * buscarCapa(const std::string & id) const` | Retorna a camada constante com identificador `id`, ou `nullptr` se não existir. |
| `CapaInterfaz & agregarCapaNativa(const std::string & id,float zLocal=0.0f)` | Adiciona ao final uma camada nativa com `zLocal` e a retorna; se `id` for vazio, gera `capa_nativa_<n>`. |
| `CapaInterfaz & agregarCapaWeb(const std::string & id,const std::string & rutaHtml="",float zLocal=0.0f)` | Adiciona ao final uma camada web com o caminho HTML e o `zLocal` dados e a retorna; se `id` for vazio, gera `capa_web_<n>`. |
| `CapaInterfaz & agregarCapaKotlin(const std::string & id,const std::string & rutaScriptKt="",const std::string & nombreClase="",float zLocal=0.0f)` | Adiciona ao final uma camada Kotlin com o script, a classe e o `zLocal` dados e a retorna; se `id` for vazio, gera `capa_kotlin_<n>`. |
| `bool quitarCapa(const std::string & id)` | Remove a primeira camada com identificador `id`. Retorna `false` se não existir. |
| `bool quitarCapaIndice(std::size_t indice)` | Destrói a instância Kotlin da camada em `indice`, se existir, e a remove da lista. Retorna `false` se o índice ficar fora do intervalo. |
| `bool moverCapa(std::size_t desde,std::size_t hasta)` | Move a camada da posição `desde` para a posição `hasta`. Retorna `false` se algum índice ficar fora do intervalo ou se forem iguais. |
| `std::vector<CapaInterfaz * > capasActivasOrdenadas()` | Retorna ponteiros para as camadas ativas ordenadas de forma estável por `zLocal` crescente (de trás para a frente); vazio se o componente estiver inativo. |
| `bool actualizarInteraccion(const EntradaUI & entrada,float anchoPantalla,float altoPantalla)` | Atualiza a interação das camadas com `actualizarInteraccionFiltrando` e retorna `true` se alguma camada interativa capturou o ponteiro. |
| `EntradaUI actualizarInteraccionFiltrando(const EntradaUI & entrada,float anchoPantalla,float altoPantalla,bool * outCapturoAlgo=nullptr)` | Sincroniza as camadas Kotlin com seu script e percorre as camadas nativas e Kotlin da frente para trás: calcula seu layout, atualiza a interação e remove da entrada os ponteiros cobertos; nas camadas Kotlin, despacha os cliques para sua instância e ressincroniza se o estado mudou. Retorna a entrada restante e indica em `outCapturoAlgo` se houve captura. |
| `bool hayInteractivoSobre() const` | Retorna `true` se o componente fica ativo e alguma camada nativa ou Kotlin ativa tem um widget interativo sob o ponteiro. |
| `static std::unique_ptr<InterfazGrafica> desdeInterfaceComponent(const InterfaceComponent & web,const std::string & idCapa="capa_web")` | Cria uma `InterfazGrafica` com a ativação e o `z` de `web` e uma única camada web `idCapa` que copia seu caminho, âncora, deslocamento e tamanho. |
| `void serializeComponent(std::ostream * file) override` | Escreve a marca `IGU1`, a versão e um bloco com tamanho que contém a ativação, `z`, o estado compartilhado em JSON e cada camada com seus dados conforme o tipo: widgets nativos, configuração web ou configuração Kotlin, com caminhos relativos ao projeto. |
| `void deserializeComponent(std::istream * file) override` | Valida a marca e o tamanho do bloco (marca falha no fluxo se exceder 8 MiB) e lê a ativação, `z`, o estado compartilhado e até 256 camadas com seus dados e caminhos absolutos. Destrói as instâncias Kotlin das camadas existentes e as substitui pelas lidas; uma camada ilegível interrompe a leitura. |
| `~InterfazGrafica()` | Destrói no `MotorInterfazKotlin` as instâncias Kotlin associadas às camadas. |

#### Funções livres e internas

| Função | Descrição |
|---|---|
| `inline const char * nombreTipoCapaInterfaz(TipoCapaInterfaz tipo)` | Retorna o nome textual do tipo de camada: `nativa`, `web` ou `kotlin`. |
| `inline bool tipoCapaInterfazDesdeNombre(const std::string & nombre,TipoCapaInterfaz & out)` | Converte um nome em `TipoCapaInterfaz` aceitando sinônimos (`native`/`ui`, `html`, `kt`) e o escreve em `out`. Retorna `false` se o nome não corresponder a nenhum tipo. |

### [`Objetos/Componentes/Interfaz/InterfazGrafica.cpp`](../../FunshiEngineGL/src/Objetos/Componentes/Interfaz/InterfazGrafica.cpp)

#### Funções livres e internas

| Função | Descrição |
|---|---|
| `void escribirStr(std::ostream & out,const std::string & s)` | Escreve `s` no fluxo binário como um comprimento `std::size_t` seguido de seus bytes. |
| `bool leerStr(std::istream & in,std::string & s,std::size_t cota)` | Lê uma string precedida por seu comprimento em `std::size_t`. Retorna `false` se a leitura falhar ou se o comprimento ultrapassar `cota`. |
| `void escribirWidgetBin(std::ostream & out,const WidgetUI & w)` | Escreve em binário um `WidgetUI` de uma camada nativa: identificador, tipo, âncora, deslocamento, tamanho, cores de fundo e texto, texto, caminho de textura relativo, tamanho de texto, visibilidade, alinhamento e quebra de linha. |
| `bool leerWidgetBin(std::istream & in,WidgetUI & w)` | Lê um `WidgetUI` escrito por `escribirWidgetBin`, converte o caminho da textura em absoluto e substitui tipo, âncora ou alinhamento fora do intervalo por valores padrão. Retorna `false` se o fluxo falhar ou se uma string ultrapassar seu limite. |
| `std::string valorLegibleDeJson(const std::string & rawJson)` | Interpreta `rawJson`: retorna o conteúdo sem aspas se for uma string JSON, seu dump compacto se for outro valor, ou o texto original se não for JSON válido. |

## Objetos/Componentes/Juego2D

Componentes específicos de jogos 2D. Inclui `Animador2D`, que anima folhas de sprites por grade com máquina de estados opcional, e `Tilemap`, uma grade de tiles em camadas com seu atlas, mapa de colisão e cache de desenho, junto com as ferramentas de pincel do editor que o modificam e registram as alterações para desfazer.

### [`Objetos/Componentes/Juego2D/Animador2D.h`](../../FunshiEngineGL/src/Objetos/Componentes/Juego2D/Animador2D.h)

#### `class Animador2D`

Componente que anima uma folha de sprites: divide a textura do `SpriteRenderer` irmão em uma grade de colunas por linhas e percorre um intervalo de quadros a fps fixos, escrevendo no sprite a região UV de cada quadro. Pode delegar textura, grade, intervalo, fps e loop a um grafo de estados de animação (`.animgraph.json`) avaliado por uma `MaquinaEstadosAnimacion`. O quadro atual e o tempo acumulado não são serializados.

| Função | Descrição |
|---|---|
| `Animador2D()` | Construtor padrão: grade de 1x1, intervalo completo, 8 fps, em loop, reproduzindo e sem grafo de estados. |
| `int getColumnas() const` | Retorna a quantidade de colunas da grade da folha. |
| `void setColumnas(int columnas)` | Atribui a quantidade de colunas da grade. |
| `int getFilas() const` | Retorna a quantidade de linhas da grade da folha. |
| `void setFilas(int filas)` | Atribui a quantidade de linhas da grade. |
| `int getPrimerFrame() const` | Retorna o índice do primeiro quadro do intervalo animado. |
| `void setPrimerFrame(int frame)` | Atribui o índice do primeiro quadro do intervalo animado. |
| `int getUltimoFrame() const` | Retorna o índice do último quadro do intervalo; um valor negativo indica o último da grade. |
| `void setUltimoFrame(int frame)` | Atribui o último quadro do intervalo; um valor negativo indica o último da grade. |
| `float getFps() const` | Retorna a velocidade da animação em quadros por segundo. |
| `void setFps(float fps)` | Atribui a velocidade da animação em quadros por segundo. |
| `bool getBucle() const` | Retorna `true` se a animação voltar ao primeiro quadro ao terminar. |
| `void setBucle(bool bucle)` | Ativa ou desativa a repetição em loop. |
| `bool getReproduciendo() const` | Retorna `true` se a animação avançar com o tempo. |
| `void setReproduciendo(bool reproduciendo)` | Reproduz ou pausa a animação. |
| `int getFrameActual() const` | Retorna o índice do quadro mostrado atualmente. |
| `int getTotalFrames() const` | Retorna a quantidade total de quadros da grade (colunas vezes linhas). |
| `void reiniciar()` | Volta ao primeiro quadro do intervalo (0 se for negativo), zera o tempo acumulado e apaga a marca de clipe finalizado. |
| `const std::string & rutaGrafoEstado() const` | Retorna o caminho do grafo de estados de animação atribuído; vazio se não houver. |
| `void setRutaGrafoEstado(const std::string & ruta)` | Atribui o caminho do grafo de estados e o recarrega a partir do disco. |
| `void setGrafoEnMemoria(std::shared_ptr<const GrafoAnimacion> grafo)` | Usa um grafo já carregado em memória, limpa o erro, reinicia a máquina de estados com ele e aplica os parâmetros do estado inicial sem alterar a textura do sprite. |
| `const std::shared_ptr<const GrafoAnimacion> & grafo() const` | Retorna o grafo de estados carregado, ou um ponteiro vazio se não houver. |
| `const std::string & errorGrafo() const` | Retorna a mensagem do último erro de carregamento do grafo; vazia se carregou corretamente. |
| `void recargarGrafoEstado()` | Carrega o grafo a partir do caminho atribuído (convertido em absoluto) e reinicia a máquina de estados com ele, aplicando o estado inicial. Sem caminho ou se o carregamento falhar, deixa a máquina sem grafo; no segundo caso, guarda a mensagem de erro. |
| `MaquinaEstadosAnimacion & maquinaEstados()` | Retorna a máquina de estados de animação, modificável. |
| `const MaquinaEstadosAnimacion & maquinaEstados() const` | Retorna a máquina de estados de animação, em modo somente leitura. |
| `void setParamBool(const std::string & nombre,bool valor)` | Atribui um parâmetro booleano da máquina de estados. |
| `void setParamInt(const std::string & nombre,int valor)` | Atribui um parâmetro inteiro da máquina de estados. |
| `void setParamFloat(const std::string & nombre,float valor)` | Atribui um parâmetro real da máquina de estados. |
| `void dispararTrigger(const std::string & nombre)` | Ativa um disparador da máquina de estados. |
| `std::string nombreEstadoActual() const` | Retorna o nome do estado atual da máquina de estados. |
| `void aplicarFrameActual(GameObject & owner)` | Escreve no `SpriteRenderer` de `owner` a região UV do quadro atual sem avançar o tempo, corrigindo antes o quadro se ele ficar fora do intervalo. Não faz nada se a grade for inválida ou se não houver sprite. |
| `void onLoaded(GameObject & owner) override` | Ao carregar o objeto, recarrega o grafo de estados se tiver caminho e aplica seu estado (incluindo a textura do sprite) e depois aplica a região UV do quadro atual. |
| `void onUpdate(GameObject & owner,float deltaTime) override` | Com grafo, aplica o estado se ele mudou ou se uma transição for disparada. Se estiver reproduzindo, avança os quadros de acordo com `deltaTime` com um máximo de 200 passos por chamada, voltando ao início em loop ou parando e marcando o clipe como finalizado. Sempre atualiza a região UV do sprite. |
| `void serializeComponent(std::ostream * file) override` | Escreve a assinatura `FA22`, colunas, linhas, primeiro e último quadro, fps, os indicadores de loop e reprodução e o caminho do grafo relativo ao projeto. |
| `void deserializeComponent(std::istream * file) override` | Lê os dados com assinatura `FA21` ou `FA22`, limitando grade, intervalo e fps (8 se for inválido), e o caminho do grafo apenas com `FA22`; reinicia o estado de execução no primeiro quadro. Com outra assinatura retrocede o fluxo e não modifica nada. |
| `int finEfectivo() const` | Retorna o índice do último quadro efetivo: o último da grade se `ultimoFrame` for negativo, ou `ultimoFrame` limitado à grade. |
| `void aplicarEstadoActual(GameObject * owner)` | Copia para o animador a grade, o intervalo, os fps (8 se forem inválidos) e o loop do estado atual da máquina, reinicia a reprodução no primeiro quadro e, se `owner` não for nulo e o estado definir textura, atribui-a ao `SpriteRenderer` quando ela difere. Não faz nada sem estado atual. |

### [`Objetos/Componentes/Juego2D/Animador2D.cpp`](../../FunshiEngineGL/src/Objetos/Componentes/Juego2D/Animador2D.cpp)

#### Funções livres e internas

| Função | Descrição |
|---|---|
| `int acotar(int valor,int minimo,int maximo)` | Retorna `valor` limitado ao intervalo [`minimo`, `maximo`]. |
| `void escribirRuta(std::ostream * file,const std::string & ruta)` | Escreve o comprimento do caminho como inteiro de 32 bits seguido de seus bytes. |
| `void leerRuta(std::istream * file,std::string & ruta)` | Lê um caminho precedido por seu comprimento de 32 bits; se o comprimento ultrapassar 4096 bytes, pula esses bytes no fluxo e deixa o caminho vazio. |

### [`Objetos/Componentes/Juego2D/PincelTilemap.h`](../../FunshiEngineGL/src/Objetos/Componentes/Juego2D/PincelTilemap.h)

#### `struct CeldaTilemap`

Coordenadas inteiras (`x`, `y`) de uma célula de uma camada de tilemap; a linha 0 é a superior.

#### `struct CambioTile`

Registro de uma alteração de célula de tilemap para desfazer e refazer: camada, coordenadas, id anterior e id novo.

#### Funções livres e internas

| Função | Descrição |
|---|---|
| `std::optional<CeldaTilemap> celdaDesdeLocal(const Tilemap & tilemap,int capa,float lx,float ly)` | Converte o ponto em coordenadas locais do objeto (`lx`, `ly`) para a célula da camada indicada, onde a célula (x, y) ocupa [x, x+1] em X e [-(y+1), -y] em Y. Retorna vazio se a camada não existir, o ponto não for finito ou cair fora da grade. |
| `std::vector<CambioTile> pintar(Tilemap & tilemap,int capa,CeldaTilemap celda,std::uint32_t id)` | Pinta uma célula da camada com `id` (0 apaga) e retorna a lista de alterações efetivas, vazia se a célula ficar fora da camada ou se já tiver esse valor. |
| `std::vector<CambioTile> rellenar(Tilemap & tilemap,int capa,CeldaTilemap celda,std::uint32_t id)` | Preenche com `id` a região contígua (quatro vizinhos) de células com o mesmo valor da célula inicial, por meio de uma pilha explícita, e retorna as alterações aplicadas. Não faz nada se a célula estiver fora ou já tiver esse valor. |
| `std::vector<CambioTile> rectangulo(Tilemap & tilemap,int capa,CeldaTilemap a,CeldaTilemap b,std::uint32_t id)` | Pinta com `id` todas as células do retângulo entre os cantos `a` e `b`, inclusive e em qualquer ordem, recortado à camada. Retorna as alterações efetivas. |
| `void deshacer(Tilemap & tilemap,const std::vector<CambioTile> & cambios)` | Percorre as alterações na ordem inversa e restaura em cada célula seu valor anterior. |
| `void rehacer(Tilemap & tilemap,const std::vector<CambioTile> & cambios)` | Percorre as alterações em ordem e reaplica em cada célula seu novo valor. |

### [`Objetos/Componentes/Juego2D/PincelTilemap.cpp`](../../FunshiEngineGL/src/Objetos/Componentes/Juego2D/PincelTilemap.cpp)

#### Funções livres e internas

| Função | Descrição |
|---|---|
| `bool dentro(const CapaTilemap & c,int x,int y)` | Retorna `true` se a célula (`x`, `y`) estiver dentro das dimensões da camada. |
| `void aplicarUna(Tilemap & tilemap,int capa,int x,int y,std::uint32_t id,std::vector<CambioTile> & cambios)` | Pinta a célula com `id` se seu valor atual for diferente e adiciona a `cambios` o registro com o valor anterior e o novo. |

### [`Objetos/Componentes/Juego2D/Tilemap.h`](../../FunshiEngineGL/src/Objetos/Componentes/Juego2D/Tilemap.h)

#### `struct CapaTilemap`

Camada de um `Tilemap`: nome, visibilidade, se gera colisão, dimensões e grade de ids de tile (0 é célula vazia e o restante indexa o tileset), além de uma transformação local (posição, rotação em Z e escala em X e Y) em relação ao objeto. Seu `Transform` editável com gizmo não é serializado.

#### `class Tilemap`

Componente de mapa de tiles 2D: guarda o caminho de um tileset externo em JSON com seu atlas e colisões por tile, e uma lista de camadas editáveis por célula. Gera (bake) as camadas visíveis em uma única malha em cache por revisão, consumida pelo renderer, e seu contador de revisão permite à renderização e à física detectar alterações. Não depende de OpenGL nem do motor de física.

| Função | Descrição |
|---|---|
| `Tilemap()` | Cria um tilemap sem tileset nem camadas e atribui a ele um identificador de instância único obtido de um contador atômico global. |
| `const std::string & getRutaTileset() const` | Retorna o caminho do tileset atribuído. |
| `void setRutaTileset(const std::string & ruta)` | Atribui o caminho do tileset, absoluto ou relativo aos assets, e recarrega seus metadados. |
| `const Tileset & getTileset() const` | Retorna o tileset carregado. |
| `bool tilesetValido() const` | Retorna `true` se o tileset foi carregado corretamente. |
| `const std::string & getUltimoErrorTileset() const` | Retorna a mensagem do último erro ao carregar ou salvar o tileset. |
| `void recargarTileset()` | Volta a ler do disco o JSON do tileset do caminho atribuído, guarda o erro se falhar e incrementa a revisão. |
| `std::string rutaImagenTileset() const` | Retorna o caminho absoluto da imagem do atlas do tileset, ou uma string vazia se não houver caminho de tileset. |
| `int cantidadCapas() const` | Retorna a quantidade de camadas. |
| `const CapaTilemap * capa(int indice) const` | Retorna a camada em `indice`, ou `nullptr` se o índice ficar fora do intervalo. |
| `CapaTilemap * capa(int indice)` | Retorna a camada modificável em `indice`, ou `nullptr` se o índice ficar fora do intervalo. |
| `int agregarCapa(const std::string & nombre,int ancho,int alto,bool colision)` | Adiciona uma camada visível com todas as suas células vazias e o `Transform` local inicializado, e incrementa a revisão. Retorna seu índice, ou -1 se as dimensões não ficarem entre 1 e 4096 ou se já houver 256 camadas. |
| `bool eliminarCapa(int indice)` | Remove a camada em `indice` e incrementa a revisão. Retorna `false` se o índice for inválido. |
| `bool moverCapa(int indice,int nuevoIndice)` | Move a camada de `indice` para `nuevoIndice` e incrementa a revisão. Retorna `false` se algum índice for inválido ou se forem iguais. |
| `std::string generarNombreCapaUnico(const std::string & base="Capa") const` | Retorna o primeiro nome da forma `<base> <n>` que nenhuma camada usa; com `base` vazia usa `Capa`. |
| `void setCapaVisible(int indice,bool visible)` | Altera a visibilidade da camada e incrementa a revisão se o valor mudou. |
| `void setCapaColision(int indice,bool colision)` | Indica se a camada gera colisão e incrementa a revisão se o valor mudou. |
| `void setCapaNombre(int indice,const std::string & nombre)` | Renomeia a camada; um nome vazio é substituído por `Capa`. |
| `void setCapaPosicion(int indice,float x,float y,float z)` | Atribui a posição local da camada, atualiza seu `Transform` e incrementa a revisão se mudou. |
| `void setCapaRotacionZ(int indice,float grados)` | Atribui a rotação em graus sobre Z da camada, atualiza seu `Transform` e incrementa a revisão se mudou. |
| `void setCapaEscala(int indice,float sx,float sy)` | Atribui a escala X e Y da camada, forçando um valor absoluto mínimo de 0.0001 que preserva o sinal; atualiza seu `Transform` e incrementa a revisão se mudou. |
| `Transform * transformDeCapa(int indice)` | Retorna o `Transform` local da camada, criando-o e sincronizando-o se não existir, ou `nullptr` se o índice for inválido. |
| `void sincronizarDesdeTransformCapa(int indice)` | Lê posição, rotação e escala do `Transform` da camada (por exemplo, após manipulá-lo com o gizmo), considera apenas o giro sobre Z, descarta valores não finitos e os aplica à camada; em seguida normaliza a rotação e a escala do `Transform`. |
| `int capaConGizmoActivo() const` | Retorna o índice da camada com o gizmo habilitado, ou -1 se nenhuma. |
| `void setGizmoCapa(int indice,bool activo)` | Ativa ou desativa o gizmo da camada; ao ativá-lo, desativa-o nas demais camadas, de modo que apenas uma o tenha. |
| `void matrizLocalCapa(int indice,float out[16]) const` | Escreve em `out` a matriz 4x4 em ordem de colunas T(posição)·Rz(rotação)·S(escalaX, escalaY, 1) da camada; se o índice for inválido, deixa a identidade. |
| `void pintar(int indice,int x,int y,std::uint32_t id)` | Atribui `id` à célula (`x`, `y`) da camada (0 a esvazia) e incrementa a revisão se mudou; ignora células ou camadas inválidas. |
| `std::uint32_t tileEn(int indice,int x,int y) const` | Retorna o id da célula (`x`, `y`) da camada, ou 0 se a camada ou a célula forem inválidas. |
| `ColisionTile colisionDeTile(std::uint32_t id) const` | Retorna a forma de colisão definida no tileset para o tile `id`. |
| `bool fijarColisionTile(std::uint32_t id,const ColisionTile & colision,bool guardarEnDisco=true)` | Atribui a forma de colisão do tile `id` no tileset, incrementa a revisão e, se `guardarEnDisco`, escreve o JSON do tileset. Retorna `false` se o tileset for inválido, o id estiver fora do intervalo ou a escrita falhar. |
| `std::uint64_t idInstancia() const` | Retorna o identificador único desta instância em execução. |
| `std::uint64_t revision() const` | Retorna o contador de revisão, que muda a cada edição de tiles, camadas ou tileset. |
| `bool construirGeometria(Mesh & out) const` | Gera em `out` um quad por célula não vazia de cada camada visível, com a transformação da camada, as UVs do atlas e normal +Z, em espaço local (1 tile = 1 unidade, linha 0 em cima). Retorna `false` se o tileset for inválido ou não houver células pintadas. |
| `const Mesh & mallaHorneada() const` | Retorna a malha pré-calculada (baked) em cache, reconstruindo-a com `construirGeometria` somente se a revisão mudou; um mapa sem células retorna uma malha vazia. |
| `void onLoaded(GameObject & dueno) override` | Recarrega o tileset do disco ao carregar o objeto. |
| `void serializeComponent(std::ostream * file) override` | Escreve a assinatura `FTM1`, a versão 2, o caminho do tileset relativo ao projeto e, por camada, nome, flags de visibilidade e colisão, dimensões, transformação local e a grade de ids. |
| `void deserializeComponent(std::istream * file) override` | Lê o formato com assinatura `FTM1` na versão 1 ou 2, com caminho absoluto e até 256 camadas de lado limitado a 4096; a versão 2 inclui a transformação de cada camada. Reinicia o tileset e incrementa a revisão. Com outra assinatura retrocede o fluxo sem modificar nada. |

### [`Objetos/Componentes/Juego2D/Tilemap.cpp`](../../FunshiEngineGL/src/Objetos/Componentes/Juego2D/Tilemap.cpp)

#### Funções livres e internas

| Função | Descrição |
|---|---|
| `vec3 transformarPuntoCapa(const CapaTilemap & c,float lx,float ly)` | Aplica ao ponto local (`lx`, `ly`) a escala, a rotação sobre Z e a translação da camada e retorna o ponto resultante no espaço local do objeto. |
| `void escribirCadena(std::ostream * file,const std::string & texto)` | Escreve o comprimento do texto como inteiro de 32 bits seguido de seus bytes. |
| `void leerCadena(std::istream * file,std::string & texto,std::size_t cota)` | Lê um texto precedido por seu comprimento de 32 bits; se o comprimento ultrapassar `cota`, pula esses bytes e deixa o texto vazio para não desalinhar o fluxo. |
| `void sincronizarTransformDesdeCapa(CapaTilemap & c)` | Cria o `Transform` local da camada se não existir, com o gizmo desativado, e copia para ele a posição, a rotação sobre Z e a escala da camada. |

## Objetos/Componentes/Nucleo

Núcleo do sistema de componentes. Define a base `Component` com sua serialização e ganchos, o `CatalogoComponentes` que descreve cada tipo com seus criadores e painéis, e a `ComponentFactory` que cria componentes por nome.

### [`Objetos/Componentes/Nucleo/CatalogoComponentes.h`](../../FunshiEngineGL/src/Objetos/Componentes/Nucleo/CatalogoComponentes.h)

#### `enum DimensionesComponente`

Dimensão de projeto em que um componente faz sentido e é oferecido no menu de adicionar componente: `DosD`, `TresD` ou `Ambas`.

#### `struct ContextoPanel`

Dados recebidos pelos criadores de painéis do inspetor: o objeto inspecionado e os serviços injetados pela cena (`EditorController`, `AudioEngine`, dimensão do projeto e pré-visualização de material, que pode ser `nullptr`).

#### `struct DescriptorComponente`

Metadados de um tipo de componente no catálogo: nome do tipo (chave e nome persistido), texto localizável e rótulo em espanhol, alias alternativo, dimensões, submenu, ícone, pré-requisito e sua explicação, flags `soloRaiz`, `permiteMultiples` e `esCollider`, e as funções que criam o componente e seu painel do inspetor.

#### `class CatalogoComponentes`

Singleton com a tabela de todos os tipos de componente do motor, cada um descrito por um `DescriptorComponente`. É consultado por `ComponentFactory`, `Entity::addComponent` e pelo inspetor para criar componentes e painéis, buscar tipos por nome e aplicar a política de unicidade.

| Função | Descrição |
|---|---|
| `static const CatalogoComponentes & instancia()` | Retorna a instância única do catálogo, construída no primeiro acesso. |
| `const std::vector<DescriptorComponente> & descriptores() const` | Retorna a lista de descritores de componentes na ordem em que foram registrados. |
| `const DescriptorComponente * buscar(const std::string & nombre) const` | Normaliza o nome para o nome simples do tipo (sem namespace nem prefixo `class`/`struct`) e retorna o descritor cujo nome ou alias coincide, ou `nullptr` se o tipo não constar no catálogo. |
| `bool puedeAgregar(const GameObject & objeto,const std::string & tipo) const` | Retorna se o objeto admite uma instância nova do tipo: sempre se o tipo permitir múltiplas, somente se não tiver nenhum `Collider` quando for um collider, e se ainda não tiver um componente desse tipo nos demais casos (incluindo os tipos fora do catálogo). |
| `CatalogoComponentes()` | Registra os descritores de todos os componentes do motor (transform, câmera, renderização 3D e 2D, terreno, sombras, colliders, corpo rígido, scripts, áudio, efeitos, animação e interface web e nativa) com seu criador, painel, ícone, dimensões, submenu, pré-requisitos e flags. |

#### Funções livres e internas

| Função | Descrição |
|---|---|
| `inline bool dimensionesIncluyen(DimensionesComponente d,DimensionProyecto p)` | Retorna `true` se as dimensões do componente incluírem a dimensão do projeto: sempre para `Ambas` e apenas com coincidência exata para `DosD` ou `TresD`. |

### [`Objetos/Componentes/Nucleo/Component.h`](../../FunshiEngineGL/src/Objetos/Componentes/Nucleo/Component.h)

#### `class Component`

Classe base abstrata de todos os componentes de um `GameObject`. Cada derivado implementa sua serialização para um fluxo binário (arquivo ou memória) e pode reagir após o carregamento (`onLoaded`) e a cada quadro (`onUpdate`).

| Função | Descrição |
|---|---|
| `virtual void serializeComponent(std::ostream * fileNamePathContentObject) = 0` | Escreve o estado do componente no fluxo de saída; é implementado por cada classe derivada. |
| `virtual void deserializeComponent(std::istream * fileNamePathContentObject) = 0` | Lê o estado do componente a partir do fluxo de entrada; cada derivada a implementa. |
| `virtual ~Component()` | Destrutor virtual vazio. |
| `void saveComponent(std::ostream * fileNamePathContentObject)` | Ponto de entrada do motor para salvar o componente: repassa a `serializeComponent`. |
| `void loadComponent(std::istream * fileNamePathContentObject)` | Ponto de entrada do motor para carregar o componente: encaminha para `deserializeComponent`. |
| `virtual void onLoaded(GameObject &)` | Hook para aplicar o estado ao dono: ao carregar uma cena é invocado após carregar e adicionar todos os componentes do objeto, na ordem de leitura; ao instanciar um prefab, logo após carregar o componente e antes de adicioná-lo; a implementação base não faz nada. |
| `virtual void onUpdate(GameObject &,float)` | Hook por quadro que invoca `GameObject::update` com o dono e o delta de tempo; a implementação base não faz nada. |

#### Funções livres e internas

| Função | Descrição |
|---|---|
| `inline bool flujoSalidaValido(const std::ostream * flujo)` | Retorna `true` se o fluxo de saída não for nulo nem se encontrar no estado `bad` e, se for um `std::ofstream`, se estiver aberto; para outros fluxos, se estiver em bom estado. |
| `inline bool flujoEntradaValido(const std::istream * flujo)` | Retorna `true` se o fluxo de entrada não for nulo nem se encontrar no estado `bad` e, se for um `std::ifstream`, se estiver aberto; para outros fluxos, se estiver em bom estado. |

### [`Objetos/Componentes/Nucleo/ComponentFactory.h`](../../FunshiEngineGL/src/Objetos/Componentes/Nucleo/ComponentFactory.h)

#### `class ComponentFactory`

Fábrica de componentes por nome de tipo, usada ao desserializar objetos; delega a criação ao `CatalogoComponentes`.

| Função | Descrição |
|---|---|
| `static std::unique_ptr<Component> create(const std::string & typeName,GameObject & owner)` | Procura o tipo no catálogo e cria o componente para `owner` com seu criador. Retorna `nullptr` se o tipo não estiver registrado, não tiver criador ou seu pré-requisito não for atendido. |

## Objetos/Componentes/Render

Componentes de dados de aparência consumidos pela camada de renderização: cor sólida, material com iluminação e texturas, materiais por região de malha, modelo 3D com camada de desenho, modo de impostor e malha deformável, sprite 2D e skybox com névoa. Inclui as interfaces `IMaterial` e `IResolutorMateriales`, com as quais o renderer obtém o material de cada região sem depender dos componentes concretos.

### [`Objetos/Componentes/Render/Color.h`](../../FunshiEngineGL/src/Objetos/Componentes/Render/Color.h)

#### `class Color`

Componente que guarda uma cor RGB plana do objeto, exposta como array RGBA com alfa 1. É serializado com a assinatura `CLR1` e, ao ser carregado, copia a cor para o buffer `auxColor` do objeto dono, usado pelo inspetor.

| Função | Descrição |
|---|---|
| `void serializeComponent(std::ostream * file) override` | Escreve a assinatura `CLR1`, a versão 1, o tamanho do bloco e os três componentes RGB como `float`. |
| `void deserializeComponent(std::istream * file) override` | Lê o formato com assinatura `CLR1`, validando versão e tamanho (marca falha no fluxo se não forem válidos) e pulando bytes adicionais do bloco. Sem a assinatura, rebobina e lê a cor com o codec da biblioteca de cenas por meio de `AdaptadorFlujo`. Informa em `std::cerr` se o fluxo não for válido. |
| `Color()` | Cria o componente com cor preta e alfa 1. |
| `void setColor(const color cor)` | Atribui os três primeiros componentes de `cor` como cor RGB e define o alfa como 1. |
| `void setColor(float r,float g,float b)` | Atribui a cor RGB e define o alfa como 1. |
| `void onLoaded(GameObject & owner) override` | Copia a cor RGBA para o array `auxColor` do objeto dono após o carregamento. |
| `const float * getColor() const` | Retorna um ponteiro para o array interno RGBA de quatro `float`. |

### [`Objetos/Componentes/Render/IMaterial.h`](../../FunshiEngineGL/src/Objetos/Componentes/Render/IMaterial.h)

#### `class IMaterial`

Interface somente leitura de um material para a camada de renderização: cores ambiente, difusa, especular e de emissão, brilho, caminhos das texturas difusa, especular, normal e de emissão, escala e deslocamento UV, dupla face, modo de transparência com limiar de recorte e shaders personalizados opcionais. É implementada por `Material`; as propriedades opcionais têm implementação padrão.

| Função | Descrição |
|---|---|
| `virtual ~IMaterial() = default` | Destrutor virtual padrão. |
| `virtual const float * getAmbient() const = 0` | Retorna a cor ambiente RGBA do material. |
| `virtual const float * getDiffuse() const = 0` | Retorna a cor difusa RGBA do material; o canal alfa é a opacidade. |
| `virtual const float * getSpecular() const = 0` | Retorna a cor especular RGBA do material. |
| `virtual const float * getEmission() const = 0` | Retorna a cor de emissão RGBA do material. |
| `virtual float getShininess() const = 0` | Retorna o expoente de brilho especular. |
| `virtual const std::string & getDiffuseMapPath() const = 0` | Retorna o caminho da textura difusa; vazio se não houver. |
| `virtual const std::string & getSpecularMapPath() const = 0` | Retorna o caminho da textura especular; vazio se não houver. |
| `virtual const std::string & getNormalMapPath() const = 0` | Retorna o caminho do mapa de normais; vazio se não houver. |
| `virtual const std::string & getEmissionMapPath() const = 0` | Retorna o caminho da textura de emissão; vazio se não houver. |
| `virtual bool hasDiffuseMap() const = 0` | Retorna `true` se o material tem textura difusa. |
| `virtual bool hasSpecularMap() const = 0` | Retorna `true` se o material tem textura especular. |
| `virtual bool hasNormalMap() const = 0` | Retorna `true` se o material tem mapa de normais. |
| `virtual bool hasEmissionMap() const = 0` | Retorna `true` se o material tem textura de emissão. |
| `virtual const float * getUvScale() const` | Retorna a escala das coordenadas UV; por padrão (1, 1). |
| `virtual const float * getUvOffset() const` | Retorna o deslocamento das coordenadas UV; por padrão (0, 0). |
| `virtual bool esDobleCara() const` | Retorna `true` se as faces traseiras devem ser desenhadas mesmo que o projeto descarte faces traseiras; por padrão, `false`. |
| `virtual ModoTransparencia modoTransparencia() const` | Retorna o modo de transparência do material; por padrão `Opaco`. |
| `virtual float umbralRecorteAlfa() const` | Retorna o limiar de alfa usado no modo de recorte; por padrão, 0.5. |
| `virtual const std::string & getShaderFragmentPath() const` | Retorna o caminho do shader de fragmentos personalizado; por padrão vazio, o que indica o shader padrão de malhas. |
| `virtual const std::string & getShaderVertexPath() const` | Retorna o caminho do shader de vértices personalizado; por padrão vazio. |
| `virtual bool hasCustomShader() const` | Retorna `true` se o material define algum caminho de shader personalizado, de fragmentos ou de vértices. |
| `virtual std::uint64_t revision() const` | Retorna a revisão do conteúdo do material: muda a cada mudança de valor e não se repete entre materiais nem entre mudanças, então identifica um conteúdo. 0 indica que o material não tem revisão e o renderer não guarda nada calculado a partir dele. Por padrão 0. |

#### `enum IMaterial::ModoTransparencia`

Modo de transparência da superfície: `Opaco` ignora o alfa, `RecorteAlfa` descarta fragmentos com alfa abaixo do limiar na passada opaca e `Transparente` mescla por alfa, ordenado de trás para frente e sem escrever profundidade.

### [`Objetos/Componentes/Render/IResolutorMateriales.h`](../../FunshiEngineGL/src/Objetos/Componentes/Render/IResolutorMateriales.h)

#### `class IResolutorMateriales`

Interface que decide qual `IMaterial` corresponde a cada região da malha de um objeto. O renderer a consulta por região sem saber se o objeto tem um material único, materiais por região ou nenhum; `ResolvedorMateriales` é a implementação.

| Função | Descrição |
|---|---|
| `virtual ~IResolutorMateriales() = default` | Destrutor virtual padrão. |
| `virtual const IMaterial * materialDeRegion(const GameObject * objeto,const std::string & nombreRegion) const = 0` | Retorna o material da região `nombreRegion` do objeto, ou `nullptr` se não houver nenhum; nesse caso, o renderer usa a cor do objeto ou valores padrão. |

### [`Objetos/Componentes/Render/Material.h`](../../FunshiEngineGL/src/Objetos/Componentes/Render/Material.h)

#### `class Material`

Componente de material de um objeto que implementa `IMaterial`: cores do modelo de iluminação, brilho, caminhos das quatro texturas, escala e deslocamento UV, dupla face, modo de transparência com limiar e caminhos de shaders personalizados. Contém apenas dados; é serializado com as assinaturas `FMtC`, `FMtD` ou `FMtE` conforme os campos usados e também lê os formatos `FMtA`, `FMtB` e sem assinatura. Cada setter, a leitura do disco e o construtor lhe dão uma revisão nova de um contador global.

| Função | Descrição |
|---|---|
| `void leerPathTextura(std::istream * file,std::string & out)` | Lê um caminho precedido por seu comprimento de 32 bits e o converte em absoluto. Se o comprimento ultrapassar 4096 bytes, pula esses bytes e deixa o caminho vazio. |
| `void tocar()` | Atribui à revisão um valor novo de um contador global atômico; é chamado pelo construtor, por cada setter e por `deserializeComponent`. |
| `void serializeComponent(std::ostream * file) override` | Escreve a assinatura (`FMtE` se usar transparência, limiar diferente de 0.5 ou shaders próprios; `FMtD` se for de dupla face; caso contrário, `FMtC`), as cores, o brilho, os quatro caminhos de textura relativos, a escala e o deslocamento UV e, conforme a assinatura, o byte de flags e os dados de transparência e shaders. |
| `void deserializeComponent(std::istream * file) override` | Detecta a assinatura e lê cores e brilho; de acordo com o formato lê as quatro texturas, a escala e o deslocamento UV (uma escala nula passa a 1), a face dupla, a transparência e os shaders, ou apenas a textura difusa com `FMtA`. Sem assinatura rebobina e lê apenas cores e brilho. Os campos ausentes ficam com o padrão. |
| `Material()` | Cria o material com ambiente 0.25, difuso branco opaco, especular 0.5, sem emissão, brilho 32, escala UV 1 e deslocamento 0. |
| `void setAmbient(float r,float g,float b)` | Atribui a cor ambiente RGB com alfa 1. |
| `void setDiffuse(float r,float g,float b)` | Atribui a cor difusa RGB sem modificar a opacidade. |
| `void setDiffuseRgba(float r,float g,float b,float a)` | Atribui a cor difusa RGB e a opacidade por meio de `setOpacidad`. |
| `void setOpacidad(float a)` | Atribui o alfa da cor difusa limitado a [0, 1]; um valor não finito é convertido em 1. |
| `float getOpacidad() const` | Retorna a opacidade, o canal alfa da cor difusa. |
| `void setSpecular(float r,float g,float b)` | Atribui a cor especular RGB com alfa 1. |
| `void setEmission(float r,float g,float b)` | Atribui a cor de emissão RGB com alfa 1. |
| `void setShininess(float value)` | Atribui o expoente de brilho especular. |
| `void setUvScale(float u,float v)` | Atribui a escala UV; um componente igual a 0 é substituído por 1. |
| `void setUvOffset(float u,float v)` | Atribui o deslocamento UV. |
| `const float * getAmbient() const override` | Retorna a cor ambiente RGBA. |
| `const float * getDiffuse() const override` | Retorna a cor difusa RGBA. |
| `const float * getSpecular() const override` | Retorna a cor especular RGBA. |
| `const float * getEmission() const override` | Retorna a cor de emissão RGBA. |
| `float getShininess() const override` | Retorna o expoente de brilho. |
| `const float * getUvScale() const override` | Retorna a escala UV do material. |
| `const float * getUvOffset() const override` | Retorna o deslocamento UV do material. |
| `void setDiffuseMapPath(const std::string & path)` | Atribui o caminho da textura difusa; vazio a remove. |
| `void setSpecularMapPath(const std::string & path)` | Atribui o caminho da textura especular; vazio a remove. |
| `void setNormalMapPath(const std::string & path)` | Atribui o caminho do mapa de normais; vazio o remove. |
| `void setEmissionMapPath(const std::string & path)` | Atribui o caminho da textura de emissão; vazio a remove. |
| `const std::string & getDiffuseMapPath() const override` | Retorna o caminho da textura difusa. |
| `const std::string & getSpecularMapPath() const override` | Retorna o caminho da textura especular. |
| `const std::string & getNormalMapPath() const override` | Retorna o caminho do mapa de normais. |
| `const std::string & getEmissionMapPath() const override` | Retorna o caminho da textura de emissão. |
| `bool hasDiffuseMap() const override` | Retorna `true` se há caminho de textura difusa. |
| `bool hasSpecularMap() const override` | Retorna `true` se há caminho de textura especular. |
| `bool hasNormalMap() const override` | Retorna `true` se há caminho de mapa de normais. |
| `bool hasEmissionMap() const override` | Retorna `true` se há caminho de textura de emissão. |
| `bool esDobleCara() const override` | Retorna `true` se o material for de face dupla. |
| `void setDobleCara(bool valor)` | Indica se o material desenha suas faces traseiras. |
| `ModoTransparencia modoTransparencia() const override` | Retorna o modo de transparência do material. |
| `void setModoTransparencia(ModoTransparencia modo)` | Atribui o modo de transparência. |
| `void setModoTransparencia(std::uint8_t modo)` | Atribui o modo de transparência a partir de seu valor numérico; valores maiores que 2 são convertidos em `Opaco`. |
| `float umbralRecorteAlfa() const override` | Retorna o limiar de recorte alfa. |
| `void setUmbralRecorteAlfa(float umbral)` | Atribui o limiar de recorte alfa limitado a [0.01, 0.99]; um valor não finito é convertido em 0.5. |
| `void setShaderFragmentPath(const std::string & path)` | Atribui o caminho do shader de fragmentos personalizado. |
| `void setShaderVertexPath(const std::string & path)` | Atribui o caminho do shader de vértices personalizado. |
| `const std::string & getShaderFragmentPath() const override` | Retorna o caminho do shader de fragmentos personalizado. |
| `const std::string & getShaderVertexPath() const override` | Retorna o caminho do shader de vértices personalizado. |
| `std::uint64_t revision() const override` | Retorna a revisão atual do conteúdo do material (nunca 0). |

### [`Objetos/Componentes/Render/Material.cpp`](../../FunshiEngineGL/src/Objetos/Componentes/Render/Material.cpp)

#### Funções livres e internas

| Função | Descrição |
|---|---|
| `void escribirPath(std::ostream * file,const std::string & path)` | Escreve `path` no fluxo binário como um comprimento `uint32_t` seguido de seus bytes. |

### [`Objetos/Componentes/Render/Materiales.h`](../../FunshiEngineGL/src/Objetos/Componentes/Render/Materiales.h)

#### `class Materiales`

Componente de materiais por região: associa a cada região da malha, identificada pelo nome declarado no arquivo do modelo, um `Material` próprio. Também guarda a região selecionada no editor e é serializado com a assinatura `FMtR`.

| Função | Descrição |
|---|---|
| `void leerRegion(std::istream * file,Region & region)` | Lê o nome de uma região (se ultrapassar 256 bytes, pula esses bytes e a deixa sem nome) e carrega seu material com `loadComponent`. |
| `void escribirRegion(std::ostream * file,const Region & region)` | Escreve o comprimento e o nome da região seguidos de seu material; se a região não tiver material, escreve um padrão para manter o formato. |
| `void serializeComponent(std::ostream * file) override` | Escreve a assinatura `FMtR`, a quantidade de regiões e cada região com seu material. |
| `void deserializeComponent(std::istream * file) override` | Esvazia as regiões e, se a assinatura for `FMtR`, lê até 1024 regiões descartando as que ficam sem nome. Com assinatura desconhecida rebobina o fluxo e deixa o componente vazio; informa os problemas em `std::cerr`. |
| `Materiales()` | Cria o componente sem regiões e sem região selecionada. |
| `const std::vector<Region> & regiones() const` | Retorna as regiões na ordem em que foram adicionadas. |
| `std::size_t cantidadRegiones() const` | Retorna a quantidade de regiões. |
| `bool agregarRegion(const std::string & nombre)` | Adiciona uma região com um material padrão. Retorna `false` se o nome for vazio ou já existir. |
| `bool quitarRegion(const std::string & nombre)` | Remove a região com esse nome e ajusta a seleção se ela ficar fora do intervalo. Retorna `false` se não existir. |
| `const Region * region(const std::string & nombre) const` | Retorna a região com esse nome, ou `nullptr` se não existir. |
| `Region * region(const std::string & nombre)` | Retorna a região modificável com esse nome, ou `nullptr` se não existir. |
| `const Material * materialDe(const std::string & nombre) const` | Retorna o material da região com esse nome, ou `nullptr` se não existir. |
| `Material * materialDe(const std::string & nombre)` | Retorna o material modificável da região com esse nome, ou `nullptr` se não existir. |
| `int sincronizarCon(const std::vector<std::string> & nombres)` | Adiciona com material padrão as regiões de `nombres` que faltam, sem remover as existentes, e retorna quantas adicionou. |
| `void setRegionSeleccionada(int indice)` | Atribui o índice da região editada no painel. |
| `int regionSeleccionada() const` | Retorna o índice da região selecionada, ou -1 se não houver nenhuma. |

#### `struct Materiales::Region`

Região de malha com seu nome e o `Material` que possui.

### [`Objetos/Componentes/Render/Model.h`](../../FunshiEngineGL/src/Objetos/Componentes/Render/Model.h)

#### `class Model`

Componente de modelo 3D: guarda o caminho do asset e a malha carregada, compartilhada por meio do `AssetManager` quando ele é injetado ou carregada com Assimp nos demais casos. Define a camada de desenho, uma prioridade de profundidade de -8 a 8 e o modo de impostor, e permite uma cópia dinâmica da malha para deformá-la em execução. É serializado com a assinatura `MDL1`.

| Função | Descrição |
|---|---|
| `void cargarMalla()` | Descarta a malha atual e a dinâmica e carrega a do caminho, a partir do `AssetManager` se estiver injetado ou com `AssimpMeshLoader` caso contrário. Se o carregamento lançar uma exceção, registra-a nos diagnósticos e em `std::cerr` e deixa o modelo sem malha. |
| `void setPath(std::string path)` | Copia o caminho do asset, truncado em 4095 caracteres, e carrega a malha imediatamente. |
| `std::string getPath()` | Retorna o caminho do asset do modelo. |
| `std::uint8_t capaDibujo() const` | Retorna a camada de desenho como inteiro: 0 mundo, 1 primeiro plano, 2 overlay 3D. |
| `void setCapaDibujo(std::uint8_t capa)` | Atribui a camada de desenho; valores maiores que 2 são convertidos em 2. |
| `std::int8_t prioridadRender() const` | Retorna a prioridade de renderização, de -8 a 8; o maior é desenhado na frente em caso de sobreposição. |
| `void setPrioridadRender(int prioridad)` | Atribui a prioridade de renderização limitada a [-8, 8]. |
| `bool esPrimerPlano() const` | Retorna `true` se o modelo estiver na camada de primeiro plano. |
| `void setPrimerPlano(bool primerPlano)` | Coloca o modelo na camada de primeiro plano ou na de mundo. |
| `ModoImpostor modoImpostor() const` | Retorna o modo de impostor do modelo. |
| `void setModoImpostor(ModoImpostor modo)` | Atribui o modo de impostor. |
| `void setModoImpostor(std::uint8_t modo)` | Atribui o modo de impostor a partir de seu valor numérico; valores maiores que 2 são convertidos em `Automatico`. |
| `void setAssetManager(AssetManager * assets)` | Injeta o gerenciador de assets com o qual as próximas cargas compartilham malhas em cache. |
| `void setRegistroDiagnosticos(RegistroDiagnosticos * registro)` | Injeta o registro onde são informados os erros de carga de malha. |
| `const Mesh * getMesh() const` | Retorna a malha ativa: a dinâmica, se existir, e caso contrário a compartilhada, ou `nullptr` se não houver malha carregada. |
| `bool esMallaDinamica() const` | Retorna `true` se o modelo usar uma cópia dinâmica da malha. |
| `bool habilitarMallaDinamica()` | Cria uma cópia modificável da malha compartilhada com um identificador de instância novo e revisão de geometria 1. Retorna `true` se já existia ou foi criada, e `false` se não houver malha carregada. |
| `void asignarMallaDinamica(std::shared_ptr<Mesh> malla)` | Usa `malla` como malha dinâmica, definindo sua revisão de geometria como no mínimo 1; com `nullptr`, descarta a malha dinâmica. |
| `std::size_t cantidadVertices() const` | Retorna a quantidade de vértices da malha ativa, ou 0 se não houver malha. |
| `std::size_t leerVertices(float * salidaXyz,std::size_t maxVertices,std::size_t * cantidadTotal=nullptr) const` | Copia em `salidaXyz` as coordenadas XYZ de até `maxVertices` vértices da malha ativa e retorna quantos copiou; se `cantidadTotal` for passado, escreve nele o total de vértices. |
| `bool actualizarVerticesDinamicos(const float * xyz,std::size_t cantidadVertices,bool recalcularNormales=true)` | Substitui as posições da malha dinâmica, criando-a se necessário, pelos valores XYZ dados; opcionalmente recalcula normais e tangentes e incrementa a revisão de geometria. Retorna `false` se a quantidade não coincidir, se houver valores não finitos ou se não houver malha. |
| `const std::vector<vec3> & getVertices() const` | Retorna os vértices em espaço local da malha ativa, ou uma referência a um vetor vazio estático se não houver malha. |
| `bool getBoundingBox(vec3 & outMin,vec3 & outMax) const` | Calcula a caixa delimitadora local da malha ativa em `outMin` e `outMax`. Retorna `false` se não houver malha ou não for possível calculá-la. |
| `void serializeComponent(std::ostream * fileNamePathContentObject) override` | Escreve a assinatura `MDL1`, a versão mínima necessária (1 a 4), o tamanho do bloco e o caminho relativo ao projeto, seguido dos bytes de camada, prioridade e impostor apenas quando forem diferentes de seus valores padrão. |
| `void deserializeComponent(std::istream * fileNamePathContentObject) override` | Com a assinatura `MDL1` valida versão e tamanho (marca falha no fluxo se forem inválidos ou o caminho exceder 4096 bytes), lê o caminho como absoluto e os campos opcionais de acordo com a versão, e pula para o final do bloco. Sem assinatura rebobina e lê um caminho precedido por um `size_t`. |
| `void onLoaded(GameObject & owner) override` | Carrega a malha do caminho após desserializar o componente. |

#### `enum Model::CapaDibujo`

Camada de desenho 3D do modelo: `Mundo` (profundidade e projeção principais), `PrimerPlano` (limpa a profundidade e usa a projeção de primeiro plano) e `Overlay3D` (limpa a profundidade depois do primeiro plano).

#### `enum Model::ModoImpostor`

Uso do impostor (billboard com normal map gerado por bake) no lugar da malha: `Automatico` conforme a configuração de desempenho do projeto, `Siempre` a qualquer distância, ou `Nunca`.

### [`Objetos/Componentes/Render/ResolvedorMateriales.h`](../../FunshiEngineGL/src/Objetos/Componentes/Render/ResolvedorMateriales.h)

#### `class ResolvedorMateriales`

Implementação de `IResolutorMateriales`: para cada região, retorna primeiro o material dessa região no componente `Materiales`, depois o `Material` único do objeto e, se não houver nenhum, `nullptr`.

| Função | Descrição |
|---|---|
| `const IMaterial * materialDeRegion(const GameObject * objeto,const std::string & nombreRegion) const override` | Retorna o material da região no componente `Materiales` do objeto, ou o `Material` único do objeto se a região não tiver, ou `nullptr` se o objeto for nulo ou não tiver material. |

### [`Objetos/Componentes/Render/Skybox.h`](../../FunshiEngineGL/src/Objetos/Componentes/Render/Skybox.h)

#### `class Skybox`

Componente de céu: caminhos das seis faces de um cubemap (+X, -X, +Y, -Y, +Z, -Z) que, se visível, substitui o degradê do céu, e uma neblina atmosférica opcional com cor e distâncias de início e fim aplicada às malhas 3D. O primeiro skybox visível da cena é o utilizado.

| Função | Descrição |
|---|---|
| `void serializeComponent(std::ostream * file) override` | Escreve os seis caminhos das faces relativos ao projeto e a visibilidade, seguidos de um bloco com assinatura `FSk2` com a névoa: ativação, cor, início e fim. |
| `void deserializeComponent(std::istream * file) override` | Aceita a assinatura `FSk2` no início ou no final: lê os seis caminhos como absolutos e a visibilidade, restabelece a névoa padrão e lê seus dados se encontrar a assinatura. |
| `Skybox() = default` | Construtor padrão: sem faces atribuídas, visível e com a neblina desativada (cor areia, início 22 e fim 95). |
| `const std::string & getCaraMasX() const` | Retorna o caminho da face +X (direita) do cubemap. |
| `void setCaraMasX(const std::string & s)` | Atribui o caminho da face +X (direita). |
| `const std::string & getCaraMenosX() const` | Retorna o caminho da face -X (esquerda) do cubemap. |
| `void setCaraMenosX(const std::string & s)` | Atribui o caminho da face -X (esquerda). |
| `const std::string & getCaraMasY() const` | Retorna o caminho da face +Y (superior) do cubemap. |
| `void setCaraMasY(const std::string & s)` | Atribui o caminho da face +Y (superior). |
| `const std::string & getCaraMenosY() const` | Retorna o caminho da face -Y (inferior) do cubemap. |
| `void setCaraMenosY(const std::string & s)` | Atribui o caminho da face -Y (inferior). |
| `const std::string & getCaraMasZ() const` | Retorna o caminho da face +Z (frontal) do cubemap. |
| `void setCaraMasZ(const std::string & s)` | Atribui o caminho da face +Z (frontal). |
| `const std::string & getCaraMenosZ() const` | Retorna o caminho da face -Z (traseira) do cubemap. |
| `void setCaraMenosZ(const std::string & s)` | Atribui o caminho da face -Z (traseira). |
| `bool getVisible() const` | Retorna `true` se o cubemap deve ser desenhado. |
| `void setVisible(bool v)` | Mostra ou oculta o cubemap. |
| `bool getFogEnabled() const` | Retorna `true` se a névoa estiver ativa. |
| `void setFogEnabled(bool v)` | Ativa ou desativa a névoa. |
| `const float * getFogColor() const` | Retorna a cor RGB da névoa. |
| `void setFogColor(float r,float g,float b)` | Atribui a cor RGB da névoa. |
| `float getFogStart() const` | Retorna a distância na qual a névoa começa. |
| `void setFogStart(float v)` | Atribui a distância na qual a névoa começa. |
| `float getFogEnd() const` | Retorna a distância na qual a névoa é completa. |
| `void setFogEnd(float v)` | Atribui a distância na qual a névoa é completa. |

### [`Objetos/Componentes/Render/SpriteRenderer.h`](../../FunshiEngineGL/src/Objetos/Componentes/Render/SpriteRenderer.h)

#### `class SpriteRenderer`

Componente de sprite 2D: estado editável de um quad texturizado centrado no objeto (caminho da textura, tonalidade RGBA, tamanho em unidades de mundo, região UV, espelhamento horizontal e filtragem nearest). É desenhado pela passada de sprites do renderer de cena, com a transformação do objeto; é serializado com a assinatura `FSp2`.

| Função | Descrição |
|---|---|
| `SpriteRenderer()` | Construtor padrão: sem textura, tonalidade branca opaca, tamanho 1x1, região UV completa, sem espelhamento e com filtragem linear. |
| `void setRutaTextura(const std::string & ruta)` | Atribui o caminho da textura do sprite. |
| `const std::string & getRutaTextura() const` | Retorna o caminho da textura do sprite. |
| `const float * getTint() const` | Retorna a tonalidade RGBA; seu alfa multiplica o da textura. |
| `void setTint(float r,float g,float b,float a)` | Atribui o tom RGBA do sprite. |
| `const float * getTamano() const` | Retorna a largura e a altura do sprite em unidades do mundo. |
| `void setTamano(float ancho,float alto)` | Atribui a largura e a altura do sprite em unidades de mundo. |
| `const float * getUvRect() const` | Retorna a região da textura (u0, v0, u1, v1) que o sprite mostra. |
| `void setUvRect(float u0,float v0,float u1,float v1)` | Atribui a região da textura que o sprite mostra, por exemplo um quadro de uma folha de sprites. |
| `bool getFlipX() const` | Retorna `true` se o sprite for espelhado horizontalmente. |
| `void setFlipX(bool flip)` | Ativa ou desativa o espelhamento horizontal do sprite. |
| `bool getFiltroCercano() const` | Retorna `true` se a textura for amostrada com filtragem de vizinho mais próximo (`GL_NEAREST`). |
| `void setFiltroCercano(bool cercano)` | Escolhe entre filtragem por vizinho mais próximo e linear para a textura. |
| `void serializeComponent(std::ostream * file) override` | Escreve a assinatura `FSp2`, o tom, o tamanho, a região UV, o caminho da textura relativo ao projeto e um byte de flags com a filtragem por vizinho mais próximo. |
| `void deserializeComponent(std::istream * file) override` | Lê a tonalidade, o tamanho e a região UV; com assinatura `FSp1` ou `FSp2` lê também o caminho (convertido em absoluto e descartado se exceder 4096 bytes), e com `FSp2` a filtragem de vizinho mais próximo. Sem assinatura rebobina e não lê caminho. |

### [`Objetos/Componentes/Render/SpriteRenderer.cpp`](../../FunshiEngineGL/src/Objetos/Componentes/Render/SpriteRenderer.cpp)

#### Funções livres e internas

| Função | Descrição |
|---|---|
| `void escribirPath(std::ostream * file,const std::string & path)` | Escreve `path` no fluxo binário como um comprimento `uint32_t` seguido de seus bytes. |
| `void leerPath(std::istream * file,std::string & path)` | Lê do fluxo binário um caminho escrito como comprimento `uint32_t` mais bytes e o converte em absoluto com `EditorConfig::absolutizarRuta`. Se o comprimento ultrapassar `kMaxSpritePathLength`, pula o bloco e deixa `path` vazio. |

## Objetos/Componentes/RigidBody

Componente `RigidBody` que conecta um `GameObject` à simulação física do Bullet: possui o `btRigidBody` construído sobre a forma do `Collider` (e dos colliders filhos sem corpo próprio, como forma composta), sincroniza a pose entre a física e o `Transform` e expõe massa, gravidade, atrito, bloqueios por eixo, sensor, camadas, CCD e impulsos. Inclui a serialização binária de seu estado.

### [`Objetos/Componentes/RigidBody/RigidBody.h`](../../FunshiEngineGL/src/Objetos/Componentes/RigidBody/RigidBody.h)

#### `class RigidBody`

Componente de corpo físico que possui seu `btRigidBody`, seu `btDefaultMotionState` e, se houver colliders filhos sem corpo, uma `btCompoundShape`; a forma base é emprestada pelo `Collider` associado. Sincroniza a pose em ambos os sentidos com o `Transform`, aplica massa, gravidade por corpo, atrito, bloqueios por eixo, sensor, camada de colisão, CCD e repouso, e oferece impulsos e velocidades para scripts.

| Função | Descrição |
|---|---|
| `void serializeComponent(std::ostream * fileNamePathContentObject) override` | Escreve o marcador do componente, a revisão do formato (4 se camada, CCD ou repouso forem diferentes de seus valores padrão, 3 caso contrário), estado ativo, massa, posição, rotação, gravidade, atrito, bloqueios por eixo, sensor e, na revisão 4, camada, CCD e repouso. |
| `void deserializeComponent(std::istream * fileNamePathContentObject) override` | Lê o estado com `leerEstado` e depois recria o corpo físico com `createRigidBody`. |
| `void leerEstado(std::istream * fileNamePathContentObject)` | Lê o estado salvo: com o marcador do componente, interpreta os campos de acordo com a revisão de formato (1 a 4), aplicando valores padrão aos ausentes e limitando camada e CCD; sem marcador, rebobina e lê apenas massa, posição e rotação. Marca `failbit` se a revisão for desconhecida. |
| `void aplicarPropiedades()` | Aplica ao `btRigidBody` o atrito, os fatores linear e angular conforme os bloqueios, o indicador de ausência de resposta de contato se for sensor, os parâmetros de CCD, o modo de repouso (conforme o corpo e a configuração do projeto) e a gravidade escalada ou nula. |
| `RigidBody(Collider * collider,float mass)` | Guarda o collider e a massa, inicializa a pose na origem com rotação identidade e cria o corpo físico com `createRigidBody`. |
| `~RigidBody()` | Destrutor padrão: libera o `btRigidBody`, o motion state e a forma composta próprios. |
| `void createRigidBody()` | Descarta o corpo anterior e, se houver collider com forma, cria um `btRigidBody` na pose global do collider com sua escala, agrupando em uma `btCompoundShape` os colliders filhos sem corpo próprio. Calcula a inércia com a massa efetiva, registra-se como ponteiro de usuário, desativa a simulação se não estiver ativo e aplica suas propriedades. |
| `void detachCollider()` | Desassocia o collider e destrói o corpo físico, deixando o componente inerte. Deve ser chamada com o corpo já retirado do mundo de física. |
| `void setCollider(Collider * nuevoCollider)` | Substitui o collider associado, invalida a última sincronização e recria o corpo físico. Deve ser chamado com o corpo fora do mundo de física. |
| `void syncPhysicsToGameObject()` | Copia a pose simulada para o objeto: sem pai, escreve a posição no collider; com pai, reconstrói a pose global do dono a partir do corpo e do deslocamento local do collider e escreve apenas posição e rotação. Omite o cálculo se nada mudou e preserva o `Transform` se o resultado não for finito. |
| `void syncGameObjectToPhysics(bool restablecerVelocidades=true)` | Leva ao corpo físico a pose e a escala globais atuais do collider, apenas se mudaram ou se `restablecerVelocidades` for solicitado (que além disso zera as velocidades). Atualiza as formas compostas, ativa ou suspende o corpo conforme seu estado e marca o AABB como desatualizado. |
| `bool estaActivo() const` | Retorna o indicador de ativo próprio do componente. |
| `void setActivo(bool activo)` | Altera o indicador de ativo; se a simulação ficar ativa, reativa o corpo e o sincroniza a partir do objeto, e caso contrário a suspende e zera as velocidades. |
| `void setDuenoActivo(bool activo)` | Registra se o `GameObject` dono se encontra ativo na hierarquia; reativa e sincroniza o corpo ou suspende a simulação e anula velocidades conforme o estado resultante. |
| `bool estaSimulacionActiva() const` | Retorna `true` se o componente e seu dono estiverem ativos. |
| `bool fijarVelocidadHorizontal(float x,float z)` | Atribui os componentes X e Z da velocidade linear conservando o Y e ativa o corpo. Retorna `false` apenas se não houver corpo; se a simulação estiver inativa ou os valores não forem finitos, não muda nada e retorna `true`. |
| `bool saltar(float velocidad)` | Se o corpo estiver apoiado no chão, atribui a velocidade vertical, ativa-o e marca que ele deixou o chão. Retorna `false` se não houver corpo, se a simulação estiver inativa, se ele não estiver no chão ou se o valor não for finito. |
| `bool aplicarImpulso(float x,float y,float z)` | Aplica um impulso no centro de massa e ativa o corpo. Retorna `false` se não houver corpo, se a simulação estiver inativa, se a massa efetiva não for positiva ou se algum valor não for finito. |
| `bool aplicarImpulsoEnPunto(float ix,float iy,float iz,float px,float py,float pz)` | Aplica o impulso (`ix`, `iy`, `iz`) no ponto de mundo (`px`, `py`, `pz`), gerando também rotação, e ativa o corpo. Retorna `false` nas mesmas condições de `aplicarImpulso`. |
| `bool aplicarTorque(float x,float y,float z)` | Aplica um impulso de torque e ativa o corpo. Retorna `false` se não houver corpo, se a simulação estiver inativa, se a massa efetiva não for positiva ou se algum valor não for finito. |
| `bool fijarVelocidadLineal(float x,float y,float z)` | Atribui a velocidade linear e ativa o corpo. Retorna `false` se não houver corpo dinâmico ativo ou algum valor não for finito. |
| `bool obtenerVelocidadLineal(float * outX,float * outY,float * outZ) const` | Escreve a velocidade linear nos ponteiros não nulos. Retorna `false` se não houver corpo. |
| `bool fijarVelocidadAngular(float x,float y,float z)` | Atribui a velocidade angular e ativa o corpo. Retorna `false` se não houver corpo dinâmico ativo ou algum valor não for finito. |
| `bool obtenerVelocidadAngular(float * outX,float * outY,float * outZ) const` | Escreve a velocidade angular nos ponteiros não nulos. Retorna `false` se não houver corpo. |
| `void actualizarEstadoSuelo(bool apoyado)` | Registra se o corpo se apoia no chão, condição usada por `saltar`. |
| `float masa() const` | Retorna a massa configurada (0 significa estático). |
| `float masaEfectiva() const` | Retorna a massa com a qual se simula: 0 se o collider só admitir ser estático (por exemplo, um terreno) e a massa configurada nos demais casos. |
| `bool fijarMasa(float masa)` | Atribui a massa (negativa é tomada como 0), recalcula a inércia e o indicador de objeto estático do corpo e o ativa. Retorna `false` se o valor não for finito. |
| `bool usaGravedad() const` | Retorna `true` se o corpo for acelerado pela gravidade do mundo. |
| `void fijarUsoGravedad(bool usar)` | Ativa ou desativa a gravidade para este corpo e aplica as propriedades. |
| `float escalaGravedad() const` | Retorna o fator que multiplica a gravidade do mundo para este corpo. |
| `bool fijarEscalaGravedad(float escala)` | Atribui o fator de gravidade e aplica as propriedades. Retorna `false` se o valor não for finito. |
| `float friccion() const` | Retorna o atrito de contato (0 desliza). |
| `bool fijarFriccion(float friccion)` | Atribui o atrito de contato (negativo é tomado como 0) e aplica as propriedades. Retorna `false` se o valor não for finito. |
| `bool posicionCongelada(int eje) const` | Retorna `true` se a translação no eixo indicado (0 = X, 1 = Y, 2 = Z) fica bloqueada; `false` para eixos fora do intervalo. |
| `void fijarFreezePosicion(bool x,bool y,bool z)` | Bloqueia ou libera a translação em cada eixo e aplica as propriedades. |
| `bool rotacionCongelada(int eje) const` | Retorna `true` se a rotação em torno do eixo indicado estiver bloqueada; `false` para eixos fora do intervalo. |
| `void fijarFreezeRotacion(bool x,bool y,bool z)` | Bloqueia ou libera a rotação em torno de cada eixo e aplica as propriedades. |
| `void fijarRestricciones2D()` | Restringe o corpo ao plano XY bloqueando a translação em Z e a rotação em X e Y, sem remover os demais bloqueios, e aplica as propriedades. |
| `bool esSensor() const` | Retorna `true` se o corpo for um sensor que detecta contatos sem resposta física. |
| `void fijarSensor(bool esSensor)` | Converte o corpo em sensor ou em sólido e aplica as propriedades. |
| `int capaColision() const` | Retorna a camada de colisão do corpo (0 a 31). |
| `void fijarCapaColision(int nuevaCapa)` | Atribui a camada de colisão limitada a 0..31 e, se mudou, incrementa o contador global de revisão de camadas para que o mundo volte a filtrar pares. |
| `int modoCcd() const` | Retorna o modo de detecção contínua de colisões (0, 1 ou 2). |
| `void fijarModoCcd(int modo)` | Atribui o modo de CCD limitado a 0..2 e aplica as propriedades. |
| `bool puedeDormirCuerpo() const` | Retorna `true` se o corpo pode passar ao repouso quando fica parado. |
| `void fijarPuedeDormir(bool puede)` | Permite ou impede que o corpo entre em repouso e aplica as propriedades. |
| `static std::uint64_t revisionCapas()` | Retorna o contador global que é incrementado cada vez que algum corpo muda de camada de colisão. |
| `void aplicarGravedadMundo(float x,float y,float z)` | Guarda os componentes finitos da gravidade do mundo recebida do backend e aplica as propriedades do corpo. |
| `btRigidBody * getRigidBody()` | Retorna o `btRigidBody` próprio, ou `nullptr` se não houver corpo. |
| `Collider * getCollider() const` | Retorna o collider associado, ou `nullptr`. |
| `bool esCompuesto() const` | Retorna `true` se o corpo usar uma forma composta com mais de um collider. |
| `Collider * colliderDeSubShape(int indice) const` | Retorna o collider da subforma de índice `indice` da forma composta, ou o collider principal se o índice não for válido. |
| `void actualizarSubShapesCompuestas()` | Recalcula a escala e a transformação relativa de cada collider filho da forma composta em relação ao corpo e atualiza os que mudaram; se algum mudou, recalcula a AABB local e a marca como desatualizada. |
| `bool consumirAabbSucia()` | Retorna se a AABB do corpo ficou desatualizada no broadphase e limpa a marca. |

#### `struct RigidBody::UltimaSincronizacion`

Dados da última escrita de `syncPhysicsToGameObject`: matriz do corpo, deslocamento do collider e pose escrita no dono, usados para omitir o recálculo quando nada mudou.

#### `enum RigidBody::ModoCcd`

Modo de detecção contínua de colisões: `CcdApagado`, `CcdSiempre` ou `CcdAutomatico` (somente quando o deslocamento por passo excede meio raio).

### [`Objetos/Componentes/RigidBody/RigidBody.cpp`](../../FunshiEngineGL/src/Objetos/Componentes/RigidBody/RigidBody.cpp)

#### Funções livres e internas

| Função | Descrição |
|---|---|
| `btTransform transformGlobalABullet(Transform & gt)` | Converte a translação e a rotação eixo-ângulo (em graus) de um `Transform` global em um `btTransform`; usa o eixo Y se o eixo de rotação for quase nulo. |
| `void recolectarCollidersHijosSinCuerpo(Entity * nodo,Collider * excluir,std::vector<Collider * > & salida)` | Percorre recursivamente os filhos de `nodo` e adiciona a `salida` os `Collider` com forma de colisão dos filhos que não têm `RigidBody` próprio, excluindo `excluir`. |
| `std::uint64_t & contadorCapas()` | Retorna uma referência ao contador estático de mudanças de camada de colisão. |

### [`Objetos/Componentes/RigidBody/RigidBodyDetalle.h`](../../FunshiEngineGL/src/Objetos/Componentes/RigidBody/RigidBodyDetalle.h)

#### Funções livres e internas

| Função | Descrição |
|---|---|
| `static void bulletWorldToMatrices(const btTransform & t,glm::vec3 & pos,glm::quat & rot)` | Extrai de um `btTransform` a posição como `glm::vec3` e a rotação como `glm::quat`. |

## Objetos/Componentes/Scripting

Componente `Script`, que associa a um `GameObject` um comportamento de usuário escrito em C++, Java, Rust ou Kotlin. Coordena com `ScriptRuntime` a compilação, o hot reload e o ciclo de vida do comportamento (início, ativação, atualização, contatos, parada) e serializa o caminho do código-fonte junto com os valores e metadados de seus campos `SerializeField`.

### [`Objetos/Componentes/Scripting/Script.h`](../../FunshiEngineGL/src/Objetos/Componentes/Scripting/Script.h)

#### `class Script`

Componente de comportamento do usuário. Aponta para um arquivo fonte (`.cpp`, `.java`, `.rs` ou `.kt`) que o backend correspondente compila e carrega a quente, executa o ciclo `onStart`/`onEnable`/`onUpdate`/`onDisable`/`onStop` e os avisos de contato, recarrega quando o fonte muda e guarda os campos refletidos (`SerializeField`) editados pelo Inspetor.

| Função | Descrição |
|---|---|
| `~Script()` | Chama `liberarComportamiento`: descarrega o comportamento carregado sem invocar `onStop`. |
| `void extraerValores()` | Se o comportamento for válido, substitui os valores salvos pelos que a instância viva possui. |
| `bool cargarActual(std::string & error)` | Compila e carrega o fonte atribuído por meio de `ScriptRuntime::compilarYCargar`. Retorna `false` e escreve o motivo em `error` se não houver fonte atribuído ou se o carregamento falhar. |
| `bool cambioFuenteConThrottle() const` | Retorna `true` se o fonte mudou desde o último carregamento, consultando `ScriptRuntime` no máximo a cada 500 ms; sempre `false` se não estiver carregado, se for pré-compilado ou se o hot reload estiver desabilitado. |
| `void serializeComponent(std::ostream * fileNamePathContentObject) override` | Escreve o número mágico e a versão, o caminho do código-fonte relativo à raiz de assets, o nome da classe, os valores de `SerializeField` (extraídos da instância se estiver em jogo), o nome do componente e os metadados dos campos. |
| `void deserializeComponent(std::istream * fileNamePathContentObject) override` | Lê o componente validando comprimentos: com número mágico, o caminho tornado absoluto, a classe, os valores, o nome e os metadados de acordo com a versão; sem ele, apenas caminho e classe via `setDllPath`. Diante de dados inválidos marca o fluxo com `failbit` e, ao terminar, descarrega o comportamento para que seja carregado novamente. |
| `Script() = default` | Construtor padrão: sem fonte atribuído e sem comportamento carregado. |
| `Script(const Script &) = delete` | Construtor de cópia excluído: `Script` não pode ser copiado. |
| `Script & operator =(const Script &) = delete` | Operador de atribuição por cópia excluído: `Script` não pode ser copiado. |
| `void setDllPath(std::string dllPath)` | Atribui o caminho do código-fonte, deduz o nome da classe a partir do nome do arquivo (ou armazena uma mensagem de formato se a extensão não for válida), libera o comportamento anterior e reinicia o estado de carga, inicialização e erro. |
| `void setRegistroDiagnosticos(RegistroDiagnosticos * registro)` | Define o registro de diagnóstico onde são reportadas as falhas de carga; `nullptr` usa o global. |
| `std::string getPath() const` | Retorna uma cópia do caminho do código-fonte atribuído. |
| `const std::string & getNameClass() const` | Retorna o nome de classe deduzido do código-fonte. |
| `const std::string & getNombreComponente() const` | Retorna o nome personalizado do componente (vazio se não tiver). |
| `void setNombreComponente(std::string nombre)` | Define o nome personalizado do componente. |
| `std::string nombreParaMostrar() const` | Retorna o nome personalizado, ou o nome da classe se não houver, ou `"Script"` se ambos forem vazios. |
| `void iniciarSiNecesario(GameObject * owner)` | Se houver fonte, se o carregamento não for adiado e ainda não tiver iniciado, carrega o comportamento se faltar, injeta os valores salvos, invoca `onStart` e, se o objeto estiver ativo na hierarquia, `onEnable`; guarda o erro de execução, se houver. |
| `void sincronizarEstadoActivo(GameObject * owner)` | Durante o jogo, se o estado ativo do objeto na hierarquia mudou, invoca `onEnable` ou `onDisable` conforme o caso. |
| `void actualizar(GameObject * owner,float deltaTime)` | Ciclo por quadro: carrega o comportamento se ele faltar (salvo carregamento adiado), recarrega-o se o fonte mudou, inicia-o na primeira vez (injeção de valores, `onStart` e `onEnable`) e invoca `onUpdate` com `deltaTime`. Não faz nada sem fonte ou se o comportamento falhou. |
| `void detener(GameObject * owner)` | Se estava iniciado, invoca `onDisable` (se estava ativo) e `onStop`, marca o script como parado e conserva os últimos valores da instância para o Inspector. |
| `void notificarContacto(GameObject * owner,Collider * propio,Collider * otro,TipoContacto tipo)` | Se o script estiver iniciado e carregado, encaminha ao comportamento o contato entre o collider próprio e o outro com sua fase. |
| `void recargar(GameObject * owner)` | Força a recompilação: se estava em jogo, preserva os valores e invoca `onDisable` e `onStop`, descarrega o comportamento e o carrega novamente sem iniciá-lo. |
| `void cargarSiNecesario()` | Compila e carrega o código-fonte uma única vez sem invocar `onStart`: registra `SCRIPT_LOAD_FAILED` nos diagnósticos se falhar, conecta a tabela de serviços a uma instância C++, alinha por nome os valores salvos com os campos do script e os injeta na instância. |
| `void liberarComportamiento()` | Se houver um comportamento carregado, guarda os metadados de seus campos, descarrega-o sem invocar `onStop` (liberando backend e referências globais) e reinicia os indicadores de carregamento, início, atividade e adiamento. |
| `bool necesitaCompilar() const` | Retorna `true` se há fonte atribuído e ele ainda não foi carregado ou se o fonte mudou. |
| `bool listoEnCache() const` | Retorna `true` se existe um artefato compilado vigente para o fonte e a classe atuais. |
| `bool aplicarCarga(GameObject * owner)` | Executa o carregamento que falta ou, se o fonte mudou, a recarga; é usada pela fila de compilação da cena de jogo. Retorna se o comportamento ficou válido. |
| `void setAplazarCarga(bool aplazar)` | Indica se a carga é adiada para a fila de compilação da cena; enquanto for, `actualizar` e `iniciarSiNecesario` não compilam. |
| `bool getAplazarCarga() const` | Retorna se o carregamento foi adiado para a fila de compilação. |
| `const std::string & rutaFuente() const` | Retorna uma referência ao caminho do código-fonte atribuído. |
| `const std::vector<ReflejoScripts::DefCampo> & obtenerCampos() const` | Retorna as definições dos campos refletidos que o Inspector mostra. |
| `std::vector<ReflejoScripts::ValorCampo> & obtenerValores()` | Retorna uma referência modificável aos valores dos campos refletidos. |
| `const std::vector<ReflejoScripts::ValorCampo> & obtenerValores() const` | Retorna uma referência constante aos valores dos campos refletidos. |
| `void escribirCampo(int indice,const ReflejoScripts::ValorCampo & valor)` | Substitui o valor do campo `indice` (ignora índices fora do intervalo) e, se houver instância válida, reinjeta todos os valores nela. |
| `bool estaCargado() const` | Retorna `true` se o comportamento estiver carregado e for válido. |
| `bool estaEnPlay() const` | Retorna `true` se `onStart` já foi invocado e o script não foi parado. |
| `std::string ultimoError() const` | Retorna a última mensagem de erro de carga ou execução. |

### [`Objetos/Componentes/Scripting/ScriptDetalle.h`](../../FunshiEngineGL/src/Objetos/Componentes/Scripting/ScriptDetalle.h)

#### Funções livres e internas

| Função | Descrição |
|---|---|
| `ReflejoScripts::DefCampo metadatosCampo(const ReflejoScripts::DefCampo & campo)` | Retorna uma cópia da definição de campo apenas com nome, etiqueta de tipo, tipo de componente e subcampos, copiados de forma recursiva. |
| `std::vector<ReflejoScripts::DefCampo> metadatosCampos(const std::vector<ReflejoScripts::DefCampo> & campos)` | Aplica `metadatosCampo` a cada definição e retorna o vetor resultante. |

### [`Objetos/Componentes/Scripting/ScriptSerializacion.cpp`](../../FunshiEngineGL/src/Objetos/Componentes/Scripting/ScriptSerializacion.cpp)

#### Funções livres e internas

| Função | Descrição |
|---|---|
| `std::vector<ReflejoScripts::DefCampo> metadatosDesdeValores(const std::vector<ReflejoScripts::ValorCampo> & valores)` | Reconstrói as definições de campo (nome, etiqueta e subcampos) a partir de uma árvore de valores; para os grupos repetidos, toma a estrutura do primeiro elemento. |
| `void guardarMetadatos(std::ostream & archivo,const std::vector<ReflejoScripts::DefCampo> & campos)` | Escreve em binário a quantidade de campos e, para cada um, o nome, a etiqueta de tipo e seus subcampos de forma recursiva. |
| `std::vector<ReflejoScripts::DefCampo> cargarMetadatos(std::istream & archivo,unsigned profundidad=0)` | Lê de forma recursiva as definições escritas por `guardarMetadatos`, validando quantidades, comprimentos, rótulos e profundidade máxima; diante de dados inválidos marca `failbit` e retorna um vetor vazio. |

## Objetos/Componentes/Sombras

Componente `Sombras`, que armazena os ajustes da sombra projetada por uma luz. É anexado ao mesmo objeto que a luz e o renderizador o consulta para configurar a passada de sombras; limita cada ajuste a um intervalo válido e é serializado com uma marca de formato própria.

### [`Objetos/Componentes/Sombras/Sombras.h`](../../FunshiEngineGL/src/Objetos/Componentes/Sombras/Sombras.h)

#### `class Sombras`

Componente que armazena os ajustes da sombra da luz do mesmo objeto: se ela se encontra ativada, a resolução do shadow map (potência de dois), o viés em unidades do mundo, a intensidade do escurecimento, o raio do frustum ortográfico e a distância máxima dos projetores. O renderizador busca este componente no dono de cada luz para ler esses valores.

| Função | Descrição |
|---|---|
| `void serializeComponent(std::ostream * file) override` | Escreve no fluxo uma marca de formato, o número de versão do formato (2) e os seis ajustes da sombra em binário. Não faz nada se o fluxo não for válido. |
| `void deserializeComponent(std::istream * file) override` | Lê os ajustes da sombra a partir do fluxo; se a marca de formato não aparecer ou a versão lida for menor que 2, o viés recebe `kSesgoPorDefecto`. Limita todos os valores com os setters e, se o fluxo não for válido, informa por `std::cerr` e não modifica o componente. |
| `Sombras()` | Construtor padrão: sombra ativada, resolução 1024, viés `kSesgoPorDefecto`, intensidade 1, raio 20 e distância 60. |
| `bool estaActivado() const` | Indica se a luz projeta sombra. |
| `void setActivado(bool valor)` | Ativa ou desativa a projeção de sombra sem alterar os demais ajustes. |
| `int getResolucion() const` | Retorna o lado do mapa de sombras em pixels. |
| `void setResolucion(int valor)` | Define a resolução do mapa de sombras limitando-a entre 256 e 4096 e arredondando-a para baixo até a potência de dois mais próxima. |
| `float getSesgo() const` | Retorna o viés de profundidade em unidades do mundo. |
| `void setSesgo(float valor)` | Define o viés limitado entre 0 e `kSesgoMaximo` (2). |
| `float getFuerza() const` | Retorna a intensidade da sombra, entre 0 (sem efeito) e 1 (sombra completa). |
| `void setFuerza(float valor)` | Define a intensidade da sombra limitada entre 0 e 1. |
| `float getRadio() const` | Retorna o semilado do frustum ortográfico da luz. |
| `void setRadio(float valor)` | Define o semilado do frustum ortográfico limitado entre 0,5 e 1000. |
| `float getDistancia() const` | Retorna a distância máxima a partir da luz até a qual os projetores de sombra são desenhados. |
| `void setDistancia(float valor)` | Define a distância máxima de sombra limitada entre 1 e 5000. |

## Objetos/Componentes/Terreno

Componente de terreno por heightmap e ferramentas de edição. `Terreno` mantém os dados do arquivo `.ftern` (alturas, pintura por camadas e buracos), as camadas de textura e um registro de regiões modificadas por mapa; `PincelTerreno` e `TrazoTerreno` esculpem, pintam e perfuram o terreno e geram patches para desfazer e refazer.

### [`Objetos/Componentes/Terreno/PincelTerreno.h`](../../FunshiEngineGL/src/Objetos/Componentes/Terreno/PincelTerreno.h)

#### `enum ModoPincelTerreno`

Modo do pincel de terreno: `Subir`, `Bajar`, `Fijar` (leva a uma altura), `Suavizar`, `Pintar` (aumenta o peso de uma camada), `Hueco` (perfura) e `Tapar` (fecha buracos).

#### `struct OpcionesPincelTerreno`

Opções do pincel de terreno: modo, raio em unidades locais, intensidade (0–1), dureza (0 borda suave, 1 disco uniforme), altura de destino de `Fijar` e camada a pintar.

#### `struct ToquePincelTerreno`

Regiões modificadas por uma passada de pincel em cada mapa: alturas, pintura e buracos.

| Função | Descrição |
|---|---|
| `bool vacio() const` | Retorna `true` se o toque não modificou nenhum mapa. |

#### `struct ParcheMapa`

Cópia da região modificada de um mapa do terreno para desfazer e refazer: retângulo afetado, largura da linha do mapa, canais por célula e o conteúdo dessa região antes e depois da alteração.

| Função | Descrição |
|---|---|
| `bool vacio() const` | Retorna `true` se o retângulo salvo estiver vazio. |

#### `struct ParcheTerreno`

Registro completo de um traço de pincel: resolução do terreno para a qual é válido e um `ParcheMapa` de alturas, outro de pintura e outro de buracos. É usado para desfazer e refazer traços.

| Função | Descrição |
|---|---|
| `bool vacio() const` | Retorna `true` se os três patches estiverem vazios. |
| `std::size_t bytes() const` | Retorna os bytes ocupados pelos dados de antes e de depois de seus três `ParcheMapa`. |

#### `class TrazoTerreno`

Traço de pincel sobre um terreno, do momento em que é pressionado até ser solto. Copia cada mapa na primeira vez que o traço o modifica, acumula as regiões tocadas e, ao terminar, produz um `ParcheTerreno` para desfazer.

| Função | Descrição |
|---|---|
| `bool activo() const` | Retorna `true` se houver um traço em andamento. |
| `void empezar(const Terreno & terreno)` | Inicia um traço descartando o anterior; ele fica ativo somente se o terreno tiver dados e registra sua resolução. |
| `ToquePincelTerreno aplicar(Terreno & terreno,const OpcionesPincelTerreno & opciones,float x,float z,float dt)` | Aplica uma passada do pincel dentro do traço, copiando antes o mapa afetado se for a primeira vez e acumulando as regiões tocadas. Cancela o traço e retorna um toque vazio se os dados do terreno mudaram de resolução ou de canais durante o traço. |
| `ParcheTerreno terminar(const Terreno & terreno)` | Termina o traço e retorna um `ParcheTerreno` com o estado antes e depois das regiões tocadas em cada mapa copiado; retorna-o vazio se o traço não estava ativo ou se o terreno mudou de resolução. Sempre deixa o traço cancelado. |
| `void cancelar()` | Cancela o traço e libera as cópias dos mapas e as regiões acumuladas. |
| `const std::vector<std::uint16_t> * alturasIniciales() const` | Retorna as alturas do terreno no início do traço, ou `nullptr` se o traço não estiver ativo ou ainda não tiver modificado alturas. |

#### Funções livres e internas

| Função | Descrição |
|---|---|
| `float peso(float t,float dureza)` | Retorna o peso do pincel à distância normalizada `t`: 1 dentro do núcleo definido pela dureza, uma queda suave (smoothstep) até a borda e 0 a partir de `t = 1`. |
| `ToquePincelTerreno aplicar(Terreno & terreno,const OpcionesPincelTerreno & opciones,float x,float z,float dt)` | Aplica uma passada do pincel na posição local (`x`, `z`) sobre o mapa correspondente ao modo e marca no terreno a região modificada. Retorna o toque, vazio se o terreno não tiver dados ou se o raio ou `dt` não forem positivos. |
| `bool cortarRayo(const Terreno & terreno,const glm::vec3 & origen,const glm::vec3 & direccion,glm::vec3 & punto,const std::vector<std::uint16_t> * alturas=nullptr)` | Calcula a interseção de um raio em espaço local com a superfície do terreno, usando as alturas atuais ou o heightmap alternativo `alturas` se tiver o tamanho correto: recorta o raio com a caixa do terreno, avança de meia em meia célula e refina por bisseção. Retorna `true` e o ponto se houver corte. |
| `bool aplicarParche(Terreno & terreno,const ParcheTerreno & parche,bool antes)` | Aplica ao terreno o estado anterior ou posterior de um `ParcheTerreno` (a pintura apenas se os canais do splatmap coincidirem) e marca a região modificada. Retorna `false` se a resolução não coincidir ou se nada foi aplicado. |

### [`Objetos/Componentes/Terreno/PincelTerreno.cpp`](../../FunshiEngineGL/src/Objetos/Componentes/Terreno/PincelTerreno.cpp)

#### `enum (anônimo)::MapaPincel`

Mapa do terreno sobre o qual um modo de pincel atua: `Alturas`, `Splat` (pintura de camadas) ou `Huecos`.

#### Funções livres e internas

| Função | Descrição |
|---|---|
| `MapaPincel mapaDe(ModoPincelTerreno modo)` | Retorna o mapa que cada modo de pincel modifica: `Pintar` atua sobre o splatmap, `Hueco` e `Tapar` sobre o mapa de buracos e o resto sobre as alturas. |
| `void agregar(RectMapa & rect,int x,int z)` | Amplia o retângulo para que inclua a célula (`x`, `z`). |
| `void rango(float centro,float radio,float paso,int maximo,int & i0,int & i1)` | Calcula o intervalo de índices `[i0, i1]` de uma grade com separação `paso` que cobre `centro ± radio`, limitado a `[0, maximo]`. |
| `RegionTerreno regionVertices(const fa::DatosTerrenoAsset & d,const ToquePincelTerreno & t)` | Converte as regiões tocadas por um pincel em uma região de vértices do heightmap: une a região de alturas, a de pintura escalada a partir da resolução do splatmap com uma margem de um vértice e a de buracos estendida em um vértice. |
| `void marcar(Terreno & terreno,const ToquePincelTerreno & t)` | Notifica o terreno sobre a região de vértices afetada pelo toque, indicando quais mapas mudaram; não faz nada se o toque for vazio. |
| `std::uint16_t aAltura(float valor)` | Arredonda um valor e o limita ao intervalo de 16 bits sem sinal para guardá-lo como altura. |
| `ToquePincelTerreno pincelAlturas(fa::DatosTerrenoAsset & d,const OpcionesPincelTerreno & o,float cx,float cz,float dt)` | Aplica uma passada do pincel de alturas em (`cx`, `cz`): de acordo com o modo, sobe, desce, leva até a altura de destino ou suaviza com a média dos 3 × 3 vizinhos (lidos de uma cópia prévia), ponderando pelo peso radial do pincel e por `dt`. Retorna as células modificadas. |
| `ToquePincelTerreno pincelPintura(fa::DatosTerrenoAsset & d,const OpcionesPincelTerreno & o,float cx,float cz,float dt)` | Aplica uma passada do pincel de pintura: aumenta o peso da camada escolhida em cada texel do splatmap dentro do raio e reduz proporcionalmente os demais canais para que a soma continue sendo 255. Retorna um toque vazio se o splatmap ou a camada não forem válidos. |
| `ToquePincelTerreno pincelHuecos(fa::DatosTerrenoAsset & d,const OpcionesPincelTerreno & o,float cx,float cz)` | Marca como buraco (`Hueco`) ou como sólido (`Tapar`) cada célula do mapa de buracos cujo centro cai dentro do raio, sem aplicar dureza. Retorna as células modificadas. |
| `template<typename T> void copiarRect(const std::vector<T> & origen,int lado,int canales,const RectMapa & r,std::vector<T> & destino)` | Copia em `destino` o retângulo `r` de um mapa de lado `lado` com `canales` valores por célula. |
| `template<typename T> void pegarRect(std::vector<T> & destino,int lado,int canales,const RectMapa & r,const std::vector<T> & origen)` | Escreve o conteúdo de `origen` no retângulo `r` de um mapa de lado `lado` com `canales` valores por célula. |
| `template<typename T> ParcheMapa<T> armarParche(const std::vector<T> & antes,const std::vector<T> & despues,int lado,int canales,const RectMapa & rect)` | Constrói um `ParcheMapa` com o conteúdo do retângulo antes e depois de uma alteração; retorna-o vazio se o retângulo for vazio. |
| `template<typename T> bool pegarParche(std::vector<T> & mapa,const ParcheMapa<T> & parche,bool antes)` | Escreve no mapa o estado anterior (`antes` verdadeiro) ou posterior guardado no `ParcheMapa`. Retorna `false` se ele for vazio ou se o mapa for menor do que o necessário. |

### [`Objetos/Componentes/Terreno/Terreno.h`](../../FunshiEngineGL/src/Objetos/Componentes/Terreno/Terreno.h)

#### `enum MapaTerreno`

Mapas do terreno que têm revisão própria: `Alturas`, `Pintura` e `Huecos`.

#### `struct RegionTerreno`

Região retangular de vértices do heightmap, com limites inclusivos; é vazia quando o limite final é menor que o inicial.

| Função | Descrição |
|---|---|
| `bool vacia() const` | Retorna `true` se a região não contiver nenhum vértice. |
| `void unir(const RegionTerreno & otra)` | Amplia a região para que contenha também `otra`; se a região estiver vazia, adota a outra. |

#### `struct CapaTerreno`

Camada de pintura do terreno: nome, cor, textura e tamanho no mundo de cada repetição, normal map opcional com sua intensidade (0–2) e amostragem estocástica antirrepetição.

#### `struct EstadoCapasTerreno`

Captura das camadas do terreno e, opcionalmente, do splatmap com sua quantidade de canais; é usada para desfazer alterações nas camadas.

#### `class Terreno`

Componente de terreno baseado em um heightmap salvo em um arquivo `.ftern`. Mantém os dados (alturas, splatmap de camadas e mapa de buracos), a lista de camadas de pintura e parâmetros de desenho, e mantém revisões e um registro de regiões alteradas por mapa para que o renderer e o collider refaçam apenas o que foi modificado; os pincéis o editam por meio de `PincelTerreno`.

| Função | Descrição |
|---|---|
| `~Terreno() = default` | Destrutor padrão; libera os dados do terreno. |
| `static int canalesPara(int capas)` | Retorna a quantidade de canais do splatmap necessária para uma quantidade de camadas: 4 no mínimo, arredondada para o múltiplo de 4 superior. |
| `Terreno()` | Construtor: cria as quatro camadas iniciais com o nome, a cor e o tamanho de textura padrão, sem dados carregados. |
| `const std::string & getRutaDatos() const` | Retorna o caminho do arquivo `.ftern` do terreno. |
| `void setRutaDatos(const std::string & ruta)` | Altera o caminho do `.ftern` sem relê-lo; se o terreno ainda não tinha dados, carrega-os a partir desse caminho. |
| `bool cargarDatos(const std::string & ruta)` | Carrega os dados a partir do `.ftern` de `ruta` e o guarda como caminho do terreno. Se o caminho for vazio ou a leitura falhar, deixa o terreno sem dados e o motivo no último erro. Retorna `true` se carregou. |
| `bool guardarDatos()` | Escreve os dados em seu `.ftern` atual; equivale a `guardarDatosComo` com o caminho do terreno. |
| `bool guardarDatosComo(const std::string & ruta)` | Escreve os dados no `.ftern` de `ruta`, que passa a ser o caminho do terreno, e limpa a marca de alterações não salvas. Retorna `false` com o motivo no último erro se não houver dados, o caminho for vazio ou a escrita falhar. |
| `bool generar(const funshi::assets::ParametrosGeneracionTerreno & parametros,const std::string & rutaDestino)` | Gera um terreno procedural com os parâmetros indicados, salva-o em `rutaDestino` e o atribui como dados do terreno. Retorna `false` com o motivo no último erro se a geração ou o salvamento falharem. |
| `bool crearPlano(int resolucion,float ancho,float alto,float largo,float alturaNormalizada,const std::string & rutaDestino)` | Cria um terreno plano da resolução informada (2^n + 1 dentro do intervalo admitido) na altura normalizada indicada, com a primeira camada pintada, sem buracos, salva-o em `rutaDestino` e o atribui. Retorna `false` com o motivo se a resolução for inválida ou o salvamento falhar. |
| `bool cambiarResolucion(int resolucion)` | Altera a quantidade de vértices por lado reamostrando alturas e buracos, sem alterar a pintura, e marca todos os mapas como modificados. Retorna `false` com o motivo se não houver dados ou se a resolução não for válida. |
| `std::shared_ptr<const funshi::assets::DatosTerrenoAsset> copiaDatos() const` | Retorna uma cópia imutável compartilhada dos dados atuais para desfazer alterações que substituem o mapa inteiro, ou `nullptr` se não houver dados. |
| `void restaurarDatos(const funshi::assets::DatosTerrenoAsset & datos)` | Substitui os dados por uma cópia de `datos` sem alterar o caminho, ajusta os canais do splatmap às camadas atuais e marca todos os mapas como modificados. |
| `bool tieneDatos() const` | Retorna `true` se houver dados com resolução de pelo menos 2 e heightmap não vazio. |
| `const funshi::assets::DatosTerrenoAsset * datos() const` | Retorna um ponteiro somente leitura para os dados do terreno, ou `nullptr` se não houver. |
| `funshi::assets::DatosTerrenoAsset * datosEditables()` | Retorna um ponteiro modificável para os dados para os pincéis; depois de modificá-los, é necessário notificar com `marcarModificado` ou `marcarRegion`. |
| `void marcarModificado(bool alturas,bool pintura,bool huecos)` | Marca como completamente alterados os mapas indicados (nova revisão e registro esvaziado) e o terreno como modificado sem salvar. |
| `void marcarRegion(const RegionTerreno & region,bool alturas,bool pintura,bool huecos)` | Registra uma alteração em uma região de vértices para cada mapa indicado, com uma nova revisão; preserva as últimas 256 alterações por mapa e, ao descartar uma, adianta a revisão base. Marca o terreno como modificado sem salvar. |
| `bool regionDesde(MapaTerreno mapa,std::uint64_t vista,RegionTerreno & region) const` | Calcula em `region` a união das alterações do mapa posteriores à revisão `vista`. Retorna `false` se essa revisão for anterior à base do registro, caso em que é necessário reconstruir o mapa completo. |
| `bool tieneCambiosSinGuardar() const` | Retorna `true` se os dados tiverem alterações que não foram escritas no `.ftern`. |
| `const std::string & getUltimoError() const` | Retorna o motivo do último erro de carregamento, salvamento ou edição. |
| `float ancho() const` | Retorna a largura do terreno no espaço local (eixo X), ou 0 sem dados. |
| `float alto() const` | Retorna a altura máxima do terreno no espaço local (eixo Y), ou 0 sem dados. |
| `float largo() const` | Retorna o comprimento do terreno em espaço local (eixo Z), ou 0 sem dados. |
| `int resolucion() const` | Retorna a quantidade de vértices por lado do heightmap, ou 0 sem dados. |
| `void setTamano(float ancho,float alto,float largo)` | Altera o tamanho do terreno no mundo (mínimo 0.01 por eixo) sem modificar as alturas normalizadas e marca as alturas como modificadas. |
| `float alturaEn(float x,float z) const` | Retorna a altura interpolada bilinearmente na posição local (`x`, `z`); fora do terreno, usa a da borda mais próxima e, sem dados, retorna 0. |
| `std::array<float,3> normalEn(float x,float z) const` | Retorna a normal normalizada da superfície em (`x`, `z`) calculada por diferenças centrais de altura; sem dados, retorna (0, 1, 0). |
| `bool esHuecoEn(float x,float z) const` | Retorna `true` se a posição local (`x`, `z`) cair em uma célula marcada como buraco. |
| `int capaDominanteEn(float x,float z) const` | Retorna o índice da camada com maior peso no splatmap na posição local (`x`, `z`), ou -1 se não houver dados ou splatmap. |
| `int cantidadCapas() const` | Retorna a quantidade de camadas de pintura. |
| `const std::vector<CapaTerreno> & capas() const` | Retorna a lista de camadas de pintura. |
| `const CapaTerreno & capa(int indice) const` | Retorna a camada do índice indicado, limitado ao intervalo da lista. |
| `int agregarCapa(const CapaTerreno & capa)` | Adiciona uma camada ao final sem peso no splatmap, limitando sua cor e o tamanho da textura, e amplia os canais do splatmap se necessário. Retorna seu índice ou -1 se já houver 256 camadas. |
| `CapaTerreno capaNueva() const` | Retorna uma nova camada com o primeiro nome `"Capa N"` livre e uma cor obtida da paleta conforme a quantidade de camadas. |
| `bool quitarCapa(int indice)` | Remove a camada do índice: desloca os canais seguintes, distribui seu peso entre as camadas restantes em proporção ao que já tinham (ou o atribui à primeira) e reduz os canais se sobrarem. Retorna `false` se o índice não for válido ou se for a única camada. |
| `void setCantidadCapas(int cantidad)` | Ajusta a quantidade de camadas (entre 1 e 256) adicionando camadas novas ou removendo as do final. |
| `void setCapaNombre(int indice,const std::string & nombre)` | Altera o nome da camada indicada e incrementa a revisão de camadas; ignora índices fora do intervalo. |
| `void setCapaColor(int indice,float r,float g,float b)` | Altera a cor da camada indicada, limitando cada componente a [0, 1], e incrementa a revisão de camadas. |
| `void setCapaTextura(int indice,const std::string & ruta)` | Altera o caminho da textura da camada indicada e incrementa a revisão de camadas. |
| `void setCapaTamanoTextura(int indice,float tamano)` | Altera o tamanho no mundo de cada repetição da textura da camada (mínimo 0.01) e incrementa a revisão de camadas; ignora valores não finitos. |
| `void setCapaNormal(int indice,const std::string & ruta)` | Altera o caminho do mapa de normais da camada indicada e incrementa a revisão de camadas. |
| `void setCapaFuerzaNormal(int indice,float fuerza)` | Altera a intensidade do mapa de normais da camada, limitada a [0, 2], e incrementa a revisão de camadas; ignora valores não finitos. |
| `void setCapaAntiTiling(int indice,bool activar)` | Ativa ou desativa a amostragem antirrepetição da camada indicada e incrementa a revisão de camadas. |
| `EstadoCapasTerreno estadoCapas(bool conPintura) const` | Retorna uma captura das camadas e, se `conPintura` for verdadeiro e houver dados, do splatmap com sua quantidade de canais. |
| `void restaurarCapas(const EstadoCapasTerreno & estado)` | Restaura as camadas de uma captura e, se ela o incluir e seu tamanho coincidir, substitui o splatmap inteiro marcando a pintura como modificada; em seguida ajusta os canais e incrementa a revisão de camadas. |
| `float getDistanciaDetalle() const` | Retorna a distância até a qual o detalhe completo do terreno é desenhado (0 = automática). |
| `void setDistanciaDetalle(float distancia)` | Define a distância de detalhe completo, não negativa; ignora valores não finitos. |
| `float getContrasteMezcla() const` | Retorna o contraste da mistura por altura entre camadas (0 = mistura linear). |
| `void setContrasteMezcla(float contraste)` | Define o contraste de mesclagem por altura, limitado a [0, 8]; ignora valores não finitos. |
| `std::uint64_t revisionAlturas() const` | Retorna a revisão atual do mapa de alturas. |
| `std::uint64_t revisionPintura() const` | Retorna a revisão atual do splatmap. |
| `std::uint64_t revisionHuecos() const` | Retorna a revisão atual do mapa de buracos. |
| `std::uint64_t revisionCapas() const` | Retorna a revisão atual da lista de camadas. |
| `void onLoaded(GameObject & dueno) override` | Ao terminar de carregar o objeto na cena, lê os dados do `.ftern` se houver caminho e ainda não houver dados. |
| `void serializeComponent(std::ostream * file) override` | Serializa o componente em binário: se houver alterações não salvas, escreve antes o `.ftern`, e em seguida escreve o cabeçalho `FTE1`, a versão, o caminho relativo dos dados, a distância de detalhe, o contraste de mesclagem e cada camada com seus caminhos relativos. |
| `void deserializeComponent(std::istream * file) override` | Lê o componente a partir de binário: valida o cabeçalho (se não coincidir, retrocede o fluxo), aceita versões de 1 até a atual completando os campos ausentes com valores padrão, ajusta a quantidade de camadas e converte os caminhos em absolutos. Os dados do `.ftern` são carregados depois em `onLoaded`. |
| `std::uint64_t & revision(MapaTerreno mapa)` | Retorna uma referência modificável ao contador de revisão do mapa indicado. |
| `std::uint64_t revision(MapaTerreno mapa) const` | Retorna o valor da revisão do mapa indicado. |
| `void cambioCompleto(MapaTerreno mapa)` | Marca um mapa como completamente alterado: incrementa sua revisão, define-a como base e esvazia seu registro de alterações. |
| `void asignarDatos(std::unique_ptr<funshi::assets::DatosTerrenoAsset> datos,const std::string & ruta)` | Assume a posse dos novos dados e de seu caminho, limpa o erro e a marca de alterações não salvas, ajusta os canais às camadas e marca os três mapas como completamente alterados. |
| `bool ajustarCanales()` | Amplia os canais do splatmap se a quantidade de camadas o exigir e marca a pintura como alterada. Retorna `true` se reorganizou os canais. |
| `void reacomodarCanales(int canales)` | Reorganiza o splatmap para `canales` canais por texel (múltiplo de 4, mínimo 4), copiando os valores existentes e preenchendo com zeros. |
| `bool celdaEn(float x,float z,float & fx,float & fz) const` | Converte a posição local (`x`, `z`) em coordenadas fracionárias de célula, limitadas ao terreno. Retorna `false` se não houver dados ou as dimensões não forem positivas. |

#### `struct Terreno::RegistroCambios`

Registro das últimas alterações por região de um mapa: revisão base a partir da qual podem ser reconstruídas e fila de pares de revisão e região.

### [`Objetos/Componentes/Terreno/TerrenoCapas.cpp`](../../FunshiEngineGL/src/Objetos/Componentes/Terreno/TerrenoCapas.cpp)

#### `struct (anônimo)::CapaPorDefecto`

Valores padrão de uma camada inicial do terreno: nome, cor e tamanho da textura.

### [`Objetos/Componentes/Terreno/TerrenoSerializacion.cpp`](../../FunshiEngineGL/src/Objetos/Componentes/Terreno/TerrenoSerializacion.cpp)

#### Funções livres e internas

| Função | Descrição |
|---|---|
| `void escribirCadena(std::ostream * file,const std::string & texto)` | Escreve `texto` no fluxo binário como um comprimento `uint32_t` seguido de seus bytes. |
| `void leerCadena(std::istream * file,std::string & texto)` | Lê do fluxo uma string prefixada com seu comprimento de 32 bits; se o comprimento ultrapassar 4096, pula-a e deixa a string vazia. |
| `void escribirFloat(std::ostream * file,float valor)` | Escreve um `float` em binário no fluxo. |
| `float leerFloat(std::istream * file,float porDefecto)` | Lê um `float` binário do fluxo; retorna `porDefecto` se o valor lido não for finito. |
| `std::string relativa(const std::string & ruta)` | Converte um caminho absoluto em relativo à raiz de assets; caminhos vazios são retornados sem alterações. |
| `std::string absoluta(const std::string & ruta)` | Converte um caminho salvo como relativo em absoluto em relação à raiz de assets; os caminhos vazios são retornados sem alterações. |
