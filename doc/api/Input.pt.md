# Referência da API — Input

[Español](Input.md) · [English](Input.en.md) · **Português** · [Русский](Input.ru.md) · [Deutsch](Input.de.md) · [日本語](Input.ja.md)

Entrada do motor: o gerenciador de entrada do editor sobre GLFW (atalhos, navegação e órbita da câmera, captura do cursor) e o módulo de entrada para scripts, independente do GLFW, que registra teclado, mouse, gamepad e controles de toque. Inclui o mapa de ações semânticas de jogo (Input Actions) com bindings combináveis, presets e persistência em JSON.

Cada arquivo de `FunshiEngineGL/src/` aparece com suas classes, structs, uniões e enums; abaixo de cada tipo, uma tabela com todas as suas funções membro. As funções que não pertencem a um tipo (livres, de um namespace ou internas do arquivo) são listadas no final de cada arquivo.

## [`Input/Acciones/MapaAccionesJuego.h`](../../FunshiEngineGL/src/Input/Acciones/MapaAccionesJuego.h)

### `enum TipoAccionJuego`

Tipo de valor que uma ação de jogo produz: `Digital` (ativa ou inativa), `Eje1D` (valor em [-1, 1]) ou `Eje2D` (vetor de dois componentes).

### `enum DispositivoEntrada`

Origem física de um binding de entrada: `Teclado`, `MouseBoton`, `MouseEje`, `GamepadBoton`, `GamepadEje` ou `TactilVirtual`.

### `struct BindingEntrada`

Associação entre uma ação e uma entrada física: dispositivo, código da entrada (por exemplo, `SPACE`, `MOUSE_LEFT`, `LEFT_X`), escala com sinal, componente (0 = X, 1 = Y em eixos 2D) e zona morta.

| Função | Descrição |
|---|---|
| `bool operator ==(const BindingEntrada & otro) const` | Compara dois bindings: são iguais se dispositivo, código e componente coincidem, e se escala e zona morta diferem em menos de 1e-4. |

### `struct AccionJuego`

Ação semântica de jogo: nome, tipo (`TipoAccionJuego`) e lista de bindings que a ativam.

### `struct ValorAccionEvaluada`

Resultado da avaliação de uma ação em um quadro: indicador `activa` e valores `x` e `y`.

### `class MapaAccionesJuego`

Mapa de ações de jogo independente de GLFW e OpenGL: guarda as ações com seus bindings, uma cópia base para restaurar, presets predefinidos (`fps`, `platformer2d`, `topdown`) e persistência em JSON por projeto (`InputActions.json`) e em perfis de usuário. Avalia cada ação combinando os valores de seus bindings a partir de uma fonte de entrada genérica; é usado por `InputScripts`.

