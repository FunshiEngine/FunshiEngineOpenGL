# Fluxo de Inicialização, Loop Principal, Estados, Entrada e GUI — FunshiEngineOpenGL

[Español](FlujoArranqueYBucle.md) · [English](FlujoArranqueYBucle.en.md) · **Português** · [Русский](FlujoArranqueYBucle.ru.md) · [Deutsch](FlujoArranqueYBucle.de.md) · [日本語](FlujoArranqueYBucle.ja.md)

Documentação técnica passo a passo dos três pontos de entrada da engine, do ciclo por quadro, da máquina de estados, do processamento de entrada, do menu MVP, do barramento de eventos do editor, da localização e do sistema de comandos Undo/Redo.

---

## 1. Sequência de Inicialização e Encerramento do Editor (`main.cpp`)

Localização: `src/main.cpp`, `src/MainDetalle.h`, `src/MainArranque.cpp`, `src/MainGUI.cpp`, `src/MainBucle.cpp`, `src/Ventana.{h,cpp}`, `src/EngineTime.{h,cpp}`.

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
    Note over ARR: 1. CEF ejecutarSubproceso() se FUNSHI_CEF (sai se >= 0)<br/>2. CEF inicializar(), set_terminate(), Hilos::fijarHiloPrincipal()<br/>3. Interpretar --proyecto / --juego / --abrir / *.fnep / JuegoExportado.json<br/>4. redirigirSalidaALog() para logs/FunshiEngineGL_#lt;UTC#gt;.log<br/>5. UbicacionMotor::anotarEsteProceso()
    ARR-->>OS: ArgumentosEditor

    OS->>VEN: auxVentana->initVentana()
    Note over VEN: GLFW init -> GL 4.3 Core 4x MSAA -> fallback 3.3 Core 4x -> 3.3 Core 0x<br/>activeBackend().init() + diagnosticoGPU() + registrarCapacidadesGrafico()

    OS->>GUI: new GUIManager(window)
    Note over GUI: Cria FileManager, MenuGUI, DockSpace, paineis, IconosGUI,<br/>PortapapelesSistema, ReceptorDropGlfw e inscreve EditorEventBus

    OS->>GS: new GameScene(managerOfGUI, activeBackend())
    Note over GS: Cria SceneRegistry, PhysicsEngine, AssetManager, TextureManager,<br/>GestorShaders, SceneRenderer, EditorController, SceneSerializer, AudioEngine

    OS->>INP: new EditorInput(scene, &appStateMachine, &orquestadorDeGUI, estadoInterfaz)
    OS->>CFG: Time::start(), migrarDatosDesdeRutaOriginal(), cargarGeneral(), asegurarEstructuraBase()
    OS->>CFG: ProyectoInicial::resolver() -> GestorDeProyectos
    OS->>MOD: GestorMods::descubrir(Motor) -> CargadorMods::cargar()
    OS->>CFG: prepararProyectoAlArrancar() (se houver projeto CLI/.fnep)
    OS->>INP: registrarCallbacks(window) + aplicarModoCursor(window)
    Note over INP: Precede ImGui_ImplGlfw_InitForOpenGL, que encadeia os seus callbacks sobre os de EditorInput

    OS->>MGUI: configurarGUI(ContextoEditor)
    Note over MGUI: ImGui::CreateContext(), FuentesEditor::cargar(),<br/>inscrever EditorEventBus, DockingEnable, gestor.aplicarImguiIniDelProyectoActual(),<br/>TemaEditor::aplicarEstilo(), ImGui_ImplGlfw/OpenGL3_Init,<br/>loadScene() se houver projeto ativo

    OS->>BUC: ejecutarBucle(ContextoEditor)
    BUC-->>OS: glfwWindowShouldClose == true
    OS->>BUC: cerrarEditor(ContextoEditor)
