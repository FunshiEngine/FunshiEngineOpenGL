# Referência da API — Behaviour

[Español](Behaviour.md) · [English](Behaviour.en.md) · **Português** · [Русский](Behaviour.ru.md) · [Deutsch](Behaviour.de.md) · [日本語](Behaviour.ja.md)

Sistema de scripts do motor: define a interface `IScriptBehaviour` e as tabelas de funções C (`ApiScriptGameObject` e `ScriptServices`) que os scripts C++, Rust, Java e Kotlin usam para operar sobre objetos e serviços sem vincular ao motor. `ScriptRuntime` escolhe o backend de cada linguagem, compila, carrega e despacha o ciclo de vida dos comportamentos, e a pasta inclui além disso os buses de eventos e avisos de cena, os dados de partida persistentes, os wrappers de rede, cenas e partida, e o manifesto de scripts pré-compilados.

Cada arquivo de `FunshiEngineGL/src/` aparece com suas classes, structs, uniões e enums; abaixo de cada tipo, uma tabela com todas as suas funções membro. As funções que não pertencem a um tipo (livres, de um namespace ou internas do arquivo) são listadas no final de cada arquivo.

## Arquivos da raiz de `Behaviour/`

### [`Behaviour/AvisosEscenaScript.h`](../../FunshiEngineGL/src/Behaviour/AvisosEscenaScript.h)

#### `class AvisosEscenaScript`

Registro de ouvintes dos avisos de troca de cena para scripts: `CargarEscena` é emitido quando a nova cena já foi aberta e seus scripts passaram por `onStart`, e `DescargarEscena` aos scripts da cena que é deixada, antes de seu `onStop`. Cada ouvinte pertence ao script que o registrou e é usado apenas a partir da thread principal; há uma instância global acessível com `global()`.

| Função | Descrição |
|---|---|
| `int suscribir(Dueno dueno,Aviso aviso,Oyente oyente,Funcion liberar={})` | Registra um ouvinte do `aviso` indicado associado a `dueno`, com uma função `liberar` opcional que é invocada uma vez quando o ouvinte é removido. Retorna um id maior que 0, ou 0 se o ouvinte estiver vazio (nesse caso chama `liberar` imediatamente). |
| `bool desuscribir(int id)` | Remove a inscrição com o id informado e a solta (invoca seu `liberar`, ou o adia se o ouvinte estiver em execução). Retorna `false` se o id não existir. |
| `void quitarDe(Dueno dueno)` | Remove e solta todas as inscrições do `dueno` indicado; com `nullptr`, remove todas. |
| `std::size_t oyentes(Dueno dueno=nullptr) const` | Retorna a quantidade de inscrições do `dueno` indicado, ou o total se `dueno` for `nullptr`. |
| `void emitir(const Datos & datos)` | Invoca, sobre uma cópia da lista, cada ouvinte ativo inscrito no aviso de `datos`, marcando seu dono como dono em curso de `TareasScript`. Captura e registra em `std::cerr` as exceções dos ouvintes, e libera ao terminar os que foram removidos durante sua própria chamada. |
| `static AvisosEscenaScript & global()` | Retorna a instância única de `AvisosEscenaScript` do processo, criada na primeira chamada. |
| `void soltar(const std::shared_ptr<Suscripcion> & s)` | Marca a inscrição como inativa e, se não houver uma chamada em andamento, apaga o ouvinte e invoca seu `liberar`; se o ouvinte estiver em execução, a liberação fica para quando ele terminar. Não faz nada se já estava inativa. |

#### `enum AvisosEscenaScript::Aviso`

Tipo de aviso de cena ao qual um ouvinte se inscreve: `CargarEscena` (1) ou `DescargarEscena` (2).

#### `struct AvisosEscenaScript::Datos`

Dados que um ouvinte de cena recebe: o `aviso` emitido, a `escena` que foi aberta ou que é deixada, e `otra`, que é a cena anterior em `CargarEscena` ou a seguinte em `DescargarEscena`.

#### `struct AvisosEscenaScript::Suscripcion`

Estado interno de uma inscrição: id, dono, aviso, ouvinte, função de liberação, indicador `activa` e contador `enUso` de chamadas em andamento, usado para adiar a liberação enquanto o ouvinte é executado.

### [`Behaviour/ComportamientoCargado.h`](../../FunshiEngineGL/src/Behaviour/ComportamientoCargado.h)

#### `struct ComportamientoCargado`

Comportamento de script compilado ou carregado por um backend: guarda o caminho do fonte, a linguagem (`cpp` ou `java`), o artefato, os ponteiros opacos `manejador`, `instancia` e `datos`, cujo significado é definido por cada backend, a reflexão de seus campos, o carimbo de tempo do fonte para o hot reload e o estado de falha em tempo de execução.

| Função | Descrição |
|---|---|
| `bool valido() const` | Retorna `true` se o comportamento estiver carregado e tiver uma instância não nula. |

#### Funções livres e internas

| Função | Descrição |
|---|---|
| `inline void inyectarCampos(const ComportamientoCargado & c,const std::vector<ReflejoScripts::ValorCampo> & valores)` | Escreve na instância do comportamento os valores dos campos serializados, emparelhando cada campo refletido com o valor de mesmo nome; os campos sem valor recebem seu valor padrão. Não faz nada se o comportamento não for válido. |
| `inline std::vector<ReflejoScripts::ValorCampo> extraerCampos(const ComportamientoCargado & c)` | Lê da instância o valor atual de cada campo refletido e os retorna na ordem da reflexão; retorna um vetor vazio se o comportamento não for válido. |

### [`Behaviour/DatosPartida.h`](../../FunshiEngineGL/src/Behaviour/DatosPartida.h)

#### `class DatosPartida`

Armazenamento de dados de partida para scripts: pares chave/valor do tipo número, texto, lógico ou JSON que sobrevivem a trocas de cena e recargas de scripts, com limites de tamanho, salvamento e carregamento atômicos em arquivo JSON e inscrições em alterações por chave exata ou prefixo. É usado a partir da thread principal por meio da instância `global()`.

| Função | Descrição |
|---|---|
| `bool fijarNumero(const std::string & clave,double valor)` | Salva um número na chave e notifica a mudança aos ouvintes. Retorna `false` se a chave for inválida ou o máximo de chaves tiver sido atingido. |
| `bool fijarTexto(const std::string & clave,const std::string & valor)` | Salva um texto na chave e notifica a mudança. Retorna `false` se o texto exceder `kMaxTexto`, se a chave for inválida ou se o máximo de chaves tiver sido atingido. |
| `bool fijarLogico(const std::string & clave,bool valor)` | Salva um valor lógico na chave e notifica a mudança. Retorna `false` se a chave for inválida ou o máximo de chaves tiver sido atingido. |
| `bool fijarJson(const std::string & clave,const std::string & valorJson)` | Interpreta `valorJson` e salva o valor resultante na chave. Retorna `false` se o texto exceder `kMaxTexto`, não for JSON válido, a chave for inválida ou o máximo de chaves tiver sido atingido. |
| `Tipo tipo(const std::string & clave) const` | Retorna o tipo do valor armazenado na chave, ou `Tipo::Ninguno` se a chave não existir. |
| `bool existe(const std::string & clave) const` | Retorna `true` se a chave estiver salva. |
| `double numero(const std::string & clave,double porDefecto=0.0) const` | Retorna o número guardado na chave, ou `porDefecto` se a chave não existir ou se seu valor não for numérico. |
| `std::string texto(const std::string & clave,const std::string & porDefecto={}) const` | Retorna o texto armazenado na chave, ou `porDefecto` se a chave não existir ou se seu valor não for texto. |
| `bool logico(const std::string & clave,bool porDefecto=false) const` | Retorna o valor lógico guardado na chave, ou `porDefecto` se a chave não existir ou se seu valor não for lógico. |
| `std::string json(const std::string & clave) const` | Retorna o valor da chave serializado como JSON compacto, seja qual for o tipo, ou uma string vazia se a chave não existir. |
| `bool borrar(const std::string & clave)` | Remove a chave e notifica a alteração. Retorna `false` se a chave não existia. |
| `void limpiar()` | Remove todas as chaves sem notificar os ouvintes. |
| `std::size_t cantidad() const` | Retorna a quantidade de chaves guardadas. |
| `std::vector<std::string> claves() const` | Retorna todas as chaves salvas em ordem alfabética. |
| `std::string serializarJson() const` | Retorna todos os dados como um objeto JSON indentado. |
| `std::string serializarJsonPorPrefijo(const std::string & prefijo) const` | Retorna como objeto JSON indentado apenas as chaves que começam com `prefijo`, ou todas se o prefixo estiver vazio. |
| `static bool escribirTextoAtomico(const std::string & ruta,const std::string & texto,std::string * error=nullptr)` | Escreve `texto` em um arquivo `.tmp` junto a `ruta`, criando os diretórios necessários, e o renomeia sobre o destino (apagando-o primeiro se a renomeação falhar). Retorna `false` e preenche `error` se o caminho estiver vazio ou se a escrita ou a substituição falharem. |
| `bool guardar(const std::string & ruta,std::string * error=nullptr) const` | Escreve todos os dados como objeto JSON em `ruta` de forma atômica. Retorna `false` e preenche `error` se o caminho for vazio ou a escrita falhar. |
| `bool cargar(const std::string & ruta,std::string * error=nullptr)` | Substitui todos os dados pelos do arquivo JSON de `ruta`; equivale a `cargar(ruta, false, error)`. Se falhar, não modifica nada e retorna `false`. |
| `bool cargar(const std::string & ruta,bool mezclar,std::string * error=nullptr)` | Lê um objeto JSON do arquivo de `ruta` e substitui os dados ou, com `mezclar`, combina-os conservando as chaves que o arquivo não traz; em seguida, notifica cada chave modificada. Retorna `false` sem alterar nada se o arquivo não existir, exceder `kMaxArchivo`, não for um objeto válido, tiver chaves inválidas ou exceder `kMaxClaves`. |
| `std::uint64_t suscribirCambio(const void * dueno,const std::string & patron,bool esPrefijo,CallbackCambio cb,std::function<void ()> liberar={})` | Registra um callback associado a `dueno` que é invocado quando a chave `patron` muda ou, com `esPrefijo`, qualquer chave que comece com ele; `liberar` é chamado uma vez ao removê-lo. Retorna o id da inscrição, ou 0 se o callback estiver vazio ou se o padrão for inválido (nesse caso chama `liberar`). |
| `bool desuscribirCambio(std::uint64_t id)` | Desativa a inscrição com esse id e a libera, ou adia a liberação se seu callback estiver em execução. Retorna `false` se o id for 0 ou não corresponder a uma inscrição ativa. |
| `void quitarOyentesDe(const void * dueno)` | Desativa e libera as inscrições de `dueno` (todas se for `nullptr`); as que estão em execução são liberadas ao terminar sua chamada. |
| `static DatosPartida & global()` | Retorna a instância única de `DatosPartida` do processo, criada na primeira chamada. |
| `bool fijar(const std::string & clave,nlohmann::json valor)` | Salva o valor JSON na chave e notifica a mudança somente se o valor for diferente do existente. Retorna `false` se a chave estiver vazia ou exceder `kMaxClave`, ou se for nova e já houver `kMaxClaves` chaves. |
| `void notificarCambio(const std::string & clave)` | Invoca, sobre uma cópia da lista, os callbacks ativos cujo padrão coincide com a chave (exato ou por prefixo), capturando e registrando suas exceções. Limita a reentrada a 16 níveis e, ao voltar ao nível externo, remove as inscrições inativas. |
| `static bool claveValida(const std::string & clave)` | Retorna `true` se a chave não estiver vazia e tiver no máximo `kMaxClave` caracteres. |
| `static Tipo tipoDe(const nlohmann::json & valor)` | Retorna o `Tipo` correspondente a um valor JSON: `Numero`, `Texto`, `Logico`, ou `Json` para qualquer outro. |

#### `enum DatosPartida::Tipo`

Tipo do valor guardado em uma chave: `Ninguno` (não existe), `Numero`, `Texto`, `Logico` ou `Json`.

#### `struct DatosPartida::SuscripcionCambio`

Estado interno de uma inscrição em alterações: id, dono, padrão, se é prefixo, callback, função de liberação e os indicadores `activa`, `enUso` e `liberada`, que controlam a liberação adiada.

| Função | Descrição |
|---|---|
| `void liberarSeguro()` | Libera a inscrição uma única vez: apaga o callback e invoca a função `liberar`, se existir. |

### [`Behaviour/DatosPartida.cpp`](../../FunshiEngineGL/src/Behaviour/DatosPartida.cpp)

#### Funções livres e internas

| Função | Descrição |
|---|---|
| `void fallo(std::string * error,const std::string & motivo)` | Copia o motivo da falha em `error` se não for nulo e o escreve em `std::cerr` com o prefixo `[partida]`. |

### [`Behaviour/EscenaScript.h`](../../FunshiEngineGL/src/Behaviour/EscenaScript.h)

#### `class MotorScript::Escenas`

Wrapper C++ para scripts sobre os serviços de cenas de `ScriptServices` (requer versão 18 ou superior; algumas operações exigem 22, 23, 26 ou 27). Permite solicitar trocas e recargas de cena, levar ou manter objetos entre cenas, consultar a cena atual e inscrever-se nos avisos de carregamento e descarregamento; é obtido a partir de `IScriptBehaviour::escenas()`.

| Função | Descrição |
|---|---|
| `explicit Escenas(const ScriptServices * s)` | Constrói o wrapper sobre a tabela de serviços; se for nula ou de versão inferior a 18, guarda `nullptr` e todas as operações ficam sem efeito. |
| `bool cargar(const std::string & nombre) const` | Solicita passar, ao terminar o frame, para a cena indicada por nome (sem diferenciar maiúsculas) ou id. Retorna `false` se ela não existir, se outra troca já foi solicitada neste frame ou se não houver serviços. |
| `bool cargar(const std::string & nombre,void * objeto) const` | Marca a instância `objeto` (e seus filhos) para levá-la e solicita a troca para a cena indicada. Retorna `false` se o objeto for nulo, se não foi possível marcá-lo ou se a troca não foi aceita. |
| `bool cargarIndice(int indice) const` | Solicita a passagem para a cena com o índice informado ao final do frame (requer serviços v22). Retorna `false` se a solicitação não foi aceita. |
| `bool cargarIndice(int indice,void * objeto) const` | Marca a instância `objeto` para ser levada e solicita a passagem para a cena com o índice informado. Retorna `false` se o objeto for nulo, não puder ser marcado ou a mudança não for aceita. |
| `bool llevar(void * objeto) const` | Marca uma instância e seus filhos para transferi-los na próxima troca de cena (requer serviços v23). Retorna `false` se o objeto for nulo ou se a operação não estiver disponível. |
| `bool mantenerEntreEscenas(void * objeto,bool mantener=true) const` | Marca ou desmarca uma instância para que persista em todas as trocas de cena (requer serviços v23). Retorna `false` se o objeto for nulo ou se a operação não estiver disponível. |
| `bool mantenerUnico(void * objeto,const std::string & clave,bool reemplazarCopiasPorNombre=false) const` | Marca uma instância como persistente com uma chave única; se já houver outra viva com a mesma chave, o duplicado é desativado e destruído e retorna `false`. Com `reemplazarCopiasPorNombre` (requer v27), também descarta cópias de mesmo nome na cena de destino; sem v27, essa opção faz com que retorne `false`. |
| `bool esPersistente(const void * objeto) const` | Retorna `true` se a instância estiver marcada para persistir entre cenas (requer serviços v23). |
| `bool recargar() const` | Solicita recomeçar a cena aberta (requer serviços v22). Retorna `false` se não foi aceito. |
| `std::string actual() const` | Retorna o nome da cena aberta, ou uma string vazia se não houver serviços. |
| `std::string actualId() const` | Retorna o id da cena aberta, ou uma string vazia se não houver serviços v22. |
| `int actualIndice() const` | Retorna o índice da cena aberta, ou -1 se não houver serviços v22. |
| `int cantidad() const` | Retorna a quantidade de cenas do projeto, ou 0 se não houver serviços. |
| `std::string nombre(int indice) const` | Retorna o nome da cena com o índice fornecido, ou uma string vazia se não existir ou se não houver serviços. |
| `bool existe(const std::string & nombre) const` | Retorna `true` se existir uma cena com esse nome ou id (requer serviços v22). |
| `int alCargarEscena(std::function<void (const std::string & escena,const std::string & anterior)> f) const` | Registra uma função que recebe a cena aberta e a anterior quando a nova cena já foi aberta e seus scripts passaram por `onStart` (ao entrar em Play, `anterior` chega vazia). Retorna um id para `quitarOyente`, ou 0 se não foi possível registrá-la. |
| `int alDescargarEscena(std::function<void (const std::string & escena,const std::string & siguiente)> f) const` | Registra uma função que recebe a cena que é deixada e a seguinte, invocada antes de `onStop` quando se troca de cena. Retorna um id para `quitarOyente`, ou 0 se não foi possível registrá-la. |
| `bool quitarOyente(int id) const` | Remove o ouvinte de cena com esse id (requer serviços v22). Retorna `false` se não existia. |
| `bool v22() const` | Retorna `true` se houver serviços da versão 22 ou superior. |
| `bool v23() const` | Retorna `true` se houver serviços da versão 23 ou superior. |
| `bool v26() const` | Retorna `true` se houver serviços da versão 26 ou superior. |
| `bool v27() const` | Retorna `true` se houver serviços da versão 27 ou superior. |
| `static std::string texto(const char * t)` | Converte uma string C em `std::string`, retornando uma string vazia se o ponteiro for nulo. |
| `int suscribir(int aviso,std::function<void (const std::string &,const std::string &)> f) const` | Cria um `Oyente` no heap e o registra para o aviso indicado (1 carregar, 2 descarregar) por meio de `escenaSuscribir`, que assume sua liberação. Retorna o id, ou 0 se a função estiver vazia ou se não houver serviços v22. |

#### `struct MotorScript::Escenas::Oyente`

Adaptador que guarda no heap a `std::function` de um ouvinte de cena e expõe as funções estáticas `llamar` e `liberar`, que o motor invoca pela interface C de serviços.

| Função | Descrição |
|---|---|
| `static void llamar(void * d,const AvisoEscenaScript * a)` | Invoca a função do ouvinte apontado por `d` com os nomes de cena do aviso convertidos em `std::string`. |
| `static void liberar(void * d)` | Destrói o `Oyente` apontado por `d`. |

#### `class MotorScript::Partida`

Wrapper C++ para scripts sobre os dados de partida expostos por `ScriptServices` (requer versão 22; salvamento na pasta do usuário v26 e inscrições e prefixos v27). Lê e escreve pares chave/valor que sobrevivem às trocas de cena, salva-os e carrega-os em arquivos e notifica alterações; é obtido a partir de `IScriptBehaviour::partida()`.

| Função | Descrição |
|---|---|
| `explicit Partida(const ScriptServices * s)` | Constrói o wrapper sobre a tabela de serviços; se for nula ou de versão inferior a 22, guarda `nullptr` e as operações retornam valores padrão. |
| `bool disponible() const` | Retorna `true` se houver serviços de partida disponíveis. |
| `bool fijar(const std::string & clave,double valor) const` | Salva um número na chave. Retorna `false` se não houver serviços ou o motor rejeitar a chave. |
| `bool fijar(const std::string & clave,int valor) const` | Salva um inteiro na chave como número `double`. Retorna `false` se não foi possível salvá-lo. |
| `bool fijar(const std::string & clave,bool valor) const` | Salva um valor lógico na chave. Retorna `false` se não foi possível salvá-lo. |
| `bool fijar(const std::string & clave,const std::string & valor) const` | Salva um texto na chave. Retorna `false` se não foi possível salvá-lo. |
| `bool fijar(const std::string & clave,const char * valor) const` | Salva uma string C como texto na chave (um ponteiro nulo é salvo como texto vazio). Retorna `false` se não foi possível salvá-la. |
| `bool fijarJson(const std::string & clave,const std::string & valorJson) const` | Salva na chave o valor JSON descrito por `valorJson`. Retorna `false` se o JSON for inválido ou não houver serviços. |
| `Tipo tipo(const std::string & clave) const` | Retorna o tipo do valor da chave, ou `Tipo::Ninguno` se não existir ou se não houver serviços. |
| `bool existe(const std::string & clave) const` | Retorna `true` se a chave tiver um valor salvo. |
| `double numero(const std::string & clave,double porDefecto=0.0) const` | Retorna o número da chave, ou `porDefecto` se não existir, se for de outro tipo ou se não houver serviços. |
| `std::string texto(const std::string & clave,const std::string & porDefecto="") const` | Retorna o texto da chave, ou `porDefecto` se não existir, for de outro tipo ou se não houver serviços. |
| `bool logico(const std::string & clave,bool porDefecto=false) const` | Retorna o valor lógico da chave, ou `porDefecto` se não existir, se for de outro tipo ou se não houver serviços. |
| `std::string json(const std::string & clave) const` | Retorna o valor da chave serializado como JSON, ou uma string vazia se não existir. |
| `bool borrar(const std::string & clave) const` | Remove a chave. Retorna `false` se ela não existia ou se não houver serviços. |
| `void limpiar() const` | Remove todos os dados da partida. |
| `std::vector<std::string> claves() const` | Retorna todas as chaves em ordem alfabética, consultando-as uma a uma por índice; vazio se não houver serviços. |
| `bool guardar(const std::string & ruta) const` | Salva todos os dados em um arquivo JSON com caminho relativo à pasta do jogo. Retorna `false` se falhar. |
| `bool cargar(const std::string & ruta) const` | Substitui todos os dados pelos do arquivo JSON indicado; se falhar, não altera nada e retorna `false`. |
| `std::string directorioGuardado() const` | Retorna o diretório de salvamento portátil do jogo, ou uma string vazia se os serviços não o oferecerem (requer v26). |
| `bool guardarEnUsuario(const std::string & nombreArchivoRelativo) const` | Salva todos os dados em um arquivo com caminho relativo (sem `..`) dentro da pasta de salvamento do usuário (requer v26). Retorna `false` se falhar ou não estiver disponível. |
| `bool guardarEnUsuarioPorPrefijo(const std::string & nombreArchivoRelativo,const std::string & prefijo) const` | Salva na pasta do usuário apenas as chaves que começam com `prefijo` (requer v27). Retorna `false` se falhar ou não estiver disponível. |
| `bool cargarDeUsuario(const std::string & nombreArchivoRelativo,bool mezclar=false) const` | Carrega os dados de um arquivo da pasta do usuário; com `mezclar`, conserva as chaves que o arquivo não traz (requer v27; sem `mezclar`, basta v26). Retorna `false` se falhar ou se a variante solicitada não estiver disponível. |
| `int guardarEnUsuarioAsincrono(const std::string & nombreArchivoRelativo,std::function<void (bool)> alTerminar={}) const` | Serializa os dados na thread principal, escreve-os em segundo plano na pasta do usuário e entrega o resultado a `alTerminar` na thread principal (requer v26). Retorna o id do salvamento, ou 0 se não estiver disponível ou o caminho for inválido. |
| `int guardarEnUsuarioPorPrefijoAsincrono(const std::string & nombreArchivoRelativo,const std::string & prefijo,std::function<void (bool)> alTerminar={}) const` | Igual a `guardarEnUsuarioAsincrono`, mas apenas com as chaves que começam com `prefijo` (requer v27). Retorna o id do salvamento, ou 0 se não estiver disponível ou o caminho for inválido. |
| `std::uint64_t alCambiar(const std::string & clave,std::function<void (const std::string &)> cb) const` | Registra uma função que recebe a chave quando exatamente essa chave muda (requer v27). Retorna o id da inscrição, ou 0 se não foi possível registrá-la. |
| `std::uint64_t alCambiarPrefijo(const std::string & prefijo,std::function<void (const std::string &)> cb) const` | Registra uma função que recebe a chave quando muda qualquer chave que comece com `prefijo` (requer v27). Retorna o id da inscrição, ou 0 se não foi possível registrá-la. |
| `bool desuscribirCambio(std::uint64_t id) const` | Remove a inscrição em alterações com esse id (requer v27). Retorna `false` se não existia ou não estiver disponível. |
| `std::uint64_t suscribirCambio(const std::string & patron,bool esPrefijo,std::function<void (const std::string &)> cb) const` | Cria um `CallbackCambio` no heap e o registra com `partidaSuscribirCambio` para a chave exata ou o prefixo. Retorna o id, ou 0 se a função estiver vazia ou se não houver serviços v27. |

#### `enum MotorScript::Partida::Tipo`

Tipo do valor de uma chave de partida: `Ninguno`, `Numero`, `Texto`, `Logico` ou `Json`; coincide com `DatosPartida::Tipo`.

#### `struct MotorScript::Partida::CallbackGuardado`

Adaptador que guarda no heap a função de término de um salvamento assíncrono e expõe `llamar` e `liberar` para a interface C de serviços.

| Função | Descrição |
|---|---|
| `static void llamar(void * d,bool ok)` | Invoca a função guardada em `d` com o resultado `ok` do salvamento. |
| `static void liberar(void * d)` | Destrói o `CallbackGuardado` apontado por `d`. |

#### `struct MotorScript::Partida::CallbackCambio`

Adaptador que guarda no heap a função de uma inscrição em alterações de partida e expõe `llamar` e `liberar` para a interface C de serviços.

| Função | Descrição |
|---|---|
| `static void llamar(void * d,const char * clave)` | Invoca a função guardada em `d` com a chave modificada convertida em `std::string` (vazia se for nula). |
| `static void liberar(void * d)` | Destrói o `CallbackCambio` apontado por `d`. |

### [`Behaviour/EventosScript.h`](../../FunshiEngineGL/src/Behaviour/EventosScript.h)

#### `class EventosScript`

Bus global de eventos para scripts C++, Java e Kotlin: distribui eventos internos do motor (colisões, ciclo de cenas e passo fixo da física) e eventos personalizados publicados por scripts, filtráveis por nome, objeto e tags. Cada inscrição pertence à instância de script que a criou, o despacho segue a ordem dos ids e a emissão recursiva é limitada a 16 níveis; é acessado com `global()`.

| Função | Descrição |
|---|---|
| `static bool esEventoDelMotor(const std::string & nombre)` | Retorna `true` se o nome corresponder a um evento reservado do motor: `ColisionInicio`, `ColisionPersistencia`, `ColisionFin`, `EscenaCargada`, `EscenaDescargada` ou `PasoFijo`. |
| `static const char * nombreColision(int tipoContacto)` | Retorna o nome do evento de colisão para o tipo de contato (1 `ColisionInicio`, 2 `ColisionPersistencia`, 3 `ColisionFin`), ou uma string vazia para outros valores. |
| `std::int64_t suscribir(Dueno dueno,const Filtro & filtro,Oyente oyente,Funcion liberar={})` | Registra um ouvinte com o filtro dado associado a `dueno`; se o filtro trouxer `claveUnica` e o dono já tiver uma inscrição ativa com o mesmo evento e chave, solta-a antes de criar a nova. Retorna um id maior que 0, ou 0 se o ouvinte estiver vazio ou se faltar o nome do evento (nesse caso chama `liberar`). |
| `bool desuscribir(std::int64_t id)` | Remove a inscrição com esse id e a solta, adiando a liberação se seu ouvinte estiver em execução. Retorna `false` se o id não for positivo ou não existir. |
| `void quitarDe(Dueno dueno)` | Remove e solta todas as inscrições de `dueno`; com `nullptr`, remove todas. |
| `std::size_t oyentes(Dueno dueno=nullptr) const` | Retorna a quantidade de inscrições de `dueno`, ou o total se for `nullptr`. |
| `std::size_t oyentesDeEvento(const std::string & nombreEvento) const` | Retorna a quantidade de inscrições no evento indicado, ou o total se o nome for vazio. Lê o valor da contagem por nome de evento, sem percorrer as inscrições. |
| `bool hayOyentesDeColision() const` | Devolve `true` se alguma inscrição escuta `ColisionInicio`, `ColisionPersistencia` ou `ColisionFin`. A cena o consulta antes de montar os dados de cada colisão. |
| `bool publicarPersonalizado(const std::string & nombre,const std::string & datos,void * emisor=nullptr)` | Emite de forma síncrona um evento personalizado com a carga `datos` e o emissor opcional. Retorna `false` se o nome for vazio ou se for um evento reservado do motor. |
| `void emitirMotor(const Datos & datos)` | Emite uma cópia do evento com origem `Motor`; não faz nada se o nome estiver vazio. Uso reservado a subsistemas do motor. |
| `void emitirColision(int tipoContacto,const DatosColision & colision)` | Constrói e emite o evento de colisão correspondente ao tipo de contato (1 a 3) com os dados informados; ignora tipos desconhecidos. |
| `void emitirPasoFijo(float segundos)` | Emite o evento `PasoFijo` com a duração do subpasso de física em segundos como texto, somente se houver pelo menos um ouvinte inscrito nesse evento. |
| `static EventosScript & global()` | Retorna a instância única do barramento de eventos do processo, criada na primeira chamada. |
| `static bool coincide(const Filtro & filtro,const Datos & datos)` | Retorna `true` se o evento atender ao filtro: mesmo nome, o objeto filtrado (se houver) é o emissor ou um dos objetos da colisão, e os rótulos filtrados coincidem com os da colisão em qualquer ordem. Com rótulos no filtro, um evento que não é de colisão não coincide. |
| `void emitirInterno(const Datos & datos)` | Obtém em ordem de id as inscrições ativas que coincidem com o evento e chama cada ouvinte com o dono em curso de `TareasScript` definido, capturando e registrando suas exceções e liberando os que foram removidos durante sua chamada. Descarta a emissão com uma mensagem em `std::cerr` se a profundidade máxima de 16 for atingida. |
| `void soltar(const std::shared_ptr<Suscripcion> & s)` | Marca a inscrição como inativa e, se seu ouvinte não estiver em execução, apaga-o e invoca seu `liberar`; caso contrário, a liberação ocorre ao terminar a chamada em andamento. |
| `void sumarAlConteo(const std::string & nombreEvento)` | Soma uma inscrição à contagem por nome de evento usada por `oyentesDeEvento` e `hayOyentesDeColision`. |
| `void restarDelConteo(const std::string & nombreEvento)` | Subtrai uma inscrição da contagem do evento e remove a entrada quando chega a zero. |

#### `enum EventosScript::Origen`

Origem de um evento: `Motor` (1) para os emitidos por subsistemas internos ou `Personalizado` (2) para os publicados por scripts.

#### `struct EventosScript::DatosColision`

Dados de um evento de colisão: tipo de contato (1 início, 2 persistência, 3 fim), objetos e colliders envolvidos com seus ids, nomes e tags, ponto e normal de contato, impulso e se é um sensor.

#### `struct EventosScript::Datos`

Evento que um ouvinte recebe: nome, origem, carga de texto `datos`, objeto emissor opcional e, se `esColision` for verdadeiro, os dados de colisão.

#### `struct EventosScript::Filtro`

Critério de uma inscrição: nome do evento (obrigatório), objeto opcional que deve ser o emissor ou participar da colisão, tags opcionais dos objetos da colisão e uma `claveUnica` que evita inscrições duplicadas do mesmo dono.

#### `struct EventosScript::Suscripcion`

Estado interno de uma inscrição: id, dono, filtro, ouvinte, função de liberação, indicador `activa` e contador `enUso` de chamadas em andamento.

### [`Behaviour/IScriptBehaviour.h`](../../FunshiEngineGL/src/Behaviour/IScriptBehaviour.h)

#### `class IScriptBehaviour`

Interface base dos comportamentos de script C++ que o motor carrega a partir de bibliotecas dinâmicas por meio da fábrica `FUNSHI_CREAR_COMPORTAMIENTO`. Define o ciclo de vida (`onStart`, `onUpdate`, colisões, `onEnable`, `onDisable`, `onStop`), recebe injetadas a tabela `api` de acesso a `GameObject` e a tabela `servicios`, e oferece auxiliares que verificam a versão dessas tabelas antes de usar tarefas, efeitos de tela, camadas, rede, cenas, partida, tempo e materiais.

