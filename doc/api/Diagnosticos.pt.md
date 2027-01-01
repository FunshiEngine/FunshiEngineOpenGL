# Referência da API — Diagnosticos

[Español](Diagnosticos.md) · [English](Diagnosticos.en.md) · **Português** · [Русский](Diagnosticos.ru.md) · [Deutsch](Diagnosticos.de.md) · [日本語](Diagnosticos.ja.md)

Registro estruturado de diagnósticos do motor. Armazena eventos com nível, módulo, mensagem, tipo de exceção e rastreamento em memória e em arquivos JSON Lines por projeto ou globais, e oferece funções auxiliares para registrar exceções e falhas sem propagar erros.

Cada arquivo de `FunshiEngineGL/src/` aparece com suas classes, structs, uniões e enums; abaixo de cada tipo, uma tabela com todas as suas funções membro. As funções que não pertencem a um tipo (livres, de um namespace ou internas do arquivo) são listadas no final de cada arquivo.

## [`Diagnosticos/EscritorDiagnosticos.h`](../../FunshiEngineGL/src/Diagnosticos/EscritorDiagnosticos.h)

### `class EscritorDiagnosticos`

Escreve as linhas JSON do registro de diagnósticos em seu arquivo. Cada escrita chega ao sistema operacional antes de retornar e informa se foi possível escrever. No modo persistente (apenas POSIX, `kPersistenteDisponible`) mantém o arquivo aberto entre escritas com `O_APPEND` e o reabre quando o caminho muda ou quando o caminho deixa de nomear o mesmo arquivo (mesmo dispositivo e inode); no Windows abre, escreve e fecha a cada escrita, de modo que o arquivo não fica aberto e a pasta do projeto pode ser apagada ou renomeada.

| Função | Descrição |
|---|---|
| `explicit EscritorDiagnosticos(bool persistente=kPersistenteDisponible)` | Cria o escritor; o modo persistente só é ativado se for pedido e a plataforma o suportar. |
| `~EscritorDiagnosticos()` | Destrutor: fecha o arquivo se ficou aberto. |
| `EscritorDiagnosticos(const EscritorDiagnosticos &) = delete` | Construtor de cópia excluído: `EscritorDiagnosticos` não pode ser copiado. |
| `EscritorDiagnosticos & operator =(const EscritorDiagnosticos &) = delete` | Operador de atribuição por cópia excluído: `EscritorDiagnosticos` não pode ser copiado. |
| `bool agregar(const std::filesystem::path & archivo,const std::string & texto)` | Adiciona `texto` ao final de `archivo`, criando sua pasta se necessário. No modo persistente reutiliza o arquivo aberto se o caminho for o mesmo e continuar nomeando o mesmo arquivo; caso contrário, o reabre. Retorna `false` se não foi possível criar a pasta, abrir ou escrever. |
| `bool reemplazar(const std::filesystem::path & archivo,const std::string & contenido)` | Libera o arquivo aberto e deixa em `archivo` exatamente `contenido` (trunca e escreve), criando sua pasta se necessário; no modo persistente o arquivo fica aberto para as escritas seguintes. Retorna `false` se falhar. |
| `void cerrar()` | Fecha o arquivo aberto, se houver; a escrita seguinte o reabre. |
| `bool persistente() const` | Indica se o escritor mantém o arquivo aberto entre escritas. |
| `bool abierto() const` | Indica se há um arquivo aberto. |
| `std::size_t aperturas() const` | Retorna quantas vezes um arquivo foi aberto desde que o escritor foi criado. |
| `bool abrir(const std::filesystem::path & archivo,bool truncar)` | No POSIX cria a pasta de `archivo`, abre-o com `O_WRONLY`, `O_CREAT`, `O_APPEND`, `O_CLOEXEC` (e `O_TRUNC` se `truncar`), guarda seu dispositivo e inode e conta a abertura. Retorna `false` se falhar. |
| `bool sigueSiendoElMismo() const` | No POSIX retorna `true` se o caminho aberto continua nomeando o mesmo arquivo (mesmo dispositivo e inode segundo `stat`); `false` se foi apagado, renomeado ou substituído. |

## [`Diagnosticos/EscritorDiagnosticos.cpp`](../../FunshiEngineGL/src/Diagnosticos/EscritorDiagnosticos.cpp)

### Funções livres e internas

