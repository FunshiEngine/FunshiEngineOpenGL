# Referência da API — ControlVersiones

[Español](ControlVersiones.md) · [English](ControlVersiones.en.md) · **Português** · [Русский](ControlVersiones.ru.md) · [Deutsch](ControlVersiones.de.md) · [日本語](ControlVersiones.ja.md)

Integração do editor com o controle de versão do projeto por meio do `git` do sistema e da CLI `gh` do GitHub. `GitProyecto` executa as operações de forma síncrona e sem interação pelo terminal, e `ServicioGit` as executa em uma thread de trabalho e expõe ao editor cópias do estado do repositório, do remoto e do histórico.

Cada arquivo de `FunshiEngineGL/src/` aparece com suas classes, structs, uniões e enums; abaixo de cada tipo, uma tabela com todas as suas funções membro. As funções que não pertencem a um tipo (livres, de um namespace ou internas do arquivo) são listadas no final de cada arquivo.

## [`ControlVersiones/GitProyecto.h`](../../FunshiEngineGL/src/ControlVersiones/GitProyecto.h)

### `struct ControlVersiones::EstadoGit`

Estado do repositório da pasta do projeto obtido de `git status`: se é um repositório, se não tem versões salvas, o branch local e o branch remoto que ele segue, quantas versões se encontra à frente e atrás do remoto, e a lista de arquivos modificados, novos ou apagados sem salvar.

| Função | Descrição |
|---|---|
| `int cambios() const` | Retorna a quantidade de arquivos com alterações não salvas no git (tamanho de `archivos`). |

### `enum ControlVersiones::TipoUrl`

Classificação de uma URL de remoto: `Invalida`, `Https` (http ou https sem credenciais), `Ssh` (`ssh://` ou a forma curta `usuario@anfitrion:ruta`) e `ConCredenciales` (http/https com usuário e senha embutidos).

### `struct ControlVersiones::EntradaHistorial`

Uma entrada do histórico do git: hash abreviado, nome do autor, data no formato ISO 8601 e mensagem (assunto).

### `struct ControlVersiones::ResultadoGit`

Resultado da execução de um comando `git` ou `gh`: código de saída (-1 se não foi executado) e a saída combinada do processo.

| Função | Descrição |
|---|---|
| `bool ok() const` | Retorna `true` se o código de saída for 0. |

### `class ControlVersiones::GitProyecto`

Executa de forma síncrona as operações de controle de versão sobre a pasta de um projeto usando os executáveis `git` e `gh` do sistema, sem pedir credenciais pelo terminal. Permite consultar estado, autor e histórico, inicializar o repositório, salvar versões, configurar o remoto `origin`, enviar, trazer em fast-forward e criar o repositório no GitHub.

