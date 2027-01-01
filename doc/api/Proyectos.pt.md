# Referência da API — Proyectos

[Español](Proyectos.md) · [English](Proyectos.en.md) · **Português** · [Русский](Proyectos.ru.md) · [Deutsch](Proyectos.de.md) · [日本語](Proyectos.ja.md)

Ciclo de vida do projeto ativo no editor: entrar em um projeto, criá-lo, renomeá-lo, importá-lo ou excluí-lo conforme as solicitações do menu inicial, salvar sua cena e configuração, e administrar as várias cenas do projeto por meio de seu índice. Inclui o gerenciamento do layout do ImGui por projeto (`LayoutInterfazProyecto`) e a monitoração de alterações externas nos arquivos de `Memory/` (`VigilanteArchivosMemory`).

Cada arquivo de `FunshiEngineGL/src/` aparece com suas classes, structs, uniões e enums; abaixo de cada tipo, uma tabela com todas as suas funções membro. As funções que não pertencem a um tipo (livres, de um namespace ou internas do arquivo) são listadas no final de cada arquivo.

## [`Proyectos/GestorDeProyectos.h`](../../FunshiEngineGL/src/Proyectos/GestorDeProyectos.h)

### `class GestorDeProyectos`

Orquestra o projeto ativo do editor: prepara-o ao iniciar, entra em outro projeto restaurando configuração, janelas e cena, executa as solicitações do `MenuGUI` (abrir, criar, renomear, excluir, desvincular, importar), salva projeto e cena e reescreve caminhos ao mover arquivos. Também administra o índice de cenas do projeto (abrir, criar, duplicar, renomear, apagar, marcar como inicial) e aplica alterações externas detectadas por `VigilanteArchivosMemory`; recebe por injeção `EditorConfig`, `GameScene`, `GUIManager` e `MenuGUI`.

