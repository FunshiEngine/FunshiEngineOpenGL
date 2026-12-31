# Referência da API — Red

[Español](Red.md) · [English](Red.en.md) · **Português** · [Русский](Red.ru.md) · [Deutsch](Red.de.md) · [日本語](Red.ja.md)

Subsistema multijogador do motor sobre UDP. Define o formato binário dos pacotes e a sessão `SesionRed` (servidor autoritativo ou cliente com handshake por desafio, canais confiável e não confiável, ACK, retransmissão, ping e timeout), e sobre ela a API de rede para scripts `RedScripts`, com mensagens tipadas, canais em ordem, mensagens fragmentadas, avisos a ouvintes e troca de cena sincronizada.

Cada arquivo de `FunshiEngineGL/src/` aparece com suas classes, structs, uniões e enums; abaixo de cada tipo, uma tabela com todas as suas funções membro. As funções que não pertencem a um tipo (livres, de um namespace ou internas do arquivo) são listadas no final de cada arquivo.

## [`Red/ProtocoloRed.h`](../../FunshiEngineGL/src/Red/ProtocoloRed.h)

### `enum FunshiRed::TipoPaquete`

Tipo de pacote do protocolo UDP: handshake (`HandshakeReq`, `Desafio`, `Respuesta`, `HandshakeAck`, `Rechazo`), dados (`DatosUnreliable`, `DatosReliable`), confirmação (`Ack`), heartbeat (`Ping`, `Pong`) e `Desconexion`.

### `enum FunshiRed::MotivoRed`

Motivo pelo qual uma conexão foi fechada ou não pôde ser aberta, como fechamento do outro lado ou local, falta de resposta, servidor cheio, versão ou jogo diferente, senha incorreta, envio confiável perdido, rejeição ou expulsão pelo servidor, nome não resolvido ou entrada não concluída. Viaja no campo `ack` de um pacote `Rechazo` ou `Desconexion` e fica disponível para os scripts.

### `struct FunshiRed::CabeceraPaquete`

Cabeçalho de 14 bytes de cada pacote: número mágico `FNSH`, tipo, byte de canal (bit 0 confiável, bit 1 mensagem da API de scripts), número de sequência, campo `ack`, id do peer e tamanho da carga útil.

### Funções livres e internas

| Função | Descrição |
|---|---|
| `int codificarPaquete(const CabeceraPaquete & cab,const void * payload,std::uint8_t * outBuf,int maxOut)` | Serializa em little-endian o cabeçalho e copia a carga útil em `outBuf`. Retorna os bytes escritos, ou 0 se o buffer for nulo, a carga exceder o máximo ou não couber em `maxOut`. |
| `bool decodificarPaquete(const std::uint8_t * buf,int tam,CabeceraPaquete & outCab,const std::uint8_t * & outPayload)` | Lê o cabeçalho de `buf`, valida o número mágico e se o tamanho declarado da carga cabe no máximo e em `tam`, e aponta `outPayload` para a carga (ou `nullptr` se estiver vazia). Retorna `false` se o pacote não for válido. |
| `inline void escribirU16(std::uint8_t * p,std::uint16_t v)` | Escreve um inteiro de 16 bits em little-endian em `p`. |
| `inline void escribirU32(std::uint8_t * p,std::uint32_t v)` | Escreve um inteiro de 32 bits em little-endian em `p`. |
| `inline void escribirU64(std::uint8_t * p,std::uint64_t v)` | Escreve um inteiro de 64 bits em little-endian em `p`. |
| `inline std::uint16_t leerU16(const std::uint8_t * p)` | Lê e retorna um inteiro de 16 bits little-endian a partir de `p`. |
| `inline std::uint32_t leerU32(const std::uint8_t * p)` | Lê e retorna um inteiro de 32 bits little-endian a partir de `p`. |
| `inline std::uint64_t leerU64(const std::uint8_t * p)` | Lê e retorna um inteiro de 64 bits little-endian a partir de `p`. |
| `std::uint64_t sipHash24(const std::uint8_t clave[16],const void * datos,std::size_t tam)` | Calcula o resumo SipHash-2-4 de 64 bits de `tam` bytes de `datos` com a chave de 16 bytes. É usado para os desafios do handshake e a prova de senha; não criptografa. |
| `inline bool seqEsMasReciente(std::uint16_t a,std::uint16_t b)` | Retorna `true` se a sequência `a` for posterior a `b` considerando o estouro circular de 16 bits. |

## [`Red/ProtocoloRed.cpp`](../../FunshiEngineGL/src/Red/ProtocoloRed.cpp)

### Funções livres e internas

| Função | Descrição |
|---|---|
| `inline std::uint64_t rotl(std::uint64_t x,int b)` | Retorna `x` rotacionado `b` bits para a esquerda. |
| `inline void ronda(std::uint64_t & v0,std::uint64_t & v1,std::uint64_t & v2,std::uint64_t & v3)` | Aplica uma rodada SipRound do SipHash sobre os quatro estados `v0` a `v3`, modificando-os no próprio lugar. |

## [`Red/RedScripts.h`](../../FunshiEngineGL/src/Red/RedScripts.h)

