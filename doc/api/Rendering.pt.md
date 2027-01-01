# Referência da API — Rendering

[Español](Rendering.md) · [English](Rendering.en.md) · **Português** · [Русский](Rendering.ru.md) · [Deutsch](Rendering.de.md) · [日本語](Rendering.ja.md)

Cada arquivo de `FunshiEngineGL/src/` aparece com suas classes, structs, uniões e enums; abaixo de cada tipo, uma tabela com todas as suas funções membro. As funções que não pertencem a um tipo (livres, de um namespace ou internas do arquivo) são listadas no final de cada arquivo.

## Rendering/Backend

Camada de abstração gráfica do motor. `IRenderBackend` define o contrato por handles opacos para malhas, lotes de linhas e partículas, texturas 2D, arrays e cubemaps, programas de shaders e uniforms, render targets, mapas de sombras, leitura de pixels e estado do pipeline; `OpenGL3Backend` o implementa sobre OpenGL 3.3 core ou OpenGL ES 3 com funções carregadas por ponteiro, `CapacidadesGrafico` descreve as funções opcionais do contexto real e `CacheEstadoGL` anota o estado de GL que muda a cada desenho para não repetir chamadas.

### [`Rendering/Backend/CacheEstadoGL.h`](../../FunshiEngineGL/src/Rendering/Backend/CacheEstadoGL.h)

#### `class Rendering::Backend::CacheEstadoGL`

Cópia do estado do OpenGL que o backend muda a cada desenho: programa em uso, mescla e sua função, teste e máscara de profundidade, deslocamento de polígonos, unidade de textura ativa e textura vinculada em cada (unidade, alvo) das primeiras 32 unidades. Não chama GL: cada método recebe o valor a fixar, anota-o e retorna `true` só se difere do anotado ou este é desconhecido, isto é, quando a chamada a GL é necessária. Só é válida se toda mudança desse estado passa por ela; é invalidada após código que mexe em GL por conta própria ou num contexto novo.

| Função | Descrição |
|---|---|
| `CacheEstadoGL()` | Constrói a cópia com todo o estado desconhecido. |
| `void invalidar()` | Esquece todo o estado anotado, incluindo a unidade ativa e as texturas: a próxima chamada de cada estado retorna `true`. |
| `bool programa(std::uint32_t nombre)` | Anota o programa em uso (`glUseProgram`); retorna `true` se mudou. |
| `void programaBorrado(std::uint32_t nombre)` | Se `nombre` é o programa anotado, torna-o desconhecido (GL pode reutilizar o nome). |
| `bool mezcla(bool activa)` | Anota se `GL_BLEND` está ativa; retorna `true` se mudou. |
| `bool funcionMezcla(int modo)` | Anota a função de mescla, identificada pelo modo de mescla do backend; retorna `true` se mudou. |
| `bool pruebaProfundidad(bool activa)` | Anota se `GL_DEPTH_TEST` está ativo; retorna `true` se mudou. |
| `bool mascaraProfundidad(bool escribe)` | Anota o valor de `glDepthMask`; retorna `true` se mudou. |
| `bool desplazamiento(bool activo)` | Anota se `GL_POLYGON_OFFSET_FILL` está ativo; retorna `true` se mudou. |
| `bool valoresDesplazamiento(float factor,float unidades)` | Anota o fator e as unidades de `glPolygonOffset`; retorna `true` se algum mudou. |
| `bool unidadActiva(int unidad)` | Anota a unidade de textura ativa (`glActiveTexture`); retorna `true` se mudou. |
| `bool textura(ObjetivoTextura objetivo,std::uint32_t nombre)` | Anota a textura vinculada no alvo da unidade ativa (`glBindTexture`), também para as criações e envios que vinculam nela; retorna `true` se mudou. Com a unidade ativa desconhecida ou fora das anotadas retorna `true` sem anotar. |
| `void texturaBorrada(std::uint32_t nombre)` | Torna desconhecidos as unidades e alvos que tinham a textura `nombre` vinculada. |
| `static bool cambiarBool(int & anotado,bool valor)` | Anota um estado booleano e retorna `true` se diferia do anotado. |

#### `enum Rendering::Backend::CacheEstadoGL::ObjetivoTextura`

Alvo de vínculo de uma textura dentro de uma unidade: `Textura2D`, `Cubo` ou `Arreglo2D`; cada um é anotado separadamente.

### [`Rendering/Backend/CapacidadesGrafico.h`](../../FunshiEngineGL/src/Rendering/Backend/CapacidadesGrafico.h)

#### `struct Rendering::CapacidadesGrafico`

Capacidades reais do contexto gráfico: versão maior e menor, se é OpenGL ES e se há compute shaders, desenho indireto, desenho múltiplo de intervalos e leitura assíncrona com fences e PBO. Sem contexto, todos os campos ficam em `false`/0; é usado para escolher caminhos opcionais da renderização e nas estatísticas.

### [`Rendering/Backend/GLFuncs.h`](../../FunshiEngineGL/src/Rendering/Backend/GLFuncs.h)

#### Funções livres e internas

| Função | Descrição |
|---|---|
| `template<typename T> inline void cargarFuncion(const char * nombre,T & destino)` | Se o ponteiro `destino` for nulo, resolve-o por nome com `eglGetProcAddress` no OpenGL ES ou `glfwGetProcAddress` no desktop. |
| `inline bool init()` | Resolve os ponteiros das funções do OpenGL que o backend usa (atribuição direta no OpenGL ES, carregamento por nome no desktop) e retorna `true` somente se todas as obrigatórias foram resolvidas; o resultado fica em `inicializado`. |
| `inline bool available()` | Indica se o último carregamento de funções do OpenGL resolveu todas as obrigatórias. |
| `inline bool instanciadoDisponible()` | Indica se as funções de desenho instanciado ficam disponíveis (divisor de atributos, desenho instanciado e desabilitar atributos). |
| `inline bool lecturaAsincronaDisponible()` | Indica se as funções de leitura assíncrona (fences e mapeamento de buffers) ficam disponíveis. |

### [`Rendering/Backend/IRenderBackend.h`](../../FunshiEngineGL/src/Rendering/Backend/IRenderBackend.h)

#### `struct Rendering::Backend::MeshData`

Geometria na CPU para enviar à GPU: ponteiros e quantidades de vértices, normais, UV, tangentes, bitangentes, índices e, opcionalmente, identificadores e pesos de ossos (4 floats por vértice) para skinning.

#### `enum Rendering::Backend::TextureFilter`

Filtro de amostragem de texturas 2D: `Linear` (suavizado, padrão) ou `Nearest` (bordas nítidas para pixel art).

#### `enum Rendering::Backend::TextureFormat`

Formato de pixel de uma imagem 2D: `RGBA8` (4 bytes, cor), `R8` (1 byte, máscaras) ou `R16` (um `uint16_t`, alturas que o shader lê em [0, 1]).

#### `struct Rendering::Backend::Image2D`

Imagem na CPU para criar ou atualizar texturas 2D: largura, altura, ponteiro para os pixels, formato, se são gerados mipmaps, filtro e se é ajustada à borda.

#### `enum Rendering::Backend::DepthFunc`

Função de comparação de profundidade exposta pela interface: `Less` (a base do pipeline) ou `LessEqual` (aceita fragmentos no plano distante, usada para o fundo do Skybox).

#### `enum Rendering::Backend::BlendMode`

Modo de mescla de um lote: `Alpha` (mescla normal com o que estiver abaixo) ou `Additive` (soma a cor).

#### `class Rendering::Backend::IRenderBackend`

Contrato do backend gráfico: cria e destrói recursos de GPU por handles opacos (malhas, lotes de linhas e partículas, texturas 2D, arrays, cubemaps, programas, render targets e alvos de profundidade), desenha com o pipeline programável e controla o estado do framebuffer. É implementado por `OpenGL3Backend`; os consumidores do motor não usam a API gráfica diretamente.

| Função | Descrição |
|---|---|
| `virtual ~IRenderBackend() = default` | Destrutor virtual padrão. |
| `virtual bool init() = 0` | Método virtual puro: carrega as funções da API gráfica e retorna `false` se o pipeline moderno não estiver disponível. |
| `virtual bool available() const = 0` | Método virtual puro: indica se o backend ficou inicializado e utilizável. |
| `virtual void shutdown()` | Libera os recursos internos do backend enquanto o contexto gráfico continua vivo; a implementação padrão não faz nada. |
| `virtual Handle createMesh(const MeshData & data) = 0` | Método virtual puro: envia a geometria de `data` para a GPU e retorna o handle da malha. |
| `virtual void destroyMesh(Handle mesh) = 0` | Método virtual puro: libera a malha do handle informado. |
| `virtual void drawMesh(Handle mesh,unsigned int firstIndex,unsigned int indexCount) = 0` | Método virtual puro: desenha `indexCount` índices da malha a partir de `firstIndex`. |
| `virtual void drawMeshRangos(Handle mesh,const unsigned int * inicios,const unsigned int * cantidades,unsigned int rangos)` | Desenha vários intervalos de índices da mesma malha; a implementação padrão chama `drawMesh` uma vez por intervalo. |
| `virtual bool soportaInstanciado() const` | Indica se o backend admite desenho instanciado; por padrão retorna `false`. |
| `virtual CapacidadesGrafico capacidades() const` | Retorna as capacidades reais do contexto gráfico; por padrão, todas desligadas. |
| `virtual void drawMeshInstanced(Handle,const float *,unsigned int,unsigned int,unsigned int)` | Desenha `cantidad` instâncias de um intervalo da malha com as matrizes de modelo informadas (16 floats por instância); a implementação padrão não faz nada. |
| `virtual Handle createLineBatch(const float * vertices,std::size_t vertexCount) = 0` | Método virtual puro: cria um lote de linhas com os vértices expandidos por `LineBuilder` (12 floats por vértice) e retorna seu handle. |
| `virtual void destroyLineBatch(Handle batch) = 0` | Método virtual puro: libera o lote de linhas. |
| `virtual void updateLineBatch(Handle batch,const float * vertices,std::size_t vertexCount) = 0` | Método virtual puro: volta a enviar os vértices do lote de linhas existente. |
| `virtual void drawLineBatch(Handle batch,unsigned int vertexCount) = 0` | Método virtual puro: desenha `vertexCount` vértices do lote de linhas como triângulos. |
| `virtual Handle createParticulasBatch(const float * vertices,std::size_t vertexCount) = 0` | Método virtual puro: cria um lote de partículas com os vértices de `ParticulasBuilder` (9 floats por vértice: posição, UV e RGBA) e retorna seu handle. |
| `virtual void destroyParticulasBatch(Handle batch) = 0` | Método virtual puro: libera o lote de partículas. |
| `virtual void updateParticulasBatch(Handle batch,const float * vertices,std::size_t vertexCount) = 0` | Método virtual puro: volta a enviar os vértices do lote de partículas existente. |
| `virtual void drawParticulasBatch(Handle batch,unsigned int vertexCount) = 0` | Método virtual puro: desenha `vertexCount` vértices do lote de partículas como triângulos. |
| `virtual Handle createTexture2D(const Image2D & image) = 0` | Método virtual puro: cria uma textura 2D a partir da imagem e retorna seu handle. |
| `virtual void destroyTexture2D(Handle texture) = 0` | Método virtual puro: libera a textura 2D. |
| `virtual void bindTexture2D(Handle texture,int unit) = 0` | Método virtual puro: vincula a textura 2D na unidade de textura `unit`. |
| `virtual void updateTexture2D(Handle texture,const Image2D & image) = 0` | Método virtual puro: reescreve o conteúdo de uma textura 2D; se as dimensões coincidirem, envia os pixels sem realocar o armazenamento e, se mudarem, realoca-o. |
| `virtual void updateTexture2DRegion(Handle texture,int x,int y,const Image2D & image) = 0` | Método virtual puro: reescreve um retângulo de uma textura 2D a partir de (`x`, `y`) com os pixels da imagem no formato da textura. |
| `virtual Handle createTexture2DArray(const DescArregloTexturas2D &)` | Cria um array de texturas 2D vazio de acordo com o descritor; a implementação padrão retorna `kInvalidHandle`. |
| `virtual void destroyTexture2DArray(Handle)` | Libera um array de texturas 2D; a implementação padrão não faz nada. |
| `virtual void bindTexture2DArray(Handle,int)` | Vincula um array de texturas 2D em uma unidade de textura; a implementação padrão não faz nada. |
| `virtual void updateTexture2DArray(Handle,int,int,int,const Image2D &)` | Escreve um retângulo de uma camada do array com os pixels da imagem; a implementação padrão não faz nada. |
| `virtual void generateMipmaps2DArray(Handle)` | Regenera a cadeia de mipmaps de um array criado com mipmaps; a implementação padrão não faz nada. |
| `virtual Handle createTextureCube(const ImageCube & image) = 0` | Método virtual puro: cria uma textura cubemap a partir das seis faces e retorna seu handle. |
| `virtual void destroyTextureCube(Handle texture) = 0` | Método virtual puro: libera a textura cubemap. |
| `virtual void bindTextureCube(Handle texture,int unit) = 0` | Método virtual puro: vincula a textura cubemap na unidade de textura `unit`. |
| `virtual Handle createProgram(const char * vertexSource,const char * fragmentSource) = 0` | Método virtual puro: compila e vincula um programa de shaders a partir dos códigos-fonte de vértice e fragmento e retorna seu handle; pode lançar uma exceção própria do backend se falhar. |
| `virtual void destroyProgram(Handle program) = 0` | Método virtual puro: libera o programa de shaders. |
| `virtual void useProgram(Handle program) = 0` | Método virtual puro: ativa o programa de shaders. |
| `virtual int uniformLocation(Handle program,const char * name) = 0` | Método virtual puro: retorna a localização do uniform `name` no programa. |
| `virtual void setUniformMat4(int location,const glm::mat4 & value) = 0` | Método virtual puro: envia uma matriz 4x4 ao uniform da localização dada. |
| `virtual void setUniformMat4Array(int location,const glm::mat4 * values,int count)` | Envia um array de `count` matrizes 4x4; a implementação padrão envia apenas a primeira. |
| `virtual void setUniformMat3(int location,const glm::mat3 & value) = 0` | Método virtual puro: envia uma matriz 3x3 ao uniform. |
| `virtual void setUniformVec2(int,float,float)` | Envia um `vec2` ao uniform; a implementação padrão não faz nada. |
| `virtual void setUniformVec3(int location,const glm::vec3 & value) = 0` | Método virtual puro: envia um `vec3` ao uniform. |
| `virtual void setUniformVec4(int location,const float * value) = 0` | Método virtual puro: envia um `vec4` (quatro floats) ao uniform. |
| `virtual void setUniformFloat(int location,float value) = 0` | Método virtual puro: envia um float ao uniform. |
| `virtual void setUniformInt(int location,int value) = 0` | Método virtual puro: envia um inteiro ao uniform. |
| `virtual Handle createRenderTarget(int width,int height) = 0` | Método virtual puro: cria um render target com textura de cor de `width` por `height` e retorna seu handle. |
| `virtual void destroyRenderTarget(Handle target) = 0` | Método virtual puro: libera o render target. |
| `virtual void bindRenderTarget(Handle target) = 0` | Método virtual puro: vincula o render target como framebuffer de destino. |
| `virtual void bindDefaultFramebuffer() = 0` | Método virtual puro: vincula o framebuffer padrão da janela. |
| `virtual Handle renderTargetColorTexture(Handle target) const = 0` | Método virtual puro: retorna o handle da textura de cor do render target. |
| `virtual Handle renderTargetDepthTexture(Handle) const` | Retorna o handle da textura de profundidade do render target; por padrão, `kInvalidHandle`. |
| `virtual std::uint64_t iniciarLecturaColor(Handle,int,int)` | Inicia a cópia assíncrona da cor de um render target para a memória sem esperar a GPU e retorna um número de cópia crescente, ou 0 se não for possível; a implementação padrão retorna 0. |
| `virtual bool tomarLecturaColor(std::vector<std::uint8_t> &,int &,int &,std::uint64_t &)` | Se alguma cópia assíncrona terminou, deixa a mais recente em `rgba` com seu tamanho e número de cópia e retorna `true` sem esperar; a implementação padrão retorna `false`. |
| `virtual Handle createDepthTarget(int size) = 0` | Método virtual puro: cria um alvo de profundidade quadrado de lado `size` (mapa de sombras) e retorna seu handle. |
| `virtual Handle createDepthTargetCubo(int size) = 0` | Método virtual puro: cria um alvo de profundidade de cubemap de lado `size` com um framebuffer por face para luzes pontuais. |
| `virtual void bindDepthTargetCuboFace(Handle fbo,int cara) = 0` | Método virtual puro: vincula o framebuffer do cubemap de profundidade e anexa a face `cara` (0 a 5) como destino. |
| `virtual void destroyDepthTarget(Handle target) = 0` | Método virtual puro: libera o alvo de profundidade. |
| `virtual void bindDepthTarget(Handle target) = 0` | Método virtual puro: vincula o alvo de profundidade como destino e ajusta o viewport a seu lado. |
| `virtual Handle depthTargetTexture(Handle target) const = 0` | Método virtual puro: retorna o handle da textura de profundidade do alvo. |
| `virtual bool soportaCopiaProfundidad() const` | Indica se o backend pode copiar buffers de profundidade entre alvos; por padrão, `false`. |
| `virtual bool copyDepthTarget(Handle,Handle,int=-1)` | Copia a profundidade entre dois alvos do mesmo tamanho (face negativa para 2D ou 0 a 5 para um cubemap) e deixa o destino vinculado; a implementação padrão retorna `false`. |
| `virtual void * imguiTextureId(Handle texture) const = 0` | Método virtual puro: retorna o handle de textura como descritor opaco para `ImGui::Image`. |
| `virtual void setViewport(int x,int y,int width,int height) = 0` | Método virtual puro: define o viewport do framebuffer atual. |
| `virtual void clearScreen(const float color[3]) = 0` | Método virtual puro: limpa a cor e a profundidade do framebuffer atual com a cor informada. |
| `virtual void clearScreenRgba(const float color[4])` | Limpa o framebuffer com uma cor RGBA; a implementação padrão delega para `clearScreen`. |
| `virtual void clearDepth()` | Limpa apenas o buffer de profundidade; a implementação padrão não faz nada. |
| `virtual void applyBaseState() = 0` | Método virtual puro: aplica o estado base do contexto recém-criado (teste de profundidade e multisample). |
| `virtual void invalidarEstadoCacheado()` | Esquece o estado que o backend tem anotado para não repetir chamadas (programa, mescla, profundidade, texturas por unidade); é chamado após código que muda o estado sem passar pelo backend, como o desenho do ImGui. A implementação padrão não faz nada. |
| `virtual void setClearColor(const float color[3]) = 0` | Método virtual puro: define a cor de limpeza do framebuffer. |
| `virtual const char * diagnosticoGPU() const = 0` | Método virtual puro: retorna um texto com as informações da GPU e do contexto para os registros de inicialização. |
| `virtual void setBlendEnabled(bool enabled) = 0` | Método virtual puro: ativa ou desativa a mesclagem do framebuffer. |
| `virtual void setBlendMode(BlendMode mode) = 0` | Método virtual puro: define o modo de mesclagem, que é preservado ao reativá-la. |
| `virtual void setDepthTestEnabled(bool enabled) = 0` | Método virtual puro: ativa ou desativa o teste de profundidade. |
| `virtual void setDepthMask(bool enabled) = 0` | Método virtual puro: ativa ou desativa a escrita no buffer de profundidade. |
| `virtual void setPolygonOffset(bool,float=0.0f,float=0.0f)` | Ativa ou desativa o viés de profundidade por polígono com o fator e as unidades dados; a implementação padrão não faz nada. |
| `virtual void setDepthFunc(DepthFunc func) = 0` | Método virtual puro: define a função de comparação de profundidade. |
| `virtual bool supportsWireframe() const` | Indica se o backend admite desenho em modo de arestas; por padrão, `false`. |
| `virtual void setWireframeEnabled(bool)` | Ativa ou desativa o desenho em modo de arestas; a implementação padrão não faz nada. |
| `virtual void setDescarteCarasTraseras(bool)` | Ativa ou desativa o descarte de faces traseiras; a implementação padrão não faz nada. |
| `virtual void setFrenteHorario(bool)` | Define o sentido da frente dos triângulos (horário se `horario` for verdadeiro); a implementação padrão não faz nada. |
| `virtual bool readWindowPixels(int,int,std::vector<unsigned char> &)` | Lê o framebuffer padrão em RGBA8 com a linha 0 embaixo; a implementação padrão retorna `false`. |
| `virtual void drawFullscreenTriangle() = 0` | Método virtual puro: desenha um triângulo que cobre o viewport com o programa em uso, sem atributos de vértice. |

#### `struct Rendering::Backend::IRenderBackend::DescArregloTexturas2D`

Descritor de um array de texturas 2D: largura, altura, quantidade de camadas, formato, filtro, se gera mipmaps e se é ajustado à borda.

#### `struct Rendering::Backend::IRenderBackend::ImageCube`

Imagens RGBA8 das seis faces de um cubemap (+X, -X, +Y, -Y, +Z, -Z) com dimensões comuns e opção de gerar mipmaps.

#### Funções livres e internas

| Função | Descrição |
|---|---|
| `int bytesPorPixel(TextureFormat formato)` | Retorna os bytes por pixel do formato: 4 para `RGBA8`, 2 para `R16` e 1 para `R8`. |
| `IRenderBackend & activeBackend()` | Retorna o backend gráfico ativo do processo: uma instância estática de `OpenGL3Backend` criada no primeiro uso. |
| `void registrarCapacidadesGrafico()` | Consulta as capacidades do backend ativo, armazena-as nas estatísticas globais e imprime um resumo na saída padrão; requer um contexto gráfico criado. |

### [`Rendering/Backend/OpenGL3Backend.h`](../../FunshiEngineGL/src/Rendering/Backend/OpenGL3Backend.h)

#### `class Rendering::Backend::OpenGL3Backend`

Implementação de `IRenderBackend` sobre OpenGL 3.3 core ou OpenGL ES 3. Traduz os handles para os nomes GL reais, mantém tabelas de malhas, lotes, render targets, alvos de profundidade, texturas e arrays com seus tamanhos, anota numa `CacheEstadoGL` o programa, a mescla, a profundidade, o deslocamento de polígonos e as texturas por unidade (além do estado de faces) para chamar GL só quando mudam, e gerencia o VBO de instâncias, o VAO de tela cheia e as cópias assíncronas de cor.

| Função | Descrição |
|---|---|
| `bool init() override` | Invalida o estado anotado, carrega as funções de OpenGL com `GLFuncs::init` e, se teve sucesso, também as de framebuffer; retorna o resultado da carga principal. |
| `bool available() const override` | Retorna `GLFuncs::available()`. |
| `void shutdown() override` | Libera o VBO de instâncias e o VAO de tela cheia se existirem. |
| `Handle createMesh(const MeshData & data) override` | Cria um VAO com até oito buffers: posições (atributo 0, obrigatório), normais (1), UV (2), tangentes e bitangentes (3 e 4), identificadores e pesos de ossos (5 e 6) e índices. Os atributos opcionais só são enviados se houver um por vértice; retorna o VAO como handle, ou `kInvalidHandle` se faltarem dados ou o envio falhar. |
| `void destroyMesh(Handle mesh) override` | Apaga o VAO e os oito buffers da malha e a remove da tabela; ignora handles inválidos ou desconhecidos. |
| `void drawMesh(Handle mesh,unsigned int firstIndex,unsigned int indexCount) override` | Vincula o VAO e o buffer de índices da malha e desenha `indexCount` índices como triângulos a partir de `firstIndex`, registrando o desenho nas estatísticas. Em compilação de depuração avisa se não houver programa ativo ou se o GL reportar erro. |
| `bool soportaInstanciado() const override` | Retorna `GLFuncs::instanciadoDisponible()`. |
| `CapacidadesGrafico capacidades() const override` | Consulta a versão do contexto e deduz as capacidades: no OpenGL ES, compute e desenho indireto a partir de 3.1 e sem desenho múltiplo; no desktop, compute a partir de 4.3, desenho indireto a partir de 4.0 e desenho múltiplo se `glMultiDrawElements` foi carregada. Sem contexto, retorna todas as capacidades desligadas. |
| `std::uint64_t iniciarLecturaColor(Handle target,int ancho,int alto) override` | Lê a cor do render target em um PBO livre (de três) sem esperar a GPU, coloca um fence e retorna o número de cópia, ou 0 se os parâmetros não forem válidos, se não houver leitura assíncrona ou se as três cópias estiverem ocupadas. Restaura o framebuffer de leitura anterior. |
| `bool tomarLecturaColor(std::vector<std::uint8_t> & rgba,int & ancho,int & alto,std::uint64_t & copia) override` | Busca sem bloquear a cópia terminada mais recente, libera as anteriores, mapeia seu PBO e copia os pixels para `rgba` com seu tamanho e número de cópia. Retorna `false` se não houver nenhuma terminada ou se o mapeamento falhar. |
| `void drawMeshRangos(Handle mesh,const unsigned int * inicios,const unsigned int * cantidades,unsigned int rangos) override` | Desenha vários intervalos de índices da malha com uma única chamada a `glMultiDrawElements`; se houver um único intervalo, essa função não estiver disponível ou a malha não existir, delega para a implementação padrão. |
| `void drawMeshInstanced(Handle mesh,const float * modelos,unsigned int cantidad,unsigned int firstIndex,unsigned int indexCount) override` | Envia as matrizes de modelo ao VBO de instâncias, configura-as como atributos 7 a 10 com divisor 1 e desenha `cantidad` instâncias do intervalo com `glDrawElementsInstanced`; ao terminar, deixa o VAO sem atributos de instância. Não faz nada se faltar suporte, dados ou a malha. |
| `Handle createLineBatch(const float * vertices,std::size_t vertexCount) override` | Cria um VAO com um único VBO intercalado segundo o formato de `LineBuilder` (início, fim, lado, avanço e cor nos atributos 0 a 4) e retorna o VAO como handle, ou `kInvalidHandle` se não houver vértices. |
| `void destroyLineBatch(Handle batch) override` | Apaga o VAO e o VBO do lote de linhas e o remove da tabela. |
| `void updateLineBatch(Handle batch,const float * vertices,std::size_t vertexCount) override` | Volta a enviar os vértices do lote de linhas com `glBufferData` em modo dinâmico; ignora handles desconhecidos ou dados vazios. |
| `void drawLineBatch(Handle batch,unsigned int vertexCount) override` | Desenha `vertexCount` vértices do lote de linhas como triângulos e registra o desenho nas estatísticas. |
| `Handle createParticulasBatch(const float * vertices,std::size_t vertexCount) override` | Cria um VAO com um único VBO intercalado segundo o formato de `ParticulasBuilder` (posição, UV e cor nos atributos 0 a 2) e retorna o VAO como handle, ou `kInvalidHandle` se não houver vértices. |
| `void destroyParticulasBatch(Handle batch) override` | Apaga o VAO e o VBO do lote de partículas e o remove da tabela. |
| `void updateParticulasBatch(Handle batch,const float * vertices,std::size_t vertexCount) override` | Volta a enviar os vértices do lote de partículas com `glBufferData` em modo dinâmico; ignora handles desconhecidos ou dados vazios. |
| `void drawParticulasBatch(Handle batch,unsigned int vertexCount) override` | Desenha `vertexCount` vértices do lote de partículas como triângulos e registra o desenho nas estatísticas. |
| `Handle createTexture2D(const Image2D & image) override` | Cria uma textura 2D com o formato, o filtro e o ajuste de borda da imagem (o filtro de vizinho mais próximo força o ajuste à borda), gera mipmaps se solicitados e disponíveis, e registra seu tamanho (no OpenGL ES converte `R16` em floats). Retorna o nome da textura como handle, ou `kInvalidHandle` se a imagem não for válida. |
| `void destroyTexture2D(Handle texture) override` | Apaga a textura 2D e seu registro de tamanho; as unidades que a tinham vinculada ficam desconhecidas no cache de estado. |
| `void bindTexture2D(Handle texture,int unit) override` | Ativa a unidade `unit` e vincula a textura 2D (ou a desvincula se o handle for inválido); cada chamada a GL só é feita se mudam a unidade ativa ou a textura anotada nessa unidade. |
| `void updateTexture2D(Handle texture,const Image2D & image) override` | Reescreve a textura completa com `glTexSubImage2D` se tamanho e formato registrados coincidirem; caso contrário, realoca o armazenamento com `glTexImage2D` e atualiza o registro. Ignora handles ou imagens inválidos. |
| `Handle createTexture2DArray(const DescArregloTexturas2D & desc) override` | Cria um `GL_TEXTURE_2D_ARRAY` vazio com as dimensões, camadas, formato, filtro e ajuste do descritor e registra seus dados. Retorna `kInvalidHandle` se o descritor não for válido, faltarem funções 3D ou o GL reportar erro. |
| `void destroyTexture2DArray(Handle texture) override` | Apaga o array de texturas e seu registro; as unidades que o tinham vinculado ficam desconhecidas no cache de estado. |
| `void bindTexture2DArray(Handle texture,int unit) override` | Ativa a unidade `unit` e vincula o array de texturas (ou o desvincula se o handle for inválido); cada chamada a GL só é feita se mudam a unidade ativa ou o array anotado nessa unidade. |
| `void updateTexture2DArray(Handle texture,int capa,int x,int y,const Image2D & image) override` | Escreve um retângulo da camada `capa` do array com `glTexSubImage3D`; não faz nada se a região ou a camada ficarem fora do array, se o formato não coincidir ou se faltarem funções. |
| `void generateMipmaps2DArray(Handle texture) override` | Regenera os mipmaps do array se ele foi criado com mipmaps e a função estiver disponível. |
| `void updateTexture2DRegion(Handle texture,int x,int y,const Image2D & image) override` | Escreve um retângulo da textura 2D com `glTexSubImage2D`; não faz nada se a região não couber na textura registrada ou se o formato não coincidir. |
| `Handle createTextureCube(const ImageCube & image) override` | Cria uma textura cubemap RGBA8 com as seis faces, filtro linear, ajuste à borda e mipmaps opcionais. Retorna `kInvalidHandle` se as dimensões não forem válidas ou faltar alguma face. |
| `void destroyTextureCube(Handle texture) override` | Apaga a textura cubemap; as unidades que a tinham vinculada ficam desconhecidas no cache de estado. |
| `void bindTextureCube(Handle texture,int unit) override` | Ativa a unidade `unit` e vincula a textura cubemap (ou a desvincula se o handle for inválido); cada chamada a GL só é feita se mudam a unidade ativa ou o cubemap anotado nessa unidade. |
| `Handle createProgram(const char * vertexSource,const char * fragmentSource) override` | Compila os estágios de vértice e fragmento, vincula-os em um programa e retorna seu handle. Lança `ShaderUnavailableException` se o GL não estiver disponível, `ShaderCompileException` se uma compilação falhar e `ShaderLinkException` com o log se a vinculação falhar. |
| `void destroyProgram(Handle program) override` | Apaga o programa de shaders se o handle for válido; se era o programa anotado como em uso, passa a desconhecido. |
| `void useProgram(Handle program) override` | Ativa o programa com `glUseProgram` só se não for o anotado como em uso. |
| `int uniformLocation(Handle program,const char * name) override` | Retorna a localização do uniform no programa, ou -1 se o handle não for válido ou se faltar a função. |
| `void setUniformMat4(int location,const glm::mat4 & value) override` | Envia uma matriz 4x4 ao uniform; ignora localizações negativas. |
| `void setUniformMat4Array(int location,const glm::mat4 * values,int count) override` | Envia `count` matrizes 4x4 contíguas ao uniform; ignora localizações negativas, ponteiros nulos ou quantidades não positivas. |
| `void setUniformMat3(int location,const glm::mat3 & value) override` | Envia uma matriz 3x3 ao uniform; ignora localizações negativas. |
| `void setUniformVec2(int location,float x,float y) override` | Envia um `vec2` ao uniform; ignora localizações negativas. |
| `void setUniformVec3(int location,const glm::vec3 & value) override` | Envia um `vec3` ao uniform; ignora localizações negativas. |
| `void setUniformVec4(int location,const float * value) override` | Envia um `vec4` ao uniform; ignora localizações negativas ou ponteiros nulos. |
| `void setUniformFloat(int location,float value) override` | Envia um float ao uniform; ignora localizações negativas. |
| `void setUniformInt(int location,int value) override` | Envia um inteiro ao uniform; ignora localizações negativas. |
| `Handle createRenderTarget(int width,int height) override` | Cria um framebuffer com uma textura de cor RGBA8 e uma textura de profundidade de 24 bits legível a partir de shaders, e retorna o FBO como handle. Retorna `kInvalidHandle` se as dimensões não forem válidas ou não houver funções de framebuffer; informa por `std::cerr` se ele ficar incompleto. |
| `void destroyRenderTarget(Handle target) override` | Remove o render target da tabela e apaga seu framebuffer e suas texturas de cor e profundidade. |
| `void bindRenderTarget(Handle target) override` | Vincula o framebuffer do render target e define seu anexo de cor 0 como buffer de desenho e de leitura; ignora handles desconhecidos. |
| `void bindDefaultFramebuffer() override` | Vincula o framebuffer padrão (0). |
| `Handle renderTargetColorTexture(Handle target) const override` | Retorna o handle da textura de cor do render target, ou `kInvalidHandle` se não existir. |
| `Handle renderTargetDepthTexture(Handle target) const override` | Retorna o handle da textura de profundidade do render target, ou `kInvalidHandle` se não existir. |
| `void * imguiTextureId(Handle texture) const override` | Retorna o nome da textura convertido em ponteiro para usá-lo como `ImTextureID`, ou `nullptr` se o handle for inválido. |
| `Handle createDepthTarget(int size) override` | Cria um framebuffer sem cor com uma textura de profundidade quadrada em modo de comparação (para `sampler2DShadow`), filtro linear e borda branca, e retorna o FBO como handle. Retorna `kInvalidHandle` se o tamanho não for válido, faltarem funções de framebuffer ou ele ficar incompleto. |
| `Handle createDepthTargetCubo(int size) override` | Cria um framebuffer sem cor e uma textura cubemap de profundidade de 24 bits por face sem modo de comparação, com a face +X anexada, e retorna o FBO como handle. Retorna `kInvalidHandle` se o tamanho não for válido, faltarem funções de framebuffer ou ele ficar incompleto. |
| `void bindDepthTargetCuboFace(Handle fbo,int cara) override` | Vincula o framebuffer do cubemap de profundidade, anexa a face `cara` de sua textura e ajusta o viewport ao lado do mapa. |
| `void destroyDepthTarget(Handle target) override` | Apaga o framebuffer e a textura do alvo de profundidade, seja 2D ou cubemap, e o remove de sua tabela. |
| `void bindDepthTarget(Handle target) override` | Vincula o framebuffer do alvo de profundidade 2D e ajusta o viewport a seu lado; ignora handles desconhecidos. |
| `Handle depthTargetTexture(Handle target) const override` | Retorna o handle da textura de profundidade do alvo 2D ou cubemap, ou `kInvalidHandle` se não existir. |
| `bool soportaCopiaProfundidad() const override` | Indica se as funções de framebuffer foram carregadas e se `glBlitFramebuffer` existe. |
| `bool copyDepthTarget(Handle origen,Handle destino,int cara=-1) override` | Copia a profundidade entre dois alvos do mesmo tamanho com `glBlitFramebuffer`, em 2D se `cara` for negativa ou na face indicada de dois cubemaps, e deixa o destino vinculado com seu viewport. Retorna `false` se algum alvo não existir, os tamanhos diferirem, a face não for válida ou faltarem funções. |
| `void setViewport(int x,int y,int width,int height) override` | Define o viewport com `glViewport`; ignora larguras ou alturas não positivas. |
| `void clearScreen(const float color[3]) override` | Se `color` não for nulo, define a cor de limpeza com alfa 1 e limpa os buffers de cor e profundidade. |
| `void clearScreenRgba(const float color[4]) override` | Se `color` não for nulo, define a cor de limpeza RGBA e limpa os buffers de cor e profundidade. |
| `void clearDepth() override` | Limpa apenas o buffer de profundidade. |
| `void applyBaseState() override` | Invalida o estado anotado, ativa o teste de profundidade com comparação `Less`, desativa o descarte de faces com frente anti-horária reiniciando seu cache e, no desktop, ativa o multisample. |
| `void invalidarEstadoCacheado() override` | Invalida a `CacheEstadoGL` e o estado de faces anotado: a próxima chamada de cada estado vai a GL. |
| `void setClearColor(const float color[3]) override` | Define a cor de limpeza com alfa 1, ou preto se `color` for nulo. |
| `const char * diagnosticoGPU() const override` | Retorna um texto em um buffer estático por thread com o renderizador, a versão do GL, a versão do GLSL e o perfil do contexto. |
| `void setBlendEnabled(bool enabled) override` | Ativa a mescla aplicando o modo vigente, ou a desativa; `glEnable`/`glDisable` só são chamados se muda o valor anotado. |
| `void setDescarteCarasTraseras(bool activo) override` | Ativa ou desativa `GL_CULL_FACE` apenas se o valor em cache mudar. |
| `void setFrenteHorario(bool horario) override` | Define a frente dos triângulos como horária (`GL_CW`) ou anti-horária (`GL_CCW`) apenas se o valor em cache mudar. |
| `void setBlendMode(BlendMode mode) override` | Guarda o modo de mescla e fixa sua função em GL se não for a vigente. |
| `void setDepthTestEnabled(bool enabled) override` | Ativa ou desativa `GL_DEPTH_TEST` só se muda o valor anotado. |
| `void setDepthMask(bool enabled) override` | Ativa ou desativa a escrita no buffer de profundidade com `glDepthMask` só se muda o valor anotado. |
| `void setPolygonOffset(bool enabled,float factor=0.0f,float units=0.0f) override` | Ativa `GL_POLYGON_OFFSET_FILL` com o fator e as unidades dados, ou o desativa; a ativação e os valores só vão a GL se diferem dos anotados. |
| `bool supportsWireframe() const override` | Retorna `true` no OpenGL de desktop e `false` no OpenGL ES. |
| `void setWireframeEnabled(bool enabled) override` | No desktop, desenha os polígonos em modo de linhas ou preenchimento com `glPolygonMode`; no OpenGL ES não faz nada. |
| `bool readWindowPixels(int width,int height,std::vector<unsigned char> & rgba) override` | Lê o back buffer do framebuffer padrão em RGBA8 com alinhamento de 1 byte e o restaura depois. Retorna `false` se as dimensões não forem válidas ou se o GL relatar erro. |
| `void setDepthFunc(DepthFunc func) override` | Define `glDepthFunc` como `GL_LEQUAL` ou `GL_LESS` conforme `func`. |
| `void drawFullscreenTriangle() override` | Vincula um VAO vazio próprio (criado no primeiro uso) e desenha três vértices como um triângulo que cobre o viewport, registrando o desenho nas estatísticas. |
| `bool fboFuncionesCargadas()` | Carrega uma única vez as funções de framebuffer (e no OpenGL ES também as de mipmaps e texturas 3D) e retorna se as obrigatórias ficaram disponíveis. |
| `void aplicarBlend()` | Se a função do modo de mescla vigente já está fixada não faz nada; senão, traduz para GL: aditivo (`SRC_ALPHA`, `ONE`) ou alfa (`SRC_ALPHA`, `ONE_MINUS_SRC_ALPHA`), usando `glBlendFuncSeparate` quando disponível para conservar o alfa do destino. |
| `void enlazarEnActiva(CacheEstadoGL::ObjetivoTextura objetivo,unsigned int nombre)` | Vincula a textura no alvo da unidade ativa com `glBindTexture` se difere da anotada. Usada pelos vínculos por unidade e pelas criações e envios de texturas, render targets, mapas de profundidade e arrays. |
| `void enlazarEnUnidad(CacheEstadoGL::ObjetivoTextura objetivo,Handle textura,int unidad)` | Ativa a unidade se não for a ativa e vincula nela a textura (0 se o handle for inválido) passando pelo cache; não faz nada se faltar `glActiveTexture`. |
| `void borrarTextura(unsigned int nombre)` | Apaga a textura com `glDeleteTextures` e torna desconhecidas no cache as unidades que a tinham vinculada; ignora o nome 0. |

