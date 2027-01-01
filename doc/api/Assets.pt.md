# Referência da API — Assets

[Español](Assets.md) · [English](Assets.en.md) · **Português** · [Русский](Assets.ru.md) · [Deutsch](Assets.de.md) · [日本語](Assets.ja.md)

Carrega, armazena em cache e descreve os recursos do projeto em CPU, sem depender do OpenGL: malhas (`Mesh`, `AssetManager`, `AssimpMeshLoader`), imagens (`Image`, `TextureManager`, `StbImageLoader`), tilesets, primitivas geométricas e a tela editável de sprites. Inclui utilitários de caminhos (`AssetPath`), a classificação de arquivos por tipo (`TiposArchivo`) e as exceções lançadas quando um recurso falta ou não pode ser carregado.

Cada arquivo de `FunshiEngineGL/src/` aparece com suas classes, structs, uniões e enums; abaixo de cada tipo, uma tabela com todas as suas funções membro. As funções que não pertencem a um tipo (livres, de um namespace ou internas do arquivo) são listadas no final de cada arquivo.

## [`Assets/AssetException.h`](../../FunshiEngineGL/src/Assets/AssetException.h)

### `class AssetNotFoundException`

Exceção derivada de `RuntimeException` lançada quando é solicitado um asset que não existe ou não pode ser localizado (por exemplo, `AssetManager::getMesh` sem loader registrado).

| Função | Descrição |
|---|---|
| `explicit AssetNotFoundException(const std::string & assetPath)` | Constrói a exceção com a mensagem "Asset no encontrado: " seguida de `assetPath` e o nome de tipo `AssetNotFoundException`. |

### `class AssetLoadException`

Exceção derivada de `RuntimeException` que indica que um asset foi localizado, mas seu carregamento falhou (arquivo corrompido, formato não suportado ou geometria vazia).

| Função | Descrição |
|---|---|
| `explicit AssetLoadException(const std::string & assetPath,const std::string & detail="")` | Constrói a exceção com a mensagem "No se pudo cargar el asset '<ruta>'", à qual acrescenta ": " e `detail` quando este não é vazio. |

## [`Assets/AssetPath.h`](../../FunshiEngineGL/src/Assets/AssetPath.h)

### Funções livres e internas

| Função | Descrição |
|---|---|
| `inline std::string normalize(std::string path)` | Normaliza um caminho: converte `\` em `/`, colapsa barras repetidas e remove a barra final, preservando o prefixo UNC `//` e a raiz de unidade `C:/`. Os caminhos com prefixo `\\?\` ou `\\.\` são retornados sem alterações. |
| `inline std::string lowercase(std::string s)` | Retorna uma cópia da string com todos os seus caracteres convertidos em minúsculas com `std::tolower`. |
| `inline std::string extension(const std::string & path)` | Retorna a extensão do caminho normalizado, sem o ponto e em minúsculas (por exemplo `obj`), ou uma string vazia se o último componente não tiver ponto. |
| `inline bool hasExtension(const std::string & path,const std::string & ext)` | Retorna `true` se a extensão de `path` coincide com `ext` sem diferenciar maiúsculas de minúsculas. |
| `inline std::string join(const std::string & base,const std::string & rel)` | Une um caminho base com um relativo inserindo `/` e normaliza o resultado; se algum dos dois for vazio, retorna o outro normalizado. |
| `inline bool isAbsolute(const std::string & path)` | Retorna `true` se o caminho normalizado for absoluto de acordo com `std::filesystem::path::is_absolute`. |
| `inline std::string basename(const std::string & path)` | Retorna o nome do último componente do caminho sem sua extensão (por exemplo, `models/cubo.obj` resulta em `cubo`). |

## [`Assets/Imagenes/Image.h`](../../FunshiEngineGL/src/Assets/Imagenes/Image.h)

### `struct Image`

Imagem decodificada na CPU, independente de OpenGL, com largura, altura, canais (sempre 4, RGBA8) e o vetor de pixels. É gerada pelos `ITextureLoader`, compartilhada por `TextureManager` entre materiais e enviada à GPU pelo renderer como `TextureGL`; cada instância tem um `idInstancia` único.

| Função | Descrição |
|---|---|
| `static std::uint64_t generarIdInstancia()` | Retorna um identificador único e crescente para uma nova instância de `Image`, obtido de um contador atômico estático que começa em 1. |
| `bool isEmpty() const` | Retorna `true` se a imagem não tem pixels. |

## [`Assets/Imagenes/LienzoSprite.h`](../../FunshiEngineGL/src/Assets/Imagenes/LienzoSprite.h)

### `struct ColorPixel`

Cor RGBA de 8 bits por canal usada por `LienzoSprite`; por padrão é branco opaco (255, 255, 255, 255).

