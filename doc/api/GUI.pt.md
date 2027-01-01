# Referência da API — GUI

[Español](GUI.md) · [English](GUI.en.md) · **Português** · [Русский](GUI.ru.md) · [Deutsch](GUI.de.md) · [日本語](GUI.ja.md)

Base das janelas ImGui do editor e registro centralizado de seus nomes. `GeneralUserInterface` define o ciclo abrir, desenhar conteúdo e fechar que os painéis implementam, e `WindowNames` fornece os identificadores internos e os títulos traduzidos compartilhados pelo dock e pelos painéis.

Cada arquivo de `FunshiEngineGL/src/` aparece com suas classes, structs, uniões e enums; abaixo de cada tipo, uma tabela com todas as suas funções membro. As funções que não pertencem a um tipo (livres, de um namespace ou internas do arquivo) são listadas no final de cada arquivo.

## Arquivos da raiz de `GUI/`

### [`GUI/GeneralUserInterface.h`](../../FunshiEngineGL/src/GUI/GeneralUserInterface.h)

#### `class GeneralUserInterface`

Classe base abstrata das janelas ImGui do editor. Guarda o nome interno, o estado de visibilidade e as flags da janela; `initGUI()` e `endGUI()` abrem e fecham a janela, e cada painel derivado implementa `contentGUI()` e `printGUI()`.

| Função | Descrição |
|---|---|
| `GeneralUserInterface(string nameGUI,bool stateGUI,ImGuiWindowFlags flagGUI)` | Constrói a janela com seu nome interno, seu estado de visibilidade inicial e suas flags do ImGui. |
| `virtual ~GeneralUserInterface() = default` | Destrutor virtual padrão. |
| `void setNameGui(string nameGUI)` | Substitui o nome interno da janela. |
| `void setStateGui(bool stateGUI)` | Altera o estado de visibilidade (aberta ou fechada) da janela. |
| `const string & getNameGui() const` | Retorna uma referência constante ao nome interno da janela. |
| `bool getStateGui() const` | Retorna o estado de visibilidade da janela. |
| `ImGuiWindowFlags getFlagGui() const` | Retorna as flags do ImGui da janela. |
| `virtual void initGUI()` | Abre a janela com `ImGui::Begin` usando o título traduzido de `WindowNames::titulo`, o estado de visibilidade (que o ImGui pode colocar em `false` ao fechá-la) e as flags. |
| `virtual void contentGUI() = 0` | Método virtual puro: desenha o conteúdo do painel dentro da janela aberta. |
| `virtual void printGUI() = 0` | Método virtual puro: desenha a janela completa do painel no frame atual. |
| `virtual void endGUI()` | Fecha a janela com `ImGui::End`. |

### [`GUI/RutasAbiertas.h`](../../FunshiEngineGL/src/GUI/RutasAbiertas.h)

#### `class RutasAbiertas::FormaCacheada`

Forma canônica do caminho aberto em um espaço de trabalho: é calculada uma vez e reutilizada enquanto o caminho for o mesmo.

| Função | Descrição |
|---|---|
| `const std::filesystem::path & de(const std::string & ruta)` | Retorna a forma canônica de `ruta`; só a calcula na primeira vez ou quando `ruta` é diferente da anterior. |

#### `class RutasAbiertas::Consulta`

Compara um caminho com um ou vários caminhos abertos com a mesma regra de `coinciden`: a forma canônica do caminho consultado é calculada no máximo uma vez e a de cada caminho aberto vem da sua `FormaCacheada`.

| Função | Descrição |
|---|---|
| `explicit Consulta(const std::string & ruta)` | Prepara a consulta de `ruta`, que precisa continuar viva enquanto a consulta for usada. |
| `bool coincide(const std::string & abierta,FormaCacheada & formaAbierta)` | Retorna `true` se o caminho consultado e `abierta` nomeiam o mesmo arquivo (iguais como texto ou com a mesma forma canônica); `false` se `abierta` estiver vazio. |

#### Funções livres e internas

| Função | Descrição |
|---|---|
| `std::filesystem::path formaCanonica(const std::string & ruta)` | Retorna a forma canônica de `ruta` com `weakly_canonical` (resolve `.`, `..` e os links simbólicos da parte que existe), ou um caminho vazio se falhar. |
| `bool coinciden(const std::string & ruta,const std::string & abierta)` | Retorna `true` se `ruta` e `abierta` nomeiam o mesmo arquivo: são iguais como texto ou têm a mesma forma canônica, também através de links simbólicos. Um caminho aberto vazio não coincide com nada. |
| `bool coinciden(const std::string & ruta,const std::filesystem::path & formaRuta,const std::string & abierta,FormaCacheada & formaAbierta)` | Igual à anterior, com a forma canônica de `ruta` já calculada em `formaRuta` e a de `abierta` obtida de `formaAbierta`. |
| `void calcularFormas(const std::vector<std::string> & rutas,std::vector<std::filesystem::path> & formas)` | Substitui o conteúdo de `formas` pela forma canônica de cada caminho de `rutas`, na mesma ordem. |
| `std::size_t formasCalculadas() noexcept` | Retorna quantas formas canônicas foram calculadas desde que o processo começou. |

### [`GUI/WindowNames.h`](../../FunshiEngineGL/src/GUI/WindowNames.h)

#### Funções livres e internas

| Função | Descrição |
|---|---|
| `std::string titulo(const std::string & nombre)` | Retorna o título para `ImGui::Begin` no formato `<nombre traducido>###<nombre>`, de modo que o ID do ImGui depende apenas do nome interno; se a janela não tiver título traduzível, retorna o nome tal como é. |
| `const char * nombreVisible(const std::string & nombre)` | Retorna o nome visível da janela no idioma vigente, ou `nullptr` se ela não tiver título traduzível. |
| `std::string idImGui(const std::string & nombre)` | Retorna o nome com o qual o ImGui busca ou ancora a janela: `###<nombre>` se tiver título traduzível, ou o nome tal como é. |
| `std::string parteId(const char * nombreImGui)` | Retorna a parte de ID de um nome de janela do ImGui: o que segue `###`, ou o nome inteiro se ele não contiver essa sequência. |

### [`GUI/WindowNames.cpp`](../../FunshiEngineGL/src/GUI/WindowNames.cpp)

#### `struct WindowNames::(anônimo)::TituloVentana`

Par da tabela interna de títulos: nome interno de uma janela do editor e a chave `Localizacion::Texto` de seu título traduzível.

#### Funções livres e internas

| Função | Descrição |
|---|---|
| `const TituloVentana * buscar(const std::string & nombre)` | Busca linearmente o nome na tabela de títulos traduzíveis e retorna sua entrada, ou `nullptr` se a janela não tiver título traduzível. |

## GUI/DockSpaceGUI

Janela raiz de acoplamento (DockSpace) do editor baseada no ImGui. Constrói o layout inicial de painéis, mantém as janelas acopladas dentro do espaço e salva e restaura as abas ativas e o foco ao trocar de espaço de trabalho.

### [`GUI/DockSpaceGUI/DockSpaceInterface.h`](../../FunshiEngineGL/src/GUI/DockSpaceGUI/DockSpaceInterface.h)

#### `class DockSpaceInterface`

Interface ImGui que cria o DockSpace que cobre o viewport principal e distribui nele os painéis do editor (árvore de objetos, cenas, arquivos, ajustes, visualização da cena, pasta, terminal e lista de câmeras). Lembra o último nó válido de cada janela para reacoplar as que ficam flutuando e guarda as abas selecionadas por nó para restaurá-las.

| Função | Descrição |
|---|---|
| `DockSpaceInterface(bool stateGUI)` | Constrói a interface com o nome `WindowNames::EditorDockSpace`, o estado de visibilidade `stateGUI` e a flag `ImGuiWindowFlags_NoDocking`. |
| `void initGUI() override` | Obtém o ID do DockSpace e, se o nó ainda não existir, cria o layout inicial: divide o espaço em coluna esquerda (partida em duas), coluna direita, faixa inferior e nó central, acopla cada painel em seu nó e registra esses nós como último destino válido de cada janela. |
| `void contentGUI() override` | Desenha o DockSpace sobre o viewport principal com o nó central transparente (`PassthruCentralNode`) e as flags de nó de `Widgets`, aplicando o estilo de abas do editor em torno da chamada. |
| `void endGUI() override` | Implementação vazia: o DockSpace não requer fechamento explícito. |
| `void printGUI() override` | Executa em ordem `initGUI`, `contentGUI` e `endGUI`. |
| `void repararVentanasFlotantes()` | Percorre os painéis conhecidos e as janelas de pré-visualização; as que continuam acopladas em uma folha do DockSpace atualizam seu último nó válido, e as que ficaram flutuando são reacopladas nesse último nó ou, se ele deixou de existir, no nó central ou na primeira folha. Não move janelas enquanto são arrastadas com o botão esquerdo do mouse. |
| `void capturarEstadoTabs()` | Guarda a aba selecionada de cada folha que pertence ao DockSpace e o ID da janela com foco de navegação, a menos que seja um popup ou um modal. |
| `void solicitarRestaurarEstadoTabs()` | Agenda a restauração de abas durante os dois quadros seguintes se houver abas ou foco salvos. |
| `void cancelarRestauracionTabs()` | Anula a restauração de abas programada. |
| `bool restauracionTabsPendiente() const` | Indica se restam quadros pendentes de restauração de abas. |
| `void aplicarRestauracionTabsSiPendiente()` | Se houver uma restauração programada e nenhum modal visível, volta a selecionar em cada nó a aba salva que continuar presente, devolve o foco à janela salva se ela estava ativa e desconta um quadro de restauração. |

## GUI/EditorTexto

Editor de texto e código integrado ao editor do motor. `DocumentoTexto` lê e salva arquivos de forma atômica e detecta alterações em disco, e `EditorTextoInterface` apresenta uma janela com abas, realce de sintaxe por linguagem, busca e confirmação ao fechar documentos com alterações não salvas.

### [`GUI/EditorTexto/DocumentoTexto.h`](../../FunshiEngineGL/src/GUI/EditorTexto/DocumentoTexto.h)

#### `class DocumentoTexto`

Documento de texto aberto no editor do motor: guarda o caminho, o último conteúdo lido ou salvo e a data de modificação do arquivo. Decide quais extensões são editadas no motor, a qual linguagem correspondem, e salva de forma atômica; cada aba de `EditorTextoInterface` contém um.

| Função | Descrição |
|---|---|
| `static bool esEditable(const std::string & ruta)` | Retorna `true` se a extensão do arquivo constar na lista de formatos que são abertos no editor do motor (texto, código C/C++, Java, Rust, Kotlin, web, GLSL, Lua, JSON, YAML, INI, `.fnep`, `.log`, entre outros). |
| `static Lenguaje lenguajeDe(const std::string & ruta)` | Retorna a `Lenguaje` que corresponde à extensão do arquivo; as extensões não reconhecidas geram `Texto`. |
| `bool abrir(const std::string & ruta,std::string & error)` | Lê o arquivo completo em binário e o guarda como conteúdo salvo, junto com o caminho e sua data de modificação. Retorna `false` e deixa o caminho em `error` se não for possível abri-lo. |
| `bool guardar(const std::string & texto,std::string & error)` | Escreve `texto` em um `.tmp` e o renomeia sobre o arquivo; se tiver sucesso, atualiza o conteúdo salvo e a data. Retorna `false` e deixa o caminho em `error` se a escrita ou a renomeação falharem. |
| `bool estaSucio(const std::string & textoActual) const` | Retorna `true` se `textoActual` diferir do último conteúdo salvo. |
| `bool cambioEnDisco() const` | Retorna `true` se a data de modificação do arquivo em disco diferir da registrada ao abrir ou salvar. |
| `const std::string & ruta() const` | Retorna o caminho do documento. |
| `const std::string & textoGuardado() const` | Retorna o último conteúdo lido ou salvo. |
| `std::string nombre() const` | Retorna o nome de arquivo do documento, sem a pasta. |
| `static std::string extension(const std::string & ruta)` | Retorna a extensão do arquivo em minúsculas, com o ponto. |
| `void recordarFecha()` | Registra a data de modificação atual do arquivo em disco. |

#### `enum DocumentoTexto::Lenguaje`

Linguagem associada a um documento conforme sua extensão: `Texto`, `Cpp` (inclusive Java, JavaScript, Rust e Kotlin), `C`, `Glsl` ou `Lua`.

### [`GUI/EditorTexto/EditorTextoInterface.h`](../../FunshiEngineGL/src/GUI/EditorTexto/EditorTextoInterface.h)

#### `class EditorTextoInterface`

Janela do editor de texto do motor, derivada de `GeneralUserInterface`. Gerencia várias abas de documentos com realce de sintaxe por meio de `TextEditor`, salvamento com Ctrl+S, busca com Ctrl+F, detecção de alterações externas em disco e confirmação ao fechar documentos com alterações não salvas.

| Função | Descrição |
|---|---|
| `EditorTextoInterface()` | Construtor: registra a janela com o nome `WindowNames::EditorTexto`, inicialmente fechada e sem receber foco ao aparecer. |
| `void abrir(const std::string & ruta)` | Abre o arquivo em uma nova aba, ou foca a existente se ele já estava aberto, e traz a janela para a frente. Configura o realce conforme a extensão, tabulação de 4 e o conteúdo lido; se não conseguir abri-lo, mostra uma mensagem de erro. |
| `void cerrarTodas()` | Fecha todas as abas sem salvar e restabelece o estado interno de foco, mensagens e busca. |
| `void solicitarFoco()` | Solicita que a janela passe para a frente no próximo quadro. |
| `bool focoSolicitado() const` | Retorna `true` se foi solicitado trazer a janela para a frente. |
| `std::size_t cantidadAbiertos() const` | Retorna a quantidade de abas abertas. |
| `bool estaAbierto(const std::string & ruta) const` | Retorna `true` se a janela estiver visível e o arquivo estiver aberto em alguma aba, comparando caminhos normalizados. |
| `bool esArchivoActivo(const std::string & ruta) const` | Retorna `true` se a janela estiver visível e o arquivo for o da aba ativa. |
| `std::string rutaActiva() const` | Retorna o caminho do documento da aba ativa, ou uma string vazia se a janela estiver oculta ou se não houver aba ativa. |
| `void contentGUI() override` | Desenha o conteúdo da janela: verifica alterações em disco, barra de ferramentas, abas reordenáveis com marca de alterações não salvas, aviso de alteração externa com opções para recarregar ou ignorar, área de código com fonte monoespaçada e menu de contexto de copiar, recortar, colar e selecionar o texto inteiro, barra de status e modal de fechamento. Atende Ctrl+S e Ctrl+F quando a janela tem foco. |
| `void printGUI() override` | Desenha a janela com tamanho inicial de 760 × 520 pixels escalados, traz para a frente se solicitado e chama `contentGUI` quando ela fica visível. |
| `void guardar(Pestana & pestana)` | Salva o texto da aba em disco; se tiver sucesso, limpa as marcas de alterações e de alteração externa e mostra um aviso de salvamento, e se falhar mostra uma mensagem de erro. |
| `void recargar(Pestana & pestana)` | Volta a ler o arquivo da aba e substitui o texto do editor, descartando as alterações não salvas; sempre limpa a marca de alteração externa. |
| `void cerrar(std::size_t indice)` | Fecha a aba do índice indicado e ajusta o índice ativo se ficar fora do intervalo. |
| `void revisarDisco()` | No máximo uma vez por segundo verifica se os arquivos abertos mudaram em disco: recarrega os que não têm alterações não salvas e marca com aviso os que têm. |
| `void aplicarPaletaTema(TextEditor & editor) const` | Aplica ao editor a paleta escura ou clara conforme o brilho da cor de texto do estilo atual do ImGui. |
| `void dibujarBarraHerramientas()` | Desenha a barra de ferramentas com os botões Salvar (realçado se houver alterações), Recarregar, Desfazer, Refazer e Buscar, e à direita um indicador de alterações não salvas ou a última mensagem. |
| `void dibujarBarraBusqueda(Pestana & pestana)` | Desenha a barra de busca se estiver ativa: campo de texto (Enter busca, Shift+Enter para trás), botões Anterior e Próximo, quantidade de ocorrências e botão ou Escape para fechá-la. |
| `void dibujarBarraEstado(const Pestana & pestana)` | Desenha a barra de status inferior com o caminho curto (menu de contexto para copiar o caminho completo) e, à direita, linha e coluna do cursor, quantidade de linhas, codificação e linguagem. |
| `void dibujarEstadoVacio()` | Desenha um cartão centralizado com o título do editor e o aviso de que não há arquivos abertos. |
| `void dibujarModalCerrar()` | Se houver uma aba com alterações pedindo para ser fechada, mostra um modal para salvar e fechar, descartar as alterações e fechar, ou cancelar (também com Escape). |
| `void buscarEnPestana(Pestana & pestana,bool haciaAtras)` | Busca o texto do filtro no documento sem diferenciar maiúsculas ASCII, conta as ocorrências e seleciona a seguinte ou a anterior em relação ao cursor, voltando ao início ou ao fim. |
| `~EditorTextoInterface() = default` | Destrutor padrão; libera as abas e seus editores. |

#### `struct EditorTextoInterface::Pestana`

Estado de uma aba do editor: documento, caminho normalizado, controle `TextEditor`, nome da linguagem, se tem alterações não salvas e se o arquivo mudou em disco.

### [`GUI/EditorTexto/EditorTextoInterface.cpp`](../../FunshiEngineGL/src/GUI/EditorTexto/EditorTextoInterface.cpp)

#### Funções livres e internas

| Função | Descrição |
|---|---|
| `std::string extensionMinusculas(const std::string & ruta)` | Retorna a extensão do arquivo em minúsculas, com o ponto. |
| `TextEditor::LanguageDefinition definicionJava()` | Retorna uma definição de linguagem Java para o editor de código, baseada na de C++ com as palavras-chave de Java e tipos conhecidos como `String`, `List` ou `Comportamiento`. |
| `TextEditor::LanguageDefinition definicionKotlin()` | Retorna uma definição de linguagem Kotlin para o editor de código, baseada na de C++ com as palavras-chave de Kotlin. |
| `TextEditor::LanguageDefinition definicionRust()` | Retorna uma definição de linguagem Rust para o editor de código, baseada na de C++ com as palavras-chave de Rust. |
| `TextEditor::LanguageDefinition definicionJson()` | Retorna uma definição de linguagem JSON para o editor de código com expressões regulares para strings, números, identificadores e pontuação, sem comentários e com as palavras-chave `true`, `false` e `null`. |
| `TextEditor::LanguageDefinition definicionParaRuta(const std::string & ruta,std::string & nombreSalida)` | Retorna a definição de linguagem para realçar o arquivo de acordo com sua extensão (Java, Kotlin, Rust, JSON, C++, C, GLSL, Lua ou JavaScript) e escreve seu nome visível em `nombreSalida`; para outras extensões retorna uma definição simples com o nome `HTML`, `CSS`, `Markdown` ou `Texto`. |
| `TextEditor::Palette construirPaletaModerna(bool oscuro)` | Constrói a paleta de cores do editor de código na variante escura ou clara; o cursor e a seleção usam a cor de destaque ativa do ImGui. |
| `std::string textoNormalizado(const TextEditor & editor,const std::string & original)` | Retorna o texto do editor removendo a quebra de linha final que o controle adiciona quando o conteúdo original não terminava com uma. |
| `std::string rutaCorta(const std::string & ruta)` | Retorna uma forma curta do caminho: `carpeta/archivo`, ou apenas o arquivo se não tiver pasta pai. |
| `std::string minusculasAscii(std::string s)` | Retorna a string com os caracteres ASCII convertidos em minúsculas. |
| `std::string normalizarRutaComparacion(const std::string & ruta)` | Normaliza um caminho para compará-lo: forma canônica ou normalizada lexicamente, com separadores `/`. Retorna uma string vazia se a entrada for vazia. |

## GUI/EfectosGUI

Janelas do editor dedicadas a efeitos visuais. Contém a oficina de efeitos, que permite configurar perfis de partículas e clipes de animação de `Transform` e salvá-los como arquivos JSON nos assets do projeto.

### [`GUI/EfectosGUI/AnimacionesParticulasInterface.h`](../../FunshiEngineGL/src/GUI/EfectosGUI/AnimacionesParticulasInterface.h)

#### `class AnimacionesParticulasInterface`

Janela do editor (oficina de efeitos) derivada de `GeneralUserInterface` com duas visualizações: uma edita um perfil de partículas próprio (vida, velocidade, aceleração, atrito, textura e curvas de tamanho e cor) e o gera como `.json` em `Particulas/`; a outra edita um `ClipAnimacion` e o salva como `.anim.json` em `Animaciones/`. Não depende da seleção da cena e permite carregar arquivos existentes arrastando-os.

| Função | Descrição |
|---|---|
| `AnimacionesParticulasInterface()` | Construtor: registra a janela com o nome `WindowNames::AnimacionesParticulas`, fechada por padrão e sem flags do ImGui. |
| `void contentGUI() override` | Desenha o conteúdo da janela: uma barra com um seletor segmentado entre partículas e animações, a vista escolhida e, se existir, a mensagem da última operação colorida como erro ou sucesso. |
| `void printGUI() override` | Desenha a janela com o estilo dos painéis se estiver aberta, delegando o conteúdo para `contentGUI`. |
| `void pestanaParticulas()` | Desenha a visão de partículas: dados gerais, curvas de tamanho e de cor, e a área de carregamento e geração do arquivo. |
| `void pestanaAnimaciones()` | Desenha a visão de animações: nome e loop do clipe, a lista de keyframes com seu tempo, easing e canais opcionais, botões para adicionar e remover keyframes, a área para carregar um `.anim.json` arrastado e o botão que gera o clipe. |
| `void dibujarDatosGenerales()` | Desenha a caixa de dados gerais do perfil (nome, intervalos de vida e velocidade, aceleração, atrito) e o campo de textura, que aceita por arraste uma imagem válida salvando seu caminho relativo e permite removê-la. |
| `void dibujarCurvaTamanos()` | Desenha a curva de tamanhos ao nascer: um campo para a quantidade de pontos (0 a 64), que redimensiona a lista preenchendo com 1, e um campo por ponto. |
| `void dibujarCurvaColores()` | Desenha a curva de cores ao nascer: um campo para a quantidade de pontos (0 a 64), que redimensiona a lista preenchendo com branco opaco, e um seletor RGBA por ponto. |
| `void dibujarZonaCarga()` | Desenha a caixa de arquivo: um destino de arraste que carrega um perfil `.json` no editor e informa o resultado, o campo do nome de arquivo e o botão que chama `generarPerfil`. |
| `void generarPerfil()` | Salva o perfil em `Particulas/<nombre>.json` dentro da raiz de assets do projeto e deixa o resultado na mensagem da janela. Falha com mensagem de erro se o nome estiver vazio ou tiver caracteres não permitidos, se não houver projeto aberto, se o arquivo já existir ou se não for possível escrevê-lo. |
| `void generarClipAnimacion()` | Salva o clipe em `Animaciones/<nombre>.anim.json` dentro da raiz de assets, ou sobrescreve o arquivo carregado se o nome coincidir com sua base, e deixa o resultado na mensagem da janela. Falha com mensagem de erro se o nome ficar vazio, tiver caracteres não permitidos, não houver projeto aberto ou não for possível escrevê-lo. |

### [`GUI/EfectosGUI/AnimacionesParticulasInterface.cpp`](../../FunshiEngineGL/src/GUI/EfectosGUI/AnimacionesParticulasInterface.cpp)

#### Funções livres e internas

| Função | Descrição |
|---|---|
| `bool esJson(const char * ruta)` | Indica se o caminho tem extensão `.json`, comparando sem diferenciar maiúsculas de minúsculas. |
| `std::string quitarSufijoClip(std::string nombre)` | Remove do nome o sufixo `.anim.json` ou, se não o tiver, `.json` (sem diferenciar maiúsculas de minúsculas) e retorna o resultado. |

## GUI/Escenas

Janela do editor para administrar as cenas de um projeto. Lista as cenas do índice, permite abrir, criar, renomear, duplicar, excluir e marcar a cena inicial por meio de diálogos modais, e pergunta se as alterações devem ser salvas antes de trocar de cena. Acessa o projeto apenas por meio de callbacks injetados.

### [`GUI/Escenas/PanelEscenas.h`](../../FunshiEngineGL/src/GUI/Escenas/PanelEscenas.h)

#### `struct AccionesEscenas`

Conjunto de callbacks que conectam `PanelEscenas` ao gerenciador de projetos: obter o índice de cenas e a cena atual, consultar se há alterações não salvas e abrir, criar, duplicar, renomear, apagar e marcar uma cena como inicial. As operações retornam `false` e uma mensagem de erro quando falham.

#### `class PanelEscenas`

Janela `GeneralUserInterface` "Escenas" que lista as cenas do projeto com filtro de busca, destaca a aberta e marca a inicial, e oferece um menu de contexto por cena. Gerencia os diálogos modais de nome, exclusão e alterações não salvas, que são desenhados mesmo com a janela fechada, e adia a abertura ou criação de cenas até `procesarOperacionDiferida`.

| Função | Descrição |
|---|---|
| `explicit PanelEscenas(bool visible)` | Cria a janela com o nome `WindowNames::Escenas`, a visibilidade indicada e sem flags do ImGui; fica sem ações conectadas. |
| `void setAcciones(AccionesEscenas acciones)` | Atribui os callbacks que conectam o painel ao projeto. |
| `void setIconosGUI(IconosGUI * iconos)` | Atribui o provedor de ícones usado para o ícone de cena de cada linha; pode ser `nullptr`. |
| `bool conectado() const` | Retorna `true` se houver um callback de índice atribuído, ou seja, se houver um projeto conectado. |
| `const IndiceEscenas::Indice * indice() const` | Retorna um ponteiro para o índice de cenas do projeto, ou `nullptr` se o painel não estiver conectado. |
| `std::string actual() const` | Retorna o identificador da cena aberta, ou uma string vazia se o painel não estiver conectado. |
| `std::string nombreActual() const` | Retorna o nome visível da cena aberta, ou uma string vazia se o painel não estiver conectado. |
| `void solicitarAbrir(const std::string & id)` | Solicita abrir a cena `id`. Não faz nada se não houver conexão, se o painel estiver bloqueado ou se já for a cena atual; se houver alterações não salvas, abre o diálogo de confirmação e, caso contrário, agenda a abertura diferida. |
| `void solicitarNueva()` | Esvazia o campo de nome e abre o diálogo de nova cena, a menos que o painel não esteja conectado ou esteja bloqueado. |
| `void procesarOperacionDiferida()` | Executa a abertura ou criação de cena confirmada durante o frame, salvando antes se assim foi escolhido, e limpa a operação adiada. Se a ação falhar, deixa um aviso localizado com o erro para mostrar na janela. |
| `bool hayOperacionDiferida() const` | Retorna `true` se há uma abertura ou criação de cena aguardando `procesarOperacionDiferida`. |
| `void contentGUI() override` | Desenha a barra superior com o botão de nova cena e o campo de busca, o aviso de erro, se existir, e a caixa que contém a lista de cenas. |
| `void printGUI() override` | Se o painel estiver conectado, desenha a janela quando ela fica visível (com seu conteúdo desabilitado enquanto ela fica bloqueada) e depois desenha os diálogos ativos mesmo que a janela esteja fechada. |
| `void setBloqueado(bool bloqueado)` | Bloqueia ou desbloqueia o painel; bloqueado, não permite abrir nem criar cenas e seu conteúdo é mostrado desabilitado. |
| `bool bloqueado() const` | Retorna `true` se o painel estiver bloqueado. |
| `void dibujarLista()` | Desenha uma linha para cada cena que passa pelo filtro, com ícone, realce da aberta e marca de inicial. Clique duplo ou a opção Abrir solicitam abri-la, e o menu de contexto permite renomear, duplicar, marcar como inicial ou excluir; a exclusão é desabilitada para a cena aberta ou a única. Mostra uma nota se o filtro não tiver resultados. |
| `void dibujarDialogos()` | Abre o popup do diálogo solicitado no frame e desenha o diálogo ativo. Se o popup foi fechado de fora, por exemplo com Escape, esquece o diálogo e a operação associada. |
| `void dialogoNombre(const char * titulo,Dialogo tipo)` | Desenha o modal com campo de nome para criar, renomear ou duplicar uma cena. Ao aceitar, recorta e valida o nome; para uma nova cena agenda a criação (passando antes pelo diálogo de alterações não salvas, se for o caso) e para renomear ou duplicar invoca a ação e mostra o erro se falhar. |
| `void dialogoBorrar()` | Desenha o modal de confirmação de exclusão da cena alvo; ao confirmar, invoca a ação de exclusão e fecha o diálogo, ou mostra o erro se falhar. |
| `void dialogoCambiosSinGuardar()` | Desenha o modal que pergunta o que fazer com as alterações da cena atual: Salvar ou Descartar agendam a operação adiada com ou sem salvamento, e Cancelar ou Escape a descartam. |
| `void pedirDialogo(Dialogo d)` | Marca `d` como diálogo ativo, indica que seu popup deve ser aberto no próximo desenho e limpa o erro. |
| `void cerrarDialogo()` | Desativa o diálogo, limpa o erro e fecha o popup ImGui atual. |
| `std::string validarNombre(const std::string & nombre,const std::string & idIgnorar) const` | Valida um nome de cena e retorna a mensagem de erro localizada se ele estiver vazio, contiver caracteres não válidos em nomes de arquivo ou coincidir com outra cena diferente de `idIgnorar`; retorna uma string vazia se for válido. |
| `void ejecutarPendiente(bool guardar)` | Converte a operação escolhida (abrir ou criar) na operação adiada, copiando o identificador, o nome alvo e se deve ser salvo antes; não faz nada se não houver operação. |
| `std::string nombreDe(const std::string & id) const` | Retorna o nome da cena com identificador `id`, ou o próprio `id` se ele não constar no índice. |

#### `enum PanelEscenas::Dialogo`

Diálogo modal ativo do painel: `Ninguno`, `Nueva`, `Renombrar`, `Duplicar`, `Borrar` ou `CambiosSinGuardar`.

#### `enum PanelEscenas::Pendiente`

Operação executada após responder ao diálogo de alterações não salvas ou que fica adiada até o final do frame: `Ninguno`, `Abrir` ou `Crear`.

### [`GUI/Escenas/PanelEscenas.cpp`](../../FunshiEngineGL/src/GUI/Escenas/PanelEscenas.cpp)

#### Funções livres e internas

| Função | Descrição |
|---|---|
| `std::string recortar(const std::string & s)` | Retorna a string sem espaços, tabulações nem quebras de linha no início e no final; retorna uma string vazia se ela só contiver esses caracteres. |
| `const char * idPopup(int dialogo)` | Retorna o identificador ImGui fixo (`###dlgEscena...`) do popup correspondente ao índice de diálogo fornecido, ou uma string vazia para o índice 0. |
| `std::string tituloPopup(Texto texto,int dialogo)` | Retorna o título localizado de `texto` concatenado com o identificador fixo do popup, de modo que o título visível pode mudar de idioma sem alterar o identificador ImGui. |

## GUI/EspaciosTrabajo

Espaços de trabalho em tela cheia do editor, escolhidos com `EspacioTrabajoEditor`: o editor de grafos de estados de animação (`EditorAnimaciones`), o editor de sprites pixel a pixel (`EditorSprites`) e a oficina de efeitos de tela GLSL (`EditorEfectos`). Inclui o explorador visual de sprites com miniaturas assíncronas e sua lógica pura de listagem e seleção.

### [`GUI/EspaciosTrabajo/EditorAnimaciones.h`](../../FunshiEngineGL/src/GUI/EspaciosTrabajo/EditorAnimaciones.h)

#### `class EditorAnimaciones`

Espaço de trabalho em tela cheia para criar e editar grafos de estados de animação (`.animgraph.json`). Mostra uma tela de nós e transições com zoom e pan, um painel com o objeto vinculado, os arquivos e os parâmetros, um inspetor do estado ou da transição selecionados e uma pré-visualização ao vivo com `MaquinaEstadosAnimacion`; salva em disco e atribui o grafo a `Animador2D`, `AnimadorTransform` ou `AnimadorEsqueletico`, pedindo confirmação antes de perder alterações.