#### `struct Rendering::Backend::OpenGL3Backend::GpuMesh`

Recursos GL de uma malha: o VAO e oito buffers (posições, normais, tangentes, bitangentes, UV, índices, identificadores e pesos de ossos).

#### `struct Rendering::Backend::OpenGL3Backend::GpuLineBatch`

Recursos GL de um lote de linhas: VAO e VBO intercalado.

#### `struct Rendering::Backend::OpenGL3Backend::GpuParticulasBatch`

Recursos GL de um lote de partículas: VAO e VBO intercalado.

#### `struct Rendering::Backend::OpenGL3Backend::GpuTarget`

Recursos GL de um render target: framebuffer, textura de profundidade e textura de cor.

#### `struct Rendering::Backend::OpenGL3Backend::GpuDepthTarget`

Recursos GL de um shadow map 2D: framebuffer, textura de profundidade e lado em pixels.

#### `struct Rendering::Backend::OpenGL3Backend::GpuDepthCuboTarget`

Recursos GL de um shadow map de cubemap: framebuffer compartilhado pelas seis faces, textura cubemap de profundidade e lado em pixels.

#### `struct Rendering::Backend::OpenGL3Backend::InfoTextura2D`

Tamanho e formato registrados de uma textura 2D, usados para decidir entre reescrita parcial e realocação.

#### `struct Rendering::Backend::OpenGL3Backend::InfoArreglo2D`

Dados registrados de um array de texturas 2D: largura, altura, camadas, formato e se tem mipmaps.

#### `struct Rendering::Backend::OpenGL3Backend::LecturaColor`

Cópia assíncrona de cor em andamento: PBO, fence, tamanho lido, capacidade reservada e número de ordem.

### [`Rendering/Backend/OpenGL3BackendArreglos.cpp`](../../FunshiEngineGL/src/Rendering/Backend/OpenGL3BackendArreglos.cpp)

#### `struct Rendering::Backend::(anônimo)::FormatoArregloGL`

Formato interno, formato e tipo de pixel do GL para um array de texturas.

#### Funções livres e internas

| Função | Descrição |
|---|---|
| `FormatoArregloGL formatoArregloGL(TextureFormat formato)` | Retorna o formato GL de um array de acordo com o `TextureFormat`: `GL_R8`, `GL_R16` ou `GL_RGBA8`. |
| `bool funcionesArreglo()` | Carrega `glTexImage3D` e `glTexSubImage3D` se necessário e retorna se ambas estão disponíveis. |

### [`Rendering/Backend/OpenGL3BackendDetalle.h`](../../FunshiEngineGL/src/Rendering/Backend/OpenGL3BackendDetalle.h)

#### Funções livres e internas

| Função | Descrição |
|---|---|
| `template<typename T> void cargar(const char * nombre,T & destino)` | Se o ponteiro `destino` for nulo, resolve a função por nome com `eglGetProcAddress` no OpenGL ES ou `glfwGetProcAddress` no desktop. |
| `void drenarErroresPrevios(const char * contexto)` | Consome os erros GL acumulados (até 16) e informa por `std::cerr` o primeiro com o `contexto` informado. |
| `bool subirBuffer(GLenum target,GLuint buffer,const float * data,std::size_t count)` | Vincula o buffer e envia `count` floats em modo estático. Retorna `false` se não houver dados ou se o GL reportar erro, que é informado por `std::cerr`. |
| `std::string infoLog(GLuint object,void (* getiv)(GLuint,GLenum,GLint *),void (* getInfoLog)(GLuint,GLsizei,GLsizei *,GLchar *))` | Retorna o log de informações de um shader ou programa usando as funções de consulta fornecidas, ou uma string vazia se não houver log. |
| `GLuint compilarEtapa(GLenum stage,const char * source)` | Cria e compila um shader do estágio indicado com o código-fonte informado e retorna seu nome. Lança `ShaderUnavailableException` se não for possível criá-lo e `ShaderCompileException` com o log se a compilação falhar. |

### [`Rendering/Backend/OpenGL3BackendTexturas.cpp`](../../FunshiEngineGL/src/Rendering/Backend/OpenGL3BackendTexturas.cpp)

#### `struct Rendering::Backend::(anônimo)::FormatoGL`

Formato interno, formato e tipo de pixel do GL para uma textura 2D.

#### Funções livres e internas

| Função | Descrição |
|---|---|
| `FormatoGL formatoGL(TextureFormat formato)` | Retorna o formato GL de uma textura 2D de acordo com o `TextureFormat`: `GL_R8`, `GL_RGBA8` e, para `R16`, `GL_R16` no desktop ou `GL_R32F` no OpenGL ES. |
| `std::vector<float> convertirR16AFloat(const void * pixels,int w,int h)` | Converte pixels `uint16_t` de `w` por `h` em floats normalizados em [0, 1]; é compilado apenas para OpenGL ES. |

## Rendering/Cielo

Cálculos de CPU para o fundo e o céu da cena, sem dependências do OpenGL. Resolve as cores e os parâmetros do céu em degradê conforme o perfil de aparência, a cor de limpeza do framebuffer, o esmaecimento radial do chão do editor e a chave de cache do cubemap de um skybox.

### [`Rendering/Cielo/CacheCubemap.h`](../../FunshiEngineGL/src/Rendering/Cielo/CacheCubemap.h)

#### Funções livres e internas

| Função | Descrição |
|---|---|
| `inline std::string claveDeCaras(const std::string rutas[6],const std::int64_t mtimes[6])` | Monta a chave de identidade do cubemap de um skybox concatenando, na ordem das faces (+X, -X, +Y, -Y, +Z, -Z), o comprimento, o caminho e a data de modificação de cada arquivo; se a chave mudar, o cubemap deve ser enviado novamente à GPU. |

### [`Rendering/Cielo/Cielo.h`](../../FunshiEngineGL/src/Rendering/Cielo/Cielo.h)

#### `struct Cielo::ParametrosCielo`

Parâmetros resolvidos do céu procedural: modo do preset (0 personalizado, 1 dia limpo, 2 entardecer, 3 noite estrelada, 4 nublado, 5 estúdio), cores superior, inferior e do horizonte, direção e cor do sol e largura da transição.

#### Funções livres e internas

| Função | Descrição |
|---|---|
| `inline void coloresEfectivos(const Apariencia & ap,float sup[3],float inf[3])` | Escreve em `sup` e `inf` as cores superior e inferior do degradê do céu de acordo com o perfil de aparência, resolvendo o modo preto e branco e o tema. |
| `inline void normalizarVec3(float v[3])` | Normaliza o vetor no próprio lugar; se seu comprimento for quase zero, substitui-o por (0, 1, 0). |
| `inline ParametrosCielo parametrosEfectivos(const Apariencia & ap,float transicionBase=0.35f)` | Retorna os `ParametrosCielo` do preset de skybox efetivo do perfil: toma as cores do degradê e atribui horizonte, direção e cor do sol próprios de cada preset (no modo personalizado, o horizonte é a média das duas cores), com a direção do sol normalizada. |

### [`Rendering/Cielo/Difuminado.h`](../../FunshiEngineGL/src/Rendering/Cielo/Difuminado.h)

#### `struct Difuminado`

Curva de esmaecimento radial do piso do editor compartilhada pela grade e pela guia de eixo: opacidade plena até `inicio` e queda quadrática até 0 em `fin`, que também é o raio limite de desenho; `subdivisiones` indica em quantos trechos cada linha é dividida.

| Função | Descrição |
|---|---|
| `static Difuminado desdeRadio(float radio,int subdivisiones)` | Cria um `Difuminado` para o raio informado: substitui-o pelo valor padrão se não for finito, limita-o ao intervalo permitido, deriva `inicio` com a proporção `kProporcionInicio` e força pelo menos uma subdivisão. |
| `float opacidad(float distancia) const` | Retorna a opacidade em [0, 1] à distância fornecida: 1 até `inicio`, `1 - t²` na transição e 0 a partir de `fin`; uma distância não finita retorna 1. |

### [`Rendering/Cielo/FondoEscena.h`](../../FunshiEngineGL/src/Rendering/Cielo/FondoEscena.h)

#### Funções livres e internas

| Função | Descrição |
|---|---|
| `inline void color(const Apariencia & apariencia,float out[3])` | Escreve em `out` a cor de fundo do viewport 3D de acordo com o perfil de aparência. |
| `inline void limpiar(Rendering::Backend::IRenderBackend & backend,const Apariencia & apariencia)` | Define como cor de limpeza o fundo do perfil de aparência e limpa a cor e a profundidade do framebuffer da janela por meio do backend. |
| `inline void limpiar(Rendering::Backend::IRenderBackend & backend,const float fondo[3])` | Define a cor já resolvida como cor de limpeza e limpa a cor e a profundidade do framebuffer da janela por meio do backend. |

## Rendering/Efectos

Efeitos de tela (pós-processamento) do motor. Mantém o estado dos efeitos que os scripts ativam, resolve quais efeitos de componente são vistos em cada frame conforme a câmera ou a zona, aplica a cadeia de fragments sobre a imagem da cena com dois targets alternados, e oferece a reflexão de uniforms, o template e a pré-visualização usados pela oficina de efeitos do editor.

### [`Rendering/Efectos/EfectosPantalla.h`](../../FunshiEngineGL/src/Rendering/Efectos/EfectosPantalla.h)

#### `class Rendering::EfectosPantalla`

Estado global, sem dependências de GL, dos efeitos de tela que os scripts ligam: cada efeito é um fragment `.frag` ou `.glsl` com intensidade de 0 a 1, fade opcional, quatro parâmetros e tempo próprio, aplicado na ordem em que foi ligado. `PasadaEfectos` o lê a cada frame para desenhar.

| Função | Descrição |
|---|---|
| `static EfectosPantalla & global()` | Retorna a instância única do estado de efeitos de tela do motor. |
| `bool fijar(const std::string & nombre,float intensidad,float segundos,const std::string & archivo=std::string ())` | Leva o efeito a `intensidad` (limitada a 0..1) em `segundos` (0 ou não finito: imediatamente), criando-o se não existir e aplicando a ele os parâmetros pendentes; se ficar desligado, remove-o. `archivo` é o caminho resolvido do fragment. Retorna `false` se o nome não terminar em `.frag` ou `.glsl`. |
| `float intensidad(const std::string & nombre) const` | Retorna a intensidade atual do efeito, ou 0 se ele não estiver ligado. |
| `bool fijarParametro(const std::string & nombre,int indice,float valor)` | Define o parâmetro `indice` (0 a 3) do efeito; se o efeito não estiver ligado, salva o valor em espera para quando for ligado. Retorna `false` se o índice estiver fora do intervalo ou o nome não for um fragment. |
| `float parametro(const std::string & nombre,int indice) const` | Retorna o parâmetro `indice` do efeito ligado ou, se não estiver ligado, o valor guardado em espera; retorna 0 se não houver valor ou se o índice ficar fora do intervalo. |
| `void quitarTodos()` | Remove todos os efeitos e parâmetros pendentes e reinicia o tempo global e o contador de ordem. |
| `void avanzar(float dt)` | Avança `dt` segundos (limitado a 0,25 s; ignora valores não positivos ou não finitos) o tempo global e o de cada efeito, move as intensidades em direção ao alvo conforme sua velocidade de fade e remove os efeitos que ficaram desligados. |
| `float tiempo() const` | Retorna os segundos acumulados por `avanzar` desde o último `quitarTodos`. |
| `std::vector<const Efecto * > activos() const` | Retorna ponteiros para os efeitos visíveis neste frame (intensidade maior que o limiar de desligamento e sem falha de compilação), ordenados por sua ordem de ativação. |
| `bool hayActivos() const` | Retorna `true` se pelo menos um efeito tem intensidade visível e não foi marcado com falha. |
| `void marcarFallo(const std::string & nombre)` | Marca o efeito com esse nome como falho para que deixe de ser desenhado e não seja tentado novamente a cada frame. |
| `void quitarFallo(const std::string & archivo)` | Remove a marca de falha de todos os efeitos cujo fragment é `archivo`, para que sejam tentados novamente. |
| `static bool esArchivo(const std::string & nombre)` | Indica se o nome termina em `.frag` ou `.glsl` sem diferenciar maiúsculas. |
| `Efecto * buscar(const std::string & nombre)` | Retorna um ponteiro modificável para o efeito com esse nome, ou `nullptr` se não existir. |
| `const Efecto * buscar(const std::string & nombre) const` | Retorna um ponteiro constante para o efeito com esse nome, ou `nullptr` se não existir. |

#### `struct Rendering::EfectosPantalla::Efecto`

Efeito de tela ligado: nome dado pelo script, caminho absoluto do fragment, intensidade atual e alvo, velocidade do fade, quatro parâmetros, segundos desde que foi ligado, ordem na cadeia e marca de falha de compilação.

### [`Rendering/Efectos/EfectosPantalla.cpp`](../../FunshiEngineGL/src/Rendering/Efectos/EfectosPantalla.cpp)

#### Funções livres e internas

| Função | Descrição |
|---|---|
| `bool terminaEn(const std::string & texto,const char * fin)` | Indica se `texto` termina com o sufixo `fin`, comparando o final em minúsculas. |
| `float acotar01(float v)` | Limita o valor ao intervalo `[0, 1]`; um NaN retorna 0. |

### [`Rendering/Efectos/PasadaEfectos.h`](../../FunshiEngineGL/src/Rendering/Efectos/PasadaEfectos.h)

#### `class Rendering::PasadaEfectos`

Passada de pós-processamento: desenha a cena em um `RenderTarget` próprio e a passa pelos fragments dos efeitos de componente e depois pelos ligados a partir de scripts, alternando duas imagens intermediárias; o último passo escreve no destino real. Carrega os fragments do disco, recarrega-os quando mudam e mantém o erro de compilação de cada um.

| Função | Descrição |
|---|---|
| `explicit PasadaEfectos(Backend::IRenderBackend & backend)` | Constrói a passada sobre o backend gráfico dado, sem gerenciador de shaders, sem gerenciador de texturas e sem targets criados. |
| `~PasadaEfectos()` | Destrutor padrão; libera os targets e texturas que ainda possuir. |
| `void setGestorShaders(GestorShaders * gestor)` | Atribui o gerenciador de shaders onde os fragments de efeito são registrados e compilados (ponteiro não proprietário). |
| `void setTextureManager(TextureManager * texturas)` | Atribui o gerenciador de texturas usado para carregar os parâmetros do tipo textura (ponteiro não proprietário). |
| `void revisarArchivos(EfectosPantalla & estado)` | No máximo a cada 500 ms, verifica a data de modificação e a existência de cada fragment já lido; se mudou, recarrega-o e remove a marca de falha de seus efeitos em `estado`. |
| `static bool hayQueDibujar(const EfectosPantalla & estado,const std::vector<EfectoResuelto> & componentes)` | Retorna `true` se há efeitos de componente resolvidos ou efeitos ativos ligados a partir de scripts. |
| `bool preparar(int ancho,int alto)` | Cria ou redimensiona a imagem de cena com profundidade, vincula-a como destino de desenho e define o viewport. Retorna `false` se o tamanho não for válido, se não houver gerenciador de shaders, se o backend não estiver disponível ou se não foi possível criar a textura de cor. |
| `void aplicar(EfectosPantalla & estado,const std::vector<EfectoResuelto> & componentes,RenderTarget * destino,int ancho,int alto)` | Monta a cadeia com os efeitos de componente e os ativos de `estado` (marcando como falhos os que não compilam) e desenha cada passo com um triângulo de tela cheia e os uniforms do motor (`uEscena`, `uResolucion`, `uTiempo`, `uIntensidad`, `uTiempoEfecto`, `uParametros`) e os com nome. O último passo escreve em `destino` ou na janela; sem efeitos, copia a cena com `efecto_paso`. Desativa e restaura profundidade e mescla. |
| `std::string errorDe(const std::string & archivo) const` | Retorna a mensagem da última falha de carregamento ou compilação do fragment desse caminho, ou uma string vazia se compilar ou não tiver sido tentado. |
| `void destruir()` | Libera a imagem de cena, as intermediárias e as texturas de parâmetros, e faz com que o gerenciador de shaders esqueça os programas dos fragments carregados. Deve ser chamada com o contexto gráfico vivo. |
| `RenderTarget * imagenEscena() const` | Retorna o `RenderTarget` onde a cena foi desenhada após `preparar`, ou `nullptr` se ainda não existir. |
| `Archivo * archivo(const std::string & ruta)` | Retorna o registro do fragment desse caminho; se não existir, cria-o com o programa `efecto_archivo:<ruta>` e o carrega. Retorna `nullptr` se não houver gerenciador de shaders ou se o caminho for vazio. |
| `TextureGL * textura(const std::string & ruta)` | Retorna a textura de GPU de um parâmetro do tipo textura, carregando-a do gerenciador de texturas na primeira vez; esvazia o cache se a versão do gerenciador mudou. Retorna `nullptr` se o caminho estiver vazio, se não houver gerenciador ou se a carga falhou (as falhas são lembradas). |
| `bool cargar(Archivo & archivo)` | Atualiza a data e a existência do fragment, esquece seu programa anterior e, se o arquivo puder ser lido, registra-o no gerenciador de shaders junto com o vertex shader de efeitos. Retorna `false` e guarda o erro se o arquivo não existir. |

#### `struct Rendering::PasadaEfectos::Archivo`

Fragment de efeito conhecido pela passada: caminho em disco, nome do programa registrado no gerenciador de shaders, data de modificação, se existe, se a compilação falhou e a mensagem de erro.

### [`Rendering/Efectos/PasadaEfectos.cpp`](../../FunshiEngineGL/src/Rendering/Efectos/PasadaEfectos.cpp)

#### `struct Rendering::PasadaEfectos::Paso`

Passo da cadeia de efeitos pronto para desenhar: programa de shader, intensidade, tempo do efeito, ponteiro para os quatro parâmetros e, para efeitos de componente, a lista de uniforms com nome.

### [`Rendering/Efectos/PlantillaEfecto.h`](../../FunshiEngineGL/src/Rendering/Efectos/PlantillaEfecto.h)

#### Funções livres e internas

| Função | Descrição |
|---|---|
| `std::string plantillaEfecto()` | Retorna o código GLSL de um efeito novo: inclui `efecto_comun`, declara um uniform de cor `uTinte` e um de vinheta, e mistura a imagem original com a processada de acordo com `uIntensidad`. |
| `std::string nombreArchivoEfecto(const std::string & nombre)` | Converte um nome em um nome de arquivo de efeito válido: recorta espaços, remove uma extensão `.frag` ou `.glsl`, mantém apenas letras, números, `_` e `-` (os espaços passam a `_`) e adiciona `.frag`. Retorna uma string vazia se não sobrar nenhum caractere significativo. |
| `std::vector<std::uint8_t> patronPruebaEfecto(int ancho,int alto)` | Gera os pixels RGBA de uma imagem de teste de `ancho` por `alto`: degradê horizontal com xadrez de 32 pixels e três círculos vermelho, verde e azul. |

### [`Rendering/Efectos/PlantillaEfecto.cpp`](../../FunshiEngineGL/src/Rendering/Efectos/PlantillaEfecto.cpp)

#### `struct Rendering::patronPruebaEfecto::Circulo`

Estrutura local de `patronPruebaEfecto` que descreve um círculo do padrão de teste: centro e raio em coordenadas normalizadas e cor RGB.

### [`Rendering/Efectos/ReflexionUniforms.h`](../../FunshiEngineGL/src/Rendering/Efectos/ReflexionUniforms.h)

#### `struct Rendering::UniformEfecto`

Uniform próprio de um fragment de efeito lido do código-fonte: nome e tipo de `ParametroEfecto` (float, vec2, vec3, vec4, cor ou textura).

#### Funções livres e internas

| Função | Descrição |
|---|---|
| `std::vector<UniformEfecto> reflejarUniforms(const std::string & fuente)` | Analisa o fonte GLSL linha por linha, ignorando comentários, e retorna os uniforms `float`, `vec2`, `vec3`, `vec4` e `sampler2D` declarados um a um, sem repetir e excluindo os que o motor define; um `vec4` com `color` em seu comentário é marcado como cor. |
| `bool sincronizarParametros(const std::vector<UniformEfecto> & uniforms,std::vector<funshi::escena::ParametroEfecto> & parametros)` | Refaz `parametros` na ordem de `uniforms`, preservando os valores dos que coincidem em nome e tipo e iniciando os novos em 0 (as cores em branco). Retorna `true` se a lista mudou. |

### [`Rendering/Efectos/ReflexionUniforms.cpp`](../../FunshiEngineGL/src/Rendering/Efectos/ReflexionUniforms.cpp)

#### Funções livres e internas

| Função | Descrição |
|---|---|
| `bool esIdentificador(const std::string & s)` | Indica se a string é um identificador GLSL válido: não vazia, começa com letra ou `_` e contém apenas letras, dígitos ou `_`. |

### [`Rendering/Efectos/ResolucionEfectos.h`](../../FunshiEngineGL/src/Rendering/Efectos/ResolucionEfectos.h)

#### `struct Rendering::FuenteEfecto`

Entrada da resolução de efeitos de componente: dados do componente `EfectoPantalla`, matriz de mundo do objeto e ponteiros para seu estado de jogo (peso, se o peso foi inicializado e tempo visível), que são lidos e atualizados.

#### `struct Rendering::EfectoResuelto`

Efeito de componente desenhado no frame: caminho do fragment, intensidade final, tempo visível, ponteiro para seus uniforms com nome, ordem e prioridade.

#### `struct Rendering::VistaEfectos`

Dados da vista para resolver efeitos: posição da câmera, nome do objeto câmera que desenha, se é a vista do editor (que só mostra efeitos com pré-visualização) e delta de tempo.

#### Funções livres e internas

| Função | Descrição |
|---|---|
| `float distanciaZona(const funshi::escena::EfectoPantalla & datos,const glm::mat4 & mundo,const glm::vec3 & punto)` | Calcula a distância em unidades de mundo de `punto` até a zona do efeito (caixa ou esfera de `tamano` transformada por `mundo`); retorna 0 se o ponto estiver dentro e `1e30` se a matriz não for invertível. |
| `float pesoObjetivo(const funshi::escena::EfectoPantalla & datos,const glm::mat4 & mundo,const VistaEfectos & vista)` | Retorna o peso alvo (0 a 1) do efeito para a visão antes dos fades: no modo zona, 1 dentro e decrescente de acordo com `distanciaMezcla` fora; no modo câmera, 1 se não nomear câmera ou se nomear a que desenha. |
| `std::vector<EfectoResuelto> resolverEfectos(std::vector<FuenteEfecto> & fuentes,const VistaEfectos & vista)` | Atualiza o peso de cada fonte em direção ao seu alvo conforme os tempos de fade de entrada e saída e seu tempo visível, e retorna a cadeia de efeitos visíveis: um efeito por shader (vence a maior prioridade e depois a maior intensidade), ordenados por `orden`, prioridade decrescente e ordem de aparição. |

### [`Rendering/Efectos/ResolucionEfectos.cpp`](../../FunshiEngineGL/src/Rendering/Efectos/ResolucionEfectos.cpp)

#### `struct Rendering::resolverEfectos::Candidato`

Estrutura local de `resolverEfectos` que guarda um efeito resolvido e o índice de sua fonte, usado para desempatar a ordem.

#### Funções livres e internas

