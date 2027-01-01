# Поток запуска, главный цикл, состояния, ввод и GUI — FunshiEngineOpenGL

[Español](FlujoArranqueYBucle.md) · [English](FlujoArranqueYBucle.en.md) · [Português](FlujoArranqueYBucle.pt.md) · **Русский** · [Deutsch](FlujoArranqueYBucle.de.md) · [日本語](FlujoArranqueYBucle.ja.md)

Пошаговая техническая документация трёх точек входа движка, покадрового цикла, конечного автомата состояний, обработки ввода, стартового меню MVP, шины событий редактора, локализации и системы команд Undo/Redo.

---

## 1. Последовательность запуска и завершения редактора (`main.cpp`)

Расположение: `src/main.cpp`, `src/MainDetalle.h`, `src/MainArranque.cpp`, `src/MainGUI.cpp`, `src/MainBucle.cpp`, `src/Ventana.{h,cpp}`, `src/EngineTime.{h,cpp}`.

```mermaid
sequenceDiagram
    participant OS as "OS (main / WinMain)"
    participant ARR as "MainArranque.cpp"
    participant VEN as "Ventana + GLFuncs"
    participant GUI as "GUIManager"
    participant GS as "GameScene"
    participant INP as "EditorInput"
    participant CFG as "EditorConfig + GestorDeProyectos"
    participant MOD as "GestorMods + CargadorMods"
    participant MGUI as "MainGUI.cpp (ImGui)"
    participant BUC as "MainBucle.cpp"

    OS->>ARR: prepararArranque(argc, argv, argumentos)
    Note over ARR: 1. CEF ejecutarSubproceso() при FUNSHI_CEF (выход, если >= 0)<br/>2. CEF inicializar(), set_terminate(), Hilos::fijarHiloPrincipal()<br/>3. Разбор --proyecto / --juego / --abrir / *.fnep / JuegoExportado.json<br/>4. redirigirSalidaALog() в logs/FunshiEngineGL_#lt;UTC#gt;.log<br/>5. UbicacionMotor::anotarEsteProceso()
    ARR-->>OS: ArgumentosEditor

    OS->>VEN: auxVentana->initVentana()
    Note over VEN: GLFW init -> GL 4.3 Core 4x MSAA -> откат к 3.3 Core 4x -> 3.3 Core 0x<br/>activeBackend().init() + diagnosticoGPU() + registrarCapacidadesGrafico()

    OS->>GUI: new GUIManager(window)
    Note over GUI: Создаёт FileManager, MenuGUI, DockSpace, панели, IconosGUI,<br/>PortapapelesSistema, ReceptorDropGlfw и подписывается на EditorEventBus

    OS->>GS: new GameScene(managerOfGUI, activeBackend())
    Note over GS: Создаёт SceneRegistry, PhysicsEngine, AssetManager, TextureManager,<br/>GestorShaders, SceneRenderer, EditorController, SceneSerializer, AudioEngine

    OS->>INP: new EditorInput(scene, &appStateMachine, &orquestadorDeGUI, estadoInterfaz)
    OS->>CFG: Time::start(), migrarDatosDesdeRutaOriginal(), cargarGeneral(), asegurarEstructuraBase()
    OS->>CFG: ProyectoInicial::resolver() -> GestorDeProyectos
    OS->>MOD: GestorMods::descubrir(Motor) -> CargadorMods::cargar()
    OS->>CFG: prepararProyectoAlArrancar() (если задан проект через CLI/.fnep)
    OS->>INP: registrarCallbacks(window) + aplicarModoCursor(window)
    Note over INP: Выполняется до ImGui_ImplGlfw_InitForOpenGL, который выстраивает свои колбэки поверх колбэков EditorInput

    OS->>MGUI: configurarGUI(ContextoEditor)
    Note over MGUI: ImGui::CreateContext(), FuentesEditor::cargar(),<br/>подписка на EditorEventBus, DockingEnable, gestor.aplicarImguiIniDelProyectoActual(),<br/>TemaEditor::aplicarEstilo(), ImGui_ImplGlfw/OpenGL3_Init,<br/>loadScene() при наличии активного проекта

    OS->>BUC: ejecutarBucle(ContextoEditor)
    BUC-->>OS: glfwWindowShouldClose == true
    OS->>BUC: cerrarEditor(ContextoEditor)
```

