# Referencia de API — Behaviour

**Español** · [English](Behaviour.en.md) · [Português](Behaviour.pt.md) · [Русский](Behaviour.ru.md) · [Deutsch](Behaviour.de.md) · [日本語](Behaviour.ja.md)

Sistema de scripts del motor: define la interfaz `IScriptBehaviour` y las tablas de funciones C (`ApiScriptGameObject` y `ScriptServices`) que los scripts C++, Rust, Java y Kotlin usan para operar sobre objetos y servicios sin enlazar contra el motor. `ScriptRuntime` elige el backend de cada lenguaje, compila, carga y despacha el ciclo de vida de los comportamientos, y la carpeta incluye además los buses de eventos y avisos de escena, los datos de partida persistentes, los envoltorios de red, escenas y partida, y el manifiesto de scripts precompilados.

Cada archivo de `FunshiEngineGL/src/` aparece con sus clases, structs, uniones y enums; debajo de cada tipo, una tabla con todas sus funciones miembro. Las funciones que no pertenecen a un tipo (libres, de un namespace o internas del archivo) se listan al final de cada archivo.

## Archivos de la raíz de `Behaviour/`

### [`Behaviour/AvisosEscenaScript.h`](../../FunshiEngineGL/src/Behaviour/AvisosEscenaScript.h)

#### `class AvisosEscenaScript`

Registro de oyentes de los avisos de cambio de escena para scripts: `CargarEscena` se emite cuando la escena nueva está abierta y sus scripts pasaron por `onStart`, y `DescargarEscena` a los scripts de la escena que se deja, antes de su `onStop`. Cada oyente pertenece al script que lo registró y se usa solo desde el hilo principal; hay una instancia global accesible con `global()`.

| Función | Descripción |
|---|---|
| `int suscribir(Dueno dueno,Aviso aviso,Oyente oyente,Funcion liberar={})` | Registra un oyente del `aviso` indicado asociado a `dueno`, con una función `liberar` opcional que se invoca una vez cuando el oyente se quita. Devuelve un id mayor que 0, o 0 si el oyente está vacío (en ese caso llama a `liberar` de inmediato). |
| `bool desuscribir(int id)` | Quita la suscripción con el id dado y la suelta (invoca su `liberar`, o la difiere si el oyente se está ejecutando). Devuelve `false` si el id no existe. |
| `void quitarDe(Dueno dueno)` | Quita y suelta todas las suscripciones del `dueno` indicado; con `nullptr` quita todas. |
| `std::size_t oyentes(Dueno dueno=nullptr) const` | Devuelve la cantidad de suscripciones del `dueno` indicado, o el total si `dueno` es `nullptr`. |
| `void emitir(const Datos & datos)` | Invoca, sobre una copia de la lista, a cada oyente activo suscrito al aviso de `datos`, marcando su dueño como dueño en curso de `TareasScript`. Captura y registra en `std::cerr` las excepciones de los oyentes, y libera al terminar los que se quitaron durante su propia llamada. |
| `static AvisosEscenaScript & global()` | Devuelve la instancia única de `AvisosEscenaScript` del proceso, creada en la primera llamada. |
| `void soltar(const std::shared_ptr<Suscripcion> & s)` | Marca la suscripción como inactiva y, si no hay una llamada en curso, borra el oyente e invoca su `liberar`; si el oyente se está ejecutando, la liberación queda para cuando termine. No hace nada si ya estaba inactiva. |

#### `enum AvisosEscenaScript::Aviso`

Tipo de aviso de escena al que se suscribe un oyente: `CargarEscena` (1) o `DescargarEscena` (2).

#### `struct AvisosEscenaScript::Datos`

Datos que recibe un oyente de escena: el `aviso` emitido, la `escena` que se abrió o que se deja, y `otra`, que es la escena anterior en `CargarEscena` o la siguiente en `DescargarEscena`.

#### `struct AvisosEscenaScript::Suscripcion`

Estado interno de una suscripción: id, dueño, aviso, oyente, función de liberación, indicador `activa` y contador `enUso` de llamadas en curso, usado para diferir la liberación mientras el oyente se ejecuta.

### [`Behaviour/ComportamientoCargado.h`](../../FunshiEngineGL/src/Behaviour/ComportamientoCargado.h)

#### `struct ComportamientoCargado`

Comportamiento de script compilado o cargado por un backend: guarda la ruta del fuente, el lenguaje (`cpp` o `java`), el artefacto, los punteros opacos `manejador`, `instancia` y `datos` cuyo significado define cada backend, la reflexión de sus campos, la marca de tiempo del fuente para la recarga en caliente y el estado de fallo en tiempo de ejecución.

| Función | Descripción |
|---|---|
| `bool valido() const` | Devuelve `true` si el comportamiento está cargado y tiene una instancia no nula. |

#### Funciones libres e internas

| Función | Descripción |
|---|---|
| `inline void inyectarCampos(const ComportamientoCargado & c,const std::vector<ReflejoScripts::ValorCampo> & valores)` | Escribe en la instancia del comportamiento los valores de los campos serializados, emparejando cada campo reflejado con el valor de igual nombre; los campos sin valor reciben su valor por defecto. No hace nada si el comportamiento no es válido. |
| `inline std::vector<ReflejoScripts::ValorCampo> extraerCampos(const ComportamientoCargado & c)` | Lee de la instancia el valor actual de cada campo reflejado y los devuelve en el orden de la reflexión; devuelve un vector vacío si el comportamiento no es válido. |

### [`Behaviour/DatosPartida.h`](../../FunshiEngineGL/src/Behaviour/DatosPartida.h)

#### `class DatosPartida`

Almacén de datos de partida para scripts: pares clave/valor de tipo número, texto, lógico o JSON que sobreviven a cambios de escena y recargas de scripts, con límites de tamaño, guardado y carga atómicos en archivo JSON y suscripciones a cambios por clave exacta o prefijo. Se usa desde el hilo principal a través de la instancia `global()`.

| Función | Descripción |
|---|---|
| `bool fijarNumero(const std::string & clave,double valor)` | Guarda un número en la clave y notifica el cambio a los oyentes. Devuelve `false` si la clave es inválida o se alcanzó el máximo de claves. |
| `bool fijarTexto(const std::string & clave,const std::string & valor)` | Guarda un texto en la clave y notifica el cambio. Devuelve `false` si el texto supera `kMaxTexto`, si la clave es inválida o si se alcanzó el máximo de claves. |
| `bool fijarLogico(const std::string & clave,bool valor)` | Guarda un valor lógico en la clave y notifica el cambio. Devuelve `false` si la clave es inválida o se alcanzó el máximo de claves. |
| `bool fijarJson(const std::string & clave,const std::string & valorJson)` | Interpreta `valorJson` y guarda el valor resultante en la clave. Devuelve `false` si el texto supera `kMaxTexto`, no es JSON válido, la clave es inválida o se alcanzó el máximo de claves. |
| `Tipo tipo(const std::string & clave) const` | Devuelve el tipo del valor guardado en la clave, o `Tipo::Ninguno` si la clave no existe. |
| `bool existe(const std::string & clave) const` | Devuelve `true` si la clave está guardada. |
| `double numero(const std::string & clave,double porDefecto=0.0) const` | Devuelve el número guardado en la clave, o `porDefecto` si la clave no existe o su valor no es numérico. |
| `std::string texto(const std::string & clave,const std::string & porDefecto={}) const` | Devuelve el texto guardado en la clave, o `porDefecto` si la clave no existe o su valor no es texto. |
| `bool logico(const std::string & clave,bool porDefecto=false) const` | Devuelve el valor lógico guardado en la clave, o `porDefecto` si la clave no existe o su valor no es lógico. |
| `std::string json(const std::string & clave) const` | Devuelve el valor de la clave serializado como JSON compacto, sea del tipo que sea, o una cadena vacía si la clave no existe. |
| `bool borrar(const std::string & clave)` | Elimina la clave y notifica el cambio. Devuelve `false` si la clave no existía. |
| `void limpiar()` | Elimina todas las claves sin notificar a los oyentes. |
| `std::size_t cantidad() const` | Devuelve la cantidad de claves guardadas. |
| `std::vector<std::string> claves() const` | Devuelve todas las claves guardadas en orden alfabético. |
| `std::string serializarJson() const` | Devuelve todos los datos como un objeto JSON indentado. |
| `std::string serializarJsonPorPrefijo(const std::string & prefijo) const` | Devuelve como objeto JSON indentado solo las claves que comienzan por `prefijo`, o todas si el prefijo está vacío. |
| `static bool escribirTextoAtomico(const std::string & ruta,const std::string & texto,std::string * error=nullptr)` | Escribe `texto` en un archivo `.tmp` junto a `ruta`, creando los directorios necesarios, y lo renombra sobre el destino (borrándolo primero si el renombrado falla). Devuelve `false` y completa `error` si la ruta está vacía o la escritura o el reemplazo fallan. |
| `bool guardar(const std::string & ruta,std::string * error=nullptr) const` | Escribe todos los datos como objeto JSON en `ruta` de forma atómica. Devuelve `false` y completa `error` si la ruta está vacía o la escritura falla. |
| `bool cargar(const std::string & ruta,std::string * error=nullptr)` | Reemplaza todos los datos por los del archivo JSON de `ruta`; equivale a `cargar(ruta, false, error)`. Si falla no modifica nada y devuelve `false`. |
| `bool cargar(const std::string & ruta,bool mezclar,std::string * error=nullptr)` | Lee un objeto JSON del archivo de `ruta` y reemplaza los datos, o con `mezclar` los combina conservando las claves que el archivo no trae; luego notifica cada clave modificada. Devuelve `false` sin cambiar nada si el archivo no existe, supera `kMaxArchivo`, no es un objeto válido, tiene claves inválidas o excede `kMaxClaves`. |
| `std::uint64_t suscribirCambio(const void * dueno,const std::string & patron,bool esPrefijo,CallbackCambio cb,std::function<void ()> liberar={})` | Registra un callback asociado a `dueno` que se invoca cuando cambia la clave `patron` o, con `esPrefijo`, cualquier clave que empiece por él; `liberar` se llama una vez al quitarlo. Devuelve el id de la suscripción, o 0 si el callback está vacío o el patrón es inválido (en ese caso llama a `liberar`). |
| `bool desuscribirCambio(std::uint64_t id)` | Desactiva la suscripción con ese id y la libera, o difiere la liberación si su callback se está ejecutando. Devuelve `false` si el id es 0 o no corresponde a una suscripción activa. |
| `void quitarOyentesDe(const void * dueno)` | Desactiva y libera las suscripciones de `dueno` (todas si es `nullptr`); las que se están ejecutando se liberan al terminar su llamada. |
| `static DatosPartida & global()` | Devuelve la instancia única de `DatosPartida` del proceso, creada en la primera llamada. |
| `bool fijar(const std::string & clave,nlohmann::json valor)` | Guarda el valor JSON en la clave y notifica el cambio solo si el valor es distinto del existente. Devuelve `false` si la clave está vacía o supera `kMaxClave`, o si es nueva y ya hay `kMaxClaves` claves. |
| `void notificarCambio(const std::string & clave)` | Invoca, sobre una copia de la lista, los callbacks activos cuyo patrón coincide con la clave (exacto o por prefijo), capturando y registrando sus excepciones. Limita la reentrada a 16 niveles y, al volver al nivel externo, elimina las suscripciones inactivas. |
| `static bool claveValida(const std::string & clave)` | Devuelve `true` si la clave no está vacía y tiene como máximo `kMaxClave` caracteres. |
| `static Tipo tipoDe(const nlohmann::json & valor)` | Devuelve el `Tipo` correspondiente a un valor JSON: `Numero`, `Texto`, `Logico`, o `Json` para cualquier otro. |

#### `enum DatosPartida::Tipo`

Tipo del valor guardado en una clave: `Ninguno` (no existe), `Numero`, `Texto`, `Logico` o `Json`.

#### `struct DatosPartida::SuscripcionCambio`

Estado interno de una suscripción a cambios: id, dueño, patrón, si es prefijo, callback, función de liberación y los indicadores `activa`, `enUso` y `liberada` que controlan la liberación diferida.

| Función | Descripción |
|---|---|
| `void liberarSeguro()` | Libera la suscripción una única vez: borra el callback e invoca la función `liberar` si existe. |

### [`Behaviour/DatosPartida.cpp`](../../FunshiEngineGL/src/Behaviour/DatosPartida.cpp)

#### Funciones libres e internas

| Función | Descripción |
|---|---|
| `void fallo(std::string * error,const std::string & motivo)` | Copia el motivo de fallo en `error` si no es nulo y lo escribe en `std::cerr` con el prefijo `[partida]`. |

### [`Behaviour/EscenaScript.h`](../../FunshiEngineGL/src/Behaviour/EscenaScript.h)

#### `class MotorScript::Escenas`

Envoltorio C++ para scripts sobre los servicios de escenas de `ScriptServices` (requiere versión 18 o superior; algunas operaciones exigen 22, 23, 26 o 27). Permite pedir cambios y recargas de escena, llevar o mantener objetos entre escenas, consultar la escena actual y suscribirse a los avisos de carga y descarga; se obtiene desde `IScriptBehaviour::escenas()`.

| Función | Descripción |
|---|---|
| `explicit Escenas(const ScriptServices * s)` | Construye el envoltorio sobre la tabla de servicios; si es nula o de versión menor que 18 guarda `nullptr` y todas las operaciones quedan sin efecto. |
| `bool cargar(const std::string & nombre) const` | Pide pasar al terminar el frame a la escena indicada por nombre (sin distinguir mayúsculas) o id. Devuelve `false` si no existe, si ya se pidió otro cambio en este frame o si no hay servicios. |
| `bool cargar(const std::string & nombre,void * objeto) const` | Marca la instancia `objeto` (y sus hijos) para llevarla y pide el cambio a la escena indicada. Devuelve `false` si el objeto es nulo, no se pudo marcar o el cambio no se aceptó. |
| `bool cargarIndice(int indice) const` | Pide pasar a la escena con el índice dado al terminar el frame (requiere servicios v22). Devuelve `false` si no se aceptó. |
| `bool cargarIndice(int indice,void * objeto) const` | Marca la instancia `objeto` para llevarla y pide pasar a la escena con el índice dado. Devuelve `false` si el objeto es nulo, no se pudo marcar o el cambio no se aceptó. |
| `bool llevar(void * objeto) const` | Marca una instancia y sus hijos para trasladarlos en el próximo cambio de escena (requiere servicios v23). Devuelve `false` si el objeto es nulo o la operación no está disponible. |
| `bool mantenerEntreEscenas(void * objeto,bool mantener=true) const` | Marca o desmarca una instancia para que persista en todos los cambios de escena (requiere servicios v23). Devuelve `false` si el objeto es nulo o la operación no está disponible. |
| `bool mantenerUnico(void * objeto,const std::string & clave,bool reemplazarCopiasPorNombre=false) const` | Marca una instancia como persistente con una clave única; si ya hay otra viva con la misma clave, el duplicado se desactiva y destruye y devuelve `false`. Con `reemplazarCopiasPorNombre` (requiere v27) también descarta copias del mismo nombre en la escena destino; sin v27 esa opción hace que devuelva `false`. |
| `bool esPersistente(const void * objeto) const` | Devuelve `true` si la instancia está marcada para persistir entre escenas (requiere servicios v23). |
| `bool recargar() const` | Pide volver a empezar la escena abierta (requiere servicios v22). Devuelve `false` si no se aceptó. |
| `std::string actual() const` | Devuelve el nombre de la escena abierta, o una cadena vacía si no hay servicios. |
| `std::string actualId() const` | Devuelve el id de la escena abierta, o una cadena vacía si no hay servicios v22. |
| `int actualIndice() const` | Devuelve el índice de la escena abierta, o -1 si no hay servicios v22. |
| `int cantidad() const` | Devuelve la cantidad de escenas del proyecto, o 0 si no hay servicios. |
| `std::string nombre(int indice) const` | Devuelve el nombre de la escena con el índice dado, o una cadena vacía si no existe o no hay servicios. |
| `bool existe(const std::string & nombre) const` | Devuelve `true` si existe una escena con ese nombre o id (requiere servicios v22). |
| `int alCargarEscena(std::function<void (const std::string & escena,const std::string & anterior)> f) const` | Registra una función que recibe la escena abierta y la anterior cuando la escena nueva ya está abierta y sus scripts pasaron por `onStart` (al entrar en Play, `anterior` llega vacía). Devuelve un id para `quitarOyente`, o 0 si no se pudo registrar. |
| `int alDescargarEscena(std::function<void (const std::string & escena,const std::string & siguiente)> f) const` | Registra una función que recibe la escena que se deja y la siguiente, invocada antes de `onStop` cuando se cambia de escena. Devuelve un id para `quitarOyente`, o 0 si no se pudo registrar. |
| `bool quitarOyente(int id) const` | Quita el oyente de escena con ese id (requiere servicios v22). Devuelve `false` si no existía. |
| `bool v22() const` | Devuelve `true` si hay servicios de versión 22 o superior. |
| `bool v23() const` | Devuelve `true` si hay servicios de versión 23 o superior. |
| `bool v26() const` | Devuelve `true` si hay servicios de versión 26 o superior. |
| `bool v27() const` | Devuelve `true` si hay servicios de versión 27 o superior. |
| `static std::string texto(const char * t)` | Convierte una cadena C en `std::string`, devolviendo una cadena vacía si el puntero es nulo. |
| `int suscribir(int aviso,std::function<void (const std::string &,const std::string &)> f) const` | Crea un `Oyente` en el heap y lo registra para el aviso indicado (1 cargar, 2 descargar) mediante `escenaSuscribir`, que asume su liberación. Devuelve el id, o 0 si la función está vacía o no hay servicios v22. |

#### `struct MotorScript::Escenas::Oyente`

Adaptador que guarda en el heap la `std::function` de un oyente de escena y expone las funciones estáticas `llamar` y `liberar` que el motor invoca por la interfaz C de servicios.

| Función | Descripción |
|---|---|
| `static void llamar(void * d,const AvisoEscenaScript * a)` | Invoca la función del oyente apuntado por `d` con los nombres de escena del aviso convertidos a `std::string`. |
| `static void liberar(void * d)` | Destruye el `Oyente` apuntado por `d`. |

#### `class MotorScript::Partida`

Envoltorio C++ para scripts sobre los datos de partida expuestos por `ScriptServices` (requiere versión 22; guardado en carpeta de usuario v26 y suscripciones y prefijos v27). Lee y escribe pares clave/valor que sobreviven a los cambios de escena, los guarda y carga en archivos y notifica cambios; se obtiene desde `IScriptBehaviour::partida()`.

| Función | Descripción |
|---|---|
| `explicit Partida(const ScriptServices * s)` | Construye el envoltorio sobre la tabla de servicios; si es nula o de versión menor que 22 guarda `nullptr` y las operaciones devuelven valores por defecto. |
| `bool disponible() const` | Devuelve `true` si hay servicios de partida disponibles. |
| `bool fijar(const std::string & clave,double valor) const` | Guarda un número en la clave. Devuelve `false` si no hay servicios o el motor rechaza la clave. |
| `bool fijar(const std::string & clave,int valor) const` | Guarda un entero en la clave como número `double`. Devuelve `false` si no se pudo guardar. |
| `bool fijar(const std::string & clave,bool valor) const` | Guarda un valor lógico en la clave. Devuelve `false` si no se pudo guardar. |
| `bool fijar(const std::string & clave,const std::string & valor) const` | Guarda un texto en la clave. Devuelve `false` si no se pudo guardar. |
| `bool fijar(const std::string & clave,const char * valor) const` | Guarda una cadena C como texto en la clave (un puntero nulo se guarda como texto vacío). Devuelve `false` si no se pudo guardar. |
| `bool fijarJson(const std::string & clave,const std::string & valorJson) const` | Guarda en la clave el valor JSON descrito por `valorJson`. Devuelve `false` si el JSON es inválido o no hay servicios. |
| `Tipo tipo(const std::string & clave) const` | Devuelve el tipo del valor de la clave, o `Tipo::Ninguno` si no existe o no hay servicios. |
| `bool existe(const std::string & clave) const` | Devuelve `true` si la clave tiene un valor guardado. |
| `double numero(const std::string & clave,double porDefecto=0.0) const` | Devuelve el número de la clave, o `porDefecto` si no existe, es de otro tipo o no hay servicios. |
| `std::string texto(const std::string & clave,const std::string & porDefecto="") const` | Devuelve el texto de la clave, o `porDefecto` si no existe, es de otro tipo o no hay servicios. |
| `bool logico(const std::string & clave,bool porDefecto=false) const` | Devuelve el valor lógico de la clave, o `porDefecto` si no existe, es de otro tipo o no hay servicios. |
| `std::string json(const std::string & clave) const` | Devuelve el valor de la clave serializado como JSON, o una cadena vacía si no existe. |
| `bool borrar(const std::string & clave) const` | Elimina la clave. Devuelve `false` si no existía o no hay servicios. |
| `void limpiar() const` | Elimina todos los datos de partida. |
| `std::vector<std::string> claves() const` | Devuelve todas las claves en orden alfabético, consultándolas una a una por índice; vacío si no hay servicios. |
| `bool guardar(const std::string & ruta) const` | Guarda todos los datos en un archivo JSON con ruta relativa a la carpeta del juego. Devuelve `false` si falla. |
| `bool cargar(const std::string & ruta) const` | Reemplaza todos los datos por los del archivo JSON indicado; si falla no cambia nada y devuelve `false`. |
| `std::string directorioGuardado() const` | Devuelve el directorio de guardado portable del juego, o una cadena vacía si los servicios no lo ofrecen (requiere v26). |
| `bool guardarEnUsuario(const std::string & nombreArchivoRelativo) const` | Guarda todos los datos en un archivo con ruta relativa (sin `..`) dentro de la carpeta de guardado del usuario (requiere v26). Devuelve `false` si falla o no está disponible. |
| `bool guardarEnUsuarioPorPrefijo(const std::string & nombreArchivoRelativo,const std::string & prefijo) const` | Guarda en la carpeta del usuario solo las claves que comienzan por `prefijo` (requiere v27). Devuelve `false` si falla o no está disponible. |
| `bool cargarDeUsuario(const std::string & nombreArchivoRelativo,bool mezclar=false) const` | Carga los datos de un archivo de la carpeta del usuario; con `mezclar` conserva las claves que el archivo no trae (requiere v27, sin `mezclar` basta v26). Devuelve `false` si falla o la variante pedida no está disponible. |
| `int guardarEnUsuarioAsincrono(const std::string & nombreArchivoRelativo,std::function<void (bool)> alTerminar={}) const` | Serializa los datos en el hilo principal, los escribe en segundo plano en la carpeta del usuario y entrega el resultado a `alTerminar` en el hilo principal (requiere v26). Devuelve el id del guardado, o 0 si no está disponible o la ruta es inválida. |
| `int guardarEnUsuarioPorPrefijoAsincrono(const std::string & nombreArchivoRelativo,const std::string & prefijo,std::function<void (bool)> alTerminar={}) const` | Igual que `guardarEnUsuarioAsincrono` pero solo con las claves que comienzan por `prefijo` (requiere v27). Devuelve el id del guardado, o 0 si no está disponible o la ruta es inválida. |
| `std::uint64_t alCambiar(const std::string & clave,std::function<void (const std::string &)> cb) const` | Registra una función que recibe la clave cuando cambia exactamente esa clave (requiere v27). Devuelve el id de la suscripción, o 0 si no se pudo registrar. |
| `std::uint64_t alCambiarPrefijo(const std::string & prefijo,std::function<void (const std::string &)> cb) const` | Registra una función que recibe la clave cuando cambia cualquier clave que empiece por `prefijo` (requiere v27). Devuelve el id de la suscripción, o 0 si no se pudo registrar. |
| `bool desuscribirCambio(std::uint64_t id) const` | Quita la suscripción a cambios con ese id (requiere v27). Devuelve `false` si no existía o no está disponible. |
| `std::uint64_t suscribirCambio(const std::string & patron,bool esPrefijo,std::function<void (const std::string &)> cb) const` | Crea un `CallbackCambio` en el heap y lo registra con `partidaSuscribirCambio` para la clave exacta o el prefijo. Devuelve el id, o 0 si la función está vacía o no hay servicios v27. |

#### `enum MotorScript::Partida::Tipo`

Tipo del valor de una clave de partida: `Ninguno`, `Numero`, `Texto`, `Logico` o `Json`; coincide con `DatosPartida::Tipo`.

#### `struct MotorScript::Partida::CallbackGuardado`

Adaptador que guarda en el heap la función de fin de un guardado asíncrono y expone `llamar` y `liberar` para la interfaz C de servicios.

| Función | Descripción |
|---|---|
| `static void llamar(void * d,bool ok)` | Invoca la función guardada en `d` con el resultado `ok` del guardado. |
| `static void liberar(void * d)` | Destruye el `CallbackGuardado` apuntado por `d`. |

#### `struct MotorScript::Partida::CallbackCambio`

Adaptador que guarda en el heap la función de una suscripción a cambios de partida y expone `llamar` y `liberar` para la interfaz C de servicios.

| Función | Descripción |
|---|---|
| `static void llamar(void * d,const char * clave)` | Invoca la función guardada en `d` con la clave modificada convertida a `std::string` (vacía si es nula). |
| `static void liberar(void * d)` | Destruye el `CallbackCambio` apuntado por `d`. |

### [`Behaviour/EventosScript.h`](../../FunshiEngineGL/src/Behaviour/EventosScript.h)

#### `class EventosScript`

Bus global de eventos para scripts C++, Java y Kotlin: distribuye eventos internos del motor (colisiones, ciclo de escenas y paso fijo de física) y eventos personalizados publicados por scripts, filtrables por nombre, objeto y etiquetas. Cada suscripción pertenece a la instancia de script que la creó, el despacho sigue el orden de los ids y la emisión recursiva está acotada a 16 niveles; se accede con `global()`.

| Función | Descripción |
|---|---|
| `static bool esEventoDelMotor(const std::string & nombre)` | Devuelve `true` si el nombre corresponde a un evento reservado del motor: `ColisionInicio`, `ColisionPersistencia`, `ColisionFin`, `EscenaCargada`, `EscenaDescargada` o `PasoFijo`. |
| `static const char * nombreColision(int tipoContacto)` | Devuelve el nombre del evento de colisión para el tipo de contacto (1 `ColisionInicio`, 2 `ColisionPersistencia`, 3 `ColisionFin`), o una cadena vacía para otros valores. |
| `std::int64_t suscribir(Dueno dueno,const Filtro & filtro,Oyente oyente,Funcion liberar={})` | Registra un oyente con el filtro dado asociado a `dueno`; si el filtro trae `claveUnica` y el dueño ya tiene una suscripción activa con el mismo evento y clave, la suelta antes de crear la nueva. Devuelve un id mayor que 0, o 0 si el oyente está vacío o falta el nombre de evento (en ese caso llama a `liberar`). |
| `bool desuscribir(std::int64_t id)` | Quita la suscripción con ese id y la suelta, difiriendo la liberación si su oyente se está ejecutando. Devuelve `false` si el id no es positivo o no existe. |
| `void quitarDe(Dueno dueno)` | Quita y suelta todas las suscripciones de `dueno`; con `nullptr` quita todas. |
| `std::size_t oyentes(Dueno dueno=nullptr) const` | Devuelve la cantidad de suscripciones de `dueno`, o el total si es `nullptr`. |
| `std::size_t oyentesDeEvento(const std::string & nombreEvento) const` | Devuelve la cantidad de suscripciones al evento indicado, o el total si el nombre está vacío. Lo lee del conteo por nombre de evento, sin recorrer las suscripciones. |
| `bool hayOyentesDeColision() const` | Devuelve `true` si alguna suscripción escucha `ColisionInicio`, `ColisionPersistencia` o `ColisionFin`. La escena lo consulta antes de armar los datos de cada colisión. |
| `bool publicarPersonalizado(const std::string & nombre,const std::string & datos,void * emisor=nullptr)` | Emite de forma síncrona un evento personalizado con la carga `datos` y el emisor opcional. Devuelve `false` si el nombre está vacío o es un evento reservado del motor. |
| `void emitirMotor(const Datos & datos)` | Emite una copia del evento con origen `Motor`; no hace nada si el nombre está vacío. Uso reservado a subsistemas del motor. |
| `void emitirColision(int tipoContacto,const DatosColision & colision)` | Construye y emite el evento de colisión correspondiente al tipo de contacto (1 a 3) con los datos dados; ignora tipos desconocidos. |
| `void emitirPasoFijo(float segundos)` | Emite el evento `PasoFijo` con la duración del subpaso de física en segundos como texto, solo si hay al menos un oyente suscrito a ese evento. |
| `static EventosScript & global()` | Devuelve la instancia única del bus de eventos del proceso, creada en la primera llamada. |
| `static bool coincide(const Filtro & filtro,const Datos & datos)` | Devuelve `true` si el evento cumple el filtro: mismo nombre, el objeto filtrado (si hay) es el emisor o uno de los objetos de la colisión, y las etiquetas filtradas coinciden con las de la colisión en cualquier orden. Con etiquetas en el filtro, un evento que no es de colisión no coincide. |
| `void emitirInterno(const Datos & datos)` | Toma en orden de id las suscripciones activas que coinciden con el evento y llama a cada oyente con el dueño en curso de `TareasScript` fijado, capturando y registrando sus excepciones y liberando los que se quitaron durante su llamada. Descarta la emisión con un mensaje en `std::cerr` si se alcanzó la profundidad máxima de 16. |
| `void soltar(const std::shared_ptr<Suscripcion> & s)` | Marca la suscripción como inactiva y, si su oyente no se está ejecutando, lo borra e invoca su `liberar`; en caso contrario la liberación ocurre al terminar la llamada en curso. |
| `void sumarAlConteo(const std::string & nombreEvento)` | Suma una suscripción al conteo por nombre de evento que usan `oyentesDeEvento` y `hayOyentesDeColision`. |
| `void restarDelConteo(const std::string & nombreEvento)` | Resta una suscripción del conteo del evento y quita la entrada cuando llega a cero. |

#### `enum EventosScript::Origen`

Origen de un evento: `Motor` (1) para los emitidos por subsistemas internos o `Personalizado` (2) para los publicados por scripts.

#### `struct EventosScript::DatosColision`

Datos de un evento de colisión: tipo de contacto (1 inicio, 2 persistencia, 3 fin), objetos y colliders involucrados con sus ids, nombres y etiquetas, punto y normal de contacto, impulso y si es un sensor.

#### `struct EventosScript::Datos`

Evento que recibe un oyente: nombre, origen, carga de texto `datos`, objeto emisor opcional y, si `esColision` es verdadero, los datos de colisión.

#### `struct EventosScript::Filtro`

Criterio de una suscripción: nombre del evento (obligatorio), objeto opcional que debe ser el emisor o participar en la colisión, etiquetas opcionales de los objetos de la colisión y una `claveUnica` que evita suscripciones duplicadas del mismo dueño.

#### `struct EventosScript::Suscripcion`

Estado interno de una suscripción: id, dueño, filtro, oyente, función de liberación, indicador `activa` y contador `enUso` de llamadas en curso.

### [`Behaviour/IScriptBehaviour.h`](../../FunshiEngineGL/src/Behaviour/IScriptBehaviour.h)

#### `class IScriptBehaviour`

Interfaz base de los comportamientos de script C++ que el motor carga desde bibliotecas dinámicas mediante la fábrica `FUNSHI_CREAR_COMPORTAMIENTO`. Define el ciclo de vida (`onStart`, `onUpdate`, colisiones, `onEnable`, `onDisable`, `onStop`), recibe inyectadas la tabla `api` de acceso a `GameObject` y la tabla `servicios`, y ofrece ayudantes que comprueban la versión de esas tablas antes de usar tareas, efectos de pantalla, capas, red, escenas, partida, tiempo y materiales.