| Função | Descrição |
|---|---|
| `float positivo(float v)` | Retorna o valor se for finito e positivo, ou 0 caso contrário. |

### [`Rendering/Efectos/VistaPreviaEfecto.h`](../../FunshiEngineGL/src/Rendering/Efectos/VistaPreviaEfecto.h)

#### `class Rendering::VistaPreviaEfecto`

Pré-visualização da oficina de efeitos: compila um fragment com um gerenciador de shaders próprio e o aplica sobre um padrão de teste ou uma imagem do projeto em um `RenderTarget` próprio, cuja textura a interface exibe.

| Função | Descrição |
|---|---|
| `explicit VistaPreviaEfecto(Backend::IRenderBackend & backend)` | Constrói a pré-visualização sobre o backend dado e cria seu próprio `GestorShaders`. |
| `~VistaPreviaEfecto()` | Destrutor padrão; libera o gerenciador de shaders, o target e as texturas que possuir. |
| `std::string compilar(const std::string & fuente)` | Registra o código-fonte com o vertex shader de efeitos sob o programa `taller:vista` e o compila. Retorna uma string vazia se compilar ou a mensagem de erro caso contrário. |
| `bool compilado() const` | Retorna `true` se a última compilação foi bem-sucedida. |
| `bool fijarImagen(const std::string & ruta,TextureManager * texturas)` | Define a imagem de origem carregando `ruta` a partir do gerenciador de texturas e enviando-a à GPU; com caminho vazio volta ao padrão de teste. Retorna `false` se o carregamento falhar ou faltar o gerenciador com um caminho não vazio. |
| `void * dibujar(int ancho,int alto,const Valores & valores,TextureManager * texturas)` | Desenha o efeito compilado em um target do tamanho solicitado sobre a imagem de origem, definindo os uniforms do motor e os nomeados (carregando uma vez por caminho as texturas de parâmetros), e restaura o estado gráfico. Retorna o identificador de textura para o ImGui, ou `nullptr` se não houver shader válido, o tamanho for inválido ou o target não puder ser criado. |
| `void destruir()` | Libera o padrão de teste próprio, a imagem, as texturas de parâmetros e o target, invalida o gerenciador de shaders e marca como não compilado. Deve ser chamada com o contexto gráfico vivo. |
| `void asegurarPatron()` | Cria a textura do padrão de teste de 256x256 se ainda não existir uma textura de origem e o backend estiver disponível. |

#### `struct Rendering::VistaPreviaEfecto::Valores`

Valores com os quais a pré-visualização é desenhada: intensidade, tempo, quatro parâmetros e ponteiro opcional para os uniforms com nome.

## Rendering/Escena

Renderização da cena 3D e 2D do editor e do jogo. `SceneRenderer` orquestra cada frame (céu, grade, sombras, objetos, sprites, tilemaps, terrenos, partículas, canvas 3D, marcadores, destaque de seleção e pré-visualizações de câmera), apoiado em módulos de CPU para o descarte por frustum, distância e tamanho, a oclusão Hi-Z, a ordenação e o agrupamento de desenhos, os lotes estáticos combinados e os destinos de renderização para textura.

### [`Rendering/Escena/DescarteObjetos.h`](../../FunshiEngineGL/src/Rendering/Escena/DescarteObjetos.h)

#### `struct Rendering::Frustum`

Seis planos normalizados da câmera (esquerdo, direito, inferior, superior, próximo e distante) extraídos de projeção por vista, com a normal voltada para dentro.

| Função | Descrição |
|---|---|
| `static Frustum desdeMatriz(const glm::mat4 & proyeccionPorVista)` | Extrai os seis planos do frustum da matriz projeção vezes vista (método de Gribb e Hartmann) e os normaliza. |
| `bool cajaVisible(const glm::vec3 & minimo,const glm::vec3 & maximo) const` | Indica se a caixa no mundo toca o volume da câmera testando o canto mais interno contra cada plano; é conservadora e pode considerar visível uma caixa grande perto de um canto. |

#### `struct Rendering::ReglasDescarte`

Regras de descarte de uma passada: se descarta por frustum e por distância, a distância máxima (0 ou menos, sem limite) e o tamanho mínimo em pixels na tela (0 sem mínimo, somente em perspectiva).

#### `class Rendering::DescarteObjetos`

Descarte de objetos de uma passada a partir de suas caixas no mundo, sem acesso à GPU: descarta-os por estarem fora do frustum, mais distantes que a distância máxima ou por ocuparem menos pixels que o mínimo, e calcula a fração da tela para escolher o nível de detalhe.

| Função | Descrição |
|---|---|
| `DescarteObjetos(const glm::mat4 & vista,const glm::mat4 & proyeccion,int altoPx,const ReglasDescarte & reglas)` | Constrói o descartador: extrai o frustum de projeção por vista, a posição da câmera a partir da inversa da vista, se a projeção é perspectiva e as escalas para converter tamanhos em pixels e em fração da tela com a altura `altoPx`. |
| `bool descartar(const glm::vec3 & minimo,const glm::vec3 & maximo,MotivoDescarte & motivo) const` | Retorna `true` se o objeto com essa caixa não for desenhado e deixa o motivo em `motivo`: fora do frustum, distância ao ponto mais próximo maior ou igual à máxima, ou diâmetro projetado menor que o mínimo em pixels. |
| `const glm::vec3 & camara() const` | Retorna a posição da câmera no mundo. |
| `float fraccionPantalla(const glm::vec3 & minimo,const glm::vec3 & maximo) const` | Retorna a fração da altura da tela ocupada pelo diâmetro da esfera que envolve a caixa; em ortográfica não depende da distância. |

#### Funções livres e internas

| Função | Descrição |
|---|---|
| `void cajaEnMundo(const glm::mat4 & modelo,const glm::vec3 & minimoLocal,const glm::vec3 & maximoLocal,glm::vec3 & minimo,glm::vec3 & maximo)` | Calcula a caixa alinhada no mundo de uma caixa local transformada por `modelo`, transformando o centro e estendendo a metade com o valor absoluto da matriz (método de Arvo). |
| `float distanciaMasLejana(const glm::vec3 & punto,const glm::vec3 & minimo,const glm::vec3 & maximo)` | Retorna a distância de `punto` até o canto mais distante da caixa. |

### [`Rendering/Escena/LoteEstatico.h`](../../FunshiEngineGL/src/Rendering/Escena/LoteEstatico.h)

#### `struct Rendering::PiezaLoteEstatico`

Submalha estática candidata a ser combinada em um lote, independente de OpenGL: índice de origem do chamador, objeto, malha e intervalo de índices, material e sua assinatura, matriz de modelo, centro no mundo, distância máxima e prioridade de renderização.

#### `struct Rendering::ClaveLoteEstatico`

Chave de agrupamento de um lote estático: célula XZ, assinatura de material, prioridade de renderização, flags de atributos de vértice e número da partição dentro do grupo.

| Função | Descrição |
|---|---|
| `bool operator ==(const ClaveLoteEstatico & o) const` | Compara duas chaves campo a campo. |

#### `struct Rendering::HashClaveLoteEstatico`

Functor de hash de `ClaveLoteEstatico` para contêineres não ordenados.

| Função | Descrição |
|---|---|
| `std::size_t operator ()(const ClaveLoteEstatico & k) const` | Retorna o hash FNV-1a de todos os campos da chave. |

#### `struct Rendering::LoteEstaticoHorneado`

Lote estático pronto para desenhar: malha combinada em espaço de mundo, índice da peça representante, quantidade de objetos distintos e distância máxima (-1 se alguma peça não a define).

#### `class Rendering::CacheLotesEstaticos`

Cache de lotes estáticos gerados (bake) por cena. Agrupa as peças por célula, material, prioridade e atributos, divide os grupos que excedem `kMaxVerticesLote`, reutiliza as malhas enquanto sua impressão digital não mudar e avisa o chamador quando descarta uma malha para que ele libere sua cópia na GPU.

| Função | Descrição |
|---|---|
| `Resultado construir(const std::vector<PiezaLoteEstatico> & piezas,const std::function<void (std::uint64_t)> & alDescartarMalla=nullptr)` | Agrupa as peças, divide cada grupo em blocos que respeitem o máximo de vértices, reutiliza ou volta a fazer o bake da malha de cada bloco de duas ou mais peças e despeja as entradas sem uso por mais de 120 quadros, chamando `alDescartarMalla` com o id de cada malha descartada. Retorna os lotes e as peças não agrupadas. |
| `void limpiar(const std::function<void (std::uint64_t)> & alDescartarMalla=nullptr)` | Esvazia o cache chamando `alDescartarMalla`, se tiver sido passado, com o id de cada malha armazenada. |
| `std::size_t cantidadEnCache() const` | Retorna a quantidade de lotes guardados no cache. |
| `std::size_t bytesEnCache() const` | Retorna os bytes de geometria dos lotes em cache tal como são enviados à GPU: posições, normais, UV, segundo conjunto de UV, tangentes, bitangentes e índices. |

#### `struct Rendering::CacheLotesEstaticos::Resultado`

Resultado de `construir`: lotes a desenhar, índices de origem das peças desenhadas isoladamente e quantidades de lotes reconstruídos e reutilizados.

#### `struct Rendering::CacheLotesEstaticos::Entrada`

Entrada do cache: impressão digital das peças, malha gerada e último quadro de uso.

#### `class Rendering::CacheLotesPorVista`

Caches de lotes estáticos por vista: a passada principal e a pré-visualização de cada câmera têm a sua, porque cada vista descarta com sua câmera e vê outro conjunto de peças, assim duas vistas da mesma célula e material não voltam a assar o lote a cada quadro. A memória extra é a geometria assada de cada pré-visualização viva.

| Função | Descrição |
|---|---|
| `CacheLotesEstaticos & vista(IdVista id)` | Retorna o cache da vista (`nullptr` é a passada principal; uma pré-visualização é identificada pelo objeto de sua câmera) e o cria na primeira vez. A referência continua válida enquanto a vista não for despejada. |
| `void conservarVistas(const std::vector<IdVista> & vivas,const std::function<void (std::uint64_t)> & alDescartarMalla=nullptr)` | Despeja os caches das pré-visualizações que não estão em `vivas` (a câmera foi apagada, deixou de pintar ou não há interface do editor), chamando `alDescartarMalla` com o id de cada malha descartada. O cache da passada principal não é despejado. |
| `void limpiar(const std::function<void (std::uint64_t)> & alDescartarMalla=nullptr)` | Esvazia todos os caches, incluindo o da passada principal, avisando de cada malha descartada. |
| `std::size_t cantidadVistasPrevias() const` | Retorna a quantidade de pré-visualizações com cache, sem contar a principal. |
| `std::size_t cantidadEnCache() const` | Retorna a quantidade de lotes guardados entre todas as vistas. |
| `std::size_t bytesEnCache() const` | Retorna os bytes de geometria em cache entre todas as vistas. |

#### Funções livres e internas

| Função | Descrição |
|---|---|
| `std::shared_ptr<Mesh> hornearLoteEstatico(const std::vector<PiezaLoteEstatico> & piezas,const std::string & nombreSubMalla)` | Constrói uma malha combinada em espaço do mundo com as peças: transforma vértices, normais e tangentes com a matriz de cada peça, inverte a ordem dos triângulos se o determinante for negativo, omite peças sem normais ou com índices inválidos e cria uma submalha com `nombreSubMalla`. |
| `std::uint64_t huellaPiezasLote(const std::vector<PiezaLoteEstatico> & piezas)` | Retorna uma impressão digital FNV-1a da composição do grupo: quantidade, objetos, malhas, intervalos de índices, assinaturas de material e matrizes (com -0 normalizado para 0). |

### [`Rendering/Escena/LoteEstatico.cpp`](../../FunshiEngineGL/src/Rendering/Escena/LoteEstatico.cpp)

#### Funções livres e internas

| Função | Descrição |
|---|---|
| `void mezclarBytes(std::uint64_t & h,const void * data,std::size_t len)` | Mistura `len` bytes no hash FNV-1a de 64 bits `h`. |
| `template<typename T> void mezclarPod(std::uint64_t & h,const T & v)` | Mistura os bytes de um valor trivial no hash FNV-1a `h`. |
| `bool mat3Finita(const glm::mat3 & m)` | Indica se os nove elementos da matriz são finitos. |
| `std::uint8_t flagsDeMalla(const Mesh * m)` | Retorna as flags de atributos da malha: bit 0 UVs, bit 1 tangentes e bit 2 segundo conjunto de UVs completo; 0 se a malha for nula. |
| `int celdaCoord(float v)` | Retorna o índice de célula da coordenada dividindo por `kTamCelda` (24 unidades) e arredondando para baixo. |

### [`Rendering/Escena/OclusionHiZ.h`](../../FunshiEngineGL/src/Rendering/Escena/OclusionHiZ.h)

#### `class Rendering::OclusionHiZ`

Oclusão Hi-Z da passada principal. Após os opacos, reduz a profundidade da cena a uma imagem pequena e solicita sua leitura assíncrona à GPU; quando ela chega, monta uma `PiramideProfundidad` e descarta os objetos ocultos enquanto a câmera permanecer parecida com a da captura.

| Função | Descrição |
|---|---|
| `explicit OclusionHiZ(Backend::IRenderBackend & backend)` | Constrói a oclusão sobre o backend dado, sem capturas nem pirâmide. |
| `~OclusionHiZ()` | Destrutor padrão: libera o destino reduzido e o shader de redução. |
| `OclusionHiZ(const OclusionHiZ &) = delete` | Construtor de cópia excluído: `OclusionHiZ` não pode ser copiado. |
| `OclusionHiZ & operator =(const OclusionHiZ &) = delete` | Operador de atribuição por cópia excluído: `OclusionHiZ` não pode ser copiado. |
| `void empezarPasada(const glm::mat4 & vista,const glm::mat4 & proyeccion)` | Salva a câmera atual, coleta a leitura concluída do backend se corresponder a uma captura em andamento e reconstrói a pirâmide com ela, e ativa o descarte somente se a pirâmide for válida e a câmera for parecida com a da captura. |
| `void capturar(GestorShaders & shaders,RenderTarget & destino,int ancho,int alto)` | Reduz a profundidade do destino a uma imagem de até 256 px de largura com o shader `hiz_reducir`, inicia sua leitura assíncrona e volta a vincular o destino com seu viewport e teste de profundidade. Não faz nada se não houver leitura assíncrona, profundidade legível ou shader, ou se já houver três leituras em andamento. |
| `bool tapada(const glm::vec3 & minimo,const glm::vec3 & maximo) const` | Indica se a caixa fica oculta segundo a pirâmide; só retorna `true` enquanto o descarte permanece ativo. |
| `bool activa() const` | Indica se o descarte por oclusão se encontra ativo na passada atual. |
| `void terminarPasada()` | Desativa o descarte por oclusão ao terminar a passada. |
| `void invalidar()` | Descarta a pirâmide e as leituras em andamento e desativa o descarte, por exemplo diante de uma cena nova ou de um corte de câmera. |
| `static bool camaraParecida(const glm::mat4 & vistaA,const glm::mat4 & proyA,const glm::mat4 & vistaB,const glm::mat4 & proyB)` | Indica se duas câmeras têm a mesma projeção, posições a menos de 1 unidade e direções a menos de 10 graus. |

#### `struct Rendering::OclusionHiZ::Captura`

Leitura de profundidade em andamento: identificador da cópia no backend e a vista e a projeção com que foi capturada.

### [`Rendering/Escena/OrdenDibujo.h`](../../FunshiEngineGL/src/Rendering/Escena/OrdenDibujo.h)

#### `struct Rendering::ClaveDibujo`

Dados de uma malha visível para ordená-la: se é transparente, distância da câmera ao centro de sua caixa, identidade do material da primeira região e índice na hierarquia para desempatar.

#### `struct Rendering::ClaveInstancia`

Dados de uma malha visível para o instanciamento: se pode ser agrupada, a malha, a assinatura de material, se sua matriz é espelhada e o nível de detalhe.

#### `struct Rendering::TramoDibujo`

Trecho de desenhos consecutivos de uma sequência: posição inicial e quantidade.

#### `struct Rendering::ClaveSprite`

Dados de um sprite já ordenado que os sprites de um mesmo desenho instanciado compartilham: caminho da textura (nulo ou vazio para cor plana), filtro por vizinho mais próximo, região UV e tonalidade.

#### Funções livres e internas

| Função | Descrição |
|---|---|
| `void ordenarDibujos(std::vector<ClaveDibujo> & claves)` | Ordena os desenhos do quadro: primeiro os opacos por trecho de distância, material e da frente para trás; no final, os transparentes de trás para frente, desempatando por índice. |
| `void mezclarFirmaMaterial(std::size_t & firma,const IMaterial & material)` | Mistura em `firma` os valores com que um material é desenhado: cores, brilho, escala e deslocamento de UV, caminhos de mapas e shaders, face dupla, modo de transparência e limiar de recorte alfa. |
| `void mezclarFirma(std::size_t & firma,std::size_t valor)` | Combina `valor` em `firma` com a mistura de hash no estilo `hash_combine`. |
| `void mezclarFirma(std::size_t & firma,const float * valores,int cantidad)` | Combina em `firma` os bits de cada um dos `cantidad` floats. |
| `std::vector<std::vector<std::size_t>> agruparInstancias(const std::vector<ClaveInstancia> & claves)` | Agrupa as malhas candidatas com a mesma malha, assinatura, espelhamento e nível de detalhe. Retorna os grupos como posições em `claves`, na ordem de seu primeiro membro; as não candidatas ficam em grupos próprios. |
| `std::vector<TramoDibujo> agruparSpritesContiguos(const std::vector<ClaveSprite> & claves)` | Divide a sequência de sprites em trechos de sprites consecutivos com o mesmo caminho de textura, filtro, região e tonalidade, sem reordenar: os trechos cobrem a sequência em ordem, então desenhar cada trecho numa chamada rasteriza o mesmo na mesma ordem. |
| `std::vector<TramoDibujo> agruparTramosIguales(const std::vector<int> & clases)` | Divide uma sequência de classes em trechos consecutivos da mesma classe, sem reordenar; o terreno o usa com a faixa de índices de cada nó. |

### [`Rendering/Escena/OrdenDibujo.cpp`](../../FunshiEngineGL/src/Rendering/Escena/OrdenDibujo.cpp)

#### Funções livres e internas

| Função | Descrição |
|---|---|
| `int tramo(float distancia)` | Retorna a faixa de distância: 0 até 1 unidade e depois uma para cada potência de 2. |
| `bool mismaRuta(const char * a,const char * b)` | Indica se dois caminhos de textura são o mesmo; um nulo e um vazio contam como o mesmo (cor plana). |
| `bool spritesCompatibles(const ClaveSprite & a,const ClaveSprite & b)` | Indica se dois sprites podem ir no mesmo desenho: mesmo caminho, filtro, região e tonalidade, com os valores exatos. |

### [`Rendering/Escena/PiramideProfundidad.h`](../../FunshiEngineGL/src/Rendering/Escena/PiramideProfundidad.h)

#### `class Rendering::PiramideProfundidad`

Pirâmide de profundidade na CPU para oclusão Hi-Z: níveis com metade do tamanho em que cada pixel guarda a profundidade mais distante de seu bloco. Uma caixa fica oculta se seu ponto mais próximo ficar atrás do máximo dos pixels que cobre.

| Função | Descrição |
|---|---|
| `void fijar(std::vector<float> nivel0,int ancho,int alto,const glm::mat4 & vistaProyeccion)` | Obtém o nível 0 de profundidades de janela e a vista-projeção de sua passada e constrói os níveis reduzindo blocos de 2x2 ao máximo até 1x1. Deixa a pirâmide inválida se as dimensões não coincidirem com os dados. |
| `void invalidar()` | Apaga todos os níveis; a pirâmide fica inválida. |
| `bool valida() const` | Indica se a pirâmide tem níveis. |
| `const glm::mat4 & vistaProyeccion() const` | Retorna a matriz vista-projeção da passada que produziu a profundidade. |
| `int ancho() const` | Retorna a largura do nível 0, ou 0 se não for válida. |
| `int alto() const` | Retorna a altura do nível 0, ou 0 se não for válida. |
| `bool tapada(const glm::vec3 & minimo,const glm::vec3 & maximo) const` | Projeta os oito cantos da caixa, escolhe o nível onde ela cobre no máximo 4x4 pixels e retorna `true` se sua profundidade mais próxima for maior que a máxima desses pixels. Retorna `false` se não for válida, se a caixa cruzar o plano da câmera ou se ficar fora da tela. |
| `static void empacar(float profundidad,std::uint8_t rgba[4])` | Codifica uma profundidade em [0, 1] em 24 bits RGB arredondando para cima, com alfa 255. |
| `static float desempacar(const std::uint8_t rgba[4])` | Decodifica a profundidade de 24 bits salva nos canais RGB. |
| `float maximoEn(int nivel,int x0,int y0,int x1,int y1) const` | Retorna a profundidade máxima do retângulo de pixels do nível fornecido, recortado a seus limites. |

### [`Rendering/Escena/ProyeccionCamara.h`](../../FunshiEngineGL/src/Rendering/Escena/ProyeccionCamara.h)

#### Funções livres e internas

| Função | Descrição |
|---|---|
| `inline bool esOrtografica(const float p[16])` | Indica se a matriz de projeção em ordem de colunas é ortográfica (elemento 11 igual a 0). |
| `inline float nearDesdeProyeccion(const float p[16])` | Retorna a distância até o plano próximo de uma projeção perspectiva calculada com os elementos 10 e 14; retorna 0 em ortográfica e 0.01 se a matriz não permitir obter um valor positivo finito. |

### [`Rendering/Escena/RenderTarget.h`](../../FunshiEngineGL/src/Rendering/Escena/RenderTarget.h)

#### `class RenderTarget`

Wrapper RAII de um destino de renderização para textura do backend (um FBO no OpenGL) com texturas de cor e profundidade. É usado pelas pré-visualizações de câmera, pelo destaque e pela oclusão Hi-Z. O tamanho em uso coincide com o das texturas, salvo com `resizeReservando`, que deixa as texturas maiores e desenha no sub-retângulo (0, 0, largura, altura); o painel de cena o usa durante a transição de viewport.

| Função | Descrição |
|---|---|
| `void destroy()` | Destrói o destino no backend se existir e deixa os handles inválidos e em 0 o tamanho em uso e o das texturas. |
| `void crear(int anchoTexturas,int altoTexturas)` | Destrói o destino atual, cria um com texturas de `anchoTexturas` por `altoTexturas` e obtém suas texturas de cor e profundidade; se a criação falhar, fica vazio. |
| `explicit RenderTarget(Rendering::Backend::IRenderBackend & backend)` | Constrói um destino vazio associado ao backend com o qual criará seus recursos. |
| `~RenderTarget()` | Destrutor: destrói o destino no backend. |
| `RenderTarget(const RenderTarget &) = delete` | Construtor de cópia excluído: `RenderTarget` não pode ser copiado. |
| `RenderTarget & operator =(const RenderTarget &) = delete` | Operador de atribuição por cópia excluído: `RenderTarget` não pode ser copiado. |
| `void resize(int w,int h)` | Deixa o destino com texturas do tamanho exato dado e obtém suas texturas de cor e profundidade: recria-o se o tamanho em uso ou o das texturas for outro. Não faz nada se o tamanho não for positivo ou se já tiver esse tamanho exato; se a criação falhar, fica vazio. |
| `void resizeReservando(int w,int h,int reservaAncho,int reservaAlto)` | Fixa o tamanho em uso em `w` por `h` sem recriar o destino enquanto suas texturas bastarem; se não bastarem, recria-as com `max(w, reservaAncho)` por `max(h, reservaAlto)`. Desenha-se no retângulo (0, 0, `w`, `h`) e mostra-se com as UV de `getUvMaxU` e `getUvMaxV`. Não faz nada se o tamanho não for positivo; se a criação falhar, fica vazio. |
| `void bind()` | Vincula o destino como framebuffer de desenho, se existir. |
| `void unbind()` | Volta a vincular o framebuffer padrão da janela. |
| `Rendering::Backend::Handle getTargetHandle() const` | Retorna o handle do destino no backend. |
| `Rendering::Backend::Handle getColorTexture() const` | Retorna o handle da textura de cor. |
| `Rendering::Backend::Handle getDepthTexture() const` | Retorna o handle da textura de profundidade, ou `kInvalidHandle` se o backend não a expuser. |
| `int getWidth() const` | Retorna a largura em uso em pixels. |
| `int getHeight() const` | Retorna a altura em uso em pixels. |
| `int getAllocatedWidth() const` | Retorna a largura das texturas em pixels; coincide com a largura em uso, salvo com `resizeReservando`. |
| `int getAllocatedHeight() const` | Retorna a altura das texturas em pixels; coincide com a altura em uso, salvo com `resizeReservando`. |
| `float getUvMaxU() const` | Retorna a coordenada U onde termina a largura em uso (a largura em uso dividida pela das texturas), ou 1 se não houver texturas. |
| `float getUvMaxV() const` | Retorna a coordenada V onde termina a altura em uso (a altura em uso dividida pela das texturas), ou 1 se não houver texturas. |

### [`Rendering/Escena/ResaltadoSeleccion.h`](../../FunshiEngineGL/src/Rendering/Escena/ResaltadoSeleccion.h)

#### `struct ResaltadoSeleccion::Parametros`

Parâmetros resolvidos da borda de seleção: cor, larguras do núcleo e da queda, espessura, período e alfa da linha da parte oculta e raio em pixels percorrido pelos shaders de distância.

#### Funções livres e internas

| Função | Descrição |
|---|---|
| `Parametros resolver(const Apariencia * apariencia,float escalaInterfaz)` | Retorna os parâmetros do destaque: cor de destaque efetiva do perfil (ou a padrão se for nulo) e larguras escaladas pela escala de interface limitada a [0.5, 4] (1 se não for finita), com o raio limitado a [1, 20]. |
| `float alfaHalo(float distancia,const Parametros & p)` | Retorna o alfa da borda à distância dada em pixels: 1 dentro do núcleo e caindo com `smoothstep` até 0 no final da queda; 0 para distâncias negativas ou não finitas. |
| `float alfaOculto(float distancia,float x,float y,const Parametros & p)` | Retorna o alfa da linha pontilhada da parte oculta no pixel (`x`, `y`): `alfaOculto` na metade de cada período diagonal dentro da espessura, e 0 nos demais casos. |
| `float distanciaVista(float profundidad,float p10,float p14,bool ortografica)` | Converte uma profundidade do z-buffer em [0, 1] em distância de vista positiva usando os elementos 10 e 14 da projeção, em perspectiva ou ortográfica; retorna 0 se o denominador for nulo. |
| `float margen(float distancia)` | Retorna a margem de profundidade para considerar um fragmento visível: 0.2 % da distância com um mínimo de 0.01. |
| `bool esVisible(float distanciaObjeto,float distanciaEscena)` | Indica se o fragmento do objeto fica à frente do que é visível na cena, com a margem de profundidade dessa distância. |

### [`Rendering/Escena/ResaltadoSeleccion.cpp`](../../FunshiEngineGL/src/Rendering/Escena/ResaltadoSeleccion.cpp)

#### Funções livres e internas

| Função | Descrição |
|---|---|
| `float acotar(float v,float minimo,float maximo)` | Retorna o valor limitado a [`minimo`, `maximo`]. |
| `float smoothstep(float a,float b,float x)` | Retorna a interpolação suave cúbica de `x` entre `a` e `b`; se `b <= a`, retorna um degrau em `a`. |

### [`Rendering/Escena/SceneRenderer.h`](../../FunshiEngineGL/src/Rendering/Escena/SceneRenderer.h)

#### `class SceneRenderer`

Passada de renderização da cena que consome os `GameObject` apenas como dados por meio de um `FrameContext`. É dona do `MeshRenderer` e dos renderers de grade, sombras, sprites, tilemaps, terrenos, partículas, canvas 3D e impostores, do cache de lotes estáticos, da oclusão Hi-Z, dos efeitos de tela e dos destinos de pré-visualizações e destaque, e acessa a GPU apenas por meio de `IRenderBackend`.

