# Referência da API — Audio

[Español](Audio.md) · [English](Audio.en.md) · **Português** · [Русский](Audio.ru.md) · [Deutsch](Audio.de.md) · [日本語](Audio.ja.md)

Subsistema de áudio do motor. `AudioEngine` enfileira em uma thread própria os comandos de efeitos, listener e música e os executa sobre um `IAudioBackend` (miniaudio ou nulo); `GestorMusica` gerencia a lista de faixas, os crossfades e o bus de música sobre um `IMusicaBackend`.

Cada arquivo de `FunshiEngineGL/src/` aparece com suas classes, structs, uniões e enums; abaixo de cada tipo, uma tabela com todas as suas funções membro. As funções que não pertencem a um tipo (livres, de um namespace ou internas do arquivo) são listadas no final de cada arquivo.

## [`Audio/AudioEngine.h`](../../FunshiEngineGL/src/Audio/AudioEngine.h)

### `class AudioEngine`

Fachada do subsistema de áudio. Enfileira sem bloquear, em uma thread de trabalho própria, os comandos de efeitos (reprodução, volume, atenuação e posição 3D), do listener e de música, e os executa sobre um `IAudioBackend`; sem backend, usa `NullAudioBackend`. Os arquivos são referenciados por caminho e a música é reproduzida por um `GestorMusica` que vive na thread de áudio.

