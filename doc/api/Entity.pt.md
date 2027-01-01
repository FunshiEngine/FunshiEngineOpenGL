# Referência da API — Entity

[Español](Entity.md) · [English](Entity.en.md) · **Português** · [Русский](Entity.ru.md) · [Deutsch](Entity.de.md) · [日本語](Entity.ja.md)

Base comum dos objetos de cena. `Entity` gerencia a propriedade dos componentes, a hierarquia pai-filho, o cálculo do transform global e a parte comum do formato binário de objetos.

Cada arquivo de `FunshiEngineGL/src/` aparece com suas classes, structs, uniões e enums; abaixo de cada tipo, uma tabela com todas as suas funções membro. As funções que não pertencem a um tipo (livres, de um namespace ou internas do arquivo) são listadas no final de cada arquivo.

## [`Entity/Entity.h`](../../FunshiEngineGL/src/Entity/Entity.h)

### `class Entity`

Classe base abstrata dos objetos de cena: possui seus componentes (sempre cria um `Transform` próprio), mantém seu lugar na hierarquia (pai, filhos e transform de origem) e calcula o transform global com cache. Implementa a parte comum da serialização binária (cabeçalho, transform de origem e componentes com tamanho de bloco) e delega à classe derivada, como `GameObject`, os atributos próprios e os nomes de arquivo.