| Função | Descrição |
|---|---|
| `explicit SceneRenderer(Rendering::Backend::IRenderBackend & backend)` | Constrói o renderer sobre o backend injetado: cria o `MeshRenderer` e a passada de efeitos e atribui o backend a todos os renderers internos. |
| `~SceneRenderer()` | Destrutor padrão: libera os renderers e destinos que possui. |
| `void setTextureManager(TextureManager * textureManager)` | Injeta o gerenciador de texturas compartilhadas no `MeshRenderer`, nos renderers de sprites, tilemaps, terrenos, partículas e canvas 3D e na passada de efeitos. |
| `void setResolvedorMateriales(IResolutorMateriales * resolvedor)` | Injeta no `MeshRenderer` o resolvedor que decide o material de cada região de uma malha. |
| `void setGestorShaders(Rendering::GestorShaders * gestorShaders)` | Armazena o gerenciador de shaders e o distribui para a passada de efeitos, o `MeshRenderer`, os impostores, o renderer de linhas global e os renderers de sprites, tilemaps, terrenos, partículas e canvas 3D. |
| `Rendering::TerrenoRenderer & getTerrenoRenderer()` | Retorna o `TerrenoRenderer` interno, que a ferramenta de pincéis usa para enviar a área modificada e desenhar o anel do pincel. |
| `void render(const FrameContext & ctx,GameObject * activeCameraObject,CameraComponent * camara)` | Renderiza o frame a partir da câmera ativa: prepara as sombras, desenha as pré-visualizações, coleta o destaque e resolve os efeitos de tela, e em seguida desenha a passada principal no destino do painel ou na janela, passando por um destino próprio quando há efeitos, destaque ou oclusão. Se o contexto traz reserva para o destino do painel, reserva-o com `resizeReservando` e desenha no sub-retângulo do tamanho pedido. |
| `const std::vector<std::unique_ptr<RenderTarget>> & viewportTargets() const` | Retorna os destinos de renderização das pré-visualizações de câmera geradas no último frame; fica vazio quando o frame não tem interface do editor. |
| `const std::vector<GameObject * > & viewportObjects() const` | Retorna os objetos de câmera que geraram cada pré-visualização, na mesma ordem que `viewportTargets()`. |
| `const Rendering::CacheLotesPorVista & lotesEstaticos() const` | Retorna os caches do lote estático da passada principal e de cada pré-visualização. |
| `void limpiarCachesEscena()` | Libera os caches de GPU ligados à cena atual (lotes estáticos, impostores, malhas de tilemaps e do `MeshRenderer`, partículas, canvas e terrenos) sem descartar shaders nem texturas compartilhadas. |
| `void purgarTexturasExpiradas()` | Solicita ao `MeshRenderer` que libere as texturas compartilhadas expiradas. |
| `void destruir()` | Libera com o contexto gráfico ativo todos os recursos de GPU do renderer: lotes, impostores, grade, efeitos, cubemap e cubo do skybox, sprites, partículas, canvas, tilemaps, terrenos, o shader do renderer de linhas e os destinos e programas do realce. |
| `static void colorFondo(const FrameContext & ctx,float out[3])` | Escreve em `out` a cor de limpeza do frame: a do contexto, se ele a trouxer, ou o fundo efetivo do perfil de aparência (preto se também não houver perfil). |
| `void dibujarViewportsPrevios(const FrameContext & ctx)` | Para cada câmera com pré-visualização ativa, desenha a cena em um destino de 400x250, reutilizando o do frame anterior para o mesmo objeto, e substitui as listas de destinos e objetos. Não faz nada se o backend não estiver disponível. Sem interface do editor (`hayInterfazEditor` falso) vincula cada câmera com pré-visualização ao seu objeto, mas não desenha nem cria destinos e deixa as listas vazias. Ao terminar despeja os caches de lote estático das pré-visualizações que não foram desenhadas no quadro. |
| `void dibujarEscena(const FrameContext & ctx,const float view[16],const float projection[16],GameObject * camaraOjo,int viewportAncho,int viewportAlto,bool esPasadaPrincipal)` | Desenha a cena com a vista e a projeção informadas: configura o renderer de linhas e o horizonte, desenha o céu (fora do 2D) e a grade, define a névoa e as luzes, e desenha objetos, terrenos, tilemaps, sprites (no modo malha, se for o caso), partículas, canvas 3D e, na passada principal, a guia de eixo. Os objetos usam o cache de lote estático da vista: o principal ou o da câmera da pré-visualização. |
| `void prepararLucesFrame(const FrameContext & ctx)` | Passa ao `MeshRenderer` as luzes do frame e a luz ambiente global. |
| `void prepararSombras(const FrameContext & ctx,CameraComponent * camara)` | Monta a entrada de `PasadaSombras` com as luzes e seus donos, os objetos, os terrenos (fora do 2D), o tamanho do framebuffer e a posição e frente da câmera, e executa a passada que gera os mapas de profundidade do frame. |
| `void dibujarGameObjectsConOjo(const FrameContext & ctx,GameObject * camaraOjo,const float view[16],const float projection[16],int anchoPx,int altoPx)` | Desenha as malhas dos objetos aplicando as regras de descarte de `ConfigRendimiento`, recorte por clusters, oclusão Hi-Z, ordem de desenho, instanciação, lotes estáticos e impostores de acordo com a configuração; depois desenha os marcadores de depuração e por último as camadas de primeiro plano e overlay com a projeção de primeiro plano após limpar a profundidade. Com a ordem, o instanciamento ou o lote ativos resolve uma única vez o material de cada região de cada malha visível e o usa para a ordem, o instanciamento, o lote e o desenho. |
| `void dibujarObjectConOjo(const FrameContext & ctx,GameObject * object,GameObject * camaraOjo,const float view[16],const float projection[16],bool mallas=true,bool marcadores=true)` | Processa um objeto ativo: se `mallas` for verdadeiro, resolve sua malha, descarta-a ou a envia para impostor, para a lista de pendentes de sua camada ou a desenha diretamente com o nível de detalhe escolhido; se `marcadores` for verdadeiro, desenha os marcadores de luz e câmera e o collider visível. |
| `bool cajaMalla(const Mesh * malla,const float modelo[16],glm::vec3 & minimo,glm::vec3 & maximo)` | Calcula a caixa no mundo da malha com a matriz dada, mantendo em cache a caixa local por malha conforme sua quantidade de vértices e revisão de geometria. Retorna `false` se a malha for nula, tiver ossos ou se não for possível calcular seus limites. |
| `bool descartarMalla(const FrameContext & ctx,GameObject * object,const glm::vec3 & minimo,const glm::vec3 & maximo)` | Indica se o objeto com essa caixa não é desenhado por frustum, distância, tamanho ou oclusão, registrando o motivo nas estatísticas. O objeto selecionado nunca é descartado. |
| `void dibujarCanvas3D(const FrameContext & ctx,const float view[16],const float projection[16],GameObject * camaraOjo,int viewportAncho,int viewportAlto,bool esPasadaPrincipal)` | Desenha os canvas no modo câmera (apenas a partir de sua câmera ou na vista do editor) e no modo mundo, ordenados do mais distante ao mais próximo; na passada principal do editor acrescenta o contorno do canvas selecionado e do elemento selecionado. |
| `void dibujarParticulas(const FrameContext & ctx,const float view[16],const float projection[16])` | Desenha as partículas do sistema da cena se ele existir e tiver partículas. |
| `void dibujarSprites(const FrameContext & ctx,const float view[16],const float projection[16])` | Coleta os objetos ativos com `SpriteRenderer`, ordena-os de forma estável pelo Z de sua matriz de mundo (de trás para a frente) e desenha cada sprite com sua textura, tonalidade, tamanho, retângulo UV (invertido se tiver espelhamento horizontal) e filtro. Desenha-os por trechos de sprites consecutivos com a mesma textura, filtro, região e tonalidade (`agruparSpritesContiguos`), cada trecho com `SpriteRenderer::dibujarLote`, sem mudar a ordem. |
| `void dibujarTilemaps(const FrameContext & ctx,const float view[16],const float projection[16])` | Coleta os objetos ativos com `Tilemap` e malha com bake, ordena-os de forma estável pelo Z de sua matriz de mundo e desenha cada malha com a imagem de seu tileset. |
| `void dibujarTerrenos(const FrameContext & ctx,const float view[16],const float projection[16])` | Inicia o frame do `TerrenoRenderer` e desenha cada componente `Terreno` ativo com dados usando a matriz de mundo de seu objeto e o ambiente de luzes do `MeshRenderer`. |
| `bool recogerResaltado(const FrameContext & ctx)` | Junta as malhas (com seus ossos se houver pose), sprites e tilemaps do objeto selecionado e de seus descendentes ativos. Retorna `true` se houver algo a destacar; `false` se não houver seleção, se os visuais de depuração não forem mostrados ou se os shaders falharam. |
| `std::vector<Rendering::EfectoResuelto> resolverEfectosComponentes(const FrameContext & ctx,GameObject * camaraObjeto,CameraComponent * camara)` | Coleta os componentes `EfectoPantalla` dos objetos ativos com sua matriz de mundo e os resolve para a câmera que desenha, atualizando seus pesos e fades. Retorna a lista de efeitos resolvidos, vazia se não houver câmera ou efeitos. |
| `void dibujarResaltado(const FrameContext & ctx,const float view[16],const float projection[16],RenderTarget & destino,int ancho,int alto)` | Desenha a borda de seleção sobre `destino` em três etapas: silhueta em uma máscara comparada com a profundidade da cena (visível e oculta), distância à máscara em uma passada separada e composição da borda com alfa. Marca o realce como com falha se seus shaders não puderem ser obtidos. |
| `bool dibujarVentanaConResaltado(const FrameContext & ctx,GameObject * activeCameraObject,CameraComponent * camara)` | Desenha a passada principal em um destino próprio do tamanho da janela, aplica o realce e copia o resultado para a janela com o shader `copia_pantalla`. Retorna `false` se não houver gerenciador de shaders, tamanho válido, shader de cópia ou destino. |
| `void dibujarMarcadorLuz(GameObject * object,const Apariencia * apariencia)` | Desenha um octaedro em wireframe de raio 0.5 na posição do objeto, com a cor de marcador de luz do perfil ou o amarelo padrão. |
| `void dibujarMarcadorCamara(const FrameContext & ctx,GameObject * object)` | Desenha em wireframe o frustum da câmera do objeto (pirâmide truncada em perspectiva ou caixa em ortográfica) com a proporção do destino ou do ImGui e a cor de marcador de câmera do perfil ou o ciano padrão. |
| `void dibujarCielo(const FrameContext & ctx,const float view[16],const float projection[16],const float camaraMundo[3])` | Desenha o fundo da cena sem escrever profundidade: o cubemap do primeiro `Skybox` visível, se tiver as seis faces e puder ser desenhado, ou, na falta dele, o céu degradê procedural com um triângulo de tela cheia e os parâmetros efetivos do perfil. Não faz nada sem perfil de aparência. |
| `bool dibujarSkyboxCubemap(const Skybox * skybox,const float view[16],const float projection[16])` | Desenha o cubemap do `Skybox` em um cubo centrado na câmera (vista sem translação, comparação de profundidade menor ou igual e sem escrever profundidade), recarregando-o quando a chave de caminhos e datas muda, verificada no máximo uma vez por segundo. Retorna `false` se faltar alguma face, o cubemap não puder ser carregado ou faltar o shader ou a malha. |
| `bool cargarCubemap(const std::string rutas[6])` | Decodifica as seis faces como RGBA com stb_image e cria a textura cubemap com mipmaps. Retorna `false` e informa por `stderr` se alguma face não puder ser lida, se não forem quadradas ou não tiverem o mesmo tamanho, ou se o backend não criar a textura. |
| `void dibujarGuiaEje(const FrameContext & ctx,const float camaraMundo[3])` | Desenha a reta guia do eixo ativo sobre o objeto selecionado, em coordenadas globais ou locais, até o horizonte com o esmaecimento da grade e a cor do eixo ajustada ao contraste com a grade ou o fundo. |
| `void dibujarGrillaEditor(const FrameContext & ctx,const float camaraMundo[3],const float projection[16])` | Se a grade estiver ativada, desenha a grade 2D no modo 2D ou a do primeiro objeto com componente `Grid`. |
| `void dibujarGrilla2D(const FrameContext & ctx,const float camaraMundo[3],const float projection[16])` | Desenha uma grade no plano XY que cobre a vista ortográfica, com um passo que cresce em fatores de 5 para limitar a densidade, linhas maiores a cada 5 e os eixos X e Y coloridos, com cores cinza de acordo com a luminosidade do fundo. |
| `void dibujarGrilla(const FrameContext & ctx,GameObject * object,const float camaraMundo[3])` | Desenha a grade infinita do componente `Grid` do objeto com sua matriz de mundo, a cor efetiva do perfil e o esmaecimento do raio atual. Não faz nada se a grade não for visível ou faltar o perfil. |
| `static float radioDifuminado(const FrameContext & ctx)` | Retorna o raio do desfoque do piso do perfil de aparência (ou o valor padrão sem perfil), limitado por `Difuminado::desdeRadio`. |
| `bool colorReferenciaGuia(const FrameContext & ctx,float out[3]) const` | Escreve em `out` a cor contra a qual se mede o contraste da guia de eixo: a cor efetiva da primeira grade, se for visível, ou a cor de fundo. Retorna `false` se não houver perfil de aparência ou `out` for nulo. |
| `bool oclusionPedida() const` | Indica se a oclusão fica ativada na configuração de desempenho e se o backend admite leitura assíncrona. |

#### `struct SceneRenderer::FrameContext`

Dados da cena para um frame de renderização, válidos apenas durante `render`: lista de objetos, perfil de aparência, `AssetManager`, delta de tempo, seleção, luzes e seus donos, tamanho do framebuffer e destino opcional do painel, guia de eixo, modo 2D, sistema de partículas, propriedades da cena, cor de fundo, câmera do jogo, flags de vista do editor, grade e modo malha, escala da interface e se há interface do editor que mostre as pré-visualizações de câmera. Opcionalmente traz o registro dono da lista: com ele, as passadas de terrenos, tilemaps, sprites e canvas 3D percorrem suas vistas por tipo em vez da lista inteira.

#### `struct SceneRenderer::MallaPendiente`

Malha visível acumulada para ser desenhada depois: objeto, malha, matriz de modelo, distância máxima e até o centro, centro no mundo e nível de detalhe.

#### `struct SceneRenderer::CajaCacheMalla`

Caixa local em cache de uma malha junto com a quantidade de vértices e a revisão de geometria com que foi calculada.

#### `struct SceneRenderer::MallaResaltada`

Malha a destacar: malha, matriz de modelo e matrizes de ossos opcionais com sua quantidade.

#### `struct SceneRenderer::SpriteResaltado`

Sprite a destacar com sua matriz de modelo.

#### `struct SceneRenderer::TilemapResaltado`

Tilemap a destacar com sua matriz de modelo e o caminho de seu tileset.

### [`Rendering/Escena/SceneRenderer.cpp`](../../FunshiEngineGL/src/Rendering/Escena/SceneRenderer.cpp)

#### `struct SceneRenderer::render::PasadaEscena`

Guarda local de `render` que abre uma passada de cena nas estatísticas globais e mede o tempo de desenho enquanto dura, fechando a passada ao sair por qualquer caminho.

| Função | Descrição |
|---|---|
| `PasadaEscena()` | Abre uma passada de cena em `Estadisticas::global()` e inicia o cronômetro de desenho. |
| `~PasadaEscena()` | Fecha a passada de cena nas estatísticas globais; o cronômetro soma o tempo de desenho decorrido. |

#### `struct SceneRenderer::render::FinFrameCanvas`

Guarda local de `render` que, ao sair, chama `finFrame()` do renderer de canvas 3D para liberar os lotes dos canvas não desenhados no frame.

| Função | Descrição |
|---|---|
| `~FinFrameCanvas()` | Chama `finFrame()` do `CanvasRenderer3D` referenciado. |

### [`Rendering/Escena/SceneRendererCanvas.cpp`](../../FunshiEngineGL/src/Rendering/Escena/SceneRendererCanvas.cpp)

#### `struct SceneRenderer::dibujarCanvas3D::Visible`

Canvas visível na passada: objeto, plano onde é desenhado e distância de seu centro ao olho.

#### Funções livres e internas

| Função | Descrição |
|---|---|
| `void agregarRect(LineBuilder & builder,const PlanoCanvas & plano,float x,float y,float w,float h,const glm::vec3 & ojo,const float color[4])` | Adiciona ao construtor de linhas o contorno fechado do retângulo dado no plano do canvas, com os cantos ligeiramente deslocados em direção ao olho. |

### [`Rendering/Escena/SceneRendererDetalle.h`](../../FunshiEngineGL/src/Rendering/Escena/SceneRendererDetalle.h)

#### Funções livres e internas

| Função | Descrição |
|---|---|
| `static std::int64_t mtimeSegundos(const std::string & ruta)` | Retorna a data da última modificação do arquivo como contagem do relógio do sistema de arquivos desde sua época, ou 0 se não existir ou não puder ser consultada. |

### [`Rendering/Escena/SceneRendererObjetos.cpp`](../../FunshiEngineGL/src/Rendering/Escena/SceneRendererObjetos.cpp)

#### `struct SceneRenderer::dibujarSprites::Entrada`

Sprite a desenhar com seu Z de ordenação e sua matriz de mundo.

#### `struct SceneRenderer::dibujarTilemaps::Entrada`

Tilemap a desenhar com sua matriz de mundo, seu Z de ordenação e o caminho de seu tileset.

#### Funções livres e internas

| Função | Descrição |
|---|---|
| `bool objetoEstaticoElegibleParaLote(GameObject * obj,const Mesh * malla)` | Indica se o objeto pode ser combinado em um lote estático: malha não vazia com normais, sem ossos nem geometria modificada e com até `kMaxTriangulosPieza` triângulos, sem animadores, sem corpo rígido com massa e sem scripts nele nem em seus ancestrais. |

### [`Rendering/Escena/SceneRendererResaltado.cpp`](../../FunshiEngineGL/src/Rendering/Escena/SceneRendererResaltado.cpp)

#### Funções livres e internas

| Função | Descrição |
|---|---|
| `bool esParteDeLaSeleccion(GameObject * objeto,GameObject * seleccionado)` | Indica se o objeto é o selecionado ou descende dele, percorrendo até 1024 níveis de pais. |

## Rendering/Estadisticas

Contadores de desempenho por quadro do motor. `Estadisticas` acumula chamadas de desenho, triângulos, objetos descartados por motivo, lotes, impostores, clusters, mapas de sombra e tempos de desenho e física, fecha cada quadro e mantém uma média móvel lida pelo overlay do viewport e pelo comando `stats` do canal de controle.

### [`Rendering/Estadisticas/EstadisticasCuadro.h`](../../FunshiEngineGL/src/Rendering/Estadisticas/EstadisticasCuadro.h)

#### `enum Rendering::MotivoDescarte`

Motivo pelo qual um objeto não foi desenhado: `Frustum`, `Distancia`, `Tamano` ou `Oclusion`; `Cantidad` é o número de motivos.

#### `struct Rendering::EstadisticasFisica`

Estado da simulação física em um quadro: corpos ativos e adormecidos, pares da broadphase e se o limite de subpassos foi atingido.

#### `struct Rendering::EstadisticasCuadro`

Contadores de um quadro: draw calls e triângulos da cena e de outras vistas, objetos desenhados e descartados por motivo, instâncias, lotes estáticos, impostores, clusters, passadas de sombra (desenhadas e reutilizadas), tempos de CPU de desenho, física e quadro em milissegundos e o estado da física.

| Função | Descrição |
|---|---|
| `std::uint32_t totalDescartados() const` | Retorna a soma dos objetos descartados por todos os motivos. |

#### `class Rendering::Estadisticas`

Acumulador global de estatísticas de renderização. Soma os contadores do quadro em andamento a partir da thread principal, ao fechá-lo o guarda como último quadro e em um histórico circular de `kVentana` (60) quadros para calcular médias, e conserva as capacidades do contexto gráfico.

| Função | Descrição |
|---|---|
| `static Estadisticas & global()` | Retorna a instância única de `Estadisticas`, criada no primeiro uso. |
| `void cerrarCuadro(float msCuadro)` | Fecha o quadro em curso com sua duração `msCuadro`: salva-o como último quadro e no histórico, incrementa o total e inicia um quadro vazio que conserva o estado da física; também fecha qualquer passada de cena aberta. |
| `void registrarDibujo(std::uint64_t triangulos)` | Contabiliza uma chamada de desenho com seus triângulos: dentro de uma passada de cena soma aos contadores da cena e fora dela aos de outras vistas. |
| `void abrirPasadaEscena()` | Abre uma passada de cena (aninhável): os desenhos registrados contam para a cena. |
| `void cerrarPasadaEscena()` | Fecha uma passada de cena aberta; não desce abaixo de zero. |
| `bool enPasadaEscena() const` | Indica se há pelo menos uma passada de cena aberta. |
| `void registrarObjetoDibujado(std::uint32_t n=1)` | Soma `n` objetos desenhados ao quadro em andamento. |
| `void registrarDescarte(MotivoDescarte motivo)` | Soma um objeto descartado pelo motivo indicado; ignora valores fora do intervalo. |
| `void registrarInstancias(std::uint32_t n)` | Soma `n` instâncias desenhadas ao quadro em andamento. |
| `void registrarLoteEstatico(std::uint32_t objetosAgrupados)` | Contabiliza um lote estático desenhado e soma os objetos agrupados nele. |
| `void registrarImpostores(std::uint32_t dibujados,std::uint32_t horneados=0)` | Soma os impostores desenhados e pré-calculados no quadro em andamento. |
| `void registrarClusteres(std::uint32_t dibujados,std::uint32_t descartados)` | Soma os clusters de malhas grandes desenhados e descartados no quadro em andamento. |
| `void registrarMapaSombra()` | Contabiliza uma passada de profundidade desenhada (um mapa de sombra ou uma face de um cubemap). |
| `void registrarMapaSombraReutilizado(std::uint32_t pasadas=1)` | Soma passadas de sombra que não foram desenhadas porque o mapa do quadro anterior foi reutilizado. |
| `void registrarMapaSombraEstaticoReutilizado(std::uint32_t pasadas=1)` | Soma passadas de sombra nas quais o mapa estático foi copiado e apenas os objetos dinâmicos foram redesenhados. |
| `void sumarMallasEnSombra(std::uint32_t n)` | Soma `n` malhas desenhadas em passadas de sombra. |
| `void sumarMsDibujo(float ms)` | Soma milissegundos de CPU ao tempo de desenho do quadro em andamento. |
| `void sumarMsFisica(float ms)` | Soma milissegundos de CPU ao tempo de física do quadro em andamento. |
| `void fijarFisica(const EstadisticasFisica & f)` | Substitui o estado da física do quadro em curso. |
| `void fijarCapacidades(const CapacidadesGrafico & c)` | Salva as capacidades do contexto gráfico; `reiniciar` não as apaga. |
| `const CapacidadesGrafico & capacidades() const` | Retorna as capacidades do contexto gráfico guardadas. |
| `const EstadisticasCuadro & ultimo() const` | Retorna os contadores do último quadro fechado. |
| `EstadisticasCuadro promedio() const` | Retorna a média dos quadros do histórico (até 60), com os contadores arredondados para o inteiro mais próximo e o estado da física do último quadro; se não houver quadros, retorna contadores zerados. |
| `int cuadrosEnPromedio() const` | Retorna quantos quadros entram na média atual. |
| `std::uint64_t cuadrosTotales() const` | Retorna a quantidade total de quadros fechados desde o último reinício. |
| `void reiniciar()` | Zera todos os contadores, o histórico e os totais, preservando as capacidades do contexto gráfico. |

#### `class Rendering::CronometroEstadisticas`

Cronômetro de escopo: mede o tempo entre sua construção e sua destruição e o soma ao tempo de desenho ou de física de `Estadisticas::global()`.

| Função | Descrição |
|---|---|
| `explicit CronometroEstadisticas(Destino destino)` | Guarda o destino e o instante de início da medição. |
| `~CronometroEstadisticas()` | Calcula os milissegundos decorridos desde a construção e os soma ao tempo de desenho ou de física das estatísticas globais. |
| `CronometroEstadisticas(const CronometroEstadisticas &) = delete` | Construtor de cópia excluído: `CronometroEstadisticas` não pode ser copiado. |
| `CronometroEstadisticas & operator =(const CronometroEstadisticas &) = delete` | Operador de atribuição por cópia excluído: `CronometroEstadisticas` não pode ser copiado. |

#### `enum Rendering::CronometroEstadisticas::Destino`

Contador ao qual o tempo medido é somado: `Dibujo` ou `Fisica`.

### [`Rendering/Estadisticas/EstadisticasCuadro.cpp`](../../FunshiEngineGL/src/Rendering/Estadisticas/EstadisticasCuadro.cpp)

#### Funções livres e internas

| Função | Descrição |
|---|---|
| `std::int64_t ahoraNs()` | Retorna o instante atual do relógio monotônico (`steady_clock`) em nanossegundos. |

## Rendering/Lineas

Desenho de linhas grossas do editor com o pipeline moderno do OpenGL: cada segmento é expandido em um quad de dois triângulos cuja largura em pixels é resolvida pelo shader. Inclui o construtor de geometria em CPU, o batch na GPU, o renderer de linhas com seu shader, a grade infinita com esmaecimento radial e as guias de eixo dos objetos.

### [`Rendering/Lineas/GrillaRenderer.h`](../../FunshiEngineGL/src/Rendering/Lineas/GrillaRenderer.h)

#### `class GrillaRenderer`

Renderer da grade do editor: um plano infinito com espaçamento fixo (linhas secundárias a cada unidade e principais a cada 5) recortado a um círculo de horizonte centrado na câmera, com esmaecimento radial por vértice e eixos X, Y e Z coloridos. Mantém um `LineBuilder` e um `LineBatch` por largura de linha (1, 2 e 3 px) e só reconstrói a geometria quando a câmera local, o raio ou a cor mudam.

| Função | Descrição |
|---|---|
| `explicit GrillaRenderer(Rendering::Backend::IRenderBackend & backend)` | Construtor: guarda o backend de renderização injetado e cria com ele os três lotes de linhas (secundárias, principais e eixos). |
| `~GrillaRenderer()` | Destrutor: descarta a geometria em CPU chamando `destruir`; os batches liberam seus recursos de GPU em seus próprios destrutores. |
| `void dibujar(const float model[16],const float colorGrilla[3],const float camaraMundo[3],const Difuminado & dif)` | Desenha a grade com a matriz `model` do objeto "Grilla": transforma a câmera para o espaço local, limita o esmaecimento, reconstrói e reenvia a geometria apenas se a chave mudou (câmera, raio, subdivisões ou cor) e desenha os três batches com larguras de 1, 2 e 3 px habilitando o blending. Não faz nada se faltar algum ponteiro ou o backend não estiver disponível. |
| `void destruir()` | Esvazia a geometria em CPU das três larguras e invalida a chave de cache, de modo que a próxima chamada a `dibujar` reconstrói a grade. |
| `void reconstruir(const float color[3],float camX,float camZ,const Difuminado & dif)` | Reconstrói a geometria completa para a cor, a câmera local e o desfoque fornecidos: linhas secundárias e principais dentro do raio em X e em Z, eixos X e Z sobre o plano e um segmento vertical do eixo Y com o alfa correspondente à distância da câmera até a origem. |

### [`Rendering/Lineas/GrillaRenderer.cpp`](../../FunshiEngineGL/src/Rendering/Lineas/GrillaRenderer.cpp)

#### Funções livres e internas

| Função | Descrição |
|---|---|
| `void agregarSegmentoRGBA(LineBuilder & out,const float color[3],float ax,float az,float alphaA,float bx,float bz,float alphaB)` | Adiciona ao `LineBuilder` um segmento da grade sobre o plano Y = 0 entre (`ax`, `az`) e (`bx`, `bz`) com a cor dada e um alfa diferente em cada extremidade, que o lote interpola ao longo do segmento. |
| `void emitirLineaPlano(LineBuilder & out,const float color[3],float fija,float camX,float camZ,bool variaZ,const Difuminado & dif)` | Emite uma linha da grade paralela a Z (se `variaZ`) ou a X, situada na coordenada `fija`, recortada ao círculo de raio `dif.fin` centrado na câmera e subdividida em `kSubdivisiones` trechos com o alfa de cada vértice de acordo com sua distância radial. Não emite nada se a linha ficar fora do círculo. |
| `void colorEjeConContraste(int eje,const float colorGrilla[3],float out[3])` | Escreve em `out` a cor RGB do eixo indicado (X vermelho, Y verde, Z azul) ajustada por contraste contra a cor efetiva da grade, usando `GuiaEje::colorEfectivo`. |

### [`Rendering/Lineas/GuiaEje.h`](../../FunshiEngineGL/src/Rendering/Lineas/GuiaEje.h)

#### `struct GuiaEje::Eje`

Reta de uma guia de eixo: origem (posição do objeto no mundo) e direção unitária.

#### Funções livres e internas

| Função | Descrição |
|---|---|
| `bool calcularEje(const float matrizGlobal[16],int eje,bool coordenadasGlobales,Eje * out)` | Calcula em `out` a reta da guia do eixo `eje` a partir da matriz global em column-major: a origem é a translação e a direção é o eixo do mundo no modo global ou a coluna do eixo normalizada no modo local. Retorna `false` sem modificar `out` se o eixo não for válido, se a matriz tiver valores não finitos ou se a coluna for degenerada. |
| `void emitir(LineBuilder & out,const Eje & eje,const float camaraMundo[3],const float color[3],const Difuminado & dif)` | Adiciona a `out` a guia de eixo recortada analiticamente à esfera do horizonte centrada na câmera e ao plano do chão (Y = −0.5), subdividida em `dif.subdivisiones` trechos com o alfa de cada vértice de acordo com sua distância 3D até a câmera. Não emite nada se os dados não forem válidos ou se a reta ficar fora do horizonte ou abaixo do chão. |
| `void colorEje(int eje,float rgba[4])` | Escreve em `rgba` a cor base opaca do eixo: X vermelho, Y verde, Z azul, e branco para um eixo inválido; não faz nada se `rgba` for `nullptr`. |
| `void colorEfectivo(int eje,const float referencia[3],float rgba[4])` | Escreve em `rgba` a cor base do eixo ajustada por contraste contra a cor `referencia` com `AparienciaUtil::ejeContraste`; com `referencia` nula mantém a cor base e com `rgba` nulo não faz nada. |

### [`Rendering/Lineas/LineBatch.h`](../../FunshiEngineGL/src/Rendering/Lineas/LineBatch.h)

#### `class LineBatch`

Lado GPU de um `LineBuilder`: possui com RAII um handle opaco para o lote de linhas do backend (VAO e VBO no OpenGL 3) e sua quantidade de vértices. É reutilizado pela grade, pelos marcadores e pelos colliders frame a frame, enviando a geometria na primeira vez e atualizando-a depois, com um único draw call por passada.

| Função | Descrição |
|---|---|
| `void destroy()` | Destrói o batch no backend, se existir, invalida o handle e zera a quantidade de vértices. |
| `explicit LineBatch(Rendering::Backend::IRenderBackend & backend)` | Construtor: guarda o backend com o qual os recursos são criados e destruídos, sem criar nenhum ainda. |
| `~LineBatch()` | Destrutor: libera o recurso de GPU do batch se existir. |
| `LineBatch(const LineBatch &) = delete` | Construtor de cópia excluído: `LineBatch` não pode ser copiado. |
| `LineBatch & operator =(const LineBatch &) = delete` | Operador de atribuição por cópia excluído: `LineBatch` não pode ser copiado. |
| `LineBatch(LineBatch && other)` | Construtor de movimento: assume o backend, o handle e a quantidade de vértices de `other` e deixa `other` sem recurso. |
| `LineBatch & operator =(LineBatch && other)` | Atribuição por movimento: libera o recurso próprio e assume o backend, o handle e a quantidade de vértices de `other`, que fica sem recurso. Retorna `*this`. |
| `void upload(const LineBuilder & builder)` | Cria um recurso novo no backend com os vértices do builder, liberando antes o anterior; se o builder estiver vazio, não faz nada. |
| `void update(const LineBuilder & builder)` | Volta a enviar a geometria do builder sobre o recurso existente, ou o cria com `upload` se ainda não existir. Com um builder vazio, deixa a quantidade de vértices em 0 e preserva o recurso. |
| `bool isUploaded() const` | Indica se o batch tem um recurso criado no backend. |
| `std::size_t getVertexCount() const` | Retorna a quantidade de vértices enviados. |
| `void draw() const` | Desenha o batch como triângulos por meio do backend; não faz nada se não houver recurso ou vértices. |

### [`Rendering/Lineas/LineBuilder.h`](../../FunshiEngineGL/src/Rendering/Lineas/LineBuilder.h)

#### `class LineBuilder`

Construtor na CPU da geometria de linhas grossas (grade, marcadores de luz e câmera, wireframes de colliders): cada segmento é convertido em seis vértices de 12 floats com as extremidades inicial e final, o lado, o avanço e a cor RGBA, que o shader expande em um quad. Não depende de OpenGL nem de glm, de modo que pode ser testado sem janela.

| Função | Descrição |
|---|---|
| `static std::size_t stride()` | Retorna o tamanho em bytes de um vértice (12 floats), usado como stride do VAO. |
| `static std::size_t offsetInicio()` | Retorna o deslocamento em bytes da extremidade inicial dentro do vértice (0). |
| `static std::size_t offsetFin()` | Retorna o deslocamento em bytes da extremidade final dentro do vértice (3 floats). |
| `static std::size_t offsetLado()` | Retorna o deslocamento em bytes do atributo de lado dentro do vértice (6 floats). |
| `static std::size_t offsetAvance()` | Retorna o deslocamento em bytes do atributo de avanço dentro do vértice (7 floats). |
| `static std::size_t offsetColor()` | Retorna o deslocamento em bytes da cor RGBA dentro do vértice (8 floats). |
| `void limpiar()` | Descarta a geometria acumulada preservando a capacidade reservada. |
| `void agregarSegmento(const float inicio[3],const float fin[3],const float rgba[4])` | Adiciona um segmento com a mesma cor RGBA em ambas as extremidades. |
| `void agregarSegmento(const float inicio[3],const float fin[3],const float rgbaInicio[4],const float rgbaFin[4])` | Adiciona um segmento com uma cor RGBA em cada extremidade, que o quad interpola ao longo do segmento; ignora a chamada se algum ponteiro for nulo. |
| `void agregarPolilinea(const float * puntos,std::size_t cantidad,bool cerrada,const float rgba[4])` | Adiciona uma polilinha de `cantidad` pontos XYZ contíguos com uma cor única, unindo o último ao primeiro se `cerrada`; não adiciona nada se houver menos de dois pontos ou se algum ponteiro for nulo. |
| `void agregarPolilineaVertices(const float * puntosRGBA,std::size_t cantidad,bool cerrada)` | Adiciona uma polilinha com cor por vértice a partir de pontos de 7 floats (XYZ e RGBA), fechando-a se `cerrada`; não adiciona nada se houver menos de dois pontos ou se o ponteiro for nulo. |
| `void agregarAristas(const float * vertices,std::size_t cantidad,const int * aristas,std::size_t pares,const float rgba[4])` | Adiciona um segmento para cada par de índices de `aristas` sobre a lista de vértices XYZ, com uma cor única; ignora os índices negativos ou fora do intervalo. |
| `void agregarAristasColoreadas(const float * verticesRGBA,std::size_t cantidad,const int * aristas,std::size_t pares)` | Adiciona um segmento para cada par de índices de `aristas` sobre vértices de 7 floats (XYZ e RGBA), com a cor de cada vértice em sua extremidade; ignora os índices negativos ou fora do intervalo. |
| `void agregarCaja(const float centro[3],const float semilado[3],const float rgba[4])` | Adiciona as 12 arestas do wireframe de uma caixa alinhada aos eixos definida por `centro` e `semilado`, com uma cor única; ignora a chamada se algum ponteiro for nulo. |
| `bool vacio() const` | Indica se não há geometria acumulada. |
| `std::size_t cantidadVertices() const` | Retorna a quantidade de vértices acumulados (floats divididos por 12). |
| `std::size_t cantidadSegmentos() const` | Retorna a quantidade de segmentos acumulados (vértices divididos por 6). |
| `const float * vertices() const` | Retorna um ponteiro para os floats dos vértices, ou `nullptr` se não houver geometria. |
| `std::size_t bytes() const` | Retorna o tamanho em bytes dos vértices acumulados. |
| `void agregarQuad(const float a[3],const float b[3],const float rgbaA[4],const float rgbaB[4])` | Adiciona os seis vértices dos dois triângulos que cobrem o segmento `a`–`b`, com o lado e o avanço de cada vértice e a cor da extremidade correspondente (`rgbaA` no avanço 0 e `rgbaB` no avanço 1). |
| `void copiarEndpoint(std::size_t base,const float punto[3])` | Copia os três componentes de um ponto XYZ para os floats dos vértices a partir de `base`. |

