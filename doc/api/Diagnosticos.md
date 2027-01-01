# Referencia de API — Diagnosticos

**Español** · [English](Diagnosticos.en.md) · [Português](Diagnosticos.pt.md) · [Русский](Diagnosticos.ru.md) · [Deutsch](Diagnosticos.de.md) · [日本語](Diagnosticos.ja.md)

Registro estructurado de diagnósticos del motor. Guarda eventos con nivel, módulo, mensaje, tipo de excepción y traza en memoria y en archivos JSON Lines por proyecto o globales, y ofrece funciones auxiliares para registrar excepciones y fallos sin propagar errores.

Cada archivo de `FunshiEngineGL/src/` aparece con sus clases, structs, uniones y enums; debajo de cada tipo, una tabla con todas sus funciones miembro. Las funciones que no pertenecen a un tipo (libres, de un namespace o internas del archivo) se listan al final de cada archivo.

## [`Diagnosticos/EscritorDiagnosticos.h`](../../FunshiEngineGL/src/Diagnosticos/EscritorDiagnosticos.h)

### `class EscritorDiagnosticos`

Escribe las líneas JSON del registro de diagnósticos en su archivo. Cada escritura llega al sistema operativo antes de volver y devuelve si se pudo escribir. En el modo persistente (solo POSIX, `kPersistenteDisponible`) mantiene el archivo abierto entre escrituras con `O_APPEND` y lo reabre cuando cambia la ruta o cuando la ruta deja de nombrar el mismo archivo (mismo dispositivo y nodo); en Windows abre, escribe y cierra en cada escritura, de modo que el archivo no queda abierto y la carpeta del proyecto se puede borrar o renombrar.

| Función | Descripción |
|---|---|
| `explicit EscritorDiagnosticos(bool persistente=kPersistenteDisponible)` | Crea el escritor; el modo persistente solo se activa si se pide y la plataforma lo admite. |
| `~EscritorDiagnosticos()` | Destructor: cierra el archivo si quedó abierto. |
| `EscritorDiagnosticos(const EscritorDiagnosticos &) = delete` | Constructor de copia eliminado: `EscritorDiagnosticos` no se puede copiar. |
| `EscritorDiagnosticos & operator =(const EscritorDiagnosticos &) = delete` | Operador de asignación por copia eliminado: `EscritorDiagnosticos` no se puede copiar. |
| `bool agregar(const std::filesystem::path & archivo,const std::string & texto)` | Agrega `texto` al final de `archivo`, creando su carpeta si hace falta. En modo persistente reutiliza el archivo abierto si la ruta es la misma y sigue nombrando el mismo archivo; si no, lo reabre. Devuelve `false` si no se pudo crear la carpeta, abrir o escribir. |
| `bool reemplazar(const std::filesystem::path & archivo,const std::string & contenido)` | Suelta el archivo abierto y deja en `archivo` exactamente `contenido` (lo trunca y escribe), creando su carpeta si hace falta; en modo persistente el archivo queda abierto para las escrituras siguientes. Devuelve `false` si falla. |
| `void cerrar()` | Cierra el archivo abierto, si lo hay; la escritura siguiente lo vuelve a abrir. |
| `bool persistente() const` | Indica si el escritor mantiene el archivo abierto entre escrituras. |
| `bool abierto() const` | Indica si hay un archivo abierto. |
| `std::size_t aperturas() const` | Devuelve cuántas veces se abrió un archivo desde que se creó el escritor. |
| `bool abrir(const std::filesystem::path & archivo,bool truncar)` | En POSIX crea la carpeta de `archivo`, lo abre con `O_WRONLY`, `O_CREAT`, `O_APPEND`, `O_CLOEXEC` (y `O_TRUNC` si `truncar`), guarda su dispositivo y nodo y cuenta la apertura. Devuelve `false` si falla. |
| `bool sigueSiendoElMismo() const` | En POSIX devuelve `true` si la ruta abierta sigue nombrando el mismo archivo (mismo dispositivo y nodo según `stat`); `false` si se borró, se renombró o se reemplazó. |

## [`Diagnosticos/EscritorDiagnosticos.cpp`](../../FunshiEngineGL/src/Diagnosticos/EscritorDiagnosticos.cpp)

### Funciones libres e internas

