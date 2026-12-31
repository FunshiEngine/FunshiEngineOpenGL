# Referência da API — Mods

[Español](Mods.md) · [English](Mods.en.md) · **Português** · [Русский](Mods.ru.md) · [Deutsch](Mods.de.md) · [日本語](Mods.ja.md)

Sistema de mods nativos do editor. Define a API POD (tabelas de ponteiros de função) entre o motor e os binários `.dll`/`.so` dos mods, descobre e valida pacotes `.fmod` (ZIP com manifesto JSON e versionamento semântico), extrai-os para um cache, carrega seus binários dinamicamente, ordena por dependências e gerencia seu ciclo de vida, os painéis de GUI que eles registram e os dados de cena que consultam.

Cada arquivo de `FunshiEngineGL/src/` aparece com suas classes, structs, uniões e enums; abaixo de cada tipo, uma tabela com todas as suas funções membro. As funções que não pertencem a um tipo (livres, de um namespace ou internas do arquivo) são listadas no final de cada arquivo.

## [`Mods/Api/ApiMod.h`](../../FunshiEngineGL/src/Mods/Api/ApiMod.h)

### `struct FunshiMods::ContextoMod`

Contexto POD que o motor passa ao mod a cada desenho: ponteiro opaco para o contexto do ImGui do motor (que o mod deve ativar com `ImGui::SetCurrentContext`), largura e altura da área disponível e delta de tempo em segundos.

### `struct FunshiMods::ApiModComponente`

Dado POD com o nome do tipo de um componente de um `GameObject` em um buffer fixo de 64 caracteres.

### `struct FunshiMods::ApiModGameObject`

Cópia POD dos dados de um `GameObject` no momento da consulta: id, nome, tag, posição, escala e rotação globais (ângulo em graus mais eixo), quantidade de componentes e se tem algum collider. O mod nunca recebe ponteiros para objetos do motor.

### `struct FunshiMods::ApiModServicios`

Tabela POD de serviços que o motor oferece aos mods, com `version` como primeiro campo e os demais adicionados ao final: registro de painéis de GUI, consulta de objetos e componentes da cena, nome do projeto e contexto do ImGui do motor.

### `struct FunshiMods::IMod`

Interface que um mod implementa como tabela de ponteiros de função opcionais: `init` (recebe os serviços), `update`, `dibujar`, `shutdown`, `nombre` e `versionStr`. A função de entrada `funshi_mod_api` do binário a entrega ao motor.

## [`Mods/Api/DatosEscenaMods.h`](../../FunshiEngineGL/src/Mods/Api/DatosEscenaMods.h)

### Funções livres e internas

| Função | Descrição |
|---|---|
| `void inyectarEscenaMods(GameScene * escena)` | Conecta a cena do motor à fonte de dados dos mods; com `nullptr`, desconecta-a. |
| `const FuenteDatosEscena * fuenteDatosEscenaMods()` | Retorna a `FuenteDatosEscena` estática que implementa as consultas de objetos e componentes sobre a cena injetada. |

## [`Mods/Api/DatosEscenaMods.cpp`](../../FunshiEngineGL/src/Mods/Api/DatosEscenaMods.cpp)

### Funções livres e internas

