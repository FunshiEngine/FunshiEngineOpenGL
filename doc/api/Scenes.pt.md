# Referência da API — Scenes

[Español](Scenes.md) · [English](Scenes.en.md) · **Português** · [Русский](Scenes.ru.md) · [Deutsch](Scenes.de.md) · [日本語](Scenes.ja.md)

Cena de jogo e edição do motor. `GameScene` possui o registro de objetos, a física, os assets, os shaders, o renderer, o áudio, a entrada de scripts e as partículas, avança a simulação no modo play, gerencia as trocas de cena e os objetos persistentes, salva e restaura o estado anterior à simulação e desenha a cena e as janelas do editor; `VigilanteEscenaExterna` detecta alterações em disco feitas por outros processos.

Cada arquivo de `FunshiEngineGL/src/` aparece com suas classes, structs, uniões e enums; abaixo de cada tipo, uma tabela com todas as suas funções membro. As funções que não pertencem a um tipo (livres, de um namespace ou internas do arquivo) são listadas no final de cada arquivo.

## Arquivos da raiz de `Scenes/`

### [`Scenes/GameScene.h`](../../FunshiEngineGL/src/Scenes/GameScene.h)

#### `class GameScene`

Cena do motor usada pelo editor e pelo jogo exportado (sem `GUIManager`). Possui o `SceneRegistry`, a física, os gerenciadores de assets, texturas, materiais e shaders, o `SceneRenderer`, o `EditorController`, a serialização, o áudio, a entrada de scripts, as partículas, as câmeras e a interface do jogo; avança a simulação em `update`, desenha cada frame em `gameScene` e, no editor, mostra o painel da cena, o gizmo e as janelas auxiliares.

| Função | Descrição |
|---|---|
| `void asegurarGrilla()` | Em projetos em que cabe criar a grade (3D), cria sob a raiz um objeto simples chamado `Grilla` com um `Transform` em y = -0.5 e um componente `Grid` se a cena ainda não tiver um objeto com esse nome. |
| `void configurarResolverObjetosScripts()` | Instala em `ReflejoScripts` o resolvedor de objetos por nome e o de componentes, que resolve `InterfaceComponent` e `Canvas` de um objeto por nome e obtém o nome do objeto dono de um componente. |
| `void configurarResolverObjetosEditor()` | Instala os mesmos resolvedores de objetos e componentes que no modo play para usá-los no editor (serialização e arraste de objetos para campos de scripts). |
| `void sincronizarAudioPlay(bool entrarEnPlay,bool conservarMusica=false)` | Injeta o motor de áudio nos `AudioSource` e `Musica` da cena; ao entrar em play reproduz os de reprodução automática (sem cortar a mesma lista de música se `conservarMusica`) e, ao sair, interrompe-os, interrompendo além disso toda a música e restaurando volumes, a menos que a música seja preservada. |
| `void recargarEscenaDesdeDisco()` | Carrega novamente a cena atual do disco liberando antes os objetos, malhas e texturas sem uso, e restaura a seleção e os nós abertos da árvore; não faz nada se o arquivo da cena não existir. Informa a recarga na barra de status. |
| `void limpiarDirtyEscena()` | Remove a marca de modificado da raiz e de todos os objetos da cena. |
| `bool guardarSnapshotSimulacion()` | Salva a cena em memória (índice e um binário FOB2 por objeto, com os mesmos bytes que o salvamento em disco e reatribuindo os ids 0 da cena viva) para restaurá-la ao parar ou reiniciar a simulação ou ao voltar à cena inicial, e memoriza a câmera ativa. Valida o snapshot uma vez ao salvá-lo. Retorna `false` se não conseguiu criar um snapshot válido. |
| `bool snapshotSimulacionDisponible() const` | Indica se há em memória um snapshot de simulação válido. |
| `bool restaurarSnapshotSimulacion()` | Valida o snapshot com `snapshotSimulacionDisponible` e o restaura com `restaurarSnapshotSimulacionValidado`. Retorna `false` se não houver snapshot válido. |
| `bool restaurarSnapshotSimulacionValidado()` | Carrega a cena a partir do snapshot de simulação sem validá-lo novamente, limpando a interface do jogo, as ferramentas de canvas e os caches do renderer, prepara a cena com a câmera ativa salva e preserva a seleção e os nós abertos da árvore. É usada pelo reset, que valida o snapshot antes de parar os scripts. Retorna `false` se não houver serializador. |
| `void eliminarSnapshotSimulacion()` | Libera o snapshot de simulação em memória, se existir. |
| `void conectarEscenasScript()` | Configura quais cenas estão disponíveis e publica para os scripts os serviços de cenas (solicitar mudança por nome ou índice, recarregar, consultar a atual, levar ou manter objetos entre cenas); também permite que o servidor de rede solicite mudanças de cena. |
| `void inicializarSimulacionEscena(bool porCambioEscena)` | Prepara a simulação ao entrar em play ou após uma troca de cena: em um início de play guarda a marca de desfazer e o estado de alterações, inicia o catálogo de cenas e cria o snapshot (apenas no editor); depois sincroniza os corpos rígidos com seus objetos, inicia o áudio, injeta os serviços de scripts e enfileira o carregamento de scripts. Os corpos saem da vista de `RigidBody` do registro. |
| `void ejecutarInicioScriptsEscena()` | Chama `iniciarSiNecesario` em cada script dos objetos ativos, resolvendo cada objeto por handle para tolerar criações e remoções durante o percurso. Os objetos saem da vista de `Script` do registro; seus handles são copiados antes de chamar os scripts. |
| `void sincronizarScriptsActivosEscena()` | Chama `sincronizarEstadoActivo` em cada script de todos os objetos (ativos ou não) para emitir `onEnable` e `onDisable` conforme seu estado, resolvendo cada objeto por handle. Os objetos saem da vista de `Script` do registro; seus handles são copiados antes de chamar os scripts. |
| `void aplicarCambioEscenaPendiente()` | Aplica a troca de cena solicitada por um script: avisa o descarregamento, extrai as subárvores persistentes ou a levar, para os scripts da cena que sai, carrega a de destino (a partir do snapshot se for a inicial), remove duplicatas de persistentes únicos, restaura as subárvores transferidas e inicia a nova cena com seus scripts. |
| `void avisarEscenaCargadaSiCorresponde()` | Se o aviso de carregamento estiver marcado e não restar nada a compilar, emite aos scripts o aviso e o evento de cena carregada e libera as mensagens de rede retidas durante o carregamento. |
| `bool cargarEscenaJuego(const CatalogoEscenasJuego::Escena & escena)` | Carrega uma cena do catálogo a partir de seus arquivos e de seu manifesto de assets, prepara-a com sua câmera ativa e libera malhas e texturas sem uso. Retorna `false` se não houver serializador ou se o arquivo da cena não existir. |
| `void prepararEscenaCargadaJuego(int camaraActivaId,bool preservarEstado=false)` | Registra os corpos rígidos da cena carregada, remove os inspetores, volta a vincular a árvore de objetos (preservando seu estado se `preservarEstado`) sem seleção, reinicia o cache e o contador de câmeras e ativa a câmera com o id fornecido. |
| `bool llevarObjetoAEscena(GameObject * objeto)` | Marca o objeto para transferi-lo para a próxima cena. Retorna `false` fora do play, se for a raiz ou se não pertencer à cena. |
| `bool mantenerObjetoEntreEscenas(GameObject * objeto,bool mantener)` | Adiciona ou remove o objeto da lista de persistentes entre cenas; ao removê-lo, também o tira dos persistentes únicos. Retorna `false` fora do play, se for a raiz ou se não pertencer à cena. |
| `bool mantenerObjetoUnicoEntreEscenas(GameObject * objeto,const std::string & clave,bool reemplazarCopiasPorNombre=false)` | Registra o objeto como persistente único com a chave fornecida. Se já houver outro objeto vivo com essa chave, desativa este, solicita sua destruição e retorna `false`; também retorna `false` fora do play, com chave vazia ou se o objeto não for válido. |
| `bool esObjetoPersistente(const GameObject * objeto) const` | Indica se o objeto está marcado como persistente entre cenas durante o play: alguma marca guarda esse endereço e seu handle ainda resolve para ele. Não desreferencia o ponteiro recebido. |
| `void pintarPanelSceneView()` | Desenha a janela do painel de cena do editor com a barra de controles, a textura da renderização (ou a moldura do simulador de telefone) e o overlay de estatísticas, e guarda seu retângulo e se o mouse se encontra sobre ela. Não desenha nada no modo jogo ou com a GUI oculta. |
| `void pintarViewportsGUI()` | Desenha uma janela para cada pré-visualização de câmera com sua textura invertida verticalmente e aceita soltar arquivos sobre ela para criar o objeto correspondente. |
| `void pintarInterfacesJuego()` | Desenha a moldura do simulador de telefone no play quando ele fica ativo e o HUD web da interface de jogo, que recebe entrada se o ImGui não capturar o mouse. |
| `void actualizarInterfazNativa()` | Atualiza o estado dos widgets da interface nativa com a câmera ativa e a entrada de scripts, antes que os scripts do frame sejam executados. |
| `void pintarInterfazNativa()` | Desenha a interface nativa (canvas de tela) da cena. |
| `VistaEscena vistaEscenaEditor(bool usarPanelSceneView) const` | Retorna a vista de cena do editor: o retângulo do painel de cena e se o mouse se encontra sobre ele, ou a janela completa e se o ImGui não captura o mouse. |
| `PantallaCanvasEditor pantallaCanvasEditor() const` | Retorna a tela fixa do simulador de telefone (posição, escala e resolução) quando ele fica ativo no editor, ou uma tela não fixa nos demais casos. |
| `bool interfazNativaHabilitada() const` | Indica se a interface nativa fica habilitada: no jogo exportado ou no modo jogo. |
| `void pintarVistaInterfaz()` | Desenha a janela de pré-visualização da interface do editor para o objeto selecionado. |
| `void pintarMenuContextualViewport()` | Desenha o menu de contexto do viewport com as ações de criar um objeto simples e adicionar uma câmera. |
| `void encolarScriptsIniciales()` | Enfileira no compilador de scripts os scripts da cena ao iniciar a simulação. |
| `void procesarColaCompilacion()` | Avança a fila de compilação e carregamento de scripts da cena. |
| `void limpiarColaCompilacion()` | Esvazia a fila de compilação de scripts da cena. |
| `GameScene(GUIManager * managerGUI,Rendering::Backend::IRenderBackend & backend)` | Constrói a cena com todos os seus subsistemas sobre o backend dado; com `GUIManager`, também cria o gizmo, a pré-visualização de materiais e o rastreador de alterações e vincula a GUI do editor. Garante a grade e instala os resolvedores de scripts. |
| `~GameScene()` | Desvincula a GUI e o compilador, remove os resolvedores de scripts, apaga o snapshot, libera os recursos do renderer e da interface do jogo e esvazia a cena. |
| `ListaDE<GameObject * > * getGameObjectsScene()` | Atualiza a vista de objetos do registro e retorna a lista de `GameObject` da cena. |
| `void saveScene(const std::string & filename)` | Salva a cena com o prefixo dado, limpa as marcas de modificado, regenera o manifesto de assets `SceneAssets.json` e registra o salvamento no rastreador de alterações. |
| `bool isStart()` | Indica se a simulação se encontra em andamento (modo play). |
| `void setStart(bool activo)` | Define se a simulação se encontra em andamento; isso é decidido pela máquina de estados no início de cada frame. |
| `void setModoJuego(bool juego)` | Define se a cena se encontra em modo de jogo (sem GUI do editor) ou em depuração. |
| `void solicitarResetSimulacion()` | Solicita restaurar a simulação ao seu estado inicial no próximo `update` se ela estiver em andamento. |
| `void cerrarSimulacionAntesDeGuardar()` | Termina a simulação antes de salvar: se estava em execução, executa um `update` de parada que restaura o estado anterior; caso contrário, apenas apaga o snapshot. |
| `void limpiarRuntimeSimulacion(bool finPartida=true)` | Para os scripts (`detener`), esvazia a fila de compilação, para o áudio e desconecta os serviços de scripts; com `finPartida`, também espera os salvamentos, cancela as tarefas, apaga os persistentes, desconecta a rede e limpa os dados da partida e os ouvintes de eventos. |
| `bool isSimulacionPausada() const` | Indica se a simulação se encontra em pausa. |
| `void setSimulacionPausada(bool pausada)` | Pausa ou retoma a simulação sem sair do play. |
| `void loadScene(const std::string & pathTxt,const std::string & semiPath)` | Carrega a cena a partir do índice e do diretório de binários: deduz o diretório `Memory` do projeto, aplica o manifesto de assets, registra os corpos rígidos, no editor garante a grade e repara caminhos inexistentes (salvando se houve), libera recursos sem uso e registra o carregamento no rastreador de alterações. |
| `bool tieneCambiosSinGuardar() const` | Indica se o rastreador de alterações marca a cena com alterações não salvas. |
| `void limpiarDeshacer()` | Esvazia o histórico de desfazer do editor e reinicia o tamanho registrado no rastreador de alterações. |
| `static bool validarIndiceSnapshot(const std::string & indicePath,const std::string & directorioScene)` | Valida um índice de snapshot: o arquivo não vazio deve listar pelo menos um objeto e cada nome listado (sem marcadores nem comentários) deve ser um arquivo não vazio em `directorioScene`. |
| `void fijarFuenteEscenas(std::function<CatalogoEscenasJuego::Catalogo ()> fuente)` | Define a função que fornece o catálogo de cenas do jogo ao entrar no play. |
| `bool solicitarCambioEscena(const std::string & nombreOId)` | Solicita a troca para a cena com esse nome ou id; a troca é aplicada ao final do `update`. Retorna `false` fora do play ou se a cena não estiver disponível. |
| `const std::string & escenaJuegoActual() const` | Retorna o id da cena do jogo atual. |
| `void configurarProyecto(const std::string & nombreProyecto)` | Configura o projeto ativo: define seu nome, cria seu diretório `Memory`, carrega dali as ações de entrada e a configuração de desempenho e associa a janela do Git ao projeto. |
| `AudioEngine * getAudioEngine() const` | Retorna o motor de áudio da cena. |
| `void GUI()` | Desenha a GUI do editor: árvore de objetos, inspetor, painel da cena, pré-visualizações, janelas auxiliares, barra de status, painel de cenas, barra de menu, terminal, editor de texto e oficina de efeitos, com transparência conforme a visibilidade do editor. Não faz nada sem `GUIManager`. |
| `void pintarVentanaCamaras()` | Desenha a janela de câmeras com a lista de câmeras da cena para escolher a ativa, ativar sua pré-visualização ou excluí-las, e um botão para criar uma câmera na visão ativa. |
| `void pintarVentanaAccionesJuego()` | Desenha a janela de edição das ações de entrada do jogo. |
| `void pintarVentanaRendimiento()` | Desenha a janela de interruptores de desempenho, que salva no arquivo do projeto. |
| `void pintarVentanaGit()` | Desenha a janela de controle de versão, bloqueada enquanto a simulação roda. |
| `void solicitarMenuContextualViewport(float x,float y)` | Solicita abrir o menu de contexto do viewport na posição dada; é ignorado no modo de jogo. |
| `void update(float deltaTime)` | Avança um frame: música, rastreamento de alterações externas, interface nativa e partículas; gerencia o reinício e as transições de entrada e saída do play (restaurando o snapshot); e no play sem pausa nem gizmo ativo avança a física, notifica contatos e colisões, processa tarefas, atualiza os objetos e aplica adições, remoções e trocas de cena solicitadas por scripts. Antes de emitir as partículas calcula os transforms globais em pré-ordem com `SceneRegistry::actualizarTransformsGlobales`. |
| `void emitirParticulas(float deltaTime)` | Faz cada `EmisorParticulas` ativo emitir a partir de sua posição e rotação globais, reduzindo a emissão pela distância à câmera do último quadro, se configurado. Não faz nada com `deltaTime` não positivo. Percorre a vista de `EmisorParticulas` do registro. |
| `void registrarTeclaScript(int key,int action)` | Registra um evento de teclado na entrada de scripts e na interface do jogo. |
| `void registrarMouseScript(double x,double y)` | Registra o movimento do mouse na entrada de scripts. |
| `void registrarBotonMouseScript(int button,int action)` | Registra um evento de botão do mouse na entrada de scripts. |
| `void registrarGamepadScript(const unsigned char * botones,int numBotones,const float * ejes,int numEjes)` | Atualiza o estado dos botões e eixos do gamepad na entrada de scripts. |
| `void descartarDeltaMouseScript()` | Descarta o deslocamento acumulado do mouse na entrada de scripts. |
| `InputScripts & getInputScripts()` | Retorna a entrada de scripts da cena. |
| `const InputScripts & getInputScripts() const` | Retorna a entrada de scripts da cena como referência constante. |
| `bool cargarAccionesJuego(const std::string & rutaArchivo,bool esBase=true)` | Carrega ações de entrada a partir do arquivo, como base ou como perfil do jogador. Retorna `true` se teve sucesso. |
| `bool guardarAccionesJuego() const` | Salva o perfil de ações de entrada. Retorna `true` se teve sucesso. |
| `bool cursorBloqueadoPorScripts() const` | Indica se os scripts bloquearam o cursor. |
| `bool ratonSobreInterfazNativa() const` | Indica se o mouse se encontra sobre um widget da interface nativa. |
| `bool resolverCentroWidgetCanvas(const std::string & nombreWidget,float & outX,float & outY)` | Busca pelo nome um widget visível nos canvas de tela, começando pelo último, e escreve seu centro em coordenadas de janela (considerando o simulador de telefone). Retorna `false` se não o encontrar. |
| `void actualizarCanvas3D(const EntradaUI & entrada,Vec2UI raton,float anchoVista,float altoVista,bool capturado)` | Atualiza a interação dos canvas 3D com a entrada de UI, a posição do mouse e o tamanho da vista, usando a câmera ativa. |
| `void gameScene()` | Desenha o frame: coleta as luzes, monta o `FrameContext`, decide o destino (painel, tela cheia ou transição entre ambos), atualiza o ouvinte de áudio, renderiza a cena, processa as ferramentas de tilemap, terreno e canvas, a seleção, a GUI, o arraste de arquivos, as interfaces de jogo, a tela de carregamento e o gizmo. Antes de coletar as luzes calcula os transforms globais em pré-ordem com `SceneRegistry::actualizarTransformsGlobales`. |
| `void setGizmoOperation(OperacionGizmo operation)` | Define a operação do gizmo (transladar, rotacionar ou escalar). |
| `void setProveedorAtajos(std::function<const MapaAtajosEditor * ()> proveedor)` | Define a função que fornece o mapa de atalhos do editor ao gizmo. |
| `OperacionGizmo getGizmoOperation() const` | Retorna a operação do gizmo, ou `Trasladar` se não houver gizmo. |
| `bool isGizmoGlobal() const` | Indica se o gizmo opera em coordenadas globais. |
| `void setGizmoGlobal(bool global)` | Define se o gizmo opera em coordenadas globais ou locais. |
| `bool isGizmoCapturingInput() const` | Indica se o gizmo captura a entrada no momento. |
| `bool gizmoInUse() const` | Indica se o gizmo é manipulado. |
| `void alternarGuiaEje(int eje)` | Alterna a guia do eixo dado sobre o objeto selecionado; sem seleção, remove-a. |
| `int getGuiaEje() const` | Retorna o eixo da guia ativa, ou -1 se não houver. |
| `bool hayGuiaEje() const` | Indica se há uma guia de eixo ativa. |
| `void clearGuiaEje()` | Remove a guia de eixo ativa. |
| `void mostrarMensaje(const std::string & mensaje)` | Mostra uma mensagem na barra de status do editor; não faz nada sem `GUIManager`. |
| `GameObject * pickObject(float mouseX,float mouseY)` | Retorna o objeto sob a posição do mouse com a câmera do viewport, ou `nullptr` se não houver gizmo ou nenhum objeto. |
| `CameraComponent * getActiveCamera()` | Retorna a câmera ativa do jogo, semeando-a se necessário de acordo com a dimensão do projeto. |
| `CameraComponent * getEditorCamera()` | Retorna a câmera livre do editor. |
| `GameObject * getEditorCameraObject()` | Retorna o objeto da câmera livre do editor. |
| `CameraComponent * getViewportCamera()` | Retorna a câmera do viewport: a do jogo no modo jogo ou no jogo exportado, e a do editor nos demais casos. |
| `GameObject * getViewportCameraObject()` | Retorna o objeto da câmera do viewport com o mesmo critério de `getViewportCamera`. |
| `CamaraEdicion obtenerEstadoCamaraEdicion() const` | Retorna o estado salvável da câmera do editor. |
| `void aplicarEstadoCamaraEdicion(const CamaraEdicion & estado)` | Aplica um estado salvo à câmera do editor. |
| `void setDimension(DimensionProyecto dimension)` | Define a dimensão do projeto (2D ou 3D) e ajusta as câmeras a ela. |
| `DimensionProyecto getDimensionProyecto() const` | Retorna a dimensão do projeto. |
| `void setActiveCamera(GameObject * object)` | Define o objeto de câmera ativa do jogo. |
| `int getActiveCameraId() const` | Retorna o id da câmera ativa, ou -1 se não houver. |
| `void setActiveCameraById(int id)` | Define a câmera ativa por id de objeto. |
| `GameObject * agregarCamaraEnVistaActiva()` | Cria uma câmera na posição da vista ativa e a retorna, ou `nullptr` se não foi possível. |
| `GameObject * crearObjetoSimple()` | Cria um objeto simples sob a raiz por meio de um comando desfazível e o seleciona. Retorna `nullptr` no modo de jogo ou se faltarem o controlador ou o registro. |
| `void toggleEditorInterfaces()` | Alterna a visibilidade da GUI do editor. |
| `void setMenuActivo(bool activo)` | Mostra ou oculta a GUI do editor. |
| `void habilitarEditorInmediato()` | Mostra a GUI do editor sem transição do viewport. |
| `bool isEditorActivo() const` | Indica se a GUI do editor fica visível. |
| `bool isEditorGUIVisible() const` | Indica se a GUI do editor fica visível. |
| `float alphaEditorGUI() const` | Retorna a opacidade da GUI do editor: 0 no modo jogo ou sem editor, uma curva suave durante a transição do viewport e 1 ou 0 conforme sua visibilidade. |
| `bool isModoJuego() const` | Indica se a cena se encontra em modo jogo. |
| `bool ratonSobreSceneView() const` | Indica se o painel de cena fica ativo e o mouse se encontra sobre ele. |
| `ModoViewport getModoViewport() const` | Retorna o modo de interação do viewport, ou `Seleccion` se não houver controlador. |
| `void setModoViewport(ModoViewport modo)` | Define o modo de interação do viewport. |
| `bool viewportPanBloqueado() const` | Indica se o deslocamento do viewport se encontra bloqueado: o gizmo ou um canvas usam o mouse, ou a ferramenta de terreno ou a de tilemap sobre um objeto com `Tilemap` permanece ativa. |
| `float altoViewportActivo() const` | Retorna a altura do painel da cena se ele estiver ativo, ou a do último framebuffer (720 por padrão). |
| `void solicitarSeleccionClic(float x,float y,bool conShift)` | Registra um clique de seleção na posição dada, com ou sem Shift, para processá-lo no próximo frame. |
| `void clearSelection()` | Remove a seleção da árvore de objetos. |
| `std::vector<GameObject * > objetosVisiblesArbol() const` | Retorna os objetos na ordem visível da árvore do editor (sem a raiz), ou todos os objetos da cena se a árvore não fornecer nenhum. |
| `SistemaParticulas & getSistemaParticulas()` | Retorna o sistema de partículas da cena. |
| `const SistemaParticulas & getSistemaParticulas() const` | Retorna o sistema de partículas da cena como referência constante. |
| `EditorController * getEditorController()` | Retorna o controlador do editor. |
| `const EditorController * getEditorController() const` | Retorna o controlador do editor como ponteiro constante. |
| `float getSensibilidadCamara() const` | Retorna a sensibilidade de rotação da câmera do editor (0.15 sem gerenciador de câmeras). |
| `void setSensibilidadCamara(float sensibilidad)` | Define a sensibilidade de rotação da câmera do editor. |
| `float getSensibilidadMovimientoCamara() const` | Retorna a sensibilidade de movimento da câmera do editor (1 sem gerenciador de câmeras). |
| `void setSensibilidadMovimientoCamara(float sensibilidad)` | Define a sensibilidade de movimento da câmera do editor. |
| `const Apariencia & getApariencia() const` | Retorna o perfil de aparência da cena. |
| `void setApariencia(const Apariencia & valor)` | Substitui o perfil de aparência da cena. |
| `PropiedadesEscena * propiedadesEscena() const` | Retorna o componente `PropiedadesEscena` da raiz, ou `nullptr` se não existir. |
| `void colorFondo(float out[3]) const` | Escreve a cor de fundo do frame: o fundo 2D próprio da cena em projetos 2D, se estiver ativado, ou o fundo efetivo do perfil de aparência. |
| `void aplicarPropiedadesEscena()` | Aplica a luz ambiente das propriedades da cena ao sistema de luzes e sua gravidade à física quando ela mudou. |
| `bool getVentanaCamarasAbierta() const` | Indica se a janela de câmeras se encontra aberta. |
| `void setVentanaCamarasAbierta(bool abierta)` | Abre ou fecha a janela de câmeras. |
| `bool getVentanaAccionesAbierta() const` | Indica se a janela de ações de jogo se encontra aberta. |
| `void setVentanaAccionesAbierta(bool abierta)` | Abre ou fecha a janela de ações de jogo. |
| `void setVentanaRendimientoAbierta(bool abierta)` | Abre ou fecha a janela de desempenho. |
| `void setVentanaGitAbierta(bool abierta)` | Abre ou fecha a janela de controle de versão. |
| `void fijarGuardarProyecto(std::function<void ()> guardar)` | Define a função de salvamento de cena e projeto que a janela do Git chama antes de registrar uma versão. |
| `bool cargarRendimiento(const std::string & rutaArchivo)` | Carrega a configuração de desempenho a partir do arquivo em `ConfigRendimiento::actual()` (valores padrão se não existir), informando erros por `stderr`. Retorna `true` se tiver sucesso. |
| `bool guardarRendimiento() const` | Salva a configuração de desempenho atual no arquivo do projeto. Retorna `false` se não houver projeto configurado ou a escrita falhar. |
| `void setMargenesSegurosUI(float izquierda,float derecha,float arriba,float abajo)` | Define as margens seguras de tela da interface do jogo. |
| `bool compilacionEnCurso() const` | Indica se há scripts sendo compilados ou carregados. |
| `const std::string & cargaActual() const` | Retorna o nome do script em carregamento. |
| `std::size_t cargaHecha() const` | Retorna a quantidade de scripts já carregados no carregamento atual. |
| `std::size_t cargaTotal() const` | Retorna a quantidade total de scripts do carregamento atual. |
| `const std::vector<ScriptRuntime::ResultadoCarga> & resultadosCarga() const` | Retorna os resultados de carga de cada script. |
| `void descargarScripts()` | Descarrega todos os scripts da cena. |