| Função | Descrição |
|---|---|
| `explicit AudioEngine(std::unique_ptr<IAudioBackend> backend)` | Cria o estado interno com o backend recebido (ou um `NullAudioBackend` se for `nullptr`), enfileira o comando `Iniciar` e inicia a thread de áudio. |
| `AudioEngine()` | Construtor padrão: delega ao construtor com backend passando `nullptr`, de modo que usa `NullAudioBackend`. |
| `~AudioEngine()` | Marca o motor como fechado, enfileira o comando `Cierre` (que destrói o reprodutor de música e fecha o backend) e aguarda com `join` que a thread de áudio termine de esvaziar a fila. |
| `AudioEngine(const AudioEngine &) = delete` | Construtor de cópia excluído: `AudioEngine` não pode ser copiado. |
| `AudioEngine & operator =(const AudioEngine &) = delete` | Operador de atribuição por cópia excluído: `AudioEngine` não pode ser copiado. |
| `int reproducir(const std::string & ruta,float volumen=1.0f,bool bucle=false,const float * posicion=nullptr)` | Enfileira a reprodução do arquivo de `ruta` com o volume e o loop indicados, sem atenuação própria; se receber `posicion`, o som é espacial (3D). Delega a `reproducirConAtenuacion` e retorna um handle maior ou igual a 0, ou -1 se o caminho estiver vazio ou o arquivo não existir. |
| `int reproducirConAtenuacion(const std::string & ruta,float volumen,bool bucle,const float * posicion,float distMin,float rolloff,float distMax=150.0f)` | Resolve o caminho relativo em relação à raiz de assets, verifica se o arquivo existe (armazenando em cache os caminhos já validados) e enfileira a reprodução com um handle novo; se `distMin > 0` e `rolloff >= 0`, aplica essa atenuação 3D. Retorna o handle, ou -1 se o caminho estiver vazio ou o arquivo não existir (informa isso no log). |
| `void detener(int handle)` | Enfileira a parada do som identificado por `handle`; a thread de áudio o para no backend e esquece o handle. |
| `void detenerTodo()` | Enfileira a parada de todos os efeitos ativos; a thread de áudio também descarta todos os handles registrados. |
| `void limpiarCacheEfectos()` | Esvazia o cache de caminhos validados e enfileira um comando que para os efeitos ativos, libera os buffers decodificados do backend e descarta os handles registrados. |
| `void setVolumenMaestro(float volumen)` | Enfileira a alteração do volume mestre do backend. |
| `void setVolumenEfectos(float volumen)` | Limita o volume a um mínimo de 0, armazena-o como volume de efeitos atual e enfileira sua aplicação ao bus de efeitos, o que afeta todos os efeitos em andamento sem alterar a música. |
| `float volumenEfectos() const` | Retorna, sob o mutex, o último volume do bus de efeitos solicitado. |
| `void setVolumenSonido(int handle,float volumen)` | Enfileira a alteração de volume (limitado a um mínimo de 0) de um som em andamento; não faz nada se `handle` for negativo. |
| `void setAtenuacionSonido(int handle,float distMin,float rolloff,float distMax=150.0f)` | Enfileira a configuração da atenuação 3D de um som em andamento, limitando a distância mínima a 0.01, o `rolloff` a 0 ou mais e a distância máxima a um valor maior que a mínima; não faz nada se `handle` for negativo. |
| `void setPosicionSonido(int handle,float x,float y,float z)` | Enfileira o reposicionamento no mundo de um som ativo, para que ele siga seu objeto. |
| `void setListenerPosition(float x,float y,float z)` | Enfileira a nova posição do listener para a espacialização 3D; se diferir em menos de 1e-4 por eixo da última enviada, não enfileira nada. |
| `void setListenerOrientacion(const float frente[3],const float arriba[3])` | Normaliza os vetores frente e cima do listener e enfileira a orientação; não faz nada se algum for nulo ou de comprimento quase zero, nem se coincidir (com tolerância 1e-4) com a última enviada. |
| `void establecerMusicas(const std::vector<std::string> & rutas,bool repetir=true)` | Salva a lista ordenada de faixas e se ela se repete, e enfileira seu envio ao `GestorMusica` da thread de áudio. |
| `std::vector<std::string> musicas() const` | Retorna uma cópia da lista de faixas de música atual, lida sob o mutex. |
| `bool reproducirMusica(const std::string & ruta,float volumen=1.0f,float duracionFundido=-1.0f,bool bucle=false)` | Resolve o caminho, verifica se o arquivo existe e enfileira a reprodução da faixa com volume, fade e loop, marcando imediatamente a música como tocando com esse caminho. `duracionFundido` negativa usa a do reprodutor e 0 muda instantaneamente. Retorna `false` se o caminho estiver vazio ou o arquivo não existir. |
| `void detenerMusica(float duracionFundido=0.0f)` | Enfileira a parada da música com o fade-out indicado; se a duração for 0 ou menor, marca imediatamente que não há música tocando nem faixa atual. |
| `bool musicaSonando() const` | Retorna `true` se há uma faixa tocando de acordo com o último estado observável (ou a última reprodução solicitada); `false` se não houver estado interno. |
| `std::string musicaActual() const` | Retorna o caminho da faixa ativa, ou da que entra durante um fade; string vazia se não houver nenhuma. |
| `void setVolumenMusica(float volumen)` | Enfileira a alteração de volume do bus de música. |
| `void silenciarMusica(bool silenciado)` | Enfileira o silenciamento ou a reativação do bus de música, sem perder o volume solicitado. |
| `void actualizarMusica(float deltaTime)` | Enfileira um avanço do reprodutor de música (fade em andamento e passagem automática para a próxima faixa) com `deltaTime`; não enfileira nada se o delta for negativo ou se não houver música tocando nem pendente. |
| `void esperarPilaVacia()` | Bloqueia a thread chamadora até que a fila fique vazia e não haja comando em execução, ou até que o motor seja fechado. |
| `std::size_t pendientes() const` | Retorna a quantidade de comandos enfileirados mais um se houver um comando em execução. |

## [`Audio/AudioEngine.cpp`](../../FunshiEngineGL/src/Audio/AudioEngine.cpp)

### `enum (anônimo)::TipoComando`