| Função | Descrição |
|---|---|
| `EditorAnimaciones()` | Cria o editor com um novo grafo cujo estado inicial é do tipo `Sprite2D`. |
| `~EditorAnimaciones()` | Libera a textura da pré-visualização. |
| `EditorAnimaciones(const EditorAnimaciones &) = delete` | Construtor de cópia excluído: `EditorAnimaciones` não pode ser copiado. |
| `EditorAnimaciones & operator =(const EditorAnimaciones &) = delete` | Operador de atribuição por cópia excluído: `EditorAnimaciones` não pode ser copiado. |
| `void setSceneRegistry(SceneRegistry * scene)` | Define a cena onde os objetos vinculados são buscados. |
| `void configurarProyecto(const std::string & raizAssets,DimensionProyecto dimension)` | Reinicia o editor para um projeto: define a dimensão, desvincula o objeto, descarta ações pendentes, filtros, a textura de pré-visualização e o explorador de sprites, cria um grafo com o tipo padrão do projeto e volta a escanear seus arquivos. |
| `void setDimensionProyecto(DimensionProyecto dimension)` | Altera a dimensão do projeto e, se o grafo for o vazio padrão, ajusta o tipo de seu estado inicial (`Sprite2D` em 2D, `Esqueletico` em 3D). |
| `DimensionProyecto dimensionProyecto() const` | Retorna a dimensão (2D ou 3D) do projeto configurado. |
| `const std::vector<std::string> & archivosGrafoProyecto() const` | Retorna os caminhos absolutos dos arquivos `.animgraph.json` encontrados no projeto. |
| `const GrafoAnimacion & grafoActual() const` | Retorna o grafo de animação em edição. |
| `void abrirParaObjeto(GameObject * objeto)` | Vincula o objeto e abre o grafo já atribuído a seu animador; se não tiver ou não for possível carregá-lo, cria um novo grafo do tipo do animador com o estado inicial configurado a partir do componente (frames, textura, clip, velocidade, mescla). |
| `bool abrirArchivo(const std::string & rutaAbsoluta)` | Carrega o grafo a partir do arquivo JSON, substitui-o, atualiza nome e seleção, marca o grafo como salvo e reinicia a pré-visualização. Retorna `false` e mostra o erro se o carregamento falhar. |
| `static ModoConfirmacionGrafo evaluarConfirmacion(bool sucio,bool vacioPorDefecto,AccionPendienteGrafo accion)` | Decide como tratar uma ação: `GuardarODescartar` se houver alterações não salvas, `ConfirmarNuevo` se for solicitado um novo grafo e o atual não for o vazio padrão, e `EjecutarDirecto` nos demais casos ou sem ação. |
| `void solicitarNuevoGrafo()` | Cria um grafo novo imediatamente ou, se couber confirmação, deixa-o como ação pendente e solicita abrir o modal. |
| `void solicitarAbrirArchivo(const std::string & rutaAbsoluta)` | Abre o arquivo imediatamente ou o deixa aguardando confirmação se houver alterações não salvas; não faz nada se o caminho estiver vazio ou se for o mesmo arquivo aberto sem alterações. |
| `void solicitarAbrirParaObjeto(GameObject * objeto)` | Abre o grafo do objeto imediatamente ou armazena seu id como ação pendente de confirmação se houver alterações não salvas. |
| `AccionPendienteGrafo accionPendiente() const` | Retorna a ação que aguarda confirmação. |
| `bool modalConfirmacionPendiente() const` | Retorna `true` se o modal de confirmação deve ser aberto no próximo desenho. |
| `void renderizarPantallaCompleta(float x,float y,float ancho,float alto)` | Reconfigura ou reescaneia o projeto se a raiz de assets mudou, avança a pré-visualização e desenha no retângulo dado uma janela fixa com a barra superior (Ctrl+S salva), o painel esquerdo, a tela central e o inspetor com a pré-visualização, além do explorador de sprites e dos modais. |
| `bool tieneCambiosSinGuardar() const` | Retorna `true` se o grafo tiver alterações não salvas. |
| `const std::string & rutaAbierta() const` | Retorna o caminho do arquivo aberto, ou vazio se o grafo não foi salvo. |
| `TipoEstadoAnimacion tipoPorDefectoProyecto() const` | Retorna `Sprite2D` em projetos 2D e `Esqueletico` em projetos 3D. |
| `void nuevoGrafo()` | Cria um grafo novo com o tipo de estado padrão do projeto. |
| `void nuevoGrafo(TipoEstadoAnimacion tipoInicial)` | Substitui o grafo por um padrão com o estado inicial do tipo fornecido, seleciona-o, esvazia o caminho aberto, restabelece o nome `controlador` e reinicia a pré-visualização. |
| `bool guardarActual()` | Se o arquivo aberto mantiver seu nome, sobrescreve-o e recarrega o grafo nos animadores do objeto vinculado que o usam; caso contrário, salva com `guardarComo`. Retorna `false` e mostra o erro se a escrita falhar. |
| `bool guardarComo(const std::string & nombreBase)` | Cria a pasta `Animaciones` se faltar e escreve o grafo como `<nombre>.animgraph.json`, que passa a ser o arquivo aberto. Retorna `false` e mostra o erro se falhar. |
| `void asignarAObjetoVinculado()` | Salva o grafo se necessário e atribui seu caminho relativo ao animador do objeto vinculado, marcando-o como modificado; informa um erro se não houver objeto ou se ele não tiver animador. |
| `GameObject * resolverObjetoVinculado() const` | Retorna o objeto da cena com o id vinculado, ou `nullptr`. |
| `void refrescarArchivosProyecto()` | Percorre recursivamente a raiz de assets e refaz, ordenadas, as listas de grafos (`.animgraph.json`), clipes (`.anim.json`) e texturas (`.png`, `.jpg`, `.jpeg`, `.tga`), e calcula a forma canônica de cada grafo, com a qual a lista destaca o aberto. |
| `void dibujarBarraSuperior()` | Desenha a barra com o nome do grafo e sua marca de alterações, os botões Novo, Salvar, adicionar estado, Centralizar vista e Atribuir ao objeto, e a mensagem de status. |
| `void dibujarPanelIzquierdo(float ancho)` | Desenha o painel esquerdo com o seletor de objeto vinculado, a lista filtrável de grafos do projeto e a edição de parâmetros, cujos valores também controlam a pré-visualização ao vivo. |
| `void dibujarCanvasCentral()` | Desenha a tela com grade, zoom e pan, as transições como arcos com alça arrastável, o nó Qualquer Estado e os nós de estado com suas portas, e gerencia arrastar nós, criar, selecionar e apagar transições e o menu de contexto. |
| `void dibujarInspectorDerecho(float ancho)` | Desenha o inspector do estado selecionado (nome, tipo, textura e frames, clipe, velocidade, mistura, ossos) ou da transição selecionada (mistura, curva e condições), aplicando as alterações ao grafo. |
| `void dibujarVistaPrevia(float ancho)` | Desenha a pré-visualização com o estado ativo, os botões de pausa e reinício e, para estados de sprite, o quadro atual da textura sobre um fundo quadriculado. |
| `void actualizarPreview(float dt)` | Se a pré-visualização estiver em reprodução, avalia as transições da máquina e, para estados de sprite, avança os quadros conforme os FPS, repetindo em loop ou marcando o fim do clip. Antes de avaliar invalida os índices da máquina, porque o editor modifica o grafo no lugar. |
| `void asegurarTexturaPreview(const std::string & rutaTextura)` | Carrega como textura de pré-visualização a imagem indicada ou, se o caminho for vazio, a do `SpriteRenderer` do objeto vinculado; não faz nada se ela já tiver sido carregada e libera a anterior ao mudar. |
| `void liberarTexturaPreview()` | Destrói a textura da pré-visualização no backend de renderização e esquece seu caminho e dimensões. |
| `void sincronizarPreviewMaquina(bool reiniciar=false)` | Com `reiniciar`, reinicia a máquina de pré-visualização com o grafo e volta o quadro a zero; caso contrário, apenas atualiza sua referência ao grafo. |
| `void marcarSucio()` | Marca o grafo com alterações não salvas e atualiza a referência da máquina de pré-visualização. |
| `bool grafoEsVacioPorDefecto() const` | Retorna `true` se o grafo não foi salvo, não tem alterações e tem no máximo um estado, sem transições nem parâmetros. |
| `void limpiarEstadoInteraccion()` | Cancela qualquer arraste de nó ou alça, a criação de transições e o menu de contexto da tela. |
| `void ejecutarAccionPendiente()` | Limpa a ação em espera e a executa: cria um novo grafo, abre o arquivo salvo ou abre o grafo do objeto, se ele ainda existir. |
| `void dibujarModales()` | Desenha o modal de confirmação: para um grafo novo oferece Criar novo ou Cancelar; com alterações não salvas oferece Salvar (e continuar se foi salvo), Descartar ou Cancelar. |

#### `enum EditorAnimaciones::AccionPendienteGrafo`

Ação que aguarda confirmação do usuário: `Ninguna`, `NuevoGrafo`, `AbrirArchivo` ou `AbrirObjeto`.

#### `enum EditorAnimaciones::ModoConfirmacionGrafo`

Resultado da avaliação de uma ação: `EjecutarDirecto`, `ConfirmarNuevo` (pedir confirmação para substituir o grafo) ou `GuardarODescartar` (há alterações não salvas).

### [`GUI/EspaciosTrabajo/EditorAnimaciones.cpp`](../../FunshiEngineGL/src/GUI/EspaciosTrabajo/EditorAnimaciones.cpp)

#### Funções livres e internas

| Função | Descrição |
|---|---|
| `std::string aMinusculas(std::string s)` | Retorna uma cópia de `s` com cada caractere ASCII convertido em minúscula. |
| `bool terminaCon(const std::string & texto,const std::string & sufijo)` | Retorna `true` se `texto` terminar com `sufijo`. |
| `std::string quitarSufijoGrafo(std::string nombre)` | Retorna o nome sem a extensão `.animgraph.json` ou `.json`, sem diferenciar maiúsculas; se não tiver nenhuma, retorna-o tal como é. |
| `std::string carpetaAnimacionesProyecto()` | Retorna a pasta `Animaciones` sob a raiz de assets definida ou, se não houver, sob o diretório atual. |
| `const char * nombreTipoEstado(TipoEstadoAnimacion t)` | Retorna o nome visível do tipo de estado: `Sprite 2D`, `Transform` ou `Esqueletico`. |
| `const char * nombreTipoParam(TipoParametroAnimacion t)` | Retorna o nome visível do tipo de parâmetro: `Bool`, `Int`, `Float` ou `Trigger`. |
| `const char * nombreOperador(OperadorCondicionAnim op)` | Retorna o texto visível do operador de uma condição de transição (`es true`, `==`, `>=`, `disparado` etc.). |
| `void dibujarPuntaFlecha(ImDrawList * dl,ImVec2 punta,GeometriaGrafoAnimacion::Vec2Anim tangente,ImU32 color,float tamano)` | Desenha um triângulo preenchido com vértice em `punta`, orientado de acordo com a tangente e do tamanho indicado. |
| `void dibujarArcoCuadratico(ImDrawList * dl,ImVec2 pIni,ImVec2 ctrl,ImVec2 pFin,ImVec2 pMid,GeometriaGrafoAnimacion::Vec2Anim tangMid,GeometriaGrafoAnimacion::Vec2Anim tangFin,ImU32 color,float grosor,float escalaFlecha)` | Desenha uma curva de Bézier quadrática entre os pontos inicial e final com seu ponto de controle, e pontas de seta no ponto médio e na extremidade final. |
| `bool tieneAlgunAnimador(GameObject * obj)` | Retorna `true` se o objeto tiver um componente `Animador2D`, `AnimadorTransform` ou `AnimadorEsqueletico`. |
| `bool esTemaOscuro()` | Retorna `true` se a cor de texto do estilo do ImGui for clara, o que indica um tema escuro. |
| `ImVec4 acentoConAlfa(float alfa)` | Retorna a cor de destaque do estilo (a de `CheckMark`) com o alfa indicado. |
| `ImVec4 colorConAlfa(const ImVec4 & base,float alfa)` | Retorna a cor base com o alfa substituído. |
| `ImU32 textoSobre(const ImVec4 & fondo)` | Retorna uma cor de texto escura ou clara legível sobre o fundo indicado conforme sua luminância. |
| `void dibujarFondoAjedrez(ImDrawList * dl,const ImVec2 & minP,const ImVec2 & maxP,float celda)` | Preenche o retângulo com um padrão quadriculado de células do tamanho informado, com tons de acordo com o tema claro ou escuro. |

### [`GUI/EspaciosTrabajo/EditorAnimacionesModales.cpp`](../../FunshiEngineGL/src/GUI/EspaciosTrabajo/EditorAnimacionesModales.cpp)

#### Funções livres e internas

| Função | Descrição |
|---|---|
| `bool rutasMismoArchivo(const std::string & a,const std::string & b)` | Retorna `true` se ambos os caminhos não vazios forem iguais ou apontarem para o mesmo arquivo segundo sua forma canônica. |

### [`GUI/EspaciosTrabajo/EditorEfectos.h`](../../FunshiEngineGL/src/GUI/EspaciosTrabajo/EditorEfectos.h)

#### `class EditorEfectos`

Espaço de trabalho Efeitos para editar efeitos de tela. Lista os shaders de fragmento do projeto, permite criar um a partir de um template, editá-lo com realce GLSL e vê-lo compilado ao vivo com `VistaPreviaEfecto` sobre uma imagem de teste com os uniforms que declara; pode adicioná-lo como componente `EfectoPantalla` ao objeto selecionado.

| Função | Descrição |
|---|---|
| `EditorEfectos()` | Cria o editor com uma `VistaPreviaEfecto` sobre o backend de renderização ativo. |
| `~EditorEfectos()` | Chama `destruir`, liberando os recursos da pré-visualização. |
| `void configurarProyecto(const std::string & raizAssets)` | Define a raiz de assets do projeto, fecha o documento aberto, limpa mensagens e erros de compilação e volta a listar os shaders. |
| `void bindEditor(SceneRegistry * escena,EditorController * editor)` | Define a cena e o controlador do editor usados para adicionar o efeito ao objeto selecionado. |
| `void setTextureManager(TextureManager * texturas)` | Define o gerenciador de texturas usado pela pré-visualização para carregar imagens. |
| `bool abrirArchivo(const std::string & rutaAbsoluta)` | Abre o shader indicado; se houver alterações não salvas, deixa-o pendente e pede confirmação. Retorna `true` se ele já estava aberto ou ficou aberto, e `false` se ficou pendente ou falhou. |
| `void renderizarPantallaCompleta(float x,float y,float ancho,float alto)` | Desenha no retângulo indicado uma janela fixa com a barra superior, a lista de shaders, o editor de texto no centro, a pré-visualização à direita e os modais. |
| `void destruir()` | Libera os recursos de GL da pré-visualização e marca que ela deve ser recompilada; deve ser chamada com o contexto de GL vivo. |
| `bool tieneCambiosSinGuardar() const` | Retorna `true` se houver um arquivo aberto cujo texto difere do salvo. |
| `const std::string & rutaAbierta() const` | Retorna o caminho do shader aberto, ou vazio se não houver nenhum. |
| `void refrescarLista(bool forzar)` | Percorre a raiz de assets (omitindo pastas ocultas e `build`) e lista, ordenados, até 500 arquivos de efeito; sem `forzar`, faz isso no máximo a cada dois segundos. |
| `void abrirAhora(const std::string & ruta)` | Abre o arquivo em um `DocumentoTexto` e cria um editor de texto GLSL com a paleta conforme o tema; marca para recompilar e limpa os valores de teste. Se não for possível abri-lo, mostra o erro. |
| `bool guardar()` | Escreve o texto do editor no arquivo aberto, preservando a ausência de quebra de linha final do original. Retorna `false` se não houver arquivo ou a escrita falhar. |
| `void crearNuevo()` | Cria na pasta `Efectos` um arquivo com o modelo de efeito e o nome informado, atualiza a lista e o abre; informa um erro se o nome for inválido, o arquivo já existir ou não puder ser escrito. |
| `void agregarAlSeleccionado()` | Adiciona ao objeto selecionado, por meio de um comando desfazível, um `EfectoPantalla` com o shader aberto e seus parâmetros inicializados com os valores de teste. |
| `void dibujarBarraSuperior()` | Desenha a barra com o nome do shader e sua marca de alterações, os botões Novo, Salvar (habilitado com alterações) e Recarregar, e a última mensagem. |
| `void dibujarLista(float alto)` | Desenha o painel esquerdo com o campo de busca e a lista de shaders por caminho relativo, realçando o aberto; um clique em uma linha o abre. |
| `void dibujarEstadoVacio()` | Desenha um cartão centralizado que indica que é preciso escolher um shader. |
| `void dibujarBarraEstado()` | Desenha o rodapé do editor com o nome do arquivo e a linha, coluna e total de linhas do cursor. |
| `void dibujarEditor(float alto)` | Desenha o editor de texto GLSL (ou o estado vazio), recarrega o arquivo se ele mudou em disco sem alterações locais, salva com Ctrl+S, marca para recompilar ao editar e mostra os erros de compilação e a barra de status. |
| `void dibujarVista(float alto)` | Recompila o fragmento após 400 ms sem alterações, reflete seus uniforms e desenha a pré-visualização 16:9 com o estado de compilação, a imagem de teste, intensidade, pausa de tempo, parâmetros genéricos, valores de teste e o botão para adicioná-lo ao objeto selecionado. |
| `void dibujarValoresPrueba()` | Desenha uma seção com um campo para cada uniform refletido de acordo com seu tipo (float, vetores, cor ou textura) para editar os valores de teste. |
| `void dibujarModales()` | Desenha o modal para criar um novo efeito com seu nome de arquivo e o modal de alterações não salvas com as opções Salvar, Descartar ou Cancelar antes de abrir outro arquivo. |

### [`GUI/EspaciosTrabajo/EditorEfectosVista.cpp`](../../FunshiEngineGL/src/GUI/EspaciosTrabajo/EditorEfectosVista.cpp)

#### Funções livres e internas

| Função | Descrição |
|---|---|
| `bool esImagen(const std::string & ruta)` | Retorna `true` se a extensão for `.png`, `.jpg`, `.jpeg`, `.bmp` ou `.tga`. |
| `void sincronizarPaletaEditor(TextEditor & editor)` | Aplica ao editor de texto a paleta escura ou clara conforme o tema atual, com o fundo da cor de campo dos widgets. |

### [`GUI/EspaciosTrabajo/EditorSprites.h`](../../FunshiEngineGL/src/GUI/EspaciosTrabajo/EditorSprites.h)

#### `enum HerramientaSprite`

Ferramenta ativa do editor de sprites: `Pincel`, `Borrador`, `Cubeta`, `Cuentagotas`, `Linea`, `Rectangulo`, `Elipse` ou `Seleccion`.

#### `class EditorSprites`

Espaço de trabalho em tela cheia para criar e editar sprites PNG pixel a pixel ou folhas de sprites. Mantém um `LienzoSprite` com desfazer e refazer sincronizado com uma textura de GPU, ferramentas de desenho com simetria, seleção retangular, cores primária e secundária com paleta e recentes, transformações, lista de imagens do projeto e pré-visualização animada; ao salvar, invalida a textura no `TextureManager` para recarregá-la no motor.

| Função | Descrição |
|---|---|
| `EditorSprites()` | Cria o editor com uma tela transparente de 32×32 pixels. |
| `~EditorSprites()` | Libera a textura de GPU da tela. |
| `EditorSprites(const EditorSprites &) = delete` | Construtor de cópia excluído: `EditorSprites` não pode ser copiado. |
| `EditorSprites & operator =(const EditorSprites &) = delete` | Operador de atribuição por cópia excluído: `EditorSprites` não pode ser copiado. |
| `void setTextureManager(TextureManager * manager)` | Define o gerenciador de texturas cujas entradas são invalidadas ao salvar um sprite. |
| `void setOnSpriteGuardado(std::function<void (const std::string &)> cb)` | Define o callback opcional que recebe o caminho absoluto de cada PNG salvo. |
| `bool abrirArchivo(const std::string & rutaAbsoluta)` | Atualiza a lista de arquivos e carrega a imagem na tela, atualizando nome e enquadramento. Retorna `false` e mostra o erro se não foi possível carregá-la. |
| `void nuevoLienzo(int ancho,int alto,ColorPixel relleno={0, 0, 0, 0})` | Cria na memória uma tela com as dimensões fornecidas, preenchida com a cor indicada, sem arquivo associado e com o nome `nuevo_sprite`. |
| `void renderizarPantallaCompleta(float x,float y,float ancho,float alto)` | Reconfigura ou reescaneia o projeto se a raiz de assets mudou, sincroniza a textura da tela e desenha no retângulo dado uma janela fixa com atalhos, barra superior, painéis laterais, tela central e modais. |
| `void configurarProyecto(const std::string & raizAssets)` | Reinicia o editor para um projeto: cancela traços, seleção e modais, cria uma tela transparente de 32×32 sem alterações e volta a escanear as imagens da raiz indicada. |
| `bool tieneCambiosSinGuardar() const` | Retorna `true` se a tela tiver alterações não salvas. |
| `const std::string & rutaAbierta() const` | Retorna o caminho do arquivo aberto, ou vazio se a tela não foi salva. |
| `const std::vector<std::string> & archivosProyecto() const` | Retorna os caminhos absolutos das imagens encontradas no projeto. |
| `bool guardarActual()` | Se o arquivo aberto mantiver seu nome, sobrescreve o PNG e notifica sua recarga; caso contrário, salva com `guardarComo`. Retorna `false` e mostra o erro se a escrita falhar. |
| `bool guardarComo(const std::string & nombreBase)` | Cria a pasta `Sprites` se faltar, salva a tela como `<nombre>.png`, deixa-a como arquivo aberto e notifica a recarga da textura. Retorna `false` e mostra o erro se falhar. |
| `void notificarRecargaTextura(const std::string & rutaAbsoluta)` | Invalida a textura no gerenciador de texturas por seu caminho absoluto e relativo e invoca o callback de sprite salvo. |
| `void refrescarArchivosProyecto()` | Percorre recursivamente a raiz de assets e refaz, ordenada, a lista de imagens `.png`, `.jpg`, `.jpeg`, `.bmp` e `.tga`, e calcula a forma canônica de cada uma, com a qual a lista destaca a aberta. |
| `void sincronizarTexturaGpu()` | Se a versão ou o tamanho da tela mudou, atualiza sua textura RGBA com filtragem por vizinho mais próximo no backend de renderização, recriando-a quando as dimensões mudam. |
| `void liberarTexturaGpu()` | Destrói a textura da tela no backend de renderização e reinicia suas dimensões e versão. |
| `void encuadrarEnCanvas(float canvasAncho,float canvasAlto)` | Calcula um zoom inteiro (entre 1 e 32) que deixa o sprite em 78 % da área da tela e o centraliza. |
| `void manejarAtajosTeclado()` | Sem campo de texto ativo, atende Ctrl+S (salvar), Ctrl+Z e Ctrl+Y (desfazer e refazer), as teclas de cada ferramenta, X (trocar cores), Escape (remover a seleção) e Delete (apagar a seleção). |
| `void dibujarBarraSuperior()` | Desenha a barra com o nome do arquivo e sua marca de alterações, os botões Novo, Salvar, Desfazer, Refazer e Enquadrar e a mensagem de status. |
| `void dibujarPanelIzquierdo()` | Desenha o painel esquerdo com as ferramentas e suas opções (tamanho, preenchimento, simetrias, apagar seleção), as transformações (espelhar, girar, redimensionar) e a lista filtrável de imagens do projeto. |
| `void dibujarCanvasCentral()` | Desenha a tela com zoom centralizado no cursor e pan, fundo quadriculado, a textura, as grades de pixels e de folha de sprites, aplica a ferramenta ativa ao desenhar (clique direito captura a cor) e mostra a pré-visualização de figuras, o cursor e um indicador inferior. |
| `void dibujarPanelDerecho()` | Desenha o painel direito com as cores primária e secundária, a paleta base, as cores recentes e a pré-visualização animada da folha de sprites com seus FPS. |
| `void dibujarModales()` | Desenha o modal de novo sprite (largura, altura e fundo transparente) e o de redimensionar (novo tamanho, com ou sem reescalonamento por vizinho mais próximo). |
| `ColorPixel colorPrimarioPx() const` | Retorna a cor primária convertida em bytes RGBA. |
| `ColorPixel colorSecundarioPx() const` | Retorna a cor secundária convertida em bytes RGBA. |
| `void setColorPrimario(ColorPixel c)` | Define a cor primária a partir de uma cor em bytes RGBA. |
| `void registrarColorReciente(ColorPixel c)` | Move ou insere a cor no início dos recentes, sem duplicatas e com um máximo de 12. |

### [`GUI/EspaciosTrabajo/EditorSprites.cpp`](../../FunshiEngineGL/src/GUI/EspaciosTrabajo/EditorSprites.cpp)

#### Funções livres e internas

| Função | Descrição |
|---|---|
| `std::string aMinusculas(std::string s)` | Retorna uma cópia de `s` com cada caractere ASCII convertido em minúscula. |
| `std::string quitarExtensionPng(std::string nombre)` | Retorna o nome sem a extensão `.png` (sem diferenciar maiúsculas); se não a tiver, retorna-o tal como é. |
| `std::string carpetaSpritesProyecto()` | Retorna a pasta `Sprites` sob a raiz de assets definida ou, se não houver, sob o diretório atual. |
| `const char * nombreHerramienta(HerramientaSprite h)` | Retorna o nome visível da ferramenta com seu atalho, por exemplo `Pincel (B)`. |
| `std::uint8_t floatAByte(float v)` | Converte um componente de cor em [0, 1] em um byte em [0, 255], arredondado e limitado. |
| `bool esTemaOscuro()` | Indica se o tema ativo do ImGui é escuro, comparando a luminância da cor de texto com 0,5. |
| `ImVec4 acentoConAlfa(float alfa)` | Retorna a cor de destaque do estilo do ImGui (`ImGuiCol_CheckMark`) com a opacidade `alfa`. |
| `ImVec4 colorConAlfa(const ImVec4 & base,float alfa)` | Retorna a cor `base` com seu canal alfa substituído por `alfa`. |
| `void dibujarFondoAjedrez(ImDrawList * dl,const ImVec2 & minP,const ImVec2 & maxP,float celda)` | Desenha em `dl` um fundo xadrez de lado `celda` dentro do retângulo `minP`-`maxP`, com tons claros ou escuros conforme o tema ativo do editor. |

### [`GUI/EspaciosTrabajo/EspacioTrabajo.h`](../../FunshiEngineGL/src/GUI/EspaciosTrabajo/EspacioTrabajo.h)

#### `enum EspacioTrabajoEditor`

Espaço de trabalho ativo do editor, escolhido a partir da barra de ferramentas: `Escena`, `Animaciones`, `Sprites` ou `Efectos`.

### [`GUI/EspaciosTrabajo/ExploradorSprites.h`](../../FunshiEngineGL/src/GUI/EspaciosTrabajo/ExploradorSprites.h)

#### `class ExploradorSprites`

Diálogo modal reutilizável para navegar pelas pastas de assets do projeto com miniaturas e escolher uma imagem (opcionalmente como folha de sprites com colunas e linhas) ou várias imagens avulsas. Decodifica as miniaturas no pool compartilhado de threads e as envia como texturas a partir da thread de renderização.

| Função | Descrição |
|---|---|
| `ExploradorSprites() = default` | Construtor padrão: explorador fechado, sem pasta nem miniaturas. |
| `~ExploradorSprites()` | Chama `liberarMiniaturas`, destruindo as texturas de miniaturas. |
| `ExploradorSprites(const ExploradorSprites &) = delete` | Construtor de cópia excluído: `ExploradorSprites` não pode ser copiado. |
| `ExploradorSprites & operator =(const ExploradorSprites &) = delete` | Operador de atribuição por cópia excluído: `ExploradorSprites` não pode ser copiado. |
| `void abrir(const std::string & raizAssets,const std::string & rutaRelativaInicial="",int columnasActual=1,int filasActual=1)` | Abre o explorador sob `raizAssets`: se houver caminho inicial, navega até sua pasta e o pré-seleciona; caso contrário, conserva a última pasta visitada (limitada à raiz); obtém as colunas e linhas atuais (folha de sprites se alguma for maior que 1) e lista a pasta. |
| `bool dibujar(ExploradorSpritesDatos::Resultado & out)` | Envia as miniaturas decodificadas e desenha o modal com trilha de navegação, campo de busca, subpastas, grade de miniaturas selecionáveis e opções de folha de sprites. Retorna `true` no quadro em que o usuário confirma (botão ou clique duplo) e deixa a escolha em `out`; ao fechá-lo, libera as miniaturas. |
| `void liberarMiniaturas()` | Invalida as decodificações em andamento incrementando a geração, descarta as já prontas e destrói no backend de renderização todas as texturas de miniaturas. |
| `void reiniciarProyecto()` | Libera as miniaturas e devolve o estado completo (raiz, pasta, filtro, entradas, seleção e opções de folha de sprites) aos seus valores iniciais. |
| `void recargarEntradas()` | Lista novamente as subpastas e imagens da pasta atual aplicando o filtro de texto. |
| `void drenarMiniaturasListas()` | Obtém até seis miniaturas decodificadas por quadro, descarta as de gerações anteriores ou já carregadas e cria suas texturas RGBA com filtragem de vizinho mais próximo. |
| `Rendering::Backend::Handle obtenerMiniatura(const std::string & rutaAbsoluta)` | Retorna a textura de miniatura da imagem se ela já existir; caso contrário, enfileira no pool compartilhado sua decodificação com `stbi_load` e redução a 128 pixels por lado, e retorna `kInvalidHandle` enquanto isso. |

#### `struct ExploradorSprites::MiniaturaDecodificada`

Miniatura decodificada em segundo plano: caminho, geração em que foi solicitada, dimensões e pixels RGBA de até 128 pixels por lado.

#### `struct ExploradorSprites::EstadoMiniaturasAsync`

Estado compartilhado com as tarefas de decodificação: mutex, fila de miniaturas prontas e contador atômico de geração que invalida as solicitações anteriores.

### [`GUI/EspaciosTrabajo/ExploradorSpritesDatos.h`](../../FunshiEngineGL/src/GUI/EspaciosTrabajo/ExploradorSpritesDatos.h)

#### `struct ExploradorSpritesDatos::Entrada`

Entrada da listagem do explorador: nome, caminho relativo à raiz de assets (com `/`), caminho absoluto e se é uma pasta.

#### `struct ExploradorSpritesDatos::Resultado`

Escolha confirmada no explorador: se foi confirmada, se a imagem é usada como folha de sprites com suas colunas e linhas e os caminhos relativos escolhidos.

#### Funções livres e internas

| Função | Descrição |
|---|---|
| `inline std::string aMinusculas(std::string texto)` | Retorna o texto convertido para minúsculas. |
| `inline bool esImagenSprite(const std::string & ruta)` | Retorna `true` se a extensão for `.png`, `.jpg`, `.jpeg`, `.tga` ou `.bmp`, sem diferenciar maiúsculas. |
| `inline bool coincideFiltro(const std::string & nombre,const std::string & filtro)` | Retorna `true` se o filtro estiver vazio ou aparecer no nome sem diferenciar maiúsculas. |
| `inline std::filesystem::path acotarACarpetaRaiz(const std::string & raizAssets,const std::string & carpeta)` | Retorna a pasta canônica se ela existir e ficar dentro de `raizAssets`; se não existir, for vazia ou ficar acima da raiz, retorna a raiz. Com raiz vazia, retorna um caminho vazio. |
| `inline std::vector<Entrada> listarCarpeta(const std::string & raizAssets,const std::string & carpetaActual,const std::string & filtro="")` | Lista a pasta atual limitada à raiz: primeiro as subpastas e depois as imagens de sprite, cada grupo ordenado por nome sem diferenciar maiúsculas, omitindo ocultos e aplicando o filtro. |
| `inline std::vector<std::string> partesMigas(const std::string & raizAssets,const std::string & carpetaActual)` | Retorna os segmentos do caminho para os breadcrumbs de navegação: o nome da raiz (ou `Assets`) seguido de cada pasta até a atual. |
| `inline std::string rutaDesdeMiga(const std::string & raizAssets,const std::vector<std::string> & partes,int indice)` | Retorna o caminho absoluto da pasta correspondente à migalha `indice` (0 = a raiz). |
| `inline void aplicarSeleccionClick(std::vector<std::string> & seleccion,std::string & ancla,const std::vector<std::string> & ordenImagenes,const std::string & ruta,bool conCtrl,bool conShift)` | Aplica um clique sobre uma imagem: com Shift e âncora, seleciona o intervalo entre ambas; com Ctrl, alterna a imagem; e sem modificadores, deixa-a como seleção única; atualiza a âncora, exceto no intervalo. |

## GUI/Estadisticas

Sobreposição de estatísticas de desempenho sobre a vista de cena do editor. Formata os contadores médios do quadro (renderização, sombras e física) e os desenha com ImGui.

### [`GUI/Estadisticas/OverlayEstadisticas.h`](../../FunshiEngineGL/src/GUI/Estadisticas/OverlayEstadisticas.h)

#### Funções livres e internas

| Função | Descrição |
|---|---|
| `std::vector<std::string> lineas(const Rendering::EstadisticasCuadro & promedio)` | Retorna as linhas de texto localizadas do quadro de estatísticas a partir dos contadores médios: tempo de quadro e FPS, desenho (ms, chamadas, triângulos), objetos desenhados e descartados, sombras (e mapas reutilizados, se houver), física (com aviso se chegou ao limite de subpassos) e outras chamadas de desenho. |
| `void dibujar(ImDrawList * lista,float x,float y,float ancho,float alto)` | Desenha na `ImDrawList` um quadro semitransparente com as linhas das estatísticas médias globais no canto superior esquerdo do retângulo informado, recortado a ele; não faz nada se a lista for nula ou o retângulo medir menos de 40 pixels de lado. |

### [`GUI/Estadisticas/OverlayEstadisticas.cpp`](../../FunshiEngineGL/src/GUI/Estadisticas/OverlayEstadisticas.cpp)

#### Funções livres e internas

| Função | Descrição |
|---|---|
| `std::string miles(unsigned long long n)` | Converte o número em texto inserindo um espaço como separador de milhares (por exemplo, 1234567 gera "1 234 567"). |

## GUI/Estado

Painéis e utilitários do editor que informam o estado do motor: o registro do Console com o toolchain externo, o estado dos scripts da cena e os diagnósticos, além da consulta sobre se o ImGui captura o teclado ou o mouse. Inclui lógica pura (sem ImGui) para formatar barras de progresso e agrupar linhas do registro.

### [`GUI/Estado/BarraProgresoTexto.h`](../../FunshiEngineGL/src/GUI/Estado/BarraProgresoTexto.h)

#### Funções livres e internas

| Função | Descrição |
|---|---|
| `inline int porcentaje(std::size_t hecha,std::size_t total)` | Calcula a porcentagem inteira em `[0, 100]` de `hecha` sobre `total`, limitando `hecha` a `total`. Retorna 0 quando `total` é 0. |
| `inline std::string formatear(std::size_t hecha,std::size_t total,std::size_t ancho=10)` | Constrói uma barra de texto de `ancho` caracteres com `#` proporcionais à porcentagem de `hecha` sobre `total` e o restante em espaços. Retorna uma string vazia se `total` for 0. |

### [`GUI/Estado/EstadoInterfazImGui.h`](../../FunshiEngineGL/src/GUI/Estado/EstadoInterfazImGui.h)

#### `class EstadoInterfazImGui`

Implementação de `IEstadoInterfaz` que consulta o contexto do ImGui para saber se a interface captura o teclado ou o mouse. É o único ponto do motor que lê esse estado do ImGui; o restante usa a interface abstrata.

| Função | Descrição |
|---|---|
| `bool capturaTeclado() const override` | Retorna `true` se o ImGui solicitar o teclado (`WantCaptureKeyboard`) ou se houver algum menu ou popup aberto. Retorna `false` se não existir contexto do ImGui. |
| `bool capturaMouse() const override` | Retorna `true` se o ImGui solicitar o mouse (`WantCaptureMouse`); retorna `false` se não existir contexto do ImGui. |
| `std::string motivoCapturaTeclado() const override` | Retorna uma descrição legível de qual widget retém o teclado, delegando para `motivoDeCaptura`; sem contexto do ImGui, retorna "sin captura". |

### [`GUI/Estado/EstadoInterfazImGui.cpp`](../../FunshiEngineGL/src/GUI/Estado/EstadoInterfazImGui.cpp)

#### Funções livres e internas

| Função | Descrição |
|---|---|
| `std::string motivoDeCaptura()` | Retorna um texto que identifica o que retém o teclado no ImGui, em ordem de prioridade: um popup modal (com seu nome), qualquer menu ou popup aberto, um campo de texto em edição ou um widget ativo (com o nome de sua janela); se não houver nenhum, retorna "sin captura". |

### [`GUI/Estado/LineasConsola.h`](../../FunshiEngineGL/src/GUI/Estado/LineasConsola.h)

#### `enum LineasConsola::Nivel`

Nível de severidade de uma linha do registro do Console: `Info`, `Aviso` ou `Error`; seu valor inteiro é usado como índice nos filtros e contadores por nível.

#### `struct LineasConsola::Linea`

Linha do registro do Console: nível, hora local formatada (ou vazia), texto em uma única linha, detalhe ampliado exibido ao selecioná-la e quantidade de repetições agrupadas.

#### Funções livres e internas

| Função | Descrição |
|---|---|
| `inline std::vector<Linea> agrupar(const std::vector<Linea> & lineas)` | Agrupa as linhas com o mesmo nível e texto em uma só, somando suas repetições. Cada grupo conserva a posição, a hora e o detalhe de sua última ocorrência, de modo que o resultado mantém a ordem de chegada. |
| `inline std::string unaLinea(std::string texto)` | Retorna o texto com as quebras de linha, retornos de carro e tabulações substituídos por espaços. |
| `inline std::string horaLocal(const std::string & fechaUtc)` | Converte uma data UTC no formato ISO 8601 (`AAAA-MM-DDTHH:MM:SS...`) para a hora local da máquina no formato `HH:MM:SS`. Retorna uma string vazia se a data não puder ser interpretada ou convertida. |

### [`GUI/Estado/StatusBarInterface.h`](../../FunshiEngineGL/src/GUI/Estado/StatusBarInterface.h)

#### `class StatusBarInterface`

Painel de registro do editor, derivado de `GeneralUserInterface`, desenhado na aba "Registro" do Console. Mostra o toolchain externo (compilador C++, javac, libjvm, cache de artefatos), o estado dos scripts da cena e os diagnósticos, com filtros por nível, busca, cópia para a área de transferência e limpeza com backup recuperável do arquivo de log.