| Função | Descrição |
|---|---|
| `bool operator ==(const ColorPixel & o) const` | Retorna `true` se os quatro canais (r, g, b, a) são iguais aos de `o`. |
| `bool operator !=(const ColorPixel & o) const` | Retorna `true` se algum canal difere de `o`; é a negação de `operator==`. |

### `class LienzoSprite`

Tela de pixels RGBA na CPU para o editor de sprites, com até 2048 px por lado. Oferece ferramentas de pincel, linha, retângulo, elipse, balde, espelhamento, rotação e redimensionamento, um histórico de desfazer/refazer de até 50 passos, carregamento de imagens com stb_image e salvamento em PNG com miniz; mantém um contador de versão e uma marca de modificação.

| Função | Descrição |
|---|---|
| `LienzoSprite() = default` | Construtor padrão: deixa uma tela vazia (0x0, sem pixels nem histórico), que `valido()` informa como não válida. |
| `bool crearNuevo(int ancho,int alto,ColorPixel relleno={0, 0, 0, 0})` | Cria uma tela de `ancho` x `alto` preenchida com `relleno` (transparente por padrão), esvazia o histórico, incrementa a versão e a marca como modificada. Retorna `false` sem alterações se alguma dimensão for menor que 1 ou maior que 2048. |
| `bool cargarDesdeArchivo(const std::string & rutaAbsoluta,std::string & error)` | Decodifica a imagem de `rutaAbsoluta` para RGBA com stb_image, substitui o conteúdo da tela, esvazia o histórico e a deixa como não modificada. Retorna `false` e descreve o motivo em `error` se não for possível decodificá-la ou se ela exceder 2048 px por lado. |
| `bool guardarPng(const std::string & rutaAbsoluta,std::string & error) const` | Codifica a tela como PNG em memória com miniz, cria as pastas de destino que faltarem e escreve o arquivo em `rutaAbsoluta`. Retorna `false` com o motivo em `error` se a tela for vazia ou se a codificação, a criação de pastas ou a escrita falharem. |
| `int ancho() const` | Retorna a largura da tela em pixels. |
| `int alto() const` | Retorna a altura da tela em pixels. |
| `bool valido() const` | Retorna `true` se a tela tiver largura e altura positivas e um buffer de pixels não vazio. |
| `const std::vector<std::uint8_t> & pixeles() const` | Retorna uma referência constante ao buffer de pixels RGBA, linha por linha a partir da superior. |
| `std::uint64_t version() const` | Retorna o contador de versão, que é incrementado a cada modificação do conteúdo; serve para detectar quando reenviar a textura. |
| `bool modificado() const` | Retorna `true` se a tela tem alterações posteriores ao último salvamento ou carregamento. |
| `void marcarGuardado()` | Limpa a marca de modificado, indicando que o conteúdo atual já foi salvo. |
| `ColorPixel obtenerPixel(int x,int y) const` | Retorna a cor do pixel (`x`, `y`), ou transparente (0, 0, 0, 0) se a tela não for válida ou se a coordenada ficar fora do intervalo. |
| `void pintarPixel(int x,int y,ColorPixel color)` | Pinta um único pixel com `color` se ele ficar dentro da tela e sua cor atual for diferente; nesse caso, incrementa a versão e marca a tela como modificada. |
| `void pintarPincel(int cx,int cy,int radioPx,ColorPixel color,bool simetriaH=false,bool simetriaV=false)` | Pinta um bloco quadrado de lado `radioPx` (limitado entre 1 e 32) centralizado em (`cx`, `cy`) e o replica em espelho horizontal, vertical ou ambos de acordo com `simetriaH` e `simetriaV`. Incrementa a versão e marca a tela como modificada. |
| `void dibujarLinea(int x0,int y0,int x1,int y1,int radioPx,ColorPixel color,bool simetriaH=false,bool simetriaV=false)` | Percorre a linha entre (`x0`, `y0`) e (`x1`, `y1`) com o algoritmo de Bresenham e aplica `pintarPincel` em cada ponto com o tamanho e as simetrias indicados. |
| `void dibujarRectangulo(int x0,int y0,int x1,int y1,bool relleno,int grosor,ColorPixel color)` | Desenha o retângulo delimitado pelas duas quinas, recortado à tela, preenchido ou apenas com uma borda de `grosor` pixels (mínimo 1). Incrementa a versão e marca a tela como modificada. |
| `void dibujarElipse(int x0,int y0,int x1,int y1,bool relleno,ColorPixel color)` | Desenha a elipse inscrita no retângulo das duas quinas, preenchida ou como contorno de aproximadamente um pixel, avaliando a equação normalizada da elipse em cada pixel. Incrementa a versão e marca a tela como modificada. |
| `int rellenarCubeta(int x,int y,ColorPixel nuevoColor)` | Preenche por inundação (BFS com vizinhança de 4) a região contígua da cor do pixel (`x`, `y`) com `nuevoColor`. Retorna a quantidade de pixels pintados, ou 0 se a coordenada for inválida ou a cor já coincidir. |
| `void voltearHorizontal()` | Salva um snapshot no histórico e espelha a tela da esquerda para a direita; incrementa a versão e a marca como modificada. |
| `void voltearVertical()` | Salva um snapshot no histórico e espelha a tela de cima para baixo; incrementa a versão e a marca como modificada. |
| `void rotar90Horario()` | Salva um snapshot e gira a tela 90° no sentido horário, trocando largura e altura; incrementa a versão e a marca como modificada. |
| `void limpiarRectangulo(int x0,int y0,int x1,int y1)` | Guarda um snapshot e pinta de transparente (0, 0, 0, 0) o retângulo preenchido delimitado pelos dois cantos. |
| `bool redimensionar(int nuevoAncho,int nuevoAlto,bool reescalarVecino=false)` | Altera o tamanho da tela guardando antes um snapshot: recorta ou amplia com transparente a partir do canto superior esquerdo, ou reescala por vizinho mais próximo se `reescalarVecino` for `true`. Retorna `false` se a tela não for válida ou se o tamanho ficar fora de 1..2048, e `true` sem alterações se o tamanho for o mesmo. |
| `void guardarSnapshot()` | Empilha o estado atual (dimensões e pixels) na pilha de desfazer, descarta o mais antigo se forem ultrapassadas 50 entradas e esvazia a pilha de refazer. Não faz nada se a tela não for válida. |
| `bool puedeDeshacer() const` | Retorna `true` se há pelo menos um snapshot na pilha de desfazer. |
| `bool puedeRehacer() const` | Retorna `true` se há pelo menos um snapshot na pilha de refazer. |
| `bool deshacer()` | Move o estado atual para a pilha de refazer e restaura o último snapshot de desfazer; incrementa a versão e marca a tela como modificada. Retorna `false` se não houver nada para desfazer. |
| `bool rehacer()` | Move o estado atual para a pilha de desfazer e restaura o último snapshot de refazer; incrementa a versão e marca a tela como modificada. Retorna `false` se não houver nada para refazer. |
| `void escribirCrudo(int x,int y,ColorPixel c)` | Escreve a cor no pixel (`x`, `y`) sem alterar a versão nem a marca de modificado; ignora coordenadas fora da tela. |