### `enum FunshiRed::CanalRed`

Canal de uma mensagem tipada: `NoConfiable` (pode se perder e apenas a mais recente de cada jogador é entregue), `Confiable` (sempre chega, em qualquer ordem) ou `EnOrden` (sempre chega e na ordem de envio).

### `enum FunshiRed::AvisoRed`

Aviso que os ouvintes de `RedScripts` recebem: entrada e saída de jogadores no servidor (`ConectarJugador`, `DesconectarJugador`, `PedirEntrada`), conexão, falha ou perda no cliente (`Conectarse`, `FallarConexion`, `PerderConexion`), chegada de uma mensagem (`Recibir`) e cena carregada em todos (`EscenaListaEnTodos`).

### `enum FunshiRed::EstadoRed`

Estado da API de rede de scripts: `Desconectado`, `Servidor`, `Conectando` (resolvendo o nome, fazendo o handshake ou aguardando a aprovação) ou `Conectado`.

### `struct FunshiRed::DatosAvisoRed`

Dados que um ouvinte de rede recebe: o aviso, o jogador, o motivo, o tipo, os bytes e o canal de uma mensagem, o texto enviado ao solicitar entrada ou o nome da cena, e `aceptar`, que o ouvinte de `PedirEntrada` define como `false` para rejeitar. Os ponteiros são válidos apenas durante a chamada.

### `struct FunshiRed::OpcionesServidorRed`

Opções ao iniciar um servidor: senha da partida (vazia = sem senha), identificador do jogo, IP de escuta e se o servidor tem jogador local (id 0).

### `struct FunshiRed::OpcionesConexionRed`

Opções ao conectar-se como cliente: senha da partida, texto de entrada para o servidor (por exemplo, o nome do jogador) e identificador do jogo.

### `class FunshiRed::RedScripts`

API de rede para scripts construída sobre uma `SesionRed`. Acrescenta uma entrada em duas etapas com verificação de senha e aprovação manual, mensagens com tipo em três canais, mensagens confiáveis de até 64 KB divididas em partes, avisos que invocam os ouvintes registrados por cada script na thread principal, resolução de nomes em segundo plano e troca de cena sincronizada entre servidor e clientes.

