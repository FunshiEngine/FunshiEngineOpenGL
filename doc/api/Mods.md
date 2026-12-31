# Referencia de API — Mods

**Español** · [English](Mods.en.md) · [Português](Mods.pt.md) · [Русский](Mods.ru.md) · [Deutsch](Mods.de.md) · [日本語](Mods.ja.md)

Sistema de mods nativos del editor. Define la API POD (tablas de punteros a función) entre el motor y los binarios `.dll`/`.so` de los mods, descubre y valida paquetes `.fmod` (ZIP con manifiesto JSON y versionado semántico), los extrae a una caché, carga sus binarios dinámicamente, ordena por dependencias y gestiona su ciclo de vida, los paneles de GUI que registran y los datos de escena que consultan.

Cada archivo de `FunshiEngineGL/src/` aparece con sus clases, structs, uniones y enums; debajo de cada tipo, una tabla con todas sus funciones miembro. Las funciones que no pertenecen a un tipo (libres, de un namespace o internas del archivo) se listan al final de cada archivo.

## [`Mods/Api/ApiMod.h`](../../FunshiEngineGL/src/Mods/Api/ApiMod.h)

### `struct FunshiMods::ContextoMod`

Contexto POD que el motor pasa al mod en cada dibujo: puntero opaco al contexto de ImGui del motor (que el mod debe activar con `ImGui::SetCurrentContext`), ancho y alto del área disponible y delta de tiempo en segundos.

### `struct FunshiMods::ApiModComponente`

Dato POD con el nombre del tipo de un componente de un `GameObject` en un búfer fijo de 64 caracteres.

### `struct FunshiMods::ApiModGameObject`

Copia POD de los datos de un `GameObject` en el momento de la consulta: id, nombre, etiqueta, posición, escala y rotación globales (ángulo en grados más eje), cantidad de componentes y si tiene algún collider. El mod nunca recibe punteros a objetos del motor.

### `struct FunshiMods::ApiModServicios`

Tabla POD de servicios que el motor ofrece a los mods, con `version` como primer campo y los demás añadidos al final: registro de paneles de GUI, consulta de objetos y componentes de la escena, nombre del proyecto y contexto de ImGui del motor.

### `struct FunshiMods::IMod`

Interfaz que implementa un mod como tabla de punteros a función opcionales: `init` (recibe los servicios), `update`, `dibujar`, `shutdown`, `nombre` y `versionStr`. La función de entrada `funshi_mod_api` del binario la entrega al motor.

## [`Mods/Api/DatosEscenaMods.h`](../../FunshiEngineGL/src/Mods/Api/DatosEscenaMods.h)

### Funciones libres e internas

| Función | Descripción |
|---|---|
| `void inyectarEscenaMods(GameScene * escena)` | Conecta la escena del motor con la fuente de datos de los mods; con `nullptr` la desconecta. |
| `const FuenteDatosEscena * fuenteDatosEscenaMods()` | Devuelve la `FuenteDatosEscena` estática que implementa las consultas de objetos y componentes sobre la escena inyectada. |

## [`Mods/Api/DatosEscenaMods.cpp`](../../FunshiEngineGL/src/Mods/Api/DatosEscenaMods.cpp)

### Funciones libres e internas

