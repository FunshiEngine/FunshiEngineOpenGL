# Referência da API — Toolchains

[Español](Toolchains.md) · [English](Toolchains.en.md) · **Português** · [Русский](Toolchains.ru.md) · [Deutsch](Toolchains.de.md) · [日本語](Toolchains.ja.md)

Gerenciamento das ferramentas externas que o motor usa para exportar, compilar scripts e testar no Android. Detecta em disco e no `PATH` o JDK, o SDK e o NDK do Android, Gradle, Kotlin, Rust, o emulador e o scrcpy, baixa-os e instala-os na pasta `Toolchains` dos dados do motor em threads de segundo plano com registro e verificação de espaço, e inicia o emulador, o scrcpy ou a implantação de APK.

Cada arquivo de `FunshiEngineGL/src/` aparece com suas classes, structs, uniões e enums; abaixo de cada tipo, uma tabela com todas as suas funções membro. As funções que não pertencem a um tipo (livres, de um namespace ou internas do arquivo) são listadas no final de cada arquivo.

## [`Toolchains/CatalogoToolchains.h`](../../FunshiEngineGL/src/Toolchains/CatalogoToolchains.h)

### `enum IdToolchain`

Identificador de cada toolchain gerenciável: `AndroidExport`, `EscritorioNativo`, `ScriptingJava`, `ScriptingKotlin`, `ScriptingRust`, `AndroidEmulator` e `Scrcpy`; `Total` indica a quantidade.

### `enum CategoriaToolchain`

Categoria de um toolchain na interface: `Exportacion`, `Scripting` ou `PruebasYEntorno`.

### `enum EstadoToolchain`

Estado de instalação de um toolchain: `NoInstalado`, `Incompleto` ou `Listo`.

### `struct SubDependenciaToolchain`

Componente individual exigido por um toolchain: nome, se foi instalado, se é obrigatório, caminho encontrado e uma descrição breve.

### `struct EstadoSistemaToolchain`

Resultado da varredura de um toolchain: identificador, chave, título, descrição, licença, categoria, estado, resumo, caminho base, caminho do log, espaço necessário em MB, se pode ser instalado ou atualizado a partir do motor e a lista de subdependências.

### `struct ResultadoEspacioDisco`

Resultado da verificação do espaço em disco: se pôde ser consultado, se é suficiente, MB disponíveis e necessários, caminho consultado e mensagem para o usuário.

### `struct DispositivoAndroid`

Dispositivo Android listado pelo `adb`: número de série, estado (`device`, `offline`, `unauthorized`), modelo e se é um emulador.

### Funções livres e internas

| Função | Descrição |
|---|---|
| `inline const char * claveDeToolchain(IdToolchain id)` | Retorna a chave textual do toolchain (`android`, `desktop`, `java`, `kotlin`, `rust`, `emulator` ou `scrcpy`), ou `desconocido`. |
| `inline bool toolchainDesdeClave(const std::string & clave,IdToolchain & out)` | Interpreta uma chave de toolchain, com aliases como `android_export`, `jdk`, `kotlinc`, `rustc` ou `avd`, e a escreve em `out`. Retorna `false` se não for reconhecida. |
| `inline const char * textoEstadoToolchain(EstadoToolchain e)` | Retorna o texto legível do estado: `No instalado`, `Incompleto` ou `Listo`. |
| `inline std::uint64_t espacioRequeridoMBDeToolchain(IdToolchain id)` | Retorna o espaço livre mínimo recomendado em MB para baixar e extrair o toolchain (0 para o de desktop). |
| `inline std::string formatearTamanoMB(std::uint64_t mb)` | Formata uma quantidade de MB como texto: em GB com uma casa decimal a partir de 1024 MB, ou em MB abaixo disso. |

## [`Toolchains/ConsultaDispositivosAdb.h`](../../FunshiEngineGL/src/Toolchains/ConsultaDispositivosAdb.h)

### `class ConsultaDispositivosAdb`

Executa a consulta de dispositivos (`adb devices`) no `MotorHilos` e deixa o resultado para que a janela o recolha em um quadro posterior. Um pedido feito enquanto outra consulta roda não lança uma segunda em paralelo: a que está em curso se repete ao terminar, de modo que o último resultado recolhido é posterior ao último pedido. Se o pool não aceitar a tarefa, a consulta roda na thread que a pede.