### Пошаговое техническое описание запуска и завершения

1. **Точка входа (`main.cpp`)**: в Windows функция `WinMain` преобразует `GetCommandLineW` через `CommandLineToArgvW` и `WideCharToMultiByte(CP_ACP)` перед передачей управления в `EjecutarMotor(argc, argv)`.
2. **Предынициализация (`MainArranque.cpp::prepararArranque`)**:
   - При включённом `FUNSHI_CEF` вызывает `WebUIRuntime::ejecutarSubproceso(argc, argv)` до создания окна, логов и OpenGL; если возвращено значение `>= 0`, процесс немедленно завершается (дочерний процесс Chromium).
   - Устанавливает `std::set_terminate(registrarExcepcionNoCapturada)` и фиксирует главный поток (`Hilos::fijarHiloPrincipal()`).
   - Разбирает аргументы командной строки (`--proyecto`, `--juego`, `--abrir`, `*.fnep`) и `JuegoExportado.json`, если файл находится рядом с исполняемым файлом.
   - Перенаправляет `stdout`/`stderr` с помощью `freopen` в первый доступный для записи каталог из `RutasLog::candidatas()`.
3. **Создание окна и контекста (`Ventana::initVentana`)**:
   - Запрашивает OpenGL **4.3 Core** (`GLFW_OPENGL_FORWARD_COMPAT`, 4× MSAA). При неудаче повторяет попытку с **3.3 Core** (4× MSAA), а затем **3.3 Core** без MSAA.
   - Загружает указатели функций GL через `Rendering::Backend::activeBackend().init()` (`GLFuncs::init()`) и запрашивает `CapacidadesGrafico` (`registrarCapacidadesGrafico()`).
   - `Ventana::capturarEstado()` и `Ventana::restaurarEstado(EstadoVentana)` позволяют сохранять и восстанавливать разрешение, позицию, полноэкранный режим, развёрнутое состояние и VSync при входе в режим Play в редакторе и выходе из него.
4. **Цепочка колбэков**: `EditorInput::registrarCallbacks(window)` вызывается **до** `ImGui_ImplGlfw_InitForOpenGL(window, true)`; ImGui устанавливает свои обёртки поверх этих колбэков и перенаправляет каждое событие в `EditorInput`.
5. **Упорядоченное завершение (`MainBucle.cpp::cerrarEditor`)**:
   1. `scene->cerrarSimulacionAntesDeGuardar()` и `gestor.guardarProyectoCompleto(false)` (сцена сохраняется только при наличии несохранённых изменений).
   2. `scene->descargarScripts()` и `ScriptRuntime::apagarScripts()` (отменяет и дожидается завершения `TareasScript`, останавливает JVM).
   3. `CargadorMods::descargar(modsCargados)` в порядке, обратном загрузке.
   4. Ожидание пользовательских сохранений (`esperarGuardadosUsuarioPendientes()`) и `MotorHilos::apagarCompartido()`.
   5. Уничтожение в обратном порядке: `delete input` → `delete scene` → `delete managerOfGUI`.
   6. `WebUIRuntime::apagar()`, завершение бэкендов ImGui (`OpenGL3`, `Glfw`, `DestroyContext`), `backend.shutdown()`, `delete auxVentana`, `glfwTerminate()`.

---

## 2. Автономные точки входа (`Runtime/`)

Расположение: `src/Runtime/NucleoRuntimeJuego.{h,cpp}`, `src/Runtime/main_juego.cpp`, `src/Runtime/Android/MainAndroid.cpp`, `src/Runtime/Android/GestorAssetsAndroid.{h,cpp}`.