| Função | Descrição |
|---|---|
| `bool crearCarpetaDe(const std::filesystem::path & archivo)` | Cria a pasta pai de `archivo` se houver uma; retorna `false` se não foi possível criá-la. |
| `bool escribirDeUnaVez(const std::filesystem::path & archivo,const std::string & texto,bool truncar)` | Abre `archivo` com um `std::ofstream` (adicionando ou truncando conforme `truncar`), escreve `texto`, esvazia o buffer e fecha. Retorna `false` se a abertura ou a escrita falhar. |
| `bool escribirTodo(int descriptor,const std::string & texto)` | Escreve `texto` inteiro no descritor com `write`, repetindo diante de `EINTR` e de escritas parciais. Apenas no POSIX. |

## [`Diagnosticos/RegistroDiagnosticos.h`](../../FunshiEngineGL/src/Diagnosticos/RegistroDiagnosticos.h)

### `enum NivelDiagnostico`

Nível de severidade de um evento de diagnóstico: `Depuracion`, `Informacion`, `Advertencia`, `Error` e `Critico`.

### `struct EventoDiagnostico`

Evento de diagnóstico individual: data UTC, nível, módulo de origem, mensagem, projeto, tipo de exceção e stack trace. É a unidade que `RegistroDiagnosticos` armazena e persiste.

### `class RegistroDiagnosticos`

Armazenamento de diagnósticos estruturados, protegido por um mutex, que mantém em memória os últimos eventos e os acrescenta a um arquivo JSON Lines. Cada projeto escreve em seu próprio arquivo sob sua pasta `Memory/Diagnosticos` e, sem projeto, é usado um arquivo global na pasta `logs` do motor; expõe uma instância global e um contador de revisão para detectar alterações. As linhas são escritas com um `EscritorDiagnosticos` sob o mutex.

| Função | Descrição |
|---|---|
| `explicit RegistroDiagnosticos(std::filesystem::path archivo,std::size_t maximoEnMemoria=2000)` | Cria o registro associado ao arquivo indicado e carrega em memória até `maximoEnMemoria` eventos existentes desse arquivo (mínimo 1). |
| `bool registrar(EventoDiagnostico evento)` | Adquire o mutex, adiciona o evento na memória e o anexa ao arquivo. Retorna `false` se não foi possível criar a pasta ou escrever a linha. |
| `bool registrarUnaVez(EventoDiagnostico evento,const std::string & clave,std::chrono::milliseconds intervaloMinimo=std::chrono::seconds (3))` | Registra o evento apenas se nenhum outro com a mesma `clave` tiver sido registrado dentro de `intervaloMinimo`; se for descartado por repetição, retorna `true` sem escrever. Caso contrário, comporta-se como `registrar`. |
| `std::vector<EventoDiagnostico> ultimos(std::size_t limite=100) const` | Retorna uma cópia dos últimos `limite` eventos em memória, em ordem cronológica. |
| `std::vector<EventoDiagnostico> todos() const` | Retorna uma cópia de todos os eventos em memória. |
| `Resumen resumen() const` | Percorre os eventos em memória sob o mutex e retorna um `Resumen` com as contagens de erros e avisos e o último evento. |
| `std::filesystem::path archivo() const` | Retorna o caminho do arquivo JSON Lines em uso. |
| `bool limpiarTodo()` | Esvazia os eventos na memória, incrementa a revisão e trunca o arquivo em disco. Retorna `false` se não conseguiu criar a pasta ou abrir o arquivo. |
| `bool insertarAntes(std::vector<EventoDiagnostico> eventos)` | Antepõe os eventos recebidos aos que já se encontram na memória, recorta até o máximo configurado e reescreve o arquivo completo. Retorna `false` se a escrita falhar. |
| `std::uint64_t revision() const` | Retorna o contador de revisão, que aumenta a cada alteração de eventos ou de arquivo. |
| `void cambiarArchivo(std::filesystem::path archivo,std::string proyecto=std::string ())` | Carrega os eventos do novo arquivo, libera o arquivo aberto e passa a usar o novo para ler e escrever; guarda `proyecto` como valor padrão para eventos sem projeto, esquece as chaves de deduplicação e incrementa a revisão. |
| `void usarProyecto(const std::string & nombre)` | Muda para o arquivo de diagnósticos do projeto `nombre`, ou para o global se `nombre` estiver vazio. |
| `std::string proyecto() const` | Retorna o nome do projeto ativo, lido sob o mutex. |
| `static RegistroDiagnosticos & global()` | Retorna a instância global do registro, criada na primeira vez sobre `archivoPorDefecto()`. |
| `static std::filesystem::path archivoPorDefecto()` | Retorna o caminho do arquivo global: `logs/FunshiEngineGL_diagnosticos.jsonl` dentro do diretório base do motor. |
| `static std::filesystem::path archivoDeProyecto(const std::string & nombre)` | Retorna o caminho `Diagnosticos/diagnosticos.jsonl` dentro da pasta `Memory` do projeto `nombre`, ou o arquivo global se o nome for vazio. |
| `static std::vector<EventoDiagnostico> leerArchivo(const std::filesystem::path & archivo,std::size_t limite=100)` | Lê um arquivo JSON Lines e retorna no máximo os últimos `limite` eventos; ignora linhas vazias ou que não são JSON válido e retorna um vetor vazio se o arquivo não puder ser aberto. |
| `static std::string nombreNivel(NivelDiagnostico nivel)` | Retorna o nome textual do nível usado no arquivo: `debug`, `info`, `warning`, `error` ou `critical`. |
| `bool guardarBajoBloqueo(EventoDiagnostico evento)` | Preenche data e projeto se faltarem, adiciona o evento na memória recortando até o máximo, incrementa a revisão e anexa a linha JSON ao arquivo, criando a pasta se necessário. Deve ser chamada com o mutex adquirido; retorna `false` se a escrita falhar. |