| Função | Descrição |
|---|---|
| `explicit RedScripts(SesionRed & sesion)` | Cria a API sobre a sessão indicada, no estado `Desconectado`. |
| `~RedScripts()` | Fecha a conexão e remove todos os ouvintes, chamando suas funções de liberação. |
| `RedScripts(const RedScripts &) = delete` | Construtor de cópia excluído: `RedScripts` não pode ser copiado. |
| `RedScripts & operator =(const RedScripts &) = delete` | Operador de atribuição por cópia excluído: `RedScripts` não pode ser copiado. |
| `bool iniciarServidor(int puerto,int maxJugadores,const OpcionesServidorRed & opciones={})` | Fecha qualquer conexão, define o id de jogo e inicia a sessão como servidor em `puerto` (0 = escolhido pelo sistema) com o máximo de jogadores e as opções fornecidas. Retorna `false` se a porta for inválida ou não pôde ser aberta. |
| `bool conectar(const std::string & direccion,int puerto,const OpcionesConexionRed & opciones={})` | Fecha qualquer conexão e começa a se conectar como cliente: com um IP inicia o handshake imediatamente; com um nome lança uma thread desanexada que o resolve e retorna `true`, e se ele não existir chega o aviso `FallarConexion`. Retorna `false` com endereço vazio ou porta inválida. |
| `void desconectar()` | Encerra a sessão sem emitir avisos, reinicia o estado e descarta os avisos e mensagens retidos; os ouvintes continuam registrados. |
| `bool expulsar(int jugador)` | No servidor, expulsa o jogador com motivo `Expulsado`. Retorna `false` se não for servidor ou o jogador não existir. |
| `EstadoRed estado() const` | Retorna o estado atual da API de rede. |
| `bool esServidor() const` | Retorna `true` se atuar como servidor. |
| `bool estaConectado() const` | Retorna `true` se for um cliente conectado e aprovado. |
| `int miId() const` | Retorna 0 no servidor, o id atribuído em um cliente conectado e -1 nos demais casos. |
| `std::vector<int> jugadores() const` | Retorna os ids dos jogadores da partida: no servidor, o 0 se houver jogador local e os clientes aprovados; no cliente, o servidor (0) e o id próprio. |
| `int cantidadConectados() const` | Retorna quantos outros equipamentos aprovados estão conectados: os clientes aprovados no servidor, 1 em um cliente conectado e 0 se não houver conexão. |
| `float ping(int jugador) const` | Retorna o tempo de ida e volta em milissegundos com o jogador, ou -1 se ele não estiver aprovado ou se não for o caso (no cliente, só vale o jogador 0). |
| `float perdida(int jugador) const` | Retorna a fração recente de pacotes perdidos com o jogador (0 a 1), ou -1 se ele não estiver aprovado ou se não for o caso. |
| `MotivoRed ultimoMotivo() const` | Retorna o motivo do último fechamento ou falha de conexão. |
| `bool enviar(int destino,const std::string & tipo,const void * datos,int tam,CanalRed canal)` | Envia uma mensagem com tipo pelo canal indicado a um jogador aprovado, a todos (-1, a partir do servidor) ou ao servidor (a partir do cliente). Retorna `false` se o tipo ou o tamanho forem inválidos, o destino não corresponder ou algum envio não puder ser enfileirado. |
| `int recibir(int * jugador,std::string * tipo,CanalRed * canal,void * buffer,int maxTam)` | Extrai a próxima mensagem tipada que nenhum ouvinte tomou, escrevendo jogador, tipo e canal. Retorna seu tamanho, 0 se não houver (ou se a mensagem for vazia) ou um valor negativo com o tamanho necessário se o buffer não for suficiente, deixando a mensagem na fila. |
| `bool enviarCrudo(int destino,const void * datos,int tam,bool confiable)` | Envia bytes sem tipo, fora da camada de mensagens tipadas, apenas entre máquinas já aprovadas: do cliente ao servidor, do servidor a um jogador ou a todos. Retorna `false` se não houver destino válido ou algum envio falhar. |
| `int recibirCrudo(int * jugador,void * buffer,int maxTam)` | Extrai a próxima mensagem sem tipo e escreve o jogador de origem. Retorna seu tamanho, 0 se não houver ou um valor negativo com o tamanho necessário se o buffer não for suficiente. |
| `int suscribir(Dueno dueno,AvisoRed aviso,const std::string & tipo,Oyente oyente,Funcion liberar={})` | Registra um ouvinte do dono para o aviso dado (para `Recibir`, filtrado por `tipo`, vazio = qualquer um) e retorna seu id (> 0). Retorna 0 e chama `liberar` se o ouvinte estiver vazio ou se o tipo ultrapassar o comprimento máximo. |
| `bool desuscribir(int id)` | Remove o ouvinte com esse id e chama seu `liberar` (ao terminar a chamada em curso, se ele estiver em execução). Retorna `false` se não existir. |
| `void quitarDe(Dueno dueno)` | Remove todos os ouvintes do dono, ou todos se for `nullptr`. |
| `std::size_t oyentes(Dueno dueno=nullptr) const` | Retorna a quantidade de ouvintes do dono, ou o total se for `nullptr`. |
| `void actualizar(float dt)` | Chamada uma vez por quadro: entrega os avisos retidos, conclui uma resolução de nome em andamento, avança a sessão, processa seus eventos e mensagens invocando os ouvintes e expulsa os clientes (ou faz falhar a própria conexão) que não concluíram a entrada em `kTiempoEntrada` segundos. |
| `void retenerAvisos(bool retener)` | Ativa ou desativa a retenção de avisos: enquanto ativa (por exemplo, com o jogo pausado) os avisos são enfileirados, exceto `PedirEntrada`, e são entregues em ordem ao desativá-la. |
| `std::size_t avisosRetenidos() const` | Retorna quantos avisos permanecem retidos aguardando entrega. |
| `void fijarPedirEscena(PedirEscena pedir)` | Define a função com a qual a API solicita ao jogo carregar uma cena por nome; deve retornar `false` se a cena não existir ou já houver uma mudança solicitada. |
| `bool cambiarEscenaParaTodos(const std::string & nombre)` | No servidor, solicita o carregamento da cena localmente e envia a cada cliente aprovado a solicitação de troca para ela; quando todos terminam, `EscenaListaEnTodos` é emitido. Retorna `false` se não for servidor, se o nome for inválido, se houver outra troca em andamento ou se não foi possível solicitar a cena. |
| `bool cambiandoEscenaParaTodos() const` | Retorna `true` enquanto o servidor aguarda que todos terminem de carregar a cena solicitada. |
| `const std::string & escenaDeLaPartida() const` | Retorna a última cena que o servidor solicitou para todos, ou uma string vazia se não solicitou nenhuma. |
| `void empezarCargaEscena()` | Marca o início do carregamento de uma cena: a partir desse momento as mensagens e avisos que chegam são retidos para a nova cena. |
| `void terminarCargaEscena()` | Marca o fim da carga da cena: em um cliente, avisa o servidor de que carregou a cena que ele solicitou, entrega o que foi retido durante a carga e, no servidor em sincronização, marca-se como pronto e verifica se todos já carregaram. |
| `bool cargandoEscena() const` | Retorna `true` enquanto houver um carregamento de cena em andamento. |
| `std::size_t retenidosPorEscena() const` | Retorna quantas mensagens e avisos aguardam o término da carga da cena. |
| `SesionRed & sesion()` | Retorna a `SesionRed` subjacente. |
| `static RedScripts & global()` | Retorna a instância global de `RedScripts`, construída sobre `sesionRedGlobal()`. |
| `void reiniciarEstado()` | Volta para `Desconectado` e limpa a resolução de nome, as equipes, as filas de mensagens e o estado de sincronização de cenas. |
| `void procesarEventosSesion()` | Consome os eventos da sessão: no servidor, cria o equipamento de um jogador novo e lhe envia as boas-vindas, remove o que saiu e avisa `DesconectarJugador` se ele estava aprovado; no cliente, prepara o equipamento do servidor ao conectar e avisa `FallarConexion` ou `PerderConexion` diante de uma queda. |
| `void procesarMensajes()` | Toma as mensagens da sessão e as direciona para a camada de scripts ou para a fila de mensagens sem tipo; enquanto o cliente aguarda a aprovação, só processa as mensagens em ordem e retém o resto. |
| `void procesarCapa(Equipo & equipo,int jugador,MensajeRecibido & msg)` | Processa uma mensagem da camada de scripts: se ela levar sequência (e for confiável), passa-a pela ordem de chegada; caso contrário, desempacota-a diretamente. |
| `void procesarEnOrden(Equipo & equipo,int jugador,MensajeRecibido msg)` | Se a sequência for a esperada, desempacota a mensagem e as que aguardavam atrás dela em ordem; se for posterior, guarda-a fora de ordem (até um limite) e, se for anterior, descarta-a. |
| `void procesarDesempaquetado(Equipo & equipo,int jugador,const std::uint8_t * p,int tam,std::uint8_t marca)` | Interpreta o corpo de uma mensagem de acordo com sua marca: passa-o para `procesarControl` se for de controle, acumula pedaços e entrega a mensagem montada ao receber o último, ou entrega uma mensagem tipada simples. Descarta os dados de clientes não aprovados e os pedaços inconsistentes. |
| `void procesarControl(Equipo & equipo,int jugador,const std::uint8_t * p,int tam)` | Processa uma mensagem de controle: no servidor, valida a entrada do cliente com a prova de senha (expulsando com `ClaveIncorrecta` se não coincidir) ou registra que ele carregou a cena; no cliente, responde às boas-vindas com a prova e seu texto, entra ao ser aceito e atende as solicitações de cena. |
| `void entregar(int jugador,std::string tipo,CanalRed canal,const std::uint8_t * datos,int tam)` | Entrega uma mensagem tipada: retém-na se houver uma cena carregando, avisa `Recibir` se algum ouvinte aceitar esse tipo ou a enfileira para `recibir`, descartando a mais antiga se a fila estiver cheia. |
| `void entregarCrudo(MensajeRecibido msg)` | Enfileira uma mensagem sem tipo para `recibirCrudo`, descartando a mais antiga se a fila estiver cheia. |
| `void avisar(DatosAvisoRed & datos)` | Emite um aviso: retém-no se houver um carregamento de cena ou se os avisos estiverem retidos (exceto `PedirEntrada`) e, caso contrário, invoca os ouvintes. |
| `void llamarOyentes(DatosAvisoRed & datos)` | Invoca, com o dono definido na thread, cada ouvinte ativo inscrito no aviso (e no tipo para `Recibir`), capturando e registrando suas exceções; libera os ouvintes que foram removidos durante sua própria chamada. |
| `void entregarRetenidos()` | Se a retenção de avisos estiver desativada, entrega em ordem os avisos retidos. |
| `void retenerPorEscena(bool mensaje,const DatosAvisoRed & datos)` | Armazena uma cópia da mensagem ou aviso, com seus bytes, para entregá-la ao terminar a carga da cena; descarta o mais antigo ao ultrapassar o limite. |
| `void entregarRetenidosEscena()` | Enquanto não houver carregamento de cena, reentrega em ordem o que foi retido durante ele como mensagem ou como aviso. |
| `bool mandarEscena(int jugador,const std::string & nombre)` | Envia ao jogador a mensagem de controle que solicita trocar para a cena indicada. Retorna se foi possível enfileirá-la. |
| `void recibirPedidoEscena(const std::string & nombre)` | No cliente, começa a reter o que chega e solicita ao jogo que carregue a cena que o servidor solicitou; se não for possível, encerra o carregamento e continua na atual. |
| `void marcarListo(int jugador)` | Remove o jogador dos que ainda precisam carregar a cena e verifica se todos já carregaram. |
| `void comprobarEscenaLista()` | Se o servidor estiver sincronizando, já tiver carregado localmente e não faltar nenhum jogador, conclui a sincronização e emite `EscenaListaEnTodos` com o nome da cena. |
| `void soltar(const std::shared_ptr<Suscripcion> & s)` | Desativa a inscrição e a remove do registro; se não estiver em uso, chama seu `liberar` e solta suas funções, e se estiver, isso ocorre ao terminar a chamada em andamento. |
| `bool enviarCapa(int jugador,Equipo & equipo,std::uint8_t marcaBase,const std::vector<std::uint8_t> & cuerpo,bool confiable)` | Monta o pacote da camada de scripts com a marca, a sequência da máquina, se for o caso, e o corpo, e o envia pela sessão. Retorna `false` se não foi possível enfileirá-lo; só avança a sequência se ele foi enviado. |
| `bool enviarControl(int jugador,std::uint8_t codigo,const std::vector<std::uint8_t> & datos)` | Envia ao jogador uma mensagem de controle confiável e em ordem com o código e os dados informados. Retorna `false` se a máquina não existir ou não foi possível enfileirá-la. |
| `bool enviarA(int jugador,Equipo & equipo,const std::string & tipo,const void * datos,int tam,CanalRed canal)` | Envia uma mensagem tipada a uma máquina: em um único pacote se couber, ou dividida em pedaços confiáveis em ordem se houver lugar para todos na fila de confiáveis. Retorna `false` se não couber por um canal não confiável ou faltar espaço. |
| `void empezarConexion(const DireccionUdp & direccion)` | Inicia a conexão da sessão ao endereço resolvido; se falhar, salva o motivo e volta para `Desconectado`. |
| `void fallar(MotivoRed motivo)` | Encerra a sessão, reinicia o estado, salva o motivo e emite o aviso `FallarConexion`. |
| `void aprobar(int jugador,Equipo & equipo,const std::string & texto)` | Emite `PedirEntrada` com o texto do cliente; se o ouvinte o rejeitar, expulsa-o com `RechazadoPorServidor`; caso contrário, marca-o como aprovado, confirma sua entrada, avisa `ConectarJugador` e, se houver cena de partida, solicita que ele a carregue. |
| `void entrarCliente()` | Passa o cliente para `Conectado`, emite `Conectarse` e processa as mensagens que tinha retido antes da aprovação. |
| `std::uint64_t pruebaClave(const std::string & clave,std::uint64_t numero) const` | Retorna a prova de senha: deriva uma chave de 16 bytes da senha com SipHash e assina com ela o número das boas-vindas, de modo que a senha não trafega pela rede. |

