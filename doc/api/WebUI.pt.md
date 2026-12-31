# Referência da API — WebUI

[Español](WebUI.md) · [English](WebUI.en.md) · **Português** · [Русский](WebUI.ru.md) · [Deutsch](WebUI.de.md) · [日本語](WebUI.ja.md)

Subsistema de interfaces HTML embutidas no jogo. `WebUIRuntime` despacha para um `IWebUIBackend` (CEF, WebView do Android ou nulo), `VistasWebUI` gerencia o ciclo de vida das vistas da cena e `EstadoInterfaces` troca estado e saída JSON com as páginas.

Cada arquivo de `FunshiEngineGL/src/` aparece com suas classes, structs, uniões e enums; abaixo de cada tipo, uma tabela com todas as suas funções membro. As funções que não pertencem a um tipo (livres, de um namespace ou internas do arquivo) são listadas no final de cada arquivo.

## [`WebUI/BackendAndroidWebView.h`](../../FunshiEngineGL/src/WebUI/BackendAndroidWebView.h)

### `class BackendAndroidWebView`

Implementação de `IWebUIBackend` para Android sobre o `android.webkit.WebView` do sistema, por meio de uma ponte JNI com a activity; o WebView é exibido como sobreposição nativa, sem textura de OpenGL. Guarda por vista o caminho, o último estado entregue, a saída recebida do JavaScript e o tamanho; também compila no desktop com a ponte simulada.

| Função | Descrição |
|---|---|
| `const char * nombre() const override` | Retorna o nome do backend: `android_webview`. |
| `int ejecutarSubproceso(int argc,char ** argv) override` | Retorna -1: o WebView do Android não relança subprocessos. |
| `bool inicializar(int argc,char ** argv) override` | Marca o backend como inicializado e retorna `true`. |
| `void bombear() override` | Não faz nada: as mensagens do WebView são processadas pelo loop principal do Android. |
| `bool cargar(VistaWebUI & vista,const std::string & rutaHtml,int ancho,int alto,std::string & error) override` | Registra uma nova vista com um handle interno, o caminho do HTML e o tamanho, e deixa a `VistaWebUI` carregada. Retorna `false` com o motivo em `error` se o caminho for vazio ou se o tamanho não for positivo. |
| `void redimensionar(VistaWebUI & vista,int ancho,int alto) override` | Atualiza o tamanho salvo da visão e o da `VistaWebUI`; ignora tamanhos não positivos ou visões desconhecidas. |
| `void actualizar(VistaWebUI & vista,float deltaTime) override` | Não faz nada. |
| `void establecerEstado(VistaWebUI & vista,const std::string & jsonEstado) override` | Salva o JSON de estado como último estado entregue à vista. |
| `std::string leerSalida(VistaWebUI & vista) override` | Retorna e esvazia a saída recebida do JavaScript para a visão, ou string vazia se não houver ou se a visão não existir. |
| `std::uint64_t render(VistaWebUI & vista) override` | Retorna o handle de textura que a vista já tiver, sem enviar nada: o WebView é desenhado como sobreposição nativa. |
| `void ratonMover(VistaWebUI & vista,int x,int y) override` | Não faz nada: a entrada é recebida pelo WebView nativo. |
| `void ratonBoton(VistaWebUI & vista,BotonRatonWebUI boton,bool abajo) override` | Não faz nada: a entrada é recebida pelo WebView nativo. |
| `void ratonRueda(VistaWebUI & vista,float delta) override` | Não faz nada: a entrada é recebida pelo WebView nativo. |
| `void tecla(VistaWebUI & vista,int codigo,bool abajo,bool repetir) override` | Não faz nada: a entrada é recebida pelo WebView nativo. |
| `void foco(VistaWebUI & vista,bool activo) override` | Não faz nada. |
| `void descargar(VistaWebUI & vista) override` | Remove o estado interno da vista e a reinicia para uma `VistaWebUI` vazia. |
| `void apagar() override` | Remove todas as vistas registradas e marca o backend como não inicializado. |
| `void registrarSalidaDesdeJni(void * handleInterno,const std::string & json)` | Armazena o JSON de `FunshiUI.salida` recebido via JNI como saída da vista com esse handle interno, se existir. |