| Função | Descrição |
|---|---|
| `virtual ~IScriptBehaviour()` | Destrutor virtual vazio que permite destruir comportamentos derivados por meio de um ponteiro para a interface. |
| `virtual void onStart(GameObject * owner) = 0` | Método virtual puro que o motor invoca uma vez ao iniciar o comportamento sobre seu `GameObject` dono. |
| `virtual void onUpdate(GameObject * owner,float deltaTime) = 0` | Método virtual puro que o motor invoca a cada frame com o dono e o tempo decorrido `deltaTime` em segundos. |
| `virtual void onCollisionEnter(GameObject * owner,Collider * propio,Collider * otro)` | Hook virtual invocado quando o collider próprio começa a tocar outro; a implementação base não faz nada. |
| `virtual void onCollisionStay(GameObject * owner,Collider * propio,Collider * otro)` | Hook virtual invocado enquanto o collider próprio continua em contato com outro; a implementação base não faz nada. |
| `virtual void onCollisionExit(GameObject * owner,Collider * propio,Collider * otro)` | Hook virtual invocado quando o collider próprio deixa de tocar outro; a implementação base não faz nada. |
| `virtual void conectarApi(const MotorScript::ApiScriptGameObject * tabla)` | Recebe a tabela de funções de acesso a `GameObject` implementada no executável do motor e a salva em `api`, de modo que a biblioteca do script não vincula símbolos do motor. |
| `virtual void onEnable(GameObject * owner)` | Hook virtual invocado no Play quando o `GameObject` passa a ficar ativo, inclusive por alterações em seus ancestrais; a implementação base não faz nada. |
| `virtual void onDisable(GameObject * owner)` | Hook virtual invocado no Play quando o `GameObject` passa a ficar inativo, inclusive por alterações em seus ancestrais; a implementação base não faz nada. |
| `virtual void onStop(GameObject * owner)` | Hook virtual invocado ao sair do modo Play para que o script libere seus recursos; a implementação base não faz nada. |
| `int enSegundoPlano(std::function<void ()> trabajo,std::function<void ()> alTerminar={})` | Enfileira `trabajo` em uma thread de trabalho e, ao terminar, executa `alTerminar` na thread principal; a tarefa pertence ao script e é cancelada ao pará-lo, recarregá-lo ou mudar de cena (requer serviços v20). Retorna o id da tarefa, ou 0 se não foi possível enfileirá-la. |
| `int enHiloPrincipal(std::function<void ()> funcion)` | Enfileira a função para ser executada na thread principal antes do próximo `onUpdate`; pode ser chamada a partir de um trabalho em segundo plano (requer serviços v20). Retorna o id da tarefa, ou 0 se não foi possível. |
| `int despues(float segundos,std::function<void ()> funcion)` | Agenda a função para ser executada na thread principal após `segundos` de tempo de jogo, sem contar a pausa (requer serviços v20). Retorna o id da tarefa, ou 0 se não foi possível. |
| `bool cancelarTarea(int id)` | Cancela a tarefa com esse id. Retorna `false` se ela não existir ou se não houver serviços v20. |
| `bool tareaCancelada() const` | Dentro de um trabalho em segundo plano, retorna `true` se a tarefa em andamento foi cancelada, para poder terminá-la antes. |
| `bool esHiloPrincipal() const` | Retorna `true` se for executada na thread principal; sem serviços v20 sempre retorna `true`. |
| `bool fijarEfectoPantalla(const char * nombre,float intensidad,float segundos=0.0f)` | Ativa ou ajusta o efeito de tela definido pelo fragment shader `nombre` do projeto, levando sua intensidade (0 a 1) ao valor indicado em `segundos` (0 aplica imediatamente); só é visto no jogo (requer serviços v28). Retorna `false` se não foi aplicado. |
| `float efectoPantalla(const char * nombre) const` | Retorna a intensidade atual do efeito de tela indicado, ou 0 se não existir ou não houver serviços v28. |
| `bool fijarParametroEfectoPantalla(const char * nombre,int indice,float valor)` | Define o parâmetro numérico de índice `indice` do efeito de tela indicado (requer serviços v28). Retorna `false` se não foi aplicado. |
| `void quitarEfectosPantalla()` | Remove todos os efeitos de tela ativos (requer serviços v28). |
| `bool raycastCapas(float ox,float oy,float oz,float dx,float dy,float dz,float alcance,unsigned int mascaraCapas,float * distancia=nullptr,void ** collider=nullptr)` | Lança um raio a partir da origem na direção fornecida até `alcance` que só atinge colliders das camadas incluídas em `mascaraCapas`; se acertar, escreve a distância e o collider nos ponteiros opcionais (requer serviços v29). Retorna `true` se houve impacto. |
| `bool raycastIgnorando(float ox,float oy,float oz,float dx,float dy,float dz,float alcance,const GameObject * ignorarObjeto,unsigned int mascaraCapas=0xFFFFFFFFu,float * distancia=nullptr,void ** collider=nullptr)` | Lança um raio filtrado por camadas que ignora os colliders de `ignorarObjeto`, e escreve a distância e o collider atingido nos ponteiros opcionais (requer serviços v30). Retorna `true` se houve impacto. |
| `unsigned int mascaraDeCapa(const char * nombre) const` | Retorna o bit de máscara da camada com esse nome, combinável com `\|`, ou 0 se não existir ou se não houver serviços v29. |
| `bool cuerpoDormido(const GameObject * objeto) const` | Retorna `true` se o corpo físico do objeto estiver adormecido (requer serviços v29). |
| `bool despertarCuerpo(GameObject * objeto)` | Acorda o corpo físico do objeto. Retorna `false` se não tiver corpo ou não houver serviços v29. |
| `const char * calidadPerfil() const` | Retorna o perfil de qualidade gráfica atual (`bajo`, `medio`, `alto` ou `personalizado`); sem serviços v29, retorna `personalizado`. |
| `bool calidadFijarPerfil(const char * perfil)` | Aplica o perfil de qualidade gráfica indicado. Retorna `false` se o perfil não for válido ou se não houver serviços v29. |
| `template<class T,void (T::* Metodo)(float)> std::int64_t alPasoFijo(T * propio)` | Inscreve o método `Metodo` de `propio` no evento `PasoFijo`, de modo que é invocado no início de cada subpasso fixo da física com sua duração em segundos; a inscrição é liberada ao parar ou descarregar o script (requer serviços v29). Retorna o id da inscrição, ou 0 se não foi possível. |
| `MotorScript::Red red() const` | Retorna um wrapper `MotorScript::Red` sobre os serviços de rede deste script. |
| `MotorScript::Escenas escenas() const` | Retorna um wrapper `MotorScript::Escenas` sobre os serviços de cenas deste script. |
| `MotorScript::Partida partida() const` | Retorna um wrapper `MotorScript::Partida` sobre os dados da partida deste script. |
| `void cerrarJuego() const` | Solicita o fechamento do jogo se os serviços v32 oferecerem a operação. |
| `void fijarEscalaTiempo(float escala) const` | Define a escala de tempo global do jogo se os serviços v32 oferecerem a operação. |
| `float escalaTiempo() const` | Retorna a escala de tempo global do jogo, ou 1 se os serviços v32 não a oferecerem. |
| `float deltaTimeSinEscala() const` | Retorna a duração do último frame em segundos sem aplicar a escala de tempo, ou 0 se os serviços v32 não a oferecerem. |
| `std::vector<GameObject * > objetosConEtiqueta(const char * etiqueta) const` | Retorna todos os `GameObject` com a tag indicada, consultando primeiro o total e depois preenchendo um vetor do tamanho exato; vazio se não houver serviços v15 ou se a tag for nula. |
| `std::vector<GameObject * > objetosConNombre(const char * nombre) const` | Retorna todos os `GameObject` com o nome indicado, consultando primeiro o total e depois preenchendo um vetor do tamanho exato; vazio se não houver serviços v15 ou se o nome for nulo. |
| `bool materialFijarOpacidad(GameObject * objeto,float opacidad) const` | Define a opacidade do material do objeto por meio da `api` v19. Retorna `false` se não foi aplicada ou se a operação não estiver disponível. |
| `bool materialFijarModoTransparencia(GameObject * objeto,int modo,float umbralRecorte=0.5f) const` | Define o modo de transparência do material do objeto e o limiar de recorte usado no modo de recorte, por meio da `api` v19. Retorna `false` se não foi aplicado. |
| `bool materialFijarUvOffset(GameObject * objeto,float u,float v) const` | Define o deslocamento de coordenadas UV do material do objeto por meio da `api` v19. Retorna `false` se não foi aplicado. |
| `bool materialFijarUvScale(GameObject * objeto,float u,float v) const` | Define a escala de coordenadas UV do material do objeto por meio da `api` v19. Retorna `false` se não foi aplicada. |
| `bool materialFijarShader(GameObject * objeto,const char * rutaFragment,const char * rutaVertex=nullptr) const` | Atribui ao material do objeto o shader de fragmentos `rutaFragment` e, opcionalmente, o de vértices `rutaVertex` por meio da `api` v19; um caminho nulo ou vazio restaura o shader padrão. Retorna `false` se não foi aplicado. |
| `int modeloCantidadVertices(const GameObject * objeto) const` | Retorna a quantidade de vértices do modelo do objeto, ou 0 se ele não tiver modelo ou se a `api` v19 não estiver disponível. |
| `int modeloLeerVertices(const GameObject * objeto,float * outXyz,int maxVertices) const` | Copia até `maxVertices` posições XYZ do modelo do objeto em `outXyz` e retorna a quantidade copiada, ou 0 se não foi possível. |
| `bool modeloActualizarVertices(GameObject * objeto,const float * xyz,int cantidadVertices,bool recalcularNormales=true) const` | Substitui as posições locais dos vértices do modelo do objeto pelas de `xyz` (clonando a malha compartilhada se necessário) e, se `recalcularNormales` for verdadeiro, recalcula as normais. Retorna `false` se não foi aplicado. |
| `virtual std::vector<ReflejoScripts::DefCampo> camposReflejados() const` | Retorna as definições dos campos editáveis do script; os scripts que usam as macros `REFLECT_*` o implementam e a versão base retorna um vetor vazio. |

#### `struct IScriptBehaviour::ParTareas`

Par de funções (`primera` e `segunda`) guardado no heap para passar lambdas com captura à interface C de tarefas, com funções estáticas para executá-las e liberá-las.

| Função | Descrição |
|---|---|
| `static void correrPrimera(void * d)` | Executa a função `primera` do `ParTareas` apontado por `d`. |
| `static void correrSegunda(void * d)` | Executa a função `segunda` do `ParTareas` apontado por `d`. |
| `static void liberar(void * d)` | Destrói o `ParTareas` apontado por `d`. |

### [`Behaviour/ManifiestoScriptsPrecompilados.h`](../../FunshiEngineGL/src/Behaviour/ManifiestoScriptsPrecompilados.h)

#### `struct EntradaScriptPrecompilado`

Entrada de um manifesto de scripts pré-compilados: caminho relativo do fonte, classe, linguagem e caminho relativo do artefato compilado.

#### `struct ManifiestoScriptsPrecompilados`

Manifesto que associa os fontes de scripts de um projeto exportado aos seus artefatos compilados em `scripts_bin`, junto com a versão do formato, a versão de runtime e de API de scripts e a plataforma. Oferece funções estáticas para escrevê-lo e lê-lo como JSON e para localizar o artefato de um script com um cache protegido por mutex.

