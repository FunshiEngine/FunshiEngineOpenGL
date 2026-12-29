# Persistência, Ferramentas, Controle, Inspeção e Exportação — FunshiEngineOpenGL

[Español](PersistenciaHerramientasYExportacion.md) · [English](PersistenciaHerramientasYExportacion.en.md) · **Português** · [Русский](PersistenciaHerramientasYExportacion.ru.md) · [Deutsch](PersistenciaHerramientasYExportacion.de.md) · [日本語](PersistenciaHerramientasYExportacion.ja.md)

Documentação técnica passo a passo do gerenciamento de assets, sistema de arquivos e processos, configuração e projetos, integração Git, canal UDP de controle do editor, API headless de inspeção, terminal PTY, pipeline de exportação Desktop/Android, gerenciador de toolchains e diagnósticos.

---

## 1. Gerenciamento de Assets (`Assets/`)

Localização: `src/Assets/{AssetPath.h,AssetException.h}`, `Assets/Mallas/`, `Assets/Imagenes/`, `Assets/Tiles/`, `Assets/Tipos/`.

```mermaid
graph LR
    PATH["AssetPath::normalize()<br/>unifica / preservando UNC e C:/"]
    AM["AssetManager (Flyweight)<br/>meshes_ + cache negativo fallos_"]
    ASS["AssimpMeshLoader (IMeshLoader)<br/>Triangulate | JoinIdentical | GenSmoothNormals<br/>CalcTangentSpace | LimitBoneWeights (100 ossos, 4 pesos)<br/>PreTransformVertices se sem ossos · aviso faces invertidas >50%"]
    TM["TextureManager (Flyweight)<br/>textures_ + version_ monotonica"]
    STB["StbImageLoader (ITextureLoader)<br/>stbi_load RGBA + voltearVertical thread-safe<br/>dimensiones() via stbi_info sem decodificar"]
    SPR["LienzoSprite (editor pixel art)<br/>max 2048px · 50 undo · PNG via miniz"]
    TIL["Tileset (JSON Tiled)<br/>IDs base 1 · uvDeTile com half-texel inset · colisoes"]
    TIP["TiposArchivo::clasificar()<br/>inspeciona extensao e JSON (<=4MB) -> 15 TipoArchivo"]

    PATH --> AM --> ASS
    PATH --> TM --> STB
```

---

## 2. Sistema de Arquivos, Watchers, Drop, Área de Transferência e Processos (`FileManager/`, `GestorDeArchivos/`)

Localização: `src/FileManager/`, `src/GestorDeArchivos/`.

```mermaid
graph TD
    FM["FileManager (Fachada)"] --> GA["GestorDeArchivos<br/>ArbolEnlazado~File*~ (File / Carpeta)<br/>CRUD + mover() anti-sobrescrita e anti-ciclo"]
    FM --> FSW["FileSystemWatcher<br/>Linux: inotify_init1(NONBLOCK|CLOEXEC) recursivo<br/>Outros SOs: polling mtime a cada 3000 ms"]
    FM --> SEL["FileSelection (estado compartilhado entre Tree e Grid)"]
    FM --> DROP["IServicioDrop -> ReceptorDropGlfw<br/>fila mutex preenchida no callback GLFW, drenada no quadro GUI"]
    FM --> CLIP["IServicioPortapapeles -> PortapapelesSistema<br/>PortapapelesParsers: text/uri-list (Linux) e CF_HDROP UTF-16->UTF-8 (Windows)"]
    PROC["Proceso::ejecutar / ejecutarConBloque (sem shell)<br/>Windows: CreateProcessW (CREATE_NO_WINDOW + bloco UTF-16)<br/>POSIX: argv/envp pre-fork + dup2 + execvp + waitpid"]
    BIN["Binario (wrapper nao copiavel de ofstream/ifstream binarios)"]
```

---

## 3. Configuração, Ciclo de Vida de Projetos e Git (`Configuracion/`, `Proyectos/`, `ControlVersiones/`)

Localização: `src/Configuracion/`, `src/Proyectos/`, `src/ControlVersiones/`.

### 3.1 Resolução da Raiz de Dados (`ProjectPaths::directorioBase()`) e Persistência Atômica (`ConfigPersistence`)

```mermaid
flowchart TD
    P1{"1. FUNSHI_DATA_DIR / FUNSHI_PROJECTS_DATA_DIR?"}
    P2{"2. FUNSHI_HOME definido?"}
    P3{"3. Existe .funshi-portable ao lado do executavel<br/>e passa no teste de escrita (.funshi_prueba_escritura)?"}
    P4["4. &lt;directorioFunshiHome()&gt;/FunshiEngine-DATA<br/>(Win: %LOCALAPPDATA%/FunshiEngine · Linux: $XDG_DATA_HOME ou ~/.local/share/FunshiEngine)"]
    P5["5. Fallback: &lt;exeDir&gt;/FunshiEngine-DATA ou dados de usuario legados"]

    P1 -->|Sim| USE1["Usar variavel"]
    P1 -->|Nao| P2
    P2 -->|Sim| USE2["FUNSHI_HOME/FunshiEngine-DATA"]
    P2 -->|Nao| P3
    P3 -->|Sim| USE3["&lt;exeDir&gt;/FunshiEngine-DATA"]
    P3 -->|Nao| P4 --> P5
```

