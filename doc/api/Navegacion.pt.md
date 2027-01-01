# Referência da API — Navegacion

[Español](Navegacion.md) · [English](Navegacion.en.md) · **Português** · [Русский](Navegacion.ru.md) · [Deutsch](Navegacion.de.md) · [日本語](Navegacion.ja.md)

Navegação de agentes sobre uma grade 2.5D. Pré-calcula a grade consultando o motor de física com raios, marca células livres, bloqueadas ou de porta com sua altura de chão, e calcula caminhos com A* em oito direções com suavização por linha de visão.

Cada arquivo de `FunshiEngineGL/src/` aparece com suas classes, structs, uniões e enums; abaixo de cada tipo, uma tabela com todas as suas funções membro. As funções que não pertencem a um tipo (livres, de um namespace ou internas do arquivo) são listadas no final de cada arquivo.

## [`Navegacion/NavGrid2D.h`](../../FunshiEngineGL/src/Navegacion/NavGrid2D.h)

### `class NavGrid2D`

Grade de navegação 2.5D sobre o plano XZ: cada célula guarda seu estado (bloqueada, livre ou porta), a altura do chão e um custo extra que penaliza portas e bordas junto a paredes. É gerada (bake) a partir de raios do `PhysicsEngine` ou configurada manualmente, e calcula caminhos com A* e suavização por linha de visão.

| Função | Descrição |
|---|---|
| `void limpiar()` | Esvazia a grade deixando largura e altura em 0 e liberando células, alturas e custos. |
| `bool valida() const` | Retorna `true` se a grade tiver dimensões positivas e células carregadas. |
| `bool hornear(PhysicsEngine & fisica,float minX,float minZ,float maxX,float maxZ,float tamCelda=0.65f,float radioAgente=0.40f,float alturaReferencia=0.0f)` | Constrói a grade sobre o retângulo indicado (tamanho de célula limitado a [0,25, 4] e até 256x256 células): para cada célula lança um raio vertical para encontrar a altura do solo e raios horizontais em cruz em duas alturas, separados por `radioAgente`, para marcá-la como bloqueada ou porta, ignorando agentes dinâmicos. Retorna `false` se os limites não forem finitos ou não formarem um retângulo válido. |
| `void configurarManual(float minX,float minZ,float tamCelda,int ancho,int alto,const std::vector<std::uint8_t> & estados,float altura=0.0f)` | Constrói a grade com os estados de célula informados, todos na mesma altura, e calcula os custos de borda. Deixa a grade vazia se as dimensões ou o tamanho de célula não forem válidos ou faltarem estados. |
| `int buscarCamino(float ax,float ay,float az,float bx,float by,float bz,std::vector<std::array<float,3>> & outPuntos,int maxPuntos=64) const` | Calcula um caminho entre dois pontos do mundo com A* em oito direções, sem cortar cantos nem subir desníveis maiores que 1,15 m por célula; se não alcançar a meta, usa a célula mais próxima dela. Suaviza a rota por linha de visão e escreve até `maxPuntos` pontos em `outPuntos` sem incluir o de partida; retorna a quantidade escrita, 0 se não houver caminho. Reutiliza entre consultas os vetores de trabalho da instância. |
| `int ancho() const` | Retorna a quantidade de células em X. |
| `int alto() const` | Retorna a quantidade de células em Z. |
| `float tamCelda() const` | Retorna o tamanho da célula em unidades do mundo. |
| `std::uint8_t estadoCelda(int gx,int gz) const` | Retorna o estado da célula `(gx, gz)`, ou `Bloqueada` se estiver fora da grade. |
| `bool enRango(int gx,int gz) const` | Retorna `true` se as coordenadas de célula estiverem dentro da grade. |
| `int idx(int gx,int gz) const` | Retorna o índice linear da célula nos vetores internos, `gz * ancho + gx`. |
| `bool esTransitable(int gx,int gz) const` | Retorna `true` se a célula estiver dentro da grade e não estiver bloqueada. |
| `void mundoAGrid(float wx,float wz,int & gx,int & gz) const` | Converte uma posição do mundo em coordenadas de célula, limitadas às bordas da grade. |
| `void gridAMundo(int gx,int gz,float & wx,float & wy,float & wz) const` | Retorna o centro da célula em coordenadas do mundo, com a altura do solo registrada para essa célula (0 fora do intervalo). |
| `bool celdaLibreMasCercana(int & gx,int & gz,int radioMax=6) const` | Se a célula não for transitável, procura em anéis crescentes até `radioMax` a célula transitável mais próxima e atualiza `gx` e `gz`. Retorna `false` se não encontrar nenhuma. |
| `bool lineaLibreEnGrid(int x0,int z0,int x1,int z1) const` | Percorre com o algoritmo de Bresenham a linha entre duas células e retorna `true` se todas forem transitáveis, rejeitando passos diagonais que roçam células bloqueadas. |
| `void calcularCostesBorde()` | Calcula o custo extra de cada célula transitável: 1,55 para portas e um fator adicional de 1,25 se alguma de suas oito vizinhas não for transitável. |

### `enum NavGrid2D::EstadoCelda`

Estado de uma célula da grade: `Bloqueada`, `Libre` ou `Puerta` (transitável com custo extra).

### `struct NavGrid2D::NodoAbierto`

Nó da lista aberta do A* em `buscarCamino`: custo estimado total `f` e índice da célula. A lista é um vetor da instância mantido como heap com `std::greater`.

| Função | Descrição |
|---|---|
| `bool operator >(const NodoAbierto & o) const` | Compara dois nós por seu custo `f`; é usado para que o heap entregue primeiro o de menor custo. |

## [`Navegacion/NavGrid2D.cpp`](../../FunshiEngineGL/src/Navegacion/NavGrid2D.cpp)

### Funções livres e internas

| Função | Descrição |
|---|---|
| `bool esObjetoDinamicoIgnorable(const Collider * col)` | Retorna `true` se o collider pertencer a um objeto cujo rótulo corresponda a um agente dinâmico (`Enemigo`, `EnemigoMuerto`, `Jugador`, `Player`, `Fauna` ou `ZonaComunicacion`), que o bake ignora como obstáculo. |
| `bool esObjetoPuerta(const Collider * col)` | Retorna `true` se o collider pertencer a um objeto com rótulo `Puerta`. |