| Função | Descrição |
|---|---|
| `explicit ConsultaDispositivosAdb(Consulta consulta,MotorHilos * hilos=nullptr)` | Guarda a função que lista os dispositivos e o pool onde executá-la; com `hilos` nulo usa `MotorHilos::compartido()`. |
| `ConsultaDispositivosAdb(const ConsultaDispositivosAdb &) = delete` | Construtor de cópia excluído: `ConsultaDispositivosAdb` não pode ser copiado. |
| `ConsultaDispositivosAdb & operator =(const ConsultaDispositivosAdb &) = delete` | Operador de atribuição por cópia excluído: `ConsultaDispositivosAdb` não pode ser copiado. |
| `void solicitar()` | Pede uma consulta nova: se há uma em curso, marca que se repita ao terminar; caso contrário, a enfileira no pool ou, se não for possível, a executa na hora. |
| `bool recoger(std::vector<DispositivoAndroid> & destino)` | Se chegou um resultado ainda não recolhido, move-o para `destino` e retorna `true`; caso contrário, deixa `destino` como estava e retorna `false`. |
| `bool enCurso() const` | Indica se há uma consulta pedida que ainda não terminou. |
| `bool huboResultado() const` | Indica se já foi recolhido pelo menos um resultado. |
| `static void correr(const std::shared_ptr<Estado> & estado,const Consulta & consulta)` | Executa a consulta e publica o resultado sob o mutex do estado; se nesse meio-tempo chegou outro pedido, a executa de novo antes de soltar a marca de consulta em curso. |

### `struct ConsultaDispositivosAdb::Estado`

Estado compartilhado entre `ConsultaDispositivosAdb` e a tarefa do pool: mutex, marcas de consulta em curso, repetição pendente, resultado novo e resultado já recolhido, e os dispositivos do último resultado.

## [`Toolchains/GestorToolchains.h`](../../FunshiEngineGL/src/Toolchains/GestorToolchains.h)

### `class GestorToolchains`

Gerenciador de toolchains: detecta o estado de cada toolchain, resolve os caminhos do `adb`, do emulador, do scrcpy, do `sdkmanager` e do `avdmanager`, verifica o espaço em disco e instala ou atualiza cada toolchain em uma thread própria, permitindo várias instalações simultâneas com progresso, cancelamento e log por toolchain. Serializa com mutex o acesso às pastas compartilhadas do JDK e do SDK do Android e expõe uma instância global.

