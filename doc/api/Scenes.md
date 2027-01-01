# Referencia de API — Scenes

**Español** · [English](Scenes.en.md) · [Português](Scenes.pt.md) · [Русский](Scenes.ru.md) · [Deutsch](Scenes.de.md) · [日本語](Scenes.ja.md)

Escena de juego y edición del motor. `GameScene` posee el registro de objetos, la física, los assets, los shaders, el renderer, el audio, la entrada de scripts y las partículas, avanza la simulación en modo play, gestiona los cambios de escena y los objetos persistentes, guarda y restaura el estado previo a simular y dibuja la escena y las ventanas del editor; `VigilanteEscenaExterna` detecta cambios en disco hechos por otros procesos.

Cada archivo de `FunshiEngineGL/src/` aparece con sus clases, structs, uniones y enums; debajo de cada tipo, una tabla con todas sus funciones miembro. Las funciones que no pertenecen a un tipo (libres, de un namespace o internas del archivo) se listan al final de cada archivo.

## Archivos de la raíz de `Scenes/`

### [`Scenes/GameScene.h`](../../FunshiEngineGL/src/Scenes/GameScene.h)

#### `class GameScene`

Escena del motor usada por el editor y por el juego exportado (sin `GUIManager`). Posee el `SceneRegistry`, la física, los gestores de assets, texturas, materiales y shaders, el `SceneRenderer`, el `EditorController`, la serialización, el audio, la entrada de scripts, las partículas, las cámaras y la interfaz de juego; avanza la simulación en `update`, dibuja cada frame en `gameScene` y en el editor muestra el panel de escena, el gizmo y las ventanas auxiliares.

| Función | Descripción |
|---|---|
| `void asegurarGrilla()` | En proyectos donde corresponde sembrar la grilla (3D), crea bajo la raíz un objeto simple llamado `Grilla` con un `Transform` en y = -0.5 y un componente `Grid` si la escena no tiene ya un objeto con ese nombre. |
| `void configurarResolverObjetosScripts()` | Instala en `ReflejoScripts` el resolvedor de objetos por nombre y el de componentes, que resuelve `InterfaceComponent` y `Canvas` de un objeto por nombre y obtiene el nombre del objeto dueño de un componente. |
| `void configurarResolverObjetosEditor()` | Instala los mismos resolvedores de objetos y componentes que en play para usarlos en el editor (serialización y arrastre de objetos a campos de scripts). |
| `void sincronizarAudioPlay(bool entrarEnPlay,bool conservarMusica=false)` | Inyecta el motor de audio en los `AudioSource` y `Musica` de la escena; al entrar en play reproduce los de reproducción automática (sin cortar la misma lista de música si `conservarMusica`) y al salir los detiene, deteniendo además toda la música y restableciendo volúmenes salvo que se conserve la música. |
| `void recargarEscenaDesdeDisco()` | Vuelve a cargar la escena actual desde disco liberando antes los objetos, mallas y texturas sin uso, y restaura la selección y los nodos abiertos del árbol; no hace nada si el archivo de la escena no existe. Informa la recarga en la barra de estado. |
| `void limpiarDirtyEscena()` | Quita la marca de modificado de la raíz y de todos los objetos de la escena. |
| `bool guardarSnapshotSimulacion()` | Guarda la escena en memoria (índice y un binario FOB2 por objeto, con los mismos bytes que el guardado en disco y reasignando los ids 0 de la escena viva) para restaurarla al detener o reiniciar la simulación o al volver a la escena de inicio, y recuerda la cámara activa. Valida el snapshot una vez al guardarlo. Devuelve `false` si no pudo crear un snapshot válido. |
| `bool snapshotSimulacionDisponible() const` | Indica si hay en memoria un snapshot de simulación válido. |
| `bool restaurarSnapshotSimulacion()` | Valida el snapshot con `snapshotSimulacionDisponible` y lo restaura con `restaurarSnapshotSimulacionValidado`. Devuelve `false` si no hay snapshot válido. |
| `bool restaurarSnapshotSimulacionValidado()` | Carga la escena desde el snapshot de simulación sin volver a validarlo, limpiando la interfaz de juego, las herramientas de canvas y las cachés del renderer, prepara la escena con la cámara activa guardada y conserva la selección y los nodos abiertos del árbol. La usa el reset, que valida el snapshot antes de detener los scripts. Devuelve `false` si no hay serializador. |
| `void eliminarSnapshotSimulacion()` | Libera el snapshot de simulación en memoria, si existe. |
| `void conectarEscenasScript()` | Configura qué escenas están disponibles y publica a los scripts los servicios de escenas (solicitar cambio por nombre o índice, recargar, consultar la actual, llevar o mantener objetos entre escenas); también permite que el servidor de red pida cambios de escena. |
| `void inicializarSimulacionEscena(bool porCambioEscena)` | Prepara la simulación al entrar en play o tras un cambio de escena: en un inicio de play guarda la marca de deshacer y el estado de cambios, inicia el catálogo de escenas y crea el snapshot (solo en el editor); luego sincroniza los cuerpos rígidos con sus objetos, arranca el audio, inyecta los servicios de scripts y encola la carga de scripts. Los cuerpos salen de la vista de `RigidBody` del registro. |
| `void ejecutarInicioScriptsEscena()` | Llama a `iniciarSiNecesario` en cada script de los objetos activos, resolviendo cada objeto por handle para tolerar altas y bajas durante el recorrido. Los objetos salen de la vista de `Script` del registro; sus handles se copian antes de llamar a los scripts. |
| `void sincronizarScriptsActivosEscena()` | Llama a `sincronizarEstadoActivo` en cada script de todos los objetos (activos o no) para emitir `onEnable` y `onDisable` según su estado, resolviendo cada objeto por handle. Los objetos salen de la vista de `Script` del registro; sus handles se copian antes de llamar a los scripts. |
| `void aplicarCambioEscenaPendiente()` | Aplica el cambio de escena pedido por un script: avisa la descarga, extrae los subárboles persistentes o a llevar, detiene los scripts de la escena saliente, carga la destino (desde el snapshot si es la inicial), elimina duplicados de persistentes únicos, restaura los subárboles transferidos e inicia la nueva escena con sus scripts. |
| `void avisarEscenaCargadaSiCorresponde()` | Si está marcado el aviso de carga y no queda nada por compilar, emite a los scripts el aviso y el evento de escena cargada y libera los mensajes de red retenidos durante la carga. |
| `bool cargarEscenaJuego(const CatalogoEscenasJuego::Escena & escena)` | Carga una escena del catálogo desde sus archivos y su manifiesto de assets, la prepara con su cámara activa y libera mallas y texturas sin uso. Devuelve `false` si no hay serializador o el archivo de la escena no existe. |
| `void prepararEscenaCargadaJuego(int camaraActivaId,bool preservarEstado=false)` | Registra los cuerpos rígidos de la escena cargada, quita los inspectores, vuelve a vincular el árbol de objetos (conservando su estado si `preservarEstado`) sin selección, reinicia la caché y el contador de cámaras y activa la cámara con el id dado. |
| `bool llevarObjetoAEscena(GameObject * objeto)` | Marca el objeto para trasladarlo a la próxima escena. Devuelve `false` fuera de play, si es la raíz o si no pertenece a la escena. |
| `bool mantenerObjetoEntreEscenas(GameObject * objeto,bool mantener)` | Agrega o quita el objeto de la lista de persistentes entre escenas; al quitarlo también lo saca de los persistentes únicos. Devuelve `false` fuera de play, si es la raíz o si no pertenece a la escena. |
| `bool mantenerObjetoUnicoEntreEscenas(GameObject * objeto,const std::string & clave,bool reemplazarCopiasPorNombre=false)` | Registra el objeto como persistente único con la clave dada. Si ya hay otro objeto vivo con esa clave, desactiva este, pide su destrucción y devuelve `false`; también devuelve `false` fuera de play, con clave vacía o si el objeto no es válido. |
| `bool esObjetoPersistente(const GameObject * objeto) const` | Indica si el objeto está marcado como persistente entre escenas durante play: alguna marca guarda esa dirección y su handle sigue resolviendo a ella. No desreferencia el puntero recibido. |
| `void pintarPanelSceneView()` | Dibuja la ventana del panel de escena del editor con la barra de controles, la textura del render (o el marco del simulador de teléfono) y el overlay de estadísticas, y guarda su rectángulo y si el mouse está encima. No dibuja nada en modo juego o con la GUI oculta. |
| `void pintarViewportsGUI()` | Dibuja una ventana por cada vista previa de cámara con su textura invertida verticalmente y acepta soltar archivos sobre ella para crear el objeto correspondiente. |
| `void pintarInterfacesJuego()` | Dibuja el marco del simulador de teléfono en play cuando está activo y el HUD web de la interfaz de juego, que recibe entrada si ImGui no captura el mouse. |
| `void actualizarInterfazNativa()` | Actualiza el estado de los widgets de la interfaz nativa con la cámara activa y la entrada de scripts, antes de que corran los scripts del frame. |
| `void pintarInterfazNativa()` | Dibuja la interfaz nativa (canvas de pantalla) de la escena. |
| `VistaEscena vistaEscenaEditor(bool usarPanelSceneView) const` | Devuelve la vista de escena del editor: el rectángulo del panel de escena y si el mouse está encima, o la ventana completa y si ImGui no captura el mouse. |
| `PantallaCanvasEditor pantallaCanvasEditor() const` | Devuelve la pantalla fija del simulador de teléfono (posición, escala y resolución) cuando está activo en el editor, o una pantalla no fija en otro caso. |
| `bool interfazNativaHabilitada() const` | Indica si la interfaz nativa está habilitada: en el juego exportado o en modo juego. |
| `void pintarVistaInterfaz()` | Dibuja la ventana de vista previa de interfaz del editor para el objeto seleccionado. |
| `void pintarMenuContextualViewport()` | Dibuja el menú contextual del viewport con las acciones de crear un objeto simple y agregar una cámara. |
| `void encolarScriptsIniciales()` | Encola en el compilador de scripts los scripts de la escena al iniciar la simulación. |
| `void procesarColaCompilacion()` | Avanza la cola de compilación y carga de scripts de la escena. |
| `void limpiarColaCompilacion()` | Vacía la cola de compilación de scripts de la escena. |
| `GameScene(GUIManager * managerGUI,Rendering::Backend::IRenderBackend & backend)` | Construye la escena con todos sus subsistemas sobre el backend dado; con `GUIManager` además crea el gizmo, la vista previa de materiales y el rastreador de cambios y vincula la GUI del editor. Asegura la grilla e instala los resolvedores de scripts. |
| `~GameScene()` | Desvincula la GUI y el compilador, quita los resolvedores de scripts, borra el snapshot, libera los recursos del renderer y la interfaz de juego y vacía la escena. |
| `ListaDE<GameObject * > * getGameObjectsScene()` | Refresca la vista de objetos del registro y devuelve la lista de `GameObject` de la escena. |
| `void saveScene(const std::string & filename)` | Guarda la escena con el prefijo dado, limpia las marcas de modificado, regenera el manifiesto de assets `SceneAssets.json` y registra el guardado en el rastreador de cambios. |
| `bool isStart()` | Indica si la simulación está en curso (modo play). |
| `void setStart(bool activo)` | Fija si la simulación está en curso; lo decide la máquina de estados al inicio de cada frame. |
| `void setModoJuego(bool juego)` | Fija si la escena está en modo juego (sin GUI del editor) o en depuración. |
| `void solicitarResetSimulacion()` | Pide restaurar la simulación a su estado inicial en el próximo `update` si está en curso. |
| `void cerrarSimulacionAntesDeGuardar()` | Termina la simulación antes de guardar: si estaba corriendo ejecuta un `update` de detención que restaura el estado previo; si no, solo borra el snapshot. |
| `void limpiarRuntimeSimulacion(bool finPartida=true)` | Detiene los scripts (`detener`), vacía la cola de compilación, detiene el audio y desconecta los servicios de scripts; con `finPartida` además espera los guardados, cancela las tareas, borra los persistentes, desconecta la red y limpia los datos de partida y los oyentes de eventos. |
| `bool isSimulacionPausada() const` | Indica si la simulación está en pausa. |
| `void setSimulacionPausada(bool pausada)` | Pausa o reanuda la simulación sin salir de play. |
| `void loadScene(const std::string & pathTxt,const std::string & semiPath)` | Carga la escena desde el índice y el directorio de binarios: deduce el directorio `Memory` del proyecto, aplica el manifiesto de assets, registra los cuerpos rígidos, en el editor asegura la grilla y repara rutas inexistentes (guardando si hubo), libera recursos sin uso y registra la carga en el rastreador de cambios. |
| `bool tieneCambiosSinGuardar() const` | Indica si el rastreador de cambios marca la escena con cambios sin guardar. |
| `void limpiarDeshacer()` | Vacía el historial de deshacer del editor y reinicia el tamaño registrado en el rastreador de cambios. |
| `static bool validarIndiceSnapshot(const std::string & indicePath,const std::string & directorioScene)` | Valida un índice de snapshot: el archivo no vacío debe listar al menos un objeto y cada nombre listado (sin marcadores ni comentarios) debe ser un archivo no vacío en `directorioScene`. |
| `void fijarFuenteEscenas(std::function<CatalogoEscenasJuego::Catalogo ()> fuente)` | Fija la función que provee el catálogo de escenas del juego al entrar en play. |
| `bool solicitarCambioEscena(const std::string & nombreOId)` | Pide cambiar a la escena con ese nombre o id; el cambio se aplica al final del `update`. Devuelve `false` fuera de play o si la escena no está disponible. |
| `const std::string & escenaJuegoActual() const` | Devuelve el id de la escena del juego actual. |
| `void configurarProyecto(const std::string & nombreProyecto)` | Configura el proyecto activo: fija su nombre, crea su directorio `Memory`, carga las acciones de entrada y la configuración de rendimiento desde allí y asocia la ventana de Git al proyecto. |
| `AudioEngine * getAudioEngine() const` | Devuelve el motor de audio de la escena. |
| `void GUI()` | Dibuja la GUI del editor: árbol de objetos, inspector, panel de escena, vistas previas, ventanas auxiliares, barra de estado, panel de escenas, barra de menú, terminal, editor de texto y taller de efectos, con transparencia según la visibilidad del editor. No hace nada sin `GUIManager`. |
| `void pintarVentanaCamaras()` | Dibuja la ventana de cámaras con la lista de cámaras de la escena para elegir la activa, activar su vista previa o eliminarlas, y un botón para crear una cámara en la vista activa. |
| `void pintarVentanaAccionesJuego()` | Dibuja la ventana de edición de las acciones de entrada del juego. |
| `void pintarVentanaRendimiento()` | Dibuja la ventana de interruptores de rendimiento, que guarda en el archivo del proyecto. |
| `void pintarVentanaGit()` | Dibuja la ventana de control de versiones, bloqueada mientras corre la simulación. |
| `void solicitarMenuContextualViewport(float x,float y)` | Pide abrir el menú contextual del viewport en la posición dada; se ignora en modo juego. |
| `void update(float deltaTime)` | Avanza un frame: música, rastreo de cambios externos, interfaz nativa y partículas; gestiona el reinicio y las transiciones de entrada y salida de play (restaurando el snapshot); y en play sin pausa ni gizmo activo avanza la física, notifica contactos y colisiones, procesa tareas, actualiza los objetos y aplica altas, bajas y cambios de escena pedidos por scripts. Antes de emitir las partículas calcula los transforms globales en preorden con `SceneRegistry::actualizarTransformsGlobales`. |
| `void emitirParticulas(float deltaTime)` | Hace emitir a cada `EmisorParticulas` activo desde su posición y rotación global, reduciendo la emisión por distancia a la cámara del último cuadro si está configurado. No hace nada con `deltaTime` no positivo. Recorre la vista de `EmisorParticulas` del registro. |
| `void registrarTeclaScript(int key,int action)` | Registra un evento de teclado en la entrada de scripts y en la interfaz de juego. |
| `void registrarMouseScript(double x,double y)` | Registra el movimiento del mouse en la entrada de scripts. |
| `void registrarBotonMouseScript(int button,int action)` | Registra un evento de botón del mouse en la entrada de scripts. |
| `void registrarGamepadScript(const unsigned char * botones,int numBotones,const float * ejes,int numEjes)` | Actualiza el estado de botones y ejes del gamepad en la entrada de scripts. |
| `void descartarDeltaMouseScript()` | Descarta el desplazamiento acumulado del mouse en la entrada de scripts. |
| `InputScripts & getInputScripts()` | Devuelve la entrada de scripts de la escena. |
| `const InputScripts & getInputScripts() const` | Devuelve la entrada de scripts de la escena como referencia constante. |
| `bool cargarAccionesJuego(const std::string & rutaArchivo,bool esBase=true)` | Carga acciones de entrada desde el archivo, como base o como perfil del jugador. Devuelve `true` si tuvo éxito. |
| `bool guardarAccionesJuego() const` | Guarda el perfil de acciones de entrada. Devuelve `true` si tuvo éxito. |
| `bool cursorBloqueadoPorScripts() const` | Indica si los scripts bloquearon el cursor. |
| `bool ratonSobreInterfazNativa() const` | Indica si el mouse está sobre un widget de la interfaz nativa. |
| `bool resolverCentroWidgetCanvas(const std::string & nombreWidget,float & outX,float & outY)` | Busca por nombre un widget visible en los canvas de pantalla, empezando por el último, y escribe su centro en coordenadas de ventana (considerando el simulador de teléfono). Devuelve `false` si no lo encuentra. |
| `void actualizarCanvas3D(const EntradaUI & entrada,Vec2UI raton,float anchoVista,float altoVista,bool capturado)` | Actualiza la interacción de los canvas 3D con la entrada de UI, la posición del mouse y el tamaño de la vista, usando la cámara activa. |
| `void gameScene()` | Dibuja el frame: recoge las luces, arma el `FrameContext`, decide el destino (panel, pantalla completa o transición entre ambos), actualiza el oyente de audio, renderiza la escena, procesa las herramientas de tilemap, terreno y canvas, la selección, la GUI, el arrastre de archivos, las interfaces de juego, la pantalla de carga y el gizmo. Antes de recoger las luces calcula los transforms globales en preorden con `SceneRegistry::actualizarTransformsGlobales`. |
| `void setGizmoOperation(OperacionGizmo operation)` | Fija la operación del gizmo (trasladar, rotar o escalar). |
| `void setProveedorAtajos(std::function<const MapaAtajosEditor * ()> proveedor)` | Fija la función que provee el mapa de atajos del editor al gizmo. |
| `OperacionGizmo getGizmoOperation() const` | Devuelve la operación del gizmo, o `Trasladar` si no hay gizmo. |
| `bool isGizmoGlobal() const` | Indica si el gizmo opera en coordenadas globales. |
| `void setGizmoGlobal(bool global)` | Fija si el gizmo opera en coordenadas globales o locales. |
| `bool isGizmoCapturingInput() const` | Indica si el gizmo está capturando la entrada. |
| `bool gizmoInUse() const` | Indica si el gizmo se está manipulando. |
| `void alternarGuiaEje(int eje)` | Alterna la guía del eje dado sobre el objeto seleccionado; sin selección la quita. |
| `int getGuiaEje() const` | Devuelve el eje de la guía activa, o -1 si no hay. |
| `bool hayGuiaEje() const` | Indica si hay una guía de eje activa. |
| `void clearGuiaEje()` | Quita la guía de eje activa. |
| `void mostrarMensaje(const std::string & mensaje)` | Muestra un mensaje en la barra de estado del editor; no hace nada sin `GUIManager`. |
| `GameObject * pickObject(float mouseX,float mouseY)` | Devuelve el objeto bajo la posición del mouse con la cámara del viewport, o `nullptr` si no hay gizmo o ningún objeto. |
| `CameraComponent * getActiveCamera()` | Devuelve la cámara activa del juego, sembrándola si hace falta según la dimensión del proyecto. |
| `CameraComponent * getEditorCamera()` | Devuelve la cámara libre del editor. |
| `GameObject * getEditorCameraObject()` | Devuelve el objeto de la cámara libre del editor. |
| `CameraComponent * getViewportCamera()` | Devuelve la cámara del viewport: la del juego en modo juego o en el juego exportado, y la del editor en otro caso. |
| `GameObject * getViewportCameraObject()` | Devuelve el objeto de la cámara del viewport con el mismo criterio que `getViewportCamera`. |
| `CamaraEdicion obtenerEstadoCamaraEdicion() const` | Devuelve el estado guardable de la cámara del editor. |
| `void aplicarEstadoCamaraEdicion(const CamaraEdicion & estado)` | Aplica un estado guardado a la cámara del editor. |
| `void setDimension(DimensionProyecto dimension)` | Fija la dimensión del proyecto (2D o 3D) y ajusta las cámaras a ella. |
| `DimensionProyecto getDimensionProyecto() const` | Devuelve la dimensión del proyecto. |
| `void setActiveCamera(GameObject * object)` | Fija el objeto de cámara activa del juego. |
| `int getActiveCameraId() const` | Devuelve el id de la cámara activa, o -1 si no hay. |
| `void setActiveCameraById(int id)` | Fija la cámara activa por id de objeto. |
| `GameObject * agregarCamaraEnVistaActiva()` | Crea una cámara en la posición de la vista activa y la devuelve, o `nullptr` si no se pudo. |
| `GameObject * crearObjetoSimple()` | Crea un objeto simple bajo la raíz mediante un comando deshacible y lo selecciona. Devuelve `nullptr` en modo juego o si faltan el controlador o el registro. |
| `void toggleEditorInterfaces()` | Alterna la visibilidad de la GUI del editor. |
| `void setMenuActivo(bool activo)` | Muestra u oculta la GUI del editor. |
| `void habilitarEditorInmediato()` | Muestra la GUI del editor sin transición del viewport. |
| `bool isEditorActivo() const` | Indica si la GUI del editor está visible. |
| `bool isEditorGUIVisible() const` | Indica si la GUI del editor está visible. |
| `float alphaEditorGUI() const` | Devuelve la opacidad de la GUI del editor: 0 en modo juego o sin editor, una curva suave durante la transición del viewport y 1 o 0 según su visibilidad. |
| `bool isModoJuego() const` | Indica si la escena está en modo juego. |
| `bool ratonSobreSceneView() const` | Indica si el panel de escena está activo y el mouse está sobre él. |
| `ModoViewport getModoViewport() const` | Devuelve el modo de interacción del viewport, o `Seleccion` si no hay controlador. |
| `void setModoViewport(ModoViewport modo)` | Fija el modo de interacción del viewport. |
| `bool viewportPanBloqueado() const` | Indica si el desplazamiento del viewport está bloqueado: el gizmo o un canvas usan el mouse, o está activa la herramienta de terreno o la de tilemap sobre un objeto con `Tilemap`. |
| `float altoViewportActivo() const` | Devuelve el alto del panel de escena si está activo, o el del último framebuffer (720 por defecto). |
| `void solicitarSeleccionClic(float x,float y,bool conShift)` | Registra un clic de selección en la posición dada, con Shift o sin él, para procesarlo en el próximo frame. |
| `void clearSelection()` | Quita la selección del árbol de objetos. |
| `std::vector<GameObject * > objetosVisiblesArbol() const` | Devuelve los objetos en el orden visible del árbol del editor (sin la raíz), o todos los objetos de la escena si el árbol no da ninguno. |
| `SistemaParticulas & getSistemaParticulas()` | Devuelve el sistema de partículas de la escena. |
| `const SistemaParticulas & getSistemaParticulas() const` | Devuelve el sistema de partículas de la escena como referencia constante. |
| `EditorController * getEditorController()` | Devuelve el controlador del editor. |
| `const EditorController * getEditorController() const` | Devuelve el controlador del editor como puntero constante. |
| `float getSensibilidadCamara() const` | Devuelve la sensibilidad de rotación de la cámara del editor (0.15 sin gestor de cámaras). |
| `void setSensibilidadCamara(float sensibilidad)` | Fija la sensibilidad de rotación de la cámara del editor. |
| `float getSensibilidadMovimientoCamara() const` | Devuelve la sensibilidad de movimiento de la cámara del editor (1 sin gestor de cámaras). |
| `void setSensibilidadMovimientoCamara(float sensibilidad)` | Fija la sensibilidad de movimiento de la cámara del editor. |
| `const Apariencia & getApariencia() const` | Devuelve el perfil de apariencia de la escena. |
| `void setApariencia(const Apariencia & valor)` | Reemplaza el perfil de apariencia de la escena. |
| `PropiedadesEscena * propiedadesEscena() const` | Devuelve el componente `PropiedadesEscena` de la raíz, o `nullptr` si no existe. |
| `void colorFondo(float out[3]) const` | Escribe el color de fondo del frame: el fondo 2D propio de la escena en proyectos 2D si está activado, o el fondo efectivo del perfil de apariencia. |
| `void aplicarPropiedadesEscena()` | Aplica la luz ambiente de las propiedades de escena al sistema de luces y su gravedad a la física cuando cambió. |
| `bool getVentanaCamarasAbierta() const` | Indica si la ventana de cámaras está abierta. |
| `void setVentanaCamarasAbierta(bool abierta)` | Abre o cierra la ventana de cámaras. |
| `bool getVentanaAccionesAbierta() const` | Indica si la ventana de acciones de juego está abierta. |
| `void setVentanaAccionesAbierta(bool abierta)` | Abre o cierra la ventana de acciones de juego. |
| `void setVentanaRendimientoAbierta(bool abierta)` | Abre o cierra la ventana de rendimiento. |
| `void setVentanaGitAbierta(bool abierta)` | Abre o cierra la ventana de control de versiones. |
| `void fijarGuardarProyecto(std::function<void ()> guardar)` | Fija la función de guardado de escena y proyecto que la ventana de Git llama antes de registrar una versión. |
| `bool cargarRendimiento(const std::string & rutaArchivo)` | Carga la configuración de rendimiento desde el archivo en `ConfigRendimiento::actual()` (valores por defecto si no existe), informando errores por `stderr`. Devuelve `true` si tuvo éxito. |
| `bool guardarRendimiento() const` | Guarda la configuración de rendimiento actual en el archivo del proyecto. Devuelve `false` si no hay proyecto configurado o falla la escritura. |
| `void setMargenesSegurosUI(float izquierda,float derecha,float arriba,float abajo)` | Fija los márgenes seguros de pantalla de la interfaz de juego. |
| `bool compilacionEnCurso() const` | Indica si hay scripts compilándose o cargándose. |
| `const std::string & cargaActual() const` | Devuelve el nombre del script que se está cargando. |
| `std::size_t cargaHecha() const` | Devuelve la cantidad de scripts ya cargados en la carga actual. |
| `std::size_t cargaTotal() const` | Devuelve la cantidad total de scripts de la carga actual. |
| `const std::vector<ScriptRuntime::ResultadoCarga> & resultadosCarga() const` | Devuelve los resultados de carga de cada script. |
| `void descargarScripts()` | Descarga todos los scripts de la escena. |

