# Referência da API — Terminal

[Español](Terminal.md) · [English](Terminal.en.md) · **Português** · [Русский](Terminal.ru.md) · [Deutsch](Terminal.de.md) · [日本語](Terminal.ja.md)

Terminal integrado do editor. `TerminalSession` executa um shell em um pseudoterminal (ConPTY no Windows, `openpty` no POSIX) e lê sua saída em uma thread própria; `TerminalEmulator` interpreta as sequências xterm/VT dessa saída sobre uma grade de células e `TerminalUnicode` decodifica UTF-8 e calcula a largura de cada caractere.

Cada arquivo de `FunshiEngineGL/src/` aparece com suas classes, structs, uniões e enums; abaixo de cada tipo, uma tabela com todas as suas funções membro. As funções que não pertencem a um tipo (livres, de um namespace ou internas do arquivo) são listadas no final de cada arquivo.

## [`Terminal/BufferSalidaTerminal.h`](../../FunshiEngineGL/src/Terminal/BufferSalidaTerminal.h)

### `class BufferSalidaTerminal`

Saída do terminal ainda não lida, limitada aos últimos `maximo` bytes (1 MiB por padrão) em um anel: com o buffer cheio, cada bloco novo sobrescreve os bytes mais antigos sem deslocar o resto. Ao passar do máximo, o primeiro byte conservado é o que fica a `maximo` bytes do final; se os bytes que o precedem são de continuação UTF-8 (`0x80`-`0xBF`), o corte recua sobre eles, até `kRetrocesoMaximo` (3), e eles também são conservados.

| Função | Descrição |
|---|---|
| `explicit BufferSalidaTerminal(std::size_t maximo=kMaximoPorDefecto)` | Cria o buffer vazio com o máximo indicado (pelo menos 1); a capacidade do anel cheio é `maximo` mais `kRetrocesoMaximo`. Não reserva memória até o primeiro `agregar`. |
| `void agregar(const char * datos,std::size_t cantidad)` | Adiciona `cantidad` bytes ao final. Se o conteúdo guardado passa do máximo, descarta o início segundo a regra de corte; com o anel cheio só copia os bytes novos. |
| `std::string extraer()` | Retorna o conteúdo guardado em ordem e deixa o buffer vazio; se o anel cresceu acima de 64 KiB, o libera. |
| `std::size_t tamano() const` | Retorna a quantidade de bytes guardados. |
| `bool vacio() const` | Indica se não há bytes guardados. |
| `std::size_t maximo() const` | Retorna a quantidade de bytes conservados ao cortar. |
| `std::uint64_t bytesMovidos() const` | Retorna os bytes copiados dentro do buffer ao crescer, sem contar os que entram com `agregar` nem os que saem com `extraer`. |
| `void asegurarCapacidad(std::size_t necesaria)` | Faz o anel crescer (dobrando-o, a partir de 4 KiB e até a capacidade) para que caibam `necesaria` bytes, deixando o conteúdo guardado no início do anel novo. |
| `char byteEn(std::uint64_t posicion) const` | Retorna o byte da posição absoluta `posicion` do fluxo. |
| `void copiarDesde(std::uint64_t posicion,const char * datos,std::size_t cantidad)` | Copia `cantidad` bytes no anel a partir da posição absoluta `posicion`, em um ou dois trechos. |

## [`Terminal/BufferSalidaTerminal.cpp`](../../FunshiEngineGL/src/Terminal/BufferSalidaTerminal.cpp)

### Funções livres e internas

| Função | Descrição |
|---|---|
| `bool esContinuacionUtf8(char c)` | Indica se o byte é de continuação UTF-8 (`0x80`-`0xBF`). |

## [`Terminal/TerminalEmulator.h`](../../FunshiEngineGL/src/Terminal/TerminalEmulator.h)

### `class TerminalEmulator`

