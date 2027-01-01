# Referência da API — Herramientas

[Español](Herramientas.md) · [English](Herramientas.en.md) · **Português** · [Русский](Herramientas.ru.md) · [Deutsch](Herramientas.de.md) · [日本語](Herramientas.ja.md)

Utilitários transversais do motor: carga e cache de ícones da interface, resolução de pastas de recursos relativas ao executável, validação de comprimentos lidos de binários, comparação de caminhos conforme a plataforma, nomes portáveis de tipos RTTI, presets de materiais e o percurso genérico de árvores para desenhar hierarquias com ImGui.

Cada arquivo de `FunshiEngineGL/src/` aparece com suas classes, structs, uniões e enums; abaixo de cada tipo, uma tabela com todas as suas funções membro. As funções que não pertencem a um tipo (livres, de um namespace ou internas do arquivo) são listadas no final de cada arquivo.

## [`Herramientas/IconosGUI/CatalogoIconos.h`](../../FunshiEngineGL/src/Herramientas/IconosGUI/CatalogoIconos.h)

### `class CatalogoIconos`

Implementação de `IResolutorIconos` que combina uma `IReglaIcono` (qual arquivo corresponde a cada tipo de componente) com `IconosGUI` (que carrega esse arquivo como textura sob demanda). É o resolvedor de ícones de componente consumido pela GUI.

| Função | Descrição |
|---|---|
| `CatalogoIconos(IconosGUI & iconos,const IReglaIcono & regla)` | Constrói o catálogo guardando ponteiros não proprietários para o gerenciador de ícones e para a regra. |
| `ImTextureID iconoPara(const std::string & tipo) const override` | Obtém da regra o caminho do ícone do tipo de componente e o carrega por meio de `IconosGUI::getIconoComponente`. Retorna `ImTextureID_Invalid` se faltar a regra ou o gerenciador, se o tipo não tiver ícone ou se a imagem não pôde ser carregada. |

## [`Herramientas/IconosGUI/IReglaIcono.h`](../../FunshiEngineGL/src/Herramientas/IconosGUI/IReglaIcono.h)

### `class IReglaIcono`

Interface que decide qual arquivo de ícone corresponde a cada tipo de componente, retornando um caminho relativo à pasta de imagens. É lógica de CPU sem dependências gráficas; `ReglaIconoCatalogo` a implementa consultando `CatalogoComponentes`.

| Função | Descrição |
|---|---|
| `virtual ~IReglaIcono() = default` | Destrutor virtual padrão. |
| `virtual std::string rutaIconoPara(const std::string & tipo) const = 0` | Método virtual puro que retorna o caminho do ícone do tipo de componente, relativo à pasta de imagens do motor, ou uma string vazia se o tipo não tiver ícone. |

## [`Herramientas/IconosGUI/IResolutorIconos.h`](../../FunshiEngineGL/src/Herramientas/IconosGUI/IResolutorIconos.h)

### `class IResolutorIconos`

Interface que resolve o ícone de um tipo de componente para a textura `ImTextureID` desenhada pela GUI, isolando o inspetor do backend gráfico e do gerenciador de ícones. É implementada por `CatalogoIconos`.

| Função | Descrição |
|---|---|
| `virtual ~IResolutorIconos() = default` | Destrutor virtual padrão. |
| `virtual ImTextureID iconoPara(const std::string & tipo) const = 0` | Método virtual puro que retorna a textura do ícone do tipo de componente, ou `ImTextureID_Invalid` se não tiver ícone ou a imagem não pôde ser carregada. |

## [`Herramientas/IconosGUI/IconosGUI.h`](../../FunshiEngineGL/src/Herramientas/IconosGUI/IconosGUI.h)

### `class IconosGUI`

Gerenciador das texturas de ícones do editor. Carrega o logotipo ao ser inicializado e o restante dos ícones (explorador, barra de menu, extensões de arquivo e componentes) sob demanda, guardando-os em cache como texturas do backend gráfico ativo e entregando-os ao ImGui como `ImTextureID`.

