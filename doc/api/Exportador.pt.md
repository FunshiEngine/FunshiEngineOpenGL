# Referência da API — Exportador

[Español](Exportador.md) · [English](Exportador.en.md) · **Português** · [Русский](Exportador.ru.md) · [Deutsch](Exportador.de.md) · [日本語](Exportador.ja.md)

Exportação de projetos do editor como jogos independentes para Linux, Windows (nativo ou cruzado com MinGW) e Android. Gera e compila um projeto CMake ou Gradle com o runtime do motor, descobre e pré-compila os scripts do projeto, copia cenas, assets e dependências, aplica ícone e assinatura digital e escreve o manifesto `JuegoExportado.json` com o qual o jogo é iniciado.

Cada arquivo de `FunshiEngineGL/src/` aparece com suas classes, structs, uniões e enums; abaixo de cada tipo, uma tabela com todas as suas funções membro. As funções que não pertencem a um tipo (livres, de um namespace ou internas do arquivo) são listadas no final de cada arquivo.

## [`Exportador/ConfigJuegoExportado.h`](../../FunshiEngineGL/src/Exportador/ConfigJuegoExportado.h)

### `struct ConfigJuegoExportado::Datos`

Conteúdo do manifesto `JuegoExportado.json` que acompanha o executável exportado: nome do projeto, se inicia em modo jogo, dimensão do projeto (2D ou 3D), identificador da câmera ativa inicial (-1 para seleção automática) e caminho opcional do ícone relativo ao executável.

### Funções livres e internas

| Função | Descrição |
|---|---|
| `inline std::string rutaPorDefecto(const std::string & dirEjecutable)` | Retorna o caminho de `JuegoExportado.json` dentro da pasta do executável indicada, adicionando o separador final se faltar. |
| `inline bool leer(const std::string & ruta,Datos & datos)` | Lê o manifesto de `ruta` em `datos`; se faltarem `modoJuego`, `dimension` ou `camaraActivaId`, usa `true`, 3D e -1. Retorna `false` se o arquivo não existir, não for um objeto JSON válido ou não trouxer um nome de projeto não vazio. |
| `inline bool leer(const std::string & ruta,std::string & proyecto,bool & modoJuego)` | Lê o manifesto e retorna apenas o nome do projeto e o modo jogo nos parâmetros de saída. Retorna `false` nos mesmos casos que a versão que recebe `Datos`. |
| `inline bool escribir(const std::string & ruta,const Datos & datos)` | Escreve o manifesto em `ruta` como JSON com indentação (projeto, modo de jogo, dimensão, câmera ativa e ícone, se existir). Retorna `false` se o projeto estiver vazio ou não for possível escrever o arquivo. |
| `inline bool escribir(const std::string & ruta,const std::string & proyecto,bool modoJuego)` | Escreve um manifesto com o projeto e o modo de jogo indicados e os demais campos com valores padrão. Retorna `false` se o projeto estiver vazio ou não for possível escrevê-lo. |

## [`Exportador/DescubrimientoScripts.h`](../../FunshiEngineGL/src/Exportador/DescubrimientoScripts.h)

### `struct ScriptDescubierto`

Script do projeto descoberto para a exportação: caminhos absoluto e relativo do fonte, classe, linguagem (`cpp`, `java`, `kotlin` ou `rust`) e nome do target CMake com o qual é compilado.

### Funções livres e internas

| Função | Descrição |
|---|---|
| `std::string nombreTargetSeguro(const std::string & rutaRelativa,const std::string & clase)` | Gera um nome de target CMake válido e determinístico para o par (caminho relativo, classe): `funshi_script_` seguido do hash FNV-1a em hexadecimal do caminho normalizado e da classe, e do nome do arquivo sanitizado. |
| `void extraerReferenciasBinarias(const std::string & rutaArchivo,std::vector<std::pair<std::string,std::string>> & salida)` | Lê um arquivo binário de cena (`.db`) ou prefab e adiciona a `salida` os pares (caminho relativo, classe) de cada componente Script que encontra procurando o marcador binário de script e validando versão, comprimentos, caracteres imprimíveis e extensão suportada. É somente leitura e não faz nada se o arquivo não abrir ou for muito pequeno. |
| `std::vector<ScriptDescubierto> descubrirEnProyecto(const std::string & dirSrcProyecto,const std::string & dirBinariosEscenas)` | Descobre os scripts do projeto combinando as referências das cenas binárias e dos prefabs com os códigos-fonte sob `Scripts/` (e os referenciados em outras pastas de `src`). Retorna uma entrada determinística para cada par (caminho, classe), usando o nome do arquivo como classe se nenhum componente o referenciar; retorna uma lista vazia se a pasta do projeto não existir. |
| `std::string generarBloqueCMakeScriptsCpp(const std::vector<ScriptDescubierto> & scripts,const std::string & engineSrcNorm,const std::string & dirSrcProyectoNorm,bool objetivoWindows)` | Gera o bloco CMake que compila cada script C++ descoberto como biblioteca `MODULE` em `scripts_bin_cpp/` com C++17, os caminhos de inclusão do motor e do projeto, a definição `FUNSHI_NOMBRE_CLASE` e um target agregado `funshi_scripts_export`. Retorna uma string vazia se não houver scripts C++. |