### `struct RegistroDiagnosticos::Resumen`

Resumo do conteúdo do registro: quantidade de erros (incluindo críticos), quantidade de avisos e uma cópia do último evento, com `hayUltimo` indicando se ele existe.

### Funções livres e internas

| Função | Descrição |
|---|---|
| `void registrarExcepcionDiagnostica(RegistroDiagnosticos & registro,const std::string & modulo,const std::exception & excepcion,NivelDiagnostico nivel=NivelDiagnostico::Error,const std::string & clave=std::string ())` | Registra uma exceção em `registro` com a mensagem de `what()` e o tipo dinâmico; se for uma `RuntimeException`, usa seu tipo e seu rastreamento. Deduplica por `clave` ou pela mensagem e nunca lança exceções. |
| `void registrarExcepcionDiagnostica(const std::string & modulo,const std::exception & excepcion,NivelDiagnostico nivel=NivelDiagnostico::Error,const std::string & clave=std::string ())` | Igual à sobrecarga anterior, mas registra a exceção em `RegistroDiagnosticos::global()`. |
| `void registrarFalloDiagnostico(RegistroDiagnosticos & registro,const std::string & modulo,const std::string & codigo,const std::string & mensaje,NivelDiagnostico nivel=NivelDiagnostico::Error)` | Registra em `registro` uma falha com um código (armazenado como tipo de exceção) e uma mensagem, deduplicada por módulo, código e mensagem; nunca lança exceções. |
| `void registrarFalloDiagnostico(const std::string & modulo,const std::string & codigo,const std::string & mensaje,NivelDiagnostico nivel=NivelDiagnostico::Error)` | Igual à sobrecarga anterior, mas registra a falha em `RegistroDiagnosticos::global()`. |

## [`Diagnosticos/RegistroDiagnosticos.cpp`](../../FunshiEngineGL/src/Diagnosticos/RegistroDiagnosticos.cpp)

### Funções livres e internas

| Função | Descrição |
|---|---|
| `std::string fechaUtcAhora()` | Retorna a data e hora UTC atuais no formato ISO 8601 com milissegundos (`AAAA-MM-DDTHH:MM:SS.mmmZ`); retorna uma string vazia se não conseguir converter a hora para UTC. |
| `json serializar(const EventoDiagnostico & evento)` | Converte um `EventoDiagnostico` em um objeto JSON com as chaves `timestamp`, `level`, `module`, `message`, `project`, `exception` e `stack`. |
| `std::deque<EventoDiagnostico> aCola(std::vector<EventoDiagnostico> eventos)` | Move os eventos do vetor para uma `std::deque` na mesma ordem e a devolve. |
| `EventoDiagnostico deserializar(const json & valor)` | Constrói um `EventoDiagnostico` a partir de um objeto JSON com as chaves de `serializar`; as chaves ausentes ficam vazias e um nível desconhecido é interpretado como `Informacion`. |