| Função | Descrição |
|---|---|
| `static std::string normalizarRutaRelativa(const std::string & ruta)` | Converte `\` em `/`, remove os prefixos `./` e as barras iniciais e compacta barras repetidas; retorna o caminho resultante. |
| `static std::string extraerClaveRelativa(const std::string & dirBase,const std::string & fuente)` | Calcula a chave relativa de um código-fonte: seu caminho relativo canônico a `dirBase` se ficar dentro dele; caso contrário, a parte a partir da última pasta `scripts/` com prefixo `Scripts/`; e em último caso o caminho normalizado. Retorna uma string vazia se `fuente` estiver vazio. |
| `static std::string rutaPorDefecto(const std::string & dirBase)` | Retorna o caminho `scripts_bin/manifiesto.json` dentro de `dirBase`, ou uma string vazia se `dirBase` estiver vazio. |
| `static std::string directorioBaseRuntime()` | Retorna o diretório base dos scripts pré-compilados: o valor da variável de ambiente `FUNSHI_PRECOMPILED_DIR`, se estiver definida e não vazia, ou o diretório do executável. |
| `static bool escribir(const std::string & rutaArchivo,const ManifiestoScriptsPrecompilados & manifiesto)` | Escreve o manifesto como JSON indentado em `rutaArchivo`, criando os diretórios necessários, normalizando os caminhos das entradas e derivando `apiVersion` de `runtimeVersion` se estiver vazia; invalida o cache desse arquivo. Retorna `false` se o caminho estiver vazio ou a escrita falhar. |
| `static bool leer(const std::string & rutaArchivo,ManifiestoScriptsPrecompilados & salida)` | Lê o manifesto JSON de `rutaArchivo` em `salida`, normalizando caminhos, derivando `apiVersion` se faltar e descartando entradas sem artefato ou sem linguagem. Retorna `false` se o arquivo não puder ser aberto ou interpretado, se não for um objeto ou se sua `version` for menor que 1. |
| `static bool buscarArtefacto(const std::string & dirBase,const std::string & fuente,const std::string & clase,const std::string & lenguaje,int runtimeEsperado,std::string & rutaArtefactoOut,std::string & errorOut)` | Busca no manifesto de `dirBase` (em cache sob mutex e recarregado se mudou) o artefato do fonte por linguagem, caminho e classe, depois por linguagem e caminho e, por último, por nome de arquivo se for único. Retorna `true` e seu caminho em `rutaArtefactoOut` se existir em disco; retorna `false`, com mensagem em `errorOut`, se a versão de runtime não coincidir com `runtimeEsperado`. |

### [`Behaviour/ManifiestoScriptsPrecompilados.cpp`](../../FunshiEngineGL/src/Behaviour/ManifiestoScriptsPrecompilados.cpp)

#### `struct (anônimo)::CacheManifiesto`

Cache em memória de um manifesto de scripts pré-compilados lido do disco, invalidado pela data de modificação e pelo tamanho do arquivo, com índices por linguagem e caminho mais classe, por linguagem e caminho, e por linguagem e nome de arquivo (com contagem de correspondências).

#### Funções livres e internas

| Função | Descrição |
|---|---|
| `std::string aMinusculas(std::string s)` | Retorna uma cópia da string com seus caracteres ASCII convertidos para minúsculas. |
| `bool mismaRutaRelativa(const std::string & a,const std::string & b)` | Compara dois caminhos relativos: no Windows sem diferenciar maiúsculas; em outros sistemas exige igualdade exata, a menos que ambos comecem com `scripts/` em qualquer combinação de maiúsculas e o resto coincida. |
| `std::string nombreArchivo(const std::string & ruta)` | Retorna o último componente de um caminho, separando por `/` ou `\`. |
| `std::string claveRutaNorm(const std::string & rutaRel)` | Normaliza um caminho relativo para usá-lo como chave de busca: no Windows converte-o para minúsculas; em outros sistemas apenas reescreve em minúsculas um prefixo `scripts/`. |
| `std::mutex & mutexCacheManifiesto()` | Retorna o mutex estático que protege o mapa de caches de manifestos. |
| `std::unordered_map<std::string,CacheManifiesto> & mapaCacheManifiesto()` | Retorna o mapa estático de caches de manifestos indexado pelo caminho do arquivo de manifesto. |

### [`Behaviour/RedScript.h`](../../FunshiEngineGL/src/Behaviour/RedScript.h)

#### `enum MotorScript::CanalRed`

Canal de envio de uma mensagem de rede: `NoConfiable` (pode se perder), `Confiable` (sempre chega, em qualquer ordem) ou `EnOrden` (sempre chega e na ordem de envio).

#### `enum MotorScript::MotivoRed`

Motivo pelo qual uma conexão foi interrompida ou falhou, por exemplo `CerradaPorOtro`, `SinRespuesta`, `ServidorLleno`, `VersionDistinta`, `JuegoDistinto`, `ClaveIncorrecta`, `EnvioPerdido`, `CerradaLocal`, `RechazadoPorServidor`, `Expulsado`, `NombreNoResuelto` ou `SinEntrada`; `Ninguno` indica que não há motivo.

#### `class MotorScript::EscritorMensaje`

Construtor de mensagens de rede binárias para scripts: adiciona inteiros e reais de 32 bits em little-endian, lógicos como um byte, textos precedidos por seu comprimento de 16 bits e bytes brutos, com uma interface encadeável.

| Função | Descrição |
|---|---|
| `EscritorMensaje & entero(std::int32_t v)` | Acrescenta um inteiro de 32 bits em little-endian e retorna o próprio escritor. |
| `EscritorMensaje & real(float v)` | Adiciona um `float` de 32 bits em little-endian e retorna o próprio escritor. |
| `EscritorMensaje & logico(bool v)` | Adiciona um byte 1 ou 0 de acordo com o valor lógico e retorna o próprio escritor. |
| `EscritorMensaje & texto(const std::string & v)` | Adiciona o comprimento do texto como inteiro de 16 bits em little-endian seguido de seus bytes, truncando em 65535 bytes, e retorna o próprio escritor. |
| `EscritorMensaje & bytes(const void * datos,int tam)` | Adiciona `tam` bytes brutos a partir de `datos` (nada se o ponteiro for nulo ou se `tam` não for positivo) e retorna o próprio escritor. |
| `const void * datos() const` | Retorna um ponteiro para o conteúdo montado da mensagem. |
| `int tam() const` | Retorna o tamanho em bytes da mensagem montada. |
| `void vaciar()` | Apaga o conteúdo da mensagem para reutilizar o escritor. |
| `EscritorMensaje & poner(const void * v,int n)` | Copia um valor de 4 bytes, inverte sua ordem se a máquina não for little-endian e adiciona os primeiros `n` bytes à mensagem; retorna o próprio escritor. |
| `static bool esLittleEndian()` | Retorna `true` se a máquina armazenar os inteiros em little-endian. |

#### `class MotorScript::LectorMensaje`

Leitor sequencial de uma mensagem de rede montada com `EscritorMensaje`, que lê os valores na mesma ordem; se faltarem dados, retorna 0, `false` ou uma string vazia e `ok()` passa a `false`. Não copia o buffer.

| Função | Descrição |
|---|---|
| `LectorMensaje(const void * datos,int tam)` | Constrói um leitor sobre o buffer dado, sem copiá-lo; com um ponteiro nulo, o tamanho fica em 0. |
| `std::int32_t entero()` | Lê um inteiro de 32 bits em little-endian, ou retorna 0 e marca a falha se não restarem 4 bytes. |
| `float real()` | Lê um `float` de 32 bits em little-endian, ou retorna 0 e marca a falha se não restarem 4 bytes. |
| `bool logico()` | Lê um byte e retorna `true` se for diferente de 0, ou `false` e marca a falha se não restarem dados. |
| `std::string texto()` | Lê um texto precedido por seu comprimento de 16 bits, ou retorna uma string vazia e marca a falha se a mensagem não contiver o comprimento ou os bytes completos. |
| `const void * datos() const` | Retorna o ponteiro para o buffer completo da mensagem. |
| `int tam() const` | Retorna o tamanho total da mensagem em bytes. |
| `int quedan() const` | Retorna a quantidade de bytes que restam por ler. |
| `bool ok() const` | Retorna `false` se alguma leitura encontrou dados faltando. |
| `bool falta()` | Marca a leitura como com falha, move a posição para o final do buffer e retorna `false`. |
| `void sacar(void * v)` | Copia 4 bytes da posição atual para `v`, invertendo a ordem se a máquina não for little-endian, e avança; se não restarem 4 bytes, marca a falha sem escrever. |

#### `class MotorScript::Red`

Wrapper C++ para scripts sobre os serviços de rede de `ScriptServices` (requer versão 21; a troca de cena compartilhada exige 22). Permite iniciar um servidor ou conectar-se como cliente, consultar o estado e os jogadores, enviar e receber mensagens por tipo e canal e inscrever-se em avisos de conexão, desconexão, entrada e cena pronta; é obtido a partir de `IScriptBehaviour::red()` e usado a partir da thread principal.

| Função | Descrição |
|---|---|
| `explicit Red(const ScriptServices * s)` | Constrói o wrapper sobre a tabela de serviços; se for nula ou de versão inferior a 21, guarda `nullptr` e todas as operações ficam sem efeito. |
| `bool disponible() const` | Retorna `true` se o motor oferecer os serviços de rede. |
| `bool iniciarServidor(int puerto,int maxJugadores=8,const std::string & clave="",unsigned idJuego=0,bool dedicado=false,const std::string & ipEscucha="") const` | Abre uma partida como servidor na porta fornecida, com um máximo de jogadores, uma senha opcional (vazia admite qualquer um), um `idJuego` que rejeita outros jogos se não for 0, o IP de escuta opcional e, com `dedicado`, sem jogador local 0. Retorna `false` se não foi possível iniciar. |
| `bool conectar(const std::string & direccion,int puerto,const std::string & clave="",const std::string & datosEntrada="",unsigned idJuego=0) const` | Inicia a conexão como cliente ao endereço (IP ou nome) e à porta informados com a chave, o texto `datosEntrada` que o servidor recebe em `alPedirEntrada` e o `idJuego`. Retorna `false` se não foi possível iniciá-la. |
| `void desconectar() const` | Encerra a partida ou a conexão atual. |
| `bool expulsar(int jugador) const` | A partir do servidor, expulsa o jogador com esse id. Retorna `false` se não foi possível. |
| `bool esServidor() const` | Retorna `true` se este motor estiver executando uma partida como servidor. |
| `bool conectando() const` | Retorna `true` se houver uma conexão como cliente em andamento que ainda não concluiu a entrada. |
| `bool estaConectado() const` | Retorna `true` se estiver conectado como cliente dentro de uma partida. |
| `bool enPartida() const` | Retorna `true` se for servidor ou cliente conectado. |
| `int miId() const` | Retorna o id de jogador próprio: 0 para o servidor, 1 ou mais para os clientes, ou -1 sem partida. |
| `std::vector<int> jugadores() const` | Retorna os ids dos jogadores da partida, consultando primeiro o total e depois preenchendo o vetor. |
| `float ping(int jugador=0) const` | Retorna o tempo de ida e volta em milissegundos com o jogador indicado (no cliente, com o servidor), ou -1 se for desconhecido ou se não houver serviços. |
| `float perdida(int jugador=0) const` | Retorna a fração de pacotes perdidos (0 a 1) com o jogador indicado, ou 0 se não houver serviços. |
| `MotivoRed ultimoMotivo() const` | Retorna o motivo da última queda ou falha de conexão, ou `MotivoRed::Ninguno`. |
| `bool enviar(int jugador,const std::string & tipo,const EscritorMensaje & m,CanalRed canal=CanalRed::EnOrden) const` | Envia ao jogador indicado a mensagem montada com o tipo e o canal informados. Retorna `false` se não foi possível enviá-la. |
| `bool enviar(int jugador,const std::string & tipo,const void * datos,int tam,CanalRed canal=CanalRed::EnOrden) const` | Envia ao jogador indicado `tam` bytes de `datos` com o tipo e o canal informados; o jogador -1 envia para todos a partir do servidor ou para o servidor a partir de um cliente. Retorna `false` se não foi possível enviá-los. |
| `bool enviarATodos(const std::string & tipo,const EscritorMensaje & m,CanalRed canal=CanalRed::EnOrden) const` | Envia a mensagem a todos os jogadores se for servidor, ou ao servidor se for cliente. Retorna `false` se não foi possível enviá-la. |
| `bool recibir(int & jugador,std::string & tipo,std::vector<std::uint8_t> & datos) const` | Retira a próxima mensagem que nenhum ouvinte tomou e escreve o jogador, o tipo e os bytes nos parâmetros de saída, consultando primeiro seu tamanho. Retorna `false` se não houver mensagens. |
| `int alRecibir(const std::string & tipo,std::function<void (int jugador,LectorMensaje & mensaje)> f) const` | Registra uma função que recebe o jogador emissor e um `LectorMensaje` para cada mensagem do tipo indicado. Retorna um id para `quitarOyente`, ou 0 se não foi possível. |
| `int alConectarJugador(std::function<void (int jugador)> f) const` | No servidor, registra uma função invocada com o id de cada jogador que entra. Retorna o id do ouvinte, ou 0 se não foi possível. |
| `int alDesconectarJugador(std::function<void (int jugador,MotivoRed motivo)> f) const` | No servidor, registra uma função invocada com o id e o motivo quando um jogador sai. Retorna o id do ouvinte, ou 0 se não foi possível. |
| `int alConectarse(std::function<void ()> f) const` | No cliente, registra uma função invocada ao concluir a entrada na partida. Retorna o id do ouvinte, ou 0 se não foi possível. |
| `int alFallarConexion(std::function<void (MotivoRed motivo)> f) const` | No cliente, registra uma função invocada com o motivo quando não foi possível entrar na partida. Retorna o id do ouvinte, ou 0 se não foi possível. |
| `int alPerderConexion(std::function<void (MotivoRed motivo)> f) const` | No cliente, registra uma função invocada com o motivo quando uma conexão já estabelecida é interrompida. Retorna o id do ouvinte, ou 0 se não foi possível. |
| `int alPedirEntrada(std::function<bool (int jugador,const std::string & texto)> f) const` | No servidor, registra uma função que recebe o jogador e o texto de entrada de quem deseja entrar; se ela retornar `false`, a entrada é rejeitada. Retorna o id do ouvinte, ou 0 se não foi possível. |
| `bool quitarOyente(int id) const` | Remove o ouvinte de rede com esse id. Retorna `false` se não existia. |
| `bool cambiarEscenaParaTodos(const std::string & escena) const` | A partir do servidor, troca para a cena indicada junto com todos os jogadores; os que entram depois vão direto para ela e as mensagens aguardam os scripts da nova cena enquanto ela carrega (requer v22). Retorna `false` se não foi aceito. |
| `int alEscenaListaEnTodos(std::function<void (const std::string & escena)> f) const` | No servidor, registra uma função invocada com o nome da cena quando todos os jogadores terminaram de carregá-la (requer v22). Retorna o id do ouvinte, ou 0 se não foi possível. |
| `int suscribir(int aviso,const std::string & tipo,std::function<void (AvisoRedScript &)> f) const` | Cria um `Oyente` no heap e o registra com `redSuscribir` para o aviso e o tipo de mensagem dados; o motor assume sua liberação. Retorna o id, ou 0 se a função estiver vazia ou se não houver serviços. |

#### `struct MotorScript::Red::Oyente`

Adaptador que guarda no heap a `std::function` de um ouvinte de rede e expõe `llamar` e `liberar` para a interface C de serviços.

| Função | Descrição |
|---|---|
| `static void llamar(void * d,AvisoRedScript * a)` | Invoca a função do ouvinte apontado por `d` com o aviso de rede recebido. |
| `static void liberar(void * d)` | Destrói o `Oyente` apontado por `d`. |

### [`Behaviour/ScriptAudioHandles.h`](../../FunshiEngineGL/src/Behaviour/ScriptAudioHandles.h)

#### `class ScriptAudioHandles`

Lista de handles de som iniciados por scripts, que permite removê-los individualmente e pará-los todos de uma vez com uma função de parada fornecida pelo chamador.

| Função | Descrição |
|---|---|
| `void registrar(int handle)` | Adiciona o handle à lista se for maior ou igual a 0. |
| `void retirar(int handle)` | Remove da lista todas as ocorrências do handle. |
| `template<typename Detener> void detenerTodos(Detener && detener)` | Invoca `detener` com cada handle registrado e esvazia a lista. |

### [`Behaviour/ScriptGameObject.h`](../../FunshiEngineGL/src/Behaviour/ScriptGameObject.h)

#### `struct MotorScript::ApiScriptGameObject`

Tabela de ponteiros de função que o motor entrega a cada script para operar sobre um `GameObject` (nome, transformação local e global, física do `RigidBody`, tags, partículas, animadores, sprites, câmeras, materiais, terreno, ossos e vértices de malha) sem que a biblioteca do script seja vinculada ao motor. Seus campos só são adicionados ao final e o campo final `version` permite aos scripts verificar quais funções existem.

#### `struct MotorScript::AvisoRedScript`

Dados que um ouvinte de rede recebe: código de aviso (1 a 8), jogador envolvido, motivo da desconexão e, conforme o aviso, o tipo, os bytes, o tamanho e o canal da mensagem, o texto de entrada ou a cena, e o indicador `aceptar`, que o ouvinte de `PedirEntrada` define como `false` para rejeitar. Os ponteiros só são válidos durante a chamada.

#### `struct MotorScript::AvisoEscenaScript`

Dados que um ouvinte de cena recebe pela interface C: aviso (1 `CargarEscena`, 2 `DescargarEscena`), a cena que foi aberta ou que é deixada e a outra cena envolvida. Os textos só são válidos durante a chamada.

#### `struct MotorScript::FiltroEventoScriptC`

Filtro de inscrição no bus global de eventos na interface C: nome do evento (obrigatório), objeto opcional, tags opcionais dos participantes de uma colisão e chave opcional que evita duplicatas por instância de script.

#### `struct MotorScript::EventoScriptC`

Evento entregue a um ouvinte do bus global na interface C: nome, origem (1 motor, 2 personalizado), carga de texto, emissor e, em colisões, tipo de contato, objetos, colliders, ids, nomes, tags, ponto, normal, impulso e se é sensor. Os textos só são válidos durante a chamada.

#### `struct MotorScript::ScriptServices`

Tabela de ponteiros de função com os serviços de cena para scripts: áudio e música, busca e criação de objetos, entrada de teclado, mouse e ações, física e raycast, prefabs, interfaces web e nativas, rede, cenas, dados de partida, tarefas em segundo plano, eventos, efeitos de tela, navegação, janela e tela de carregamento. Só cresce adicionando campos ao final e seu campo `version` permite aos scripts verificar a disponibilidade de cada grupo.

#### `struct MotorScript::ServiciosEscenasScript`

Conjunto de callbacks com um `contexto` opaco que `GameScene` fornece ao entrar em Play para que os serviços de scripts solicitem trocas de cena, consultem a cena atual e a lista de cenas e levem ou mantenham objetos entre cenas. Os textos retornados são válidos até a próxima troca de cena.

#### `struct MotorScript::EstadoPantallaCarga`

Estado compartilhado da tela de carregamento entre scripts, `GameScene` e o loop principal: se ela se encontra habilitada e visível, o caminho da imagem, o texto (por padrão `Cargando...`) e a cor de fundo RGBA.

#### Funções livres e internas

| Função | Descrição |
|---|---|
| `const ApiScriptGameObject * tablaApi()` | Retorna a tabela estática `ApiScriptGameObject` (versão 19) que o motor injeta nos scripts, com cada função envolvida por `GuardiaHiloScript` para que só atue a partir da thread principal, exceto `imprimirConsola`, que pode ser chamada a partir de qualquer thread. |
| `const ScriptServices * tablaServicios()` | Retorna a tabela estática `ScriptServices` (versão 32) que o motor injeta nos scripts; quase todas as suas funções são envolvidas por `GuardiaHiloScript` e só atuam a partir da thread principal, enquanto as de tarefas podem ser chamadas a partir de qualquer thread. |
| `void inyectarServiciosScript(AudioEngine * audio,SceneRegistry * escena,InputScripts * input,PhysicsEngine * fisica=nullptr,EditorController * editor=nullptr,EstadoInterfaces * interfaces=nullptr,SistemaParticulas * particulas=nullptr,bool (* fijarCamara)(void * contexto,GameObject * camara)=nullptr,void * contextoCamara=nullptr)` | Conecta os serviços de scripts aos subsistemas da cena (áudio, registro, entrada, física, editor, interfaces, partículas e callback de câmera). Ao desconectar com áudio, cena e entrada nulos, para os sons de scripts e remove os efeitos de tela; sem cena, descarta as requisições de objetos e a grade de navegação. |
| `void inyectarEscenasScript(const ServiciosEscenasScript * servicios)` | Copia os callbacks de cenas que os serviços de scripts usarão; com `nullptr`, desconecta-os. |
| `void procesarPeticionesObjetos()` | Aplica ao final do frame as requisições acumuladas pelos scripts: insere os objetos novos (registrando seu `RigidBody` na física), adiciona os componentes pendentes respeitando que haja um único collider e que o corpo exija collider, e destrói os objetos marcados. Sem editor ou cena, descarta todas as requisições. As inserções entram em modo lote: a vista plana da cena é reconstruída uma única vez, antes de aplicar componentes e remoções. Os pais, os objetos de destino e os objetos a destruir são resolvidos pelo seu `ObjetoHandle`: um pedido cujo objeto foi excluído antes não é aplicado, mesmo que outro objeto ocupe seu endereço. |
| `void esperarGuardadosUsuarioPendientes()` | Bloqueia a thread chamadora até que o contador de salvamentos assíncronos em andamento chegue a 0; é usada ao parar o Play e antes de desligar o pool compartilhado. |
| `bool cierreJuegoSolicitado()` | Retorna se um script solicitou o fechamento do jogo, sem consumir a solicitação. |
| `bool consumirSolicitudCierreJuego()` | Retorna se havia uma solicitação de fechamento do jogo e a apaga na mesma operação atômica. |
| `void fijarDeltaTimeSinEscala(float dt)` | Salva de forma atômica a duração do último frame sem escala, para que os scripts a leiam. |
| `float obtenerEscalaTiempo()` | Retorna a escala de tempo global, lida de forma atômica. |
| `void fijarEscalaTiempoMotor(float escala)` | Salva a escala de tempo global limitada entre 0 e 10; um valor não finito a deixa em 1. |
| `const EstadoPantallaCarga & estadoPantallaCarga()` | Retorna uma referência ao estado compartilhado da tela de carregamento. |
| `void fijarPantallaCargaVisibleMotor(bool visible)` | Marca a tela de carregamento como visível ou oculta; é usada pelo motor enquanto carrega uma cena. |
| `void reiniciarEstadoRuntimeV32()` | Restaura o estado compartilhado de execução de scripts: apaga a solicitação de fechamento, volta a escala de tempo para 1 e o delta sem escala para 0, restaura a tela de carregamento padrão e limpa a marca de janela modificada. |
| `void capturarEstadoVentanaEditor()` | Ao entrar em Play, guarda uma cópia do tamanho, da tela cheia e da sincronização vertical da janela (e dos valores em memória sem janela) e limpa a marca de janela modificada. |
| `void restaurarEstadoVentanaEditorSiModificada()` | Se algum script alterou a janela durante o Play, restaura o estado de janela capturado ao entrar e os valores em memória; se não houve alterações, não faz nada. |

### [`Behaviour/ScriptGameObject.cpp`](../../FunshiEngineGL/src/Behaviour/ScriptGameObject.cpp)

#### Funções livres e internas

| Função | Descrição |
|---|---|
| `float posicionEje(const void * objeto,int eje)` | Retorna o componente `eje` (0 X, 1 Y, 2 Z) da posição local do `Transform` do objeto, ou 0 se o objeto for nulo ou não tiver `Transform`. |
| `Transform * transformDe(void * objeto)` | Retorna o componente `Transform` do `GameObject` apontado, ou `nullptr` se o ponteiro for nulo ou não o tiver. |
| `void sincronizarFisicaSubarbol(Entity * raiz)` | Percorre recursivamente a entidade e seus filhos e, para cada `RigidBody`, copia a transformação do objeto para o corpo físico com `syncGameObjectToPhysics`. |
| `void fijarPosicion(void * objeto,float x,float y,float z)` | Define a posição local do objeto se diferir da atual em mais de 1e-6 e sincroniza com a física os corpos do objeto e de seus descendentes. |
| `void fijarEscala(void * objeto,float x,float y,float z)` | Define a escala local do objeto se diferir da atual em mais de 1e-6 e sincroniza com a física os corpos do objeto e de seus descendentes. |
| `void fijarRotacionEjes(void * objeto,float angulo,float x,float y,float z)` | Define a rotação local do objeto como ângulo em radianos (convertido em graus) em torno do eixo (x, y, z) se ela mudar, e sincroniza com a física a subárvore do objeto. |
| `void fijarRotacionCuaternionObjeto(void * objeto,float x,float y,float z,float w)` | Normaliza o quatérnio (x, y, z, w), converte-o em ângulo e eixo e o aplica com `fijarRotacionEjes`; ignora componentes não finitos e usa a rotação identidade se a norma ou o ângulo forem quase nulos. |
| `void fijarRotacionEulerObjeto(void * objeto,float pitchRad,float yawRad,float rollRad)` | Converte os ângulos de Euler em radianos (pitch, yaw, roll) em um quatérnio na ordem intrínseca Y-X-Z e o aplica ao objeto; ignora valores não finitos. |
| `bool fijarVelocidadHorizontal(void * objeto,float x,float z)` | Define a velocidade no mundo do `RigidBody` do objeto nos eixos X e Z. Retorna `false` se o objeto não tiver corpo ou o corpo rejeitar a operação. |
| `bool saltar(void * objeto,float velocidad)` | Aplica um salto com a velocidade vertical dada ao `RigidBody` do objeto, apenas se o corpo estiver apoiado. Retorna `false` se não tiver corpo ou não puder saltar. |
| `RigidBody * cuerpoDe(const void * objeto)` | Retorna o `RigidBody` do objeto apontado, ou `nullptr` se o ponteiro for nulo ou não tiver corpo físico. |
| `float masaObjeto(const void * objeto)` | Retorna a massa do `RigidBody` do objeto, ou 0 se ele não tiver corpo. |
| `bool fijarMasaObjeto(void * objeto,float masa)` | Define a massa do `RigidBody` do objeto. Retorna `false` se não tiver corpo ou o valor for rejeitado. |
| `bool usaGravedadObjeto(const void * objeto)` | Retorna `true` se o `RigidBody` do objeto usar gravidade; `false` se não tiver corpo. |
| `bool fijarUsoGravedadObjeto(void * objeto,bool usar)` | Ativa ou desativa a gravidade do `RigidBody` do objeto. Retorna `false` se não tiver corpo. |
| `float escalaGravedadObjeto(const void * objeto)` | Retorna o fator de escala de gravidade do `RigidBody` do objeto, ou 0 se não tiver corpo. |
| `bool fijarEscalaGravedadObjeto(void * objeto,float escala)` | Define o fator de escala de gravidade do `RigidBody` do objeto. Retorna `false` se não tiver corpo ou o valor for rejeitado. |
| `float friccionObjeto(const void * objeto)` | Retorna o atrito do `RigidBody` do objeto, ou 0 se não tiver corpo. |
| `bool fijarFriccionObjeto(void * objeto,float friccion)` | Define o atrito do `RigidBody` do objeto. Retorna `false` se não tiver corpo ou o valor for rejeitado. |
| `bool freezeEje(const void * objeto,int eje,bool rotacion)` | Retorna se o eixo indicado do `RigidBody` tem a rotação (com `rotacion` verdadeiro) ou a posição congelada; `false` se não houver corpo. |
| `bool fijarFreeze(void * objeto,bool x,bool y,bool z,bool rotacion)` | Congela ou libera por eixo a rotação (com `rotacion` verdadeiro) ou a posição do `RigidBody` do objeto. Retorna `false` se não tiver corpo. |
| `const char * etiquetaObjeto(const void * objeto)` | Retorna o rótulo do objeto como string C válida enquanto o objeto existir, ou uma string vazia se o ponteiro for nulo. |
| `bool tieneEtiqueta(const void * objeto,const char * etiqueta)` | Retorna `true` se o objeto existir e sua tag for igual à indicada; `false` se a tag for nula ou vazia. |
| `void * objetoDeCollider(const void * collider)` | Retorna o `GameObject` dono do `Collider` apontado, ou `nullptr` se o collider for nulo. |
| `float rotacionEje(void * objeto,int indice)` | Retorna o componente `indice` da rotação ângulo-eixo do `Transform`: o índice 0 é o ângulo convertido em radianos e 1 a 3 são as componentes do eixo; 0 se não houver `Transform`. |
| `float escalaEje(void * objeto,int indice)` | Retorna o componente `indice` da escala local do `Transform`, ou 1 se o objeto não tiver `Transform`. |
| `void imprimirConsola(const char * texto)` | Escreve o texto em `std::cout` com o prefixo `[script]` e uma quebra de linha, sem esvaziar o buffer, e o registra como evento de diagnóstico de nível informação do módulo `Script`; ignora textos nulos. |
| `EmisorParticulas * emisorDe(const void * objeto)` | Retorna o componente `EmisorParticulas` do objeto, ou `nullptr` se não o tiver. |
| `bool emisorActivoObjeto(const void * objeto)` | Retorna `true` se o emissor de partículas do objeto estiver ativo; `false` se não tiver emissor. |
| `bool emisorEstablecerActivoObjeto(void * objeto,bool activo)` | Ativa ou desativa o emissor de partículas do objeto. Retorna `false` se não tiver emissor. |
| `bool emisorFijarTasaObjeto(void * objeto,int cantidadPorSegundo)` | Define a quantidade de partículas emitidas por segundo, limitando os negativos a 0. Retorna `false` se o objeto não tiver emissor. |
| `bool emisorEmitirRafagaObjeto(void * objeto,int cantidad)` | Emite imediatamente `cantidad` partículas no sistema de partículas injetado, a partir da posição e da rotação globais do objeto. Retorna `true` se pelo menos uma foi emitida; `false` se faltar o emissor, o sistema ou a transformação global, ou se a quantidade não for positiva. |
| `Animador2D * animador2DDe(void * objeto)` | Retorna o componente `Animador2D` do objeto, ou `nullptr` se ele não o tiver. |
| `bool animador2DFijarRangoObjeto(void * objeto,int primerFrame,int ultimoFrame,float fps,bool bucle)` | Configura o `Animador2D` do objeto com o intervalo de frames (primeiro frame limitado a no mínimo 0), os fps e o loop, e aplica o frame atual ao objeto. Retorna `false` se não houver animador ou se `fps` não for finito e positivo. |
| `bool animador2DReproducirObjeto(void * objeto,bool reproduciendo)` | Reproduz ou pausa o `Animador2D` do objeto e aplica o frame atual. Retorna `false` se não houver animador. |
| `bool animador2DReiniciarObjeto(void * objeto)` | Reinicia o `Animador2D` do objeto no primeiro frame e o aplica. Retorna `false` se não houver animador. |
| `bool spriteFijarTinteObjeto(void * objeto,float r,float g,float b,float a)` | Define o tom RGBA do `SpriteRenderer` do objeto. Retorna `false` se não tiver sprite ou se algum componente não for finito. |
| `bool spriteFijarFlipXObjeto(void * objeto,bool flip)` | Ativa ou desativa o espelhamento horizontal do `SpriteRenderer` do objeto. Retorna `false` se não tiver sprite. |
| `bool spriteFijarTexturaObjeto(void * objeto,const char * ruta)` | Atribui ao `SpriteRenderer` a textura do caminho dado convertido em absoluto em relação ao projeto, ou remove a textura se o caminho estiver vazio. Retorna `false` se não houver sprite ou se o caminho for nulo. |
| `bool estaActivoObjeto(const void * objeto)` | Retorna `true` se o objeto estiver ativo na hierarquia (ele e todos os seus ancestrais); `false` se for nulo. |
| `void propagarDuenoActivoRigidBodies(GameObject * nodo)` | Percorre recursivamente o objeto e seus filhos e comunica a cada `RigidBody` se seu dono fica ativo na hierarquia. |
| `void fijarActivoObjeto(void * objeto,bool activo)` | Ativa ou desativa o objeto e propaga o novo estado de atividade aos `RigidBody` de sua subárvore. |
| `bool materialFijarDifusoObjeto(void * objeto,float r,float g,float b)` | Define a cor difusa RGB do `Material` do objeto. Retorna `false` se ele não tiver material ou se algum componente não for finito. |
| `bool materialFijarEmisionObjeto(void * objeto,float r,float g,float b)` | Define a cor de emissão RGB do `Material` do objeto. Retorna `false` se ele não tiver material ou se algum componente não for finito. |
| `AnimadorTransform * animadorTransformDe(void * objeto)` | Retorna o componente `AnimadorTransform` do objeto, ou `nullptr` se ele não o tiver. |
| `bool animadorClipObjeto(void * objeto,const char * rutaClip)` | Atribui ao `AnimadorTransform` o clip do caminho dado. Retorna `true` se o clip foi carregado ou se o caminho for vazio; `false` se não houver animador, se o caminho for nulo ou se não foi possível carregar o clip. |
| `bool animadorReproducirObjeto(void * objeto)` | Coloca em reprodução o `AnimadorTransform` do objeto. Retorna `false` se não houver animador. |
| `bool animadorPausarObjeto(void * objeto)` | Pausa o `AnimadorTransform` do objeto. Retorna `false` se não houver animador. |
| `bool animadorReiniciarObjeto(void * objeto)` | Reinicia o `AnimadorTransform` do objeto e aplica a pose atual. Retorna `false` se não houver animador. |
| `AnimadorEsqueletico * animadorEsqueleticoDe(void * objeto)` | Retorna o componente `AnimadorEsqueletico` do objeto, ou `nullptr` se ele não o tiver. |
| `bool esqueletoReproducirClipObjeto(void * objeto,const char * nombreClip,float duracionBlend,bool bucle)` | Reproduz no `AnimadorEsqueletico` o clipe com esse nome, com mistura de `duracionBlend` segundos e loop opcional. Retorna `false` se não houver animador ou o nome for nulo. |
| `bool esqueletoFijarVelocidadObjeto(void * objeto,float velocidad)` | Define a velocidade de reprodução do `AnimadorEsqueletico`. Retorna `false` se não houver animador ou a velocidade for negativa ou não finita. |
| `bool esqueletoPausarObjeto(void * objeto)` | Pausa o `AnimadorEsqueletico` do objeto. Retorna `false` se não houver animador. |
| `bool esqueletoReanudarObjeto(void * objeto)` | Retoma o `AnimadorEsqueletico` do objeto. Retorna `false` se não houver animador. |
| `bool camaraFijarFovObjeto(void * objeto,float fovGrados)` | Define o campo de visão em graus do `CameraComponent` do objeto, limitado entre 5 e 140. Retorna `false` se não houver câmera ou se o valor não for finito. |
| `float camaraObtenerFovObjeto(const void * objeto)` | Retorna o campo de visão em graus da câmera do objeto, ou 45 se ele não tiver câmera. |
| `bool camaraFijarNearPlaneObjeto(void * objeto,float nearPlane)` | Define o plano próximo da câmera do objeto, limitado entre 0,001 e 50. Retorna `false` se não houver câmera ou se o valor não for finito. |
| `float camaraObtenerNearPlaneObjeto(const void * objeto)` | Retorna o plano próximo da câmera do objeto, ou 0,1 se ele não tiver câmera. |
| `bool modeloFijarCapaDibujoObjeto(void * objeto,int capa)` | Define a camada de desenho do `Model` do objeto (0 mundo, 1 primeiro plano, 2 sobreposição 3D), limitando o valor entre 0 e 2. Retorna `false` se ele não tiver modelo. |
| `int modeloObtenerCapaDibujoObjeto(const void * objeto)` | Retorna a camada de desenho do `Model` do objeto, ou 0 se ele não tiver modelo. |
| `bool camaraFijarNearPrimerPlanoObjeto(void * objeto,float nearPlane)` | Define o plano próximo usado para a camada de primeiro plano da câmera do objeto. Retorna `false` se não houver câmera ou se o valor não for finito. |
| `float camaraObtenerNearPrimerPlanoObjeto(const void * objeto)` | Retorna o plano próximo de primeiro plano da câmera do objeto, ou 0,005 se ele não tiver câmera. |
| `bool camaraFijarFovPrimerPlanoObjeto(void * objeto,float fovGrados)` | Define o campo de visão em graus usado para a camada de primeiro plano da câmera do objeto. Retorna `false` se não houver câmera ou se o valor não for finito. |
| `float camaraObtenerFovPrimerPlanoObjeto(const void * objeto)` | Retorna o campo de visão de primeiro plano da câmera do objeto, ou 60 se ele não tiver câmera. |
| `void fijarEtiquetaObjeto(void * objeto,const char * etiqueta)` | Atribui o rótulo ao objeto; um ponteiro nulo atribui um rótulo vazio. |
| `bool rigidBodyFijarActivoObjeto(void * objeto,bool activo)` | Ativa ou desativa o `RigidBody` do objeto. Retorna `false` se não tiver corpo. |
| `bool rigidBodyEstaActivoObjeto(const void * objeto)` | Retorna `true` se o `RigidBody` do objeto estiver ativo; `false` se não tiver corpo. |
| `bool materialRegionFijarDifusoObjeto(void * objeto,const char * region,float r,float g,float b)` | Define a cor difusa do material da região indicada do componente `Materiales`. Retorna `false` se faltar o componente, se a região for nula ou se não existir. |
| `bool materialRegionFijarEmisionObjeto(void * objeto,const char * region,float r,float g,float b)` | Define a cor de emissão do material da região indicada do componente `Materiales`. Retorna `false` se faltar o componente, se a região for nula ou se não existir. |
| `bool terrenoYMundoALocal(const void * objeto,float wx,float wz,const Terreno * & terrenoOut,glm::mat4 & modeloOut,glm::vec3 & localOut)` | Obtém o `Terreno` do objeto, sua matriz de modelo global e o ponto (wx, 0, wz) do mundo transformado em coordenadas locais, escrevendo-os nos parâmetros de saída. Retorna `false` se o objeto não tiver terreno com dados, se as coordenadas não forem finitas ou se a matriz não for invertível. |
| `float terrenoObtenerAlturaObjeto(const void * objeto,float x,float z)` | Retorna a altura em coordenadas de mundo do terreno do objeto no ponto (x, z) do mundo, ou 0 se não for possível calcular. |
| `bool terrenoObtenerNormalObjeto(const void * objeto,float x,float z,float * outNx,float * outNy,float * outNz)` | Escreve nos ponteiros de saída a normal no mundo, normalizada, do terreno do objeto no ponto (x, z) do mundo, usando (0, 1, 0) se ela resultar degenerada. Retorna `false` se não for possível calcular. |
| `bool terrenoEsHuecoObjeto(const void * objeto,float x,float z)` | Retorna `true` se o terreno do objeto tiver um buraco no ponto (x, z) do mundo; `false` se não tiver ou se não for possível calcular. |
| `int terrenoObtenerCapaDominanteObjeto(const void * objeto,float x,float z)` | Retorna o índice da camada de textura dominante do terreno do objeto no ponto (x, z) do mundo, ou -1 se não for possível calcular. |
| `bool animSetBoolObjeto(void * objeto,const char * parametro,bool valor)` | Define o parâmetro lógico indicado em cada animador presente no objeto (`Animador2D`, `AnimadorTransform`, `AnimadorEsqueletico`). Retorna `true` se pelo menos um o recebeu. |
| `bool animSetIntObjeto(void * objeto,const char * parametro,int valor)` | Define o parâmetro inteiro indicado em cada animador presente no objeto. Retorna `true` se pelo menos um o recebeu; `false` se o nome for vazio ou se não houver animadores. |
| `bool animSetFloatObjeto(void * objeto,const char * parametro,float valor)` | Define o parâmetro real indicado em cada animador presente no objeto. Retorna `true` se pelo menos um o recebeu; `false` se o nome for vazio, se o valor não for finito ou se não houver animadores. |
| `bool animTriggerObjeto(void * objeto,const char * parametro)` | Dispara o trigger indicado em cada animador presente no objeto. Retorna `true` se pelo menos um o recebeu. |
| `const char * animEstadoActualObjeto(const void * objeto)` | Retorna o nome do estado atual do grafo de animação do primeiro animador com grafo (`Animador2D`, `AnimadorTransform` ou `AnimadorEsqueletico`), guardado em um buffer local da thread; string vazia se não houver nenhum. |
| `auto tablaApi_PosicionX(const void * o)` | Entrada da tabela de API que retorna a coordenada X da posição local do objeto. |
| `auto tablaApi_PosicionY(const void * o)` | Entrada da tabela de API que retorna a coordenada Y da posição local do objeto. |
| `auto tablaApi_PosicionZ(const void * o)` | Entrada da tabela de API que retorna a coordenada Z da posição local do objeto. |
| `auto tablaApi_RotacionAngulo(const void * o)` | Entrada da tabela de API que retorna o ângulo da rotação local do objeto em radianos. |
| `auto tablaApi_RotacionEjeX(const void * o)` | Entrada da tabela de API que retorna a componente X do eixo de rotação local do objeto. |
| `auto tablaApi_RotacionEjeY(const void * o)` | Entrada da tabela de API que retorna a componente Y do eixo de rotação local do objeto. |
| `auto tablaApi_RotacionEjeZ(const void * o)` | Entrada da tabela de API que retorna a componente Z do eixo de rotação local do objeto. |
| `float posicionGlobalEje(const void * objeto,int eje)` | Retorna o componente `eje` da posição global do objeto, ou 0 se for nulo ou não tiver transformação global. |
| `float tablaApi_PosicionGlobalX(const void * o)` | Entrada da tabela de API que retorna a coordenada X da posição global do objeto. |
| `float tablaApi_PosicionGlobalY(const void * o)` | Entrada da tabela de API que retorna a coordenada Y da posição global do objeto. |
| `float tablaApi_PosicionGlobalZ(const void * o)` | Entrada da tabela de API que retorna a coordenada Z da posição global do objeto. |
| `void adelanteGlobalObjeto(const void * objeto,float * outX,float * outY,float * outZ)` | Escreve nos ponteiros de saída a direção para a frente (-Z local) do objeto em coordenadas de mundo, normalizada; se não houver objeto ou transformação, escreve (0, 0, -1). |
| `bool emisorFijarDireccionObjeto(void * objeto,float x,float y,float z)` | Define a direção de emissão do emissor de partículas do objeto. Retorna `false` se não tiver emissor. |
| `bool socketFijarHuesoObjeto(void * objeto,const char * nombreHueso)` | Atribui ao componente `SocketHueso` do objeto o nome do osso ao qual ele se fixa (vazio se for nulo). Retorna `false` se não tiver o componente. |
| `bool esqueletoPosicionHuesoObjeto(const void * objeto,const char * nombreHueso,float * outX,float * outY,float * outZ)` | Escreve nos ponteiros de saída a posição no mundo do osso indicado do `AnimadorEsqueletico` do objeto. Retorna `false` se o nome estiver vazio, não houver animador ou o osso não existir. |
| `bool esqueletoTransformHuesoObjeto(const void * objeto,const char * nombreHueso,float * outPos3,float * outQuat4)` | Escreve a posição no mundo (3 valores) e a rotação como quatérnio normalizado x, y, z, w (4 valores) do osso indicado, removendo a escala da matriz. Retorna `false` se o nome estiver vazio, não houver animador esquelético ou o osso não existir. |
| `bool animadorFijarIgnorarRootMotionObjeto(void * objeto,bool ignorar)` | Indica ao `AnimadorEsqueletico` do objeto se deve ignorar o movimento raiz das animações. Retorna `false` se não houver animador. |
| `bool animadorIgnoraRootMotionObjeto(const void * objeto)` | Retorna `true` se o `AnimadorEsqueletico` do objeto ignora o movimento raiz; `false` se não o ignora ou se não houver animador. |
| `bool animadorFijarHuesosOcultosObjeto(void * objeto,const char * listaComas)` | Atribui ao `AnimadorEsqueletico` a lista de ossos ocultos separada por vírgulas (vazia se for nula). Retorna `false` se não houver animador. |
| `bool animadorFijarOcultarHuesosEnSombrasObjeto(void * objeto,bool ocultar)` | Indica ao `AnimadorEsqueletico` se os ossos ocultos também são ocultados ao desenhar sombras. Retorna `false` se não houver animador. |
| `auto tablaApi_EscalaX(const void * o)` | Entrada da tabela de API que retorna a escala local do objeto em X. |
| `auto tablaApi_EscalaY(const void * o)` | Entrada da tabela de API que retorna a escala local do objeto em Y. |
| `auto tablaApi_EscalaZ(const void * o)` | Entrada da tabela de API que retorna a escala local do objeto em Z. |
| `auto tablaApi_PosicionCongelada(const void * o,int eje)` | Entrada da tabela de API que retorna se a posição do `RigidBody` estiver congelada no eixo dado. |
| `auto tablaApi_FijarFreezePosicion(void * o,bool x,bool y,bool z)` | Entrada da tabela de API que congela ou libera por eixo a posição do `RigidBody` do objeto. Retorna `false` se não tiver corpo. |
| `auto tablaApi_RotacionCongelada(const void * o,int eje)` | Entrada da tabela de API que retorna se a rotação do `RigidBody` estiver congelada no eixo dado. |
| `auto tablaApi_FijarFreezeRotacion(void * o,bool x,bool y,bool z)` | Entrada da tabela de API que congela ou libera por eixo a rotação do `RigidBody` do objeto. Retorna `false` se não tiver corpo. |
| `bool modeloBoundsLocalObjeto(const void * objeto,float * minX,float * minY,float * minZ,float * maxX,float * maxY,float * maxZ)` | Escreve nos ponteiros de saída os extremos mínimo e máximo da caixa delimitadora local do `Model` do objeto. Retorna `false` se ele não tiver modelo ou se a caixa não estiver disponível. |
| `bool rigidBodyAplicarImpulsoObjeto(void * objeto,float x,float y,float z)` | Aplica um impulso linear ao centro do `RigidBody` do objeto. Retorna `false` se não tiver corpo ou se o corpo o rejeitar. |
| `bool rigidBodyAplicarImpulsoEnPuntoObjeto(void * objeto,float ix,float iy,float iz,float px,float py,float pz)` | Aplica o impulso (ix, iy, iz) no ponto (px, py, pz) em coordenadas de mundo do `RigidBody` do objeto. Retorna `false` se não tiver corpo ou se o corpo o rejeitar. |
| `bool rigidBodyAplicarTorqueObjeto(void * objeto,float x,float y,float z)` | Aplica um torque ao `RigidBody` do objeto. Retorna `false` se não tiver corpo ou se o corpo o rejeitar. |
| `bool rigidBodyFijarVelocidadLinealObjeto(void * objeto,float x,float y,float z)` | Define a velocidade linear do `RigidBody` do objeto. Retorna `false` se não tiver corpo ou se o corpo a rejeitar. |
| `bool rigidBodyObtenerVelocidadLinealObjeto(const void * objeto,float * outX,float * outY,float * outZ)` | Escreve nos ponteiros de saída a velocidade linear do `RigidBody` do objeto. Retorna `false` se não tiver corpo ou se não foi possível lê-la. |
| `bool rigidBodyFijarVelocidadAngularObjeto(void * objeto,float x,float y,float z)` | Define a velocidade angular do `RigidBody` do objeto. Retorna `false` se não tiver corpo ou se o corpo a rejeitar. |
| `bool rigidBodyObtenerVelocidadAngularObjeto(const void * objeto,float * outX,float * outY,float * outZ)` | Escreve nos ponteiros de saída a velocidade angular do `RigidBody` do objeto. Retorna `false` se não tiver corpo ou se não foi possível lê-la. |
| `bool materialFijarOpacidadObjeto(void * objeto,float opacidad)` | Define a opacidade do `Material` do objeto. Retorna `false` se ele não tiver material ou se o valor não for finito. |
| `bool materialFijarModoTransparenciaObjeto(void * objeto,int modo,float umbralRecorte)` | Define o modo de transparência do `Material` (0 opaco, 1 recorte alfa, 2 transparente) e o limiar de recorte alfa. Retorna `false` se não houver material, se o modo ficar fora de 0 a 2 ou se o limiar não for finito. |
| `bool materialFijarUvOffsetObjeto(void * objeto,float u,float v)` | Define o deslocamento UV do `Material` do objeto. Retorna `false` se ele não tiver material ou se algum valor não for finito. |
| `bool materialFijarUvScaleObjeto(void * objeto,float u,float v)` | Define a escala UV do `Material` do objeto. Retorna `false` se ele não tiver material ou se algum valor não for finito. |
| `bool materialFijarShaderObjeto(void * objeto,const char * rutaFragment,const char * rutaVertex)` | Atribui ao `Material` os caminhos de shader de fragmentos e de vértices convertidos em absolutos em relação ao projeto; um caminho nulo ou vazio restaura o shader padrão do motor para essa etapa. Retorna `false` se ele não tiver material. |
| `bool materialRegionFijarOpacidadObjeto(void * objeto,const char * region,float opacidad)` | Define a opacidade do material da região indicada do componente `Materiales`. Retorna `false` se a região não existir, se for nula ou se o valor não for finito. |
| `bool materialRegionFijarUvOffsetObjeto(void * objeto,const char * region,float u,float v)` | Define o deslocamento UV do material da região indicada do componente `Materiales`. Retorna `false` se a região não existir, se for nula ou se algum valor não for finito. |
| `bool materialRegionFijarUvScaleObjeto(void * objeto,const char * region,float u,float v)` | Define a escala UV do material da região indicada do componente `Materiales`. Retorna `false` se a região não existir, se for nula ou se algum valor não for finito. |
| `int modeloCantidadVerticesObjeto(const void * objeto)` | Retorna a quantidade de vértices do `Model` do objeto, ou 0 se ele não tiver modelo. |
| `int modeloLeerVerticesObjeto(const void * objeto,float * outXyz,int maxVertices)` | Copia até `maxVertices` posições XYZ do `Model` do objeto em `outXyz` e retorna a quantidade copiada; 0 se faltar o modelo, se o buffer for nulo ou se `maxVertices` não for positivo. |
| `bool modeloActualizarVerticesObjeto(void * objeto,const float * xyz,int cantidadVertices,bool recalcularNormales)` | Substitui as posições locais dos vértices do `Model` do objeto pelas de `xyz`, clonando a malha compartilhada se necessário, recalculando normais se solicitado e enviando-a novamente para a GPU. Retorna `false` se faltar o modelo, se o buffer for nulo, se a quantidade não for positiva ou se o modelo rejeitar a atualização. |

### [`Behaviour/ScriptGameObjectDetalle.h`](../../FunshiEngineGL/src/Behaviour/ScriptGameObjectDetalle.h)

#### `struct MotorScript::ScriptGameObjectDetalle::AltaPendiente`

Objeto criado por um script que aguarda entrar na cena no final do quadro: possui o `GameObject` novo e guarda o `ObjetoHandle` do pai sob o qual será inserido, um objeto da cena ou uma entrada anterior da mesma fila; se o handle não resolver ao ser processado, entra na raiz.

#### `struct MotorScript::ScriptGameObjectDetalle::ComponentePendiente`

Componente adicionado por um script que aguarda ser aplicado no final do quadro: o `GameObject` de destino, seu `ObjetoHandle` e o componente que possui até então. Ao ser processado, só é aplicado se o handle ainda resolver para o mesmo objeto.

#### `struct MotorScript::ScriptGameObjectDetalle::BajaPendiente`

Objeto que um script marcou para destruir no final do quadro: seu endereço e seu `ObjetoHandle`. Ao ser processado, é excluído o objeto para o qual esse handle resolve, se ainda estiver na cena.

#### `struct MotorScript::GuardiaHiloScript`

Wrapper de template para uma função das tabelas de scripts: seu `llamar` a invoca somente a partir da thread principal e, em outra thread, retorna o valor neutro do tipo de retorno. A macro `SOLO_HILO_PRINCIPAL` obtém o ponteiro para esse wrapper.

| Função | Descrição |
|---|---|
| `static R llamar(A...args)` | Invoca a função encapsulada com os argumentos fornecidos se for executada na thread principal; em outra thread, não a chama e retorna o valor neutro (0, `false`, `nullptr` ou string vazia). |

#### Funções livres e internas

| Função | Descrição |
|---|---|
| `const char * nombreDelObjeto(const void * objeto)` | Retorna o nome (`inputName`) do `GameObject` apontado, ou uma string vazia se o ponteiro for nulo. |
| `inline ObjetoHandle handleDe(const GameObject * objeto)` | Retorna o `ObjetoHandle` do objeto, ou um handle inválido se for nulo. |
| `inline bool mismoObjeto(GameObject * guardado,ObjetoHandle handle,const GameObject * objeto)` | Indica se o objeto vivo `objeto` coincide com o que um pedido guarda: mesmo endereço e mesmo handle. |
| `int serviciosReproducirSonido(const char * ruta,float volumen,bool bucle)` | Reproduz o arquivo de áudio de `ruta`, resolvido em relação à raiz de assets do projeto se for relativo, com o volume e o loop indicados, e registra o handle entre os sons de scripts. Retorna o handle, ou -1 se não houver motor de áudio, se o caminho for nulo ou se não foi possível reproduzir. |
| `int serviciosReproducirSonidoEn(const char * ruta,float x,float y,float z,float volumen,bool bucle)` | Reproduz o arquivo de áudio como som espacial na posição (x, y, z) do mundo e registra seu handle. Retorna o handle, ou -1 se não houver motor de áudio, se o caminho for nulo ou se não foi possível reproduzir. |
| `int serviciosReproducirSonidoEnConAtenuacion(const char * ruta,float x,float y,float z,float volumen,bool bucle,float distMin,float rolloff,float distMax)` | Reproduz o arquivo de áudio como som espacial em (x, y, z) com atenuação configurada por distância mínima, fator de queda e distância máxima, e registra seu handle. Retorna o handle, ou -1 se não houver motor de áudio ou se o caminho for nulo. |
| `void serviciosDetenerSonido(int handle)` | Interrompe o som do handle no motor de áudio, se existir, e o retira da lista de sons de scripts. |
| `void serviciosVolumenEfectos(float volumen)` | Define o volume do bus de efeitos sonoros se houver motor de áudio. |
| `void serviciosFijarVolumenSonido(int handle,float volumen)` | Define o volume do som do handle se houver motor de áudio e o handle não for negativo. |
| `void serviciosFijarPosicionSonido(int handle,float x,float y,float z)` | Move o som espacial do handle para a posição (x, y, z) se houver motor de áudio e o handle não for negativo. |
| `void serviciosFijarAtenuacionSonido(int handle,float distMin,float rolloff,float distMax)` | Altera a distância mínima, o fator de queda e a distância máxima de atenuação do som do handle se houver motor de áudio e o handle não for negativo. |
| `void serviciosCerrarJuego()` | Marca de forma atômica a solicitação de fechamento do jogo, que o loop principal consulta com `cierreJuegoSolicitado`. |
| `int serviciosVentanaAncho()` | Retorna a largura da janela, ou a largura armazenada em memória quando não há janela (por padrão 1280). |
| `int serviciosVentanaAlto()` | Retorna a altura da janela, ou a altura armazenada em memória quando não há janela (por padrão 720). |
| `bool serviciosVentanaFijarResolucion(int ancho,int alto)` | Altera a resolução da janela (ou o valor em memória se não houver janela) e marca a janela como modificada no Play. Retorna `false` se o tamanho for menor que 320x240 ou se a janela rejeitar a alteração. |
| `bool serviciosVentanaPantallaCompleta()` | Retorna se a janela se encontra em tela cheia, ou o valor em memória se não houver janela. |
| `bool serviciosVentanaFijarPantallaCompleta(bool activo)` | Ativa ou desativa a tela cheia (ou o valor em memória se não houver janela) e marca a janela como modificada no Play. Retorna o resultado da janela, ou `true` se não houver janela. |
| `bool serviciosVentanaVsync()` | Retorna se a sincronização vertical estiver ativa, ou o valor em memória se não houver janela. |
| `bool serviciosVentanaFijarVsync(bool activo)` | Ativa ou desativa a sincronização vertical (ou o valor em memória se não houver janela) e marca a janela como modificada no Play. Retorna o resultado da janela, ou `true` se não houver janela. |
| `void serviciosFijarEscalaTiempo(float escala)` | Define a escala de tempo global por meio de `fijarEscalaTiempoMotor`, que a limita entre 0 e 10. |
| `float serviciosEscalaTiempo()` | Retorna a escala de tempo global atual. |
| `float serviciosDeltaTimeSinEscala()` | Retorna a duração do último frame em segundos sem escala de tempo, lida de forma atômica. |
| `int serviciosCantidadObjetosPorEtiqueta(const char * etiqueta)` | Retorna a quantidade de objetos com essa tag não marcados para destruição. |
| `int serviciosCantidadObjetosPorNombre(const char * nombre)` | Retorna a quantidade de objetos com esse nome não marcados para destruição. |
| `bool serviciosInterfazNativaEstablecerAlfaGrupo(void * interfaz,const char * idWidget,float alfa)` | Define, limitada entre 0 e 1, a transparência de grupo do elemento indicado ou, se o id estiver vazio ou coincidir com o nome do Canvas, do próprio Canvas, adicionando um `GrupoUI` se ele não tiver. Retorna `false` se o valor não for finito ou se o destino não existir. |
| `float serviciosInterfazNativaAlfaGrupo(const void * interfaz,const char * idWidget)` | Retorna a transparência de grupo do elemento indicado (ou do Canvas se o id estiver vazio), limitada entre 0 e 1, ou 1 se não existir ou não tiver `GrupoUI`. |
| `float serviciosInterfazNativaValor(const void * interfaz,const char * idWidget)` | Retorna o valor do controle indicado: o valor do controle deslizante, 1 ou 0 para uma caixa de seleção marcada ou não, ou o índice selecionado de um menu suspenso; 0 se não existir ou não for um controle. |
| `bool serviciosInterfazNativaFijarValor(void * interfaz,const char * idWidget,float valor)` | Define o valor do controle indicado: em um controle deslizante limitado ao seu intervalo, em uma caixa de seleção marcada se for 0,5 ou mais, e em um menu suspenso como índice arredondado e limitado. Retorna `false` se o valor não for finito ou se o elemento não for um controle. |
| `bool serviciosInterfazNativaMarcado(const void * interfaz,const char * idWidget)` | Retorna se a `CasillaUI` do elemento indicado estiver marcada; `false` se não existir. |
| `bool serviciosInterfazNativaFijarMarcado(void * interfaz,const char * idWidget,bool marcado)` | Marca ou desmarca a `CasillaUI` do elemento indicado. Retorna `false` se não existir. |
| `int serviciosInterfazNativaIndiceSeleccionado(const void * interfaz,const char * idWidget)` | Retorna o índice selecionado do `DesplegableUI` do elemento indicado, ou -1 se não existir. |
| `bool serviciosInterfazNativaFijarIndiceSeleccionado(void * interfaz,const char * idWidget,int indice)` | Define o índice selecionado do `DesplegableUI`, limitado ao intervalo de opções. Retorna `false` se o elemento não tiver menu suspenso. |
| `bool serviciosInterfazNativaFijarOpciones(void * interfaz,const char * idWidget,const char * opcionesSaltoLinea)` | Substitui as opções do `DesplegableUI` pelas linhas não vazias do texto (separadas por quebras de linha, removendo `\r` finais) e volta a limitar o índice selecionado. Retorna `false` se não houver menu suspenso ou se o texto for nulo. |
| `bool serviciosInterfazNativaValorCambio(const void * interfaz,const char * idWidget)` | Retorna se o valor do controle indicado do Canvas mudou no frame atual; `false` se não houver Canvas ou se o id for nulo. |
| `void serviciosPantallaCargaFijarActiva(bool activa)` | Habilita ou desabilita a tela de carregamento no estado compartilhado. |
| `void serviciosPantallaCargaFijarImagen(const char * rutaImagen)` | Armazena no estado da tela de carregamento o caminho absoluto da imagem, truncado em 511 caracteres; um caminho nulo ou vazio a remove. |
| `void serviciosPantallaCargaFijarTexto(const char * texto)` | Armazena o texto da tela de carregamento, truncado em 255 caracteres; um ponteiro nulo deixa o texto vazio. |
| `void serviciosPantallaCargaFijarColorFondo(float r,float g,float b,float a)` | Define a cor de fundo RGBA da tela de carregamento com cada canal limitado entre 0 e 1; ignora a chamada se algum valor não for finito. |
| `bool serviciosPantallaCargaVisible()` | Retorna se a tela de carregamento é exibida no momento. |
| `bool serviciosReproducirMusica(const char * ruta,float volumen,float fundido)` | Reproduz a faixa de música do caminho (relativo à raiz de assets ou absoluto) com o volume e o fade de entrada indicados. Retorna `false` se não houver motor de áudio, se o caminho for nulo ou se não foi possível reproduzir. |
| `bool serviciosReproducirMusicaBucle(const char * ruta,float volumen,float fundido,bool bucle)` | Reproduz a faixa de música indicada com volume, fade e loop opcional. Retorna `false` se não houver motor de áudio, se o caminho for nulo ou se não foi possível reproduzir. |
| `const char * serviciosMusicaActual()` | Retorna o caminho da faixa de música atual copiado em um buffer local à thread, ou uma string vazia se não houver motor de áudio ou se nenhuma música estiver tocando. |
| `bool serviciosMusicaSonando()` | Retorna `true` se houver música tocando; `false` se não houver motor de áudio. |
| `bool serviciosFijarEfectoPantalla(const char * nombre,float intensidad,float segundos)` | Ativa, aplica fade ou desliga em `EfectosPantalla::global()` o efeito definido pelo fragment `nombre`, resolvido em relação à raiz de assets, levando-o à intensidade indicada em `segundos`. Retorna `false` se o nome for nulo ou não for um arquivo de fragment válido. |
| `float serviciosEfectoPantalla(const char * nombre)` | Retorna a intensidade atual do efeito de tela indicado, ou 0 se o nome for nulo ou se o efeito estiver desligado. |
| `bool serviciosFijarParametroEfectoPantalla(const char * nombre,int indice,float valor)` | Define um dos quatro parâmetros (índice 0 a 3, componentes de `uParametros` no shader) do efeito de tela indicado. Retorna `false` se o nome for nulo ou se o render rejeitar a alteração. |
| `void serviciosQuitarEfectosPantalla()` | Desliga todos os efeitos de tela de `EfectosPantalla::global()`. |
| `void serviciosDetenerMusica(float fundido)` | Interrompe a música com o fade de saída indicado se houver motor de áudio. |
| `void serviciosVolumenMusica(float volumen)` | Define o volume do bus de música (0 a 1) se houver motor de áudio. |
| `void * serviciosObjetoPorNombre(const char * nombre)` | Percorre em pré-ordem a lista de objetos do registro de cena e retorna o primeiro com esse nome que não esteja marcado para destruição, ou `nullptr` se não houver cena, se o nome for nulo ou se não existir. |
| `void * serviciosObjetoActivoPorNombre(const char * nombre)` | Retorna o primeiro objeto, em pré-ordem, com esse nome que esteja ativo na hierarquia e não marcado para destruição, ou `nullptr` se não existir. |
| `void * serviciosObjetoPorId(int id)` | Retorna o primeiro objeto da visão linear da cena com esse id que não esteja marcado para destruição, ou `nullptr` se não existir ou se não houver cena. Com `SceneRegistry::indicePorIdCoincideConVista()` resolve com `getObjectByID`, excluindo a raiz e os objetos marcados; caso contrário, percorre a visão linear. |
| `void * serviciosObjetoPorEtiqueta(const char * etiqueta)` | Retorna o primeiro objeto com essa tag segundo o índice de tags do registro, omitindo os marcados para destruição, ou `nullptr` se não houver nenhum. |
| `bool serviciosTeclaSostiene(const char * tecla)` | Retorna se a tecla (nome GLFW) permanece pressionada; `false` se não houver entrada injetada. |
| `bool serviciosTeclaPresionada(const char * tecla)` | Retorna se a tecla foi pressionada no frame atual; `false` se não houver entrada injetada. |
| `bool serviciosTeclaSoltada(const char * tecla)` | Retorna se a tecla foi solta no frame atual; `false` se não houver entrada injetada. |
| `float serviciosDeltaMouseX()` | Retorna o deslocamento horizontal acumulado do mouse em pixels durante o frame, ou 0 sem entrada injetada. |
| `float serviciosDeltaMouseY()` | Retorna o deslocamento vertical acumulado do mouse em pixels durante o frame, ou 0 sem entrada injetada. |
| `void serviciosFijarGravedadGlobal(float x,float y,float z)` | Define a gravidade do mundo físico e a armazena também nas propriedades da cena aberta, se existirem. |
| `float serviciosGravedadGlobalEje(int eje)` | Retorna a componente da gravidade do mundo físico no eixo indicado (0 X, 2 Z, qualquer outro Y); sem motor de física, retorna (0, -1, 0). |
| `void * serviciosCrearObjeto(const char * nombre,void * padre)` | Cria um `GameObject` vazio, com o nome solicitado convertido em único se não for nulo nem vazio, e o enfileira para inseri-lo ao final do frame sob `padre` (ou a raiz se for nulo ou não pertencer à cena). Retorna o ponteiro imediatamente, ou `nullptr` se não houver editor ou cena. |
| `bool serviciosDestruirObjeto(void * objeto)` | Marca o objeto para destruí-lo ao final do frame, sem duplicar marcas. Retorna `false` se não houver editor ou cena ou se o objeto não pertencer à cena. |
| `void * serviciosClonarObjeto(const void * original,void * padre)` | Faz uma cópia profunda do objeto, com seus componentes e sua subárvore, com nomes únicos, e a enfileira para inseri-la ao final do frame sob `padre`. Retorna a raiz da cópia, ou `nullptr` se o original não pertencer à cena, for a raiz da cena ou se a cópia falhar. |
| `bool serviciosAgregarColliderEsfera(void * objeto,float radio)` | Enfileira um `EsfereCollider` com o raio dado para adicioná-lo ao final do frame. Retorna `false` se o raio não for finito e positivo, se o objeto não pertencer à cena, se não tiver `Transform` ou se já tiver (ou tiver enfileirado) um collider. |
| `bool serviciosAgregarColliderCubo(void * objeto,float radio)` | Enfileira um `CubeCollider` uniforme com o tamanho dado para adicioná-lo ao final do frame. Retorna `false` se o tamanho não for finito e positivo, se o objeto não pertencer à cena, se não tiver `Transform` ou se já tiver um collider. |
| `bool serviciosAgregarColliderCaja(void * objeto,float hx,float hy,float hz)` | Enfileira um `CubeCollider` com semieixos (hx, hy, hz) para adicioná-lo ao final do frame. Retorna `false` se algum semieixo não for finito e positivo, se o objeto não pertencer à cena, se não tiver `Transform` ou se já tiver um collider. |
| `bool serviciosAgregarRigidBody(void * objeto,float masa)` | Enfileira um `RigidBody` sobre o collider existente do objeto com a massa dada (os negativos são levados a 0, corpo estático). Retorna `false` se a massa não for finita, se o objeto não pertencer à cena, se não tiver collider ou se já tiver um corpo. |
| `void * serviciosObjetoDeCollider(const void * collider)` | Retorna o `GameObject` dono do collider apontado, ou `nullptr` se for nulo. |
| `bool serviciosRaycast(float ox,float oy,float oz,float dx,float dy,float dz,float alcance,float * distancia,float * px,float * py,float * pz,float * nx,float * ny,float * nz,void ** collider)` | Lança um raio no motor de física a partir da origem na direção dada até `alcance`, armazena o resultado como último impacto e, se acertar, escreve distância, ponto, normal e collider nos ponteiros não nulos. Retorna `true` se houve impacto. |
| `bool serviciosRaycastCapas(float ox,float oy,float oz,float dx,float dy,float dz,float alcance,unsigned int mascaraCapas,float * distancia,float * px,float * py,float * pz,float * nx,float * ny,float * nz,void ** collider)` | Igual a `serviciosRaycast`, mas o raio só atinge corpos das camadas incluídas em `mascaraCapas`. Retorna `true` se houve impacto. |
| `bool serviciosRaycastIgnorando(float ox,float oy,float oz,float dx,float dy,float dz,float alcance,unsigned int mascaraCapas,const void * ignorarObjeto,float * distancia,float * px,float * py,float * pz,float * nx,float * ny,float * nz,void ** collider)` | Lança um raio filtrado por camadas que ignora os impactos sobre `ignorarObjeto`, armazena o resultado como último impacto e escreve seus dados nos ponteiros não nulos. Retorna `true` se houve impacto. |
| `bool serviciosNavHornear(float minX,float minZ,float maxX,float maxZ,float tamCelda)` | Gera a grade de navegação 2.5D sobre o retângulo XZ dado com o tamanho de célula indicado, consultando o motor de física. Retorna `false` se não houver física ou se o pré-cálculo falhar. |
| `int serviciosNavBuscarCamino(float ax,float ay,float az,float bx,float by,float bz,float * outPuntosXYZ,int maxPuntos)` | Busca com A* sobre a grade de navegação um caminho do ponto A ao B e escreve até `maxPuntos` pontos XYZ consecutivos em `outPuntosXYZ`. Retorna a quantidade de pontos, ou 0 se não houver grade válida, se o buffer for nulo ou se não houver caminho. |
| `void limpiarNavGridServicios()` | Esvazia a grade de navegação 2.5D usada pelos serviços de scripts. |
| `unsigned int serviciosMascaraDeCapa(const char * nombre)` | Busca o nome entre as camadas de física configuradas em `ConfigRendimiento` e retorna seu bit (`1 << índice`), ou 0 se o nome for nulo ou não existir. |
| `bool serviciosCuerpoDormido(const void * objeto)` | Retorna `true` se o corpo do Bullet do `RigidBody` do objeto se encontrar no estado `ISLAND_SLEEPING`; `false` se não tiver corpo. |
| `bool serviciosDespertarCuerpo(void * objeto)` | Força a ativação do corpo do Bullet do `RigidBody` do objeto. Retorna `false` se não tiver corpo. |
| `const char * serviciosCalidadPerfil()` | Retorna o nome do perfil de qualidade vigente em `ConfigRendimiento` (`bajo`, `medio`, `alto` ou `personalizado`). |
| `bool serviciosCalidadFijarPerfil(const char * perfil)` | Aplica à configuração de desempenho atual o perfil de qualidade com esse nome, sem salvá-lo no projeto. Retorna `false` se o nome for nulo ou não corresponder a um perfil. |
| `float serviciosPuntoImpactoX()` | Retorna a coordenada X do ponto do último raycast. |
| `float serviciosPuntoImpactoY()` | Retorna a coordenada Y do ponto do último raycast. |
| `float serviciosPuntoImpactoZ()` | Retorna a coordenada Z do ponto do último raycast. |
| `float serviciosNormalImpactoX()` | Retorna a componente X da normal do último raycast. |
| `float serviciosNormalImpactoY()` | Retorna a componente Y da normal do último raycast. |
| `float serviciosNormalImpactoZ()` | Retorna a componente Z da normal do último raycast. |
| `float serviciosDistanciaImpacto()` | Retorna a distância do último raycast. |
| `void * serviciosInstanciarPrefab(const char * nombre,void * padre)` | Desserializa em memória o prefab com esse nome da biblioteca do editor e enfileira seus nós para inseri-los ao final do frame sob `padre`. Retorna a raiz da instância, ou `nullptr` se faltar editor, cena, biblioteca ou prefab, ou se o nome estiver vazio. |
| `const char ** serviciosListarPrefabs()` | Retorna uma lista de ponteiros terminada em `nullptr` com os nomes dos prefabs da biblioteca, armazenados em armazenamento estático válido até a próxima chamada; `nullptr` se não houver editor ou biblioteca. |
| `void * serviciosInterfazDeObjeto(const char * nombreObjeto)` | Retorna o `InterfaceComponent` (interface web) do objeto com esse nome, priorizando objetos ativos, ou `nullptr` se não existir. |
| `bool serviciosInterfazActiva(const void * interfaz)` | Retorna se a interface web do handle estiver ativa; `false` com um handle nulo. |
| `void serviciosInterfazEstablecerActiva(void * interfaz,bool activa)` | Ativa ou desativa a interface web do handle; não faz nada com um handle nulo. |
| `bool serviciosInterfazEstablecerEstado(void * interfaz,const char * jsonEstado)` | Substitui a árvore de estado JSON que o motor entrega à interface web. Retorna `false` se não houver estado de interfaces injetado, se o texto for nulo ou não for um objeto JSON válido. |
| `bool serviciosInterfazEstablecerValor(void * interfaz,const char * clave,const char * valorJson)` | Define no caminho (JSON Pointer) do estado da interface web o literal JSON dado, criando os objetos intermediários. Retorna `false` se faltar o estado de interfaces, a chave ou o valor, ou se o valor não for válido. |
| `const char * serviciosInterfazValor(void * interfaz,const char * rutaJson)` | Retorna como texto JSON o valor que a interface web devolveu ao motor no caminho dado, válido até a próxima leitura dessa interface, ou `nullptr` se não existir. |
| `void * serviciosInterfazNativaDeObjeto(const char * nombreObjeto)` | Retorna o objeto com `Canvas` que contém o objeto com esse nome (ou o próprio), priorizando objetos ativos, ou `nullptr` se não existir ou não pertencer a um Canvas. |
| `bool serviciosInterfazNativaVisible(const void * interfaz)` | Retorna se o objeto do Canvas estiver ativo na hierarquia; `false` com um handle nulo. |
| `void serviciosInterfazNativaEstablecerVisible(void * interfaz,bool visible)` | Ativa ou desativa o objeto do handle e propaga o estado aos `RigidBody` de sua subárvore; se o objeto não tiver `Canvas`, emite um único aviso em `std::cerr`. |
| `bool serviciosInterfazNativaEstablecerTexto(void * interfaz,const char * idWidget,const char * texto)` | Altera o texto do elemento indicado (o seu ou o de um descendente com texto, como em um botão). Retorna `false` se o elemento não existir, se não tiver texto ou se o texto for nulo. |
| `bool serviciosInterfazNativaEstablecerVisibleWidget(void * interfaz,const char * idWidget,bool visible)` | Ativa ou desativa o objeto do elemento indicado do Canvas. Retorna `false` se não existir. |
| `bool serviciosInterfazNativaBotonPulsado(void * interfaz,const char * idWidget)` | Retorna se o botão indicado do Canvas foi pressionado no frame atual; `false` se não houver Canvas ou se o id for nulo. |
| `bool serviciosBotonMouseSostiene(int boton)` | Retorna se o botão do mouse (código GLFW: 0 esquerdo, 1 direito, 2 central) permanece pressionado; `false` sem entrada injetada. |
| `bool serviciosBotonMousePresionado(int boton)` | Retorna se o botão do mouse foi pressionado no frame atual; `false` sem entrada injetada. |
| `bool serviciosBotonMouseSoltado(int boton)` | Retorna se o botão do mouse foi solto no frame atual; `false` sem entrada injetada. |
| `void serviciosFijarCursorBloqueado(bool bloqueado)` | Captura ou libera o cursor do mouse no modo de jogo se houver entrada injetada. |
| `bool serviciosCursorBloqueado()` | Retorna se o cursor se encontra capturado; `false` sem entrada injetada. |
| `bool serviciosInterfazNativaEstablecerTamanoWidget(void * interfaz,const char * idWidget,float w,float h)` | Define o tamanho do `RectTransformUI` do elemento indicado. Retorna `false` se não existir, se não tiver `RectTransformUI` ou se algum valor não for finito. |
| `bool serviciosInterfazNativaEstablecerColorWidget(void * interfaz,const char * idWidget,float r,float g,float b,float a)` | Define a cor RGBA visível do elemento: a do painel, a da imagem, a cor normal do botão ou a do texto, nessa ordem de prioridade. Retorna `false` se não existir, se não tiver nenhum desses componentes ou se algum valor não for finito. |
| `bool serviciosInterfazNativaEstablecerPosicionWidget(void * interfaz,const char * idWidget,float x,float y)` | Define a posição do `RectTransformUI` do elemento indicado. Retorna `false` se não existir, se não tiver `RectTransformUI` ou se algum valor não for finito. |
| `bool serviciosInterfazNativaBotonSobre(const void * interfaz,const char * idWidget)` | Retorna se o ponteiro se encontra sobre o botão indicado do Canvas; `false` se não houver Canvas ou se o id for nulo. |
| `bool serviciosInterfazNativaEstablecerTexturaWidget(void * interfaz,const char * idWidget,const char * ruta)` | Atribui à `ImagenUI` do elemento a textura do caminho convertido em absoluto, ou a remove se o caminho estiver vazio. Retorna `false` se o elemento não tiver imagem ou se o caminho for nulo. |
| `bool serviciosFijarCamaraActiva(void * objetoCamara)` | Solicita à cena, por meio do callback injetado, que o objeto com `CameraComponent` indicado passe a ser a câmera ativa. Retorna `false` se não houver callback, se o objeto for nulo ou se a cena o rejeitar. |
| `template<typename R> inline R valorNeutroScript()` | Retorna o valor neutro do tipo `R` (seu valor construído por padrão); as especializações retornam uma string vazia para `const char*` e nada para `void`. É usado por `GuardiaHiloScript` fora da thread principal. |
| `int serviciosObjetosPorEtiqueta(const char * etiqueta,void ** salida,int maxCantidad)` | Escreve em `salida`, até `maxCantidad`, os objetos com essa tag não marcados para destruição e retorna o total encontrado mesmo que ultrapasse o máximo; 0 se não houver cena ou se a tag for nula. |
| `int serviciosObjetosPorNombre(const char * nombre,void ** salida,int maxCantidad)` | Escreve em `salida`, até `maxCantidad`, os objetos com esse nome não marcados para destruição, percorrendo a cena em pré-ordem, e retorna o total encontrado mesmo que ultrapasse o máximo. |
| `float serviciosDistanciaEntreObjetos(const void * a,const void * b)` | Retorna a distância euclidiana 3D entre as posições globais de dois objetos, ou 0 se algum for nulo ou não tiver transformação global. |
| `const char * serviciosInterfazNativaListarWidgets(const void * interfaz)` | Retorna os nomes dos elementos do Canvas separados por quebras de linha, em um buffer local à thread válido até a próxima chamada; string vazia com um handle nulo. |
| `bool serviciosAccionActiva(const char * nombre)` | Retorna se a ação de entrada indicada estiver ativa; `false` sem entrada injetada ou com nome nulo. |
| `bool serviciosAccionPresionada(const char * nombre)` | Retorna se a ação de entrada foi ativada no frame atual. |
| `bool serviciosAccionSoltada(const char * nombre)` | Retorna se a ação de entrada foi desativada no frame atual. |
| `float serviciosAccionValor(const char * nombre)` | Retorna o valor analógico da ação de entrada, ou 0 sem entrada injetada ou com nome nulo. |
| `void serviciosAccionEje2D(const char * nombre,float * outX,float * outY)` | Escreve nos ponteiros de saída os valores X e Y da ação de eixo 2D indicada, ou 0 se não houver entrada injetada. |
| `bool serviciosAccionDefinir(const char * nombre,int tipo)` | Define no mapa de ações uma ação com o nome e o tipo dados (0 digital, 1 eixo 1D, 2 eixo 2D; outro valor é tratado como digital). Retorna `false` se não houver entrada, se o nome estiver vazio ou se o mapa a rejeitar. |
| `bool serviciosAccionAgregarBinding(const char * nombre,const char * dispositivo,const char * codigo,float escala,int componente)` | Adiciona à ação um binding com o dispositivo indicado pelo nome (teclado se estiver vazio), o código, a escala e a componente de eixo. Retorna `false` se faltar entrada, nome ou código, se o dispositivo não for reconhecido ou se o mapa o rejeitar. |
| `bool serviciosAccionReemplazarBindings(const char * nombre,const char * dispositivo,const char * codigo)` | Substitui os bindings da ação por um único com o dispositivo (teclado se estiver vazio) e o código dados. Retorna `false` se faltar entrada, nome ou código, se o dispositivo não for reconhecido ou se o mapa o rejeitar. |
| `const char * serviciosAccionUltimaTeclaPresionada()` | Retorna o nome da última tecla ou botão pressionado no frame, copiado em um buffer estático válido até a próxima chamada; string vazia se não houve nenhum ou se não houver entrada. |
| `const char * serviciosAccionListarJson()` | Retorna o mapa de ações serializado como JSON em um buffer estático válido até a próxima chamada; sem entrada injetada, retorna um mapa vazio. |
| `bool serviciosAccionGuardarPerfil(const char * rutaOpcional)` | Salva em disco os bindings personalizados do jogador no caminho dado ou, se for nulo ou vazio, no caminho de perfil padrão. Retorna `false` se não houver entrada ou se a escrita falhar. |
| `bool serviciosAccionRestablecer()` | Restaura os bindings para os valores padrão do projeto. Retorna `false` se não houver entrada ou se não foi possível. |
| `void * serviciosInterfazGraficaDeObjeto(const char * nombreObjeto)` | Retorna o componente `InterfazGrafica` do objeto com esse nome, priorizando objetos ativos, ou `nullptr` se não existir. |
| `bool serviciosInterfazCapaActiva(const void * interfazGrafica,const char * idCapa)` | Retorna se a camada com esse id da `InterfazGrafica` estiver ativa; `false` se o handle ou o id forem nulos ou se a camada não existir. |
| `bool serviciosInterfazCapaEstablecerActiva(void * interfazGrafica,const char * idCapa,bool activa)` | Ativa ou desativa a camada com esse id da `InterfazGrafica`. Retorna `false` se o handle ou o id forem nulos ou se a camada não existir. |
| `bool serviciosInterfazEstadoFijar(void * interfazGrafica,const char * clave,const char * valorJson)` | Define no estado compartilhado da `InterfazGrafica` a chave dada com o literal JSON indicado. Retorna `false` se algum parâmetro for nulo ou se o estado rejeitar o valor. |
| `const char * serviciosInterfazEstadoLeer(const void * interfazGrafica,const char * clave)` | Retorna o valor da chave no estado da `InterfazGrafica`, copiado em um buffer local à thread válido até a próxima chamada; string vazia se o handle ou a chave forem nulos. |
| `bool serviciosInterfazCapaBotonPulsado(const void * interfazGrafica,const char * idCapa,const char * idWidget)` | Retorna se o botão indicado da camada nativa da `InterfazGrafica` foi pressionado no frame atual; `false` se faltar algum parâmetro ou se a camada não existir. |
| `bool serviciosInterfazNativaBotonSostiene(const void * interfaz,const char * idWidget)` | Retorna se algum ponteiro (mouse ou toque) mantém pressionado o botão indicado do Canvas; `false` se não houver Canvas ou se o id for nulo. |
| `bool serviciosInterfazCapaBotonSostiene(const void * interfazGrafica,const char * idCapa,const char * idWidget)` | Retorna se o botão indicado da camada nativa da `InterfazGrafica` permanece pressionado; `false` se faltar algum parâmetro ou se a camada não existir. |
| `bool serviciosInterfazCapaBotonSobre(const void * interfazGrafica,const char * idCapa,const char * idWidget)` | Retorna se o ponteiro se encontra sobre o botão indicado da camada nativa da `InterfazGrafica`; `false` se faltar algum parâmetro ou se a camada não existir. |
| `bool serviciosInterfazNativaAlgunBotonSostenido(const void * interfaz)` | Retorna se algum botão do Canvas permanece pressionado; `false` se não houver Canvas. |
| `bool serviciosInterfazCapaAlgunBotonSostenido(const void * interfazGrafica,const char * idCapa)` | Retorna se algum botão da camada nativa indicada da `InterfazGrafica` permanece pressionado; `false` se faltar o handle ou a camada. |

### [`Behaviour/ScriptGameObjectServicios.cpp`](../../FunshiEngineGL/src/Behaviour/ScriptGameObjectServicios.cpp)

#### `struct MotorScript::procesarPeticionesObjetos::LoteAltas`

Guarda local de `MotorScript::procesarPeticionesObjetos` que mantém o registro da cena em carga por lotes enquanto as inclusões de objetos são aplicadas, de modo que a visão plana é reconstruída uma única vez ao fechar o lote.

| Função | Descrição |
|---|---|
| `explicit LoteAltas(SceneRegistry * e)` | Guarda o registro e inicia nele a carga por lotes (`iniciarCargaLote`). |
| `~LoteAltas()` | Fecha a carga por lotes do registro (`finalizarCargaLote`). |
| `LoteAltas(const LoteAltas &) = delete` | Construtor de cópia excluído: `LoteAltas` não pode ser copiado. |
| `LoteAltas & operator =(const LoteAltas &) = delete` | Operador de atribuição por cópia excluído: `LoteAltas` não pode ser copiado. |

#### Funções livres e internas

| Função | Descrição |
|---|---|
| `void detenerSonidosScript()` | Para no motor de áudio todos os sons iniciados por scripts e esvazia sua lista de handles. |
| `PropiedadesEscena * propiedadesAbiertas()` | Retorna o componente `PropiedadesEscena` da cena aberta, ou `nullptr` se não houver registro de cena. |
| `float canal(const float * color,int indice)` | Retorna o canal `indice` (0 vermelho, 1 verde, 2 azul) da cor RGB dada, ou 0 se o ponteiro for nulo ou se o índice ficar fora de 0 a 2. |
| `float serviciosLuzAmbiente(int indice)` | Retorna o canal indicado da luz ambiente da cena aberta, ou 0 se não houver cena. |
| `void serviciosFijarLuzAmbiente(float r,float g,float b)` | Define a cor da luz ambiente da cena aberta; não faz nada sem cena. |
| `bool serviciosNieblaActiva()` | Retorna se a névoa da cena aberta estiver ativa; `false` sem cena. |
| `void serviciosFijarNieblaActiva(bool activa)` | Ativa ou desativa a névoa da cena aberta; não faz nada sem cena. |
| `float serviciosColorNiebla(int indice)` | Retorna o canal indicado da cor da névoa da cena aberta, ou 0 sem cena. |
| `void serviciosFijarColorNiebla(float r,float g,float b)` | Define a cor da névoa da cena aberta; não faz nada sem cena. |
| `float serviciosNieblaInicio()` | Retorna a distância até a câmera onde a névoa começa, ou 0 sem cena. |
| `float serviciosNieblaFin()` | Retorna a distância até a câmera onde a névoa cobre completamente, ou 0 sem cena. |
| `void serviciosFijarDistanciaNiebla(float inicio,float fin)` | Define as distâncias de início e fim da névoa da cena aberta; não faz nada sem cena. |
| `bool serviciosCargarEscena(const char * nombre)` | Solicita aos serviços de cenas injetados a troca para a cena com esse nome ou id. Retorna `false` se o nome for nulo, se não houver serviço ou se a solicitação for rejeitada. |
| `const char * serviciosEscenaActual()` | Retorna o nome da cena aberta segundo os serviços de cenas, ou uma string vazia se não houver. |
| `int serviciosCantidadEscenas()` | Retorna a quantidade de cenas do projeto, ou 0 se não houver serviços de cenas. |
| `const char * serviciosNombreEscena(int indice)` | Retorna o nome da cena nessa posição, ou uma string vazia se estiver fora do intervalo ou se não houver serviços. |
| `bool serviciosCargarEscenaIndice(int indice)` | Solicita a troca para a cena com esse índice. Retorna `false` se não houver serviço ou se a solicitação for rejeitada. |
| `bool serviciosRecargarEscena()` | Solicita recarregar a cena aberta desde o início. Retorna `false` se não houver serviço ou se for rejeitado. |
| `const char * serviciosEscenaActualId()` | Retorna o id da cena aberta, ou uma string vazia se não houver. |
| `int serviciosEscenaActualIndice()` | Retorna a posição da cena aberta na lista do projeto, ou -1 se não houver serviços. |
| `bool serviciosExisteEscena(const char * nombre)` | Retorna `true` se existir uma cena com esse nome ou id segundo os serviços de cenas. |
| `bool serviciosLlevarObjetoAEscena(void * objeto)` | Marca o objeto e seus filhos para transferi-los na próxima troca de cena. Retorna `false` se o objeto for nulo, se não houver serviço ou se for rejeitado. |
| `bool serviciosMantenerObjetoEntreEscenas(void * objeto,bool mantener)` | Marca ou desmarca o objeto como persistente entre cenas. Retorna `false` se o objeto for nulo, se não houver serviço ou se for rejeitado. |
| `bool serviciosEsObjetoPersistente(const void * objeto)` | Retorna `true` se o objeto estiver marcado como persistente entre cenas. |
| `bool serviciosMantenerObjetoUnicoEntreEscenas(void * objeto,const char * clave)` | Marca o objeto como persistente com uma chave única, usando a variante com opções se disponível (sem substituição por nome). Retorna `false` se o objeto ou a chave forem nulos ou vazios, se não houver serviço, ou se já existia outra instância com essa chave. |
| `bool serviciosMantenerObjetoUnicoEntreEscenasOpciones(void * objeto,const char * clave,bool reemplazarCopiasPorNombre)` | Marca o objeto como persistente com chave única e, com `reemplazarCopiasPorNombre`, descarta cópias com o mesmo nome na cena de destino. Se só existir a variante simples, usa-a quando não é solicitada substituição; retorna `false` nos demais casos sem suporte. |
| `bool serviciosObjetoValido(const void * objeto)` | Retorna `true` se o ponteiro corresponder a um `GameObject` presente no registro da cena atual. |
| `void descartarPeticionesObjetos()` | Descarta sem aplicá-las todas as criações de objetos, componentes adicionados e remoções pendentes dos scripts. |
| `auto tablaServ_GravedadGlobalX()` | Entrada da tabela de serviços que retorna a componente X da gravidade do mundo. |
| `auto tablaServ_GravedadGlobalY()` | Entrada da tabela de serviços que retorna a componente Y da gravidade do mundo. |
| `auto tablaServ_GravedadGlobalZ()` | Entrada da tabela de serviços que retorna a componente Z da gravidade do mundo. |

### [`Behaviour/ScriptGameObjectServiciosEntorno.cpp`](../../FunshiEngineGL/src/Behaviour/ScriptGameObjectServiciosEntorno.cpp)

#### Funções livres e internas

| Função | Descrição |
|---|---|
| `bool estaEnBajasPendientes(const GameObject * objeto)` | Retorna `true` se o objeto estiver na lista de objetos marcados para destruir ao final do frame. Compara endereço e handle. |

### [`Behaviour/ScriptGameObjectServiciosEscenas.cpp`](../../FunshiEngineGL/src/Behaviour/ScriptGameObjectServiciosEscenas.cpp)

#### `struct MotorScript::(anônimo)::EstadoGuardadoUsuario`

Estado compartilhado de um salvamento assíncrono na pasta do usuário: script dono, callback de término, função de liberação e seus dados, resultado, e os indicadores atômicos de callback cancelado e dados liberados.

| Função | Descrição |
|---|---|
| `void liberarDatosSeguro()` | Invoca uma única vez, protegida por um indicador atômico, a função de liberação com seus dados e apaga ambos. |
| `~EstadoGuardadoUsuario()` | Libera os dados do callback se ainda não foram liberados. |

#### Funções livres e internas

| Função | Descrição |
|---|---|
| `AvisosEscenaScript & avisos()` | Retorna o registro global de avisos de cena e, na primeira chamada, registra em `ScriptRuntime::alSoltarScript` um hook que remove os ouvintes de cada instância de script que é solta. |
| `std::string texto(const char * s)` | Converte uma string C em `std::string`, retornando uma string vazia se for nula. |
| `const char * devolver(std::string valor)` | Salva o texto em um buffer estático compartilhado e retorna seu ponteiro, válido até a próxima chamada que retorne texto. |
| `std::mutex & mutexGuardadoUsuario()` | Retorna o mutex estático que serializa as leituras e escritas de arquivos na pasta de salvamento do usuário. |
| `bool resolverRutaGuardadoUsuario(const char * nombreArchivoRelativo,std::string & rutaOut)` | Valida um nome de arquivo relativo (não vazio, sem `:`, sem raiz, sem segmentos `..` e com pelo menos um segmento real) e escreve em `rutaOut` seu caminho normalizado dentro do diretório de salvamento do jogo. Retorna `false` se o nome for inválido ou se não houver diretório de salvamento. |
| `std::mutex & mutexGuardadosEnVuelo()` | Retorna o mutex estático que protege o contador de salvamentos em andamento e a lista de callbacks ativos. |
| `std::condition_variable & cvGuardadosEnVuelo()` | Retorna a variável de condição estática notificada quando um salvamento assíncrono termina. |
| `std::size_t & contadorGuardadosEnVuelo()` | Retorna uma referência ao contador estático de salvamentos assíncronos em andamento. |
| `std::vector<std::weak_ptr<EstadoGuardadoUsuario>> & callbacksGuardadoActivos()` | Retorna a lista estática de referências fracas aos estados de salvamento com callback ou liberação pendentes. |
| `std::atomic<int> & proximoIdGuardadoUsuario()` | Retorna o contador atômico estático que atribui ids aos salvamentos assíncronos, começando em 1. |
| `void invalidarCallbacksGuardadoDe(const void * dueno)` | Sob mutex, marca como cancelados e remove da lista os salvamentos do dono indicado (todos se for `nullptr`) e depois libera seus dados sem invocar o callback; também descarta as referências expiradas. |
| `void asegurarHookSoltarGuardado()` | Registra uma única vez em `ScriptRuntime::alSoltarScript` um hook que invalida os callbacks de salvamento de cada script que é solto. |
| `int despacharGuardadoUsuarioAsincrono(const char * nombreArchivoRelativo,std::string json,void (* alTerminar)(void * datos,bool ok),void (* liberar)(void * datos),void * datos)` | Enfileira no pool `MotorHilos::compartido()` a escrita atômica do JSON na pasta do usuário (ou a executa imediatamente se o pool não aceitar trabalho) e, ao terminar, agenda `alTerminar` na thread principal em nome do script, a menos que tenha sido cancelado. Retorna o id do salvamento, ou 0 se o caminho for inválido, após chamar `alTerminar` com `false`. |

### [`Behaviour/ScriptGameObjectServiciosEventos.cpp`](../../FunshiEngineGL/src/Behaviour/ScriptGameObjectServiciosEventos.cpp)

#### Funções livres e internas

| Função | Descrição |
|---|---|
| `EventosScript & busEventos()` | Retorna o bus global `EventosScript` e, na primeira chamada, registra em `ScriptRuntime::alSoltarScript` um hook que remove as inscrições de cada instância de script que é solta. |

### [`Behaviour/ScriptGameObjectServiciosInterfaz.cpp`](../../FunshiEngineGL/src/Behaviour/ScriptGameObjectServiciosInterfaz.cpp)

#### Funções livres e internas

| Função | Descrição |
|---|---|
| `InterfaceComponent * componenteInterfaz(const void * interfaz)` | Reinterpreta o handle opaco de interface web como ponteiro para `InterfaceComponent`. |
| `bool estaEnBajasPendientesInterfaz(const GameObject * objeto)` | Retorna `true` se o objeto estiver marcado para destruir ao final do frame. Compara endereço e handle. |
| `template<typename Extractor> decltype(extraer (* static_cast<GameObject * > (nullptr))) buscarInterfazPriorizandoActivo(const char * nombreObjeto,Extractor && extraer)` | Percorre a cena em pré-ordem buscando objetos com esse nome não marcados para destruição e aplica `extraer` a cada um; retorna o primeiro resultado não nulo de um objeto ativo na hierarquia ou, se não houver, o primeiro de um inativo. Retorna `nullptr` se não houver cena ou correspondências. |
| `void sincronizarRigidBodiesSubarbol(GameObject * nodo)` | Percorre recursivamente o objeto e seus filhos comunicando a cada `RigidBody` se seu dono se encontra ativo na hierarquia. |
| `GameObject * objetoCanvas(const void * interfaz)` | Reinterpreta o handle opaco de interface nativa como o `GameObject` que tem o `Canvas`. |
| `Canvas * canvasDe(const void * interfaz)` | Retorna o componente `Canvas` do objeto do handle, ou `nullptr` se o handle for nulo ou se ele não o tiver. |
| `GameObject * elementoDe(const void * interfaz,const char * idWidget)` | Retorna o elemento do Canvas cujo objeto tem o nome `idWidget`, ou `nullptr` se o handle ou o id forem nulos ou ele não existir. |
| `TextoUI * textoDe(GameObject & elemento,int profundidad=0)` | Retorna o `TextoUI` do elemento ou, se ele não tiver, o do primeiro descendente que o tenha, buscando até 8 níveis de profundidade; `nullptr` se não houver. |
| `bool finitos(std::initializer_list<float> valores)` | Retorna `true` se todos os valores da lista forem finitos. |

### [`Behaviour/ScriptGameObjectServiciosObjetos.cpp`](../../FunshiEngineGL/src/Behaviour/ScriptGameObjectServiciosObjetos.cpp)

#### Funções livres e internas

| Função | Descrição |
|---|---|
| `std::string nombreLibrePara(const std::string & base)` | Devolve `base` se nenhum objeto da cena nem das inserções pendentes dos scripts o usa e, caso contrário, `base N` com o primeiro N ≥ 1 livre (o mesmo resultado de `ClonadorObjetos::nombreLibre`), anotando os sufixos em uso sem copiar os nomes. |
| `std::vector<std::string> nombresTomados()` | Retorna os nomes em uso na cena mais os dos objetos criados por scripts que ainda aguardam entrar na cena. |
| `bool encolarComponente(GameObject * o,std::unique_ptr<Component> componente)` | Enfileira um componente para adicioná-lo ao objeto ao final do frame. Retorna `false` se não houver editor ou cena, o objeto não pertencer à cena ou o componente for nulo. |
| `bool componentePendiente(GameObject * o,bool collider)` | Retorna `true` se já houver enfileirado para o objeto um collider (com `collider` verdadeiro) ou um `RigidBody` (com `collider` falso). |

### [`Behaviour/ScriptGameObjectServiciosRed.cpp`](../../FunshiEngineGL/src/Behaviour/ScriptGameObjectServiciosRed.cpp)

#### Funções livres e internas

| Função | Descrição |
|---|---|
| `RedScripts & red()` | Retorna a instância global `RedScripts` e, na primeira chamada, registra em `ScriptRuntime::alSoltarScript` um hook que remove os ouvintes de rede de cada instância de script que é solta. |
| `bool puertoValido(int puerto)` | Retorna `true` se a porta fica entre 0 e 65535. |

### [`Behaviour/ScriptGameObjectServiciosTareas.cpp`](../../FunshiEngineGL/src/Behaviour/ScriptGameObjectServiciosTareas.cpp)

#### Funções livres e internas

| Função | Descrição |
|---|---|
| `TareasScript::Funcion envolver(FuncionC funcion,void * datos)` | Converte um ponteiro para função C e seu dado em uma `TareasScript::Funcion` que o invoca; retorna uma função vazia se o ponteiro for nulo. |

### [`Behaviour/ScriptRuntime.h`](../../FunshiEngineGL/src/Behaviour/ScriptRuntime.h)

#### `class ScriptRuntime`

Fachada estática do sistema de scripts, independente da linguagem: escolhe o backend conforme a extensão do fonte (`.cpp`, `.rs`, `.java`, `.kt`), compila e carrega comportamentos, despacha seu ciclo de vida e os campos serializados, detecta alterações do fonte para o hot reload e administra as tarefas dos scripts e a liberação do que deixam registrado. É usada por `GameScene`, pelos componentes de script e pela interface do editor.

| Função | Descrição |
|---|---|
| `static const char * lenguajeDeFuente(const std::string & fuente)` | Retorna a linguagem de acordo com a extensão do fonte: `cpp`, `java`, `rust` ou `kotlin`, ou uma string vazia se a extensão não for reconhecida. |
| `static BackendScript * backendPara(const std::string & lenguaje)` | Retorna o backend registrado para a linguagem, ou `nullptr` se não houver nenhum. |
| `static bool compilarYCargar(const std::string & fuente,const std::string & nombreClase,ComportamientoCargado & salida,std::string & error)` | Compila e carrega o código-fonte com opções de compilação padrão. Retorna `false` e preenche `error` se falhar. |
| `static bool compilarYCargar(const std::string & fuente,const std::string & nombreClase,ComportamientoCargado & salida,std::string & error,const OpcionesCompilacionScript & opciones,std::string * warningsOut=nullptr)` | Determina a linguagem do código-fonte e delega ao seu backend a compilação e o carregamento da classe com as opções informadas, retornando os avisos em `warningsOut` se não for nulo. Retorna `false` e preenche `error` se a extensão não for reconhecida, não houver backend para a linguagem ou a compilação falhar. |
| `static bool tieneArtefactoVigente(const std::string & fuente,const std::string & nombreClase)` | Retorna `true` se o backend da linguagem do código-fonte tiver um artefato compilado vigente para essa classe. |
| `static void descargar(ComportamientoCargado & c)` | Solta as tarefas e registros da instância e depois a descarrega com seu backend; se não houver backend, reinicia o comportamento ao seu estado vazio. |
| `static void descargar(ComportamientoCargado & c,GameObject * owner)` | Solta as tarefas e registros da instância e a descarrega com seu backend indicando o `GameObject` dono; se não houver backend, reinicia o comportamento ao seu estado vazio. |
| `static void llamarInicio(ComportamientoCargado & c,GameObject * owner)` | Invoca `onStart` do comportamento por meio de seu backend, com a instância definida como dono corrente das tarefas. |
| `static void llamarActivar(ComportamientoCargado & c,GameObject * owner)` | Invoca `onEnable` do comportamento por meio de seu backend, com a instância definida como dono corrente. |
| `static void llamarDesactivar(ComportamientoCargado & c,GameObject * owner)` | Invoca `onDisable` do comportamento por meio de seu backend, com a instância definida como dono corrente. |
| `static void llamarActualizar(ComportamientoCargado & c,GameObject * owner,float deltaTime)` | Invoca `onUpdate` do comportamento com `deltaTime` por meio de seu backend, com a instância definida como dono corrente. |
| `static void llamarDetener(ComportamientoCargado & c,GameObject * owner)` | Invoca `onStop` do comportamento por meio de seu backend e depois cancela suas tarefas e solta o que deixou registrado (ouvintes, inscrições e salvamentos). |
| `static void llamarContacto(ComportamientoCargado & c,GameObject * owner,Collider * propio,Collider * otro,TipoContacto tipo)` | Invoca o callback de colisão correspondente ao tipo de contato (entrada, permanência ou saída) por meio do backend, com a instância definida como dono corrente. |
| `static void inyectar(ComportamientoCargado & c,const std::vector<ReflejoScripts::ValorCampo> & valores)` | Escreve na instância os valores dos campos serializados por meio do backend da linguagem. |
| `static std::vector<ReflejoScripts::ValorCampo> extraer(ComportamientoCargado & c)` | Lê da instância os valores dos campos serializados por meio do backend; vazio se não houver backend. |
| `static bool cambioElFuente(const ComportamientoCargado & c)` | Retorna `true` se a data de modificação do fonte em disco diferir da registrada ao compilar; sempre `false` no Android, com o hot reload desabilitado, ou para comportamentos não carregados, pré-compilados ou sem fonte. |
| `static void setHotReloadHabilitado(bool habilitado)` | Habilita ou desabilita de forma atômica a detecção de alterações do código-fonte para o hot reload. |
| `static bool hotReloadHabilitado()` | Retorna se o hot reload fica habilitado. |
| `static void apagarScripts()` | Cancela todas as tarefas de scripts, solta todos os registros e, se a JVM tiver sido iniciada, desliga-a; deve ser chamada depois de descarregar todos os comportamentos. |
| `static TareasScript & tareas()` | Retorna a instância única de `TareasScript` que administra as tarefas de todos os scripts. |
| `static void alSoltarScript(std::function<void (const void * instancia)> funcion)` | Registra uma função invocada com a instância de script ao pará-la ou descarregá-la, e com `nullptr` ao desligar o sistema de scripts; ignora funções vazias. |
| `static EstadoHerramientas estadoHerramientas()` | Consulta os backends e retorna um `EstadoHerramientas` com os caminhos e a disponibilidade do compilador C++, Rust e, se o motor tiver suporte à JVM, Java e Kotlin, além da pasta de cache. |

#### `struct ScriptRuntime::ResultadoCarga`

Resultado da compilação de um script para a barra de status do editor: nome, se teve sucesso e mensagem.

#### `struct ScriptRuntime::EstadoHerramientas`

Estado das ferramentas externas de compilação para a barra de status do editor: caminhos do compilador C++, `javac`, `libjvm`, `rustc`, `cargo`, `kotlinc` e da biblioteca padrão do Kotlin, indicadores de suporte e disponibilidade de cada linguagem, se a JVM foi iniciada e a pasta de cache. Um campo vazio indica que não foi detectado.

### [`Behaviour/ScriptRuntime.cpp`](../../FunshiEngineGL/src/Behaviour/ScriptRuntime.cpp)

#### Funções livres e internas

| Função | Descrição |
|---|---|
| `std::map<std::string,std::unique_ptr<BackendScript>> & backendRegistro()` | Retorna o registro estático de backends de scripts indexado por linguagem; na primeira chamada, cria os de `cpp` e `rust` e, se o motor foi compilado com `FUNSHI_JAVA`, também os de `java` e `kotlin`. |
| `std::string mtimeDe(const std::string & ruta)` | Retorna a data da última modificação de `ruta` como texto (contagem do relógio do sistema de arquivos), ou uma string vazia se não for possível lê-la. |
| `std::vector<std::function<void (const void *)>> & funcionesAlSoltar()` | Retorna a lista estática de funções registradas com `alSoltarScript`. |
| `void soltarScript(TareasScript & tareas,const void * instancia)` | Cancela e aguarda as tarefas da instância de script indicada (todas se for `nullptr`) e em seguida invoca cada função registrada com `alSoltarScript` para soltar o que o script deixou registrado. |

### [`Behaviour/ScriptServiciosEscenas.h`](../../FunshiEngineGL/src/Behaviour/ScriptServiciosEscenas.h)

#### Funções livres e internas

| Função | Descrição |
|---|---|
| `int serviciosEscenaSuscribir(int aviso,void (* oyente)(void * datos,const AvisoEscenaScript * aviso),void (* liberar)(void * datos),void * datos)` | Registra, em nome do script em execução, um ouvinte C para o aviso de cena 1 (carregar) ou 2 (descarregar) que recebe um `AvisoEscenaScript` montado com os nomes de cena. Retorna o id, ou 0 se o ouvinte for nulo ou o aviso for inválido, caso em que chama `liberar`. |
| `bool serviciosEscenaDesuscribir(int id)` | Remove o ouvinte de cena com esse id. Retorna `false` se não existia. |
| `bool serviciosRedCambiarEscenaParaTodos(const char * nombre)` | Solicita a `RedScripts` que o servidor troque para a cena indicada junto com todos os jogadores. Retorna `false` se não for servidor, se a cena não existir ou se houver uma troca anterior em andamento. |
| `bool serviciosPartidaFijarNumero(const char * clave,double valor)` | Armazena um número na chave dos dados de partida globais. Retorna `false` se a chave for inválida. |
| `bool serviciosPartidaFijarTexto(const char * clave,const char * valor)` | Armazena um texto na chave dos dados de partida globais (um valor nulo é armazenado como texto vazio). Retorna `false` se for rejeitado. |
| `bool serviciosPartidaFijarLogico(const char * clave,bool valor)` | Armazena um valor lógico na chave dos dados de partida globais. Retorna `false` se for rejeitado. |
| `bool serviciosPartidaFijarJson(const char * clave,const char * valorJson)` | Armazena na chave o valor descrito pelo texto JSON. Retorna `false` se o texto for nulo ou não for JSON válido, ou se a chave for rejeitada. |
| `int serviciosPartidaTipo(const char * clave)` | Retorna o tipo do valor da chave como inteiro: 0 não existe, 1 número, 2 texto, 3 lógico, 4 JSON. |
| `double serviciosPartidaNumero(const char * clave,double porDefecto)` | Retorna o número da chave, ou `porDefecto` se não existir ou for de outro tipo. |
| `const char * serviciosPartidaTexto(const char * clave)` | Retorna o texto da chave em um buffer válido até a próxima chamada que retorne texto, ou `nullptr` se a chave não existir ou não for texto. |
| `bool serviciosPartidaLogico(const char * clave,bool porDefecto)` | Retorna o valor lógico da chave, ou `porDefecto` se não existir ou for de outro tipo. |
| `const char * serviciosPartidaJson(const char * clave)` | Retorna o valor da chave serializado como JSON em um buffer temporário, ou `nullptr` se a chave não existir. |
| `bool serviciosPartidaBorrar(const char * clave)` | Remove a chave dos dados de partida. Retorna `false` se não existia. |
| `void serviciosPartidaLimpiar()` | Remove todos os dados de partida. |
| `int serviciosPartidaCantidad()` | Retorna a quantidade de chaves dos dados de partida. |
| `const char * serviciosPartidaClave(int indice)` | Retorna a chave na posição indicada da ordem alfabética em um buffer temporário, ou `nullptr` se o índice estiver fora do intervalo; cada chamada recalcula a lista de chaves. |
| `bool serviciosPartidaGuardar(const char * ruta)` | Salva todos os dados de partida como JSON no caminho dado de forma atômica. Retorna `false` se falhar. |
| `bool serviciosPartidaCargar(const char * ruta)` | Substitui os dados de partida pelos do arquivo JSON indicado; se falhar, não altera nada e retorna `false`. |
| `const char * serviciosDirectorioGuardado()` | Retorna o diretório de salvamento portátil do jogo em um buffer temporário válido até a próxima chamada que retorne texto. |
| `bool serviciosPartidaGuardarEnUsuario(const char * nombreArchivoRelativo)` | Serializa todos os dados de partida e os escreve de forma atômica no arquivo relativo indicado da pasta de salvamento, sob o mutex de salvamento. Retorna `false` se o caminho for inválido ou se a escrita falhar. |
| `bool serviciosPartidaCargarDeUsuario(const char * nombreArchivoRelativo)` | Substitui os dados de partida pelos do arquivo relativo indicado da pasta de salvamento, sob o mutex de salvamento. Retorna `false` se o caminho for inválido ou se a carga falhar. |
| `int serviciosPartidaGuardarEnUsuarioAsincrono(const char * nombreArchivoRelativo,void (* alTerminar)(void * datos,bool ok),void (* liberar)(void * datos),void * datos)` | Serializa todos os dados de partida na thread chamadora e despacha sua escrita assíncrona na pasta do usuário. Retorna o id do salvamento, ou 0 se o caminho for inválido. |
| `bool serviciosPartidaGuardarEnUsuarioPorPrefijo(const char * nombreArchivoRelativo,const char * prefijo)` | Escreve de forma atômica na pasta do usuário apenas as chaves que começam com `prefijo` (todas se for nulo ou vazio). Retorna `false` se o caminho for inválido ou se a escrita falhar. |
| `int serviciosPartidaGuardarEnUsuarioPorPrefijoAsincrono(const char * nombreArchivoRelativo,const char * prefijo,void (* alTerminar)(void * datos,bool ok),void (* liberar)(void * datos),void * datos)` | Serializa as chaves que começam com `prefijo` e despacha sua escrita assíncrona na pasta do usuário. Retorna o id do salvamento, ou 0 se o caminho for inválido. |
| `bool serviciosPartidaCargarDeUsuarioOpciones(const char * nombreArchivoRelativo,bool mezclar)` | Carrega os dados de partida do arquivo relativo da pasta do usuário, substituindo-os ou, com `mezclar`, combinando-os. Retorna `false` se o caminho for inválido ou se a carga falhar. |
| `std::uint64_t serviciosPartidaSuscribirCambio(const char * claveOPrefijo,bool esPrefijo,void (* cb)(void * datos,const char * clave),void (* liberar)(void * datos),void * datos)` | Registra em nome do script em execução um callback C invocado com a chave quando muda a chave exata ou uma com o prefixo dado; a primeira chamada instala o gancho que remove os ouvintes ao descarregar um script. Retorna o id, ou 0 se a chave ou o callback forem nulos (chamando `liberar`). |
| `bool serviciosPartidaDesuscribirCambio(std::uint64_t id)` | Remove a inscrição em alterações de partida com esse id. Retorna `false` se não existia. |

### [`Behaviour/ScriptServiciosEventos.h`](../../FunshiEngineGL/src/Behaviour/ScriptServiciosEventos.h)

#### Funções livres e internas

| Função | Descrição |
|---|---|
| `std::int64_t serviciosEventoSuscribir(const FiltroEventoScriptC * filtro,void (* oyente)(void * datos,const EventoScriptC * evento),void (* liberar)(void * datos),void * datos)` | Converte o filtro C em `EventosScript::Filtro` e registra em nome do script em execução um ouvinte C que recebe cada evento traduzido para `EventoScriptC`. Retorna o id da inscrição, ou 0 se o ouvinte ou o filtro forem nulos ou se faltar o nome do evento (chamando `liberar`). |
| `bool serviciosEventoDesuscribir(std::int64_t id)` | Remove a inscrição de eventos com esse id. Retorna `false` se não existia. |
| `bool serviciosEventoPublicar(const char * nombre,const char * datos,void * emisor)` | Publica de forma síncrona um evento personalizado com a carga de texto e o emissor dados. Retorna `false` se o nome estiver vazio ou for um evento reservado do motor. |
| `bool serviciosEventoEsDelMotor(const char * nombre)` | Retorna `true` se o nome corresponder a um evento reservado do motor. |
| `int serviciosEventoCantidadSuscriptores(const char * nombre)` | Retorna a quantidade de inscrições no evento indicado, ou o total se o nome for nulo ou vazio. |

### [`Behaviour/ScriptServiciosRed.h`](../../FunshiEngineGL/src/Behaviour/ScriptServiciosRed.h)

#### Funções livres e internas

| Função | Descrição |
|---|---|
| `bool serviciosRedIniciarHost(int puerto,int maxClientes)` | Inicia um servidor sem senha na porta dada com o máximo de clientes indicado. Retorna `false` se a porta estiver fora de 0 a 65535 ou se não foi possível iniciar. |
| `bool serviciosRedConectar(const char * ip,int puerto)` | Inicia uma conexão como cliente ao IP e à porta dados, sem senha. Retorna `false` se o IP estiver vazio, se a porta não estiver entre 1 e 65535 ou se não foi possível iniciar. |
| `void serviciosRedCerrar()` | Encerra a sessão de rede atual, seja servidor ou cliente. |
| `int serviciosRedEstado()` | Retorna o estado da rede: 0 desconectado, 1 servidor, 2 conectando, 3 conectado. |
| `int serviciosRedMiPeerId()` | Retorna o id do próprio jogador: 0 o servidor, 1 ou mais um cliente, -1 sem conexão. |
| `int serviciosRedCantidadPeers()` | Retorna a quantidade de pares conectados. |
| `bool serviciosRedEnviar(int peerDestino,const void * datos,int tam,bool confiable)` | Envia bytes avulsos ao par indicado (-1: a todos a partir do servidor ou ao servidor a partir de um cliente), por canal confiável ou não. Retorna `false` se não foi possível enviar. |
| `int serviciosRedRecibir(int * outPeerId,void * buffer,int maxTam)` | Retira a próxima mensagem de bytes avulsos, escreve o par emissor e copia os dados em `buffer`. Retorna os bytes lidos, 0 se não houver mensagens, ou o tamanho necessário em negativo se o buffer for nulo ou pequeno (a mensagem permanece na fila). |
| `bool serviciosRedIniciarServidor(int puerto,int maxJugadores,const char * clave,unsigned idJuego,const char * ipEscucha,bool jugadorLocal)` | Inicia um servidor de partida com porta, máximo de jogadores, senha, `idJuego`, IP de escuta e se há jogador local. Retorna `false` se a porta estiver fora de 0 a 65535 ou se não foi possível iniciar. |
| `bool serviciosRedConectarA(const char * direccion,int puerto,const char * clave,const char * datosEntrada,unsigned idJuego)` | Inicia uma conexão de partida como cliente ao endereço (IP ou nome) com senha, texto de entrada e `idJuego`; o resultado chega pelos avisos de conexão. Retorna `false` se o endereço estiver vazio ou se não foi possível iniciar. |
| `bool serviciosRedExpulsar(int jugador)` | A partir do servidor, expulsa o jogador indicado. Retorna `false` se não foi possível. |
| `int serviciosRedJugadores(int * salida,int maxCantidad)` | Copia em `salida`, até `maxCantidad`, os ids dos jogadores da partida e retorna o total mesmo que o ultrapasse. |
| `float serviciosRedPing(int jugador)` | Retorna o tempo de ida e volta em milissegundos com o jogador indicado, ou -1 se não for conhecido. |
| `float serviciosRedPerdida(int jugador)` | Retorna a fração de pacotes perdidos (0 a 1) com o jogador indicado. |
| `int serviciosRedUltimoMotivo()` | Retorna como inteiro o motivo da última desconexão ou falha (0 nenhum). |
| `bool serviciosRedEnviarMensaje(int destino,const char * tipo,const void * datos,int tam,int canal)` | Envia uma mensagem com tipo ao destino indicado pelo canal 0 (não confiável), 1 (confiável) ou 2 (em ordem). Retorna `false` se o tipo for nulo, se o canal ou o tamanho forem inválidos, se faltarem os dados ou se o envio falhar. |
| `int serviciosRedRecibirMensaje(int * outJugador,char * outTipo,int maxTipo,int * outCanal,void * buffer,int maxTam,int * outTam)` | Consulta a próxima mensagem que nenhum ouvinte consumiu, escreve jogador, tipo (truncado em `maxTipo`), canal e tamanho, e copia os dados em `buffer`. Retorna 1 se retirou uma mensagem, 0 se não houver, ou -1 se o buffer for nulo ou pequeno, caso em que a mensagem permanece na fila. |
| `int serviciosRedSuscribir(int aviso,const char * tipo,void (* oyente)(void * datos,AvisoRedScript * aviso),void (* liberar)(void * datos),void * datos)` | Registra em nome do script em execução um ouvinte C para o aviso de rede 1 a 8 (com filtro de tipo para as mensagens) que recebe um `AvisoRedScript`; o valor de `aceptar` deixado pelo ouvinte é devolvido à rede. Retorna o id, ou 0 se o ouvinte for nulo ou o aviso for inválido (chamando `liberar`). |
| `bool serviciosRedDesuscribir(int id)` | Remove o ouvinte de rede com esse id. Retorna `false` se não existia. |

### [`Behaviour/ScriptServiciosTareas.h`](../../FunshiEngineGL/src/Behaviour/ScriptServiciosTareas.h)

#### Funções livres e internas

| Função | Descrição |
|---|---|
| `int serviciosTareaEnSegundoPlano(void (* trabajo)(void *),void (* alTerminar)(void *),void (* liberar)(void *),void * datos)` | Enfileira em `ScriptRuntime::tareas()`, em nome do script em execução, um trabalho C para uma thread de trabalho com seu `alTerminar` opcional na thread principal e seu `liberar`. Retorna o id da tarefa, ou 0 se não foi possível. |
| `int serviciosTareaEnHiloPrincipal(void (* funcion)(void *),void (* liberar)(void *),void * datos)` | Enfileira, em nome do script em execução, uma função C para ser executada na thread principal antes do próximo `onUpdate`; pode ser chamada a partir de qualquer thread. Retorna o id da tarefa, ou 0 se não foi possível. |
| `int serviciosTareaDespues(float segundos,void (* funcion)(void *),void (* liberar)(void *),void * datos)` | Agenda, em nome do script em execução, uma função C para ser executada na thread principal após os segundos de jogo indicados. Retorna o id da tarefa, ou 0 se não foi possível. |
| `bool serviciosTareaCancelar(int id)` | Cancela a tarefa com esse id. Retorna `true` se ela ainda não havia sido concluída; um trabalho que já se encontra em execução termina e seu `alTerminar` não é invocado. |
| `bool serviciosTareaCancelada()` | Retorna se a tarefa executada na thread atual foi cancelada. |
| `bool serviciosEsHiloPrincipal()` | Retorna `true` se for executado na thread principal ou se esta ainda não tiver sido definida. |
| `bool enHiloPrincipalScript(const char * servicio)` | Retorna `true` se for executada na thread principal ou se esta ainda não tiver sido definida; em outra thread retorna `false` e escreve um único aviso em `std::cerr` por nome de serviço, protegido por um mutex. |

## Behaviour/Backends

Backends de linguagens de script do motor. Cada backend implementa `BackendScript` para C++, Java, Kotlin ou Rust: compila o código-fonte do script com a ferramenta correspondente, mantém um cache de artefatos, carrega o resultado (biblioteca dinâmica ou classe em uma JVM embutida) e invoca os callbacks do comportamento. Inclui também a detecção de toolchains (JDK, Kotlin, Rust, Visual Studio), a montagem de comandos de compilação e as funções nativas JNI que expõem a API do motor aos scripts JVM.

### [`Behaviour/Backends/BackendCpp.h`](../../FunshiEngineGL/src/Behaviour/Backends/BackendCpp.h)

#### `class BackendCpp`

Backend de scripts C++: compila o `.cpp` em uma biblioteca compartilhada com o compilador do motor, guarda-a em um cache por hash do fonte e de seus cabeçalhos, carrega-a com `dlopen`/`LoadLibrary` e instancia o `IScriptBehaviour` por meio da fábrica exportada. Também usa artefatos pré-compilados do manifesto e, no Android, as bibliotecas empacotadas no APK.

| Função | Descrição |
|---|---|
| `const char * lenguaje() const override` | Retorna `cpp`. |
| `bool compilarYCargar(const std::string & fuente,const std::string & nombreClase,ComportamientoCargado & salida,std::string & error) override` | Chama `compilarYCargarConOpciones` com opções padrão e sem saída de warnings. |
| `bool compilarYCargarConOpciones(const std::string & fuente,const std::string & nombreClase,ComportamientoCargado & salida,std::string & error,const OpcionesCompilacionScript & opciones,std::string * warningsOut=nullptr) override` | Obtém a biblioteca do script (pré-compilada, em cache ou compilando-a em uma pasta temporária sob um mutex por artefato), carrega-a, instancia o comportamento com a fábrica exportada, conecta a ele a tabela de API e de serviços e preenche `salida`. Retorna `false` com a mensagem em `error` se faltar o código-fonte ou os cabeçalhos, se a compilação falhar ou se não for possível carregar a biblioteca ou sua fábrica. |
| `bool tieneArtefactoVigente(const std::string & fuente,const std::string & nombreClase) const override` | Retorna `true` se houver um artefato pré-compilado no manifesto ou uma biblioteca em cache não vazia para a versão atual do código-fonte; no Android retorna sempre `true`. |
| `void descargar(ComportamientoCargado & comportamiento) override` | Descarrega o comportamento sem objeto dono, ou seja, sem invocar `onStop`. |
| `void descargar(ComportamientoCargado & comportamiento,GameObject * owner) override` | Se houver dono, invoca `onStop`, destrói a instância, reinicia `comportamiento` antes de fechar a biblioteca e, se não for pré-compilada, fecha-a e registra o descarregamento no cache de artefatos. |
| `void llamarInicio(ComportamientoCargado & comportamiento,GameObject * owner) override` | Invoca `onStart` da instância, protegido contra exceções. |
| `void llamarActivar(ComportamientoCargado & comportamiento,GameObject * owner) override` | Invoca `onEnable` da instância, protegido contra exceções. |
| `void llamarDesactivar(ComportamientoCargado & comportamiento,GameObject * owner) override` | Invoca `onDisable` da instância, protegido contra exceções. |
| `void llamarActualizar(ComportamientoCargado & comportamiento,GameObject * owner,float deltaTime) override` | Invoca `onUpdate` da instância com `deltaTime`, protegido contra exceções. |
| `void llamarDetener(ComportamientoCargado & comportamiento,GameObject * owner) override` | Invoca `onStop` da instância, protegido contra exceções. |
| `void llamarContacto(ComportamientoCargado & comportamiento,GameObject * owner,Collider * propio,Collider * otro,TipoContacto tipo) override` | Invoca `onCollisionEnter`, `onCollisionStay` ou `onCollisionExit` de acordo com `tipo`, protegido contra exceções; não faz nada se o comportamento não for válido ou já tiver falhado. |
| `static std::string hashBaseArtefacto(const std::string & fuente)` | Retorna em hexadecimal o hash FNV-1a de 64 bits do caminho canônico do fonte, do compilador, de suas flags e da versão do runtime de scripts. |
| `static std::string artefacto(const std::string & fuente,const std::string & hashBase)` | Retorna o caminho do artefato na pasta de cache, formado por `hashBase` e pela impressão digital de versão do fonte e de seus includes do motor (calculada com `huellaVersionFuenteMemo`), com a extensão de biblioteca da plataforma. |
| `static std::string compiladorRuta()` | Retorna o compilador C++ usado para os scripts, para exibi-lo na barra de status do editor. |
| `static std::string cacheDir()` | Retorna a pasta de cache de artefatos de scripts. |

### [`Behaviour/Backends/BackendCpp.cpp`](../../FunshiEngineGL/src/Behaviour/Backends/BackendCpp.cpp)

#### `struct BackendCpp::compilarYCargarConOpciones::ModuloPrecompilado`

Entrada do cache estático de bibliotecas pré-compiladas já carregadas dentro de `compilarYCargarConOpciones`: o handle da biblioteca e sua função de fábrica.

#### Funções livres e internas

| Função | Descrição |
|---|---|
| `const char * nombreFabrica()` | Retorna o nome do símbolo de fábrica que a biblioteca compilada de um script C++ exporta (`FUNSHI_SYM_CREAR`). |
| `void registrarFalloCallback(ComportamientoCargado & comportamiento,const char * callback,const std::string & detalle)` | Marca o comportamento com falha de runtime, armazena o nome do callback e o detalhe, e registra um evento de diagnóstico de nível erro `SCRIPT_CALLBACK_FAILED`. Registra apenas a primeira falha e não lança exceções. |
| `template<typename Funcion> void invocarCallback(ComportamientoCargado & comportamiento,const char * callback,Funcion && funcion)` | Executa `funcion` se o comportamento for válido e não tiver uma falha anterior; captura qualquer exceção e a registra com `registrarFalloCallback`, de modo que o comportamento deixa de receber callbacks. |
| `std::string compilador()` | Retorna o compilador C++ para scripts: o da variável de ambiente `FUNSHI_CXX`, se estiver definida (com um aviso em `std::cerr` se o caminho não existir), ou o escolhido por `CompilacionCpp::elegirCompilador` a partir do compilador do motor e da presença do Visual Studio. |
| `std::string directorioSrcMotor()` | Retorna a pasta de cabeçalhos do motor para compilar scripts, resolvida com `RutaCabecerasScript::resolver` a partir de `FUNSHI_SRC_DIR` (ambiente ou valor de compilação) e do diretório do executável; pode retornar uma string vazia se não a encontrar. |
| `std::string directorioCache()` | Retorna a pasta de cache de artefatos de scripts: `funshi_scripts` dentro de `TEMP` no Windows ou de `TMPDIR` (ou `/tmp`) nos demais. |
| `std::string mtimeDe(const std::string & ruta)` | Retorna como texto a data da última modificação do arquivo, ou uma string vazia se não for possível lê-la. |
| `bool artefactoDisponible(const std::string & artefactoPath)` | Retorna `true` se o caminho for um arquivo regular de tamanho maior que zero. |

### [`Behaviour/Backends/BackendJava.h`](../../FunshiEngineGL/src/Behaviour/Backends/BackendJava.h)

#### `class BackendJava`

Backend de scripts Java: compila o `.java` com `javac` junto com o SDK embutido em uma pasta de classes em cache e executa o comportamento sobre uma JVM carregada dinamicamente (`libjvm`/`jvm.dll`) ou adotada (ART no Android), via JNI. Cada comportamento é carregado com um carregador de classes próprio e os campos serializáveis são lidos e escritos por reflexão JNI.

| Função | Descrição |
|---|---|
| `const char * lenguaje() const override` | Retorna `java`. |
| `bool compilarYCargar(const std::string & fuente,const std::string & nombreClase,ComportamientoCargado & salida,std::string & error) override` | Usa a classe pré-compilada do manifesto, se existir; caso contrário, garante o SDK compilado, recompila o código-fonte com `javac` quando falta a classe compilada ou sua data é anterior à do código-fonte e carrega a classe em `salida`. Retorna `false` com a mensagem em `error` se faltar o código-fonte ou `javac`, se a compilação falhar ou se o carregamento na JVM falhar. |
| `void descargar(ComportamientoCargado & comportamiento) override` | Descarrega o comportamento sem objeto dono, ou seja, sem invocar `detener`. |
| `void descargar(ComportamientoCargado & comportamiento,GameObject * owner) override` | Se houver dono, invoca `detener` na instância Java, libera as referências globais da instância, da classe e do carregador, destrói o `DatosJava` e reinicia `comportamiento`. |
| `void llamarInicio(ComportamientoCargado & comportamiento,GameObject * owner) override` | Invoca `iniciar(long)` da instância Java com o handle do dono e registra como falha de runtime qualquer exceção Java. |
| `void llamarActivar(ComportamientoCargado & comportamiento,GameObject * owner) override` | Invoca `alActivar(long)` da instância Java se a classe o definir; registra qualquer exceção como falha de runtime. |
| `void llamarDesactivar(ComportamientoCargado & comportamiento,GameObject * owner) override` | Invoca `alDesactivar(long)` da instância Java se a classe o definir; registra qualquer exceção como falha de runtime. |
| `void llamarActualizar(ComportamientoCargado & comportamiento,GameObject * owner,float deltaTime) override` | Invoca `actualizar(long, double)` da instância Java com o handle do dono e `deltaTime`; registra qualquer exceção como falha de runtime. |
| `void llamarDetener(ComportamientoCargado & comportamiento,GameObject * owner) override` | Invoca `detener(long)` da instância Java; registra qualquer exceção como falha de runtime. |
| `void llamarContacto(ComportamientoCargado & comportamiento,GameObject * owner,Collider * propio,Collider * otro,TipoContacto tipo) override` | Invoca `colisionInicio`, `colisionPersistencia` ou `colisionFin` de acordo com `tipo`, com os handles do dono e de ambos os colliders; registra qualquer exceção como falha de runtime. |
| `void inyectar(ComportamientoCargado & comportamiento,const std::vector<ReflejoScripts::ValorCampo> & valores) override` | Escreve via JNI nos campos da instância Java os valores emparelhados por nome de acordo com seu tipo; os campos de tipo objeto são resolvidos por nome para um handle de `GameObject`. Os campos sem valor não são modificados. |
| `std::vector<ReflejoScripts::ValorCampo> extraer(ComportamientoCargado & comportamiento) override` | Lê por JNI os campos serializáveis da instância Java e retorna seus valores; os campos de tipo objeto são retornados como o nome do `GameObject` referenciado. |
| `static std::string javacRuta()` | Retorna o caminho de `javac` que o backend usa. |
| `static std::string libjvmRuta()` | Retorna o caminho da biblioteca da JVM resolvido em runtime. |
| `static bool jvmArrancada()` | Retorna se a JVM já foi iniciada ou adotada. |
| `static std::string cacheDir()` | Retorna a pasta de cache dos scripts Java. |
| `static bool adoptarJvmExterna(void * javaVm)` | Adota uma `JavaVM*` já inicializada (por exemplo, ART no Android), anexando a thread atual se necessário, sem carregar `libjvm`. Retorna `false` se o ponteiro for nulo ou se o ambiente JNI não for obtido. |
| `static void apagarJvm()` | Libera o cache de classes e, se a JVM for própria, destrói-a com `DestroyJavaVM`; se for externa, apenas a esquece. Deve ser chamada a partir da thread que criou a JVM e depois de descarregar todos os scripts. |

### [`Behaviour/Backends/BackendJavaCiclo.cpp`](../../FunshiEngineGL/src/Behaviour/Backends/BackendJavaCiclo.cpp)

#### Funções livres e internas

| Função | Descrição |
|---|---|
| `void informarExcepcion(ComportamientoCargado & comportamiento,JNIEnv * env,const char * operacion)` | Se houver uma exceção Java não tratada, limpa-a e, se for a primeira falha do comportamento, marca-o com falha de runtime, guarda a operação e o detalhe e registra um evento de diagnóstico `SCRIPT_CALLBACK_FAILED`. |

### [`Behaviour/Backends/BackendJavaCompilacion.cpp`](../../FunshiEngineGL/src/Behaviour/Backends/BackendJavaCompilacion.cpp)

#### `struct (anônimo)::CacheClaseJvm`

Entrada do cache de classes Java carregadas: referências globais ao carregador e à classe, e os `jmethodID` do construtor e dos callbacks de ciclo de vida e de colisão.

#### Funções livres e internas

| Função | Descrição |
|---|---|
| `std::vector<std::string> rutasSdkRed(const std::string & sdkDir)` | Retorna os caminhos, dentro de `sdkDir`, dos códigos-fonte do SDK Java de rede, cenas, dados de partida e eventos (`Red.java`, `Escena.java`, `Partida.java`, `Eventos.java`, entre outros). |
| `std::string firmarCaracter(const std::string & tipo)` | Retorna o descritor de tipo JNI para um nome de tipo Java suportado (`int`, `long`, `float`, `double`, `boolean`, `java.lang.String`), ou uma string vazia se não for suportado. |
| `ReflejoScripts::TagTipo etiquetaDeTipo(const std::string & tipo)` | Retorna o rótulo de tipo de campo serializável para um tipo Java: `long` é interpretado como referência a `GameObject` (`Objeto`) e qualquer tipo não numérico nem lógico como `Texto`. |
| `std::string leerArchivo(const std::string & ruta)` | Retorna o conteúdo completo do arquivo, ou uma string vazia se não for possível abri-lo. |
| `void escribirSiCambia(const std::string & ruta,const std::string & contenido)` | Escreve `contenido` em `ruta`, criando as pastas necessárias, somente se o arquivo não existir ou seu conteúdo for diferente. |
| `std::unordered_map<std::string,CacheClaseJvm> & mapaCacheClasesJvm()` | Retorna o mapa estático de classes Java carregadas, indexado por pasta de classes, nome de classe e data do fonte. |

### [`Behaviour/Backends/BackendJavaDetalle.h`](../../FunshiEngineGL/src/Behaviour/Backends/BackendJavaDetalle.h)

#### `struct BackendJavaDetalle::Jvm`

Estado global da JVM usada por `BackendJava`: a biblioteca `libjvm` carregada, o `JavaVM` e o `JNIEnv` da thread que a criou ou adotou, se a JVM é externa (por exemplo, ART no Android) e a última mensagem de erro.

#### `struct (anônimo)::raicesRegistroWindows::Origen`

Par de chave de registro e nome de valor que `raicesRegistroWindows` consulta para obter a raiz de cada JDK.

#### `class BackendJavaDetalle::MarcoLocalJNI`

Guarda RAII de um quadro de referências locais JNI: `abrir` o empilha e o destrutor o libera se tiver sido aberto.

| Função | Descrição |
|---|---|
| `explicit MarcoLocalJNI(JNIEnv * entorno)` | Guarda o ambiente JNI sem abrir nenhum quadro. |
| `~MarcoLocalJNI()` | Libera o frame de referências locais se ele foi aberto. |
| `bool abrir(jint capacidad)` | Empilha um quadro de referências locais com a capacidade indicada; retorna `true` se foi aberto. |

#### `struct BackendJavaDetalle::DatosJava`

Estado privado de `BackendJava` para um comportamento carregado (guardado em `ComportamientoCargado::datos`): referências globais à classe e ao seu carregador, os `jmethodID` dos callbacks de ciclo de vida e de colisão, e os `jfieldID` dos campos serializáveis por nome.

#### Funções livres e internas

| Função | Descrição |
|---|---|
| `Jvm & jvm()` | Retorna a instância única (estática) do estado `Jvm`. |
| `std::string directorioCache()` | Retorna a pasta de cache dos scripts Java: `funshi_scripts/java` dentro de `TEMP` no Windows ou de `TMPDIR` (ou `/tmp`) nos demais. |
| `void limpiarCacheClasesJvm(JNIEnv * env)` | Libera as referências globais JNI de classes e carregadores guardadas no cache de classes Java e esvazia o cache; sem `env`, apenas esvazia o mapa. |
| `fs::path libjvmEnRaiz(const fs::path & raiz)` | Retorna o caminho da biblioteca da JVM (`bin/server/jvm.dll` no Windows, `lib/server/libjvm.so` ou `.dylib` nos demais) dentro da raiz do JDK fornecida, ou um caminho vazio se não existir. No Windows, também aceita como raiz o caminho de um `jvm.lib`. |
| `fs::path javacEnRaiz(const fs::path & raiz)` | Retorna o caminho de `bin/javac` (ou `bin/javac.exe`) dentro da raiz do JDK fornecida, ou um caminho vazio se não existir. |
| `fs::path raizJreEmbebido()` | Retorna a pasta `jre` junto ao executável, ou um caminho vazio se o diretório do executável for desconhecido. |
| `std::vector<fs::path> raicesRegistroWindows()` | Somente no Windows: retorna as raízes do JDK registradas no registro do Windows sob as chaves de JavaSoft e Eclipse Adoptium. |
| `std::vector<fs::path> raicesComunesWindows()` | Somente no Windows: retorna as subpastas dos locais de instalação habituais do JDK em `Program Files` (Java, Eclipse Adoptium, Microsoft, Amazon Corretto, Zulu) e em `LOCALAPPDATA`. |
| `std::vector<fs::path> raicesJdk()` | Retorna, sem duplicados e em ordem de prioridade, as raízes candidatas do JDK: o JRE embutido, o JDK da pasta de toolchains do motor, `JAVA_HOME` e os locais do registro e de instalação habituais da plataforma. |
| `const std::vector<fs::path> & raicesJdkCache()` | Retorna a lista de `raicesJdk`, calculada uma única vez na primeira chamada. |
| `const ResolucionJdk::Herramientas & herramientasJdk()` | Retorna, calculadas uma única vez, as ferramentas do JDK a usar: a biblioteca da JVM (de `FUNSHI_LIBJVM` ou da primeira raiz com JVM), sua raiz e o `javac` dessa mesma raiz; como último recurso usa o caminho da JVM definido na compilação, e a variável `JAVAC` substitui o compilador deduzido. |
| `std::string rutaLibjvm()` | Retorna o caminho da biblioteca da JVM resolvido por `herramientasJdk`. |
| `bool arrancarJvm(const std::string & classesDir,std::string & error)` | Carrega a biblioteca da JVM e cria a máquina virtual com o classpath `classesDir` mais a biblioteca padrão do Kotlin, se disponível. Retorna `true` se a JVM já tinha sido iniciada ou foi criada; retorna `false` com a mensagem em `error` se não houver biblioteca, se ela não exportar `JNI_CreateJavaVM` ou se a criação falhar. |
| `JNIEnv * entorno()` | Retorna o `JNIEnv` da JVM, ou `nullptr` se ela não tiver sido iniciada. |
| `std::string javacExe()` | Retorna o caminho de `javac` resolvido por `herramientasJdk` ou, se não houver nenhum, o valor definido na compilação (`javac` por padrão). |
| `inline std::string nuevoNombreUTF8(const std::string & estrecho)` | Converte uma string na codificação nativa do sistema em UTF-8 para passá-la ao JNI; em POSIX, retorna-a igual. |
| `std::string detalleExcepcion(JNIEnv * env)` | Se houver uma exceção Java não tratada, retorna sua mensagem ou, se não tiver, o nome simples de sua classe, e a limpa; retorna uma string vazia se não houver exceção. |
| `std::string leerCadena(JNIEnv * env,jstring valor)` | Retorna o conteúdo UTF-8 da string Java, ou uma string vazia se `env` ou `valor` forem nulos ou se não for possível lê-la. |
| `std::string contextoHerramientas(const std::string & classesDir)` | Retorna um bloco de texto multilinha com a pasta de cache, a pasta de classes e os caminhos resolvidos de `javac`, da JVM e do JDK, para acrescentar às mensagens de erro. |
| `void * comoObjeto(jlong objeto)` | Converte o handle `long` recebido do Java no ponteiro opaco para o objeto do motor. |
| `jstring nativoNombre(JNIEnv * env,jclass,jlong objeto)` | Implementação JNI de `Nativo.nombre`: retorna o nome do objeto como string Java (vazia se não tiver). |
| `jfloat nativoPosicionX(JNIEnv *,jclass,jlong o)` | Implementação JNI de `Nativo.posicionX`: retorna a coordenada X da posição do objeto. |
| `jfloat nativoPosicionY(JNIEnv *,jclass,jlong o)` | Implementação JNI de `Nativo.posicionY`: retorna a coordenada Y da posição do objeto. |
| `jfloat nativoPosicionZ(JNIEnv *,jclass,jlong o)` | Implementação JNI de `Nativo.posicionZ`: retorna a coordenada Z da posição do objeto. |
| `void nativoFijarPosicion(JNIEnv *,jclass,jlong o,jfloat x,jfloat y,jfloat z)` | Implementação JNI de `Nativo.fijarPosicion`: atribui a posição do objeto. |
| `jboolean nativoFijarVelocidadHorizontal(JNIEnv *,jclass,jlong o,jfloat x,jfloat z)` | Implementação JNI de `Nativo.fijarVelocidadHorizontal`: atribui a velocidade horizontal no mundo (X, Z) do corpo rígido do objeto; retorna `false` se ele não tiver `RigidBody`. |
| `jboolean nativoSaltar(JNIEnv *,jclass,jlong o,jfloat velocidad)` | Implementação JNI de `Nativo.saltar`: aplica um salto com a velocidade indicada se o corpo estiver apoiado; retorna se saltou. |
| `jstring nativoEtiqueta(JNIEnv * env,jclass,jlong objeto)` | Implementação JNI de `Nativo.etiqueta`: retorna a tag do objeto como string Java (vazia se não tiver). |
| `jboolean nativoTieneEtiqueta(JNIEnv * env,jclass,jlong objeto,jstring etiqueta)` | Implementação JNI de `Nativo.tieneEtiqueta`: retorna se o objeto tem a tag fornecida; `false` se a tag for nula. |
| `jlong nativoObjetoDeCollider(JNIEnv *,jclass,jlong collider)` | Implementação JNI de `Nativo.objetoDeCollider`: retorna o handle do objeto dono do collider, ou 0. |
| `void nativoFijarEscala(JNIEnv *,jclass,jlong o,jfloat x,jfloat y,jfloat z)` | Implementação JNI de `Nativo.fijarEscala`: atribui a escala do objeto. |
| `void nativoFijarRotacion(JNIEnv *,jclass,jlong o,jfloat a,jfloat x,jfloat y,jfloat z)` | Implementação JNI de `Nativo.fijarRotacion`: atribui a rotação do objeto como ângulo e eixo. |
| `jfloat nativoRotacion(JNIEnv *,jclass,jlong objeto,int eje)` | Retorna um componente da rotação do objeto de acordo com `eje`: 0 o ângulo em radianos, 1, 2 e 3 os componentes X, Y e Z do eixo unitário. |
| `jfloat nativoEscala(JNIEnv *,jclass,jlong objeto,int eje)` | Retorna o componente da escala do objeto de acordo com `eje` (0 = X, 1 = Y, outro = Z). |
| `jfloat nativoRotacionAngulo(JNIEnv * e,jclass c,jlong o)` | Implementação JNI de `Nativo.rotacionAngulo`: retorna o ângulo de rotação do objeto em radianos. |
| `jfloat nativoRotacionEjeX(JNIEnv * e,jclass c,jlong o)` | Implementação JNI de `Nativo.rotacionEjeX`: retorna o componente X do eixo de rotação. |
| `jfloat nativoRotacionEjeY(JNIEnv * e,jclass c,jlong o)` | Implementação JNI de `Nativo.rotacionEjeY`: retorna o componente Y do eixo de rotação. |
| `jfloat nativoRotacionEjeZ(JNIEnv * e,jclass c,jlong o)` | Implementação JNI de `Nativo.rotacionEjeZ`: retorna o componente Z do eixo de rotação. |
| `jfloat nativoEscalaX(JNIEnv * e,jclass c,jlong o)` | Implementação JNI de `Nativo.escalaX`: retorna a escala X do objeto. |
| `jfloat nativoEscalaY(JNIEnv * e,jclass c,jlong o)` | Implementação JNI de `Nativo.escalaY`: retorna a escala Y do objeto. |
| `jfloat nativoEscalaZ(JNIEnv * e,jclass c,jlong o)` | Implementação JNI de `Nativo.escalaZ`: retorna a escala Z do objeto. |
| `void nativoImprimir(JNIEnv * env,jclass,jstring texto)` | Implementação JNI de `Nativo.imprimir`: escreve o texto no console do motor; ignora strings nulas. |
| `jint nativoReproducirSonido(JNIEnv * env,jclass,jstring ruta,jfloat volumen,jboolean bucle)` | Implementação JNI de `Nativo.reproducirSonido`: reproduz o arquivo de som com o volume e o loop indicados; retorna um handle maior ou igual a 0, ou -1 se o caminho for nulo ou se não foi possível reproduzi-lo. |
| `void nativoDetenerSonido(JNIEnv *,jclass,jint handle)` | Implementação JNI de `Nativo.detenerSonido`: para o som do handle fornecido. |
| `jboolean nativoReproducirMusica(JNIEnv * env,jclass,jstring ruta,jfloat volumen,jfloat fundido)` | Implementação JNI de `Nativo.reproducirMusica`: reproduz a faixa de música com o volume e o fade indicados; retorna `false` se o caminho for nulo ou se não foi possível reproduzi-la. |
| `void nativoDetenerMusica(JNIEnv *,jclass,jfloat fundido)` | Implementação JNI de `Nativo.detenerMusica`: para a música com um fade de saída da duração fornecida. |
| `void nativoVolumenMusica(JNIEnv *,jclass,jfloat volumen)` | Implementação JNI de `Nativo.volumenMusica`: atribui o volume da música. |
| `jlong nativoObjetoPorNombre(JNIEnv * env,jclass,jstring nombre)` | Implementação JNI de `Nativo.objetoPorNombre`: retorna o handle do objeto com esse nome, ou 0 se não existir ou se o nome for nulo. |
| `jlong nativoObjetoPorId(JNIEnv *,jclass,jint id)` | Implementação JNI de `Nativo.objetoPorId`: retorna o handle do objeto com esse ID persistente, ou 0. |
| `jlong nativoObjetoPorEtiqueta(JNIEnv * env,jclass,jstring etiqueta)` | Implementação JNI de `Nativo.objetoPorEtiqueta`: retorna o handle do primeiro objeto com essa tag, ou 0 se não houver ou se a tag for nula. |
| `jboolean nativoTecla(JNIEnv * env,jstring tecla,int consulta)` | Consulta o estado da tecla nomeada de acordo com `consulta`: 0 mantida pressionada, 1 pressionada neste frame, outro valor solta neste frame. Retorna `false` se o nome for nulo. |
| `jboolean nativoTeclaSostiene(JNIEnv * env,jclass,jstring tecla)` | Implementação JNI de `Nativo.teclaSostiene`: retorna se a tecla nomeada fica mantida pressionada. |
| `jboolean nativoTeclaPresionada(JNIEnv * env,jclass,jstring tecla)` | Implementação JNI de `Nativo.teclaPresionada`: retorna se a tecla nomeada foi pressionada neste frame. |
| `jboolean nativoTeclaSoltada(JNIEnv * env,jclass,jstring tecla)` | Implementação JNI de `Nativo.teclaSoltada`: retorna se a tecla nomeada foi solta neste frame. |
| `jfloat nativoDeltaMouseX(JNIEnv *,jclass)` | Implementação JNI de `Nativo.deltaMouseX`: retorna o deslocamento horizontal do mouse no frame. |
| `jfloat nativoDeltaMouseY(JNIEnv *,jclass)` | Implementação JNI de `Nativo.deltaMouseY`: retorna o deslocamento vertical do mouse no frame. |
| `jfloat nativoMasa(JNIEnv *,jclass,jlong o)` | Implementação JNI de `Nativo.masa`: retorna a massa do corpo rígido (0 = estático ou sem corpo). |
| `jboolean nativoFijarMasa(JNIEnv *,jclass,jlong o,jfloat masa)` | Implementação JNI de `Nativo.fijarMasa`: atribui a massa do corpo rígido; retorna `false` se o objeto não tiver o componente requerido. |
| `jboolean nativoUsaGravedad(JNIEnv *,jclass,jlong o)` | Implementação JNI de `Nativo.usaGravedad`: retorna se o corpo rígido usa gravidade. |
| `jboolean nativoFijarUsoGravedad(JNIEnv *,jclass,jlong o,jboolean usar)` | Implementação JNI de `Nativo.fijarUsoGravedad`: ativa ou desativa a gravidade do corpo rígido; retorna `false` se o objeto não tiver o componente requerido. |
| `jfloat nativoEscalaGravedad(JNIEnv *,jclass,jlong o)` | Implementação JNI de `Nativo.escalaGravedad`: retorna o fator de escala de gravidade do corpo rígido. |
| `jboolean nativoFijarEscalaGravedad(JNIEnv *,jclass,jlong o,jfloat escala)` | Implementação JNI de `Nativo.fijarEscalaGravedad`: atribui o fator de escala de gravidade do corpo rígido; retorna `false` se o objeto não tiver o componente requerido. |
| `jfloat nativoFriccion(JNIEnv *,jclass,jlong o)` | Implementação JNI de `Nativo.friccion`: retorna o atrito do corpo rígido. |
| `jboolean nativoFijarFriccion(JNIEnv *,jclass,jlong o,jfloat friccion)` | Implementação JNI de `Nativo.fijarFriccion`: atribui o atrito do corpo rígido; retorna `false` se o objeto não tiver o componente requerido. |
| `jboolean nativoFreezeEje(JNIEnv *,jclass,jlong o,jint eje,bool rotacion)` | Retorna se o eixo fornecido (0 = X, 1 = Y, 2 = Z) do corpo rígido tem a rotação (`rotacion` verdadeiro) ou a posição congelada. |
| `jboolean nativoPosicionCongelada(JNIEnv * e,jclass c,jlong o,jint eje)` | Implementação JNI de `Nativo.posicionCongelada`: retorna se a posição do corpo fica congelada no eixo fornecido. |
| `jboolean nativoRotacionCongelada(JNIEnv * e,jclass c,jlong o,jint eje)` | Implementação JNI de `Nativo.rotacionCongelada`: retorna se a rotação do corpo fica congelada no eixo fornecido. |
| `jboolean nativoFijarFreeze(JNIEnv *,jclass,jlong o,jboolean x,jboolean y,jboolean z,bool rotacion)` | Congela ou libera por eixo a rotação (`rotacion` verdadeiro) ou a posição do corpo rígido; retorna `false` se o objeto não tiver corpo. |
| `jboolean nativoFijarFreezePosicion(JNIEnv * e,jclass c,jlong o,jboolean x,jboolean y,jboolean z)` | Implementação JNI de `Nativo.fijarFreezePosicion`: congela ou libera a posição do corpo em X, Y e Z; retorna `false` se o objeto não tiver o componente requerido. |
| `jboolean nativoFijarFreezeRotacion(JNIEnv * e,jclass c,jlong o,jboolean x,jboolean y,jboolean z)` | Implementação JNI de `Nativo.fijarFreezeRotacion`: congela ou libera a rotação do corpo em X, Y e Z; retorna `false` se o objeto não tiver o componente requerido. |
| `void nativoFijarGravedadGlobal(JNIEnv *,jclass,jfloat x,jfloat y,jfloat z)` | Implementação JNI de `Nativo.fijarGravedadGlobal`: atribui o vetor de gravidade global do mundo físico. |
| `jfloat nativoGravedadGlobalEje(JNIEnv *,jclass,int eje)` | Retorna o componente da gravidade global de acordo com `eje` (0 = X, 2 = Z, outro = Y). |
| `jfloat nativoGravedadGlobalX(JNIEnv * e,jclass c)` | Implementação JNI de `Nativo.gravedadGlobalX`: retorna o componente X da gravidade global. |
| `jfloat nativoGravedadGlobalY(JNIEnv * e,jclass c)` | Implementação JNI de `Nativo.gravedadGlobalY`: retorna o componente Y da gravidade global. |
| `jfloat nativoGravedadGlobalZ(JNIEnv * e,jclass c)` | Implementação JNI de `Nativo.gravedadGlobalZ`: retorna o componente Z da gravidade global. |
| `jlong nativoCrearObjeto(JNIEnv * env,jclass,jstring nombre,jlong padre)` | Implementação JNI de `Nativo.crearObjeto`: cria um objeto com o nome fornecido (ou sem nome se for nulo) como filho de `padre`; retorna seu handle, que entra na cena ao final do frame. |
| `jboolean nativoDestruirObjeto(JNIEnv *,jclass,jlong o)` | Implementação JNI de `Nativo.destruirObjeto`: marca o objeto para ser apagado ao final do frame; retorna se foi marcado. |
| `jlong nativoClonarObjeto(JNIEnv *,jclass,jlong original,jlong padre)` | Implementação JNI de `Nativo.clonarObjeto`: cria uma cópia profunda do objeto, com seus componentes, como filha de `padre` (raiz se for 0); retorna seu handle. |
| `jboolean nativoAgregarColliderEsfera(JNIEnv *,jclass,jlong o,jfloat radio)` | Implementação JNI de `Nativo.agregarColliderEsfera`: adiciona um collider esférico com o raio fornecido; retorna `false` se o objeto já tiver collider. |
| `jboolean nativoAgregarColliderCubo(JNIEnv *,jclass,jlong o,jfloat radio)` | Implementação JNI de `Nativo.agregarColliderCubo`: adiciona um collider cúbico com o semilado fornecido; retorna `false` se o objeto já tiver collider. |
| `jboolean nativoAgregarRigidBody(JNIEnv *,jclass,jlong o,jfloat masa)` | Implementação JNI de `Nativo.agregarRigidBody`: adiciona um corpo rígido com a massa fornecida; retorna `false` se não houver collider ou se ele já tiver corpo. |
| `jlong nativoInstanciarPrefab(JNIEnv * env,jclass,jstring nombre,jlong padre)` | Implementação JNI de `Nativo.instanciarPrefab`: instancia o prefab nomeado como filho de `padre`; retorna o handle da raiz da instância, ou 0 se o nome for nulo ou não existir. |
| `jobjectArray nativoListarPrefabs(JNIEnv * env,jclass)` | Implementação JNI de `Nativo.listarPrefabs`: retorna um array Java com os nomes dos prefabs disponíveis, ou `null` se não houver lista. |
| `jlong nativoInterfazDeObjeto(JNIEnv * env,jclass,jstring nombreObjeto)` | Implementação JNI de `Nativo.interfazDeObjeto`: retorna o handle da interface (`InterfaceComponent`) do objeto nomeado, ou 0 se não existir. |
| `jboolean nativoInterfazActiva(JNIEnv *,jclass,jlong interfaz)` | Implementação JNI de `Nativo.interfazActiva`: retorna se a interface fica ativa. |
| `void nativoInterfazEstablecerActiva(JNIEnv *,jclass,jlong interfaz,jboolean activa)` | Implementação JNI de `Nativo.interfazEstablecerActiva`: ativa ou desativa a interface. |
| `jboolean nativoInterfazEstablecerEstado(JNIEnv * env,jclass,jlong interfaz,jstring jsonEstado)` | Implementação JNI de `Nativo.interfazEstablecerEstado`: substitui a árvore de estado da interface pelo objeto JSON fornecido; retorna `false` se o texto for nulo ou não for JSON válido. |
| `jboolean nativoInterfazEstablecerValor(JNIEnv * env,jclass,jlong interfaz,jstring clave,jstring valorJson)` | Implementação JNI de `Nativo.interfazEstablecerValor`: define o literal JSON `valorJson` no caminho JSON Pointer `clave` do estado da interface; retorna `false` se algum argumento for nulo ou se a operação falhar. |
| `jstring nativoInterfazValor(JNIEnv * env,jclass,jlong interfaz,jstring rutaJson)` | Implementação JNI de `Nativo.interfazValor`: retorna como texto JSON o valor que a interface expõe no caminho fornecido, ou `null` se não existir. |
| `jlong nativoInterfazNativaDeObjeto(JNIEnv * env,jclass,jstring nombreObjeto)` | Implementação JNI de `Nativo.interfazNativaDeObjeto`: retorna o handle do `Canvas` do objeto nomeado ou do que o contém, ou 0 se não existir. |
| `jboolean nativoInterfazNativaVisible(JNIEnv *,jclass,jlong interfaz)` | Implementação JNI de `Nativo.interfazNativaVisible`: retorna se o `Canvas` fica visível. |
| `void nativoInterfazNativaEstablecerVisible(JNIEnv *,jclass,jlong interfaz,jboolean visible)` | Implementação JNI de `Nativo.interfazNativaEstablecerVisible`: mostra ou oculta o `Canvas`. |
| `jboolean nativoInterfazNativaEstablecerTexto(JNIEnv * env,jclass,jlong interfaz,jstring idWidget,jstring texto)` | Implementação JNI de `Nativo.interfazNativaEstablecerTexto`: altera o texto do elemento `idWidget` do `Canvas`; retorna `false` se algum argumento for nulo ou se o elemento não existir. |
| `jboolean nativoInterfazNativaEstablecerVisibleWidget(JNIEnv * env,jclass,jlong interfaz,jstring idWidget,jboolean visible)` | Implementação JNI de `Nativo.interfazNativaEstablecerVisibleWidget`: mostra ou oculta o elemento `idWidget` do `Canvas`; retorna `false` se o id for nulo ou se o elemento não existir. |
| `jboolean nativoInterfazNativaBotonPulsado(JNIEnv * env,jclass,jlong interfaz,jstring idWidget)` | Implementação JNI de `Nativo.interfazNativaBotonPulsado`: retorna se o botão `idWidget` do `Canvas` foi pressionado neste frame. |
| `jboolean nativoInterfazNativaBotonSostiene(JNIEnv * env,jclass,jlong interfaz,jstring idWidget)` | Implementação JNI de `Nativo.interfazNativaBotonSostiene`: retorna se o botão `idWidget` do `Canvas` fica mantido pressionado. |
| `jboolean nativoInterfazNativaBotonSobre(JNIEnv * env,jclass,jlong interfaz,jstring idWidget)` | Implementação JNI de `Nativo.interfazNativaBotonSobre`: retorna se o ponteiro se encontra sobre o botão `idWidget` do `Canvas`. |
| `jboolean nativoInterfazNativaEstablecerTamanoWidget(JNIEnv * env,jclass,jlong interfaz,jstring idWidget,jfloat w,jfloat h)` | Implementação JNI de `Nativo.interfazNativaEstablecerTamanoWidget`: altera a largura e a altura do elemento `idWidget`; retorna `false` se o id for nulo ou se o elemento não existir. |
| `jboolean nativoInterfazNativaEstablecerColorWidget(JNIEnv * env,jclass,jlong interfaz,jstring idWidget,jfloat r,jfloat g,jfloat b,jfloat a)` | Implementação JNI de `Nativo.interfazNativaEstablecerColorWidget`: altera a cor RGBA do elemento `idWidget`; retorna `false` se o id for nulo ou se o elemento não existir. |
| `jboolean nativoInterfazNativaEstablecerPosicionWidget(JNIEnv * env,jclass,jlong interfaz,jstring idWidget,jfloat x,jfloat y)` | altera a posição do elemento `idWidget`; retorna `false` se o id for nulo ou se o elemento não existir. |
| `jboolean nativoEmisorActivo(JNIEnv *,jclass,jlong o)` | Implementação JNI de `Nativo.emisorActivo`: retorna se o emissor de partículas do objeto fica ativo. |
| `jboolean nativoEmisorEstablecerActivo(JNIEnv *,jclass,jlong o,jboolean activo)` | Implementação JNI de `Nativo.emisorEstablecerActivo`: ativa ou desativa o emissor de partículas; retorna `false` se o objeto não tiver emissor. |
| `jboolean nativoEmisorFijarTasa(JNIEnv *,jclass,jlong o,jint cantidadPorSegundo)` | Implementação JNI de `Nativo.emisorFijarTasa`: atribui a quantidade de partículas emitidas por segundo; retorna `false` se o objeto não tiver emissor. |
| `jboolean nativoEmisorEmitirRafaga(JNIEnv *,jclass,jlong o,jint cantidad)` | Implementação JNI de `Nativo.emisorEmitirRafaga`: emite imediatamente `cantidad` partículas na posição global do objeto; retorna `false` se ele não tiver emissor. |
| `jboolean nativoAnimador2DFijarRango(JNIEnv *,jclass,jlong o,jint primerFrame,jint ultimoFrame,jfloat fps,jboolean bucle)` | Implementação JNI de `Nativo.animador2DFijarRango`: atribui ao `Animador2D` o intervalo de frames, os quadros por segundo e o loop; retorna `false` se o objeto não tiver o componente requerido. |
| `jboolean nativoAnimador2DReproducir(JNIEnv *,jclass,jlong o,jboolean reproduciendo)` | Implementação JNI de `Nativo.animador2DReproducir`: reproduz ou pausa o `Animador2D`; retorna `false` se o objeto não tiver o componente requerido. |
| `jboolean nativoAnimador2DReiniciar(JNIEnv *,jclass,jlong o)` | Implementação JNI de `Nativo.animador2DReiniciar`: reinicia o `Animador2D` no primeiro frame; retorna `false` se o objeto não tiver o componente requerido. |
| `jboolean nativoSpriteFijarTinte(JNIEnv *,jclass,jlong o,jfloat r,jfloat g,jfloat b,jfloat a)` | Implementação JNI de `Nativo.spriteFijarTinte`: atribui a tonalidade RGBA do `SpriteRenderer`; retorna `false` se o objeto não tiver o componente requerido. |
| `jboolean nativoSpriteFijarFlipX(JNIEnv *,jclass,jlong o,jboolean flip)` | Implementação JNI de `Nativo.spriteFijarFlipX`: espelha horizontalmente o `SpriteRenderer`; retorna `false` se o objeto não tiver o componente requerido. |
| `jboolean nativoEstaActivo(JNIEnv *,jclass,jlong o)` | Implementação JNI de `Nativo.estaActivo`: retorna se o objeto fica ativo. |
| `void nativoFijarActivo(JNIEnv *,jclass,jlong o,jboolean activo)` | Implementação JNI de `Nativo.fijarActivo`: ativa ou desativa o objeto. |
| `jboolean nativoMaterialFijarDifuso(JNIEnv *,jclass,jlong o,jfloat r,jfloat g,jfloat b)` | Implementação JNI de `Nativo.materialFijarDifuso`: atribui a cor difusa do material do objeto; retorna `false` se o objeto não tiver o componente requerido. |
| `jboolean nativoMaterialFijarEmision(JNIEnv *,jclass,jlong o,jfloat r,jfloat g,jfloat b)` | Implementação JNI de `Nativo.materialFijarEmision`: atribui a cor de emissão do material do objeto; retorna `false` se o objeto não tiver o componente requerido. |
| `jboolean nativoAnimadorClip(JNIEnv * env,jclass,jlong o,jstring rutaClip)` | Implementação JNI de `Nativo.animadorClip`: atribui o clipe do `AnimadorTransform` do caminho fornecido; retorna `false` se o caminho for nulo ou se faltar o componente. |
| `jboolean nativoAnimadorReproducir(JNIEnv *,jclass,jlong o)` | Implementação JNI de `Nativo.animadorReproducir`: reproduz o `AnimadorTransform` do objeto; retorna `false` se o objeto não tiver o componente requerido. |
| `jboolean nativoAnimadorPausar(JNIEnv *,jclass,jlong o)` | Implementação JNI de `Nativo.animadorPausar`: pausa o `AnimadorTransform` do objeto; retorna `false` se o objeto não tiver o componente requerido. |
| `jboolean nativoAnimadorReiniciar(JNIEnv *,jclass,jlong o)` | Implementação JNI de `Nativo.animadorReiniciar`: reinicia o `AnimadorTransform` do objeto; retorna `false` se o objeto não tiver o componente requerido. |
| `jboolean nativoEsqueletoReproducirClip(JNIEnv * env,jclass,jlong o,jstring nombreClip,jfloat duracionBlend,jboolean bucle)` | Implementação JNI de `Nativo.esqueletoReproducirClip`: reproduz no `AnimadorEsqueletico` o clipe nomeado com a duração de mistura e o loop fornecidos; retorna `false` se o nome for nulo ou se faltar o componente. |
| `jboolean nativoEsqueletoFijarVelocidad(JNIEnv *,jclass,jlong o,jfloat velocidad)` | Implementação JNI de `Nativo.esqueletoFijarVelocidad`: atribui a velocidade de reprodução do `AnimadorEsqueletico`; retorna `false` se o objeto não tiver o componente requerido. |
| `jboolean nativoEsqueletoPausar(JNIEnv *,jclass,jlong o)` | Implementação JNI de `Nativo.esqueletoPausar`: pausa o `AnimadorEsqueletico`; retorna `false` se o objeto não tiver o componente requerido. |
| `jboolean nativoEsqueletoReanudar(JNIEnv *,jclass,jlong o)` | Implementação JNI de `Nativo.esqueletoReanudar`: retoma o `AnimadorEsqueletico`; retorna `false` se o objeto não tiver o componente requerido. |
| `jfloat nativoTerrenoObtenerAltura(JNIEnv *,jclass,jlong o,jfloat x,jfloat z)` | Implementação JNI de `Nativo.terrenoObtenerAltura`: retorna a altura da superfície do terreno na posição no mundo (x, z), ou 0 se o objeto não tiver `Terreno`. |
| `jfloat nativoTerrenoNormalX(JNIEnv *,jclass,jlong o,jfloat x,jfloat z)` | Implementação JNI de `Nativo.terrenoNormalX`: retorna o componente X da normal do terreno em (x, z), ou 0 se não houver dados. |
| `jfloat nativoTerrenoNormalY(JNIEnv *,jclass,jlong o,jfloat x,jfloat z)` | Implementação JNI de `Nativo.terrenoNormalY`: retorna o componente Y da normal do terreno em (x, z), ou 1 se não houver dados. |
| `jfloat nativoTerrenoNormalZ(JNIEnv *,jclass,jlong o,jfloat x,jfloat z)` | Implementação JNI de `Nativo.terrenoNormalZ`: retorna o componente Z da normal do terreno em (x, z), ou 0 se não houver dados. |
| `jboolean nativoTerrenoEsHueco(JNIEnv *,jclass,jlong o,jfloat x,jfloat z)` | Implementação JNI de `Nativo.terrenoEsHueco`: retorna se a posição no mundo (x, z) cai em uma célula de buraco do terreno. |
| `jint nativoTerrenoObtenerCapaDominante(JNIEnv *,jclass,jlong o,jfloat x,jfloat z)` | Implementação JNI de `Nativo.terrenoObtenerCapaDominante`: retorna o índice da camada de textura dominante do terreno em (x, z), ou -1 se não houver dados. |
| `jboolean nativoSpriteFijarTextura(JNIEnv * env,jclass,jlong o,jstring ruta)` | Implementação JNI de `Nativo.spriteFijarTextura`: troca a textura do `SpriteRenderer` para o caminho fornecido; retorna `false` se o caminho for nulo ou se faltar o componente. |
| `jlongArray nativoObjetosPorEtiqueta(JNIEnv * env,jclass,jstring etiqueta)` | Implementação JNI de `Nativo.objetosPorEtiqueta`: retorna um array `long[]` com os handles de todos os objetos com essa tag (vazio se não houver ou se for nula). |
| `jlongArray nativoObjetosPorNombre(JNIEnv * env,jclass,jstring nombre)` | Implementação JNI de `Nativo.objetosPorNombre`: retorna um array `long[]` com os handles de todos os objetos com esse nome (vazio se não houver ou se for nulo). |
| `jfloat nativoDistanciaEntreObjetos(JNIEnv *,jclass,jlong a,jlong b)` | Implementação JNI de `Nativo.distanciaEntreObjetos`: retorna a distância euclidiana 3D entre as posições globais de dois objetos. |
| `jstring nativoInterfazNativaListarWidgets(JNIEnv * env,jclass,jlong interfaz)` | Implementação JNI de `Nativo.interfazNativaListarWidgets`: retorna os nomes dos elementos do `Canvas` separados por quebras de linha (vazio se não houver). |
| `jboolean nativoBotonMouseSostiene(JNIEnv *,jclass,jint boton)` | Implementação JNI de `Nativo.botonMouseSostiene`: retorna se o botão do mouse (0 esquerdo, 1 direito, 2 central) fica mantido pressionado. |
| `jboolean nativoBotonMousePresionado(JNIEnv *,jclass,jint boton)` | Implementação JNI de `Nativo.botonMousePresionado`: retorna se o botão do mouse foi pressionado neste frame. |
| `jboolean nativoBotonMouseSoltado(JNIEnv *,jclass,jint boton)` | Implementação JNI de `Nativo.botonMouseSoltado`: retorna se o botão do mouse foi solto neste frame. |
| `void nativoFijarCursorBloqueado(JNIEnv *,jclass,jboolean bloqueado)` | Implementação JNI de `Nativo.fijarCursorBloqueado`: bloqueia ou oculta o cursor para controle em primeira pessoa, ou o libera. |
| `jboolean nativoCursorBloqueado(JNIEnv *,jclass)` | Implementação JNI de `Nativo.cursorBloqueado`: retorna se o cursor fica bloqueado. |
| `jboolean nativoFijarCamaraActiva(JNIEnv *,jclass,jlong objetoCamara)` | Implementação JNI de `Nativo.fijarCamaraActiva`: troca a câmera ativa da cena para o objeto com `CameraComponent` fornecido; retorna se foi possível. |
| `jboolean nativoAccionActiva(JNIEnv * env,jclass,jstring nombre)` | Implementação JNI de `Nativo.accionActiva`: retorna se a ação de entrada nomeada fica ativa; `false` se o nome for nulo. |
| `jboolean nativoAccionPresionada(JNIEnv * env,jclass,jstring nombre)` | Implementação JNI de `Nativo.accionPresionada`: retorna se a ação de entrada nomeada foi ativada neste frame. |
| `jboolean nativoAccionSoltada(JNIEnv * env,jclass,jstring nombre)` | Implementação JNI de `Nativo.accionSoltada`: retorna se a ação de entrada nomeada foi solta neste frame. |
| `jfloat nativoAccionValor(JNIEnv * env,jclass,jstring nombre)` | Implementação JNI de `Nativo.accionValor`: retorna o valor analógico da ação de entrada nomeada, ou 0 se o nome for nulo. |
| `jfloatArray nativoAccionEje2D(JNIEnv * env,jclass,jstring nombre)` | Implementação JNI de `Nativo.accionEje2D`: retorna um array `float[2]` com os valores X e Y do eixo 2D da ação nomeada (0, 0 se o nome for nulo). |
| `jboolean nativoAccionDefinir(JNIEnv * env,jclass,jstring nombre,jint tipo)` | Implementação JNI de `Nativo.accionDefinir`: define a ação de entrada nomeada com o tipo fornecido (0 digital, 1 eixo 1D, 2 eixo 2D); retorna `false` se o nome for nulo ou se a operação falhar. |
| `jboolean nativoAccionAgregarBinding(JNIEnv * env,jclass,jstring nombre,jstring dispositivo,jstring codigo,jfloat escala,jint componente)` | Implementação JNI de `Nativo.accionAgregarBinding`: adiciona à ação um binding com dispositivo, código, escala e componente; retorna `false` se o nome ou o código forem nulos ou se a operação falhar. |
| `jboolean nativoAccionReemplazarBindings(JNIEnv * env,jclass,jstring nombre,jstring dispositivo,jstring codigo)` | Implementação JNI de `Nativo.accionReemplazarBindings`: substitui os bindings da ação por um com o dispositivo e o código fornecidos; retorna `false` se o nome ou o código forem nulos ou se a operação falhar. |
| `jstring nativoAccionUltimaTeclaPresionada(JNIEnv * env,jclass)` | Implementação JNI de `Nativo.accionUltimaTeclaPresionada`: retorna o nome da última tecla ou botão pressionado no frame, ou string vazia. |
| `jstring nativoAccionListarJson(JNIEnv * env,jclass)` | Implementação JNI de `Nativo.accionListarJson`: retorna o mapa de ações de entrada atual em JSON (`{}` se não houver). |
| `jboolean nativoAccionGuardarPerfil(JNIEnv * env,jclass,jstring rutaOpcional)` | Implementação JNI de `Nativo.accionGuardarPerfil`: salva em disco os bindings personalizados do jogador no caminho fornecido ou, se for nulo ou vazio, no caminho de perfil padrão; retorna se foi salvo. |
| `jboolean nativoAccionRestablecer(JNIEnv *,jclass)` | Implementação JNI de `Nativo.accionRestablecer`: restabelece os bindings aos valores padrão do projeto; retorna se foi possível. |
| `jlong nativoInterfazGraficaDeObjeto(JNIEnv * env,jclass,jstring nombreObjeto)` | Implementação JNI de `Nativo.interfazGraficaDeObjeto`: retorna o handle do componente `InterfazGrafica` do objeto nomeado, ou 0. |
| `jboolean nativoInterfazCapaActiva(JNIEnv * env,jclass,jlong ig,jstring idCapa)` | Implementação JNI de `Nativo.interfazCapaActiva`: retorna se a camada `idCapa` da `InterfazGrafica` fica ativa; `false` se o id for nulo. |
| `jboolean nativoInterfazCapaEstablecerActiva(JNIEnv * env,jclass,jlong ig,jstring idCapa,jboolean activa)` | Implementação JNI de `Nativo.interfazCapaEstablecerActiva`: ativa ou desativa a camada `idCapa` da `InterfazGrafica`; retorna `false` se o id for nulo ou se a camada não existir. |
| `jboolean nativoInterfazEstadoFijar(JNIEnv * env,jclass,jlong ig,jstring clave,jstring valorJson)` | Implementação JNI de `Nativo.interfazEstadoFijar`: define o literal JSON `valorJson` na chave `clave` do estado da `InterfazGrafica`; retorna `false` se algum argumento for nulo ou se a operação falhar. |
| `jstring nativoInterfazEstadoLeer(JNIEnv * env,jclass,jlong ig,jstring clave)` | Implementação JNI de `Nativo.interfazEstadoLeer`: retorna como texto JSON o valor da chave no estado da `InterfazGrafica`, ou string vazia. |
| `jboolean nativoInterfazCapaBotonPulsado(JNIEnv * env,jclass,jlong ig,jstring idCapa,jstring idWidget)` | Implementação JNI de `Nativo.interfazCapaBotonPulsado`: retorna se o botão `idWidget` da camada `idCapa` foi pressionado neste frame. |
| `jboolean nativoInterfazCapaBotonSostiene(JNIEnv * env,jclass,jlong ig,jstring idCapa,jstring idWidget)` | Implementação JNI de `Nativo.interfazCapaBotonSostiene`: retorna se o botão `idWidget` da camada `idCapa` fica mantido pressionado. |
| `jboolean nativoInterfazCapaBotonSobre(JNIEnv * env,jclass,jlong ig,jstring idCapa,jstring idWidget)` | Implementação JNI de `Nativo.interfazCapaBotonSobre`: retorna se o ponteiro se encontra sobre o botão `idWidget` da camada `idCapa`. |
| `jboolean nativoCargarEscena(JNIEnv * env,jclass,jstring nombre)` | Implementação JNI de `Nativo.cargarEscena`: solicita passar para a cena com esse nome ou id ao terminar o frame; retorna `false` se for nulo ou não existir. |
| `jstring nativoEscenaActual(JNIEnv * env,jclass)` | Implementação JNI de `Nativo.escenaActual`: retorna o nome da cena aberta, ou string vazia. |
| `jint nativoCantidadEscenas(JNIEnv *,jclass)` | Implementação JNI de `Nativo.cantidadEscenas`: retorna a quantidade de cenas do projeto. |
| `jstring nativoNombreEscena(JNIEnv * env,jclass,jint indice)` | Implementação JNI de `Nativo.nombreEscena`: retorna o nome da cena na posição fornecida, ou string vazia se ficar fora do intervalo. |
| `jfloat nativoLuzAmbiente(JNIEnv *,jclass,jint canal)` | Implementação JNI de `Nativo.luzAmbiente`: retorna o canal (0 R, 1 G, 2 B) da cor da luz ambiente. |
| `void nativoFijarLuzAmbiente(JNIEnv *,jclass,jfloat r,jfloat g,jfloat b)` | Implementação JNI de `Nativo.fijarLuzAmbiente`: atribui a cor da luz ambiente da cena. |
| `jboolean nativoNieblaActiva(JNIEnv *,jclass)` | Implementação JNI de `Nativo.nieblaActiva`: retorna se a neblina fica ativa. |
| `void nativoFijarNieblaActiva(JNIEnv *,jclass,jboolean activa)` | Implementação JNI de `Nativo.fijarNieblaActiva`: ativa ou desativa a neblina. |
| `jfloat nativoColorNiebla(JNIEnv *,jclass,jint canal)` | Implementação JNI de `Nativo.colorNiebla`: retorna o canal (0 R, 1 G, 2 B) da cor da neblina. |
| `void nativoFijarColorNiebla(JNIEnv *,jclass,jfloat r,jfloat g,jfloat b)` | Implementação JNI de `Nativo.fijarColorNiebla`: atribui a cor da neblina. |
| `jfloat nativoNieblaInicio(JNIEnv *,jclass)` | Implementação JNI de `Nativo.nieblaInicio`: retorna a distância até a câmera onde a neblina começa. |
| `jfloat nativoNieblaFin(JNIEnv *,jclass)` | Implementação JNI de `Nativo.nieblaFin`: retorna a distância até a câmera onde a neblina cobre a cena por completo. |
| `void nativoFijarDistanciaNiebla(JNIEnv *,jclass,jfloat inicio,jfloat fin)` | Implementação JNI de `Nativo.fijarDistanciaNiebla`: atribui as distâncias de início e fim da neblina. |
| `jint nativoTareaEnSegundoPlano(JNIEnv *,jclass,jobject trabajo,jobject alTerminar)` | Implementação JNI de `Nativo.tareaEnSegundoPlano`: enfileira o `Runnable` `trabajo` em uma thread de fundo e, se fornecido, `alTerminar` na thread principal ao finalizar; as referências Java são retidas até que a tarefa termine. Retorna o id da tarefa, ou 0 se `trabajo` for nulo. |
| `jint nativoTareaEnHiloPrincipal(JNIEnv *,jclass,jobject funcion)` | Implementação JNI de `Nativo.tareaEnHiloPrincipal`: enfileira o `Runnable` para ser executado na thread principal; retorna o id da tarefa, ou 0 se for nulo. |
| `jint nativoTareaDespues(JNIEnv *,jclass,jfloat segundos,jobject funcion)` | Implementação JNI de `Nativo.tareaDespues`: programa o `Runnable` para ser executado na thread principal após `segundos`; retorna o id da tarefa, ou 0 se for nulo. |
| `jboolean nativoTareaCancelar(JNIEnv *,jclass,jint id)` | Implementação JNI de `Nativo.tareaCancelar`: cancela a tarefa com esse id; retorna se existia. |
| `jboolean nativoTareaCancelada(JNIEnv *,jclass)` | Implementação JNI de `Nativo.tareaCancelada`: retorna se a tarefa em execução na thread atual foi cancelada. |
| `jboolean nativoEsHiloPrincipal(JNIEnv *,jclass)` | Implementação JNI de `Nativo.esHiloPrincipal`: retorna se a thread atual é a principal (ou `true` se a thread principal ainda não foi registrada). |
| `jboolean nativoRedIniciarServidor(JNIEnv *,jclass,jint puerto,jint maxJugadores,jstring clave,jint idJuego,jstring ipEscucha,jboolean jugadorLocal)` | Implementação JNI de `Nativo.redIniciarServidor`: inicia um servidor de rede com porta, máximo de jogadores, senha, id de jogo, IP de escuta e jogador local opcional; retorna `false` se não houver serviços ou se falhar. |
| `jboolean nativoRedConectar(JNIEnv *,jclass,jstring direccion,jint puerto,jstring clave,jstring datosEntrada,jint idJuego)` | Implementação JNI de `Nativo.redConectar`: inicia a conexão a um servidor com endereço, porta, senha, dados de entrada e id de jogo; o resultado chega por avisos. Retorna `false` se o endereço for nulo ou se não foi possível iniciar. |
| `void nativoRedDesconectar(JNIEnv *,jclass)` | Implementação JNI de `Nativo.redDesconectar`: fecha a conexão ou o servidor de rede. |
| `jboolean nativoRedExpulsar(JNIEnv *,jclass,jint jugador)` | Implementação JNI de `Nativo.redExpulsar`: expulsa o jogador indicado (apenas no servidor); retorna se foi possível. |
| `jint nativoRedEstado(JNIEnv *,jclass)` | Implementação JNI de `Nativo.redEstado`: retorna o estado da rede: 0 desconectado, 1 servidor, 2 conectando, 3 conectado. |
| `jint nativoRedMiId(JNIEnv *,jclass)` | Implementação JNI de `Nativo.redMiId`: retorna o id de jogador próprio (0 servidor, 1 a 16 cliente), ou -1 se desconectado. |
| `jintArray nativoRedJugadores(JNIEnv *,jclass)` | Implementação JNI de `Nativo.redJugadores`: retorna um array `int[]` com os ids dos jogadores conectados. |
| `jfloat nativoRedPing(JNIEnv *,jclass,jint jugador)` | Implementação JNI de `Nativo.redPing`: retorna o tempo de ida e volta em milissegundos com o jogador, ou -1 se for desconhecido. |
| `jfloat nativoRedPerdida(JNIEnv *,jclass,jint jugador)` | Implementação JNI de `Nativo.redPerdida`: retorna a fração de pacotes perdidos com o jogador (0 a 1). |
| `jint nativoRedUltimoMotivo(JNIEnv *,jclass)` | Implementação JNI de `Nativo.redUltimoMotivo`: retorna o código do motivo da última desconexão ou falha (0 nenhum). |
| `jboolean nativoRedEnviar(JNIEnv *,jclass,jint destino,jstring tipo,jbyteArray datos,jint canal)` | Implementação JNI de `Nativo.redEnviar`: envia ao destino uma mensagem do tipo fornecido com os bytes de `datos` pelo canal indicado (0 não confiável, 1 confiável, 2 em ordem); retorna `false` se o tipo for nulo ou se falhar. |
| `jint nativoRedSuscribir(JNIEnv *,jclass,jint aviso,jstring tipo,jobject oyente)` | Implementação JNI de `Nativo.redSuscribir`: registra o ouvinte Java para o aviso de rede e o tipo de mensagem fornecidos, retendo-o com uma referência global até cancelar a inscrição; retorna o id de inscrição, ou 0 se falhar. |
| `jboolean nativoRedDesuscribir(JNIEnv *,jclass,jint id)` | Implementação JNI de `Nativo.redDesuscribir`: cancela a inscrição de rede com esse id; retorna se existia. |
| `jboolean nativoCargarEscenaIndice(JNIEnv *,jclass,jint indice)` | Implementação JNI de `Nativo.cargarEscenaIndice`: solicita passar para a cena na posição fornecida da lista do projeto; retorna `false` se não existir ou se já houve uma solicitação no frame. |
| `jboolean nativoRecargarEscena(JNIEnv *,jclass)` | Implementação JNI de `Nativo.recargarEscena`: carrega novamente a cena aberta desde o início; retorna se foi possível solicitá-lo. |
| `jstring nativoEscenaActualId(JNIEnv *,jclass)` | Implementação JNI de `Nativo.escenaActualId`: retorna o id da cena aberta, ou string vazia. |
| `jint nativoEscenaActualIndice(JNIEnv *,jclass)` | Implementação JNI de `Nativo.escenaActualIndice`: retorna a posição da cena aberta na lista do projeto, ou -1. |
| `jboolean nativoExisteEscena(JNIEnv *,jclass,jstring nombreOId)` | Implementação JNI de `Nativo.existeEscena`: retorna se existe uma cena com esse nome ou id. |
| `jint nativoEscenaSuscribir(JNIEnv *,jclass,jint aviso,jobject oyente)` | Implementação JNI de `Nativo.escenaSuscribir`: registra o ouvinte Java para o aviso de troca de cena fornecido, retendo-o com uma referência global; retorna o id de inscrição, ou 0 se falhar. |
| `jboolean nativoEscenaDesuscribir(JNIEnv *,jclass,jint id)` | Implementação JNI de `Nativo.escenaDesuscribir`: cancela a inscrição de cena com esse id; retorna se existia. |
| `jboolean nativoRedCambiarEscenaParaTodos(JNIEnv *,jclass,jstring nombre)` | Implementação JNI de `Nativo.redCambiarEscenaParaTodos`: a partir do servidor, troca a cena de todos os jogadores; retorna `false` se não for servidor, se a cena não existir ou se houver uma troca em andamento. |
| `jboolean nativoPartidaFijarNumero(JNIEnv *,jclass,jstring clave,jdouble valor)` | Implementação JNI de `Nativo.partidaFijarNumero`: guarda um número nos dados da partida sob a chave; retorna `false` se a chave for nula ou se falhar. |
| `jboolean nativoPartidaFijarTexto(JNIEnv *,jclass,jstring clave,jstring valor)` | Implementação JNI de `Nativo.partidaFijarTexto`: guarda um texto nos dados da partida sob a chave; retorna `false` se algum argumento for nulo ou se falhar. |
| `jboolean nativoPartidaFijarLogico(JNIEnv *,jclass,jstring clave,jboolean valor)` | Implementação JNI de `Nativo.partidaFijarLogico`: guarda um valor lógico nos dados da partida sob a chave; retorna `false` se a chave for nula ou se falhar. |
| `jboolean nativoPartidaFijarJson(JNIEnv *,jclass,jstring clave,jstring json)` | Implementação JNI de `Nativo.partidaFijarJson`: guarda um valor JSON (lista ou objeto) nos dados da partida sob a chave; retorna `false` se algum argumento for nulo ou se o JSON não for válido. |
| `jint nativoPartidaTipo(JNIEnv *,jclass,jstring clave)` | Implementação JNI de `Nativo.partidaTipo`: retorna o tipo do dado da partida: 0 não existe, 1 número, 2 texto, 3 lógico, 4 JSON. |
| `jdouble nativoPartidaNumero(JNIEnv *,jclass,jstring clave,jdouble porDefecto)` | Implementação JNI de `Nativo.partidaNumero`: retorna o número guardado sob a chave, ou `porDefecto` se não existir ou for de outro tipo. |
| `jstring nativoPartidaTexto(JNIEnv *,jclass,jstring clave)` | Implementação JNI de `Nativo.partidaTexto`: retorna o texto guardado sob a chave, ou `null` se não existir ou for de outro tipo. |
| `jboolean nativoPartidaLogico(JNIEnv *,jclass,jstring clave,jboolean porDefecto)` | Implementação JNI de `Nativo.partidaLogico`: retorna o valor lógico guardado sob a chave, ou `porDefecto` se não existir ou for de outro tipo. |
| `jstring nativoPartidaJson(JNIEnv *,jclass,jstring clave)` | Implementação JNI de `Nativo.partidaJson`: retorna como texto o JSON guardado sob a chave, ou `null` se não existir ou for de outro tipo. |
| `jboolean nativoPartidaBorrar(JNIEnv *,jclass,jstring clave)` | Implementação JNI de `Nativo.partidaBorrar`: apaga a chave dos dados da partida; retorna se existia. |
| `void nativoPartidaLimpiar(JNIEnv *,jclass)` | Implementação JNI de `Nativo.partidaLimpiar`: apaga todos os dados da partida. |
| `jint nativoPartidaCantidad(JNIEnv *,jclass)` | Implementação JNI de `Nativo.partidaCantidad`: retorna a quantidade de chaves dos dados da partida. |
| `jstring nativoPartidaClave(JNIEnv *,jclass,jint indice)` | Implementação JNI de `Nativo.partidaClave`: retorna a chave na posição fornecida em ordem alfabética, ou `null` se ficar fora do intervalo. |
| `jboolean nativoPartidaGuardar(JNIEnv *,jclass,jstring ruta)` | Implementação JNI de `Nativo.partidaGuardar`: escreve todos os dados da partida em um arquivo JSON relativo à pasta de trabalho do jogo; retorna se foi salvo. |
| `jboolean nativoPartidaCargar(JNIEnv *,jclass,jstring ruta)` | Implementação JNI de `Nativo.partidaCargar`: substitui os dados da partida pelos do arquivo JSON indicado; se falhar, não altera nada e retorna `false`. |
| `jboolean nativoLlevarObjetoAEscena(JNIEnv *,jclass,jlong objeto)` | Implementação JNI de `Nativo.llevarObjetoAEscena`: marca o objeto e seus filhos para transferi-los para a cena de destino na próxima troca de cena; retorna `false` se o handle for 0 ou se a tabela de serviços não oferecer a função. |
| `jboolean nativoMantenerObjetoEntreEscenas(JNIEnv *,jclass,jlong objeto,jboolean mantener)` | Implementação JNI de `Nativo.mantenerObjetoEntreEscenas`: marca ou desmarca o objeto como persistente entre trocas de cena; retorna `false` se o handle for 0 ou se a tabela de serviços não oferecer a função. |
| `jboolean nativoEsObjetoPersistente(JNIEnv *,jclass,jlong objeto)` | Implementação JNI de `Nativo.esObjetoPersistente`: retorna se o objeto é marcado como persistente entre cenas. |
| `jlong nativoEventoSuscribir(JNIEnv * env,jclass,jstring nombreEvento,jlong filtroObjeto,jstring etiquetaA,jstring etiquetaB,jstring claveUnica,jobject oyente)` | Implementação JNI de `Nativo.eventoSuscribir`: registra o ouvinte Java para o evento nomeado com filtros opcionais por objeto, duas tags e chave única, retendo-o com uma referência global; retorna o id de inscrição, ou 0 se o nome ou o ouvinte forem nulos ou se falhar. |
| `jboolean nativoEventoDesuscribir(JNIEnv *,jclass,jlong id)` | Implementação JNI de `Nativo.eventoDesuscribir`: cancela a inscrição de evento com esse id; retorna se existia. |
| `jboolean nativoEventoPublicar(JNIEnv * env,jclass,jstring nombre,jstring datos,jlong emisor)` | Implementação JNI de `Nativo.eventoPublicar`: publica o evento nomeado com seu texto de dados e o objeto emissor; retorna `false` se o nome for nulo ou se falhar. |
| `jboolean nativoEventoEsDelMotor(JNIEnv * env,jclass,jstring nombre)` | Implementação JNI de `Nativo.eventoEsDelMotor`: retorna se o nome corresponde a um evento próprio do motor. |
| `jint nativoEventoCantidadSuscriptores(JNIEnv * env,jclass,jstring nombre)` | Implementação JNI de `Nativo.eventoCantidadSuscriptores`: retorna a quantidade de inscritos no evento nomeado. |
| `jboolean nativoObjetoValido(JNIEnv *,jclass,jlong objeto)` | Implementação JNI de `Nativo.objetoValido`: retorna se o handle corresponde a um objeto vivo na cena atual. |
| `jboolean nativoReproducirMusicaBucle(JNIEnv * env,jclass,jstring ruta,jfloat volumen,jfloat fundido,jboolean bucle)` | Implementação JNI de `Nativo.reproducirMusicaBucle`: reproduz a faixa com volume, fade e loop; retorna `false` se algum argumento obrigatório for nulo ou se a tabela de serviços não oferecer a função. |
| `jstring nativoMusicaActual(JNIEnv * env,jclass)` | Implementação JNI de `Nativo.musicaActual`: retorna o caminho da faixa de música atual, ou string vazia. |
| `jboolean nativoMusicaSonando(JNIEnv *,jclass)` | Implementação JNI de `Nativo.musicaSonando`: retorna se há música tocando. |
| `jboolean nativoFijarEfectoPantalla(JNIEnv *,jclass,jstring,jfloat,jfloat)` | Implementação JNI de `Nativo.fijarEfectoPantalla`: liga, aplica fade ou desliga o efeito de tela (caminho de um fragment do projeto) até a intensidade fornecida em `segundos`; retorna `false` se algum argumento obrigatório for nulo ou se a tabela de serviços não oferecer a função. |
| `jfloat nativoEfectoPantalla(JNIEnv *,jclass,jstring)` | Implementação JNI de `Nativo.efectoPantalla`: retorna a intensidade atual do efeito de tela (0 se desligado ou indisponível). |
| `jfloat nativoRaycastCapas(JNIEnv *,jclass,jfloat,jfloat,jfloat,jfloat,jfloat,jfloat,jfloat,jint)` | Implementação JNI de `Nativo.raycastCapas`: lança um raio a partir da origem na direção e no alcance fornecidos contra os corpos das camadas de `mascara`; retorna a distância até o impacto, ou -1 se não tocar nada ou se a função não estiver disponível. |
| `jint nativoMascaraDeCapa(JNIEnv *,jclass,jstring)` | Implementação JNI de `Nativo.mascaraDeCapa`: retorna o bit de máscara da camada física nomeada, ou 0 se não existir. |
| `jboolean nativoCuerpoDormido(JNIEnv *,jclass,jlong)` | Implementação JNI de `Nativo.cuerpoDormido`: retorna se o corpo rígido do objeto fica adormecido. |
| `jboolean nativoDespertarCuerpo(JNIEnv *,jclass,jlong)` | Implementação JNI de `Nativo.despertarCuerpo`: desperta o corpo rígido do objeto; retorna `false` se algum argumento obrigatório for nulo ou se a tabela de serviços não oferecer a função. |
| `jstring nativoCalidadPerfil(JNIEnv *,jclass)` | Implementação JNI de `Nativo.calidadPerfil`: retorna o perfil de qualidade vigente (`bajo`, `medio`, `alto` ou `personalizado`). |
| `jboolean nativoCalidadFijarPerfil(JNIEnv *,jclass,jstring)` | Implementação JNI de `Nativo.calidadFijarPerfil`: aplica um perfil de qualidade durante a partida, sem salvá-lo no projeto; retorna `false` se algum argumento obrigatório for nulo ou se a tabela de serviços não oferecer a função. |
| `jboolean nativoFijarParametroEfectoPantalla(JNIEnv *,jclass,jstring,jint,jfloat)` | Implementação JNI de `Nativo.fijarParametroEfectoPantalla`: atribui um dos quatro parâmetros (índice 0 a 3) do efeito de tela; retorna `false` se algum argumento obrigatório for nulo ou se a tabela de serviços não oferecer a função. |
| `void nativoQuitarEfectosPantalla(JNIEnv *,jclass)` | Implementação JNI de `Nativo.quitarEfectosPantalla`: desliga todos os efeitos de tela. |
| `jlong nativoObjetoActivoPorNombre(JNIEnv * env,jclass,jstring nombre)` | Implementação JNI de `Nativo.objetoActivoPorNombre`: retorna o handle do primeiro objeto ativo com esse nome, ou 0. |
| `jboolean nativoMantenerObjetoUnicoEntreEscenas(JNIEnv * env,jclass,jlong objeto,jstring clave)` | Implementação JNI de `Nativo.mantenerObjetoUnicoEntreEscenas`: mantém o objeto entre cenas como instância única identificada por `clave`; retorna `false` se algum argumento obrigatório for nulo ou se a tabela de serviços não oferecer a função. |
| `jstring nativoDirectorioGuardado(JNIEnv * env,jclass)` | Implementação JNI de `Nativo.directorioGuardado`: retorna a pasta de salvamento do usuário, ou string vazia. |
| `jboolean nativoPartidaGuardarEnUsuario(JNIEnv * env,jclass,jstring nombreArchivoRelativo)` | Implementação JNI de `Nativo.partidaGuardarEnUsuario`: salva os dados da partida em um arquivo relativo à pasta de salvamento do usuário; retorna `false` se algum argumento obrigatório for nulo ou se a tabela de serviços não oferecer a função. |
| `jboolean nativoPartidaCargarDeUsuario(JNIEnv * env,jclass,jstring nombreArchivoRelativo)` | Implementação JNI de `Nativo.partidaCargarDeUsuario`: carrega os dados da partida a partir de um arquivo da pasta de salvamento do usuário; retorna `false` se algum argumento obrigatório for nulo ou se a tabela de serviços não oferecer a função. |
| `jint nativoPartidaGuardarEnUsuarioAsincrono(JNIEnv * env,jclass,jstring nombreArchivoRelativo,jobject alTerminar)` | Implementação JNI de `Nativo.partidaGuardarEnUsuarioAsincrono`: salva os dados da partida na pasta do usuário em segundo plano e, se fornecido, invoca o ouvinte Java ao terminar; retorna o id da operação, ou 0 se não foi possível iniciá-la. |
| `jboolean nativoInterfazNativaAlgunBotonSostenido(JNIEnv *,jclass,jlong interfaz)` | Implementação JNI de `Nativo.interfazNativaAlgunBotonSostenido`: retorna se algum botão do `Canvas` fica mantido pressionado. |
| `jboolean nativoInterfazCapaAlgunBotonSostenido(JNIEnv * env,jclass,jlong ig,jstring idCapa)` | Implementação JNI de `Nativo.interfazCapaAlgunBotonSostenido`: retorna se algum botão da camada `idCapa` da `InterfazGrafica` fica mantido pressionado. |
| `jboolean nativoMantenerObjetoUnicoEntreEscenasOpciones(JNIEnv * env,jclass,jlong objeto,jstring clave,jboolean reemplazarCopiasPorNombre)` | Implementação JNI de `Nativo.mantenerObjetoUnicoEntreEscenasOpciones`: igual a `mantenerObjetoUnicoEntreEscenas`, com a opção de substituir as cópias com o mesmo nome; sem suporte para essa opção na tabela de serviços, só funciona com `false`. |
| `jboolean nativoPartidaGuardarEnUsuarioPorPrefijo(JNIEnv * env,jclass,jstring nombreArchivoRelativo,jstring prefijo)` | Implementação JNI de `Nativo.partidaGuardarEnUsuarioPorPrefijo`: salva na pasta do usuário apenas os dados da partida cujas chaves começam com `prefijo`; retorna `false` se algum argumento obrigatório for nulo ou se a tabela de serviços não oferecer a função. |
| `jint nativoPartidaGuardarEnUsuarioPorPrefijoAsincrono(JNIEnv * env,jclass,jstring nombreArchivoRelativo,jstring prefijo,jobject alTerminar)` | Implementação JNI de `Nativo.partidaGuardarEnUsuarioPorPrefijoAsincrono`: como `partidaGuardarEnUsuarioPorPrefijo`, em segundo plano e com ouvinte Java opcional ao terminar; retorna o id da operação, ou 0 se não foi possível iniciá-la. |
| `jboolean nativoPartidaCargarDeUsuarioOpciones(JNIEnv * env,jclass,jstring nombreArchivoRelativo,jboolean mezclar)` | Implementação JNI de `Nativo.partidaCargarDeUsuarioOpciones`: carrega os dados da partida a partir da pasta do usuário substituindo-os ou, com `mezclar`, combinando-os com os atuais; retorna `false` se algum argumento obrigatório for nulo ou se a tabela de serviços não oferecer a função. |
| `jlong nativoPartidaSuscribirCambio(JNIEnv * env,jclass,jstring claveOPrefijo,jboolean esPrefijo,jobject oyente)` | Implementação JNI de `Nativo.partidaSuscribirCambio`: registra um ouvinte Java que é invocado quando a chave fornecida ou qualquer chave com esse prefixo muda; retorna o id de inscrição, ou 0 se falhar. |
| `jboolean nativoPartidaDesuscribirCambio(JNIEnv *,jclass,jlong id)` | Implementação JNI de `Nativo.partidaDesuscribirCambio`: cancela a inscrição em alterações dos dados da partida; retorna `false` se o id não for positivo ou não existia. |
| `bool registrarNativos(const std::string & clasesDir,std::string & error)` | Registra com `RegisterNatives` todas as funções nativas da classe Java `Nativo`. Retorna `false` com a mensagem em `error` se a classe não estiver no classpath ou se o registro falhar. |
| `bool asegurarSdkJavaCompilado(std::string & clasesDirOut,std::string & sdkDirOut,std::string & error)` | Escreve os fontes do SDK Java embutido no cache da versão de runtime atual (esvaziando as classes se a versão mudou) e os compila com `javac` se faltar alguma classe. Retorna as pastas de classes e de fontes; retorna `false` com a mensagem em `error` se não houver `javac` ou se a compilação falhar. |
| `bool cargarClaseJvmEnComportamiento(const std::string & clasesDir,const std::string & nombreClase,const std::string & fuente,const std::string & mtimeFuente,const char * lenguaje,bool incluirPrivadosKotlin,ComportamientoCargado & salida,std::string & error)` | Inicia a JVM se necessário, registra os nativos, carrega a classe com um carregador próprio (em cache por pasta, classe e data do fonte), resolve seus callbacks, instancia-a e reflete seus campos serializáveis em `salida`. Retorna `false` com a mensagem em `error` se algum passo falhar ou se faltarem os métodos obrigatórios. |

### [`Behaviour/Backends/BackendJavaNativosEscenas.cpp`](../../FunshiEngineGL/src/Behaviour/Backends/BackendJavaNativosEscenas.cpp)

#### Funções livres e internas

| Função | Descrição |
|---|---|
| `const MotorScript::ScriptServices * srv()` | Retorna a tabela de serviços de scripts se ela oferecer pelo menos a versão 22, ou `nullptr`. |
| `JNIEnv * envPrincipal()` | Retorna o `JNIEnv` da thread atual se ela já estiver anexada à JVM, ou `nullptr`. |
| `std::u16string aUtf16(const char * s)` | Converte uma string UTF-8 em UTF-16, substituindo as sequências inválidas por U+FFFD. |
| `jstring nuevaCadena(JNIEnv * env,const char * s)` | Cria uma string Java a partir de texto UTF-8 convertido em UTF-16, admitindo caracteres fora do plano básico. |
| `std::string leerTexto(JNIEnv * env,jstring s)` | Retorna o conteúdo da string Java como UTF-8, combinando pares substitutos e substituindo os avulsos por U+FFFD; retorna vazia se `env` ou `s` forem nulos. |
| `jstring textoONulo(JNIEnv * env,const char * s)` | Retorna uma string Java com `s`, ou `null` se `s` for nulo. |
| `void llamarOyenteEscena(void * datos,const MotorScript::AvisoEscenaScript * a)` | Invoca `aviso(String, String)` do ouvinte Java com a cena e a outra cena do aviso; se o ouvinte lançar uma exceção, descreve-a em `std::cerr` e a limpa. |
| `void soltarOyenteEscena(void * datos)` | Libera a referência global JNI do ouvinte de cena. |
| `jboolean jb(bool v)` | Converte um `bool` em `JNI_TRUE` ou `JNI_FALSE`. |
| `void llamarAlGuardarJava(void * datos,bool ok)` | Invoca `listo(boolean)` do callback Java com o resultado do salvamento; se lançar uma exceção, descreve-a em `std::cerr` e a limpa. |
| `void soltarAlGuardarJava(void * datos)` | Libera a referência global JNI do callback Java de salvamento ou de alteração de dados. |
| `void llamarAlCambiarDatoJava(void * datos,const char * clave)` | Invoca `cambio(String)` do ouvinte Java com a chave de dados da partida que mudou; se lançar uma exceção, descreve-a em `std::cerr` e a limpa. |

### [`Behaviour/Backends/BackendJavaNativosEventos.cpp`](../../FunshiEngineGL/src/Behaviour/Backends/BackendJavaNativosEventos.cpp)

#### Funções livres e internas

| Função | Descrição |
|---|---|
| `const MotorScript::ScriptServices * srv()` | Retorna a tabela `ScriptServices` do motor se ela existir e sua versão for 24 ou maior; caso contrário, `nullptr`. |
| `JNIEnv * envPrincipal()` | Retorna o `JNIEnv` da thread atual se a JVM tiver sido criada e a thread estiver anexada a ela; caso contrário, retorna `nullptr`. |
| `std::u16string aUtf16(const char * s)` | Converte uma string UTF-8 terminada em nulo em UTF-16, com pares substitutos para os pontos fora do plano básico; as sequências inválidas são substituídas por U+FFFD. Com `nullptr`, retorna uma string vazia. |
| `jstring nuevaCadena(JNIEnv * env,const char * s)` | Cria um `jstring` do Java a partir de uma string UTF-8, convertendo-a antes em UTF-16 com `aUtf16`. |
| `std::string leerTexto(JNIEnv * env,jstring s)` | Converte um `jstring` do Java (UTF-16) em `std::string` em UTF-8, unindo os pares substitutos e substituindo os substitutos avulsos por U+FFFD. Retorna uma string vazia se `env` ou `s` forem nulos. |
| `jlong aHandle(const void * ptr)` | Converte um ponteiro do motor no handle `long` que o Java recebe. |
| `void llamarOyenteEvento(void * datos,const MotorScript::EventoScriptC * ev)` | Invoca `aviso` do ouvinte Java com todos os dados do evento: nome, origem, dados, emissor e, para colisões, objetos, colliders, IDs, nomes, tags, ponto, normal, impulso e se é sensor. Usa um quadro local JNI e descreve e limpa qualquer exceção. |
| `void soltarOyenteEvento(void * datos)` | Libera a referência global JNI do ouvinte de eventos. |
| `jboolean jb(bool v)` | Converte um `bool` de C++ em `jboolean` (`JNI_TRUE` ou `JNI_FALSE`). |

### [`Behaviour/Backends/BackendJavaNativosRed.cpp`](../../FunshiEngineGL/src/Behaviour/Backends/BackendJavaNativosRed.cpp)

#### Funções livres e internas

| Função | Descrição |
|---|---|
| `const MotorScript::ScriptServices * srv()` | Retorna a tabela `ScriptServices` do motor se ela existir e sua versão for 21 ou maior; caso contrário, `nullptr`. |
| `JNIEnv * envPrincipal()` | Retorna o `JNIEnv` da thread atual se a JVM tiver sido criada e a thread estiver anexada a ela; caso contrário, retorna `nullptr`. |
| `std::string cadena(JNIEnv * env,jstring s)` | Retorna o conteúdo UTF-8 da string Java, ou vazia se for nula. |
| `void llamarOyente(void * datos,MotorScript::AvisoRedScript * a)` | Invoca `aviso(int, int, byte[], String)` do ouvinte Java com o jogador, o motivo, os bytes da mensagem (apenas em avisos de mensagem) e o texto; no aviso de solicitação de entrada, guarda no aviso se o ouvinte a aceita. Descreve e limpa qualquer exceção. |
| `void soltarOyente(void * datos)` | Libera a referência global JNI do ouvinte de rede. |

### [`Behaviour/Backends/BackendJavaNativosTareas.cpp`](../../FunshiEngineGL/src/Behaviour/Backends/BackendJavaNativosTareas.cpp)

#### `struct (anônimo)::RunnablesTarea`

Par de referências globais JNI aos `Runnable` de uma tarefa: o trabalho principal e o que é executado ao terminar.

#### Funções livres e internas

| Função | Descrição |
|---|---|
| `JNIEnv * envDeEsteHilo()` | Retorna o `JNIEnv` da thread atual, anexando-a à JVM como thread daemon se ainda não estiver; retorna `nullptr` se não houver JVM ou falhar. |
| `void correr(jobject runnable)` | Invoca `run()` do `Runnable` Java na thread atual; se lançar uma exceção, descreve-a em `std::cerr` e a limpa. |
| `std::shared_ptr<RunnablesTarea> guardar(JNIEnv * env,jobject a,jobject b)` | Cria um `RunnablesTarea` compartilhado com referências globais aos `Runnable` não nulos. |
| `TareasScript::Funcion liberador(std::shared_ptr<RunnablesTarea> r)` | Retorna uma função que libera as referências globais do `RunnablesTarea` a partir da thread em que é executada. |

### [`Behaviour/Backends/BackendKotlin.h`](../../FunshiEngineGL/src/Behaviour/Backends/BackendKotlin.h)

#### `class BackendKotlin`

Backend de scripts Kotlin: compila o `.kt` com `kotlinc` contra o SDK Java e o SDK Kotlin embutidos e delega a um `BackendJava` interno o carregamento na JVM, os callbacks e a reflexão de campos (incluindo os privados do Kotlin).

| Função | Descrição |
|---|---|
| `const char * lenguaje() const override` | Retorna `kotlin`. |
| `bool compilarYCargar(const std::string & fuente,const std::string & nombreClase,ComportamientoCargado & salida,std::string & error) override` | Usa a classe pré-compilada do manifesto, se existir; caso contrário, garante os SDKs compilados, recompila o código-fonte com `kotlinc` quando falta a classe compilada ou sua data é anterior à do código-fonte e carrega a classe na JVM. Retorna `false` com a mensagem em `error` se faltar o código-fonte ou `kotlinc`, se a compilação falhar ou se o carregamento falhar. |
| `void descargar(ComportamientoCargado & comportamiento) override` | Delega para `BackendJava::descargar` sem objeto dono. |
| `void descargar(ComportamientoCargado & comportamiento,GameObject * owner) override` | Delega para `BackendJava::descargar`, que invoca `detener` se houver dono e libera a instância. |
| `void llamarInicio(ComportamientoCargado & comportamiento,GameObject * owner) override` | Delega para `BackendJava::llamarInicio`. |
| `void llamarActivar(ComportamientoCargado & comportamiento,GameObject * owner) override` | Delega para `BackendJava::llamarActivar`. |
| `void llamarDesactivar(ComportamientoCargado & comportamiento,GameObject * owner) override` | Delega para `BackendJava::llamarDesactivar`. |
| `void llamarActualizar(ComportamientoCargado & comportamiento,GameObject * owner,float deltaTime) override` | Delega para `BackendJava::llamarActualizar`. |
| `void llamarDetener(ComportamientoCargado & comportamiento,GameObject * owner) override` | Delega para `BackendJava::llamarDetener`. |
| `void llamarContacto(ComportamientoCargado & comportamiento,GameObject * owner,Collider * propio,Collider * otro,TipoContacto tipo) override` | Delega para `BackendJava::llamarContacto`. |
| `void inyectar(ComportamientoCargado & comportamiento,const std::vector<ReflejoScripts::ValorCampo> & valores) override` | Delega para `BackendJava::inyectar`. |
| `std::vector<ReflejoScripts::ValorCampo> extraer(ComportamientoCargado & comportamiento) override` | Delega para `BackendJava::extraer`. |
| `static std::string kotlincRuta()` | Retorna o caminho de `kotlinc` detectado por `ResolucionKotlin` a partir do diretório do executável. |
| `static std::string kotlinStdlibRuta()` | Retorna o caminho de `kotlin-stdlib.jar` detectado por `ResolucionKotlin`. |
| `static bool disponible()` | Retorna se o caminho de `kotlinc` detectado corresponde a um compilador executável. |
| `static bool asegurarSdkKotlinCompilado(std::string & clasesDirOut,std::string & error)` | Garante o SDK Java compilado, escreve `FunshiSdk.kt` na pasta do SDK e o compila com `kotlinc` se suas classes faltarem ou estiverem desatualizadas. Retorna a pasta de classes em `clasesDirOut`, ou `false` com a mensagem em `error`. |

### [`Behaviour/Backends/BackendKotlin.cpp`](../../FunshiEngineGL/src/Behaviour/Backends/BackendKotlin.cpp)

#### Funções livres e internas

| Função | Descrição |
|---|---|
| `std::string leerTextoArchivo(const std::string & ruta)` | Retorna o conteúdo completo do arquivo, ou uma string vazia se não for possível abri-lo. |
| `void escribirArchivoSiCambia(const std::string & ruta,const std::string & contenido)` | Escreve `contenido` em `ruta`, criando as pastas necessárias, somente se o arquivo não existir ou seu conteúdo for diferente. |
| `std::string mtimeArchivo(const std::string & ruta)` | Retorna como texto a data da última modificação do arquivo, ou uma string vazia se não for possível lê-la. |

### [`Behaviour/Backends/BackendRust.h`](../../FunshiEngineGL/src/Behaviour/Backends/BackendRust.h)

#### `class BackendRust`

Backend de scripts Rust: compila o `.rs` com `rustc` em uma biblioteca dinâmica `cdylib` vinculada ao SDK `funshi_sdk` embutido, carrega-a e usa as funções `funshi_rs_*` exportadas para criar a instância, invocar seus callbacks e ler e injetar campos serializáveis por meio de JSON.

| Função | Descrição |
|---|---|
| `const char * lenguaje() const override` | Retorna `rust`. |
| `bool compilarYCargar(const std::string & fuente,const std::string & nombreClase,ComportamientoCargado & salida,std::string & error) override` | Usa a biblioteca pré-compilada do manifesto ou compila o SDK e o script com `rustc` no cache por versão de runtime, carrega-a, verifica os símbolos obrigatórios e a versão da ABI, cria a instância com as tabelas de API e serviços e reflete seus campos a partir de JSON. Retorna `false` com a mensagem em `error` se alguma etapa falhar. |
| `void descargar(ComportamientoCargado & comportamiento) override` | Descarrega o comportamento sem objeto dono, ou seja, sem invocar `detener`. |
| `void descargar(ComportamientoCargado & comportamiento,GameObject * owner) override` | Se houver dono, invoca `funshi_rs_detener`, destrói a instância com `funshi_rs_destruir`, fecha a biblioteca e reinicia `comportamiento`. |
| `void llamarInicio(ComportamientoCargado & comportamiento,GameObject * owner) override` | Invoca `funshi_rs_iniciar` da instância se o comportamento for válido e não tiver falhado. |
| `void llamarActivar(ComportamientoCargado & comportamiento,GameObject * owner) override` | Invoca `funshi_rs_activar` se a biblioteca o exportar. |
| `void llamarDesactivar(ComportamientoCargado & comportamiento,GameObject * owner) override` | Invoca `funshi_rs_desactivar` se a biblioteca o exportar. |
| `void llamarActualizar(ComportamientoCargado & comportamiento,GameObject * owner,float deltaTime) override` | Invoca `funshi_rs_actualizar` com `deltaTime`. |
| `void llamarDetener(ComportamientoCargado & comportamiento,GameObject * owner) override` | Invoca `funshi_rs_detener` se a biblioteca o exportar. |
| `void llamarContacto(ComportamientoCargado & comportamiento,GameObject * owner,Collider * propio,Collider * otro,TipoContacto tipo) override` | Invoca `funshi_rs_contacto` com ambos os colliders e o tipo de contato como inteiro, se a biblioteca o exportar. |
| `void inyectar(ComportamientoCargado & comportamiento,const std::vector<ReflejoScripts::ValorCampo> & valores) override` | Serializa os valores como linhas `nombre=valor` e os passa para `funshi_rs_inyectar_json` da instância; não faz nada se a biblioteca não exportar essa função. |
| `std::vector<ReflejoScripts::ValorCampo> extraer(ComportamientoCargado & comportamiento) override` | Obtém de `funshi_rs_campos_json` o array JSON de campos (nome, tipo e valor) e retorna seus valores; retorna uma lista vazia se não houver função ou o JSON não for válido. |
| `static std::string rustcRuta()` | Retorna o caminho do `rustc` detectado por `ResolucionRust`. |
| `static std::string cargoRuta()` | Retorna o caminho do `cargo` detectado por `ResolucionRust`. |
| `static std::string cacheDir()` | Retorna a pasta de cache dos scripts Rust: `funshi_scripts/rust` dentro de `TEMP` no Windows ou de `TMPDIR` (ou `/tmp`) nos demais. |
| `static bool disponible()` | Retorna se o caminho de `rustc` detectado corresponde a um compilador executável. |

### [`Behaviour/Backends/BackendRust.cpp`](../../FunshiEngineGL/src/Behaviour/Backends/BackendRust.cpp)

#### `struct (anônimo)::DatosRust`

Estado privado de `BackendRust` para um comportamento carregado: ponteiros para as funções `funshi_rs_*` de destruição, ciclo de vida, contato e campos JSON da biblioteca.

#### Funções livres e internas

| Função | Descrição |
|---|---|
| `std::string leerTexto(const std::string & ruta)` | Retorna o conteúdo completo do arquivo, ou uma string vazia se não for possível abri-lo. |
| `void escribirSiCambia(const std::string & ruta,const std::string & contenido)` | Escreve `contenido` em `ruta` criando as pastas necessárias, a menos que o arquivo já exista com esse mesmo conteúdo; assim sua data de modificação não muda sem necessidade. |
| `std::string mtimeDe(const std::string & ruta)` | Retorna a data da última modificação de `ruta` como texto (contagem do relógio do sistema de arquivos), ou uma string vazia se não for possível lê-la. |
| `std::string extensionBiblioteca()` | Retorna a extensão de biblioteca dinâmica da plataforma: `.dll`, `.dylib` ou `.so`. |
| `std::string sanitizarNombreCrate(const std::string & nombre)` | Retorna um nome de crate válido substituindo por `_` os caracteres não alfanuméricos e antepondo `script_` se ficar vazio ou começar com dígito. |
| `ReflejoScripts::TagTipo tagDesdeTexto(const std::string & tipo)` | Retorna a etiqueta de tipo de campo para o nome de tipo do JSON (`int`, `float`, `double`, `bool`); qualquer outro é tratado como `Texto`. |

### [`Behaviour/Backends/BackendScript.h`](../../FunshiEngineGL/src/Behaviour/Backends/BackendScript.h)

#### `struct OpcionesCompilacionScript`

Opções de uma compilação de script: `estricto` (warnings como erros), `capturarWarnings` (retornar os warnings do compilador), `forzar` (ignorar o artefato em cache) e `reusadoCacheOut`, ponteiro opcional onde o backend indica se reutilizou um artefato existente.

#### `class BackendScript`

Interface de um backend de linguagem de script: compila um fonte em um artefato, carrega-o, instancia o comportamento em um `ComportamientoCargado`, executa seus callbacks de ciclo de vida e de contato e injeta ou extrai os campos serializáveis. É implementada por `BackendCpp` (biblioteca compartilhada), `BackendJava` (JVM embutida via JNI), `BackendKotlin` e `BackendRust`.

| Função | Descrição |
|---|---|
| `virtual ~BackendScript() = default` | Destrutor virtual padrão. |
| `virtual const char * lenguaje() const = 0` | Método virtual puro: retorna o identificador da linguagem do backend (por exemplo `cpp` ou `java`). |
| `virtual bool compilarYCargar(const std::string & fuente,const std::string & nombreClase,ComportamientoCargado & salida,std::string & error) = 0` | Método virtual puro: compila `fuente`, carrega o artefato e instancia a classe `nombreClase` em `salida`. Retorna `false` e deixa a mensagem em `error` se alguma etapa falhar. |
| `virtual bool compilarYCargarConOpciones(const std::string & fuente,const std::string & nombreClase,ComportamientoCargado & salida,std::string & error,const OpcionesCompilacionScript & opciones,std::string * warningsOut=nullptr)` | Variante com `OpcionesCompilacionScript` e saída opcional de warnings; a implementação padrão ignora as opções, esvazia `warningsOut` e delega para `compilarYCargar`. |
| `virtual bool tieneArtefactoVigente(const std::string & fuente,const std::string & nombreClase) const` | Indica, sem invocar o compilador, se existe um artefato pré-compilado ou em cache vigente para o código-fonte; a implementação padrão retorna `false`. |
| `virtual void descargar(ComportamientoCargado & comportamiento) = 0` | Método virtual puro: libera a instância e o artefato do comportamento e o deixa inválido. |
| `virtual void descargar(ComportamientoCargado & comportamiento,GameObject * owner) = 0` | Método virtual puro: igual a `descargar`, mas com o objeto dono para que a implementação possa invocar antes o callback de parada. |
| `virtual void llamarInicio(ComportamientoCargado & comportamiento,GameObject * owner) = 0` | Método virtual puro: invoca o callback de início do comportamento sobre `owner`. |
| `virtual void llamarActivar(ComportamientoCargado & comportamiento,GameObject * owner)` | Invoca o callback de ativação do comportamento; a implementação padrão não faz nada. |
| `virtual void llamarDesactivar(ComportamientoCargado & comportamiento,GameObject * owner)` | Invoca o callback de desativação do comportamento; a implementação padrão não faz nada. |
| `virtual void llamarActualizar(ComportamientoCargado & comportamiento,GameObject * owner,float deltaTime) = 0` | Método virtual puro: invoca o callback de atualização por frame com `deltaTime` em segundos. |
| `virtual void llamarDetener(ComportamientoCargado & comportamiento,GameObject * owner) = 0` | Método virtual puro: invoca o callback de parada do comportamento. |
| `virtual void llamarContacto(ComportamientoCargado &,GameObject *,Collider *,Collider *,TipoContacto)` | Invoca o callback de contato físico (início, persistência ou fim) entre o collider próprio e o outro; a implementação padrão não faz nada. |
| `virtual void inyectar(ComportamientoCargado & comportamiento,const std::vector<ReflejoScripts::ValorCampo> & valores)` | Escreve na instância os valores dos campos serializáveis emparelhando-os por nome; a implementação padrão usa `inyectarCampos`, válida para instâncias com memória C++ contígua. |
| `virtual std::vector<ReflejoScripts::ValorCampo> extraer(ComportamientoCargado & comportamiento)` | Retorna os valores atuais dos campos serializáveis da instância; a implementação padrão usa `extraerCampos`. |

### [`Behaviour/Backends/CacheArtefactosCpp.h`](../../FunshiEngineGL/src/Behaviour/Backends/CacheArtefactosCpp.h)

#### `struct CacheArtefactosCpp::EstadoRegistro`

Estado global do cache de artefatos C++ protegido por um mutex: um mutex de compilação por caminho de artefato, a quantidade de carregamentos ativos por artefato, o último artefato de cada hash base e o hash base de cada artefato.

#### `struct CacheArtefactosCpp::MemoHuellas`

Memo de impressões digitais de versão por sessão de carregamento, protegido por um mutex: a quantidade de sessões abertas, uma geração que muda ao abrir a primeira sessão e ao fechar a última, e as impressões digitais já calculadas por fonte e diretórios de include.

#### `class CacheArtefactosCpp::SesionHuellas`

Guarda RAII que abre uma sessão do memo de impressões digitais ao ser construída e a fecha ao ser destruída; as sessões podem ser aninhadas.

| Função | Descrição |
|---|---|
| `SesionHuellas()` | Construtor: abre uma sessão com `abrirSesionHuellas`. |
| `~SesionHuellas()` | Destrutor: fecha a sessão com `cerrarSesionHuellas`. |
| `SesionHuellas(const SesionHuellas &) = delete` | Construtor de cópia excluído: `SesionHuellas` não pode ser copiado. |
| `SesionHuellas & operator =(const SesionHuellas &) = delete` | Operador de atribuição por cópia excluído: `SesionHuellas` não pode ser copiado. |

#### Funções livres e internas

| Função | Descrição |
|---|---|
| `inline std::uint64_t fnv1a64(const void * datos,std::size_t bytes,std::uint64_t semilla=14695981039346656037ULL)` | Retorna o hash FNV-1a de 64 bits de `bytes` bytes de `datos`, partindo de `semilla` para encadear hashes. |
| `inline std::uint64_t fnv1a64Texto(const std::string & texto,std::uint64_t semilla=14695981039346656037ULL)` | Retorna o hash FNV-1a de 64 bits do conteúdo de `texto`, partindo de `semilla`. |
| `inline std::string hex64(std::uint64_t valor)` | Retorna `valor` como 16 dígitos hexadecimais com zeros à esquerda. |
| `inline bool extraerIncludeDeLinea(const std::string & linea,std::string & rutaOut,bool & esComillasOut)` | Se a linha for uma diretiva `#include` com aspas ou colchetes angulares, escreve o caminho incluído em `rutaOut`, indica em `esComillasOut` se usa aspas e retorna `true`; caso contrário retorna `false`. |
| `inline void acumularHuellaArchivoRec(const std::filesystem::path & archivo,const std::vector<std::string> & dirsInclude,std::unordered_set<std::string> & visitados,std::uint64_t & h,int profundidad)` | Acumula em `h` o tamanho e o conteúdo do arquivo e, recursivamente, os de cada include que se resolve em sua pasta (apenas aspas) ou em `dirsInclude`. Visita cada arquivo uma vez e se limita a 32 níveis e 256 arquivos. |
| `inline std::string huellaVersionFuente(const std::string & fuente,const std::vector<std::string> & dirsInclude={})` | Retorna em hexadecimal uma impressão digital do fonte e de todos os includes que podem ser resolvidos a partir dele, de modo que mude se qualquer um desses arquivos mudar. |
| `inline MemoHuellas & memoHuellas()` | Retorna a instância única (estática) do `MemoHuellas`. |
| `inline void abrirSesionHuellas()` | Abre uma sessão do memo; ao abrir a primeira, esvazia o memo e muda a geração. |
| `inline void cerrarSesionHuellas()` | Fecha uma sessão do memo; ao fechar a última, esvazia o memo e muda a geração, de modo que o carregamento seguinte volta a ler os arquivos. |
| `inline std::string huellaVersionFuenteMemo(const std::string & fuente,const std::vector<std::string> & dirsInclude={})` | Igual a `huellaVersionFuente`, mas com uma sessão aberta calcula a impressão digital de cada fonte e diretórios de include uma única vez e a reutiliza até que a última sessão seja fechada; sem sessão, calcula-a sempre. O cálculo é feito sem o mutex bloqueado. |
| `inline EstadoRegistro & registro()` | Retorna a instância única (estática) do `EstadoRegistro`. |
| `inline std::shared_ptr<std::mutex> lockCompilacion(const std::string & artefactoPath)` | Retorna o mutex compartilhado associado ao caminho do artefato, criando-o se não existir, para serializar a compilação de um mesmo artefato entre threads. |
| `inline void registrarCarga(const std::string & hashBase,const std::string & artefactoPath,const std::string & dirCache)` | Contabiliza uma carga ativa do artefato, registra-o como o último de seu hash base e apaga da pasta de cache os demais artefatos desse hash base que não estejam carregados. |
| `inline void registrarDescarga(const std::string & artefactoPath)` | Desconta uma carga ativa do artefato e, se não restar nenhuma e existir um artefato mais novo para o mesmo hash base, apaga do disco o artefato e seus arquivos `.strict_ok` e `.warnings`. |
| `inline std::uint64_t siguienteIdTemporal()` | Retorna um identificador crescente e thread-safe para nomear pastas temporárias de compilação. |

