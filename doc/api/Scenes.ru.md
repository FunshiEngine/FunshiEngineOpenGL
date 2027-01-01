# Справочник API — Scenes

[Español](Scenes.md) · [English](Scenes.en.md) · [Português](Scenes.pt.md) · **Русский** · [Deutsch](Scenes.de.md) · [日本語](Scenes.ja.md)

Игровая и редакторская сцена движка. `GameScene` владеет реестром объектов, физикой, ассетами, shader-ами, рендерером, аудио, вводом скриптов и частицами, продвигает симуляцию в режиме play, управляет сменами сцены и сохраняющимися объектами, сохраняет и восстанавливает состояние до симуляции и рисует сцену и окна редактора; `VigilanteEscenaExterna` обнаруживает изменения на диске, сделанные другими процессами.

Каждый файл `FunshiEngineGL/src/` приводится со своими классами, структурами, объединениями и перечислениями; под каждым типом — таблица со всеми его функциями-членами. Функции, не принадлежащие типу (свободные, уровня пространства имён или внутренние для файла), перечислены в конце каждого файла.

## Файлы в корне `Scenes/`

### [`Scenes/GameScene.h`](../../FunshiEngineGL/src/Scenes/GameScene.h)

#### `class GameScene`

Сцена движка, используемая редактором и экспортированной игрой (без `GUIManager`). Владеет `SceneRegistry`, физикой, менеджерами ассетов, текстур, материалов и shader, `SceneRenderer`, `EditorController`, сериализацией, аудио, вводом скриптов, частицами, камерами и игровым интерфейсом; продвигает симуляцию в `update`, отрисовывает каждый кадр в `gameScene`, а в редакторе отображает панель сцены, гизмо и вспомогательные окна.

| Функция | Описание |
|---|---|
| `void asegurarGrilla()` | В проектах, где требуется создание сетки (3D), создаёт под корнем простой объект с именем `Grilla` с `Transform` на y = -0.5 и компонентом `Grid`, если в сцене ещё нет объекта с таким именем. |
| `void configurarResolverObjetosScripts()` | Устанавливает в `ReflejoScripts` резолвер объектов по имени и резолвер компонентов, который разрешает `InterfaceComponent` и `Canvas` объекта по имени и получает имя объекта-владельца компонента. |
| `void configurarResolverObjetosEditor()` | Устанавливает те же резолверы объектов и компонентов, что и в режиме play, для использования в редакторе (сериализация и перетаскивание объектов в поля скриптов). |
| `void sincronizarAudioPlay(bool entrarEnPlay,bool conservarMusica=false)` | Внедряет аудиодвижок в `AudioSource` и `Musica` сцены; при входе в play воспроизводит те, у которых включено автовоспроизведение (не прерывая тот же список музыки, если `conservarMusica`), а при выходе останавливает их, дополнительно останавливая всю музыку и восстанавливая громкости, если музыка не сохраняется. |
| `void recargarEscenaDesdeDisco()` | Заново загружает текущую сцену с диска, предварительно освобождая неиспользуемые объекты, меши и текстуры, и восстанавливает выделение и раскрытые узлы дерева; ничего не делает, если файла сцены нет. Сообщает о перезагрузке в строке состояния. |
| `void limpiarDirtyEscena()` | Снимает отметку изменения с корня и со всех объектов сцены. |
| `bool guardarSnapshotSimulacion()` | Сохраняет сцену в памяти (индекс и по одному двоичному FOB2 на объект, с теми же байтами, что и при сохранении на диск, переназначая нулевые id живой сцены), чтобы восстановить её при остановке или перезапуске симуляции или при возврате к начальной сцене, и запоминает активную камеру. Проверяет снимок один раз при сохранении. Возвращает `false`, если не удалось создать допустимый снимок. |
| `bool snapshotSimulacionDisponible() const` | Указывает, есть ли в памяти допустимый снимок симуляции. |
| `bool restaurarSnapshotSimulacion()` | Проверяет снимок через `snapshotSimulacionDisponible` и восстанавливает его через `restaurarSnapshotSimulacionValidado`. Возвращает `false`, если допустимого снимка нет. |
| `bool restaurarSnapshotSimulacionValidado()` | Загружает сцену из снимка симуляции без повторной проверки, очищая игровой интерфейс, инструменты canvas и кеши рендерера, подготавливает сцену с сохранённой активной камерой и сохраняет выделение и открытые узлы дерева. Используется сбросом, который проверяет снимок до остановки скриптов. Возвращает `false`, если нет сериализатора. |
| `void eliminarSnapshotSimulacion()` | Освобождает снимок симуляции в памяти, если он существует. |
| `void conectarEscenasScript()` | Настраивает, какие сцены доступны, и публикует для скриптов сервисы сцен (запрос смены по имени или индексу, перезагрузка, запрос текущей сцены, перенос или сохранение объектов между сценами); также позволяет сетевому серверу запрашивать смену сцены. |
| `void inicializarSimulacionEscena(bool porCambioEscena)` | Подготавливает симуляцию при входе в play или после смены сцены: при запуске play сохраняет метку отмены и состояние изменений, запускает каталог сцен и создаёт snapshot (только в редакторе); затем синхронизирует твёрдые тела с их объектами, запускает аудио, внедряет сервисы скриптов и ставит в очередь загрузку скриптов. Тела берутся из представления `RigidBody` реестра. |
| `void ejecutarInicioScriptsEscena()` | Вызывает `iniciarSiNecesario` для каждого скрипта активных объектов, разрешая каждый объект по хэндлу, чтобы допускать добавления и удаления во время обхода. Объекты берутся из представления `Script` реестра; их handles копируются до вызова скриптов. |
| `void sincronizarScriptsActivosEscena()` | Вызывает `sincronizarEstadoActivo` в каждом скрипте всех объектов (активных и неактивных), чтобы выдать `onEnable` и `onDisable` в соответствии с их состоянием, разрешая каждый объект по handle. Объекты берутся из представления `Script` реестра; их handles копируются до вызова скриптов. |
| `void aplicarCambioEscenaPendiente()` | Применяет смену сцены, запрошенную скриптом: уведомляет о выгрузке, извлекает постоянные или переносимые поддеревья, останавливает скрипты покидаемой сцены, загружает целевую (из снимка, если она начальная), удаляет дубликаты уникальных постоянных объектов, восстанавливает перенесённые поддеревья и запускает новую сцену с её скриптами. |
| `void avisarEscenaCargadaSiCorresponde()` | Если установлена отметка уведомления о загрузке и компилировать больше нечего, отправляет скриптам уведомление и событие загрузки сцены и освобождает сетевые сообщения, удержанные во время загрузки. |
| `bool cargarEscenaJuego(const CatalogoEscenasJuego::Escena & escena)` | Загружает сцену каталога из её файлов и манифеста ассетов, подготавливает её с активной камерой и освобождает неиспользуемые меши и текстуры. Возвращает `false`, если сериализатора нет или файл сцены не существует. |
| `void prepararEscenaCargadaJuego(int camaraActivaId,bool preservarEstado=false)` | Регистрирует твёрдые тела загруженной сцены, удаляет инспекторы, заново привязывает дерево объектов (сохраняя его состояние при `preservarEstado`) без выделения, сбрасывает кэш и счётчик камер и активирует камеру с заданным id. |
| `bool llevarObjetoAEscena(GameObject * objeto)` | Помечает объект для переноса в следующую сцену. Возвращает `false` вне play, если это корень или он не принадлежит сцене. |
| `bool mantenerObjetoEntreEscenas(GameObject * objeto,bool mantener)` | Добавляет объект в список сохраняемых между сценами или удаляет его оттуда; при удалении также исключает его из уникальных сохраняемых. Возвращает `false` вне play, если это корень или он не принадлежит сцене. |
| `bool mantenerObjetoUnicoEntreEscenas(GameObject * objeto,const std::string & clave,bool reemplazarCopiasPorNombre=false)` | Регистрирует объект как уникальный сохраняемый с заданным ключом. Если с этим ключом уже есть другой живой объект, деактивирует этот, запрашивает его уничтожение и возвращает `false`; также возвращает `false` вне play, при пустом ключе или если объект недопустим. |
| `bool esObjetoPersistente(const GameObject * objeto) const` | Указывает, помечен ли объект как сохраняемый между сценами во время play: какая-либо метка хранит этот адрес, и её handle по-прежнему разрешается в него. Полученный указатель не разыменовывается. |
| `void pintarPanelSceneView()` | Отрисовывает окно панели сцены редактора с панелью управления, текстурой рендера (или рамкой симулятора телефона) и наложением статистики и сохраняет его прямоугольник и то, находится ли над ним мышь. В игровом режиме или при скрытом GUI ничего не отрисовывает. |
| `void pintarViewportsGUI()` | Отрисовывает по окну для каждого предпросмотра камеры с его вертикально перевёрнутой текстурой и принимает перетаскиваемые на него файлы для создания соответствующего объекта. |
| `void pintarInterfacesJuego()` | Отрисовывает рамку симулятора телефона в play, когда он активен, и веб-HUD игрового интерфейса, получающий ввод, если ImGui не захватывает мышь. |
| `void actualizarInterfazNativa()` | Обновляет состояние виджетов нативного интерфейса с учётом активной камеры и ввода скриптов перед выполнением скриптов кадра. |
| `void pintarInterfazNativa()` | Отрисовывает нативный интерфейс (экранный canvas) сцены. |
| `VistaEscena vistaEscenaEditor(bool usarPanelSceneView) const` | Возвращает вид сцены редактора: прямоугольник панели сцены и признак наведения мыши или всё окно и признак того, что ImGui не захватывает мышь. |
| `PantallaCanvasEditor pantallaCanvasEditor() const` | Возвращает фиксированный экран симулятора телефона (позиция, масштаб и разрешение), когда он активен в редакторе, или нефиксированный экран в противном случае. |
| `bool interfazNativaHabilitada() const` | Сообщает, включён ли нативный интерфейс: в экспортированной игре или в игровом режиме. |
| `void pintarVistaInterfaz()` | Отрисовывает окно предпросмотра интерфейса редактора для выбранного объекта. |
| `void pintarMenuContextualViewport()` | Отрисовывает контекстное меню вьюпорта с действиями создания простого объекта и добавления камеры. |
| `void encolarScriptsIniciales()` | Ставит скрипты сцены в очередь компилятора скриптов при запуске симуляции. |
| `void procesarColaCompilacion()` | Продвигает очередь компиляции и загрузки скриптов сцены. |
| `void limpiarColaCompilacion()` | Очищает очередь компиляции скриптов сцены. |
| `GameScene(GUIManager * managerGUI,Rendering::Backend::IRenderBackend & backend)` | Создаёт сцену со всеми её подсистемами поверх заданного бэкенда; при `GUIManager` также создаёт гизмо, предпросмотр материалов и отслеживатель изменений и привязывает GUI редактора. Обеспечивает наличие сетки и устанавливает механизмы разрешения скриптов. |
| `~GameScene()` | Отвязывает GUI и компилятор, удаляет резолверы скриптов, удаляет снимок, освобождает ресурсы рендерера и игрового интерфейса и очищает сцену. |
| `ListaDE<GameObject * > * getGameObjectsScene()` | Обновляет представление объектов реестра и возвращает список `GameObject` сцены. |
| `void saveScene(const std::string & filename)` | Сохраняет сцену с заданным префиксом, очищает отметки изменений, заново генерирует манифест ассетов `SceneAssets.json` и регистрирует сохранение в трекере изменений. |
| `bool isStart()` | Сообщает, выполняется ли симуляция (режим play). |
| `void setStart(bool activo)` | Устанавливает, выполняется ли симуляция; это решает машина состояний в начале каждого кадра. |
| `void setModoJuego(bool juego)` | Устанавливает, находится ли сцена в игровом режиме (без GUI редактора) или в режиме отладки. |
| `void solicitarResetSimulacion()` | Запрашивает восстановление симуляции в начальное состояние при следующем `update`, если она выполняется. |
| `void cerrarSimulacionAntesDeGuardar()` | Завершает симуляцию перед сохранением: если она выполнялась, вызывает `update` остановки, который восстанавливает предыдущее состояние; иначе только удаляет снимок. |
| `void limpiarRuntimeSimulacion(bool finPartida=true)` | Останавливает скрипты (`detener`), очищает очередь компиляции, останавливает аудио и отключает сервисы скриптов; при `finPartida` дополнительно ожидает сохранения, отменяет задачи, удаляет постоянные объекты, отключает сеть и очищает данные игры и слушателей событий. |
| `bool isSimulacionPausada() const` | Сообщает, находится ли симуляция на паузе. |
| `void setSimulacionPausada(bool pausada)` | Приостанавливает или возобновляет симуляцию, не выходя из play. |
| `void loadScene(const std::string & pathTxt,const std::string & semiPath)` | Загружает сцену из индекса и каталога бинарных файлов: выводит каталог `Memory` проекта, применяет манифест ассетов, регистрирует твёрдые тела, в редакторе обеспечивает наличие сетки и исправляет несуществующие пути (сохраняя, если они были), освобождает неиспользуемые ресурсы и регистрирует загрузку в трекере изменений. |
| `bool tieneCambiosSinGuardar() const` | Указывает, помечает ли трекер изменений сцену как имеющую несохранённые изменения. |
| `void limpiarDeshacer()` | Очищает историю отмены редактора и сбрасывает размер, зарегистрированный в трекере изменений. |
| `static bool validarIndiceSnapshot(const std::string & indicePath,const std::string & directorioScene)` | Проверяет индекс снимка: непустой файл должен перечислять хотя бы один объект, и каждое перечисленное имя (без маркеров и комментариев) должно быть непустым файлом в `directorioScene`. |
| `void fijarFuenteEscenas(std::function<CatalogoEscenasJuego::Catalogo ()> fuente)` | Задаёт функцию, предоставляющую каталог сцен игры при входе в play. |
| `bool solicitarCambioEscena(const std::string & nombreOId)` | Запрашивает переход к сцене с этим именем или id; переход применяется в конце `update`. Возвращает `false` вне play или если сцена недоступна. |
| `const std::string & escenaJuegoActual() const` | Возвращает id текущей сцены игры. |
| `void configurarProyecto(const std::string & nombreProyecto)` | Настраивает активный проект: задаёт его имя, создаёт его каталог `Memory`, загружает оттуда действия ввода и конфигурацию производительности и связывает окно Git с проектом. |
| `AudioEngine * getAudioEngine() const` | Возвращает аудиодвижок сцены. |
| `void GUI()` | Отрисовывает GUI редактора: дерево объектов, инспектор, панель сцены, предпросмотры, вспомогательные окна, строку состояния, панель сцен, строку меню, терминал, текстовый редактор и мастерскую эффектов, с прозрачностью в зависимости от видимости редактора. Без `GUIManager` ничего не делает. |
| `void pintarVentanaCamaras()` | Отрисовывает окно камер со списком камер сцены для выбора активной, включения её предпросмотра или удаления, а также кнопкой создания камеры в активном виде. |
| `void pintarVentanaAccionesJuego()` | Отрисовывает окно редактирования действий ввода игры. |
| `void pintarVentanaRendimiento()` | Отрисовывает окно переключателей производительности, которое сохраняет их в файл проекта. |
| `void pintarVentanaGit()` | Отрисовывает окно управления версиями, заблокированное во время выполнения симуляции. |
| `void solicitarMenuContextualViewport(float x,float y)` | Запрашивает открытие контекстного меню viewport в заданной позиции; в игровом режиме игнорируется. |
| `void update(float deltaTime)` | Продвигает один кадр: музыка, отслеживание внешних изменений, нативный интерфейс и частицы; управляет перезапуском и переходами входа в play и выхода из него (с восстановлением снимка); а в play без паузы и активного гизмо продвигает физику, уведомляет о контактах и коллизиях, обрабатывает задачи, обновляет объекты и применяет запрошенные скриптами добавления, удаления и смены сцены. Перед выпуском частиц вычисляет глобальные трансформации в прямом порядке через `SceneRegistry::actualizarTransformsGlobales`. |
| `void emitirParticulas(float deltaTime)` | Заставляет каждый активный `EmisorParticulas` испускать частицы из его глобальной позиции и вращения, уменьшая испускание в зависимости от расстояния до камеры последнего кадра, если это настроено. Ничего не делает при неположительном `deltaTime`. Обходит представление `EmisorParticulas` реестра. |
| `void registrarTeclaScript(int key,int action)` | Регистрирует событие клавиатуры во вводе скриптов и в игровом интерфейсе. |
| `void registrarMouseScript(double x,double y)` | Регистрирует движение мыши во вводе скриптов. |
| `void registrarBotonMouseScript(int button,int action)` | Регистрирует событие кнопки мыши во вводе скриптов. |
| `void registrarGamepadScript(const unsigned char * botones,int numBotones,const float * ejes,int numEjes)` | Обновляет состояние кнопок и осей геймпада во вводе скриптов. |
| `void descartarDeltaMouseScript()` | Отбрасывает накопленное смещение мыши во вводе скриптов. |
| `InputScripts & getInputScripts()` | Возвращает ввод скриптов сцены. |
| `const InputScripts & getInputScripts() const` | Возвращает ввод скриптов сцены как константную ссылку. |
| `bool cargarAccionesJuego(const std::string & rutaArchivo,bool esBase=true)` | Загружает действия ввода из файла как базовые или как профиль игрока. Возвращает `true` при успехе. |
| `bool guardarAccionesJuego() const` | Сохраняет профиль действий ввода. Возвращает `true` при успехе. |
| `bool cursorBloqueadoPorScripts() const` | Указывает, заблокировали ли скрипты курсор. |
| `bool ratonSobreInterfazNativa() const` | Сообщает, находится ли мышь над виджетом нативного интерфейса. |
| `bool resolverCentroWidgetCanvas(const std::string & nombreWidget,float & outX,float & outY)` | Ищет по имени видимый виджет в экранных canvas, начиная с последнего, и записывает его центр в координатах окна (с учётом симулятора телефона). Возвращает `false`, если не находит. |
| `void actualizarCanvas3D(const EntradaUI & entrada,Vec2UI raton,float anchoVista,float altoVista,bool capturado)` | Обновляет взаимодействие 3D-canvas с вводом UI, позицией мыши и размером вида, используя активную камеру. |
| `void gameScene()` | Рисует кадр: собирает источники света, формирует `FrameContext`, выбирает цель (панель, полный экран или переход между ними), обновляет слушателя аудио, отрисовывает сцену, обрабатывает инструменты тайлмапа, ландшафта и canvas, выделение, GUI, перетаскивание файлов, игровые интерфейсы, экран загрузки и гизмо. Перед сбором источников света вычисляет глобальные трансформации в прямом порядке через `SceneRegistry::actualizarTransformsGlobales`. |
| `void setGizmoOperation(OperacionGizmo operation)` | Устанавливает операцию гизмо (перемещение, вращение или масштабирование). |
| `void setProveedorAtajos(std::function<const MapaAtajosEditor * ()> proveedor)` | Устанавливает функцию, предоставляющую гизмо карту сочетаний клавиш редактора. |
| `OperacionGizmo getGizmoOperation() const` | Возвращает операцию гизмо или `Trasladar`, если гизмо нет. |
| `bool isGizmoGlobal() const` | Сообщает, работает ли гизмо в глобальных координатах. |
| `void setGizmoGlobal(bool global)` | Устанавливает, работает ли гизмо в глобальных или локальных координатах. |
| `bool isGizmoCapturingInput() const` | Сообщает, захватывает ли гизмо ввод. |
| `bool gizmoInUse() const` | Сообщает, манипулируют ли гизмо. |
| `void alternarGuiaEje(int eje)` | Переключает направляющую заданной оси на выбранном объекте; без выделения удаляет её. |
| `int getGuiaEje() const` | Возвращает ось активной направляющей или -1, если её нет. |
| `bool hayGuiaEje() const` | Сообщает, есть ли активная направляющая оси. |
| `void clearGuiaEje()` | Убирает активную направляющую оси. |
| `void mostrarMensaje(const std::string & mensaje)` | Показывает сообщение в строке состояния редактора; без `GUIManager` ничего не делает. |
| `GameObject * pickObject(float mouseX,float mouseY)` | Возвращает объект под позицией мыши с камерой вьюпорта или `nullptr`, если гизмо нет или объекта нет. |
| `CameraComponent * getActiveCamera()` | Возвращает активную камеру игры, при необходимости создавая её в зависимости от размерности проекта. |
| `CameraComponent * getEditorCamera()` | Возвращает свободную камеру редактора. |
| `GameObject * getEditorCameraObject()` | Возвращает объект свободной камеры редактора. |
| `CameraComponent * getViewportCamera()` | Возвращает камеру вьюпорта: игровую в игровом режиме или в экспортированной игре и камеру редактора в остальных случаях. |
| `GameObject * getViewportCameraObject()` | Возвращает объект камеры вьюпорта по тому же критерию, что и `getViewportCamera`. |
| `CamaraEdicion obtenerEstadoCamaraEdicion() const` | Возвращает сохраняемое состояние камеры редактора. |
| `void aplicarEstadoCamaraEdicion(const CamaraEdicion & estado)` | Применяет сохранённое состояние к камере редактора. |
| `void setDimension(DimensionProyecto dimension)` | Устанавливает размерность проекта (2D или 3D) и настраивает под неё камеры. |
| `DimensionProyecto getDimensionProyecto() const` | Возвращает размерность проекта. |
| `void setActiveCamera(GameObject * object)` | Устанавливает объект активной камеры игры. |
| `int getActiveCameraId() const` | Возвращает id активной камеры или -1, если её нет. |
| `void setActiveCameraById(int id)` | Устанавливает активную камеру по id объекта. |
| `GameObject * agregarCamaraEnVistaActiva()` | Создаёт камеру в позиции активного вида и возвращает её или `nullptr`, если создать не удалось. |
| `GameObject * crearObjetoSimple()` | Создаёт простой объект под корнем через отменяемую команду и выделяет его. Возвращает `nullptr` в игровом режиме или если отсутствуют контроллер или реестр. |
| `void toggleEditorInterfaces()` | Переключает видимость GUI редактора. |
| `void setMenuActivo(bool activo)` | Показывает или скрывает GUI редактора. |
| `void habilitarEditorInmediato()` | Показывает GUI редактора без перехода вьюпорта. |
| `bool isEditorActivo() const` | Сообщает, видим ли GUI редактора. |
| `bool isEditorGUIVisible() const` | Сообщает, видим ли GUI редактора. |
| `float alphaEditorGUI() const` | Возвращает непрозрачность GUI редактора: 0 в игровом режиме или без редактора, плавную кривую во время перехода окна просмотра и 1 или 0 в зависимости от его видимости. |
| `bool isModoJuego() const` | Сообщает, находится ли сцена в игровом режиме. |
| `bool ratonSobreSceneView() const` | Сообщает, активна ли панель сцены и находится ли над ней мышь. |
| `ModoViewport getModoViewport() const` | Возвращает режим взаимодействия viewport или `Seleccion`, если контроллера нет. |
| `void setModoViewport(ModoViewport modo)` | Устанавливает режим взаимодействия с viewport. |
| `bool viewportPanBloqueado() const` | Указывает, заблокирована ли прокрутка viewport: гизмо или canvas используют мышь либо активен инструмент ландшафта или тайлмапа над объектом с `Tilemap`. |
| `float altoViewportActivo() const` | Возвращает высоту панели сцены, если она активна, или высоту последнего framebuffer (по умолчанию 720). |
| `void solicitarSeleccionClic(float x,float y,bool conShift)` | Регистрирует щелчок выделения в заданной позиции, с Shift или без, для обработки в следующем кадре. |
| `void clearSelection()` | Снимает выделение в дереве объектов. |
| `std::vector<GameObject * > objetosVisiblesArbol() const` | Возвращает объекты в видимом порядке дерева редактора (без корня) или все объекты сцены, если дерево не даёт ни одного. |
| `SistemaParticulas & getSistemaParticulas()` | Возвращает систему частиц сцены. |
| `const SistemaParticulas & getSistemaParticulas() const` | Возвращает систему частиц сцены в виде константной ссылки. |
| `EditorController * getEditorController()` | Возвращает контроллер редактора. |
| `const EditorController * getEditorController() const` | Возвращает контроллер редактора как константный указатель. |
| `float getSensibilidadCamara() const` | Возвращает чувствительность вращения камеры редактора (0.15 без менеджера камер). |
| `void setSensibilidadCamara(float sensibilidad)` | Устанавливает чувствительность вращения камеры редактора. |
| `float getSensibilidadMovimientoCamara() const` | Возвращает чувствительность перемещения камеры редактора (1 без менеджера камер). |
| `void setSensibilidadMovimientoCamara(float sensibilidad)` | Устанавливает чувствительность движения камеры редактора. |
| `const Apariencia & getApariencia() const` | Возвращает профиль оформления сцены. |
| `void setApariencia(const Apariencia & valor)` | Заменяет профиль внешнего вида сцены. |
| `PropiedadesEscena * propiedadesEscena() const` | Возвращает компонент `PropiedadesEscena` корня или `nullptr`, если его нет. |
| `void colorFondo(float out[3]) const` | Записывает цвет фона кадра: собственный 2D-фон сцены в 2D-проектах, если он включён, или эффективный фон профиля оформления. |
| `void aplicarPropiedadesEscena()` | Применяет фоновое освещение из свойств сцены к системе освещения и её гравитацию к физике, если она изменилась. |
| `bool getVentanaCamarasAbierta() const` | Сообщает, открыто ли окно камер. |
| `void setVentanaCamarasAbierta(bool abierta)` | Открывает или закрывает окно камер. |
| `bool getVentanaAccionesAbierta() const` | Сообщает, открыто ли окно игровых действий. |
| `void setVentanaAccionesAbierta(bool abierta)` | Открывает или закрывает окно игровых действий. |
| `void setVentanaRendimientoAbierta(bool abierta)` | Открывает или закрывает окно производительности. |
| `void setVentanaGitAbierta(bool abierta)` | Открывает или закрывает окно контроля версий. |
| `void fijarGuardarProyecto(std::function<void ()> guardar)` | Задаёт функцию сохранения сцены и проекта, которую окно Git вызывает перед фиксацией версии. |
| `bool cargarRendimiento(const std::string & rutaArchivo)` | Загружает конфигурацию производительности из файла в `ConfigRendimiento::actual()` (значения по умолчанию, если файла нет), сообщая об ошибках через `stderr`. Возвращает `true` в случае успеха. |
| `bool guardarRendimiento() const` | Сохраняет текущую конфигурацию производительности в файл проекта. Возвращает `false`, если проект не настроен или запись не удалась. |
| `void setMargenesSegurosUI(float izquierda,float derecha,float arriba,float abajo)` | Устанавливает безопасные отступы экрана игрового интерфейса. |
| `bool compilacionEnCurso() const` | Указывает, есть ли скрипты, которые компилируются или загружаются. |
| `const std::string & cargaActual() const` | Возвращает имя загружаемого скрипта. |
| `std::size_t cargaHecha() const` | Возвращает количество скриптов, уже загруженных в текущей загрузке. |
| `std::size_t cargaTotal() const` | Возвращает общее количество скриптов текущей загрузки. |
| `const std::vector<ScriptRuntime::ResultadoCarga> & resultadosCarga() const` | Возвращает результаты загрузки каждого скрипта. |
| `void descargarScripts()` | Выгружает все скрипты сцены. |