| Função | Descrição |
|---|---|
| `const std::vector<AccionJuego> & acciones() const` | Retorna a lista de ações definidas. |
| `bool vacio() const` | Retorna `true` se não houver ações definidas. |
| `void limpiar()` | Remove todas as ações atuais e a cópia base. |
| `AccionJuego * buscar(const std::string & nombre)` | Retorna um ponteiro modificável para a ação com esse nome, ou `nullptr` se não existir. |
| `const AccionJuego * buscar(const std::string & nombre) const` | Retorna um ponteiro constante para a ação com esse nome, ou `nullptr` se não existir. |
| `bool definirAccion(const std::string & nombre,TipoAccionJuego tipo)` | Cria a ação com o nome e o tipo indicados, ou muda o tipo se ela já existir. Retorna `false` se o nome estiver vazio. |
| `bool eliminarAccion(const std::string & nombre)` | Remove a ação com esse nome; retorna `false` se não existia. |
| `bool agregarBinding(const std::string & nombre,const BindingEntrada & binding)` | Adiciona o binding à ação, criando-a como `Digital` se não existir; se ela já tiver um binding igual, não o duplica. Retorna `false` se o nome ou o código forem vazios. |
| `bool eliminarBinding(const std::string & nombre,std::size_t indice)` | Remove o binding na posição `indice` da ação; retorna `false` se a ação não existir ou o índice estiver fora do intervalo. |
| `bool eliminarBindingPorCodigo(const std::string & nombre,DispositivoEntrada disp,const std::string & codigo)` | Remove da ação todos os bindings com o dispositivo e o código indicados; retorna `false` se a ação não existir ou não havia nenhum. |
| `bool reemplazarBindings(const std::string & nombre,const BindingEntrada & binding)` | Substitui todos os bindings da ação pelo binding indicado, criando a ação como `Digital` se não existir. Retorna `false` se o nome ou o código forem vazios. |
| `void fijarComoBase()` | Copia as ações atuais como configuração base para `restablecer`. |
| `bool restablecer()` | Restaura as ações a partir da cópia base; retorna `false` se não houver base salva. |
| `void fijarRutaArchivoBase(const std::string & ruta)` | Salva o caminho do arquivo base de ações do projeto. |
| `const std::string & rutaArchivoBase() const` | Retorna o caminho do arquivo base de ações. |
| `void fijarRutaPerfil(const std::string & ruta)` | Salva o caminho do arquivo de perfil de usuário. |
| `const std::string & rutaPerfil() const` | Retorna o caminho do arquivo de perfil de usuário. |
| `bool aplicarPreset(const std::string & preset)` | Substitui as ações por um conjunto predefinido conforme `preset` (`fps`, `platformer2d`/`plataformas2d`/`2d` ou `topdown`/`top_down`), com bindings de teclado, mouse, gamepad e toque, e o define como base. Retorna `false` se o preset não for reconhecido. |
| `nlohmann::json aJson() const` | Serializa as ações para um objeto JSON com `version` e uma lista `acciones` que inclui nome, tipo e bindings de cada uma. |
| `bool desdeJson(const nlohmann::json & j,bool actualizarBase=false)` | Carrega as ações a partir de um objeto JSON, omitindo entradas sem nome ou bindings sem código e usando valores padrão para campos ausentes; se `actualizarBase` for `true`, também atualiza a base. Retorna `false` se faltar a lista `acciones`. |
| `std::string serializarJson() const` | Retorna as ações serializadas como texto JSON com indentação de 2 espaços. |
| `bool deserializarJson(const std::string & texto,bool actualizarBase=false)` | Interpreta `texto` como JSON e carrega as ações com `desdeJson`; retorna `false` se o texto não for JSON válido ou não tiver o formato esperado. |
| `bool cargarDesdeArchivo(const std::string & ruta,bool esBase=true)` | Lê e carrega as ações a partir do arquivo `ruta`; se `esBase` for `true`, define-as como base e lembra o caminho. Retorna `false` se o arquivo não abrir ou se o conteúdo não for válido. |
| `bool guardarEnArchivo(const std::string & ruta) const` | Escreve as ações em JSON em um arquivo temporário `.tmp` junto a `ruta` e o renomeia para o destino (ou o copia se a renomeação falhar), criando as pastas necessárias. Retorna `false` se o caminho for vazio ou a escrita falhar. |
| `bool guardarPerfil(const std::string & rutaOpcional="") const` | Salva as ações em `rutaOpcional` ou, se for vazio, no caminho do perfil ou no do arquivo base. Retorna `false` se não houver nenhum caminho disponível ou a escrita falhar. |
| `template<typename Fuente> ValorAccionEvaluada evaluar(const AccionJuego & accion,const Fuente & fuente) const` | Avalia uma ação consultando `fuente` sobre o estado de cada binding, aplica zonas mortas (normalizando os eixos de gamepad) e escalas, e acumula por componente. Para `Digital` retorna ativa se algum binding digital estiver ativo; `Eje1D` é limitado a [-1, 1] e `Eje2D` é normalizado se sua magnitude exceder 1. |