| Función | Descripción |
|---|---|
| `virtual ~IScriptBehaviour()` | Destructor virtual vacío que permite destruir comportamientos derivados a través de un puntero a la interfaz. |
| `virtual void onStart(GameObject * owner) = 0` | Método virtual puro que el motor invoca una vez al iniciar el comportamiento sobre su `GameObject` dueño. |
| `virtual void onUpdate(GameObject * owner,float deltaTime) = 0` | Método virtual puro que el motor invoca en cada frame con el dueño y el tiempo transcurrido `deltaTime` en segundos. |
| `virtual void onCollisionEnter(GameObject * owner,Collider * propio,Collider * otro)` | Gancho virtual invocado cuando el collider propio empieza a tocar a otro; la implementación base no hace nada. |
| `virtual void onCollisionStay(GameObject * owner,Collider * propio,Collider * otro)` | Gancho virtual invocado mientras el collider propio sigue en contacto con otro; la implementación base no hace nada. |
| `virtual void onCollisionExit(GameObject * owner,Collider * propio,Collider * otro)` | Gancho virtual invocado cuando el collider propio deja de tocar a otro; la implementación base no hace nada. |
| `virtual void conectarApi(const MotorScript::ApiScriptGameObject * tabla)` | Recibe la tabla de funciones de acceso a `GameObject` implementada en el ejecutable del motor y la guarda en `api`, de modo que la biblioteca del script no enlaza símbolos del motor. |
| `virtual void onEnable(GameObject * owner)` | Gancho virtual invocado en Play cuando el `GameObject` pasa a estar activo, incluso por cambios en sus ancestros; la implementación base no hace nada. |
| `virtual void onDisable(GameObject * owner)` | Gancho virtual invocado en Play cuando el `GameObject` pasa a estar inactivo, incluso por cambios en sus ancestros; la implementación base no hace nada. |
| `virtual void onStop(GameObject * owner)` | Gancho virtual invocado al salir del modo Play para que el script libere sus recursos; la implementación base no hace nada. |
| `int enSegundoPlano(std::function<void ()> trabajo,std::function<void ()> alTerminar={})` | Encola `trabajo` en un hilo de trabajo y, al terminar, ejecuta `alTerminar` en el hilo principal; la tarea pertenece al script y se cancela al detenerlo, recargarlo o cambiar de escena (requiere servicios v20). Devuelve el id de la tarea, o 0 si no se pudo encolar. |
| `int enHiloPrincipal(std::function<void ()> funcion)` | Encola la función para ejecutarse en el hilo principal antes del próximo `onUpdate`; puede llamarse desde un trabajo en segundo plano (requiere servicios v20). Devuelve el id de la tarea, o 0 si no se pudo. |
| `int despues(float segundos,std::function<void ()> funcion)` | Programa la función para ejecutarse en el hilo principal tras `segundos` de tiempo de juego, sin contar la pausa (requiere servicios v20). Devuelve el id de la tarea, o 0 si no se pudo. |
| `bool cancelarTarea(int id)` | Cancela la tarea con ese id. Devuelve `false` si no existe o no hay servicios v20. |
| `bool tareaCancelada() const` | Dentro de un trabajo en segundo plano, devuelve `true` si la tarea en curso fue cancelada, para poder terminarla antes. |
| `bool esHiloPrincipal() const` | Devuelve `true` si se ejecuta en el hilo principal; sin servicios v20 siempre devuelve `true`. |
| `bool fijarEfectoPantalla(const char * nombre,float intensidad,float segundos=0.0f)` | Activa o ajusta el efecto de pantalla definido por el shader de fragmentos `nombre` del proyecto, llevando su intensidad (0 a 1) al valor indicado en `segundos` (0 aplica de inmediato); solo se ve en el juego (requiere servicios v28). Devuelve `false` si no se aplicó. |
| `float efectoPantalla(const char * nombre) const` | Devuelve la intensidad actual del efecto de pantalla indicado, o 0 si no existe o no hay servicios v28. |
| `bool fijarParametroEfectoPantalla(const char * nombre,int indice,float valor)` | Fija el parámetro numérico de índice `indice` del efecto de pantalla indicado (requiere servicios v28). Devuelve `false` si no se aplicó. |
| `void quitarEfectosPantalla()` | Quita todos los efectos de pantalla activos (requiere servicios v28). |
| `bool raycastCapas(float ox,float oy,float oz,float dx,float dy,float dz,float alcance,unsigned int mascaraCapas,float * distancia=nullptr,void ** collider=nullptr)` | Lanza un rayo desde el origen en la dirección dada hasta `alcance` que solo impacta colliders de las capas incluidas en `mascaraCapas`; si acierta escribe la distancia y el collider en los punteros opcionales (requiere servicios v29). Devuelve `true` si hubo impacto. |
| `bool raycastIgnorando(float ox,float oy,float oz,float dx,float dy,float dz,float alcance,const GameObject * ignorarObjeto,unsigned int mascaraCapas=0xFFFFFFFFu,float * distancia=nullptr,void ** collider=nullptr)` | Lanza un rayo filtrado por capas que ignora los colliders de `ignorarObjeto`, y escribe la distancia y el collider impactado en los punteros opcionales (requiere servicios v30). Devuelve `true` si hubo impacto. |
| `unsigned int mascaraDeCapa(const char * nombre) const` | Devuelve el bit de máscara de la capa con ese nombre, combinable con `\|`, o 0 si no existe o no hay servicios v29. |
| `bool cuerpoDormido(const GameObject * objeto) const` | Devuelve `true` si el cuerpo físico del objeto está dormido (requiere servicios v29). |
| `bool despertarCuerpo(GameObject * objeto)` | Despierta el cuerpo físico del objeto. Devuelve `false` si no tiene cuerpo o no hay servicios v29. |
| `const char * calidadPerfil() const` | Devuelve el perfil de calidad gráfica actual (`bajo`, `medio`, `alto` o `personalizado`); sin servicios v29 devuelve `personalizado`. |
| `bool calidadFijarPerfil(const char * perfil)` | Aplica el perfil de calidad gráfica indicado. Devuelve `false` si el perfil no es válido o no hay servicios v29. |
| `template<class T,void (T::* Metodo)(float)> std::int64_t alPasoFijo(T * propio)` | Suscribe el método `Metodo` de `propio` al evento `PasoFijo`, de modo que se invoca al empezar cada subpaso fijo de la física con su duración en segundos; la suscripción se libera al detener o descargar el script (requiere servicios v29). Devuelve el id de la suscripción, o 0 si no se pudo. |
| `MotorScript::Red red() const` | Devuelve un envoltorio `MotorScript::Red` sobre los servicios de red de este script. |
| `MotorScript::Escenas escenas() const` | Devuelve un envoltorio `MotorScript::Escenas` sobre los servicios de escenas de este script. |
| `MotorScript::Partida partida() const` | Devuelve un envoltorio `MotorScript::Partida` sobre los datos de partida de este script. |
| `void cerrarJuego() const` | Pide cerrar el juego si los servicios v32 ofrecen la operación. |
| `void fijarEscalaTiempo(float escala) const` | Fija la escala de tiempo global del juego si los servicios v32 ofrecen la operación. |
| `float escalaTiempo() const` | Devuelve la escala de tiempo global del juego, o 1 si los servicios v32 no la ofrecen. |
| `float deltaTimeSinEscala() const` | Devuelve la duración del último frame en segundos sin aplicar la escala de tiempo, o 0 si los servicios v32 no la ofrecen. |
| `std::vector<GameObject * > objetosConEtiqueta(const char * etiqueta) const` | Devuelve todos los `GameObject` con la etiqueta indicada, consultando primero el total y luego llenando un vector del tamaño exacto; vacío si no hay servicios v15 o la etiqueta es nula. |
| `std::vector<GameObject * > objetosConNombre(const char * nombre) const` | Devuelve todos los `GameObject` con el nombre indicado, consultando primero el total y luego llenando un vector del tamaño exacto; vacío si no hay servicios v15 o el nombre es nulo. |
| `bool materialFijarOpacidad(GameObject * objeto,float opacidad) const` | Fija la opacidad del material del objeto mediante la `api` v19. Devuelve `false` si no se aplicó o la operación no está disponible. |
| `bool materialFijarModoTransparencia(GameObject * objeto,int modo,float umbralRecorte=0.5f) const` | Fija el modo de transparencia del material del objeto y el umbral de recorte usado en el modo de recorte, mediante la `api` v19. Devuelve `false` si no se aplicó. |
| `bool materialFijarUvOffset(GameObject * objeto,float u,float v) const` | Fija el desplazamiento de coordenadas UV del material del objeto mediante la `api` v19. Devuelve `false` si no se aplicó. |
| `bool materialFijarUvScale(GameObject * objeto,float u,float v) const` | Fija la escala de coordenadas UV del material del objeto mediante la `api` v19. Devuelve `false` si no se aplicó. |
| `bool materialFijarShader(GameObject * objeto,const char * rutaFragment,const char * rutaVertex=nullptr) const` | Asigna al material del objeto el shader de fragmentos `rutaFragment` y, opcionalmente, el de vértices `rutaVertex` mediante la `api` v19; una ruta nula o vacía restaura el shader estándar. Devuelve `false` si no se aplicó. |
| `int modeloCantidadVertices(const GameObject * objeto) const` | Devuelve la cantidad de vértices del modelo del objeto, o 0 si no tiene modelo o la `api` v19 no está disponible. |
| `int modeloLeerVertices(const GameObject * objeto,float * outXyz,int maxVertices) const` | Copia hasta `maxVertices` posiciones XYZ del modelo del objeto en `outXyz` y devuelve la cantidad copiada, o 0 si no se pudo. |
| `bool modeloActualizarVertices(GameObject * objeto,const float * xyz,int cantidadVertices,bool recalcularNormales=true) const` | Reemplaza las posiciones locales de los vértices del modelo del objeto por las de `xyz` (clonando la malla compartida si hace falta) y, si `recalcularNormales` es verdadero, recalcula las normales. Devuelve `false` si no se aplicó. |
| `virtual std::vector<ReflejoScripts::DefCampo> camposReflejados() const` | Devuelve las definiciones de los campos editables del script; los scripts que usan las macros `REFLECT_*` lo implementan y la versión base devuelve un vector vacío. |

#### `struct IScriptBehaviour::ParTareas`

Par de funciones (`primera` y `segunda`) guardado en el heap para pasar lambdas con captura a la interfaz C de tareas, con funciones estáticas para ejecutarlas y liberarlas.

| Función | Descripción |
|---|---|
| `static void correrPrimera(void * d)` | Ejecuta la función `primera` del `ParTareas` apuntado por `d`. |
| `static void correrSegunda(void * d)` | Ejecuta la función `segunda` del `ParTareas` apuntado por `d`. |
| `static void liberar(void * d)` | Destruye el `ParTareas` apuntado por `d`. |

### [`Behaviour/ManifiestoScriptsPrecompilados.h`](../../FunshiEngineGL/src/Behaviour/ManifiestoScriptsPrecompilados.h)

#### `struct EntradaScriptPrecompilado`

Entrada de un manifiesto de scripts precompilados: ruta relativa del fuente, clase, lenguaje y ruta relativa del artefacto compilado.

#### `struct ManifiestoScriptsPrecompilados`

Manifiesto que asocia los fuentes de scripts de un proyecto exportado con sus artefactos compilados en `scripts_bin`, junto con la versión del formato, la versión de runtime y de API de scripts y la plataforma. Ofrece funciones estáticas para escribirlo y leerlo como JSON y para localizar el artefacto de un script con una caché protegida por mutex.