- **Escrita atômica (`ConfigPersistence::escribirJson`)**: grava JSON formatado em `<ruta>.tmp.<pid>.<seq>`, executa `flush()`, verifica `out.good()` e substitui mediante `std::filesystem::rename` (preservando chaves desconhecidas).
- **Mesclagem 3-vias (`guardarProyectoFusionado` / `EditorConfig::recargarProyectoExterno`)**: compara o estado local em memória contra o snapshot `baseProyectoDisco_` e contra o arquivo em disco, campo por campo e chave por chave em mapas (`escenas`, `estadoVentanas`, `mods`), preservando edições externas (ex.: CLI) que o editor não modificou.
- **Salvamento diferido (`EditorConfig`)**: `solicitarGuardadoGeneral()` acumula alterações em tempo real e `volcarGuardadoGeneral()` grava no máximo uma vez a cada `250 ms`.
- **Desempenho (`ConfigRendimiento`)**: `Memory/Rendimiento.json` (`kVersion = 1`) com perfis (`Bajo`, `Medio`, `Alto`, `Personalizado`) e blocos `Dibujado`, `Calidad`, `Sombras` e `Fisica` (incluindo matriz de 32 camadas `noChocan`).

### 3.2 Ciclo de Vida de Projeto (`GestorDeProyectos`) e Controle de Versões (`ControlVersiones/`)

```mermaid
sequenceDiagram
    participant MENU as "MenuGUI / Inicialização"
    participant GP as "GestorDeProyectos"
    participant CFG as "EditorConfig + ProjectManager"
    participant LAY as "LayoutInterfazProyecto"
    participant VIG as "VigilanteArchivosMemory"
    participant GS as "GameScene + GUIManager"

    MENU->>GP: sincronizarProyectoDesdeMenu() / prepararProyectoAlArrancar()
    GP->>GP: guardarEstadoActivo() do projeto de saida (se existir)
    GP->>CFG: RegistroProyectos::marcarAcceso() + RegistroDiagnosticos::usarProyecto()
    GP->>CFG: EditorConfig::fijarRaizAssets(src&lt;Proyecto&gt;/)
    GP->>GS: limpar TagRegistry, PrefabLibrary e cache AudioEngine; configurar GUI e cena
    GP->>LAY: salvar imgui.ini de saida e enfileirar carga diferida do novo Memory/imgui.ini
    GP->>CFG: cargarProyecto() + cargarIndiceEscenas(Memory/Escenas.json)
    GP->>GS: restaurarEstadosVentanas() -> enfocarVistaEscenaAlEntrar() -> cargarEscenaActual()
    GP->>VIG: vigiar Memory/ (debounce 0.15s; se mudar no disco durante Play e diferido ate Stop)
```

- **Arquivo `.fnep` (`ArchivoProyecto`) e `RegistroProyectos`**: cada projeto contém `<Proyecto>.fnep` (`formato: "fnep"`, versão 1) e é indexado em `<Proyects>/proyectos.json`. `ImportarProyecto::importarEn()` copia primeiro em pasta oculta `.importando-<Nombre>`, renomeia `src<Origen>` e `.fnep`, e move atomicamente para o destino final.
- **Git (`GitProyecto` + `ServicioGit`)**: invoca `git` e `gh` via `Proceso::ejecutar` com `GIT_TERMINAL_PROMPT=0` e `GH_PROMPT_DISABLED=1` (nunca bloqueia nem armazena credenciais; rejeita URLs com credenciais embutidas). `ServicioGit` executa operações em uma única thread de fundo com atualização automática de `InfoGit`.

---

## 4. Canal de Controle UDP do Editor (`Control/`)

Localização: `src/Control/{ProtocoloControl,PuenteControlEditor,AccionesControlEditor,EstadisticasControl}.{h,cpp}`.