| Função | Descrição |
|---|---|
| `void copiarTexto(char * destino,size_t capacidad,const char * origen)` | Copia `origen` para o buffer `destino` de tamanho fixo, recortando o que não couber e garantindo o terminador nulo; com `origen` nulo deixa uma string vazia. |
| `ListaDE<GameObject * > * listaObjetos()` | Retorna a lista de `GameObject` da cena injetada, ou `nullptr` se não houver cena. |
| `template<typename Lista,typename E> Position<E> * avanzar(Lista * lista,Position<E> * nodo)` | Retorna a posição seguinte a `nodo` na lista, ou `nullptr` se `nodo` for a última. |
| `GameObject * objetoEnIndice(int indice)` | Retorna o `GameObject` na posição `indice` da lista da cena, ou `nullptr` se não existir. |
| `Component * componenteEnIndice(GameObject * objeto,int indice)` | Retorna o componente na posição `indice` do objeto, ou `nullptr` se o objeto for nulo ou o índice não existir. |
| `bool objetoTieneCollider(GameObject * objeto)` | Retorna `true` se algum dos componentes do objeto deriva de `Collider`. |
| `int contarObjetos(void *)` | Retorna a quantidade de objetos da cena injetada, ou 0 se não houver cena; ignora o contexto. |
| `bool obtenerObjeto(void *,int indice,ApiModGameObject * salida)` | Copia em `salida` o id, o nome, a tag, a transformação global, a quantidade de componentes e a presença de collider do objeto em `indice`. Retorna `false` se `salida` for nulo ou se o objeto não existir. |
| `int contarComponentes(void *,int indice)` | Retorna a quantidade de componentes do objeto em `indice`, ou 0 se não existir. |
| `bool obtenerComponente(void *,int indiceObjeto,int indiceComponente,ApiModComponente * salida)` | Escreve em `salida` o nome de tipo, sem mangling, do componente indicado. Retorna `false` se `salida` for nulo ou se algum dos índices não existir. |

## [`Mods/Api/RegistroPanelesMods.h`](../../FunshiEngineGL/src/Mods/Api/RegistroPanelesMods.h)

### `struct FunshiMods::PanelMod`

Painel de GUI registrado por um mod: id do mod dono, id do painel, título visível, chave de janela única e persistente, callback de desenho, ponteiro opaco de dados e estado aberto ou fechado (aberto ao ser registrado).

### `class FunshiMods::RegistroPanelesMods`

Registro global, sem dependências de ImGui, dos painéis de GUI fornecidos pelos mods e de seu estado. Atribui cada registro ao "mod em execução", que o motor define antes de invocar o mod; é consultado pela tabela de serviços e pela camada de GUI.

| Função | Descrição |
|---|---|
| `static RegistroPanelesMods & global()` | Retorna a instância única do registro de painéis de mods. |
| `bool registrar(const std::string & modId,const std::string & id,const std::string & titulo,CallbackPanelMod dibujar,void * datos)` | Registra um painel do mod `modId` com sua chave de janela `Mod:<modId>:<id>`. Retorna `false` se faltar o id do mod, o id, o título ou o callback, ou se o mod já tiver um painel com esse id. |
| `bool registrarDelModEnEjecucion(const char * id,const char * titulo,CallbackPanelMod dibujar,void * datos)` | Registra um painel atribuído ao mod em execução. Retorna `false` se não houver mod em execução, se `id` ou `titulo` forem nulos ou se o registro falhar. |
| `void quitarMod(const std::string & modId)` | Remove todos os painéis do mod indicado e, se era o mod em execução, limpa-o. |
| `void limpiar()` | Remove todos os painéis e limpa o mod em execução. |
| `const std::vector<PanelMod> & paneles() const` | Retorna a lista de painéis registrados. |
| `const PanelMod * buscarPorVentana(const std::string & nombreVentana) const` | Retorna o painel com essa chave de janela, ou `nullptr` se não existir. |
| `bool establecerEstado(const std::string & nombreVentana,bool abierta)` | Abre ou fecha o painel com essa chave de janela. Retorna `false` se não existir. |
| `void fijarModEnEjecucion(const std::string & modId)` | Define o id do mod ao qual são atribuídos os painéis registrados a partir de chamadas do mod ao motor. |
| `void limpiarModEnEjecucion()` | Deixa sem mod em execução. |
| `const std::string & modEnEjecucion() const` | Retorna o id do mod em execução, ou uma string vazia se não houver nenhum. |
| `static std::string nombreVentanaDe(const std::string & modId,const std::string & id)` | Retorna a chave de janela de um painel, `Mod:<modId>:<id>`, única por mod e painel e estável entre inicializações. |
| `RegistroPanelesMods() = default` | Construtor privado padrão: o registro só é obtido por meio de `global`. |