### Funções livres e internas

| Função | Descrição |
|---|---|
| `inline std::string aMinusculas(const std::string & texto)` | Retorna uma cópia de `texto` com todos os caracteres convertidos para minúsculas. |
| `inline std::string aMayusculas(const std::string & texto)` | Retorna uma cópia de `texto` com todos os caracteres convertidos para maiúsculas. |
| `inline const char * nombreTipoAccion(TipoAccionJuego tipo)` | Retorna o nome textual do tipo de ação: `digital`, `eje1d` ou `eje2d`. |
| `inline bool tipoAccionDesdeNombre(const std::string & texto,TipoAccionJuego & out)` | Interpreta um nome de tipo de ação sem diferenciar maiúsculas (aceita aliases como `button`, `axis1d` ou `2d`) e o escreve em `out`. Retorna `false` se o nome não for reconhecido. |
| `inline const char * nombreDispositivoEntrada(DispositivoEntrada disp)` | Retorna o nome textual do dispositivo: `teclado`, `mouse_boton`, `mouse_eje`, `gamepad_boton`, `gamepad_eje` ou `tactil_virtual`. |
| `inline bool dispositivoEntradaDesdeNombre(const std::string & texto,DispositivoEntrada & out)` | Interpreta um nome de dispositivo sem diferenciar maiúsculas (aceita aliases em inglês como `keyboard`, `mouse`, `gamepad` ou `touch`) e o escreve em `out`. Retorna `false` se não for reconhecido. |

## [`Input/AtajosEditor.h`](../../FunshiEngineGL/src/Input/AtajosEditor.h)

### Funções livres e internas

| Função | Descrição |
|---|---|
| `inline bool debeGuardar(bool campoDeTextoActivo)` | Indica se o atalho de salvar do editor deve ser executado; retorna sempre `true`, haja ou não um campo de texto ativo. |
| `inline bool cedeAlCampoDeTexto(bool campoDeTextoActivo)` | Indica se os atalhos de desfazer e refazer devem ser cedidos ao campo de texto; retorna `true` quando há um campo de texto ativo. |

## [`Input/EditorInput.h`](../../FunshiEngineGL/src/Input/EditorInput.h)

### `class EditorInput`

Gerenciador da entrada do editor sobre GLFW: traduz eventos de teclado, mouse e roda em ações do editor (atalhos configuráveis, gizmo, desfazer, seleção, simulação), mantém o estado das teclas de movimento da câmera e a navegação com clique direito, órbita e pan, e repassa a entrada aos scripts. Consulta um `IEstadoInterfaz` para saber se o teclado ou o mouse pertencem a um widget; existe uma única instância, para a qual os callbacks estáticos redirecionam.