```

### Passo a passo técnico da inicialização e do encerramento

1. **Ponto de entrada (`main.cpp`)**: no Windows, `WinMain` converte `GetCommandLineW` via `CommandLineToArgvW` e `WideCharToMultiByte(CP_ACP)` antes de delegar a `EjecutarMotor(argc, argv)`.
2. **Pré-inicialização (`MainArranque.cpp::prepararArranque`)**:
   - Sob `FUNSHI_CEF`, executa `WebUIRuntime::ejecutarSubproceso(argc, argv)` antes de abrir janela, logs ou OpenGL; se o retorno for `>= 0`, encerra imediatamente (processo filho do Chromium).
   - Instala `std::set_terminate(registrarExcepcionNoCapturada)` e registra a thread principal (`Hilos::fijarHiloPrincipal()`).
   - Resolve argumentos (`--proyecto`, `--juego`, `--abrir`, `*.fnep`) e `JuegoExportado.json` caso exista ao lado do executável.
   - Redireciona `stdout`/`stderr` mediante `freopen` para o primeiro diretório gravável de `RutasLog::candidatas()`.
3. **Criação de janela e contexto (`Ventana::initVentana`)**:
   - Solicita OpenGL **4.3 Core** (`GLFW_OPENGL_FORWARD_COMPAT`, 4× MSAA). Em caso de falha, tenta novamente **3.3 Core** com 4× MSAA e depois **3.3 Core** sem MSAA.
   - Carrega os ponteiros GL via `Rendering::Backend::activeBackend().init()` (`GLFuncs::init()`) e consulta `CapacidadesGrafico` (`registrarCapacidadesGrafico()`).
   - `Ventana::capturarEstado()` e `Ventana::restaurarEstado(EstadoVentana)` permitem salvar e restaurar resolução, posição, tela cheia, estado maximizado e VSync ao entrar e sair do modo Play no editor.
4. **Encadeamento de callbacks**: `EditorInput::registrarCallbacks(window)` é executado **antes** de `ImGui_ImplGlfw_InitForOpenGL(window, true)`; o ImGui instala seus wrappers acima desses callbacks e encaminha cada evento para `EditorInput`.
5. **Encerramento ordenado (`MainBucle.cpp::cerrarEditor`)**:
   1. `scene->cerrarSimulacionAntesDeGuardar()` e `gestor.guardarProyectoCompleto(false)` (só salva a cena se houver alterações pendentes).
   2. `scene->descargarScripts()` e `ScriptRuntime::apagarScripts()` (cancela e aguarda `TareasScript` e encerra a JVM).
   3. `CargadorMods::descargar(modsCargados)` na ordem inversa à de carregamento.
   4. Drenagem de salvamentos de usuário (`esperarGuardadosUsuarioPendientes()`) e `MotorHilos::apagarCompartido()`.
   5. Destruição na ordem inversa: `delete input` → `delete scene` → `delete managerOfGUI`.
   6. `WebUIRuntime::apagar()`, encerramento dos backends ImGui (`OpenGL3`, `Glfw`, `DestroyContext`), `backend.shutdown()`, `delete auxVentana`, `glfwTerminate()`.

---

## 2. Pontos de Entrada Standalone (`Runtime/`)

Localização: `src/Runtime/NucleoRuntimeJuego.{h,cpp}`, `src/Runtime/main_juego.cpp`, `src/Runtime/Android/MainAndroid.cpp`, `src/Runtime/Android/GestorAssetsAndroid.{h,cpp}`.

```mermaid
flowchart TD
    subgraph DESKTOP ["Runtime Desktop (main_juego.cpp)"]
        D1["WebUIRuntime::ejecutarSubproceso()"]
        D2["Log UTC + Hilos::fijarHiloPrincipal() + setHotReloadHabilitado(false)"]
        D3["ConfigJuegoExportado::leer(JuegoExportado.json)"]
        D4["Ventana (GL 4.3 Core / 3.3 Core) + ImGui (sem Docking, IniFilename=nullptr)"]
        D5["GameScene(nullptr, activeBackend())"]
        D6["CatalogoEscenasJuego::leerExportado() + InputActions.json + Rendimiento.json"]
        D7["ApplicationState::Playing + EditorInput + setModoSoloJuego(true) + registrarCallbacks()"]
        D8["WebUIRuntime::inicializar() (FUNSHI_CEF)"]
        D9["Loop glfwPollEvents -> update -> gameScene -> swap"]
    end

    subgraph ANDROID ["Runtime Android (MainAndroid.cpp)"]
        A0["JNI_OnLoad -> BackendJava::adoptarJvmExterna(vm)"]
        A1["android_main -> FUNSHI_SAVE_DIR = internalDataPath"]
        A2["GestorAssetsAndroid::sincronizarAssetsADisco() via funshi_manifest.txt + funshi_build_id.txt"]
        A3["APP_CMD_INIT_WINDOW -> EGL + OpenGL ES 3.0 + ImGui (#version 300 es)"]
        A4["NucleoRuntimeJuego::iniciar(directorioDatos)"]
        A5["ALooper_pollOnce + procesarEntradaTactil + actualizarMargenesSeguros"]
        A6["NucleoRuntimeJuego::pasoFrame(dt, w, h) + eglSwapBuffers"]
    end

    D1 --> D2 --> D3 --> D4 --> D5 --> D6 --> D7 --> D8 --> D9
    A0 --> A1 --> A2 --> A3 --> A4 --> A5 --> A6
