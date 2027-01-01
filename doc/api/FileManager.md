# Referencia de API — FileManager

**Español** · [English](FileManager.en.md) · [Português](FileManager.pt.md) · [Русский](FileManager.ru.md) · [Deutsch](FileManager.de.md) · [日本語](FileManager.ja.md)

Fachada del explorador de archivos del editor y servicios de sistema asociados. Agrupa `FileManager` (dueño del árbol de archivos del proyecto y del estado de selección), la vigilancia de cambios externos en disco, el portapapeles de archivos del sistema, la recepción de archivos soltados sobre la ventana y el lanzamiento de procesos externos sin shell.

Cada archivo de `FunshiEngineGL/src/` aparece con sus clases, structs, uniones y enums; debajo de cada tipo, una tabla con todas sus funciones miembro. Las funciones que no pertenecen a un tipo (libres, de un namespace o internas del archivo) se listan al final de cada archivo.

## [`FileManager/Drop/IServicioDrop.h`](../../FunshiEngineGL/src/FileManager/Drop/IServicioDrop.h)

### `class IServicioDrop`

Interfaz del servicio que recibe archivos soltados sobre la ventana del editor. Recibe la ventana como handle opaco, acumula las rutas soltadas en una cola y permite drenarlas desde el frame de la GUI; `ReceptorDropGlfw` la implementa con GLFW.

| Función | Descripción |
|---|---|
| `virtual ~IServicioDrop() = default` | Destructor virtual por defecto. |
| `virtual void registrar(void * ventana) = 0` | Método virtual puro: empieza a escuchar los archivos soltados sobre la ventana del sistema indicada como handle opaco. |
| `virtual std::vector<std::string> drenar() = 0` | Método virtual puro: devuelve las rutas soltadas desde la última llamada y vacía la cola. |
| `virtual void desregistrar() = 0` | Método virtual puro: deja de escuchar los archivos soltados sobre la ventana. |

## [`FileManager/Drop/ReceptorDropGlfw.h`](../../FunshiEngineGL/src/FileManager/Drop/ReceptorDropGlfw.h)

### `class ReceptorDropGlfw`

Implementación de `IServicioDrop` con GLFW. Instala un callback de drop estático sobre la ventana, guarda la instancia activa en una variable de archivo y encola las rutas recibidas en un vector protegido por mutex para que la GUI las drene en su frame.

| Función | Descripción |
|---|---|
| `~ReceptorDropGlfw()` | Destructor: llama a `desregistrar()` para quitar el callback de GLFW y dejar de ser el receptor activo. |
| `ReceptorDropGlfw()` | Constructor por defecto: deja la cola vacía y sin ventana registrada. |
| `ReceptorDropGlfw(const ReceptorDropGlfw &) = delete` | Constructor de copia eliminado: `ReceptorDropGlfw` no se puede copiar. |
| `ReceptorDropGlfw & operator =(const ReceptorDropGlfw &) = delete` | Operador de asignación por copia eliminado: `ReceptorDropGlfw` no se puede copiar. |
| `void registrar(void * ventana) override` | Guarda la ventana, se marca como receptor activo del archivo e instala `alSoltar` como callback de drop de GLFW sobre esa ventana (en Android no instala callback). |
| `std::vector<std::string> drenar() override` | Toma el mutex, intercambia la cola de rutas pendientes por un vector vacío y devuelve las rutas acumuladas. |
| `void desregistrar() override` | Quita el callback de drop de la ventana registrada (fuera de Android), olvida la ventana y deja de ser el receptor activo si lo era. |
| `static void alSoltar(GLFWwindow * ventana,int conteo,const char ** rutas)` | Callback estático de drop de GLFW: copia las rutas no nulas recibidas y las encola en el receptor activo. No hace nada si no hay receptor activo, si el conteo es cero o si la lista está vacía. |
| `void encolar(const std::vector<std::string> & rutas)` | Agrega las rutas al final de la cola de pendientes bajo el mutex. |

## [`FileManager/FileManager.h`](../../FunshiEngineGL/src/FileManager/FileManager.h)

### `class FileManager`

Fachada del explorador de archivos del editor. Es dueña del modelo `GestorDeArchivos`, del `FileSystemWatcher` del proyecto y del estado de navegación `FileSelection`; expone las operaciones de archivos (crear, copiar, mover, eliminar), los servicios de portapapeles y drop inyectados por el editor y operaciones nativas estáticas (diálogos de selección, abrir con otra aplicación, listado de directorios y plantillas de scripts).