## [`Mods/Api/ServiciosMods.h`](../../FunshiEngineGL/src/Mods/Api/ServiciosMods.h)

### `struct FunshiMods::FuenteDatosEscena`

Tabela de ponteiros de função, com um contexto opaco, que o motor injeta para que a tabela de serviços consulte objetos e componentes da cena sem conhecer as classes do motor.

### Funções livres e internas

| Função | Descrição |
|---|---|
| `void inyectarDatosEscena(const FuenteDatosEscena * fuente)` | Conecta a fonte de dados de cena usada pelos serviços dos mods; com `nullptr`, desconecta-a. |
| `void fijarNombreProyecto(const char * nombre)` | Salva o nome do projeto aberto que é mostrado aos mods; `nullptr` o deixa vazio. |
| `const char * nombreProyectoActual()` | Retorna o nome do projeto definido para os mods. |
| `void fijarContextoImGui(void * contexto)` | Salva o ponteiro opaco para o contexto do ImGui do motor que é entregue aos mods. |
| `void * contextoImGuiActual()` | Retorna o contexto do ImGui definido para os mods, ou `nullptr` se ainda não tiver sido definido. |
| `const ApiModServicios * tablaServicios()` | Retorna a tabela estática `ApiModServicios`, comum a todos os mods, com a versão da API e os ponteiros para as implementações dos serviços. |

## [`Mods/Api/ServiciosMods.cpp`](../../FunshiEngineGL/src/Mods/Api/ServiciosMods.cpp)

### Funções livres e internas

| Função | Descrição |
|---|---|
| `bool servicioRegistrarPanel(const char * id,const char * titulo,CallbackPanelMod dibujar,void * datos)` | Implementação do serviço `registrarPanel`: registra o painel em nome do mod em execução em `RegistroPanelesMods`. |
| `int servicioContarObjetos()` | Implementação do serviço `contarObjetos`: delega à fonte de dados injetada; retorna 0 se não houver fonte. |
| `bool servicioObtenerObjeto(int indice,ApiModGameObject * salida)` | Implementação do serviço `obtenerObjeto`: zera `salida` com escala 1 e delega à fonte de dados. Retorna `false` se não houver fonte ou se `salida` for nulo. |
| `int servicioContarComponentes(int indice)` | Implementação do serviço `contarComponentes`: delega à fonte de dados injetada; retorna 0 se não houver fonte. |
| `bool servicioObtenerComponente(int indiceObjeto,int indiceComponente,ApiModComponente * salida)` | Implementação do serviço `obtenerComponente`: zera `salida` e delega à fonte de dados. Retorna `false` se não houver fonte ou se `salida` for nulo. |
| `const char * servicioNombreProyecto()` | Implementação do serviço `nombreProyecto`: retorna o nome do projeto definido, ou uma string vazia. |
| `void * servicioContextoImGui()` | Implementação do serviço `contextoImGui`: retorna o contexto do ImGui definido, ou `nullptr`. |

## [`Mods/Carga/CargadorMods.h`](../../FunshiEngineGL/src/Mods/Carga/CargadorMods.h)

### `struct ModCargado`

Mod com seu binário carregado: id, nome visível e versão, caminho do pacote `.fmod`, pasta de cache onde foi extraído, caminho do binário, handle da biblioteca dinâmica, ponteiro para seu `IMod` e âmbito de origem.

### `class CargadorMods`

Carregador estático de mods nativos: extrai cada pacote validado por `GestorMods` para uma pasta de cache, carrega seu binário com `dlopen`/`LoadLibrary`, obtém seu `IMod` pela função `funshi_mod_api`, inicializa-o, atualiza-o a cada frame e o descarrega na ordem inversa à do carregamento.