### `struct BackendAndroidWebView::EstadoVista`

Estado interno de uma vista do WebView do Android: caminho do HTML, último estado JSON entregue, saída JSON recebida e tamanho.

## [`WebUI/BackendCef.h`](../../FunshiEngineGL/src/WebUI/BackendCef.h)

### `class BackendCefWebUI`

Implementação de `IWebUIBackend` sobre CEF (Chromium Embedded Framework) com navegadores fora da tela: cada vista recebe seu quadro BGRA, que é convertido para RGBA e enviado a uma textura do backend gráfico. O loop de mensagens do CEF é bombeado a partir da thread principal, o estado e a saída são trocados com `window.FunshiUI` por meio de JavaScript, e os cabeçalhos do CEF ficam ocultos por trás de um pimpl.

| Função | Descrição |
|---|---|
| `BackendCefWebUI()` | Cria o backend sem estado interno. |
| `int ejecutarSubproceso(int argc,char ** argv) override` | Executa `CefExecuteProcess` com os argumentos do processo. Retorna o código de saída se este processo for um subprocesso do CEF, ou -1 se for o processo principal. |
| `bool inicializar(int argc,char ** argv) override` | Inicializa o CEF uma vez por processo com renderização fora da tela, bomba de mensagens externa, sem sandbox e log apenas de erros. Retorna `true` se já estava ou ficou inicializado e `false` se `CefInitialize` falhou. |
| `void bombear() override` | Processa o trabalho enfileirado do loop de mensagens do CEF com `CefDoMessageLoopWork` se o CEF tiver sido inicializado. |
| `const char * nombre() const override` | Retorna o nome do backend: `cef`. |
| `bool cargar(VistaWebUI & vista,const std::string & rutaHtml,int ancho,int alto,std::string & error) override` | Cria o estado interno e o cliente da vista e abre um navegador fora da tela a 60 quadros por segundo com a URL `file://` do HTML, deixando a vista carregada sem textura. Retorna `false` com o motivo em `error` se o CEF não tiver sido inicializado, se o caminho for vazio ou se não foi possível criar o navegador. |
| `void redimensionar(VistaWebUI & vista,int ancho,int alto) override` | Atualiza o tamanho interno (mínimo 1) e o da visão e notifica o navegador de que o tamanho mudou. |
| `void actualizar(VistaWebUI & vista,float deltaTime) override` | Executa no frame principal um JavaScript que escreve no console, com um prefixo sentinela, `FunshiUI.salida` serializado, para que o cliente o capture como saída da vista. |
| `void establecerEstado(VistaWebUI & vista,const std::string & jsonEstado) override` | Executa na página `FunshiUI.actualizar(estado)` com o JSON recebido, se a função existir; ignora estados vazios ou vistas sem navegador. |
| `std::string leerSalida(VistaWebUI & vista) override` | Retorna a última saída capturada da página, ou string vazia se a visão não for deste backend. |
| `std::uint64_t render(VistaWebUI & vista) override` | Se houver um quadro pintado, converte-o de BGRA para RGBA e cria ou atualiza a textura 2D no backend gráfico ativo, atualizando a textura e o descritor do ImGui da vista. Retorna o handle da textura, ou 0 se ainda não houver. |
| `void ratonMover(VistaWebUI & vista,int x,int y) override` | Guarda a posição do mouse e envia ao navegador um evento de movimento. |
| `void ratonBoton(VistaWebUI & vista,BotonRatonWebUI boton,bool abajo) override` | Envia ao navegador o pressionamento ou a liberação do botão indicado na última posição do mouse. |
| `void ratonRueda(VistaWebUI & vista,float delta) override` | Envia ao navegador uma rolagem vertical da roda de cerca de 53 pixels por unidade de `delta` na última posição do mouse. |
| `void tecla(VistaWebUI & vista,int codigo,bool abajo,bool repetir) override` | Traduz a tecla GLFW e envia ao navegador `KEYDOWN` (mais `CHAR` para caracteres imprimíveis) ao pressionar ou `KEYUP` ao soltar, sem modificadores; ignora teclas sem tradução. |
| `void foco(VistaWebUI & vista,bool activo) override` | Dá ou retira o foco do navegador da vista. |
| `void descargar(VistaWebUI & vista) override` | Desvincula o cliente, fecha o navegador, destrói a textura no backend gráfico, libera o estado interno e reinicia a vista. |
| `void apagar() override` | Desliga o CEF com `CefShutdown` se ele tiver sido inicializado. |
| `BackendCefImpl * vistaDe(const VistaWebUI & vista) const` | Retorna o estado interno da vista se ela foi criada por este backend (`cef`), ou `nullptr` caso contrário. |
| `~BackendCefWebUI()` | Libera o estado interno do backend. |

