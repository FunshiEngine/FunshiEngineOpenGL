# Referencia de API — Toolchains

**Español** · [English](Toolchains.en.md) · [Português](Toolchains.pt.md) · [Русский](Toolchains.ru.md) · [Deutsch](Toolchains.de.md) · [日本語](Toolchains.ja.md)

Gestión de las herramientas externas que usa el motor para exportar, compilar scripts y probar en Android. Detecta en disco y en el `PATH` el JDK, el SDK y NDK de Android, Gradle, Kotlin, Rust, el emulador y scrcpy, los descarga e instala en la carpeta `Toolchains` de los datos del motor en hilos de fondo con registro y verificación de espacio, y lanza el emulador, scrcpy o el despliegue de APK.

Cada archivo de `FunshiEngineGL/src/` aparece con sus clases, structs, uniones y enums; debajo de cada tipo, una tabla con todas sus funciones miembro. Las funciones que no pertenecen a un tipo (libres, de un namespace o internas del archivo) se listan al final de cada archivo.

## [`Toolchains/CatalogoToolchains.h`](../../FunshiEngineGL/src/Toolchains/CatalogoToolchains.h)

### `enum IdToolchain`

Identificador de cada toolchain gestionable: `AndroidExport`, `EscritorioNativo`, `ScriptingJava`, `ScriptingKotlin`, `ScriptingRust`, `AndroidEmulator` y `Scrcpy`; `Total` indica la cantidad.

### `enum CategoriaToolchain`

Categoría de un toolchain en la interfaz: `Exportacion`, `Scripting` o `PruebasYEntorno`.

### `enum EstadoToolchain`

Estado de instalación de un toolchain: `NoInstalado`, `Incompleto` o `Listo`.

### `struct SubDependenciaToolchain`

Componente individual que requiere un toolchain: nombre, si está instalado, si es obligatorio, ruta encontrada y una descripción breve.

### `struct EstadoSistemaToolchain`

Resultado del escaneo de un toolchain: identificador, clave, título, descripción, licencia, categoría, estado, resumen, ruta base, ruta del log, espacio requerido en MB, si puede instalarse o actualizarse desde el motor y la lista de subdependencias.

### `struct ResultadoEspacioDisco`

Resultado de verificar el espacio en disco: si pudo consultarse, si alcanza, MB disponibles y requeridos, ruta consultada y mensaje para el usuario.

### `struct DispositivoAndroid`

Dispositivo Android listado por `adb`: número de serie, estado (`device`, `offline`, `unauthorized`), modelo y si es un emulador.

### Funciones libres e internas

| Función | Descripción |
|---|---|
| `inline const char * claveDeToolchain(IdToolchain id)` | Devuelve la clave textual del toolchain (`android`, `desktop`, `java`, `kotlin`, `rust`, `emulator` o `scrcpy`), o `desconocido`. |
| `inline bool toolchainDesdeClave(const std::string & clave,IdToolchain & out)` | Interpreta una clave de toolchain, con alias como `android_export`, `jdk`, `kotlinc`, `rustc` o `avd`, y la escribe en `out`. Devuelve `false` si no se reconoce. |
| `inline const char * textoEstadoToolchain(EstadoToolchain e)` | Devuelve el texto legible del estado: `No instalado`, `Incompleto` o `Listo`. |
| `inline std::uint64_t espacioRequeridoMBDeToolchain(IdToolchain id)` | Devuelve el espacio libre mínimo recomendado en MB para descargar y extraer el toolchain (0 para el de escritorio). |
| `inline std::string formatearTamanoMB(std::uint64_t mb)` | Formatea una cantidad de MB como texto: en GB con un decimal desde 1024 MB, o en MB por debajo. |

## [`Toolchains/ConsultaDispositivosAdb.h`](../../FunshiEngineGL/src/Toolchains/ConsultaDispositivosAdb.h)

### `class ConsultaDispositivosAdb`

Corre la consulta de dispositivos (`adb devices`) en `MotorHilos` y deja el resultado para que la ventana lo recoja en un cuadro posterior. Un pedido hecho mientras otra consulta corre no lanza una segunda en paralelo: la que está en curso se repite al terminar, de modo que el último resultado recogido es posterior al último pedido. Si el pool no acepta la tarea, la consulta corre en el hilo que la pide.

