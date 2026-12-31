# Referencia de API — Hilos

**Español** · [English](Hilos.en.md) · [Português](Hilos.pt.md) · [Русский](Hilos.ru.md) · [Deutsch](Hilos.de.md) · [日本語](Hilos.ja.md)

Infraestructura de concurrencia del motor. Registra y consulta el hilo principal (afinidad de hilo para OpenGL, ImGui y otras API no seguras entre hilos), provee el pool de hilos `MotorHilos` y el gestor `TareasScript`, que ejecuta trabajo en segundo plano, llamadas al hilo principal y esperas en nombre de los comportamientos de script.

Cada archivo de `FunshiEngineGL/src/` aparece con sus clases, structs, uniones y enums; debajo de cada tipo, una tabla con todas sus funciones miembro. Las funciones que no pertenecen a un tipo (libres, de un namespace o internas del archivo) se listan al final de cada archivo.

## [`Hilos/HiloActual.h`](../../FunshiEngineGL/src/Hilos/HiloActual.h)

### Funciones libres e internas

| Función | Descripción |
|---|---|
| `void fijarHiloPrincipal()` | Registra el hilo que llama como hilo principal del motor y marca que ya quedó fijado. |
| `bool esHiloPrincipal()` | Devuelve `true` si el hilo que llama es el hilo principal registrado; `false` si no lo es o si todavía no se llamó a `fijarHiloPrincipal`. |
| `bool hiloPrincipalFijado()` | Devuelve `true` si ya se registró el hilo principal con `fijarHiloPrincipal`. |

## [`Hilos/MotorHilos.h`](../../FunshiEngineGL/src/Hilos/MotorHilos.h)

### `class MotorHilos`

Pool de hilos del motor: una cola de tareas `std::function<void()>` que ejecutan unos pocos hilos creados al construirlo. Cada tarea se ejecuta una vez, las excepciones se registran en el canal de diagnóstico sin detener el pool y al cerrar se drena la cola y se espera a los hilos. Se inyecta donde se usa y también ofrece un pool compartido del proceso.

| Función | Descripción |
|---|---|
| `explicit MotorHilos(std::size_t numHilos=0,RegistroDiagnosticos * registro=nullptr)` | Crea `numHilos` hilos de trabajo (0 = cantidad deducida del hardware) que esperan tareas; `registro` es el registro de diagnóstico para los fallos (`nullptr` = el global). |
| `~MotorHilos()` | Llama a `cerrar`: deja de aceptar tareas, drena la cola y espera a los hilos. |
| `MotorHilos(const MotorHilos &) = delete` | Constructor de copia eliminado: `MotorHilos` no se puede copiar. |
| `MotorHilos & operator =(const MotorHilos &) = delete` | Operador de asignación por copia eliminado: `MotorHilos` no se puede copiar. |
| `bool encolar(Tarea tarea)` | Agrega la tarea a la cola bajo el mutex y despierta a un hilo. Devuelve `false` si la tarea está vacía o el pool ya está cerrando. |
| `void esperar()` | Bloquea hasta que la cola esté vacía y no haya tareas en ejecución. |
| `void cerrar()` | Marca el pool como cerrando, despierta a todos los hilos para que drenen la cola y espera con `join` a cada uno; si se llama desde un hilo del propio pool, ese hilo se desacopla. Es idempotente. |
| `std::size_t numHilos() const` | Devuelve la cantidad de hilos de trabajo vivos. |
| `std::size_t pendientes() const` | Devuelve las tareas en cola más las que están en ejecución. |
| `std::size_t tareasEjecutadas() const` | Devuelve cuántas tareas terminaron de ejecutarse, con o sin excepción. |
| `std::size_t tareasFallidas() const` | Devuelve cuántas tareas lanzaron una excepción. |
| `bool cerrado() const` | Devuelve `true` si el pool ya empezó a cerrarse. |
| `static MotorHilos & compartido()` | Devuelve el pool compartido del proceso, creándolo con la cantidad de hilos por defecto si no existe o ya fue cerrado. Toma un mutex estático. |
| `static void apagarCompartido()` | Retira el pool compartido bajo su mutex y lo cierra, esperando a que terminen sus tareas pendientes. |
| `void bucleHilo()` | Bucle de cada hilo de trabajo: espera tareas, las saca de la cola, las ejecuta, actualiza los contadores y avisa a quien espera; sale cuando el pool cierra y la cola quedó vacía. |
| `void ejecutarTarea(const Tarea & tarea)` | Ejecuta la tarea capturando cualquier excepción; si lanza, incrementa el contador de fallos y lo registra con el código `hilos-tarea`. |
| `void registrarFallo(const std::string & codigo,const std::string & mensaje)` | Registra un fallo de la categoría `Hilos` en el registro de diagnóstico inyectado o, si no hay, en el global. |

