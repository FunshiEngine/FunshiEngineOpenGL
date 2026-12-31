# Referência da API — Hilos

[Español](Hilos.md) · [English](Hilos.en.md) · **Português** · [Русский](Hilos.ru.md) · [Deutsch](Hilos.de.md) · [日本語](Hilos.ja.md)

Infraestrutura de concorrência do motor. Registra e consulta a thread principal (afinidade de thread para OpenGL, ImGui e outras APIs não thread-safe), fornece o pool de threads `MotorHilos` e o gerenciador `TareasScript`, que executa trabalho em segundo plano, chamadas à thread principal e esperas em nome dos comportamentos de script.

Cada arquivo de `FunshiEngineGL/src/` aparece com suas classes, structs, uniões e enums; abaixo de cada tipo, uma tabela com todas as suas funções membro. As funções que não pertencem a um tipo (livres, de um namespace ou internas do arquivo) são listadas no final de cada arquivo.

## [`Hilos/HiloActual.h`](../../FunshiEngineGL/src/Hilos/HiloActual.h)

### Funções livres e internas

| Função | Descrição |
|---|---|
| `void fijarHiloPrincipal()` | Registra a thread chamadora como thread principal do motor e marca que ela já foi definida. |
| `bool esHiloPrincipal()` | Retorna `true` se a thread chamadora for a thread principal registrada; `false` se não for ou se `fijarHiloPrincipal` ainda não tiver sido chamado. |
| `bool hiloPrincipalFijado()` | Retorna `true` se a thread principal já foi registrada com `fijarHiloPrincipal`. |

## [`Hilos/MotorHilos.h`](../../FunshiEngineGL/src/Hilos/MotorHilos.h)

### `class MotorHilos`

Pool de threads do motor: uma fila de tarefas `std::function<void()>` executadas por algumas poucas threads criadas ao construí-lo. Cada tarefa é executada uma vez, as exceções são registradas no canal de diagnóstico sem parar o pool e, ao fechar, a fila é drenada e as threads são aguardadas. É injetado onde é usado e também oferece um pool compartilhado do processo.

| Função | Descrição |
|---|---|
| `explicit MotorHilos(std::size_t numHilos=0,RegistroDiagnosticos * registro=nullptr)` | Cria `numHilos` threads de trabalho (0 = quantidade deduzida do hardware) que aguardam tarefas; `registro` é o registro de diagnóstico para as falhas (`nullptr` = o global). |
| `~MotorHilos()` | Chama `cerrar`: deixa de aceitar tarefas, drena a fila e aguarda as threads. |
| `MotorHilos(const MotorHilos &) = delete` | Construtor de cópia excluído: `MotorHilos` não pode ser copiado. |
| `MotorHilos & operator =(const MotorHilos &) = delete` | Operador de atribuição por cópia excluído: `MotorHilos` não pode ser copiado. |
| `bool encolar(Tarea tarea)` | Adiciona a tarefa à fila sob o mutex e acorda uma thread. Retorna `false` se a tarefa estiver vazia ou o pool já estiver sendo encerrado. |
| `void esperar()` | Bloqueia até que a fila fique vazia e não haja tarefas em execução. |
| `void cerrar()` | Marca o pool como em encerramento, acorda todas as threads para que esvaziem a fila e espera cada uma com `join`; se for chamado a partir de uma thread do próprio pool, essa thread é desanexada. É idempotente. |
| `std::size_t numHilos() const` | Retorna a quantidade de threads de trabalho vivas. |
| `std::size_t pendientes() const` | Retorna as tarefas na fila mais as que estão em execução. |
| `std::size_t tareasEjecutadas() const` | Retorna quantas tarefas terminaram de ser executadas, com ou sem exceção. |
| `std::size_t tareasFallidas() const` | Retorna quantas tarefas lançaram uma exceção. |
| `bool cerrado() const` | Retorna `true` se o pool já começou a ser encerrado. |
| `static MotorHilos & compartido()` | Retorna o pool compartilhado do processo, criando-o com a quantidade padrão de threads se não existir ou se já tiver sido encerrado. Adquire um mutex estático. |
| `static void apagarCompartido()` | Retira o pool compartilhado sob seu mutex e o fecha, aguardando que suas tarefas pendentes terminem. |
| `void bucleHilo()` | Loop de cada thread de trabalho: aguarda tarefas, retira-as da fila, executa-as, atualiza os contadores e avisa quem aguarda; sai quando o pool fecha e a fila fica vazia. |
| `void ejecutarTarea(const Tarea & tarea)` | Executa a tarefa capturando qualquer exceção; se lançar, incrementa o contador de falhas e a registra com o código `hilos-tarea`. |
| `void registrarFallo(const std::string & codigo,const std::string & mensaje)` | Registra uma falha da categoria `Hilos` no registro de diagnóstico injetado ou, se não houver, no global. |