Enumeração interna que identifica o tipo de cada comando da fila de áudio: inicialização e encerramento do backend (`Iniciar`, `Cierre`), efeitos (`Reproducir`, `Detener`, `DetenerTodo`, `LimpiarCacheEfectos`), volumes (`Volumen`, `VolumenEfectos`, `VolumenSonido`), espacialização (`AtenuacionSonido`, `PosicionSonido`, `PosicionListener`, `OrientacionListener`) e música (`EstablecerMusicas`, `ReproducirMusica`, `DetenerMusica`, `VolumenMusica`, `SilenciarMusica`, `TickMusica`).

### `struct (anônimo)::Comando`

Mensagem que a thread do jogo enfileira para a thread de áudio. Agrupa o `TipoComando` com todos os argumentos possíveis: handle, caminho ou lista de caminhos, volume, duração do fade, delta de tempo, loop, posição e vetor para cima, parâmetros de atenuação, silenciamento, repetição da lista e número de sequência da música.

### `struct AudioEngine::Impl`

Estado interno (pimpl) de `AudioEngine`: mutex e variável de condição, fila de comandos, thread de trabalho, backend e `GestorMusica`, mapa de handles do motor para ids do backend, estado observável da música com contadores de sequência, últimos valores de listener enviados e cache de caminhos já validados em disco. O backend é declarado antes do gerenciador de música para que este seja destruído primeiro.

| Função | Descrição |
|---|---|
| `explicit Impl(std::unique_ptr<IAudioBackend> b)` | Constrói o estado interno assumindo a posse do backend recebido; os demais membros ficam com seus valores padrão. |

### Funções livres e internas

| Função | Descrição |
|---|---|
| `void ejecutarComando(struct AudioEngine::Impl * imp,const Comando & c)` | Executa um `Comando` na thread de áudio sobre o backend: traduz handles do motor em ids do backend, cria o `GestorMusica` ao iniciar e o destrói antes de fechar. Após um comando de música, sob o mutex atualiza o estado observável (tocando, com atividade, faixa atual) somente se não restarem comandos de música mais novos sem processar. |
| `void bucleAudio(AudioEngine::Impl * imp)` | Corpo da thread de áudio: aguarda até 200 ms por um novo comando ou pelo encerramento, executa o comando extraído com `ejecutarComando`, chama `despachar(0.2f)` do backend a cada volta para coletar os sons finalizados e notifica quem aguarda a fila. Termina quando o motor tiver sido fechado e a fila estiver vazia. |

## [`Audio/ExtensionesAudio.h`](../../FunshiEngineGL/src/Audio/ExtensionesAudio.h)

### Funções livres e internas

| Função | Descrição |
|---|---|
| `inline bool esArchivoAudio(const std::filesystem::path & archivo)` | Retorna `true` se a extensão do arquivo, convertida em minúsculas, for `.wav`, `.ogg`, `.mp3` ou `.flac`. |

## [`Audio/GestorMusica.h`](../../FunshiEngineGL/src/Audio/GestorMusica.h)

### `class GestorMusica`

Reprodutor de música: mantém a lista ordenada de faixas (por caminho), a faixa atual e a de entrada, os crossfades entre faixas, a passagem automática para a seguinte e o volume e o silenciamento do bus. Não conhece threads: opera sobre um `IMusicaBackend` e avança com o delta de tempo da cena; no motor, é criado e usado pela thread de áudio de `AudioEngine`.