| Função | Descrição |
|---|---|
| `IconosGUI()` | Construtor padrão: deixa o gerenciador não inicializado, sem logotipo e com o cache vazio. |
| `~IconosGUI()` | Destrói no backend gráfico ativo a textura do logo e todas as texturas em cache, e esvazia o cache e o registro de ícones com falha. |
| `void init()` | Carrega o logo do motor (`Logo/FunshiEngineGL_Isotipo_Blanco.png`) e registra suas dimensões, garantindo uma altura mínima de 1, e marca o gerenciador como inicializado. Chamadas posteriores não fazem nada. |
| `bool estaInicializado() const` | Retorna `true` se `init` já foi chamado. |
| `ImTextureID getIconoCarpeta() const` | Retorna a textura do ícone de pasta (`File-Image/folder.png`), carregando-a sob demanda. |
| `ImTextureID getIconoArchivo() const` | Retorna a textura do ícone de arquivo genérico (`File-Image/file.png`), carregando-a sob demanda. |
| `ImTextureID getIconoCpp() const` | Retorna a textura do ícone de código-fonte C++ (`File-Image/cpp.png`), carregando-a sob demanda. |
| `ImTextureID getIconoHpp() const` | Retorna a textura do ícone de cabeçalho C++ (`File-Image/hpp.png`), carregando-a sob demanda. |
| `ImTextureID getIconoJava() const` | Retorna a textura do ícone de código-fonte Java (`File-Image/java.png`), carregando-a sob demanda. |
| `ImTextureID getIconoGameObject() const` | Retorna a textura do ícone de `GameObject` do inspector (`GUI-Image/Inspector/cubo.png`), carregando-a sob demanda. |
| `ImTextureID getIconoEscena() const` | Retorna a textura do ícone de cena do inspector, carregando-a sob demanda. |
| `ImTextureID getIconoLogo() const` | Retorna a textura do logotipo do motor carregada em `init`, ou `ImTextureID_Invalid` se não foi carregada. |
| `ImTextureID getIconoDepuracion() const` | Retorna a textura do botão de depuração da barra de menu, carregando-a sob demanda. |
| `ImTextureID getIconoPlay() const` | Retorna a textura do botão de reproduzir da barra de menu, carregando-a sob demanda. |
| `ImTextureID getIconoPausa() const` | Retorna a textura do botão de pausa da barra de menu, carregando-a sob demanda. |
| `ImTextureID getIconoReset() const` | Retorna a textura do botão de reiniciar da barra de menu, carregando-a sob demanda. |
| `ImTextureID getIconoStop() const` | Retorna a textura do botão de parar da barra de menu, carregando-a sob demanda. |
| `float aspectoLogo() const` | Retorna a proporção largura/altura do logotipo, ou 1 se ele não foi carregado. |
| `ImTextureID getIconoPorExtension(const std::string & extension) const` | Retorna a textura do ícone que corresponde à extensão de arquivo (comparada em minúsculas): códigos-fonte C/C++/Java, modelos, imagens, áudio, fontes tipográficas, dados e compactados; `.fnep` usa o logotipo e uma extensão desconhecida usa o ícone de arquivo genérico. |
| `ImTextureID getIconoComponente(const std::string & rutaRelativa)` | Retorna a textura do ícone de componente indicado por seu caminho relativo à pasta de imagens, carregando-a e salvando-a em cache na primeira vez. |
| `static ImTextureID aImTexture(Rendering::Backend::Handle handle)` | Converte um handle de textura do backend no `ImTextureID` usado pelo ImGui, solicitando o descritor ao backend ativo. Retorna `ImTextureID_Invalid` se o handle for inválido ou se o backend não fornecer descritor. |
| `static Rendering::Backend::Handle cargarPNG(const char * nombrePNG)` | Carrega um PNG da pasta de imagens como textura do backend descartando suas dimensões; delega para a sobrecarga com largura e altura. |
| `static Rendering::Backend::Handle cargarPNG(const char * nombrePNG,int * ancho,int * alto)` | Resolve o caminho do PNG com `RutasIconos`, decodifica-o em RGBA com stb_image, cria uma textura 2D com mipmaps no backend ativo e escreve largura e altura. Retorna o handle, ou `kInvalidHandle` (com mensagem em `stderr`) se o arquivo não existir, não for decodificado ou a textura não for criada. |
| `ImTextureID obtenerIcono(const std::string & rutaRelativa) const` | Retorna a textura do ícone desse caminho relativo a partir do cache; se não constar nele, carrega-a e a guarda. Os caminhos que falham são lembrados para não serem tentados novamente e retornam `ImTextureID_Invalid`, assim como um caminho vazio. |

## [`Herramientas/IconosGUI/ReglaIconoCatalogo.h`](../../FunshiEngineGL/src/Herramientas/IconosGUI/ReglaIconoCatalogo.h)

### `class ReglaIconoCatalogo`

Implementação de `IReglaIcono` que obtém o caminho do ícone declarado por cada componente em `CatalogoComponentes`, aceitando também os aliases de nome que o catálogo reconhece.

| Função | Descrição |
|---|---|
| `std::string rutaIconoPara(const std::string & tipo) const override` | Busca o tipo em `CatalogoComponentes` e retorna o campo `icono` de seu descritor, ou uma string vazia se o tipo não estiver registrado. |