### `struct FunshiRed::RedScripts::MensajeTipado`

Mensagem tipada aguardando que um script a leia com `recibir`: jogador de origem, tipo, canal e bytes.

### `struct FunshiRed::RedScripts::Armado`

Estado da montagem de uma mensagem dividida em partes: se ela se encontra ativa, o tipo, o canal, o tamanho total esperado e os bytes recebidos até o momento.

### `struct FunshiRed::RedScripts::Equipo`

Estado por equipamento remoto: se foi aprovado, o número da mensagem de boas-vindas, o tempo de espera da entrada, as sequências de envio e recepção em ordem, as mensagens que chegaram fora de ordem, a montagem das partes e, no cliente, as mensagens recebidas antes da aprovação.

### `struct FunshiRed::RedScripts::Suscripcion`

Registro de um ouvinte: id, dono, aviso e tipo filtrados, a função ouvinte, a função de liberação, se continua ativa e quantas chamadas em andamento a usam.

### `struct FunshiRed::RedScripts::AvisoRetenido`

Aviso retido enquanto os avisos ficam em pausa, com uma cópia própria dos bytes da mensagem.

### `struct FunshiRed::RedScripts::RetenidoEscena`

Mensagem ou aviso retido durante um carregamento de cena, com uma cópia de seus bytes; `mensaje` indica se é reentregue como mensagem ou como aviso.

