# Referência da API — Particulas

[Español](Particulas.md) · [English](Particulas.en.md) · **Português** · [Русский](Particulas.ru.md) · [Deutsch](Particulas.de.md) · [日本語](Particulas.ja.md)

Sistema de partículas em CPU, sem dependências do OpenGL: parâmetros de emissão, estado de cada partícula, simulação com orçamento limitado e geração da geometria de quadriláteros para o renderer. Inclui os perfis de efeito, com curvas de tamanho e cor, atlas de quadros e sua leitura e escrita em JSON.

Cada arquivo de `FunshiEngineGL/src/` aparece com suas classes, structs, uniões e enums; abaixo de cada tipo, uma tabela com todas as suas funções membro. As funções que não pertencem a um tipo (livres, de um namespace ou internas do arquivo) são listadas no final de cada arquivo.

## [`Particulas/ParametrosEmisor.h`](../../FunshiEngineGL/src/Particulas/ParametrosEmisor.h)

### `struct ParametrosEmisor`

Parâmetros editáveis de um emissor de partículas: quantidade por segundo, intervalos de vida, velocidade e tamanho, cor inicial, direção e abertura do cone de emissão, gravidade, atrito e rotação inicial com sua velocidade. `SistemaParticulas` os lê ao emitir e copia para cada partícula os que ela precisa.

## [`Particulas/Particula.h`](../../FunshiEngineGL/src/Particulas/Particula.h)

### `struct Particula`

Estado de uma partícula viva: posição, velocidade, gravidade, cor, vida restante e total, tamanho base e efetivo, atrito, rotação e sua velocidade, índice de seu perfil de efeito na tabela do `SistemaParticulas` (`indicePerfil`), id do caminho de textura opcional que substitui a do perfil (`idTexturaOverride`) e quadro inicial do atlas; `kSinIndice` indica que não tem perfil ou caminho. É simulada por `SistemaParticulas` e desenhada pelo renderer.

| Função | Descrição |
|---|---|
| `bool viva() const` | Retorna `true` se ainda restar vida à partícula. |
| `float fraccionVida() const` | Retorna a fração de vida transcorrida, de 0 ao nascer a 1 ao morrer; retorna 1 se a vida máxima não for positiva. |

## [`Particulas/ParticulasBuilder.h`](../../FunshiEngineGL/src/Particulas/ParticulasBuilder.h)

### `class ParticulasBuilder`

Gerador na CPU da geometria das partículas: expande cada partícula em um quadrilátero de dois triângulos (6 vértices sem índices) com tamanho e rotação aplicados, cada vértice com posição, UV e cor RGBA em 9 floats. Expõe o stride e os deslocamentos de atributos para configurar o VAO.

| Função | Descrição |
|---|---|
| `static std::size_t stride()` | Retorna o tamanho em bytes de um vértice (9 floats). |
| `static std::size_t offsetPosicion()` | Retorna o deslocamento em bytes da posição dentro do vértice (0). |
| `static std::size_t offsetUv()` | Retorna o deslocamento em bytes das coordenadas UV dentro do vértice (3 floats). |
| `static std::size_t offsetColor()` | Retorna o deslocamento em bytes da cor dentro do vértice (5 floats). |
| `void limpiar()` | Descarta os vértices acumulados preservando a capacidade reservada e coloca em 0 a contagem de partículas. |
| `void agregarParticula(const Particula & particula,const float uv[4])` | Adiciona o quadrilátero da partícula expandido no plano XY com a região de textura `uv` (u0, v0, u1, v1). |
| `void agregarParticula(const Particula & particula,const float uv[4],const float cameraRight[3],const float cameraUp[3])` | Adiciona o quadrilátero da partícula orientado para a câmera: expande e rotaciona cada canto sobre os eixos `cameraRight` e `cameraUp` (XY se forem nulos), atribui as UV dentro da região `uv` e a cor da partícula. |
| `bool vacio() const` | Retorna `true` se não houver vértices acumulados. |
| `std::size_t cantidadVertices() const` | Retorna a quantidade de vértices acumulados. |
| `std::size_t cantidadParticulas() const` | Retorna a quantidade de partículas adicionadas. |
| `const float * vertices() const` | Retorna um ponteiro para os vértices acumulados, ou `nullptr` se não houver nenhum. |
| `std::size_t bytes() const` | Retorna o tamanho em bytes dos vértices acumulados. |

## [`Particulas/Perfil/EscritorPerfil.h`](../../FunshiEngineGL/src/Particulas/Perfil/EscritorPerfil.h)

### Funções livres e internas