```mermaid
flowchart TD
    subgraph DESKTOP ["Desktop Runtime (main_juego.cpp)"]
        D1["WebUIRuntime::ejecutarSubproceso()"]
        D2["Лог UTC + Hilos::fijarHiloPrincipal() + setHotReloadHabilitado(false)"]
        D3["ConfigJuegoExportado::leer(JuegoExportado.json)"]
        D4["Ventana (GL 4.3 Core / 3.3 Core) + ImGui (без Docking, IniFilename=nullptr)"]
        D5["GameScene(nullptr, activeBackend())"]
        D6["CatalogoEscenasJuego::leerExportado() + InputActions.json + Rendimiento.json"]
        D7["ApplicationState::Playing + EditorInput + setModoSoloJuego(true) + registrarCallbacks()"]
        D8["WebUIRuntime::inicializar() (FUNSHI_CEF)"]
        D9["Цикл glfwPollEvents -> update -> gameScene -> swap"]
    end

    subgraph ANDROID ["Android Runtime (MainAndroid.cpp)"]
        A0["JNI_OnLoad -> BackendJava::adoptarJvmExterna(vm)"]
        A1["android_main -> FUNSHI_SAVE_DIR = internalDataPath"]
        A2["GestorAssetsAndroid::sincronizarAssetsADisco() через funshi_manifest.txt + funshi_build_id.txt"]
        A3["APP_CMD_INIT_WINDOW -> EGL + OpenGL ES 3.0 + ImGui (#version 300 es)"]
        A4["NucleoRuntimeJuego::iniciar(directorioDatos)"]
        A5["ALooper_pollOnce + procesarEntradaTactil + actualizarMargenesSeguros"]
        A6["NucleoRuntimeJuego::pasoFrame(dt, w, h) + eglSwapBuffers"]
    end

    D1 --> D2 --> D3 --> D4 --> D5 --> D6 --> D7 --> D8 --> D9
    A0 --> A1 --> A2 --> A3 --> A4 --> A5 --> A6
```

- **`NucleoRuntimeJuego`** инкапсулирует переносимое ядро экспортированной игры: загружает `JuegoExportado.json`, `CatalogoEscenasJuego`, `InputActions.json` (с переопределяемым профилем пользователя) и `Rendimiento.json`; транслирует мультитач-события `AccionToque` (указатель 0 — в мышь/UI, все указатели — в `TOUCH_POINTER_<id>`) и применяет безопасные отступы экрана (`fijarMargenesSegurosUI`).

---

## 3. Покадровый главный цикл (`MainBucle.cpp`)

Расположение: `src/MainBucle.cpp::ejecutarBucle`, `src/EngineTime.{h,cpp}`.

```mermaid
flowchart TD
    S1["1. glfwPollEvents() — колбэки Input и Drop"]
    S2["2. puenteControl.alComenzarCuadro() — UDP-команды CLI (до 64)"]
    S3["3. WebUIRuntime::bombear() — CefDoMessageLoopWork при FUNSHI_CEF"]
    S4["4. Time::limitFPS(60) + deltaTime = Time::getDeltaTime()"]
    S5["5. input->aplicarMovimiento(deltaTime), если рабочее пространство == Escena"]
    S6["6. Синхронизация OrquestadorEstadoGUI -> GameScene (start, modoJuego, pausa, reset, курсор)"]
    S7["7. scene->update(deltaTime) — выполняется всегда для фронтов Play/Stop"]
    S8["8. MotorScript::consumirSolicitudCierreJuego() + CargadorMods::actualizar(dt)"]
    S9["9. FondoEscena::limpiar(backend, fondo) — очистка цвета и глубины"]
    S10["10. ImGui NewFrame (повторно применяет TemaEditor при EscalaInterfaz::tomarCambio)"]
    S11["11. gestor.procesarCargaIniDiferida() + revisarArchivosExternosProyecto(dt)"]
    S12["12. glfwGetFramebufferSize -> auxVentana->redimension(w, h)"]
    S13["13. Проверка mainMenu->ConsultarCierre() + синхронизация видимости меню"]
    S14["14. gestor.sincronizarProyectoDesdeMenu / eliminar / importar"]
    S15{"15. Активно меню или сцена?"}
    S16["mainMenu->Renderizar()"]
    S17["Пространство Escena: DockSpace + TreeFiles + ContentFolder + scene->gameScene() + PanelesMods"]
    S18["Пространство Animaciones / Sprites / Efectos: MenuBar + renderizarPantallaCompleta()"]
    S19["16. sidebarOrbitaGUI->dibujar() + ImGui::Render() + RenderDrawData()"]
    S20["17. puenteControl.alTerminarCuadro(leerVentana) — скриншоты PNG и step"]
    S21["18. glfwSwapBuffers(window) + Estadisticas::global().cerrarCuadro(ms)"]

    S1 --> S2 --> S3 --> S4 --> S5 --> S6 --> S7 --> S8 --> S9 --> S10 --> S11 --> S12 --> S13 --> S14 --> S15
    S15 -->|"MainMenu"| S16 --> S19
    S15 -->|"Escena"| S17 --> S19
    S15 -->|"Другие пространства"| S18 --> S19
    S19 --> S20 --> S21 --> S1
```