| Función | Descripción |
|---|---|
| `explicit FileManager(const std::string & pathProyect,const std::string & rootName="FunshiEngine-DATA")` | Construye la fachada para la ruta del proyecto y el nombre de raíz (por defecto `FunshiEngine-DATA` si viene vacío), crea el `GestorDeArchivos` y, si la ruta no está vacía, un `FileSystemWatcher` sobre ella. El vigilante del explorador no avisa por escrituras de contenido: el árbol y la cuadrícula solo muestran rutas. |
| `~FileManager()` | Destructor por defecto: libera el `GestorDeArchivos` y el `FileSystemWatcher` que posee. |
| `FileManager(const FileManager &) = delete` | Constructor de copia eliminado: `FileManager` no se puede copiar. |
| `FileManager & operator =(const FileManager &) = delete` | Operador de asignación por copia eliminado: `FileManager` no se puede copiar. |
| `FileSelection * getSelection()` | Devuelve un puntero al estado de navegación `FileSelection` compartido por los paneles del explorador. |
| `ArbolEnlazado<File * > * getArbol()` | Devuelve el árbol de archivos vigente del `GestorDeArchivos`. |
| `const std::string & getPathProyect() const` | Devuelve la ruta del proyecto que explora y vigila. |
| `const std::string & getRootName() const` | Devuelve el nombre de la carpeta raíz del proyecto. |
| `const std::string & getDisplayRootName() const` | Devuelve el nombre visible de la raíz, o el nombre de raíz si no hay nombre visible. |
| `void setProyecto(const std::string & nuevoPath,const std::string & nuevoRootName,const std::string & nuevoNombreVisible="")` | Cambia la raíz del proyecto explorada. Si solo cambia el nombre visible, lo actualiza; si cambia la ruta o la raíz, crea la carpeta en disco, recrea el `FileSystemWatcher`, reconstruye el árbol, selecciona la carpeta raíz, limpia la navegación diferida e incrementa `contadorCambios`. |
| `void refrescar()` | Rescanea el disco reconstruyendo el árbol si cambió y vuelve a resolver la carpeta visible a partir de `rutaVisible`; si no existe en el árbol nuevo, selecciona la raíz del proyecto. |
| `bool huboCambiosExternos()` | Consulta al `FileSystemWatcher` si hubo cambios en disco hechos fuera del editor y consume la marca. Devuelve `false` si no hay vigilante. |
| `bool crearCarpeta(const std::string & ruta)` | Crea la carpeta de `ruta` delegando en `GestorDeArchivos`. Devuelve `true` si tuvo éxito. |
| `bool eliminarCarpeta(const std::string & ruta)` | Elimina la carpeta de `ruta` delegando en `GestorDeArchivos`. Devuelve `true` si tuvo éxito. |
| `bool eliminarArchivo(const std::string & ruta)` | Elimina el archivo de `ruta` delegando en `GestorDeArchivos`. Devuelve `true` si tuvo éxito. |
| `bool crearArchivo(const std::string & ruta,const std::string & contenido)` | Crea el archivo de `ruta` con el `contenido` dado delegando en `GestorDeArchivos`. Devuelve `true` si tuvo éxito. |
| `bool copiarCarpeta(const std::string & origen,const std::string & destino)` | Copia la carpeta `origen` a `destino` delegando en `GestorDeArchivos`. Devuelve `true` si tuvo éxito. |
| `bool copiarArchivo(const std::string & origen,const std::string & destino)` | Copia el archivo `origen` a `destino` delegando en `GestorDeArchivos`. Devuelve `true` si tuvo éxito. |
| `bool renombrar(const std::string & ruta,const std::string & nuevoNombre)` | Renombra el archivo o carpeta de `ruta` a `nuevoNombre` delegando en `GestorDeArchivos`. Devuelve `true` si tuvo éxito. |
| `bool mover(const std::string & origen,const std::string & destino)` | Mueve un archivo o carpeta a la ruta completa `destino` delegando en `GestorDeArchivos`, que rechaza pisar un destino existente o mover una carpeta dentro de sí misma. Devuelve `true` si tuvo éxito. |
| `void setPortapapeles(IServicioPortapapeles * servicio)` | Inyecta el servicio de portapapeles del sistema (sin tomar posesión); `nullptr` indica que no hay. |
| `IServicioPortapapeles * getPortapapeles() const` | Devuelve el servicio de portapapeles inyectado, o `nullptr` si no hay. |
| `void setReceptorDrop(IServicioDrop * servicio)` | Inyecta el servicio que recibe archivos soltados sobre la ventana (sin tomar posesión); `nullptr` indica que no hay. |
| `IServicioDrop * getReceptorDrop() const` | Devuelve el servicio de drop inyectado, o `nullptr` si no hay. |
| `static std::string nombreUnico(const std::string & carpetaDestino,const std::string & nombre)` | Devuelve un nombre libre en `carpetaDestino` para `nombre`: el mismo si no existe, o `cuerpo (N)extensión` con el primer N libre entre 1 y 9999. Devuelve el nombre original si está vacío o si no encuentra ninguno libre. |
| `Carpeta * buscarCarpetaPorRuta(const std::string & ruta)` | Busca en preorden, en el árbol vigente, la carpeta con esa ruta completa. Devuelve `nullptr` si el árbol está vacío o la ruta no existe en él. |
| `static std::string seleccionarCarpetaSistema()` | Abre el diálogo nativo de selección de carpeta (`SHBrowseForFolderA` en Windows, `zenity` en Linux) y bloquea hasta que se cierra. Devuelve la ruta elegida o una cadena vacía si se canceló. |
| `static std::string seleccionarArchivoSistema()` | Abre el diálogo nativo de selección de archivo (`GetOpenFileNameA` en Windows, `zenity` en Linux) y bloquea hasta que se cierra. Devuelve la ruta elegida o una cadena vacía si se canceló. |
| `static bool abrirConAppPredeterminada(const std::string & ruta)` | Abre la ruta con la aplicación predeterminada del sistema: `ShellExecuteA` en Windows, o doble `fork` y `execl` de `xdg-open` sin shell en Linux. Devuelve `false` si falla el lanzamiento. |
| `static bool abrirConAppExterna(const std::string & app,const std::string & ruta)` | Lanza el ejecutable `app` pasándole `ruta` como argumento (`ShellExecuteA` en Windows, doble `fork` y `execvp` sin shell en Linux, cerrando los descriptores heredados). Devuelve `false` si algún argumento está vacío, si `app` es una ruta no ejecutable o si falla el lanzamiento. |
| `static bool listarDirectorio(const std::string & path,std::vector<EntradaDirectorio> & salida)` | Vacía `salida` y la llena con una `EntradaDirectorio` por cada elemento de la carpeta, omitiendo enlaces simbólicos y entradas con error. Devuelve `false` si la carpeta no se puede abrir. |
| `static std::filesystem::file_time_type mtimeDirectorio(const std::string & path)` | Devuelve la fecha de última escritura del directorio, o el valor por defecto (época) si no se puede leer. |
| `static bool esDirectorio(const std::string & path)` | Indica si la ruta es un directorio existente en disco. |
| `static std::string plantillaScript(const std::string & clase,bool esJava)` | Devuelve la plantilla de script Java si `esJava` es verdadero o la de C++ en caso contrario, delegando en `plantillaScriptLenguaje`. |
| `static std::string plantillaScriptLenguaje(const std::string & clase,const std::string & lenguaje)` | Devuelve el código fuente inicial de un script para el lenguaje indicado (`rust`/`rs`, `kotlin`/`kt`, `java`, o C++ por defecto) usando `clase` como nombre de la clase; la plantilla C++ usa las macros `FUNSHI_NOMBRE_CLASE` y `FUNSHI_CREAR_COMPORTAMIENTO`. |

