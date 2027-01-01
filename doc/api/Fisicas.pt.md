# Referência da API — Fisicas

[Español](Fisicas.md) · [English](Fisicas.en.md) · **Português** · [Русский](Fisicas.ru.md) · [Deutsch](Fisicas.de.md) · [日本語](Fisicas.ja.md)

Subsistema de simulação física do motor sobre o Bullet. Expõe a fachada `PhysicsEngine`, que delega a um backend `IPhysicsBackend` (implementado por `BulletPhysicsAdapter`) o passo de simulação, os raios, a gravidade e os eventos de contato, e adiciona utilitários de formas de colisão (cascos convexos, terrenos por blocos) e a detecção de sobreposição para colliders sem `RigidBody`.

Cada arquivo de `FunshiEngineGL/src/` aparece com suas classes, structs, uniões e enums; abaixo de cada tipo, uma tabela com todas as suas funções membro. As funções que não pertencem a um tipo (livres, de um namespace ou internas do arquivo) são listadas no final de cada arquivo.

## [`Fisicas/BulletPhysicsAdapter.h`](../../FunshiEngineGL/src/Fisicas/BulletPhysicsAdapter.h)

### `struct FiltroCapasFisica`

Filtro da broadphase do Bullet (`btOverlapFilterCallback`) instalado por `BulletPhysicsAdapter`. Aceita apenas pares cujos grupos e máscaras de camada de colisão coincidem em ambos os sentidos e descarta os pares de dois corpos estáticos ou cinemáticos.

| Função | Descrição |
|---|---|
| `bool needBroadphaseCollision(btBroadphaseProxy * a,btBroadphaseProxy * b) const override` | Retorna `true` se o grupo de cada proxy consta na máscara do outro e se ambos não são objetos estáticos ou cinemáticos; caso contrário, `false`. |

### `class BulletPhysicsAdapter`

Implementação de `IPhysicsBackend` sobre um `btDiscreteDynamicsWorld` do Bullet. Mantém o registro de `RigidBody` e quais foram inseridos no mundo, aplica a configuração de física do projeto (frequência, subpassos, repouso, piso invisível, matriz de camadas), avança a simulação em passo fixo e traduz os manifolds de contato em `EventoContacto` de início, persistência e fim.

