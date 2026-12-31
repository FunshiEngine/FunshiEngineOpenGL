# Referencia de API — Exportador

**Español** · [English](Exportador.en.md) · [Português](Exportador.pt.md) · [Русский](Exportador.ru.md) · [Deutsch](Exportador.de.md) · [日本語](Exportador.ja.md)

Exportación de proyectos del editor como juegos independientes para Linux, Windows (nativo o cruzado con MinGW) y Android. Genera y compila un proyecto CMake o Gradle con el runtime del motor, descubre y precompila los scripts del proyecto, copia escenas, assets y dependencias, aplica icono y firma digital y escribe el manifiesto `JuegoExportado.json` con el que arranca el juego.

Cada archivo de `FunshiEngineGL/src/` aparece con sus clases, structs, uniones y enums; debajo de cada tipo, una tabla con todas sus funciones miembro. Las funciones que no pertenecen a un tipo (libres, de un namespace o internas del archivo) se listan al final de cada archivo.

## [`Exportador/ConfigJuegoExportado.h`](../../FunshiEngineGL/src/Exportador/ConfigJuegoExportado.h)

### `struct ConfigJuegoExportado::Datos`

Contenido del manifiesto `JuegoExportado.json` que acompaña al ejecutable exportado: nombre del proyecto, si arranca en modo juego, dimensión del proyecto (2D o 3D), identificador de la cámara activa inicial (-1 para selección automática) y ruta opcional del icono relativa al ejecutable.

### Funciones libres e internas

| Función | Descripción |
|---|---|
| `inline std::string rutaPorDefecto(const std::string & dirEjecutable)` | Devuelve la ruta de `JuegoExportado.json` dentro de la carpeta del ejecutable indicada, agregando el separador final si falta. |
| `inline bool leer(const std::string & ruta,Datos & datos)` | Lee el manifiesto de `ruta` en `datos`; si faltan `modoJuego`, `dimension` o `camaraActivaId` usa `true`, 3D y -1. Devuelve `false` si el archivo no existe, no es un objeto JSON válido o no trae un nombre de proyecto no vacío. |
| `inline bool leer(const std::string & ruta,std::string & proyecto,bool & modoJuego)` | Lee el manifiesto y devuelve solo el nombre del proyecto y el modo juego en los parámetros de salida. Devuelve `false` en los mismos casos que la versión que recibe `Datos`. |
| `inline bool escribir(const std::string & ruta,const Datos & datos)` | Escribe el manifiesto en `ruta` como JSON con indentación (proyecto, modo juego, dimensión, cámara activa e icono si existe). Devuelve `false` si el proyecto está vacío o no se puede escribir el archivo. |
| `inline bool escribir(const std::string & ruta,const std::string & proyecto,bool modoJuego)` | Escribe un manifiesto con el proyecto y el modo juego indicados y el resto de campos por defecto. Devuelve `false` si el proyecto está vacío o no se puede escribir. |

## [`Exportador/DescubrimientoScripts.h`](../../FunshiEngineGL/src/Exportador/DescubrimientoScripts.h)

### `struct ScriptDescubierto`

Script del proyecto descubierto para la exportación: rutas absoluta y relativa del fuente, clase, lenguaje (`cpp`, `java`, `kotlin` o `rust`) y nombre del target CMake con que se compila.

### Funciones libres e internas

| Función | Descripción |
|---|---|
| `std::string nombreTargetSeguro(const std::string & rutaRelativa,const std::string & clase)` | Genera un nombre de target CMake válido y determinista para el par (ruta relativa, clase): `funshi_script_` seguido del hash FNV-1a en hexadecimal de la ruta normalizada y la clase, y del nombre del archivo saneado. |
| `void extraerReferenciasBinarias(const std::string & rutaArchivo,std::vector<std::pair<std::string,std::string>> & salida)` | Lee un archivo binario de escena (`.db`) o prefab y agrega a `salida` los pares (ruta relativa, clase) de cada componente Script que encuentra buscando el marcador binario de script y validando versión, longitudes, caracteres imprimibles y extensión soportada. Es de solo lectura y no hace nada si el archivo no abre o es muy pequeño. |
| `std::vector<ScriptDescubierto> descubrirEnProyecto(const std::string & dirSrcProyecto,const std::string & dirBinariosEscenas)` | Descubre los scripts del proyecto combinando las referencias de las escenas binarias y los prefabs con los fuentes bajo `Scripts/` (y los referenciados en otras carpetas de `src`). Devuelve una entrada determinista por cada par (ruta, clase), usando el nombre del archivo como clase si ningún componente lo referencia; devuelve una lista vacía si la carpeta del proyecto no existe. |
| `std::string generarBloqueCMakeScriptsCpp(const std::vector<ScriptDescubierto> & scripts,const std::string & engineSrcNorm,const std::string & dirSrcProyectoNorm,bool objetivoWindows)` | Genera el bloque CMake que compila cada script C++ descubierto como biblioteca `MODULE` en `scripts_bin_cpp/` con C++17, las rutas de inclusión del motor y del proyecto, la definición `FUNSHI_NOMBRE_CLASE` y un target agregado `funshi_scripts_export`. Devuelve una cadena vacía si no hay scripts C++. |

