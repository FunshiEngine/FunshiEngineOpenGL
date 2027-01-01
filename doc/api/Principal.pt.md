# Referência da API — Principal

[Español](Principal.md) · [English](Principal.en.md) · **Português** · [Русский](Principal.ru.md) · [Deutsch](Principal.de.md) · [日本語](Principal.ja.md)

Arquivos da raiz do código-fonte: o ponto de entrada do executável e as fases de inicialização, configuração da interface, loop principal e encerramento do editor, junto com a janela GLFW com seu contexto OpenGL e o relógio global de frames. Orquestram a criação e a destruição ordenadas de janela, GUI, cena, scripts e mods.

Cada arquivo de `FunshiEngineGL/src/` aparece com suas classes, structs, uniões e enums; abaixo de cada tipo, uma tabela com todas as suas funções membro. As funções que não pertencem a um tipo (livres, de um namespace ou internas do arquivo) são listadas no final de cada arquivo.

## [`EngineTime.h`](../../FunshiEngineGL/src/EngineTime.h)

### `struct RelojCuadros`

Cálculo do relógio por quadro a partir de instantes em segundos, separado do relógio do sistema para poder testá-lo com instantes escolhidos. Guarda em `double` o instante do último quadro e o início da janela de FPS, para que o delta conserve a resolução em sessões longas, e entrega o delta e os FPS em `float`.

| Função | Descrição |
|---|---|
| `void iniciar(double ahora)` | Toma `ahora` como último quadro e início da janela de FPS, e zera o contador de quadros e os FPS. |
| `void avanzar(double ahora)` | Avança um quadro: o delta é `ahora` menos o último quadro e, quando a janela de FPS dura pelo menos um segundo, recalcula os FPS como quadros divididos pela sua duração e a reinicia. |
| `double restante(int fpsObjetivo,double ahora) const` | Retorna os segundos que faltam em `ahora` para completar um quadro de duração `1/fpsObjetivo` contado desde o último quadro; é negativo se já passou. |

### `class Time`

Relógio global do motor com estado estático: mede o tempo entre frames, calcula os FPS com média por segundo e limita a taxa de frames colocando a thread para dormir. É usado pelo loop principal do editor e do jogo exportado. O estado fica em um `RelojCuadros` estático.

| Função | Descrição |
|---|---|
| `static void start()` | Inicializa o relógio tomando o tempo atual como referência do último frame e da medição de FPS, e zera o contador de frames e os FPS. |
| `static void update()` | Avança o relógio um frame com o tempo atual por meio de `RelojCuadros::avanzar`: o delta é o tempo decorrido desde o frame anterior e, quando a janela de FPS dura pelo menos um segundo, recalcula os FPS como frames divididos pela sua duração. |
| `static float getDeltaTime()` | Retorna o tempo do último frame em segundos, com um mínimo de 0.0001 para evitar divisões por zero. |
| `static float getFPS()` | Retorna os FPS calculados na última janela de um segundo. |
| `static void limitFPS(int targetFPS)` | Se `targetFPS` for positivo, faz a thread atual dormir o tempo que falta para completar a duração de frame alvo (com meio milissegundo de margem) e depois chama `update`; com `targetFPS` não positivo, não faz nada. |

## [`EngineTime.cpp`](../../FunshiEngineGL/src/EngineTime.cpp)

### Funções livres e internas

| Função | Descrição |
|---|---|
| `double tiempoActualSegundos()` | Retorna o tempo atual em segundos: no Android mede-o com `std::chrono::steady_clock` desde a primeira chamada e nas demais plataformas retorna `glfwGetTime()`. |

## [`MainArranque.cpp`](../../FunshiEngineGL/src/MainArranque.cpp)

### Funções livres e internas