| Función | Descripción |
|---|---|
| `static std::string normalizarRutaRelativa(const std::string & ruta)` | Convierte `\` en `/`, quita los prefijos `./` y las barras iniciales y compacta barras repetidas; devuelve la ruta resultante. |
| `static std::string extraerClaveRelativa(const std::string & dirBase,const std::string & fuente)` | Calcula la clave relativa de un fuente: su ruta relativa canónica a `dirBase` si queda dentro de él; si no, la parte desde la última carpeta `scripts/` con prefijo `Scripts/`; y en último caso la ruta normalizada. Devuelve una cadena vacía si `fuente` está vacío. |
| `static std::string rutaPorDefecto(const std::string & dirBase)` | Devuelve la ruta `scripts_bin/manifiesto.json` dentro de `dirBase`, o una cadena vacía si `dirBase` está vacío. |
| `static std::string directorioBaseRuntime()` | Devuelve el directorio base de los scripts precompilados: el valor de la variable de entorno `FUNSHI_PRECOMPILED_DIR` si está definida y no vacía, o el directorio del ejecutable. |
| `static bool escribir(const std::string & rutaArchivo,const ManifiestoScriptsPrecompilados & manifiesto)` | Escribe el manifiesto como JSON indentado en `rutaArchivo`, creando los directorios necesarios, normalizando las rutas de las entradas y derivando `apiVersion` de `runtimeVersion` si está vacía; invalida la caché de ese archivo. Devuelve `false` si la ruta está vacía o la escritura falla. |
| `static bool leer(const std::string & rutaArchivo,ManifiestoScriptsPrecompilados & salida)` | Lee el manifiesto JSON de `rutaArchivo` en `salida`, normalizando rutas, derivando `apiVersion` si falta y descartando entradas sin artefacto o sin lenguaje. Devuelve `false` si el archivo no se puede abrir o interpretar, no es un objeto o su `version` es menor que 1. |
| `static bool buscarArtefacto(const std::string & dirBase,const std::string & fuente,const std::string & clase,const std::string & lenguaje,int runtimeEsperado,std::string & rutaArtefactoOut,std::string & errorOut)` | Busca en el manifiesto de `dirBase` (cacheado bajo mutex y recargado si cambió) el artefacto del fuente por lenguaje, ruta y clase, luego por lenguaje y ruta, y por último por nombre de archivo si es único. Devuelve `true` y su ruta en `rutaArtefactoOut` si existe en disco; devuelve `false`, con mensaje en `errorOut`, si la versión de runtime no coincide con `runtimeEsperado`. |

### [`Behaviour/ManifiestoScriptsPrecompilados.cpp`](../../FunshiEngineGL/src/Behaviour/ManifiestoScriptsPrecompilados.cpp)

#### `struct (anónimo)::CacheManifiesto`

Caché en memoria de un manifiesto de scripts precompilados leído de disco, invalidada por fecha de modificación y tamaño del archivo, con índices por lenguaje y ruta más clase, por lenguaje y ruta, y por lenguaje y nombre de archivo (con conteo de coincidencias).

#### Funciones libres e internas

| Función | Descripción |
|---|---|
| `std::string aMinusculas(std::string s)` | Devuelve una copia de la cadena con sus caracteres ASCII convertidos a minúsculas. |
| `bool mismaRutaRelativa(const std::string & a,const std::string & b)` | Compara dos rutas relativas: en Windows sin distinguir mayúsculas; en otros sistemas exige igualdad exacta, salvo que ambas empiecen por `scripts/` en cualquier combinación de mayúsculas y el resto coincida. |
| `std::string nombreArchivo(const std::string & ruta)` | Devuelve el último componente de una ruta, separando por `/` o `\`. |
| `std::string claveRutaNorm(const std::string & rutaRel)` | Normaliza una ruta relativa para usarla como clave de búsqueda: en Windows la pasa a minúsculas; en otros sistemas solo reescribe en minúsculas un prefijo `scripts/`. |
| `std::mutex & mutexCacheManifiesto()` | Devuelve el mutex estático que protege el mapa de cachés de manifiestos. |
| `std::unordered_map<std::string,CacheManifiesto> & mapaCacheManifiesto()` | Devuelve el mapa estático de cachés de manifiestos indexado por ruta del archivo de manifiesto. |

### [`Behaviour/RedScript.h`](../../FunshiEngineGL/src/Behaviour/RedScript.h)

#### `enum MotorScript::CanalRed`

Canal de envío de un mensaje de red: `NoConfiable` (puede perderse), `Confiable` (siempre llega, en cualquier orden) o `EnOrden` (siempre llega y en el orden de envío).

#### `enum MotorScript::MotivoRed`

Motivo por el que una conexión se cortó o falló, por ejemplo `CerradaPorOtro`, `SinRespuesta`, `ServidorLleno`, `VersionDistinta`, `JuegoDistinto`, `ClaveIncorrecta`, `EnvioPerdido`, `CerradaLocal`, `RechazadoPorServidor`, `Expulsado`, `NombreNoResuelto` o `SinEntrada`; `Ninguno` indica que no hay motivo.

#### `class MotorScript::EscritorMensaje`

Constructor de mensajes de red binarios para scripts: agrega enteros y reales de 32 bits en little-endian, lógicos como un byte, textos precedidos por su longitud de 16 bits y bytes crudos, con una interfaz encadenable.

| Función | Descripción |
|---|---|
| `EscritorMensaje & entero(std::int32_t v)` | Agrega un entero de 32 bits en little-endian y devuelve el propio escritor. |
| `EscritorMensaje & real(float v)` | Agrega un `float` de 32 bits en little-endian y devuelve el propio escritor. |
| `EscritorMensaje & logico(bool v)` | Agrega un byte 1 o 0 según el valor lógico y devuelve el propio escritor. |
| `EscritorMensaje & texto(const std::string & v)` | Agrega la longitud del texto como entero de 16 bits en little-endian seguida de sus bytes, truncando a 65535 bytes, y devuelve el propio escritor. |
| `EscritorMensaje & bytes(const void * datos,int tam)` | Agrega `tam` bytes crudos desde `datos` (nada si el puntero es nulo o `tam` no es positivo) y devuelve el propio escritor. |
| `const void * datos() const` | Devuelve un puntero al contenido armado del mensaje. |
| `int tam() const` | Devuelve el tamaño en bytes del mensaje armado. |
| `void vaciar()` | Borra el contenido del mensaje para reutilizar el escritor. |
| `EscritorMensaje & poner(const void * v,int n)` | Copia un valor de 4 bytes, invierte su orden si la máquina no es little-endian y agrega los primeros `n` bytes al mensaje; devuelve el propio escritor. |
| `static bool esLittleEndian()` | Devuelve `true` si la máquina almacena los enteros en little-endian. |

#### `class MotorScript::LectorMensaje`

Lector secuencial de un mensaje de red armado con `EscritorMensaje`, que lee los valores en el mismo orden; si faltan datos devuelve 0, `false` o una cadena vacía y `ok()` pasa a `false`. No copia el búfer.

| Función | Descripción |
|---|---|
| `LectorMensaje(const void * datos,int tam)` | Construye un lector sobre el búfer dado, sin copiarlo; con un puntero nulo el tamaño queda en 0. |
| `std::int32_t entero()` | Lee un entero de 32 bits en little-endian, o devuelve 0 y marca el fallo si no quedan 4 bytes. |
| `float real()` | Lee un `float` de 32 bits en little-endian, o devuelve 0 y marca el fallo si no quedan 4 bytes. |
| `bool logico()` | Lee un byte y devuelve `true` si es distinto de 0, o `false` y marca el fallo si no quedan datos. |
| `std::string texto()` | Lee un texto precedido por su longitud de 16 bits, o devuelve una cadena vacía y marca el fallo si el mensaje no contiene la longitud o los bytes completos. |
| `const void * datos() const` | Devuelve el puntero al búfer completo del mensaje. |
| `int tam() const` | Devuelve el tamaño total del mensaje en bytes. |
| `int quedan() const` | Devuelve la cantidad de bytes que quedan por leer. |
| `bool ok() const` | Devuelve `false` si alguna lectura encontró que faltaban datos. |
| `bool falta()` | Marca la lectura como fallida, mueve la posición al final del búfer y devuelve `false`. |
| `void sacar(void * v)` | Copia 4 bytes de la posición actual en `v`, invirtiendo el orden si la máquina no es little-endian, y avanza; si no quedan 4 bytes marca el fallo sin escribir. |

#### `class MotorScript::Red`

Envoltorio C++ para scripts sobre los servicios de red de `ScriptServices` (requiere versión 21; el cambio de escena compartido exige 22). Permite iniciar un servidor o conectarse como cliente, consultar el estado y los jugadores, enviar y recibir mensajes por tipo y canal, y suscribirse a avisos de conexión, desconexión, entrada y escena lista; se obtiene desde `IScriptBehaviour::red()` y se usa desde el hilo principal.

| Función | Descripción |
|---|---|
| `explicit Red(const ScriptServices * s)` | Construye el envoltorio sobre la tabla de servicios; si es nula o de versión menor que 21 guarda `nullptr` y todas las operaciones quedan sin efecto. |
| `bool disponible() const` | Devuelve `true` si el motor ofrece los servicios de red. |
| `bool iniciarServidor(int puerto,int maxJugadores=8,const std::string & clave="",unsigned idJuego=0,bool dedicado=false,const std::string & ipEscucha="") const` | Abre una partida como servidor en el puerto dado, con un máximo de jugadores, una clave opcional (vacía admite a cualquiera), un `idJuego` que rechaza a otros juegos si no es 0, la IP de escucha opcional y, con `dedicado`, sin jugador local 0. Devuelve `false` si no se pudo iniciar. |
| `bool conectar(const std::string & direccion,int puerto,const std::string & clave="",const std::string & datosEntrada="",unsigned idJuego=0) const` | Inicia la conexión como cliente a la dirección (IP o nombre) y puerto dados con la clave, el texto `datosEntrada` que recibe el servidor en `alPedirEntrada` y el `idJuego`. Devuelve `false` si no se pudo iniciar. |
| `void desconectar() const` | Cierra la partida o la conexión actual. |
| `bool expulsar(int jugador) const` | Desde el servidor, expulsa al jugador con ese id. Devuelve `false` si no se pudo. |
| `bool esServidor() const` | Devuelve `true` si este motor está ejecutando una partida como servidor. |
| `bool conectando() const` | Devuelve `true` si hay una conexión como cliente en curso que aún no completó la entrada. |
| `bool estaConectado() const` | Devuelve `true` si está conectado como cliente dentro de una partida. |
| `bool enPartida() const` | Devuelve `true` si es servidor o cliente conectado. |
| `int miId() const` | Devuelve el id de jugador propio: 0 para el servidor, 1 o más para los clientes, o -1 sin partida. |
| `std::vector<int> jugadores() const` | Devuelve los ids de los jugadores de la partida, consultando primero el total y luego llenando el vector. |
| `float ping(int jugador=0) const` | Devuelve el tiempo de ida y vuelta en milisegundos con el jugador indicado (en el cliente, con el servidor), o -1 si no se conoce o no hay servicios. |
| `float perdida(int jugador=0) const` | Devuelve la fracción de paquetes perdidos (0 a 1) con el jugador indicado, o 0 si no hay servicios. |
| `MotivoRed ultimoMotivo() const` | Devuelve el motivo del último corte o fallo de conexión, o `MotivoRed::Ninguno`. |
| `bool enviar(int jugador,const std::string & tipo,const EscritorMensaje & m,CanalRed canal=CanalRed::EnOrden) const` | Envía al jugador indicado el mensaje armado con el tipo y el canal dados. Devuelve `false` si no se pudo enviar. |
| `bool enviar(int jugador,const std::string & tipo,const void * datos,int tam,CanalRed canal=CanalRed::EnOrden) const` | Envía al jugador indicado `tam` bytes de `datos` con el tipo y el canal dados; el jugador -1 envía a todos desde el servidor o al servidor desde un cliente. Devuelve `false` si no se pudo enviar. |
| `bool enviarATodos(const std::string & tipo,const EscritorMensaje & m,CanalRed canal=CanalRed::EnOrden) const` | Envía el mensaje a todos los jugadores si es servidor, o al servidor si es cliente. Devuelve `false` si no se pudo enviar. |
| `bool recibir(int & jugador,std::string & tipo,std::vector<std::uint8_t> & datos) const` | Saca el siguiente mensaje que ningún oyente tomó y escribe el jugador, el tipo y los bytes en los parámetros de salida, consultando primero su tamaño. Devuelve `false` si no hay mensajes. |
| `int alRecibir(const std::string & tipo,std::function<void (int jugador,LectorMensaje & mensaje)> f) const` | Registra una función que recibe el jugador emisor y un `LectorMensaje` por cada mensaje del tipo indicado. Devuelve un id para `quitarOyente`, o 0 si no se pudo. |
| `int alConectarJugador(std::function<void (int jugador)> f) const` | En el servidor, registra una función invocada con el id de cada jugador que entra. Devuelve el id del oyente, o 0 si no se pudo. |
| `int alDesconectarJugador(std::function<void (int jugador,MotivoRed motivo)> f) const` | En el servidor, registra una función invocada con el id y el motivo cuando un jugador se va. Devuelve el id del oyente, o 0 si no se pudo. |
| `int alConectarse(std::function<void ()> f) const` | En el cliente, registra una función invocada al completar la entrada a la partida. Devuelve el id del oyente, o 0 si no se pudo. |
| `int alFallarConexion(std::function<void (MotivoRed motivo)> f) const` | En el cliente, registra una función invocada con el motivo cuando no se pudo entrar a la partida. Devuelve el id del oyente, o 0 si no se pudo. |
| `int alPerderConexion(std::function<void (MotivoRed motivo)> f) const` | En el cliente, registra una función invocada con el motivo cuando se corta una conexión ya establecida. Devuelve el id del oyente, o 0 si no se pudo. |
| `int alPedirEntrada(std::function<bool (int jugador,const std::string & texto)> f) const` | En el servidor, registra una función que recibe el jugador y el texto de entrada de quien quiere unirse; si devuelve `false`, la entrada se rechaza. Devuelve el id del oyente, o 0 si no se pudo. |
| `bool quitarOyente(int id) const` | Quita el oyente de red con ese id. Devuelve `false` si no existía. |
| `bool cambiarEscenaParaTodos(const std::string & escena) const` | Desde el servidor, cambia a la escena indicada junto con todos los jugadores; los que entran después van directo a ella y los mensajes esperan a los scripts de la escena nueva mientras carga (requiere v22). Devuelve `false` si no se aceptó. |
| `int alEscenaListaEnTodos(std::function<void (const std::string & escena)> f) const` | En el servidor, registra una función invocada con el nombre de la escena cuando todos los jugadores terminaron de cargarla (requiere v22). Devuelve el id del oyente, o 0 si no se pudo. |
| `int suscribir(int aviso,const std::string & tipo,std::function<void (AvisoRedScript &)> f) const` | Crea un `Oyente` en el heap y lo registra con `redSuscribir` para el aviso y el tipo de mensaje dados; el motor asume su liberación. Devuelve el id, o 0 si la función está vacía o no hay servicios. |

#### `struct MotorScript::Red::Oyente`

Adaptador que guarda en el heap la `std::function` de un oyente de red y expone `llamar` y `liberar` para la interfaz C de servicios.

| Función | Descripción |
|---|---|
| `static void llamar(void * d,AvisoRedScript * a)` | Invoca la función del oyente apuntado por `d` con el aviso de red recibido. |
| `static void liberar(void * d)` | Destruye el `Oyente` apuntado por `d`. |

### [`Behaviour/ScriptAudioHandles.h`](../../FunshiEngineGL/src/Behaviour/ScriptAudioHandles.h)

#### `class ScriptAudioHandles`

Lista de handles de sonido iniciados por scripts, que permite retirarlos individualmente y detenerlos todos de una vez con una función de detención provista por el llamador.

| Función | Descripción |
|---|---|
| `void registrar(int handle)` | Agrega el handle a la lista si es mayor o igual que 0. |
| `void retirar(int handle)` | Quita de la lista todas las apariciones del handle. |
| `template<typename Detener> void detenerTodos(Detener && detener)` | Invoca `detener` con cada handle registrado y vacía la lista. |

### [`Behaviour/ScriptGameObject.h`](../../FunshiEngineGL/src/Behaviour/ScriptGameObject.h)

#### `struct MotorScript::ApiScriptGameObject`

Tabla de punteros a función que el motor entrega a cada script para operar sobre un `GameObject` (nombre, transformación local y global, física del `RigidBody`, etiquetas, partículas, animadores, sprites, cámaras, materiales, terreno, huesos y vértices de malla) sin que la biblioteca del script enlace contra el motor. Sus campos solo se agregan al final y el campo final `version` permite a los scripts comprobar qué funciones existen.

#### `struct MotorScript::AvisoRedScript`

Datos que recibe un oyente de red: código de aviso (1 a 8), jugador involucrado, motivo de corte, y según el aviso el tipo, los bytes, el tamaño y el canal del mensaje, el texto de entrada o la escena, y el indicador `aceptar` que el oyente de `PedirEntrada` pone en `false` para rechazar. Los punteros solo son válidos durante la llamada.

#### `struct MotorScript::AvisoEscenaScript`

Datos que recibe un oyente de escena por la interfaz C: aviso (1 `CargarEscena`, 2 `DescargarEscena`), la escena que se abrió o que se deja y la otra escena involucrada. Los textos solo son válidos durante la llamada.

#### `struct MotorScript::FiltroEventoScriptC`

Filtro de suscripción al bus global de eventos en la interfaz C: nombre del evento (obligatorio), objeto opcional, etiquetas opcionales de los participantes de una colisión y clave opcional que evita duplicados por instancia de script.

#### `struct MotorScript::EventoScriptC`

Evento entregado a un oyente del bus global en la interfaz C: nombre, origen (1 motor, 2 personalizado), carga de texto, emisor y, en colisiones, tipo de contacto, objetos, colliders, ids, nombres, etiquetas, punto, normal, impulso y si es sensor. Los textos solo son válidos durante la llamada.

#### `struct MotorScript::ScriptServices`

Tabla de punteros a función con los servicios de escena para scripts: audio y música, búsqueda y creación de objetos, entrada de teclado, mouse y acciones, física y raycast, prefabs, interfaces web y nativas, red, escenas, datos de partida, tareas en segundo plano, eventos, efectos de pantalla, navegación, ventana y pantalla de carga. Solo crece agregando campos al final y su campo `version` permite a los scripts comprobar la disponibilidad de cada grupo.

#### `struct MotorScript::ServiciosEscenasScript`

Conjunto de callbacks con un `contexto` opaco que `GameScene` provee al entrar en Play para que los servicios de scripts pidan cambios de escena, consulten la escena actual y la lista de escenas, y lleven o mantengan objetos entre escenas. Los textos devueltos son válidos hasta el siguiente cambio de escena.

#### `struct MotorScript::EstadoPantallaCarga`

Estado compartido de la pantalla de carga entre scripts, `GameScene` y el bucle principal: si está habilitada y visible, la ruta de la imagen, el texto (por defecto `Cargando...`) y el color de fondo RGBA.

#### Funciones libres e internas

| Función | Descripción |
|---|---|
| `const ApiScriptGameObject * tablaApi()` | Devuelve la tabla estática `ApiScriptGameObject` (versión 19) que el motor inyecta en los scripts, con cada función envuelta por `GuardiaHiloScript` para que solo actúe desde el hilo principal, salvo `imprimirConsola`, que puede llamarse desde cualquier hilo. |
| `const ScriptServices * tablaServicios()` | Devuelve la tabla estática `ScriptServices` (versión 32) que el motor inyecta en los scripts; casi todas sus funciones están envueltas por `GuardiaHiloScript` y solo actúan desde el hilo principal, mientras que las de tareas pueden llamarse desde cualquier hilo. |
| `void inyectarServiciosScript(AudioEngine * audio,SceneRegistry * escena,InputScripts * input,PhysicsEngine * fisica=nullptr,EditorController * editor=nullptr,EstadoInterfaces * interfaces=nullptr,SistemaParticulas * particulas=nullptr,bool (* fijarCamara)(void * contexto,GameObject * camara)=nullptr,void * contextoCamara=nullptr)` | Conecta los servicios de scripts con los subsistemas de la escena (audio, registro, entrada, física, editor, interfaces, partículas y callback de cámara). Al desconectar con audio, escena y entrada nulos detiene los sonidos de scripts y quita los efectos de pantalla; sin escena descarta las peticiones de objetos y la grilla de navegación. |
| `void inyectarEscenasScript(const ServiciosEscenasScript * servicios)` | Copia los callbacks de escenas que usarán los servicios de scripts; con `nullptr` los desconecta. |
| `void procesarPeticionesObjetos()` | Aplica al final del frame las peticiones acumuladas por los scripts: inserta los objetos nuevos (registrando su `RigidBody` en la física), agrega los componentes pendientes respetando que haya un solo collider y que el cuerpo requiera collider, y destruye los objetos marcados. Sin editor o escena descarta todas las peticiones. Las altas entran en modo lote: la vista plana de la escena se reconstruye una sola vez, antes de aplicar componentes y bajas. Los padres, los objetos destino y los objetos a destruir se resuelven por su `ObjetoHandle`: un pedido cuyo objeto se borró antes no se aplica, aunque otro objeto ocupe su dirección. |
| `void esperarGuardadosUsuarioPendientes()` | Bloquea el hilo llamador hasta que el contador de guardados asíncronos en curso llegue a 0; se usa al detener Play y antes de apagar el pool compartido. |
| `bool cierreJuegoSolicitado()` | Devuelve si un script pidió cerrar el juego, sin consumir la solicitud. |
| `bool consumirSolicitudCierreJuego()` | Devuelve si había una solicitud de cierre del juego y la borra en la misma operación atómica. |
| `void fijarDeltaTimeSinEscala(float dt)` | Guarda de forma atómica la duración del último frame sin escala, para que la lean los scripts. |
| `float obtenerEscalaTiempo()` | Devuelve la escala de tiempo global, leída de forma atómica. |
| `void fijarEscalaTiempoMotor(float escala)` | Guarda la escala de tiempo global acotada entre 0 y 10; un valor no finito la deja en 1. |
| `const EstadoPantallaCarga & estadoPantallaCarga()` | Devuelve una referencia al estado compartido de la pantalla de carga. |
| `void fijarPantallaCargaVisibleMotor(bool visible)` | Marca la pantalla de carga como visible u oculta; lo usa el motor mientras carga una escena. |
| `void reiniciarEstadoRuntimeV32()` | Restablece el estado compartido de ejecución de scripts: borra la solicitud de cierre, vuelve la escala de tiempo a 1 y el delta sin escala a 0, restaura la pantalla de carga por defecto y limpia la marca de ventana modificada. |
| `void capturarEstadoVentanaEditor()` | Al entrar en Play guarda una copia del tamaño, la pantalla completa y la sincronización vertical de la ventana (y de los valores en memoria sin ventana) y limpia la marca de ventana modificada. |
| `void restaurarEstadoVentanaEditorSiModificada()` | Si algún script cambió la ventana durante Play, restaura el estado de ventana capturado al entrar y los valores en memoria; si no hubo cambios no hace nada. |

### [`Behaviour/ScriptGameObject.cpp`](../../FunshiEngineGL/src/Behaviour/ScriptGameObject.cpp)

#### Funciones libres e internas

| Función | Descripción |
|---|---|
| `float posicionEje(const void * objeto,int eje)` | Devuelve la componente `eje` (0 X, 1 Y, 2 Z) de la posición local del `Transform` del objeto, o 0 si el objeto es nulo o no tiene `Transform`. |
| `Transform * transformDe(void * objeto)` | Devuelve el componente `Transform` del `GameObject` apuntado, o `nullptr` si el puntero es nulo o no lo tiene. |
| `void sincronizarFisicaSubarbol(Entity * raiz)` | Recorre recursivamente la entidad y sus hijos y, para cada `RigidBody`, copia la transformación del objeto al cuerpo físico con `syncGameObjectToPhysics`. |
| `void fijarPosicion(void * objeto,float x,float y,float z)` | Fija la posición local del objeto si difiere de la actual en más de 1e-6 y sincroniza con la física los cuerpos del objeto y sus descendientes. |
| `void fijarEscala(void * objeto,float x,float y,float z)` | Fija la escala local del objeto si difiere de la actual en más de 1e-6 y sincroniza con la física los cuerpos del objeto y sus descendientes. |
| `void fijarRotacionEjes(void * objeto,float angulo,float x,float y,float z)` | Fija la rotación local del objeto como ángulo en radianes (convertido a grados) alrededor del eje (x, y, z) si cambia, y sincroniza con la física el subárbol del objeto. |
| `void fijarRotacionCuaternionObjeto(void * objeto,float x,float y,float z,float w)` | Normaliza el cuaternión (x, y, z, w), lo convierte a ángulo y eje y lo aplica con `fijarRotacionEjes`; ignora componentes no finitas y usa la rotación identidad si la norma o el ángulo son casi nulos. |
| `void fijarRotacionEulerObjeto(void * objeto,float pitchRad,float yawRad,float rollRad)` | Convierte los ángulos de Euler en radianes (pitch, yaw, roll) a un cuaternión en orden intrínseco Y-X-Z y lo aplica al objeto; ignora valores no finitos. |
| `bool fijarVelocidadHorizontal(void * objeto,float x,float z)` | Fija la velocidad en mundo del `RigidBody` del objeto en los ejes X y Z. Devuelve `false` si el objeto no tiene cuerpo o el cuerpo rechaza la operación. |
| `bool saltar(void * objeto,float velocidad)` | Aplica un salto con la velocidad vertical dada al `RigidBody` del objeto, solo si el cuerpo está apoyado. Devuelve `false` si no tiene cuerpo o no puede saltar. |
| `RigidBody * cuerpoDe(const void * objeto)` | Devuelve el `RigidBody` del objeto apuntado, o `nullptr` si el puntero es nulo o no tiene cuerpo físico. |
| `float masaObjeto(const void * objeto)` | Devuelve la masa del `RigidBody` del objeto, o 0 si no tiene cuerpo. |
| `bool fijarMasaObjeto(void * objeto,float masa)` | Fija la masa del `RigidBody` del objeto. Devuelve `false` si no tiene cuerpo o el valor se rechaza. |
| `bool usaGravedadObjeto(const void * objeto)` | Devuelve `true` si el `RigidBody` del objeto usa gravedad; `false` si no tiene cuerpo. |
| `bool fijarUsoGravedadObjeto(void * objeto,bool usar)` | Activa o desactiva la gravedad del `RigidBody` del objeto. Devuelve `false` si no tiene cuerpo. |
| `float escalaGravedadObjeto(const void * objeto)` | Devuelve el factor de escala de gravedad del `RigidBody` del objeto, o 0 si no tiene cuerpo. |
| `bool fijarEscalaGravedadObjeto(void * objeto,float escala)` | Fija el factor de escala de gravedad del `RigidBody` del objeto. Devuelve `false` si no tiene cuerpo o el valor se rechaza. |
| `float friccionObjeto(const void * objeto)` | Devuelve la fricción del `RigidBody` del objeto, o 0 si no tiene cuerpo. |
| `bool fijarFriccionObjeto(void * objeto,float friccion)` | Fija la fricción del `RigidBody` del objeto. Devuelve `false` si no tiene cuerpo o el valor se rechaza. |
| `bool freezeEje(const void * objeto,int eje,bool rotacion)` | Devuelve si el eje indicado del `RigidBody` tiene congelada la rotación (con `rotacion` verdadero) o la posición; `false` si no hay cuerpo. |
| `bool fijarFreeze(void * objeto,bool x,bool y,bool z,bool rotacion)` | Congela o libera por eje la rotación (con `rotacion` verdadero) o la posición del `RigidBody` del objeto. Devuelve `false` si no tiene cuerpo. |
| `const char * etiquetaObjeto(const void * objeto)` | Devuelve la etiqueta del objeto como cadena C válida mientras el objeto exista, o una cadena vacía si el puntero es nulo. |
| `bool tieneEtiqueta(const void * objeto,const char * etiqueta)` | Devuelve `true` si el objeto existe y su etiqueta es igual a la indicada; `false` si la etiqueta es nula o vacía. |
| `void * objetoDeCollider(const void * collider)` | Devuelve el `GameObject` dueño del `Collider` apuntado, o `nullptr` si el collider es nulo. |
| `float rotacionEje(void * objeto,int indice)` | Devuelve el componente `indice` de la rotación ángulo-eje del `Transform`: el índice 0 es el ángulo convertido a radianes y 1 a 3 son las componentes del eje; 0 si no hay `Transform`. |
| `float escalaEje(void * objeto,int indice)` | Devuelve la componente `indice` de la escala local del `Transform`, o 1 si el objeto no tiene `Transform`. |
| `void imprimirConsola(const char * texto)` | Escribe el texto en `std::cout` con el prefijo `[script]` y un salto de línea, sin vaciar el búfer, y lo registra como evento de diagnóstico de nivel información del módulo `Script`; ignora textos nulos. |
| `EmisorParticulas * emisorDe(const void * objeto)` | Devuelve el componente `EmisorParticulas` del objeto, o `nullptr` si no lo tiene. |
| `bool emisorActivoObjeto(const void * objeto)` | Devuelve `true` si el emisor de partículas del objeto está activo; `false` si no tiene emisor. |
| `bool emisorEstablecerActivoObjeto(void * objeto,bool activo)` | Activa o desactiva el emisor de partículas del objeto. Devuelve `false` si no tiene emisor. |
| `bool emisorFijarTasaObjeto(void * objeto,int cantidadPorSegundo)` | Fija la cantidad de partículas emitidas por segundo, acotando los negativos a 0. Devuelve `false` si el objeto no tiene emisor. |
| `bool emisorEmitirRafagaObjeto(void * objeto,int cantidad)` | Emite de inmediato `cantidad` partículas en el sistema de partículas inyectado, desde la posición y rotación globales del objeto. Devuelve `true` si se emitió al menos una; `false` si falta el emisor, el sistema o la transformación global, o la cantidad no es positiva. |
| `Animador2D * animador2DDe(void * objeto)` | Devuelve el componente `Animador2D` del objeto, o `nullptr` si no lo tiene. |
| `bool animador2DFijarRangoObjeto(void * objeto,int primerFrame,int ultimoFrame,float fps,bool bucle)` | Configura el `Animador2D` del objeto con el rango de frames (primer frame acotado a 0 como mínimo), los fps y el bucle, y aplica el frame actual al objeto. Devuelve `false` si no hay animador o `fps` no es finito y positivo. |
| `bool animador2DReproducirObjeto(void * objeto,bool reproduciendo)` | Reproduce o pausa el `Animador2D` del objeto y aplica el frame actual. Devuelve `false` si no hay animador. |
| `bool animador2DReiniciarObjeto(void * objeto)` | Reinicia el `Animador2D` del objeto al primer frame y lo aplica. Devuelve `false` si no hay animador. |
| `bool spriteFijarTinteObjeto(void * objeto,float r,float g,float b,float a)` | Fija el tinte RGBA del `SpriteRenderer` del objeto. Devuelve `false` si no tiene sprite o algún componente no es finito. |
| `bool spriteFijarFlipXObjeto(void * objeto,bool flip)` | Activa o desactiva el espejado horizontal del `SpriteRenderer` del objeto. Devuelve `false` si no tiene sprite. |
| `bool spriteFijarTexturaObjeto(void * objeto,const char * ruta)` | Asigna al `SpriteRenderer` la textura de la ruta dada convertida en absoluta respecto del proyecto, o quita la textura si la ruta está vacía. Devuelve `false` si no hay sprite o la ruta es nula. |
| `bool estaActivoObjeto(const void * objeto)` | Devuelve `true` si el objeto está activo en la jerarquía (él y todos sus ancestros); `false` si es nulo. |
| `void propagarDuenoActivoRigidBodies(GameObject * nodo)` | Recorre recursivamente el objeto y sus hijos y comunica a cada `RigidBody` si su dueño está activo en la jerarquía. |
| `void fijarActivoObjeto(void * objeto,bool activo)` | Activa o desactiva el objeto y propaga el nuevo estado de actividad a los `RigidBody` de su subárbol. |
| `bool materialFijarDifusoObjeto(void * objeto,float r,float g,float b)` | Fija el color difuso RGB del `Material` del objeto. Devuelve `false` si no tiene material o algún componente no es finito. |
| `bool materialFijarEmisionObjeto(void * objeto,float r,float g,float b)` | Fija el color de emisión RGB del `Material` del objeto. Devuelve `false` si no tiene material o algún componente no es finito. |
| `AnimadorTransform * animadorTransformDe(void * objeto)` | Devuelve el componente `AnimadorTransform` del objeto, o `nullptr` si no lo tiene. |
| `bool animadorClipObjeto(void * objeto,const char * rutaClip)` | Asigna al `AnimadorTransform` el clip de la ruta dada. Devuelve `true` si el clip se cargó o la ruta está vacía; `false` si no hay animador, la ruta es nula o el clip no se pudo cargar. |
| `bool animadorReproducirObjeto(void * objeto)` | Pone en reproducción el `AnimadorTransform` del objeto. Devuelve `false` si no hay animador. |
| `bool animadorPausarObjeto(void * objeto)` | Pausa el `AnimadorTransform` del objeto. Devuelve `false` si no hay animador. |
| `bool animadorReiniciarObjeto(void * objeto)` | Reinicia el `AnimadorTransform` del objeto y aplica la pose actual. Devuelve `false` si no hay animador. |
| `AnimadorEsqueletico * animadorEsqueleticoDe(void * objeto)` | Devuelve el componente `AnimadorEsqueletico` del objeto, o `nullptr` si no lo tiene. |
| `bool esqueletoReproducirClipObjeto(void * objeto,const char * nombreClip,float duracionBlend,bool bucle)` | Reproduce en el `AnimadorEsqueletico` el clip con ese nombre, con mezcla de `duracionBlend` segundos y bucle opcional. Devuelve `false` si no hay animador o el nombre es nulo. |
| `bool esqueletoFijarVelocidadObjeto(void * objeto,float velocidad)` | Fija la velocidad de reproducción del `AnimadorEsqueletico`. Devuelve `false` si no hay animador o la velocidad es negativa o no finita. |
| `bool esqueletoPausarObjeto(void * objeto)` | Pausa el `AnimadorEsqueletico` del objeto. Devuelve `false` si no hay animador. |
| `bool esqueletoReanudarObjeto(void * objeto)` | Reanuda el `AnimadorEsqueletico` del objeto. Devuelve `false` si no hay animador. |
| `bool camaraFijarFovObjeto(void * objeto,float fovGrados)` | Fija el campo de visión en grados del `CameraComponent` del objeto, acotado entre 5 y 140. Devuelve `false` si no hay cámara o el valor no es finito. |
| `float camaraObtenerFovObjeto(const void * objeto)` | Devuelve el campo de visión en grados de la cámara del objeto, o 45 si no tiene cámara. |
| `bool camaraFijarNearPlaneObjeto(void * objeto,float nearPlane)` | Fija el plano cercano de la cámara del objeto, acotado entre 0,001 y 50. Devuelve `false` si no hay cámara o el valor no es finito. |
| `float camaraObtenerNearPlaneObjeto(const void * objeto)` | Devuelve el plano cercano de la cámara del objeto, o 0,1 si no tiene cámara. |
| `bool modeloFijarCapaDibujoObjeto(void * objeto,int capa)` | Fija la capa de dibujo del `Model` del objeto (0 mundo, 1 primer plano, 2 superposición 3D), acotando el valor entre 0 y 2. Devuelve `false` si no tiene modelo. |
| `int modeloObtenerCapaDibujoObjeto(const void * objeto)` | Devuelve la capa de dibujo del `Model` del objeto, o 0 si no tiene modelo. |
| `bool camaraFijarNearPrimerPlanoObjeto(void * objeto,float nearPlane)` | Fija el plano cercano usado para la capa de primer plano de la cámara del objeto. Devuelve `false` si no hay cámara o el valor no es finito. |
| `float camaraObtenerNearPrimerPlanoObjeto(const void * objeto)` | Devuelve el plano cercano de primer plano de la cámara del objeto, o 0,005 si no tiene cámara. |
| `bool camaraFijarFovPrimerPlanoObjeto(void * objeto,float fovGrados)` | Fija el campo de visión en grados usado para la capa de primer plano de la cámara del objeto. Devuelve `false` si no hay cámara o el valor no es finito. |
| `float camaraObtenerFovPrimerPlanoObjeto(const void * objeto)` | Devuelve el campo de visión de primer plano de la cámara del objeto, o 60 si no tiene cámara. |
| `void fijarEtiquetaObjeto(void * objeto,const char * etiqueta)` | Asigna la etiqueta al objeto; un puntero nulo asigna una etiqueta vacía. |
| `bool rigidBodyFijarActivoObjeto(void * objeto,bool activo)` | Activa o desactiva el `RigidBody` del objeto. Devuelve `false` si no tiene cuerpo. |
| `bool rigidBodyEstaActivoObjeto(const void * objeto)` | Devuelve `true` si el `RigidBody` del objeto está activo; `false` si no tiene cuerpo. |
| `bool materialRegionFijarDifusoObjeto(void * objeto,const char * region,float r,float g,float b)` | Fija el color difuso del material de la región indicada del componente `Materiales`. Devuelve `false` si falta el componente, la región es nula o no existe. |
| `bool materialRegionFijarEmisionObjeto(void * objeto,const char * region,float r,float g,float b)` | Fija el color de emisión del material de la región indicada del componente `Materiales`. Devuelve `false` si falta el componente, la región es nula o no existe. |
| `bool terrenoYMundoALocal(const void * objeto,float wx,float wz,const Terreno * & terrenoOut,glm::mat4 & modeloOut,glm::vec3 & localOut)` | Obtiene el `Terreno` del objeto, su matriz de modelo global y el punto (wx, 0, wz) del mundo transformado a coordenadas locales, escribiéndolos en los parámetros de salida. Devuelve `false` si el objeto no tiene terreno con datos, las coordenadas no son finitas o la matriz no es invertible. |
| `float terrenoObtenerAlturaObjeto(const void * objeto,float x,float z)` | Devuelve la altura en coordenadas de mundo del terreno del objeto en el punto (x, z) del mundo, o 0 si no se puede calcular. |
| `bool terrenoObtenerNormalObjeto(const void * objeto,float x,float z,float * outNx,float * outNy,float * outNz)` | Escribe en los punteros de salida la normal en mundo, normalizada, del terreno del objeto en el punto (x, z) del mundo, usando (0, 1, 0) si resulta degenerada. Devuelve `false` si no se puede calcular. |
| `bool terrenoEsHuecoObjeto(const void * objeto,float x,float z)` | Devuelve `true` si el terreno del objeto tiene un hueco en el punto (x, z) del mundo; `false` si no lo tiene o no se puede calcular. |
| `int terrenoObtenerCapaDominanteObjeto(const void * objeto,float x,float z)` | Devuelve el índice de la capa de textura dominante del terreno del objeto en el punto (x, z) del mundo, o -1 si no se puede calcular. |
| `bool animSetBoolObjeto(void * objeto,const char * parametro,bool valor)` | Fija el parámetro lógico indicado en cada animador presente en el objeto (`Animador2D`, `AnimadorTransform`, `AnimadorEsqueletico`). Devuelve `true` si al menos uno lo recibió. |
| `bool animSetIntObjeto(void * objeto,const char * parametro,int valor)` | Fija el parámetro entero indicado en cada animador presente en el objeto. Devuelve `true` si al menos uno lo recibió; `false` si el nombre está vacío o no hay animadores. |
| `bool animSetFloatObjeto(void * objeto,const char * parametro,float valor)` | Fija el parámetro real indicado en cada animador presente en el objeto. Devuelve `true` si al menos uno lo recibió; `false` si el nombre está vacío, el valor no es finito o no hay animadores. |
| `bool animTriggerObjeto(void * objeto,const char * parametro)` | Dispara el trigger indicado en cada animador presente en el objeto. Devuelve `true` si al menos uno lo recibió. |
| `const char * animEstadoActualObjeto(const void * objeto)` | Devuelve el nombre del estado actual del grafo de animación del primer animador con grafo (`Animador2D`, `AnimadorTransform` o `AnimadorEsqueletico`), guardado en un búfer local al hilo; cadena vacía si no hay ninguno. |
| `auto tablaApi_PosicionX(const void * o)` | Entrada de la tabla de API que devuelve la coordenada X de la posición local del objeto. |
| `auto tablaApi_PosicionY(const void * o)` | Entrada de la tabla de API que devuelve la coordenada Y de la posición local del objeto. |
| `auto tablaApi_PosicionZ(const void * o)` | Entrada de la tabla de API que devuelve la coordenada Z de la posición local del objeto. |
| `auto tablaApi_RotacionAngulo(const void * o)` | Entrada de la tabla de API que devuelve el ángulo de la rotación local del objeto en radianes. |
| `auto tablaApi_RotacionEjeX(const void * o)` | Entrada de la tabla de API que devuelve la componente X del eje de rotación local del objeto. |
| `auto tablaApi_RotacionEjeY(const void * o)` | Entrada de la tabla de API que devuelve la componente Y del eje de rotación local del objeto. |
| `auto tablaApi_RotacionEjeZ(const void * o)` | Entrada de la tabla de API que devuelve la componente Z del eje de rotación local del objeto. |
| `float posicionGlobalEje(const void * objeto,int eje)` | Devuelve la componente `eje` de la posición global del objeto, o 0 si es nulo o no tiene transformación global. |
| `float tablaApi_PosicionGlobalX(const void * o)` | Entrada de la tabla de API que devuelve la coordenada X de la posición global del objeto. |
| `float tablaApi_PosicionGlobalY(const void * o)` | Entrada de la tabla de API que devuelve la coordenada Y de la posición global del objeto. |
| `float tablaApi_PosicionGlobalZ(const void * o)` | Entrada de la tabla de API que devuelve la coordenada Z de la posición global del objeto. |
| `void adelanteGlobalObjeto(const void * objeto,float * outX,float * outY,float * outZ)` | Escribe en los punteros de salida la dirección hacia adelante (-Z local) del objeto en coordenadas de mundo, normalizada; si no hay objeto o transformación escribe (0, 0, -1). |
| `bool emisorFijarDireccionObjeto(void * objeto,float x,float y,float z)` | Fija la dirección de emisión del emisor de partículas del objeto. Devuelve `false` si no tiene emisor. |
| `bool socketFijarHuesoObjeto(void * objeto,const char * nombreHueso)` | Asigna al componente `SocketHueso` del objeto el nombre del hueso al que se adhiere (vacío si es nulo). Devuelve `false` si no tiene el componente. |
| `bool esqueletoPosicionHuesoObjeto(const void * objeto,const char * nombreHueso,float * outX,float * outY,float * outZ)` | Escribe en los punteros de salida la posición en mundo del hueso indicado del `AnimadorEsqueletico` del objeto. Devuelve `false` si el nombre está vacío, no hay animador o el hueso no existe. |
| `bool esqueletoTransformHuesoObjeto(const void * objeto,const char * nombreHueso,float * outPos3,float * outQuat4)` | Escribe la posición en mundo (3 valores) y la rotación como cuaternión normalizado x, y, z, w (4 valores) del hueso indicado, quitando la escala de la matriz. Devuelve `false` si el nombre está vacío, no hay animador esquelético o el hueso no existe. |
| `bool animadorFijarIgnorarRootMotionObjeto(void * objeto,bool ignorar)` | Indica al `AnimadorEsqueletico` del objeto si debe ignorar el movimiento raíz de las animaciones. Devuelve `false` si no hay animador. |
| `bool animadorIgnoraRootMotionObjeto(const void * objeto)` | Devuelve `true` si el `AnimadorEsqueletico` del objeto ignora el movimiento raíz; `false` si no lo ignora o no hay animador. |
| `bool animadorFijarHuesosOcultosObjeto(void * objeto,const char * listaComas)` | Asigna al `AnimadorEsqueletico` la lista de huesos ocultos separada por comas (vacía si es nula). Devuelve `false` si no hay animador. |
| `bool animadorFijarOcultarHuesosEnSombrasObjeto(void * objeto,bool ocultar)` | Indica al `AnimadorEsqueletico` si los huesos ocultos también se ocultan al dibujar sombras. Devuelve `false` si no hay animador. |
| `auto tablaApi_EscalaX(const void * o)` | Entrada de la tabla de API que devuelve la escala local del objeto en X. |
| `auto tablaApi_EscalaY(const void * o)` | Entrada de la tabla de API que devuelve la escala local del objeto en Y. |
| `auto tablaApi_EscalaZ(const void * o)` | Entrada de la tabla de API que devuelve la escala local del objeto en Z. |
| `auto tablaApi_PosicionCongelada(const void * o,int eje)` | Entrada de la tabla de API que devuelve si la posición del `RigidBody` está congelada en el eje dado. |
| `auto tablaApi_FijarFreezePosicion(void * o,bool x,bool y,bool z)` | Entrada de la tabla de API que congela o libera por eje la posición del `RigidBody` del objeto. Devuelve `false` si no tiene cuerpo. |
| `auto tablaApi_RotacionCongelada(const void * o,int eje)` | Entrada de la tabla de API que devuelve si la rotación del `RigidBody` está congelada en el eje dado. |
| `auto tablaApi_FijarFreezeRotacion(void * o,bool x,bool y,bool z)` | Entrada de la tabla de API que congela o libera por eje la rotación del `RigidBody` del objeto. Devuelve `false` si no tiene cuerpo. |
| `bool modeloBoundsLocalObjeto(const void * objeto,float * minX,float * minY,float * minZ,float * maxX,float * maxY,float * maxZ)` | Escribe en los punteros de salida los extremos mínimo y máximo de la caja envolvente local del `Model` del objeto. Devuelve `false` si no tiene modelo o la caja no está disponible. |
| `bool rigidBodyAplicarImpulsoObjeto(void * objeto,float x,float y,float z)` | Aplica un impulso lineal al centro del `RigidBody` del objeto. Devuelve `false` si no tiene cuerpo o el cuerpo lo rechaza. |
| `bool rigidBodyAplicarImpulsoEnPuntoObjeto(void * objeto,float ix,float iy,float iz,float px,float py,float pz)` | Aplica el impulso (ix, iy, iz) en el punto (px, py, pz) en coordenadas de mundo del `RigidBody` del objeto. Devuelve `false` si no tiene cuerpo o el cuerpo lo rechaza. |
| `bool rigidBodyAplicarTorqueObjeto(void * objeto,float x,float y,float z)` | Aplica un torque al `RigidBody` del objeto. Devuelve `false` si no tiene cuerpo o el cuerpo lo rechaza. |
| `bool rigidBodyFijarVelocidadLinealObjeto(void * objeto,float x,float y,float z)` | Fija la velocidad lineal del `RigidBody` del objeto. Devuelve `false` si no tiene cuerpo o el cuerpo la rechaza. |
| `bool rigidBodyObtenerVelocidadLinealObjeto(const void * objeto,float * outX,float * outY,float * outZ)` | Escribe en los punteros de salida la velocidad lineal del `RigidBody` del objeto. Devuelve `false` si no tiene cuerpo o no se pudo leer. |
| `bool rigidBodyFijarVelocidadAngularObjeto(void * objeto,float x,float y,float z)` | Fija la velocidad angular del `RigidBody` del objeto. Devuelve `false` si no tiene cuerpo o el cuerpo la rechaza. |
| `bool rigidBodyObtenerVelocidadAngularObjeto(const void * objeto,float * outX,float * outY,float * outZ)` | Escribe en los punteros de salida la velocidad angular del `RigidBody` del objeto. Devuelve `false` si no tiene cuerpo o no se pudo leer. |
| `bool materialFijarOpacidadObjeto(void * objeto,float opacidad)` | Fija la opacidad del `Material` del objeto. Devuelve `false` si no tiene material o el valor no es finito. |
| `bool materialFijarModoTransparenciaObjeto(void * objeto,int modo,float umbralRecorte)` | Fija el modo de transparencia del `Material` (0 opaco, 1 recorte alfa, 2 transparente) y el umbral de recorte alfa. Devuelve `false` si no hay material, el modo está fuera de 0 a 2 o el umbral no es finito. |
| `bool materialFijarUvOffsetObjeto(void * objeto,float u,float v)` | Fija el desplazamiento UV del `Material` del objeto. Devuelve `false` si no tiene material o algún valor no es finito. |
| `bool materialFijarUvScaleObjeto(void * objeto,float u,float v)` | Fija la escala UV del `Material` del objeto. Devuelve `false` si no tiene material o algún valor no es finito. |
| `bool materialFijarShaderObjeto(void * objeto,const char * rutaFragment,const char * rutaVertex)` | Asigna al `Material` las rutas de shader de fragmentos y de vértices convertidas en absolutas respecto del proyecto; una ruta nula o vacía restaura el shader estándar del motor para esa etapa. Devuelve `false` si no tiene material. |
| `bool materialRegionFijarOpacidadObjeto(void * objeto,const char * region,float opacidad)` | Fija la opacidad del material de la región indicada del componente `Materiales`. Devuelve `false` si la región no existe, es nula o el valor no es finito. |
| `bool materialRegionFijarUvOffsetObjeto(void * objeto,const char * region,float u,float v)` | Fija el desplazamiento UV del material de la región indicada del componente `Materiales`. Devuelve `false` si la región no existe, es nula o algún valor no es finito. |
| `bool materialRegionFijarUvScaleObjeto(void * objeto,const char * region,float u,float v)` | Fija la escala UV del material de la región indicada del componente `Materiales`. Devuelve `false` si la región no existe, es nula o algún valor no es finito. |
| `int modeloCantidadVerticesObjeto(const void * objeto)` | Devuelve la cantidad de vértices del `Model` del objeto, o 0 si no tiene modelo. |
| `int modeloLeerVerticesObjeto(const void * objeto,float * outXyz,int maxVertices)` | Copia hasta `maxVertices` posiciones XYZ del `Model` del objeto en `outXyz` y devuelve la cantidad copiada; 0 si falta el modelo, el búfer es nulo o `maxVertices` no es positivo. |
| `bool modeloActualizarVerticesObjeto(void * objeto,const float * xyz,int cantidadVertices,bool recalcularNormales)` | Reemplaza las posiciones locales de los vértices del `Model` del objeto por las de `xyz`, clonando la malla compartida si hace falta, recalculando normales si se pide y volviendo a subirla a la GPU. Devuelve `false` si falta el modelo, el búfer es nulo, la cantidad no es positiva o el modelo rechaza la actualización. |

### [`Behaviour/ScriptGameObjectDetalle.h`](../../FunshiEngineGL/src/Behaviour/ScriptGameObjectDetalle.h)

#### `struct MotorScript::ScriptGameObjectDetalle::AltaPendiente`

Objeto creado por un script que espera entrar a la escena al final del frame: posee el `GameObject` nuevo y guarda el `ObjetoHandle` del padre bajo el que se insertará, un objeto de la escena o una alta anterior de la misma cola; si el handle no resuelve al procesarse, entra en la raíz.

#### `struct MotorScript::ScriptGameObjectDetalle::ComponentePendiente`

Componente agregado por un script que espera aplicarse al final del frame: el `GameObject` destino, su `ObjetoHandle` y el componente que posee hasta entonces. Al procesarse se aplica solo si el handle todavía resuelve al mismo objeto.

#### `struct MotorScript::ScriptGameObjectDetalle::BajaPendiente`

Objeto que un script marcó para destruir al final del frame: su dirección y su `ObjetoHandle`. Al procesarse se borra el objeto que resuelve ese handle, si sigue en la escena.

#### `struct MotorScript::GuardiaHiloScript`

Envoltorio de plantilla para una función de las tablas de scripts: su `llamar` la invoca solo desde el hilo principal y en otro hilo devuelve el valor neutro del tipo de retorno. La macro `SOLO_HILO_PRINCIPAL` obtiene el puntero a ese envoltorio.

| Función | Descripción |
|---|---|
| `static R llamar(A...args)` | Invoca la función envuelta con los argumentos dados si se ejecuta en el hilo principal; en otro hilo no la llama y devuelve el valor neutro (0, `false`, `nullptr` o cadena vacía). |

#### Funciones libres e internas

| Función | Descripción |
|---|---|
| `const char * nombreDelObjeto(const void * objeto)` | Devuelve el nombre (`inputName`) del `GameObject` apuntado, o una cadena vacía si el puntero es nulo. |
| `inline ObjetoHandle handleDe(const GameObject * objeto)` | Devuelve el `ObjetoHandle` del objeto, o un handle inválido si es nulo. |
| `inline bool mismoObjeto(GameObject * guardado,ObjetoHandle handle,const GameObject * objeto)` | Indica si el objeto vivo `objeto` coincide con lo que guarda un pedido: misma dirección y mismo handle. |
| `int serviciosReproducirSonido(const char * ruta,float volumen,bool bucle)` | Reproduce el archivo de audio de `ruta`, resuelta contra la raíz de assets del proyecto si es relativa, con el volumen y el bucle indicados, y registra el handle entre los sonidos de scripts. Devuelve el handle, o -1 si no hay motor de audio, la ruta es nula o no se pudo reproducir. |
| `int serviciosReproducirSonidoEn(const char * ruta,float x,float y,float z,float volumen,bool bucle)` | Reproduce el archivo de audio como sonido espacial en la posición (x, y, z) del mundo y registra su handle. Devuelve el handle, o -1 si no hay motor de audio, la ruta es nula o no se pudo reproducir. |
| `int serviciosReproducirSonidoEnConAtenuacion(const char * ruta,float x,float y,float z,float volumen,bool bucle,float distMin,float rolloff,float distMax)` | Reproduce el archivo de audio como sonido espacial en (x, y, z) con atenuación configurada por distancia mínima, factor de caída y distancia máxima, y registra su handle. Devuelve el handle, o -1 si no hay motor de audio o la ruta es nula. |
| `void serviciosDetenerSonido(int handle)` | Detiene el sonido del handle en el motor de audio, si existe, y lo retira de la lista de sonidos de scripts. |
| `void serviciosVolumenEfectos(float volumen)` | Fija el volumen del bus de efectos de sonido si hay motor de audio. |
| `void serviciosFijarVolumenSonido(int handle,float volumen)` | Fija el volumen del sonido del handle si hay motor de audio y el handle no es negativo. |
| `void serviciosFijarPosicionSonido(int handle,float x,float y,float z)` | Mueve el sonido espacial del handle a la posición (x, y, z) si hay motor de audio y el handle no es negativo. |
| `void serviciosFijarAtenuacionSonido(int handle,float distMin,float rolloff,float distMax)` | Cambia la distancia mínima, el factor de caída y la distancia máxima de atenuación del sonido del handle si hay motor de audio y el handle no es negativo. |
| `void serviciosCerrarJuego()` | Marca de forma atómica la solicitud de cierre del juego, que el bucle principal consulta con `cierreJuegoSolicitado`. |
| `int serviciosVentanaAncho()` | Devuelve el ancho de la ventana, o el ancho guardado en memoria cuando no hay ventana (por defecto 1280). |
| `int serviciosVentanaAlto()` | Devuelve el alto de la ventana, o el alto guardado en memoria cuando no hay ventana (por defecto 720). |
| `bool serviciosVentanaFijarResolucion(int ancho,int alto)` | Cambia la resolución de la ventana (o el valor en memoria si no hay ventana) y marca la ventana como modificada en Play. Devuelve `false` si el tamaño es menor que 320x240 o la ventana rechaza el cambio. |
| `bool serviciosVentanaPantallaCompleta()` | Devuelve si la ventana está en pantalla completa, o el valor en memoria si no hay ventana. |
| `bool serviciosVentanaFijarPantallaCompleta(bool activo)` | Activa o desactiva la pantalla completa (o el valor en memoria si no hay ventana) y marca la ventana como modificada en Play. Devuelve el resultado de la ventana, o `true` si no hay ventana. |
| `bool serviciosVentanaVsync()` | Devuelve si la sincronización vertical está activa, o el valor en memoria si no hay ventana. |
| `bool serviciosVentanaFijarVsync(bool activo)` | Activa o desactiva la sincronización vertical (o el valor en memoria si no hay ventana) y marca la ventana como modificada en Play. Devuelve el resultado de la ventana, o `true` si no hay ventana. |
| `void serviciosFijarEscalaTiempo(float escala)` | Fija la escala de tiempo global mediante `fijarEscalaTiempoMotor`, que la acota entre 0 y 10. |
| `float serviciosEscalaTiempo()` | Devuelve la escala de tiempo global actual. |
| `float serviciosDeltaTimeSinEscala()` | Devuelve la duración del último frame en segundos sin escala de tiempo, leída de forma atómica. |
| `int serviciosCantidadObjetosPorEtiqueta(const char * etiqueta)` | Devuelve la cantidad de objetos con esa etiqueta no marcados para destruir. |
| `int serviciosCantidadObjetosPorNombre(const char * nombre)` | Devuelve la cantidad de objetos con ese nombre no marcados para destruir. |
| `bool serviciosInterfazNativaEstablecerAlfaGrupo(void * interfaz,const char * idWidget,float alfa)` | Fija, acotada entre 0 y 1, la transparencia de grupo del elemento indicado o, si el id está vacío o coincide con el nombre del Canvas, del propio Canvas, agregando un `GrupoUI` si no lo tiene. Devuelve `false` si el valor no es finito o el destino no existe. |
| `float serviciosInterfazNativaAlfaGrupo(const void * interfaz,const char * idWidget)` | Devuelve la transparencia de grupo del elemento indicado (o del Canvas si el id está vacío), acotada entre 0 y 1, o 1 si no existe o no tiene `GrupoUI`. |
| `float serviciosInterfazNativaValor(const void * interfaz,const char * idWidget)` | Devuelve el valor del control indicado: el valor del deslizador, 1 o 0 para una casilla marcada o no, o el índice seleccionado de un desplegable; 0 si no existe o no es un control. |
| `bool serviciosInterfazNativaFijarValor(void * interfaz,const char * idWidget,float valor)` | Fija el valor del control indicado: en un deslizador acotado a su rango, en una casilla marcada si es 0,5 o más, y en un desplegable como índice redondeado y acotado. Devuelve `false` si el valor no es finito o el elemento no es un control. |
| `bool serviciosInterfazNativaMarcado(const void * interfaz,const char * idWidget)` | Devuelve si la `CasillaUI` del elemento indicado está marcada; `false` si no existe. |
| `bool serviciosInterfazNativaFijarMarcado(void * interfaz,const char * idWidget,bool marcado)` | Marca o desmarca la `CasillaUI` del elemento indicado. Devuelve `false` si no existe. |
| `int serviciosInterfazNativaIndiceSeleccionado(const void * interfaz,const char * idWidget)` | Devuelve el índice seleccionado del `DesplegableUI` del elemento indicado, o -1 si no existe. |
| `bool serviciosInterfazNativaFijarIndiceSeleccionado(void * interfaz,const char * idWidget,int indice)` | Fija el índice seleccionado del `DesplegableUI`, acotado al rango de opciones. Devuelve `false` si el elemento no tiene desplegable. |
| `bool serviciosInterfazNativaFijarOpciones(void * interfaz,const char * idWidget,const char * opcionesSaltoLinea)` | Reemplaza las opciones del `DesplegableUI` por las líneas no vacías del texto (separadas por saltos de línea, quitando `\r` finales) y reacota el índice seleccionado. Devuelve `false` si no hay desplegable o el texto es nulo. |
| `bool serviciosInterfazNativaValorCambio(const void * interfaz,const char * idWidget)` | Devuelve si el valor del control indicado del Canvas cambió en el frame actual; `false` si no hay Canvas o el id es nulo. |
| `void serviciosPantallaCargaFijarActiva(bool activa)` | Habilita o deshabilita la pantalla de carga en el estado compartido. |
| `void serviciosPantallaCargaFijarImagen(const char * rutaImagen)` | Guarda en el estado de la pantalla de carga la ruta absoluta de la imagen, truncada a 511 caracteres; una ruta nula o vacía la quita. |
| `void serviciosPantallaCargaFijarTexto(const char * texto)` | Guarda el texto de la pantalla de carga, truncado a 255 caracteres; un puntero nulo deja el texto vacío. |
| `void serviciosPantallaCargaFijarColorFondo(float r,float g,float b,float a)` | Fija el color de fondo RGBA de la pantalla de carga con cada canal acotado entre 0 y 1; ignora la llamada si algún valor no es finito. |
| `bool serviciosPantallaCargaVisible()` | Devuelve si la pantalla de carga se está mostrando. |
| `bool serviciosReproducirMusica(const char * ruta,float volumen,float fundido)` | Reproduce la pista de música de la ruta (relativa a la raíz de assets o absoluta) con el volumen y el fundido de entrada indicados. Devuelve `false` si no hay motor de audio, la ruta es nula o no se pudo reproducir. |
| `bool serviciosReproducirMusicaBucle(const char * ruta,float volumen,float fundido,bool bucle)` | Reproduce la pista de música indicada con volumen, fundido y bucle opcional. Devuelve `false` si no hay motor de audio, la ruta es nula o no se pudo reproducir. |
| `const char * serviciosMusicaActual()` | Devuelve la ruta de la pista de música actual copiada en un búfer local al hilo, o una cadena vacía si no hay motor de audio o no suena música. |
| `bool serviciosMusicaSonando()` | Devuelve `true` si hay música sonando; `false` si no hay motor de audio. |
| `bool serviciosFijarEfectoPantalla(const char * nombre,float intensidad,float segundos)` | Activa, funde o apaga en `EfectosPantalla::global()` el efecto definido por el fragment `nombre`, resuelto contra la raíz de assets, llevándolo a la intensidad indicada en `segundos`. Devuelve `false` si el nombre es nulo o no es un archivo de fragment válido. |
| `float serviciosEfectoPantalla(const char * nombre)` | Devuelve la intensidad actual del efecto de pantalla indicado, o 0 si el nombre es nulo o el efecto está apagado. |
| `bool serviciosFijarParametroEfectoPantalla(const char * nombre,int indice,float valor)` | Fija uno de los cuatro parámetros (índice 0 a 3, componentes de `uParametros` en el shader) del efecto de pantalla indicado. Devuelve `false` si el nombre es nulo o el render rechaza el cambio. |
| `void serviciosQuitarEfectosPantalla()` | Apaga todos los efectos de pantalla de `EfectosPantalla::global()`. |
| `void serviciosDetenerMusica(float fundido)` | Detiene la música con el fundido de salida indicado si hay motor de audio. |
| `void serviciosVolumenMusica(float volumen)` | Fija el volumen del bus de música (0 a 1) si hay motor de audio. |
| `void * serviciosObjetoPorNombre(const char * nombre)` | Recorre en preorden la lista de objetos del registro de escena y devuelve el primero con ese nombre que no esté marcado para destruir, o `nullptr` si no hay escena, el nombre es nulo o no existe. |
| `void * serviciosObjetoActivoPorNombre(const char * nombre)` | Devuelve el primer objeto, en preorden, con ese nombre que esté activo en la jerarquía y no marcado para destruir, o `nullptr` si no existe. |
| `void * serviciosObjetoPorId(int id)` | Devuelve el primer objeto de la vista lineal de la escena con ese id que no esté marcado para destruir, o `nullptr` si no existe o no hay escena. Con `SceneRegistry::indicePorIdCoincideConVista()` lo resuelve con `getObjectByID`, excluyendo la raíz y los objetos marcados; si no, recorre la vista lineal. |
| `void * serviciosObjetoPorEtiqueta(const char * etiqueta)` | Devuelve el primer objeto con esa etiqueta según el índice de etiquetas del registro, omitiendo los marcados para destruir, o `nullptr` si no hay ninguno. |
| `bool serviciosTeclaSostiene(const char * tecla)` | Devuelve si la tecla (nombre GLFW) está mantenida; `false` si no hay entrada inyectada. |
| `bool serviciosTeclaPresionada(const char * tecla)` | Devuelve si la tecla se presionó en el frame actual; `false` si no hay entrada inyectada. |
| `bool serviciosTeclaSoltada(const char * tecla)` | Devuelve si la tecla se soltó en el frame actual; `false` si no hay entrada inyectada. |
| `float serviciosDeltaMouseX()` | Devuelve el desplazamiento horizontal acumulado del mouse en píxeles durante el frame, o 0 sin entrada inyectada. |
| `float serviciosDeltaMouseY()` | Devuelve el desplazamiento vertical acumulado del mouse en píxeles durante el frame, o 0 sin entrada inyectada. |
| `void serviciosFijarGravedadGlobal(float x,float y,float z)` | Fija la gravedad del mundo físico y la guarda también en las propiedades de la escena abierta, si existen. |
| `float serviciosGravedadGlobalEje(int eje)` | Devuelve la componente de la gravedad del mundo físico en el eje indicado (0 X, 2 Z, cualquier otro Y); sin motor de física devuelve (0, -1, 0). |
| `void * serviciosCrearObjeto(const char * nombre,void * padre)` | Crea un `GameObject` vacío, con el nombre pedido convertido en único si no es nulo ni vacío, y lo encola para insertarlo al final del frame bajo `padre` (o la raíz si es nulo o no está en la escena). Devuelve el puntero de inmediato, o `nullptr` si no hay editor o escena. |
| `bool serviciosDestruirObjeto(void * objeto)` | Marca el objeto para destruirlo al final del frame, sin duplicar marcas. Devuelve `false` si no hay editor o escena o el objeto no pertenece a la escena. |
| `void * serviciosClonarObjeto(const void * original,void * padre)` | Hace una copia profunda del objeto, con sus componentes y su subárbol, con nombres únicos, y la encola para insertarla al final del frame bajo `padre`. Devuelve la raíz de la copia, o `nullptr` si el original no está en la escena, es la raíz de la escena o la copia falla. |
| `bool serviciosAgregarColliderEsfera(void * objeto,float radio)` | Encola un `EsfereCollider` con el radio dado para agregarlo al final del frame. Devuelve `false` si el radio no es finito y positivo, el objeto no está en la escena, no tiene `Transform` o ya tiene (o tiene encolado) un collider. |
| `bool serviciosAgregarColliderCubo(void * objeto,float radio)` | Encola un `CubeCollider` uniforme con el tamaño dado para agregarlo al final del frame. Devuelve `false` si el tamaño no es finito y positivo, el objeto no está en la escena, no tiene `Transform` o ya tiene un collider. |
| `bool serviciosAgregarColliderCaja(void * objeto,float hx,float hy,float hz)` | Encola un `CubeCollider` con semiejes (hx, hy, hz) para agregarlo al final del frame. Devuelve `false` si algún semieje no es finito y positivo, el objeto no está en la escena, no tiene `Transform` o ya tiene un collider. |
| `bool serviciosAgregarRigidBody(void * objeto,float masa)` | Encola un `RigidBody` sobre el collider existente del objeto con la masa dada (los negativos se llevan a 0, cuerpo estático). Devuelve `false` si la masa no es finita, el objeto no está en la escena, no tiene collider o ya tiene un cuerpo. |
| `void * serviciosObjetoDeCollider(const void * collider)` | Devuelve el `GameObject` dueño del collider apuntado, o `nullptr` si es nulo. |
| `bool serviciosRaycast(float ox,float oy,float oz,float dx,float dy,float dz,float alcance,float * distancia,float * px,float * py,float * pz,float * nx,float * ny,float * nz,void ** collider)` | Lanza un rayo en el motor de física desde el origen en la dirección dada hasta `alcance`, guarda el resultado como último impacto y, si acierta, escribe distancia, punto, normal y collider en los punteros no nulos. Devuelve `true` si hubo impacto. |
| `bool serviciosRaycastCapas(float ox,float oy,float oz,float dx,float dy,float dz,float alcance,unsigned int mascaraCapas,float * distancia,float * px,float * py,float * pz,float * nx,float * ny,float * nz,void ** collider)` | Igual que `serviciosRaycast`, pero el rayo solo impacta cuerpos de las capas incluidas en `mascaraCapas`. Devuelve `true` si hubo impacto. |
| `bool serviciosRaycastIgnorando(float ox,float oy,float oz,float dx,float dy,float dz,float alcance,unsigned int mascaraCapas,const void * ignorarObjeto,float * distancia,float * px,float * py,float * pz,float * nx,float * ny,float * nz,void ** collider)` | Lanza un rayo filtrado por capas que ignora los impactos sobre `ignorarObjeto`, guarda el resultado como último impacto y escribe sus datos en los punteros no nulos. Devuelve `true` si hubo impacto. |
| `bool serviciosNavHornear(float minX,float minZ,float maxX,float maxZ,float tamCelda)` | Genera la grilla de navegación 2.5D sobre el rectángulo XZ dado con el tamaño de celda indicado, consultando el motor de física. Devuelve `false` si no hay física o el horneado falla. |
| `int serviciosNavBuscarCamino(float ax,float ay,float az,float bx,float by,float bz,float * outPuntosXYZ,int maxPuntos)` | Busca con A* sobre la grilla de navegación un camino del punto A al B y escribe hasta `maxPuntos` puntos XYZ consecutivos en `outPuntosXYZ`. Devuelve la cantidad de puntos, o 0 si no hay grilla válida, el búfer es nulo o no hay camino. |
| `void limpiarNavGridServicios()` | Vacía la grilla de navegación 2.5D usada por los servicios de scripts. |
| `unsigned int serviciosMascaraDeCapa(const char * nombre)` | Busca el nombre entre las capas de física configuradas en `ConfigRendimiento` y devuelve su bit (`1 << índice`), o 0 si el nombre es nulo o no existe. |
| `bool serviciosCuerpoDormido(const void * objeto)` | Devuelve `true` si el cuerpo de Bullet del `RigidBody` del objeto está en estado `ISLAND_SLEEPING`; `false` si no tiene cuerpo. |
| `bool serviciosDespertarCuerpo(void * objeto)` | Fuerza la activación del cuerpo de Bullet del `RigidBody` del objeto. Devuelve `false` si no tiene cuerpo. |
| `const char * serviciosCalidadPerfil()` | Devuelve el nombre del perfil de calidad vigente en `ConfigRendimiento` (`bajo`, `medio`, `alto` o `personalizado`). |
| `bool serviciosCalidadFijarPerfil(const char * perfil)` | Aplica a la configuración de rendimiento actual el perfil de calidad con ese nombre, sin guardarlo en el proyecto. Devuelve `false` si el nombre es nulo o no corresponde a un perfil. |
| `float serviciosPuntoImpactoX()` | Devuelve la coordenada X del punto del último raycast. |
| `float serviciosPuntoImpactoY()` | Devuelve la coordenada Y del punto del último raycast. |
| `float serviciosPuntoImpactoZ()` | Devuelve la coordenada Z del punto del último raycast. |
| `float serviciosNormalImpactoX()` | Devuelve la componente X de la normal del último raycast. |
| `float serviciosNormalImpactoY()` | Devuelve la componente Y de la normal del último raycast. |
| `float serviciosNormalImpactoZ()` | Devuelve la componente Z de la normal del último raycast. |
| `float serviciosDistanciaImpacto()` | Devuelve la distancia del último raycast. |
| `void * serviciosInstanciarPrefab(const char * nombre,void * padre)` | Deserializa en memoria el prefab con ese nombre de la biblioteca del editor y encola sus nodos para insertarlos al final del frame bajo `padre`. Devuelve la raíz de la instancia, o `nullptr` si falta editor, escena, biblioteca o prefab, o el nombre está vacío. |
| `const char ** serviciosListarPrefabs()` | Devuelve una lista de punteros terminada en `nullptr` con los nombres de los prefabs de la biblioteca, guardados en almacenamiento estático válido hasta la siguiente llamada; `nullptr` si no hay editor o biblioteca. |
| `void * serviciosInterfazDeObjeto(const char * nombreObjeto)` | Devuelve el `InterfaceComponent` (interfaz web) del objeto con ese nombre, priorizando objetos activos, o `nullptr` si no existe. |
| `bool serviciosInterfazActiva(const void * interfaz)` | Devuelve si la interfaz web del handle está activa; `false` con un handle nulo. |
| `void serviciosInterfazEstablecerActiva(void * interfaz,bool activa)` | Activa o desactiva la interfaz web del handle; no hace nada con un handle nulo. |
| `bool serviciosInterfazEstablecerEstado(void * interfaz,const char * jsonEstado)` | Reemplaza el árbol de estado JSON que el motor entrega a la interfaz web. Devuelve `false` si no hay estado de interfaces inyectado, el texto es nulo o no es un objeto JSON válido. |
| `bool serviciosInterfazEstablecerValor(void * interfaz,const char * clave,const char * valorJson)` | Fija en la ruta (JSON Pointer) del estado de la interfaz web el literal JSON dado, creando los objetos intermedios. Devuelve `false` si falta el estado de interfaces, la clave o el valor, o el valor no es válido. |
| `const char * serviciosInterfazValor(void * interfaz,const char * rutaJson)` | Devuelve como texto JSON el valor que la interfaz web devolvió al motor en la ruta dada, válido hasta la próxima lectura de esa interfaz, o `nullptr` si no existe. |
| `void * serviciosInterfazNativaDeObjeto(const char * nombreObjeto)` | Devuelve el objeto con `Canvas` que contiene al objeto de ese nombre (o el propio), priorizando objetos activos, o `nullptr` si no existe o no está en un Canvas. |
| `bool serviciosInterfazNativaVisible(const void * interfaz)` | Devuelve si el objeto del Canvas está activo en la jerarquía; `false` con un handle nulo. |
| `void serviciosInterfazNativaEstablecerVisible(void * interfaz,bool visible)` | Activa o desactiva el objeto del handle y propaga el estado a los `RigidBody` de su subárbol; si el objeto no tiene `Canvas`, emite una única advertencia en `std::cerr`. |
| `bool serviciosInterfazNativaEstablecerTexto(void * interfaz,const char * idWidget,const char * texto)` | Cambia el texto del elemento indicado (el suyo o el de un descendiente con texto, como en un botón). Devuelve `false` si el elemento no existe, no tiene texto o el texto es nulo. |
| `bool serviciosInterfazNativaEstablecerVisibleWidget(void * interfaz,const char * idWidget,bool visible)` | Activa o desactiva el objeto del elemento indicado del Canvas. Devuelve `false` si no existe. |
| `bool serviciosInterfazNativaBotonPulsado(void * interfaz,const char * idWidget)` | Devuelve si el botón indicado del Canvas se pulsó en el frame actual; `false` si no hay Canvas o el id es nulo. |
| `bool serviciosBotonMouseSostiene(int boton)` | Devuelve si el botón del mouse (código GLFW: 0 izquierdo, 1 derecho, 2 central) está mantenido; `false` sin entrada inyectada. |
| `bool serviciosBotonMousePresionado(int boton)` | Devuelve si el botón del mouse se presionó en el frame actual; `false` sin entrada inyectada. |
| `bool serviciosBotonMouseSoltado(int boton)` | Devuelve si el botón del mouse se soltó en el frame actual; `false` sin entrada inyectada. |
| `void serviciosFijarCursorBloqueado(bool bloqueado)` | Captura o libera el cursor del mouse en modo juego si hay entrada inyectada. |
| `bool serviciosCursorBloqueado()` | Devuelve si el cursor está capturado; `false` sin entrada inyectada. |
| `bool serviciosInterfazNativaEstablecerTamanoWidget(void * interfaz,const char * idWidget,float w,float h)` | Fija el tamaño del `RectTransformUI` del elemento indicado. Devuelve `false` si no existe, no tiene `RectTransformUI` o algún valor no es finito. |
| `bool serviciosInterfazNativaEstablecerColorWidget(void * interfaz,const char * idWidget,float r,float g,float b,float a)` | Fija el color RGBA visible del elemento: el del panel, la imagen, el color normal del botón o el del texto, en ese orden de prioridad. Devuelve `false` si no existe, no tiene ninguno de esos componentes o algún valor no es finito. |
| `bool serviciosInterfazNativaEstablecerPosicionWidget(void * interfaz,const char * idWidget,float x,float y)` | Fija la posición del `RectTransformUI` del elemento indicado. Devuelve `false` si no existe, no tiene `RectTransformUI` o algún valor no es finito. |
| `bool serviciosInterfazNativaBotonSobre(const void * interfaz,const char * idWidget)` | Devuelve si el puntero está sobre el botón indicado del Canvas; `false` si no hay Canvas o el id es nulo. |
| `bool serviciosInterfazNativaEstablecerTexturaWidget(void * interfaz,const char * idWidget,const char * ruta)` | Asigna a la `ImagenUI` del elemento la textura de la ruta convertida en absoluta, o la quita si la ruta está vacía. Devuelve `false` si el elemento no tiene imagen o la ruta es nula. |
| `bool serviciosFijarCamaraActiva(void * objetoCamara)` | Pide a la escena, mediante el callback inyectado, que el objeto con `CameraComponent` indicado pase a ser la cámara activa. Devuelve `false` si no hay callback, el objeto es nulo o la escena lo rechaza. |
| `template<typename R> inline R valorNeutroScript()` | Devuelve el valor neutro del tipo `R` (su valor construido por defecto); las especializaciones devuelven una cadena vacía para `const char*` y nada para `void`. Lo usa `GuardiaHiloScript` fuera del hilo principal. |
| `int serviciosObjetosPorEtiqueta(const char * etiqueta,void ** salida,int maxCantidad)` | Escribe en `salida`, hasta `maxCantidad`, los objetos con esa etiqueta no marcados para destruir y devuelve el total encontrado aunque supere el máximo; 0 si no hay escena o la etiqueta es nula. |
| `int serviciosObjetosPorNombre(const char * nombre,void ** salida,int maxCantidad)` | Escribe en `salida`, hasta `maxCantidad`, los objetos con ese nombre no marcados para destruir, recorriendo la escena en preorden, y devuelve el total encontrado aunque supere el máximo. |
| `float serviciosDistanciaEntreObjetos(const void * a,const void * b)` | Devuelve la distancia euclídea 3D entre las posiciones globales de dos objetos, o 0 si alguno es nulo o no tiene transformación global. |
| `const char * serviciosInterfazNativaListarWidgets(const void * interfaz)` | Devuelve los nombres de los elementos del Canvas separados por saltos de línea, en un búfer local al hilo válido hasta la siguiente llamada; cadena vacía con un handle nulo. |
| `bool serviciosAccionActiva(const char * nombre)` | Devuelve si la acción de entrada indicada está activa; `false` sin entrada inyectada o con nombre nulo. |
| `bool serviciosAccionPresionada(const char * nombre)` | Devuelve si la acción de entrada se activó en el frame actual. |
| `bool serviciosAccionSoltada(const char * nombre)` | Devuelve si la acción de entrada se desactivó en el frame actual. |
| `float serviciosAccionValor(const char * nombre)` | Devuelve el valor analógico de la acción de entrada, o 0 sin entrada inyectada o con nombre nulo. |
| `void serviciosAccionEje2D(const char * nombre,float * outX,float * outY)` | Escribe en los punteros de salida los valores X e Y de la acción de eje 2D indicada, o 0 si no hay entrada inyectada. |
| `bool serviciosAccionDefinir(const char * nombre,int tipo)` | Define en el mapa de acciones una acción con el nombre y el tipo dados (0 digital, 1 eje 1D, 2 eje 2D; otro valor se toma como digital). Devuelve `false` si no hay entrada, el nombre está vacío o el mapa la rechaza. |
| `bool serviciosAccionAgregarBinding(const char * nombre,const char * dispositivo,const char * codigo,float escala,int componente)` | Agrega a la acción un binding con el dispositivo indicado por nombre (teclado si está vacío), el código, la escala y la componente de eje. Devuelve `false` si falta entrada, nombre o código, el dispositivo no se reconoce o el mapa lo rechaza. |
| `bool serviciosAccionReemplazarBindings(const char * nombre,const char * dispositivo,const char * codigo)` | Reemplaza los bindings de la acción por uno solo con el dispositivo (teclado si está vacío) y el código dados. Devuelve `false` si falta entrada, nombre o código, el dispositivo no se reconoce o el mapa lo rechaza. |
| `const char * serviciosAccionUltimaTeclaPresionada()` | Devuelve el nombre de la última tecla o botón presionado en el frame, copiado en un búfer estático válido hasta la siguiente llamada; cadena vacía si no hubo ninguno o no hay entrada. |
| `const char * serviciosAccionListarJson()` | Devuelve el mapa de acciones serializado como JSON en un búfer estático válido hasta la siguiente llamada; sin entrada inyectada devuelve un mapa vacío. |
| `bool serviciosAccionGuardarPerfil(const char * rutaOpcional)` | Guarda en disco los bindings personalizados del jugador en la ruta dada o, si es nula o vacía, en la ruta de perfil por defecto. Devuelve `false` si no hay entrada o la escritura falla. |
| `bool serviciosAccionRestablecer()` | Restablece los bindings a los valores por defecto del proyecto. Devuelve `false` si no hay entrada o no se pudo. |
| `void * serviciosInterfazGraficaDeObjeto(const char * nombreObjeto)` | Devuelve el componente `InterfazGrafica` del objeto con ese nombre, priorizando objetos activos, o `nullptr` si no existe. |
| `bool serviciosInterfazCapaActiva(const void * interfazGrafica,const char * idCapa)` | Devuelve si la capa con ese id de la `InterfazGrafica` está activa; `false` si el handle o el id son nulos o la capa no existe. |
| `bool serviciosInterfazCapaEstablecerActiva(void * interfazGrafica,const char * idCapa,bool activa)` | Activa o desactiva la capa con ese id de la `InterfazGrafica`. Devuelve `false` si el handle o el id son nulos o la capa no existe. |
| `bool serviciosInterfazEstadoFijar(void * interfazGrafica,const char * clave,const char * valorJson)` | Fija en el estado compartido de la `InterfazGrafica` la clave dada con el literal JSON indicado. Devuelve `false` si algún parámetro es nulo o el estado rechaza el valor. |
| `const char * serviciosInterfazEstadoLeer(const void * interfazGrafica,const char * clave)` | Devuelve el valor de la clave en el estado de la `InterfazGrafica`, copiado en un búfer local al hilo válido hasta la siguiente llamada; cadena vacía si el handle o la clave son nulos. |
| `bool serviciosInterfazCapaBotonPulsado(const void * interfazGrafica,const char * idCapa,const char * idWidget)` | Devuelve si el botón indicado de la capa nativa de la `InterfazGrafica` se pulsó en el frame actual; `false` si falta algún parámetro o la capa no existe. |
| `bool serviciosInterfazNativaBotonSostiene(const void * interfaz,const char * idWidget)` | Devuelve si algún puntero (mouse o toque) mantiene pulsado el botón indicado del Canvas; `false` si no hay Canvas o el id es nulo. |
| `bool serviciosInterfazCapaBotonSostiene(const void * interfazGrafica,const char * idCapa,const char * idWidget)` | Devuelve si el botón indicado de la capa nativa de la `InterfazGrafica` está mantenido pulsado; `false` si falta algún parámetro o la capa no existe. |
| `bool serviciosInterfazCapaBotonSobre(const void * interfazGrafica,const char * idCapa,const char * idWidget)` | Devuelve si el puntero está sobre el botón indicado de la capa nativa de la `InterfazGrafica`; `false` si falta algún parámetro o la capa no existe. |
| `bool serviciosInterfazNativaAlgunBotonSostenido(const void * interfaz)` | Devuelve si algún botón del Canvas está mantenido pulsado; `false` si no hay Canvas. |
| `bool serviciosInterfazCapaAlgunBotonSostenido(const void * interfazGrafica,const char * idCapa)` | Devuelve si algún botón de la capa nativa indicada de la `InterfazGrafica` está mantenido pulsado; `false` si falta el handle o la capa. |

### [`Behaviour/ScriptGameObjectServicios.cpp`](../../FunshiEngineGL/src/Behaviour/ScriptGameObjectServicios.cpp)

#### `struct MotorScript::procesarPeticionesObjetos::LoteAltas`

Guarda local de `MotorScript::procesarPeticionesObjetos` que mantiene el registro de la escena en carga por lotes mientras se aplican las altas de objetos, de modo que la vista plana se reconstruye una sola vez al cerrar el lote.

| Función | Descripción |
|---|---|
| `explicit LoteAltas(SceneRegistry * e)` | Guarda el registro e inicia en él la carga por lotes (`iniciarCargaLote`). |
| `~LoteAltas()` | Cierra la carga por lotes del registro (`finalizarCargaLote`). |
| `LoteAltas(const LoteAltas &) = delete` | Constructor de copia eliminado: `LoteAltas` no se puede copiar. |
| `LoteAltas & operator =(const LoteAltas &) = delete` | Operador de asignación por copia eliminado: `LoteAltas` no se puede copiar. |

#### Funciones libres e internas

| Función | Descripción |
|---|---|
| `void detenerSonidosScript()` | Detiene en el motor de audio todos los sonidos iniciados por scripts y vacía su lista de handles. |
| `PropiedadesEscena * propiedadesAbiertas()` | Devuelve el componente `PropiedadesEscena` de la escena abierta, o `nullptr` si no hay registro de escena. |
| `float canal(const float * color,int indice)` | Devuelve el canal `indice` (0 rojo, 1 verde, 2 azul) del color RGB dado, o 0 si el puntero es nulo o el índice está fuera de 0 a 2. |
| `float serviciosLuzAmbiente(int indice)` | Devuelve el canal indicado de la luz ambiente de la escena abierta, o 0 si no hay escena. |
| `void serviciosFijarLuzAmbiente(float r,float g,float b)` | Fija el color de la luz ambiente de la escena abierta; no hace nada sin escena. |
| `bool serviciosNieblaActiva()` | Devuelve si la niebla de la escena abierta está activa; `false` sin escena. |
| `void serviciosFijarNieblaActiva(bool activa)` | Activa o desactiva la niebla de la escena abierta; no hace nada sin escena. |
| `float serviciosColorNiebla(int indice)` | Devuelve el canal indicado del color de niebla de la escena abierta, o 0 sin escena. |
| `void serviciosFijarColorNiebla(float r,float g,float b)` | Fija el color de la niebla de la escena abierta; no hace nada sin escena. |
| `float serviciosNieblaInicio()` | Devuelve la distancia a la cámara donde empieza la niebla, o 0 sin escena. |
| `float serviciosNieblaFin()` | Devuelve la distancia a la cámara donde la niebla cubre por completo, o 0 sin escena. |
| `void serviciosFijarDistanciaNiebla(float inicio,float fin)` | Fija las distancias de inicio y fin de la niebla de la escena abierta; no hace nada sin escena. |
| `bool serviciosCargarEscena(const char * nombre)` | Pide a los servicios de escenas inyectados el cambio a la escena con ese nombre o id. Devuelve `false` si el nombre es nulo, no hay servicio o el pedido se rechaza. |
| `const char * serviciosEscenaActual()` | Devuelve el nombre de la escena abierta según los servicios de escenas, o una cadena vacía si no hay. |
| `int serviciosCantidadEscenas()` | Devuelve la cantidad de escenas del proyecto, o 0 si no hay servicios de escenas. |
| `const char * serviciosNombreEscena(int indice)` | Devuelve el nombre de la escena en esa posición, o una cadena vacía si está fuera de rango o no hay servicios. |
| `bool serviciosCargarEscenaIndice(int indice)` | Pide el cambio a la escena con ese índice. Devuelve `false` si no hay servicio o el pedido se rechaza. |
| `bool serviciosRecargarEscena()` | Pide recargar la escena abierta desde el principio. Devuelve `false` si no hay servicio o se rechaza. |
| `const char * serviciosEscenaActualId()` | Devuelve el id de la escena abierta, o una cadena vacía si no hay. |
| `int serviciosEscenaActualIndice()` | Devuelve la posición de la escena abierta en la lista del proyecto, o -1 si no hay servicios. |
| `bool serviciosExisteEscena(const char * nombre)` | Devuelve `true` si existe una escena con ese nombre o id según los servicios de escenas. |
| `bool serviciosLlevarObjetoAEscena(void * objeto)` | Marca el objeto y sus hijos para trasladarlos en el próximo cambio de escena. Devuelve `false` si el objeto es nulo, no hay servicio o se rechaza. |
| `bool serviciosMantenerObjetoEntreEscenas(void * objeto,bool mantener)` | Marca o desmarca el objeto como persistente entre escenas. Devuelve `false` si el objeto es nulo, no hay servicio o se rechaza. |
| `bool serviciosEsObjetoPersistente(const void * objeto)` | Devuelve `true` si el objeto está marcado como persistente entre escenas. |
| `bool serviciosMantenerObjetoUnicoEntreEscenas(void * objeto,const char * clave)` | Marca el objeto como persistente con una clave única, usando la variante con opciones si está disponible (sin reemplazo por nombre). Devuelve `false` si el objeto o la clave son nulos o vacíos, no hay servicio, o ya existía otra instancia con esa clave. |
| `bool serviciosMantenerObjetoUnicoEntreEscenasOpciones(void * objeto,const char * clave,bool reemplazarCopiasPorNombre)` | Marca el objeto como persistente con clave única y, con `reemplazarCopiasPorNombre`, descarta copias del mismo nombre en la escena destino. Si solo existe la variante simple, la usa cuando no se pide reemplazo; devuelve `false` en los demás casos sin soporte. |
| `bool serviciosObjetoValido(const void * objeto)` | Devuelve `true` si el puntero corresponde a un `GameObject` presente en el registro de la escena actual. |
| `void descartarPeticionesObjetos()` | Descarta sin aplicarlas todas las altas de objetos, componentes agregados y bajas pendientes de los scripts. |
| `auto tablaServ_GravedadGlobalX()` | Entrada de la tabla de servicios que devuelve la componente X de la gravedad del mundo. |
| `auto tablaServ_GravedadGlobalY()` | Entrada de la tabla de servicios que devuelve la componente Y de la gravedad del mundo. |
| `auto tablaServ_GravedadGlobalZ()` | Entrada de la tabla de servicios que devuelve la componente Z de la gravedad del mundo. |

### [`Behaviour/ScriptGameObjectServiciosEntorno.cpp`](../../FunshiEngineGL/src/Behaviour/ScriptGameObjectServiciosEntorno.cpp)

#### Funciones libres e internas

| Función | Descripción |
|---|---|
| `bool estaEnBajasPendientes(const GameObject * objeto)` | Devuelve `true` si el objeto está en la lista de objetos marcados para destruir al final del frame. Compara dirección y handle. |

### [`Behaviour/ScriptGameObjectServiciosEscenas.cpp`](../../FunshiEngineGL/src/Behaviour/ScriptGameObjectServiciosEscenas.cpp)

#### `struct MotorScript::(anónimo)::EstadoGuardadoUsuario`

Estado compartido de un guardado asíncrono en la carpeta del usuario: script dueño, callback de fin, función de liberación y sus datos, resultado, y los indicadores atómicos de callback cancelado y datos liberados.

| Función | Descripción |
|---|---|
| `void liberarDatosSeguro()` | Invoca una única vez, protegido por un indicador atómico, la función de liberación con sus datos y borra ambos. |
| `~EstadoGuardadoUsuario()` | Libera los datos del callback si aún no se liberaron. |

#### Funciones libres e internas

| Función | Descripción |
|---|---|
| `AvisosEscenaScript & avisos()` | Devuelve el registro global de avisos de escena y, en la primera llamada, registra en `ScriptRuntime::alSoltarScript` un gancho que quita los oyentes de cada instancia de script que se suelta. |
| `std::string texto(const char * s)` | Convierte una cadena C en `std::string`, devolviendo una cadena vacía si es nula. |
| `const char * devolver(std::string valor)` | Guarda el texto en un búfer estático compartido y devuelve su puntero, válido hasta la siguiente llamada que devuelva texto. |
| `std::mutex & mutexGuardadoUsuario()` | Devuelve el mutex estático que serializa las lecturas y escrituras de archivos en la carpeta de guardado del usuario. |
| `bool resolverRutaGuardadoUsuario(const char * nombreArchivoRelativo,std::string & rutaOut)` | Valida un nombre de archivo relativo (no vacío, sin `:`, sin raíz, sin segmentos `..` y con al menos un segmento real) y escribe en `rutaOut` su ruta normalizada dentro del directorio de guardado del juego. Devuelve `false` si el nombre es inválido o no hay directorio de guardado. |
| `std::mutex & mutexGuardadosEnVuelo()` | Devuelve el mutex estático que protege el contador de guardados en curso y la lista de callbacks activos. |
| `std::condition_variable & cvGuardadosEnVuelo()` | Devuelve la variable de condición estática que se notifica cuando termina un guardado asíncrono. |
| `std::size_t & contadorGuardadosEnVuelo()` | Devuelve una referencia al contador estático de guardados asíncronos en curso. |
| `std::vector<std::weak_ptr<EstadoGuardadoUsuario>> & callbacksGuardadoActivos()` | Devuelve la lista estática de referencias débiles a los estados de guardado con callback o liberación pendientes. |
| `std::atomic<int> & proximoIdGuardadoUsuario()` | Devuelve el contador atómico estático que asigna ids a los guardados asíncronos, empezando en 1. |
| `void invalidarCallbacksGuardadoDe(const void * dueno)` | Bajo mutex, marca como cancelados y quita de la lista los guardados del dueño indicado (todos si es `nullptr`) y luego libera sus datos sin invocar el callback; también descarta las referencias caducadas. |
| `void asegurarHookSoltarGuardado()` | Registra una única vez en `ScriptRuntime::alSoltarScript` un gancho que invalida los callbacks de guardado de cada script que se suelta. |
| `int despacharGuardadoUsuarioAsincrono(const char * nombreArchivoRelativo,std::string json,void (* alTerminar)(void * datos,bool ok),void (* liberar)(void * datos),void * datos)` | Encola en el pool `MotorHilos::compartido()` la escritura atómica del JSON en la carpeta del usuario (o la ejecuta en el acto si el pool no acepta trabajo) y, al terminar, programa `alTerminar` en el hilo principal a nombre del script, salvo que se haya cancelado. Devuelve el id del guardado, o 0 si la ruta es inválida, tras llamar a `alTerminar` con `false`. |

### [`Behaviour/ScriptGameObjectServiciosEventos.cpp`](../../FunshiEngineGL/src/Behaviour/ScriptGameObjectServiciosEventos.cpp)

#### Funciones libres e internas

| Función | Descripción |
|---|---|
| `EventosScript & busEventos()` | Devuelve el bus global `EventosScript` y, en la primera llamada, registra en `ScriptRuntime::alSoltarScript` un gancho que quita las suscripciones de cada instancia de script que se suelta. |

### [`Behaviour/ScriptGameObjectServiciosInterfaz.cpp`](../../FunshiEngineGL/src/Behaviour/ScriptGameObjectServiciosInterfaz.cpp)

#### Funciones libres e internas

| Función | Descripción |
|---|---|
| `InterfaceComponent * componenteInterfaz(const void * interfaz)` | Reinterpreta el handle opaco de interfaz web como puntero a `InterfaceComponent`. |
| `bool estaEnBajasPendientesInterfaz(const GameObject * objeto)` | Devuelve `true` si el objeto está marcado para destruir al final del frame. Compara dirección y handle. |
| `template<typename Extractor> decltype(extraer (* static_cast<GameObject * > (nullptr))) buscarInterfazPriorizandoActivo(const char * nombreObjeto,Extractor && extraer)` | Recorre la escena en preorden buscando objetos con ese nombre no marcados para destruir y aplica `extraer` a cada uno; devuelve el primer resultado no nulo de un objeto activo en la jerarquía o, si no hay, el primero de uno inactivo. Devuelve `nullptr` si no hay escena o coincidencias. |
| `void sincronizarRigidBodiesSubarbol(GameObject * nodo)` | Recorre recursivamente el objeto y sus hijos comunicando a cada `RigidBody` si su dueño está activo en la jerarquía. |
| `GameObject * objetoCanvas(const void * interfaz)` | Reinterpreta el handle opaco de interfaz nativa como el `GameObject` que tiene el `Canvas`. |
| `Canvas * canvasDe(const void * interfaz)` | Devuelve el componente `Canvas` del objeto del handle, o `nullptr` si el handle es nulo o no lo tiene. |
| `GameObject * elementoDe(const void * interfaz,const char * idWidget)` | Devuelve el elemento del Canvas cuyo objeto tiene el nombre `idWidget`, o `nullptr` si el handle o el id son nulos o no existe. |
| `TextoUI * textoDe(GameObject & elemento,int profundidad=0)` | Devuelve el `TextoUI` del elemento o, si no tiene, el del primer descendiente que lo tenga, buscando hasta 8 niveles de profundidad; `nullptr` si no hay. |
| `bool finitos(std::initializer_list<float> valores)` | Devuelve `true` si todos los valores de la lista son finitos. |

### [`Behaviour/ScriptGameObjectServiciosObjetos.cpp`](../../FunshiEngineGL/src/Behaviour/ScriptGameObjectServiciosObjetos.cpp)

#### Funciones libres e internas

| Función | Descripción |
|---|---|
| `std::string nombreLibrePara(const std::string & base)` | Devuelve `base` si no lo usa ningún objeto de la escena ni de las altas pendientes de los scripts y, si no, `base N` con el primer N ≥ 1 libre (el mismo resultado que `ClonadorObjetos::nombreLibre`), anotando los sufijos en uso sin copiar los nombres. |
| `std::vector<std::string> nombresTomados()` | Devuelve los nombres en uso en la escena más los de los objetos creados por scripts que aún esperan entrar a la escena. |
| `bool encolarComponente(GameObject * o,std::unique_ptr<Component> componente)` | Encola un componente para agregarlo al objeto al final del frame. Devuelve `false` si no hay editor o escena, el objeto no pertenece a la escena o el componente es nulo. |
| `bool componentePendiente(GameObject * o,bool collider)` | Devuelve `true` si ya hay encolado para el objeto un collider (con `collider` verdadero) o un `RigidBody` (con `collider` falso). |

### [`Behaviour/ScriptGameObjectServiciosRed.cpp`](../../FunshiEngineGL/src/Behaviour/ScriptGameObjectServiciosRed.cpp)

#### Funciones libres e internas

| Función | Descripción |
|---|---|
| `RedScripts & red()` | Devuelve la instancia global `RedScripts` y, en la primera llamada, registra en `ScriptRuntime::alSoltarScript` un gancho que quita los oyentes de red de cada instancia de script que se suelta. |
| `bool puertoValido(int puerto)` | Devuelve `true` si el puerto está entre 0 y 65535. |

### [`Behaviour/ScriptGameObjectServiciosTareas.cpp`](../../FunshiEngineGL/src/Behaviour/ScriptGameObjectServiciosTareas.cpp)

#### Funciones libres e internas

| Función | Descripción |
|---|---|
| `TareasScript::Funcion envolver(FuncionC funcion,void * datos)` | Convierte un puntero a función C y su dato en una `TareasScript::Funcion` que lo invoca; devuelve una función vacía si el puntero es nulo. |

### [`Behaviour/ScriptRuntime.h`](../../FunshiEngineGL/src/Behaviour/ScriptRuntime.h)

#### `class ScriptRuntime`

Fachada estática del sistema de scripts, independiente del lenguaje: elige el backend según la extensión del fuente (`.cpp`, `.rs`, `.java`, `.kt`), compila y carga comportamientos, despacha su ciclo de vida y los campos serializados, detecta cambios del fuente para la recarga en caliente y administra las tareas de los scripts y la liberación de lo que dejan registrado. La usan `GameScene`, los componentes de script y la interfaz del editor.

| Función | Descripción |
|---|---|
| `static const char * lenguajeDeFuente(const std::string & fuente)` | Devuelve el lenguaje según la extensión del fuente: `cpp`, `java`, `rust` o `kotlin`, o una cadena vacía si la extensión no se reconoce. |
| `static BackendScript * backendPara(const std::string & lenguaje)` | Devuelve el backend registrado para el lenguaje, o `nullptr` si no hay ninguno. |
| `static bool compilarYCargar(const std::string & fuente,const std::string & nombreClase,ComportamientoCargado & salida,std::string & error)` | Compila y carga el fuente con opciones de compilación por defecto. Devuelve `false` y completa `error` si falla. |
| `static bool compilarYCargar(const std::string & fuente,const std::string & nombreClase,ComportamientoCargado & salida,std::string & error,const OpcionesCompilacionScript & opciones,std::string * warningsOut=nullptr)` | Determina el lenguaje del fuente y delega en su backend la compilación y carga de la clase con las opciones dadas, devolviendo las advertencias en `warningsOut` si no es nulo. Devuelve `false` y completa `error` si la extensión no se reconoce, no hay backend para el lenguaje o la compilación falla. |
| `static bool tieneArtefactoVigente(const std::string & fuente,const std::string & nombreClase)` | Devuelve `true` si el backend del lenguaje del fuente tiene un artefacto compilado vigente para esa clase. |
| `static void descargar(ComportamientoCargado & c)` | Suelta las tareas y registros de la instancia y luego la descarga con su backend; si no hay backend, reinicia el comportamiento a su estado vacío. |
| `static void descargar(ComportamientoCargado & c,GameObject * owner)` | Suelta las tareas y registros de la instancia y la descarga con su backend indicando el `GameObject` dueño; si no hay backend, reinicia el comportamiento a su estado vacío. |
| `static void llamarInicio(ComportamientoCargado & c,GameObject * owner)` | Invoca `onStart` del comportamiento a través de su backend, con la instancia fijada como dueño en curso de las tareas. |
| `static void llamarActivar(ComportamientoCargado & c,GameObject * owner)` | Invoca `onEnable` del comportamiento a través de su backend, con la instancia fijada como dueño en curso. |
| `static void llamarDesactivar(ComportamientoCargado & c,GameObject * owner)` | Invoca `onDisable` del comportamiento a través de su backend, con la instancia fijada como dueño en curso. |
| `static void llamarActualizar(ComportamientoCargado & c,GameObject * owner,float deltaTime)` | Invoca `onUpdate` del comportamiento con `deltaTime` a través de su backend, con la instancia fijada como dueño en curso. |
| `static void llamarDetener(ComportamientoCargado & c,GameObject * owner)` | Invoca `onStop` del comportamiento a través de su backend y después cancela sus tareas y suelta lo que dejó registrado (oyentes, suscripciones y guardados). |
| `static void llamarContacto(ComportamientoCargado & c,GameObject * owner,Collider * propio,Collider * otro,TipoContacto tipo)` | Invoca el callback de colisión correspondiente al tipo de contacto (entrada, permanencia o salida) a través del backend, con la instancia fijada como dueño en curso. |
| `static void inyectar(ComportamientoCargado & c,const std::vector<ReflejoScripts::ValorCampo> & valores)` | Escribe en la instancia los valores de los campos serializados mediante el backend del lenguaje. |
| `static std::vector<ReflejoScripts::ValorCampo> extraer(ComportamientoCargado & c)` | Lee de la instancia los valores de los campos serializados mediante el backend; vacío si no hay backend. |
| `static bool cambioElFuente(const ComportamientoCargado & c)` | Devuelve `true` si la fecha de modificación del fuente en disco difiere de la registrada al compilar; siempre `false` en Android, con la recarga en caliente deshabilitada, o para comportamientos no cargados, precompilados o sin fuente. |
| `static void setHotReloadHabilitado(bool habilitado)` | Habilita o deshabilita de forma atómica la detección de cambios del fuente para la recarga en caliente. |
| `static bool hotReloadHabilitado()` | Devuelve si la recarga en caliente está habilitada. |
| `static void apagarScripts()` | Cancela todas las tareas de scripts, suelta todos los registros y, si la JVM está arrancada, la apaga; debe llamarse después de descargar todos los comportamientos. |
| `static TareasScript & tareas()` | Devuelve la instancia única de `TareasScript` que administra las tareas de todos los scripts. |
| `static void alSoltarScript(std::function<void (const void * instancia)> funcion)` | Registra una función que se invoca con la instancia de script al detenerla o descargarla, y con `nullptr` al apagar el sistema de scripts; ignora funciones vacías. |
| `static EstadoHerramientas estadoHerramientas()` | Consulta a los backends y devuelve un `EstadoHerramientas` con las rutas y la disponibilidad del compilador C++, Rust y, si el motor tiene soporte JVM, Java y Kotlin, además de la carpeta de caché. |

#### `struct ScriptRuntime::ResultadoCarga`

Resultado de compilar un script para la barra de estado del editor: nombre, si tuvo éxito y mensaje.

#### `struct ScriptRuntime::EstadoHerramientas`

Estado de las herramientas externas de compilación para la barra de estado del editor: rutas del compilador C++, `javac`, `libjvm`, `rustc`, `cargo`, `kotlinc` y la biblioteca estándar de Kotlin, indicadores de soporte y disponibilidad de cada lenguaje, si la JVM está arrancada y la carpeta de caché. Un campo vacío indica que no se detectó.

### [`Behaviour/ScriptRuntime.cpp`](../../FunshiEngineGL/src/Behaviour/ScriptRuntime.cpp)

#### Funciones libres e internas

| Función | Descripción |
|---|---|
| `std::map<std::string,std::unique_ptr<BackendScript>> & backendRegistro()` | Devuelve el registro estático de backends de scripts indexado por lenguaje; en la primera llamada crea los de `cpp` y `rust` y, si el motor se compiló con `FUNSHI_JAVA`, también los de `java` y `kotlin`. |
| `std::string mtimeDe(const std::string & ruta)` | Devuelve la fecha de última modificación de `ruta` como texto (cuenta del reloj del sistema de archivos), o una cadena vacía si no se puede leer. |
| `std::vector<std::function<void (const void *)>> & funcionesAlSoltar()` | Devuelve la lista estática de funciones registradas con `alSoltarScript`. |
| `void soltarScript(TareasScript & tareas,const void * instancia)` | Cancela y espera las tareas de la instancia de script indicada (todas si es `nullptr`) y luego invoca cada función registrada con `alSoltarScript` para soltar lo que el script dejó registrado. |

### [`Behaviour/ScriptServiciosEscenas.h`](../../FunshiEngineGL/src/Behaviour/ScriptServiciosEscenas.h)

#### Funciones libres e internas

| Función | Descripción |
|---|---|
| `int serviciosEscenaSuscribir(int aviso,void (* oyente)(void * datos,const AvisoEscenaScript * aviso),void (* liberar)(void * datos),void * datos)` | Registra, a nombre del script en curso, un oyente C para el aviso de escena 1 (cargar) o 2 (descargar) que recibe un `AvisoEscenaScript` armado con los nombres de escena. Devuelve el id, o 0 si el oyente es nulo o el aviso inválido, en cuyo caso llama a `liberar`. |
| `bool serviciosEscenaDesuscribir(int id)` | Quita el oyente de escena con ese id. Devuelve `false` si no existía. |
| `bool serviciosRedCambiarEscenaParaTodos(const char * nombre)` | Pide a `RedScripts` que el servidor cambie a la escena indicada junto con todos los jugadores. Devuelve `false` si no es servidor, la escena no existe o hay un cambio anterior en curso. |
| `bool serviciosPartidaFijarNumero(const char * clave,double valor)` | Guarda un número en la clave de los datos de partida globales. Devuelve `false` si la clave es inválida. |
| `bool serviciosPartidaFijarTexto(const char * clave,const char * valor)` | Guarda un texto en la clave de los datos de partida globales (un valor nulo se guarda como texto vacío). Devuelve `false` si se rechaza. |
| `bool serviciosPartidaFijarLogico(const char * clave,bool valor)` | Guarda un valor lógico en la clave de los datos de partida globales. Devuelve `false` si se rechaza. |
| `bool serviciosPartidaFijarJson(const char * clave,const char * valorJson)` | Guarda en la clave el valor descrito por el texto JSON. Devuelve `false` si el texto es nulo o no es JSON válido, o la clave se rechaza. |
| `int serviciosPartidaTipo(const char * clave)` | Devuelve el tipo del valor de la clave como entero: 0 no existe, 1 número, 2 texto, 3 lógico, 4 JSON. |
| `double serviciosPartidaNumero(const char * clave,double porDefecto)` | Devuelve el número de la clave, o `porDefecto` si no existe o es de otro tipo. |
| `const char * serviciosPartidaTexto(const char * clave)` | Devuelve el texto de la clave en un búfer válido hasta la siguiente llamada que devuelva texto, o `nullptr` si la clave no existe o no es texto. |
| `bool serviciosPartidaLogico(const char * clave,bool porDefecto)` | Devuelve el valor lógico de la clave, o `porDefecto` si no existe o es de otro tipo. |
| `const char * serviciosPartidaJson(const char * clave)` | Devuelve el valor de la clave serializado como JSON en un búfer temporal, o `nullptr` si la clave no existe. |
| `bool serviciosPartidaBorrar(const char * clave)` | Elimina la clave de los datos de partida. Devuelve `false` si no existía. |
| `void serviciosPartidaLimpiar()` | Elimina todos los datos de partida. |
| `int serviciosPartidaCantidad()` | Devuelve la cantidad de claves de los datos de partida. |
| `const char * serviciosPartidaClave(int indice)` | Devuelve la clave en la posición indicada del orden alfabético en un búfer temporal, o `nullptr` si el índice está fuera de rango; cada llamada recalcula la lista de claves. |
| `bool serviciosPartidaGuardar(const char * ruta)` | Guarda todos los datos de partida como JSON en la ruta dada de forma atómica. Devuelve `false` si falla. |
| `bool serviciosPartidaCargar(const char * ruta)` | Reemplaza los datos de partida por los del archivo JSON indicado; si falla no cambia nada y devuelve `false`. |
| `const char * serviciosDirectorioGuardado()` | Devuelve el directorio de guardado portable del juego en un búfer temporal válido hasta la siguiente llamada que devuelva texto. |
| `bool serviciosPartidaGuardarEnUsuario(const char * nombreArchivoRelativo)` | Serializa todos los datos de partida y los escribe de forma atómica en el archivo relativo indicado de la carpeta de guardado, bajo el mutex de guardado. Devuelve `false` si la ruta es inválida o la escritura falla. |
| `bool serviciosPartidaCargarDeUsuario(const char * nombreArchivoRelativo)` | Reemplaza los datos de partida por los del archivo relativo indicado de la carpeta de guardado, bajo el mutex de guardado. Devuelve `false` si la ruta es inválida o la carga falla. |
| `int serviciosPartidaGuardarEnUsuarioAsincrono(const char * nombreArchivoRelativo,void (* alTerminar)(void * datos,bool ok),void (* liberar)(void * datos),void * datos)` | Serializa todos los datos de partida en el hilo llamador y despacha su escritura asíncrona en la carpeta del usuario. Devuelve el id del guardado, o 0 si la ruta es inválida. |
| `bool serviciosPartidaGuardarEnUsuarioPorPrefijo(const char * nombreArchivoRelativo,const char * prefijo)` | Escribe de forma atómica en la carpeta del usuario solo las claves que comienzan por `prefijo` (todas si es nulo o vacío). Devuelve `false` si la ruta es inválida o la escritura falla. |
| `int serviciosPartidaGuardarEnUsuarioPorPrefijoAsincrono(const char * nombreArchivoRelativo,const char * prefijo,void (* alTerminar)(void * datos,bool ok),void (* liberar)(void * datos),void * datos)` | Serializa las claves que comienzan por `prefijo` y despacha su escritura asíncrona en la carpeta del usuario. Devuelve el id del guardado, o 0 si la ruta es inválida. |
| `bool serviciosPartidaCargarDeUsuarioOpciones(const char * nombreArchivoRelativo,bool mezclar)` | Carga los datos de partida del archivo relativo de la carpeta del usuario, reemplazándolos o, con `mezclar`, combinándolos. Devuelve `false` si la ruta es inválida o la carga falla. |
| `std::uint64_t serviciosPartidaSuscribirCambio(const char * claveOPrefijo,bool esPrefijo,void (* cb)(void * datos,const char * clave),void (* liberar)(void * datos),void * datos)` | Registra a nombre del script en curso un callback C invocado con la clave cuando cambia la clave exacta o una con el prefijo dado; la primera llamada instala el gancho que quita los oyentes al soltar un script. Devuelve el id, o 0 si la clave o el callback son nulos (llamando a `liberar`). |
| `bool serviciosPartidaDesuscribirCambio(std::uint64_t id)` | Quita la suscripción a cambios de partida con ese id. Devuelve `false` si no existía. |

### [`Behaviour/ScriptServiciosEventos.h`](../../FunshiEngineGL/src/Behaviour/ScriptServiciosEventos.h)

#### Funciones libres e internas

| Función | Descripción |
|---|---|
| `std::int64_t serviciosEventoSuscribir(const FiltroEventoScriptC * filtro,void (* oyente)(void * datos,const EventoScriptC * evento),void (* liberar)(void * datos),void * datos)` | Convierte el filtro C en `EventosScript::Filtro` y registra a nombre del script en curso un oyente C que recibe cada evento traducido a `EventoScriptC`. Devuelve el id de la suscripción, o 0 si el oyente o el filtro son nulos o falta el nombre de evento (llamando a `liberar`). |
| `bool serviciosEventoDesuscribir(std::int64_t id)` | Quita la suscripción de eventos con ese id. Devuelve `false` si no existía. |
| `bool serviciosEventoPublicar(const char * nombre,const char * datos,void * emisor)` | Publica de forma síncrona un evento personalizado con la carga de texto y el emisor dados. Devuelve `false` si el nombre está vacío o es un evento reservado del motor. |
| `bool serviciosEventoEsDelMotor(const char * nombre)` | Devuelve `true` si el nombre corresponde a un evento reservado del motor. |
| `int serviciosEventoCantidadSuscriptores(const char * nombre)` | Devuelve la cantidad de suscripciones al evento indicado, o el total si el nombre es nulo o vacío. |

### [`Behaviour/ScriptServiciosRed.h`](../../FunshiEngineGL/src/Behaviour/ScriptServiciosRed.h)

#### Funciones libres e internas

| Función | Descripción |
|---|---|
| `bool serviciosRedIniciarHost(int puerto,int maxClientes)` | Inicia un servidor sin clave en el puerto dado con el máximo de clientes indicado. Devuelve `false` si el puerto está fuera de 0 a 65535 o no se pudo iniciar. |
| `bool serviciosRedConectar(const char * ip,int puerto)` | Inicia una conexión como cliente a la IP y el puerto dados, sin clave. Devuelve `false` si la IP está vacía, el puerto no está entre 1 y 65535 o no se pudo iniciar. |
| `void serviciosRedCerrar()` | Cierra la sesión de red actual, sea servidor o cliente. |
| `int serviciosRedEstado()` | Devuelve el estado de la red: 0 desconectado, 1 servidor, 2 conectando, 3 conectado. |
| `int serviciosRedMiPeerId()` | Devuelve el id de jugador propio: 0 el servidor, 1 o más un cliente, -1 sin conexión. |
| `int serviciosRedCantidadPeers()` | Devuelve la cantidad de pares conectados. |
| `bool serviciosRedEnviar(int peerDestino,const void * datos,int tam,bool confiable)` | Envía bytes sueltos al par indicado (-1: a todos desde el servidor o al servidor desde un cliente), por canal confiable o no. Devuelve `false` si no se pudo enviar. |
| `int serviciosRedRecibir(int * outPeerId,void * buffer,int maxTam)` | Saca el siguiente mensaje de bytes sueltos, escribe el par emisor y copia los datos en `buffer`. Devuelve los bytes leídos, 0 si no hay mensajes, o el tamaño necesario en negativo si el búfer es nulo o chico (el mensaje queda en la cola). |
| `bool serviciosRedIniciarServidor(int puerto,int maxJugadores,const char * clave,unsigned idJuego,const char * ipEscucha,bool jugadorLocal)` | Inicia un servidor de partida con puerto, máximo de jugadores, clave, `idJuego`, IP de escucha y si hay jugador local. Devuelve `false` si el puerto está fuera de 0 a 65535 o no se pudo iniciar. |
| `bool serviciosRedConectarA(const char * direccion,int puerto,const char * clave,const char * datosEntrada,unsigned idJuego)` | Inicia una conexión de partida como cliente a la dirección (IP o nombre) con clave, texto de entrada e `idJuego`; el resultado llega por los avisos de conexión. Devuelve `false` si la dirección está vacía o no se pudo iniciar. |
| `bool serviciosRedExpulsar(int jugador)` | Desde el servidor, expulsa al jugador indicado. Devuelve `false` si no se pudo. |
| `int serviciosRedJugadores(int * salida,int maxCantidad)` | Copia en `salida`, hasta `maxCantidad`, los ids de los jugadores de la partida y devuelve el total aunque lo supere. |
| `float serviciosRedPing(int jugador)` | Devuelve el tiempo de ida y vuelta en milisegundos con el jugador indicado, o -1 si no se conoce. |
| `float serviciosRedPerdida(int jugador)` | Devuelve la fracción de paquetes perdidos (0 a 1) con el jugador indicado. |
| `int serviciosRedUltimoMotivo()` | Devuelve como entero el motivo de la última desconexión o falla (0 ninguno). |
| `bool serviciosRedEnviarMensaje(int destino,const char * tipo,const void * datos,int tam,int canal)` | Envía un mensaje con tipo al destino indicado por el canal 0 (no confiable), 1 (confiable) o 2 (en orden). Devuelve `false` si el tipo es nulo, el canal o el tamaño son inválidos, faltan los datos o el envío falla. |
| `int serviciosRedRecibirMensaje(int * outJugador,char * outTipo,int maxTipo,int * outCanal,void * buffer,int maxTam,int * outTam)` | Consulta el siguiente mensaje que ningún oyente tomó, escribe jugador, tipo (truncado a `maxTipo`), canal y tamaño, y copia los datos en `buffer`. Devuelve 1 si sacó un mensaje, 0 si no hay, o -1 si el búfer es nulo o chico, en cuyo caso el mensaje queda en la cola. |
| `int serviciosRedSuscribir(int aviso,const char * tipo,void (* oyente)(void * datos,AvisoRedScript * aviso),void (* liberar)(void * datos),void * datos)` | Registra a nombre del script en curso un oyente C para el aviso de red 1 a 8 (con filtro de tipo para los mensajes) que recibe un `AvisoRedScript`; el valor de `aceptar` que deje el oyente se devuelve a la red. Devuelve el id, o 0 si el oyente es nulo o el aviso inválido (llamando a `liberar`). |
| `bool serviciosRedDesuscribir(int id)` | Quita el oyente de red con ese id. Devuelve `false` si no existía. |

### [`Behaviour/ScriptServiciosTareas.h`](../../FunshiEngineGL/src/Behaviour/ScriptServiciosTareas.h)

#### Funciones libres e internas

| Función | Descripción |
|---|---|
| `int serviciosTareaEnSegundoPlano(void (* trabajo)(void *),void (* alTerminar)(void *),void (* liberar)(void *),void * datos)` | Encola en `ScriptRuntime::tareas()`, a nombre del script en curso, un trabajo C para un hilo de trabajo con su `alTerminar` opcional en el hilo principal y su `liberar`. Devuelve el id de la tarea, o 0 si no se pudo. |
| `int serviciosTareaEnHiloPrincipal(void (* funcion)(void *),void (* liberar)(void *),void * datos)` | Encola, a nombre del script en curso, una función C para ejecutarse en el hilo principal antes del próximo `onUpdate`; puede llamarse desde cualquier hilo. Devuelve el id de la tarea, o 0 si no se pudo. |
| `int serviciosTareaDespues(float segundos,void (* funcion)(void *),void (* liberar)(void *),void * datos)` | Programa, a nombre del script en curso, una función C para ejecutarse en el hilo principal tras los segundos de juego indicados. Devuelve el id de la tarea, o 0 si no se pudo. |
| `bool serviciosTareaCancelar(int id)` | Cancela la tarea con ese id. Devuelve `true` si aún no se había completado; un trabajo que ya está en ejecución termina y su `alTerminar` no se invoca. |
| `bool serviciosTareaCancelada()` | Devuelve si la tarea que se ejecuta en el hilo actual fue cancelada. |
| `bool serviciosEsHiloPrincipal()` | Devuelve `true` si se ejecuta en el hilo principal o si este aún no fue fijado. |
| `bool enHiloPrincipalScript(const char * servicio)` | Devuelve `true` si se ejecuta en el hilo principal o este aún no fue fijado; en otro hilo devuelve `false` y escribe una única advertencia en `std::cerr` por nombre de servicio, protegida por un mutex. |

## Behaviour/Backends

Backends de lenguajes de script del motor. Cada backend implementa `BackendScript` para C++, Java, Kotlin o Rust: compila el fuente del script con la herramienta correspondiente, mantiene una caché de artefactos, carga el resultado (biblioteca dinámica o clase en una JVM embebida) e invoca los callbacks del comportamiento. Incluye además la detección de toolchains (JDK, Kotlin, Rust, Visual Studio), el armado de comandos de compilación y las funciones nativas JNI que exponen la API del motor a los scripts JVM.

### [`Behaviour/Backends/BackendCpp.h`](../../FunshiEngineGL/src/Behaviour/Backends/BackendCpp.h)

#### `class BackendCpp`

Backend de scripts C++: compila el `.cpp` a una biblioteca compartida con el compilador del motor, la guarda en una caché por hash del fuente y de sus cabeceras, la carga con `dlopen`/`LoadLibrary` e instancia el `IScriptBehaviour` mediante la fábrica exportada. También usa artefactos precompilados del manifiesto y, en Android, las bibliotecas empaquetadas en el APK.

| Función | Descripción |
|---|---|
| `const char * lenguaje() const override` | Devuelve `cpp`. |
| `bool compilarYCargar(const std::string & fuente,const std::string & nombreClase,ComportamientoCargado & salida,std::string & error) override` | Llama a `compilarYCargarConOpciones` con opciones por defecto y sin salida de warnings. |
| `bool compilarYCargarConOpciones(const std::string & fuente,const std::string & nombreClase,ComportamientoCargado & salida,std::string & error,const OpcionesCompilacionScript & opciones,std::string * warningsOut=nullptr) override` | Obtiene la biblioteca del script (precompilada, en caché o compilándola en una carpeta temporal bajo un mutex por artefacto), la carga, instancia el comportamiento con la fábrica exportada, le conecta la tabla de API y de servicios y completa `salida`. Devuelve `false` con el mensaje en `error` si falta el fuente o las cabeceras, si la compilación falla o si no se puede cargar la biblioteca o su fábrica. |
| `bool tieneArtefactoVigente(const std::string & fuente,const std::string & nombreClase) const override` | Devuelve `true` si hay un artefacto precompilado en el manifiesto o una biblioteca en caché no vacía para la versión actual del fuente; en Android devuelve siempre `true`. |
| `void descargar(ComportamientoCargado & comportamiento) override` | Descarga el comportamiento sin objeto dueño, es decir, sin invocar `onStop`. |
| `void descargar(ComportamientoCargado & comportamiento,GameObject * owner) override` | Si hay dueño invoca `onStop`, destruye la instancia, reinicia `comportamiento` antes de cerrar la biblioteca y, si no es precompilada, la cierra y registra la descarga en la caché de artefactos. |
| `void llamarInicio(ComportamientoCargado & comportamiento,GameObject * owner) override` | Invoca `onStart` de la instancia protegido contra excepciones. |
| `void llamarActivar(ComportamientoCargado & comportamiento,GameObject * owner) override` | Invoca `onEnable` de la instancia protegido contra excepciones. |
| `void llamarDesactivar(ComportamientoCargado & comportamiento,GameObject * owner) override` | Invoca `onDisable` de la instancia protegido contra excepciones. |
| `void llamarActualizar(ComportamientoCargado & comportamiento,GameObject * owner,float deltaTime) override` | Invoca `onUpdate` de la instancia con `deltaTime`, protegido contra excepciones. |
| `void llamarDetener(ComportamientoCargado & comportamiento,GameObject * owner) override` | Invoca `onStop` de la instancia protegido contra excepciones. |
| `void llamarContacto(ComportamientoCargado & comportamiento,GameObject * owner,Collider * propio,Collider * otro,TipoContacto tipo) override` | Invoca `onCollisionEnter`, `onCollisionStay` u `onCollisionExit` según `tipo`, protegido contra excepciones; no hace nada si el comportamiento no es válido o ya falló. |
| `static std::string hashBaseArtefacto(const std::string & fuente)` | Devuelve en hexadecimal el hash FNV-1a de 64 bits de la ruta canónica del fuente, el compilador, sus flags y la versión del runtime de scripts. |
| `static std::string artefacto(const std::string & fuente,const std::string & hashBase)` | Devuelve la ruta del artefacto en la carpeta de caché, formada por `hashBase` y la huella de versión del fuente y de sus includes del motor (calculada con `huellaVersionFuenteMemo`), con la extensión de biblioteca de la plataforma. |
| `static std::string compiladorRuta()` | Devuelve el compilador C++ que se usa para los scripts, para mostrarlo en la barra de estado del editor. |
| `static std::string cacheDir()` | Devuelve la carpeta de caché de artefactos de scripts. |

### [`Behaviour/Backends/BackendCpp.cpp`](../../FunshiEngineGL/src/Behaviour/Backends/BackendCpp.cpp)

#### `struct BackendCpp::compilarYCargarConOpciones::ModuloPrecompilado`

Entrada de la caché estática de bibliotecas precompiladas ya cargadas dentro de `compilarYCargarConOpciones`: el manejador de la biblioteca y su función de fábrica.

#### Funciones libres e internas

| Función | Descripción |
|---|---|
| `const char * nombreFabrica()` | Devuelve el nombre del símbolo de fábrica que exporta la biblioteca compilada de un script C++ (`FUNSHI_SYM_CREAR`). |
| `void registrarFalloCallback(ComportamientoCargado & comportamiento,const char * callback,const std::string & detalle)` | Marca el comportamiento con fallo de runtime, guarda el nombre del callback y el detalle, y registra un evento de diagnóstico de nivel error `SCRIPT_CALLBACK_FAILED`. Solo registra el primer fallo y no lanza excepciones. |
| `template<typename Funcion> void invocarCallback(ComportamientoCargado & comportamiento,const char * callback,Funcion && funcion)` | Ejecuta `funcion` si el comportamiento es válido y no tiene un fallo previo; captura cualquier excepción y la registra con `registrarFalloCallback`, de modo que el comportamiento deja de recibir callbacks. |
| `std::string compilador()` | Devuelve el compilador C++ para scripts: el de la variable de entorno `FUNSHI_CXX` si está definida (con un aviso en `std::cerr` si la ruta no existe) o el elegido por `CompilacionCpp::elegirCompilador` a partir del compilador del motor y de la presencia de Visual Studio. |
| `std::string directorioSrcMotor()` | Devuelve la carpeta de cabeceras del motor para compilar scripts, resuelta con `RutaCabecerasScript::resolver` a partir de `FUNSHI_SRC_DIR` (entorno o valor de compilación) y del directorio del ejecutable; puede devolver una cadena vacía si no la encuentra. |
| `std::string directorioCache()` | Devuelve la carpeta de caché de artefactos de scripts: `funshi_scripts` dentro de `TEMP` en Windows o de `TMPDIR` (o `/tmp`) en el resto. |
| `std::string mtimeDe(const std::string & ruta)` | Devuelve como texto la fecha de última modificación del archivo, o una cadena vacía si no se puede leer. |
| `bool artefactoDisponible(const std::string & artefactoPath)` | Devuelve `true` si la ruta es un archivo regular de tamaño mayor a cero. |

### [`Behaviour/Backends/BackendJava.h`](../../FunshiEngineGL/src/Behaviour/Backends/BackendJava.h)

#### `class BackendJava`

Backend de scripts Java: compila el `.java` con `javac` junto al SDK embebido en una carpeta de clases en caché y ejecuta el comportamiento sobre una JVM cargada dinámicamente (`libjvm`/`jvm.dll`) o adoptada (ART en Android), mediante JNI. Cada comportamiento se carga con un cargador de clases propio y los campos serializables se leen y escriben por reflexión JNI.

| Función | Descripción |
|---|---|
| `const char * lenguaje() const override` | Devuelve `java`. |
| `bool compilarYCargar(const std::string & fuente,const std::string & nombreClase,ComportamientoCargado & salida,std::string & error) override` | Usa la clase precompilada del manifiesto si existe; si no, asegura el SDK compilado, recompila el fuente con `javac` cuando falta la clase compilada o su fecha es anterior a la del fuente y carga la clase en `salida`. Devuelve `false` con el mensaje en `error` si falta el fuente o `javac`, si la compilación falla o si la carga en la JVM falla. |
| `void descargar(ComportamientoCargado & comportamiento) override` | Descarga el comportamiento sin objeto dueño, es decir, sin invocar `detener`. |
| `void descargar(ComportamientoCargado & comportamiento,GameObject * owner) override` | Si hay dueño invoca `detener` en la instancia Java, libera las referencias globales de la instancia, la clase y el cargador, destruye el `DatosJava` y reinicia `comportamiento`. |
| `void llamarInicio(ComportamientoCargado & comportamiento,GameObject * owner) override` | Invoca `iniciar(long)` de la instancia Java con el handle del dueño y registra como fallo de runtime cualquier excepción Java. |
| `void llamarActivar(ComportamientoCargado & comportamiento,GameObject * owner) override` | Invoca `alActivar(long)` de la instancia Java si la clase lo define; registra cualquier excepción como fallo de runtime. |
| `void llamarDesactivar(ComportamientoCargado & comportamiento,GameObject * owner) override` | Invoca `alDesactivar(long)` de la instancia Java si la clase lo define; registra cualquier excepción como fallo de runtime. |
| `void llamarActualizar(ComportamientoCargado & comportamiento,GameObject * owner,float deltaTime) override` | Invoca `actualizar(long, double)` de la instancia Java con el handle del dueño y `deltaTime`; registra cualquier excepción como fallo de runtime. |
| `void llamarDetener(ComportamientoCargado & comportamiento,GameObject * owner) override` | Invoca `detener(long)` de la instancia Java; registra cualquier excepción como fallo de runtime. |
| `void llamarContacto(ComportamientoCargado & comportamiento,GameObject * owner,Collider * propio,Collider * otro,TipoContacto tipo) override` | Invoca `colisionInicio`, `colisionPersistencia` o `colisionFin` según `tipo`, con los handles del dueño y de ambos colliders; registra cualquier excepción como fallo de runtime. |
| `void inyectar(ComportamientoCargado & comportamiento,const std::vector<ReflejoScripts::ValorCampo> & valores) override` | Escribe por JNI en los campos de la instancia Java los valores emparejados por nombre según su tipo; los campos de tipo objeto se resuelven por nombre a un handle de `GameObject`. Los campos sin valor no se modifican. |
| `std::vector<ReflejoScripts::ValorCampo> extraer(ComportamientoCargado & comportamiento) override` | Lee por JNI los campos serializables de la instancia Java y devuelve sus valores; los campos de tipo objeto se devuelven como el nombre del `GameObject` referenciado. |
| `static std::string javacRuta()` | Devuelve la ruta de `javac` que usa el backend. |
| `static std::string libjvmRuta()` | Devuelve la ruta de la biblioteca de la JVM resuelta en runtime. |
| `static bool jvmArrancada()` | Devuelve si la JVM ya está arrancada o adoptada. |
| `static std::string cacheDir()` | Devuelve la carpeta de caché de los scripts Java. |
| `static bool adoptarJvmExterna(void * javaVm)` | Adopta una `JavaVM*` ya inicializada (por ejemplo ART en Android), adjuntando el hilo actual si hace falta, sin cargar `libjvm`. Devuelve `false` si el puntero es nulo o no se obtiene el entorno JNI. |
| `static void apagarJvm()` | Libera la caché de clases y, si la JVM es propia, la destruye con `DestroyJavaVM`; si es externa solo la olvida. Debe llamarse desde el hilo que creó la JVM y después de descargar todos los scripts. |

### [`Behaviour/Backends/BackendJavaCiclo.cpp`](../../FunshiEngineGL/src/Behaviour/Backends/BackendJavaCiclo.cpp)

#### Funciones libres e internas

| Función | Descripción |
|---|---|
| `void informarExcepcion(ComportamientoCargado & comportamiento,JNIEnv * env,const char * operacion)` | Si hay una excepción Java sin tratar, la limpia y, si es el primer fallo del comportamiento, lo marca con fallo de runtime, guarda la operación y el detalle y registra un evento de diagnóstico `SCRIPT_CALLBACK_FAILED`. |

### [`Behaviour/Backends/BackendJavaCompilacion.cpp`](../../FunshiEngineGL/src/Behaviour/Backends/BackendJavaCompilacion.cpp)

#### `struct (anónimo)::CacheClaseJvm`

Entrada de la caché de clases Java cargadas: referencias globales al cargador y a la clase, y los `jmethodID` del constructor y de los callbacks de ciclo de vida y de colisión.

#### Funciones libres e internas

| Función | Descripción |
|---|---|
| `std::vector<std::string> rutasSdkRed(const std::string & sdkDir)` | Devuelve las rutas, dentro de `sdkDir`, de los fuentes del SDK Java de red, escenas, datos de partida y eventos (`Red.java`, `Escena.java`, `Partida.java`, `Eventos.java`, entre otros). |
| `std::string firmarCaracter(const std::string & tipo)` | Devuelve el descriptor de tipo JNI para un nombre de tipo Java soportado (`int`, `long`, `float`, `double`, `boolean`, `java.lang.String`), o una cadena vacía si no está soportado. |
| `ReflejoScripts::TagTipo etiquetaDeTipo(const std::string & tipo)` | Devuelve la etiqueta de tipo de campo serializable para un tipo Java: `long` se interpreta como referencia a `GameObject` (`Objeto`) y cualquier tipo no numérico ni lógico como `Texto`. |
| `std::string leerArchivo(const std::string & ruta)` | Devuelve el contenido completo del archivo, o una cadena vacía si no se puede abrir. |
| `void escribirSiCambia(const std::string & ruta,const std::string & contenido)` | Escribe `contenido` en `ruta`, creando las carpetas necesarias, solo si el archivo no existe o su contenido es distinto. |
| `std::unordered_map<std::string,CacheClaseJvm> & mapaCacheClasesJvm()` | Devuelve el mapa estático de clases Java cargadas, indexado por carpeta de clases, nombre de clase y fecha del fuente. |

### [`Behaviour/Backends/BackendJavaDetalle.h`](../../FunshiEngineGL/src/Behaviour/Backends/BackendJavaDetalle.h)

#### `struct BackendJavaDetalle::Jvm`

Estado global de la JVM usada por `BackendJava`: la biblioteca `libjvm` cargada, el `JavaVM` y el `JNIEnv` del hilo que la creó o adoptó, si la JVM es externa (por ejemplo ART en Android) y el último mensaje de error.

#### `struct (anónimo)::raicesRegistroWindows::Origen`

Par clave de registro y nombre de valor que `raicesRegistroWindows` consulta para obtener la raíz de cada JDK.

#### `class BackendJavaDetalle::MarcoLocalJNI`

Guarda RAII de un marco de referencias locales JNI: `abrir` lo empuja y el destructor lo libera si se abrió.

| Función | Descripción |
|---|---|
| `explicit MarcoLocalJNI(JNIEnv * entorno)` | Guarda el entorno JNI sin abrir ningún marco. |
| `~MarcoLocalJNI()` | Libera el marco de referencias locales si se abrió. |
| `bool abrir(jint capacidad)` | Empuja un marco de referencias locales con la capacidad indicada; devuelve `true` si se abrió. |

#### `struct BackendJavaDetalle::DatosJava`

Estado privado de `BackendJava` para un comportamiento cargado (se guarda en `ComportamientoCargado::datos`): referencias globales a la clase y a su cargador, los `jmethodID` de los callbacks de ciclo de vida y de colisión, y los `jfieldID` de los campos serializables por nombre.

#### Funciones libres e internas

| Función | Descripción |
|---|---|
| `Jvm & jvm()` | Devuelve la instancia única (estática) del estado `Jvm`. |
| `std::string directorioCache()` | Devuelve la carpeta de caché de los scripts Java: `funshi_scripts/java` dentro de `TEMP` en Windows o de `TMPDIR` (o `/tmp`) en el resto. |
| `void limpiarCacheClasesJvm(JNIEnv * env)` | Libera las referencias globales JNI de clases y cargadores guardadas en la caché de clases Java y vacía la caché; sin `env` solo vacía el mapa. |
| `fs::path libjvmEnRaiz(const fs::path & raiz)` | Devuelve la ruta de la biblioteca de la JVM (`bin/server/jvm.dll` en Windows, `lib/server/libjvm.so` o `.dylib` en el resto) dentro de la raíz de JDK dada, o una ruta vacía si no existe. En Windows también acepta como raíz la ruta de un `jvm.lib`. |
| `fs::path javacEnRaiz(const fs::path & raiz)` | Devuelve la ruta de `bin/javac` (o `bin/javac.exe`) dentro de la raíz de JDK dada, o una ruta vacía si no existe. |
| `fs::path raizJreEmbebido()` | Devuelve la carpeta `jre` junto al ejecutable, o una ruta vacía si no se conoce el directorio del ejecutable. |
| `std::vector<fs::path> raicesRegistroWindows()` | Solo en Windows: devuelve las raíces de JDK registradas en el registro de Windows bajo las claves de JavaSoft y Eclipse Adoptium. |
| `std::vector<fs::path> raicesComunesWindows()` | Solo en Windows: devuelve las subcarpetas de las ubicaciones de instalación habituales de JDK en `Program Files` (Java, Eclipse Adoptium, Microsoft, Amazon Corretto, Zulu) y en `LOCALAPPDATA`. |
| `std::vector<fs::path> raicesJdk()` | Devuelve, sin duplicados y en orden de prioridad, las raíces candidatas de JDK: el JRE embebido, el JDK de la carpeta de toolchains del motor, `JAVA_HOME` y las ubicaciones del registro y de instalación habituales de la plataforma. |
| `const std::vector<fs::path> & raicesJdkCache()` | Devuelve la lista de `raicesJdk`, calculada una sola vez en la primera llamada. |
| `const ResolucionJdk::Herramientas & herramientasJdk()` | Devuelve, calculadas una sola vez, las herramientas de JDK a usar: la biblioteca de la JVM (de `FUNSHI_LIBJVM` o de la primera raíz con JVM), su raíz y el `javac` de esa misma raíz; como último recurso usa la ruta de JVM fijada en compilación, y la variable `JAVAC` reemplaza el compilador deducido. |
| `std::string rutaLibjvm()` | Devuelve la ruta de la biblioteca de la JVM resuelta por `herramientasJdk`. |
| `bool arrancarJvm(const std::string & classesDir,std::string & error)` | Carga la biblioteca de la JVM y crea la máquina virtual con la classpath `classesDir` más la biblioteca estándar de Kotlin si está disponible. Devuelve `true` si la JVM ya estaba arrancada o se creó; devuelve `false` con el mensaje en `error` si no hay biblioteca, no exporta `JNI_CreateJavaVM` o la creación falla. |
| `JNIEnv * entorno()` | Devuelve el `JNIEnv` de la JVM, o `nullptr` si no está arrancada. |
| `std::string javacExe()` | Devuelve la ruta de `javac` resuelta por `herramientasJdk` o, si no hay ninguna, el valor fijado en compilación (`javac` por defecto). |
| `inline std::string nuevoNombreUTF8(const std::string & estrecho)` | Convierte una cadena en la codificación nativa del sistema a UTF-8 para pasarla a JNI; en POSIX la devuelve igual. |
| `std::string detalleExcepcion(JNIEnv * env)` | Si hay una excepción Java sin tratar, devuelve su mensaje o, si no tiene, el nombre simple de su clase, y la limpia; devuelve una cadena vacía si no hay excepción. |
| `std::string leerCadena(JNIEnv * env,jstring valor)` | Devuelve el contenido UTF-8 de la cadena Java, o una cadena vacía si `env` o `valor` son nulos o no se puede leer. |
| `std::string contextoHerramientas(const std::string & classesDir)` | Devuelve un bloque de texto multilínea con la carpeta de caché, la carpeta de clases y las rutas resueltas de `javac`, la JVM y el JDK, para agregar a los mensajes de error. |
| `void * comoObjeto(jlong objeto)` | Convierte el handle `long` recibido desde Java en el puntero opaco al objeto del motor. |
| `jstring nativoNombre(JNIEnv * env,jclass,jlong objeto)` | Implementación JNI de `Nativo.nombre`: devuelve el nombre del objeto como cadena Java (vacía si no tiene). |
| `jfloat nativoPosicionX(JNIEnv *,jclass,jlong o)` | Implementación JNI de `Nativo.posicionX`: devuelve la coordenada X de la posición del objeto. |
| `jfloat nativoPosicionY(JNIEnv *,jclass,jlong o)` | Implementación JNI de `Nativo.posicionY`: devuelve la coordenada Y de la posición del objeto. |
| `jfloat nativoPosicionZ(JNIEnv *,jclass,jlong o)` | Implementación JNI de `Nativo.posicionZ`: devuelve la coordenada Z de la posición del objeto. |
| `void nativoFijarPosicion(JNIEnv *,jclass,jlong o,jfloat x,jfloat y,jfloat z)` | Implementación JNI de `Nativo.fijarPosicion`: asigna la posición del objeto. |
| `jboolean nativoFijarVelocidadHorizontal(JNIEnv *,jclass,jlong o,jfloat x,jfloat z)` | Implementación JNI de `Nativo.fijarVelocidadHorizontal`: asigna la velocidad horizontal mundial (X, Z) del cuerpo rígido del objeto; devuelve `false` si no tiene `RigidBody`. |
| `jboolean nativoSaltar(JNIEnv *,jclass,jlong o,jfloat velocidad)` | Implementación JNI de `Nativo.saltar`: aplica un salto con la velocidad indicada si el cuerpo está apoyado; devuelve si saltó. |
| `jstring nativoEtiqueta(JNIEnv * env,jclass,jlong objeto)` | Implementación JNI de `Nativo.etiqueta`: devuelve la etiqueta del objeto como cadena Java (vacía si no tiene). |
| `jboolean nativoTieneEtiqueta(JNIEnv * env,jclass,jlong objeto,jstring etiqueta)` | Implementación JNI de `Nativo.tieneEtiqueta`: devuelve si el objeto tiene la etiqueta dada; `false` si la etiqueta es nula. |
| `jlong nativoObjetoDeCollider(JNIEnv *,jclass,jlong collider)` | Implementación JNI de `Nativo.objetoDeCollider`: devuelve el handle del objeto dueño del collider, o 0. |
| `void nativoFijarEscala(JNIEnv *,jclass,jlong o,jfloat x,jfloat y,jfloat z)` | Implementación JNI de `Nativo.fijarEscala`: asigna la escala del objeto. |
| `void nativoFijarRotacion(JNIEnv *,jclass,jlong o,jfloat a,jfloat x,jfloat y,jfloat z)` | Implementación JNI de `Nativo.fijarRotacion`: asigna la rotación del objeto como ángulo y eje. |
| `jfloat nativoRotacion(JNIEnv *,jclass,jlong objeto,int eje)` | Devuelve un componente de la rotación del objeto según `eje`: 0 el ángulo en radianes, 1, 2 y 3 los componentes X, Y y Z del eje unitario. |
| `jfloat nativoEscala(JNIEnv *,jclass,jlong objeto,int eje)` | Devuelve el componente de la escala del objeto según `eje` (0 = X, 1 = Y, otro = Z). |
| `jfloat nativoRotacionAngulo(JNIEnv * e,jclass c,jlong o)` | Implementación JNI de `Nativo.rotacionAngulo`: devuelve el ángulo de rotación del objeto en radianes. |
| `jfloat nativoRotacionEjeX(JNIEnv * e,jclass c,jlong o)` | Implementación JNI de `Nativo.rotacionEjeX`: devuelve el componente X del eje de rotación. |
| `jfloat nativoRotacionEjeY(JNIEnv * e,jclass c,jlong o)` | Implementación JNI de `Nativo.rotacionEjeY`: devuelve el componente Y del eje de rotación. |
| `jfloat nativoRotacionEjeZ(JNIEnv * e,jclass c,jlong o)` | Implementación JNI de `Nativo.rotacionEjeZ`: devuelve el componente Z del eje de rotación. |
| `jfloat nativoEscalaX(JNIEnv * e,jclass c,jlong o)` | Implementación JNI de `Nativo.escalaX`: devuelve la escala X del objeto. |
| `jfloat nativoEscalaY(JNIEnv * e,jclass c,jlong o)` | Implementación JNI de `Nativo.escalaY`: devuelve la escala Y del objeto. |
| `jfloat nativoEscalaZ(JNIEnv * e,jclass c,jlong o)` | Implementación JNI de `Nativo.escalaZ`: devuelve la escala Z del objeto. |
| `void nativoImprimir(JNIEnv * env,jclass,jstring texto)` | Implementación JNI de `Nativo.imprimir`: escribe el texto en la consola del motor; ignora cadenas nulas. |
| `jint nativoReproducirSonido(JNIEnv * env,jclass,jstring ruta,jfloat volumen,jboolean bucle)` | Implementación JNI de `Nativo.reproducirSonido`: reproduce el archivo de sonido con el volumen y bucle indicados; devuelve un handle mayor o igual a 0, o -1 si la ruta es nula o no se pudo reproducir. |
| `void nativoDetenerSonido(JNIEnv *,jclass,jint handle)` | Implementación JNI de `Nativo.detenerSonido`: detiene el sonido del handle dado. |
| `jboolean nativoReproducirMusica(JNIEnv * env,jclass,jstring ruta,jfloat volumen,jfloat fundido)` | Implementación JNI de `Nativo.reproducirMusica`: reproduce la pista de música con el volumen y el fundido indicados; devuelve `false` si la ruta es nula o no se pudo reproducir. |
| `void nativoDetenerMusica(JNIEnv *,jclass,jfloat fundido)` | Implementación JNI de `Nativo.detenerMusica`: detiene la música con un fundido de salida de la duración dada. |
| `void nativoVolumenMusica(JNIEnv *,jclass,jfloat volumen)` | Implementación JNI de `Nativo.volumenMusica`: asigna el volumen de la música. |
| `jlong nativoObjetoPorNombre(JNIEnv * env,jclass,jstring nombre)` | Implementación JNI de `Nativo.objetoPorNombre`: devuelve el handle del objeto con ese nombre, o 0 si no existe o el nombre es nulo. |
| `jlong nativoObjetoPorId(JNIEnv *,jclass,jint id)` | Implementación JNI de `Nativo.objetoPorId`: devuelve el handle del objeto con ese ID persistente, o 0. |
| `jlong nativoObjetoPorEtiqueta(JNIEnv * env,jclass,jstring etiqueta)` | Implementación JNI de `Nativo.objetoPorEtiqueta`: devuelve el handle del primer objeto con esa etiqueta, o 0 si no hay o la etiqueta es nula. |
| `jboolean nativoTecla(JNIEnv * env,jstring tecla,int consulta)` | Consulta el estado de la tecla nombrada según `consulta`: 0 sostenida, 1 presionada en este frame, otro valor soltada en este frame. Devuelve `false` si el nombre es nulo. |
| `jboolean nativoTeclaSostiene(JNIEnv * env,jclass,jstring tecla)` | Implementación JNI de `Nativo.teclaSostiene`: devuelve si la tecla nombrada está sostenida. |
| `jboolean nativoTeclaPresionada(JNIEnv * env,jclass,jstring tecla)` | Implementación JNI de `Nativo.teclaPresionada`: devuelve si la tecla nombrada se presionó en este frame. |
| `jboolean nativoTeclaSoltada(JNIEnv * env,jclass,jstring tecla)` | Implementación JNI de `Nativo.teclaSoltada`: devuelve si la tecla nombrada se soltó en este frame. |
| `jfloat nativoDeltaMouseX(JNIEnv *,jclass)` | Implementación JNI de `Nativo.deltaMouseX`: devuelve el desplazamiento horizontal del mouse en el frame. |
| `jfloat nativoDeltaMouseY(JNIEnv *,jclass)` | Implementación JNI de `Nativo.deltaMouseY`: devuelve el desplazamiento vertical del mouse en el frame. |
| `jfloat nativoMasa(JNIEnv *,jclass,jlong o)` | Implementación JNI de `Nativo.masa`: devuelve la masa del cuerpo rígido (0 = estático o sin cuerpo). |
| `jboolean nativoFijarMasa(JNIEnv *,jclass,jlong o,jfloat masa)` | Implementación JNI de `Nativo.fijarMasa`: asigna la masa del cuerpo rígido; devuelve `false` si el objeto no tiene el componente requerido. |
| `jboolean nativoUsaGravedad(JNIEnv *,jclass,jlong o)` | Implementación JNI de `Nativo.usaGravedad`: devuelve si el cuerpo rígido usa gravedad. |
| `jboolean nativoFijarUsoGravedad(JNIEnv *,jclass,jlong o,jboolean usar)` | Implementación JNI de `Nativo.fijarUsoGravedad`: activa o desactiva la gravedad del cuerpo rígido; devuelve `false` si el objeto no tiene el componente requerido. |
| `jfloat nativoEscalaGravedad(JNIEnv *,jclass,jlong o)` | Implementación JNI de `Nativo.escalaGravedad`: devuelve el factor de escala de gravedad del cuerpo rígido. |
| `jboolean nativoFijarEscalaGravedad(JNIEnv *,jclass,jlong o,jfloat escala)` | Implementación JNI de `Nativo.fijarEscalaGravedad`: asigna el factor de escala de gravedad del cuerpo rígido; devuelve `false` si el objeto no tiene el componente requerido. |
| `jfloat nativoFriccion(JNIEnv *,jclass,jlong o)` | Implementación JNI de `Nativo.friccion`: devuelve la fricción del cuerpo rígido. |
| `jboolean nativoFijarFriccion(JNIEnv *,jclass,jlong o,jfloat friccion)` | Implementación JNI de `Nativo.fijarFriccion`: asigna la fricción del cuerpo rígido; devuelve `false` si el objeto no tiene el componente requerido. |
| `jboolean nativoFreezeEje(JNIEnv *,jclass,jlong o,jint eje,bool rotacion)` | Devuelve si el eje dado (0 = X, 1 = Y, 2 = Z) del cuerpo rígido tiene congelada la rotación (`rotacion` verdadero) o la posición. |
| `jboolean nativoPosicionCongelada(JNIEnv * e,jclass c,jlong o,jint eje)` | Implementación JNI de `Nativo.posicionCongelada`: devuelve si la posición del cuerpo está congelada en el eje dado. |
| `jboolean nativoRotacionCongelada(JNIEnv * e,jclass c,jlong o,jint eje)` | Implementación JNI de `Nativo.rotacionCongelada`: devuelve si la rotación del cuerpo está congelada en el eje dado. |
| `jboolean nativoFijarFreeze(JNIEnv *,jclass,jlong o,jboolean x,jboolean y,jboolean z,bool rotacion)` | Congela o libera por eje la rotación (`rotacion` verdadero) o la posición del cuerpo rígido; devuelve `false` si el objeto no tiene cuerpo. |
| `jboolean nativoFijarFreezePosicion(JNIEnv * e,jclass c,jlong o,jboolean x,jboolean y,jboolean z)` | Implementación JNI de `Nativo.fijarFreezePosicion`: congela o libera la posición del cuerpo en X, Y y Z; devuelve `false` si el objeto no tiene el componente requerido. |
| `jboolean nativoFijarFreezeRotacion(JNIEnv * e,jclass c,jlong o,jboolean x,jboolean y,jboolean z)` | Implementación JNI de `Nativo.fijarFreezeRotacion`: congela o libera la rotación del cuerpo en X, Y y Z; devuelve `false` si el objeto no tiene el componente requerido. |
| `void nativoFijarGravedadGlobal(JNIEnv *,jclass,jfloat x,jfloat y,jfloat z)` | Implementación JNI de `Nativo.fijarGravedadGlobal`: asigna el vector de gravedad global del mundo físico. |
| `jfloat nativoGravedadGlobalEje(JNIEnv *,jclass,int eje)` | Devuelve el componente de la gravedad global según `eje` (0 = X, 2 = Z, otro = Y). |
| `jfloat nativoGravedadGlobalX(JNIEnv * e,jclass c)` | Implementación JNI de `Nativo.gravedadGlobalX`: devuelve el componente X de la gravedad global. |
| `jfloat nativoGravedadGlobalY(JNIEnv * e,jclass c)` | Implementación JNI de `Nativo.gravedadGlobalY`: devuelve el componente Y de la gravedad global. |
| `jfloat nativoGravedadGlobalZ(JNIEnv * e,jclass c)` | Implementación JNI de `Nativo.gravedadGlobalZ`: devuelve el componente Z de la gravedad global. |
| `jlong nativoCrearObjeto(JNIEnv * env,jclass,jstring nombre,jlong padre)` | Implementación JNI de `Nativo.crearObjeto`: crea un objeto con el nombre dado (o sin nombre si es nulo) como hijo de `padre`; devuelve su handle, que entra en la escena al final del frame. |
| `jboolean nativoDestruirObjeto(JNIEnv *,jclass,jlong o)` | Implementación JNI de `Nativo.destruirObjeto`: marca el objeto para borrarse al final del frame; devuelve si se marcó. |
| `jlong nativoClonarObjeto(JNIEnv *,jclass,jlong original,jlong padre)` | Implementación JNI de `Nativo.clonarObjeto`: crea una copia profunda del objeto, con sus componentes, como hija de `padre` (raíz si es 0); devuelve su handle. |
| `jboolean nativoAgregarColliderEsfera(JNIEnv *,jclass,jlong o,jfloat radio)` | Implementación JNI de `Nativo.agregarColliderEsfera`: agrega un collider esférico del radio dado; devuelve `false` si el objeto ya tiene collider. |
| `jboolean nativoAgregarColliderCubo(JNIEnv *,jclass,jlong o,jfloat radio)` | Implementación JNI de `Nativo.agregarColliderCubo`: agrega un collider cúbico del semilado dado; devuelve `false` si el objeto ya tiene collider. |
| `jboolean nativoAgregarRigidBody(JNIEnv *,jclass,jlong o,jfloat masa)` | Implementación JNI de `Nativo.agregarRigidBody`: agrega un cuerpo rígido con la masa dada; devuelve `false` si no hay collider o ya tiene cuerpo. |
| `jlong nativoInstanciarPrefab(JNIEnv * env,jclass,jstring nombre,jlong padre)` | Implementación JNI de `Nativo.instanciarPrefab`: instancia el prefab nombrado como hijo de `padre`; devuelve el handle de la raíz de la instancia, o 0 si el nombre es nulo o no existe. |
| `jobjectArray nativoListarPrefabs(JNIEnv * env,jclass)` | Implementación JNI de `Nativo.listarPrefabs`: devuelve un array Java con los nombres de los prefabs disponibles, o `null` si no hay lista. |
| `jlong nativoInterfazDeObjeto(JNIEnv * env,jclass,jstring nombreObjeto)` | Implementación JNI de `Nativo.interfazDeObjeto`: devuelve el handle de la interfaz (`InterfaceComponent`) del objeto nombrado, o 0 si no existe. |
| `jboolean nativoInterfazActiva(JNIEnv *,jclass,jlong interfaz)` | Implementación JNI de `Nativo.interfazActiva`: devuelve si la interfaz está activa. |
| `void nativoInterfazEstablecerActiva(JNIEnv *,jclass,jlong interfaz,jboolean activa)` | Implementación JNI de `Nativo.interfazEstablecerActiva`: activa o desactiva la interfaz. |
| `jboolean nativoInterfazEstablecerEstado(JNIEnv * env,jclass,jlong interfaz,jstring jsonEstado)` | Implementación JNI de `Nativo.interfazEstablecerEstado`: reemplaza el árbol de estado de la interfaz por el objeto JSON dado; devuelve `false` si el texto es nulo o no es JSON válido. |
| `jboolean nativoInterfazEstablecerValor(JNIEnv * env,jclass,jlong interfaz,jstring clave,jstring valorJson)` | Implementación JNI de `Nativo.interfazEstablecerValor`: fija el literal JSON `valorJson` en la ruta JSON Pointer `clave` del estado de la interfaz; devuelve `false` si algún argumento es nulo o la operación falla. |
| `jstring nativoInterfazValor(JNIEnv * env,jclass,jlong interfaz,jstring rutaJson)` | Implementación JNI de `Nativo.interfazValor`: devuelve como texto JSON el valor que la interfaz expone en la ruta dada, o `null` si no existe. |
| `jlong nativoInterfazNativaDeObjeto(JNIEnv * env,jclass,jstring nombreObjeto)` | Implementación JNI de `Nativo.interfazNativaDeObjeto`: devuelve el handle del `Canvas` del objeto nombrado o del que lo contiene, o 0 si no existe. |
| `jboolean nativoInterfazNativaVisible(JNIEnv *,jclass,jlong interfaz)` | Implementación JNI de `Nativo.interfazNativaVisible`: devuelve si el `Canvas` está visible. |
| `void nativoInterfazNativaEstablecerVisible(JNIEnv *,jclass,jlong interfaz,jboolean visible)` | Implementación JNI de `Nativo.interfazNativaEstablecerVisible`: muestra u oculta el `Canvas`. |
| `jboolean nativoInterfazNativaEstablecerTexto(JNIEnv * env,jclass,jlong interfaz,jstring idWidget,jstring texto)` | Implementación JNI de `Nativo.interfazNativaEstablecerTexto`: cambia el texto del elemento `idWidget` del `Canvas`; devuelve `false` si algún argumento es nulo o el elemento no existe. |
| `jboolean nativoInterfazNativaEstablecerVisibleWidget(JNIEnv * env,jclass,jlong interfaz,jstring idWidget,jboolean visible)` | Implementación JNI de `Nativo.interfazNativaEstablecerVisibleWidget`: muestra u oculta el elemento `idWidget` del `Canvas`; devuelve `false` si el id es nulo o el elemento no existe. |
| `jboolean nativoInterfazNativaBotonPulsado(JNIEnv * env,jclass,jlong interfaz,jstring idWidget)` | Implementación JNI de `Nativo.interfazNativaBotonPulsado`: devuelve si el botón `idWidget` del `Canvas` se pulsó en este frame. |
| `jboolean nativoInterfazNativaBotonSostiene(JNIEnv * env,jclass,jlong interfaz,jstring idWidget)` | Implementación JNI de `Nativo.interfazNativaBotonSostiene`: devuelve si el botón `idWidget` del `Canvas` está sostenido. |
| `jboolean nativoInterfazNativaBotonSobre(JNIEnv * env,jclass,jlong interfaz,jstring idWidget)` | Implementación JNI de `Nativo.interfazNativaBotonSobre`: devuelve si el puntero está sobre el botón `idWidget` del `Canvas`. |
| `jboolean nativoInterfazNativaEstablecerTamanoWidget(JNIEnv * env,jclass,jlong interfaz,jstring idWidget,jfloat w,jfloat h)` | Implementación JNI de `Nativo.interfazNativaEstablecerTamanoWidget`: cambia el ancho y el alto del elemento `idWidget`; devuelve `false` si el id es nulo o el elemento no existe. |
| `jboolean nativoInterfazNativaEstablecerColorWidget(JNIEnv * env,jclass,jlong interfaz,jstring idWidget,jfloat r,jfloat g,jfloat b,jfloat a)` | Implementación JNI de `Nativo.interfazNativaEstablecerColorWidget`: cambia el color RGBA del elemento `idWidget`; devuelve `false` si el id es nulo o el elemento no existe. |
| `jboolean nativoInterfazNativaEstablecerPosicionWidget(JNIEnv * env,jclass,jlong interfaz,jstring idWidget,jfloat x,jfloat y)` | cambia la posición del elemento `idWidget`; devuelve `false` si el id es nulo o el elemento no existe. |
| `jboolean nativoEmisorActivo(JNIEnv *,jclass,jlong o)` | Implementación JNI de `Nativo.emisorActivo`: devuelve si el emisor de partículas del objeto está activo. |
| `jboolean nativoEmisorEstablecerActivo(JNIEnv *,jclass,jlong o,jboolean activo)` | Implementación JNI de `Nativo.emisorEstablecerActivo`: activa o desactiva el emisor de partículas; devuelve `false` si el objeto no tiene emisor. |
| `jboolean nativoEmisorFijarTasa(JNIEnv *,jclass,jlong o,jint cantidadPorSegundo)` | Implementación JNI de `Nativo.emisorFijarTasa`: asigna la cantidad de partículas emitidas por segundo; devuelve `false` si el objeto no tiene emisor. |
| `jboolean nativoEmisorEmitirRafaga(JNIEnv *,jclass,jlong o,jint cantidad)` | Implementación JNI de `Nativo.emisorEmitirRafaga`: emite de inmediato `cantidad` partículas en la posición global del objeto; devuelve `false` si no tiene emisor. |
| `jboolean nativoAnimador2DFijarRango(JNIEnv *,jclass,jlong o,jint primerFrame,jint ultimoFrame,jfloat fps,jboolean bucle)` | Implementación JNI de `Nativo.animador2DFijarRango`: asigna al `Animador2D` el rango de frames, los fotogramas por segundo y el bucle; devuelve `false` si el objeto no tiene el componente requerido. |
| `jboolean nativoAnimador2DReproducir(JNIEnv *,jclass,jlong o,jboolean reproduciendo)` | Implementación JNI de `Nativo.animador2DReproducir`: reproduce o pausa el `Animador2D`; devuelve `false` si el objeto no tiene el componente requerido. |
| `jboolean nativoAnimador2DReiniciar(JNIEnv *,jclass,jlong o)` | Implementación JNI de `Nativo.animador2DReiniciar`: reinicia el `Animador2D` al primer frame; devuelve `false` si el objeto no tiene el componente requerido. |
| `jboolean nativoSpriteFijarTinte(JNIEnv *,jclass,jlong o,jfloat r,jfloat g,jfloat b,jfloat a)` | Implementación JNI de `Nativo.spriteFijarTinte`: asigna el tinte RGBA del `SpriteRenderer`; devuelve `false` si el objeto no tiene el componente requerido. |
| `jboolean nativoSpriteFijarFlipX(JNIEnv *,jclass,jlong o,jboolean flip)` | Implementación JNI de `Nativo.spriteFijarFlipX`: espeja horizontalmente el `SpriteRenderer`; devuelve `false` si el objeto no tiene el componente requerido. |
| `jboolean nativoEstaActivo(JNIEnv *,jclass,jlong o)` | Implementación JNI de `Nativo.estaActivo`: devuelve si el objeto está activo. |
| `void nativoFijarActivo(JNIEnv *,jclass,jlong o,jboolean activo)` | Implementación JNI de `Nativo.fijarActivo`: activa o desactiva el objeto. |
| `jboolean nativoMaterialFijarDifuso(JNIEnv *,jclass,jlong o,jfloat r,jfloat g,jfloat b)` | Implementación JNI de `Nativo.materialFijarDifuso`: asigna el color difuso del material del objeto; devuelve `false` si el objeto no tiene el componente requerido. |
| `jboolean nativoMaterialFijarEmision(JNIEnv *,jclass,jlong o,jfloat r,jfloat g,jfloat b)` | Implementación JNI de `Nativo.materialFijarEmision`: asigna el color de emisión del material del objeto; devuelve `false` si el objeto no tiene el componente requerido. |
| `jboolean nativoAnimadorClip(JNIEnv * env,jclass,jlong o,jstring rutaClip)` | Implementación JNI de `Nativo.animadorClip`: asigna el clip de `AnimadorTransform` de la ruta dada; devuelve `false` si la ruta es nula o falta el componente. |
| `jboolean nativoAnimadorReproducir(JNIEnv *,jclass,jlong o)` | Implementación JNI de `Nativo.animadorReproducir`: reproduce el `AnimadorTransform` del objeto; devuelve `false` si el objeto no tiene el componente requerido. |
| `jboolean nativoAnimadorPausar(JNIEnv *,jclass,jlong o)` | Implementación JNI de `Nativo.animadorPausar`: pausa el `AnimadorTransform` del objeto; devuelve `false` si el objeto no tiene el componente requerido. |
| `jboolean nativoAnimadorReiniciar(JNIEnv *,jclass,jlong o)` | Implementación JNI de `Nativo.animadorReiniciar`: reinicia el `AnimadorTransform` del objeto; devuelve `false` si el objeto no tiene el componente requerido. |
| `jboolean nativoEsqueletoReproducirClip(JNIEnv * env,jclass,jlong o,jstring nombreClip,jfloat duracionBlend,jboolean bucle)` | Implementación JNI de `Nativo.esqueletoReproducirClip`: reproduce en el `AnimadorEsqueletico` el clip nombrado con la duración de mezcla y el bucle dados; devuelve `false` si el nombre es nulo o falta el componente. |
| `jboolean nativoEsqueletoFijarVelocidad(JNIEnv *,jclass,jlong o,jfloat velocidad)` | Implementación JNI de `Nativo.esqueletoFijarVelocidad`: asigna la velocidad de reproducción del `AnimadorEsqueletico`; devuelve `false` si el objeto no tiene el componente requerido. |
| `jboolean nativoEsqueletoPausar(JNIEnv *,jclass,jlong o)` | Implementación JNI de `Nativo.esqueletoPausar`: pausa el `AnimadorEsqueletico`; devuelve `false` si el objeto no tiene el componente requerido. |
| `jboolean nativoEsqueletoReanudar(JNIEnv *,jclass,jlong o)` | Implementación JNI de `Nativo.esqueletoReanudar`: reanuda el `AnimadorEsqueletico`; devuelve `false` si el objeto no tiene el componente requerido. |
| `jfloat nativoTerrenoObtenerAltura(JNIEnv *,jclass,jlong o,jfloat x,jfloat z)` | Implementación JNI de `Nativo.terrenoObtenerAltura`: devuelve la altura de la superficie del terreno en la posición mundial (x, z), o 0 si el objeto no tiene `Terreno`. |
| `jfloat nativoTerrenoNormalX(JNIEnv *,jclass,jlong o,jfloat x,jfloat z)` | Implementación JNI de `Nativo.terrenoNormalX`: devuelve el componente X de la normal del terreno en (x, z), o 0 si no hay datos. |
| `jfloat nativoTerrenoNormalY(JNIEnv *,jclass,jlong o,jfloat x,jfloat z)` | Implementación JNI de `Nativo.terrenoNormalY`: devuelve el componente Y de la normal del terreno en (x, z), o 1 si no hay datos. |
| `jfloat nativoTerrenoNormalZ(JNIEnv *,jclass,jlong o,jfloat x,jfloat z)` | Implementación JNI de `Nativo.terrenoNormalZ`: devuelve el componente Z de la normal del terreno en (x, z), o 0 si no hay datos. |
| `jboolean nativoTerrenoEsHueco(JNIEnv *,jclass,jlong o,jfloat x,jfloat z)` | Implementación JNI de `Nativo.terrenoEsHueco`: devuelve si la posición mundial (x, z) cae en una celda de hueco del terreno. |
| `jint nativoTerrenoObtenerCapaDominante(JNIEnv *,jclass,jlong o,jfloat x,jfloat z)` | Implementación JNI de `Nativo.terrenoObtenerCapaDominante`: devuelve el índice de la capa de textura dominante del terreno en (x, z), o -1 si no hay datos. |
| `jboolean nativoSpriteFijarTextura(JNIEnv * env,jclass,jlong o,jstring ruta)` | Implementación JNI de `Nativo.spriteFijarTextura`: cambia la textura del `SpriteRenderer` a la ruta dada; devuelve `false` si la ruta es nula o falta el componente. |
| `jlongArray nativoObjetosPorEtiqueta(JNIEnv * env,jclass,jstring etiqueta)` | Implementación JNI de `Nativo.objetosPorEtiqueta`: devuelve un array `long[]` con los handles de todos los objetos con esa etiqueta (vacío si no hay o es nula). |
| `jlongArray nativoObjetosPorNombre(JNIEnv * env,jclass,jstring nombre)` | Implementación JNI de `Nativo.objetosPorNombre`: devuelve un array `long[]` con los handles de todos los objetos con ese nombre (vacío si no hay o es nulo). |
| `jfloat nativoDistanciaEntreObjetos(JNIEnv *,jclass,jlong a,jlong b)` | Implementación JNI de `Nativo.distanciaEntreObjetos`: devuelve la distancia euclídea 3D entre las posiciones globales de dos objetos. |
| `jstring nativoInterfazNativaListarWidgets(JNIEnv * env,jclass,jlong interfaz)` | Implementación JNI de `Nativo.interfazNativaListarWidgets`: devuelve los nombres de los elementos del `Canvas` separados por saltos de línea (vacío si no hay). |
| `jboolean nativoBotonMouseSostiene(JNIEnv *,jclass,jint boton)` | Implementación JNI de `Nativo.botonMouseSostiene`: devuelve si el botón del mouse (0 izquierdo, 1 derecho, 2 central) está sostenido. |
| `jboolean nativoBotonMousePresionado(JNIEnv *,jclass,jint boton)` | Implementación JNI de `Nativo.botonMousePresionado`: devuelve si el botón del mouse se presionó en este frame. |
| `jboolean nativoBotonMouseSoltado(JNIEnv *,jclass,jint boton)` | Implementación JNI de `Nativo.botonMouseSoltado`: devuelve si el botón del mouse se soltó en este frame. |
| `void nativoFijarCursorBloqueado(JNIEnv *,jclass,jboolean bloqueado)` | Implementación JNI de `Nativo.fijarCursorBloqueado`: bloquea u oculta el cursor para control en primera persona, o lo libera. |
| `jboolean nativoCursorBloqueado(JNIEnv *,jclass)` | Implementación JNI de `Nativo.cursorBloqueado`: devuelve si el cursor está bloqueado. |
| `jboolean nativoFijarCamaraActiva(JNIEnv *,jclass,jlong objetoCamara)` | Implementación JNI de `Nativo.fijarCamaraActiva`: cambia la cámara activa de la escena al objeto con `CameraComponent` dado; devuelve si se pudo. |
| `jboolean nativoAccionActiva(JNIEnv * env,jclass,jstring nombre)` | Implementación JNI de `Nativo.accionActiva`: devuelve si la acción de entrada nombrada está activa; `false` si el nombre es nulo. |
| `jboolean nativoAccionPresionada(JNIEnv * env,jclass,jstring nombre)` | Implementación JNI de `Nativo.accionPresionada`: devuelve si la acción de entrada nombrada se activó en este frame. |
| `jboolean nativoAccionSoltada(JNIEnv * env,jclass,jstring nombre)` | Implementación JNI de `Nativo.accionSoltada`: devuelve si la acción de entrada nombrada se soltó en este frame. |
| `jfloat nativoAccionValor(JNIEnv * env,jclass,jstring nombre)` | Implementación JNI de `Nativo.accionValor`: devuelve el valor analógico de la acción de entrada nombrada, o 0 si el nombre es nulo. |
| `jfloatArray nativoAccionEje2D(JNIEnv * env,jclass,jstring nombre)` | Implementación JNI de `Nativo.accionEje2D`: devuelve un array `float[2]` con los valores X e Y del eje 2D de la acción nombrada (0, 0 si el nombre es nulo). |
| `jboolean nativoAccionDefinir(JNIEnv * env,jclass,jstring nombre,jint tipo)` | Implementación JNI de `Nativo.accionDefinir`: define la acción de entrada nombrada con el tipo dado (0 digital, 1 eje 1D, 2 eje 2D); devuelve `false` si el nombre es nulo o la operación falla. |
| `jboolean nativoAccionAgregarBinding(JNIEnv * env,jclass,jstring nombre,jstring dispositivo,jstring codigo,jfloat escala,jint componente)` | Implementación JNI de `Nativo.accionAgregarBinding`: agrega a la acción un binding con dispositivo, código, escala y componente; devuelve `false` si el nombre o el código son nulos o la operación falla. |
| `jboolean nativoAccionReemplazarBindings(JNIEnv * env,jclass,jstring nombre,jstring dispositivo,jstring codigo)` | Implementación JNI de `Nativo.accionReemplazarBindings`: reemplaza los bindings de la acción por uno con el dispositivo y código dados; devuelve `false` si el nombre o el código son nulos o la operación falla. |
| `jstring nativoAccionUltimaTeclaPresionada(JNIEnv * env,jclass)` | Implementación JNI de `Nativo.accionUltimaTeclaPresionada`: devuelve el nombre de la última tecla o botón pulsado en el frame, o cadena vacía. |
| `jstring nativoAccionListarJson(JNIEnv * env,jclass)` | Implementación JNI de `Nativo.accionListarJson`: devuelve el mapa de acciones de entrada actual en JSON (`{}` si no hay). |
| `jboolean nativoAccionGuardarPerfil(JNIEnv * env,jclass,jstring rutaOpcional)` | Implementación JNI de `Nativo.accionGuardarPerfil`: guarda en disco los bindings personalizados del jugador en la ruta dada o, si es nula o vacía, en la ruta de perfil por defecto; devuelve si se guardó. |
| `jboolean nativoAccionRestablecer(JNIEnv *,jclass)` | Implementación JNI de `Nativo.accionRestablecer`: restablece los bindings a los valores por defecto del proyecto; devuelve si se pudo. |
| `jlong nativoInterfazGraficaDeObjeto(JNIEnv * env,jclass,jstring nombreObjeto)` | Implementación JNI de `Nativo.interfazGraficaDeObjeto`: devuelve el handle del componente `InterfazGrafica` del objeto nombrado, o 0. |
| `jboolean nativoInterfazCapaActiva(JNIEnv * env,jclass,jlong ig,jstring idCapa)` | Implementación JNI de `Nativo.interfazCapaActiva`: devuelve si la capa `idCapa` de la `InterfazGrafica` está activa; `false` si el id es nulo. |
| `jboolean nativoInterfazCapaEstablecerActiva(JNIEnv * env,jclass,jlong ig,jstring idCapa,jboolean activa)` | Implementación JNI de `Nativo.interfazCapaEstablecerActiva`: activa o desactiva la capa `idCapa` de la `InterfazGrafica`; devuelve `false` si el id es nulo o la capa no existe. |
| `jboolean nativoInterfazEstadoFijar(JNIEnv * env,jclass,jlong ig,jstring clave,jstring valorJson)` | Implementación JNI de `Nativo.interfazEstadoFijar`: fija el literal JSON `valorJson` en la clave `clave` del estado de la `InterfazGrafica`; devuelve `false` si algún argumento es nulo o la operación falla. |
| `jstring nativoInterfazEstadoLeer(JNIEnv * env,jclass,jlong ig,jstring clave)` | Implementación JNI de `Nativo.interfazEstadoLeer`: devuelve como texto JSON el valor de la clave en el estado de la `InterfazGrafica`, o cadena vacía. |
| `jboolean nativoInterfazCapaBotonPulsado(JNIEnv * env,jclass,jlong ig,jstring idCapa,jstring idWidget)` | Implementación JNI de `Nativo.interfazCapaBotonPulsado`: devuelve si el botón `idWidget` de la capa `idCapa` se pulsó en este frame. |
| `jboolean nativoInterfazCapaBotonSostiene(JNIEnv * env,jclass,jlong ig,jstring idCapa,jstring idWidget)` | Implementación JNI de `Nativo.interfazCapaBotonSostiene`: devuelve si el botón `idWidget` de la capa `idCapa` está sostenido. |
| `jboolean nativoInterfazCapaBotonSobre(JNIEnv * env,jclass,jlong ig,jstring idCapa,jstring idWidget)` | Implementación JNI de `Nativo.interfazCapaBotonSobre`: devuelve si el puntero está sobre el botón `idWidget` de la capa `idCapa`. |
| `jboolean nativoCargarEscena(JNIEnv * env,jclass,jstring nombre)` | Implementación JNI de `Nativo.cargarEscena`: pide pasar a la escena con ese nombre o id al terminar el frame; devuelve `false` si es nulo o no existe. |
| `jstring nativoEscenaActual(JNIEnv * env,jclass)` | Implementación JNI de `Nativo.escenaActual`: devuelve el nombre de la escena abierta, o cadena vacía. |
| `jint nativoCantidadEscenas(JNIEnv *,jclass)` | Implementación JNI de `Nativo.cantidadEscenas`: devuelve la cantidad de escenas del proyecto. |
| `jstring nativoNombreEscena(JNIEnv * env,jclass,jint indice)` | Implementación JNI de `Nativo.nombreEscena`: devuelve el nombre de la escena en la posición dada, o cadena vacía si está fuera de rango. |
| `jfloat nativoLuzAmbiente(JNIEnv *,jclass,jint canal)` | Implementación JNI de `Nativo.luzAmbiente`: devuelve el canal (0 R, 1 G, 2 B) del color de luz ambiente. |
| `void nativoFijarLuzAmbiente(JNIEnv *,jclass,jfloat r,jfloat g,jfloat b)` | Implementación JNI de `Nativo.fijarLuzAmbiente`: asigna el color de luz ambiente de la escena. |
| `jboolean nativoNieblaActiva(JNIEnv *,jclass)` | Implementación JNI de `Nativo.nieblaActiva`: devuelve si la niebla está activa. |
| `void nativoFijarNieblaActiva(JNIEnv *,jclass,jboolean activa)` | Implementación JNI de `Nativo.fijarNieblaActiva`: activa o desactiva la niebla. |
| `jfloat nativoColorNiebla(JNIEnv *,jclass,jint canal)` | Implementación JNI de `Nativo.colorNiebla`: devuelve el canal (0 R, 1 G, 2 B) del color de la niebla. |
| `void nativoFijarColorNiebla(JNIEnv *,jclass,jfloat r,jfloat g,jfloat b)` | Implementación JNI de `Nativo.fijarColorNiebla`: asigna el color de la niebla. |
| `jfloat nativoNieblaInicio(JNIEnv *,jclass)` | Implementación JNI de `Nativo.nieblaInicio`: devuelve la distancia a la cámara donde empieza la niebla. |
| `jfloat nativoNieblaFin(JNIEnv *,jclass)` | Implementación JNI de `Nativo.nieblaFin`: devuelve la distancia a la cámara donde la niebla cubre la escena por completo. |
| `void nativoFijarDistanciaNiebla(JNIEnv *,jclass,jfloat inicio,jfloat fin)` | Implementación JNI de `Nativo.fijarDistanciaNiebla`: asigna las distancias de inicio y fin de la niebla. |
| `jint nativoTareaEnSegundoPlano(JNIEnv *,jclass,jobject trabajo,jobject alTerminar)` | Implementación JNI de `Nativo.tareaEnSegundoPlano`: encola el `Runnable` `trabajo` en un hilo de fondo y, si se da, `alTerminar` en el hilo principal al finalizar; las referencias Java se retienen hasta que la tarea termina. Devuelve el id de la tarea, o 0 si `trabajo` es nulo. |
| `jint nativoTareaEnHiloPrincipal(JNIEnv *,jclass,jobject funcion)` | Implementación JNI de `Nativo.tareaEnHiloPrincipal`: encola el `Runnable` para ejecutarse en el hilo principal; devuelve el id de la tarea, o 0 si es nulo. |
| `jint nativoTareaDespues(JNIEnv *,jclass,jfloat segundos,jobject funcion)` | Implementación JNI de `Nativo.tareaDespues`: programa el `Runnable` para ejecutarse en el hilo principal tras `segundos`; devuelve el id de la tarea, o 0 si es nulo. |
| `jboolean nativoTareaCancelar(JNIEnv *,jclass,jint id)` | Implementación JNI de `Nativo.tareaCancelar`: cancela la tarea con ese id; devuelve si existía. |
| `jboolean nativoTareaCancelada(JNIEnv *,jclass)` | Implementación JNI de `Nativo.tareaCancelada`: devuelve si la tarea que se está ejecutando en el hilo actual fue cancelada. |
| `jboolean nativoEsHiloPrincipal(JNIEnv *,jclass)` | Implementación JNI de `Nativo.esHiloPrincipal`: devuelve si el hilo actual es el principal (o `true` si el hilo principal todavía no se registró). |
| `jboolean nativoRedIniciarServidor(JNIEnv *,jclass,jint puerto,jint maxJugadores,jstring clave,jint idJuego,jstring ipEscucha,jboolean jugadorLocal)` | Implementación JNI de `Nativo.redIniciarServidor`: inicia un servidor de red con puerto, máximo de jugadores, clave, id de juego, IP de escucha y jugador local opcional; devuelve `false` si no hay servicios o falla. |
| `jboolean nativoRedConectar(JNIEnv *,jclass,jstring direccion,jint puerto,jstring clave,jstring datosEntrada,jint idJuego)` | Implementación JNI de `Nativo.redConectar`: inicia la conexión a un servidor con dirección, puerto, clave, datos de entrada e id de juego; el resultado llega por avisos. Devuelve `false` si la dirección es nula o no se pudo iniciar. |
| `void nativoRedDesconectar(JNIEnv *,jclass)` | Implementación JNI de `Nativo.redDesconectar`: cierra la conexión o el servidor de red. |
| `jboolean nativoRedExpulsar(JNIEnv *,jclass,jint jugador)` | Implementación JNI de `Nativo.redExpulsar`: expulsa al jugador indicado (solo en el servidor); devuelve si se pudo. |
| `jint nativoRedEstado(JNIEnv *,jclass)` | Implementación JNI de `Nativo.redEstado`: devuelve el estado de red: 0 desconectado, 1 servidor, 2 conectando, 3 conectado. |
| `jint nativoRedMiId(JNIEnv *,jclass)` | Implementación JNI de `Nativo.redMiId`: devuelve el id de jugador propio (0 servidor, 1 a 16 cliente), o -1 si está desconectado. |
| `jintArray nativoRedJugadores(JNIEnv *,jclass)` | Implementación JNI de `Nativo.redJugadores`: devuelve un array `int[]` con los ids de los jugadores conectados. |
| `jfloat nativoRedPing(JNIEnv *,jclass,jint jugador)` | Implementación JNI de `Nativo.redPing`: devuelve el tiempo de ida y vuelta en milisegundos con el jugador, o -1 si no se conoce. |
| `jfloat nativoRedPerdida(JNIEnv *,jclass,jint jugador)` | Implementación JNI de `Nativo.redPerdida`: devuelve la fracción de paquetes perdidos con el jugador (0 a 1). |
| `jint nativoRedUltimoMotivo(JNIEnv *,jclass)` | Implementación JNI de `Nativo.redUltimoMotivo`: devuelve el código del motivo de la última desconexión o falla (0 ninguno). |
| `jboolean nativoRedEnviar(JNIEnv *,jclass,jint destino,jstring tipo,jbyteArray datos,jint canal)` | Implementación JNI de `Nativo.redEnviar`: envía al destino un mensaje del tipo dado con los bytes de `datos` por el canal indicado (0 no confiable, 1 confiable, 2 en orden); devuelve `false` si el tipo es nulo o falla. |
| `jint nativoRedSuscribir(JNIEnv *,jclass,jint aviso,jstring tipo,jobject oyente)` | Implementación JNI de `Nativo.redSuscribir`: registra el oyente Java para el aviso de red y tipo de mensaje dados, reteniéndolo con una referencia global hasta darlo de baja; devuelve el id de suscripción, o 0 si falla. |
| `jboolean nativoRedDesuscribir(JNIEnv *,jclass,jint id)` | Implementación JNI de `Nativo.redDesuscribir`: da de baja la suscripción de red con ese id; devuelve si existía. |
| `jboolean nativoCargarEscenaIndice(JNIEnv *,jclass,jint indice)` | Implementación JNI de `Nativo.cargarEscenaIndice`: pide pasar a la escena en la posición dada de la lista del proyecto; devuelve `false` si no existe o ya hubo un pedido en el frame. |
| `jboolean nativoRecargarEscena(JNIEnv *,jclass)` | Implementación JNI de `Nativo.recargarEscena`: vuelve a cargar la escena abierta desde el principio; devuelve si se pudo pedir. |
| `jstring nativoEscenaActualId(JNIEnv *,jclass)` | Implementación JNI de `Nativo.escenaActualId`: devuelve el id de la escena abierta, o cadena vacía. |
| `jint nativoEscenaActualIndice(JNIEnv *,jclass)` | Implementación JNI de `Nativo.escenaActualIndice`: devuelve la posición de la escena abierta en la lista del proyecto, o -1. |
| `jboolean nativoExisteEscena(JNIEnv *,jclass,jstring nombreOId)` | Implementación JNI de `Nativo.existeEscena`: devuelve si existe una escena con ese nombre o id. |
| `jint nativoEscenaSuscribir(JNIEnv *,jclass,jint aviso,jobject oyente)` | Implementación JNI de `Nativo.escenaSuscribir`: registra el oyente Java para el aviso de cambio de escena dado, reteniéndolo con una referencia global; devuelve el id de suscripción, o 0 si falla. |
| `jboolean nativoEscenaDesuscribir(JNIEnv *,jclass,jint id)` | Implementación JNI de `Nativo.escenaDesuscribir`: da de baja la suscripción de escena con ese id; devuelve si existía. |
| `jboolean nativoRedCambiarEscenaParaTodos(JNIEnv *,jclass,jstring nombre)` | Implementación JNI de `Nativo.redCambiarEscenaParaTodos`: desde el servidor, cambia la escena de todos los jugadores; devuelve `false` si no es servidor, la escena no existe o hay un cambio en curso. |
| `jboolean nativoPartidaFijarNumero(JNIEnv *,jclass,jstring clave,jdouble valor)` | Implementación JNI de `Nativo.partidaFijarNumero`: guarda un número en los datos de partida bajo la clave; devuelve `false` si la clave es nula o falla. |
| `jboolean nativoPartidaFijarTexto(JNIEnv *,jclass,jstring clave,jstring valor)` | Implementación JNI de `Nativo.partidaFijarTexto`: guarda un texto en los datos de partida bajo la clave; devuelve `false` si algún argumento es nulo o falla. |
| `jboolean nativoPartidaFijarLogico(JNIEnv *,jclass,jstring clave,jboolean valor)` | Implementación JNI de `Nativo.partidaFijarLogico`: guarda un valor lógico en los datos de partida bajo la clave; devuelve `false` si la clave es nula o falla. |
| `jboolean nativoPartidaFijarJson(JNIEnv *,jclass,jstring clave,jstring json)` | Implementación JNI de `Nativo.partidaFijarJson`: guarda un valor JSON (lista u objeto) en los datos de partida bajo la clave; devuelve `false` si algún argumento es nulo o el JSON no es válido. |
| `jint nativoPartidaTipo(JNIEnv *,jclass,jstring clave)` | Implementación JNI de `Nativo.partidaTipo`: devuelve el tipo del dato de partida: 0 no existe, 1 número, 2 texto, 3 lógico, 4 JSON. |
| `jdouble nativoPartidaNumero(JNIEnv *,jclass,jstring clave,jdouble porDefecto)` | Implementación JNI de `Nativo.partidaNumero`: devuelve el número guardado bajo la clave, o `porDefecto` si no existe o es de otro tipo. |
| `jstring nativoPartidaTexto(JNIEnv *,jclass,jstring clave)` | Implementación JNI de `Nativo.partidaTexto`: devuelve el texto guardado bajo la clave, o `null` si no existe o es de otro tipo. |
| `jboolean nativoPartidaLogico(JNIEnv *,jclass,jstring clave,jboolean porDefecto)` | Implementación JNI de `Nativo.partidaLogico`: devuelve el valor lógico guardado bajo la clave, o `porDefecto` si no existe o es de otro tipo. |
| `jstring nativoPartidaJson(JNIEnv *,jclass,jstring clave)` | Implementación JNI de `Nativo.partidaJson`: devuelve como texto el JSON guardado bajo la clave, o `null` si no existe o es de otro tipo. |
| `jboolean nativoPartidaBorrar(JNIEnv *,jclass,jstring clave)` | Implementación JNI de `Nativo.partidaBorrar`: borra la clave de los datos de partida; devuelve si existía. |
| `void nativoPartidaLimpiar(JNIEnv *,jclass)` | Implementación JNI de `Nativo.partidaLimpiar`: borra todos los datos de partida. |
| `jint nativoPartidaCantidad(JNIEnv *,jclass)` | Implementación JNI de `Nativo.partidaCantidad`: devuelve la cantidad de claves de los datos de partida. |
| `jstring nativoPartidaClave(JNIEnv *,jclass,jint indice)` | Implementación JNI de `Nativo.partidaClave`: devuelve la clave en la posición dada en orden alfabético, o `null` si está fuera de rango. |
| `jboolean nativoPartidaGuardar(JNIEnv *,jclass,jstring ruta)` | Implementación JNI de `Nativo.partidaGuardar`: escribe todos los datos de partida en un archivo JSON relativo a la carpeta de trabajo del juego; devuelve si se guardó. |
| `jboolean nativoPartidaCargar(JNIEnv *,jclass,jstring ruta)` | Implementación JNI de `Nativo.partidaCargar`: reemplaza los datos de partida con los del archivo JSON indicado; si falla no cambia nada y devuelve `false`. |
| `jboolean nativoLlevarObjetoAEscena(JNIEnv *,jclass,jlong objeto)` | Implementación JNI de `Nativo.llevarObjetoAEscena`: marca el objeto y sus hijos para trasladarlos a la escena destino en el próximo cambio de escena; devuelve `false` si el handle es 0 o la tabla de servicios no ofrece la función. |
| `jboolean nativoMantenerObjetoEntreEscenas(JNIEnv *,jclass,jlong objeto,jboolean mantener)` | Implementación JNI de `Nativo.mantenerObjetoEntreEscenas`: marca o desmarca el objeto como persistente entre cambios de escena; devuelve `false` si el handle es 0 o la tabla de servicios no ofrece la función. |
| `jboolean nativoEsObjetoPersistente(JNIEnv *,jclass,jlong objeto)` | Implementación JNI de `Nativo.esObjetoPersistente`: devuelve si el objeto está marcado como persistente entre escenas. |
| `jlong nativoEventoSuscribir(JNIEnv * env,jclass,jstring nombreEvento,jlong filtroObjeto,jstring etiquetaA,jstring etiquetaB,jstring claveUnica,jobject oyente)` | Implementación JNI de `Nativo.eventoSuscribir`: registra el oyente Java para el evento nombrado con filtros opcionales por objeto, dos etiquetas y clave única, reteniéndolo con una referencia global; devuelve el id de suscripción, o 0 si el nombre o el oyente son nulos o falla. |
| `jboolean nativoEventoDesuscribir(JNIEnv *,jclass,jlong id)` | Implementación JNI de `Nativo.eventoDesuscribir`: da de baja la suscripción de evento con ese id; devuelve si existía. |
| `jboolean nativoEventoPublicar(JNIEnv * env,jclass,jstring nombre,jstring datos,jlong emisor)` | Implementación JNI de `Nativo.eventoPublicar`: publica el evento nombrado con su texto de datos y el objeto emisor; devuelve `false` si el nombre es nulo o falla. |
| `jboolean nativoEventoEsDelMotor(JNIEnv * env,jclass,jstring nombre)` | Implementación JNI de `Nativo.eventoEsDelMotor`: devuelve si el nombre corresponde a un evento propio del motor. |
| `jint nativoEventoCantidadSuscriptores(JNIEnv * env,jclass,jstring nombre)` | Implementación JNI de `Nativo.eventoCantidadSuscriptores`: devuelve la cantidad de suscriptores del evento nombrado. |
| `jboolean nativoObjetoValido(JNIEnv *,jclass,jlong objeto)` | Implementación JNI de `Nativo.objetoValido`: devuelve si el handle corresponde a un objeto vivo en la escena actual. |
| `jboolean nativoReproducirMusicaBucle(JNIEnv * env,jclass,jstring ruta,jfloat volumen,jfloat fundido,jboolean bucle)` | Implementación JNI de `Nativo.reproducirMusicaBucle`: reproduce la pista con volumen, fundido y bucle; devuelve `false` si algún argumento requerido es nulo o la tabla de servicios no ofrece la función. |
| `jstring nativoMusicaActual(JNIEnv * env,jclass)` | Implementación JNI de `Nativo.musicaActual`: devuelve la ruta de la pista de música actual, o cadena vacía. |
| `jboolean nativoMusicaSonando(JNIEnv *,jclass)` | Implementación JNI de `Nativo.musicaSonando`: devuelve si hay música sonando. |
| `jboolean nativoFijarEfectoPantalla(JNIEnv *,jclass,jstring,jfloat,jfloat)` | Implementación JNI de `Nativo.fijarEfectoPantalla`: enciende, funde o apaga el efecto de pantalla (ruta de un fragment del proyecto) hasta la intensidad dada en `segundos`; devuelve `false` si algún argumento requerido es nulo o la tabla de servicios no ofrece la función. |
| `jfloat nativoEfectoPantalla(JNIEnv *,jclass,jstring)` | Implementación JNI de `Nativo.efectoPantalla`: devuelve la intensidad actual del efecto de pantalla (0 si está apagado o no disponible). |
| `jfloat nativoRaycastCapas(JNIEnv *,jclass,jfloat,jfloat,jfloat,jfloat,jfloat,jfloat,jfloat,jint)` | Implementación JNI de `Nativo.raycastCapas`: lanza un rayo desde el origen en la dirección y alcance dados contra los cuerpos de las capas de `mascara`; devuelve la distancia al impacto, o -1 si no toca nada o la función no está disponible. |
| `jint nativoMascaraDeCapa(JNIEnv *,jclass,jstring)` | Implementación JNI de `Nativo.mascaraDeCapa`: devuelve el bit de máscara de la capa física nombrada, o 0 si no existe. |
| `jboolean nativoCuerpoDormido(JNIEnv *,jclass,jlong)` | Implementación JNI de `Nativo.cuerpoDormido`: devuelve si el cuerpo rígido del objeto está dormido. |
| `jboolean nativoDespertarCuerpo(JNIEnv *,jclass,jlong)` | Implementación JNI de `Nativo.despertarCuerpo`: despierta el cuerpo rígido del objeto; devuelve `false` si algún argumento requerido es nulo o la tabla de servicios no ofrece la función. |
| `jstring nativoCalidadPerfil(JNIEnv *,jclass)` | Implementación JNI de `Nativo.calidadPerfil`: devuelve el perfil de calidad vigente (`bajo`, `medio`, `alto` o `personalizado`). |
| `jboolean nativoCalidadFijarPerfil(JNIEnv *,jclass,jstring)` | Implementación JNI de `Nativo.calidadFijarPerfil`: aplica un perfil de calidad durante la partida, sin guardarlo en el proyecto; devuelve `false` si algún argumento requerido es nulo o la tabla de servicios no ofrece la función. |
| `jboolean nativoFijarParametroEfectoPantalla(JNIEnv *,jclass,jstring,jint,jfloat)` | Implementación JNI de `Nativo.fijarParametroEfectoPantalla`: asigna uno de los cuatro parámetros (índice 0 a 3) del efecto de pantalla; devuelve `false` si algún argumento requerido es nulo o la tabla de servicios no ofrece la función. |
| `void nativoQuitarEfectosPantalla(JNIEnv *,jclass)` | Implementación JNI de `Nativo.quitarEfectosPantalla`: apaga todos los efectos de pantalla. |
| `jlong nativoObjetoActivoPorNombre(JNIEnv * env,jclass,jstring nombre)` | Implementación JNI de `Nativo.objetoActivoPorNombre`: devuelve el handle del primer objeto activo con ese nombre, o 0. |
| `jboolean nativoMantenerObjetoUnicoEntreEscenas(JNIEnv * env,jclass,jlong objeto,jstring clave)` | Implementación JNI de `Nativo.mantenerObjetoUnicoEntreEscenas`: mantiene el objeto entre escenas como instancia única identificada por `clave`; devuelve `false` si algún argumento requerido es nulo o la tabla de servicios no ofrece la función. |
| `jstring nativoDirectorioGuardado(JNIEnv * env,jclass)` | Implementación JNI de `Nativo.directorioGuardado`: devuelve la carpeta de guardado del usuario, o cadena vacía. |
| `jboolean nativoPartidaGuardarEnUsuario(JNIEnv * env,jclass,jstring nombreArchivoRelativo)` | Implementación JNI de `Nativo.partidaGuardarEnUsuario`: guarda los datos de partida en un archivo relativo a la carpeta de guardado del usuario; devuelve `false` si algún argumento requerido es nulo o la tabla de servicios no ofrece la función. |
| `jboolean nativoPartidaCargarDeUsuario(JNIEnv * env,jclass,jstring nombreArchivoRelativo)` | Implementación JNI de `Nativo.partidaCargarDeUsuario`: carga los datos de partida desde un archivo de la carpeta de guardado del usuario; devuelve `false` si algún argumento requerido es nulo o la tabla de servicios no ofrece la función. |
| `jint nativoPartidaGuardarEnUsuarioAsincrono(JNIEnv * env,jclass,jstring nombreArchivoRelativo,jobject alTerminar)` | Implementación JNI de `Nativo.partidaGuardarEnUsuarioAsincrono`: guarda los datos de partida en la carpeta del usuario en segundo plano y, si se da, invoca el oyente Java al terminar; devuelve el id de la operación, o 0 si no se pudo iniciar. |
| `jboolean nativoInterfazNativaAlgunBotonSostenido(JNIEnv *,jclass,jlong interfaz)` | Implementación JNI de `Nativo.interfazNativaAlgunBotonSostenido`: devuelve si algún botón del `Canvas` está sostenido. |
| `jboolean nativoInterfazCapaAlgunBotonSostenido(JNIEnv * env,jclass,jlong ig,jstring idCapa)` | Implementación JNI de `Nativo.interfazCapaAlgunBotonSostenido`: devuelve si algún botón de la capa `idCapa` de la `InterfazGrafica` está sostenido. |
| `jboolean nativoMantenerObjetoUnicoEntreEscenasOpciones(JNIEnv * env,jclass,jlong objeto,jstring clave,jboolean reemplazarCopiasPorNombre)` | Implementación JNI de `Nativo.mantenerObjetoUnicoEntreEscenasOpciones`: igual que `mantenerObjetoUnicoEntreEscenas`, con la opción de reemplazar las copias con el mismo nombre; sin soporte para esa opción en la tabla de servicios, solo funciona con `false`. |
| `jboolean nativoPartidaGuardarEnUsuarioPorPrefijo(JNIEnv * env,jclass,jstring nombreArchivoRelativo,jstring prefijo)` | Implementación JNI de `Nativo.partidaGuardarEnUsuarioPorPrefijo`: guarda en la carpeta del usuario solo los datos de partida cuyas claves empiezan con `prefijo`; devuelve `false` si algún argumento requerido es nulo o la tabla de servicios no ofrece la función. |
| `jint nativoPartidaGuardarEnUsuarioPorPrefijoAsincrono(JNIEnv * env,jclass,jstring nombreArchivoRelativo,jstring prefijo,jobject alTerminar)` | Implementación JNI de `Nativo.partidaGuardarEnUsuarioPorPrefijoAsincrono`: como `partidaGuardarEnUsuarioPorPrefijo`, en segundo plano y con oyente Java opcional al terminar; devuelve el id de la operación, o 0 si no se pudo iniciar. |
| `jboolean nativoPartidaCargarDeUsuarioOpciones(JNIEnv * env,jclass,jstring nombreArchivoRelativo,jboolean mezclar)` | Implementación JNI de `Nativo.partidaCargarDeUsuarioOpciones`: carga los datos de partida desde la carpeta del usuario reemplazándolos o, con `mezclar`, combinándolos con los actuales; devuelve `false` si algún argumento requerido es nulo o la tabla de servicios no ofrece la función. |
| `jlong nativoPartidaSuscribirCambio(JNIEnv * env,jclass,jstring claveOPrefijo,jboolean esPrefijo,jobject oyente)` | Implementación JNI de `Nativo.partidaSuscribirCambio`: registra un oyente Java que se invoca cuando cambia la clave dada o cualquier clave con ese prefijo; devuelve el id de suscripción, o 0 si falla. |
| `jboolean nativoPartidaDesuscribirCambio(JNIEnv *,jclass,jlong id)` | Implementación JNI de `Nativo.partidaDesuscribirCambio`: da de baja la suscripción a cambios de datos de partida; devuelve `false` si el id no es positivo o no existía. |
| `bool registrarNativos(const std::string & clasesDir,std::string & error)` | Registra con `RegisterNatives` todas las funciones nativas de la clase Java `Nativo`. Devuelve `false` con el mensaje en `error` si la clase no está en la classpath o el registro falla. |
| `bool asegurarSdkJavaCompilado(std::string & clasesDirOut,std::string & sdkDirOut,std::string & error)` | Escribe los fuentes del SDK Java embebido en la caché de la versión de runtime actual (vaciando las clases si la versión cambió) y los compila con `javac` si falta alguna clase. Devuelve las carpetas de clases y de fuentes; devuelve `false` con el mensaje en `error` si no hay `javac` o la compilación falla. |
| `bool cargarClaseJvmEnComportamiento(const std::string & clasesDir,const std::string & nombreClase,const std::string & fuente,const std::string & mtimeFuente,const char * lenguaje,bool incluirPrivadosKotlin,ComportamientoCargado & salida,std::string & error)` | Arranca la JVM si hace falta, registra los nativos, carga la clase con un cargador propio (en caché por carpeta, clase y fecha del fuente), resuelve sus callbacks, la instancia y refleja sus campos serializables en `salida`. Devuelve `false` con el mensaje en `error` si algún paso falla o faltan los métodos obligatorios. |

### [`Behaviour/Backends/BackendJavaNativosEscenas.cpp`](../../FunshiEngineGL/src/Behaviour/Backends/BackendJavaNativosEscenas.cpp)

#### Funciones libres e internas

| Función | Descripción |
|---|---|
| `const MotorScript::ScriptServices * srv()` | Devuelve la tabla de servicios de scripts si ofrece al menos la versión 22, o `nullptr`. |
| `JNIEnv * envPrincipal()` | Devuelve el `JNIEnv` del hilo actual si ya está adjunto a la JVM, o `nullptr`. |
| `std::u16string aUtf16(const char * s)` | Convierte una cadena UTF-8 a UTF-16, reemplazando las secuencias inválidas por U+FFFD. |
| `jstring nuevaCadena(JNIEnv * env,const char * s)` | Crea una cadena Java a partir de texto UTF-8 convertido a UTF-16, admitiendo caracteres fuera del plano básico. |
| `std::string leerTexto(JNIEnv * env,jstring s)` | Devuelve el contenido de la cadena Java como UTF-8, combinando pares sustitutos y reemplazando los sueltos por U+FFFD; devuelve vacía si `env` o `s` son nulos. |
| `jstring textoONulo(JNIEnv * env,const char * s)` | Devuelve una cadena Java con `s`, o `null` si `s` es nulo. |
| `void llamarOyenteEscena(void * datos,const MotorScript::AvisoEscenaScript * a)` | Invoca `aviso(String, String)` del oyente Java con la escena y la otra escena del aviso; si el oyente lanza una excepción la describe en `std::cerr` y la limpia. |
| `void soltarOyenteEscena(void * datos)` | Libera la referencia global JNI del oyente de escena. |
| `jboolean jb(bool v)` | Convierte un `bool` en `JNI_TRUE` o `JNI_FALSE`. |
| `void llamarAlGuardarJava(void * datos,bool ok)` | Invoca `listo(boolean)` del callback Java con el resultado del guardado; si lanza una excepción la describe en `std::cerr` y la limpia. |
| `void soltarAlGuardarJava(void * datos)` | Libera la referencia global JNI del callback Java de guardado o de cambio de datos. |
| `void llamarAlCambiarDatoJava(void * datos,const char * clave)` | Invoca `cambio(String)` del oyente Java con la clave de datos de partida que cambió; si lanza una excepción la describe en `std::cerr` y la limpia. |

### [`Behaviour/Backends/BackendJavaNativosEventos.cpp`](../../FunshiEngineGL/src/Behaviour/Backends/BackendJavaNativosEventos.cpp)

#### Funciones libres e internas

| Función | Descripción |
|---|---|
| `const MotorScript::ScriptServices * srv()` | Devuelve la tabla `ScriptServices` del motor si existe y su versión es 24 o mayor; si no, `nullptr`. |
| `JNIEnv * envPrincipal()` | Devuelve el `JNIEnv` del hilo actual si la JVM está creada y el hilo está adjunto a ella; si no, devuelve `nullptr`. |
| `std::u16string aUtf16(const char * s)` | Convierte una cadena UTF-8 terminada en nulo a UTF-16, con pares sustitutos para los puntos fuera del plano básico; las secuencias inválidas se reemplazan por U+FFFD. Con `nullptr` devuelve una cadena vacía. |
| `jstring nuevaCadena(JNIEnv * env,const char * s)` | Crea un `jstring` de Java a partir de una cadena UTF-8, convirtiéndola antes a UTF-16 con `aUtf16`. |
| `std::string leerTexto(JNIEnv * env,jstring s)` | Convierte un `jstring` de Java (UTF-16) a `std::string` en UTF-8, uniendo los pares sustitutos y reemplazando los sustitutos sueltos por U+FFFD. Devuelve una cadena vacía si `env` o `s` son nulos. |
| `jlong aHandle(const void * ptr)` | Convierte un puntero del motor en el handle `long` que recibe Java. |
| `void llamarOyenteEvento(void * datos,const MotorScript::EventoScriptC * ev)` | Invoca `aviso` del oyente Java con todos los datos del evento: nombre, origen, datos, emisor y, para colisiones, objetos, colliders, IDs, nombres, etiquetas, punto, normal, impulso y si es sensor. Usa un marco local JNI y describe y limpia cualquier excepción. |
| `void soltarOyenteEvento(void * datos)` | Libera la referencia global JNI del oyente de eventos. |
| `jboolean jb(bool v)` | Convierte un `bool` de C++ a `jboolean` (`JNI_TRUE` o `JNI_FALSE`). |

### [`Behaviour/Backends/BackendJavaNativosRed.cpp`](../../FunshiEngineGL/src/Behaviour/Backends/BackendJavaNativosRed.cpp)

#### Funciones libres e internas

| Función | Descripción |
|---|---|
| `const MotorScript::ScriptServices * srv()` | Devuelve la tabla `ScriptServices` del motor si existe y su versión es 21 o mayor; si no, `nullptr`. |
| `JNIEnv * envPrincipal()` | Devuelve el `JNIEnv` del hilo actual si la JVM está creada y el hilo está adjunto a ella; si no, devuelve `nullptr`. |
| `std::string cadena(JNIEnv * env,jstring s)` | Devuelve el contenido UTF-8 de la cadena Java, o vacía si es nula. |
| `void llamarOyente(void * datos,MotorScript::AvisoRedScript * a)` | Invoca `aviso(int, int, byte[], String)` del oyente Java con el jugador, el motivo, los bytes del mensaje (solo en avisos de mensaje) y el texto; en el aviso de solicitud de entrada guarda en el aviso si el oyente la acepta. Describe y limpia cualquier excepción. |
| `void soltarOyente(void * datos)` | Libera la referencia global JNI del oyente de red. |

### [`Behaviour/Backends/BackendJavaNativosTareas.cpp`](../../FunshiEngineGL/src/Behaviour/Backends/BackendJavaNativosTareas.cpp)

#### `struct (anónimo)::RunnablesTarea`

Par de referencias globales JNI a los `Runnable` de una tarea: el trabajo principal y el que se ejecuta al terminar.

#### Funciones libres e internas

| Función | Descripción |
|---|---|
| `JNIEnv * envDeEsteHilo()` | Devuelve el `JNIEnv` del hilo actual, adjuntándolo a la JVM como hilo daemon si no lo estaba; devuelve `nullptr` si no hay JVM o falla. |
| `void correr(jobject runnable)` | Invoca `run()` del `Runnable` Java en el hilo actual; si lanza una excepción la describe en `std::cerr` y la limpia. |
| `std::shared_ptr<RunnablesTarea> guardar(JNIEnv * env,jobject a,jobject b)` | Crea un `RunnablesTarea` compartido con referencias globales a los `Runnable` no nulos. |
| `TareasScript::Funcion liberador(std::shared_ptr<RunnablesTarea> r)` | Devuelve una función que libera las referencias globales del `RunnablesTarea` desde el hilo en que se ejecuta. |

### [`Behaviour/Backends/BackendKotlin.h`](../../FunshiEngineGL/src/Behaviour/Backends/BackendKotlin.h)

#### `class BackendKotlin`

Backend de scripts Kotlin: compila el `.kt` con `kotlinc` contra el SDK Java y el SDK Kotlin embebidos y delega en un `BackendJava` interno la carga en la JVM, los callbacks y la reflexión de campos (incluidos los privados de Kotlin).

| Función | Descripción |
|---|---|
| `const char * lenguaje() const override` | Devuelve `kotlin`. |
| `bool compilarYCargar(const std::string & fuente,const std::string & nombreClase,ComportamientoCargado & salida,std::string & error) override` | Usa la clase precompilada del manifiesto si existe; si no, asegura los SDK compilados, recompila el fuente con `kotlinc` cuando falta la clase compilada o su fecha es anterior a la del fuente y carga la clase en la JVM. Devuelve `false` con el mensaje en `error` si falta el fuente o `kotlinc`, si la compilación falla o si la carga falla. |
| `void descargar(ComportamientoCargado & comportamiento) override` | Delega en `BackendJava::descargar` sin objeto dueño. |
| `void descargar(ComportamientoCargado & comportamiento,GameObject * owner) override` | Delega en `BackendJava::descargar`, que invoca `detener` si hay dueño y libera la instancia. |
| `void llamarInicio(ComportamientoCargado & comportamiento,GameObject * owner) override` | Delega en `BackendJava::llamarInicio`. |
| `void llamarActivar(ComportamientoCargado & comportamiento,GameObject * owner) override` | Delega en `BackendJava::llamarActivar`. |
| `void llamarDesactivar(ComportamientoCargado & comportamiento,GameObject * owner) override` | Delega en `BackendJava::llamarDesactivar`. |
| `void llamarActualizar(ComportamientoCargado & comportamiento,GameObject * owner,float deltaTime) override` | Delega en `BackendJava::llamarActualizar`. |
| `void llamarDetener(ComportamientoCargado & comportamiento,GameObject * owner) override` | Delega en `BackendJava::llamarDetener`. |
| `void llamarContacto(ComportamientoCargado & comportamiento,GameObject * owner,Collider * propio,Collider * otro,TipoContacto tipo) override` | Delega en `BackendJava::llamarContacto`. |
| `void inyectar(ComportamientoCargado & comportamiento,const std::vector<ReflejoScripts::ValorCampo> & valores) override` | Delega en `BackendJava::inyectar`. |
| `std::vector<ReflejoScripts::ValorCampo> extraer(ComportamientoCargado & comportamiento) override` | Delega en `BackendJava::extraer`. |
| `static std::string kotlincRuta()` | Devuelve la ruta de `kotlinc` detectada por `ResolucionKotlin` a partir del directorio del ejecutable. |
| `static std::string kotlinStdlibRuta()` | Devuelve la ruta de `kotlin-stdlib.jar` detectada por `ResolucionKotlin`. |
| `static bool disponible()` | Devuelve si la ruta de `kotlinc` detectada corresponde a un compilador ejecutable. |
| `static bool asegurarSdkKotlinCompilado(std::string & clasesDirOut,std::string & error)` | Asegura el SDK Java compilado, escribe `FunshiSdk.kt` en la carpeta del SDK y lo compila con `kotlinc` si faltan sus clases o están desactualizadas. Devuelve la carpeta de clases en `clasesDirOut`, o `false` con el mensaje en `error`. |

### [`Behaviour/Backends/BackendKotlin.cpp`](../../FunshiEngineGL/src/Behaviour/Backends/BackendKotlin.cpp)

#### Funciones libres e internas

| Función | Descripción |
|---|---|
| `std::string leerTextoArchivo(const std::string & ruta)` | Devuelve el contenido completo del archivo, o una cadena vacía si no se puede abrir. |
| `void escribirArchivoSiCambia(const std::string & ruta,const std::string & contenido)` | Escribe `contenido` en `ruta`, creando las carpetas necesarias, solo si el archivo no existe o su contenido es distinto. |
| `std::string mtimeArchivo(const std::string & ruta)` | Devuelve como texto la fecha de última modificación del archivo, o una cadena vacía si no se puede leer. |

### [`Behaviour/Backends/BackendRust.h`](../../FunshiEngineGL/src/Behaviour/Backends/BackendRust.h)

#### `class BackendRust`

Backend de scripts Rust: compila el `.rs` con `rustc` a una biblioteca dinámica `cdylib` enlazada con el SDK `funshi_sdk` embebido, la carga y usa las funciones `funshi_rs_*` exportadas para crear la instancia, invocar sus callbacks y leer e inyectar campos serializables mediante JSON.

| Función | Descripción |
|---|---|
| `const char * lenguaje() const override` | Devuelve `rust`. |
| `bool compilarYCargar(const std::string & fuente,const std::string & nombreClase,ComportamientoCargado & salida,std::string & error) override` | Usa la biblioteca precompilada del manifiesto o compila el SDK y el script con `rustc` en la caché por versión de runtime, la carga, verifica los símbolos obligatorios y la versión de ABI, crea la instancia con las tablas de API y servicios y refleja sus campos desde JSON. Devuelve `false` con el mensaje en `error` si algún paso falla. |
| `void descargar(ComportamientoCargado & comportamiento) override` | Descarga el comportamiento sin objeto dueño, es decir, sin invocar `detener`. |
| `void descargar(ComportamientoCargado & comportamiento,GameObject * owner) override` | Si hay dueño invoca `funshi_rs_detener`, destruye la instancia con `funshi_rs_destruir`, cierra la biblioteca y reinicia `comportamiento`. |
| `void llamarInicio(ComportamientoCargado & comportamiento,GameObject * owner) override` | Invoca `funshi_rs_iniciar` de la instancia si el comportamiento es válido y no falló. |
| `void llamarActivar(ComportamientoCargado & comportamiento,GameObject * owner) override` | Invoca `funshi_rs_activar` si la biblioteca lo exporta. |
| `void llamarDesactivar(ComportamientoCargado & comportamiento,GameObject * owner) override` | Invoca `funshi_rs_desactivar` si la biblioteca lo exporta. |
| `void llamarActualizar(ComportamientoCargado & comportamiento,GameObject * owner,float deltaTime) override` | Invoca `funshi_rs_actualizar` con `deltaTime`. |
| `void llamarDetener(ComportamientoCargado & comportamiento,GameObject * owner) override` | Invoca `funshi_rs_detener` si la biblioteca lo exporta. |
| `void llamarContacto(ComportamientoCargado & comportamiento,GameObject * owner,Collider * propio,Collider * otro,TipoContacto tipo) override` | Invoca `funshi_rs_contacto` con ambos colliders y el tipo de contacto como entero, si la biblioteca lo exporta. |
| `void inyectar(ComportamientoCargado & comportamiento,const std::vector<ReflejoScripts::ValorCampo> & valores) override` | Serializa los valores como líneas `nombre=valor` y los pasa a `funshi_rs_inyectar_json` de la instancia; no hace nada si la biblioteca no exporta esa función. |
| `std::vector<ReflejoScripts::ValorCampo> extraer(ComportamientoCargado & comportamiento) override` | Obtiene de `funshi_rs_campos_json` el array JSON de campos (nombre, tipo y valor) y devuelve sus valores; devuelve una lista vacía si no hay función o el JSON no es válido. |
| `static std::string rustcRuta()` | Devuelve la ruta de `rustc` detectada por `ResolucionRust`. |
| `static std::string cargoRuta()` | Devuelve la ruta de `cargo` detectada por `ResolucionRust`. |
| `static std::string cacheDir()` | Devuelve la carpeta de caché de los scripts Rust: `funshi_scripts/rust` dentro de `TEMP` en Windows o de `TMPDIR` (o `/tmp`) en el resto. |
| `static bool disponible()` | Devuelve si la ruta de `rustc` detectada corresponde a un compilador ejecutable. |

### [`Behaviour/Backends/BackendRust.cpp`](../../FunshiEngineGL/src/Behaviour/Backends/BackendRust.cpp)

#### `struct (anónimo)::DatosRust`

Estado privado de `BackendRust` para un comportamiento cargado: punteros a las funciones `funshi_rs_*` de destrucción, ciclo de vida, contacto y campos JSON de la biblioteca.

#### Funciones libres e internas

| Función | Descripción |
|---|---|
| `std::string leerTexto(const std::string & ruta)` | Devuelve el contenido completo del archivo, o una cadena vacía si no se puede abrir. |
| `void escribirSiCambia(const std::string & ruta,const std::string & contenido)` | Escribe `contenido` en `ruta` creando las carpetas necesarias, salvo que el archivo ya exista con ese mismo contenido; así no cambia su fecha de modificación sin necesidad. |
| `std::string mtimeDe(const std::string & ruta)` | Devuelve la fecha de última modificación de `ruta` como texto (cuenta del reloj del sistema de archivos), o una cadena vacía si no se puede leer. |
| `std::string extensionBiblioteca()` | Devuelve la extensión de biblioteca dinámica de la plataforma: `.dll`, `.dylib` o `.so`. |
| `std::string sanitizarNombreCrate(const std::string & nombre)` | Devuelve un nombre de crate válido reemplazando por `_` los caracteres no alfanuméricos y anteponiendo `script_` si queda vacío o empieza con dígito. |
| `ReflejoScripts::TagTipo tagDesdeTexto(const std::string & tipo)` | Devuelve la etiqueta de tipo de campo para el nombre de tipo del JSON (`int`, `float`, `double`, `bool`); cualquier otro se trata como `Texto`. |

### [`Behaviour/Backends/BackendScript.h`](../../FunshiEngineGL/src/Behaviour/Backends/BackendScript.h)

#### `struct OpcionesCompilacionScript`

Opciones de una compilación de script: `estricto` (warnings como errores), `capturarWarnings` (devolver los warnings del compilador), `forzar` (ignorar el artefacto en caché) y `reusadoCacheOut`, puntero opcional donde el backend indica si reutilizó un artefacto existente.

#### `class BackendScript`

Interfaz de un backend de lenguaje de script: compila un fuente a un artefacto, lo carga, instancia el comportamiento en un `ComportamientoCargado`, ejecuta sus callbacks de ciclo de vida y de contacto e inyecta o extrae los campos serializables. La implementan `BackendCpp` (biblioteca compartida), `BackendJava` (JVM embebida vía JNI), `BackendKotlin` y `BackendRust`.

| Función | Descripción |
|---|---|
| `virtual ~BackendScript() = default` | Destructor virtual por defecto. |
| `virtual const char * lenguaje() const = 0` | Método virtual puro: devuelve el identificador del lenguaje del backend (por ejemplo `cpp` o `java`). |
| `virtual bool compilarYCargar(const std::string & fuente,const std::string & nombreClase,ComportamientoCargado & salida,std::string & error) = 0` | Método virtual puro: compila `fuente`, carga el artefacto e instancia la clase `nombreClase` en `salida`. Devuelve `false` y deja el mensaje en `error` si algún paso falla. |
| `virtual bool compilarYCargarConOpciones(const std::string & fuente,const std::string & nombreClase,ComportamientoCargado & salida,std::string & error,const OpcionesCompilacionScript & opciones,std::string * warningsOut=nullptr)` | Variante con `OpcionesCompilacionScript` y salida opcional de warnings; la implementación por defecto ignora las opciones, vacía `warningsOut` y delega en `compilarYCargar`. |
| `virtual bool tieneArtefactoVigente(const std::string & fuente,const std::string & nombreClase) const` | Indica, sin invocar al compilador, si existe un artefacto precompilado o en caché vigente para el fuente; la implementación por defecto devuelve `false`. |
| `virtual void descargar(ComportamientoCargado & comportamiento) = 0` | Método virtual puro: libera la instancia y el artefacto del comportamiento y lo deja inválido. |
| `virtual void descargar(ComportamientoCargado & comportamiento,GameObject * owner) = 0` | Método virtual puro: igual que `descargar`, pero con el objeto dueño para que la implementación pueda invocar antes el callback de detención. |
| `virtual void llamarInicio(ComportamientoCargado & comportamiento,GameObject * owner) = 0` | Método virtual puro: invoca el callback de inicio del comportamiento sobre `owner`. |
| `virtual void llamarActivar(ComportamientoCargado & comportamiento,GameObject * owner)` | Invoca el callback de activación del comportamiento; la implementación por defecto no hace nada. |
| `virtual void llamarDesactivar(ComportamientoCargado & comportamiento,GameObject * owner)` | Invoca el callback de desactivación del comportamiento; la implementación por defecto no hace nada. |
| `virtual void llamarActualizar(ComportamientoCargado & comportamiento,GameObject * owner,float deltaTime) = 0` | Método virtual puro: invoca el callback de actualización por frame con `deltaTime` en segundos. |
| `virtual void llamarDetener(ComportamientoCargado & comportamiento,GameObject * owner) = 0` | Método virtual puro: invoca el callback de detención del comportamiento. |
| `virtual void llamarContacto(ComportamientoCargado &,GameObject *,Collider *,Collider *,TipoContacto)` | Invoca el callback de contacto físico (inicio, persistencia o fin) entre el collider propio y el otro; la implementación por defecto no hace nada. |
| `virtual void inyectar(ComportamientoCargado & comportamiento,const std::vector<ReflejoScripts::ValorCampo> & valores)` | Escribe en la instancia los valores de los campos serializables emparejándolos por nombre; la implementación por defecto usa `inyectarCampos`, válida para instancias con memoria C++ contigua. |
| `virtual std::vector<ReflejoScripts::ValorCampo> extraer(ComportamientoCargado & comportamiento)` | Devuelve los valores actuales de los campos serializables de la instancia; la implementación por defecto usa `extraerCampos`. |

### [`Behaviour/Backends/CacheArtefactosCpp.h`](../../FunshiEngineGL/src/Behaviour/Backends/CacheArtefactosCpp.h)

#### `struct CacheArtefactosCpp::EstadoRegistro`

Estado global de la caché de artefactos C++ protegido por un mutex: un mutex de compilación por ruta de artefacto, la cantidad de cargas activas por artefacto, el último artefacto de cada hash base y el hash base de cada artefacto.

#### `struct CacheArtefactosCpp::MemoHuellas`

Memo de huellas de versión por sesión de carga, protegido por un mutex: la cantidad de sesiones abiertas, una generación que cambia al abrir la primera sesión y al cerrar la última, y las huellas ya calculadas por fuente y directorios de include.

#### `class CacheArtefactosCpp::SesionHuellas`

Guarda RAII que abre una sesión del memo de huellas al construirse y la cierra al destruirse; las sesiones se pueden anidar.

| Función | Descripción |
|---|---|
| `SesionHuellas()` | Constructor: abre una sesión con `abrirSesionHuellas`. |
| `~SesionHuellas()` | Destructor: cierra la sesión con `cerrarSesionHuellas`. |
| `SesionHuellas(const SesionHuellas &) = delete` | Constructor de copia eliminado: `SesionHuellas` no se puede copiar. |
| `SesionHuellas & operator =(const SesionHuellas &) = delete` | Operador de asignación por copia eliminado: `SesionHuellas` no se puede copiar. |

#### Funciones libres e internas

| Función | Descripción |
|---|---|
| `inline std::uint64_t fnv1a64(const void * datos,std::size_t bytes,std::uint64_t semilla=14695981039346656037ULL)` | Devuelve el hash FNV-1a de 64 bits de `bytes` bytes de `datos`, partiendo de `semilla` para encadenar hashes. |
| `inline std::uint64_t fnv1a64Texto(const std::string & texto,std::uint64_t semilla=14695981039346656037ULL)` | Devuelve el hash FNV-1a de 64 bits del contenido de `texto`, partiendo de `semilla`. |
| `inline std::string hex64(std::uint64_t valor)` | Devuelve `valor` como 16 dígitos hexadecimales con ceros a la izquierda. |
| `inline bool extraerIncludeDeLinea(const std::string & linea,std::string & rutaOut,bool & esComillasOut)` | Si la línea es una directiva `#include` con comillas o corchetes angulares, escribe la ruta incluida en `rutaOut`, indica en `esComillasOut` si usa comillas y devuelve `true`; en otro caso devuelve `false`. |
| `inline void acumularHuellaArchivoRec(const std::filesystem::path & archivo,const std::vector<std::string> & dirsInclude,std::unordered_set<std::string> & visitados,std::uint64_t & h,int profundidad)` | Acumula en `h` el tamaño y el contenido del archivo y, recursivamente, los de cada include que se resuelve en su carpeta (solo comillas) o en `dirsInclude`. Visita cada archivo una vez y se limita a 32 niveles y 256 archivos. |
| `inline std::string huellaVersionFuente(const std::string & fuente,const std::vector<std::string> & dirsInclude={})` | Devuelve en hexadecimal una huella del fuente y de todos los includes que se pueden resolver desde él, de modo que cambie si cambia cualquiera de esos archivos. |
| `inline MemoHuellas & memoHuellas()` | Devuelve la instancia única (estática) del `MemoHuellas`. |
| `inline void abrirSesionHuellas()` | Abre una sesión del memo; al abrir la primera vacía el memo y cambia la generación. |
| `inline void cerrarSesionHuellas()` | Cierra una sesión del memo; al cerrar la última vacía el memo y cambia la generación, de modo que la carga siguiente vuelve a leer los archivos. |
| `inline std::string huellaVersionFuenteMemo(const std::string & fuente,const std::vector<std::string> & dirsInclude={})` | Igual que `huellaVersionFuente`, pero con una sesión abierta calcula la huella de cada fuente y directorios de include una sola vez y la reutiliza hasta que se cierra la última sesión; sin sesión la calcula siempre. El cálculo se hace sin el mutex tomado. |
| `inline EstadoRegistro & registro()` | Devuelve la instancia única (estática) del `EstadoRegistro`. |
| `inline std::shared_ptr<std::mutex> lockCompilacion(const std::string & artefactoPath)` | Devuelve el mutex compartido asociado a la ruta del artefacto, creándolo si no existe, para serializar la compilación de un mismo artefacto entre hilos. |
| `inline void registrarCarga(const std::string & hashBase,const std::string & artefactoPath,const std::string & dirCache)` | Cuenta una carga activa del artefacto, lo registra como el último de su hash base y borra de la carpeta de caché los demás artefactos de ese hash base que no estén cargados. |
| `inline void registrarDescarga(const std::string & artefactoPath)` | Descuenta una carga activa del artefacto y, si no quedan y existe un artefacto más nuevo para el mismo hash base, borra del disco el artefacto y sus archivos `.strict_ok` y `.warnings`. |
| `inline std::uint64_t siguienteIdTemporal()` | Devuelve un identificador creciente y seguro entre hilos para nombrar carpetas temporales de compilación. |

