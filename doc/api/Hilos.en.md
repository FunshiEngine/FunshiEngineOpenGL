# API Reference — Hilos

[Español](Hilos.md) · **English** · [Português](Hilos.pt.md) · [Русский](Hilos.ru.md) · [Deutsch](Hilos.de.md) · [日本語](Hilos.ja.md)

The engine's concurrency infrastructure. Registers and queries the main thread (thread affinity for OpenGL, ImGui and other non-thread-safe APIs), provides the `MotorHilos` thread pool and the `TareasScript` manager, which runs background work, main-thread calls and waits on behalf of script behaviours.

Each file of `FunshiEngineGL/src/` is listed with its classes, structs, unions and enums; under each type, a table lists all of its member functions. Functions that do not belong to a type (free, namespace-level or file-internal) are listed at the end of each file.

## [`Hilos/HiloActual.h`](../../FunshiEngineGL/src/Hilos/HiloActual.h)

### Free and internal functions

| Function | Description |
|---|---|
| `void fijarHiloPrincipal()` | Registers the calling thread as the engine's main thread and marks it as set. |
| `bool esHiloPrincipal()` | Returns `true` if the calling thread is the registered main thread; `false` if it is not or if `fijarHiloPrincipal` has not been called yet. |
| `bool hiloPrincipalFijado()` | Returns `true` if the main thread has already been registered with `fijarHiloPrincipal`. |

## [`Hilos/MotorHilos.h`](../../FunshiEngineGL/src/Hilos/MotorHilos.h)

### `class MotorHilos`

Engine thread pool: a queue of `std::function<void()>` tasks run by a few threads created on construction. Each task runs once, exceptions are logged to the diagnostics channel without stopping the pool, and on shutdown the queue is drained and the threads are joined. It is injected where it is used and also provides a process-wide shared pool.

| Function | Description |
|---|---|
| `explicit MotorHilos(std::size_t numHilos=0,RegistroDiagnosticos * registro=nullptr)` | Creates `numHilos` worker threads (0 = count deduced from the hardware) that wait for tasks; `registro` is the diagnostics registry for failures (`nullptr` = the global one). |
| `~MotorHilos()` | Calls `cerrar`: stops accepting tasks, drains the queue and waits for the threads. |
| `MotorHilos(const MotorHilos &) = delete` | Deleted copy constructor: `MotorHilos` cannot be copied. |
| `MotorHilos & operator =(const MotorHilos &) = delete` | Deleted copy assignment operator: `MotorHilos` cannot be copied. |
| `bool encolar(Tarea tarea)` | Adds the task to the queue under the mutex and wakes a thread. Returns `false` if the task is empty or the pool is already shutting down. |
| `void esperar()` | Blocks until the queue is empty and there are no tasks running. |
| `void cerrar()` | Marks the pool as shutting down, wakes all threads so they drain the queue and waits on each one with `join`; if called from a thread of the pool itself, that thread is detached. It is idempotent. |
| `std::size_t numHilos() const` | Returns the number of live worker threads. |
| `std::size_t pendientes() const` | Returns the queued tasks plus those that are running. |
| `std::size_t tareasEjecutadas() const` | Returns how many tasks finished executing, with or without an exception. |
| `std::size_t tareasFallidas() const` | Returns how many tasks threw an exception. |
| `bool cerrado() const` | Returns `true` if the pool has already started shutting down. |
| `static MotorHilos & compartido()` | Returns the process-wide shared pool, creating it with the default thread count if it does not exist or has already been shut down. Takes a static mutex. |
| `static void apagarCompartido()` | Removes the shared pool under its mutex and shuts it down, waiting for its pending tasks to finish. |
| `void bucleHilo()` | Loop of each worker thread: waits for tasks, takes them from the queue, runs them, updates the counters and notifies whoever is waiting; exits when the pool shuts down and the queue is empty. |
| `void ejecutarTarea(const Tarea & tarea)` | Runs the task catching any exception; if it throws, increments the failure counter and logs it with the `hilos-tarea` code. |
| `void registrarFallo(const std::string & codigo,const std::string & mensaje)` | Records a failure of category `Hilos` in the injected diagnostics registry or, if there is none, in the global one. |

## [`Hilos/MotorHilos.cpp`](../../FunshiEngineGL/src/Hilos/MotorHilos.cpp)

### Free and internal functions

| Function | Description |
|---|---|
| `std::size_t numeroDeHilosPorDefecto()` | Returns the default number of threads in the pool: the hardware cores minus one, with a minimum of 1 and a maximum of 4. |
| `std::mutex & mutexPoolCompartido()` | Returns the static mutex that protects the creation and shutdown of the shared pool. |
| `std::unique_ptr<MotorHilos> & instanciaPoolCompartido()` | Returns the reference to the static `std::unique_ptr` that holds the process's shared pool. |

## [`Hilos/TareasScript.h`](../../FunshiEngineGL/src/Hilos/TareasScript.h)

### `class TareasScript`

Script task manager on top of its own `MotorHilos`. Runs background jobs with an optional callback on the main thread, functions on the main thread, and waits in game seconds; each task has an owner (the behaviour that requested it), and `detenerDe` cancels what has not started, waits for what is running and releases its functions.

