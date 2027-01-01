# Persistência, Ferramentas, Controle, Inspeção e Exportação — FunshiEngineOpenGL

[Español](PersistenciaHerramientasYExportacion.md) · [English](PersistenciaHerramientasYExportacion.en.md) · **Português** · [Русский](PersistenciaHerramientasYExportacion.ru.md) · [Deutsch](PersistenciaHerramientasYExportacion.de.md) · [日本語](PersistenciaHerramientasYExportacion.ja.md)

Documentação técnica passo a passo do gerenciamento de assets, sistema de arquivos e processos, configuração e projetos, integração Git, canal UDP de controle do editor, API headless de inspeção, terminal PTY, pipeline de exportação Desktop/Android, gerenciador de toolchains e diagnósticos.

---

## 1. Gerenciamento de Assets (`Assets/`)

Localização: `src/Assets/{AssetPath.h,AssetException.h}`, `Assets/Mallas/`, `Assets/Imagenes/`, `Assets/Tiles/`, `Assets/Tipos/`.

Convenções de relacionamentos: `<|--` herança, `<|..` implementação de interface, `*--` composição (propriedade), `o--` agregação, `-->` associação/uso, `..>` dependência (uso sem propriedade).

```mermaid
classDiagram
    class AssetPath {
        <<namespace>>
        +normalize(path) string
    }
    class IMeshLoader {
        <<interface>>
        +load(path) shared_ptr~Mesh~
    }
    class AssimpMeshLoader
    class AssetManager {
        -meshes_: unordered_map~string, Mesh~
        -fallos_: unordered_map~string, string~
        -loader_: unique_ptr~IMeshLoader~
        +getMesh(path) shared_ptr~const Mesh~
    }
    class ITextureLoader {
        <<interface>>
        +load(path) shared_ptr~Image~
    }
    class StbImageLoader {
        +dimensiones(path, w, h) bool
    }
    class TextureManager {
        -textures_: unordered_map~string, Image~
        -loader_: unique_ptr~ITextureLoader~
        -version_: uint64_t
        +getTexture(path) shared_ptr~const Image~
    }

    AssetManager ..> AssetPath
    TextureManager ..> AssetPath
    AssetManager *-- IMeshLoader
    IMeshLoader <|.. AssimpMeshLoader
    TextureManager *-- ITextureLoader
    ITextureLoader <|.. StbImageLoader
```

- **`AssetPath::normalize()`**: unifica separadores em `/` e preserva os prefixos UNC e de unidade (`C:/`).
- **`AssetManager`** (Flyweight): cache `meshes_` por caminho normalizado e cache negativo `fallos_`.
- **`AssimpMeshLoader`**: `Triangulate | JoinIdenticalVertices | GenSmoothNormals | GenUVCoords | CalcTangentSpace | LimitBoneWeights` (até `kMaxHuesos` = 100 ossos e `kMaxInfluenciasVertice` = 4 pesos por vértice), `PreTransformVertices` quando a malha não tem ossos e aviso quando mais de 50 % das faces estão invertidas.
- **`TextureManager`** (Flyweight): cache `textures_` e contador monotônico `version_`.
- **`StbImageLoader`**: `stbi_load` em RGBA com inversão vertical segura entre threads; `dimensiones()` usa `stbi_info` sem decodificar.

| Classe ou função | Função |
|---|---|
| `LienzoSprite` | Tela do editor de pixel art: máximo de 2048 px por lado, 50 níveis de desfazer, exportação PNG com miniz |
| `Tileset` | Tileset em JSON do Tiled: IDs base 1, `uvDeTile` com margem de meio texel e colisões por tile |
| `TiposArchivo::clasificar()` | Classifica um arquivo pela extensão e, em JSON de até 4 MB, pelo conteúdo em um dos 15 `TipoArchivo` |

---

## 2. Sistema de Arquivos, Watchers, Drop, Área de Transferência e Processos (`FileManager/`, `GestorDeArchivos/`)

Localização: `src/FileManager/`, `src/GestorDeArchivos/`.