### [`Rendering/Lineas/LineRenderer.h`](../../FunshiEngineGL/src/Rendering/Lineas/LineRenderer.h)

#### `class LineRenderer`

Renderer de linhas do motor com o pipeline moderno (VBO/VAO e o shader `linea`): envia as matrizes da passada, o viewport, a largura em pixels e o horizonte de esmaecimento, e desenha lotes com blending. Os consumidores possuem seu próprio `LineBuilder` e `LineBatch`; a instância ativa é acessada com `lineRenderer()`.

| Função | Descrição |
|---|---|
| `LineRenderer()` | Construtor padrão. |
| `~LineRenderer()` | Destrutor padrão. |
| `bool available() const` | Indica se o shader de linhas foi carregado e se o renderer pode desenhar. |
| `void setGestorShaders(Rendering::GestorShaders * gestorShaders)` | Atribui o gerenciador de shaders do motor do qual se obtém o programa de linhas; sem gerenciador, o renderer não desenha. |
| `void setVista(const float view[16],const float projection[16])` | Armazena as matrizes de vista e projeção da passada e calcula a posição da câmera a partir da inversa da vista; se alguma for nula, marca a vista como não válida e nada é desenhado. |
| `void setViewport(int width,int height)` | Armazena o tamanho em pixels do framebuffer de destino, usado para converter a largura de linha em NDC; os valores não positivos são armazenados como 0. |
| `void setHorizonteVisual(float inicio,float fin)` | Define as distâncias de início e fim do esmaecimento por distância; se os valores não forem finitos ou `fin` não for positivo, usa 0 e 150, e caso contrário limita `inicio` a [0, `fin`]. |
| `void dibujar(const LineBatch & batch,const float model[16],float anchoPx)` | Desenha um batch já enviado com a largura `anchoPx`, usando `model` como matriz do objeto ou a identidade se for nula, com blending ativado durante o desenho. Não faz nada se o batch estiver vazio ou `preparar` falhar. |
| `void dibujar(LineBuilder & builder,LineBatch & batch,const float model[16],float anchoPx)` | Inicializa o renderer, envia o builder para o batch reutilizando seu recurso e o desenha com `model` e `anchoPx`; não faz nada se o builder estiver vazio ou a inicialização falhar. |
| `void reset()` | Libera o shader de linhas, por exemplo ao reiniciar o contexto gráfico. |
| `bool inicializar()` | Obtém o shader `linea` do gerenciador de shaders na primeira vez, após inicializar o backend. Não lança exceções: se falhar, registra o erro nos diagnósticos e retorna `false`; retorna `true` se o shader estiver disponível. |
| `bool preparar(const float model[16],float anchoPx)` | Ativa o shader e envia os uniforms comuns (matrizes, viewport, largura, plano próximo, posição da câmera e horizonte). Retorna `false` se não houver shader, se a visão não for válida ou se o viewport não tiver tamanho. |

#### Funções livres e internas

| Função | Descrição |
|---|---|
| `LineRenderer & lineRenderer()` | Retorna o `LineRenderer` ativo do motor, uma instância estática única usada, por exemplo, pelos componentes de colisão para desenhar seus gizmos a partir da GUI. |

## Rendering/LuzHorneada

Preparação de malhas para iluminação pré-calculada. Gera com xatlas um segundo conjunto de coordenadas UV sem sobreposições para lightmaps, calcula uma assinatura da malha de origem e salva ou carrega o resultado em um arquivo binário de cache validado por essa assinatura.

### [`Rendering/LuzHorneada/UvLightmap.h`](../../FunshiEngineGL/src/Rendering/LuzHorneada/UvLightmap.h)

#### `struct Rendering::OpcionesUv2`

Opções de geração do segundo conjunto de coordenadas UV para lightmaps: densidade de texels por unidade de mundo (`texelesPorUnidad`, 16 por padrão) e texels de separação entre ilhas (`relleno`, 2 por padrão).

#### `struct Rendering::ResultadoUv2`

Resultado da geração ou do carregamento das UV2 de uma malha: indicador `ok`, a malha reconstruída com `uvs2` normalizadas em [0, 1], o tamanho sugerido do lightmap (`ancho`, `alto`) e a `firma` da malha de origem.

#### Funções livres e internas

| Função | Descrição |
|---|---|
| `std::uint64_t firmaMalla(const Mesh & malla)` | Calcula uma assinatura FNV-1a de 64 bits da malha a partir de vértices, normais, UV, índices e intervalos de cada submalha. É usada para validar se um arquivo de UV2 em cache corresponde à malha atual. |
| `ResultadoUv2 generarUv2(const Mesh & malla,const OpcionesUv2 & opciones={})` | Desdobra a malha com xatlas e retorna uma cópia reindexada com `uvs2` normalizadas, o tamanho do atlas e a assinatura de origem. Retorna um resultado com `ok = false` se a malha estiver vazia, não for triangular, tiver índices fora do intervalo, tiver skinning ou o xatlas falhar. |
| `bool guardarUv2(const std::string & ruta,const ResultadoUv2 & r)` | Escreve em `ruta` um arquivo binário com cabeçalho "FUV2", versão, assinatura, tamanho do atlas, os vetores da malha e suas submalhas. Retorna `false` se `r.ok` for falso ou a escrita falhar. |
| `bool cargarUv2(const std::string & ruta,std::uint64_t firmaEsperada,ResultadoUv2 & r)` | Lê um arquivo de UV2 salvo com `guardarUv2` e o coloca em `r` somente se o cabeçalho, a versão e a assinatura coincidirem com `firmaEsperada` e os dados forem consistentes; em qualquer outro caso retorna `false` sem modificar `r`. |

### [`Rendering/LuzHorneada/UvLightmap.cpp`](../../FunshiEngineGL/src/Rendering/LuzHorneada/UvLightmap.cpp)

#### Funções livres e internas

| Função | Descrição |
|---|---|
| `void mezclar(std::uint64_t & h,const void * datos,std::size_t bytes)` | Aplica o hash FNV-1a de 64 bits sobre `bytes` bytes de `datos`, atualizando o acumulador `h`. |
| `template<class T> void mezclarVector(std::uint64_t & h,const std::vector<T> & v)` | Mistura no hash `h` o tamanho do vetor e, se não for vazio, o conteúdo binário de seus elementos. |
| `template<class T> void escribirVector(std::ofstream & out,const std::vector<T> & v)` | Escreve no fluxo binário o tamanho do vetor como inteiro de 64 bits seguido do conteúdo bruto de seus elementos. |
| `template<class T> bool leerVector(std::ifstream & in,std::vector<T> & v)` | Lê do fluxo binário um tamanho de 64 bits e essa quantidade de elementos em `v`. Retorna `false` se a leitura falhar ou se o tamanho ultrapassar 2^28 elementos. |

## Rendering/Mallas

Desenho de malhas 3D sobre o backend de renderização. `MeshRenderer` envia as malhas à GPU (`MeshGPU`), aplica materiais, texturas, luzes, névoa e sombras, e desenha com instanciamento, níveis de detalhe e recorte por clusters; além disso, inclui o cache de shaders personalizados por material, a geração de níveis de detalhe e clusters com meshoptimizer, e os impostores pré-calculados em atlas que substituem malhas distantes.

### [`Rendering/Mallas/CacheShadersMaterial.h`](../../FunshiEngineGL/src/Rendering/Mallas/CacheShadersMaterial.h)

#### `class Rendering::CacheShadersMaterial`

Cache de programas GLSL personalizados por material, indexado pelo par de caminhos de vértices e fragmentos. Lê os fontes do projeto, registra-os e compila-os em `GestorShaders`, verifica alterações em disco no máximo a cada 500 ms para recompilar a quente e lembra os erros para não tentar novamente a cada frame; diante de qualquer falha, retorna `nullptr` para que o shader padrão seja usado.

| Função | Descrição |
|---|---|
| `void setGestorShaders(GestorShaders * gestor)` | Atribui o gerenciador de shaders; se mudar, esvazia as entradas do cache. |
| `std::shared_ptr<ShaderProgram> obtener(const std::string & rutaVertex,const std::string & rutaFragment)` | Retorna o programa para o par de caminhos, compilando-o na primeira vez (o caminho vazio usa o shader padrão correspondente) e recompilando-o se os arquivos mudaram em disco. Retorna `nullptr` se não houver gerenciador, se ambos os caminhos forem vazios ou se a compilação falhou. |
| `std::string ultimoError(const std::string & rutaVertex,const std::string & rutaFragment) const` | Retorna a última mensagem de erro do par de caminhos, ou uma string vazia se compilou ou nunca foi tentado. |
| `void limpiar()` | Remove do gerenciador de shaders os programas registrados pelo cache e esvazia as entradas. |
| `static std::string claveDe(const std::string & rutaVertex,const std::string & rutaFragment)` | Retorna a chave de cache formada pelos dois caminhos separados por uma quebra de linha. |
| `bool archivoCambio(const std::string & ruta,bool & existia,std::filesystem::file_time_type & mtime) const` | Verifica se o arquivo de `ruta` apareceu, desapareceu ou mudou de data de modificação em relação a `existia` e `mtime`, atualizando-os. Retorna `true` se houve alteração; `false` com caminho vazio. |
| `void compilar(const std::string & rutaVertex,const std::string & rutaFragment,Entrada & entrada)` | Lê os códigos-fonte indicados (ou os padrão, se o caminho estiver vazio), substitui o programa no gerenciador e o obtém compilado. Se não houver gerenciador, se a leitura falhar ou se a compilação lançar uma exceção, marca a entrada como com falha com a mensagem e a informa nos diagnósticos e em `std::cerr`. |

#### `struct Rendering::CacheShadersMaterial::Entrada`

Entrada do cache: nome do programa registrado, data de modificação e existência de cada arquivo, se falhou, a mensagem de erro e o programa compilado.

### [`Rendering/Mallas/CacheShadersMaterial.cpp`](../../FunshiEngineGL/src/Rendering/Mallas/CacheShadersMaterial.cpp)

#### Funções livres e internas

| Função | Descrição |
|---|---|
| `std::uint64_t hashFnv1a(const std::string & texto)` | Retorna o hash FNV-1a de 64 bits do texto. |
| `bool leerArchivoTexto(const std::string & ruta,std::string & salida)` | Lê em binário o arquivo de `ruta` em `salida`. Retorna `false` se não for possível abri-lo ou se ele for vazio. |

### [`Rendering/Mallas/Clusteres.h`](../../FunshiEngineGL/src/Rendering/Mallas/Clusteres.h)

#### `struct Rendering::Cluster`

Fragmento de uma malha grande, de até 124 triângulos com índices contíguos no EBO, com sua esfera delimitadora e um cone de normais (eixo e corte) no espaço do modelo para descartá-lo por frustum ou por estar de costas; um corte de 1 indica que o cone não permite descarte.

#### `struct Rendering::ClusteresMalla`

Clusters de uma malha agrupados por região, na ordem de `Mesh::subMallas`, junto com os índices reordenados conforme os clusters que substituem os da malha no EBO.

| Função | Descrição |
|---|---|
| `bool vacio() const` | Retorna `true` se nenhuma região tiver clusters. |

#### Funções livres e internas

| Função | Descrição |
|---|---|
| `ClusteresMalla armarClusteres(const Mesh & malla,std::size_t minimoTriangulos=kTriangulosMinimosClusteres)` | Divide cada região da malha em clusters com meshoptimizer (64 vértices e 124 triângulos, ou 32 e 32 em regiões médias quando `minimoTriangulos` é reduzido) e calcula seus limites. Retorna um resultado vazio se a malha tiver ossos, menos triângulos que o mínimo ou índices fora do intervalo; uma região pequena demais ou incompleta fica sem clusters. |
| `std::vector<RangoIndices> juntarRangos(const std::vector<Cluster> & clusteres,const std::vector<bool> & visibles)` | Agrupa em intervalos de índices os clusters marcados como visíveis, mesclando os que ficam contíguos no EBO. |
| `std::vector<RangoIndices> juntarRangosAcotados(const std::vector<Cluster> & clusteres,const std::vector<bool> & visibles,std::size_t maxRangos=kMaxRangosClusteres)` | Igual a `juntarRangos`, mas enquanto houver mais de `maxRangos` intervalos, mescla os dois vizinhos com a menor separação, incluindo os índices intermediários. |
| `bool clusterVisibleEnFrustumConMargen(const float planos[6][4],const float centro[3],float radio,const float camara[3],float margenFrustum,float radioCercano,bool * enZonaCercanaOut=nullptr)` | Retorna `true` se a esfera do cluster estiver a menos de `radioCercano` da câmera ou não ficar fora de nenhum plano do frustum, ampliando o raio com uma margem proporcional ao tamanho e à distância. Indica em `enZonaCercanaOut` se caiu na zona próxima. |
| `bool clusterDeEspaldas(const float centro[3],float radio,const float eje[3],float corte,const float camara[3])` | Retorna `true` se, com projeção em perspectiva, o cluster estiver voltado para a direção oposta à câmera segundo seu cone de normais; nunca descarta se o corte for maior ou igual a 1. |
| `bool clusterDeEspaldasOrto(const float eje[3],float corte,const float direccionVista[3])` | Retorna `true` se, com projeção ortográfica, o cone de normais do cluster apontar no sentido da vista; nunca descarta se o corte for maior ou igual a 1. |

### [`Rendering/Mallas/DibujoModelo.h`](../../FunshiEngineGL/src/Rendering/Mallas/DibujoModelo.h)

#### `struct DibujoModelo`

Resultado da resolução do desenho de um objeto com `Model`: a malha a desenhar (emprestada, retida pelo `AssetManager` ou pelo componente), a matriz de mundo derivada do `Transform` global e se o resultado é válido.

#### Funções livres e internas

| Função | Descrição |
|---|---|
| `DibujoModelo resolverDibujoModelo(GameObject * objeto,AssetManager & assets)` | Obtém a malha do componente `Model` do objeto ou, se não estiver carregada, solicita-a ao `AssetManager` pelo seu caminho, e calcula a matriz de mundo com o `Transform` global. Retorna `valido = false` se faltar o modelo, o transform ou a malha; os erros de carga são registrados em diagnósticos e em `std::cerr`. |

### [`Rendering/Mallas/Impostor.h`](../../FunshiEngineGL/src/Rendering/Mallas/Impostor.h)

#### `struct Rendering::AtlasImpostor`

Distribuição das vistas ortográficas de um impostor em uma textura atlas: quantidade de vistas, colunas, linhas, tamanho da célula, dimensões totais e meio texel de margem UV para evitar sangramento entre células.

#### `struct Rendering::EncuadreImpostor`

Enquadramento ortográfico de uma malha em seu espaço local: se é válido, o centro, a meia-largura horizontal (raio em XZ), a meia-altura e a profundidade da câmera de bake.

#### `struct Rendering::CamaraHorneadoImpostor`

Câmera ortográfica de bake de uma vista azimutal em torno do eixo Y: matrizes de vista e projeção, direção para a câmera e ângulo em radianos.

#### `struct Rendering::ClaveImpostor`

Chave de cache de um impostor gerado: identificador da malha, quantidades de vértices e índices, assinatura de materiais, resolução e quantidade de vistas.

| Função | Descrição |
|---|---|
| `bool operator ==(const ClaveImpostor & o) const` | Retorna `true` se todos os campos de ambas as chaves coincidem. |

#### `struct Rendering::HashClaveImpostor`

Functor de hash de `ClaveImpostor` para contêineres não ordenados.

| Função | Descrição |
|---|---|
| `std::size_t operator ()(const ClaveImpostor & k) const` | Combina todos os campos da chave com FNV-1a e retorna o hash. |

#### `struct Rendering::MatrizBillboardImpostor`

Matriz empacotada de uma instância de billboard impostor, compatível com os atributos de instância 7 a 10: colunas direita e cima escaladas para o tamanho no mundo (com o índice de vista na primeira), frente unitária e centro no mundo. Inclui também o índice de vista, o centro e o raio no mundo.

#### `enum Rendering::ModoImpostorRegla`

Modo de impostor avaliado por `debeUsarImpostor`: `Automatico`, `Siempre` ou `Nunca`.

#### `struct Rendering::ContextoDecisionImpostor`

Dados com os quais se decide se um objeto é desenhado como impostor: chave global, limiar de fração da tela, modo do objeto, se tem ossos, se é transparente, se fica fora da camada de mundo, se se encontra selecionado, quantidade de triângulos e fração da tela que ocupa.

#### Funções livres e internas

| Função | Descrição |
|---|---|
| `AtlasImpostor calcularAtlasImpostor(int resolucionCelda,int vistas)` | Normaliza a resolução da célula (potência de dois entre 64 e 512) e a quantidade de vistas (1, 4, 8 ou 16) e retorna o atlas com sua grade (1x1, 2x2, 4x2 ou 4x4), dimensões e margem UV. |
| `void rectanguloCeldaImpostor(const AtlasImpostor & atlas,int indiceVista,int & x,int & y,int & ancho,int & alto)` | Escreve em `x`, `y`, `ancho` e `alto` o retângulo em pixels da célula da visão `indiceVista`, tomada módulo a quantidade de visões. |
| `EncuadreImpostor calcularEncuadreImpostor(const glm::vec3 & minLocal,const glm::vec3 & maxLocal)` | Calcula o enquadramento a partir da caixa local com uma margem de 4 %. Retorna um enquadramento inválido se os limites não forem finitos, se forem invertidos ou se a caixa for degenerada. |
| `EncuadreImpostor calcularEncuadreImpostor(const Mesh & malla)` | Calcula o enquadramento a partir da caixa delimitadora local da malha; retorna um inválido se a malha for vazia ou não tiver limites. |
| `CamaraHorneadoImpostor calcularCamaraHorneado(const EncuadreImpostor & encuadre,int indiceVista,int totalVistas)` | Constrói a câmera ortográfica da vista `indiceVista` de `totalVistas`, posicionada em torno do centro no ângulo azimutal correspondente e olhando para ele, com uma projeção que cobre o enquadramento. |
| `int elegirVistaImpostor(const glm::vec3 & direccionHaciaCamaraMundo,const glm::vec3 & ejeXMundo,const glm::vec3 & ejeZMundo,int totalVistas)` | Projeta a direção para a câmera sobre os eixos X e Z do objeto e retorna o índice da vista azimutal mais próxima; retorna 0 com uma única vista ou se a direção for degenerada. |
| `MatrizBillboardImpostor calcularBillboardImpostor(const EncuadreImpostor & encuadre,const float modeloMundo[16],const glm::vec3 & camaraMundo,int totalVistas)` | Constrói a matriz de um billboard cilíndrico em torno do eixo Y do objeto orientado para a câmera, escalado conforme a matriz de mundo, e seleciona a vista do atlas correspondente. Usa eixos de reserva se a câmera olhar exatamente de cima ou de baixo. |
| `bool debeUsarImpostor(const ContextoDecisionImpostor & ctx)` | Retorna `false` se o objeto estiver fora do mundo, tiver ossos, for transparente, não tiver triângulos ou seu modo for `Nunca`, e `true` se for `Siempre`. No modo automático exige a chave global, que não esteja selecionado, pelo menos 64 triângulos e uma fração de tela finita menor ou igual ao limiar. |
| `Mesh construirQuadImpostor()` | Retorna uma malha de quad unitário em [-1, 1] x [-1, 1] sobre Z = 0, com UV de 0 a 1 e normal +Z. |

### [`Rendering/Mallas/Impostor.cpp`](../../FunshiEngineGL/src/Rendering/Mallas/Impostor.cpp)

#### Funções livres e internas

| Função | Descrição |
|---|---|
| `int normalizarResolucion(int r)` | Limita a resolução a [64, 512] e a arredonda para baixo para a potência de dois mais próxima. |
| `int normalizarVistas(int v)` | Arredonda a quantidade de visões para baixo para 16, 8, 4 ou 1. |
| `void mezclarHash(std::size_t & h,std::uint64_t v)` | Mistura `v` no hash `h` com um passo FNV-1a (XOR e multiplicação pelo primo FNV). |
| `glm::vec3 normalizarSeguroVec(const glm::vec3 & v,const glm::vec3 & respaldo)` | Retorna `v` normalizado, ou `respaldo` se seu comprimento não for finito ou for quase nulo. |

### [`Rendering/Mallas/ImpostorRenderer.h`](../../FunshiEngineGL/src/Rendering/Mallas/ImpostorRenderer.h)

#### `class Rendering::ImpostorRenderer`

Serviço GPU de impostores 3D: gera (bake) cada malha com seu material em dois `RenderTarget` atlas (albedo com fundo transparente e normal map) usando o próprio backend, guarda até 64 atlas em cache por `ClaveImpostor`, desalojando o menos usado, e desenha as instâncias como billboards de dois triângulos, instanciados quando há duas ou mais cópias, com a iluminação, sombras, neblina e esmaecimento de horizonte do `MeshRenderer`.

| Função | Descrição |
|---|---|
| `explicit ImpostorRenderer(Backend::IRenderBackend & backend)` | Cria o serviço sobre o backend indicado, sem shaders, quad nem cache. |
| `~ImpostorRenderer()` | Destrutor padrão: libera o cache de atlas, o quad na GPU e os shaders. |
| `void setGestorShaders(GestorShaders * gestorShaders)` | Atribui o gerenciador de shaders; se mudar, descarta os shaders obtidos e o indicador de falha para obtê-los novamente. |
| `bool disponible() const` | Retorna `true` se o backend estiver disponível, houver gerenciador de shaders e os shaders de impostor não tiverem falhado. |
| `ResultadoDibujo dibujarLote(const std::vector<InstanciaPendiente> & instancias,const ContextoPasada & ctx,MeshRenderer & meshRenderer,std::vector<std::size_t> * fallidos=nullptr)` | Agrupa as instâncias por chave, faz o bake dos atlas que faltam restaurando depois o destino e o viewport, e desenha cada grupo com seu atlas, luzes e fade, de forma instanciada ou um por um. Modifica o estado de profundidade, mistura, faces e texturas do GL. Adiciona a `fallidos` os índices que não puderam ser desenhados. |
| `void limpiarEscena()` | Esvazia o cache de atlas pré-calculados (baked). |
| `void destruir()` | Libera o cache, o quad na GPU e os shaders e reinicia o indicador de falha. |
| `std::size_t cantidadEnCache() const` | Retorna a quantidade de atlas gerados em cache. |
| `bool asegurarRecursos()` | Obtém os shaders de bake de albedo, de normais e de desenho, e envia à GPU o quad do impostor se eles faltarem. Se a obtenção dos shaders lançar uma exceção, registra-a e marca os shaders como falhos. Retorna `true` se os shaders e o quad estiverem prontos. |
| `EntradaCache * hornear(const ClaveImpostor & clave,const InstanciaPendiente & representante,MeshRenderer & meshRenderer,bool wireframeActivo)` | Cria os dois render targets do atlas e desenha a malha do representante em cada célula com sua câmera ortográfica, primeiro o albedo e depois as normais, desativando temporariamente o modo wireframe; remove a entrada mais antiga se o cache estiver cheio e guarda a nova. Retorna `nullptr` se a malha não tiver normais, se o enquadramento ou os targets forem inválidos ou se um desenho falhar. |
| `void desalojarMasAntiguo()` | Remove do cache a entrada com o último uso mais antigo. |

#### `struct Rendering::ImpostorRenderer::InstanciaPendiente`

Objeto a desenhar como impostor no lote: o `GameObject`, sua malha, a assinatura de materiais, a matriz de modelo e a distância máxima de sua caixa (-1 se desconhecida).

#### `struct Rendering::ImpostorRenderer::ContextoPasada`

Dados da passada para desenhar impostores: matrizes de vista e projeção, posição da câmera, render target e viewport a restaurar após o bake, se o instanciamento é permitido, se o modo wireframe se encontra ativo, e a resolução e quantidade de vistas do atlas.

#### `struct Rendering::ImpostorRenderer::ResultadoDibujo`

Contadores de um lote de impostores: quantas instâncias foram desenhadas e quantos atlas foram gerados.

#### `struct Rendering::ImpostorRenderer::EntradaCache`

Atlas gerado em cache: enquadramento, distribuição do atlas, render targets de albedo e normais, propriedades de iluminação do material (ambiente, especular e brilho) e o número do frame de último uso.

### [`Rendering/Mallas/ImpostorRenderer.cpp`](../../FunshiEngineGL/src/Rendering/Mallas/ImpostorRenderer.cpp)

#### `struct Rendering::(anônimo)::PausaPasadaEscena`

Guarda RAII que, se as estatísticas do frame estiverem contando a passada de cena, a fecha ao ser construída e a reabre ao ser destruída, para que o bake fora da tela de impostores não seja contado como desenho da cena.

| Função | Descrição |
|---|---|
| `PausaPasadaEscena()` | Fecha a passada de cena das estatísticas globais se estiver aberta e lembra que deve reabri-la. |
| `~PausaPasadaEscena()` | Reabre a passada de cena das estatísticas globais se ela foi fechada ao construir o objeto. |

#### `struct Rendering::ImpostorRenderer::dibujarLote::Grupo`

Grupo local de `dibujarLote`: uma `ClaveImpostor` e os índices das instâncias que a compartilham, em ordem estável.

### [`Rendering/Mallas/MeshGPU.h`](../../FunshiEngineGL/src/Rendering/Mallas/MeshGPU.h)

#### `class MeshGPU`

Representação na GPU de uma malha, independente da API gráfica: possui com RAII um handle opaco do `IRenderBackend` com os buffers de posição, normal, UV, tangente, bitangente e ossos, a quantidade de índices enviados e quantos pertencem à malha original (os demais são de níveis de detalhe). `MeshRenderer` a guarda em cache por malha.

| Função | Descrição |
|---|---|
| `void destroy()` | Destrói no backend o recurso de malha, se existir, e zera os contadores de índices. |
| `explicit MeshGPU(Rendering::Backend::IRenderBackend & backend)` | Cria o objeto associado ao backend indicado, sem recursos na GPU. |
| `~MeshGPU()` | Destrói o recurso de malha no backend. |
| `MeshGPU(const MeshGPU &) = delete` | Construtor de cópia excluído: `MeshGPU` não pode ser copiado. |
| `MeshGPU & operator =(const MeshGPU &) = delete` | Operador de atribuição por cópia excluído: `MeshGPU` não pode ser copiado. |
| `MeshGPU(MeshGPU && other)` | Construtor de movimento: assume o backend, o handle e os contadores de `other` e o deixa sem recurso. |
| `MeshGPU & operator =(MeshGPU && other)` | Atribuição por movimento: destrói o recurso próprio, assume o de `other` e o deixa sem recurso. |
| `void upload(const float * vertices,std::size_t vertexCount,const float * normals,std::size_t normalCount,const float * uvs,std::size_t uvCount,const float * tangents,std::size_t tangentCount,const float * bitangents,std::size_t bitangentCount,const unsigned int * indices,std::size_t indexCount,const float * boneIds=nullptr,std::size_t boneIdCount=0,const float * boneWeights=nullptr,std::size_t boneWeightCount=0)` | Destrói o recurso anterior e cria no backend os buffers com os dados de vértices, normais, UV, tangentes, bitangentes, índices e identificadores e pesos de ossos. Não faz nada se não houver índices ou vértices. Todos os índices ficam como base até chamar `fijarIndicesBase`. |
| `bool isUploaded() const` | Retorna `true` se há um recurso de malha criado no backend. |
| `void fijarIndicesBase(std::size_t cantidad)` | Indica quantos dos índices enviados pertencem à malha original, limitado ao total; o restante corresponde a níveis de detalhe. |
| `unsigned int getIndexCount() const` | Retorna a quantidade total de índices enviados. |
| `void draw() const` | Desenha os índices da malha original; não faz nada se não houver recurso ou índices. |
| `void draw(unsigned int firstIndex,unsigned int indexCount) const` | Desenha o intervalo de índices indicado; ignora-o se estiver vazio ou exceder os índices enviados. |
| `void drawRangos(const unsigned int * inicios,const unsigned int * cantidades,unsigned int rangos) const` | Desenha vários intervalos de índices em uma chamada do backend; se algum exceder os índices enviados, não desenha nada. |
| `void drawInstanciado(const float * modelos,unsigned int cantidad) const` | Desenha a malha original uma vez para cada matriz de mundo de `modelos` (16 `float` cada uma) em uma única chamada instanciada. |
| `void drawInstanciado(const float * modelos,unsigned int cantidad,unsigned int firstIndex,unsigned int indexCount) const` | Desenha de forma instanciada o intervalo de índices indicado para cada matriz de `modelos`; ignora-o se o intervalo estiver vazio ou exceder os índices enviados. |

### [`Rendering/Mallas/MeshRenderer.h`](../../FunshiEngineGL/src/Rendering/Mallas/MeshRenderer.h)

#### `class MeshRenderer`

Renderer de malhas sobre o backend gráfico com shaders: guarda em cache, por identidade de malha, a `MeshGPU` (com níveis de detalhe e clusters conforme a configuração de desempenho) e, por imagem, as texturas na GPU, resolve o material de cada região, envia luzes, neblina, horizonte e shadow maps, e desenha malhas normais, instanciadas, de pré-visualização de material, de profundidade para sombras, silhuetas e bake de impostores. Usa o cache de shaders personalizados por material.