### `struct FileManager::EntradaDirectorio`

Entrada de un listado de directorio que dibuja el grid del explorador: nombre, ruta completa, si es carpeta y extensión (con el punto, vacía en carpetas).

## [`FileManager/FileManager.cpp`](../../FunshiEngineGL/src/FileManager/FileManager.cpp)

### Funciones libres e internas

| Función | Descripción |
|---|---|
| `Carpeta * buscarPreOrden(ArbolEnlazado<File * > * arbol,Position<File * > * current,const std::string & ruta)` | Recorre en preorden el árbol de archivos desde `current` y devuelve la primera `Carpeta` cuya ruta completa (raíz + nombre) es igual a `ruta`, comparando como `std::filesystem::path`. Devuelve `nullptr` si no la encuentra o si el nodo coincidente no es una carpeta. |
| `std::unique_ptr<FileSystemWatcher> crearVigilanteArbol(const std::string & raiz)` | Crea el `FileSystemWatcher` del explorador sobre `raiz`, con el intervalo por defecto y sin vigilar la escritura del contenido de los archivos. |

## [`FileManager/FileSelection.h`](../../FunshiEngineGL/src/FileManager/FileSelection.h)

### `struct FileSelection`

Estado de navegación compartido entre los paneles de árbol y de contenido del explorador: carpeta visible y su ruta, ruta de navegación diferida que se aplica en el frame siguiente, contador de cambios que fuerza el rescaneo del árbol y bandera que pide crear un script nuevo.

