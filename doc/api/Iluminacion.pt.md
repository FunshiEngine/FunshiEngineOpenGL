# Referência da API — Iluminacion

[Español](Iluminacion.md) · [English](Iluminacion.en.md) · **Português** · [Русский](Iluminacion.ru.md) · [Deutsch](Iluminacion.de.md) · [日本語](Iluminacion.ja.md)

Cálculo de iluminação em CPU. `LightSystem` extrai os dados das luzes da cena, `SeleccionLuces` escolhe as que afetam cada desenho e `MatrizLuz` constrói as matrizes de vista e projeção dos mapas de sombras direcionais, spot e de cubo.

Cada arquivo de `FunshiEngineGL/src/` aparece com suas classes, structs, uniões e enums; abaixo de cada tipo, uma tabela com todas as suas funções membro. As funções que não pertencem a um tipo (livres, de um namespace ou internas do arquivo) são listadas no final de cada arquivo.

## [`Iluminacion/LightSystem.h`](../../FunshiEngineGL/src/Iluminacion/LightSystem.h)

### `struct LightData`

Descrição na CPU de uma luz da cena pronta para ser enviada como uniforms do shader: tipo (0 direcional, 1 pontual, 2 spot), posição no mundo (direção nas direcionais), direção, cores ambiente, difusa e especular, coeficientes de atenuação constante, linear e quadrático, e ângulo de corte do spot em graus.

### `class LightSystem`

Subsistema de iluminação na CPU, sem estado de OpenGL: percorre os objetos da cena, obtém seus componentes `Light` ativos e exporta um `LightData` por luz para o renderer. Guarda a luz ambiente global e define `kMaxLights` (16), o máximo de luzes por desenho.

| Função | Descrição |
|---|---|
| `LightSystem()` | Construtor padrão: ambiente global cinza tênue (0.15, 0.15, 0.15, 1). |
| `~LightSystem() = default` | Destrutor padrão. |
| `void setGlobalAmbient(float r,float g,float b)` | Define a cor da luz ambiente global com alfa 1. |
| `const float * getGlobalAmbient() const` | Retorna um ponteiro para os quatro componentes RGBA da luz ambiente global. |
| `void collectLights(ListaDE<GameObject * > * objects,std::vector<LightData> & luces,std::vector<GameObject * > * duenos=nullptr) const` | Esvazia `luces` e a preenche, na ordem da lista, com os dados de cada objeto ativo na hierarquia que tenha `Light`, sem limite de quantidade. Se receber `duenos`, preenche-o em paralelo com o objeto de cada luz. |
| `void collectLights(SceneRegistry & registro,std::vector<LightData> & luces,std::vector<GameObject * > * duenos=nullptr) const` | Igual à versão com lista, sobre os objetos da cena do registro: percorre sua vista de `Light` (só os objetos com luz, na ordem da vista linear) em vez de todos os objetos. |

## [`Iluminacion/LightSystem.cpp`](../../FunshiEngineGL/src/Iluminacion/LightSystem.cpp)

### Funções livres e internas

| Função | Descrição |
|---|---|
| `void rotarAdelante(float anguloGrados,const float * eje,float out[3])` | Gira o vetor para frente (0, 0, -1) pelo ângulo em graus em torno do eixo dado (fórmula de Rodrigues) e escreve o resultado em `out`; se o ângulo for 0 ou o eixo for quase nulo, deixa (0, 0, -1). |
| `void extraerDatosLuz(Light * light,Transform * transform,LightData & out)` | Preenche um `LightData` com o tipo, as cores ambiente, difusa e especular, a atenuação e o ângulo de corte do componente `Light`, a posição do transform global e, exceto em luzes pontuais, a direção para a frente rotacionada; nas direcionais a posição guarda a direção. |
| `void recogerLuces(ListaDE<GameObject * > * objetos,SceneRegistry * registro,std::vector<LightData> & luces,std::vector<GameObject * > * duenos)` | Esvazia `luces` (e `duenos`) e recolhe as luzes dos objetos ativos com `Light` na ordem de `objetos`, pela vista de luzes se `registro` é seu dono; é compartilhada pelas duas sobrecargas de `collectLights`. |

## [`Iluminacion/MatrizLuz.h`](../../FunshiEngineGL/src/Iluminacion/MatrizLuz.h)

### `struct FocoLuz`

Parâmetros do frustum ortográfico a partir do qual uma luz projeta o shadow map: posição, direção unitária, meio-lado (`radio`) e planos próximo e distante.

### Funções livres e internas

