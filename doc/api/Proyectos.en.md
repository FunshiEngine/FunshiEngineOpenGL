# API Reference — Proyectos

[Español](Proyectos.md) · **English** · [Português](Proyectos.pt.md) · [Русский](Proyectos.ru.md) · [Deutsch](Proyectos.de.md) · [日本語](Proyectos.ja.md)

Lifecycle of the active project in the editor: entering a project, creating, renaming, importing or deleting it according to the start menu's requests, saving its scene and configuration, and managing the project's multiple scenes through its index. Includes per-project ImGui layout handling (`LayoutInterfazProyecto`) and watching for external changes to the files in `Memory/` (`VigilanteArchivosMemory`).

Each file of `FunshiEngineGL/src/` is listed with its classes, structs, unions and enums; under each type, a table lists all of its member functions. Functions that do not belong to a type (free, namespace-level or file-internal) are listed at the end of each file.

## [`Proyectos/GestorDeProyectos.h`](../../FunshiEngineGL/src/Proyectos/GestorDeProyectos.h)

### `class GestorDeProyectos`

Orchestrates the editor's active project: prepares it at startup, switches to another project while restoring configuration, windows and scene, executes the `MenuGUI` requests (open, create, rename, delete, unlink, import), saves project and scene, and rewrites paths when files are moved. It also manages the project's scene index (open, create, duplicate, rename, delete, mark as initial) and applies external changes detected by `VigilanteArchivosMemory`; it receives `EditorConfig`, `GameScene`, `GUIManager` and `MenuGUI` through injection.