| Função | Descrição |
|---|---|
| `MeshRenderer()` | Construtor padrão: sem backend, gerenciador de shaders, texturas nem resolvedor, com ambiente 0.15, horizonte de 40 a 150 e neblina desativada. |
| `~MeshRenderer()` | Destrutor padrão: libera as malhas e texturas na GPU, os programas e os caches. |
| `bool available() const` | Retorna `true` se o programa padrão de malhas estiver disponível. |
| `void setBackend(Rendering::Backend::IRenderBackend & backend)` | Atribui o backend com o qual os recursos na GPU são criados e destruídos; sem backend nada é desenhado. |
| `void setGestorShaders(Rendering::GestorShaders * gestorShaders)` | Atribui o gerenciador de shaders do motor e o propaga ao cache de shaders de material. |
| `void avanzarTiempo(float deltaTime)` | Soma `deltaTime` ao relógio acumulado enviado como `uTime`, se for positivo e finito. |
| `float tiempoAcumulado() const` | Retorna o tempo acumulado do renderer em segundos. |
| `void setTextureManager(TextureManager * textureManager)` | Atribui o gerenciador de imagens compartilhadas; sem ele, os materiais são desenhados sem texturas. Renova a geração de texturas do cache por material. |
| `void setResolvedorMateriales(IResolutorMateriales * resolvedor)` | Atribui o resolvedor que decide o material de cada região; sem ele, as regiões são desenhadas sem material. |
| `void setLuces(const LightData * luces,int lucesCount,const float * globalAmbient)` | Armazena as luzes da passada e o ambiente global (0.15 se for `nullptr`), soma ao ambiente total o ambiente de cada luz e, se o programa existir, envia as luzes. |
| `void setHorizonteVisual(float inicio,float fin)` | Atribui as distâncias de início e fim do fade de horizonte, além do qual os pixels são descartados. |
| `float horizonteInicio() const` | Retorna a distância de início do fade de horizonte. |
| `float horizonteFin() const` | Retorna a distância de fim do fade de horizonte. |
| `void setNiebla(bool activa,const float color[3],float inicio,float fin)` | Configura a névoa: ativação, cor (se não for `nullptr`) e distâncias de início e fim. |
| `void fijarVistaClusteres(const Rendering::VistaClusteres * vista)` | Atribui a vista de câmera da passada principal para recortar malhas grandes por clusters, ou `nullptr` fora dela; a vista deve continuar viva enquanto estiver atribuída. |
| `bool intentarRenderMesh(GameObject * contexto,const Mesh * mesh,const float modelo[16],const float view[16],const float projection[16],float deltaTime,float distanciaLejana=-1.0f,int nivelDetalle=0,const IMaterial * const * materiales=nullptr)` | Desenha a malha do objeto com a matriz de mundo fornecida e o material de cada região resolvido com o objeto como contexto, usando o nível de detalhe indicado. `deltaTime` não é usado. Retorna `false` se `contexto` for nulo ou se a malha não puder ser desenhada. Com `materiales` usa o material de cada região já resolvido com `resolverMateriales`. |
| `void resolverMateriales(GameObject * contexto,const Mesh * mesh,std::vector<const IMaterial * > & salida) const` | Acrescenta a `salida` o material de cada região resolvido com o objeto como contexto: um por submalha, ou um só se a malha não tiver regiões. A passada de objetos o chama uma vez por objeto e passa a lista a `materialPrincipal`, `esTransparente`, `firmaMateriales` e ao desenho; os ponteiros valem dentro da passada. |
| `const IMaterial * materialPrincipal(GameObject * contexto,const Mesh * mesh,const IMaterial * const * materiales=nullptr) const` | Retorna o material da primeira região da malha, ou o da malha inteira se ela não tiver regiões. Com `materiales` usa o material de cada região já resolvido com `resolverMateriales`. |
| `bool esTransparente(GameObject * contexto,const Mesh * mesh,const IMaterial * const * materiales=nullptr) const` | Retorna `true` se alguma região não vazia da malha for desenhada com transparência, pelo modo `Transparente` ou por alfa difuso menor que 1 sem modo de recorte. Com `materiales` usa o material de cada região já resolvido com `resolverMateriales`. |
| `bool puedeInstanciar(const Mesh * mesh) const` | Retorna `true` se o backend suporta instanciação e a malha existe, não tem ossos e não é dinâmica. |
| `bool renderMeshInstanciada(GameObject * contexto,const Mesh * mesh,const float * modelos,unsigned int cantidad,const float view[16],const float projection[16],float distanciaLejana,int nivelDetalle=0,const IMaterial * const * materiales=nullptr)` | Desenha a malha uma vez para cada uma das `cantidad` matrizes de `modelos` com uma chamada por região, usando os materiais do objeto `contexto`. Retorna `false` se não for possível instanciar ou se não houver matrizes. Com `materiales` usa o material de cada região já resolvido com `resolverMateriales`. |
| `std::size_t firmaMateriales(GameObject * contexto,const Mesh * mesh,const IMaterial * const * materiales=nullptr) const` | Retorna um hash dos valores com que cada região não vazia é desenhada (material, cor do objeto ou valores padrão) e da prioridade de renderização do modelo; objetos com a mesma assinatura podem ser desenhados juntos. Com `materiales` usa o material de cada região já resolvido com `resolverMateriales`. |
| `std::size_t firmaMaterialRegion(GameObject * contexto,const std::string & nombreRegion) const` | Retorna o hash dos valores de desenho de uma única região e da prioridade de renderização do modelo. |
| `std::size_t firmaMaterialResuelto(GameObject * contexto,const IMaterial * material) const` | Retorna a mesma assinatura que `firmaMaterialRegion` para uma região cujo material já está resolvido. |
| `bool renderMeshConMaterial(const Mesh * mesh,const IMaterial * material,const float modelo[16],const float view[16],const float projection[16])` | Desenha toda a malha com um único material dado, sem objeto de contexto nem regiões; é usado na pré-visualização de materiais. |
| `bool intentarRenderSombra(const Mesh * mesh,const float modelo[16],const ParametrosProfundidad & pase,int nivelDetalle=0)` | Desenha a malha no passe de profundidade com o programa de sombras direcional ou de cubemap, com ossos se houver e com o nível de detalhe indicado quando não tiver ossos, unindo intervalos contíguos. Desativa o blending. Retorna `false` se não houver programa, se a matriz não for finita ou se a malha não for desenhável. |
| `bool intentarRenderSombraInstanciada(const Mesh * mesh,const float * modelos,unsigned int cantidad,const ParametrosProfundidad & pase,int nivelDetalle=0)` | Desenha de forma instanciada várias cópias sem ossos da malha no passe de profundidade, passando a matriz da luz e usando o nível de detalhe indicado. Retorna `false` se não for possível instanciar, se não houver programa ou se a malha não for desenhável. |
| `bool intentarRenderSilueta(const Mesh * mesh,const float modelo[16],const glm::mat4 & vistaProyeccion,ShaderProgram & programa,const glm::mat4 * huesos,int cantidadHuesos)` | Desenha a malha completa com o programa de silhueta fornecido, enviando a matriz visão-projeção por modelo e os ossos, se for o caso. Retorna `false` se a malha não for desenhável ou se a matriz não for finita. |
| `bool intentarRenderHornearImpostor(GameObject * contexto,const Mesh * mesh,const float view[16],const float projection[16],ShaderProgram & programa,bool incluirEmision,bool incluirNormalMap)` | Desenha a malha com um programa de bake de impostor e as matrizes fornecidas, configurando por região a transformação UV, a textura difusa e, conforme os indicadores, cor, emissão e mapa de normais, além do descarte de faces. Retorna `false` se a malha não tiver normais ou não for desenhável. |
| `void propiedadesIluminacionImpostor(GameObject * contexto,const Mesh * mesh,float ambientOut[3],float specularOut[3],float & shininessOut) const` | Escreve o ambiente (duplicado e limitado a [0, 1]), o especular e o brilho (limitado a [0, 128]) do material principal para iluminar o impostor; com apenas `Color`, usa ambiente 0.4 sem especular e, sem nada, os valores padrão de `Material`. |
| `bool lucesPorDibujo() const` | Retorna `true` se a cena tem mais luzes que `LightSystem::kMaxLights`, de modo que cada desenho envia sua própria seleção. |
| `void aplicarLucesPara(ShaderProgram & programa,const float centro[3],float radio,LucesSubidas & subidas) const` | Com seleção por desenho, escolhe as luzes que mais alcançam a esfera dada e as envia ao programa apenas se diferirem das registradas em `subidas`. Sem seleção por desenho, não faz nada. |
| `void setSombras(const Rendering::ProyectorSombra * proyectores,int cantidad)` | Armazena os projetores de sombra da passada, omitindo os que não têm textura válida, e os envia ao programa se existir. |
| `void aplicarEntorno(ShaderProgram & programa)` | Ativa o programa e envia a ele as luzes, os samplers e uniforms de sombras e a neblina, e vincula as texturas dos shadow maps; deixa-o em uso. |
| `void clearCache()` | Libera todas as malhas e texturas na GPU, os níveis de detalhe, clusters, caixas locais e registros de falhas, e limpa o cache de shaders de material. Também esquece as texturas por material e renova a geração de texturas. |
| `void limpiarMallas()` | Libera as malhas na GPU com seus níveis de detalhe, clusters e caixas locais, preservando as texturas na GPU. Também esquece as texturas por material. |
| `void descartarMallaGpu(std::uint64_t idInstancia)` | Libera a malha na GPU e os dados associados da malha com identificador `idInstancia`. |
| `void purgarTexturasExpiradas()` | Remove as texturas na GPU cuja imagem foi liberada, esquece os caminhos que falharam e sincroniza a versão do gerenciador de texturas. Renova a geração de texturas, de modo que as texturas por material voltam a ser resolvidas. |
| `bool inicializar()` | Obtém do gerenciador o programa `malla` e, opcionalmente, os de profundidade, e configura samplers, luzes e sombras. Se o programa principal falhar, registra o erro e não tenta novamente. Retorna `true` se o programa estiver disponível. |
| `bool renderMesh(GameObject * contexto,const Mesh * mesh,const float modelo[16],const float view[16],const float projection[16],const ProveedorMaterial & proveedor,float distanciaLejana=-1.0f,const float * modelosInstancias=nullptr,unsigned int cantidadInstancias=0,int nivelDetalle=0,const IMaterial * const * materialesRegion=nullptr)` | Desenha a malha região por região com o material do provedor: escolhe o programa padrão ou o personalizado, envia matrizes, câmera, tempo, ossos e luzes, e configura mesclagem, profundidade, faces e deslocamento de polígonos; usa nível de detalhe, instanciamento ou recorte por clusters conforme o caso. Restaura o estado do GL ao terminar. Retorna `false` se a malha não tiver normais ou não puder ser enviada. Com `materialesRegion` toma o material de cada região dessa lista em vez do provedor. |
| `const IMaterial * materialDeRegion(GameObject * contexto,const std::string & nombreRegion) const` | Retorna o material da região resolvido pelo resolvedor com o objeto como contexto, ou `nullptr` se não houver resolvedor. |
| `void configurarSamplers(ShaderProgram * programa=nullptr)` | Ativa o programa indicado (ou o padrão) e atribui as unidades de textura dos samplers difuso, especular, de emissão, de normais e dos mapas de sombra. |
| `void aplicarLuces()` | Ativa o programa padrão, envia a ele as luzes e marca que a seleção por desenho deve ser enviada novamente. |
| `void subirLuces(ShaderProgram & programa) const` | Envia o ambiente total e, se todas as luzes couberem, envia-as às suas posições; com seleção por desenho, define a quantidade de luzes como 0. |
| `void subirSlotsLuces(ShaderProgram & programa,const int * indices,int cantidad) const` | Envia ao programa as luzes dos índices dados (tipo, posição, direção, difusa, especular, atenuação e cosseno do cone, sem ambiente) nas primeiras posições, e atribui a cada mapa de sombra a posição de sua luz ou -1. Usa as tabelas de locations por slot do programa, sem montar os nomes a cada envio. |
| `bool esferaDibujo(const Mesh * mesh,const float * modelos,unsigned int cantidad,float centro[3],float & radio)` | Calcula a esfera no mundo que envolve todas as cópias da malha segundo suas matrizes, usando a caixa local em cache ampliada em 25 % se a malha tiver ossos. Retorna `false` se faltarem dados ou a malha não tiver limites. |
| `void aplicarMaterial(GameObject * objeto,const IMaterial * material,ShaderProgram * programa=nullptr)` | Envia os uniforms do material: cores, brilho, transformação UV, uso do alfa da textura e limiar de recorte. Sem material, usa o `Color` do objeto com ambiente tênue e sem especular, ou os valores padrão de `Material`. |
| `void aplicarSombras()` | Envia ao programa padrão os uniforms dos shadow maps e marca que a seleção de luzes deve ser enviada novamente. |
| `void enlazarTexturasSombra()` | Vincula as texturas dos mapas de sombra em suas unidades reservadas, se houver programa e backend. |
| `const MeshGPU * obtenerGpu(const Mesh * mesh)` | Retorna a `MeshGPU` em cache da malha ou a cria: monta clusters e níveis de detalhe de acordo com a configuração (exceto em malhas dinâmicas), converte os identificadores de ossos e envia todos os buffers. Envia-a novamente se a revisão mudou, se os níveis foram ativados ou se o limiar de clusters mudou. Retorna `nullptr` sem malha ou sem backend. |
| `const std::vector<Rendering::Cluster> * clusteresDeRegion(const Mesh * mesh,std::size_t region) const` | Retorna os clusters da região se houver uma vista de clusters atribuída, o recorte estiver ativo na configuração e a malha os tiver; caso contrário, `nullptr`. |
| `void dibujarRecortado(const MeshGPU & gpu,const std::vector<Rendering::Cluster> & clusteres,const GameObject * contexto,const float modelo[16],const IMaterial * material,unsigned int inicio,unsigned int cantidad)` | Determina quais clusters da região são visíveis por frustum com margem, cone de normais (com escala uniforme e faces traseiras descartadas) e oclusão Hi-Z fora da zona próxima, registra as estatísticas e desenha apenas seus intervalos. Desenha a região inteira se todos forem visíveis ou se os intervalos cobrirem 95 %. |
| `void aplicarTexturas(const IMaterial * material,const Mesh * mesh,ShaderProgram * programa=nullptr)` | Envia uma única vez por desenho o uso de cada um dos quatro slots de textura, com seu valor final: se houver gerenciador e material e a malha tiver UV, vincula as texturas difusa, especular e de emissão, e o normal map se a malha tiver tangentes, ativando cada uso conforme o resultado; caso contrário, os deixa desativados. Se o material tem revisão, guarda por material a textura na GPU de cada slot resolvida na primeira vez e a reutiliza enquanto não mudarem a revisão nem a geração de texturas; antes purga se a versão do gerenciador mudou. |
| `bool enlazarSlotTextura(const std::string & path,int unit,const char * samplerUniform,ShaderProgram * programa=nullptr)` | Obtém a imagem de `path` do gerenciador, envia-a à GPU se não estiver em cache, vincula-a em `unit` e atribui o sampler. Se o carregamento lançar uma exceção, registra o caminho como com falha para não tentá-lo novamente. Retorna `true` se ficou vinculada. A textura vem de `texturaGpu`. |
| `TextureGL * texturaGpu(const std::string & path)` | Retorna a textura na GPU da imagem de `path`, enviando-a na primeira vez e purgando antes se a versão do gerenciador mudou; se o carregamento lançar uma exceção registra o caminho como falho para não tentar de novo. Retorna `nullptr` se o caminho estiver vazio, não houver gerenciador ou backend, ou o carregamento falhar. |

#### `struct MeshRenderer::TexturasMaterial`

Texturas na GPU dos quatro slots de um material (difusa, especular, emissão e normal), resolvidas na primeira vez que são desenhadas, com a revisão do material e a geração de texturas com que valem. A chave do mapa é o endereço do material e só é comparada: um material novo no mesmo endereço tem outra revisão.

#### `struct MeshRenderer::ParametrosProfundidad`

Parâmetros da passada de profundidade de um shadow map: matriz da luz ou da face do cubemap, se é cubemap, posição e alcance da luz, e matrizes de ossos opcionais.

#### `struct MeshRenderer::LucesSubidas`

Registro de quais luzes foram enviadas a um programa quando a cena tem mais luzes que o máximo por desenho: índices e quantidade, com -1 para indicar que nenhuma foi enviada.

#### `struct MeshRenderer::TexturaCache`

Textura na GPU em cache junto com uma referência fraca à imagem de origem, que permite detectar quando ela expirou.

#### `struct MeshRenderer::CajaLocal`

Caixa delimitadora local de uma malha em cache, com a quantidade de vértices e a revisão de geometria com que foi calculada; é usada para selecionar luzes por desenho.

### [`Rendering/Mallas/MeshRendererDibujo.cpp`](../../FunshiEngineGL/src/Rendering/Mallas/MeshRendererDibujo.cpp)

#### Funções livres e internas

| Função | Descrição |
|---|---|
| `float alfaDifuso(GameObject * objeto,const IMaterial * material)` | Retorna o alfa difuso com que uma região é desenhada: o do material ou, sem material, o do `Color` do objeto ou o do `Material` padrão. |
| `bool regionEsTransparente(GameObject * objeto,const IMaterial * material)` | Retorna `true` se a região é desenhada com mesclagem: modo `Transparente`, ou alfa difuso menor que 0.999 quando o material não se encontra em modo de recorte. |
| `bool matrizFinita(const glm::mat3 & m)` | Retorna `true` se os nove elementos da matriz são finitos. |

### [`Rendering/Mallas/NivelesDetalle.h`](../../FunshiEngineGL/src/Rendering/Mallas/NivelesDetalle.h)

#### `struct Rendering::RangoIndices`

Intervalo de índices do EBO de uma malha: início e quantidade.

#### `struct Rendering::NivelDetalle`

Nível de detalhe de uma malha: um intervalo de índices por região e a quantidade total de triângulos.

#### `struct Rendering::NivelesDetalle`

Níveis de detalhe de uma malha: o nível 0 é o original e os seguintes são cada vez mais simples, todos sobre os mesmos vértices. Inclui os índices adicionais dos níveis simplificados, que ficam no EBO depois dos da malha.

#### Funções livres e internas

| Função | Descrição |
|---|---|
| `NivelesDetalle generarNivelesDetalle(const Mesh & malla)` | Gera até três níveis simplificados (50 %, 25 % e 12,5 % dos triângulos) por região com `meshopt_simplify` e bordas bloqueadas, e para quando um nível reduz menos de 10 %. Uma malha com ossos, com menos de 512 triângulos ou com regiões fora do intervalo retorna apenas o nível 0. |
| `int elegirNivelDetalle(float fraccionPantalla,float sesgo,int cantidadNiveles)` | Escolhe o nível de detalhe de acordo com a fração da altura da tela que o objeto ocupa dividida por `sesgo` (limiares 0.25, 0.12 e 0.06) e o limita à quantidade de níveis disponíveis. |

### [`Rendering/Mallas/NivelesDetalle.cpp`](../../FunshiEngineGL/src/Rendering/Mallas/NivelesDetalle.cpp)

#### `struct Rendering::(anônimo)::ObjetivoNivel`

Meta de um nível de detalhe simplificado: proporção de triângulos a conservar e erro relativo permitido.

### [`Rendering/Mallas/VistaClusteres.h`](../../FunshiEngineGL/src/Rendering/Mallas/VistaClusteres.h)

#### `struct Rendering::VistaClusteres`

Dados da câmera da passada principal para recortar malhas grandes por clusters: frustum, posição, tipo de projeção, direção da vista, se as faces traseiras são descartadas, margem de pré-carregamento do frustum, raio próximo, oclusão Hi-Z ativa e objeto selecionado (que não é recortado por oclusão).

## Rendering/Preview

Pré-visualizações de materiais para o editor. Desenha uma esfera de amostra com o material editado em um render target próprio, com câmera e luzes fixas independentes da cena, e expõe a textura resultante como descritor opaco para mostrá-la com `ImGui::Image`.

### [`Rendering/Preview/IPreviewMaterial.h`](../../FunshiEngineGL/src/Rendering/Preview/IPreviewMaterial.h)

#### `class IPreviewMaterial`

Interface do serviço de pré-visualização de materiais usado pela GUI sem depender de OpenGL. Gerencia vistas identificadas por uma chave: permite consultar disponibilidade e tamanho, obter o descritor de textura de uma vista, desenhá-la com um `IMaterial` e marcá-la como suja. `PreviewMaterial` é a implementação sobre o backend de renderização.

| Função | Descrição |
|---|---|
| `virtual ~IPreviewMaterial() = default` | Destrutor virtual padrão. |
| `virtual bool disponible() const = 0` | Retorna `true` se o serviço puder desenhar pré-visualizações. |
| `virtual int lado() const = 0` | Retorna o lado em pixels da textura quadrada de cada visão, para que a GUI a desenhe sem deformá-la. |
| `virtual const void * descriptorTextura(const std::string & clave) const = 0` | Retorna o descritor opaco da textura da vista `clave` para passá-lo a `ImGui::Image`, ou `nullptr` se essa vista ainda não existir. |
| `virtual bool renderizar(const std::string & clave,const IMaterial & material) = 0` | Desenha a esfera de amostra com `material` na vista `clave`. Retorna `false` se não foi possível desenhar. |
| `virtual bool sucia(const std::string & clave) const = 0` | Retorna `true` se a vista `clave` precisar ser redesenhada. |
| `virtual void invalidar(const std::string & clave) = 0` | Marca a visão `clave` como suja para que seja redesenhada. |

### [`Rendering/Preview/PreviewMaterial.h`](../../FunshiEngineGL/src/Rendering/Preview/PreviewMaterial.h)

#### `class PreviewMaterial`

Implementação de `IPreviewMaterial` sobre um `IRenderBackend`. Mantém até `kMaxVistas` (16) vistas por chave, cada uma com um `RenderTarget` de `kLado` (128) pixels, e desenha uma esfera UV com um `MeshRenderer` próprio que tem duas luzes direcionais fixas e uma câmera de produto, sem depender das luzes da cena nem alterá-las.

| Função | Descrição |
|---|---|
| `~PreviewMaterial() = default` | Destrutor padrão: libera as vistas com seus render targets, o renderer próprio e a esfera de amostra. |
| `PreviewMaterial(Rendering::Backend::IRenderBackend & backend,Rendering::GestorShaders * gestorShaders,TextureManager * texturas)` | Cria a esfera UV de amostra, configura o `MeshRenderer` próprio com o backend, o gerenciador de shaders e o gerenciador de texturas (ambos podem ser `nullptr`), define as luzes e prepara a vista e a projeção em perspectiva de 35 graus que enquadram a esfera de frente e um pouco acima. |
| `bool disponible() const override` | Retorna `true` se houver um backend de renderização atribuído. |
| `int lado() const override` | Retorna `kLado` (128), o lado em pixels da textura de cada visão. |
| `const void * descriptorTextura(const std::string & clave) const override` | Retorna o identificador de textura para o ImGui que o backend associa à textura de cor do render target da vista `clave`, ou `nullptr` se não houver backend, a vista não existir ou sua textura não for válida. |
| `bool renderizar(const std::string & clave,const IMaterial & material) override` | Obtém ou cria a vista `clave`, ajusta e vincula seu render target, limpa com um fundo escuro e desenha a esfera com `material`; em seguida, volta a vincular o framebuffer padrão. Altera o viewport e o framebuffer do GL. Marca a vista como limpa apenas se o desenho tiver sido bem-sucedido e retorna esse resultado. |
| `bool sucia(const std::string & clave) const override` | Retorna `true` se a vista `clave` estiver marcada como suja ou ainda não existir. |
| `void invalidar(const std::string & clave) override` | Obtém ou cria a visão `clave` e a marca como suja. |
| `Vista * obtenerVista(const std::string & clave)` | Retorna a visão associada a `clave`, criando-a com um novo `RenderTarget` se não existir. Se já houver `kMaxVistas` visões, descarta todas antes de criar a nova. |
| `void configurarLuces()` | Configura no renderer próprio duas luzes direcionais fixas, uma principal quente vinda de cima à esquerda e outra de preenchimento fria vinda da direita, junto com uma luz ambiente tênue. |

#### `struct PreviewMaterial::Vista`

Pré-visualização de um material: seu `RenderTarget` com a textura de cor e o indicador de que deve ser redesenhada, verdadeiro ao criá-la e após cada invalidação.

## Rendering/Render2D

Passadas de renderização 2D e de interface. Desenha sprites, tilemaps e partículas sobre o `IRenderBackend` com caches de malhas e texturas, e o HUD nativo do jogo por meio da lista de desenho do ImGui.

### [`Rendering/Render2D/ParticulasRenderer.h`](../../FunshiEngineGL/src/Rendering/Render2D/ParticulasRenderer.h)

#### `class Rendering::ParticulasRenderer`

Passada de renderização de partículas: recebe um `SistemaParticulas`, agrupa as partículas vivas por perfil e textura, monta billboards orientados para a câmera e os desenha como lotes com VBO próprio que são conservados entre quadros. Desenha primeiro os grupos com mescla alfa (ordenados de trás para frente) e depois os aditivos, sem escrever profundidade.

| Função | Descrição |
|---|---|
| `bool inicializar()` | Obtém o shader `particulas` do gerenciador de shaders se ainda não o tiver. Retorna `false` se faltar o backend ou o gerenciador, ou se obter o shader lançar uma exceção (que é informada no log). |
| `bool enlazarTextura(const PerfilParticula * perfil,const std::string & texturaOverride=std::string ())` | Resolve contra a pasta de assets a textura de substituição ou a do perfil, envia-a à GPU com mipmaps na primeira vez (em cache por imagem) e a vincula na unidade 0. Retorna `false` se não houver textura, não houver gerenciador de texturas ou o carregamento falhar; os caminhos que falham não são tentados novamente. |
| `ParticulasRenderer()` | Construtor padrão: sem backend, gerenciadores, shader, lotes nem texturas. |
| `~ParticulasRenderer()` | Libera lotes, texturas e shader chamando `destruir()`. |
| `void setBackend(Backend::IRenderBackend * backend)` | Atribui o backend de renderização com o qual os lotes são criados e desenhados. |
| `void setGestorShaders(GestorShaders * gestor)` | Atribui o gerenciador de shaders do qual se obtém o programa de partículas. |
| `void setTextureManager(TextureManager * manager)` | Atribui o gerenciador de imagens usado para carregar as texturas dos perfis. |
| `void dibujar(const SistemaParticulas & sistema,const float view[16],const float projection[16])` | Desenha as partículas vivas: agrupa-as por perfil e textura, ordena por profundidade as de mistura alfa, gera os quads orientados para a câmera (com a região do atlas se o perfil tiver vários quadros), cria ou atualiza o lote do perfil e o desenha com mistura alfa ou aditiva, teste de profundidade e sem escrita de profundidade; depois restaura o estado de mistura. Os grupos são montados com a chave (índice de perfil, id de caminho) de cada partícula, sem copiar o caminho, e desenhados na ordem de `grupoAntes`. |
| `static bool grupoAntes(const PerfilParticula * perfilA,const std::string & rutaA,const PerfilParticula * perfilB,const std::string & rutaB)` | Indica se o grupo A é desenhado antes do B dentro de uma passada: pelo endereço do perfil (o nulo primeiro) e depois pelo caminho de textura própria (o vazio primeiro). É a ordem em que os grupos se misturam entre si. |
| `void limpiarEscena()` | Destrói no backend os lotes de partículas e esvazia os caches de lotes, texturas e caminhos com falha, preservando o shader. Também esvazia os grupos do quadro. |
| `void destruir()` | Libera lotes e texturas com `limpiarEscena()` e solta o shader. |

#### `struct Rendering::ParticulasRenderer::Lote`

Lote de geometria de um perfil de partículas: o handle do buffer no backend e a quantidade de vértices enviados.

#### `struct Rendering::ParticulasRenderer::Grupo`

Grupo de partículas do quadro com o mesmo perfil e a mesma textura própria: o perfil, o caminho e as partículas. Os grupos são reutilizados entre quadros.

### [`Rendering/Render2D/SpriteRenderer.h`](../../FunshiEngineGL/src/Rendering/Render2D/SpriteRenderer.h)

#### `struct Rendering::SpriteDraw`

Dados simples de um sprite a desenhar: ponteiros para as matrizes de modelo, vista e projeção, caminho da textura (pode ser nulo para cor sólida), tonalidade RGBA, tamanho em unidades de mundo, região UV e se é usada filtragem por vizinho mais próximo.

#### `class Rendering::SpriteRenderer`

Passada de sprites 2D: desenha um quad unitário texturizado e sem iluminação com o shader `sprite`, escalado pelo tamanho do sprite, sobre o `IRenderBackend`. Cria a malha e o shader uma vez e mantém em cache as texturas na GPU por imagem e filtro; desenha com mescla alfa, teste de profundidade e sem escrever profundidade.

| Função | Descrição |
|---|---|
| `SpriteRenderer()` | Construtor padrão: sem backend, shader, malha nem texturas. |
| `~SpriteRenderer()` | Destrutor padrão; os recursos de GPU são liberados explicitamente com `destruir()`. |
| `SpriteRenderer(const SpriteRenderer &) = delete` | Construtor de cópia excluído: `SpriteRenderer` não pode ser copiado. |
| `SpriteRenderer & operator =(const SpriteRenderer &) = delete` | Operador de atribuição por cópia excluído: `SpriteRenderer` não pode ser copiado. |
| `void setTextureManager(TextureManager * textureManager)` | Atribui o gerenciador de imagens compartilhadas; sem ele, os sprites são desenhados como cor sólida. |
| `void setBackend(Rendering::Backend::IRenderBackend & backend)` | Atribui o backend de renderização com o qual os recursos de GPU são criados, desenhados e destruídos. |
| `void setGestorShaders(Rendering::GestorShaders * gestorShaders)` | Atribui o gerenciador de shaders; sem ele, o renderer não obtém programa e não desenha. |
| `bool dibujar(const SpriteDraw & sprite)` | Desenha o sprite: inicializa o pipeline se necessário, vincula sua textura (ou usa cor sólida se não houver ou não carregar), escala o modelo pelo tamanho e define matrizes, região UV e tonalidade; desenha o quad com mistura alfa e sem escrever profundidade. Retorna `false` se faltarem matrizes ou o pipeline não estiver disponível. |
| `bool dibujarLote(const SpriteDraw * sprites,std::size_t cantidad)` | Desenha `cantidad` sprites consecutivos que compartilham caminho de textura, filtro, região e tonalidade, e a mesma vista e projeção. Com instanciamento no backend vão num só desenho, com a matriz de cada sprite (com seu tamanho) como atributo de instância e `uInstanciado` em 1; as cópias são rasterizadas na ordem do arranjo. Sem instanciamento, ou com um só sprite, desenha-os um a um com `dibujar`. Deixa `uInstanciado` em 0 e retorna `false` se não desenhou nenhum. |
| `bool dibujarSilueta(const SpriteDraw & sprite,ShaderProgram & programa)` | Desenha o mesmo quad do sprite com sua região, tonalidade e textura na unidade 0, mas com o programa recebido, para o realce de seleção. Retorna `false` se faltarem matrizes ou o pipeline não estiver disponível. |
| `void destruir()` | Destrói a malha do quad no backend, libera as texturas em cache e solta o shader. |
| `bool inicializar()` | Inicializa o backend, obtém o shader `sprite` e cria a malha do quad 2D, uma única vez. Retorna `false` se faltar o backend ou o gerenciador, se o shader não estiver disponível (não há nova tentativa) ou se não foi possível criar a malha. |
| `bool enlazarTextura(const std::string & path,bool filtroCercano)` | Obtém a textura de GPU do caminho e a vincula na unidade 0 do shader. Retorna `false` se não foi possível carregá-la. |
| `TextureGL * texturaGpu(const std::string & path,bool filtroCercano)` | Retorna a textura de GPU da imagem do caminho (resolvido em relação aos assets) com o filtro solicitado, enviando-a na primeira vez; esvazia o cache se a versão do gerenciador de imagens mudou. Retorna `nullptr` se não houver caminho, gerenciador ou backend, ou se a carga falhar (o caminho não é tentado novamente). |

### [`Rendering/Render2D/TilemapRenderer.h`](../../FunshiEngineGL/src/Rendering/Render2D/TilemapRenderer.h)

#### `struct Rendering::TilemapDraw`

Dados simples de um tilemap a desenhar: id de instância, revisão que muda ao editar, malha gerada na CPU, caminho do atlas, matrizes de modelo, vista e projeção, e tonalidade RGBA.

#### `class Rendering::TilemapRenderer`

Passada de tilemaps 2D: envia à GPU a malha gerada de cada tilemap e a reutiliza enquanto sua revisão não mudar, e a desenha em uma única chamada com o shader de sprites e o atlas em cache por imagem. Usa mescla alfa, teste de profundidade e não escreve profundidade.