## [`WebUI/BackendCef.cpp`](../../FunshiEngineGL/src/WebUI/BackendCef.cpp)

### Funções livres e internas

| Função | Descrição |
|---|---|
| `bool teclaDeGlfw(int codigo,int & windowsKey)` | Traduz um código de tecla GLFW para o `windows_key_code` do CEF (ASCII imprimível com letras em maiúscula, Enter, Tab, Backspace, Escape, Delete, setas, Home, End, Page Up e Page Down, F1 a F12 e modificadores). Retorna `false` se a tecla não tiver tradução. |
| `std::string urlDeArchivo(const std::string & ruta)` | Converte o caminho em absoluto com barras normais e retorna a URL `file://` correspondente, válida para caminhos POSIX e do Windows. |

## [`WebUI/BackendCefDetalle.h`](../../FunshiEngineGL/src/WebUI/BackendCefDetalle.h)

### `struct BackendCefImpl`

Estado interno de uma vista CEF: navegador e cliente, tamanho, caminho, se terminou de carregar, buffers do último quadro BGRA e de sua conversão para RGBA com suas dimensões e flags de quadro novo, textura do backend gráfico, última saída da página e última posição do mouse.

### `class ClienteCef`

Cliente CEF de uma vista que implementa os handlers de renderização fora da tela, display, carregamento e ciclo de vida: copia cada quadro pintado para o `BackendCefImpl`, captura a saída da página a partir do console e registra o navegador criado e o fim do carregamento.

| Função | Descrição |
|---|---|
| `explicit ClienteCef(BackendCefImpl * dueno)` | Cria o cliente associado ao estado interno da vista que o possui. |
| `CefRefPtr<CefRenderHandler> GetRenderHandler() override` | Retorna este cliente como handler de renderização. |
| `CefRefPtr<CefDisplayHandler> GetDisplayHandler() override` | Retorna este cliente como handler de display. |
| `CefRefPtr<CefLoadHandler> GetLoadHandler() override` | Retorna este cliente como handler de carregamento. |
| `CefRefPtr<CefLifeSpanHandler> GetLifeSpanHandler() override` | Retorna este cliente como handler de ciclo de vida. |
| `void OnAfterCreated(CefRefPtr<CefBrowser> browser) override` | Guarda no estado da vista o navegador recém-criado. |
| `void GetViewRect(CefRefPtr<CefBrowser>,CefRect & rect) override` | Informa ao CEF o retângulo da vista com o tamanho guardado (mínimo 1x1). |
| `bool GetScreenInfo(CefRefPtr<CefBrowser>,CefScreenInfo & info) override` | Informa ao CEF uma tela com fator de escala 1 e o tamanho da vista; retorna `true`. |
| `void OnPaint(CefRefPtr<CefBrowser>,PaintElementType type,const RectList &,const void * buffer,int width,int height) override` | Copia o buffer BGRA da vista principal para o quadro do estado interno com suas dimensões e o marca como novo e pintado; ignora outros elementos ou buffers inválidos. |
| `bool OnConsoleMessage(CefRefPtr<CefBrowser>,cef_log_severity_t,const CefString & message,const CefString &,int) override` | Se a mensagem do console começar com o prefixo sentinela, guarda o restante como saída da vista; retorna `true` para suprimir a mensagem (ou `false` se o cliente não tiver vista). |
| `void OnLoadingStateChange(CefRefPtr<CefBrowser>,bool isLoading,bool,bool) override` | Marca a vista como carregada quando o navegador deixa de carregar. |