## [`Exportador/DescubrimientoScripts.cpp`](../../FunshiEngineGL/src/Exportador/DescubrimientoScripts.cpp)

### Funciones libres e internas

| Función | Descripción |
|---|---|
| `std::string aMinusculas(std::string s)` | Devuelve una copia de `s` con cada carácter ASCII pasado a minúscula. |
| `std::string lenguajePorExtension(const std::string & ext)` | Devuelve el lenguaje del script según su extensión, sin distinguir mayúsculas de minúsculas: `"cpp"` para `.cpp`, `.cc` y `.cxx`, `"java"`, `"kotlin"` para `.kt`, `"rust"` para `.rs`, o una cadena vacía si no es un script soportado. |
| `std::string sanitizarIdentificador(const std::string & texto)` | Convierte un texto en un identificador válido reemplazando por `_` cada carácter que no sea alfanumérico ni `_`, y antepone `_` si queda vacío o empieza por un dígito. |
| `std::string escaparCMake(std::string ruta)` | Prepara una ruta para escribirla entre comillas en CMake: convierte las barras invertidas en barras normales y escapa `"` y `$` con una barra invertida. |
| `std::uint32_t fnv1a32(const std::string & texto)` | Calcula el hash FNV-1a de 32 bits del texto. |
| `bool esCadenaImprimible(const char * datos,std::size_t len)` | Indica si los `len` bytes de `datos` son caracteres imprimibles (sin caracteres de control ni DEL). |
| `template<typename T> bool leerValor(const std::vector<char> & buf,std::size_t & pos,T & out)` | Copia `sizeof(T)` bytes del buffer desde `pos` en `out` y avanza `pos`. Devuelve `false` si no quedan bytes suficientes. |
| `void escanearArbolBinarios(const fs::path & raiz,const std::string & extensionEsperada,std::vector<std::pair<std::string,std::string>> & refs)` | Recorre recursivamente `raiz` y, por cada archivo regular con la extensión esperada, agrega a `refs` las referencias (ruta, clase) de scripts encontradas con `extraerReferenciasBinarias`; no hace nada si `raiz` no es un directorio. |

## [`Exportador/EstadoExportacion.h`](../../FunshiEngineGL/src/Exportador/EstadoExportacion.h)

### `class EstadoExportacion`

Estado del diálogo de exportación, que pasa por las fases de configuración, exportación en curso y resultado. Guarda el progreso, la etapa actual, la última línea del registro o el mensaje final y el resultado (sin resultado aún, éxito o error) para que la interfaz los muestre.

| Función | Descripción |
|---|---|
| `void iniciar()` | Inicia una exportación: pasa a la fase `Exportando`, restablece el resultado al valor inicial sin resultado, pone el progreso a 0, la etapa a "Iniciando..." y borra el mensaje. |
| `void registrarProgreso(float progreso,const std::string & etapa)` | Registra el progreso (0 a 1) y, si no está vacía, la etapa en curso. |
| `void registrarLog(const std::string & mensaje)` | Guarda la línea del registro del exportador como mensaje visible, reemplazando la anterior. |
| `void finalizar(bool exito,const std::string & mensaje)` | Pasa a la fase `Resultado` con éxito o error: con éxito fija el progreso en 1 y la etapa "Completado", con error la etapa "Error", y guarda el mensaje si no está vacío. |
| `void reiniciar()` | Vuelve a la fase de configuración y descarta progreso, etapa, mensaje y resultado. |
| `Fase fase() const` | Devuelve la fase actual. |
| `Resultado resultado() const` | Devuelve el resultado de la exportación. |
| `bool exportando() const` | Indica si la exportación está en curso. |
| `bool terminado() const` | Indica si la exportación terminó y está en la fase de resultado. |
| `bool hayMensaje() const` | Indica si hay un mensaje para mostrar. |
| `const std::string & mensaje() const` | Devuelve el mensaje actual: la última línea del registro o el mensaje final. |
| `float progreso() const` | Devuelve el progreso de la exportación entre 0 y 1. |
| `const std::string & etapa() const` | Devuelve el texto de la etapa en curso. |

### `enum EstadoExportacion::Fase`

Fase del diálogo de exportación: `Configuracion` (formulario), `Exportando` (en curso) y `Resultado` (terminada, con su mensaje final).

### `enum EstadoExportacion::Resultado`

Resultado de una exportación: `Exito`, `Error` o el valor inicial, que indica que aún no hay resultado.

## [`Exportador/ExportadorAndroid.h`](../../FunshiEngineGL/src/Exportador/ExportadorAndroid.h)

### `struct ConfigAndroidExportacion`

Opciones de exportación a Android: nombre de paquete, código y nombre de versión, SDK mínimo y objetivo, ABIs, orientación, compilación debug o release, APK o AAB, despliegue opcional en un dispositivo por adb, generación de solo el proyecto Gradle, icono del launcher y firma con keystore.

