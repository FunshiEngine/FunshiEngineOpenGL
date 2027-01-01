# Referência da API — FileManager

[Español](FileManager.md) · [English](FileManager.en.md) · **Português** · [Русский](FileManager.ru.md) · [Deutsch](FileManager.de.md) · [日本語](FileManager.ja.md)

Fachada do explorador de arquivos do editor e serviços de sistema associados. Agrupa `FileManager` (dono da árvore de arquivos do projeto e do estado de seleção), a monitoração de alterações externas em disco, a área de transferência de arquivos do sistema, a recepção de arquivos soltos sobre a janela e a execução de processos externos sem shell.

Cada arquivo de `FunshiEngineGL/src/` aparece com suas classes, structs, uniões e enums; abaixo de cada tipo, uma tabela com todas as suas funções membro. As funções que não pertencem a um tipo (livres, de um namespace ou internas do arquivo) são listadas no final de cada arquivo.

## [`FileManager/Drop/IServicioDrop.h`](../../FunshiEngineGL/src/FileManager/Drop/IServicioDrop.h)

### `class IServicioDrop`

Interface do serviço que recebe arquivos soltos sobre a janela do editor. Recebe a janela como handle opaco, acumula os caminhos soltos em uma fila e permite drená-los a partir do frame da GUI; `ReceptorDropGlfw` a implementa com GLFW.

| Função | Descrição |
|---|---|
| `virtual ~IServicioDrop() = default` | Destrutor virtual padrão. |
| `virtual void registrar(void * ventana) = 0` | Método virtual puro: começa a escutar os arquivos soltos sobre a janela do sistema indicada como handle opaco. |
| `virtual std::vector<std::string> drenar() = 0` | Método virtual puro: retorna os caminhos soltos desde a última chamada e esvazia a fila. |
| `virtual void desregistrar() = 0` | Método virtual puro: deixa de escutar os arquivos soltos sobre a janela. |

## [`FileManager/Drop/ReceptorDropGlfw.h`](../../FunshiEngineGL/src/FileManager/Drop/ReceptorDropGlfw.h)

### `class ReceptorDropGlfw`

Implementação de `IServicioDrop` com GLFW. Instala um callback de drop estático sobre a janela, guarda a instância ativa em uma variável de arquivo e enfileira os caminhos recebidos em um vetor protegido por mutex para que a GUI os drene em seu frame.

| Função | Descrição |
|---|---|
| `~ReceptorDropGlfw()` | Destrutor: chama `desregistrar()` para remover o callback do GLFW e deixar de ser o receptor ativo. |
| `ReceptorDropGlfw()` | Construtor padrão: deixa a fila vazia e sem janela registrada. |
| `ReceptorDropGlfw(const ReceptorDropGlfw &) = delete` | Construtor de cópia excluído: `ReceptorDropGlfw` não pode ser copiado. |
| `ReceptorDropGlfw & operator =(const ReceptorDropGlfw &) = delete` | Operador de atribuição por cópia excluído: `ReceptorDropGlfw` não pode ser copiado. |
| `void registrar(void * ventana) override` | Armazena a janela, marca-se como receptor ativo do arquivo e instala `alSoltar` como callback de drop do GLFW sobre essa janela (no Android não instala callback). |
| `std::vector<std::string> drenar() override` | Adquire o mutex, troca a fila de caminhos pendentes por um vetor vazio e retorna os caminhos acumulados. |
| `void desregistrar() override` | Remove o callback de drop da janela registrada (fora do Android), esquece a janela e deixa de ser o receptor ativo se o era. |
| `static void alSoltar(GLFWwindow * ventana,int conteo,const char ** rutas)` | Callback estático de drop do GLFW: copia os caminhos não nulos recebidos e os enfileira no receptor ativo. Não faz nada se não houver receptor ativo, se a contagem for zero ou se a lista for vazia. |
| `void encolar(const std::vector<std::string> & rutas)` | Acrescenta os caminhos ao final da fila de pendentes sob o mutex. |

## [`FileManager/FileManager.h`](../../FunshiEngineGL/src/FileManager/FileManager.h)

### `class FileManager`

Fachada do explorador de arquivos do editor. É dona do modelo `GestorDeArchivos`, do `FileSystemWatcher` do projeto e do estado de navegação `FileSelection`; expõe as operações de arquivos (criar, copiar, mover, excluir), os serviços de área de transferência e drop injetados pelo editor e operações nativas estáticas (diálogos de seleção, abrir com outro aplicativo, listagem de diretórios e templates de scripts).