### [`Behaviour/Backends/ComandoCompilacionCpp.h`](../../FunshiEngineGL/src/Behaviour/Backends/ComandoCompilacionCpp.h)

#### `enum CompilacionCpp::Familia`

Familia de compilador C++ que decide la sintaxis de flags: `Msvc` (`cl`, `clang-cl`) o `Gcc` (`g++`, `gcc`, `clang++`, `clang` y variantes con versión).

#### `struct CompilacionCpp::DatosComando`

Datos para armar la línea de compilación de un script C++: compilador, nombre de clase, fuente, carpeta de cabeceras del motor, carpeta de objetos (solo MSVC), artefacto de salida y si se habilitan warnings o se tratan como errores.

#### Funciones libres e internas

| Función | Descripción |
|---|---|
| `inline std::string sinComillas(const std::string & valor)` | Devuelve `valor` sin las comillas dobles que lo rodean, si las tiene. |
| `inline std::string runtimeFlag()` | Devuelve el flag de runtime de MSVC fijado en compilación (`FUNSHI_CXX_RUNTIME_FLAG`), sin comillas. |
| `inline std::string nombreEjecutable(const std::string & ruta)` | Devuelve el nombre del ejecutable de la ruta, sin carpeta ni extensión y en minúsculas. |
| `inline Familia familiaDe(const std::string & compiladorRuta)` | Devuelve la familia del compilador según el nombre del ejecutable; si no lo reconoce, usa `Msvc` en Windows y `Gcc` en el resto. |
| `inline Familia familiaCompilador()` | Devuelve la familia del compilador fijado en compilación (`FUNSHI_CXX_COMPILER`). |
| `inline std::string flagsFamilia(Familia familia,const std::string & nombreClase)` | Devuelve los flags para compilar un script como biblioteca compartida en C++17 con optimización y la macro `FUNSHI_NOMBRE_CLASE`: en MSVC incluye el runtime y exporta `FUNSHI_CREAR_COMPORTAMIENTO`; en GCC usa `-shared -fPIC` y, en Linux, `-fno-gnu-unique`. |
| `inline std::string flagsCompilador(const std::string & nombreClase)` | Devuelve los flags de `flagsFamilia` para la familia del compilador fijado en compilación. |
| `inline std::vector<std::string> argumentosCompilacion(const DatosComando & datos)` | Devuelve los argumentos del proceso de compilación, sin shell ni comillas: compilador, flags de la familia, include de cabeceras del motor, flags de warnings (`/W4`/`/WX` o `-Wall -Wextra`/`-Werror`), el fuente y la salida (`/Fo` y `/Fe` en MSVC, `-o` en GCC). |