```

- **`NucleoRuntimeJuego`** encapsula o núcleo portável do jogo exportado: carrega `JuegoExportado.json`, `CatalogoEscenasJuego`, `InputActions.json` (com perfil de usuário sobrescrevível) e `Rendimiento.json`; traduz `AccionToque` multitoque (ponteiro 0 para mouse/UI e todos os ponteiros para `TOUCH_POINTER_<id>`) e aplica margens seguras de tela (`fijarMargenesSegurosUI`).

---

## 3. Loop Principal por Quadro (`MainBucle.cpp`)

Localização: `src/MainBucle.cpp::ejecutarBucle`, `src/EngineTime.{h,cpp}`.

```mermaid
flowchart TD
    S1["1. glfwPollEvents() — callbacks Input e Drop"]
    S2["2. puenteControl.alComenzarCuadro() — comandos UDP CLI (ate 64)"]
    S3["3. WebUIRuntime::bombear() — CefDoMessageLoopWork se FUNSHI_CEF"]
    S4["4. Time::limitFPS(60) + deltaTime = Time::getDeltaTime()"]
    S5["5. input->aplicarMovimiento(deltaTime) se espaco == Escena"]
    S6["6. Sincronizar OrquestadorEstadoGUI -> GameScene (start, modoJuego, pausa, reset, cursor)"]
    S7["7. scene->update(deltaTime) — sempre executa para transicoes Play/Stop"]
    S8["8. MotorScript::consumirSolicitudCierreJuego() + CargadorMods::actualizar(dt)"]
    S9["9. FondoEscena::limpiar(backend, fondo) — limpa cor e profundidade"]
    S10["10. ImGui NewFrame (reaplica TemaEditor se EscalaInterfaz::tomarCambio)"]
    S11["11. gestor.procesarCargaIniDiferida() + revisarArchivosExternosProyecto(dt)"]
    S12["12. glfwGetFramebufferSize -> auxVentana->redimension(w, h)"]
    S13["13. Verificar mainMenu->ConsultarCierre() + sincronizar visibilidade do menu"]
    S14["14. gestor.sincronizarProyectoDesdeMenu / eliminar / importar"]
    S15{"15. Menu ativo ou Cena?"}
    S16["mainMenu->Renderizar()"]
    S17["Espaco Escena: DockSpace + TreeFiles + ContentFolder + scene->gameScene() + PanelesMods"]
    S18["Espaco Animaciones / Sprites / Efectos: MenuBar + renderizarPantallaCompleta()"]
    S19["16. sidebarOrbitaGUI->dibujar() + ImGui::Render() + RenderDrawData()"]
    S20["17. puenteControl.alTerminarCuadro(leerVentana) — capturas PNG e step"]
    S21["18. glfwSwapBuffers(window) + Estadisticas::global().cerrarCuadro(ms)"]

    S1 --> S2 --> S3 --> S4 --> S5 --> S6 --> S7 --> S8 --> S9 --> S10 --> S11 --> S12 --> S13 --> S14 --> S15
    S15 -->|"MainMenu"| S16 --> S19
    S15 -->|"Escena"| S17 --> S19
    S15 -->|"Outros espaços"| S18 --> S19
    S19 --> S20 --> S21 --> S1