| Função | Descrição |
|---|---|
| `EditorInput(GameScene * escena,ApplicationStateMachine * maquina,OrquestadorEstadoGUI * orquestador,IEstadoInterfaz * estadoInterfaz=nullptr)` | Guarda a cena, a máquina de estados, o orquestrador e a interface opcional, e registra a instância como destino dos callbacks estáticos. |
| `~EditorInput()` | Anula o ponteiro para a instância global se ele apontar para este objeto. |
| `void registrarCallbacks(GLFWwindow * window)` | Registra na janela GLFW os callbacks estáticos de teclado, posição do cursor, botões do mouse e roda. Deve ser chamado antes de inicializar o backend GLFW do ImGui para que este os encadeie. |
| `void aplicarMovimiento(float deltaTime)` | Registra o estado de captura do teclado e, se o editor estiver fora do modo jogo, sem captura de teclado, sem órbita e com a interface oculta ou o clique direito mantido, move a câmera do viewport conforme as teclas ativas. Combina as direções em um vetor normalizado (em 2D, frente e trás movem em Y) e o escala por `deltaTime` e pela sensibilidade de movimento. |
| `void aplicarModoCursor(GLFWwindow * window)` | Calcula se o cursor deve ser ocultado (scripts que o bloqueiam no jogo, navegação com clique direito ou cursor livre com a interface oculta) e aplica `GLFW_CURSOR_DISABLED` ou `GLFW_CURSOR_NORMAL`; ao mudar de modo, descarta os deltas acumulados. No jogo, também lê o gamepad 1 e o repassa aos scripts. |
| `void descartarDeltaLook()` | Marca o próximo evento de mouse como inicial para que não gere deslocamento da visão. |
| `void setAccionGuardar(std::function<void ()> accion)` | Armazena a função executada com o atalho de salvar o projeto. |
| `void setEnEspacioEscena(std::function<bool ()> consulta)` | Armazena a função que indica se o editor se encontra no espaço de trabalho Cena; sem ela, assume-se que sim. |
| `void setModoSoloJuego(bool activo)` | Ativa ou desativa o modo somente jogo, no qual todos os atalhos do editor são ignorados e as teclas são repassadas apenas aos scripts. |
| `bool esModoSoloJuego() const` | Retorna `true` se o modo somente jogo estiver ativo. |
| `void setMapaAtajos(const MapaAtajosEditor & mapa)` | Substitui o mapa de atalhos do editor e solta todas as teclas de movimento da câmera. |
| `const MapaAtajosEditor & getMapaAtajos() const` | Retorna o mapa de atalhos do editor em uso. |
| `void deshacer()` | Desfaz o último comando do editor e mostra na barra de status o que foi desfeito ou que não havia nada para desfazer; não faz nada no modo de jogo. |
| `void rehacer()` | Refaz o último comando desfeito e mostra na barra de status o que foi refeito ou que não havia nada para refazer; não faz nada no modo de jogo. |
| `void eliminarSeleccion()` | Apaga a seleção por meio de comandos desfazíveis: com o pincel de tilemap ativo e células selecionadas, apaga esses tiles; caso contrário, remove os objetos selecionados sem seus descendentes (agrupados em um `ComandoAgrupado` se forem vários) e avisa na barra de status. Não faz nada no modo de jogo. |
| `void seleccionarAnterior()` | Seleciona o objeto visível anterior ao selecionado na árvore de hierarquia; não faz nada no modo de jogo. |
| `void seleccionarTodo()` | Seleciona todos os objetos visíveis da árvore de hierarquia exceto a raiz; não faz nada no modo de jogo. |
| `EstadoOrbita estadoOrbita() const` | Retorna um `EstadoOrbita` com a órbita ativa, o raio atual e os raios mínimo e máximo de `CameraComponent`. |
| `static void teclado_callback(GLFWwindow * window,int key,int scancode,int action,int mods)` | Callback estático de teclado do GLFW: repassa o evento a `onKey` da instância ativa, se existir. |
| `static void mouse_callback(GLFWwindow * window,double xpos,double ypos)` | Callback estático de posição do cursor do GLFW: encaminha o evento para `onMouse` da instância ativa. |
| `static void mouse_button_callback(GLFWwindow * window,int button,int action,int mods)` | Callback estático de botões do mouse do GLFW: encaminha o evento para `onMouseButton` da instância ativa. |
| `static void scroll_callback(GLFWwindow * window,double xoffset,double yoffset)` | Callback estático da roda do mouse do GLFW: repassa o evento a `onScroll` da instância ativa. |
| `void onKey(GLFWwindow * window,int key,int scancode,int action,int mods)` | Processa uma tecla: encaminha-a aos scripts e, fora do modo somente jogo, resolve de acordo com o mapa de atalhos Escape, cursor livre, salvar, desfazer, refazer, excluir, selecionar, teclas de simulação, guias de eixo, alternar interface e operação ou espaço do gizmo. Também registra as teclas de movimento da câmera e ajusta o raio de órbita com frente e trás. |
| `void onMouseButton(GLFWwindow * window,int button,int action,int mods)` | Processa um botão do mouse: no jogo, Ctrl mais clique direito libera o cursor; encaminha o botão aos scripts se ele não ficar sobre a interface nativa; com o botão esquerdo no modo pan, inicia o pan ou, se não houve arraste, solicita seleção por clique; com o direito, inicia órbita ou navegação e, ao soltar sem arraste, abre o menu de contexto do viewport. |
| `void onMouse(GLFWwindow * window,double xpos,double ypos)` | Processa o movimento do cursor: encaminha-o aos scripts no jogo ou com o cursor capturado, calcula o delta em relação à posição anterior e, de acordo com o estado, faz pan do plano de visão, orbita a câmera ou atualiza seu yaw e pitch; em projetos 2D, não rotaciona a câmera. |
| `void onScroll(GLFWwindow * window,double xoffset,double yoffset)` | Processa a roda do mouse no espaço Cena fora do modo jogo: em 2D, aplica zoom ortográfico com `Zoom2D` e, durante a órbita, altera o raio em 1 % por passo e desloca a câmera sobre a reta do raio. |
| `bool dentroDelEditor() const` | Retorna `true` se as teclas do editor devem atuar, segundo o orquestrador; sem orquestrador, se a máquina de estados estiver em edição. |
| `bool modoJuegoActivo() const` | Retorna `true` se o orquestrador indicar que o modo jogo fica ativo. |
| `bool enEspacioEscena() const` | Retorna o resultado da consulta de espaço Cena, ou `true` se nenhuma tiver sido configurada. |
| `void limpiarMovimientoCamara()` | Marca como soltas as seis teclas de movimento da câmera. |
| `void limpiarNavegacionTransitoria()` | Cancela a navegação em andamento: cursor livre, clique direito, órbita e pan esquerdo, solta as teclas de movimento e descarta o delta de visão. |
| `bool capturaTeclado() const` | Retorna `true` se a interface injetada detiver o teclado; sem interface, retorna `false`. |
| `bool capturaMouse() const` | Retorna `true` se a interface injetada detiver o mouse; sem interface, retorna `false`. |
| `std::string motivoCaptura() const` | Retorna o motivo da captura de teclado informado pela interface, ou `sin captura` se não houver interface. |
| `void trazarCapturaDeTeclado() const` | Escreve na saída padrão o estado de captura de teclado, seu motivo e o estado da aplicação quando mudam; as alterações de motivo sem alteração de captura são registradas no máximo a cada 0,25 s. |