### [`Behaviour/Backends/ComandoCompilacionVcvars.h`](../../FunshiEngineGL/src/Behaviour/Backends/ComandoCompilacionVcvars.h)

#### Funciones libres e internas

| Función | Descripción |
|---|---|
| `inline std::string vcvars64Ruta(const std::string & compiladorRuta)` | Si el compilador es de la familia MSVC, busca `Auxiliary/Build/vcvars64.bat` subiendo desde la carpeta del compilador y devuelve su ruta; devuelve una cadena vacía si no lo encuentra o el compilador no es MSVC. |
| `inline std::string elegirCompilador(const std::string & overrideEntorno,const std::string & horneado,bool hayToolsetEnMaquina)` | Elige el compilador de scripts: el de la variable de entorno si está definido, el fijado en compilación si existe en el equipo, `cl` si hay un toolset de Visual Studio o, en último caso, `g++`. |
| `inline std::vector<std::string> raicesVisualStudio()` | Devuelve las carpetas donde buscar Visual Studio: `VSINSTALLDIR` y `VCToolsInstallDir` si están definidas y, en Windows, las carpetas de instalación habituales en `Program Files`. |
| `inline std::string vcvars64EnRaices(const std::vector<std::string> & raices)` | Busca `VC/Auxiliary/Build/vcvars64.bat` en las subcarpetas de año y edición de cada raíz y devuelve la primera ruta encontrada, o una cadena vacía. |
| `inline std::string comandoEntornoVcvars(const std::string & vcvarsRuta)` | Devuelve los argumentos de `cmd` que ejecutan `vcvarsRuta` y luego `set`, con salida Unicode, para capturar el entorno resultante. |
| `inline std::wstring bloqueDesdeSet(const std::wstring & salida)` | Convierte la salida de `set` en un bloque de entorno de Windows (`NOMBRE=valor` separados por `\0` y terminado en doble `\0`), ignorando líneas sin nombre válido; devuelve vacío si hay menos de tres variables. |
| `inline std::wstring entornoVcvars(const std::string & vcvarsRuta)` | Ejecuta `vcvarsRuta` en `cmd`, lee la salida UTF-16 de `set` desde un archivo temporal y devuelve el bloque de entorno resultante. Guarda en caché, protegida por un mutex, el resultado de la última ruta; devuelve vacío si la ruta es vacía o falla. |
| `inline bool tieneFlag(const std::string & flags,const std::string & flag)` | Devuelve si `flag` aparece en `flags` como palabra completa separada por espacios. |