```

---

## 4. Máquina de Estados e Orquestrador (`States/`)

Localização: `src/States/ApplicationStateMachine.{h,cpp}`, `src/States/OrquestadorEstadoGUI.{h,cpp}`.

```mermaid
stateDiagram-v2
    [*] --> MainMenu : Inicio normal
    [*] --> Editing : --proyecto / *.fnep
    [*] --> Playing : --juego / JuegoExportado.json

    MainMenu --> Editing : iniciarEstudio()
    Editing --> MainMenu : manejarTeclaEscape()

    Editing --> Debugging : manejarTeclaSimulacion(Depuracion / F5)
    Editing --> Playing : manejarTeclaSimulacion(Juego) / iniciarJuego()

    Debugging --> Debugging : F6 (alterna simulacionPausada_) / Reset (solicitudReset_)
    Playing --> Playing : F6 (alterna simulacionPausada_) / Reset (solicitudReset_)

    Debugging --> Editing : manejarTeclaSimulacion(Stop / F7)
    Playing --> Editing : manejarTeclaSimulacion(Stop / F7)

    MainMenu --> Exiting : Fechamento da janela
    Editing --> Exiting : Fechamento da janela
    Debugging --> Exiting : Fechamento da janela
    Playing --> Exiting : Fechamento da janela
    Exiting --> [*]
```

### Regras exatas de `OrquestadorEstadoGUI`

| Método / Consulta | Comportamento |
|---|---|
| `iniciarEstudio()` | Transita `MainMenu -> Editing`; retorna `true` apenas quando houve mudança de estado |
| `manejarTeclaEscape()` | Sem efeito durante `Debugging` ou `Playing` (a tecla `Escape` chega ao jogo); a partir de `Editing`, limpa `solicitudMostrarEditor_` e transita para `MainMenu` |
| `manejarTeclaSimulacion(Depuracion \| Juego)` | Apenas a partir de `Editing`: define `simulacionPausada_ = false`, ativa `solicitudOcultarEditor_ = true` e muda para `Debugging` ou `Playing` |
| `manejarTeclaSimulacion(Pausa)` | Em simulação (`Debugging` ou `Playing`), inverte `simulacionPausada_` sem alterar `ApplicationState` |
| `manejarTeclaSimulacion(Stop)` | Em simulação, limpa a pausa, ativa `solicitudMostrarEditor_ = true` e retorna para `Editing` |
| `manejarTeclaSimulacion(Reset)` / `solicitarReset()` | Em simulação, ativa o sinalizador de consumo único `solicitudReset_` |
| `consumirSolicitud*()` | Consumo único por quadro (`Reset`, `OcultarEditor`, `MostrarEditor`) |
| `menuDebeEstarVisible()` / `escenaDebeCorrer()` | `is(MainMenu)` e sua negação; `enSimulacion()` = `Debugging \|\| Playing`; `dentroDelEditor()` = `Editing \|\| Debugging \|\| Playing` |

---

## 5. Fluxo de Entrada (`Input/`)

Localização: `src/Input/EditorInput.{h,cpp}`, `EditorInputTeclado.cpp`, `EditorInputRaton.cpp`, `IEstadoInterfaz.h`, `EstadoOrbita.h`, `AtajosEditor.h`, `InputScripts.{h,cpp}`, `Acciones/MapaAccionesJuego.h`.

```mermaid
flowchart TD
    GLFW["Callbacks GLFW<br/>(Key / CursorPos / MouseBtn / Scroll)"]
    IMGUI["ImGui_ImplGlfw<br/>(atualiza WantCapture*)"]
    EI["EditorInput"]
    EST["IEstadoInterfaz<br/>(EstadoInterfazImGui)"]
    ISC["InputScripts<br/>(teclas, mouse, gamepad, toque)"]
    MAP["MapaAccionesJuego<br/>(InputActions.json)"]
    ORQ["OrquestadorEstadoGUI"]
    CAM["CameraComponent"]
    CMD["EditorController / GestorComandos"]

    GLFW --> IMGUI --> EI
    EI -->|"sempre encaminha"| ISC
    ISC --> MAP
    EI -->|"consulta captura"| EST
    EI -->|"Escape / F5 / F6 / F7"| ORQ
    EI -->|"aplicarMovimiento(dt) / look / pan / orbit / zoom2D"| CAM
    EI -->|"Ctrl+Z / Ctrl+Y / Ctrl+D / Ctrl+S"| CMD