| Função | Descrição |
|---|---|
| `const std::vector<LineasConsola::Linea> & obtenerLineasCacheadas()` | Retorna as linhas agrupadas do registro, reconstruindo-as com `recogerLineas` somente se a revisão de diagnósticos, o estado local ou o idioma mudaram, se há uma cena e passaram 500 ms desde a última atualização, ou se chegou o resultado assíncrono do toolchain (que obtém sob seu mutex). |
| `std::vector<LineasConsola::Linea> recogerLineas()` | Monta a lista de linhas do registro: dados do toolchain (dispara sua sondagem assíncrona em `MotorHilos` na primeira vez, ou a faz em linha se não conseguir enfileirá-la), o estado de cada `Script` da cena, os últimos 500 diagnósticos e a mensagem temporária. Agrupa repetidos, atualiza os contadores por nível e retorna o resultado. |
| `void limpiarRegistro()` | Copia o conteúdo atual do arquivo de log de diagnósticos para o arquivo de backup, esvazia o registro global com `limpiarTodo` e desmarca a linha escolhida. |
| `void recuperarRegistro()` | Lê até 10000 eventos do arquivo de backup, insere-os antes do conteúdo atual do registro de diagnósticos e esvazia o arquivo de backup. |
| `void revisarArchivoLog()` | Se o arquivo do registro de diagnósticos mudou, recalcula o caminho do backup (mesmo nome com extensão `.respaldo.jsonl`) e determina se existe um backup não vazio. |
| `std::string textoRegistroVisible(bool soloElegida)` | Retorna como texto simples as linhas que passam pelos filtros de nível e de busca, com a hora entre colchetes e o detalhe abaixo; com `soloElegida`, inclui apenas a linha selecionada. |
| `explicit StatusBarInterface(bool stateGUI)` | Constrói o painel com o nome de janela `WindowNames::Status`, a visibilidade inicial `stateGUI` e sem flags de janela. |
| `void bindScene(SceneRegistry * scene)` | Associa a cena cujos scripts são listados no registro; se ela mudar, invalida o cache de linhas. |
| `void setEditorEventBus(EditorEventBus * bus)` | Armazena o ponteiro não proprietário para o `EditorEventBus` do editor. |
| `void setEstadoCompilacion(bool enCurso,const std::string & actual,std::size_t hecha,std::size_t total,const std::vector<ScriptRuntime::ResultadoCarga> & resultados,bool overlayProgreso,bool overlayResultado)` | Recebe o estado de carga de scripts: enquanto houver progresso válido, gera uma mensagem temporária com barra e porcentagem, e armazena o script atual, o avanço e os resultados, invalidando o cache se mudaram. Os parâmetros de overlay são ignorados. |
| `void mostrarMensaje(const std::string & mensaje)` | Mostra `mensaje` como linha temporária do registro durante 4 segundos. |
| `void dibujarBarraRegistro()` | Desenha a barra de controles do registro: botões Limpar, Recuperar (somente se houver backup) e Copiar, os filtros por nível com sua quantidade e dica flutuante, e o campo de busca alinhado à direita. |
| `void contentGUI() override` | Desenha as linhas filtradas do registro como linhas com símbolo de nível, hora, texto recortado e selo de repetições; permite escolher uma linha para ver seu detalhe em um campo selecionável, copiar com Ctrl+C ou menu de contexto, e mostra um aviso se não houver mensagens ou resultados. Só desenha as linhas que caem na janela, com `ImGuiListClipper` em dois trechos de altura uniforme; a escolhida, mais alta por causa do detalhe, é desenhada à parte entre eles, e a linha com o menu de contexto aberto é desenhada mesmo fora da janela. |
| `void printGUI() override` | Não desenha janela própria: apenas desconta o tempo da mensagem temporária e a apaga ao expirar, invalidando o cache de linhas. |
| `std::size_t lineasDibujadas() const` | Retorna quantas linhas do registro o último `contentGUI()` desenhou: as que caem na janela, a escolhida e a que tem o menu de contexto aberto. |

#### `struct StatusBarInterface::EstadoToolchainAsync`

Estado compartilhado entre `StatusBarInterface` e a tarefa de `MotorHilos` que sonda as ferramentas externas: um mutex, uma flag `listo` e os dados `ScriptRuntime::EstadoHerramientas` obtidos.

### [`GUI/Estado/StatusBarInterface.cpp`](../../FunshiEngineGL/src/GUI/Estado/StatusBarInterface.cpp)

#### Funções livres e internas

| Função | Descrição |
|---|---|
| `std::string conFormato(const char * formato,const std::string & valor)` | Aplica `snprintf` com a string de formato `formato` e `valor` como único argumento `%s`, em um buffer de 1024 caracteres, e retorna o resultado. |
| `Linea info(std::string texto)` | Cria uma `Linea` de nível `Info` com o texto fornecido convertido em uma única linha. |
| `Nivel nivelDe(NivelDiagnostico nivel)` | Traduz um `NivelDiagnostico` para o nível do Console: `Advertencia` passa a `Aviso`, `Error` e `Critico` passam a `Error`, e o resto a `Info`. |
| `std::string claveLinea(const Linea & l)` | Retorna a chave que identifica uma linha do registro, formada por seu nível numérico e seu texto separados pelo caractere `\x1f`; é usada para lembrar a linha escolhida. |
| `bool esClaveDe(const Linea & l,const std::string & clave)` | Indica se `clave` é a chave da linha (a que `claveLinea` retorna) sem montar a string. |

## GUI/Export

Interface de exportação de jogos do editor. O diálogo modal `ExportDialog` coleta a configuração (plataforma Linux, Windows ou Android, nomes, ícone, assinatura digital e opções do Android), inicia `GameExporter` em um pool de threads próprio e mostra o progresso e o resultado a partir do estado de domínio `EstadoExportacion`.

### [`GUI/Export/ExportDialog.h`](../../FunshiEngineGL/src/GUI/Export/ExportDialog.h)

#### `class ExportDialog`

Diálogo modal de exportação de um jogo. Mantém os campos do formulário (nomes, plataforma, ícone, assinatura, opções e dispositivo Android), inicia a exportação com `GameExporter` em um `MotorHilos` próprio, recebe por filas protegidas por mutex as mensagens, o progresso e o término a partir da thread de exportação e delega o estado do processo a `EstadoExportacion`, limitando-se a desenhá-lo.

| Função | Descrição |
|---|---|
| `explicit ExportDialog(const std::string & proyectoActual="")` | Cria o diálogo para o projeto indicado e preenche o nome do executável, o da exportação e o pacote Android com valores derivados dele. |
| `~ExportDialog()` | Destrói primeiro o exportador, aguardando sua thread de trabalho, antes de liberar o mutex e as filas. |
| `void render()` | Processa as filas da thread de exportação e desenha o modal com a vista correspondente (sem botão de fechar enquanto exporta); ao fechar, marca `debeCerrarse`. |
| `void setProyectoActual(const std::string & proyecto)` | Altera o projeto a exportar e volta a aplicar os nomes padrão derivados dele. |
| `void seleccionarPlataformaAndroid(bool desplegarAlFinalizar=false)` | Seleciona Android como plataforma, ajusta o nome da exportação, define modo de depuração sem App Bundle, consulta em segundo plano os dispositivos adb e, se solicitado, programa a instalação e abertura do app ao terminar quando houver um dispositivo. |
| `const std::string & proyecto() const` | Retorna o nome do projeto a exportar; vazio se não houver nenhum. |
| `const EstadoExportacion & estado() const` | Retorna o estado da exportação (fase, resultado, progresso e mensagem). |
| `void iniciarExportacion()` | Verifica as pré-condições do projeto, monta a configuração de `GameExporter` com os dados do formulário (incluindo as opções do Android), valida ícone e assinatura e dispara a exportação em um pool de uma thread com callbacks que enfileiram mensagens. Se algo falhar, deixa o erro no estado sem exportar. |
| `Vista vista() const` | Retorna a vista correspondente à fase atual do estado de exportação. |
| `bool debeCerrarse() const` | Retorna `true` quando o diálogo foi fechado; seu dono deve consultá-lo depois de `render` e só então destruí-lo. |
| `void aplicarValoresPorDefectoProyecto()` | Se houver projeto, preenche o nome do executável com o do projeto, o da exportação com o sufixo `Export` e o pacote Android como `com.funshi.<nombre>`. |
| `void refrescarDispositivosAndroid()` | Enfileira no pool compartilhado uma consulta dos dispositivos adb no estado `device`, a menos que já haja uma em andamento; o resultado é coletado em `procesarColas`. |
| `void encolarLog(const std::string & msg)` | Enfileira uma mensagem de registro sob o mutex; é chamada a partir da thread de exportação. |
| `void encolarProgreso(float p,const std::string & etapa)` | Enfileira um avanço de progresso com sua etapa sob o mutex; é chamada a partir da thread de exportação. |
| `void encolarFinalizado(bool exito,const std::string & msg)` | Enfileira o aviso de término com seu resultado e mensagem sob o mutex; é chamada a partir da thread de exportação. |
| `void procesarColas()` | Na thread da interface, incorpora a lista de dispositivos adb se ela chegou e transfere para o `EstadoExportacion` as mensagens, avanços e avisos de fim enfileirados. |
| `void renderFormulario()` | Desenha o formulário: projeto, nomes, plataforma e ícone, assinatura digital conforme a plataforma (Authenticode, keystore do Android ou GPG), opções do Android com seleção de dispositivo e estado das dependências, o erro de pré-condições e os botões Exportar, Exportar e executar e Cancelar. |
| `void renderProgreso()` | Desenha a vista de progresso: nome da exportação, indicador giratório com a etapa, barra de progresso, registro e botão Fechar desabilitado enquanto exporta. |
| `void renderResultado()` | Desenha o resultado com sua mensagem copiável; se foi uma exportação Android bem-sucedida com APK, oferece instalá-lo e executá-lo no dispositivo e mostra o resultado da implantação. Permite exportar novamente ou fechar. |
| `void renderSpinner(float radius=16.0f,float thickness=3.0f)` | Desenha um arco animado de três quartos de círculo como indicador de atividade e reserva seu espaço no layout. |

#### `enum ExportDialog::Vista`

Visualização que o diálogo mostra conforme a fase da exportação: `Formulario` (configuração), `Progreso` (exportação em andamento) ou `Resultado` (concluída com sucesso ou erro).

#### `struct ExportDialog::LogMsg`

Mensagem de registro enfileirada a partir da thread de exportação.

#### `struct ExportDialog::ProgresoMsg`

Avanço enfileirado a partir da thread de exportação: fração de progresso e nome da etapa.

#### `struct ExportDialog::FinalizadoMsg`

Aviso de término enfileirado a partir da thread de exportação: se terminou com sucesso e a mensagem final.

#### `struct ExportDialog::EstadoAdbAsync`

Estado compartilhado da consulta assíncrona de dispositivos adb: mutex, se há uma consulta em andamento, se há resultado pronto e os dispositivos encontrados.

### [`GUI/Export/ExportDialog.cpp`](../../FunshiEngineGL/src/GUI/Export/ExportDialog.cpp)

#### Funções livres e internas

| Função | Descrição |
|---|---|
| `std::string slugPaqueteAndroid(const std::string & nombre)` | Retorna o nome em minúsculas apenas com caracteres alfanuméricos, para formar um nome de pacote Android; antepõe `juego` se ficar vazio ou começar com um dígito. |

### [`GUI/Export/ExportDialogVistas.cpp`](../../FunshiEngineGL/src/GUI/Export/ExportDialogVistas.cpp)

#### Funções livres e internas

| Função | Descrição |
|---|---|
| `void campoRutaSistema(const char * label,const char * id,char * buffer,std::size_t tamano,const char * pista,bool conQuitar)` | Desenha um campo de caminho rotulado com botão Procurar, que abre o seletor de arquivos do sistema e copia o caminho escolhido para o buffer, e opcionalmente um botão Remover que o esvazia. |

## GUI/FileManagerGUI

Painéis do explorador de arquivos do projeto. `TreeFilesInterface` mostra a árvore de pastas e `ContentFolderInterface` as entradas da pasta selecionada em cartões; compartilham a seleção de `FileManager` e utilitários para criar, renomear, mover, copiar e importar elementos e publicar suas realocações no bus de eventos do editor.

### [`GUI/FileManagerGUI/CarpetaPadre.h`](../../FunshiEngineGL/src/GUI/FileManagerGUI/CarpetaPadre.h)

#### Funções livres e internas

| Função | Descrição |
|---|---|
| `inline std::string rutaCarpetaPadre(const std::string & pathRoot,const std::string & pathName,const std::string & nombreRaiz)` | Retorna o caminho da pasta pai da pasta visível (`pathRoot`), ou uma string vazia se a pasta visível for a raiz do projeto ou se faltar algum dado; é usado pelo botão para subir de nível do painel de conteúdo. |

### [`GUI/FileManagerGUI/ContentFolderInterface.h`](../../FunshiEngineGL/src/GUI/FileManagerGUI/ContentFolderInterface.h)

#### `class ContentFolderInterface`

Painel de conteúdo do explorador de arquivos, derivado de `GeneralUserInterface`. Mostra em cartões as entradas da pasta selecionada (com cache pela data de modificação do diretório), com barra de navegação estrutural, busca e tamanho, e permite criar pastas, arquivos e scripts, renomear, excluir, arrastar para mover ou copiar, importar do sistema e abrir arquivos no editor correspondente.

| Função | Descrição |
|---|---|
| `std::string crearNuevoElemento()` | Cria o elemento solicitado na pasta visível: uma pasta com `CrearCarpeta`, ou um arquivo com o nome indicado; se for um script, acrescenta a extensão da linguagem (`.cpp`, `.java`, `.rs`, `.kt`) e o preenche com o modelo de componente de `FileManager`. Retorna uma string vazia se o criou ou o motivo do erro. |
| `void dibujarBarra(FileSelection * sel)` | Desenha a barra do painel: botão para subir à pasta pai (desativado na raiz), trilha de navegação do caminho relativo ao projeto que navega ao ser clicada, campo de busca e controle deslizante do tamanho dos cartões. |
| `void irACarpeta(FileSelection * sel,const std::string & ruta)` | Navega para a pasta de `ruta`: define-a como caminho visível, anula a pasta atual para que a árvore volte a resolvê-la, incrementa o contador de alterações e invalida o cache. |
| `void recorrer(const std::string & path)` | Desenha os cartões da pasta `path`, listando novamente o diretório somente se o caminho ou sua data de modificação mudaram. Cada cartão permite selecionar, abrir com clique duplo (pastas, animações, sprites, texto no editor do motor, aplicativo configurado ou do sistema), menu de contexto de abrir, renomear e excluir, e arrastar e soltar para mover ou copiar com Ctrl. |
| `void importarRutas(const std::vector<std::string> & rutas,const std::string & destino)` | Copia os caminhos recebidos para a pasta `destino` com `ImportarArchivos::pegar`, invalida o cache, incrementa o contador se pastas foram copiadas e mostra na barra de status a quantidade importada ou o primeiro erro. |
| `void atenderPegadoDelSistema(const std::string & destino)` | Se a janela tiver foco, não houver um campo de texto ativo e Ctrl+V for pressionado, importa para `destino` os arquivos da área de transferência do sistema; mostra um aviso na barra de status se não houver serviço de área de transferência, se ela não estiver disponível ou se não contiver arquivos. |
| `void invalidarCache()` | Invalida o cache de entradas para forçar uma nova listagem do diretório no próximo quadro. |
| `ContentFolderInterface(bool stateGUI,FileManager * fileManager)` | Construtor: registra a janela com o nome `WindowNames::ShowFolder`, sua visibilidade inicial e o `FileManager` que fornece a árvore e a seleção. |
| `void setIconosGUI(IconosGUI * iconosG)` | Atribui o provedor de ícones usado em cartões e menus. |
| `void setEditorEventBus(EditorEventBus * bus)` | Atribui o bus de eventos do editor onde são publicadas aberturas de arquivos e realocações. |
| `void setStatusBar(StatusBarInterface * barra)` | Atribui a barra de status onde são mostradas as mensagens de importação e de área de transferência. |
| `void setConsultaArchivoAbierto(std::function<int (const std::string &)> consulta)` | Atribui a função que, dado um caminho, indica se o arquivo se encontra aberto em outro painel, para marcar seu cartão. |
| `void initGUI() override` | Abre a janela e desenha seus menus e modais: menu de contexto para criar script, pasta ou arquivo e copiar pastas ou arquivos existentes, modal de nome do novo elemento, modal de renomear, modal de aplicativo externo por extensão, seletor do tipo de script e modais de confirmação para excluir arquivos e pastas. |
| `void contentGUI() override` | Executa as exclusões confirmadas (navegando para a pasta pai se a visível for apagada), importa os arquivos soltos a partir do sistema, atende Ctrl+V, desenha a barra e a grade, e habilita uma zona para soltar elementos sobre o espaço vazio. O clique esquerdo no vazio limpa a seleção e o direito abre o menu de criação. |
| `void endGUI() override` | Fecha a janela do ImGui e restaura o estilo. |
| `void printGUI() override` | Atualiza a árvore de `FileManager` se o contador mudou ou se houve alterações externas, e desenha a janela a cada quadro para que ela preserve sua posição no dock; o conteúdo é desenhado se ela ficar visível ou se houver pasta selecionada. |

### [`GUI/FileManagerGUI/ContentFolderInterface.cpp`](../../FunshiEngineGL/src/GUI/FileManagerGUI/ContentFolderInterface.cpp)

#### Funções livres e internas

| Função | Descrição |
|---|---|
| `std::string tipoLegible(const FileManager::EntradaDirectorio & entrada)` | Retorna o tipo legível de uma entrada do explorador para mostrá-lo em seu cartão: pasta, material, prefab, modelo 3D, imagem, áudio, tileset, partículas, animação, interface HTML, script C++/Java/Rust/Kotlin ou projeto, ou a extensão em maiúsculas se o tipo não for reconhecido. |

### [`GUI/FileManagerGUI/CrearCarpeta.h`](../../FunshiEngineGL/src/GUI/FileManagerGUI/CrearCarpeta.h)

#### `struct CrearCarpeta::Resultado`

Resultado da criação de uma pasta: se foi criada e, caso contrário, o motivo a mostrar ao usuário.

#### Funções livres e internas

| Função | Descrição |
|---|---|
| `inline bool nombreValido(const std::string & nombre)` | Retorna `true` se o nome não for vazio, não for `.` nem `..` e não contiver `/` nem `\`. |
| `inline Resultado crear(FileManager * fileManager,const std::string & rutaPadre,const std::string & nombre)` | Cria a pasta `nombre` dentro de `rutaPadre` com `FileManager::crearCarpeta` e incrementa o contador de alterações da seleção. Retorna um `Resultado` com o motivo se não houver projeto, o nome estiver vazio, contiver separadores, já existir um elemento com esse nome ou o sistema de arquivos rejeitar a criação. |

### [`GUI/FileManagerGUI/ImportarArchivos.h`](../../FunshiEngineGL/src/GUI/FileManagerGUI/ImportarArchivos.h)

#### `struct ImportarArchivos::Resultado`

Resultado da importação de arquivos ou pastas: quantidade de elementos copiados, quantos eram pastas, caminho final de cada cópia e motivo de cada origem que não pôde ser copiada.

#### Funções livres e internas

| Função | Descrição |
|---|---|
| `inline Resultado pegar(FileManager * fileManager,const std::string & destino,const std::vector<std::string> & rutas)` | Copia cada caminho de origem para `destino` com um nome livre gerado por `FileManager::nombreUnico`, como pasta ou arquivo conforme o caso. Retorna o `Resultado` com as cópias realizadas e os erros. |

### [`GUI/FileManagerGUI/MigasRuta.h`](../../FunshiEngineGL/src/GUI/FileManagerGUI/MigasRuta.h)

#### `struct MigasRuta::Parte`

Segmento da barra de navegação estrutural: nome visível e caminho absoluto acumulado até esse segmento.

#### Funções livres e internas

| Função | Descrição |
|---|---|
| `inline std::string sinSeparadorFinal(std::string ruta)` | Retorna o caminho sem separadores finais, preservando pelo menos um caractere. |
| `inline std::vector<Parte> partes(const std::string & raiz,const std::string & nombreRaiz,const std::string & actual)` | Divide o caminho `actual` em segmentos de breadcrumbs a partir da raiz do projeto, com `nombreRaiz` como primeiro segmento; se o caminho não ficar dentro da raiz, retorna um único segmento com seu último componente. |

### [`GUI/FileManagerGUI/RenombrarElemento.h`](../../FunshiEngineGL/src/GUI/FileManagerGUI/RenombrarElemento.h)

#### `struct RenombrarElemento::Resultado`

Resultado do modal de renomear: se foi confirmado, o caminho do elemento, o novo nome e se é uma pasta.

#### `class RenombrarElemento::Modal`

Modal de renomear compartilhado pela árvore e pelo painel de conteúdo: guarda o caminho do elemento, se é pasta e o texto editado, e retorna o nome confirmado apenas no quadro da confirmação.

| Função | Descrição |
|---|---|
| `void solicitar(const std::string & rutaCompleta,bool esCarpeta,const std::string & nombreActual)` | Registra o elemento a renomear e pré-carrega o nome atual; o modal é aberto na próxima chamada a `dibujar`. |
| `bool activo() const` | Retorna `true` se houver um elemento registrado aguardando ser renomeado. |
| `Resultado dibujar()` | Desenha o modal de renomear se houver um elemento registrado: campo com o nome selecionado e botões Renomear (ou Enter) e Cancelar (ou Escape). Retorna um `Resultado` confirmado apenas no quadro em que se confirma; se o modal foi fechado por outra via, descarta a solicitação. |

#### Funções livres e internas

| Função | Descrição |
|---|---|
| `inline std::string rutaConNombreNuevo(const std::string & ruta,const std::string & nombreNuevo)` | Retorna o caminho com seu último componente substituído por `nombreNuevo`. |
| `inline void publicarReubicacion(EditorEventBus * bus,const std::string & rutaAnterior,const std::string & rutaNueva)` | Publica no barramento um evento `ArchivosReubicados` com o caminho anterior e o novo; não faz nada se o barramento for nulo. |
| `inline bool ejecutar(FileManager * fileManager,EditorEventBus * bus,const std::string & ruta,const std::string & nombreNuevo)` | Renomeia o elemento de `ruta` para `nombreNuevo` com `FileManager::renombrar` e publica a realocação no barramento. Retorna `false` se o nome estiver vazio, não mudar o caminho ou a renomeação falhar. |

### [`GUI/FileManagerGUI/RevisionFiltroArbol.h`](../../FunshiEngineGL/src/GUI/FileManagerGUI/RevisionFiltroArbol.h)

#### `class RevisionFiltroArbol`

Decide quando o painel da árvore de arquivos volta a percorrer as pastas para a quantidade de elementos, as subpastas e o filtro da busca: quando a árvore foi reescaneada, quando é outra árvore, quando o texto mudou ou quando o painel não foi desenhado no quadro anterior.

| Função | Descrição |
|---|---|
| `void invalidar() noexcept` | Marca que a árvore mudou: a próxima consulta pede para recalcular. |
| `bool necesitaRecalcular(const void * arbol,const char * filtro,int cuadro)` | Retorna `true` se é preciso recalcular no quadro `cuadro` com essa árvore e esse filtro (um filtro nulo conta como vazio) e registra o que foi usado para a próxima consulta. |

### [`GUI/FileManagerGUI/SoltarEnCarpeta.h`](../../FunshiEngineGL/src/GUI/FileManagerGUI/SoltarEnCarpeta.h)

#### Funções livres e internas

| Função | Descrição |
|---|---|
| `inline bool ctrlOCmd()` | Retorna `true` se Ctrl ou a tecla Super (Cmd) estiverem pressionadas. |
| `inline bool soltarEnCarpeta(FileManager * fileManager,EditorEventBus * eventoArchivos,const std::string & origen,const std::string & destFolder,bool copiar,std::string * origenCarpetaOut=nullptr)` | Move ou copia (conforme `copiar`) o elemento `origen` para dentro de `destFolder`. Em uma movimentação, publica `ArchivosReubicados`; se for bem-sucedido, incrementa o contador de alterações e retorna em `origenCarpetaOut` a pasta de origem. Retorna `false` se faltarem dados, se o destino for a mesma pasta ou se a operação falhar. |

### [`GUI/FileManagerGUI/TreeFilesInterface.h`](../../FunshiEngineGL/src/GUI/FileManagerGUI/TreeFilesInterface.h)

#### `class TreeFilesInterface`

Painel de árvore do explorador de arquivos, derivado de `GeneralUserInterface`. Mostra as pastas do projeto como uma árvore com filtro de busca e quantidade de elementos, guarda o estado de expansão por caminho e permite criar, renomear, excluir e arrastar pastas; sincroniza a pasta selecionada com o painel de conteúdo por meio de `FileSelection`.

| Função | Descrição |
|---|---|
| `TreeFilesInterface(bool stateGUI,FileManager * fileManager)` | Construtor: registra a janela com o nome `WindowNames::BrowseFile`, obtém a árvore de `FileManager` e deixa a pasta raiz expandida. |
| `TreeFilesInterface(const TreeFilesInterface &) = delete` | Construtor de cópia excluído: `TreeFilesInterface` não pode ser copiado. |
| `TreeFilesInterface & operator =(const TreeFilesInterface &) = delete` | Operador de atribuição por cópia excluído: `TreeFilesInterface` não pode ser atribuído. |
| `void setIconosGUI(IconosGUI * iconosG)` | Atribui o provedor de ícones usado em linhas e menus. |
| `void setEditorEventBus(EditorEventBus * bus)` | Atribui o bus de eventos do editor onde são publicadas as realocações de arquivos. |
| `void initGUI() override` | Abre a janela e desenha seus modais: confirmação para excluir uma pasta (resolvida contra a árvore vigente), criação de nova pasta e renomeação, que atualiza o caminho visível e os caminhos expandidos e solicita uma nova varredura. |
| `void contentGUI() override` | Atualiza a árvore se o contador mudou ou houve alterações externas, aplica a navegação solicitada, desenha a barra com botão de criar e busca, a caixa da pasta raiz com sua árvore de linhas e executa ao final a exclusão adiada, soltando antes a seleção se ela estava dentro do ramo apagado. |
| `void endGUI() override` | Fecha a janela do ImGui e restaura o estilo. |
| `void printGUI() override` | Desenha a janela a cada quadro para que ela preserve sua posição no dock, e seu conteúdo somente se ela ficar visível. |
| `void refrescarArbol()` | Reescaneia a árvore do `FileManager`, adota a árvore nova, descarta a exclusão enfileirada, registra o contador de mudanças já processado e marca o filtro para ser recalculado. |
| `void aplicarNavegacionPendiente()` | Aplica a navegação solicitada na seleção: resolve o caminho contra a árvore atual, define-o como pasta atual e visível e expande todos os seus pais. |
| `TreeIG::RowResult drawFolderRow(File * element,bool wasOpen)` | Desenha a linha de uma pasta: fundo de seleção, seta se tiver subpastas (aberta à força ao filtrar), ícone, nome e quantidade de elementos. O clique a seleciona, ela pode ser arrastada como origem e recebe elementos soltos. Retorna se o nó ficou aberto e se foi alternado. |
| `void prepararFiltro()` | Se a árvore ou o texto da busca mudaram, ou se o painel não foi desenhado no quadro anterior, percorre a árvore e calcula, para cada pasta, a quantidade de filhos e se tem subpastas; com filtro ativo marca como visíveis as pastas que coincidem e seus pais, e indica quando não há coincidências. Se nada mudou, mantém o que foi calculado. |
| `void menuCarpeta(Carpeta * carpeta)` | Desenha o menu de contexto de uma pasta com opções para renomear e excluir (exceto na raiz) e criar uma subpasta. |
| `void destinoSoltar(Carpeta * carpeta)` | Converte o último elemento em destino de arraste: mostra um aviso ao passar com um caminho arrastado e, ao soltar, move o elemento para a pasta com `soltarEnCarpeta`. |
| `void dibujarMenuCrear()` | Desenha o menu do botão de criar para a pasta selecionada (ou a raiz): nova pasta ou novo script; o script é solicitado ao painel de conteúdo, que é trazido para a frente. |
| `std::string etiquetaCarpeta(Carpeta * carpeta) const` | Retorna o nome a mostrar de uma pasta: o nome visível da raiz do projeto, se for a raiz, ou seu nome de pasta caso contrário. |

### [`GUI/FileManagerGUI/TreeFilesInterface.cpp`](../../FunshiEngineGL/src/GUI/FileManagerGUI/TreeFilesInterface.cpp)

#### Funções livres e internas

| Função | Descrição |
|---|---|
| `std::string rutaDe(Carpeta * c)` | Retorna o caminho completo de uma pasta da árvore (`pathRoot` + separador + `pathName`). |
| `std::string rutaDeElemento(File * elemento)` | Retorna o caminho completo de um elemento da árvore de arquivos. |
| `void limpiarYLiberarSubarbol(ArbolEnlazado<File * > * arbol,Position<File * > * p,std::set<std::string> & openPaths)` | Percorre a subárvore a partir de `p`, remove seus caminhos de `openPaths`, elimina os nós da árvore em pós-ordem e libera cada `File`. |
| `void trasladarPrefijoEnPaths(std::set<std::string> & paths,const std::string & prefixViejo,const std::string & prefixNuevo)` | Substitui no conjunto de caminhos o prefixo `prefixViejo` por `prefixNuevo` em cada caminho que se encontra sob ele. |
| `bool estaEnSubarbol(ArbolEnlazado<File * > * arbol,Carpeta * carpeta,Carpeta * objetivo)` | Retorna `true` se `carpeta` for `objetivo` ou um de seus descendentes na árvore, subindo pelos pais. |

## GUI/MenusGUI

Implementa o menu inicial do editor com um esquema modelo-vista-apresentador: `MenuModel` armazena o estado e a configuração sem depender do ImGui, `MenuView` desenha as telas Principal, Opções e Configurar projeto, e `StartMenuPresenter` informa ao resto do motor se o menu se encontra aberto ou deve ser fechado. `MenuGUI` é a fachada que monta as três peças, atualiza a lista de projetos a partir do disco e publica no `EditorEventBus` cada alteração de configuração.

### [`GUI/MenusGUI/MenuGUI.h`](../../FunshiEngineGL/src/GUI/MenusGUI/MenuGUI.h)

#### `class MenuGUI`

Fachada do menu inicial: possui o `MenuModel`, o `StartMenuPresenter` e a `MenuView`, e expõe a interface usada pelo loop principal (consultar ou solicitar o fechamento, renderizar, ler e escrever a configuração e solicitações sobre projetos). Traduz cada alteração do modelo em um evento do `EditorEventBus` e mantém um cache da lista de projetos e de suas dimensões baseado em datas de modificação.

| Função | Descrição |
|---|---|
| `MenuGUI(GLFWwindow * window)` | Constrói o modelo, o apresentador e a visualização (que recebe a janela GLFW para o botão Sair) e inscreve a fachada nas alterações do modelo para publicá-las com `publicarCambio`. |
| `bool ConsultarMenu() const` | Retorna `true` se o menu for visível, conforme `StartMenuPresenter::MenuEstaActivo`. |
| `void SetMenuActivo(bool abierto)` | Abre o menu na visualização Principal se `abierto` for `true`; se for `false` e o menu for visível, fecha-o passando o modelo para a visualização `Ninguna`. |
| `void Renderizar()` | Desenha a tela ativa do menu delegando a `MenuView::printGUI`, que não desenha nada se o menu não for visível. |
| `bool ConsultarCierre()` | Retorna `true` uma única vez para cada solicitação de fechamento pendente (consumida por `StartMenuPresenter::DebeCerrar`, que além disso oculta o menu). |
| `void PedirCierre()` | Registra no apresentador uma solicitação de fechamento do menu, consumida com `ConsultarCierre`. |
| `float getSensibilidadCamara() const` | Retorna a sensibilidade do giro da câmera com o mouse armazenada no modelo. |
| `void setSensibilidadCamara(float sensibilidad)` | Atribui a sensibilidade do giro da câmera no modelo; se o valor for positivo, publica-se `SensibilidadCambio` no bus. |
| `float getSensibilidadMovimientoCamara() const` | Retorna o multiplicador de velocidade de movimento (WASD) da câmera do editor. |
| `void setSensibilidadMovimientoCamara(float sensibilidad)` | Atribui o multiplicador de movimento da câmera no modelo; se for positivo, publica-se `SensibilidadMovimientoCambio`. |
| `float getVolumenMaestro() const` | Retorna o volume mestre dos efeitos sonoros (0 a 1). |
| `void setVolumenMaestro(float volumen)` | Atribui o volume mestre no modelo; se estiver em [0, 1], publica-se `VolumenCambio`. |
| `float getEscalaInterfaz() const` | Retorna a escala da interface (0 significa automática de acordo com o monitor). |
| `void setEscalaInterfaz(float escala)` | Atribui a escala da interface no modelo; se for 0 ou estiver entre 0.5 e 4, publica-se `EscalaInterfazCambio`. |
| `const Apariencia & getApariencia() const` | Retorna o perfil de aparência do editor salvo no modelo. |
| `void setApariencia(const Apariencia & valor)` | Atribui o perfil de aparência no modelo; se for diferente do atual, publica-se `AparienciaCambio`. |
| `const MapaAtajosEditor & getAtajosEditor() const` | Retorna o mapa de atalhos do perfil global 3D. |
| `void setAtajosEditor(const MapaAtajosEditor & valor)` | Substitui o mapa de atalhos do perfil global 3D; se mudar, publica-se `AtajosEditorCambio`. |
| `const GestorPerfilesAtajosEditor & getPerfilesAtajos() const` | Retorna o gerenciador completo de perfis de atalhos do editor. |
| `void setPerfilesAtajos(const GestorPerfilesAtajosEditor & valor)` | Substitui o gerenciador de perfis de atalhos; se mudar, publica-se `AtajosEditorCambio`. |
| `void reiniciarConfiguracion()` | Restaura no modelo idioma, sensibilidades, volume, escala, aparência e atalhos para seus valores padrão, o que publica `ReiniciarConfiguracion`. |
| `const std::string & getNombreProyecto() const` | Retorna o nome do projeto selecionado no menu. |
| `void setNombreProyecto(const std::string & nombre)` | Atribui o nome do projeto selecionado no modelo. |
| `const std::string & getProyectoARenombrar() const` | Retorna o nome original do projeto com renomeação em espera, ou uma string vazia se não houver. |
| `void setProyectoARenombrar(const std::string & nombre)` | Registra no modelo o nome original do projeto a renomear. |
| `void limpiarProyectoARenombrar()` | Descarta a solicitação de renomeação em espera. |
| `const std::string & getProyectoAEliminar() const` | Retorna o nome do projeto com exclusão em espera, ou uma string vazia se não houver. |
| `void setProyectoAEliminar(const std::string & nombre)` | Registra no modelo o projeto cuja exclusão foi confirmada. |
| `void limpiarProyectoAEliminar()` | Descarta a solicitação de exclusão em espera. |
| `const std::string & getProyectoADesvincular() const` | Retorna o nome do projeto que espera ser retirado do registro, ou uma string vazia se não houver. |
| `void setProyectoADesvincular(const std::string & nombre)` | Registra no modelo o projeto a remover do registro sem apagar seus arquivos. |
| `void limpiarProyectoADesvincular()` | Descarta a solicitação de desvinculação em espera. |
| `const MenuModel::PedidoImportar & getImportacion() const` | Retorna a solicitação de importação de projeto em espera (pasta vazia se não houver). |
| `void limpiarImportacion()` | Descarta a solicitação de importação em espera. |
| `void setResultadoImportacion(const MenuModel::ResultadoImportar & resultado)` | Armazena no modelo o resultado da última importação para que a vista o mostre. |
| `MenuModel::SeccionConfig getSeccionConfig() const` | Retorna a seção ativa da visão Configurar projeto. |
| `void setSeccionConfig(MenuModel::SeccionConfig seccion)` | Altera a seção ativa da vista Configurar projeto. |
| `MenuModel::AccionProyecto getAccionProyecto() const` | Retorna a intenção da última ação de projeto do usuário (`Ninguna`, `Abrir` ou `Crear`). |
| `void setAccionProyecto(MenuModel::AccionProyecto accion)` | Registra a intenção da última ação de projeto. |
| `void limpiarAccionProyecto()` | Retorna a intenção de ação de projeto para `Ninguna`. |
| `DimensionProyecto getDimensionProyecto() const` | Retorna a dimensão (2D ou 3D) escolhida para o novo projeto. |
| `void setDimensionProyecto(DimensionProyecto dimension)` | Atribui a dimensão escolhida para o projeto novo. |
| `const std::string & getUbicacionCrearProyecto() const` | Retorna a pasta pai escolhida para criar o projeto (vazia significa a pasta de projetos padrão). |
| `void setUbicacionCrearProyecto(const std::string & ubicacion)` | Atribui a pasta pai onde o projeto novo será criado. |
| `void limpiarUbicacionCrearProyecto()` | Esvazia a pasta pai escolhida para criar o projeto. |
| `const std::string & getUltimoProyectoCreado() const` | Retorna o nome do projeto criado na sessão, que tem prioridade na lista de recentes. |
| `void setUltimoProyectoCreado(const std::string & nombre)` | Registra o nome do projeto criado na sessão. |
| `void actualizarProyectos()` | Descobre os projetos com `ProjectManager::descubrirProyectos`, obtém a dimensão de cada um (reutilizando o cache se a configuração não mudou) e calcula até 4 recentes. Guarda no modelo nomes, caminhos, dimensões e recentes, e memoriza as datas de modificação da pasta de projetos e do registro. |
| `void refrescarProyectosSiCorresponde()` | Chama `actualizarProyectos` se a lista não foi carregada, se foi invalidada ou se o último projeto criado mudou; caso contrário, a cada 2 segundos compara existência e data de modificação da pasta de projetos e de `proyectos.json`, e atualiza somente se alguma mudou. |
| `void invalidarCacheProyectos()` | Marca a lista de projetos como desatualizada para que o próximo `refrescarProyectosSiCorresponde` volte a lê-la. |
| `const std::string & getIdioma() const` | Retorna o código do idioma ativo (por exemplo `es`). |
| `void setIdioma(const std::string & valor)` | Atribui o idioma no modelo (normalizado para seu código), o que publica `IdiomaCambio`. |
| `void setEditorEventBus(EditorEventBus * bus)` | Atribui o bus de eventos do editor (não proprietário) onde são publicadas as alterações de configuração. |
| `void setIconosGUI(IconosGUI * iconos)` | Repassa à vista o provedor de ícones do editor; sem ele, as telas são desenhadas sem imagens. |
| `void publicarCambio(MenuModel::Campo campo)` | Converte um campo modificado do modelo no `EditorEvent` correspondente (idioma, sensibilidades, volume, escala, aparência, atalhos ou reinício) com seu valor atual e o publica no barramento. Não faz nada sem barramento nem para o campo `Nombre`. |

#### `struct MenuGUI::CacheDimensionProyecto`

Entrada do cache de dimensões de projeto: caminho do arquivo de configuração, se existia, sua data de modificação e a dimensão lida.

### [`GUI/MenusGUI/MenuModel.h`](../../FunshiEngineGL/src/GUI/MenusGUI/MenuModel.h)

#### `class MenuModel`

Estado do menu inicial sem dependências de ImGui nem de GLFW: visualização e seção ativas, dados do projeto a criar ou abrir, listas de projetos com seu caminho e dimensão, solicitações de renomeação, exclusão, desvinculação e importação, e a configuração global (idioma, sensibilidades, volume, escala, aparência e atalhos). Notifica cada alteração de configuração a um único observador por meio de `setOnCampoCambio`.

| Função | Descrição |
|---|---|
| `void mostrarMenu()` | Coloca a visão em `Principal`, abrindo o menu. |
| `void iniciarEstudio()` | Coloca a visão em `Ninguna`, fechando o menu para passar ao editor. |
| `void abrirOpciones()` | Define a visualização como `Opciones`. |
| `void abrirConfigProyecto()` | Define a visualização como `ConfigProyecto`. |
| `void volver()` | A partir de `Opciones` ou `ConfigProyecto`, volta para `Principal`; ao sair de `ConfigProyecto`, restaura a seção para `CrearProyecto`. Nas demais vistas não faz nada. |
| `bool estaVisible() const` | Retorna `true` se a vista ativa não for `Ninguna`. |
| `Vista getVista() const` | Retorna a visão ativa do menu. |
| `SeccionConfig getSeccionConfig() const` | Retorna a seção ativa de Configurar projeto. |
| `void setSeccionConfig(SeccionConfig seccion)` | Atribui a seção ativa de Configurar projeto. |
| `AccionProyecto getAccionProyecto() const` | Retorna a intenção de ação de projeto registrada. |
| `void setAccionProyecto(AccionProyecto accion)` | Registra a intenção de ação de projeto. |
| `void limpiarAccionProyecto()` | Retorna a intenção de ação de projeto para `Ninguna`. |
| `DimensionProyecto getDimensionProyecto() const` | Retorna a dimensão escolhida para o novo projeto (3D por padrão). |
| `void setDimensionProyecto(DimensionProyecto dimension)` | Atribui a dimensão do projeto novo. |
| `const std::string & getUbicacionCrearProyecto() const` | Retorna a pasta pai escolhida para criar o projeto. |
| `void setUbicacionCrearProyecto(const std::string & ubicacion)` | Atribui a pasta pai onde criar o projeto. |
| `void limpiarUbicacionCrearProyecto()` | Esvazia a pasta pai escolhida para criar o projeto. |
| `const std::string & getNombreProyecto() const` | Retorna o nome do projeto selecionado ("Nuevo Proyecto" por padrão). |
| `void setNombreProyecto(const std::string & nombre)` | Atribui o nome do projeto selecionado e notifica o observador com `Campo::Nombre`. |
| `const std::vector<std::string> & getProyectosDisponibles() const` | Retorna a lista de nomes de projetos disponíveis. |
| `void setProyectosDisponibles(const std::vector<std::string> & proyectos)` | Substitui a lista de projetos disponíveis. |
| `const std::vector<std::string> & getProyectosRecientes() const` | Retorna a lista de projetos abertos recentemente. |
| `void setProyectosRecientes(const std::vector<std::string> & proyectos)` | Substitui a lista de projetos recentes. |
| `const std::string & getUltimoProyectoCreado() const` | Retorna o nome do último projeto criado na sessão. |
| `void setUltimoProyectoCreado(const std::string & nombre)` | Registra o nome do último projeto criado na sessão. |
| `bool existeProyecto(const std::string & nombre) const` | Retorna `true` se o nome constar na lista de projetos disponíveis; no Windows compara sem diferenciar maiúsculas e em outros sistemas de forma exata. Um nome vazio retorna `false`. |
| `const std::string & getProyectoARenombrar() const` | Retorna o nome original do projeto com renomeação em espera. |
| `void setProyectoARenombrar(const std::string & nombre)` | Registra o nome original do projeto a renomear. |
| `void limpiarProyectoARenombrar()` | Esvazia a solicitação de renomeação. |
| `const std::string & getProyectoAEliminar() const` | Retorna o nome do projeto com exclusão em espera. |
| `void setProyectoAEliminar(const std::string & nombre)` | Registra o projeto a excluir. |
| `void limpiarProyectoAEliminar()` | Esvazia a solicitação de exclusão. |
| `const std::string & getProyectoADesvincular() const` | Retorna o nome do projeto que espera ser retirado do registro. |
| `void setProyectoADesvincular(const std::string & nombre)` | Registra o projeto a remover do registro sem apagar seus arquivos. |
| `void limpiarProyectoADesvincular()` | Esvazia a solicitação de desvinculação. |
| `const PedidoImportar & getImportacion() const` | Retorna a solicitação de importação em espera. |
| `void pedirImportacion(const std::string & carpeta,const std::string & nombre,bool copiar=false,const std::string & destinoPadre=std::string ())` | Registra uma solicitação de importação com pasta, nome, modo cópia ou vínculo e destino, e apaga o resultado da importação anterior. |
| `void limpiarImportacion()` | Esvazia a solicitação de importação. |
| `const ResultadoImportar & getResultadoImportacion() const` | Retorna o resultado da última importação. |
| `void setResultadoImportacion(const ResultadoImportar & resultado)` | Armazena o resultado da última importação. |
| `const std::string & getIdioma() const` | Retorna o código do idioma ativo. |
| `void setIdioma(const std::string & valor)` | Atribui o idioma normalizando-o com `Localizacion::normalizarIdioma` (aceita códigos ou nomes completos) e notifica `Campo::Idioma`. |
| `const std::vector<std::string> & getIdiomas() const` | Retorna os códigos de todos os idiomas de `Localizacion`, em ordem, calculados uma única vez em um vetor estático. |
| `const char * traducir(Localizacion::Texto texto) const` | Retorna o texto indicado no idioma ativo, resolvido por `Localizacion::texto`. |
| `float getSensibilidadCamara() const` | Retorna a sensibilidade do giro da câmera com o mouse (0.15 por padrão). |
| `void setSensibilidadCamara(float sensibilidad)` | Atribui a sensibilidade do giro da câmera e notifica `Campo::SensibilidadCamara`; ignora valores menores ou iguais a 0. |
| `float getSensibilidadMovimientoCamara() const` | Retorna o multiplicador de movimento da câmera do editor (1 por padrão). |
| `void setSensibilidadMovimientoCamara(float sensibilidad)` | Atribui o multiplicador de movimento da câmera e notifica `Campo::SensibilidadMovimientoCamara`; ignora valores menores ou iguais a 0. |
| `float getVolumenMaestro() const` | Retorna o volume mestre dos efeitos (1 por padrão). |
| `void setVolumenMaestro(float volumen)` | Atribui o volume mestre e notifica `Campo::VolumenMaestro`; ignora valores fora de [0, 1]. |
| `float getEscalaInterfaz() const` | Retorna a escala da interface (0 = automática). |
| `void setEscalaInterfaz(float escala)` | Atribui a escala da interface e notifica `Campo::EscalaInterfaz`; aceita apenas 0 ou valores entre 0.5 e 4. |
| `const Apariencia & getApariencia() const` | Retorna o perfil de aparência do editor. |
| `void setApariencia(const Apariencia & valor)` | Substitui o perfil de aparência e notifica `Campo::Apariencia`; se o valor for igual ao atual, não faz nada. |
| `const MapaAtajosEditor & getAtajosEditor() const` | Retorna o mapa de atalhos do perfil global 3D do gerenciador de perfis. |
| `void setAtajosEditor(const MapaAtajosEditor & valor)` | Substitui o mapa de atalhos global 3D e notifica `Campo::AtajosEditor`; não faz nada se não mudar. |
| `const GestorPerfilesAtajosEditor & getPerfilesAtajos() const` | Retorna o gerenciador de perfis de atalhos. |
| `void setPerfilesAtajos(const GestorPerfilesAtajosEditor & valor)` | Substitui o gerenciador de perfis de atalhos e notifica `Campo::AtajosEditor`; não faz nada se não mudar. |
| `void setDimensionesProyectos(std::map<std::string,DimensionProyecto> dims)` | Substitui o mapa de nome de projeto para dimensão. |
| `DimensionProyecto getDimensionDeProyecto(const std::string & nombre) const` | Retorna a dimensão conhecida do projeto; se não constar e for o projeto selecionado, retorna a dimensão escolhida, e caso contrário 3D. |
| `void setRutasProyectos(std::map<std::string,std::string> rutas)` | Substitui o mapa de nome de projeto para caminho em disco. |
| `const std::string & getRutaDeProyecto(const std::string & nombre) const` | Retorna o caminho do projeto indicado, ou uma string vazia se ele não for conhecido. |
| `void restablecerConfiguracion()` | Restaura idioma base, sensibilidades, volume, escala, aparência e perfis de atalhos para seus valores padrão, preservando o nome do projeto, e notifica `Campo::Reiniciar`. |
| `void setOnCampoCambio(OnCampoCambio cb)` | Registra a função invocada com o `Campo` modificado a cada alteração notificada; substitui o observador anterior. |

#### `enum MenuModel::Vista`

Tela ativa do menu: `Principal`, `Opciones`, `ConfigProyecto` ou `Ninguna` (menu fechado).

#### `enum MenuModel::SeccionConfig`

Seção ativa da visualização Configurar projeto: `CrearProyecto`, `Proyectos` ou `Importar`.

#### `enum MenuModel::AccionProyecto`

Intenção da última ação de projeto do usuário: `Ninguna`, `Abrir` ou `Crear`; apenas condiciona a redação das mensagens do gerenciador de projetos.

#### `struct MenuModel::PedidoImportar`

Solicitação de importação de projeto: pasta de origem, nome, se é copiado (`copiar`) ou vinculado em sua localização, e pasta pai de destino para a cópia. Uma pasta vazia indica que não há solicitação.

#### `struct MenuModel::ResultadoImportar`

Resultado da última importação: se há resultado, se teve sucesso, o texto localizado a exibir (com `%s` para o nome) e o nome do projeto.

#### `enum MenuModel::Campo`

Campo do modelo que mudou, usado na notificação ao observador: `Nombre`, `Idioma`, `SensibilidadCamara`, `SensibilidadMovimientoCamara`, `Apariencia`, `VolumenMaestro`, `EscalaInterfaz`, `AtajosEditor` ou `Reiniciar`.

### [`GUI/MenusGUI/MenuView.h`](../../FunshiEngineGL/src/GUI/MenusGUI/MenuView.h)

#### `class MenuView`

Visualização ImGui em tela cheia do menu inicial, derivada de `GeneralUserInterface`. Desenha, conforme a visualização ativa do `MenuModel`, o cartão principal, a janela de Opções (idioma, áudio, aparência, controles, atalhos e toolchains) e Configurar projeto (criar, listar e importar projetos), e repassa as ações do usuário ao modelo ou ao apresentador; guarda apenas o estado de diálogos e buffers de texto.

| Função | Descrição |
|---|---|
| `void elegirOrigenImportar(const std::string & ruta)` | Analisa uma vez a pasta ou o arquivo escolhido com `ImportarProyecto::analizarParaRegistro`, salva-o como origem de importação e pré-carrega seu nome no buffer. Ignora caminhos vazios (diálogo cancelado). |
| `ImTextureID icono(const char * ruta) const` | Retorna a textura do ícone `GUI-Image/<ruta>` a partir de `IconosGUI`, ou `ImTextureID_Invalid` se não houver provedor de ícones. |
| `const std::string & fechaModificacion(const std::string & proyecto)` | Retorna a data de modificação mais recente entre a cena salva e a configuração do projeto, no formato `dd/mm/aaaa hh:mm`, ou vazia se nenhum existir. Calcula o valor uma vez por projeto e o reutiliza enquanto não mudar. |
| `void renderizarPrincipal()` | Desenha o cartão centralizado do menu principal: logo e versão, a caixa do projeto atual (tipo, data e botão Iniciar estúdio, desabilitado sem projeto) e as linhas Configurar projeto, Opções e Sair; Sair marca o fechamento da janela GLFW. |
| `void renderizarOpciones()` | Desenha a janela de Opções: seletor de idioma e abas Áudio, Aparência (escala, raio da grade, tema, destaque, céu e cores), Controles, Atalhos (perfis, associação por projeto, busca e captura de teclas) e Projetos. Aplica cada alteração ao modelo e oferece Voltar e Restaurar configuração com confirmação modal. |
| `bool renderizarColoresApariencia(Apariencia & ap)` | Desenha as seções recolhíveis de cores de interface, de status e de vista, com aviso de contraste, e o gerenciamento de temas salvos (salvar, aplicar, excluir, exportar e importar). Modifica `ap` e retorna `true` se algo mudou. |
| `void renderizarPestanaProyectosOpciones()` | Desenha a aba de toolchains: pasta gerenciada, espaço livre em disco, cartões dos sistemas de exportação e de testes, dispositivos Android, botões para iniciar o emulador e o scrcpy, e o progresso e log dos downloads. Volta a escanear o estado ao iniciar ou quando um download termina. A lista de dispositivos do `adb` é pedida com `ConsultaDispositivosAdb` e mostrada no quadro em que chega; até o primeiro resultado indica que está consultando. |
| `void renderizarConfigProyecto()` | Desenha a vista Configurar projeto: à esquerda a lista de seções (Criar, Projetos com sua quantidade, Importar) e o botão Voltar, à direita a seção ativa, e em seguida os modais de renomeação e exclusão. |
| `void renderizarSeccionCrearProyecto()` | Desenha a seção Criar projeto: cartões para escolher 2D ou 3D, campos de nome e local com seletor de pasta, validação (nome válido e único, local não vazio e pasta livre) e o botão que registra local, nome e intenção `Crear` no modelo; abaixo lista os projetos recentes. |
| `void renderizarSeccionProyectos()` | Desenha a lista completa de projetos disponíveis com `renderizarListaProyectos`. |
| `void renderizarListaProyectos(const std::vector<std::string> & proyectos,Localizacion::Texto titulo,Localizacion::Texto textoVacio,const char * idCaja,bool hastaAbajo)` | Desenha uma caixa com a lista de projetos (ou o texto vazio): um clique os seleciona com intenção `Abrir`, o clique duplo além disso pede para fechar o menu e o menu de contexto permite abrir, renomear, remover da lista ou excluir. |
| `void renderizarModalesProyectos()` | Abre e desenha os modais de renomear e excluir projeto; ao confirmar, registra no modelo a renomeação (nome original e novo) ou a exclusão. |
| `void renderizarSeccionImportar()` | Desenha a caixa da seção Importar projeto e seu conteúdo. |
| `void renderizarContenidoImportar()` | Desenha a importação: botões para escolher pasta ou arquivo `.fnep`, o resultado anterior, a análise da origem, o modo vincular ou copiar, nome e local com validação, e o botão que registra a solicitação no modelo. |
| `MenuView(MenuModel * model,StartMenuPresenter * presenter,GLFWwindow * window)` | Constrói a janela ImGui "Menu" sem barra de título, fixa e sem docking, guardando ponteiros não proprietários para o modelo, para o apresentador e para a janela GLFW. |
| `void setIconosGUI(IconosGUI * iconos)` | Atribui o provedor de ícones (não proprietário) usado pelas telas. |
| `void initGUI() override` | Abre a janela em tela cheia com um fundo derivado do tema ativo e empilha uma fonte 1.3 vezes maior que a do editor. |
| `void contentGUI() override` | Desenha a tela correspondente à vista ativa do modelo (Principal, Opções ou Configurar projeto). |
| `void endGUI() override` | Desempilha a fonte, fecha a janela ImGui e desempilha o estilo de arredondamento. |
| `void printGUI() override` | Se o modelo ficar visível, executa `initGUI`, `contentGUI` e `endGUI`; caso contrário, não desenha nada. |

### [`GUI/MenusGUI/MenuViewDetalle.h`](../../FunshiEngineGL/src/GUI/MenusGUI/MenuViewDetalle.h)

#### Funções livres e internas

| Função | Descrição |
|---|---|
| `std::string etiqueta(const MenuModel * model,Texto texto)` | Retorna o texto traduzido seguido de `##` e o nome interno do texto, de modo que o ID do ImGui do widget não mude ao trocar de idioma. |