### `class AppCef`

Aplicação CEF mínima, sem handlers próprios, passada a `CefExecuteProcess` e `CefInitialize`.

| Função | Descrição |
|---|---|
| `AppCef() = default` | Construtor padrão. |

### Funções livres e internas

| Função | Descrição |
|---|---|
| `std::string directorioEjecutable(char ** argv)` | Retorna o diretório absoluto e normalizado do executável a partir de `argv[0]`, ou string vazia se não estiver disponível ou ocorrer uma exceção. |

## [`WebUI/BackendNull.h`](../../FunshiEngineGL/src/WebUI/BackendNull.h)

### `class BackendNullWebUI`

Backend de interface web sem mecanismo web, com operações vazias: `cargar` deixa a vista carregada, mas sem textura, e `render` retorna 0, de modo que o ciclo de vistas funciona sem CEF nem GPU.

| Função | Descrição |
|---|---|
| `const char * nombre() const override` | Retorna o nome do backend: `null`. |
| `int ejecutarSubproceso(int,char **) override` | Retorna -1: não há subprocessos. |
| `bool inicializar(int,char **) override` | Não inicia nada e retorna `true`. |
| `void bombear() override` | Não faz nada. |
| `void apagar() override` | Não faz nada. |
| `bool cargar(VistaWebUI & vista,const std::string & rutaHtml,int ancho,int alto,std::string & error) override` | Preenche a vista com o caminho, o nome `null`, o tamanho e sem textura nem handle, marca-a como carregada, limpa os erros e retorna `true`. |
| `void redimensionar(VistaWebUI & vista,int ancho,int alto) override` | Atualiza a largura e a altura da visão. |
| `void actualizar(VistaWebUI &,float) override` | Não faz nada. |
| `void establecerEstado(VistaWebUI &,const std::string &) override` | Não faz nada. |
| `std::string leerSalida(VistaWebUI &) override` | Retorna sempre uma string vazia. |
| `std::uint64_t render(VistaWebUI &) override` | Retorna sempre 0 (sem textura). |
| `void ratonMover(VistaWebUI &,int,int) override` | Não faz nada. |
| `void ratonBoton(VistaWebUI &,BotonRatonWebUI,bool) override` | Não faz nada. |
| `void ratonRueda(VistaWebUI &,float) override` | Não faz nada. |
| `void tecla(VistaWebUI &,int,bool,bool) override` | Não faz nada. |
| `void foco(VistaWebUI &,bool) override` | Não faz nada. |
| `void descargar(VistaWebUI & vista) override` | Reinicia a vista para uma `VistaWebUI` vazia. |

## [`WebUI/ColocacionInterfaz.h`](../../FunshiEngineGL/src/WebUI/ColocacionInterfaz.h)

### `struct RectInterfaz`

Retângulo em pixels onde uma interface web é desenhada dentro de seu contêiner: canto superior esquerdo, largura e altura.

| Função | Descrição |
|---|---|
| `bool contiene(float px,float py) const` | Retorna `true` se o ponto estiver dentro do retângulo, incluídas as bordas esquerda e superior e excluídas a direita e a inferior. |

### Funções livres e internas