```mermaid
classDiagram
    class FileManager {
        -gestor: unique_ptr~GestorDeArchivos~
        -vigilante: unique_ptr~FileSystemWatcher~
        -selection: FileSelection
        -portapapeles: IServicioPortapapeles*
        -receptorDrop: IServicioDrop*
        +refrescar()
        +mover(origen, destino) bool
    }
    class GestorDeArchivos {
        -treeFilePath: ArbolEnlazado~File*~
        +mover(origen, destino) bool
        +compareTreesByPath(first, second) bool
    }
    class File
    class Carpeta
    class FileSystemWatcher {
        +huboCambiosYConsumir() bool
        +tieneVigilanciaNativa() bool
        +vigilaContenido() bool
    }
    class FileSelection {
        <<struct>>
        +contadorCambios: unsigned long
    }
    class IServicioDrop {
        <<interface>>
        +drenar() vector~string~
    }
    class ReceptorDropGlfw
    class IServicioPortapapeles {
        <<interface>>
        +archivosEnPortapapeles() vector~string~
    }
    class PortapapelesSistema
    class PortapapelesParsers {
        <<namespace>>
    }
    class GUIManager

    FileManager *-- GestorDeArchivos
    FileManager *-- FileSystemWatcher
    FileManager *-- FileSelection
    FileManager --> IServicioDrop
    FileManager --> IServicioPortapapeles
    GestorDeArchivos o-- File
    File <|-- Carpeta
    IServicioDrop <|.. ReceptorDropGlfw
    IServicioPortapapeles <|.. PortapapelesSistema
    PortapapelesSistema ..> PortapapelesParsers
    GUIManager *-- ReceptorDropGlfw
    GUIManager *-- PortapapelesSistema
```

- **`GestorDeArchivos`**: árvore `ArbolEnlazado<File*>` (`File` / `Carpeta`), CRUD e `mover()` com proteção contra sobrescrita e ciclos.
- **`FileSystemWatcher`**: no Linux, `inotify_init1(IN_NONBLOCK | IN_CLOEXEC)` com um watch por pasta, esvaziado uma vez por quadro a partir da thread da GUI. Em plataformas sem inotify, `huboCambiosYConsumir()` compara a cada 3000 ms (`INTERVALO_POLLING_DEFECTO`) o `std::filesystem::last_write_time` da raiz com `ultimoMtimeRaiz_`; a resolução dessa marca depende da biblioteca padrão (com o CRT do MinGW provém de `stat` e tem resolução de 1 s), de modo que várias mudanças dentro do mesmo segundo produzem uma única detecção. Com `vigilarContenido` em `false` a máscara deixa de fora `IN_MODIFY`: é assim que o `FileManager` o cria para o explorador, que só mostra caminhos; os vigilantes de `Memory` e dos binários da cena mantêm o aviso por escritas.
- **`FileSelection`**: estado compartilhado entre a árvore e a grade do explorador; `contadorCambios` aumenta a cada operação de arquivos do editor, e `TreeFilesInterface` reconstrói a árvore quando difere de `ultimoContadorVisto`.
- **Cache de `ContentFolderInterface`**: guarda a listagem da pasta visível por caminho e `mtime` (`cacheCarpeta`, `cacheMtime`); `invalidarCache()` a esvazia no mesmo quadro de cada exclusão, colagem, importação, arraste ou mudança de pasta, sem esperar que o `mtime` do diretório mude.
- **Drop (`ReceptorDropGlfw`)**: o callback do GLFW enfileira os caminhos em uma fila com mutex e a vista os drena (`drenar()`) durante o seu quadro de GUI.
- **Área de transferência (`PortapapelesSistema`)**: `PortapapelesParsers` traduz `text/uri-list` (Linux) e `CF_HDROP` UTF-16 para UTF-8 (Windows).
- `GUIManager` possui `ReceptorDropGlfw` e `PortapapelesSistema` e os injeta em `FileManager` (`setReceptorDrop`, `setPortapapeles`), que guarda apenas ponteiros.