| Função | Descrição |
|---|---|
| `explicit GitProyecto(std::string carpeta,std::string git="git",std::string gh="gh")` | Cria o objeto para a pasta de projeto indicada e os executáveis de `git` e `gh` a usar (por padrão, `git` e `gh` do `PATH`). |
| `bool gitDisponible() const` | Executa `git --version` e retorna `true` se terminar com código 0. |
| `bool ghDisponible() const` | Executa `gh auth status` e retorna `true` se o `gh` estiver instalado e tiver uma sessão iniciada. |
| `const std::string & carpeta() const` | Retorna a pasta do projeto sobre a qual opera. |
| `ResultadoGit git(const std::vector<std::string> & args) const` | Executa `git -C <carpeta>` com os argumentos fornecidos e retorna o código e a saída. Bloqueia até que o processo termine. |
| `EstadoGit estado() const` | Executa `git status --porcelain=v1 -b` e retorna o `EstadoGit` interpretado; se o comando falhar, retorna um estado vazio (não repositório). |
| `std::string raizRepositorio() const` | Retorna a raiz do repositório que contém a pasta de acordo com `git rev-parse --show-toplevel`, ou uma string vazia se a pasta não ficar dentro de um repositório. |
| `bool tieneAutor() const` | Retorna `true` se `user.name` e `user.email` estiverem configurados e não estiverem vazios para o repositório. |
| `ResultadoGit fijarAutor(const std::string & nombre,const std::string & correo) const` | Configura `user.name` e depois `user.email` no repositório. Retorna o resultado do primeiro comando que falhar ou o do último. |
| `ResultadoGit iniciar(const std::string & mensaje) const` | Inicializa o repositório se não existir, define `main` como branch inicial, cria `.gitignore` e `.gitattributes` se faltarem e salva a primeira versão com `mensaje`. Retorna código 2 se a pasta estiver dentro de outro repositório e 3 se não conseguir escrever os arquivos. |
| `ResultadoGit guardarVersion(const std::string & mensaje) const` | Adiciona todas as alterações ao índice e, se houver arquivos alterados, cria uma versão com `mensaje` (ou uma mensagem padrão se for vazio). Sem alterações, retorna código 0 com saída vazia. |
| `ResultadoGit conectarRemoto(const std::string & url) const` | Configura `origin` com `url`, substituindo-o se já existir. Retorna o código 2 com uma mensagem se a URL for inválida ou incluir credenciais. |
| `ResultadoGit subir() const` | Executa `git push -u origin <rama>` com o branch atual. Retorna código 2 se não houver branch ou se o HEAD estiver destacado. |
| `ResultadoGit traer() const` | Executa `git pull --ff-only`: só integra alterações por fast-forward e falha se os branches divergiram. |
| `std::vector<EntradaHistorial> historial(int cantidad) const` | Retorna as últimas `cantidad` entradas do histórico (20 se `cantidad` não for positivo), ou uma lista vazia se `git log` falhar. |
| `ResultadoGit crearEnGitHub(const std::string & nombre,bool privado) const` | Executa `gh repo create` para criar o repositório `nombre` no GitHub, privado ou público, usando a pasta como origem, registrando-o como `origin` e enviando o conteúdo. |
| `ResultadoGit correr(const std::string & programa,const std::vector<std::string> & args) const` | Executa `programa` com `args` na pasta do projeto por meio de `Proceso::ejecutar`, com `GIT_TERMINAL_PROMPT=0` e `GH_PROMPT_DISABLED=1`, despeja a saída em um arquivo temporário, lê-a e o apaga. Retorna o código de saída e a saída. Bloqueia até terminar. |

### Funções livres e internas

| Função | Descrição |
|---|---|
| `EstadoGit parsearEstado(const std::string & salida)` | Constrói um `EstadoGit` a partir da saída de `git status --porcelain=v1 -b`: interpreta o cabeçalho de branch e adiciona cada caminho com códigos de estado válidos, usando o destino nas renomeações e omitindo os arquivos ignorados. As linhas com outro formato são descartadas. |
| `TipoUrl clasificarUrl(const std::string & url)` | Classifica `url` como `TipoUrl`. Retorna `Invalida` se estiver vazia, contiver espaços ou faltar o host ou o caminho, e `ConCredenciales` se uma URL http/https incluir `@` no host. |
| `std::vector<EntradaHistorial> parsearHistorial(const std::string & salida)` | Converte a saída de `git log --format=%h%x1f%an%x1f%aI%x1f%s` em uma lista de `EntradaHistorial`, separando os campos pelo caractere 0x1F e descartando as linhas que não têm exatamente quatro campos. |
| `const char * contenidoGitignore()` | Retorna o conteúdo inicial do `.gitignore` de um projeto, que exclui os diagnósticos, a lixeira, `imgui.ini`, o histórico de desfazer e as imagens de `Memory/`, e os arquivos `*.tmp`. |
| `const char * contenidoGitattributes()` | Retorna o conteúdo inicial do `.gitattributes` de um projeto, que marca como binários os bancos de dados de cena, imagens, áudio, modelos e fontes, e define fim de linha LF para os arquivos `.fnep`. |

## [`ControlVersiones/GitProyecto.cpp`](../../FunshiEngineGL/src/ControlVersiones/GitProyecto.cpp)

### Funções livres e internas