### `struct LienzoSprite::Snapshot`

Estado salvo da tela para o histórico de desfazer/refazer: largura, altura e cópia completa dos pixels RGBA.

## [`Assets/Imagenes/StbImageLoader.h`](../../FunshiEngineGL/src/Assets/Imagenes/StbImageLoader.h)

### `class StbImageLoader`

Implementação de `ITextureLoader` baseada em stb_image: decodifica imagens para RGBA de 4 canais e as inverte verticalmente para que a primeira linha fique embaixo, como o OpenGL espera.

| Função | Descrição |
|---|---|
| `static void voltearVertical(Image & imagen)` | Inverte a ordem das linhas da imagem sobre uma cópia de seus pixels, sem usar a opção global do stb_image. Não faz nada se as dimensões não forem positivas ou se o buffer for menor que largura x altura x 4. |
| `std::shared_ptr<Image> load(const std::string & path) override` | Decodifica o arquivo de `path` para RGBA com `stbi_load`, copia-o em uma nova `Image` invertida verticalmente e a retorna. Lança `TextureLoadException` com o motivo do stb_image se o arquivo não existir ou não puder ser decodificado. |
| `static bool dimensiones(const std::string & path,int & ancho,int & alto)` | Lê apenas o cabeçalho do arquivo com `stbi_info` e escreve sua largura e altura em pixels. Retorna `false`, sem modificar as saídas, se o arquivo não existir ou seu formato não puder ser sondado; não lança exceções. |

## [`Assets/Imagenes/TextureException.h`](../../FunshiEngineGL/src/Assets/Imagenes/TextureException.h)

### `class TextureNotFoundException`

Exceção derivada de `RuntimeException` lançada por `TextureManager` quando é solicitada uma textura que não se encontra no cache e não há loader para carregá-la.

| Função | Descrição |
|---|---|
| `explicit TextureNotFoundException(const std::string & texturePath)` | Constrói a exceção com a mensagem "Textura no encontrada: " seguida de `texturePath` e o nome de tipo `TextureNotFoundException`. |

### `class TextureLoadException`

Exceção derivada de `RuntimeException` que indica que uma imagem foi localizada, mas não pôde ser decodificada ou resultou vazia.