| Função | Descrição |
|---|---|
| `explicit FileManager(const std::string & pathProyect,const std::string & rootName="FunshiEngine-DATA")` | Constrói a fachada para o caminho do projeto e o nome da raiz (por padrão, `FunshiEngine-DATA` se vier vazio), cria o `GestorDeArchivos` e, se o caminho não for vazio, um `FileSystemWatcher` sobre ele. O vigilante do explorador não avisa por escritas de conteúdo: a árvore e a grade só mostram caminhos. |
| `~FileManager()` | Destrutor padrão: libera o `GestorDeArchivos` e o `FileSystemWatcher` que possui. |
| `FileManager(const FileManager &) = delete` | Construtor de cópia excluído: `FileManager` não pode ser copiado. |
| `FileManager & operator =(const FileManager &) = delete` | Operador de atribuição por cópia excluído: `FileManager` não pode ser copiado. |
| `FileSelection * getSelection()` | Retorna um ponteiro para o estado de navegação `FileSelection` compartilhado pelos painéis do explorador. |
| `ArbolEnlazado<File * > * getArbol()` | Retorna a árvore de arquivos vigente do `GestorDeArchivos`. |
| `const std::string & getPathProyect() const` | Retorna o caminho do projeto que explora e vigia. |
| `const std::string & getRootName() const` | Retorna o nome da pasta raiz do projeto. |
| `const std::string & getDisplayRootName() const` | Retorna o nome visível da raiz, ou o nome de raiz se não houver nome visível. |
| `void setProyecto(const std::string & nuevoPath,const std::string & nuevoRootName,const std::string & nuevoNombreVisible="")` | Altera a raiz do projeto explorada. Se apenas o nome visível mudar, atualiza-o; se o caminho ou a raiz mudar, cria a pasta em disco, recria o `FileSystemWatcher`, reconstrói a árvore, seleciona a pasta raiz, limpa a navegação diferida e incrementa `contadorCambios`. |
| `void refrescar()` | Varre novamente o disco reconstruindo a árvore se ela mudou e volta a resolver a pasta visível a partir de `rutaVisible`; se ela não existir na árvore nova, seleciona a raiz do projeto. |
| `bool huboCambiosExternos()` | Consulta o `FileSystemWatcher` sobre alterações em disco feitas fora do editor e consome a marca. Retorna `false` se não houver observador. |
| `bool crearCarpeta(const std::string & ruta)` | Cria a pasta de `ruta` delegando para `GestorDeArchivos`. Retorna `true` se tiver sucesso. |
| `bool eliminarCarpeta(const std::string & ruta)` | Remove a pasta de `ruta` delegando para `GestorDeArchivos`. Retorna `true` se tiver sucesso. |
| `bool eliminarArchivo(const std::string & ruta)` | Remove o arquivo de `ruta` delegando para `GestorDeArchivos`. Retorna `true` se tiver sucesso. |
| `bool crearArchivo(const std::string & ruta,const std::string & contenido)` | Cria o arquivo de `ruta` com o `contenido` informado delegando para `GestorDeArchivos`. Retorna `true` se tiver sucesso. |
| `bool copiarCarpeta(const std::string & origen,const std::string & destino)` | Copia a pasta `origen` para `destino` delegando para `GestorDeArchivos`. Retorna `true` se tiver sucesso. |
| `bool copiarArchivo(const std::string & origen,const std::string & destino)` | Copia o arquivo `origen` para `destino` delegando para `GestorDeArchivos`. Retorna `true` se tiver sucesso. |
| `bool renombrar(const std::string & ruta,const std::string & nuevoNombre)` | Renomeia o arquivo ou pasta de `ruta` para `nuevoNombre` delegando a `GestorDeArchivos`. Retorna `true` se for bem-sucedido. |
| `bool mover(const std::string & origen,const std::string & destino)` | Move um arquivo ou pasta para o caminho completo `destino` delegando para `GestorDeArchivos`, que se recusa a sobrescrever um destino existente ou a mover uma pasta para dentro de si mesma. Retorna `true` se teve sucesso. |
| `void setPortapapeles(IServicioPortapapeles * servicio)` | Injeta o serviço de área de transferência do sistema (sem assumir a posse); `nullptr` indica que não há. |
| `IServicioPortapapeles * getPortapapeles() const` | Retorna o serviço de área de transferência injetado, ou `nullptr` se não houver. |
| `void setReceptorDrop(IServicioDrop * servicio)` | Injeta o serviço que recebe arquivos soltos sobre a janela (sem assumir a posse); `nullptr` indica que não há. |
| `IServicioDrop * getReceptorDrop() const` | Retorna o serviço de drop injetado, ou `nullptr` se não houver. |
| `static std::string nombreUnico(const std::string & carpetaDestino,const std::string & nombre)` | Retorna um nome livre em `carpetaDestino` para `nombre`: o mesmo se não existir, ou `cuerpo (N)extensión` com o primeiro N livre entre 1 e 9999. Retorna o nome original se for vazio ou se não encontrar nenhum livre. |
| `Carpeta * buscarCarpetaPorRuta(const std::string & ruta)` | Busca em pré-ordem, na árvore vigente, a pasta com esse caminho completo. Retorna `nullptr` se a árvore for vazia ou se o caminho não existir nela. |
| `static std::string seleccionarCarpetaSistema()` | Abre o diálogo nativo de seleção de pasta (`SHBrowseForFolderA` no Windows, `zenity` no Linux) e bloqueia até que seja fechado. Retorna o caminho escolhido ou uma string vazia se foi cancelado. |
| `static std::string seleccionarArchivoSistema()` | Abre o diálogo nativo de seleção de arquivo (`GetOpenFileNameA` no Windows, `zenity` no Linux) e bloqueia até que seja fechado. Retorna o caminho escolhido ou uma string vazia se foi cancelado. |
| `static bool abrirConAppPredeterminada(const std::string & ruta)` | Abre o caminho com o aplicativo padrão do sistema: `ShellExecuteA` no Windows, ou duplo `fork` e `execl` de `xdg-open` sem shell no Linux. Retorna `false` se a inicialização falhar. |
| `static bool abrirConAppExterna(const std::string & app,const std::string & ruta)` | Inicia o executável `app` passando `ruta` como argumento (`ShellExecuteA` no Windows, duplo `fork` e `execvp` sem shell no Linux, fechando os descritores herdados). Retorna `false` se algum argumento for vazio, se `app` for um caminho não executável ou se a inicialização falhar. |
| `static bool listarDirectorio(const std::string & path,std::vector<EntradaDirectorio> & salida)` | Esvazia `salida` e a preenche com uma `EntradaDirectorio` para cada elemento da pasta, omitindo links simbólicos e entradas com erro. Retorna `false` se a pasta não puder ser aberta. |
| `static std::filesystem::file_time_type mtimeDirectorio(const std::string & path)` | Retorna a data da última escrita do diretório, ou o valor padrão (época) se não for possível lê-la. |
| `static bool esDirectorio(const std::string & path)` | Indica se o caminho é um diretório existente em disco. |
| `static std::string plantillaScript(const std::string & clase,bool esJava)` | Retorna o template de script Java se `esJava` for verdadeiro ou o de C++ caso contrário, delegando para `plantillaScriptLenguaje`. |
| `static std::string plantillaScriptLenguaje(const std::string & clase,const std::string & lenguaje)` | Retorna o código-fonte inicial de um script para a linguagem indicada (`rust`/`rs`, `kotlin`/`kt`, `java`, ou C++ por padrão) usando `clase` como nome da classe; o template C++ usa as macros `FUNSHI_NOMBRE_CLASE` e `FUNSHI_CREAR_COMPORTAMIENTO`. |