#### `struct GameScene::ObjetoRetenido`

Objeto marcado entre cuadros para llevarlo a la escena siguiente o mantenerlo entre escenas: su dirección y su `ObjetoHandle`. Sigue vigente solo mientras el registro resuelve ese handle a la misma dirección.

#### `struct GameScene::PersistenteUnico`

Registro de un objeto persistente único entre escenas: clave, objeto, id de la escena de origen, id y nombre originales y si deben eliminarse las copias con el mismo nombre en la escena destino. El objeto se guarda con su `ObjetoHandle` y vale mientras el registro resuelve ese handle a la misma dirección.

### [`Scenes/GameSceneEscenasJuego.cpp`](../../FunshiEngineGL/src/Scenes/GameSceneEscenasJuego.cpp)

#### `struct GameScene::aplicarCambioEscenaPendiente::SubarbolTransferido`

Subárbol de objetos extraído de la escena saliente, con la propiedad de sus objetos, para restaurarlo en la escena destino.

#### Funciones libres e internas

| Función | Descripción |
|---|---|
| `bool archivosEscenaExisten(const CatalogoEscenasJuego::Escena & escena)` | Indica si existe el archivo índice de la escena. |
| `bool esDescendienteDeAlguno(const GameObject * candidato,const std::unordered_set<const GameObject * > & conjunto)` | Indica si algún ancestro del objeto pertenece al conjunto. |
| `bool esElMismo(GameObject * objeto,ObjetoHandle handle,const GameObject * vivo)` | Indica si la instancia guardada (dirección y handle) es el objeto vivo `vivo`: misma dirección y mismo handle. |
| `void quitarRigidBodiesDeSubarbol(GameObject * raiz,PhysicsEngine * fisica)` | Quita de la física los cuerpos rígidos del objeto y de todos sus descendientes. |
| `void refrescarRigidBodiesDeSubarbol(GameObject * raiz,EditorController * editor)` | Vuelve a registrar en la física los cuerpos rígidos del objeto y de todos sus descendientes. |
| `bool subarbolContiene(const GameObject * raiz,const GameObject * buscado)` | Indica si `buscado` es la raíz del subárbol o alguno de sus descendientes. |

### [`Scenes/GameSceneSimulacion.cpp`](../../FunshiEngineGL/src/Scenes/GameSceneSimulacion.cpp)

#### Funciones libres e internas

| Función | Descripción |
|---|---|
| `std::unordered_set<std::string> recolectarRutasTexturaEscena(ListaDE<GameObject * > * objs)` | Devuelve las rutas absolutas de todas las texturas que usa la escena: mapas de materiales, sprites, tilesets, partículas, capas de terreno y caras de skybox. |

### [`Scenes/VigilanteEscenaExterna.h`](../../FunshiEngineGL/src/Scenes/VigilanteEscenaExterna.h)

#### `class VigilanteEscenaExterna`

Vigila los archivos de escena en disco (índice, manifiesto y binarios `.db`) para detectar cambios hechos por otros procesos, con debounce, y mantiene la bandera `Memory/.editor_dirty` con el PID del editor cuando hay cambios locales sin guardar.

| Función | Descripción |
|---|---|
| `VigilanteEscenaExterna()` | Constructor por defecto: sin rutas configuradas. |
| `~VigilanteEscenaExterna()` | Destructor: elimina la bandera de cambios sin guardar. |
| `VigilanteEscenaExterna(const VigilanteEscenaExterna &) = delete` | Constructor de copia eliminado: `VigilanteEscenaExterna` no se puede copiar. |
| `VigilanteEscenaExterna & operator =(const VigilanteEscenaExterna &) = delete` | Operador de asignación por copia eliminado: `VigilanteEscenaExterna` no se puede copiar. |
| `void configurar(const std::string & directorioMemory,const std::string & pathTxt,const std::string & semiPath,float debounceSegundos=0.18f)` | Configura el directorio `Memory` y las rutas de la escena a vigilar, elimina la bandera previa, crea un `FileSystemWatcher` sobre `Memory/Binarios` si existe y registra el sello actual como sincronizado. |
| `void marcarSincronizadoConDisco()` | Consume los cambios pendientes del vigilante y registra el sello actual del disco como propio. |
| `void fijarCambiosSinGuardar(bool sucia)` | Cambia el estado de cambios sin guardar; si queda sucio crea `.editor_dirty` con `pid=<pid>` y si no lo elimina. |
| `bool tieneCambiosSinGuardar() const` | Indica si hay cambios locales sin guardar. |
| `void limpiarBanderaDirty()` | Marca la escena sin cambios y elimina el archivo `.editor_dirty`. |
| `bool actualizarYDetectarCambioExterno(float dt)` | Avanza los relojes y, ante un aviso del vigilante o al vencer el intervalo de sondeo (2.5 s con vigilancia nativa, 0.35 s sin ella), compara el sello del disco. Devuelve `true` una sola vez cuando el disco difiere del sello sincronizado y no cambió durante la ventana de debounce. |
| `static bool hayCambiosSinGuardarEnDisco(const std::string & directorioMemory,int * outPid=nullptr)` | Indica si existe `.editor_dirty` en el directorio `Memory` y pertenece a un proceso vivo, devolviendo su PID en `outPid`; si el proceso no existe borra el archivo y devuelve `false`. |
| `static std::string rutaBanderaDirty(const std::string & directorioMemory)` | Devuelve la ruta de `.editor_dirty` dentro del directorio `Memory`, o una cadena vacía si el directorio está vacío. |
| `static SelloEscena calcularSelloDisco(const std::string & pathTxt,const std::string & semiPath)` | Calcula el sello de la escena a partir del índice, su manifiesto `SceneAssets.json` y los archivos `.db` del directorio de binarios. |

#### `struct VigilanteEscenaExterna::SelloEscena`

Sello del estado en disco de una escena: fecha de modificación máxima en nanosegundos, cantidad de archivos y bytes totales.

| Función | Descripción |
|---|---|
| `bool operator ==(const SelloEscena & otro) const` | Compara los tres campos del sello. |
| `bool operator !=(const SelloEscena & otro) const` | Devuelve la negación de la igualdad. |

### [`Scenes/VigilanteEscenaExterna.cpp`](../../FunshiEngineGL/src/Scenes/VigilanteEscenaExterna.cpp)

#### Funciones libres e internas

| Función | Descripción |
|---|---|
| `int pidActual()` | Devuelve el identificador del proceso actual. |
| `bool procesoEstaVivo(int pid)` | Indica si existe un proceso vivo con ese identificador. |
| `void acumularArchivo(const fs::path & ruta,VigilanteEscenaExterna::SelloEscena & sello)` | Si la ruta es un archivo regular, actualiza el sello con su fecha de modificación máxima en nanosegundos, suma su tamaño e incrementa la cantidad de archivos. |
| `std::string rutaManifiestoDesdeTxt(const std::string & pathTxt)` | Devuelve la ruta del manifiesto `SceneAssets.json` correspondiente a un índice terminado en `BBDDObjetos.txt`, o una cadena vacía si no tiene ese sufijo. |

## Scenes/Editor

Lógica del editor de escenas: el controlador que centraliza selección, creación y borrado de objetos, componentes, física y deshacer/rehacer; el gizmo de transformación con picking; las herramientas de edición en el viewport (Canvas 2D y 3D, tilemap, terreno); el arrastre de archivos a la escena; la edición múltiple; el rastreo de cambios sin guardar y varias ventanas auxiliares del editor (Git, acciones de juego, rendimiento).

### [`Scenes/Editor/ArrastreArchivos.h`](../../FunshiEngineGL/src/Scenes/Editor/ArrastreArchivos.h)

#### `struct ArrastreArchivos::Destino`

Destino de un archivo soltado en la escena: objeto padre (nulo para la raíz) y, si se conoce, la posición en el mundo donde se soltó.

#### `struct ArrastreArchivos::Resultado`

Resultado de usar un archivo arrastrado: si tuvo éxito, el objeto creado o modificado y el motivo cuando falla.

#### Funciones libres e internas

| Función | Descripción |
|---|---|
| `bool aceptaEnEscena(TipoArchivo tipo)` | Indica si el tipo de archivo se puede soltar en la escena: cualquiera salvo `Desconocido` y `Proyecto`. |
| `bool aceptaEnObjeto(TipoArchivo tipo)` | Indica si el tipo de archivo se puede soltar sobre un objeto; usa el mismo criterio que `aceptaEnEscena`. |
| `Resultado crearDesdeArchivo(EditorController & editor,const std::string & ruta,const Destino & destino)` | Crea en la escena un objeto a partir del archivo soltado: instancia los prefabs y, para el resto, valida el contenido, crea un objeto con el nombre del archivo y el componente correspondiente, lo coloca en el destino y lo inserta mediante `CrearObjetoComando` si hay gestor de comandos. Devuelve el `Resultado` con el objeto creado o el motivo del fallo. |
| `Resultado aplicarAObjeto(EditorController & editor,GameObject & objeto,const std::string & ruta)` | Aplica el archivo soltado a un objeto existente: instancia los prefabs como hijos, o configura el componente correspondiente y, si es nuevo, lo agrega con `AgregarComponenteComando` cuando hay gestor de comandos. Devuelve el `Resultado` con el objeto o el motivo del fallo. |

### [`Scenes/Editor/ArrastreArchivos.cpp`](../../FunshiEngineGL/src/Scenes/Editor/ArrastreArchivos.cpp)

#### Funciones libres e internas

| Función | Descripción |
|---|---|
| `Resultado fallo(const std::string & mensaje)` | Devuelve un `Resultado` fallido con el mensaje indicado. |
| `bool contenidoValido(TipoArchivo tipo,const std::string & ruta,std::string & motivo)` | Valida que el archivo se pueda usar antes de crear nada: los modelos 3D deben tener un formato que Assimp importe y las imágenes deben poder leerse. Devuelve `false` con el motivo en `motivo` si no es así. |
| `template<typename T> T * componenteDe(GameObject & objeto,std::unique_ptr<Component> & nuevo)` | Devuelve el componente de tipo `T` del objeto si ya existe; si no, crea uno nuevo, lo deja en `nuevo` sin agregarlo al objeto y devuelve su puntero. |
| `bool configurar(EditorController & editor,GameObject & objeto,TipoArchivo tipo,const std::string & ruta,std::unique_ptr<Component> & nuevo)` | Configura en el objeto el componente que corresponde al tipo de archivo apuntando a `ruta` (modelo, sprite, audio, tilemap con una capa inicial, emisor de partículas, animador, grafo de animación sobre el animador existente, interfaz HTML o un script nuevo). Si hay que crear el componente lo deja en `nuevo`; devuelve `false` si el tipo no se admite. |
| `void colocar(GameObject * objeto,const Destino & destino)` | Mueve el objeto a la posición del destino si el destino tiene posición y el objeto tiene `Transform`. |
| `Resultado instanciarPrefab(EditorController & editor,const std::string & ruta,GameObject * padre,const Destino & destino)` | Instancia el prefab de `ruta` desde la biblioteca de prefabs del editor bajo `padre` y lo coloca en el destino. Devuelve el `Resultado` con el objeto instanciado, o un fallo si el prefab no se puede leer o instanciar. |

### [`Scenes/Editor/DropEscena.h`](../../FunshiEngineGL/src/Scenes/Editor/DropEscena.h)

#### Funciones libres e internas

| Función | Descripción |
|---|---|
| `void procesar(EditorController & editor,CameraComponent * camara,ListaDE<GameObject * > * objetos,GizmoController * picking,bool modo2D,bool enPanelSceneView=false,bool sobreSceneView=false,float vpX=0.f,float vpY=0.f,float vpW=0.f,float vpH=0.f)` | Gestiona el arrastre de un archivo sobre la vista de escena: dibuja junto al cursor una indicación de la acción y, al soltar, agrega el script al objeto bajo el ratón o crea un objeto en el punto del mundo indicado, y lo selecciona. Ignora el arrastre si está sobre otra ventana del editor; informa por `stderr` si falla. |

### [`Scenes/Editor/DropEscena.cpp`](../../FunshiEngineGL/src/Scenes/Editor/DropEscena.cpp)

#### Funciones libres e internas

| Función | Descripción |
|---|---|
| `bool puntoBajoMouse(CameraComponent * camara,bool modo2D,glm::vec3 & punto,bool enPanel,float vpX,float vpY,float vpW,float vpH)` | Calcula en `punto` la posición del mundo bajo el ratón cortando el rayo de la cámara con el plano Z = 0 en 2D o Y = 0 en 3D; si no lo corta usa un punto a distancia fija sobre el rayo. Devuelve `false` si no hay cámara, el área es nula o no se puede construir el rayo. |
| `bool esScript(TipoArchivo tipo)` | Indica si el tipo de archivo es un script (C++, Java, Rust o Kotlin). |

### [`Scenes/Editor/EdicionCanvasComun.h`](../../FunshiEngineGL/src/Scenes/Editor/EdicionCanvasComun.h)

#### Funciones libres e internas

| Función | Descripción |
|---|---|
| `inline GeometriaUI geometriaDe(const funshi::escena::RectTransformUI & d)` | Convierte los datos serializados de un `RectTransformUI` (anclas, pivote, posición y tamaño) en una `GeometriaUI`. |
| `inline void escribir(const GeometriaUI & g,funshi::escena::RectTransformUI & d)` | Copia el pivote, la posición y el tamaño de una `GeometriaUI` a los datos de un `RectTransformUI`, sin modificar las anclas. |
| `inline bool iguales(const funshi::escena::RectTransformUI & a,const funshi::escena::RectTransformUI & b)` | Indica si dos `RectTransformUI` tienen exactamente las mismas anclas, pivote, posición y tamaño. |
| `inline GameObject * hijoHacia(GameObject * ancestro,GameObject * objeto)` | Devuelve el hijo directo de `ancestro` en el camino hacia `objeto`, o `nullptr` si `ancestro` no contiene a `objeto` (recorre como máximo 256 niveles). |
| `inline GameObject * elegirDelMismoNivel(GameObject * canvas,GameObject * seleccionado,GameObject * arriba)` | Devuelve el elemento que debe elegir un clic sobre `arriba` (el elemento superior bajo el ratón): el hijo del ancestro común con la selección que lleva a `arriba`, de modo que un clic sobre la etiqueta de un botón elige el botón. |

### [`Scenes/Editor/EdicionMultiple.h`](../../FunshiEngineGL/src/Scenes/Editor/EdicionMultiple.h)

#### `class EdicionMultiple::Replicador`

Replica en los demás objetos seleccionados los cambios hechos en un componente del objeto principal: toma una foto de sus variables antes de dibujar el panel, compara después y escribe las diferencias, acumulando las escrituras para generar un único comando de deshacer.

| Función | Descripción |
|---|---|
| `void antes(Component & primario,const std::string & clave)` | Guarda la clave y una foto de las variables del componente principal antes de dibujar su panel. |
| `std::size_t despues(Component & primario,const std::vector<GameObject * > & otros,const AlEscribir & alEscribir)` | Compara las variables actuales del componente principal con la foto, escribe cada variable cambiada en el mismo componente de los otros objetos registrando los valores original y final, y actualiza la foto. Devuelve cuántas variables cambiaron. |
| `bool hayPendiente() const` | Indica si hay escrituras replicadas pendientes de cerrar en un comando. |
| `std::unique_ptr<IComando> cerrar(Localizar localizar,AlEscribir alEscribir)` | Crea un comando ya aplicado con las escrituras pendientes, que localiza los objetos por identificador al deshacer o rehacer, y vacía la lista. Devuelve `nullptr` si no hay escrituras. |
| `void descartar()` | Descarta las escrituras pendientes sin crear comando. |
| `const std::vector<Escritura> & escrituras() const` | Devuelve la lista de escrituras pendientes. |

#### `struct EdicionMultiple::Replicador::Escritura`

Escritura replicada en un objeto: identificador del objeto, clave del componente, nombre de la variable y sus valores original y final en texto.

#### Funciones libres e internas

| Función | Descripción |
|---|---|
| `std::string clave(Component & componente)` | Devuelve la clave que identifica el mismo componente en objetos distintos: el nombre del tipo y, para un `Script`, además la ruta de su archivo. |
| `std::string tipoDeClave(const std::string & clave)` | Devuelve el tipo del catálogo contenido en una clave, es decir, el texto anterior al primer `:` (`"Script:ruta"` da `"Script"`). |
| `Component * buscar(GameObject & objeto,const std::string & clave)` | Devuelve el primer componente del objeto con la clave indicada, o `nullptr` si no tiene ninguno. |
| `std::vector<std::string> clavesComunes(const std::vector<GameObject * > & objetos)` | Devuelve las claves de componente presentes en todos los objetos, en el orden en que aparecen en el primero y sin repetir. |
| `bool tieneVariables(const std::string & clave)` | Indica si el catálogo de propiedades conoce variables para el tipo de la clave, es decir, si sus cambios se pueden replicar. |
| `Valores leer(Component & componente,const std::string & clave)` | Devuelve los pares (nombre, valor en texto) de las variables del catálogo para el componente, o una lista vacía si el tipo no tiene variables. |

### [`Scenes/Editor/EdicionMultiple.cpp`](../../FunshiEngineGL/src/Scenes/Editor/EdicionMultiple.cpp)

#### `class EdicionMultiple::(anónimo)::ComandoReplica`

Comando de deshacer que aplica un conjunto de escrituras replicadas en varios objetos: al ejecutar escribe los valores finales y al deshacer restaura los originales en orden inverso, localizando los objetos por identificador.