#### `struct GameScene::ObjetoRetenido`

Objeto marcado entre quadros para levá-lo à próxima cena ou mantê-lo entre cenas: seu endereço e seu `ObjetoHandle`. Continua válido apenas enquanto o registro resolver esse handle para o mesmo endereço.

#### `struct GameScene::PersistenteUnico`

Registro de um objeto persistente único entre cenas: chave, objeto, id da cena de origem, id e nome originais e se as cópias com o mesmo nome na cena de destino devem ser removidas. O objeto é guardado com seu `ObjetoHandle` e vale enquanto o registro resolver esse handle para o mesmo endereço.

### [`Scenes/GameSceneEscenasJuego.cpp`](../../FunshiEngineGL/src/Scenes/GameSceneEscenasJuego.cpp)

#### `struct GameScene::aplicarCambioEscenaPendiente::SubarbolTransferido`

Subárvore de objetos extraída da cena que sai, com a propriedade de seus objetos, para restaurá-la na cena de destino.

#### Funções livres e internas

| Função | Descrição |
|---|---|
| `bool archivosEscenaExisten(const CatalogoEscenasJuego::Escena & escena)` | Indica se o arquivo de índice da cena existe. |
| `bool esDescendienteDeAlguno(const GameObject * candidato,const std::unordered_set<const GameObject * > & conjunto)` | Indica se algum ancestral do objeto pertence ao conjunto. |
| `bool esElMismo(GameObject * objeto,ObjetoHandle handle,const GameObject * vivo)` | Indica se a instância guardada (endereço e handle) é o objeto vivo `vivo`: mesmo endereço e mesmo handle. |
| `void quitarRigidBodiesDeSubarbol(GameObject * raiz,PhysicsEngine * fisica)` | Remove da física os corpos rígidos do objeto e de todos os seus descendentes. |
| `void refrescarRigidBodiesDeSubarbol(GameObject * raiz,EditorController * editor)` | Registra novamente na física os corpos rígidos do objeto e de todos os seus descendentes. |
| `bool subarbolContiene(const GameObject * raiz,const GameObject * buscado)` | Indica se `buscado` é a raiz da subárvore ou algum de seus descendentes. |

### [`Scenes/GameSceneSimulacion.cpp`](../../FunshiEngineGL/src/Scenes/GameSceneSimulacion.cpp)

#### Funções livres e internas

| Função | Descrição |
|---|---|
| `std::unordered_set<std::string> recolectarRutasTexturaEscena(ListaDE<GameObject * > * objs)` | Retorna os caminhos absolutos de todas as texturas que a cena usa: mapas de materiais, sprites, tilesets, partículas, camadas de terreno e faces de skybox. |

### [`Scenes/VigilanteEscenaExterna.h`](../../FunshiEngineGL/src/Scenes/VigilanteEscenaExterna.h)

#### `class VigilanteEscenaExterna`

Monitora os arquivos de cena em disco (índice, manifesto e binários `.db`) para detectar alterações feitas por outros processos, com debounce, e mantém a flag `Memory/.editor_dirty` com o PID do editor quando há alterações locais não salvas.

| Função | Descrição |
|---|---|
| `VigilanteEscenaExterna()` | Construtor padrão: sem caminhos configurados. |
| `~VigilanteEscenaExterna()` | Destrutor: remove a flag de alterações não salvas. |
| `VigilanteEscenaExterna(const VigilanteEscenaExterna &) = delete` | Construtor de cópia excluído: `VigilanteEscenaExterna` não pode ser copiado. |
| `VigilanteEscenaExterna & operator =(const VigilanteEscenaExterna &) = delete` | Operador de atribuição por cópia excluído: `VigilanteEscenaExterna` não pode ser copiado. |
| `void configurar(const std::string & directorioMemory,const std::string & pathTxt,const std::string & semiPath,float debounceSegundos=0.18f)` | Configura o diretório `Memory` e os caminhos da cena a observar, remove a flag anterior, cria um `FileSystemWatcher` sobre `Memory/Binarios`, se existir, e registra o selo atual como sincronizado. |
| `void marcarSincronizadoConDisco()` | Consome as alterações pendentes do observador e registra o selo atual do disco como próprio. |
| `void fijarCambiosSinGuardar(bool sucia)` | Muda o estado de alterações não salvas; se ficar sujo, cria `.editor_dirty` com `pid=<pid>` e, caso contrário, remove-o. |
| `bool tieneCambiosSinGuardar() const` | Indica se há alterações locais não salvas. |
| `void limpiarBanderaDirty()` | Marca a cena como sem alterações e remove o arquivo `.editor_dirty`. |
| `bool actualizarYDetectarCambioExterno(float dt)` | Avança os relógios e, diante de um aviso do monitor ou ao vencer o intervalo de sondagem (2.5 s com monitoramento nativo, 0.35 s sem ele), compara o selo do disco. Retorna `true` uma única vez quando o disco difere do selo sincronizado e não mudou durante a janela de debounce. |
| `static bool hayCambiosSinGuardarEnDisco(const std::string & directorioMemory,int * outPid=nullptr)` | Indica se existe `.editor_dirty` no diretório `Memory` e se ele pertence a um processo vivo, retornando seu PID em `outPid`; se o processo não existir, apaga o arquivo e retorna `false`. |
| `static std::string rutaBanderaDirty(const std::string & directorioMemory)` | Retorna o caminho de `.editor_dirty` dentro do diretório `Memory`, ou uma string vazia se o diretório estiver vazio. |
| `static SelloEscena calcularSelloDisco(const std::string & pathTxt,const std::string & semiPath)` | Calcula o selo da cena a partir do índice, de seu manifesto `SceneAssets.json` e dos arquivos `.db` do diretório de binários. |

#### `struct VigilanteEscenaExterna::SelloEscena`

Selo do estado em disco de uma cena: data de modificação máxima em nanossegundos, quantidade de arquivos e bytes totais.

| Função | Descrição |
|---|---|
| `bool operator ==(const SelloEscena & otro) const` | Compara os três campos do selo. |
| `bool operator !=(const SelloEscena & otro) const` | Retorna a negação da igualdade. |

### [`Scenes/VigilanteEscenaExterna.cpp`](../../FunshiEngineGL/src/Scenes/VigilanteEscenaExterna.cpp)

#### Funções livres e internas

| Função | Descrição |
|---|---|
| `int pidActual()` | Retorna o identificador do processo atual. |
| `bool procesoEstaVivo(int pid)` | Indica se existe um processo vivo com esse identificador. |
| `void acumularArchivo(const fs::path & ruta,VigilanteEscenaExterna::SelloEscena & sello)` | Se o caminho for um arquivo regular, atualiza o selo com sua data de modificação máxima em nanossegundos, soma seu tamanho e incrementa a quantidade de arquivos. |
| `std::string rutaManifiestoDesdeTxt(const std::string & pathTxt)` | Retorna o caminho do manifesto `SceneAssets.json` correspondente a um índice terminado em `BBDDObjetos.txt`, ou uma string vazia se não tiver esse sufixo. |

## Scenes/Editor

Lógica do editor de cenas: o controlador que centraliza seleção, criação e exclusão de objetos, componentes, física e desfazer/refazer; o gizmo de transformação com picking; as ferramentas de edição no viewport (Canvas 2D e 3D, tilemap, terreno); o arrasto de arquivos para a cena; a edição múltipla; o rastreamento de alterações não salvas e várias janelas auxiliares do editor (Git, ações de jogo, desempenho).

### [`Scenes/Editor/ArrastreArchivos.h`](../../FunshiEngineGL/src/Scenes/Editor/ArrastreArchivos.h)

#### `struct ArrastreArchivos::Destino`

Destino de um arquivo solto na cena: objeto pai (nulo para a raiz) e, se conhecida, a posição no mundo onde foi solto.

#### `struct ArrastreArchivos::Resultado`

Resultado do uso de um arquivo arrastado: se teve sucesso, o objeto criado ou modificado e o motivo quando falha.

#### Funções livres e internas

| Função | Descrição |
|---|---|
| `bool aceptaEnEscena(TipoArchivo tipo)` | Indica se o tipo de arquivo pode ser solto na cena: qualquer um, exceto `Desconocido` e `Proyecto`. |
| `bool aceptaEnObjeto(TipoArchivo tipo)` | Indica se o tipo de arquivo pode ser solto sobre um objeto; usa o mesmo critério de `aceptaEnEscena`. |
| `Resultado crearDesdeArchivo(EditorController & editor,const std::string & ruta,const Destino & destino)` | Cria na cena um objeto a partir do arquivo solto: instancia os prefabs e, para os demais, valida o conteúdo, cria um objeto com o nome do arquivo e o componente correspondente, posiciona-o no destino e o insere por meio de `CrearObjetoComando` se houver gerenciador de comandos. Retorna o `Resultado` com o objeto criado ou o motivo da falha. |
| `Resultado aplicarAObjeto(EditorController & editor,GameObject & objeto,const std::string & ruta)` | Aplica o arquivo solto a um objeto existente: instancia os prefabs como filhos, ou configura o componente correspondente e, se for novo, adiciona-o com `AgregarComponenteComando` quando há gerenciador de comandos. Retorna o `Resultado` com o objeto ou o motivo da falha. |

### [`Scenes/Editor/ArrastreArchivos.cpp`](../../FunshiEngineGL/src/Scenes/Editor/ArrastreArchivos.cpp)

#### Funções livres e internas

| Função | Descrição |
|---|---|
| `Resultado fallo(const std::string & mensaje)` | Retorna um `Resultado` com falha e a mensagem indicada. |
| `bool contenidoValido(TipoArchivo tipo,const std::string & ruta,std::string & motivo)` | Valida se o arquivo pode ser usado antes de criar qualquer coisa: os modelos 3D devem ter um formato que o Assimp importe e as imagens devem poder ser lidas. Retorna `false` com o motivo em `motivo` se não for assim. |
| `template<typename T> T * componenteDe(GameObject & objeto,std::unique_ptr<Component> & nuevo)` | Retorna o componente do tipo `T` do objeto se já existir; caso contrário, cria um novo, coloca-o em `nuevo` sem adicioná-lo ao objeto e retorna seu ponteiro. |
| `bool configurar(EditorController & editor,GameObject & objeto,TipoArchivo tipo,const std::string & ruta,std::unique_ptr<Component> & nuevo)` | Configura no objeto o componente que corresponde ao tipo de arquivo apontando para `ruta` (modelo, sprite, áudio, tilemap com uma camada inicial, emissor de partículas, animador, grafo de animação sobre o animador existente, interface HTML ou um novo script). Se for necessário criar o componente, coloca-o em `nuevo`; retorna `false` se o tipo não for suportado. |
| `void colocar(GameObject * objeto,const Destino & destino)` | Move o objeto para a posição do destino se o destino tiver posição e o objeto tiver `Transform`. |
| `Resultado instanciarPrefab(EditorController & editor,const std::string & ruta,GameObject * padre,const Destino & destino)` | Instancia o prefab de `ruta` a partir da biblioteca de prefabs do editor sob `padre` e o posiciona no destino. Retorna o `Resultado` com o objeto instanciado, ou uma falha se o prefab não puder ser lido ou instanciado. |

### [`Scenes/Editor/DropEscena.h`](../../FunshiEngineGL/src/Scenes/Editor/DropEscena.h)

#### Funções livres e internas

| Função | Descrição |
|---|---|
| `void procesar(EditorController & editor,CameraComponent * camara,ListaDE<GameObject * > * objetos,GizmoController * picking,bool modo2D,bool enPanelSceneView=false,bool sobreSceneView=false,float vpX=0.f,float vpY=0.f,float vpW=0.f,float vpH=0.f)` | Gerencia o arraste de um arquivo sobre a visão de cena: desenha junto ao cursor uma indicação da ação e, ao soltar, adiciona o script ao objeto sob o mouse ou cria um objeto no ponto do mundo indicado, e o seleciona. Ignora o arraste se ele ficar sobre outra janela do editor; informa por `stderr` se falhar. |

### [`Scenes/Editor/DropEscena.cpp`](../../FunshiEngineGL/src/Scenes/Editor/DropEscena.cpp)

#### Funções livres e internas

| Função | Descrição |
|---|---|
| `bool puntoBajoMouse(CameraComponent * camara,bool modo2D,glm::vec3 & punto,bool enPanel,float vpX,float vpY,float vpW,float vpH)` | Calcula em `punto` a posição do mundo sob o mouse interceptando o raio da câmera com o plano Z = 0 em 2D ou Y = 0 em 3D; se não o interceptar, usa um ponto a uma distância fixa sobre o raio. Retorna `false` se não houver câmera, se a área for nula ou se não for possível construir o raio. |
| `bool esScript(TipoArchivo tipo)` | Indica se o tipo de arquivo é um script (C++, Java, Rust ou Kotlin). |

### [`Scenes/Editor/EdicionCanvasComun.h`](../../FunshiEngineGL/src/Scenes/Editor/EdicionCanvasComun.h)

#### Funções livres e internas

| Função | Descrição |
|---|---|
| `inline GeometriaUI geometriaDe(const funshi::escena::RectTransformUI & d)` | Converte os dados serializados de um `RectTransformUI` (âncoras, pivô, posição e tamanho) em uma `GeometriaUI`. |
| `inline void escribir(const GeometriaUI & g,funshi::escena::RectTransformUI & d)` | Copia o pivô, a posição e o tamanho de uma `GeometriaUI` para os dados de um `RectTransformUI`, sem modificar as âncoras. |
| `inline bool iguales(const funshi::escena::RectTransformUI & a,const funshi::escena::RectTransformUI & b)` | Indica se dois `RectTransformUI` têm exatamente as mesmas âncoras, pivô, posição e tamanho. |
| `inline GameObject * hijoHacia(GameObject * ancestro,GameObject * objeto)` | Retorna o filho direto de `ancestro` no caminho até `objeto`, ou `nullptr` se `ancestro` não contiver `objeto` (percorre no máximo 256 níveis). |
| `inline GameObject * elegirDelMismoNivel(GameObject * canvas,GameObject * seleccionado,GameObject * arriba)` | Retorna o elemento que um clique sobre `arriba` (o elemento superior sob o mouse) deve escolher: o filho do ancestral comum com a seleção que leva a `arriba`, de modo que um clique sobre o rótulo de um botão escolhe o botão. |

### [`Scenes/Editor/EdicionMultiple.h`](../../FunshiEngineGL/src/Scenes/Editor/EdicionMultiple.h)

#### `class EdicionMultiple::Replicador`

Replica nos demais objetos selecionados as alterações feitas em um componente do objeto principal: tira um snapshot de suas variáveis antes de desenhar o painel, compara depois e escreve as diferenças, acumulando as escritas para gerar um único comando de desfazer.

| Função | Descrição |
|---|---|
| `void antes(Component & primario,const std::string & clave)` | Guarda a chave e um snapshot das variáveis do componente principal antes de desenhar seu painel. |
| `std::size_t despues(Component & primario,const std::vector<GameObject * > & otros,const AlEscribir & alEscribir)` | Compara as variáveis atuais do componente principal com o snapshot, escreve cada variável alterada no mesmo componente dos outros objetos registrando os valores original e final, e atualiza o snapshot. Retorna quantas variáveis mudaram. |
| `bool hayPendiente() const` | Indica se há escritas replicadas pendentes de fechamento em um comando. |
| `std::unique_ptr<IComando> cerrar(Localizar localizar,AlEscribir alEscribir)` | Cria um comando já aplicado com as escritas pendentes, que localiza os objetos por identificador ao desfazer ou refazer, e esvazia a lista. Retorna `nullptr` se não houver escritas. |
| `void descartar()` | Descarta as escritas pendentes sem criar comando. |
| `const std::vector<Escritura> & escrituras() const` | Retorna a lista de escritas pendentes. |

#### `struct EdicionMultiple::Replicador::Escritura`

Escrita replicada em um objeto: identificador do objeto, chave do componente, nome da variável e seus valores original e final em texto.

#### Funções livres e internas

| Função | Descrição |
|---|---|
| `std::string clave(Component & componente)` | Retorna a chave que identifica o mesmo componente em objetos diferentes: o nome do tipo e, para um `Script`, também o caminho de seu arquivo. |
| `std::string tipoDeClave(const std::string & clave)` | Retorna o tipo do catálogo contido em uma chave, ou seja, o texto anterior ao primeiro `:` (`"Script:ruta"` resulta em `"Script"`). |
| `Component * buscar(GameObject & objeto,const std::string & clave)` | Retorna o primeiro componente do objeto com a chave indicada, ou `nullptr` se ele não tiver nenhum. |
| `std::vector<std::string> clavesComunes(const std::vector<GameObject * > & objetos)` | Retorna as chaves de componente presentes em todos os objetos, na ordem em que aparecem no primeiro e sem repetição. |
| `bool tieneVariables(const std::string & clave)` | Indica se o catálogo de propriedades conhece variáveis para o tipo da chave, ou seja, se suas alterações podem ser replicadas. |
| `Valores leer(Component & componente,const std::string & clave)` | Retorna os pares (nome, valor em texto) das variáveis do catálogo para o componente, ou uma lista vazia se o tipo não tiver variáveis. |

### [`Scenes/Editor/EdicionMultiple.cpp`](../../FunshiEngineGL/src/Scenes/Editor/EdicionMultiple.cpp)

#### `class EdicionMultiple::(anônimo)::ComandoReplica`

Comando de desfazer que aplica um conjunto de escritas replicadas em vários objetos: ao executar, escreve os valores finais e, ao desfazer, restaura os originais em ordem inversa, localizando os objetos por identificador.