## [`Exportador/DescubrimientoScripts.cpp`](../../FunshiEngineGL/src/Exportador/DescubrimientoScripts.cpp)

### Funções livres e internas

| Função | Descrição |
|---|---|
| `std::string aMinusculas(std::string s)` | Retorna uma cópia de `s` com cada caractere ASCII convertido em minúscula. |
| `std::string lenguajePorExtension(const std::string & ext)` | Retorna a linguagem do script de acordo com sua extensão, sem diferenciar maiúsculas de minúsculas: `"cpp"` para `.cpp`, `.cc` e `.cxx`, `"java"`, `"kotlin"` para `.kt`, `"rust"` para `.rs`, ou uma string vazia se não for um script suportado. |
| `std::string sanitizarIdentificador(const std::string & texto)` | Converte um texto em um identificador válido substituindo por `_` cada caractere que não seja alfanumérico nem `_`, e antepõe `_` se ficar vazio ou começar com um dígito. |
| `std::string escaparCMake(std::string ruta)` | Prepara um caminho para escrevê-lo entre aspas no CMake: converte as barras invertidas em barras normais e escapa `"` e `$` com uma barra invertida. |
| `std::uint32_t fnv1a32(const std::string & texto)` | Calcula o hash FNV-1a de 32 bits do texto. |
| `bool esCadenaImprimible(const char * datos,std::size_t len)` | Indica se os `len` bytes de `datos` são caracteres imprimíveis (sem caracteres de controle nem DEL). |
| `template<typename T> bool leerValor(const std::vector<char> & buf,std::size_t & pos,T & out)` | Copia `sizeof(T)` bytes do buffer a partir de `pos` em `out` e avança `pos`. Retorna `false` se não restarem bytes suficientes. |
| `void escanearArbolBinarios(const fs::path & raiz,const std::string & extensionEsperada,std::vector<std::pair<std::string,std::string>> & refs)` | Percorre recursivamente `raiz` e, para cada arquivo regular com a extensão esperada, adiciona a `refs` as referências (caminho, classe) de scripts encontradas com `extraerReferenciasBinarias`; não faz nada se `raiz` não for um diretório. |

## [`Exportador/EstadoExportacion.h`](../../FunshiEngineGL/src/Exportador/EstadoExportacion.h)

### `class EstadoExportacion`

Estado do diálogo de exportação, que passa pelas fases de configuração, exportação em andamento e resultado. Guarda o progresso, a etapa atual, a última linha do registro ou a mensagem final e o resultado (ainda sem resultado, sucesso ou erro) para que a interface os exiba.

| Função | Descrição |
|---|---|
| `void iniciar()` | Inicia uma exportação: passa para a fase `Exportando`, restabelece o resultado ao valor inicial sem resultado, coloca o progresso em 0, a etapa em "Iniciando..." e apaga a mensagem. |
| `void registrarProgreso(float progreso,const std::string & etapa)` | Registra o progresso (0 a 1) e, se não estiver vazia, a etapa em andamento. |
| `void registrarLog(const std::string & mensaje)` | Armazena a linha do registro do exportador como mensagem visível, substituindo a anterior. |
| `void finalizar(bool exito,const std::string & mensaje)` | Passa para a fase `Resultado` com sucesso ou erro: com sucesso define o progresso em 1 e a etapa "Completado", com erro a etapa "Error", e salva a mensagem se não estiver vazia. |
| `void reiniciar()` | Volta à fase de configuração e descarta progresso, etapa, mensagem e resultado. |
| `Fase fase() const` | Retorna a fase atual. |
| `Resultado resultado() const` | Retorna o resultado da exportação. |
| `bool exportando() const` | Indica se a exportação se encontra em andamento. |
| `bool terminado() const` | Indica se a exportação terminou e se encontra na fase de resultado. |
| `bool hayMensaje() const` | Indica se há uma mensagem para mostrar. |
| `const std::string & mensaje() const` | Retorna a mensagem atual: a última linha do registro ou a mensagem final. |
| `float progreso() const` | Retorna o progresso da exportação entre 0 e 1. |
| `const std::string & etapa() const` | Retorna o texto da etapa em andamento. |

### `enum EstadoExportacion::Fase`

Fase do diálogo de exportação: `Configuracion` (formulário), `Exportando` (em andamento) e `Resultado` (concluída, com sua mensagem final).

### `enum EstadoExportacion::Resultado`

Resultado de uma exportação: `Exito`, `Error` ou o valor inicial, que indica que ainda não há resultado.

## [`Exportador/ExportadorAndroid.h`](../../FunshiEngineGL/src/Exportador/ExportadorAndroid.h)

### `struct ConfigAndroidExportacion`