---

## 4. Конечный автомат состояний и оркестратор (`States/`)

Расположение: `src/States/ApplicationStateMachine.{h,cpp}`, `src/States/OrquestadorEstadoGUI.{h,cpp}`.

```mermaid
stateDiagram-v2
    [*] --> MainMenu : Обычный запуск
    [*] --> Editing : --proyecto / *.fnep
    [*] --> Playing : --juego / JuegoExportado.json

    MainMenu --> Editing : iniciarEstudio()
    Editing --> MainMenu : manejarTeclaEscape()

    Editing --> Debugging : manejarTeclaSimulacion(Depuracion / F5)
    Editing --> Playing : manejarTeclaSimulacion(Juego) / iniciarJuego()

    Debugging --> Debugging : F6 (переключает simulacionPausada_) / Reset (solicitudReset_)
    Playing --> Playing : F6 (переключает simulacionPausada_) / Reset (solicitudReset_)

    Debugging --> Editing : manejarTeclaSimulacion(Stop / F7)
    Playing --> Editing : manejarTeclaSimulacion(Stop / F7)

    MainMenu --> Exiting : Закрытие окна
    Editing --> Exiting : Закрытие окна
    Debugging --> Exiting : Закрытие окна
    Playing --> Exiting : Закрытие окна
    Exiting --> [*]
```

### Точные правила работы `OrquestadorEstadoGUI`

| Метод / Запрос | Поведение |
|---|---|
| `iniciarEstudio()` | Переводит `MainMenu -> Editing`; возвращает `true` только при фактической смене состояния |
| `manejarTeclaEscape()` | Не действует в `Debugging` и `Playing` (клавиша `Escape` передаётся в игру); из `Editing` сбрасывает `solicitudMostrarEditor_` и переводит в `MainMenu` |
| `manejarTeclaSimulacion(Depuracion \| Juego)` | Только из `Editing`: устанавливает `simulacionPausada_ = false`, выставляет `solicitudOcultarEditor_ = true` и переводит в `Debugging` или `Playing` |
| `manejarTeclaSimulacion(Pausa)` | Во время симуляции (`Debugging` или `Playing`) инвертирует `simulacionPausada_` без изменения `ApplicationState` |
| `manejarTeclaSimulacion(Stop)` | Во время симуляции снимает паузу, выставляет `solicitudMostrarEditor_ = true` и возвращает в `Editing` |
| `manejarTeclaSimulacion(Reset)` / `solicitarReset()` | Во время симуляции выставляет одноразовый флаг `solicitudReset_` |
| `consumirSolicitud*()` | Однократное считывание за кадр (`Reset`, `OcultarEditor`, `MostrarEditor`) |
| `menuDebeEstarVisible()` / `escenaDebeCorrer()` | `is(MainMenu)` и его отрицание; `enSimulacion()` = `Debugging \|\| Playing`; `dentroDelEditor()` = `Editing \|\| Debugging \|\| Playing` |

---

## 5. Поток ввода (`Input/`)

Расположение: `src/Input/EditorInput.{h,cpp}`, `EditorInputTeclado.cpp`, `EditorInputRaton.cpp`, `IEstadoInterfaz.h`, `EstadoOrbita.h`, `AtajosEditor.h`, `InputScripts.{h,cpp}`, `Acciones/MapaAccionesJuego.h`.