## [`Input/EditorInput.cpp`](../../FunshiEngineGL/src/Input/EditorInput.cpp)

### Funções livres e internas

| Função | Descrição |
|---|---|
| `std::string nombreDeEstado(const ApplicationStateMachine * appState)` | Retorna um nome legível do estado da máquina de aplicação (`menu`, `edicion`, `depuracion`, `juego` ou `salida`), ou `desconocido` se o ponteiro for nulo; usado nos rastros de captura de teclado. |

## [`Input/EditorInputDetalle.h`](../../FunshiEngineGL/src/Input/EditorInputDetalle.h)

### Funções livres e internas

| Função | Descrição |
|---|---|
| `void trazarTeclaDescartada(const char * tecla,const std::string & motivo)` | Escreve na saída padrão que a tecla indicada foi descartada e o motivo. |

## [`Input/EstadoOrbita.h`](../../FunshiEngineGL/src/Input/EstadoOrbita.h)

### `struct EstadoOrbita`

Dados da órbita da câmera do editor que o input entrega à GUI: se ela se encontra ativa, o raio atual e os raios mínimo e máximo permitidos.

## [`Input/IEstadoInterfaz.h`](../../FunshiEngineGL/src/Input/IEstadoInterfaz.h)

### `class IEstadoInterfaz`

