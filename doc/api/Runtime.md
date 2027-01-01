# Referencia de API — Runtime

**Español** · [English](Runtime.en.md) · [Português](Runtime.pt.md) · [Русский](Runtime.ru.md) · [Deutsch](Runtime.de.md) · [日本語](Runtime.ja.md)

Puntos de entrada y núcleo de ejecución del juego exportado, sin código del editor. Contiene `NucleoRuntimeJuego` (carga de escena, acciones de entrada, ciclo de actualización y render, pausa y entrada táctil), el `main` de escritorio con GLFW e ImGui y el arranque en Android con GameActivity y EGL, incluida la extracción de los assets del APK a disco.

Cada archivo de `FunshiEngineGL/src/` aparece con sus clases, structs, uniones y enums; debajo de cada tipo, una tabla con todas sus funciones miembro. Las funciones que no pertenecen a un tipo (libres, de un namespace o internas del archivo) se listan al final de cada archivo.

## [`Runtime/Android/GestorAssetsAndroid.h`](../../FunshiEngineGL/src/Runtime/Android/GestorAssetsAndroid.h)

### Funciones libres e internas

| Función | Descripción |
|---|---|
| `bool sincronizarAssetsADisco(AAssetManager * manager,const std::string & internalDataPath,const std::string & versionBuild,std::string & directorioDatosOut)` | Extrae `assets/Data/` del APK a `internalDataPath/Data/` cuando la clave de versión (versión de build más `funshi_build_id.txt`) difiere de la guardada en `.funshi_version`; copia según el manifiesto o, si no existe, una lista fija de carpetas, y escribe la clave nueva. Devuelve el directorio de datos en `directorioDatosOut` y `false` si faltan el gestor o la ruta. |

## [`Runtime/Android/GestorAssetsAndroid.cpp`](../../FunshiEngineGL/src/Runtime/Android/GestorAssetsAndroid.cpp)

### Funciones libres e internas

| Función | Descripción |
|---|---|
| `bool copiarArchivoAsset(AAssetManager * manager,const std::string & rutaAsset,const fs::path & destino)` | Copia un asset del APK al archivo `destino` en bloques de 64 KiB, creando las carpetas padre y truncando el archivo. Devuelve `false` si el asset no existe o el archivo no se puede abrir o escribir. |
| `void copiarDirectorioAsset(AAssetManager * manager,const std::string & dirAsset,const fs::path & dirDestino)` | Copia a `dirDestino` todos los archivos listados por el `AAssetManager` en el directorio de assets indicado, sin descender a subdirectorios. |
| `bool copiarDesdeManifiesto(AAssetManager * manager,const fs::path & destino,int & copiadosOut)` | Lee `Data/funshi_manifest.txt` del APK y copia cada ruta listada (relativa a `Data/`) a `destino`, omitiendo rutas absolutas o con `..`; deja en `copiadosOut` la cantidad copiada. Devuelve `false` si no existe el manifiesto. |

## [`Runtime/Android/MainAndroid.cpp`](../../FunshiEngineGL/src/Runtime/Android/MainAndroid.cpp)

### `struct (anónimo)::EstadoAndroid`

Estado de la aplicación Android: display, superficie y contexto EGL, tamaño de la superficie, banderas de actividad y de ImGui, puntero táctil primario de ImGui, el `NucleoRuntimeJuego` y el directorio de datos extraído.

### Funciones libres e internas

| Función | Descripción |
|---|---|
| `bool iniciarEgl(EstadoAndroid & st,ANativeWindow * ventana)` | Inicializa EGL sobre la ventana nativa con una configuración RGBA8 y profundidad de 24 bits, crea la superficie y un contexto OpenGL ES 3, lo hace actual y lee el tamaño de la superficie. Devuelve `false` si falla algún paso. |
| `void iniciarImGuiAndroid(EstadoAndroid & st)` | Crea el contexto de ImGui sin archivos ini ni log, con el tamaño de la superficie y estilo oscuro, e inicializa el backend OpenGL3 con `#version 300 es`. No hace nada si ya estaba activo. |
| `void apagarImGuiAndroid(EstadoAndroid & st)` | Apaga el backend OpenGL3 de ImGui y destruye su contexto si estaba activo. |
| `void apagarEgl(EstadoAndroid & st)` | Apaga ImGui, libera el contexto actual, destruye el contexto y la superficie EGL, termina el display y deja los handles en sus valores nulos. |
| `void actualizarMargenesSeguros(android_app * app,EstadoAndroid & st)` | Lee los insets de recorte de pantalla y barras del sistema de la `GameActivity` y pasa al núcleo márgenes seguros de UI, usando el mayor margen horizontal en ambos lados. |
| `void manejarComando(android_app * app,int32_t cmd)` | Atiende los comandos del ciclo de vida de la app: al crear la ventana inicializa EGL, el backend de render, ImGui y el núcleo; al destruirla apaga EGL; en pausa y reanudación llama a `pausar` y `reanudar` del núcleo. |
| `void procesarEntradaTactil(android_app * app,EstadoAndroid & st)` | Drena los eventos de movimiento de la `GameActivity`, traduce cada puntero a una `AccionToque` y lo inyecta en el núcleo; el primer puntero presionado además alimenta el mouse de ImGui hasta que se suelta o se cancela. |
| `JNIEXPORT jint JNICALL JNI_OnLoad(JavaVM * vm,void *)` | Punto de carga JNI de la biblioteca: con `FUNSHI_JAVA` entrega la JVM de la app a `BackendJava`. Devuelve `JNI_VERSION_1_6`. |
| `void android_main(android_app * app)` | Punto de entrada de la app Android: fija `FUNSHI_SAVE_DIR`, sincroniza los assets a disco y ejecuta el bucle que procesa eventos del looper, entrada táctil, márgenes seguros, el frame del núcleo con ImGui y el intercambio de buffers EGL hasta que se pide destruir la app; al salir apaga el núcleo y EGL. |