| Função | Descrição |
|---|---|
| `explicit GestorMusica(IMusicaBackend & backend)` | Constrói o reprodutor sobre o backend de música indicado, sem faixas, sem reprodução, com o bus no volume 1, fade padrão de 2 segundos e repetição da lista ativada. |
| `~GestorMusica()` | Interrompe e fecha no backend todas as faixas que o reprodutor tiver abertas (atual, seguinte e as do fade em andamento). |
| `GestorMusica(const GestorMusica &) = delete` | Construtor de cópia excluído: `GestorMusica` não pode ser copiado. |
| `GestorMusica & operator =(const GestorMusica &) = delete` | Operador de atribuição por cópia excluído: `GestorMusica` não pode ser copiado. |
| `void establecerPistas(const std::vector<std::string> & rutas)` | Substitui a lista de faixas pelos caminhos recebidos, na mesma ordem, descartando os vazios. |
| `void anadirPista(const std::string & ruta)` | Adiciona o caminho ao final da lista de faixas; ignora caminhos vazios. |
| `void limpiarPistas()` | Esvazia a lista de faixas. |
| `std::vector<std::string> pistas() const` | Retorna uma cópia da lista de faixas em ordem de reprodução. |
| `bool tienePista(const std::string & ruta) const` | Retorna `true` se o caminho constar na lista de faixas. |
| `int indiceDe(const std::string & ruta) const` | Retorna a posição do caminho na lista de faixas, ou -1 se ele não constar nela. |
| `void establecerRepetirLista(bool repetir)` | Define se, ao terminar a última faixa, volta-se à primeira (`true`) ou a música para (`false`). |
| `bool repetirLista() const` | Retorna se a lista de faixas se repete ao terminar. |
| `bool reproducir(const std::string & ruta,float volumen=1.0f,float duracionFundido=-1.0f,bool bucle=false)` | Toca a faixa de `ruta` com volume limitado a [0, 1]. Se essa faixa já estiver entrando ou tocando, apenas ajusta volume e loop sem reiniciá-la; caso contrário, inicia uma transição com fade (duração padrão se for negativa, imediata se for 0). Retorna `false` se o caminho estiver vazio ou se o backend não conseguiu abri-la. |
| `bool reproducirSiguiente(float volumen=1.0f,float duracionFundido=-1.0f)` | Inicia uma transição com fade para a próxima faixa da lista. Retorna `false` se não houver próxima (lista vazia, faixa atual fora da lista ou fim sem repetição) ou se não foi possível abri-la. |
| `void detener(float duracionFundido=0.0f)` | Cancela a faixa que estivesse entrando e, se houver faixa atual, para-a: com `duracionFundido > 0` inicia um fade-out até volume 0; caso contrário, para-a e fecha imediatamente e limpa o estado atual. |
| `void volumenBus(float volumen)` | Define o volume do bus de música, limitado a [0, 1], e o aplica no backend. |
| `float volumenBusActual() const` | Retorna o volume do bus de música. |
| `void silenciarBus(bool silenciado)` | Armazena e aplica no backend o silenciamento do bus de música. |
| `bool busSilenciado() const` | Retorna se o bus de música se encontra silenciado. |
| `void duracionFundido(float segundos)` | Define a duração padrão dos fades em segundos (mínimo 0). |
| `float duracionFundidoActual() const` | Retorna a duração padrão dos fades em segundos. |
| `void actualizar(float deltaTime)` | Avança o reprodutor: faz progredir o fade em andamento ou, se a faixa atual terminou, reinicia-a se tiver loop ou passa para a seguinte da lista (ou para, se não houver). Sem loop, inicia o crossfade para a seguinte quando restar à faixa atual no máximo a duração do fade. |
| `const std::string & pistaActual() const` | Retorna o caminho da faixa que toca; vazio se não houver nenhuma. |
| `const std::string & pistaSiguiente() const` | Retorna o caminho da faixa que entra no fade em andamento; vazio se não houver. |
| `bool sonando() const` | Retorna `true` se houver faixa atual ou uma faixa entrando em um fade. |
| `bool enFundido() const` | Retorna `true` se houver um fade em andamento. |
| `float progresoFundido() const` | Retorna o progresso do fade em andamento entre 0 e 1 (0 se não houver fade). |
| `bool iniciarCambio(const std::string & ruta,float volumen,float duracionFundido,bool bucle=false)` | Cancela qualquer entrada em andamento, abre a nova faixa, inicia-a com volume 0 e configura um fade da faixa atual para ela; com duração 0, completa a troca instantaneamente. Retorna `false` se o caminho for vazio ou se o backend não conseguiu abri-la ou reproduzi-la. |
| `void avanzarFundido(float deltaTime)` | Soma `deltaTime` ao fade, calcula o progresso em [0, 1], abaixa linearmente o volume da faixa que sai e aumenta o da que entra em direção ao alvo; ao chegar a 1, conclui o fade. |
| `void completarFundido()` | Conclui o fade: para e fecha a faixa que sai, deixa a que entra com o volume alvo e a converte na faixa atual, e reinicia o estado de próxima faixa e de fade. |
| `void cancelarEntrada()` | Se houver um fade ativo, para e fecha a faixa que entra e reinicia o fade e o estado da próxima faixa, deixando a faixa atual como estava. |
| `std::string rutaSiguienteDeLista() const` | Retorna o caminho que segue a faixa atual: o primeiro se nada estiver tocando, vazio se a atual não pertencer à lista ou se o final foi alcançado sem repetição, e o primeiro no final com repetição. |