### [`Behaviour/Backends/ComandoCompilacionCpp.h`](../../FunshiEngineGL/src/Behaviour/Backends/ComandoCompilacionCpp.h)

#### `enum CompilacionCpp::Familia`

Família de compilador C++ que define a sintaxe das flags: `Msvc` (`cl`, `clang-cl`) ou `Gcc` (`g++`, `gcc`, `clang++`, `clang` e variantes com versão).

#### `struct CompilacionCpp::DatosComando`

Dados para montar a linha de compilação de um script C++: compilador, nome da classe, fonte, pasta de cabeçalhos do motor, pasta de objetos (somente MSVC), artefato de saída e se os warnings são habilitados ou tratados como erros.

#### Funções livres e internas

| Função | Descrição |
|---|---|
| `inline std::string sinComillas(const std::string & valor)` | Retorna `valor` sem as aspas duplas que o envolvem, se as tiver. |
| `inline std::string runtimeFlag()` | Retorna a flag de runtime do MSVC definida em compilação (`FUNSHI_CXX_RUNTIME_FLAG`), sem aspas. |
| `inline std::string nombreEjecutable(const std::string & ruta)` | Retorna o nome do executável do caminho, sem pasta nem extensão e em minúsculas. |
| `inline Familia familiaDe(const std::string & compiladorRuta)` | Retorna a família do compilador de acordo com o nome do executável; se não o reconhecer, usa `Msvc` no Windows e `Gcc` nos demais. |
| `inline Familia familiaCompilador()` | Retorna a família do compilador fixado na compilação (`FUNSHI_CXX_COMPILER`). |
| `inline std::string flagsFamilia(Familia familia,const std::string & nombreClase)` | Retorna as flags para compilar um script como biblioteca compartilhada em C++17 com otimização e a macro `FUNSHI_NOMBRE_CLASE`: no MSVC inclui o runtime e exporta `FUNSHI_CREAR_COMPORTAMIENTO`; no GCC usa `-shared -fPIC` e, no Linux, `-fno-gnu-unique`. |
| `inline std::string flagsCompilador(const std::string & nombreClase)` | Retorna as flags de `flagsFamilia` para a família do compilador fixado na compilação. |
| `inline std::vector<std::string> argumentosCompilacion(const DatosComando & datos)` | Retorna os argumentos do processo de compilação, sem shell nem aspas: compilador, flags da família, include dos cabeçalhos do motor, flags de warnings (`/W4`/`/WX` ou `-Wall -Wextra`/`-Werror`), o fonte e a saída (`/Fo` e `/Fe` no MSVC, `-o` no GCC). |