| Função | Descrição |
|---|---|
| `GestorDeProyectos(EditorConfig & config,GameScene * escena,GUIManager * gui,MenuGUI * menu)` | Guarda as referências não proprietárias à configuração, à cena, ao gerenciador de GUI e à fachada do menu, sem projeto ativo. |
| `const std::string & proyectoActual() const` | Retorna o nome do projeto ativo, vazio se não houver. |
| `void fijarProyectoActual(const std::string & nombre)` | Atribui o nome do projeto ativo sem carregar nada. |
| `bool hayProyecto() const` | Retorna `true` se há um projeto ativo. |
| `void fijarAlCambiarProyecto(std::function<void ()> cb)` | Registra a função invocada cada vez que o projeto ativo é carregado ou muda. |
| `void fijarImguiIO(ImGuiIO * io)` | Passa ao gerenciador de layout o `ImGuiIO`, criado depois do gerenciador durante a inicialização. |
| `void aplicarImguiIniDelProyectoActual()` | Faz o ImGui usar o arquivo de layout do projeto ativo, ou nenhum se não houver projeto. |
| `void prepararProyectoAlArrancar()` | Se houver projeto ativo, garante sua estrutura de pastas, registra o acesso, direciona o log de diagnósticos para o projeto, recarrega sua configuração e índice de cenas, configura a GUI e a cena, atualiza a barra de menu, foca a visão de cena e notifica a troca de projeto. |
| `void guardarProyectoCompleto(bool forzarGuardarEscena=true)` | Salva a cena aberta (sempre se `forzarGuardarEscena`, ou apenas se tiver alterações), recolhe na configuração os valores atuais de menu, janelas, gizmo e câmeras, salva a configuração geral e a do projeto e mostra uma mensagem na barra de status. Sem projeto ativo, apenas informa que não há nada a salvar. |
| `void sincronizarProyectoDesdeMenu()` | Executa a solicitação de projeto do menu quando o nome escolhido for diferente do ativo: renomeia a pasta ou alterna se houver renomeação pendente, ou abre ou cria o projeto conforme sua pasta exista, salvando antes o estado do ativo e persistindo a dimensão de um projeto novo. Recusa criar sobre uma pasta existente ou abrir uma inexistente e sempre consome a intenção e o local do menu. |
| `void eliminarProyectoDesdeMenu()` | Atende as solicitações de excluir (apaga a pasta) ou desvincular (retira do registro) um projeto, atualiza perfis de atalhos e a lista; se era o ativo, volta ao estado sem projeto e limpa a raiz de assets e o layout. |
| `void importarProyectoDesdeMenu()` | Se houver solicitação de importação, analisa novamente a origem e a copia para o local solicitado ou a vincula em seu lugar, deixa o resultado no menu e, em caso de sucesso, salva o estado do ativo e entra no projeto importado. |
| `void reflejarProyectoEnMenuBar() const` | Informa à barra de menu o projeto ativo e se ele é 2D, para o diálogo de exportação; não faz nada sem projeto. |
| `void manejarArchivosReubicados(const std::string & rutaAnterior,const std::string & rutaNueva)` | Reescreve na cena os caminhos de recursos que ficavam sob `rutaAnterior` para que apontem para baixo de `rutaNueva` e, se houve alterações, salva a cena imediatamente. |
| `const IndiceEscenas::Indice & indiceEscenas() const` | Retorna o índice de cenas do projeto ativo. |
| `const IndiceEscenas::Entrada & escenaActual() const` | Retorna a entrada do índice da cena aberta, ou a cena inicial se o identificador atual não constar no índice. |
| `std::string prefijoEscenaActual() const` | Retorna o prefixo de caminho dos arquivos da cena aberta dentro do projeto. |
| `std::string rutaBBDDEscenaActual() const` | Retorna o caminho do índice de objetos (`BBDDObjetos.txt`) da cena aberta. |
| `std::string rutaDirEscenaActual() const` | Retorna a pasta com os arquivos de objetos da cena aberta. |
| `bool abrirEscena(const std::string & id,bool guardarAntes)` | Abre outra cena do projeto: opcionalmente salva a atual, conserva suas câmeras ativa e de edição, restaura as da cena de destino, carrega-a e salva a configuração. Retorna `false` sem projeto, se o id não existir ou se o jogo estiver em execução, e `true` se ela já era a aberta. |
| `bool crearEscena(const std::string & nombre,bool guardarAntes,std::string & error)` | Adiciona uma cena ao índice, cria sua pasta, escreve o índice, abre-a e a salva em disco. Retorna `false` com o motivo em `error` sem projeto, com o jogo em execução ou se a validação, a pasta ou a escrita falharem. |
| `bool duplicarEscena(const std::string & id,const std::string & nombre,std::string & error)` | Cria uma nova cena copiando em disco os arquivos da cena `id` (salvando-a antes se for a aberta) e a adiciona ao índice. Retorna `false` com o motivo em `error` se a cena não existir ou se a cópia ou a escrita do índice falharem, apagando a cópia parcial. |
| `bool renombrarEscena(const std::string & id,const std::string & nombre,std::string & error)` | Altera o nome visível da cena no índice e o grava em disco. Retorna `false` com o motivo em `error` se a validação ou a escrita falhar, sem alterar o índice em memória. |
| `bool borrarEscena(const std::string & id,std::string & error)` | Remove a cena do índice, grava-o e depois apaga seus arquivos e seu estado salvo. Retorna `false` com o motivo em `error` se ela não existir, se for a cena aberta ou se a gravação do índice falhar. |
| `bool marcarEscenaInicial(const std::string & id,std::string & error)` | Marca a cena como a que inicia o jogo e escreve o índice. Retorna `false` com o motivo em `error` se a validação ou a escrita falharem. |
| `void fijarAlCambiarEscena(std::function<void ()> cb)` | Registra a função invocada quando a cena aberta ou o índice de cenas muda. |
| `void revisarArchivosExternosProyecto(float dt)` | Atualiza o observador de `Memory/` e registra as alterações externas de configuração ou de índice; fora do modo de jogo aplica a configuração externa e relê o índice, abrindo a cena inicial se a que estava aberta desapareceu. |
| `void revisarIndiceEscenasExterno()` | Chama `revisarArchivosExternosProyecto` com um passo de 0.016 s. |
| `void notificarConfigProyectoGuardada()` | Marca a configuração do projeto como sincronizada com o disco após um salvamento próprio, para que não seja tomada como alteração externa. |
| `CatalogoEscenasJuego::Catalogo catalogoJuego()` | Atualiza índice e configuração se mudaram em disco e retorna o catálogo de cenas para o jogo em execução, com a câmera ativa de cada cena; vazio se não houver projeto. |
| `void fijarArrancarEnEscenaInicial(bool inicial)` | Indica se, ao carregar o índice, a cena inicial é aberta em vez da última aberta no editor. |
| `void configurarVigilanteMemory()` | Apaga as alterações externas em espera e configura o observador sobre a pasta `Memory/`, a configuração e o índice do projeto ativo, ou o limpa se não houver projeto. |
| `void recordarSelloIndice()` | Marca o índice de cenas como sincronizado com o disco. |
| `void recordarSelloConfig()` | Marca a configuração do projeto como sincronizada com o disco. |
| `bool refrescarIndiceDesdeDiscoSiCambio()` | Se o índice mudou em disco, relê-o e o marca como sincronizado. Retorna `true` se o substituiu e `false` se não houver projeto, se não mudou ou se não foi possível lê-lo. |
| `void aplicarConfigExternaEnEditor()` | Recarrega a configuração do projeto modificada fora do editor e, se ela mudou, aplica à cena e à GUI janelas, gizmo, câmera ativa e câmera de edição. |
| `void cargarIndiceEscenas()` | Lê o índice de cenas do projeto (ou usa o índice padrão se estiver corrompido), configura o observador e escolhe a cena a abrir: a inicial, se foi solicitada, ou a última aberta, se ainda existir; ajusta as câmeras salvas dessa cena. |
| `bool escribirIndiceEscenas(std::string & error)` | Escreve o índice de cenas em disco e o marca como sincronizado. Retorna `false` com o motivo em `error` se falhar. |
| `void cargarEscenaActual()` | Limpa o histórico de desfazer, define a dimensão, carrega a cena aberta e aplica a ela a câmera ativa e a de edição salvas. |
| `void guardarEstadoActivo()` | Se houver projeto ativo, salva em sua configuração o estado de janelas, gizmo e câmeras e a escreve em disco. |
| `void entrar(const std::string & destino)` | Troca o projeto ativo para `destino`: registra o acesso, define a raiz de assets, limpa registros e caches globais, alterna o layout, carrega configuração e índice, restaura janelas, carrega a cena com a dimensão correta, aplica gizmo e câmeras e notifica as mudanças de projeto e cena. |
| `void procesarCargaIniDiferida()` | Executa o carregamento em espera do layout do projeto; deve ser chamada após `ImGui::NewFrame()`. |
| `void enfocarVistaEscenaAlEntrar()` | Ativa o espaço de trabalho Cena, fecha o editor de texto e solicita o foco na aba Vista de cena quando o layout estiver carregado. |
| `void aplicarFocoVistaEscenaSiPendiente()` | Foca a aba Visualização da cena se houver uma solicitação pendente e o layout já tiver sido carregado. |