| Função | Descrição |
|---|---|
| `void fraccionAncla(AnclaInterfaz ancla,float & fx,float & fy)` | Escreve em `fx` e `fy` as frações da âncora (0 esquerda ou cima, 0.5 centro, 1 direita ou baixo) de acordo com sua coluna e linha; um valor fora do intervalo é tratado como centro. |
| `RectInterfaz calcular(AnclaInterfaz ancla,float desplazamientoX,float desplazamientoY,float anchoVista,float altoVista,float anchoContenedor,float altoContenedor)` | Retorna o retângulo de uma vista dentro do contêiner: o espaço livre multiplicado pelas frações da âncora, mais o deslocamento em pixels. |

## [`WebUI/EstadoInterfaces.h`](../../FunshiEngineGL/src/WebUI/EstadoInterfaces.h)

### `class EstadoInterfaces`

Estado em tempo de execução das interfaces web de uma cena. Para cada `InterfaceComponent`, guarda a árvore JSON que o motor entrega à página (`FunshiUI.actualizar`) e a que a página retorna (`FunshiUI.salida`), acessíveis por caminhos no estilo JSON Pointer; é criado por `GameScene` e usado pela cena e por `VistasWebUI`.

| Função | Descrição |
|---|---|
| `EstadoInterfaces()` | Cria o estado interno sem interfaces registradas. |
| `~EstadoInterfaces()` | Destrutor padrão; libera o estado de todas as interfaces. |
| `EstadoInterfaces(const EstadoInterfaces &) = delete` | Construtor de cópia excluído: `EstadoInterfaces` não pode ser copiado. |
| `EstadoInterfaces & operator =(const EstadoInterfaces &) = delete` | Operador de atribuição por cópia excluído: `EstadoInterfaces` não pode ser copiado. |
| `bool establecerEstado(InterfaceComponent * interfaz,const std::string & json)` | Substitui a árvore de estado da interface pelo JSON recebido e a marca para envio. Retorna `false` se a interface for nula ou o texto não for JSON válido. |
| `bool establecerValor(InterfaceComponent * interfaz,const std::string & ruta,const std::string & valorJson)` | Atribui o literal JSON no caminho normalizado do estado da interface, criando objetos intermediários, e o marca para envio. Retorna `false` se a interface for nula, o literal não for válido ou o caminho não puder ser resolvido. |
| `const std::string * estadoPendiente(const InterfaceComponent * interfaz)` | Se o estado da interface mudou desde o último envio, serializa-o e retorna um ponteiro para o texto, válido até a próxima modificação; retorna `nullptr` se não houver alterações ou a interface não estiver registrada. |
| `void marcarEnviado(const InterfaceComponent * interfaz)` | Marca o estado da interface como já enviado à página. |
| `void definirSalida(InterfaceComponent * interfaz,const std::string & json)` | Substitui a árvore de saída da interface pelo JSON recebido; ignora interfaces nulas e texto inválido. |
| `const char * valor(InterfaceComponent * interfaz,const std::string & ruta)` | Retorna o valor do caminho na saída da interface serializado como JSON, válido até a próxima leitura ou modificação, ou `nullptr` se a interface ou o caminho não existirem. |
| `void olvidar(const InterfaceComponent * interfaz)` | Descarta o estado e a saída da interface. |
| `void vaciar()` | Descarta o estado e a saída de todas as interfaces. |
| `static std::string normalizarRuta(const std::string & ruta)` | Retorna o caminho com barra inicial adicionada se faltar; um caminho vazio permanece vazio (a raiz). |

## [`WebUI/EstadoInterfaces.cpp`](../../FunshiEngineGL/src/WebUI/EstadoInterfaces.cpp)

### `struct EstadoInterfaces::Impl`

Estado interno de `EstadoInterfaces`: um mapa de cada `InterfaceComponent` para sua entrada de estado e saída.

### `struct EstadoInterfaces::Impl::Entrada`

Dados de uma interface: árvore JSON de estado e de saída, se há estado não enviado, e as strings em que o estado e o último valor lido são serializados.

### Funções livres e internas

