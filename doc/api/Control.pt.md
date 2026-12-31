# Referência da API — Control

[Español](Control.md) · [English](Control.en.md) · **Português** · [Русский](Control.ru.md) · [Deutsch](Control.de.md) · [日本語](Control.ja.md)

Canal de controle local do editor para ferramentas externas como a CLI. Recebe solicitações JSON autenticadas com token por um socket UDP em loopback, interpreta-as segundo o protocolo versionado e as executa na thread principal sobre o orquestrador de estados e o input dos scripts (Play, Depuração, pausa, avanço de quadros, teclas, mouse, console, estatísticas e capturas de tela).

Cada arquivo de `FunshiEngineGL/src/` aparece com suas classes, structs, uniões e enums; abaixo de cada tipo, uma tabela com todas as suas funções membro. As funções que não pertencem a um tipo (livres, de um namespace ou internas do arquivo) são listadas no final de cada arquivo.

## [`Control/AccionesControlEditor.h`](../../FunshiEngineGL/src/Control/AccionesControlEditor.h)

### `class ControlEditor::AccionesControlEditor`

Executor dos comandos do canal de controle sobre o editor: estado, Play, Depuração, pausa, retomada, parada, reinício, avanço de N quadros, injeção de teclas e mouse no `InputScripts` da cena, leitura do console de diagnósticos e estatísticas. Usa o `OrquestadorEstadoGUI` com as mesmas transições dos atalhos do editor e roda na thread principal; é usado por `PuenteControlEditor`.