| Função | Descrição |
|---|---|
| `static ResultadoCarga cargar(const GestorMods::Resultado & descubrimiento)` | Carrega os mods válidos da descoberta usando a pasta de cache padrão do motor (`directorioCacheMods`). |
| `static ResultadoCarga cargar(const GestorMods::Resultado & descubrimiento,const std::filesystem::path & directorioCache)` | Para cada mod válido, extrai o pacote para sua pasta de cache (reutilizando-a se o selo de tamanho, data e ponto de entrada coincidir), carrega o binário, verifica a versão de API declarada, chama `init` com a tabela de serviços como mod em execução e registra seu painel próprio se implementar `dibujar`. Não lança exceções: as falhas são acumuladas no resultado. |
| `static void descargar(std::vector<ModCargado> & modsCargados)` | Descarrega todos os mods na ordem inversa à de carregamento: remove seus painéis do registro, chama `shutdown` se existir, fecha o binário e esvazia a lista. |
| `static void descargarPorAmbito(std::vector<ModCargado> & modsCargados,AmbitoMod ambito)` | Descarrega na ordem inversa apenas os mods do escopo indicado (painéis, `shutdown` e fechamento do binário) e os remove da lista, conservando os do outro escopo. |
| `static void actualizar(std::vector<ModCargado> & modsCargados,float deltaTime)` | Chama `update(deltaTime)` de cada mod que o implementa, definindo-o como mod em execução durante a chamada. |
| `static void reportar(const ResultadoCarga & resultado,RegistroDiagnosticos & registro)` | Registra um evento de erro para cada mod que não pôde ser carregado e, se houver mods carregados, um resumo informativo com sua quantidade. |
| `static void reportar(const ResultadoCarga & resultado)` | Igual à sobrecarga com registro, usando o registro global de diagnósticos. |
| `static std::filesystem::path directorioCacheMods()` | Retorna a pasta de cache de mods, `<directorioBase>/cache/mods`. |
| `static std::string sanitizarId(const std::string & id)` | Converte o id de um mod em um nome de pasta seguro substituindo por `_` cada caractere que não seja letra ASCII, dígito, ponto, hífen ou sublinhado; um id vazio retorna `mod`. |
| `static std::filesystem::path carpetaCacheDelMod(const PaqueteMod & mod,const std::filesystem::path & directorioCache)` | Retorna a pasta de cache do mod, `<directorioCache>/<id saneado>`. |

### `struct CargadorMods::ResultadoCarga`

Resultado do carregamento de mods: os `ModCargado` prontos em ordem de carregamento e os `FalloMod` dos que não puderam ser carregados, cada um com sua causa.

## [`Mods/Carga/CargadorMods.cpp`](../../FunshiEngineGL/src/Mods/Carga/CargadorMods.cpp)

### Funções livres e internas

| Função | Descrição |
|---|---|
| `bool existeArchivo(const std::filesystem::path & ruta)` | Retorna `true` se o caminho for um arquivo regular, sem lançar exceções. |
| `bool estaDentro(const std::filesystem::path & hijo,const std::filesystem::path & padre)` | Retorna `true` se `hijo` ficar dentro de `padre`, ou seja, se seu caminho relativo não estiver vazio e não contiver componentes `..`. |
| `std::filesystem::path localizarBinario(const std::filesystem::path & carpetaExtraida,const std::string & puntoEntrada)` | Busca o binário do mod dentro da pasta extraída: primeiro o caminho declarado em `puntoEntrada` e, se não existir, o mesmo nome com extensão `dll`, `so` ou `dylib`, aceitando apenas caminhos dentro da pasta. Retorna um caminho vazio se não o encontrar. |
| `void dibujarPanelPropio(const FunshiMods::ContextoMod * contexto,void * datos)` | Callback de painel que invoca `IMod::dibujar` da interface recebida como dados opacos, se o mod o implementar. |

## [`Mods/Carga/GestorMods.h`](../../FunshiEngineGL/src/Mods/Carga/GestorMods.h)