## [`FileManager/FileSystemWatcher.h`](../../FunshiEngineGL/src/FileManager/FileSystemWatcher.h)

### `class FileSystemWatcher`

Vigila el directorio del proyecto para detectar cambios hechos fuera del editor. En Linux usa un único descriptor `inotify` no bloqueante con un watch por carpeta, drenado desde el hilo de la GUI; en otras plataformas compara el `mtime` de la raíz cada `intervalo` (3 s por defecto). Con `vigilarContenido` en `false`, la escritura del contenido de un archivo (`IN_MODIFY`) no cuenta como cambio; el polling no depende de esa opción.

| Función | Descripción |
|---|---|
| `explicit FileSystemWatcher(const std::string & raiz,std::chrono::milliseconds intervalo=INTERVALO_POLLING_DEFECTO,bool vigilarContenido=true)` | Construye el vigilante para `raiz`. En Linux abre `inotify` en modo no bloqueante y agrega watches a toda la rama (queda inactivo con `fd_ == -1` si falla); en otras plataformas guarda el intervalo y el `mtime` actual de la raíz. Con `vigilarContenido` en `false` la máscara de `inotify` deja fuera `IN_MODIFY`. |
| `~FileSystemWatcher()` | Destructor: cierra el descriptor de `inotify` si está abierto. |
| `FileSystemWatcher(const FileSystemWatcher &) = delete` | Constructor de copia eliminado: `FileSystemWatcher` no se puede copiar. |
| `FileSystemWatcher & operator =(const FileSystemWatcher &) = delete` | Operador de asignación por copia eliminado: `FileSystemWatcher` no se puede copiar. |
| `bool huboCambiosYConsumir()` | En Linux drena los eventos de `inotify` y devuelve `true` si hubo cambios, borrando la marca. En otras plataformas, cuando pasó el intervalo, compara el `mtime` de la raíz con el anterior y devuelve `true` si cambió. |
| `bool tieneVigilanciaNativa() const` | Indica si hay un descriptor de `inotify` activo. |
| `bool vigilaContenido() const` | Indica si la escritura del contenido de un archivo cuenta como cambio. |
| `void aplicarVigilanciaRecursiva()` | Agrega watches a la carpeta raíz y a todas sus subcarpetas. |
| `void agregarWatch(const std::string & rutaCarpeta)` | En Linux agrega un watch de `inotify` sobre la carpeta con la máscara de creación, borrado y movimiento, más la de modificación de contenido si `vigilarContenido` está activo, y registra el descriptor de watch asociado a la ruta. |
| `void agregarWatchRama(const std::string & raizRama)` | Agrega un watch a la carpeta y recorre recursivamente sus subdirectorios agregando uno a cada uno. No hace nada si la ruta está vacía o no hay descriptor activo. |
| `void leerEventos()` | Lee todos los eventos disponibles del descriptor de `inotify`: marca que hubo cambios, elimina los watches que el kernel descartó y agrega watches a las carpetas recién creadas; un desborde de la cola también cuenta como cambio. |

## [`FileManager/Portapapeles/IServicioPortapapeles.h`](../../FunshiEngineGL/src/FileManager/Portapapeles/IServicioPortapapeles.h)

### `class IServicioPortapapeles`

Interfaz del portapapeles de archivos del sistema operativo: informa qué archivos y carpetas hay copiados fuera del editor y si el portapapeles se puede consultar. `PortapapelesSistema` la implementa para la plataforma anfitriona.