| Función | Descripción |
|---|---|
| `explicit ConsultaDispositivosAdb(Consulta consulta,MotorHilos * hilos=nullptr)` | Guarda la función que lista los dispositivos y el pool donde correrla; con `hilos` nulo usa `MotorHilos::compartido()`. |
| `ConsultaDispositivosAdb(const ConsultaDispositivosAdb &) = delete` | Constructor de copia eliminado: `ConsultaDispositivosAdb` no se puede copiar. |
| `ConsultaDispositivosAdb & operator =(const ConsultaDispositivosAdb &) = delete` | Operador de asignación por copia eliminado: `ConsultaDispositivosAdb` no se puede copiar. |
| `void solicitar()` | Pide una consulta nueva: si hay una en curso, marca que se repita al terminar; si no, la encola en el pool o, si no se puede encolar, la corre en el acto. |
| `bool recoger(std::vector<DispositivoAndroid> & destino)` | Si llegó un resultado que todavía no se recogió, lo mueve a `destino` y devuelve `true`; si no, deja `destino` como estaba y devuelve `false`. |
| `bool enCurso() const` | Indica si hay una consulta pedida que todavía no terminó. |
| `bool huboResultado() const` | Indica si ya se recogió al menos un resultado. |
| `static void correr(const std::shared_ptr<Estado> & estado,const Consulta & consulta)` | Corre la consulta y publica el resultado bajo el mutex del estado; si mientras tanto llegó otro pedido, la vuelve a correr antes de soltar la marca de consulta en curso. |

### `struct ConsultaDispositivosAdb::Estado`

Estado compartido entre `ConsultaDispositivosAdb` y la tarea del pool: mutex, marcas de consulta en curso, repetición pendiente, resultado nuevo y resultado ya recogido, y los dispositivos del último resultado.

## [`Toolchains/GestorToolchains.h`](../../FunshiEngineGL/src/Toolchains/GestorToolchains.h)

### `class GestorToolchains`

Gestor de toolchains: detecta el estado de cada toolchain, resuelve las rutas de `adb`, el emulador, scrcpy, `sdkmanager` y `avdmanager`, verifica el espacio en disco e instala o actualiza cada toolchain en un hilo propio, permitiendo varias instalaciones simultáneas con progreso, cancelación y log por toolchain. Serializa con mutex el acceso a las carpetas compartidas del JDK y del SDK de Android y expone una instancia global.