### `struct FileManager::EntradaDirectorio`

Entrada de uma listagem de diretório que a grade do explorador desenha: nome, caminho completo, se é pasta e extensão (com o ponto, vazia em pastas).

## [`FileManager/FileManager.cpp`](../../FunshiEngineGL/src/FileManager/FileManager.cpp)

### Funções livres e internas

| Função | Descrição |
|---|---|
| `Carpeta * buscarPreOrden(ArbolEnlazado<File * > * arbol,Position<File * > * current,const std::string & ruta)` | Percorre em pré-ordem a árvore de arquivos a partir de `current` e retorna a primeira `Carpeta` cujo caminho completo (raiz + nome) é igual a `ruta`, comparando como `std::filesystem::path`. Retorna `nullptr` se não a encontrar ou se o nó correspondente não for uma pasta. |
| `std::unique_ptr<FileSystemWatcher> crearVigilanteArbol(const std::string & raiz)` | Cria o `FileSystemWatcher` do explorador sobre `raiz`, com o intervalo padrão e sem vigiar a escrita do conteúdo dos arquivos. |

## [`FileManager/FileSelection.h`](../../FunshiEngineGL/src/FileManager/FileSelection.h)

### `struct FileSelection`

Estado de navegação compartilhado entre os painéis de árvore e de conteúdo do explorador: pasta visível e seu caminho, caminho de navegação adiado que é aplicado no frame seguinte, contador de alterações que força a nova varredura da árvore e flag que solicita a criação de um novo script.

