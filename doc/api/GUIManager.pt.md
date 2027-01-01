# Referência da API — GUIManager

[Español](GUIManager.md) · [English](GUIManager.en.md) · **Português** · [Русский](GUIManager.ru.md) · [Deutsch](GUIManager.de.md) · [日本語](GUIManager.ja.md)

Composição central da interface do editor. `GUIManager` cria e possui todas as janelas e serviços de GUI, conecta-os entre si e ao bus de eventos do editor, vincula-os aos recursos da cena ativa e persiste a visibilidade das janelas registradas.

Cada arquivo de `FunshiEngineGL/src/` aparece com suas classes, structs, uniões e enums; abaixo de cada tipo, uma tabela com todas as suas funções membro. As funções que não pertencem a um tipo (livres, de um namespace ou internas do arquivo) são listadas no final de cada arquivo.

## [`GUIManager/FirmaClaves.h`](../../FunshiEngineGL/src/GUIManager/FirmaClaves.h)

### `class FirmaClaves`

Sequência de chaves com a qual um mapa de estados (o das janelas do menu) foi montado pela última vez. Se a sequência de um frame é a mesma que a guardada, o mapa já tem essas chaves e basta atualizar seus valores; se não, é preciso refazê-lo. A sequência nova fica guardada reutilizando as strings.

| Função | Descrição |
|---|---|
| `void comenzar() noexcept` | Começa a percorrer a sequência do frame. |
| `bool agregar(const std::string & clave)` | Adiciona a chave seguinte e retorna `true` se a sequência continua igual à guardada até essa chave inclusive; a partir da primeira diferença guarda as chaves novas e retorna `false`. |
| `bool terminar()` | Retorna `true` se a sequência completa é igual à guardada e deixa guardada a do frame. |
| `void olvidar() noexcept` | Esquece a sequência guardada: a próxima nunca é igual. |

## [`GUIManager/GUIManager.h`](../../FunshiEngineGL/src/GUIManager/GUIManager.h)

### `class GUIManager`

Dono e ponto de acesso dos painéis do editor (menu inicial, explorador de arquivos, hierarquia, inspetor, barra de menu, dock, console, editor de texto, cenas, painéis de mods, oficina de efeitos e espaços de trabalho de animações, sprites e efeitos), do `EditorEventBus` e dos serviços de área de transferência e drop. Vincula e desvincula os painéis da cena, mantém o espaço de trabalho ativo e um registro de janelas cuja visibilidade é persistida e alternada por nome.