| Función | Descripción |
|---|---|
| `ComandoReplica(std::vector<Replicador::Escritura> escrituras,Replicador::Localizar localizar,Replicador::AlEscribir alEscribir)` | Constructor: guarda las escrituras, la función que localiza objetos por identificador y el callback que se llama tras cada escritura. |
| `void ejecutar() override` | Escribe en cada objeto el valor final de cada escritura replicada. |
| `void deshacer() override` | Restaura en orden inverso el valor original de cada escritura replicada. |
| `std::string descripcion() const override` | Devuelve la descripción del comando para el historial: "Editar varios objetos". |
| `void aplicar(const Replicador::Escritura & e,const std::string & valor)` | Localiza el objeto de la escritura, escribe en él el valor indicado y, si la escritura tiene éxito, invoca el callback posterior. |

#### Funciones libres e internas

| Función | Descripción |
|---|---|
| `template<typename F> void recorrer(GameObject & objeto,F && f)` | Recorre los componentes del objeto llamando a `f` con cada uno y se detiene cuando `f` devuelve `true`. |
| `bool escribirEn(GameObject & objeto,const std::string & k,const std::string & variable,const std::string & valor)` | Escribe `valor` en la variable `variable` del componente con clave `k` del objeto usando el catálogo de propiedades. Devuelve `false` si el componente o la propiedad no existen o la escritura falla. |

### [`Scenes/Editor/EditorController.h`](../../FunshiEngineGL/src/Scenes/Editor/EditorController.h)

#### `struct PrefabLibraryDeleter`

Eliminador para `std::unique_ptr<PrefabLibrary>` definido en el `.cpp`, que permite usar el puntero sin incluir la definición completa en la cabecera.

| Función | Descripción |
|---|---|
| `void operator ()(PrefabLibrary * ptr)` | Destruye la `PrefabLibrary` indicada. |

#### `struct GizmoTarget`

Objetivo del gizmo: el `Transform` local a editar, el transform global del contexto padre con que se compone y el objeto dueño cuyo `RigidBody` se sincroniza al terminar. Permite editar con el mismo gizmo el transform de un objeto o el desplazamiento local de un componente como un collider.

#### `class EditorController`

Controlador de las operaciones del editor sobre la escena, que no posee el registro ni el mundo físico sino que los recibe inyectados. Es la fuente única de la selección simple y múltiple, el objetivo del gizmo y la guía de eje; crea, borra, reubica y duplica objetos, agrega y quita componentes manteniendo la física sincronizada, publica eventos de escena y contiene el gestor de comandos, las herramientas de tilemap y terreno y la biblioteca de prefabs.

| Función | Descripción |
|---|---|
| `bool proyectoEs2D() const` | Indica si el proyecto actual es 2D según el proveedor de dimensión inyectado. |
| `void notificarCambioSeleccion(GameObject * anteriorPrimario)` | Si cambió el objeto principal, limpia el objetivo del gizmo y la guía de eje; luego publica el evento `ObjectSelected` con el objeto principal actual. |
| `void depurarSeleccionSubarbol(GameObject * raizSubarbol)` | Quita de la selección la raíz indicada y todos sus descendientes y, si el objeto principal estaba entre ellos, elige como principal el último que queda y notifica el cambio. |
| `EditorController(SceneRegistry * scene,PhysicsEngine * physics=nullptr,EventBus * events=nullptr,AssetManager * assetsManager=nullptr)` | Constructor: guarda el registro de escena, el motor de física, el bus de eventos y el gestor de assets inyectados y crea la biblioteca de prefabs. |
| `void setScene(SceneRegistry * scene)` | Cambia el registro de escena y vacía la selección y el objetivo del gizmo. |
| `SceneRegistry * getScene() const` | Devuelve el registro de escena asociado. |
| `void setDimensionProvider(std::function<DimensionProyecto ()> provider)` | Inyecta el proveedor de la dimensión del proyecto; sin él, el controlador asume 3D y no restringe ejes. |
| `void setEventBus(EventBus * events)` | Asigna el bus de eventos donde se publican los cambios de la escena. |
| `void setAssetManager(AssetManager * assetsManager)` | Asigna el gestor de assets de malla que se propaga a los modelos creados. |
| `AssetManager * getAssetManager() const` | Devuelve el gestor de assets de malla, que consultan los paneles que necesitan datos del modelo. |
| `PrefabLibrary * getPrefabLibrary()` | Devuelve la biblioteca de prefabs del editor. |
| `const PrefabLibrary * getPrefabLibrary() const` | Devuelve la biblioteca de prefabs del editor en modo de solo lectura. |
| `GameObject * createGameObject(std::unique_ptr<GameObject> object,GameObject * parent=nullptr)` | Inyecta el gestor de assets en el `Model` del objeto si lo tiene, inserta el objeto en la escena bajo `parent` y publica `ObjectCreated`. Devuelve el objeto insertado (puntero no propietario) o `nullptr` si no hay escena. |
| `bool deleteGameObject(GameObject * object)` | Borra un objeto de la escena junto con su subárbol completo (si es la raíz, vacía la escena) usando `extraerSubarbol` y destruye los nodos de los hijos hacia el padre. Devuelve `false` si el objeto no está en la escena. |
| `bool deleteObjectByID(int id)` | Busca un objeto por identificador entre los objetos de la escena y la raíz y lo borra con `deleteGameObject`. Devuelve `false` si no lo encuentra o no se puede borrar. |
| `bool reparentGameObject(GameObject * object,GameObject * parent)` | Cambia el padre del objeto en la escena y, si cambió, reconstruye su cuerpo físico para que conserve la pose y publica `ObjectReparented`. Devuelve `true` si el padre cambió. |
| `GameObject * duplicarObjeto(GameObject * original,GameObject * parent)` | Copia en profundidad el objeto y su subárbol con nombres únicos como hijo de `parent` (o de la raíz), inserta cada copia y reconstruye los cuerpos físicos de las que tienen `RigidBody`. Devuelve la copia de la raíz o `nullptr` si el original no es válido o es la raíz de la escena. |
| `std::vector<std::unique_ptr<GameObject>> extraerSubarbol(GameObject * object)` | Extrae el subárbol del objeto sin destruirlo, para poder restaurarlo al deshacer: quita sus cuerpos del mundo físico, depura la selección y el objetivo del gizmo, lo saca del registro y publica `ObjectDeleted` por cada objeto. Devuelve los nodos extraídos, o una lista vacía si el objeto no es válido o es la raíz. |
| `GameObject * restaurarSubarbol(std::vector<std::unique_ptr<GameObject>> nodos,GameObject * parent)` | Restaura un subárbol extraído bajo `parent` (la raíz si es nulo o no está en la escena), vuelve a registrar sus cuerpos físicos y publica `ObjectCreated`. Devuelve la raíz restaurada o `nullptr` si falla. |
| `void clearScene()` | Quita del mundo físico los cuerpos de todos los objetos, vacía la escena, la selección y el objetivo del gizmo, y publica `SceneCleared` y una selección vacía. |
| `bool addComponent(GameObject * object,std::unique_ptr<Component> component)` | Agrega el componente al objeto si el catálogo de componentes lo permite: inyecta el gestor de assets en los modelos, restringe al plano los `RigidBody` en proyectos 2D y los registra en la física, marca el objeto como modificado y publica `ComponentStructureChanged`. Devuelve `false` si no se pudo agregar. |
| `bool removeComponent(GameObject * object,Component * component)` | Quita y destruye el componente del objeto usando `extraerComponente`. Devuelve `true` si estaba en el objeto. |
| `std::unique_ptr<Component> extraerComponente(GameObject * object,Component * component)` | Extrae el componente del objeto sin destruirlo, para deshacer: antes limpia el objetivo del gizmo si apunta a él, desacopla el collider del `RigidBody` del objeto y quita del mundo físico los cuerpos afectados; publica `ComponentStructureChanged`. Devuelve el componente extraído o `nullptr` si no estaba. |
| `bool aplicarBytesComponente(GameObject * object,Component * target,const std::vector<char> & bytes)` | Aplica una instantánea binaria del portapapeles de componentes sobre un componente existente del objeto, retirando antes su `RigidBody` del mundo físico y sincronizando después física, colliders, transform o tilemap según el tipo. Devuelve `true` si la aplicación tuvo éxito. |
| `void registerSceneRigidBodies()` | Recorre todos los objetos de la escena, incluida la raíz, y reconstruye y registra en el mundo físico el cuerpo de los que tienen `RigidBody`; se usa después de cargar una escena. |
| `void refreshRigidBody(GameObject * object)` | Reconstruye el cuerpo físico del objeto: invalida la forma de colisión cacheada, aplica las restricciones 2D si corresponde, quita el cuerpo viejo del mundo, crea uno nuevo y lo vuelve a agregar. No hace nada si el objeto no tiene `RigidBody`. |
| `void sincronizarTerrenos(ListaDE<GameObject * > * objetos)` | Pone al día la colisión de los terrenos de la lista: si cambió una región vuelve a registrar el cuerpo en el mundo y si cambió por completo lo reconstruye. Se llama una vez por frame. Con la vista lineal de su escena recorre la vista de `TerrenoCollider` del registro. |
| `void sincronizarTilemaps(ListaDE<GameObject * > * objetos)` | Reconstruye el cuerpo físico de los objetos de la lista cuyo `TilemapCollider` informa cambios en celdas, capas o formas de colisión. Si no hay ningún `TilemapCollider` vivo en el proceso, sale sin recorrer la lista. Con la vista lineal de su escena recorre la vista de `TilemapCollider` del registro. |
| `GameObject * getSelectedObject() const` | Devuelve el objeto principal de la selección, o `nullptr` si no hay selección. |
| `const std::vector<GameObject * > & getSeleccion() const` | Devuelve la selección múltiple en orden, que incluye al objeto principal cuando existe. |
| `std::size_t cantidadSeleccion() const` | Devuelve la cantidad de objetos seleccionados. |
| `bool estaSeleccionado(const GameObject * object) const` | Indica si el objeto forma parte de la selección. |
| `void selectObject(GameObject * object)` | Selecciona únicamente el objeto indicado (o vacía la selección con `nullptr`) y notifica el cambio; ignora objetos que no pertenecen a la escena. |
| `void agregarASeleccion(GameObject * object)` | Agrega el objeto a la selección múltiple y lo convierte en principal, quitando la raíz si estaba; si el objeto es la raíz, la selecciona sola. Ignora objetos que no están en la escena. |
| `void quitarDeSeleccion(GameObject * object)` | Quita el objeto de la selección y, si era el principal, elige como principal el último que queda; notifica el cambio solo si el objeto estaba seleccionado. |
| `void alternarSeleccion(GameObject * object)` | Quita el objeto de la selección si ya estaba o lo agrega en caso contrario. |
| `void seleccionarLista(const std::vector<GameObject * > & objetos,GameObject * primario=nullptr)` | Reemplaza la selección por los objetos válidos de la lista, sin la raíz ni objetos fuera de la escena, y usa `primario` como principal si está incluido o el último en caso contrario; notifica el cambio. |
| `std::vector<GameObject * > seleccionSinDescendientes() const` | Devuelve la selección sin la raíz, sin objetos fuera de la escena y sin los objetos cuyo ancestro también está seleccionado, para aplicar operaciones en lote. |
| `void clearSelection()` | Vacía la selección. |
| `void setGizmoTarget(const GizmoTarget & target)` | Fija el transform que debe editar el gizmo en lugar del transform del objeto seleccionado. |
| `void clearGizmoTarget()` | Restablece el objetivo del gizmo a vacío. |
| `bool hasGizmoTarget() const` | Indica si hay un objetivo de gizmo externo con transform local. |
| `const GizmoTarget & getGizmoTarget() const` | Devuelve el objetivo del gizmo actual. |
| `int getGuiaEje() const` | Devuelve el eje de la guía activa (0 = X, 1 = Y, 2 = Z) o -1 si no hay guía. |
| `bool hayGuiaEje() const` | Indica si hay una guía de eje activa. |
| `void setGuiaEje(int eje)` | Fija la guía de eje indicada; cualquier valor fuera de 0 a 2 la desactiva. |
| `void alternarGuiaEje(int eje)` | Activa la guía del eje indicado o la desactiva si ya era ese eje; ignora valores fuera de 0 a 2. |
| `void clearGuiaEje()` | Desactiva la guía de eje. |
| `GestorComandos * getGestorComandos()` | Devuelve el gestor de comandos de deshacer y rehacer del editor. |
| `HerramientaTilemap & getHerramientaTilemap()` | Devuelve la herramienta de pintado de tilemaps que comparten el panel del Tilemap y la escena. |
| `HerramientaTerreno & getHerramientaTerreno()` | Devuelve la herramienta de pinceles de terreno que comparten el panel del Terreno y la escena. |
| `ModoViewport getModoViewport() const` | Devuelve el modo actual del viewport. |
| `void setModoViewport(ModoViewport modo)` | Cambia el modo del viewport. |
| `void retenerFoco()` | Marca que un panel del inspector retiene el foco en este frame, de modo que el clic en la escena no cambie la selección. |
| `bool tomarFocoRetenido()` | Devuelve si algún panel retuvo el foco en el frame y consume el aviso. |
| `std::string deshacer()` | Deshace el último comando y devuelve su descripción, o una cadena vacía si no había nada que deshacer. |
| `std::string rehacer()` | Rehace el último comando deshecho y devuelve su descripción, o una cadena vacía si no había nada que rehacer. |
| `bool puedeDeshacer() const` | Indica si hay comandos para deshacer. |
| `bool puedeRehacer() const` | Indica si hay comandos para rehacer. |

### [`Scenes/Editor/EditorController.cpp`](../../FunshiEngineGL/src/Scenes/Editor/EditorController.cpp)

#### Funciones libres e internas

| Función | Descripción |
|---|---|
| `void cuerposDeSubarbol(GameObject * raiz,std::vector<RigidBody * > & salida)` | Agrega a `salida` los `RigidBody` de la raíz y de todos sus descendientes. |
| `void objetosDeSubarbol(GameObject * raiz,std::vector<GameObject * > & salida)` | Agrega a `salida` los objetos del subárbol en preorden, empezando por la raíz. |
| `bool estaDentro(GameObject * nodo,GameObject * ancestro)` | Indica si `ancestro` es un ancestro estricto de `nodo`. |

### [`Scenes/Editor/EditorControllerSeleccion.cpp`](../../FunshiEngineGL/src/Scenes/Editor/EditorControllerSeleccion.cpp)

#### Funciones libres e internas

| Función | Descripción |
|---|---|
| `bool esDescendienteDe(const GameObject * nodo,const GameObject * ancestro)` | Indica si `ancestro` es un ancestro estricto de `nodo` en la jerarquía. |

### [`Scenes/Editor/GizmoController.h`](../../FunshiEngineGL/src/Scenes/Editor/GizmoController.h)

#### `class GizmoController`

Controlador del gizmo de transformación del editor sobre ImGuizmo. En cada frame procesa la selección por clic con picking sobre la escena y, con el editor activo, dibuja y manipula el gizmo sobre el objetivo correspondiente (objetivo externo, capa de tilemap, collider o transform del objeto), registrando un `TransformComando` por arrastre y sincronizando la física al terminar.

| Función | Descripción |
|---|---|
| `void tomarFotoTransform(Transform * t,EstadoTransform & destino) const` | Copia en `destino` la posición, la rotación y la escala actuales del transform; no hace nada si `t` es nulo. |
| `static bool transformDistinguible(const EstadoTransform & a,const EstadoTransform & b)` | Indica si dos instantáneas de transform difieren en algún componente más que una tolerancia de 1e-4. |
| `GizmoController(EditorController * controlador,SceneRegistry * registro,SceneSelectedInterface * seleccion)` | Constructor: guarda el controlador del editor, el registro de escena y la interfaz de selección inyectados. |
| `~GizmoController()` | Destructor por defecto, definido en el `.cpp` para destruir el comando de arrastre en curso con su tipo completo. |
| `void setGizmoOperation(OperacionGizmo operation)` | Cambia la operación del gizmo (trasladar, rotar, escalar o ninguna). |
| `void setProveedorAtajos(std::function<const MapaAtajosEditor * ()> proveedor)` | Asigna la función que devuelve el mapa de atajos del editor usado para reconocer el modificador de selección múltiple. |
| `OperacionGizmo getGizmoOperation() const` | Devuelve la operación actual del gizmo. |
| `void setGizmoGlobal(bool global)` | Elige si el gizmo usa ejes globales del mundo (`true`) o locales del objeto (`false`). |
| `void setViewportRect(float x,float y,float w,float h,bool enPanel,bool hovered,ImDrawList * drawList=nullptr)` | Guarda el rectángulo del viewport activo, si está en un panel, si el ratón está encima y la lista de dibujo donde se pinta el gizmo. |
| `bool isGizmoGlobal() const` | Indica si el gizmo usa ejes globales. |
| `bool isCapturingInput() const` | Indica si el gizmo captura el ratón en este frame, porque el puntero está encima de él o se está arrastrando. |
| `bool gizmoInUse() const` | Indica si el gizmo se está arrastrando en este momento. |
| `void setCambioSeleccionBloqueado(bool bloqueado)` | Bloquea o desbloquea los cambios de selección por clic en la escena, por ejemplo mientras un panel retiene el foco. |
| `void procesarSeleccion(ImGuiIO & io,CameraComponent * camara,ListaDE<GameObject * > * objetos)` | Prepara ImGuizmo para el frame (rectángulo, proyección ortográfica, lista de dibujo y habilitación) y resuelve el clic sobre la escena: selecciona el objeto bajo el ratón, lo alterna con el modificador de selección múltiple o vacía la selección al hacer clic en una zona vacía. No cambia la selección si está bloqueada, hay un popup abierto o el gizmo captura el ratón. |
| `void seleccionarEnPosicion(float mouseX,float mouseY,bool conShift,CameraComponent * camara,ListaDE<GameObject * > * objetos)` | Selecciona el objeto bajo la posición indicada (o lo alterna si `conShift`), o vacía la selección si no hay ninguno y no se pulsa Mayús; si la operación era `Ninguna` pasa a trasladar. Se usa para clics diferidos, por ejemplo en modo de desplazamiento. |
| `void apagar()` | Desactiva el gizmo para el frame actual. |
| `void dibujarYRastrear(ImGuiIO & io,CameraComponent * camara,bool modo2D)` | Dibuja y manipula el gizmo sobre el objetivo de mayor prioridad: aplica la guía de eje como traslación en un solo eje, limita la rotación a Z en 2D, quita la escala antes de manipular y la restituye después, descarta matrices no finitas, escribe el resultado en el transform local, registra un `TransformComando` al soltar si hubo cambios y sincroniza los cuerpos físicos, incluidos los de los hijos. |
| `GameObject * pickObject(float mouseX,float mouseY,CameraComponent * camara,ListaDE<GameObject * > * objetos)` | Lanza un rayo desde la posición de pantalla y devuelve el objeto más cercano cuya caja delimitadora local (la del modelo, el sprite o el collider, o un cubo unitario por defecto) intersecta, o `nullptr` si no hay ninguno. |
| `bool * direccionGizmoGlobal()` | Devuelve un puntero al indicador de ejes globales, que el menú del editor modifica directamente. |

#### `struct GizmoController::EstadoTransform`

Instantánea de la posición, la rotación y la escala de un transform, tomada al iniciar y al terminar un arrastre del gizmo.

### [`Scenes/Editor/GizmoControllerDetalle.h`](../../FunshiEngineGL/src/Scenes/Editor/GizmoControllerDetalle.h)

#### Funciones libres e internas

| Función | Descripción |
|---|---|
| `static bool matrizNoFinita(glm::mat4 m)` | Indica si la matriz 4×4 tiene algún elemento no finito (NaN o infinito). |
| `static bool intersectRayAABB(const glm::vec3 & rayOrigin,const glm::vec3 & rayDir,const glm::vec3 & boxMin,const glm::vec3 & boxMax,float & tHit)` | Calcula la intersección de un rayo con una caja alineada a los ejes por el método de las franjas. Devuelve `false` si no la toca o el impacto queda detrás del origen; si la toca, escribe en `tHit` la distancia de entrada (0 si el origen está dentro). |

### [`Scenes/Editor/HerramientaCanvas.h`](../../FunshiEngineGL/src/Scenes/Editor/HerramientaCanvas.h)

#### `struct PantallaCanvasEditor`

Ubicación de la pantalla del Canvas en la vista de escena: si `fija` es `true` (simulador de teléfono) usa la posición, la escala y el tamaño indicados; si no, la herramienta encuadra la resolución de referencia del Canvas en la vista.

#### `class HerramientaCanvas`

Herramienta de edición de Canvas en modo Pantalla sobre la vista de escena: muestra el marco de la pantalla con la interfaz tal como se verá en el juego y permite seleccionar elementos con clic (eligiendo el del mismo nivel de la selección y entrando al hijo con doble clic), moverlos, redimensionarlos con asas y cambiar su pivote. Cada arrastre se registra como `AjustarRectUIComando`.

| Función | Descripción |
|---|---|
| `bool procesar(EditorController & editor,SceneRegistry * registro,const VistaEscena & vista,const PantallaCanvasEditor & pantalla)` | Procesa el ratón antes de la selección por clic de la escena: continúa el arrastre en curso (mover, asa o pivote) escribiendo la nueva geometría y lo cierra al soltar; con un clic inicia un arrastre sobre el pivote o un asa del elemento seleccionado, entra al hijo con doble clic, selecciona otro elemento o el propio Canvas. Devuelve `true` si el ratón de este frame pertenece a la herramienta. |
| `void dibujar(ImDrawList * dibujo,UIRenderer * renderer,GameObject * seleccionado,const VistaEscena & vista,const PantallaCanvasEditor & pantalla,const float acento[4])` | Dibuja sobre la vista el marco de la pantalla (con velo y rótulo de resolución si no hay simulador), la interfaz renderizada como en el juego, el contorno de cada elemento y, para el seleccionado, su rectángulo, asas, anclas y pivote con el color de acento, ajustando el cursor según lo que hay bajo el ratón. |
| `static bool mostrarTodoEnRaiz(const GameObject * seleccionado,const GameObject * raiz)` | Indica si debe mostrarse la vista compuesta de todas las interfaces, lo que ocurre cuando el objeto seleccionado es la raíz de la escena. |
| `void dibujarEscenaCompleta(ImDrawList * dibujo,UIRenderer * renderer,ListaDE<GameObject * > * objetos,const VistaEscena & vista,const PantallaCanvasEditor & pantalla)` | Superpone sobre la vista de escena, sin velo ni asas, todos los Canvas en modo Pantalla y las capas activas de las interfaces gráficas de la escena, dentro del área de la pantalla o del simulador. |
| `bool activa() const` | Indica si hay un Canvas en edición, en cuyo caso el gizmo 3D no se usa con sus elementos. |
| `void reiniciar()` | Olvida el Canvas en edición y cancela el arrastre en curso sin registrarlo. |
| `void preparar(GameObject * seleccionado,const VistaEscena & vista,const PantallaCanvasEditor & pantalla)` | Determina el Canvas raíz del objeto seleccionado si pertenece a un Canvas en modo Pantalla, calcula el marco donde se muestra (el del simulador o la resolución de referencia encuadrada en la vista), la escala del Canvas y los rectángulos de sus elementos. |
| `const RecolectorCanvas::ElementoCanvas * elementoDe(const GameObject * objeto) const` | Devuelve el elemento resuelto del Canvas que corresponde al objeto indicado, o `nullptr` si no está. |
| `void terminarArrastre(EditorController & editor,SceneRegistry * registro)` | Cierra el arrastre en curso y, si los datos del `RectTransformUI` cambiaron respecto al inicio, ejecuta un `AjustarRectUIComando` con los valores inicial y final. |