### `enum AmbitoMod`

Origem de um pacote de mod: `Motor` (pasta global do motor) ou `Proyecto` (pasta `Mods` do projeto aberto).

### `struct CarpetaMods`

Pasta que a descoberta percorre, sem recursão, em busca de arquivos `.fmod`, junto com seu âmbito.

### `struct PaqueteMod`

Pacote de mod válido e pronto para ser carregado: caminho do arquivo `.fmod`, âmbito de origem e manifesto já analisado.

### `struct FalloMod`

Pacote de mod rejeitado: nome do pacote e causa legível da rejeição.

### `class GestorMods`

Descoberta, validação e ordem de carregamento dos mods sem executar seu código: lê o manifesto de cada `.fmod`, rejeita ids duplicados, versões do motor fora do intervalo, conflitos, dependências ausentes ou insuficientes e ciclos, e retorna os mods carregáveis em ordem topológica determinística.

| Função | Descrição |
|---|---|
| `static Resultado descubrir(const std::vector<CarpetaMods> & carpetas)` | Percorre as pastas (ignora as inexistentes), lê e valida o manifesto de cada `.fmod`, aplica as regras de id único, intervalo de versão do motor, conflitos e dependências (com propagação de rejeições) e ordena topologicamente com desempate por id, rejeitando os mods em ciclos. Não lança exceções. |
| `static void reportar(const Resultado & resultado,RegistroDiagnosticos & registro)` | Registra um erro para cada mod rejeitado e resumos informativos com a quantidade de mods encontrados do motor e do projeto; se não houver nenhum, registra "mods encontrados: 0" (como aviso se houve rejeições). |
| `static void reportar(const Resultado & resultado)` | Igual à sobrecarga com registro, usando o registro global de diagnósticos. |

### `struct GestorMods::Resultado`

Resultado da descoberta: os `PaqueteMod` válidos em ordem de carregamento e os `FalloMod` rejeitados com sua causa.

## [`Mods/Carga/GestorMods.cpp`](../../FunshiEngineGL/src/Mods/Carga/GestorMods.cpp)

### `struct (anônimo)::Candidato`

Pacote de mod em validação dentro de `GestorMods::descubrir`: o `PaqueteMod`, a causa da rejeição e a marca `vivo`, que passa a `false` ao rejeitá-lo.

### `struct GestorMods::descubrir::Encontrado`

Estrutura local de `GestorMods::descubrir` com o caminho de um arquivo `.fmod` encontrado e o âmbito da pasta de onde ele provém.

### Funções livres e internas

| Função | Descrição |
|---|---|
| `bool extensionEsFmod(const std::filesystem::path & ruta)` | Retorna `true` se a extensão do caminho for `.fmod`, sem diferenciar maiúsculas. |
| `bool versionDelMotor(ModVersion & salida)` | Interpreta em `salida` a versão compilada do motor (`FUNSHI_VERSION_STR`). Retorna `false` se não tiver formato `X.Y.Z`. |

## [`Mods/Formato/LectorZip.h`](../../FunshiEngineGL/src/Mods/Formato/LectorZip.h)

### `class LectorZip`

Acesso estático somente leitura a pacotes de mod `.fmod` (ZIP): lê uma entrada para a memória ou extrai o pacote completo para uma pasta, rejeitando por inteiro qualquer pacote com caminhos absolutos, com `..` ou que se resolvam fora do destino. Não lança exceções.

| Função | Descrição |
|---|---|
| `static bool leerEntrada(const std::string & rutaZip,const std::string & nombreEntrada,std::string & contenido,std::string & error)` | Lê para `contenido` a entrada `nombreEntrada` do ZIP. Retorna `false` com `error` se o arquivo não for um ZIP legível, se a entrada não existir ou se não for possível extraí-la. |
| `static bool extraerTodo(const std::string & rutaZip,const std::string & directorioDestino,std::string & error)` | Valida primeiro todos os caminhos de entrada e depois extrai o ZIP sob `directorioDestino` (criando-o), verificando se cada destino resolvido fica dentro da pasta. Retorna `false` com `error` diante de uma entrada sem nome ou insegura (sem escrever nada) ou se a criação ou a extração falharem. |
| `static bool esRutaSegura(const std::string & nombreEntrada)` | Retorna `true` se o nome de entrada for um caminho relativo não vazio, sem separador inicial, sem `:` e sem componentes `..`. |