| Função | Descrição |
|---|---|
| `ComandoReplica(std::vector<Replicador::Escritura> escrituras,Replicador::Localizar localizar,Replicador::AlEscribir alEscribir)` | Construtor: guarda as escritas, a função que localiza objetos por identificador e o callback chamado após cada escrita. |
| `void ejecutar() override` | Escreve em cada objeto o valor final de cada escrita replicada. |
| `void deshacer() override` | Restaura na ordem inversa o valor original de cada escrita replicada. |
| `std::string descripcion() const override` | Retorna a descrição do comando para o histórico: "Editar varios objetos". |
| `void aplicar(const Replicador::Escritura & e,const std::string & valor)` | Localiza o objeto da escrita, escreve nele o valor indicado e, se a escrita tiver sucesso, invoca o callback posterior. |

#### Funções livres e internas

| Função | Descrição |
|---|---|
| `template<typename F> void recorrer(GameObject & objeto,F && f)` | Percorre os componentes do objeto chamando `f` com cada um e para quando `f` retorna `true`. |
| `bool escribirEn(GameObject & objeto,const std::string & k,const std::string & variable,const std::string & valor)` | Escreve `valor` na variável `variable` do componente com chave `k` do objeto usando o catálogo de propriedades. Retorna `false` se o componente ou a propriedade não existirem ou a escrita falhar. |

### [`Scenes/Editor/EditorController.h`](../../FunshiEngineGL/src/Scenes/Editor/EditorController.h)

#### `struct PrefabLibraryDeleter`

Deleter para `std::unique_ptr<PrefabLibrary>` definido no `.cpp`, que permite usar o ponteiro sem incluir a definição completa no cabeçalho.

| Função | Descrição |
|---|---|
| `void operator ()(PrefabLibrary * ptr)` | Destrói a `PrefabLibrary` indicada. |

#### `struct GizmoTarget`

Alvo do gizmo: o `Transform` local a editar, o transform global do contexto pai com o qual é composto e o objeto dono cujo `RigidBody` é sincronizado ao terminar. Permite editar com o mesmo gizmo o transform de um objeto ou o deslocamento local de um componente, como um collider.

#### `class EditorController`

Controlador das operações do editor sobre a cena, que não possui o registro nem o mundo físico, mas os recebe injetados. É a fonte única da seleção simples e múltipla, do alvo do gizmo e da guia de eixo; cria, apaga, realoca e duplica objetos, adiciona e remove componentes mantendo a física sincronizada, publica eventos de cena e contém o gerenciador de comandos, as ferramentas de tilemap e terreno e a biblioteca de prefabs.

| Função | Descrição |
|---|---|
| `bool proyectoEs2D() const` | Indica se o projeto atual é 2D de acordo com o provedor de dimensão injetado. |
| `void notificarCambioSeleccion(GameObject * anteriorPrimario)` | Se o objeto principal mudou, limpa o alvo do gizmo e a guia de eixo; depois publica o evento `ObjectSelected` com o objeto principal atual. |
| `void depurarSeleccionSubarbol(GameObject * raizSubarbol)` | Remove da seleção a raiz indicada e todos os seus descendentes e, se o objeto principal estava entre eles, escolhe como principal o último que resta e notifica a mudança. |
| `EditorController(SceneRegistry * scene,PhysicsEngine * physics=nullptr,EventBus * events=nullptr,AssetManager * assetsManager=nullptr)` | Construtor: guarda o registro de cena, o motor de física, o bus de eventos e o gerenciador de assets injetados e cria a biblioteca de prefabs. |
| `void setScene(SceneRegistry * scene)` | Altera o registro de cena e esvazia a seleção e o alvo do gizmo. |
| `SceneRegistry * getScene() const` | Retorna o registro de cena associado. |
| `void setDimensionProvider(std::function<DimensionProyecto ()> provider)` | Injeta o provedor da dimensão do projeto; sem ele, o controlador assume 3D e não restringe eixos. |
| `void setEventBus(EventBus * events)` | Atribui o bus de eventos onde são publicadas as alterações da cena. |
| `void setAssetManager(AssetManager * assetsManager)` | Atribui o gerenciador de assets de malha que é propagado aos modelos criados. |
| `AssetManager * getAssetManager() const` | Retorna o gerenciador de assets de malha, consultado pelos painéis que precisam de dados do modelo. |
| `PrefabLibrary * getPrefabLibrary()` | Retorna a biblioteca de prefabs do editor. |
| `const PrefabLibrary * getPrefabLibrary() const` | Retorna a biblioteca de prefabs do editor em modo somente leitura. |
| `GameObject * createGameObject(std::unique_ptr<GameObject> object,GameObject * parent=nullptr)` | Injeta o gerenciador de assets no `Model` do objeto, se ele o tiver, insere o objeto na cena sob `parent` e publica `ObjectCreated`. Retorna o objeto inserido (ponteiro não proprietário) ou `nullptr` se não houver cena. |
| `bool deleteGameObject(GameObject * object)` | Apaga um objeto da cena junto com toda a sua subárvore (se for a raiz, esvazia a cena) usando `extraerSubarbol` e destrói os nós dos filhos em direção ao pai. Retorna `false` se o objeto não estiver na cena. |
| `bool deleteObjectByID(int id)` | Procura um objeto por identificador entre os objetos da cena e a raiz e o apaga com `deleteGameObject`. Retorna `false` se não o encontrar ou não for possível apagá-lo. |
| `bool reparentGameObject(GameObject * object,GameObject * parent)` | Altera o pai do objeto na cena e, se mudou, reconstrói seu corpo físico para que preserve a pose e publica `ObjectReparented`. Retorna `true` se o pai mudou. |
| `GameObject * duplicarObjeto(GameObject * original,GameObject * parent)` | Copia em profundidade o objeto e sua subárvore com nomes únicos como filho de `parent` (ou da raiz), insere cada cópia e reconstrói os corpos físicos das que têm `RigidBody`. Retorna a cópia da raiz ou `nullptr` se o original não for válido ou for a raiz da cena. |
| `std::vector<std::unique_ptr<GameObject>> extraerSubarbol(GameObject * object)` | Extrai a subárvore do objeto sem destruí-la, para poder restaurá-la ao desfazer: remove seus corpos do mundo físico, depura a seleção e o alvo do gizmo, retira-a do registro e publica `ObjectDeleted` para cada objeto. Retorna os nós extraídos, ou uma lista vazia se o objeto não for válido ou for a raiz. |
| `GameObject * restaurarSubarbol(std::vector<std::unique_ptr<GameObject>> nodos,GameObject * parent)` | Restaura uma subárvore extraída sob `parent` (a raiz se for nulo ou não pertencer à cena), volta a registrar seus corpos físicos e publica `ObjectCreated`. Retorna a raiz restaurada ou `nullptr` se falhar. |
| `void clearScene()` | Remove do mundo físico os corpos de todos os objetos, esvazia a cena, a seleção e o alvo do gizmo, e publica `SceneCleared` e uma seleção vazia. |
| `bool addComponent(GameObject * object,std::unique_ptr<Component> component)` | Adiciona o componente ao objeto se o catálogo de componentes o permitir: injeta o gerenciador de assets nos modelos, restringe ao plano os `RigidBody` em projetos 2D e os registra na física, marca o objeto como modificado e publica `ComponentStructureChanged`. Retorna `false` se não foi possível adicioná-lo. |
| `bool removeComponent(GameObject * object,Component * component)` | Remove e destrói o componente do objeto usando `extraerComponente`. Retorna `true` se ele estava no objeto. |
| `std::unique_ptr<Component> extraerComponente(GameObject * object,Component * component)` | Extrai o componente do objeto sem destruí-lo, para desfazer: antes limpa o alvo do gizmo se apontar para ele, desacopla o collider do `RigidBody` do objeto e remove do mundo físico os corpos afetados; publica `ComponentStructureChanged`. Retorna o componente extraído ou `nullptr` se ele não existia. |
| `bool aplicarBytesComponente(GameObject * object,Component * target,const std::vector<char> & bytes)` | Aplica um snapshot binário da área de transferência de componentes sobre um componente existente do objeto, retirando antes seu `RigidBody` do mundo físico e sincronizando depois física, colliders, transform ou tilemap conforme o tipo. Retorna `true` se a aplicação teve sucesso. |
| `void registerSceneRigidBodies()` | Percorre todos os objetos da cena, incluindo a raiz, e reconstrói e registra no mundo físico o corpo daqueles que têm `RigidBody`; é usado depois de carregar uma cena. |
| `void refreshRigidBody(GameObject * object)` | Reconstrói o corpo físico do objeto: invalida a forma de colisão em cache, aplica as restrições 2D se for o caso, remove o corpo antigo do mundo, cria um novo e o adiciona novamente. Não faz nada se o objeto não tiver `RigidBody`. |
| `void sincronizarTerrenos(ListaDE<GameObject * > * objetos)` | Atualiza a colisão dos terrenos da lista: se uma região mudou, volta a registrar o corpo no mundo e, se mudou por completo, reconstrói-o. É chamado uma vez por frame. Com a vista linear de sua cena percorre a vista de `TerrenoCollider` do registro. |
| `void sincronizarTilemaps(ListaDE<GameObject * > * objetos)` | Reconstrói o corpo físico dos objetos da lista cujo `TilemapCollider` informa alterações em células, camadas ou formas de colisão. Se não há nenhum `TilemapCollider` vivo no processo, sai sem percorrer a lista. Com a vista linear de sua cena percorre a vista de `TilemapCollider` do registro. |
| `GameObject * getSelectedObject() const` | Retorna o objeto principal da seleção, ou `nullptr` se não houver seleção. |
| `const std::vector<GameObject * > & getSeleccion() const` | Retorna a seleção múltipla em ordem, que inclui o objeto principal quando ele existe. |
| `std::size_t cantidadSeleccion() const` | Retorna a quantidade de objetos selecionados. |
| `bool estaSeleccionado(const GameObject * object) const` | Indica se o objeto faz parte da seleção. |
| `void selectObject(GameObject * object)` | Seleciona unicamente o objeto indicado (ou esvazia a seleção com `nullptr`) e notifica a alteração; ignora objetos que não pertencem à cena. |
| `void agregarASeleccion(GameObject * object)` | Adiciona o objeto à seleção múltipla e o torna principal, removendo a raiz se ela estava selecionada; se o objeto for a raiz, seleciona-a sozinha. Ignora objetos que não pertencem à cena. |
| `void quitarDeSeleccion(GameObject * object)` | Remove o objeto da seleção e, se era o principal, escolhe como principal o último que resta; notifica a alteração somente se o objeto estava selecionado. |
| `void alternarSeleccion(GameObject * object)` | Remove o objeto da seleção se ele já estava selecionado ou o adiciona caso contrário. |
| `void seleccionarLista(const std::vector<GameObject * > & objetos,GameObject * primario=nullptr)` | Substitui a seleção pelos objetos válidos da lista, sem a raiz nem objetos fora da cena, e usa `primario` como principal se estiver incluído ou o último caso contrário; notifica a alteração. |
| `std::vector<GameObject * > seleccionSinDescendientes() const` | Retorna a seleção sem a raiz, sem objetos fora da cena e sem os objetos cujo ancestral também esteja selecionado, para aplicar operações em lote. |
| `void clearSelection()` | Esvazia a seleção. |
| `void setGizmoTarget(const GizmoTarget & target)` | Define o transform que o gizmo deve editar no lugar do transform do objeto selecionado. |
| `void clearGizmoTarget()` | Restabelece o alvo do gizmo para vazio. |
| `bool hasGizmoTarget() const` | Indica se há um alvo de gizmo externo com transform local. |
| `const GizmoTarget & getGizmoTarget() const` | Retorna o alvo do gizmo atual. |
| `int getGuiaEje() const` | Retorna o eixo da guia ativa (0 = X, 1 = Y, 2 = Z) ou -1 se não houver guia. |
| `bool hayGuiaEje() const` | Indica se há uma guia de eixo ativa. |
| `void setGuiaEje(int eje)` | Define a guia de eixo indicada; qualquer valor fora de 0 a 2 a desativa. |
| `void alternarGuiaEje(int eje)` | Ativa a guia do eixo indicado ou a desativa se já era esse eixo; ignora valores fora de 0 a 2. |
| `void clearGuiaEje()` | Desativa a guia de eixo. |
| `GestorComandos * getGestorComandos()` | Retorna o gerenciador de comandos de desfazer e refazer do editor. |
| `HerramientaTilemap & getHerramientaTilemap()` | Retorna a ferramenta de pintura de tilemaps compartilhada pelo painel do Tilemap e pela cena. |
| `HerramientaTerreno & getHerramientaTerreno()` | Retorna a ferramenta de pincéis de terreno compartilhada pelo painel do Terreno e pela cena. |
| `ModoViewport getModoViewport() const` | Retorna o modo atual do viewport. |
| `void setModoViewport(ModoViewport modo)` | Altera o modo do viewport. |
| `void retenerFoco()` | Marca que um painel do inspetor retém o foco neste frame, de modo que o clique na cena não altere a seleção. |
| `bool tomarFocoRetenido()` | Retorna se algum painel reteve o foco no frame e consome o aviso. |
| `std::string deshacer()` | Desfaz o último comando e retorna sua descrição, ou uma string vazia se não havia nada para desfazer. |
| `std::string rehacer()` | Refaz o último comando desfeito e retorna sua descrição, ou uma string vazia se não havia nada para refazer. |
| `bool puedeDeshacer() const` | Indica se há comandos para desfazer. |
| `bool puedeRehacer() const` | Indica se há comandos para refazer. |

### [`Scenes/Editor/EditorController.cpp`](../../FunshiEngineGL/src/Scenes/Editor/EditorController.cpp)

#### Funções livres e internas

| Função | Descrição |
|---|---|
| `void cuerposDeSubarbol(GameObject * raiz,std::vector<RigidBody * > & salida)` | Adiciona a `salida` os `RigidBody` da raiz e de todos os seus descendentes. |
| `void objetosDeSubarbol(GameObject * raiz,std::vector<GameObject * > & salida)` | Adiciona a `salida` os objetos da subárvore em pré-ordem, começando pela raiz. |
| `bool estaDentro(GameObject * nodo,GameObject * ancestro)` | Indica se `ancestro` é um ancestral estrito de `nodo`. |

### [`Scenes/Editor/EditorControllerSeleccion.cpp`](../../FunshiEngineGL/src/Scenes/Editor/EditorControllerSeleccion.cpp)

#### Funções livres e internas

| Função | Descrição |
|---|---|
| `bool esDescendienteDe(const GameObject * nodo,const GameObject * ancestro)` | Indica se `ancestro` é um ancestral estrito de `nodo` na hierarquia. |

### [`Scenes/Editor/GizmoController.h`](../../FunshiEngineGL/src/Scenes/Editor/GizmoController.h)

#### `class GizmoController`

Controlador do gizmo de transformação do editor sobre ImGuizmo. A cada frame, processa a seleção por clique com picking sobre a cena e, com o editor ativo, desenha e manipula o gizmo sobre o alvo correspondente (alvo externo, camada de tilemap, collider ou transform do objeto), registrando um `TransformComando` por arraste e sincronizando a física ao terminar.

| Função | Descrição |
|---|---|
| `void tomarFotoTransform(Transform * t,EstadoTransform & destino) const` | Copia em `destino` a posição, a rotação e a escala atuais do transform; não faz nada se `t` for nulo. |
| `static bool transformDistinguible(const EstadoTransform & a,const EstadoTransform & b)` | Indica se dois instantâneos de transform diferem em algum componente mais que uma tolerância de 1e-4. |
| `GizmoController(EditorController * controlador,SceneRegistry * registro,SceneSelectedInterface * seleccion)` | Construtor: guarda o controlador do editor, o registro de cena e a interface de seleção injetados. |
| `~GizmoController()` | Destrutor padrão, definido no `.cpp` para destruir o comando de arrasto em andamento com seu tipo completo. |
| `void setGizmoOperation(OperacionGizmo operation)` | Altera a operação do gizmo (transladar, rotacionar, escalar ou nenhuma). |
| `void setProveedorAtajos(std::function<const MapaAtajosEditor * ()> proveedor)` | Atribui a função que retorna o mapa de atalhos do editor usado para reconhecer o modificador de seleção múltipla. |
| `OperacionGizmo getGizmoOperation() const` | Retorna a operação atual do gizmo. |
| `void setGizmoGlobal(bool global)` | Escolhe se o gizmo usa eixos globais do mundo (`true`) ou locais do objeto (`false`). |
| `void setViewportRect(float x,float y,float w,float h,bool enPanel,bool hovered,ImDrawList * drawList=nullptr)` | Armazena o retângulo do viewport ativo, se ele pertence a um painel, se o mouse se encontra sobre ele e a lista de desenho onde o gizmo é pintado. |
| `bool isGizmoGlobal() const` | Indica se o gizmo usa eixos globais. |
| `bool isCapturingInput() const` | Indica se o gizmo captura o mouse neste frame, porque o ponteiro se encontra sobre ele ou porque ele é arrastado. |
| `bool gizmoInUse() const` | Indica se o gizmo é arrastado neste momento. |
| `void setCambioSeleccionBloqueado(bool bloqueado)` | Bloqueia ou desbloqueia as alterações de seleção por clique na cena, por exemplo enquanto um painel retém o foco. |
| `void procesarSeleccion(ImGuiIO & io,CameraComponent * camara,ListaDE<GameObject * > * objetos)` | Prepara o ImGuizmo para o frame (retângulo, projeção ortográfica, lista de desenho e habilitação) e resolve o clique sobre a cena: seleciona o objeto sob o mouse, alterna-o com o modificador de seleção múltipla ou esvazia a seleção ao clicar em uma área vazia. Não altera a seleção se ela estiver bloqueada, se houver um popup aberto ou se o gizmo capturar o mouse. |
| `void seleccionarEnPosicion(float mouseX,float mouseY,bool conShift,CameraComponent * camara,ListaDE<GameObject * > * objetos)` | Seleciona o objeto sob a posição indicada (ou o alterna se `conShift`), ou esvazia a seleção se não houver nenhum e Shift não estiver pressionado; se a operação era `Ninguna`, passa a transladar. É usado para cliques diferidos, por exemplo no modo de deslocamento. |
| `void apagar()` | Desativa o gizmo para o frame atual. |
| `void dibujarYRastrear(ImGuiIO & io,CameraComponent * camara,bool modo2D)` | Desenha e manipula o gizmo sobre o alvo de maior prioridade: aplica a guia de eixo como translação em um único eixo, limita a rotação a Z em 2D, remove a escala antes de manipular e a restitui depois, descarta matrizes não finitas, escreve o resultado no transform local, registra um `TransformComando` ao soltar se houve alterações e sincroniza os corpos físicos, incluindo os dos filhos. |
| `GameObject * pickObject(float mouseX,float mouseY,CameraComponent * camara,ListaDE<GameObject * > * objetos)` | Lança um raio a partir da posição de tela e retorna o objeto mais próximo cuja caixa delimitadora local (a do modelo, do sprite ou do collider, ou um cubo unitário por padrão) intercepta, ou `nullptr` se não houver nenhum. |
| `bool * direccionGizmoGlobal()` | Retorna um ponteiro para o indicador de eixos globais, que o menu do editor modifica diretamente. |

#### `struct GizmoController::EstadoTransform`

Snapshot da posição, da rotação e da escala de um transform, tirado ao iniciar e ao terminar um arraste do gizmo.

### [`Scenes/Editor/GizmoControllerDetalle.h`](../../FunshiEngineGL/src/Scenes/Editor/GizmoControllerDetalle.h)

#### Funções livres e internas

| Função | Descrição |
|---|---|
| `static bool matrizNoFinita(glm::mat4 m)` | Indica se a matriz 4×4 tem algum elemento não finito (NaN ou infinito). |
| `static bool intersectRayAABB(const glm::vec3 & rayOrigin,const glm::vec3 & rayDir,const glm::vec3 & boxMin,const glm::vec3 & boxMax,float & tHit)` | Calcula a interseção de um raio com uma caixa alinhada aos eixos pelo método das faixas (slabs). Retorna `false` se não a tocar ou se o impacto ficar atrás da origem; se a tocar, escreve em `tHit` a distância de entrada (0 se a origem ficar dentro). |

### [`Scenes/Editor/HerramientaCanvas.h`](../../FunshiEngineGL/src/Scenes/Editor/HerramientaCanvas.h)

#### `struct PantallaCanvasEditor`

Localização da tela do Canvas na visualização da cena: se `fija` for `true` (simulador de telefone), usa a posição, a escala e o tamanho indicados; caso contrário, a ferramenta enquadra a resolução de referência do Canvas na vista.

#### `class HerramientaCanvas`

Ferramenta de edição de Canvas no modo Tela sobre a visualização da cena: mostra o quadro da tela com a interface tal como será vista no jogo e permite selecionar elementos com clique (escolhendo o do mesmo nível da seleção e entrando no filho com clique duplo), movê-los, redimensioná-los com alças e alterar seu pivô. Cada arraste é registrado como `AjustarRectUIComando`.

| Função | Descrição |
|---|---|
| `bool procesar(EditorController & editor,SceneRegistry * registro,const VistaEscena & vista,const PantallaCanvasEditor & pantalla)` | Processa o mouse antes da seleção por clique da cena: continua o arraste em andamento (mover, alça ou pivô) escrevendo a nova geometria e o encerra ao soltar; com um clique, inicia um arraste sobre o pivô ou uma alça do elemento selecionado, entra no filho com clique duplo, seleciona outro elemento ou o próprio Canvas. Retorna `true` se o mouse deste frame pertence à ferramenta. |
| `void dibujar(ImDrawList * dibujo,UIRenderer * renderer,GameObject * seleccionado,const VistaEscena & vista,const PantallaCanvasEditor & pantalla,const float acento[4])` | Desenha sobre a vista o quadro da tela (com véu e rótulo de resolução se não houver simulador), a interface renderizada como no jogo, o contorno de cada elemento e, para o selecionado, seu retângulo, alças, âncoras e pivô com a cor de destaque, ajustando o cursor de acordo com o que houver sob o mouse. |
| `static bool mostrarTodoEnRaiz(const GameObject * seleccionado,const GameObject * raiz)` | Indica se a visão composta de todas as interfaces deve ser mostrada, o que ocorre quando o objeto selecionado é a raiz da cena. |
| `void dibujarEscenaCompleta(ImDrawList * dibujo,UIRenderer * renderer,ListaDE<GameObject * > * objetos,const VistaEscena & vista,const PantallaCanvasEditor & pantalla)` | Sobrepõe à vista de cena, sem véu nem alças, todos os Canvas no modo Tela e as camadas ativas das interfaces gráficas da cena, dentro da área da tela ou do simulador. |
| `bool activa() const` | Indica se há um Canvas em edição, caso em que o gizmo 3D não é usado com seus elementos. |
| `void reiniciar()` | Esquece o Canvas em edição e cancela o arrasto em andamento sem registrá-lo. |
| `void preparar(GameObject * seleccionado,const VistaEscena & vista,const PantallaCanvasEditor & pantalla)` | Determina o Canvas raiz do objeto selecionado se ele pertencer a um Canvas em modo Tela, calcula o quadro onde ele é mostrado (o do simulador ou a resolução de referência enquadrada na visão), a escala do Canvas e os retângulos de seus elementos. |
| `const RecolectorCanvas::ElementoCanvas * elementoDe(const GameObject * objeto) const` | Retorna o elemento resolvido do Canvas que corresponde ao objeto indicado, ou `nullptr` se não constar. |
| `void terminarArrastre(EditorController & editor,SceneRegistry * registro)` | Fecha o arrasto em andamento e, se os dados do `RectTransformUI` mudaram em relação ao início, executa um `AjustarRectUIComando` com os valores inicial e final. |