## [`Red/RedScripts.cpp`](../../FunshiEngineGL/src/Red/RedScripts.cpp)

### `struct FunshiRed::RedScripts::Resolucion`

Estado compartilhado da resolução de um nome de host em uma thread separada: mutex, se terminou, se teve sucesso e o endereço encontrado.

### Funções livres e internas

| Função | Descrição |
|---|---|
| `bool usaOrden(std::uint8_t marca)` | Retorna `true` se a marca de uma mensagem da camada de scripts indicar canal em ordem, mensagem de controle ou fragmento, ou seja, se levar número de sequência. |
| `std::uint64_t numeroAlAzar()` | Retorna um número aleatório de 64 bits diferente de zero de um gerador `mt19937_64` semeado uma vez com `std::random_device`. |
| `void agregar(std::vector<std::uint8_t> & v,const void * p,std::size_t n)` | Acrescenta ao final do vetor `n` bytes a partir de `p`. |

## [`Red/SesionRed.h`](../../FunshiEngineGL/src/Red/SesionRed.h)

### `enum FunshiRed::EstadoSesion`

Estado de uma `SesionRed`: `Desconectado`, `Host` (servidor), `Conectando` (cliente no handshake) ou `Conectado`.

### `struct FunshiRed::MensajeRecibido`

Mensagem recebida pela sessão: id do peer de origem, se chegou pelo canal confiável, se pertence à camada de scripts (`capa`) e seus bytes.

### `enum FunshiRed::TipoEventoRed`

Evento da sessão: no servidor, `JugadorConectado` e `JugadorDesconectado`; no cliente, `Conectado`, `ConexionFallida` e `ConexionPerdida`.

### `struct FunshiRed::EventoRed`

Evento da sessão com seu tipo, o peer afetado (0 = o servidor visto a partir de um cliente) e o motivo.

### `class FunshiRed::SesionRed`

Sessão multijogador UDP como servidor autoritativo (até 16 clientes) ou como cliente. Implementa o handshake com desafio, o canal não confiável sequenciado e o confiável com ACK, retransmissão e detecção de duplicatas, heartbeats com medição de ping e perda, tempos limite, expulsão e filas de mensagens e eventos. Não é thread-safe: é usada a partir da thread principal.