### `struct EntornoAndroid`

Rutas detectadas del entorno de compilación Android: raíz del SDK, raíz del NDK y ejecutable de Gradle.

| Función | Descripción |
|---|---|
| `bool tieneSdk() const` | Indica si se detectó un SDK de Android. |
| `bool tieneNdk() const` | Indica si se detectó un NDK de Android. |
| `bool tieneGradle() const` | Indica si se detectó un ejecutable de Gradle. |
| `bool listoParaCompilarApk() const` | Indica si están disponibles SDK, NDK y Gradle, necesarios para compilar el APK localmente. |

### Funciones libres e internas

| Función | Descripción |
|---|---|
| `EntornoAndroid detectarEntorno()` | Detecta el entorno Android buscando el SDK en `Toolchains/android` del motor, en `ANDROID_SDK_ROOT` o `ANDROID_HOME` y en la carpeta `Android/Sdk` del usuario; el NDK dentro del SDK o en `ANDROID_NDK_HOME` o `ANDROID_NDK_ROOT`; y Gradle en `Toolchains/gradle` o en el `PATH`. Devuelve las rutas encontradas, vacías si faltan. |
| `bool validarPackageName(const std::string & pkg)` | Valida que el nombre de paquete tenga al menos dos segmentos separados por puntos y que cada uno sea un identificador Java válido (empieza por letra o `_` y solo contiene alfanuméricos o `_`). |
| `std::string buscarApkGenerado(const std::string & directorioSalida,bool preferirDebug=true)` | Busca el `.apk` generado en `app/build/outputs/apk` del proyecto Gradle, probando primero las rutas debug o release según `preferirDebug` y luego cualquier `.apk` en la carpeta. Devuelve su ruta o una cadena vacía. |
| `bool generarProyectoGradle(const std::string & nombreProyecto,const std::string & nombreApp,const std::string & directorioSalida,const std::string & raizEngine,const ConfigAndroidExportacion & cfg,const std::function<void (const std::string &)> & logFn,std::string & errorOut)` | Genera en `directorioSalida` un proyecto Android completo: archivos Gradle, propiedades, firma e icono opcionales, `AndroidManifest.xml`, `MainActivity.kt` con `GameActivity` y puente WebView, `CMakeLists.txt` del NDK, y copia escenas, configuración de entrada y rendimiento, assets, scripts, el manifiesto del juego y un índice de assets. Devuelve `false` con el motivo en `errorOut` si el paquete no es válido o no se pueden crear los archivos. |
| `bool exportar(const std::string & nombreProyecto,const std::string & nombreApp,const std::string & directorioSalida,const std::string & raizEngine,const ConfigAndroidExportacion & cfg,const std::string & rutaLog,const std::function<void (const std::string &)> & logFn,const std::function<void (float,const std::string &)> & progresoFn,std::string & errorOut)` | Exporta a Android: genera el proyecto Gradle y, si no se pidió solo el proyecto y el entorno tiene SDK, NDK y Gradle, ejecuta la tarea de Gradle que corresponde (`assembleDebug`, `assembleRelease` o `bundleRelease`) y opcionalmente instala y abre el APK en un dispositivo. Informa el avance por los callbacks y devuelve `false` con el motivo en `errorOut` si algún paso falla. |

## [`Exportador/ExportadorAndroid.cpp`](../../FunshiEngineGL/src/Exportador/ExportadorAndroid.cpp)

### Funciones libres e internas

| Función | Descripción |
|---|---|
| `std::string escaparRutaCMake(const std::string & ruta)` | Devuelve la ruta con las barras invertidas reemplazadas por barras normales para usarla en CMake. |
| `bool escribirArchivo(const fs::path & ruta,const std::string & contenido)` | Escribe `contenido` en `ruta` en modo binario, creando las carpetas padre. Devuelve `true` si la escritura fue correcta. |
| `std::string rutaPaqueteJava(const std::string & pkg)` | Convierte un nombre de paquete Java (`com.ejemplo.juego`) en su ruta de carpetas reemplazando los puntos por `/`. |
| `std::string buscarNdkEnSdk(const fs::path & sdk)` | Busca dentro de `<sdk>/ndk` las versiones instaladas del NDK y devuelve la ruta de la última en orden alfabético, o una cadena vacía si no hay ninguna. |
| `std::string buscarGradleEnPath()` | Busca el ejecutable de Gradle en las carpetas de la variable `PATH` (`gradle.bat`, `gradle.cmd` o `gradle.exe` en Windows y `gradle` en otros sistemas) y devuelve su ruta, o una cadena vacía. |
| `std::string buscarGradleEnDir(const fs::path & raiz)` | Busca el ejecutable de Gradle en `<raiz>/bin` o, si no está, en el `bin` de la subcarpeta más reciente en orden alfabético. Devuelve su ruta o una cadena vacía. |
| `std::string buscarJdkEnDir(const fs::path & raiz)` | Devuelve la carpeta de un JDK (la que contiene `bin/javac`) que sea `raiz` o una de sus subcarpetas directas, o una cadena vacía si no la encuentra. |
| `std::string buscarJdkCompatibleGradle()` | Busca un JDK compatible con Gradle: primero el gestionado por el motor en `Toolchains/jdk` y, fuera de Windows, rutas habituales de JDK 17 y 21 del sistema. Devuelve la carpeta del JDK o una cadena vacía. |
| `std::string orientacionManifest(const std::string & orientacion)` | Traduce la orientación configurada al valor de `screenOrientation` del manifiesto Android: `"portrait"`, `"fullSensor"` para `"sensor"` y `"sensorLandscape"` en cualquier otro caso. |