| Função | Descrição |
|---|---|
| `std::vector<GeneralUserInterface * > ventanasPersistentes() const` | Retorna as janelas registradas, cuja visibilidade é persistida; o inspetor de objetos não é registrado e fica de fora. |
| `GUIManager(GLFWwindow * window)` | Cria as janelas e serviços do editor: explorador de arquivos vazio com área de transferência e receptor de drop sobre `window`, ícones e seu catálogo, barra de status, console, editor de texto, painel de cenas, espaços de trabalho e estado da interface. Conecta-os entre si e ao bus do editor, registra as janelas persistentes e inscreve-se nos eventos de abertura em editores e de troca de câmera ativa. |
| `~GUIManager()` | Desvincula a cena, cancela as inscrições no bus do editor e remove a área de transferência e o receptor de drop do explorador antes de liberar os painéis. |
| `void bindScene(SceneRegistry * scene,EditorController * editor,EventBus * events,std::function<DimensionProyecto ()> dimensionProvider={})` | Vincula a hierarquia, a barra de status, o inspetor e os espaços de animações e efeitos ao registro de cena, ao controlador do editor e ao bus de eventos dados; também passa ao inspetor o motor de áudio e, se recebido, o provedor de dimensão do projeto. |
| `void unbindScene()` | Anula as referências à cena, ao editor, ao motor de áudio e à pré-visualização de material, e desvincula deles a hierarquia, a barra de status, o inspetor, os espaços de trabalho e os callbacks da barra de menu. Deve ser chamado antes de destruir a cena. |
| `EditorEventBus * getEditorEventBus()` | Retorna o barramento de eventos interno do editor que o gerenciador possui. |
| `MenuGUI * getMenuGUI()` | Retorna a fachada do menu inicial do motor. |
| `TreeFilesInterface * getTreeFilesGUI()` | Retorna o painel de árvore do explorador de arquivos. |
| `SettingsObjectInterface * getSettingGUI(GameObject * gameObject)` | Retorna o inspetor de objetos. Com `nullptr`, oculta-o; com um objeto, atribui a ele o controlador do editor, troca o objeto inspecionado se for diferente do atual e o torna visível. |
| `void removeSettingsGUI()` | Oculta o inspetor de objetos. |
| `SceneMenuBarInterface * getMenuBarGUI()` | Retorna a barra de menu da cena. |
| `SceneMenuBarInterface * getMenuBarGUI(bool * targetBool)` | Atribui `targetBool` como indicador de ativação da barra de menu e retorna a barra. |
| `SceneSelectedInterface * getSelecteableGUI()` | Retorna o painel de hierarquia da cena. |
| `ContentFolderInterface * getContentFolderGUI()` | Retorna o painel de conteúdo de pasta do explorador de arquivos. |
| `DockSpaceInterface * getDockSpaceGUI()` | Retorna o painel de dock que organiza as janelas do editor. |
| `IconosGUI * getIconosGUI()` | Retorna o gerenciador de ícones da GUI. |
| `StatusBarInterface * getStatusBarGUI()` | Retorna a barra de status do editor. |
| `TerminalInterface * getTerminalGUI()` | Retorna a janela de console. |
| `EditorTextoInterface * getEditorTextoGUI()` | Retorna a janela do editor de texto. |
| `PanelesModsInterface * getPanelesModsGUI()` | Retorna o contêiner dos painéis fornecidos pelos mods carregados. |
| `AnimacionesParticulasInterface * getAnimacionesParticulasGUI()` | Retorna a janela da oficina de animações e partículas. |
| `PanelEscenas * getPanelEscenasGUI()` | Retorna o painel de cenas do projeto. |
| `EditorAnimaciones * getEditorAnimacionesGUI()` | Retorna o espaço de trabalho de animações. |
| `EditorEfectos * getEditorEfectosGUI()` | Retorna o espaço de trabalho de efeitos. |
| `EditorSprites * getEditorSpritesGUI()` | Retorna o espaço de trabalho de sprites. |
| `EspacioTrabajoEditor espacioActivo() const` | Retorna o espaço de trabalho do editor que se encontra ativo. |
| `void setEspacioActivo(EspacioTrabajoEditor espacio)` | Altera o espaço de trabalho ativo. Ao sair do espaço de cena, captura o estado das abas do dock e, ao voltar a ele, solicita restaurá-lo; também atualiza a barra de menu. Não faz nada se o espaço não mudar. |
| `void setTextureManager(TextureManager * manager)` | Atribui o gerenciador de texturas aos espaços de trabalho de sprites e efeitos. |
| `IEstadoInterfaz * getEstadoInterfaz()` | Retorna o estado de captura de teclado e mouse do ImGui que o módulo de entrada consulta. |
| `SidebarOrbitaGUI * getSidebarOrbitaGUI()` | Retorna a barra lateral que mostra o raio de órbita da câmera. |
| `void setAudioEngine(AudioEngine * motor)` | Armazena o motor de áudio da cena e o repassa ao inspetor para os componentes de áudio. |
| `void setPreviewMaterial(IPreviewMaterial * preview)` | Armazena o serviço de pré-visualização de materiais da cena, que pode ser `nullptr`, e o repassa ao inspetor. |
| `void registrarVentana(GeneralUserInterface * ventana)` | Adiciona a janela ao registro central se não for `nullptr` e ainda não estiver registrada; sua visibilidade passa a ser persistida e pode ser alternada pelo nome. |
| `void configurarProyecto(const std::string & nombreProyecto)` | Prepara a GUI para o projeto `nombreProyecto`: volta ao espaço de cena, fecha os arquivos do editor de texto, define o diretório do console e configura a pasta `src` do projeto no explorador de arquivos e nos espaços de animações, efeitos e sprites. |
| `void setDimensionProyecto(DimensionProyecto dimension)` | Armazena a dimensão do projeto (2D ou 3D) e a propaga ao espaço de trabalho de animações. |
| `void restaurarEstadosVentanas(const std::map<std::string,bool> & estados)` | Aplica a cada janela registrada a visibilidade salva com seu nome; o editor de texto fica oculto se não tiver entrada. Também restaura o estado dos painéis de mods presentes no mapa. |
| `std::map<std::string,bool> obtenerEstadosVentanas() const` | Retorna um mapa com a visibilidade atual de cada janela registrada e de cada painel de mod, indexado pelo nome da janela. |
| `void setEstadoVentana(const std::string & nombre,bool abierta)` | Altera a visibilidade da janela registrada com esse nome; se for o editor de texto e ele for aberto, solicita-lhe o foco. Se nenhum painel registrado coincidir, aplica o estado ao painel de mod com esse nome. |
| `void sincronizarVentanasMenu(bool ventanaCamarasAbierta=false)` | Atualiza as caixas do menu Janelas com a visibilidade atual das janelas, incluída a de câmeras segundo `ventanaCamarasAbierta`, e a lista de painéis de mods. Se as chaves das janelas são as mesmas do frame anterior, altera só os valores do mapa do menu; se mudaram, o refaz. A lista de painéis de mods é substituída só quando muda. É chamado uma vez por frame. |