```mermaid
flowchart TD
    GLFW["Колбэки GLFW<br/>(Key / CursorPos / MouseBtn / Scroll)"]
    IMGUI["ImGui_ImplGlfw<br/>(обновляет WantCapture*)"]
    EI["EditorInput"]
    EST["IEstadoInterfaz<br/>(EstadoInterfazImGui)"]
    ISC["InputScripts<br/>(клавиши, мышь, геймпад, касания)"]
    MAP["MapaAccionesJuego<br/>(InputActions.json)"]
    ORQ["OrquestadorEstadoGUI"]
    CAM["CameraComponent"]
    CMD["EditorController / GestorComandos"]

    GLFW --> IMGUI --> EI
    EI -->|"всегда пересылает"| ISC
    ISC --> MAP
    EI -->|"проверяет захват"| EST
    EI -->|"Escape / F5 / F6 / F7"| ORQ
    EI -->|"aplicarMovimiento(dt) / look / pan / orbit / zoom2D"| CAM
    EI -->|"Ctrl+Z / Ctrl+Y / Ctrl+D / Ctrl+S"| CMD
```

### Пошаговые правила диспетчеризации

1. **Клавиатура (`EditorInput::onKey`)**:
   - **Всегда** пересылает событие в `InputScripts::onKey` (обновляет `estadosTeclas_`, `pressEdge` и `releaseEdge`).
   - Если активен `modoSoloJuego_`, возвращается без обработки горячих клавиш редактора.
   - `GuardarProyecto` (`Ctrl+S`): управляется через `AtajosEditor::debeGuardar()`, вызывает `accionGuardar()` **даже** когда в фокусе текстовое поле ImGui (кроме режима `Playing`).
   - `Deshacer` (`Ctrl+Z`), `Rehacer` (`Ctrl+Y`), `EliminarSeleccion` (`Ctrl+D`/`Delete`), `SeleccionarAnterior` (`Alt+Up`), `SeleccionarTodo` (`Ctrl+A`): уступают активным текстовым полям (`AtajosEditor::cedeAlCampoDeTexto()`).
   - Клавиши движения (`CamaraAdelante..Bajar`): лишь обновляют булевы флаги состояния (`teclaAdelante..teclaAbajo`).
2. **Покадровое перемещение (`EditorInput::aplicarMovimiento(dt)`)**:
   - Выполняется только в пространстве `Escena`, когда `!modoJuegoActivo()`, `!capturaTeclado()`, `!orbitando` и (`!scene->isEditorActivo() || mouseDerechoParaNavegar`).
   - В 2D-проектах (`DimensionProyecto::DosD`) движение вперёд/назад отображается на `+Y`/`-Y`. Если длина результирующего вектора превышает `1.0f`, он нормализуется перед вызовом `camara->moverDireccion(dir, dt * sensibilidadMovimiento)`.
3. **Мышь и геймпад**:
   - **Игровой режим**: `Ctrl + правый клик` активирует `cursorLiberadoDelJuego_`, освобождая курсор, заблокированный скриптами; клик вне GUI возвращает его игре. `aplicarModoCursor()` опрашивает `glfwGetGamepadState(GLFW_JOYSTICK_1)` и передаёт состояние в `InputScripts`.
   - **Левая кнопка (`ModoViewport::Pan`)**: перетаскивание смещает камеру (`camara->desplazarPlanoVista`); отпускание ниже порога перемещения инициирует выбор объекта (`solicitarSeleccionClic`).
   - **Правая кнопка**: при скрытом GUI и `cursorOcultoPorC` в 3D включает орбитальное вращение (`camara->orbitAround` с радиусом в `[3, 50]`); иначе включает свободную навигацию (`updateYaw`), а короткий клик без смещения (`<= 6 px`) открывает контекстное меню вьюпорта.
4. **Игровые действия (`MapaAccionesJuego`)**: вычисляет `TipoAccionJuego` (`Digital`, `Eje1D`, `Eje2D`), объединяя `DispositivoEntrada` (`Teclado`, `MouseBoton`, `MouseEje`, `GamepadBoton`, `GamepadEje`, `TactilVirtual`), атомарно сохраняемые в `InputActions.json`.

---

## 6. Архитектура `MenusGUI` (MVP) и шина событий редактора (`EditorEventBus`)

Расположение: `src/GUI/MenusGUI/`, `src/Events/EditorEventBus.{h,cpp}`, `src/GUIManager/GUIManager.{h,cpp}`, `src/MainGUI.cpp`.