#### `enum HerramientaCanvas::Arrastre`

Tipo de arrastre en curso de la herramienta de Canvas: `Nada`, `Mover`, `Asa` o `Pivote`.

### [`Scenes/Editor/HerramientaCanvas.cpp`](../../FunshiEngineGL/src/Scenes/Editor/HerramientaCanvas.cpp)

#### Funciones libres e internas

| Función | Descripción |
|---|---|
| `float lado(float inicio,float largo,int cual)` | Devuelve la coordenada en la vista de un lado del asa: `inicio` si `cual` es negativo, `inicio + largo` si es positivo y el punto medio si es 0. |
| `ImGuiMouseCursor cursorDe(LadosAsaUI lados)` | Devuelve el cursor de redimensión de ImGui que corresponde al asa: vertical, horizontal o diagonal según los lados que mueve. |
| `ImU32 colorAcento(const float c[4],float alfa)` | Convierte el color RGBA dado en un `ImU32`, multiplicando su alfa por `alfa`. |

### [`Scenes/Editor/HerramientaCanvas3D.h`](../../FunshiEngineGL/src/Scenes/Editor/HerramientaCanvas3D.h)

#### `class HerramientaCanvas3D`

Herramienta de edición de Canvas en modo Cámara y Mundo dentro de la escena 3D: un clic selecciona el elemento bajo el ratón en el Canvas impactado más cercano (con la misma regla de nivel que en Pantalla) o el Canvas si cae en una zona vacía, y arrastrar el elemento seleccionado lo mueve sobre el plano del Canvas registrando el cambio en el historial de deshacer.

| Función | Descripción |
|---|---|
| `bool procesar(EditorController & editor,SceneRegistry * registro,const VistaEscena & vista,CameraComponent * camaraEditor,ListaDE<GameObject * > * objetos,GameObject * camaraJuego)` | Procesa el ratón antes de la selección por clic de la escena: durante un arrastre mueve el elemento sobre el plano del Canvas y lo cierra al soltar; con un clic busca los Canvas impactados por el rayo, elige el elemento o Canvas correspondiente, lo selecciona e inicia el arrastre. Devuelve `true` si el ratón de este frame pertenece a la herramienta. |
| `void reiniciar()` | Cancela el arrastre en curso sin registrarlo. |
| `bool rayo(const VistaEscena & vista,CameraComponent * camara,glm::vec3 & origen,glm::vec3 & direccion) const` | Calcula el rayo del ratón en coordenadas del mundo a partir de la cámara del editor y la vista de escena. Devuelve `false` si no hay cámara, la vista no es válida o no se puede construir el rayo. |
| `void terminarArrastre(EditorController & editor,SceneRegistry * registro)` | Cierra el arrastre en curso y, si los datos del `RectTransformUI` cambiaron, ejecuta un `AjustarRectUIComando` con los valores inicial y final. |

### [`Scenes/Editor/HerramientaCanvas3D.cpp`](../../FunshiEngineGL/src/Scenes/Editor/HerramientaCanvas3D.cpp)

#### Funciones libres e internas

| Función | Descripción |
|---|---|
| `bool pixelEnPlano(const PlanoCanvas & plano,const glm::vec3 & origen,const glm::vec3 & direccion,float & x,float & y)` | Corta el rayo con el plano del Canvas y escribe en `x` e `y` el píxel del Canvas correspondiente, aunque quede fuera de su rectángulo. Devuelve `false` si el rayo no corta el plano. |

### [`Scenes/Editor/HerramientaTerreno.h`](../../FunshiEngineGL/src/Scenes/Editor/HerramientaTerreno.h)

#### `class HerramientaTerreno`

Herramienta de pinceles de terreno en la escena, activa mientras el panel del Terreno del objeto seleccionado está desplegado y hay un pincel elegido. Lleva el rayo del ratón al espacio local del terreno, aplica el pincel al mantener el clic (Mayús invierte el modo, Ctrl + clic con Fijar toma la altura, `[` y `]` cambian el radio, Esc suelta el pincel) y registra cada trazo como un comando de deshacer.

| Función | Descripción |
|---|---|
| `bool activa() const` | Indica si la herramienta estuvo activa en el último frame procesado. |
| `void marcarPanelAbierto()` | Marca que el panel del Terreno se dibujó en este frame; lo llama el inspector en cada frame. |
| `bool hayPincel() const` | Indica si hay un pincel elegido. |
| `void elegir(ModoPincelTerreno modo)` | Elige el modo de pincel indicado y activa el pincel. |
| `void soltar()` | Suelta el pincel y desactiva la herramienta. |
| `OpcionesPincelTerreno & opciones()` | Devuelve las opciones del pincel (modo, radio, capa, altura, etc.) para modificarlas. |
| `const OpcionesPincelTerreno & opciones() const` | Devuelve las opciones del pincel en modo de solo lectura. |
| `bool procesar(CameraComponent * camara,GameObject * seleccionado,SceneRegistry * escena,GestorComandos * comandos,Rendering::TerrenoRenderer * renderer,const VistaEscena & vista)` | Procesa un frame de la herramienta: decide si está activa, cierra el trazo si cambió el objeto, atiende las teclas, corta el rayo con el terreno tal como estaba al iniciar el trazo, muestra el anillo del pincel en el renderer y aplica el pincel mientras se mantiene el clic. Devuelve `true` si consumió el ratón, de modo que la escena no haga picking ni mueva el gizmo. |
| `void terminarTrazo(GameObject * objeto,SceneRegistry * escena,GestorComandos * comandos)` | Cierra el trazo en curso y, si produjo cambios, ejecuta un `PincelTerrenoComando` con los cambios de alturas y pintura resultantes; si el objeto no tiene terreno, cancela el trazo. |

### [`Scenes/Editor/HerramientaTerreno.cpp`](../../FunshiEngineGL/src/Scenes/Editor/HerramientaTerreno.cpp)

#### Funciones libres e internas

| Función | Descripción |
|---|---|
| `bool rayoLocal(CameraComponent * camara,GameObject * objeto,const VistaEscena & vistaEscena,Rayo & salida)` | Calcula el rayo del ratón en el espacio local del objeto, contando el ratón desde la esquina de la vista y usando su proporción; la dirección no se normaliza. Devuelve `false` si falta la cámara o el transform, la vista no es válida o la dirección es nula. |
| `ModoPincelTerreno invertido(ModoPincelTerreno modo)` | Devuelve el modo de pincel opuesto (subir y bajar, hueco y tapar); los demás modos se devuelven sin cambios. |
| `glm::vec3 colorAnillo(const Terreno & terreno,const OpcionesPincelTerreno & o)` | Devuelve el color del anillo del pincel según el modo: el color de la capa elegida al pintar y colores fijos para hueco, tapar, bajar y el resto de modos. |

### [`Scenes/Editor/HerramientaTilemap.h`](../../FunshiEngineGL/src/Scenes/Editor/HerramientaTilemap.h)

#### `class HerramientaTilemap`

Herramienta de pintado de tilemaps en la escena con los modos pincel, borrador, relleno y rectángulo, más selección rectangular de celdas con Mayús. Corta el rayo del ratón con el plano Z = 0 de la capa en espacio local y registra cada trazo y cada borrado de selección como un `PintarTilesComando`; su estado lo comparten el panel del inspector y la escena a través del `EditorController`.

| Función | Descripción |
|---|---|
| `bool activa() const` | Indica si la herramienta estuvo activa en el último frame procesado. |
| `void marcarPanelAbierto()` | Marca que el panel del Tilemap se dibujó en este frame; lo llama el inspector en cada frame. |
| `void pausar()` | Pausa la herramienta: la desactiva, quita la selección de celdas y descarta el trazo en curso sin registrarlo. |
| `void retomar()` | Reanuda la herramienta después de una pausa. |
| `bool pausado() const` | Indica si la herramienta está en pausa. |
| `bool haySeleccion() const` | Indica si hay una selección rectangular de celdas. |
| `void limpiarSeleccion()` | Quita la selección de celdas. |
| `void setSeleccion(CeldaTilemap a,CeldaTilemap b)` | Fija la selección rectangular entre las celdas `a` y `b`. |
| `bool borrarSeleccion(GameObject * objeto,SceneRegistry * escena,GestorComandos * comandos)` | Borra los tiles de la selección en la capa activa como un único `PintarTilesComando` y quita la selección. Devuelve `false` si no hay selección, tilemap o gestor de comandos, o si no había tiles que borrar. |
| `Modo modo() const` | Devuelve el modo actual de la herramienta. |
| `void setModo(Modo valor)` | Cambia el modo de la herramienta. |
| `std::uint32_t tile() const` | Devuelve el identificador del tile con que se pinta. |
| `void setTile(std::uint32_t valor)` | Cambia el identificador del tile con que se pinta. |
| `int capa() const` | Devuelve el índice de la capa activa. |
| `void setCapa(int valor)` | Cambia la capa activa; los valores negativos se convierten en 0. |
| `bool procesar(CameraComponent * camara,GameObject * seleccionado,SceneRegistry * escena,GestorComandos * comandos,const VistaEscena & vista,ImDrawList * drawList=nullptr)` | Procesa un frame de la herramienta: resalta el área de la capa activa, decide si está activa (panel abierto, sin pausa y sin gizmo de capa), atiende Esc, la selección con Mayús y el pintado según el modo, acumulando los cambios del trazo y aplicando el rectángulo al soltar. Devuelve `true` si consumió el ratón. |
| `void terminarTrazo(GameObject * objeto,SceneRegistry * escena,GestorComandos * comandos)` | Termina el trazo y, si tiene cambios, ejecuta un `PintarTilesComando` con ellos sobre el objeto indicado; luego vacía el trazo. |
| `void cortarTrazo()` | Descarta el trazo y la selección en curso sin registrar ningún comando. |

#### `enum HerramientaTilemap::Modo`

Modo de la herramienta de tilemap: `Pincel`, `Borrador`, `Relleno` o `Rectangulo`.

### [`Scenes/Editor/HerramientaTilemap.cpp`](../../FunshiEngineGL/src/Scenes/Editor/HerramientaTilemap.cpp)

#### `struct (anónimo)::Matrices`

Matrices y datos para pintar un tilemap en la escena: vista por proyección, matriz de modelo de la capa, rayo del ratón en espacio local, si el rayo es válido y la vista de escena.

#### Funciones libres e internas

| Función | Descripción |
|---|---|
| `bool calcular(CameraComponent * camara,GameObject * objeto,const Tilemap * tilemap,int indiceCapa,const VistaEscena & vistaEscena,Matrices & m)` | Calcula en `m` la matriz de vista por proyección, la matriz de modelo del objeto combinada con la de la capa y el rayo del ratón en espacio local normalizado. Devuelve `false` si falta la cámara o el transform o la vista no es válida; si solo falla el rayo, devuelve `true` con el rayo marcado como no válido. |
| `bool aPantalla(const Matrices & m,glm::vec3 local,ImVec2 & salida)` | Proyecta un punto local de la capa a coordenadas de pantalla dentro de la vista. Devuelve `false` si el punto queda detrás de la cámara. |
| `void dibujarCeldas(const Matrices & m,ImDrawList * lista,int x0,int y0,int x1,int y1,ImU32 color,float grosor)` | Dibuja recortado a la vista el contorno del rectángulo de celdas [`x0`, `x1`] × [`y0`, `y1`] de la capa con el color y grosor indicados. |
| `void dibujarAreaCapa(const Matrices & m,ImDrawList * lista,const CapaTilemap & capa,bool gizmoActivo)` | Resalta el rectángulo completo de la capa activa con un relleno suave, una grilla con paso adaptativo según el tamaño en pantalla, un borde destacado y una etiqueta de esquina, recortado a la vista. |

### [`Scenes/Editor/MenuContextualViewportGUI.h`](../../FunshiEngineGL/src/Scenes/Editor/MenuContextualViewportGUI.h)

#### `struct MenuContextualViewportGUI::Contexto`

Datos que necesita el menú contextual del viewport: gestor de GUI, controlador del editor, registro de escena, si se está en modo juego, punteros a los indicadores de menú activo, ventana de cámaras abierta y apertura solicitada del menú, posición donde abrirlo y callbacks para crear un objeto simple o una cámara.

#### Funciones libres e internas

| Función | Descripción |
|---|---|
| `void dibujar(const Contexto & ctx)` | Abre y dibuja el menú contextual del viewport en la posición indicada: crear un objeto simple, una cámara o un elemento de interfaz, mostrar u ocultar paneles del editor (incluidos los de mods) publicando eventos, restaurar paneles y mostrar u ocultar la interfaz. No hace nada en modo juego o si faltan datos. |

### [`Scenes/Editor/ModoViewport.h`](../../FunshiEngineGL/src/Scenes/Editor/ModoViewport.h)

#### `enum ModoViewport`

Modo de interacción del clic izquierdo sobre el viewport de escena: `Seleccion` (selecciona o manipula el gizmo) o `Pan` (arrastrar desplaza la cámara).

#### Funciones libres e internas

| Función | Descripción |
|---|---|
| `inline bool esPan(ModoViewport modo)` | Indica si el modo del viewport es `Pan`. |
| `inline bool superoUmbralArrastre(float acumuladoPx)` | Indica si el desplazamiento acumulado del ratón es finito y alcanza el umbral de arrastre en píxeles. |
| `inline void desplazamientoMundo(float dxPx,float dyPx,bool ortografica,float orthoSize,float altoViewportPx,float sensibilidadMovimiento,float & outDerecha,float & outArriba)` | Convierte un desplazamiento del ratón en píxeles en un desplazamiento de cámara (derecha, arriba) en sentido contrario: en proyección ortográfica escala según el tamaño ortográfico y la altura del viewport, y en perspectiva según la sensibilidad de movimiento. Con entradas no finitas devuelve 0. |

### [`Scenes/Editor/OpcionesVistaEscena.h`](../../FunshiEngineGL/src/Scenes/Editor/OpcionesVistaEscena.h)

#### `struct OpcionesVistaEscena`

Opciones de la barra de la vista de escena: dibujo sombreado o en malla, grilla, gizmos (flechas, guía de eje y marcadores) y recuadro de estadísticas de rendimiento.

#### `struct AyudasVistaEscena`

Ayudas del editor que dibuja la pasada principal según las opciones de la vista: grilla, gizmos y vista en malla.

#### Funciones libres e internas

| Función | Descripción |
|---|---|
| `inline AyudasVistaEscena resolverAyudasVistaEscena(const OpcionesVistaEscena & opciones,bool modoJuego,bool mallaDisponible)` | Calcula las ayudas a dibujar a partir de las opciones de la vista: en modo juego todas quedan desactivadas y la vista en malla solo se activa si el backend puede dibujar aristas. |

### [`Scenes/Editor/OperacionGizmo.h`](../../FunshiEngineGL/src/Scenes/Editor/OperacionGizmo.h)

#### `enum OperacionGizmo`

Operación del gizmo con los mismos valores que las máscaras de ImGuizmo, que se persisten en la configuración: `Ninguna`, `Trasladar`, `Rotar`, `Escalar` y `Universal`.

#### Funciones libres e internas

| Función | Descripción |
|---|---|
| `OperacionGizmo operacionDesdeNumero(int valor)` | Convierte el número persistido en una `OperacionGizmo`; un valor desconocido devuelve `Trasladar`. |
| `int numeroDeOperacion(OperacionGizmo operacion)` | Devuelve el número persistido de la operación del gizmo. |

### [`Scenes/Editor/RastreadorCambiosEscena.h`](../../FunshiEngineGL/src/Scenes/Editor/RastreadorCambiosEscena.h)

#### `class RastreadorCambiosEscena`

Subsistema exclusivo del editor que rastrea los cambios de la escena: se suscribe al bus de eventos para marcar cambios sin guardar o ediciones durante la simulación, vigila los archivos de la escena en disco para detectar cambios externos y ofrece una guarda RAII que suspende el rastreo durante la carga.

| Función | Descripción |
|---|---|
| `static GuardCarga guardCargaDe(RastreadorCambiosEscena * rastreador)` | Devuelve una guarda de carga sobre la bandera del rastreador indicado, o una guarda inerte si es nulo. |
| `RastreadorCambiosEscena(EventBus & events,std::function<bool ()> enSimulacion,std::function<bool ()> enModoJuego)` | Constructor: crea el vigilante de archivos y se suscribe al bus de eventos para que la creación, el borrado, la reubicación o el cambio de componentes marquen la escena con cambios sin guardar, o como editada durante la depuración si hay simulación fuera del modo juego; ignora los eventos durante la carga. |
| `~RastreadorCambiosEscena()` | Destructor: cancela la suscripción al bus de eventos y limpia la bandera de cambios del vigilante. |
| `GuardCarga guardCarga()` | Devuelve una guarda de carga sobre la bandera propia. |
| `VigilanteEscenaExterna * vigilante()` | Devuelve el vigilante de cambios externos de la escena. |
| `const VigilanteEscenaExterna * vigilante() const` | Devuelve el vigilante de cambios externos de la escena en modo de solo lectura. |
| `bool actualizarFrame(float dt,bool enSimulacion,bool gizmoEnUso,std::size_t tamUndo,SceneRegistry * registry,ListaDE<GameObject * > * objetos)` | Evalúa una vez por frame si hay cambios (gizmo en uso, cambio en el tamaño del historial de deshacer u objetos marcados), registrándolos como cambios sin guardar o como edición en depuración según haya simulación, y consulta el vigilante en disco. Devuelve `true` si hay que recargar la escena de inmediato; durante la simulación deja la recarga marcada para más tarde. |
| `void configurarDisco(const std::string & directorioMemory,const std::string & rutaEscenaTxt,const std::string & directorioEscena)` | Configura las rutas que vigila el vigilante (carpeta `Memory`, archivo de la escena y su carpeta) y reinicia los cambios sin guardar y la marca de recarga externa. |
| `void registrarGuardado(std::size_t tamUndo)` | Registra que la escena se guardó: limpia los cambios sin guardar, marca el disco como sincronizado, anula la marca de recarga externa y las marcas de edición y guarda el tamaño actual del historial. |
| `void registrarCarga(std::size_t tamUndo)` | Registra que la escena se cargó: limpia las marcas de edición y guarda el tamaño actual del historial. |
| `void registrarRecarga()` | Registra que la escena se recargó desde disco: limpia los cambios sin guardar, marca el disco como sincronizado y anula la marca de recarga externa. |
| `bool tieneCambiosSinGuardar() const` | Indica si la escena tiene cambios sin guardar según el vigilante. |
| `void fijarCambiosSinGuardar(bool dirty)` | Marca o desmarca la escena con cambios sin guardar en el vigilante. |
| `void limpiarBanderaDirty()` | Limpia la bandera de cambios del vigilante. |
| `bool recargaExternaPendiente() const` | Indica si quedó marcada una recarga desde disco detectada durante la simulación, a realizar al detenerla. |
| `void setRecargaExternaPendiente(bool v)` | Fija la marca de recarga externa desde disco. |
| `bool cambiosAntesDeSimulacion() const` | Indica si había cambios sin guardar antes de iniciar la simulación. |
| `void setCambiosAntesDeSimulacion(bool v)` | Fija si había cambios sin guardar antes de iniciar la simulación. |
| `bool edicionEnDepuracion() const` | Indica si se editó la escena durante la simulación en modo depuración. |
| `void setEdicionEnDepuracion(bool v)` | Fija si se editó la escena durante la simulación en modo depuración. |
| `std::size_t ultimoTamUndo() const` | Devuelve el último tamaño registrado del historial de deshacer. |
| `void setUltimoTamUndo(std::size_t v)` | Fija el último tamaño registrado del historial de deshacer. |

#### `class RastreadorCambiosEscena::GuardCarga`

Guarda RAII que pone a `true` la bandera de carga de escena durante su vida y restaura el valor anterior al destruirse; solo se puede mover.

| Función | Descripción |
|---|---|
| `explicit GuardCarga(bool * b)` | Constructor: si la bandera no es nula, guarda su valor y la pone a `true`. |
| `~GuardCarga()` | Destructor: restaura el valor anterior de la bandera si la guarda la controla. |
| `GuardCarga(const GuardCarga &) = delete` | Constructor de copia eliminado: `GuardCarga` no se puede copiar. |
| `GuardCarga & operator =(const GuardCarga &) = delete` | Operador de asignación por copia eliminado: `GuardCarga` no se puede copiar. |
| `GuardCarga(GuardCarga && otro)` | Constructor de movimiento: toma el control de la bandera de `otro`, que deja de restaurarla. |
| `GuardCarga & operator =(GuardCarga &&) = delete` | Operador de asignación por movimiento eliminado: `GuardCarga` no se puede reasignar. |

### [`Scenes/Editor/RastreadorCambiosEscena.cpp`](../../FunshiEngineGL/src/Scenes/Editor/RastreadorCambiosEscena.cpp)

#### Funciones libres e internas

| Función | Descripción |
|---|---|
| `bool hayAlgunObjetoDirty(SceneRegistry * registry,ListaDE<GameObject * > * objetos)` | Indica si la raíz o algún objeto de la lista tiene la marca de modificado. |

### [`Scenes/Editor/RayoPantalla.h`](../../FunshiEngineGL/src/Scenes/Editor/RayoPantalla.h)