```

### Regras de despacho passo a passo

1. **Teclado (`EditorInput::onKey`)**:
   - Encaminha **sempre** o evento para `InputScripts::onKey` (atualiza `estadosTeclas_`, `pressEdge` e `releaseEdge`).
   - Se `modoSoloJuego_` estiver ativo, retorna sem processar atalhos do editor.
   - `GuardarProyecto` (`Ctrl+S`): regido por `AtajosEditor::debeGuardar()`, executa `accionGuardar()` **mesmo** quando um campo de texto ImGui tem foco (exceto no modo `Playing`).
   - `Deshacer` (`Ctrl+Z`), `Rehacer` (`Ctrl+Y`), `EliminarSeleccion` (`Ctrl+D`/`Delete`), `SeleccionarAnterior` (`Alt+Up`), `SeleccionarTodo` (`Ctrl+A`): cedem foco a campos de texto ativos (`AtajosEditor::cedeAlCampoDeTexto()`).
   - Teclas de movimento (`CamaraAdelante..Bajar`): apenas atualizam sinalizadores booleanos de estado (`teclaAdelante..teclaAbajo`).
2. **Movimento por quadro (`EditorInput::aplicarMovimiento(dt)`)**:
   - Executado apenas no espaço `Escena`, quando `!modoJuegoActivo()`, `!capturaTeclado()`, `!orbitando` e (`!scene->isEditorActivo() || mouseDerechoParaNavegar`).
   - Em projetos 2D (`DimensionProyecto::DosD`), frente/trás mapeia para `+Y`/`-Y`. Se a magnitude do vetor combinado exceder `1.0f`, ele é normalizado antes de chamar `camara->moverDireccion(dir, dt * sensibilidadMovimiento)`.
3. **Mouse e Gamepad**:
   - **Modo Jogo**: `Ctrl + botão direito` ativa `cursorLiberadoDelJuego_` para liberar um cursor bloqueado por scripts; um clique fora da GUI o devolve ao jogo. `aplicarModoCursor()` consulta `glfwGetGamepadState(GLFW_JOYSTICK_1)` e envia a `InputScripts`.
   - **Botão esquerdo (`ModoViewport::Pan`)**: arrastar desloca a câmera (`camara->desplazarPlanoVista`); soltar abaixo do limiar solicita seleção (`solicitarSeleccionClic`).
   - **Botão direito**: com GUI oculta e `cursorOcultoPorC` em 3D ativa órbita (`camara->orbitAround` com raio em `[3, 50]`); caso contrário ativa navegação livre (`updateYaw`), e um clique curto sem deslocamento (`<= 6 px`) abre o menu de contexto da viewport.
4. **Ações de jogo (`MapaAccionesJuego`)**: avalia `TipoAccionJuego` (`Digital`, `Eje1D`, `Eje2D`) combinando `DispositivoEntrada` (`Teclado`, `MouseBoton`, `MouseEje`, `GamepadBoton`, `GamepadEje`, `TactilVirtual`) persistidos atomicamente em `InputActions.json`.

---

## 6. Arquitetura `MenusGUI` (MVP) e Barramento de Eventos do Editor (`EditorEventBus`)

Localização: `src/GUI/MenusGUI/`, `src/Events/EditorEventBus.{h,cpp}`, `src/GUIManager/GUIManager.{h,cpp}`, `src/MainGUI.cpp`.

- **Pacote `GUI/MenusGUI` (MVP + Fachada)**: `MenuGUI` (fachada) possui `MenuModel`, `StartMenuPresenter` e `MenuView` (ver [DiagramaClases.pt.md §8](DiagramaClases.pt.md)). `MenuModel` não depende de ImGui nem de GLFW e define a visão ativa (`Vista::Principal`, `Opciones`, `ConfigProyecto`, `Ninguna`); `StartMenuPresenter` conecta a engine ao modelo; `MenuView` desenha com ImGui (implementação distribuída em `MenuViewProyectos.cpp`, `MenuViewOpciones.cpp` e `MenuViewImportar.cpp`). Cada mudança de um campo do modelo chega a `MenuGUI` por `MenuModel::OnCampoCambio`, e `MenuGUI::publicarCambio()` a publica em `EditorEventBus`.

```mermaid
flowchart TD
    MG["MenuGUI::publicarCambio()<br/>(a partir de MenuModel::OnCampoCambio)"]
    PUB["Outros publicadores<br/>SceneMenuBarInterface, MenuContextualViewportGUI,<br/>RenombrarElemento, SoltarEnCarpeta,<br/>ContentFolderInterface, Settings*, GameSceneGUI"]
    BUS["EditorEventBus (propriedade de GUIManager)<br/>15 EditorEventType · profundidade máxima 16"]
    MAIN["Inscritos em MainGUI.cpp"]
    GM["Inscritos em GUIManager.cpp"]

    MG -->|"publish(EditorEvent)"| BUS
    PUB -->|"publish(EditorEvent)"| BUS
    BUS --> MAIN
    BUS --> GM