## [`FileManager/FileSystemWatcher.h`](../../FunshiEngineGL/src/FileManager/FileSystemWatcher.h)

### `class FileSystemWatcher`

Monitora o diretório do projeto para detectar alterações feitas fora do editor. No Linux, usa um único descritor `inotify` não bloqueante com um watch por pasta, drenado a partir da thread da GUI; em outras plataformas, compara o `mtime` da raiz a cada `intervalo` (3 s por padrão). Com `vigilarContenido` em `false`, a escrita do conteúdo de um arquivo (`IN_MODIFY`) não conta como mudança; o polling não depende dessa opção.

| Função | Descrição |
|---|---|
| `explicit FileSystemWatcher(const std::string & raiz,std::chrono::milliseconds intervalo=INTERVALO_POLLING_DEFECTO,bool vigilarContenido=true)` | Constrói o monitor para `raiz`. No Linux, abre o `inotify` em modo não bloqueante e adiciona watches a todo o ramo (fica inativo com `fd_ == -1` se falhar); em outras plataformas, guarda o intervalo e o `mtime` atual da raiz. Com `vigilarContenido` em `false` a máscara do `inotify` deixa de fora `IN_MODIFY`. |
| `~FileSystemWatcher()` | Destrutor: fecha o descritor de `inotify` se estiver aberto. |
| `FileSystemWatcher(const FileSystemWatcher &) = delete` | Construtor de cópia excluído: `FileSystemWatcher` não pode ser copiado. |
| `FileSystemWatcher & operator =(const FileSystemWatcher &) = delete` | Operador de atribuição por cópia excluído: `FileSystemWatcher` não pode ser copiado. |
| `bool huboCambiosYConsumir()` | No Linux, drena os eventos de `inotify` e retorna `true` se houve alterações, apagando a marca. Em outras plataformas, quando o intervalo tiver passado, compara o `mtime` da raiz com o anterior e retorna `true` se mudou. |
| `bool tieneVigilanciaNativa() const` | Indica se há um descritor de `inotify` ativo. |
| `bool vigilaContenido() const` | Indica se a escrita do conteúdo de um arquivo conta como mudança. |
| `void aplicarVigilanciaRecursiva()` | Adiciona watches à pasta raiz e a todas as suas subpastas. |
| `void agregarWatch(const std::string & rutaCarpeta)` | No Linux, adiciona um watch do `inotify` sobre a pasta com a máscara de criação, exclusão e movimentação, mais a de modificação de conteúdo se `vigilarContenido` estiver ativo, e registra o descritor de watch associado ao caminho. |
| `void agregarWatchRama(const std::string & raizRama)` | Adiciona um watch à pasta e percorre recursivamente seus subdiretórios adicionando um a cada um. Não faz nada se o caminho for vazio ou se não houver descritor ativo. |
| `void leerEventos()` | Lê todos os eventos disponíveis do descritor de `inotify`: marca que houve alterações, remove os watches que o kernel descartou e adiciona watches às pastas recém-criadas; um estouro da fila também conta como alteração. |

## [`FileManager/Portapapeles/IServicioPortapapeles.h`](../../FunshiEngineGL/src/FileManager/Portapapeles/IServicioPortapapeles.h)

### `class IServicioPortapapeles`

Interface da área de transferência de arquivos do sistema operacional: informa quais arquivos e pastas foram copiados fora do editor e se a área de transferência pode ser consultada. `PortapapelesSistema` a implementa para a plataforma hospedeira.