| Componente | Função |
|---|---|
| `Proceso::ejecutar` / `ejecutarConBloque` (`FileManager/Procesos/`) | Lança processos sem shell. Windows: `CreateProcessW` com `CREATE_NO_WINDOW`; a função interna `lanzar()`, que recebe o bloco de ambiente UTF-16, adiciona `CREATE_UNICODE_ENVIRONMENT` quando há bloco. POSIX: `argv`/`envp` preparados antes de `fork`, `dup2`, `execvp` e `waitpid` |
| `Binario` (`GestorDeArchivos/`) | Wrapper não copiável de `ofstream`/`ifstream` binários ou de um fluxo externo já aberto |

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
    P5["5. Fallback: &lt;exeDir&gt;/FunshiEngine-DATA se for gravável, ou &lt;directorioDatosPorUsuario()&gt;/FunshiEngine-DATA<br/>(Win: %APPDATA%/FunshiEngineGL · Linux: $XDG_DATA_HOME/FunshiEngineGL ou ~/.local/share/FunshiEngineGL)"]

    P1 -->|"Sim"| USE1["Usar variavel"]
    P1 -->|"Não"| P2
    P2 -->|"Sim"| USE2["FUNSHI_HOME/FunshiEngine-DATA"]
    P2 -->|"Não"| P3
    P3 -->|"Sim"| USE3["&lt;exeDir&gt;/FunshiEngine-DATA"]
    P3 -->|"Não"| P4 --> P5
```

- **Nomes reservados na raiz de dados**: `ProjectPaths::esNombreValido()` rejeita os nomes que `esReservado()` (`ProjectPaths.cpp`) declara reservados: `Proyects`, `Configuraciones`, `Exportaciones`, `Binarios`, `Memory`, `Interfaces`, `Sonidos`, `Configuracion.json`, `imgui.ini`, `logs`, `Mods`, `cache`, `Toolchains` e os nomes que começam por `src`. `ProjectManager::migrarProyectosAntiguosEn()` move para `Proyects/` apenas as pastas da raiz com nome válido, de modo que as pastas da engine permanecem na raiz.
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
    GP->>CFG: EditorConfig::fijarRaizAssets(src#lt;Proyecto#gt;/)
    GP->>GS: limpar TagRegistry, PrefabLibrary e cache de AudioEngine, configurar GUI e cena
    GP->>LAY: salvar imgui.ini de saida e enfileirar carga diferida do novo Memory/imgui.ini
    GP->>CFG: cargarProyecto() + cargarIndiceEscenas(Memory/Escenas.json)
    GP->>GS: restaurarEstadosVentanas() -> enfocarVistaEscenaAlEntrar() -> cargarEscenaActual()
    GP->>VIG: vigiar Memory/ (debounce 0.15s, uma mudança no disco durante Play é aplicada em Stop)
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
    PTE->>REG: escrita atômica (.tmp -> chmod 0600 -> rename) com port, token, pid, version
    CLI->>REG: le host, port, token e verifica pid

    loop Cada quadro do editor
        ED->>PTE: alComenzarCuadro() -> drena ate 64 datagramas (<= 60 KiB JSON)
        CLI->>PTE: {"version":1,"token":"...","id":"7","cmd":"step","args":{"frames":30}}
        Note over PTE: Verifica token em tempo constante (tokensIguales),<br/>sem token válido descarta em silêncio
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
- **`CatalogoPropiedades`**: registra 31 tipos de componentes em 5 famílias (`Escena`, `Fisica`, `Render`, `Interfaz`, `Efectos`), acessando sempre pelos getters/setters públicos de cada componente.

### 5.2 Terminal Integrado (`Terminal/`)

Localização: `src/Terminal/{BufferSalidaTerminal.*,TerminalSession.*,TerminalEmulator.*,TerminalUnicode.h}`.

- **`TerminalSession`**:
  - **Windows**: `CreatePseudoConsole` (ConPTY) + `CreateProcessW` com `EXTENDED_STARTUPINFO_PRESENT | CREATE_UNICODE_ENVIRONMENT` + Job Object com `JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE`.
  - **POSIX**: `openpty()` + `FD_CLOEXEC`, pré-construção de `argv`/`envp` antes de `fork()`, fechamento de descritores `>= 3` no filho via `SYS_close_range`, mestre `O_NONBLOCK` lido com `poll()`, encerramento ordenado com `SIGHUP`, janela de drenagem de `350 ms` e `SIGKILL` se não terminar.
  - Saída não lida em `BufferSalidaTerminal`: um anel limitado a `1 MiB` em que cada bloco novo sobrescreve os bytes mais antigos sem deslocar o resto; o corte recua sobre os bytes de continuação UTF-8 que o precedem.
- **`TerminalEmulator`**: máquina de 10 estados (`Texto`, `Escape`, `EscapeIntermedio`, `Csi`, `Osc`, `OscEscape`, `Dcs`, `DcsEscape`, `Apc`, `ApcEscape`), histórico de `2000` linhas, atributos SGR completos (paleta 256 e RGB 24-bit `38;2`/`48;2`), tela alternativa, DEC 1006 (mouse SGR), DEC 2026 (saída sincronizada) e largura de colunas Unicode (`TerminalUnicode`).

---

## 6. Pipeline de Exportação Desktop / Android e Toolchains (`Exportador/`, `Toolchains/`)

Localização: `src/Exportador/`, `src/Toolchains/`.

```mermaid
flowchart TD
    EXP["GameExporter::exportar(Config)<br/>EstadoExportacion: Configuracion -> Exportando -> Resultado<br/>Log dedicado: logs/Exportacion_&lt;UTC&gt;.log"]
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
        A3["3. Empacotar assets/Data/ + funshi_manifest.txt + funshi_build_id.txt (FNV-1a 64)<br/>Copiar scripts .java/.kt para src/main/java/ (ART/DEX)"]
        A4["4. Executar Gradle (assembleDebug / assembleRelease / bundleRelease)<br/>+ implantação opcional via GestorToolchains::desplegarApkEnDispositivo()"]
    end

    EXP --> PLAT
    PLAT -->|"Linux / Windows"| D1 --> D2 --> D3 --> D4 --> D5
    PLAT -->|"Android"| A1 --> A2 --> A3 --> A4