| Função | Descrição |
|---|---|
| `bool guardarPerfilAJson(const std::string & rutaAbsoluta,const PerfilParticula & perfil,std::string & error)` | Valida o perfil (vida mínima positiva, mínimos não maiores que os máximos, atrito não negativo) e o escreve como JSON em `rutaAbsoluta`, criando a pasta se necessário; só escreve os campos opcionais com conteúdo e converte as rotações para graus. Retorna `false` e descreve o motivo em `error` se a validação ou a escrita falharem. |

## [`Particulas/Perfil/LectorPerfil.h`](../../FunshiEngineGL/src/Particulas/Perfil/LectorPerfil.h)

### Funções livres e internas

| Função | Descrição |
|---|---|
| `bool cargarPerfilDesdeJson(const std::string & rutaAbsoluta,PerfilParticula & out,std::string & error)` | Carrega um perfil de efeito a partir de um arquivo JSON, validando tipos e faixas de cada campo (vida, velocidade, aceleração, atrito, curvas de tamanho e cor, mistura, rotações em graus, atlas de 1 a 64 quadros por lado, modo de atlas e quadros por segundo). Só escreve em `out` se o arquivo inteiro for válido; caso contrário, retorna `false` com o motivo em `error`. |

## [`Particulas/Perfil/LectorPerfil.cpp`](../../FunshiEngineGL/src/Particulas/Perfil/LectorPerfil.cpp)

### Funções livres e internas

| Função | Descrição |
|---|---|
| `bool leerNumeros(const nlohmann::json & objeto,const char * campo,std::size_t cantidad,std::vector<float> & salida,std::string & error)` | Lê do objeto JSON o campo `campo` como um array JSON de exatamente `cantidad` números em `salida`. Retorna `true` se o campo não existir, e `false` com o motivo em `error` se ele não tiver a forma esperada. |

## [`Particulas/Perfil/PerfilParticula.h`](../../FunshiEngineGL/src/Particulas/Perfil/PerfilParticula.h)

### `struct PerfilParticula`

Perfil de efeito de partícula: textura, intervalos de vida e velocidade, aceleração, atrito, curvas de multiplicador de tamanho e de cor RGBA por fração de vida, mescla aditiva ou alfa, intervalos de giro aleatório e atlas de quadros com seu modo de seleção. É compartilhado entre o emissor e suas partículas.

| Função | Descrição |
|---|---|
| `int cuadros() const` | Retorna a quantidade de quadros do atlas (colunas vezes linhas). |
| `int cuadroEn(float fraccion,float edad,int cuadroInicial) const` | Retorna o quadro do atlas para uma partícula de acordo com o modo: proporcional a `fraccion` em `Vida`, `cuadroInicial` em `Azar`, ou `cuadroInicial` mais `edad` vezes `cuadrosPorSegundo` com módulo em `Bucle`. Retorna 0 se o atlas tiver um único quadro. |
| `void regionCuadro(int cuadro,float uv[4]) const` | Escreve em `uv` a região (u0, v0, u1, v1) do quadro dentro da textura, percorrendo o atlas por linhas a partir do canto superior esquerdo e com v crescente para cima. |
| `bool tieneCurvas() const` | Retorna `true` se o perfil tiver curva de tamanhos ou de cores. |
| `float multiplicadorTamano(float f) const` | Retorna o multiplicador de tamanho na fração de vida `f`, interpolado linearmente entre os pontos da curva; retorna 1 se não houver curva. |
| `void colorEn(float f,float salida[4]) const` | Escreve em `salida` a cor RGBA na fração de vida `f`, interpolada linearmente entre os pontos da curva; sem curva escreve branco opaco. |

### `enum PerfilParticula::ModoAtlas`

Forma como cada partícula escolhe o quadro do atlas: `Vida` (percorre todos os quadros ao longo da vida), `Azar` (um fixo escolhido ao nascer) ou `Bucle` (começa em um aleatório e avança a `cuadrosPorSegundo`).

## [`Particulas/SistemaParticulas.h`](../../FunshiEngineGL/src/Particulas/SistemaParticulas.h)

### `class SistemaParticulas`

Simulação de partículas na CPU com orçamento limitado de partículas vivas: emite partículas a partir de um ponto com parâmetros de emissor e perfil opcional, integra atrito, gravidade e rotação, aplica as curvas do perfil e remove as mortas. Quando o orçamento se esgota, descarta a mais antiga; usa um `std::mt19937` com semente configurável para resultados reproduzíveis. Guarda uma tabela de perfis e outra de caminhos de textura próprios, com uma entrada por perfil ou caminho distinto com partículas vivas e a contagem de partículas que a usam: a entrada conserva o perfil enquanto restar uma partícula sua, mesmo que o emissor desapareça, e o solta quando a última morre.