| Função | Descrição |
|---|---|
| `TilemapRenderer()` | Construtor padrão: sem backend, shader, malhas nem texturas. |
| `~TilemapRenderer()` | Destrutor padrão; os recursos de GPU são liberados explicitamente com `destruir()`. |
| `TilemapRenderer(const TilemapRenderer &) = delete` | Construtor de cópia excluído: `TilemapRenderer` não pode ser copiado. |
| `TilemapRenderer & operator =(const TilemapRenderer &) = delete` | Operador de atribuição por cópia excluído: `TilemapRenderer` não pode ser copiado. |
| `void setTextureManager(TextureManager * textureManager)` | Atribui o gerenciador de imagens compartilhadas usado para carregar os atlas. |
| `void setBackend(Rendering::Backend::IRenderBackend & backend)` | Atribui o backend de renderização com o qual os recursos de GPU são criados, desenhados e destruídos. |
| `void setGestorShaders(Rendering::GestorShaders * gestorShaders)` | Atribui o gerenciador de shaders; sem ele, o renderer não obtém programa e não desenha. |
| `bool dibujar(const TilemapDraw & draw)` | Garante a malha na GPU, vincula o atlas (ou usa cor sólida se não carregar), define matrizes, região UV completa e tonalidade, e desenha a malha com teste de profundidade, mistura alfa e sem escrever profundidade. Retorna `false` se faltarem dados, a malha estiver vazia ou o pipeline não estiver disponível. |
| `void limpiarMallas()` | Destrói no backend todas as malhas em cache e esvazia o cache. |
| `bool dibujarSilueta(const TilemapDraw & draw,ShaderProgram & programa)` | Desenha a mesma malha com bake e o mesmo atlas do tilemap com o programa recebido, para o realce de seleção. Retorna `false` se faltarem dados ou a malha não estiver disponível. |
| `void destruir()` | Libera as malhas em cache, as texturas e o shader. |
| `bool inicializar()` | Inicializa o backend e obtém o shader `sprite`, uma única vez. Retorna `false` se faltar o backend ou o gerenciador, ou se o shader não estiver disponível (não há nova tentativa). |
| `bool enlazarTextura(const std::string & path)` | Obtém a textura de GPU do atlas e a vincula na unidade 0 do shader. Retorna `false` se não foi possível carregá-la. |
| `TextureGL * texturaGpu(const std::string & path)` | Retorna a textura de GPU do atlas (resolvido em relação aos assets) com filtro por vizinho mais próximo, enviando-a na primeira vez; esvazia o cache se a versão do gerenciador de imagens mudou. Retorna `nullptr` se não houver caminho, gerenciador ou backend, ou se a carga falhar (o caminho não é tentado novamente). |
| `bool asegurarMalla(std::uint64_t id,const Mesh & malla,std::uint64_t revision,Backend::Handle & outMalla,int & outIndices)` | Retorna em `outMalla` e `outIndices` a malha em cache do tilemap se a revisão e a quantidade de índices coincidirem; caso contrário, destrói a anterior e envia a nova. Retorna `false` se a malha for vazia ou não puder ser criada (nesse caso, não é mantida em cache). |

#### `struct Rendering::TilemapRenderer::MallaCacheada`

Entrada do cache de malhas de tilemap: handle da malha no backend, revisão com a qual foi enviada e quantidade de índices.

### [`Rendering/Render2D/UIRenderer.h`](../../FunshiEngineGL/src/Rendering/Render2D/UIRenderer.h)

#### `class UIRenderer`

Desenha a interface de jogo nativa (HUD) com a lista de desenho do ImGui: traduz cada widget do `LienzoUI` já posicionado (painéis, imagens, rótulos, botões, controles deslizantes, caixas de seleção e listas suspensas) em primitivas, usando o estado de interação do `SistemaUI`. Envia as imagens à GPU uma vez por caminho e as mantém em cache.

| Função | Descrição |
|---|---|
| `explicit UIRenderer(Rendering::Backend::IRenderBackend & backend)` | Guarda a referência ao backend de renderização usado para enviar e destruir texturas. |
| `~UIRenderer()` | Destrói as texturas em cache na GPU com `limpiarTexturas()`. |
| `UIRenderer(const UIRenderer &) = delete` | Construtor de cópia excluído: `UIRenderer` não pode ser copiado. |
| `UIRenderer & operator =(const UIRenderer &) = delete` | Operador de atribuição por cópia excluído: `UIRenderer` não pode ser copiado. |
| `void setTextureManager(TextureManager * manager)` | Atribui o gerenciador de imagens da cena; com `nullptr`, os widgets de imagem não são desenhados. |
| `void limpiarTexturas()` | Destrói no backend todas as texturas 2D em cache e esvazia o cache. |
| `void dibujar(const LienzoUI & lienzo,const SistemaUI & sistema,ImDrawList * dibujo,float origenX=0.0f,float origenY=0.0f,float escala=1.0f)` | Desenha na `ImDrawList` os widgets visíveis da tela, transladados pela origem e escalados, com sua aparência de acordo com o estado de interação do sistema (destaque, pressionado, valor, marcado, seleção); em uma segunda passada desenha por cima as listas dos menus suspensos abertos. Não faz nada se a lista for nula ou a tela não tiver layout calculado. |
| `ImTextureID texturaDe(const std::string & ruta)` | Retorna o identificador de textura do ImGui da imagem do caminho, enviando-a à GPU com mipmaps na primeira vez. Retorna `ImTextureID_Invalid` se não houver caminho ou gerenciador, ou se a imagem não carregar ou não puder ser enviada (o resultado com falha fica em cache). |

### [`Rendering/Render2D/UIRenderer.cpp`](../../FunshiEngineGL/src/Rendering/Render2D/UIRenderer.cpp)

#### Funções livres e internas

| Função | Descrição |
|---|---|
| `ImU32 colorU32(const ColorUI & color)` | Converte um `ColorUI` com componentes de 0 a 1 (limitados) na cor empacotada de 32 bits do ImGui. |
| `float tamanoTextoEfectivo(const WidgetUI & widget)` | Retorna o tamanho de texto do widget, ou o tamanho da fonte ativa do ImGui se for 0 ou menor. |

## Rendering/Shaders

Gerenciamento de programas de shader GLSL do motor. `GestorShaders` registra os códigos-fonte embutidos no binário e compila sob demanda um programa compartilhado por nome, `PreprocesadorShaders` resolve em CPU as diretivas `#include "nombre"` em relação a fragmentos registrados, `AdaptadorGlslEs3` converte o GLSL 3.30 em GLSL ES 3.00 nas compilações para OpenGL ES e `ShaderProgram` envolve o handle do programa com cache de uniforms. Os erros são informados com a hierarquia de exceções de `ShaderException.h`.

### [`Rendering/Shaders/AdaptadorGlslEs3.h`](../../FunshiEngineGL/src/Rendering/Shaders/AdaptadorGlslEs3.h)

#### `class Rendering::AdaptadorGlslEs3`

Utilitário estático que adapta fontes GLSL 330 core ao perfil OpenGL ES 3.00 usado no Android e em compilações com `FUNSHI_GLES3`: substitui a diretiva `#version` e insere os qualificadores `precision highp` obrigatórios.

| Função | Descrição |
|---|---|
| `static std::string adaptar(const std::string & glsl330)` | Retorna o fonte com a primeira linha `#version` substituída por `#version 300 es` seguida das declarações `precision highp` para `float`, `int` e os tipos de sampler usados; remove os `\r` finais de cada linha. Se o fonte não tiver `#version`, antepõe ambos ao texto original. |
| `static bool esValidoEs3(const std::string & fuente)` | Retorna `true` se `fuente` contiver `#version 300 es` e `precision highp float;` e não contiver `#version 330`. |

### [`Rendering/Shaders/GestorShaders.h`](../../FunshiEngineGL/src/Rendering/Shaders/GestorShaders.h)

#### `class Rendering::GestorShaders`

Dono dos programas de shader do motor. Guarda por nome os fontes de vertex e fragment e os fragmentos incluíveis, e compila cada programa na primeira vez que é solicitado, compartilhando-o depois por meio de `std::shared_ptr`; recebe o `IRenderBackend` por injeção.

| Função | Descrição |
|---|---|
| `explicit GestorShaders(Backend::IRenderBackend & backend)` | Guarda a referência ao backend de renderização e registra os shaders e fragmentos embutidos do motor, sem compilar nenhum. |
| `void registrarFragmento(const std::string & nombre,std::string fuente)` | Registra, ou substitui, o fragmento GLSL `nombre` para que os shaders o incluam com `#include "nombre"`. |
| `void registrarShader(const std::string & nombre,std::string vertex,std::string fragment)` | Registra, ou substitui, os códigos-fonte de vertex e fragment do shader `nombre`; não compila nem invalida um programa já compilado com esse nome. |
| `std::shared_ptr<ShaderProgram> obtener(const std::string & nombre)` | Retorna o programa `nombre`, compilando-o e guardando-o na primeira vez após pré-processar seus includes. Lança `ShaderIncludeException` se o nome não estiver registrado ou se um include falhar, e propaga as exceções de compilação ou linkagem sem deixar entrada no cache. |
| `bool tiene(const std::string & nombre) const` | Retorna `true` se houver um shader registrado com esse nome, compilado ou não. |
| `void invalidar()` | Descarta todos os programas compilados do cache; os próximos `obtener` voltam a compilá-los. Quem conservar um `shared_ptr` mantém seu programa vivo. |
| `void olvidar(const std::string & nombre)` | Descarta do cache apenas o programa compilado `nombre`, que é recompilado no próximo `obtener`. |
| `std::size_t cantidadProgramas() const` | Retorna a quantidade de programas compilados no cache. |
| `void registrarIncorporados()` | Registra os fragmentos (`iluminacion`, `resaltado_mascara`, `efecto_comun`) e os shaders embutidos do motor: malha, terreno, linha, sprite, partículas, UI 3D, céu, cubemap, profundidade para sombras, destaque de seleção, cópia para a tela, redução Hi-Z, impostores e o efeito de tela de passagem. |

### [`Rendering/Shaders/PreprocesadorShaders.h`](../../FunshiEngineGL/src/Rendering/Shaders/PreprocesadorShaders.h)

#### `class Rendering::PreprocesadorShaders`

Pré-processador GLSL estático que resolve na CPU os `#include "nombre"` contra um mapa de fragmentos embutidos, insere diretivas `#line` numeradas por fonte e detecta ciclos e aninhamento excessivo. Os `#include <...>` são deixados intactos.

| Função | Descrição |
|---|---|
| `static std::string preprocesar(const std::string & fuente,const Fragmentos & fragmentos)` | Retorna o fonte composto com todos os includes resolvidos (o shader é a fonte 0 e cada fragmento recebe um número a partir de 1); em compilações para OpenGL ES, também o adapta com `AdaptadorGlslEs3`. Lança `ShaderIncludeException` diante de um include inexistente, de um ciclo ou de um aninhamento maior que 16. |

### [`Rendering/Shaders/PreprocesadorShaders.cpp`](../../FunshiEngineGL/src/Rendering/Shaders/PreprocesadorShaders.cpp)

#### Funções livres e internas

| Função | Descrição |
|---|---|
| `std::string recortar(const std::string & texto)` | Retorna `texto` sem espaços, tabulações nem quebras de linha no início e no final; retorna uma string vazia se ele só contiver esses caracteres. |
| `std::string nombreDeInclude(const std::string & linea)` | Se `linea` começar com `#include` seguido de um nome entre aspas duplas, retorna esse nome; caso contrário, incluindo os `#include <...>`, retorna uma string vazia. |
| `std::size_t contarLineas(const std::string & texto)` | Retorna a quantidade de caracteres `\n` de `texto`. |
| `std::string preprocesarInterno(const std::string & fuente,const PreprocesadorShaders::Fragmentos & fragmentos,std::unordered_set<std::string> & enCurso,NumerosFuente & numeros,int profundidad,const std::string & nombreOrigen)` | Substitui recursivamente cada `#include "nombre"` de `fuente` pelo fragmento correspondente, cercado por um comentário com seu número de fonte e diretivas `#line` que preservam a numeração original. Lança `ShaderIncludeException` se o fragmento não existir, se houver um ciclo de includes ou se a profundidade máxima de 16 for ultrapassada. |

### [`Rendering/Shaders/ShaderException.h`](../../FunshiEngineGL/src/Rendering/Shaders/ShaderException.h)

#### `class ShaderUnavailableException`

Exceção derivada de `RuntimeException` que indica que as funções do OpenGL moderno para shaders e VAO não se encontram disponíveis.

| Função | Descrição |
|---|---|
| `ShaderUnavailableException()` | Constrói a exceção com uma mensagem fixa que indica que não foi possível carregar as funções de shaders e VAO do OpenGL. |

#### `class ShaderCompileException`

Exceção derivada de `RuntimeException` que indica que um estágio de shader não compilou; a mensagem inclui o estágio e o log do driver.

| Função | Descrição |
|---|---|
| `ShaderCompileException(const std::string & stage,const std::string & infoLog)` | Constrói a exceção com uma mensagem que nomeia o estágio `stage` e anexa o log de compilação `infoLog`. |

#### `class ShaderLinkException`

Exceção derivada de `RuntimeException` que indica que o programa de shaders não pôde ser vinculado; a mensagem inclui o log do driver.

| Função | Descrição |
|---|---|
| `ShaderLinkException(const std::string & infoLog)` | Constrói a exceção com uma mensagem de erro de vinculação que anexa o log `infoLog`. |

#### `class ShaderIncludeException`

Exceção derivada de `RuntimeException` para erros ao montar o fonte de um shader: nome de shader não registrado, include inexistente, include cíclico ou aninhamento excessivo.

| Função | Descrição |
|---|---|
| `explicit ShaderIncludeException(const std::string & mensaje)` | Constrói a exceção com a mensagem indicada. |

### [`Rendering/Shaders/ShaderProgram.h`](../../FunshiEngineGL/src/Rendering/Shaders/ShaderProgram.h)

#### `class ShaderProgram`

Programa de shaders RAII: é criado com `fromSource` por meio de um `IRenderBackend` injetado e libera o handle no destrutor. É apenas movível; seus setters de uniforms mantêm as locations em cache (buscadas com o nome tal como chega, sem criar strings), resolvem os uniforms indexados em tabelas por programa e omitem a chamada ao backend quando o valor já se encontra carregado no programa ativo.

| Função | Descrição |
|---|---|
| `bool yaSubido(int loc,std::uint8_t tipo,const void * datos,std::size_t bytes)` | Retorna `true` se este programa for o ativo e a location `loc` já tiver o mesmo tipo e bytes; caso contrário, anota o novo valor e retorna `false`. Com outro programa ativo ou com `loc` maior ou igual a 1024, retorna `false` sem anotar. |
| `int findUniform(const char * name) const` | Retorna a location do uniform `name`, buscando-a no cache com o nome tal como chega (sem criar um `std::string`) e consultando o backend só na primeira vez; retorna -1 se o nome for nulo, o uniform não existir ou o programa não for válido. |
| `Rendering::Backend::IRenderBackend & backend() const` | Retorna o backend de renderização com o qual o programa foi criado. |
| `ShaderProgram() = default` | Construtor padrão privado: programa com handle inválido e sem backend; é usado apenas por `fromSource`. |
| `~ShaderProgram()` | Destrói o programa no backend se for válido e, se era o ativo, deixa de registrá-lo como tal. |
| `ShaderProgram(const ShaderProgram &) = delete` | Construtor de cópia excluído: `ShaderProgram` não pode ser copiado. |
| `ShaderProgram & operator =(const ShaderProgram &) = delete` | Operador de atribuição por cópia excluído: `ShaderProgram` não pode ser copiado. |
| `ShaderProgram(ShaderProgram && other)` | Construtor de movimento: toma o handle, o backend e os caches de `other` (locations, tabelas indexadas e valores), que fica com handle inválido, sem backend e com os caches vazios. |
| `ShaderProgram & operator =(ShaderProgram && other)` | Atribuição por movimento: destrói o programa próprio se válido, toma o handle e o backend de `other`, que fica inválido, e esvazia os caches de locations, tabelas indexadas e valores de ambos. Retorna `*this`. |
| `static ShaderProgram fromSource(Rendering::Backend::IRenderBackend & backend,const char * vertexSource,const char * fragmentSource)` | Compila e vincula um programa com os códigos-fonte de vertex e fragment por meio de `backend.createProgram` e o retorna; reinicia o registro de programa ativo. Propaga as exceções de compilação, vinculação ou falta de suporte que o backend lançar. |
| `Rendering::Backend::Handle getProgramId() const` | Retorna o handle do programa no backend. |
| `bool isValid() const` | Retorna `true` se o handle do programa for válido. |
| `void use() const` | Ativa o programa no backend e o registra como programa ativo; não faz nada se o handle for inválido. |
| `static void unbind(Rendering::Backend::IRenderBackend & backend)` | Deixa o pipeline do backend sem programa ativo e limpa o registro de programa ativo. |
| `const int * ubicacionesIndexadas(const char * formato,int cantidad) const` | Retorna as locations dos uniforms que `formato` (de `printf`, com um `%d`) monta com os índices 0 a `cantidad`-1, por exemplo `uLightTypes[%d]` ou `uShadowMap%d`. São resolvidas uma vez por programa e formato com a mesma busca por nome; as que o programa não tem valem -1. O ponteiro vale enquanto não se pedir o mesmo formato com mais índices nem se atribuir outro programa a este. |
| `void setMat4En(int location,const glm::mat4 & value)` | Carrega uma matriz 4x4 numa location já resolvida; não faz nada se for -1 ou já tiver esse valor. |
| `void setVec3En(int location,const glm::vec3 & value)` | Carrega um vetor de três componentes numa location já resolvida; não faz nada se for -1 ou já tiver esse valor. |
| `void setFloatEn(int location,float value)` | Carrega um float numa location já resolvida; não faz nada se for -1 ou já tiver esse valor. |
| `void setIntEn(int location,int value)` | Carrega um inteiro numa location já resolvida; não faz nada se for -1 ou já tiver esse valor. |
| `void setMat4(const char * name,const glm::mat4 & value)` | Carrega uma matriz 4x4 no uniform `name`; não faz nada se o uniform não existir ou já tiver esse valor. |
| `void setMat4Array(const char * name,const glm::mat4 * values,int count)` | Carrega `count` matrizes 4x4 no uniform do tipo array `name`, sem cache de valor; não faz nada se `values` for nulo, se `count` não for positivo ou se o uniform não existir. |
| `void setMat3(const char * name,const glm::mat3 & value)` | Carrega uma matriz 3x3 no uniform `name`; não faz nada se o uniform não existir ou já tiver esse valor. |
| `void setVec2(const char * name,float x,float y)` | Carrega um vetor de dois componentes no uniform `name`; não faz nada se o uniform não existir ou já tiver esse valor. |
| `void setVec3(const char * name,const glm::vec3 & value)` | Carrega um vetor de três componentes no uniform `name`; não faz nada se o uniform não existir ou já tiver esse valor. |
| `void setVec4(const char * name,const float * value)` | Carrega os quatro floats apontados por `value` no uniform `name`; não faz nada se `value` for nulo, se o uniform não existir ou se já tiver esse valor. |
| `void setFloat(const char * name,float value)` | Carrega um float no uniform `name`; não faz nada se o uniform não existir ou já tiver esse valor. |
| `void setInt(const char * name,int value)` | Carrega um inteiro no uniform `name`; não faz nada se o uniform não existir ou já tiver esse valor. |

#### `struct ShaderProgram::ValorUniform`

Último valor enviado a uma location de uniform: um código de tipo (0 se não houver valor conhecido) e até 16 floats de dados.

## Rendering/Sombras

Passada de sombras do renderer: escolhe até quatro luzes com o componente `Sombras` ativo, calcula suas matrizes de luz, cria os mapas de profundidade 2D ou cubemap no backend e desenha neles a geometria e os terrenos que tocam o volume de cada luz. Reutiliza mapas cuja assinatura não mudou, separa a geometria estática em cache da dinâmica e envia os projetores e suas texturas ao shader de malhas.

### [`Rendering/Sombras/CacheSombras.h`](../../FunshiEngineGL/src/Rendering/Sombras/CacheSombras.h)

#### `class Rendering::FirmaSombra`

Assinatura cumulativa de 64 bits do conteúdo que entra em um shadow map (matrizes da luz, malhas, terrenos, resolução e textura); duas assinaturas iguais produzem a mesma profundidade. Pode ser marcada como inválida quando o conteúdo muda por si só.

| Função | Descrição |
|---|---|
| `void agregar(std::uint64_t valor)` | Mescla um valor de 64 bits na assinatura com uma função de dispersão do tipo splitmix, de modo que a ordem dos valores importa. |
| `void agregar(const float * valores,int cantidad)` | Mescla na assinatura os bits de cada um dos `cantidad` floats do vetor. |
| `void agregar(const void * puntero)` | Mescla na assinatura o endereço do ponteiro. |
| `void invalidar()` | Marca a assinatura como inválida para que o mapa correspondente não seja guardado no cache. |
| `bool valida() const` | Retorna `true` se a assinatura não foi invalidada. |
| `std::uint64_t valor() const` | Retorna o valor acumulado da assinatura. |

#### `class Rendering::CacheSombras`

Cache do conteúdo de cada slot de shadow map: guarda por slot a assinatura com que foi desenhado para saber se pode ser reutilizado sem desenhá-lo novamente.

| Função | Descrição |
|---|---|
| `bool vigente(int slot,const FirmaSombra & firma) const` | Retorna `true` se o slot for válido e já tiver sido desenhado com exatamente essa assinatura; uma assinatura inválida nunca é vigente. |
| `void recordar(int slot,const FirmaSombra & firma)` | Registra que o slot ficou desenhado com a assinatura, ampliando o cache se necessário; uma assinatura inválida deixa o slot sem vigência. |
| `void olvidar(int slot)` | Marca o slot como não vigente. |
| `void olvidarDesde(int slot)` | Remove as entradas a partir do slot indicado em diante. |
| `void olvidarTodo()` | Remove todas as entradas do cache. |

#### `struct Rendering::CacheSombras::Slot`

Entrada do cache de sombras: se é válida e a assinatura com que o slot foi desenhado.

### [`Rendering/Sombras/MapaSombras.h`](../../FunshiEngineGL/src/Rendering/Sombras/MapaSombras.h)

#### `enum Rendering::TipoLuzProyector`

Tipo de luz que pode projetar sombra: `Direccional`, `Spot` ou `Puntual`.

#### `struct Rendering::CandidatoProyector`

Luz candidata a projetar sombra com os ajustes de seu componente `Sombras`: posição, direção, tipo, índice da luz nos uniforms, resolução, raio do frustum direcional, alcance, viés, intensidade e ângulo de corte do spot.

#### `struct Rendering::ProyectorSombra`

Projetor de sombra escolhido: matriz de luz (ou uma por face do cubemap para luzes pontuais), índice da luz, resolução, viés, intensidade, posição e alcance da luz, tamanho do texel no mundo, tangente do semicampo e textura do mapa. Sua posição na lista escolhida é seu slot no shader de malhas.

#### `struct Rendering::ResultadoSeleccion`

Resultado da escolha de projetores: quantos foram escolhidos e quantos ficaram de fora pelo limite.

#### `class Rendering::AvisoLimiteProyectores`

Decide quando avisar sobre as luzes com sombra que ficam de fora pelo limite de mapas: avisa quando a quantidade que fica de fora muda e não é 0, e depois de voltar a 0 avisa de novo na próxima vez que o limite é ultrapassado.

| Função | Descrição |
|---|---|
| `bool debeAvisar(int porLimite)` | Recebe a quantidade de luzes que ficaram de fora no quadro e retorna `true` se for diferente da anterior e maior que 0. Guarda a quantidade para o quadro seguinte. |

#### `class Rendering::MapaSombras`

Dono dos alvos de profundidade dos shadow maps no backend: cria por slot um mapa 2D ou cubemap quando ele falta ou quando sua resolução ou tipo muda, e libera os que deixam de ser usados.

| Função | Descrição |
|---|---|
| `explicit MapaSombras(Backend::IRenderBackend & backend)` | Cria o gerenciador sem mapas, associado ao backend de renderização. |
| `~MapaSombras()` | Destrói no backend todos os alvos de profundidade criados. |
| `MapaSombras(const MapaSombras &) = delete` | Construtor de cópia excluído: `MapaSombras` não pode ser copiado. |
| `MapaSombras & operator =(const MapaSombras &) = delete` | Operador de atribuição por cópia excluído: `MapaSombras` não pode ser copiado. |
| `bool preparar(int indice,int resolucion,bool esCubemap=false)` | Garante que o slot tenha um mapa com essa resolução e tipo, recriando-o se mudou. Retorna `false` se o índice for negativo, se a resolução não for positiva ou se o backend não conseguir criar o alvo. |
| `const Mapa & mapa(int indice) const` | Retorna o mapa do slot, ou um mapa vazio se o índice não estiver preparado. |
| `void liberarDesde(int indice)` | Destrói os mapas a partir do slot indicado em diante e reduz a lista. |
| `int activos() const` | Retorna a quantidade de slots de mapa na lista. |
| `void liberar(Mapa & entrada)` | Destrói no backend o alvo de profundidade da entrada e a deixa vazia. |

#### `struct Rendering::MapaSombras::Mapa`

Shadow map na GPU: handle do alvo de profundidade, handle de sua textura, se é cubemap e sua resolução.

#### Funções livres e internas

| Função | Descrição |
|---|---|
| `ResultadoSeleccion seleccionarProyectores(const CandidatoProyector * candidatos,int cantidad,int limite,const glm::vec3 & centroEscena,ProyectorSombra * salida,const glm::vec3 * limiteMin=nullptr,const glm::vec3 * limiteMax=nullptr)` | Percorre os candidatos em ordem e, até `limite`, calcula em `salida` cada projetor: seis matrizes de cubemap para luzes pontuais, matriz ortográfica centrada em `centroEscena` para direcionais (que abrange a caixa da cena se indicado) e matriz em perspectiva para spots, junto com o tamanho de texel. Retorna os escolhidos e os descartados por limite. |
| `void aplicarTopesProyecto(CandidatoProyector & candidato,const ConfigRendimiento::Sombras & tope)` | Limita a resolução do candidato à máxima do projeto e, se houver distância de sombras configurada, limita seu alcance e seu raio a esse valor. |

### [`Rendering/Sombras/MapaSombras.cpp`](../../FunshiEngineGL/src/Rendering/Sombras/MapaSombras.cpp)

#### Funções livres e internas

| Função | Descrição |
|---|---|
| `float texelPerspectiva(float campoGrados,float alcance,int resolucion)` | Retorna o tamanho aproximado de um texel em unidades do mundo para uma projeção em perspectiva com esse campo de visão e resolução, medido na metade do alcance. |
| `void profundidadesCaja(const glm::vec3 & centro,const glm::vec3 & direccion,const glm::vec3 & minimo,const glm::vec3 & maximo,float & profMin,float & profMax)` | Calcula a profundidade mínima e máxima dos cantos da caixa (e do centro) ao longo da direção da luz, arredondadas para fora em passos de 8 unidades. |

### [`Rendering/Sombras/PasadaSombras.h`](../../FunshiEngineGL/src/Rendering/Sombras/PasadaSombras.h)

#### `class Rendering::PasadaSombras`

Passada de sombras de um quadro: coleta as luzes com `Sombras` ativo, prioriza as direcionais e as mais próximas do foco da câmera, prepara os mapas, desenha a partir de cada luz a geometria com `Model` e os terrenos que tocam seu volume, e entrega os projetores ao `MeshRenderer`. Reutiliza mapas sem alterações conforme sua assinatura e, se puder copiar profundidade, combina um mapa estático em cache com o desenho dos objetos dinâmicos.

| Função | Descrição |
|---|---|
| `explicit PasadaSombras(Backend::IRenderBackend & backend)` | Cria a passada associada ao backend, com os gerenciadores de mapas normais e estáticos. |
| `void ejecutar(const Entrada & entrada,MeshRenderer & meshRenderer)` | Executa a passada: coleta candidatos e geometria, enquadra a direcional à frente da câmera, escolhe até 4 projetores, prepara e desenha ou reutiliza cada mapa, libera os slots excedentes, restaura o framebuffer e o viewport da janela e passa os projetores ao `MeshRenderer`. Informa pela saída de erro as luzes descartadas pelo limite, apenas quando sua quantidade muda, e os mapas que não puderam ser criados. |
| `const std::vector<ProyectorSombra> & proyectores() const` | Retorna os projetores com mapa do último quadro. |
| `int mallasDibujadas() const` | Retorna a quantidade de malhas desenhadas nos mapas do último quadro, somando faces e luzes. |
| `void recogerCandidatos(const Entrada & entrada)` | Constrói a lista de candidatos com as luzes cujo objeto dono tem o componente `Sombras` ativo, aplicando os limites de desempenho do projeto. |
| `bool recogerGeometria(const Entrada & entrada)` | Percorre os objetos ativos e junta os terrenos com dados e as malhas de `Model` da camada principal, com sua matriz e sua caixa no mundo (caixa local em cache por malha), e acumula a caixa da cena usando a esfera envolvente para os dinâmicos. Retorna `false` se não houver geometria. |
| `void dibujarGeometria(MeshRenderer & meshRenderer,const glm::mat4 & matriz,const ProyectorSombra & proyector,FiltroGeometria filtro=FiltroGeometria::Todas)` | Desenha no mapa ativo a profundidade da geometria filtrada que toca o volume da luz, com LOD por distância e instanciação de acordo com a configuração, marca animadores como desenhados e desenha os terrenos. Se algum desenho falhar, o mapa fica marcado como incompleto. |
| `FirmaSombra firmaDe(const ProyectorSombra & proyector,const MapaSombras::Mapa & mapa,FiltroGeometria filtro=FiltroGeometria::Todas) const` | Calcula a assinatura do mapa a partir de sua textura, resolução, tipo, posição e alcance da luz, suas matrizes e cada malha ou terreno filtrado que toca o volume; uma malha com ossos invalida a assinatura. |

#### `struct Rendering::PasadaSombras::Entrada`

Dados de entrada da passada de sombras: luzes com seus objetos donos, lista de objetos da cena, gerenciador de assets, renderer de terrenos, posição e frente da câmera e tamanho do framebuffer da janela para restaurá-lo.

#### `struct Rendering::PasadaSombras::Geometria`

Malha de um objeto que projeta sombra já no mundo: matriz de modelo, caixa delimitadora, matrizes de ossos e animador, se os tiver, e se é estática.

#### `enum Rendering::PasadaSombras::FiltroGeometria`

Seleção de geometria a desenhar ou assinar: `Todas`, `SoloEstaticas` ou `SoloDinamicas`.

#### `struct Rendering::PasadaSombras::GeometriaTerreno`

Terreno que projeta sombra, com sua matriz de modelo e sua caixa no mundo.

#### `struct Rendering::PasadaSombras::CajaCacheMalla`

Caixa local em cache de uma malha, junto com a quantidade de vértices e a revisão de geometria usadas para invalidá-la.

### [`Rendering/Sombras/PasadaSombras.cpp`](../../FunshiEngineGL/src/Rendering/Sombras/PasadaSombras.cpp)

#### Funções livres e internas

| Função | Descrição |
|---|---|
| `TipoLuzProyector tipoDe(int tipoLuz)` | Converte o tipo de luz de `LightData` (0 direcional, 2 spot, outro pontual) em `TipoLuzProyector`. |
| `bool objetoEstaticoParaSombra(GameObject * obj,const Mesh * malla,bool tieneHuesos)` | Retorna `true` se o objeto pode ser tratado como estático para a sombra: tem malha sem ossos nem geometria modificada, não tem animadores, seu `RigidBody` não tem massa positiva e nem ele nem seus ancestrais têm scripts. |

### [`Rendering/Sombras/UniformsSombras.h`](../../FunshiEngineGL/src/Rendering/Sombras/UniformsSombras.h)