### [`Behaviour/Backends/ComandoCompilacionVcvars.h`](../../FunshiEngineGL/src/Behaviour/Backends/ComandoCompilacionVcvars.h)

#### Funções livres e internas

| Função | Descrição |
|---|---|
| `inline std::string vcvars64Ruta(const std::string & compiladorRuta)` | Se o compilador for da família MSVC, busca `Auxiliary/Build/vcvars64.bat` subindo a partir da pasta do compilador e retorna seu caminho; retorna uma string vazia se não o encontrar ou se o compilador não for MSVC. |
| `inline std::string elegirCompilador(const std::string & overrideEntorno,const std::string & horneado,bool hayToolsetEnMaquina)` | Escolhe o compilador de scripts: o da variável de ambiente, se estiver definido, o fixado na compilação, se existir na máquina, `cl` se houver um toolset do Visual Studio ou, em último caso, `g++`. |
| `inline std::vector<std::string> raicesVisualStudio()` | Retorna as pastas onde buscar o Visual Studio: `VSINSTALLDIR` e `VCToolsInstallDir` se estiverem definidas e, no Windows, as pastas de instalação habituais em `Program Files`. |
| `inline std::string vcvars64EnRaices(const std::vector<std::string> & raices)` | Busca `VC/Auxiliary/Build/vcvars64.bat` nas subpastas de ano e edição de cada raiz e retorna o primeiro caminho encontrado, ou uma string vazia. |
| `inline std::string comandoEntornoVcvars(const std::string & vcvarsRuta)` | Retorna os argumentos de `cmd` que executam `vcvarsRuta` e depois `set`, com saída Unicode, para capturar o ambiente resultante. |
| `inline std::wstring bloqueDesdeSet(const std::wstring & salida)` | Converte a saída de `set` em um bloco de ambiente do Windows (`NOMBRE=valor` separados por `\0` e terminado em `\0` duplo), ignorando linhas sem nome válido; retorna vazio se houver menos de três variáveis. |
| `inline std::wstring entornoVcvars(const std::string & vcvarsRuta)` | Executa `vcvarsRuta` no `cmd`, lê a saída UTF-16 de `set` a partir de um arquivo temporário e retorna o bloco de ambiente resultante. Mantém em cache, protegido por um mutex, o resultado do último caminho; retorna vazio se o caminho for vazio ou falhar. |
| `inline bool tieneFlag(const std::string & flags,const std::string & flag)` | Retorna se `flag` aparece em `flags` como palavra completa separada por espaços. |