Interface que expõe aos módulos de entrada se a interface gráfica detém o teclado ou o mouse (campo de texto em edição, popup modal ou widget com foco) e o motivo da captura. Permite a `EditorInput` decidir sem depender da biblioteca de GUI.

| Função | Descrição |
|---|---|
| `virtual ~IEstadoInterfaz() = default` | Destrutor virtual padrão. |
| `virtual bool capturaTeclado() const = 0` | Método virtual puro que retorna `true` se a tecla pertencer a um widget da interface e não ao editor. |
| `virtual bool capturaMouse() const = 0` | Método virtual puro que retorna `true` se o clique ou a roda pertencerem a um widget da interface. |
| `virtual std::string motivoCapturaTeclado() const = 0` | Método virtual puro que retorna um motivo legível da captura de teclado para o log, ou `sin captura` se não houver. |

## [`Input/InputScripts.h`](../../FunshiEngineGL/src/Input/InputScripts.h)

### `class InputScripts`

Estado de entrada consultável a partir dos scripts do jogo, sem dependência de GLFW em sua interface: teclas, botões do mouse e seu delta de movimento, gamepad padrão de 15 botões e 6 eixos, controles de toque virtuais e toques físicos. Detecta bordas de pressionamento e liberação por quadro, suporta ações simuladas e avalia as ações semânticas de seu `MapaAccionesJuego`.