#### `struct GameScene::ObjetoRetenido`

Объект, помеченный между кадрами для переноса в следующую сцену или сохранения между сценами: его адрес и его `ObjetoHandle`. Остаётся действительным, только пока реестр разрешает этот handle в тот же адрес.

#### `struct GameScene::PersistenteUnico`

Запись уникального постоянного объекта между сценами: ключ, объект, id исходной сцены, исходные id и имя и признак необходимости удалить копии с тем же именем в целевой сцене. Объект хранится вместе со своим `ObjetoHandle` и учитывается, пока реестр разрешает этот handle в тот же адрес.

### [`Scenes/GameSceneEscenasJuego.cpp`](../../FunshiEngineGL/src/Scenes/GameSceneEscenasJuego.cpp)

#### `struct GameScene::aplicarCambioEscenaPendiente::SubarbolTransferido`

Поддерево объектов, извлечённое из покидаемой сцены, с владением его объектами, для восстановления в целевой сцене.

#### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `bool archivosEscenaExisten(const CatalogoEscenasJuego::Escena & escena)` | Указывает, существует ли индексный файл сцены. |
| `bool esDescendienteDeAlguno(const GameObject * candidato,const std::unordered_set<const GameObject * > & conjunto)` | Указывает, принадлежит ли какой-либо предок объекта множеству. |
| `bool esElMismo(GameObject * objeto,ObjetoHandle handle,const GameObject * vivo)` | Указывает, является ли сохранённый экземпляр (адрес и handle) живым объектом `vivo`: тот же адрес и тот же handle. |
| `void quitarRigidBodiesDeSubarbol(GameObject * raiz,PhysicsEngine * fisica)` | Удаляет из физики твёрдые тела объекта и всех его потомков. |
| `void refrescarRigidBodiesDeSubarbol(GameObject * raiz,EditorController * editor)` | Повторно регистрирует в физике твёрдые тела объекта и всех его потомков. |
| `bool subarbolContiene(const GameObject * raiz,const GameObject * buscado)` | Указывает, является ли `buscado` корнем поддерева или одним из его потомков. |

### [`Scenes/GameSceneSimulacion.cpp`](../../FunshiEngineGL/src/Scenes/GameSceneSimulacion.cpp)

#### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `std::unordered_set<std::string> recolectarRutasTexturaEscena(ListaDE<GameObject * > * objs)` | Возвращает абсолютные пути всех текстур, используемых сценой: карт материалов, спрайтов, тайлсетов, частиц, слоёв ландшафта и граней skybox. |

### [`Scenes/VigilanteEscenaExterna.h`](../../FunshiEngineGL/src/Scenes/VigilanteEscenaExterna.h)

#### `class VigilanteEscenaExterna`

Отслеживает файлы сцены на диске (индекс, манифест и двоичные файлы `.db`) для обнаружения изменений, сделанных другими процессами, с debounce и поддерживает флаг `Memory/.editor_dirty` с PID редактора при наличии несохранённых локальных изменений.

| Функция | Описание |
|---|---|
| `VigilanteEscenaExterna()` | Конструктор по умолчанию: без настроенных путей. |
| `~VigilanteEscenaExterna()` | Деструктор: удаляет флаг несохранённых изменений. |
| `VigilanteEscenaExterna(const VigilanteEscenaExterna &) = delete` | Копирующий конструктор удалён: `VigilanteEscenaExterna` не копируется. |
| `VigilanteEscenaExterna & operator =(const VigilanteEscenaExterna &) = delete` | Удалённый оператор копирующего присваивания: `VigilanteEscenaExterna` нельзя копировать. |
| `void configurar(const std::string & directorioMemory,const std::string & pathTxt,const std::string & semiPath,float debounceSegundos=0.18f)` | Настраивает каталог `Memory` и пути отслеживаемой сцены, удаляет предыдущий флаг, создаёт `FileSystemWatcher` для `Memory/Binarios`, если он существует, и регистрирует текущую метку как синхронизированную. |
| `void marcarSincronizadoConDisco()` | Потребляет ожидающие изменения наблюдателя и регистрирует текущую метку диска как собственную. |
| `void fijarCambiosSinGuardar(bool sucia)` | Изменяет состояние несохранённых изменений; если состояние «грязное», создаёт `.editor_dirty` с `pid=<pid>`, иначе удаляет его. |
| `bool tieneCambiosSinGuardar() const` | Указывает, есть ли локальные несохранённые изменения. |
| `void limpiarBanderaDirty()` | Помечает сцену как не изменённую и удаляет файл `.editor_dirty`. |
| `bool actualizarYDetectarCambioExterno(float dt)` | Продвигает часы и при уведомлении наблюдателя или по истечении интервала опроса (2.5 с при нативном наблюдении, 0.35 с без него) сравнивает отпечаток диска. Возвращает `true` один раз, когда диск отличается от синхронизированного отпечатка и не изменился в течение окна debounce. |
| `static bool hayCambiosSinGuardarEnDisco(const std::string & directorioMemory,int * outPid=nullptr)` | Сообщает, существует ли `.editor_dirty` в каталоге `Memory` и принадлежит ли он живому процессу, возвращая его PID в `outPid`; если процесс не существует, удаляет файл и возвращает `false`. |
| `static std::string rutaBanderaDirty(const std::string & directorioMemory)` | Возвращает путь к `.editor_dirty` внутри каталога `Memory` или пустую строку, если каталог пуст. |
| `static SelloEscena calcularSelloDisco(const std::string & pathTxt,const std::string & semiPath)` | Вычисляет отпечаток сцены по индексу, его манифесту `SceneAssets.json` и файлам `.db` каталога двоичных файлов. |

#### `struct VigilanteEscenaExterna::SelloEscena`

Отпечаток состояния сцены на диске: максимальная дата изменения в наносекундах, количество файлов и общий объём в байтах.

| Функция | Описание |
|---|---|
| `bool operator ==(const SelloEscena & otro) const` | Сравнивает три поля метки. |
| `bool operator !=(const SelloEscena & otro) const` | Возвращает отрицание равенства. |

### [`Scenes/VigilanteEscenaExterna.cpp`](../../FunshiEngineGL/src/Scenes/VigilanteEscenaExterna.cpp)

#### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `int pidActual()` | Возвращает идентификатор текущего процесса. |
| `bool procesoEstaVivo(int pid)` | Сообщает, существует ли живой процесс с этим идентификатором. |
| `void acumularArchivo(const fs::path & ruta,VigilanteEscenaExterna::SelloEscena & sello)` | Если путь является обычным файлом, обновляет отпечаток его максимальной датой изменения в наносекундах, добавляет его размер и увеличивает количество файлов. |
| `std::string rutaManifiestoDesdeTxt(const std::string & pathTxt)` | Возвращает путь к манифесту `SceneAssets.json`, соответствующему индексу, оканчивающемуся на `BBDDObjetos.txt`, или пустую строку, если у него нет этого суффикса. |

## Scenes/Editor

Логика редактора сцен: контроллер, централизующий выделение, создание и удаление объектов, компоненты, физику и отмену/повтор; гизмо трансформации с выбором (picking); инструменты редактирования во viewport (Canvas 2D и 3D, тайлмап, ландшафт); перетаскивание файлов в сцену; множественное редактирование; отслеживание несохранённых изменений и несколько вспомогательных окон редактора (Git, игровые действия, производительность).

### [`Scenes/Editor/ArrastreArchivos.h`](../../FunshiEngineGL/src/Scenes/Editor/ArrastreArchivos.h)

#### `struct ArrastreArchivos::Destino`

Назначение файла, перетащенного в сцену: родительский объект (null для корня) и, если известна, позиция в мире, куда он был перетащен.

#### `struct ArrastreArchivos::Resultado`

Результат использования перетащенного файла: признак успеха, созданный или изменённый объект и причина при ошибке.

#### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `bool aceptaEnEscena(TipoArchivo tipo)` | Указывает, можно ли перетащить файл данного типа в сцену: любой, кроме `Desconocido` и `Proyecto`. |
| `bool aceptaEnObjeto(TipoArchivo tipo)` | Указывает, можно ли перетащить файл данного типа на объект; использует тот же критерий, что и `aceptaEnEscena`. |
| `Resultado crearDesdeArchivo(EditorController & editor,const std::string & ruta,const Destino & destino)` | Создаёт в сцене объект из перетащенного файла: создаёт экземпляры префабов, а для остальных файлов проверяет содержимое, создаёт объект с именем файла и соответствующим компонентом, размещает его в цели и вставляет через `CrearObjetoComando`, если есть менеджер команд. Возвращает `Resultado` с созданным объектом или причиной неудачи. |
| `Resultado aplicarAObjeto(EditorController & editor,GameObject & objeto,const std::string & ruta)` | Применяет перетащенный файл к существующему объекту: инстанцирует префабы как потомков или настраивает соответствующий компонент и, если он новый, добавляет его через `AgregarComponenteComando` при наличии менеджера команд. Возвращает `Resultado` с объектом или причиной ошибки. |

### [`Scenes/Editor/ArrastreArchivos.cpp`](../../FunshiEngineGL/src/Scenes/Editor/ArrastreArchivos.cpp)

#### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `Resultado fallo(const std::string & mensaje)` | Возвращает неудачный `Resultado` с указанным сообщением. |
| `bool contenidoValido(TipoArchivo tipo,const std::string & ruta,std::string & motivo)` | Проверяет, что файл можно использовать, прежде чем что-либо создавать: 3D-модели должны иметь формат, импортируемый Assimp, а изображения должны читаться. Возвращает `false` с причиной в `motivo`, если это не так. |
| `template<typename T> T * componenteDe(GameObject & objeto,std::unique_ptr<Component> & nuevo)` | Возвращает компонент типа `T` объекта, если он уже существует; иначе создаёт новый, помещает его в `nuevo`, не добавляя к объекту, и возвращает его указатель. |
| `bool configurar(EditorController & editor,GameObject & objeto,TipoArchivo tipo,const std::string & ruta,std::unique_ptr<Component> & nuevo)` | Настраивает в объекте компонент, соответствующий типу файла, указывающий на `ruta` (модель, спрайт, аудио, тайлмап с начальным слоем, эмиттер частиц, аниматор, граф анимации на существующем аниматоре, HTML-интерфейс или новый скрипт). Если компонент нужно создать, помещает его в `nuevo`; возвращает `false`, если тип не поддерживается. |
| `void colocar(GameObject * objeto,const Destino & destino)` | Перемещает объект в позицию цели, если у цели есть позиция, а у объекта есть `Transform`. |
| `Resultado instanciarPrefab(EditorController & editor,const std::string & ruta,GameObject * padre,const Destino & destino)` | Создаёт экземпляр префаба из `ruta` из библиотеки префабов редактора под `padre` и размещает его в месте назначения. Возвращает `Resultado` с созданным объектом или сбой, если префаб не удаётся прочитать или инстанцировать. |

### [`Scenes/Editor/DropEscena.h`](../../FunshiEngineGL/src/Scenes/Editor/DropEscena.h)

#### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `void procesar(EditorController & editor,CameraComponent * camara,ListaDE<GameObject * > * objetos,GizmoController * picking,bool modo2D,bool enPanelSceneView=false,bool sobreSceneView=false,float vpX=0.f,float vpY=0.f,float vpW=0.f,float vpH=0.f)` | Обрабатывает перетаскивание файла над видом сцены: отрисовывает рядом с курсором подсказку о действии и при отпускании добавляет скрипт к объекту под мышью или создаёт объект в указанной точке мира и выбирает его. Игнорирует перетаскивание над другим окном редактора; при ошибке сообщает в `stderr`. |

### [`Scenes/Editor/DropEscena.cpp`](../../FunshiEngineGL/src/Scenes/Editor/DropEscena.cpp)

#### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `bool puntoBajoMouse(CameraComponent * camara,bool modo2D,glm::vec3 & punto,bool enPanel,float vpX,float vpY,float vpW,float vpH)` | Вычисляет в `punto` мировую позицию под мышью, пересекая луч камеры с плоскостью Z = 0 в 2D или Y = 0 в 3D; если пересечения нет, использует точку на фиксированном расстоянии вдоль луча. Возвращает `false`, если камеры нет, область нулевая или луч невозможно построить. |
| `bool esScript(TipoArchivo tipo)` | Указывает, является ли тип файла скриптом (C++, Java, Rust или Kotlin). |

### [`Scenes/Editor/EdicionCanvasComun.h`](../../FunshiEngineGL/src/Scenes/Editor/EdicionCanvasComun.h)

#### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `inline GeometriaUI geometriaDe(const funshi::escena::RectTransformUI & d)` | Преобразует сериализованные данные `RectTransformUI` (якоря, опорная точка, позиция и размер) в `GeometriaUI`. |
| `inline void escribir(const GeometriaUI & g,funshi::escena::RectTransformUI & d)` | Копирует опорную точку, позицию и размер из `GeometriaUI` в данные `RectTransformUI`, не изменяя якоря. |
| `inline bool iguales(const funshi::escena::RectTransformUI & a,const funshi::escena::RectTransformUI & b)` | Сообщает, имеют ли два `RectTransformUI` в точности одинаковые якоря, опорную точку, позицию и размер. |
| `inline GameObject * hijoHacia(GameObject * ancestro,GameObject * objeto)` | Возвращает прямого потомка `ancestro` на пути к `objeto` или `nullptr`, если `ancestro` не содержит `objeto` (проходит не более 256 уровней). |
| `inline GameObject * elegirDelMismoNivel(GameObject * canvas,GameObject * seleccionado,GameObject * arriba)` | Возвращает элемент, который должен быть выбран щелчком по `arriba` (верхнему элементу под мышью): дочерний элемент общего с выделением предка, ведущий к `arriba`, так что щелчок по надписи кнопки выбирает кнопку. |

### [`Scenes/Editor/EdicionMultiple.h`](../../FunshiEngineGL/src/Scenes/Editor/EdicionMultiple.h)

#### `class EdicionMultiple::Replicador`

Тиражирует на остальные выбранные объекты изменения, сделанные в компоненте основного объекта: делает снимок его переменных перед отрисовкой панели, затем сравнивает и записывает различия, накапливая записи для создания единой команды отмены.

| Функция | Описание |
|---|---|
| `void antes(Component & primario,const std::string & clave)` | Сохраняет ключ и снимок переменных основного компонента перед отрисовкой его панели. |
| `std::size_t despues(Component & primario,const std::vector<GameObject * > & otros,const AlEscribir & alEscribir)` | Сравнивает текущие переменные основного компонента со снимком, записывает каждую изменённую переменную в такой же компонент других объектов, регистрируя исходные и итоговые значения, и обновляет снимок. Возвращает количество изменённых переменных. |
| `bool hayPendiente() const` | Сообщает, есть ли реплицируемые записи, ожидающие закрытия в команде. |
| `std::unique_ptr<IComando> cerrar(Localizar localizar,AlEscribir alEscribir)` | Создаёт уже применённую команду с ожидающими записями, которая находит объекты по идентификатору при отмене или повторе, и очищает список. Возвращает `nullptr`, если записей нет. |
| `void descartar()` | Отбрасывает ожидающие записи, не создавая команды. |
| `const std::vector<Escritura> & escrituras() const` | Возвращает список ожидающих записей. |

#### `struct EdicionMultiple::Replicador::Escritura`

Тиражируемая запись в объект: идентификатор объекта, ключ компонента, имя переменной и её исходное и итоговое значения в текстовом виде.

#### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `std::string clave(Component & componente)` | Возвращает ключ, идентифицирующий один и тот же компонент в разных объектах: имя типа и, для `Script`, дополнительно путь к его файлу. |
| `std::string tipoDeClave(const std::string & clave)` | Возвращает тип каталога, содержащийся в ключе, то есть текст до первого `:` (`"Script:ruta"` даёт `"Script"`). |
| `Component * buscar(GameObject & objeto,const std::string & clave)` | Возвращает первый компонент объекта с указанным ключом или `nullptr`, если таких нет. |
| `std::vector<std::string> clavesComunes(const std::vector<GameObject * > & objetos)` | Возвращает ключи компонентов, присутствующих во всех объектах, в порядке их появления в первом объекте и без повторов. |
| `bool tieneVariables(const std::string & clave)` | Указывает, знает ли каталог свойств переменные для типа ключа, то есть можно ли реплицировать его изменения. |
| `Valores leer(Component & componente,const std::string & clave)` | Возвращает пары (имя, значение в текстовом виде) переменных каталога для компонента или пустой список, если у типа нет переменных. |

### [`Scenes/Editor/EdicionMultiple.cpp`](../../FunshiEngineGL/src/Scenes/Editor/EdicionMultiple.cpp)