- **Пакет `GUI/MenusGUI` (MVP + Фасад)**: `MenuGUI` (фасад) владеет `MenuModel`, `StartMenuPresenter` и `MenuView` (см. [DiagramaClases.ru.md §8](DiagramaClases.ru.md)). `MenuModel` не зависит ни от ImGui, ни от GLFW и задаёт активное представление (`Vista::Principal`, `Opciones`, `ConfigProyecto`, `Ninguna`); `StartMenuPresenter` связывает движок с моделью; `MenuView` отрисовывает через ImGui (реализация распределена по `MenuViewProyectos.cpp`, `MenuViewOpciones.cpp` и `MenuViewImportar.cpp`). Каждое изменение поля модели поступает в `MenuGUI` через `MenuModel::OnCampoCambio`, и `MenuGUI::publicarCambio()` публикует его в `EditorEventBus`.

```mermaid
flowchart TD
    MG["MenuGUI::publicarCambio()<br/>(из MenuModel::OnCampoCambio)"]
    PUB["Прочие издатели<br/>SceneMenuBarInterface, MenuContextualViewportGUI,<br/>RenombrarElemento, SoltarEnCarpeta,<br/>ContentFolderInterface, Settings*, GameSceneGUI"]
    BUS["EditorEventBus (принадлежит GUIManager)<br/>15 EditorEventType · макс. глубина 16"]
    MAIN["Подписчики в MainGUI.cpp"]
    GM["Подписчики в GUIManager.cpp"]

    MG -->|"publish(EditorEvent)"| BUS
    PUB -->|"publish(EditorEvent)"| BUS
    BUS --> MAIN
    BUS --> GM
```

### Полная таблица каналов `EditorEventBus`

| `EditorEventType` | Издатели | Подписчик и технический эффект |
|---|---|---|
| `AparienciaCambio` | `MenuGUI` | `MainGUI`: обновляет `scene->setApariencia()`, `TemaEditor::aplicarEstilo()`, `backend.setClearColor()` и `editorConfig.solicitarGuardadoGeneral()` |
| `EscalaInterfazCambio` | `MenuGUI` | `MainGUI`: `EscalaInterfaz::fijarPreferencia()` (повторно применяется перед следующим `ImGui::NewFrame()`) + сохранение общей конфигурации |
| `IdiomaCambio` | `MenuGUI` | `MainGUI`: `Localizacion::fijarIdiomaActual()` + сохранение общей конфигурации |
| `SensibilidadCambio` | `MenuGUI` | `MainGUI`: `scene->setSensibilidadCamara()` + сохранение общей конфигурации |
| `SensibilidadMovimientoCambio` | `MenuGUI` | `MainGUI`: `scene->setSensibilidadMovimientoCamara()` + сохранение общей конфигурации |
| `VolumenCambio` | `MenuGUI` | `MainGUI`: `audioEngine->setVolumenMaestro()` + сохранение общей конфигурации |
| `AtajosEditorCambio` | `MenuGUI` | `MainGUI`: `input->setMapaAtajos(editorConfig.resolverAtajosActivos())` + сохранение общей конфигурации |
| `ReiniciarConfiguracion` | `MenuGUI` | `MainGUI`: `editorConfig.restablecer()` с сохранением проекта/размерности/сцены, повторно применяет значения по умолчанию и сохраняет конфигурацию |
| `VentanaEstadoCambio` | `SceneMenuBarInterface`, `MenuContextualViewportGUI` | `MainGUI`: переключает видимость окон (`CameraList`, `InputActions`, `Rendimiento`, `Git` или `GUIManager::setEstadoVentana`) и сохраняет конфигурацию проекта |
| `ArchivosReubicados` | `RenombrarElemento`, `soltarEnCarpeta` | `MainGUI`: `gestor.manejarArchivosReubicados()` переписывает ссылки на ассеты в сцене и сохраняет её |
| `CamaraActivaCambio` | `GameSceneGUI` | `GUIManager`: разрешает `ObjetoHandle` и выделяет объект в `EditorController` |
| `AbrirEnEditorTexto` | `ContentFolderInterface` | `GUIManager`: отменяет восстановление вкладок и открывает вкладку в `EditorTextoInterface` |
| `AbrirEnAnimaciones` | `ContentFolderInterface`, `Settings*` | `GUIManager`: загружает файл/объект в `EditorAnimaciones` и переключает активное пространство на `Animaciones` |
| `AbrirEnEditorSprites` | `ContentFolderInterface` | `GUIManager`: открывает изображение в `EditorSprites` и переключает активное пространство на `Sprites` |
| `VentanaActivaCambio` | Нет издателей | Нет подписчиков |