| Função | Descrição |
|---|---|
| `void onKey(int key,int action)` | Registra um evento de tecla com código GLFW: com `action` 1, marca a tecla como mantida pressionada e, se não estava, a borda de pressionamento e a última tecla pressionada; com 0, solta-a e marca a borda de liberação. Ignora códigos negativos. |
| `void onMouseMove(double x,double y)` | Acumula o delta do mouse em relação à posição anterior. A primeira posição após inicializar, ou enquanto restarem quadros a ignorar, é guardada apenas como referência. |
| `void inyectarDeltaMouse(float dx,float dy)` | Soma `dx` e `dy` ao delta acumulado do mouse sem passar pela posição do cursor. |
| `void onMouseButton(int button,int action)` | Registra um evento de botão do mouse (0 esquerdo, 1 direito, 2 do meio): atualiza o estado mantido e as bordas e guarda o nome como última tecla pressionada. Ignora botões fora do intervalo. |
| `void actualizarGamepad(const unsigned char * botones,int numBotones,const float * ejes,int numEjes)` | Atualiza o estado do gamepad a partir de um snapshot de até 15 botões e 6 eixos, calculando as bordas dos botões e guardando como última tecla o botão recém-pressionado com o prefixo `GP_`. |
| `void inyectarTactilVirtual(const std::string & id,float valor)` | Define o valor de um controle de toque virtual; um valor 0 o remove. Se passar de 0 para outro valor, registra o identificador como última tecla pressionada. |
| `void limpiarTactilVirtual()` | Remove todos os valores de controles de toque virtuais. |
| `void onToque(int pointerId,int accion,float x,float y)` | Registra um evento de ponteiro de toque (0 pressionar, 1 mover, 2 soltar, 3 cancelar) na lista de toques ativos; um toque pressionado e solto no mesmo quadro é preservado até `avanzarFrame`. |
| `const std::vector<ToqueUI> & toquesActivos() const` | Retorna a lista de toques físicos ativos. |
| `void inyectarAccionSimulada(const std::string & nombre,bool activa,float valorX=1.0f,float valorY=0.0f)` | Injeta o valor de uma ação semântica que tem prioridade sobre os bindings enquanto fica ativa; se `activa` for `false` e ambos os valores forem 0, remove-a. |
| `void limpiarAccionesSimuladas()` | Remove todas as ações simuladas. |
| `void descartarDeltaMouse()` | Anula o delta acumulado do mouse e faz com que a próxima posição seja tomada apenas como referência. |
| `void avanzarFrame()` | Fecha o quadro: guarda o estado ativo de cada ação para detectar bordas no seguinte, apaga as bordas de teclas, mouse e gamepad, remove os toques soltos, zera o delta do mouse e a última tecla pressionada. Deve ser chamada uma vez por quadro de jogo. |
| `bool sostiene(const std::string & tecla) const` | Retorna `true` se a tecla com esse nome permanecer pressionada; `false` se o nome não existir. |
| `bool presionada(const std::string & tecla) const` | Retorna `true` se a tecla com esse nome foi pressionada neste quadro. |
| `bool soltada(const std::string & tecla) const` | Retorna `true` se a tecla com esse nome foi solta neste quadro. |
| `bool botonMouseSostiene(int boton) const` | Retorna `true` se o botão do mouse permanecer pressionado; `false` se o índice estiver fora do intervalo. |
| `bool botonMousePresionado(int boton) const` | Retorna `true` se o botão do mouse foi pressionado neste quadro. |
| `bool botonMouseSoltado(int boton) const` | Retorna `true` se o botão do mouse foi solto neste quadro. |
| `float deltaMouseX() const` | Retorna o deslocamento horizontal do mouse acumulado no quadro. |
| `float deltaMouseY() const` | Retorna o deslocamento vertical do mouse acumulado no quadro. |
| `bool gamepadBotonSostiene(const std::string & nombre) const` | Retorna `true` se o botão do gamepad com esse nome (aceita prefixo `GP_` e aliases como `RB`, `LB`, `L3`, `R3`) estiver pressionado. |
| `float gamepadEje(const std::string & nombre) const` | Retorna o valor do eixo do gamepad com esse nome (aceita prefixo `GP_` e aliases como `LX`, `RY`, `LT`, `RT`), ou 0 se não for reconhecido. |
| `float tactilVirtual(const std::string & id) const` | Retorna o valor do controle de toque virtual, ou 0 se não tiver valor. |
| `const std::string & ultimaTeclaPresionada() const` | Retorna o nome da última tecla, botão ou controle pressionado no quadro atual, ou uma string vazia. |
| `MapaAccionesJuego & mapaAcciones()` | Retorna o mapa de ações do projeto para modificá-lo. |
| `const MapaAccionesJuego & mapaAcciones() const` | Retorna o mapa de ações do projeto em modo somente leitura. |
| `bool accionActiva(const std::string & nombre) const` | Retorna `true` se a ação estiver ativa neste quadro. |
| `bool accionPresionada(const std::string & nombre) const` | Retorna `true` se a ação passou a ficar ativa neste quadro em relação ao anterior. |
| `bool accionSoltada(const std::string & nombre) const` | Retorna `true` se a ação deixou de ficar ativa neste quadro em relação ao anterior. |
| `float accionValor(const std::string & nombre) const` | Retorna o valor X da ação (1 ou 0 para digitais, valor do eixo para `Eje1D`). |
| `void accionEje2D(const std::string & nombre,float & outX,float & outY) const` | Escreve em `outX` e `outY` os componentes do valor da ação. |
| `void fijarCursorBloqueado(bool bloqueado)` | Registra se os scripts solicitam capturar o cursor; ao ativá-lo, descarta o delta acumulado e ignora o movimento dos 3 quadros seguintes. |
| `bool cursorBloqueado() const` | Retorna `true` se os scripts solicitaram capturar o cursor. |
| `static int codigoDe(const std::string & tecla)` | Retorna o código de tecla GLFW para um nome de tecla (um dígito isolado também é aceito), ou -1 se o nome não existir. |
| `static std::string nombreDe(int codigo)` | Retorna o nome de tecla correspondente a um código GLFW, ou uma string vazia se ele não constar na tabela. |
| `void reset()` | Restaura o estado transitório completo (teclas, botões, eixos, toques, contatos, ações simuladas, bordas, cursor e deltas), preservando o mapa de ações. |
| `ValorAccionEvaluada evaluarAccionInterna(const std::string & nombre) const` | Avalia uma ação por nome: se houver uma ação simulada ativa, retorna seu valor; caso contrário, procura-a no mapa e a avalia com um adaptador sobre o estado atual. Retorna um valor inativo se a ação não existir. |
| `static int indiceMouseBoton(const std::string & codigo)` | Converte um código de botão do mouse (`MOUSE_LEFT`, `LEFT`, `0`, `MOUSE_<n>` etc.) em seu índice, ou -1 se não for válido. |
| `static int indiceGamepadBoton(const std::string & codigo)` | Converte um nome de botão de gamepad, com prefixo `GP_` e aliases opcionais, em seu índice de 0 a 14, ou -1 se não for reconhecido. |
| `static int indiceGamepadEje(const std::string & codigo)` | Converte um nome de eixo de gamepad, com prefixo `GP_` e aliases opcionais, em seu índice de 0 a 5, ou -1 se não for reconhecido. |