#### `class EdicionMultiple::(анонимное)::ComandoReplica`

Команда отмены, применяющая набор тиражируемых записей к нескольким объектам: при выполнении записывает итоговые значения, а при отмене восстанавливает исходные в обратном порядке, находя объекты по идентификатору.

| Функция | Описание |
|---|---|
| `ComandoReplica(std::vector<Replicador::Escritura> escrituras,Replicador::Localizar localizar,Replicador::AlEscribir alEscribir)` | Конструктор: сохраняет записи, функцию поиска объектов по идентификатору и callback, вызываемый после каждой записи. |
| `void ejecutar() override` | Записывает в каждый объект итоговое значение каждой реплицированной записи. |
| `void deshacer() override` | Восстанавливает в обратном порядке исходное значение каждой реплицированной записи. |
| `std::string descripcion() const override` | Возвращает описание команды для истории: "Editar varios objetos". |
| `void aplicar(const Replicador::Escritura & e,const std::string & valor)` | Находит объект записи, записывает в него указанное значение и, если запись успешна, вызывает последующий callback. |

#### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `template<typename F> void recorrer(GameObject & objeto,F && f)` | Обходит компоненты объекта, вызывая `f` для каждого, и останавливается, когда `f` возвращает `true`. |
| `bool escribirEn(GameObject & objeto,const std::string & k,const std::string & variable,const std::string & valor)` | Записывает `valor` в переменную `variable` компонента с ключом `k` объекта, используя каталог свойств. Возвращает `false`, если компонент или свойство не существуют или запись не удалась. |

### [`Scenes/Editor/EditorController.h`](../../FunshiEngineGL/src/Scenes/Editor/EditorController.h)

#### `struct PrefabLibraryDeleter`

Удалитель для `std::unique_ptr<PrefabLibrary>`, определённый в `.cpp`, позволяющий использовать указатель без включения полного определения в заголовок.

| Функция | Описание |
|---|---|
| `void operator ()(PrefabLibrary * ptr)` | Уничтожает указанную `PrefabLibrary`. |

#### `struct GizmoTarget`

Цель гизмо: редактируемый локальный `Transform`, глобальный transform родительского контекста, с которым он компонуется, и объект-владелец, чей `RigidBody` синхронизируется по завершении. Позволяет тем же гизмо редактировать transform объекта или локальное смещение компонента, например коллайдера.

#### `class EditorController`

Контроллер операций редактора над сценой, который не владеет реестром и физическим миром, а получает их через внедрение. Является единственным источником одиночного и множественного выделения, цели гизмо и направляющей оси; создаёт, удаляет, перемещает и дублирует объекты, добавляет и удаляет компоненты с синхронизацией физики, публикует события сцены и содержит менеджер команд, инструменты тайлмапа и ландшафта и библиотеку префабов.

| Функция | Описание |
|---|---|
| `bool proyectoEs2D() const` | Сообщает, является ли текущий проект 2D согласно внедрённому поставщику размерности. |
| `void notificarCambioSeleccion(GameObject * anteriorPrimario)` | Если основной объект изменился, очищает цель гизмо и направляющую оси; затем публикует событие `ObjectSelected` с текущим основным объектом. |
| `void depurarSeleccionSubarbol(GameObject * raizSubarbol)` | Убирает из выделения указанный корень и всех его потомков и, если основной объект был среди них, выбирает основным последний оставшийся и уведомляет об изменении. |
| `EditorController(SceneRegistry * scene,PhysicsEngine * physics=nullptr,EventBus * events=nullptr,AssetManager * assetsManager=nullptr)` | Конструктор: сохраняет внедрённые реестр сцены, физический движок, шину событий и менеджер ассетов и создаёт библиотеку префабов. |
| `void setScene(SceneRegistry * scene)` | Изменяет реестр сцены и очищает выделение и цель гизмо. |
| `SceneRegistry * getScene() const` | Возвращает связанный реестр сцены. |
| `void setDimensionProvider(std::function<DimensionProyecto ()> provider)` | Внедряет поставщика размерности проекта; без него контроллер предполагает 3D и не ограничивает оси. |
| `void setEventBus(EventBus * events)` | Назначает шину событий, в которую публикуются изменения сцены. |
| `void setAssetManager(AssetManager * assetsManager)` | Назначает менеджер ассетов мешей, который передаётся создаваемым моделям. |
| `AssetManager * getAssetManager() const` | Возвращает менеджер ассетов сеток, к которому обращаются панели, нуждающиеся в данных модели. |
| `PrefabLibrary * getPrefabLibrary()` | Возвращает библиотеку префабов редактора. |
| `const PrefabLibrary * getPrefabLibrary() const` | Возвращает библиотеку префабов редактора в режиме только для чтения. |
| `GameObject * createGameObject(std::unique_ptr<GameObject> object,GameObject * parent=nullptr)` | Внедряет менеджер ассетов в `Model` объекта, если он есть, вставляет объект в сцену под `parent` и публикует `ObjectCreated`. Возвращает вставленный объект (невладеющий указатель) или `nullptr`, если сцены нет. |
| `bool deleteGameObject(GameObject * object)` | Удаляет объект из сцены вместе со всем его поддеревом (если это корень, очищает сцену) с помощью `extraerSubarbol` и уничтожает узлы от дочерних к родителю. Возвращает `false`, если объекта нет в сцене. |
| `bool deleteObjectByID(int id)` | Ищет объект по идентификатору среди объектов сцены и корня и удаляет его с помощью `deleteGameObject`. Возвращает `false`, если объект не найден или не может быть удалён. |
| `bool reparentGameObject(GameObject * object,GameObject * parent)` | Изменяет родителя объекта в сцене и, если он изменился, перестраивает его физическое тело, чтобы сохранить позу, и публикует `ObjectReparented`. Возвращает `true`, если родитель изменился. |
| `GameObject * duplicarObjeto(GameObject * original,GameObject * parent)` | Выполняет глубокое копирование объекта и его поддерева с уникальными именами как дочернего для `parent` (или корня), вставляет каждую копию и перестраивает физические тела тех, у которых есть `RigidBody`. Возвращает копию корня или `nullptr`, если оригинал недопустим или является корнем сцены. |
| `std::vector<std::unique_ptr<GameObject>> extraerSubarbol(GameObject * object)` | Извлекает поддерево объекта, не уничтожая его, чтобы его можно было восстановить при отмене: удаляет его тела из физического мира, очищает выделение и цель гизмо, удаляет его из реестра и публикует `ObjectDeleted` для каждого объекта. Возвращает извлечённые узлы или пустой список, если объект недопустим или является корнем. |
| `GameObject * restaurarSubarbol(std::vector<std::unique_ptr<GameObject>> nodos,GameObject * parent)` | Восстанавливает извлечённое поддерево под `parent` (корнем, если он нулевой или отсутствует в сцене), заново регистрирует его физические тела и публикует `ObjectCreated`. Возвращает восстановленный корень или `nullptr` при неудаче. |
| `void clearScene()` | Удаляет из физического мира тела всех объектов, очищает сцену, выделение и цель гизмо и публикует `SceneCleared` и пустое выделение. |
| `bool addComponent(GameObject * object,std::unique_ptr<Component> component)` | Добавляет компонент к объекту, если это разрешает каталог компонентов: внедряет менеджер ассетов в модели, ограничивает `RigidBody` плоскостью в 2D-проектах и регистрирует их в физике, помечает объект как изменённый и публикует `ComponentStructureChanged`. Возвращает `false`, если добавить не удалось. |
| `bool removeComponent(GameObject * object,Component * component)` | Удаляет и уничтожает компонент объекта с помощью `extraerComponente`. Возвращает `true`, если компонент был у объекта. |
| `std::unique_ptr<Component> extraerComponente(GameObject * object,Component * component)` | Извлекает компонент из объекта, не уничтожая его, для отмены: предварительно очищает цель гизмо, если она указывает на него, отсоединяет коллайдер от `RigidBody` объекта и удаляет затронутые тела из физического мира; публикует `ComponentStructureChanged`. Возвращает извлечённый компонент или `nullptr`, если его не было. |
| `bool aplicarBytesComponente(GameObject * object,Component * target,const std::vector<char> & bytes)` | Применяет двоичный снимок буфера обмена компонентов к существующему компоненту объекта, предварительно удаляя его `RigidBody` из физического мира и затем синхронизируя физику, коллайдеры, transform или тайлмап в зависимости от типа. Возвращает `true`, если применение прошло успешно. |
| `void registerSceneRigidBodies()` | Обходит все объекты сцены, включая корень, и перестраивает и регистрирует в физическом мире тело тех из них, у которых есть `RigidBody`; используется после загрузки сцены. |
| `void refreshRigidBody(GameObject * object)` | Перестраивает физическое тело объекта: инвалидирует кэшированную форму коллизии, при необходимости применяет 2D-ограничения, удаляет старое тело из мира, создаёт новое и снова добавляет его. Ничего не делает, если у объекта нет `RigidBody`. |
| `void sincronizarTerrenos(ListaDE<GameObject * > * objetos)` | Актуализирует коллизию ландшафтов из списка: если изменился регион, заново регистрирует тело в мире, а если изменился весь ландшафт, перестраивает его. Вызывается один раз за кадр. Получив линейное представление своей сцены, обходит представление `TerrenoCollider` реестра. |
| `void sincronizarTilemaps(ListaDE<GameObject * > * objetos)` | Перестраивает физическое тело объектов из списка, `TilemapCollider` которых сообщает об изменениях ячеек, слоёв или форм коллизии. Если в процессе нет ни одного живого `TilemapCollider`, выходит, не обходя список. Получив линейное представление своей сцены, обходит представление `TilemapCollider` реестра. |
| `GameObject * getSelectedObject() const` | Возвращает основной объект выделения или `nullptr`, если выделения нет. |
| `const std::vector<GameObject * > & getSeleccion() const` | Возвращает множественное выделение по порядку, включающее основной объект, если он есть. |
| `std::size_t cantidadSeleccion() const` | Возвращает количество выбранных объектов. |
| `bool estaSeleccionado(const GameObject * object) const` | Указывает, входит ли объект в выделение. |
| `void selectObject(GameObject * object)` | Выделяет только указанный объект (или очищает выделение при `nullptr`) и уведомляет об изменении; игнорирует объекты, не принадлежащие сцене. |
| `void agregarASeleccion(GameObject * object)` | Добавляет объект к множественному выделению и делает его основным, удаляя корень, если он был выделен; если объект является корнем, выделяет только его. Игнорирует объекты, отсутствующие в сцене. |
| `void quitarDeSeleccion(GameObject * object)` | Удаляет объект из выделения и, если он был основным, делает основным последний оставшийся; уведомляет об изменении, только если объект был выделен. |
| `void alternarSeleccion(GameObject * object)` | Удаляет объект из выделения, если он уже был выделен, или добавляет его в противном случае. |
| `void seleccionarLista(const std::vector<GameObject * > & objetos,GameObject * primario=nullptr)` | Заменяет выделение допустимыми объектами списка, без корня и объектов вне сцены, и использует `primario` как основной, если он включён, а иначе последний; уведомляет об изменении. |
| `std::vector<GameObject * > seleccionSinDescendientes() const` | Возвращает выделение без корня, без объектов вне сцены и без объектов, предок которых также выделен, для применения пакетных операций. |
| `void clearSelection()` | Очищает выделение. |
| `void setGizmoTarget(const GizmoTarget & target)` | Устанавливает transform, который должен редактировать гизмо вместо transform выделенного объекта. |
| `void clearGizmoTarget()` | Сбрасывает цель гизмо в пустое значение. |
| `bool hasGizmoTarget() const` | Сообщает, есть ли внешняя цель гизмо с локальным transform. |
| `const GizmoTarget & getGizmoTarget() const` | Возвращает текущую цель гизмо. |
| `int getGuiaEje() const` | Возвращает ось активной направляющей (0 = X, 1 = Y, 2 = Z) или -1, если направляющей нет. |
| `bool hayGuiaEje() const` | Сообщает, есть ли активная направляющая оси. |
| `void setGuiaEje(int eje)` | Устанавливает указанную направляющую оси; любое значение вне диапазона от 0 до 2 отключает её. |
| `void alternarGuiaEje(int eje)` | Включает направляющую указанной оси или выключает её, если это уже была эта ось; игнорирует значения вне диапазона от 0 до 2. |
| `void clearGuiaEje()` | Отключает направляющую оси. |
| `GestorComandos * getGestorComandos()` | Возвращает менеджер команд отмены и повтора редактора. |
| `HerramientaTilemap & getHerramientaTilemap()` | Возвращает инструмент рисования тайлмапов, общий для панели Tilemap и сцены. |
| `HerramientaTerreno & getHerramientaTerreno()` | Возвращает инструмент кистей ландшафта, общий для панели Terreno и сцены. |
| `ModoViewport getModoViewport() const` | Возвращает текущий режим viewport. |
| `void setModoViewport(ModoViewport modo)` | Изменяет режим viewport. |
| `void retenerFoco()` | Отмечает, что панель инспектора удерживает фокус в этом кадре, так что щелчок по сцене не меняет выделение. |
| `bool tomarFocoRetenido()` | Возвращает, удерживала ли какая-либо панель фокус в кадре, и потребляет уведомление. |
| `std::string deshacer()` | Отменяет последнюю команду и возвращает её описание или пустую строку, если отменять было нечего. |
| `std::string rehacer()` | Повторяет последнюю отменённую команду и возвращает её описание или пустую строку, если повторять было нечего. |
| `bool puedeDeshacer() const` | Сообщает, есть ли команды для отмены. |
| `bool puedeRehacer() const` | Сообщает, есть ли команды для повтора. |

### [`Scenes/Editor/EditorController.cpp`](../../FunshiEngineGL/src/Scenes/Editor/EditorController.cpp)

#### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `void cuerposDeSubarbol(GameObject * raiz,std::vector<RigidBody * > & salida)` | Добавляет в `salida` `RigidBody` корня и всех его потомков. |
| `void objetosDeSubarbol(GameObject * raiz,std::vector<GameObject * > & salida)` | Добавляет в `salida` объекты поддерева в прямом порядке, начиная с корня. |
| `bool estaDentro(GameObject * nodo,GameObject * ancestro)` | Указывает, является ли `ancestro` строгим предком `nodo`. |

### [`Scenes/Editor/EditorControllerSeleccion.cpp`](../../FunshiEngineGL/src/Scenes/Editor/EditorControllerSeleccion.cpp)

#### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `bool esDescendienteDe(const GameObject * nodo,const GameObject * ancestro)` | Указывает, является ли `ancestro` строгим предком `nodo` в иерархии. |

### [`Scenes/Editor/GizmoController.h`](../../FunshiEngineGL/src/Scenes/Editor/GizmoController.h)

#### `class GizmoController`

Контроллер гизмо преобразования редактора на основе ImGuizmo. В каждом кадре обрабатывает выделение щелчком с picking по сцене и, при активном редакторе, отрисовывает и обрабатывает гизмо над соответствующей целью (внешняя цель, слой тайлмапа, коллайдер или transform объекта), регистрируя `TransformComando` на перетаскивание и синхронизируя физику по завершении.

| Функция | Описание |
|---|---|
| `void tomarFotoTransform(Transform * t,EstadoTransform & destino) const` | Копирует в `destino` текущие позицию, вращение и масштаб transform; ничего не делает, если `t` нулевой. |
| `static bool transformDistinguible(const EstadoTransform & a,const EstadoTransform & b)` | Указывает, отличаются ли два снимка transform каким-либо компонентом больше, чем на допуск 1e-4. |
| `GizmoController(EditorController * controlador,SceneRegistry * registro,SceneSelectedInterface * seleccion)` | Конструктор: сохраняет внедрённые контроллер редактора, реестр сцены и интерфейс выделения. |
| `~GizmoController()` | Деструктор по умолчанию, определённый в `.cpp` для уничтожения текущей команды перетаскивания с её полным типом. |
| `void setGizmoOperation(OperacionGizmo operation)` | Изменяет операцию гизмо (перемещение, вращение, масштабирование или никакая). |
| `void setProveedorAtajos(std::function<const MapaAtajosEditor * ()> proveedor)` | Назначает функцию, возвращающую карту сочетаний клавиш редактора, используемую для распознавания модификатора множественного выделения. |
| `OperacionGizmo getGizmoOperation() const` | Возвращает текущую операцию гизмо. |
| `void setGizmoGlobal(bool global)` | Выбирает, использует ли гизмо глобальные оси мира (`true`) или локальные оси объекта (`false`). |
| `void setViewportRect(float x,float y,float w,float h,bool enPanel,bool hovered,ImDrawList * drawList=nullptr)` | Сохраняет прямоугольник активного viewport, признак нахождения в панели, признак наведения мыши и список отрисовки, в котором рисуется гизмо. |
| `bool isGizmoGlobal() const` | Сообщает, использует ли гизмо глобальные оси. |
| `bool isCapturingInput() const` | Сообщает, захватывает ли гизмо мышь в этом кадре, поскольку указатель находится над ним или он перетаскивается. |
| `bool gizmoInUse() const` | Сообщает, перетаскивается ли гизмо в данный момент. |
| `void setCambioSeleccionBloqueado(bool bloqueado)` | Блокирует или разблокирует изменение выделения щелчком по сцене, например пока панель удерживает фокус. |
| `void procesarSeleccion(ImGuiIO & io,CameraComponent * camara,ListaDE<GameObject * > * objetos)` | Подготавливает ImGuizmo к кадру (прямоугольник, ортографическая проекция, список отрисовки и включение) и обрабатывает щелчок по сцене: выбирает объект под мышью, переключает его с модификатором множественного выбора или очищает выделение при щелчке по пустой области. Не меняет выделение, если оно заблокировано, открыто всплывающее окно или гизмо захватывает мышь. |
| `void seleccionarEnPosicion(float mouseX,float mouseY,bool conShift,CameraComponent * camara,ListaDE<GameObject * > * objetos)` | Выделяет объект под указанной позицией (или переключает его выделение, если `conShift`) либо очищает выделение, если объекта нет и Shift не нажат; если операция была `Ninguna`, переходит к перемещению. Используется для отложенных щелчков, например в режиме прокрутки. |
| `void apagar()` | Отключает гизмо для текущего кадра. |
| `void dibujarYRastrear(ImGuiIO & io,CameraComponent * camara,bool modo2D)` | Рисует гизмо и управляет им для цели с наивысшим приоритетом: применяет направляющую оси как перенос вдоль одной оси, ограничивает вращение осью Z в 2D, убирает масштаб перед манипуляцией и восстанавливает его после, отбрасывает неконечные матрицы, записывает результат в локальный transform, регистрирует `TransformComando` при отпускании, если были изменения, и синхронизирует физические тела, включая тела дочерних объектов. |
| `GameObject * pickObject(float mouseX,float mouseY,CameraComponent * camara,ListaDE<GameObject * > * objetos)` | Выпускает луч из экранной позиции и возвращает ближайший объект, чей локальный ограничивающий бокс (модели, спрайта или коллайдера, либо единичный куб по умолчанию) пересекается, или `nullptr`, если такого нет. |
| `bool * direccionGizmoGlobal()` | Возвращает указатель на индикатор глобальных осей, который меню редактора изменяет напрямую. |

#### `struct GizmoController::EstadoTransform`

Снимок позиции, поворота и масштаба transform, выполняемый в начале и в конце перетаскивания гизмо.

### [`Scenes/Editor/GizmoControllerDetalle.h`](../../FunshiEngineGL/src/Scenes/Editor/GizmoControllerDetalle.h)

#### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `static bool matrizNoFinita(glm::mat4 m)` | Сообщает, есть ли в матрице 4×4 неконечный элемент (NaN или бесконечность). |
| `static bool intersectRayAABB(const glm::vec3 & rayOrigin,const glm::vec3 & rayDir,const glm::vec3 & boxMin,const glm::vec3 & boxMax,float & tHit)` | Вычисляет пересечение луча с выровненным по осям параллелепипедом методом слэбов. Возвращает `false`, если луч его не касается или попадание находится позади начала; при касании записывает в `tHit` расстояние входа (0, если начало внутри). |

### [`Scenes/Editor/HerramientaCanvas.h`](../../FunshiEngineGL/src/Scenes/Editor/HerramientaCanvas.h)

#### `struct PantallaCanvasEditor`

Расположение экрана Canvas в окне сцены: если `fija` равно `true` (эмулятор телефона), используются указанные позиция, масштаб и размер; в противном случае инструмент вписывает опорное разрешение Canvas в вид.

#### `class HerramientaCanvas`

Инструмент редактирования Canvas в режиме «Экран» в окне сцены: отображает рамку экрана с интерфейсом в том виде, в каком он будет выглядеть в игре, и позволяет выбирать элементы щелчком (выбирая элемент того же уровня, что и выделение, и переходя к потомку двойным щелчком), перемещать их, изменять их размер маркерами и менять их опорную точку. Каждое перетаскивание регистрируется как `AjustarRectUIComando`.