| Função | Descrição |
|---|---|
| `TextureLoadException(const std::string & texturePath,const std::string & detail="")` | Constrói a exceção com a mensagem "No se pudo cargar la textura '<ruta>'", à qual acrescenta ": " e `detail` quando não é vazio. |

## [`Assets/Imagenes/TextureManager.h`](../../FunshiEngineGL/src/Assets/Imagenes/TextureManager.h)

### `class ITextureLoader`

Interface de carregamento de imagens do disco que `TextureManager` recebe por injeção. `StbImageLoader` a implementa com stb_image; os testes sem contexto gráfico podem usar implementações próprias.

| Função | Descrição |
|---|---|
| `virtual ~ITextureLoader() = default` | Destrutor virtual padrão. |
| `virtual std::shared_ptr<Image> load(const std::string & path) = 0` | Função virtual pura: deve retornar a imagem decodificada em RGBA do arquivo de `path` ou lançar `TextureLoadException` se falhar. |

### `class TextureManager`

Registro central de imagens na CPU indexado por caminho normalizado: solicitar o mesmo caminho retorna a mesma `Image` compartilhada, de modo que cada arquivo é decodificado uma única vez. Usa um `ITextureLoader` injetado, mantém um contador de versão que muda a cada inclusão, remoção ou invalidação e não expõe OpenGL; não é copiável, mas é movível.

| Função | Descrição |
|---|---|
| `explicit TextureManager(std::unique_ptr<ITextureLoader> loader=nullptr)` | Constrói o registro vazio assumindo a posse de `loader`, que pode ser `nullptr`. |
| `~TextureManager() = default` | Destrutor padrão: libera as referências às imagens em cache e o loader. |
| `TextureManager(const TextureManager &) = delete` | Construtor de cópia excluído: `TextureManager` não pode ser copiado. |
| `TextureManager & operator =(const TextureManager &) = delete` | Operador de atribuição por cópia excluído: `TextureManager` não pode ser copiado. |
| `TextureManager(TextureManager &&) = default` | Construtor de movimento padrão (`noexcept`): transfere o cache, o loader e a versão. |
| `TextureManager & operator =(TextureManager &&) = default` | Operador de atribuição por movimento padrão (`noexcept`). |
| `std::shared_ptr<const Image> getTexture(const std::string & path)` | Retorna a imagem em cache para o caminho normalizado ou, se não houver, carrega-a com o loader e a guarda no cache. Lança `TextureNotFoundException` se não houver loader e `TextureLoadException` se o loader falhar ou retornar uma imagem vazia. |
| `void putTexture(const std::string & path,std::shared_ptr<Image> image)` | Insere ou substitui a imagem associada ao caminho normalizado e incrementa a versão. Lança `TextureLoadException` se a imagem for nula ou vazia. |
| `bool containsTexture(const std::string & path) const` | Retorna `true` se houver uma imagem em cache para o caminho normalizado. |
| `size_t textureCount() const` | Retorna a quantidade de imagens em cache. |
| `void removeTexture(const std::string & path)` | Remove do cache a imagem do caminho normalizado, se existir, e incrementa a versão. |
| `void invalidarTextura(const std::string & path)` | Remove a imagem do cache e incrementa a versão para que a próxima requisição volte a lê-la do disco e os renderers recarreguem sua textura de GPU; usado após editar e salvar uma imagem. |
| `std::uint64_t version() const` | Retorna o contador monotônico de alterações do cache (inserções, remoções e invalidações). |
| `void clearUnusedTextures()` | Remove do cache as imagens referenciadas apenas pelo próprio registro (`use_count() == 1`) e incrementa a versão se removeu alguma. |
| `void conservarSolo(const std::unordered_set<std::string> & rutasActivas)` | Remove as imagens sem usuários externos cujo caminho normalizado não consta em `rutasActivas`, conservando as que continuam em uso ou fazem parte do conjunto; incrementa a versão se removeu alguma. |
| `void setLoader(std::unique_ptr<ITextureLoader> loader)` | Substitui o loader usado para carregar imagens que não se encontram em cache. |
| `const ITextureLoader * loader() const` | Retorna um ponteiro não proprietário para o loader atual, ou `nullptr` se não houver nenhum. |

## [`Assets/Mallas/AssetManager.h`](../../FunshiEngineGL/src/Assets/Mallas/AssetManager.h)

### `class IMeshLoader`

Interface de carregamento de malhas do disco que `AssetManager` recebe por injeção. `AssimpMeshLoader` a implementa com Assimp; os testes sem contexto gráfico podem usar implementações próprias.