| Função | Descrição |
|---|---|
| `glm::mat4 vistaLuz(const glm::vec3 & posicion,const glm::vec3 & direccion)` | Retorna a matriz de vista que olha a partir de `posicion` na `direccion` normalizada (para baixo se for nula), com um vetor para cima que evita a degeneração em direções verticais. |
| `glm::mat4 proyeccionLuz(float radio,float cerca,float lejos)` | Retorna a projeção ortográfica de uma caixa de lado `2*radio` entre os planos próximo e distante, forçando um raio mínimo de 0.001 e um plano distante à frente do próximo. |
| `glm::mat4 matrizLuz(const FocoLuz & foco)` | Retorna a matriz completa do holofote: projeção ortográfica vezes visão da luz. |
| `FocoLuz focoPosicional(const glm::vec3 & posicion,const glm::vec3 & direccion,float radio,float alcance)` | Retorna um `FocoLuz` situado na posição da luz com a direção e o raio informados, plano próximo 0.05 e plano distante igual a `alcance`. |
| `FocoLuz focoDireccional(const glm::vec3 & centro,const glm::vec3 & direccion,float radio,float alcance)` | Retorna um `FocoLuz` para uma luz direcional: normaliza a direção, coloca a posição `alcance` unidades atrás do centro e usa planos de 0.05 a `2*alcance`. |
| `glm::mat4 matrizDireccionalEstable(const glm::vec3 & centro,const glm::vec3 & direccion,float radio,float alcance,int resolucion)` | Retorna a matriz de uma luz direcional cujo centro é arredondado, no espaço da luz, para a grade de texels do mapa de `resolucion`, para que a sombra só se desloque em texels inteiros; com resolução não positiva, não arredonda. |
| `glm::mat4 matrizDireccionalEnvolvente(const glm::vec3 & centro,const glm::vec3 & direccion,float radio,int resolucion,float profMin,float profMax)` | Retorna a matriz de uma luz direcional que abrange uma caixa de lado `2*radio` ao redor do centro alinhado à grade de texels e uma profundidade de `profMin` a `profMax` ao longo da direção, com uma margem; se o intervalo não for válido, usa ±`radio`. |
| `bool cajaFueraDelVolumen(const glm::mat4 & matriz,const glm::vec3 & minimo,const glm::vec3 & maximo)` | Retorna `true` se os oito cantos da caixa do mundo ficarem, em coordenadas de recorte da matriz, do lado externo de um mesmo plano do volume. Pode considerar dentro uma caixa que não toca o volume, mas nunca o contrário. |
| `glm::vec3 centroSombraDireccional(const glm::vec3 & posicionCamara,const glm::vec3 & frenteCamara,float alturaPlano,float radio)` | Retorna o centro da sombra direcional: o ponto onde a direção de visão da câmera corta o plano horizontal em `alturaPlano` se ela olhar para baixo e estiver a no máximo 20 raios, ou o ponto a meio raio à frente da câmera caso contrário. |
| `float campoSpotGrados(float anguloCorteGrados)` | Retorna o campo de visão em graus da perspectiva de um spot: o dobro do ângulo de corte mais 4 graus, limitado entre 2 e 170. |
| `glm::mat4 matrizLuzSpot(const glm::vec3 & posicion,const glm::vec3 & direccion,float anguloCorteGrados,float alcance)` | Retorna a matriz de uma luz spot: perspectiva quadrada com o campo de `campoSpotGrados` e planos de `planoCercanoLuz(alcance)` a `alcance`, vezes a visão da luz. |
| `float planoCercanoLuz(float alcance)` | Retorna o plano próximo das projeções em perspectiva das luzes: 0.2 % do alcance, com um mínimo de 0.05. |
| `void matricesCaraCubo(const glm::vec3 & posicion,float alcance,glm::mat4 salida[kCarasCuboLuz])` | Escreve em `salida` as seis matrizes (perspectiva de 90 graus por visão) de uma luz pontual, uma por face do cubemap, na ordem e com os vetores para cima da convenção do OpenGL (+X, -X, +Y, -Y, +Z, -Z). |

## [`Iluminacion/MatrizLuz.cpp`](../../FunshiEngineGL/src/Iluminacion/MatrizLuz.cpp)

### Funções livres e internas

| Função | Descrição |
|---|---|
| `glm::vec3 auxiliarVista(const glm::vec3 & direccion)` | Retorna o vetor auxiliar para cima para a vista da luz: (0, 0, 1) se a direção for quase vertical e (0, 1, 0) nos demais casos. |
| `glm::vec3 direccionUnitaria(const glm::vec3 & direccion)` | Retorna a direção normalizada, ou (0, -1, 0) se seu comprimento for quase zero. |

## [`Iluminacion/SeleccionLuces.h`](../../FunshiEngineGL/src/Iluminacion/SeleccionLuces.h)

### Funções livres e internas

| Função | Descrição |
|---|---|
| `float intensidadA(const LightData & luz,float distancia)` | Retorna a intensidade (o maior componente difuso ou especular) que a luz contribui à distância fornecida, dividida pela atenuação constante, linear e quadrática; nas direcionais não depende da distância. |
| `int seleccionar(const LightData * luces,int cantidad,const float centro[3],float radio,int salida[LightSystem::kMaxLights])` | Escolhe até `LightSystem::kMaxLights` luzes para um desenho com esfera (centro, raio): primeiro as direcionais com intensidade suficiente e depois as pontuais e spot que contribuem com pelo menos `kUmbralLuz` na borda da esfera (e a tocam com seu cone), as mais intensas primeiro. Escreve os índices ordenados em `salida` e retorna a quantidade. |

## [`Iluminacion/SeleccionLuces.cpp`](../../FunshiEngineGL/src/Iluminacion/SeleccionLuces.cpp)

### `struct SeleccionLuces::seleccionar::Candidata`

Luz pontual ou spot candidata para um desenho: sua intensidade no ponto mais próximo da esfera e seu índice no array de luzes.

### Funções livres e internas

| Função | Descrição |
|---|---|
| `float maximo3(const float v[3])` | Retorna o maior dos três componentes do vetor. |
| `bool fueraDelCono(const LightData & luz,const float centro[3],float radio)` | Retorna `true` se a esfera (centro, raio) ficar inteiramente fora do cone do spot, ou seja, se o ângulo entre o eixo e o centro exceder a abertura mais o ângulo ocupado pela esfera; com abertura de 90 graus ou mais, ou se a luz estiver dentro da esfera, retorna `false`. |