| Función | Descripción |
|---|---|
| `void copiarTexto(char * destino,size_t capacidad,const char * origen)` | Copia `origen` en el búfer `destino` de tamaño fijo, recortando lo que no quepa y garantizando el terminador nulo; con `origen` nulo deja una cadena vacía. |
| `ListaDE<GameObject * > * listaObjetos()` | Devuelve la lista de `GameObject` de la escena inyectada, o `nullptr` si no hay escena. |
| `template<typename Lista,typename E> Position<E> * avanzar(Lista * lista,Position<E> * nodo)` | Devuelve la posición siguiente a `nodo` en la lista, o `nullptr` si `nodo` es la última. |
| `GameObject * objetoEnIndice(int indice)` | Devuelve el `GameObject` en la posición `indice` de la lista de la escena, o `nullptr` si no existe. |
| `Component * componenteEnIndice(GameObject * objeto,int indice)` | Devuelve el componente en la posición `indice` del objeto, o `nullptr` si el objeto es nulo o el índice no existe. |
| `bool objetoTieneCollider(GameObject * objeto)` | Devuelve `true` si alguno de los componentes del objeto deriva de `Collider`. |
| `int contarObjetos(void *)` | Devuelve la cantidad de objetos de la escena inyectada, o 0 si no hay escena; ignora el contexto. |
| `bool obtenerObjeto(void *,int indice,ApiModGameObject * salida)` | Copia en `salida` el id, nombre, etiqueta, transformación global, cantidad de componentes y presencia de collider del objeto en `indice`. Devuelve `false` si `salida` es nulo o el objeto no existe. |
| `int contarComponentes(void *,int indice)` | Devuelve la cantidad de componentes del objeto en `indice`, o 0 si no existe. |
| `bool obtenerComponente(void *,int indiceObjeto,int indiceComponente,ApiModComponente * salida)` | Escribe en `salida` el nombre de tipo desenredado del componente indicado. Devuelve `false` si `salida` es nulo o alguno de los índices no existe. |

## [`Mods/Api/RegistroPanelesMods.h`](../../FunshiEngineGL/src/Mods/Api/RegistroPanelesMods.h)

### `struct FunshiMods::PanelMod`

Panel de GUI registrado por un mod: id del mod dueño, id del panel, título visible, clave de ventana única y persistente, callback de dibujo, puntero opaco de datos y estado abierto o cerrado (abierto al registrarse).

### `class FunshiMods::RegistroPanelesMods`

Registro global, sin dependencias de ImGui, de los paneles de GUI que aportan los mods y de su estado. Atribuye cada registro al "mod en ejecución", que el motor fija antes de invocar al mod; lo consultan la tabla de servicios y la capa de GUI.

| Función | Descripción |
|---|---|
| `static RegistroPanelesMods & global()` | Devuelve la instancia única del registro de paneles de mods. |
| `bool registrar(const std::string & modId,const std::string & id,const std::string & titulo,CallbackPanelMod dibujar,void * datos)` | Registra un panel del mod `modId` con su clave de ventana `Mod:<modId>:<id>`. Devuelve `false` si falta el id del mod, el id, el título o el callback, o si el mod ya tiene un panel con ese id. |
| `bool registrarDelModEnEjecucion(const char * id,const char * titulo,CallbackPanelMod dibujar,void * datos)` | Registra un panel atribuido al mod en ejecución. Devuelve `false` si no hay mod en ejecución, si `id` o `titulo` son nulos o si el registro falla. |
| `void quitarMod(const std::string & modId)` | Elimina todos los paneles del mod indicado y, si era el mod en ejecución, lo limpia. |
| `void limpiar()` | Elimina todos los paneles y limpia el mod en ejecución. |
| `const std::vector<PanelMod> & paneles() const` | Devuelve la lista de paneles registrados. |
| `const PanelMod * buscarPorVentana(const std::string & nombreVentana) const` | Devuelve el panel con esa clave de ventana, o `nullptr` si no existe. |
| `bool establecerEstado(const std::string & nombreVentana,bool abierta)` | Abre o cierra el panel con esa clave de ventana. Devuelve `false` si no existe. |
| `void fijarModEnEjecucion(const std::string & modId)` | Fija el id del mod al que se atribuyen los paneles registrados desde llamadas del mod al motor. |
| `void limpiarModEnEjecucion()` | Deja sin mod en ejecución. |
| `const std::string & modEnEjecucion() const` | Devuelve el id del mod en ejecución, o una cadena vacía si no hay ninguno. |
| `static std::string nombreVentanaDe(const std::string & modId,const std::string & id)` | Devuelve la clave de ventana de un panel, `Mod:<modId>:<id>`, única por mod y panel y estable entre arranques. |
| `RegistroPanelesMods() = default` | Constructor privado por defecto: el registro solo se obtiene mediante `global`. |