| Função | Descrição |
|---|---|
| `static std::string redirigirSalidaALog(char * argv0)` | Redireciona `stdout` e `stderr` para um arquivo `FunshiEngineGL_<fechaUTC>.log` aberto em modo de acréscimo, testando em ordem as pastas candidatas de `RutasLog` (raiz de dados, pasta do executável e pasta temporária) e criando-as se faltarem. Escreve um cabeçalho de inicialização e retorna o caminho do log, ou uma string vazia se não conseguiu criá-lo em nenhuma. |
| `static void registrarExcepcionNoCapturada()` | Manipulador de `std::terminate`: obtém a exceção em andamento (tipo, mensagem e rastreamento se for `RuntimeException`), registra-a uma única vez como evento crítico em `RegistroDiagnosticos`, esvazia `std::cout` e `stdout` para não perder as últimas linhas do log, imprime-a em `stderr` e aborta o processo com `std::abort`. |

## [`MainDetalle.h`](../../FunshiEngineGL/src/MainDetalle.h)

### `struct ArgumentosEditor`

Argumentos e resultado da fase anterior à criação da janela: projeto solicitado pela linha de comando, caminho do `.fnep` aberto, erro ao resolvê-lo, caminho do arquivo de log e se o processo inicia como jogo exportado.

### `struct ContextoEditor`

Contexto compartilhado entre as fases do editor (`configurarGUI`, `ejecutarBucle` e `cerrarEditor`): ponteiros para a janela, o `GUIManager`, a cena, o menu, os painéis de arquivos, a entrada, a configuração, o gerenciador de projetos, o projeto atual, os mods carregados e os argumentos de inicialização, além do limite de FPS e de se o backend OpenGL do ImGui foi inicializado.

### Funções livres e internas

| Função | Descrição |
|---|---|
| `int prepararArranque(int argc,char * argv[],ArgumentosEditor & a)` | Primeira fase da inicialização: com CEF, executa o papel de subprocesso ou inicializa o motor web, instala o manipulador de exceções não capturadas, registra a thread principal, interpreta `--proyecto`, `--juego` ou um caminho `.fnep`, detecta o manifesto `JuegoExportado.json` e redireciona a saída para o log. Retorna um código de saída maior ou igual a 0 se o processo deve terminar ali, ou -1 se a inicialização continua. |
| `void configurarGUI(ContextoEditor & c)` | Fase de configuração da interface: cria o contexto do ImGui, carrega as fontes e a escala, inscreve no barramento de eventos do editor os manipuladores de aparência, idioma, escala, janelas, sensibilidade, volume, atalhos, reinício de configuração e arquivos realocados, inicializa os backends GLFW e OpenGL do ImGui, conecta o painel de cenas ao gerenciador de projetos e carrega a cena do projeto aberto. |
| `void ejecutarBucle(ContextoEditor & c)` | Loop principal do editor até a janela ser fechada: processa eventos e o canal de controle local, limita os FPS, aplica o movimento de câmera, reflete o estado do orquestrador na cena, atualiza a cena e os mods, gerencia a transição entre o menu inicial e o editor, desenha os painéis e espaços de trabalho com ImGui, renderiza e apresenta o frame. |
| `int cerrarEditor(ContextoEditor & c)` | Fase de encerramento: salva o projeto, descarrega os scripts e desliga a JVM, descarrega os mods, espera os salvamentos assíncronos e desliga o pool de threads, destrói entrada, cena e GUI na ordem inversa à de criação, desliga CEF, ImGui e o backend gráfico, termina o GLFW e finaliza o processo com `std::_Exit(0)`. |

## [`Ventana.h`](../../FunshiEngineGL/src/Ventana.h)

### `class Ventana`

Janela principal do motor implementada sobre GLFW (no Android, delega ao backend gráfico). Cria o contexto OpenGL, gerencia resolução, tela cheia e vsync, e captura ou restaura seu estado; é acessada como instância única registrada no construtor.