### `struct GestorMusica::Fundido`

Estado de um fade em andamento: se ele se encontra ativo, ids da faixa de saída e de entrada (0 se não houver), duração, tempo decorrido e progresso, volumes de saída, de entrada e alvo, índices na lista de ambas as faixas e se a de entrada é reproduzida em loop.

## [`Audio/GestorMusica.cpp`](../../FunshiEngineGL/src/Audio/GestorMusica.cpp)

### Funções livres e internas

| Função | Descrição |
|---|---|
| `float limitar(float valor,float minimo,float maximo)` | Retorna `valor` limitado ao intervalo [`minimo`, `maximo`]. |

## [`Audio/IAudioBackend.h`](../../FunshiEngineGL/src/Audio/IAudioBackend.h)

### `class IAudioBackend`

Interface do backend de efeitos sonoros à qual `AudioEngine` delega toda a reprodução: abertura e fechamento do dispositivo, reprodução de arquivos 2D ou 3D, volumes, atenuação, posição de sons e do listener, e coleta de sons finalizados. Pode oferecer também um `IMusicaBackend`; é implementada por `MiniAudioBackend` (miniaudio) e `NullAudioBackend` (sem dispositivo).

| Função | Descrição |
|---|---|
| `virtual ~IAudioBackend() = default` | Destrutor virtual padrão. |
| `virtual bool iniciar() = 0` | Abre o dispositivo de áudio. Retorna `false` se não houver hardware disponível ou se o driver não pôde ser inicializado. |
| `virtual void cerrar() = 0` | Fecha o dispositivo de áudio e libera seus recursos. |
| `virtual int reproducirArchivo(const std::string & ruta,float volumen,bool bucle,const float * posicion=nullptr) = 0` | Reproduz um arquivo de áudio com volume e loop; se receber `posicion`, o som é espacial (3D) e é posicionado nessa coordenada, e se for `nullptr` é global (2D). Retorna um id maior que 0 se iniciou, ou 0 se não foi possível reproduzir. |
| `virtual void detener(int id) = 0` | Para o som com o id indicado. |
| `virtual void detenerTodo() = 0` | Para todos os sons de efeitos ativos. |
| `virtual void limpiarCacheEfectos()` | Libera o cache de efeitos decodificados; a implementação padrão não faz nada. |
| `virtual void setVolumenMaestro(float volumen) = 0` | Define o volume mestre do dispositivo. |
| `virtual void setVolumenEfectos(float)` | Define o volume do bus de efeitos, que afeta ao vivo todos os efeitos ativos sem alterar a música; a implementação padrão não faz nada. |
| `virtual void setVolumenSonido(int,float)` | Altera o volume de um som em andamento; a implementação padrão não faz nada. |
| `virtual void setAtenuacionSonido(int,float,float,float)` | Configura a atenuação 3D de um som (distância mínima, fator de `rolloff` e distância máxima); a implementação padrão não faz nada. |
| `virtual void setPosicionSonido(int id,float x,float y,float z) = 0` | Reposiciona no mundo um som ativo. |
| `virtual void setListenerPosition(float x,float y,float z) = 0` | Posiciona o listener (câmera) para a espacialização 3D. |
| `virtual void setListenerOrientacion(float,float,float,float,float,float)` | Orienta o listener com os vetores de mundo frente (`fx`, `fy`, `fz`) e cima (`ux`, `uy`, `uz`); a implementação padrão não faz nada. |
| `virtual void despachar(float deltaTime) = 0` | Coleta e libera os sons que terminaram sozinhos; `deltaTime` são os segundos desde a chamada anterior. |
| `virtual IMusicaBackend * backendMusica()` | Retorna o contrato de música deste backend; a implementação padrão retorna `nullptr` (sem música). |