## [`Mods/Api/ServiciosMods.h`](../../FunshiEngineGL/src/Mods/Api/ServiciosMods.h)

### `struct FunshiMods::FuenteDatosEscena`

Tabla de punteros a función, con un contexto opaco, que el motor inyecta para que la tabla de servicios consulte objetos y componentes de la escena sin conocer las clases del motor.

### Funciones libres e internas

| Función | Descripción |
|---|---|
| `void inyectarDatosEscena(const FuenteDatosEscena * fuente)` | Conecta la fuente de datos de escena que usan los servicios de los mods; con `nullptr` la desconecta. |
| `void fijarNombreProyecto(const char * nombre)` | Guarda el nombre del proyecto abierto que se muestra a los mods; `nullptr` lo deja vacío. |
| `const char * nombreProyectoActual()` | Devuelve el nombre del proyecto fijado para los mods. |
| `void fijarContextoImGui(void * contexto)` | Guarda el puntero opaco al contexto de ImGui del motor que se entrega a los mods. |
| `void * contextoImGuiActual()` | Devuelve el contexto de ImGui fijado para los mods, o `nullptr` si aún no se fijó. |
| `const ApiModServicios * tablaServicios()` | Devuelve la tabla estática `ApiModServicios`, común a todos los mods, con la versión de la API y los punteros a las implementaciones de los servicios. |

## [`Mods/Api/ServiciosMods.cpp`](../../FunshiEngineGL/src/Mods/Api/ServiciosMods.cpp)

### Funciones libres e internas

| Función | Descripción |
|---|---|
| `bool servicioRegistrarPanel(const char * id,const char * titulo,CallbackPanelMod dibujar,void * datos)` | Implementación del servicio `registrarPanel`: registra el panel a nombre del mod en ejecución en `RegistroPanelesMods`. |
| `int servicioContarObjetos()` | Implementación del servicio `contarObjetos`: delega en la fuente de datos inyectada; devuelve 0 si no hay fuente. |
| `bool servicioObtenerObjeto(int indice,ApiModGameObject * salida)` | Implementación del servicio `obtenerObjeto`: pone `salida` a cero con escala 1 y delega en la fuente de datos. Devuelve `false` si no hay fuente o `salida` es nulo. |
| `int servicioContarComponentes(int indice)` | Implementación del servicio `contarComponentes`: delega en la fuente de datos inyectada; devuelve 0 si no hay fuente. |
| `bool servicioObtenerComponente(int indiceObjeto,int indiceComponente,ApiModComponente * salida)` | Implementación del servicio `obtenerComponente`: pone `salida` a cero y delega en la fuente de datos. Devuelve `false` si no hay fuente o `salida` es nulo. |
| `const char * servicioNombreProyecto()` | Implementación del servicio `nombreProyecto`: devuelve el nombre del proyecto fijado, o una cadena vacía. |
| `void * servicioContextoImGui()` | Implementación del servicio `contextoImGui`: devuelve el contexto de ImGui fijado, o `nullptr`. |

## [`Mods/Carga/CargadorMods.h`](../../FunshiEngineGL/src/Mods/Carga/CargadorMods.h)

### `struct ModCargado`

Mod con su binario cargado: id, nombre visible y versión, ruta del paquete `.fmod`, carpeta de caché donde se extrajo, ruta del binario, handle de la biblioteca dinámica, puntero a su `IMod` y ámbito de origen.

### `class CargadorMods`

Cargador estático de mods nativos: extrae cada paquete validado por `GestorMods` a una carpeta de caché, carga su binario con `dlopen`/`LoadLibrary`, obtiene su `IMod` por la función `funshi_mod_api`, lo inicializa, lo actualiza cada frame y lo descarga en orden inverso al de carga.