#### `struct Rayo`

Rayo en coordenadas del mundo con origen y dirección unitaria; lo usan el picking de objetos, el pintado de tiles y el arrastre de archivos para saber qué hay bajo el ratón.

#### Funciones libres e internas

| Función | Descripción |
|---|---|
| `bool desdePixel(float x,float y,float ancho,float alto,const glm::mat4 & vista,const glm::mat4 & proyeccion,Rayo & salida)` | Calcula en `salida` el rayo que pasa por el píxel (`x`, `y`) de una pantalla de `ancho` × `alto` con origen arriba a la izquierda, desproyectando los planos cercano y lejano con la inversa de proyección por vista. Devuelve `false` si la pantalla está vacía, la matriz es singular o la dirección es nula. |
| `bool cortarPlano(const Rayo & rayo,const glm::vec3 & normal,float distancia,glm::vec3 & punto)` | Calcula en `punto` la intersección del rayo con el plano `dot(normal, p) = distancia`. Devuelve `false` si el rayo es paralelo al plano o el corte queda detrás del origen. |

### [`Scenes/Editor/ReglasSimulacion.h`](../../FunshiEngineGL/src/Scenes/Editor/ReglasSimulacion.h)

#### Funciones libres e internas

| Función | Descripción |
|---|---|
| `inline bool debeRestaurarSnapshotAlDetener(bool eraModoJuego,bool cambioDeEscena)` | Indica si al detener la simulación se restaura la instantánea tomada al iniciarla; devuelve siempre `true`, tanto en modo juego como en modo depuración y con o sin cambio de escena. |

### [`Scenes/Editor/SeleccionMultiple.h`](../../FunshiEngineGL/src/Scenes/Editor/SeleccionMultiple.h)

#### Funciones libres e internas

| Función | Descripción |
|---|---|
| `template<typename T> bool contiene(const std::vector<T> & lista,const T & valor)` | Indica si la lista contiene el valor. |
| `template<typename T> void agregar(std::vector<T> & lista,const T & valor)` | Agrega el valor al final de la lista si no está ya incluido. |
| `template<typename T> bool quitar(std::vector<T> & lista,const T & valor)` | Quita el valor de la lista. Devuelve `true` si estaba. |
| `template<typename T> bool alternar(std::vector<T> & lista,const T & valor)` | Quita el valor si está o lo agrega al final si no está. Devuelve `true` si quedó agregado. |
| `template<typename T> std::vector<T> calcularRango(const std::vector<T> & ordenVisible,const T & ancla,const T & destino)` | Devuelve los elementos de `ordenVisible` entre `ancla` y `destino`, ambos incluidos y en orden visible; si el ancla no está devuelve solo el destino, y si el destino no está devuelve una lista vacía. |
| `template<typename T,typename EsDescendienteFn> std::vector<T> filtrarRaices(const std::vector<T> & seleccion,EsDescendienteFn && esDescendiente)` | Devuelve los elementos de la selección que no descienden de otro elemento seleccionado, sin repetir, según la función `esDescendiente`. |

### [`Scenes/Editor/TransicionViewport.h`](../../FunshiEngineGL/src/Scenes/Editor/TransicionViewport.h)

#### `struct TransicionViewport::RectViewport`

Rectángulo de un viewport en píxeles (posición y tamaño) usado en la transición entre el panel de escena y la pantalla completa.

| Función | Descripción |
|---|---|
| `bool valido() const` | Indica si el rectángulo tiene ancho y alto mayores que 1 píxel. |

#### Funciones libres e internas

| Función | Descripción |
|---|---|
| `inline float smoothstep(float t)` | Aplica la curva smoothstep al valor recortado a [0, 1]; devuelve 0 si el valor no es finito. |
| `inline float avanzar(float actual,float objetivo,float dt,float duracion=kDuracionSeg)` | Avanza el progreso de la transición desde `actual` hacia `objetivo` (ambos recortados a [0, 1]) a una velocidad de `dt / duracion`, sin pasarse. Con valores no finitos o una duración no positiva salta al objetivo; con `dt` no positivo no avanza. |
| `inline RectViewport interpolar(const RectViewport & panel,const RectViewport & completo,float t)` | Interpola entre el rectángulo del panel y el de pantalla completa según `t` suavizado con smoothstep. |
| `inline bool enCurso(float t)` | Indica si la transición está en curso, es decir, si `t` es finito y está estrictamente entre 0 y 1. |

### [`Scenes/Editor/VentanaAccionesJuegoGUI.h`](../../FunshiEngineGL/src/Scenes/Editor/VentanaAccionesJuegoGUI.h)

#### Funciones libres e internas

| Función | Descripción |
|---|---|
| `void dibujar(bool & abierta,MapaAccionesJuego & mapa,const std::function<bool ()> & guardar,const std::function<void (const std::string &)> & mostrarMensaje)` | Dibuja la ventana de acciones de juego: preajustes (FPS, plataformas, vista cenital) que se aplican y guardan al pulsarlos, botón de guardar y la lista editable de acciones con su nombre, tipo (digital o eje) y asignaciones de dispositivo, código, componente y escala, incluida la captura de teclas. No hace nada si la ventana está cerrada. |

### [`Scenes/Editor/VentanaGitGUI.h`](../../FunshiEngineGL/src/Scenes/Editor/VentanaGitGUI.h)

#### `class VentanaGit`

Ventana "Git del proyecto" del editor: activa un repositorio, guarda versiones, configura el autor, conecta con un remoto o crea uno en GitHub, sube, trae cambios y muestra el historial. Las operaciones de git se ejecutan en el hilo de `ControlVersiones::ServicioGit` y la ventana muestra el último estado leído.

| Función | Descripción |
|---|---|
| `void fijarProyecto(const std::string & carpeta,const std::string & nombre)` | Asocia la ventana a la carpeta y el nombre del proyecto abierto; si cambian, actualiza la carpeta del servicio git y reinicia el estado y los campos de la ventana. |
| `void fijarGuardarProyecto(std::function<void ()> guardar)` | Asigna la función que guarda la escena y el proyecto antes de guardar una versión. |
| `void dibujar(bool & abierta,bool jugando,const std::function<void (const std::string &)> & mostrarMensaje)` | Dibuja la ventana si está abierta: solicita el estado inicial al servicio git, avisa una vez del resultado de cada operación terminada y muestra el estado del repositorio con los controles de cada operación, deshabilitados mientras el servicio está ocupado; con `jugando` no permite guardar ni traer cambios. |

### [`Scenes/Editor/VentanaGitGUI.cpp`](../../FunshiEngineGL/src/Scenes/Editor/VentanaGitGUI.cpp)

#### Funciones libres e internas

| Función | Descripción |
|---|---|
| `void recortar(std::string & s)` | Quita los saltos de línea, retornos de carro y espacios del final de la cadena. |
| `void filaDato(const char * label,const char * valor)` | Dibuja una fila con una etiqueta y su valor como texto. |

### [`Scenes/Editor/VentanaRendimientoGUI.h`](../../FunshiEngineGL/src/Scenes/Editor/VentanaRendimientoGUI.h)

#### Funciones libres e internas

| Función | Descripción |
|---|---|
| `void dibujar(bool & abierta,ConfigRendimiento & config,const std::function<bool ()> & guardar,const std::function<void (const std::string &)> & mostrarMensaje)` | Dibuja la ventana de rendimiento: selector de perfil (bajo, medio, alto o personalizado), botones para guardar y restaurar valores por defecto y secciones con las opciones de dibujado, sombras, LOD, impostores, animación fuera de cámara, física y capas de colisión. No hace nada si la ventana está cerrada. |

### [`Scenes/Editor/VentanaRendimientoGUI.cpp`](../../FunshiEngineGL/src/Scenes/Editor/VentanaRendimientoGUI.cpp)

#### Funciones libres e internas

| Función | Descripción |
|---|---|
| `void sinEfecto()` | Dibuja junto al control anterior la marca "(sin efecto)" que indica que esa opción de rendimiento no tiene efecto en el motor. |
| `bool editarCapas(ConfigRendimiento::Fisica & f)` | Dibuja la sección de capas de colisión: el nombre de cada capa y la matriz triangular de casillas que indica qué pares de capas colisionan, con botones para agregar y quitar capas. Devuelve `true` si algo cambió. |

### [`Scenes/Editor/VistaEscena.h`](../../FunshiEngineGL/src/Scenes/Editor/VistaEscena.h)

#### `struct VistaEscena`

Zona de la pantalla donde se ve la escena (el panel de vista de escena o la ventana completa) con su posición, tamaño y si el ratón está sobre la escena; la usan las herramientas que trabajan con el ratón sobre la escena.

| Función | Descripción |
|---|---|
| `bool valida() const` | Indica si la vista tiene ancho y alto mayores que 1 píxel. |
| `float aspecto() const` | Devuelve la proporción ancho/alto de la vista. |

### [`Scenes/Editor/Zoom2D.h`](../../FunshiEngineGL/src/Scenes/Editor/Zoom2D.h)

#### Funciones libres e internas

| Función | Descripción |
|---|---|
| `inline float aplicar(float orthoSize,float yoffset)` | Calcula el nuevo tamaño ortográfico de la cámara 2D al hacer zoom con la rueda, multiplicándolo por 0.9 elevado al desplazamiento y limitándolo a [0.1, 200]. Con desplazamiento 0, entradas no finitas o tamaño no positivo devuelve el valor actual. |

## Scenes/Indice

Escenas disponibles para un juego en marcha (Play en el editor o juego exportado) y cambio de escena pedido por los scripts. `CatalogoEscenasJuego` construye la lista de escenas con sus archivos y cámara activa desde el índice del proyecto o desde `Escenas.json` del juego exportado, y `CambioEscenaJuego` registra la escena abierta y el pedido de cambio para el final del cuadro; ninguno depende de OpenGL ni del editor.

### [`Scenes/Indice/CambioEscenaJuego.h`](../../FunshiEngineGL/src/Scenes/Indice/CambioEscenaJuego.h)

#### `class CambioEscenaJuego`

Estado de las escenas de un juego en marcha: catálogo, escena inicial, escena abierta y el cambio pedido para el final del cuadro. Solo acepta el primer pedido de cada cuadro (los siguientes devuelven `false` y se informan por `std::cerr`) y puede consultar una función de disponibilidad antes de aceptar una escena.

| Función | Descripción |
|---|---|
| `void fijarDisponible(Disponible disponible)` | Registra la función que indica si una escena del catálogo se puede abrir (por ejemplo, si tiene archivos guardados). |
| `void iniciar(CatalogoEscenasJuego::Catalogo catalogo)` | Empieza un juego con el catálogo dado: la escena abierta e inicial es `catalogo.actual` y se descarta cualquier pedido. |
| `void terminar()` | Termina el juego vaciando catálogo, escenas inicial y abierta y el pedido en espera. |
| `bool enJuego() const` | Devuelve `true` si hay un juego en marcha. |
| `bool solicitar(const std::string & nombreOId)` | Pide pasar al final del cuadro a la escena indicada por nombre (sin distinguir mayúsculas) o id; sirve también la escena abierta para recargarla. Devuelve `false`, informando el motivo por `std::cerr`, si no hay juego, la escena no existe, ya hay un pedido en el cuadro o no está disponible. |
| `bool solicitarIndice(int indice)` | Pide pasar a la escena de la posición `indice` del catálogo. Devuelve `false` si el índice está fuera de rango o el pedido se rechaza. |
| `bool recargar()` | Pide volver a cargar la escena abierta desde el principio. Devuelve `false` si no hay escena abierta o el pedido se rechaza. |
| `bool hayPendiente() const` | Devuelve `true` si hay un cambio de escena pedido. |
| `std::string tomarPendiente()` | Devuelve el id de la escena pedida (vacío si no hay) y borra el pedido. |
| `void fijarActual(const std::string & id)` | Registra el id de la escena que quedó abierta. |
| `const CatalogoEscenasJuego::Catalogo & catalogo() const` | Devuelve el catálogo de escenas del juego. |
| `const std::string & inicioId() const` | Devuelve el id de la escena con la que empezó el juego. |
| `const std::string & actualId() const` | Devuelve el id de la escena abierta. |
| `const std::string & actualNombre() const` | Devuelve el nombre de la escena abierta, o una cadena vacía si no hay. |
| `int actualIndice() const` | Devuelve la posición de la escena abierta en el catálogo, o -1 si no hay. |
| `int cantidad() const` | Devuelve la cantidad de escenas del catálogo. |
| `const std::string & nombre(int indice) const` | Devuelve el nombre de la escena en la posición `indice`, o una cadena vacía si está fuera de rango. |
| `const std::string & nombreDe(const std::string & id) const` | Devuelve el nombre de la escena con ese id, o una cadena vacía si no existe. |
| `bool existe(const std::string & nombreOId) const` | Devuelve `true` si hay una escena con ese nombre (sin distinguir mayúsculas) o id. |

### [`Scenes/Indice/CatalogoEscenasJuego.h`](../../FunshiEngineGL/src/Scenes/Indice/CatalogoEscenasJuego.h)

#### `struct CatalogoEscenasJuego::Escena`

Escena del catálogo de juego: id, nombre, ruta del índice de objetos, carpeta de objetos e id de la cámara activa (-1 si no hay).

#### `struct CatalogoEscenasJuego::Catalogo`

Lista de escenas de un juego y el id de la escena abierta.

#### Funciones libres e internas

| Función | Descripción |
|---|---|
| `const Escena * porId(const Catalogo & catalogo,const std::string & id)` | Devuelve la escena con ese id, o `nullptr` si no existe. |
| `const Escena * actual(const Catalogo & catalogo)` | Devuelve la escena abierta del catálogo, o `nullptr`. |
| `const Escena * buscar(const Catalogo & catalogo,const std::string & nombreOId)` | Busca una escena por nombre sin distinguir mayúsculas y, si no la encuentra, por id exacto; devuelve `nullptr` si no hay coincidencia. |
| `Catalogo desdeIndice(const IndiceEscenas::Indice & indice,const std::string & actual,const std::map<std::string,int> & camaras,std::string (* prefijoAbsoluto)(const std::string & proyecto,const std::string & relativo),const std::string & proyecto)` | Construye el catálogo de un proyecto del editor a partir de su índice: para cada escena calcula con `prefijoAbsoluto` las rutas de su índice de objetos y carpeta y toma su cámara activa de `camaras`. |
| `nlohmann::json exportadoAJson(const IndiceEscenas::Indice & indice,const std::map<std::string,int> & camaras)` | Devuelve el JSON de `Escenas.json` de un juego exportado: número de formato, id de la escena inicial y la lista de escenas con id, nombre y cámara activa. |
| `bool leerExportado(const std::string & carpetaScenes,Catalogo & out,std::string & error)` | Lee las escenas de un juego exportado desde `Escenas.json` en `carpetaScenes` (o, si no existe, una única escena desde `Scene.db`), descartando entradas con id inválido o sin nombre, y deja abierta la escena inicial. Devuelve `false` con el motivo en `error` si no hay escenas usables o el JSON es ilegible. |

### [`Scenes/Indice/CatalogoEscenasJuego.cpp`](../../FunshiEngineGL/src/Scenes/Indice/CatalogoEscenasJuego.cpp)

#### Funciones libres e internas

