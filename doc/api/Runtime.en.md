# API Reference — Runtime

[Español](Runtime.md) · **English** · [Português](Runtime.pt.md) · [Русский](Runtime.ru.md) · [Deutsch](Runtime.de.md) · [日本語](Runtime.ja.md)

Entry points and execution core of the exported game, without editor code. Contains `NucleoRuntimeJuego` (scene loading, input actions, update and render cycle, pause and touch input), the desktop `main` with GLFW and ImGui and the Android startup with GameActivity and EGL, including extracting the APK's assets to disk.

Each file of `FunshiEngineGL/src/` is listed with its classes, structs, unions and enums; under each type, a table lists all of its member functions. Functions that do not belong to a type (free, namespace-level or file-internal) are listed at the end of each file.

## [`Runtime/Android/GestorAssetsAndroid.h`](../../FunshiEngineGL/src/Runtime/Android/GestorAssetsAndroid.h)

### Free and internal functions

| Function | Description |
|---|---|
| `bool sincronizarAssetsADisco(AAssetManager * manager,const std::string & internalDataPath,const std::string & versionBuild,std::string & directorioDatosOut)` | Extracts `assets/Data/` from the APK to `internalDataPath/Data/` when the version key (build version plus `funshi_build_id.txt`) differs from the one stored in `.funshi_version`; copies according to the manifest or, if it does not exist, a fixed list of folders, and writes the new key. Returns the data directory in `directorioDatosOut` and `false` if the manager or the path is missing. |

## [`Runtime/Android/GestorAssetsAndroid.cpp`](../../FunshiEngineGL/src/Runtime/Android/GestorAssetsAndroid.cpp)

### Free and internal functions

| Function | Description |
|---|---|
| `bool copiarArchivoAsset(AAssetManager * manager,const std::string & rutaAsset,const fs::path & destino)` | Copies an asset from the APK to the file `destino` in 64 KiB blocks, creating the parent folders and truncating the file. Returns `false` if the asset does not exist or the file cannot be opened or written. |
| `void copiarDirectorioAsset(AAssetManager * manager,const std::string & dirAsset,const fs::path & dirDestino)` | Copies to `dirDestino` all files listed by the `AAssetManager` in the given assets directory, without descending into subdirectories. |
| `bool copiarDesdeManifiesto(AAssetManager * manager,const fs::path & destino,int & copiadosOut)` | Reads `Data/funshi_manifest.txt` from the APK and copies each listed path (relative to `Data/`) to `destino`, skipping absolute paths or those with `..`; stores the copied count in `copiadosOut`. Returns `false` if the manifest does not exist. |

## [`Runtime/Android/MainAndroid.cpp`](../../FunshiEngineGL/src/Runtime/Android/MainAndroid.cpp)

### `struct (anonymous)::EstadoAndroid`

State of the Android application: EGL display, surface and context, surface size, activity and ImGui flags, ImGui primary touch pointer, the `NucleoRuntimeJuego`, and the extracted data directory.

### Free and internal functions

| Function | Description |
|---|---|
| `bool iniciarEgl(EstadoAndroid & st,ANativeWindow * ventana)` | Initializes EGL over the native window with an RGBA8 configuration and 24-bit depth, creates the surface and an OpenGL ES 3 context, makes it current and reads the surface size. Returns `false` if any step fails. |
| `void iniciarImGuiAndroid(EstadoAndroid & st)` | Creates the ImGui context without ini or log files, with the surface size and dark style, and initializes the OpenGL3 backend with `#version 300 es`. Does nothing if it was already active. |
| `void apagarImGuiAndroid(EstadoAndroid & st)` | Shuts down the ImGui OpenGL3 backend and destroys its context if it was active. |
| `void apagarEgl(EstadoAndroid & st)` | Shuts down ImGui, releases the current context, destroys the EGL context and surface, terminates the display and resets the handles to their null values. |
| `void actualizarMargenesSeguros(android_app * app,EstadoAndroid & st)` | Reads the display cutout and system bar insets from the `GameActivity` and passes safe UI margins to the core, using the larger horizontal margin on both sides. |
| `void manejarComando(android_app * app,int32_t cmd)` | Handles the app lifecycle commands: on window creation it initializes EGL, the render backend, ImGui and the core; on destruction it shuts down EGL; on pause and resume it calls the core's `pausar` and `reanudar`. |
| `void procesarEntradaTactil(android_app * app,EstadoAndroid & st)` | Drains the motion events of the `GameActivity`, translates each pointer into an `AccionToque` and injects it into the core; the first pressed pointer also feeds ImGui's mouse until it is released or cancelled. |
| `JNIEXPORT jint JNICALL JNI_OnLoad(JavaVM * vm,void *)` | JNI load point of the library: with `FUNSHI_JAVA` it hands the app's JVM to `BackendJava`. Returns `JNI_VERSION_1_6`. |
| `void android_main(android_app * app)` | Entry point of the Android app: sets `FUNSHI_SAVE_DIR`, syncs the assets to disk and runs the loop that processes looper events, touch input, safe margins, the core frame with ImGui and the EGL buffer swap until the app is asked to be destroyed; on exit it shuts down the core and EGL. |