| Function | Description |
|---|---|
| `explicit TareasScript(std::size_t numHilos=0,RegistroDiagnosticos * registro=nullptr)` | Creates the internal pool with `numHilos` threads (2 if it is 0) and stores the diagnostics registry for failures. |
| `~TareasScript()` | Marks the manager as closing, stops all tasks waiting for the running jobs and closes the pool. |
| `TareasScript(const TareasScript &) = delete` | Deleted copy constructor: `TareasScript` cannot be copied. |
| `TareasScript & operator =(const TareasScript &) = delete` | Deleted copy assignment operator: `TareasScript` cannot be copied. |
| `int enSegundoPlano(Dueno dueno,Funcion trabajo,Funcion alTerminar={},Funcion liberar={})` | Registers a task whose `trabajo` is queued on the pool and whose `alTerminar` then runs on the main thread within `procesar`. Returns the id (> 0) or 0 if `trabajo` is empty or the manager is shutting down, in which case it calls `liberar`. Can be called from any thread. |
| `int enHiloPrincipal(Dueno dueno,Funcion funcion,Funcion liberar={})` | Registers a function that runs on the main thread in the next `procesar`. Returns the id or 0 if the function is empty or the manager is shutting down (calling `liberar`). |
| `int despues(Dueno dueno,float segundos,Funcion funcion,Funcion liberar={})` | Registers a function that runs on the main thread once `procesar` has counted down `segundos` of game time (0 = the next frame). Returns the id or 0 if the function is empty or the manager is shutting down. |
| `bool cancelar(int id)` | Marks the task as cancelled so that it does not call `alTerminar`; a job already in progress runs until it finishes. Returns `true` if it existed and was not cancelled. |
| `static bool canceladaActual()` | Inside a background job, returns `true` if its task was cancelled; outside a job, `false`. |
| `static Dueno duenoActual()` | Returns the owner of the code running on this thread (that of the current task or the one set by `DuenoEnCurso`), or `nullptr` if it is not known. |
| `void procesar(float segundos)` | On the main thread, traverses a copy of the tasks in order of registration: runs the `alTerminar` of finished non-cancelled jobs, the functions requested for the main thread and the waits whose remaining time reached zero, and removes completed or cancelled tasks. Whatever is requested during the pass is left for the next frame. |
| `void detenerDe(Dueno dueno)` | Cancels all the owner's tasks, blocks until their background jobs in progress finish and removes them by calling their `liberar`. Must be called from the main thread. |
| `void detenerTodo()` | Cancels, waits for and removes the tasks of all owners. |
| `std::size_t activas(Dueno dueno=nullptr) const` | Returns how many unremoved tasks the owner has, or the total if `dueno` is `nullptr`. |
| `void fijarAvisoEspera(float segundos)` | Sets the waiting seconds after which stopping an owner logs a warning that a background job is still running. |
| `int alta(Ptr entrada)` | Assigns the entry the next free positive id and adds it to the task map and the ordered list, under the mutex. Returns the id, or 0 if the manager is shutting down. |
| `void correrTrabajo(const Ptr & entrada)` | Runs the entry's work on a pool thread if it has not started yet and is not cancelled, with the cancellation flag and the thread owner set; when finished, marks it `Lista` and notifies whoever is waiting. |
| `void ejecutarSeguro(const Funcion & funcion,const char * que)` | Runs the function catching any exception and reports it as a `tarea-script` failure in the diagnostics log or, without a log, on `std::cerr`. |
| `void retirar(const std::vector<Ptr> & entradas)` | Marks the entries as withdrawn and cancelled, removes them from the map and the list and then, outside the mutex, calls their `liberar` and destroys their functions. |
| `void detenerSi(const std::function<bool (const Entrada &)> & condicion)` | Cancels the tasks that meet the condition, waits for those running in the pool to finish (logging a warning if they exceed the threshold) and removes them, leaving to `procesar` the main-thread function that is currently running. |

### `class TareasScript::DuenoEnCurso`

RAII guard that sets the thread's current owner (`duenoActual`) during its lifetime and restores the previous one when destroyed. The engine uses it when invoking a behaviour's methods.

| Function | Description |
|---|---|
| `explicit DuenoEnCurso(Dueno dueno)` | Stores the thread's current owner and sets `dueno` as the new current owner. |
| `~DuenoEnCurso()` | Restores the owner that was current before the guard was constructed. |
| `DuenoEnCurso(const DuenoEnCurso &) = delete` | Deleted copy constructor: `DuenoEnCurso` cannot be copied. |
| `DuenoEnCurso & operator =(const DuenoEnCurso &) = delete` | Deleted copy assignment operator: `DuenoEnCurso` cannot be copied. |

### `enum TareasScript::Tipo`

Task type: `SegundoPlano` (job on the pool with a subsequent callback), `HiloPrincipal` (function for the next frame) or `Despues` (function after a wait in game seconds).

### `enum TareasScript::Estado`

Task state: not started (initial value), `Corriendo` or `Lista` (finished).

### `struct TareasScript::Entrada`

Internal record of a task: id, owner, type, state, atomic cancellation flag, whether it has already been removed, remaining wait time, and the `trabajo`, `alTerminar` and `liberar` functions.