## [`Hilos/MotorHilos.cpp`](../../FunshiEngineGL/src/Hilos/MotorHilos.cpp)

### Funciones libres e internas

| Función | Descripción |
|---|---|
| `std::size_t numeroDeHilosPorDefecto()` | Devuelve la cantidad de hilos del pool por defecto: los núcleos de hardware menos uno, con un mínimo de 1 y un máximo de 4. |
| `std::mutex & mutexPoolCompartido()` | Devuelve el mutex estático que protege la creación y el apagado del pool compartido. |
| `std::unique_ptr<MotorHilos> & instanciaPoolCompartido()` | Devuelve la referencia al `std::unique_ptr` estático que guarda el pool compartido del proceso. |

## [`Hilos/TareasScript.h`](../../FunshiEngineGL/src/Hilos/TareasScript.h)

### `class TareasScript`

Gestor de tareas de los scripts sobre un `MotorHilos` propio. Ejecuta trabajos en segundo plano con un callback opcional en el hilo principal, funciones en el hilo principal y esperas en segundos de juego; cada tarea tiene un dueño (el comportamiento que la pidió) y `detenerDe` cancela lo que no empezó, espera lo que corre y libera sus funciones.

| Función | Descripción |
|---|---|
| `explicit TareasScript(std::size_t numHilos=0,RegistroDiagnosticos * registro=nullptr)` | Crea el pool interno con `numHilos` hilos (2 si es 0) y guarda el registro de diagnóstico para los fallos. |
| `~TareasScript()` | Marca el gestor como cerrando, detiene todas las tareas esperando los trabajos en curso y cierra el pool. |
| `TareasScript(const TareasScript &) = delete` | Constructor de copia eliminado: `TareasScript` no se puede copiar. |
| `TareasScript & operator =(const TareasScript &) = delete` | Operador de asignación por copia eliminado: `TareasScript` no se puede copiar. |
| `int enSegundoPlano(Dueno dueno,Funcion trabajo,Funcion alTerminar={},Funcion liberar={})` | Da de alta una tarea cuyo `trabajo` se encola en el pool y cuyo `alTerminar` corre luego en el hilo principal dentro de `procesar`. Devuelve el id (> 0) o 0 si `trabajo` está vacío o el gestor cierra, en cuyo caso llama a `liberar`. Puede llamarse desde cualquier hilo. |
| `int enHiloPrincipal(Dueno dueno,Funcion funcion,Funcion liberar={})` | Da de alta una función que se ejecuta en el hilo principal en el próximo `procesar`. Devuelve el id o 0 si la función está vacía o el gestor cierra (llamando a `liberar`). |
| `int despues(Dueno dueno,float segundos,Funcion funcion,Funcion liberar={})` | Da de alta una función que se ejecuta en el hilo principal cuando `procesar` haya descontado `segundos` de juego (0 = el próximo cuadro). Devuelve el id o 0 si la función está vacía o el gestor cierra. |
| `bool cancelar(int id)` | Marca la tarea como cancelada para que no llame a `alTerminar`; un trabajo ya en curso sigue hasta terminar. Devuelve `true` si existía y no estaba cancelada. |
| `static bool canceladaActual()` | Dentro de un trabajo en segundo plano, devuelve `true` si su tarea fue cancelada; fuera de un trabajo, `false`. |
| `static Dueno duenoActual()` | Devuelve el dueño del código que corre en este hilo (el de la tarea en curso o el fijado por `DuenoEnCurso`), o `nullptr` si no se conoce. |
| `void procesar(float segundos)` | En el hilo principal, recorre una copia de las tareas en orden de alta: ejecuta los `alTerminar` de trabajos terminados no cancelados, las funciones pedidas para el hilo principal y las esperas cuyo tiempo restante llegó a cero, y retira las tareas cumplidas o canceladas. Lo que se pida durante la pasada queda para el cuadro siguiente. |
| `void detenerDe(Dueno dueno)` | Cancela todas las tareas del dueño, bloquea hasta que terminen sus trabajos en segundo plano en curso y las retira llamando a sus `liberar`. Debe llamarse desde el hilo principal. |
| `void detenerTodo()` | Cancela, espera y retira las tareas de todos los dueños. |
| `std::size_t activas(Dueno dueno=nullptr) const` | Devuelve cuántas tareas sin retirar tiene el dueño, o el total si `dueno` es `nullptr`. |
| `void fijarAvisoEspera(float segundos)` | Fija los segundos de espera a partir de los cuales detener un dueño registra un aviso de que un trabajo en segundo plano sigue corriendo. |
| `int alta(Ptr entrada)` | Asigna a la entrada el próximo id positivo libre y la agrega al mapa de tareas y a la lista ordenada, bajo el mutex. Devuelve el id o 0 si el gestor está cerrando. |
| `void correrTrabajo(const Ptr & entrada)` | Ejecuta en un hilo del pool el trabajo de la entrada si todavía no empezó y no está cancelada, con la bandera de cancelación y el dueño del hilo fijados; al terminar la marca `Lista` y avisa a quien espera. |
| `void ejecutarSeguro(const Funcion & funcion,const char * que)` | Ejecuta la función capturando cualquier excepción y la reporta como fallo `tarea-script` en el registro de diagnóstico o, sin registro, en `std::cerr`. |
| `void retirar(const std::vector<Ptr> & entradas)` | Marca las entradas como retiradas y canceladas, las quita del mapa y de la lista y luego, fuera del mutex, llama a su `liberar` y destruye sus funciones. |
| `void detenerSi(const std::function<bool (const Entrada &)> & condicion)` | Cancela las tareas que cumplen la condición, espera a que terminen las que corren en el pool (registrando un aviso si superan el umbral) y las retira, dejando para `procesar` la función del hilo principal que está en ejecución. |

