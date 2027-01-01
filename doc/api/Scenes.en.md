# API Reference — Scenes

[Español](Scenes.md) · **English** · [Português](Scenes.pt.md) · [Русский](Scenes.ru.md) · [Deutsch](Scenes.de.md) · [日本語](Scenes.ja.md)

The engine's game and editing scene. `GameScene` owns the object registry, physics, assets, shaders, the renderer, audio, script input and particles, advances the simulation in play mode, handles scene changes and persistent objects, saves and restores the pre-simulation state and draws the scene and the editor windows; `VigilanteEscenaExterna` detects changes on disk made by other processes.

Each file of `FunshiEngineGL/src/` is listed with its classes, structs, unions and enums; under each type, a table lists all of its member functions. Functions that do not belong to a type (free, namespace-level or file-internal) are listed at the end of each file.

## Files at the root of `Scenes/`

### [`Scenes/GameScene.h`](../../FunshiEngineGL/src/Scenes/GameScene.h)

#### `class GameScene`

Engine scene used by the editor and by the exported game (without `GUIManager`). Owns the `SceneRegistry`, the physics, the asset, texture, material and shader managers, the `SceneRenderer`, the `EditorController`, serialization, audio, script input, particles, cameras and the game interface; advances the simulation in `update`, draws each frame in `gameScene` and, in the editor, shows the scene panel, the gizmo and the auxiliary windows.