#### `enum HerramientaCanvas::Arrastre`

Tipo de arraste em andamento da ferramenta de Canvas: `Nada`, `Mover`, `Asa` ou `Pivote`.

### [`Scenes/Editor/HerramientaCanvas.cpp`](../../FunshiEngineGL/src/Scenes/Editor/HerramientaCanvas.cpp)

#### Funções livres e internas

| Função | Descrição |
|---|---|
| `float lado(float inicio,float largo,int cual)` | Retorna a coordenada na visão de um lado da alça: `inicio` se `cual` for negativo, `inicio + largo` se for positivo e o ponto médio se for 0. |
| `ImGuiMouseCursor cursorDe(LadosAsaUI lados)` | Retorna o cursor de redimensionamento do ImGui que corresponde à alça: vertical, horizontal ou diagonal de acordo com os lados que ela move. |
| `ImU32 colorAcento(const float c[4],float alfa)` | Converte a cor RGBA informada em um `ImU32`, multiplicando seu alfa por `alfa`. |

### [`Scenes/Editor/HerramientaCanvas3D.h`](../../FunshiEngineGL/src/Scenes/Editor/HerramientaCanvas3D.h)

#### `class HerramientaCanvas3D`

Ferramenta de edição de Canvas nos modos Câmera e Mundo dentro da cena 3D: um clique seleciona o elemento sob o mouse no Canvas atingido mais próximo (com a mesma regra de nível do modo Tela) ou o Canvas se cair em uma zona vazia, e arrastar o elemento selecionado o move sobre o plano do Canvas, registrando a alteração no histórico de desfazer.

| Função | Descrição |
|---|---|
| `bool procesar(EditorController & editor,SceneRegistry * registro,const VistaEscena & vista,CameraComponent * camaraEditor,ListaDE<GameObject * > * objetos,GameObject * camaraJuego)` | Processa o mouse antes da seleção por clique da cena: durante um arraste, move o elemento sobre o plano do Canvas e o encerra ao soltar; com um clique, busca os Canvas atingidos pelo raio, escolhe o elemento ou Canvas correspondente, seleciona-o e inicia o arraste. Retorna `true` se o mouse deste frame pertence à ferramenta. |
| `void reiniciar()` | Cancela o arrasto em andamento sem registrá-lo. |
| `bool rayo(const VistaEscena & vista,CameraComponent * camara,glm::vec3 & origen,glm::vec3 & direccion) const` | Calcula o raio do mouse em coordenadas do mundo a partir da câmera do editor e da visão de cena. Retorna `false` se não houver câmera, se a visão não for válida ou se não for possível construir o raio. |
| `void terminarArrastre(EditorController & editor,SceneRegistry * registro)` | Fecha o arrasto em andamento e, se os dados do `RectTransformUI` mudaram, executa um `AjustarRectUIComando` com os valores inicial e final. |

### [`Scenes/Editor/HerramientaCanvas3D.cpp`](../../FunshiEngineGL/src/Scenes/Editor/HerramientaCanvas3D.cpp)

#### Funções livres e internas

| Função | Descrição |
|---|---|
| `bool pixelEnPlano(const PlanoCanvas & plano,const glm::vec3 & origen,const glm::vec3 & direccion,float & x,float & y)` | Intercepta o raio com o plano do Canvas e escreve em `x` e `y` o pixel do Canvas correspondente, mesmo que fique fora de seu retângulo. Retorna `false` se o raio não interceptar o plano. |

### [`Scenes/Editor/HerramientaTerreno.h`](../../FunshiEngineGL/src/Scenes/Editor/HerramientaTerreno.h)

#### `class HerramientaTerreno`

Ferramenta de pincéis de terreno na cena, ativa enquanto o painel do Terreno do objeto selecionado permanece expandido e há um pincel escolhido. Leva o raio do mouse ao espaço local do terreno, aplica o pincel ao manter o clique (Shift inverte o modo, Ctrl + clique com Fijar captura a altura, `[` e `]` alteram o raio, Esc solta o pincel) e registra cada traço como um comando de desfazer.

| Função | Descrição |
|---|---|
| `bool activa() const` | Indica se a ferramenta esteve ativa no último frame processado. |
| `void marcarPanelAbierto()` | Marca que o painel do Terreno foi desenhado neste frame; é chamada pelo inspetor a cada frame. |
| `bool hayPincel() const` | Indica se há um pincel escolhido. |
| `void elegir(ModoPincelTerreno modo)` | Escolhe o modo de pincel indicado e ativa o pincel. |
| `void soltar()` | Solta o pincel e desativa a ferramenta. |
| `OpcionesPincelTerreno & opciones()` | Retorna as opções do pincel (modo, raio, camada, altura etc.) para modificá-las. |
| `const OpcionesPincelTerreno & opciones() const` | Retorna as opções do pincel em modo somente leitura. |
| `bool procesar(CameraComponent * camara,GameObject * seleccionado,SceneRegistry * escena,GestorComandos * comandos,Rendering::TerrenoRenderer * renderer,const VistaEscena & vista)` | Processa um frame da ferramenta: decide se ela fica ativa, encerra o traço se o objeto mudou, atende as teclas, intercepta o raio com o terreno tal como ele era ao iniciar o traço, mostra o anel do pincel no renderer e aplica o pincel enquanto o clique é mantido. Retorna `true` se consumiu o mouse, de modo que a cena não faça picking nem mova o gizmo. |
| `void terminarTrazo(GameObject * objeto,SceneRegistry * escena,GestorComandos * comandos)` | Fecha o traço em andamento e, se ele produziu alterações, executa um `PincelTerrenoComando` com as alterações de alturas e pintura resultantes; se o objeto não tiver terreno, cancela o traço. |

### [`Scenes/Editor/HerramientaTerreno.cpp`](../../FunshiEngineGL/src/Scenes/Editor/HerramientaTerreno.cpp)

#### Funções livres e internas

| Função | Descrição |
|---|---|
| `bool rayoLocal(CameraComponent * camara,GameObject * objeto,const VistaEscena & vistaEscena,Rayo & salida)` | Calcula o raio do mouse no espaço local do objeto, contando o mouse a partir do canto da visão e usando sua proporção; a direção não é normalizada. Retorna `false` se faltar a câmera ou o transform, se a visão não for válida ou se a direção for nula. |
| `ModoPincelTerreno invertido(ModoPincelTerreno modo)` | Retorna o modo de pincel oposto (subir e baixar, buraco e tapar); os demais modos são retornados sem alterações. |
| `glm::vec3 colorAnillo(const Terreno & terreno,const OpcionesPincelTerreno & o)` | Retorna a cor do anel do pincel de acordo com o modo: a cor da camada escolhida ao pintar e cores fixas para buraco, cobrir, rebaixar e os demais modos. |

### [`Scenes/Editor/HerramientaTilemap.h`](../../FunshiEngineGL/src/Scenes/Editor/HerramientaTilemap.h)

#### `class HerramientaTilemap`

Ferramenta de pintura de tilemaps na cena com os modos pincel, borracha, preenchimento e retângulo, além de seleção retangular de células com Shift. Intersecta o raio do mouse com o plano Z = 0 da camada no espaço local e registra cada traço e cada exclusão de seleção como um `PintarTilesComando`; seu estado é compartilhado pelo painel do inspetor e pela cena por meio do `EditorController`.

| Função | Descrição |
|---|---|
| `bool activa() const` | Indica se a ferramenta esteve ativa no último frame processado. |
| `void marcarPanelAbierto()` | Marca que o painel do Tilemap foi desenhado neste frame; é chamada pelo inspetor a cada frame. |
| `void pausar()` | Pausa a ferramenta: desativa-a, remove a seleção de células e descarta o traço em andamento sem registrá-lo. |
| `void retomar()` | Retoma a ferramenta após uma pausa. |
| `bool pausado() const` | Indica se a ferramenta se encontra em pausa. |
| `bool haySeleccion() const` | Indica se há uma seleção retangular de células. |
| `void limpiarSeleccion()` | Remove a seleção de células. |
| `void setSeleccion(CeldaTilemap a,CeldaTilemap b)` | Define a seleção retangular entre as células `a` e `b`. |
| `bool borrarSeleccion(GameObject * objeto,SceneRegistry * escena,GestorComandos * comandos)` | Apaga os tiles da seleção na camada ativa como um único `PintarTilesComando` e remove a seleção. Retorna `false` se não houver seleção, tilemap ou gerenciador de comandos, ou se não havia tiles a apagar. |
| `Modo modo() const` | Retorna o modo atual da ferramenta. |
| `void setModo(Modo valor)` | Altera o modo da ferramenta. |
| `std::uint32_t tile() const` | Retorna o identificador do tile com o qual se pinta. |
| `void setTile(std::uint32_t valor)` | Altera o identificador do tile com o qual se pinta. |
| `int capa() const` | Retorna o índice da camada ativa. |
| `void setCapa(int valor)` | Altera a camada ativa; os valores negativos são convertidos em 0. |
| `bool procesar(CameraComponent * camara,GameObject * seleccionado,SceneRegistry * escena,GestorComandos * comandos,const VistaEscena & vista,ImDrawList * drawList=nullptr)` | Processa um frame da ferramenta: destaca a área da camada ativa, decide se ela fica ativa (painel aberto, sem pausa e sem gizmo de camada), atende Esc, a seleção com Shift e a pintura de acordo com o modo, acumulando as alterações do traço e aplicando o retângulo ao soltar. Retorna `true` se consumiu o mouse. |
| `void terminarTrazo(GameObject * objeto,SceneRegistry * escena,GestorComandos * comandos)` | Termina o traço e, se ele tiver alterações, executa um `PintarTilesComando` com elas sobre o objeto indicado; em seguida esvazia o traço. |
| `void cortarTrazo()` | Descarta o traço e a seleção em andamento sem registrar nenhum comando. |

#### `enum HerramientaTilemap::Modo`

Modo da ferramenta de tilemap: `Pincel`, `Borrador`, `Relleno` ou `Rectangulo`.

### [`Scenes/Editor/HerramientaTilemap.cpp`](../../FunshiEngineGL/src/Scenes/Editor/HerramientaTilemap.cpp)

#### `struct (anônimo)::Matrices`

Matrizes e dados para pintar um tilemap na cena: vista por projeção, matriz de modelo da camada, raio do mouse no espaço local, se o raio é válido e a visualização da cena.

#### Funções livres e internas

| Função | Descrição |
|---|---|
| `bool calcular(CameraComponent * camara,GameObject * objeto,const Tilemap * tilemap,int indiceCapa,const VistaEscena & vistaEscena,Matrices & m)` | Calcula em `m` a matriz de vista por projeção, a matriz de modelo do objeto combinada com a da camada e o raio do mouse no espaço local normalizado. Retorna `false` se faltar a câmera ou o transform ou se a vista não for válida; se apenas o raio falhar, retorna `true` com o raio marcado como não válido. |
| `bool aPantalla(const Matrices & m,glm::vec3 local,ImVec2 & salida)` | Projeta um ponto local da camada para coordenadas de tela dentro da vista. Retorna `false` se o ponto ficar atrás da câmera. |
| `void dibujarCeldas(const Matrices & m,ImDrawList * lista,int x0,int y0,int x1,int y1,ImU32 color,float grosor)` | Desenha, recortado à vista, o contorno do retângulo de células [`x0`, `x1`] × [`y0`, `y1`] da camada com a cor e a espessura indicadas. |
| `void dibujarAreaCapa(const Matrices & m,ImDrawList * lista,const CapaTilemap & capa,bool gizmoActivo)` | Realça o retângulo completo da camada ativa com um preenchimento suave, uma grade com passo adaptativo de acordo com o tamanho na tela, uma borda destacada e um rótulo de canto, recortado à vista. |

### [`Scenes/Editor/MenuContextualViewportGUI.h`](../../FunshiEngineGL/src/Scenes/Editor/MenuContextualViewportGUI.h)

#### `struct MenuContextualViewportGUI::Contexto`

Dados de que o menu de contexto do viewport precisa: gerenciador de GUI, controlador do editor, registro da cena, se o modo jogo se encontra ativo, ponteiros para os indicadores de menu ativo, janela de câmeras aberta e abertura solicitada do menu, posição onde abri-lo e callbacks para criar um objeto simples ou uma câmera.

#### Funções livres e internas

| Função | Descrição |
|---|---|
| `void dibujar(const Contexto & ctx)` | Abre e desenha o menu de contexto do viewport na posição indicada: criar um objeto simples, uma câmera ou um elemento de interface, mostrar ou ocultar painéis do editor (incluindo os de mods) publicando eventos, restaurar painéis e mostrar ou ocultar a interface. Não faz nada no modo de jogo ou se faltarem dados. |

### [`Scenes/Editor/ModoViewport.h`](../../FunshiEngineGL/src/Scenes/Editor/ModoViewport.h)

#### `enum ModoViewport`

Modo de interação do clique esquerdo sobre o viewport da cena: `Seleccion` (seleciona ou manipula o gizmo) ou `Pan` (arrastar desloca a câmera).

#### Funções livres e internas

| Função | Descrição |
|---|---|
| `inline bool esPan(ModoViewport modo)` | Indica se o modo do viewport é `Pan`. |
| `inline bool superoUmbralArrastre(float acumuladoPx)` | Indica se o deslocamento acumulado do mouse é finito e alcança o limiar de arrasto em pixels. |
| `inline void desplazamientoMundo(float dxPx,float dyPx,bool ortografica,float orthoSize,float altoViewportPx,float sensibilidadMovimiento,float & outDerecha,float & outArriba)` | Converte um deslocamento do mouse em pixels em um deslocamento de câmera (direita, cima) no sentido contrário: em projeção ortográfica escala de acordo com o tamanho ortográfico e a altura do viewport, e em perspectiva de acordo com a sensibilidade de movimento. Com entradas não finitas retorna 0. |

### [`Scenes/Editor/OpcionesVistaEscena.h`](../../FunshiEngineGL/src/Scenes/Editor/OpcionesVistaEscena.h)

#### `struct OpcionesVistaEscena`

Opções da barra da visualização da cena: desenho sombreado ou em malha, grade, gizmos (setas, guia de eixo e marcadores) e quadro de estatísticas de desempenho.

#### `struct AyudasVistaEscena`

Auxílios do editor desenhados pela passada principal conforme as opções da vista: grade, gizmos e visualização em malha.

#### Funções livres e internas

| Função | Descrição |
|---|---|
| `inline AyudasVistaEscena resolverAyudasVistaEscena(const OpcionesVistaEscena & opciones,bool modoJuego,bool mallaDisponible)` | Calcula as ajudas a desenhar a partir das opções da vista: no modo de jogo todas ficam desativadas e a vista em malha só é ativada se o backend puder desenhar arestas. |

### [`Scenes/Editor/OperacionGizmo.h`](../../FunshiEngineGL/src/Scenes/Editor/OperacionGizmo.h)

#### `enum OperacionGizmo`

Operação do gizmo com os mesmos valores das máscaras do ImGuizmo, que são persistidos na configuração: `Ninguna`, `Trasladar`, `Rotar`, `Escalar` e `Universal`.

#### Funções livres e internas

| Função | Descrição |
|---|---|
| `OperacionGizmo operacionDesdeNumero(int valor)` | Converte o número persistido em uma `OperacionGizmo`; um valor desconhecido retorna `Trasladar`. |
| `int numeroDeOperacion(OperacionGizmo operacion)` | Retorna o número persistido da operação do gizmo. |

### [`Scenes/Editor/RastreadorCambiosEscena.h`](../../FunshiEngineGL/src/Scenes/Editor/RastreadorCambiosEscena.h)

#### `class RastreadorCambiosEscena`

Subsistema exclusivo do editor que rastreia as alterações da cena: inscreve-se no bus de eventos para marcar alterações não salvas ou edições durante a simulação, monitora os arquivos da cena em disco para detectar alterações externas e oferece uma guarda RAII que suspende o rastreamento durante o carregamento.

| Função | Descrição |
|---|---|
| `static GuardCarga guardCargaDe(RastreadorCambiosEscena * rastreador)` | Retorna uma guarda de carregamento sobre a flag do rastreador indicado, ou uma guarda inerte se ele for nulo. |
| `RastreadorCambiosEscena(EventBus & events,std::function<bool ()> enSimulacion,std::function<bool ()> enModoJuego)` | Construtor: cria o monitor de arquivos e inscreve-se no bus de eventos para que a criação, a exclusão, a realocação ou a alteração de componentes marquem a cena com alterações não salvas, ou como editada durante a depuração se houver simulação fora do modo jogo; ignora os eventos durante o carregamento. |
| `~RastreadorCambiosEscena()` | Destrutor: cancela a inscrição no bus de eventos e limpa a flag de alterações do observador. |
| `GuardCarga guardCarga()` | Retorna uma guarda de carregamento sobre a flag própria. |
| `VigilanteEscenaExterna * vigilante()` | Retorna o observador de alterações externas da cena. |
| `const VigilanteEscenaExterna * vigilante() const` | Retorna o observador de alterações externas da cena em modo somente leitura. |
| `bool actualizarFrame(float dt,bool enSimulacion,bool gizmoEnUso,std::size_t tamUndo,SceneRegistry * registry,ListaDE<GameObject * > * objetos)` | Avalia uma vez por frame se há alterações (gizmo em uso, mudança no tamanho do histórico de desfazer ou objetos marcados), registrando-as como alterações não salvas ou como edição em depuração conforme haja simulação, e consulta o monitor em disco. Retorna `true` se for preciso recarregar a cena imediatamente; durante a simulação, deixa a recarga marcada para mais tarde. |
| `void configurarDisco(const std::string & directorioMemory,const std::string & rutaEscenaTxt,const std::string & directorioEscena)` | Configura os caminhos que o observador vigia (pasta `Memory`, arquivo da cena e sua pasta) e reinicia as alterações não salvas e a marca de recarga externa. |
| `void registrarGuardado(std::size_t tamUndo)` | Registra que a cena foi salva: limpa as alterações não salvas, marca o disco como sincronizado, anula a marca de recarga externa e as marcas de edição e armazena o tamanho atual do histórico. |
| `void registrarCarga(std::size_t tamUndo)` | Registra que a cena foi carregada: limpa as marcas de edição e armazena o tamanho atual do histórico. |
| `void registrarRecarga()` | Registra que a cena foi recarregada do disco: limpa as alterações não salvas, marca o disco como sincronizado e anula a marca de recarga externa. |
| `bool tieneCambiosSinGuardar() const` | Indica se a cena tem alterações não salvas segundo o observador. |
| `void fijarCambiosSinGuardar(bool dirty)` | Marca ou desmarca a cena com alterações não salvas no observador. |
| `void limpiarBanderaDirty()` | Limpa a flag de alterações do observador. |
| `bool recargaExternaPendiente() const` | Indica se ficou marcada uma recarga do disco detectada durante a simulação, a ser realizada ao pará-la. |
| `void setRecargaExternaPendiente(bool v)` | Define a marca de recarga externa a partir do disco. |
| `bool cambiosAntesDeSimulacion() const` | Indica se havia alterações não salvas antes de iniciar a simulação. |
| `void setCambiosAntesDeSimulacion(bool v)` | Define se havia alterações não salvas antes de iniciar a simulação. |
| `bool edicionEnDepuracion() const` | Indica se a cena foi editada durante a simulação no modo de depuração. |
| `void setEdicionEnDepuracion(bool v)` | Define se a cena foi editada durante a simulação no modo de depuração. |
| `std::size_t ultimoTamUndo() const` | Retorna o último tamanho registrado do histórico de desfazer. |
| `void setUltimoTamUndo(std::size_t v)` | Define o último tamanho registrado do histórico de desfazer. |

#### `class RastreadorCambiosEscena::GuardCarga`

Guarda RAII que define como `true` a flag de carregamento de cena durante sua vida e restaura o valor anterior ao ser destruída; só pode ser movida.

| Função | Descrição |
|---|---|
| `explicit GuardCarga(bool * b)` | Construtor: se a flag não for nula, guarda seu valor e a define como `true`. |
| `~GuardCarga()` | Destrutor: restaura o valor anterior da flag se a guarda a controla. |
| `GuardCarga(const GuardCarga &) = delete` | Construtor de cópia excluído: `GuardCarga` não pode ser copiado. |
| `GuardCarga & operator =(const GuardCarga &) = delete` | Operador de atribuição por cópia excluído: `GuardCarga` não pode ser copiado. |
| `GuardCarga(GuardCarga && otro)` | Construtor de movimento: assume o controle da flag de `otro`, que deixa de restaurá-la. |
| `GuardCarga & operator =(GuardCarga &&) = delete` | Operador de atribuição por movimento excluído: `GuardCarga` não pode ser reatribuído. |

### [`Scenes/Editor/RastreadorCambiosEscena.cpp`](../../FunshiEngineGL/src/Scenes/Editor/RastreadorCambiosEscena.cpp)

#### Funções livres e internas

| Função | Descrição |
|---|---|
| `bool hayAlgunObjetoDirty(SceneRegistry * registry,ListaDE<GameObject * > * objetos)` | Indica se a raiz ou algum objeto da lista tem a marca de modificado. |

### [`Scenes/Editor/RayoPantalla.h`](../../FunshiEngineGL/src/Scenes/Editor/RayoPantalla.h)