| Función | Descripción |
|---|---|
| `std::string minusculas(std::string s)` | Devuelve la cadena convertida a minúsculas. |
| `bool idValido(const std::string & id)` | Devuelve `true` si el id tiene entre 1 y 32 caracteres, todos alfanuméricos, `-` o `_`. |
| `std::string conBarra(const std::string & ruta)` | Devuelve la ruta terminada en `/`, agregándola si no termina ya en `/` o `\`; una ruta vacía se devuelve igual. |
| `std::string textoDe(const nlohmann::json & j,const char * clave)` | Devuelve el valor de texto de la clave en el objeto JSON, o una cadena vacía si falta o no es texto. |
| `int camaraDe(const std::map<std::string,int> & camaras,const std::string & id)` | Devuelve la cámara activa registrada para la escena `id`, o -1 si no hay. |

## Scenes/Juego

Servicios de la escena de juego compartidos entre el modo Play del editor y el runtime exportado. Gestiona las cámaras activa y de edición, la cola de compilación de scripts con sus avisos de progreso, la sincronización de las propiedades globales de escena con iluminación y física, y la interfaz de juego: interfaces web, HUD nativo, conversión de Canvas a widgets y ubicación y entrada de Canvas en modo cámara y mundo.

### [`Scenes/Juego/AplicadorPropiedadesEscena.h`](../../FunshiEngineGL/src/Scenes/Juego/AplicadorPropiedadesEscena.h)

#### `class AplicadorPropiedadesEscena`

Sincroniza las propiedades globales de la raíz de la escena con los sistemas del juego: color de fondo 2D, luz ambiente en `LightSystem` y gravedad en `PhysicsEngine`. Recuerda la última gravedad aplicada para no volver a fijarla mientras no cambien la escena, el motor físico o el valor.

| Función | Descripción |
|---|---|
| `PropiedadesEscena * propiedades(SceneRegistry * registry) const` | Devuelve el componente `PropiedadesEscena` de la raíz de `registry`, o `nullptr` si no existe. |
| `void colorFondo(SceneRegistry * registry,DimensionProyecto dimension,const Apariencia & apariencia,float out[3]) const` | Escribe en `out` el color de fondo: en proyectos 2D cuyas propiedades de escena definen un fondo propio usa ese color; en otro caso, el fondo efectivo de la `Apariencia`. |
| `void aplicar(SceneRegistry * registry,LightSystem & lightSystem,PhysicsEngine * physics)` | Aplica la luz ambiente de las propiedades de escena a `lightSystem` y, si hay motor físico, fija la gravedad solo cuando cambian el motor, las propiedades o el vector de gravedad respecto de la última aplicación. No hace nada si la raíz no tiene propiedades. |
| `void reiniciarCache()` | Olvida el motor físico, las propiedades y la gravedad sincronizados, de modo que la próxima llamada a `aplicar` vuelve a fijar la gravedad. |

### [`Scenes/Juego/CameraFrameSafety.h`](../../FunshiEngineGL/src/Scenes/Juego/CameraFrameSafety.h)

#### Funciones libres e internas

| Función | Descripción |
|---|---|
| `inline CameraComponent * validarCamara(const SceneRegistry * escena,GameObject * propietario,CameraComponent * camara)` | Devuelve `camara` solo si la escena contiene a `propietario` y el `CameraComponent` de ese objeto es exactamente `camara`; en cualquier otro caso, o si algún argumento es nulo, devuelve `nullptr`. |

### [`Scenes/Juego/Canvas3D.h`](../../FunshiEngineGL/src/Scenes/Juego/Canvas3D.h)

#### `enum Canvas3D::Modo`

Modo de dibujo de un Canvas: `Pantalla` (superpuesto a la vista), `Camara` (en un plano delante de una cámara) o `Mundo` (en el plano XY local de su objeto).

#### `struct Canvas3D::Impacto`

Intersección del rayo del ratón con un Canvas 3D: el objeto Canvas, el píxel (`x`, `y`) de su superficie y la distancia `t` a lo largo del rayo.

#### Funciones libres e internas

| Función | Descripción |
|---|---|
| `int modoDe(GameObject & canvas)` | Devuelve el modo del componente `Canvas` del objeto; `Pantalla` si no tiene Canvas o el valor guardado no es `Camara` ni `Mundo`. |
| `std::vector<GameObject * > recolectarPantalla(ListaDE<GameObject * > * objetos,SceneRegistry * registro=nullptr)` | Devuelve los Canvas raíz de la escena en modo `Pantalla`, en el orden de dibujo de `RecolectorCanvas`. Con `registro` (el dueño de `objetos`) recorre su vista de `Canvas`. |
| `std::vector<GameObject * > recolectar(ListaDE<GameObject * > * objetos,SceneRegistry * registro=nullptr)` | Devuelve los Canvas raíz de la escena que se dibujan en 3D (modos `Camara` y `Mundo`), en el orden de dibujo de `RecolectorCanvas`. Con `registro` (el dueño de `objetos`) recorre su vista de `Canvas`. |
| `void recolectarPorModo(ListaDE<GameObject * > * objetos,std::vector<GameObject * > & pantalla,std::vector<GameObject * > & escena,SceneRegistry * registro=nullptr)` | Hace una sola recolección de `RecolectorCanvas` y la reparte con una partición estable: `pantalla` recibe los Canvas en modo `Pantalla` y `escena` los de `Camara` y `Mundo`, en el mismo orden que `recolectarPantalla` y `recolectar`. Reemplaza el contenido de ambos vectores y conserva su capacidad. Con `registro` (el dueño de `objetos`) recorre su vista de `Canvas`. |
| `GameObject * camaraDe(GameObject & canvas,ListaDE<GameObject * > * objetos,GameObject * camaraJuego)` | Devuelve el objeto cuyo nombre coincide con la cámara indicada en el Canvas y que tiene `CameraComponent`; si el Canvas no nombra ninguna o no se encuentra, devuelve `camaraJuego`. |
| `void tamano(GameObject & canvas,float anchoVista,float altoVista,float & ancho,float & alto)` | Calcula el tamaño en píxeles de la superficie del Canvas: la resolución de referencia (mínimo 1) en modo `Mundo` y el tamaño de la vista en los demás modos. |
| `bool plano(GameObject & canvas,GameObject * camara,float anchoVista,float altoVista,PlanoCanvas & salida)` | Calcula en `salida` el plano del Canvas en el mundo: en modo `Mundo` a partir de la transformación global del objeto y en modo `Camara` delante de la cámara, a la distancia del Canvas y no más cerca que el plano cercano. Devuelve `false` si falta el Canvas, la cámara o la transformación, el tamaño es vacío o el plano no es válido. |
| `void ordenarImpactos(std::vector<Impacto> & impactos)` | Ordena de forma estable los impactos: primero los de Canvas en modo `Camara` y, dentro de cada grupo, de menor a mayor distancia. |
| `std::vector<Impacto> impactos(const std::vector<GameObject * > & canvases,ListaDE<GameObject * > * objetos,GameObject * camaraJuego,const GameObject * soloCamara,const glm::vec3 & origen,const glm::vec3 & direccion,float anchoVista,float altoVista)` | Devuelve los Canvas de `canvases` que corta el rayo, ya ordenados. Los de modo `Camara` usan su cámara o `camaraJuego` y, si se indica `soloCamara`, solo cuentan los de esa cámara; se descartan los impactos más lejanos que el colisionador más cercano. |
| `float distanciaColisionador(ListaDE<GameObject * > * objetos,const glm::vec3 & origen,const glm::vec3 & direccion)` | Devuelve la distancia por el rayo al colisionador de esfera, cápsula o cubo más cercano, tratados como cajas alineadas a sus ejes locales e ignorando los objetos que pertenecen a un Canvas. Devuelve el máximo de `float` si no corta ninguno. |

### [`Scenes/Juego/Canvas3D.cpp`](../../FunshiEngineGL/src/Scenes/Juego/Canvas3D.cpp)

#### Funciones libres e internas

| Función | Descripción |
|---|---|
| `bool cortarCaja(const glm::vec3 & o,const glm::vec3 & d,const glm::vec3 & min,const glm::vec3 & max,float & t)` | Calcula la intersección de un rayo con una caja alineada a los ejes en el espacio de la caja mediante el método de franjas. Devuelve `false` si no hay corte; si hay, deja en `t` la distancia de entrada, o 0 si el origen está dentro. |

### [`Scenes/Juego/CapaInterfazJuego.h`](../../FunshiEngineGL/src/Scenes/Juego/CapaInterfazJuego.h)

#### `class CapaInterfazJuego`

Capa de HUD del juego compartida entre el modo Play del editor y el runtime exportado: gestiona las interfaces web (mediante `OverlayInterfaces`), el HUD nativo de Canvas en modo Pantalla y de `InterfazGrafica`, y los Canvas 3D proyectados desde la cámara activa. Reparte la entrada del ratón y los toques entre las capas, aplica márgenes seguros y el simulador de teléfono, y dibuja con un `UIRenderer` propio.

| Función | Descripción |
|---|---|
| `CapaInterfazJuego(Rendering::Backend::IRenderBackend & backend,TextureManager * textureManager)` | Crea el `UIRenderer` sobre el backend de render y le asigna el gestor de texturas. |
| `~CapaInterfazJuego()` | Descarga todas las vistas web de las interfaces. |
| `void actualizarNativa(ListaDE<GameObject * > * objetos,bool habilitada,bool esEditor,const SimuladorTelefonoGUI * simuladorTelefono,CameraComponent * camaraActiva,GameObject * objetoCamaraActiva,const InputScripts * inputScripts=nullptr,SceneRegistry * registro=nullptr)` | Recolecta los Canvas de pantalla, los Canvas 3D y las `InterfazGrafica` activas y, si está habilitada, construye la entrada de interfaz desde ImGui (con el simulador de teléfono o los márgenes seguros) y los toques. Reparte la entrada de arriba hacia abajo entre interfaces y Canvas, sincroniza el estado de las capas web y actualiza los Canvas 3D. Con `registro`, el dueño de `objetos`, los Canvas salen de su vista de `Canvas`. |
| `void actualizarCanvas3D(ListaDE<GameObject * > * objetos,const EntradaUI & entrada,Vec2UI raton,float anchoVista,float altoVista,bool capturado,CameraComponent * camaraActiva,GameObject * objetoCamaraActiva)` | Construye y distribuye los Canvas 3D con su tamaño y, si el ratón no fue capturado por otra capa, lanza un rayo desde la cámara activa para entregar la entrada en píxeles locales a cada Canvas impactado en orden; los demás reciben una entrada bloqueada. |
| `void pintarNativa(ListaDE<GameObject * > * objetos,bool habilitada,bool esEditor,const SimuladorTelefonoGUI * simuladorTelefono,SceneRegistry * registro=nullptr)` | Si está habilitada, dibuja en la lista de primer plano de ImGui los Canvas de pantalla y las capas nativas activas de cada `InterfazGrafica` (resolviendo los marcadores `{{...}}` con su estado), dentro de la pantalla del simulador de teléfono o de los márgenes seguros. Con `registro`, el dueño de `objetos`, los Canvas salen de su vista de `Canvas`. |
| `void pintarWebHud(ListaDE<GameObject * > * objetos,float deltaTime,bool recibeInput)` | Dibuja el HUD web de las interfaces de la escena y les entrega la entrada si `recibeInput` es verdadero. |
| `void pintarVistaPreviaEditor(GameObject * seleccionado,bool modoJuego,float deltaTime,const char * nombreVentana)` | Muestra en la ventana del editor la vista previa web de la interfaz del objeto seleccionado; en modo juego no comparte el estado de interfaces. |
| `bool ratonSobreInterfazNativa() const` | Indica si el ratón está sobre algún elemento de un Canvas de pantalla, un Canvas 3D o una `InterfazGrafica` interactiva. |
| `void tecla(int key,int action)` | Reenvía una tecla GLFW a la interfaz web que tiene el foco. |
| `void descargarHud()` | Descarga solo las vistas web del HUD. |
| `void limpiarEstadoSimulacion()` | Vacía el estado de interfaces, las vistas web, las listas recolectadas y las texturas del renderizador, y activa la espera de liberación del puntero. |
| `void vaciar()` | Descarga las vistas web, vacía las listas recolectadas y las texturas del renderizador y desactiva la espera de liberación del puntero. |
| `void filtrarEntradaTrasCambioEscena(EntradaUI & entrada)` | Mientras se espera la liberación del puntero tras un cambio de escena, anula las pulsaciones y clics de la entrada; la espera termina en el primer cuadro sin ningún botón ni toque pulsado. |
| `bool esperandoLiberacionPuntero() const` | Indica si se está esperando que se suelte el puntero tras un cambio de escena. |
| `UIRenderer * uiRenderer()` | Devuelve el `UIRenderer` de la capa. |
| `EstadoInterfaces & estadoInterfaces()` | Devuelve una referencia modificable al estado compartido de las interfaces. |
| `const EstadoInterfaces & estadoInterfaces() const` | Devuelve una referencia constante al estado compartido de las interfaces. |
| `const std::vector<GameObject * > & canvases3D() const` | Devuelve los Canvas 3D recolectados en la última actualización. |
| `void setMargenesSeguros(float izquierda,float derecha,float arriba,float abajo)` | Fija los márgenes seguros; los valores negativos se toman como 0. |

#### `struct CapaInterfazJuego::MargenesSeguros`

Márgenes seguros de la pantalla (izquierda, derecha, arriba, abajo) en píxeles que el HUD nativo respeta fuera del editor.

### [`Scenes/Juego/CompiladorScriptsEscena.h`](../../FunshiEngineGL/src/Scenes/Juego/CompiladorScriptsEscena.h)

#### `class CompiladorScriptsEscena`

Cola de compilación de los scripts de la escena en dos fases por cuadro (mostrar el nombre del script y luego compilarlo) con el progreso y los resultados de carga, y temporizadores de los avisos de progreso y resultado de la barra de estado. Se suscribe al `EventBus` de la escena para descartar entradas de objetos o componentes eliminados.

| Función | Descripción |
|---|---|
| `GameObject * resolverEntradaValida(const CargaPendiente & item,ListaDE<GameObject * > * objs) const` | Devuelve el objeto dueño de la entrada si sigue existiendo (resuelto por handle en el registro o buscándolo en `objs`) y aún contiene el script; en otro caso devuelve `nullptr`. |
| `bool avanzarHastaSiguienteValido(ListaDE<GameObject * > * objs)` | Avanza el índice de la cola descartando las entradas cuyo dueño o script dejaron de ser válidos; devuelve `true` si queda una entrada válida en la posición actual. |
| `void invalidarPorObjeto(ObjetoHandle handle)` | Vacía las entradas de la cola cuyo dueño tiene el handle dado. |
| `void invalidarComponentesMuertos(ObjetoHandle handle)` | Vacía las entradas de la cola (de un objeto si `handle` es válido, o de todos) cuyo dueño dejó de existir o de contener el script. No hace nada sin registro vinculado. |
| `void descartarColaSinDesreferenciar()` | Vacía la cola y reinicia el índice, la fase, el indicador de compilación en curso y el nombre del script actual sin acceder a los scripts encolados. |
| `CompiladorScriptsEscena() = default` | Constructor por defecto: sin escena vinculada y con la cola vacía. |
| `~CompiladorScriptsEscena()` | Cancela la suscripción a eventos mediante `desvincularEscena`. |
| `CompiladorScriptsEscena(const CompiladorScriptsEscena &) = delete` | Constructor de copia eliminado: `CompiladorScriptsEscena` no se puede copiar. |
| `CompiladorScriptsEscena & operator =(const CompiladorScriptsEscena &) = delete` | Operador de asignación por copia eliminado: `CompiladorScriptsEscena` no se puede copiar. |
| `void vincularEscena(SceneRegistry * registry,EventBus * events)` | Vincula el registro y el bus de eventos de la escena y se suscribe a los eventos de escena vaciada, objeto eliminado y cambio de estructura de componentes para invalidar entradas de la cola. |
| `void desvincularEscena()` | Cancela la suscripción al bus de eventos y olvida el registro y el bus. |
| `void encolarIniciales(ListaDE<GameObject * > * objs,bool inmediato=false)` | Recorre los scripts de la escena que necesitan compilarse: carga en el mismo cuadro los que están en caché (o todos si `inmediato` es verdadero) y encola el resto con la carga aplazada. Reinicia los contadores y resultados y deja la compilación en curso si quedan entradas válidas. Mientras dura la llamada mantiene abierta una `CacheArtefactosCpp::SesionHuellas`, de modo que la consulta de caché y la carga de todas las instancias de un fuente comparten una sola huella de includes. |
| `void procesar(ListaDE<GameObject * > * objs,bool enSimulacion,bool esRuntimeExportado=false)` | Fuera de simulación vacía la cola. En simulación, con la cola vacía busca scripts que necesiten compilarse (salvo en el runtime exportado); con entradas alterna por cuadro entre publicar el nombre del script actual y cargarlo, registrando el resultado y avanzando a la siguiente entrada válida. Cada paso mantiene abierta una `CacheArtefactosCpp::SesionHuellas` solo mientras dura la llamada. |
| `void limpiarCola(ListaDE<GameObject * > * objs=nullptr)` | Quita el aplazamiento de carga de los scripts aún encolados que siguen siendo válidos y vacía la cola. |
| `void descargarTodos(ListaDE<GameObject * > * objs)` | Vacía la cola, limpia todas las interfaces Kotlin y libera el comportamiento de cada `Script` de los objetos de la escena. |
| `void notificarInicioPlay()` | Muestra el aviso de progreso durante el tiempo mínimo `kOverlayProgresoMin` y marca que al terminar debe mostrarse el resultado. |
| `void actualizarOverlay(float dt)` | Actualiza los temporizadores de los avisos: mantiene visible el progreso mientras hay compilación en curso, al terminar lo oculta pasado el tiempo mínimo y muestra el resultado durante `kOverlayResultadoSeg` segundos. |
| `bool enCurso() const` | Indica si hay una compilación de scripts en curso. |
| `bool colaVacia() const` | Indica si la cola de compilación está vacía. |
| `const std::string & cargaActual() const` | Devuelve la ruta del script que se está procesando. |
| `std::size_t cargaHecha() const` | Devuelve la cantidad de scripts ya cargados en la tanda actual. |
| `std::size_t cargaTotal() const` | Devuelve la cantidad total de scripts de la tanda actual. |
| `const std::vector<ScriptRuntime::ResultadoCarga> & resultados() const` | Devuelve los resultados de carga de la tanda actual. |
| `bool overlayProgresoVisible() const` | Indica si debe mostrarse el aviso de progreso de compilación. |
| `bool overlayResultadoVisible() const` | Indica si debe mostrarse el aviso de resultado de compilación. |

#### `struct CompiladorScriptsEscena::CargaPendiente`

Entrada de la cola de compilación: puntero al `Script`, handle del objeto dueño y puntero al dueño usado cuando no hay handle válido.

#### `enum CompiladorScriptsEscena::FaseCarga`

Fase de procesamiento del script actual de la cola: `Mostrar` (publica su nombre) o `Compilar` (lo carga).

### [`Scenes/Juego/CompiladorScriptsEscena.cpp`](../../FunshiEngineGL/src/Scenes/Juego/CompiladorScriptsEscena.cpp)

#### Funciones libres e internas

| Función | Descripción |
|---|---|
| `bool objetoContieneScript(GameObject * owner,const Script * script)` | Indica si la lista de componentes de `owner` contiene exactamente el componente `script`; devuelve `false` si alguno es nulo o el objeto no tiene componentes. |

### [`Scenes/Juego/GestorCamarasEscena.h`](../../FunshiEngineGL/src/Scenes/Juego/GestorCamarasEscena.h)

#### `class GestorCamarasEscena`

Gestor de cámaras de la escena: resuelve la cámara activa del juego (la solicitada, la primera de la escena o una creada si no hay ninguna), mantiene la cámara libre del viewport del editor fuera del registro, guarda y aplica su estado, la adapta a proyectos 2D o 3D y guarda las sensibilidades de navegación.

| Función | Descripción |
|---|---|
| `void asegurarCamaraEdicion(DimensionProyecto dimension)` | Crea la cámara de edición si todavía no existe: un `SimpleObject` llamado `CamaraEdicion` con `Transform` en la posición inicial según la dimensión y un `CameraComponent` (ortográfico en 2D) que no se agrega al registro de la escena. |
| `void fijarCamaraSolicitada(GameObject * object)` | Guarda el objeto como cámara pedida junto con su `ObjetoHandle`; con `nullptr` anula la pedida. |
| `bool camaraSolicitadaVigente() const` | Indica si hay cámara pedida y el registro todavía resuelve su handle a la misma dirección; un objeto borrado deja de valer aunque otro ocupe su dirección. |
| `GestorCamarasEscena(SceneRegistry * registry,EditorController * editor)` | Guarda los punteros al registro de la escena y al controlador del editor. |
| `~GestorCamarasEscena()` | Destructor por defecto: libera la cámara de edición propia. |
| `CameraComponent * getActiveCamera(DimensionProyecto dimension)` | Devuelve la cámara activa del juego: la solicitada si sigue en la escena, si no la primera con `CameraComponent` y, si no hay ninguna, crea mediante el editor un objeto `CamaraPrincipal` con cámara en la posición inicial (ortográfica en 2D). Devuelve `nullptr` si no hay registro ni forma de crearla. La pedida se valida por handle. |
| `GameObject * getActiveCameraObject() const` | Devuelve el objeto de la cámara activa resuelta en la última llamada a `getActiveCamera`. |
| `GameObject * getRequestedActiveCamera() const` | Devuelve el objeto de la cámara solicitada como activa, o `nullptr`. |
| `void limpiarSiEsSolicitada(const GameObject * objeto)` | Anula la cámara solicitada si coincide con `objeto`. |
| `void reiniciarContadorCamaras()` | Reinicia a 0 el contador usado para numerar las cámaras nuevas. |
| `CameraComponent * getEditorCamera(DimensionProyecto dimension)` | Devuelve el `CameraComponent` de la cámara de edición, creándola si hace falta. |
| `GameObject * getEditorCameraObject(DimensionProyecto dimension)` | Devuelve el objeto de la cámara de edición, creándolo si hace falta. |
| `CameraComponent * getViewportCamera(bool usarCamaraJuego,DimensionProyecto dimension)` | Devuelve la cámara que se usa en el viewport: la activa del juego si `usarCamaraJuego` es verdadero o la de edición en otro caso. |
| `GameObject * getViewportCameraObject(bool usarCamaraJuego,DimensionProyecto dimension)` | Devuelve el objeto de la cámara que se usa en el viewport: el de la cámara activa del juego o el de la cámara de edición. |
| `CamaraEdicion obtenerEstadoCamaraEdicion() const` | Devuelve el estado de la cámara de edición (posición, rotación, campo de visión, tamaño ortográfico y proyección) marcado como configurado, o un estado por defecto si la cámara o sus componentes no existen. |
| `void aplicarEstadoCamaraEdicion(const CamaraEdicion & estado,DimensionProyecto dimension)` | Aplica un estado guardado a la cámara de edición; en 2D fuerza la proyección ortográfica, la rotación neutra y una distancia Z válida. Sin estado configurado, la coloca en la posición inicial con campo de visión 45 y tamaño ortográfico 5. |
| `void ajustarDimension(DimensionProyecto dimension)` | Si el proyecto es 2D, coloca la cámara de edición con rotación neutra, ajusta su distancia Z si es menor o igual a 1 y fuerza la proyección ortográfica. |
| `void setActiveCamera(GameObject * object)` | Solicita como cámara activa el objeto dado si está en la escena y tiene `CameraComponent`; si no, anula la solicitud. |
| `int getActiveCameraId() const` | Devuelve el id del objeto de la cámara solicitada como activa, o -1 si no hay ninguna o dejó de estar en la escena. |
| `void setActiveCameraById(int id)` | Solicita como activa la cámara cuyo objeto tiene el id dado; con id negativo o sin coincidencias anula la solicitud. |
| `void limpiarCacheCamaraActiva()` | Olvida la cámara activa resuelta, su objeto y la cámara solicitada. |
| `GameObject * agregarCamaraEnVistaActiva(bool usarCamaraJuego,DimensionProyecto dimension)` | Crea mediante el editor un objeto con `CameraComponent` visible en la posición y rotación de la cámara del viewport, con un nombre `Camara N` no repetido; la solicita como activa, la selecciona y la devuelve, o devuelve `nullptr` si no hay editor o registro. |
| `float getSensibilidadCamara() const` | Devuelve la sensibilidad de rotación de la cámara del editor. |
| `void setSensibilidadCamara(float valor)` | Fija la sensibilidad de rotación de la cámara; ignora valores no positivos. |
| `float getSensibilidadMovimientoCamara() const` | Devuelve la sensibilidad de desplazamiento de la cámara del editor. |
| `void setSensibilidadMovimientoCamara(float valor)` | Fija la sensibilidad de desplazamiento de la cámara; ignora valores no positivos. |

### [`Scenes/Juego/InterfacesJuego.h`](../../FunshiEngineGL/src/Scenes/Juego/InterfacesJuego.h)

#### Funciones libres e internas

| Función | Descripción |
|---|---|
| `std::vector<InterfaceComponent * > recolectarDeEscena(ListaDE<GameObject * > * objetos)` | Devuelve los `InterfaceComponent` activos con ruta HTML de los objetos activos en jerarquía, incluidos los adaptadores de las capas web activas de cada `InterfazGrafica`, ordenados de forma estable por `z` ascendente. |
| `std::vector<InterfazGrafica * > recolectarInterfacesGraficas(ListaDE<GameObject * > * objetos)` | Devuelve los componentes `InterfazGrafica` activos de los objetos activos en jerarquía, ordenados de forma estable por `z` ascendente. |

### [`Scenes/Juego/OverlayInterfaces.h`](../../FunshiEngineGL/src/Scenes/Juego/OverlayInterfaces.h)

#### `class OverlayInterfaces`

Dibuja las interfaces web (HTML) de la escena como HUD sobre la pantalla del juego y su vista previa en una ventana del editor, con conjuntos de vistas `VistasWebUI` separados. Reenvía el ratón a la vista de mayor `z` bajo el cursor, que toma el foco del teclado.

| Función | Descripción |
|---|---|
| `void pintarHud(ListaDE<GameObject * > * objetos,EstadoInterfaces * estado,float deltaTime,bool recibeInput)` | Recolecta las interfaces activas, sincroniza sus vistas con el tamaño de la pantalla y el estado de los scripts, las coloca según su ancla, las dibuja en la lista de primer plano y, si `recibeInput` es verdadero, enruta el ratón; si no, suelta el foco. |
| `void pintarVistaPrevia(GameObject * seleccionado,EstadoInterfaces * estado,float deltaTime,const char * nombreVentana)` | Muestra en la ventana `nombreVentana` la vista web de la interfaz del objeto seleccionado escalada al ancho disponible, o mensajes de carga, error o falta de textura; reenvía el ratón y el foco mientras el cursor está sobre la imagen. Si el objeto no tiene interfaz con HTML, descarga la vista previa. |
| `void tecla(int codigo,int action)` | Envía la tecla GLFW a la vista con foco; `action` 0 es soltar, 1 presionar y 2 repetición. |
| `void descargarHud()` | Suelta el foco y descarga las vistas del HUD. |
| `void vaciar()` | Suelta el foco y descarga las vistas del HUD y de la vista previa. |
| `void enrutarRaton(const std::vector<InterfaceComponent * > & interfaces)` | Busca de mayor a menor `z` la vista cargada cuyo rectángulo contiene el ratón, le da el foco y le reenvía el ratón en coordenadas locales; si ninguna lo contiene, suelta el foco. |
| `void soltarFoco()` | Quita el foco del teclado a la vista que lo tenía y olvida la interfaz con foco. |

### [`Scenes/Juego/OverlayInterfaces.cpp`](../../FunshiEngineGL/src/Scenes/Juego/OverlayInterfaces.cpp)

#### Funciones libres e internas

| Función | Descripción |
|---|---|
| `ImTextureID aTextura(void * handle)` | Convierte un handle de textura genérico en un `ImTextureID`. |
| `void reenviarRaton(VistaWebUI & vista,int x,int y)` | Reenvía a la vista web la posición del ratón en coordenadas locales, las pulsaciones y liberaciones de los tres botones y la rueda. |

### [`Scenes/Juego/PlanoCanvas.h`](../../FunshiEngineGL/src/Scenes/Juego/PlanoCanvas.h)

#### `struct PlanoCanvas`

Ubicación en el mundo de la superficie de un Canvas en modo `Camara` o `Mundo`: el punto del píxel (0, 0), los desplazamientos en el mundo por píxel hacia la derecha y hacia abajo y el tamaño de la superficie en píxeles. Lo usan el dibujo, la entrada del ratón y el editor.

| Función | Descripción |
|---|---|
| `glm::vec3 punto(float x,float y) const` | Devuelve el punto del mundo correspondiente al píxel (`x`, `y`). |
| `glm::vec3 centro() const` | Devuelve el punto del mundo del centro de la superficie. |
| `glm::vec3 normal() const` | Devuelve la normal unitaria del lado desde el que el Canvas se lee correctamente; si los ejes son degenerados devuelve (0, 0, 1). |
| `bool valido() const` | Indica si el plano tiene tamaño positivo y ejes no nulos y no paralelos. |

#### Funciones libres e internas

| Función | Descripción |
|---|---|
| `void tamanoPlanoCamara(bool ortografica,float fovGrados,float mediaAlturaOrto,float aspecto,float distancia,float & ancho,float & alto)` | Calcula el ancho y el alto en unidades del mundo del corte del frustum a `distancia`: en ortográfica el alto es el doble de `mediaAlturaOrto` y en perspectiva depende del campo de visión vertical (acotado entre 1 y 179 grados); el ancho es el alto por el aspecto. |
| `PlanoCanvas deCamara(const glm::mat4 & vista,bool ortografica,float fovGrados,float mediaAlturaOrto,float aspecto,float distancia,float anchoPx,float altoPx)` | Construye el plano de un Canvas en modo `Camara`: centrado delante de la cámara definida por la matriz de vista, a `distancia`, ocupando el frustum completo y con la superficie de `anchoPx` por `altoPx` píxeles. |
| `PlanoCanvas deMundo(const glm::mat4 & modelo,float anchoPx,float altoPx,float pixelesPorUnidad)` | Construye el plano de un Canvas en modo `Mundo`: en el plano XY local del objeto, centrado en su origen, con `pixelesPorUnidad` píxeles por unidad (100 si el valor no es positivo) antes de la escala del objeto. |
| `bool cortar(const PlanoCanvas & plano,const glm::vec3 & origenRayo,const glm::vec3 & direccionRayo,float & x,float & y,float & t)` | Interseca un rayo de dirección unitaria con el plano y deja en `x`, `y` el píxel y en `t` la distancia. Devuelve `false` si el plano no es válido, el rayo es paralelo, el corte queda detrás del origen o el punto cae fuera del rectángulo. |
| `void pixelDe(const PlanoCanvas & plano,const glm::vec3 & punto,float & x,float & y)` | Proyecta un punto del mundo sobre el plano y deja en `x`, `y` las coordenadas del píxel correspondiente. |

### [`Scenes/Juego/PlanoCanvas.cpp`](../../FunshiEngineGL/src/Scenes/Juego/PlanoCanvas.cpp)

#### Funciones libres e internas

| Función | Descripción |
|---|---|
| `float largo2(const glm::vec3 & v)` | Devuelve el cuadrado de la longitud del vector. |

### [`Scenes/Juego/RecolectorCanvas.h`](../../FunshiEngineGL/src/Scenes/Juego/RecolectorCanvas.h)

#### `struct RecolectorCanvas::ElementoCanvas`

Elemento de un Canvas ya resuelto: objeto, rectángulo en píxeles de pantalla, rectángulo del padre en el que se colocó, alfa acumulado e interactividad.

#### Funciones libres e internas

| Función | Descripción |
|---|---|
| `std::vector<GameObject * > recolectar(ListaDE<GameObject * > * objetos,SceneRegistry * registro=nullptr)` | Devuelve los objetos con `Canvas` activos en jerarquía que no están dentro de otro Canvas, ordenados de forma estable por el orden del Canvas. Con `registro` (el dueño de `objetos`) recorre su vista de `Canvas`. |
| `void construir(GameObject & canvas,float ancho,float alto,LienzoUI & salida)` | Reemplaza los widgets de `salida` por los de los elementos del Canvas resueltos para una pantalla de `ancho` por `alto` píxeles; el id de cada widget es el nombre del objeto. |
| `void sincronizarDesdeSistema(GameObject & canvas,const SistemaUI & sistema)` | Copia de vuelta a los componentes `DeslizadorUI`, `CasillaUI` y `DesplegableUI` del Canvas los valores que cambiaron en el `SistemaUI` por interacción. |
| `float escalaDe(GameObject & canvas,float ancho,float alto)` | Devuelve el factor de escala del Canvas para una pantalla de `ancho` por `alto` píxeles, o 1 si el objeto no tiene Canvas. |
| `std::vector<ElementoCanvas> resolver(GameObject & canvas,float ancho,float alto)` | Devuelve los elementos del Canvas resueltos sobre la pantalla de `ancho` por `alto`, en orden de dibujo, partiendo del alfa e interactividad del `GrupoUI` del propio Canvas. Devuelve una lista vacía si el objeto no tiene Canvas. |
| `GameObject * canvasRaiz(GameObject & objeto)` | Devuelve el Canvas más externo entre el objeto y sus ancestros (el propio objeto si es el único), o `nullptr` si ninguno tiene Canvas. |
| `bool enCanvasDePantalla(GameObject & objeto)` | Indica si el Canvas raíz que contiene al objeto está en modo Pantalla. |
| `bool sinTransformacion(GameObject & objeto)` | Indica si la transformación 3D del objeto no se usa porque lo ubica un Canvas: es verdadero para los elementos de cualquier Canvas y para el propio Canvas, salvo un Canvas raíz en modo Mundo. |
| `GameObject * elementoPorNombre(GameObject & canvas,const std::string & nombre)` | Devuelve el primer elemento del Canvas en orden de jerarquía cuyo nombre coincide con `nombre`, o `nullptr`. |
| `std::vector<std::string> nombresDeElementos(GameObject & canvas)` | Devuelve los nombres de los elementos del Canvas en orden de jerarquía. |

### [`Scenes/Juego/RecolectorCanvas.cpp`](../../FunshiEngineGL/src/Scenes/Juego/RecolectorCanvas.cpp)

#### Funciones libres e internas

| Función | Descripción |
|---|---|
| `Vec2UI vec2(const float (& v)[2])` | Convierte un array de dos flotantes en un `Vec2UI`. |
| `ColorUI color(const float (& c)[4])` | Convierte un array RGBA de cuatro flotantes en un `ColorUI`. |
| `ColorUI multiplicar(const ColorUI & a,const ColorUI & b)` | Devuelve el producto canal a canal de dos colores. |
| `ColorUI aplicarAlfa(ColorUI c,float alfa)` | Devuelve el color con su alfa multiplicado por `alfa` acotado a [0, 1]. |
| `GeometriaUI geometriaDe(const funshi::escena::RectTransformUI & rt)` | Convierte los datos de un `RectTransformUI` (anclas, pivote, posición y tamaño) en una `GeometriaUI`. |
| `EscaladoCanvas escaladoDe(const funshi::escena::Canvas & c)` | Convierte los datos de escalado de un componente `Canvas` en un `EscaladoCanvas` (píxeles constantes o escalar con la pantalla, resolución de referencia, mezcla y factor fijo). |
| `WidgetUI widgetBase(const std::string & id,TipoWidgetUI tipo,const RectUI & r)` | Crea un `WidgetUI` con el id y tipo dados, anclado arriba a la izquierda y con el desplazamiento y tamaño del rectángulo ya resuelto. |
| `void agregarWidgets(GameObject & objeto,const RectUI & r,float escala,float alfaGrupo,bool interactivoGrupo,LienzoUI & salida)` | Agrega a `salida` los widgets que corresponden a los componentes de interfaz del objeto (panel, botón teñido por su imagen, imagen, deslizador, casilla, desplegable y texto), aplicando el alfa y la interactividad heredados de los grupos y escalando los tamaños de fuente. |
| `void recorrer(GameObject & padre,const RectUI & rectPadre,float escala,float alfaPadre,bool interactivoPadre,std::vector<ElementoCanvas> & salida,int profundidad)` | Recorre recursivamente los hijos activos de `padre` hasta la profundidad máxima, acumulando el alfa y la interactividad de los `GrupoUI` y resolviendo el rectángulo de cada hijo con `RectTransformUI` dentro del de su padre; agrega cada elemento a `salida` en orden de dibujo. |
| `template<typename Visitante> bool visitarElementos(GameObject & padre,Visitante && visitar,int profundidad)` | Recorre recursivamente los descendientes de `padre` con `RectTransformUI` en orden de jerarquía y llama a `visitar` con cada uno; se detiene y devuelve `true` en cuanto el visitante devuelve `true`. |

## Scenes/Registro

Registro estructural de la escena. `SceneRegistry` posee todos los `GameObject`, mantiene la jerarquía en un árbol enlazado, una vista lineal reconstruida bajo demanda e índices por id, handle, posición y etiqueta, y ofrece creación, borrado, reparentado y extracción y restauración de subárboles para deshacer; incluye además el acceso a las propiedades de escena de la raíz y la política de siembra inicial según la dimensión del proyecto. Mantiene también vistas por tipo de componente: listas densas de pares (objeto, componente) en el orden de la vista lineal, que los sistemas recorren para visitar solo los objetos de un tipo.

### [`Scenes/Registro/PropiedadesEscenaRaiz.h`](../../FunshiEngineGL/src/Scenes/Registro/PropiedadesEscenaRaiz.h)

#### Funciones libres e internas

| Función | Descripción |
|---|---|
| `PropiedadesEscena * de(SceneRegistry * escena)` | Devuelve el componente `PropiedadesEscena` de la raíz de la escena, o `nullptr` si la escena es nula, no tiene raíz o la raíz no lo tiene. |
| `PropiedadesEscena * de(GameObject * raiz)` | Devuelve el componente `PropiedadesEscena` del objeto raíz, o `nullptr` si la raíz es nula o no lo tiene. |
| `PropiedadesEscena * garantizar(SceneRegistry & escena)` | Asegura que la raíz tenga `PropiedadesEscena`: si no existe, crea una instancia que toma la niebla del primer `Skybox` visible de la escena y la agrega a la raíz. Devuelve las propiedades, o `nullptr` si no hay raíz. |

### [`Scenes/Registro/RecorridoComponentes.h`](../../FunshiEngineGL/src/Scenes/Registro/RecorridoComponentes.h)

#### Funciones libres e internas

| Función | Descripción |
|---|---|
| `template<typename T,typename F> void recorrerConComponente(ListaDE<GameObject * > * objetos,SceneRegistry * registro,F && visitar)` | Llama a `visitar(objeto, componente)` con cada objeto de `objetos` que tiene un componente `T`, en el orden de la lista, pasándole el primero en orden de inserción (el mismo que devuelve `getComponent<T>`). Si `registro` es el dueño de `objetos` (su vista lineal) recorre la vista de `T` del registro y solo visita los objetos que tienen el componente; si no, recorre la lista y le pregunta a cada objeto. El recorrido por la vista no admite que `visitar` modifique la escena ni los componentes de los objetos registrados. |

### [`Scenes/Registro/SceneRegistry.h`](../../FunshiEngineGL/src/Scenes/Registro/SceneRegistry.h)

#### `class SceneRegistry`

Dueño de todos los `GameObject` de una escena: los guarda como `std::unique_ptr` y mantiene la jerarquía en un `ArbolEnlazado`, una vista lineal en preorden reconstruida solo tras mutaciones e índices por handle, id, posición en el árbol y etiqueta. Reutiliza los ids liberados por borrados y expone solo punteros sin propiedad. Asigna a cada objeto registrado un slot denso, un índice en un vector que guarda el objeto y su `ObjetoHandle`: el slot se libera cuando el objeto sale de la escena y lo toma el siguiente objeto registrado; como el handle nunca se repite, hace de generación del slot. Por cada tipo de componente pedido guarda una vista con los pares (objeto, componente) de los componentes de ese tipo o derivados, en preorden y, dentro de un objeto, en orden de inserción; cada objeto registrado recibe el contador de cambios de componentes del registro, así que las vistas se rearman solo cuando cambia la estructura o algún objeto registrado agrega, quita o extrae componentes.

| Función | Descripción |
|---|---|
| `void createDefaultRoot()` | Crea la raíz por defecto: un `ObjetoEscena` con id 0, sin padre, como raíz del árbol, y registra sus índices. |
| `void refreshTransformOrigins(Position<GameObject * > * parent)` | Recorre recursivamente los hijos de `parent` en el árbol y fija en cada objeto su entidad padre. |
| `void registrarIndicesObjeto(GameObject * obj,Position<GameObject * > * pos)` | Registra el objeto en los índices por posición e id, le asigna un slot (el último liberado o uno nuevo al final) con su handle, actualiza el máximo id visto e incrementa la revisión estructural. Si el id ya lo usa otro objeto registrado, marca que hay ids repetidos (la marca se borra con `clear` y `replaceRoot`). Al registrar un objeto nuevo le pasa el contador de cambios de componentes del registro. |
| `void desregistrarIndicesObjeto(GameObject * obj)` | Quita el objeto de los índices por posición e id (la entrada del id solo si apunta a él), libera su slot para reutilizarlo e incrementa la revisión estructural. El objeto deja de avisar sus cambios de componentes al registro. |
| `void vaciarIndices()` | Vacía los slots, la lista de slots libres y los índices por handle, posición, id y etiqueta. Antes, quita a cada objeto registrado el contador de cambios de componentes. |
| `void asegurarIndiceEtiquetas() const` | Reconstruye el índice de objetos por etiqueta si cambió la revisión estructural o la revisión global de etiquetas de `GameObject`, recorriendo la vista lineal si está actualizada o, si no, los objetos poseídos. |
| `template<typename T> static bool esComponenteDe(const Component * componente)` | Filtro de la vista de `T`: indica si el componente es un `T` o deriva de `T` (`dynamic_cast`). |
| `SceneRegistry()` | Constructor: crea la raíz por defecto. |
| `~SceneRegistry()` | Vacía la vista lineal, elimina el árbol, limpia los índices y destruye todos los objetos poseídos. |
| `ArbolEnlazado<GameObject * > * getEntitysTree()` | Devuelve un puntero sin propiedad al árbol de jerarquía. |
| `ListaDE<GameObject * > * getGameObjects()` | Devuelve un puntero sin propiedad a la vista lineal de objetos. |
| `void refreshGameObjectView()` | Si hubo mutaciones desde la última vez, reconstruye la vista lineal en una sola pasada en preorden (sin incluir la raíz) y sincroniza la entidad padre de cada objeto. La pasada usa `ArbolEnlazado::recorrerDescendientesPreorden`, que no valida cada posición entre sus hermanos. |
| `void iniciarCargaLote()` | Entra en modo de carga en lote incrementando un contador; mientras está activo, las inserciones no reconstruyen la vista lineal. |
| `void finalizarCargaLote()` | Decrementa el contador de carga en lote y, al llegar a cero, reconstruye la vista lineal si quedó desactualizada. |
| `GameObject * getRoot() const` | Devuelve el objeto raíz del árbol, o `nullptr` si el árbol está vacío. |
| `bool contains(GameObject * object) const` | Indica si hay un objeto registrado en esa dirección. Un objeto nuevo que ocupe la dirección de uno borrado también la pasa: quien guarda un puntero entre cuadros lo valida por handle con `contiene` o `resolver`. |
| `GameObject * resolver(ObjetoHandle handle) const` | Devuelve el objeto registrado con ese handle en O(1), buscando su slot y comparando el handle guardado, o `nullptr` si el handle no es válido o no está registrado. |
| `bool contiene(ObjetoHandle handle) const` | Indica si el handle corresponde a un objeto registrado. |
| `std::uint32_t slotDe(const GameObject * object) const` | Devuelve el slot del objeto, en [0, `capacidadSlots()`), o `kSinSlot` si es nulo o no está registrado. |
| `GameObject * objetoEnSlot(std::uint32_t slot) const` | Devuelve el objeto que ocupa el slot, o `nullptr` si está libre o fuera de rango. |
| `ObjetoHandle handleEnSlot(std::uint32_t slot) const` | Devuelve el handle del objeto que ocupa el slot, o un handle inválido si está libre o fuera de rango. |
| `std::size_t capacidadSlots() const` | Devuelve la cantidad de slots, ocupados y libres: cota superior de cualquier slot más uno, para dimensionar estructuras paralelas por objeto. |
| `GameObject * createObject(std::unique_ptr<GameObject> object,GameObject * parent=nullptr)` | Toma la propiedad del objeto y lo inserta como hijo de `parent` (o de la raíz); si el árbol está vacío lo convierte en raíz. Asigna un id libre si el objeto tiene id 0 o retira su id de los libres, y devuelve el puntero sin propiedad, o `nullptr` si el objeto es nulo o el padre no está registrado. |
| `int siguienteIdDisponible() const` | Devuelve sin reservarlo el menor id liberado o, si no hay, el siguiente id no usado a partir del máximo visto (mínimo 1). |
| `int reservarSiguienteId()` | Toma y devuelve el menor id liberado o, si no hay, el siguiente id disponible, actualizando el máximo id visto. |
| `bool cambiarId(GameObject * object,int nuevoId)` | Cambia el id de un objeto registrado y actualiza el índice por id: quita la entrada del id anterior si apunta al objeto, retira el id nuevo de los liberados y actualiza el máximo id visto; el id anterior no pasa a los liberados. Devuelve `true` si el objeto ya tenía ese id y `false` si el objeto no está registrado, el id es negativo o lo usa otro objeto. |
| `bool replaceRoot(std::unique_ptr<GameObject> root)` | Vacía la escena y reemplaza la raíz por el objeto recibido, reiniciando todos los índices y contadores. Devuelve `false` si el objeto es nulo. |
| `bool deleteObject(GameObject * object)` | Borra el objeto y su subárbol completo, liberando sus ids; si es la raíz, vacía la escena. Devuelve `false` si el objeto no está registrado. |
| `bool deleteObjectByID(int id)` | Borra el objeto con el id dado y su subárbol. Devuelve `false` si no existe. |
| `bool reparent(GameObject * object,GameObject * parent,bool preservarPoseMundial=true)` | Mueve el objeto para que sea hijo de `parent`; por defecto reescribe su transformación local para conservar la pose mundial. Si mueve el objeto incrementa la revisión estructural, de modo que el índice por etiqueta sigue el preorden nuevo. Devuelve `false` si alguno no está registrado, son el mismo objeto, el objeto es la raíz o `parent` es descendiente del objeto. |
| `void clear()` | Vacía la escena: elimina el árbol, la vista, los índices, los ids liberados y todos los objetos, y crea una raíz por defecto nueva. Los slots vuelven a empezar con la raíz nueva. |
| `GameObject * getObjectByID(int id) const` | Devuelve el objeto con el id dado usando el índice por id y, si no está, recorriendo los objetos poseídos; devuelve `nullptr` si no existe. |
| `bool indicePorIdCoincideConVista() const` | Devuelve `true` si la vista lineal está al día y ningún id está repetido; entonces el objeto que devuelve `getObjectByID` es el primero de la vista con ese id, o la raíz, que la vista no incluye. |
| `const std::vector<GameObject * > & obtenerObjetosPorEtiqueta(const std::string & etiqueta) const` | Devuelve la lista de objetos con la etiqueta dada, reconstruyendo el índice por etiqueta solo si cambió la estructura o alguna etiqueta; devuelve una lista vacía si no hay coincidencias. |
| `template<typename T> const std::vector<ParComponente> & vistaComponentes()` | Pone al día la vista lineal y devuelve la vista del tipo `T`: los pares (objeto, componente) de cada componente que es un `T` o deriva de `T`, en el orden de la vista lineal (preorden, sin la raíz) y, dentro de un objeto, en orden de inserción; un objeto con varios componentes del tipo da varios pares. Las vistas se rearman solo si cambió la estructura o los componentes de algún objeto registrado. La lista es válida hasta la siguiente mutación de la escena: no se puede pedir la misma vista ni modificar la escena mientras se la recorre. |
| `void actualizarTransformsGlobales()` | Pone al día la vista lineal y calcula los transforms globales de la raíz y de cada objeto de la vista en preorden, cada uno con el global de su padre ya calculado en la misma pasada (`Entity::actualizarGlobalEnPasada`), y los deja fijados hasta que cambie alguna revisión de `Transform` o alguna jerarquía. Los resultados son los mismos que da `getGlobalTransform` consultado objeto por objeto. No recorre nada si la última pasada del registro sigue vigente y la estructura no cambió. |
| `std::uint64_t revisionComponentes() const` | Devuelve el contador de altas, bajas y extracciones de componentes en los objetos registrados. |
| `std::uint64_t reconstruccionesVistasComponentes() const` | Devuelve cuántas pasadas de armado de vistas por tipo hizo el registro. |
| `std::vector<std::unique_ptr<GameObject>> takeSubtree(GameObject * object)` | Desconecta del árbol el objeto y su subárbol, los quita de los índices, libera sus ids y devuelve sus `std::unique_ptr` en preorden (padre antes que hijos). Devuelve un vector vacío si el objeto es nulo, es la raíz o no está registrado. Los objetos extraídos conservan su handle y sus slots quedan libres. |
| `GameObject * restoreSubtree(std::vector<std::unique_ptr<GameObject>> objects,GameObject * parent)` | Reinserta objetos extraídos con `takeSubtree` bajo `parent` (o la raíz), conservando las relaciones padre-hijo internas al lote y reasignando ids que ya estén en uso. Devuelve el primer objeto restaurado, o `nullptr` si el lote está vacío o el padre no está registrado. Cada objeto restaurado conserva su handle y toma un slot libre o uno nuevo. |

#### `struct SceneRegistry::SlotObjeto`

Slot denso del registro: el `GameObject` que lo ocupa y su `ObjetoHandle`; un slot libre tiene objeto nulo y handle inválido.

### [`Scenes/Registro/SiembraEscena.h`](../../FunshiEngineGL/src/Scenes/Registro/SiembraEscena.h)

#### `struct SiembraEscena::PosicionInicial`

Posición inicial (`x`, `y`, `z`) de la cámara principal sembrada en una escena nueva.

#### Funciones libres e internas

| Función | Descripción |
|---|---|
| `inline bool sembrarGrilla(DimensionProyecto dimension)` | Indica si una escena nueva debe incluir la grilla de rejilla: solo en proyectos `DimensionProyecto::TresD`. |
| `inline PosicionInicial posicionCamaraInicial(DimensionProyecto dimension)` | Devuelve la posición inicial de la cámara: (0, 0, 40) en proyectos 2D y (0, 8, 40) en proyectos 3D. |

### [`Scenes/Registro/VistasComponentes.h`](../../FunshiEngineGL/src/Scenes/Registro/VistasComponentes.h)

#### `struct ParComponente`

Un componente de la escena junto con el objeto que lo lleva.

#### `class VistasComponentes`

Vistas por tipo de componente de una escena, que posee `SceneRegistry`. Para cada tipo pedido guarda una lista densa de `ParComponente` con los componentes de ese tipo o derivados, en el orden de la vista lineal y, dentro de un objeto, en orden de inserción. Las vistas recuerdan la revisión de la escena con la que se armaron: con otra revisión se rearman todas las conocidas en una sola pasada por los objetos, y un tipo pedido por primera vez sin cambios en la escena arma solo su vista. Cada vista vive en su propio bloque, así que pedir un tipo nuevo no mueve las listas de los demás.

| Función | Descripción |
|---|---|
| `const std::vector<ParComponente> & obtener(const std::type_info & tipo,Filtro filtro,ListaDE<GameObject * > & objetos,Revision revision)` | Devuelve la vista de `tipo` armada sobre `objetos` (la vista lineal ya al día), creándola si es la primera vez. Si `revision` difiere de la guardada, vacía y rearma todas las vistas en una pasada; si no y el tipo es nuevo, arma solo su vista. La lista es válida hasta la siguiente llamada que la rearme. |
| `std::uint64_t reconstrucciones() const` | Devuelve la cantidad de pasadas de armado hechas desde que se creó el objeto. |
| `const TipoConcreto & clasificar(const Component & componente)` | Devuelve las vistas en las que entra el tipo concreto del componente, probando el filtro de cada vista una sola vez por tipo concreto (también el de las vistas agregadas después). |
| `template<typename F> void recorrer(ListaDE<GameObject * > & objetos,F && f)` | Recorre en orden los componentes de cada objeto de `objetos` y llama a `f` con el objeto, el componente y su tipo concreto clasificado. |

#### `struct VistasComponentes::Revision`

Revisión de la escena con la que se arma una vista: la estructural del registro (altas, bajas y reparentados) y la de componentes de los objetos registrados; dos revisiones son iguales si coinciden ambas.

| Función | Descripción |
|---|---|
| `bool operator ==(const Revision & otra) const` | Devuelve `true` si las dos revisiones coinciden en la estructural y en la de componentes. |

#### `struct VistasComponentes::Vista`

Vista de un tipo: el `type_info` del tipo pedido, su filtro y la lista de pares.

#### `struct VistasComponentes::TipoConcreto`

Tipo concreto de componente ya visto: su `type_info`, los índices de las vistas en las que entra y cuántas vistas (las primeras) ya se probaron con él.

## Scenes/Serializacion

Persistencia de escenas del motor. Guarda el árbol de `GameObject` como un índice de texto en preorden (`BBDDObjetos.txt` con marcadores `=>` y `<=`) más un binario `.db` por objeto, lo reconstruye al cargar con validación y diagnósticos, y mantiene un manifiesto JSON de rutas de assets que se reaplica al cargar y permite reescribir o reparar rutas cuando se mueven archivos.

### [`Scenes/Serializacion/AdaptadorFlujo.h`](../../FunshiEngineGL/src/Scenes/Serializacion/AdaptadorFlujo.h)

#### `struct AdaptadorFlujo::detalle::LimiteLectura`

Fin del payload que acota las lecturas de `leer` sobre un flujo: el flujo al que se aplica y la posición absoluta donde termina el payload. Con flujo nulo no hay límite.

#### `class AdaptadorFlujo::LimitePayload`

Guarda RAII que, mientras vive, hace que `leer` sobre el flujo indicado copie solo hasta el fin del payload del componente (FOB2 v2) en lugar de hasta el final del flujo. Al destruirse restaura el límite anterior, así que se puede anidar.

| Función | Descripción |
|---|---|
| `LimitePayload(const std::istream * flujo,std::streampos fin)` | Constructor: guarda el límite activo y fija `fin` como límite de las lecturas sobre `flujo`; con `flujo` nulo deja las lecturas sin límite. |
| `~LimitePayload()` | Destructor: restaura el límite que estaba activo al construirse. |
| `LimitePayload(const LimitePayload &) = delete` | Constructor de copia eliminado: `LimitePayload` no se puede copiar. |
| `LimitePayload & operator =(const LimitePayload &) = delete` | Operador de asignación por copia eliminado: `LimitePayload` no se puede copiar. |

#### Funciones libres e internas

| Función | Descripción |
|---|---|
| `inline void escribir(std::ostream * archivo,const funshi::escena::Escritor & out)` | Vuelca al flujo de salida los bytes acumulados en el `Escritor`; no hace nada si el flujo es nulo o el escritor está vacío. |
| `inline LimiteLectura & limiteActual()` | Devuelve el límite de lectura activo en el hilo actual (variable `thread_local`). |
| `template<class Decodificar> bool leer(std::istream * archivo,Decodificar && decodificar)` | Lee desde la posición actual hasta el final del flujo o, si hay un `LimitePayload` activo para ese flujo, solo hasta el fin del payload; lo decodifica con `decodificar(Lector&)` y deja el cursor justo después de lo consumido. Si el bloque está truncado o es inválido, mueve el flujo al final, lo marca con `failbit` y devuelve `false`. |

### [`Scenes/Serializacion/ManifiestoAssets.h`](../../FunshiEngineGL/src/Scenes/Serializacion/ManifiestoAssets.h)

#### `class ManifiestoAssets`

Manifiesto de assets de la escena: complementa los binarios `.db` guardando en un JSON legible (`SceneAssets.json`) las rutas de assets de cada objeto, relativas a la raíz del proyecto. Se regenera en cada guardado y al cargar tiene precedencia sobre las rutas leídas de los `.db`.

| Función | Descripción |
|---|---|
| `static bool guardar(const std::string & rutaArchivo,ListaDE<GameObject * > * objetos)` | Regenera el manifiesto con las rutas de todos los objetos de la lista que aportan al menos una, relativizadas a la raíz de assets e indexadas por id; con lista vacía escribe un manifiesto vacío. Devuelve `false` si el archivo no se pudo escribir. |
| `static bool cargar(const std::string & rutaArchivo,ListaDE<GameObject * > * objetos)` | Lee el manifiesto y, para cada entrada cuyo id existe en la lista, absolutiza sus rutas y las aplica al objeto solo donde difieren. Devuelve `true` si aplicó al menos una ruta; `false` si no hay objetos, el manifiesto no existe o es ilegible. |

### [`Scenes/Serializacion/ManifiestoAssets.cpp`](../../FunshiEngineGL/src/Scenes/Serializacion/ManifiestoAssets.cpp)

#### Funciones libres e internas

| Función | Descripción |
|---|---|
| `EntradaAssets recogerDeObjeto(GameObject & objeto)` | Construye la `EntradaAssets` de un objeto recorriendo sus componentes: malla del `Model`, las cuatro texturas del `Material`, rutas de los `Script`, caras del `Skybox`, HTML de la interfaz, texturas de `ImagenUI`, perfil y textura de partículas, y clip y grafo de estados de los animadores. |
| `int aplicarCampo(const std::string & persistida,const std::string & vigente,const std::function<void (const std::string &)> & asignar)` | Asigna mediante `asignar` la ruta persistida si no está vacía y difiere de la vigente. Devuelve 1 si asignó y 0 si no. |
| `int aplicarEnObjeto(GameObject & objeto,const EntradaAssets & entrada)` | Aplica una entrada del manifiesto (ya absolutizada) a los componentes del objeto, asignando solo los campos que cambian; los scripts se emparejan por orden de aparición. Devuelve la cantidad de rutas asignadas. |

### [`Scenes/Serializacion/ManifiestoAssetsCore.h`](../../FunshiEngineGL/src/Scenes/Serializacion/ManifiestoAssetsCore.h)

#### `struct EntradaAssets`

Rutas de assets de un objeto de la escena que guarda el manifiesto: malla, cuatro texturas de material (difusa, especular, normal y emisión), scripts, seis caras del cubemap del skybox, HTML de interfaz, texturas de UI, perfil y textura de partículas, y clip y grafo de animación.

| Función | Descripción |
|---|---|
| `EntradaAssets()` | Construye una entrada con todas las rutas vacías. |

#### `class ManifiestoAssetsCore`

Núcleo estático y sin estado del manifiesto de assets, independiente de `GameObject`: lee y escribe el JSON, relativiza y absolutiza las rutas de una `EntradaAssets` y decide qué ruta aplicar. Lo usan `ManifiestoAssets` y las pruebas sin interfaz.

| Función | Descripción |
|---|---|
| `static bool escribirArchivo(const std::string & ruta,const std::map<int,EntradaAssets> & entradas)` | Escribe el manifiesto JSON con `version`, `formatoEscena` y el objeto `assets` indexado por id, sobrescribiendo el archivo. Devuelve `false` si no se pudo abrir o escribir. |
| `static bool leerArchivo(const std::string & ruta,std::map<int,EntradaAssets> & entradas)` | Lee el manifiesto y agrega a `entradas` cada entrada con id numérico, ignorando las claves no numéricas. Devuelve `false` sin lanzar si el archivo no existe, no tiene `assets` o el JSON es inválido (en ese caso registra una advertencia de diagnóstico). |
| `static void relativizarEntrada(EntradaAssets & entrada)` | Convierte todas las rutas de la entrada en relativas a la raíz de assets con `EditorConfig::relativizarRuta`. |
| `static void absolutizarEntrada(EntradaAssets & entrada)` | Convierte todas las rutas de la entrada en absolutas con `EditorConfig::absolutizarRuta`; las que ya son absolutas se conservan. |
| `static std::string resolverRuta(const std::string & persistida,const std::string & actual)` | Devuelve la ruta persistida si no está vacía y difiere de la actual; en caso contrario devuelve la actual. |
| `static bool entradaVacia(const EntradaAssets & entrada)` | Devuelve `true` si la entrada no contiene ninguna ruta no vacía. |

### [`Scenes/Serializacion/ManifiestoAssetsCore.cpp`](../../FunshiEngineGL/src/Scenes/Serializacion/ManifiestoAssetsCore.cpp)

#### Funciones libres e internas

| Función | Descripción |
|---|---|
| `std::array<std::string *,6> carasCubemap(EntradaAssets & entrada)` | Devuelve un array de punteros modificables a las seis caras del cubemap de la entrada, en el orden +X, -X, +Y, -Y, +Z, -Z. |
| `std::array<const std::string *,6> carasCubemap(const EntradaAssets & entrada)` | Devuelve un array de punteros constantes a las seis caras del cubemap de la entrada, en el orden +X, -X, +Y, -Y, +Z, -Z. |
| `nlohmann::json entradaAJson(const EntradaAssets & entrada)` | Convierte una entrada en un objeto JSON: siempre incluye la lista `texturas` y agrega solo los campos no vacíos (malla, scripts, caras, interfaz, texturas de UI, partículas y animación). |
| `bool jsonAEntrada(const nlohmann::json & objeto,EntradaAssets & entrada)` | Rellena una entrada con los campos de tipo correcto presentes en el objeto JSON; acepta los scripts como lista `scripts` o como cadena `script` y lee hasta cuatro texturas. Devuelve `false` si el valor no es un objeto. |

### [`Scenes/Serializacion/RutasReescritura.h`](../../FunshiEngineGL/src/Scenes/Serializacion/RutasReescritura.h)

#### `class RutasReescritura`

Mantenimiento estático de las rutas de asset de los objetos de la escena: reescribe prefijos cuando se mueve o renombra un archivo o carpeta en el explorador y repara las referencias a archivos inexistentes cuando su nombre base aparece una única vez bajo la raíz de assets.

| Función | Descripción |
|---|---|
| `static int reescribirEnEscena(ListaDE<GameObject * > * objetos,const std::string & anterior,const std::string & reemplazo)` | Reescribe en todos los objetos de la lista las rutas de asset que caen bajo `anterior`, reemplazando ese prefijo por `reemplazo`. Devuelve la cantidad de referencias cambiadas, o 0 si la lista o algún prefijo están vacíos. |
| `static int sanarRutasInexistentes(ListaDE<GameObject * > * objetos)` | Repara en todos los objetos las rutas de asset que no existen cuando su nombre base aparece una sola vez bajo la raíz de assets. Devuelve la cantidad reparada; no hace nada si no hay raíz de assets fijada. |

### [`Scenes/Serializacion/RutasReescritura.cpp`](../../FunshiEngineGL/src/Scenes/Serializacion/RutasReescritura.cpp)

#### `struct (anónimo)::IndiceAssets`

Índice de los archivos que existen bajo la raíz de assets, agrupados por nombre base, que se construye una sola vez por operación de reparación y solo si hay alguna ruta rota.

#### Funciones libres e internas

| Función | Descripción |
|---|---|
| `int reescribirPath(const std::string & ruta,const std::string & anterior,const std::string & reemplazo,const std::function<void (const std::string &)> & asignar)` | Reemplaza el prefijo `anterior` por `reemplazo` en la ruta con `EditorConfig::reemplazarPrefijoRuta` y, si el resultado cambia, lo asigna con `asignar`. Devuelve 1 si reescribió y 0 si no. |
| `void construirIndice(IndiceAssets & indice)` | Recorre recursivamente la raíz de assets (saltando permisos denegados) y registra la ruta de cada archivo regular bajo su nombre base. Marca el índice como construido aunque no haya raíz o la iteración falle. |
| `int sanarPath(const std::string & ruta,IndiceAssets & indice,const std::function<void (const std::string &)> & asignar)` | Si la ruta no existe, busca su nombre base en el índice (construyéndolo si hace falta) y, solo cuando hay exactamente una coincidencia, la asigna y lo informa en `stderr`. Devuelve 1 si reparó y 0 si la ruta existe, no hay coincidencias o hay varias. |
| `template<typename Operar> int paraSlotsDe(Component & componente,Operar && operar)` | Aplica `operar(ruta, asignar)` a cada ruta de asset del componente según su tipo (`Material`, `Model`, `Script`, `AudioSource`, `Musica`, `Skybox`, `InterfaceComponent`, `ImagenUI`, `EmisorParticulas`, `Terreno`, `AnimadorTransform`, `Animador2D`, `AnimadorEsqueletico`) y devuelve la suma de cambios. |
| `template<typename Operar> int paraSlotsDeObjeto(GameObject & objeto,Operar && operar)` | Aplica `paraSlotsDe` a cada componente del objeto y devuelve la suma de cambios. |
| `template<typename Operar> int paraCadaObjeto(ListaDE<GameObject * > * objetos,Operar && operar)` | Aplica `operar` a cada objeto no nulo de la lista de la escena y devuelve la suma de los resultados; 0 si la lista es nula o vacía. |
| `int reescribirObjeto(GameObject & objeto,const std::string & anterior,const std::string & reemplazo)` | Reescribe el prefijo de todas las rutas de asset del objeto que caen bajo `anterior` y devuelve cuántas cambió. |
| `int sanarObjeto(GameObject & objeto,IndiceAssets & indice)` | Intenta reparar todas las rutas de asset inexistentes del objeto usando el índice y devuelve cuántas reparó. |

### [`Scenes/Serializacion/SceneSerializer.h`](../../FunshiEngineGL/src/Scenes/Serializacion/SceneSerializer.h)

#### `struct SnapshotEscena`

Escena guardada en memoria con los mismos bytes que `SceneSerializer::save` deja en disco: `indice` es el texto de `BBDDObjetos.txt` (líneas separadas por `\n`) y `objetos` asocia cada nombre `ObjectN<id>.db` con el binario FOB2 de ese objeto.

| Función | Descripción |
|---|---|
| `bool valido() const` | Aplica la misma regla que `GameScene::validarIndiceSnapshot`: el índice no está vacío, lista al menos un objeto y cada nombre listado (sin marcadores ni comentarios) tiene un binario no vacío. |
| `void clear()` | Vacía el índice y los binarios. |

#### `class SceneSerializer`

Guarda y carga el árbol de entidades de un `SceneRegistry`: escribe un índice de texto en preorden con un binario `.db` por objeto y, al cargar, reconstruye los objetos (la raíz como `ObjetoEscena` y el resto con un componente `Model` vinculado al `AssetManager`) a través del `EditorController`, publicando los fallos en `RegistroDiagnosticos`.

| Función | Descripción |
|---|---|
| `void savePreOrder(Position<GameObject * > * root,std::ostream & archive,const std::string & filename,SnapshotEscena * memoria)` | Guarda en preorden el objeto de `root` y sus descendientes: escribe el binario de cada objeto en `filename` (o en `memoria->objetos` si `memoria` no es nulo) y su nombre `ObjectN<id>.db` en el índice, encerrando los hijos entre `=>` y `<=`. Si un hijo tiene id 0 le reserva un id libre antes de guardarlo; si falla el binario de un objeto, omite ese subárbol. |
| `void loadPreOrder(std::istream & file,GameObject * parent,const std::string & semiPath,const SnapshotEscena * memoria,bool & cargaCompleta)` | Lee recursivamente el índice de escena: por cada línea `ObjectN<id>.db` válida crea el objeto, carga su binario desde `semiPath` (o desde `memoria->objetos` si `memoria` no es nulo; un binario ausente falla igual que un archivo inexistente) y lo inserta como raíz o como hijo de `parent`, y procesa su bloque `=>`/`<=` de hijos. Las líneas inválidas, los hijos con id 0 y los fallos de carga o inserción se publican como diagnóstico y ponen `cargaCompleta` en `false`. |
| `bool reconstruir(std::istream & indice,const std::string & etiqueta,const std::string & semiPath,const SnapshotEscena * memoria)` | Limpia la escena y la reconstruye desde el índice ya abierto `indice`, en modo de carga por lote y garantizando las propiedades de la raíz; `etiqueta` nombra el origen en los diagnósticos. Devuelve `true` solo si la carga fue completa; captura las excepciones y las publica como diagnóstico. |
| `SceneSerializer(SceneRegistry * value,EditorController * controller,AssetManager * assetsManager=nullptr,RegistroDiagnosticos * registro=nullptr)` | Construye el serializador con la escena, el controlador del editor y, opcionalmente, el `AssetManager` y el registro de diagnósticos (todos punteros no propietarios). |
| `void save(const std::string & filename)` | Guarda la escena completa: elimina los binarios huérfanos, reescribe `<filename>BBDDObjetos.txt` desde cero con la cabecera de versión y el recorrido en preorden desde la raíz. Con el árbol vacío deja el índice vacío y lo avisa en `stderr`. |
| `bool load(const std::string & pathTxt,const std::string & semiPath)` | Carga la escena desde el índice `pathTxt` (abierto en binario) y los binarios de `semiPath`: si el índice no existe lo crea vacío y limpia la escena; si existe, limpia la escena y la reconstruye en modo de carga por lote, garantizando las propiedades de la raíz. Devuelve `true` solo si la carga fue completa; captura las excepciones y las publica como diagnóstico. |
| `void save(SnapshotEscena & destino)` | Guarda la escena en `destino` con los mismos bytes que `save(filename)` (índice y un binario por objeto, sin tocar el disco) y con el mismo efecto sobre la escena viva: un hijo con id 0 recibe un id libre antes de escribirse. Con el árbol vacío deja el índice vacío y lo avisa en `stderr`. |
| `bool load(const SnapshotEscena & origen)` | Reconstruye la escena desde `origen` igual que `load(pathTxt, semiPath)` desde los archivos que `save(filename)` habría escrito. Devuelve `true` solo si la carga fue completa. |

### [`Scenes/Serializacion/SceneSerializer.cpp`](../../FunshiEngineGL/src/Scenes/Serializacion/SceneSerializer.cpp)

#### Funciones libres e internas

| Función | Descripción |
|---|---|
| `void recolectarIdsRecursivo(SceneRegistry * scene,Position<GameObject * > * root,std::unordered_set<int> & ids)` | Agrega a `ids` el id del objeto de `root` y, recursivamente, los de todos sus descendientes en el árbol de entidades de la escena. |
| `void limpiarBinariosHué limpiarBinariosHuérfanos(SceneRegistry * scene,const std::string & filename)` | Función `limpiarBinariosHuérfanos`: en el directorio `Scene` de binarios borra los archivos `ObjectN<id>.db` cuyo id no está en el árbol actual de la escena, conservando siempre `ObjectN0.db`, e informa cada borrado o error en `stderr`. |

### [`Scenes/Serializacion/SceneSerializerCarga.cpp`](../../FunshiEngineGL/src/Scenes/Serializacion/SceneSerializerCarga.cpp)

#### Funciones libres e internas

| Función | Descripción |
|---|---|
| `bool idDesdeLinea(const std::string & name,int & id)` | Extrae el id de un nombre con el patrón estricto `ObjectN<entero>.db` (admite signo negativo). Devuelve `false` si no cumple el patrón, el id está vacío o no cabe en `int`. |
| `void saltarBloqueHijos(std::istream & file)` | Si la línea siguiente es `=>`, consume el bloque completo de hijos hasta su `<=` correspondiente; si no, devuelve el flujo a la posición previa. |

### [`Scenes/Serializacion/SceneSerializerDetalle.h`](../../FunshiEngineGL/src/Scenes/Serializacion/SceneSerializerDetalle.h)

#### Funciones libres e internas

| Función | Descripción |
|---|---|
| `void recolectarIdsArbol(Position<GameObject * > * root,std::unordered_set<int> & ids)` | Función vacía: ignora sus parámetros y no agrega ningún id. |
| `void publicarFalloEscena(RegistroDiagnosticos * diagnosticos,const std::string & codigo,const std::string & mensaje,NivelDiagnostico nivel)` | Registra un fallo de diagnóstico del módulo `Scenes/SceneSerializer` con el código, mensaje y nivel dados, en el registro indicado o en el global si es `nullptr`. |
| `bool getlineLimpio(std::istream & file,std::string & line)` | Lee una línea con `std::getline` y le quita el `\r` final si lo tiene. Devuelve `false` si no se pudo leer. |

### [`Scenes/Serializacion/SceneSerializerEscena.cpp`](../../FunshiEngineGL/src/Scenes/Serializacion/SceneSerializerEscena.cpp)

#### `struct SceneSerializer::reconstruir::GuardCargaLote`

Guarda RAII local de `SceneSerializer::reconstruir` que pone el `SceneRegistry` en modo de carga por lote mientras dura la reconstrucción de la escena.

| Función | Descripción |
|---|---|
| `explicit GuardCargaLote(SceneRegistry * r)` | Inicia la carga por lote en el registro de escena, si no es nulo. |
| `~GuardCargaLote()` | Finaliza la carga por lote en el registro de escena, si no es nulo. |

#### Funciones libres e internas

| Función | Descripción |
|---|---|
| `void publicarExcepcionEscena(RegistroDiagnosticos * diagnosticos,const std::string & pathTxt,const std::exception & excepcion)` | Registra como error de diagnóstico del módulo `Scenes/SceneSerializer` una excepción ocurrida al cargar la escena `pathTxt`, con clave `scene-load:<ruta>`, en el registro indicado o en el global. |