| Função | Descrição |
|---|---|
| `virtual ~IMeshLoader() = default` | Destrutor virtual padrão. |
| `virtual std::shared_ptr<Mesh> load(const std::string & path) = 0` | Função virtual pura: deve retornar a malha carregada de `path` ou lançar `AssetLoadException` se falhar. |

### `class AssetManager`

Registro central de malhas na CPU indexado por caminho normalizado: solicitar o mesmo caminho retorna a mesma `Mesh` compartilhada, assim o arquivo é analisado uma única vez. Usa um `IMeshLoader` injetado, lembra os caminhos cujo carregamento falhou para não repetir a E/S e permite recarregar uma malha sem invalidar quem conserva a anterior; não é copiável, mas é movível.

| Função | Descrição |
|---|---|
| `explicit AssetManager(std::unique_ptr<IMeshLoader> loader=nullptr)` | Constrói o registro vazio assumindo a posse de `loader`, que pode ser `nullptr`. |
| `~AssetManager() = default` | Destrutor padrão: libera as referências às malhas, o registro de falhas e o loader. |
| `AssetManager(const AssetManager &) = delete` | Construtor de cópia excluído: `AssetManager` não pode ser copiado. |
| `AssetManager & operator =(const AssetManager &) = delete` | Operador de atribuição por cópia excluído: `AssetManager` não pode ser copiado. |
| `AssetManager(AssetManager &&) = default` | Construtor de movimento padrão (`noexcept`): transfere o cache, as falhas registradas e o loader. |
| `AssetManager & operator =(AssetManager &&) = default` | Operador de atribuição por movimento padrão (`noexcept`). |
| `std::shared_ptr<const Mesh> getMesh(const std::string & path)` | Retorna a malha em cache para o caminho normalizado ou a carrega com o loader e a salva. Se o caminho já tinha falhado, relança `AssetLoadException` sem acessar o disco; lança `AssetNotFoundException` sem loader, e registra o motivo e relança se o carregamento falhar ou a malha resultar vazia. |
| `void putMesh(const std::string & path,std::shared_ptr<Mesh> mesh)` | Insere ou substitui a malha do caminho normalizado e apaga a falha registrada para esse caminho. Lança `AssetLoadException` se a malha for nula ou vazia. |
| `bool containsMesh(const std::string & path) const` | Retorna `true` se houver uma malha em cache para o caminho normalizado. |
| `size_t meshCount() const` | Retorna a quantidade de malhas no cache. |
| `void removeMesh(const std::string & path)` | Remove do cache a malha do caminho normalizado e esquece sua falha registrada, se houver. |
| `void clearUnusedMeshes()` | Remove do cache as malhas referenciadas apenas pelo próprio registro (`use_count() == 1`). |
| `void clearFailedMeshes()` | Esquece todas as falhas de carregamento registradas, de modo que esses caminhos voltam a ser tentados no próximo `getMesh`. |
| `bool hasFailedMesh(const std::string & path) const` | Retorna `true` se o caminho normalizado tem uma falha de carregamento registrada. |
| `size_t failedMeshCount() const` | Retorna a quantidade de caminhos com falha de carregamento registrada. |
| `void reloadMesh(const std::string & path)` | Esquece a falha do caminho e recarrega a malha com o loader, substituindo a entrada de cache por um `Mesh` novo; quem mantém o anterior continua com dados válidos. Se o caminho não estava em cache, faz a carga inicial com `getMesh`; lança `AssetLoadException` se não houver loader. |
| `void setLoader(std::unique_ptr<IMeshLoader> loader)` | Substitui o loader e esquece todas as falhas registradas para que os caminhos possam ser tentados novamente. |
| `const IMeshLoader * loader() const` | Retorna um ponteiro não proprietário para o loader atual, ou `nullptr` se não houver nenhum. |

## [`Assets/Mallas/AssimpMeshLoader.h`](../../FunshiEngineGL/src/Assets/Mallas/AssimpMeshLoader.h)

### `class AssimpMeshLoader`

Implementação de `IMeshLoader` com Assimp: lê vértices, normais, tangentes, UVs, índices, submalhas por material e, se houver ossos, o esqueleto com suas animações. Sem `FUNSHI_USE_ASSIMP`, o carregamento sempre lança `AssetLoadException`.

| Função | Descrição |
|---|---|
| `std::shared_ptr<Mesh> load(const std::string & path) override` | Importa o arquivo com Assimp (triangulado, normais suaves e tangentes; pré-transforma os vértices se não houver ossos) e constrói um `Mesh` com submalhas por material, influências de ossos normalizadas, esqueleto e clipes. Recalcula normais nulas e registra um diagnóstico se mais da metade das faces estiver invertida; lança `AssetLoadException` se a leitura falhar ou se não houver geometria. |
| `bool puedeLeerFormato(const std::string &)` | Variante compilada quando `FUNSHI_USE_ASSIMP` não é definido: retorna sempre `false`, porque sem Assimp não há formatos 3D importáveis. |
| `static bool puedeLeerFormato(const std::string & path)` | Retorna `true` se o Assimp tem um importador registrado para a extensão do arquivo (consulta `aiIsExtensionSupported`); retorna `false` se o caminho não tiver extensão. |