### `struct InputScripts::ToqueUI`

Toque físico ativo para a interface: identificador do ponteiro, posição e se é mantido, se foi pressionado neste quadro ou se foi solto neste quadro.

### `struct InputScripts::EstadoBoton`

Estado de um botão ou tecla: se permanece pressionado e se neste quadro teve borda de pressionamento ou de liberação.

### `struct InputScripts::AccionSimulada`

Valor injetado de uma ação simulada: se ela se encontra ativa e seus componentes X e Y.

## [`Input/InputScripts.cpp`](../../FunshiEngineGL/src/Input/InputScripts.cpp)

### `struct InputScripts::evaluarAccionInterna::FuenteInput`

Adaptador local de `evaluarAccionInterna` que expõe o estado de um `InputScripts` com a interface de fonte esperada por `MapaAccionesJuego::evaluar`: teclas, botões e eixos de mouse e gamepad e controles de toque virtuais.

| Função | Descrição |
|---|---|
| `bool teclaActiva(const std::string & codigo) const` | Retorna se a tecla com esse nome permanece pressionada. |
| `bool mouseBotonActivo(const std::string & codigo) const` | Retorna se o botão do mouse indicado pelo código fica mantido pressionado. |
| `float mouseEjeValor(const std::string & codigo) const` | Retorna o delta horizontal do mouse para `MOUSE_X`, `DELTA_X` ou `X`, o vertical para `MOUSE_Y`, `DELTA_Y` ou `Y`, e 0 para qualquer outro código. |
| `bool gamepadBotonActivo(const std::string & codigo) const` | Retorna se o botão do gamepad com esse nome se encontra pressionado. |
| `float gamepadEjeValor(const std::string & codigo) const` | Retorna o valor do eixo do gamepad com esse nome. |
| `float tactilVirtualValor(const std::string & codigo) const` | Retorna o valor do controle de toque virtual com esse identificador. |

### Funções livres e internas

| Função | Descrição |
|---|---|
| `const std::unordered_map<std::string,int> & tablaTeclas()` | Retorna a tabela estática que associa nomes de teclas (letras, `SPACE`, setas, teclas de função, teclado numérico, modificadores e dígitos `D0` a `D9`) aos seus códigos de tecla do GLFW. |
| `const std::unordered_map<int,std::string> & tablaCodigosATecla()` | Retorna a tabela estática inversa de `tablaTeclas`, de código de tecla para nome, construída na primeira vez que é usada. |
| `std::string normalizarCodigo(const std::string & codigo)` | Retorna uma cópia do código com todos os caracteres em maiúsculas. |
| `std::string nombreBotonMouse(int button)` | Retorna o nome de um botão do mouse: `MOUSE_LEFT`, `MOUSE_RIGHT`, `MOUSE_MIDDLE` ou `MOUSE_<n>` para os demais. |