Emulador de terminal compatível com sequências xterm/VT: interpreta os bytes de saída de um shell e mantém a grade de células com seus atributos, o cursor, margens de rolagem, tela alternativa, histórico de até 2000 linhas, saída sincronizada (DEC 2026) e os modos de cursor, colagem e mouse. Acumula as respostas que devem ser enviadas de volta ao shell.

| Função | Descrição |
|---|---|
| `TerminalEmulator()` | Construtor: cria a grade com o tamanho inicial preenchida com células vazias. |
| `void redimensionar(unsigned columnas,unsigned filas)` | Altera o tamanho da grade (limitado a 1–500 colunas e 1–300 linhas) preservando o conteúdo do canto superior esquerdo, também na tela principal salva; restabelece as margens, descarta o quadro sincronizado e limita os cursores. Não faz nada se o tamanho não mudar. |
| `void procesar(const std::string & bytes)` | Processa um bloco de bytes com uma máquina de estados: escreve texto, executa sequências ESC (salvar e restaurar cursor, índices, reinício `ESC c`, conjuntos de caracteres), CSI e OSC (terminadas por BEL ou ST) e ignora o conteúdo de DCS, APC, PM e SOS. |
| `std::string tomarRespuestas()` | Retorna e esvazia as respostas pendentes de envio ao shell (relatórios de cursor, atributos de dispositivo, cores consultadas). |
| `const std::vector<Celda> & celdas() const` | Retorna a grade interna atual, sempre atualizada. |
| `const std::vector<Celda> & celdasVisibles() const` | Retorna a grade que convém desenhar: o último quadro completo congelado enquanto a saída sincronizada (DEC 2026) estiver ativa, ou a grade atual caso contrário. |
| `const std::deque<std::vector<Celda>> & historial() const` | Retorna o histórico de linhas deslocadas para fora da tela principal. |
| `void limpiarHistorial()` | Apaga o histórico de linhas. |
| `unsigned columnas() const` | Retorna a quantidade de colunas da grade. |
| `unsigned filas() const` | Retorna a quantidade de linhas da grade. |
| `unsigned cursorX() const` | Retorna a coluna do cursor. |
| `unsigned cursorY() const` | Retorna a linha do cursor. |
| `bool cursorVisible() const` | Retorna `true` se a aplicação deixou o cursor visível (modo DEC 25). |
| `FormaCursor formaCursor() const` | Retorna a forma do cursor solicitada pela aplicação. |
| `bool enPantallaAlternativa() const` | Retorna `true` se a tela alternativa estiver ativa (modos 47, 1047 ou 1049). |
| `bool cursorAplicacion() const` | Retorna `true` se o modo de cursor de aplicação (DECCKM) estiver ativo, o que muda as sequências que as setas enviam. |
| `bool pegadoCorchetes() const` | Retorna `true` se a colagem entre colchetes (modo 2004) fica ativa. |
| `int modoRaton() const` | Retorna o modo de rastreamento do mouse ativo (1000, 1002 ou 1003), ou 0 se ficar desativado. |
| `bool ratonSgr() const` | Retorna `true` se o mouse deve ser informado com codificação SGR (modo 1006). |
| `bool salidaSincronizada() const` | Retorna `true` se a saída sincronizada (DEC 2026) estiver ativa. |
| `static void resolverColor256(int indice,std::uint8_t & r,std::uint8_t & g,std::uint8_t & b)` | Converte um índice da paleta de 256 cores em RGB: as 16 cores base, o cubo 6 × 6 × 6 e a rampa de 24 cinzas. |
| `Celda celdaConFondoActual() const` | Retorna uma célula vazia que conserva a cor de fundo vigente, usada ao apagar ou deslocar. |
| `void reiniciarAtributos()` | Restaura os atributos de desenho para seus valores padrão. |
| `void guardarCursor()` | Salva a posição do cursor e os atributos vigentes. |
| `void restaurarCursor()` | Restaura a posição do cursor (limitada à grade) e os atributos salvos; não faz nada se não houver nada salvo. |
| `void poner(unsigned char byte)` | Processa um byte de texto: completa sequências UTF-8 de vários bytes, interpreta retorno de carro, quebras de linha, backspace e tabulação a cada 8 colunas, descarta outros controles e escreve os caracteres imprimíveis, traduzindo o conjunto gráfico DEC se estiver ativo. |
| `void escribirGrafico(const std::string & utf8)` | Escreve um glifo UTF-8 na posição do cursor com os atributos vigentes: as marcas de largura zero são anexadas à célula anterior e os glifos de largura dupla ocupam duas células. Ajusta a quebra de linha automática e avança o cursor. |
| `void limpiarMitadAncha(unsigned x,unsigned y)` | Se a célula (`x`, `y`) fizer parte de um glifo de largura dupla, apaga as duas metades para não deixar meio glifo na grade. |
| `void ajustarCursorEscritura(int anchoNecesario)` | Prepara o cursor para escrever um glifo de `anchoNecesario` colunas: se não couber, salta para a linha seguinte (rolando se ele se encontrar na margem inferior) ou, sem quebra automática, mantém-no na borda direita. |
| `void ejecutarCsi(char final)` | Executa uma sequência CSI de acordo com seu caractere final: movimento do cursor, apagamento de tela e linha, inserção e remoção de caracteres e linhas, rolagens, atributos SGR, relatórios de estado e de dispositivo, forma do cursor, tamanho de janela, margens, modos privados (cursor, quebra, visibilidade, colagem, mouse, saída sincronizada, tela alternativa) e salvar ou restaurar o cursor. |
| `void ejecutarSgr(const std::string & cuerpo)` | Interpreta os parâmetros de uma sequência SGR separados por `;` e `:`: reinício, estilos de texto e sua anulação, 16 cores normais e brilhantes, 256 cores e cor RGB em suas variantes com `;` e com `:`, e cores padrão. |
| `void ejecutarOsc()` | Responde às consultas OSC 10 e 11 de cor de primeiro plano e fundo com as cores padrão do terminal; outras sequências OSC são ignoradas. |
| `void limpiarLinea(unsigned modo)` | Apaga parte da linha do cursor com o fundo vigente: do cursor até o final (modo 0), do início até o cursor (1) ou a linha completa (2). |
| `void limpiarPantalla(unsigned modo)` | Apaga parte da tela com o fundo vigente: do cursor até o final (modo 0), do início até o cursor (1), a tela completa (2) ou a tela e o histórico (3). |
| `void borrarCaracteres(unsigned n)` | Apaga `n` células a partir do cursor sem deslocar o restante, limpando os glifos de largura dupla afetados. |
| `void insertarCaracteres(unsigned n)` | Insere `n` células vazias no cursor deslocando o resto da linha para a direita; o que sai pela borda é perdido. |
| `void eliminarCaracteres(unsigned n)` | Remove `n` células no cursor deslocando o restante da linha para a esquerda e preenche o final com células vazias. |
| `void insertarLineas(unsigned n)` | Insere `n` linhas vazias na linha do cursor dentro da região de rolagem, empurrando as seguintes para baixo; não faz nada se o cursor ficar fora das margens. |
| `void eliminarLineas(unsigned n)` | Remove `n` linhas na linha do cursor dentro da região de rolagem, subindo as seguintes e preenchendo embaixo com linhas vazias; não faz nada se o cursor estiver fora das margens. |
| `void desplazarArriba(unsigned lineas)` | Rola para cima a região de rolagem `lineas` vezes preenchendo embaixo com linhas vazias; se a região for a tela principal completa, salva as linhas que saem no histórico (máximo 2000). |
| `void desplazarAbajo(unsigned lineas)` | Rola para baixo a região de rolagem `lineas` vezes preenchendo em cima com linhas vazias. |
| `void indiceReverso()` | Executa o índice reverso (`ESC M`): sobe o cursor uma linha ou, se ele se encontrar na margem superior, desloca a região para baixo. |
| `unsigned indice(unsigned x,unsigned y) const` | Retorna o índice linear da célula (`x`, `y`) na grade, limitando as coordenadas ao tamanho atual. |
| `unsigned parametro(std::size_t indice,unsigned defecto) const` | Retorna o parâmetro numérico `idx` da sequência CSI atual, ou `defecto` se não existir ou valer 0. |
| `std::vector<unsigned> parametros() const` | Retorna os parâmetros numéricos da sequência CSI atual separados por `;`, ignorando o prefixo privado (`?`, `>`, `<`, `=`) e os bytes intermediários finais. |