## [`Assets/Mallas/AssimpMeshLoader.cpp`](../../FunshiEngineGL/src/Assets/Mallas/AssimpMeshLoader.cpp)

### Funções livres e internas

| Função | Descrição |
|---|---|
| `std::string nombreMaterial(const aiScene * scene,unsigned int indice)` | Retorna o nome do material de índice `indice` na cena do Assimp, ou uma string vazia se a cena for nula, se o índice ficar fora do intervalo ou se o material não tiver nome. |
| `glm::mat4 aGlmMat4(const aiMatrix4x4 & m)` | Converte uma `aiMatrix4x4` (por linhas) em uma `glm::mat4` (por colunas), transpondo seus elementos. |
| `void agregarInfluencia(std::array<int,kMaxInfluenciasVertice> & ids,std::array<float,kMaxInfluenciasVertice> & pesos,int boneId,float peso)` | Adiciona a influência de um osso a um vértice: guarda-a na primeira posição livre com peso 0 ou, se não houver, substitui a de menor peso quando o novo peso for maior. Ignora pesos menores ou iguais a 0. |
| `void construirJerarquiaNodos(const aiNode * nodo,int indicePadre,DatosEsqueleto & esqueleto)` | Percorre recursivamente a árvore de nós do Assimp e adiciona a `esqueleto.nodos` cada nó com seu nome, transformação local, índice do pai e índice de osso se seu nome constar em `mapaHuesos`. |
| `void cargarAnimaciones(const aiScene * scene,DatosEsqueleto & esqueleto)` | Converte cada animação da cena em um `ClipEsqueletico` com nome (ou `Animacion_<n>` se não tiver), duração e ticks por segundo (25 por padrão), copiando por canal as chaves de posição, rotação e escala. |

## [`Assets/Mallas/Mesh.h`](../../FunshiEngineGL/src/Assets/Mallas/Mesh.h)

### `struct SubMalla`

Região de uma `Mesh` com material próprio: o nome do material declarado no arquivo e o intervalo contíguo de índices (`indiceInicio`, `indiceCantidad`) que a desenha.

### `struct Mesh`

Geometria de uma malha na CPU, independente de OpenGL: vértices, normais, tangentes, bitangentes, dois conjuntos de UV, índices, submalhas por material e dados opcionais de skinning (ossos por vértice e `DatosEsqueleto`). É gerada pelos loaders ou pelo código procedural, compartilhada por `AssetManager` e enviada à GPU pelo renderer; possui um `idInstancia` único e uma revisão de geometria para malhas editáveis.

| Função | Descrição |
|---|---|
| `static std::uint64_t generarIdInstancia()` | Retorna um identificador único e crescente para uma nova instância de `Mesh`, obtido de um contador atômico estático que começa em 1. |
| `bool isEmpty() const` | Retorna `true` se a malha não tem vértices. |
| `bool hasNormals() const` | Retorna `true` se há exatamente uma normal por vértice, sem verificar se são não nulas. |
| `bool hasValidNormals() const` | Retorna `true` se há uma normal por vértice e pelo menos uma tem magnitude maior que 1e-6. |
| `bool hasTangents() const` | Retorna `true` se há uma tangente e uma bitangente por vértice. |
| `bool hasUvs() const` | Retorna `true` se há exatamente uma coordenada UV por vértice. |
| `bool hasSkinning() const` | Retorna `true` se a malha tem um esqueleto com ossos e listas de identificadores e pesos de osso alinhadas com os vértices. |
| `bool computeNormals(bool soloFaltantes=false)` | Calcula normais por vértice acumulando o produto vetorial de cada triângulo (ponderado pela área) e normalizando; os vértices sem faces ficam com normal nula. Com `soloFaltantes` preenche apenas as normais nulas. Retorna `false` se não houver índices triangulados. |
| `bool computeTangents()` | Calcula tangentes e bitangentes por vértice a partir das posições e UVs de cada triângulo, omitindo faces com área UV degenerada, e as normaliza. Retorna `false` se faltarem UVs, normais ou índices triangulados. |
| `bool computeBounds(vec3 & outMin,vec3 & outMax) const` | Calcula a caixa alinhada aos eixos (AABB) em espaço local e a escreve em `outMin` e `outMax`. Retorna `false` se a malha não tiver vértices. |
| `float proporcionCarasInvertidas() const` | Retorna a proporção (0..1) de triângulos cuja frente, de acordo com a ordem anti-horária, aponta no sentido contrário à soma de suas normais; ignora triângulos degenerados ou com normais nulas e retorna 0 se não houver nenhum mensurável. |
| `const SubMalla * regionDeIndice(unsigned int indice) const` | Retorna a submalha cujo intervalo contém `indice`, ou `nullptr` se nenhuma o contiver (incluindo o caso de uma malha sem submalhas). |