| Função | Descrição |
|---|---|
| `GestorToolchains()` | Cria o gerenciador usando como raiz o diretório de toolchains de `ProjectPaths`. |
| `explicit GestorToolchains(std::string raizToolchains)` | Cria o gerenciador com a raiz de toolchains indicada e inicializa cada slot de tarefa com seu toolchain. |
| `~GestorToolchains()` | Solicita cancelar todas as tarefas e aguarda o término de suas threads. |
| `GestorToolchains(const GestorToolchains &) = delete` | Construtor de cópia excluído: `GestorToolchains` não pode ser copiado. |
| `GestorToolchains & operator =(const GestorToolchains &) = delete` | Operador de atribuição por cópia excluído: `GestorToolchains` não pode ser copiado. |
| `static GestorToolchains & global()` | Retorna a instância global do gerenciador, criada na primeira vez. |
| `const std::string & raizToolchains() const` | Retorna a pasta raiz onde os toolchains são instalados. |
| `std::vector<EstadoSistemaToolchain> escanearTodo() const` | Escaneia os sete toolchains e retorna seu estado. |
| `EstadoSistemaToolchain escanear(IdToolchain id) const` | Detecta de forma síncrona em disco e no `PATH` as subdependências do toolchain, completa título, descrição, licença, categoria, caminhos e resumo, calcula o estado e o espaço necessário para instalá-lo ou atualizá-lo. |
| `std::string rutaAdb() const` | Retorna o caminho do `adb` em `platform-tools` do SDK ou no `PATH`, ou uma string vazia. |
| `std::string rutaEmulator() const` | Retorna o caminho do executável do emulador no SDK ou no `PATH`, ou uma string vazia. |
| `std::string rutaScrcpy() const` | Retorna o caminho do scrcpy na pasta `scrcpy` gerenciada ou no `PATH`, ou uma string vazia. |
| `std::string rutaSdkManager() const` | Retorna o caminho do `sdkmanager` dentro de `cmdline-tools` do SDK ou no `PATH`, ou uma string vazia. |
| `std::string rutaAvdManager() const` | Retorna o caminho do `avdmanager` dentro de `cmdline-tools` do SDK ou no `PATH`, ou uma string vazia. |
| `std::string rutaAvdHome() const` | Retorna a pasta de dispositivos virtuais `android/avd` dentro da raiz de toolchains. |
| `std::string rutaLogDe(IdToolchain id) const` | Retorna o caminho do arquivo de log de downloads do toolchain: `logs/descarga_<clave>.log` dentro da raiz. |
| `std::string leerLogDe(IdToolchain id,std::size_t maxBytes=65536) const` | Retorna no máximo os últimos `maxBytes` do log do toolchain, ou uma string vazia se ele não existir. |
| `bool limpiarLogDe(IdToolchain id) const` | Esvazia o arquivo de log do toolchain, se existir; retorna `false` se não foi possível truncá-lo. |
| `static std::uint64_t espacioRequeridoMB(IdToolchain id)` | Retorna o espaço recomendado em MB para o toolchain segundo o catálogo. |
| `std::uint64_t espacioRequeridoParaInstalacionMB(IdToolchain id,bool actualizar=false) const` | Estima o espaço em MB necessário para instalar ou atualizar o toolchain de acordo com o que já existe (JDK, ferramentas, plataforma 34, NDK, Gradle ou imagem de sistema). |
| `std::uint64_t espacioLibreMB() const` | Retorna os MB livres no disco da raiz de toolchains, ou 0 se não foi possível consultar. |
| `static ResultadoEspacioDisco verificarEspacioEnRuta(const std::string & ruta,std::uint64_t requeridoMB)` | Consulta o espaço disponível no disco de `ruta` (ou do primeiro ancestral existente) e o compara com `requeridoMB`, montando a mensagem correspondente; se não for possível consultar, retorna o resultado como não verificado e suficiente. |
| `ResultadoEspacioDisco verificarEspacioPara(IdToolchain id,bool actualizar=false) const` | Verifica se há espaço para instalar o toolchain somando o reservado pelas outras instalações ativas. |
| `static std::vector<DispositivoAndroid> parsearSalidaAdbDevices(const std::string & salida)` | Interpreta a saída de `adb devices -l` e retorna os dispositivos com número de série, estado, modelo e se são emuladores, ignorando cabeçalhos e linhas de serviço. |
| `std::vector<DispositivoAndroid> listarDispositivosAdb() const` | Executa `adb devices -l` despejando a saída em um temporário próprio da chamada dentro de `logs` (com o id do processo e uma sequência), apaga-o depois de lê-lo e retorna os dispositivos encontrados; retorna uma lista vazia se não houver `adb` ou se o comando falhar. |
| `bool iniciarInstalacion(IdToolchain id,bool actualizar=false)` | Inicia em uma thread nova a instalação ou atualização do toolchain, reservando o espaço estimado e registrando o resultado em seu log e em seu estado. Retorna `false` se o identificador não for válido ou se já houver uma tarefa ativa para ele. |
| `bool instalarSincronico(IdToolchain id,bool actualizar,std::string & mensajeOut,std::vector<std::string> * logOut=nullptr)` | Inicia a instalação, espera que termine e retorna se teve sucesso, com a mensagem final em `mensajeOut` e opcionalmente as linhas de log em `logOut`. |
| `void cancelarTarea()` | Marca todas as tarefas para serem canceladas. |
| `void cancelarTarea(IdToolchain id)` | Marca a tarefa do toolchain indicado para ser cancelada. |
| `EstadoTarea estadoTarea(IdToolchain id) const` | Retorna uma cópia do estado da tarefa do toolchain, lida sob o mutex. |
| `std::vector<EstadoTarea> estadosTareas() const` | Retorna o estado das tarefas ativas ou concluídas. |
| `bool tieneTareaActiva(IdToolchain id) const` | Retorna `true` se houver uma tarefa ativa para o toolchain. |
| `bool tieneAlgunaTareaActiva() const` | Retorna `true` se houver alguma tarefa ativa. |
| `std::size_t cantidadTareasActivas() const` | Retorna a quantidade de tarefas ativas. |
| `std::uint64_t espacioReservadoActivoMB() const` | Retorna a soma do espaço reservado em MB pelas tarefas ativas. |
| `bool lanzarEmulador(const std::string & avd=kNombreAvdPorDefecto,std::string * errorOut=nullptr)` | Dispara em segundo plano o emulador com o dispositivo virtual indicado, ajustando antes seu `config.ini` (partição de dados de 2048 MB e GPU ativada) e redirecionando a saída para um log. Retorna `false` com o motivo em `errorOut` se o emulador não estiver instalado. |
| `bool lanzarScrcpy(const std::string & serial=std::string (),std::string * errorOut=nullptr)` | Dispara o scrcpy em segundo plano, opcionalmente para o dispositivo `serial` e com o caminho do `adb` no ambiente. Retorna `false` com o motivo em `errorOut` se ele não estiver instalado. |
| `bool desplegarApkEnDispositivo(const std::string & rutaApk,const std::string & packageName,const std::string & serial,std::string & mensajeOut)` | Instala o APK com `adb install -r` no dispositivo indicado e, se houver nome de pacote, inicia sua `MainActivity`. Retorna `false` com o motivo em `mensajeOut` se não houver `adb`, o APK não existir ou a instalação falhar. |
| `static std::string urlAndroidCmdlineTools()` | Retorna a URL de download das Android Command-Line Tools para a plataforma atual. |
| `static std::string urlGradlePortable()` | Retorna a URL de download do Gradle 8.7. |
| `static std::string urlJdk17Portable()` | Retorna a URL de download do JDK 17 da Adoptium para a plataforma atual. |
| `static std::string urlKotlinPortable()` | Retorna a URL de download do compilador Kotlin 2.0.21. |
| `static std::string urlScrcpyPortable()` | Retorna a URL de download do scrcpy 5.0.1 para a plataforma atual. |
| `static std::size_t indiceDe(IdToolchain id)` | Retorna o índice do slot do toolchain, ou 0 se ficar fora do intervalo. |
| `void unirHilo(IdToolchain id)` | Aguarda o término da thread do toolchain, se existir, sem manter o mutex durante a espera. |
| `void unirTodosLosHilos()` | Aguarda o término de todas as threads de instalação, sem manter o mutex durante a espera. |
| `bool cancelado(IdToolchain id) const` | Retorna `true` se o cancelamento da tarefa do toolchain foi solicitado. |
| `void registrarLog(IdToolchain id,const std::string & linea)` | Adiciona uma linha ao log em memória da tarefa, mantendo as últimas 200. |
| `void registrarLogArchivo(IdToolchain id,const std::string & logPath,const std::string & linea)` | Adiciona a linha ao log em memória e a anexa ao arquivo de log, criando sua pasta se necessário. |
| `void iniciarArchivoLog(const std::string & logPath,IdToolchain id,bool actualizar)` | Anexa ao arquivo de log um cabeçalho com a data e a hora local, o tipo de operação e a chave do toolchain. |
| `void actualizarProgreso(IdToolchain id,float p,const std::string & etapa)` | Atualiza sob o mutex o progresso, limitado a [0, 1], e a etapa da tarefa. |
| `bool ejecutarReceta(IdToolchain id,bool actualizar,std::string & errorOut)` | Verifica o espaço em disco e executa a instalação correspondente ao toolchain. Retorna `false` com o motivo em `errorOut` para o toolchain de desktop, um desconhecido ou se não houver espaço suficiente. |
| `bool instalarJdk17(IdToolchain origen,std::string & errorOut)` | Baixa e extrai o JDK 17 na pasta `jdk`, esperando se outra instalação do JDK tiver o mutex; se for solicitado como pré-requisito e o JDK já estiver disponível, não faz nada. Retorna `false` com o motivo se for cancelado ou se o download ou a extração falharem. |
| `bool instalarAndroidExport(IdToolchain origen,bool actualizar,std::string & errorOut)` | Instala o toolchain do Android: garante o JDK 17 e, com o mutex do SDK, baixa as Command-Line Tools se faltarem ou se for atualização e executa `sdkmanager` com plataforma 34, build-tools, NDK, CMake e platform-tools (ou `--update`); depois instala o Gradle 8.7. Retorna `false` com o motivo se algum passo falhar. |
| `bool instalarKotlin(std::string & errorOut)` | Baixa e extrai o compilador de Kotlin na pasta `kotlin`. Retorna `false` com o motivo se o download ou a extração falharem. |
| `bool instalarRust(bool actualizar,std::string & errorOut)` | Ao atualizar, executa `rustup update`; se não for o caso ou falhar, baixa o instalador oficial do rustup e o executa com o toolchain estável. Retorna `false` com o motivo se a instalação falhar. |
| `bool instalarAndroidEmulator(bool actualizar,std::string & errorOut)` | Instala a base do SDK se faltar, executa `sdkmanager` com platform-tools, o emulador e a imagem de sistema Android 34 sob o mutex do SDK e cria com `avdmanager` o dispositivo virtual padrão se não existir. Retorna `false` com o motivo se algum passo falhar. |
| `bool instalarScrcpy(std::string & errorOut)` | Baixa e extrai o scrcpy na pasta `scrcpy`. Retorna `false` com o motivo se o download ou a extração falharem. |
| `bool descargarArchivo(IdToolchain id,const std::string & url,const std::string & destino,const std::string & logPath,std::string & errorOut)` | Baixa `url` em `destino` com `curl`, registrando o progresso no log; se falhar, apaga o arquivo parcial. Retorna `false` com o motivo e o final do log se foi cancelado ou o download falhou. |
| `bool extraerArchivo(IdToolchain id,const std::string & archivo,const std::string & dirDestino,const std::string & logPath,std::string & errorOut)` | Extrai o arquivo em `dirDestino` com `unzip` ou `tar` de acordo com a plataforma e a extensão. Retorna `false` com o motivo se foi cancelado ou a extração falhou. |
| `bool ejecutarSdkManager(IdToolchain id,const std::vector<std::string> & paquetes,const std::string & logPath,std::string & errorOut)` | Aceita as licenças do SDK e executa `sdkmanager` com os pacotes indicados sobre a pasta `android` gerenciada, com `ANDROID_HOME` e `JAVA_HOME` configurados. Retorna `false` com o motivo se foi cancelado, não houver `sdkmanager` ou o comando falhar. |