| Función | Descripción |
|---|---|
| `GestorToolchains()` | Crea el gestor usando como raíz el directorio de toolchains de `ProjectPaths`. |
| `explicit GestorToolchains(std::string raizToolchains)` | Crea el gestor con la raíz de toolchains indicada e inicializa cada slot de tarea con su toolchain. |
| `~GestorToolchains()` | Pide cancelar todas las tareas y espera a que terminen sus hilos. |
| `GestorToolchains(const GestorToolchains &) = delete` | Constructor de copia eliminado: `GestorToolchains` no se puede copiar. |
| `GestorToolchains & operator =(const GestorToolchains &) = delete` | Operador de asignación por copia eliminado: `GestorToolchains` no se puede copiar. |
| `static GestorToolchains & global()` | Devuelve la instancia global del gestor, creada la primera vez. |
| `const std::string & raizToolchains() const` | Devuelve la carpeta raíz donde se instalan los toolchains. |
| `std::vector<EstadoSistemaToolchain> escanearTodo() const` | Escanea los siete toolchains y devuelve su estado. |
| `EstadoSistemaToolchain escanear(IdToolchain id) const` | Detecta de forma sincrónica en disco y en el `PATH` las subdependencias del toolchain, completa título, descripción, licencia, categoría, rutas y resumen, calcula el estado y el espacio requerido para instalarlo o actualizarlo. |
| `std::string rutaAdb() const` | Devuelve la ruta de `adb` en `platform-tools` del SDK o en el `PATH`, o una cadena vacía. |
| `std::string rutaEmulator() const` | Devuelve la ruta del ejecutable del emulador en el SDK o en el `PATH`, o una cadena vacía. |
| `std::string rutaScrcpy() const` | Devuelve la ruta de scrcpy en la carpeta `scrcpy` gestionada o en el `PATH`, o una cadena vacía. |
| `std::string rutaSdkManager() const` | Devuelve la ruta de `sdkmanager` dentro de `cmdline-tools` del SDK o en el `PATH`, o una cadena vacía. |
| `std::string rutaAvdManager() const` | Devuelve la ruta de `avdmanager` dentro de `cmdline-tools` del SDK o en el `PATH`, o una cadena vacía. |
| `std::string rutaAvdHome() const` | Devuelve la carpeta de dispositivos virtuales `android/avd` dentro de la raíz de toolchains. |
| `std::string rutaLogDe(IdToolchain id) const` | Devuelve la ruta del archivo de log de descargas del toolchain: `logs/descarga_<clave>.log` dentro de la raíz. |
| `std::string leerLogDe(IdToolchain id,std::size_t maxBytes=65536) const` | Devuelve como máximo los últimos `maxBytes` del log del toolchain, o una cadena vacía si no existe. |
| `bool limpiarLogDe(IdToolchain id) const` | Vacía el archivo de log del toolchain si existe; devuelve `false` si no se pudo truncar. |
| `static std::uint64_t espacioRequeridoMB(IdToolchain id)` | Devuelve el espacio recomendado en MB para el toolchain según el catálogo. |
| `std::uint64_t espacioRequeridoParaInstalacionMB(IdToolchain id,bool actualizar=false) const` | Estima el espacio en MB que requiere instalar o actualizar el toolchain según lo que ya está presente (JDK, herramientas, plataforma 34, NDK, Gradle o imagen de sistema). |
| `std::uint64_t espacioLibreMB() const` | Devuelve los MB libres en el disco de la raíz de toolchains, o 0 si no se pudo consultar. |
| `static ResultadoEspacioDisco verificarEspacioEnRuta(const std::string & ruta,std::uint64_t requeridoMB)` | Consulta el espacio disponible en el disco de `ruta` (o del primer ancestro existente) y lo compara con `requeridoMB`, armando el mensaje correspondiente; si no se puede consultar, devuelve el resultado como no verificado y suficiente. |
| `ResultadoEspacioDisco verificarEspacioPara(IdToolchain id,bool actualizar=false) const` | Verifica que haya espacio para instalar el toolchain sumando lo reservado por las otras instalaciones activas. |
| `static std::vector<DispositivoAndroid> parsearSalidaAdbDevices(const std::string & salida)` | Interpreta la salida de `adb devices -l` y devuelve los dispositivos con serie, estado, modelo y si son emuladores, ignorando encabezados y líneas de servicio. |
| `std::vector<DispositivoAndroid> listarDispositivosAdb() const` | Ejecuta `adb devices -l` volcando la salida en un temporal propio de la llamada dentro de `logs` (con el id del proceso y una secuencia), lo borra tras leerlo y devuelve los dispositivos encontrados; devuelve una lista vacía si no hay `adb` o el comando falla. |
| `bool iniciarInstalacion(IdToolchain id,bool actualizar=false)` | Inicia en un hilo nuevo la instalación o actualización del toolchain, reservando el espacio estimado y registrando el resultado en su log y en su estado. Devuelve `false` si el identificador no es válido o ya hay una tarea activa para él. |
| `bool instalarSincronico(IdToolchain id,bool actualizar,std::string & mensajeOut,std::vector<std::string> * logOut=nullptr)` | Inicia la instalación, espera a que termine y devuelve si tuvo éxito, con el mensaje final en `mensajeOut` y opcionalmente las líneas de log en `logOut`. |
| `void cancelarTarea()` | Marca todas las tareas para que se cancelen. |
| `void cancelarTarea(IdToolchain id)` | Marca la tarea del toolchain indicado para que se cancele. |
| `EstadoTarea estadoTarea(IdToolchain id) const` | Devuelve una copia del estado de la tarea del toolchain, leída bajo el mutex. |
| `std::vector<EstadoTarea> estadosTareas() const` | Devuelve el estado de las tareas activas o terminadas. |
| `bool tieneTareaActiva(IdToolchain id) const` | Devuelve `true` si hay una tarea activa para el toolchain. |
| `bool tieneAlgunaTareaActiva() const` | Devuelve `true` si hay alguna tarea activa. |
| `std::size_t cantidadTareasActivas() const` | Devuelve la cantidad de tareas activas. |
| `std::uint64_t espacioReservadoActivoMB() const` | Devuelve la suma del espacio reservado en MB por las tareas activas. |
| `bool lanzarEmulador(const std::string & avd=kNombreAvdPorDefecto,std::string * errorOut=nullptr)` | Lanza en segundo plano el emulador con el dispositivo virtual indicado, ajustando antes su `config.ini` (partición de datos de 2048 MB y GPU activada) y redirigiendo la salida a un log. Devuelve `false` con el motivo en `errorOut` si el emulador no está instalado. |
| `bool lanzarScrcpy(const std::string & serial=std::string (),std::string * errorOut=nullptr)` | Lanza scrcpy en segundo plano, opcionalmente para el dispositivo `serial` y con la ruta de `adb` en el entorno. Devuelve `false` con el motivo en `errorOut` si no está instalado. |
| `bool desplegarApkEnDispositivo(const std::string & rutaApk,const std::string & packageName,const std::string & serial,std::string & mensajeOut)` | Instala el APK con `adb install -r` en el dispositivo indicado y, si hay nombre de paquete, lanza su `MainActivity`. Devuelve `false` con el motivo en `mensajeOut` si no hay `adb`, no existe el APK o la instalación falla. |
| `static std::string urlAndroidCmdlineTools()` | Devuelve la URL de descarga de las Android Command-Line Tools para la plataforma actual. |
| `static std::string urlGradlePortable()` | Devuelve la URL de descarga de Gradle 8.7. |
| `static std::string urlJdk17Portable()` | Devuelve la URL de descarga del JDK 17 de Adoptium para la plataforma actual. |
| `static std::string urlKotlinPortable()` | Devuelve la URL de descarga del compilador de Kotlin 2.0.21. |
| `static std::string urlScrcpyPortable()` | Devuelve la URL de descarga de scrcpy 5.0.1 para la plataforma actual. |
| `static std::size_t indiceDe(IdToolchain id)` | Devuelve el índice del slot del toolchain, o 0 si está fuera de rango. |
| `void unirHilo(IdToolchain id)` | Espera a que termine el hilo del toolchain, si existe, sin mantener el mutex durante la espera. |
| `void unirTodosLosHilos()` | Espera a que terminen todos los hilos de instalación, sin mantener el mutex durante la espera. |
| `bool cancelado(IdToolchain id) const` | Devuelve `true` si se pidió cancelar la tarea del toolchain. |
| `void registrarLog(IdToolchain id,const std::string & linea)` | Agrega una línea al log en memoria de la tarea, conservando las últimas 200. |
| `void registrarLogArchivo(IdToolchain id,const std::string & logPath,const std::string & linea)` | Agrega la línea al log en memoria y la anexa al archivo de log, creando su carpeta si hace falta. |
| `void iniciarArchivoLog(const std::string & logPath,IdToolchain id,bool actualizar)` | Anexa al archivo de log un encabezado con la fecha y hora local, el tipo de operación y la clave del toolchain. |
| `void actualizarProgreso(IdToolchain id,float p,const std::string & etapa)` | Actualiza bajo el mutex el progreso, limitado a [0, 1], y la etapa de la tarea. |
| `bool ejecutarReceta(IdToolchain id,bool actualizar,std::string & errorOut)` | Verifica el espacio en disco y ejecuta la instalación correspondiente al toolchain. Devuelve `false` con el motivo en `errorOut` para el toolchain de escritorio, uno desconocido o si no hay espacio suficiente. |
| `bool instalarJdk17(IdToolchain origen,std::string & errorOut)` | Descarga y extrae el JDK 17 en la carpeta `jdk`, esperando si otra instalación del JDK tiene el mutex; si se pide como prerrequisito y el JDK ya está disponible, no hace nada. Devuelve `false` con el motivo si se cancela o falla la descarga o la extracción. |
| `bool instalarAndroidExport(IdToolchain origen,bool actualizar,std::string & errorOut)` | Instala el toolchain de Android: asegura el JDK 17 y, con el mutex del SDK, descarga las Command-Line Tools si faltan o se actualiza y ejecuta `sdkmanager` con plataforma 34, build-tools, NDK, CMake y platform-tools (o `--update`); luego instala Gradle 8.7. Devuelve `false` con el motivo si algún paso falla. |
| `bool instalarKotlin(std::string & errorOut)` | Descarga y extrae el compilador de Kotlin en la carpeta `kotlin`. Devuelve `false` con el motivo si falla la descarga o la extracción. |
| `bool instalarRust(bool actualizar,std::string & errorOut)` | Al actualizar ejecuta `rustup update`; si no corresponde o falla, descarga el instalador oficial de rustup y lo ejecuta con el toolchain estable. Devuelve `false` con el motivo si la instalación falla. |
| `bool instalarAndroidEmulator(bool actualizar,std::string & errorOut)` | Instala la base del SDK si falta, ejecuta `sdkmanager` con platform-tools, el emulador y la imagen de sistema Android 34 bajo el mutex del SDK y crea con `avdmanager` el dispositivo virtual por defecto si no existe. Devuelve `false` con el motivo si algún paso falla. |
| `bool instalarScrcpy(std::string & errorOut)` | Descarga y extrae scrcpy en la carpeta `scrcpy`. Devuelve `false` con el motivo si falla la descarga o la extracción. |
| `bool descargarArchivo(IdToolchain id,const std::string & url,const std::string & destino,const std::string & logPath,std::string & errorOut)` | Descarga `url` en `destino` con `curl`, registrando el progreso en el log; si falla borra el archivo parcial. Devuelve `false` con el motivo y el final del log si se canceló o la descarga falló. |
| `bool extraerArchivo(IdToolchain id,const std::string & archivo,const std::string & dirDestino,const std::string & logPath,std::string & errorOut)` | Extrae el archivo en `dirDestino` con `unzip` o `tar` según la plataforma y la extensión. Devuelve `false` con el motivo si se canceló o la extracción falló. |
| `bool ejecutarSdkManager(IdToolchain id,const std::vector<std::string> & paquetes,const std::string & logPath,std::string & errorOut)` | Acepta las licencias del SDK y ejecuta `sdkmanager` con los paquetes indicados sobre la carpeta `android` gestionada, con `ANDROID_HOME` y `JAVA_HOME` configurados. Devuelve `false` con el motivo si se canceló, no hay `sdkmanager` o el comando falla. |