## [`Runtime/NucleoRuntimeJuego.h`](../../FunshiEngineGL/src/Runtime/NucleoRuntimeJuego.h)

### `class NucleoRuntimeJuego`

Núcleo de ejecución del juego exportado independiente de la plataforma. Posee la `GameScene`, la carga desde el directorio de datos con sus acciones de entrada y configuración de rendimiento, avanza y dibuja cada frame, gestiona la pausa del ciclo de vida móvil e inyecta teclado y toques en la escena; lo usa el arranque de Android.

| Función | Descripción |
|---|---|
| `NucleoRuntimeJuego()` | Constructor por defecto: deja el núcleo sin escena, sin iniciar y sin pausa. |
| `~NucleoRuntimeJuego()` | Destructor: llama a `apagar()` para detener la simulación, descargar los scripts y liberar la escena. |
| `bool iniciar(const std::string & directorioDatos)` | Desactiva la recarga en caliente de scripts, crea la `GameScene`, lee `JuegoExportado.json`, fija la raíz de assets y la dimensión, carga la escena inicial del catálogo exportado, las acciones de entrada y su perfil y la configuración de rendimiento, y deja la escena en modo juego iniciada. Devuelve `true` (también si ya estaba iniciado). |
| `void pasoFrame(float deltaTime,int ancho,int alto)` | Avanza la simulación de la escena con `deltaTime`, limpia el framebuffer con el color de fondo de la escena y la dibuja. No hace nada si no está iniciado, está en pausa o el tamaño no es positivo. |
| `void pausar()` | Pausa la simulación de la escena y pone en 0 los volúmenes maestro y de música del audio. No hace nada si no está iniciado o ya está en pausa. |
| `void reanudar()` | Reanuda la simulación de la escena y restablece a 1 los volúmenes maestro y de música. No hace nada si no está iniciado o no está en pausa. |
| `bool pausado() const` | Indica si el núcleo está en pausa. |
| `void fijarMargenesSegurosUI(float izquierda,float derecha,float arriba,float abajo)` | Pasa a la escena los márgenes seguros de pantalla, en píxeles, para la interfaz gráfica. |
| `void inyectarTecla(int codigoGlfw,int accion)` | Registra en la escena un evento de teclado con código y acción de GLFW para los scripts. |
| `void inyectarToque(int pointerId,AccionToque accion,float x,float y)` | Inyecta un evento táctil: el puntero 0 además mueve el mouse y presiona o suelta el botón izquierdo de los scripts; todos los punteros se exponen como entrada virtual `TOUCH_POINTER_<id>` (1 al presionar o mover, 0 al soltar) y como evento `onToque`. |
| `void inyectarTactilVirtual(const std::string & id,float valor)` | Fija el valor de un control táctil virtual identificado por `id` en la entrada de scripts de la escena. |
| `void apagar()` | Limpia el estado de simulación, descarga los scripts y libera la escena, luego apaga el runtime de scripts. No hace nada si no estaba iniciado. |
| `bool cierreSolicitado() const` | Indica si un script pidió cerrar el juego. |
| `GameScene * escena()` | Devuelve la escena del juego, o `nullptr` si no está iniciado. |
| `const GameScene * escena() const` | Devuelve la escena del juego como puntero constante, o `nullptr` si no está iniciado. |

### `enum NucleoRuntimeJuego::AccionToque`

Tipo de evento de un puntero táctil: `Presionar`, `Mover`, `Soltar` o `Cancelar`.

## [`Runtime/main_juego.cpp`](../../FunshiEngineGL/src/Runtime/main_juego.cpp)

### Funciones libres e internas

| Función | Descripción |
|---|---|
| `static std::string redirigirSalidaALog(char * argv0)` | Redirige `stdout` y `stderr` del juego exportado a un archivo `JuegoExportado_<fecha UTC>.log` en la primera carpeta escribible de `RutasLog::candidatas`, y devuelve la ruta del archivo elegido. |
| `static int EjecutarJuego(int argc,char * argv[])` | Ejecuta el juego exportado de escritorio: redirige la salida a un log, lee `JuegoExportado.json`, crea la ventana GLFW con OpenGL 3.3 e ImGui, aplica el icono, carga la escena inicial, las acciones de entrada y el rendimiento, entra en estado `Playing` y corre el bucle de actualización y render hasta cerrar la ventana; al cerrar libera todos los recursos. Devuelve 0, o -1 si no pudo crear la ventana. |
| `int WINAPI WinMain(HINSTANCE,HINSTANCE,LPSTR,int)` | Punto de entrada de Windows sin consola: convierte la línea de comandos UTF-16 a argumentos en la página de códigos activa, llama a `EjecutarJuego` y libera las copias. Devuelve el código de `EjecutarJuego`. |
| `int main(int argc,char * argv[])` | Punto de entrada fuera de Windows: delega en `EjecutarJuego` y devuelve su resultado. |