| Function | Description |
|---|---|
| `GestorDeProyectos(EditorConfig & config,GameScene * escena,GUIManager * gui,MenuGUI * menu)` | Stores the non-owning references to the configuration, the scene, the GUI manager and the menu facade, with no active project. |
| `const std::string & proyectoActual() const` | Returns the name of the active project, empty if there is none. |
| `void fijarProyectoActual(const std::string & nombre)` | Assigns the active project's name without loading anything. |
| `bool hayProyecto() const` | Returns `true` if there is an active project. |
| `void fijarAlCambiarProyecto(std::function<void ()> cb)` | Registers the function invoked each time the active project is loaded or changes. |
| `void fijarImguiIO(ImGuiIO * io)` | Passes the layout manager the `ImGuiIO`, created after the manager during startup. |
| `void aplicarImguiIniDelProyectoActual()` | Makes ImGui use the layout file of the active project, or none if there is no project. |
| `void prepararProyectoAlArrancar()` | If there is an active project, ensures its folder structure, records the access, directs the diagnostics log to the project, reloads its configuration and scene index, configures GUI and scene, updates the menu bar, focuses the scene view and notifies the project change. |
| `void guardarProyectoCompleto(bool forzarGuardarEscena=true)` | Saves the open scene (always if `forzarGuardarEscena`, or only if it has changes), collects into the configuration the current values of menu, windows, gizmo and cameras, saves the general and project configurations and shows a message in the status bar. Without an active project it only reports that there is nothing to save. |
| `void sincronizarProyectoDesdeMenu()` | Executes the menu's project request when the chosen name differs from the active one: renames the folder or switches if a rename is pending, or opens or creates the project depending on whether its folder exists, first saving the state of the active one and persisting the dimension of a new project. Refuses to create over an existing folder or open a nonexistent one and always consumes the menu's intent and location. |
| `void eliminarProyectoDesdeMenu()` | Handles the requests to delete (deletes the folder) or unlink (removes it from the registry) a project, updates shortcut profiles and the list; if it was the active one, returns to the no-project state and clears the assets root and the layout. |
| `void importarProyectoDesdeMenu()` | If there is an import request, analyzes the source again and copies it to the requested location or links it in place, leaves the result in the menu and, on success, saves the state of the active one and enters the imported project. |
| `void reflejarProyectoEnMenuBar() const` | Reports to the menu bar the active project and whether it is 2D, for the export dialog; does nothing without a project. |
| `void manejarArchivosReubicados(const std::string & rutaAnterior,const std::string & rutaNueva)` | Rewrites in the scene the resource paths that were under `rutaAnterior` so that they point under `rutaNueva` and, if there were changes, saves the scene immediately. |
| `const IndiceEscenas::Indice & indiceEscenas() const` | Returns the scene index of the active project. |
| `const IndiceEscenas::Entrada & escenaActual() const` | Returns the index entry of the open scene, or the initial scene if the current identifier is not in the index. |
| `std::string prefijoEscenaActual() const` | Returns the path prefix of the open scene's files within the project. |
| `std::string rutaBBDDEscenaActual() const` | Returns the path of the object index (`BBDDObjetos.txt`) of the open scene. |
| `std::string rutaDirEscenaActual() const` | Returns the folder with the object files of the open scene. |
| `bool abrirEscena(const std::string & id,bool guardarAntes)` | Opens another scene of the project: optionally saves the current one, keeps its active and editing cameras, restores those of the destination scene, loads it and saves the configuration. Returns `false` with no project, if the id does not exist or if the game is running, and `true` if it was already the open one. |
| `bool crearEscena(const std::string & nombre,bool guardarAntes,std::string & error)` | Adds a scene to the index, creates its folder, writes the index, opens it and saves it to disk. Returns `false` with the reason in `error` without a project, with the game running or if validation, the folder or the write fails. |
| `bool duplicarEscena(const std::string & id,const std::string & nombre,std::string & error)` | Creates a new scene by copying on disk the files of scene `id` (saving it first if it is the open one) and adds it to the index. Returns `false` with the reason in `error` if the scene does not exist or the copy or the index write fails, deleting the partial copy. |
| `bool renombrarEscena(const std::string & id,const std::string & nombre,std::string & error)` | Changes the scene's display name in the index and writes it to disk. Returns `false` with the reason in `error` if validation or the write fails, without changing the in-memory index. |
| `bool borrarEscena(const std::string & id,std::string & error)` | Removes the scene from the index, writes it and then deletes its files and its saved state. Returns `false` with the reason in `error` if it does not exist, is the open scene, or writing the index fails. |
| `bool marcarEscenaInicial(const std::string & id,std::string & error)` | Marks the scene as the one that starts the game and writes the index. Returns `false` with the reason in `error` if the validation or the write fails. |
| `void fijarAlCambiarEscena(std::function<void ()> cb)` | Registers the function invoked when the open scene or the scene index changes. |
| `void revisarArchivosExternosProyecto(float dt)` | Updates the `Memory/` watcher and records external configuration or index changes; outside play mode it applies the external configuration and rereads the index, opening the initial scene if the open one disappeared. |
| `void revisarIndiceEscenasExterno()` | Calls `revisarArchivosExternosProyecto` with a step of 0.016 s. |
| `void notificarConfigProyectoGuardada()` | Marks the project configuration as synchronized with the disk after its own save, so that it is not taken as an external change. |
| `CatalogoEscenasJuego::Catalogo catalogoJuego()` | Refreshes the index and configuration if they changed on disk and returns the scene catalog for the running game, with the active camera of each scene; empty if there is no project. |
| `void fijarArrancarEnEscenaInicial(bool inicial)` | Indicates whether loading the index opens the initial scene instead of the last one opened in the editor. |
| `void configurarVigilanteMemory()` | Clears the pending external changes and configures the watcher on the `Memory/` folder, the configuration and the index of the active project, or clears it if there is no project. |
| `void recordarSelloIndice()` | Marks the scene index as synchronized with the disk. |
| `void recordarSelloConfig()` | Marks the project configuration as synchronized with the disk. |
| `bool refrescarIndiceDesdeDiscoSiCambio()` | If the index changed on disk, rereads it and marks it synchronized. Returns `true` if it replaced it and `false` if there is no project, it did not change or it could not be read. |
| `void aplicarConfigExternaEnEditor()` | Reloads the project configuration modified outside the editor and, if it changed, applies windows, gizmo, active camera and editing camera to the scene and the GUI. |
| `void cargarIndiceEscenas()` | Reads the project's scene index (or uses the default index if it is corrupted), configures the watcher and chooses the scene to open: the initial scene if requested, or the last opened scene if it still exists; adjusts the saved cameras of that scene. |
| `bool escribirIndiceEscenas(std::string & error)` | Writes the scene index to disk and marks it as synchronized. Returns `false` with the reason in `error` on failure. |
| `void cargarEscenaActual()` | Clears the undo history, sets the dimension, loads the open scene and applies to it the saved active camera and editing camera. |
| `void guardarEstadoActivo()` | If there is an active project, saves the state of windows, gizmo and cameras into its configuration and writes it to disk. |
| `void entrar(const std::string & destino)` | Switches the active project to `destino`: records the access, sets the assets root, clears global registries and caches, switches the layout, loads configuration and index, restores windows, loads the scene with the correct dimension, applies gizmo and cameras and notifies the project and scene changes. |
| `void procesarCargaIniDiferida()` | Runs the pending load of the project's layout; must be called after `ImGui::NewFrame()`. |
| `void enfocarVistaEscenaAlEntrar()` | Activates the Scene workspace, closes the text editor and requests focusing the Scene view tab once the layout is loaded. |
| `void aplicarFocoVistaEscenaSiPendiente()` | Focuses the Scene view tab if there was a pending request and the layout has already loaded. |

## [`Proyectos/GestorDeProyectosEscenas.cpp`](../../FunshiEngineGL/src/Proyectos/GestorDeProyectosEscenas.cpp)

### Free and internal functions

| Function | Description |
|---|---|
| `std::string bbddDe(const std::string & prefijo)` | Returns the path of a scene's object index: the prefix followed by `BBDDObjetos.txt`. |
| `std::string manifiestoDe(const std::string & prefijo)` | Returns the path of a scene's assets manifest: the prefix followed by `SceneAssets.json`. |
| `std::string carpetaDe(const std::string & prefijo)` | Returns the objects folder of a scene: the prefix followed by `/`. |