#### `struct Rayo`

Raio em coordenadas do mundo com origem e direção unitária; é usado pelo picking de objetos, pela pintura de tiles e pelo arraste de arquivos para saber o que há sob o mouse.

#### Funções livres e internas

| Função | Descrição |
|---|---|
| `bool desdePixel(float x,float y,float ancho,float alto,const glm::mat4 & vista,const glm::mat4 & proyeccion,Rayo & salida)` | Calcula em `salida` o raio que passa pelo pixel (`x`, `y`) de uma tela de `ancho` × `alto` com origem no canto superior esquerdo, desprojetando os planos próximo e distante com a inversa de projeção vezes vista. Retorna `false` se a tela estiver vazia, a matriz for singular ou a direção for nula. |
| `bool cortarPlano(const Rayo & rayo,const glm::vec3 & normal,float distancia,glm::vec3 & punto)` | Calcula em `punto` a interseção do raio com o plano `dot(normal, p) = distancia`. Retorna `false` se o raio for paralelo ao plano ou o corte ficar atrás da origem. |

### [`Scenes/Editor/ReglasSimulacion.h`](../../FunshiEngineGL/src/Scenes/Editor/ReglasSimulacion.h)

#### Funções livres e internas

| Função | Descrição |
|---|---|
| `inline bool debeRestaurarSnapshotAlDetener(bool eraModoJuego,bool cambioDeEscena)` | Indica se, ao parar a simulação, o snapshot tirado ao iniciá-la é restaurado; retorna sempre `true`, tanto no modo de jogo quanto no modo de depuração e com ou sem mudança de cena. |

### [`Scenes/Editor/SeleccionMultiple.h`](../../FunshiEngineGL/src/Scenes/Editor/SeleccionMultiple.h)

#### Funções livres e internas

| Função | Descrição |
|---|---|
| `template<typename T> bool contiene(const std::vector<T> & lista,const T & valor)` | Indica se a lista contém o valor. |
| `template<typename T> void agregar(std::vector<T> & lista,const T & valor)` | Adiciona o valor ao final da lista se ele ainda não estiver incluído. |
| `template<typename T> bool quitar(std::vector<T> & lista,const T & valor)` | Remove o valor da lista. Retorna `true` se ele constava nela. |
| `template<typename T> bool alternar(std::vector<T> & lista,const T & valor)` | Remove o valor se ele estiver presente ou o adiciona ao final se não estiver. Retorna `true` se ele ficou adicionado. |
| `template<typename T> std::vector<T> calcularRango(const std::vector<T> & ordenVisible,const T & ancla,const T & destino)` | Retorna os elementos de `ordenVisible` entre `ancla` e `destino`, ambos incluídos e em ordem visível; se a âncora não constar, retorna apenas o destino e, se o destino não constar, retorna uma lista vazia. |
| `template<typename T,typename EsDescendienteFn> std::vector<T> filtrarRaices(const std::vector<T> & seleccion,EsDescendienteFn && esDescendiente)` | Retorna os elementos da seleção que não descendem de outro elemento selecionado, sem repetição, segundo a função `esDescendiente`. |

### [`Scenes/Editor/TransicionViewport.h`](../../FunshiEngineGL/src/Scenes/Editor/TransicionViewport.h)

#### `struct TransicionViewport::RectViewport`

Retângulo de um viewport em pixels (posição e tamanho) usado na transição entre o painel da cena e a tela cheia.

| Função | Descrição |
|---|---|
| `bool valido() const` | Indica se o retângulo tem largura e altura maiores que 1 pixel. |

#### Funções livres e internas

| Função | Descrição |
|---|---|
| `inline float smoothstep(float t)` | Aplica a curva smoothstep ao valor limitado a [0, 1]; retorna 0 se o valor não for finito. |
| `inline float avanzar(float actual,float objetivo,float dt,float duracion=kDuracionSeg)` | Avança o progresso da transição de `actual` em direção a `objetivo` (ambos recortados para [0, 1]) a uma velocidade de `dt / duracion`, sem ultrapassá-lo. Com valores não finitos ou uma duração não positiva, salta para o alvo; com `dt` não positivo, não avança. |
| `inline RectViewport interpolar(const RectViewport & panel,const RectViewport & completo,float t)` | Interpola entre o retângulo do painel e o da tela cheia de acordo com `t` suavizado com smoothstep. |
| `inline bool enCurso(float t)` | Indica se a transição se encontra em andamento, ou seja, se `t` é finito e fica estritamente entre 0 e 1. |

### [`Scenes/Editor/VentanaAccionesJuegoGUI.h`](../../FunshiEngineGL/src/Scenes/Editor/VentanaAccionesJuegoGUI.h)

#### Funções livres e internas

| Função | Descrição |
|---|---|
| `void dibujar(bool & abierta,MapaAccionesJuego & mapa,const std::function<bool ()> & guardar,const std::function<void (const std::string &)> & mostrarMensaje)` | Desenha a janela de ações de jogo: predefinições (FPS, plataformas, vista de cima) que são aplicadas e salvas ao serem clicadas, botão de salvar e a lista editável de ações com seu nome, tipo (digital ou eixo) e atribuições de dispositivo, código, componente e escala, incluindo a captura de teclas. Não faz nada se a janela estiver fechada. |

### [`Scenes/Editor/VentanaGitGUI.h`](../../FunshiEngineGL/src/Scenes/Editor/VentanaGitGUI.h)

#### `class VentanaGit`

Janela "Git do projeto" do editor: ativa um repositório, salva versões, configura o autor, conecta-se a um remoto ou cria um no GitHub, envia, traz alterações e mostra o histórico. As operações do git são executadas na thread de `ControlVersiones::ServicioGit` e a janela mostra o último estado lido.

| Função | Descrição |
|---|---|
| `void fijarProyecto(const std::string & carpeta,const std::string & nombre)` | Associa a janela à pasta e ao nome do projeto aberto; se mudarem, atualiza a pasta do serviço git e reinicia o estado e os campos da janela. |
| `void fijarGuardarProyecto(std::function<void ()> guardar)` | Atribui a função que salva a cena e o projeto antes de salvar uma versão. |
| `void dibujar(bool & abierta,bool jugando,const std::function<void (const std::string &)> & mostrarMensaje)` | Desenha a janela se estiver aberta: solicita o estado inicial ao serviço git, avisa uma vez o resultado de cada operação concluída e mostra o estado do repositório com os controles de cada operação, desabilitados enquanto o serviço estiver ocupado; com `jugando` não permite salvar nem trazer alterações. |

### [`Scenes/Editor/VentanaGitGUI.cpp`](../../FunshiEngineGL/src/Scenes/Editor/VentanaGitGUI.cpp)

#### Funções livres e internas

| Função | Descrição |
|---|---|
| `void recortar(std::string & s)` | Remove as quebras de linha, retornos de carro e espaços do final da string. |
| `void filaDato(const char * label,const char * valor)` | Desenha uma linha com um rótulo e seu valor como texto. |

### [`Scenes/Editor/VentanaRendimientoGUI.h`](../../FunshiEngineGL/src/Scenes/Editor/VentanaRendimientoGUI.h)

#### Funções livres e internas

| Função | Descrição |
|---|---|
| `void dibujar(bool & abierta,ConfigRendimiento & config,const std::function<bool ()> & guardar,const std::function<void (const std::string &)> & mostrarMensaje)` | Desenha a janela de desempenho: seletor de perfil (baixo, médio, alto ou personalizado), botões para salvar e restaurar valores padrão e seções com as opções de desenho, sombras, LOD, impostores, animação fora da câmera, física e camadas de colisão. Não faz nada se a janela estiver fechada. |

### [`Scenes/Editor/VentanaRendimientoGUI.cpp`](../../FunshiEngineGL/src/Scenes/Editor/VentanaRendimientoGUI.cpp)

#### Funções livres e internas

| Função | Descrição |
|---|---|
| `void sinEfecto()` | Desenha junto ao controle anterior a marca "(sin efecto)" que indica que essa opção de desempenho não tem efeito no motor. |
| `bool editarCapas(ConfigRendimiento::Fisica & f)` | Desenha a seção de camadas de colisão: o nome de cada camada e a matriz triangular de caixas que indica quais pares de camadas colidem, com botões para adicionar e remover camadas. Retorna `true` se algo mudou. |

### [`Scenes/Editor/VistaEscena.h`](../../FunshiEngineGL/src/Scenes/Editor/VistaEscena.h)

#### `struct VistaEscena`

Zona da tela onde a cena é vista (o painel de visualização da cena ou a janela inteira) com sua posição, tamanho e se o mouse se encontra sobre a cena; é usada pelas ferramentas que trabalham com o mouse sobre a cena.

| Função | Descrição |
|---|---|
| `bool valida() const` | Indica se a vista tem largura e altura maiores que 1 pixel. |
| `float aspecto() const` | Retorna a proporção largura/altura da vista. |

### [`Scenes/Editor/Zoom2D.h`](../../FunshiEngineGL/src/Scenes/Editor/Zoom2D.h)

#### Funções livres e internas

| Função | Descrição |
|---|---|
| `inline float aplicar(float orthoSize,float yoffset)` | Calcula o novo tamanho ortográfico da câmera 2D ao aplicar zoom com a roda, multiplicando-o por 0.9 elevado ao deslocamento e limitando-o a [0.1, 200]. Com deslocamento 0, entradas não finitas ou tamanho não positivo, retorna o valor atual. |

## Scenes/Indice

Cenas disponíveis para um jogo em execução (Play no editor ou jogo exportado) e troca de cena solicitada pelos scripts. `CatalogoEscenasJuego` constrói a lista de cenas com seus arquivos e câmera ativa a partir do índice do projeto ou do `Escenas.json` do jogo exportado, e `CambioEscenaJuego` registra a cena aberta e a solicitação de troca para o final do quadro; nenhum deles depende do OpenGL nem do editor.

### [`Scenes/Indice/CambioEscenaJuego.h`](../../FunshiEngineGL/src/Scenes/Indice/CambioEscenaJuego.h)

#### `class CambioEscenaJuego`

Estado das cenas de um jogo em execução: catálogo, cena inicial, cena aberta e a troca solicitada para o final do quadro. Aceita apenas a primeira solicitação de cada quadro (as seguintes retornam `false` e são informadas por `std::cerr`) e pode consultar uma função de disponibilidade antes de aceitar uma cena.

| Função | Descrição |
|---|---|
| `void fijarDisponible(Disponible disponible)` | Registra a função que indica se uma cena do catálogo pode ser aberta (por exemplo, se tem arquivos salvos). |
| `void iniciar(CatalogoEscenasJuego::Catalogo catalogo)` | Começa um jogo com o catálogo fornecido: a cena aberta e inicial é `catalogo.actual` e qualquer solicitação é descartada. |
| `void terminar()` | Termina o jogo esvaziando catálogo, cenas inicial e aberta e a solicitação pendente. |
| `bool enJuego() const` | Retorna `true` se houver um jogo em execução. |
| `bool solicitar(const std::string & nombreOId)` | Solicita passar ao final do quadro para a cena indicada por nome (sem diferenciar maiúsculas) ou id; serve também a cena aberta para recarregá-la. Retorna `false`, informando o motivo por `std::cerr`, se não houver jogo, se a cena não existir, se já houver uma solicitação no quadro ou se não estiver disponível. |
| `bool solicitarIndice(int indice)` | Solicita passar para a cena da posição `indice` do catálogo. Retorna `false` se o índice estiver fora do intervalo ou se a solicitação for rejeitada. |
| `bool recargar()` | Solicita carregar novamente a cena aberta desde o início. Retorna `false` se não houver cena aberta ou se a solicitação for rejeitada. |
| `bool hayPendiente() const` | Retorna `true` se há uma troca de cena solicitada. |
| `std::string tomarPendiente()` | Retorna o id da cena solicitada (vazio se não houver) e apaga a solicitação. |
| `void fijarActual(const std::string & id)` | Registra o id da cena que ficou aberta. |
| `const CatalogoEscenasJuego::Catalogo & catalogo() const` | Retorna o catálogo de cenas do jogo. |
| `const std::string & inicioId() const` | Retorna o id da cena com a qual o jogo começou. |
| `const std::string & actualId() const` | Retorna o id da cena aberta. |
| `const std::string & actualNombre() const` | Retorna o nome da cena aberta, ou uma string vazia se não houver. |
| `int actualIndice() const` | Retorna a posição da cena aberta no catálogo, ou -1 se não houver. |
| `int cantidad() const` | Retorna a quantidade de cenas do catálogo. |
| `const std::string & nombre(int indice) const` | Retorna o nome da cena na posição `indice`, ou uma string vazia se ficar fora do intervalo. |
| `const std::string & nombreDe(const std::string & id) const` | Retorna o nome da cena com esse id, ou uma string vazia se não existir. |
| `bool existe(const std::string & nombreOId) const` | Retorna `true` se houver uma cena com esse nome (sem diferenciar maiúsculas) ou id. |

### [`Scenes/Indice/CatalogoEscenasJuego.h`](../../FunshiEngineGL/src/Scenes/Indice/CatalogoEscenasJuego.h)

#### `struct CatalogoEscenasJuego::Escena`

Cena do catálogo de jogo: id, nome, caminho do índice de objetos, pasta de objetos e id da câmera ativa (-1 se não houver).

#### `struct CatalogoEscenasJuego::Catalogo`

Lista de cenas de um jogo e o id da cena aberta.

#### Funções livres e internas

| Função | Descrição |
|---|---|
| `const Escena * porId(const Catalogo & catalogo,const std::string & id)` | Retorna a cena com esse id, ou `nullptr` se não existir. |
| `const Escena * actual(const Catalogo & catalogo)` | Retorna a cena aberta do catálogo, ou `nullptr`. |
| `const Escena * buscar(const Catalogo & catalogo,const std::string & nombreOId)` | Busca uma cena por nome sem diferenciar maiúsculas e, se não a encontrar, por id exato; retorna `nullptr` se não houver correspondência. |
| `Catalogo desdeIndice(const IndiceEscenas::Indice & indice,const std::string & actual,const std::map<std::string,int> & camaras,std::string (* prefijoAbsoluto)(const std::string & proyecto,const std::string & relativo),const std::string & proyecto)` | Constrói o catálogo de um projeto do editor a partir de seu índice: para cada cena calcula com `prefijoAbsoluto` os caminhos de seu índice de objetos e pasta e obtém sua câmera ativa de `camaras`. |
| `nlohmann::json exportadoAJson(const IndiceEscenas::Indice & indice,const std::map<std::string,int> & camaras)` | Retorna o JSON de `Escenas.json` de um jogo exportado: número de formato, id da cena inicial e a lista de cenas com id, nome e câmera ativa. |
| `bool leerExportado(const std::string & carpetaScenes,Catalogo & out,std::string & error)` | Lê as cenas de um jogo exportado a partir de `Escenas.json` em `carpetaScenes` (ou, se não existir, uma única cena a partir de `Scene.db`), descartando entradas com id inválido ou sem nome, e deixa aberta a cena inicial. Retorna `false` com o motivo em `error` se não houver cenas utilizáveis ou se o JSON for ilegível. |

### [`Scenes/Indice/CatalogoEscenasJuego.cpp`](../../FunshiEngineGL/src/Scenes/Indice/CatalogoEscenasJuego.cpp)

#### Funções livres e internas