| Función | Descripción |
|---|---|
| `static ResultadoCarga cargar(const GestorMods::Resultado & descubrimiento)` | Carga los mods válidos del descubrimiento usando la carpeta de caché por defecto del motor (`directorioCacheMods`). |
| `static ResultadoCarga cargar(const GestorMods::Resultado & descubrimiento,const std::filesystem::path & directorioCache)` | Para cada mod válido extrae el paquete a su carpeta de caché (reutilizándola si coincide el sello de tamaño, fecha y punto de entrada), carga el binario, comprueba la versión de API declarada, llama a `init` con la tabla de servicios como mod en ejecución y registra su panel propio si implementa `dibujar`. No lanza: los fallos se acumulan en el resultado. |
| `static void descargar(std::vector<ModCargado> & modsCargados)` | Descarga todos los mods en orden inverso al de carga: quita sus paneles del registro, llama a `shutdown` si existe, cierra el binario y vacía la lista. |
| `static void descargarPorAmbito(std::vector<ModCargado> & modsCargados,AmbitoMod ambito)` | Descarga en orden inverso solo los mods del ámbito indicado (paneles, `shutdown` y cierre del binario) y los quita de la lista, conservando los del otro ámbito. |
| `static void actualizar(std::vector<ModCargado> & modsCargados,float deltaTime)` | Llama a `update(deltaTime)` de cada mod que lo implementa, fijándolo como mod en ejecución durante la llamada. |
| `static void reportar(const ResultadoCarga & resultado,RegistroDiagnosticos & registro)` | Registra un evento de error por cada mod que no se pudo cargar y, si hay mods cargados, un resumen informativo con su cantidad. |
| `static void reportar(const ResultadoCarga & resultado)` | Igual que la sobrecarga con registro, usando el registro global de diagnósticos. |
| `static std::filesystem::path directorioCacheMods()` | Devuelve la carpeta de caché de mods, `<directorioBase>/cache/mods`. |
| `static std::string sanitizarId(const std::string & id)` | Convierte el id de un mod en un nombre de carpeta seguro reemplazando por `_` cada carácter que no sea letra ASCII, dígito, punto, guion o guion bajo; un id vacío devuelve `mod`. |
| `static std::filesystem::path carpetaCacheDelMod(const PaqueteMod & mod,const std::filesystem::path & directorioCache)` | Devuelve la carpeta de caché del mod, `<directorioCache>/<id saneado>`. |

### `struct CargadorMods::ResultadoCarga`

Resultado de la carga de mods: los `ModCargado` listos en orden de carga y los `FalloMod` de los que no se pudieron cargar, cada uno con su causa.

## [`Mods/Carga/CargadorMods.cpp`](../../FunshiEngineGL/src/Mods/Carga/CargadorMods.cpp)

### Funciones libres e internas

| Función | Descripción |
|---|---|
| `bool existeArchivo(const std::filesystem::path & ruta)` | Devuelve `true` si la ruta es un archivo regular, sin lanzar excepciones. |
| `bool estaDentro(const std::filesystem::path & hijo,const std::filesystem::path & padre)` | Devuelve `true` si `hijo` queda dentro de `padre`, es decir, si su ruta relativa no está vacía y no contiene componentes `..`. |
| `std::filesystem::path localizarBinario(const std::filesystem::path & carpetaExtraida,const std::string & puntoEntrada)` | Busca el binario del mod dentro de la carpeta extraída: primero la ruta declarada en `puntoEntrada` y, si no existe, el mismo nombre con extensión `dll`, `so` o `dylib`, aceptando solo rutas dentro de la carpeta. Devuelve una ruta vacía si no lo encuentra. |
| `void dibujarPanelPropio(const FunshiMods::ContextoMod * contexto,void * datos)` | Callback de panel que invoca `IMod::dibujar` de la interfaz recibida como datos opacos, si el mod lo implementa. |