### `enum TerminalEmulator::FormaCursor`

Forma do cursor solicitada pelo aplicativo com DECSCUSR: `Bloque`, `Subrayado` ou `Barra`.

### `struct TerminalEmulator::Celda`

Célula da grade do terminal: texto UTF-8 do glifo, cores de primeiro plano e de fundo (índice de 256 cores ou RGB), atributos negrito, esmaecido, itálico, sublinhado, inverso e tachado, e se é a segunda metade de um glifo de largura dupla.

### `enum TerminalEmulator::Estado`

Estado da máquina que interpreta os bytes: texto, escape, escape com intermediário, CSI, OSC, DCS e APC, além dos estados de escape dentro de OSC, DCS e APC para detectar o terminador ST.

### `struct TerminalEmulator::Atributos`

Atributos de desenho vigentes aplicados a cada caractere escrito: cores de primeiro plano e de fundo (índice ou RGB) e estilos de texto.

### `struct TerminalEmulator::CursorGuardado`

Posição do cursor e atributos salvos por DECSC ou `CSI s`, com indicador de validade.

## [`Terminal/TerminalEmulator.cpp`](../../FunshiEngineGL/src/Terminal/TerminalEmulator.cpp)

### Funções livres e internas

| Função | Descrição |
|---|---|
| `TerminalEmulator::Celda celdaVacia()` | Retorna uma célula vazia com os atributos padrão (espaço, primeiro plano 7, sem fundo definido). |
| `std::string mapearGraficoDec(char c)` | Converte um caractere do conjunto gráfico DEC Special Graphics em seu glifo UTF-8 (cantos e linhas de caixa, `▒`, `◆`, `·`); os demais caracteres são retornados sem alterações. |
| `std::vector<unsigned> dividirSubparametros(const std::string & token)` | Divide um parâmetro SGR por `:` em subparâmetros numéricos; os vazios valem 0. |