## [`Mods/Formato/LectorZip.cpp`](../../FunshiEngineGL/src/Mods/Formato/LectorZip.cpp)

### `class (anônimo)::LectorZipRAII`

Guarda RAII não copiável que fecha um leitor ZIP do miniz com `mz_zip_reader_end` ao sair de seu escopo.

| Função | Descrição |
|---|---|
| `~LectorZipRAII()` | Fecha o leitor ZIP associado com `mz_zip_reader_end`. |
| `LectorZipRAII(const LectorZipRAII &) = delete` | Construtor de cópia excluído: `LectorZipRAII` não pode ser copiado. |
| `LectorZipRAII & operator =(const LectorZipRAII &) = delete` | Operador de atribuição por cópia excluído: `LectorZipRAII` não pode ser copiado. |

### Funções livres e internas

| Função | Descrição |
|---|---|
| `std::string nombreEntrada(mz_zip_archive & zip,mz_uint indice)` | Retorna o nome da entrada `indice` do ZIP tal como armazenado (com separador `/`), ou uma string vazia se não for possível obtê-lo. |
| `std::vector<std::string> componentes(const std::string & ruta)` | Divide um caminho de entrada em seus componentes usando `/` e `\` como separadores, incluindo componentes vazios. |

## [`Mods/Formato/ManifiestoMod.h`](../../FunshiEngineGL/src/Mods/Formato/ManifiestoMod.h)

### `struct DependenciaMod`

Dependência que um mod declara sobre outro: id do mod, versão mínima semver (vazia se não houver requisito), se é obrigatória e a ordem de carregamento relativa.

### `enum DependenciaMod::Orden`

Ordem de carregamento relativa a uma dependência: `Ninguno`, `Antes` (a dependência carrega primeiro) ou `Despues` (o mod carrega primeiro).

### `struct ManifiestoMod`

Conteúdo do `ManifiestoMod.json` que viaja na raiz de um pacote `.fmod`: versão do esquema, id `Autor.Nombre`, nome, descrição, autor, versão semver, licença, ícone, tipo, intervalo de versão do motor, ponto de entrada do binário, dependências e conflitos. Sua análise valida o esquema sem lançar exceções.

| Função | Descrição |
|---|---|
| `static bool parsear(const std::string & json,ManifiestoMod & salida,std::string & error)` | Faz o parse e valida o JSON do manifesto: exige `esquemaVersion` igual à atual, os campos obrigatórios `id`, `nombre`, `version`, `tipo` (apenas `nativo`) e `puntoEntrada`, e valida os opcionais, o intervalo `versionMotor`, as dependências e os conflitos. Retorna `true` e preenche `salida`, ou `false` com `error`. |
| `static bool leerDeArchivo(const std::string & ruta,ManifiestoMod & salida,std::string & error)` | Lê o arquivo e faz o parse com `parsear`. Retorna `false` com `error` se não for possível abri-lo ou se o manifesto for inválido. |

## [`Mods/Formato/ManifiestoMod.cpp`](../../FunshiEngineGL/src/Mods/Formato/ManifiestoMod.cpp)

### Funções livres e internas

| Função | Descrição |
|---|---|
| `bool leerCadenaObligatoria(const Json & objeto,const char * clave,std::string & destino,std::string & error)` | Lê o campo `clave` do objeto JSON como string não vazia em `destino`. Retorna `false` com uma mensagem em `error` se ele faltar, não for string ou for vazio. |
| `bool leerCadenaOpcional(const Json & objeto,const char * clave,std::string & destino,std::string & error)` | Se o campo `clave` existir, copia-o em `destino` (vazio é admitido); retorna `false` com `error` se não for string. Um campo ausente retorna `true`. |
| `bool idConFormatoValido(const std::string & id)` | Retorna `true` se o id tem o formato `Autor.Nombre`: um único ponto com ambas as partes não vazias. |
| `bool parsearOrden(const std::string & texto,DependenciaMod::Orden & salida,std::string & error)` | Traduz `ninguno`, `antes` ou `despues` para o valor de `DependenciaMod::Orden`. Retorna `false` com `error` para qualquer outro texto. |
| `bool parsearDependencia(const Json & objeto,std::size_t indice,DependenciaMod & salida,std::string & error)` | Traduz e valida uma dependência do manifesto: `id` obrigatório com formato `Autor.Nombre` e `versionMin` (semver), `requerida` (booleano) e `orden` opcionais. Retorna `false` com um `error` que indica o índice e o campo que falha. |

## [`Mods/Formato/ModVersion.h`](../../FunshiEngineGL/src/Mods/Formato/ModVersion.h)

### `class ModVersion`

Versão semver mínima de três segmentos numéricos `X.Y.Z`, sem prerelease nem metadados, com uma marca `valida` que somente `parsear` ativa. É usada para comparar versões de mods e do motor.

| Função | Descrição |
|---|---|
| `static bool parsear(const std::string & texto,ModVersion & salida)` | Faz o parse de um texto `X.Y.Z` com exatamente três segmentos numéricos e o marca como válido em `salida`. Retorna `false` sem modificar `salida` se o formato não coincidir. |
| `int comparar(const ModVersion & otra) const` | Compara segmento a segmento, do mais significativo ao menos significativo: retorna -1 se esta versão for menor, 0 se forem iguais e 1 se for maior. |
| `bool satisfaceMinimo(const ModVersion & minimo) const` | Retorna `true` se esta versão for maior ou igual a `minimo`; `false` se alguma das duas não for válida. |
| `std::string aTexto() const` | Retorna a versão com o formato `X.Y.Z`. |

### `class RangoVersion`

Intervalo de versões com limite inferior inclusivo e limite superior exclusivo opcional, escrito como `>=X.Y.Z` ou `>=X.Y.Z <X.Y.Z`.

| Função | Descrição |
|---|---|
| `static bool parsear(const std::string & texto,RangoVersion & salida)` | Faz o parse de um intervalo de um ou dois tokens separados por espaços, `>=X.Y.Z` e opcionalmente `<X.Y.Z`. Retorna `false` sem modificar `salida` se ele não respeitar o formato. |
| `bool contiene(const ModVersion & version) const` | Retorna `true` se a versão for maior ou igual ao mínimo e, se houver máximo, estritamente menor que ele; um intervalo ou uma versão inválidos retornam `false`. |
| `std::string aTexto() const` | Retorna a representação canônica do intervalo, `>=X.Y.Z` seguido de ` <X.Y.Z` se tiver máximo. |

## [`Mods/Formato/ModVersion.cpp`](../../FunshiEngineGL/src/Mods/Formato/ModVersion.cpp)

### Funções livres e internas

| Função | Descrição |
|---|---|
| `bool parsearSegmento(const std::string & texto,int & salida)` | Faz o parse de um segmento decimal sem sinal de uma versão. Retorna `false` se for vazio, se contiver algo que não seja dígito ou se ultrapassar o máximo de `int`. |
| `std::vector<std::string> separarPorEspacios(const std::string & texto)` | Divide o texto por um ou mais espaços em branco e retorna os tokens não vazios em ordem. |
| `bool quitarPrefijo(const std::string & token,const std::string & prefijo,std::string & resto)` | Se o token começar com `prefijo` e tiver algo depois, escreve o resto em `resto` e retorna `true`; caso contrário, retorna `false`. |