| Função | Descrição |
|---|---|
| `explicit SistemaParticulas(std::size_t presupuesto=kPresupuestoPorDefecto)` | Cria o sistema vazio com o orçamento indicado (4000 por padrão) e o gerador aleatório com semente 12345. |
| `void emitir(const ParametrosEmisor & parametros,const float origen[3],const std::shared_ptr<const PerfilParticula> & perfil=nullptr,const std::string & texturaOverride=std::string ())` | Cria uma partícula em `origen` com vida, tamanho, velocidade e direção aleatórias dentro dos intervalos e do cone do emissor; se houver perfil, aplica o primeiro ponto de suas curvas e soma giro e quadro de atlas aleatórios. Se o orçamento estiver cheio, descarta a mais antiga; não faz nada se o orçamento for 0. O perfil e o caminho são registrados uma vez nas tabelas e a partícula guarda seus índices. |
| `void actualizar(float deltaTime)` | Avança a simulação `deltaTime` segundos: desconta vida, aplica atrito e gravidade, integra posição e rotação, atualiza tamanho e cor conforme o perfil e remove as partículas mortas. Não faz nada se `deltaTime` não for positivo. As que morrem soltam seu perfil e seu caminho. |
| `void limpiar()` | Remove todas as partículas. Também esvazia as tabelas de perfis e caminhos. |
| `const std::deque<Particula> & particulas() const` | Retorna a coleção de partículas vivas, da mais antiga para a mais nova. |
| `std::size_t cantidad() const` | Retorna a quantidade de partículas vivas. |
| `const PerfilParticula * perfil(std::uint32_t indice) const` | Retorna o perfil de uma partícula a partir de seu `indicePerfil`, ou `nullptr` se não tiver. |
| `const std::string & texturaOverride(std::uint32_t id) const` | Retorna o caminho de textura própria de uma partícula a partir de seu `idTexturaOverride`, ou uma cadeia vazia se não tiver. |
| `std::size_t perfilesEnUso() const` | Retorna a quantidade de perfis distintos com partículas vivas. |
| `std::size_t rutasEnUso() const` | Retorna a quantidade de caminhos de textura próprios distintos com partículas vivas. |
| `std::size_t presupuesto() const` | Retorna o orçamento máximo de partículas vivas. |
| `void fijarPresupuesto(std::size_t nuevo)` | Muda o orçamento e descarta as partículas mais antigas até não excedê-lo. As descartadas soltam seu perfil e seu caminho. |
| `void fijarSemilla(std::uint32_t semilla)` | Reinicia o gerador aleatório com a semente indicada. |
| `float uniforme(float minimo,float maximo)` | Retorna um número aleatório em [`minimo`, `maximo`) dividindo a saída do gerador pelo seu máximo mais um; retorna `minimo` sem consumir o gerador se o intervalo estiver vazio. |
| `void direccionAleatoria(const float direccion[3],float dispersion,float salida[3])` | Escreve em `salida` uma direção aleatória dentro do cone em torno de `direccion`, com abertura máxima de 90 graus vezes `dispersion` e distribuição uniforme em área; se `direccion` for nula, escolhe um ponto aleatório da esfera unitária. |
| `std::uint32_t registrarPerfil(const std::shared_ptr<const PerfilParticula> & perfil)` | Retorna a entrada do perfil na tabela e soma-lhe um uso: a do último perfil registrado, a de uma entrada em uso com esse perfil ou uma livre ou nova. Retorna `kSinIndice` sem perfil. |
| `std::uint32_t registrarRuta(const std::string & ruta)` | Igual a `registrarPerfil` para um caminho de textura próprio; retorna `kSinIndice` com um caminho vazio. |
| `void soltar(const Particula & particula)` | Desconta o uso do perfil e do caminho de uma partícula que sai; a entrada que fica sem usos solta o perfil ou esvazia o caminho e fica livre. |

### `struct SistemaParticulas::EntradaPerfil`

Entrada da tabela de perfis: o perfil compartilhado e a quantidade de partículas vivas que o usam.

### `struct SistemaParticulas::EntradaRuta`

Entrada da tabela de caminhos de textura próprios: o caminho e a quantidade de partículas vivas que o usam.

## [`Particulas/SistemaParticulas.cpp`](../../FunshiEngineGL/src/Particulas/SistemaParticulas.cpp)

### Funções livres e internas

| Função | Descrição |
|---|---|
| `void productoVectorial(const float a[3],const float b[3],float salida[3])` | Calcula o produto vetorial de `a` e `b` e o escreve em `salida`. |
| `float norma(const float v[3])` | Retorna a norma euclidiana do vetor de três componentes. |
| `void normalizar(float v[3])` | Normaliza o vetor no próprio lugar; se sua norma for quase zero, deixa-o sem alterações. |