Opções de exportação para Android: nome do pacote, código e nome da versão, SDK mínimo e alvo, ABIs, orientação, compilação debug ou release, APK ou AAB, implantação opcional em um dispositivo via adb, geração apenas do projeto Gradle, ícone do launcher e assinatura com keystore.

### `struct EntornoAndroid`

Caminhos detectados do ambiente de compilação Android: raiz do SDK, raiz do NDK e executável do Gradle.

| Função | Descrição |
|---|---|
| `bool tieneSdk() const` | Indica se foi detectado um SDK do Android. |
| `bool tieneNdk() const` | Indica se foi detectado um NDK do Android. |
| `bool tieneGradle() const` | Indica se foi detectado um executável do Gradle. |
| `bool listoParaCompilarApk() const` | Indica se SDK, NDK e Gradle, necessários para compilar o APK localmente, ficam disponíveis. |

### Funções livres e internas

| Função | Descrição |
|---|---|
| `EntornoAndroid detectarEntorno()` | Detecta o ambiente Android procurando o SDK em `Toolchains/android` do motor, em `ANDROID_SDK_ROOT` ou `ANDROID_HOME` e na pasta `Android/Sdk` do usuário; o NDK dentro do SDK ou em `ANDROID_NDK_HOME` ou `ANDROID_NDK_ROOT`; e o Gradle em `Toolchains/gradle` ou no `PATH`. Retorna os caminhos encontrados, vazios se faltarem. |
| `bool validarPackageName(const std::string & pkg)` | Valida que o nome de pacote tenha pelo menos dois segmentos separados por pontos e que cada um seja um identificador Java válido (começa com letra ou `_` e contém apenas alfanuméricos ou `_`). |
| `std::string buscarApkGenerado(const std::string & directorioSalida,bool preferirDebug=true)` | Busca o `.apk` gerado em `app/build/outputs/apk` do projeto Gradle, tentando primeiro os caminhos debug ou release conforme `preferirDebug` e depois qualquer `.apk` na pasta. Retorna seu caminho ou uma string vazia. |
| `bool generarProyectoGradle(const std::string & nombreProyecto,const std::string & nombreApp,const std::string & directorioSalida,const std::string & raizEngine,const ConfigAndroidExportacion & cfg,const std::function<void (const std::string &)> & logFn,std::string & errorOut)` | Gera em `directorioSalida` um projeto Android completo: arquivos Gradle, propriedades, assinatura e ícone opcionais, `AndroidManifest.xml`, `MainActivity.kt` com `GameActivity` e ponte WebView, `CMakeLists.txt` do NDK, e copia cenas, configuração de entrada e desempenho, assets, scripts, o manifesto do jogo e um índice de assets. Retorna `false` com o motivo em `errorOut` se o pacote não for válido ou não for possível criar os arquivos. |
| `bool exportar(const std::string & nombreProyecto,const std::string & nombreApp,const std::string & directorioSalida,const std::string & raizEngine,const ConfigAndroidExportacion & cfg,const std::string & rutaLog,const std::function<void (const std::string &)> & logFn,const std::function<void (float,const std::string &)> & progresoFn,std::string & errorOut)` | Exporta para Android: gera o projeto Gradle e, se não foi solicitado apenas o projeto e o ambiente tiver SDK, NDK e Gradle, executa a tarefa do Gradle correspondente (`assembleDebug`, `assembleRelease` ou `bundleRelease`) e opcionalmente instala e abre o APK em um dispositivo. Informa o progresso pelos callbacks e retorna `false` com o motivo em `errorOut` se alguma etapa falhar. |

## [`Exportador/ExportadorAndroid.cpp`](../../FunshiEngineGL/src/Exportador/ExportadorAndroid.cpp)

### Funções livres e internas

| Função | Descrição |
|---|---|
| `std::string escaparRutaCMake(const std::string & ruta)` | Retorna o caminho com as barras invertidas substituídas por barras normais para usá-lo no CMake. |
| `bool escribirArchivo(const fs::path & ruta,const std::string & contenido)` | Escreve `contenido` em `ruta` em modo binário, criando as pastas pai. Retorna `true` se a escrita foi correta. |
| `std::string rutaPaqueteJava(const std::string & pkg)` | Converte um nome de pacote Java (`com.ejemplo.juego`) em seu caminho de pastas substituindo os pontos por `/`. |
| `std::string buscarNdkEnSdk(const fs::path & sdk)` | Busca dentro de `<sdk>/ndk` as versões instaladas do NDK e retorna o caminho da última em ordem alfabética, ou uma string vazia se não houver nenhuma. |
| `std::string buscarGradleEnPath()` | Busca o executável do Gradle nas pastas da variável `PATH` (`gradle.bat`, `gradle.cmd` ou `gradle.exe` no Windows e `gradle` em outros sistemas) e retorna seu caminho, ou uma string vazia. |
| `std::string buscarGradleEnDir(const fs::path & raiz)` | Busca o executável do Gradle em `<raiz>/bin` ou, se não estiver lá, no `bin` da subpasta mais recente em ordem alfabética. Retorna seu caminho ou uma string vazia. |
| `std::string buscarJdkEnDir(const fs::path & raiz)` | Retorna a pasta de um JDK (a que contém `bin/javac`) que seja `raiz` ou uma de suas subpastas diretas, ou uma string vazia se não a encontrar. |
| `std::string buscarJdkCompatibleGradle()` | Busca um JDK compatível com o Gradle: primeiro o gerenciado pelo motor em `Toolchains/jdk` e, fora do Windows, caminhos habituais de JDK 17 e 21 do sistema. Retorna a pasta do JDK ou uma string vazia. |
| `std::string orientacionManifest(const std::string & orientacion)` | Traduz a orientação configurada para o valor de `screenOrientation` do manifesto Android: `"portrait"`, `"fullSensor"` para `"sensor"` e `"sensorLandscape"` em qualquer outro caso. |