## [`Assets/Mallas/Primitivas2D.h`](../../FunshiEngineGL/src/Assets/Mallas/Primitivas2D.h)

### Funções livres e internas

| Função | Descrição |
|---|---|
| `inline Mesh quad()` | Retorna um `Mesh` chamado `quad2D`: um quadrado de 1x1 centralizado na origem no plano XY (Z = 0), com UVs de (0,0) a (1,1) e dois triângulos; é a malha base do renderer de sprites. |

## [`Assets/Mallas/Primitivas3D.h`](../../FunshiEngineGL/src/Assets/Mallas/Primitivas3D.h)

### Funções livres e internas

| Função | Descrição |
|---|---|
| `inline Mesh esferaUV(int filas=16,int columnas=24,float radio=1.0f)` | Gera uma esfera UV de `radio` com `filas` anéis e `columnas` segmentos: vértices de polo e anéis com normais para fora, UVs em [0,1] e índices triangulados. Retorna uma malha vazia se `filas` < 2, `columnas` < 3 ou `radio` <= 0. |

## [`Assets/Tiles/Tileset.h`](../../FunshiEngineGL/src/Assets/Tiles/Tileset.h)

### `enum TipoColisionTile`

Forma de colisão de um tipo de tile: `Ninguna`, `CajaCompleta`, `Rectangulo` ou `Poligono`, com coordenadas normalizadas em [0,1] e origem no canto superior esquerdo.

### `struct PuntoColisionTile`

Vértice de um polígono de colisão de tile, em coordenadas normalizadas [0,1] dentro do tile.

### `struct ColisionTile`

Forma de colisão de um tile: o tipo, os limites do retângulo (`minX`, `minY`, `maxX`, `maxY`) e os vértices do polígono, com coordenadas normalizadas em relação ao tile.

| Função | Descrição |
|---|---|
| `bool tieneColision() const` | Retorna `true` se a forma colide: `false` para `Ninguna`, um retângulo com largura e altura maiores que 1e-4, um polígono com pelo menos 3 vértices e sempre `true` para `CajaCompleta`. |

### `struct Tileset`

Metadados de um tileset para o componente `Tilemap`: caminho da imagem atlas, medidas da imagem e do tile, margem, espaçamento, linhas, colunas, quantidade de tiles e colisão por tile. É carregado e salvo em um subconjunto do JSON do Tiled e não depende de OpenGL; os identificadores de tile começam em 1 (0 é célula vazia).

| Função | Descrição |
|---|---|
| `bool esValido() const` | Retorna `true` se as medidas de imagem e tile e a quantidade de linhas e colunas forem positivas. |
| `bool esSolido(std::uint32_t id) const` | Retorna `true` se o tile `id` (base 1) tiver uma forma de colisão válida ou estiver marcado como sólido; o id 0 nunca é sólido. |
| `ColisionTile colisionDe(std::uint32_t id) const` | Retorna a forma de colisão do tile `id` (base 1): a definida explicitamente, uma caixa completa se estiver apenas marcado como sólido, ou uma colisão `Ninguna` caso contrário ou se `id` for 0. |
| `void fijarColision(std::uint32_t id,const ColisionTile & col)` | Atribui a forma de colisão do tile `id` (base 1), redimensiona os vetores internos para `tileCount` se necessário e atualiza sua marca de sólido. Ignora o id 0 e os ids fora do intervalo. |
| `void uvDeTile(std::uint32_t id,float out[4]) const` | Escreve em `out` a região UV `[u0, v0, u1, v1]` do tile `id` (base 1) conforme margem e espaçamento, com V invertido para a textura virada ao carregar e uma margem interna de meio texel. Deixa (0, 0, 1, 1) se o tileset não for válido ou se o id estiver fora do intervalo. |
| `std::string rutaImagenAbsoluta(const std::string & rutaTilesetAbs) const` | Retorna o caminho absoluto da imagem combinando a pasta de `rutaTilesetAbs` com o caminho relativo `rutaImagen`, ou uma string vazia se não houver imagem. |

### Funções livres e internas