## [`Herramientas/IconosGUI/RutasIconos.h`](../../FunshiEngineGL/src/Herramientas/IconosGUI/RutasIconos.h)

### Funções livres e internas

| Função | Descrição |
|---|---|
| `inline std::string directorioEjecutable()` | Retorna o diretório do executável com separador final, obtido com `GetModuleFileNameA` no Windows ou `/proc/self/exe` no Linux e calculado uma única vez. Retorna uma string vazia se não for possível determiná-lo. |
| `inline std::vector<std::string> carpetasRecurso(const std::string & sub)` | Retorna as pastas candidatas para a subpasta de recursos `sub` (por exemplo `Imagenes` ou `Fuentes`) em ordem de prioridade: primeiro relativas ao diretório do executável e depois ao diretório de trabalho, com vários prefixos `../` e `FunshiEngineGL/`. |
| `inline std::vector<std::string> carpetasImagenes()` | Retorna as pastas candidatas da subpasta `Imagenes`. |
| `inline std::string resolverRecurso(const std::string & sub,const std::string & nombreRelativo)` | Retorna o caminho real do arquivo `nombreRelativo` dentro da primeira pasta candidata de `sub` onde ele existe, testando primeiro a última pasta encontrada para essa subpasta (cache protegido por mutex). Retorna uma string vazia se não existir em nenhuma. |
| `inline std::string resolverRuta(const std::string & nombreRelativo)` | Retorna o caminho real de um arquivo relativo à pasta `Imagenes`, ou uma string vazia se não existir. |
| `inline bool existe(const std::string & nombreRelativo)` | Retorna `true` se o arquivo relativo à pasta `Imagenes` existir em alguma das pastas candidatas. |

## [`Herramientas/LimitesSerializacion.h`](../../FunshiEngineGL/src/Herramientas/LimitesSerializacion.h)

### Funções livres e internas

| Função | Descrição |
|---|---|
| `inline bool hayContenidoSuficiente(std::istream & in,std::size_t bytes)` | Indica se restam pelo menos `bytes` por ler no stream, medindo a distância até o final com `seekg` e restaurando a posição. Se o stream não permitir sabê-lo, retorna `true`. |
| `template<class T> bool leerLongitud(std::istream & in,T & longitud,std::size_t cota,std::size_t bytesPorElemento,std::size_t minimo=1)` | Lê do binário um comprimento de tipo `T` e o valida: ele deve ficar entre `minimo` e `cota`, e o stream deve conter pelo menos `longitud * bytesPorElemento` bytes. Retorna `false` se a leitura falhar ou se o valor for inválido, deixando o comprimento em 0 se a leitura não foi concluída. |
| `inline bool longitudValida(std::istream & in,std::size_t longitud,std::size_t cota,std::size_t bytesPorElemento)` | Valida um comprimento já lido: retorna `false` se for 0 ou ultrapassar `cota` e, caso contrário, se o stream contém bytes suficientes para `longitud * bytesPorElemento`. |

## [`Herramientas/MaterialPresets.h`](../../FunshiEngineGL/src/Herramientas/MaterialPresets.h)

### Funções livres e internas

| Função | Descrição |
|---|---|
| `static inline void bronze(Material & m)` | Configura o `Material` com os coeficientes ambiente, difuso, especular e brilho do bronze. |
| `static inline void copper(Material & m)` | Configura o `Material` com os coeficientes ambiente, difuso, especular e brilho do cobre. |
| `static inline void chrome(Material & m)` | Configura o `Material` com os coeficientes ambiente, difuso, especular e brilho do cromo. |
| `static inline void brass(Material & m)` | Configura o `Material` com os coeficientes ambiente, difuso, especular e brilho do latão. |
| `static inline void jade(Material & m)` | Configura o `Material` com os coeficientes ambiente, difuso, especular e brilho do jade. |
| `static inline void luz(Material & m)` | Configura o `Material` como fonte de luz visível: ambiente, difuso, especular e brilho em zero e emissão amarela `(1, 1, 0)`. |

## [`Herramientas/PathUtils.h`](../../FunshiEngineGL/src/Herramientas/PathUtils.h)

### Funções livres e internas