## [`Audio/IMusicaBackend.h`](../../FunshiEngineGL/src/Audio/IMusicaBackend.h)

### `enum EstadoPista`

Estado de uma faixa de música: `Detenida` (não toca), `Reproduciendo` (tocando) ou `Terminada` (chegou ao fim e não se encontra em loop).

### `class IMusicaBackend`

Interface mínima de que `GestorMusica` precisa para reproduzir faixas: abrir e fechar faixas, reproduzi-las e pará-las, alterar seu volume e loop, controlar o volume e o silenciamento do bus e consultar estado, posição e duração. É implementada por `MiniAudioBackend` e `NullAudioBackend`.

| Função | Descrição |
|---|---|
| `virtual ~IMusicaBackend() = default` | Destrutor virtual padrão. |
| `virtual int abrirPista(const std::string & ruta) = 0` | Prepara uma faixa abrindo o arquivo. Retorna um identificador maior que 0, ou 0 se não foi possível abri-lo. |
| `virtual void cerrarPista(int id) = 0` | Libera a faixa: para de tocar e solta seus recursos. |
| `virtual bool reproducirPista(int id,float volumen) = 0` | Inicia a faixa com o volume indicado (0 a 1). Retorna `false` se a faixa não existir no backend. |
| `virtual void detenerPista(int id) = 0` | Para a faixa. |
| `virtual void volumenPista(int id,float volumen) = 0` | Define o volume de uma faixa (0 a 1), inclusive enquanto ela toca. |
| `virtual void fijarBuclePista(int id,bool bucle)` | Ativa ou desativa o loop nativo de uma faixa; a implementação padrão não faz nada. |
| `virtual void volumenBus(float volumen) = 0` | Define o volume conjunto de todas as faixas de música (0 a 1). |
| `virtual void silenciarBus(bool silenciado) = 0` | Silencia ou reativa o bus de música sem perder o volume solicitado. |
| `virtual EstadoPista estadoPista(int id) = 0` | Retorna o `EstadoPista` da faixa. |
| `virtual float posicionPista(int id) = 0` | Retorna a posição de reprodução da faixa em segundos (0 se for desconhecida). |
| `virtual float duracionPista(int id) = 0` | Retorna a duração total da faixa em segundos (0 se ainda não for conhecida, como em uma faixa em streaming). |

## [`Audio/MiniAudioBackend.h`](../../FunshiEngineGL/src/Audio/MiniAudioBackend.h)

### `class MiniAudioBackend`

Backend de áudio concreto baseado em miniaudio que implementa `IAudioBackend` e `IMusicaBackend`. Os efeitos são decodificados para a memória uma vez por caminho e clonados a cada reprodução sobre um bus de efeitos, com atenuação inversa para sons 3D; as faixas de música são abertas em streaming sobre um bus de música com volume próprio.