### `struct GestorToolchains::EstadoTarea`

Estado de la tarea de instalación de un toolchain: si está activa o terminada, si tuvo éxito, el toolchain, el progreso entre 0 y 1, la etapa actual, el mensaje final y las últimas líneas de log.

### `struct GestorToolchains::SlotTarea`

Espacio de tarea por toolchain: su estado, la bandera atómica de cancelación, el hilo de instalación y el espacio reservado.

## [`Toolchains/GestorToolchains.cpp`](../../FunshiEngineGL/src/Toolchains/GestorToolchains.cpp)

### Funciones libres e internas

| Función | Descripción |
|---|---|
| `long pidActualToolchains()` | Devuelve el identificador del proceso actual (`_getpid` en Windows, `getpid` en los demás sistemas). |
| `std::string buscarEjecutableEnPath(const std::vector<const char * > & nombres)` | Busca en cada directorio de la variable `PATH` el primer archivo con alguno de los nombres dados y devuelve su ruta, o una cadena vacía si no lo encuentra. |
| `std::string buscarBinarioRecursivo(const fs::path & raiz,const std::vector<const char * > & nombres,int maxProfundidad=3)` | Busca un archivo con alguno de los nombres en `raiz` o en su carpeta `bin`, y si no recursivamente en sus subcarpetas hasta `maxProfundidad` niveles; devuelve la ruta o una cadena vacía. |
| `std::string leerTextoArchivo(const fs::path & p)` | Devuelve el contenido completo de un archivo de texto, o una cadena vacía si no se puede abrir. |
| `EstadoToolchain resumirEstado(const std::vector<SubDependenciaToolchain> & subs)` | Resume el estado a partir de las subdependencias obligatorias: `Listo` si están todas (o no hay ninguna), `NoInstalado` si no hay ninguna instalada e `Incompleto` en otro caso. |
| `bool tieneImagenSistemaAndroid34(const std::string & sdk)` | Devuelve `true` si el SDK contiene la imagen de sistema Android 34 `google_apis` x86_64. |
| `std::string buscarAndroidSdk(const fs::path & tcRoot)` | Devuelve la carpeta `android` gestionada dentro de `tcRoot` si contiene plataformas o herramientas del SDK; si no, la raíz del SDK que detecta `ExportadorAndroid`. |
| `std::string buscarNdkEn(const fs::path & sdk)` | Devuelve la carpeta de la versión más alta, por orden alfabético, dentro de la carpeta `ndk` del SDK, o una cadena vacía si no hay ninguna. |
| `std::string buscarJdk(const fs::path & tcRoot)` | Busca `javac` en la carpeta `jdk` gestionada, luego en `JAVA_HOME` y por último en el `PATH`; devuelve su ruta o una cadena vacía. |
| `std::string buscarGradle(const fs::path & tcRoot)` | Busca el ejecutable de Gradle en la carpeta `gradle` gestionada y luego en el `PATH`; devuelve su ruta o una cadena vacía. |

## [`Toolchains/InstaladorToolchains.cpp`](../../FunshiEngineGL/src/Toolchains/InstaladorToolchains.cpp)

### Funciones libres e internas

| Función | Descripción |
|---|---|
| `std::string leerLogFinal(const fs::path & p)` | Devuelve los últimos 1200 caracteres de un archivo de log, o una cadena vacía si no se puede abrir. |
| `std::string detectarJdkGestionado(const fs::path & tcRoot)` | Devuelve la carpeta del JDK gestionado dentro de `jdk` (o de su primera subcarpeta) que contiene `bin/javac`, o una cadena vacía si no existe. |