### [`GUI/MenusGUI/MenuViewOpciones.cpp`](../../FunshiEngineGL/src/GUI/MenusGUI/MenuViewOpciones.cpp)

#### `struct MenuView::renderizarOpciones::MapaImGuiTecla`

Par local de `renderizarOpciones` que associa uma `ImGuiKey` ao nome de tecla usado nos atalhos; forma a tabela de teclas que podem ser capturadas.

### [`GUI/MenusGUI/MenuViewOpcionesColores.cpp`](../../FunshiEngineGL/src/GUI/MenusGUI/MenuViewOpcionesColores.cpp)

#### `struct (anônimo)::FilaRol`

Descrição de uma linha de cor da interface: papel do tema, cor do ImGui associada, texto do rótulo e se suporta transparência.

#### `struct (anônimo)::EstadoTemas`

Estado persistente entre quadros da seção de temas salvos: buffers de nome e caminho, última mensagem, se é de erro e a lista de temas carregada.

#### Funções livres e internas

| Função | Descrição |
|---|---|
| `bool filaColor(const MenuModel * model,const char * id,Texto rotulo,ColorOpcional & c,const ImVec4 & vigente,Texto sinPersonalizar,bool conAlfa)` | Desenha a linha de uma cor opcional: rótulo, indicação de que segue o tema, seletor (que parte da cor vigente) e botão Restabelecer se estiver personalizada. Retorna `true` se a cor mudou. |
| `void avisoContraste(ImGuiCol texto)` | Mostra um aviso se o contraste entre a cor de texto indicada e o fundo da janela for menor que o mínimo de `AparienciaUtil`. |
| `ImVec4 aVec(const float c[3])` | Converte uma cor RGB de três componentes em um `ImVec4` opaco. |
| `EstadoTemas & estadoTemas()` | Retorna a instância estática única de `EstadoTemas`. |

### [`GUI/MenusGUI/MenuViewProyectos.cpp`](../../FunshiEngineGL/src/GUI/MenusGUI/MenuViewProyectos.cpp)

#### Funções livres e internas

| Função | Descrição |
|---|---|
| `bool filaLista(const char * id,ImTextureID icono,const char * texto,const char * extra,bool elegida,bool habilitada=true)` | Desenha uma linha selecionável com ícone, texto e um dado secundário à direita; retorna `true` se foi clicada e estiver habilitada. |
| `ImU32 conAlfa(ImVec4 c,float alfa)` | Retorna a cor com a transparência substituída por `alfa`, convertida em `ImU32`. |
| `ImU32 mezclar(const ImVec4 & a,const ImVec4 & b,float t,float alfa=1.0f)` | Interpola linearmente entre duas cores de acordo com `t` e retorna o resultado com a transparência `alfa` como `ImU32`. |
| `void dibujarEscena2D(bool elegida)` | Desenha na metade superior do último item uma ilustração de cena 2D (plataformas, personagem, colecionável e eixos X/Y), realçada se o cartão estiver escolhido. |
| `void dibujarEscena3D(bool elegida)` | Desenha na metade superior do último item uma ilustração de cena 3D (grade em perspectiva, montanhas, bloco, personagem com sombra e eixos X/Y/Z), realçada se o cartão estiver escolhido. |

### [`GUI/MenusGUI/MenuViewProyectosOpciones.cpp`](../../FunshiEngineGL/src/GUI/MenusGUI/MenuViewProyectosOpciones.cpp)

#### Funções livres e internas

| Função | Descrição |
|---|---|
| `ImVec4 colorEstadoToolchain(EstadoToolchain e)` | Retorna a cor associada ao estado de um toolchain: sucesso para `Listo`, âmbar para `Incompleto` e erro para `NoInstalado`. |
| `void dibujarTarjetaToolchain(const EstadoSistemaToolchain & st,GestorToolchains & gestor,const GestorToolchains::EstadoTarea & tareaPropia,std::uint64_t espacioLibreMB,std::uint64_t espacioReservadoMB,bool espacioConocido,bool & pedirReescaneo,int & logAbiertoId,std::string & contenidoLogAbierto)` | Desenha o cartão de um toolchain: título, estado, descrição e licença, caminhos e componentes, botões para instalar, atualizar, verificar ou cancelar seu download, barra de progresso e visualizador do log com ações de recarregar, limpar e copiar. |

### [`GUI/MenusGUI/StartMenuPresenter.h`](../../FunshiEngineGL/src/GUI/MenusGUI/StartMenuPresenter.h)

#### `class StartMenuPresenter`

Intermediário entre `MenuModel` e o restante do motor: responde se o menu se encontra aberto, gerencia uma solicitação de fechamento de consumo único e sincroniza o nome do projeto a partir de fora. Não desenha nada.

| Função | Descrição |
|---|---|
| `explicit StartMenuPresenter(MenuModel * modelo)` | Guarda o ponteiro não proprietário para o modelo, sem solicitação de fechamento pendente. |
| `bool MenuEstaActivo() const` | Retorna `true` se o modelo for visível. |
| `void PedirCierre()` | Marca uma solicitação de fechamento do menu. |
| `bool DebeCerrar()` | Se houver uma solicitação de fechamento, consome-a, fecha o menu no modelo se ele era visível e retorna `true`; se não houver solicitação, retorna `false`. |
| `void NotificarNombreProyecto(const std::string & nombre)` | Atribui no modelo o nome de projeto recebido de fora do menu. |
| `const MenuModel * GetModel() const` | Retorna um ponteiro constante para o modelo. |

### [`GUI/MenusGUI/TextosImportar.h`](../../FunshiEngineGL/src/GUI/MenusGUI/TextosImportar.h)

#### Funções livres e internas

| Função | Descrição |
|---|---|
| `inline Localizacion::Texto textoProblemaImportar(ImportarProyecto::Problema problema)` | Retorna o `Localizacion::Texto` que explica cada `ImportarProyecto::Problema` (inexistente, não é projeto, já consta nos projetos, nome inválido ou repetido, erro de cópia); `Ninguno` fornece o texto de projeto importado. |

## GUI/ModsGUI

Janelas do editor que hospedam os painéis registrados pelos mods carregados. O motor cria e abre cada janela e dentro dela invoca o callback de desenho que o mod forneceu, mantendo a coleção sincronizada com `RegistroPanelesMods`.

### [`GUI/ModsGUI/PanelModInterface.h`](../../FunshiEngineGL/src/GUI/ModsGUI/PanelModInterface.h)

#### `class PanelModInterface`

Janela do editor, derivada de `GeneralUserInterface`, que envolve um painel registrado por um mod. O motor abre a janela com o título visível e uma chave única de persistência e, dentro dela, invoca o callback de desenho do mod.

| Função | Descrição |
|---|---|
| `PanelModInterface(const std::string & nombreVentana,const std::string & titulo)` | Constrói o wrapper com a chave de janela `nombreVentana` (usada como ID do ImGui e de persistência) e o título visível, inicialmente fechado. |
| `void printGUI() override` | Busca o painel em `RegistroPanelesMods`, obtém de lá seu estado aberto, abre a janela ImGui `titulo##clave` com o estilo do editor, desenha o conteúdo e devolve ao registro o estado resultante (por exemplo, se foi fechada com o X). Não faz nada se o painel não estiver registrado. |
| `void contentGUI() override` | Monta um `ContextoMod` com o contexto do ImGui do motor, a área disponível e o delta de tempo, marca o mod dono como mod em execução no registro e invoca seu callback de desenho, restaurando depois o mod em execução anterior. |
| `const std::string & getTitulo() const` | Retorna o título visível da janela do painel. |

### [`GUI/ModsGUI/PanelesModsInterface.h`](../../FunshiEngineGL/src/GUI/ModsGUI/PanelesModsInterface.h)

#### `class PanelesModsInterface`

Coleção de janelas `PanelModInterface` para os painéis registrados pelos mods. É sincronizada a cada frame com `RegistroPanelesMods`, criando wrappers para painéis novos e removendo os de mods descarregados.

| Função | Descrição |
|---|---|
| `PanelesModsInterface()` | Constrói a coleção e a sincroniza imediatamente com o registro de painéis. |
| `void printGUI()` | Sincroniza a coleção com o registro e desenha cada painel. |
| `std::vector<std::pair<std::string,std::string>> etiquetas() const` | Retorna, para o menu de janelas, os pares (chave de janela, título visível) de todos os painéis registrados. |
| `bool mismasEtiquetas(const std::vector<std::pair<std::string,std::string>> & etiquetas) const` | Retorna `true` se `etiquetas` tem os mesmos pares (chave da janela, título visível), na mesma ordem, que os painéis registrados, sem montar a lista. |
| `void sincronizar()` | Remove os wrappers cujo painel não pertence a `RegistroPanelesMods` e cria um `PanelModInterface` para cada painel registrado que ainda não tenha um. |

## GUI/Navegacion

Ajudas visuais de navegação da vista do editor. Desenha com ImGui a informação da câmera produzida pelo módulo de entrada, como o raio de órbita enquanto o usuário orbita com o editor oculto.

### [`GUI/Navegacion/SidebarOrbitaGUI.h`](../../FunshiEngineGL/src/GUI/Navegacion/SidebarOrbitaGUI.h)

#### `class SidebarOrbitaGUI`

Sobreposição ImGui que mostra o raio atual da órbita da câmera como uma barra vertical preenchida com seus valores mínimo e máximo. Lê um `EstadoOrbita` produzido pelo módulo de entrada e não guarda estado próprio.

| Função | Descrição |
|---|---|
| `void dibujar(const EstadoOrbita & estado)` | Se a órbita estiver ativa, desenha no canto superior esquerdo uma janela ImGui sem decoração com o título localizado, uma barra vertical preenchida de acordo com `progreso` e o raio atual com os limites mínimo e máximo. Sem órbita ativa não desenha nada. |
| `static float progreso(float radio,float radioMinimo,float radioMaximo)` | Retorna a posição normalizada de `radio` entre `radioMinimo` e `radioMaximo`, limitada a [0, 1]; retorna 0 se o intervalo for nulo ou invertido. |

## GUI/ObjetosGUI

Inspetor do editor e painéis de edição de cada tipo de componente. `SettingsObjectInterface` mostra o objeto selecionado com seus componentes em caixas recolhíveis, e cada derivado de `SettingsComponent` desenha com ImGui os campos de seu componente e aplica as alterações por meio de comandos que podem ser desfeitos; inclui seletores de arquivos do projeto, edição múltipla e ferramentas de pintura para terreno e tilemap.

### [`GUI/ObjetosGUI/Animador2D/SettingsAnimador2D.h`](../../FunshiEngineGL/src/GUI/ObjetosGUI/Animador2D/SettingsAnimador2D.h)

#### `class SettingsAnimador2D`

Painel do Inspetor para `Animador2D`: vincula o diagrama de estados `.animgraph.json`, mostra o estado atual ou o erro de carregamento e publica um evento para abrir o objeto na aba Animações. Requer um `SpriteRenderer` no objeto.

| Função | Descrição |
|---|---|
| `explicit SettingsAnimador2D(GameObject * objeto)` | Constrói o painel para o objeto indicado e registra `Animador2D` como tipo de componente editado. |
| `void showDataComponent() override` | Se o objeto tiver `SpriteRenderer`, desenha o campo do diagrama de estados (salvo relativo à raiz de assets, aplicando o frame atual e marcando o objeto como modificado), o estado atual ou o erro do grafo, e um botão que publica `AbrirEnAnimaciones` no bus do editor; sem `SpriteRenderer`, mostra apenas um aviso. |
| `Component * getComponent() override` | Retorna o componente `Animador2D` que o painel edita: o definido pelo Inspector ou, se não houver, o primeiro desse tipo do objeto. |

### [`GUI/ObjetosGUI/Animador2D/SettingsAnimador2D.cpp`](../../FunshiEngineGL/src/GUI/ObjetosGUI/Animador2D/SettingsAnimador2D.cpp)

#### Funções livres e internas

| Função | Descrição |
|---|---|
| `bool esGrafoJson(const std::string & ruta)` | Retorna `true` se o caminho não estiver vazio e sua extensão for `.json`, sem diferenciar maiúsculas. |

### [`GUI/ObjetosGUI/ArrastreComponente.h`](../../FunshiEngineGL/src/GUI/ObjetosGUI/ArrastreComponente.h)

#### `struct ArrastreComponente::Payload`

Carga útil do ImGui (`COMPONENT_DRAG`) para arrastar um componente a partir do Inspetor: o painel de origem (para reordenar dentro do Inspetor), o id do objeto de origem, o componente (para cloná-lo sobre outro objeto da hierarquia) e o nome visível.

### [`GUI/ObjetosGUI/Audio/SettingsAudioSource.h`](../../FunshiEngineGL/src/GUI/ObjetosGUI/Audio/SettingsAudioSource.h)

#### `class SettingsAudioSource`

Painel do Inspetor para `AudioSource`: arquivo de áudio atribuível por arraste ou seletor, volume, som espacial, loop, reprodução automática e botões de reproduzir e parar que usam o `AudioEngine` injetado.

| Função | Descrição |
|---|---|
| `void asignarClip(const std::string & ruta)` | Atribui o caminho de áudio ao componente por meio de um comando desfazível; ignora o caminho se for igual ao atual ou se não for um formato de áudio (wav, ogg, mp3, flac), informando em `stderr`. Um caminho vazio remove o áudio. |
| `explicit SettingsAudioSource(GameObject * gameObject)` | Constrói o painel para o objeto indicado e registra `AudioSource` como tipo de componente editado. |
| `void setAudioEngine(AudioEngine * motor)` | Atribui o motor de áudio usado para pré-visualizar a reprodução. |
| `void showDataComponent() override` | Desenha o campo do arquivo de áudio (com soltura e seletor do projeto), volume, caixas de seleção de espacial, loop e reprodução automática, o botão Reproduzir/Parar e outro que interrompe todos os sons do motor; compartilha o motor do Inspetor com o componente se ele não tiver um e desabilita os botões sem motor. |
| `Component * getComponent() override` | Retorna o componente `AudioSource` que o painel edita: o definido pelo Inspector ou, se não houver, o primeiro desse tipo do objeto. |

### [`GUI/ObjetosGUI/Audio/SettingsMusica.h`](../../FunshiEngineGL/src/GUI/ObjetosGUI/Audio/SettingsMusica.h)

#### `class SettingsMusica`

Painel do Inspetor para `Musica`: lista ordenada de faixas com controles para subir, descer e remover, campo para adicionar faixas, volume, duração do fade, repetição da lista, reprodução automática e botões de reproduzir e parar.

| Função | Descrição |
|---|---|
| `explicit SettingsMusica(GameObject * gameObject)` | Constrói o painel para o objeto indicado e registra `Musica` como tipo de componente editado. |
| `void setAudioEngine(AudioEngine * motor)` | Atribui o motor de áudio usado para habilitar os botões de reprodução. |
| `void showDataComponent() override` | Desenha cada faixa com número, ícone e nome e seus botões de mover e remover, o campo para adicionar uma faixa (apenas formatos de áudio, por soltura ou seletor), volume, fade, repetição e reprodução automática, e os botões Reproduzir e Parar, desabilitados sem motor ou sem faixas. |
| `Component * getComponent() override` | Retorna o componente `Musica` que o painel edita: o definido pelo Inspector ou, se não houver, o primeiro desse tipo do objeto. |

### [`GUI/ObjetosGUI/Audio/SettingsMusica.cpp`](../../FunshiEngineGL/src/GUI/ObjetosGUI/Audio/SettingsMusica.cpp)

#### Funções livres e internas