| Função | Descrição |
|---|---|
| `void sincronizarCuerpoEnMundo(RigidBody * body)` | Insere ou retira um corpo do mundo conforme ele tenha corpo do Bullet, collider e simulação ativa: ao entrar, atribui-lhe grupo e máscara de camada, repouso e gravidade vigente; se já estava, atualiza subformas compostas e seu AABB se ficou sujo; ao sair, remove-o, limpa seu estado de chão e esquece seus contatos. |
| `void sincronizarTodosEnMundo()` | Aplica `sincronizarCuerpoEnMundo` a cada corpo registrado. |
| `void olvidarContactosDe(Collider * quitado)` | Limpa os contatos do collider indicado, remove-o da lista de contatos dos demais colliders registrados e elimina os pares do passo anterior e os eventos pendentes que o incluem. |
| `void aplicarConfiguracion()` | Lê a configuração de física de `ConfigRendimiento`: se a assinatura de camadas mudou, reinsere os corpos com seu novo grupo e máscara, adiciona ou remove o piso invisível conforme `pisoInvisible` e, se `dormir` mudou, reaplica o repouso aos corpos do mundo. |
| `void aplicarReposo(RigidBody * body) const` | Força `DISABLE_DEACTIVATION` no corpo do Bullet se o repouso for desabilitado no projeto ou se o corpo não puder dormir; caso contrário, devolve a `ACTIVE_TAG` um corpo que tinha a desativação desabilitada. |
| `static int grupoCapa(int capa)` | Retorna o grupo de colisão do Bullet de uma camada do projeto: o bit `1 << (capa & 31)`. |
| `static int mascaraCapa(int capa)` | Retorna a máscara de colisão do Bullet de uma camada de acordo com a matriz de camadas da configuração de física do projeto. |
| `RigidBody * cuerpoRegistrado(const btCollisionObject * objeto) const` | Retorna o `RigidBody` salvo no `userPointer` do objeto do Bullet se ele estiver inserido no mundo e com simulação ativa; `nullptr` para o piso, um corpo inativo ou um não registrado. |
| `BulletPhysicsAdapter()` | Cria a configuração de colisão, o dispatcher, a broadphase DBVT, o solver de impulsos sequenciais e o mundo dinâmico com gravidade `kGravedadPorDefectoY`; instala o filtro de camadas e o callback de início de subpasso, cria o piso plano estático em y = -1 e aplica a configuração do projeto. |
| `void stepSimulation(float deltaTime) override` | Aplica a configuração, sincroniza os corpos e avança o mundo `deltaTime` segundos a passo fixo `1/hz` com um limite de subpassos, marcando se ele foi ultrapassado. Em seguida percorre os manifolds: atualiza o estado de chão e os contatos de cada collider e gera um `EventoContacto` por par (início ou persistência, com o ponto de maior impulso) e eventos de fim para os pares que deixaram de se tocar. |
| `void addRigidBody(RigidBody * body) override` | Registra o corpo (se tiver corpo do Bullet), insere-o no mundo se for o caso, força `DISABLE_SIMULATION` se sua simulação não estiver ativa e aplica a ele a gravidade vigente do mundo. |
| `void removeRigidBody(RigidBody * body) override` | Remove o corpo do registro e, se estava inserido, do mundo do Bullet, e esquece todos os contatos de seu collider. |
| `std::vector<EventoContacto> tomarEventosContacto() override` | Retorna os eventos de contato acumulados no último passo e esvazia a lista interna. |
| `void tomarEventosContacto(std::vector<EventoContacto> & salida) override` | Deixa em `salida` os eventos de contato acumulados no último passo trocando seu armazenamento com a lista interna, que fica vazia; nenhum dos dois vetores perde sua capacidade. |
| `void fijarGravedad(float x,float y,float z) override` | Define a gravidade do mundo do Bullet e a propaga a cada corpo registrado por meio de `aplicarGravedadMundo`. |
| `void gravedad(float & x,float & y,float & z) const override` | Escreve em `x`, `y`, `z` a gravidade atual do mundo; sem mundo, retorna (0, `kGravedadPorDefectoY`, 0). |
| `ResultadoRaycast raycast(float ox,float oy,float oz,float dx,float dy,float dz,float alcance,std::uint32_t mascaraCapas) override` | Aplica a configuração, sincroniza os corpos e lança um raio a partir da origem na direção fornecida até `alcance`, limitado às camadas de `mascaraCapas`. Retorna o impacto mais próximo com distância, ponto, normal e o collider atingido (o sub-collider exato se o corpo for composto); sem impacto, `impacto` fica em `false`. |
| `ResultadoRaycast raycastIgnorando(float ox,float oy,float oz,float dx,float dy,float dz,float alcance,std::uint32_t mascaraCapas,const void * ignorarObjeto) override` | Como `raycast`, mas coleta todos os impactos e retorna o mais próximo cujo collider (ou collider raiz) não pertença ao objeto `ignorarObjeto`. Se `ignorarObjeto` for `nullptr`, delega para `raycast`. |
| `EstadisticasMundoFisico estadisticas() const override` | Retorna a quantidade de corpos não estáticos ativos e adormecidos do mundo, os pares sobrepostos da broadphase e se o último passo excedeu o limite de subpassos. |
| `void fijarAvisoPasoFijo(std::function<void (float)> aviso) override` | Salva a função invocada ao começar cada subpasso fixo do Bullet com sua duração; uma função vazia desativa o aviso. |
| `static ParColliders ordenarPar(Collider * a,Collider * b)` | Retorna o par de colliders ordenado por endereço de memória, para que `(a, b)` e `(b, a)` identifiquem o mesmo contato. |
| `static void alEmpezarSubpaso(btDynamicsWorld * mundo,btScalar paso)` | Callback de pré-tick do Bullet: recupera o adaptador a partir das informações de usuário do mundo e invoca o aviso de passo fixo com a duração do subpasso, se houver um. |
| `~BulletPhysicsAdapter()` | Retira o chão invisível do mundo se estava inserido e libera o corpo e a forma do chão, o mundo dinâmico, o solver, a broadphase, o dispatcher e a configuração de colisão do Bullet. |

### `struct BulletPhysicsAdapter::PuntoPaso`

Ponto de contato de um passo de simulação: par ordenado de colliders, posição no mundo, normal a partir do primeiro collider do par, impulso aplicado e se algum dos corpos é sensor. O vetor que os contém é reutilizado entre quadros.

## [`Fisicas/BulletPhysicsAdapter.cpp`](../../FunshiEngineGL/src/Fisicas/BulletPhysicsAdapter.cpp)