| Función | Descripción |
|---|---|
| `virtual ~IServicioPortapapeles() = default` | Destructor virtual por defecto. |
| `virtual std::vector<std::string> archivosEnPortapapeles() const = 0` | Método virtual puro: devuelve las rutas absolutas de los archivos y carpetas del portapapeles del sistema, o un vector vacío si no hay. |
| `virtual bool disponible(std::string * motivo=nullptr) const = 0` | Método virtual puro: indica si el portapapeles del sistema se puede consultar; si no, puede escribir la explicación en `motivo` cuando no es nulo. |

## [`FileManager/Portapapeles/PortapapelesParsers.h`](../../FunshiEngineGL/src/FileManager/Portapapeles/PortapapelesParsers.h)

### Funciones libres e internas

| Función | Descripción |
|---|---|
| `inline std::string decodificarPorcentajes(const std::string & texto)` | Decodifica las secuencias `%XX` de una URI a bytes; un `%` que no va seguido de dos dígitos hexadecimales se copia tal cual. |
| `inline std::string utf16aUtf8(const std::u16string & entrada)` | Convierte una cadena UTF-16 a UTF-8, combinando pares sustitutos y reemplazando los sustitutos sueltos por U+FFFD. |
| `inline std::string recortar(const std::string & texto)` | Devuelve el texto sin espacios ni tabuladores al principio y al final. |
| `inline std::string rutaDesdeUri(const std::string & uri)` | Convierte una URI `file://` en una ruta del sistema decodificando los porcentajes y quitando la barra antes de una letra de unidad. Devuelve una cadena vacía si no es una URI de archivo o si apunta a un host distinto de `localhost`. |
| `inline std::vector<std::string> parsearUriList(const std::string & texto)` | Interpreta un `text/uri-list` (una URI por línea) y devuelve las rutas de las líneas que son URIs `file://` válidas, descartando el resto. |
| `inline bool esRutaAbsoluta(const std::string & ruta)` | Indica si la ruta es absoluta: empieza con `/` o `\`, o tiene forma de unidad de Windows `X:\` o `X:/`. |
| `inline std::vector<std::string> parsearRutasSeparadas(const std::string & texto)` | Interpreta un texto con una ruta por línea y devuelve solo las rutas absolutas, recortadas y sin retorno de carro. |
| `inline std::vector<std::string> parsearDropFiles(const unsigned char * datos,std::size_t tam)` | Interpreta un bloque `DROPFILES` de Windows (contenido de `CF_HDROP`): lee el desplazamiento de la lista y la bandera de texto ancho de la cabecera de 20 bytes y devuelve las rutas ANSI o UTF-16 (convertidas a UTF-8) hasta el doble nulo. Devuelve un vector vacío si los datos son nulos o demasiado cortos. |

## [`FileManager/Portapapeles/PortapapelesSistema.h`](../../FunshiEngineGL/src/FileManager/Portapapeles/PortapapelesSistema.h)

### `class PortapapelesSistema`

Implementación de `IServicioPortapapeles` para la plataforma anfitriona. En Windows lee el formato `CF_HDROP`; en Linux lee el texto del portapapeles de GLFW a través de la ventana e interpreta URIs o rutas planas; en Android no informa archivos.

| Función | Descripción |
|---|---|
| `explicit PortapapelesSistema(void * ventana=nullptr)` | Construye el servicio guardando la ventana (`GLFWwindow*` como handle opaco) a través de la cual se consulta el portapapeles en Linux. |
| `PortapapelesSistema(const PortapapelesSistema &) = delete` | Constructor de copia eliminado: `PortapapelesSistema` no se puede copiar. |
| `PortapapelesSistema & operator =(const PortapapelesSistema &) = delete` | Operador de asignación por copia eliminado: `PortapapelesSistema` no se puede copiar. |
| `std::vector<std::string> archivosEnPortapapeles() const override` | Devuelve las rutas de archivos del portapapeles: en Windows desde `CF_HDROP`; en Linux interpreta el texto como `text/uri-list` y, si no hay URIs, como rutas absolutas separadas por líneas; en Android devuelve un vector vacío. |
| `bool disponible(std::string * motivo=nullptr) const override` | Indica si el portapapeles se puede consultar: en Windows si hay formato `CF_HDROP`; en Linux si hay ventana asociada (si no, escribe el motivo); en Android siempre `false`. |
| `~PortapapelesSistema() = default` | Destructor por defecto. |

## [`FileManager/Portapapeles/PortapapelesSistema.cpp`](../../FunshiEngineGL/src/FileManager/Portapapeles/PortapapelesSistema.cpp)

### Funciones libres e internas

| Función | Descripción |
|---|---|
| `std::vector<std::string> leerPortapapelesWindows(std::string * motivo)` | En Windows abre el portapapeles, lee el bloque `CF_HDROP` y lo interpreta con `parsearDropFiles`. Devuelve un vector vacío si no hay archivos o si el portapapeles está ocupado, caso en que escribe la explicación en `motivo`. |
| `bool hayPortapapelesWindows(std::string * motivo)` | En Windows indica si el portapapeles tiene el formato `CF_HDROP` disponible. |

## [`FileManager/Procesos/Proceso.h`](../../FunshiEngineGL/src/FileManager/Procesos/Proceso.h)

### Funciones libres e internas

| Función | Descripción |
|---|---|
| `inline std::string citar(const std::string & ruta)` | Encierra un argumento entre comillas para la línea de comandos de Windows: escapa las comillas internas como `\"` y duplica solo las barras invertidas finales. |
| `inline std::string lineaDeArgumentos(const std::vector<std::string> & argv)` | Devuelve la línea de comandos de Windows formada por cada argumento citado con `citar` y separado por un espacio. |
| `inline bool esScriptBatchWindows(const std::string & ejecutable)` | Indica si el ejecutable termina en `.bat` o `.cmd`, sin distinguir mayúsculas. |
| `inline std::string lineaParaEjecutableWindows(const std::vector<std::string> & argv)` | Construye la línea de comandos para `CreateProcessW`; si el ejecutable es un script batch la envuelve en `cmd.exe /d /s /c "..."`. |
| `int ejecutar(const std::vector<std::string> & argv,const std::string & log=std::string (),const std::string & cwd=std::string (),const std::vector<std::pair<std::string,std::string>> & entornoExtra={},bool truncarLog=true,const std::string & stdinArchivo=std::string ())` | Lanza `argv[0]` con sus argumentos sin shell (`CreateProcessW` o `fork`+`execvp`) y bloquea hasta que termina, con log opcional de stdout/stderr, directorio de trabajo, variables de entorno extra y stdin desde archivo. Devuelve el código de salida, o -1 (127 si falla el `exec` en POSIX) si no arrancó. |
| `int ejecutarConBloque(const std::vector<std::string> & argv,const std::wstring & bloqueEntorno,const std::string & log=std::string (),const std::string & cwd=std::string ())` | Solo Windows: como `ejecutar` pero con un bloque de entorno UTF-16 completo ya construido. Devuelve el código de salida, o -1 si `argv` está vacío o no arrancó. |
| `int ejecutarCmdCrudo(const std::string & receta,const std::string & log)` | Solo Windows: lanza `cmd.exe` con la receta tal cual, sin citarla, redirige la salida al log y espera a que termine. Devuelve el código de salida o -1 si no arrancó. |