| Função | Descrição |
|---|---|
| `bool esIndice(const std::string & token)` | Retorna `true` se o token não estiver vazio e contiver apenas dígitos. |
| `std::vector<std::string> separarRuta(const std::string & ruta)` | Divide um caminho no estilo JSON Pointer em tokens separados por `/`, ignorando a barra inicial e preservando os tokens vazios intermediários; um caminho vazio produz um único token vazio. |
| `bool fijarEnRuta(json & raiz,const std::string & ruta,json valor)` | Atribui `valor` no caminho dentro de `raiz`, criando os objetos intermediários que faltarem (um caminho vazio substitui a raiz). Retorna `false` se o caminho atravessar um escalar ou um índice de array fora do intervalo. |
| `const json * leerEnRuta(const json & raiz,const std::string & ruta)` | Retorna um ponteiro para o nó JSON do caminho (a raiz para `""` ou `/`), percorrendo chaves de objeto e índices de array, ou `nullptr` se o caminho não existir. |

## [`WebUI/IWebUIBackend.h`](../../FunshiEngineGL/src/WebUI/IWebUIBackend.h)

### `enum BotonRatonWebUI`

Botão do mouse nos termos do motor, que cada backend traduz para o de seu mecanismo web: `Izquierdo`, `Derecho` ou `Medio`.

### `class IWebUIBackend`

Interface do mecanismo web embutido que executa interfaces HTML, CSS e JavaScript: subprocesso, inicialização, bombeamento de mensagens e encerramento globais e, por vista, carregamento, tamanho, avanço, troca de estado e saída JSON, renderização para textura, entrada e descarregamento. O estado de cada vista viaja em `VistaWebUI`; é implementada por `BackendCefWebUI`, `BackendAndroidWebView` e `BackendNullWebUI`.

| Função | Descrição |
|---|---|
| `virtual ~IWebUIBackend() = default` | Destrutor virtual padrão. |
| `virtual const char * nombre() const = 0` | Retorna o nome curto e estável do backend (por exemplo `null` ou `cef`). |
| `virtual int ejecutarSubproceso(int argc,char ** argv) = 0` | Executa o papel de subprocesso do motor web se o processo foi relançado como tal. Retorna o código de saída (0 ou mais) se for, ou -1 se o motor deve continuar a inicialização; é chamada no começo de `main`. |
| `virtual bool inicializar(int argc,char ** argv) = 0` | Inicia o motor web global, uma vez por processo e com o contexto gráfico pronto. Retorna `false` se não conseguiu iniciar. |
| `virtual void bombear() = 0` | Processa o loop de mensagens do mecanismo web; é chamada uma vez por quadro na thread principal. |
| `virtual bool cargar(VistaWebUI & vista,const std::string & rutaHtml,int ancho,int alto,std::string & error) = 0` | Cria a vista, carrega o HTML e reserva a área de desenho; com sucesso, deixa a vista carregada. Retorna `false` com o motivo em `error` se não conseguiu. |
| `virtual void redimensionar(VistaWebUI & vista,int ancho,int alto) = 0` | Altera a área da visão. |
| `virtual void actualizar(VistaWebUI & vista,float deltaTime) = 0` | Avança a vista um quadro; `deltaTime` em segundos. |
| `virtual void establecerEstado(VistaWebUI & vista,const std::string & jsonEstado) = 0` | Entrega à página o estado JSON preparado pelo motor (`FunshiUI.actualizar(estado)`). |
| `virtual std::string leerSalida(VistaWebUI & vista) = 0` | Retorna a saída atual da página (`FunshiUI.salida`) como texto JSON, ou string vazia se não houver. |
| `virtual std::uint64_t render(VistaWebUI & vista) = 0` | Envia o quadro atual para a textura da vista, atualiza `textura` e `handleImGui` e retorna o handle (0 se ainda não houver quadro). |
| `virtual void ratonMover(VistaWebUI & vista,int x,int y) = 0` | Envia à visão o movimento do mouse em coordenadas locais. |
| `virtual void ratonBoton(VistaWebUI & vista,BotonRatonWebUI boton,bool abajo) = 0` | Envia à visão o pressionamento (`abajo`) ou a liberação de um botão do mouse. |
| `virtual void ratonRueda(VistaWebUI & vista,float delta) = 0` | Envia à visão uma rolagem da roda do mouse. |
| `virtual void tecla(VistaWebUI & vista,int codigo,bool abajo,bool repetir) = 0` | Envia à vista uma tecla por código GLFW, pressionada ou solta e com indicação de autorrepetição. |
| `virtual void foco(VistaWebUI & vista,bool activo) = 0` | Notifica a vista de que ganha ou perde o foco. |
| `virtual void descargar(VistaWebUI & vista) = 0` | Libera a vista e seu estado no backend, invalidando a `VistaWebUI`. |
| `virtual void apagar() = 0` | Desliga o mecanismo web global; deve ser chamado após descarregar todas as vistas. |