| Função | Descrição |
|---|---|
| `virtual ~IServicioPortapapeles() = default` | Destrutor virtual padrão. |
| `virtual std::vector<std::string> archivosEnPortapapeles() const = 0` | Método virtual puro: retorna os caminhos absolutos dos arquivos e pastas da área de transferência do sistema, ou um vetor vazio se não houver. |
| `virtual bool disponible(std::string * motivo=nullptr) const = 0` | Método virtual puro: indica se a área de transferência do sistema pode ser consultada; caso contrário, pode escrever a explicação em `motivo` quando não for nulo. |

## [`FileManager/Portapapeles/PortapapelesParsers.h`](../../FunshiEngineGL/src/FileManager/Portapapeles/PortapapelesParsers.h)

### Funções livres e internas

| Função | Descrição |
|---|---|
| `inline std::string decodificarPorcentajes(const std::string & texto)` | Decodifica as sequências `%XX` de uma URI em bytes; um `%` que não seja seguido de dois dígitos hexadecimais é copiado sem alterações. |
| `inline std::string utf16aUtf8(const std::u16string & entrada)` | Converte uma string UTF-16 em UTF-8, combinando pares substitutos e substituindo os substitutos avulsos por U+FFFD. |
| `inline std::string recortar(const std::string & texto)` | Retorna o texto sem espaços nem tabulações no início e no final. |
| `inline std::string rutaDesdeUri(const std::string & uri)` | Converte uma URI `file://` em um caminho do sistema decodificando os percentuais e removendo a barra antes de uma letra de unidade. Retorna uma string vazia se não for uma URI de arquivo ou se apontar para um host diferente de `localhost`. |
| `inline std::vector<std::string> parsearUriList(const std::string & texto)` | Interpreta um `text/uri-list` (uma URI por linha) e retorna os caminhos das linhas que são URIs `file://` válidas, descartando o resto. |
| `inline bool esRutaAbsoluta(const std::string & ruta)` | Indica se o caminho é absoluto: começa com `/` ou `\`, ou tem a forma de unidade do Windows `X:\` ou `X:/`. |
| `inline std::vector<std::string> parsearRutasSeparadas(const std::string & texto)` | Interpreta um texto com um caminho por linha e retorna apenas os caminhos absolutos, recortados e sem retorno de carro. |
| `inline std::vector<std::string> parsearDropFiles(const unsigned char * datos,std::size_t tam)` | Interpreta um bloco `DROPFILES` do Windows (conteúdo de `CF_HDROP`): lê o deslocamento da lista e a flag de texto largo do cabeçalho de 20 bytes e retorna os caminhos ANSI ou UTF-16 (convertidos em UTF-8) até o nulo duplo. Retorna um vetor vazio se os dados forem nulos ou curtos demais. |

## [`FileManager/Portapapeles/PortapapelesSistema.h`](../../FunshiEngineGL/src/FileManager/Portapapeles/PortapapelesSistema.h)

### `class PortapapelesSistema`

Implementação de `IServicioPortapapeles` para a plataforma hospedeira. No Windows, lê o formato `CF_HDROP`; no Linux, lê o texto da área de transferência do GLFW por meio da janela e interpreta URIs ou caminhos simples; no Android, não informa arquivos.

| Função | Descrição |
|---|---|
| `explicit PortapapelesSistema(void * ventana=nullptr)` | Constrói o serviço guardando a janela (`GLFWwindow*` como handle opaco) por meio da qual a área de transferência é consultada no Linux. |
| `PortapapelesSistema(const PortapapelesSistema &) = delete` | Construtor de cópia excluído: `PortapapelesSistema` não pode ser copiado. |
| `PortapapelesSistema & operator =(const PortapapelesSistema &) = delete` | Operador de atribuição por cópia excluído: `PortapapelesSistema` não pode ser copiado. |
| `std::vector<std::string> archivosEnPortapapeles() const override` | Retorna os caminhos de arquivos da área de transferência: no Windows, a partir de `CF_HDROP`; no Linux, interpreta o texto como `text/uri-list` e, se não houver URIs, como caminhos absolutos separados por linhas; no Android, retorna um vetor vazio. |
| `bool disponible(std::string * motivo=nullptr) const override` | Indica se a área de transferência pode ser consultada: no Windows, se houver formato `CF_HDROP`; no Linux, se houver janela associada (caso contrário, escreve o motivo); no Android, sempre `false`. |
| `~PortapapelesSistema() = default` | Destrutor padrão. |

## [`FileManager/Portapapeles/PortapapelesSistema.cpp`](../../FunshiEngineGL/src/FileManager/Portapapeles/PortapapelesSistema.cpp)

### Funções livres e internas

| Função | Descrição |
|---|---|
| `std::vector<std::string> leerPortapapelesWindows(std::string * motivo)` | No Windows, abre a área de transferência, lê o bloco `CF_HDROP` e o interpreta com `parsearDropFiles`. Retorna um vetor vazio se não houver arquivos ou se a área de transferência estiver ocupada, caso em que escreve a explicação em `motivo`. |
| `bool hayPortapapelesWindows(std::string * motivo)` | No Windows, indica se a área de transferência tem o formato `CF_HDROP` disponível. |

## [`FileManager/Procesos/Proceso.h`](../../FunshiEngineGL/src/FileManager/Procesos/Proceso.h)

### Funções livres e internas

| Função | Descrição |
|---|---|
| `inline std::string citar(const std::string & ruta)` | Coloca um argumento entre aspas para a linha de comando do Windows: escapa as aspas internas como `\"` e duplica apenas as barras invertidas finais. |
| `inline std::string lineaDeArgumentos(const std::vector<std::string> & argv)` | Retorna a linha de comando do Windows formada por cada argumento citado com `citar` e separado por um espaço. |
| `inline bool esScriptBatchWindows(const std::string & ejecutable)` | Indica se o executável termina em `.bat` ou `.cmd`, sem diferenciar maiúsculas. |
| `inline std::string lineaParaEjecutableWindows(const std::vector<std::string> & argv)` | Constrói a linha de comando para `CreateProcessW`; se o executável for um script batch, envolve-a em `cmd.exe /d /s /c "..."`. |
| `int ejecutar(const std::vector<std::string> & argv,const std::string & log=std::string (),const std::string & cwd=std::string (),const std::vector<std::pair<std::string,std::string>> & entornoExtra={},bool truncarLog=true,const std::string & stdinArchivo=std::string ())` | Inicia `argv[0]` com seus argumentos sem shell (`CreateProcessW` ou `fork`+`execvp`) e bloqueia até que termine, com log opcional de stdout/stderr, diretório de trabalho, variáveis de ambiente extras e stdin a partir de arquivo. Retorna o código de saída, ou -1 (127 se o `exec` falhar no POSIX) se não iniciou. |
| `int ejecutarConBloque(const std::vector<std::string> & argv,const std::wstring & bloqueEntorno,const std::string & log=std::string (),const std::string & cwd=std::string ())` | Somente Windows: como `ejecutar`, mas com um bloco de ambiente UTF-16 completo já construído. Retorna o código de saída, ou -1 se `argv` estiver vazio ou não iniciou. |
| `int ejecutarCmdCrudo(const std::string & receta,const std::string & log)` | Somente Windows: inicia `cmd.exe` com a receita tal como é, sem colocá-la entre aspas, redireciona a saída para o log e espera que termine. Retorna o código de saída ou -1 se não iniciou. |