```mermaid
sequenceDiagram
    participant CLI as "Ferramenta Externa (FunshiCLI / Script)"
    participant REG as "FUNSHI_HOME/registry/engine-control.json (0600)"
    participant PTE as "PuenteControlEditor (127.0.0.1:porta efemera)"
    participant ACC as "AccionesControlEditor"
    participant ED as "MainBucle / OrquestadorEstadoGUI / GameScene"

    ED->>PTE: abrir() -> bind UDP 127.0.0.1:0 + token aleatorio 128-bit
    PTE->>REG: escrita atomica (.tmp -> chmod 0600 -> rename) com port, token, pid, version
    CLI->>REG: le host, port, token e verifica pid

    loop Cada quadro do editor
        ED->>PTE: alComenzarCuadro() -> drena ate 64 datagramas (<= 60 KiB JSON)
        CLI->>PTE: {"version":1,"token":"...","id":"7","cmd":"step","args":{"frames":30}}
        Note over PTE: Verifica token em tempo constante (tokensIguales);<br/>sem token valido descarta em silencio
        PTE->>ACC: ejecutar(pedido)
        alt Comando imediato (status, stats, play, debug, pause, resume, stop, reset, keys, mouse, console)
            ACC-->>PTE: Listo / Error
            PTE-->>CLI: {"version":1,"id":"7","ok":true,"result":{...}}
        else Comando diferido (step ou screenshot)
            PTE->>PTE: enfileira avance_ ou capturas_ (outros comandos exceto status/stats/console -> busy)
        end
        ED->>PTE: alTerminarCuadro(leerVentana) (antes de SwapBuffers)
        Note over PTE: screenshot: glReadPixels RGBA8 -> PNG vertical flip via miniz -> responde<br/>step: ao completar frames ou simulation_stopped -> responde
    end
```

- **Comandos suportados (`AccionesControlEditor`)**: `status`, `stats` (`EstadisticasControl::estadisticasJson`), `play`, `debug`, `pause`, `resume`, `stop`, `reset`, `step` (`1..10000` quadros), `keys` (`hold`/`release`/`tap`/`releaseAll`), `mouse` (`dx`/`dy`/`x`/`y`/`widget`/`button`/`action`), `screenshot` (`path` absoluto), `console` (`limit 1..500`, `since: play|session|all`, `module`, `contains`).
- Desativável com `FUNSHI_CONTROL_EDITOR=0`; nunca é aberto em jogos exportados.

---

## 5. API Headless de Inspeção (`Inspeccion/`) e Terminal Integrado (`Terminal/`)

### 5.1 `IApiEscena` (`Inspeccion/`)

Localização: `src/Inspeccion/{ApiEscena.h,InspeccionEscena.*,PropiedadesComponentes*,TextoValor.*}`.

- Contrato `versionApiEscena = 1` sem dependências de GUI nem OpenGL.
- **Convenção de raiz (`idObjeto == 0`)**: aponta para `SceneRegistry::getRoot()` e restringe leitura/edição exclusivamente a componentes com `descriptor->soloRaiz` (`PropiedadesEscena`).
- **Mutação segura**: `InspeccionEscena` valida existência, nome canônico em `CatalogoComponentes`, unicidade/pré-requisitos e `DefPropiedad::validar()` (`TextoValor` rejeita NaN/Inf) **antes** de despachar `CrearObjetoComando`, `EstablecerTagComando`, `AgregarComponenteComando`, `QuitarComponenteComando` ou `AjustarVariableComando` em `GestorComandos`.
- **`CatalogoPropiedades`**: registra 28 tipos de componentes em 5 famílias (`Escena`, `Fisica`, `Render`, `Interfaz`, `Efectos`), acessando sempre pelos getters/setters públicos de cada componente.

### 5.2 Terminal Integrado (`Terminal/`)

Localização: `src/Terminal/{TerminalSession.*,TerminalEmulator.*,TerminalUnicode.h}`.

- **`TerminalSession`**:
  - **Windows**: `CreatePseudoConsole` (ConPTY) + `CreateProcessW` com `EXTENDED_STARTUPINFO_PRESENT | CREATE_UNICODE_ENVIRONMENT` + Job Object com `JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE`.
  - **POSIX**: `openpty()` + `FD_CLOEXEC`, pré-construção de `argv`/`envp` antes de `fork()`, fechamento de descritores `>= 3` no filho via `SYS_close_range`, mestre `O_NONBLOCK` lido com `poll()`, encerramento ordenado com `SIGHUP`, janela de drenagem de `350 ms` e `SIGKILL` se não terminar.
  - Buffer de saída limitado a `1 MiB` alinhado a fronteiras de codepoint UTF-8.
- **`TerminalEmulator`**: máquina de 10 estados (`Texto`, `Escape`, `EscapeIntermedio`, `Csi`, `Osc`, `OscEscape`, `Dcs`, `DcsEscape`, `Apc`, `ApcEscape`), histórico de `2000` linhas, atributos SGR completos (paleta 256 e RGB 24-bit `38;2`/`48;2`), tela alternativa, DEC 1006 (mouse SGR), DEC 2026 (saída sincronizada) e largura de colunas Unicode (`TerminalUnicode`).

---

## 6. Pipeline de Exportação Desktop / Android e Toolchains (`Exportador/`, `Toolchains/`)

