# Referência da API — ExcepcionesCPP

[Español](ExcepcionesCPP.md) · [English](ExcepcionesCPP.en.md) · **Português** · [Русский](ExcepcionesCPP.ru.md) · [Deutsch](ExcepcionesCPP.de.md) · [日本語](ExcepcionesCPP.ja.md)

Hierarquia de exceções do motor baseada em `std::runtime_error`. `RuntimeException` captura a pilha de chamadas ao ser construída e armazena um nome de tipo, e as exceções derivadas sinalizam erros de estruturas de dados como listas ou árvores vazias, posições inválidas e operações não permitidas.

Cada arquivo de `FunshiEngineGL/src/` aparece com suas classes, structs, uniões e enums; abaixo de cada tipo, uma tabela com todas as suas funções membro. As funções que não pertencem a um tipo (livres, de um namespace ou internas do arquivo) são listadas no final de cada arquivo.

## [`ExcepcionesCPP/ExcepcionesEstructuras/ArbolesEnlazados/EmptyTreeException.h`](../../FunshiEngineGL/src/ExcepcionesCPP/ExcepcionesEstructuras/ArbolesEnlazados/EmptyTreeException.h)

### `class EmptyTreeException`

Exceção que sinaliza uma operação sobre uma árvore vazia. Deriva de `RuntimeException` e acrescenta à mensagem o sufixo " Arbol Vacio", com tipo `"EmptyTreeException"`.

| Função | Descrição |
|---|---|
| `EmptyTreeException(string msg)` | Constrói a exceção concatenando `msg` com " Arbol Vacio" e registrando o tipo `"EmptyTreeException"`; a base captura a pilha de chamadas. |

## [`ExcepcionesCPP/ExcepcionesEstructuras/InvalidPositionException.h`](../../FunshiEngineGL/src/ExcepcionesCPP/ExcepcionesEstructuras/InvalidPositionException.h)

### `class InvalidPositionException`

Exceção que sinaliza o uso de uma posição inválida em uma estrutura de dados. Deriva de `RuntimeException` e acrescenta à mensagem o sufixo " Posicion invalida".

| Função | Descrição |
|---|---|
| `InvalidPositionException(string msg)` | Constrói a exceção concatenando `msg` com " Posicion invalida" e registrando o tipo `"InvalidPositionException"`. |

## [`ExcepcionesCPP/ExcepcionesEstructuras/ListasEnlazadas/EmptyListException.h`](../../FunshiEngineGL/src/ExcepcionesCPP/ExcepcionesEstructuras/ListasEnlazadas/EmptyListException.h)

### `class EmptyListException`

Exceção que sinaliza uma operação sobre uma lista encadeada vazia. Deriva de `RuntimeException` e acrescenta à mensagem o sufixo " Lista Vacia".

| Função | Descrição |
|---|---|
| `EmptyListException(string msg)` | Constrói a exceção concatenando `msg` com " Lista Vacia" e registrando o tipo `"EmptyListException"`. |

## [`ExcepcionesCPP/InvalidOperationException.h`](../../FunshiEngineGL/src/ExcepcionesCPP/InvalidOperationException.h)

### `class InvalidOperationException`

Exceção que sinaliza uma operação que não pode ser realizada no estado atual. Deriva de `RuntimeException` e acrescenta à mensagem o sufixo " No es posible realizar la Operacion".

| Função | Descrição |
|---|---|
| `InvalidOperationException(string msg)` | Constrói a exceção concatenando `msg` com " No es posible realizar la Operacion" e registrando o tipo `"InvalidOperationException"`. |

## [`ExcepcionesCPP/RuntimeException.h`](../../FunshiEngineGL/src/ExcepcionesCPP/RuntimeException.h)

### `class RuntimeException`

Exceção base do motor derivada de `std::runtime_error`. Ao ser construída, captura a pilha de chamadas do ponto de criação e guarda um nome de tipo que as exceções derivadas usam para se identificar.

| Função | Descrição |
|---|---|
| `std::vector<std::string> generateStackTrace()` | Captura até 100 quadros da pilha atual e retorna o nome de cada um: no Windows usa `CaptureStackBackTrace` e `SymFromAddr`, no Linux `backtrace` com `dladdr` e demangling de `abi::__cxa_demangle`; no Android retorna um único texto indicando que não se encontra disponível. |
| `std::string formatStackTrace()` | Método privado declarado para formatar a pilha capturada; não tem definição no código-fonte e nenhuma função o invoca. |
| `explicit RuntimeException(const string & msg,const string & tipo="RuntimeException")` | Constrói a exceção com a mensagem `msg`, captura a pilha de chamadas com `generateStackTrace` e guarda `tipo` como nome do tipo de exceção (por padrão, `"RuntimeException"`). |
| `std::string getStackTrace() const` | Retorna um texto com a mensagem de `what()` seguida de "Stack Trace:" e uma linha "\tat <marco>" para cada quadro capturado. |
| `const std::string & getTipoExcepcion() const` | Retorna uma referência ao nome do tipo de exceção guardado na construção. |
| `virtual ~RuntimeException() = default` | Destrutor virtual padrão. |

## [`ExcepcionesCPP/Throwable.h`](../../FunshiEngineGL/src/ExcepcionesCPP/Throwable.h)

### `class Throwable`

Exceção simples derivada de `std::runtime_error` que guarda a mensagem e um texto de pilha. `what()` retorna a mensagem armazenada e `getStackTrace()`, o texto de pilha, que fica vazio porque a classe não o preenche.

| Função | Descrição |
|---|---|
| `Throwable(const std::string & msg="")` | Constrói a exceção guardando `msg` (vazio por padrão) tanto na base `std::runtime_error` quanto no membro `message`; o texto de pilha fica vazio. |
| `const char * what() const override` | Retorna a mensagem armazenada em `message` como string C. |
| `virtual const char * getStackTrace() const` | Retorna o texto da pilha armazenado como string C; nesta classe fica vazio, a menos que uma classe derivada o atribua. |
| `virtual ~Throwable() = default` | Destrutor virtual padrão. |