## [`Exportador/ExportarEscenas.h`](../../FunshiEngineGL/src/Exportador/ExportarEscenas.h)

### `struct ExportarEscenas::Resultado`

Resultado de copiar las escenas a una exportación: cantidad de escenas copiadas y cámara activa de la escena inicial (-1 si no se conoce).

### Funciones libres e internas

| Función | Descripción |
|---|---|
| `bool copiar(const std::string & nombreProyecto,const std::string & carpetaScenes,const std::function<void (const std::string &)> & log,Resultado & out,std::string & error)` | Copia cada escena guardada del proyecto a `<carpetaScenes>/<id>/` (`Scene.db` y la carpeta `SceneDir`) y escribe el índice de escenas exportado con sus cámaras activas. Omite con aviso las escenas sin guardar; devuelve `false` con el motivo en `error` si la escena inicial no tiene archivos o falla alguna copia o escritura. |

## [`Exportador/ExportarEscenas.cpp`](../../FunshiEngineGL/src/Exportador/ExportarEscenas.cpp)

### Funciones libres e internas

| Función | Descripción |
|---|---|
| `std::map<std::string,int> camarasDelProyecto(const std::string & nombreProyecto)` | Devuelve, a partir de la configuración guardada del proyecto, la cámara activa de cada escena por identificador, usando los campos de la escena abierta para esa escena. |

## [`Exportador/GameExporter.h`](../../FunshiEngineGL/src/Exportador/GameExporter.h)

### `class GameExporter`

Exportador de juegos independientes: según la plataforma genera un proyecto CMake (con caché persistente), compila el runtime del motor, el juego y sus scripts C++ y empaqueta ejecutable, assets, escenas, dependencias, icono, firma y manifiesto en la carpeta de salida; para Android delega en `ExportadorAndroid`. Se ejecuta en el pool de hilos del motor o en un hilo propio e informa por callbacks.