### `struct GestorToolchains::EstadoTarea`

Estado da tarefa de instalação de um toolchain: se ela se encontra ativa ou concluída, se teve sucesso, o toolchain, o progresso entre 0 e 1, a etapa atual, a mensagem final e as últimas linhas de log.

### `struct GestorToolchains::SlotTarea`

Espaço de tarefa por toolchain: seu estado, a flag atômica de cancelamento, a thread de instalação e o espaço reservado.

## [`Toolchains/GestorToolchains.cpp`](../../FunshiEngineGL/src/Toolchains/GestorToolchains.cpp)

### Funções livres e internas

| Função | Descrição |
|---|---|
| `long pidActualToolchains()` | Devolve o identificador do processo atual (`_getpid` no Windows, `getpid` nos demais sistemas). |
| `std::string buscarEjecutableEnPath(const std::vector<const char * > & nombres)` | Busca em cada diretório da variável `PATH` o primeiro arquivo com algum dos nomes dados e retorna seu caminho, ou uma string vazia se não o encontrar. |
| `std::string buscarBinarioRecursivo(const fs::path & raiz,const std::vector<const char * > & nombres,int maxProfundidad=3)` | Busca um arquivo com algum dos nomes em `raiz` ou em sua pasta `bin` e, caso contrário, recursivamente em suas subpastas até `maxProfundidad` níveis; retorna o caminho ou uma string vazia. |
| `std::string leerTextoArchivo(const fs::path & p)` | Retorna o conteúdo completo de um arquivo de texto, ou uma string vazia se não for possível abri-lo. |
| `EstadoToolchain resumirEstado(const std::vector<SubDependenciaToolchain> & subs)` | Resume o estado a partir das subdependências obrigatórias: `Listo` se todas estiverem presentes (ou se não houver nenhuma), `NoInstalado` se nenhuma estiver instalada e `Incompleto` nos demais casos. |
| `bool tieneImagenSistemaAndroid34(const std::string & sdk)` | Retorna `true` se o SDK contiver a imagem de sistema Android 34 `google_apis` x86_64. |
| `std::string buscarAndroidSdk(const fs::path & tcRoot)` | Retorna a pasta `android` gerenciada dentro de `tcRoot` se ela contiver plataformas ou ferramentas do SDK; caso contrário, a raiz do SDK detectada por `ExportadorAndroid`. |
| `std::string buscarNdkEn(const fs::path & sdk)` | Retorna a pasta da versão mais alta, em ordem alfabética, dentro da pasta `ndk` do SDK, ou uma string vazia se não houver nenhuma. |
| `std::string buscarJdk(const fs::path & tcRoot)` | Busca `javac` na pasta `jdk` gerenciada, depois em `JAVA_HOME` e, por último, no `PATH`; retorna seu caminho ou uma string vazia. |
| `std::string buscarGradle(const fs::path & tcRoot)` | Busca o executável do Gradle na pasta `gradle` gerenciada e depois no `PATH`; retorna seu caminho ou uma string vazia. |

## [`Toolchains/InstaladorToolchains.cpp`](../../FunshiEngineGL/src/Toolchains/InstaladorToolchains.cpp)

### Funções livres e internas

| Função | Descrição |
|---|---|
| `std::string leerLogFinal(const fs::path & p)` | Retorna os últimos 1200 caracteres de um arquivo de log, ou uma string vazia se não for possível abri-lo. |
| `std::string detectarJdkGestionado(const fs::path & tcRoot)` | Retorna a pasta do JDK gerenciado dentro de `jdk` (ou de sua primeira subpasta) que contém `bin/javac`, ou uma string vazia se não existir. |