### `struct BulletPhysicsAdapter::raycast::ClosestSubShapeCallback`

Callback local de `BulletPhysicsAdapter::raycast` derivado de `btCollisionWorld::ClosestRayResultCallback`. Além do impacto mais próximo, guarda em `subShapeIdx` o índice da subforma (ou do triângulo) atingida, para resolver o sub-collider de um corpo composto.

| Função | Descrição |
|---|---|
| `ClosestSubShapeCallback(const btVector3 & from,const btVector3 & to)` | Constrói o callback para o raio entre `from` e `to`, com `subShapeIdx` em -1. |
| `btScalar addSingleResult(btCollisionWorld::LocalRayResult & rayResult,bool normalInWorldSpace) override` | Registra o índice de subforma do resultado (`m_shapePart` ou, se for negativo, `m_triangleIndex`; -1 sem informação local) e delega à implementação base, cujo valor de retorno ele retorna. |

### `struct BulletPhysicsAdapter::raycastIgnorando::AllHitsSubShapeCallback`

Callback local de `BulletPhysicsAdapter::raycastIgnorando` derivado de `btCollisionWorld::AllHitsRayResultCallback`. Junto a cada impacto do raio, guarda em `subShapeIndices` o índice da subforma ou do triângulo atingido, na mesma ordem dos objetos de colisão.

| Função | Descrição |
|---|---|
| `AllHitsSubShapeCallback(const btVector3 & from,const btVector3 & to)` | Constrói o callback que acumula todos os impactos do raio entre `from` e `to`. |
| `btScalar addSingleResult(btCollisionWorld::LocalRayResult & rayResult,bool normalInWorldSpace) override` | Adiciona a `subShapeIndices` o índice de subforma ou triângulo do impacto (-1 sem informação local) e delega à implementação base, cujo valor ele retorna. |

## [`Fisicas/CascoConvexo.h`](../../FunshiEngineGL/src/Fisicas/CascoConvexo.h)

### Funções livres e internas

| Função | Descrição |
|---|---|
| `std::unique_ptr<btConvexHullShape> crearCascoConvexo(const std::vector<vec3> & vertices,bool simplificar)` | Cria um `btConvexHullShape` com os vértices informados e o otimiza para conservar apenas os pontos do casco; se degenerar, usa os vértices tal como estão e, com `simplificar` e mais de `kMaxPuntosCasco` pontos, substitui-o por um casco aproximado de `btShapeHull`. Retorna `nullptr` com menos de 4 vértices. |

## [`Fisicas/ContactoFisico.h`](../../FunshiEngineGL/src/Fisicas/ContactoFisico.h)

### `enum TipoContacto`

Fase de um contato entre dois colliders: `Inicio` (primeiro passo em que se tocam), `Persistencia` (continuam em contato) ou `Fin` (deixaram de se tocar).

### `struct EventoContacto`

Evento de contato entre dois colliders emitido pelo backend físico e por `DetectorColisionesSinCuerpo`: os dois colliders, a fase (`TipoContacto`), o ponto e a normal de contato, o impulso aplicado e se o contato é de sensor (sem resposta física).

## [`Fisicas/DetectorColisionesSinCuerpo.h`](../../FunshiEngineGL/src/Fisicas/DetectorColisionesSinCuerpo.h)

### `class DetectorColisionesSinCuerpo`

Detector geométrico de sobreposição para colliders sem `RigidBody`. Usa um `btCollisionWorld` próprio para avaliar os pares em que pelo menos um objeto não tem corpo, sem aplicar resposta física, e emite eventos de contato de início, persistência e fim marcados como sensor.

| Função | Descrição |
|---|---|
| `DetectorColisionesSinCuerpo()` | Cria a configuração de colisão, o dispatcher, a broadphase DBVT e o `btCollisionWorld` que usa para os testes de pares. |
| `~DetectorColisionesSinCuerpo()` | Destrutor padrão: libera o mundo de colisão e seus componentes do Bullet. |
| `DetectorColisionesSinCuerpo(const DetectorColisionesSinCuerpo &) = delete` | Construtor de cópia excluído: `DetectorColisionesSinCuerpo` não pode ser copiado. |
| `DetectorColisionesSinCuerpo & operator =(const DetectorColisionesSinCuerpo &) = delete` | Operador de atribuição por cópia excluído: `DetectorColisionesSinCuerpo` não pode ser copiado. |
| `std::vector<EventoContacto> detectar(ListaDE<GameObject * > * objetos)` | Percorre os objetos ativos com collider, filtra com uma varredura em X e a matriz de camadas os pares com pelo menos um collider sem `RigidBody` cujas AABBs se tocam e os testa com `contactPairTest`. Registra os contatos nos colliders e retorna os eventos de início, persistência e fim do quadro; com lista nula ou vazia limpa o histórico e retorna um vetor vazio. |
| `void limpiar()` | Descarta o histórico de pares em contato do quadro anterior. |
| `static ParColliders ordenarPar(Collider * a,Collider * b)` | Retorna o par de colliders ordenado por endereço de memória, para identificar um contato independentemente da ordem. |