| Função | Descrição |
|---|---|
| `std::string minusculas(std::string s)` | Retorna a string convertida em minúsculas. |
| `bool idValido(const std::string & id)` | Retorna `true` se o id tem entre 1 e 32 caracteres, todos alfanuméricos, `-` ou `_`. |
| `std::string conBarra(const std::string & ruta)` | Retorna o caminho terminado em `/`, acrescentando-a se ainda não terminar em `/` ou `\`; um caminho vazio é retornado igual. |
| `std::string textoDe(const nlohmann::json & j,const char * clave)` | Retorna o valor de texto da chave no objeto JSON, ou uma string vazia se faltar ou não for texto. |
| `int camaraDe(const std::map<std::string,int> & camaras,const std::string & id)` | Retorna a câmera ativa registrada para a cena `id`, ou -1 se não houver. |

## Scenes/Juego

Serviços da cena de jogo compartilhados entre o modo Play do editor e o runtime exportado. Gerencia as câmeras ativa e de edição, a fila de compilação de scripts com seus avisos de progresso, a sincronização das propriedades globais de cena com iluminação e física, e a interface do jogo: interfaces web, HUD nativo, conversão de Canvas em widgets e posicionamento e entrada de Canvas nos modos câmera e mundo.

### [`Scenes/Juego/AplicadorPropiedadesEscena.h`](../../FunshiEngineGL/src/Scenes/Juego/AplicadorPropiedadesEscena.h)

#### `class AplicadorPropiedadesEscena`

Sincroniza as propriedades globais da raiz da cena com os sistemas do jogo: cor de fundo 2D, luz ambiente em `LightSystem` e gravidade em `PhysicsEngine`. Lembra a última gravidade aplicada para não defini-la novamente enquanto a cena, o motor físico ou o valor não mudarem.

| Função | Descrição |
|---|---|
| `PropiedadesEscena * propiedades(SceneRegistry * registry) const` | Retorna o componente `PropiedadesEscena` da raiz de `registry`, ou `nullptr` se não existir. |
| `void colorFondo(SceneRegistry * registry,DimensionProyecto dimension,const Apariencia & apariencia,float out[3]) const` | Escreve em `out` a cor de fundo: em projetos 2D cujas propriedades de cena definem um fundo próprio, usa essa cor; caso contrário, o fundo efetivo da `Apariencia`. |
| `void aplicar(SceneRegistry * registry,LightSystem & lightSystem,PhysicsEngine * physics)` | Aplica a luz ambiente das propriedades da cena a `lightSystem` e, se houver motor físico, define a gravidade apenas quando o motor, as propriedades ou o vetor de gravidade mudam em relação à última aplicação. Não faz nada se a raiz não tiver propriedades. |
| `void reiniciarCache()` | Esquece o motor físico, as propriedades e a gravidade sincronizados, de modo que a próxima chamada a `aplicar` volta a fixar a gravidade. |

### [`Scenes/Juego/CameraFrameSafety.h`](../../FunshiEngineGL/src/Scenes/Juego/CameraFrameSafety.h)

#### Funções livres e internas

| Função | Descrição |
|---|---|
| `inline CameraComponent * validarCamara(const SceneRegistry * escena,GameObject * propietario,CameraComponent * camara)` | Retorna `camara` apenas se a cena contiver `propietario` e o `CameraComponent` desse objeto for exatamente `camara`; em qualquer outro caso, ou se algum argumento for nulo, retorna `nullptr`. |

### [`Scenes/Juego/Canvas3D.h`](../../FunshiEngineGL/src/Scenes/Juego/Canvas3D.h)

#### `enum Canvas3D::Modo`

Modo de desenho de um Canvas: `Pantalla` (sobreposto à vista), `Camara` (em um plano diante de uma câmera) ou `Mundo` (no plano XY local de seu objeto).

#### `struct Canvas3D::Impacto`

Interseção do raio do mouse com um Canvas 3D: o objeto Canvas, o pixel (`x`, `y`) de sua superfície e a distância `t` ao longo do raio.

#### Funções livres e internas

| Função | Descrição |
|---|---|
| `int modoDe(GameObject & canvas)` | Retorna o modo do componente `Canvas` do objeto; `Pantalla` se ele não tiver Canvas ou se o valor salvo não for `Camara` nem `Mundo`. |
| `std::vector<GameObject * > recolectarPantalla(ListaDE<GameObject * > * objetos,SceneRegistry * registro=nullptr)` | Retorna os Canvas raiz da cena em modo `Pantalla`, na ordem de desenho de `RecolectorCanvas`. Com `registro` (o dono de `objetos`) percorre sua vista de `Canvas`. |
| `std::vector<GameObject * > recolectar(ListaDE<GameObject * > * objetos,SceneRegistry * registro=nullptr)` | Retorna os Canvas raiz da cena que são desenhados em 3D (modos `Camara` e `Mundo`), na ordem de desenho de `RecolectorCanvas`. Com `registro` (o dono de `objetos`) percorre sua vista de `Canvas`. |
| `void recolectarPorModo(ListaDE<GameObject * > * objetos,std::vector<GameObject * > & pantalla,std::vector<GameObject * > & escena,SceneRegistry * registro=nullptr)` | Faz uma única coleta de `RecolectorCanvas` e a reparte com uma partição estável: `pantalla` recebe os Canvas no modo `Pantalla` e `escena` os de `Camara` e `Mundo`, na mesma ordem que `recolectarPantalla` e `recolectar`. Substitui o conteúdo dos dois vetores e conserva sua capacidade. Com `registro` (o dono de `objetos`) percorre sua vista de `Canvas`. |
| `GameObject * camaraDe(GameObject & canvas,ListaDE<GameObject * > * objetos,GameObject * camaraJuego)` | Retorna o objeto cujo nome coincide com a câmera indicada no Canvas e que tem `CameraComponent`; se o Canvas não nomear nenhuma ou se ela não for encontrada, retorna `camaraJuego`. |
| `void tamano(GameObject & canvas,float anchoVista,float altoVista,float & ancho,float & alto)` | Calcula o tamanho em pixels da superfície do Canvas: a resolução de referência (mínimo 1) no modo `Mundo` e o tamanho da vista nos demais modos. |
| `bool plano(GameObject & canvas,GameObject * camara,float anchoVista,float altoVista,PlanoCanvas & salida)` | Calcula em `salida` o plano do Canvas no mundo: no modo `Mundo`, a partir da transformação global do objeto, e no modo `Camara`, diante da câmera, à distância do Canvas e não mais perto que o plano próximo. Retorna `false` se faltar o Canvas, a câmera ou a transformação, se o tamanho for vazio ou se o plano não for válido. |
| `void ordenarImpactos(std::vector<Impacto> & impactos)` | Ordena os impactos de forma estável: primeiro os de Canvas em modo `Camara` e, dentro de cada grupo, da menor para a maior distância. |
| `std::vector<Impacto> impactos(const std::vector<GameObject * > & canvases,ListaDE<GameObject * > * objetos,GameObject * camaraJuego,const GameObject * soloCamara,const glm::vec3 & origen,const glm::vec3 & direccion,float anchoVista,float altoVista)` | Retorna os Canvas de `canvases` que o raio intercepta, já ordenados. Os de modo `Camara` usam sua câmera ou `camaraJuego` e, se `soloCamara` for indicado, só contam os dessa câmera; os impactos mais distantes que o colisor mais próximo são descartados. |
| `float distanciaColisionador(ListaDE<GameObject * > * objetos,const glm::vec3 & origen,const glm::vec3 & direccion)` | Retorna a distância pelo raio até o colisor de esfera, cápsula ou cubo mais próximo, tratados como caixas alinhadas aos seus eixos locais e ignorando os objetos que pertencem a um Canvas. Retorna o máximo de `float` se não cortar nenhum. |

### [`Scenes/Juego/Canvas3D.cpp`](../../FunshiEngineGL/src/Scenes/Juego/Canvas3D.cpp)

#### Funções livres e internas

| Função | Descrição |
|---|---|
| `bool cortarCaja(const glm::vec3 & o,const glm::vec3 & d,const glm::vec3 & min,const glm::vec3 & max,float & t)` | Calcula a interseção de um raio com uma caixa alinhada aos eixos no espaço da caixa pelo método das faixas (slabs). Retorna `false` se não houver corte; se houver, deixa em `t` a distância de entrada, ou 0 se a origem estiver dentro. |

### [`Scenes/Juego/CapaInterfazJuego.h`](../../FunshiEngineGL/src/Scenes/Juego/CapaInterfazJuego.h)

#### `class CapaInterfazJuego`

Camada de HUD do jogo compartilhada entre o modo Play do editor e o runtime exportado: gerencia as interfaces web (por meio de `OverlayInterfaces`), o HUD nativo de Canvas no modo Tela e de `InterfazGrafica`, e os Canvas 3D projetados a partir da câmera ativa. Distribui a entrada do mouse e os toques entre as camadas, aplica margens seguras e o simulador de telefone, e desenha com um `UIRenderer` próprio.

| Função | Descrição |
|---|---|
| `CapaInterfazJuego(Rendering::Backend::IRenderBackend & backend,TextureManager * textureManager)` | Cria o `UIRenderer` sobre o backend de renderização e atribui a ele o gerenciador de texturas. |
| `~CapaInterfazJuego()` | Descarrega todas as vistas web das interfaces. |
| `void actualizarNativa(ListaDE<GameObject * > * objetos,bool habilitada,bool esEditor,const SimuladorTelefonoGUI * simuladorTelefono,CameraComponent * camaraActiva,GameObject * objetoCamaraActiva,const InputScripts * inputScripts=nullptr,SceneRegistry * registro=nullptr)` | Coleta os Canvas de tela, os Canvas 3D e as `InterfazGrafica` ativas e, se habilitada, constrói a entrada de interface a partir do ImGui (com o simulador de telefone ou as margens seguras) e os toques. Distribui a entrada de cima para baixo entre interfaces e Canvas, sincroniza o estado das camadas web e atualiza os Canvas 3D. Com `registro`, o dono de `objetos`, os Canvas saem da sua vista de `Canvas`. |
| `void actualizarCanvas3D(ListaDE<GameObject * > * objetos,const EntradaUI & entrada,Vec2UI raton,float anchoVista,float altoVista,bool capturado,CameraComponent * camaraActiva,GameObject * objetoCamaraActiva)` | Constrói e distribui os Canvas 3D com seu tamanho e, se o mouse não foi capturado por outra camada, lança um raio a partir da câmera ativa para entregar a entrada em pixels locais a cada Canvas atingido, em ordem; os demais recebem uma entrada bloqueada. |
| `void pintarNativa(ListaDE<GameObject * > * objetos,bool habilitada,bool esEditor,const SimuladorTelefonoGUI * simuladorTelefono,SceneRegistry * registro=nullptr)` | Se estiver habilitada, desenha na lista de primeiro plano do ImGui os Canvas de tela e as camadas nativas ativas de cada `InterfazGrafica` (resolvendo os marcadores `{{...}}` com seu estado), dentro da tela do simulador de telefone ou das margens seguras. Com `registro`, o dono de `objetos`, os Canvas saem da sua vista de `Canvas`. |
| `void pintarWebHud(ListaDE<GameObject * > * objetos,float deltaTime,bool recibeInput)` | Desenha o HUD web das interfaces da cena e entrega a elas a entrada se `recibeInput` for verdadeiro. |
| `void pintarVistaPreviaEditor(GameObject * seleccionado,bool modoJuego,float deltaTime,const char * nombreVentana)` | Mostra na janela do editor a pré-visualização web da interface do objeto selecionado; no modo jogo, não compartilha o estado das interfaces. |
| `bool ratonSobreInterfazNativa() const` | Indica se o mouse se encontra sobre algum elemento de um Canvas de tela, de um Canvas 3D ou de uma `InterfazGrafica` interativa. |
| `void tecla(int key,int action)` | Repassa uma tecla GLFW à interface web que tem o foco. |
| `void descargarHud()` | Descarrega apenas as vistas web do HUD. |
| `void limpiarEstadoSimulacion()` | Esvazia o estado das interfaces, as visões web, as listas coletadas e as texturas do renderizador, e ativa a espera pela liberação do ponteiro. |
| `void vaciar()` | Descarrega as vistas web, esvazia as listas coletadas e as texturas do renderizador e desativa a espera de liberação do ponteiro. |
| `void filtrarEntradaTrasCambioEscena(EntradaUI & entrada)` | Enquanto se espera a liberação do ponteiro após uma mudança de cena, anula os pressionamentos e cliques da entrada; a espera termina no primeiro quadro sem nenhum botão nem toque pressionado. |
| `bool esperandoLiberacionPuntero() const` | Indica se há uma espera pela liberação do ponteiro após uma mudança de cena. |
| `UIRenderer * uiRenderer()` | Retorna o `UIRenderer` da camada. |
| `EstadoInterfaces & estadoInterfaces()` | Retorna uma referência modificável ao estado compartilhado das interfaces. |
| `const EstadoInterfaces & estadoInterfaces() const` | Retorna uma referência constante ao estado compartilhado das interfaces. |
| `const std::vector<GameObject * > & canvases3D() const` | Retorna os Canvas 3D coletados na última atualização. |
| `void setMargenesSeguros(float izquierda,float derecha,float arriba,float abajo)` | Define as margens seguras; os valores negativos são tratados como 0. |

#### `struct CapaInterfazJuego::MargenesSeguros`

Margens seguras da tela (esquerda, direita, superior, inferior) em pixels que o HUD nativo respeita fora do editor.

### [`Scenes/Juego/CompiladorScriptsEscena.h`](../../FunshiEngineGL/src/Scenes/Juego/CompiladorScriptsEscena.h)

#### `class CompiladorScriptsEscena`

Fila de compilação dos scripts da cena em duas fases por quadro (mostrar o nome do script e depois compilá-lo) com o progresso e os resultados de carregamento, e temporizadores dos avisos de progresso e resultado da barra de status. Inscreve-se no `EventBus` da cena para descartar entradas de objetos ou componentes removidos.

| Função | Descrição |
|---|---|
| `GameObject * resolverEntradaValida(const CargaPendiente & item,ListaDE<GameObject * > * objs) const` | Retorna o objeto dono da entrada se ele ainda existir (resolvido por handle no registro ou buscando-o em `objs`) e ainda contiver o script; caso contrário, retorna `nullptr`. |
| `bool avanzarHastaSiguienteValido(ListaDE<GameObject * > * objs)` | Avança o índice da fila descartando as entradas cujo dono ou script deixaram de ser válidos; retorna `true` se restar uma entrada válida na posição atual. |
| `void invalidarPorObjeto(ObjetoHandle handle)` | Esvazia as entradas da fila cujo dono tem o handle fornecido. |
| `void invalidarComponentesMuertos(ObjetoHandle handle)` | Esvazia as entradas da fila (de um objeto se `handle` for válido, ou de todos) cujo dono deixou de existir ou de conter o script. Não faz nada sem registro vinculado. |
| `void descartarColaSinDesreferenciar()` | Esvazia a fila e reinicia o índice, a fase, o indicador de compilação em andamento e o nome do script atual sem acessar os scripts enfileirados. |
| `CompiladorScriptsEscena() = default` | Construtor padrão: sem cena vinculada e com a fila vazia. |
| `~CompiladorScriptsEscena()` | Cancela a inscrição em eventos por meio de `desvincularEscena`. |
| `CompiladorScriptsEscena(const CompiladorScriptsEscena &) = delete` | Construtor de cópia excluído: `CompiladorScriptsEscena` não pode ser copiado. |
| `CompiladorScriptsEscena & operator =(const CompiladorScriptsEscena &) = delete` | Operador de atribuição por cópia excluído: `CompiladorScriptsEscena` não pode ser copiado. |
| `void vincularEscena(SceneRegistry * registry,EventBus * events)` | Vincula o registro e o bus de eventos da cena e se inscreve nos eventos de cena esvaziada, objeto removido e alteração de estrutura de componentes para invalidar entradas da fila. |
| `void desvincularEscena()` | Cancela a inscrição no barramento de eventos e esquece o registro e o barramento. |
| `void encolarIniciales(ListaDE<GameObject * > * objs,bool inmediato=false)` | Percorre os scripts da cena que precisam ser compilados: carrega no mesmo quadro os que estão em cache (ou todos, se `inmediato` for verdadeiro) e enfileira o restante com o carregamento adiado. Reinicia os contadores e resultados e deixa a compilação em andamento se restarem entradas válidas. Enquanto a chamada dura, mantém aberta uma `CacheArtefactosCpp::SesionHuellas`, de modo que a consulta ao cache e o carregamento de todas as instâncias de um fonte compartilham uma única impressão digital de includes. |
| `void procesar(ListaDE<GameObject * > * objs,bool enSimulacion,bool esRuntimeExportado=false)` | Fora da simulação, esvazia a fila. Na simulação, com a fila vazia, busca scripts que precisem ser compilados (exceto no runtime exportado); com entradas, alterna por quadro entre publicar o nome do script atual e carregá-lo, registrando o resultado e avançando para a próxima entrada válida. Cada passo mantém aberta uma `CacheArtefactosCpp::SesionHuellas` apenas enquanto a chamada dura. |
| `void limpiarCola(ListaDE<GameObject * > * objs=nullptr)` | Remove o adiamento de carregamento dos scripts ainda enfileirados que continuam válidos e esvazia a fila. |
| `void descargarTodos(ListaDE<GameObject * > * objs)` | Esvazia a fila, limpa todas as interfaces Kotlin e libera o comportamento de cada `Script` dos objetos da cena. |
| `void notificarInicioPlay()` | Mostra o aviso de progresso durante o tempo mínimo `kOverlayProgresoMin` e marca que, ao terminar, o resultado deve ser mostrado. |
| `void actualizarOverlay(float dt)` | Atualiza os temporizadores dos avisos: mantém o progresso visível enquanto há compilação em andamento, ao terminar oculta-o após o tempo mínimo e mostra o resultado durante `kOverlayResultadoSeg` segundos. |
| `bool enCurso() const` | Indica se há uma compilação de scripts em andamento. |
| `bool colaVacia() const` | Indica se a fila de compilação se encontra vazia. |
| `const std::string & cargaActual() const` | Retorna o caminho do script em processamento. |
| `std::size_t cargaHecha() const` | Retorna a quantidade de scripts já carregados no lote atual. |
| `std::size_t cargaTotal() const` | Retorna a quantidade total de scripts do lote atual. |
| `const std::vector<ScriptRuntime::ResultadoCarga> & resultados() const` | Retorna os resultados de carga do lote atual. |
| `bool overlayProgresoVisible() const` | Indica se o aviso de progresso de compilação deve ser mostrado. |
| `bool overlayResultadoVisible() const` | Indica se o aviso de resultado de compilação deve ser mostrado. |

#### `struct CompiladorScriptsEscena::CargaPendiente`

Entrada da fila de compilação: ponteiro para o `Script`, handle do objeto dono e ponteiro para o dono, usado quando não há handle válido.

#### `enum CompiladorScriptsEscena::FaseCarga`

Fase de processamento do script atual da fila: `Mostrar` (publica seu nome) ou `Compilar` (carrega-o).

### [`Scenes/Juego/CompiladorScriptsEscena.cpp`](../../FunshiEngineGL/src/Scenes/Juego/CompiladorScriptsEscena.cpp)

#### Funções livres e internas

| Função | Descrição |
|---|---|
| `bool objetoContieneScript(GameObject * owner,const Script * script)` | Indica se a lista de componentes de `owner` contém exatamente o componente `script`; retorna `false` se algum for nulo ou se o objeto não tiver componentes. |

### [`Scenes/Juego/GestorCamarasEscena.h`](../../FunshiEngineGL/src/Scenes/Juego/GestorCamarasEscena.h)

#### `class GestorCamarasEscena`

Gerenciador de câmeras da cena: resolve a câmera ativa do jogo (a solicitada, a primeira da cena ou uma criada se não houver nenhuma), mantém a câmera livre do viewport do editor fora do registro, salva e aplica seu estado, adapta-a a projetos 2D ou 3D e guarda as sensibilidades de navegação.

| Função | Descrição |
|---|---|
| `void asegurarCamaraEdicion(DimensionProyecto dimension)` | Cria a câmera de edição se ela ainda não existir: um `SimpleObject` chamado `CamaraEdicion` com `Transform` na posição inicial conforme a dimensão e um `CameraComponent` (ortográfico em 2D) que não é adicionado ao registro da cena. |
| `void fijarCamaraSolicitada(GameObject * object)` | Guarda o objeto como câmera solicitada junto com seu `ObjetoHandle`; com `nullptr` anula a solicitação. |
| `bool camaraSolicitadaVigente() const` | Indica se há câmera solicitada e o registro ainda resolve seu handle para o mesmo endereço; um objeto excluído deixa de valer mesmo que outro ocupe seu endereço. |
| `GestorCamarasEscena(SceneRegistry * registry,EditorController * editor)` | Guarda os ponteiros para o registro da cena e para o controlador do editor. |
| `~GestorCamarasEscena()` | Destrutor padrão: libera a câmera de edição própria. |
| `CameraComponent * getActiveCamera(DimensionProyecto dimension)` | Retorna a câmera ativa do jogo: a solicitada, se ainda estiver na cena; caso contrário, a primeira com `CameraComponent` e, se não houver nenhuma, cria por meio do editor um objeto `CamaraPrincipal` com câmera na posição inicial (ortográfica em 2D). Retorna `nullptr` se não houver registro nem forma de criá-la. A solicitada é validada por handle. |
| `GameObject * getActiveCameraObject() const` | Retorna o objeto da câmera ativa resolvida na última chamada a `getActiveCamera`. |
| `GameObject * getRequestedActiveCamera() const` | Retorna o objeto da câmera solicitada como ativa, ou `nullptr`. |
| `void limpiarSiEsSolicitada(const GameObject * objeto)` | Anula a câmera solicitada se ela coincidir com `objeto`. |
| `void reiniciarContadorCamaras()` | Reinicia para 0 o contador usado para numerar as câmeras novas. |
| `CameraComponent * getEditorCamera(DimensionProyecto dimension)` | Retorna o `CameraComponent` da câmera de edição, criando-a se necessário. |
| `GameObject * getEditorCameraObject(DimensionProyecto dimension)` | Retorna o objeto da câmera de edição, criando-o se necessário. |
| `CameraComponent * getViewportCamera(bool usarCamaraJuego,DimensionProyecto dimension)` | Retorna a câmera usada no viewport: a ativa do jogo se `usarCamaraJuego` for verdadeiro, ou a de edição nos demais casos. |
| `GameObject * getViewportCameraObject(bool usarCamaraJuego,DimensionProyecto dimension)` | Retorna o objeto da câmera usada no viewport: o da câmera ativa do jogo ou o da câmera de edição. |
| `CamaraEdicion obtenerEstadoCamaraEdicion() const` | Retorna o estado da câmera de edição (posição, rotação, campo de visão, tamanho ortográfico e projeção) marcado como configurado, ou um estado padrão se a câmera ou seus componentes não existirem. |
| `void aplicarEstadoCamaraEdicion(const CamaraEdicion & estado,DimensionProyecto dimension)` | Aplica um estado salvo à câmera de edição; em 2D, força a projeção ortográfica, a rotação neutra e uma distância Z válida. Sem estado configurado, posiciona-a na posição inicial com campo de visão 45 e tamanho ortográfico 5. |
| `void ajustarDimension(DimensionProyecto dimension)` | Se o projeto for 2D, posiciona a câmera de edição com rotação neutra, ajusta sua distância Z se for menor ou igual a 1 e força a projeção ortográfica. |
| `void setActiveCamera(GameObject * object)` | Solicita como câmera ativa o objeto dado se ele pertencer à cena e tiver `CameraComponent`; caso contrário, anula a solicitação. |
| `int getActiveCameraId() const` | Retorna o id do objeto da câmera solicitada como ativa, ou -1 se não houver nenhuma ou se ela tiver deixado de estar na cena. |
| `void setActiveCameraById(int id)` | Solicita como ativa a câmera cujo objeto tem o id dado; com id negativo ou sem correspondências, anula a solicitação. |
| `void limpiarCacheCamaraActiva()` | Esquece a câmera ativa resolvida, seu objeto e a câmera solicitada. |
| `GameObject * agregarCamaraEnVistaActiva(bool usarCamaraJuego,DimensionProyecto dimension)` | Cria por meio do editor um objeto com `CameraComponent` visível na posição e na rotação da câmera do viewport, com um nome `Camara N` não repetido; solicita-a como ativa, seleciona-a e a retorna, ou retorna `nullptr` se não houver editor ou registro. |
| `float getSensibilidadCamara() const` | Retorna a sensibilidade de rotação da câmera do editor. |
| `void setSensibilidadCamara(float valor)` | Define a sensibilidade de rotação da câmera; ignora valores não positivos. |
| `float getSensibilidadMovimientoCamara() const` | Retorna a sensibilidade de deslocamento da câmera do editor. |
| `void setSensibilidadMovimientoCamara(float valor)` | Define a sensibilidade de deslocamento da câmera; ignora valores não positivos. |

### [`Scenes/Juego/InterfacesJuego.h`](../../FunshiEngineGL/src/Scenes/Juego/InterfacesJuego.h)

#### Funções livres e internas

| Função | Descrição |
|---|---|
| `std::vector<InterfaceComponent * > recolectarDeEscena(ListaDE<GameObject * > * objetos)` | Retorna os `InterfaceComponent` ativos com caminho HTML dos objetos ativos na hierarquia, incluindo os adaptadores das camadas web ativas de cada `InterfazGrafica`, ordenados de forma estável por `z` crescente. |
| `std::vector<InterfazGrafica * > recolectarInterfacesGraficas(ListaDE<GameObject * > * objetos)` | Retorna os componentes `InterfazGrafica` ativos dos objetos ativos na hierarquia, ordenados de forma estável por `z` crescente. |

### [`Scenes/Juego/OverlayInterfaces.h`](../../FunshiEngineGL/src/Scenes/Juego/OverlayInterfaces.h)

#### `class OverlayInterfaces`

Desenha as interfaces web (HTML) da cena como HUD sobre a tela do jogo e sua pré-visualização em uma janela do editor, com conjuntos de vistas `VistasWebUI` separados. Repassa o mouse para a vista de maior `z` sob o cursor, que recebe o foco do teclado.

| Função | Descrição |
|---|---|
| `void pintarHud(ListaDE<GameObject * > * objetos,EstadoInterfaces * estado,float deltaTime,bool recibeInput)` | Coleta as interfaces ativas, sincroniza suas visões com o tamanho da tela e o estado dos scripts, posiciona-as de acordo com sua âncora, desenha-as na lista de primeiro plano e, se `recibeInput` for verdadeiro, roteia o mouse; caso contrário, solta o foco. |
| `void pintarVistaPrevia(GameObject * seleccionado,EstadoInterfaces * estado,float deltaTime,const char * nombreVentana)` | Mostra na janela `nombreVentana` a visão web da interface do objeto selecionado escalada para a largura disponível, ou mensagens de carregamento, erro ou falta de textura; encaminha o mouse e o foco enquanto o cursor fica sobre a imagem. Se o objeto não tiver interface com HTML, descarrega a pré-visualização. |
| `void tecla(int codigo,int action)` | Envia a tecla GLFW à vista com foco; `action` 0 é soltar, 1 pressionar e 2 repetição. |
| `void descargarHud()` | Solta o foco e descarrega as vistas do HUD. |
| `void vaciar()` | Solta o foco e descarrega as vistas do HUD e da pré-visualização. |
| `void enrutarRaton(const std::vector<InterfaceComponent * > & interfaces)` | Procura, do maior para o menor `z`, a vista carregada cujo retângulo contém o mouse, dá a ela o foco e encaminha a ela o mouse em coordenadas locais; se nenhuma o contiver, solta o foco. |
| `void soltarFoco()` | Remove o foco do teclado da vista que o tinha e esquece a interface com foco. |

### [`Scenes/Juego/OverlayInterfaces.cpp`](../../FunshiEngineGL/src/Scenes/Juego/OverlayInterfaces.cpp)

#### Funções livres e internas

| Função | Descrição |
|---|---|
| `ImTextureID aTextura(void * handle)` | Converte um handle de textura genérico em um `ImTextureID`. |
| `void reenviarRaton(VistaWebUI & vista,int x,int y)` | Encaminha à visão web a posição do mouse em coordenadas locais, os pressionamentos e liberações dos três botões e a roda. |

### [`Scenes/Juego/PlanoCanvas.h`](../../FunshiEngineGL/src/Scenes/Juego/PlanoCanvas.h)

#### `struct PlanoCanvas`

Localização no mundo da superfície de um Canvas no modo `Camara` ou `Mundo`: o ponto do pixel (0, 0), os deslocamentos no mundo por pixel para a direita e para baixo e o tamanho da superfície em pixels. É usada pelo desenho, pela entrada do mouse e pelo editor.

| Função | Descrição |
|---|---|
| `glm::vec3 punto(float x,float y) const` | Retorna o ponto do mundo correspondente ao pixel (`x`, `y`). |
| `glm::vec3 centro() const` | Retorna o ponto do mundo no centro da superfície. |
| `glm::vec3 normal() const` | Retorna a normal unitária do lado a partir do qual o Canvas é lido corretamente; se os eixos forem degenerados, retorna (0, 0, 1). |
| `bool valido() const` | Indica se o plano tem tamanho positivo e eixos não nulos e não paralelos. |

#### Funções livres e internas

| Função | Descrição |
|---|---|
| `void tamanoPlanoCamara(bool ortografica,float fovGrados,float mediaAlturaOrto,float aspecto,float distancia,float & ancho,float & alto)` | Calcula a largura e a altura em unidades do mundo do corte do frustum a `distancia`: na ortográfica a altura é o dobro de `mediaAlturaOrto` e na perspectiva depende do campo de visão vertical (limitado entre 1 e 179 graus); a largura é a altura vezes o aspecto. |
| `PlanoCanvas deCamara(const glm::mat4 & vista,bool ortografica,float fovGrados,float mediaAlturaOrto,float aspecto,float distancia,float anchoPx,float altoPx)` | Constrói o plano de um Canvas no modo `Camara`: centralizado à frente da câmera definida pela matriz de vista, a `distancia`, ocupando o frustum completo e com a superfície de `anchoPx` por `altoPx` pixels. |
| `PlanoCanvas deMundo(const glm::mat4 & modelo,float anchoPx,float altoPx,float pixelesPorUnidad)` | Constrói o plano de um Canvas no modo `Mundo`: no plano XY local do objeto, centralizado em sua origem, com `pixelesPorUnidad` pixels por unidade (100 se o valor não for positivo) antes da escala do objeto. |
| `bool cortar(const PlanoCanvas & plano,const glm::vec3 & origenRayo,const glm::vec3 & direccionRayo,float & x,float & y,float & t)` | Intersecta um raio de direção unitária com o plano e deixa em `x`, `y` o pixel e em `t` a distância. Retorna `false` se o plano não for válido, o raio for paralelo, o corte ficar atrás da origem ou o ponto cair fora do retângulo. |
| `void pixelDe(const PlanoCanvas & plano,const glm::vec3 & punto,float & x,float & y)` | Projeta um ponto do mundo sobre o plano e deixa em `x`, `y` as coordenadas do pixel correspondente. |

### [`Scenes/Juego/PlanoCanvas.cpp`](../../FunshiEngineGL/src/Scenes/Juego/PlanoCanvas.cpp)

#### Funções livres e internas

| Função | Descrição |
|---|---|
| `float largo2(const glm::vec3 & v)` | Retorna o quadrado do comprimento do vetor. |

### [`Scenes/Juego/RecolectorCanvas.h`](../../FunshiEngineGL/src/Scenes/Juego/RecolectorCanvas.h)

#### `struct RecolectorCanvas::ElementoCanvas`

Elemento de um Canvas já resolvido: objeto, retângulo em pixels de tela, retângulo do pai em que foi posicionado, alfa acumulado e interatividade.

#### Funções livres e internas

| Função | Descrição |
|---|---|
| `std::vector<GameObject * > recolectar(ListaDE<GameObject * > * objetos,SceneRegistry * registro=nullptr)` | Retorna os objetos com `Canvas` ativos na hierarquia que não ficam dentro de outro Canvas, ordenados de forma estável pela ordem do Canvas. Com `registro` (o dono de `objetos`) percorre sua vista de `Canvas`. |
| `void construir(GameObject & canvas,float ancho,float alto,LienzoUI & salida)` | Substitui os widgets de `salida` pelos dos elementos do Canvas resolvidos para uma tela de `ancho` por `alto` pixels; o id de cada widget é o nome do objeto. |
| `void sincronizarDesdeSistema(GameObject & canvas,const SistemaUI & sistema)` | Copia de volta para os componentes `DeslizadorUI`, `CasillaUI` e `DesplegableUI` do Canvas os valores que mudaram no `SistemaUI` por interação. |
| `float escalaDe(GameObject & canvas,float ancho,float alto)` | Retorna o fator de escala do Canvas para uma tela de `ancho` por `alto` pixels, ou 1 se o objeto não tiver Canvas. |
| `std::vector<ElementoCanvas> resolver(GameObject & canvas,float ancho,float alto)` | Retorna os elementos do Canvas resolvidos sobre a tela de `ancho` por `alto`, em ordem de desenho, partindo do alfa e da interatividade do `GrupoUI` do próprio Canvas. Retorna uma lista vazia se o objeto não tiver Canvas. |
| `GameObject * canvasRaiz(GameObject & objeto)` | Retorna o Canvas mais externo entre o objeto e seus ancestrais (o próprio objeto se for o único), ou `nullptr` se nenhum tiver Canvas. |
| `bool enCanvasDePantalla(GameObject & objeto)` | Indica se o Canvas raiz que contém o objeto se encontra no modo Tela. |
| `bool sinTransformacion(GameObject & objeto)` | Indica se a transformação 3D do objeto não é usada porque um Canvas o posiciona: é verdadeiro para os elementos de qualquer Canvas e para o próprio Canvas, exceto um Canvas raiz no modo Mundo. |
| `GameObject * elementoPorNombre(GameObject & canvas,const std::string & nombre)` | Retorna o primeiro elemento do Canvas na ordem da hierarquia cujo nome coincida com `nombre`, ou `nullptr`. |
| `std::vector<std::string> nombresDeElementos(GameObject & canvas)` | Retorna os nomes dos elementos do Canvas em ordem de hierarquia. |

### [`Scenes/Juego/RecolectorCanvas.cpp`](../../FunshiEngineGL/src/Scenes/Juego/RecolectorCanvas.cpp)

#### Funções livres e internas

| Função | Descrição |
|---|---|
| `Vec2UI vec2(const float (& v)[2])` | Converte um array de dois floats em um `Vec2UI`. |
| `ColorUI color(const float (& c)[4])` | Converte um array RGBA de quatro floats em um `ColorUI`. |
| `ColorUI multiplicar(const ColorUI & a,const ColorUI & b)` | Retorna o produto canal a canal de duas cores. |
| `ColorUI aplicarAlfa(ColorUI c,float alfa)` | Retorna a cor com seu alfa multiplicado por `alfa` limitado a [0, 1]. |
| `GeometriaUI geometriaDe(const funshi::escena::RectTransformUI & rt)` | Converte os dados de um `RectTransformUI` (âncoras, pivô, posição e tamanho) em uma `GeometriaUI`. |
| `EscaladoCanvas escaladoDe(const funshi::escena::Canvas & c)` | Converte os dados de escalonamento de um componente `Canvas` em um `EscaladoCanvas` (pixels constantes ou escalar com a tela, resolução de referência, mistura e fator fixo). |
| `WidgetUI widgetBase(const std::string & id,TipoWidgetUI tipo,const RectUI & r)` | Cria um `WidgetUI` com o id e o tipo dados, ancorado no canto superior esquerdo e com o deslocamento e o tamanho do retângulo já resolvido. |
| `void agregarWidgets(GameObject & objeto,const RectUI & r,float escala,float alfaGrupo,bool interactivoGrupo,LienzoUI & salida)` | Adiciona a `salida` os widgets correspondentes aos componentes de interface do objeto (painel, botão tingido por sua imagem, imagem, controle deslizante, caixa de seleção, lista suspensa e texto), aplicando o alfa e a interatividade herdados dos grupos e escalando os tamanhos de fonte. |
| `void recorrer(GameObject & padre,const RectUI & rectPadre,float escala,float alfaPadre,bool interactivoPadre,std::vector<ElementoCanvas> & salida,int profundidad)` | Percorre recursivamente os filhos ativos de `padre` até a profundidade máxima, acumulando o alfa e a interatividade dos `GrupoUI` e resolvendo o retângulo de cada filho com `RectTransformUI` dentro do de seu pai; adiciona cada elemento a `salida` em ordem de desenho. |
| `template<typename Visitante> bool visitarElementos(GameObject & padre,Visitante && visitar,int profundidad)` | Percorre recursivamente os descendentes de `padre` com `RectTransformUI` na ordem da hierarquia e chama `visitar` com cada um; para e retorna `true` assim que o visitante retornar `true`. |

## Scenes/Registro

Registro estrutural da cena. `SceneRegistry` possui todos os `GameObject`, mantém a hierarquia em uma árvore encadeada, uma vista linear reconstruída sob demanda e índices por id, handle, posição e tag, e oferece criação, exclusão, troca de pai e extração e restauração de subárvores para desfazer; inclui também o acesso às propriedades de cena da raiz e a política de semeadura inicial conforme a dimensão do projeto. Mantém também vistas por tipo de componente: listas densas de pares (objeto, componente) na ordem da vista linear, que os sistemas percorrem para visitar só os objetos de um tipo.

### [`Scenes/Registro/PropiedadesEscenaRaiz.h`](../../FunshiEngineGL/src/Scenes/Registro/PropiedadesEscenaRaiz.h)

#### Funções livres e internas

| Função | Descrição |
|---|---|
| `PropiedadesEscena * de(SceneRegistry * escena)` | Retorna o componente `PropiedadesEscena` da raiz da cena, ou `nullptr` se a cena for nula, não tiver raiz ou a raiz não o tiver. |
| `PropiedadesEscena * de(GameObject * raiz)` | Retorna o componente `PropiedadesEscena` do objeto raiz, ou `nullptr` se a raiz for nula ou não o tiver. |
| `PropiedadesEscena * garantizar(SceneRegistry & escena)` | Garante que a raiz tenha `PropiedadesEscena`: se não existir, cria uma instância que obtém a névoa do primeiro `Skybox` visível da cena e a adiciona à raiz. Retorna as propriedades, ou `nullptr` se não houver raiz. |

### [`Scenes/Registro/RecorridoComponentes.h`](../../FunshiEngineGL/src/Scenes/Registro/RecorridoComponentes.h)

#### Funções livres e internas

| Função | Descrição |
|---|---|
| `template<typename T,typename F> void recorrerConComponente(ListaDE<GameObject * > * objetos,SceneRegistry * registro,F && visitar)` | Chama `visitar(objeto, componente)` com cada objeto de `objetos` que tem um componente `T`, na ordem da lista, passando o primeiro em ordem de inserção (o mesmo que `getComponent<T>` retorna). Se `registro` é o dono de `objetos` (sua vista linear) percorre a vista de `T` do registro e só visita os objetos que têm o componente; senão, percorre a lista e pergunta a cada objeto. O percurso pela vista não admite que `visitar` modifique a cena nem os componentes dos objetos registrados. |

### [`Scenes/Registro/SceneRegistry.h`](../../FunshiEngineGL/src/Scenes/Registro/SceneRegistry.h)

#### `class SceneRegistry`

Dono de todos os `GameObject` de uma cena: guarda-os como `std::unique_ptr` e mantém a hierarquia em uma `ArbolEnlazado`, uma vista linear em pré-ordem reconstruída apenas após mutações e índices por handle, id, posição na árvore e tag. Reutiliza os ids liberados por exclusões e expõe apenas ponteiros sem propriedade. Atribui a cada objeto registrado um slot denso, um índice em um vetor que guarda o objeto e seu `ObjetoHandle`: o slot é liberado quando o objeto sai da cena e fica com o próximo objeto registrado; como o handle nunca se repete, ele funciona como a geração do slot. Para cada tipo de componente pedido guarda uma vista com os pares (objeto, componente) dos componentes desse tipo ou derivados, em pré-ordem e, dentro de um objeto, em ordem de inserção; cada objeto registrado recebe o contador de mudanças de componentes do registro, então as vistas são remontadas só quando a estrutura muda ou algum objeto registrado adiciona, remove ou extrai componentes.

| Função | Descrição |
|---|---|
| `void createDefaultRoot()` | Cria a raiz padrão: um `ObjetoEscena` com id 0, sem pai, como raiz da árvore, e registra seus índices. |
| `void refreshTransformOrigins(Position<GameObject * > * parent)` | Percorre recursivamente os filhos de `parent` na árvore e define em cada objeto sua entidade pai. |
| `void registrarIndicesObjeto(GameObject * obj,Position<GameObject * > * pos)` | Registra o objeto nos índices por posição e id, atribui-lhe um slot (o último liberado ou um novo no final) com seu handle, atualiza o maior id visto e incrementa a revisão estrutural. Se outro objeto registrado já usa o id, marca que há ids repetidos (a marca é apagada por `clear` e `replaceRoot`). Ao registrar um objeto novo, passa a ele o contador de mudanças de componentes do registro. |
| `void desregistrarIndicesObjeto(GameObject * obj)` | Remove o objeto dos índices por posição e id (a entrada do id apenas se apontar para ele), libera seu slot para reutilização e incrementa a revisão estrutural. O objeto deixa de avisar suas mudanças de componentes ao registro. |
| `void vaciarIndices()` | Esvazia os slots, a lista de slots livres e os índices por handle, posição, id e tag. Antes, retira de cada objeto registrado o contador de mudanças de componentes. |
| `void asegurarIndiceEtiquetas() const` | Reconstrói o índice de objetos por tag se a revisão estrutural ou a revisão global de tags de `GameObject` mudou, percorrendo a vista linear se ela estiver atualizada ou, caso contrário, os objetos possuídos. |
| `template<typename T> static bool esComponenteDe(const Component * componente)` | Filtro da vista de `T`: indica se o componente é um `T` ou deriva de `T` (`dynamic_cast`). |
| `SceneRegistry()` | Construtor: cria a raiz padrão. |
| `~SceneRegistry()` | Esvazia a vista linear, remove a árvore, limpa os índices e destrói todos os objetos possuídos. |
| `ArbolEnlazado<GameObject * > * getEntitysTree()` | Retorna um ponteiro sem propriedade para a árvore de hierarquia. |
| `ListaDE<GameObject * > * getGameObjects()` | Retorna um ponteiro sem propriedade para a vista linear de objetos. |
| `void refreshGameObjectView()` | Se houve mutações desde a última vez, reconstrói a visão linear em uma única passada em pré-ordem (sem incluir a raiz) e sincroniza a entidade pai de cada objeto. A passada usa `ArbolEnlazado::recorrerDescendientesPreorden`, que não valida cada posição entre seus irmãos. |
| `void iniciarCargaLote()` | Entra no modo de carregamento em lote incrementando um contador; enquanto ele fica ativo, as inserções não reconstroem a visão linear. |
| `void finalizarCargaLote()` | Decrementa o contador de carregamento em lote e, ao chegar a zero, reconstrói a vista linear se ela ficou desatualizada. |
| `GameObject * getRoot() const` | Retorna o objeto raiz da árvore, ou `nullptr` se a árvore for vazia. |
| `bool contains(GameObject * object) const` | Indica se há um objeto registrado nesse endereço. Um objeto novo que ocupe o endereço de um excluído também passa: quem guarda um ponteiro entre quadros o valida por handle com `contiene` ou `resolver`. |
| `GameObject * resolver(ObjetoHandle handle) const` | Retorna o objeto registrado com esse handle em O(1), buscando seu slot e comparando o handle guardado, ou `nullptr` se o handle não for válido ou não estiver registrado. |
| `bool contiene(ObjetoHandle handle) const` | Indica se o handle corresponde a um objeto registrado. |
| `std::uint32_t slotDe(const GameObject * object) const` | Retorna o slot do objeto, em [0, `capacidadSlots()`), ou `kSinSlot` se for nulo ou não estiver registrado. |
| `GameObject * objetoEnSlot(std::uint32_t slot) const` | Retorna o objeto que ocupa o slot, ou `nullptr` se estiver livre ou fora do intervalo. |
| `ObjetoHandle handleEnSlot(std::uint32_t slot) const` | Retorna o handle do objeto que ocupa o slot, ou um handle inválido se estiver livre ou fora do intervalo. |
| `std::size_t capacidadSlots() const` | Retorna a quantidade de slots, ocupados e livres: limite superior de qualquer slot mais um, para dimensionar estruturas paralelas por objeto. |
| `GameObject * createObject(std::unique_ptr<GameObject> object,GameObject * parent=nullptr)` | Assume a propriedade do objeto e o insere como filho de `parent` (ou da raiz); se a árvore estiver vazia, converte-o em raiz. Atribui um id livre se o objeto tiver id 0 ou retira seu id dos livres, e retorna o ponteiro sem propriedade, ou `nullptr` se o objeto for nulo ou o pai não estiver registrado. |
| `int siguienteIdDisponible() const` | Retorna sem reservá-lo o menor id liberado ou, se não houver, o próximo id não usado a partir do maior visto (mínimo 1). |
| `int reservarSiguienteId()` | Obtém e retorna o menor id liberado ou, se não houver, o próximo id disponível, atualizando o maior id visto. |
| `bool cambiarId(GameObject * object,int nuevoId)` | Muda o id de um objeto registrado e atualiza o índice por id: remove a entrada do id anterior se ela apontar para o objeto, retira o novo id dos liberados e atualiza o maior id visto; o id anterior não passa para os liberados. Retorna `true` se o objeto já tinha esse id e `false` se o objeto não estiver registrado, se o id for negativo ou se outro objeto o usar. |
| `bool replaceRoot(std::unique_ptr<GameObject> root)` | Esvazia a cena e substitui a raiz pelo objeto recebido, reiniciando todos os índices e contadores. Retorna `false` se o objeto for nulo. |
| `bool deleteObject(GameObject * object)` | Apaga o objeto e toda a sua subárvore, liberando seus ids; se for a raiz, esvazia a cena. Retorna `false` se o objeto não estiver registrado. |
| `bool deleteObjectByID(int id)` | Apaga o objeto com o id informado e sua subárvore. Retorna `false` se não existir. |
| `bool reparent(GameObject * object,GameObject * parent,bool preservarPoseMundial=true)` | Move o objeto para que seja filho de `parent`; por padrão reescreve sua transformação local para preservar a pose no mundo. Se mover o objeto, incrementa a revisão estrutural, de modo que o índice por tag segue a nova pré-ordem. Retorna `false` se algum deles não estiver registrado, se forem o mesmo objeto, se o objeto for a raiz ou se `parent` for descendente do objeto. |
| `void clear()` | Esvazia a cena: remove a árvore, a vista, os índices, os ids liberados e todos os objetos, e cria uma nova raiz padrão. Os slots recomeçam com a nova raiz. |
| `GameObject * getObjectByID(int id) const` | Retorna o objeto com o id informado usando o índice por id e, se não constar, percorrendo os objetos possuídos; retorna `nullptr` se não existir. |
| `bool indicePorIdCoincideConVista() const` | Retorna `true` se a visão linear está atualizada e nenhum id está repetido; então o objeto retornado por `getObjectByID` é o primeiro da visão com esse id, ou a raiz, que a visão não inclui. |
| `const std::vector<GameObject * > & obtenerObjetosPorEtiqueta(const std::string & etiqueta) const` | Retorna a lista de objetos com a tag fornecida, reconstruindo o índice por tag somente se a estrutura ou alguma tag mudou; retorna uma lista vazia se não houver correspondências. |
| `template<typename T> const std::vector<ParComponente> & vistaComponentes()` | Atualiza a vista linear e retorna a vista do tipo `T`: os pares (objeto, componente) de cada componente que é um `T` ou deriva de `T`, na ordem da vista linear (pré-ordem, sem a raiz) e, dentro de um objeto, em ordem de inserção; um objeto com vários componentes do tipo gera vários pares. As vistas são remontadas só se a estrutura ou os componentes de algum objeto registrado mudaram. A lista é válida até a próxima mutação da cena: não se pode pedir a mesma vista nem modificar a cena enquanto ela é percorrida. |
| `void actualizarTransformsGlobales()` | Atualiza a visão linear e calcula os transforms globais da raiz e de cada objeto da visão em pré-ordem, cada um com o global de seu pai já calculado na mesma passada (`Entity::actualizarGlobalEnPasada`), e os deixa fixados até que mude alguma revisão de `Transform` ou alguma hierarquia. Os resultados são os mesmos que `getGlobalTransform` dá consultado objeto por objeto. Não percorre nada se a última passada do registro continua vigente e a estrutura não mudou. |
| `std::uint64_t revisionComponentes() const` | Retorna o contador de adições, remoções e extrações de componentes nos objetos registrados. |
| `std::uint64_t reconstruccionesVistasComponentes() const` | Retorna quantas passadas de montagem de vistas por tipo o registro fez. |
| `std::vector<std::unique_ptr<GameObject>> takeSubtree(GameObject * object)` | Desconecta da árvore o objeto e sua subárvore, remove-os dos índices, libera seus ids e retorna seus `std::unique_ptr` em pré-ordem (pai antes dos filhos). Retorna um vetor vazio se o objeto for nulo, for a raiz ou não estiver registrado. Os objetos extraídos conservam seu handle e seus slots ficam livres. |
| `GameObject * restoreSubtree(std::vector<std::unique_ptr<GameObject>> objects,GameObject * parent)` | Reinsere objetos extraídos com `takeSubtree` sob `parent` (ou a raiz), preservando as relações pai-filho internas ao lote e reatribuindo ids que já estejam em uso. Retorna o primeiro objeto restaurado, ou `nullptr` se o lote estiver vazio ou o pai não estiver registrado. Cada objeto restaurado conserva seu handle e ocupa um slot livre ou um novo. |

#### `struct SceneRegistry::SlotObjeto`

Slot denso do registro: o `GameObject` que o ocupa e seu `ObjetoHandle`; um slot livre tem objeto nulo e handle inválido.

### [`Scenes/Registro/SiembraEscena.h`](../../FunshiEngineGL/src/Scenes/Registro/SiembraEscena.h)

#### `struct SiembraEscena::PosicionInicial`

Posição inicial (`x`, `y`, `z`) da câmera principal criada em uma nova cena.

#### Funções livres e internas

| Função | Descrição |
|---|---|
| `inline bool sembrarGrilla(DimensionProyecto dimension)` | Indica se uma cena nova deve incluir a grade: apenas em projetos `DimensionProyecto::TresD`. |
| `inline PosicionInicial posicionCamaraInicial(DimensionProyecto dimension)` | Retorna a posição inicial da câmera: (0, 0, 40) em projetos 2D e (0, 8, 40) em projetos 3D. |

### [`Scenes/Registro/VistasComponentes.h`](../../FunshiEngineGL/src/Scenes/Registro/VistasComponentes.h)

#### `struct ParComponente`

Um componente da cena junto com o objeto que o leva.

#### `class VistasComponentes`

Vistas por tipo de componente de uma cena, que pertencem a `SceneRegistry`. Para cada tipo pedido guarda uma lista densa de `ParComponente` com os componentes desse tipo ou derivados, na ordem da vista linear e, dentro de um objeto, em ordem de inserção. As vistas lembram a revisão da cena com que foram montadas: com outra revisão todas as conhecidas são remontadas em uma só passada pelos objetos, e um tipo pedido pela primeira vez sem mudanças na cena monta só a sua vista. Cada vista vive em seu próprio bloco, então pedir um tipo novo não move as listas dos demais.

| Função | Descrição |
|---|---|
| `const std::vector<ParComponente> & obtener(const std::type_info & tipo,Filtro filtro,ListaDE<GameObject * > & objetos,Revision revision)` | Retorna a vista de `tipo` montada sobre `objetos` (a vista linear já atualizada), criando-a na primeira vez. Se `revision` difere da guardada, esvazia e remonta todas as vistas em uma passada; senão, se o tipo é novo, monta só a sua vista. A lista é válida até a próxima chamada que a remonte. |
| `std::uint64_t reconstrucciones() const` | Retorna a quantidade de passadas de montagem feitas desde que o objeto foi criado. |
| `const TipoConcreto & clasificar(const Component & componente)` | Retorna as vistas em que entra o tipo concreto do componente, testando o filtro de cada vista uma só vez por tipo concreto (também o das vistas adicionadas depois). |
| `template<typename F> void recorrer(ListaDE<GameObject * > & objetos,F && f)` | Percorre em ordem os componentes de cada objeto de `objetos` e chama `f` com o objeto, o componente e seu tipo concreto classificado. |

#### `struct VistasComponentes::Revision`

Revisão da cena com que uma vista é montada: a estrutural do registro (adições, remoções e trocas de pai) e a de componentes dos objetos registrados; duas revisões são iguais se ambas coincidem.

| Função | Descrição |
|---|---|
| `bool operator ==(const Revision & otra) const` | Devolve `true` se as duas revisões coincidem na estrutural e na de componentes. |

#### `struct VistasComponentes::Vista`

Vista de um tipo: o `type_info` do tipo pedido, seu filtro e a lista de pares.

#### `struct VistasComponentes::TipoConcreto`

Tipo concreto de componente já visto: seu `type_info`, os índices das vistas em que entra e quantas vistas (as primeiras) já foram testadas com ele.

## Scenes/Serializacion

Persistência de cenas do motor. Salva a árvore de `GameObject` como um índice de texto em pré-ordem (`BBDDObjetos.txt` com marcadores `=>` e `<=`) mais um binário `.db` por objeto, reconstrói-a ao carregar com validação e diagnósticos, e mantém um manifesto JSON de caminhos de assets que é reaplicado ao carregar e permite reescrever ou reparar caminhos quando arquivos são movidos.

### [`Scenes/Serializacion/AdaptadorFlujo.h`](../../FunshiEngineGL/src/Scenes/Serializacion/AdaptadorFlujo.h)

#### `struct AdaptadorFlujo::detalle::LimiteLectura`

Fim do payload que limita as leituras de `leer` sobre um fluxo: o fluxo ao qual se aplica e a posição absoluta onde o payload termina. Com fluxo nulo não há limite.

#### `class AdaptadorFlujo::LimitePayload`

Guarda RAII que, enquanto vive, faz `leer` sobre o fluxo indicado copiar apenas até o fim do payload do componente (FOB2 v2) em vez de até o final do fluxo. Ao ser destruída restaura o limite anterior, de modo que pode ser aninhada.

| Função | Descrição |
|---|---|
| `LimitePayload(const std::istream * flujo,std::streampos fin)` | Construtor: guarda o limite ativo e define `fin` como limite das leituras sobre `flujo`; com `flujo` nulo deixa as leituras sem limite. |
| `~LimitePayload()` | Destrutor: restaura o limite que estava ativo quando foi construída. |
| `LimitePayload(const LimitePayload &) = delete` | Construtor de cópia excluído: `LimitePayload` não pode ser copiado. |
| `LimitePayload & operator =(const LimitePayload &) = delete` | Operador de atribuição por cópia excluído: `LimitePayload` não pode ser copiado. |

#### Funções livres e internas

| Função | Descrição |
|---|---|
| `inline void escribir(std::ostream * archivo,const funshi::escena::Escritor & out)` | Despeja no fluxo de saída os bytes acumulados no `Escritor`; não faz nada se o fluxo for nulo ou o escritor estiver vazio. |
| `inline LimiteLectura & limiteActual()` | Retorna o limite de leitura ativo na thread atual (variável `thread_local`). |
| `template<class Decodificar> bool leer(std::istream * archivo,Decodificar && decodificar)` | Lê da posição atual até o final do fluxo ou, se houver um `LimitePayload` ativo para esse fluxo, apenas até o fim do payload; decodifica-o com `decodificar(Lector&)` e deixa o cursor logo após o que foi consumido. Se o bloco for truncado ou inválido, move o fluxo para o final, marca-o com `failbit` e retorna `false`. |

### [`Scenes/Serializacion/ManifiestoAssets.h`](../../FunshiEngineGL/src/Scenes/Serializacion/ManifiestoAssets.h)

#### `class ManifiestoAssets`

Manifesto de assets da cena: complementa os binários `.db` salvando em um JSON legível (`SceneAssets.json`) os caminhos de assets de cada objeto, relativos à raiz do projeto. É regenerado a cada salvamento e, ao carregar, tem precedência sobre os caminhos lidos dos `.db`.

| Função | Descrição |
|---|---|
| `static bool guardar(const std::string & rutaArchivo,ListaDE<GameObject * > * objetos)` | Regenera o manifesto com os caminhos de todos os objetos da lista que contribuem com pelo menos um, relativizados à raiz de assets e indexados por id; com lista vazia, escreve um manifesto vazio. Retorna `false` se o arquivo não pôde ser escrito. |
| `static bool cargar(const std::string & rutaArchivo,ListaDE<GameObject * > * objetos)` | Lê o manifesto e, para cada entrada cujo id existe na lista, torna seus caminhos absolutos e os aplica ao objeto apenas onde diferem. Retorna `true` se aplicou pelo menos um caminho; `false` se não houver objetos ou se o manifesto não existir ou for ilegível. |

### [`Scenes/Serializacion/ManifiestoAssets.cpp`](../../FunshiEngineGL/src/Scenes/Serializacion/ManifiestoAssets.cpp)

#### Funções livres e internas

| Função | Descrição |
|---|---|
| `EntradaAssets recogerDeObjeto(GameObject & objeto)` | Constrói a `EntradaAssets` de um objeto percorrendo seus componentes: malha do `Model`, as quatro texturas do `Material`, caminhos dos `Script`, faces do `Skybox`, HTML da interface, texturas de `ImagenUI`, perfil e textura de partículas, e clipe e grafo de estados dos animadores. |
| `int aplicarCampo(const std::string & persistida,const std::string & vigente,const std::function<void (const std::string &)> & asignar)` | Atribui por meio de `asignar` o caminho persistido se ele não for vazio e diferir do vigente. Retorna 1 se atribuiu e 0 caso contrário. |
| `int aplicarEnObjeto(GameObject & objeto,const EntradaAssets & entrada)` | Aplica uma entrada do manifesto (já tornada absoluta) aos componentes do objeto, atribuindo apenas os campos que mudam; os scripts são emparelhados por ordem de aparição. Retorna a quantidade de caminhos atribuídos. |

### [`Scenes/Serializacion/ManifiestoAssetsCore.h`](../../FunshiEngineGL/src/Scenes/Serializacion/ManifiestoAssetsCore.h)

#### `struct EntradaAssets`

Caminhos de assets de um objeto da cena guardados pelo manifesto: malha, quatro texturas de material (difusa, especular, normal e emissão), scripts, seis faces do cubemap do skybox, HTML de interface, texturas de UI, perfil e textura de partículas, e clip e grafo de animação.

| Função | Descrição |
|---|---|
| `EntradaAssets()` | Constrói uma entrada com todos os caminhos vazios. |

#### `class ManifiestoAssetsCore`

Núcleo estático e sem estado do manifesto de assets, independente de `GameObject`: lê e escreve o JSON, torna relativos e absolutos os caminhos de uma `EntradaAssets` e decide qual caminho aplicar. É usado por `ManifiestoAssets` e pelos testes sem interface.

| Função | Descrição |
|---|---|
| `static bool escribirArchivo(const std::string & ruta,const std::map<int,EntradaAssets> & entradas)` | Escreve o manifesto JSON com `version`, `formatoEscena` e o objeto `assets` indexado por id, sobrescrevendo o arquivo. Retorna `false` se não foi possível abri-lo ou escrevê-lo. |
| `static bool leerArchivo(const std::string & ruta,std::map<int,EntradaAssets> & entradas)` | Lê o manifesto e adiciona a `entradas` cada entrada com id numérico, ignorando as chaves não numéricas. Retorna `false` sem lançar exceção se o arquivo não existir, não tiver `assets` ou se o JSON for inválido (nesse caso registra um aviso de diagnóstico). |
| `static void relativizarEntrada(EntradaAssets & entrada)` | Converte todos os caminhos da entrada em relativos à raiz de assets com `EditorConfig::relativizarRuta`. |
| `static void absolutizarEntrada(EntradaAssets & entrada)` | Converte todos os caminhos da entrada em absolutos com `EditorConfig::absolutizarRuta`; os que já são absolutos são conservados. |
| `static std::string resolverRuta(const std::string & persistida,const std::string & actual)` | Retorna o caminho persistido se não estiver vazio e for diferente do atual; caso contrário, retorna o atual. |
| `static bool entradaVacia(const EntradaAssets & entrada)` | Retorna `true` se a entrada não contiver nenhum caminho não vazio. |

### [`Scenes/Serializacion/ManifiestoAssetsCore.cpp`](../../FunshiEngineGL/src/Scenes/Serializacion/ManifiestoAssetsCore.cpp)

#### Funções livres e internas

| Função | Descrição |
|---|---|
| `std::array<std::string *,6> carasCubemap(EntradaAssets & entrada)` | Retorna um array de ponteiros modificáveis para as seis faces do cubemap da entrada, na ordem +X, -X, +Y, -Y, +Z, -Z. |
| `std::array<const std::string *,6> carasCubemap(const EntradaAssets & entrada)` | Retorna um array de ponteiros constantes para as seis faces do cubemap da entrada, na ordem +X, -X, +Y, -Y, +Z, -Z. |
| `nlohmann::json entradaAJson(const EntradaAssets & entrada)` | Converte uma entrada em um objeto JSON: sempre inclui a lista `texturas` e adiciona apenas os campos não vazios (malha, scripts, faces, interface, texturas de UI, partículas e animação). |
| `bool jsonAEntrada(const nlohmann::json & objeto,EntradaAssets & entrada)` | Preenche uma entrada com os campos de tipo correto presentes no objeto JSON; aceita os scripts como lista `scripts` ou como string `script` e lê até quatro texturas. Retorna `false` se o valor não for um objeto. |

### [`Scenes/Serializacion/RutasReescritura.h`](../../FunshiEngineGL/src/Scenes/Serializacion/RutasReescritura.h)

#### `class RutasReescritura`

Manutenção estática dos caminhos de asset dos objetos da cena: reescreve prefixos quando um arquivo ou pasta é movido ou renomeado no explorador e repara as referências a arquivos inexistentes quando seu nome base aparece uma única vez sob a raiz de assets.

| Função | Descrição |
|---|---|
| `static int reescribirEnEscena(ListaDE<GameObject * > * objetos,const std::string & anterior,const std::string & reemplazo)` | Reescreve em todos os objetos da lista os caminhos de asset que caem sob `anterior`, substituindo esse prefixo por `reemplazo`. Retorna a quantidade de referências alteradas, ou 0 se a lista ou algum prefixo forem vazios. |
| `static int sanarRutasInexistentes(ListaDE<GameObject * > * objetos)` | Repara em todos os objetos os caminhos de asset que não existem quando seu nome base aparece uma única vez sob a raiz de assets. Retorna a quantidade reparada; não faz nada se não houver raiz de assets definida. |

### [`Scenes/Serializacion/RutasReescritura.cpp`](../../FunshiEngineGL/src/Scenes/Serializacion/RutasReescritura.cpp)

#### `struct (anônimo)::IndiceAssets`

Índice dos arquivos existentes sob a raiz de assets, agrupados por nome base, construído uma única vez por operação de reparo e somente se houver algum caminho quebrado.

#### Funções livres e internas

| Função | Descrição |
|---|---|
| `int reescribirPath(const std::string & ruta,const std::string & anterior,const std::string & reemplazo,const std::function<void (const std::string &)> & asignar)` | Substitui o prefixo `anterior` por `reemplazo` no caminho com `EditorConfig::reemplazarPrefijoRuta` e, se o resultado mudar, atribui-o com `asignar`. Retorna 1 se reescreveu e 0 caso contrário. |
| `void construirIndice(IndiceAssets & indice)` | Percorre recursivamente a raiz de assets (pulando permissões negadas) e registra o caminho de cada arquivo regular sob seu nome base. Marca o índice como construído mesmo que não haja raiz ou a iteração falhe. |
| `int sanarPath(const std::string & ruta,IndiceAssets & indice,const std::function<void (const std::string &)> & asignar)` | Se o caminho não existir, busca seu nome base no índice (construindo-o se necessário) e, apenas quando há exatamente uma correspondência, atribui-a e informa isso em `stderr`. Retorna 1 se reparou e 0 se o caminho existe, se não há correspondências ou se há várias. |
| `template<typename Operar> int paraSlotsDe(Component & componente,Operar && operar)` | Aplica `operar(ruta, asignar)` a cada caminho de asset do componente de acordo com seu tipo (`Material`, `Model`, `Script`, `AudioSource`, `Musica`, `Skybox`, `InterfaceComponent`, `ImagenUI`, `EmisorParticulas`, `Terreno`, `AnimadorTransform`, `Animador2D`, `AnimadorEsqueletico`) e retorna a soma das alterações. |
| `template<typename Operar> int paraSlotsDeObjeto(GameObject & objeto,Operar && operar)` | Aplica `paraSlotsDe` a cada componente do objeto e retorna a soma das alterações. |
| `template<typename Operar> int paraCadaObjeto(ListaDE<GameObject * > * objetos,Operar && operar)` | Aplica `operar` a cada objeto não nulo da lista da cena e retorna a soma dos resultados; 0 se a lista for nula ou vazia. |
| `int reescribirObjeto(GameObject & objeto,const std::string & anterior,const std::string & reemplazo)` | Reescreve o prefixo de todos os caminhos de asset do objeto que caem sob `anterior` e retorna quantos alterou. |
| `int sanarObjeto(GameObject & objeto,IndiceAssets & indice)` | Tenta reparar todos os caminhos de asset inexistentes do objeto usando o índice e retorna quantos reparou. |

### [`Scenes/Serializacion/SceneSerializer.h`](../../FunshiEngineGL/src/Scenes/Serializacion/SceneSerializer.h)

#### `struct SnapshotEscena`

Cena salva em memória com os mesmos bytes que `SceneSerializer::save` deixa em disco: `indice` é o texto de `BBDDObjetos.txt` (linhas separadas por `\n`) e `objetos` associa cada nome `ObjectN<id>.db` ao binário FOB2 desse objeto.

| Função | Descrição |
|---|---|
| `bool valido() const` | Aplica a mesma regra que `GameScene::validarIndiceSnapshot`: o índice não está vazio, lista pelo menos um objeto e cada nome listado (sem marcadores nem comentários) tem um binário não vazio. |
| `void clear()` | Esvazia o índice e os binários. |

#### `class SceneSerializer`

Salva e carrega a árvore de entidades de um `SceneRegistry`: escreve um índice de texto em pré-ordem com um binário `.db` por objeto e, ao carregar, reconstrói os objetos (a raiz como `ObjetoEscena` e o restante com um componente `Model` vinculado ao `AssetManager`) por meio do `EditorController`, publicando as falhas em `RegistroDiagnosticos`.

| Função | Descrição |
|---|---|
| `void savePreOrder(Position<GameObject * > * root,std::ostream & archive,const std::string & filename,SnapshotEscena * memoria)` | Salva em pré-ordem o objeto de `root` e seus descendentes: escreve o binário de cada objeto em `filename` (ou em `memoria->objetos` se `memoria` não for nulo) e seu nome `ObjectN<id>.db` no índice, envolvendo os filhos entre `=>` e `<=`. Se um filho tiver id 0, reserva um id livre antes de salvá-lo; se o binário de um objeto falhar, omite essa subárvore. |
| `void loadPreOrder(std::istream & file,GameObject * parent,const std::string & semiPath,const SnapshotEscena * memoria,bool & cargaCompleta)` | Lê recursivamente o índice da cena: para cada linha `ObjectN<id>.db` válida cria o objeto, carrega seu binário de `semiPath` (ou de `memoria->objetos` se `memoria` não for nulo; um binário ausente falha como um arquivo inexistente) e o insere como raiz ou como filho de `parent`, e processa seu bloco `=>`/`<=` de filhos. As linhas inválidas, os filhos com id 0 e as falhas de carregamento ou inserção são publicados como diagnóstico e colocam `cargaCompleta` em `false`. |
| `bool reconstruir(std::istream & indice,const std::string & etiqueta,const std::string & semiPath,const SnapshotEscena * memoria)` | Limpa a cena e a reconstrói a partir do índice já aberto `indice`, em modo de carregamento em lote e garantindo as propriedades da raiz; `etiqueta` nomeia a origem nos diagnósticos. Retorna `true` somente se o carregamento foi completo; captura as exceções e as publica como diagnóstico. |
| `SceneSerializer(SceneRegistry * value,EditorController * controller,AssetManager * assetsManager=nullptr,RegistroDiagnosticos * registro=nullptr)` | Constrói o serializador com a cena, o controlador do editor e, opcionalmente, o `AssetManager` e o registro de diagnósticos (todos ponteiros não proprietários). |
| `void save(const std::string & filename)` | Salva a cena completa: remove os binários órfãos, reescreve `<filename>BBDDObjetos.txt` do zero com o cabeçalho de versão e o percurso em pré-ordem a partir da raiz. Com a árvore vazia, deixa o índice vazio e avisa isso em `stderr`. |
| `bool load(const std::string & pathTxt,const std::string & semiPath)` | Carrega a cena a partir do índice `pathTxt` (aberto em binário) e dos binários de `semiPath`: se o índice não existir, cria-o vazio e limpa a cena; se existir, limpa a cena e a reconstrói em modo de carregamento em lote, garantindo as propriedades da raiz. Retorna `true` somente se o carregamento foi completo; captura as exceções e as publica como diagnóstico. |
| `void save(SnapshotEscena & destino)` | Salva a cena em `destino` com os mesmos bytes que `save(filename)` (índice e um binário por objeto, sem tocar no disco) e com o mesmo efeito sobre a cena viva: um filho com id 0 recebe um id livre antes de ser escrito. Com a árvore vazia deixa o índice vazio e avisa em `stderr`. |
| `bool load(const SnapshotEscena & origen)` | Reconstrói a cena a partir de `origen` da mesma forma que `load(pathTxt, semiPath)` a partir dos arquivos que `save(filename)` teria escrito. Retorna `true` somente se o carregamento foi completo. |

### [`Scenes/Serializacion/SceneSerializer.cpp`](../../FunshiEngineGL/src/Scenes/Serializacion/SceneSerializer.cpp)

#### Funções livres e internas

| Função | Descrição |
|---|---|
| `void recolectarIdsRecursivo(SceneRegistry * scene,Position<GameObject * > * root,std::unordered_set<int> & ids)` | Adiciona a `ids` o id do objeto de `root` e, recursivamente, os de todos os seus descendentes na árvore de entidades da cena. |
| `void limpiarBinariosHué limpiarBinariosHuérfanos(SceneRegistry * scene,const std::string & filename)` | Função `limpiarBinariosHuérfanos`: no diretório `Scene` de binários apaga os arquivos `ObjectN<id>.db` cujo id não pertence à árvore atual da cena, preservando sempre `ObjectN0.db`, e informa cada exclusão ou erro em `stderr`. |

### [`Scenes/Serializacion/SceneSerializerCarga.cpp`](../../FunshiEngineGL/src/Scenes/Serializacion/SceneSerializerCarga.cpp)

#### Funções livres e internas

| Função | Descrição |
|---|---|
| `bool idDesdeLinea(const std::string & name,int & id)` | Extrai o id de um nome com o padrão estrito `ObjectN<entero>.db` (admite sinal negativo). Retorna `false` se não cumprir o padrão, se o id for vazio ou se não couber em `int`. |
| `void saltarBloqueHijos(std::istream & file)` | Se a próxima linha for `=>`, consome o bloco completo de filhos até seu `<=` correspondente; caso contrário, devolve o fluxo à posição anterior. |

### [`Scenes/Serializacion/SceneSerializerDetalle.h`](../../FunshiEngineGL/src/Scenes/Serializacion/SceneSerializerDetalle.h)

#### Funções livres e internas

| Função | Descrição |
|---|---|
| `void recolectarIdsArbol(Position<GameObject * > * root,std::unordered_set<int> & ids)` | Função vazia: ignora seus parâmetros e não adiciona nenhum id. |
| `void publicarFalloEscena(RegistroDiagnosticos * diagnosticos,const std::string & codigo,const std::string & mensaje,NivelDiagnostico nivel)` | Registra uma falha de diagnóstico do módulo `Scenes/SceneSerializer` com o código, a mensagem e o nível fornecidos, no registro indicado ou no global se for `nullptr`. |
| `bool getlineLimpio(std::istream & file,std::string & line)` | Lê uma linha com `std::getline` e remove o `\r` final, se houver. Retorna `false` se não foi possível ler. |

### [`Scenes/Serializacion/SceneSerializerEscena.cpp`](../../FunshiEngineGL/src/Scenes/Serializacion/SceneSerializerEscena.cpp)

#### `struct SceneSerializer::reconstruir::GuardCargaLote`

Guarda RAII local de `SceneSerializer::reconstruir` que coloca o `SceneRegistry` em modo de carregamento em lote enquanto dura a reconstrução da cena.

| Função | Descrição |
|---|---|
| `explicit GuardCargaLote(SceneRegistry * r)` | Inicia o carregamento em lote no registro de cena, se não for nulo. |
| `~GuardCargaLote()` | Finaliza a carga em lote no registro de cena, se não for nulo. |

#### Funções livres e internas

| Função | Descrição |
|---|---|
| `void publicarExcepcionEscena(RegistroDiagnosticos * diagnosticos,const std::string & pathTxt,const std::exception & excepcion)` | Registra como erro de diagnóstico do módulo `Scenes/SceneSerializer` uma exceção ocorrida ao carregar a cena `pathTxt`, com chave `scene-load:<ruta>`, no registro indicado ou no global. |