| Функция | Описание |
|---|---|
| `bool procesar(EditorController & editor,SceneRegistry * registro,const VistaEscena & vista,const PantallaCanvasEditor & pantalla)` | Обрабатывает мышь до выбора щелчком в сцене: продолжает текущее перетаскивание (перемещение, маркер или опорная точка), записывая новую геометрию, и завершает его при отпускании; щелчком начинает перетаскивание опорной точки или маркера выбранного элемента, двойным щелчком входит в дочерний элемент, выбирает другой элемент или сам Canvas. Возвращает `true`, если мышь в этом кадре принадлежит инструменту. |
| `void dibujar(ImDrawList * dibujo,UIRenderer * renderer,GameObject * seleccionado,const VistaEscena & vista,const PantallaCanvasEditor & pantalla,const float acento[4])` | Рисует поверх представления рамку экрана (с вуалью и подписью разрешения, если нет симулятора), интерфейс, отрисованный как в игре, контур каждого элемента и, для выбранного, его прямоугольник, маркеры, якоря и опорную точку акцентным цветом, настраивая курсор в зависимости от того, что находится под мышью. |
| `static bool mostrarTodoEnRaiz(const GameObject * seleccionado,const GameObject * raiz)` | Сообщает, нужно ли показывать составное представление всех интерфейсов, что происходит, когда выбранный объект является корнем сцены. |
| `void dibujarEscenaCompleta(ImDrawList * dibujo,UIRenderer * renderer,ListaDE<GameObject * > * objetos,const VistaEscena & vista,const PantallaCanvasEditor & pantalla)` | Накладывает поверх представления сцены, без вуали и маркеров, все Canvas в режиме Pantalla и активные слои графических интерфейсов сцены в пределах области экрана или симулятора. |
| `bool activa() const` | Указывает, редактируется ли Canvas; в этом случае 3D-гизмо не используется с его элементами. |
| `void reiniciar()` | Забывает редактируемый Canvas и отменяет текущее перетаскивание без его регистрации. |
| `void preparar(GameObject * seleccionado,const VistaEscena & vista,const PantallaCanvasEditor & pantalla)` | Определяет корневой Canvas выбранного объекта, если тот принадлежит Canvas в режиме Pantalla, вычисляет рамку отображения (рамку симулятора или опорное разрешение, вписанное в вид), масштаб Canvas и прямоугольники его элементов. |
| `const RecolectorCanvas::ElementoCanvas * elementoDe(const GameObject * objeto) const` | Возвращает разрешённый элемент Canvas, соответствующий указанному объекту, или `nullptr`, если его нет. |
| `void terminarArrastre(EditorController & editor,SceneRegistry * registro)` | Закрывает текущее перетаскивание и, если данные `RectTransformUI` изменились относительно начала, выполняет `AjustarRectUIComando` с начальными и конечными значениями. |

#### `enum HerramientaCanvas::Arrastre`

Тип текущего перетаскивания инструмента Canvas: `Nada`, `Mover`, `Asa` или `Pivote`.

### [`Scenes/Editor/HerramientaCanvas.cpp`](../../FunshiEngineGL/src/Scenes/Editor/HerramientaCanvas.cpp)

#### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `float lado(float inicio,float largo,int cual)` | Возвращает координату одной стороны маркера в представлении: `inicio`, если `cual` отрицательно, `inicio + largo`, если положительно, и середину, если 0. |
| `ImGuiMouseCursor cursorDe(LadosAsaUI lados)` | Возвращает курсор изменения размера ImGui, соответствующий маркеру: вертикальный, горизонтальный или диагональный в зависимости от перемещаемых сторон. |
| `ImU32 colorAcento(const float c[4],float alfa)` | Преобразует заданный цвет RGBA в `ImU32`, умножая его альфу на `alfa`. |

### [`Scenes/Editor/HerramientaCanvas3D.h`](../../FunshiEngineGL/src/Scenes/Editor/HerramientaCanvas3D.h)

#### `class HerramientaCanvas3D`

Инструмент редактирования Canvas в режимах «Камера» и «Мир» внутри 3D-сцены: щелчок выбирает элемент под мышью на ближайшем поражённом Canvas (по тому же правилу уровня, что и в режиме «Экран») или сам Canvas, если щелчок пришёлся на пустую область, а перетаскивание выбранного элемента перемещает его по плоскости Canvas с регистрацией изменения в истории отмены.

| Функция | Описание |
|---|---|
| `bool procesar(EditorController & editor,SceneRegistry * registro,const VistaEscena & vista,CameraComponent * camaraEditor,ListaDE<GameObject * > * objetos,GameObject * camaraJuego)` | Обрабатывает мышь до выбора щелчком в сцене: во время перетаскивания перемещает элемент по плоскости Canvas и завершает перетаскивание при отпускании; по щелчку ищет Canvas, пересекаемые лучом, выбирает соответствующий элемент или Canvas, выделяет его и начинает перетаскивание. Возвращает `true`, если мышь в этом кадре принадлежит инструменту. |
| `void reiniciar()` | Отменяет текущее перетаскивание без его регистрации. |
| `bool rayo(const VistaEscena & vista,CameraComponent * camara,glm::vec3 & origen,glm::vec3 & direccion) const` | Вычисляет луч мыши в мировых координатах по камере редактора и виду сцены. Возвращает `false`, если камеры нет, вид недопустим или луч невозможно построить. |
| `void terminarArrastre(EditorController & editor,SceneRegistry * registro)` | Закрывает текущее перетаскивание и, если данные `RectTransformUI` изменились, выполняет `AjustarRectUIComando` с начальными и конечными значениями. |

### [`Scenes/Editor/HerramientaCanvas3D.cpp`](../../FunshiEngineGL/src/Scenes/Editor/HerramientaCanvas3D.cpp)

#### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `bool pixelEnPlano(const PlanoCanvas & plano,const glm::vec3 & origen,const glm::vec3 & direccion,float & x,float & y)` | Пересекает луч с плоскостью Canvas и записывает в `x` и `y` соответствующий пиксель Canvas, даже если он вне его прямоугольника. Возвращает `false`, если луч не пересекает плоскость. |

### [`Scenes/Editor/HerramientaTerreno.h`](../../FunshiEngineGL/src/Scenes/Editor/HerramientaTerreno.h)

#### `class HerramientaTerreno`

Инструмент кистей ландшафта в сцене, активный, пока раскрыта панель «Ландшафт» выбранного объекта и выбрана кисть. Переносит луч мыши в локальное пространство ландшафта, применяет кисть при удержании кнопки (Shift инвертирует режим, Ctrl + щелчок в режиме «Зафиксировать» берёт высоту, `[` и `]` изменяют радиус, Esc отпускает кисть) и регистрирует каждый мазок как команду отмены.

| Функция | Описание |
|---|---|
| `bool activa() const` | Указывает, был ли инструмент активен в последнем обработанном кадре. |
| `void marcarPanelAbierto()` | Отмечает, что панель Ландшафта была отрисована в этом кадре; вызывается инспектором каждый кадр. |
| `bool hayPincel() const` | Сообщает, выбрана ли кисть. |
| `void elegir(ModoPincelTerreno modo)` | Выбирает указанный режим кисти и активирует кисть. |
| `void soltar()` | Отпускает кисть и отключает инструмент. |
| `OpcionesPincelTerreno & opciones()` | Возвращает параметры кисти (режим, радиус, слой, высота и т. д.) для изменения. |
| `const OpcionesPincelTerreno & opciones() const` | Возвращает параметры кисти в режиме только для чтения. |
| `bool procesar(CameraComponent * camara,GameObject * seleccionado,SceneRegistry * escena,GestorComandos * comandos,Rendering::TerrenoRenderer * renderer,const VistaEscena & vista)` | Обрабатывает кадр инструмента: решает, активен ли он, завершает штрих, если объект изменился, обрабатывает клавиши, пересекает луч с ландшафтом в том виде, в каком он был в начале штриха, показывает кольцо кисти в рендерере и применяет кисть, пока удерживается щелчок. Возвращает `true`, если мышь была поглощена, чтобы сцена не выполняла picking и не двигала гизмо. |
| `void terminarTrazo(GameObject * objeto,SceneRegistry * escena,GestorComandos * comandos)` | Закрывает текущий мазок и, если он внёс изменения, выполняет `PincelTerrenoComando` с итоговыми изменениями высот и покраски; если у объекта нет ландшафта, отменяет мазок. |

### [`Scenes/Editor/HerramientaTerreno.cpp`](../../FunshiEngineGL/src/Scenes/Editor/HerramientaTerreno.cpp)

#### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `bool rayoLocal(CameraComponent * camara,GameObject * objeto,const VistaEscena & vistaEscena,Rayo & salida)` | Вычисляет луч мыши в локальном пространстве объекта, отсчитывая мышь от угла вида и используя его пропорции; направление не нормализуется. Возвращает `false`, если отсутствует камера или transform, вид недопустим или направление нулевое. |
| `ModoPincelTerreno invertido(ModoPincelTerreno modo)` | Возвращает противоположный режим кисти (поднять и опустить, выемка и заполнение); остальные режимы возвращаются без изменений. |
| `glm::vec3 colorAnillo(const Terreno & terreno,const OpcionesPincelTerreno & o)` | Возвращает цвет кольца кисти в зависимости от режима: цвет выбранного слоя при рисовании и фиксированные цвета для выемки, засыпки, понижения и остальных режимов. |

### [`Scenes/Editor/HerramientaTilemap.h`](../../FunshiEngineGL/src/Scenes/Editor/HerramientaTilemap.h)

#### `class HerramientaTilemap`

Инструмент рисования тайлмапов в сцене с режимами кисти, ластика, заливки и прямоугольника, а также прямоугольным выделением ячеек с Shift. Пересекает луч мыши с плоскостью Z = 0 слоя в локальном пространстве и регистрирует каждый мазок и каждое удаление выделения как `PintarTilesComando`; его состояние совместно используют панель инспектора и сцена через `EditorController`.

| Функция | Описание |
|---|---|
| `bool activa() const` | Указывает, был ли инструмент активен в последнем обработанном кадре. |
| `void marcarPanelAbierto()` | Отмечает, что панель Tilemap была отрисована в этом кадре; вызывается инспектором каждый кадр. |
| `void pausar()` | Ставит инструмент на паузу: деактивирует его, снимает выделение ячеек и отбрасывает текущий штрих, не регистрируя его. |
| `void retomar()` | Возобновляет работу инструмента после паузы. |
| `bool pausado() const` | Сообщает, находится ли инструмент на паузе. |
| `bool haySeleccion() const` | Сообщает, есть ли прямоугольное выделение ячеек. |
| `void limpiarSeleccion()` | Снимает выделение ячеек. |
| `void setSeleccion(CeldaTilemap a,CeldaTilemap b)` | Устанавливает прямоугольное выделение между ячейками `a` и `b`. |
| `bool borrarSeleccion(GameObject * objeto,SceneRegistry * escena,GestorComandos * comandos)` | Стирает тайлы выделения на активном слое единым `PintarTilesComando` и снимает выделение. Возвращает `false`, если нет выделения, тайлмапа или менеджера команд либо не было тайлов для стирания. |
| `Modo modo() const` | Возвращает текущий режим инструмента. |
| `void setModo(Modo valor)` | Изменяет режим инструмента. |
| `std::uint32_t tile() const` | Возвращает идентификатор тайла, которым выполняется покраска. |
| `void setTile(std::uint32_t valor)` | Изменяет идентификатор тайла, которым выполняется покраска. |
| `int capa() const` | Возвращает индекс активного слоя. |
| `void setCapa(int valor)` | Изменяет активный слой; отрицательные значения преобразуются в 0. |
| `bool procesar(CameraComponent * camara,GameObject * seleccionado,SceneRegistry * escena,GestorComandos * comandos,const VistaEscena & vista,ImDrawList * drawList=nullptr)` | Обрабатывает кадр инструмента: подсвечивает область активного слоя, решает, активен ли он (панель открыта, нет паузы и гизмо слоя), обрабатывает Esc, выделение с Shift и закрашивание согласно режиму, накапливая изменения штриха и применяя прямоугольник при отпускании. Возвращает `true`, если мышь была поглощена. |
| `void terminarTrazo(GameObject * objeto,SceneRegistry * escena,GestorComandos * comandos)` | Завершает мазок и, если в нём есть изменения, выполняет с ними `PintarTilesComando` над указанным объектом; затем очищает мазок. |
| `void cortarTrazo()` | Отбрасывает текущий штрих и выделение, не регистрируя никакой команды. |

#### `enum HerramientaTilemap::Modo`

Режим инструмента тайлмапа: `Pincel`, `Borrador`, `Relleno` или `Rectangulo`.

### [`Scenes/Editor/HerramientaTilemap.cpp`](../../FunshiEngineGL/src/Scenes/Editor/HerramientaTilemap.cpp)

#### `struct (анонимное)::Matrices`

Матрицы и данные для рисования тайлмапа в сцене: произведение проекции на вид, матрица модели слоя, луч мыши в локальном пространстве, признак действительности луча и окно сцены.

#### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `bool calcular(CameraComponent * camara,GameObject * objeto,const Tilemap * tilemap,int indiceCapa,const VistaEscena & vistaEscena,Matrices & m)` | Вычисляет в `m` произведение проекции на вид, матрицу модели объекта, объединённую с матрицей слоя, и луч мыши в нормализованном локальном пространстве. Возвращает `false`, если нет камеры или transform либо вид недействителен; если не удаётся только построить луч, возвращает `true` с лучом, помеченным как недействительный. |
| `bool aPantalla(const Matrices & m,glm::vec3 local,ImVec2 & salida)` | Проецирует локальную точку слоя в экранные координаты внутри вида. Возвращает `false`, если точка оказывается позади камеры. |
| `void dibujarCeldas(const Matrices & m,ImDrawList * lista,int x0,int y0,int x1,int y1,ImU32 color,float grosor)` | Рисует с отсечением по представлению контур прямоугольника ячеек [`x0`, `x1`] × [`y0`, `y1`] слоя указанным цветом и толщиной. |
| `void dibujarAreaCapa(const Matrices & m,ImDrawList * lista,const CapaTilemap & capa,bool gizmoActivo)` | Подсвечивает весь прямоугольник активного слоя мягкой заливкой, сеткой с адаптивным шагом в зависимости от экранного размера, выделенной рамкой и угловой меткой с отсечением по представлению. |

### [`Scenes/Editor/MenuContextualViewportGUI.h`](../../FunshiEngineGL/src/Scenes/Editor/MenuContextualViewportGUI.h)

#### `struct MenuContextualViewportGUI::Contexto`

Данные, необходимые контекстному меню окна просмотра: менеджер GUI, контроллер редактора, реестр сцены, признак игрового режима, указатели на индикаторы активного меню, открытого окна камер и запрошенного открытия меню, позиция для открытия и callback-и для создания простого объекта или камеры.

#### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `void dibujar(const Contexto & ctx)` | Открывает и рисует контекстное меню viewport в указанной позиции: создание простого объекта, камеры или элемента интерфейса, показ или скрытие панелей редактора (включая панели модов) с публикацией событий, восстановление панелей и показ или скрытие интерфейса. Ничего не делает в игровом режиме или если не хватает данных. |

### [`Scenes/Editor/ModoViewport.h`](../../FunshiEngineGL/src/Scenes/Editor/ModoViewport.h)

#### `enum ModoViewport`

Режим взаимодействия левой кнопки мыши в окне просмотра сцены: `Seleccion` (выделяет или управляет гизмо) или `Pan` (перетаскивание смещает камеру).

#### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `inline bool esPan(ModoViewport modo)` | Указывает, находится ли viewport в режиме `Pan`. |
| `inline bool superoUmbralArrastre(float acumuladoPx)` | Указывает, является ли накопленное смещение мыши конечным и достигает ли оно порога перетаскивания в пикселях. |
| `inline void desplazamientoMundo(float dxPx,float dyPx,bool ortografica,float orthoSize,float altoViewportPx,float sensibilidadMovimiento,float & outDerecha,float & outArriba)` | Преобразует смещение мыши в пикселях в смещение камеры (вправо, вверх) в противоположном направлении: в ортографической проекции масштабирует по ортографическому размеру и высоте viewport, а в перспективной — по чувствительности перемещения. При неконечных входных данных возвращает 0. |

### [`Scenes/Editor/OpcionesVistaEscena.h`](../../FunshiEngineGL/src/Scenes/Editor/OpcionesVistaEscena.h)

#### `struct OpcionesVistaEscena`

Параметры панели окна сцены: затенённая или каркасная отрисовка, сетка, гизмо (стрелки, направляющая оси и маркеры) и блок статистики производительности.

#### `struct AyudasVistaEscena`

Вспомогательные элементы редактора, отрисовываемые основным проходом согласно параметрам вида: сетка, гизмо и каркасный вид.

#### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `inline AyudasVistaEscena resolverAyudasVistaEscena(const OpcionesVistaEscena & opciones,bool modoJuego,bool mallaDisponible)` | Вычисляет вспомогательные элементы для отрисовки на основе параметров вида: в игровом режиме все они отключены, а каркасный вид включается, только если backend умеет рисовать рёбра. |

### [`Scenes/Editor/OperacionGizmo.h`](../../FunshiEngineGL/src/Scenes/Editor/OperacionGizmo.h)

#### `enum OperacionGizmo`

Операция гизмо со значениями, совпадающими с масками ImGuizmo, которые сохраняются в конфигурации: `Ninguna`, `Trasladar`, `Rotar`, `Escalar` и `Universal`.

#### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `OperacionGizmo operacionDesdeNumero(int valor)` | Преобразует сохранённое число в `OperacionGizmo`; неизвестное значение возвращает `Trasladar`. |
| `int numeroDeOperacion(OperacionGizmo operacion)` | Возвращает сохранённый номер операции гизмо. |

### [`Scenes/Editor/RastreadorCambiosEscena.h`](../../FunshiEngineGL/src/Scenes/Editor/RastreadorCambiosEscena.h)

#### `class RastreadorCambiosEscena`

Подсистема, существующая только в редакторе и отслеживающая изменения сцены: подписывается на шину событий, чтобы помечать несохранённые изменения или правки во время симуляции, отслеживает файлы сцены на диске для обнаружения внешних изменений и предоставляет RAII-страж, приостанавливающий отслеживание во время загрузки.

| Функция | Описание |
|---|---|
| `static GuardCarga guardCargaDe(RastreadorCambiosEscena * rastreador)` | Возвращает guard загрузки для флага указанного трекера или инертный guard, если он нулевой. |
| `RastreadorCambiosEscena(EventBus & events,std::function<bool ()> enSimulacion,std::function<bool ()> enModoJuego)` | Конструктор: создаёт наблюдатель файлов и подписывается на шину событий, чтобы создание, удаление, перемещение или изменение компонентов помечали сцену как имеющую несохранённые изменения или как отредактированную во время отладки при симуляции вне игрового режима; игнорирует события во время загрузки. |
| `~RastreadorCambiosEscena()` | Деструктор: отменяет подписку на шину событий и сбрасывает флаг изменений наблюдателя. |
| `GuardCarga guardCarga()` | Возвращает guard загрузки для собственного флага. |
| `VigilanteEscenaExterna * vigilante()` | Возвращает наблюдатель внешних изменений сцены. |
| `const VigilanteEscenaExterna * vigilante() const` | Возвращает наблюдатель внешних изменений сцены в режиме только для чтения. |
| `bool actualizarFrame(float dt,bool enSimulacion,bool gizmoEnUso,std::size_t tamUndo,SceneRegistry * registry,ListaDE<GameObject * > * objetos)` | Раз в кадр проверяет наличие изменений (используемое гизмо, изменение размера истории отмены или помеченные объекты), регистрируя их как несохранённые изменения или как правку во время отладки в зависимости от наличия симуляции, и опрашивает наблюдатель диска. Возвращает `true`, если сцену нужно немедленно перезагрузить; во время симуляции помечает перезагрузку на потом. |
| `void configurarDisco(const std::string & directorioMemory,const std::string & rutaEscenaTxt,const std::string & directorioEscena)` | Настраивает пути, отслеживаемые наблюдателем (папку `Memory`, файл сцены и его папку), и сбрасывает несохранённые изменения и отметку внешней перезагрузки. |
| `void registrarGuardado(std::size_t tamUndo)` | Регистрирует, что сцена сохранена: очищает несохранённые изменения, помечает диск как синхронизированный, снимает отметку внешней перезагрузки и отметки редактирования и сохраняет текущий размер истории. |
| `void registrarCarga(std::size_t tamUndo)` | Регистрирует, что сцена загружена: очищает отметки редактирования и сохраняет текущий размер истории. |
| `void registrarRecarga()` | Регистрирует, что сцена перезагружена с диска: очищает несохранённые изменения, помечает диск как синхронизированный и снимает отметку внешней перезагрузки. |
| `bool tieneCambiosSinGuardar() const` | Указывает, есть ли в сцене несохранённые изменения согласно наблюдателю. |
| `void fijarCambiosSinGuardar(bool dirty)` | Устанавливает или снимает в наблюдателе отметку несохранённых изменений сцены. |
| `void limpiarBanderaDirty()` | Сбрасывает флаг изменений наблюдателя. |
| `bool recargaExternaPendiente() const` | Сообщает, отмечена ли обнаруженная во время симуляции перезагрузка с диска, которую нужно выполнить при её остановке. |
| `void setRecargaExternaPendiente(bool v)` | Устанавливает отметку внешней перезагрузки с диска. |
| `bool cambiosAntesDeSimulacion() const` | Указывает, были ли несохранённые изменения до запуска симуляции. |
| `void setCambiosAntesDeSimulacion(bool v)` | Устанавливает, были ли несохранённые изменения до запуска симуляции. |
| `bool edicionEnDepuracion() const` | Указывает, редактировалась ли сцена во время симуляции в режиме отладки. |
| `void setEdicionEnDepuracion(bool v)` | Устанавливает, редактировалась ли сцена во время симуляции в режиме отладки. |
| `std::size_t ultimoTamUndo() const` | Возвращает последний зарегистрированный размер истории отмены. |
| `void setUltimoTamUndo(std::size_t v)` | Устанавливает последний зарегистрированный размер истории отмены. |

#### `class RastreadorCambiosEscena::GuardCarga`

RAII-страж, устанавливающий в `true` флаг загрузки сцены на время своей жизни и восстанавливающий предыдущее значение при уничтожении; только перемещаемый.

| Функция | Описание |
|---|---|
| `explicit GuardCarga(bool * b)` | Конструктор: если флаг не null, сохраняет его значение и устанавливает его в `true`. |
| `~GuardCarga()` | Деструктор: восстанавливает предыдущее значение флага, если guard им управляет. |
| `GuardCarga(const GuardCarga &) = delete` | Копирующий конструктор удалён: `GuardCarga` не копируется. |
| `GuardCarga & operator =(const GuardCarga &) = delete` | Удалённый оператор копирующего присваивания: `GuardCarga` нельзя копировать. |
| `GuardCarga(GuardCarga && otro)` | Перемещающий конструктор: берёт на себя управление флагом из `otro`, который перестаёт его восстанавливать. |
| `GuardCarga & operator =(GuardCarga &&) = delete` | Удалённый перемещающий оператор присваивания: `GuardCarga` нельзя переприсваивать. |