| Función | Descripción |
|---|---|
| `static std::vector<Plataforma> plataformasDisponibles()` | Devuelve las plataformas a las que se puede exportar desde el sistema actual: Windows y Android en Windows; Linux, Windows (compilación cruzada con MinGW) y Android en el resto. |
| `static const char * etiquetaPlataforma(Plataforma plataforma)` | Devuelve la etiqueta de la plataforma para el menú del diálogo, localizada para Linux y Windows según el sistema anfitrión. |
| `explicit GameExporter(const Config & cfg)` | Constructor: copia la configuración y completa el nombre del proyecto a partir de su ruta, o la ruta a partir del nombre, si falta uno de los dos. |
| `~GameExporter()` | Destructor: espera a que termine la exportación en curso, ya sea uniendo su hilo propio o esperando con la variable de condición si corre en el pool de hilos. |
| `void iniciar()` | Lanza la exportación en segundo plano sin bloquear el editor: espera a que termine una exportación previa, reinicia el estado y encola `runExportacion` en el pool de hilos si está configurado (finalizando con error si no la acepta) o la ejecuta en un hilo propio. |
| `bool haTerminado() const` | Indica si la exportación terminó; se usa para consultar el estado desde el editor. |
| `std::string mensajeFinal() const` | Devuelve el mensaje final de la exportación, vacío mientras no termina; toma el mutex de estado. |
| `void setMotorHilos(MotorHilos * motor)` | Asigna el pool de hilos del motor donde se ejecuta la exportación; sin pool se usa un hilo propio. |
| `static std::vector<std::string> directoriosDeDependencias(const std::string & buildDir,bool windows)` | Devuelve las carpetas donde buscar las DLL del juego: la del compilador con que se compiló el motor, las del `PATH`, las del directorio de build y bibliotecas habituales de Linux. |
| `static bool esDllDelSistema(const std::string & dll)` | Indica si la DLL forma parte de Windows (lista de bibliotecas del sistema, `opengl32.dll`, `dbghelp.dll` y conjuntos `api-ms-win-*`) y por tanto no se copia; compara sin distinguir mayúsculas de minúsculas. |
| `static std::string buscarDependencia(const std::vector<std::string> & directorios,const std::string & dll)` | Devuelve la primera ruta de las carpetas indicadas donde existe la DLL, o una cadena vacía si no la encuentra. |
| `static std::vector<std::pair<std::string,std::string>> cierreDeDependencias(const std::string & rutaEjecutable,const BuscadorDll & buscador)` | Calcula el cierre de dependencias del ejecutable: lee sus importaciones PE y, recursivamente, las de cada DLL encontrada, omitiendo las del sistema y las repetidas. Devuelve pares (nombre de la DLL, ruta de origen), con ruta vacía si no se encontró. |
| `static std::string rutaLogExportacion()` | Reserva y devuelve la ruta del archivo de traza de esta exportación (`Exportacion_<fechaUTC>.log`, con sufijo numérico si ya existe) en la carpeta de logs del motor, creándolo vacío. Devuelve una cadena vacía si no puede crear ninguna carpeta. |
| `static std::string directorioBuildTemporal()` | Crea y devuelve un directorio de compilación único `funshi_export_<fechaUTC>_<n>` en la carpeta temporal del sistema, reservándolo con una creación atómica. |
| `void runExportacion()` | Ejecuta `runExportacionInterna` capturando cualquier excepción y, si se produce, finaliza la exportación con un mensaje de error. |
| `void runExportacionInterna()` | Realiza la exportación: crea la traza, valida icono y firma, y para Android delega en `ExportadorAndroid::exportar`; para escritorio descubre los scripts, prepara la caché de build, genera el proyecto CMake, compila el runtime y el juego, copia assets y dependencias y empaqueta la distribución, informando el progreso y llamando a `finalizar` con el resultado. |
| `bool generarProyectoCMake(const std::string & buildDir)` | Escribe en `buildDir` el `CMakeLists.txt` del juego (solo si cambió) a partir de una plantilla con el runtime del motor en Release, las opciones de Java, interfaz web y CEF, el ejecutable con su icono y los scripts C++, y el archivo de toolchain MinGW si se compila de forma cruzada a Windows. Devuelve `false` si no encuentra la raíz del motor o no puede escribir. |
| `bool compilarEngineRuntime(const std::string & buildDir)` | Configura el proyecto con CMake (con Ninja y ccache si están disponibles y la caché es nueva, y el toolchain MinGW al compilar de forma cruzada) y compila el target `funshi_engine`, enviando la salida a la traza. Devuelve `true` si ambos procesos terminan bien. |
| `bool compilarJuego(const std::string & buildDir)` | Compila el target del ejecutable del juego y, si hay scripts C++, el target `funshi_scripts_export`, en paralelo y con la salida en la traza. Devuelve `false` si la compilación falla. |
| `bool copiarAssetsYDependencias(const std::string & buildDir)` | Copia a la carpeta de salida lo necesario para el juego: escenas, `InputActions.json`, `Rendimiento.json`, los assets del proyecto de forma incremental, la fuente del texto de los Canvas con su licencia, las dependencias de runtime y, si se usan scripts Kotlin, la biblioteca estándar de Kotlin. Devuelve `false` si falla la copia de escenas o de assets. |
| `bool copiarDependenciasRuntime(const std::string & buildDir)` | Copia las bibliotecas que necesita el juego: en Windows el cierre de dependencias del ejecutable y de los scripts C++ junto al `.exe`, y en Linux un conjunto fijo de `.so` en `lib/`. Informa en la traza las que no encuentra o no puede copiar y devuelve `true`. |
| `bool empaquetarScriptsPrecompilados(const std::string & buildDir)` | Copia los binarios de los scripts C++ precompilados a `scripts_bin/cpp/` de la salida y escribe el manifiesto de scripts precompilados con su versión de runtime y plataforma. Devuelve `false` si falta algún binario o falla una copia o escritura. |
| `bool empaquetarDistribucion(const std::string & buildDir)` | Copia el ejecutable a la carpeta de salida (quitando símbolos con `strip` en Linux), empaqueta los scripts precompilados, copia el icono y genera el lanzador `.desktop` en Linux, firma el ejecutable si está habilitado y escribe `JuegoExportado.json` con la dimensión y la cámara de la escena inicial. Devuelve `false` si falla algún paso obligatorio. |
| `std::string obtenerExtensionEjecutable() const` | Devuelve el nombre de archivo del ejecutable del juego, con `.exe` si la plataforma es Windows. |
| `void log(const std::string & msg)` | Registra un mensaje de la exportación: lo envía al callback `onLog`, lo imprime en la salida estándar y lo agrega al archivo de traza si existe. |
| `void progreso(float p,const std::string & etapa)` | Informa el progreso y la etapa actual al callback `onProgreso`, si existe. |
| `void finalizar(bool ok,const std::string & msg)` | Termina la exportación: guarda el éxito y el mensaje final (con la ruta de la traza), marca la exportación como terminada, invoca `onFinalizado`, marca la exportación como no en curso y notifica a quienes esperan en la variable de condición. |

### `enum GameExporter::Plataforma`

Plataforma destino de la exportación: `Linux`, `Windows` o `Android`.

### `struct GameExporter::Config`

Configuración de una exportación: ruta y nombre del proyecto, nombre del ejecutable y de la carpeta exportada, plataforma, directorio de salida, icono, firma, opciones de Android y los callbacks de registro, progreso y finalización.