| Function | Description |
|---|---|
| `void asegurarGrilla()` | In projects where the grid should be seeded (3D), creates under the root a simple object named `Grilla` with a `Transform` at y = -0.5 and a `Grid` component if the scene does not already have an object with that name. |
| `void configurarResolverObjetosScripts()` | Installs in `ReflejoScripts` the object-by-name resolver and the component resolver, which resolves an object's `InterfaceComponent` and `Canvas` by name and obtains the name of a component's owner object. |
| `void configurarResolverObjetosEditor()` | Installs the same object and component resolvers as in play mode for use in the editor (serialization and dragging objects onto script fields). |
| `void sincronizarAudioPlay(bool entrarEnPlay,bool conservarMusica=false)` | Injects the audio engine into the scene's `AudioSource` and `Musica` components; on entering play it plays those with autoplay (without cutting the same music list if `conservarMusica`) and on leaving it stops them, also stopping all music and restoring volumes unless the music is kept. |
| `void recargarEscenaDesdeDisco()` | Reloads the current scene from disk, first releasing unused objects, meshes and textures, and restores the selection and the tree's open nodes; does nothing if the scene file does not exist. Reports the reload in the status bar. |
| `void limpiarDirtyEscena()` | Removes the modified mark from the root and from all the objects in the scene. |
| `bool guardarSnapshotSimulacion()` | Saves the scene in memory (index and one FOB2 binary per object, with the same bytes as saving to disk and reassigning the live scene's ids 0) to restore it when stopping or restarting the simulation or when returning to the start scene, and remembers the active camera. It validates the snapshot once when saving it. Returns `false` if it could not create a valid snapshot. |
| `bool snapshotSimulacionDisponible() const` | Indicates whether there is a valid simulation snapshot in memory. |
| `bool restaurarSnapshotSimulacion()` | Validates the snapshot with `snapshotSimulacionDisponible` and restores it with `restaurarSnapshotSimulacionValidado`. Returns `false` if there is no valid snapshot. |
| `bool restaurarSnapshotSimulacionValidado()` | Loads the scene from the simulation snapshot without validating it again, clearing the game interface, the canvas tools and the renderer caches, prepares the scene with the saved active camera and keeps the tree's selection and open nodes. Used by the reset, which validates the snapshot before stopping the scripts. Returns `false` if there is no serializer. |
| `void eliminarSnapshotSimulacion()` | Releases the simulation snapshot in memory, if it exists. |
| `void conectarEscenasScript()` | Configures which scenes are available and publishes the scene services to scripts (request a change by name or index, reload, query the current one, carry or keep objects between scenes); also allows the network server to request scene changes. |
| `void inicializarSimulacionEscena(bool porCambioEscena)` | Prepares the simulation when entering play or after a scene change: at the start of play it saves the undo mark and the change state, starts the scene catalog and creates the snapshot (only in the editor); then it synchronizes the rigid bodies with their objects, starts the audio, injects the script services and queues the loading of scripts. The bodies come from the registry's `RigidBody` view. |
| `void ejecutarInicioScriptsEscena()` | Calls `iniciarSiNecesario` on each script of the active objects, resolving each object by handle to tolerate additions and removals during the traversal. The objects come from the registry's `Script` view; their handles are copied before calling the scripts. |
| `void sincronizarScriptsActivosEscena()` | Calls `sincronizarEstadoActivo` on each script of all objects (active or not) to emit `onEnable` and `onDisable` according to their state, resolving each object by handle. The objects come from the registry's `Script` view; their handles are copied before calling the scripts. |
| `void aplicarCambioEscenaPendiente()` | Applies the scene change requested by a script: notifies the unload, extracts the persistent or carried subtrees, stops the scripts of the outgoing scene, loads the destination (from the snapshot if it is the initial one), removes duplicates of unique persistent objects, restores the transferred subtrees and starts the new scene with its scripts. |
| `void avisarEscenaCargadaSiCorresponde()` | If the load notification is flagged and nothing is left to compile, emits to the scripts the scene loaded notification and event, and releases the network messages held during loading. |
| `bool cargarEscenaJuego(const CatalogoEscenasJuego::Escena & escena)` | Loads a catalog scene from its files and its asset manifest, prepares it with its active camera, and frees unused meshes and textures. Returns `false` if there is no serializer or the scene file does not exist. |
| `void prepararEscenaCargadaJuego(int camaraActivaId,bool preservarEstado=false)` | Registers the rigid bodies of the loaded scene, removes the inspectors, relinks the object tree (keeping its state if `preservarEstado`) without selection, resets the cache and the camera counter and activates the camera with the given id. |
| `bool llevarObjetoAEscena(GameObject * objeto)` | Marks the object to be moved to the next scene. Returns `false` outside of play, if it is the root or if it does not belong to the scene. |
| `bool mantenerObjetoEntreEscenas(GameObject * objeto,bool mantener)` | Adds or removes the object from the list of objects persistent across scenes; when removing it, also takes it out of the unique persistent ones. Returns `false` outside of play, if it is the root or if it does not belong to the scene. |
| `bool mantenerObjetoUnicoEntreEscenas(GameObject * objeto,const std::string & clave,bool reemplazarCopiasPorNombre=false)` | Registers the object as uniquely persistent with the given key. If there is already another live object with that key, deactivates this one, requests its destruction and returns `false`; also returns `false` outside of play, with an empty key or if the object is not valid. |
| `bool esObjetoPersistente(const GameObject * objeto) const` | Indicates whether the object is marked as persistent across scenes during play: some mark holds that address and its handle still resolves to it. It does not dereference the received pointer. |
| `void pintarPanelSceneView()` | Draws the editor's scene panel window with the control bar, the render texture (or the phone simulator frame) and the statistics overlay, and stores its rectangle and whether the mouse is over it. Draws nothing in game mode or with the GUI hidden. |
| `void pintarViewportsGUI()` | Draws a window for each camera preview with its vertically flipped texture and accepts dropping files onto it to create the corresponding object. |
| `void pintarInterfacesJuego()` | Draws the phone simulator frame in play when it is active and the game interface's web HUD, which receives input if ImGui does not capture the mouse. |
| `void actualizarInterfazNativa()` | Updates the state of the native interface widgets with the active camera and the script input, before the frame's scripts run. |
| `void pintarInterfazNativa()` | Draws the scene's native interface (screen canvas). |
| `VistaEscena vistaEscenaEditor(bool usarPanelSceneView) const` | Returns the editor's scene view: the scene panel rectangle and whether the mouse is over it, or the whole window and whether ImGui is not capturing the mouse. |
| `PantallaCanvasEditor pantallaCanvasEditor() const` | Returns the fixed screen of the phone simulator (position, scale and resolution) when it is active in the editor, or a non-fixed screen otherwise. |
| `bool interfazNativaHabilitada() const` | Indicates whether the native interface is enabled: in the exported game or in game mode. |
| `void pintarVistaInterfaz()` | Draws the editor's interface preview window for the selected object. |
| `void pintarMenuContextualViewport()` | Draws the viewport's context menu with the actions to create a simple object and add a camera. |
| `void encolarScriptsIniciales()` | Queues the scene scripts in the script compiler when the simulation starts. |
| `void procesarColaCompilacion()` | Advances the scene's script compilation and loading queue. |
| `void limpiarColaCompilacion()` | Empties the scene's script compilation queue. |
| `GameScene(GUIManager * managerGUI,Rendering::Backend::IRenderBackend & backend)` | Constructs the scene with all its subsystems on the given backend; with a `GUIManager` it also creates the gizmo, the material preview and the change tracker, and binds the editor GUI. Ensures the grid exists and installs the script resolvers. |
| `~GameScene()` | Unbinds the GUI and the compiler, removes the script resolvers, deletes the snapshot, releases the renderer and game interface resources and empties the scene. |
| `ListaDE<GameObject * > * getGameObjectsScene()` | Refreshes the registry's object view and returns the scene's list of `GameObject` instances. |
| `void saveScene(const std::string & filename)` | Saves the scene with the given prefix, clears the modified flags, regenerates the `SceneAssets.json` asset manifest and records the save in the change tracker. |
| `bool isStart()` | Indicates whether the simulation is in progress (play mode). |
| `void setStart(bool activo)` | Sets whether the simulation is running; it is decided by the state machine at the start of each frame. |
| `void setModoJuego(bool juego)` | Sets whether the scene is in play mode (without the editor GUI) or in debug mode. |
| `void solicitarResetSimulacion()` | Requests restoring the simulation to its initial state on the next `update` if it is running. |
| `void cerrarSimulacionAntesDeGuardar()` | Ends the simulation before saving: if it was running, executes a stopping `update` that restores the previous state; otherwise, only deletes the snapshot. |
| `void limpiarRuntimeSimulacion(bool finPartida=true)` | Stops the scripts (`detener`), empties the compilation queue, stops the audio and disconnects the script services; with `finPartida` it also waits for the saves, cancels the tasks, clears the persistent ones, disconnects the network and clears the match data and the event listeners. |
| `bool isSimulacionPausada() const` | Indicates whether the simulation is paused. |
| `void setSimulacionPausada(bool pausada)` | Pauses or resumes the simulation without leaving play. |
| `void loadScene(const std::string & pathTxt,const std::string & semiPath)` | Loads the scene from the index and the binaries directory: deduces the project's `Memory` directory, applies the assets manifest, registers the rigid bodies, in the editor ensures the grid and repairs nonexistent paths (saving if there were any), releases unused resources and records the load in the change tracker. |
| `bool tieneCambiosSinGuardar() const` | Indicates whether the change tracker marks the scene as having unsaved changes. |
| `void limpiarDeshacer()` | Empties the editor's undo history and resets the size recorded in the change tracker. |
| `static bool validarIndiceSnapshot(const std::string & indicePath,const std::string & directorioScene)` | Validates a snapshot index: the non-empty file must list at least one object and each listed name (without markers or comments) must be a non-empty file in `directorioScene`. |
| `void fijarFuenteEscenas(std::function<CatalogoEscenasJuego::Catalogo ()> fuente)` | Sets the function that provides the game's scene catalog when entering play mode. |
| `bool solicitarCambioEscena(const std::string & nombreOId)` | Requests switching to the scene with that name or id; the change is applied at the end of `update`. Returns `false` outside play or if the scene is not available. |
| `const std::string & escenaJuegoActual() const` | Returns the id of the current game scene. |
| `void configurarProyecto(const std::string & nombreProyecto)` | Configures the active project: sets its name, creates its `Memory` directory, loads the input actions and the performance configuration from there and associates the Git window with the project. |
| `AudioEngine * getAudioEngine() const` | Returns the scene's audio engine. |
| `void GUI()` | Draws the editor GUI: object tree, inspector, scene panel, previews, auxiliary windows, status bar, scenes panel, menu bar, terminal, text editor and effects workshop, with transparency according to the editor's visibility. Does nothing without a `GUIManager`. |
| `void pintarVentanaCamaras()` | Draws the cameras window with the list of the scene's cameras to choose the active one, enable its preview or delete them, and a button to create a camera at the active view. |
| `void pintarVentanaAccionesJuego()` | Draws the editing window for the game's input actions. |
| `void pintarVentanaRendimiento()` | Draws the performance toggles window, which saves to the project file. |
| `void pintarVentanaGit()` | Draws the version control window, locked while the simulation runs. |
| `void solicitarMenuContextualViewport(float x,float y)` | Requests opening the viewport context menu at the given position; ignored in play mode. |
| `void update(float deltaTime)` | Advances one frame: music, tracking of external changes, native interface and particles; handles the reset and the transitions into and out of play (restoring the snapshot); and in play, without pause or an active gizmo, advances physics, notifies contacts and collisions, processes tasks, updates the objects and applies additions, removals and scene changes requested by scripts. Before emitting particles it computes the global transforms in pre-order with `SceneRegistry::actualizarTransformsGlobales`. |
| `void emitirParticulas(float deltaTime)` | Makes each active `EmisorParticulas` emit from its global position and rotation, reducing emission by distance to the last frame's camera if configured. Does nothing with a non-positive `deltaTime`. It traverses the registry's `EmisorParticulas` view. |
| `void registrarTeclaScript(int key,int action)` | Records a keyboard event in the script input and in the game interface. |
| `void registrarMouseScript(double x,double y)` | Records mouse movement in the script input. |
| `void registrarBotonMouseScript(int button,int action)` | Records a mouse button event in the script input. |
| `void registrarGamepadScript(const unsigned char * botones,int numBotones,const float * ejes,int numEjes)` | Updates the gamepad button and axis state in the script input. |
| `void descartarDeltaMouseScript()` | Discards the accumulated mouse displacement in the scripts' input. |
| `InputScripts & getInputScripts()` | Returns the scene's scripts input. |
| `const InputScripts & getInputScripts() const` | Returns the scene's scripts input as a constant reference. |
| `bool cargarAccionesJuego(const std::string & rutaArchivo,bool esBase=true)` | Loads input actions from the file, as the base or as the player's profile. Returns `true` if it succeeded. |
| `bool guardarAccionesJuego() const` | Saves the input actions profile. Returns `true` if it succeeded. |
| `bool cursorBloqueadoPorScripts() const` | Indicates whether scripts locked the cursor. |
| `bool ratonSobreInterfazNativa() const` | Indicates whether the mouse is over a widget of the native interface. |
| `bool resolverCentroWidgetCanvas(const std::string & nombreWidget,float & outX,float & outY)` | Searches by name for a visible widget in the screen canvases, starting from the last one, and writes its center in window coordinates (taking the phone simulator into account). Returns `false` if it is not found. |
| `void actualizarCanvas3D(const EntradaUI & entrada,Vec2UI raton,float anchoVista,float altoVista,bool capturado)` | Updates the interaction of the 3D canvases with the UI input, the mouse position and the view size, using the active camera. |
| `void gameScene()` | Draws the frame: collects the lights, builds the `FrameContext`, decides the target (panel, full screen or transition between both), updates the audio listener, renders the scene, processes the tilemap, terrain and canvas tools, the selection, the GUI, file dragging, the game interfaces, the loading screen and the gizmo. Before collecting the lights it computes the global transforms in pre-order with `SceneRegistry::actualizarTransformsGlobales`. |
| `void setGizmoOperation(OperacionGizmo operation)` | Sets the gizmo operation (translate, rotate or scale). |
| `void setProveedorAtajos(std::function<const MapaAtajosEditor * ()> proveedor)` | Sets the function that provides the editor's shortcut map to the gizmo. |
| `OperacionGizmo getGizmoOperation() const` | Returns the gizmo operation, or `Trasladar` if there is no gizmo. |
| `bool isGizmoGlobal() const` | Indicates whether the gizmo operates in global coordinates. |
| `void setGizmoGlobal(bool global)` | Sets whether the gizmo operates in global or local coordinates. |
| `bool isGizmoCapturingInput() const` | Indicates whether the gizmo is capturing input. |
| `bool gizmoInUse() const` | Indicates whether the gizmo is being manipulated. |
| `void alternarGuiaEje(int eje)` | Toggles the guide for the given axis on the selected object; with no selection it removes it. |
| `int getGuiaEje() const` | Returns the active guide's axis, or -1 if there is none. |
| `bool hayGuiaEje() const` | Indicates whether there is an active axis guide. |
| `void clearGuiaEje()` | Removes the active axis guide. |
| `void mostrarMensaje(const std::string & mensaje)` | Shows a message in the editor's status bar; does nothing without `GUIManager`. |
| `GameObject * pickObject(float mouseX,float mouseY)` | Returns the object under the mouse position with the viewport camera, or `nullptr` if there is no gizmo or no object. |
| `CameraComponent * getActiveCamera()` | Returns the game's active camera, seeding it if needed according to the project's dimension. |
| `CameraComponent * getEditorCamera()` | Returns the editor's free camera. |
| `GameObject * getEditorCameraObject()` | Returns the editor's free camera object. |
| `CameraComponent * getViewportCamera()` | Returns the viewport camera: the game camera in game mode or in the exported game, and the editor camera otherwise. |
| `GameObject * getViewportCameraObject()` | Returns the viewport camera's object with the same criterion as `getViewportCamera`. |
| `CamaraEdicion obtenerEstadoCamaraEdicion() const` | Returns the savable state of the editor camera. |
| `void aplicarEstadoCamaraEdicion(const CamaraEdicion & estado)` | Applies a saved state to the editor camera. |
| `void setDimension(DimensionProyecto dimension)` | Sets the project dimension (2D or 3D) and adjusts the cameras to it. |
| `DimensionProyecto getDimensionProyecto() const` | Returns the project's dimension. |
| `void setActiveCamera(GameObject * object)` | Sets the game's active camera object. |
| `int getActiveCameraId() const` | Returns the active camera's id, or -1 if there is none. |
| `void setActiveCameraById(int id)` | Sets the active camera by object id. |
| `GameObject * agregarCamaraEnVistaActiva()` | Creates a camera at the position of the active view and returns it, or `nullptr` if it could not. |
| `GameObject * crearObjetoSimple()` | Creates a simple object under the root through an undoable command and selects it. Returns `nullptr` in game mode or if the controller or the registry is missing. |
| `void toggleEditorInterfaces()` | Toggles the visibility of the editor GUI. |
| `void setMenuActivo(bool activo)` | Shows or hides the editor GUI. |
| `void habilitarEditorInmediato()` | Shows the editor GUI without a viewport transition. |
| `bool isEditorActivo() const` | Indicates whether the editor GUI is visible. |
| `bool isEditorGUIVisible() const` | Indicates whether the editor GUI is visible. |
| `float alphaEditorGUI() const` | Returns the opacity of the editor GUI: 0 in game mode or without an editor, a smooth curve during the viewport transition, and 1 or 0 according to its visibility. |
| `bool isModoJuego() const` | Indicates whether the scene is in game mode. |
| `bool ratonSobreSceneView() const` | Indicates whether the scene panel is active and the mouse is over it. |
| `ModoViewport getModoViewport() const` | Returns the viewport's interaction mode, or `Seleccion` if there is no controller. |
| `void setModoViewport(ModoViewport modo)` | Sets the viewport interaction mode. |
| `bool viewportPanBloqueado() const` | Indicates whether viewport panning is locked: the gizmo or a canvas is using the mouse, or the terrain tool or the tilemap tool is active on an object with a `Tilemap`. |
| `float altoViewportActivo() const` | Returns the height of the scene panel if it is active, or that of the last framebuffer (720 by default). |
| `void solicitarSeleccionClic(float x,float y,bool conShift)` | Records a selection click at the given position, with or without Shift, to be processed on the next frame. |
| `void clearSelection()` | Clears the selection in the object tree. |
| `std::vector<GameObject * > objetosVisiblesArbol() const` | Returns the objects in the visible order of the editor's tree (without the root), or all the scene's objects if the tree gives none. |
| `SistemaParticulas & getSistemaParticulas()` | Returns the scene's particle system. |
| `const SistemaParticulas & getSistemaParticulas() const` | Returns the scene's particle system as a const reference. |
| `EditorController * getEditorController()` | Returns the editor controller. |
| `const EditorController * getEditorController() const` | Returns the editor controller as a constant pointer. |
| `float getSensibilidadCamara() const` | Returns the rotation sensitivity of the editor camera (0.15 without a camera manager). |
| `void setSensibilidadCamara(float sensibilidad)` | Sets the rotation sensitivity of the editor camera. |
| `float getSensibilidadMovimientoCamara() const` | Returns the movement sensitivity of the editor camera (1 without a camera manager). |
| `void setSensibilidadMovimientoCamara(float sensibilidad)` | Sets the movement sensitivity of the editor camera. |
| `const Apariencia & getApariencia() const` | Returns the scene's appearance profile. |
| `void setApariencia(const Apariencia & valor)` | Replaces the scene's appearance profile. |
| `PropiedadesEscena * propiedadesEscena() const` | Returns the `PropiedadesEscena` component of the root, or `nullptr` if it does not exist. |
| `void colorFondo(float out[3]) const` | Writes the frame's background color: the scene's own 2D background in 2D projects if enabled, or the effective background of the appearance profile. |
| `void aplicarPropiedadesEscena()` | Applies the ambient light from the scene properties to the lighting system and its gravity to physics when it changed. |
| `bool getVentanaCamarasAbierta() const` | Indicates whether the cameras window is open. |
| `void setVentanaCamarasAbierta(bool abierta)` | Opens or closes the cameras window. |
| `bool getVentanaAccionesAbierta() const` | Indicates whether the game actions window is open. |
| `void setVentanaAccionesAbierta(bool abierta)` | Opens or closes the game actions window. |
| `void setVentanaRendimientoAbierta(bool abierta)` | Opens or closes the performance window. |
| `void setVentanaGitAbierta(bool abierta)` | Opens or closes the version control window. |
| `void fijarGuardarProyecto(std::function<void ()> guardar)` | Sets the scene and project save function that the Git window calls before committing a version. |
| `bool cargarRendimiento(const std::string & rutaArchivo)` | Loads the performance configuration from the file into `ConfigRendimiento::actual()` (default values if it does not exist), reporting errors on `stderr`. Returns `true` on success. |
| `bool guardarRendimiento() const` | Saves the current performance configuration to the project file. Returns `false` if there is no configured project or the write fails. |
| `void setMargenesSegurosUI(float izquierda,float derecha,float arriba,float abajo)` | Sets the game interface's safe screen margins. |
| `bool compilacionEnCurso() const` | Indicates whether scripts are being compiled or loaded. |
| `const std::string & cargaActual() const` | Returns the name of the script being loaded. |
| `std::size_t cargaHecha() const` | Returns the number of scripts already loaded in the current load. |
| `std::size_t cargaTotal() const` | Returns the total number of scripts in the current load. |
| `const std::vector<ScriptRuntime::ResultadoCarga> & resultadosCarga() const` | Returns the load results of each script. |
| `void descargarScripts()` | Unloads all scripts in the scene. |

#### `struct GameScene::ObjetoRetenido`

Object marked across frames to take it to the next scene or keep it across scenes: its address and its `ObjetoHandle`. It stays valid only while the registry resolves that handle to the same address.

#### `struct GameScene::PersistenteUnico`

Record of a unique persistent object across scenes: key, object, id of the source scene, original id and name, and whether copies with the same name in the destination scene must be removed. The object is stored with its `ObjetoHandle` and counts while the registry resolves that handle to the same address.

### [`Scenes/GameSceneEscenasJuego.cpp`](../../FunshiEngineGL/src/Scenes/GameSceneEscenasJuego.cpp)

#### `struct GameScene::aplicarCambioEscenaPendiente::SubarbolTransferido`

Subtree of objects extracted from the outgoing scene, with ownership of its objects, to restore it in the destination scene.

#### Free and internal functions

| Function | Description |
|---|---|
| `bool archivosEscenaExisten(const CatalogoEscenasJuego::Escena & escena)` | Indicates whether the scene's index file exists. |
| `bool esDescendienteDeAlguno(const GameObject * candidato,const std::unordered_set<const GameObject * > & conjunto)` | Indicates whether any ancestor of the object belongs to the set. |
| `bool esElMismo(GameObject * objeto,ObjetoHandle handle,const GameObject * vivo)` | Indicates whether the stored instance (address and handle) is the live object `vivo`: same address and same handle. |
| `void quitarRigidBodiesDeSubarbol(GameObject * raiz,PhysicsEngine * fisica)` | Removes from physics the rigid bodies of the object and of all its descendants. |
| `void refrescarRigidBodiesDeSubarbol(GameObject * raiz,EditorController * editor)` | Registers again in physics the rigid bodies of the object and of all its descendants. |
| `bool subarbolContiene(const GameObject * raiz,const GameObject * buscado)` | Indicates whether `buscado` is the root of the subtree or one of its descendants. |

### [`Scenes/GameSceneSimulacion.cpp`](../../FunshiEngineGL/src/Scenes/GameSceneSimulacion.cpp)

#### Free and internal functions

| Function | Description |
|---|---|
| `std::unordered_set<std::string> recolectarRutasTexturaEscena(ListaDE<GameObject * > * objs)` | Returns the absolute paths of all the textures that the scene uses: material maps, sprites, tilesets, particles, terrain layers and skybox faces. |

### [`Scenes/VigilanteEscenaExterna.h`](../../FunshiEngineGL/src/Scenes/VigilanteEscenaExterna.h)

#### `class VigilanteEscenaExterna`

Watches the scene files on disk (index, manifest and `.db` binaries) to detect changes made by other processes, with debouncing, and maintains the `Memory/.editor_dirty` flag with the editor's PID when there are unsaved local changes.

| Function | Description |
|---|---|
| `VigilanteEscenaExterna()` | Default constructor: no configured paths. |
| `~VigilanteEscenaExterna()` | Destructor: removes the unsaved changes flag. |
| `VigilanteEscenaExterna(const VigilanteEscenaExterna &) = delete` | Deleted copy constructor: `VigilanteEscenaExterna` cannot be copied. |
| `VigilanteEscenaExterna & operator =(const VigilanteEscenaExterna &) = delete` | Deleted copy assignment operator: `VigilanteEscenaExterna` cannot be copied. |
| `void configurar(const std::string & directorioMemory,const std::string & pathTxt,const std::string & semiPath,float debounceSegundos=0.18f)` | Configures the `Memory` directory and the scene paths to watch, removes the previous flag, creates a `FileSystemWatcher` on `Memory/Binarios` if it exists and records the current stamp as synchronized. |
| `void marcarSincronizadoConDisco()` | Consumes the watcher's pending changes and records the current disk stamp as its own. |
| `void fijarCambiosSinGuardar(bool sucia)` | Changes the unsaved-changes state; if it ends up dirty it creates `.editor_dirty` with `pid=<pid>` and otherwise removes it. |
| `bool tieneCambiosSinGuardar() const` | Indicates whether there are unsaved local changes. |
| `void limpiarBanderaDirty()` | Marks the scene as unchanged and deletes the `.editor_dirty` file. |
| `bool actualizarYDetectarCambioExterno(float dt)` | Advances the clocks and, upon a watcher notification or when the polling interval expires (2.5 s with native watching, 0.35 s without it), compares the disk stamp. Returns `true` only once when the disk differs from the synchronized stamp and did not change during the debounce window. |
| `static bool hayCambiosSinGuardarEnDisco(const std::string & directorioMemory,int * outPid=nullptr)` | Indicates whether `.editor_dirty` exists in the `Memory` directory and belongs to a live process, returning its PID in `outPid`; if the process does not exist it deletes the file and returns `false`. |
| `static std::string rutaBanderaDirty(const std::string & directorioMemory)` | Returns the path of `.editor_dirty` within the `Memory` directory, or an empty string if the directory is empty. |
| `static SelloEscena calcularSelloDisco(const std::string & pathTxt,const std::string & semiPath)` | Computes the scene stamp from the index, its `SceneAssets.json` manifest and the `.db` files of the binaries directory. |

#### `struct VigilanteEscenaExterna::SelloEscena`

Stamp of a scene's on-disk state: maximum modification date in nanoseconds, number of files and total bytes.

| Function | Description |
|---|---|
| `bool operator ==(const SelloEscena & otro) const` | Compares the three fields of the stamp. |
| `bool operator !=(const SelloEscena & otro) const` | Returns the negation of equality. |

### [`Scenes/VigilanteEscenaExterna.cpp`](../../FunshiEngineGL/src/Scenes/VigilanteEscenaExterna.cpp)

#### Free and internal functions

| Function | Description |
|---|---|
| `int pidActual()` | Returns the identifier of the current process. |
| `bool procesoEstaVivo(int pid)` | Indicates whether a live process with that identifier exists. |
| `void acumularArchivo(const fs::path & ruta,VigilanteEscenaExterna::SelloEscena & sello)` | If the path is a regular file, updates the stamp with its maximum modification date in nanoseconds, adds its size and increments the file count. |
| `std::string rutaManifiestoDesdeTxt(const std::string & pathTxt)` | Returns the path of the `SceneAssets.json` manifest corresponding to an index ending in `BBDDObjetos.txt`, or an empty string if it does not have that suffix. |

## Scenes/Editor

Scene editor logic: the controller that centralizes selection, creation and deletion of objects, components, physics and undo/redo; the transform gizmo with picking; the viewport editing tools (2D and 3D Canvas, tilemap, terrain); dragging files into the scene; multi-editing; tracking of unsaved changes and several auxiliary editor windows (Git, game actions, performance).

### [`Scenes/Editor/ArrastreArchivos.h`](../../FunshiEngineGL/src/Scenes/Editor/ArrastreArchivos.h)

#### `struct ArrastreArchivos::Destino`

Destination of a file dropped into the scene: parent object (null for the root) and, if known, the world position where it was dropped.

#### `struct ArrastreArchivos::Resultado`

Result of using a dragged file: whether it succeeded, the created or modified object, and the reason when it fails.

#### Free and internal functions

| Function | Description |
|---|---|
| `bool aceptaEnEscena(TipoArchivo tipo)` | Indicates whether the file type can be dropped into the scene: any except `Desconocido` and `Proyecto`. |
| `bool aceptaEnObjeto(TipoArchivo tipo)` | Indicates whether the file type can be dropped onto an object; uses the same criterion as `aceptaEnEscena`. |
| `Resultado crearDesdeArchivo(EditorController & editor,const std::string & ruta,const Destino & destino)` | Creates an object in the scene from the dropped file: instantiates prefabs and, for the rest, validates the content, creates an object with the file's name and the corresponding component, places it at the target and inserts it through `CrearObjetoComando` if there is a command manager. Returns the `Resultado` with the created object or the reason for failure. |
| `Resultado aplicarAObjeto(EditorController & editor,GameObject & objeto,const std::string & ruta)` | Applies the dropped file to an existing object: instantiates prefabs as children, or configures the corresponding component and, if it is new, adds it with `AgregarComponenteComando` when there is a command manager. Returns the `Resultado` with the object or the reason for the failure. |

### [`Scenes/Editor/ArrastreArchivos.cpp`](../../FunshiEngineGL/src/Scenes/Editor/ArrastreArchivos.cpp)

#### Free and internal functions

| Function | Description |
|---|---|
| `Resultado fallo(const std::string & mensaje)` | Returns a failed `Resultado` with the given message. |
| `bool contenidoValido(TipoArchivo tipo,const std::string & ruta,std::string & motivo)` | Validates that the file can be used before creating anything: 3D models must have a format that Assimp imports and images must be readable. Returns `false` with the reason in `motivo` otherwise. |
| `template<typename T> T * componenteDe(GameObject & objeto,std::unique_ptr<Component> & nuevo)` | Returns the object's component of type `T` if it already exists; otherwise, creates a new one, stores it in `nuevo` without adding it to the object and returns its pointer. |
| `bool configurar(EditorController & editor,GameObject & objeto,TipoArchivo tipo,const std::string & ruta,std::unique_ptr<Component> & nuevo)` | Configures on the object the component corresponding to the file type, pointing to `ruta` (model, sprite, audio, tilemap with an initial layer, particle emitter, animator, animation graph on the existing animator, HTML interface or a new script). If the component has to be created it stores it in `nuevo`; returns `false` if the type is not supported. |
| `void colocar(GameObject * objeto,const Destino & destino)` | Moves the object to the target's position if the target has a position and the object has a `Transform`. |
| `Resultado instanciarPrefab(EditorController & editor,const std::string & ruta,GameObject * padre,const Destino & destino)` | Instantiates the prefab at `ruta` from the editor's prefab library under `padre` and places it at the destination. Returns the `Resultado` with the instantiated object, or a failure if the prefab cannot be read or instantiated. |

### [`Scenes/Editor/DropEscena.h`](../../FunshiEngineGL/src/Scenes/Editor/DropEscena.h)

#### Free and internal functions

| Function | Description |
|---|---|
| `void procesar(EditorController & editor,CameraComponent * camara,ListaDE<GameObject * > * objetos,GizmoController * picking,bool modo2D,bool enPanelSceneView=false,bool sobreSceneView=false,float vpX=0.f,float vpY=0.f,float vpW=0.f,float vpH=0.f)` | Handles dragging a file over the scene view: draws an indication of the action next to the cursor and, on drop, adds the script to the object under the mouse or creates an object at the given world point, and selects it. Ignores the drag if it is over another editor window; reports through `stderr` if it fails. |

### [`Scenes/Editor/DropEscena.cpp`](../../FunshiEngineGL/src/Scenes/Editor/DropEscena.cpp)

#### Free and internal functions

| Function | Description |
|---|---|
| `bool puntoBajoMouse(CameraComponent * camara,bool modo2D,glm::vec3 & punto,bool enPanel,float vpX,float vpY,float vpW,float vpH)` | Computes in `punto` the world position under the mouse by intersecting the camera ray with the plane Z = 0 in 2D or Y = 0 in 3D; if it does not intersect it uses a point at a fixed distance along the ray. Returns `false` if there is no camera, the area is null or the ray cannot be built. |
| `bool esScript(TipoArchivo tipo)` | Indicates whether the file type is a script (C++, Java, Rust or Kotlin). |

### [`Scenes/Editor/EdicionCanvasComun.h`](../../FunshiEngineGL/src/Scenes/Editor/EdicionCanvasComun.h)

#### Free and internal functions

| Function | Description |
|---|---|
| `inline GeometriaUI geometriaDe(const funshi::escena::RectTransformUI & d)` | Converts the serialized data of a `RectTransformUI` (anchors, pivot, position and size) into a `GeometriaUI`. |
| `inline void escribir(const GeometriaUI & g,funshi::escena::RectTransformUI & d)` | Copies the pivot, position and size of a `GeometriaUI` into the data of a `RectTransformUI`, without modifying the anchors. |
| `inline bool iguales(const funshi::escena::RectTransformUI & a,const funshi::escena::RectTransformUI & b)` | Indicates whether two `RectTransformUI` have exactly the same anchors, pivot, position and size. |
| `inline GameObject * hijoHacia(GameObject * ancestro,GameObject * objeto)` | Returns the direct child of `ancestro` on the path to `objeto`, or `nullptr` if `ancestro` does not contain `objeto` (traverses at most 256 levels). |
| `inline GameObject * elegirDelMismoNivel(GameObject * canvas,GameObject * seleccionado,GameObject * arriba)` | Returns the element that a click on `arriba` (the topmost element under the mouse) should select: the child of the common ancestor with the selection that leads to `arriba`, so that a click on a button's label selects the button. |

### [`Scenes/Editor/EdicionMultiple.h`](../../FunshiEngineGL/src/Scenes/Editor/EdicionMultiple.h)

#### `class EdicionMultiple::Replicador`

Replicates to the other selected objects the changes made to a component of the main object: takes a snapshot of its variables before drawing the panel, compares afterwards and writes the differences, accumulating the writes to generate a single undo command.

| Function | Description |
|---|---|
| `void antes(Component & primario,const std::string & clave)` | Stores the key and a snapshot of the main component's variables before drawing its panel. |
| `std::size_t despues(Component & primario,const std::vector<GameObject * > & otros,const AlEscribir & alEscribir)` | Compares the main component's current variables with the snapshot, writes each changed variable to the same component of the other objects recording the original and final values, and updates the snapshot. Returns how many variables changed. |
| `bool hayPendiente() const` | Indicates whether there are replicated writes pending to be closed in a command. |
| `std::unique_ptr<IComando> cerrar(Localizar localizar,AlEscribir alEscribir)` | Creates an already-applied command with the pending writes, which locates the objects by identifier on undo or redo, and empties the list. Returns `nullptr` if there are no writes. |
| `void descartar()` | Discards the pending writes without creating a command. |
| `const std::vector<Escritura> & escrituras() const` | Returns the list of pending writes. |

#### `struct EdicionMultiple::Replicador::Escritura`

Write replicated to an object: object identifier, component key, variable name, and its original and final values as text.

#### Free and internal functions

| Function | Description |
|---|---|
| `std::string clave(Component & componente)` | Returns the key that identifies the same component across different objects: the type name and, for a `Script`, also the path of its file. |
| `std::string tipoDeClave(const std::string & clave)` | Returns the catalog type contained in a key, that is, the text before the first `:` (`"Script:ruta"` gives `"Script"`). |
| `Component * buscar(GameObject & objeto,const std::string & clave)` | Returns the object's first component with the given key, or `nullptr` if it has none. |
| `std::vector<std::string> clavesComunes(const std::vector<GameObject * > & objetos)` | Returns the component keys present in all objects, in the order they appear in the first one and without repetition. |
| `bool tieneVariables(const std::string & clave)` | Indicates whether the property catalog knows variables for the key's type, that is, whether its changes can be replicated. |
| `Valores leer(Component & componente,const std::string & clave)` | Returns the (name, value as text) pairs of the catalog variables for the component, or an empty list if the type has no variables. |

### [`Scenes/Editor/EdicionMultiple.cpp`](../../FunshiEngineGL/src/Scenes/Editor/EdicionMultiple.cpp)

#### `class EdicionMultiple::(anonymous)::ComandoReplica`

Undo command that applies a set of writes replicated across several objects: on execute it writes the final values and on undo it restores the original ones in reverse order, locating the objects by identifier.

| Function | Description |
|---|---|
| `ComandoReplica(std::vector<Replicador::Escritura> escrituras,Replicador::Localizar localizar,Replicador::AlEscribir alEscribir)` | Constructor: stores the writes, the function that locates objects by identifier, and the callback called after each write. |
| `void ejecutar() override` | Writes to each object the final value of each replicated write. |
| `void deshacer() override` | Restores in reverse order the original value of each replicated write. |
| `std::string descripcion() const override` | Returns the command's description for the history: "Editar varios objetos". |
| `void aplicar(const Replicador::Escritura & e,const std::string & valor)` | Locates the write's object, writes the given value to it and, if the write succeeds, invokes the post-write callback. |

#### Free and internal functions

| Function | Description |
|---|---|
| `template<typename F> void recorrer(GameObject & objeto,F && f)` | Traverses the object's components calling `f` with each one and stops when `f` returns `true`. |
| `bool escribirEn(GameObject & objeto,const std::string & k,const std::string & variable,const std::string & valor)` | Writes `valor` to variable `variable` of the component with key `k` of the object using the property catalog. Returns `false` if the component or the property does not exist or the write fails. |

### [`Scenes/Editor/EditorController.h`](../../FunshiEngineGL/src/Scenes/Editor/EditorController.h)

#### `struct PrefabLibraryDeleter`

Deleter for `std::unique_ptr<PrefabLibrary>` defined in the `.cpp`, which allows using the pointer without including the full definition in the header.

| Function | Description |
|---|---|
| `void operator ()(PrefabLibrary * ptr)` | Destroys the given `PrefabLibrary`. |

#### `struct GizmoTarget`

Gizmo target: the local `Transform` to edit, the global transform of the parent context it is composed with, and the owning object whose `RigidBody` is synchronized when finished. Allows editing with the same gizmo the transform of an object or the local offset of a component such as a collider.

#### `class EditorController`

Controller of the editor operations on the scene, which does not own the registry or the physics world but receives them injected. It is the single source of the single and multiple selection, the gizmo target and the axis guide; it creates, deletes, reparents and duplicates objects, adds and removes components while keeping physics in sync, publishes scene events, and contains the command manager, the tilemap and terrain tools and the prefab library.

| Function | Description |
|---|---|
| `bool proyectoEs2D() const` | Indicates whether the current project is 2D according to the injected dimension provider. |
| `void notificarCambioSeleccion(GameObject * anteriorPrimario)` | If the primary object changed, clears the gizmo target and the axis guide; then publishes the `ObjectSelected` event with the current primary object. |
| `void depurarSeleccionSubarbol(GameObject * raizSubarbol)` | Removes the given root and all its descendants from the selection and, if the primary object was among them, chooses the last remaining one as primary and notifies the change. |
| `EditorController(SceneRegistry * scene,PhysicsEngine * physics=nullptr,EventBus * events=nullptr,AssetManager * assetsManager=nullptr)` | Constructor: stores the injected scene registry, physics engine, event bus and asset manager, and creates the prefab library. |
| `void setScene(SceneRegistry * scene)` | Changes the scene registry and clears the selection and the gizmo target. |
| `SceneRegistry * getScene() const` | Returns the associated scene registry. |
| `void setDimensionProvider(std::function<DimensionProyecto ()> provider)` | Injects the project dimension provider; without it, the controller assumes 3D and does not restrict axes. |
| `void setEventBus(EventBus * events)` | Assigns the event bus on which scene changes are published. |
| `void setAssetManager(AssetManager * assetsManager)` | Assigns the mesh asset manager that is propagated to the created models. |
| `AssetManager * getAssetManager() const` | Returns the mesh asset manager, which is queried by panels that need model data. |
| `PrefabLibrary * getPrefabLibrary()` | Returns the editor's prefab library. |
| `const PrefabLibrary * getPrefabLibrary() const` | Returns the editor's prefab library in read-only mode. |
| `GameObject * createGameObject(std::unique_ptr<GameObject> object,GameObject * parent=nullptr)` | Injects the asset manager into the object's `Model` if it has one, inserts the object into the scene under `parent` and publishes `ObjectCreated`. Returns the inserted object (non-owning pointer) or `nullptr` if there is no scene. |
| `bool deleteGameObject(GameObject * object)` | Deletes an object from the scene together with its entire subtree (if it is the root, clears the scene) using `extraerSubarbol` and destroys the nodes from the children up to the parent. Returns `false` if the object is not in the scene. |
| `bool deleteObjectByID(int id)` | Looks up an object by identifier among the scene objects and the root and deletes it with `deleteGameObject`. Returns `false` if it is not found or cannot be deleted. |
| `bool reparentGameObject(GameObject * object,GameObject * parent)` | Changes the object's parent in the scene and, if it changed, rebuilds its physics body so that it keeps its pose and publishes `ObjectReparented`. Returns `true` if the parent changed. |
| `GameObject * duplicarObjeto(GameObject * original,GameObject * parent)` | Deep-copies the object and its subtree with unique names as a child of `parent` (or of the root), inserts each copy and rebuilds the physics bodies of those that have a `RigidBody`. Returns the copy of the root or `nullptr` if the original is not valid or is the scene root. |
| `std::vector<std::unique_ptr<GameObject>> extraerSubarbol(GameObject * object)` | Extracts the object's subtree without destroying it, so it can be restored on undo: removes its bodies from the physics world, cleans up the selection and the gizmo target, removes it from the registry and publishes `ObjectDeleted` for each object. Returns the extracted nodes, or an empty list if the object is not valid or is the root. |
| `GameObject * restaurarSubarbol(std::vector<std::unique_ptr<GameObject>> nodos,GameObject * parent)` | Restores an extracted subtree under `parent` (the root if it is null or not in the scene), registers its physics bodies again and publishes `ObjectCreated`. Returns the restored root or `nullptr` on failure. |
| `void clearScene()` | Removes the bodies of all objects from the physics world, clears the scene, the selection and the gizmo target, and publishes `SceneCleared` and an empty selection. |
| `bool addComponent(GameObject * object,std::unique_ptr<Component> component)` | Adds the component to the object if the component catalog allows it: injects the asset manager into models, constrains `RigidBody` instances to the plane in 2D projects and registers them in physics, marks the object as modified, and publishes `ComponentStructureChanged`. Returns `false` if it could not be added. |
| `bool removeComponent(GameObject * object,Component * component)` | Removes and destroys the component from the object using `extraerComponente`. Returns `true` if it was on the object. |
| `std::unique_ptr<Component> extraerComponente(GameObject * object,Component * component)` | Extracts the component from the object without destroying it, for undo: first clears the gizmo target if it points to it, detaches the collider from the object's `RigidBody` and removes the affected bodies from the physics world; publishes `ComponentStructureChanged`. Returns the extracted component or `nullptr` if it was not present. |
| `bool aplicarBytesComponente(GameObject * object,Component * target,const std::vector<char> & bytes)` | Applies a binary snapshot from the component clipboard onto an existing component of the object, first removing its `RigidBody` from the physics world and afterwards synchronizing physics, colliders, transform or tilemap depending on the type. Returns `true` if the application succeeded. |
| `void registerSceneRigidBodies()` | Iterates over all objects in the scene, including the root, and rebuilds and registers in the physics world the body of those that have a `RigidBody`; used after loading a scene. |
| `void refreshRigidBody(GameObject * object)` | Rebuilds the object's physics body: invalidates the cached collision shape, applies the 2D constraints if applicable, removes the old body from the world, creates a new one and adds it again. Does nothing if the object has no `RigidBody`. |
| `void sincronizarTerrenos(ListaDE<GameObject * > * objetos)` | Brings up to date the collision of the terrains in the list: if a region changed it registers the body in the world again and if it changed completely it rebuilds it. Called once per frame. With the linear view of its scene it traverses the registry's `TerrenoCollider` view. |
| `void sincronizarTilemaps(ListaDE<GameObject * > * objetos)` | Rebuilds the physics body of the objects in the list whose `TilemapCollider` reports changes in cells, layers or collision shapes. If there is no live `TilemapCollider` in the process, it returns without walking the list. With the linear view of its scene it traverses the registry's `TilemapCollider` view. |
| `GameObject * getSelectedObject() const` | Returns the primary object of the selection, or `nullptr` if there is no selection. |
| `const std::vector<GameObject * > & getSeleccion() const` | Returns the multiple selection in order, which includes the primary object when it exists. |
| `std::size_t cantidadSeleccion() const` | Returns the number of selected objects. |
| `bool estaSeleccionado(const GameObject * object) const` | Indicates whether the object is part of the selection. |
| `void selectObject(GameObject * object)` | Selects only the given object (or clears the selection with `nullptr`) and notifies the change; ignores objects that do not belong to the scene. |
| `void agregarASeleccion(GameObject * object)` | Adds the object to the multiple selection and makes it the primary one, removing the root if it was there; if the object is the root, it selects it alone. Ignores objects that are not in the scene. |
| `void quitarDeSeleccion(GameObject * object)` | Removes the object from the selection and, if it was the primary one, chooses the last remaining one as primary; notifies the change only if the object was selected. |
| `void alternarSeleccion(GameObject * object)` | Removes the object from the selection if it was already there or adds it otherwise. |
| `void seleccionarLista(const std::vector<GameObject * > & objetos,GameObject * primario=nullptr)` | Replaces the selection with the valid objects in the list, without the root or objects outside the scene, and uses `primario` as the primary if it is included or the last one otherwise; notifies the change. |
| `std::vector<GameObject * > seleccionSinDescendientes() const` | Returns the selection without the root, without objects outside the scene and without objects whose ancestor is also selected, for applying batch operations. |
| `void clearSelection()` | Clears the selection. |
| `void setGizmoTarget(const GizmoTarget & target)` | Sets the transform that the gizmo must edit instead of the selected object's transform. |
| `void clearGizmoTarget()` | Resets the gizmo target to empty. |
| `bool hasGizmoTarget() const` | Indicates whether there is an external gizmo target with a local transform. |
| `const GizmoTarget & getGizmoTarget() const` | Returns the current gizmo target. |
| `int getGuiaEje() const` | Returns the active guide's axis (0 = X, 1 = Y, 2 = Z) or -1 if there is no guide. |
| `bool hayGuiaEje() const` | Indicates whether there is an active axis guide. |
| `void setGuiaEje(int eje)` | Sets the given axis guide; any value outside 0 to 2 disables it. |
| `void alternarGuiaEje(int eje)` | Enables the guide for the given axis or disables it if it was already that axis; ignores values outside 0 to 2. |
| `void clearGuiaEje()` | Disables the axis guide. |
| `GestorComandos * getGestorComandos()` | Returns the editor's undo and redo command manager. |
| `HerramientaTilemap & getHerramientaTilemap()` | Returns the tilemap painting tool shared by the Tilemap panel and the scene. |
| `HerramientaTerreno & getHerramientaTerreno()` | Returns the terrain brush tool shared by the Terrain panel and the scene. |
| `ModoViewport getModoViewport() const` | Returns the current viewport mode. |
| `void setModoViewport(ModoViewport modo)` | Changes the viewport mode. |
| `void retenerFoco()` | Marks that an inspector panel retains focus in this frame, so that a click in the scene does not change the selection. |
| `bool tomarFocoRetenido()` | Returns whether any panel retained focus in the frame and consumes the notice. |
| `std::string deshacer()` | Undoes the last command and returns its description, or an empty string if there was nothing to undo. |
| `std::string rehacer()` | Redoes the last undone command and returns its description, or an empty string if there was nothing to redo. |
| `bool puedeDeshacer() const` | Indicates whether there are commands to undo. |
| `bool puedeRehacer() const` | Indicates whether there are commands to redo. |

### [`Scenes/Editor/EditorController.cpp`](../../FunshiEngineGL/src/Scenes/Editor/EditorController.cpp)

#### Free and internal functions

| Function | Description |
|---|---|
| `void cuerposDeSubarbol(GameObject * raiz,std::vector<RigidBody * > & salida)` | Adds to `salida` the `RigidBody` components of the root and all its descendants. |
| `void objetosDeSubarbol(GameObject * raiz,std::vector<GameObject * > & salida)` | Adds to `salida` the objects of the subtree in preorder, starting with the root. |
| `bool estaDentro(GameObject * nodo,GameObject * ancestro)` | Indicates whether `ancestro` is a strict ancestor of `nodo`. |

### [`Scenes/Editor/EditorControllerSeleccion.cpp`](../../FunshiEngineGL/src/Scenes/Editor/EditorControllerSeleccion.cpp)

#### Free and internal functions

| Function | Description |
|---|---|
| `bool esDescendienteDe(const GameObject * nodo,const GameObject * ancestro)` | Indicates whether `ancestro` is a strict ancestor of `nodo` in the hierarchy. |

### [`Scenes/Editor/GizmoController.h`](../../FunshiEngineGL/src/Scenes/Editor/GizmoController.h)

#### `class GizmoController`

Controller of the editor's transform gizmo on top of ImGuizmo. Every frame it processes click selection with picking over the scene and, with the editor active, draws and manipulates the gizmo on the corresponding target (external target, tilemap layer, collider or object transform), recording one `TransformComando` per drag and synchronizing physics when finished.

| Function | Description |
|---|---|
| `void tomarFotoTransform(Transform * t,EstadoTransform & destino) const` | Copies into `destino` the transform's current position, rotation and scale; does nothing if `t` is null. |
| `static bool transformDistinguible(const EstadoTransform & a,const EstadoTransform & b)` | Indicates whether two transform snapshots differ in any component by more than a tolerance of 1e-4. |
| `GizmoController(EditorController * controlador,SceneRegistry * registro,SceneSelectedInterface * seleccion)` | Constructor: stores the injected editor controller, scene registry and selection interface. |
| `~GizmoController()` | Default destructor, defined in the `.cpp` to destroy the current drag command with its complete type. |
| `void setGizmoOperation(OperacionGizmo operation)` | Changes the gizmo operation (translate, rotate, scale or none). |
| `void setProveedorAtajos(std::function<const MapaAtajosEditor * ()> proveedor)` | Assigns the function that returns the editor's shortcut map used to recognize the multi-selection modifier. |
| `OperacionGizmo getGizmoOperation() const` | Returns the current gizmo operation. |
| `void setGizmoGlobal(bool global)` | Chooses whether the gizmo uses global world axes (`true`) or the object's local axes (`false`). |
| `void setViewportRect(float x,float y,float w,float h,bool enPanel,bool hovered,ImDrawList * drawList=nullptr)` | Stores the rectangle of the active viewport, whether it is in a panel, whether the mouse is over it and the draw list on which the gizmo is painted. |
| `bool isGizmoGlobal() const` | Indicates whether the gizmo uses global axes. |
| `bool isCapturingInput() const` | Indicates whether the gizmo captures the mouse in this frame, because the pointer is over it or it is being dragged. |
| `bool gizmoInUse() const` | Indicates whether the gizmo is being dragged at this moment. |
| `void setCambioSeleccionBloqueado(bool bloqueado)` | Locks or unlocks selection changes by clicking in the scene, for example while a panel retains focus. |
| `void procesarSeleccion(ImGuiIO & io,CameraComponent * camara,ListaDE<GameObject * > * objetos)` | Prepares ImGuizmo for the frame (rectangle, orthographic projection, draw list and enabling) and resolves the click on the scene: selects the object under the mouse, toggles it with the multiple selection modifier or empties the selection when clicking an empty area. Does not change the selection if it is locked, a popup is open or the gizmo captures the mouse. |
| `void seleccionarEnPosicion(float mouseX,float mouseY,bool conShift,CameraComponent * camara,ListaDE<GameObject * > * objetos)` | Selects the object under the given position (or toggles it if `conShift`), or clears the selection if there is none and Shift is not pressed; if the operation was `Ninguna` it switches to translate. Used for deferred clicks, for example in pan mode. |
| `void apagar()` | Disables the gizmo for the current frame. |
| `void dibujarYRastrear(ImGuiIO & io,CameraComponent * camara,bool modo2D)` | Draws and manipulates the gizmo on the highest-priority target: applies the axis guide as a single-axis translation, limits rotation to Z in 2D, removes the scale before manipulating and restores it afterwards, discards non-finite matrices, writes the result to the local transform, records a `TransformComando` on release if there were changes and synchronizes the physics bodies, including those of the children. |
| `GameObject * pickObject(float mouseX,float mouseY,CameraComponent * camara,ListaDE<GameObject * > * objetos)` | Casts a ray from the screen position and returns the closest object whose local bounding box (that of the model, the sprite or the collider, or a unit cube by default) intersects, or `nullptr` if there is none. |
| `bool * direccionGizmoGlobal()` | Returns a pointer to the global axes flag, which the editor menu modifies directly. |

#### `struct GizmoController::EstadoTransform`

Snapshot of the position, rotation and scale of a transform, taken when a gizmo drag starts and when it ends.

### [`Scenes/Editor/GizmoControllerDetalle.h`](../../FunshiEngineGL/src/Scenes/Editor/GizmoControllerDetalle.h)

#### Free and internal functions

| Function | Description |
|---|---|
| `static bool matrizNoFinita(glm::mat4 m)` | Indicates whether the 4×4 matrix has any non-finite element (NaN or infinity). |
| `static bool intersectRayAABB(const glm::vec3 & rayOrigin,const glm::vec3 & rayDir,const glm::vec3 & boxMin,const glm::vec3 & boxMax,float & tHit)` | Computes the intersection of a ray with an axis-aligned box using the slab method. Returns `false` if it does not hit it or the hit is behind the origin; if it hits it, writes the entry distance into `tHit` (0 if the origin is inside). |

### [`Scenes/Editor/HerramientaCanvas.h`](../../FunshiEngineGL/src/Scenes/Editor/HerramientaCanvas.h)

#### `struct PantallaCanvasEditor`

Placement of the Canvas screen in the scene view: if `fija` is `true` (phone simulator) it uses the given position, scale and size; otherwise the tool fits the Canvas reference resolution into the view.

#### `class HerramientaCanvas`

Canvas editing tool in Screen mode over the scene view: shows the screen frame with the interface exactly as it will look in the game and allows selecting elements with a click (choosing the one at the same level as the selection and entering the child with a double-click), moving them, resizing them with handles, and changing their pivot. Each drag is recorded as an `AjustarRectUIComando`.

| Function | Description |
|---|---|
| `bool procesar(EditorController & editor,SceneRegistry * registro,const VistaEscena & vista,const PantallaCanvasEditor & pantalla)` | Processes the mouse before the scene's click selection: continues the drag in progress (move, handle or pivot) writing the new geometry and closes it on release; with a click it starts a drag on the pivot or a handle of the selected element, enters the child with a double click, selects another element or the Canvas itself. Returns `true` if this frame's mouse belongs to the tool. |
| `void dibujar(ImDrawList * dibujo,UIRenderer * renderer,GameObject * seleccionado,const VistaEscena & vista,const PantallaCanvasEditor & pantalla,const float acento[4])` | Draws over the view the screen frame (with a veil and a resolution label if there is no simulator), the interface rendered as in the game, the outline of each element and, for the selected one, its rectangle, handles, anchors and pivot with the accent color, adjusting the cursor according to what is under the mouse. |
| `static bool mostrarTodoEnRaiz(const GameObject * seleccionado,const GameObject * raiz)` | Indicates whether the composite view of all interfaces should be shown, which happens when the selected object is the root of the scene. |
| `void dibujarEscenaCompleta(ImDrawList * dibujo,UIRenderer * renderer,ListaDE<GameObject * > * objetos,const VistaEscena & vista,const PantallaCanvasEditor & pantalla)` | Overlays on the scene view, without veil or handles, all Canvases in Screen mode and the active layers of the scene's graphical interfaces, within the screen or simulator area. |
| `bool activa() const` | Indicates whether a Canvas is being edited, in which case the 3D gizmo is not used with its elements. |
| `void reiniciar()` | Forgets the Canvas being edited and cancels the current drag without recording it. |
| `void preparar(GameObject * seleccionado,const VistaEscena & vista,const PantallaCanvasEditor & pantalla)` | Determines the root Canvas of the selected object if it belongs to a Canvas in Screen mode, computes the frame where it is shown (the simulator's or the reference resolution fitted into the view), the Canvas scale and the rectangles of its elements. |
| `const RecolectorCanvas::ElementoCanvas * elementoDe(const GameObject * objeto) const` | Returns the resolved Canvas element corresponding to the given object, or `nullptr` if it is not present. |
| `void terminarArrastre(EditorController & editor,SceneRegistry * registro)` | Closes the current drag and, if the `RectTransformUI` data changed with respect to the start, executes an `AjustarRectUIComando` with the initial and final values. |

#### `enum HerramientaCanvas::Arrastre`

Type of drag in progress of the Canvas tool: `Nada`, `Mover`, `Asa` or `Pivote`.

### [`Scenes/Editor/HerramientaCanvas.cpp`](../../FunshiEngineGL/src/Scenes/Editor/HerramientaCanvas.cpp)

#### Free and internal functions

| Function | Description |
|---|---|
| `float lado(float inicio,float largo,int cual)` | Returns the coordinate in the view of one side of the handle: `inicio` if `cual` is negative, `inicio + largo` if it is positive and the midpoint if it is 0. |
| `ImGuiMouseCursor cursorDe(LadosAsaUI lados)` | Returns the ImGui resize cursor corresponding to the handle: vertical, horizontal or diagonal according to the sides it moves. |
| `ImU32 colorAcento(const float c[4],float alfa)` | Converts the given RGBA color into an `ImU32`, multiplying its alpha by `alfa`. |

### [`Scenes/Editor/HerramientaCanvas3D.h`](../../FunshiEngineGL/src/Scenes/Editor/HerramientaCanvas3D.h)

#### `class HerramientaCanvas3D`

Canvas editing tool in Camera and World mode within the 3D scene: a click selects the element under the mouse in the nearest hit Canvas (with the same level rule as in Screen mode) or the Canvas itself if it lands on an empty area, and dragging the selected element moves it over the Canvas plane, recording the change in the undo history.

| Function | Description |
|---|---|
| `bool procesar(EditorController & editor,SceneRegistry * registro,const VistaEscena & vista,CameraComponent * camaraEditor,ListaDE<GameObject * > * objetos,GameObject * camaraJuego)` | Processes the mouse before the scene's click selection: during a drag it moves the element over the Canvas plane and closes it on release; with a click it finds the Canvases hit by the ray, chooses the corresponding element or Canvas, selects it and starts the drag. Returns `true` if this frame's mouse belongs to the tool. |
| `void reiniciar()` | Cancels the current drag without recording it. |
| `bool rayo(const VistaEscena & vista,CameraComponent * camara,glm::vec3 & origen,glm::vec3 & direccion) const` | Computes the mouse ray in world coordinates from the editor camera and the scene view. Returns `false` if there is no camera, the view is not valid or the ray cannot be built. |
| `void terminarArrastre(EditorController & editor,SceneRegistry * registro)` | Closes the current drag and, if the `RectTransformUI` data changed, executes an `AjustarRectUIComando` with the initial and final values. |

### [`Scenes/Editor/HerramientaCanvas3D.cpp`](../../FunshiEngineGL/src/Scenes/Editor/HerramientaCanvas3D.cpp)

#### Free and internal functions

| Function | Description |
|---|---|
| `bool pixelEnPlano(const PlanoCanvas & plano,const glm::vec3 & origen,const glm::vec3 & direccion,float & x,float & y)` | Intersects the ray with the Canvas plane and writes into `x` and `y` the corresponding Canvas pixel, even if it falls outside its rectangle. Returns `false` if the ray does not intersect the plane. |

### [`Scenes/Editor/HerramientaTerreno.h`](../../FunshiEngineGL/src/Scenes/Editor/HerramientaTerreno.h)

#### `class HerramientaTerreno`

Terrain brush tool in the scene, active while the Terrain panel of the selected object is expanded and a brush is chosen. Brings the mouse ray into the terrain's local space, applies the brush while the click is held (Shift inverts the mode, Ctrl + click with Fijar picks the height, `[` and `]` change the radius, Esc releases the brush) and records each stroke as an undo command.

| Function | Description |
|---|---|
| `bool activa() const` | Indicates whether the tool was active in the last processed frame. |
| `void marcarPanelAbierto()` | Marks that the Terrain panel was drawn in this frame; the inspector calls it every frame. |
| `bool hayPincel() const` | Indicates whether a brush is chosen. |
| `void elegir(ModoPincelTerreno modo)` | Selects the given brush mode and activates the brush. |
| `void soltar()` | Releases the brush and deactivates the tool. |
| `OpcionesPincelTerreno & opciones()` | Returns the brush options (mode, radius, layer, height, etc.) for modification. |
| `const OpcionesPincelTerreno & opciones() const` | Returns the brush options in read-only mode. |
| `bool procesar(CameraComponent * camara,GameObject * seleccionado,SceneRegistry * escena,GestorComandos * comandos,Rendering::TerrenoRenderer * renderer,const VistaEscena & vista)` | Processes a frame of the tool: decides whether it is active, closes the stroke if the object changed, handles the keys, intersects the ray with the terrain as it was when the stroke started, shows the brush ring in the renderer and applies the brush while the click is held. Returns `true` if it consumed the mouse, so that the scene does not pick or move the gizmo. |
| `void terminarTrazo(GameObject * objeto,SceneRegistry * escena,GestorComandos * comandos)` | Closes the current stroke and, if it produced changes, executes a `PincelTerrenoComando` with the resulting height and paint changes; if the object has no terrain, it cancels the stroke. |

### [`Scenes/Editor/HerramientaTerreno.cpp`](../../FunshiEngineGL/src/Scenes/Editor/HerramientaTerreno.cpp)

#### Free and internal functions

| Function | Description |
|---|---|
| `bool rayoLocal(CameraComponent * camara,GameObject * objeto,const VistaEscena & vistaEscena,Rayo & salida)` | Computes the mouse ray in the object's local space, counting the mouse from the view's corner and using its aspect ratio; the direction is not normalized. Returns `false` if the camera or the transform is missing, the view is not valid or the direction is zero. |
| `ModoPincelTerreno invertido(ModoPincelTerreno modo)` | Returns the opposite brush mode (raise and lower, hole and fill); the other modes are returned unchanged. |
| `glm::vec3 colorAnillo(const Terreno & terreno,const OpcionesPincelTerreno & o)` | Returns the brush ring color according to the mode: the selected layer's color when painting and fixed colors for hole, cover, lower and the remaining modes. |

### [`Scenes/Editor/HerramientaTilemap.h`](../../FunshiEngineGL/src/Scenes/Editor/HerramientaTilemap.h)

#### `class HerramientaTilemap`

Tilemap painting tool in the scene with brush, eraser, fill and rectangle modes, plus rectangular cell selection with Shift. Intersects the mouse ray with the layer's Z = 0 plane in local space and records each stroke and each selection erase as a `PintarTilesComando`; its state is shared by the inspector panel and the scene through the `EditorController`.

| Function | Description |
|---|---|
| `bool activa() const` | Indicates whether the tool was active in the last processed frame. |
| `void marcarPanelAbierto()` | Marks that the Tilemap panel was drawn in this frame; the inspector calls it every frame. |
| `void pausar()` | Pauses the tool: disables it, removes the cell selection and discards the stroke in progress without recording it. |
| `void retomar()` | Resumes the tool after a pause. |
| `bool pausado() const` | Indicates whether the tool is paused. |
| `bool haySeleccion() const` | Indicates whether there is a rectangular selection of cells. |
| `void limpiarSeleccion()` | Removes the cell selection. |
| `void setSeleccion(CeldaTilemap a,CeldaTilemap b)` | Sets the rectangular selection between cells `a` and `b`. |
| `bool borrarSeleccion(GameObject * objeto,SceneRegistry * escena,GestorComandos * comandos)` | Erases the tiles of the selection in the active layer as a single `PintarTilesComando` and clears the selection. Returns `false` if there is no selection, tilemap or command manager, or if there were no tiles to erase. |
| `Modo modo() const` | Returns the tool's current mode. |
| `void setModo(Modo valor)` | Changes the tool mode. |
| `std::uint32_t tile() const` | Returns the identifier of the tile used for painting. |
| `void setTile(std::uint32_t valor)` | Changes the identifier of the tile used for painting. |
| `int capa() const` | Returns the index of the active layer. |
| `void setCapa(int valor)` | Changes the active layer; negative values are converted to 0. |
| `bool procesar(CameraComponent * camara,GameObject * seleccionado,SceneRegistry * escena,GestorComandos * comandos,const VistaEscena & vista,ImDrawList * drawList=nullptr)` | Processes a frame of the tool: highlights the area of the active layer, decides whether it is active (panel open, not paused and without a layer gizmo), handles Esc, Shift selection and painting according to the mode, accumulating the stroke's changes and applying the rectangle on release. Returns `true` if it consumed the mouse. |
| `void terminarTrazo(GameObject * objeto,SceneRegistry * escena,GestorComandos * comandos)` | Finishes the stroke and, if it has changes, executes a `PintarTilesComando` with them on the given object; then clears the stroke. |
| `void cortarTrazo()` | Discards the current stroke and selection without recording any command. |

#### `enum HerramientaTilemap::Modo`

Mode of the tilemap tool: `Pincel`, `Borrador`, `Relleno` or `Rectangulo`.

### [`Scenes/Editor/HerramientaTilemap.cpp`](../../FunshiEngineGL/src/Scenes/Editor/HerramientaTilemap.cpp)

#### `struct (anonymous)::Matrices`

Matrices and data for painting a tilemap in the scene: view times projection, model matrix of the layer, mouse ray in local space, whether the ray is valid, and the scene view.

#### Free and internal functions

| Function | Description |
|---|---|
| `bool calcular(CameraComponent * camara,GameObject * objeto,const Tilemap * tilemap,int indiceCapa,const VistaEscena & vistaEscena,Matrices & m)` | Computes into `m` the view times projection matrix, the object's model matrix combined with the layer's, and the mouse ray in normalized local space. Returns `false` if the camera or the transform is missing or the view is not valid; if only the ray fails, it returns `true` with the ray flagged as invalid. |
| `bool aPantalla(const Matrices & m,glm::vec3 local,ImVec2 & salida)` | Projects a local point of the layer to screen coordinates within the view. Returns `false` if the point lies behind the camera. |
| `void dibujarCeldas(const Matrices & m,ImDrawList * lista,int x0,int y0,int x1,int y1,ImU32 color,float grosor)` | Draws, clipped to the view, the outline of the cell rectangle [`x0`, `x1`] × [`y0`, `y1`] of the layer with the given color and thickness. |
| `void dibujarAreaCapa(const Matrices & m,ImDrawList * lista,const CapaTilemap & capa,bool gizmoActivo)` | Highlights the entire rectangle of the active layer with a soft fill, a grid with an adaptive step according to the on-screen size, a highlighted border and a corner label, clipped to the view. |

### [`Scenes/Editor/MenuContextualViewportGUI.h`](../../FunshiEngineGL/src/Scenes/Editor/MenuContextualViewportGUI.h)

#### `struct MenuContextualViewportGUI::Contexto`

Data needed by the viewport context menu: GUI manager, editor controller, scene registry, whether in game mode, pointers to the active menu, open cameras window and requested menu opening flags, position where to open it, and callbacks for creating a simple object or a camera.

#### Free and internal functions

| Function | Description |
|---|---|
| `void dibujar(const Contexto & ctx)` | Opens and draws the viewport context menu at the given position: create a simple object, a camera or an interface element, show or hide editor panels (including those of mods) by publishing events, restore panels and show or hide the interface. Does nothing in game mode or if data is missing. |

### [`Scenes/Editor/ModoViewport.h`](../../FunshiEngineGL/src/Scenes/Editor/ModoViewport.h)

#### `enum ModoViewport`

Interaction mode of the left click on the scene viewport: `Seleccion` (selects or manipulates the gizmo) or `Pan` (dragging moves the camera).

#### Free and internal functions

| Function | Description |
|---|---|
| `inline bool esPan(ModoViewport modo)` | Indicates whether the viewport mode is `Pan`. |
| `inline bool superoUmbralArrastre(float acumuladoPx)` | Indicates whether the accumulated mouse displacement is finite and reaches the drag threshold in pixels. |
| `inline void desplazamientoMundo(float dxPx,float dyPx,bool ortografica,float orthoSize,float altoViewportPx,float sensibilidadMovimiento,float & outDerecha,float & outArriba)` | Converts a mouse displacement in pixels into a camera displacement (right, up) in the opposite direction: in orthographic projection it scales according to the orthographic size and the viewport height, and in perspective according to the movement sensitivity. With non-finite inputs it returns 0. |

### [`Scenes/Editor/OpcionesVistaEscena.h`](../../FunshiEngineGL/src/Scenes/Editor/OpcionesVistaEscena.h)

#### `struct OpcionesVistaEscena`

Options of the scene view bar: shaded or wireframe drawing, grid, gizmos (arrows, axis guide and markers) and performance statistics box.

#### `struct AyudasVistaEscena`

Editor aids drawn by the main pass according to the view options: grid, gizmos and wireframe view.

#### Free and internal functions

| Function | Description |
|---|---|
| `inline AyudasVistaEscena resolverAyudasVistaEscena(const OpcionesVistaEscena & opciones,bool modoJuego,bool mallaDisponible)` | Computes the helpers to draw from the view options: in play mode they are all disabled, and wireframe view is only enabled if the backend can draw edges. |

### [`Scenes/Editor/OperacionGizmo.h`](../../FunshiEngineGL/src/Scenes/Editor/OperacionGizmo.h)

#### `enum OperacionGizmo`

Gizmo operation with the same values as the ImGuizmo masks, which are persisted in the configuration: `Ninguna`, `Trasladar`, `Rotar`, `Escalar` and `Universal`.

#### Free and internal functions

| Function | Description |
|---|---|
| `OperacionGizmo operacionDesdeNumero(int valor)` | Converts the persisted number into an `OperacionGizmo`; an unknown value returns `Trasladar`. |
| `int numeroDeOperacion(OperacionGizmo operacion)` | Returns the persisted number of the gizmo operation. |

### [`Scenes/Editor/RastreadorCambiosEscena.h`](../../FunshiEngineGL/src/Scenes/Editor/RastreadorCambiosEscena.h)

#### `class RastreadorCambiosEscena`

Editor-only subsystem that tracks scene changes: subscribes to the event bus to flag unsaved changes or edits during simulation, watches the scene files on disk to detect external changes, and provides an RAII guard that suspends tracking during loading.

| Function | Description |
|---|---|
| `static GuardCarga guardCargaDe(RastreadorCambiosEscena * rastreador)` | Returns a load guard over the flag of the given tracker, or an inert guard if it is null. |
| `RastreadorCambiosEscena(EventBus & events,std::function<bool ()> enSimulacion,std::function<bool ()> enModoJuego)` | Constructor: creates the file watcher and subscribes to the event bus so that the creation, deletion, reparenting or change of components flags the scene as having unsaved changes, or as edited during debugging if there is a simulation outside game mode; ignores events during loading. |
| `~RastreadorCambiosEscena()` | Destructor: cancels the event bus subscription and clears the watcher's change flag. |
| `GuardCarga guardCarga()` | Returns a load guard over its own flag. |
| `VigilanteEscenaExterna * vigilante()` | Returns the scene's external change watcher. |
| `const VigilanteEscenaExterna * vigilante() const` | Returns the scene's external change watcher in read-only mode. |
| `bool actualizarFrame(float dt,bool enSimulacion,bool gizmoEnUso,std::size_t tamUndo,SceneRegistry * registry,ListaDE<GameObject * > * objetos)` | Evaluates once per frame whether there are changes (gizmo in use, change in the size of the undo history, or flagged objects), recording them as unsaved changes or as edits during debugging depending on whether there is a simulation, and queries the disk watcher. Returns `true` if the scene must be reloaded immediately; during the simulation it leaves the reload flagged for later. |
| `void configurarDisco(const std::string & directorioMemory,const std::string & rutaEscenaTxt,const std::string & directorioEscena)` | Configures the paths watched by the watcher (`Memory` folder, scene file and its folder) and resets the unsaved changes and the external reload flag. |
| `void registrarGuardado(std::size_t tamUndo)` | Records that the scene was saved: clears the unsaved changes, marks the disk as synchronized, clears the external reload flag and the edit marks, and stores the current history size. |
| `void registrarCarga(std::size_t tamUndo)` | Records that the scene was loaded: clears the edit marks and stores the current history size. |
| `void registrarRecarga()` | Records that the scene was reloaded from disk: clears the unsaved changes, marks the disk as synchronized and clears the external reload flag. |
| `bool tieneCambiosSinGuardar() const` | Indicates whether the scene has unsaved changes according to the watcher. |
| `void fijarCambiosSinGuardar(bool dirty)` | Marks or unmarks the scene as having unsaved changes in the watcher. |
| `void limpiarBanderaDirty()` | Clears the watcher's change flag. |
| `bool recargaExternaPendiente() const` | Indicates whether a reload from disk detected during the simulation was flagged, to be performed when stopping it. |
| `void setRecargaExternaPendiente(bool v)` | Sets the external reload-from-disk flag. |
| `bool cambiosAntesDeSimulacion() const` | Indicates whether there were unsaved changes before starting the simulation. |
| `void setCambiosAntesDeSimulacion(bool v)` | Sets whether there were unsaved changes before starting the simulation. |
| `bool edicionEnDepuracion() const` | Indicates whether the scene was edited during the simulation in debug mode. |
| `void setEdicionEnDepuracion(bool v)` | Sets whether the scene was edited during the simulation in debug mode. |
| `std::size_t ultimoTamUndo() const` | Returns the last recorded size of the undo history. |
| `void setUltimoTamUndo(std::size_t v)` | Sets the last recorded size of the undo history. |

#### `class RastreadorCambiosEscena::GuardCarga`

RAII guard that sets the scene loading flag to `true` during its lifetime and restores the previous value when destroyed; it can only be moved.

| Function | Description |
|---|---|
| `explicit GuardCarga(bool * b)` | Constructor: if the flag is not null, stores its value and sets it to `true`. |
| `~GuardCarga()` | Destructor: restores the previous value of the flag if the guard controls it. |
| `GuardCarga(const GuardCarga &) = delete` | Deleted copy constructor: `GuardCarga` cannot be copied. |
| `GuardCarga & operator =(const GuardCarga &) = delete` | Deleted copy assignment operator: `GuardCarga` cannot be copied. |
| `GuardCarga(GuardCarga && otro)` | Move constructor: takes control of the flag from `otro`, which no longer restores it. |
| `GuardCarga & operator =(GuardCarga &&) = delete` | Deleted move assignment operator: `GuardCarga` cannot be reassigned. |

### [`Scenes/Editor/RastreadorCambiosEscena.cpp`](../../FunshiEngineGL/src/Scenes/Editor/RastreadorCambiosEscena.cpp)

#### Free and internal functions

| Function | Description |
|---|---|
| `bool hayAlgunObjetoDirty(SceneRegistry * registry,ListaDE<GameObject * > * objetos)` | Indicates whether the root or any object in the list has the modified mark. |

### [`Scenes/Editor/RayoPantalla.h`](../../FunshiEngineGL/src/Scenes/Editor/RayoPantalla.h)

#### `struct Rayo`

Ray in world coordinates with an origin and a unit direction; it is used by object picking, tile painting and file dragging to know what is under the mouse.

#### Free and internal functions

| Function | Description |
|---|---|
| `bool desdePixel(float x,float y,float ancho,float alto,const glm::mat4 & vista,const glm::mat4 & proyeccion,Rayo & salida)` | Computes in `salida` the ray passing through pixel (`x`, `y`) of an `ancho` × `alto` screen with its origin at the top left, unprojecting the near and far planes with the inverse of projection times view. Returns `false` if the screen is empty, the matrix is singular or the direction is null. |
| `bool cortarPlano(const Rayo & rayo,const glm::vec3 & normal,float distancia,glm::vec3 & punto)` | Computes in `punto` the intersection of the ray with the plane `dot(normal, p) = distancia`. Returns `false` if the ray is parallel to the plane or the intersection is behind the origin. |

### [`Scenes/Editor/ReglasSimulacion.h`](../../FunshiEngineGL/src/Scenes/Editor/ReglasSimulacion.h)

#### Free and internal functions

| Function | Description |
|---|---|
| `inline bool debeRestaurarSnapshotAlDetener(bool eraModoJuego,bool cambioDeEscena)` | Indicates whether stopping the simulation restores the snapshot taken when it started; always returns `true`, both in game mode and in debug mode and with or without a scene change. |

### [`Scenes/Editor/SeleccionMultiple.h`](../../FunshiEngineGL/src/Scenes/Editor/SeleccionMultiple.h)

#### Free and internal functions

| Function | Description |
|---|---|
| `template<typename T> bool contiene(const std::vector<T> & lista,const T & valor)` | Indicates whether the list contains the value. |
| `template<typename T> void agregar(std::vector<T> & lista,const T & valor)` | Appends the value to the end of the list if it is not already included. |
| `template<typename T> bool quitar(std::vector<T> & lista,const T & valor)` | Removes the value from the list. Returns `true` if it was there. |
| `template<typename T> bool alternar(std::vector<T> & lista,const T & valor)` | Removes the value if present or appends it to the end if not. Returns `true` if it ended up added. |
| `template<typename T> std::vector<T> calcularRango(const std::vector<T> & ordenVisible,const T & ancla,const T & destino)` | Returns the elements of `ordenVisible` between `ancla` and `destino`, both included and in visible order; if the anchor is not present it returns only the destination, and if the destination is not present it returns an empty list. |
| `template<typename T,typename EsDescendienteFn> std::vector<T> filtrarRaices(const std::vector<T> & seleccion,EsDescendienteFn && esDescendiente)` | Returns the selection elements that do not descend from another selected element, without repetition, according to the `esDescendiente` function. |

### [`Scenes/Editor/TransicionViewport.h`](../../FunshiEngineGL/src/Scenes/Editor/TransicionViewport.h)

#### `struct TransicionViewport::RectViewport`

Rectangle of a viewport in pixels (position and size) used in the transition between the scene panel and full screen.

| Function | Description |
|---|---|
| `bool valido() const` | Indicates whether the rectangle has width and height greater than 1 pixel. |

#### Free and internal functions

| Function | Description |
|---|---|
| `inline float smoothstep(float t)` | Applies the smoothstep curve to the value clamped to [0, 1]; returns 0 if the value is not finite. |
| `inline float avanzar(float actual,float objetivo,float dt,float duracion=kDuracionSeg)` | Advances the transition progress from `actual` toward `objetivo` (both clipped to [0, 1]) at a rate of `dt / duracion`, without overshooting. With non-finite values or a non-positive duration it jumps to the target; with a non-positive `dt` it does not advance. |
| `inline RectViewport interpolar(const RectViewport & panel,const RectViewport & completo,float t)` | Interpolates between the panel's rectangle and the full-screen one according to `t` smoothed with smoothstep. |
| `inline bool enCurso(float t)` | Indicates whether the transition is in progress, that is, whether `t` is finite and strictly between 0 and 1. |

### [`Scenes/Editor/VentanaAccionesJuegoGUI.h`](../../FunshiEngineGL/src/Scenes/Editor/VentanaAccionesJuegoGUI.h)

#### Free and internal functions

| Function | Description |
|---|---|
| `void dibujar(bool & abierta,MapaAccionesJuego & mapa,const std::function<bool ()> & guardar,const std::function<void (const std::string &)> & mostrarMensaje)` | Draws the game actions window: presets (FPS, platformer, top-down view) that are applied and saved when clicked, a save button and the editable list of actions with their name, type (digital or axis) and device, code, component and scale bindings, including key capture. Does nothing if the window is closed. |

### [`Scenes/Editor/VentanaGitGUI.h`](../../FunshiEngineGL/src/Scenes/Editor/VentanaGitGUI.h)

#### `class VentanaGit`

"Project Git" window of the editor: enables a repository, saves versions, configures the author, connects to a remote or creates one on GitHub, pushes, pulls changes and shows the history. Git operations run on the `ControlVersiones::ServicioGit` thread and the window shows the last state read.

| Function | Description |
|---|---|
| `void fijarProyecto(const std::string & carpeta,const std::string & nombre)` | Associates the window with the folder and name of the open project; if they change, updates the git service's folder and resets the window's state and fields. |
| `void fijarGuardarProyecto(std::function<void ()> guardar)` | Assigns the function that saves the scene and the project before committing a version. |
| `void dibujar(bool & abierta,bool jugando,const std::function<void (const std::string &)> & mostrarMensaje)` | Draws the window if it is open: requests the initial status from the git service, notifies once of the result of each finished operation and shows the repository status with the controls for each operation, disabled while the service is busy; with `jugando` it does not allow committing or pulling changes. |

### [`Scenes/Editor/VentanaGitGUI.cpp`](../../FunshiEngineGL/src/Scenes/Editor/VentanaGitGUI.cpp)

#### Free and internal functions

| Function | Description |
|---|---|
| `void recortar(std::string & s)` | Removes line feeds, carriage returns and spaces from the end of the string. |
| `void filaDato(const char * label,const char * valor)` | Draws a row with a label and its value as text. |

### [`Scenes/Editor/VentanaRendimientoGUI.h`](../../FunshiEngineGL/src/Scenes/Editor/VentanaRendimientoGUI.h)

#### Free and internal functions

| Function | Description |
|---|---|
| `void dibujar(bool & abierta,ConfigRendimiento & config,const std::function<bool ()> & guardar,const std::function<void (const std::string &)> & mostrarMensaje)` | Draws the performance window: profile selector (low, medium, high or custom), buttons to save and restore default values and sections with the options for drawing, shadows, LOD, impostors, off-camera animation, physics and collision layers. Does nothing if the window is closed. |

### [`Scenes/Editor/VentanaRendimientoGUI.cpp`](../../FunshiEngineGL/src/Scenes/Editor/VentanaRendimientoGUI.cpp)

#### Free and internal functions

| Function | Description |
|---|---|
| `void sinEfecto()` | Draws next to the previous control the "(sin efecto)" mark indicating that this performance option has no effect on the engine. |
| `bool editarCapas(ConfigRendimiento::Fisica & f)` | Draws the collision layers section: the name of each layer and the triangular matrix of checkboxes indicating which layer pairs collide, with buttons to add and remove layers. Returns `true` if anything changed. |

### [`Scenes/Editor/VistaEscena.h`](../../FunshiEngineGL/src/Scenes/Editor/VistaEscena.h)

#### `struct VistaEscena`

Area of the screen where the scene is shown (the scene view panel or the whole window) with its position, size, and whether the mouse is over the scene; it is used by the tools that work with the mouse over the scene.

| Function | Description |
|---|---|
| `bool valida() const` | Indicates whether the view has width and height greater than 1 pixel. |
| `float aspecto() const` | Returns the width/height ratio of the view. |

### [`Scenes/Editor/Zoom2D.h`](../../FunshiEngineGL/src/Scenes/Editor/Zoom2D.h)

#### Free and internal functions

| Function | Description |
|---|---|
| `inline float aplicar(float orthoSize,float yoffset)` | Computes the new orthographic size of the 2D camera when zooming with the wheel, multiplying it by 0.9 raised to the scroll amount and clamping it to [0.1, 200]. With a scroll of 0, non-finite inputs or a non-positive size it returns the current value. |

## Scenes/Indice

Scenes available to a running game (Play in the editor or exported game) and scene changes requested by scripts. `CatalogoEscenasJuego` builds the list of scenes with their files and active camera from the project index or from the exported game's `Escenas.json`, and `CambioEscenaJuego` records the open scene and the change request for the end of the frame; neither depends on OpenGL or the editor.

### [`Scenes/Indice/CambioEscenaJuego.h`](../../FunshiEngineGL/src/Scenes/Indice/CambioEscenaJuego.h)

#### `class CambioEscenaJuego`

State of the scenes of a running game: catalog, initial scene, open scene and the change requested for the end of the frame. Only accepts the first request of each frame (the following ones return `false` and are reported through `std::cerr`) and can query an availability function before accepting a scene.

| Function | Description |
|---|---|
| `void fijarDisponible(Disponible disponible)` | Registers the function that indicates whether a catalog scene can be opened (for example, whether it has saved files). |
| `void iniciar(CatalogoEscenasJuego::Catalogo catalogo)` | Starts a game with the given catalog: the open and initial scene is `catalogo.actual` and any request is discarded. |
| `void terminar()` | Ends the game by clearing the catalog, the initial and open scenes and the pending request. |
| `bool enJuego() const` | Returns `true` if a game is running. |
| `bool solicitar(const std::string & nombreOId)` | Requests switching at the end of the frame to the scene given by name (case-insensitive) or id; the open scene also works, to reload it. Returns `false`, reporting the reason via `std::cerr`, if there is no game, the scene does not exist, there is already a request in the frame or it is not available. |
| `bool solicitarIndice(int indice)` | Requests switching to the scene at position `indice` in the catalog. Returns `false` if the index is out of range or the request is rejected. |
| `bool recargar()` | Requests reloading the open scene from the beginning. Returns `false` if there is no open scene or the request is rejected. |
| `bool hayPendiente() const` | Returns `true` if a scene change has been requested. |
| `std::string tomarPendiente()` | Returns the id of the requested scene (empty if there is none) and clears the request. |
| `void fijarActual(const std::string & id)` | Records the id of the scene left open. |
| `const CatalogoEscenasJuego::Catalogo & catalogo() const` | Returns the game's scene catalog. |
| `const std::string & inicioId() const` | Returns the id of the scene the game started with. |
| `const std::string & actualId() const` | Returns the id of the open scene. |
| `const std::string & actualNombre() const` | Returns the name of the open scene, or an empty string if there is none. |
| `int actualIndice() const` | Returns the position of the open scene in the catalog, or -1 if there is none. |
| `int cantidad() const` | Returns the number of scenes in the catalog. |
| `const std::string & nombre(int indice) const` | Returns the name of the scene at position `indice`, or an empty string if it is out of range. |
| `const std::string & nombreDe(const std::string & id) const` | Returns the name of the scene with that id, or an empty string if it does not exist. |
| `bool existe(const std::string & nombreOId) const` | Returns `true` if there is a scene with that name (case-insensitive) or id. |

### [`Scenes/Indice/CatalogoEscenasJuego.h`](../../FunshiEngineGL/src/Scenes/Indice/CatalogoEscenasJuego.h)

#### `struct CatalogoEscenasJuego::Escena`

Scene of the game catalog: id, name, path of the object index, objects folder, and id of the active camera (-1 if none).

#### `struct CatalogoEscenasJuego::Catalogo`

List of scenes of a game and the id of the open scene.

#### Free and internal functions

| Function | Description |
|---|---|
| `const Escena * porId(const Catalogo & catalogo,const std::string & id)` | Returns the scene with that id, or `nullptr` if it does not exist. |
| `const Escena * actual(const Catalogo & catalogo)` | Returns the open scene of the catalog, or `nullptr`. |
| `const Escena * buscar(const Catalogo & catalogo,const std::string & nombreOId)` | Looks up a scene by name case-insensitively and, if not found, by exact id; returns `nullptr` if there is no match. |
| `Catalogo desdeIndice(const IndiceEscenas::Indice & indice,const std::string & actual,const std::map<std::string,int> & camaras,std::string (* prefijoAbsoluto)(const std::string & proyecto,const std::string & relativo),const std::string & proyecto)` | Builds the catalog of an editor project from its index: for each scene computes with `prefijoAbsoluto` the paths of its object index and folder and takes its active camera from `camaras`. |
| `nlohmann::json exportadoAJson(const IndiceEscenas::Indice & indice,const std::map<std::string,int> & camaras)` | Returns the `Escenas.json` JSON of an exported game: format number, initial scene id and the list of scenes with id, name and active camera. |
| `bool leerExportado(const std::string & carpetaScenes,Catalogo & out,std::string & error)` | Reads the scenes of an exported game from `Escenas.json` in `carpetaScenes` (or, if it does not exist, a single scene from `Scene.db`), discarding entries with an invalid id or without a name, and leaves the initial scene open. Returns `false` with the reason in `error` if there are no usable scenes or the JSON is unreadable. |

### [`Scenes/Indice/CatalogoEscenasJuego.cpp`](../../FunshiEngineGL/src/Scenes/Indice/CatalogoEscenasJuego.cpp)

#### Free and internal functions

| Function | Description |
|---|---|
| `std::string minusculas(std::string s)` | Returns the string converted to lowercase. |
| `bool idValido(const std::string & id)` | Returns `true` if the id has between 1 and 32 characters, all alphanumeric, `-` or `_`. |
| `std::string conBarra(const std::string & ruta)` | Returns the path ending in `/`, appending it if it does not already end in `/` or `\`; an empty path is returned unchanged. |
| `std::string textoDe(const nlohmann::json & j,const char * clave)` | Returns the text value of the key in the JSON object, or an empty string if it is missing or is not text. |
| `int camaraDe(const std::map<std::string,int> & camaras,const std::string & id)` | Returns the active camera registered for scene `id`, or -1 if there is none. |

## Scenes/Juego

Game scene services shared between the editor's Play mode and the exported runtime. Manages the active and editing cameras, the script compilation queue with its progress notices, the synchronization of global scene properties with lighting and physics, and the game interface: web interfaces, native HUD, conversion of Canvases into widgets and placement and input of Canvases in camera and world mode.

### [`Scenes/Juego/AplicadorPropiedadesEscena.h`](../../FunshiEngineGL/src/Scenes/Juego/AplicadorPropiedadesEscena.h)

#### `class AplicadorPropiedadesEscena`

Synchronizes the global properties of the scene root with the game systems: 2D background color, ambient light in `LightSystem` and gravity in `PhysicsEngine`. Remembers the last applied gravity so as not to set it again as long as the scene, the physics engine or the value do not change.

| Function | Description |
|---|---|
| `PropiedadesEscena * propiedades(SceneRegistry * registry) const` | Returns the `PropiedadesEscena` component of the root of `registry`, or `nullptr` if it does not exist. |
| `void colorFondo(SceneRegistry * registry,DimensionProyecto dimension,const Apariencia & apariencia,float out[3]) const` | Writes to `out` the background color: in 2D projects whose scene properties define their own background it uses that color; otherwise, the effective background of the `Apariencia`. |
| `void aplicar(SceneRegistry * registry,LightSystem & lightSystem,PhysicsEngine * physics)` | Applies the ambient light from the scene properties to `lightSystem` and, if there is a physics engine, sets the gravity only when the engine, the properties or the gravity vector changed since the last application. Does nothing if the root has no properties. |
| `void reiniciarCache()` | Forgets the synchronized physics engine, properties and gravity, so that the next call to `aplicar` sets the gravity again. |

### [`Scenes/Juego/CameraFrameSafety.h`](../../FunshiEngineGL/src/Scenes/Juego/CameraFrameSafety.h)

#### Free and internal functions

| Function | Description |
|---|---|
| `inline CameraComponent * validarCamara(const SceneRegistry * escena,GameObject * propietario,CameraComponent * camara)` | Returns `camara` only if the scene contains `propietario` and that object's `CameraComponent` is exactly `camara`; in any other case, or if any argument is null, returns `nullptr`. |

### [`Scenes/Juego/Canvas3D.h`](../../FunshiEngineGL/src/Scenes/Juego/Canvas3D.h)

#### `enum Canvas3D::Modo`

Render mode of a Canvas: `Pantalla` (overlaid on the view), `Camara` (on a plane in front of a camera) or `Mundo` (on the local XY plane of its object).

#### `struct Canvas3D::Impacto`

Intersection of the mouse ray with a 3D Canvas: the Canvas object, the pixel (`x`, `y`) on its surface and the distance `t` along the ray.

#### Free and internal functions

| Function | Description |
|---|---|
| `int modoDe(GameObject & canvas)` | Returns the mode of the object's `Canvas` component; `Pantalla` if it has no Canvas or the stored value is neither `Camara` nor `Mundo`. |
| `std::vector<GameObject * > recolectarPantalla(ListaDE<GameObject * > * objetos,SceneRegistry * registro=nullptr)` | Returns the scene's root Canvases in `Pantalla` mode, in the draw order of `RecolectorCanvas`. With `registro` (the owner of `objetos`) it traverses its `Canvas` view. |
| `std::vector<GameObject * > recolectar(ListaDE<GameObject * > * objetos,SceneRegistry * registro=nullptr)` | Returns the scene's root Canvases that are drawn in 3D (`Camara` and `Mundo` modes), in the draw order of `RecolectorCanvas`. With `registro` (the owner of `objetos`) it traverses its `Canvas` view. |
| `void recolectarPorModo(ListaDE<GameObject * > * objetos,std::vector<GameObject * > & pantalla,std::vector<GameObject * > & escena,SceneRegistry * registro=nullptr)` | Performs a single `RecolectorCanvas` collection and splits it with a stable partition: `pantalla` receives the Canvas in `Pantalla` mode and `escena` those in `Camara` and `Mundo`, in the same order as `recolectarPantalla` and `recolectar`. It replaces the contents of both vectors and keeps their capacity. With `registro` (the owner of `objetos`) it traverses its `Canvas` view. |
| `GameObject * camaraDe(GameObject & canvas,ListaDE<GameObject * > * objetos,GameObject * camaraJuego)` | Returns the object whose name matches the camera specified in the Canvas and that has a `CameraComponent`; if the Canvas names none or it is not found, returns `camaraJuego`. |
| `void tamano(GameObject & canvas,float anchoVista,float altoVista,float & ancho,float & alto)` | Computes the pixel size of the Canvas surface: the reference resolution (minimum 1) in `Mundo` mode and the view size in the other modes. |
| `bool plano(GameObject & canvas,GameObject * camara,float anchoVista,float altoVista,PlanoCanvas & salida)` | Computes in `salida` the Canvas plane in the world: in `Mundo` mode from the object's global transform and in `Camara` mode in front of the camera, at the Canvas distance and no closer than the near plane. Returns `false` if the Canvas, the camera or the transform is missing, the size is empty or the plane is not valid. |
| `void ordenarImpactos(std::vector<Impacto> & impactos)` | Stably sorts the hits: first those of Canvas in `Camara` mode and, within each group, from smallest to largest distance. |
| `std::vector<Impacto> impactos(const std::vector<GameObject * > & canvases,ListaDE<GameObject * > * objetos,GameObject * camaraJuego,const GameObject * soloCamara,const glm::vec3 & origen,const glm::vec3 & direccion,float anchoVista,float altoVista)` | Returns the Canvases from `canvases` that the ray intersects, already sorted. Those in `Camara` mode use their camera or `camaraJuego` and, if `soloCamara` is given, only those of that camera count; hits farther than the closest collider are discarded. |
| `float distanciaColisionador(ListaDE<GameObject * > * objetos,const glm::vec3 & origen,const glm::vec3 & direccion)` | Returns the distance along the ray to the nearest sphere, capsule or cube collider, treated as boxes aligned to their local axes and ignoring objects that belong to a Canvas. Returns the maximum `float` if it hits none. |

### [`Scenes/Juego/Canvas3D.cpp`](../../FunshiEngineGL/src/Scenes/Juego/Canvas3D.cpp)

#### Free and internal functions

| Function | Description |
|---|---|
| `bool cortarCaja(const glm::vec3 & o,const glm::vec3 & d,const glm::vec3 & min,const glm::vec3 & max,float & t)` | Computes the intersection of a ray with an axis-aligned box in the box's space using the slab method. Returns `false` if there is no intersection; if there is, stores in `t` the entry distance, or 0 if the origin is inside. |

### [`Scenes/Juego/CapaInterfazJuego.h`](../../FunshiEngineGL/src/Scenes/Juego/CapaInterfazJuego.h)

#### `class CapaInterfazJuego`

Game HUD layer shared between the editor's Play mode and the exported runtime: manages the web interfaces (through `OverlayInterfaces`), the native HUD of Canvases in Screen mode and of `InterfazGrafica`, and the 3D Canvases projected from the active camera. Distributes mouse input and touches among the layers, applies safe margins and the phone simulator, and draws with its own `UIRenderer`.

| Function | Description |
|---|---|
| `CapaInterfazJuego(Rendering::Backend::IRenderBackend & backend,TextureManager * textureManager)` | Creates the `UIRenderer` on the render backend and assigns it the texture manager. |
| `~CapaInterfazJuego()` | Unloads all web views of the interfaces. |
| `void actualizarNativa(ListaDE<GameObject * > * objetos,bool habilitada,bool esEditor,const SimuladorTelefonoGUI * simuladorTelefono,CameraComponent * camaraActiva,GameObject * objetoCamaraActiva,const InputScripts * inputScripts=nullptr,SceneRegistry * registro=nullptr)` | Collects the screen Canvases, the 3D Canvases and the active `InterfazGrafica` instances and, if enabled, builds the interface input from ImGui (with the phone simulator or the safe margins) and the touches. Distributes the input from top to bottom among interfaces and Canvases, synchronizes the state of the web layers, and updates the 3D Canvases. With `registro`, the owner of `objetos`, the Canvas come from its `Canvas` view. |
| `void actualizarCanvas3D(ListaDE<GameObject * > * objetos,const EntradaUI & entrada,Vec2UI raton,float anchoVista,float altoVista,bool capturado,CameraComponent * camaraActiva,GameObject * objetoCamaraActiva)` | Builds and lays out the 3D Canvases with their size and, if the mouse was not captured by another layer, casts a ray from the active camera to deliver the input in local pixels to each hit Canvas in order; the others receive a blocked input. |
| `void pintarNativa(ListaDE<GameObject * > * objetos,bool habilitada,bool esEditor,const SimuladorTelefonoGUI * simuladorTelefono,SceneRegistry * registro=nullptr)` | If enabled, draws in ImGui's foreground list the screen Canvases and the active native layers of each `InterfazGrafica` (resolving the `{{...}}` placeholders with their state), inside the phone simulator's screen or the safe margins. With `registro`, the owner of `objetos`, the Canvas come from its `Canvas` view. |
| `void pintarWebHud(ListaDE<GameObject * > * objetos,float deltaTime,bool recibeInput)` | Draws the web HUD of the scene's interfaces and delivers input to them if `recibeInput` is true. |
| `void pintarVistaPreviaEditor(GameObject * seleccionado,bool modoJuego,float deltaTime,const char * nombreVentana)` | Shows in the editor window the web preview of the selected object's interface; in game mode it does not share the interfaces state. |
| `bool ratonSobreInterfazNativa() const` | Indicates whether the mouse is over any element of a screen Canvas, a 3D Canvas or an interactive `InterfazGrafica`. |
| `void tecla(int key,int action)` | Forwards a GLFW key to the web interface that has focus. |
| `void descargarHud()` | Unloads only the HUD web views. |
| `void limpiarEstadoSimulacion()` | Empties the interface state, the web views, the collected lists and the renderer's textures, and enables waiting for the pointer release. |
| `void vaciar()` | Unloads the web views, clears the collected lists and the renderer's textures and disables waiting for the pointer release. |
| `void filtrarEntradaTrasCambioEscena(EntradaUI & entrada)` | While waiting for the pointer to be released after a scene change, cancels the input's presses and clicks; the wait ends on the first frame with no button or touch pressed. |
| `bool esperandoLiberacionPuntero() const` | Indicates whether it is waiting for the pointer to be released after a scene change. |
| `UIRenderer * uiRenderer()` | Returns the layer's `UIRenderer`. |
| `EstadoInterfaces & estadoInterfaces()` | Returns a mutable reference to the interfaces' shared state. |
| `const EstadoInterfaces & estadoInterfaces() const` | Returns a constant reference to the interfaces' shared state. |
| `const std::vector<GameObject * > & canvases3D() const` | Returns the 3D Canvases collected in the last update. |
| `void setMargenesSeguros(float izquierda,float derecha,float arriba,float abajo)` | Sets the safe margins; negative values are treated as 0. |

#### `struct CapaInterfazJuego::MargenesSeguros`

Safe screen margins (left, right, top, bottom) in pixels that the native HUD respects outside the editor.

### [`Scenes/Juego/CompiladorScriptsEscena.h`](../../FunshiEngineGL/src/Scenes/Juego/CompiladorScriptsEscena.h)

#### `class CompiladorScriptsEscena`

Compilation queue of the scene's scripts in two phases per frame (showing the script name and then compiling it) with progress and load results, and timers for the status bar's progress and result notices. Subscribes to the scene's `EventBus` to discard entries for deleted objects or components.

| Function | Description |
|---|---|
| `GameObject * resolverEntradaValida(const CargaPendiente & item,ListaDE<GameObject * > * objs) const` | Returns the entry's owner object if it still exists (resolved by handle in the registry or by searching `objs`) and still contains the script; otherwise returns `nullptr`. |
| `bool avanzarHastaSiguienteValido(ListaDE<GameObject * > * objs)` | Advances the queue index discarding the entries whose owner or script are no longer valid; returns `true` if a valid entry remains at the current position. |
| `void invalidarPorObjeto(ObjetoHandle handle)` | Empties the queue entries whose owner has the given handle. |
| `void invalidarComponentesMuertos(ObjetoHandle handle)` | Empties the queue entries (of one object if `handle` is valid, or of all) whose owner no longer exists or no longer contains the script. Does nothing without a linked registry. |
| `void descartarColaSinDesreferenciar()` | Empties the queue and resets the index, the phase, the compilation-in-progress flag and the current script name without accessing the queued scripts. |
| `CompiladorScriptsEscena() = default` | Default constructor: no bound scene and an empty queue. |
| `~CompiladorScriptsEscena()` | Cancels the event subscription through `desvincularEscena`. |
| `CompiladorScriptsEscena(const CompiladorScriptsEscena &) = delete` | Deleted copy constructor: `CompiladorScriptsEscena` cannot be copied. |
| `CompiladorScriptsEscena & operator =(const CompiladorScriptsEscena &) = delete` | Deleted copy assignment operator: `CompiladorScriptsEscena` cannot be copied. |
| `void vincularEscena(SceneRegistry * registry,EventBus * events)` | Binds the scene's registry and event bus and subscribes to the scene-cleared, object-removed and component-structure-changed events to invalidate queue entries. |
| `void desvincularEscena()` | Cancels the event bus subscription and forgets the registry and the bus. |
| `void encolarIniciales(ListaDE<GameObject * > * objs,bool inmediato=false)` | Walks the scene scripts that need compiling: loads in the same frame those that are cached (or all of them if `inmediato` is true) and queues the rest with deferred loading. Resets the counters and results and leaves the compilation in progress if valid entries remain. While the call lasts it keeps a `CacheArtefactosCpp::SesionHuellas` open, so the cache query and the loading of every instance of a source share a single include fingerprint. |
| `void procesar(ListaDE<GameObject * > * objs,bool enSimulacion,bool esRuntimeExportado=false)` | Outside simulation it empties the queue. In simulation, with the queue empty it looks for scripts that need compiling (except in the exported runtime); with entries it alternates per frame between publishing the current script's name and loading it, recording the result and advancing to the next valid entry. Each step keeps a `CacheArtefactosCpp::SesionHuellas` open only while the call lasts. |
| `void limpiarCola(ListaDE<GameObject * > * objs=nullptr)` | Removes the load deferral of the still queued scripts that remain valid and empties the queue. |
| `void descargarTodos(ListaDE<GameObject * > * objs)` | Empties the queue, clears all Kotlin interfaces and releases the behaviour of each `Script` of the scene objects. |
| `void notificarInicioPlay()` | Shows the progress notice for the minimum time `kOverlayProgresoMin` and marks that the result must be shown when finished. |
| `void actualizarOverlay(float dt)` | Updates the notice timers: keeps the progress visible while a compilation is in progress, hides it after the minimum time once finished, and shows the result for `kOverlayResultadoSeg` seconds. |
| `bool enCurso() const` | Indicates whether a script compilation is in progress. |
| `bool colaVacia() const` | Indicates whether the compilation queue is empty. |
| `const std::string & cargaActual() const` | Returns the path of the script being processed. |
| `std::size_t cargaHecha() const` | Returns the number of scripts already loaded in the current batch. |
| `std::size_t cargaTotal() const` | Returns the total number of scripts in the current batch. |
| `const std::vector<ScriptRuntime::ResultadoCarga> & resultados() const` | Returns the load results of the current batch. |
| `bool overlayProgresoVisible() const` | Indicates whether the compilation progress notice should be shown. |
| `bool overlayResultadoVisible() const` | Indicates whether the compilation result notice should be shown. |

#### `struct CompiladorScriptsEscena::CargaPendiente`

Entry of the compilation queue: pointer to the `Script`, handle of the owning object, and pointer to the owner used when there is no valid handle.

#### `enum CompiladorScriptsEscena::FaseCarga`

Processing phase of the current script in the queue: `Mostrar` (publishes its name) or `Compilar` (loads it).

### [`Scenes/Juego/CompiladorScriptsEscena.cpp`](../../FunshiEngineGL/src/Scenes/Juego/CompiladorScriptsEscena.cpp)

#### Free and internal functions

| Function | Description |
|---|---|
| `bool objetoContieneScript(GameObject * owner,const Script * script)` | Indicates whether the component list of `owner` contains exactly the component `script`; returns `false` if either is null or the object has no components. |

### [`Scenes/Juego/GestorCamarasEscena.h`](../../FunshiEngineGL/src/Scenes/Juego/GestorCamarasEscena.h)

#### `class GestorCamarasEscena`

Scene camera manager: resolves the game's active camera (the requested one, the first in the scene, or one created if there is none), keeps the editor viewport's free camera outside the registry, saves and applies its state, adapts it to 2D or 3D projects, and stores the navigation sensitivities.

| Function | Description |
|---|---|
| `void asegurarCamaraEdicion(DimensionProyecto dimension)` | Creates the editing camera if it does not exist yet: a `SimpleObject` named `CamaraEdicion` with a `Transform` at the initial position according to the dimension and a `CameraComponent` (orthographic in 2D) that is not added to the scene registry. |
| `void fijarCamaraSolicitada(GameObject * object)` | Stores the object as the requested camera together with its `ObjetoHandle`; `nullptr` clears the request. |
| `bool camaraSolicitadaVigente() const` | Indicates whether there is a requested camera and the registry still resolves its handle to the same address; a deleted object stops counting even if another one occupies its address. |
| `GestorCamarasEscena(SceneRegistry * registry,EditorController * editor)` | Stores the pointers to the scene registry and the editor controller. |
| `~GestorCamarasEscena()` | Default destructor: releases its own editing camera. |
| `CameraComponent * getActiveCamera(DimensionProyecto dimension)` | Returns the game's active camera: the requested one if it is still in the scene, otherwise the first one with a `CameraComponent` and, if there is none, creates through the editor a `CamaraPrincipal` object with a camera at the initial position (orthographic in 2D). Returns `nullptr` if there is no registry and no way to create it. The requested one is validated by handle. |
| `GameObject * getActiveCameraObject() const` | Returns the active camera object resolved in the last call to `getActiveCamera`. |
| `GameObject * getRequestedActiveCamera() const` | Returns the object of the camera requested as active, or `nullptr`. |
| `void limpiarSiEsSolicitada(const GameObject * objeto)` | Clears the requested camera if it matches `objeto`. |
| `void reiniciarContadorCamaras()` | Resets to 0 the counter used to number new cameras. |
| `CameraComponent * getEditorCamera(DimensionProyecto dimension)` | Returns the edit camera's `CameraComponent`, creating it if needed. |
| `GameObject * getEditorCameraObject(DimensionProyecto dimension)` | Returns the edit camera object, creating it if needed. |
| `CameraComponent * getViewportCamera(bool usarCamaraJuego,DimensionProyecto dimension)` | Returns the camera used in the viewport: the active game camera if `usarCamaraJuego` is true, or the editing camera otherwise. |
| `GameObject * getViewportCameraObject(bool usarCamaraJuego,DimensionProyecto dimension)` | Returns the object of the camera used in the viewport: that of the active game camera or that of the editing camera. |
| `CamaraEdicion obtenerEstadoCamaraEdicion() const` | Returns the state of the editing camera (position, rotation, field of view, orthographic size and projection) marked as configured, or a default state if the camera or its components do not exist. |
| `void aplicarEstadoCamaraEdicion(const CamaraEdicion & estado,DimensionProyecto dimension)` | Applies a saved state to the editing camera; in 2D it forces orthographic projection, neutral rotation and a valid Z distance. Without a configured state, it places it at the initial position with a field of view of 45 and an orthographic size of 5. |
| `void ajustarDimension(DimensionProyecto dimension)` | If the project is 2D, places the editing camera with neutral rotation, adjusts its Z distance if it is less than or equal to 1, and forces orthographic projection. |
| `void setActiveCamera(GameObject * object)` | Requests the given object as the active camera if it is in the scene and has a `CameraComponent`; otherwise, clears the request. |
| `int getActiveCameraId() const` | Returns the id of the camera object requested as active, or -1 if there is none or it is no longer in the scene. |
| `void setActiveCameraById(int id)` | Requests as active the camera whose object has the given id; with a negative id or no match it clears the request. |
| `void limpiarCacheCamaraActiva()` | Forgets the resolved active camera, its object and the requested camera. |
| `GameObject * agregarCamaraEnVistaActiva(bool usarCamaraJuego,DimensionProyecto dimension)` | Creates through the editor an object with a visible `CameraComponent` at the position and rotation of the viewport camera, with a non-repeated `Camara N` name; requests it as active, selects it and returns it, or returns `nullptr` if there is no editor or registry. |
| `float getSensibilidadCamara() const` | Returns the rotation sensitivity of the editor camera. |
| `void setSensibilidadCamara(float valor)` | Sets the camera's rotation sensitivity; ignores non-positive values. |
| `float getSensibilidadMovimientoCamara() const` | Returns the panning sensitivity of the editor camera. |
| `void setSensibilidadMovimientoCamara(float valor)` | Sets the camera's movement sensitivity; ignores non-positive values. |

### [`Scenes/Juego/InterfacesJuego.h`](../../FunshiEngineGL/src/Scenes/Juego/InterfacesJuego.h)

#### Free and internal functions

| Function | Description |
|---|---|
| `std::vector<InterfaceComponent * > recolectarDeEscena(ListaDE<GameObject * > * objetos)` | Returns the active `InterfaceComponent` with an HTML path of the objects active in the hierarchy, including the adapters of the active web layers of each `InterfazGrafica`, stably sorted by ascending `z`. |
| `std::vector<InterfazGrafica * > recolectarInterfacesGraficas(ListaDE<GameObject * > * objetos)` | Returns the active `InterfazGrafica` components of the objects active in the hierarchy, stably sorted by ascending `z`. |

### [`Scenes/Juego/OverlayInterfaces.h`](../../FunshiEngineGL/src/Scenes/Juego/OverlayInterfaces.h)

#### `class OverlayInterfaces`

Draws the scene's web (HTML) interfaces as a HUD over the game screen and their preview in an editor window, with separate `VistasWebUI` view sets. Forwards the mouse to the view with the highest `z` under the cursor, which takes keyboard focus.

| Function | Description |
|---|---|
| `void pintarHud(ListaDE<GameObject * > * objetos,EstadoInterfaces * estado,float deltaTime,bool recibeInput)` | Collects the active interfaces, synchronizes their views with the screen size and the scripts' state, places them according to their anchor, draws them in the foreground list and, if `recibeInput` is true, routes the mouse; otherwise, releases the focus. |
| `void pintarVistaPrevia(GameObject * seleccionado,EstadoInterfaces * estado,float deltaTime,const char * nombreVentana)` | Shows in the window `nombreVentana` the web view of the selected object's interface scaled to the available width, or loading, error or missing texture messages; forwards the mouse and focus while the cursor is over the image. If the object has no interface with HTML, unloads the preview. |
| `void tecla(int codigo,int action)` | Sends the GLFW key to the focused view; `action` 0 is release, 1 press and 2 repeat. |
| `void descargarHud()` | Releases the focus and unloads the HUD views. |
| `void vaciar()` | Releases focus and unloads the HUD and preview views. |
| `void enrutarRaton(const std::vector<InterfaceComponent * > & interfaces)` | Searches, from highest to lowest `z`, for the loaded view whose rectangle contains the mouse, gives it focus and forwards the mouse to it in local coordinates; if none contains it, releases the focus. |
| `void soltarFoco()` | Removes keyboard focus from the view that had it and forgets the focused interface. |

### [`Scenes/Juego/OverlayInterfaces.cpp`](../../FunshiEngineGL/src/Scenes/Juego/OverlayInterfaces.cpp)

#### Free and internal functions

| Function | Description |
|---|---|
| `ImTextureID aTextura(void * handle)` | Converts a generic texture handle into an `ImTextureID`. |
| `void reenviarRaton(VistaWebUI & vista,int x,int y)` | Forwards to the web view the mouse position in local coordinates, the presses and releases of the three buttons and the wheel. |

### [`Scenes/Juego/PlanoCanvas.h`](../../FunshiEngineGL/src/Scenes/Juego/PlanoCanvas.h)

#### `struct PlanoCanvas`

World placement of the surface of a Canvas in `Camara` or `Mundo` mode: the point of pixel (0, 0), the world offsets per pixel to the right and downward, and the surface size in pixels. It is used by drawing, mouse input and the editor.

| Function | Description |
|---|---|
| `glm::vec3 punto(float x,float y) const` | Returns the world point corresponding to pixel (`x`, `y`). |
| `glm::vec3 centro() const` | Returns the world point at the center of the surface. |
| `glm::vec3 normal() const` | Returns the unit normal of the side from which the Canvas reads correctly; if the axes are degenerate it returns (0, 0, 1). |
| `bool valido() const` | Indicates whether the plane has a positive size and non-null, non-parallel axes. |

#### Free and internal functions

| Function | Description |
|---|---|
| `void tamanoPlanoCamara(bool ortografica,float fovGrados,float mediaAlturaOrto,float aspecto,float distancia,float & ancho,float & alto)` | Computes the width and height in world units of the frustum slice at `distancia`: in orthographic the height is twice `mediaAlturaOrto` and in perspective it depends on the vertical field of view (clamped between 1 and 179 degrees); the width is the height times the aspect ratio. |
| `PlanoCanvas deCamara(const glm::mat4 & vista,bool ortografica,float fovGrados,float mediaAlturaOrto,float aspecto,float distancia,float anchoPx,float altoPx)` | Builds the plane of a Canvas in `Camara` mode: centered in front of the camera defined by the view matrix, at `distancia`, filling the whole frustum and with a surface of `anchoPx` by `altoPx` pixels. |
| `PlanoCanvas deMundo(const glm::mat4 & modelo,float anchoPx,float altoPx,float pixelesPorUnidad)` | Builds the plane of a Canvas in `Mundo` mode: on the object's local XY plane, centered at its origin, with `pixelesPorUnidad` pixels per unit (100 if the value is not positive) before the object's scale. |
| `bool cortar(const PlanoCanvas & plano,const glm::vec3 & origenRayo,const glm::vec3 & direccionRayo,float & x,float & y,float & t)` | Intersects a ray with a unit direction with the plane and stores the pixel in `x`, `y` and the distance in `t`. Returns `false` if the plane is not valid, the ray is parallel, the intersection is behind the origin or the point falls outside the rectangle. |
| `void pixelDe(const PlanoCanvas & plano,const glm::vec3 & punto,float & x,float & y)` | Projects a world point onto the plane and leaves in `x`, `y` the coordinates of the corresponding pixel. |

### [`Scenes/Juego/PlanoCanvas.cpp`](../../FunshiEngineGL/src/Scenes/Juego/PlanoCanvas.cpp)

#### Free and internal functions

| Function | Description |
|---|---|
| `float largo2(const glm::vec3 & v)` | Returns the squared length of the vector. |

### [`Scenes/Juego/RecolectorCanvas.h`](../../FunshiEngineGL/src/Scenes/Juego/RecolectorCanvas.h)

#### `struct RecolectorCanvas::ElementoCanvas`

Already resolved Canvas element: object, rectangle in screen pixels, parent rectangle in which it was placed, accumulated alpha and interactivity.

#### Free and internal functions

| Function | Description |
|---|---|
| `std::vector<GameObject * > recolectar(ListaDE<GameObject * > * objetos,SceneRegistry * registro=nullptr)` | Returns the objects with `Canvas` active in the hierarchy that are not inside another Canvas, stably sorted by the Canvas order. With `registro` (the owner of `objetos`) it traverses its `Canvas` view. |
| `void construir(GameObject & canvas,float ancho,float alto,LienzoUI & salida)` | Replaces the widgets in `salida` with those of the Canvas elements resolved for a screen of `ancho` by `alto` pixels; each widget's id is the object's name. |
| `void sincronizarDesdeSistema(GameObject & canvas,const SistemaUI & sistema)` | Copies back to the Canvas's `DeslizadorUI`, `CasillaUI` and `DesplegableUI` components the values that changed in the `SistemaUI` through interaction. |
| `float escalaDe(GameObject & canvas,float ancho,float alto)` | Returns the Canvas scale factor for a screen of `ancho` by `alto` pixels, or 1 if the object has no Canvas. |
| `std::vector<ElementoCanvas> resolver(GameObject & canvas,float ancho,float alto)` | Returns the Canvas elements resolved over the screen of `ancho` by `alto`, in draw order, starting from the alpha and interactivity of the Canvas's own `GrupoUI`. Returns an empty list if the object has no Canvas. |
| `GameObject * canvasRaiz(GameObject & objeto)` | Returns the outermost Canvas among the object and its ancestors (the object itself if it is the only one), or `nullptr` if none has a Canvas. |
| `bool enCanvasDePantalla(GameObject & objeto)` | Indicates whether the root Canvas containing the object is in Screen mode. |
| `bool sinTransformacion(GameObject & objeto)` | Indicates whether the object's 3D transform is not used because a Canvas positions it: it is true for the elements of any Canvas and for the Canvas itself, except a root Canvas in World mode. |
| `GameObject * elementoPorNombre(GameObject & canvas,const std::string & nombre)` | Returns the first Canvas element in hierarchy order whose name matches `nombre`, or `nullptr`. |
| `std::vector<std::string> nombresDeElementos(GameObject & canvas)` | Returns the names of the Canvas elements in hierarchy order. |

### [`Scenes/Juego/RecolectorCanvas.cpp`](../../FunshiEngineGL/src/Scenes/Juego/RecolectorCanvas.cpp)

#### Free and internal functions

| Function | Description |
|---|---|
| `Vec2UI vec2(const float (& v)[2])` | Converts an array of two floats into a `Vec2UI`. |
| `ColorUI color(const float (& c)[4])` | Converts an RGBA array of four floats into a `ColorUI`. |
| `ColorUI multiplicar(const ColorUI & a,const ColorUI & b)` | Returns the channel-by-channel product of two colors. |
| `ColorUI aplicarAlfa(ColorUI c,float alfa)` | Returns the color with its alpha multiplied by `alfa` clamped to [0, 1]. |
| `GeometriaUI geometriaDe(const funshi::escena::RectTransformUI & rt)` | Converts the data of a `RectTransformUI` (anchors, pivot, position and size) into a `GeometriaUI`. |
| `EscaladoCanvas escaladoDe(const funshi::escena::Canvas & c)` | Converts the scaling data of a `Canvas` component into an `EscaladoCanvas` (constant pixels or scale with screen, reference resolution, blend and fixed factor). |
| `WidgetUI widgetBase(const std::string & id,TipoWidgetUI tipo,const RectUI & r)` | Creates a `WidgetUI` with the given id and type, anchored at the top left and with the offset and size of the already resolved rectangle. |
| `void agregarWidgets(GameObject & objeto,const RectUI & r,float escala,float alfaGrupo,bool interactivoGrupo,LienzoUI & salida)` | Appends to `salida` the widgets corresponding to the object's interface components (panel, button tinted by its image, image, slider, checkbox, drop-down and text), applying the alpha and interactivity inherited from the groups and scaling the font sizes. |
| `void recorrer(GameObject & padre,const RectUI & rectPadre,float escala,float alfaPadre,bool interactivoPadre,std::vector<ElementoCanvas> & salida,int profundidad)` | Recursively traverses the active children of `padre` up to the maximum depth, accumulating the alpha and interactivity of the `GrupoUI` components and resolving each child's rectangle with `RectTransformUI` within its parent's; adds each element to `salida` in draw order. |
| `template<typename Visitante> bool visitarElementos(GameObject & padre,Visitante && visitar,int profundidad)` | Recursively traverses the descendants of `padre` with `RectTransformUI` in hierarchy order and calls `visitar` with each one; stops and returns `true` as soon as the visitor returns `true`. |

## Scenes/Registro

Structural registry of the scene. `SceneRegistry` owns all `GameObject` instances, maintains the hierarchy in a linked tree, a linear view rebuilt on demand and indices by id, handle, position and tag, and offers creation, deletion, reparenting and subtree extraction and restoration for undo; it also includes access to the root's scene properties and the initial seeding policy according to the project dimension. It also keeps per-component-type views: dense lists of (object, component) pairs in the order of the linear view, which systems traverse to visit only the objects of a type.

### [`Scenes/Registro/PropiedadesEscenaRaiz.h`](../../FunshiEngineGL/src/Scenes/Registro/PropiedadesEscenaRaiz.h)

#### Free and internal functions

| Function | Description |
|---|---|
| `PropiedadesEscena * de(SceneRegistry * escena)` | Returns the `PropiedadesEscena` component of the scene root, or `nullptr` if the scene is null, has no root or the root does not have it. |
| `PropiedadesEscena * de(GameObject * raiz)` | Returns the `PropiedadesEscena` component of the root object, or `nullptr` if the root is null or does not have it. |
| `PropiedadesEscena * garantizar(SceneRegistry & escena)` | Ensures the root has `PropiedadesEscena`: if it does not exist, creates an instance that takes the fog from the scene's first visible `Skybox` and adds it to the root. Returns the properties, or `nullptr` if there is no root. |

### [`Scenes/Registro/RecorridoComponentes.h`](../../FunshiEngineGL/src/Scenes/Registro/RecorridoComponentes.h)

#### Free and internal functions

| Function | Description |
|---|---|
| `template<typename T,typename F> void recorrerConComponente(ListaDE<GameObject * > * objetos,SceneRegistry * registro,F && visitar)` | Calls `visitar(objeto, componente)` with every object of `objetos` that has a `T` component, in list order, passing the first one in insertion order (the same one `getComponent<T>` returns). If `registro` owns `objetos` (its linear view) it traverses the registry's `T` view and visits only the objects that have the component; otherwise it traverses the list and asks each object. The traversal through the view does not allow `visitar` to modify the scene or the components of the registered objects. |

### [`Scenes/Registro/SceneRegistry.h`](../../FunshiEngineGL/src/Scenes/Registro/SceneRegistry.h)

#### `class SceneRegistry`

Owner of all the `GameObject` instances of a scene: stores them as `std::unique_ptr` and keeps the hierarchy in an `ArbolEnlazado`, a linear preorder view rebuilt only after mutations, and indices by handle, id, tree position and tag. Reuses the ids freed by deletions and exposes only non-owning pointers. Assigns each registered object a dense slot, an index in a vector that holds the object and its `ObjetoHandle`: the slot is freed when the object leaves the scene and taken by the next registered object; since a handle is never repeated, it acts as the slot's generation. For each requested component type it keeps a view with the (object, component) pairs of the components of that type or derived ones, in preorder and, within an object, in insertion order; each registered object receives the registry's component change counter, so the views are rebuilt only when the structure changes or a registered object adds, removes or extracts components.

| Function | Description |
|---|---|
| `void createDefaultRoot()` | Creates the default root: an `ObjetoEscena` with id 0, without a parent, as the tree root, and registers its indices. |
| `void refreshTransformOrigins(Position<GameObject * > * parent)` | Recursively traverses the children of `parent` in the tree and sets each object's parent entity. |
| `void registrarIndicesObjeto(GameObject * obj,Position<GameObject * > * pos)` | Registers the object in the position and id indices, assigns it a slot (the last freed one or a new one at the end) with its handle, updates the highest id seen and increments the structural revision. If another registered object already uses the id, it records that there are repeated ids (the mark is cleared by `clear` and `replaceRoot`). When registering a new object it hands it the registry's component change counter. |
| `void desregistrarIndicesObjeto(GameObject * obj)` | Removes the object from the position and id indices (the id entry only if it points to it), frees its slot for reuse and increments the structural revision. The object stops reporting its component changes to the registry. |
| `void vaciarIndices()` | Clears the slots, the free-slot list and the indices by handle, position, id and tag. Before that, it removes the component change counter from every registered object. |
| `void asegurarIndiceEtiquetas() const` | Rebuilds the object-by-tag index if the structural revision or the global tag revision of `GameObject` changed, traversing the linear view if it is up to date or, otherwise, the owned objects. |
| `template<typename T> static bool esComponenteDe(const Component * componente)` | Filter of the `T` view: tells whether the component is a `T` or derives from `T` (`dynamic_cast`). |
| `SceneRegistry()` | Constructor: creates the default root. |
| `~SceneRegistry()` | Empties the linear view, deletes the tree, clears the indices and destroys all owned objects. |
| `ArbolEnlazado<GameObject * > * getEntitysTree()` | Returns a non-owning pointer to the hierarchy tree. |
| `ListaDE<GameObject * > * getGameObjects()` | Returns a non-owning pointer to the linear object view. |
| `void refreshGameObjectView()` | If there were mutations since the last time, rebuilds the linear view in a single preorder pass (without including the root) and synchronizes each object's parent entity. The pass uses `ArbolEnlazado::recorrerDescendientesPreorden`, which does not validate each position among its siblings. |
| `void iniciarCargaLote()` | Enters batch load mode by incrementing a counter; while it is active, insertions do not rebuild the linear view. |
| `void finalizarCargaLote()` | Decrements the batch load counter and, when it reaches zero, rebuilds the linear view if it became stale. |
| `GameObject * getRoot() const` | Returns the root object of the tree, or `nullptr` if the tree is empty. |
| `bool contains(GameObject * object) const` | Indicates whether an object is registered at that address. A new object occupying the address of a deleted one also passes: code that keeps a pointer across frames validates it by handle with `contiene` or `resolver`. |
| `GameObject * resolver(ObjetoHandle handle) const` | Returns the object registered with that handle in O(1), by looking up its slot and comparing the stored handle, or `nullptr` if the handle is invalid or not registered. |
| `bool contiene(ObjetoHandle handle) const` | Indicates whether the handle corresponds to a registered object. |
| `std::uint32_t slotDe(const GameObject * object) const` | Returns the object's slot, in [0, `capacidadSlots()`), or `kSinSlot` if it is null or not registered. |
| `GameObject * objetoEnSlot(std::uint32_t slot) const` | Returns the object occupying the slot, or `nullptr` if it is free or out of range. |
| `ObjetoHandle handleEnSlot(std::uint32_t slot) const` | Returns the handle of the object occupying the slot, or an invalid handle if it is free or out of range. |
| `std::size_t capacidadSlots() const` | Returns the number of slots, occupied and free: an upper bound of any slot plus one, used to size parallel per-object structures. |
| `GameObject * createObject(std::unique_ptr<GameObject> object,GameObject * parent=nullptr)` | Takes ownership of the object and inserts it as a child of `parent` (or of the root); if the tree is empty it makes it the root. Assigns a free id if the object has id 0 or removes its id from the free ones, and returns the non-owning pointer, or `nullptr` if the object is null or the parent is not registered. |
| `int siguienteIdDisponible() const` | Returns, without reserving it, the lowest freed id or, if there is none, the next unused id from the maximum seen (minimum 1). |
| `int reservarSiguienteId()` | Takes and returns the lowest freed id or, if there is none, the next available id, updating the maximum id seen. |
| `bool cambiarId(GameObject * object,int nuevoId)` | Changes the id of a registered object and updates the id index: removes the entry of the previous id if it points to the object, takes the new id out of the freed ids and updates the maximum id seen; the previous id is not added to the freed ids. Returns `true` if the object already had that id and `false` if the object is not registered, the id is negative or another object uses it. |
| `bool replaceRoot(std::unique_ptr<GameObject> root)` | Empties the scene and replaces the root with the received object, resetting all indices and counters. Returns `false` if the object is null. |
| `bool deleteObject(GameObject * object)` | Deletes the object and its entire subtree, freeing their ids; if it is the root, clears the scene. Returns `false` if the object is not registered. |
| `bool deleteObjectByID(int id)` | Deletes the object with the given id and its subtree. Returns `false` if it does not exist. |
| `bool reparent(GameObject * object,GameObject * parent,bool preservarPoseMundial=true)` | Moves the object so that it becomes a child of `parent`; by default it rewrites its local transform to preserve the world pose. If it moves the object it increments the structural revision, so the tag index follows the new preorder. Returns `false` if either is not registered, they are the same object, the object is the root or `parent` is a descendant of the object. |
| `void clear()` | Clears the scene: removes the tree, the view, the indices, the freed ids and all objects, and creates a new default root. Slots start over with the new root. |
| `GameObject * getObjectByID(int id) const` | Returns the object with the given id using the id index and, if it is not there, walking the owned objects; returns `nullptr` if it does not exist. |
| `bool indicePorIdCoincideConVista() const` | Returns `true` if the linear view is up to date and no id is repeated; then the object returned by `getObjectByID` is the first one in the view with that id, or the root, which the view does not include. |
| `const std::vector<GameObject * > & obtenerObjetosPorEtiqueta(const std::string & etiqueta) const` | Returns the list of objects with the given tag, rebuilding the tag index only if the structure or any tag changed; returns an empty list if there are no matches. |
| `template<typename T> const std::vector<ParComponente> & vistaComponentes()` | Brings the linear view up to date and returns the view of type `T`: the (object, component) pairs of every component that is a `T` or derives from `T`, in the order of the linear view (preorder, without the root) and, within an object, in insertion order; an object with several components of the type yields several pairs. The views are rebuilt only if the structure or the components of a registered object changed. The list is valid until the next scene mutation: the same view cannot be requested nor the scene modified while it is being traversed. |
| `void actualizarTransformsGlobales()` | Brings the linear view up to date and computes the global transforms of the root and of each object of the view in pre-order, each one from its parent's global already computed in the same pass (`Entity::actualizarGlobalEnPasada`), and leaves them pinned until a `Transform` revision or a hierarchy changes. The results are the same ones `getGlobalTransform` gives when queried object by object. It walks nothing if the registry's last pass is still current and the structure did not change. |
| `std::uint64_t revisionComponentes() const` | Returns the counter of component additions, removals and extractions in the registered objects. |
| `std::uint64_t reconstruccionesVistasComponentes() const` | Returns how many per-type view build passes the registry has made. |
| `std::vector<std::unique_ptr<GameObject>> takeSubtree(GameObject * object)` | Disconnects the object and its subtree from the tree, removes them from the indices, frees their ids and returns their `std::unique_ptr` in preorder (parent before children). Returns an empty vector if the object is null, is the root or is not registered. The extracted objects keep their handle and their slots become free. |
| `GameObject * restoreSubtree(std::vector<std::unique_ptr<GameObject>> objects,GameObject * parent)` | Reinserts objects extracted with `takeSubtree` under `parent` (or the root), preserving the parent-child relationships internal to the batch and reassigning ids that are already in use. Returns the first restored object, or `nullptr` if the batch is empty or the parent is not registered. Each restored object keeps its handle and takes a free slot or a new one. |

#### `struct SceneRegistry::SlotObjeto`

Dense slot of the registry: the `GameObject` occupying it and its `ObjetoHandle`; a free slot has a null object and an invalid handle.

### [`Scenes/Registro/SiembraEscena.h`](../../FunshiEngineGL/src/Scenes/Registro/SiembraEscena.h)

#### `struct SiembraEscena::PosicionInicial`

Initial position (`x`, `y`, `z`) of the main camera seeded in a new scene.

#### Free and internal functions

| Function | Description |
|---|---|
| `inline bool sembrarGrilla(DimensionProyecto dimension)` | Indicates whether a new scene must include the grid: only in `DimensionProyecto::TresD` projects. |
| `inline PosicionInicial posicionCamaraInicial(DimensionProyecto dimension)` | Returns the initial position of the camera: (0, 0, 40) in 2D projects and (0, 8, 40) in 3D projects. |

### [`Scenes/Registro/VistasComponentes.h`](../../FunshiEngineGL/src/Scenes/Registro/VistasComponentes.h)

#### `struct ParComponente`

A scene component together with the object that carries it.

#### `class VistasComponentes`

Per-component-type views of a scene, owned by `SceneRegistry`. For each requested type it keeps a dense list of `ParComponente` with the components of that type or derived ones, in the order of the linear view and, within an object, in insertion order. The views remember the scene revision they were built with: with another revision all known views are rebuilt in a single pass over the objects, and a type requested for the first time with no scene changes builds only its own view. Each view lives in its own block, so requesting a new type does not move the lists of the others.

| Function | Description |
|---|---|
| `const std::vector<ParComponente> & obtener(const std::type_info & tipo,Filtro filtro,ListaDE<GameObject * > & objetos,Revision revision)` | Returns the view of `tipo` built over `objetos` (the linear view already up to date), creating it the first time. If `revision` differs from the stored one, it clears and rebuilds all views in one pass; otherwise, if the type is new, it builds only its view. The list is valid until the next call that rebuilds it. |
| `std::uint64_t reconstrucciones() const` | Returns the number of build passes made since the object was created. |
| `const TipoConcreto & clasificar(const Component & componente)` | Returns the views the component's concrete type belongs to, testing each view's filter only once per concrete type (including the views added later). |
| `template<typename F> void recorrer(ListaDE<GameObject * > & objetos,F && f)` | Walks the components of each object of `objetos` in order and calls `f` with the object, the component and its classified concrete type. |

#### `struct VistasComponentes::Revision`

Scene revision a view is built with: the registry's structural one (additions, removals and reparenting) and the component one of the registered objects; two revisions are equal if both match.

| Function | Description |
|---|---|
| `bool operator ==(const Revision & otra) const` | Returns `true` if both revisions match in the structural and in the component revision. |

#### `struct VistasComponentes::Vista`

View of a type: the `type_info` of the requested type, its filter and the list of pairs.

#### `struct VistasComponentes::TipoConcreto`

Concrete component type already seen: its `type_info`, the indices of the views it belongs to and how many views (the first ones) have already been tested with it.

## Scenes/Serializacion

The engine's scene persistence. Saves the `GameObject` tree as a preorder text index (`BBDDObjetos.txt` with `=>` and `<=` markers) plus one `.db` binary per object, rebuilds it on load with validation and diagnostics, and maintains a JSON manifest of asset paths that is reapplied on load and allows rewriting or repairing paths when files are moved.

### [`Scenes/Serializacion/AdaptadorFlujo.h`](../../FunshiEngineGL/src/Scenes/Serializacion/AdaptadorFlujo.h)

#### `struct AdaptadorFlujo::detalle::LimiteLectura`

End of the payload that bounds the reads of `leer` on a stream: the stream it applies to and the absolute position where the payload ends. With a null stream there is no limit.

#### `class AdaptadorFlujo::LimitePayload`

RAII guard that, while it lives, makes `leer` on the given stream copy only up to the end of the component's payload (FOB2 v2) instead of up to the end of the stream. When destroyed it restores the previous limit, so it can be nested.

| Function | Description |
|---|---|
| `LimitePayload(const std::istream * flujo,std::streampos fin)` | Constructor: stores the active limit and sets `fin` as the limit for reads on `flujo`; with a null `flujo` it leaves reads unbounded. |
| `~LimitePayload()` | Destructor: restores the limit that was active when it was constructed. |
| `LimitePayload(const LimitePayload &) = delete` | Deleted copy constructor: `LimitePayload` cannot be copied. |
| `LimitePayload & operator =(const LimitePayload &) = delete` | Deleted copy assignment operator: `LimitePayload` cannot be copied. |

#### Free and internal functions

| Function | Description |
|---|---|
| `inline void escribir(std::ostream * archivo,const funshi::escena::Escritor & out)` | Dumps the bytes accumulated in the `Escritor` to the output stream; does nothing if the stream is null or the writer is empty. |
| `inline LimiteLectura & limiteActual()` | Returns the read limit active on the current thread (`thread_local` variable). |
| `template<class Decodificar> bool leer(std::istream * archivo,Decodificar && decodificar)` | Reads from the current position to the end of the stream or, if a `LimitePayload` is active for that stream, only up to the end of the payload; decodes it with `decodificar(Lector&)` and leaves the cursor right after what was consumed. If the block is truncated or invalid, moves the stream to the end, marks it with `failbit` and returns `false`. |

### [`Scenes/Serializacion/ManifiestoAssets.h`](../../FunshiEngineGL/src/Scenes/Serializacion/ManifiestoAssets.h)

#### `class ManifiestoAssets`

Scene asset manifest: complements the `.db` binaries by saving in a readable JSON (`SceneAssets.json`) the asset paths of each object, relative to the project root. It is regenerated on every save and, when loading, takes precedence over the paths read from the `.db` files.

| Function | Description |
|---|---|
| `static bool guardar(const std::string & rutaArchivo,ListaDE<GameObject * > * objetos)` | Regenerates the manifest with the paths of all objects in the list that contribute at least one, made relative to the assets root and indexed by id; with an empty list it writes an empty manifest. Returns `false` if the file could not be written. |
| `static bool cargar(const std::string & rutaArchivo,ListaDE<GameObject * > * objetos)` | Reads the manifest and, for each entry whose id exists in the list, makes its paths absolute and applies them to the object only where they differ. Returns `true` if it applied at least one path; `false` if there are no objects, or the manifest does not exist or is unreadable. |

### [`Scenes/Serializacion/ManifiestoAssets.cpp`](../../FunshiEngineGL/src/Scenes/Serializacion/ManifiestoAssets.cpp)

#### Free and internal functions

| Function | Description |
|---|---|
| `EntradaAssets recogerDeObjeto(GameObject & objeto)` | Builds the `EntradaAssets` of an object by traversing its components: mesh of the `Model`, the four textures of the `Material`, paths of the `Script` components, faces of the `Skybox`, HTML of the interface, textures of `ImagenUI`, particle profile and texture, and clip and state graph of the animators. |
| `int aplicarCampo(const std::string & persistida,const std::string & vigente,const std::function<void (const std::string &)> & asignar)` | Assigns through `asignar` the persisted path if it is not empty and differs from the current one. Returns 1 if it assigned and 0 otherwise. |
| `int aplicarEnObjeto(GameObject & objeto,const EntradaAssets & entrada)` | Applies a manifest entry (already made absolute) to the object's components, assigning only the fields that change; scripts are matched by order of appearance. Returns the number of paths assigned. |

### [`Scenes/Serializacion/ManifiestoAssetsCore.h`](../../FunshiEngineGL/src/Scenes/Serializacion/ManifiestoAssetsCore.h)

#### `struct EntradaAssets`

Asset paths of a scene object stored by the manifest: mesh, four material textures (diffuse, specular, normal and emission), scripts, six skybox cubemap faces, interface HTML, UI textures, particle profile and texture, and animation clip and graph.

| Function | Description |
|---|---|
| `EntradaAssets()` | Constructs an entry with all paths empty. |

#### `class ManifiestoAssetsCore`

Static, stateless core of the asset manifest, independent of `GameObject`: reads and writes the JSON, makes the paths of an `EntradaAssets` relative and absolute, and decides which path to apply. It is used by `ManifiestoAssets` and the headless tests.

| Function | Description |
|---|---|
| `static bool escribirArchivo(const std::string & ruta,const std::map<int,EntradaAssets> & entradas)` | Writes the JSON manifest with `version`, `formatoEscena` and the `assets` object indexed by id, overwriting the file. Returns `false` if it could not be opened or written. |
| `static bool leerArchivo(const std::string & ruta,std::map<int,EntradaAssets> & entradas)` | Reads the manifest and adds to `entradas` each entry with a numeric id, ignoring non-numeric keys. Returns `false` without throwing if the file does not exist, has no `assets` or the JSON is invalid (in that case it records a diagnostic warning). |
| `static void relativizarEntrada(EntradaAssets & entrada)` | Converts all paths in the entry to paths relative to the assets root with `EditorConfig::relativizarRuta`. |
| `static void absolutizarEntrada(EntradaAssets & entrada)` | Converts all paths of the entry into absolute ones with `EditorConfig::absolutizarRuta`; those that are already absolute are kept. |
| `static std::string resolverRuta(const std::string & persistida,const std::string & actual)` | Returns the persisted path if it is not empty and differs from the current one; otherwise returns the current one. |
| `static bool entradaVacia(const EntradaAssets & entrada)` | Returns `true` if the entry contains no non-empty path. |

### [`Scenes/Serializacion/ManifiestoAssetsCore.cpp`](../../FunshiEngineGL/src/Scenes/Serializacion/ManifiestoAssetsCore.cpp)

#### Free and internal functions

| Function | Description |
|---|---|
| `std::array<std::string *,6> carasCubemap(EntradaAssets & entrada)` | Returns an array of modifiable pointers to the entry's six cubemap faces, in the order +X, -X, +Y, -Y, +Z, -Z. |
| `std::array<const std::string *,6> carasCubemap(const EntradaAssets & entrada)` | Returns an array of constant pointers to the entry's six cubemap faces, in the order +X, -X, +Y, -Y, +Z, -Z. |
| `nlohmann::json entradaAJson(const EntradaAssets & entrada)` | Converts an entry into a JSON object: always includes the `texturas` list and adds only the non-empty fields (mesh, scripts, faces, interface, UI textures, particles and animation). |
| `bool jsonAEntrada(const nlohmann::json & objeto,EntradaAssets & entrada)` | Fills an entry with the correctly typed fields present in the JSON object; accepts the scripts as a `scripts` list or as a `script` string and reads up to four textures. Returns `false` if the value is not an object. |

### [`Scenes/Serializacion/RutasReescritura.h`](../../FunshiEngineGL/src/Scenes/Serializacion/RutasReescritura.h)

#### `class RutasReescritura`

Static maintenance of the asset paths of scene objects: rewrites prefixes when a file or folder is moved or renamed in the explorer, and repairs references to nonexistent files when their base name appears only once under the assets root.

| Function | Description |
|---|---|
| `static int reescribirEnEscena(ListaDE<GameObject * > * objetos,const std::string & anterior,const std::string & reemplazo)` | Rewrites in all the objects of the list the asset paths that fall under `anterior`, replacing that prefix with `reemplazo`. Returns the number of references changed, or 0 if the list or any prefix is empty. |
| `static int sanarRutasInexistentes(ListaDE<GameObject * > * objetos)` | Repairs in all objects the asset paths that do not exist when their base name appears only once under the assets root. Returns the number repaired; does nothing if no assets root is set. |

### [`Scenes/Serializacion/RutasReescritura.cpp`](../../FunshiEngineGL/src/Scenes/Serializacion/RutasReescritura.cpp)

#### `struct (anonymous)::IndiceAssets`

Index of the files that exist under the assets root, grouped by base name, built only once per repair operation and only if there is a broken path.

#### Free and internal functions

| Function | Description |
|---|---|
| `int reescribirPath(const std::string & ruta,const std::string & anterior,const std::string & reemplazo,const std::function<void (const std::string &)> & asignar)` | Replaces the prefix `anterior` with `reemplazo` in the path with `EditorConfig::reemplazarPrefijoRuta` and, if the result changes, assigns it with `asignar`. Returns 1 if it rewrote it and 0 if not. |
| `void construirIndice(IndiceAssets & indice)` | Recursively walks the assets root (skipping permission-denied entries) and registers the path of each regular file under its base name. Marks the index as built even if there is no root or the iteration fails. |
| `int sanarPath(const std::string & ruta,IndiceAssets & indice,const std::function<void (const std::string &)> & asignar)` | If the path does not exist, looks up its base name in the index (building it if needed) and, only when there is exactly one match, assigns it and reports it to `stderr`. Returns 1 if it repaired and 0 if the path exists, there are no matches or there are several. |
| `template<typename Operar> int paraSlotsDe(Component & componente,Operar && operar)` | Applies `operar(ruta, asignar)` to each asset path of the component according to its type (`Material`, `Model`, `Script`, `AudioSource`, `Musica`, `Skybox`, `InterfaceComponent`, `ImagenUI`, `EmisorParticulas`, `Terreno`, `AnimadorTransform`, `Animador2D`, `AnimadorEsqueletico`) and returns the sum of changes. |
| `template<typename Operar> int paraSlotsDeObjeto(GameObject & objeto,Operar && operar)` | Applies `paraSlotsDe` to each component of the object and returns the sum of changes. |
| `template<typename Operar> int paraCadaObjeto(ListaDE<GameObject * > * objetos,Operar && operar)` | Applies `operar` to each non-null object in the scene's list and returns the sum of the results; 0 if the list is null or empty. |
| `int reescribirObjeto(GameObject & objeto,const std::string & anterior,const std::string & reemplazo)` | Rewrites the prefix of all the object's asset paths that fall under `anterior` and returns how many it changed. |
| `int sanarObjeto(GameObject & objeto,IndiceAssets & indice)` | Tries to repair all nonexistent asset paths of the object using the index and returns how many it repaired. |

### [`Scenes/Serializacion/SceneSerializer.h`](../../FunshiEngineGL/src/Scenes/Serializacion/SceneSerializer.h)

#### `struct SnapshotEscena`

Scene saved in memory with the same bytes that `SceneSerializer::save` leaves on disk: `indice` is the text of `BBDDObjetos.txt` (lines separated by `\n`) and `objetos` maps each `ObjectN<id>.db` name to that object's FOB2 binary.

| Function | Description |
|---|---|
| `bool valido() const` | Applies the same rule as `GameScene::validarIndiceSnapshot`: the index is not empty, lists at least one object, and each listed name (without markers or comments) has a non-empty binary. |
| `void clear()` | Empties the index and the binaries. |

#### `class SceneSerializer`

Saves and loads the entity tree of a `SceneRegistry`: writes a preorder text index with one `.db` binary per object and, when loading, rebuilds the objects (the root as `ObjetoEscena` and the rest with a `Model` component bound to the `AssetManager`) through the `EditorController`, publishing failures to `RegistroDiagnosticos`.

| Function | Description |
|---|---|
| `void savePreOrder(Position<GameObject * > * root,std::ostream & archive,const std::string & filename,SnapshotEscena * memoria)` | Saves the object of `root` and its descendants in preorder: writes each object's binary to `filename` (or to `memoria->objetos` if `memoria` is not null) and its name `ObjectN<id>.db` to the index, enclosing the children between `=>` and `<=`. If a child has id 0 it reserves a free id before saving it; if an object's binary fails, it omits that subtree. |
| `void loadPreOrder(std::istream & file,GameObject * parent,const std::string & semiPath,const SnapshotEscena * memoria,bool & cargaCompleta)` | Recursively reads the scene index: for each valid `ObjectN<id>.db` line it creates the object, loads its binary from `semiPath` (or from `memoria->objetos` if `memoria` is not null; a missing binary fails just like a nonexistent file) and inserts it as the root or as a child of `parent`, and processes its `=>`/`<=` block of children. Invalid lines, children with id 0 and load or insertion failures are published as diagnostics and set `cargaCompleta` to `false`. |
| `bool reconstruir(std::istream & indice,const std::string & etiqueta,const std::string & semiPath,const SnapshotEscena * memoria)` | Clears the scene and rebuilds it from the already open index `indice`, in batch loading mode and ensuring the root properties; `etiqueta` names the source in the diagnostics. Returns `true` only if the load was complete; it catches exceptions and publishes them as diagnostics. |
| `SceneSerializer(SceneRegistry * value,EditorController * controller,AssetManager * assetsManager=nullptr,RegistroDiagnosticos * registro=nullptr)` | Constructs the serializer with the scene, the editor controller and, optionally, the `AssetManager` and the diagnostics registry (all non-owning pointers). |
| `void save(const std::string & filename)` | Saves the whole scene: deletes orphan binaries, rewrites `<filename>BBDDObjetos.txt` from scratch with the version header and the preorder traversal from the root. With an empty tree it leaves the index empty and warns about it on `stderr`. |
| `bool load(const std::string & pathTxt,const std::string & semiPath)` | Loads the scene from the index `pathTxt` (opened in binary) and the binaries in `semiPath`: if the index does not exist it creates it empty and clears the scene; if it exists, clears the scene and rebuilds it in batch load mode, guaranteeing the root's properties. Returns `true` only if the load was complete; catches exceptions and publishes them as diagnostics. |
| `void save(SnapshotEscena & destino)` | Saves the scene into `destino` with the same bytes as `save(filename)` (index and one binary per object, without touching the disk) and with the same effect on the live scene: a child with id 0 receives a free id before being written. With an empty tree it leaves the index empty and warns about it on `stderr`. |
| `bool load(const SnapshotEscena & origen)` | Rebuilds the scene from `origen` just like `load(pathTxt, semiPath)` from the files that `save(filename)` would have written. Returns `true` only if the load was complete. |

### [`Scenes/Serializacion/SceneSerializer.cpp`](../../FunshiEngineGL/src/Scenes/Serializacion/SceneSerializer.cpp)

#### Free and internal functions

| Function | Description |
|---|---|
| `void recolectarIdsRecursivo(SceneRegistry * scene,Position<GameObject * > * root,std::unordered_set<int> & ids)` | Adds to `ids` the id of the object of `root` and, recursively, those of all its descendants in the scene's entity tree. |
| `void limpiarBinariosHué limpiarBinariosHuérfanos(SceneRegistry * scene,const std::string & filename)` | Function `limpiarBinariosHuérfanos`: in the binaries `Scene` directory it deletes the `ObjectN<id>.db` files whose id is not in the scene's current tree, always keeping `ObjectN0.db`, and reports each deletion or error to `stderr`. |

### [`Scenes/Serializacion/SceneSerializerCarga.cpp`](../../FunshiEngineGL/src/Scenes/Serializacion/SceneSerializerCarga.cpp)

#### Free and internal functions

| Function | Description |
|---|---|
| `bool idDesdeLinea(const std::string & name,int & id)` | Extracts the id from a name with the strict pattern `ObjectN<entero>.db` (accepts a negative sign). Returns `false` if it does not match the pattern, the id is empty or it does not fit in an `int`. |
| `void saltarBloqueHijos(std::istream & file)` | If the next line is `=>`, consumes the complete children block up to its matching `<=`; otherwise, returns the stream to the previous position. |

### [`Scenes/Serializacion/SceneSerializerDetalle.h`](../../FunshiEngineGL/src/Scenes/Serializacion/SceneSerializerDetalle.h)

#### Free and internal functions

| Function | Description |
|---|---|
| `void recolectarIdsArbol(Position<GameObject * > * root,std::unordered_set<int> & ids)` | Empty function: ignores its parameters and adds no id. |
| `void publicarFalloEscena(RegistroDiagnosticos * diagnosticos,const std::string & codigo,const std::string & mensaje,NivelDiagnostico nivel)` | Records a diagnostic failure of the `Scenes/SceneSerializer` module with the given code, message and level, in the given registry or in the global one if it is `nullptr`. |
| `bool getlineLimpio(std::istream & file,std::string & line)` | Reads a line with `std::getline` and strips the trailing `\r` if present. Returns `false` if it could not be read. |

### [`Scenes/Serializacion/SceneSerializerEscena.cpp`](../../FunshiEngineGL/src/Scenes/Serializacion/SceneSerializerEscena.cpp)

#### `struct SceneSerializer::reconstruir::GuardCargaLote`

Local RAII guard of `SceneSerializer::reconstruir` that puts the `SceneRegistry` in batch loading mode while the scene reconstruction lasts.

| Function | Description |
|---|---|
| `explicit GuardCargaLote(SceneRegistry * r)` | Starts batch loading in the scene registry, if it is not null. |
| `~GuardCargaLote()` | Finishes the batch load in the scene registry, if it is not null. |

#### Free and internal functions

| Function | Description |
|---|---|
| `void publicarExcepcionEscena(RegistroDiagnosticos * diagnosticos,const std::string & pathTxt,const std::exception & excepcion)` | Records as a diagnostic error of the `Scenes/SceneSerializer` module an exception that occurred while loading the scene `pathTxt`, with key `scene-load:<ruta>`, in the given registry or in the global one. |