## [`Mods/Carga/GestorMods.h`](../../FunshiEngineGL/src/Mods/Carga/GestorMods.h)

### `enum AmbitoMod`

Origen de un paquete de mod: `Motor` (carpeta global del motor) o `Proyecto` (carpeta `Mods` del proyecto abierto).

### `struct CarpetaMods`

Carpeta que el descubrimiento recorre, sin recursión, en busca de archivos `.fmod`, junto con su ámbito.

### `struct PaqueteMod`

Paquete de mod válido y listo para cargarse: ruta del archivo `.fmod`, ámbito de origen y manifiesto ya parseado.

### `struct FalloMod`

Paquete de mod rechazado: nombre del paquete y causa legible del rechazo.

### `class GestorMods`

Descubrimiento, validación y orden de carga de los mods sin ejecutar su código: lee el manifiesto de cada `.fmod`, rechaza ids duplicados, versiones de motor fuera de rango, conflictos, dependencias faltantes o insuficientes y ciclos, y devuelve los mods cargables en orden topológico determinista.

| Función | Descripción |
|---|---|
| `static Resultado descubrir(const std::vector<CarpetaMods> & carpetas)` | Recorre las carpetas (ignora las inexistentes), lee y valida el manifiesto de cada `.fmod`, aplica las reglas de id único, rango de versión del motor, conflictos y dependencias (con propagación de rechazos) y ordena topológicamente con desempate por id, rechazando los mods en ciclos. No lanza. |
| `static void reportar(const Resultado & resultado,RegistroDiagnosticos & registro)` | Registra un error por cada mod rechazado y resúmenes informativos con la cantidad de mods encontrados de motor y de proyecto; si no hay ninguno, registra "mods encontrados: 0" (como advertencia si hubo rechazos). |
| `static void reportar(const Resultado & resultado)` | Igual que la sobrecarga con registro, usando el registro global de diagnósticos. |

### `struct GestorMods::Resultado`

Resultado del descubrimiento: los `PaqueteMod` válidos en orden de carga y los `FalloMod` rechazados con su causa.

## [`Mods/Carga/GestorMods.cpp`](../../FunshiEngineGL/src/Mods/Carga/GestorMods.cpp)

### `struct (anónimo)::Candidato`

Paquete de mod en validación dentro de `GestorMods::descubrir`: el `PaqueteMod`, la causa de rechazo y la marca `vivo`, que pasa a `false` al rechazarlo.

### `struct GestorMods::descubrir::Encontrado`

Estructura local de `GestorMods::descubrir` con la ruta de un archivo `.fmod` encontrado y el ámbito de la carpeta de la que proviene.

### Funciones libres e internas

| Función | Descripción |
|---|---|
| `bool extensionEsFmod(const std::filesystem::path & ruta)` | Devuelve `true` si la extensión de la ruta es `.fmod`, sin distinguir mayúsculas. |
| `bool versionDelMotor(ModVersion & salida)` | Parsea en `salida` la versión compilada del motor (`FUNSHI_VERSION_STR`). Devuelve `false` si no tiene formato `X.Y.Z`. |

## [`Mods/Formato/LectorZip.h`](../../FunshiEngineGL/src/Mods/Formato/LectorZip.h)

### `class LectorZip`

Acceso estático de solo lectura a paquetes de mod `.fmod` (ZIP): lee una entrada a memoria o extrae el paquete completo a una carpeta, rechazando entero cualquier paquete con rutas absolutas, con `..` o que resuelvan fuera del destino. No lanza.