## [`Proyectos/LayoutInterfazProyecto.h`](../../FunshiEngineGL/src/Proyectos/LayoutInterfazProyecto.h)

### `class LayoutInterfazProyecto`

Manages the ImGui layout file (`imgui.ini`) of the active project, saved in its `Memory/` folder: decides which file ImGui uses, dumps the layout of the outgoing project and loads that of the incoming one on the next frame, when its windows already exist.

| Function | Description |
|---|---|
| `void fijarImguiIO(ImGuiIO * io)` | Assigns the `ImGuiIO` on which the layout file is configured. |
| `void aplicarProyecto(const std::string & nombreProyecto)` | Sets the given project's `imgui.ini` as the ImGui layout file, or none if the name is empty. |
| `void conmutarProyecto(const std::string & nombreProyecto)` | Dumps the current layout, applies the given project's layout and schedules its deferred load and the focus on the scene view. |
| `void volcarLayoutVigente()` | Writes the current layout to disk in ImGui's active file, if there is one. |
| `void procesarCargaDiferida()` | If there is a pending load, reads the layout from disk with `ImGui::LoadIniSettingsFromDisk` and marks the dock nodes as alive in the current frame so that they keep their docking. |
| `void pedirFocoVistaEscena()` | Records a request to focus the Scene view tab. |
| `void aplicarFocoVistaEscenaSiPendiente()` | If there is a focus request and no load is pending, selects the Scene view tab in its dock and gives it focus; waits if the window does not exist yet. |

## [`Proyectos/VigilanteArchivosMemory.h`](../../FunshiEngineGL/src/Proyectos/VigilanteArchivosMemory.h)

### `class VigilanteArchivosMemory`

Detects external changes to `ConfiguracionProyecto.json` and `Escenas.json` inside `Memory/` by comparing stamps (existence, date and size). Uses `FileSystemWatcher` to know when to query the disk, with fallback polling and a settling time before reporting a change; it is not copyable.

| Function | Description |
|---|---|
| `VigilanteArchivosMemory()` | Default constructor: unconfigured watcher. |
| `~VigilanteArchivosMemory()` | Default destructor: releases its own `FileSystemWatcher`. |
| `VigilanteArchivosMemory(const VigilanteArchivosMemory &) = delete` | Deleted copy constructor: `VigilanteArchivosMemory` cannot be copied. |
| `VigilanteArchivosMemory & operator =(const VigilanteArchivosMemory &) = delete` | Deleted copy assignment operator: `VigilanteArchivosMemory` cannot be copied. |
| `void configurar(const std::string & directorioMemory,const std::string & rutaConfig,const std::string & rutaIndice,float debounceSegundos=0.15f)` | Configures the configuration and index paths and the settling time, creates a `FileSystemWatcher` on the `Memory/` folder if it exists and takes the current stamps as synchronized. |
| `void limpiar()` | Releases the watcher and returns to the unconfigured state. |
| `void marcarConfigSincronizada()` | Consumes the watcher's notifications and takes the current configuration stamp as synchronized, discarding the stabilization in progress. |
| `void marcarIndiceSincronizado()` | Consumes the watcher's notifications and takes the current index stamp as synchronized, discarding the stabilization in progress. |
| `void actualizar(float dt,bool & outCambioConfig,bool & outCambioIndice)` | Advances `dt` and decides whether to query stamps: when the watcher reported activity or the fallback polling expires (2.5 s with native watching, 0.5 s without it). Writes to the outputs whether the configuration or the index changed stably. |
| `bool configCambioEnDisco() const` | Computes the current configuration stamp and returns `true` if it differs from the synchronized one. |
| `bool indiceCambioEnDisco() const` | Computes the index's current stamp and returns `true` if it differs from the synchronized one. |
| `static SelloArchivo calcularSello(const std::string & ruta)` | Returns the stamp of the regular file at `ruta` (existence, date in nanoseconds and size); if the path is empty or is not a regular file it returns a nonexistent stamp. |
| `bool evaluarArchivo(EstadoArchivo & estado,float dt,bool revisarSello)` | If `revisarSello`, compares the current stamp with the synchronized one and starts or restarts the settling; when the stamp stays the same for the settling time it returns `true` if it differs from the synchronized one, and `false` in any other case. |

### `struct VigilanteArchivosMemory::SelloArchivo`

Fingerprint of a file for detecting changes: whether it exists, modification date in nanoseconds and size in bytes.

| Function | Description |
|---|---|
| `bool operator ==(const SelloArchivo & otro) const` | Returns `true` if existence, date and size match. |
| `bool operator !=(const SelloArchivo & otro) const` | Returns `true` if any of the three fields differs. |

### `struct VigilanteArchivosMemory::EstadoArchivo`

Watch state of a file: path, last synchronized stamp, last observed stamp, and accumulator of the pending settling time.