| Função | Descrição |
|---|---|
| `MiniAudioBackend()` | Cria o estado interno sem inicializar o motor do miniaudio. |
| `bool iniciar() override` | Inicializa `ma_engine` em estéreo com períodos de 10 ms (no Android, com um dispositivo AAudio próprio de baixa latência a 48 kHz), cria o barramento de música e o de efeitos e aplica seus volumes. Retorna `true` se já estava iniciado ou foi iniciado, e `false` se não foi possível criar o motor, o dispositivo ou o barramento de música. |
| `void cerrar() override` | Se estiver iniciado, libera o cache de efeitos, para e fecha todas as faixas, destrói os buses de efeitos e de música, para o dispositivo próprio e desinicializa o motor. |
| `int reproducirArchivo(const std::string & ruta,float volumen,bool bucle,const float * posicion=nullptr) override` | Inicia o backend se necessário, obtém ou decodifica e armazena em cache o protótipo do arquivo e o clona em um som novo sobre o bus de efeitos com volume e loop; com `posicion` posiciona-o em 3D com atenuação inversa padrão, e sem ela desativa a espacialização. Retorna o id do som, ou 0 se não foi possível iniciar, decodificar ou tocar. |
| `void detener(int id) override` | Para e libera o som ativo com esse id; não faz nada se não existir. |
| `void detenerTodo() override` | Para e libera todos os sons ativos de efeitos. |
| `void limpiarCacheEfectos() override` | Para todos os efeitos ativos e libera os protótipos decodificados do cache; se o motor não estiver iniciado, apenas esvazia o cache. |
| `void setVolumenMaestro(float volumen) override` | Define o volume do `ma_engine` se ele tiver sido iniciado. |
| `void setVolumenEfectos(float volumen) override` | Armazena o volume de efeitos limitado a um mínimo de 0 e o aplica ao bus de efeitos se existir. |
| `void setVolumenSonido(int id,float volumen) override` | Define o volume (mínimo 0) do som ativo com esse id; não faz nada se não existir. |
| `void setAtenuacionSonido(int id,float distMin,float rolloff,float distMax) override` | Aplica ao som ativo o modelo de atenuação inversa com distância mínima (pelo menos 0.01), `rolloff` (pelo menos 0) e distância máxima (maior que a mínima); não faz nada se o id não existir. |
| `void despachar(float deltaTime) override` | Percorre os sons ativos e libera e remove os que chegaram ao fim. |
| `void setPosicionSonido(int id,float x,float y,float z) override` | Armazena e aplica a nova posição do som ativo com esse id; não faz nada se não existir. |
| `void setListenerPosition(float x,float y,float z) override` | Posiciona o listener 0 do motor se ele tiver sido iniciado. |
| `void setListenerOrientacion(float fx,float fy,float fz,float ux,float uy,float uz) override` | Define a direção e o vetor para cima do listener 0 do motor se ele tiver sido iniciado. |
| `IMusicaBackend * backendMusica() override` | Retorna este mesmo objeto como `IMusicaBackend`. |
| `int abrirPista(const std::string & ruta) override` | Abre o arquivo como faixa em streaming ligada ao bus de música. Retorna o id da faixa, ou 0 se o motor ou o bus não tiverem sido iniciados, se o caminho for vazio ou se não foi possível abri-lo. |
| `void cerrarPista(int id) override` | Para, libera e remove a faixa com esse id; não faz nada se não existir. |
| `bool reproducirPista(int id,float volumen) override` | Define o volume da faixa e a inicia. Retorna `false` se a faixa não existir ou não puder ser iniciada. |
| `void detenerPista(int id) override` | Para a faixa sem liberá-la; não faz nada se não existir. |
| `void volumenPista(int id,float volumen) override` | Define o volume da faixa; não faz nada se ela não existir. |
| `void fijarBuclePista(int id,bool bucle) override` | Ativa ou desativa o loop da faixa; não faz nada se não existir. |
| `void volumenBus(float volumen) override` | Armazena o volume do bus de música e o aplica levando em conta o silenciamento. |
| `void silenciarBus(bool silenciado) override` | Armazena o estado de silenciamento do bus de música e reaplica seu volume efetivo. |
| `EstadoPista estadoPista(int id) override` | Retorna `Terminada` se a faixa chegou ao fim, `Reproduciendo` se estiver tocando e `Detenida` caso contrário ou se não existir. |
| `float posicionPista(int id) override` | Retorna a posição da faixa em segundos (cursor em frames dividido pela taxa de amostragem do motor), ou 0 se não existir ou não for possível obtê-la. |
| `float duracionPista(int id) override` | Retorna a duração da faixa em segundos, ou 0 se não existir ou seu comprimento ainda não for conhecido. |
| `~MiniAudioBackend()` | Fecha o backend com `cerrar()` e libera o estado interno. |
| `void aplicarVolumenBus()` | Aplica ao grupo do bus de música o volume efetivo: 0 se ele estiver silenciado ou o volume salvo nos demais casos; não faz nada se o bus não existir. |