## [`Exportador/ExportarEscenas.h`](../../FunshiEngineGL/src/Exportador/ExportarEscenas.h)

### `struct ExportarEscenas::Resultado`

Resultado da cópia das cenas para uma exportação: quantidade de cenas copiadas e câmera ativa da cena inicial (-1 se não for conhecida).

### Funções livres e internas

| Função | Descrição |
|---|---|
| `bool copiar(const std::string & nombreProyecto,const std::string & carpetaScenes,const std::function<void (const std::string &)> & log,Resultado & out,std::string & error)` | Copia cada cena salva do projeto para `<carpetaScenes>/<id>/` (`Scene.db` e a pasta `SceneDir`) e escreve o índice de cenas exportado com suas câmeras ativas. Omite com aviso as cenas não salvas; retorna `false` com o motivo em `error` se a cena inicial não tiver arquivos ou se alguma cópia ou escrita falhar. |

## [`Exportador/ExportarEscenas.cpp`](../../FunshiEngineGL/src/Exportador/ExportarEscenas.cpp)

### Funções livres e internas

| Função | Descrição |
|---|---|
| `std::map<std::string,int> camarasDelProyecto(const std::string & nombreProyecto)` | Retorna, a partir da configuração salva do projeto, a câmera ativa de cada cena por identificador, usando os campos da cena aberta para essa cena. |

## [`Exportador/GameExporter.h`](../../FunshiEngineGL/src/Exportador/GameExporter.h)

### `class GameExporter`

Exportador de jogos independentes: conforme a plataforma, gera um projeto CMake (com cache persistente), compila o runtime do motor, o jogo e seus scripts C++ e empacota executável, assets, cenas, dependências, ícone, assinatura e manifesto na pasta de saída; para Android, delega a `ExportadorAndroid`. É executado no pool de threads do motor ou em uma thread própria e informa por callbacks.