## [`Exportador/GameExporter.cpp`](../../FunshiEngineGL/src/Exportador/GameExporter.cpp)

### Funciones libres e internas

| Función | Descripción |
|---|---|
| `bool hostEsWindows()` | Indica si el motor se compiló para Windows, que es el sistema anfitrión donde se ejecuta. |
| `std::string raizDelEngine()` | Devuelve la raíz de los fuentes del motor para el proyecto de exportación: la definida en la compilación (`FUNSHI_ENGINE_SOURCE_DIR`) si contiene `CMakeLists.txt` o, si no, la que encuentra `RaizEngine::buscar` subiendo desde la carpeta del ejecutable, con barras normales. |
| `bool proyectoUsaInterfazHtml(const std::string & nombreProyecto)` | Indica si la carpeta `src` del proyecto contiene algún archivo `.html` o `.htm`, es decir, si el juego usa interfaces HTML. |
| `void copiarRuntimeCef(const std::string & salida)` | Copia a la carpeta de salida los archivos del runtime de CEF presentes junto al ejecutable del editor (bibliotecas, datos y paquetes de recursos) y la carpeta `locales`. |
| `bool copiarArchivoIncremental(const fs::path & src,const fs::path & dst,std::error_code & ec)` | Copia `src` a `dst` solo si el destino no existe o difiere en tamaño o fecha de modificación, creando las carpetas y conservando la fecha original. Devuelve `false` si la copia falla. |
| `bool esNombreExcluidoExport(const std::string & nombre,bool omitirScriptsDir)` | Indica si un archivo o carpeta debe excluirse de la exportación: nombres vacíos, `.git`, `.svn`, `.DS_Store`, carpetas de simulación, archivos `.tmp` y `.bak`, y `Scripts` si `omitirScriptsDir` es `true`. |
| `bool copiarArbolIncremental(const fs::path & raizSrc,const fs::path & raizDst,bool omitirScriptsDir,std::string & errorOut)` | Copia de forma incremental el árbol `raizSrc` a `raizDst` omitiendo los nombres excluidos (la carpeta `Scripts` solo en el primer nivel si se pide). Devuelve `true` si no hay origen o si se copiaron todos los archivos, y `false` con el motivo en `errorOut` si falla una copia. |
| `bool escribirSiCambio(const fs::path & ruta,const std::string & contenido)` | Escribe `contenido` en `ruta` solo si el archivo no existe o su contenido es distinto, para no alterar su fecha de modificación. Devuelve `false` si no puede escribir. |
| `bool existeHerramientaEnPath(const char * nombre)` | Indica si existe un ejecutable con ese nombre (o con `.exe` en Windows) en alguna carpeta del `PATH`. |
| `std::string flagParalelismoBuild()` | Devuelve la opción `-j<n>` para compilar en paralelo con tantos trabajos como hilos de hardware (al menos 1). |
| `std::string directorioBuildPersistente(GameExporter::Plataforma plataforma,bool usaHtml,bool habilitarCef,bool usaJava)` | Devuelve la carpeta de caché de compilación persistente dentro de `CacheExportacion`, cuyo nombre combina la plataforma y si se usan interfaces web, CEF y Java. |
| `void reemplazarTodo(std::string & texto,const std::string & busqueda,const std::string & reemplazo)` | Reemplaza en `texto` todas las apariciones de `busqueda` por `reemplazo`; no hace nada si `busqueda` está vacía. |

## [`Exportador/IconoYFirmaExportacion.h`](../../FunshiEngineGL/src/Exportador/IconoYFirmaExportacion.h)

### `struct ConfigIconoExportacion`

Configuración del icono del juego exportado: ruta a una imagen `.png`, `.ico`, `.jpg` o `.bmp` (vacía para no usar icono). En Windows se embebe en el `.exe`, en Linux se copia junto al binario con un lanzador `.desktop` y en Android se instala en los recursos `mipmap`.

### `struct ConfigFirmaExportacion`

Configuración de la firma digital del juego exportado: en Windows certificado PKCS#12 con contraseña y servidor de sello de tiempo para Authenticode, en Linux clave GPG para la firma separada y en Android keystore con contraseñas y alias para la firma release.

### Funciones libres e internas