## [`Proyectos/GestorDeProyectosEscenas.cpp`](../../FunshiEngineGL/src/Proyectos/GestorDeProyectosEscenas.cpp)

### Funções livres e internas

| Função | Descrição |
|---|---|
| `std::string bbddDe(const std::string & prefijo)` | Retorna o caminho do índice de objetos de uma cena: o prefixo seguido de `BBDDObjetos.txt`. |
| `std::string manifiestoDe(const std::string & prefijo)` | Retorna o caminho do manifesto de assets de uma cena: o prefixo seguido de `SceneAssets.json`. |
| `std::string carpetaDe(const std::string & prefijo)` | Retorna a pasta de objetos de uma cena: o prefixo seguido de `/`. |

## [`Proyectos/LayoutInterfazProyecto.h`](../../FunshiEngineGL/src/Proyectos/LayoutInterfazProyecto.h)

### `class LayoutInterfazProyecto`

Administra o arquivo de layout do ImGui (`imgui.ini`) do projeto ativo, salvo em sua pasta `Memory/`: decide qual arquivo o ImGui usa, grava o layout do projeto que sai e carrega o do que entra no quadro seguinte, quando suas janelas já existem.

| Função | Descrição |
|---|---|
| `void fijarImguiIO(ImGuiIO * io)` | Atribui o `ImGuiIO` sobre o qual o arquivo de layout é configurado. |
| `void aplicarProyecto(const std::string & nombreProyecto)` | Define como arquivo de layout do ImGui o `imgui.ini` do projeto indicado, ou nenhum se o nome for vazio. |
| `void conmutarProyecto(const std::string & nombreProyecto)` | Descarrega o layout vigente, aplica o do projeto indicado e deixa programados seu carregamento adiado e o foco na vista de cena. |
| `void volcarLayoutVigente()` | Grava em disco o layout atual no arquivo ativo do ImGui, se houver um. |
| `void procesarCargaDiferida()` | Se houver um carregamento em espera, lê o layout do disco com `ImGui::LoadIniSettingsFromDisk` e marca os nós de dock como vivos no quadro atual para que preservem seu acoplamento. |
| `void pedirFocoVistaEscena()` | Registra uma solicitação de focar a aba Visão de cena. |
| `void aplicarFocoVistaEscenaSiPendiente()` | Se houver solicitação de foco e não restar carregamento pendente, seleciona a aba Visualização da cena em seu dock e dá foco a ela; aguarda se a janela ainda não existir. |