| Função | Descrição |
|---|---|
| `static std::vector<Plataforma> plataformasDisponibles()` | Retorna as plataformas para as quais se pode exportar a partir do sistema atual: Windows e Android no Windows; Linux, Windows (compilação cruzada com MinGW) e Android nos demais. |
| `static const char * etiquetaPlataforma(Plataforma plataforma)` | Retorna o rótulo da plataforma para o menu do diálogo, localizado para Linux e Windows de acordo com o sistema hospedeiro. |
| `explicit GameExporter(const Config & cfg)` | Construtor: copia a configuração e completa o nome do projeto a partir de seu caminho, ou o caminho a partir do nome, se faltar um dos dois. |
| `~GameExporter()` | Destrutor: aguarda o término da exportação em andamento, seja unindo sua thread própria ou esperando com a variável de condição se ela roda no pool de threads. |
| `void iniciar()` | Dispara a exportação em segundo plano sem bloquear o editor: espera que termine uma exportação anterior, reinicia o estado e enfileira `runExportacion` no pool de threads se configurado (finalizando com erro se ele não a aceitar) ou a executa em uma thread própria. |
| `bool haTerminado() const` | Indica se a exportação terminou; usado para consultar o estado a partir do editor. |
| `std::string mensajeFinal() const` | Retorna a mensagem final da exportação, vazia enquanto não termina; adquire o mutex de estado. |
| `void setMotorHilos(MotorHilos * motor)` | Atribui o pool de threads do motor onde a exportação é executada; sem pool, usa-se uma thread própria. |
| `static std::vector<std::string> directoriosDeDependencias(const std::string & buildDir,bool windows)` | Retorna as pastas onde procurar as DLLs do jogo: a do compilador com que o motor foi compilado, as do `PATH`, as do diretório de build e bibliotecas habituais do Linux. |
| `static bool esDllDelSistema(const std::string & dll)` | Indica se a DLL faz parte do Windows (lista de bibliotecas do sistema, `opengl32.dll`, `dbghelp.dll` e conjuntos `api-ms-win-*`) e, portanto, não é copiada; compara sem diferenciar maiúsculas de minúsculas. |
| `static std::string buscarDependencia(const std::vector<std::string> & directorios,const std::string & dll)` | Retorna o primeiro caminho, entre as pastas indicadas, onde a DLL existe, ou uma string vazia se não a encontrar. |
| `static std::vector<std::pair<std::string,std::string>> cierreDeDependencias(const std::string & rutaEjecutable,const BuscadorDll & buscador)` | Calcula o fechamento de dependências do executável: lê suas importações PE e, recursivamente, as de cada DLL encontrada, omitindo as do sistema e as repetidas. Retorna pares (nome da DLL, caminho de origem), com caminho vazio se não foi encontrada. |
| `static std::string rutaLogExportacion()` | Reserva e retorna o caminho do arquivo de rastreamento desta exportação (`Exportacion_<fechaUTC>.log`, com sufixo numérico se já existir) na pasta de logs do motor, criando-o vazio. Retorna uma string vazia se não conseguir criar nenhuma pasta. |
| `static std::string directorioBuildTemporal()` | Cria e retorna um diretório de compilação único `funshi_export_<fechaUTC>_<n>` na pasta temporária do sistema, reservando-o com uma criação atômica. |
| `void runExportacion()` | Executa `runExportacionInterna` capturando qualquer exceção e, se ocorrer, finaliza a exportação com uma mensagem de erro. |
| `void runExportacionInterna()` | Realiza a exportação: cria o rastreamento, valida ícone e assinatura, e para Android delega a `ExportadorAndroid::exportar`; para desktop descobre os scripts, prepara o cache de build, gera o projeto CMake, compila o runtime e o jogo, copia assets e dependências e empacota a distribuição, informando o progresso e chamando `finalizar` com o resultado. |
| `bool generarProyectoCMake(const std::string & buildDir)` | Escreve em `buildDir` o `CMakeLists.txt` do jogo (somente se mudou) a partir de um modelo com o runtime do motor em Release, as opções de Java, interface web e CEF, o executável com seu ícone e os scripts C++, e o arquivo de toolchain MinGW se a compilação for cruzada para Windows. Retorna `false` se não encontrar a raiz do motor ou não conseguir escrever. |
| `bool compilarEngineRuntime(const std::string & buildDir)` | Configura o projeto com CMake (com Ninja e ccache se estiverem disponíveis e o cache for novo, e o toolchain MinGW ao compilar de forma cruzada) e compila o target `funshi_engine`, enviando a saída para o rastro. Retorna `true` se ambos os processos terminarem bem. |
| `bool compilarJuego(const std::string & buildDir)` | Compila o target do executável do jogo e, se houver scripts C++, o target `funshi_scripts_export`, em paralelo e com a saída no rastro. Retorna `false` se a compilação falhar. |
| `bool copiarAssetsYDependencias(const std::string & buildDir)` | Copia para a pasta de saída o necessário para o jogo: cenas, `InputActions.json`, `Rendimiento.json`, os assets do projeto de forma incremental, a fonte do texto dos Canvas com sua licença, as dependências de runtime e, se forem usados scripts Kotlin, a biblioteca padrão do Kotlin. Retorna `false` se a cópia de cenas ou de assets falhar. |
| `bool copiarDependenciasRuntime(const std::string & buildDir)` | Copia as bibliotecas de que o jogo precisa: no Windows o fechamento de dependências do executável e dos scripts C++ junto ao `.exe`, e no Linux um conjunto fixo de `.so` em `lib/`. Informa no rastro as que não encontra ou não consegue copiar e retorna `true`. |
| `bool empaquetarScriptsPrecompilados(const std::string & buildDir)` | Copia os binários dos scripts C++ pré-compilados para `scripts_bin/cpp/` da saída e escreve o manifesto de scripts pré-compilados com sua versão de runtime e plataforma. Retorna `false` se faltar algum binário ou se uma cópia ou escrita falhar. |
| `bool empaquetarDistribucion(const std::string & buildDir)` | Copia o executável para a pasta de saída (removendo símbolos com `strip` no Linux), empacota os scripts pré-compilados, copia o ícone e gera o lançador `.desktop` no Linux, assina o executável se estiver habilitado e escreve `JuegoExportado.json` com a dimensão e a câmera da cena inicial. Retorna `false` se alguma etapa obrigatória falhar. |
| `std::string obtenerExtensionEjecutable() const` | Retorna o nome de arquivo do executável do jogo, com `.exe` se a plataforma for Windows. |
| `void log(const std::string & msg)` | Registra uma mensagem da exportação: envia-a ao callback `onLog`, imprime-a na saída padrão e a adiciona ao arquivo de rastreamento, se existir. |
| `void progreso(float p,const std::string & etapa)` | Informa o progresso e a etapa atual ao callback `onProgreso`, se existir. |
| `void finalizar(bool ok,const std::string & msg)` | Conclui a exportação: salva o sucesso e a mensagem final (com o caminho do rastro), marca a exportação como concluída, invoca `onFinalizado`, marca a exportação como não em andamento e notifica quem espera na variável de condição. |

### `enum GameExporter::Plataforma`

Plataforma de destino da exportação: `Linux`, `Windows` ou `Android`.

### `struct GameExporter::Config`

Configuração de uma exportação: caminho e nome do projeto, nome do executável e da pasta exportada, plataforma, diretório de saída, ícone, assinatura, opções de Android e os callbacks de registro, progresso e conclusão.