## [`Fisicas/DetectorColisionesSinCuerpo.cpp`](../../FunshiEngineGL/src/Fisicas/DetectorColisionesSinCuerpo.cpp)

### `struct (anônimo)::EntradaCollider`

Dados de um collider ativo para uma passada de `DetectorColisionesSinCuerpo::detectar`: o collider, sua forma do Bullet, transformação global, AABB, se tem `RigidBody`, sua camada de colisão e a máscara das camadas com as quais colide.

### `struct (anônimo)::CallbackPar`

Callback de `contactPairTest` do Bullet que guarda se houve contato dentro da tolerância e o ponto e a normal do ponto de menor distância.

| Função | Descrição |
|---|---|
| `btScalar addSingleResult(btManifoldPoint & cp,const btCollisionObjectWrapper *,int,int,const btCollisionObjectWrapper *,int,int) override` | Se a distância do ponto for menor ou igual à tolerância de contato e à melhor registrada, marca o contato e guarda o ponto médio e a normal. Retorna 0. |

### Funções livres e internas

| Função | Descrição |
|---|---|
| `btTransform construirTransformBullet(const Transform & globalTransform)` | Converte um `Transform` global do motor (translação e rotação eixo-ângulo em graus) em um `btTransform`; usa o eixo Y se o eixo de rotação for nulo. |
| `bool aabbSeSolapan(const btVector3 & minA,const btVector3 & maxA,const btVector3 & minB,const btVector3 & maxB)` | Retorna `true` se as duas caixas alinhadas aos eixos se sobrepõem nos três eixos, com a tolerância de contato como margem. |

## [`Fisicas/FormaFisicaTerreno.h`](../../FunshiEngineGL/src/Fisicas/FormaFisicaTerreno.h)

### `class FormaFisicaTerreno`

Forma de colisão do Bullet para um terreno, dividida em blocos dentro de uma `btCompoundShape` no espaço local do terreno. Cada bloco sem buracos é um `btHeightfieldTerrainShape` com seu próprio buffer de alturas, cada bloco com buracos é uma malha `btBvhTriangleMeshShape` sem as células perfuradas e um bloco completamente vazado é omitido; mantém vivas as formas filhas e seus buffers e permite refazer apenas os blocos de uma região.

| Função | Descrição |
|---|---|
| `FormaFisicaTerreno()` | Construtor padrão: sem blocos, com passo 1 e blocos de 64 células. |
| `~FormaFisicaTerreno()` | Destrutor padrão: libera as formas dos blocos, suas malhas e seus buffers de alturas. |
| `FormaFisicaTerreno(const FormaFisicaTerreno &) = delete` | Construtor de cópia excluído: `FormaFisicaTerreno` não pode ser copiado. |
| `FormaFisicaTerreno & operator =(const FormaFisicaTerreno &) = delete` | Operador de atribuição por cópia excluído: `FormaFisicaTerreno` não pode ser copiado. |
| `std::unique_ptr<btCompoundShape> construir(const funshi::assets::DatosTerrenoAsset & datos,int tamanoChunk=0,int paso=1)` | Monta todos os blocos a partir dos dados do terreno com o tamanho de bloco (0 = o do asset ou 64) e o passo de amostragem indicados, e retorna a forma composta que os contém, cuja propriedade passa a quem chama. Se o heightmap não coincidir com a resolução, retorna uma forma composta vazia. |
| `static int pasoSimplificado(const funshi::assets::DatosTerrenoAsset & datos,float celdaMaxima=0.5f)` | Retorna a maior potência de 2 (até 16) que deixa as células de colisão em `celdaMaxima` ou menos e divide as células do terreno; 1 se as células já medirem isso ou mais. |
| `void reconstruirRegion(btCompoundShape & compuesta,const funshi::assets::DatosTerrenoAsset & datos,int x0,int z0,int x1,int z1)` | Refaz os blocos que tocam o retângulo de células [`x0`, `x1`] × [`z0`, `z1`] (mais uma célula de borda): remove suas formas da composta, monta-as novamente com a escala atual da composta e recalcula sua AABB. |
| `int bloquesPorLado() const` | Retorna a quantidade de blocos por lado da grade. |
| `int paso() const` | Retorna o passo de amostragem de alturas usado (1 = todos os vértices). |
| `int tamanoChunk() const` | Retorna o tamanho de cada bloco em células de colisão. |
| `int bloquesHeightfield() const` | Retorna quantos blocos são heightfield (com forma e sem malha de triângulos). |
| `int bloquesMalla() const` | Retorna quantos blocos são malhas de triângulos por terem buracos. |
| `int bloquesVacios() const` | Retorna quantos blocos não têm forma por serem completamente vazados. |
| `void armarBloque(Bloque & bloque,const funshi::assets::DatosTerrenoAsset & datos,int bx,int bz,float origen[3]) const` | Libera a forma anterior do bloco (`bx`, `bz`) e a reconstrói: heightfield centralizado se não tiver buracos, malha de triângulos sem as células vazadas se tiver alguns, ou nada se for completamente vazado. Escreve em `origen` a posição local do filho dentro da composta. |