## [`Runtime/NucleoRuntimeJuego.h`](../../FunshiEngineGL/src/Runtime/NucleoRuntimeJuego.h)

### `class NucleoRuntimeJuego`

Platform-independent execution core of the exported game. Owns the `GameScene`, loads from the data directory with its input actions and performance configuration, advances and draws each frame, manages the pause of the mobile lifecycle, and injects keyboard and touches into the scene; it is used by the Android startup.

| Function | Description |
|---|---|
| `NucleoRuntimeJuego()` | Default constructor: leaves the core without a scene, not started and not paused. |
| `~NucleoRuntimeJuego()` | Destructor: calls `apagar()` to stop the simulation, unload the scripts and release the scene. |
| `bool iniciar(const std::string & directorioDatos)` | Disables script hot reload, creates the `GameScene`, reads `JuegoExportado.json`, sets the assets root and the dimension, loads the initial scene from the exported catalog, the input actions and their profile and the performance configuration, and leaves the scene started in game mode. Returns `true` (also if it was already started). |
| `void pasoFrame(float deltaTime,int ancho,int alto)` | Advances the scene's simulation with `deltaTime`, clears the framebuffer with the scene's background color and draws it. Does nothing if it is not started, is paused or the size is not positive. |
| `void pausar()` | Pauses the scene's simulation and sets the audio's master and music volumes to 0. Does nothing if it is not started or is already paused. |
| `void reanudar()` | Resumes the scene's simulation and restores the master and music volumes to 1. Does nothing if it is not started or is not paused. |
| `bool pausado() const` | Indicates whether the core is paused. |
| `void fijarMargenesSegurosUI(float izquierda,float derecha,float arriba,float abajo)` | Passes the scene the screen safe margins, in pixels, for the graphical interface. |
| `void inyectarTecla(int codigoGlfw,int accion)` | Records in the scene a keyboard event with a GLFW code and action for the scripts. |
| `void inyectarToque(int pointerId,AccionToque accion,float x,float y)` | Injects a touch event: pointer 0 also moves the mouse and presses or releases the scripts' left button; all pointers are exposed as virtual input `TOUCH_POINTER_<id>` (1 when pressing or moving, 0 when releasing) and as an `onToque` event. |
| `void inyectarTactilVirtual(const std::string & id,float valor)` | Sets the value of a virtual touch control identified by `id` in the scene's script input. |
| `void apagar()` | Clears the simulation state, unloads the scripts and frees the scene, then shuts down the scripting runtime. Does nothing if it was not started. |
| `bool cierreSolicitado() const` | Indicates whether a script requested closing the game. |
| `GameScene * escena()` | Returns the game's scene, or `nullptr` if it is not started. |
| `const GameScene * escena() const` | Returns the game's scene as a constant pointer, or `nullptr` if it is not started. |

### `enum NucleoRuntimeJuego::AccionToque`

Event type of a touch pointer: `Presionar`, `Mover`, `Soltar` or `Cancelar`.

## [`Runtime/main_juego.cpp`](../../FunshiEngineGL/src/Runtime/main_juego.cpp)

### Free and internal functions

| Function | Description |
|---|---|
| `static std::string redirigirSalidaALog(char * argv0)` | Redirects the exported game's `stdout` and `stderr` to a file `JuegoExportado_<fecha UTC>.log` in the first writable folder of `RutasLog::candidatas`, and returns the path of the chosen file. |
| `static int EjecutarJuego(int argc,char * argv[])` | Runs the exported desktop game: redirects output to a log, reads `JuegoExportado.json`, creates the GLFW window with OpenGL 3.3 and ImGui, applies the icon, loads the initial scene, the input actions and the performance settings, enters the `Playing` state and runs the update and render loop until the window is closed; on closing it frees all resources. Returns 0, or -1 if it could not create the window. |
| `int WINAPI WinMain(HINSTANCE,HINSTANCE,LPSTR,int)` | Windows entry point without a console: converts the UTF-16 command line into arguments in the active code page, calls `EjecutarJuego` and frees the copies. Returns the code from `EjecutarJuego`. |
| `int main(int argc,char * argv[])` | Entry point outside Windows: delegates to `EjecutarJuego` and returns its result. |