## [`WebUI/VistaWebUI.h`](../../FunshiEngineGL/src/WebUI/VistaWebUI.h)

### `struct VistaWebUI`

Interface web montada por um backend, que o motor conserva e devolve ao backend a cada chamada: caminho do HTML, nome do backend, handle opaco, handle de textura e descritor para o ImGui, tamanho da área, se foi carregada, último erro e selo de modificação do HTML para o hot reload.

| Função | Descrição |
|---|---|
| `bool valida() const` | Retorna `true` se a vista terminou de carregar. |

## [`WebUI/VistasWebUI.h`](../../FunshiEngineGL/src/WebUI/VistasWebUI.h)

### `class VistasWebUI`

Conjunto de vistas web vivas de uma cena, uma por `InterfaceComponent` ativo. Gerencia seu ciclo de vida por meio de `WebUIRuntime`: carregamento, recarga ao mudar o caminho ou o arquivo em disco, ajuste de tamanho, avanço e renderização por quadro, troca de estado com `EstadoInterfaces` e descarregamento das interfaces que desaparecem.

| Função | Descrição |
|---|---|
| `void sincronizar(const std::vector<InterfaceComponent * > & interfaces,int anchoContenedor,int altoContenedor,float deltaTime,EstadoInterfaces * estado=nullptr)` | Para cada interface ativa, carrega sua vista, recarrega-a se o caminho ou a data do HTML mudou, ou a redimensiona; em seguida a avança, entrega-lhe o estado não enviado, armazena sua saída em `estado` (se não for nulo) e a renderiza. Ao final, descarrega as vistas de interfaces que não constam na lista e esquece seu estado. |
| `const VistaWebUI * buscar(const InterfaceComponent * interfaz) const` | Retorna a vista viva da interface, ou `nullptr` se ela não tiver. |
| `VistaWebUI * buscar(const InterfaceComponent * interfaz)` | Retorna a vista viva da interface com acesso de escrita, ou `nullptr` se ela não tiver; não cria vistas. |
| `void vaciar()` | Descarrega todas as vistas e esvazia o conjunto. |

## [`WebUI/VistasWebUI.cpp`](../../FunshiEngineGL/src/WebUI/VistasWebUI.cpp)

### Funções livres e internas

| Função | Descrição |
|---|---|
| `void medidasDe(const InterfaceComponent * interfaz,int anchoContenedor,int altoContenedor,int & ancho,int & alto)` | Calcula a área da visão de uma interface: o contêiner completo se ela usar tamanho automático, ou o tamanho fixo do componente. |
| `SelloEscrituraWebUI selloDe(const std::string & rutaHtml)` | Retorna a data da última modificação do HTML em nanossegundos, ou `std::nullopt` se o caminho estiver vazio ou se o arquivo não puder ser lido. |
| `void sellar(VistaWebUI & vista)` | Armazena na vista o selo de modificação atual de seu HTML. |

## [`WebUI/WebUIRuntime.h`](../../FunshiEngineGL/src/WebUI/WebUIRuntime.h)