## [`Exportador/GameExporter.cpp`](../../FunshiEngineGL/src/Exportador/GameExporter.cpp)

### Funções livres e internas

| Função | Descrição |
|---|---|
| `bool hostEsWindows()` | Indica se o motor foi compilado para Windows, que é o sistema anfitrião onde ele é executado. |
| `std::string raizDelEngine()` | Retorna a raiz dos fontes do motor para o projeto de exportação: a definida na compilação (`FUNSHI_ENGINE_SOURCE_DIR`) se contiver `CMakeLists.txt` ou, caso contrário, a que `RaizEngine::buscar` encontra subindo a partir da pasta do executável, com barras normais. |
| `bool proyectoUsaInterfazHtml(const std::string & nombreProyecto)` | Indica se a pasta `src` do projeto contém algum arquivo `.html` ou `.htm`, ou seja, se o jogo usa interfaces HTML. |
| `void copiarRuntimeCef(const std::string & salida)` | Copia para a pasta de saída os arquivos do runtime do CEF presentes junto ao executável do editor (bibliotecas, dados e pacotes de recursos) e a pasta `locales`. |
| `bool copiarArchivoIncremental(const fs::path & src,const fs::path & dst,std::error_code & ec)` | Copia `src` para `dst` somente se o destino não existir ou diferir em tamanho ou data de modificação, criando as pastas e conservando a data original. Retorna `false` se a cópia falhar. |
| `bool esNombreExcluidoExport(const std::string & nombre,bool omitirScriptsDir)` | Indica se um arquivo ou pasta deve ser excluído da exportação: nomes vazios, `.git`, `.svn`, `.DS_Store`, pastas de simulação, arquivos `.tmp` e `.bak`, e `Scripts` se `omitirScriptsDir` for `true`. |
| `bool copiarArbolIncremental(const fs::path & raizSrc,const fs::path & raizDst,bool omitirScriptsDir,std::string & errorOut)` | Copia de forma incremental a árvore `raizSrc` para `raizDst` omitindo os nomes excluídos (a pasta `Scripts` apenas no primeiro nível, se solicitado). Retorna `true` se não houver origem ou se todos os arquivos foram copiados, e `false` com o motivo em `errorOut` se uma cópia falhar. |
| `bool escribirSiCambio(const fs::path & ruta,const std::string & contenido)` | Escreve `contenido` em `ruta` somente se o arquivo não existir ou seu conteúdo for diferente, para não alterar sua data de modificação. Retorna `false` se não conseguir escrever. |
| `bool existeHerramientaEnPath(const char * nombre)` | Indica se existe um executável com esse nome (ou com `.exe` no Windows) em alguma pasta do `PATH`. |
| `std::string flagParalelismoBuild()` | Retorna a opção `-j<n>` para compilar em paralelo com tantos trabalhos quantas threads de hardware houver (pelo menos 1). |
| `std::string directorioBuildPersistente(GameExporter::Plataforma plataforma,bool usaHtml,bool habilitarCef,bool usaJava)` | Retorna a pasta de cache de compilação persistente dentro de `CacheExportacion`, cujo nome combina a plataforma e se são usadas interfaces web, CEF e Java. |
| `void reemplazarTodo(std::string & texto,const std::string & busqueda,const std::string & reemplazo)` | Substitui em `texto` todas as ocorrências de `busqueda` por `reemplazo`; não faz nada se `busqueda` for vazio. |

## [`Exportador/IconoYFirmaExportacion.h`](../../FunshiEngineGL/src/Exportador/IconoYFirmaExportacion.h)

### `struct ConfigIconoExportacion`

Configuração do ícone do jogo exportado: caminho para uma imagem `.png`, `.ico`, `.jpg` ou `.bmp` (vazio para não usar ícone). No Windows é embutido no `.exe`, no Linux é copiado junto ao binário com um lançador `.desktop` e no Android é instalado nos recursos `mipmap`.

### `struct ConfigFirmaExportacion`

Configuração da assinatura digital do jogo exportado: no Windows, certificado PKCS#12 com senha e servidor de carimbo de tempo para Authenticode; no Linux, chave GPG para a assinatura separada; e no Android, keystore com senhas e alias para a assinatura release.

### Funções livres e internas