## [`Terminal/TerminalSession.h`](../../FunshiEngineGL/src/Terminal/TerminalSession.h)

### `class TerminalSession`

Sessão de shell sobre um pseudoterminal: inicia o shell no diretório indicado com `TERM=xterm-256color` e `COLORTERM=truecolor` (ConPTY com um Job Object no Windows, `openpty` e `fork` em POSIX), lê sua saída em uma thread própria para um buffer protegido por mutex e permite escrever entrada, redimensioná-la e pará-la. Os detalhes de plataforma ficam em `Impl`.

| Função | Descrição |
|---|---|
| `TerminalSession()` | Construtor: cria o estado interno da sessão sem processo em execução. |
| `~TerminalSession()` | Destrutor: interrompe o shell, aguarda a thread leitora e libera os recursos do pseudoterminal. |
| `TerminalSession(const TerminalSession &) = delete` | Construtor de cópia excluído: `TerminalSession` não pode ser copiado. |
| `TerminalSession & operator =(const TerminalSession &) = delete` | Operador de atribuição por cópia excluído: `TerminalSession` não pode ser atribuído. |
| `bool iniciar(const std::string & shell,const std::string & directorio,unsigned columnas,unsigned filas,std::string & error)` | Para qualquer sessão anterior e dispara `shell` em `directorio` dentro de um pseudoterminal de `columnas` × `filas`, com o ambiente de terminal configurado, e inicia a thread leitora. Retorna `false` com o motivo em `error` se faltar o shell ou o diretório, se este não existir ou se a criação do pseudoterminal ou do processo falhar. |
| `bool escribir(const std::string & texto)` | Escreve o texto completo na entrada do pseudoterminal adquirindo o mutex de controle; no POSIX tenta novamente até 3 vezes diante de `EAGAIN` com esperas curtas e ignora `SIGPIPE`. Retorna `false` se a sessão não estiver ativa ou a escrita falhar. |
| `void redimensionar(unsigned columnas,unsigned filas)` | Altera o tamanho do pseudoterminal (mínimo 1 × 1) com `ResizePseudoConsole` no Windows ou `TIOCSWINSZ` em POSIX, sob o mutex de controle. |
| `std::string leerSalida()` | Retorna e esvazia a saída acumulada pela thread leitora (no máximo o último MiB), adquirindo o mutex de saída. |
| `bool estaActiva() const` | Retorna `true` enquanto o shell estiver em execução e sua saída continuar sendo lida. |
| `void detener()` | Para a sessão: no Windows fecha o pseudoconsole, espera a thread leitora e termina o Job Object se o processo não sair em 2 segundos; no POSIX envia `SIGHUP` ao grupo do shell, espera o leitor com limites de tempo, envia `SIGKILL` se não terminou, fecha o pseudoterminal e coleta o processo filho. Pode bloquear por alguns segundos. |