| Função | Descrição |
|---|---|
| `SesionRed() = default` | Construtor padrão: sessão desconectada e sem socket aberto. |
| `~SesionRed()` | Chama `cerrar`, avisando a desconexão aos peers e fechando o socket. |
| `SesionRed(const SesionRed &) = delete` | Construtor de cópia excluído: `SesionRed` não pode ser copiado. |
| `SesionRed & operator =(const SesionRed &) = delete` | Operador de atribuição por cópia excluído: `SesionRed` não pode ser copiado. |
| `bool iniciarHost(std::uint16_t puerto,int maxClientes=10,const std::string & ipEscucha=std::string ())` | Fecha a sessão anterior, abre o socket como servidor em `puerto` sobre `ipEscucha` (vazio = todas as interfaces), gera o segredo dos desafios e passa para `Host` com até `maxClientes` clientes (entre 1 e 16). Retorna `false` se o IP for inválido ou se o socket não pôde ser aberto. |
| `bool conectarCliente(const std::string & ip,std::uint16_t puerto)` | Resolve `ip` (que pode ser um nome e bloquear durante a consulta) e se conecta como cliente. Retorna `false` com motivo `NombreNoResuelto` se não for possível resolvê-lo. |
| `bool conectarCliente(const DireccionUdp & direccion)` | Fecha a sessão anterior, abre um socket cliente, registra o servidor como peer 0, passa para `Conectando` e envia o primeiro handshake. Retorna `false` se o endereço for inválido ou o socket não puder ser aberto. |
| `void cerrar()` | Se o socket estiver aberto, envia `Desconexion` com seu token a cada cliente (como servidor) ou ao servidor (como cliente conectado) e marca o motivo `CerradaLocal`; em seguida reinicia a sessão. |
| `bool expulsar(int peerId,MotivoRed motivo)` | No servidor, envia duas vezes ao cliente um `Desconexion` com o motivo e o solta. Retorna `false` se não for servidor ou o peer não estiver ativo. |
| `void actualizar(float dt)` | Avança o relógio (com `dt` limitado a 0,25 s) e processa os pacotes de entrada; no cliente em handshake, reenvia o handshake e falha por tempo limite e, com conexão, envia pings, retransmite os confiáveis não confirmados e descarta ou fecha por `SinRespuesta` ou `EnvioPerdido`. |
| `bool enviar(int peerDestino,const void * datos,int tam,bool confiable,bool capa=false)` | Envia dados a um cliente (`peerDestino` > 0), a todos (-1 a partir do servidor) ou ao servidor (a partir do cliente), pelo canal confiável ou não, e com `capa` marca a mensagem como da API de scripts. Retorna `false` se não houver conexão, o tamanho for inválido ou algum destino falhar. |
| `int recibir(int * outPeerId,void * buffer,int maxTam)` | Processa os pacotes de entrada e copia a próxima mensagem em `buffer`. Retorna seu tamanho, 0 se não houver mensagens ou o tamanho necessário em negativo se o buffer não for suficiente ou for nulo, deixando a mensagem na fila. |
| `bool tomarMensaje(MensajeRecibido & out)` | Processa os pacotes de entrada e move para `out` a próxima mensagem completa. Retorna `false` se não houver. |
| `bool tomarEvento(EventoRed & out)` | Retira o próximo evento da fila para `out`. Retorna `false` se não houver. |
| `void fijarIdJuego(std::uint32_t id)` | Define o identificador de jogo que viaja no handshake; 0 aceita qualquer um. |
| `std::uint32_t idJuego() const` | Retorna o identificador de jogo configurado. |
| `MotivoRed ultimoMotivo() const` | Retorna o motivo do último fechamento ou rejeição. |
| `EstadoSesion estado() const` | Retorna o estado atual da sessão. |
| `int miPeerId() const` | Retorna o id próprio: 0 no servidor, o atribuído em um cliente conectado e -1 se não tiver. |
| `int cantidadPeers() const` | Retorna a quantidade de clientes ativos no servidor, 1 em um cliente conectado e 0 nos demais casos. |
| `std::vector<int> peersActivos() const` | Retorna os ids dos clientes ativos no servidor, ou `{0}` em um cliente conectado. |
| `float ping(int peerId) const` | Retorna o tempo de ida e volta suavizado com o peer em milissegundos, ou -1 se não houver medição ou se o peer não existir. |
| `float perdida(int peerId) const` | Retorna a média móvel de perda de pacotes com o peer (0 a 1), ou -1 se o peer não existir. |
| `std::uint16_t puertoLocal() const` | Retorna a porta local do socket. |
| `int espacioConfiable(int peerId) const` | Retorna quantas mensagens confiáveis a mais podem ser enfileiradas para o peer antes do limite `kMaxPendientes`, ou -1 se o peer não existir. |
| `int pendientesAck() const` | Retorna o total de pacotes confiáveis que aguardam confirmação em todos os peers. |
| `void simularPerdida(int porcentaje)` | Configura a porcentagem de pacotes de saída que são descartados sem envio, para testes; 0 desativa a simulação. |
| `void procesarEntrantes()` | Lê até 256 datagramas do socket, descarta os que não decodificam e os despacha para o manipulador de servidor ou de cliente de acordo com o estado. |
| `void procesarPaqueteHost(const DireccionUdp & origen,const CabeceraPaquete & cab,const std::uint8_t * payload)` | No servidor, responde à saudação com um desafio vinculado ao endereço, valida a resposta (versão, jogo e desafio da faixa atual ou anterior) para atribuir uma vaga ou rejeitar por servidor cheio, e para peers conhecidos processa ACK, ping, pong, desconexão com token e dados. |
| `void procesarPaqueteCliente(const DireccionUdp & origen,const CabeceraPaquete & cab,const std::uint8_t * payload)` | No cliente, aceita apenas pacotes do servidor: responde ao desafio, fecha diante de uma rejeição, passa para `Conectado` com o id e o token do `HandshakeAck`, e processa ACK, ping, pong, desconexão com token e dados. |
| `void manejarDatosRecibidos(PeerRemoto & peer,const CabeceraPaquete & cab,const std::uint8_t * payload)` | Confirma com ACK os dados confiáveis e descarta duplicados, descarta os não confiáveis mais antigos que o último recebido e enfileira a mensagem não vazia, descartando a mais antiga se a fila estiver cheia. |
| `bool enviarAPeer(PeerRemoto & peer,const void * datos,int tam,bool confiable,bool capa)` | Codifica e envia um pacote de dados ao peer com a próxima sequência do canal; se for confiável, salva-o para retransmitir. Retorna `false` se o peer não estiver ativo, o tamanho for inválido ou a fila de confiáveis estiver cheia. |
| `void enviarPaquete(const DireccionUdp & dest,TipoPaquete tipo,std::uint16_t peerId,std::uint16_t ack=0,const void * payload=nullptr,int tamPayload=0)` | Codifica e envia um pacote de controle pequeno com o tipo, o id de peer, o campo `ack` e a carga útil indicados. |
| `bool enviarCrudo(const DireccionUdp & dest,const void * datos,int tam)` | Envia os bytes pelo socket, a menos que a simulação de perda decida descartá-los (caso em que retorna `true` sem enviar). Retorna se o envio foi completo. |
| `void enviarSaludoCliente()` | Envia ao servidor o handshake com a versão do protocolo e o id do jogo: como `Respuesta` com o desafio se já o recebeu, ou como `HandshakeReq` caso contrário. |
| `PeerRemoto * buscarPeerPorDireccion(const DireccionUdp & dir)` | Retorna o cliente ativo com esse endereço, ou `nullptr` se não houver. |
| `PeerRemoto * asignarNuevoPeer(const DireccionUdp & dir)` | Retorna o peer existente com esse endereço ou atribui o próximo lugar livre a partir do último usado, com um token aleatório. Retorna `nullptr` se o servidor estiver cheio. |
| `void confirmarAck(PeerRemoto & peer,std::uint16_t seqAck)` | Remove das pendências do peer o confiável com essa sequência e, se não tinha sido reenviado, contabiliza-o como entregue sem perda. |
| `bool yaRecibidoConfiable(PeerRemoto & peer,std::uint16_t seq)` | Registra a sequência na janela de 1024 confiáveis recebidos do peer, avançando-a se for mais recente. Retorna `true` se já havia sido recebida ou se é tão antiga que fica fora da janela. |
| `std::uint64_t desafioPara(const DireccionUdp & dir,std::uint64_t franja) const` | Calcula o desafio para o endereço e a faixa de tempo informados como SipHash com o segredo da sessão. |
| `MotivoRed validarSaludo(const CabeceraPaquete & cab,const std::uint8_t * payload,int tamMinimo) const` | Valida tamanho, versão de protocolo e id de jogo de um handshake. Retorna `Ninguno` se for aceitável, ou `VersionDistinta` ou `JuegoDistinto`. |
| `void soltarPeerHost(PeerRemoto & peer,MotivoRed motivo)` | Libera a vaga do cliente (avisando-o da desconexão se o motivo for `EnvioPerdido`), descarta suas mensagens não lidas e enfileira o evento `JugadorDesconectado` com o motivo. |
| `const PeerRemoto * peerPorId(int peerId) const` | Retorna o peer ativo com esse id de acordo com o estado (cliente 1 a 16 no servidor, 0 em um cliente conectado), ou `nullptr`. |
| `void recibirPong(PeerRemoto & peer,std::uint16_t seq)` | Reinicia a inatividade do peer e, se o pong corresponder ao ping em espera, atualiza o RTT suavizado e a perda. |
| `static void anotarPerdida(PeerRemoto & peer,bool perdido)` | Atualiza a média móvel de perda do peer, na qual cada pacote pesa 10 %. |
| `void cerrarPorMotivo(MotivoRed motivo)` | Encerra a sessão por um motivo não solicitado: enfileira `ConexionFallida` ou `ConexionPerdida` se era cliente, avisa o servidor se um envio foi perdido, salva o motivo e reinicia. |
| `void reiniciar()` | Fecha o socket, volta para `Desconectado` e limpa os peers, a fila de mensagens, o desafio recebido e o token próprio. |