| Función | Descripción |
|---|---|
| `bool crearCarpetaDe(const std::filesystem::path & archivo)` | Crea la carpeta padre de `archivo` si tiene una; devuelve `false` si no se pudo crear. |
| `bool escribirDeUnaVez(const std::filesystem::path & archivo,const std::string & texto,bool truncar)` | Abre `archivo` con un `std::ofstream` (agregando o truncando según `truncar`), escribe `texto`, vacía y cierra. Devuelve `false` si falla la apertura o la escritura. |
| `bool escribirTodo(int descriptor,const std::string & texto)` | Escribe `texto` completo en el descriptor con `write`, reintentando ante `EINTR` y escrituras parciales. Solo en POSIX. |

## [`Diagnosticos/RegistroDiagnosticos.h`](../../FunshiEngineGL/src/Diagnosticos/RegistroDiagnosticos.h)

### `enum NivelDiagnostico`

Nivel de severidad de un evento de diagnóstico: `Depuracion`, `Informacion`, `Advertencia`, `Error` y `Critico`.

### `struct EventoDiagnostico`

Evento de diagnóstico individual: fecha UTC, nivel, módulo de origen, mensaje, proyecto, tipo de excepción y traza de pila. Es la unidad que almacena y persiste `RegistroDiagnosticos`.

### `class RegistroDiagnosticos`

Almacén de diagnósticos estructurados, protegido por un mutex, que mantiene en memoria los últimos eventos y los agrega a un archivo JSON Lines. Cada proyecto escribe en su propio archivo bajo su carpeta `Memory/Diagnosticos`, y sin proyecto se usa un archivo global en la carpeta `logs` del motor; expone una instancia global y un contador de revisión para detectar cambios. Las líneas se escriben con un `EscritorDiagnosticos` bajo el mutex.

| Función | Descripción |
|---|---|
| `explicit RegistroDiagnosticos(std::filesystem::path archivo,std::size_t maximoEnMemoria=2000)` | Crea el registro asociado al archivo indicado y carga en memoria hasta `maximoEnMemoria` eventos existentes de ese archivo (mínimo 1). |
| `bool registrar(EventoDiagnostico evento)` | Toma el mutex, agrega el evento en memoria y lo anexa al archivo. Devuelve `false` si no se pudo crear la carpeta o escribir la línea. |
| `bool registrarUnaVez(EventoDiagnostico evento,const std::string & clave,std::chrono::milliseconds intervaloMinimo=std::chrono::seconds (3))` | Registra el evento solo si no se registró otro con la misma `clave` dentro de `intervaloMinimo`; si se descarta por repetición devuelve `true` sin escribir. En otro caso se comporta como `registrar`. |
| `std::vector<EventoDiagnostico> ultimos(std::size_t limite=100) const` | Devuelve una copia de los últimos `limite` eventos en memoria, en orden cronológico. |
| `std::vector<EventoDiagnostico> todos() const` | Devuelve una copia de todos los eventos en memoria. |
| `Resumen resumen() const` | Recorre los eventos en memoria bajo el mutex y devuelve un `Resumen` con los conteos de errores y advertencias y el último evento. |
| `std::filesystem::path archivo() const` | Devuelve la ruta del archivo JSON Lines en uso. |
| `bool limpiarTodo()` | Vacía los eventos en memoria, incrementa la revisión y trunca el archivo en disco. Devuelve `false` si no pudo crear la carpeta o abrir el archivo. |
| `bool insertarAntes(std::vector<EventoDiagnostico> eventos)` | Antepone los eventos recibidos a los que ya están en memoria, recorta al máximo configurado y reescribe el archivo completo. Devuelve `false` si falla la escritura. |
| `std::uint64_t revision() const` | Devuelve el contador de revisión, que aumenta en cada cambio de eventos o de archivo. |
| `void cambiarArchivo(std::filesystem::path archivo,std::string proyecto=std::string ())` | Carga los eventos del nuevo archivo, suelta el archivo abierto y pasa a usar el nuevo para leer y escribir; guarda `proyecto` como valor por defecto para eventos sin proyecto, olvida las claves de deduplicación e incrementa la revisión. |
| `void usarProyecto(const std::string & nombre)` | Cambia al archivo de diagnósticos del proyecto `nombre`, o al global si `nombre` está vacío. |
| `std::string proyecto() const` | Devuelve el nombre del proyecto activo, leído bajo el mutex. |
| `static RegistroDiagnosticos & global()` | Devuelve la instancia global del registro, creada la primera vez sobre `archivoPorDefecto()`. |
| `static std::filesystem::path archivoPorDefecto()` | Devuelve la ruta del archivo global: `logs/FunshiEngineGL_diagnosticos.jsonl` dentro del directorio base del motor. |
| `static std::filesystem::path archivoDeProyecto(const std::string & nombre)` | Devuelve la ruta `Diagnosticos/diagnosticos.jsonl` dentro de la carpeta `Memory` del proyecto `nombre`, o el archivo global si el nombre está vacío. |
| `static std::vector<EventoDiagnostico> leerArchivo(const std::filesystem::path & archivo,std::size_t limite=100)` | Lee un archivo JSON Lines y devuelve como máximo los últimos `limite` eventos; ignora líneas vacías o que no son JSON válido y devuelve un vector vacío si el archivo no se puede abrir. |
| `static std::string nombreNivel(NivelDiagnostico nivel)` | Devuelve el nombre textual del nivel usado en el archivo: `debug`, `info`, `warning`, `error` o `critical`. |
| `bool guardarBajoBloqueo(EventoDiagnostico evento)` | Completa fecha y proyecto si faltan, agrega el evento en memoria recortando al máximo, incrementa la revisión y anexa la línea JSON al archivo creando la carpeta si hace falta. Debe llamarse con el mutex tomado; devuelve `false` si falla la escritura. |