```

- **Log de exportação**: `GameExporter::rutaLogExportacion()` cria `logs/Exportacion_<UTC>.log` com a marca `%Y%m%d_%H%M%S` em UTC e adiciona `_2`, `_3`… se o nome já existir.
- **Diretório de compilação**: `GameExporter::directorioBuildTemporal()` reserva `<temp>/funshi_export_<UTC>_<n>` com `std::filesystem::create_directory`, que é atômico: cada exportação obtém um diretório próprio e descartável (até 1000 tentativas de `n`). A compilação de scripts C++ usa do mesmo modo um `tmp_<id>` próprio por compilação (`CacheArtefactosCpp::siguienteIdTemporal()`).
- **Runtime do CEF**: com `FUNSHI_CEF`, `copiarRuntimeCef()` copia da pasta do executável do editor `libcef.so`/`libcef.dll`, `chrome_elf.dll`, as bibliotecas de EGL/GLES/SwiftShader presentes, `icudtl.dat`, `v8_context_snapshot.bin`, `snapshot_blob.bin`, `resources.pak`, `chrome_100_percent.pak`, `chrome_200_percent.pak` e `locales/` para a saída do jogo, junto ao executável exportado.
- **`GestorToolchains`** (`src/Toolchains/`): gerencia `<FunshiEngine-DATA>/Toolchains/` para `AndroidExport`, `EscritorioNativo`, `ScriptingJava`, `ScriptingKotlin`, `ScriptingRust`, `AndroidEmulator` e `Scrcpy`. Permite instalações concorrentes em `SlotTarea` independentes serializando apenas diretórios compartilhados (`mutexJdk_`, `mutexAndroidSdk_`), verifica espaço livre em disco antes de instalar e integra `adb`, `emulator` (`FunshiPhone_API34`) e `scrcpy`.

---

## 7. Sistema de Diagnósticos (`Diagnosticos/`)

Localização: `src/Diagnosticos/{RegistroDiagnosticos,EscritorDiagnosticos}.{h,cpp}`.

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
- As linhas são escritas com `EscritorDiagnosticos` sob o mutex e chegam ao disco antes de `registrar()` retornar. No POSIX o arquivo fica aberto entre eventos (`O_APPEND`) e é reaberto se o caminho deixa de nomear o mesmo arquivo; `limpiarTodo()` e `insertarAntes()` o reescrevem truncado e `cambiarArchivo()` o libera. No Windows é aberto e fechado a cada evento.