---

## 7. Панели редактора, рабочие пространства, тема и локализация

Расположение: `src/GUIManager/`, `src/GUI/{DockSpaceGUI,ObjetosGUI,EspaciosTrabajo,Tema,Widgets}`, `src/Localizacion/`.

### Структура `GUIManager` и `DockSpaceInterface`
- **Начальный DockSpace**: слева сверху (`SelectedObjects` + `Escenas`), слева снизу (`BrowseFile`), справа (`Settings` + `CameraList`), снизу (`ShowFolder` + `Terminal`), в центре (`SceneView` с флагом `ImGuiDockNodeFlags_PassthruCentralNode`).
- **4 рабочих пространства (`EspacioTrabajoEditor`)**: `Escena` (0), `Animaciones` (1, `EditorAnimaciones` — граф состояний), `Sprites` (2, `EditorSprites` поверх `LienzoSprite`), `Efectos` (3, `EditorEfectos` с `VistaPreviaEfecto`). При уходе из `Escena` и возврате `DockSpaceInterface` сохраняет и восстанавливает состояние вкладок за 2 кадра (`capturarEstadoTabs()` / `aplicarRestauracionTabsSiPendiente()`).
- **Инспектор (`SettingsObjectInterface`)**: поддерживает `ListaDE<SettingsComponent*>`, синхронизируемый только по событиям `SceneEventType::ComponentStructureChanged`, `ObjectDeleted` и `SceneCleared`. Создаёт панели через `CatalogoComponentes::crearPanel` (42 конкретных класса `Settings*`). Для множественного выделения использует `EdicionMultiple::Replicador`, чтобы распространять на все выделенные объекты исключительно изменённое свойство.
- **Тема и масштабирование (`GUI/Tema/` + `GUI/Widgets/`)**: `FuentesEditor::cargar()` объединяет `NotoSans-Regular.ttf` + `NotoSansJP-Regular.otf`, а также `NotoSans-Bold.ttf` (`negrita()`) и `NotoSansMono-Regular.ttf` (`monoespaciada()`). `EscalaInterfaz::vigente()` ограничивает коэффициент диапазоном `[0.5, 4.0]`; `Ui::px(n)` масштабирует значения относительно базового шрифта `13.0f` px. `Widgets` предоставляет унифицированные элементы (`comenzarCaja`/`terminarCaja`, строки с разбиением 38%, векторы X/Y/Z, `Edicion{cambio, empezo, termino}` для группировки перетаскиваний в одну команду).

### Позиционная локализация (`Localizacion/`)

```mermaid
flowchart TD
    INC["Localizacion/Textos.inc<br/>6 блоков x kCantidadTextos записей (968; 5808 литерала)"]
    ENUM["enum class Texto (0..kCantidadTextos-1)<br/>генерируется из блока 0 (es)"]
    TAB["constexpr const char* kTextos[]<br/>(kCantidadIdiomas x kCantidadTextos)<br/>4 static_assert проверяют порядок и паритет"]
    ATOM["std::atomic&lt;size_t&gt; gIdiomaActual"]
    API["Localizacion::tr(Texto) / texto(n, t)<br/>индекс = n * kCantidadTextos + t (O(1))<br/>откат к блоку 0, если строка пуста"]
    ID["Localizacion::etiqueta(t) / WindowNames::titulo(id)<br/>формат: '&lt;текст&gt;###&lt;idFijo&gt;'"]

    INC --> ENUM
    INC --> TAB
    ATOM --> API
    ENUM --> API
    TAB --> API
    API --> ID
```

- `Localizacion::kCantidadTextos` (`Localizacion.h`) — число записей `TEXTO(...)` в одном блоке и расстояние между блоками в `kTextos` (968 записей на язык в `Textos.inc`, всего 5808 литерала для 6 языков).
- Языки пронумерованы в строгом порядке: `0` `"es"` (`Español`), `1` `"en"` (`English`), `2` `"pt"` (`Português`), `3` `"ru"` (`Русский`), `4` `"de"` (`Deutsch`), `5` `"ja"` (`日本語`).
- Благодаря суффиксу `###<idFijo>` ImGui сохраняет неизменный внутренний ID окон, модальных диалогов и элементов при смене языка на лету.