| Função | Descrição |
|---|---|
| `std::string nombreArchivo(const std::string & ruta)` | Retorna a parte de `ruta` que segue o último separador `/` ou `\`, ou o caminho inteiro se não tiver separadores. |

### [`GUI/ObjetosGUI/CambioPanel.h`](../../FunshiEngineGL/src/GUI/ObjetosGUI/CambioPanel.h)

#### Funções livres e internas

| Função | Descrição |
|---|---|
| `void ejecutar(EditorController * editor,std::string descripcion,std::function<void ()> hacer,std::function<void ()> deshacer)` | Executa uma mudança de painel como comando desfazível no `GestorComandos` do editor; se não houver editor nem gerenciador, apenas aplica `hacer`. |
| `std::function<Component * ()> localizador(EditorController * editor,GameObject * objeto,Component * componente,std::function<Component * (GameObject *)> tipoDe)` | Retorna uma função que, ao ser invocada, volta a buscar o objeto por seu id na cena do editor e retorna o mesmo componente se ele continuar nele ou, caso contrário, o que `tipoDe` retornar; retorna `nullptr` se o objeto não existir na cena. |

### [`GUI/ObjetosGUI/CambioPanel.cpp`](../../FunshiEngineGL/src/GUI/ObjetosGUI/CambioPanel.cpp)

#### `class CambioPanel::(anônimo)::ComandoFuncion`

Implementação de `IComando` que executa e desfaz por meio de duas funções arbitrárias e retorna uma descrição fixa; é usada por `CambioPanel::ejecutar`.

| Função | Descrição |
|---|---|
| `ComandoFuncion(std::string descripcion,std::function<void ()> hacer,std::function<void ()> deshacer)` | Constrói o comando com sua descrição e as funções de fazer e desfazer. |
| `void ejecutar() override` | Invoca a função de fazer, se existir. |
| `void deshacer() override` | Invoca a função de desfazer, se existir. |
| `std::string descripcion() const override` | Retorna a descrição do comando. |

#### Funções livres e internas

| Função | Descrição |
|---|---|
| `bool tieneComponente(GameObject * objeto,Component * componente)` | Retorna `true` se o componente constar na lista de componentes do objeto. |

### [`GUI/ObjetosGUI/Camera/SettingsCamera.h`](../../FunshiEngineGL/src/GUI/ObjetosGUI/Camera/SettingsCamera.h)

#### `class SettingsCamera`

Painel do Inspetor para `CameraComponent`: projeção, zoom ortográfico, campo de visão, planos de recorte, parâmetros de primeiro plano (viewmodel), velocidade e pré-visualização. Em projetos 2D, oculta a projeção e os campos de perspectiva.

| Função | Descrição |
|---|---|
| `explicit SettingsCamera(GameObject * gameObject)` | Constrói o painel para o objeto indicado e registra `CameraComponent` como tipo de componente editado. |
| `void setDimension(DimensionProyecto dimension)` | Define a dimensão do projeto, que determina se os campos de perspectiva são ocultados. |
| `void showDataComponent() override` | Desenha os campos da câmera: em 3D, projeção, campo de visão e plano próximo e FOV de primeiro plano; o zoom ortográfico se a projeção for ortográfica; planos próximo e distante, velocidade e caixa de seleção de pré-visualização. |
| `Component * getComponent() override` | Retorna o componente `CameraComponent` que o painel edita: o definido pelo Inspector ou, se não houver, o primeiro desse tipo do objeto. |

### [`GUI/ObjetosGUI/Colliders/SettingsColliderCapsula.h`](../../FunshiEngineGL/src/GUI/ObjetosGUI/Colliders/SettingsColliderCapsula.h)

#### `class SettingsColliderCapsula`

Painel do Inspetor para `CapsuleCollider`: controles visuais do collider, raio, altura e eixo da cápsula com histórico de desfazer, e o painel de sua transformação local.

| Função | Descrição |
|---|---|
| `explicit SettingsColliderCapsula(GameObject * objeto)` | Constrói o painel obtendo o primeiro `CapsuleCollider` do objeto e cria um `SettingsTransform` para a transformação local do collider. |
| `~SettingsColliderCapsula()` | Libera o `SettingsTransform` interno do painel. |
| `void setEditor(EditorController * editor)` | Atribui o `EditorController` usado para reconstruir o corpo rígido do objeto. |
| `void showDataComponent() override` | Desenha os controles visuais do collider e os campos de raio e altura, que atualizam a cápsula ao vivo e registram um único comando ao soltar, e o seletor de eixo, que registra a alteração imediatamente; abaixo mostra sua transformação local. |
| `void alFijarObjetivo() override` | Se o componente alvo definido for um `CapsuleCollider`, adota-o como collider editado pelo painel. |
| `Component * getComponent() override` | Retorna o `CapsuleCollider` que o painel edita. |
| `Forma formaActual() const` | Retorna a forma atual (raio, altura e eixo) da cápsula editada. |
| `void fijarAhora(const Forma & forma)` | Aplica a forma à cápsula e reconstrói sua colisão sem registrar histórico. |
| `void registrar(const Forma & nueva,const Forma & anterior)` | Executa como comando desfazível a passagem da forma `anterior` para `nueva`, realocando a cápsula ao aplicar e reconstruindo sua colisão. |

#### `struct SettingsColliderCapsula::Forma`

Forma completa da cápsula (raio, altura e eixo) que é aplicada, desfeita e refeita como uma unidade.

| Função | Descrição |
|---|---|
| `bool operator ==(const Forma & o) const` | Retorna `true` se raio, altura e eixo coincidem. |
| `bool operator !=(const Forma & o) const` | Retorna `true` se as formas diferem em raio, altura ou eixo. |

### [`GUI/ObjetosGUI/Colliders/SettingsColliderCapsula.cpp`](../../FunshiEngineGL/src/GUI/ObjetosGUI/Colliders/SettingsColliderCapsula.cpp)

#### Funções livres e internas

| Função | Descrição |
|---|---|
| `void reconstruir(EditorController * ed,CapsuleCollider * c)` | Reconstrói a colisão da cápsula: se houver editor e o dono tiver `RigidBody`, recria o corpo com `refreshRigidBody`; caso contrário, invalida a forma de colisão. |
| `void aplicarForma(CapsuleCollider * c,const SettingsColliderCapsula::Forma & f)` | Atribui à cápsula o raio, a altura e o eixo da forma. |

### [`GUI/ObjetosGUI/Colliders/SettingsColliderCubo.h`](../../FunshiEngineGL/src/GUI/ObjetosGUI/Colliders/SettingsColliderCubo.h)

#### `class SettingsColliderCubo`

Painel do Inspetor para `CubeCollider`: controles visuais do collider, raio com histórico de desfazer e o painel de sua transformação local.

| Função | Descrição |
|---|---|
| `void aplicarRadio(float nuevo,float anterior)` | Registra como comando desfazível a alteração do raio do `CubeCollider` de `anterior` para `nuevo`, reconstruindo o corpo rígido do objeto com o editor ou, sem editor, invalidando a forma de colisão. |
| `explicit SettingsColliderCubo(GameObject * objeto)` | Constrói o painel obtendo o primeiro `CubeCollider` do objeto e cria um `SettingsTransform` para a transformação local do collider. |
| `~SettingsColliderCubo()` | Libera o `SettingsTransform` interno do painel. |
| `void setEditor(EditorController * editor)` | Atribui o `EditorController` usado para reconstruir o corpo rígido do objeto. |
| `void showDataComponent() override` | Desenha os controles visuais do collider e o campo de raio, que atualiza o `CubeCollider` ao vivo durante o arrasto (reconstruindo sua forma) e registra um único comando ao soltar, restaurando o valor se não for válido; abaixo mostra o painel de sua transformação local. |
| `void alFijarObjetivo() override` | Se o componente alvo definido for um `CubeCollider`, adota-o como collider editado pelo painel. |
| `Component * getComponent() override` | Retorna o `CubeCollider` que o painel edita. |

### [`GUI/ObjetosGUI/Colliders/SettingsColliderEsfera.h`](../../FunshiEngineGL/src/GUI/ObjetosGUI/Colliders/SettingsColliderEsfera.h)

#### `class SettingsColliderEsfera`

Painel do Inspetor para `EsfereCollider`: controles visuais do collider, raio com histórico de desfazer e o painel de sua transformação local.

| Função | Descrição |
|---|---|
| `void aplicarRadio(float nuevo,float anterior)` | Registra como comando desfazível a alteração do raio do `EsfereCollider` de `anterior` para `nuevo`, reconstruindo o corpo rígido do objeto com o editor ou, sem editor, invalidando a forma de colisão. |
| `explicit SettingsColliderEsfera(GameObject * objeto)` | Constrói o painel obtendo o primeiro `EsfereCollider` do objeto e cria um `SettingsTransform` para a transformação local do collider. |
| `~SettingsColliderEsfera()` | Libera o `SettingsTransform` interno do painel. |
| `void setEditor(EditorController * editor)` | Atribui o `EditorController` usado para reconstruir o corpo rígido do objeto. |
| `void showDataComponent() override` | Desenha os controles visuais do collider e o campo de raio, que atualiza o `EsfereCollider` ao vivo durante o arrasto (reconstruindo sua forma) e registra um único comando ao soltar, restaurando o valor se não for válido; abaixo mostra o painel de sua transformação local. |
| `void alFijarObjetivo() override` | Se o componente alvo definido for um `EsfereCollider`, adota-o como collider editado pelo painel. |
| `Component * getComponent() override` | Retorna o `EsfereCollider` que o painel edita. |

### [`GUI/ObjetosGUI/Colliders/SettingsColliderMalla.h`](../../FunshiEngineGL/src/GUI/ObjetosGUI/Colliders/SettingsColliderMalla.h)

#### `class SettingsColliderMalla`

Painel do Inspetor para `MallaCollider`: controles visuais do collider, modo côncavo (somente estático), raio com histórico de desfazer e o painel de sua transformação local.

| Função | Descrição |
|---|---|
| `void aplicarRadio(float nuevo,float anterior)` | Registra como comando desfazível a alteração do raio do `MallaCollider` de `anterior` para `nuevo`, reconstruindo o corpo rígido do objeto com o editor ou, sem editor, invalidando a forma de colisão. |
| `void aplicarConcava(bool nuevo,bool anterior)` | Registra como comando desfazível a alteração do modo côncavo do `MallaCollider`, recriando o corpo rígido se o dono tiver `RigidBody` ou invalidando a forma de colisão caso contrário. |
| `explicit SettingsColliderMalla(GameObject * objeto)` | Constrói o painel obtendo o primeiro `MallaCollider` do objeto e cria um `SettingsTransform` para a transformação local do collider. |
| `~SettingsColliderMalla()` | Libera o `SettingsTransform` interno do painel. |
| `void setEditor(EditorController * editor)` | Atribui o `EditorController` usado para reconstruir o corpo rígido do objeto. |
| `void showDataComponent() override` | Desenha os controles visuais do collider, a caixa de seleção de malha côncava e o campo de raio, que atualiza o `MallaCollider` ao vivo durante o arrasto (reconstruindo sua forma) e registra um único comando ao soltar, restaurando o valor se não for válido; abaixo mostra o painel de sua transformação local. |
| `void alFijarObjetivo() override` | Se o componente alvo definido for um `MallaCollider`, adota-o como collider editado pelo painel. |
| `Component * getComponent() override` | Retorna o `MallaCollider` que o painel edita. |

### [`GUI/ObjetosGUI/Colliders/SettingsColliderTerreno.h`](../../FunshiEngineGL/src/GUI/ObjetosGUI/Colliders/SettingsColliderTerreno.h)

#### `class SettingsColliderTerreno`

Painel do Inspetor para `TerrenoCollider`: controles visuais do collider, informações dos blocos da forma física do terreno, botão para recarregar a colisão e o painel de sua transformação local.

| Função | Descrição |
|---|---|
| `explicit SettingsColliderTerreno(GameObject * objeto)` | Constrói o painel obtendo o primeiro `TerrenoCollider` do objeto e cria um `SettingsTransform` para a transformação local do collider. |
| `void setEditor(EditorController * editor)` | Atribui o `EditorController` usado para reconstruir o corpo rígido do objeto. |
| `void showDataComponent() override` | Desenha os controles visuais do collider, um texto de ajuda com a quantidade de blocos heightfield, de malha e vazios da forma, o botão que reconstrói a colisão (com `refreshRigidBody` ou invalidando a forma) e a transformação local. |
| `void alFijarObjetivo() override` | Se o componente alvo definido for um `TerrenoCollider`, adota-o como collider editado pelo painel. |
| `Component * getComponent() override` | Retorna o `TerrenoCollider` que o painel edita. |
| `~SettingsColliderTerreno()` | Libera o `SettingsTransform` interno do painel. |

### [`GUI/ObjetosGUI/Colliders/SettingsColliderTilemap.h`](../../FunshiEngineGL/src/GUI/ObjetosGUI/Colliders/SettingsColliderTilemap.h)

#### `class SettingsColliderTilemap`

Painel do Inspetor para `TilemapCollider`: controles visuais do collider, texto explicativo, botão para reconstruir a colisão a partir dos tiles atuais e o painel de sua transformação local.

| Função | Descrição |
|---|---|
| `explicit SettingsColliderTilemap(GameObject * objeto)` | Constrói o painel obtendo o primeiro `TilemapCollider` do objeto e cria um `SettingsTransform` para a transformação local do collider. |
| `~SettingsColliderTilemap()` | Libera o `SettingsTransform` interno do painel. |
| `void setEditor(EditorController * editor)` | Atribui o `EditorController` usado para reconstruir o corpo rígido do objeto. |
| `void showDataComponent() override` | Desenha os controles visuais do collider, um texto explicativo, o botão que reconstrói a colisão a partir dos tiles (com `refreshRigidBody` ou invalidando a forma) com sua dica de ferramenta, e a transformação local. |
| `void alFijarObjetivo() override` | Se o componente alvo definido for um `TilemapCollider`, adota-o como collider editado pelo painel. |
| `Component * getComponent() override` | Retorna o `TilemapCollider` que o painel edita. |

### [`GUI/ObjetosGUI/Colliders/SettingsColliderVisual.h`](../../FunshiEngineGL/src/GUI/ObjetosGUI/Colliders/SettingsColliderVisual.h)

#### Funções livres e internas

| Função | Descrição |
|---|---|
| `inline void dibujar(Collider * collider)` | Desenha os controles visuais comuns de um collider: caixa de visibilidade na cena, caixa de cor personalizada e, se ativa, o seletor RGBA da cor. |

### [`GUI/ObjetosGUI/Color/SettingsColor.h`](../../FunshiEngineGL/src/GUI/ObjetosGUI/Color/SettingsColor.h)

#### `class SettingsColor`

Painel do Inspetor para o componente `Color`: edita a cor auxiliar do objeto e a aplica.

| Função | Descrição |
|---|---|
| `explicit SettingsColor(GameObject * gameObject)` | Constrói o painel para o objeto indicado e registra `Color` como tipo de componente editado. |
| `void showDataComponent() override` | Desenha o seletor da cor auxiliar do objeto e a aplica com `setColor` em cada frame. |
| `Component * getComponent() override` | Retorna o componente `Color` que o painel edita: o definido pelo Inspector ou, se não houver, o primeiro desse tipo do objeto. |

### [`GUI/ObjetosGUI/Efectos/SettingsEfectoPantalla.h`](../../FunshiEngineGL/src/GUI/ObjetosGUI/Efectos/SettingsEfectoPantalla.h)

#### `class SettingsEfectoPantalla`

Painel do Inspetor para `EfectoPantalla`: shader do efeito, modo câmera ou zona (forma, tamanho e distância de mescla), câmera, intensidade, ordem, prioridade, fades, pré-visualização no editor e os parâmetros que vêm dos uniforms do fragment. Cada ajuste é registrado como um passo de desfazer.

| Função | Descrição |
|---|---|
| `SettingsEfectoPantalla(GameObject * objeto,EditorController * editor)` | Constrói o painel para o objeto indicado, registra `EfectoPantalla` como tipo editado e guarda o editor usado para desfazer e listar câmeras. |
| `void showDataComponent() override` | Desenha todos os campos do efeito sobre seus dados; ao detectar uma alteração, armazena o estado anterior e, quando não resta nenhum controle ativo, registra-o como um único comando de desfazer. |
| `Component * getComponent() override` | Retorna o componente `EfectoPantalla` que o painel edita: o definido pelo Inspector ou, se não houver, o primeiro desse tipo do objeto. |
| `void releerUniforms(const std::string & ruta)` | Volta a ler o fragment e refletir seus uniforms apenas se o caminho ou a data de modificação do arquivo tiver mudado; se não for possível ler, deixa a lista vazia e marca a leitura como falha. |
| `bool editarCamara(funshi::escena::EfectoPantalla & d)` | Desenha o combo com a câmera ativa e os objetos da cena que têm `CameraComponent`, avisando se a câmera salva não existir. Retorna `true` se a seleção mudou. |
| `bool editarParametros(funshi::escena::EfectoPantalla & d)` | Sincroniza os parâmetros com os uniforms do shader (ou mostra um erro se ele não puder ser lido) e desenha uma seção com um campo por parâmetro de acordo com seu tipo: float, vetor, cor ou imagem. Retorna `true` se algo mudou. |
| `void registrarCambio(EfectoPantalla & efecto)` | Registra como comando desfazível a passagem dos dados salvos antes da alteração para os dados atuais do efeito, realocando o componente ao aplicar. |

### [`GUI/ObjetosGUI/Efectos/SettingsEfectoPantalla.cpp`](../../FunshiEngineGL/src/GUI/ObjetosGUI/Efectos/SettingsEfectoPantalla.cpp)

#### Funções livres e internas

| Função | Descrição |
|---|---|
| `bool esImagen(const std::string & ruta)` | Indica se a extensão de `ruta` é `.png`, `.jpg`, `.jpeg`, `.bmp` ou `.tga`. |

### [`GUI/ObjetosGUI/Escena/SettingsPropiedadesEscena.h`](../../FunshiEngineGL/src/GUI/ObjetosGUI/Escena/SettingsPropiedadesEscena.h)

#### `class SettingsPropiedadesEscena`

Painel do Inspetor para `PropiedadesEscena` da raiz: em 3D, luz ambiente e neblina; em 2D, cor de fundo própria; em ambos, a gravidade. Cada arraste completo é registrado como uma única alteração desfazível.

| Função | Descrição |
|---|---|
| `SettingsPropiedadesEscena(GameObject * raiz,EditorController * editor,DimensionProyecto dimension)` | Constrói o painel para a raiz da cena com o editor e a dimensão do projeto, e registra `PropiedadesEscena` como tipo editado. |
| `void showDataComponent() override` | Desenha os campos das propriedades conforme a dimensão e, quando não restam controles ativos, executa um `AjustarPropiedadesEscenaComando` com o estado anterior e o atual. |
| `Component * getComponent() override` | Retorna o componente `PropiedadesEscena` que o painel edita: o definido pelo Inspector ou, se não houver, o primeiro desse tipo do objeto. |

### [`GUI/ObjetosGUI/Grid/SettingsGrid.h`](../../FunshiEngineGL/src/GUI/ObjetosGUI/Grid/SettingsGrid.h)

#### `class SettingsGrid`

Painel do Inspetor para `Grid`: visibilidade e cor da grade infinita, com uma nota sobre sua densidade fixa.

| Função | Descrição |
|---|---|
| `explicit SettingsGrid(GameObject * gameObject)` | Constrói o painel para o objeto indicado e registra `Grid` como tipo de componente editado. |
| `void showDataComponent() override` | Desenha a caixa de seleção de visibilidade e o seletor de cor da grade e uma nota informativa. |
| `Component * getComponent() override` | Retorna o componente `Grid` que o painel edita: o definido pelo Inspector ou, se não houver, o primeiro desse tipo do objeto. |

### [`GUI/ObjetosGUI/Interface/SettingsInterface.h`](../../FunshiEngineGL/src/GUI/ObjetosGUI/Interface/SettingsInterface.h)

#### `class SettingsInterface`

Painel do Inspetor para `InterfaceComponent`: arquivo HTML da interface, âncora, deslocamento, tamanho automático ou fixo e ordem Z, com a caixa de seleção de ativo no cabeçalho e uma origem de arraste para atribuir a interface a um campo de script.

| Função | Descrição |
|---|---|
| `explicit SettingsInterface(GameObject * gameObject)` | Constrói o painel para o objeto indicado e registra `InterfaceComponent` como tipo de componente editado. |
| `void showDataComponent() override` | Desenha o campo do arquivo `.html`, a âncora, o deslocamento, o tamanho automático ou manual, o valor Z e um botão que atua como origem de arrasto `COMPONENTE_INTERFAZ` com o nome do objeto. |
| `bool tieneActivoEnCabecera() override` | Retorna `true` se o objeto tiver um `InterfaceComponent`. |
| `bool activoEnCabecera() override` | Retorna `true` se o `InterfaceComponent` existir e estiver ativo. |
| `void fijarActivoEnCabecera(bool activo) override` | Ativa ou desativa o `InterfaceComponent` editado. |
| `Component * getComponent() override` | Retorna o componente `InterfaceComponent` que o painel edita: o definido pelo Inspector ou, se não houver, o primeiro desse tipo do objeto. |

### [`GUI/ObjetosGUI/Interface/SettingsInterface.cpp`](../../FunshiEngineGL/src/GUI/ObjetosGUI/Interface/SettingsInterface.cpp)

#### Funções livres e internas

| Função | Descrição |
|---|---|
| `bool esHtml(const std::string & ruta)` | Retorna `true` se o caminho terminar em `.html`, sem diferenciar maiúsculas. |

### [`GUI/ObjetosGUI/Interfaz/SettingsCanvasUI.h`](../../FunshiEngineGL/src/GUI/ObjetosGUI/Interfaz/SettingsCanvasUI.h)

#### `class SettingsComponenteUI`

Template base dos painéis dos componentes de UI do Canvas: registra o tipo `C`, retorna seu componente e delega o desenho ao método virtual `dibujar(C&)`, que cada derivado implementa.

| Função | Descrição |
|---|---|
| `virtual void dibujar(C & componente) = 0` | Método virtual puro que desenha os campos do componente de UI recebido. |
| `explicit SettingsComponenteUI(GameObject * objeto)` | Constrói o painel para o objeto indicado e registra o tipo `C` como componente editado. |
| `Component * getComponent() override` | Retorna o componente do tipo `C` que o painel edita. |
| `void showDataComponent() override` | Se existir o componente do tipo `C`, desenha-o com `dibujar`. |

#### `class SettingsCanvas`

Painel do Inspetor para `Canvas`: modo de desenho (tela, câmera ou mundo), câmera e distância do plano, pixels por unidade, ordem, modo de escala com fator fixo ou resolução de referência e mescla, e uma origem de arraste para atribuí-lo a scripts.

| Função | Descrição |
|---|---|
| `SettingsCanvas(GameObject * objeto,EditorController * editor)` | Constrói o painel do `Canvas` e guarda o editor, usado para oferecer as câmeras da cena (pode ser `nullptr`). |
| `void dibujar(Canvas & canvas) override` | Desenha a origem de arraste `COMPONENTE_INTERFAZ`, o modo de desenho com seus campos específicos (câmera e distância, ou pixels por unidade), a ordem e o escalonamento, limitando cada valor ao seu intervalo. |
| `void editarCamara(funshi::escena::Canvas & datos)` | Desenha o combo com a câmera ativa e as câmeras da cena por nome, notificando a edição ao mudar e avisando se a câmera salva não existir. |

#### `class SettingsRectTransformUI`

Painel do Inspetor para `RectTransformUI`: predefinições de âncoras e pivô, posição, tamanho, âncoras mínima e máxima e pivô.

| Função | Descrição |
|---|---|
| `void dibujar(RectTransformUI & rect) override` | Avisa se o objeto não se encontra em um `Canvas`, desenha o combo de predefinições (nove posições ou esticar) que reescreve âncoras e pivô, e os campos de posição, tamanho, âncoras e pivô limitados a `[0, 1]`. |

#### `class SettingsImagenUI`

Painel do Inspetor para `ImagenUI`: textura, cor e bloqueio do mouse.

| Função | Descrição |
|---|---|
| `void dibujar(ImagenUI & imagen) override` | Mostra os avisos do elemento e desenha o campo de imagem, a cor RGBA e a caixa de bloqueio do mouse. |

#### `class SettingsPanelUI`

Painel do Inspetor para `PanelUI`: cor e bloqueio do mouse.

| Função | Descrição |
|---|---|
| `void dibujar(PanelUI & panel) override` | Mostra os avisos do elemento e desenha a cor RGBA e a caixa de bloqueio do mouse. |

#### `class SettingsTextoUI`

Painel do Inspetor para `TextoUI`: texto, tamanho da fonte, cor, alinhamento e quebra de linhas.

| Função | Descrição |
|---|---|
| `void dibujar(TextoUI & texto) override` | Mostra os avisos do elemento e desenha o texto multilinha, o tamanho de fonte (limitado a 4..512), a cor, o alinhamento e a caixa de quebra de linhas. |

#### `class SettingsBotonUI`

Painel do Inspetor para `BotonUI`: interatividade e cores normal, ao passar o cursor por cima e pressionado.

| Função | Descrição |
|---|---|
| `void dibujar(BotonUI & boton) override` | Mostra os avisos do elemento e desenha a caixa de interativo, as três cores de estado e uma nota de ajuda. |

#### `class SettingsGrupoUI`

Painel do Inspetor para `GrupoUI`: alfa do grupo, interatividade e bloqueio do mouse.

| Função | Descrição |
|---|---|
| `void dibujar(GrupoUI & grupo) override` | Desenha o controle deslizante de alfa do grupo (limitado a 0..1) e as caixas de interativo e bloqueio do mouse. |

#### `class SettingsDeslizadorUI`

Painel do Inspetor para `DeslizadorUI`: interatividade, mínimo, máximo, valor, passo e cores de fundo, preenchimento e alça.

| Função | Descrição |
|---|---|
| `void dibujar(DeslizadorUI & deslizador) override` | Mostra os avisos do elemento e desenha interativo, mínimo e máximo (com o máximo nunca menor que o mínimo), valor limitado ao intervalo, passo não negativo e as três cores. |

#### `class SettingsCasillaUI`

Painel do Inspetor para `CasillaUI`: estado marcado, interatividade, texto, tamanho da fonte e cores de fundo, marca e texto.

| Função | Descrição |
|---|---|
| `void dibujar(CasillaUI & casilla) override` | Mostra os avisos do elemento e desenha as caixas de marcada e interativo, o texto, o tamanho de fonte limitado e as cores de fundo, marca e texto. |

#### `class SettingsDesplegableUI`

Painel do Inspetor para `DesplegableUI`: interatividade, opções, índice selecionado, tamanho da fonte e cores de fundo, lista, destaque e texto.

| Função | Descrição |
|---|---|
| `void dibujar(DesplegableUI & desplegable) override` | Mostra os avisos do elemento e desenha interativo, as opções como texto multilinha (uma por linha, sem linhas vazias), o índice selecionado limitado às opções, o tamanho de fonte e as quatro cores. |

### [`GUI/ObjetosGUI/Interfaz/SettingsCanvasUI.cpp`](../../FunshiEngineGL/src/GUI/ObjetosGUI/Interfaz/SettingsCanvasUI.cpp)

#### Funções livres e internas

| Função | Descrição |
|---|---|
| `void avisosElemento(GameObject * objeto)` | Mostra avisos se o objeto não ficar dentro de um `Canvas` ou não tiver `RectTransformUI`. |
| `bool campoComboByte(const char * etiqueta,std::uint8_t & valor,const Texto * opciones,int cantidad)` | Desenha um combo com até 8 opções traduzidas sobre um valor de um byte. Retorna `true` se a seleção mudou. |
| `void campoFraccion2(const char * etiqueta,float * v)` | Desenha um campo de dois componentes e limita ambos os valores ao intervalo `[0, 1]` ao editá-los. |

### [`GUI/ObjetosGUI/Interfaz/SettingsInterfazGrafica.h`](../../FunshiEngineGL/src/GUI/ObjetosGUI/Interfaz/SettingsInterfazGrafica.h)

#### `class SettingsInterfazGrafica`

Painel do Inspetor para `InterfazGrafica`: ordem Z, lista de camadas Nativa, Web e Kotlin para adicionar, ordenar, ativar e configurar, edição da camada selecionada e do estado compartilhado chave-valor, com a caixa de seleção de ativa no cabeçalho.

| Função | Descrição |
|---|---|
| `explicit SettingsInterfazGrafica(GameObject * gameObject)` | Constrói o painel para o objeto indicado e registra `InterfazGrafica` como tipo de componente editado. |
| `void showDataComponent() override` | Desenha a ordem Z, a seção de camadas com suas ações e botões para adicionar camadas, a seção da camada selecionada (widgets da tela nativa, arquivo HTML e tamanho da web, ou script, classe e recarga do Kotlin) e a seção do estado compartilhado. |
| `bool tieneActivoEnCabecera() override` | Retorna `true` se o objeto tiver uma `InterfazGrafica`. |
| `bool activoEnCabecera() override` | Retorna `true` se a `InterfazGrafica` existir e estiver ativa. |
| `void fijarActivoEnCabecera(bool activo) override` | Ativa ou desativa a `InterfazGrafica` editada. |
| `Component * getComponent() override` | Retorna o componente `InterfazGrafica` que o painel edita: o definido pelo Inspector ou, se não houver, o primeiro desse tipo do objeto. |

### [`GUI/ObjetosGUI/Interfaz/SettingsInterfazGrafica.cpp`](../../FunshiEngineGL/src/GUI/ObjetosGUI/Interfaz/SettingsInterfazGrafica.cpp)

#### Funções livres e internas

| Função | Descrição |
|---|---|
| `bool terminaEn(const std::string & ruta,const char * extension)` | Retorna `true` se a extensão do caminho, em minúsculas, for igual a `extension`. |
| `bool editarTexto(const char * etiqueta,std::string & valor,char * buffer,std::size_t tamano)` | Desenha um campo de texto sobre uma string usando o buffer informado. Retorna `true` e atualiza `valor` se foi editado. |
| `int filaCapa(CapaInterfaz & capa,bool seleccionada,bool primera,bool ultima)` | Desenha a linha de uma camada com caixa de ativa, nome selecionável com tipo, id e z, e botões de subir, descer e remover. Retorna 0 se foi escolhida, 1 subir, 2 descer, 3 remover ou -1 se não houve ação. |

### [`GUI/ObjetosGUI/Light/SettingsLight.h`](../../FunshiEngineGL/src/GUI/ObjetosGUI/Light/SettingsLight.h)

#### `class SettingsLight`

Painel do Inspetor para `Light`: tipo de luz, cores difusa, ambiente e especular, ângulo de corte para luzes spot e atenuação para luzes não direcionais.

| Função | Descrição |
|---|---|
| `explicit SettingsLight(GameObject * gameObject)` | Constrói o painel para o objeto indicado e registra `Light` como tipo de componente editado. |
| `void showDataComponent() override` | Desenha o tipo de luz, as três cores, o ângulo de corte se for spot e, se não for direcional, uma seção com as atenuações constante, linear e quadrática. |
| `Component * getComponent() override` | Retorna o componente `Light` que o painel edita: o definido pelo Inspector ou, se não houver, o primeiro desse tipo do objeto. |

### [`GUI/ObjetosGUI/Material/EditorMaterialGUI.h`](../../FunshiEngineGL/src/GUI/ObjetosGUI/Material/EditorMaterialGUI.h)

#### Funções livres e internas

| Função | Descrição |
|---|---|
| `bool dibujarEditorMaterial(Material & material,int & presetAplicado,IPreviewMaterial * preview=nullptr,const std::string & clave=std::string (),const EntornoPanel * entorno=nullptr)` | Desenha o editor de um material: predefinição, cores difusa, ambiente, especular e emissão, brilho, face dupla, opacidade, modo de transparência com limiar de recorte, os quatro mapas de textura e shaders personalizados; com `preview` disponível invalida e volta a renderizar a esfera de amostra de `clave` e a mostra. Retorna `true` se o material mudou. |

### [`GUI/ObjetosGUI/Material/SettingsMaterial.h`](../../FunshiEngineGL/src/GUI/ObjetosGUI/Material/SettingsMaterial.h)

#### `class SettingsMaterial`

Painel do Inspetor para `Material`: delega a `dibujarEditorMaterial` com uma pré-visualização opcional identificada pelo id do objeto.

| Função | Descrição |
|---|---|
| `SettingsMaterial(GameObject * gameObject,IPreviewMaterial * preview=nullptr)` | Constrói o painel para o objeto indicado com a pré-visualização opcional e registra `Material` como tipo editado. |
| `~SettingsMaterial()` | Destrutor; não libera recursos próprios. |
| `void showDataComponent() override` | Desenha o editor do material do objeto com a chave de pré-visualização `material:<id>`. |
| `Component * getComponent() override` | Retorna o componente `Material` que o painel edita: o definido pelo Inspector ou, se não houver, o primeiro desse tipo do objeto. |

### [`GUI/ObjetosGUI/Materiales/SettingsMateriales.h`](../../FunshiEngineGL/src/GUI/ObjetosGUI/Materiales/SettingsMateriales.h)

#### `class SettingsMateriales`

Painel do Inspetor para `Materiales`, os materiais por região da malha: sincroniza as regiões com as submalhas do `Model`, permite adicionar e remover regiões e edita o material de cada uma com `dibujarEditorMaterial`.

| Função | Descrição |
|---|---|
| `SettingsMateriales(GameObject * gameObject,EditorController * editor,IPreviewMaterial * preview=nullptr)` | Constrói o painel com o objeto, o editor (para obter a malha do `AssetManager`) e a pré-visualização opcional, e registra `Materiales` como tipo editado. |
| `~SettingsMateriales()` | Destrutor; não libera recursos próprios. |
| `void showDataComponent() override` | Desenha uma nota, o botão que sincroniza as regiões com os nomes de material das submalhas do modelo, o campo para adicionar uma região nova com sua mensagem de resultado e uma seção por região com seu editor de material e o botão para removê-la. |
| `Component * getComponent() override` | Retorna o componente `Materiales` que o painel edita: o definido pelo Inspector ou, se não houver, o primeiro desse tipo do objeto. |

### [`GUI/ObjetosGUI/Model/SettingsModel.h`](../../FunshiEngineGL/src/GUI/ObjetosGUI/Model/SettingsModel.h)

#### `class SettingsModel`

Painel do Inspetor para `Model`: malha atribuível por arraste ou seletor do projeto, camada de desenho, prioridade de renderização, modo de impostor e as cotas da caixa delimitadora, com alterações desfazíveis.

| Função | Descrição |
|---|---|
| `void asignarRuta(const std::string & ruta)` | Atribui o caminho da malha ao `Model` como comando desfazível; ignora-o se for igual ao atual ou se o Assimp não puder ler seu formato, informando em `stderr`. |
| `explicit SettingsModel(GameObject * objeto)` | Constrói o painel obtendo o primeiro `Model` do objeto e o registra como tipo editado. |
| `void showDataComponent() override` | Desenha o campo da malha (com soltura e seletor filtrado pelos formatos do Assimp), a camada de desenho, a prioridade de renderização e o modo de impostor como comandos desfazíveis, e as dimensões e o centro da caixa delimitadora se disponível. |
| `void alFijarObjetivo() override` | Se o componente alvo definido for um `Model`, adota-o como modelo editado pelo painel. |
| `Component * getComponent() override` | Retorna o `Model` que o painel edita. |

### [`GUI/ObjetosGUI/Particulas/SettingsAnimadorEsqueletico.h`](../../FunshiEngineGL/src/GUI/ObjetosGUI/Particulas/SettingsAnimadorEsqueletico.h)

#### `class SettingsAnimadorEsqueletico`

Painel do Inspetor para `AnimadorEsqueletico`: reprodução, loop, velocidade, duração do blending, root motion, ossos ocultos, clip ativo, diagrama de estados e acesso à aba Animações.

| Função | Descrição |
|---|---|
| `explicit SettingsAnimadorEsqueletico(GameObject * gameObject)` | Constrói o painel para o objeto indicado e registra `AnimadorEsqueletico` como tipo de componente editado. |
| `void showDataComponent() override` | Desenha os controles de reprodução e os ossos ocultos; se o `Model` do objeto tiver esqueleto com clipes, oferece um combo de clipes (com dados de ossos, clipes e tempo) e, caso contrário, um texto livre. Inclui reiniciar, o diagrama de estados com seu estado ou erro e o botão que publica `AbrirEnAnimaciones`; marca o objeto como modificado ao alterar algo. |
| `Component * getComponent() override` | Retorna o componente `AnimadorEsqueletico` que o painel edita: o definido pelo Inspector ou, se não houver, o primeiro desse tipo do objeto. |

### [`GUI/ObjetosGUI/Particulas/SettingsAnimadorEsqueletico.cpp`](../../FunshiEngineGL/src/GUI/ObjetosGUI/Particulas/SettingsAnimadorEsqueletico.cpp)

#### Funções livres e internas

| Função | Descrição |
|---|---|
| `bool esGrafoJson(const std::string & ruta)` | Indica se `ruta` não é vazio e tem extensão `.json` (sem diferenciar maiúsculas), que é o formato do grafo de estados de animação. |

### [`GUI/ObjetosGUI/Particulas/SettingsAnimadorTransform.h`](../../FunshiEngineGL/src/GUI/ObjetosGUI/Particulas/SettingsAnimadorTransform.h)

#### `class SettingsAnimadorTransform`

Painel do Inspetor para `AnimadorTransform`: reprodução, loop, velocidade, clip `.anim.json` com seu tempo e reinício, diagrama de estados e acesso à aba Animações.

| Função | Descrição |
|---|---|
| `explicit SettingsAnimadorTransform(GameObject * gameObject)` | Constrói o painel para o objeto indicado e registra `AnimadorTransform` como tipo de componente editado. |
| `void showDataComponent() override` | Desenha os controles de reprodução, o campo do clipe (por soltura ou seletor, salvo como relativo), a informação do clipe com o tempo editável e reiniciar (aplicando a pose ao objeto) ou seu erro, o diagrama de estados e o botão que publica `AbrirEnAnimaciones`. |
| `Component * getComponent() override` | Retorna o componente `AnimadorTransform` que o painel edita: o definido pelo Inspector ou, se não houver, o primeiro desse tipo do objeto. |

### [`GUI/ObjetosGUI/Particulas/SettingsAnimadorTransform.cpp`](../../FunshiEngineGL/src/GUI/ObjetosGUI/Particulas/SettingsAnimadorTransform.cpp)

#### Funções livres e internas

| Função | Descrição |
|---|---|
| `bool esClipJson(const char * ruta)` | Retorna `true` se o caminho não for nulo nem vazio e sua extensão for `.json`, sem diferenciar maiúsculas. |

### [`GUI/ObjetosGUI/Particulas/SettingsEmisorParticulas.h`](../../FunshiEngineGL/src/GUI/ObjetosGUI/Particulas/SettingsEmisorParticulas.h)

#### `class SettingsEmisorParticulas`

Painel do Inspetor para `EmisorParticulas`: ativo, partículas por segundo, intervalos de vida, velocidade e tamanho, cor, direção, dispersão, gravidade, atrito, rotação, perfil de efeito JSON e textura de partícula.

| Função | Descrição |
|---|---|
| `explicit SettingsEmisorParticulas(GameObject * gameObject)` | Constrói o painel para o objeto indicado e registra `EmisorParticulas` como tipo de componente editado. |
| `void showDataComponent() override` | Desenha os parâmetros do emissor sobre `ParametrosEmisor`, o campo do perfil de efeito com seu erro ou nome carregado, e o campo da textura de partícula. |
| `Component * getComponent() override` | Retorna o componente `EmisorParticulas` que o painel edita: o definido pelo Inspector ou, se não houver, o primeiro desse tipo do objeto. |

### [`GUI/ObjetosGUI/Particulas/SettingsEmisorParticulas.cpp`](../../FunshiEngineGL/src/GUI/ObjetosGUI/Particulas/SettingsEmisorParticulas.cpp)

#### Funções livres e internas

| Função | Descrição |
|---|---|
| `bool esPerfilJson(const std::string & ruta)` | Retorna `true` se a extensão do caminho for `.json`, sem diferenciar maiúsculas. |

### [`GUI/ObjetosGUI/Particulas/SettingsSocketHueso.h`](../../FunshiEngineGL/src/GUI/ObjetosGUI/Particulas/SettingsSocketHueso.h)

#### `class SettingsSocketHueso`

Painel do Inspetor para `SocketHueso`: ativação e nome do osso ao qual se ancora.

| Função | Descrição |
|---|---|
| `explicit SettingsSocketHueso(GameObject * gameObject)` | Constrói o painel para o objeto indicado e registra `SocketHueso` como tipo de componente editado. |
| `void showDataComponent() override` | Desenha a caixa de seleção de ativo e o campo de texto do nome do osso. |
| `Component * getComponent() override` | Retorna o componente `SocketHueso` que o painel edita: o definido pelo Inspector ou, se não houver, o primeiro desse tipo do objeto. |

### [`GUI/ObjetosGUI/RigidBody/SettingsRigidBody.h`](../../FunshiEngineGL/src/GUI/ObjetosGUI/RigidBody/SettingsRigidBody.h)

#### `class SettingsRigidBody`

Painel do Inspetor para `RigidBody`: massa, gravidade e sua escala, atrito, sensor, camada de colisão, modo CCD, possibilidade de dormir e bloqueio de eixos de posição e rotação, com a caixa de seleção de ativo no cabeçalho.

| Função | Descrição |
|---|---|
| `explicit SettingsRigidBody(GameObject * objeto)` | Constrói o painel obtendo o primeiro `RigidBody` do objeto e o registra como tipo editado. |
| `void setEditor(EditorController * editor)` | Atribui o `EditorController` usado para reconstruir o corpo quando ele passa de estático a dinâmico ou vice-versa. |
| `void showDataComponent() override` | Desenha os campos do corpo rígido; se a massa cruzar entre 0 (estático) e um valor positivo, reconstrói o corpo com `refreshRigidBody`. |
| `bool tieneActivoEnCabecera() override` | Retorna `true` se o painel tiver um `RigidBody`. |
| `bool activoEnCabecera() override` | Retorna `true` se o `RigidBody` existir e estiver ativo. |
| `void fijarActivoEnCabecera(bool activo) override` | Ativa ou desativa o `RigidBody` editado. |
| `void alFijarObjetivo() override` | Se o componente alvo definido for um `RigidBody`, adota-o como corpo editado pelo painel. |
| `Component * getComponent() override` | Retorna o `RigidBody` que o painel edita. |

### [`GUI/ObjetosGUI/Script/SettingsScript.h`](../../FunshiEngineGL/src/GUI/ObjetosGUI/Script/SettingsScript.h)

#### `class SettingsScript`

Painel do Inspetor para `Script`: renomeação do componente, fonte do script (`.cpp`, `.java`, `.rs` ou `.kt`) com recompilação e edição dos campos serializados refletidos (escalares, referências, listas e grupos).

| Função | Descrição |
|---|---|
| `explicit SettingsScript(Script * script)` | Constrói o painel para o `Script` indicado e o registra como tipo editado. |
| `void iniciarEdicionNombre()` | Copia o nome atual do componente para o buffer de edição e ativa o modo de renomeação. |
| `bool estaEditandoNombre() const` | Retorna `true` se o painel estiver no modo de renomeação. |
| `void showDataComponent() override` | Desenha a renomeação se estiver ativa, o campo do código-fonte do script (ao soltá-lo ou escolhê-lo, define o caminho e adia a carga para o frame seguinte), a recompilação por clique duplo ou botão, e um editor para cada campo refletido conforme seu tipo, escrevendo as alterações na instância viva. |
| `void alFijarObjetivo() override` | Se o componente alvo definido for um `Script`, adota-o como script editado pelo painel. |
| `Component * getComponent() override` | Retorna o `Script` que o painel edita. |

### [`GUI/ObjetosGUI/Script/SettingsScriptCampos.cpp`](../../FunshiEngineGL/src/GUI/ObjetosGUI/Script/SettingsScriptCampos.cpp)

#### Funções livres e internas

| Função | Descrição |
|---|---|
| `bool campoReferencia(std::string & nombre,const char * vacio,const char * ayuda)` | Desenha um campo de referência sem rótulo com o nome salvo ou o texto de vazio e um menu para removê-la. Retorna `true` se uma referência existente foi removida. |

### [`GUI/ObjetosGUI/Script/SettingsScriptDetalle.h`](../../FunshiEngineGL/src/GUI/ObjetosGUI/Script/SettingsScriptDetalle.h)

#### Funções livres e internas

| Função | Descrição |
|---|---|
| `bool editarReferenciaObjeto(std::string & nombre)` | Desenha um campo de referência a objeto que aceita objetos arrastados da hierarquia (`ENTITY_NODE`) e salva seu nome. Retorna `true` se a referência mudou. |
| `bool editarReferenciaComponente(std::string & nombre,const std::string & tipo)` | Desenha um campo de referência a componente que aceita o arraste `COMPONENTE_INTERFAZ` quando `tipo` é `InterfaceComponent` ou `Canvas`, salvando o nome do objeto dono. Retorna `true` se mudou. |
| `bool editarScalar(ReflejoScripts::ValorCampo & valor,const ReflejoScripts::DefCampo * def=nullptr)` | Desenha sem rótulo o widget de um valor refletido de acordo com seu tipo: inteiro, float ou double (controle deslizante se `def` tiver intervalo), booleano, texto, vetor 3 ou referência a objeto. Retorna `true` se modificou `valor`. |
| `bool etiquetaElemento(int indice)` | Desenha na coluna de rótulos o índice de um elemento de lista e um botão para removê-lo, deixando o cursor na coluna do valor. Retorna `true` se remover foi clicado. |

### [`GUI/ObjetosGUI/Script/SettingsScriptGUI.cpp`](../../FunshiEngineGL/src/GUI/ObjetosGUI/Script/SettingsScriptGUI.cpp)

#### Funções livres e internas

| Função | Descrição |
|---|---|
| `bool esFuenteScript(const std::string & ruta)` | Retorna `true` se a extensão do caminho for `.cpp`, `.java`, `.rs` ou `.kt`. |
| `template<typename T,typename Editar> bool editarLista(const std::string & nombre,std::vector<T> & lista,const T & nuevo,Editar editar)` | Desenha uma lista de um campo serializado como seção com sua quantidade, uma linha por elemento editada com `editar` e um botão para removê-la, e um botão para adicionar `nuevo` ao final. Retorna `true` se a lista mudou. |
| `bool editarGrupo(const std::vector<ReflejoScripts::DefCampo> & subcampos,std::vector<ReflejoScripts::ValorCampo> & valores)` | Desenha uma linha por subcampo do grupo com seu nome e seu valor editado com `editarScalar`. Retorna `true` se algum valor mudou. |

### [`GUI/ObjetosGUI/SelectorArchivoProyecto.h`](../../FunshiEngineGL/src/GUI/ObjetosGUI/SelectorArchivoProyecto.h)

#### `class SelectorArchivoProyecto`

Popup que lista os arquivos do projeto que passam por um filtro (até `kMaximo`), com ícone, caminho relativo e campo de busca, e retorna o caminho escolhido. É usado a partir dos campos de asset dos painéis do Inspetor.

| Função | Descrição |
|---|---|
| `void abrir(const EntornoPanel & entorno,const Filtro & filtro)` | Percorre recursivamente a pasta do projeto coletando até `kMaximo` arquivos que passam pelo filtro, ordena-os por caminho relativo, calcula a posição e a largura do popup abaixo do campo atual e o abre. |
| `bool dibujar(const EntornoPanel & entorno,const std::string & actual,const Textos & textos,std::string & elegida)` | Desenha o popup se estiver aberto, com campo de busca, linha opcional "ninguno" e as entradas filtradas com seu ícone, realçando a atual. Retorna `true` no frame em que uma linha é escolhida, deixando em `elegida` o caminho absoluto ou uma string vazia. |
| `static std::string extension(const std::string & ruta)` | Retorna a extensão do caminho em minúsculas e incluindo o ponto. |

#### `struct SelectorArchivoProyecto::Textos`

Textos do popup do seletor: dica do campo de busca, mensagem quando não há arquivos e rótulo opcional da linha "nenhum" para remover o caminho.

#### `struct SelectorArchivoProyecto::Entrada`

Arquivo listado pelo seletor: caminho absoluto e caminho relativo à pasta do projeto.

#### `struct CampoArchivo`

Configuração de uma linha de arquivo do Inspetor: rótulo, texto exibido quando não há arquivo e se a lista oferece a linha para removê-lo.

#### Funções livres e internas

| Função | Descrição |
|---|---|
| `bool campoArchivo(const EntornoPanel * entorno,const CampoArchivo & campo,const std::string & actual,const SelectorArchivoProyecto::Filtro & filtro,std::string & nueva)` | Desenha uma linha de arquivo com ícone e nome, que aceita arquivos soltos a partir do explorador (`ARCHIVO_PATH`) e abre um seletor compartilhado com o botão de escolher; ignora caminhos que não passam pelo filtro. Retorna `true` se o caminho resultante em `nueva` diferir de `actual`. |

### [`GUI/ObjetosGUI/SelectorArchivoProyecto.cpp`](../../FunshiEngineGL/src/GUI/ObjetosGUI/SelectorArchivoProyecto.cpp)

#### Funções livres e internas

| Função | Descrição |
|---|---|
| `std::string minusculas(std::string texto)` | Retorna uma cópia do texto convertida em minúsculas. |

### [`GUI/ObjetosGUI/SettingsComponent.h`](../../FunshiEngineGL/src/GUI/ObjetosGUI/SettingsComponent.h)

#### `struct EntornoPanel`

Dados que o Inspetor entrega a cada painel antes de desenhá-lo: o `EditorController`, o `GameObject` inspecionado, o gerenciador de ícones e o `FileManager` do projeto.

#### `class SettingsComponent`

Classe base abstrata dos painéis do Inspetor que editam um componente. Guarda o nome do tipo, o componente alvo, o editor e o ambiente do painel; cada derivado implementa `showDataComponent` para desenhar seus campos e `getComponent` para retornar o componente editado.

| Função | Descrição |
|---|---|
| `SettingsComponent() = default` | Construtor padrão. |
| `explicit SettingsComponent(const std::string & tipo)` | Constrói o painel guardando o nome do tipo de componente que edita. |
| `virtual ~SettingsComponent() = default` | Destrutor virtual padrão. |
| `virtual void showDataComponent() = 0` | Método virtual puro que desenha com ImGui os campos do componente. |
| `virtual Component * getComponent() = 0` | Método virtual puro que retorna o componente que o painel edita. |
| `virtual bool retieneFoco() const` | Indica se, enquanto o painel permanece expandido, o objeto preserva a seleção diante de cliques na cena. A implementação base retorna `false`. |
| `virtual void alFijarObjetivo()` | Hook virtual invocado ao definir o componente alvo; a implementação base não faz nada. |
| `const std::string & getTipoComponente() const` | Retorna o nome do tipo de componente que o painel edita. |
| `void fijarObjetivo(Component * componente)` | Define o componente concreto que o painel edita e invoca `alFijarObjetivo`. |
| `Component * componenteDelPanel()` | Retorna o componente alvo definido ou, se não houver, o que `getComponent` retorna. |
| `void setMostrarVisualesDepuracion(bool mostrar)` | Ativa ou desativa a visualização de ajudas de depuração do painel. |
| `void fijarEditor(EditorController * editor)` | Atribui o `EditorController` do painel, também em seu ambiente. |
| `void fijarContexto(const EntornoPanel & contexto)` | Copia o ambiente do painel e obtém dele o editor. |
| `void setEditorEventBus(EditorEventBus * bus)` | Atribui o bus de eventos internos do editor (ponteiro não proprietário). |
| `virtual bool tieneActivoEnCabecera()` | Indica se o componente tem uma flag de ativo que o Inspetor mostra como caixa de seleção no cabeçalho da caixa. A implementação base retorna `false`. |
| `virtual bool activoEnCabecera()` | Retorna o valor da flag de ativo do cabeçalho. A implementação base retorna `true`. |
| `virtual void fijarActivoEnCabecera(bool)` | Muda a flag de ativo do cabeçalho. A implementação base não faz nada. |

### [`GUI/ObjetosGUI/SettingsObjectInterface.h`](../../FunshiEngineGL/src/GUI/ObjetosGUI/SettingsObjectInterface.h)

#### `class SettingsObjectInterface`

Janela Inspetor do editor, derivada de `GeneralUserInterface`. Mostra o nome, o id e a tag do objeto selecionado e um painel `SettingsComponent` por componente (criados conforme `CatalogoComponentes`), com menu por componente, arraste, inclusão e remoção de componentes, soltura de arquivos e edição replicada sobre vários objetos selecionados; reconcilia-se com os eventos da cena.

| Função | Descrição |
|---|---|
| `std::vector<GameObject * > otrosSeleccionados() const` | Retorna os demais objetos selecionados no editor, sem o inspecionado nem a raiz; vazio se o inspecionado for a raiz ou não fizer parte da seleção. |
| `void dibujarCabeceraMultiple(std::size_t cantidad)` | Desenha o cabeçalho do Inspector para seleção múltipla: ícone de objeto, quantidade de objetos selecionados e um texto de ajuda. |
| `void cerrarEdicionMultiple()` | Fecha a edição replicada: obtém o comando de réplica sobre os demais objetos (marcando-os como modificados e atualizando seu corpo rígido) e o agrupa com os comandos que o painel principal empilhou durante a edição em um único passo de desfazer. |
| `void agregarEnSeleccion(const DescriptorComponente & descriptor,const std::vector<GameObject * > & objetos)` | Adiciona o componente do descritor a cada objeto que o suporta, por meio de um `ComandoAgrupado` de `AgregarComponenteComando` executado no gerenciador de comandos. |
| `void quitarEnSeleccion(const std::string & clave,const std::vector<GameObject * > & objetos)` | Remove de cada objeto o componente identificado pela chave, se coincidir com o primeiro de seu tipo, por meio de um `ComandoAgrupado` de `QuitarComponenteComando`. |
| `void desvincular()` | Libera todos os painéis de componente e deixa o Inspector sem objeto nem rótulo sincronizado. |
| `void reconciliarComponentes()` | Diante de uma inclusão ou remoção de componente, incrementa o contador de reconciliações, apaga os painéis órfãos e cria os que faltam, preservando os vigentes. |
| `void purgarSettingsHuerfanos()` | Remove os painéis cujo componente não consta na lista viva do objeto ou cujo tipo não coincide com o esperado; se o objeto não tiver componentes, remove todos. |
| `void crearSettingsFaltantes()` | Percorre os descritores de `CatalogoComponentes` em ordem e cria um painel para cada componente do objeto que ainda não tem um (na raiz, apenas os de `soloRaiz`), definindo seu alvo e o barramento do editor; atualiza o contador de painéis criados. |
| `bool tieneSettingsPara(Component * componente)` | Retorna `true` se algum painel existente editar esse componente. |
| `SettingsObjectInterface(GameObject * object,bool stateGUI)` | Constrói a janela `Settings` com a visibilidade indicada, cria a lista de painéis e carrega os do objeto se ele tiver componentes. |
| `~SettingsObjectInterface()` | Cancela a inscrição no bus de eventos da cena, libera os painéis e a lista que os contém. |
| `void setEditor(EditorController * editor)` | Atribui o `EditorController` e, se já houver objeto inspecionado, cria os painéis que faltarem. |
| `DimensionProyecto dimensionProyecto() const` | Retorna a dimensão vigente do projeto (2D ou 3D) consultando o provedor injetado, ou o valor salvo (3D) se não houver provedor. |
| `void setDimensionProvider(std::function<DimensionProyecto ()> provider)` | Atribui a função que informa a dimensão do projeto, usada para filtrar os componentes oferecidos. |
| `void setMostrarVisualesDepuracion(bool mostrar)` | Ativa ou desativa a visualização de ajudas de depuração. |
| `void setAudioEngine(AudioEngine * motor)` | Atribui o motor de áudio usado pelos painéis de áudio para pré-visualizar (pode ser `nullptr`). |
| `void setEventBus(EventBus * bus)` | Altera o bus de eventos da cena: cancela a inscrição anterior e se inscreve no novo para se desvincular ao apagar o objeto inspecionado ou limpar a cena, e reconciliar os painéis diante de alterações de estrutura de componentes fora do percurso de desenho. |
| `void setEditorEventBus(EditorEventBus * bus)` | Atribui o bus de eventos internos do editor que é repassado aos painéis. |
| `void setResolutorIconos(IResolutorIconos * resolutor)` | Atribui o resolvedor de ícones de componente; com `nullptr`, os componentes são listados sem ícone. |
| `void setIconosGUI(IconosGUI * iconos)` | Atribui o gerenciador de ícones de arquivos e do objeto. |
| `void setArchivos(const FileManager * archivos)` | Atribui o `FileManager` do projeto, usado para escolher assets a partir dos painéis. |
| `void setPreviewMaterial(IPreviewMaterial * preview)` | Atribui a pré-visualização de material mostrada pelos painéis de material (pode ser `nullptr`). |
| `void loadComponents()` | Remove os painéis órfãos e cria os que faltam para o objeto inspecionado, sem contar como reconciliação. |
| `size_t reconstruccionesSettings() const` | Retorna a quantidade de reconciliações disparadas por inclusões ou remoções de componentes. |
| `size_t settingsCreados() const` | Retorna o total acumulado de painéis de componente criados. |
| `SettingsComponent * settingsEnIndice(size_t indice)` | Retorna o painel na posição indicada, ou `nullptr` se estiver fora do intervalo. |
| `void setTargetObject(GameObject * newObject)` | Altera o objeto inspecionado sem recriar a janela: libera os painéis e carrega os do novo objeto; com `nullptr`, desvincula-se. Não faz nada se for o mesmo objeto. |
| `virtual GameObject * getObjectInInspector()` | Retorna o objeto inspecionado, ou `nullptr` se não houver nenhum. |
| `void initGUI() override` | Aplica o estilo do Inspector, abre a janela ImGui com seu título e flags e empurra o ponteiro do objeto como ID. |
| `void contentGUI() override` | Desenha o conteúdo do Inspector: cabeçalho com nome, id e rótulo (ou o cabeçalho múltiplo), uma caixa por componente com ícone, caixa de ativo, menu (renomear, copiar, colar, mover, excluir) e seu painel, arraste de componentes e arquivos, e o menu de adicionar componente filtrado pelo catálogo. Aplica ao final as operações adiadas e a edição replicada. |
| `void endGUI() override` | Remove o ID do objeto, fecha a janela ImGui e restaura o estilo. |
| `void printGUI() override` | Se a janela ficar visível, executa `initGUI`, `contentGUI` e `endGUI`. |

### [`GUI/ObjetosGUI/Skybox/SelectorArchivoCubemap.h`](../../FunshiEngineGL/src/GUI/ObjetosGUI/Skybox/SelectorArchivoCubemap.h)

#### `struct SelectorArchivoCubemap::Dimensiones`

Largura e altura em pixels de uma face de cubemap; valores 0 indicam que não foi possível medir.

#### Funções livres e internas

| Função | Descrição |
|---|---|
| `inline bool esImagenCubemap(const std::string & ruta)` | Retorna `true` se o caminho tiver uma extensão de imagem admitida como face de cubemap: png, jpg, jpeg, tga, bmp, psd ou hdr. |
| `inline int carasSinAsignar(const std::string rutas[kCaras])` | Retorna quantos dos seis caminhos de faces são vazios. |
| `inline int caraConDimensionDistinta(const Dimensiones d[kCaras])` | Retorna o índice da primeira face medida cujo tamanho difere do da face +X, ou -1 se todas coincidirem ou se a +X não pôde ser medida. |

### [`GUI/ObjetosGUI/Skybox/SettingsSkybox.h`](../../FunshiEngineGL/src/GUI/ObjetosGUI/Skybox/SettingsSkybox.h)

#### `class SettingsSkybox`

Painel do Inspetor para `Skybox`: visibilidade e as seis faces do cubemap, com avisos de faces não atribuídas ou de tamanho diferente, e um botão para ir às propriedades da cena.

| Função | Descrição |
|---|---|
| `void sondearDimensiones(const std::string rutas[SelectorArchivoCubemap::kCaras])` | Mede com `StbImageLoader` apenas as faces cujo caminho mudou desde a última medição, deixando zeradas as vazias ou ilegíveis. |
| `explicit SettingsSkybox(GameObject * gameObject,EditorController * editor=nullptr)` | Constrói o painel para o objeto indicado com o editor opcional e registra `Skybox` como tipo editado. |
| `void showDataComponent() override` | Desenha a visibilidade e um campo de imagem por face (+X a -Z), avisa quantas faces faltam ou qual tem medida diferente da +X, e oferece um botão que seleciona a raiz da cena. |
| `Component * getComponent() override` | Retorna o componente `Skybox` que o painel edita: o definido pelo Inspector ou, se não houver, o primeiro desse tipo do objeto. |

### [`GUI/ObjetosGUI/Skybox/SettingsSkybox.cpp`](../../FunshiEngineGL/src/GUI/ObjetosGUI/Skybox/SettingsSkybox.cpp)

#### `struct SettingsSkybox::showDataComponent::Cara`

Estrutura local de `SettingsSkybox::showDataComponent` que associa a cada face do cubemap seu texto e os ponteiros para seu getter e setter de `Skybox`.

### [`GUI/ObjetosGUI/Sombras/SettingsSombras.h`](../../FunshiEngineGL/src/GUI/ObjetosGUI/Sombras/SettingsSombras.h)

#### `class SettingsSombras`

Painel do Inspetor para `Sombras`: projeção de sombra, resolução do mapa, viés, intensidade e raio (luz direcional) ou distância (luzes spot e pontual).

| Função | Descrição |
|---|---|
| `explicit SettingsSombras(GameObject * gameObject)` | Constrói o painel para o objeto indicado e registra `Sombras` como tipo de componente editado. |
| `void showDataComponent() override` | Desenha a caixa de seleção de projetar sombra, a resolução (256 a 4096), o viés e a intensidade; conforme o tipo da `Light` do objeto, o raio da área se for direcional ou a distância nos demais casos. |
| `Component * getComponent() override` | Retorna o componente `Sombras` que o painel edita: o definido pelo Inspector ou, se não houver, o primeiro desse tipo do objeto. |

### [`GUI/ObjetosGUI/Sprite/SettingsSpriteRenderer.h`](../../FunshiEngineGL/src/GUI/ObjetosGUI/Sprite/SettingsSpriteRenderer.h)

#### `class SettingsSpriteRenderer`

Painel do Inspetor para `SpriteRenderer`: textura atribuível por arraste ou seletor, acesso à aba Sprites, filtro de pixel, tamanho em unidades de mundo, tonalidade RGBA e região UV.

| Função | Descrição |
|---|---|
| `void asignarTextura(const std::string & ruta)` | Atribui a textura ao sprite como comando desfazível; ignora-a se for igual à atual ou se não for possível ler as dimensões da imagem. Um caminho vazio remove a textura. |
| `explicit SettingsSpriteRenderer(GameObject * objeto)` | Constrói o painel para o objeto indicado e registra `SpriteRenderer` como tipo de componente editado. |
| `void showDataComponent() override` | Desenha o campo de textura (com soltura e seletor de imagens), o botão que publica `AbrirEnEditorSprites`, a caixa de seleção de filtro por vizinho mais próximo (marcando o objeto como modificado), o tamanho, o tom e a região UV com sua ajuda. |
| `Component * getComponent() override` | Retorna o componente `SpriteRenderer` que o painel edita: o definido pelo Inspector ou, se não houver, o primeiro desse tipo do objeto. |

### [`GUI/ObjetosGUI/Terreno/SettingsTerreno.h`](../../FunshiEngineGL/src/GUI/ObjetosGUI/Terreno/SettingsTerreno.h)

#### `class SettingsTerreno`

Painel do Inspetor para `Terreno`: arquivo de dados `.ftern`, alteração de resolução, geração procedural ou plana, medidas, distância de detalhe, contraste de mescla, camadas de pintura e os pincéis de edição na cena.

| Função | Descrição |
|---|---|
| `SettingsTerreno(GameObject * objeto,EditorController * editor)` | Constrói o painel para o objeto indicado com o editor (usado para comandos, pincéis e reconstrução da colisão) e registra `Terreno` como tipo editado. |
| `Component * getComponent() override` | Retorna o componente `Terreno` que o painel edita: o definido pelo Inspector ou, se não houver, o primeiro desse tipo do objeto. |
| `void showDataComponent() override` | Desenha as seções de dados e geração e, se o terreno tiver dados, os pincéis, as medidas e as camadas; ao final mostra a última mensagem como nota ou como erro. |
| `void dibujarDatos(Terreno & terreno)` | Desenha o campo do arquivo `.ftern` (carregando-o ao escolhê-lo), o seletor de vértices e sua quantidade, o último erro e os botões de salvar ou recarregar quando houver alterações não salvas. |
| `void dibujarVertices(Terreno & terreno)` | Desenha o combo para mudar os vértices por lado com avisos de perda de detalhe ou de memória e, ao aplicar, reamostra o terreno e executa um `ResolucionTerrenoComando` com os dados anteriores e novos. |
| `void dibujarGenerar(Terreno & terreno)` | Desenha a seção de geração (tipo, resolução, tamanho, semente com sorteio e nível do plano) e, ao clicar em Gerar ou Criar plano, cria os dados no caminho de destino informando o resultado ou o erro. |
| `void dibujarMedidas(Terreno & terreno)` | Desenha o tamanho do terreno, que é aplicado ao soltar o controle, e os campos de distância de detalhe e contraste de mistura. |
| `void dibujarCapas(Terreno & terreno)` | Desenha uma seção por camada com nome, cor, textura, tamanho, mapa normal e sua intensidade, anti-repetição e remover, mais o botão de adicionar camada; adicionar ou remover é registrado como `CapasTerrenoComando` e ajusta a camada do pincel. |
| `void dibujarPinceles(Terreno & terreno)` | Marca o painel como aberto em `HerramientaTerreno` e desenha a grade de pincéis (nenhum, elevar, rebaixar, fixar, suavizar, pintar, buraco, cobrir) com raio, força, dureza, altura e a lista de camadas para pintar de acordo com o modo. |
| `std::string rutaDestino(const Terreno & terreno) const` | Retorna o caminho de dados atual do terreno ou, se não tiver, `<raíz de assets>/Terrenos/<objeto>.ftern` com um sufixo numérico se já existir. Retorna uma string vazia se não houver raiz de assets. |
| `void datosReemplazados()` | Reconstrói o corpo rígido do objeto com `refreshRigidBody` para que a colisão use os novos dados do terreno. |

### [`GUI/ObjetosGUI/Terreno/SettingsTerreno.cpp`](../../FunshiEngineGL/src/GUI/ObjetosGUI/Terreno/SettingsTerreno.cpp)

#### `struct (anônimo)::OpcionPreset`

Opção do combo de tipos de terreno: identificador do preset de geração em `FunshiEngineAssets` e texto traduzível exibido.

#### Funções livres e internas

| Função | Descrição |
|---|---|
| `void textoRol(TemaEditor::RolColor rol,const char * texto)` | Mostra o texto como campo multilinha selecionável com a cor do papel indicado (erro ou aviso). |
| `bool comboResolucion(const char * etiqueta,int & indice)` | Desenha um combo com as resoluções de terreno disponíveis (33 a 4097 vértices por lado). Retorna `true` se o índice escolhido mudou. |
| `bool esFtern(const std::string & ruta)` | Retorna `true` se a extensão do caminho for exatamente `.ftern`. |
| `bool esImagen(const std::string & ruta)` | Indica se `TiposArchivo::clasificar` reconhece `ruta` como imagem. |
| `std::string nombreArchivo(const char * nombreObjeto)` | Retorna um nome de arquivo a partir do nome do objeto (ou `Terreno` se for vazio), substituindo por `_` os caracteres que o sistema de arquivos rejeita. |

### [`GUI/ObjetosGUI/Terreno/SettingsTerrenoPinceles.cpp`](../../FunshiEngineGL/src/GUI/ObjetosGUI/Terreno/SettingsTerrenoPinceles.cpp)

#### `struct (anônimo)::BotonPincel`

Botão da grade de pincéis do terreno: texto, se seleciona um pincel ou o solta e o modo de pincel associado.

#### Funções livres e internas

| Função | Descrição |
|---|---|
| `bool filaDeslizador(const char * texto,float * valor,float minimo,float maximo,ImGuiSliderFlags banderas=0)` | Desenha uma linha com um controle deslizante de float na largura completa do valor. Retorna `true` se mudou. |

### [`GUI/ObjetosGUI/Tilemap/SettingsTilemap.h`](../../FunshiEngineGL/src/GUI/ObjetosGUI/Tilemap/SettingsTilemap.h)

#### `class SettingsTilemap`

Painel do Inspetor para `Tilemap`: atribui o tileset (a partir de JSON ou gerando-o a partir de uma imagem), administra as camadas, escolhe a ferramenta e o tile da paleta e edita a colisão por tile. Retém o foco do objeto porque a pintura é feita com cliques na cena por meio de `HerramientaTilemap`.

| Função | Descrição |
|---|---|
| `SettingsTilemap(GameObject * objeto,EditorController * editor)` | Constrói o painel para o objeto indicado com o editor (que fornece `HerramientaTilemap`) e registra `Tilemap` como tipo editado. |
| `Component * getComponent() override` | Retorna o componente `Tilemap` que o painel edita: o definido pelo Inspector ou, se não houver, o primeiro desse tipo do objeto. |
| `void showDataComponent() override` | Desenha o tileset e a imagem em espera; sem tileset válido, mostra uma nota ou o erro. Com tileset válido, marca o painel como aberto na ferramenta e desenha as seções de camadas, pintura, paleta e colisão por tile. |
| `bool retieneFoco() const override` | Retorna `true`: enquanto o painel permanece expandido, o objeto preserva a seleção diante de cliques na cena. |
| `void dibujarTileset(Tilemap * tilemap)` | Desenha o campo do tileset: uma imagem fica em espera para gerar o tileset (ajustando o tamanho do tile), um `.json` é validado antes de ser atribuído. Mostra as dimensões do tileset válido e um botão para recarregá-lo e liberar o atlas. |
| `void dibujarImagenPendiente(Tilemap * tilemap)` | Se houver uma imagem em espera, solicita a largura e a altura do tile e, ao confirmar, escreve o tileset JSON junto à imagem e o atribui; mostra o erro da última operação, se houver. |
| `void dibujarCapas(Tilemap * tilemap,HerramientaTilemap * herramienta)` | Desenha as camadas como cartões com visibilidade, colisão e botões de subir, descer e remover, o controle para adicionar uma camada do tamanho indicado e as propriedades da camada ativa (nome e sua transformação com gizmo), sincronizando a camada com a ferramenta. |
| `void dibujarHerramienta(Tilemap * tilemap,HerramientaTilemap & herramienta)` | Desenha o seletor de modo (pincel, borracha, preenchimento, retângulo) e o estado do pincel com botões para pausá-lo ou retomá-lo, desativando o gizmo de camada se estiver ativo. |
| `void dibujarPaleta(Tilemap * tilemap,HerramientaTilemap * herramienta)` | Desenha a paleta de tiles do atlas como botões de imagem (ou numerados sem atlas), marcando os que têm colisão; ao escolher um, define-o na ferramenta, retoma a pintura e troca a borracha pelo pincel. |
| `void dibujarEditorColisionTile(Tilemap * tilemap,HerramientaTilemap * herramienta)` | Edita a colisão do tile escolhido: tipo (sem colisão, caixa, retângulo ou polígono), ajuste à grade de quartos e uma vista ampliada interativa para mover o retângulo ou os vértices; ao mudar, salva-a no tileset e reconstrói o corpo rígido. |
| `void asegurarAtlas(Tilemap * tilemap)` | Carrega com stb_image a imagem do tileset como textura do backend se o caminho mudou, liberando a anterior. |
| `void liberarAtlas()` | Destrói a textura do atlas no backend ativo e esquece seu caminho. |
| `~SettingsTilemap()` | Libera a textura do atlas da paleta. |

### [`GUI/ObjetosGUI/Tilemap/SettingsTilemap.cpp`](../../FunshiEngineGL/src/GUI/ObjetosGUI/Tilemap/SettingsTilemap.cpp)

#### Funções livres e internas

| Função | Descrição |
|---|---|
| `void textoError(const char * texto)` | Mostra o texto como campo multilinha selecionável com a cor de erro do tema. |
| `bool esTilesetOImagen(const std::string & ruta)` | Retorna `true` se o caminho for um `.json` ou um arquivo classificado como imagem. |

### [`GUI/ObjetosGUI/Tilemap/SettingsTilemapColision.cpp`](../../FunshiEngineGL/src/GUI/ObjetosGUI/Tilemap/SettingsTilemapColision.cpp)

#### Funções livres e internas

| Função | Descrição |
|---|---|
| `float ajustarSnap(float v,bool snap)` | Limita o valor a `[0, 1]` e, se `snap` estiver ativo, arredonda-o para o quarto mais próximo. |
| `std::vector<PuntoColisionTile> poligonoPorDefecto()` | Retorna o polígono de colisão padrão: o quadrado unitário com vértices `(0,0)`, `(1,0)`, `(1,1)` e `(0,1)`. |

### [`GUI/ObjetosGUI/Transform/RotacionEuler.h`](../../FunshiEngineGL/src/GUI/ObjetosGUI/Transform/RotacionEuler.h)

#### Funções livres e internas

| Função | Descrição |
|---|---|
| `glm::vec3 aEuler(float anguloGrados,const glm::vec3 & eje)` | Converte uma rotação ângulo-eixo (em graus) em ângulos de Euler em graus com a convenção de `glm::eulerAngles`; um eixo ou ângulo nulo retorna `(0, 0, 0)`. |
| `void desdeEuler(const glm::vec3 & eulerGrados,float & anguloGrados,glm::vec3 & eje)` | Converte ângulos de Euler em graus em ângulo (graus, entre 0 e 180) e eixo normalizado; sem rotação deixa ângulo 0 e eixo Z. |

### [`GUI/ObjetosGUI/Transform/RotacionEuler.cpp`](../../FunshiEngineGL/src/GUI/ObjetosGUI/Transform/RotacionEuler.cpp)

#### Funções livres e internas

| Função | Descrição |
|---|---|
| `float limpiar(float v)` | Retorna 0 se o valor absoluto for menor que `1e-4`, e o valor sem alterações caso contrário. |

### [`GUI/ObjetosGUI/Transform/SettingsTransform.h`](../../FunshiEngineGL/src/GUI/ObjetosGUI/Transform/SettingsTransform.h)

#### `class SettingsTransform`

Painel do Inspetor para `Transform`: posição, rotação (em Euler em 3D ou apenas Z em 2D), escala, congelar filhos e gizmo ativo. As edições do transform próprio do objeto são registradas como um `TransformComando` por arraste e sincronizadas com a física.

| Função | Descrição |
|---|---|
| `~SettingsTransform() = default` | Destrutor padrão; libera a edição em andamento se houver. |
| `bool editaElObjeto() const` | Retorna `true` se houver editor e o transform editado for o próprio do objeto (não o de um collider ou offset), com id maior que 0. |
| `void empezarEdicion()` | Se editar o transform do objeto e não houver edição em andamento, cria um `TransformComando` que captura o estado atual como anterior. |
| `void terminarEdicion()` | Completa a edição em andamento com o estado atual do transform e a executa no gerenciador de comandos. |
| `explicit SettingsTransform(Transform * componentTransform,GameObject * ownerObject=nullptr)` | Constrói o painel para o `Transform` indicado e seu objeto dono opcional, e registra `Transform` como tipo editado. |
| `void setDimension(DimensionProyecto dimension)` | Define a dimensão do projeto, que em 2D limita a rotação ao eixo Z. |
| `void showDataComponent() override` | Desenha posição, rotação e escala; cada alteração preserva a pose global dos filhos se estiverem congelados, sincroniza o `RigidBody` e abre ou fecha a edição desfazível. Mostra a rotação em Euler sem recalculá-la enquanto não mudar externamente, e as caixas de seleção de congelar filhos e gizmo ativo. Os campos editam cópias locais e o `Transform` só é escrito com seus setters: a posição e a escala são aplicadas assim que o campo muda, antes de abrir a edição desfazível, e a rotação ao aplicar a edição. |
| `void alFijarObjetivo() override` | Se o componente alvo definido for um `Transform`, adota-o como transform editado pelo painel. |
| `Component * getComponent() override` | Retorna o `Transform` que o painel edita. |

## GUI/SceneGUI

Interfaces do editor ligadas à cena: a barra de menu superior com a barra de ferramentas, os controles de simulação e a barra de status (`SceneMenuBarInterface`), a janela de hierarquia (`SceneSelectedInterface`) com sua árvore de objetos reutilizável (`SceneObjectTree`) e o submenu para criar elementos de interface de usuário. Inclui regras puras de seleção, ícones e aninhamento da árvore que podem ser usadas sem ImGui.

### [`GUI/SceneGUI/FilasJerarquia.h`](../../FunshiEngineGL/src/GUI/SceneGUI/FilasJerarquia.h)

#### `struct FilaJerarquia`

Linha da hierarquia decidida antes de desenhar: o objeto, a linha de seu pai na mesma lista (-1 se o pai é a raiz), a profundidade, se tem filhos, se está aberta, se o filtro a força aberta e se é a linha que está sendo renomeada.

#### Funções livres e internas

| Função | Descrição |
|---|---|
| `void aplanarFilasJerarquia(ArbolEnlazado<GameObject * > * arbol,const std::set<int> & abiertos,const std::unordered_set<const GameObject * > * visibles,const std::unordered_set<const GameObject * > & conHijos,const GameObject * renombrando,std::vector<FilaJerarquia> & filas)` | Achata em pré-ordem as linhas que a hierarquia mostra: os filhos da raiz e, debaixo de cada linha aberta (por estar seu id em `abiertos` ou forçada pelo filtro), seus filhos. Com `visibles` (filtro escrito) só entram esses objetos; `nullptr` mostra todos. A linha de `renombrando` entra mesmo que o filtro não a mostre e sem seus filhos; um nó sem objeto não entra nem deixa entrar seus filhos. |

### [`GUI/SceneGUI/FilasJerarquia.cpp`](../../FunshiEngineGL/src/GUI/SceneGUI/FilasJerarquia.cpp)

#### `struct (anônimo)::Aplanador`

Percurso de `aplanarFilasJerarquia`: guarda os nós abertos, o filtro, os objetos com filhos, o objeto que está sendo renomeado e a lista de linhas que é preenchida.

| Função | Descrição |
|---|---|
| `void visitar(TNodo<GameObject * > * nodo,int padre,int profundidad)` | Adiciona a linha do nó com seu pai e profundidade e, se ficar aberta, percorre seus filhos; para no objeto que está sendo renomeado e nos que o filtro oculta. |

### [`GUI/SceneGUI/IconoObjeto.h`](../../FunshiEngineGL/src/GUI/SceneGUI/IconoObjeto.h)

#### Funções livres e internas

| Função | Descrição |
|---|---|
| `inline const char * const * tiposRepresentativos(int * cantidad)` | Retorna a lista estática de nomes de tipo de componente que fornecem seu ícone a um objeto, ordenada do mais representativo ao menos (câmera, luz, modelo, sprite, terreno etc.), e escreve sua quantidade em `cantidad` se não for nulo. |
| `template<typename Tiene> std::string tipoParaIcono(Tiene && tiene)` | Retorna o primeiro tipo de `tiposRepresentativos` para o qual `tiene(tipo)` for verdadeiro, ou uma string vazia se o objeto não tiver nenhum. |

### [`GUI/SceneGUI/JerarquiaArbol.h`](../../FunshiEngineGL/src/GUI/SceneGUI/JerarquiaArbol.h)

#### Funções livres e internas

| Função | Descrição |
|---|---|
| `inline bool esCandidatoADesanidar(const Entity * objeto,const Entity * raiz)` | Retorna `true` se o objeto tiver um pai diferente da raiz, ou seja, se movê-lo para a raiz muda seu nível na hierarquia. |

### [`GUI/SceneGUI/MenuCrearInterfaz.h`](../../FunshiEngineGL/src/GUI/SceneGUI/MenuCrearInterfaz.h)

#### `enum MenuCrearInterfaz::ElementoUI`

Elemento de interface que o submenu cria: `Canvas`, `Panel`, `Imagen`, `Texto` ou `Boton`.

#### Funções livres e internas

| Função | Descrição |
|---|---|
| `void dibujar(EditorController * editor,SceneRegistry * escena,GameObject * padreExplicito=nullptr,bool usarPadreExplicito=false)` | Desenha o submenu Interface dentro de um popup aberto e cria imediatamente o elemento escolhido, sob `padreExplicito` se `usarPadreExplicito` for verdadeiro. |
| `bool dibujarDiferido(ElementoUI & outElemento)` | Desenha o submenu Interface sem modificar a cena. Retorna `true` e escreve em `outElemento` o elemento escolhido se o usuário selecionou uma opção. |
| `GameObject * crear(EditorController * editor,SceneRegistry * escena,ElementoUI elemento,GameObject * padreExplicito=nullptr,bool usarPadreExplicito=false)` | Cria o elemento dentro do objeto selecionado (ou do pai explícito) se ele já estiver em um `Canvas`; caso contrário, cria também um `Canvas` que o contém. Um botão recebe um texto filho. A criação completa é desfeita em um passo; deixa o objeto selecionado e o retorna, ou `nullptr` se falhar. |

### [`GUI/SceneGUI/MenuCrearInterfaz.cpp`](../../FunshiEngineGL/src/GUI/SceneGUI/MenuCrearInterfaz.cpp)

#### `struct MenuCrearInterfaz::dibujarDiferido::Opcion`

Entrada local do submenu Interface: o texto localizado e o `ElementoUI` que ela cria.

#### Funções livres e internas

| Função | Descrição |
|---|---|
| `std::unique_ptr<GameObject> nuevoObjeto(SceneRegistry * escena,const std::string & nombre)` | Cria um objeto simples com o nome fornecido por meio de `GameObjectFactory`, tomando a raiz da cena para evitar nomes repetidos. |
| `void agregarRect(GameObject & objeto,float ancho,float alto)` | Adiciona ao objeto um `RectTransformUI` com a largura e a altura indicadas. |
| `void agregarRectEstirado(GameObject & objeto)` | Adiciona ao objeto um `RectTransformUI` com âncoras de 0 a 1 e tamanho 0, que ocupa o retângulo completo do pai. |
| `void agregarTexto(GameObject & objeto,const std::string & texto)` | Adiciona ao objeto um componente `TextoUI` com o texto indicado. |
| `std::unique_ptr<GameObject> armar(SceneRegistry * escena,ElementoUI elemento)` | Constrói, sem inseri-lo na cena, o objeto do elemento solicitado: um `Canvas`, ou um painel, imagem, texto ou botão com seu `RectTransformUI` de tamanho padrão e seu componente visual. |
| `GameObject * crearConComando(EditorController * editor,SceneRegistry * escena,std::unique_ptr<GameObject> objeto,GameObject * padre)` | Insere o objeto sob `padre` executando um `CrearObjetoComando` (desfazível) e retorna o objeto já presente na cena. |

### [`GUI/SceneGUI/SceneMenuBarInterface.h`](../../FunshiEngineGL/src/GUI/SceneGUI/SceneMenuBarInterface.h)

#### `class SceneMenuBarInterface`

Interface das faixas fixas do editor, derivada de `GeneralUserInterface`: a barra de menu principal (Arquivo, Editar, Objeto, Janelas, Gizmo, Android, Ajuda), a barra de ferramentas (modo do viewport, ferramenta e espaço do gizmo, simulação e espaços de trabalho) e a barra de status com o último diagnóstico. As ações são executadas por callbacks e eventos do editor; também possui o diálogo de exportação.

| Função | Descrição |
|---|---|
| `void dibujarMenus()` | Desenha a barra de menu principal (desabilitada no modo de jogo) com os menus Arquivo (cenas, exportar e janelas auxiliares), Editar, Objeto, Janelas (incluindo os painéis de mods), Gizmo, Android e Ajuda, e depois os modais de ajuda. |
| `void dibujarHerramientas()` | Desenha a barra de ferramentas fixa sob o menu: modo de viewport, ferramenta e espaço do gizmo (apenas em Cena e fora do jogo), botões de simulação e abas de espaço de trabalho; depois desenha o diálogo de exportação e o destrói quando é fechado. |
| `void dibujarBotonesSimulacion(float alto)` | Desenha centralizados os botões de simulação: Jogo e Depuração se não houver simulação, ou Pausar/Retomar, Reset e Terminar com o texto de estado se houver, e invoca a ação de simulação correspondente. |
| `void dibujarEspaciosTrabajo()` | Desenha alinhado à direita o grupo segmentado de espaços de trabalho (Cena, Animações, Sprites, Efeitos) e invoca o callback de mudança ao escolher outro. |
| `void dibujarBarraEstado()` | Desenha a barra de status inferior com o nível e a primeira linha do último diagnóstico, a quantidade de erros e avisos e os quadros por segundo; um clique nela abre o registro no Console. |
| `void abrirRegistro()` | Publica a abertura da janela Console, seleciona sua aba Registro e dá foco a ela. |
| `void dibujarMenuEditar()` | Desenha o menu Editar com desfazer, refazer, selecionar todos os objetos e excluir seleção, mostrando seus atalhos e habilitando-os de acordo com os callbacks. |
| `void dibujarMenuObjeto()` | Desenha o menu Objeto com as opções de criar um objeto simples e uma câmera. |
| `void dibujarMenuAyuda()` | Desenha o menu Ajuda e marca para abrir o modal de atalhos de teclado ou o de informações do motor. |
| `void dibujarVentanasAyuda()` | Abre e desenha fora da barra de menu os modais de ajuda: a tabela de atalhos do editor agrupada por categoria e a janela com versão, copyright e licença. |
| `std::string textoAtajo(AccionEditor accion) const` | Retorna o texto da combinação de teclas atribuída à ação no mapa de atalhos vigente, ou uma string vazia se não houver mapa ou atalho. |
| `ImTextureID icono(const char * ruta) const` | Retorna a textura do ícone no caminho relativo a `GUI-Image`, ou `ImTextureID_Invalid` se não houver ícones configurados. |
| `void publicarVentana(const char * nombre,bool abierta)` | Publica no barramento do editor um evento `VentanaEstadoCambio` para abrir ou fechar a janela indicada. |
| `SceneMenuBarInterface(bool stateGUI)` | Cria a interface `MenuBar` com a visibilidade dada, com barra de menu e sem título, recolhimento nem rolagem. |
| `void setActivador(bool * targetBool)` | Define o ponteiro para o indicador de simulação ativa consultado pelos botões de simulação. |
| `void setPausa(bool * pausada)` | Define o ponteiro para o indicador de simulação pausada. |
| `void setModoJuego(bool * modoJuego)` | Define o ponteiro para o indicador de modo de jogo, que desabilita menus e ferramentas. |
| `bool * getActivador()` | Retorna o ponteiro para o indicador de simulação ativa. |
| `void setAccionSimulacion(std::function<void (AccionSimulacion)> accion)` | Define o callback que executa as ações de simulação. |
| `void setIconosGUI(IconosGUI * iconos)` | Define o provedor de ícones da interface. |
| `void setGizmoGlobal(bool * target)` | Define o ponteiro para o indicador de espaço global do gizmo; sem ele, não são mostrados o menu Gizmo nem seu seletor. |
| `void setOperacionGizmo(std::function<OperacionGizmo ()> leer,std::function<void (OperacionGizmo)> fijar)` | Define as funções para ler e alterar a ferramenta do gizmo (mover, rotacionar, escalar). |
| `void setModoViewport(std::function<ModoViewport ()> leer,std::function<void (ModoViewport)> fijar)` | Define as funções para ler e alterar o modo do viewport (seleção ou panorâmica). |
| `void setMostrarRegistro(std::function<void ()> mostrar)` | Define a função que seleciona a aba Registro do Console. |
| `void setAccionesEditor(AccionesEditor acciones)` | Define os callbacks dos menus Editar e Objeto. |
| `void setEditorEventBus(EditorEventBus * bus)` | Define o bus de eventos do editor onde são publicadas as alterações de janelas. |
| `void setPanelEscenas(PanelEscenas * panel)` | Define o painel de cenas usado pelo menu Arquivo para criar e abrir cenas. |
| `void setDimensionProyecto(bool dosD)` | Indica se o projeto aberto é 2D. |
| `void setVentanas(const std::map<std::string,bool> & estados)` | Copia o estado aberto ou fechado de cada janela mostrada pelo menu Janelas. |
| `bool actualizarVentana(const std::string & nombre,bool abierta)` | Altera o estado aberto ou fechado de uma janela que o menu já conhece sem refazer o mapa; retorna `false` se a janela não estiver no mapa. |
| `void setPanelesMods(const std::vector<std::pair<std::string,std::string>> & paneles)` | Copia a lista de painéis fornecidos pelos mods (chave de janela e rótulo visível). |
| `const std::vector<std::pair<std::string,std::string>> & panelesMods() const noexcept` | Retorna a lista de painéis de mods (chave da janela e rótulo visível) que o menu mostra. |
| `void setProyectoActual(const std::string & proyecto)` | Define o projeto ativo e o propaga ao diálogo de exportação se existir. |
| `void setEspacioActivo(EspacioTrabajoEditor espacio)` | Define o espaço de trabalho que aparece selecionado. |
| `void setOnCambiarEspacio(std::function<void (EspacioTrabajoEditor)> cb)` | Define o callback invocado ao escolher outro espaço de trabalho. |
| `void dibujarPanelSimulacion()` | Desenha uma faixa estreita na parte superior do viewport, acima do restante da interface, apenas com os botões e o estado da simulação. |
| `const std::string & proyectoActual() const` | Retorna o nome do projeto ativo. |
| `void abrirDialogoExportacion()` | Cria o diálogo de exportação com o projeto ativo se ele não existir e o marca para ser exibido. |
| `void abrirDialogoExportacionAndroid(bool desplegarEnDispositivo)` | Cria um novo diálogo de exportação com Android selecionado (e, se solicitado, implantação ao terminar) e o marca para ser exibido. |
| `ExportDialog * dialogoExportacion() const` | Retorna o diálogo de exportação aberto, ou `nullptr` se não houver nenhum. |
| `void initGUI() override` | Empurra o identificador do ImGui desta instância. |
| `void contentGUI() override` | Desenha a barra de menu, a barra de ferramentas e a barra de status. |
| `void endGUI() override` | Retira o identificador do ImGui empilhado em `initGUI`. |
| `void printGUI() override` | Se a interface ficar visível, executa `initGUI`, `contentGUI` e `endGUI`. |

#### `enum SceneMenuBarInterface::AccionSimulacion`

Ação de simulação solicitada pelos botões: `IniciarDepuracion`, `IniciarJuego`, `Pausa`, `Reset` ou `Terminar`.

#### `struct SceneMenuBarInterface::AccionesEditor`

Callbacks dos menus Editar e Objeto: desfazer, refazer, selecionar todos os objetos, excluir a seleção, criar objeto ou câmera, suas condições de habilitação e o provedor do mapa de atalhos para exibir as teclas.

### [`GUI/SceneGUI/SceneMenuBarInterface.cpp`](../../FunshiEngineGL/src/GUI/SceneGUI/SceneMenuBarInterface.cpp)

#### Funções livres e internas

| Função | Descrição |
|---|---|
| `static const char * etiquetaVentana(const std::string & nombre)` | Retorna o nome visível localizado das janelas que são alternadas a partir do menu Janelas, ou `nullptr` para as demais. |

### [`GUI/SceneGUI/SceneObjectTree.h`](../../FunshiEngineGL/src/GUI/SceneGUI/SceneObjectTree.h)

#### `class SceneObjectTree`

Widget reutilizável que desenha a hierarquia da cena dentro da janela ativa: uma linha por `GameObject` com ícone, nome e id, abertura persistente por id, filtro de busca, seleção simples, múltipla e por intervalo, renomeação em linha, menus de contexto, diálogos modais, copiar, recortar e colar e arrastar e soltar. As modificações da árvore são aplicadas por meio de comandos desfazíveis após o percurso; inscreve-se no `EventBus` para descartar ponteiros para objetos removidos. A âncora da seleção por intervalo, a área de transferência e os objetos do diálogo Excluir são guardados como `ObjetoHandle` e resolvidos no registro ao serem usados.

| Função | Descrição |
|---|---|
| `SceneObjectTree() = default` | Construtor padrão: sem cena vinculada. |
| `~SceneObjectTree()` | Cancela a inscrição no bus de eventos. |
| `SceneObjectTree(const SceneObjectTree &) = delete` | Construtor de cópia excluído: `SceneObjectTree` não pode ser copiado. |
| `SceneObjectTree & operator =(const SceneObjectTree &) = delete` | Operador de atribuição por cópia excluído: `SceneObjectTree` não pode ser copiado. |
| `void bindScene(SceneRegistry * value,EditorController * controller,EventBus * bus,bool preservarEstado=false)` | Vincula a árvore à cena, ao editor e ao bus, reinicia seu estado (conservando os nós abertos se `preservarEstado`) e inscreve-se para limpar referências quando objetos são removidos ou a cena é esvaziada. |
| `void setIconosGUI(IconosGUI * iconos)` | Define o provedor de ícones da interface. |
| `void setNombreEscena(std::function<std::string ()> nombre)` | Define a função que fornece o nome da cena aberta para a linha da raiz. |
| `void setResolutorIconos(const CatalogoIconos * resolutor)` | Define o catálogo que resolve o ícone de cada linha conforme o componente principal do objeto. |
| `void setProveedorAtajos(std::function<const MapaAtajosEditor * ()> proveedor)` | Define a função que retorna o mapa de atalhos vigente, usado para os modificadores de seleção múltipla. |
| `void setFiltro(const char * filtro)` | Define o texto de busca; `nullptr` ou vazio mostra todos os objetos. |
| `void draw()` | Desenha a linha da cena e a árvore filtrada, resolve ao soltar o mouse a seleção simples, alternada ou por intervalo, aplica as operações adiadas, atende os atalhos, desmarca com um clique no vazio e desenha os diálogos modais. As linhas visíveis são achatadas antes de desenhar com `aplanarFilasJerarquia` e só são desenhadas as que caem na janela. |
| `bool sinResultados() const` | Retorna `true` se o último `draw` com filtro não encontrou nenhum objeto. |
| `const std::set<int> & nodosAbiertos() const` | Retorna os ids dos objetos com seu nó aberto. |
| `const std::vector<GameObject * > & ordenVisible() const` | Retorna em pré-ordem os objetos das linhas visíveis do último quadro (nós abertos e filtro), sem a linha que está sendo renomeada, mesmo que estejam fora da janela e não tenham sido desenhadas. |
| `std::size_t filasDibujadas() const` | Retorna quantas linhas de objetos o último `draw()` desenhou: as que caem na janela, a que está sendo renomeada, a do menu de contexto aberto e a que está sendo arrastada. |
| `void fijarNodosAbiertos(const std::set<int> & ids)` | Substitui os ids de nós abertos e marca que o ImGui deve sincronizar sua abertura no próximo desenho. |
| `TreeIG::RowResult drawRow(GameObject * object,bool wasOpen)` | Desenha a linha de um objeto (campo de renomeação em linha se estiver sendo editado, ou fundo, seta, ícone, nome e id), registra o clique para a seleção, abre a renomeação com clique duplo, oferece o menu de contexto e atende o arraste de objetos, arquivos e componentes, deixando as operações adiadas. Retorna o resultado da linha para o percurso. |
| `void dibujarFilas()` | Desenha as linhas achatadas com `ImGuiListClipper`. A linha que está sendo renomeada (mais alta) é desenhada à parte entre o trecho de cima e o de baixo; a do menu de contexto aberto no quadro anterior e a que está sendo arrastada são incluídas mesmo fora da janela. |
| `void dibujarFila(std::size_t indice)` | Desenha a linha `indice` com a mesma pilha de IDs e o mesmo recuo que teria dentro dos `TreeNode` abertos de seus ancestrais (para cada ancestral, seu id, o id `##fila` e um nível de recuo) e atualiza os nós abertos se o usuário clicou na seta. |
| `void dibujarFilaEscena()` | Desenha a linha da raiz com o nome da cena: seleciona-a ao clicar, oferece um menu para criar objetos, ver propriedades ou esvaziar a cena e aceita objetos soltos para movê-los para o nível superior. |
| `std::string nombreEscenaVisible() const` | Retorna o nome da cena fornecido pela função configurada ou, se for vazio, o nome do objeto raiz. |
| `void applyDeferredOperations()` | Aplica após o percurso, com comandos desfazíveis e agrupados, as operações pendentes: reparentar, aplicar um arquivo solto, clonar um componente arrastado, criar objetos ou elementos de interface, desaninhar para a raiz, esvaziar a cena, excluir e colar (duplicar e, se foi recortado, apagar os originais). |
| `void resetState(bool limpiarNodosAbiertos=true)` | Descarta os ponteiros e operações pendentes, a seleção em andamento e a área de transferência; se `limpiarNodosAbiertos`, também esquece os nós abertos. |
| `void unbind()` | Cancela a inscrição no bus de eventos, se houver. |
| `void dibujarDialogosModales()` | Desenha o diálogo ativo: mudar id (positivo, ou 0 para a raiz; com um id já usado por outro objeto o diálogo continua aberto e mostra o aviso), renomear, excluir um ou vários objetos, esvaziar a cena ou criar um prefab, e ao confirmar aplica a mudança ou deixa a operação adiada. |
| `void manejarAtajos()` | Com a janela em foco e sem campo ativo, guarda a seleção sem descendentes na área de transferência com Ctrl+C ou Ctrl+X e, com Ctrl+V, programa colá-la sob o objeto selecionado ou na raiz. |
| `static bool esDescendiente(GameObject * nodo,GameObject * ancestro)` | Retorna `true` se `ancestro` aparecer entre os pais de `nodo`. |
| `static std::vector<ObjetoHandle> handlesDe(const std::vector<GameObject * > & objetos)` | Retorna os handles dos objetos não nulos, na mesma ordem. |
| `std::vector<GameObject * > resolverObjetos(const std::vector<ObjetoHandle> & handles) const` | Retorna os objetos da cena com esses handles, na mesma ordem, omitindo os que não estão mais registrados; sem cena vinculada retorna uma lista vazia. |
| `void prepararFiltro()` | Percorre a árvore uma vez por quadro para anotar os objetos com filhos e, se houver filtro, os visíveis (os que coincidem e seus ancestrais); marca se não houve correspondências. |
| `ImTextureID iconoDe(GameObject * object) const` | Retorna o ícone do objeto de acordo com seu componente mais representativo, ou o ícone genérico de objeto se o catálogo não fornecer nenhum. |