## [`FileManager/Procesos/Proceso.cpp`](../../FunshiEngineGL/src/FileManager/Procesos/Proceso.cpp)

### Funciones libres e internas

| Función | Descripción |
|---|---|
| `std::wstring ancho(const std::string & texto)` | En Windows convierte una cadena de bytes a `std::wstring` con la página de códigos activa (`CP_ACP`). Devuelve una cadena vacía si la entrada está vacía o la conversión falla. |
| `std::wstring bloqueConExtra(const std::vector<std::pair<std::string,std::string>> & entornoExtra)` | En Windows arma un bloque de entorno UTF-16 con las variables del proceso actual más las de `entornoExtra` (que sobrescriben), ordenado alfabéticamente y terminado en doble nulo, listo para `CreateProcessW`. |
| `int lanzar(const std::wstring & linea,const std::string & log,const std::string & cwd,const wchar_t * bloque,bool truncarLog,const std::string & stdinArchivo=std::string ())` | En Windows lanza la línea de comandos con `CreateProcessW` sin ventana, redirigiendo stdin desde `stdinArchivo` (o `NUL`) y stdout/stderr al archivo de log (truncado o en modo agregar), y bloquea hasta que termina. Devuelve el código de salida, o -1 si no pudo abrir los archivos o arrancar el proceso. |