### `class WebUIRuntime`

Ponto único de acesso estático ao subsistema de interfaces web: mantém o registro de backends, escolhe o ativo e despacha para ele todas as operações das vistas. Se não houver backend real, ou se o escolhido não iniciar, usa `BackendNullWebUI`.

| Função | Descrição |
|---|---|
| `static bool soporteBackendReal()` | Retorna `true` se houver registrado algum backend diferente do nulo. |
| `static const char * nombreBackendActivo()` | Retorna o nome do backend ativo. |
| `static bool seleccionarBackend(const std::string & nombre)` | Seleciona como ativo o backend com esse nome. Retorna `false` e mantém o atual se ele não estiver registrado. |
| `static IWebUIBackend & backendActivo()` | Retorna o backend ativo, ou o nulo se o selecionado não estiver registrado. |
| `static int ejecutarSubproceso(int argc,char ** argv)` | Pergunta a cada backend registrado se este processo é um subprocesso seu e retorna o código de saída do primeiro que o executar, ou -1 se nenhum o fizer. |
| `static bool inicializar(int argc,char ** argv)` | Inicializa o backend ativo; se ele não iniciar e não for o nulo, seleciona o nulo e o inicializa. Retorna se ficou um backend inicializado. |
| `static void bombear()` | Bombeia o loop de mensagens do backend ativo. |
| `static VistaWebUI cargar(const std::string & rutaHtml,int ancho,int alto,std::string & error)` | Cria uma `VistaWebUI`, solicita ao backend ativo que carregue o HTML com o tamanho dado e a retorna; se falhar, a vista fica não carregada e o motivo em `error`. |
| `static void redimensionar(VistaWebUI & vista,int ancho,int alto)` | Encaminha a alteração de tamanho da visão ao backend ativo. |
| `static void actualizar(VistaWebUI & vista,float deltaTime)` | Repassa o avanço da vista ao backend ativo. |
| `static void establecerEstado(VistaWebUI & vista,const std::string & jsonEstado)` | Encaminha ao backend ativo o estado JSON para a vista. |
| `static std::string leerSalida(VistaWebUI & vista)` | Retorna a saída JSON da visão lida pelo backend ativo. |
| `static std::uint64_t render(VistaWebUI & vista)` | Repassa a renderização da vista ao backend ativo e retorna o handle de sua textura. |
| `static void ratonMover(VistaWebUI & vista,int x,int y)` | Encaminha o movimento do mouse ao backend ativo. |
| `static void ratonBoton(VistaWebUI & vista,int boton,bool abajo)` | Converte o índice de botão (1 direito, 2 do meio, qualquer outro esquerdo) em `BotonRatonWebUI` e o encaminha ao backend ativo. |
| `static void ratonRueda(VistaWebUI & vista,float delta)` | Encaminha a rolagem da roda ao backend ativo. |
| `static void tecla(VistaWebUI & vista,int codigo,bool abajo,bool repetir)` | Repassa a tecla ao backend ativo. |
| `static void foco(VistaWebUI & vista,bool activo)` | Encaminha a mudança de foco ao backend ativo. |
| `static void descargar(VistaWebUI & vista)` | Encaminha o descarregamento da vista para o backend ativo. |
| `static void apagar()` | Desliga todos os backends registrados. |

## [`WebUI/WebUIRuntime.cpp`](../../FunshiEngineGL/src/WebUI/WebUIRuntime.cpp)

### Funções livres e internas

| Função | Descrição |
|---|---|
| `std::map<std::string,std::unique_ptr<IWebUIBackend>> & registro()` | Retorna o registro estático de backends por nome; no primeiro acesso insere o backend `null` e, se compilado com CEF, o backend `cef`. |
| `std::string & backendSeleccionado()` | Retorna uma referência ao nome do backend ativo, inicializado uma vez com o primeiro backend registrado diferente de `null`, ou `null` se não houver outro. |