#### `enum SceneObjectTree::DialogoTipo`

Diálogo modal ativo da árvore: `Ninguno`, `CambiarID`, `Renombrar`, `Eliminar`, `CrearPrefab` ou `VaciarEscena`.

### [`GUI/SceneGUI/SceneSelectedInterface.h`](../../FunshiEngineGL/src/GUI/SceneGUI/SceneSelectedInterface.h)

#### `class SceneSelectedInterface`

Janela de hierarquia da cena (`SelectedObjects`), derivada de `GeneralUserInterface`. Desenha uma barra com botão de criar e campo de busca e delega a árvore a `SceneObjectTree`; a seleção é lida e escrita no `EditorController`.

| Função | Descrição |
|---|---|
| `void dibujarMenuCrear()` | Desenha, se estiver aberto, o popup do botão de criar com as opções de objeto simples e câmera. |
| `SceneSelectedInterface(bool stateGUI)` | Cria a janela `SelectedObjects` com a visibilidade dada. |
| `void bindScene(SceneRegistry * value,EditorController * controller,EventBus * bus,bool preservarEstado=false)` | Vincula a janela e sua árvore à cena, ao editor e ao bus; se o estado não for preservado, limpa a seleção do editor. |
| `SceneObjectTree & arbolObjetos()` | Retorna o widget de árvore da janela. |
| `void setNombreEscena(std::function<std::string ()> nombre)` | Repassa à árvore a função que fornece o nome da cena. |
| `void setIconosGUI(IconosGUI * iconosG)` | Define o provedor de ícones na janela e em sua árvore. |
| `void setResolutorIconos(const CatalogoIconos * resolutor)` | Repassa à árvore o catálogo de ícones por componente. |
| `void setAccionesCrear(std::function<void ()> objeto,std::function<void ()> camara)` | Define os callbacks do botão de criar para um objeto simples e uma câmera. |
| `void setProveedorAtajos(std::function<const MapaAtajosEditor * ()> proveedor)` | Repassa à árvore a função que retorna o mapa de atalhos vigente. |
| `virtual ArbolEnlazado<GameObject * > * getEntitysTree()` | Retorna a árvore de objetos da cena, ou `nullptr` se não houver cena. |
| `virtual GameObject * getReturnableEntity()` | Retorna o objeto selecionado no editor, ou `nullptr`. |
| `virtual void setReturnableEntity(GameObject * object)` | Seleciona o objeto no editor. |
| `virtual ListaDE<GameObject * > * getGameObjects()` | Retorna a lista de objetos da cena, ou `nullptr` se não houver cena. |
| `void initGUI() override` | Aplica o estilo do editor, abre a janela e empurra o identificador do ImGui da instância. |
| `void contentGUI() override` | Desenha a barra com o botão de criar e o campo de busca e, em uma janela filha, a caixa com a árvore filtrada e um menu de contexto para criar um objeto simples (por meio de um comando desfazível) ou um elemento de interface na raiz. |
| `void endGUI() override` | Retira o identificador do ImGui, fecha a janela e restaura o estilo. |
| `void printGUI() override` | Se a janela ficar visível, executa `initGUI`, `contentGUI` e `endGUI`. |
| `void createGameObject(GameObject * newGameObject)` | Assume a propriedade do objeto bruto e o cria na raiz por meio da sobrecarga com `std::unique_ptr`. |
| `void createGameObject(std::unique_ptr<GameObject> object)` | Cria o objeto como filho da raiz da cena por meio do editor; não faz nada sem objeto ou sem editor. |
| `void addChildGameObject(GameObject * parent,GameObject * object)` | Assume a propriedade do objeto e o cria como filho de `parent` por meio do editor; sem pai ou sem editor, o objeto é destruído. |
| `void replaceRootGameObject(GameObject * newRoot)` | Assume a propriedade do objeto, esvazia a cena a partir do editor e o instala como nova raiz. |
| `void clearGameObjects()` | Esvazia a cena por meio do editor ou, sem editor, diretamente no registro. |
| `void refreshGameObjectView()` | Solicita à cena que regenere sua visão de objetos. |
| `bool deleteObjectByID(int id)` | Remove o objeto com esse id por meio do editor. Retorna `true` se ele foi removido. |