### [`Behaviour/Backends/ResolucionJdk.h`](../../FunshiEngineGL/src/Behaviour/Backends/ResolucionJdk.h)

#### `struct ResolucionJdk::Herramientas`

Herramientas de JDK resueltas: ruta de la biblioteca de la JVM, ruta de `javac` y raíz de JDK de la que salen; cada campo queda vacío si no se encontró.

#### Funciones libres e internas

| Función | Descripción |
|---|---|
| `template<typename ResLibjvm,typename ResJavac> inline Herramientas desdeRaices(const std::vector<std::string> & raices,ResLibjvm libjvmEn,ResJavac javacEn)` | Devuelve las herramientas de la primera raíz en la que `libjvmEn` encuentra una JVM, con el `javac` de esa misma raíz; si ninguna tiene JVM, devuelve herramientas vacías. |
| `inline std::string raizDesdeLibjvm(const std::string & libjvm)` | Deduce la raíz del JDK subiendo desde la ruta de la biblioteca de la JVM por las carpetas `server` y `lib` o `bin`; si el nombre no contiene `jvm`, devuelve la ruta tal cual. |
| `template<typename ResJavac> inline Herramientas conBibliotecaHorneada(Herramientas actual,const std::string & biblioteca,bool existe,ResJavac javacEn)` | Si `actual` no tiene JVM y la biblioteca fijada en compilación existe, la usa con la raíz deducida de ella y el `javac` de esa raíz; en otro caso devuelve `actual` sin cambios. |
| `inline bool compiladorEjecutable(const std::string & javac)` | Devuelve `true` si `javac` es un nombre sin carpeta (se busca en el `PATH`) o una ruta a un archivo regular existente. |