| Função | Descrição |
|---|---|
| `inline bool esSeparadorPath(char c)` | Indica se o caractere é separador de caminho para comparar caminhos: `/` e `\` no Windows, apenas `/` nas demais plataformas. |
| `inline bool bytesRutaEquivalentes(char a,char b)` | Indica se dois bytes de caminho são equivalentes: iguais, ambos separadores segundo `esSeparadorPath` ou, somente no Windows, iguais sem diferenciar maiúsculas. |
| `inline std::string::size_type indiceSeparadorFinal(const std::string & ruta)` | Retorna o índice do último separador de caminho de acordo com `esSeparadorPath`, ou `std::string::npos` se o caminho não tiver nenhum. |
| `inline bool rutaBajo(const std::string & ruta,const std::string & prefijo)` | Indica se `ruta` é igual a `prefijo` ou se encontra abaixo dele (o prefixo coincide byte a byte com `bytesRutaEquivalentes` e é seguido de um separador), de modo que `srcA` não cobre `srcAb`. |

## [`Herramientas/TreeGUI/TreeGUI.h`](../../FunshiEngineGL/src/Herramientas/TreeGUI/TreeGUI.h)

### `struct TreeIG::RowResult`

Resultado retornado pelo renderizador de uma linha da árvore: `open` indica se o nó ficou aberto (e seus filhos devem ser percorridos) e `toggled`, se o usuário alternou a seta neste frame.

### Funções livres e internas

| Função | Descrição |
|---|---|
| `template<typename T,typename Fn> void forEachChild(TNodo<T> * node,Fn && fn)` | Invoca `fn` sobre cada filho do nó percorrendo diretamente sua lista interna de filhos; não faz nada se o nó não tiver filhos. |
| `template<typename T,typename Row,typename OpenSet,typename KeyOf> void drawTreeKeyed(ArbolEnlazado<T> * tree,Position<T> * pos,OpenSet & openState,Row && drawRow,KeyOf && keyOf,bool drawRoot=false)` | Percorre em pré-ordem a árvore a partir de `pos` e chama `drawRow(elemento, estabaAbierto)` por nó, com `PushID` por chave inteira ou ponteiro, atualizando `openState` com a chave `keyOf(elemento)` quando a linha é alternada e chamando `TreePop` nos nós abertos. A raiz é tratada como contêiner, exceto com `drawRoot`; omite elementos nulos. |
| `template<typename T,typename Row> void drawTree(ArbolEnlazado<T> * tree,Position<T> * pos,OpenState & openNodes,Row && drawRow)` | Desenha a árvore com `drawTreeKeyed` usando como chave de recolhimento o ponteiro de cada elemento. |

## [`Herramientas/TypeUtils.h`](../../FunshiEngineGL/src/Herramientas/TypeUtils.h)

### Funções livres e internas

| Função | Descrição |
|---|---|
| `std::string demangle(const char * name)` | Retorna o nome legível de um nome de tipo RTTI: no GCC/Clang usa `abi::__cxa_demangle` (ou o nome original se falhar) e no MSVC remove o prefixo de class-key. |
| `std::string nombreSimpleTipo(const std::string & nombre)` | Retorna o nome simples e portável de um tipo: desfaz o mangling com `demangle`, remove o prefixo de class-key e fica com o último componente após `::`. Aceita nomes brutos de `typeid` ou já persistidos. |
| `const std::string & nombreSimpleTipo(const std::type_info & tipo)` | Retorna o nome simples do tipo descrito por `type_info`, o mesmo que `nombreSimpleTipo` dá para o seu `name()`. Calcula-o uma única vez por tipo e o guarda em um cache global seguro entre threads; as consultas seguintes retornam uma referência ao nome guardado, válida durante toda a execução, sem desembaralhar nem copiar. |

## [`Herramientas/TypeUtils.cpp`](../../FunshiEngineGL/src/Herramientas/TypeUtils.cpp)

### `struct (anônimo)::CacheNombresTipo`

Cache global de nomes simples de tipo: um `std::shared_mutex` e um mapa do nome bruto de `typeid()` para o nome simples. Nunca é destruído, então pode ser consultado durante o encerramento do programa.

### `struct (anônimo)::EntradaAtajoNombre`

Entrada do atalho por thread de `nombreSimpleTipo`: o endereço do `type_info`, o nome bruto guardado no cache global e o nome simples. O atalho é um array `thread_local` de 64 entradas indexado pelo endereço do `type_info`; cada acerto é confirmado comparando o nome bruto.

### Funções livres e internas

| Função | Descrição |
|---|---|
| `void quitarPrefijoClassKey(std::string & nombre)` | Remove do início do nome o primeiro prefixo de class-key que encontrar (`class `, `struct `, `union ` ou `enum `), modificando a string recebida. |
| `CacheNombresTipo & cacheNombresTipo()` | Retorna o cache global de nomes de tipo, criado no primeiro uso e nunca destruído. |
| `const std::pair<const std::string,std::string> & buscarOCalcularNombre(const std::type_info & tipo)` | Procura o tipo no cache global pelo seu nome bruto com um bloqueio de leitura; se não estiver, calcula o seu nome simples e o insere com um bloqueio de escrita. Retorna a entrada (nome bruto, nome simples), cujas referências são estáveis. |