### [`GUI/SceneGUI/SeleccionArbol.h`](../../FunshiEngineGL/src/GUI/SceneGUI/SeleccionArbol.h)

#### Funções livres e internas

| Função | Descrição |
|---|---|
| `template<typename T> T anteriorVisible(const std::vector<T> & ordenVisible,const T & actual,const T & vacio)` | Retorna o elemento anterior a `actual` na ordem visível: `vacio` se a lista for vazia, o último se `actual` não constar nela e o primeiro se ele já for o primeiro. |
| `template<typename T> std::vector<T> todosSinRaiz(const std::vector<T> & ordenVisible,const T & raiz,const T & vacio)` | Retorna os elementos da ordem visível excluindo a raiz e os valores `vacio`. |

## GUI/SimuladorMovil

Simulação de telas de dispositivos móveis na vista de cena do editor. Define perfis de telefones e tablets com sua resolução e área segura, calcula a tela efetiva conforme a orientação e desenha o chassi do dispositivo com a textura da cena, a área segura e um indicador de toque.

### [`GUI/SimuladorMovil/PerfilDispositivoMovil.h`](../../FunshiEngineGL/src/GUI/SimuladorMovil/PerfilDispositivoMovil.h)

#### `enum OrientacionMovil`

Orientação da tela simulada do telefone: `Horizontal` ou `Vertical`.

#### `struct SafeAreaMovil`

Margens de área segura de uma tela móvel, em pixels: superior, inferior, esquerda e direita.

#### `struct PerfilDispositivoMovil`

Perfil de um dispositivo móvel simulado: identificador, nome visível, resolução na orientação horizontal, se tem notch e margens de área segura na horizontal.

#### `struct ResolucionMovil`

Resolução em pixels da tela simulada (largura e altura) para a orientação escolhida.

#### `struct RectPantallaSimulada`

Retângulo na tela onde a tela simulada é desenhada: posição, tamanho e escala aplicada em relação à resolução do dispositivo.

| Função | Descrição |
|---|---|
| `bool valida() const` | Retorna `true` se o retângulo tiver largura e altura maiores que 1 e escala positiva. |

#### Funções livres e internas

| Função | Descrição |
|---|---|
| `inline const std::array<PerfilDispositivoMovil,5> & perfilesPredefinidos()` | Retorna a tabela estática de cinco perfis de dispositivo predefinidos: telefone 16:9 HD, Google Pixel 8, Samsung Galaxy S24, telefone 18:9 e tablet 16:10. |
| `inline ResolucionMovil calcularResolucionEfectiva(const PerfilDispositivoMovil & perfil,OrientacionMovil orientacion)` | Retorna a resolução efetiva do perfil (com um mínimo de 160 pixels por lado), trocando largura e altura na orientação vertical. |
| `inline SafeAreaMovil calcularSafeAreaEfectiva(const PerfilDispositivoMovil & perfil,OrientacionMovil orientacion)` | Retorna a área segura efetiva: a do perfil na horizontal; na vertical, a margem do notch passa para a borda superior, a inferior é conservada e as laterais ficam em 0. |
| `inline RectPantallaSimulada ajustarEnContenedor(float panelX,float panelY,float panelW,float panelH,int resW,int resH,float margenBisel=24.0f)` | Calcula o retângulo centralizado onde cabe a tela de `resW` × `resH` dentro do painel, descontando `margenBisel` em cada borda e conservando a proporção (escala mínima 0.05). Retorna um retângulo vazio se a resolução não for positiva. |
| `inline bool mapearPuntoPantalla(float mouseX,float mouseY,const RectPantallaSimulada & rect,int resW,int resH,float & outX,float & outY)` | Converte a posição do mouse em coordenadas da tela simulada (em pixels do dispositivo) e as escreve em `outX` e `outY`. Retorna `false` se o retângulo não for válido ou se o ponto ficar fora dele. |

### [`GUI/SimuladorMovil/SimuladorTelefonoGUI.h`](../../FunshiEngineGL/src/GUI/SimuladorMovil/SimuladorTelefonoGUI.h)

#### `class SimuladorTelefonoGUI`

Simulador de telefone da visualização da cena do editor. Guarda se ele se encontra ativo, o perfil de dispositivo (predefinido ou personalizado), a orientação e as opções de área segura e indicador de toque; desenha a barra de controles, o chassi com a textura da cena e o indicador de toque, e expõe o retângulo da tela para mapear a entrada.

| Função | Descrição |
|---|---|
| `bool activo() const` | Retorna `true` se a visualização de telefone estiver ativa. |
| `void establecerActivo(bool a)` | Ativa ou desativa a vista de telefone. |
| `void alternar()` | Alterna a visualização de telefone entre ativa e inativa. |
| `OrientacionMovil orientacion() const` | Retorna a orientação atual da tela simulada. |
| `void alternarOrientacion()` | Alterna a orientação entre horizontal e vertical. |
| `PerfilDispositivoMovil perfilActual() const` | Retorna o perfil selecionado; se for o personalizado, constrói um com a resolução escolhida limitada a 240–3840 × 240–2160, sem notch e com margem inferior de 16. |
| `ResolucionMovil resolucionActual() const` | Retorna a resolução efetiva do perfil atual na orientação atual. |
| `SafeAreaMovil safeAreaActual() const` | Retorna a área segura efetiva do perfil atual na orientação atual. |
| `bool mostrarSafeArea() const` | Retorna `true` se o contorno da área segura é desenhado. |
| `bool simularTactil() const` | Retorna `true` se o indicador de toque é desenhado sobre a tela simulada. |
| `const RectPantallaSimulada & rectPantalla() const` | Retorna o retângulo da tela simulada calculado no último desenho. |
| `void limpiarRectPantalla()` | Restabelece para vazio o retângulo da tela simulada. |
| `float renderBarraControles(ImTextureID iconoEscritorio=ImTextureID_Invalid,ImTextureID iconoTelefono=ImTextureID_Invalid,OpcionesVistaEscena * opcionesVista=nullptr,bool mallaDisponible=true)` | Desenha a barra sobreposta da vista de cena: seletor Desktop/Telefone, modo Sombreado/Malha (se `mallaDisponible`), interruptores de grade, gizmos e estatísticas e, com o telefone ativo, seletor de dispositivo e resolução personalizada, orientação, área segura, toque e menu para iniciar o emulador Android ou o scrcpy. Retorna a altura consumida. |
| `RectPantallaSimulada dibujarMarcoYTextura(ImDrawList * drawList,ImTextureID texturaEscena,float areaX,float areaY,float areaW,float areaH)` | Desenha com `drawList` o fundo, o chassi do telefone com sombra e botões laterais, a textura da cena com a coordenada V invertida, o notch, a barra de gestos e opcionalmente a área segura. Salva e retorna o retângulo da tela simulada, vazio se a área for pequena demais. |
| `void dibujarIndicadorTactil(ImDrawList * drawList) const` | Desenha um círculo sob o cursor se ele se encontrar sobre a tela simulada, maior e realçado enquanto o botão esquerdo é mantido pressionado; não faz nada se o simulador ou a opção de toque estiverem desativados. |

## GUI/Tema

Tema visual do editor baseado no ImGui: escala da interface conforme o monitor ou a preferência do usuário, carga das fontes Noto Sans (regular, negrito e monoespaçada, com japonês mesclado) e aplicação do estilo claro ou escuro com cor de destaque. Também resolve as cores semânticas de erro, aviso, sucesso e texto atenuado usadas pelos painéis.

### [`GUI/Tema/Escala.h`](../../FunshiEngineGL/src/GUI/Tema/Escala.h)

#### Funções livres e internas

| Função | Descrição |
|---|---|
| `inline float px(float pixelesDeDiseno)` | Converte uma medida em pixels de design (pensada para uma fonte de 13 px) em pixels reais, escalando-a pelo tamanho de fonte atual do ImGui. |
| `inline ImVec2 px(float x,float y)` | Converte um par de medidas em pixels de design em um `ImVec2` em pixels reais usando `px(float)` em cada componente. |

### [`GUI/Tema/EscalaInterfaz.h`](../../FunshiEngineGL/src/GUI/Tema/EscalaInterfaz.h)

#### Funções livres e internas

| Função | Descrição |
|---|---|
| `void fijarPreferencia(float factor)` | Salva a preferência de escala escolhida em Opções: 0 significa automática (a do monitor) e qualquer outro valor é o fator escolhido; os negativos são salvos como 0. |
| `float preferencia()` | Retorna a preferência de escala salva (0 indica automática). |
| `void fijarEscalaDelMonitor(float escala)` | Salva a escala que o sistema informa para o monitor da janela; ignora valores não positivos. |
| `float vigente()` | Retorna a escala em uso: a preferência do usuário se for positiva ou, caso contrário, a do monitor, limitada a [0.5, 4]. |
| `bool tomarCambio()` | Retorna `true` se a escala vigente mudou desde a última consulta e a registra como informada; é usado para reaplicar o estilo uma única vez fora de um frame do ImGui. |

### [`GUI/Tema/FuentesEditor.h`](../../FunshiEngineGL/src/GUI/Tema/FuentesEditor.h)

#### Funções livres e internas

| Função | Descrição |
|---|---|
| `bool cargar()` | Carrega no atlas do ImGui a Noto Sans regular, negrito e monoespaçada, mesclando a cada uma a fonte japonesa, e define o tamanho base do estilo. Se a regular faltar, usa a fonte padrão do ImGui e retorna `false`; as fontes opcionais que faltam são informadas por `stderr`. |
| `ImFont * negrita()` | Retorna a fonte Noto Sans negrito ou, se não foi carregada, a fonte atual do ImGui; nunca retorna `nullptr` após `cargar`. |
| `ImFont * monoespaciada()` | Retorna a fonte Noto Sans Mono usada pelo terminal e pelo editor de código ou, se não foi carregada, a fonte atual do ImGui; nunca retorna `nullptr` após `cargar`. |