### [`Behaviour/Backends/ResolucionKotlin.h`](../../FunshiEngineGL/src/Behaviour/Backends/ResolucionKotlin.h)

#### `struct ResolucionKotlin::Herramientas`

Herramientas de Kotlin resueltas: ruta de `kotlinc`, ruta de `kotlin-stdlib.jar` y raíz de la instalación.

#### Funciones libres e internas

| Función | Descripción |
|---|---|
| `inline std::filesystem::path kotlincEnRaiz(const std::filesystem::path & raiz)` | Devuelve la ruta de `bin/kotlinc` (en Windows `kotlinc.bat`, `.exe` o `.cmd`) dentro de la raíz, o una ruta vacía si no existe. |
| `inline std::filesystem::path stdlibEnRaiz(const std::filesystem::path & raiz)` | Devuelve la ruta de `kotlin-stdlib.jar` en `lib` o `libexec/lib` de la raíz, o una ruta vacía si no existe. |
| `inline std::filesystem::path raizDesdeKotlinc(const std::filesystem::path & exe)` | Devuelve la raíz de la instalación a partir del ejecutable `kotlinc`, resolviendo enlaces simbólicos y subiendo desde `bin`. |
| `inline std::vector<std::filesystem::path> raicesCandidatas(const std::string & exeDir=std::string ())` | Devuelve, sin duplicados, las raíces donde buscar Kotlin: junto al ejecutable, la carpeta de toolchains del motor, `FUNSHI_DATA_DIR`, `KOTLIN_HOME` y las ubicaciones de instalación habituales de cada plataforma. |
| `inline Herramientas detectar(const std::string & exeDir=std::string ())` | Detecta `kotlinc` y la biblioteca estándar: primero `FUNSHI_KOTLINC`, después las raíces candidatas y por último el `PATH`; `FUNSHI_KOTLIN_STDLIB` reemplaza el `.jar` encontrado si existe. Los campos quedan vacíos si no se encuentra nada. |
| `inline bool compiladorEjecutable(const std::string & kotlinc)` | Devuelve `true` si `kotlinc` es un nombre sin carpeta (se busca en el `PATH`) o una ruta a un archivo regular existente. |