| Função | Descrição |
|---|---|
| `void clearComponents()` | Esvazia a lista de componentes e o índice por tipo de `getComponent` e depois destrói todos os componentes que a entidade possui. |
| `void invalidarConsultasPorTipo()` | Esvazia o índice por tipo de `getComponent`. É chamado por `addComponent`, `deleteComponent` e `extractComponent` depois de alterar a lista (antes de destruir o componente removido) e por `clearComponents`. Também avisa uma mudança de hierarquia com `avisarCambioJerarquia`. |
| `void avisarCambioComponentes()` | Incrementa o contador de mudanças de componentes do registro de cena, se a entidade tiver um. É chamado por `addComponent` (ao adicionar), `deleteComponent`, `extractComponent` e `clearComponents`. |
| `template<typename T> T * buscarComponente() const` | Resolve `getComponent<T>` a partir do índice por tipo; se o tipo ainda não estiver nele, percorre a lista com `dynamic_cast` até o primeiro componente que é um `T` ou deriva de `T` e anota o resultado, também quando é `nullptr`. |
| `virtual std::uint32_t serializeFlags() const` | Retorna as flags que são escritas no cabeçalho do binário da entidade; a implementação base retorna 0. |
| `virtual void serializeLocalAtributes() = 0` | Escreve no binário os atributos próprios da entidade concreta (id, nome, estado, tag); é implementado por cada classe derivada. |
| `virtual void deserializeLocalAtributes() = 0` | Lê do binário os atributos próprios da entidade concreta; cada derivada a implementa. |
| `void serializeGlobalAtributes()` | Escreve o cabeçalho do binário (marca `FOB2`, versão 2 e flags da classe derivada), em seguida o transform de origem e por último os atributos locais da classe derivada. |
| `void serializeExternalAtributes()` | Escreve os atributos que não são próprios da entidade; atualmente, o transform de origem. |
| `void serializeTransformOrigin()` | Escreve um byte que indica se há transform de origem e, se houver, o nome de tipo `TransformOrigin`, um tamanho de bloco e os dados do `Transform`, retrocedendo ao final para completar o tamanho real escrito. |
| `void deserializeGlobalAtributes()` | Detecta o cabeçalho `FOB2` e, se for válido, salva a versão e as flags de leitura; caso contrário, rebobina e assume o formato da versão 1. Em seguida lê o transform de origem e os atributos locais da derivada. |
| `void deserializeExternalAtributes()` | Lê os atributos que não são próprios da entidade; atualmente, o transform de origem. |
| `void deserializeTransformOrigin()` | Lê o transform de origem de acordo com a versão do binário: se presente e o nome for `TransformOrigin`, cria um `Transform` próprio quando não houver um e carrega seus dados; com a versão 2 a leitura não passa do tamanho do bloco (`AdaptadorFlujo::LimitePayload`) e depois pula para o final do bloco. Diante de dados ausentes ou inválidos deixa o transform de origem em `nullptr`. Ao sair avisa uma mudança de hierarquia com `avisarCambioJerarquia`. |
| `void serializeEntityComponents()` | Escreve a quantidade de componentes e cada um como nome de tipo, tamanho de bloco e dados, em duas passadas: primeiro todos exceto `PropiedadesEscena` e `RigidBody`, e depois esses dois, para que ao ler o `RigidBody` ele encontre seu collider. |
| `void deserializeEntityComponents(GameObject & owner)` | Esvazia os componentes e lê do binário a quantidade e cada componente, criando-o com `ComponentFactory` para `owner`, carregando seus dados e adicionando-o; na versão 2 a leitura de cada componente não passa do tamanho do seu bloco (`AdaptadorFlujo::LimitePayload`), pula tipos desconhecidos pelo tamanho e interrompe diante de valores inválidos. Ao final chama `onLoaded(owner)` em cada componente que `addComponent` aceitou. |
| `virtual void serializeEntity()` | Ponto de extensão da escrita; a implementação base escreve os atributos globais com `serializeGlobalAtributes`. |
| `virtual void deserializeEntity()` | Ponto de extensão da leitura; a implementação base lê os atributos globais com `deserializeGlobalAtributes`. |
| `Entity()` | Cria uma entidade sem pai com uma lista de componentes que contém um `Transform` próprio. |
| `Entity(Entity * origin)` | Cria uma entidade com um `Transform` próprio, toma `origin` como pai e seu `Transform` como transform de origem, e registra-se como filha de `origin` se não for nulo. |
| `virtual ~Entity()` | Remove-se da lista de filhos de seu pai, desvincula seus filhos (pai e transform de origem em `nullptr`) e destrói seus componentes. Também avisa uma mudança de hierarquia com `avisarCambioJerarquia`. |
| `Binario * getMyBinario()` | Retorna o `Binario` usado para ler e escrever a entidade, ou `nullptr` se não houver um. |
| `void setOriginTransform(Transform * newOriginTransform)` | Libera o transform de origem próprio, se houver, e usa o transform indicado como origem sem assumir sua posse. Também avisa uma mudança de hierarquia com `avisarCambioJerarquia`. |
| `Transform * getOriginTransform() const` | Retorna o transform de origem (o do pai ou um lido do binário), ou `nullptr` se não houver. |
| `void setParentEntity(Entity * parent)` | Altera o pai: remove-se dos filhos do pai anterior, adiciona-se aos do novo e usa seu `Transform` como transform de origem (ou nenhum se o pai for `nullptr`); não faz nada se o pai não mudar. |
| `Entity * getParentEntity() const` | Retorna a entidade pai, ou `nullptr` se não tiver. |
| `const std::vector<Entity * > & getChildEntities() const` | Retorna a lista de entidades filhas diretas. |
| `bool addComponent(Component * component)` | Se o ponteiro já for um componente da entidade, retorna `false` sem tocá-lo; caso contrário, assume sua posse e o adiciona com a sobrecarga que recebe `std::unique_ptr`, cujo resultado retorna. |
| `bool addComponent(std::unique_ptr<Component> component)` | Adiciona o componente assumindo sua posse, a menos que seja nulo. Permite um único collider por objeto e um único componente por tipo, exceto os tipos que o `CatalogoComponentes` marca como múltiplos; se for rejeitado, o componente é destruído. Retorna `true` se foi adicionado e `false` se foi rejeitado. |
| `void deleteComponent(Component * component)` | Remove o componente da lista e o destrói; não faz nada se for nulo ou não pertencer à entidade. |
| `std::unique_ptr<Component> extractComponent(Component * component)` | Remove o componente da entidade sem destruí-lo e retorna sua posse, ou `nullptr` se for nulo ou não pertencer à entidade. |
| `Component * getComponentByName(const std::string & typeName)` | Retorna o primeiro componente cujo nome simples de tipo coincida com `typeName`, ou `nullptr` se não houver. |
| `void fijarContadorCambiosComponentes(std::uint64_t * contador)` | Define o contador de mudanças de componentes do registro de cena em que a entidade está; o registro o passa ao registrá-la e passa `nullptr` ao retirá-la. Fora de uma cena as adições e remoções de componentes não avisam ninguém. |
| `const Component * getComponentByName(const std::string & typeName) const` | Versão constante: percorre os componentes e retorna o primeiro cujo nome simples de tipo, obtido do cache de `nombreSimpleTipo`, coincida com `typeName`, ou `nullptr` se não houver. |
| `bool hasComponent(const std::string & typeName) const` | Retorna `true` se a entidade tem um componente com esse nome simples de tipo. |
| `ListaDE<Component * > * getComponents()` | Retorna a lista (não proprietária) de componentes da entidade. É somente para consulta: as inclusões e remoções passam por `addComponent`, `deleteComponent` e `extractComponent`, que mantêm o índice por tipo de `getComponent`. |
| `const ListaDE<Component * > * getComponents() const` | Retorna a lista (não proprietária) de componentes da entidade, em versão constante. |
| `template<typename T> T * getComponent()` | Template que retorna o primeiro componente, em ordem de inserção, que é um `T` ou deriva de `T` (`getComponent<Collider>()` encontra qualquer collider), ou `nullptr` se não houver. A resposta sai do índice por tipo da entidade: uma consulta repetida, com o tipo presente ou ausente, não percorre a lista de novo. |
| `template<typename T> const T * getComponent() const` | Template somente leitura com o mesmo resultado da versão mutável, como `const T *`; compartilha o índice por tipo. |
| `virtual bool saveEntity(std::string filename) = 0` | Salva a entidade em seu arquivo binário (o nome final é decidido pela classe derivada). Retorna `false` se não foi possível abrir o arquivo. |
| `virtual bool loadEntity(std::string filename) = 0` | Carrega a entidade a partir de seu arquivo binário (o nome final é decidido pela classe derivada). Retorna `false` se o arquivo não pôde ser aberto. |
| `virtual Transform * getGlobalTransform()` | Retorna o `Transform` global: o local composto com o global do pai (ou o transform de origem) e, se houver um `SocketHueso` ativo, com a matriz do osso do `AnimadorEsqueletico` do pai. A consulta do `SocketHueso` em cada nível sai do índice por tipo de `getComponent`, sem percorrer a lista quando não há nenhum. Retorna o local se não houver pai ou se este for identidade, reutiliza o cálculo se nada mudou e aponta sempre para o mesmo membro interno; `nullptr` se não houver `Transform`. O cálculo é reutilizado enquanto o `Transform` local e o global do pai usados forem os mesmos e tiverem a mesma revisão (`Transform::getRevision()`); com um `SocketHueso` ativo é recalculado a cada consulta. Se uma passada de `SceneRegistry::actualizarTransformsGlobales` fixou o global da entidade e desde então nenhuma revisão de `Transform` nem hierarquia mudou, retorna o resultado fixado sem subir pelos pais; as entidades com um `SocketHueso` nelas ou em um ancestral não são fixadas. |
| `static void avisarCambioJerarquia()` | Incrementa o contador global das mudanças que podem mudar um transform global sem escrever nenhum `Transform`: o pai, o transform de origem ou os componentes de uma entidade. |
| `static std::uint64_t empezarPasadaTransforms()` | Começa uma passada de transforms globais: anula os resultados fixados pela passada anterior e retorna o número da nova passada. |
| `void actualizarGlobalEnPasada(std::uint64_t pasada)` | Calcula o global da entidade com o global de seu pai fixado na mesma passada (ou consultado com `getGlobalTransform` se o pai não passou por ela) e o fixa com o número da passada. Anota se o global pode seguir um osso: a entidade tem um `SocketHueso`, seu pai segue um ou o pai não passou pela passada. |
| `static void terminarPasadaTransforms(std::uint64_t pasada)` | Anota o contador de revisões de `Transform` e o de mudanças de hierarquia e deixa a passada vigente. |
| `static bool pasadaTransformsVigente(std::uint64_t pasada)` | Retorna `true` se a passada é a última que terminou e desde então nenhuma revisão de `Transform` nem hierarquia mudou. |
| `Transform * calcularGlobal(Transform * local,Transform * parentGlobal)` | Compõe o `Transform` local com o global do pai (ou o transform de origem): sem pai retorna o local; com um `SocketHueso` ativo e um `AnimadorEsqueletico` no pai passa pela matriz do osso e recalcula sempre; com um pai identidade retorna o local; caso contrário, reutiliza `globalTransformCache` quando os `Transform` usados e suas revisões não mudaram, e se mudaram o recalcula e o decompõe. |