### `struct FormaFisicaTerreno::Bloque`

Bloco da forma de terreno: o buffer de alturas do heightfield, a malha de triângulos se o bloco tiver buracos e a forma de colisão resultante (nula se for completamente vazado).

## [`Fisicas/FormaFisicaTerreno.cpp`](../../FunshiEngineGL/src/Fisicas/FormaFisicaTerreno.cpp)

### Funções livres e internas

| Função | Descrição |
|---|---|
| `bool esHuecoFino(const fa::DatosTerrenoAsset & datos,int cx,int cz)` | Retorna `true` se a célula fina (`cx`, `cz`) do terreno estiver marcada como buraco no `holemap` (valor menor que 128). |
| `bool esHueco(const fa::DatosTerrenoAsset & datos,int paso,int cx,int cz)` | Retorna `true` se a célula de colisão (`cx`, `cz`), que abrange `paso` × `paso` células finas, for buraco porque a maioria de suas células finas o é; `false` se o terreno não tiver `holemap`. |
| `int pasoValido(int celdas,int paso)` | Retorna a maior potência de 2, até o mínimo entre `paso` e 16, que divide exatamente `celdas`. |

## [`Fisicas/IPhysicsBackend.h`](../../FunshiEngineGL/src/Fisicas/IPhysicsBackend.h)

### `struct ResultadoRaycast`

Resultado de um raycast do mundo físico: se houve impacto, a distância, o ponto e a normal do impacto e o `Collider` atingido.

### `struct EstadisticasMundoFisico`

Contadores de diagnóstico do mundo físico: corpos ativos e adormecidos, pares da broadphase e se o último passo precisou de mais subpassos que o limite.

### `class IPhysicsBackend`

Interface do backend de simulação física usado por `PhysicsEngine`: passo de simulação, inclusão e remoção de `RigidBody`, eventos de contato, gravidade global, raycasts, estatísticas e aviso de subpasso fixo. `BulletPhysicsAdapter` a implementa sobre o Bullet.