| Función | Descripción |
|---|---|
| `bool validarIcono(const ConfigIconoExportacion & icono,bool esAndroid,std::string & errorOut)` | Valida el icono: una ruta vacía es válida; en otro caso el archivo debe existir y ser un PNG legible en Android, o un `.ico` válido o una imagen legible en escritorio. Devuelve `false` con el motivo en `errorOut` si no cumple. |
| `bool validarFirma(bool esWindows,bool esAndroid,const ConfigFirmaExportacion & firma,std::string & errorOut)` | Valida la configuración de firma si está habilitada: en Android exige un keystore existente y un alias, en Windows un certificado existente y en Linux no exige nada. Devuelve `false` con el motivo en `errorOut` si falta algo. |
| `bool esArchivoIcoValido(const std::string & ruta)` | Indica si el archivo comienza con una cabecera de icono de Windows válida (reservado 0, tipo 1 y al menos una imagen). |
| `bool generarArchivoIco(const std::string & rutaOrigen,const std::string & rutaDestinoIco,std::string & errorOut)` | Genera un `.ico` de Windows de 32 bits BGRA a partir de una imagen, escalándola para que no supere 256 × 256, o copia el archivo si ya es un `.ico` válido. Devuelve `false` con el motivo en `errorOut` si la imagen no existe, no se puede cargar o no se puede escribir el resultado. |
| `bool generarArchivoRcIcono(const std::string & nombreArchivoIco,const std::string & rutaRcDestino,std::string & errorOut)` | Escribe el script de recursos de Windows (`.rc`) que enlaza el icono indicado al ejecutable. Devuelve `false` con el motivo en `errorOut` si no puede crear el archivo. |
| `bool escribirLanzadorLinuxDesktop(const std::string & directorioSalida,const std::string & nombreApp,const std::string & nombreEjecutable,const std::string & nombreArchivoIcono,std::string & errorOut)` | Escribe en la carpeta de salida un lanzador `<ejecutable>.desktop` con el nombre de la aplicación, las rutas absolutas del binario, la carpeta de trabajo y el icono, y le da permisos de ejecución. Devuelve `false` con el motivo en `errorOut` si no puede escribirlo. |
| `bool instalarIconoAndroid(const std::string & rutaIconoPng,const std::string & directorioRes,std::string & errorOut)` | Copia el icono PNG como `ic_launcher.png` e `ic_launcher_round.png` en cada carpeta `mipmap-*` de densidad dentro de `directorioRes`. Devuelve `false` con el motivo en `errorOut` si el icono no existe o falla alguna copia. |
| `bool firmarEjecutableWindows(const std::string & rutaExe,const ConfigFirmaExportacion & firma,const std::string & rutaLog,std::string & errorOut)` | Firma un ejecutable de Windows con Authenticode, usando `signtool` en Windows u `osslsigncode` en otros sistemas (sobre un archivo temporal que luego reemplaza al original), con el certificado, la contraseña y el sello de tiempo configurados. Devuelve `false` con el motivo en `errorOut` si la firma no es válida, falta la herramienta o el proceso falla. |
| `bool firmarEjecutableLinux(const std::string & rutaExe,const ConfigFirmaExportacion & firma,const std::string & rutaLog,std::string & errorOut)` | Firma un ejecutable de Linux escribiendo `<exe>.sha256` con su resumen SHA-256 y `<exe>.asc` con una firma GPG separada, usando la clave configurada o la predeterminada. Devuelve `false` con el motivo en `errorOut` si falta el ejecutable o `gpg`, o si algún paso falla. |
| `bool calcularSha256Archivo(const std::string & rutaArchivo,std::string & hexOut,std::string & errorOut)` | Calcula el SHA-256 del archivo leyéndolo por bloques de 8 KiB y lo devuelve en `hexOut` en hexadecimal minúsculo. Devuelve `false` con el motivo en `errorOut` si no puede abrir el archivo. |

## [`Exportador/IconoYFirmaExportacion.cpp`](../../FunshiEngineGL/src/Exportador/IconoYFirmaExportacion.cpp)

### `class IconoYFirmaExportacion::(anónimo)::Sha256`

Implementación de SHA-256 (FIPS 180-4) que procesa datos por bloques de 64 bytes y produce el resumen en hexadecimal; se usa para generar archivos `.sha256` sin herramientas externas.

| Función | Descripción |
|---|---|
| `void actualizar(const std::uint8_t * datos,std::size_t largo)` | Agrega bytes al bloque en curso y comprime cada bloque completo de 64 bytes, actualizando el total de bits procesados. |
| `std::string finalizarHex()` | Aplica el relleno final con la longitud total en bits, comprime los últimos bloques y devuelve el resumen de 256 bits como 64 caracteres hexadecimales en minúsculas. |
| `static std::uint32_t rotr(std::uint32_t x,std::uint32_t n)` | Devuelve `x` rotado `n` bits a la derecha. |
| `void comprimir(const std::uint8_t * b)` | Aplica la función de compresión de SHA-256 a un bloque de 64 bytes: expande el bloque a 64 palabras, ejecuta las 64 rondas y suma el resultado al estado. |

### Funciones libres e internas

| Función | Descripción |
|---|---|
| `std::string extensionMinusculas(const std::string & ruta)` | Devuelve la extensión de la ruta en minúsculas, incluido el punto. |
| `void escribirU16LE(std::vector<std::uint8_t> & out,std::uint16_t v)` | Agrega al vector un entero de 16 bits en little-endian. |
| `void escribirU32LE(std::vector<std::uint8_t> & out,std::uint32_t v)` | Agrega al vector un entero de 32 bits en little-endian. |
| `std::string buscarEnPath(const std::vector<std::string> & nombres)` | Busca en las carpetas del `PATH` el primer archivo que coincida con alguno de los nombres indicados y devuelve su ruta, o una cadena vacía. |