#### Funções livres e internas

| Função | Descrição |
|---|---|
| `void configurarSamplers(ShaderProgram & shader)` | Ativa o programa e atribui aos samplers `uShadowMap<s>` as unidades 4 a 7 e a `uShadowCube<s>` as unidades 8 a 11. As locations por slot são resolvidas uma vez por programa. |
| `void subir(ShaderProgram & shader,const std::vector<ProyectorSombra> & proyectores)` | Ativa o programa e envia `uShadowCount` e, para cada slot, a matriz, se é cubemap, o índice da luz, o viés, a intensidade, o tamanho de texel, o texel no mundo, a tangente do campo, a posição da luz e o alcance. As locations por slot são resolvidas uma vez por programa. |
| `void enlazarTexturas(Backend::IRenderBackend & backend,const std::vector<ProyectorSombra> & proyectores)` | Vincula a textura de cada projetor em sua unidade: cubemap na unidade 8 mais o slot e 2D na unidade 4 mais o slot; omite os que não têm textura. |

### [`Rendering/Sombras/UniformsSombras.cpp`](../../FunshiEngineGL/src/Rendering/Sombras/UniformsSombras.cpp)

#### Funções livres e internas

| Função | Descrição |
|---|---|
| `int cantidadSlots(const std::vector<ProyectorSombra> & proyectores)` | Retorna a quantidade de projetores limitada a `kMaxProyectoresSombra`. |
| `void nombre(char * destino,std::size_t tam,const char * formato,int indice)` | Escreve em `destino` o nome de um uniform formatado com o índice. |

## Rendering/Terreno

Renderização dos componentes `Terreno` com nível de detalhe contínuo por distância (CDLOD). `QuadtreeTerreno` seleciona em CPU os nós do heightmap a desenhar com seu geomorphing, e `TerrenoRenderer` mantém na GPU o heightmap, o splatmap, a máscara de buracos e as texturas das camadas de cada terreno, atualiza-os por revisão ou por região e desenha a geometria de cor e de sombra.

### [`Rendering/Terreno/QuadtreeTerreno.h`](../../FunshiEngineGL/src/Rendering/Terreno/QuadtreeTerreno.h)

#### `struct Rendering::Cdlod::NodoSeleccionado`

Nó da quadtree escolhido para desenhar: canto e lado em células do heightmap, nível de detalhe (0 é o mais fino) e quadrante a desenhar (-1 o nó inteiro, 0 a 3 um quarto).

#### `struct Rendering::Cdlod::ParametrosSeleccion`

Parâmetros da seleção de nós: posição da câmera no espaço local do terreno, se os nós são descartados por frustum, os seis planos do frustum e o alcance base do primeiro nível (0 usa o mínimo seguro).

#### `class Rendering::Cdlod::QuadtreeTerreno`

Quadtree CDLOD de um heightmap de resolução 2^n + 1, sem acesso à GPU. Guarda os limites de altura de cada nó por nível, calcula o alcance e o trecho de geomorphing de cada nível e seleciona os nós (inteiros ou por quadrante) a desenhar conforme a distância até a câmera e o frustum.

| Função | Descrição |
|---|---|
| `bool construir(int resolucion,const std::vector<std::uint16_t> & alturas,float escalaAltura,float pasoX,float pasoZ)` | Constrói a quadtree a partir das alturas de 16 bits: calcula a quantidade de níveis, os limites de altura das folhas e os combina em direção aos níveis superiores. Retorna `false` se a resolução não for 2^n + 1 com pelo menos `kCeldasGrilla` células ou se a quantidade de alturas não coincidir. |
| `void actualizarRegion(int x0,int z0,int x1,int z1,const std::vector<std::uint16_t> & alturas)` | Recalcula os limites de altura das folhas que tocam o retângulo de vértices dado e de seus ancestrais em todos os níveis. Não faz nada se a quadtree não for válida ou se as alturas não tiverem o tamanho esperado. |
| `bool valido() const` | Indica se o quadtree foi construído com pelo menos um nível. |
| `int niveles() const` | Retorna a quantidade de níveis de detalhe. |
| `int resolucion() const` | Retorna a resolução do heightmap com a qual foi construído. |
| `float rangoBaseMinimo() const` | Retorna o menor alcance base com o qual os níveis se emendam: a diagonal 3D de um nó do nível 1 (incluindo a altura total do terreno) com uma margem de 5 %. Retorna 1 se a quadtree não for válida. |
| `float rango(int nivel,float rangoBase) const` | Retorna o alcance do nível: o maior entre `rangoBase` e o alcance base mínimo, multiplicado por 2^nivel. |
| `void morph(int nivel,float rangoBase,float & inicio,float & fin) const` | Calcula em `inicio` e `fin` as distâncias do trecho de geomorphing do nível: termina em seu alcance e começa a 66 % entre o alcance do nível anterior e o próprio; o nível mais alto recebe distâncias inalcançáveis. |
| `void seleccionar(const ParametrosSeleccion & parametros,std::vector<NodoSeleccionado> & salida) const` | Esvazia `salida` e a preenche percorrendo a partir dos nós raiz com os nós ou quadrantes a desenhar conforme os parâmetros. Não adiciona nada se o quadtree não for válido. |
| `void cajaNodo(int nivel,int x0,int z0,glm::vec3 & minimo,glm::vec3 & maximo) const` | Calcula a caixa alinhada no espaço local do nó do nível dado que começa na célula (`x0`, `z0`), com a altura mínima e máxima do nó. |
| `static void extraerPlanos(const glm::mat4 & clipDesdeLocal,glm::vec4 planos[6])` | Extrai os seis planos normalizados do frustum em espaço local a partir da matriz projeção vezes vista vezes modelo; um ponto fica dentro se `ax + by + cz + d >= 0`. |
| `int nodosPorLado(int nivel) const` | Retorna a quantidade de nós por lado do nível. |
| `int tamanoNodo(int nivel) const` | Retorna o lado em células de um nó do nível: `kCeldasGrilla` vezes 2^nível. |
| `void calcularHoja(int ix,int iz,const std::vector<std::uint16_t> & alturas)` | Percorre as alturas da folha (`ix`, `iz`) incluindo suas bordas e guarda sua altura mínima e máxima escaladas para unidades do mundo. |
| `void combinar(int nivel,int ix,int iz)` | Calcula os limites de altura do nó do nível informado como o mínimo e o máximo de seus quatro filhos. |
| `void seleccionarNodo(const ParametrosSeleccion & p,float rangoBase,int nivel,int ix,int iz,std::vector<NodoSeleccionado> & salida) const` | Seleciona recursivamente um nó: descarta-o se estiver fora do frustum, adiciona-o inteiro se for folha ou se a câmera não alcançar o intervalo do nível inferior, e caso contrário desce aos filhos alcançados e adiciona como quadrantes do pai os filhos visíveis fora desse intervalo. |
| `bool enFrustum(const ParametrosSeleccion & p,int nivel,int x0,int z0) const` | Indica se a caixa do nó fica pelo menos em parte dentro do frustum testando o vértice mais interior contra cada plano; retorna `true` se o frustum não for usado. |
| `bool tocaEsfera(int nivel,int x0,int z0,const glm::vec3 & centro,float radio) const` | Indica se a caixa do nó tem interseção com a esfera de `centro` e `radio`. |

#### `struct Rendering::Cdlod::QuadtreeTerreno::Limites`

Altura mínima e máxima, em unidades do mundo, de um nó da quadtree.

#### Funções livres e internas

| Função | Descrição |
|---|---|
| `void construirGrilla(std::vector<float> & posiciones,std::vector<unsigned int> & indices)` | Gera a grade comum a todos os nós: (`kCeldasGrilla` + 1)² vértices (x, 0, z) em [0, 1] e seus triângulos com diagonal de (x, z) a (x + 1, z + 1), com os índices agrupados por quadrante. |
| `void rangoCuadrante(int cuadrante,unsigned int & inicio,unsigned int & cantidad)` | Retorna em `inicio` e `cantidad` o intervalo de índices da grade para o quadrante 0 a 3, ou a grade completa para qualquer outro valor. |

### [`Rendering/Terreno/QuadtreeTerreno.cpp`](../../FunshiEngineGL/src/Rendering/Terreno/QuadtreeTerreno.cpp)

#### Funções livres e internas

| Função | Descrição |
|---|---|
| `bool esPotenciaDeDos(int n)` | Indica se `n` é uma potência de dois positiva. |

### [`Rendering/Terreno/TerrenoRenderer.h`](../../FunshiEngineGL/src/Rendering/Terreno/TerrenoRenderer.h)

#### `class Rendering::TerrenoRenderer`

Desenha os componentes `Terreno` com CDLOD. Para cada terreno, mantém na GPU o heightmap R16, a textura em camadas de splatmap RGBA8, a máscara de buracos, os arrays de texturas e normais das camadas e uma tabela de dados de camada, junto com sua quadtree na CPU; atualiza-os apenas quando a revisão correspondente muda e usa a iluminação, sombras e neblina de `MeshRenderer`.

| Função | Descrição |
|---|---|
| `TerrenoRenderer()` | Construtor padrão: sem backend, sem shaders nem terrenos carregados. |
| `~TerrenoRenderer()` | Destrutor: chama `clearCache()` para liberar os recursos de GPU dos terrenos e a malha da grade. |
| `TerrenoRenderer(const TerrenoRenderer &) = delete` | Construtor de cópia excluído: `TerrenoRenderer` não pode ser copiado. |
| `TerrenoRenderer & operator =(const TerrenoRenderer &) = delete` | Operador de atribuição por cópia excluído: `TerrenoRenderer` não pode ser copiado. |
| `void setBackend(Backend::IRenderBackend & backend)` | Define o backend de renderização com o qual as texturas e malhas são criadas e o desenho é feito. |
| `void setGestorShaders(GestorShaders * gestor)` | Define o gerenciador do qual se obtêm os shaders `terreno` e `terreno_profundidad`. |
| `void setTextureManager(TextureManager * manager)` | Define o gerenciador de texturas com o qual as imagens das camadas são carregadas. |
| `void iniciarFrame()` | Incrementa o contador de frames e libera os recursos de GPU dos terrenos que passaram mais de 120 frames sem ser desenhados. Deve ser chamada uma vez por frame antes de desenhar. |
| `bool dibujar(const Terreno & terreno,const float modelo[16],const float view[16],const float projection[16],MeshRenderer & entorno)` | Sincroniza a GPU com o terreno, seleciona os nós CDLOD visíveis a partir da câmera, aplica o ambiente de `MeshRenderer` (luzes por nó, se for o caso), as texturas e o pincel, e desenha cada nó ou quadrante com a grade compartilhada. Retorna `false` se não houver dados, shader ou recursos de GPU. Com instanciamento no backend e sem luzes por nó, os nós consecutivos com a mesma faixa de índices vão num desenho instanciado (`dibujarNodosInstanciados`); senão, um a um. |
| `bool dibujarProfundidad(const Terreno & terreno,const float modelo[16],const glm::mat4 & matrizLuz,const glm::vec3 & camaraMundo,bool esCubo,const glm::vec3 & posicionLuz,float alcance)` | Desenha a profundidade do terreno no mapa de sombra vinculado com o shader `terreno_profundidad`, selecionando os nós com a câmera da vista e o frustum de `matrizLuz`; em cubos de luz pontual escreve distância sobre alcance. Retorna `false` se faltar o shader ou os dados. Com instanciamento no backend agrupa os nós como `dibujar`. |
| `void setPincel(const Terreno * terreno,const glm::vec3 & centroLocal,float radio,const glm::vec3 & color)` | Define o anel do pincel do editor que é desenhado sobre o terreno indicado, com centro em espaço local, raio (0 o oculta) e cor. |
| `std::size_t nodosDibujados() const` | Retorna a quantidade de nós selecionados na última chamada a `dibujar`. |
| `void clearCache()` | Libera os recursos de GPU de todos os terrenos, as imagens de camada em cache, a lista de texturas com falha e a malha da grade. |
| `bool inicializar()` | Obtém o shader `terreno` e cria a malha da grade CDLOD se ainda não existirem. Retorna `false` se faltar o backend ou o gerenciador de shaders ou se o shader não pôde ser obtido, caso que fica registrado e não é tentado novamente. |
| `GpuTerreno * sincronizar(const Terreno & terreno)` | Atualiza a cópia em GPU do terreno conforme suas revisões de alturas, pintura, camadas e buracos, enviando apenas a região modificada quando possível e reconstruindo o quadtree se as alturas completas mudarem. Retorna a entrada de GPU, ou `nullptr` se não houver heightmap ou se o quadtree não pôde ser construído. |
| `void subirRegion(GpuTerreno & gpu,const Terreno & terreno,MapaTerreno mapa,const RegionTerreno & region)` | Envia à GPU apenas o retângulo modificado do mapa indicado: alturas (e atualiza o quadtree), pintura (convertida para a resolução do splatmap com um texel de margem) ou buracos (as células com um vértice na região). |
| `void subirPintura(GpuTerreno & gpu,const Terreno & terreno)` | Envia o splatmap completo para uma textura 2D em camadas RGBA8 com uma camada para cada grupo de quatro canais, recriando-a se a resolução ou a quantidade de grupos mudou. Não faz nada se o tamanho dos dados não for consistente. |
| `void subirPinturaRegion(GpuTerreno & gpu,const Terreno & terreno,int x0,int z0,int x1,int z1)` | Envia a cada camada da textura de splatmap o retângulo de texels [`x0`, `x1`] x [`z0`, `z1`]. |
| `void subirCapas(GpuTerreno & gpu,const Terreno & terreno)` | Recria os arrays de texturas difusas e normais das camadas (sem repetir caminhos, reamostrados para o lado da maior até 2048 e com mipmaps) e a tabela de camadas de 3 linhas RGBA8 com cor, índice de textura, tamanho, índice e intensidade de normal e antitiling. |
| `std::shared_ptr<const Image> imagenCapa(const std::string & ruta)` | Retorna a imagem da textura de camada desse caminho, em cache por caminho. Retorna `nullptr` se o caminho for vazio, se não houver gerenciador de texturas ou se o carregamento falhou (o caminho é marcado como falho e o erro é registrado). |
| `void dibujarNodosInstanciados(ShaderProgram & s,const Cdlod::QuadtreeTerreno & quadtree,const std::vector<Cdlod::NodoSeleccionado> & nodos,float rangoBase)` | Desenha os nós com o programa em uso: divide a sequência por faixa de índices com `agruparTramosIguales` e desenha cada trecho de dois ou mais nós num desenho instanciado, com `uNodo` na coluna 0 e `uMorph` na coluna 1 da matriz de cada cópia; um nó solto vai com os uniforms. As cópias são rasterizadas na ordem de `nodos` e `uInstanciado` fica em 0. |

### [`Rendering/Terreno/TerrenoRendererCapas.cpp`](../../FunshiEngineGL/src/Rendering/Terreno/TerrenoRendererCapas.cpp)

#### Funções livres e internas

| Função | Descrição |
|---|---|
| `std::vector<std::uint8_t> grupo(const funshi::assets::DatosTerrenoAsset & datos,int g,int x0,int z0,int x1,int z1)` | Extrai do splatmap os canais 4g a 4g+3 do retângulo [`x0`, `x1`] x [`z0`, `z1`] como pixels RGBA contíguos. |
| `std::vector<std::uint8_t> remuestrear(const Image & img,int lado)` | Reamostra com interpolação bilinear uma imagem RGBA para `lado` x `lado`, repetindo as bordas em mosaico; se já tiver esse tamanho, copia-a tal como é. |

### [`Rendering/Terreno/TerrenoRendererDetalle.h`](../../FunshiEngineGL/src/Rendering/Terreno/TerrenoRendererDetalle.h)

#### `struct Rendering::TerrenoRenderer::GpuTerreno`

Recursos de GPU de um terreno: texturas de alturas, buracos e tabela de camadas, arrays de splatmap, texturas e normais de camadas, resoluções, revisões enviadas de cada mapa, último frame desenhado e a quadtree CDLOD.

| Função | Descrição |
|---|---|
| `~GpuTerreno()` | Destrutor: destrói no backend as texturas 2D e os arrays de texturas válidos do terreno. |
| `void subir(Backend::Handle & textura,const Backend::Image2D & img)` | Cria a textura 2D com a imagem se o handle for inválido, ou atualiza seu conteúdo se ela já existir. |

#### Funções livres e internas

| Função | Descrição |
|---|---|
| `inline Image2D imagen(int ancho,int alto,const void * pixels,TextureFormat formato,TextureFilter filtro)` | Monta uma descrição `Image2D` com o tamanho, os pixels, o formato e o filtro fornecidos e bordas recortadas (`clampToEdge`). |
| `template<typename T> std::vector<T> recorte(const std::vector<T> & origen,int lado,int componentes,int x0,int z0,int ancho,int alto)` | Copia para um vetor novo o retângulo de `ancho` x `alto` pixels que começa em (`x0`, `z0`) de uma imagem de `lado` pixels por linha e `componentes` valores por pixel. |

## Rendering/Texturas

Contraparte em GPU das imagens do motor. `TextureGL` envia uma `Image` de CPU como textura 2D por meio do backend de renderização injetado e a libera ao ser destruída; o renderer a armazena em cache pela identidade da imagem.

### [`Rendering/Texturas/TextureGL.h`](../../FunshiEngineGL/src/Rendering/Texturas/TextureGL.h)

#### `class TextureGL`

Textura 2D na GPU que possui com RAII um handle opaco de `Rendering::Backend::IRenderBackend`, criado a partir de uma `Image` RGBA8 com filtro, modo de borda e mipmaps configuráveis. Não é copiável, mas é movível; o renderer a mantém em cache pela identidade da imagem.

| Função | Descrição |
|---|---|
| `void destroy()` | Destrói a textura no backend, se existir, invalida o handle e coloca largura e altura em 0. |
| `explicit TextureGL(Rendering::Backend::IRenderBackend & backend)` | Constrói uma textura vazia (não enviada) associada ao backend indicado. |
| `~TextureGL()` | Destrói a textura de GPU se ela tiver sido enviada. |
| `TextureGL(const TextureGL &) = delete` | Construtor de cópia excluído: `TextureGL` não pode ser copiado. |
| `TextureGL & operator =(const TextureGL &) = delete` | Operador de atribuição por cópia excluído: `TextureGL` não pode ser copiado. |
| `TextureGL(TextureGL && other)` | Construtor de movimento: assume o backend, o handle e as dimensões de `other` e o deixa sem textura. |
| `TextureGL & operator =(TextureGL && other)` | Atribuição por movimento: destrói a textura própria, assume o backend, o handle e as dimensões de `other` e o deixa sem textura. |
| `void upload(const Image & image,Rendering::Backend::TextureFilter filter=Rendering::Backend::TextureFilter::Linear,bool clampToEdge=false,bool generateMipmaps=false)` | Substitui a textura atual criando uma nova no backend com os pixels de `image`, o filtro, o modo de borda (`clampToEdge`) e a geração de mipmaps indicados. Não faz nada se a imagem estiver vazia; se o backend falhar, a textura fica sem ser enviada. |
| `bool isUploaded() const` | Retorna `true` se há uma textura válida na GPU. |
| `int getWidth() const` | Retorna a largura da textura enviada, ou 0. |
| `int getHeight() const` | Retorna a altura da textura enviada, ou 0. |
| `void bindUnit(int unit) const` | Vincula a textura na unidade de textura `unit` por meio do backend; não faz nada se ela não tiver sido enviada. |

## Rendering/UI

Renderização dos Canvas de interface nos modos Câmera e Mundo dentro da cena 3D. Converte em CPU os widgets já posicionados em triângulos texturizados sobre um plano, gera um atlas de glifos SDF a partir de uma fonte TTF e desenha a geometria em lotes de GPU que só são reenviados quando ela muda.

### [`Rendering/UI/AtlasFuente.h`](../../FunshiEngineGL/src/Rendering/UI/AtlasFuente.h)

#### `class AtlasFuente`

Atlas de glifos de uma fonte TTF com campo de distância com sinal (SDF), gerado na CPU com um byte por pixel e as medidas de cada glifo. É usado pelo texto dos Canvas nos modos Câmera e Mundo, que fica nítido a qualquer distância; quem desenha envia a imagem à GPU uma única vez.

| Função | Descrição |
|---|---|
| `bool cargar(const std::string & rutaTtf,float tamanoBase=48.0f,int margen=8)` | Lê o arquivo TTF de `rutaTtf` e constrói o atlas com `cargarDesdeMemoria`. Retorna `false` se o arquivo não puder ser lido ou não for uma fonte válida. |
| `bool cargarDesdeMemoria(const std::vector<unsigned char> & ttf,float tamanoBase=48.0f,int margen=8)` | Constrói o atlas a partir dos bytes de uma fonte TTF: gera o SDF de cada código de `codigosDelAtlas` presente na fonte com o tamanho base (mínimo 8) e a margem (mínimo 1), organiza-os em linhas sobre uma imagem de largura fixa e altura potência de dois e calcula as coordenadas de textura. Retorna `false` se os dados forem vazios ou não forem uma fonte. |
| `bool valido() const` | Indica se o atlas tem pixels gerados. |
| `const Glifo * glifo(std::uint32_t codigo) const` | Retorna o glifo do código Unicode indicado ou, se a fonte não o tiver, o de `'?'`; retorna `nullptr` se este também não existir. |
| `float tamanoBase() const` | Retorna a altura de linha em pixels com a qual o atlas foi gerado. |
| `float ascenso() const` | Retorna a distância em pixels desde a parte superior da linha até a linha de base. |
| `int ancho() const` | Retorna a largura em pixels da imagem do atlas. |
| `int alto() const` | Retorna a altura em pixels da imagem do atlas. |
| `const std::vector<unsigned char> & pixeles() const` | Retorna os pixels da imagem do atlas, um byte de distância por pixel. |
| `std::vector<std::uint32_t> codigos() const` | Retorna os códigos Unicode presentes no atlas, ordenados do menor para o maior. |
| `float anchoTexto(const std::string & textoUtf8,float tamano) const` | Retorna a largura em pixels da primeira linha do texto UTF-8 desenhado com o tamanho `tamano`, somando os avanços de seus glifos escalados. |
| `static std::uint32_t siguienteCodigo(const std::string & texto,std::size_t & i)` | Decodifica o próximo código Unicode do texto UTF-8 a partir da posição `i` e avança `i`; retorna U+FFFD diante de um byte inicial inválido, uma sequência truncada ou um byte de continuação incorreto. |

#### `struct AtlasFuente::Glifo`

Medidas de um glifo em pixels do tamanho base: avanço da caneta, caixa relativa à linha de base com o Y para baixo (incluindo a margem do SDF), coordenadas de textura no atlas e se é visível (os espaços não têm pixels).

### [`Rendering/UI/AtlasFuente.cpp`](../../FunshiEngineGL/src/Rendering/UI/AtlasFuente.cpp)

#### `struct AtlasFuente::cargarDesdeMemoria::Mapa`

Estrutura local de `cargarDesdeMemoria` com o SDF gerado de um glifo: código Unicode, tamanho, deslocamentos e ponteiro para os pixels retornados pelo stb_truetype.

#### `struct AtlasFuente::cargarDesdeMemoria::Lugar`

Estrutura local de `cargarDesdeMemoria` com a posição (x, y) em pixels de um glifo dentro da imagem do atlas.

#### Funções livres e internas

| Função | Descrição |
|---|---|
| `std::vector<std::uint32_t> codigosDelAtlas()` | Retorna a lista de códigos Unicode incluídos no atlas: ASCII imprimível (0x20–0x7E), Latin-1 (0xA0–0xFF) e alguns sinais tipográficos (aspas, travessões, reticências, marcador e euro). |

### [`Rendering/UI/CanvasRenderer3D.h`](../../FunshiEngineGL/src/Rendering/UI/CanvasRenderer3D.h)

#### `class Rendering::CanvasRenderer3D`

Renderer dos Canvas nos modos Câmera e Mundo dentro da cena 3D. Envia a geometria de `GeometriaCanvas` a lotes do backend com o formato de partículas, um por trecho, conserva os lotes de cada Canvas entre frames e só os atualiza quando mudam; desenha com mescla alfa e teste de profundidade sem escrever profundidade, usando o shader `ui3d`.

| Função | Descrição |
|---|---|
| `CanvasRenderer3D()` | Construtor padrão. |
| `~CanvasRenderer3D()` | Destrutor: libera todos os recursos de GPU chamando `destruir`. |
| `CanvasRenderer3D(const CanvasRenderer3D &) = delete` | Construtor de cópia excluído: `CanvasRenderer3D` não pode ser copiado. |
| `CanvasRenderer3D & operator =(const CanvasRenderer3D &) = delete` | Operador de atribuição por cópia excluído: `CanvasRenderer3D` não pode ser copiado. |
| `void setBackend(Backend::IRenderBackend & backend)` | Atribui o backend de renderização com o qual os lotes e texturas são criados, atualizados e desenhados. |
| `void setGestorShaders(GestorShaders * gestor)` | Atribui o gerenciador de shaders do qual se obtém o shader `ui3d`. |
| `void setTextureManager(TextureManager * manager)` | Atribui o gerenciador de texturas do qual as imagens dos widgets são carregadas. |
| `const AtlasFuente * atlas()` | Retorna o atlas de texto, que constrói na primeira vez com a fonte Noto Sans do motor; retorna `nullptr` se não encontrou a fonte ou não conseguiu gerá-lo. |
| `void dibujar(const void * clave,const void * vista,const std::vector<GeometriaCanvas::Tramo> & tramos,const float view[16],const float projection[16])` | Desenha os trechos de um Canvas identificado pelo par (`clave`, `vista`): reutiliza ou cria um lote por trecho, reenvia apenas os que mudaram, libera os excedentes e desenha cada trecho com o modo de cor, imagem ou texto, vinculando a textura correspondente. Modifica o estado de mistura e de escrita de profundidade e o restaura ao terminar. |
| `void finFrame()` | Fecha o frame: libera os lotes dos Canvas que estão há mais de `kFramesSinUso` frames sem serem desenhados e incrementa o contador de frames. |
| `void limpiarEscena()` | Libera os lotes de todos os Canvas e esvazia o cache de imagens e a lista de imagens com falha, preservando o shader e o atlas da fonte. |
| `void destruir()` | Libera todos os lotes, o cache de imagens, a textura do atlas e o shader. |
| `bool inicializar()` | Obtém o shader `ui3d` do gerenciador de shaders na primeira vez. Retorna `true` se o shader estiver disponível e `false` se faltar o backend ou o gerenciador, ou se a obtenção falhou, caso em que não tenta novamente. |
| `bool enlazarImagen(const std::string & ruta)` | Carrega a imagem de `ruta` com o gerenciador de texturas, envia-a à GPU na primeira vez (em cache por instância de imagem) e a vincula na unidade 0. Retorna `false` se o caminho estiver vazio, faltarem dependências ou o carregamento falhar; uma imagem com falha não é tentada novamente. |
| `bool enlazarAtlas()` | Cria na primeira vez a textura R8 do atlas de texto no backend e a vincula na unidade 0. Retorna `false` se não houver atlas, não houver backend ou não foi possível criar a textura. |
| `void liberar(Entrada & entrada)` | Destrói no backend os lotes da entrada indicada e esvazia sua lista. |

#### `struct Rendering::CanvasRenderer3D::Lote`

Lote de GPU de um trecho: handle do backend, quantidade de vértices e cópia dos dados enviados, usada para detectar alterações.

#### `struct Rendering::CanvasRenderer3D::Entrada`

Lotes de um Canvas junto com o número do último frame em que foi desenhado.

### [`Rendering/UI/GeometriaCanvas.h`](../../FunshiEngineGL/src/Rendering/UI/GeometriaCanvas.h)

#### `enum GeometriaCanvas::TipoTramo`

Estado de desenho de um trecho de geometria do Canvas: `Color` (cor sólida), `Imagen` (textura de um arquivo) ou `Texto` (atlas de glifos).

#### `struct GeometriaCanvas::Tramo`

Sequência de triângulos de um Canvas desenhados em sequência com o mesmo estado: tipo de trecho, caminho da imagem (somente para `Imagen`) e vértices de 9 floats (posição, coordenadas de textura e cor RGBA).

| Função | Descrição |
|---|---|
| `std::size_t cantidadVertices() const` | Retorna a quantidade de vértices do trecho (floats divididos por 9). |

#### Funções livres e internas

| Função | Descrição |
|---|---|
| `std::vector<Tramo> construir(const LienzoUI & lienzo,const SistemaUI * sistema,const PlanoCanvas & plano,const AtlasFuente * atlas)` | Constrói os trechos de geometria da tela, que já tem seu layout calculado, sobre o plano informado: painéis como retângulos, imagens, rótulos e botões com a cor segundo o estado do mouse fornecido por `sistema` (pode ser nulo). Sem atlas válido não gera texto; retorna uma lista vazia se o plano não for válido. |
| `std::vector<std::string> lineas(const std::string & texto,float tamano,float anchoMaximo,const AtlasFuente & atlas)` | Divide o texto em linhas pelas quebras de linha e, se `anchoMaximo` for positivo, ajusta cada parágrafo palavra por palavra para não ultrapassar essa largura; uma palavra mais longa que a largura fica sozinha em sua linha. |

### [`Rendering/UI/GeometriaCanvas.cpp`](../../FunshiEngineGL/src/Rendering/UI/GeometriaCanvas.cpp)

#### `class GeometriaCanvas::(anônimo)::Constructor`

Acumulador interno de trechos de geometria: adiciona quads ao último trecho se tiver o mesmo tipo e textura, ou abre um novo, projetando as coordenadas em pixels do Canvas sobre seu plano.

| Função | Descrição |
|---|---|
| `explicit Constructor(const PlanoCanvas & plano)` | Construtor: guarda uma referência ao plano do Canvas sobre o qual os quads são projetados. |
| `void tramo(TipoTramo tipo,const std::string & ruta=std::string ())` | Abre um trecho novo com o tipo e o caminho de textura indicados, a menos que o último trecho já tenha o mesmo tipo e o mesmo caminho. |
| `void quad(float x0,float y0,float x1,float y1,float u0,float v0,float u1,float v1,const ColorUI & c)` | Adiciona ao trecho atual os dois triângulos do retângulo (`x0`, `y0`)–(`x1`, `y1`) em pixels do Canvas, projetado sobre o plano, com as coordenadas de textura fornecidas e a cor `c`. Ignora retângulos vazios ou cores totalmente transparentes. |
| `std::vector<Tramo> tomar()` | Remove os trechos sem vértices e retorna a lista de trechos acumulada, movendo-a para fora do construtor. |
| `void vertice(const glm::vec3 & p,float u,float v,const ColorUI & c)` | Adiciona ao trecho atual um vértice de 9 floats: posição, coordenadas de textura e cor RGBA. |

#### Funções livres e internas

| Função | Descrição |
|---|---|
| `ColorUI multiplicarAlfa(ColorUI c)` | Retorna uma cópia da cor com seus quatro componentes RGBA recortados para [0, 1]. |
| `void texto(Constructor & c,const AtlasFuente & atlas,const WidgetUI & w,const RectUI & r,bool esBoton)` | Gera os quads de texto de um widget sobre o atlas: divide o texto em linhas com ajuste opcional à largura, alinha o bloco no retângulo conforme o tipo (botão ou rótulo), o alinhamento horizontal e a centralização vertical, e adiciona um quad por glifo visível em um trecho de texto. |
| `void imagen(Constructor & c,const std::string & ruta,const RectUI & r,const ColorUI & color)` | Adiciona, em um trecho de imagem com o caminho indicado, um quad que cobre o retângulo com as coordenadas de textura invertidas na vertical e a cor fornecida. |
| `void rectangulo(Constructor & c,const RectUI & r,const ColorUI & color)` | Adiciona, em um trecho de cor sólida, um quad que cobre o retângulo com a cor fornecida. |