### [`Behaviour/Backends/ResolucionJdk.h`](../../FunshiEngineGL/src/Behaviour/Backends/ResolucionJdk.h)

#### `struct ResolucionJdk::Herramientas`

Ferramentas do JDK resolvidas: caminho da biblioteca da JVM, caminho do `javac` e raiz do JDK de onde vêm; cada campo fica vazio se não tiver sido encontrado.

#### Funções livres e internas

| Função | Descrição |
|---|---|
| `template<typename ResLibjvm,typename ResJavac> inline Herramientas desdeRaices(const std::vector<std::string> & raices,ResLibjvm libjvmEn,ResJavac javacEn)` | Retorna as ferramentas da primeira raiz em que `libjvmEn` encontra uma JVM, com o `javac` dessa mesma raiz; se nenhuma tiver JVM, retorna ferramentas vazias. |
| `inline std::string raizDesdeLibjvm(const std::string & libjvm)` | Deduz a raiz do JDK subindo a partir do caminho da biblioteca da JVM pelas pastas `server` e `lib` ou `bin`; se o nome não contiver `jvm`, retorna o caminho tal como é. |
| `template<typename ResJavac> inline Herramientas conBibliotecaHorneada(Herramientas actual,const std::string & biblioteca,bool existe,ResJavac javacEn)` | Se `actual` não tiver JVM e a biblioteca fixada na compilação existir, usa-a com a raiz deduzida dela e o `javac` dessa raiz; caso contrário retorna `actual` sem alterações. |
| `inline bool compiladorEjecutable(const std::string & javac)` | Retorna `true` se `javac` for um nome sem pasta (é procurado no `PATH`) ou um caminho para um arquivo regular existente. |