| Función | Descripción |
|---|---|
| `static bool leerEntrada(const std::string & rutaZip,const std::string & nombreEntrada,std::string & contenido,std::string & error)` | Lee a `contenido` la entrada `nombreEntrada` del ZIP. Devuelve `false` con `error` si el archivo no es un ZIP legible, la entrada no existe o no se puede extraer. |
| `static bool extraerTodo(const std::string & rutaZip,const std::string & directorioDestino,std::string & error)` | Valida primero todas las rutas de entrada y luego extrae el ZIP bajo `directorioDestino` (creándolo), comprobando que cada destino resuelto quede dentro de la carpeta. Devuelve `false` con `error` ante una entrada sin nombre o insegura (sin escribir nada) o si falla la creación o extracción. |
| `static bool esRutaSegura(const std::string & nombreEntrada)` | Devuelve `true` si el nombre de entrada es una ruta relativa no vacía, sin separador inicial, sin `:` y sin componentes `..`. |

## [`Mods/Formato/LectorZip.cpp`](../../FunshiEngineGL/src/Mods/Formato/LectorZip.cpp)

### `class (anónimo)::LectorZipRAII`

Guarda RAII no copiable que cierra un lector ZIP de miniz con `mz_zip_reader_end` al salir de su ámbito.

| Función | Descripción |
|---|---|
| `~LectorZipRAII()` | Cierra el lector ZIP asociado con `mz_zip_reader_end`. |
| `LectorZipRAII(const LectorZipRAII &) = delete` | Constructor de copia eliminado: `LectorZipRAII` no se puede copiar. |
| `LectorZipRAII & operator =(const LectorZipRAII &) = delete` | Operador de asignación por copia eliminado: `LectorZipRAII` no se puede copiar. |

### Funciones libres e internas