| Função | Descrição |
|---|---|
| `std::string sinFinDeLinea(std::string s)` | Retorna a string recebida sem as quebras de linha, retornos de carro e espaços finais. |
| `bool empiezaCon(const std::string & s,const char * prefijo)` | Retorna `true` se `s` começar com o prefixo indicado. |
| `int numeroTras(const std::string & s,const char * clave)` | Busca `clave` dentro de `s` e retorna o inteiro decimal formado pelos dígitos que a seguem; retorna 0 se a chave não aparecer ou se nenhum dígito a seguir. |
| `void leerCabecera(const std::string & linea,EstadoGit & e)` | Interpreta a linha de cabeçalho `## ...` de `git status --porcelain=v1 -b` e preenche em `e` a branch local, a branch remota rastreada, a quantidade de versões à frente e atrás, o indicador de repositório sem versões e o caso de HEAD destacado (branch `HEAD`). |
| `std::string archivoTemporal()` | Gera um caminho único no diretório temporário do sistema (ou no diretório atual, se não for possível obtê-lo) para gravar a saída de um processo, usando um contador atômico estático. |
| `std::string leerArchivo(const std::string & ruta)` | Lê em modo binário o arquivo de `ruta` e retorna seu conteúdo completo; retorna uma string vazia se não for possível abri-lo. |
| `bool escribirSiFalta(const fs::path & ruta,const char * contenido)` | Cria o arquivo de `ruta` com `contenido` somente se ele ainda não existir. Retorna `true` se o arquivo já existia ou foi escrito corretamente, e `false` se a escrita falhou. |

## [`ControlVersiones/ServicioGit.h`](../../FunshiEngineGL/src/ControlVersiones/ServicioGit.h)

### `struct ControlVersiones::InfoGit`

Snapshot do repositório consumido pelo editor: disponibilidade de `git` e `gh`, se há autor configurado, a URL de `origin`, o `EstadoGit` e as últimas entradas do histórico.

### `class ControlVersiones::ServicioGit`

Executa operações de `GitProyecto` em uma thread de trabalho, uma de cada vez, e deixa para a thread do editor cópias protegidas por mutex da última `InfoGit` e do último `ResultadoGit`. Um contador de operações concluídas permite detectar novos resultados.

| Função | Descrição |
|---|---|
| `ServicioGit() = default` | Construtor padrão: sem pasta, sem thread e sem operação em andamento. |
| `~ServicioGit()` | Aguarda o término da thread de trabalho em andamento antes de destruir o serviço. |
| `ServicioGit(const ServicioGit &) = delete` | Construtor de cópia excluído: `ServicioGit` não pode ser copiado. |
| `ServicioGit & operator =(const ServicioGit &) = delete` | Operador de atribuição por cópia excluído: `ServicioGit` não pode ser copiado. |
| `void fijarCarpeta(const std::string & carpeta)` | Espera que a operação em andamento termine, muda a pasta do projeto e reinicia sob o mutex as informações e o último resultado. |
| `const std::string & carpeta() const` | Retorna a pasta do projeto configurada. |
| `bool ocupado() const` | Retorna `true` enquanto houver uma operação em execução na thread de trabalho. |
| `bool pedir(std::function<ResultadoGit (const GitProyecto &)> operacion)` | Dispara uma thread que executa `operacion` sobre um `GitProyecto` da pasta (se não for nula), relê a `InfoGit` e publica ambos sob o mutex, incrementando o contador de concluídas. Retorna `false` sem fazer nada se não houver pasta ou se já houver uma operação em andamento. |
| `bool refrescar()` | Solicita uma operação vazia que apenas relê as informações do repositório. Retorna `false` se não houver pasta ou se o serviço estiver ocupado. |
| `InfoGit info() const` | Retorna uma cópia da última `InfoGit` lida, adquirindo o mutex. |
| `ResultadoGit ultimoResultado() const` | Retorna uma cópia do resultado da última operação (código -1 e saída vazia se não houve nenhuma), adquirindo o mutex. |
| `unsigned terminadas() const` | Retorna a quantidade de operações terminadas; sua alteração indica que há informação nova. |
| `void esperar()` | Faz `join` da thread de trabalho se ela for joinable, bloqueando até que termine. |
| `static InfoGit leerInfo(const GitProyecto & git)` | Monta uma `InfoGit` consultando a disponibilidade de `git` e `gh`, estado, autor, URL de `origin` e as últimas 20 entradas do histórico; para antes se `git` não estiver disponível ou se a pasta não for um repositório, e omite o histórico se não houver versões. |