```

### Tabela completa de canais de `EditorEventBus`

| `EditorEventType` | Publicadores | Inscrito e efeito técnico |
|---|---|---|
| `AparienciaCambio` | `MenuGUI` | `MainGUI`: atualiza `scene->setApariencia()`, `TemaEditor::aplicarEstilo()`, `backend.setClearColor()` e `editorConfig.solicitarGuardadoGeneral()` |
| `EscalaInterfazCambio` | `MenuGUI` | `MainGUI`: `EscalaInterfaz::fijarPreferencia()` (reaplicado antes do próximo `ImGui::NewFrame()`) + salvamento geral |
| `IdiomaCambio` | `MenuGUI` | `MainGUI`: `Localizacion::fijarIdiomaActual()` + salvamento geral |
| `SensibilidadCambio` | `MenuGUI` | `MainGUI`: `scene->setSensibilidadCamara()` + salvamento geral |
| `SensibilidadMovimientoCambio` | `MenuGUI` | `MainGUI`: `scene->setSensibilidadMovimientoCamara()` + salvamento geral |
| `VolumenCambio` | `MenuGUI` | `MainGUI`: `audioEngine->setVolumenMaestro()` + salvamento geral |
| `AtajosEditorCambio` | `MenuGUI` | `MainGUI`: `input->setMapaAtajos(editorConfig.resolverAtajosActivos())` + salvamento geral |
| `ReiniciarConfiguracion` | `MenuGUI` | `MainGUI`: `editorConfig.restablecer()` preservando projeto/dimensão/cena, reaplica padrões e salva configuração |
| `VentanaEstadoCambio` | `SceneMenuBarInterface`, `MenuContextualViewportGUI` | `MainGUI`: alterna visibilidade das janelas (`CameraList`, `InputActions`, `Rendimiento`, `Git` ou `GUIManager::setEstadoVentana`) e persiste configuração do projeto |
| `ArchivosReubicados` | `RenombrarElemento`, `soltarEnCarpeta` | `MainGUI`: `gestor.manejarArchivosReubicados()` reescreve referências de assets na cena e salva |
| `CamaraActivaCambio` | `GameSceneGUI` | `GUIManager`: resolve `ObjetoHandle` e seleciona objeto em `EditorController` |
| `AbrirEnEditorTexto` | `ContentFolderInterface` | `GUIManager`: cancela restauração de abas e abre aba em `EditorTextoInterface` |
| `AbrirEnAnimaciones` | `ContentFolderInterface`, `Settings*` | `GUIManager`: carrega arquivo/objeto em `EditorAnimaciones` e muda o espaço ativo para `Animaciones` |
| `AbrirEnEditorSprites` | `ContentFolderInterface` | `GUIManager`: abre imagem em `EditorSprites` e muda o espaço ativo para `Sprites` |
| `VentanaActivaCambio` | Sem publicadores | Sem inscritos |

---

## 7. Painéis do Editor, Espaços de Trabalho, Tema e Localização

Localização: `src/GUIManager/`, `src/GUI/{DockSpaceGUI,ObjetosGUI,EspaciosTrabajo,Tema,Widgets}`, `src/Localizacion/`.

### Estrutura de `GUIManager` e `DockSpaceInterface`
- **DockSpace inicial**: Esquerda superior (`SelectedObjects` + `Escenas`), Esquerda inferior (`BrowseFile`), Direita (`Settings` + `CameraList`), Inferior (`ShowFolder` + `Terminal`), Centro (`SceneView` com `ImGuiDockNodeFlags_PassthruCentralNode`).
- **4 Espaços de trabalho (`EspacioTrabajoEditor`)**: `Escena` (0), `Animaciones` (1, `EditorAnimaciones` grafo de estados), `Sprites` (2, `EditorSprites` sobre `LienzoSprite`), `Efectos` (3, `EditorEfectos` com `VistaPreviaEfecto`). Ao sair de `Escena` e retornar, `DockSpaceInterface` captura e restaura o estado das abas em 2 quadros (`capturarEstadoTabs()` / `aplicarRestauracionTabsSiPendiente()`).
- **Inspetor (`SettingsObjectInterface`)**: mantém `ListaDE<SettingsComponent*>` reconciliada apenas diante de `SceneEventType::ComponentStructureChanged`, `ObjectDeleted` e `SceneCleared`. Cria painéis via `CatalogoComponentes::crearPanel` (42 classes concretas `Settings*`). Para seleção múltipla utiliza `EdicionMultiple::Replicador` para propagar apenas a propriedade editada a todos os objetos selecionados.
- **Tema e escalonamento (`GUI/Tema/` + `GUI/Widgets/`)**: `FuentesEditor::cargar()` mescla `NotoSans-Regular.ttf` + `NotoSansJP-Regular.otf`, além de `NotoSans-Bold.ttf` (`negrita()`) e `NotoSansMono-Regular.ttf` (`monoespaciada()`). `EscalaInterfaz::vigente()` limita o fator a `[0.5, 4.0]`; `Ui::px(n)` escala em relação à fonte de design de `13.0f` px. `Widgets` expõe controles padronizados (`comenzarCaja`/`terminarCaja`, linhas a 38%, vetores X/Y/Z, `Edicion{cambio, empezo, termino}` para agrupar arrastos em um único comando).

### Localização Posicional (`Localizacion/`)

```mermaid
flowchart TD
    INC["Localizacion/Textos.inc<br/>6 blocos x kCantidadTextos entradas (968; 5808 literais)"]
    ENUM["enum class Texto (0..kCantidadTextos-1)<br/>gerado do bloco 0 (es)"]
    TAB["constexpr const char* kTextos[]<br/>(kCantidadIdiomas x kCantidadTextos)<br/>4 static_assert verificam ordem e paridade"]
    ATOM["std::atomic&lt;size_t&gt; gIdiomaActual"]
    API["Localizacion::tr(Texto) / texto(n, t)<br/>índice = n * kCantidadTextos + t (O(1))<br/>retorno ao bloco 0 se o texto estiver vazio"]
    ID["Localizacion::etiqueta(t) / WindowNames::titulo(id)<br/>formato: '&lt;texto&gt;###&lt;idFijo&gt;'"]

    INC --> ENUM
    INC --> TAB
    ATOM --> API
    ENUM --> API
    TAB --> API
    API --> ID
