# API Reference — GUIManager

[Español](GUIManager.md) · **English** · [Português](GUIManager.pt.md) · [Русский](GUIManager.ru.md) · [Deutsch](GUIManager.de.md) · [日本語](GUIManager.ja.md)

Central composition of the editor interface. `GUIManager` creates and owns all GUI windows and services, connects them to each other and to the editor event bus, binds them to the active scene's resources and persists the visibility of the registered windows.

Each file of `FunshiEngineGL/src/` is listed with its classes, structs, unions and enums; under each type, a table lists all of its member functions. Functions that do not belong to a type (free, namespace-level or file-internal) are listed at the end of each file.

## [`GUIManager/FirmaClaves.h`](../../FunshiEngineGL/src/GUIManager/FirmaClaves.h)

### `class FirmaClaves`

Sequence of keys with which a state map (the menu's window map) was last built. If a frame's sequence is the same as the stored one, the map already has those keys and updating its values is enough; otherwise it has to be rebuilt. The new sequence is stored reusing the strings.

| Function | Description |
|---|---|
| `void comenzar() noexcept` | Starts walking the frame's sequence. |
| `bool agregar(const std::string & clave)` | Adds the next key and returns `true` if the sequence is still equal to the stored one up to and including that key; from the first difference on it stores the new keys and returns `false`. |
| `bool terminar()` | Returns `true` if the whole sequence equals the stored one and keeps the frame's sequence stored. |
| `void olvidar() noexcept` | Forgets the stored sequence: the next one is never equal. |

## [`GUIManager/GUIManager.h`](../../FunshiEngineGL/src/GUIManager/GUIManager.h)

### `class GUIManager`

Owner and access point of the editor panels (start menu, file explorer, hierarchy, inspector, menu bar, dock, console, text editor, scenes, mod panels, effects workshop, and the animations, sprites and effects workspaces), of the `EditorEventBus`, and of the clipboard and drop services. Binds and unbinds the panels to the scene, keeps the active workspace, and maintains a registry of windows whose visibility is persisted and toggled by name.

| Function | Description |
|---|---|
| `std::vector<GeneralUserInterface * > ventanasPersistentes() const` | Returns the registered windows, whose visibility is persisted; the object inspector is not registered and is left out. |
| `GUIManager(GLFWwindow * window)` | Creates the editor windows and services: empty file explorer with clipboard and drop receiver on `window`, icons and their catalog, status bar, console, text editor, scenes panel, workspaces and interface state. Connects them to each other and to the editor bus, registers the persistent windows, and subscribes to the events for opening in editors and for changing the active camera. |
| `~GUIManager()` | Unbinds the scene, cancels the subscriptions to the editor bus and removes the clipboard and the drop receiver from the file browser before releasing the panels. |
| `void bindScene(SceneRegistry * scene,EditorController * editor,EventBus * events,std::function<DimensionProyecto ()> dimensionProvider={})` | Binds the hierarchy, the status bar, the inspector and the animations and effects workspaces to the given scene registry, editor controller and event bus; it also passes the audio engine to the inspector and, if received, the project dimension provider. |
| `void unbindScene()` | Clears the references to the scene, the editor, the audio engine and the material preview, and unbinds the hierarchy, the status bar, the inspector, the workspaces and the menu bar callbacks from them. Must be called before destroying the scene. |
| `EditorEventBus * getEditorEventBus()` | Returns the editor's internal event bus owned by the manager. |
| `MenuGUI * getMenuGUI()` | Returns the engine's start menu facade. |
| `TreeFilesInterface * getTreeFilesGUI()` | Returns the tree panel of the file explorer. |
| `SettingsObjectInterface * getSettingGUI(GameObject * gameObject)` | Returns the object inspector. With `nullptr` it hides it; with an object it assigns it the editor controller, changes the inspected object if it differs from the current one and makes it visible. |
| `void removeSettingsGUI()` | Hides the object inspector. |
| `SceneMenuBarInterface * getMenuBarGUI()` | Returns the scene's menu bar. |
| `SceneMenuBarInterface * getMenuBarGUI(bool * targetBool)` | Assigns `targetBool` as the menu bar's activation flag and returns the bar. |
| `SceneSelectedInterface * getSelecteableGUI()` | Returns the scene hierarchy panel. |
| `ContentFolderInterface * getContentFolderGUI()` | Returns the file browser's folder content panel. |
| `DockSpaceInterface * getDockSpaceGUI()` | Returns the dock panel that organizes the editor windows. |
| `IconosGUI * getIconosGUI()` | Returns the GUI icon manager. |
| `StatusBarInterface * getStatusBarGUI()` | Returns the editor's status bar. |
| `TerminalInterface * getTerminalGUI()` | Returns the console window. |
| `EditorTextoInterface * getEditorTextoGUI()` | Returns the text editor window. |
| `PanelesModsInterface * getPanelesModsGUI()` | Returns the container of the panels contributed by the loaded mods. |
| `AnimacionesParticulasInterface * getAnimacionesParticulasGUI()` | Returns the animations and particles workshop window. |
| `PanelEscenas * getPanelEscenasGUI()` | Returns the project's scenes panel. |
| `EditorAnimaciones * getEditorAnimacionesGUI()` | Returns the animations workspace. |
| `EditorEfectos * getEditorEfectosGUI()` | Returns the effects workspace. |
| `EditorSprites * getEditorSpritesGUI()` | Returns the sprites workspace. |
| `EspacioTrabajoEditor espacioActivo() const` | Returns the editor workspace that is active. |
| `void setEspacioActivo(EspacioTrabajoEditor espacio)` | Changes the active workspace. When leaving the scene workspace it captures the state of the dock tabs and when returning to it requests restoring it; it also updates the menu bar. Does nothing if the workspace does not change. |
| `void setTextureManager(TextureManager * manager)` | Assigns the texture manager to the sprite and effects workspaces. |
| `IEstadoInterfaz * getEstadoInterfaz()` | Returns the ImGui keyboard and mouse capture state that the input module queries. |
| `SidebarOrbitaGUI * getSidebarOrbitaGUI()` | Returns the sidebar that shows the camera's orbit radius. |
| `void setAudioEngine(AudioEngine * motor)` | Stores the scene's audio engine and passes it to the inspector for the audio components. |
| `void setPreviewMaterial(IPreviewMaterial * preview)` | Stores the scene's material preview service, which may be `nullptr`, and passes it to the inspector. |
| `void registrarVentana(GeneralUserInterface * ventana)` | Adds the window to the central registry if it is not `nullptr` and was not already registered; its visibility becomes persisted and can be toggled by name. |
| `void configurarProyecto(const std::string & nombreProyecto)` | Prepares the GUI for the `nombreProyecto` project: returns to the scene workspace, closes the text editor's files, sets the console's directory and configures the project's `src` folder in the file browser and in the animations, effects and sprites workspaces. |
| `void setDimensionProyecto(DimensionProyecto dimension)` | Stores the project dimension (2D or 3D) and propagates it to the animation workspace. |
| `void restaurarEstadosVentanas(const std::map<std::string,bool> & estados)` | Applies to each registered window the visibility saved under its name; the text editor stays hidden if it has no entry. Also restores the state of the mod panels present in the map. |
| `std::map<std::string,bool> obtenerEstadosVentanas() const` | Returns a map with the current visibility of each registered window and of each mod panel, indexed by window name. |
| `void setEstadoVentana(const std::string & nombre,bool abierta)` | Changes the visibility of the window registered with that name; if it is the text editor and it is being opened, requests focus for it. If no registered panel matches, it applies the state to the mod panel with that name. |
| `void sincronizarVentanasMenu(bool ventanaCamarasAbierta=false)` | Updates the Windows menu checkboxes with the current visibility of the windows, including the cameras window according to `ventanaCamarasAbierta`, and the list of mod panels. If the window keys are the same as in the previous frame, it only changes the values of the menu's map; if they changed, it rebuilds it. The mod panel list is replaced only when it changes. Called once per frame. |