### [`Behaviour/Backends/ResolucionKotlin.h`](../../FunshiEngineGL/src/Behaviour/Backends/ResolucionKotlin.h)

#### `struct ResolucionKotlin::Herramientas`

Ferramentas do Kotlin resolvidas: caminho do `kotlinc`, caminho do `kotlin-stdlib.jar` e raiz da instalação.

#### Funções livres e internas

| Função | Descrição |
|---|---|
| `inline std::filesystem::path kotlincEnRaiz(const std::filesystem::path & raiz)` | Retorna o caminho de `bin/kotlinc` (no Windows `kotlinc.bat`, `.exe` ou `.cmd`) dentro da raiz, ou um caminho vazio se não existir. |
| `inline std::filesystem::path stdlibEnRaiz(const std::filesystem::path & raiz)` | Retorna o caminho de `kotlin-stdlib.jar` em `lib` ou `libexec/lib` da raiz, ou um caminho vazio se não existir. |
| `inline std::filesystem::path raizDesdeKotlinc(const std::filesystem::path & exe)` | Retorna a raiz da instalação a partir do executável `kotlinc`, resolvendo links simbólicos e subindo a partir de `bin`. |
| `inline std::vector<std::filesystem::path> raicesCandidatas(const std::string & exeDir=std::string ())` | Retorna, sem duplicados, as raízes onde buscar o Kotlin: junto ao executável, a pasta de toolchains do motor, `FUNSHI_DATA_DIR`, `KOTLIN_HOME` e os locais de instalação habituais de cada plataforma. |
| `inline Herramientas detectar(const std::string & exeDir=std::string ())` | Detecta `kotlinc` e a biblioteca padrão: primeiro `FUNSHI_KOTLINC`, depois as raízes candidatas e por último o `PATH`; `FUNSHI_KOTLIN_STDLIB` substitui o `.jar` encontrado, se existir. Os campos ficam vazios se nada for encontrado. |
| `inline bool compiladorEjecutable(const std::string & kotlinc)` | Retorna `true` se `kotlinc` for um nome sem pasta (é procurado no `PATH`) ou um caminho para um arquivo regular existente. |