```

- `Localizacion::kCantidadTextos` (`Localizacion.h`) conta as entradas `TEXTO(...)` de um bloco e é a distância entre blocos em `kTextos` (968 entradas por idioma em `Textos.inc`, 5808 literais no total com 6 idiomas).
- Idiomas numerados em ordem estrita: `0` `"es"` (`Español`), `1` `"en"` (`English`), `2` `"pt"` (`Português`), `3` `"ru"` (`Русский`), `4` `"de"` (`Deutsch`), `5` `"ja"` (`日本語`).
- Com o sufixo `###<idFijo>`, o ImGui mantém o mesmo ID interno de janela, modal e controle ao trocar de idioma em tempo real.

---

## 8. Pipeline de Comandos Undo/Redo (`Comandos/`)

Localização: `src/Comandos/`, `src/GUI/ObjetosGUI/CambioPanel.{h,cpp}`.

```mermaid
sequenceDiagram
    participant UI as "GUI / EditorInput / IApiEscena"
    participant GC as "GestorComandos (maxHistorial=50)"
    participant CMD as "IComando concreto"
    participant EC as "EditorController"
    participant REG as "SceneRegistry"

    UI->>GC: ejecutar(unique_ptr#lt;IComando#gt;)
    GC->>CMD: ejecutar()
    CMD->>REG: getObjectByID(idObjeto)
    CMD->>EC: mutação de cena / física / componente
    EC->>REG: aplica mudanca + EventBus::publish()
    GC->>GC: push historialDeshacer (descarta inicio se > 50) + clear historialRehacer

    Note over UI,REG: Desfazer (Ctrl+Z)
    UI->>GC: deshacer()
    GC->>CMD: deshacer()
    CMD->>REG: getObjectByID(idObjeto)
    CMD->>EC: reverte mudança / restaura subárvore ou componente possuído
    GC->>GC: move comando para historialRehacer

    Note over UI,REG: Refazer (Ctrl+Y)
    UI->>GC: rehacer()
    GC->>CMD: ejecutar()
    GC->>GC: move comando de volta para historialDeshacer
```