| Função | Descrição |
|---|---|
| `virtual ~IPhysicsBackend() = default` | Destrutor virtual padrão. |
| `virtual void stepSimulation(float deltaTime) = 0` | Avança a simulação `deltaTime` segundos. Virtual pura. |
| `virtual void addRigidBody(RigidBody * body) = 0` | Registra um `RigidBody` no mundo físico. Virtual pura. |
| `virtual void removeRigidBody(RigidBody * body) = 0` | Remove um `RigidBody` do mundo físico. Virtual pura. |
| `virtual std::vector<EventoContacto> tomarEventosContacto() = 0` | Retorna e consome os eventos de contato gerados pelo último passo. Virtual pura. |
| `virtual void tomarEventosContacto(std::vector<EventoContacto> & salida)` | Substitui o conteúdo de `salida` pelos eventos de contato do último passo e os consome, para que quem chama a cada quadro conserve a capacidade do vetor. A implementação padrão copia o resultado de `tomarEventosContacto()`. |
| `virtual void fijarGravedad(float x,float y,float z) = 0` | Define a gravidade global do mundo. Virtual pura. |
| `virtual void gravedad(float & x,float & y,float & z) const = 0` | Escreve a gravidade global atual nos três parâmetros de saída. Virtual pura. |
| `virtual ResultadoRaycast raycast(float ox,float oy,float oz,float dx,float dy,float dz,float alcance,std::uint32_t mascaraCapas) = 0` | Lança um raio a partir da origem na direção fornecida até `alcance`, contra as camadas de `mascaraCapas` (bit 0 = camada 0), e retorna o impacto. Virtual pura. |
| `virtual ResultadoRaycast raycastIgnorando(float ox,float oy,float oz,float dx,float dy,float dz,float alcance,std::uint32_t mascaraCapas,const void * ignorarObjeto)` | Raycast que exclui o objeto `ignorarObjeto`. A implementação padrão ignora esse parâmetro e delega para `raycast`. |
| `virtual EstadisticasMundoFisico estadisticas() const` | Retorna as estatísticas do mundo; a implementação padrão retorna todos os contadores zerados. |
| `virtual void fijarAvisoPasoFijo(std::function<void (float)> aviso) = 0` | Define a função que o backend invoca ao começar cada subpasso fixo com sua duração; vazia não avisa. Virtual pura. |

## [`Fisicas/PhysicsEngine.h`](../../FunshiEngineGL/src/Fisicas/PhysicsEngine.h)

### `class PhysicsEngine`

Fachada do mundo físico usada pelo restante do motor sem expor o Bullet. Possui um `IPhysicsBackend` injetado pelo construtor (por padrão, `BulletPhysicsAdapter`) e delega a ele todas as operações; sem backend, responde com valores neutros.

| Função | Descrição |
|---|---|
| `PhysicsEngine()` | Cria a fachada com um `BulletPhysicsAdapter` como backend. |
| `explicit PhysicsEngine(std::unique_ptr<IPhysicsBackend> backend)` | Cria a fachada com o backend recebido, do qual assume a propriedade; pode ser `nullptr` para operar sem mundo físico. |
| `~PhysicsEngine()` | Destrutor padrão: destrói o backend. |
| `PhysicsEngine(const PhysicsEngine &) = delete` | Construtor de cópia excluído: `PhysicsEngine` não pode ser copiado. |
| `PhysicsEngine & operator =(const PhysicsEngine &) = delete` | Operador de atribuição por cópia excluído: `PhysicsEngine` não pode ser copiado. |
| `void stepSimulation(float deltaTime)` | Avança a simulação do backend `deltaTime` segundos; sem backend não faz nada. |
| `EstadisticasMundoFisico estadisticas() const` | Retorna as estatísticas do backend, ou contadores zerados se não houver backend. |
| `void addRigidBody(RigidBody * body)` | Registra o corpo no backend, se existir. |
| `void removeRigidBody(RigidBody * body)` | Remove o corpo do backend, se existir. |
| `std::vector<EventoContacto> tomarEventosContacto()` | Retorna e consome os eventos de contato do backend; sem backend, retorna um vetor vazio. |
| `void tomarEventosContacto(std::vector<EventoContacto> & salida)` | Substitui o conteúdo de `salida` pelos eventos de contato do backend e os consome; sem backend deixa `salida` vazia. |
| `void fijarGravedad(float x,float y,float z)` | Define a gravidade global no backend, se existir. |
| `void gravedad(float & x,float & y,float & z) const` | Escreve a gravidade do backend nos parâmetros de saída; sem backend, retorna (0, `kGravedadPorDefectoY`, 0). |
| `ResultadoRaycast raycast(float ox,float oy,float oz,float dx,float dy,float dz,float alcance,std::uint32_t mascaraCapas=0xFFFFFFFFu)` | Delega o raycast para o backend contra as camadas de `mascaraCapas` (todas por padrão); sem backend, retorna um resultado sem impacto. |
| `ResultadoRaycast raycastIgnorando(float ox,float oy,float oz,float dx,float dy,float dz,float alcance,std::uint32_t mascaraCapas,const void * ignorarObjeto)` | Delega para o backend um raycast que exclui o objeto `ignorarObjeto`; sem backend, retorna um resultado sem impacto. |
| `void fijarAvisoPasoFijo(std::function<void (float)> aviso)` | Passa ao backend a função invocada ao começar cada subpasso fixo, se houver backend. |