| Função | Descrição |
|---|---|
| `explicit AccionesControlEditor(Destinos destinos)` | Guarda as dependências recebidas e registra a hora atual como início da sessão, usada para filtrar o console. |
| `Resultado ejecutar(const Pedido & pedido,nlohmann::json & resultado,std::string & codigo,std::string & mensaje)` | Despacha o comando da solicitação para a ação correspondente e preenche `resultado`, ou `codigo` e `mensaje` em caso de erro. Retorna `Error` com `unavailable` se não houver orquestrador, `busy` se houver um avanço em andamento (exceto para `console`), `unknown_command` se o comando não existir, e `Diferido` para `step`. |
| `void alComenzarCuadro()` | No início de um quadro posterior a um em que a simulação rodou, solta a tecla de pressionamento breve ativa ou pressiona a próxima da fila, e libera as teclas e botões do mouse pendentes de soltura que não estejam mantidos. |
| `bool alTerminarCuadro(bool & ok,nlohmann::json & resultado,std::string & codigo,std::string & mensaje)` | Incrementa o contador de quadros, atualiza os carimbos de tempo de início da simulação e descarta o input injetado se não houver simulação. Se houver um avanço em andamento, desconta um quadro quando a simulação rodou e, ao concluir-se ou ao parar a simulação, volta a pausar se for o caso, preenche a resposta e retorna `true`; caso contrário, retorna `false`. |
| `bool avanceEnCurso() const` | Indica se restam quadros a avançar de um comando `step`. |
| `std::uint64_t cuadro() const` | Retorna o número de quadros transcorridos desde a criação. |
| `std::string estado() const` | Retorna o estado do editor como texto: `"menu"` sem orquestrador ou com o menu visível, `"playing"` no modo de jogo, `"debugging"` em depuração e `"editing"` nos demais casos. |
| `nlohmann::json resumenEstado() const` | Retorna um objeto JSON com o estado, se a simulação se encontra pausada, o projeto, a cena, o número do quadro, se há um avanço em andamento e os nomes das teclas mantidas pressionadas. |
| `bool enSimulacion() const` | Indica se o orquestrador existe e há uma simulação em andamento. |
| `std::string ahora() const` | Retorna a hora UTC atual no formato ISO 8601 com milissegundos (`AAAA-MM-DDTHH:MM:SS.mmmZ`), ou a fornecida por `Destinos::ahoraUtc` se estiver definida. Retorna uma string vazia se a conversão para UTC falhar. |
| `bool pausada() const` | Indica se o orquestrador existe e a simulação se encontra pausada. |
| `InputScripts * input() const` | Retorna o `InputScripts` da cena atual, ou `nullptr` se não houver função de acesso ou se a cena não o tiver. |
| `void olvidarInput()` | Esvazia o estado completo do input injetado: teclas mantidas, teclas e botões a soltar, fila de pressionamentos breves e tecla breve ativa. |
| `Resultado iniciar(bool juego,nlohmann::json & resultado,std::string & codigo,std::string & mensaje)` | Inicia o modo Jogo (`juego` verdadeiro) ou Depuração por meio do orquestrador se não houver uma simulação em andamento, descartando o input injetado. Retorna `Error` com `not_in_editor` se o menu estiver visível; caso contrário, o resumo de estado com `changed`. |
| `Resultado fijarPausa(bool pausar,nlohmann::json & resultado,std::string & codigo,std::string & mensaje)` | Pausa ou retoma a simulação de acordo com `pausar`, alternando a pausa do orquestrador somente se o estado atual for diferente. Retorna `Error` com `not_simulating` se não houver simulação; caso contrário, o resumo de estado com `changed`. |
| `Resultado detener(nlohmann::json & resultado)` | Para a simulação se estiver em andamento, descarta o input injetado e retorna o resumo de estado com `changed`. |
| `Resultado reiniciar(nlohmann::json & resultado,std::string & codigo,std::string & mensaje)` | Reinicia a simulação em andamento por meio do orquestrador e descarta o input injetado. Retorna `Error` com `not_simulating` se não houver simulação. |
| `Resultado avanzar(const nlohmann::json & args,std::string & codigo,std::string & mensaje)` | Programa o avanço de `frames` quadros (1 por padrão, máximo 10000); se a simulação estava pausada, retoma-a e marca que deve ser pausada novamente ao terminar. Retorna `Diferido`, ou `Error` com `not_simulating` ou `invalid_args`. |
| `Resultado teclas(const nlohmann::json & args,nlohmann::json & resultado,std::string & codigo,std::string & mensaje)` | Injeta teclas no `InputScripts` da cena: solta todas (`releaseAll`), solta as de `release`, pressiona e mantém as de `hold` e enfileira as de `tap` para pressioná-las e soltá-las em quadros sucessivos. Valida todos os nomes antes de aplicar alterações e retorna o resumo de estado com `queuedTaps`, ou `Error` (`not_simulating`, `unavailable`, `invalid_args`, `invalid_key`). |
| `Resultado mouse(const nlohmann::json & args,nlohmann::json & resultado,std::string & codigo,std::string & mensaje)` | Injeta movimento e botões do mouse no `InputScripts`: posição absoluta (`x`, `y`) ou o centro de um widget de Canvas (`widget`), deslocamento relativo (`dx`, `dy`) e botão com ação `press`, `release`, `click` ou `hover`. Os cliques são soltos no quadro seguinte; retorna o resumo de estado ou `Error` (`not_simulating`, `unavailable`, `invalid_args`, `widget_not_found`). |
| `Resultado consola(const nlohmann::json & args,nlohmann::json & resultado,std::string & codigo,std::string & mensaje)` | Retorna até `limit` linhas (50 por padrão, máximo 500) do registro de diagnósticos em ordem cronológica, filtradas por instante de início (`since`: `play`, `session` ou `all`), módulo (`Script` por padrão, vazio para todos) e texto contido. Retorna `Error` com `invalid_args` se `limit` ou `since` não forem válidos. |

### `struct ControlEditor::AccionesControlEditor::Destinos`

Conjunto de dependências que `AccionesControlEditor` recebe: ponteiro para o orquestrador de estados e funções para obter o input de scripts, o projeto e a cena atuais, os últimos eventos de diagnóstico, a hora UTC, mover o cursor da janela, emitir botões do mouse na janela e resolver o centro de um widget dos Canvas por nome.

### `enum ControlEditor::AccionesControlEditor::Resultado`

Resultado da execução de uma solicitação: `Listo` (resposta imediata), `Error` (com código e mensagem) ou `Diferido` (a resposta chega ao terminar um avanço de quadros).

## [`Control/AccionesControlEditor.cpp`](../../FunshiEngineGL/src/Control/AccionesControlEditor.cpp)

### Funções livres e internas