### [`Scenes/Editor/RastreadorCambiosEscena.cpp`](../../FunshiEngineGL/src/Scenes/Editor/RastreadorCambiosEscena.cpp)

#### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `bool hayAlgunObjetoDirty(SceneRegistry * registry,ListaDE<GameObject * > * objetos)` | Сообщает, имеет ли корень или какой-либо объект списка отметку изменения. |

### [`Scenes/Editor/RayoPantalla.h`](../../FunshiEngineGL/src/Scenes/Editor/RayoPantalla.h)

#### `struct Rayo`

Луч в мировых координатах с началом и единичным направлением; используется picking объектов, рисованием тайлов и перетаскиванием файлов, чтобы определить, что находится под мышью.

#### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `bool desdePixel(float x,float y,float ancho,float alto,const glm::mat4 & vista,const glm::mat4 & proyeccion,Rayo & salida)` | Вычисляет в `salida` луч, проходящий через пиксель (`x`, `y`) экрана `ancho` × `alto` с началом координат в левом верхнем углу, путём обратного проецирования ближней и дальней плоскостей с помощью обратной матрицы проекция × вид. Возвращает `false`, если экран пуст, матрица вырождена или направление нулевое. |
| `bool cortarPlano(const Rayo & rayo,const glm::vec3 & normal,float distancia,glm::vec3 & punto)` | Вычисляет в `punto` пересечение луча с плоскостью `dot(normal, p) = distancia`. Возвращает `false`, если луч параллелен плоскости или пересечение находится позади начала луча. |

### [`Scenes/Editor/ReglasSimulacion.h`](../../FunshiEngineGL/src/Scenes/Editor/ReglasSimulacion.h)

#### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `inline bool debeRestaurarSnapshotAlDetener(bool eraModoJuego,bool cambioDeEscena)` | Указывает, восстанавливается ли при остановке симуляции снимок, сделанный при её запуске; всегда возвращает `true` как в игровом режиме, так и в режиме отладки, со сменой сцены или без неё. |

### [`Scenes/Editor/SeleccionMultiple.h`](../../FunshiEngineGL/src/Scenes/Editor/SeleccionMultiple.h)

#### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `template<typename T> bool contiene(const std::vector<T> & lista,const T & valor)` | Указывает, содержит ли список значение. |
| `template<typename T> void agregar(std::vector<T> & lista,const T & valor)` | Добавляет значение в конец списка, если оно ещё не включено. |
| `template<typename T> bool quitar(std::vector<T> & lista,const T & valor)` | Удаляет значение из списка. Возвращает `true`, если оно там было. |
| `template<typename T> bool alternar(std::vector<T> & lista,const T & valor)` | Удаляет значение, если оно есть, или добавляет его в конец, если его нет. Возвращает `true`, если значение было добавлено. |
| `template<typename T> std::vector<T> calcularRango(const std::vector<T> & ordenVisible,const T & ancla,const T & destino)` | Возвращает элементы `ordenVisible` между `ancla` и `destino` включительно в видимом порядке; если якоря нет, возвращает только цель, а если нет цели, возвращает пустой список. |
| `template<typename T,typename EsDescendienteFn> std::vector<T> filtrarRaices(const std::vector<T> & seleccion,EsDescendienteFn && esDescendiente)` | Возвращает элементы выделения, которые не являются потомками другого выделенного элемента, без повторов, согласно функции `esDescendiente`. |

### [`Scenes/Editor/TransicionViewport.h`](../../FunshiEngineGL/src/Scenes/Editor/TransicionViewport.h)

#### `struct TransicionViewport::RectViewport`

Прямоугольник окна просмотра в пикселях (позиция и размер), используемый при переходе между панелью сцены и полноэкранным режимом.

| Функция | Описание |
|---|---|
| `bool valido() const` | Указывает, больше ли ширина и высота прямоугольника 1 пикселя. |

#### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `inline float smoothstep(float t)` | Применяет кривую smoothstep к значению, ограниченному диапазоном [0, 1]; возвращает 0, если значение не конечно. |
| `inline float avanzar(float actual,float objetivo,float dt,float duracion=kDuracionSeg)` | Продвигает прогресс перехода от `actual` к `objetivo` (оба обрезаются до [0, 1]) со скоростью `dt / duracion`, не перескакивая цель. При неконечных значениях или неположительной длительности сразу переходит к цели; при неположительном `dt` не продвигается. |
| `inline RectViewport interpolar(const RectViewport & panel,const RectViewport & completo,float t)` | Интерполирует между прямоугольником панели и полноэкранным прямоугольником по `t`, сглаженному smoothstep. |
| `inline bool enCurso(float t)` | Указывает, выполняется ли переход, то есть является ли `t` конечным и строго находится ли между 0 и 1. |

### [`Scenes/Editor/VentanaAccionesJuegoGUI.h`](../../FunshiEngineGL/src/Scenes/Editor/VentanaAccionesJuegoGUI.h)

#### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `void dibujar(bool & abierta,MapaAccionesJuego & mapa,const std::function<bool ()> & guardar,const std::function<void (const std::string &)> & mostrarMensaje)` | Рисует окно игровых действий: пресеты (FPS, платформер, вид сверху), которые применяются и сохраняются при нажатии, кнопку сохранения и редактируемый список действий с их именем, типом (цифровое или ось) и привязками устройства, кода, компонента и масштаба, включая захват клавиш. Ничего не делает, если окно закрыто. |

### [`Scenes/Editor/VentanaGitGUI.h`](../../FunshiEngineGL/src/Scenes/Editor/VentanaGitGUI.h)

#### `class VentanaGit`

Окно редактора «Git проекта»: активирует репозиторий, сохраняет версии, настраивает автора, подключается к удалённому репозиторию или создаёт его на GitHub, отправляет и получает изменения и показывает историю. Операции git выполняются в потоке `ControlVersiones::ServicioGit`, а окно отображает последнее прочитанное состояние.

| Функция | Описание |
|---|---|
| `void fijarProyecto(const std::string & carpeta,const std::string & nombre)` | Связывает окно с папкой и именем открытого проекта; если они меняются, обновляет папку сервиса git и сбрасывает состояние и поля окна. |
| `void fijarGuardarProyecto(std::function<void ()> guardar)` | Назначает функцию, сохраняющую сцену и проект перед сохранением версии. |
| `void dibujar(bool & abierta,bool jugando,const std::function<void (const std::string &)> & mostrarMensaje)` | Рисует окно, если оно открыто: запрашивает начальное состояние у сервиса git, однократно сообщает о результате каждой завершённой операции и показывает состояние репозитория с элементами управления каждой операции, отключёнными, пока сервис занят; при `jugando` не позволяет сохранять и получать изменения. |

### [`Scenes/Editor/VentanaGitGUI.cpp`](../../FunshiEngineGL/src/Scenes/Editor/VentanaGitGUI.cpp)

#### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `void recortar(std::string & s)` | Удаляет переводы строки, возвраты каретки и пробелы в конце строки. |
| `void filaDato(const char * label,const char * valor)` | Рисует строку с меткой и её значением в виде текста. |

### [`Scenes/Editor/VentanaRendimientoGUI.h`](../../FunshiEngineGL/src/Scenes/Editor/VentanaRendimientoGUI.h)

#### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `void dibujar(bool & abierta,ConfigRendimiento & config,const std::function<bool ()> & guardar,const std::function<void (const std::string &)> & mostrarMensaje)` | Рисует окно производительности: выбор профиля (низкий, средний, высокий или пользовательский), кнопки сохранения и восстановления значений по умолчанию и разделы с параметрами отрисовки, теней, LOD, импостеров, анимации вне камеры, физики и слоёв коллизий. Ничего не делает, если окно закрыто. |

### [`Scenes/Editor/VentanaRendimientoGUI.cpp`](../../FunshiEngineGL/src/Scenes/Editor/VentanaRendimientoGUI.cpp)

#### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `void sinEfecto()` | Рисует рядом с предыдущим элементом управления отметку "(sin efecto)", указывающую, что этот параметр производительности не влияет на движок. |
| `bool editarCapas(ConfigRendimiento::Fisica & f)` | Рисует раздел слоёв коллизий: имя каждого слоя и треугольную матрицу флажков, указывающую, какие пары слоёв сталкиваются, с кнопками добавления и удаления слоёв. Возвращает `true`, если что-то изменилось. |

### [`Scenes/Editor/VistaEscena.h`](../../FunshiEngineGL/src/Scenes/Editor/VistaEscena.h)

#### `struct VistaEscena`

Область экрана, в которой отображается сцена (панель окна сцены или всё окно), с её позицией, размером и признаком нахождения мыши над сценой; используется инструментами, работающими с мышью над сценой.

| Функция | Описание |
|---|---|
| `bool valida() const` | Указывает, больше ли ширина и высота вида 1 пикселя. |
| `float aspecto() const` | Возвращает соотношение ширины к высоте вида. |

### [`Scenes/Editor/Zoom2D.h`](../../FunshiEngineGL/src/Scenes/Editor/Zoom2D.h)

#### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `inline float aplicar(float orthoSize,float yoffset)` | Вычисляет новый ортографический размер 2D-камеры при масштабировании колесом, умножая его на 0.9 в степени смещения и ограничивая диапазоном [0.1, 200]. При нулевом смещении, неконечных входных данных или неположительном размере возвращает текущее значение. |

## Scenes/Indice

Сцены, доступные для запущенной игры (Play в редакторе или экспортированная игра), и смена сцены, запрошенная скриптами. `CatalogoEscenasJuego` строит список сцен с их файлами и активной камерой из индекса проекта или из `Escenas.json` экспортированной игры, а `CambioEscenaJuego` регистрирует открытую сцену и запрос смены на конец кадра; ни один из них не зависит от OpenGL и редактора.

### [`Scenes/Indice/CambioEscenaJuego.h`](../../FunshiEngineGL/src/Scenes/Indice/CambioEscenaJuego.h)

#### `class CambioEscenaJuego`

Состояние сцен запущенной игры: каталог, начальная сцена, открытая сцена и смена, запрошенная на конец кадра. Принимает только первый запрос в каждом кадре (последующие возвращают `false` и сообщаются через `std::cerr`) и может обращаться к функции доступности перед принятием сцены.

| Функция | Описание |
|---|---|
| `void fijarDisponible(Disponible disponible)` | Регистрирует функцию, указывающую, можно ли открыть сцену каталога (например, есть ли у неё сохранённые файлы). |
| `void iniciar(CatalogoEscenasJuego::Catalogo catalogo)` | Начинает игру с заданным каталогом: открытой и начальной сценой становится `catalogo.actual`, любой запрос отбрасывается. |
| `void terminar()` | Завершает игру, очищая каталог, начальную и открытую сцены и ожидающий запрос. |
| `bool enJuego() const` | Возвращает `true`, если игра запущена. |
| `bool solicitar(const std::string & nombreOId)` | Запрашивает переход в конце кадра к сцене, указанной по имени (без учёта регистра) или id; подходит и открытая сцена для её перезагрузки. Возвращает `false`, сообщая причину через `std::cerr`, если игры нет, сцена не существует, в кадре уже есть запрос или сцена недоступна. |
| `bool solicitarIndice(int indice)` | Запрашивает переход к сцене в позиции `indice` каталога. Возвращает `false`, если индекс вне диапазона или запрос отклонён. |
| `bool recargar()` | Запрашивает повторную загрузку открытой сцены с начала. Возвращает `false`, если открытой сцены нет или запрос отклонён. |
| `bool hayPendiente() const` | Возвращает `true`, если запрошена смена сцены. |
| `std::string tomarPendiente()` | Возвращает id запрошенной сцены (пустой, если запроса нет) и удаляет запрос. |
| `void fijarActual(const std::string & id)` | Регистрирует id сцены, оставшейся открытой. |
| `const CatalogoEscenasJuego::Catalogo & catalogo() const` | Возвращает каталог сцен игры. |
| `const std::string & inicioId() const` | Возвращает id сцены, с которой началась игра. |
| `const std::string & actualId() const` | Возвращает id открытой сцены. |
| `const std::string & actualNombre() const` | Возвращает имя открытой сцены или пустую строку, если её нет. |
| `int actualIndice() const` | Возвращает позицию открытой сцены в каталоге или -1, если её нет. |
| `int cantidad() const` | Возвращает количество сцен каталога. |
| `const std::string & nombre(int indice) const` | Возвращает имя сцены в позиции `indice` или пустую строку, если позиция вне диапазона. |
| `const std::string & nombreDe(const std::string & id) const` | Возвращает имя сцены с этим id или пустую строку, если её нет. |
| `bool existe(const std::string & nombreOId) const` | Возвращает `true`, если есть сцена с этим именем (без учёта регистра) или id. |

### [`Scenes/Indice/CatalogoEscenasJuego.h`](../../FunshiEngineGL/src/Scenes/Indice/CatalogoEscenasJuego.h)

#### `struct CatalogoEscenasJuego::Escena`

Сцена игрового каталога: id, имя, путь к индексу объектов, папка объектов и id активной камеры (-1, если её нет).

#### `struct CatalogoEscenasJuego::Catalogo`

Список сцен игры и id открытой сцены.

#### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `const Escena * porId(const Catalogo & catalogo,const std::string & id)` | Возвращает сцену с этим id или `nullptr`, если её нет. |
| `const Escena * actual(const Catalogo & catalogo)` | Возвращает открытую сцену каталога или `nullptr`. |
| `const Escena * buscar(const Catalogo & catalogo,const std::string & nombreOId)` | Ищет сцену по имени без учёта регистра и, если не находит, по точному id; возвращает `nullptr` при отсутствии совпадения. |
| `Catalogo desdeIndice(const IndiceEscenas::Indice & indice,const std::string & actual,const std::map<std::string,int> & camaras,std::string (* prefijoAbsoluto)(const std::string & proyecto,const std::string & relativo),const std::string & proyecto)` | Строит каталог проекта редактора по его индексу: для каждой сцены вычисляет с помощью `prefijoAbsoluto` пути к её индексу объектов и папке и берёт её активную камеру из `camaras`. |
| `nlohmann::json exportadoAJson(const IndiceEscenas::Indice & indice,const std::map<std::string,int> & camaras)` | Возвращает JSON файла `Escenas.json` экспортированной игры: номер формата, id начальной сцены и список сцен с id, именем и активной камерой. |
| `bool leerExportado(const std::string & carpetaScenes,Catalogo & out,std::string & error)` | Считывает сцены экспортированной игры из `Escenas.json` в `carpetaScenes` (или, если его нет, единственную сцену из `Scene.db`), отбрасывая записи с недопустимым id или без имени, и оставляет начальную сцену открытой. Возвращает `false` с причиной в `error`, если нет пригодных сцен или JSON нечитаем. |

### [`Scenes/Indice/CatalogoEscenasJuego.cpp`](../../FunshiEngineGL/src/Scenes/Indice/CatalogoEscenasJuego.cpp)

#### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `std::string minusculas(std::string s)` | Возвращает строку, приведённую к нижнему регистру. |
| `bool idValido(const std::string & id)` | Возвращает `true`, если id содержит от 1 до 32 символов, каждый из которых буквенно-цифровой, `-` или `_`. |
| `std::string conBarra(const std::string & ruta)` | Возвращает путь, оканчивающийся на `/`, добавляя его, если путь ещё не оканчивается на `/` или `\`; пустой путь возвращается без изменений. |
| `std::string textoDe(const nlohmann::json & j,const char * clave)` | Возвращает текстовое значение ключа в JSON-объекте или пустую строку, если ключ отсутствует или значение не текст. |
| `int camaraDe(const std::map<std::string,int> & camaras,const std::string & id)` | Возвращает активную камеру, зарегистрированную для сцены `id`, или -1, если её нет. |

## Scenes/Juego

Сервисы игровой сцены, общие для режима Play редактора и экспортированного runtime. Управляет активной камерой и камерой редактирования, очередью компиляции скриптов с уведомлениями о прогрессе, синхронизацией глобальных свойств сцены с освещением и физикой и игровым интерфейсом: веб-интерфейсами, нативным HUD, преобразованием Canvas в виджеты, а также размещением и вводом Canvas в режимах «Камера» и «Мир».

### [`Scenes/Juego/AplicadorPropiedadesEscena.h`](../../FunshiEngineGL/src/Scenes/Juego/AplicadorPropiedadesEscena.h)

#### `class AplicadorPropiedadesEscena`

Синхронизирует глобальные свойства корня сцены с игровыми системами: цвет 2D-фона, фоновое освещение в `LightSystem` и гравитацию в `PhysicsEngine`. Запоминает последнюю применённую гравитацию, чтобы не устанавливать её повторно, пока не изменятся сцена, физический движок или значение.

| Функция | Описание |
|---|---|
| `PropiedadesEscena * propiedades(SceneRegistry * registry) const` | Возвращает компонент `PropiedadesEscena` корня `registry` или `nullptr`, если его нет. |
| `void colorFondo(SceneRegistry * registry,DimensionProyecto dimension,const Apariencia & apariencia,float out[3]) const` | Записывает в `out` цвет фона: в 2D-проектах, свойства сцены которых задают собственный фон, использует этот цвет; в остальных случаях — эффективный фон `Apariencia`. |
| `void aplicar(SceneRegistry * registry,LightSystem & lightSystem,PhysicsEngine * physics)` | Применяет фоновое освещение из свойств сцены к `lightSystem` и, если есть физический движок, устанавливает гравитацию только при изменении движка, свойств или вектора гравитации по сравнению с последним применением. Ничего не делает, если у корня нет свойств. |
| `void reiniciarCache()` | Забывает синхронизированные физический движок, свойства и гравитацию, так что следующий вызов `aplicar` снова устанавливает гравитацию. |

### [`Scenes/Juego/CameraFrameSafety.h`](../../FunshiEngineGL/src/Scenes/Juego/CameraFrameSafety.h)

#### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `inline CameraComponent * validarCamara(const SceneRegistry * escena,GameObject * propietario,CameraComponent * camara)` | Возвращает `camara`, только если сцена содержит `propietario` и `CameraComponent` этого объекта — это именно `camara`; во всех остальных случаях или если какой-либо аргумент нулевой возвращает `nullptr`. |

### [`Scenes/Juego/Canvas3D.h`](../../FunshiEngineGL/src/Scenes/Juego/Canvas3D.h)

#### `enum Canvas3D::Modo`

Режим отрисовки Canvas: `Pantalla` (поверх вида), `Camara` (на плоскости перед камерой) или `Mundo` (в локальной плоскости XY своего объекта).

#### `struct Canvas3D::Impacto`

Пересечение луча мыши с 3D-Canvas: объект Canvas, пиксель (`x`, `y`) его поверхности и расстояние `t` вдоль луча.

#### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `int modoDe(GameObject & canvas)` | Возвращает режим компонента `Canvas` объекта; `Pantalla`, если у него нет Canvas или сохранённое значение не равно ни `Camara`, ни `Mundo`. |
| `std::vector<GameObject * > recolectarPantalla(ListaDE<GameObject * > * objetos,SceneRegistry * registro=nullptr)` | Возвращает корневые Canvas сцены в режиме `Pantalla` в порядке отрисовки `RecolectorCanvas`. С `registro` (владельцем `objetos`) обходит его представление `Canvas`. |
| `std::vector<GameObject * > recolectar(ListaDE<GameObject * > * objetos,SceneRegistry * registro=nullptr)` | Возвращает корневые Canvas сцены, отрисовываемые в 3D (режимы `Camara` и `Mundo`), в порядке отрисовки `RecolectorCanvas`. С `registro` (владельцем `objetos`) обходит его представление `Canvas`. |
| `void recolectarPorModo(ListaDE<GameObject * > * objetos,std::vector<GameObject * > & pantalla,std::vector<GameObject * > & escena,SceneRegistry * registro=nullptr)` | Выполняет один сбор `RecolectorCanvas` и делит его устойчивым разбиением: `pantalla` получает Canvas в режиме `Pantalla`, а `escena` — в режимах `Camara` и `Mundo`, в том же порядке, что и `recolectarPantalla` и `recolectar`. Заменяет содержимое обоих векторов и сохраняет их ёмкость. С `registro` (владельцем `objetos`) обходит его представление `Canvas`. |
| `GameObject * camaraDe(GameObject & canvas,ListaDE<GameObject * > * objetos,GameObject * camaraJuego)` | Возвращает объект, имя которого совпадает с камерой, указанной в Canvas, и у которого есть `CameraComponent`; если Canvas не называет камеру или она не найдена, возвращает `camaraJuego`. |
| `void tamano(GameObject & canvas,float anchoVista,float altoVista,float & ancho,float & alto)` | Вычисляет размер поверхности Canvas в пикселях: опорное разрешение (минимум 1) в режиме `Mundo` и размер вида в остальных режимах. |
| `bool plano(GameObject & canvas,GameObject * camara,float anchoVista,float altoVista,PlanoCanvas & salida)` | Вычисляет в `salida` плоскость Canvas в мире: в режиме `Mundo` по глобальному преобразованию объекта, а в режиме `Camara` — перед камерой на расстоянии Canvas и не ближе ближней плоскости. Возвращает `false`, если отсутствует Canvas, камера или преобразование, размер пуст или плоскость недопустима. |
| `void ordenarImpactos(std::vector<Impacto> & impactos)` | Стабильно сортирует попадания: сначала попадания в Canvas в режиме `Camara`, а внутри каждой группы — по возрастанию расстояния. |
| `std::vector<Impacto> impactos(const std::vector<GameObject * > & canvases,ListaDE<GameObject * > * objetos,GameObject * camaraJuego,const GameObject * soloCamara,const glm::vec3 & origen,const glm::vec3 & direccion,float anchoVista,float altoVista)` | Возвращает Canvas из `canvases`, пересекаемые лучом, уже отсортированными. Canvas в режиме `Camara` используют свою камеру или `camaraJuego` и, если указан `soloCamara`, учитываются только Canvas этой камеры; попадания дальше ближайшего коллайдера отбрасываются. |
| `float distanciaColisionador(ListaDE<GameObject * > * objetos,const glm::vec3 & origen,const glm::vec3 & direccion)` | Возвращает расстояние по лучу до ближайшего коллайдера сферы, капсулы или куба, рассматриваемых как боксы, выровненные по их локальным осям, игнорируя объекты, принадлежащие Canvas. Возвращает максимум `float`, если луч не пересекает ни одного. |

### [`Scenes/Juego/Canvas3D.cpp`](../../FunshiEngineGL/src/Scenes/Juego/Canvas3D.cpp)

#### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `bool cortarCaja(const glm::vec3 & o,const glm::vec3 & d,const glm::vec3 & min,const glm::vec3 & max,float & t)` | Вычисляет пересечение луча с выровненным по осям боксом в пространстве бокса методом slab. Возвращает `false`, если пересечения нет; если есть, помещает в `t` расстояние входа или 0, если начало луча находится внутри. |

### [`Scenes/Juego/CapaInterfazJuego.h`](../../FunshiEngineGL/src/Scenes/Juego/CapaInterfazJuego.h)

#### `class CapaInterfazJuego`

Слой игрового HUD, общий для режима Play редактора и экспортированной среды выполнения: управляет веб-интерфейсами (через `OverlayInterfaces`), нативным HUD для Canvas в режиме «Экран» и `InterfazGrafica` и 3D-Canvas, проецируемыми из активной камеры. Распределяет ввод мыши и касания между слоями, применяет безопасные отступы и эмулятор телефона и отрисовывает с собственным `UIRenderer`.

| Функция | Описание |
|---|---|
| `CapaInterfazJuego(Rendering::Backend::IRenderBackend & backend,TextureManager * textureManager)` | Создаёт `UIRenderer` поверх бэкенда рендеринга и назначает ему менеджер текстур. |
| `~CapaInterfazJuego()` | Выгружает все веб-представления интерфейсов. |
| `void actualizarNativa(ListaDE<GameObject * > * objetos,bool habilitada,bool esEditor,const SimuladorTelefonoGUI * simuladorTelefono,CameraComponent * camaraActiva,GameObject * objetoCamaraActiva,const InputScripts * inputScripts=nullptr,SceneRegistry * registro=nullptr)` | Собирает экранные Canvas, 3D-Canvas и активные `InterfazGrafica` и, если включено, формирует ввод интерфейса из ImGui (с эмулятором телефона или безопасными отступами) и касаний. Распределяет ввод сверху вниз между интерфейсами и Canvas, синхронизирует состояние веб-слоёв и обновляет 3D-Canvas. С `registro`, владельцем `objetos`, Canvas берутся из его представления `Canvas`. |
| `void actualizarCanvas3D(ListaDE<GameObject * > * objetos,const EntradaUI & entrada,Vec2UI raton,float anchoVista,float altoVista,bool capturado,CameraComponent * camaraActiva,GameObject * objetoCamaraActiva)` | Строит и размещает 3D-Canvas с их размером и, если мышь не захвачена другим слоем, испускает луч из активной камеры, чтобы по порядку передать ввод в локальных пикселях каждому поражённому Canvas; остальные получают заблокированный ввод. |
| `void pintarNativa(ListaDE<GameObject * > * objetos,bool habilitada,bool esEditor,const SimuladorTelefonoGUI * simuladorTelefono,SceneRegistry * registro=nullptr)` | Если включено, отрисовывает в списке переднего плана ImGui экранные Canvas и активные нативные слои каждой `InterfazGrafica` (разрешая маркеры `{{...}}` их состоянием) внутри экрана симулятора телефона или безопасных полей. С `registro`, владельцем `objetos`, Canvas берутся из его представления `Canvas`. |
| `void pintarWebHud(ListaDE<GameObject * > * objetos,float deltaTime,bool recibeInput)` | Отрисовывает веб-HUD интерфейсов сцены и передаёт им ввод, если `recibeInput` истинно. |
| `void pintarVistaPreviaEditor(GameObject * seleccionado,bool modoJuego,float deltaTime,const char * nombreVentana)` | Показывает в окне редактора веб-предпросмотр интерфейса выбранного объекта; в игровом режиме не разделяет состояние интерфейсов. |
| `bool ratonSobreInterfazNativa() const` | Сообщает, находится ли мышь над каким-либо элементом экранного Canvas, 3D-Canvas или интерактивного `InterfazGrafica`. |
| `void tecla(int key,int action)` | Перенаправляет клавишу GLFW веб-интерфейсу, имеющему фокус. |
| `void descargarHud()` | Выгружает только веб-представления HUD. |
| `void limpiarEstadoSimulacion()` | Очищает состояние интерфейсов, веб-представления, собранные списки и текстуры рендерера и включает ожидание отпускания указателя. |
| `void vaciar()` | Выгружает веб-представления, очищает собранные списки и текстуры рендерера и отключает ожидание отпускания указателя. |
| `void filtrarEntradaTrasCambioEscena(EntradaUI & entrada)` | Пока ожидается отпускание указателя после смены сцены, обнуляет нажатия и щелчки во вводе; ожидание заканчивается в первом кадре без нажатых кнопок и касаний. |
| `bool esperandoLiberacionPuntero() const` | Указывает, ожидается ли отпускание указателя после смены сцены. |
| `UIRenderer * uiRenderer()` | Возвращает `UIRenderer` слоя. |
| `EstadoInterfaces & estadoInterfaces()` | Возвращает изменяемую ссылку на общее состояние интерфейсов. |
| `const EstadoInterfaces & estadoInterfaces() const` | Возвращает константную ссылку на общее состояние интерфейсов. |
| `const std::vector<GameObject * > & canvases3D() const` | Возвращает 3D-Canvas, собранные при последнем обновлении. |
| `void setMargenesSeguros(float izquierda,float derecha,float arriba,float abajo)` | Устанавливает безопасные отступы; отрицательные значения принимаются за 0. |

#### `struct CapaInterfazJuego::MargenesSeguros`

Безопасные отступы экрана (слева, справа, сверху, снизу) в пикселях, которые соблюдает нативный HUD вне редактора.

### [`Scenes/Juego/CompiladorScriptsEscena.h`](../../FunshiEngineGL/src/Scenes/Juego/CompiladorScriptsEscena.h)

#### `class CompiladorScriptsEscena`

Очередь компиляции скриптов сцены в две фазы за кадр (показ имени скрипта, затем его компиляция) с прогрессом и результатами загрузки, а также таймеры уведомлений о прогрессе и результате в строке состояния. Подписывается на `EventBus` сцены, чтобы отбрасывать записи удалённых объектов или компонентов.

| Функция | Описание |
|---|---|
| `GameObject * resolverEntradaValida(const CargaPendiente & item,ListaDE<GameObject * > * objs) const` | Возвращает объект-владелец записи, если он ещё существует (разрешается по handle в реестре или поиском в `objs`) и всё ещё содержит скрипт; иначе возвращает `nullptr`. |
| `bool avanzarHastaSiguienteValido(ListaDE<GameObject * > * objs)` | Продвигает индекс очереди, отбрасывая записи, владелец или скрипт которых перестали быть действительными; возвращает `true`, если в текущей позиции осталась действительная запись. |
| `void invalidarPorObjeto(ObjetoHandle handle)` | Очищает записи очереди, владелец которых имеет заданный handle. |
| `void invalidarComponentesMuertos(ObjetoHandle handle)` | Очищает записи очереди (одного объекта, если `handle` допустим, или всех), владелец которых перестал существовать или содержать скрипт. Без связанного реестра ничего не делает. |
| `void descartarColaSinDesreferenciar()` | Очищает очередь и сбрасывает индекс, фазу, индикатор выполняющейся компиляции и имя текущего скрипта, не обращаясь к скриптам в очереди. |
| `CompiladorScriptsEscena() = default` | Конструктор по умолчанию: без привязанной сцены и с пустой очередью. |
| `~CompiladorScriptsEscena()` | Отменяет подписку на события через `desvincularEscena`. |
| `CompiladorScriptsEscena(const CompiladorScriptsEscena &) = delete` | Копирующий конструктор удалён: `CompiladorScriptsEscena` не копируется. |
| `CompiladorScriptsEscena & operator =(const CompiladorScriptsEscena &) = delete` | Удалённый оператор копирующего присваивания: `CompiladorScriptsEscena` нельзя копировать. |
| `void vincularEscena(SceneRegistry * registry,EventBus * events)` | Связывает реестр и шину событий сцены и подписывается на события очистки сцены, удаления объекта и изменения структуры компонентов для инвалидации записей очереди. |
| `void desvincularEscena()` | Отменяет подписку на шину событий и забывает реестр и шину. |
| `void encolarIniciales(ListaDE<GameObject * > * objs,bool inmediato=false)` | Обходит скрипты сцены, которые нужно скомпилировать: в том же кадре загружает находящиеся в кэше (или все, если `inmediato` истинно) и ставит остальные в очередь с отложенной загрузкой. Сбрасывает счётчики и результаты и оставляет компиляцию выполняющейся, если остались допустимые записи. На время вызова держит открытой `CacheArtefactosCpp::SesionHuellas`, поэтому запрос к кэшу и загрузка всех экземпляров одного исходника используют один отпечаток include. |
| `void procesar(ListaDE<GameObject * > * objs,bool enSimulacion,bool esRuntimeExportado=false)` | Вне симуляции очищает очередь. В симуляции при пустой очереди ищет скрипты, которые нужно скомпилировать (кроме экспортированной среды выполнения); при наличии записей поочерёдно по кадрам публикует имя текущего скрипта и загружает его, регистрируя результат и переходя к следующей допустимой записи. Каждый шаг держит открытой `CacheArtefactosCpp::SesionHuellas` только на время вызова. |
| `void limpiarCola(ListaDE<GameObject * > * objs=nullptr)` | Снимает откладывание загрузки со скриптов, ещё находящихся в очереди и остающихся допустимыми, и очищает очередь. |
| `void descargarTodos(ListaDE<GameObject * > * objs)` | Очищает очередь, очищает все интерфейсы Kotlin и освобождает поведение каждого `Script` объектов сцены. |
| `void notificarInicioPlay()` | Показывает уведомление о прогрессе в течение минимального времени `kOverlayProgresoMin` и отмечает, что по завершении нужно показать результат. |
| `void actualizarOverlay(float dt)` | Обновляет таймеры уведомлений: сохраняет прогресс видимым, пока идёт компиляция, по завершении скрывает его после минимального времени и показывает результат в течение `kOverlayResultadoSeg` секунд. |
| `bool enCurso() const` | Указывает, выполняется ли компиляция скриптов. |
| `bool colaVacia() const` | Указывает, пуста ли очередь компиляции. |
| `const std::string & cargaActual() const` | Возвращает путь к обрабатываемому скрипту. |
| `std::size_t cargaHecha() const` | Возвращает количество скриптов, уже загруженных в текущей партии. |
| `std::size_t cargaTotal() const` | Возвращает общее количество скриптов текущей партии. |
| `const std::vector<ScriptRuntime::ResultadoCarga> & resultados() const` | Возвращает результаты загрузки текущей партии. |
| `bool overlayProgresoVisible() const` | Сообщает, нужно ли показывать уведомление о ходе компиляции. |
| `bool overlayResultadoVisible() const` | Сообщает, нужно ли показывать уведомление о результате компиляции. |

#### `struct CompiladorScriptsEscena::CargaPendiente`

Запись очереди компиляции: указатель на `Script`, handle объекта-владельца и указатель на владельца, используемый при отсутствии действительного handle.

#### `enum CompiladorScriptsEscena::FaseCarga`

Фаза обработки текущего скрипта очереди: `Mostrar` (публикует его имя) или `Compilar` (загружает его).

### [`Scenes/Juego/CompiladorScriptsEscena.cpp`](../../FunshiEngineGL/src/Scenes/Juego/CompiladorScriptsEscena.cpp)

#### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `bool objetoContieneScript(GameObject * owner,const Script * script)` | Сообщает, содержит ли список компонентов `owner` в точности компонент `script`; возвращает `false`, если какой-либо из них нулевой или у объекта нет компонентов. |

### [`Scenes/Juego/GestorCamarasEscena.h`](../../FunshiEngineGL/src/Scenes/Juego/GestorCamarasEscena.h)

#### `class GestorCamarasEscena`

Менеджер камер сцены: определяет активную игровую камеру (запрошенную, первую в сцене или созданную, если камер нет), хранит свободную камеру окна просмотра редактора вне реестра, сохраняет и применяет её состояние, адаптирует её к 2D- или 3D-проектам и хранит чувствительность навигации.

| Функция | Описание |
|---|---|
| `void asegurarCamaraEdicion(DimensionProyecto dimension)` | Создаёт камеру редактирования, если её ещё нет: `SimpleObject` с именем `CamaraEdicion` с `Transform` в начальной позиции в зависимости от размерности и `CameraComponent` (ортографическим в 2D), который не добавляется в реестр сцены. |
| `void fijarCamaraSolicitada(GameObject * object)` | Сохраняет объект как запрошенную камеру вместе с его `ObjetoHandle`; `nullptr` отменяет запрос. |
| `bool camaraSolicitadaVigente() const` | Указывает, есть ли запрошенная камера и по-прежнему ли реестр разрешает её handle в тот же адрес; удалённый объект перестаёт учитываться, даже если его адрес занял другой. |
| `GestorCamarasEscena(SceneRegistry * registry,EditorController * editor)` | Сохраняет указатели на реестр сцены и на контроллер редактора. |
| `~GestorCamarasEscena()` | Деструктор по умолчанию: освобождает собственную камеру редактирования. |
| `CameraComponent * getActiveCamera(DimensionProyecto dimension)` | Возвращает активную камеру игры: запрошенную, если она ещё есть в сцене, иначе первую с `CameraComponent`, а если таких нет, создаёт через редактор объект `CamaraPrincipal` с камерой в начальной позиции (ортографической в 2D). Возвращает `nullptr`, если нет ни реестра, ни способа её создать. Запрошенная камера проверяется по handle. |
| `GameObject * getActiveCameraObject() const` | Возвращает объект активной камеры, разрешённой при последнем вызове `getActiveCamera`. |
| `GameObject * getRequestedActiveCamera() const` | Возвращает объект камеры, запрошенной как активная, или `nullptr`. |
| `void limpiarSiEsSolicitada(const GameObject * objeto)` | Обнуляет запрошенную камеру, если она совпадает с `objeto`. |
| `void reiniciarContadorCamaras()` | Сбрасывает в 0 счётчик, используемый для нумерации новых камер. |
| `CameraComponent * getEditorCamera(DimensionProyecto dimension)` | Возвращает `CameraComponent` камеры редактирования, при необходимости создавая её. |
| `GameObject * getEditorCameraObject(DimensionProyecto dimension)` | Возвращает объект камеры редактирования, при необходимости создавая его. |
| `CameraComponent * getViewportCamera(bool usarCamaraJuego,DimensionProyecto dimension)` | Возвращает камеру, используемую во вьюпорте: активную игровую, если `usarCamaraJuego` истинно, или камеру редактирования в остальных случаях. |
| `GameObject * getViewportCameraObject(bool usarCamaraJuego,DimensionProyecto dimension)` | Возвращает объект камеры, используемой во вьюпорте: объект активной игровой камеры или объект камеры редактирования. |
| `CamaraEdicion obtenerEstadoCamaraEdicion() const` | Возвращает состояние камеры редактирования (позиция, поворот, поле зрения, ортографический размер и проекция), помеченное как настроенное, или состояние по умолчанию, если камеры или её компонентов нет. |
| `void aplicarEstadoCamaraEdicion(const CamaraEdicion & estado,DimensionProyecto dimension)` | Применяет сохранённое состояние к камере редактирования; в 2D принудительно устанавливает ортографическую проекцию, нейтральный поворот и допустимое расстояние по Z. Без настроенного состояния помещает её в начальную позицию с полем зрения 45 и ортографическим размером 5. |
| `void ajustarDimension(DimensionProyecto dimension)` | Если проект 2D, устанавливает камеру редактирования с нейтральным поворотом, корректирует её расстояние по Z, если оно меньше или равно 1, и принудительно включает ортографическую проекцию. |
| `void setActiveCamera(GameObject * object)` | Запрашивает заданный объект в качестве активной камеры, если он находится в сцене и имеет `CameraComponent`; иначе отменяет запрос. |
| `int getActiveCameraId() const` | Возвращает id объекта камеры, запрошенной как активная, или -1, если такой нет или она больше не находится в сцене. |
| `void setActiveCameraById(int id)` | Запрашивает в качестве активной камеру, объект которой имеет заданный id; при отрицательном id или отсутствии совпадений отменяет запрос. |
| `void limpiarCacheCamaraActiva()` | Забывает разрешённую активную камеру, её объект и запрошенную камеру. |
| `GameObject * agregarCamaraEnVistaActiva(bool usarCamaraJuego,DimensionProyecto dimension)` | Создаёт через редактор объект с видимым `CameraComponent` в позиции и с поворотом камеры окна просмотра и неповторяющимся именем `Camara N`; запрашивает её как активную, выделяет и возвращает её или возвращает `nullptr`, если нет редактора или реестра. |
| `float getSensibilidadCamara() const` | Возвращает чувствительность вращения камеры редактора. |
| `void setSensibilidadCamara(float valor)` | Устанавливает чувствительность вращения камеры; игнорирует неположительные значения. |
| `float getSensibilidadMovimientoCamara() const` | Возвращает чувствительность смещения камеры редактора. |
| `void setSensibilidadMovimientoCamara(float valor)` | Устанавливает чувствительность перемещения камеры; игнорирует неположительные значения. |

### [`Scenes/Juego/InterfacesJuego.h`](../../FunshiEngineGL/src/Scenes/Juego/InterfacesJuego.h)

#### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `std::vector<InterfaceComponent * > recolectarDeEscena(ListaDE<GameObject * > * objetos)` | Возвращает активные `InterfaceComponent` с HTML-путём у объектов, активных в иерархии, включая адаптеры активных веб-слоёв каждой `InterfazGrafica`, стабильно отсортированные по возрастанию `z`. |
| `std::vector<InterfazGrafica * > recolectarInterfacesGraficas(ListaDE<GameObject * > * objetos)` | Возвращает активные компоненты `InterfazGrafica` объектов, активных в иерархии, стабильно отсортированные по возрастанию `z`. |

### [`Scenes/Juego/OverlayInterfaces.h`](../../FunshiEngineGL/src/Scenes/Juego/OverlayInterfaces.h)

#### `class OverlayInterfaces`

Отрисовывает веб-интерфейсы (HTML) сцены как HUD поверх игрового экрана и их предпросмотр в окне редактора с раздельными наборами представлений `VistasWebUI`. Передаёт мышь представлению с наибольшим `z` под курсором, которое получает фокус клавиатуры.

| Функция | Описание |
|---|---|
| `void pintarHud(ListaDE<GameObject * > * objetos,EstadoInterfaces * estado,float deltaTime,bool recibeInput)` | Собирает активные интерфейсы, синхронизирует их представления с размером экрана и состоянием скриптов, размещает их согласно якорю, отрисовывает в списке переднего плана и, если `recibeInput` истинно, маршрутизирует мышь; иначе отпускает фокус. |
| `void pintarVistaPrevia(GameObject * seleccionado,EstadoInterfaces * estado,float deltaTime,const char * nombreVentana)` | Показывает в окне `nombreVentana` веб-представление интерфейса выбранного объекта, масштабированное по доступной ширине, или сообщения о загрузке, ошибке или отсутствии текстуры; передаёт мышь и фокус, пока курсор над изображением. Если у объекта нет интерфейса с HTML, выгружает предпросмотр. |
| `void tecla(int codigo,int action)` | Отправляет клавишу GLFW представлению с фокусом; `action` 0 — отпускание, 1 — нажатие, 2 — повтор. |
| `void descargarHud()` | Снимает фокус и выгружает представления HUD. |
| `void vaciar()` | Снимает фокус и выгружает представления HUD и предпросмотра. |
| `void enrutarRaton(const std::vector<InterfaceComponent * > & interfaces)` | Ищет в порядке убывания `z` загруженное представление, прямоугольник которого содержит мышь, передаёт ему фокус и пересылает ему мышь в локальных координатах; если ни одно не содержит мышь, снимает фокус. |
| `void soltarFoco()` | Снимает фокус клавиатуры с представления, которое его имело, и забывает интерфейс с фокусом. |

### [`Scenes/Juego/OverlayInterfaces.cpp`](../../FunshiEngineGL/src/Scenes/Juego/OverlayInterfaces.cpp)

#### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `ImTextureID aTextura(void * handle)` | Преобразует обобщённый handle текстуры в `ImTextureID`. |
| `void reenviarRaton(VistaWebUI & vista,int x,int y)` | Передаёт веб-представлению позицию мыши в локальных координатах, нажатия и отпускания трёх кнопок и колесо. |

### [`Scenes/Juego/PlanoCanvas.h`](../../FunshiEngineGL/src/Scenes/Juego/PlanoCanvas.h)

#### `struct PlanoCanvas`

Расположение в мире поверхности Canvas в режиме `Camara` или `Mundo`: точка пикселя (0, 0), мировые смещения на пиксель вправо и вниз и размер поверхности в пикселях. Используется отрисовкой, вводом мыши и редактором.

| Функция | Описание |
|---|---|
| `glm::vec3 punto(float x,float y) const` | Возвращает мировую точку, соответствующую пикселю (`x`, `y`). |
| `glm::vec3 centro() const` | Возвращает мировую точку центра поверхности. |
| `glm::vec3 normal() const` | Возвращает единичную нормаль стороны, с которой Canvas читается правильно; если оси вырождены, возвращает (0, 0, 1). |
| `bool valido() const` | Указывает, имеет ли плоскость положительный размер и ненулевые непараллельные оси. |

#### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `void tamanoPlanoCamara(bool ortografica,float fovGrados,float mediaAlturaOrto,float aspecto,float distancia,float & ancho,float & alto)` | Вычисляет ширину и высоту сечения frustum на расстоянии `distancia` в мировых единицах: в ортографической проекции высота равна удвоенному `mediaAlturaOrto`, а в перспективной зависит от вертикального поля зрения (ограниченного диапазоном от 1 до 179 градусов); ширина равна высоте, умноженной на соотношение сторон. |
| `PlanoCanvas deCamara(const glm::mat4 & vista,bool ortografica,float fovGrados,float mediaAlturaOrto,float aspecto,float distancia,float anchoPx,float altoPx)` | Строит плоскость Canvas в режиме `Camara`: центрированную перед камерой, заданной матрицей вида, на расстоянии `distancia`, занимающую весь frustum и с поверхностью `anchoPx` на `altoPx` пикселей. |
| `PlanoCanvas deMundo(const glm::mat4 & modelo,float anchoPx,float altoPx,float pixelesPorUnidad)` | Строит плоскость Canvas в режиме `Mundo`: в локальной плоскости XY объекта, центрированную в его начале координат, с `pixelesPorUnidad` пикселями на единицу (100, если значение не положительно) до применения масштаба объекта. |
| `bool cortar(const PlanoCanvas & plano,const glm::vec3 & origenRayo,const glm::vec3 & direccionRayo,float & x,float & y,float & t)` | Пересекает луч с единичным вектором направления с плоскостью и помещает в `x`, `y` пиксель, а в `t` расстояние. Возвращает `false`, если плоскость недопустима, луч параллелен, пересечение находится позади начала луча или точка выходит за пределы прямоугольника. |
| `void pixelDe(const PlanoCanvas & plano,const glm::vec3 & punto,float & x,float & y)` | Проецирует мировую точку на плоскость и оставляет в `x`, `y` координаты соответствующего пикселя. |

### [`Scenes/Juego/PlanoCanvas.cpp`](../../FunshiEngineGL/src/Scenes/Juego/PlanoCanvas.cpp)

#### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `float largo2(const glm::vec3 & v)` | Возвращает квадрат длины вектора. |

### [`Scenes/Juego/RecolectorCanvas.h`](../../FunshiEngineGL/src/Scenes/Juego/RecolectorCanvas.h)

#### `struct RecolectorCanvas::ElementoCanvas`

Уже вычисленный элемент Canvas: объект, прямоугольник в пикселях экрана, прямоугольник родителя, в котором он размещён, накопленная альфа и интерактивность.

#### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `std::vector<GameObject * > recolectar(ListaDE<GameObject * > * objetos,SceneRegistry * registro=nullptr)` | Возвращает объекты с `Canvas`, активные в иерархии и не находящиеся внутри другого Canvas, стабильно отсортированные по порядку Canvas. С `registro` (владельцем `objetos`) обходит его представление `Canvas`. |
| `void construir(GameObject & canvas,float ancho,float alto,LienzoUI & salida)` | Заменяет виджеты в `salida` виджетами элементов Canvas, вычисленными для экрана размером `ancho` на `alto` пикселей; id каждого виджета — имя объекта. |
| `void sincronizarDesdeSistema(GameObject & canvas,const SistemaUI & sistema)` | Копирует обратно в компоненты `DeslizadorUI`, `CasillaUI` и `DesplegableUI` Canvas значения, изменившиеся в `SistemaUI` в результате взаимодействия. |
| `float escalaDe(GameObject & canvas,float ancho,float alto)` | Возвращает коэффициент масштаба Canvas для экрана `ancho` на `alto` пикселей или 1, если у объекта нет Canvas. |
| `std::vector<ElementoCanvas> resolver(GameObject & canvas,float ancho,float alto)` | Возвращает элементы Canvas, разрешённые для экрана `ancho` на `alto`, в порядке отрисовки, исходя из альфы и интерактивности `GrupoUI` самого Canvas. Возвращает пустой список, если у объекта нет Canvas. |
| `GameObject * canvasRaiz(GameObject & objeto)` | Возвращает самый внешний Canvas среди объекта и его предков (сам объект, если он единственный) или `nullptr`, если Canvas нет ни у кого. |
| `bool enCanvasDePantalla(GameObject & objeto)` | Указывает, находится ли корневой Canvas, содержащий объект, в режиме Pantalla. |
| `bool sinTransformacion(GameObject & objeto)` | Указывает, не используется ли 3D-трансформация объекта, потому что его размещает Canvas: истинно для элементов любого Canvas и для самого Canvas, кроме корневого Canvas в режиме «Мир». |
| `GameObject * elementoPorNombre(GameObject & canvas,const std::string & nombre)` | Возвращает первый в порядке иерархии элемент Canvas, имя которого совпадает с `nombre`, или `nullptr`. |
| `std::vector<std::string> nombresDeElementos(GameObject & canvas)` | Возвращает имена элементов Canvas в порядке иерархии. |

### [`Scenes/Juego/RecolectorCanvas.cpp`](../../FunshiEngineGL/src/Scenes/Juego/RecolectorCanvas.cpp)

#### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `Vec2UI vec2(const float (& v)[2])` | Преобразует массив из двух значений с плавающей точкой в `Vec2UI`. |
| `ColorUI color(const float (& c)[4])` | Преобразует массив RGBA из четырёх чисел с плавающей точкой в `ColorUI`. |
| `ColorUI multiplicar(const ColorUI & a,const ColorUI & b)` | Возвращает поканальное произведение двух цветов. |
| `ColorUI aplicarAlfa(ColorUI c,float alfa)` | Возвращает цвет с альфой, умноженной на `alfa`, ограниченный [0, 1]. |
| `GeometriaUI geometriaDe(const funshi::escena::RectTransformUI & rt)` | Преобразует данные `RectTransformUI` (якоря, опорная точка, позиция и размер) в `GeometriaUI`. |
| `EscaladoCanvas escaladoDe(const funshi::escena::Canvas & c)` | Преобразует данные масштабирования компонента `Canvas` в `EscaladoCanvas` (постоянные пиксели или масштабирование вместе с экраном, эталонное разрешение, смешивание и фиксированный коэффициент). |
| `WidgetUI widgetBase(const std::string & id,TipoWidgetUI tipo,const RectUI & r)` | Создаёт `WidgetUI` с заданными id и типом, привязанный к верхнему левому углу, со смещением и размером уже разрешённого прямоугольника. |
| `void agregarWidgets(GameObject & objeto,const RectUI & r,float escala,float alfaGrupo,bool interactivoGrupo,LienzoUI & salida)` | Добавляет в `salida` виджеты, соответствующие компонентам интерфейса объекта (панель, кнопка, окрашенная своим изображением, изображение, слайдер, флажок, раскрывающийся список и текст), применяя альфу и интерактивность, унаследованные от групп, и масштабируя размеры шрифта. |
| `void recorrer(GameObject & padre,const RectUI & rectPadre,float escala,float alfaPadre,bool interactivoPadre,std::vector<ElementoCanvas> & salida,int profundidad)` | Рекурсивно обходит активных потомков `padre` до максимальной глубины, накапливая альфу и интерактивность `GrupoUI` и разрешая прямоугольник каждого потомка с `RectTransformUI` внутри прямоугольника его родителя; добавляет каждый элемент в `salida` в порядке отрисовки. |
| `template<typename Visitante> bool visitarElementos(GameObject & padre,Visitante && visitar,int profundidad)` | Рекурсивно обходит потомков `padre` с `RectTransformUI` в порядке иерархии и вызывает `visitar` для каждого; останавливается и возвращает `true`, как только посетитель возвращает `true`. |

## Scenes/Registro

Структурный реестр сцены. `SceneRegistry` владеет всеми `GameObject`, хранит иерархию в связном дереве, линейное представление, перестраиваемое по требованию, и индексы по id, handle, позиции и тегу и предоставляет создание, удаление, смену родителя, а также извлечение и восстановление поддеревьев для отмены; также включает доступ к свойствам сцены корня и политику начального заполнения в зависимости от размерности проекта. Также поддерживает представления по типу компонента: плотные списки пар (объект, компонент) в порядке линейного представления, которые системы обходят, чтобы посещать только объекты одного типа.

### [`Scenes/Registro/PropiedadesEscenaRaiz.h`](../../FunshiEngineGL/src/Scenes/Registro/PropiedadesEscenaRaiz.h)

#### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `PropiedadesEscena * de(SceneRegistry * escena)` | Возвращает компонент `PropiedadesEscena` корня сцены или `nullptr`, если сцена равна null, не имеет корня или корень не имеет этого компонента. |
| `PropiedadesEscena * de(GameObject * raiz)` | Возвращает компонент `PropiedadesEscena` корневого объекта или `nullptr`, если корень равен null или не имеет этого компонента. |
| `PropiedadesEscena * garantizar(SceneRegistry & escena)` | Гарантирует наличие у корня `PropiedadesEscena`: если его нет, создаёт экземпляр, который берёт туман из первого видимого `Skybox` сцены, и добавляет его к корню. Возвращает свойства или `nullptr`, если корня нет. |

### [`Scenes/Registro/RecorridoComponentes.h`](../../FunshiEngineGL/src/Scenes/Registro/RecorridoComponentes.h)

#### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `template<typename T,typename F> void recorrerConComponente(ListaDE<GameObject * > * objetos,SceneRegistry * registro,F && visitar)` | Вызывает `visitar(objeto, componente)` для каждого объекта из `objetos`, у которого есть компонент `T`, в порядке списка, передавая первый в порядке вставки (тот же, что возвращает `getComponent<T>`). Если `registro` владеет `objetos` (это его линейное представление), обходит представление `T` реестра и посещает только объекты с этим компонентом; иначе обходит список и опрашивает каждый объект. При обходе через представление `visitar` не должна изменять сцену или компоненты зарегистрированных объектов. |

### [`Scenes/Registro/SceneRegistry.h`](../../FunshiEngineGL/src/Scenes/Registro/SceneRegistry.h)

#### `class SceneRegistry`

Владелец всех `GameObject` сцены: хранит их как `std::unique_ptr` и поддерживает иерархию в `ArbolEnlazado`, линейное представление в прямом порядке обхода, перестраиваемое только после изменений, и индексы по handle, id, позиции в дереве и тегу. Повторно использует id, освобождённые при удалении, и предоставляет только невладеющие указатели. Назначает каждому зарегистрированному объекту плотный слот — индекс в векторе, где хранятся объект и его `ObjetoHandle`: слот освобождается, когда объект покидает сцену, и его занимает следующий зарегистрированный объект; поскольку handle никогда не повторяется, он служит поколением слота. Для каждого запрошенного типа компонента хранит представление с парами (объект, компонент) компонентов этого типа или производных, в прямом порядке и, внутри объекта, в порядке вставки; каждый зарегистрированный объект получает счётчик изменений компонентов реестра, поэтому представления пересобираются только при изменении структуры или когда зарегистрированный объект добавляет, удаляет или извлекает компоненты.

| Функция | Описание |
|---|---|
| `void createDefaultRoot()` | Создаёт корень по умолчанию: `ObjetoEscena` с id 0, без родителя, в качестве корня дерева и регистрирует его индексы. |
| `void refreshTransformOrigins(Position<GameObject * > * parent)` | Рекурсивно обходит потомков `parent` в дереве и задаёт каждому объекту его родительскую сущность. |
| `void registrarIndicesObjeto(GameObject * obj,Position<GameObject * > * pos)` | Регистрирует объект в индексах по позиции и id, назначает ему слот (последний освобождённый или новый в конце) с его handle, обновляет наибольший встреченный id и увеличивает структурную ревизию. Если id уже использует другой зарегистрированный объект, отмечает, что есть повторяющиеся id (отметку снимают `clear` и `replaceRoot`). При регистрации нового объекта передаёт ему счётчик изменений компонентов реестра. |
| `void desregistrarIndicesObjeto(GameObject * obj)` | Удаляет объект из индексов по позиции и id (запись id — только если она указывает на него), освобождает его слот для повторного использования и увеличивает структурную ревизию. Объект перестаёт сообщать реестру об изменениях своих компонентов. |
| `void vaciarIndices()` | Очищает слоты, список свободных слотов и индексы по handle, позиции, id и тегу. Перед этим отключает у каждого зарегистрированного объекта счётчик изменений компонентов. |
| `void asegurarIndiceEtiquetas() const` | Перестраивает индекс объектов по тегам, если изменилась структурная ревизия или глобальная ревизия тегов `GameObject`, обходя линейное представление, если оно актуально, или иначе — владеемые объекты. |
| `template<typename T> static bool esComponenteDe(const Component * componente)` | Фильтр представления `T`: сообщает, является ли компонент `T` или производным от `T` (`dynamic_cast`). |
| `SceneRegistry()` | Конструктор: создаёт корень по умолчанию. |
| `~SceneRegistry()` | Очищает линейное представление, удаляет дерево, очищает индексы и уничтожает все принадлежащие объекты. |
| `ArbolEnlazado<GameObject * > * getEntitysTree()` | Возвращает невладеющий указатель на дерево иерархии. |
| `ListaDE<GameObject * > * getGameObjects()` | Возвращает невладеющий указатель на линейное представление объектов. |
| `void refreshGameObjectView()` | Если с прошлого раза были изменения, перестраивает линейное представление за один проход в прямом порядке (без корня) и синхронизирует родительскую сущность каждого объекта. Проход использует `ArbolEnlazado::recorrerDescendientesPreorden`, который не проверяет каждую позицию среди её братьев. |
| `void iniciarCargaLote()` | Входит в режим пакетной загрузки, увеличивая счётчик; пока он активен, вставки не перестраивают линейное представление. |
| `void finalizarCargaLote()` | Уменьшает счётчик пакетной загрузки и, когда он достигает нуля, перестраивает линейное представление, если оно устарело. |
| `GameObject * getRoot() const` | Возвращает корневой объект дерева или `nullptr`, если дерево пусто. |
| `bool contains(GameObject * object) const` | Указывает, зарегистрирован ли объект по этому адресу. Новый объект, занявший адрес удалённого, тоже проходит проверку: код, хранящий указатель между кадрами, проверяет его по handle через `contiene` или `resolver`. |
| `GameObject * resolver(ObjetoHandle handle) const` | Возвращает объект, зарегистрированный с этим handle, за O(1), находя его слот и сравнивая сохранённый handle, или `nullptr`, если handle недопустим или не зарегистрирован. |
| `bool contiene(ObjetoHandle handle) const` | Указывает, соответствует ли хэндл зарегистрированному объекту. |
| `std::uint32_t slotDe(const GameObject * object) const` | Возвращает слот объекта в диапазоне [0, `capacidadSlots()`) или `kSinSlot`, если он нулевой или не зарегистрирован. |
| `GameObject * objetoEnSlot(std::uint32_t slot) const` | Возвращает объект, занимающий слот, или `nullptr`, если слот свободен или вне диапазона. |
| `ObjetoHandle handleEnSlot(std::uint32_t slot) const` | Возвращает handle объекта, занимающего слот, или недопустимый handle, если слот свободен или вне диапазона. |
| `std::size_t capacidadSlots() const` | Возвращает количество слотов, занятых и свободных: верхнюю границу любого слота плюс один, для задания размера параллельных структур по объектам. |
| `GameObject * createObject(std::unique_ptr<GameObject> object,GameObject * parent=nullptr)` | Принимает владение объектом и вставляет его как дочерний для `parent` (или корня); если дерево пусто, делает его корнем. Назначает свободный id, если у объекта id 0, или убирает его id из свободных и возвращает невладеющий указатель или `nullptr`, если объект равен null или родитель не зарегистрирован. |
| `int siguienteIdDisponible() const` | Возвращает, не резервируя его, наименьший освобождённый id или, если таких нет, следующий неиспользованный id начиная с максимального встреченного (минимум 1). |
| `int reservarSiguienteId()` | Извлекает и возвращает наименьший освобождённый id или, если таких нет, следующий доступный id, обновляя максимальный встреченный id. |
| `bool cambiarId(GameObject * object,int nuevoId)` | Изменяет id зарегистрированного объекта и обновляет индекс по id: удаляет запись прежнего id, если она указывает на объект, исключает новый id из освобождённых и обновляет максимальный встреченный id; прежний id в освобождённые не попадает. Возвращает `true`, если у объекта уже был этот id, и `false`, если объект не зарегистрирован, id отрицательный или его использует другой объект. |
| `bool replaceRoot(std::unique_ptr<GameObject> root)` | Очищает сцену и заменяет корень полученным объектом, сбрасывая все индексы и счётчики. Возвращает `false`, если объект нулевой. |
| `bool deleteObject(GameObject * object)` | Удаляет объект и всё его поддерево, освобождая их id; если это корень, очищает сцену. Возвращает `false`, если объект не зарегистрирован. |
| `bool deleteObjectByID(int id)` | Удаляет объект с заданным id и его поддерево. Возвращает `false`, если объекта не существует. |
| `bool reparent(GameObject * object,GameObject * parent,bool preservarPoseMundial=true)` | Перемещает объект, делая его дочерним для `parent`; по умолчанию переписывает его локальную трансформацию, чтобы сохранить мировую позу. Если объект перемещён, увеличивает структурную ревизию, чтобы индекс по тегам следовал новому прямому порядку. Возвращает `false`, если какой-либо из них не зарегистрирован, это один и тот же объект, объект является корнем или `parent` является потомком объекта. |
| `void clear()` | Очищает сцену: удаляет дерево, представление, индексы, освобождённые id и все объекты и создаёт новый корень по умолчанию. Слоты начинаются заново с новым корнем. |
| `GameObject * getObjectByID(int id) const` | Возвращает объект с заданным id, используя индекс по id, а если его там нет — обходя принадлежащие объекты; возвращает `nullptr`, если объекта не существует. |
| `bool indicePorIdCoincideConVista() const` | Возвращает `true`, если линейное представление актуально и ни один id не повторяется; тогда объект, который возвращает `getObjectByID`, — первый в представлении с этим id или корень, которого в представлении нет. |
| `const std::vector<GameObject * > & obtenerObjetosPorEtiqueta(const std::string & etiqueta) const` | Возвращает список объектов с заданным тегом, перестраивая индекс по тегам, только если изменилась структура или какой-либо тег; возвращает пустой список, если совпадений нет. |
| `template<typename T> const std::vector<ParComponente> & vistaComponentes()` | Актуализирует линейное представление и возвращает представление типа `T`: пары (объект, компонент) каждого компонента, который является `T` или производным от `T`, в порядке линейного представления (прямой порядок, без корня) и, внутри объекта, в порядке вставки; объект с несколькими компонентами этого типа даёт несколько пар. Представления пересобираются, только если изменилась структура или компоненты какого-либо зарегистрированного объекта. Список действителен до следующего изменения сцены: во время его обхода нельзя запрашивать то же представление или изменять сцену. |
| `void actualizarTransformsGlobales()` | Актуализирует линейное представление и вычисляет глобальные трансформации корня и каждого объекта представления в прямом порядке, каждую по уже вычисленной в том же проходе глобальной трансформации родителя (`Entity::actualizarGlobalEnPasada`), и оставляет их закреплёнными, пока не изменится какая-либо ревизия `Transform` или иерархия. Результаты те же, что даёт `getGlobalTransform` при запросе по каждому объекту. Ничего не обходит, если последний проход реестра всё ещё действует и структура не изменилась. |
| `std::uint64_t revisionComponentes() const` | Возвращает счётчик добавлений, удалений и извлечений компонентов в зарегистрированных объектах. |
| `std::uint64_t reconstruccionesVistasComponentes() const` | Возвращает, сколько проходов сборки представлений по типу выполнил реестр. |
| `std::vector<std::unique_ptr<GameObject>> takeSubtree(GameObject * object)` | Отсоединяет от дерева объект и его поддерево, удаляет их из индексов, освобождает их id и возвращает их `std::unique_ptr` в прямом порядке (родитель перед потомками). Возвращает пустой вектор, если объект нулевой, является корнем или не зарегистрирован. Извлечённые объекты сохраняют свой handle, а их слоты освобождаются. |
| `GameObject * restoreSubtree(std::vector<std::unique_ptr<GameObject>> objects,GameObject * parent)` | Повторно вставляет объекты, извлечённые через `takeSubtree`, под `parent` (или корень), сохраняя внутренние для пакета связи родитель-потомок и переназначая id, которые уже используются. Возвращает первый восстановленный объект или `nullptr`, если пакет пуст или родитель не зарегистрирован. Каждый восстановленный объект сохраняет свой handle и занимает свободный или новый слот. |

#### `struct SceneRegistry::SlotObjeto`

Плотный слот реестра: занимающий его `GameObject` и его `ObjetoHandle`; у свободного слота объект нулевой, а handle недопустим.

### [`Scenes/Registro/SiembraEscena.h`](../../FunshiEngineGL/src/Scenes/Registro/SiembraEscena.h)

#### `struct SiembraEscena::PosicionInicial`

Начальная позиция (`x`, `y`, `z`) главной камеры, создаваемой в новой сцене.

#### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `inline bool sembrarGrilla(DimensionProyecto dimension)` | Указывает, должна ли новая сцена включать координатную сетку: только в проектах `DimensionProyecto::TresD`. |
| `inline PosicionInicial posicionCamaraInicial(DimensionProyecto dimension)` | Возвращает начальную позицию камеры: (0, 0, 40) в 2D-проектах и (0, 8, 40) в 3D-проектах. |

### [`Scenes/Registro/VistasComponentes.h`](../../FunshiEngineGL/src/Scenes/Registro/VistasComponentes.h)

#### `struct ParComponente`

Компонент сцены вместе с объектом, которому он принадлежит.

#### `class VistasComponentes`

Представления сцены по типу компонента, которыми владеет `SceneRegistry`. Для каждого запрошенного типа хранит плотный список `ParComponente` с компонентами этого типа или производных, в порядке линейного представления и, внутри объекта, в порядке вставки. Представления запоминают ревизию сцены, с которой были собраны: при другой ревизии все известные представления пересобираются за один проход по объектам, а тип, запрошенный впервые без изменений сцены, собирает только своё представление. Каждое представление живёт в отдельном блоке, поэтому запрос нового типа не перемещает списки остальных.

| Функция | Описание |
|---|---|
| `const std::vector<ParComponente> & obtener(const std::type_info & tipo,Filtro filtro,ListaDE<GameObject * > & objetos,Revision revision)` | Возвращает представление `tipo`, собранное по `objetos` (линейное представление уже актуально), создавая его при первом запросе. Если `revision` отличается от сохранённой, очищает и пересобирает все представления за один проход; иначе, если тип новый, собирает только его представление. Список действителен до следующего вызова, который его пересоберёт. |
| `std::uint64_t reconstrucciones() const` | Возвращает количество проходов сборки, выполненных с момента создания объекта. |
| `const TipoConcreto & clasificar(const Component & componente)` | Возвращает представления, в которые входит конкретный тип компонента, проверяя фильтр каждого представления только один раз для каждого конкретного типа (в том числе для представлений, добавленных позже). |
| `template<typename F> void recorrer(ListaDE<GameObject * > & objetos,F && f)` | По порядку обходит компоненты каждого объекта из `objetos` и вызывает `f` с объектом, компонентом и его классифицированным конкретным типом. |

#### `struct VistasComponentes::Revision`

Ревизия сцены, с которой собирается представление: структурная ревизия реестра (добавления, удаления и смена родителя) и ревизия компонентов зарегистрированных объектов; две ревизии равны, если совпадают обе.

| Функция | Описание |
|---|---|
| `bool operator ==(const Revision & otra) const` | Возвращает `true`, если обе ревизии совпадают и по структурной ревизии, и по ревизии компонентов. |

#### `struct VistasComponentes::Vista`

Представление одного типа: `type_info` запрошенного типа, его фильтр и список пар.

#### `struct VistasComponentes::TipoConcreto`

Уже встречавшийся конкретный тип компонента: его `type_info`, индексы представлений, в которые он входит, и сколько представлений (первых) с ним уже проверено.

## Scenes/Serializacion

Сохранение сцен движка. Сохраняет дерево `GameObject` как текстовый индекс в прямом порядке (`BBDDObjetos.txt` с маркерами `=>` и `<=`) плюс двоичный файл `.db` для каждого объекта, восстанавливает его при загрузке с проверкой и диагностикой и поддерживает JSON-манифест путей к ассетам, который повторно применяется при загрузке и позволяет переписывать или исправлять пути при перемещении файлов.

### [`Scenes/Serializacion/AdaptadorFlujo.h`](../../FunshiEngineGL/src/Scenes/Serializacion/AdaptadorFlujo.h)

#### `struct AdaptadorFlujo::detalle::LimiteLectura`

Конец payload, ограничивающий чтение `leer` из потока: поток, к которому он применяется, и абсолютная позиция конца payload. При нулевом потоке ограничения нет.

#### `class AdaptadorFlujo::LimitePayload`

RAII-страж, который на время своей жизни заставляет `leer` для указанного потока копировать данные только до конца payload компонента (FOB2 v2), а не до конца потока. При уничтожении восстанавливает предыдущее ограничение, поэтому допускает вложенность.

| Функция | Описание |
|---|---|
| `LimitePayload(const std::istream * flujo,std::streampos fin)` | Конструктор: сохраняет активное ограничение и задаёт `fin` как предел чтения из `flujo`; при нулевом `flujo` чтение не ограничивается. |
| `~LimitePayload()` | Деструктор: восстанавливает ограничение, действовавшее при создании. |
| `LimitePayload(const LimitePayload &) = delete` | Копирующий конструктор удалён: `LimitePayload` не копируется. |
| `LimitePayload & operator =(const LimitePayload &) = delete` | Удалённый оператор копирующего присваивания: `LimitePayload` нельзя копировать. |

#### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `inline void escribir(std::ostream * archivo,const funshi::escena::Escritor & out)` | Сбрасывает в выходной поток байты, накопленные в `Escritor`; ничего не делает, если поток равен null или писатель пуст. |
| `inline LimiteLectura & limiteActual()` | Возвращает ограничение чтения, активное в текущем потоке выполнения (переменная `thread_local`). |
| `template<class Decodificar> bool leer(std::istream * archivo,Decodificar && decodificar)` | Считывает данные с текущей позиции до конца потока или, если для этого потока активен `LimitePayload`, только до конца payload; декодирует их через `decodificar(Lector&)` и оставляет курсор сразу после потреблённых данных. Если блок усечён или недопустим, перемещает поток в конец, помечает его `failbit` и возвращает `false`. |

### [`Scenes/Serializacion/ManifiestoAssets.h`](../../FunshiEngineGL/src/Scenes/Serializacion/ManifiestoAssets.h)

#### `class ManifiestoAssets`

Манифест ассетов сцены: дополняет двоичные файлы `.db`, сохраняя в читаемом JSON (`SceneAssets.json`) пути к ассетам каждого объекта относительно корня проекта. Пересоздаётся при каждом сохранении и при загрузке имеет приоритет над путями, прочитанными из `.db`.

| Функция | Описание |
|---|---|
| `static bool guardar(const std::string & rutaArchivo,ListaDE<GameObject * > * objetos)` | Перегенерирует манифест с путями всех объектов списка, которые дают хотя бы один путь, сделанными относительными к корню ассетов и проиндексированными по id; при пустом списке записывает пустой манифест. Возвращает `false`, если файл не удалось записать. |
| `static bool cargar(const std::string & rutaArchivo,ListaDE<GameObject * > * objetos)` | Читает манифест и для каждой записи, id которой присутствует в списке, преобразует её пути в абсолютные и применяет их к объекту только там, где они отличаются. Возвращает `true`, если применён хотя бы один путь; `false`, если объектов нет, манифест не существует или нечитаем. |

### [`Scenes/Serializacion/ManifiestoAssets.cpp`](../../FunshiEngineGL/src/Scenes/Serializacion/ManifiestoAssets.cpp)

#### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `EntradaAssets recogerDeObjeto(GameObject & objeto)` | Строит `EntradaAssets` объекта, обходя его компоненты: меш `Model`, четыре текстуры `Material`, пути `Script`, грани `Skybox`, HTML интерфейса, текстуры `ImagenUI`, профиль и текстуру частиц, а также клип и граф состояний аниматоров. |
| `int aplicarCampo(const std::string & persistida,const std::string & vigente,const std::function<void (const std::string &)> & asignar)` | Назначает через `asignar` сохранённый путь, если он не пуст и отличается от текущего. Возвращает 1, если путь назначен, и 0 в противном случае. |
| `int aplicarEnObjeto(GameObject & objeto,const EntradaAssets & entrada)` | Применяет запись манифеста (уже преобразованную в абсолютные пути) к компонентам объекта, назначая только изменившиеся поля; скрипты сопоставляются по порядку появления. Возвращает количество назначенных путей. |

### [`Scenes/Serializacion/ManifiestoAssetsCore.h`](../../FunshiEngineGL/src/Scenes/Serializacion/ManifiestoAssetsCore.h)

#### `struct EntradaAssets`

Пути к ассетам объекта сцены, хранящиеся в манифесте: меш, четыре текстуры материала (диффузная, зеркальная, нормалей и излучения), скрипты, шесть граней cubemap skybox, HTML интерфейса, текстуры UI, профиль и текстура частиц, а также клип и граф анимации.

| Функция | Описание |
|---|---|
| `EntradaAssets()` | Создаёт запись со всеми пустыми путями. |

#### `class ManifiestoAssetsCore`

Статическое ядро манифеста ассетов без состояния, независимое от `GameObject`: читает и записывает JSON, делает пути `EntradaAssets` относительными и абсолютными и решает, какой путь применить. Используется `ManifiestoAssets` и тестами без интерфейса.

| Функция | Описание |
|---|---|
| `static bool escribirArchivo(const std::string & ruta,const std::map<int,EntradaAssets> & entradas)` | Записывает JSON-манифест с `version`, `formatoEscena` и объектом `assets`, индексированным по id, перезаписывая файл. Возвращает `false`, если файл не удалось открыть или записать. |
| `static bool leerArchivo(const std::string & ruta,std::map<int,EntradaAssets> & entradas)` | Считывает манифест и добавляет в `entradas` каждую запись с числовым id, игнорируя нечисловые ключи. Возвращает `false` без исключения, если файл не существует, в нём нет `assets` или JSON недопустим (в этом случае регистрирует диагностическое предупреждение). |
| `static void relativizarEntrada(EntradaAssets & entrada)` | Преобразует все пути записи в относительные к корню ассетов с помощью `EditorConfig::relativizarRuta`. |
| `static void absolutizarEntrada(EntradaAssets & entrada)` | Преобразует все пути записи в абсолютные с помощью `EditorConfig::absolutizarRuta`; уже абсолютные сохраняются. |
| `static std::string resolverRuta(const std::string & persistida,const std::string & actual)` | Возвращает сохранённый путь, если он не пуст и отличается от текущего; в противном случае возвращает текущий. |
| `static bool entradaVacia(const EntradaAssets & entrada)` | Возвращает `true`, если запись не содержит ни одного непустого пути. |

### [`Scenes/Serializacion/ManifiestoAssetsCore.cpp`](../../FunshiEngineGL/src/Scenes/Serializacion/ManifiestoAssetsCore.cpp)

#### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `std::array<std::string *,6> carasCubemap(EntradaAssets & entrada)` | Возвращает массив изменяемых указателей на шесть граней cubemap записи в порядке +X, -X, +Y, -Y, +Z, -Z. |
| `std::array<const std::string *,6> carasCubemap(const EntradaAssets & entrada)` | Возвращает массив константных указателей на шесть граней cubemap записи в порядке +X, -X, +Y, -Y, +Z, -Z. |
| `nlohmann::json entradaAJson(const EntradaAssets & entrada)` | Преобразует запись в объект JSON: всегда включает список `texturas` и добавляет только непустые поля (сетка, скрипты, грани, интерфейс, текстуры UI, частицы и анимация). |
| `bool jsonAEntrada(const nlohmann::json & objeto,EntradaAssets & entrada)` | Заполняет запись полями правильного типа, присутствующими в объекте JSON; принимает скрипты как список `scripts` или строку `script` и считывает до четырёх текстур. Возвращает `false`, если значение не является объектом. |

### [`Scenes/Serializacion/RutasReescritura.h`](../../FunshiEngineGL/src/Scenes/Serializacion/RutasReescritura.h)

#### `class RutasReescritura`

Статическое обслуживание путей к ассетам объектов сцены: перезаписывает префиксы при перемещении или переименовании файла или папки в обозревателе и восстанавливает ссылки на несуществующие файлы, если их базовое имя встречается под корнем ассетов ровно один раз.

| Функция | Описание |
|---|---|
| `static int reescribirEnEscena(ListaDE<GameObject * > * objetos,const std::string & anterior,const std::string & reemplazo)` | Переписывает во всех объектах списка пути ассетов, находящиеся под `anterior`, заменяя этот префикс на `reemplazo`. Возвращает количество изменённых ссылок или 0, если список или какой-либо префикс пусты. |
| `static int sanarRutasInexistentes(ListaDE<GameObject * > * objetos)` | Исправляет во всех объектах несуществующие пути ассетов, когда их базовое имя встречается под корнем ассетов ровно один раз. Возвращает количество исправленных; ничего не делает, если корень ассетов не задан. |

### [`Scenes/Serializacion/RutasReescritura.cpp`](../../FunshiEngineGL/src/Scenes/Serializacion/RutasReescritura.cpp)

#### `struct (анонимное)::IndiceAssets`

Индекс файлов, существующих под корнем ассетов, сгруппированных по базовому имени, который строится один раз за операцию восстановления и только при наличии хотя бы одного неработающего пути.

#### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `int reescribirPath(const std::string & ruta,const std::string & anterior,const std::string & reemplazo,const std::function<void (const std::string &)> & asignar)` | Заменяет префикс `anterior` на `reemplazo` в пути через `EditorConfig::reemplazarPrefijoRuta` и, если результат меняется, назначает его через `asignar`. Возвращает 1, если путь переписан, и 0 в противном случае. |
| `void construirIndice(IndiceAssets & indice)` | Рекурсивно обходит корень ассетов (пропуская места с отказом в доступе) и регистрирует путь каждого обычного файла под его базовым именем. Помечает индекс как построенный, даже если корня нет или итерация не удалась. |
| `int sanarPath(const std::string & ruta,IndiceAssets & indice,const std::function<void (const std::string &)> & asignar)` | Если путь не существует, ищет его базовое имя в индексе (при необходимости строя его) и, только когда есть ровно одно совпадение, назначает его и сообщает об этом в `stderr`. Возвращает 1, если путь исправлен, и 0, если путь существует, совпадений нет или их несколько. |
| `template<typename Operar> int paraSlotsDe(Component & componente,Operar && operar)` | Применяет `operar(ruta, asignar)` к каждому пути ассета компонента в зависимости от его типа (`Material`, `Model`, `Script`, `AudioSource`, `Musica`, `Skybox`, `InterfaceComponent`, `ImagenUI`, `EmisorParticulas`, `Terreno`, `AnimadorTransform`, `Animador2D`, `AnimadorEsqueletico`) и возвращает сумму изменений. |
| `template<typename Operar> int paraSlotsDeObjeto(GameObject & objeto,Operar && operar)` | Применяет `paraSlotsDe` к каждому компоненту объекта и возвращает сумму изменений. |
| `template<typename Operar> int paraCadaObjeto(ListaDE<GameObject * > * objetos,Operar && operar)` | Применяет `operar` к каждому ненулевому объекту списка сцены и возвращает сумму результатов; 0, если список нулевой или пуст. |
| `int reescribirObjeto(GameObject & objeto,const std::string & anterior,const std::string & reemplazo)` | Переписывает префикс всех путей ассетов объекта, находящихся под `anterior`, и возвращает, сколько из них изменено. |
| `int sanarObjeto(GameObject & objeto,IndiceAssets & indice)` | Пытается исправить все несуществующие пути ассетов объекта с помощью индекса и возвращает, сколько исправлено. |

### [`Scenes/Serializacion/SceneSerializer.h`](../../FunshiEngineGL/src/Scenes/Serializacion/SceneSerializer.h)

#### `struct SnapshotEscena`

Сцена, сохранённая в памяти с теми же байтами, что `SceneSerializer::save` оставляет на диске: `indice` — текст `BBDDObjetos.txt` (строки разделены `\n`), а `objetos` сопоставляет каждому имени `ObjectN<id>.db` двоичный FOB2 этого объекта.

| Функция | Описание |
|---|---|
| `bool valido() const` | Применяет то же правило, что и `GameScene::validarIndiceSnapshot`: индекс не пуст, перечисляет хотя бы один объект, и у каждого перечисленного имени (без маркеров и комментариев) есть непустой двоичный файл. |
| `void clear()` | Очищает индекс и двоичные данные. |

#### `class SceneSerializer`

Сохраняет и загружает дерево сущностей `SceneRegistry`: записывает текстовый индекс в прямом порядке обхода с двоичным файлом `.db` на каждый объект, а при загрузке восстанавливает объекты (корень как `ObjetoEscena`, остальные — с компонентом `Model`, связанным с `AssetManager`) через `EditorController`, публикуя ошибки в `RegistroDiagnosticos`.

| Функция | Описание |
|---|---|
| `void savePreOrder(Position<GameObject * > * root,std::ostream & archive,const std::string & filename,SnapshotEscena * memoria)` | Сохраняет в прямом порядке объект `root` и его потомков: записывает двоичный файл каждого объекта в `filename` (или в `memoria->objetos`, если `memoria` не равен null) и его имя `ObjectN<id>.db` в индекс, заключая потомков между `=>` и `<=`. Если у потомка id 0, перед сохранением резервирует ему свободный id; если двоичный файл объекта не удался, пропускает это поддерево. |
| `void loadPreOrder(std::istream & file,GameObject * parent,const std::string & semiPath,const SnapshotEscena * memoria,bool & cargaCompleta)` | Рекурсивно читает индекс сцены: для каждой допустимой строки `ObjectN<id>.db` создаёт объект, загружает его двоичный файл из `semiPath` (или из `memoria->objetos`, если `memoria` не равен null; отсутствующие двоичные данные дают такую же ошибку, как несуществующий файл), вставляет его как корень или как потомка `parent` и обрабатывает его блок потомков `=>`/`<=`. Недопустимые строки, потомки с id 0 и ошибки загрузки или вставки публикуются как диагностика и устанавливают `cargaCompleta` в `false`. |
| `bool reconstruir(std::istream & indice,const std::string & etiqueta,const std::string & semiPath,const SnapshotEscena * memoria)` | Очищает сцену и восстанавливает её из уже открытого индекса `indice` в режиме пакетной загрузки, гарантируя свойства корня; `etiqueta` называет источник в диагностике. Возвращает `true`, только если загрузка полная; перехватывает исключения и публикует их как диагностику. |
| `SceneSerializer(SceneRegistry * value,EditorController * controller,AssetManager * assetsManager=nullptr,RegistroDiagnosticos * registro=nullptr)` | Создаёт сериализатор со сценой, контроллером редактора и, при необходимости, `AssetManager` и журналом диагностики (все — невладеющие указатели). |
| `void save(const std::string & filename)` | Сохраняет всю сцену: удаляет осиротевшие двоичные файлы, переписывает `<filename>BBDDObjetos.txt` с нуля с заголовком версии и прямым обходом от корня. При пустом дереве оставляет индекс пустым и предупреждает об этом в `stderr`. |
| `bool load(const std::string & pathTxt,const std::string & semiPath)` | Загружает сцену из индекса `pathTxt` (открытого в двоичном режиме) и бинарных файлов `semiPath`: если индекса нет, создаёт его пустым и очищает сцену; если он есть, очищает сцену и восстанавливает её в режиме пакетной загрузки, гарантируя свойства корня. Возвращает `true`, только если загрузка была полной; перехватывает исключения и публикует их как диагностику. |
| `void save(SnapshotEscena & destino)` | Сохраняет сцену в `destino` с теми же байтами, что и `save(filename)` (индекс и по одному двоичному файлу на объект, не затрагивая диск), и с тем же действием на живую сцену: потомок с id 0 получает свободный id перед записью. При пустом дереве оставляет индекс пустым и предупреждает об этом в `stderr`. |
| `bool load(const SnapshotEscena & origen)` | Восстанавливает сцену из `origen` так же, как `load(pathTxt, semiPath)` из файлов, которые записал бы `save(filename)`. Возвращает `true`, только если загрузка полная. |

### [`Scenes/Serializacion/SceneSerializer.cpp`](../../FunshiEngineGL/src/Scenes/Serializacion/SceneSerializer.cpp)

#### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `void recolectarIdsRecursivo(SceneRegistry * scene,Position<GameObject * > * root,std::unordered_set<int> & ids)` | Добавляет в `ids` id объекта `root` и рекурсивно id всех его потомков в дереве сущностей сцены. |
| `void limpiarBinariosHué limpiarBinariosHuérfanos(SceneRegistry * scene,const std::string & filename)` | Функция `limpiarBinariosHuérfanos`: в каталоге двоичных файлов `Scene` удаляет файлы `ObjectN<id>.db`, id которых нет в текущем дереве сцены, всегда сохраняя `ObjectN0.db`, и сообщает о каждом удалении или ошибке в `stderr`. |

### [`Scenes/Serializacion/SceneSerializerCarga.cpp`](../../FunshiEngineGL/src/Scenes/Serializacion/SceneSerializerCarga.cpp)

#### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `bool idDesdeLinea(const std::string & name,int & id)` | Извлекает id из имени по строгому шаблону `ObjectN<entero>.db` (допускается отрицательный знак). Возвращает `false`, если имя не соответствует шаблону, id пуст или не помещается в `int`. |
| `void saltarBloqueHijos(std::istream & file)` | Если следующая строка — `=>`, потребляет весь блок потомков до соответствующего ему `<=`; иначе возвращает поток в предыдущую позицию. |

### [`Scenes/Serializacion/SceneSerializerDetalle.h`](../../FunshiEngineGL/src/Scenes/Serializacion/SceneSerializerDetalle.h)

#### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `void recolectarIdsArbol(Position<GameObject * > * root,std::unordered_set<int> & ids)` | Пустая функция: игнорирует свои параметры и не добавляет ни одного id. |
| `void publicarFalloEscena(RegistroDiagnosticos * diagnosticos,const std::string & codigo,const std::string & mensaje,NivelDiagnostico nivel)` | Регистрирует диагностический сбой модуля `Scenes/SceneSerializer` с заданными кодом, сообщением и уровнем в указанном реестре или в глобальном, если передан `nullptr`. |
| `bool getlineLimpio(std::istream & file,std::string & line)` | Считывает строку с помощью `std::getline` и удаляет завершающий `\r`, если он есть. Возвращает `false`, если чтение не удалось. |

### [`Scenes/Serializacion/SceneSerializerEscena.cpp`](../../FunshiEngineGL/src/Scenes/Serializacion/SceneSerializerEscena.cpp)

#### `struct SceneSerializer::reconstruir::GuardCargaLote`

Локальный RAII-страж `SceneSerializer::reconstruir`, переводящий `SceneRegistry` в режим пакетной загрузки на время восстановления сцены.

| Функция | Описание |
|---|---|
| `explicit GuardCargaLote(SceneRegistry * r)` | Начинает пакетную загрузку в реестре сцены, если он не null. |
| `~GuardCargaLote()` | Завершает пакетную загрузку в реестре сцены, если он не нулевой. |

#### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `void publicarExcepcionEscena(RegistroDiagnosticos * diagnosticos,const std::string & pathTxt,const std::exception & excepcion)` | Регистрирует как диагностическую ошибку модуля `Scenes/SceneSerializer` исключение, возникшее при загрузке сцены `pathTxt`, с ключом `scene-load:<ruta>`, в указанном или глобальном реестре. |