## [`Hilos/MotorHilos.cpp`](../../FunshiEngineGL/src/Hilos/MotorHilos.cpp)

### Funções livres e internas

| Função | Descrição |
|---|---|
| `std::size_t numeroDeHilosPorDefecto()` | Retorna a quantidade de threads do pool padrão: os núcleos de hardware menos um, com um mínimo de 1 e um máximo de 4. |
| `std::mutex & mutexPoolCompartido()` | Retorna o mutex estático que protege a criação e o desligamento do pool compartilhado. |
| `std::unique_ptr<MotorHilos> & instanciaPoolCompartido()` | Retorna a referência ao `std::unique_ptr` estático que guarda o pool compartilhado do processo. |

## [`Hilos/TareasScript.h`](../../FunshiEngineGL/src/Hilos/TareasScript.h)

### `class TareasScript`

Gerenciador de tarefas dos scripts sobre um `MotorHilos` próprio. Executa trabalhos em segundo plano com um callback opcional na thread principal, funções na thread principal e esperas em segundos de jogo; cada tarefa tem um dono (o comportamento que a solicitou) e `detenerDe` cancela o que não começou, aguarda o que se encontra em execução e libera suas funções.

| Função | Descrição |
|---|---|
| `explicit TareasScript(std::size_t numHilos=0,RegistroDiagnosticos * registro=nullptr)` | Cria o pool interno com `numHilos` threads (2 se for 0) e guarda o registro de diagnóstico para as falhas. |
| `~TareasScript()` | Marca o gerenciador como em fechamento, interrompe todas as tarefas aguardando os trabalhos em andamento e fecha o pool. |
| `TareasScript(const TareasScript &) = delete` | Construtor de cópia excluído: `TareasScript` não pode ser copiado. |
| `TareasScript & operator =(const TareasScript &) = delete` | Operador de atribuição por cópia excluído: `TareasScript` não pode ser copiado. |
| `int enSegundoPlano(Dueno dueno,Funcion trabajo,Funcion alTerminar={},Funcion liberar={})` | Registra uma tarefa cujo `trabajo` é enfileirado no pool e cujo `alTerminar` roda depois na thread principal dentro de `procesar`. Retorna o id (> 0) ou 0 se `trabajo` estiver vazio ou o gerenciador estiver sendo encerrado, caso em que chama `liberar`. Pode ser chamada a partir de qualquer thread. |
| `int enHiloPrincipal(Dueno dueno,Funcion funcion,Funcion liberar={})` | Registra uma função que é executada na thread principal no próximo `procesar`. Retorna o id ou 0 se a função estiver vazia ou o gerenciador estiver sendo encerrado (chamando `liberar`). |
| `int despues(Dueno dueno,float segundos,Funcion funcion,Funcion liberar={})` | Registra uma função que é executada na thread principal quando `procesar` tiver descontado `segundos` de jogo (0 = o próximo quadro). Retorna o id ou 0 se a função estiver vazia ou o gerenciador estiver sendo encerrado. |
| `bool cancelar(int id)` | Marca a tarefa como cancelada para que não chame `alTerminar`; um trabalho já em andamento continua até terminar. Retorna `true` se ela existia e não estava cancelada. |
| `static bool canceladaActual()` | Dentro de um trabalho em segundo plano, retorna `true` se sua tarefa foi cancelada; fora de um trabalho, `false`. |
| `static Dueno duenoActual()` | Retorna o dono do código que roda nesta thread (o da tarefa em curso ou o definido por `DuenoEnCurso`), ou `nullptr` se não for conhecido. |
| `void procesar(float segundos)` | Na thread principal, percorre uma cópia das tarefas em ordem de criação: executa os `alTerminar` de trabalhos concluídos não cancelados, as funções solicitadas para a thread principal e as esperas cujo tempo restante chegou a zero, e retira as tarefas cumpridas ou canceladas. O que for solicitado durante a passada fica para o quadro seguinte. |
| `void detenerDe(Dueno dueno)` | Cancela todas as tarefas do dono, bloqueia até que terminem seus trabalhos em segundo plano em andamento e as retira chamando seus `liberar`. Deve ser chamada a partir da thread principal. |
| `void detenerTodo()` | Cancela, espera e retira as tarefas de todos os donos. |
| `std::size_t activas(Dueno dueno=nullptr) const` | Retorna quantas tarefas não retiradas o dono tem, ou o total se `dueno` for `nullptr`. |
| `void fijarAvisoEspera(float segundos)` | Define os segundos de espera a partir dos quais parar um dono registra um aviso de que um trabalho em segundo plano continua rodando. |
| `int alta(Ptr entrada)` | Atribui à entrada o próximo id positivo livre e a adiciona ao mapa de tarefas e à lista ordenada, sob o mutex. Retorna o id ou 0 se o gerenciador estiver sendo encerrado. |
| `void correrTrabajo(const Ptr & entrada)` | Executa em uma thread do pool o trabalho da entrada se ainda não tiver começado e não estiver cancelado, com a flag de cancelamento e o dono da thread definidos; ao terminar, marca-a como `Lista` e avisa quem espera. |
| `void ejecutarSeguro(const Funcion & funcion,const char * que)` | Executa a função capturando qualquer exceção e a reporta como falha `tarea-script` no registro de diagnóstico ou, sem registro, em `std::cerr`. |
| `void retirar(const std::vector<Ptr> & entradas)` | Marca as entradas como retiradas e canceladas, remove-as do mapa e da lista e em seguida, fora do mutex, chama seu `liberar` e destrói suas funções. |
| `void detenerSi(const std::function<bool (const Entrada &)> & condicion)` | Cancela as tarefas que atendem à condição, espera que terminem as que rodam no pool (registrando um aviso se excederem o limiar) e as retira, deixando para `procesar` a função da thread principal que se encontra em execução. |