### `struct FunshiRed::SesionRed::EnvioConfiable`

Pacote confiável enviado e ainda não confirmado: sua sequência, o pacote já codificado para retransmitir, o tempo desde o último envio, o tempo total e se já foi reenviado.

### `struct FunshiRed::SesionRed::PeerRemoto`

Estado de um peer remoto: endereço, token de desconexão, tempos de inatividade e de ping, medição de RTT e perda, sequências de envio, última sequência não confiável recebida, janela de confiáveis recebidos e fila de confiáveis pendentes.

### Funções livres e internas

| Função | Descrição |
|---|---|
| `SesionRed & sesionRedGlobal()` | Retorna a instância global de `SesionRed` usada pela API de scripts. |

## [`Red/SesionRed.cpp`](../../FunshiEngineGL/src/Red/SesionRed.cpp)

### Funções livres e internas

| Função | Descrição |
|---|---|
| `std::uint64_t aleatorio64()` | Retorna um número aleatório de 64 bits diferente de zero de um gerador `mt19937_64` semeado uma vez com `std::random_device`. |

## [`Red/SocketUdp.h`](../../FunshiEngineGL/src/Red/SocketUdp.h)

### `struct FunshiRed::DireccionUdp`

Endereço IPv4 e porta UDP (IP em ordem de rede, porta em ordem de host), com conversão de e para texto.