### [`GUI/Tema/FuentesEditor.cpp`](../../FunshiEngineGL/src/GUI/Tema/FuentesEditor.cpp)

#### Funções livres e internas

| Função | Descrição |
|---|---|
| `void cargarBufferJapones(const std::string & ruta)` | Lê no buffer interno o conteúdo completo do arquivo de fonte japonesa de `ruta`; se o caminho for vazio ou a leitura falhar, o buffer fica vazio. |
| `void fusionarJapones()` | Mescla a fonte japonesa armazenada em memória com a última fonte adicionada ao atlas do ImGui, sem que o atlas assuma a propriedade do buffer; não faz nada se o buffer estiver vazio. |

### [`GUI/Tema/TemaEditor.h`](../../FunshiEngineGL/src/GUI/Tema/TemaEditor.h)

#### `enum TemaEditor::RolColor`

Cores com significado que os painéis solicitam em vez de fixar um `ImVec4`: `Error`, `Aviso`, `Exito` e `Atenuado`. São resolvidas conforme o tema claro ou escuro e o modo preto e branco.

#### Funções livres e internas

| Função | Descrição |
|---|---|
| `ImVec4 acento(const Apariencia & ap)` | Retorna a cor de destaque do perfil sempre opaca; no modo preto e branco, retorna-a convertida para cinza. |
| `void aplicarEstilo(const Apariencia & ap)` | Aplica ao ImGui o estilo completo do perfil partindo do estilo de fábrica: tema claro ou escuro, papéis base personalizados, arredondamentos e espaçamentos, papéis derivados da cor de destaque (campos, cabeçalhos, bordas, links e abas do dock), dessaturação no modo preto e branco e escala vigente de tamanhos e fonte. Guarda o perfil como vigente; aplicá-lo duas vezes com o mesmo perfil produz o mesmo resultado. |
| `void reaplicarEstilo()` | Volta a aplicar o último perfil de aparência com `aplicarEstilo`, por exemplo ao alterar a escala da interface. |
| `ImVec4 color(RolColor rol,const Apariencia & ap)` | Retorna a cor do papel para o perfil indicado: a cor personalizada do perfil, se existir, ou, caso contrário, um tom predefinido escuro para tema claro ou claro para tema escuro; no modo preto e branco converte-a para cinza. Não requer um contexto do ImGui. |
| `ImVec4 color(RolColor rol)` | Retorna a cor do papel para o último perfil aplicado com `aplicarEstilo`. |
| `void texto(RolColor rol,const char * formato,...)` | Desenha texto com formato no estilo `printf` usando a cor do papel indicado, equivalente a `ImGui::TextColored`. |

### [`GUI/Tema/TemaEditor.cpp`](../../FunshiEngineGL/src/GUI/Tema/TemaEditor.cpp)

#### Funções livres e internas

| Função | Descrição |
|---|---|
| `ImVec4 conAlpha(const ImVec4 & c,float a)` | Retorna uma cópia da cor com o canal alfa substituído por `a`. |
| `ImVec4 escalar(const ImVec4 & c,float f)` | Retorna a cor com seus componentes RGB multiplicados por `f`, conservando o alfa. |
| `ImVec4 aGris(const ImVec4 & c)` | Retorna a cor convertida para cinza segundo sua luminância, conservando o alfa. |
| `ImVec4 mezclar(const ImVec4 & base,const ImVec4 & con,float t)` | Mistura linearmente o RGB de `base` em direção ao de `con` de acordo com `t` (0 retorna `base` e 1 retorna `con`) e preserva o alfa de `base`. |
| `ImVec4 aImVec4(const ColorOpcional & c)` | Converte um `ColorOpcional` em `ImVec4`, copiando seus quatro componentes RGBA. |
| `void pisar(ImGuiStyle & s,const Apariencia & ap,RolTema rol,ImGuiCol col)` | Substitui a cor `col` do estilo do ImGui pela cor do papel `rol` do perfil de aparência, somente se o usuário a personalizou. |
| `Apariencia & perfilVigente()` | Retorna uma referência ao último perfil de aparência aplicado, guardado em uma variável estática que os painéis consultam ao solicitar cores por papel. |

## GUI/Terminal

Janela Console do editor. Reúne em duas abas o registro do editor (fornecido por outra interface) e um terminal integrado que executa um shell no diretório do projeto por meio de `TerminalSession` e `TerminalEmulator`, desenha-o célula a célula com ImGui (incluindo glifos vetoriais de caixas, blocos e Braille) e traduz teclado, mouse e área de transferência em sequências xterm.

### [`GUI/Terminal/TerminalGlifos.h`](../../FunshiEngineGL/src/GUI/Terminal/TerminalGlifos.h)

#### Funções livres e internas

| Função | Descrição |
|---|---|
| `inline ImU32 colorConEscalaAlfa(ImU32 col,float factor)` | Retorna a cor com seu canal alfa multiplicado por `factor` e limitado a [0, 255]. |
| `inline bool dibujarVectorial(ImDrawList * dl,char32_t cp,ImVec2 pos,float w,float h,ImU32 col)` | Desenha na célula (`pos`, `w`, `h`) os glifos Braille (U+2800–U+28FF), elementos de bloco (U+2580–U+259F) e caracteres de caixas (U+2500–U+257F) com primitivas vetoriais alinhadas ao pixel. Retorna `false` se o código não pertencer a esses intervalos ou não for suportado, para que seja desenhado como texto. |

### [`GUI/Terminal/TerminalInterface.h`](../../FunshiEngineGL/src/GUI/Terminal/TerminalInterface.h)

#### `class TerminalInterface`

Janela Console do editor, derivada de `GeneralUserInterface`. Mostra uma aba Registro com conteúdo e barra fornecidos por callbacks e uma aba Terminal que inicia um shell no diretório do projeto, emula sua tela com `TerminalEmulator` e gerencia seleção, histórico, área de transferência, teclado e mouse.

| Função | Descrição |
|---|---|
| `explicit TerminalInterface(bool visible)` | Cria a janela com a visibilidade indicada, monta a lista de shells disponíveis (PowerShell e cmd no Windows; `$SHELL` e shells executáveis conhecidos em outros sistemas) e dimensiona o emulador para 80×24. |
| `void setDirectorioProyecto(const std::string & directorio)` | Se o diretório mudar, armazena-o, interrompe a sessão ativa e reinicia o foco, a seleção e a rolagem do histórico. |
| `void setContenidoRegistro(std::function<void ()> dibujar)` | Define a função que desenha o conteúdo da aba Registro. |
| `void setBarraRegistro(std::function<void ()> dibujar)` | Define a função que desenha os controles do registro na barra do Console. |
| `void mostrarRegistro()` | Faz com que a aba Registro fique selecionada no próximo quadro. |
| `void contentGUI() override` | Desenha a aba Terminal: barra com projeto, seletor de shell e iniciar, interromper ou fechar; ajusta colunas e linhas ao espaço, processa a saída do shell, devolve suas respostas e pinta fundos, seleção, texto, glifos e cursor. Depois atende mouse, menu de contexto e teclado. |
| `void printGUI() override` | Abre a janela se ela ficar visível, desenha o seletor de abas Registro e Terminal com a barra do registro e mostra o conteúdo da aba escolhida; sem conteúdo de registro, mostra sempre o terminal. |
| `void iniciar()` | Inicia o shell escolhido no diretório do projeto com as dimensões atuais, reinicia o emulador, o histórico e a seleção e dá o foco ao terminal. Se não houver projeto ou a sessão não iniciar, guarda o erro. |
| `void limpiarSeleccion()` | Descarta a seleção de texto e seu estado de arraste. |
| `void enviarPegadoPortapapeles()` | Envia ao shell o texto da área de transferência com as quebras de linha convertidas em retorno de carro e, se o emulador solicitar, entre marcadores de colagem entre colchetes. |
| `void copiarSeleccionAlPortapapeles() const` | Copia para a área de transferência o texto das células selecionadas, linha por linha e sem espaços finais. |
| `void procesarTecladoTerminal()` | Com o terminal em foco e sem popups abertos, captura o teclado e envia ao shell as sequências de Enter, Tab, Backspace, Escape, teclas especiais xterm, combinações Ctrl e texto UTF-8 (com prefixo ESC para Alt), e atende copiar e colar. |
| `void procesarRatonTerminal(const ImVec2 & origen,float anchoCaracter,float altoLinea,bool hovered)` | Converte a posição do mouse em célula e, se o aplicativo do terminal capturar o mouse, envia a ele cliques, arrastes, movimento e roda; caso contrário, rola o histórico com a roda e gerencia a seleção. Um clique fora remove o foco. |
| `void enviarEventoRaton(int boton,int col1,int fila1,bool presionado,bool movimiento)` | Envia ao shell um evento de mouse com botão, coluna e linha (base 1) e modificadores, no formato SGR se o emulador o solicitou ou no formato X10 se as coordenadas não excederem 223. |
| `const TerminalEmulator::Celda * celdaVisibleEn(unsigned x,unsigned y) const` | Retorna a célula visível em (`x`, `y`) levando em conta o deslocamento pelo histórico, ou `nullptr` se estiver fora do intervalo. |
| `~TerminalInterface()` | Interrompe a sessão do shell. |

### [`GUI/Terminal/TerminalInterface.cpp`](../../FunshiEngineGL/src/GUI/Terminal/TerminalInterface.cpp)

#### Funções livres e internas

| Função | Descrição |
|---|---|
| `std::string caracterUtf8(unsigned int caracter)` | Codifica um ponto de código Unicode em UTF-8; retorna uma string vazia para substitutos ou valores fora do intervalo. |
| `void resolverColoresCelda(const TerminalEmulator::Celda & c,ImU32 & fg,ImU32 & bg,bool & pintarBg)` | Calcula as cores de primeiro plano e de fundo de uma célula a partir de sua cor RGB ou da paleta de 256 (com brilho em negrito), aplica vídeo inverso e atenuação, e indica em `pintarBg` se o fundo deve ser desenhado. |
| `int codigoModificadorXterm(const ImGuiIO & io)` | Retorna o código de modificador xterm (1 + Shift·1 + Alt·2 + Ctrl·4) de acordo com as teclas pressionadas. |
| `std::string secuenciaEspecialXterm(ImGuiKey tecla,int mod,bool cursorApp)` | Retorna a sequência de escape xterm de setas, Home, End, Insert, Delete, Page Up, Page Down e F1–F12 com o modificador dado, usando o modo de cursor de aplicação se `cursorApp`; string vazia para outras teclas. |
| `bool esAsciiSimpleBatch(const std::string & texto)` | Retorna `true` se o texto for um único caractere ASCII imprimível, apto para ser agrupado em um trecho de texto. |

## GUI/Widgets

Biblioteca de controles ImGui compartilhados pelos painéis do editor. Define a paleta de cinzas derivada do tema, o estilo compacto do Inspetor, linhas de rótulo e valor (números, vetores com eixos coloridos, controles deslizantes, cores, combos, texto), caixas recolhíveis de componentes, modais padrão e controles de painéis como abas, campos de busca, grupos segmentados, linhas de listas, migalhas, cartões, menus e filtros de nível; inclui também as regras de correspondência dos campos de busca.

### [`GUI/Widgets/Busqueda.h`](../../FunshiEngineGL/src/GUI/Widgets/Busqueda.h)

#### Funções livres e internas

| Função | Descrição |
|---|---|
| `inline char minuscula(char c)` | Retorna a letra ASCII maiúscula `c` convertida em minúscula; qualquer outro byte, incluindo os de UTF-8, é retornado sem alterações. |
| `inline bool filtroVacio(const char * filtro)` | Indica se o filtro é nulo, vazio ou formado apenas por espaços e tabulações, caso em que não filtra nada. |
| `inline bool coincide(const char * texto,const char * filtro)` | Indica se `texto` contém `filtro` sem diferenciar maiúsculas ASCII e ignorando os espaços e tabulações das extremidades do filtro. Retorna `true` se o filtro estiver vazio e `false` se `texto` for nulo. |
| `inline bool coincide(const std::string & texto,const char * filtro)` | Sobrecarga de `coincide` para uma `std::string`: aplica a mesma busca sobre `texto.c_str()`. |

### [`GUI/Widgets/Widgets.h`](../../FunshiEngineGL/src/GUI/Widgets/Widgets.h)

#### `struct Widgets::Edicion`

Estado de uma edição retornado pelos controles: `cambio` (mudou neste quadro), `empezo` (o campo foi ativado) e `termino` (foi solto após mudar). Permite aos painéis agrupar um arraste em um único comando de desfazer.

| Função | Descrição |
|---|---|
| `Edicion & operator \|=(const Edicion & otra)` | Combina outra edição com esta por meio de OR lógico campo a campo e retorna `*this`. |
| `explicit operator bool() const` | Conversão explícita para `bool`: retorna `cambio`. |

#### `struct Widgets::Paleta`

Cinzas neutros do editor para janela, caixas, cabeçalhos, bordas, campos (normal, sob o cursor, ativo, borda) e botões. São derivados do tema vigente: cinzas escuros com tema escuro e claros com tema claro.

#### `struct Widgets::CampoObjeto`

Dados de um campo de referência a um asset ou objeto: nome exibido, texto para o estado vazio, detalhe para o tooltip e ícone.

#### `struct Widgets::AccionCampoObjeto`

Ações detectadas em um campo de referência: `elegir` (o botão de seleção foi pressionado) e `doble` (clique duplo sobre o campo).

#### `struct Widgets::OpcionesCaja`

Opções de uma caixa de componente: ícone, ponteiro para a caixa de seleção de ativo (`nullptr` sem caixa de seleção), se começa aberta, se é forçada a abrir neste quadro, se o fundo se estende até o final da janela e se o menu de três pontos é omitido.

#### `struct Widgets::ResultadoCaja`

Resultado de `comenzarCaja`: se a caixa ficou aberta, se o menu de três pontos foi pressionado e se a caixa de seleção de ativo mudou.

#### `struct Widgets::Segmento`

Segmento de um grupo de botões unidos: ícone, texto e tooltip opcionais.

#### `enum Widgets::Nivel`

Nível de uma mensagem para os símbolos e filtros do console: `Info`, `Aviso` ou `Error`.

#### Funções livres e internas

| Função | Descrição |
|---|---|
| `std::uint64_t contadorEdiciones()` | Retorna o contador global de edições produzidas pelos controles de `Widgets`; o Inspector o compara antes e depois de desenhar um painel para marcar o objeto como modificado. |
| `void notificarEdicion()` | Incrementa em um o contador global de edições. |
| `void fijarFuenteTitulo(ImFont * fuente)` | Registra a fonte em negrito usada pelos títulos das caixas e cartões. |
| `ImFont * fuenteNegrita()` | Retorna a fonte de títulos registrada ou, se não houver nenhuma, a fonte atual do ImGui. |
| `Paleta paleta()` | Retorna a `Paleta` correspondente ao tema atual, com valores fixos diferentes para tema escuro e claro. |
| `void comenzarEstilo()` | Empilha as cores da paleta (fundo de janela, campos, bordas, botões, separadores, controle deslizante) e as medidas compactas do Inspector, e incrementa o contador de aninhamento. Deve ser chamada antes de `ImGui::Begin` e fechada com `terminarEstilo`. |
| `void terminarEstilo()` | Desempilha as cores e medidas empilhadas por `comenzarEstilo` e decrementa o aninhamento; se não houver estilo aberto, não faz nada. |
| `ImVec4 colorBarraFija()` | Retorna a cor de fundo das faixas fixas (barra de menu e barra de status): cinza-escuro com tema escuro e cinza-claro com tema claro. |
| `float anchoModalEstandar()` | Retorna a largura padrão dos modais (460 pixels escalados). |
| `bool comenzarModal(const char * titulo,bool * abierto=nullptr,ImGuiWindowFlags flags=ImGuiWindowFlags_AlwaysAutoResize\|ImGuiWindowFlags_NoSavedSettings,const ImVec2 & tamanoInicial=ImVec2 (0.0f,0.0f))` | Abre um popup modal centralizado no viewport com o estilo do editor. Com `AlwaysAutoResize` fixa a largura (`tamanoInicial.x` ou a padrão, até 90 % do viewport) e permite ajustar apenas a altura; retorna `true` se o modal estiver aberto, e se retornar `false` já restaurou o estilo. |
| `void terminarModal()` | Fecha o popup modal e desempilha a cor de fundo e o estilo aplicados por `comenzarModal`. |
| `float ladoIconoCabecera()` | Retorna o lado dos ícones de cabeçalho das caixas: 1,4 vez o tamanho da fonte, arredondado. |
| `ImU32 colorEje(int eje)` | Retorna a cor do eixo `eje` (0 = X vermelho, 1 = Y verde, 2 = Z azul, limitado a esse intervalo); no tema em preto e branco retorna três cinzas distinguíveis. |
| `float bordeDerecho()` | Retorna a coordenada X na tela da borda direita do conteúdo disponível (a caixa aberta ou a janela). |
| `float anchoEtiqueta()` | Retorna a largura da coluna de rótulos da linha atual: 38 % da linha com um mínimo de 70 pixels escalados, sem exceder a metade da linha. |
| `void etiqueta(const char * texto)` | Desenha o rótulo de uma linha recortado com reticências, mostra o texto completo em um tooltip se não couber e deixa o cursor na mesma linha no início da coluna do valor, alinhado a um pixel inteiro. |
| `float anchoValor()` | Retorna a largura desde o cursor até a borda direita, com um mínimo de 1. |
| `Edicion campoFloat(const char * texto,float * valor,float paso=0.05f,float minimo=0.0f,float maximo=0.0f,const char * formato="%.2f")` | Desenha uma linha com rótulo e um `DragFloat` que ocupa a coluna do valor, com o passo, os limites e o formato dados, e retorna sua `Edicion`. |
| `Edicion campoVector(const char * texto,float * valores,int componentes,float paso=0.05f,float minimo=0.0f,float maximo=0.0f,const char * formato="%.2f")` | Desenha uma linha com 1 a 4 componentes float em uma única linha; cada um tem uma etiqueta colorida com a letra do eixo que também pode ser arrastada para alterar o valor. Com `texto` nulo, desenha apenas os valores a partir do cursor; retorna a `Edicion` combinada. |
| `inline Edicion campoVector3(const char * texto,float valores[3],float paso=0.05f,float minimo=0.0f,float maximo=0.0f,const char * formato="%.2f")` | Atalho de `campoVector` com três componentes (X, Y, Z). |
| `inline Edicion campoVector2(const char * texto,float valores[2],float paso=0.05f,float minimo=0.0f,float maximo=0.0f,const char * formato="%.2f")` | Atalho de `campoVector` com dois componentes (X, Y). |
| `bool casilla(const char * texto,bool * valor)` | Desenha uma linha com rótulo e uma caixa de seleção; retorna `true` se mudou e incrementa o contador de edições. |
| `bool ejesBool(const char * texto,bool * x,bool * y,bool * z)` | Desenha uma linha com três caixas X, Y e Z; retorna `true` se alguma mudou e incrementa o contador de edições. |
| `Edicion campoEntero(const char * texto,int * valor,float paso=0.1f,int minimo=0,int maximo=0)` | Desenha uma linha com rótulo e um `DragInt` com o passo e os limites dados, e retorna sua `Edicion`. |
| `Edicion campoDeslizador(const char * texto,float * valor,float minimo,float maximo,const char * formato="%.2f",int banderas=0)` | Desenha uma linha com um controle deslizante sem texto que ocupa a maior parte do valor e um campo numérico arrastável à direita, sempre limitado a `[minimo, maximo]`; retorna a `Edicion` combinada de ambos. |
| `Edicion campoDeslizadorEntero(const char * texto,int * valor,int minimo,int maximo,const char * formato="%d")` | Versão inteira de `campoDeslizador`: um `SliderInt` e um `DragInt` limitado à direita; retorna a `Edicion` combinada e notifica as edições. |
| `Edicion campoRango(const char * texto,float * minimo,float * maximo,float paso=0.05f,float limiteBajo=0.0f,float limiteAlto=0.0f,const char * formato="%.2f")` | Desenha uma linha com dois campos float, mínimo e máximo, separados por um hífen; se o máximo ficar abaixo do mínimo, iguala-o. Retorna a `Edicion` combinada. |
| `bool campoCombo(const char * texto,int * actual,const char * const * opciones,int cantidad)` | Desenha uma linha com rótulo e uma lista suspensa de `cantidad` opções; retorna `true` se a seleção mudou e incrementa o contador de edições. |
| `bool campoTexto(const char * texto,char * buffer,size_t tamano,int banderas=0)` | Desenha uma linha com rótulo e um `InputText` sobre `buffer` de `tamano` bytes com as flags dadas; retorna o resultado de `InputText` e incrementa o contador de edições se ele mudou. |
| `bool campoTextoMultilinea(const char * texto,std::string & valor,float alto=0.0f)` | Desenha uma linha com um campo de texto multilinha sobre `valor` (altura padrão de 3,5 linhas) usando um buffer temporário com 1024 bytes extras; se mudar, atualiza `valor`, notifica a edição e retorna `true`. |
| `void barraProgreso(float fraccion,const char * texto=nullptr,float ancho=-1.0f)` | Desenha uma barra de progresso arredondada com fundo de campo, preenchimento na cor de destaque conforme `fraccion` (limitada a [0, 1]), borda e texto centralizado opcional; com `ancho` menor ou igual a 0, ocupa a largura disponível. |
| `void nota(const char * formato,...)` | Desenha texto formatado no estilo `printf` em cor atenuada e com quebra de linha automática. |
| `void notaValor(const char * texto)` | Desenha texto atenuado que começa na coluna do valor e se ajusta à borda direita da caixa. |
| `void textoSeleccionable(const char * id,const std::string & texto,float ancho=-1.0f,bool fondoTransparente=true,const ImVec4 * colorTexto=nullptr)` | Desenha um `InputText` somente leitura com uma cópia de `texto`, opcionalmente sem moldura nem fundo e com cor de texto própria, e um menu de contexto que copia o texto completo para a área de transferência. |
| `void textoMultilineaSeleccionable(const char * id,const std::string & texto,const ImVec2 & tamano=ImVec2 (-1.0f,0.0f),bool fondoTransparente=false,const ImVec4 * colorTexto=nullptr,float maxAlto=240.0f)` | Desenha um campo multilinha somente leitura com rolagem e menu de contexto para copiar o texto completo. Se `tamano.y` for menor ou igual a 0, estima a altura conforme as linhas e a largura disponível, até `maxAlto`. |
| `Edicion campoColor(const char * texto,float * rgb,bool conHex=true)` | Desenha uma linha com uma amostra de cor RGB que abre um seletor ao ser pressionada e, se `conHex`, um editor hexadecimal ao lado; retorna a `Edicion` combinada. |
| `Edicion campoColor4(const char * texto,float * rgba,bool conHex=true)` | Igual a `campoColor`, mas com canal alfa: a amostra deixa ver a transparência e o seletor inclui barra de alfa. |
| `int filaBotones(const char * const * textos,int cantidad,bool deshabilitado=false)` | Desenha `cantidad` botões que dividem a largura da linha alinhados a pixels inteiros; retorna o índice do botão clicado ou -1. Com `deshabilitado`, mostra-os inativos. |
| `bool segmentado(const char * const * textos,int cantidad,int * elegido,int columnas=0,float ancho=0.0f)` | Desenha botões de opção única distribuídos em `columnas` (todos em uma linha se for 0) sobre `ancho` ou a largura da linha, destacando o escolhido; retorna `true` no quadro em que um é pressionado e armazena seu índice em `elegido`. |
| `AccionCampoObjeto campoObjeto(const char * texto,const CampoObjeto & campo)` | Desenha uma linha com um campo rebaixado que mostra o ícone e o nome da referência (ou o texto vazio em cinza) e um botão com símbolo de seleção à direita. Deixa o campo como último item para aceitar arrastar e soltar e retorna as ações detectadas. |
| `bool seccion(const char * titulo,bool abiertaPorDefecto=false)` | Abre um subgrupo recolhível (`TreeNodeEx`) sem fundo nem borda que ocupa a largura disponível; retorna `true` se estiver aberto, caso em que é fechado com `terminarSeccion`. |
| `void terminarSeccion()` | Fecha o subgrupo aberto por `seccion` com `TreePop`. |
| `bool botonAncho(const char * texto)` | Desenha um botão centralizado de no mínimo 160 pixels escalados ou 60 % da largura disponível; retorna `true` ao ser pressionado. |
| `void bloqueIcono(ImTextureID icono)` | Desenha um bloco quadrado com a altura de duas linhas, fundo de cabeçalho e o ícone centralizado, e deixa o cursor à sua direita na primeira linha. |
| `ResultadoCaja comenzarCaja(const char * titulo,const char * id,const OpcionesCaja & opciones={})` | Abre uma caixa de componente: desenha o cabeçalho com seta, ícone, caixa de seleção opcional, título em negrito e menu, alterna o estado recolhido ao ser clicada e, se estiver aberta, aplica recuo e limita a região de trabalho. Deixa o cabeçalho como último item e empilha o estado (até 8 caixas aninhadas); sempre é fechada com `terminarCaja`. |
| `void terminarCaja()` | Fecha a última caixa aberta: restaura a indentação e a região de trabalho, desenha no canal de fundo o corpo e a borda com a altura final, mescla os canais e deixa o cursor abaixo da caixa. |
| `void comenzarEstiloPestanas()` | Empilha as cores e medidas das abas das janelas acopladas, sobrescreve as cores de aba salvas em cada janela acoplada e oculta o botão de menu de janela e o X de fechamento da aba selecionada até que o mouse passe por cima. |
| `void terminarEstiloPestanas()` | Desempilha as cores e medidas das abas e restaura a posição salva do botão de menu de janela e a largura mínima salva do X de fechar. |
| `int banderasNodosDock()` | Retorna as flags de nó do DockSpace que acompanham o estilo de abas: sem botão de menu da janela e sem botão de fechar. |
| `void comenzarBarraPanel()` | Desenha uma faixa cinza de borda a borda na parte superior da janela atual com uma linha inferior e centraliza verticalmente o cursor nela para os controles da barra. |
| `void terminarBarraPanel()` | Posiciona o cursor abaixo da faixa da barra de painel com uma margem adicional. |
| `bool campoBuscar(const char * id,char * buffer,size_t tamano,float ancho=0.0f,const char * pista=nullptr)` | Desenha um campo de busca com dica em cinza e uma lupa desenhada à esquerda; com `ancho` menor ou igual a 0, ocupa o restante da linha. Retorna `true` se o texto mudou. |
| `bool botonMas(const char * id,const char * ayuda=nullptr)` | Desenha um botão com um sinal "+" e uma seta para baixo que indica que abre um menu, com tooltip opcional; retorna `true` ao ser pressionado. |
| `bool botonIcono(const char * id,ImTextureID icono,const char * ayuda=nullptr)` | Desenha um botão quadrado com a altura de uma linha, o ícone centralizado e tooltip opcional; retorna `true` ao ser pressionado. |
| `bool grupoSegmentado(const char * id,const Segmento * segmentos,int cantidad,int * elegido)` | Desenha um grupo de segmentos de opção única destacando o escolhido; retorna `true` ao pressionar um diferente do atual e guarda seu índice em `elegido`. |
| `float anchoGrupo(const Segmento * segmentos,int cantidad)` | Retorna a largura total ocupada por um grupo de segmentos, incluindo a separação de um pixel entre eles. |
| `int grupoInterruptores(const char * id,const Segmento * segmentos,int cantidad,const bool * activos)` | Desenha um grupo de segmentos que funcionam como interruptores independentes, destacados de acordo com `activos`; retorna o índice do pressionado ou -1. |
| `float altoFila()` | Retorna a altura comum das linhas das listas: a altura de linha mais 6 pixels escalados, arredondada. |
| `void fondoFila(const ImVec2 & minimo,const ImVec2 & maximo,bool seleccionada,bool encima)` | Desenha o fundo de uma linha de lista: destaque suave com marca esquerda se estiver selecionada, ou cinza de realce se o cursor estiver por cima. |
| `void contenidoFila(const ImVec2 & inicio,float alto,ImTextureID icono,const char * texto,const char * extra,float derecha)` | Desenha o conteúdo de uma linha de lista: ícone pequeno, texto recortado com reticências e, opcionalmente, um dado em cinza alinhado a `derecha`. |
| `int migas(const char * id,const char * const * partes,int cantidad,ImTextureID icono,float ancho)` | Desenha um caminho como breadcrumbs dentro de uma caixa rebaixada com um ícone no início e setas entre as partes; a última parte fica na cor normal e as anteriores em cinza e podem ser pressionadas. Retorna o índice da parte pressionada ou -1. |
| `void tarjeta(const ImVec2 & minimo,const ImVec2 & maximo,ImTextureID icono,const char * nombre,const char * tipo,bool seleccionada,bool encima,bool abierto=false,bool activo=false)` | Desenha um cartão do painel Conteúdo com área de ícone, nome e tipo em cinza; destaca a borda se estiver selecionado ou ativo e mostra uma marca superior e um ponto se o arquivo estiver aberto no editor. Apenas desenha, sem criar itens interativos. |
| `void comenzarEstiloMenus()` | Empilha o estilo dos menus suspensos: bordas arredondadas, margens, fundo e bordas cinza e cabeçalhos cinza para a opção aberta. |
| `void terminarEstiloMenus()` | Desempilha as cores e medidas empilhadas por `comenzarEstiloMenus`. |
| `bool opcionMenu(const char * texto,ImTextureID icono=ImTextureID_Invalid,const char * atajo=nullptr,bool marcada=false,bool habilitada=true)` | Desenha uma opção de menu com ícone ou marca de verificação, texto e atalho em uma pílula cinza à direita, e a mostra atenuada se estiver desabilitada. Retorna `true` ao escolhê-la estando habilitada. |
| `bool botonPrincipal(const char * texto,const ImVec2 & tamano)` | Desenha um botão com fundo na cor de destaque e texto branco; com largura 0, ocupa toda a largura disponível. Retorna `true` ao ser pressionado. |
| `bool filaMenu(const char * id,ImTextureID icono,const char * titulo,const char * descripcion)` | Desenha uma linha grande do menu inicial em largura completa com ícone, título, descrição em cinza e uma seta à direita; retorna `true` ao ser clicada. |
| `bool tarjetaOpcion(const char * id,const ImVec2 & tamano,const char * titulo,const char * texto,bool elegida,ImTextureID imagen=ImTextureID_Invalid)` | Desenha um cartão de seleção com área de imagem na metade superior, título em negrito e texto ajustado; o escolhido leva borda de destaque e uma marca de verificação. Retorna `true` ao ser pressionado. |
| `ImU32 colorNivel(Nivel nivel)` | Retorna a cor do símbolo de nível: azul-acinzentado para informação, âmbar para avisos e vermelho para erros. |
| `void simboloNivel(ImDrawList * lista,const ImVec2 & centro,Nivel nivel,float radio)` | Desenha em `lista` um círculo da cor do nível com sua letra (`i`, `!` ou `x`) centralizada. |
| `ImU32 colorTextoNivel(Nivel nivel)` | Retorna a cor de texto de uma mensagem de acordo com seu nível: tons avermelhados para erros, âmbar para avisos (diferentes no tema escuro e no claro) e a cor normal para informação. |
| `int filtrosNivel(const char * id,const int * cantidades,const bool * activos)` | Desenha três botões colados (informação, avisos e erros) com seu símbolo e a quantidade de `cantidades`, esmaecendo os inativos; retorna o índice do clicado ou -1. |
| `void insigniaCantidad(ImDrawList * lista,float derecha,float centroY,int cantidad)` | Desenha em `lista` um selo arredondado com o número `cantidad`, alinhado à direita em `derecha` e centralizado verticalmente em `centroY`. |

### [`GUI/Widgets/Widgets.cpp`](../../FunshiEngineGL/src/GUI/Widgets/Widgets.cpp)

#### `struct Widgets::(anônimo)::Colores`

Cores já convertidas para `ImU32` usadas pelas caixas de componentes: corpo, cabeçalho, cabeçalho sob o cursor, borda, texto e texto atenuado.

#### `struct Widgets::(anônimo)::EstadoCaja`

Estado de uma caixa aberta na pilha de caixas: divisor da lista de desenho em dois canais (conteúdo e fundo), posição inicial, borda direita, fim do cabeçalho, se ela se encontra aberta ou se estende até embaixo e os limites da região de trabalho que são restaurados ao fechá-la.

#### `struct Widgets::comenzarEstilo::Par`

Par local de `comenzarEstilo` que associa um papel de cor do ImGui à cor da paleta empilhada para ele.

#### Funções livres e internas

| Função | Descrição |
|---|---|
| `ImVec4 gris(float v)` | Retorna um `ImVec4` cinza opaco com os três canais iguais a `v`. |
| `bool temaOscuro()` | Indica se o tema vigente é escuro, ou seja, se a luminância da cor de texto do ImGui ultrapassa 0,5. |
| `Colores colores()` | Constrói as `Colores` das caixas a partir da `Paleta` atual e das cores de texto do estilo do ImGui. |
| `bool temaEnGrises()` | Indica se o tema é preto e branco, verificando se os canais da cor `CheckMark` são praticamente iguais. |
| `float redondeo()` | Retorna o raio de arredondamento das caixas (4 pixels escalados). |
| `float margenCaja()` | Retorna a margem lateral interna das caixas (8 pixels escalados). |
| `float margenArribaCaja()` | Retorna a margem entre o cabeçalho e o conteúdo de uma caixa (5 pixels escalados). |
| `Edicion edicionDeArrastre(ImGuiID id,bool cambio)` | Constrói a `Edicion` de um controle que não é um campo do ImGui (as fichas de eixo): marca a mudança no armazenamento de estado com `id`, incrementa o contador global de edições e reporta `termino` ao ser desativado se houve alterações durante o arraste. |
| `Edicion edicionDelItem(bool cambio)` | Constrói a `Edicion` do último item do ImGui: incrementa o contador global se houve `cambio` e obtém `empezo` de `IsItemActivated` e `termino` de `IsItemDeactivatedAfterEdit`. |

### [`GUI/Widgets/WidgetsModales.cpp`](../../FunshiEngineGL/src/GUI/Widgets/WidgetsModales.cpp)

#### Funções livres e internas

| Função | Descrição |
|---|---|
| `bool esTemaOscuro()` | Indica se o tema vigente é escuro de acordo com a luminância da cor de texto do ImGui. |
| `Edicion edicionControl(bool cambio)` | Constrói a `Edicion` do último item do ImGui e chama `notificarEdicion` se houve mudança. |

### [`GUI/Widgets/WidgetsPanel.cpp`](../../FunshiEngineGL/src/GUI/Widgets/WidgetsPanel.cpp)

#### `struct Widgets::(anônimo)::EstiloGuardado`

Valores do estilo global que `comenzarEstiloPestanas` modifica fora da pilha do ImGui (posição do botão de menu da janela e largura mínima do X de fechar) e que `terminarEstiloPestanas` restaura.

#### Funções livres e internas

| Função | Descrição |
|---|---|
| `ImVec4 gris(float v,float a=1.0f)` | Retorna um `ImVec4` cinza com os três canais iguais a `v` e opacidade `a`. |
| `ImVec4 acento(float alfa)` | Retorna a cor de destaque do tema (a de `CheckMark`) com a opacidade `alfa`. |
| `ImU32 u32(const ImVec4 & c)` | Converte um `ImVec4` em `ImU32` aplicando o alfa global do estilo. |
| `float redondeoControl()` | Retorna o raio de arredondamento dos controles dos painéis (3 pixels escalados). |
| `float anchoSegmento(const Segmento & s)` | Calcula a largura de um segmento conforme seu texto e ícone e o preenchimento do quadro; um segmento sem texto tem no mínimo a altura da linha mais 6 pixels escalados. |
| `template<typename Activo> int dibujarSegmentos(const char * id,const Segmento * segmentos,int cantidad,Activo && activo)` | Desenha uma linha de segmentos colados com botões invisíveis, fundo de destaque para os que `activo(i)` marca, ícone, texto, tooltip e borda comum; retorna o índice do segmento clicado ou -1. |