## [`Exportador/ImportacionesPE.h`](../../FunshiEngineGL/src/Exportador/ImportacionesPE.h)

### `class ImportacionesPE`

Lector de la tabla de importaciones de un ejecutable PE de Windows que obtiene los nombres de las DLL de las que depende, para que el exportador las copie junto al juego. Solo lee el archivo y no depende de la plataforma.

| Función | Descripción |
|---|---|
| `static std::vector<std::string> leer(const std::string & rutaEjecutable)` | Lee el archivo completo y devuelve los nombres de las DLL que importa, sin repetir y en el orden del archivo; devuelve una lista vacía si no se puede leer. |
| `static std::vector<std::string> leer(const std::vector<unsigned char> & datos)` | Interpreta los bytes de un ejecutable PE32 o PE32+ (cabeceras DOS, PE y opcional, secciones y descriptores de importación) y devuelve los nombres de las DLL importadas sin repetir. Devuelve una lista vacía si no es un PE válido o no tiene tabla de importaciones. |

## [`Exportador/ImportacionesPE.cpp`](../../FunshiEngineGL/src/Exportador/ImportacionesPE.cpp)

### `struct (anónimo)::Seccion`

Sección de un ejecutable PE con su dirección y tamaño virtuales y su posición y tamaño en el archivo, usada para convertir direcciones virtuales en desplazamientos.

### Funciones libres e internas

| Función | Descripción |
|---|---|
| `std::uint16_t leerU16(const std::vector<unsigned char> & datos,std::size_t offset,bool & ok)` | Lee un entero de 16 bits little-endian en `offset`; si se sale del buffer pone `ok` en `false` y devuelve 0. |
| `std::uint32_t leerU32(const std::vector<unsigned char> & datos,std::size_t offset,bool & ok)` | Lee un entero de 32 bits little-endian en `offset`; si se sale del buffer pone `ok` en `false` y devuelve 0. |
| `bool rvaAOficio(const std::vector<Seccion> & secciones,std::uint32_t rva,std::size_t & offset)` | Convierte una dirección virtual relativa (RVA) en un desplazamiento del archivo usando la sección que la contiene. Devuelve `false` si la RVA no cae en ninguna sección o queda fuera de los datos en disco. |
| `std::string leerCadena(const std::vector<unsigned char> & datos,std::size_t offset)` | Devuelve la cadena ASCII terminada en nulo que empieza en `offset`, o hasta el final de los datos. |

## [`Exportador/PrecondicionesExportacion.h`](../../FunshiEngineGL/src/Exportador/PrecondicionesExportacion.h)

### Funciones libres e internas

| Función | Descripción |
|---|---|
| `bool comprobar(const std::string & nombreProyecto,const std::string & rutaProyecto,std::string & error)` | Comprueba que se pueda lanzar una exportación: debe haber un nombre de proyecto y su carpeta debe existir. Devuelve `false` con el motivo en `error` si no se cumple. |

## [`Exportador/RaizEngine.h`](../../FunshiEngineGL/src/Exportador/RaizEngine.h)

### Funciones libres e internas

| Función | Descripción |
|---|---|
| `inline bool esRaiz(const std::string & dir,const std::function<bool (const std::string &)> & existe)` | Indica si el directorio es la raíz de los fuentes del motor, es decir, si contiene `CMakeLists.txt` y `src/main.cpp` según la función `existe` recibida. |
| `inline std::string buscar(const std::string & dirInicial,const std::function<bool (const std::string &)> & existe)` | Sube desde `dirInicial` por los directorios padre, como máximo 32 niveles, hasta encontrar la raíz del motor. Devuelve su ruta o una cadena vacía si no la encuentra. |

## [`Exportador/RutasExportacion.h`](../../FunshiEngineGL/src/Exportador/RutasExportacion.h)

### Funciones libres e internas

| Función | Descripción |
|---|---|
| `inline bool esSoloEditor(const std::string & rutaRelativa)` | Indica si la ruta relativa pertenece solo al editor y no debe exportarse: `Memory/Interfaces/`, `Memory/ConfiguracionProyecto.json` y `Memory/imgui.ini`. |
| `inline std::vector<std::pair<std::string,std::string>> rutasDatosProyecto(const std::string & nombreProyecto,const std::string & directorioSalida)` | Devuelve los pares (origen, destino) de los datos del proyecto que se copian a la exportación: la carpeta del proyecto hacia `<salida>/FunshiEngine-DATA/Proyects/<nombre>`. |
| `inline std::string directorioScriptsProyecto(const std::string & nombreProyecto)` | Devuelve la carpeta de los fuentes de script del proyecto, delegando en `EditorConfig::directorioScripts`. |
| `inline std::string nombreProyectoDesdeRuta(const std::string & rutaProyecto)` | Devuelve el nombre del proyecto a partir de su ruta, que es el último componente después del separador final, o la ruta completa si no tiene separador. |