---

## 8. Конвейер команд Undo/Redo (`Comandos/`)

Расположение: `src/Comandos/`, `src/GUI/ObjetosGUI/CambioPanel.{h,cpp}`.

```mermaid
sequenceDiagram
    participant UI as "GUI / EditorInput / IApiEscena"
    participant GC as "GestorComandos (maxHistorial=50)"
    participant CMD as "Конкретный IComando"
    participant EC as "EditorController"
    participant REG as "SceneRegistry"

    UI->>GC: ejecutar(unique_ptr#lt;IComando#gt;)
    GC->>CMD: ejecutar()
    CMD->>REG: getObjectByID(idObjeto)
    CMD->>EC: изменение сцены / физики / компонента
    EC->>REG: применяет изменение + EventBus::publish()
    GC->>GC: push в historialDeshacer (отбрасывает начало при > 50) + очистка historialRehacer

    Note over UI,REG: Отмена (Ctrl+Z)
    UI->>GC: deshacer()
    GC->>CMD: deshacer()
    CMD->>REG: getObjectByID(idObjeto)
    CMD->>EC: откатывает изменение / восстанавливает сохранённое поддерево или компонент
    GC->>GC: перемещает команду в historialRehacer

    Note over UI,REG: Повтор (Ctrl+Y)
    UI->>GC: rehacer()
    GC->>CMD: ejecutar()
    GC->>GC: возвращает команду в historialDeshacer
```

### Полный каталог команд (`Comandos/`)

| Категория | Конкретные классы (`: public IComando`) | Стратегия владения и отката |
|---|---|---|
| Составная | `ComandoAgrupado` | Выполняет подкоманды в прямом порядке и отменяет в обратном |
| `Componentes/` | `AgregarComponenteComando`, `QuitarComponenteComando`, `AjustarPropiedadesEscenaComando`, `AjustarRectUIComando`, `AjustarVariableComando` | Извлекает и владеет `unique_ptr<Component>` в отменённом/удалённом состоянии; снимки `antes_`/`despues_` для свойств и переменных |
| `Objetos/` | `CrearObjetoComando`, `BorrarObjetoComando`, `DuplicarObjetoComando`, `EstablecerTagComando`, `LimpiarEscenaComando`, `ReparentarComando` | Извлекает и хранит целые поддеревья (`vector<unique_ptr<GameObject>>`) через `extraerSubarbol`/`restaurarSubarbol`; `LimpiarEscenaComando` сохраняет главную камеру и её позицию среди соседей |
| `Terreno/` | `CapasTerrenoComando`, `PincelTerrenoComando`, `ResolucionTerrenoComando` | Создаются после редактирования с флагом `yaAplicado_ = true`; применяют общие `ParcheTerreno` или `DatosTerrenoAsset` |
| `Tilemap/` | `PintarTilesComando` | Список `CambioTile`, применяемый через `PincelTilemap::rehacer`/`deshacer` |
| `Transform/` | `TransformComando` | Снимок позиции, вращения (угол+ось) и масштаба |
| Инспектор | `CambioPanel::ComandoFuncion` | Оборачивает лямбды `(descripcion, hacer, deshacer)` для элементов Инспектора с разрешением объекта по ID |
| Множественное выделение | `ComandoReplica` (`Scenes/Editor/EdicionMultiple.cpp`, создаётся `EdicionMultiple::Replicador::cerrar()`) | Хранит для каждого объекта, компонента и переменной исходное и итоговое значение реплицируемого свойства; `ejecutar()` записывает итоговые значения, а `deshacer()` — исходные в обратном порядке, через `DefPropiedad::escribir` из `CatalogoPropiedades`, разрешая каждый объект по ID |

- **Безопасность указателей**: ни одна команда не хранит сырые указатели `GameObject*`; все разрешают объект через `SceneRegistry::getObjectByID(id)` при каждом вызове `ejecutar()`/`deshacer()`.
- **Откат симуляции**: при запуске Play/Debugging `GameScene` запоминает `(cantidadDeshacer(), ultimo())`, а при остановке или сбросе вызывает `GestorComandos::descartarHastaMarca(...)`, отбрасывая временные правки симуляции.