### `class TareasScript::DuenoEnCurso`

Guarda RAII que fixa o dono atual da thread (`duenoActual`) durante sua vida e restaura o anterior ao ser destruída. O motor a usa ao invocar os métodos de um comportamento.

| Função | Descrição |
|---|---|
| `explicit DuenoEnCurso(Dueno dueno)` | Guarda o dono atual da thread e define `dueno` como novo dono em andamento. |
| `~DuenoEnCurso()` | Restaura o dono que estava em vigor antes de construir a guarda. |
| `DuenoEnCurso(const DuenoEnCurso &) = delete` | Construtor de cópia excluído: `DuenoEnCurso` não pode ser copiado. |
| `DuenoEnCurso & operator =(const DuenoEnCurso &) = delete` | Operador de atribuição por cópia excluído: `DuenoEnCurso` não pode ser copiado. |

### `enum TareasScript::Tipo`

Tipo de tarefa: `SegundoPlano` (trabalho no pool com callback posterior), `HiloPrincipal` (função para o próximo quadro) ou `Despues` (função após uma espera em segundos de jogo).

### `enum TareasScript::Estado`

Estado de uma tarefa: não iniciada (valor inicial), `Corriendo` ou `Lista` (concluída).

### `struct TareasScript::Entrada`

Registro interno de uma tarefa: id, dono, tipo, estado, flag atômica de cancelamento, se já foi retirada, tempo restante de espera e as funções `trabajo`, `alTerminar` e `liberar`.
