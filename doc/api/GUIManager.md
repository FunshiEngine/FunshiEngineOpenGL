# Referencia de API — GUIManager

**Español** · [English](GUIManager.en.md) · [Português](GUIManager.pt.md) · [Русский](GUIManager.ru.md) · [Deutsch](GUIManager.de.md) · [日本語](GUIManager.ja.md)

Composición central de la interfaz del editor. `GUIManager` crea y posee todas las ventanas y servicios de GUI, los conecta entre sí y con el bus de eventos del editor, los vincula a los recursos de la escena activa y persiste la visibilidad de las ventanas registradas.

Cada archivo de `FunshiEngineGL/src/` aparece con sus clases, structs, uniones y enums; debajo de cada tipo, una tabla con todas sus funciones miembro. Las funciones que no pertenecen a un tipo (libres, de un namespace o internas del archivo) se listan al final de cada archivo.

## [`GUIManager/FirmaClaves.h`](../../FunshiEngineGL/src/GUIManager/FirmaClaves.h)

### `class FirmaClaves`

Secuencia de claves con la que se armó por última vez un mapa de estados (el de las ventanas del menú). Si la secuencia de un frame es la misma que la guardada, el mapa ya tiene esas claves y alcanza con actualizar sus valores; si no, hay que rearmarlo. La secuencia nueva queda guardada reutilizando las cadenas.

| Función | Descripción |
|---|---|
| `void comenzar() noexcept` | Empieza a recorrer la secuencia del frame. |
| `bool agregar(const std::string & clave)` | Agrega la clave siguiente y devuelve `true` si la secuencia sigue igual a la guardada hasta esa clave inclusive; desde la primera diferencia guarda las claves nuevas y devuelve `false`. |
| `bool terminar()` | Devuelve `true` si la secuencia completa es igual a la guardada y deja guardada la del frame. |
| `void olvidar() noexcept` | Olvida la secuencia guardada: la próxima nunca es igual. |

## [`GUIManager/GUIManager.h`](../../FunshiEngineGL/src/GUIManager/GUIManager.h)

### `class GUIManager`

Dueño y punto de acceso de los paneles del editor (menú de inicio, explorador de archivos, jerarquía, inspector, barra de menú, dock, consola, editor de texto, escenas, paneles de mods, taller de efectos y espacios de trabajo de animaciones, sprites y efectos), del `EditorEventBus` y de los servicios de portapapeles y drop. Vincula y desvincula los paneles con la escena, mantiene el espacio de trabajo activo y un registro de ventanas cuya visibilidad se persiste y se alterna por nombre.