### `class TareasScript::DuenoEnCurso`

Guardia RAII que fija el dueño actual del hilo (`duenoActual`) durante su vida y restaura el anterior al destruirse. El motor la usa al invocar los métodos de un comportamiento.

| Función | Descripción |
|---|---|
| `explicit DuenoEnCurso(Dueno dueno)` | Guarda el dueño actual del hilo y fija `dueno` como nuevo dueño en curso. |
| `~DuenoEnCurso()` | Restaura el dueño que estaba en curso antes de construir la guardia. |
| `DuenoEnCurso(const DuenoEnCurso &) = delete` | Constructor de copia eliminado: `DuenoEnCurso` no se puede copiar. |
| `DuenoEnCurso & operator =(const DuenoEnCurso &) = delete` | Operador de asignación por copia eliminado: `DuenoEnCurso` no se puede copiar. |

### `enum TareasScript::Tipo`

Tipo de tarea: `SegundoPlano` (trabajo en el pool con callback posterior), `HiloPrincipal` (función para el próximo cuadro) o `Despues` (función tras una espera en segundos de juego).

### `enum TareasScript::Estado`

Estado de una tarea: sin empezar (valor inicial), `Corriendo` o `Lista` (terminada).

### `struct TareasScript::Entrada`

Registro interno de una tarea: id, dueño, tipo, estado, bandera atómica de cancelación, si ya fue retirada, tiempo restante de espera y las funciones `trabajo`, `alTerminar` y `liberar`.