### [`Behaviour/Backends/ResolucionRust.h`](../../FunshiEngineGL/src/Behaviour/Backends/ResolucionRust.h)

#### `struct ResolucionRust::Herramientas`

Herramientas de Rust resueltas: rutas de `rustc` y de `cargo`, vacías si no se encontraron.

#### Funciones libres e internas

| Función | Descripción |
|---|---|
| `inline std::string nombreExe(const char * base)` | Devuelve el nombre del ejecutable con la extensión `.exe` en Windows y sin cambios en el resto. |
| `inline std::vector<std::filesystem::path> directoriosCandidatos()` | Devuelve, sin duplicados, las carpetas donde buscar `rustc` y `cargo`: `CARGO_HOME/bin`, `.cargo/bin` del usuario, `/usr/bin` y `/usr/local/bin` fuera de Windows, y las entradas del `PATH`. |
| `inline Herramientas detectar()` | Detecta `rustc` y `cargo`: si `FUNSHI_RUSTC` está definido usa ese compilador y el `cargo` de su carpeta; si no, busca ambos en las carpetas candidatas. |
| `inline bool compiladorEjecutable(const std::string & rustc)` | Devuelve `true` si `rustc` es un nombre sin carpeta (se busca en el `PATH`) o una ruta a un archivo regular existente. |

### [`Behaviour/Backends/RutaCabecerasScript.h`](../../FunshiEngineGL/src/Behaviour/Backends/RutaCabecerasScript.h)

#### Funciones libres e internas

| Función | Descripción |
|---|---|
| `inline std::string resolver(const std::string & configurado,const std::string & directorioEjecutable,const std::function<bool (const std::string &)> & existe)` | Resuelve la carpeta de cabeceras del motor: una ruta absoluta se devuelve si existe; una relativa se prueba tal cual y luego junto al directorio del ejecutable. Devuelve una cadena vacía si no existe o `configurado` está vacío. |

### [`Behaviour/Backends/SondeoToolchain.h`](../../FunshiEngineGL/src/Behaviour/Backends/SondeoToolchain.h)

#### Funciones libres e internas

| Función | Descripción |
|---|---|
| `inline const char * dispositivoNulo()` | Devuelve el dispositivo nulo de la plataforma: `NUL` en Windows y `/dev/null` en el resto. |
| `inline bool sondear(const std::string & herramienta,const std::string & flagVersion)` | Ejecuta la herramienta con `flagVersion` descartando la salida y devuelve `true` si termina con código 0; devuelve `false` si la herramienta está vacía. Bloquea hasta que el proceso termina. |

## Behaviour/Reflection

Sistema de reflexión de campos de los comportamientos de script (`IScriptBehaviour`). Las macros `REFLECT_*` generan descriptores `DefCampo` con lambdas de acceso a cada miembro, y el código genérico los usa para leer y escribir campos sobre la instancia, resolver referencias a objetos y componentes por nombre y serializar el árbol de valores `ValorCampo` en formato binario autodescriptivo dentro de los archivos `.escena`.

### [`Behaviour/Reflection/BehaviourReflection.h`](../../FunshiEngineGL/src/Behaviour/Reflection/BehaviourReflection.h)

#### `enum ReflejoScripts::TagTipo`

Enumera los tipos de campo que admite la reflexión: primitivas (`Entero`, `Flotante`, `Doble`, `Booleano`, `Texto`, `Vec3`), sus vectores (`Enteros`, `Flotantes`, `Dobles`, `Booleanos`, `Textos`, `Vec3s`), structs anidados (`Grupo`, `Grupos`), referencias a `GameObject` (`Objeto`, `Objetos`) y referencias a un componente de otro objeto (`Componente`). Su valor numérico se escribe como un byte en la serialización.

#### `struct ReflejoScripts::ValorCampo`

Valor reflejado de un campo: guarda el nombre del campo, su `TagTipo` y un `std::variant` con el contenido (primitiva, vector de primitivas, vector de `ValorCampo` para un `Grupo` o vector de vectores para `Grupos`). Las referencias a objetos y componentes se almacenan como nombres; es la representación que se serializa, se edita en el inspector y se inyecta en la instancia.

| Función | Descripción |
|---|---|
| `template<class T> const T & como() const` | Devuelve una referencia constante al contenido como tipo `T` mediante `std::get`; lanza `std::bad_variant_access` si la alternativa activa no es `T`. |
| `template<class T> T & como()` | Devuelve una referencia modificable al contenido como tipo `T` mediante `std::get`; lanza `std::bad_variant_access` si la alternativa activa no es `T`. |

#### `struct ReflejoScripts::DefCampo`

Descriptor de un campo reflejado: nombre, `TagTipo`, tipo de componente referenciado (solo para `Componente`), lambda `acceder` que devuelve un puntero al dato dentro de la instancia, subcampos de un grupo, lambdas `contar`/`elemento`/`redimensionar` para vectores de structs y rango opcional para mostrar un slider. Lo generan las funciones `crear*` invocadas por las macros `REFLECT_*`.

#### `struct ReflejoScripts::ResolverComponentes`

Par de funciones para resolver referencias a componentes: `resolver` obtiene el puntero al componente a partir del nombre del objeto dueño y el tipo de componente, y `dueno` obtiene el nombre del objeto dueño a partir del puntero y el tipo. Lo registra la escena con `fijarResolverComponentes`.

#### Funciones libres e internas

| Función | Descripción |
|---|---|
| `const char * nombreDeTag(TagTipo tag)` | Devuelve el nombre legible de la etiqueta `tag` (por ejemplo `"Entero"` o `"Grupos"`), o `"Desconocido"` si no corresponde a ningún valor del enum. |
| `ValorCampo leerCampo(const DefCampo & def,void * instancia)` | Lee el valor actual del campo `def` dentro de `instancia` y devuelve su `ValorCampo`, recorriendo recursivamente grupos y vectores de grupos. Los `GameObject*` se convierten en su `inputName` y los componentes en el nombre del objeto dueño mediante el resolver de componentes registrado (cadena vacía si no hay resolver o el puntero es nulo). |
| `void escribirCampo(const DefCampo & def,void * instancia,const ValorCampo & valor)` | Escribe el contenido de `valor` sobre el campo `def` de `instancia`: los grupos se emparejan por nombre de subcampo, los vectores de structs se redimensionan al tamaño guardado y los nombres de objetos o componentes se resuelven a punteros con los resolvers registrados (`nullptr` si el nombre está vacío o no hay resolver). Lanza `std::bad_variant_access` si el contenido no coincide con la etiqueta del campo. |
| `ValorCampo valorPorDefecto(const DefCampo & def)` | Devuelve el valor nulo del campo `def` con su nombre; para un `Grupo` incluye recursivamente el valor por defecto de cada subcampo. |
| `std::vector<ValorCampo> valoresPorDefecto(const std::vector<DefCampo> & defs)` | Devuelve un vector con el valor por defecto de cada descriptor de `defs`, en el mismo orden. |
| `std::vector<ValorCampo> alinearValores(std::vector<ValorCampo> leidos,const std::vector<DefCampo> & defs)` | Empareja `leidos` con `defs` por nombre sin valores iniciales: equivale a la variante de tres parámetros con lista vacía, por lo que los campos ausentes o incompatibles toman el valor nulo del tipo. |
| `std::vector<ValorCampo> alinearValores(std::vector<ValorCampo> leidos,const std::vector<DefCampo> & defs,const std::vector<ValorCampo> & valoresIniciales)` | Empareja por nombre los valores `leidos` con los descriptores actuales `defs` y devuelve exactamente un valor por descriptor, en su orden. Convierte entre tipos numéricos escalares y de `Texto` a `Objeto`; los campos ausentes o de tipo incompatible toman el valor de `valoresIniciales` con igual nombre y etiqueta, o el valor nulo del tipo si no hay. |
| `void guardarValoresCampos(std::ostream & out,const std::vector<ValorCampo> & valores)` | Escribe en `out` el árbol de valores en binario: la cantidad de valores y, para cada uno, su nombre, su etiqueta de un byte y su contenido. |
| `std::vector<ValorCampo> cargarValoresCampos(std::istream & in,const std::vector<DefCampo> & defs)` | Lee el árbol de valores binario de `in` y lo empareja con `defs` mediante `alinearValores`, de modo que devuelve un valor por descriptor en el orden actual. |
| `std::vector<ValorCampo> cargarValoresCampos(std::istream & in)` | Lee el árbol de valores binario de `in` tal como fue escrito, sin emparejarlo con descriptores. Devuelve un vector vacío si el flujo falla o los datos superan los límites de serialización. |
| `void fijarResolverObjetos(ResolverObjeto resolver)` | Registra la función global que convierte el nombre de un `GameObject` en su puntero vivo; la usan `escribirCampo` y `resolverObjetoPorNombre`. |
| `GameObject * resolverObjetoPorNombre(const std::string & nombre)` | Resuelve el nombre de un `GameObject` con el resolver registrado. Devuelve `nullptr` si el nombre está vacío, no hay resolver o el objeto no existe. |
| `void fijarResolverComponentes(ResolverComponentes resolvers)` | Registra globalmente los resolvers de componentes que usan `leerCampo` y `escribirCampo` para los campos `TagTipo::Componente`. |
| `template<class T> TagTipo tagDeSingular()` | Plantilla `constexpr` que devuelve el `TagTipo` de un tipo escalar soportado; tiene especializaciones para `int`, `float`, `double`, `bool`, `std::string`, `vec3` y `GameObject*`. |
| `template<class T> TagTipo tagDeLista()` | Plantilla `constexpr` que devuelve el `TagTipo` de un `std::vector` según el tipo de elemento; tiene especializaciones para `int`, `float`, `double`, `bool`, `std::string`, `vec3` y `GameObject*`. |
| `template<class C,class T,std::enable_if_t<!EsVector<T>,int>=0> DefCampo crearCampo(const char * nombre,T C::* miembro)` | Crea el `DefCampo` de un miembro escalar (primitiva o `GameObject*`) con su etiqueta deducida por `tagDeSingular` y una lambda que devuelve la dirección del miembro dentro de la instancia. |
| `template<class C,class T> DefCampo crearCampo(const char * nombre,std::vector<T> C::* miembro)` | Crea el `DefCampo` de un miembro `std::vector<T>` de primitivas o de `GameObject*`, con la etiqueta deducida por `tagDeLista` y una lambda de acceso al vector. |
| `template<class C,class T> DefCampo crearCampoRango(const char * nombre,T C::* miembro,double minV,double maxV)` | Crea el `DefCampo` de un miembro escalar con rango para el slider del inspector; si `maxV` no supera a `minV`, el máximo pasa a ser `minV + 1`. |
| `template<class C,class T> DefCampo crearComponente(const char * nombre,T * C::* miembro,const char * tipoComponente)` | Crea el `DefCampo` de un miembro puntero a componente con etiqueta `Componente` y el nombre del tipo de componente `tipoComponente` (cadena vacía si es nulo). |
| `template<class C,class S,std::enable_if_t<!EsVector<S>,int>=0> DefCampo crearGrupo(const char * nombre,S C::* miembro,std::vector<DefCampo> subcampos)` | Crea el `DefCampo` de un struct anidado reflejado (`Grupo`) con sus subcampos y una lambda que devuelve la dirección del struct dentro de la instancia. |
| `template<class C,class V,std::enable_if_t<EsVector<V>,int>=0> DefCampo crearGrupos(const char * nombre,V C::* miembro,std::vector<DefCampo> subcampos)` | Crea el `DefCampo` de un vector de structs reflejados (`Grupos`) con sus subcampos y lambdas para acceder al vector, contar elementos, obtener el elemento `i` y redimensionarlo. |

### [`Behaviour/Reflection/BehaviourReflection.cpp`](../../FunshiEngineGL/src/Behaviour/Reflection/BehaviourReflection.cpp)

#### Funciones libres e internas

| Función | Descripción |
|---|---|
| `const ValorCampo * valorDeSubcampo(const std::vector<ValorCampo> & valores,const DefCampo & sub,size_t indice)` | Busca en `valores` el `ValorCampo` cuyo nombre coincide con el del subcampo `sub`; si no lo encuentra usa el de la posición `indice`. Devuelve `nullptr` si tampoco existe esa posición. |
| `ValorCampo valorPorDefecto(TagTipo tag)` | Crea un `ValorCampo` sin nombre con la etiqueta `tag` y el contenido nulo del tipo correspondiente (0, `false`, cadena vacía, `vec3` cero o vector vacío). |

### [`Behaviour/Reflection/BehaviourReflectionDetalle.h`](../../FunshiEngineGL/src/Behaviour/Reflection/BehaviourReflectionDetalle.h)

#### Funciones libres e internas

| Función | Descripción |
|---|---|
| `void escribirTag(std::ostream & out,TagTipo tag)` | Escribe en `out` la etiqueta `tag` como un único byte. |

### [`Behaviour/Reflection/BehaviourReflectionValores.cpp`](../../FunshiEngineGL/src/Behaviour/Reflection/BehaviourReflectionValores.cpp)

#### Funciones libres e internas

| Función | Descripción |
|---|---|
| `void escribirCadena(std::ostream & out,const std::string & texto)` | Escribe en `out` la longitud de `texto` como `uint32_t` seguida de sus bytes. |
| `std::string leerCadena(std::istream & in)` | Lee una cadena con prefijo de longitud `uint32_t`. Si la longitud supera el límite de serialización de texto, marca `failbit` en el flujo y devuelve una cadena vacía. |
| `TagTipo leerTag(std::istream & in)` | Lee una etiqueta de un byte. Si la lectura falla o el valor supera `TagTipo::Componente`, marca `failbit` y devuelve `TagTipo::Entero`. |
| `template<class T> void escribirContenedor(std::ostream & out,std::function<void (std::ostream &,const T &)> escribirUno,const std::vector<T> & lista)` | Escribe la cantidad de elementos de `lista` como `uint32_t` y luego cada elemento con la función `escribirUno`. |
| `void escribirValor(std::ostream & out,const ValorCampo & valor)` | Escribe en `out` el contenido de `valor` según su etiqueta, sin nombre ni etiqueta propios; en grupos y vectores de grupos escribe cada subvalor con nombre, etiqueta y contenido de forma recursiva. |
| `void leerValor(std::istream & in,ValorCampo & valor,unsigned profundidad=0)` | Lee de `in` el contenido de `valor` según su etiqueta ya asignada, reconstruyendo recursivamente grupos y vectores de grupos. Marca `failbit` si `profundidad` supera el límite de anidamiento o alguna longitud excede los límites de serialización. |
| `std::vector<ValorCampo> leerValoresCrudos(std::istream & in)` | Lee la cantidad de valores y cada valor (nombre, etiqueta y contenido) de `in`. Devuelve un vector vacío si la cantidad excede el límite o si el flujo falla en cualquier valor. |
