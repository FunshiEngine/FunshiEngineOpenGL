# Referência da API — Localizacion

[Español](Localizacion.md) · [English](Localizacion.en.md) · **Português** · [Русский](Localizacion.ru.md) · [Deutsch](Localizacion.de.md) · [日本語](Localizacion.ja.md)

Sistema de textos multilíngues do motor. Todos os textos são definidos em `Textos.inc` como blocos posicionais por idioma que são expandidos com macros em uma tabela única; expõe a consulta de textos por idioma, o idioma vigente do editor, rótulos ImGui com ID independente do idioma e formatação no estilo `printf`.

Cada arquivo de `FunshiEngineGL/src/` aparece com suas classes, structs, uniões e enums; abaixo de cada tipo, uma tabela com todas as suas funções membro. As funções que não pertencem a um tipo (livres, de um namespace ou internas do arquivo) são listadas no final de cada arquivo.

## [`Localizacion/Localizacion.h`](../../FunshiEngineGL/src/Localizacion/Localizacion.h)

### `enum Localizacion::Texto`

Enumeração gerada a partir do bloco 0 de `Textos.inc` com um valor para cada texto do motor; seu valor numérico é a posição do texto dentro de cada bloco de idioma.

### `struct Localizacion::Idioma`

Descrição de um idioma disponível: número do bloco em `Textos.inc`, código salvo na configuração (por exemplo, `es`) e nome visível no seletor.

### Funções livres e internas

| Função | Descrição |
|---|---|
| `std::size_t cantidadIdiomas()` | Retorna a quantidade de idiomas definidos em `Textos.inc`. |
| `const Idioma & idioma(std::size_t numero)` | Retorna a descrição do idioma com esse número; um número fora do intervalo retorna o idioma 0. |
| `std::size_t numeroIdioma(const std::string & codigo)` | Retorna o número do idioma cujo código coincide exatamente com `codigo`, ou 0 se for desconhecido. |
| `std::string normalizarIdioma(const std::string & valor)` | Retorna um código de idioma válido a partir de um código ou de um nome, sem diferenciar maiúsculas; também aceita os aliases `espanol`, `spanish`, `castellano` e `ingles`. Um valor desconhecido ou vazio retorna o idioma base `es`. |
| `std::string nombreIdioma(const std::string & codigo)` | Retorna o nome visível do idioma com esse código, ou o próprio código se for desconhecido. |
| `const char * texto(std::size_t numeroIdioma,Texto texto)` | Retorna o texto da posição `numeroIdioma * N + texto` da tabela; se o idioma não existir ou deixar o texto vazio, retorna o do idioma 0, e se o valor de `Texto` estiver fora do intervalo, retorna uma string vazia. Nunca retorna `nullptr`. |
| `const char * texto(const std::string & codigoIdioma,Texto texto)` | Retorna o texto no idioma identificado por seu código, resolvendo o número com `numeroIdioma`. |
| `std::size_t textosSinTraducir(std::size_t numeroIdioma)` | Conta os textos que o idioma indicado deixa vazios e que, portanto, são mostrados no idioma 0. Retorna 0 para o idioma 0 ou para um número fora do intervalo. |
| `const char * nombre(Texto texto)` | Retorna o nome simbólico do texto em `Textos.inc` (por exemplo `IniciarEstudio`), usado como ID estável do ImGui e em diagnósticos; string vazia se ficar fora do intervalo. |
| `void fijarIdiomaActual(const std::string & codigo)` | Normaliza o código ou nome recebido e o salva de forma atômica como idioma vigente do editor. |
| `std::size_t idiomaActual()` | Retorna o número do idioma vigente do editor, lido de forma atômica. |
| `const char * tr(Texto texto)` | Retorna o texto no idioma vigente do editor. |
| `std::string etiqueta(Texto texto,const char * sufijo="")` | Constrói um rótulo de widget ImGui com o texto no idioma vigente e um ID independente do idioma, `<texto>###<Nombre><sufijo>`; se `sufijo` começar com `###`, é usado tal como é como ID. |
| `std::string formato(Texto texto,...)` | Formata com `vsnprintf` os argumentos variáveis usando como padrão o texto no idioma vigente e retorna a string resultante (vazia se a formatação não produzir caracteres). |

## [`Localizacion/Localizacion.cpp`](../../FunshiEngineGL/src/Localizacion/Localizacion.cpp)

### Funções livres e internas

| Função | Descrição |
|---|---|
| `static_assert (,"Textos.inc: los IDIOMA deben numerarse 0, 1, 2... en orden") idiomasEnOrden()` | Função `constexpr` que verifica se os idiomas definidos em `Textos.inc` são numerados 0, 1, 2... em ordem; é usada em um `static_assert`. |
| `static_assert (,"Textos.inc: un bloque tiene los textos en otro orden que el bloque 0") bloquesAlineados()` | Função `constexpr` que verifica se cada bloco de idioma tem os mesmos textos nas mesmas posições que o bloco 0; é usada em um `static_assert`. |
| `std::string minusculas(std::string s)` | Retorna uma cópia da string convertida em minúsculas com `std::tolower`. |