| Função | Descrição |
|---|---|
| `Ventana()` | Construtor: registra esta instância como a instância global de `Ventana`. |
| `~Ventana()` | Destrutor: destrói a janela GLFW se existir (fora do Android) e anula a instância global se ela apontar para este objeto. |
| `static Ventana & getInstance()` | Retorna uma referência à instância global de `Ventana`; a instância deve ter sido criada antes. |
| `static Ventana * getInstanceOrNull()` | Retorna um ponteiro para a instância global de `Ventana`, ou `nullptr` se não existir. |
| `GLFWwindow * getWindow()` | Retorna o ponteiro para a janela GLFW, ou `nullptr` se ela ainda não foi criada. |
| `int getWidth() const` | Retorna a largura atual do framebuffer da janela em pixels. |
| `int getHeight() const` | Retorna a altura atual do framebuffer da janela em pixels. |
| `bool setResolucion(int ancho,int alto)` | Altera a resolução para `ancho` × `alto`: em tela cheia reconfigura o monitor primário com essa resolução e no modo janela redimensiona a janela. Retorna `false` se a resolução for menor que 320 × 240. |
| `bool setPantallaCompleta(bool activo)` | Ativa ou desativa a tela cheia no monitor primário: ao ativá-la, armazena a posição e o tamanho da janela e usa o modo de vídeo do monitor; ao desativá-la, restaura-os. Retorna `true`. |
| `bool esPantallaCompleta() const` | Indica se a janela se encontra em tela cheia. |
| `bool setVsync(bool activo)` | Armazena a preferência de sincronização vertical e a aplica com `glfwSwapInterval` se a janela existir. Retorna `true`. |
| `bool esVsync() const` | Indica se a sincronização vertical se encontra ativada. |
| `EstadoVentana capturarEstado() const` | Retorna um `EstadoVentana` válido com a resolução, o modo, o vsync e, se a janela existir, se ela se encontra maximizada e sua posição e tamanho reais em modo janela. |
| `void restaurarEstado(const EstadoVentana & estado)` | Aplica um `EstadoVentana` válido: restaura posição e tamanho da janela (ou a maximiza), altera o modo de tela cheia e a resolução se forem diferentes e aplica o vsync. Ignora estados não válidos. |
| `int initVentana(const std::string & titulo="FunshiEngineGL",bool cargarIconoEditor=true)` | Inicializa o GLFW e cria a janela com contexto OpenGL core, tentando 4.3, depois 3.3 e por último 3.3 sem MSAA; ativa o contexto, aplica o vsync e opcionalmente o ícone do editor, carrega as funções do OpenGL e registra as capacidades gráficas. Retorna 0 se teve sucesso ou -1 se falhar; no Android só inicializa o backend gráfico. |
| `void redimension(int ventanaWidthEjeX,int ventanaHeightEjeY)` | Atualiza a largura e a altura armazenadas (também o tamanho em modo janela se não estiver em tela cheia) e define o viewport do backend gráfico para o tamanho completo. |

### `struct Ventana::EstadoVentana`

Snapshot serializável do estado da janela: resolução, posição e tamanho em modo janela, tela cheia, maximizada, vsync e uma flag de validade.

## [`Ventana.cpp`](../../FunshiEngineGL/src/Ventana.cpp)

### Funções livres e internas

| Função | Descrição |
|---|---|
| `std::string directorioEjecutable()` | Retorna a pasta do executável com o separador final (via `GetModuleFileNameA` no Windows ou `/proc/self/exe` no Linux), ou uma string vazia se não for possível determiná-la. |
| `std::string ubicarLogoVentana()` | Busca o arquivo do logo do motor nas pastas `Imagenes/` junto ao executável, em níveis superiores e relativas ao diretório de trabalho. Retorna o primeiro caminho existente ou uma string vazia. |
| `void aplicarIconoVentana(GLFWwindow * window)` | Carrega o logotipo do motor com stb_image e o atribui como ícone da janela GLFW; não faz nada no macOS nem se o logotipo não for encontrado ou não puder ser decodificado. |

## [`main.cpp`](../../FunshiEngineGL/src/main.cpp)

### Funções livres e internas

| Função | Descrição |
|---|---|
| `static int EjecutarMotor(int argc,char * argv[])` | Ponto de entrada do motor: executa `prepararArranque`, cria a `Ventana`, o `GUIManager`, a `GameScene`, a entrada do editor e o gerenciador de projetos, carrega a configuração, resolve o projeto inicial, descobre e carrega os mods e aplica as preferências salvas. Em seguida, encadeia `configurarGUI`, `ejecutarBucle` e `cerrarEditor`; retorna -1 se não for possível criar a janela. |