| Função | Descrição |
|---|---|
| `bool operator ==(const DireccionUdp & o) const` | Retorna `true` se o IP e a porta coincidem. |
| `bool operator !=(const DireccionUdp & o) const` | Retorna `true` se o IP ou a porta diferem. |
| `bool valida() const` | Retorna `true` se o IP e a porta forem diferentes de zero. |
| `static bool desdeTexto(const std::string & host,std::uint16_t puertoHost,DireccionUdp & out)` | Converte um IP literal ou um nome de host em um endereço com a porta informada; com um nome consulta `getaddrinfo` e pode bloquear. Retorna `false` com host vazio, porta 0 ou nome não resolvido. |
| `static bool esIpLiteral(const std::string & host)` | Retorna `true` se o texto for um IPv4 escrito com números. |
| `std::string aTexto() const` | Retorna o endereço como texto `ip:puerto`. |

### `class FunshiRed::SocketUdp`

Socket UDP IPv4 não bloqueante multiplataforma (POSIX e Winsock2) usado por `SesionRed`: abre em modo servidor ou cliente, envia e recebe datagramas e fecha o descritor.

| Função | Descrição |
|---|---|
| `SocketUdp() = default` | Construtor padrão: socket fechado. |
| `~SocketUdp()` | Chama `cerrar` para liberar o descritor e, no Windows, o Winsock. |
| `SocketUdp(const SocketUdp &) = delete` | Construtor de cópia excluído: `SocketUdp` não pode ser copiado. |
| `SocketUdp & operator =(const SocketUdp &) = delete` | Operador de atribuição por cópia excluído: `SocketUdp` não pode ser copiado. |
| `bool abrirServidor(std::uint16_t puerto,std::uint32_t ipRed=0)` | Cria um socket não bloqueante e o vincula à porta e à interface dadas (0 = todas); no Windows, torna-o de uso exclusivo e ignora os avisos de porta inalcançável. Guarda a porta local efetiva e retorna `false` se falhar. |
| `bool abrirCliente()` | Abre o socket em uma porta escolhida pelo sistema em todas as interfaces. Retorna `false` se falhar. |
| `void cerrar()` | Fecha o descritor se estiver aberto, coloca a porta local em 0 e, no Windows, libera o Winsock. |
| `bool abierto() const` | Retorna `true` se o socket tiver um descritor válido. |
| `std::uint16_t puertoLocal() const` | Retorna a porta local vinculada, ou 0 se estiver fechado. |
| `bool enviar(const DireccionUdp & destino,const void * datos,int tam) const` | Envia o datagrama para `destino`. Retorna `true` se todos os bytes foram enviados e `false` se o socket estiver fechado, os dados ou o destino forem inválidos ou o envio falhar. |
| `int recibir(DireccionUdp & origen,void * buffer,int maxTam) const` | Lê um datagrama disponível e escreve sua origem. Retorna os bytes lidos, 0 se não havia pacotes (ou, no Windows, diante de um aviso de porta inalcançável) e -1 diante de um erro. |
| `bool crearNoBloqueante()` | Fecha o socket anterior, inicializa o Winsock no Windows e cria um socket UDP em modo não bloqueante. Retorna `false` se falhar. |

## [`Red/SocketUdp.cpp`](../../FunshiEngineGL/src/Red/SocketUdp.cpp)

### `struct FunshiRed::DireccionUdp::desdeTexto::LimpiarWsa`

Guarda local do Windows em `DireccionUdp::desdeTexto` que chama `WSACleanup` ao sair da função.

| Função | Descrição |
|---|---|
| `~LimpiarWsa()` | Chama `WSACleanup` para liberar a inicialização do Winsock. |