## [`Proyectos/VigilanteArchivosMemory.h`](../../FunshiEngineGL/src/Proyectos/VigilanteArchivosMemory.h)

### `class VigilanteArchivosMemory`

Detecta alterações externas em `ConfiguracionProyecto.json` e `Escenas.json` dentro de `Memory/` comparando selos (existência, data e tamanho). Usa `FileSystemWatcher` para saber quando consultar o disco, com uma sondagem de reserva e um tempo de estabilização antes de informar uma alteração; não é copiável.

| Função | Descrição |
|---|---|
| `VigilanteArchivosMemory()` | Construtor padrão: monitor não configurado. |
| `~VigilanteArchivosMemory()` | Destrutor padrão: libera o `FileSystemWatcher` próprio. |
| `VigilanteArchivosMemory(const VigilanteArchivosMemory &) = delete` | Construtor de cópia excluído: `VigilanteArchivosMemory` não pode ser copiado. |
| `VigilanteArchivosMemory & operator =(const VigilanteArchivosMemory &) = delete` | Operador de atribuição por cópia excluído: `VigilanteArchivosMemory` não pode ser copiado. |
| `void configurar(const std::string & directorioMemory,const std::string & rutaConfig,const std::string & rutaIndice,float debounceSegundos=0.15f)` | Configura os caminhos de configuração e índice e o tempo de estabilização, cria um `FileSystemWatcher` sobre a pasta `Memory/`, se existir, e toma os selos atuais como sincronizados. |
| `void limpiar()` | Libera o watcher e volta ao estado não configurado. |
| `void marcarConfigSincronizada()` | Consome as notificações do watcher e toma o selo atual da configuração como sincronizado, descartando a estabilização em andamento. |
| `void marcarIndiceSincronizado()` | Consome as notificações do watcher e toma o selo atual do índice como sincronizado, descartando a estabilização em andamento. |
| `void actualizar(float dt,bool & outCambioConfig,bool & outCambioIndice)` | Avança `dt` e decide se consulta os selos: quando o watcher notificou atividade ou quando vence a sondagem de reserva (2.5 s com monitoramento nativo, 0.5 s sem ele). Escreve nas saídas se a configuração ou o índice mudaram de forma estável. |
| `bool configCambioEnDisco() const` | Calcula o selo atual da configuração e retorna `true` se diferir do sincronizado. |
| `bool indiceCambioEnDisco() const` | Calcula o selo atual do índice e retorna `true` se ele difere do sincronizado. |
| `static SelloArchivo calcularSello(const std::string & ruta)` | Retorna o selo do arquivo regular de `ruta` (existência, data em nanossegundos e tamanho); se o caminho for vazio ou não for um arquivo regular, retorna um selo de inexistente. |
| `bool evaluarArchivo(EstadoArchivo & estado,float dt,bool revisarSello)` | Se `revisarSello`, compara o selo atual com o sincronizado e inicia ou reinicia a estabilização; quando o selo permanece igual durante o tempo de estabilização, retorna `true` se diferir do sincronizado, e `false` em qualquer outro caso. |

### `struct VigilanteArchivosMemory::SelloArchivo`

Impressão digital de um arquivo para detectar alterações: se existe, data de modificação em nanossegundos e tamanho em bytes.

| Função | Descrição |
|---|---|
| `bool operator ==(const SelloArchivo & otro) const` | Retorna `true` se existência, data e tamanho coincidem. |
| `bool operator !=(const SelloArchivo & otro) const` | Retorna `true` se algum dos três campos difere. |

### `struct VigilanteArchivosMemory::EstadoArchivo`

Estado de monitoramento de um arquivo: caminho, último selo sincronizado, último selo observado e acumulador do tempo de estabilização em espera.