### `struct RegistroDiagnosticos::Resumen`

Resumen del contenido del registro: cantidad de errores (incluidos críticos), cantidad de advertencias y una copia del último evento, con `hayUltimo` indicando si existe.

### Funciones libres e internas

| Función | Descripción |
|---|---|
| `void registrarExcepcionDiagnostica(RegistroDiagnosticos & registro,const std::string & modulo,const std::exception & excepcion,NivelDiagnostico nivel=NivelDiagnostico::Error,const std::string & clave=std::string ())` | Registra una excepción en `registro` con el mensaje de `what()` y el tipo dinámico; si es una `RuntimeException` usa su tipo y su traza. Deduplica por `clave` o por el mensaje y nunca lanza excepciones. |
| `void registrarExcepcionDiagnostica(const std::string & modulo,const std::exception & excepcion,NivelDiagnostico nivel=NivelDiagnostico::Error,const std::string & clave=std::string ())` | Igual que la sobrecarga anterior, pero registra la excepción en `RegistroDiagnosticos::global()`. |
| `void registrarFalloDiagnostico(RegistroDiagnosticos & registro,const std::string & modulo,const std::string & codigo,const std::string & mensaje,NivelDiagnostico nivel=NivelDiagnostico::Error)` | Registra en `registro` un fallo con un código (guardado como tipo de excepción) y un mensaje, deduplicado por módulo, código y mensaje; nunca lanza excepciones. |
| `void registrarFalloDiagnostico(const std::string & modulo,const std::string & codigo,const std::string & mensaje,NivelDiagnostico nivel=NivelDiagnostico::Error)` | Igual que la sobrecarga anterior, pero registra el fallo en `RegistroDiagnosticos::global()`. |

## [`Diagnosticos/RegistroDiagnosticos.cpp`](../../FunshiEngineGL/src/Diagnosticos/RegistroDiagnosticos.cpp)

### Funciones libres e internas

| Función | Descripción |
|---|---|
| `std::string fechaUtcAhora()` | Devuelve la fecha y hora UTC actual en formato ISO 8601 con milisegundos (`AAAA-MM-DDTHH:MM:SS.mmmZ`); devuelve una cadena vacía si no puede convertir la hora a UTC. |
| `json serializar(const EventoDiagnostico & evento)` | Convierte un `EventoDiagnostico` en un objeto JSON con las claves `timestamp`, `level`, `module`, `message`, `project`, `exception` y `stack`. |
| `std::deque<EventoDiagnostico> aCola(std::vector<EventoDiagnostico> eventos)` | Mueve los eventos del vector a una `std::deque` en el mismo orden y la devuelve. |
| `EventoDiagnostico deserializar(const json & valor)` | Construye un `EventoDiagnostico` a partir de un objeto JSON con las claves de `serializar`; las claves ausentes quedan vacías y un nivel desconocido se interpreta como `Informacion`. |
