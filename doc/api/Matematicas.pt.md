# Referência da API — Matematicas

[Español](Matematicas.md) · [English](Matematicas.en.md) · **Português** · [Русский](Matematicas.ru.md) · [Deutsch](Matematicas.de.md) · [日本語](Matematicas.ja.md)

Tipos matemáticos básicos do motor. `vec3` e `vec2` são vetores de `float` definidos integralmente no cabeçalho para que os scripts C++ compilados como bibliotecas separadas possam usá-los sem depender de símbolos do motor.

Cada arquivo de `FunshiEngineGL/src/` aparece com suas classes, structs, uniões e enums; abaixo de cada tipo, uma tabela com todas as suas funções membro. As funções que não pertencem a um tipo (livres, de um namespace ou internas do arquivo) são listadas no final de cada arquivo.

## [`Matematicas/StructVec3.h`](../../FunshiEngineGL/src/Matematicas/StructVec3.h)

### `struct vec3`

Vetor de três componentes `float` (`x`, `y`, `z`) com soma, subtração, escala, magnitude, normalização, distância, produto vetorial e produto escalar. É definido por completo no cabeçalho para que os scripts C++ carregados dinamicamente o usem; é empregado por `Mesh` e outros tipos de geometria.

| Função | Descrição |
|---|---|
| `vec3()` | Constrói o vetor nulo (0, 0, 0). |
| `vec3(float x_,float y_,float z_)` | Constrói o vetor com as componentes indicadas. |
| `vec3 operator +(const vec3 & v) const` | Retorna a soma componente a componente com `v`. |
| `vec3 operator -(const vec3 & v) const` | Retorna a subtração componente a componente de `v`. |
| `vec3 operator *(float k) const` | Retorna o vetor multiplicado pelo escalar `k`. |
| `float mag()` | Retorna o comprimento euclidiano do vetor. |
| `void normaliza()` | Divide cada componente pelo comprimento do vetor, deixando-o unitário; com um vetor nulo, os componentes ficam em NaN. |
| `float magnitude() const` | Retorna o comprimento euclidiano do vetor (versão `const` de `mag`). |
| `float distance(const vec3 & v) const` | Retorna a distância euclidiana entre este ponto e `v`. |
| `vec3 prodVetorial(vec3 v)` | Retorna o produto vetorial (cruzado) deste vetor por `v`. |
| `float dot(const vec3 & v) const` | Retorna o produto escalar com `v`. |
| `void print()` | Escreve o vetor em `std::cout` com o formato `(x,y,z)`. |

### `struct vec2`

Vetor de dois componentes `float` (`x`, `y`), usado principalmente para coordenadas UV.

| Função | Descrição |
|---|---|
| `vec2()` | Constrói o vetor nulo (0, 0). |
| `vec2(float x_,float y_)` | Constrói o vetor com as componentes indicadas. |