### Catálogo completo de comandos (`Comandos/`)

| Categoria | Classes concretas (`: public IComando`) | Estratégia de propriedade e reversão |
|---|---|---|
| Composto | `ComandoAgrupado` | Executa subcomandos em ordem direta e desfaz em ordem inversa |
| `Componentes/` | `AgregarComponenteComando`, `QuitarComponenteComando`, `AjustarPropiedadesEscenaComando`, `AjustarRectUIComando`, `AjustarVariableComando` | Extrai/possui `unique_ptr<Component>` quando desfeito/removido; snapshots `antes_`/`despues_` para propriedades e variáveis |
| `Objetos/` | `CrearObjetoComando`, `BorrarObjetoComando`, `DuplicarObjetoComando`, `EstablecerTagComando`, `LimpiarEscenaComando`, `ReparentarComando` | Extrai e possui subárvores inteiras (`vector<unique_ptr<GameObject>>`) via `extraerSubarbol`/`restaurarSubarbol`; `LimpiarEscenaComando` preserva a câmera principal e sua posição entre irmãos |
| `Terreno/` | `CapasTerrenoComando`, `PincelTerrenoComando`, `ResolucionTerrenoComando` | Criados pós-edição com `yaAplicado_ = true`; aplicam `ParcheTerreno` ou `DatosTerrenoAsset` compartilhados |
| `Tilemap/` | `PintarTilesComando` | Lista de `CambioTile` aplicada mediante `PincelTilemap::rehacer`/`deshacer` |
| `Transform/` | `TransformComando` | Snapshot de translação, rotação (ângulo+eixo) e escala |
| Inspetor | `CambioPanel::ComandoFuncion` | Encapsula lambdas `(descripcion, hacer, deshacer)` para controles do Inspetor resolvendo por ID |
| Seleção múltipla | `ComandoReplica` (`Scenes/Editor/EdicionMultiple.cpp`, criado por `EdicionMultiple::Replicador::cerrar()`) | Guarda por objeto, componente e variável o valor original e o final da propriedade replicada; `ejecutar()` escreve os finais e `deshacer()` os originais em ordem inversa, mediante `DefPropiedad::escribir` de `CatalogoPropiedades` e resolvendo cada objeto por ID |

- **Segurança de ponteiros**: nenhum comando guarda ponteiros brutos `GameObject*`; todos resolvem via `SceneRegistry::getObjectByID(id)` em cada `ejecutar()`/`deshacer()`.
- **Reversão de simulação**: ao iniciar Play/Depuração, `GameScene` registra `(cantidadDeshacer(), ultimo())` e ao parar ou reiniciar executa `GestorComandos::descartarHastaMarca(...)` para descartar edições efêmeras da simulação.