| Función | Descripción |
|---|---|
| `std::vector<GeneralUserInterface * > ventanasPersistentes() const` | Devuelve las ventanas registradas, cuya visibilidad se persiste; el inspector de objetos no se registra y queda fuera. |
| `GUIManager(GLFWwindow * window)` | Crea las ventanas y servicios del editor: explorador de archivos vacío con portapapeles y receptor de drop sobre `window`, iconos y su catálogo, barra de estado, consola, editor de texto, panel de escenas, espacios de trabajo y estado de interfaz. Los conecta entre sí y al bus del editor, registra las ventanas persistentes y se suscribe a los eventos de apertura en editores y de cambio de cámara activa. |
| `~GUIManager()` | Desvincula la escena, cancela las suscripciones al bus del editor y quita el portapapeles y el receptor de drop del explorador antes de liberar los paneles. |
| `void bindScene(SceneRegistry * scene,EditorController * editor,EventBus * events,std::function<DimensionProyecto ()> dimensionProvider={})` | Vincula la jerarquía, la barra de estado, el inspector y los espacios de animaciones y efectos con el registro de escena, el controlador del editor y el bus de eventos dados; también pasa al inspector el motor de audio y, si se recibe, el proveedor de dimensión del proyecto. |
| `void unbindScene()` | Anula las referencias a la escena, el editor, el motor de audio y la vista previa de material, y desvincula de ellos a la jerarquía, la barra de estado, el inspector, los espacios de trabajo y los callbacks de la barra de menú. Debe llamarse antes de destruir la escena. |
| `EditorEventBus * getEditorEventBus()` | Devuelve el bus de eventos interno del editor que posee el gestor. |
| `MenuGUI * getMenuGUI()` | Devuelve la fachada del menú de inicio del motor. |
| `TreeFilesInterface * getTreeFilesGUI()` | Devuelve el panel de árbol del explorador de archivos. |
| `SettingsObjectInterface * getSettingGUI(GameObject * gameObject)` | Devuelve el inspector de objetos. Con `nullptr` lo oculta; con un objeto le asigna el controlador del editor, cambia el objeto inspeccionado si es distinto del actual y lo hace visible. |
| `void removeSettingsGUI()` | Oculta el inspector de objetos. |
| `SceneMenuBarInterface * getMenuBarGUI()` | Devuelve la barra de menú de la escena. |
| `SceneMenuBarInterface * getMenuBarGUI(bool * targetBool)` | Asigna `targetBool` como indicador de activación de la barra de menú y devuelve la barra. |
| `SceneSelectedInterface * getSelecteableGUI()` | Devuelve el panel de jerarquía de la escena. |
| `ContentFolderInterface * getContentFolderGUI()` | Devuelve el panel de contenido de carpeta del explorador de archivos. |
| `DockSpaceInterface * getDockSpaceGUI()` | Devuelve el panel de dock que organiza las ventanas del editor. |
| `IconosGUI * getIconosGUI()` | Devuelve el gestor de iconos de la GUI. |
| `StatusBarInterface * getStatusBarGUI()` | Devuelve la barra de estado del editor. |
| `TerminalInterface * getTerminalGUI()` | Devuelve la ventana de consola. |
| `EditorTextoInterface * getEditorTextoGUI()` | Devuelve la ventana del editor de texto. |
| `PanelesModsInterface * getPanelesModsGUI()` | Devuelve el contenedor de los paneles aportados por los mods cargados. |
| `AnimacionesParticulasInterface * getAnimacionesParticulasGUI()` | Devuelve la ventana del taller de animaciones y partículas. |
| `PanelEscenas * getPanelEscenasGUI()` | Devuelve el panel de escenas del proyecto. |
| `EditorAnimaciones * getEditorAnimacionesGUI()` | Devuelve el espacio de trabajo de animaciones. |
| `EditorEfectos * getEditorEfectosGUI()` | Devuelve el espacio de trabajo de efectos. |
| `EditorSprites * getEditorSpritesGUI()` | Devuelve el espacio de trabajo de sprites. |
| `EspacioTrabajoEditor espacioActivo() const` | Devuelve el espacio de trabajo del editor que está activo. |
| `void setEspacioActivo(EspacioTrabajoEditor espacio)` | Cambia el espacio de trabajo activo. Al salir del espacio de escena captura el estado de las pestañas del dock y al volver a él solicita restaurarlo; también actualiza la barra de menú. No hace nada si el espacio no cambia. |
| `void setTextureManager(TextureManager * manager)` | Asigna el gestor de texturas a los espacios de trabajo de sprites y efectos. |
| `IEstadoInterfaz * getEstadoInterfaz()` | Devuelve el estado de captura de teclado y ratón de ImGui que consulta el módulo de entrada. |
| `SidebarOrbitaGUI * getSidebarOrbitaGUI()` | Devuelve la barra lateral que muestra el radio de órbita de la cámara. |
| `void setAudioEngine(AudioEngine * motor)` | Guarda el motor de audio de la escena y se lo pasa al inspector para los componentes de audio. |
| `void setPreviewMaterial(IPreviewMaterial * preview)` | Guarda el servicio de vista previa de materiales de la escena, que puede ser `nullptr`, y se lo pasa al inspector. |
| `void registrarVentana(GeneralUserInterface * ventana)` | Agrega la ventana al registro central si no es `nullptr` y no estaba registrada; su visibilidad pasa a persistirse y puede alternarse por nombre. |
| `void configurarProyecto(const std::string & nombreProyecto)` | Prepara la GUI para el proyecto `nombreProyecto`: vuelve al espacio de escena, cierra los archivos del editor de texto, fija el directorio de la consola y configura la carpeta `src` del proyecto en el explorador de archivos y en los espacios de animaciones, efectos y sprites. |
| `void setDimensionProyecto(DimensionProyecto dimension)` | Guarda la dimensión del proyecto (2D o 3D) y la propaga al espacio de trabajo de animaciones. |
| `void restaurarEstadosVentanas(const std::map<std::string,bool> & estados)` | Aplica a cada ventana registrada la visibilidad guardada con su nombre; el editor de texto queda oculto si no tiene entrada. También restaura el estado de los paneles de mods presentes en el mapa. |
| `std::map<std::string,bool> obtenerEstadosVentanas() const` | Devuelve un mapa con la visibilidad actual de cada ventana registrada y de cada panel de mod, indexado por nombre de ventana. |
| `void setEstadoVentana(const std::string & nombre,bool abierta)` | Cambia la visibilidad de la ventana registrada con ese nombre; si es el editor de texto y se abre, le solicita el foco. Si ningún panel registrado coincide, aplica el estado al panel de mod con ese nombre. |
| `void sincronizarVentanasMenu(bool ventanaCamarasAbierta=false)` | Actualiza las casillas del menú Ventanas con la visibilidad actual de las ventanas, incluida la de cámaras según `ventanaCamarasAbierta`, y la lista de paneles de mods. Si las claves de las ventanas son las mismas que en el frame anterior, cambia solo los valores del mapa del menú; si cambiaron, lo rearma. La lista de paneles de mods se reemplaza solo cuando cambia. Se llama una vez por frame. |