| Função | Descrição |
|---|---|
| `bool cargarTilesetDesdeJson(const std::string & rutaAbsoluta,Tileset & out,std::string & error)` | Lê o JSON de `rutaAbsoluta`, valida imagem e medidas, calcula colunas, linhas e quantidade de tiles e carrega a colisão de cada tile (objeto `collision` ou propriedade `solid`) em `out`. Retorna `false` com o motivo em `error` se o arquivo não abrir, não for JSON válido (registra isso como diagnóstico) ou faltarem campos. |
| `bool guardarTilesetAJson(const std::string & rutaAbsoluta,const Tileset & tileset,std::string & error)` | Escreve o tileset em `rutaAbsoluta` como JSON indentado, preservando os campos existentes do arquivo, atualizando medidas e substituindo `tiles` pelas entradas com colisão (propriedade `solid` e objeto `collision`). Retorna `false` com o motivo em `error` se o caminho ou o tileset não forem válidos ou não for possível escrever. |

## [`Assets/Tiles/Tileset.cpp`](../../FunshiEngineGL/src/Assets/Tiles/Tileset.cpp)

### Funções livres e internas

| Função | Descrição |
|---|---|
| `int leerEntero(const nlohmann::json & objeto,const char * campo,int porDefecto)` | Retorna o valor inteiro do campo `campo` do objeto JSON, ou `porDefecto` se o campo não existir ou não for um inteiro. |
| `float acotarUnitario(float v)` | Limita o valor ao intervalo [0, 1]. |
| `ColisionTile leerColisionJson(const nlohmann::json & colObj)` | Converte o objeto JSON `collision` de um tile em uma `ColisionTile`: `full` gera caixa completa, `rect` um retângulo com coordenadas limitadas a [0,1] e `polygon` um polígono de até 8 pontos (válido com 3 ou mais). Qualquer outro conteúdo gera colisão `Ninguna`. |

## [`Assets/Tiles/TilesetDesdeImagen.h`](../../FunshiEngineGL/src/Assets/Tiles/TilesetDesdeImagen.h)

### Funções livres e internas

| Função | Descrição |
|---|---|
| `std::string rutaTilesetDeImagen(const std::string & rutaImagen)` | Retorna o caminho do tileset associado a uma imagem: o mesmo caminho com a extensão substituída por `.tileset.json`. |
| `bool escribirTilesetDesdeImagen(const std::string & rutaImagen,int anchoImagen,int altoImagen,int anchoTile,int altoTile,std::string & rutaTileset,std::string & error)` | Escreve junto à imagem um tileset JSON com uma grade regular de tiles do tamanho indicado (sem margem nem espaçamento) e retorna seu caminho em `rutaTileset`. Retorna `false` com o motivo em `error` se o tile for inválido ou maior que a imagem, ou se não for possível escrever o arquivo. |

## [`Assets/Tipos/TiposArchivo.h`](../../FunshiEngineGL/src/Assets/Tipos/TiposArchivo.h)

### `enum TipoArchivo`

Classificação de um arquivo do projeto para decidir qual objeto ou componente criar ao soltá-lo na cena ou no inspetor: `Desconocido`, `Prefab`, `Modelo3D`, `Imagen`, `Audio`, `Tileset`, `PerfilParticulas`, `ClipAnimacion`, `GrafoAnimacion`, `InterfazHtml`, scripts C++/Java/Rust/Kotlin e `Proyecto`.

### Funções livres e internas

| Função | Descrição |
|---|---|
| `std::string extension(const std::string & ruta)` | Retorna a extensão do arquivo em minúsculas e incluindo o ponto (por exemplo `.png`), ou uma string vazia se não tiver. |
| `TipoArchivo clasificar(const std::string & ruta)` | Classifica o arquivo por sua extensão em um `TipoArchivo`; para `.json` lê até 4 MiB do arquivo e decide por seu conteúdo com `clasificarJson`, retornando `Desconocido` se não abrir ou exceder esse tamanho. |
| `TipoArchivo clasificarJson(const std::string & texto)` | Classifica um texto JSON por suas chaves: `Tileset` se tiver `tilewidth`, `tileheight` e `image`; `PerfilParticulas` se tiver `vida` e `velocidad`; `GrafoAnimacion` com as listas `estados` e `transiciones`; `ClipAnimacion` com a lista `keyframes`; caso contrário, ou se não for possível analisá-lo, `Desconocido`. |
| `const char * nombre(TipoArchivo tipo)` | Retorna o nome legível do tipo para tooltips e mensagens (por exemplo "Modelo 3D" ou "Perfil de particulas"), ou "Desconocido". |

## [`Assets/Tipos/TiposArchivo.cpp`](../../FunshiEngineGL/src/Assets/Tipos/TiposArchivo.cpp)

### Funções livres e internas

| Função | Descrição |
|---|---|
| `bool esUna(const std::string & ext,std::initializer_list<const char * > lista)` | Retorna `true` se `ext` for igual a alguma das extensões de `lista`. |