| Função | Descrição |
|---|---|
| `std::string enMayusculas(std::string texto)` | Retorna uma cópia de `texto` com todos os seus caracteres convertidos em maiúsculas. |
| `std::string nombreNivel(NivelDiagnostico nivel)` | Retorna o nome em inglês do nível de diagnóstico (`"debug"`, `"info"`, `"warning"`, `"error"` ou `"critical"`), ou `"info"` se o valor não for reconhecido. |
| `bool leerNombres(const nlohmann::json & args,const char * campo,std::vector<std::string> & salida)` | Preenche `salida` com os nomes de tecla do argumento `campo` de `args`, que pode ser um texto ou um array de textos. Retorna `true` se o campo faltar ou for nulo, e `false` se algum elemento não for texto. |
| `int botonDe(const nlohmann::json & valor)` | Converte um valor JSON no índice de botão do mouse: um inteiro de 0 a 7 ou um nome (`left`/`izquierdo` = 0, `right`/`derecho` = 1, `middle`/`medio` = 2, sem diferenciar maiúsculas). Retorna -1 se o valor não for válido. |

## [`Control/EstadisticasControl.h`](../../FunshiEngineGL/src/Control/EstadisticasControl.h)

### Funções livres e internas

| Função | Descrição |
|---|---|
| `nlohmann::json cuadroJson(const Rendering::EstadisticasCuadro & c)` | Converte as estatísticas de um quadro em um objeto JSON com chaves em inglês: chamadas de desenho, triângulos, objetos desenhados, descartes por motivo, instâncias, lotes estáticos, impostores, clusters, passadas de sombra, tempos em milissegundos e contadores de física. |
| `nlohmann::json estadisticasJson(const Rendering::Estadisticas & e)` | Constrói o resultado do comando `stats`: capacidades gráficas (versão do GL, GLES, compute, draw indirect, multi-draw, leitura assíncrona), o último quadro, a média, a quantidade de quadros considerados na média e o total de quadros. |

## [`Control/ProtocoloControl.h`](../../FunshiEngineGL/src/Control/ProtocoloControl.h)

### `struct ControlEditor::Pedido`

Solicitação de controle já interpretada: identificador, nome do comando e objeto JSON de argumentos.

### Funções livres e internas

| Função | Descrição |
|---|---|
| `bool interpretarPedido(const std::string & texto,const std::string & tokenEsperado,Pedido & pedido,std::string & codigo,std::string & mensaje)` | Interpreta o texto recebido como requisição JSON e preenche `pedido`. Retorna `false` com o código `invalid_request` (tamanho excedido, falta `cmd` ou `args` não é objeto), `invalid_json`, `unauthorized` (token ausente ou diferente) ou `unsupported_version`; o `id` fica carregado mesmo que falhe. |
| `std::string respuestaOk(const std::string & id,const nlohmann::json & resultado)` | Serializa uma resposta bem-sucedida com `version`, `id`, `ok` verdadeiro e `result` (um objeto vazio se `resultado` for nulo). |
| `std::string respuestaError(const std::string & id,const std::string & codigo,const std::string & mensaje)` | Serializa uma resposta de erro com `version`, `id`, `ok` falso e o objeto `error` com `code` e `message`. |
| `std::string generarToken()` | Gera um token aleatório de 128 bits com `std::random_device` e o retorna como 32 caracteres hexadecimais. |
| `bool tokensIguales(const std::string & a,const std::string & b)` | Compara dois tokens em tempo constante em relação ao conteúdo, percorrendo todos os bytes; retorna `false` se os comprimentos forem diferentes. |

## [`Control/ProtocoloControl.cpp`](../../FunshiEngineGL/src/Control/ProtocoloControl.cpp)

### Funções livres e internas

| Função | Descrição |
|---|---|
| `std::string idDe(const nlohmann::json & j)` | Retorna o campo `id` de uma requisição JSON como texto, convertendo os inteiros em string; retorna uma string vazia se não for um objeto ou se o campo faltar ou tiver outro tipo. |
| `nlohmann::json base(const std::string & id)` | Cria o objeto JSON base de uma resposta com `version` igual a `kVersionProtocolo` e o `id` dado. |

## [`Control/PuenteControlEditor.h`](../../FunshiEngineGL/src/Control/PuenteControlEditor.h)

### `class ControlEditor::PuenteControlEditor`

Ponte do canal de controle: abre um socket UDP em 127.0.0.1 com porta atribuída pelo sistema e token aleatório, publica ambos em um arquivo de registro e atende a cada quadro as solicitações recebidas, delegando-as a `AccionesControlEditor`. Além disso, resolve o comando `screenshot`, que salva a janela como PNG ao final do quadro; roda na thread principal.