### `struct Entity::CacheTransformGlobal`

Entradas do último transform global calculado: indica se é válido, o `Transform` local e o global do pai (ou o transform de origem) usados e suas revisões nesse cálculo.

### `struct Entity::ConsultaPorTipo`

Entrada do índice por tipo de `getComponent`: o endereço do `std::type_info` do tipo pedido e o componente encontrado como `void *` (`nullptr` se não houver).

## [`Entity/EntitySerializacion.cpp`](../../FunshiEngineGL/src/Entity/EntitySerializacion.cpp)

### `struct Entity::deserializeTransformOrigin::AvisoAlSalir`

Guarda local de `Entity::deserializeTransformOrigin` que, ao sair da função por qualquer caminho, avisa da mudança de hierarquia.

| Função | Descrição |
|---|---|
| `~AvisoAlSalir()` | Chama `Entity::avisarCambioJerarquia`. |

### Funções livres e internas

| Função | Descrição |
|---|---|
| `void saltarInterfazNativaAnterior(std::ifstream * file)` | Pula no fluxo o bloco binário de um componente `UIComponent` (marca, versão, ativo, z, tamanho e dados) para manter alinhada a leitura do objeto; ativa `failbit` se a marca não coincidir ou se o tamanho ultrapassar 4 MiB. |
| `bool esTransformIdentidad(const Transform * t)` | Retorna `true` se o transform tiver translação nula, ângulo de rotação nulo e escala 1 nos três eixos (tolerância 1e-6). |