| Função | Descrição |
|---|---|
| `bool validarIcono(const ConfigIconoExportacion & icono,bool esAndroid,std::string & errorOut)` | Valida o ícone: um caminho vazio é válido; caso contrário, o arquivo deve existir e ser um PNG legível no Android, ou um `.ico` válido ou uma imagem legível no desktop. Retorna `false` com o motivo em `errorOut` se não cumprir. |
| `bool validarFirma(bool esWindows,bool esAndroid,const ConfigFirmaExportacion & firma,std::string & errorOut)` | Valida a configuração de assinatura se estiver habilitada: no Android exige um keystore existente e um alias, no Windows um certificado existente e no Linux não exige nada. Retorna `false` com o motivo em `errorOut` se faltar algo. |
| `bool esArchivoIcoValido(const std::string & ruta)` | Indica se o arquivo começa com um cabeçalho de ícone do Windows válido (reservado 0, tipo 1 e pelo menos uma imagem). |
| `bool generarArchivoIco(const std::string & rutaOrigen,const std::string & rutaDestinoIco,std::string & errorOut)` | Gera um `.ico` do Windows de 32 bits BGRA a partir de uma imagem, escalando-a para que não exceda 256 × 256, ou copia o arquivo se já for um `.ico` válido. Retorna `false` com o motivo em `errorOut` se a imagem não existir, não puder ser carregada ou o resultado não puder ser escrito. |
| `bool generarArchivoRcIcono(const std::string & nombreArchivoIco,const std::string & rutaRcDestino,std::string & errorOut)` | Escreve o script de recursos do Windows (`.rc`) que vincula o ícone indicado ao executável. Retorna `false` com o motivo em `errorOut` se não conseguir criar o arquivo. |
| `bool escribirLanzadorLinuxDesktop(const std::string & directorioSalida,const std::string & nombreApp,const std::string & nombreEjecutable,const std::string & nombreArchivoIcono,std::string & errorOut)` | Escreve na pasta de saída um lançador `<ejecutable>.desktop` com o nome da aplicação, os caminhos absolutos do binário, a pasta de trabalho e o ícone, e lhe dá permissões de execução. Retorna `false` com o motivo em `errorOut` se não conseguir escrevê-lo. |
| `bool instalarIconoAndroid(const std::string & rutaIconoPng,const std::string & directorioRes,std::string & errorOut)` | Copia o ícone PNG como `ic_launcher.png` e `ic_launcher_round.png` em cada pasta `mipmap-*` de densidade dentro de `directorioRes`. Retorna `false` com o motivo em `errorOut` se o ícone não existir ou alguma cópia falhar. |
| `bool firmarEjecutableWindows(const std::string & rutaExe,const ConfigFirmaExportacion & firma,const std::string & rutaLog,std::string & errorOut)` | Assina um executável do Windows com Authenticode, usando `signtool` no Windows ou `osslsigncode` em outros sistemas (sobre um arquivo temporário que depois substitui o original), com o certificado, a senha e o carimbo de tempo configurados. Retorna `false` com o motivo em `errorOut` se a assinatura não for válida, faltar a ferramenta ou o processo falhar. |
| `bool firmarEjecutableLinux(const std::string & rutaExe,const ConfigFirmaExportacion & firma,const std::string & rutaLog,std::string & errorOut)` | Assina um executável do Linux escrevendo `<exe>.sha256` com seu resumo SHA-256 e `<exe>.asc` com uma assinatura GPG separada, usando a chave configurada ou a padrão. Retorna `false` com o motivo em `errorOut` se faltar o executável ou `gpg`, ou se alguma etapa falhar. |
| `bool calcularSha256Archivo(const std::string & rutaArchivo,std::string & hexOut,std::string & errorOut)` | Calcula o SHA-256 do arquivo lendo-o em blocos de 8 KiB e o retorna em `hexOut` em hexadecimal minúsculo. Retorna `false` com o motivo em `errorOut` se não conseguir abrir o arquivo. |

## [`Exportador/IconoYFirmaExportacion.cpp`](../../FunshiEngineGL/src/Exportador/IconoYFirmaExportacion.cpp)

### `class IconoYFirmaExportacion::(anônimo)::Sha256`

Implementação de SHA-256 (FIPS 180-4) que processa dados em blocos de 64 bytes e produz o resumo em hexadecimal; é usada para gerar arquivos `.sha256` sem ferramentas externas.

| Função | Descrição |
|---|---|
| `void actualizar(const std::uint8_t * datos,std::size_t largo)` | Adiciona bytes ao bloco em andamento e comprime cada bloco completo de 64 bytes, atualizando o total de bits processados. |
| `std::string finalizarHex()` | Aplica o preenchimento final com o comprimento total em bits, comprime os últimos blocos e retorna o resumo de 256 bits como 64 caracteres hexadecimais em minúsculas. |
| `static std::uint32_t rotr(std::uint32_t x,std::uint32_t n)` | Retorna `x` rotacionado `n` bits para a direita. |
| `void comprimir(const std::uint8_t * b)` | Aplica a função de compressão do SHA-256 a um bloco de 64 bytes: expande o bloco para 64 palavras, executa as 64 rodadas e soma o resultado ao estado. |

### Funções livres e internas

| Função | Descrição |
|---|---|
| `std::string extensionMinusculas(const std::string & ruta)` | Retorna a extensão do caminho em minúsculas, incluído o ponto. |
| `void escribirU16LE(std::vector<std::uint8_t> & out,std::uint16_t v)` | Acrescenta ao vetor um inteiro de 16 bits em little-endian. |
| `void escribirU32LE(std::vector<std::uint8_t> & out,std::uint32_t v)` | Acrescenta ao vetor um inteiro de 32 bits em little-endian. |
| `std::string buscarEnPath(const std::vector<std::string> & nombres)` | Busca nas pastas do `PATH` o primeiro arquivo que coincida com algum dos nomes indicados e retorna seu caminho, ou uma string vazia. |