Localização: `src/Exportador/`, `src/Toolchains/`.

```mermaid
flowchart TD
    EXP["GameExporter::exportar(Config)<br/>EstadoExportacion: Configuracion -> Exportando -> Resultado<br/>Log dedicado: logs/Exportacion_UTC.log"]
    PLAT{"Plataforma?"}

    subgraph DESK ["Desktop (Linux / Windows MinGW ou MSVC)"]
        D1["1. DescubrimientoScripts::descubrirEnProyecto()<br/>varre binarios procurando magic 'FSS1' + Scripts/"]
        D2["2. generarProyectoCMake(CacheExportacion/...)<br/>BUILD_RUNTIME=ON, ENABLE_ASAN=OFF, entrada main_juego.cpp<br/>+ targets MODULE funshi_script_* + toolchain-mingw.cmake se cross-compile"]
        D3["3. compilarEngineRuntime() -> funshi_engine (Ninja + ccache se disponiveis)<br/>4. compilarJuego() -> executavel + funshi_scripts_export"]
        D4["5. copiarAssetsYDependencias():<br/>ExportarEscenas -> scenes/ · Data/{InputActions,Rendimiento}.json<br/>Windows: fecho transitivo PE32/PE32+ (ImportacionesPE::leer)<br/>Linux: .so runtime em lib/ · kotlin-stdlib / CEF se usados"]
        D5["6. empaquetarDistribucion():<br/>strip (Linux) · scripts_bin/cpp/ + scripts_bin/manifiesto.json<br/>IconoYFirmaExportacion (.ico/.rc, .desktop, Authenticode/GPG) · JuegoExportado.json"]
    end

    subgraph AND ["Android (ExportadorAndroid)"]
        A1["1. detectarEntorno(): Android SDK, NDK mais recente, Gradle, JDK 17/21"]
        A2["2. generarProyectoGradle(): Gradle 8.5.2 + Kotlin 1.9.24 + GameActivity 3.0.5<br/>CMakeLists.txt (FUNSHI_GLES3=ON, BUILD_RUNTIME=ON, c++_shared)<br/>libfunshi_game.so + libfunshi_script_&lt;stem&gt;.so"]
        A3["3. Empacotar assets/Data/ + funshi_manifest.txt + funshi_build_id.txt (FNV1a64)<br/>Copiar scripts .java/.kt para src/main/java/ (ART/DEX)"]
        A4["4. Executar Gradle (assembleDebug / assembleRelease / bundleRelease)<br/>+ implantacao opcional via GestorToolchains::desplegarApkEnDispositivo()"]
    end

    EXP --> PLAT
    PLAT -->|Linux / Windows| D1 --> D2 --> D3 --> D4 --> D5
    PLAT -->|Android| A1 --> A2 --> A3 --> A4
```

- **`GestorToolchains`** (`src/Toolchains/`): gerencia `<FunshiEngine-DATA>/Toolchains/` para `AndroidExport`, `EscritorioNativo`, `ScriptingJava`, `ScriptingKotlin`, `ScriptingRust`, `AndroidEmulator` e `Scrcpy`. Permite instalações concorrentes em `SlotTarea` independentes serializando apenas diretórios compartilhados (`mutexJdk_`, `mutexAndroidSdk_`), verifica espaço livre em disco antes de instalar e integra `adb`, `emulator` (`FunshiPhone_API34`) e `scrcpy`.

---

## 7. Sistema de Diagnósticos (`Diagnosticos/`)

Localização: `src/Diagnosticos/RegistroDiagnosticos.{h,cpp}`.

```mermaid
flowchart LR
    PUB["Publicadores (SceneSerializer, Model, Script,<br/>GestorMods, MotorHilos, main terminate)"]
    REG["RegistroDiagnosticos (mutex_ + atomic revision_)<br/>registrar() · registrarUnaVez(clave, 3s)<br/>Buffer limitado em memoria (max 2000 eventos)"]
    JSONL["Persistencia JSON Lines (.jsonl)<br/>Global: logs/FunshiEngineGL_diagnosticos.jsonl<br/>Projeto: Proyects/&lt;P&gt;/Memory/Diagnosticos/diagnosticos.jsonl"]
    CONS["Consumidores sem bloqueio desnecessario:<br/>StatusBarInterface / TerminalInterface / Control (console)<br/>consultam revision() antes de reconstruir"]

    PUB --> REG --> JSONL
    REG --> CONS
```

- Cada linha JSONL registra `{"timestamp","level","module","message","project","exception","stack"}` com `nlohmann::json::error_handler_t::replace`.
- `registrarExcepcionDiagnostica()` captura tipo e rastreamento de `RuntimeException` quando aplicável; ao trocar de projeto, `usarProyecto(nombre)` alterna o arquivo e recarrega até as últimas `2000` linhas válidas tolerando linhas truncadas.