## [`Audio/MiniAudioBackend.cpp`](../../FunshiEngineGL/src/Audio/MiniAudioBackend.cpp)

### `struct MiniAudioBackend::Impl`

Estado interno de `MiniAudioBackend`: motor `ma_engine` e, no Android, dispositivo próprio; cache de protótipos de efeitos decodificados por caminho; mapa de sons ativos por id; grupos do miniaudio para o bus de efeitos e o bus de música com seus volumes e silenciamento; e mapa de faixas de música em streaming por id.

### `struct MiniAudioBackend::Impl::SonidoActivo`

Efeito em reprodução: o `ma_sound` clonado do protótipo e, se for espacial, sua última posição no mundo.

### Funções livres e internas

| Função | Descrição |
|---|---|
| `void callbackAudioAndroid(ma_device * dev,void * salida,const void *,ma_uint32 frames)` | Callback de dados do dispositivo no Android: lê do `ma_engine` associado os frames PCM solicitados e os escreve no buffer de saída. Só é compilado no Android. |

## [`Audio/NullAudioBackend.h`](../../FunshiEngineGL/src/Audio/NullAudioBackend.h)

### `class NullAudioBackend`

Backend de áudio e de música sem dispositivo, com operações vazias. Permite construir `AudioEngine` sem hardware de áudio: as reproduções retornam 0, as faixas não são abertas e o estado da faixa é sempre `Detenida`.

| Função | Descrição |
|---|---|
| `bool iniciar() override` | Não abre nenhum dispositivo e retorna `false`. |
| `void cerrar() override` | Não faz nada. |
| `int reproducirArchivo(const std::string &,float,bool,const float * =nullptr) override` | Não reproduz nada e retorna 0. |
| `void detener(int) override` | Não faz nada. |
| `void detenerTodo() override` | Não faz nada. |
| `void setVolumenMaestro(float) override` | Não faz nada. |
| `void despachar(float) override` | Não faz nada. |
| `void setPosicionSonido(int,float,float,float) override` | Não faz nada. |
| `void setListenerPosition(float,float,float) override` | Não faz nada. |
| `IMusicaBackend * backendMusica() override` | Retorna este mesmo objeto como `IMusicaBackend`. |
| `int abrirPista(const std::string &) override` | Não abre nada e retorna 0. |
| `void cerrarPista(int) override` | Não faz nada. |
| `bool reproducirPista(int,float) override` | Não reproduz nada e retorna `false`. |
| `void detenerPista(int) override` | Não faz nada. |
| `void volumenPista(int,float) override` | Não faz nada. |
| `void volumenBus(float) override` | Não faz nada. |
| `void silenciarBus(bool) override` | Não faz nada. |
| `EstadoPista estadoPista(int) override` | Retorna sempre `EstadoPista::Detenida`. |
| `float posicionPista(int) override` | Retorna sempre 0. |
| `float duracionPista(int) override` | Retorna sempre 0. |