## [`Exportador/ImportacionesPE.h`](../../FunshiEngineGL/src/Exportador/ImportacionesPE.h)

### `class ImportacionesPE`

Leitor da tabela de importações de um executável PE do Windows que obtém os nomes das DLLs das quais ele depende, para que o exportador as copie junto ao jogo. Apenas lê o arquivo e não depende da plataforma.

| Função | Descrição |
|---|---|
| `static std::vector<std::string> leer(const std::string & rutaEjecutable)` | Lê o arquivo completo e retorna os nomes das DLL que ele importa, sem repetir e na ordem do arquivo; retorna uma lista vazia se não for possível lê-lo. |
| `static std::vector<std::string> leer(const std::vector<unsigned char> & datos)` | Interpreta os bytes de um executável PE32 ou PE32+ (cabeçalhos DOS, PE e opcional, seções e descritores de importação) e retorna os nomes das DLL importadas sem repetir. Retorna uma lista vazia se não for um PE válido ou não tiver tabela de importações. |

## [`Exportador/ImportacionesPE.cpp`](../../FunshiEngineGL/src/Exportador/ImportacionesPE.cpp)

### `struct (anônimo)::Seccion`

Seção de um executável PE com seu endereço e tamanho virtuais e sua posição e tamanho no arquivo, usada para converter endereços virtuais em deslocamentos.

### Funções livres e internas

| Função | Descrição |
|---|---|
| `std::uint16_t leerU16(const std::vector<unsigned char> & datos,std::size_t offset,bool & ok)` | Lê um inteiro de 16 bits little-endian em `offset`; se sair do buffer, coloca `ok` em `false` e retorna 0. |
| `std::uint32_t leerU32(const std::vector<unsigned char> & datos,std::size_t offset,bool & ok)` | Lê um inteiro de 32 bits little-endian em `offset`; se sair do buffer, coloca `ok` em `false` e retorna 0. |
| `bool rvaAOficio(const std::vector<Seccion> & secciones,std::uint32_t rva,std::size_t & offset)` | Converte um endereço virtual relativo (RVA) em um deslocamento do arquivo usando a seção que o contém. Retorna `false` se o RVA não cair em nenhuma seção ou ficar fora dos dados em disco. |
| `std::string leerCadena(const std::vector<unsigned char> & datos,std::size_t offset)` | Retorna a string ASCII terminada em nulo que começa em `offset`, ou até o final dos dados. |

## [`Exportador/PrecondicionesExportacion.h`](../../FunshiEngineGL/src/Exportador/PrecondicionesExportacion.h)

### Funções livres e internas

| Função | Descrição |
|---|---|
| `bool comprobar(const std::string & nombreProyecto,const std::string & rutaProyecto,std::string & error)` | Verifica se é possível iniciar uma exportação: deve haver um nome de projeto e sua pasta deve existir. Retorna `false` com o motivo em `error` se isso não for atendido. |

## [`Exportador/RaizEngine.h`](../../FunshiEngineGL/src/Exportador/RaizEngine.h)

### Funções livres e internas

| Função | Descrição |
|---|---|
| `inline bool esRaiz(const std::string & dir,const std::function<bool (const std::string &)> & existe)` | Indica se o diretório é a raiz dos códigos-fonte do motor, ou seja, se contém `CMakeLists.txt` e `src/main.cpp` segundo a função `existe` recebida. |
| `inline std::string buscar(const std::string & dirInicial,const std::function<bool (const std::string &)> & existe)` | Sobe a partir de `dirInicial` pelos diretórios pais, no máximo 32 níveis, até encontrar a raiz do motor. Retorna seu caminho ou uma string vazia se não a encontrar. |

## [`Exportador/RutasExportacion.h`](../../FunshiEngineGL/src/Exportador/RutasExportacion.h)

### Funções livres e internas

| Função | Descrição |
|---|---|
| `inline bool esSoloEditor(const std::string & rutaRelativa)` | Indica se o caminho relativo pertence apenas ao editor e não deve ser exportado: `Memory/Interfaces/`, `Memory/ConfiguracionProyecto.json` e `Memory/imgui.ini`. |
| `inline std::vector<std::pair<std::string,std::string>> rutasDatosProyecto(const std::string & nombreProyecto,const std::string & directorioSalida)` | Retorna os pares (origem, destino) dos dados do projeto que são copiados para a exportação: a pasta do projeto para `<salida>/FunshiEngine-DATA/Proyects/<nombre>`. |
| `inline std::string directorioScriptsProyecto(const std::string & nombreProyecto)` | Retorna a pasta dos códigos-fonte de script do projeto, delegando para `EditorConfig::directorioScripts`. |
| `inline std::string nombreProyectoDesdeRuta(const std::string & rutaProyecto)` | Retorna o nome do projeto a partir de seu caminho, que é o último componente após o separador final, ou o caminho completo se não tiver separador. |