## [`FileManager/Procesos/Proceso.cpp`](../../FunshiEngineGL/src/FileManager/Procesos/Proceso.cpp)

### Funções livres e internas

| Função | Descrição |
|---|---|
| `std::wstring ancho(const std::string & texto)` | No Windows, converte uma string de bytes em `std::wstring` com a página de código ativa (`CP_ACP`). Retorna uma string vazia se a entrada for vazia ou se a conversão falhar. |
| `std::wstring bloqueConExtra(const std::vector<std::pair<std::string,std::string>> & entornoExtra)` | No Windows, monta um bloco de ambiente UTF-16 com as variáveis do processo atual mais as de `entornoExtra` (que sobrescrevem), ordenado alfabeticamente e terminado em nulo duplo, pronto para `CreateProcessW`. |
| `int lanzar(const std::wstring & linea,const std::string & log,const std::string & cwd,const wchar_t * bloque,bool truncarLog,const std::string & stdinArchivo=std::string ())` | No Windows, dispara a linha de comando com `CreateProcessW` sem janela, redirecionando stdin a partir de `stdinArchivo` (ou `NUL`) e stdout/stderr para o arquivo de log (truncado ou em modo de acréscimo), e bloqueia até que termine. Retorna o código de saída, ou -1 se não conseguiu abrir os arquivos ou iniciar o processo. |