| Función | Descripción |
|---|---|
| `std::string nombreEntrada(mz_zip_archive & zip,mz_uint indice)` | Devuelve el nombre de la entrada `indice` del ZIP tal como está almacenado (con separador `/`), o una cadena vacía si no se puede obtener. |
| `std::vector<std::string> componentes(const std::string & ruta)` | Divide una ruta de entrada en sus componentes usando `/` y `\` como separadores, incluyendo componentes vacíos. |

## [`Mods/Formato/ManifiestoMod.h`](../../FunshiEngineGL/src/Mods/Formato/ManifiestoMod.h)

### `struct DependenciaMod`

Dependencia que un mod declara sobre otro: id del mod, versión mínima semver (vacía si no hay requisito), si es requerida y el orden de carga relativo.

### `enum DependenciaMod::Orden`

Orden de carga relativo a una dependencia: `Ninguno`, `Antes` (la dependencia carga primero) o `Despues` (el mod carga primero).

### `struct ManifiestoMod`

Contenido del `ManifiestoMod.json` que viaja en la raíz de un paquete `.fmod`: versión de esquema, id `Autor.Nombre`, nombre, descripción, autor, versión semver, licencia, icono, tipo, rango de versión del motor, punto de entrada del binario, dependencias y conflictos. Su parseo valida el esquema sin lanzar.

| Función | Descripción |
|---|---|
| `static bool parsear(const std::string & json,ManifiestoMod & salida,std::string & error)` | Parsea y valida el JSON del manifiesto: exige `esquemaVersion` igual a la actual, los campos obligatorios `id`, `nombre`, `version`, `tipo` (solo `nativo`) y `puntoEntrada`, y valida los opcionales, el rango `versionMotor`, las dependencias y los conflictos. Devuelve `true` y llena `salida`, o `false` con `error`. |
| `static bool leerDeArchivo(const std::string & ruta,ManifiestoMod & salida,std::string & error)` | Lee el archivo y lo parsea con `parsear`. Devuelve `false` con `error` si no se puede abrir o el manifiesto es inválido. |

## [`Mods/Formato/ManifiestoMod.cpp`](../../FunshiEngineGL/src/Mods/Formato/ManifiestoMod.cpp)

### Funciones libres e internas

| Función | Descripción |
|---|---|
| `bool leerCadenaObligatoria(const Json & objeto,const char * clave,std::string & destino,std::string & error)` | Lee el campo `clave` del objeto JSON como cadena no vacía en `destino`. Devuelve `false` con un mensaje en `error` si falta, no es cadena o está vacío. |
| `bool leerCadenaOpcional(const Json & objeto,const char * clave,std::string & destino,std::string & error)` | Si el campo `clave` existe, lo copia en `destino` (se admite vacío); devuelve `false` con `error` si no es cadena. Un campo ausente devuelve `true`. |
| `bool idConFormatoValido(const std::string & id)` | Devuelve `true` si el id tiene formato `Autor.Nombre`: un único punto con ambas partes no vacías. |
| `bool parsearOrden(const std::string & texto,DependenciaMod::Orden & salida,std::string & error)` | Traduce `ninguno`, `antes` o `despues` al valor de `DependenciaMod::Orden`. Devuelve `false` con `error` para cualquier otro texto. |
| `bool parsearDependencia(const Json & objeto,std::size_t indice,DependenciaMod & salida,std::string & error)` | Traduce y valida una dependencia del manifiesto: `id` obligatorio con formato `Autor.Nombre` y `versionMin` (semver), `requerida` (booleano) y `orden` opcionales. Devuelve `false` con un `error` que indica el índice y el campo que falla. |

## [`Mods/Formato/ModVersion.h`](../../FunshiEngineGL/src/Mods/Formato/ModVersion.h)

### `class ModVersion`

Versión semver mínima de tres segmentos numéricos `X.Y.Z`, sin prerelease ni metadatos, con una marca `valida` que solo activa `parsear`. Se usa para comparar versiones de mods y del motor.

| Función | Descripción |
|---|---|
| `static bool parsear(const std::string & texto,ModVersion & salida)` | Parsea un texto `X.Y.Z` con exactamente tres segmentos numéricos y lo marca como válido en `salida`. Devuelve `false` sin modificar `salida` si el formato no coincide. |
| `int comparar(const ModVersion & otra) const` | Compara segmento a segmento, del más significativo al menos significativo: devuelve -1 si esta versión es menor, 0 si son iguales y 1 si es mayor. |
| `bool satisfaceMinimo(const ModVersion & minimo) const` | Devuelve `true` si esta versión es mayor o igual que `minimo`; `false` si alguna de las dos no es válida. |
| `std::string aTexto() const` | Devuelve la versión con formato `X.Y.Z`. |

### `class RangoVersion`

Rango de versiones con cota inferior inclusiva y cota superior exclusiva opcional, escrito como `>=X.Y.Z` o `>=X.Y.Z <X.Y.Z`.

| Función | Descripción |
|---|---|
| `static bool parsear(const std::string & texto,RangoVersion & salida)` | Parsea un rango de uno o dos tokens separados por espacios, `>=X.Y.Z` y opcionalmente `<X.Y.Z`. Devuelve `false` sin modificar `salida` si no respeta el formato. |
| `bool contiene(const ModVersion & version) const` | Devuelve `true` si la versión es mayor o igual que el mínimo y, si hay máximo, estrictamente menor que él; un rango o una versión inválidos devuelven `false`. |
| `std::string aTexto() const` | Devuelve la representación canónica del rango, `>=X.Y.Z` seguido de ` <X.Y.Z` si tiene máximo. |

## [`Mods/Formato/ModVersion.cpp`](../../FunshiEngineGL/src/Mods/Formato/ModVersion.cpp)

### Funciones libres e internas

| Función | Descripción |
|---|---|
| `bool parsearSegmento(const std::string & texto,int & salida)` | Parsea un segmento decimal sin signo de una versión. Devuelve `false` si está vacío, contiene algo que no sea dígito o supera el máximo de `int`. |
| `std::vector<std::string> separarPorEspacios(const std::string & texto)` | Divide el texto por uno o más espacios en blanco y devuelve los tokens no vacíos en orden. |
| `bool quitarPrefijo(const std::string & token,const std::string & prefijo,std::string & resto)` | Si el token empieza con `prefijo` y tiene algo después, escribe el resto en `resto` y devuelve `true`; si no, devuelve `false`. |