### [`Behaviour/Backends/ResolucionRust.h`](../../FunshiEngineGL/src/Behaviour/Backends/ResolucionRust.h)

#### `struct ResolucionRust::Herramientas`

Ferramentas do Rust resolvidas: caminhos do `rustc` e do `cargo`, vazios se não tiverem sido encontrados.

#### Funções livres e internas

| Função | Descrição |
|---|---|
| `inline std::string nombreExe(const char * base)` | Retorna o nome do executável com a extensão `.exe` no Windows e sem alterações nos demais. |
| `inline std::vector<std::filesystem::path> directoriosCandidatos()` | Retorna, sem duplicados, as pastas onde procurar `rustc` e `cargo`: `CARGO_HOME/bin`, `.cargo/bin` do usuário, `/usr/bin` e `/usr/local/bin` fora do Windows, e as entradas do `PATH`. |
| `inline Herramientas detectar()` | Detecta `rustc` e `cargo`: se `FUNSHI_RUSTC` estiver definido, usa esse compilador e o `cargo` de sua pasta; caso contrário, procura ambos nas pastas candidatas. |
| `inline bool compiladorEjecutable(const std::string & rustc)` | Retorna `true` se `rustc` for um nome sem pasta (é procurado no `PATH`) ou um caminho para um arquivo regular existente. |

### [`Behaviour/Backends/RutaCabecerasScript.h`](../../FunshiEngineGL/src/Behaviour/Backends/RutaCabecerasScript.h)

#### Funções livres e internas

| Função | Descrição |
|---|---|
| `inline std::string resolver(const std::string & configurado,const std::string & directorioEjecutable,const std::function<bool (const std::string &)> & existe)` | Resolve a pasta de cabeçalhos do motor: um caminho absoluto é retornado se existir; um relativo é testado tal como é e depois junto ao diretório do executável. Retorna uma string vazia se não existir ou se `configurado` estiver vazio. |

### [`Behaviour/Backends/SondeoToolchain.h`](../../FunshiEngineGL/src/Behaviour/Backends/SondeoToolchain.h)

#### Funções livres e internas

| Função | Descrição |
|---|---|
| `inline const char * dispositivoNulo()` | Retorna o dispositivo nulo da plataforma: `NUL` no Windows e `/dev/null` nos demais. |
| `inline bool sondear(const std::string & herramienta,const std::string & flagVersion)` | Executa a ferramenta com `flagVersion` descartando a saída e retorna `true` se terminar com código 0; retorna `false` se a ferramenta estiver vazia. Bloqueia até que o processo termine. |

## Behaviour/Reflection

Sistema de reflexão de campos dos comportamentos de script (`IScriptBehaviour`). As macros `REFLECT_*` geram descritores `DefCampo` com lambdas de acesso a cada membro, e o código genérico os usa para ler e escrever campos sobre a instância, resolver referências a objetos e componentes por nome e serializar a árvore de valores `ValorCampo` em formato binário autodescritivo dentro dos arquivos `.escena`.

### [`Behaviour/Reflection/BehaviourReflection.h`](../../FunshiEngineGL/src/Behaviour/Reflection/BehaviourReflection.h)

#### `enum ReflejoScripts::TagTipo`

Enumera os tipos de campo suportados pela reflexão: primitivos (`Entero`, `Flotante`, `Doble`, `Booleano`, `Texto`, `Vec3`), seus vetores (`Enteros`, `Flotantes`, `Dobles`, `Booleanos`, `Textos`, `Vec3s`), structs aninhadas (`Grupo`, `Grupos`), referências a `GameObject` (`Objeto`, `Objetos`) e referências a um componente de outro objeto (`Componente`). Seu valor numérico é escrito como um byte na serialização.

#### `struct ReflejoScripts::ValorCampo`

Valor refletido de um campo: guarda o nome do campo, seu `TagTipo` e um `std::variant` com o conteúdo (primitivo, vetor de primitivos, vetor de `ValorCampo` para um `Grupo` ou vetor de vetores para `Grupos`). As referências a objetos e componentes são armazenadas como nomes; é a representação que é serializada, editada no inspetor e injetada na instância.

| Função | Descrição |
|---|---|
| `template<class T> const T & como() const` | Retorna uma referência constante ao conteúdo como tipo `T` por meio de `std::get`; lança `std::bad_variant_access` se a alternativa ativa não for `T`. |
| `template<class T> T & como()` | Retorna uma referência modificável ao conteúdo como tipo `T` por meio de `std::get`; lança `std::bad_variant_access` se a alternativa ativa não for `T`. |

#### `struct ReflejoScripts::DefCampo`

Descritor de um campo refletido: nome, `TagTipo`, tipo de componente referenciado (somente para `Componente`), lambda `acceder` que retorna um ponteiro para o dado dentro da instância, subcampos de um grupo, lambdas `contar`/`elemento`/`redimensionar` para vetores de structs e intervalo opcional para exibir um slider. É gerado pelas funções `crear*` invocadas pelas macros `REFLECT_*`.

#### `struct ReflejoScripts::ResolverComponentes`

Par de funções para resolver referências a componentes: `resolver` obtém o ponteiro para o componente a partir do nome do objeto dono e do tipo de componente, e `dueno` obtém o nome do objeto dono a partir do ponteiro e do tipo. É registrado pela cena com `fijarResolverComponentes`.

#### Funções livres e internas

| Função | Descrição |
|---|---|
| `const char * nombreDeTag(TagTipo tag)` | Retorna o nome legível da etiqueta `tag` (por exemplo `"Entero"` ou `"Grupos"`), ou `"Desconocido"` se não corresponder a nenhum valor do enum. |
| `ValorCampo leerCampo(const DefCampo & def,void * instancia)` | Lê o valor atual do campo `def` dentro de `instancia` e retorna seu `ValorCampo`, percorrendo recursivamente grupos e vetores de grupos. Os `GameObject*` são convertidos em seu `inputName` e os componentes no nome do objeto dono por meio do resolvedor de componentes registrado (string vazia se não houver resolvedor ou se o ponteiro for nulo). |
| `void escribirCampo(const DefCampo & def,void * instancia,const ValorCampo & valor)` | Escreve o conteúdo de `valor` sobre o campo `def` de `instancia`: os grupos são emparelhados por nome de subcampo, os vetores de structs são redimensionados para o tamanho salvo e os nomes de objetos ou componentes são resolvidos para ponteiros com os resolvedores registrados (`nullptr` se o nome estiver vazio ou não houver resolvedor). Lança `std::bad_variant_access` se o conteúdo não coincidir com o rótulo do campo. |
| `ValorCampo valorPorDefecto(const DefCampo & def)` | Retorna o valor nulo do campo `def` com seu nome; para um `Grupo`, inclui recursivamente o valor padrão de cada subcampo. |
| `std::vector<ValorCampo> valoresPorDefecto(const std::vector<DefCampo> & defs)` | Retorna um vetor com o valor padrão de cada descritor de `defs`, na mesma ordem. |
| `std::vector<ValorCampo> alinearValores(std::vector<ValorCampo> leidos,const std::vector<DefCampo> & defs)` | Emparelha `leidos` com `defs` por nome sem valores iniciais: equivale à variante de três parâmetros com lista vazia, de modo que os campos ausentes ou incompatíveis recebem o valor nulo do tipo. |
| `std::vector<ValorCampo> alinearValores(std::vector<ValorCampo> leidos,const std::vector<DefCampo> & defs,const std::vector<ValorCampo> & valoresIniciales)` | Emparelha por nome os valores `leidos` com os descritores atuais `defs` e retorna exatamente um valor por descritor, na ordem deles. Converte entre tipos numéricos escalares e de `Texto` para `Objeto`; os campos ausentes ou de tipo incompatível recebem o valor de `valoresIniciales` com o mesmo nome e tag, ou o valor nulo do tipo se não houver. |
| `void guardarValoresCampos(std::ostream & out,const std::vector<ValorCampo> & valores)` | Escreve em `out` a árvore de valores em binário: a quantidade de valores e, para cada um, seu nome, sua etiqueta de um byte e seu conteúdo. |
| `std::vector<ValorCampo> cargarValoresCampos(std::istream & in,const std::vector<DefCampo> & defs)` | Lê a árvore de valores binária de `in` e a emparelha com `defs` por meio de `alinearValores`, de modo que retorna um valor por descritor na ordem atual. |
| `std::vector<ValorCampo> cargarValoresCampos(std::istream & in)` | Lê a árvore de valores binária de `in` tal como foi escrita, sem emparelhá-la com descritores. Retorna um vetor vazio se o fluxo falhar ou os dados excederem os limites de serialização. |
| `void fijarResolverObjetos(ResolverObjeto resolver)` | Registra a função global que converte o nome de um `GameObject` em seu ponteiro vivo; é usada por `escribirCampo` e `resolverObjetoPorNombre`. |
| `GameObject * resolverObjetoPorNombre(const std::string & nombre)` | Resolve o nome de um `GameObject` com o resolver registrado. Retorna `nullptr` se o nome estiver vazio, se não houver resolver ou se o objeto não existir. |
| `void fijarResolverComponentes(ResolverComponentes resolvers)` | Registra globalmente os resolvedores de componentes que `leerCampo` e `escribirCampo` usam para os campos `TagTipo::Componente`. |
| `template<class T> TagTipo tagDeSingular()` | Template `constexpr` que retorna o `TagTipo` de um tipo escalar suportado; tem especializações para `int`, `float`, `double`, `bool`, `std::string`, `vec3` e `GameObject*`. |
| `template<class T> TagTipo tagDeLista()` | Template `constexpr` que retorna o `TagTipo` de um `std::vector` conforme o tipo de elemento; tem especializações para `int`, `float`, `double`, `bool`, `std::string`, `vec3` e `GameObject*`. |
| `template<class C,class T,std::enable_if_t<!EsVector<T>,int>=0> DefCampo crearCampo(const char * nombre,T C::* miembro)` | Cria o `DefCampo` de um membro escalar (primitivo ou `GameObject*`) com seu rótulo deduzido por `tagDeSingular` e uma lambda que retorna o endereço do membro dentro da instância. |
| `template<class C,class T> DefCampo crearCampo(const char * nombre,std::vector<T> C::* miembro)` | Cria o `DefCampo` de um membro `std::vector<T>` de primitivos ou de `GameObject*`, com o rótulo deduzido por `tagDeLista` e uma lambda de acesso ao vetor. |
| `template<class C,class T> DefCampo crearCampoRango(const char * nombre,T C::* miembro,double minV,double maxV)` | Cria o `DefCampo` de um membro escalar com intervalo para o slider do inspector; se `maxV` não superar `minV`, o máximo passa a ser `minV + 1`. |
| `template<class C,class T> DefCampo crearComponente(const char * nombre,T * C::* miembro,const char * tipoComponente)` | Cria o `DefCampo` de um membro ponteiro para componente com rótulo `Componente` e o nome do tipo de componente `tipoComponente` (string vazia se for nulo). |
| `template<class C,class S,std::enable_if_t<!EsVector<S>,int>=0> DefCampo crearGrupo(const char * nombre,S C::* miembro,std::vector<DefCampo> subcampos)` | Cria o `DefCampo` de um struct aninhado refletido (`Grupo`) com seus subcampos e uma lambda que retorna o endereço do struct dentro da instância. |
| `template<class C,class V,std::enable_if_t<EsVector<V>,int>=0> DefCampo crearGrupos(const char * nombre,V C::* miembro,std::vector<DefCampo> subcampos)` | Cria o `DefCampo` de um vetor de structs refletidos (`Grupos`) com seus subcampos e lambdas para acessar o vetor, contar elementos, obter o elemento `i` e redimensioná-lo. |

### [`Behaviour/Reflection/BehaviourReflection.cpp`](../../FunshiEngineGL/src/Behaviour/Reflection/BehaviourReflection.cpp)

#### Funções livres e internas

| Função | Descrição |
|---|---|
| `const ValorCampo * valorDeSubcampo(const std::vector<ValorCampo> & valores,const DefCampo & sub,size_t indice)` | Busca em `valores` o `ValorCampo` cujo nome coincide com o do subcampo `sub`; se não o encontrar, usa o da posição `indice`. Retorna `nullptr` se essa posição também não existir. |
| `ValorCampo valorPorDefecto(TagTipo tag)` | Cria um `ValorCampo` sem nome com a etiqueta `tag` e o conteúdo nulo do tipo correspondente (0, `false`, string vazia, `vec3` zero ou vetor vazio). |

### [`Behaviour/Reflection/BehaviourReflectionDetalle.h`](../../FunshiEngineGL/src/Behaviour/Reflection/BehaviourReflectionDetalle.h)

#### Funções livres e internas

| Função | Descrição |
|---|---|
| `void escribirTag(std::ostream & out,TagTipo tag)` | Escreve em `out` o rótulo `tag` como um único byte. |

### [`Behaviour/Reflection/BehaviourReflectionValores.cpp`](../../FunshiEngineGL/src/Behaviour/Reflection/BehaviourReflectionValores.cpp)

#### Funções livres e internas

| Função | Descrição |
|---|---|
| `void escribirCadena(std::ostream & out,const std::string & texto)` | Escreve em `out` o comprimento de `texto` como `uint32_t` seguido de seus bytes. |
| `std::string leerCadena(std::istream & in)` | Lê uma string com prefixo de comprimento `uint32_t`. Se o comprimento ultrapassar o limite de serialização de texto, marca `failbit` no fluxo e retorna uma string vazia. |
| `TagTipo leerTag(std::istream & in)` | Lê uma etiqueta de um byte. Se a leitura falhar ou o valor ultrapassar `TagTipo::Componente`, marca `failbit` e retorna `TagTipo::Entero`. |
| `template<class T> void escribirContenedor(std::ostream & out,std::function<void (std::ostream &,const T &)> escribirUno,const std::vector<T> & lista)` | Escreve a quantidade de elementos de `lista` como `uint32_t` e depois cada elemento com a função `escribirUno`. |
| `void escribirValor(std::ostream & out,const ValorCampo & valor)` | Escreve em `out` o conteúdo de `valor` de acordo com seu rótulo, sem nome nem rótulo próprios; em grupos e vetores de grupos escreve cada subvalor com nome, rótulo e conteúdo de forma recursiva. |
| `void leerValor(std::istream & in,ValorCampo & valor,unsigned profundidad=0)` | Lê de `in` o conteúdo de `valor` de acordo com sua etiqueta já atribuída, reconstruindo recursivamente grupos e vetores de grupos. Marca `failbit` se `profundidad` ultrapassar o limite de aninhamento ou se algum comprimento exceder os limites de serialização. |
| `std::vector<ValorCampo> leerValoresCrudos(std::istream & in)` | Lê a quantidade de valores e cada valor (nome, etiqueta e conteúdo) de `in`. Retorna um vetor vazio se a quantidade exceder o limite ou se o fluxo falhar em qualquer valor. |