## [`Terminal/TerminalSessionDetalle.h`](../../FunshiEngineGL/src/Terminal/TerminalSessionDetalle.h)

### `struct TerminalSession::Impl`

Estado interno de `TerminalSession`: buffer de saída e mutex, indicador de atividade, thread leitora e os handles de plataforma (pseudoconsole, pipes, processo e Job Object no Windows; descritor do mestre, PID, sinais de parada e fim de leitura e variável de condição em POSIX).

| Função | Descrição |
|---|---|
| `void leer(HANDLE pipeLectura)` | Loop da thread leitora no Windows: lê blocos de 4 KiB do pipe de saída do ConPTY e os adiciona ao buffer até que ele seja fechado; ao terminar, marca a sessão como inativa. |
| `void leer(int fdTerminal,pid_t pidHijo)` | Loop da thread leitora em POSIX: espera dados com `poll` a cada 50 ms, adiciona o que foi lido ao buffer e, após a parada ser solicitada, continua lendo por até 350 ms e drena o resto. Ao chegar ao fim do arquivo, tenta recolher o processo filho sem bloquear e notifica o fim da leitura. |
| `void drenarResto(int fdTerminal,char * bloque,std::size_t tam)` | Lê o que restar disponível no pseudoterminal, com um limite de 64 KiB e 20 ms, e o acrescenta ao buffer de saída. |

### Funções livres e internas

| Função | Descrição |
|---|---|
| `void agregarSalida(std::mutex & mutex,BufferSalidaTerminal & destino,const char * datos,std::size_t cantidad)` | Adiciona bytes ao `BufferSalidaTerminal` de saída sob o mutex; o buffer conserva o último MiB. |
| `std::wstring convertirAncho(const std::string & texto)` | Converte texto UTF-8 em `std::wstring` com `MultiByteToWideChar`; retorna uma string vazia se a entrada estiver vazia ou não for UTF-8 válido. Existe apenas no Windows. |
| `inline void ignorarSigpipeUnaVez()` | Configura uma única vez no processo que `SIGPIPE` seja ignorado, para que escrever em um pseudoterminal fechado não encerre o programa. |

## [`Terminal/TerminalUnicode.h`](../../FunshiEngineGL/src/Terminal/TerminalUnicode.h)

### Funções livres e internas

| Função | Descrição |
|---|---|
| `inline char32_t decodificarUtf8(const std::string & s)` | Decodifica o primeiro caractere UTF-8 da string e retorna seu código; retorna 0 se estiver vazia e `U+FFFD` se a sequência não for válida ou estiver incompleta. |
| `inline int anchoColumnas(char32_t cp)` | Retorna a largura em colunas de um código Unicode: 0 para controles, marcas combinantes e caracteres de largura zero, 2 para os intervalos do Leste Asiático largos ou de largura completa e emojis principais, e 1 para o restante. |