| Função | Descrição |
|---|---|
| `explicit PuenteControlEditor(AccionesControlEditor & acciones)` | Guarda a referência às ações e reserva o buffer de recepção com capacidade para uma mensagem de tamanho máximo. |
| `~PuenteControlEditor()` | Fecha o canal por meio de `cerrar`. |
| `PuenteControlEditor(const PuenteControlEditor &) = delete` | Construtor de cópia excluído: `PuenteControlEditor` não pode ser copiado. |
| `PuenteControlEditor & operator =(const PuenteControlEditor &) = delete` | Operador de atribuição por cópia excluído: `PuenteControlEditor` não pode ser copiado. |
| `bool abrir(const std::string & archivoRegistro,const std::string & versionMotor,std::string & error)` | Fecha qualquer canal anterior, abre o socket em loopback, gera o token e publica em `archivoRegistro` um JSON com ferramenta, protocolo, host, porta, token, PID e `versionMotor`. Retorna `false` com o motivo em `error` se o caminho for vazio ou se o socket ou a escrita falharem. |
| `void cerrar()` | Responde com `editor_closing` às capturas e ao avanço pendentes, apaga o arquivo de registro se ainda for o deste processo, fecha o socket e limpa o token. Não faz nada se já estiver fechado. |
| `bool abierto() const` | Indica se o socket do canal se encontra aberto. |
| `std::uint16_t puerto() const` | Retorna a porta local UDP atribuída ao socket. |
| `const std::string & token() const` | Retorna o token de autenticação do canal. |
| `const std::string & archivoRegistro() const` | Retorna o caminho do arquivo de registro publicado. |
| `void alComenzarCuadro()` | Notifica o início do quadro às ações e, se o socket estiver aberto, lê sem bloquear até 64 datagramas e atende cada um. |
| `void alTerminarCuadro(const LectorVentana & leerVentana)` | Lê a janela com `leerVentana` e salva as capturas pendentes como PNG, respondendo a cada solicitação com o resultado ou com `capture_failed`. Em seguida, notifica o fim do quadro às ações e, se um avanço em andamento terminou, envia sua resposta. |
| `static bool guardarPng(const std::string & ruta,int ancho,int alto,const std::vector<unsigned char> & rgba,std::string & error)` | Codifica os pixels RGBA8 (linha 0 embaixo) como PNG invertido verticalmente com miniz, cria a pasta de destino e escreve o arquivo em `ruta`. Retorna `false` com o motivo em `error` se a imagem for vazia ou se a codificação ou a escrita falharem. |
| `void atender(const std::string & texto,const FunshiRed::DireccionUdp & origen)` | Interpreta um datagrama e o atende: ignora silenciosamente as solicitações não autorizadas, responde às inválidas com erro, enfileira os `screenshot` com caminho absoluto e delega o restante a `AccionesControlEditor`, guardando o destino se a resposta for adiada. |
| `void enviar(const FunshiRed::DireccionUdp & destino,const std::string & texto) const` | Envia `texto` ao destino se o socket estiver aberto; se exceder o tamanho máximo de mensagem, envia em seu lugar um erro `response_too_large`. |
| `void borrarRegistro()` | Apaga o arquivo de registro apenas se seu token coincidir com o deste processo e esquece o caminho. |

### `struct ControlEditor::PuenteControlEditor::Destino`

Endereço UDP e `id` de solicitação aos quais uma resposta pendente é enviada.

### `struct ControlEditor::PuenteControlEditor::Captura`

Solicitação de captura de tela pendente: destino da resposta e caminho absoluto do PNG.

## [`Control/PuenteControlEditor.cpp`](../../FunshiEngineGL/src/Control/PuenteControlEditor.cpp)

### Funções livres e internas

| Função | Descrição |
|---|---|
| `long idProceso()` | Retorna o identificador do processo atual (`_getpid` no Windows, `getpid` nos demais). |
| `bool escribirRegistro(const std::string & archivo,const nlohmann::json & j,std::string & error)` | Escreve `j` em `archivo` de forma atômica: cria a pasta, escreve um temporário `.tmp` com permissões de leitura e escrita apenas para o dono e o renomeia sobre o destino. Retorna `false` com o motivo em `error` se alguma etapa falhar. |
